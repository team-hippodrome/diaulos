// Announcer lines from ElevenLabs, with the player's own key and voice (announcer_voice.h). Each line costs the player
// credits of their plan, so nothing is asked for twice, and trouble stops the rest.
//
// The request goes through the `curl` program, which Windows, macOS and most Linux systems have. Its options are written to
// its input, so that the key is not on a command line other programs can see. The key is in a file of its own in the data
// folder: people share diaulos.cfg.json when they report a problem.
//
// Tests: PORT_ANNOUNCER_TTS_URL=<address> is asked instead of ElevenLabs; PORT_ANNOUNCER_TTS_KEY=<key>.
#include "announcer_voice.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstring>
#include <fstream>

namespace fs = std::filesystem;

namespace Port {
std::string AppPath(const char* name); // Engine.cpp: a file in the data folder
}

namespace {

std::string Utf8(const fs::path& p) {
    const auto s = p.u8string();
    return std::string(s.begin(), s.end());
}

constexpr int kRate = 24000; // (44100 needs a more expensive plan)

fs::path KeyFile() {
    return fs::u8path(Port::AppPath("elevenlabs-key.txt"));
}

// Keys and voice ids: letters, digits, _ and -. Anything else, such as a pasted line break, is dropped.
std::string Plain(std::string s) {
    std::erase_if(s, [](unsigned char c) { return !(c < 0x80 && isalnum(c)) && c != '_' && c != '-'; });
    return s;
}

// In quotes, for JSON and for curl's options alike
std::string Quoted(const std::string& s) {
    std::string out = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        out += (unsigned char)c < 0x20 ? ' ' : c;
    }
    return out + "\"";
}

// Runs curl; its output is the answer followed by the three digits of the HTTP status
// (`folder`: where it looks for files, as a path in the options could be in letters it cannot read)
bool Curl(const std::string& options, const std::string& folder, std::string& output) {
    const char* args[] = { "curl", "-q", "--config", "-", nullptr };
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void*)args);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true); // (no console window on Windows)
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    if (!folder.empty()) SDL_SetStringProperty(props, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING, folder.c_str());
    SDL_Process* process = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    if (process == nullptr) return false;
    if (SDL_IOStream* in = SDL_GetProcessInput(process); in != nullptr) {
        SDL_WriteIO(in, options.data(), options.size());
        SDL_CloseIO(in);
    }
    size_t size = 0;
    void* data = SDL_ReadProcess(process, &size, nullptr);
    if (data != nullptr) output.assign((const char*)data, size);
    SDL_free(data);
    SDL_DestroyProcess(process);
    return true;
}

// The "message" of ElevenLabs' answer to a request it refuses
std::string Message(const std::string& answer) {
    const size_t at = answer.find("\"message\"");
    const size_t from = at == std::string::npos ? at : answer.find('"', answer.find(':', at));
    if (from == std::string::npos) return "";
    return answer.substr(from + 1, std::min<size_t>(answer.find('"', from + 1) - from - 1, 200));
}

bool SavePcm(const std::string& pcm, uint32_t rate, const fs::path& file) {
    const uint32_t size = (uint32_t)pcm.size(), bytes = rate * 2, all = size + 36, format = 16;
    const uint16_t kind = 1, channels = 1, frame = 2, bits = 16;
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    const auto put = [&](const auto& v) { out.write((const char*)&v, sizeof v); };
    out << "RIFF", put(all), out << "WAVEfmt ", put(format), put(kind), put(channels), put(rate), put(bytes), put(frame), put(bits);
    out << "data", put(size);
    out.write(pcm.data(), (std::streamsize)pcm.size());
    out.close();
    return !out.fail();
}

// Asks for `path` with the voice's ID and saves the sound of the answer; "" when done, else why not
std::string Ask(const char* path, const std::string& voice, const std::string& body, const std::string& folder, const fs::path& out, bool& stop) {
    const std::string key = Port::ElevenLabsKey(), id = Plain(voice);
    stop = true;
    if (key.empty()) return "there is no ElevenLabs key";
    if (id.empty()) return "there is no ElevenLabs voice ID";
    const char* test = getenv("PORT_ANNOUNCER_TTS_URL");
    const std::string url = test != nullptr ? test : "https://api.elevenlabs.io";
    const std::string options = "silent\nmax-time = 60\nurl = " + Quoted(url + path + id + "?output_format=pcm_24000") + "\nheader = " +
                                Quoted("xi-api-key: " + key) + "\n" + body + "\nwrite-out = \"%{http_code}\"\n";
    for (int attempt = 0;; attempt++) {
        std::string answer;
        if (!Curl(options, folder, answer)) return "the program curl could not be started";
        if (answer.size() < 3) return "curl gave no answer";
        const int status = atoi(answer.c_str() + answer.size() - 3);
        answer.resize(answer.size() - 3);
        if (status == 200 && answer.size() >= 2) {
            stop = false;
            answer.resize(answer.size() & ~(size_t)1);
            return SavePcm(answer, kRate, out) ? "" : "the file could not be written";
        }
        if ((status == 429 || status >= 500) && attempt < 3) { // busy
            SDL_Delay(2000 << attempt);
            continue;
        }
        stop = status != 400 && status != 422; // (those can be about this line alone)
        if (status == 0) return "ElevenLabs could not be reached";
        const std::string message = Message(answer);
        return "ElevenLabs answered " + std::to_string(status) + (message.empty() ? "" : ": " + message);
    }
}

} // namespace

std::string Port::ElevenLabsKey() {
    if (const char* key = getenv("PORT_ANNOUNCER_TTS_KEY")) return Plain(key);
    std::string key;
    std::getline(std::ifstream(KeyFile()), key);
    return Plain(key);
}

void Port::SetElevenLabsKey(const std::string& key) {
    std::error_code ec;
    if (Plain(key).empty()) {
        fs::remove(KeyFile(), ec);
        return;
    }
    std::ofstream(KeyFile(), std::ios::trunc).close();
    fs::permissions(KeyFile(), fs::perms::owner_read | fs::perms::owner_write, ec);
    std::ofstream(KeyFile(), std::ios::trunc) << Plain(key) << "\n";
}

std::string Port::SpeakWithElevenLabs(const std::string& text, const std::string& voice, const fs::path& out, bool& stop) {
    const std::string body = "{\"text\":" + Quoted(text) + ",\"model_id\":\"eleven_multilingual_v2\"}";
    return Ask("/v1/text-to-speech/", voice, "header = \"Content-Type: application/json\"\ndata-binary = " + Quoted(body), "", out, stop);
}

std::string Port::ChangeVoiceWithElevenLabs(const std::vector<int16_t>& samples, int rate, const std::string& voice, const fs::path& out, bool& stop) {
    fs::path source = out; // (its name is plain letters, whatever its folder's is)
    source.replace_extension(".source.wav");
    stop = false;
    std::error_code ec;
    if (!SavePcm(std::string((const char*)samples.data(), samples.size() * 2), (uint32_t)rate, source)) return "the file could not be written";
    const std::string name = Utf8(source.filename());
    const std::string error = Ask("/v1/voice-changer/", voice, "form = " + Quoted("audio=@" + name + ";type=audio/wav") + "\nform = \"model_id=eleven_voice_changer_v2\"",
                                  Utf8(source.parent_path()), out, stop);
    fs::remove(source, ec);
    return error;
}
