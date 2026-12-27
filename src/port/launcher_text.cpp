// translation/launcher.csv and rules.csv: the launcher's text in every supported language (launcher_text.h)
#include "launcher_text.h"
#include "app_file.h"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace {

struct LauncherTable {
    std::vector<std::string> header;                                // context, en, es, jp, pt, de, ko, fr, it, note
    std::unordered_map<std::string, std::vector<std::string>> rows; // RowKey -> cells
    size_t Column(const char* name) const {
        for (size_t c = 0; c < header.size(); c++) {
            if (header[c] == name) return c;
        }
        return 0; // (the context column: never a language)
    }
};

std::string RowKey(const std::string& context, const std::string& english) {
    return context + '\x1f' + english;
}

const LauncherTable& Table() {
    static LauncherTable table;
    static std::once_flag once;
    std::call_once(once, [] {
        for (const char* file : { "translation/launcher.csv", "translation/rules.csv" }) { // (the same columns)
            std::string text, where;
            if (!Port::ReadAppFile(file, text, &where)) {
                fprintf(stderr, "[launcher] %s not found: its text is in English\n", where.c_str());
                continue;
            }
            auto rows = Port::ParseCsv(text);
            if (rows.empty()) continue;
            table.header = rows[0];
            const size_t en = table.Column("en");
            for (size_t r = 1; r < rows.size(); r++) {
                if (rows[r].size() <= en) continue;
                const std::string key = RowKey(rows[r][0], rows[r][en]);
                table.rows[key] = std::move(rows[r]);
            }
        }
    });
    return table;
}

constexpr const char* kLanguages[] = { "en", "es", "jp", "pt", "de", "ko", "fr", "it" };
std::atomic<const char*> gLanguage{ kLanguages[0] };

} // namespace

void Port::SetLauncherLanguage(const std::string& code) {
    const char* language = kLanguages[0];
    for (const char* l : kLanguages) {
        if (code == l) language = l;
    }
    gLanguage = language;
}

const char* Port::LauncherLanguage() {
    return gLanguage;
}

// the cell of (context, english) in `language`, the English when there is none
static const char* Lookup(const char* context, const char* english, const char* language) {
    const LauncherTable& t = Table();
    const auto row = t.rows.find(RowKey(context, english));
    if (row == t.rows.end()) return english;
    const size_t c = t.Column(language);
    return c > 0 && c < row->second.size() && !row->second[c].empty() ? row->second[c].c_str() : english;
}

const char* Port::TrC(const char* context, const char* english) {
    const char* language = gLanguage;
    return language == kLanguages[0] || english[0] == '\0' ? english : Lookup(context, english, language);
}

std::string Port::LauncherText(const char* english, const char* lang) {
    return Lookup("", english, lang);
}

const char* Port::Tr(const char* english) {
    return TrC("", english);
}

std::string Port::LauncherTextColumn(const char* lang) {
    const LauncherTable& t = Table();
    const size_t c = t.Column(lang);
    std::string all;
    if (c == 0) return all;
    for (const auto& [key, cells] : t.rows) {
        if (c < cells.size()) all += cells[c];
    }
    return all;
}

std::string Port::FillText(const std::string& text, std::initializer_list<std::string> args) {
    std::string out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '{' && i + 2 < text.size() && text[i + 2] == '}' && text[i + 1] >= '0' &&
            (size_t)(text[i + 1] - '0') < args.size()) {
            out += args.begin()[text[i + 1] - '0'];
            i += 2;
        } else {
            out += text[i];
        }
    }
    return out;
}
