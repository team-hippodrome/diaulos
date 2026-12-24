// The operating system's own speech engine (announcer_voice.h): SAPI on Windows, `say` on macOS, eSpeak NG on Linux
// (run as a separate program, if it is installed). None on Android yet.
#include "announcer_voice.h"

#include <SDL3/SDL.h>

#include <string>
#include <vector>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <sapi.h>
#endif

namespace {

[[maybe_unused]] std::string PathText(const std::filesystem::path& p) {
    const auto s = p.u8string();
    return std::string(s.begin(), s.end());
}

// Runs a program to its end; "" when it succeeded. Its output goes to `output`, or nowhere.
[[maybe_unused]] std::string Run(const std::vector<std::string>& command, std::string* output = nullptr) {
    std::vector<const char*> args;
    for (const auto& a : command) args.push_back(a.c_str());
    args.push_back(nullptr);
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args.data());
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER,
                          output != nullptr ? SDL_PROCESS_STDIO_APP : SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_Process* process = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    if (process == nullptr) return command[0] + " could not be started: " + SDL_GetError();
    int code = -1;
    if (output != nullptr) {
        size_t size = 0;
        void* data = SDL_ReadProcess(process, &size, &code);
        if (data != nullptr) output->assign((const char*)data, size);
        SDL_free(data);
    } else {
        SDL_WaitProcess(process, true, &code);
    }
    SDL_DestroyProcess(process);
    return code == 0 ? "" : command[0] + " failed (" + std::to_string(code) + ")";
}

} // namespace

#if defined(_WIN32)

namespace {

// (SPDFID_WaveFormatEx, which mingw-w64's import libraries lack)
constexpr GUID kWaveFormat = { 0xC31ADBAE, 0x527F, 0x4FF5, { 0xA2, 0x30, 0xF6, 0x2B, 0xB6, 0x1F, 0xF7, 0x0C } };

std::wstring Wide(const std::string& s) {
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), (int)w.size());
    return w;
}

template <class T> struct Com {
    T* p = nullptr;
    ~Com() { if (p != nullptr) p->Release(); }
    T* operator->() { return p; }
};

// Primary language ids (winnt.h LANG_*)
int PrimaryLanguage(const std::string& code) {
    static const struct { const char* code; int id; } kIds[] = {
        { "en", LANG_ENGLISH }, { "es", LANG_SPANISH }, { "jp", LANG_JAPANESE }, { "pt", LANG_PORTUGUESE },
        { "de", LANG_GERMAN },  { "ko", LANG_KOREAN },  { "fr", LANG_FRENCH },   { "it", LANG_ITALIAN },
    };
    for (const auto& l : kIds) {
        if (code == l.code) return l.id;
    }
    return LANG_ENGLISH;
}

// The player's default voice if it speaks the language, else the first installed one that does
bool PickVoice(ISpVoice* voice, const std::string& language) {
    const int want = PrimaryLanguage(language);
    const auto speaks = [&](ISpObjectToken* token) {
        Com<ISpDataKey> attributes;
        LPWSTR value = nullptr;
        if (FAILED(token->OpenKey(L"Attributes", &attributes.p)) || FAILED(attributes->GetStringValue(L"Language", &value))) {
            return false;
        }
        const int id = (int)wcstol(value, nullptr, 16); // ("409", or "409;9")
        CoTaskMemFree(value);
        return PRIMARYLANGID(id) == want;
    };
    Com<ISpObjectToken> current;
    if (SUCCEEDED(voice->GetVoice(&current.p)) && current.p != nullptr && speaks(current.p)) return true;
    Com<ISpObjectTokenCategory> category;
    Com<IEnumSpObjectTokens> tokens;
    if (FAILED(CoCreateInstance(CLSID_SpObjectTokenCategory, nullptr, CLSCTX_ALL, IID_ISpObjectTokenCategory, (void**)&category.p)) ||
        FAILED(category->SetId(SPCAT_VOICES, FALSE)) || FAILED(category->EnumTokens(nullptr, nullptr, &tokens.p))) {
        return false;
    }
    for (;;) {
        Com<ISpObjectToken> token;
        if (tokens->Next(1, &token.p, nullptr) != S_OK) return false;
        if (speaks(token.p)) return SUCCEEDED(voice->SetVoice(token.p));
    }
}

} // namespace

std::string Port::SpeakWithSystemVoice(const std::string& text, const std::string& language, const std::filesystem::path& out) {
    static thread_local const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    (void)com;
    Com<ISpVoice> voice;
    Com<ISpStream> stream;
    if (FAILED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice, (void**)&voice.p)) ||
        FAILED(CoCreateInstance(CLSID_SpStream, nullptr, CLSCTX_ALL, IID_ISpStream, (void**)&stream.p))) {
        return "Windows has no speech engine";
    }
    if (!PickVoice(voice.p, language)) return "Windows has no voice for the language " + language;
    WAVEFORMATEX format = { WAVE_FORMAT_PCM, 1, 22050, 22050 * 2, 2, 16, 0 };
    if (FAILED(stream->BindToFile(out.wstring().c_str(), SPFM_CREATE_ALWAYS, &kWaveFormat, &format, 0)) ||
        FAILED(voice->SetOutput(stream.p, TRUE))) {
        return "the file could not be written";
    }
    const HRESULT spoke = voice->Speak(Wide(text).c_str(), SPF_IS_NOT_XML, nullptr);
    voice->SetOutput(nullptr, FALSE);
    return SUCCEEDED(stream->Close()) && SUCCEEDED(spoke) ? "" : "Windows could not speak the line";
}

#elif defined(__APPLE__)

std::string Port::SpeakWithSystemVoice(const std::string& text, const std::string& language, const std::filesystem::path& out) {
    // `say -v ?` lists "Name   xx_YY    # sample"; the player's default voice speaks if it lists none for the language
    static std::string& voices = *new std::string; // (never freed: the game can exit while the worker is in here)
    if (voices.empty()) Run({ "/usr/bin/say", "-v", "?" }, &voices);
    const std::string code = (language == "jp" ? "ja" : language) + "_";
    std::string voice;
    for (size_t at = 0; at < voices.size() && voice.empty() && language != "en";) {
        const size_t end = std::min(voices.find('\n', at), voices.size());
        const std::string line = voices.substr(at, end - at);
        at = end + 1;
        const size_t sample = line.find('#');
        const size_t found = line.substr(0, sample).rfind(" " + code);
        if (found == std::string::npos) continue;
        voice = line.substr(0, line.find_last_not_of(' ', found) + 1);
    }
    std::vector<std::string> command = { "/usr/bin/say", "-o", PathText(out), "--data-format=LEI16@22050" };
    if (!voice.empty()) command.insert(command.end(), { "-v", voice });
    command.insert(command.end(), { "--", text });
    return Run(command);
}

#elif defined(__ANDROID__)

std::string Port::SpeakWithSystemVoice(const std::string&, const std::string&, const std::filesystem::path&) {
    return "the system voice is not supported on Android yet";
}

#else

std::string Port::SpeakWithSystemVoice(const std::string& text, const std::string& language, const std::filesystem::path& out) {
    const std::string voice = language == "jp" ? "ja" : language == "pt" ? "pt-br" : language == "es" ? "es-419"
                              : language == "en" ? "en-us" : language;
    std::string error;
    for (const char* program : { "espeak-ng", "espeak" }) {
        error = Run({ program, "-v", voice, "-w", PathText(out), "--", text });
        if (error.empty()) return "";
    }
    return error + ". Install eSpeak NG (the package espeak-ng) for the system voice";
}

#endif
