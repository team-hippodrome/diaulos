// The port's own strings (translation/port.csv, the table Stadion uses; enhancements.h Port_PortString) and the game's
// text as UTF-8 for the ImGui overlays (Port_TextToUtf8). Only the English column is read for now: translations and
// subtitles are a later step.
#include "app_file.h"
#include "enhancements/enhancements.h"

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

namespace {

// RFC 4180 rows (quoted cells may hold commas, doubled quotes and line breaks)
std::vector<std::vector<std::string>> ParseCsvRows(const std::string& text) {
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

// id -> English cell
const std::map<std::string, std::string>& Strings() {
    static std::map<std::string, std::string> table;
    static std::once_flag once;
    std::call_once(once, [] {
        std::string text, where;
        if (!Port::ReadAppFile("translation/port.csv", text, &where)) {
            fprintf(stderr, "[port text] %s not found: the port's strings show their ids\n", where.c_str());
            return;
        }
        const auto rows = ParseCsvRows(text);
        if (rows.empty()) return;
        size_t en = 1;
        for (size_t c = 0; c < rows[0].size(); c++) {
            if (rows[0][c] == "en") en = c;
        }
        for (size_t r = 1; r < rows.size(); r++) {
            if (rows[r].size() > en) table[rows[r][0]] = rows[r][en];
        }
    });
    return table;
}

} // namespace

extern "C" const char* Port_PortString(const char* id) {
    const auto& t = Strings();
    auto it = t.find(id != nullptr ? id : "");
    return it != t.end() ? it->second.c_str() : id;
}

extern "C" int Port_TextToUtf8(const char* text, char* out, int size) {
    if (out == nullptr || size <= 0) return 0;
    int n = 0;
    for (const unsigned char* p = (const unsigned char*)(text != nullptr ? text : ""); *p != 0; p++) {
        uint32_t cp = *p;
        if (cp == PORT_TEXT_MALE) {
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
