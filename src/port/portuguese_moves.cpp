// The moves' Portuguese names in the Portuguese text (portuguese_moves.h)
#include "portuguese_moves.h"
#include "app_file.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <unordered_map>

namespace {

struct Move {
    std::string name; // UTF-8, in capitals
    bool feminine = false, plural = false;
};
std::vector<Move> gMoves;
std::unordered_map<std::string, int> gByEnglish; // capitals without spaces and hyphens -> index
std::map<std::string, std::string> gCells;       // cells written out whole: id -> text
size_t gLongest = 0;                             // the longest key of gByEnglish

bool IsUpper(char c) { return c >= 'A' && c <= 'Z'; }
bool IsLower(char c) { return c >= 'a' && c <= 'z'; }
char Capital(char c) { return IsLower(c) ? (char)(c - 0x20) : c; }

std::string Key(const std::string& name) {
    std::string key;
    for (char c : name) {
        if (c != ' ' && c != '-') key += Capital(c);
    }
    return key;
}

// Whether text[i] is part of a word: a letter or digit, or a byte of a Latin-1 letter (those of the dash U+2015 are not)
bool InWord(const std::string& text, size_t i) {
    if (i >= text.size()) return false;
    const unsigned char c = (unsigned char)text[i];
    if (c < 0x80) return isalnum(c) != 0;
    size_t start = i;
    while (start > 0 && ((unsigned char)text[start] & 0xC0) == 0x80) start--;
    return (unsigned char)text[start] == 0xC3;
}

// The move named at text[at], a word's start, and where its name ends; -1 for none. The longest name wins, and its words
// may be apart, joined or on two lines ("BUBBLEBEAM", "Bubble Beam"). `capitals`: all of it is in capitals, else the
// first letter of each word.
int MoveAt(const std::string& text, size_t at, bool capitals, size_t* end) {
    std::string key;
    int found = -1;
    for (size_t i = at; i < text.size() && key.size() < gLongest; i++) {
        const char c = text[i];
        if (c == ' ' || c == '-' || c == '\n') {
            if (!InWord(text, i - 1) || !InWord(text, i + 1)) break;
            continue;
        }
        const bool first = !InWord(text, i - 1);
        if (!IsUpper(c) && !(c >= '0' && c <= '9') && !(IsLower(c) && !capitals && !first)) break;
        key += Capital(c);
        if (InWord(text, i + 1)) continue;
        if (auto it = gByEnglish.find(key); it != gByEnglish.end()) {
            found = it->second;
            *end = i + 1;
        }
    }
    // (not the first half of a name such as SLASH-SAND)
    return found >= 0 && text[*end] == '-' && InWord(text, *end + 1) ? -1 : found;
}

// Words that agree with the move after or before them, masculine and feminine
constexpr const char* kArticles[][2] = {
    { "o", "a" },       { "um", "uma" },      { "do", "da" },         { "no", "na" },     { "ao", "à" },
    { "pelo", "pela" }, { "meu", "minha" },   { "seu", "sua" },       { "esse", "essa" }, { "este", "esta" },
    { "desse", "dessa" }, { "aquele", "aquela" }, { "nesse", "nessa" }, { "belo", "bela" }, { "bom", "boa" },
};
constexpr const char* kAdjectives[][2] = {
    { "afiado", "afiada" },         { "arriscado", "arriscada" },     { "arrasador", "arrasadora" },
    { "assustador", "assustadora" }, { "devastador", "devastadora" }, { "doloroso", "dolorosa" },
    { "furioso", "furiosa" },       { "gelado", "gelada" },           { "grudento", "grudenta" },
    { "intimidador", "intimidadora" }, { "nocivo", "nociva" },        { "pegajoso", "pegajosa" },
    { "pesado", "pesada" },         { "tóxico", "tóxica" },           { "traiçoeiro", "traiçoeira" },
    { "voador", "voadora" },
};

// `word` in the other gender by `pairs` (its first letter's case kept), "" when it is not one or already is
template <size_t N> std::string Agree(const std::string& word, const char* const (&pairs)[N][2], bool feminine) {
    if (word.empty()) return "";
    std::string small = word;
    if (IsUpper(small[0])) small[0] = (char)(small[0] + 0x20);
    for (const auto& pair : pairs) {
        if (small == pair[feminine ? 0 : 1]) {
            std::string out = pair[feminine ? 1 : 0];
            if (IsUpper(word[0])) out = out == "à" ? "À" : (char)Capital(out[0]) + out.substr(1);
            return out;
        }
    }
    return "";
}

// "GOLPE DE CARATÊ" as "Golpe de Caratê"
std::string TitleCase(const std::string& name) {
    std::string out;
    for (size_t i = 0; i < name.size();) {
        const size_t end = std::min(name.find_first_of(" -", i), name.size());
        std::string word = name.substr(i, end - i);
        const bool small = i > 0 && (word == "DE" || word == "DO" || word == "DA" || word == "DAS");
        for (size_t k = 0; k < word.size(); k++) {
            const bool first = k == 0 || (k == 2 && word[1] == '\'');
            if (IsUpper(word[k]) && (small || !first || (k == 0 && word.size() > 1 && word[1] == '\''))) {
                word[k] = (char)(word[k] + 0x20);
            } else if (k > 0 && (unsigned char)word[k - 1] == 0xC3 && k > 1) { // Latin-1 capitals: C3 80-9E
                word[k] = (char)(word[k] + 0x20);
            }
        }
        out += word;
        if (end < name.size()) out += name[end];
        i = end + 1;
    }
    return out;
}

size_t Width(const std::string& line) {
    size_t n = 0;
    bool markup = false;
    for (unsigned char c : line) {
        if (c == '<') markup = true;
        if (!markup && (c & 0xC0) != 0x80) n++;
        if (c == '>') markup = false;
    }
    return n;
}

std::vector<std::string> Lines(const std::string& text) {
    std::vector<std::string> lines(1);
    for (char c : text) {
        if (c == '\n') lines.emplace_back();
        else lines.back() += c;
    }
    return lines;
}

// Breaks the lines wider than `width` again: their last words go to the line below, or to the line above when that keeps
// the number of lines.
std::string Break(const std::string& text, size_t width) {
    const std::vector<std::string> original = Lines(text);
    std::vector<std::string> lines = original;
    for (size_t i = 0; i < lines.size(); i++) {
        while (Width(lines[i]) > width) {
            const size_t space = lines[i].rfind(' ');
            if (space == std::string::npos || space == 0 || lines[i].find('>', space) != std::string::npos) break;
            const std::string word = lines[i].substr(space + 1);
            lines[i].resize(space);
            if (word.empty()) continue;
            if (i + 1 == lines.size()) lines.emplace_back(word);
            else lines[i + 1] = lines[i + 1].empty() ? word : word + ' ' + lines[i + 1];
        }
    }
    if (lines.size() > original.size()) { // all of it as full as it goes
        std::vector<std::string> full(1);
        for (const std::string& line : original) {
            for (size_t at = 0; at < line.size();) {
                const size_t end = std::min(line.find(' ', at), line.size());
                const std::string word = line.substr(at, end - at);
                at = end + 1;
                if (word.empty()) continue;
                if (!full.back().empty() && Width(full.back()) + 1 + Width(word) > width) full.emplace_back();
                full.back() += (full.back().empty() ? "" : " ") + word;
            }
        }
        if (full.size() <= original.size() && text.find('<') == std::string::npos) lines = full;
    }
    std::string out = lines[0];
    for (size_t i = 1; i < lines.size(); i++) out += '\n' + lines[i];
    return out;
}

std::string Replace(const std::string& text, bool capitals) {
    std::string out;
    for (size_t i = 0; i < text.size();) {
        if (text[i] == '<') { // markup
            const size_t end = text.find('>', i);
            if (end == std::string::npos) return out + text.substr(i);
            out += text.substr(i, end + 1 - i);
            i = end + 1;
            continue;
        }
        size_t end = 0;
        const bool start = IsUpper(text[i]) && (i == 0 || (!InWord(text, i - 1) && text[i - 1] != '\\' &&
                                                           !(text[i - 1] == '-' && i > 1 && InWord(text, i - 2))));
        const int index = start ? MoveAt(text, i, capitals, &end) : -1;
        if (index < 0 || gMoves[index].name.empty()) {
            out += text[i++];
            continue;
        }
        const Move& move = gMoves[index];
        // the articles before it ("do meu "), markup between them left alone
        for (size_t stop = out.size(); stop > 0;) {
            while (stop > 0 && (out[stop - 1] == ' ' || out[stop - 1] == '\n' || out[stop - 1] == '>')) {
                stop = out[stop - 1] == '>' ? std::min(out.rfind('<', stop - 1), stop - 1) : stop - 1;
            }
            size_t word = stop;
            while (word > 0 && InWord(out, word - 1)) word--;
            if (stop == word || stop == out.size()) break;
            const std::string old = out.substr(word, stop - word);
            std::string article = Agree(old, kArticles, move.feminine);
            if (article.empty() && Agree(old, kArticles, !move.feminine).empty()) break;
            if (move.plural && !article.empty() && article != "Um" && article != "um") article += 's';
            if (!article.empty()) out.replace(word, stop - word, article);
            stop = word;
        }
        std::string name = capitals ? move.name : TitleCase(move.name);
        // a name that went over a line's end still does
        const size_t line = text.find('\n', i);
        if (line < end) {
            const size_t space = name.find(' ');
            if (space != std::string::npos) name[space] = '\n';
            else name += '\n';
            if (space == std::string::npos && end < text.size() && text[end] == ' ') end++;
        }
        out += name;
        i = end;
        // the adjective after it
        if (i < text.size() && text[i] == ' ') {
            size_t last = i + 1;
            while (InWord(text, last)) last++;
            const std::string adjective = Agree(text.substr(i + 1, last - i - 1), kAdjectives, move.feminine);
            if (!adjective.empty()) {
                out += ' ' + adjective;
                i = last;
            }
        }
    }
    return out;
}

} // namespace

bool Port::LoadPortugueseMoves(const std::vector<std::string>& english) {
    std::string text, where;
    if (!ReadAppFile("translation/pt_moves.csv", text, &where)) {
        fprintf(stderr, "[language] %s not found: the moves keep their English names in Portuguese\n", where.c_str());
        return false;
    }
    gMoves.assign(english.size(), {});
    gByEnglish.clear();
    gCells.clear();
    for (const auto& row : ParseCsv(text)) { // id, pt, gender, also
        if (row.size() < 4 || row[0] == "id") continue;
        if (row[0].rfind("T006_", 0) != 0) {
            gCells[row[0]] = row[1];
            continue;
        }
        const size_t index = strtoul(row[0].c_str() + 5, nullptr, 10);
        if (index >= gMoves.size()) continue;
        gMoves[index] = { row[1], row[2][0] == 'f', row[2].size() > 1 };
        for (const std::string& name : { english[index], row[3] }) {
            if (name.empty()) continue;
            const std::string key = Key(name);
            gByEnglish[key] = (int)index;
            gLongest = std::max(gLongest, key.size());
        }
    }
    return true;
}

std::string Port::PortugueseMoveName(int index) {
    return index >= 0 && index < (int)gMoves.size() ? gMoves[index].name : "";
}

std::string Port::PortugueseMovesInCell(const std::string& id, const std::string& text, size_t width) {
    if (auto it = gCells.find(id); it != gCells.end()) return it->second;
    const std::string out = Replace(text, true);
    return out == text ? text : Break(out, std::max(width, WidestLine(text)));
}

std::string Port::PortugueseMovesInSubtitle(const std::string& id, const std::string& text) {
    if (auto it = gCells.find(id); it != gCells.end()) return it->second;
    return Replace(text, false);
}

size_t Port::WidestLine(const std::string& text) {
    size_t widest = 0;
    for (const std::string& line : Lines(text)) widest = std::max(widest, Width(line));
    return widest;
}
