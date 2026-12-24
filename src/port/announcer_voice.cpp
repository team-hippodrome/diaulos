// The announcer spoken by a speech engine (announcer_voice.h): settings, the saved lines, the worker that makes them,
// and playing them.
//
// Settings: gAnnouncer.ReplaceAll (0: only mods' lines; 1: every line), gAnnouncer.Engine (AnnouncerEngine),
// gAnnouncer.Files (a folder of recordings), gAnnouncer.ElevenLabsVoice (a voice's ID) and gAnnouncer.ElevenLabsFrom (what it
// says the game's lines from. 0: their text; 1: the original recordings in the player's ROM).
// Tests: PORT_ANNOUNCER_REPLACE=0/1; PORT_ANNOUNCER_ENGINE=<AnnouncerEngine>, with PORT_ANNOUNCER_FILES=<folder> or
// PORT_ANNOUNCER_TTS_VOICE=<ID> and PORT_ANNOUNCER_TTS_FROM=0/1; PORT_ANNOUNCER_WAIT=1 makes a missing line when the game asks for it instead of playing the
// recording; PORT_ANNOUNCER_TEST_LINE=<hex id>=<text> is a mod's line; PORT_TRACE_ANNOUNCER=1 logs.
#include "announcer_voice.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

#include "DiaulosPort.h"
#include "announcer_recordings.h"
#include "language_rom.h"

namespace fs = std::filesystem;

extern "C" int CVarGetInteger(const char* name, int defaultValue);
extern "C" const char* CVarGetString(const char* name, const char* defaultValue);

namespace Port {
std::string AppPath(const char* name); // Engine.cpp: a file in the data folder
}

namespace {

// Bumped when the same words would sound different, so that lines saved by an older version are made again.
constexpr int kVoiceVersion = 1;
// The game's lines: sound font 5 as 0x3000 up, font 6 as 0x2000 up.
constexpr uint32_t kFont5 = 0x3000, kFont5Lines = 571, kFont6 = 0x2000, kFont6Lines = 551;
// A line starts two frames after the game asks (Audio_QueueDeferredSound's delay).
constexpr double kStartDelay = 2 / 60.0;
// Mean level of a line while it speaks, of 32768, and the highest peak: those of the game's own lines in its output.
constexpr double kLevel = 2100.0, kPeak = 19000.0;
// ElevenLabs' prices: a credit for each character of text, 1,000 for each minute of a recording (elevenlabs.io/pricing)
constexpr double kCreditsPerSecond = 1000 / 60.0;
constexpr int kSilence = 200; // below this is silence at either end of a line

struct Job {
    std::string text, language;
    fs::path file;
    int engine;
    std::string voice; // ElevenLabs
    std::shared_ptr<const Port::AnnouncerRecordings> from = nullptr; // it says line `id` of these instead of the text
    uint32_t id = 0;
};

// Lives as long as the process: the worker may still be running when the game ends.
struct State {
    std::mutex lock;
    std::condition_variable wake;
    std::deque<Job> jobs;
    std::map<std::string, std::string> failed; // why; files an engine could not make, not tried again until the settings change
    bool workerStarted = false;
    std::map<uint32_t, Port::AnnouncerModLine> modLines;
    int engine = Port::kAnnouncerSystem;
    std::string voice;                  // ElevenLabs
    bool fromRecordings = false;        // ElevenLabs
    std::map<uint32_t, fs::path> files; // the player's recordings
    std::shared_ptr<const Port::AnnouncerRecordings> original; // the original announcer's
    std::pair<std::string, std::string> originalOf; // the language and ROM they are, or are to be, from
    bool originalLoading = false;
    bool applied = false; // the game runs
    bool elevenLabsStopped = false;     // until the settings change
    bool replaceAll = false;
    std::set<std::string> making; // files the workers are at

    std::set<std::string> batch; // files the launcher asked for that are not made yet
    int batchTotal = 0;
    std::string batchError; // the last line that could not be made

    Port::AnnouncerTry tryState = Port::kAnnouncerTryNone;
    std::string tryError;

    std::mutex playLock;
    std::vector<int16_t> clip; // mono, at clipRate
    int clipRate = 0;
    double position = 0; // in samples of the clip; negative: not started
    double gain = 0;
};

State& S() {
    static State* state = new State;
    return *state;
}

std::atomic<int32_t> gLeft{ 0 };
std::atomic<int32_t> gRate{ 32000 }; // the game's output rate, as last seen by Mix

bool Trace() {
    static const bool on = getenv("PORT_TRACE_ANNOUNCER") != nullptr;
    return on;
}

std::string Utf8(const fs::path& p) {
    const auto s = p.u8string();
    return std::string(s.begin(), s.end());
}

template <class T> const T* InLanguage(const std::map<std::string, T>& by, const std::string& language) {
    auto it = by.find(language);
    if (it == by.end()) it = by.find("en");
    return it != by.end() ? &it->second : nullptr;
}

// Where the line is kept. The name holds a hash of what was said, so a changed text is a new file; a line from a recording has
// the line's number.
fs::path FileFor(const Job& job) {
    if (job.from != nullptr) {
        char number[16];
        snprintf(number, sizeof number, "%04X.wav", (unsigned)job.id);
        return fs::u8path(Port::AppPath("announcer")) / ("elevenlabs-" + job.voice + "-from-recordings") / job.language / number;
    }
    uint64_t hash = 14695981039346656037ull; // FNV-1a
    for (const char c : std::to_string(kVoiceVersion) + "\n" + job.text) {
        hash = (hash ^ (unsigned char)c) * 1099511628211ull;
    }
    char name[32];
    snprintf(name, sizeof name, "%016llx.wav", (unsigned long long)hash);
    return fs::u8path(Port::AppPath("announcer")) /
           (job.engine == Port::kAnnouncerElevenLabs ? "elevenlabs-" + job.voice : "system") / job.language / name;
}

std::string Make(const Job& job, bool& stop) {
    stop = false;
    std::error_code ec;
    fs::create_directories(job.file.parent_path(), ec);
    fs::path part = job.file; // (renamed when complete: a line cut short by quitting is never kept)
    static std::atomic<int> threads{ 0 };
    static thread_local const int thread = threads++; // (two can be at the same line)
    part.replace_extension("." + std::to_string(thread) + ".part.wav");
    std::string error;
    if (job.from != nullptr) {
        error = Port::ChangeVoiceWithElevenLabs(job.from->Line(job.id), Port::kAnnouncerRecordingRate, job.voice, part, stop);
    } else if (job.engine == Port::kAnnouncerElevenLabs) {
        error = Port::SpeakWithElevenLabs(job.text, job.voice, part, stop);
    } else {
        error = Port::SpeakWithSystemVoice(job.text, job.language, part);
    }
    if (error.empty()) {
        fs::rename(part, job.file, ec);
        if (ec) error = ec.message();
    }
    if (!error.empty()) fs::remove(part, ec);
    return error;
}

// ElevenLabs answers slowly, and lets even its free plan ask for two lines at a time. The system's voice has the first
// worker to itself.
constexpr int kWorkers = 2;

void Worker(int worker) {
    State& s = S();
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
    int made = 0;
    for (;;) {
        Job job;
        {
            std::unique_lock<std::mutex> lock(s.lock);
            const auto next = [&] {
                return std::find_if(s.jobs.begin(), s.jobs.end(), [&](const Job& j) { return worker == 0 || j.engine == Port::kAnnouncerElevenLabs; });
            };
            if (next() == s.jobs.end() && made != 0) {
                fprintf(stderr, "[announcer] %d lines made\n", made);
                made = 0;
            }
            s.wake.wait(lock, [&] { return next() != s.jobs.end(); });
            const auto it = next();
            job = std::move(*it);
            s.jobs.erase(it);
            const std::string file = Utf8(job.file);
            std::error_code ec;
            if (s.making.count(file) != 0) continue;
            if (s.failed.count(file) != 0 || fs::exists(job.file, ec)) {
                s.batch.erase(file);
                continue;
            }
            s.making.insert(file);
        }
        bool stop;
        const std::string error = Make(job, stop);
        std::lock_guard<std::mutex> lock(s.lock);
        s.making.erase(Utf8(job.file));
        s.batch.erase(Utf8(job.file));
        if (!error.empty()) s.batchError = error;
        if (error.empty()) {
            made++;
        } else {
            if (s.failed.empty()) fprintf(stderr, "[announcer] \"%s\": %s\n", job.text.c_str(), error.c_str());
            s.failed[Utf8(job.file)] = error;
            // the player pays for each request: one voice or key that does not work must not be tried 1,000 times
            if (job.engine == Port::kAnnouncerElevenLabs && (stop || s.failed.size() >= 3)) {
                fprintf(stderr, "[announcer] no more lines from ElevenLabs until the next start: %s\n", error.c_str());
                s.elevenLabsStopped = true;
                std::erase_if(s.jobs, [](const Job& j) { return j.engine == Port::kAnnouncerElevenLabs; });
                s.batch.clear();
            }
        }
    }
}

// (the lock is held)
void Queue(State& s, Job job, bool first) {
    std::error_code ec;
    if (fs::exists(job.file, ec) || (job.engine == Port::kAnnouncerElevenLabs && s.elevenLabsStopped)) return;
    if (first) s.jobs.push_front(std::move(job));
    else s.jobs.push_back(std::move(job));
    if (!s.workerStarted) {
        s.workerStarted = true;
        for (int i = 0; i < kWorkers; i++) std::thread(Worker, i).detach();
    }
    s.wake.notify_all();
}

// What the chosen engine says for a line, with no text for nothing (the lock is held)
Job JobOfMod(const State& s, const Port::AnnouncerModLine& line, const std::string& own) {
    // (recordings have no words of a mod: the system's voice says those)
    Job job{ "", own, {}, s.engine == Port::kAnnouncerFiles ? Port::kAnnouncerSystem : s.engine, s.voice };
    for (const std::string& language : { own, std::string("en") }) { // the player's language first, then English
        for (const auto* by : { &line.say, &line.text }) {
            const auto words = by->find(language);
            if (words == by->end() || !job.text.empty()) continue;
            job.text = words->second;
            job.language = language;
        }
    }
    if (!job.text.empty()) job.file = FileFor(job);
    return job;
}

int CreditsForText(const std::string& text) {
    return (int)std::count_if(text.begin(), text.end(), [](char c) { return (c & 0xC0) != 0x80; });
}

// The recordings to work from for a language: a text is said where there are none
std::shared_ptr<const Port::AnnouncerRecordings> OriginalIn(const State& s, const std::string& language) {
    return s.original != nullptr && s.original->Language() == language ? s.original : nullptr;
}

Job JobOfGame(const State& s, uint32_t id, const std::string& language, bool fromRecordings) {
    Job job{ "", language, {}, s.engine, s.voice };
    if (s.engine == Port::kAnnouncerFiles) return job;
#if defined(__linux__)
    const bool kana = s.engine == Port::kAnnouncerSystem; // eSpeak NG cannot read kanji
#else
    const bool kana = false;
#endif
    if (fromRecordings && s.engine == Port::kAnnouncerElevenLabs) {
        if (s.originalLoading) return job; // (not the text's price for a line that is about to have a recording)
        if (const auto original = OriginalIn(s, language); original != nullptr && original->Seconds(id) > 0) {
            job.from = original;
            job.id = id;
        }
    }
    job.text = Port::AnnouncerScript(id, language, kana);
    if (!job.text.empty()) job.file = FileFor(job);
    return job;
}

Job JobFor(const State& s, uint32_t id) {
    const std::string language = Port::AnnouncerScriptLanguage();
    if (const auto it = s.modLines.find(id); it != s.modLines.end()) return JobOfMod(s, it->second, language);
    return s.replaceAll ? JobOfGame(s, id, language, s.fromRecordings) : Job{};
}

// The comments of every battle (font 6) come before the names of Pokemon and moves: they are heard the most
std::vector<uint32_t> GameLines() {
    std::vector<uint32_t> ids;
    for (uint32_t i = 0; i < kFont6Lines; i++) ids.push_back(kFont6 + i);
    for (uint32_t i = 0; i < kFont5Lines; i++) ids.push_back(kFont5 + i);
    return ids;
}

// A mod's own recording plays instead of the engine, unless one voice is to say everything and can
bool UsesRecording(const State& s, const Port::AnnouncerModLine& line, const std::string& language) {
    return (!s.replaceAll || s.engine == Port::kAnnouncerFiles) && InLanguage(line.sound, language) != nullptr;
}

// The lines the launcher can have made ahead, each once
std::vector<Job> LinesOf(const State& s, const std::vector<Port::AnnouncerModLine>* mods, const std::string& language, bool fromRecordings) {
    std::vector<Job> lines;
    std::set<std::string> files;
    const auto add = [&](Job job) {
        if (!job.text.empty() && files.insert(Utf8(job.file)).second) lines.push_back(std::move(job));
    };
    if (mods == nullptr) {
        for (const uint32_t id : GameLines()) add(JobOfGame(s, id, language, fromRecordings));
    } else {
        for (const auto& line : *mods) {
            if (!UsesRecording(s, line, language)) add(JobOfMod(s, line, language));
        }
    }
    return lines;
}

// (the lock is held)
void QueueMissing(State& s) {
    std::erase_if(s.jobs, [&](const Job& j) { return s.batch.count(Utf8(j.file)) == 0; });
    s.failed.clear();
    s.elevenLabsStopped = false;
    const auto add = [&](uint32_t id) {
        if (Job job = JobFor(s, id); !job.text.empty()) Queue(s, std::move(job), false);
    };
    for (const auto& [id, line] : s.modLines) {
        if (!UsesRecording(s, line, Port::AnnouncerScriptLanguage())) add(id);
    }
    if (!s.replaceAll || s.engine == Port::kAnnouncerFiles) return;
    for (const uint32_t id : GameLines()) add(id);
}

// Loads a .wav as mono at the game's output rate, without the silence around it and at the game's level.
bool Load(const fs::path& file, int rate, bool level, std::vector<int16_t>& out) {
    SDL_AudioSpec spec;
    Uint8 *data = nullptr, *mono = nullptr;
    Uint32 size = 0;
    int monoSize = 0;
    if (!SDL_LoadWAV(Utf8(file).c_str(), &spec, &data, &size)) return false;
    const SDL_AudioSpec want = { SDL_AUDIO_S16, 1, rate };
    const bool ok = SDL_ConvertAudioSamples(&spec, data, (int)size, &want, &mono, &monoSize);
    SDL_free(data);
    if (!ok) return false;
    const auto* samples = (const int16_t*)mono;
    size_t from = 0, to = (size_t)monoSize / 2;
    while (from < to && std::abs(samples[from]) < kSilence) from++;
    while (to > from && std::abs(samples[to - 1]) < kSilence) to--;
    out.assign(samples + from, samples + to);
    SDL_free(mono);
    if (level && !out.empty()) {
        double sum = 0;
        size_t loud = 0;
        int peak = 1;
        for (const int16_t v : out) {
            if (std::abs(v) < kSilence) continue;
            peak = std::max(peak, std::abs((int)v));
            sum += std::abs((double)v);
            loud++;
        }
        const double gain = loud != 0 ? std::min(kLevel / (sum / loud), kPeak / peak) : 1.0;
        for (int16_t& v : out) v = (int16_t)(v * gain);
    }
    return !out.empty();
}

void Start(std::vector<int16_t> clip, int rate, int volume) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.playLock);
    s.clip = std::move(clip);
    s.clipRate = rate;
    s.position = -kStartDelay * rate;
    s.gain = std::clamp(volume, 0, 127) / 127.0;
    gLeft = (int32_t)(s.clip.size() - s.position);
}

// (the lock is held)
void ReadSettings(State& s) {
    const char* replace = getenv("PORT_ANNOUNCER_REPLACE");
    const char* engine = getenv("PORT_ANNOUNCER_ENGINE");
    s.replaceAll = (replace != nullptr ? atoi(replace) : CVarGetInteger("gAnnouncer.ReplaceAll", 0)) != 0;
    s.engine = std::clamp(engine != nullptr ? atoi(engine) : CVarGetInteger("gAnnouncer.Engine", Port::kAnnouncerSystem), 0, 2);
    const char* files = getenv("PORT_ANNOUNCER_FILES");
    const char* voice = getenv("PORT_ANNOUNCER_TTS_VOICE");
    s.voice = voice != nullptr ? voice : CVarGetString("gAnnouncer.ElevenLabsVoice", "");
    const char* from = getenv("PORT_ANNOUNCER_TTS_FROM");
    s.fromRecordings = (from != nullptr ? atoi(from) : CVarGetInteger("gAnnouncer.ElevenLabsFrom", 0)) != 0;
    s.files.clear();
    if (s.engine == Port::kAnnouncerFiles) {
        s.files = Port::AnnouncerFiles(fs::u8path(files != nullptr ? files : CVarGetString("gAnnouncer.Files", "")));
    }
}

// Makes the line if it is missing and plays it on the default device; "" when done, else why not
std::string TryLine(Job job, fs::path file) {
    bool stop;
    std::error_code ec;
    if (file.empty()) {
        file = job.file;
        if (!fs::exists(file, ec)) {
            if (const std::string error = Make(job, stop); !error.empty()) return error;
        }
    }
    constexpr int rate = 32000;
    std::vector<int16_t> clip;
    if (!Load(file, rate, true, clip)) return "the line has no sound";
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 1, rate };
    SDL_AudioStream* stream = SDL_InitSubSystem(SDL_INIT_AUDIO)
                                  ? SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr) : nullptr;
    if (stream == nullptr) return SDL_GetError();
    SDL_PutAudioStreamData(stream, clip.data(), (int)(clip.size() * 2));
    SDL_FlushAudioStream(stream);
    SDL_ResumeAudioStreamDevice(stream);
    SDL_Delay((Uint32)(clip.size() * 1000 / rate) + 200);
    SDL_DestroyAudioStream(stream);
    return "";
}

// Reads the original announcer of `language` in the ROM file `rom` on a thread of its own (the lock is held)
void ReadOriginal(State& s, const std::string& language, const std::string& rom) {
    const std::pair<std::string, std::string> of{ language, rom };
    if (s.originalOf == of) return;
    s.originalOf = of;
    s.original = nullptr;
    s.originalLoading = !rom.empty();
    if (rom.empty()) return;
    std::thread([&s, of] {
        std::string error;
        auto read = Port::AnnouncerRecordings::Read(of.first, of.second, error);
        if (read == nullptr) fprintf(stderr, "[announcer] no original recordings: %s %s\n", of.second.c_str(), error.c_str());
        std::lock_guard<std::mutex> lock(s.lock);
        if (s.originalOf != of) return; // (another was asked for meanwhile)
        s.original = std::move(read);
        s.originalLoading = false;
        if (s.applied) QueueMissing(s);
    }).detach();
}

void ReadTestLine() {
    const char* test = getenv("PORT_ANNOUNCER_TEST_LINE");
    const char* text = test != nullptr ? strchr(test, '=') : nullptr;
    if (text == nullptr) return;
    Port::AnnouncerModLine line;
    line.text["en"] = text + 1;
    S().modLines[(uint32_t)strtoul(test, nullptr, 16)] = std::move(line);
}

} // namespace

namespace Port {

void SetAnnouncerModLine(uint32_t id, AnnouncerModLine line) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    const bool recording = UsesRecording(s, line, AnnouncerScriptLanguage());
    s.modLines[id] = std::move(line);
    if (recording) return;
    if (Job job = JobFor(s, id); !job.text.empty()) Queue(s, std::move(job), true);
}

void ClearAnnouncerModLines() {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    s.modLines.clear();
}

std::string AnnouncerModText(uint32_t id, const std::string& language) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    const auto it = s.modLines.find(id);
    if (it == s.modLines.end()) return "";
    const std::string* text = InLanguage(it->second.text, language);
    return text != nullptr ? *text : "";
}

void ApplyAnnouncerVoice() {
    State& s = S();
    const std::string language = AnnouncerScriptLanguage(), rom = AnnouncerRomFor(language);
    std::lock_guard<std::mutex> lock(s.lock);
    ReadSettings(s);
    ReadTestLine();
    s.applied = true;
    if (s.engine == kAnnouncerElevenLabs && s.fromRecordings && s.replaceAll) ReadOriginal(s, language, rom);
    QueueMissing(s);
}

bool SpokenWords(const std::string& text, const std::string& language, int rate, std::vector<int16_t>& out, std::string& error) {
    State& s = S();
    Job job{ text, language, {}, kAnnouncerSystem, "" }; // (never an engine that costs the player something)
    job.file = FileFor(job);
    std::error_code ec;
    if (fs::exists(job.file, ec)) {
        if (Load(job.file, rate, true, out)) return true;
        error = "The speech engine made no sound";
        return false;
    }
    std::lock_guard<std::mutex> lock(s.lock);
    if (const auto it = s.failed.find(Utf8(job.file)); it != s.failed.end()) {
        error = it->second;
    } else if (s.making.count(Utf8(job.file)) == 0 && std::none_of(s.jobs.begin(), s.jobs.end(), [&](const Job& j) { return j.file == job.file; })) {
        Queue(s, std::move(job), true);
    }
    return false;
}

std::map<uint32_t, fs::path> AnnouncerFiles(const fs::path& folder) {
    std::map<uint32_t, fs::path> files;
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        std::string kind = Utf8(it->path().extension());
        std::transform(kind.begin(), kind.end(), kind.begin(), [](unsigned char c) { return (char)tolower(c); });
        const std::string name = Utf8(it->path().stem());
        if (kind != ".wav" || name.size() != 4 || name.find_first_not_of("0123456789ABCDEFabcdef") != std::string::npos) continue;
        const uint32_t id = (uint32_t)strtoul(name.c_str(), nullptr, 16);
        if ((id >= kFont5 && id < kFont5 + kFont5Lines) || (id >= kFont6 && id < kFont6 + kFont6Lines)) files[id] = it->path();
    }
    return files;
}

void SetAnnouncerRecordings(const std::string& language, const std::string& rom) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    ReadOriginal(s, language, rom);
}

AnnouncerRecordingsState AnnouncerRecordingsStateNow() {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    return s.originalLoading ? kRecordingsLoading : s.original != nullptr ? kRecordingsReady : kRecordingsNone;
}

AnnouncerCount CountAnnouncerLines(const std::vector<AnnouncerModLine>* mods, const std::string& language) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    ReadSettings(s);
    AnnouncerCount count;
    double credits = 0;
    for (const Job& job : LinesOf(s, mods, language, s.fromRecordings)) {
        std::error_code ec;
        count.total++;
        if (fs::exists(job.file, ec)) count.ready++;
        else credits += job.from != nullptr ? job.from->Seconds(job.id) * kCreditsPerSecond : CreditsForText(job.text);
    }
    count.credits = (int)std::ceil(credits);
    if (mods != nullptr || s.engine != kAnnouncerElevenLabs) return count;
    for (const bool recordings : { false, true }) {
        if (recordings && OriginalIn(s, language) == nullptr) continue;
        double all = 0;
        for (const Job& job : LinesOf(s, mods, language, recordings)) {
            all += job.from != nullptr ? job.from->Seconds(job.id) * kCreditsPerSecond : CreditsForText(job.text);
        }
        count.allCredits[recordings] = (int)std::ceil(all);
    }
    return count;
}

void GenerateAnnouncerLines(const std::vector<AnnouncerModLine>* mods, const std::string& language) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    if (!s.batch.empty()) return;
    ReadSettings(s);
    s.failed.clear();
    s.elevenLabsStopped = false;
    s.batchError.clear();
    std::error_code ec;
    for (const Job& job : LinesOf(s, mods, language, s.fromRecordings)) {
        if (fs::exists(job.file, ec)) continue;
        s.batch.insert(Utf8(job.file));
        Queue(s, job, false);
    }
    s.batchTotal = (int)s.batch.size();
}

void StopAnnouncerLines() {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    std::erase_if(s.jobs, [&](const Job& j) { return s.batch.count(Utf8(j.file)) != 0; });
    s.batch.clear();
}

AnnouncerProgress AnnouncerLinesProgress() {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    return { !s.batch.empty(), s.batchTotal - (int)s.batch.size(), s.batchTotal, s.batchError };
}

void TryAnnouncerVoice(const std::string& language) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    if (s.tryState == kAnnouncerTryBusy) return;
    ReadSettings(s);
    const uint32_t id = AnnouncerSpeciesLine(25); // "Oh, it's Pikachu!"
    fs::path file;
    if (s.engine == kAnnouncerFiles) {
        if (s.files.empty()) return;
        file = s.files.count(id) != 0 ? s.files[id] : s.files.begin()->second;
    }
    Job job = JobOfGame(s, id, language, s.fromRecordings);
    if (job.text.empty() && file.empty()) return;
    s.tryState = kAnnouncerTryBusy;
    std::thread([&s, job = std::move(job), file] {
        const std::string error = TryLine(job, file);
        std::lock_guard<std::mutex> lock(s.lock);
        s.tryError = error;
        s.tryState = error.empty() ? kAnnouncerTryDone : kAnnouncerTryFailed;
    }).detach();
}

AnnouncerTry AnnouncerTryState(std::string* error) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    *error = s.tryError;
    return s.tryState;
}

} // namespace Port

extern "C" {

int Port_AnnouncerVoice_Play(int32_t sound, int32_t volume) {
    State& s = S();
    const uint32_t id = (uint32_t)sound & 0xFFFF;
    const int rate = gRate.load();
    std::vector<int16_t> clip;

    Port_AnnouncerVoice_Stop();
    std::unique_lock<std::mutex> lock(s.lock);
    const auto mod = s.modLines.find(id);
    if (mod == s.modLines.end() && !s.replaceAll) return 0;
    const char* from = "made";
    Job job = JobFor(s, id);
    const std::string words = job.text;
    // a mod's own recording, unless one voice is to say everything and can
    const fs::path* recording = mod != s.modLines.end() && (!s.replaceAll || words.empty() || s.engine == Port::kAnnouncerFiles)
                                    ? InLanguage(mod->second.sound, Port::AnnouncerScriptLanguage()) : nullptr;
    const auto own = mod == s.modLines.end() ? s.files.find(id) : s.files.end();
    if (recording != nullptr && Load(*recording, rate, false, clip)) {
        from = "recording";
    } else if (own != s.files.end() && Load(own->second, rate, true, clip)) {
        from = "the player's file";
    } else if (!words.empty()) {
        lock.unlock();
        std::error_code ec;
        static const bool wait = getenv("PORT_ANNOUNCER_WAIT") != nullptr;
        bool stop;
        if (wait && !fs::exists(job.file, ec)) Make(job, stop);
        const bool loaded = fs::exists(job.file, ec) && Load(job.file, rate, true, clip);
        if (!loaded && job.from != nullptr) { // the same voice from the text, if that was made before
            Job text = job;
            text.from = nullptr;
            if (const fs::path file = FileFor(text); fs::exists(file, ec) && Load(file, rate, true, clip)) from = "made from its text";
        }
        lock.lock();
        if (!loaded) Queue(s, std::move(job), true); // for the next time
    }
    // the map can have changed while the lock was open
    const bool isMod = s.modLines.count(id) != 0;
    lock.unlock();
    if (Trace()) {
        fprintf(stderr, "[announcer] line %04X: %s, %.2f s\n", (unsigned)id,
                !clip.empty() ? from : isMod ? "a mod's, not ready" : "original", clip.size() / (double)rate);
    }
    if (clip.empty() && !isMod) return 0;
    // What the game has under a mod's id names another Pokemon or move: silence is better, for as long as it takes to
    // read the subtitle.
    if (clip.empty()) clip.assign((size_t)(rate * (0.5 + 0.06 * words.size())), 0);
    Start(std::move(clip), rate, volume);
    return 1;
}

void Port_AnnouncerVoice_Stop(void) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.playLock);
    s.clip.clear();
    gLeft = 0;
}

int32_t Port_AnnouncerVoice_SamplesLeft(void) {
    return gLeft.load();
}

int Port_AnnouncerVoice_IsModLine(uint32_t id) {
    State& s = S();
    std::lock_guard<std::mutex> lock(s.lock);
    return s.modLines.count(id) != 0;
}

int Port_AnnouncerVoice_Active(void) {
    return gLeft.load() > 0;
}

void Port_AnnouncerVoice_Mix(int16_t* samples, uint32_t frames, int32_t rate) {
    State& s = S();
    if (rate <= 0) return;
    gRate = rate;
    std::lock_guard<std::mutex> lock(s.playLock);
    if (s.clip.empty()) return;
    const double step = (double)s.clipRate / rate;
    const double gain = s.gain * Port_AnnouncerFade() * Port_SoundPartGainQ15(PORT_SOUND_VOICES) / 32768.0;
    for (uint32_t i = 0; i < frames; i++, s.position += step) {
        if (s.position < 0) continue;
        const size_t at = (size_t)s.position;
        if (at >= s.clip.size()) break;
        const int v = (int)(s.clip[at] * gain);
        for (int side = 0; side < 2; side++) {
            samples[i * 2 + side] = (int16_t)std::clamp(samples[i * 2 + side] + v, -32768, 32767);
        }
    }
    gLeft = s.position < (double)s.clip.size() ? (int32_t)(s.clip.size() - s.position) : 0;
    if (gLeft.load() == 0) s.clip.clear();
}

} // extern "C"
