// The system's preferred languages and the supported one they come to (system_language.h)
#include "system_language.h"
#include "hippodrome/language_prompt.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#endif
#ifdef __ANDROID__
#include <jni.h>
#endif

namespace {

// Languages without a translation here whose speakers can use one that has: every one-way match to a supported
// language other than English in Unicode CLDR's language distance data (UTS #35 part 1, "Language Matching";
// common/supplemental/languageInfo.xml, languageMatches type="written_new").
struct LanguageMatch {
    const char* desired;
    const char* supported;
};
constexpr LanguageMatch kCldrMatches[] = {
    { "gsw", "de" }, { "lb", "de" },  { "rm", "de" },
    { "ay", "es" },  { "ca", "es" },  { "eu", "es" }, { "gl", "es" }, { "gn", "es" }, { "qu", "es" },
    { "br", "fr" },  { "co", "fr" },  { "crs", "fr" }, { "ht", "fr" }, { "kg", "fr" }, { "ln", "fr" },
    { "lua", "fr" }, { "mg", "fr" },  { "oc", "fr" }, { "rn", "fr" }, { "rw", "fr" }, { "wo", "fr" },
    { "la", "it" },  { "scn", "it" },
};

// "ca" of "ca_ES.UTF-8@valencia"
std::string LanguageSubtag(const std::string& locale) {
    std::string tag = locale.substr(0, locale.find_first_of("_-.@"));
    for (char& c : tag) {
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    }
    return tag;
}

void Split(const std::string& list, const char* separators, std::vector<std::string>& out) {
    for (size_t at = 0; at <= list.size();) {
        const size_t end = std::min(list.find_first_of(separators, at), list.size());
        if (end > at) out.push_back(list.substr(at, end - at));
        at = end + 1;
    }
}

#ifdef _WIN32
// Settings > Time & language > Preferred languages, in its order (what GlobalizationPreferences.Languages returns).
// SDL asks GetUserPreferredUILanguages, which only knows the languages Windows itself can be displayed in.
void WindowsLanguages(std::vector<std::string>& out) {
    wchar_t names[1024];
    DWORD bytes = sizeof names;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Control Panel\\International\\User Profile", L"Languages",
                     RRF_RT_REG_MULTI_SZ, nullptr, names, &bytes) != ERROR_SUCCESS) {
        return;
    }
    for (const wchar_t* name = names; *name != L'\0'; name += wcslen(name) + 1) {
        std::string tag;
        for (const wchar_t* c = name; *c != L'\0'; c++) tag += *c < 0x80 ? (char)*c : '?';
        out.push_back(tag);
    }
}
#endif

#ifdef __ANDROID__
// LocaleList.getDefault().toLanguageTags(): "ca-ES,es-ES,en-US". SDL returns the first one only.
void AndroidLanguages(std::vector<std::string>& out) {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    if (env == nullptr || env->PushLocalFrame(8) != 0) return;
    if (jclass list = env->FindClass("android/os/LocaleList")) {
        const jmethodID getDefault = env->GetStaticMethodID(list, "getDefault", "()Landroid/os/LocaleList;");
        const jmethodID toTags = env->GetMethodID(list, "toLanguageTags", "()Ljava/lang/String;");
        jobject locales = getDefault && toTags ? env->CallStaticObjectMethod(list, getDefault) : nullptr;
        auto tags = locales ? static_cast<jstring>(env->CallObjectMethod(locales, toTags)) : nullptr;
        if (const char* text = tags ? env->GetStringUTFChars(tags, nullptr) : nullptr) {
            Split(text, ",", out);
            env->ReleaseStringUTFChars(tags, text);
        }
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->PopLocalFrame(nullptr);
}
#endif

#if defined(__linux__) && !defined(__ANDROID__)
// gettext's order: the list in LANGUAGE, then the locale the messages are in (LC_ALL, LC_MESSAGES or LANG, the first
// that is set); LANGUAGE does not count in the C locale. SDL puts LANG before LANGUAGE and leaves the LC_ ones out.
void LinuxLanguages(std::vector<std::string>& out) {
    std::string locale;
    for (const char* name : { "LC_ALL", "LC_MESSAGES", "LANG" }) {
        const char* value = getenv(name);
        if (value != nullptr && value[0] != '\0') {
            locale = value;
            break;
        }
    }
    const std::string language = LanguageSubtag(locale);
    if (language.empty() || language == "c" || language == "posix") return;
    if (const char* list = getenv("LANGUAGE")) Split(list, ":", out);
    out.push_back(locale);
}
#endif

} // namespace

std::vector<std::string> Port::PreferredLocales() {
    std::vector<std::string> locales;
#if defined(_WIN32)
    WindowsLanguages(locales);
#elif defined(__ANDROID__)
    AndroidLanguages(locales);
#elif defined(__linux__)
    LinuxLanguages(locales);
#endif
    if (!locales.empty()) return locales;
    int count = 0;
    SDL_Locale** found = SDL_GetPreferredLocales(&count); // (macOS: the whole ordered list)
    for (int i = 0; found != nullptr && i < count; i++) {
        if (found[i] != nullptr && found[i]->language != nullptr) locales.push_back(found[i]->language);
    }
    SDL_free(found);
    return locales;
}

std::string Port::SupportedLanguage(const std::vector<std::string>& locales) {
    for (const std::string& locale : locales) {
        const char* code = hu_language_from_locale(locale.c_str());
        if (code[0] != '\0') return code;
    }
    for (const std::string& locale : locales) {
        const std::string language = LanguageSubtag(locale);
        for (const LanguageMatch& match : kCldrMatches) {
            if (language == match.desired) return match.supported;
        }
    }
    return "";
}

const std::string& Port::SystemLanguage() {
    static const std::string language = [] {
        std::vector<std::string> locales;
        if (const char* forced = getenv("PORT_LOCALE")) {
            Split(forced, ",", locales);
        } else {
            locales = PreferredLocales();
        }
        return SupportedLanguage(locales);
    }();
    return language;
}
