// Announcer lines from ElevenLabs, with the player's own key and voice (announcer_voice.h). Each line costs the player
// characters of their plan, so nothing is asked for twice, and trouble stops the rest.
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
bool Curl(const std::string& options, std::string& output) {
    const char* args[] = { "curl", "-q", "--config", "-", nullptr };
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void*)args);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true); // (no console window on Windows)
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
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

bool SavePcm(const std::string& pcm, const fs::path& file) {
    const uint32_t size = (uint32_t)pcm.size(), rate = kRate, bytes = kRate * 2, all = size + 36, format = 16;
    const uint16_t kind = 1, channels = 1, frame = 2, bits = 16;
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    const auto put = [&](const auto& v) { out.write((const char*)&v, sizeof v); };
    out << "RIFF", put(all), out << "WAVEfmt ", put(format), put(kind), put(channels), put(rate), put(bytes), put(frame), put(bits);
    out << "data", put(size);
    out.write(pcm.data(), (std::streamsize)pcm.size());
    out.close();
    return !out.fail();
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
    const std::string key = ElevenLabsKey(), id = Plain(voice);
    stop = true;
    if (key.empty()) return "there is no ElevenLabs key";
    if (id.empty()) return "there is no ElevenLabs voice ID";
    const char* test = getenv("PORT_ANNOUNCER_TTS_URL");
    const std::string url = test != nullptr ? test : "https://api.elevenlabs.io";
    const std::string body = "{\"text\":" + Quoted(text) + ",\"model_id\":\"eleven_multilingual_v2\"}";
    const std::string options = "silent\nmax-time = 60\nurl = " + Quoted(url + "/v1/text-to-speech/" + id + "?output_format=pcm_24000") +
                                "\nheader = " + Quoted("xi-api-key: " + key) + "\nheader = \"Content-Type: application/json\"\ndata-binary = " +
                                Quoted(body) + "\nwrite-out = \"%{http_code}\"\n";
    for (int attempt = 0;; attempt++) {
        std::string answer;
        if (!Curl(options, answer)) return "the program curl could not be started";
        if (answer.size() < 3) return "curl gave no answer";
        const int status = atoi(answer.c_str() + answer.size() - 3);
        answer.resize(answer.size() - 3);
        if (status == 200 && answer.size() >= 2) {
            stop = false;
            answer.resize(answer.size() & ~(size_t)1);
            return SavePcm(answer, out) ? "" : "the file could not be written";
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
