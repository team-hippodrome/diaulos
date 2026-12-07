// The language ROM (language_rom.h): a European ROM whose text, worded pictures and announcer replace the US ones.
#include "language_rom.h"
#include "data_lift.h"
#include "file_io.h"
#include "rom_check.h"
#include "app_file.h"
#include "Engine.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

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
    // The Game Boy character table used without a Game Boy cartridge (615D0.c D_80097680, set by func_800609D0
    // from func_8003514C's mode): the US ROM starts at the English one (D_80097380); the European ROMs start at
    // D_80097480 (modes 2, 3: French, German) or D_80097580 (modes 4, 5: Italian, Spanish). With the English table a
    // name with an accent (the Spanish ROM's trainer "ROLAN" with an acute A) is not found, and func_80060B28 loops
    // forever when the battle starts.
    uint32_t gbCharTable;
    // the announcer's comment candidate lists (290C0.c D_80091B90) in this ROM: ROM offset of its copy
    uint32_t commentLists;
};

constexpr LanguageRomInfo kLanguageRoms[] = {
    // Pokemon Stadium 2 (Spain), NP3S
    { "es", "ab1cdf753bed70487923ea3129278e45d6325773", 0x4385A0, 0x86C80, 0x87250, 0x87340, 0x87BE0, 0x14376F0,
      0x4AE3D0, 0x510760, 0x80097580, 0x92AB0 },
    // Pokemon Stadium 2 (France), NP3F
    { "fr", "d7e13535b671024a92822db01507e87bd42f68ec", 0x438290, 0x86A80, 0x87050, 0x87140, 0x879E0, 0x140F9F0,
      0x4AE0C0, 0x510450, 0x80097480, 0x928B0 },
    // Pokemon Stadium 2 (Germany), NP3D
    { "de", "6de05180d77e73dcf32d57af7c8c1529c7acda59", 0x438440, 0x86BC0, 0x87190, 0x87280, 0x87B20, 0x149F4B0,
      0x4AE270, 0x510600, 0x80097480, 0x929F0 },
    // Pokemon Stadium 2 (Italy), NP3I
    { "it", "4926db649c76521f61ae51c13e452a2c8001354c", 0x4385C0, 0x86CA0, 0x87270, 0x87360, 0x87C00, 0x1366F60,
      0x4AE3F0, 0x510780, 0x80097580, 0x92AD0 },
};

constexpr uint32_t kGbCharTablePointer = 0x80097680; // D_80097680
constexpr uint32_t kCommentLists = 0x80091B90;       // D_80091B90
constexpr uint32_t kCommentListsSize = 0x588;
constexpr uint32_t kCommentListsStart = 0x10; // the lists follow the root {calls, first node} and one node

// ROM table entries taken from the language ROM: the archives whose files differ between the US and European ROMs,
// with the same number of files (so the US code finds the same file at the same index): 1 textures (4CC20.c
// RM_TEXTURES: menu signs and other pictures with words on them), 2 the text archive (RM_TEXT), 3, 8 (RM_IMAGES),
// 11 (the Gym Leader Castle, team entry and battle prep archive), 12 and 13. Entry 9 differs too but is read by
// offsets kept in code (the Game Boy Tower, the menu widgets), so it stays the US one.
constexpr int kRomTableEntries[] = { 1, 2, 3, 8, 11, 12, 13 };

// The AI translation (translation/en.csv, one column): the US text archive rebuilt with its strings, seen at cartridge
// offset PORT_TEXT_ARCHIVE_BASE
constexpr uint32_t kUsTextArchive = 0x1D70000; // the US ROM table's entry 2
constexpr int kTextTables = 331;
std::vector<uint8_t> gTextArchive;
std::string gTextLang;

std::vector<uint8_t> gLangRom;
const LanguageRomInfo* gLang = nullptr;
uint32_t gBanksSeen = 0; // sample banks read from the language ROM so far (the log line)
bool gLangAudio = false; // the announcer too (the audio tables matched the US ones)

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

// A translation cell (UTF-8, translation/README.md's format) as the western ROMs' text bytes: Latin-1, the font's
// ♀ 0xBE and ♂ 0xA9, \xNN for a raw byte. Letters the font has no glyph for are spelled with ones it has: Œ as OE,
// the ― dash as -, Portuguese Ã and Õ without the tilde (OPÇÕES drew as OPÇ ES).
std::string EncodeCell(const std::string& cell) {
    std::string out;
    for (size_t i = 0; i < cell.size();) {
        const unsigned char c = (unsigned char)cell[i];
        if (c == '\\' && i + 3 < cell.size() && cell[i + 1] == 'x' && isxdigit((unsigned char)cell[i + 2]) &&
            isxdigit((unsigned char)cell[i + 3])) {
            out += (char)strtol(cell.substr(i + 2, 2).c_str(), nullptr, 16);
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
        if (cp == 0x2640) out += (char)0xBE;
        else if (cp == 0x2642) out += (char)0xA9;
        else if (cp == 0xC3 || cp == 0xD5) out += cp == 0xC3 ? 'A' : 'O'; // (Ã Õ ã õ: no glyph in the font)
        else if (cp == 0xE3 || cp == 0xF5) out += cp == 0xE3 ? 'a' : 'o';
        else if (cp == 0x0152) out += "OE";
        else if (cp == 0x0153) out += "oe";
        else if (cp >= 0x2010 && cp <= 0x2015) out += '-';
        else if (cp < 0x100) out += (char)cp;
        else out += '?';
    }
    return out;
}

} // namespace

namespace {

// The AI translations' cells, encoded (EncodeCell): [language][table][index], "" where the cell is empty
constexpr const char* kAiLanguages[] = { "es", "fr", "de", "it", "pt" };
std::vector<std::vector<std::vector<std::string>>> gCells;
std::vector<uint32_t> gSlotSize; // each text file's room in the rebuilt archive: its largest version, so the layout
                                 // stays the same whatever the language (the game keeps the file table it opened)

int AiLanguageIndex(const std::string& lang) {
    for (int i = 0; i < (int)std::size(kAiLanguages); i++) {
        if (lang == kAiLanguages[i]) return i;
    }
    return -1;
}

const uint8_t* UsTextArchive() {
    const uint8_t* rom = Port::RomData();
    if (rom == nullptr || Port::RomSize() < kUsTextArchive + 16 + 16 * kTextTables ||
        Be32(rom + kUsTextArchive + 12) != (uint32_t)kTextTables) {
        return nullptr;
    }
    return rom + kUsTextArchive;
}

// Text file t of the US archive in language `lang` (-1 English): u32 count, count u32 offsets, the strings
std::vector<uint8_t> BuildTextFile(const uint8_t* us, int t, int lang) {
    const uint32_t off = Be32(us + 16 + 16 * t), size = Be32(us + 16 + 16 * t + 4);
    const uint8_t* file = us + off;
    if (size < 4) {
        return std::vector<uint8_t>(file, file + size);
    }
    const uint32_t count = Be32(file);
    std::vector<uint8_t> out(4 + 4 * (size_t)count);
    PutBe32(out, 0, count);
    const auto* cells = lang >= 0 ? &gCells[lang][t] : nullptr;
    for (uint32_t i = 0; i < count; i++) {
        PutBe32(out, 4 + 4 * i, (uint32_t)out.size());
        const char* original = (const char*)file + Be32(file + 4 + 4 * i);
        if (cells != nullptr && i < cells->size() && !(*cells)[i].empty() && original[0] != '\0') {
            out.insert(out.end(), (*cells)[i].begin(), (*cells)[i].end());
        } else {
            out.insert(out.end(), original, original + strlen(original));
        }
        out.push_back(0);
    }
    return out;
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
    gCells.assign(std::size(kAiLanguages), std::vector<std::vector<std::string>>(kTextTables));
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
            list[index] = EncodeCell(row[cols[l]]);
        }
    }
    gSlotSize.assign(kTextTables, 0);
    for (int t = 0; t < kTextTables; t++) {
        for (int l = -1; l < (int)std::size(kAiLanguages); l++) {
            gSlotSize[t] = std::max(gSlotSize[t], (uint32_t)((BuildTextFile(us, t, l).size() + 15) & ~(size_t)15));
        }
    }
    return "";
}

} // namespace

std::string Port::LoadTextTranslation(const char* lang) {
    const uint8_t* us = UsTextArchive();
    if (us == nullptr) {
        return "the US text archive was not found";
    }
    const std::string code = lang != nullptr ? lang : "";
    const int l = AiLanguageIndex(code);
    if (l < 0 && !code.empty() && code != "en") {
        return "no AI translation for " + code;
    }
    if (const std::string error = LoadCells(us); !error.empty()) {
        return error;
    }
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

std::string Port::LoadLanguageRom(const char* path) {
    gLang = nullptr;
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
            gLangAudio = true;
            fprintf(stderr, "[language] %s ROM %s: text and announcer from it\n", info.code, path);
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
void RemapCommentLists() {
    uint8_t* us = (uint8_t*)Lift_Resolve(kCommentLists);
    if (us == nullptr || gLang->commentLists + kCommentListsSize > gLangRom.size()) {
        return;
    }
    const uint8_t* lang = gLangRom.data() + gLang->commentLists;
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
            slot[0] = 0; // keeps its room; func_80028ADC plays nothing for an empty list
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
                gLang->code, cut);
    }
}

namespace {

// The Game Boy character table for the AI translation: the European one of the nearest ROM (its accents), English
// back on the US one (D_80097380)
void SetTextGbCharTable() {
    void** table = (void**)Lift_Resolve(kGbCharTablePointer);
    void* target = Lift_Resolve(gTextLang.empty() ? 0x80097380 : gTextLang == "fr" || gTextLang == "de" ? 0x80097480
                                                                                                       : 0x80097580);
    if (table != nullptr && target != nullptr) {
        *table = target;
    }
}

} // namespace

extern "C" void Port_LangRomPatchResident(void) {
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
    // the audio tables must have as many entries as the US ones (checked again when the sound driver starts)
    for (const auto& t : { std::pair<uint32_t, uint32_t>{ 0x80086420, gLang->seqTable },
                           { 0x80085D60, gLang->fontTable }, { 0x80086330, gLang->sampleTable } }) {
        const uint8_t* usTable = (const uint8_t*)Lift_Resolve(t.first);
        if (usTable == nullptr || Be16(usTable) != Be16(gLangRom.data() + t.second)) {
            fprintf(stderr, "[language] the %s ROM's audio tables differ from the US ones: announcer stays English\n",
                    gLang->code);
            gLangAudio = false;
        }
    }
    if (gLangAudio) {
        RemapCommentLists();
    }
}

extern "C" int Port_LangRomActive(void) {
    return gLang != nullptr;
}

extern "C" const char* Port_LangRomCode(void) {
    return gLang != nullptr ? gLang->code : "";
}

extern "C" int Port_LangRomRead(uint32_t off, void* dst, size_t n) {
    if (!gTextArchive.empty() && off >= PORT_TEXT_ARCHIVE_BASE && off - PORT_TEXT_ARCHIVE_BASE < gTextArchive.size()) {
        const size_t at = off - PORT_TEXT_ARCHIVE_BASE;
        memcpy(dst, gTextArchive.data() + at, std::min(n, gTextArchive.size() - at));
        return 1;
    }
    if (gLang == nullptr || off < PORT_LANGUAGE_ROM_BASE || off >= PORT_TEXT_ARCHIVE_BASE) {
        return 0;
    }
    size_t at = off - PORT_LANGUAGE_ROM_BASE;
    if (at >= gLangRom.size()) {
        return 0;
    }
    memcpy(dst, gLangRom.data() + at, std::min(n, gLangRom.size() - at));
    // the log names each sample bank the first time the sound driver reads from it (the announcer's are 5, 6 and 8)
    if (gLangAudio && at >= gLang->sampleBase) {
        const uint8_t* table = gLangRom.data() + gLang->sampleTable;
        const int banks = std::min<int>((int16_t)Be16(table), 32);
        for (int i = 0; i < banks; i++) {
            const uint32_t start = gLang->sampleBase + Be32(table + 16 + i * 16);
            const uint32_t size = Be32(table + 16 + i * 16 + 4);
            if (at >= start && at < start + size && !(gBanksSeen & (1u << i))) {
                gBanksSeen |= 1u << i;
                fprintf(stderr, "[language] sample bank %d read from the %s ROM\n", i, gLang->code);
            }
        }
    }
    return 1;
}

extern "C" void Port_LangRomPatchRomTable(int32_t* table, int count) {
    if (!gTextArchive.empty() && count > 2) {
        table[2] = (int32_t)PORT_TEXT_ARCHIVE_BASE; // the text archive
    }
    if (gLang == nullptr) {
        return;
    }
    for (int entry : kRomTableEntries) {
        if (entry < count) {
            table[entry] = (int32_t)(PORT_LANGUAGE_ROM_BASE + Be32(gLangRom.data() + gLang->romTable + entry * 4));
        }
    }
}

extern "C" void Port_LangRomPatchAudioTables(uint8_t* seqTable, uint8_t* fontTable, uint8_t* sampleTable,
                                             uint8_t* seqFontTable) {
    if (gLang == nullptr || !gLangAudio) {
        return;
    }
    const uint8_t* rom = gLangRom.data();
    struct {
        const char* name;
        uint8_t* us;
        uint32_t lang;
    } tables[] = { { "sequence", seqTable, gLang->seqTable },
                   { "sound font", fontTable, gLang->fontTable },
                   { "sample bank", sampleTable, gLang->sampleTable } };
    // The US code picks sequences, fonts and banks by number, so the language ROM's tables must have as many entries
    for (const auto& t : tables) {
        if (Be16(rom + t.lang) != Be16(t.us)) {
            fprintf(stderr, "[language] the %s ROM's %s table has %d entries, the US one %d: announcer stays English\n",
                    gLang->code, t.name, Be16(rom + t.lang), Be16(t.us));
            gLangAudio = false; // the text stays the language ROM's
            return;
        }
    }
    const int sequences = (int16_t)Be16(seqTable);
    const size_t usSeqFonts = SeqFontTableSize(seqFontTable, 0x10000, sequences);
    const size_t langSeqFonts = SeqFontTableSize(rom + gLang->seqFontTable, 0x10000, sequences);
    for (const auto& t : tables) {
        memcpy(t.us, rom + t.lang, AudioTableSize(t.us));
    }
    if (usSeqFonts != 0 && usSeqFonts == langSeqFonts) {
        memcpy(seqFontTable, rom + gLang->seqFontTable, usSeqFonts);
    } else {
        fprintf(stderr, "[language] sequence font tables differ in size (%zu, %zu): the US one stays\n", usSeqFonts,
                langSeqFonts);
    }
}

extern "C" uint32_t Port_LangRomAudioBase(int kind, uint32_t usBase) {
    if (gLang == nullptr || !gLangAudio) {
        return usBase;
    }
    switch (kind) {
        case 0:
            return PORT_LANGUAGE_ROM_BASE + gLang->seqBase;
        case 1:
            return PORT_LANGUAGE_ROM_BASE + gLang->fontBase;
        case 2:
            return PORT_LANGUAGE_ROM_BASE + gLang->sampleBase;
        default:
            return usBase;
    }
}

// ---- the Options screen's Language row (fragment22_14B090.c) -------------------------------------------------------

namespace Port {
const char* PortString(const char* id, const char* lang); // port_text.cpp
}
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

// UTF-8 as the game font's capital letters (Latin-1, the menus' style)
std::string GameCaps(const std::string& utf8) {
    std::string out;
    for (char c : EncodeCell(utf8)) {
        unsigned char b = (unsigned char)c;
        if (b >= 'a' && b <= 'z') b -= 0x20;
        else if (b >= 0xE0 && b <= 0xFE && b != 0xF7) b -= 0x20; // (not ß, ÿ has no Latin-1 capital)
        out += (char)b;
    }
    return out;
}

} // namespace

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

// The row's label in the current text language (OPTIONS_TEXT_LANGUAGE), in capitals
extern "C" const char* Port_TextLanguageLabel(void) {
    static std::string label;
    label = GameCaps(Port::PortString("OPTIONS_TEXT_LANGUAGE", CurrentTextLanguage().c_str()));
    return label.c_str();
}

// Choice `choice`'s name in its own language (LANGUAGE_NATIVE_*), in capitals
extern "C" const char* Port_TextLanguageName(int choice) {
    static std::string names[8];
    const auto choices = TextLanguageChoices();
    if (choice < 0 || choice >= (int)choices.size() || choice >= 8) return "";
    std::string id = "LANGUAGE_NATIVE_";
    for (char c : choices[choice]) id += (char)toupper((unsigned char)c);
    names[choice] = GameCaps(Port::PortString(id.c_str(), "en"));
    return names[choice].c_str();
}

// Switches the game's text to choice `choice` at once: the text archive is rebuilt in the same layout and the text
// files the game has loaded are read again in place. Kept in gPort.TextLanguage (the launcher's setting too).
extern "C" void Port_TextLanguageSet(int choice) {
    const auto choices = TextLanguageChoices();
    if (gLang != nullptr || choice < 0 || choice >= (int)choices.size() || choices[choice] == CurrentTextLanguage()) {
        return;
    }
    const std::string code = choices[choice] == "en" ? "" : choices[choice];
    if (const std::string error = Port::LoadTextTranslation(code.c_str()); !error.empty()) {
        fprintf(stderr, "[language] %s: %s\n", choices[choice].c_str(), error.c_str());
        return;
    }
    SetTextGbCharTable();
    Port_TextArchiveReload();
    CVarSetString("gPort.TextLanguage", code.c_str());
    CVarSave();
}

// Copies text file `file` of the rebuilt archive to dst (its whole slot); 0 without one
extern "C" int Port_TextFileReload(int file, void* dst) {
    if (gTextArchive.empty() || file < 0 || file >= kTextTables || dst == nullptr) return 0;
    const uint32_t off = Be32(gTextArchive.data() + 16 + 16 * file), size = Be32(gTextArchive.data() + 16 + 16 * file + 4);
    memcpy(dst, gTextArchive.data() + off, size);
    return 1;
}
