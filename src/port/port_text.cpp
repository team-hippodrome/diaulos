// The port's own strings (translation/port.csv, the table Stadion uses; enhancements.h Port_PortString) and the game's
// text as UTF-8 for the ImGui overlays (Port_TextToUtf8). The overlays read the English column; the launcher's
// language prompt reads the others (Port::PortString), and the announcer's subtitles the text language's
// (language_rom.cpp Port_SubtitleText).
#include "app_file.h"
#include "enhancements/enhancements.h"
#include "language_rom.h"

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

// the N64 font's ♂ / ♀ (checked in Nidoran's species names, text table 0)
#define PORT_TEXT_MALE 0xA9
#define PORT_TEXT_FEMALE 0xBE

// RFC 4180 rows (quoted cells may hold commas, doubled quotes and line breaks)
std::vector<std::vector<std::string>> Port::ParseCsv(const std::string& text) {
    std::vector<std::vector<std::string>> rows(1);
    std::string cell;
    bool quoted = false;
    for (size_t i = 0; i < text.size(); i++) {
        const char c = text[i];
        if (quoted) {
            if (c == '"' && i + 1 < text.size() && text[i + 1] == '"') {
                cell += '"';
                i++;
            } else if (c == '"') {
                quoted = false;
            } else {
                cell += c;
            }
        } else if (c == '"') {
            quoted = true;
        } else if (c == ',') {
            rows.back().push_back(cell);
            cell.clear();
        } else if (c == '\n' || c == '\r') {
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') i++;
            rows.back().push_back(cell);
            cell.clear();
            rows.emplace_back();
        } else {
            cell += c;
        }
    }
    if (!cell.empty() || !rows.back().empty()) rows.back().push_back(cell);
    if (rows.back().empty()) rows.pop_back();
    return rows;
}

namespace {

// id -> its cells (column index -> text), and the column of each language code
struct StringTable {
    std::map<std::string, std::vector<std::string>> rows;
    std::map<std::string, size_t> columns;
    size_t en = 1;
};

const StringTable& Table() {
    static StringTable table;
    static std::once_flag once;
    std::call_once(once, [] {
        std::string text, where;
        if (!Port::ReadAppFile("translation/port.csv", text, &where)) {
            fprintf(stderr, "[port text] %s not found: the port's strings show their ids\n", where.c_str());
            return;
        }
        auto rows = Port::ParseCsv(text);
        if (rows.empty()) return;
        for (size_t c = 0; c < rows[0].size(); c++) {
            table.columns[rows[0][c]] = c;
            if (rows[0][c] == "en") table.en = c;
        }
        for (size_t r = 1; r < rows.size(); r++) {
            if (!rows[r].empty()) table.rows[rows[r][0]] = std::move(rows[r]);
        }
    });
    return table;
}

} // namespace

extern "C" const char* Port_PortString(const char* id) {
    return Port::PortString(id != nullptr ? id : "", "en");
}

// The cell of `lang` (a port.csv column: en, es, jp, pt, de, ko, fr, it), the English one when it is empty
const char* Port::PortString(const char* id, const char* lang) {
    const StringTable& t = Table();
    auto it = t.rows.find(id);
    if (it == t.rows.end()) return id;
    const std::vector<std::string>& cells = it->second;
    auto col = t.columns.find(lang != nullptr ? lang : "en");
    if (col != t.columns.end() && col->first != "id" && col->first != "note" && col->second < cells.size() &&
        !cells[col->second].empty()) {
        return cells[col->second].c_str();
    }
    return t.en < cells.size() ? cells[t.en].c_str() : id;
}

// Row `id` without kanji, for the Japanese game's kana-only font: translation/port_kana.csv has the rows whose jp cell
// uses characters that font lacks, the others are the jp cell itself
const char* Port::KanaString(const char* id) {
    static std::map<std::string, std::string> kana;
    static std::once_flag once;
    std::call_once(once, [] {
        std::string text, where;
        if (!Port::ReadAppFile("translation/port_kana.csv", text, &where)) {
            fprintf(stderr, "[port text] %s not found: the port's kanji draw as ?\n", where.c_str());
            return;
        }
        for (auto& row : Port::ParseCsv(text)) { // id, kana, note
            if (row.size() > 1 && !row[1].empty()) kana[row[0]] = std::move(row[1]);
        }
    });
    auto it = kana.find(id);
    return it != kana.end() ? it->second.c_str() : PortString(id, "jp");
}

// The cell of `lang`, the English one when it is empty, nullptr when the row is missing or both are empty
const char* Port::FindPortString(const char* id, const char* lang) {
    const StringTable& t = Table();
    if (t.rows.find(id) == t.rows.end()) return nullptr;
    const char* s = PortString(id, lang);
    return s != nullptr && s[0] != '\0' ? s : nullptr;
}

// Every cell of `lang`'s column, one after another (the characters the game's text may need, language_rom.cpp). The
// announcer's subtitles are left out: they are drawn in the Unicode glyphs, never in the game's text.
std::string Port::PortStringColumn(const char* lang) {
    const StringTable& t = Table();
    std::string all;
    auto col = t.columns.find(lang != nullptr ? lang : "en");
    if (col == t.columns.end()) return all;
    for (const auto& row : t.rows) {
        if (row.first.rfind("SUBTITLE_", 0) == 0) continue;
        if (col->second < row.second.size()) all += row.second[col->second];
    }
    return all;
}

extern "C" int Port_TextToUtf8(const char* text, char* out, int size) {
    if (out == nullptr || size <= 0) return 0;
    int n = 0;
    for (const unsigned char* p = (const unsigned char*)(text != nullptr ? text : ""); *p != 0; p++) {
        uint32_t cp = *p;
        if (const uint32_t wide = Port_TextWideCodepoint(p[0], p[1])) {
            cp = wide;
            p++;
        } else if (cp == PORT_TEXT_MALE) {
            cp = 0x2642;
        } else if (cp == PORT_TEXT_FEMALE) {
            cp = 0x2640;
        } else if (cp == '\n') {
            cp = ' ';
        } else if (cp < 0x20 || (cp >= 0x7F && cp < 0xA0)) {
            cp = '?';
        } // (0xA0-0xFF: the font's Latin-1 letters, é in POKéMON)
        char buf[3];
        int len;
        if (cp < 0x80) {
            buf[0] = (char)cp;
            len = 1;
        } else if (cp < 0x800) {
            buf[0] = (char)(0xC0 | (cp >> 6));
            buf[1] = (char)(0x80 | (cp & 0x3F));
            len = 2;
        } else {
            buf[0] = (char)(0xE0 | (cp >> 12));
            buf[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
            buf[2] = (char)(0x80 | (cp & 0x3F));
            len = 3;
        }
        if (n + len >= size) break;
        memcpy(out + n, buf, (size_t)len);
        n += len;
    }
    out[n] = '\0';
    return n;
}
