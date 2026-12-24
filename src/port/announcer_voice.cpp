// The announcer spoken by a speech engine (announcer_voice.h): settings, the saved lines, the worker that makes them,
// and playing them.
//
// Settings: gAnnouncer.ReplaceAll (0: only mods' lines; 1: every line) and gAnnouncer.Engine (AnnouncerEngine).
// Tests: PORT_ANNOUNCER_REPLACE=0/1; PORT_ANNOUNCER_WAIT=1 makes a missing line when the game asks for it instead of
// playing the recording; PORT_ANNOUNCER_TEST_LINE=<hex id>=<text> is a mod's line; PORT_TRACE_ANNOUNCER=1 logs.
#include "announcer_voice.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

#include "DiaulosPort.h"
#include "language_rom.h"

namespace fs = std::filesystem;

extern "C" int CVarGetInteger(const char* name, int defaultValue);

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
constexpr int kSilence = 200; // below this is silence at either end of a line

struct Job {
    std::string text, language;
    fs::path file;
    int engine;
};

// Lives as long as the process: the worker may still be running when the game ends.
struct State {
    std::mutex lock;
    std::condition_variable wake;
    std::deque<Job> jobs;
    std::map<std::string, std::string> failed; // why; files an engine could not make, not tried again until the settings change
    std::string making; // the file the worker is on
    bool workerStarted = false;
    std::map<uint32_t, Port::AnnouncerModLine> modLines;
    int engine = Port::kAnnouncerSystem;
    bool replaceAll = false;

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

const char* EngineFolder(int engine) {
    return engine == Port::kAnnouncerUtau ? "utau" : "system";
}

// Where the line is kept. The name holds a hash of what was said, so a changed text is a new file.
fs::path FileFor(int engine, const std::string& language, const std::string& text) {
    uint64_t hash = 14695981039346656037ull; // FNV-1a
    for (const char c : std::to_string(kVoiceVersion) + "\n" + text) {
        hash = (hash ^ (unsigned char)c) * 1099511628211ull;
    }
    char name[32];
    snprintf(name, sizeof name, "%016llx.wav", (unsigned long long)hash);
    return fs::u8path(Port::AppPath("announcer")) / EngineFolder(engine) / language / name;
}

std::string Make(const Job& job) {
    std::error_code ec;
    fs::create_directories(job.file.parent_path(), ec);
    fs::path part = job.file; // (renamed when complete: a line cut short by quitting is never kept)
    part.replace_extension(".part.wav");
    std::string error = job.engine == Port::kAnnouncerSystem ? Port::SpeakWithSystemVoice(job.text, job.language, part)
                                                             : "this engine is not available";
    if (error.empty()) {
        fs::rename(part, job.file, ec);
        if (ec) error = ec.message();
    }
    if (!error.empty()) fs::remove(part, ec);
    return error;
}

void Worker() {
    State& s = S();
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
    int made = 0;
    for (;;) {
        Job job;
        {
            std::unique_lock<std::mutex> lock(s.lock);
            if (s.jobs.empty() && made != 0) {
                fprintf(stderr, "[announcer] %d lines made\n", made);
                made = 0;
            }
            s.wake.wait(lock, [&] { return !s.jobs.empty(); });
            job = std::move(s.jobs.front());
            s.jobs.pop_front();
            if (s.failed.count(Utf8(job.file)) != 0) continue;
            s.making = Utf8(job.file);
        }
        std::error_code ec;
        if (fs::exists(job.file, ec)) continue;
        const std::string error = Make(job);
        std::lock_guard<std::mutex> lock(s.lock);
        if (error.empty()) {
            made++;
        } else {
            if (s.failed.empty()) fprintf(stderr, "[announcer] \"%s\": %s\n", job.text.c_str(), error.c_str());
            s.failed[Utf8(job.file)] = error;
        }
    }
}

// (the lock is held)
void Queue(State& s, Job job, bool first) {
    std::error_code ec;
    if (fs::exists(job.file, ec)) return;
    if (first) s.jobs.push_front(std::move(job));
    else s.jobs.push_back(std::move(job));
    if (!s.workerStarted) {
        s.workerStarted = true;
        std::thread(Worker).detach();
    }
    s.wake.notify_one();
}

// What an engine says for a line, with no text for nothing. (The lock is held.)
Job JobFor(const State& s, uint32_t id) {
    const std::string own = Port::AnnouncerScriptLanguage();
    Job job{ "", own, {}, s.engine };
    if (const auto it = s.modLines.find(id); it != s.modLines.end()) {
        for (const std::string& language : { own, std::string("en") }) { // the player's language first, then English
            for (const auto* by : { &it->second.say, &it->second.text }) {
                const auto words = by->find(language);
                if (words == by->end() || !job.text.empty()) continue;
                job.text = words->second;
                job.language = language;
            }
        }
    } else if (s.replaceAll) {
#if defined(__linux__)
        const bool kana = true; // eSpeak NG cannot read kanji
#else
        const bool kana = s.engine == Port::kAnnouncerUtau;
#endif
        job.text = Port::AnnouncerScript(id, kana);
    }
    if (!job.text.empty()) job.file = FileFor(job.engine, job.language, job.text);
    return job;
}

// (the lock is held)
void QueueMissing(State& s) {
    s.jobs.clear();
    s.failed.clear();
    const auto add = [&](uint32_t id) {
        if (Job job = JobFor(s, id); !job.text.empty()) Queue(s, std::move(job), false);
    };
    for (const auto& [id, line] : s.modLines) add(id);
    if (!s.replaceAll) return;
    for (uint32_t i = 0; i < kFont5Lines; i++) add(kFont5 + i);
    for (uint32_t i = 0; i < kFont6Lines; i++) add(kFont6 + i);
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
    s.modLines[id] = std::move(line);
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
    std::lock_guard<std::mutex> lock(s.lock);
    const char* replace = getenv("PORT_ANNOUNCER_REPLACE");
    s.replaceAll = (replace != nullptr ? atoi(replace) : CVarGetInteger("gAnnouncer.ReplaceAll", 0)) != 0;
    s.engine = CVarGetInteger("gAnnouncer.Engine", kAnnouncerSystem) == kAnnouncerUtau ? kAnnouncerUtau : kAnnouncerSystem;
    ReadTestLine();
    QueueMissing(s);
}

bool SpokenWords(const std::string& text, const std::string& language, int rate, std::vector<int16_t>& out, std::string& error) {
    State& s = S();
    Job job{ text, language, FileFor(kAnnouncerSystem, language, text), kAnnouncerSystem };
    std::error_code ec;
    if (fs::exists(job.file, ec)) {
        if (Load(job.file, rate, true, out)) return true;
        error = "The speech engine made no sound";
        return false;
    }
    std::lock_guard<std::mutex> lock(s.lock);
    if (const auto it = s.failed.find(Utf8(job.file)); it != s.failed.end()) {
        error = it->second;
    } else if (s.making != Utf8(job.file) && std::none_of(s.jobs.begin(), s.jobs.end(), [&](const Job& j) { return j.file == job.file; })) {
        Queue(s, std::move(job), true);
    }
    return false;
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
    // a mod's own recording, unless one voice is to say everything
    const fs::path* recording = mod != s.modLines.end() && (!s.replaceAll || words.empty())
                                    ? InLanguage(mod->second.sound, Port::AnnouncerScriptLanguage()) : nullptr;
    if (recording != nullptr && Load(*recording, rate, false, clip)) {
        from = "recording";
    } else if (!words.empty()) {
        lock.unlock();
        std::error_code ec;
        static const bool wait = getenv("PORT_ANNOUNCER_WAIT") != nullptr;
        if (wait && !fs::exists(job.file, ec)) Make(job);
        const bool loaded = fs::exists(job.file, ec) && Load(job.file, rate, true, clip);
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
