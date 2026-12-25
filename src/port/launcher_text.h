#pragma once
// The launcher's words in the player's language (translation/launcher.csv). The English text is the key and stays in
// the code: Tr("Load ROM") is that row's cell in the launcher's language, and the English itself when the row or the
// cell is missing. tools/text/check_launcher_text.py finds the calls that have no row, the rows nothing uses and the
// cells whose placeholders differ.
#include <initializer_list>
#include <string>

// marks a text that is translated where it is drawn (tables of constants), so the check finds it
#define PORT_TR_NOOP(text) text

namespace Port {

// The launcher's language: a column of translation/launcher.csv (en, es, jp, pt, de, ko, fr, it); any other is English.
void SetLauncherLanguage(const std::string& code);
const char* LauncherLanguage();

const char* Tr(const char* english);
// The same English word where a language needs two ("Save" the button and the file): `context` picks the row.
const char* TrC(const char* context, const char* english);

// Tr in `lang` rather than the launcher's language
std::string LauncherText(const char* english, const char* lang);

// Every character of `lang`'s column (the glyphs the launcher's font needs)
std::string LauncherTextColumn(const char* lang);

std::string FillText(const std::string& text, std::initializer_list<std::string> args);
inline std::string TextArg(const std::string& s) { return s; }
inline std::string TextArg(const char* s) { return s; }
inline std::string TextArg(long long n) { return std::to_string(n); }
inline std::string TextArg(int n) { return std::to_string(n); }
inline std::string TextArg(size_t n) { return std::to_string(n); }

// Tr with {0}, {1}... filled in; a translation may put them in another order
template <class... Args> std::string TrF(const char* english, const Args&... args) {
    return FillText(Tr(english), { TextArg(args)... });
}

} // namespace Port
