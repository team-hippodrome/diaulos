// The language ROM (language_rom.h): a European ROM whose text, worded pictures and announcer replace the US ones.
#include "language_rom.h"
#include "text_glyphs.h"
#include "announcer_voice.h"
#include "data_lift.h"
#include "european_rom.h"
#include "file_io.h"
#include "rom_check.h"
#include "app_file.h"
#include "portuguese_moves.h"
#include "Engine.h"

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <vector>

namespace Port {
const char* PortString(const char* id, const char* lang); // port_text.cpp
const char* FindPortString(const char* id, const char* lang);
std::string PortStringColumn(const char* lang);           // port_text.cpp
const char* KanaString(const char* id);
}
extern "C" int CVarGetInteger(const char* name, int defaultValue);
extern "C" void CVarSetInteger(const char* name, int value);

namespace {

// Where a European ROM keeps what the port takes from it (tools/lang_rom/find_addrs.py prints these from the ROM).
// Table addresses are ROM offsets of the resident image's copies; bases are the cartridge addresses the audio tables'
// entries count from.
struct LanguageRomInfo {
    const char* code;
    const char* sha1;
    uint32_t romTable;     // 19 words (the US ROM's D_437620)
    uint32_t fontTable;    // sound font table (US 0x80085D60)
    uint32_t sampleTable;  // sample bank table (US 0x80086330)
    uint32_t seqTable;     // sequence table (US 0x80086420)
    uint32_t seqFontTable; // sequence -> sound fonts (US 0x80086CC0)
    uint32_t seqBase;      // US D_14D6660
    uint32_t fontBase;     // US D_4AD450
    uint32_t sampleBase;   // US D_50F7E0
    // The Game Boy character table used without a Game Boy cartridge (615D0.c D_80097680, set by GbText_SelectDefaultCharTable
    // from Game_GetLanguageMode's mode): the US ROM starts at the English one (D_80097380); the European ROMs start at
    // D_80097480 (modes 2, 3: French, German) or D_80097580 (modes 4, 5: Italian, Spanish). With the English table a
    // name with an accent (the Spanish ROM's trainer "ROLAN" with an acute A) is not found, and GbText_EncodeChar loops
    // forever when the battle starts.
    uint32_t gbCharTable;
    // the announcer's comment candidate lists (290C0.c D_80091B90) in this ROM: ROM offset of its copy
    uint32_t commentLists;
    // the name order tables (74020.c, the US ROM's D_8009F87F and the seven after it, kNameOrders) in this ROM: ROM
    // offset of its copy of the first, the others at the US distances from it (a pair found elsewhere fails the check
    // and stays the US one). 0: the order follows the names.
    uint32_t nameOrders = 0;
    // the item order's two tables (US D_8009FC77, D_8009FD73) in this ROM where they are not at the US distances (the
    // Japanese ROM's are 0x100 apart, not 0xFC): ROM offsets of byRank and rankOf, 0 for the US distances
    uint32_t itemOrder[2] = { 0, 0 };
    // the font header and font archive (the US ROM's D_437670, D_437750, D_446E30), when the ROM's fonts replace the
    // US ones (0: the US fonts). The Japanese fonts have the kana; their header's mode 0 makes the US code read text as
    // EUC-JP (47580.c Font_GetJisGlyphIndex and the two-byte branches of the draw loops, left in the US build).
    uint32_t fontHeader = 0, fontArchive = 0, fontEnd = 0;
};

constexpr LanguageRomInfo kLanguageRoms[] = {
    // Pokemon Stadium 2 (Spain), NP3S
    { "es", "ab1cdf753bed70487923ea3129278e45d6325773", 0x4385A0, 0x86C80, 0x87250, 0x87340, 0x87BE0, 0x14376F0,
      0x4AE3D0, 0x510760, 0x80097580, 0x92AB0, 0xA079F },
    // Pokemon Stadium 2 (France), NP3F
    { "fr", "d7e13535b671024a92822db01507e87bd42f68ec", 0x438290, 0x86A80, 0x87050, 0x87140, 0x879E0, 0x140F9F0,
      0x4AE0C0, 0x510450, 0x80097480, 0x928B0, 0xA059F },
    // Pokemon Stadium 2 (Germany), NP3D
    { "de", "6de05180d77e73dcf32d57af7c8c1529c7acda59", 0x438440, 0x86BC0, 0x87190, 0x87280, 0x87B20, 0x149F4B0,
      0x4AE270, 0x510600, 0x80097480, 0x929F0, 0xA06BF },
    // Pokemon Stadium 2 (Italy), NP3I
    { "it", "4926db649c76521f61ae51c13e452a2c8001354c", 0x4385C0, 0x86CA0, 0x87270, 0x87360, 0x87C00, 0x1366F60,
      0x4AE3F0, 0x510780, 0x80097580, 0x92AD0, 0xA07BF },
    // Pokemon Stadium 2 (Japan), NP3J ("jp": translation/port.csv's column): text, worded pictures and fonts, and the
    // announcer (its font and bank tables give fonts 5, 6, 8 the US offsets and sizes; its comment lists are the US
    // ones but for one extra line; the sequence tables are not used). The Game Boy character table stays the US one.
    { "jp", "05682e60b13479ca1c54656e5a5b1ee6d099c1a4", 0x436470, 0x88240, 0x88810, 0, 0, 0, 0x4C1C80, 0x5240A0,
      0x80097380, 0x94070, 0xA1C5F,
      { 0xA2057, 0xA2157 }, 0x4364C0, 0x4365F0, 0x45B640 },
};

constexpr uint32_t kGbCharTablePointer = 0x80097680; // D_80097680
constexpr uint32_t kCommentLists = 0x80091B90;       // D_80091B90
constexpr uint32_t kCommentListsSize = 0x588;
constexpr uint32_t kCommentListsStart = 0x10; // the lists follow the root {calls, first node} and one node

// ROM table entries taken from the language ROM: the archives whose files differ between the US and European ROMs,
// with the same number of files (so the US code finds the same file at the same index): 1 textures (4CC20.c
// RM_TEXTURES: menu signs and other pictures with words on them), 2 the text archive (RM_TEXT), 3, 8 (RM_IMAGES),
// 11 (the Gym Leader Castle, team entry and battle prep archive) and 13. Entry 12 holds relocatable model
// code. My Room reads those descriptors with the US layout, so it uses the US models. Entry 9 is read by
// offsets kept in code (the Game Boy Tower, the menu widgets), so it stays the US one.
constexpr int kRomTableEntries[] = { 1, 2, 3, 8, 11, 13 };

// The AI translation (translation/en.csv, one column): the US text archive rebuilt with its strings, seen at cartridge
// offset PORT_TEXT_ARCHIVE_BASE
constexpr uint32_t kUsTextArchive = 0x1D70000; // the US ROM table's entry 2
constexpr int kTextTables = 331;
std::vector<uint8_t> gTextArchive;

// Mobile Stadium's How to play photos: the US and European ROMs ship ROM table entry 13's files 55-58 as blank black
// JPEGs; only the Japanese ROM has the pictures (its Crystal menu with MOBILE STADIUM, the "load the data?" screen,
// the Mobile System GB screen and a battle demo). With a Japanese ROM beside the US one and no Japanese language ROM
// loaded, entry 13 is seen at PORT_PICTURE_ARCHIVE_BASE: the archive the game would read (header and file table) with
// its other files pointed back where they are, then the Japanese ROM's four pictures
constexpr int kPictureEntry = 13;
constexpr int kHowToPlayPictures[] = { 55, 56, 57, 58 };
constexpr uint32_t kUsRomTable = 0x437620; // D_80124D00's copy in the US ROM (36220.c)
std::vector<uint8_t> gPictureArchive;

// My Room's decorations that only the Japanese ROM draws: entry 12 (the models) is seen at PORT_MODEL_ARCHIVE_BASE with
// the two Japanese posters, the Famicom and the Super Famicom after its own files, and the two texture files with their list
// pictures (src/port/enhancements/japanese_decor.c)
constexpr int kModelEntry = 12;
constexpr int kTextureEntry = 1;
struct ExtraModelFile {
    int entry; // the Japanese ROM table's entry
    int file;
};
constexpr ExtraModelFile kJapaneseDecorations[] = { { kModelEntry, 0x13 },   { kModelEntry, 0x14 },
                                                    { kModelEntry, 0x2A },   { kModelEntry, 0x0B },
                                                    { kTextureEntry, 0xE7 }, { kTextureEntry, 0xE9 } };
std::vector<uint8_t> gModelArchive;
std::string gTextLang;

std::vector<uint8_t> gLangRom;
const LanguageRomInfo* gLang = nullptr;

// The game draws with a language ROM's Japanese font (EUC-JP text, 47580.c mode 0)
bool JapaneseFont() {
    return gLang != nullptr && gLang->fontHeader != 0;
}

uint32_t Be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}
uint16_t Be16(const uint8_t* p) {
    return (uint16_t)((p[0] << 8) | p[1]);
}

// The byte size of a big-endian audio table (header and entries) at p
size_t AudioTableSize(const uint8_t* p) {
    return 16 + 16 * (size_t)(int16_t)Be16(p);
}

// The byte size of a big-endian sequence-to-fonts table for `count` sequences: a u16 offset per sequence, then the
// lists (a count byte and that many font ids) the offsets point at
size_t SeqFontTableSize(const uint8_t* p, size_t limit, int count) {
    size_t end = (size_t)count * 2;
    for (int i = 0; i < count; i++) {
        size_t at = Be16(p + i * 2);
        if (at >= limit) {
            return 0;
        }
        end = std::max(end, at + 1 + p[at]);
    }
    return end;
}

} // namespace

namespace {

void PutBe32(std::vector<uint8_t>& v, size_t at, uint32_t x) {
    v[at] = (uint8_t)(x >> 24);
    v[at + 1] = (uint8_t)(x >> 16);
    v[at + 2] = (uint8_t)(x >> 8);
    v[at + 3] = (uint8_t)x;
}

// Languages whose text is drawn in the Unicode glyphs (text_glyphs.cpp: Unifont or Pop) instead of the game font:
// Portuguese (the font lacks Ã and Õ), Japanese and Korean (no kana, kanji or Hangul in the US font)
bool IsGlyphLanguage(const std::string& code) {
    return code == "pt" || code == "jp" || code == "ko";
}

// Characters past Latin-1 in the rebuilt text: two bytes each, a lead byte kWideLead.. (bytes the US font maps to no
// glyph and its text never uses) and a trail byte 0x80-0xFF, so no byte of one is ASCII ('<', '>', '%', '\n' and
// the space keep their meaning to the game's markup, printf and line code) and a name of five such characters fits
// the ten bytes the game keeps for a name. The code is the character's index in gWide: first every language's name
// and the Options' Language label (drawn whatever the language), then the current language's characters.
constexpr uint8_t kWideLead = 0x81;
constexpr int kWideMax = (0x90 - kWideLead) * 0x80;
std::vector<uint32_t> gWide;
std::map<uint32_t, int> gWideIndex;

std::string Utf8(uint32_t cp) {
    std::string out;
    if (cp < 0x80) out += (char)cp;
    else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
    else if (cp < 0x10000) {
        out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F));
    } else {
        out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3F));
        out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F));
    }
    return out;
}

uint32_t NextCodepoint(const std::string& s, size_t& i) {
    const unsigned char c = (unsigned char)s[i];
    uint32_t cp = c;
    int len = 1;
    if (c >= 0xF0) { cp = c & 0x07; len = 4; }
    else if (c >= 0xE0) { cp = c & 0x0F; len = 3; }
    else if (c >= 0xC0) { cp = c & 0x1F; len = 2; }
    for (int k = 1; k < len && i + k < s.size(); k++) cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3F);
    i += len;
    return cp;
}

void AddWide(const std::string& utf8) {
    for (size_t i = 0; i < utf8.size();) {
        const uint32_t cp = NextCodepoint(utf8, i);
        if (cp > 0xFF && cp != 0x2640 && cp != 0x2642 && !gWideIndex.count(cp) && (int)gWide.size() < kWideMax) {
            gWideIndex[cp] = (int)gWide.size();
            gWide.push_back(cp);
        }
    }
}

// ---- text for the Japanese ROM's code path (EUC-JP, 47580.c mode 0) ---------------------------------------------------
//
// The Japanese game writes everything in kana. The player picks (the launcher's prompt, gPort.JapaneseText) between
// that, in the game's own font, and kanji: the ROM's text then takes translation/kanji.csv's spelling and all of it is
// drawn in the Unicode glyphs, as the game's font has no kanji. The port's own strings follow: port_kana.csv or
// port.csv's jp column.
bool gKanji = false;

// JIS X 0208 row 1 (EUC-JP 0xA1A1-0xA1FE)
constexpr char32_t kJisSymbols[] =
    U"　、。，．・：；？！゛゜´｀¨＾￣＿ヽヾゝゞ〃仝々〆〇ー―‐／＼〜‖｜…‥‘’“”（）〔〕［］｛｝〈〉《》「」『』【】＋−±×÷＝≠＜＞≦≧∞∴♂♀°′″℃￥＄¢£％＃＆＊＠§☆★○●◎◇";
static_assert(std::size(kJisSymbols) == 94 + 1);

// Kanji get codes of the port's own in the EUC-JP kanji rows (two bytes, 0xB0-0xFC then 0xA1-0xFE), in the order they
// are first used: no JIS table is needed, since nothing but the port draws them. The two the ROM's own text has
// (欠番) keep their real codes.
constexpr uint8_t kKanjiLead = 0xB0;
constexpr int kKanjiMax = (0xFD - kKanjiLead) * 94;
constexpr int KanjiCode(int euc) {
    return ((euc >> 8) - kKanjiLead) * 94 + (euc & 0xFF) - 0xA1;
}
constexpr std::pair<int, uint32_t> kRomKanji[] = { { KanjiCode(0xB7E7), U'欠' }, { KanjiCode(0xC8D6), U'番' } };
std::vector<uint32_t> gKanjiChars;
std::map<uint32_t, int> gKanjiIndex;

void ResetKanji() {
    gKanjiChars.clear();
    gKanjiIndex.clear();
    for (const auto& [index, cp] : kRomKanji) gKanjiIndex[cp] = index;
}

// The two-byte EUC-JP code of `cp`, 0 when the Japanese text cannot have it
int EucCode(uint32_t cp) {
    if (cp >= 0x3041 && cp <= 0x3093) return 0xA4A1 + (int)(cp - 0x3041); // hiragana
    if (cp >= 0x30A1 && cp <= 0x30F6) return 0xA5A1 + (int)(cp - 0x30A1); // katakana
    if ((cp >= 0xFF10 && cp <= 0xFF19) || (cp >= 0xFF21 && cp <= 0xFF3A) || (cp >= 0xFF41 && cp <= 0xFF5A)) {
        return 0xA3B0 + (int)(cp - 0xFF10); // full-width digits and letters
    }
    for (int i = 0; i < 94; i++) {
        if (kJisSymbols[i] == cp) return 0xA1A1 + i;
    }
    if (!gKanji) return 0;
    auto it = gKanjiIndex.find(cp);
    if (it == gKanjiIndex.end()) {
        auto reserved = [](int index) {
            return std::any_of(std::begin(kRomKanji), std::end(kRomKanji), [&](const auto& k) { return k.first == index; });
        };
        while (reserved((int)gKanjiChars.size())) gKanjiChars.push_back(0);
        if ((int)gKanjiChars.size() >= kKanjiMax) return 0;
        it = gKanjiIndex.emplace(cp, (int)gKanjiChars.size()).first;
        gKanjiChars.push_back(cp);
    }
    return ((kKanjiLead + it->second / 94) << 8) | (0xA1 + it->second % 94);
}

// UTF-8 as the Japanese game's text: ASCII and two-byte EUC-JP characters, '?' for one it cannot have
std::string EncodeJapanese(const std::string& utf8) {
    std::string out;
    for (size_t i = 0; i < utf8.size();) {
        const uint32_t cp = NextCodepoint(utf8, i);
        const int code = cp < 0x80 ? (int)cp : EucCode(cp);
        if (code > 0xFF) out += (char)(code >> 8);
        out += code != 0 ? (char)code : '?';
    }
    return out;
}

// A translation cell (UTF-8, translation/README.md's format) as the western ROMs' text bytes: Latin-1, the font's
// ♀ 0xBE and ♂ 0xA9, \xNN for a raw byte, and two bytes (gWide) for a character past Latin-1 the Unicode glyphs draw.
// For the languages the game font draws, letters it has no glyph for are spelled with ones it has: Œ as OE, the ―
// dash as -, Portuguese Ã and Õ without the tilde. `measure`: every character past Latin-1 counts as two bytes (the
// longest it can be), for the archive's layout.
std::string EncodeCell(const std::string& cell, bool glyphs, bool measure = false) {
    std::string out;
    for (size_t i = 0; i < cell.size();) {
        const unsigned char c = (unsigned char)cell[i];
        if (c == '\\' && i + 3 < cell.size() && cell[i + 1] == 'x' && isxdigit((unsigned char)cell[i + 2]) &&
            isxdigit((unsigned char)cell[i + 3])) {
            out += (char)strtol(cell.substr(i + 2, 2).c_str(), nullptr, 16);
            i += 4;
            continue;
        }
        const uint32_t cp = NextCodepoint(cell, i);
        if (cp == 0x2640) out += (char)0xBE;
        else if (cp == 0x2642) out += (char)0xA9;
        else if (cp < 0x100 && (glyphs || (cp != 0xC3 && cp != 0xD5 && cp != 0xE3 && cp != 0xF5))) out += (char)cp;
        else if (cp == 0xC3 || cp == 0xD5) out += cp == 0xC3 ? 'A' : 'O'; // (Ã Õ ã õ: no glyph in the font)
        else if (cp == 0xE3 || cp == 0xF5) out += cp == 0xE3 ? 'a' : 'o';
        else if (!glyphs && cp == 0x0152) out += "OE";
        else if (!glyphs && cp == 0x0153) out += "oe";
        else if (!glyphs && cp >= 0x2010 && cp <= 0x2015) out += '-';
        else if (measure) out += "\x81\x80";
        else if (auto it = gWideIndex.find(cp); it != gWideIndex.end()) {
            out += (char)(kWideLead + it->second / 0x80);
            out += (char)(0x80 + it->second % 0x80);
        } else out += '?';
    }
    return out;
}

} // namespace

namespace {

// The AI translations' cells (UTF-8, encoded by BuildTextFile): [language][table][index], "" where the cell is empty.
// The codes are translation/en.csv's columns (jp is Japanese).
constexpr const char* kAiLanguages[] = { "es", "fr", "de", "it", "pt", "jp", "ko" };
std::vector<std::vector<std::vector<std::string>>> gCells;
// After those languages, one more: the Portuguese cells with the moves' Portuguese names (portuguese_moves.h), which the
// text takes when the player picks them over the English ones (gPort.EnglishMoveNames 0; the default is 1)
constexpr int kPortugueseMoves = (int)std::size(kAiLanguages);
constexpr int kTextVersions = kPortugueseMoves + 1;
bool gPortugueseMovesLoaded = false;
// The moves' Portuguese names too long for the game's places for one, as game text, while the text has them
constexpr size_t kMoveNameRoom = 14; // letters that fit the narrowest one, left of the arrows on a Pokémon's card
std::set<std::string> gLongMoveNames;
// The cells of the text files whose names the game lists in name order (kNameOrders), as written (UTF-8):
// [language][file][index]
std::vector<std::vector<std::vector<std::string>>> gNameCells;
constexpr int kMoveNames = 6;
constexpr int kNameFiles[] = { 0, kMoveNames, 8 }; // Pokémon, moves, items
std::vector<uint32_t> gSlotSize; // each text file's room in the rebuilt archive: its largest version, so the layout
                                 // stays the same whatever the language (the game keeps the file table it opened)

int AiLanguageIndex(const std::string& lang) {
    for (int i = 0; i < (int)std::size(kAiLanguages); i++) {
        if (lang == kAiLanguages[i]) return i;
    }
    return -1;
}

const char* TextVersionCode(int version) {
    return version < 0 ? "en" : version == kPortugueseMoves ? "pt" : kAiLanguages[version];
}

bool PortugueseMovesOn() {
    static const char* env = getenv("PORT_ENGLISH_MOVE_NAMES"); // (tests: 1 English, 0 Portuguese)
    return gPortugueseMovesLoaded &&
           (env != nullptr && *env != '\0' ? atoi(env) : CVarGetInteger("gPort.EnglishMoveNames", 1)) == 0;
}

// The version of the text `lang` is shown in: its index in gCells, -1 for English
int TextVersion(const std::string& lang) {
    return lang == "pt" && PortugueseMovesOn() ? kPortugueseMoves : AiLanguageIndex(lang);
}

const uint8_t* UsTextArchive() {
    const uint8_t* rom = Port::RomData();
    if (rom == nullptr || Port::RomSize() < kUsTextArchive + 16 + 16 * kTextTables ||
        Be32(rom + kUsTextArchive + 12) != (uint32_t)kTextTables) {
        return nullptr;
    }
    return rom + kUsTextArchive;
}

// Text file t of the US archive in version `lang` (TextVersion, -1 English): u32 count, count u32 offsets, the strings. `measure`:
// at its longest, whatever gWide holds (EncodeCell)
std::vector<uint8_t> BuildTextFile(const uint8_t* us, int t, int lang, bool measure = false) {
    const uint32_t off = Be32(us + 16 + 16 * t), size = Be32(us + 16 + 16 * t + 4);
    const uint8_t* file = us + off;
    if (size < 4) {
        return std::vector<uint8_t>(file, file + size);
    }
    const uint32_t count = Be32(file);
    std::vector<uint8_t> out(4 + 4 * (size_t)count);
    PutBe32(out, 0, count);
    const auto* cells = lang >= 0 ? &gCells[lang][t] : nullptr;
    const char* code = TextVersionCode(lang);
    for (uint32_t i = 0; i < count; i++) {
        PutBe32(out, 4 + 4 * i, (uint32_t)out.size());
        const char* original = (const char*)file + Be32(file + 4 + 4 * i);
        // A port.csv row TEXT_T<table>_<index> replaces the string: text the US ROM left out or that runs past its box
        // (Mobile Stadium's How to play, table 0x36). An empty cell is the English one; with both empty the string
        // stays as it was (the ROM's English, translation/en.csv's other languages).
        char id[16];
        snprintf(id, sizeof(id), "TEXT_T%03X_%03u", (unsigned)t, (unsigned)i);
        if (const char* replaced = Port::FindPortString(id, code); replaced != nullptr) {
            const std::string text = EncodeCell(lang == kPortugueseMoves ? Port::PortugueseMovesInCell(id, replaced, 0)
                                                                         : std::string(replaced),
                                                lang >= 0 && IsGlyphLanguage(code), measure);
            out.insert(out.end(), text.begin(), text.end());
        } else if (cells != nullptr && i < cells->size() && !(*cells)[i].empty() && original[0] != '\0') {
            const std::string text = EncodeCell((*cells)[i], IsGlyphLanguage(code), measure);
            out.insert(out.end(), text.begin(), text.end());
        } else {
            out.insert(out.end(), original, original + strlen(original));
        }
        out.push_back(0);
    }
    return out;
}

// gCells' and gNameCells' Portuguese with the moves' Portuguese names
void AddPortugueseMoves(const uint8_t* us) {
    const uint8_t* moves = us + Be32(us + 16 + 16 * kMoveNames);
    std::vector<std::string> english;
    for (uint32_t i = 0; i < Be32(moves); i++) english.push_back((const char*)moves + Be32(moves + 4 + 4 * i));
    gPortugueseMovesLoaded = Port::LoadPortugueseMoves(english);
    const int pt = AiLanguageIndex("pt");
    gCells[kPortugueseMoves] = gCells[pt];
    gNameCells[kPortugueseMoves] = gNameCells[pt];
    if (!gPortugueseMovesLoaded) return;
    for (int t = 0; t < kTextTables; t++) {
        auto& cells = gCells[kPortugueseMoves][t];
        // the table's widest line: about what its box holds
        size_t width = 0;
        for (const std::string& cell : cells) width = std::max(width, Port::WidestLine(cell));
        for (size_t i = 0; i < cells.size(); i++) {
            char id[16];
            snprintf(id, sizeof(id), "T%03X_%03u", (unsigned)t, (unsigned)i);
            cells[i] = Port::PortugueseMovesInCell(id, cells[i], width);
        }
    }
    auto& names = gCells[kPortugueseMoves][kMoveNames];
    names.resize(english.size());
    for (size_t i = 0; i < names.size(); i++) names[i] = Port::PortugueseMoveName((int)i);
    gNameCells[kPortugueseMoves][kMoveNames] = names;
}

// Reads translation/en.csv's AI columns once and works out the archive's layout
std::string LoadCells(const uint8_t* us) {
    if (!gCells.empty()) return "";
    std::string text, where;
    if (!Port::ReadAppFile("translation/en.csv", text, &where)) {
        return where + " not found";
    }
    const auto rows = Port::ParseCsv(text);
    if (rows.empty()) {
        return "translation/en.csv is empty";
    }
    std::vector<size_t> cols;
    for (const char* lang : kAiLanguages) {
        size_t col = 0;
        for (size_t c = 0; c < rows[0].size(); c++) {
            if (rows[0][c] == lang) col = c;
        }
        if (col == 0) return std::string("translation/en.csv has no ") + lang + " column";
        cols.push_back(col);
    }
    gCells.assign(kTextVersions, std::vector<std::vector<std::string>>(kTextTables));
    gNameCells.assign(kTextVersions, std::vector<std::vector<std::string>>(kTextTables));
    for (size_t r = 1; r < rows.size(); r++) {
        const auto& row = rows[r];
        unsigned table = 0, index = 0;
        if (row.empty() || sscanf(row[0].c_str(), "T%3x_%3u", &table, &index) != 2 || table >= (unsigned)kTextTables) {
            continue;
        }
        for (size_t l = 0; l < cols.size(); l++) {
            if (row.size() <= cols[l] || row[cols[l]].empty()) continue;
            auto& list = gCells[l][table];
            if (list.size() <= index) list.resize(index + 1);
            list[index] = row[cols[l]];
            if (std::find(std::begin(kNameFiles), std::end(kNameFiles), (int)table) != std::end(kNameFiles)) {
                auto& names = gNameCells[l][table];
                if (names.size() <= index) names.resize(index + 1);
                names[index] = row[cols[l]];
            }
        }
    }
    AddPortugueseMoves(us);
    gSlotSize.assign(kTextTables, 0);
    for (int t = 0; t < kTextTables; t++) {
        for (int l = -1; l < kTextVersions; l++) {
            gSlotSize[t] = std::max(gSlotSize[t], (uint32_t)((BuildTextFile(us, t, l, true).size() + 15) & ~(size_t)15));
        }
    }
    return "";
}

// gWide for text version `lang` (-1 English): every language's name and the Language row's label in every language (the
// Options' Language row shows them whatever the text is in), then the language's own characters in code point order
void BuildWideTable(int lang) {
    gWide.clear();
    gWideIndex.clear();
    for (const char* code : { "en", "es", "fr", "de", "it", "pt", "jp", "ko" }) {
        std::string id = "LANGUAGE_NATIVE_";
        for (const char* c = code; *c != '\0'; c++) id += (char)toupper((unsigned char)*c);
        AddWide(Port::PortString(id.c_str(), "en"));
        AddWide(Port::PortString("OPTIONS_TEXT_LANGUAGE", code));
    }
    if (lang < 0) return;
    std::set<uint32_t> chars;
    {
        // the port's own strings the game's text shows (Port_GameTextString: Earl's lines)
        const std::string cells = Port::PortStringColumn(TextVersionCode(lang));
        for (size_t i = 0; i < cells.size();) chars.insert(NextCodepoint(cells, i));
    }
    for (const auto& table : gCells[lang]) {
        for (const std::string& cell : table) {
            for (size_t i = 0; i < cell.size();) chars.insert(NextCodepoint(cell, i));
        }
    }
    std::string all;
    for (uint32_t cp : chars) {
        if (cp > 0xFF) all += Utf8(cp);
    }
    AddWide(all);
    if ((int)gWide.size() >= kWideMax) {
        fprintf(stderr, "[language] %s: more than %d characters past Latin-1, the rest draw as ?\n",
                TextVersionCode(lang), kWideMax);
    }
}

} // namespace

std::string Port::LoadTextTranslation(const char* lang) {
    const uint8_t* us = UsTextArchive();
    if (us == nullptr) {
        return "the US text archive was not found";
    }
    const std::string code = lang != nullptr ? lang : "";
    if (AiLanguageIndex(code) < 0 && !code.empty() && code != "en") {
        return "no AI translation for " + code;
    }
    if (const std::string error = LoadCells(us); !error.empty()) {
        return error;
    }
    const int l = TextVersion(code);
    BuildWideTable(l);
    // the archive: the US header and file table, each file in its slot (the file's size is the slot's: the zeros past
    // the strings are never read)
    std::vector<uint8_t> out(us, us + 16 + 16 * kTextTables);
    for (int t = 0; t < kTextTables; t++) {
        out.resize((out.size() + 15) & ~(size_t)15);
        const size_t start = out.size();
        const std::vector<uint8_t> file = BuildTextFile(us, t, l);
        out.insert(out.end(), file.begin(), file.end());
        out.resize(start + gSlotSize[t], 0);
        PutBe32(out, 16 + 16 * t, (uint32_t)start);
        PutBe32(out, 16 + 16 * t + 4, gSlotSize[t]);
    }
    PutBe32(out, 8, (uint32_t)out.size());
    gTextArchive = std::move(out);
    gTextLang = l >= 0 ? code : "";
    gLongMoveNames.clear();
    if (l == kPortugueseMoves) {
        for (const std::string& name : gCells[l][kMoveNames]) {
            if (std::string text = EncodeCell(name, true); text.size() > kMoveNameRoom) gLongMoveNames.insert(text);
        }
    }
    fprintf(stderr, "[language] text: %s, text archive 0x%zX bytes\n",
            l >= 0 ? (code + " AI translation").c_str() : "English", gTextArchive.size());
    return "";
}

const char* Port::IdentifyLanguageRom(const std::string& path) {
    const std::string sha1 = Sha1HexFile(path);
    for (const LanguageRomInfo& info : kLanguageRoms) {
        if (sha1 == info.sha1) {
            return info.code;
        }
    }
    return "";
}

namespace {

// Writes translation/kanji.csv over the loaded Japanese ROM's strings, each in its own place: a spelling with kanji is
// never longer than its kana. (One that is stays as the ROM has it.)
void WriteKanjiText() {
    std::string text, where;
    if (!Port::ReadAppFile("translation/kanji.csv", text, &where)) {
        fprintf(stderr, "[language] %s not found: the Japanese text stays in kana\n", where.c_str());
        gKanji = false;
        return;
    }
    const uint32_t archive = Be32(gLangRom.data() + gLang->romTable + 2 * 4);
    int written = 0, longer = 0;
    const auto rows = Port::ParseCsv(text); // id, md5, address, kanji, note
    for (size_t r = 1; r < rows.size(); r++) {
        unsigned table = 0, index = 0;
        if (rows[r].size() < 4 || rows[r][3].empty() || sscanf(rows[r][0].c_str(), "T%3x_%3u", &table, &index) != 2 ||
            table >= (unsigned)kTextTables) {
            continue;
        }
        uint8_t* file = gLangRom.data() + archive + Be32(gLangRom.data() + archive + 16 + 16 * table);
        if (index >= Be32(file)) continue;
        char* string = (char*)file + Be32(file + 4 + 4 * index);
        const size_t room = strlen(string);
        const std::string kanji = EncodeJapanese(rows[r][3]);
        if (kanji.size() > room) {
            longer++;
            continue;
        }
        memset(string, 0, room);
        memcpy(string, kanji.data(), kanji.size());
        written++;
    }
    fprintf(stderr, "[language] Japanese text with kanji: %d strings, %d different kanji%s\n", written,
            (int)gKanjiIndex.size(), longer != 0 ? " (some too long, left in kana)" : "");
}

} // namespace

std::string Port::LoadLanguageRom(const char* path) {
    gLang = nullptr;
    gKanji = false;
    gLangRom.clear();
    FILE* f = OpenFileUtf8(path, "rb");
    if (f == nullptr) {
        return "cannot be read";
    }
    std::vector<uint8_t> rom;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) {
        fclose(f);
        return "is empty";
    }
    rom.resize((size_t)n);
    size_t got = fread(rom.data(), 1, rom.size(), f);
    fclose(f);
    if (got != rom.size()) {
        return "cannot be read";
    }
    const std::string sha1 = Sha1Hex(rom.data(), rom.size());
    for (const LanguageRomInfo& info : kLanguageRoms) {
        if (sha1 == info.sha1) {
            gLangRom = std::move(rom);
            gLang = &info;
            fprintf(stderr, "[language] %s ROM %s: text from it\n", info.code, path);
            ResetKanji();
            BuildWideTable(-1); // the Options' VOICE row names the Japanese announcer in kanji beside any ROM's text
            if (JapaneseFont()) {
                const char* env = getenv("PORT_JAPANESE_TEXT");
                gKanji = env != nullptr ? strcmp(env, "kanji") == 0 : CVarGetInteger("gPort.JapaneseText", 0) == 1;
                if (gKanji) WriteKanjiText();
            }
            return "";
        }
    }
    return "is not a ROM the port knows (SHA-1 " + sha1 + ")";
}

// The comment candidate lists: {u16 count; u16 sound ids[count]}, each padded to 4 bytes, one after another.
struct CommentList {
    uint32_t at; // offset in the block
    int count;
    int capacity; // ids the list's room holds (its padding included)
};

std::vector<CommentList> ParseCommentLists(const uint8_t* block, uint32_t size) {
    std::vector<CommentList> lists;
    uint32_t at = kCommentListsStart;
    while (at + 2 <= size) {
        const int count = Be16(block + at);
        if (count == 0 || count > 32) {
            break;
        }
        const uint32_t room = (2 + 2 * count + 3) & ~3u;
        lists.push_back({ at, count, (int)(room / 2) - 1 });
        at += room;
    }
    return lists;
}

// The US code names the lists by their US addresses (290C0.c D_80091C14 and others), so each US list takes the ids
// of the language ROM's list for the same comment: the one sharing the most sound ids with it. The Spanish, French
// and Italian blocks have the US layout (a list or two is a line longer or shorter); the German one is ordered
// differently and drops one comment, whose US list is emptied (count 0: no line, as in the German game).
void RemapCommentLists(uint8_t* us, const uint8_t* lang, const char* code) {
    const std::vector<CommentList> usLists = ParseCommentLists(us, kCommentListsSize);
    const std::vector<CommentList> langLists = ParseCommentLists(lang, kCommentListsSize);
    int emptied = 0, cut = 0;
    for (const CommentList& u : usLists) {
        int best = -1, bestShared = 0;
        for (size_t j = 0; j < langLists.size(); j++) {
            const CommentList& l = langLists[j];
            int shared = 0;
            for (int a = 0; a < u.count; a++) {
                for (int b = 0; b < l.count; b++) {
                    shared += Be16(us + u.at + 2 + 2 * a) == Be16(lang + l.at + 2 + 2 * b);
                }
            }
            // ties: the list nearest to the same place
            if (shared > bestShared ||
                (shared == bestShared && shared > 0 &&
                 std::abs((int)l.at - (int)u.at) < std::abs((int)langLists[best].at - (int)u.at))) {
                best = (int)j;
                bestShared = shared;
            }
        }
        uint8_t* slot = us + u.at;
        if (best < 0) {
            slot[0] = 0; // keeps its room; Announcer_SelectLineAvoidingRecent plays nothing for an empty list
            slot[1] = 0;
            emptied++;
            continue;
        }
        const CommentList& l = langLists[best];
        const int count = std::min(l.count, u.capacity);
        cut += count < l.count;
        memset(slot, 0, 2 + 2 * (size_t)u.capacity);
        slot[0] = (uint8_t)(count >> 8);
        slot[1] = (uint8_t)count;
        memcpy(slot + 2, lang + l.at + 2, 2 * (size_t)count);
    }
    if (emptied != 0 || cut != 0) {
        fprintf(stderr, "[language] announcer comments: %d US lists have no %s line, %d lists shortened\n", emptied,
                code, cut);
    }
}

namespace {

// The Game Boy character table for the AI translation: the European one of the nearest ROM (its accents), English
// back on the US one (D_80097380)
// The Game Boy character table for the languages drawn in the Unicode glyphs: the Spanish and Italian one (Latin-1
// accents), with the bytes 0x81-0xFF it lacks given Game Boy codes 0x01-0x4D and 0x60-0x6F, which it leaves unused
// (0x80, its filler, is there already). A name the game keeps in Game Boy characters (a Pokémon's in battle) then
// comes back with the same bytes: every gWide code and every Latin-1 letter (Portuguese Ç and Ã).
uint8_t gGlyphGbCharTable[0x100];

void* GlyphGbCharTable() {
    const uint8_t* base = (const uint8_t*)Lift_Resolve(0x80097580);
    if (base == nullptr) return nullptr;
    memcpy(gGlyphGbCharTable, base, sizeof(gGlyphGbCharTable));
    bool present[0x100] = {};
    for (int i = 0; i < 0x100; i++) present[gGlyphGbCharTable[i]] = true;
    std::vector<int> unused;
    for (int i = 0x01; i < 0x70; i++) {
        if ((i <= 0x4D || i >= 0x60) && gGlyphGbCharTable[i] == 0x80) unused.push_back(i);
    }
    size_t next = 0;
    for (int b = 0x81; b <= 0xFF && next < unused.size(); b++) {
        if (!present[b]) gGlyphGbCharTable[unused[next++]] = (uint8_t)b;
    }
    return gGlyphGbCharTable;
}

void SetTextGbCharTable() {
    void** table = (void**)Lift_Resolve(kGbCharTablePointer);
    void* target = IsGlyphLanguage(gTextLang) ? GlyphGbCharTable()
                   : Lift_Resolve(gTextLang.empty() ? 0x80097380 : gTextLang == "fr" || gTextLang == "de" ? 0x80097480
                                                                                                         : 0x80097580);
    if (table != nullptr && target != nullptr) {
        *table = target;
    }
}

// ---- name orders (74020.c) --------------------------------------------------------------------------------------------
// The lists the game shows in name order (the rental list's default order, the Lab PC's sort by name, the Pokédex's
// name order, the rules panel's species grid, the Lab PC's move and item searches) read it from pairs of tables in the
// resident data: the ids in name order (rank 1 first) and each id's rank. Each language's build has its own (the
// Japanese game's are in kana order, the French and German ones follow their names), so they follow the text the game
// shows: the language ROM's copies, the AI translation's names put in order here, else the US ones.
struct NameOrder {
    uint32_t byRank; // the ids in name order: [rank] = id
    uint32_t rankOf; // [id] = rank
    int count;       // ids 1..count
    int textFile;    // the names' text file (name of id i: entry i - 1), -1 for none known
};
constexpr NameOrder kNameOrders[] = {
    { 0x8009F87F, 0x8009F97F, 253, 0 },  // Pokémon (Species_GetByNameRank / Species_GetNameRank): 252 "???" last, 253 the Egg
    { 0x8009FA7F, 0x8009FB7B, 251, 6 },  // moves (Move_GetByNameRank / Move_GetNameRank)
    { 0x8009FC77, 0x8009FD73, 250, 8 },  // items (Item_GetByNameRank / Item_GetNameRank)
    { 0x8009FE6F, 0x8009FF6B, 250, -1 }, // another item order, unread by the US code (Item_GetByAlternateRank / Item_GetAlternateRank)
};
constexpr uint32_t kNameOrderSize = 0x8009FF6B + 0xFC - 0x8009F87F; // the eight tables, one after another
constexpr int kUnknownSpecies = 252;                                 // "???", the Pokémon order's last whatever the names
std::vector<uint8_t> gUsNameOrders;                                  // the US ROM's tables, as lifted

uint8_t* NameOrderByte(uint32_t addr) {
    return (uint8_t*)Lift_Resolve(addr);
}

// Whether byRank and rankOf are a name order for `order`: each id's rank leads back to it
bool NameOrderValid(const uint8_t* byRank, const uint8_t* rankOf, const NameOrder& order) {
    for (int id = 1; id <= order.count; id++) {
        if (rankOf[id] < 1 || rankOf[id] > order.count || byRank[rankOf[id]] != id) return false;
    }
    return true;
}

void PutNameOrder(const uint8_t* bytes, const NameOrder& order) {
    for (int i = 0; i <= order.count; i++) {
        *NameOrderByte(order.byRank + i) = bytes[order.byRank - kNameOrders[0].byRank + i];
        *NameOrderByte(order.rankOf + i) = bytes[order.rankOf - kNameOrders[0].byRank + i];
    }
}

// String `index` of file `file` of the US text archive, as code points (the font's ♀ 0xBE and ♂ 0xA9 as U+2640, U+2642)
std::u32string UsName(int file, int index) {
    std::u32string out;
    const uint8_t* us = UsTextArchive();
    if (us == nullptr) return out;
    const uint8_t* f = us + Be32(us + 16 + 16 * file);
    if (index < 0 || (uint32_t)index >= Be32(f)) return out;
    for (const uint8_t* p = f + Be32(f + 4 + 4 * index); *p != 0; p++) {
        out += *p == 0xBE ? U'♀' : *p == 0xA9 ? U'♂' : (char32_t)*p;
    }
    return out;
}

// A translation cell (UTF-8, \xNN for a raw byte) as code points
std::u32string CellCodepoints(const std::string& cell) {
    std::u32string out;
    for (size_t i = 0; i < cell.size();) {
        const unsigned char c = (unsigned char)cell[i];
        if (c == '\\' && i + 3 < cell.size() && cell[i + 1] == 'x' && isxdigit((unsigned char)cell[i + 2]) &&
            isxdigit((unsigned char)cell[i + 3])) {
            out += (char32_t)strtol(cell.substr(i + 2, 2).c_str(), nullptr, 16);
            i += 4;
            continue;
        }
        uint32_t cp = c;
        int len = 1;
        if (c >= 0xF0) { cp = c & 0x07; len = 4; }
        else if (c >= 0xE0) { cp = c & 0x0F; len = 3; }
        else if (c >= 0xC0) { cp = c & 0x1F; len = 2; }
        for (int k = 1; k < len && i + k < cell.size(); k++) cp = (cp << 6) | ((unsigned char)cell[i + k] & 0x3F);
        i += len;
        out += (char32_t)cp;
    }
    return out;
}

// Hiragana for a kana, its plain form (small kana full size, voiced and semi-voiced marks off) in *base and the mark
// (0 none, 1 small, 2 voiced, 3 semi-voiced) in *mark; false for other characters
bool KanaBase(char32_t c, char32_t* base, int* mark) {
    if (c >= 0x30A1 && c <= 0x30F6) c -= 0x60; // katakana as hiragana
    if (c < 0x3041 || c > 0x3096) return false;
    static const std::u32string kSmall = U"ぁぃぅぇぉっゃゅょゎゕゖ";
    static const std::u32string kVoiced = U"がぎぐげござじずぜぞだぢづでどばびぶべぼ";
    static const std::u32string kSemiVoiced = U"ぱぴぷぺぽ";
    *mark = 0;
    if (kSmall.find(c) != std::u32string::npos) {
        c = c == U'ゕ' ? U'か' : c == U'ゖ' ? U'け' : c + 1;
        *mark = 1;
    } else if (kVoiced.find(c) != std::u32string::npos) {
        c -= 1;
        *mark = 2;
    } else if (kSemiVoiced.find(c) != std::u32string::npos) {
        c -= 2;
        *mark = 3;
    } else if (c == U'ゔ') {
        c = U'う';
        *mark = 2;
    }
    *base = c;
    return true;
}

// The vowel (あいうえお) a plain hiragana ends in, 0 for ん
char32_t KanaVowel(char32_t c) {
    static const std::u32string kRows[] = { U"あかさたなはまやらわ", U"いきしちにひみり", U"うくすつぬふむゆる",
                                            U"えけせてねへめれ", U"おこそとのほもよろを" };
    for (const auto& row : kRows) {
        if (row.find(c) != std::u32string::npos) return row[0];
    }
    return 0;
}

// The sort key of a name: letters by their plain form first (case, accents, kana size and voicing marks off; a long
// vowel mark ー as the vowel it lengthens; hyphens left out), then the forms themselves. This puts the official
// Pokémon orders of the US, Spanish, French, German, Italian and Japanese ROMs back exactly from their names (moves and
// items within a few places), so the AI translations get orders in the same style. `kana`: Japanese text, where ♂
// comes before ♀ (the Latin orders have ♀ first).
std::u32string NameKey(const std::u32string& name, bool kana) {
    static const char* kLatin1 = "AAAAAAACEEEEIIIIDNOOOOO\0OUUUUYTSAAAAAAACEEEEIIIIDNOOOOO\0OUUUUYTY";
    std::u32string primary, secondary;
    for (char32_t c : name) {
        char32_t base;
        int mark;
        if (c == '-' || (c >= 0x2010 && c <= 0x2015)) continue;
        if (c >= 'a' && c <= 'z') c -= 0x20;
        if (c == 0xC6 || c == 0xE6) { primary += U"AE"; secondary += U"AE"; continue; }
        if (c == 0x152 || c == 0x153) { primary += U"OE"; secondary += U"OE"; continue; }
        if (c == 0xDF) { primary += U"SS"; secondary += U"SS"; continue; }
        if (c >= 0xC0 && c <= 0xFF && kLatin1[c - 0xC0] != '\0') {
            primary += (char32_t)kLatin1[c - 0xC0];
            secondary += c >= 0xE0 ? c - 0x20 : c;
        } else if (KanaBase(c, &base, &mark)) {
            primary += base;
            secondary += (char32_t)mark;
        } else if (c == U'ー' && !primary.empty() && KanaVowel(primary.back()) != 0) {
            primary += KanaVowel(primary.back());
            secondary += U'ー';
        } else if (kana && (c == U'♀' || c == U'♂')) {
            primary += c == U'♂' ? U'♀' : U'♂';
            secondary += c;
        } else {
            primary += c;
            secondary += c;
        }
    }
    return primary + U'\0' + secondary;
}

// The tables of `order` (laid out as the US ones) from the names of text version `lang`: an empty cell is the US name,
// as the game shows it; ids with no name at all and the Pokémon order's "???" come last
void NameOrderFromNames(uint8_t* bytes, const NameOrder& order, int lang, bool kana) {
    struct Entry {
        int id;
        bool last;
        std::u32string key;
    };
    std::vector<Entry> entries;
    const auto& cells = gNameCells[lang][order.textFile];
    for (int id = 1; id <= order.count; id++) {
        std::u32string name = (size_t)(id - 1) < cells.size() && !cells[id - 1].empty() ? CellCodepoints(cells[id - 1])
                                                                                        : UsName(order.textFile, id - 1);
        const bool last = name.empty() || (order.textFile == 0 && id == kUnknownSpecies);
        entries.push_back({ id, last, NameKey(name, kana) });
    }
    std::stable_sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        return a.last != b.last ? b.last : a.key < b.key;
    });
    uint8_t* byRank = bytes + (order.byRank - kNameOrders[0].byRank);
    uint8_t* rankOf = bytes + (order.rankOf - kNameOrders[0].byRank);
    for (int rank = 1; rank <= order.count; rank++) {
        byRank[rank] = (uint8_t)entries[rank - 1].id;
        rankOf[entries[rank - 1].id] = (uint8_t)rank;
    }
}

// Puts the name orders of the current text in the resident data: the language ROM's, the AI translation's, else the
// US ROM's (the first call keeps those)
void SetNameOrders() {
    if (gUsNameOrders.empty()) {
        if (NameOrderByte(kNameOrders[0].byRank) == nullptr) return;
        gUsNameOrders.resize(kNameOrderSize);
        for (uint32_t i = 0; i < kNameOrderSize; i++) gUsNameOrders[i] = *NameOrderByte(kNameOrders[0].byRank + i);
    }
    std::vector<uint8_t> bytes = gUsNameOrders;
    const char* from = "the US ROM";
    if (gLang != nullptr && gLang->nameOrders != 0 && gLang->nameOrders + kNameOrderSize <= gLangRom.size()) {
        const uint8_t* rom = gLangRom.data() + gLang->nameOrders;
        for (const NameOrder& order : kNameOrders) {
            // (the ROM's copies at the US distances, or where the row puts its item order)
            uint32_t at[2] = { order.byRank - kNameOrders[0].byRank, order.rankOf - kNameOrders[0].byRank };
            if (order.byRank == kNameOrders[2].byRank && gLang->itemOrder[0] != 0) {
                at[0] = gLang->itemOrder[0] - gLang->nameOrders;
                at[1] = gLang->itemOrder[1] - gLang->nameOrders;
            }
            if (NameOrderValid(rom + at[0], rom + at[1], order)) {
                for (int k = 0; k < 2; k++) {
                    const uint32_t to = (k == 0 ? order.byRank : order.rankOf) - kNameOrders[0].byRank;
                    std::copy(rom + at[k], rom + at[k] + order.count + 1, bytes.begin() + to);
                }
            } else {
                fprintf(stderr, "[language] the %s ROM's name order at 0x%X is not one: the US one stays\n",
                        gLang->code, order.byRank);
            }
        }
        from = "the language ROM";
    } else if (gLang == nullptr && !gTextLang.empty()) {
        const int lang = TextVersion(gTextLang);
        if (lang >= 0 && lang < (int)gNameCells.size()) {
            for (const NameOrder& order : kNameOrders) {
                if (order.textFile >= 0) NameOrderFromNames(bytes.data(), order, lang, gTextLang == "jp");
            }
            from = "the AI translation's names";
        }
    }
    for (const NameOrder& order : kNameOrders) {
        PutNameOrder(bytes.data(), order);
    }
    fprintf(stderr, "[language] name orders from %s\n", from);
}

} // namespace

namespace {
void AnnouncerAfterLift(); // the announcer's comment lists (below)
int AnnouncerRead(uint32_t off, void* dst, size_t n);
} // namespace

extern "C" void Port_LangRomPatchResident(void) {
    AnnouncerAfterLift();
    SetNameOrders();
    if (gLang == nullptr && !gTextLang.empty()) {
        SetTextGbCharTable();
    }
    if (gLang == nullptr) {
        return;
    }
    void** table = (void**)Lift_Resolve(kGbCharTablePointer);
    void* target = Lift_Resolve(gLang->gbCharTable);
    if (table != nullptr && target != nullptr) {
        *table = target;
    }
}

// A port.csv string as the Japanese game's text: port_kana.csv's, or the jp column's kanji
static std::string JapaneseString(const char* id) {
    return EncodeJapanese(gKanji ? Port::PortString(id, "jp") : Port::KanaString(id));
}

extern "C" int Port_JapaneseKana(void) {
    return JapaneseFont() && !gKanji;
}

extern "C" uint32_t Port_JapaneseTextCodepoint(int character) {
    if (!gKanji) return 0;
    if (character < 0x80) return character >= 0x20 ? (uint32_t)character : 0;
    const int lead = character >> 8, trail = (character & 0xFF) - 0xA1;
    if (trail < 0 || trail >= 94) return 0;
    if (lead == 0xA1) return kJisSymbols[trail];
    if (lead == 0xA3) return 0xFF01 + trail;
    if (lead == 0xA4) return 0x3041 + trail;
    if (lead == 0xA5) return 0x30A1 + trail;
    if (lead < kKanjiLead) return 0;
    const int index = (lead - kKanjiLead) * 94 + trail;
    for (const auto& [code, cp] : kRomKanji) {
        if (code == index) return cp;
    }
    return index < (int)gKanjiChars.size() ? gKanjiChars[index] : 0;
}

extern "C" void Yay0_Decompress(void* src, void* dst); // stubs.c
extern "C" int32_t Font_GetGlyphIndex(uint16_t character);     // 47580.c: a character's cell in the game's font

extern "C" const uint8_t* Port_LangRomGlyph(uint32_t cp, int height, int* tex_width, int* draw_width, int* advance) {
    if (!Port_JapaneseKana()) return nullptr;
    // the font archive's files, one per size (47580.c Font_LoadSizes): 256 widths, then 256 IA8 cells
    constexpr struct { int height, width; } kSizes[] = { { 10, 16 }, { 12, 16 }, { 16, 16 }, { 20, 24 }, { 24, 24 } };
    static std::map<int, std::vector<uint8_t>> fonts;
    const int code = cp < 0x80 ? (int)cp : EucCode(cp);
    for (int i = 0; code != 0 && i < (int)std::size(kSizes); i++) {
        if (kSizes[i].height != height) continue;
        std::vector<uint8_t>& font = fonts[i];
        const size_t bitmaps = Be16(gLangRom.data() + gLang->fontHeader + 2), cell = (size_t)height * kSizes[i].width;
        if (font.empty()) {
            const uint8_t* archive = gLangRom.data() + gLang->fontArchive;
            const uint8_t* file = archive + Be32(archive + 16 + 16 * i); // PERS-SZP: the Yay0 data's offset at 8
            const uint8_t* packed = file + Be32(file + 8);
            font.resize(std::max<size_t>(Be32(packed + 4), bitmaps + 0x100 * cell));
            Yay0_Decompress((void*)packed, font.data());
        }
        const int glyph = Font_GetGlyphIndex((uint16_t)code);
        *tex_width = *draw_width = kSizes[i].width;
        *advance = font[glyph] - (i >= 2 ? 2 : 1); // (Font_DrawString's overlap)
        return font.data() + bitmaps + glyph * cell;
    }
    return nullptr;
}

// The font header / archive / archive end cartridge address (which 0, 1, 2) in the language ROM, or usAddress
extern "C" uint32_t Port_LangRomFont(int which, uint32_t usAddress) {
    if (gLang == nullptr || gLang->fontHeader == 0) {
        return usAddress;
    }
    const uint32_t at[] = { gLang->fontHeader, gLang->fontArchive, gLang->fontEnd };
    return PORT_LANGUAGE_ROM_BASE + at[which];
}

extern "C" int Port_LangRomJapaneseFont(void) {
    return JapaneseFont();
}

extern "C" int Port_HowToPlayPicturesFromRom(void) {
    return !gPictureArchive.empty() || (gLang != nullptr && strcmp(gLang->code, "jp") == 0);
}

extern "C" int Port_LangRomActive(void) {
    return gLang != nullptr;
}

extern "C" const char* Port_LangRomCode(void) {
    return gLang != nullptr ? gLang->code : "";
}

extern "C" int Port_LangRomRead(uint32_t off, void* dst, size_t n) {
    if (AnnouncerRead(off, dst, n)) {
        return 1;
    }
    if (!gTextArchive.empty() && off >= PORT_TEXT_ARCHIVE_BASE && off - PORT_TEXT_ARCHIVE_BASE < gTextArchive.size()) {
        const size_t at = off - PORT_TEXT_ARCHIVE_BASE;
        memcpy(dst, gTextArchive.data() + at, std::min(n, gTextArchive.size() - at));
        return 1;
    }
    if (!gPictureArchive.empty() && off >= PORT_PICTURE_ARCHIVE_BASE &&
        off - PORT_PICTURE_ARCHIVE_BASE < gPictureArchive.size()) {
        const size_t at = off - PORT_PICTURE_ARCHIVE_BASE;
        memcpy(dst, gPictureArchive.data() + at, std::min(n, gPictureArchive.size() - at));
        return 1;
    }
    if (!gModelArchive.empty() && off >= PORT_MODEL_ARCHIVE_BASE && off - PORT_MODEL_ARCHIVE_BASE < gModelArchive.size()) {
        const size_t at = off - PORT_MODEL_ARCHIVE_BASE;
        memcpy(dst, gModelArchive.data() + at, std::min(n, gModelArchive.size() - at));
        return 1;
    }
    if (gLang == nullptr || off < PORT_LANGUAGE_ROM_BASE || off - PORT_LANGUAGE_ROM_BASE >= PORT_LANGUAGE_ROM_SIZE) {
        return 0;
    }
    size_t at = off - PORT_LANGUAGE_ROM_BASE;
    if (at >= gLangRom.size()) {
        return 0;
    }
    memcpy(dst, gLangRom.data() + at, std::min(n, gLangRom.size() - at));
    return 1;
}

extern "C" void Port_LangRomPatchRomTable(int32_t* table, int count) {
    if (!gTextArchive.empty() && count > 2) {
        table[2] = (int32_t)PORT_TEXT_ARCHIVE_BASE; // the text archive
    }
    if (!gPictureArchive.empty() && count > kPictureEntry) {
        table[kPictureEntry] = (int32_t)PORT_PICTURE_ARCHIVE_BASE; // the JPEG pictures, the Japanese How to play ones in
    }
    if (!gModelArchive.empty() && count > kModelEntry) {
        table[kModelEntry] = (int32_t)PORT_MODEL_ARCHIVE_BASE; // the models, the Japanese My Room decorations after them
    }
    if (gLang == nullptr) {
        return;
    }
    if (count > 1 && strcmp(gLang->code, "jp") == 0) {
        // Game Pak Check indexes 16 cartridge images in file 125 (Kin Gin has eight) and uses the
        // second image in file 322 (Kin Gin has one). Keep the US files in the Japanese texture table.
        // BinArchive adds the archive base back to these unsigned 32-bit offsets on each read.
        const uint32_t textures = Be32(gLangRom.data() + gLang->romTable + 4);
        for (int file : { 125, 322 }) {
            const uint32_t slot = 16 + 16 * file;
            const uint8_t* us = Port::RomData() + table[1] + slot;
            PutBe32(gLangRom, textures + slot, table[1] + Be32(us) - (PORT_LANGUAGE_ROM_BASE + textures));
            PutBe32(gLangRom, textures + slot + 4, Be32(us + 4));
        }
    }
    for (int entry : kRomTableEntries) {
        if (entry < count && !(entry == kPictureEntry && !gPictureArchive.empty())) {
            table[entry] = (int32_t)(PORT_LANGUAGE_ROM_BASE + Be32(gLangRom.data() + gLang->romTable + entry * 4));
        }
    }
}

// ---- the Options screen's Language row (fragment22_14B090.c) -------------------------------------------------------

extern "C" void CVarSetString(const char* name, const char* value);
extern "C" void CVarSave(void);
extern "C" void Port_TextArchiveReload(void); // 4CC20.c

namespace {

// The languages the row offers: the language ROM's alone (its official script; no AI translation over it), else
// English and the AI translations
std::vector<std::string> TextLanguageChoices() {
    if (gLang != nullptr) return { gLang->code };
    std::vector<std::string> choices = { "en" };
    for (const char* lang : kAiLanguages) choices.push_back(lang);
    return choices;
}

std::string CurrentTextLanguage() {
    if (gLang != nullptr) return gLang->code;
    return gTextLang.empty() ? "en" : gTextLang;
}

// UTF-8 as game text in capitals (Latin-1 in the menus' style; characters past it as gWide codes)
std::string GameCaps(const std::string& utf8) {
    std::string caps;
    for (size_t i = 0; i < utf8.size();) {
        uint32_t cp = NextCodepoint(utf8, i);
        if (cp >= 'a' && cp <= 'z') cp -= 0x20;
        else if (cp >= 0xE0 && cp <= 0xFE && cp != 0xF7) cp -= 0x20; // (not ß, ÿ has no Latin-1 capital)
        caps += Utf8(cp);
    }
    return EncodeCell(caps, IsGlyphLanguage(gTextLang));
}

} // namespace

std::string Port::GameText(const std::string& utf8) {
    return EncodeCell(utf8, gLang == nullptr && IsGlyphLanguage(CurrentTextLanguage()));
}

std::string Port::GameName(const std::string& utf8) {
    std::string name;
    for (size_t i = 0; i < utf8.size();) {
        uint32_t cp = NextCodepoint(utf8, i);
        if (cp < 0x20 || cp == 0x7F) continue;
        if (strchr("%#<>\\|,", (int)std::min<uint32_t>(cp, 0x7F)) != nullptr) cp += 0xFF00 - 0x20; // full-width: these mean something to the texts
        int texture, width, advance;
        if (cp > 0xFF && gWideIndex.count(cp) == 0 && Port_Font_Glyph(cp, 16, &texture, &width, &advance) != nullptr) AddWide(Utf8(cp));
        const std::string character = EncodeCell(Utf8(cp), gLang == nullptr && IsGlyphLanguage(CurrentTextLanguage()));
        if (character == "?" && cp != '?') return "";
        if (name.size() + character.size() > 10) break;
        name += character;
    }
    return name;
}

extern "C" int Port_TextLanguageCount(void) {
    return (int)TextLanguageChoices().size();
}

extern "C" int Port_TextLanguageChoice(void) {
    const auto choices = TextLanguageChoices();
    const std::string now = CurrentTextLanguage();
    for (size_t i = 0; i < choices.size(); i++) {
        if (choices[i] == now) return (int)i;
    }
    return 0;
}

extern "C" const char* Port_TextLanguageCode(void) {
    static std::string code;
    code = CurrentTextLanguage();
    return code.c_str();
}

// The row's label in the current text language (OPTIONS_TEXT_LANGUAGE), in capitals
extern "C" const char* Port_TextLanguageLabel(void) {
    static std::string label;
    label = JapaneseFont() ? JapaneseString("OPTIONS_TEXT_LANGUAGE")
                           : GameCaps(Port::PortString("OPTIONS_TEXT_LANGUAGE", CurrentTextLanguage().c_str()));
    return label.c_str();
}

// Choice `choice`'s name in its own language (LANGUAGE_NATIVE_*), in capitals
extern "C" const char* Port_TextLanguageName(int choice) {
    static std::string names[8];
    const auto choices = TextLanguageChoices();
    if (choice < 0 || choice >= (int)choices.size() || choice >= 8) return "";
    if (JapaneseFont()) return (names[choice] = JapaneseString("LANGUAGE_NATIVE_JP")).c_str();
    std::string id = "LANGUAGE_NATIVE_";
    for (char c : choices[choice]) id += (char)toupper((unsigned char)c);
    names[choice] = GameCaps(Port::PortString(id.c_str(), "en"));
    return names[choice].c_str();
}

// Rebuilds the text archive in the same layout for language `code` ("" English) and reads the text files the game has
// loaded again in place
static bool SwitchText(const std::string& code) {
    if (const std::string error = Port::LoadTextTranslation(code.c_str()); !error.empty()) {
        fprintf(stderr, "[language] %s: %s\n", code.c_str(), error.c_str());
        return false;
    }
    SetTextGbCharTable();
    SetNameOrders();
    Port_TextArchiveReload();
    Port::ApplyAnnouncerVoice(); // (after the text: it is what the announcer voice says)
    return true;
}

// Switches the game's text to choice `choice` at once. Kept in gPort.TextLanguage (the launcher's setting too).
extern "C" void Port_TextLanguageSet(int choice) {
    const auto choices = TextLanguageChoices();
    if (gLang != nullptr || choice < 0 || choice >= (int)choices.size() || choices[choice] == CurrentTextLanguage()) {
        return;
    }
    const std::string code = choices[choice] == "en" ? "" : choices[choice];
    if (!SwitchText(code)) return;
    CVarSetString("gPort.TextLanguage", code.c_str());
    CVarSave();
}

// ---- the Options' MOVE NAMES row: the moves' names in the Portuguese text, Portuguese or English --------------------

extern "C" int Port_MoveNamesRowShown(void) {
    return gLang == nullptr && gTextLang == "pt" && gPortugueseMovesLoaded;
}

extern "C" int Port_MoveNameScale(const char* text) {
    if (gLongMoveNames.empty()) return 1024;
    const size_t length = strnlen(text, 32);
    if (length <= kMoveNameRoom || length == 32 || !gLongMoveNames.count(text)) return 1024;
    return (int)(1024 * kMoveNameRoom / length);
}

extern "C" int Port_MoveNamesEnglish(void) {
    return !PortugueseMovesOn();
}

extern "C" void Port_MoveNamesSetEnglish(int english) {
    CVarSetInteger("gPort.EnglishMoveNames", english ? 1 : 0);
    CVarSave();
    SwitchText(gTextLang);
}

extern "C" const char* Port_MoveNamesLabel(void) {
    static std::string label;
    label = GameCaps(Port::PortString("OPTIONS_TEXT_MOVE_NAMES", CurrentTextLanguage().c_str()));
    return label.c_str();
}

extern "C" const char* Port_MoveNamesValue(int english) {
    static std::string names[2];
    std::string& name = names[english ? 1 : 0];
    name = GameCaps(Port::PortString(english ? "LANGUAGE_NAME_EN" : "LANGUAGE_NAME_PT", CurrentTextLanguage().c_str()));
    return name.c_str();
}

// Copies text file `file` of the rebuilt archive to dst (its whole slot); 0 without one
extern "C" int Port_TextFileReload(int file, void* dst) {
    if (gTextArchive.empty() || file < 0 || file >= kTextTables || dst == nullptr) return 0;
    const uint32_t off = Be32(gTextArchive.data() + 16 + 16 * file), size = Be32(gTextArchive.data() + 16 + 16 * file + 4);
    memcpy(dst, gTextArchive.data() + off, size);
    return 1;
}

// A port.csv string as game text in the current text language (its English cell where the language's is empty; with the
// Japanese ROM, JapaneseString's kana or kanji). The pointer stays valid until the next call for the same id.
extern "C" const char* Port_GameTextString(const char* id) {
    static std::map<std::string, std::string> texts;
    if (id == nullptr) return "";
    const std::string lang = CurrentTextLanguage();
    std::string& text = texts[id];
    text = JapaneseFont() ? JapaneseString(id)
                          : EncodeCell(Port::PortString(id, lang.c_str()), gLang == nullptr && IsGlyphLanguage(lang));
    return text.c_str();
}

// ---- the debug tools' Japanese strings (47580.c) -------------------------------------------------------------------
//
// A few of the debug menu's tools draw Japanese strings kept in their own code: the AI Editor (fragment 76, all its
// labels) and Ogawanoyu (fragment 75, its two size lines). The US game draws them in the US font, which reads EUC-JP as
// Latin-1 garbage. The text entry points (Font_DrawAlignedText, Font_Printf, Font_PrintfAligned) pass every string here: one of
// these, byte for byte, becomes its port.csv row (whose jp cell is the same Japanese text). The Model Viewer and
// Screen Viewer keep an English twin of each string and pick it themselves (Game_GetLanguageMode), so they need none.

namespace {

struct DebugText {
    const char* euc; // the ROM's string, EUC-JP
    const char* id;  // its translation/port.csv row
};

const DebugText kDebugTexts[] = {
    { "\xA5\xE2\xA5\xC7\xA5\xEB %dK", "DEBUG_OGAWANOYU_MODEL_SIZE" }, // モデル %dK
    { "\xA5\xA2\xA5\xCB\xA5\xE1 %dK", "DEBUG_OGAWANOYU_ANIM_SIZE" }, // アニメ %dK
    { "\xA4\xA8\xA1\xBC\xA4\xA2\xA4\xA4\xA4\xC4\xA4\xAF\xA1\xC1\xA4\xEB", "DEBUG_AI_TITLE" }, // えーあいつく〜る
    { "\xA4\xAD\xA4\xB7\xA4\xE7\xA4\xA6", "DEBUG_AI_TEMPERAMENT" }, // きしょう
    { "\xA4\xAB\xA4\xAF\xA4\xEA\xA4\xC4", "DEBUG_AI_PROBABILITY" }, // かくりつ
    { "\xA4\xB3\xA4\xA6\xA4\xAB\xA4\xF3", "DEBUG_AI_SWITCH" }, // こうかん
    { "\xA4\xEF\xA4\xB6\xA4\xB3\xA4\xA6\xA4\xAB\xA4\xF3", "DEBUG_AI_MOVE_SWITCH" }, // わざこうかん
    { "\xA4\xB3\xA4\xA6\xA4\xB2\xA4\xAD", "DEBUG_AI_ATTACK" }, // こうげき
    { "\xA4\xDC\xA4\xA6\xA4\xAE\xA4\xE7", "DEBUG_AI_DEFENSE" }, // ぼうぎょ
    { "\xA4\xC8\xA4\xAF\xA4\xB7\xA4\xE5", "DEBUG_AI_SPECIAL" }, // とくしゅ
    { "\xA5\xB3\xA5\xF3\xA5\xDC", "DEBUG_AI_COMBO" }, // コンボ
    { "\xA4\xCD\xA4\xE0\xA4\xEB", "DEBUG_AI_SLEEP" }, // ねむる
    { "\xA4\xC9\xA4\xAF", "DEBUG_AI_POISON" }, // どく
    { "\xA4\xE4\xA4\xB1\xA4\xC9", "DEBUG_AI_BURN" }, // やけど
    { "\xA4\xB3\xA4\xAA\xA4\xEA", "DEBUG_AI_FREEZE" }, // こおり
    { "\xA4\xDE\xA4\xD2", "DEBUG_AI_PARALYSIS" }, // まひ
    { "\xA4\xD2\xA4\xEB\xA4\xDF", "DEBUG_AI_FLINCH" }, // ひるみ
    { "\xA4\xB3\xA4\xF3\xA4\xE9\xA4\xF3", "DEBUG_AI_CONFUSION" }, // こんらん
    { "\xA4\xE4\xA4\xC9\xA4\xEA\xA4\xAE", "DEBUG_AI_LEECH_SEED" }, // やどりぎ
    { "\xA5\xA2\xA5\xF3\xA5\xB3\xA1\xBC\xA5\xEB", "DEBUG_AI_ENCORE" }, // アンコール
    { "\xA5\xE1\xA5\xED\xA5\xE1\xA5\xED", "DEBUG_AI_ATTRACT" }, // メロメロ
    { "\xA4\xCE\xA4\xED\xA4\xA4", "DEBUG_AI_CURSE" }, // のろい
    { "\xA4\xB3\xA4\xA6\xA4\xB2\xA4\xADUP", "DEBUG_AI_ATTACK_UP" }, // こうげきUP
    { "\xA4\xDC\xA4\xA6\xA4\xAE\xA4\xE7UP", "DEBUG_AI_DEFENSE_UP" }, // ぼうぎょUP
    { "\xA4\xB9\xA4\xD0\xA4\xE4\xA4\xB5UP", "DEBUG_AI_SPEED_UP" }, // すばやさUP
    { "\xA4\xC8\xA4\xAF\xA4\xB3\xA4\xA6UP", "DEBUG_AI_SP_ATK_UP" }, // とくこうUP
    { "\xA4\xC8\xA4\xAF\xA4\xDC\xA4\xA6UP", "DEBUG_AI_SP_DEF_UP" }, // とくぼうUP
    { "\xA5\xD2\xA5\xC3\xA5\xC8UP", "DEBUG_AI_ACCURACY_UP" }, // ヒットUP
    { "\xA4\xAB\xA4\xA4\xA4\xD2UP", "DEBUG_AI_EVASION_UP" }, // かいひUP
    { "\xA4\xB3\xA4\xA6\xA4\xB2\xA4\xAD" "DW", "DEBUG_AI_ATTACK_DOWN" }, // こうげきDW
    { "\xA4\xDC\xA4\xA6\xA4\xAE\xA4\xE7" "DW", "DEBUG_AI_DEFENSE_DOWN" }, // ぼうぎょDW
    { "\xA4\xB9\xA4\xD0\xA4\xE4\xA4\xB5" "DW", "DEBUG_AI_SPEED_DOWN" }, // すばやさDW
    { "\xA4\xC8\xA4\xAF\xA4\xB3\xA4\xA6" "DW", "DEBUG_AI_SP_ATK_DOWN" }, // とくこうDW
    { "\xA4\xC8\xA4\xAF\xA4\xDC\xA4\xA6" "DW", "DEBUG_AI_SP_DEF_DOWN" }, // とくぼうDW
    { "\xA5\xD2\xA5\xC3\xA5\xC8" "DW", "DEBUG_AI_ACCURACY_DOWN" }, // ヒットDW
    { "\xA4\xAB\xA4\xA4\xA4\xD2" "DW", "DEBUG_AI_EVASION_DOWN" }, // かいひDW
    { "\xA4\xD2\xA4\xAB\xA4\xEA\xA4\xCE\xA4\xAB\xA4\xD9", "DEBUG_AI_LIGHT_SCREEN" }, // ひかりのかべ
    { "\xA4\xB7\xA4\xED\xA4\xA4\xA4\xAD\xA4\xEA", "DEBUG_AI_MIST" }, // しろいきり
    { "\xA4\xAD\xA4\xA2\xA4\xA4\xA4\xC0\xA4\xE1", "DEBUG_AI_FOCUS_ENERGY" }, // きあいだめ
    { "\xA5\xEA\xA5\xD5\xA5\xEC\xA5\xAF\xA5\xBF\xA1\xBC", "DEBUG_AI_REFLECT" }, // リフレクター
    { "\xA4\xAB\xA4\xCA\xA4\xB7\xA4\xD0\xA4\xEA", "DEBUG_AI_DISABLE" }, // かなしばり
    { "\xA4\xCB\xA4\xDB\xA4\xF3\xA4\xD0\xA4\xEC", "DEBUG_AI_SUNNY_DAY" }, // にほんばれ
    { "\xA4\xA2\xA4\xDE\xA4\xB4\xA4\xA4", "DEBUG_AI_RAIN_DANCE" }, // あまごい
    { "\xA4\xB9\xA4\xCA\xA4\xA2\xA4\xE9\xA4\xB7", "DEBUG_AI_SANDSTORM" }, // すなあらし
    { "\xA4\xCB\xA4\xB2\xA4\xE9\xA4\xEC\xA4\xCA\xA4\xA4", "DEBUG_AI_NO_ESCAPE" }, // にげられない
    { "\xA5\xD0\xA5\xC8\xA5\xF3\xA5\xBF\xA5\xC3\xA5\xC1", "DEBUG_AI_BATON_PASS" }, // バトンタッチ
    { "\xA4\xE6\xA4\xD3\xA4\xD5\xA4\xEA", "DEBUG_AI_METRONOME" }, // ゆびふり
    { "\xA5\xC6\xA5\xAF\xA5\xB9\xA5\xC1\xA5\xE3", "DEBUG_AI_CONVERSION" }, // テクスチャ
    { "\xA5\xC6\xA5\xAF\xA5\xB9\xA5\xC1\xA5\xE3" "2", "DEBUG_AI_CONVERSION_2" }, // テクスチャ2
    { "\xA5\xED\xA5\xC3\xA5\xAF\xA5\xAA\xA5\xF3", "DEBUG_AI_LOCK_ON" }, // ロックオン
    { "\xA4\xA6\xA4\xE9\xA4\xDF", "DEBUG_AI_SPITE" }, // うらみ
    { "\xA4\xC1\xA4\xEA\xA4\xE7\xA4\xA6", "DEBUG_AI_STATUS_CURE" }, // ちりょう
    { "\xA4\xC9\xA4\xED\xA4\xDC\xA4\xA6", "DEBUG_AI_THIEF" }, // どろぼう
    { "\xA4\xCD\xA4\xB4\xA4\xC8", "DEBUG_AI_SLEEP_TALK" }, // ねごと
    { "\xA4\xDE\xA4\xE2\xA4\xEB", "DEBUG_AI_PROTECT" }, // まもる
    { "\xA4\xDE\xA4\xAD\xA4\xD3\xA4\xB7", "DEBUG_AI_SPIKES" }, // まきびし
    { "\xA4\xDF\xA4\xE4\xA4\xD6\xA4\xEB", "DEBUG_AI_FORESIGHT" }, // みやぶる
    { "\xA4\xDB\xA4\xED\xA4\xD3", "DEBUG_AI_PERISH_SONG" }, // ほろび
    { "\xA4\xB7\xA4\xF3\xA4\xD4", "DEBUG_AI_SAFEGUARD" }, // しんぴ
    { "\xA4\xDF\xA4\xE9\xA4\xA4", "DEBUG_AI_FUTURE_SIGHT" }, // みらい
    { "\xA4\xAB\xA4\xA4\xA4\xD5\xA4\xAF", "DEBUG_AI_HP_RECOVERY" }, // かいふく
    { "\xA4\xE2\xA4\xCE\xA4\xDE\xA4\xCD", "DEBUG_AI_MIMIC" }, // ものまね
    { "\xA4\xD5\xA4\xAD\xA4\xC8\xA4\xD0\xA4\xB7", "DEBUG_AI_WHIRLWIND" }, // ふきとばし
    { "\xA4\xBE\xA4\xAF\xA4\xBB\xA4\xA4\xA4\xB1\xA4\xA4\xA4\xB5\xA4\xF3", "DEBUG_AI_TYPE_CALC" }, // ぞくせいけいさん
    { "\xA4\xB8\xA4\xD6\xA4\xF3\xA4\xB3\xA4\xA6\xA4\xAB\xA4\xF3", "DEBUG_AI_SELF_SWITCH" }, // じぶんこうかん
    { "\xA4\xB3\xA4\xA6\xA4\xAB\xA4\xF3\xA4\xB9\xA4\xA4\xA4\xBD\xA4\xAF", "DEBUG_AI_PREDICT_SWITCH" }, // こうかんすいそく
    { "\xA5\xE9\xA5\xF3\xA5\xC0\xA5\xE0\xA5\xA8\xA5\xF3\xA5\xC8\xA5\xEA\xA1\xBC", "DEBUG_AI_RANDOM_ENTRY" }, // ランダムエントリー
    { "\xA4\xBB\xA4\xF3\xA4\xC8\xA4\xA6\xA4\xB1\xA4\xA4\xA4\xB5\xA4\xF3", "DEBUG_AI_BATTLE_CALC" }, // せんとうけいさん
    { "\xA5\xA8\xA1\xBC\xA5\xB9\xA4\xAC\xA4\xBB\xA4\xF3\xA4\xC8\xA4\xA6", "DEBUG_AI_ACE_LEADS" }, // エースがせんとう
    { "\xA5\xA8\xA5\xF3\xA5\xC8\xA5\xEA\xA1\xBC\xA4\xCF\xA4\xF3\xA4\xA4", "DEBUG_AI_ENTRY_RANGE" }, // エントリーはんい
    { "\xA5\xDD\xA5\xB1" "1\xA4\xB7\xA4\xE5\xA4\xC4\xA4\xB8\xA4\xE7\xA4\xA6", "DEBUG_AI_FIRST_ENTERS" }, // ポケ1しゅつじょう
    { "\xA5\xDD\xA5\xB1" "1\xA4\xBB\xA4\xF3\xA4\xC8\xA4\xA6", "DEBUG_AI_FIRST_LEADS" }, // ポケ1せんとう
    { "\xA5\xE9\xA5\xF3\xA5\xC0\xA5\xE0\xA4\xB3\xA4\xA6\xA4\xB2\xA4\xAD", "DEBUG_AI_RANDOM_ATTACK" }, // ランダムこうげき
    { "\xA4\xEF\xA4\xB6" "1\xA4\xF2\xA4\xC4\xA4\xAB\xA4\xA6", "DEBUG_AI_USE_MOVE_1" }, // わざ1をつかう
    { "\xA4\xB8\xA4\xE3\xA4\xAF\xA4\xC6\xA4\xF3\xA4\xB1\xA4\xA4\xA4\xA8\xA4\xF3", "DEBUG_AI_AVOID_WEAKNESS" }, // じゃくてんけいえん
    { "\xA5\xA8\xA1\xBC\xA5\xB9\xA4\xBB\xA4\xF3\xA4\xBF\xA4\xAF", "DEBUG_AI_PICK_ACE" }, // エースせんたく
    { "\xA5\xE9\xA5\xB9\xA5\xDD\xA5\xB1\xA4\xB7\xA4\xE5\xA4\xC4\xA4\xB8\xA4\xE7\xA4\xA6", "DEBUG_AI_LAST_ENTERS" }, // ラスポケしゅつじょう
    { "3\xA4\xB9\xA4\xAF\xA4\xDF\xA5\xA8\xA5\xF3\xA5\xC8\xA5\xEA\xA1\xBC", "DEBUG_AI_TRIANGLE_ENTRY" }, // 3すくみエントリー
    { "\xA4\xA2\xA4\xA4\xA4\xC6\xA4\xCE\xA4\xEF\xA4\xB6\xA4\xF2\xA4\xDF\xA4\xEB", "DEBUG_AI_READ_FOE_MOVES" }, // あいてのわざをみる
    { "\xA4\xD2\xA4\xC3\xA4\xC1\xA4\xE5\xA4\xA6\xA4\xF2\xA4\xB3\xA4\xA6\xA4\xEA\xA4\xE7", "DEBUG_AI_SURE_HITS" }, // ひっちゅうをこうりょ
    { "\xA4\xCA\xA4\xB7(1)", "DEBUG_AI_NO_1" }, // なし(1)
    { "\xA4\xA2\xA4\xEA(0)", "DEBUG_AI_YES_0" }, // あり(0)
    { "\xA4\xCA\xA4\xB7(0)", "DEBUG_AI_NO_0" }, // なし(0)
    { "\xA4\xA2\xA4\xEA(1)", "DEBUG_AI_YES_1" }, // あり(1)
};

} // namespace

extern "C" const char* Port_DebugTextTranslate(const char* text) {
    if (text == nullptr || JapaneseFont()) return text;
    // Only a string with an EUC-JP character (two bytes 0xA1-0xFE) can be one; game text never has one
    const uint8_t* p = (const uint8_t*)text;
    while (p[0] != 0 && !(p[0] >= 0xA1 && p[0] != 0xFF && p[1] >= 0xA1 && p[1] != 0xFF)) p++;
    if (p[0] == 0) return text;
    static const std::map<std::string, const char*> ids = [] {
        std::map<std::string, const char*> m;
        for (const DebugText& t : kDebugTexts) m.emplace(t.euc, t.id);
        return m;
    }();
    const auto it = ids.find(text);
    return it != ids.end() ? Port_GameTextString(it->second) : text;
}

// The debug menu's text file 0x42 keeps three names in romaji in the US ROM: the menu's おがわのゆ ("Ogawanoyu"), the
// Back Up Editor's title バッかつくん ("BAKKATSUKUN"), as every western ROM does, and its ジムリーダー・ジョウト row
// ("GYM LEADER-JYOTO"), which only the English text spells so (the other ROMs and the AI translations write JOHTO). The
// Japanese ROM's font draws its own kana, so it keeps them.
extern "C" const char* Port_DebugMenuTextOverride(int file, int index) {
    if (file != 0x42 || JapaneseFont()) return nullptr;
    switch (index) {
        case 5: return Port_GameTextString("DEBUG_MENU_OGAWANOYU");
        case 75: return Port_GameTextString("DEBUG_BACKUP_TITLE");
        case 86:
            return gLang == nullptr && CurrentTextLanguage() == "en" ? Port_GameTextString("DEBUG_BACKUP_GYM_LEADER_JOHTO")
                                                                     : nullptr;
        default: return nullptr;
    }
}

// ---- text drawn in the Unicode glyphs (47580.c, text_glyphs.cpp) -----------------------------------------------------

extern "C" int Port_TextGlyphsActive(void) {
    return gLang == nullptr && IsGlyphLanguage(gTextLang);
}

extern "C" uint32_t Port_TextWideCodepoint(uint8_t lead, uint8_t trail) {
    if (lead < kWideLead || lead >= 0x90 || trail < 0x80) return 0;
    const size_t index = (size_t)(lead - kWideLead) * 0x80 + (trail - 0x80);
    return index < gWide.size() ? gWide[index] : 0;
}

// ---- the announcer's language (the Options' VOICE row) ---------------------------------------------------------------
//
// The announcer is the voice sample banks 5, 6 and 8 and the sound fonts 5, 6 and 8 that play them, plus the lists the
// game draws its comments from (290C0.c D_80091B90). Any European or Japanese ROM the player provided brings its
// announcer. Its fonts and banks are copied into a cartridge window of their own (kAnnouncerWindow, two of them, so a
// switch never overwrites bytes the sound driver may still be reading) and the US tables' entries for them point
// there: the sequences, the other fonts and the music stay the US ones (the European ROMs' sequences are timed for
// 50 Hz). The text and the announcer are chosen apart: the language ROM picks the text, the VOICE row the announcer
// (by default the language ROM's, else English).
//
// "Provided": the launcher's language ROM and every European or Japanese Stadium 2 ROM in the folder of the US ROM or
// of the language ROM (PORT_ANNOUNCER_ROMS=<path>[;<path>...] adds files). Each is checked by its SHA-1 when it is
// first used.

extern "C" const char* CVarGetString(const char* name, const char* defaultValue);

namespace {

constexpr uint32_t kUsFontBase = 0x4AD450;   // D_4AD450 (libaudio/load.c)
constexpr uint32_t kUsSampleBase = 0x50F7E0; // D_50F7E0
constexpr uint32_t kUsFontTable = 0x86960, kUsSampleTable = 0x86F30; // D_80085D60, D_80086330 in the ROM
constexpr int kAnnouncerEntries[3] = { 5, 6, 8 };
constexpr uint32_t kAnnouncerWindow[2] = { 0x08000000u, 0x0A000000u }; // after the language ROM's (language_rom.h)
constexpr uint32_t kAnnouncerWindowSize = 0x02000000u;
static_assert(PORT_LANGUAGE_ROM_BASE + PORT_LANGUAGE_ROM_SIZE <= kAnnouncerWindow[0] &&
                  kAnnouncerWindow[1] + kAnnouncerWindowSize <= PORT_TEXT_ARCHIVE_BASE,
              "the cartridge windows (language_rom.h) overlap");
static_assert(kAnnouncerWindow[1] + kAnnouncerWindowSize <= PORT_PICTURE_ARCHIVE_BASE,
              "the picture archive's window (language_rom.h) overlaps an announcer's");
constexpr uint32_t kRomSize = 0x04000000u;
// Languages in the project's order (en, es, jp, pt, de, ko, fr, it) that have an announcer
constexpr const char* kAnnouncerOrder[] = { "en", "es", "jp", "de", "fr", "it" };

struct AnnouncerRom {
    std::string code, path;
};
std::vector<AnnouncerRom> gAnnouncerRoms; // the choices; [0] is English (the US ROM)

struct AnnouncerSlot {
    std::string code;
    std::vector<uint8_t> bytes;  // fonts then banks, seen at kAnnouncerWindow[slot]
    uint32_t font[3], fontSize[3], bank[3], bankSize[3]; // cartridge addresses
    std::vector<uint8_t> commentLists;
};
AnnouncerSlot gAnnouncerSlots[2];
// Window in use by the sound driver (-1: the US announcer) and the one it is to switch to; the switch itself happens on
// the audio thread (Port_AnnouncerTakeSwitch), the loading on the game thread
std::atomic<int> gAnnouncerApplied{ -1 };
std::atomic<int> gAnnouncerTarget{ -1 };
std::atomic<int> gAnnouncerPending{ 0 };
std::mutex gAnnouncerLock; // a switch being loaded vs the audio thread taking one
std::string gAnnouncerCode = "en";
bool gAnnouncerTablesSeen = false;
uint32_t gUsFont[3], gUsFontSize[3], gUsBank[3], gUsBankSize[3];
std::vector<uint8_t> gUsCommentLists;

std::string PathUtf8(const std::filesystem::path& p) {
    const auto u8 = p.u8string();
    return std::string(u8.begin(), u8.end());
}

const LanguageRomInfo* AudioInfo(const std::string& code) {
    for (const LanguageRomInfo& info : kLanguageRoms) {
        if (code == info.code && info.fontTable != 0) return &info;
    }
    return nullptr;
}

// The language of a European or Japanese Stadium 2 ROM (big-endian .z64) by its header's game code, "" otherwise
std::string HeaderLanguage(const std::filesystem::path& path) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec) || std::filesystem::file_size(path, ec) != kRomSize) return "";
    FILE* f = Port::OpenFileUtf8(PathUtf8(path).c_str(), "rb");
    if (f == nullptr) return "";
    uint8_t head[0x40] = {};
    const size_t got = fread(head, 1, sizeof head, f);
    fclose(f);
    if (got != sizeof head || Be32(head) != 0x80371240u || memcmp(head + 0x3B, "NP3", 3) != 0) return "";
    switch (head[0x3E]) {
        case 'S': return "es";
        case 'J': return "jp";
        case 'D': return "de";
        case 'F': return "fr";
        case 'I': return "it";
        default: return "";
    }
}

// Calls consider(path) for every file in `dir` ("" the current folder)
template <typename F> void ScanFolder(const std::filesystem::path& dir, F&& consider) {
    std::error_code ec;
    for (auto it = std::filesystem::directory_iterator(dir.empty() ? "." : dir, ec);
         !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
        consider(it->path());
    }
}

// The announcers provided with the US ROM `usRom` and the language ROM `languageRom` ("" for none), English first
std::vector<AnnouncerRom> FindAnnouncerRoms(const std::string& usRom, const std::string& languageRom) {
    std::map<std::string, std::string> found;
    auto consider = [&](const std::filesystem::path& p) {
        const std::string code = HeaderLanguage(p);
        if (!code.empty() && found.find(code) == found.end()) found[code] = PathUtf8(p);
    };
    std::vector<std::filesystem::path> dirs;
    if (!languageRom.empty()) {
        consider(std::filesystem::u8path(languageRom)); // the launcher's language ROM first
        dirs.push_back(std::filesystem::u8path(languageRom).parent_path());
    }
    if (const char* extra = getenv("PORT_ANNOUNCER_ROMS"); extra != nullptr) {
        std::string list = extra;
        for (size_t at = 0; at <= list.size();) {
            const size_t end = std::min(list.find(';', at), list.size());
            if (end > at) consider(std::filesystem::u8path(list.substr(at, end - at)));
            at = end + 1;
        }
    }
    if (!usRom.empty()) dirs.push_back(std::filesystem::u8path(usRom).parent_path());
    for (const auto& dir : dirs) {
        ScanFolder(dir, consider);
    }
    std::vector<AnnouncerRom> roms = { { "en", usRom } };
    for (const char* code : kAnnouncerOrder) {
        if (auto it = found.find(code); it != found.end()) roms.push_back({ code, it->second });
    }
    return roms;
}

// Copies `code`'s announcer into window `slot`; "" when done, else why not
std::string LoadAnnouncerSlot(const AnnouncerRom& rom, int slot) {
    const LanguageRomInfo* info = AudioInfo(rom.code);
    if (info == nullptr) return "no announcer";
    FILE* f = Port::OpenFileUtf8(rom.path.c_str(), "rb");
    if (f == nullptr) return "cannot be read";
    std::vector<uint8_t> data(kRomSize);
    const size_t got = fread(data.data(), 1, data.size(), f);
    fclose(f);
    if (got != data.size() || Port::Sha1Hex(data.data(), data.size()) != info->sha1) return "is not a ROM the port knows";
    AnnouncerSlot& s = gAnnouncerSlots[slot];
    s.code = rom.code;
    s.bytes.clear();
    auto take = [&](uint32_t table, uint32_t base, int entry, uint32_t* addr, uint32_t* size) {
        const uint8_t* e = data.data() + table + 16 + entry * 16;
        const uint32_t at = base + Be32(e), n = Be32(e + 4);
        if (at + n > data.size() || s.bytes.size() + n > kAnnouncerWindowSize) return false;
        *addr = kAnnouncerWindow[slot] + (uint32_t)s.bytes.size();
        *size = n;
        s.bytes.insert(s.bytes.end(), data.begin() + at, data.begin() + at + n);
        s.bytes.resize((s.bytes.size() + 15) & ~(size_t)15);
        return true;
    };
    for (int i = 0; i < 3; i++) {
        if (!take(info->fontTable, info->fontBase, kAnnouncerEntries[i], &s.font[i], &s.fontSize[i]) ||
            !take(info->sampleTable, info->sampleBase, kAnnouncerEntries[i], &s.bank[i], &s.bankSize[i])) {
            return "has an audio table the port does not expect";
        }
    }
    s.commentLists.assign(data.begin() + info->commentLists, data.begin() + info->commentLists + kCommentListsSize);
    return "";
}

// The comment lists for the announcer in use: the US ones, or the US lists given that language's lines
void ApplyCommentLists() {
    uint8_t* us = (uint8_t*)Lift_Resolve(kCommentLists);
    if (us == nullptr || gUsCommentLists.empty()) return;
    memcpy(us, gUsCommentLists.data(), kCommentListsSize);
    const int target = gAnnouncerTarget.load();
    if (target >= 0) RemapCommentLists(us, gAnnouncerSlots[target].commentLists.data(), gAnnouncerSlots[target].code.c_str());
}

void AnnouncerAfterLift() {
    if (const uint8_t* us = (const uint8_t*)Lift_Resolve(kCommentLists); us != nullptr && gUsCommentLists.empty()) {
        gUsCommentLists.assign(us, us + kCommentListsSize);
    }
    ApplyCommentLists();
}

int AnnouncerRead(uint32_t off, void* dst, size_t n) {
    for (int slot = 0; slot < 2; slot++) {
        const AnnouncerSlot& s = gAnnouncerSlots[slot];
        if (off >= kAnnouncerWindow[slot] && off - kAnnouncerWindow[slot] < kAnnouncerWindowSize) {
            const size_t at = off - kAnnouncerWindow[slot];
            if (at < s.bytes.size()) memcpy(dst, s.bytes.data() + at, std::min(n, s.bytes.size() - at));
            return 1;
        }
    }
    return 0;
}

// Switches to choice `code` (its bytes in the free window), "" when done
std::string SwitchAnnouncer(const std::string& code) {
    if (code == gAnnouncerCode) return "";
    std::lock_guard<std::mutex> lock(gAnnouncerLock);
    int target = -1;
    if (code != "en") {
        auto rom = std::find_if(gAnnouncerRoms.begin(), gAnnouncerRoms.end(), [&](const AnnouncerRom& r) { return r.code == code; });
        if (rom == gAnnouncerRoms.end()) return "not provided";
        target = gAnnouncerApplied.load() == 0 ? 1 : 0; // (the window the sound driver is not reading)
        if (const std::string error = LoadAnnouncerSlot(*rom, target); !error.empty()) {
            const std::string why = rom->path + " " + error;
            gAnnouncerRoms.erase(rom);
            return why;
        }
    }
    gAnnouncerCode = code;
    gAnnouncerTarget = target;
    gAnnouncerPending = 1;
    ApplyCommentLists();
    fprintf(stderr, "[language] announcer: %s\n", code.c_str());
    return "";
}

} // namespace

std::vector<std::pair<std::string, std::string>> Port::FindLanguageRomsBeside(const std::string& usRom) {
    std::vector<std::pair<std::string, std::string>> roms;
    if (usRom.empty()) return roms;
    std::map<std::string, std::string> found;
    ScanFolder(std::filesystem::u8path(usRom).parent_path(), [&](const std::filesystem::path& p) {
        const std::string code = HeaderLanguage(p);
        // (the first by name when a folder holds two dumps of one language)
        if (!code.empty() && (found.find(code) == found.end() || PathUtf8(p) < found[code])) found[code] = PathUtf8(p);
    });
    for (const char* code : kAnnouncerOrder) { // (every language ROM the port knows has an announcer)
        if (auto it = found.find(code); it != found.end()) roms.emplace_back(code, it->second);
    }
    return roms;
}

std::vector<std::string> Port::AnnouncerLanguages(const std::string& usRom, const std::string& languageRom) {
    std::vector<std::string> codes;
    for (const AnnouncerRom& rom : FindAnnouncerRoms(usRom, languageRom)) codes.push_back(rom.code);
    return codes;
}

std::string Port::LoadHowToPlayPictures(const std::string& usRom) {
    gPictureArchive.clear();
    if (gLang != nullptr && strcmp(gLang->code, "jp") == 0) {
        return ""; // the language ROM's entry 13 has them
    }
    std::string jpPath;
    for (const auto& [code, path] : FindLanguageRomsBeside(usRom)) {
        if (code == "jp") jpPath = path;
    }
    const LanguageRomInfo* jp = nullptr;
    for (const LanguageRomInfo& info : kLanguageRoms) {
        if (strcmp(info.code, "jp") == 0) jp = &info;
    }
    if (jpPath.empty() || jp == nullptr) {
        return "no Japanese ROM beside the US one";
    }
    FILE* f = Port::OpenFileUtf8(jpPath.c_str(), "rb");
    if (f == nullptr) {
        return "cannot open " + jpPath;
    }
    auto readAt = [f](uint32_t at, uint8_t* dst, size_t n) {
        return fseek(f, (long)at, SEEK_SET) == 0 && fread(dst, 1, n, f) == n;
    };
    // The archive the game reads now: the language ROM's or the US ROM's, and the cartridge offset it is seen at
    const uint8_t* rom = gLang != nullptr ? gLangRom.data() : Port::RomData();
    const uint32_t table = gLang != nullptr ? gLang->romTable : kUsRomTable;
    const uint32_t base = Be32(rom + table + kPictureEntry * 4);
    const uint32_t seenAt = (gLang != nullptr ? PORT_LANGUAGE_ROM_BASE : 0) + base;
    const uint32_t count = Be32(rom + base + 12);
    uint8_t word[4];
    if (!readAt(jp->romTable + kPictureEntry * 4, word, 4)) {
        fclose(f);
        return "cannot read " + jpPath;
    }
    const uint32_t jpBase = Be32(word);
    std::vector<uint8_t> jpHead(16 + count * 16);
    if (!readAt(jpBase, jpHead.data(), jpHead.size()) || Be32(jpHead.data() + 12) != count) {
        fclose(f);
        return "the Japanese ROM's picture archive does not match";
    }
    std::vector<uint8_t> out(rom + base, rom + base + 16 + count * 16);
    // The other files stay where they are: BinArchive adds the archive's offset back to these unsigned 32-bit offsets
    for (uint32_t i = 0; i < count; i++) {
        PutBe32(out, 16 + i * 16, seenAt + Be32(out.data() + 16 + i * 16) - PORT_PICTURE_ARCHIVE_BASE);
    }
    for (int file : kHowToPlayPictures) {
        const uint8_t* entry = jpHead.data() + 16 + file * 16;
        const uint32_t size = Be32(entry + 4);
        const size_t at = (out.size() + 0xF) & ~(size_t)0xF;
        out.resize(at + size);
        if (size < 16 || !readAt(jpBase + Be32(entry), out.data() + at, size) || memcmp(out.data() + at, "PRESJPEG", 8) != 0) {
            fclose(f);
            return "the Japanese ROM's How to play pictures do not match";
        }
        PutBe32(out, 16 + file * 16, (uint32_t)at);
        PutBe32(out, 16 + file * 16 + 4, size);
    }
    fclose(f);
    gPictureArchive = std::move(out);
    return "";
}

std::string Port::LoadJapaneseDecorations(const std::string& usRom) {
    gModelArchive.clear();
    const LanguageRomInfo* jp = nullptr;
    for (const LanguageRomInfo& info : kLanguageRoms) {
        if (strcmp(info.code, "jp") == 0) jp = &info;
    }
    if (jp == nullptr) {
        return "the Japanese ROM is not known";
    }
    const bool isLanguageRom = gLang != nullptr && strcmp(gLang->code, "jp") == 0;
    std::string jpPath;
    FILE* f = nullptr;
    if (!isLanguageRom) {
        for (const auto& [code, path] : FindLanguageRomsBeside(usRom)) {
            if (code == "jp") jpPath = path;
        }
        if (jpPath.empty()) {
            return "no Japanese ROM beside the US one";
        }
        f = Port::OpenFileUtf8(jpPath.c_str(), "rb");
        if (f == nullptr) {
            return "cannot open " + jpPath;
        }
    }
    auto readAt = [f](uint32_t at, uint8_t* dst, size_t n) {
        if (f != nullptr) {
            return fseek(f, (long)at, SEEK_SET) == 0 && fread(dst, 1, n, f) == n;
        }
        if (at > gLangRom.size() || n > gLangRom.size() - at) return false;
        memcpy(dst, gLangRom.data() + at, n);
        return true;
    };
    const uint8_t* rom = Port::RomData();
    const uint32_t base = Be32(rom + kUsRomTable + kModelEntry * 4);
    const uint32_t count = Be32(rom + base + 12);
    const uint32_t extra = (uint32_t)std::size(kJapaneseDecorations);
    std::string error;
    std::vector<uint8_t> out(rom + base, rom + base + 16 + count * 16);
    if (count != PORT_JP_DECOR_MODEL_FIRST) {
        error = "the model archive does not match";
    } else {
        PutBe32(out, 12, count + extra);
        // Its own files stay where they are (as in LoadHowToPlayPictures)
        for (uint32_t i = 0; i < count; i++) {
            PutBe32(out, 16 + i * 16, base + Be32(out.data() + 16 + i * 16) - PORT_MODEL_ARCHIVE_BASE);
        }
        out.resize(16 + (count + extra) * 16);
        for (uint32_t i = 0; i < extra && error.empty(); i++) {
            const ExtraModelFile& from = kJapaneseDecorations[i];
            uint8_t word[4];
            uint8_t row[16];
            uint32_t archive = 0;
            bool ok = readAt(jp->romTable + from.entry * 4, word, 4);
            if (ok) {
                archive = Be32(word);
                ok = readAt(archive + 16 + from.file * 16, row, sizeof row);
            }
            const uint32_t size = ok ? Be32(row + 4) : 0;
            const size_t at = (out.size() + 0xF) & ~(size_t)0xF;
            if (size >= 16 && size < 0x100000) {
                out.resize(at + size);
                ok = readAt(archive + Be32(row), out.data() + at, size) && memcmp(out.data() + at, "PERS-SZP", 8) == 0;
            } else {
                ok = false;
            }
            if (!ok) {
                error = "the Japanese ROM's My Room decorations do not match";
                break;
            }
            memcpy(out.data() + 16 + (count + i) * 16, row, sizeof row);
            PutBe32(out, 16 + (count + i) * 16, (uint32_t)at);
        }
    }
    if (f != nullptr) fclose(f);
    if (error.empty()) gModelArchive = std::move(out);
    return error;
}

extern "C" int Port_JapaneseDecorationsFromRom(void) {
    return !gModelArchive.empty();
}

void Port::LoadAnnouncer(const std::string& usRom) {
    const char* languageRom = getenv("PORT_LANGUAGE_ROM");
    gAnnouncerRoms = FindAnnouncerRoms(usRom, languageRom != nullptr ? languageRom : "");
    // the choice kept from the VOICE row or the launcher's Sound panel, else the language ROM's announcer, else English
    std::string want = CVarGetString("gPort.Announcer", "");
    if (const char* env = getenv("PORT_ANNOUNCER"); env != nullptr) want = env;
    if (want.empty()) want = gLang != nullptr && AudioInfo(gLang->code) != nullptr ? gLang->code : "en";
    if (const std::string error = SwitchAnnouncer(want); !error.empty()) {
        fprintf(stderr, "[language] announcer %s: %s; English instead\n", want.c_str(), error.c_str());
    }
}

// Before the audio tables are swapped to host order (libaudio/load.c): the US entries of the announcer's fonts and banks are
// kept, and point at the chosen announcer's window
extern "C" void Port_LangRomPatchAudioTables(uint8_t* fontTable, uint8_t* sampleTable) {
    for (int i = 0; i < 3; i++) {
        uint8_t* f = fontTable + 16 + kAnnouncerEntries[i] * 16;
        uint8_t* b = sampleTable + 16 + kAnnouncerEntries[i] * 16;
        gUsFont[i] = kUsFontBase + Be32(f);
        gUsFontSize[i] = Be32(f + 4);
        gUsBank[i] = kUsSampleBase + Be32(b);
        gUsBankSize[i] = Be32(b + 4);
    }
    std::lock_guard<std::mutex> lock(gAnnouncerLock);
    gAnnouncerTablesSeen = true;
    const int target = gAnnouncerTarget.load();
    gAnnouncerPending = 0;
    gAnnouncerApplied = target;
    if (target < 0) return;
    const AnnouncerSlot& s = gAnnouncerSlots[target];
    std::vector<uint8_t> v(4);
    for (int i = 0; i < 3; i++) {
        uint8_t* f = fontTable + 16 + kAnnouncerEntries[i] * 16;
        uint8_t* b = sampleTable + 16 + kAnnouncerEntries[i] * 16;
        if (s.fontSize[i] != gUsFontSize[i]) continue; // (the European and Japanese fonts all have the US sizes)
        PutBe32(v, 0, s.font[i] - kUsFontBase); // (wraps: the table's base is added back when the driver starts)
        memcpy(f, v.data(), 4);
        PutBe32(v, 0, s.bank[i] - kUsSampleBase);
        memcpy(b, v.data(), 4);
        PutBe32(v, 0, s.bankSize[i]);
        memcpy(b + 4, v.data(), 4);
    }
}

// On the audio thread, once per audio frame (libaudio/load.c): when the VOICE row picked another announcer, its fonts' and
// banks' cartridge addresses and sizes (fonts and banks 5, 6, 8; the tables are in host order then, addresses
// absolute), and 1; else 0
extern "C" int Port_AnnouncerTakeSwitch(uint32_t* font, uint32_t* fontSize, uint32_t* bank, uint32_t* bankSize) {
    std::unique_lock<std::mutex> lock(gAnnouncerLock, std::try_to_lock);
    if (!lock.owns_lock() || !gAnnouncerTablesSeen || !gAnnouncerPending.exchange(0)) return 0;
    const int target = gAnnouncerTarget.load();
    gAnnouncerApplied = target;
    for (int i = 0; i < 3; i++) {
        const AnnouncerSlot* s = target >= 0 ? &gAnnouncerSlots[target] : nullptr;
        const bool use = s != nullptr && s->fontSize[i] == gUsFontSize[i];
        font[i] = use ? s->font[i] : gUsFont[i];
        fontSize[i] = gUsFontSize[i];
        bank[i] = use ? s->bank[i] : gUsBank[i];
        bankSize[i] = use ? s->bankSize[i] : gUsBankSize[i];
    }
    return 1;
}

extern "C" int Port_AnnouncerCount(void) {
    return (int)gAnnouncerRoms.size();
}

extern "C" int Port_AnnouncerChoice(void) {
    for (size_t i = 0; i < gAnnouncerRoms.size(); i++) {
        if (gAnnouncerRoms[i].code == gAnnouncerCode) return (int)i;
    }
    return 0;
}

extern "C" const char* Port_AnnouncerCode(void) {
    return gAnnouncerCode.c_str();
}

// Choice `choice`'s name in its own language (LANGUAGE_NATIVE_*), in capitals, as game text
extern "C" const char* Port_AnnouncerName(int choice) {
    static std::string names[8];
    if (choice < 0 || choice >= (int)gAnnouncerRoms.size() || choice >= 8) return "";
    std::string id = "LANGUAGE_NATIVE_";
    for (char c : gAnnouncerRoms[choice].code) id += (char)toupper((unsigned char)c);
    std::string name = Port::PortString(id.c_str(), "en");
    if (JapaneseFont() && gAnnouncerRoms[choice].code == "jp") {
        return (names[choice] = JapaneseString("LANGUAGE_NATIVE_JP")).c_str();
    }
    if (JapaneseFont()) { // (the Japanese font has no accented capitals: plain Latin letters)
        std::string plain;
        for (size_t i = 0; i < name.size();) {
            const uint32_t cp = NextCodepoint(name, i);
            plain += cp == 0xF1 ? 'n' : cp < 0x80 ? (char)cp : 'e';
        }
        name = plain;
    }
    names[choice] = GameCaps(name);
    return names[choice].c_str();
}

// The VOICE row picked choice `choice`: the announcer switches at once and the choice is kept (gPort.Announcer)
extern "C" void Port_AnnouncerSet(int choice) {
    if (choice < 0 || choice >= (int)gAnnouncerRoms.size()) return;
    const std::string code = gAnnouncerRoms[choice].code;
    if (const std::string error = SwitchAnnouncer(code); !error.empty()) {
        fprintf(stderr, "[language] announcer %s: %s\n", code.c_str(), error.c_str());
        return;
    }
    CVarSetString("gPort.Announcer", code.c_str());
    CVarSave();
}

// ---- the announcer's subtitles (hippodrome-utils docs/specs/SUBTITLES.md; drawn by enhancements/subtitles.c) --------

// gPort.Subtitles: 0 off (the default), else on. PORT_SUBTITLE_TEST turns the default on so its pinned line shows. Every announcer line has a subtitle when on, in whatever language
// the announcer speaks (no "non-native only" value, as SUBTITLES.md has: every dub has the same lines)

extern "C" int Port_SubtitlesOn(void) {
    const char* test = getenv("PORT_SUBTITLE_TEST");
    return CVarGetInteger("gPort.Subtitles", (test != nullptr && test[0] != '\0') ? 1 : 0) != 0;
}

extern "C" void Port_SubtitlesSetOn(int on) {
    CVarSetInteger("gPort.Subtitles", on ? 1 : 0);
    CVarSave();
}

// Line `id`'s subtitle (UTF-8) in the text's language, nullptr for none: the row SUBTITLE_ANNOUNCER_<code>_<id> when
// that announcer says something else than the English one, else SUBTITLE_ANNOUNCER_<id> (id: four hex digits, the
// sound id the game queues: 0x3xxx sound font 5's line xxx, 0x2xxx font 6's). nullptr too when subtitles are off.
extern "C" const char* Port_SubtitleText(uint32_t id) {
    if (!Port_SubtitlesOn()) return nullptr;
    const std::string text = CurrentTextLanguage();
    static std::string modText;
    if (modText = Port::AnnouncerModText(id, text); !modText.empty()) return modText.c_str(); // a mod's own words
    const bool kana = Port_JapaneseKana() != 0; // (in the game's font too: Port_LangRomGlyph)
    const bool moves = gLang == nullptr && text == "pt" && PortugueseMovesOn();
    auto shown = [&](const char* row, const char* s) -> const char* {
        if (s == nullptr || (!kana && !moves)) return s;
        if (kana) return Port::KanaString(row);
        static std::map<std::string, std::string> lines; // (kept: the caller holds the pointer while the line shows)
        auto it = lines.find(row);
        if (it == lines.end()) it = lines.emplace(row, Port::PortugueseMovesInSubtitle(row, s)).first;
        return it->second.c_str();
    };
    char row[48];
    if (gAnnouncerCode != "en") {
        snprintf(row, sizeof row, "SUBTITLE_ANNOUNCER_%s_%04X", gAnnouncerCode.c_str(), (unsigned)id);
        for (char* c = row + 19; *c != '_'; c++) *c = (char)toupper((unsigned char)*c);
        if (const char* s = Port::FindPortString(row, text.c_str())) return shown(row, s);
    }
    snprintf(row, sizeof row, "SUBTITLE_ANNOUNCER_%04X", (unsigned)id);
    return shown(row, Port::FindPortString(row, text.c_str()));
}

std::string Port::AnnouncerScriptLanguage() {
    return CurrentTextLanguage();
}

std::string Port::AnnouncerScript(uint32_t id, const std::string& text, bool kana) {
    char row[32];
    snprintf(row, sizeof row, "SUBTITLE_ANNOUNCER_%04X", (unsigned)id);
    const char* s = Port::FindPortString(row, text.c_str());
    if (s != nullptr && kana && text == "jp") s = Port::KanaString(row);
    if (s != nullptr && gLang == nullptr && text == "pt" && PortugueseMovesOn()) return Port::PortugueseMovesInSubtitle(row, s);
    return s != nullptr ? s : "";
}

std::string Port::AnnouncerRomFor(const std::string& language) {
    for (const AnnouncerRom& rom : gAnnouncerRoms) {
        if (rom.code == language) return rom.path;
    }
    return "";
}

std::string Port::ReadAnnouncerSounds(const std::string& language, const std::string& rom, AnnouncerSounds& out) {
    const bool english = language == "en";
    const LanguageRomInfo* info = english ? nullptr : AudioInfo(language);
    if (!english && info == nullptr) return "has no announcer";
    FILE* f = rom.empty() ? nullptr : Port::OpenFileUtf8(rom.c_str(), "rb");
    if (f == nullptr) return "cannot be read";
    std::vector<uint8_t> data(kRomSize);
    const size_t got = fread(data.data(), 1, data.size(), f);
    fclose(f);
    if (got != data.size()) return "is not a ROM the port knows";
    if (english) {
        if (!CheckRomDump(data.data(), data.size()).empty()) return "is not a ROM the port knows";
        EuropeanRomToUsLayout(data);
    } else if (Port::Sha1Hex(data.data(), data.size()) != info->sha1) {
        return "is not a ROM the port knows";
    }
    const auto take = [&](uint32_t table, uint32_t base, int entry, std::vector<uint8_t>& bytes) {
        const uint8_t* e = data.data() + table + 16 + entry * 16;
        const uint32_t at = base + Be32(e), size = Be32(e + 4);
        if (at > data.size() || size > data.size() - at) return false;
        bytes.assign(data.begin() + at, data.begin() + at + size);
        return true;
    };
    const uint32_t fontTable = english ? kUsFontTable : info->fontTable;
    for (int i = 0; i < 2; i++) {
        if (!take(fontTable, english ? kUsFontBase : info->fontBase, kAnnouncerEntries[i], out.font[i]) ||
            !take(english ? kUsSampleTable : info->sampleTable, english ? kUsSampleBase : info->sampleBase, kAnnouncerEntries[i], out.bank[i])) {
            return "has an audio table the port does not expect";
        }
        out.count[i] = Be16(data.data() + fontTable + 16 + kAnnouncerEntries[i] * 16 + 14);
    }
    return "";
}

// The Options' Subtitles row's label as game text in capitals
extern "C" const char* Port_SubtitlesLabel(void) {
    static std::string label;
    label = JapaneseFont() ? JapaneseString("OPTIONS_TEXT_SUBTITLES")
                           : GameCaps(Port::PortString("OPTIONS_TEXT_SUBTITLES", CurrentTextLanguage().c_str()));
    return label.c_str();
}
