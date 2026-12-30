// Pokémon out of the games' save files (saved_mons.h). Checked against PKHeX on saves of every game listed here, each
// Pokémon and value (tools/saves/dump_saved_mons.cpp prints them); tables of numbers are in saved_mon_tables.inc.
//
// Since Generation 3 a Pokémon has a checksum, or is known to be good by its place, so what does not fit is left out.
#include "saved_mons.h"

#include "gb_gen2_save.h"
#include "gb_jp_save.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <map>
#include <stdexcept>

namespace SavedMons {
namespace {

#include "saved_mon_tables.inc"

using Bytes = std::vector<uint8_t>;

// A part of a file. Reading outside of it throws, and the file is then no save
struct View {
    const uint8_t* data = nullptr;
    size_t size = 0;
    View() = default;
    View(const Bytes& bytes) : data(bytes.data()), size(bytes.size()) {}
    View(const uint8_t* at, size_t length) : data(at), size(length) {}
    void Need(size_t at, size_t length) const {
        if (at > size || length > size - at) throw std::out_of_range("past the end of the save");
    }
    View Part(size_t at, size_t length) const {
        Need(at, length);
        return { data + at, length };
    }
    uint8_t operator[](size_t at) const {
        Need(at, 1);
        return data[at];
    }
    uint32_t Get(size_t at, int bytes) const { // little-endian
        Need(at, bytes);
        uint32_t value = 0;
        for (int i = bytes; i-- > 0;) value = value << 8 | data[at + i];
        return value;
    }
    int U16(size_t at) const { return (int)Get(at, 2); }
    uint32_t U32(size_t at) const { return Get(at, 4); }
    int B16(size_t at) const { return (*this)[at] << 8 | (*this)[at + 1]; } // big-endian
    uint32_t B32(size_t at) const { return (uint32_t)B16(at) << 16 | (uint32_t)B16(at + 2); }
    Bytes Copy() const { return Bytes(data, data + size); }
};

void Put16(Bytes& to, size_t at, uint32_t value) {
    to.at(at + 1) = (uint8_t)(value >> 8);
    to.at(at) = (uint8_t)value;
}

const Game& GameOf(const std::string& id) {
    for (const Game& game : Games())
        if (game.id == id) return game;
    throw std::logic_error(id);
}

// ---- what the numbers mean ----

template <size_t N> std::string NameOf(const char* const (&names)[N], int number) {
    return number > 0 && number < (int)N ? names[number] : "";
}

std::string Letters(const std::string& text) {
    std::string out;
    for (unsigned char c : text)
        if (isalnum(c)) out += (char)tolower(c);
    return out;
}

int LevelOf(int number, uint32_t exp) {
    const auto needed = [&](int n) {
        const int cube = n * n * n;
        switch (kGrowth[number]) {
        case 1:
            if (n < 50) return cube * (100 - n) / 50;
            if (n < 68) return cube * (150 - n) / 100;
            if (n < 98) return cube * ((1911 - 10 * n) / 3) / 500;
            return cube * (160 - n) / 100;
        case 2:
            if (n < 15) return cube * ((n + 1) / 3 + 24) / 50;
            if (n < 36) return cube * (n + 14) / 50;
            return cube * (n / 2 + 32) / 50;
        case 3: return cube * 6 / 5 - 15 * n * n + 100 * n - 140;
        case 4: return cube * 4 / 5;
        case 5: return cube * 5 / 4;
        default: return cube;
        }
    };
    int level = 1;
    while (level < 100 && needed(level + 1) <= (int64_t)exp) level++;
    return level;
}

// Fills in the names. False: there is no such Pokémon
bool SetSpecies(Mon& mon, int number, int form) {
    if (number < 1 || number >= (int)std::size(kSpecies)) return false;
    const std::string forms = kSpecies[number];
    mon.number = number;
    mon.form = form;
    mon.base = mon.species = forms.substr(0, forms.find('|'));
    size_t at = 0;
    for (int i = 0; i < form && at != std::string::npos; i++) at = forms.find('|', at + (i > 0));
    if (form > 0 && at != std::string::npos) mon.species = forms.substr(at + 1, forms.find('|', at + 1) - at - 1);
    return true;
}

void AddMove(Mon& mon, int move, int ppUps) {
    const std::string name = NameOf(kMoves, move);
    if (name.empty() || mon.moves.size() == 4) return;
    mon.ppUps[mon.moves.size()] = ppUps & 3;
    mon.moves.push_back(name);
}

void SetNickname(Mon& mon, const std::string& name) {
    const std::string own = mon.number == 29 || mon.number == 32 ? "nidoran" : Letters(mon.base); // (a name has the sign)
    if (Letters(name) != own) mon.nickname = name;
}

void AppendUtf8(std::string& out, int c) {
    if (c < 0x80) {
        out += (char)c;
    } else if (c < 0x800) {
        out += (char)(0xC0 | c >> 6);
        out += (char)(0x80 | (c & 0x3F));
    } else {
        out += (char)(0xE0 | c >> 12);
        out += (char)(0x80 | (c >> 6 & 0x3F));
        out += (char)(0x80 | (c & 0x3F));
    }
}

// Up to max letters; empty if one is not a letter, or of a script the game has no font for. letter: UTF-16
template <class F> std::string Name(int max, F&& letter) {
    std::string out;
    for (int i = 0; i < max; i++) {
        int c = letter(i);
        if (c == 0 || c == 0xFFFF) break;
        if (c >= 0xFF01 && c <= 0xFF5E) c -= 0xFEE0; // as wide as a kana
        if (c == 0xE08E || c == 0x246D) c = 0x2642; // the games' own places for the male and female sign
        else if (c == 0xE08F || c == 0x246E) c = 0x2640;
        else if (c == 0x2019 || c == 0x2018) c = '\'';
        else if (c == 0x3000) c = ' ';
        const bool known = (c >= 0x20 && c < 0x180) || c == 0x2640 || c == 0x2642 || c == 0x2026 || (c >= 0x3000 && c < 0x3100) ||
                           (c >= 0x3400 && c < 0xA000) || (c >= 0xAC00 && c < 0xD7A4);
        if (!known) return "";
        AppendUtf8(out, c);
    }
    return out;
}

template <size_t N> int LetterOf(const uint16_t (&letters)[N], int c) {
    return c >= 0 && c < (int)N && letters[c] != 0 ? letters[c] : 0x7F000; // (no letter: no name)
}

// ---- Generations 1 and 2 ----

// Western names, "" if a letter is not in the table
std::string GameBoyName(View name) {
    static const std::map<int, const char*> kSigns = { { 0x7F, " " }, { 0x9A, "(" }, { 0x9B, ")" }, { 0x9C, ":" }, { 0x9D, ";" }, { 0x9E, "[" }, { 0x9F, "]" }, { 0xBA, "é" }, { 0xC0, "Ä" }, { 0xC1, "Ö" }, { 0xC2, "Ü" }, { 0xC3, "ä" }, { 0xC4, "ö" }, { 0xC5, "ü" }, { 0xE0, "'" }, { 0xE3, "-" }, { 0xE6, "?" }, { 0xE7, "!" }, { 0xE8, "." }, { 0xEF, "♂" }, { 0xF2, "." }, { 0xF3, "/" }, { 0xF4, "," }, { 0xF5, "♀" } };
    std::string out;
    for (size_t i = 0; i < name.size && name[i] != 0x50; i++) {
        const int c = name[i];
        if (c >= 0x80 && c <= 0x99) out += (char)('A' + c - 0x80);
        else if (c >= 0xA0 && c <= 0xB9) out += (char)('a' + c - 0xA0);
        else if (c >= 0xF6) out += (char)('0' + c - 0xF6);
        else if (const auto sign = kSigns.find(c); sign != kSigns.end()) out += sign->second;
        else return "";
    }
    return out;
}

// Stat Exp from at on (hp atk def spe spc) and the DVs after it
void OldStats(Mon& mon, View data, size_t at) {
    static const int kPlaces[5] = { 0, 1, 2, 5, 3 };
    for (int i = 0; i < 5; i++) {
        const int exp = data.B16(at + i * 2);
        int root = 0;
        while (root < 255 && root * root < exp) root++;
        mon.evs[kPlaces[i]] = root;
    }
    mon.evs[4] = mon.evs[3];
    const int dvs = data.B16(at + 10), atk = dvs >> 12, def = dvs >> 8 & 15, spe = dvs >> 4 & 15, spc = dvs & 15;
    const int hp = (atk & 1) << 3 | (def & 1) << 2 | (spe & 1) << 1 | (spc & 1);
    mon.ivs = { hp * 2 + 1, atk * 2 + 1, def * 2 + 1, spc * 2 + 1, spc * 2 + 1, spe * 2 + 1 };
    mon.shiny = def == 10 && spe == 10 && spc == 10 && (atk & 2) != 0;
}

// A party or box: how many, their species, 0xFF, then the Pokémon, trainers' names and nicknames
void ReadList(Save& save, View list, int box, int capacity, int length, bool second) {
    const int count = list[0];
    if (count > capacity || list[1 + count] != 0xFF) return;
    const size_t mons = 2 + capacity, names = mons + (size_t)capacity * (length + 11);
    for (int i = 0; i < count; i++) {
        const View data = list.Part(mons + i * length, length);
        const int moves = second ? 2 : 8, pp = second ? 0x17 : 0x1D;
        Mon mon;
        mon.box = box;
        mon.slot = i;
        if (second && list[1 + i] == 0xFD) continue; // an egg
        const int number = second ? data[0] : data[0] < std::size(kSpecies1) ? kSpecies1[data[0]] : 0;
        if (number > 251 || !SetSpecies(mon, number, 0)) continue;
        mon.level = data[second ? 0x1F : length == 44 ? 0x21 : 3];
        if (mon.level < 1 || mon.level > 100) continue;
        if (second) mon.item2 = data[1];
        for (int m = 0; m < 4; m++) AddMove(mon, data[moves + m], data[pp + m] >> 6);
        OldStats(mon, data, second ? 0xB : 0x11);
        if (number == 201) { // Unown's letter is in the DVs
            const int dvs = data.B16(0x15);
            SetSpecies(mon, number, ((dvs >> 13 & 3) << 6 | (dvs >> 9 & 3) << 4 | (dvs >> 5 & 3) << 2 | (dvs >> 1 & 3)) / 10);
        }
        SetNickname(mon, GameBoyName(list.Part(names + i * 11, 11)));
        save.mons.push_back(mon);
    }
}

uint8_t Sum1(View ram, size_t from, size_t to) {
    uint8_t sum = 0;
    for (size_t i = from; i < to; i++) sum += ram[i];
    return (uint8_t)~sum;
}

// 32 KB as a western cartridge has them
bool ReadGen1(View ram, Save& save) {
    if (ram[0x3523] != Sum1(ram, 0x2598, 0x3523) || ram[0x2F2C] > 6 || ram[0x2F2D + ram[0x2F2C]] != 0xFF) return false;
    save.game = &GameOf("rby");
    ReadList(save, ram.Part(0x2F2C, 0x194), -1, 6, 44, false);
    const int current = ram[0x284C] & 0x7F;
    const bool others = (ram[0x284C] & 0x80) != 0; // before the first change of boxes there is nothing in the rest
    for (int box = 0; box < 12; box++) {
        if (box == current) ReadList(save, ram.Part(0x30C0, 0x462), box, 20, 33, false);
        else if (others) ReadList(save, ram.Part((box < 6 ? 0x4000 : 0x6000) + box % 6 * 0x462, 0x462), box, 20, 33, false);
    }
    return true;
}

bool ReadGen2(View ram, Save& save) {
    const auto sum = [&](size_t from, size_t to) {
        int total = 0;
        for (size_t i = from; i <= to; i++) total += ram[i];
        return total & 0xFFFF;
    };
    const auto isParty = [&](size_t at) { return ram[at] >= 1 && ram[at] <= 6 && ram[at + 1 + ram[at]] == 0xFF; };
    const bool gold = sum(0x2009, 0x2D68) == ram.U16(0x2D69) && isParty(0x288A);
    const bool crystal = !gold && sum(0x2009, 0x2B82) == ram.U16(0x2D0D) && isParty(0x2865);
    if (!gold && !crystal) return false;
    save.game = &GameOf(gold ? "gs" : "crystal");
    ReadList(save, ram.Part(gold ? 0x288A : 0x2865, 0x1AC), -1, 6, 48, true);
    const int current = ram[gold ? 0x2724 : 0x2700] & 0x7F;
    for (int box = 0; box < 14; box++) {
        const size_t own = (box < 7 ? 0x4000 : 0x6000) + box % 7 * 0x450;
        ReadList(save, ram.Part(box == current ? (gold ? 0x2D6C : 0x2D10) : own, 0x44E), box, 20, 32, true);
    }
    return true;
}

bool ReadGameBoy(const Bytes& data, Save& save) {
    const View ram = View(data).Part(0, 0x8000);
    if (ReadGen2(ram, save) || ReadGen1(ram, save)) return true;
    // Japanese and Korean ones by way of the Transfer Pak's conversion
    Bytes western(0x8000);
    std::string name;
    unsigned id;
    if (Port::JapaneseSaveTrainer(data.data(), data.size(), name, id)) {
        Port::GbJpSaveMap map;
        Port::JapaneseSaveToWestern(data.data(), western.data(), map);
        return ReadGen1(western, save);
    }
    for (const auto cart : { Port::Gen2Cart::JapaneseGoldSilver, Port::Gen2Cart::KoreanGoldSilver, Port::Gen2Cart::JapaneseCrystal }) {
        if (cart == Port::Gen2Cart::JapaneseCrystal && data.size() < 0x10000) continue;
        Port::Gen2SaveMap map;
        Port::Gen2CartToWestern(cart, data.data(), data.size(), western.data(), map);
        if (ReadGen2(western, save)) return true;
    }
    return false;
}

// ---- Generation 3 on: Pokémon in four shuffled, encrypted blocks ----

// Where each of the four blocks went, by the 24 orders in the alphabet's order
std::array<int, 4> Places(uint32_t order) {
    std::array<int, 4> blocks = { 0, 1, 2, 3 }, places{};
    for (uint32_t i = 0; i < order % 24; i++) std::next_permutation(blocks.begin(), blocks.end());
    for (int i = 0; i < 4; i++) places[blocks[i]] = i;
    return places;
}

Bytes Ordered(const Bytes& data, size_t start, size_t block, uint32_t order) {
    const auto places = Places(order);
    Bytes out = data;
    for (int i = 0; i < 4; i++) std::copy_n(data.begin() + start + places[i] * block, block, out.begin() + start + i * block);
    return out;
}

uint32_t Sum16(View data) {
    uint32_t sum = 0;
    for (size_t i = 0; i + 1 < data.size; i += 2) sum += (uint32_t)data.U16(i);
    return sum & 0xFFFF;
}

void Crypt(Bytes& data, size_t from, size_t to, uint32_t seed) {
    for (size_t i = from; i + 1 < to; i += 2) {
        seed = seed * 0x41C64E6D + 0x6073;
        Put16(data, i, (data[i] | data[i + 1] << 8) ^ seed >> 16);
    }
}

void Ivs32(Mon& mon, uint32_t bits) {
    static const int kPlaces[6] = { 0, 1, 2, 5, 3, 4 };
    for (int i = 0; i < 6; i++) mon.ivs[kPlaces[i]] = bits >> (i * 5) & 31;
}

void Evs(Mon& mon, View data, size_t at) {
    mon.evs = { data[at], data[at + 1], data[at + 2], data[at + 4], data[at + 5], data[at + 3] };
}

int ShinyValue(uint32_t pid, uint32_t ids) {
    return (int)((pid >> 16 ^ pid ^ ids >> 16 ^ ids) & 0xFFFF);
}

// What follows from the personality value in Generation 3
void FromPid3(Mon& mon, uint32_t pid, uint32_t ids, int abilitySlot) {
    mon.nature = (int)(pid % 25);
    mon.shiny = ShinyValue(pid, ids) < 8;
    const int female = kFemale3[mon.number];
    mon.gender = female == 255 ? 'N' : female == 254 || (int)(pid & 0xFF) < female ? 'F' : 'M';
    mon.ability = NameOf(kAbilities, kAbilities3[mon.number][abilitySlot & 1]);
}

bool SetSpecies3(Mon& mon, int index, uint32_t pid) {
    const int number = index > 0 && index < (int)std::size(kSpecies3) ? kSpecies3[index] : 0;
    const int letter = (int)((pid >> 24 & 3) << 6 | (pid >> 16 & 3) << 4 | (pid >> 8 & 3) << 2 | (pid & 3)) % 28;
    return SetSpecies(mon, number, number == 201 ? letter : 0);
}

std::string Item3(int item) {
    return item > 0 && item < (int)std::size(kItems3) ? NameOf(kItems, kItems3[item]) : "";
}

std::string Name3(View name, bool japanese) {
    return Name((int)name.size, [&](int i) { return name[i] == 0xFF ? 0 : LetterOf(japanese ? kLetters3Japanese : kLetters3, name[i]); });
}

// (Generation 3 does not note whether a name is a nickname)
void SetNickname3(Mon& mon, const std::string& name) {
    const std::string own = std::string("|") + (mon.number < (int)std::size(kNames3) ? kNames3[mon.number] : "") + "|";
    if (own.find("|" + name + "|") == std::string::npos) SetNickname(mon, name);
}

// 80 bytes of a box, or the first 80 of 100 in a party
bool ReadPk3(View raw, Mon& mon) {
    const uint32_t pid = raw.U32(0), ids = raw.U32(4);
    if (raw.U16(0x1C) == 0 && pid == 0) return false;
    Bytes data = raw.Copy();
    for (size_t i = 0x20; i < 0x50; i += 4) {
        const uint32_t word = raw.U32(i) ^ pid ^ ids;
        Put16(data, i, word);
        Put16(data, i + 2, word >> 16);
    }
    if (Sum16(View(data).Part(0x20, 0x30)) != (uint32_t)raw.U16(0x1C)) return false;
    data = Ordered(data, 0x20, 12, pid % 24);
    const View at = data;
    const uint32_t bits = at.U32(0x48);
    if ((bits >> 30 & 1) != 0 || !SetSpecies3(mon, at.U16(0x20), pid)) return false;
    mon.item = Item3(at.U16(0x22));
    mon.level = LevelOf(mon.number, at.U32(0x24));
    for (int m = 0; m < 4; m++) AddMove(mon, at.U16(0x2C + m * 2), at[0x28] >> (m * 2));
    Evs(mon, at, 0x38);
    Ivs32(mon, bits);
    FromPid3(mon, pid, ids, (int)(bits >> 31));
    SetNickname3(mon, Name3(at.Part(8, 10), at[0x12] == 1));
    return true;
}

void Add(Save& save, Mon& mon, int box, int slot) {
    mon.box = box;
    mon.slot = slot;
    save.mons.push_back(std::move(mon));
}

bool ReadGba(View data, Save& save) {
    // two copies of 14 sections of 4 KB, in any order; the newer one that is whole
    std::map<int, View> sections;
    uint32_t newest = 0;
    for (int copy = 0; copy < 2; copy++) {
        std::map<int, View> found;
        uint32_t counter = 0;
        for (int i = 0; i < 14 && (size_t)(copy * 14 + i + 1) * 0x1000 <= data.size; i++) {
            const View section = data.Part((copy * 14 + i) * 0x1000, 0x1000);
            if (section.U32(0xFF8) != 0x08012025 || section.U16(0xFF4) > 13) break;
            found[section.U16(0xFF4)] = section;
            counter = section.U32(0xFFC);
        }
        // (the counter begins at 0xFFFFFFFF on a new cartridge and goes round to 0)
        if (found.size() == 14 && (sections.empty() || (int32_t)(counter - newest) > 0)) {
            sections = found;
            newest = counter;
        }
    }
    if (sections.empty()) return false;
    const uint32_t code = sections[0].U32(0xAC); // 0 in Ruby and Sapphire, 1 in FireRed and LeafGreen, a key in Emerald
    save.game = &GameOf(code == 0 ? "rs" : code == 1 ? "frlg" : "emerald");
    const size_t party = code == 1 ? 0x34 : 0x234;
    for (int i = 0; i < std::min<int>(sections[1][party], 6); i++)
        if (Mon mon; ReadPk3(sections[1].Part(party + 4 + i * 100, 80), mon)) Add(save, mon, -1, i);
    Bytes storage;
    for (int i = 5; i < 14; i++) storage.insert(storage.end(), sections[i].data, sections[i].data + 0xF80);
    for (int i = 0; i < 420; i++)
        if (Mon mon; ReadPk3(View(storage).Part(4 + i * 80, 80), mon)) Add(save, mon, i / 30, i % 30);
    return true;
}

// ---- Colosseum and XD: big-endian, without a checksum for each Pokémon ----

std::array<uint8_t, 20> Sha1(View data) {
    Bytes text = data.Copy();
    text.push_back(0x80);
    while (text.size() % 64 != 56) text.push_back(0);
    for (int i = 7; i >= 0; i--) text.push_back((uint8_t)((uint64_t)data.size * 8 >> (i * 8)));
    uint32_t h[5] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 };
    const auto turn = [](uint32_t x, int n) { return x << n | x >> (32 - n); };
    for (size_t block = 0; block < text.size(); block += 64) {
        uint32_t w[80], a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++) w[i] = i < 16 ? View(text).B32(block + i * 4) : turn(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        for (int i = 0; i < 80; i++) {
            const uint32_t f = i < 20 ? ((b & c) | (~b & d)) + 0x5A827999 : i < 40 ? (b ^ c ^ d) + 0x6ED9EBA1 : i < 60 ? ((b & c) | (b & d) | (c & d)) + 0x8F1BBCDC : (b ^ c ^ d) + 0xCA62C1D6;
            const uint32_t next = turn(a, 5) + f + e + w[i];
            e = d, d = c, c = turn(b, 30), b = a, a = next;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
    }
    std::array<uint8_t, 20> out;
    for (int i = 0; i < 20; i++) out[i] = (uint8_t)(h[i / 4] >> (24 - i % 4 * 8));
    return out;
}

// The two games keep the same things in other places
struct GameCubeLayout {
    int item, pid, ids, name, exp, moves, evs, ivs, ivSize, size;
};

bool ReadGameCubeMon(View at, const GameCubeLayout& layout, bool egg, int abilitySlot, Mon& mon) {
    const uint32_t pid = at.B32(layout.pid);
    if (egg || !SetSpecies3(mon, at.B16(0), pid)) return false;
    mon.item = Item3(at.B16(layout.item));
    mon.level = LevelOf(mon.number, at.B32(layout.exp));
    for (int m = 0; m < 4; m++) AddMove(mon, at.B16(layout.moves + m * 4), at[layout.moves + m * 4 + 3]);
    for (int i = 0; i < 6; i++) { // hp atk def spa spd spe
        mon.evs[i] = std::min(at.B16(layout.evs + i * 2), 255);
        mon.ivs[i] = std::min(layout.ivSize == 2 ? at.B16(layout.ivs + i * 2) : at[layout.ivs + i], 31);
    }
    FromPid3(mon, pid, at.B32(layout.ids), abilitySlot);
    SetNickname3(mon, Name(10, [&](int i) { return at.B16(layout.name + i * 2); }));
    return true;
}

bool ReadColosseum(View file, Save& save) {
    static const GameCubeLayout kLayout = { 0x88, 0x04, 0x14, 0x2E, 0x5C, 0x78, 0x98, 0xA4, 2, 0x138 };
    constexpr size_t kSlot = 0x1E000, kEnd = 0x1DFD8;
    View newest;
    int32_t most = -1;
    for (int i = 0; i < 3; i++) {
        const View slot = file.Part(0x6000 + i * kSlot, kSlot);
        if (const int32_t count = (int32_t)slot.B32(4); count > most) {
            newest = slot;
            most = count;
        }
    }
    if (newest.data == nullptr) return false;
    Bytes data = newest.Copy();
    std::array<uint8_t, 20> key;
    for (int i = 0; i < 20; i++) key[i] = (uint8_t)~newest[kSlot - 20 + i];
    for (size_t at = 0x18; at < kEnd; at += 20) {
        const auto next = Sha1(newest.Part(at, 20));
        for (int i = 0; i < 20; i++) data[at + i] ^= key[i];
        key = next;
    }
    const auto read = [&](size_t at, int box, int slot) {
        const View raw = View(data).Part(at, kLayout.size);
        if (Mon mon; ReadGameCubeMon(raw, kLayout, raw[0xCB] == 1, raw[0xCC], mon)) Add(save, mon, box, slot);
    };
    save.game = &GameOf("colosseum");
    for (int i = 0; i < 6; i++) read(0xA8 + i * kLayout.size, -1, i);
    for (int i = 0; i < 90; i++) read(0xB90 + i * kLayout.size + (i / 30 + 1) * 0x14, i / 30, i % 30);
    return true;
}

bool ReadXd(View file, Save& save) {
    static const GameCubeLayout kLayout = { 0x02, 0x28, 0x24, 0x4E, 0x20, 0x80, 0x9C, 0xA8, 1, 0xC4 };
    constexpr size_t kSlot = 0x28000;
    const View first = file.Part(0x6000, kSlot), second = file.Part(0x6000 + kSlot, kSlot);
    const View newest = (int32_t)second.B32(4) > (int32_t)first.B32(4) ? second : first;
    Bytes data = newest.Copy();
    uint32_t key[4];
    for (int i = 0; i < 4; i++) key[i] = (uint32_t)newest.B16(8 + i * 2);
    for (size_t at = 0x10; at < 0x27FD8; at += 8) {
        for (int i = 0; i < 4; i++) {
            const uint32_t word = (uint32_t)newest.B16(at + i * 2) - key[i];
            data[at + i * 2] = (uint8_t)(word >> 8);
            data[at + i * 2 + 1] = (uint8_t)word;
        }
        const uint32_t a = key[0] + 0x43, b = key[1] + 0x29, c = key[2] + 0x17, d = key[3] + 0x13;
        key[3] = (a >> 12 & 0xF) | (b >> 8 & 0xF0) | (c >> 4 & 0xF00) | (d & 0xF000);
        key[2] = (a >> 8 & 0xF) | (b >> 4 & 0xF0) | (c & 0xF00) | (d << 4 & 0xF000);
        key[1] = (a >> 4 & 0xF) | (b & 0xF0) | (c << 4 & 0xF00) | (d << 8 & 0xF000);
        key[0] = (a & 0xF) | (b << 4 & 0xF0) | (c << 8 & 0xF00) | (d << 12 & 0xF000);
    }
    const View at = data;
    const auto part = [&](int i) { return (size_t)((uint32_t)at.B16(0x40 + i * 4) | (uint32_t)at.B16(0x42 + i * 4) << 16) + 0xA8; };
    const auto read = [&](size_t from, int box, int slot) {
        const View raw = at.Part(from, kLayout.size);
        if (Mon mon; ReadGameCubeMon(raw, kLayout, (raw[0x1D] & 0x80) != 0, raw[0x1D] >> 6 & 1, mon)) Add(save, mon, box, slot);
    };
    save.game = &GameOf("xd");
    for (int i = 0; i < 6; i++) read(part(1) + 0x30 + i * kLayout.size, -1, i);
    for (int i = 0; i < 240; i++) read(part(2) + i * kLayout.size + (i / 30 + 1) * 0x14, i / 30, i % 30);
    return true;
}

// ---- Generations 4 and 5 ----

std::string Name4(View name) {
    return Name(11, [&](int i) {
        const int c = name.U16(i * 2);
        return c == 0xFFFF ? 0 : c >= kFirstKorean4 ? LetterOf(kLetters4Korean, c - kFirstKorean4) : LetterOf(kLetters4, c);
    });
}

// 136 bytes
bool ReadPk4(View raw, bool fifth, Mon& mon) {
    const uint32_t pid = raw.U32(0);
    Bytes data = raw.Copy();
    Crypt(data, 8, 0x88, (uint32_t)raw.U16(6));
    if (Sum16(View(data).Part(8, 0x80)) != (uint32_t)raw.U16(6)) return false;
    data = Ordered(data, 8, 0x20, pid >> 13 & 31);
    const View at = data;
    const uint32_t bits = at.U32(0x38);
    if ((bits >> 30 & 1) != 0 || !SetSpecies(mon, at.U16(8), at[0x40] >> 3)) return false;
    mon.item = NameOf(kItems, at.U16(0xA));
    mon.level = LevelOf(mon.number, at.U32(0x10));
    mon.ability = NameOf(kAbilities, at[0x15]);
    Evs(mon, at, 0x18);
    for (int m = 0; m < 4; m++) AddMove(mon, at.U16(0x28 + m * 2), at[0x34 + m]);
    Ivs32(mon, bits);
    mon.gender = (at[0x40] & 4) ? 'N' : (at[0x40] & 2) ? 'F' : 'M';
    mon.nature = fifth ? at[0x41] : (int)(pid % 25);
    mon.shiny = ShinyValue(pid, at.U32(0xC)) < 8;
    if ((bits >> 31) != 0) mon.nickname = fifth ? Name(11, [&](int i) { return at.U16(0x48 + i * 2); }) : Name4(at.Part(0x48, 22));
    return true;
}

uint16_t Crc16(View data) { // CCITT
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < data.size; i++) {
        crc ^= (uint16_t)(data.data[i] << 8);
        for (int bit = 0; bit < 8; bit++) crc = (uint16_t)(crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1);
    }
    return crc;
}

bool ReadDsFourth(View data, Save& save) {
    static const struct {
        const char* id;
        size_t general, storage, storageSize, footer, party, boxes, boxStride;
    } kGames[] = {
        { "dp", 0xC100, 0xC100, 0x121E0, 0x14, 0x98, 4, 0xFF0 },
        { "platinum", 0xCF2C, 0xCF2C, 0x121E4, 0x14, 0xA0, 4, 0xFF0 },
        { "hgss", 0xF628, 0xF700, 0x12310, 0x10, 0x98, 0, 0x1000 },
    };
    for (const auto& game : kGames) {
        // Two copies of either part, each with a footer: counters, size, a date, and the checksum
        const auto newest = [&](size_t start, size_t size) {
            View best;
            for (size_t copy : { (size_t)0, (size_t)0x40000 }) {
                const View part = data.Part(copy + start, size);
                const size_t footer = size - game.footer;
                if (part.U32(size - 0xC) != size || part.U16(size - 2) != Crc16(part.Part(0, footer))) continue;
                const auto age = [&](View v) { return (uint64_t)(uint32_t)(v.U32(footer) + 1) << 32 | (uint32_t)(v.U32(size - 0x10) + 1); };
                if (best.data == nullptr || age(part) > age(best)) best = part;
            }
            return best;
        };
        const View general = newest(0, game.general);
        if (general.data == nullptr) continue;
        save.game = &GameOf(game.id);
        for (int i = 0; i < std::min<int>(general[game.party - 4], 6); i++)
            if (Mon mon; ReadPk4(general.Part(game.party + i * 236, 136), false, mon)) Add(save, mon, -1, i);
        const View storage = newest(game.storage, game.storageSize);
        for (int i = 0; storage.data != nullptr && i < 540; i++)
            if (Mon mon; ReadPk4(storage.Part(game.boxes + i / 30 * game.boxStride + i % 30 * 136, 136), false, mon)) Add(save, mon, i / 30, i % 30);
        return true;
    }
    return false;
}

bool ReadDsFifth(View data, Save& save) {
    // The checksums' own block is the last of a copy: at its end the checksum of that block
    for (const bool second : { false, true }) {
        const size_t size = second ? 0x26000 : 0x24000, sums = second ? 0x25F00 : 0x23F00, length = second ? 0x94 : 0x8C;
        for (size_t copy : { (size_t)0, size }) {
            const View part = data.Part(copy, size);
            if (part.U16(sums + length + 0xE) != Crc16(part.Part(sums, length))) continue;
            save.game = &GameOf(second ? "b2w2" : "bw");
            for (int i = 0; i < std::min<int>(part[0x18E04], 6); i++)
                if (Mon mon; ReadPk4(part.Part(0x18E08 + i * 220, 136), true, mon)) Add(save, mon, -1, i);
            for (int i = 0; i < 720; i++)
                if (Mon mon; ReadPk4(part.Part(0x400 + i / 30 * 0x1000 + i % 30 * 136, 136), true, mon)) Add(save, mon, i / 30, i % 30);
            return true;
        }
    }
    return false;
}

// ---- Generation 6 on ----

enum Kind { PK6, PK7, PB7, PK8, PA8, PK9, PA9 };

struct ModernLayout {
    int size, nature, gender, genderShift, evs, name, moves, ppUps, ivs, hyper;
};

const ModernLayout& LayoutOf(Kind kind) {
    static const ModernLayout k3ds = { 0xE8, 0x1C, 0x1D, 1, 0x1E, 0x40, 0x5A, 0x66, 0x74, 0xDE };
    static const ModernLayout k6 = { 0xE8, 0x1C, 0x1D, 1, 0x1E, 0x40, 0x5A, 0x66, 0x74, -1 };
    static const ModernLayout kLetsGo = { 0xE8, 0x1C, 0x1D, 1, -1, 0x40, 0x5A, 0x66, 0x74, 0xDE };
    static const ModernLayout k8 = { 0x148, 0x21, 0x22, 2, 0x26, 0x58, 0x72, 0x7E, 0x8C, 0x126 };
    static const ModernLayout kArceus = { 0x168, 0x21, 0x22, 2, -1, 0x60, 0x54, 0x86, 0x94, 0x13E };
    static const ModernLayout k9 = { 0x148, 0x21, 0x22, 1, 0x26, 0x58, 0x72, 0x7E, 0x8C, 0x126 };
    switch (kind) {
    case PK6: return k6;
    case PK7: return k3ds;
    case PB7: return kLetsGo;
    case PK8: return k8;
    case PA8: return kArceus;
    default: return k9;
    }
}

bool ReadModern(View raw, Kind kind, Mon& mon) {
    const ModernLayout& layout = LayoutOf(kind);
    const uint32_t constant = raw.U32(0);
    const size_t size = (size_t)layout.size;
    Bytes data = raw.Part(0, size).Copy();
    if (constant == 0 && raw.U16(6) == 0) return false;
    Crypt(data, 8, size, constant);
    if (Sum16(View(data).Part(8, size - 8)) != (uint32_t)raw.U16(6)) return false;
    data = Ordered(data, 8, (size - 8) / 4, constant >> 13 & 31);
    const View at = data;
    int number = at.U16(8);
    if ((kind == PK9 || kind == PA9) && number >= kFirstSpecies9)
        number = number - kFirstSpecies9 < (int)std::size(kSpecies9) ? kSpecies9[number - kFirstSpecies9] : 0;
    const uint32_t bits = at.U32(layout.ivs);
    const bool handheld = kind <= PB7;
    if ((bits >> 30 & 1) != 0 || !SetSpecies(mon, number, handheld ? at[0x1D] >> 3 : at.U16(0x24))) return false;
    mon.item = NameOf(kItems, at.U16(0xA));
    mon.level = LevelOf(number, at.U32(0x10));
    mon.ability = NameOf(kAbilities, handheld ? at[0x14] : at.U16(0x14));
    mon.nature = at[layout.nature];
    mon.gender = "MFN?"[at[layout.gender] >> layout.genderShift & 3];
    if (layout.evs >= 0) Evs(mon, at, layout.evs);
    for (int m = 0; m < 4; m++) AddMove(mon, at.U16(layout.moves + m * 2), at[layout.ppUps + m]);
    Ivs32(mon, bits);
    if (layout.hyper >= 0) { // trained to count as the best: hp atk def spa spd spe
        for (int i = 0; i < 6; i++)
            if (at[layout.hyper] >> i & 1) mon.ivs[i] = 31;
    }
    mon.shiny = ShinyValue(at.U32(handheld ? 0x18 : 0x1C), at.U32(0xC)) < 16;
    if ((bits >> 31) != 0) mon.nickname = Name(12, [&](int i) { return at.U16(layout.name + i * 2); });
    return true;
}

// count Pokémon in boxes of 30, stride bytes apart
void ReadBoxes(Save& save, View data, Kind kind, int count, size_t stride, int perBox = 30) {
    for (int i = 0; i < count && (i + 1) * stride <= data.size; i++)
        if (Mon mon; ReadModern(data.Part(i * stride, stride), kind, mon)) Add(save, mon, i / perBox, i % perBox);
}

void ReadParty(Save& save, View data, Kind kind, size_t stride) {
    for (int i = 0; i < 6; i++)
        if (Mon mon; ReadModern(data.Part(i * stride, stride), kind, mon)) Add(save, mon, -1, i);
}

struct Flat { // a save with everything in one place
    const char* id;
    size_t size;
    Kind kind;
    size_t party, partyStride, boxes, boxStride;
    int count;
};
const Flat kFlat[] = {
    { "xy", 0x65600, PK6, 0x14200, 260, 0x22600, 232, 930 },
    { "oras", 0x76000, PK6, 0x14200, 260, 0x33000, 232, 930 },
    { "sm", 0x6BE00, PK7, 0x1400, 260, 0x4E00, 232, 960 },
    { "usum", 0x6CC00, PK7, 0x1600, 260, 0x5200, 232, 960 },
};

bool ReadFlat(View data, const Flat& game, Save& save) {
    save.game = &GameOf(game.id);
    ReadParty(save, data.Part(game.party, 6 * game.partyStride), game.kind, game.partyStride);
    ReadBoxes(save, data.Part(game.boxes, game.count * game.boxStride), game.kind, game.count, game.boxStride);
    return !save.mons.empty();
}

// Let's Go: one box of 1,000, in which the party's places are named
bool ReadLetsGo(View data, Save& save) {
    save.game = &GameOf("lgpe");
    ReadBoxes(save, data.Part(0x5C00, 1000 * 260), PB7, 1000, 260, 25);
    std::vector<Mon> party;
    for (int i = 0; i < 6; i++) {
        const int place = data.U16(0x5A00 + i * 2);
        const auto mon = std::find_if(save.mons.begin(), save.mons.end(), [&](const Mon& m) { return m.box >= 0 && m.box * 25 + m.slot == place; });
        if (mon == save.mons.end()) continue;
        party.push_back(*mon);
        party.back().box = -1;
        party.back().slot = i;
        save.mons.erase(mon);
    }
    save.mons.insert(save.mons.begin(), party.begin(), party.end());
    return !save.mons.empty();
}

// Sword and Shield, and the games after them but for Brilliant Diamond: a list of blocks, each encrypted by its own key
bool ReadBlocks(const Bytes& file, Save& save) {
    static const uint8_t kPad[127] = {
        0xA0, 0x92, 0xD1, 0x06, 0x07, 0xDB, 0x32, 0xA1, 0xAE, 0x01, 0xF5, 0xC5, 0x1E, 0x84, 0x4F, 0xE3,
        0x53, 0xCA, 0x37, 0xF4, 0xA7, 0xB0, 0x4D, 0xA0, 0x18, 0xB7, 0xC2, 0x97, 0xDA, 0x5F, 0x53, 0x2B,
        0x75, 0xFA, 0x48, 0x16, 0xF8, 0xD4, 0x8A, 0x6F, 0x61, 0x05, 0xF4, 0xE2, 0xFD, 0x04, 0xB5, 0xA3,
        0x0F, 0xFC, 0x44, 0x92, 0xCB, 0x32, 0xE6, 0x1B, 0xB9, 0xB1, 0x2E, 0x01, 0xB0, 0x56, 0x53, 0x36,
        0xD2, 0xD1, 0x50, 0x3D, 0xDE, 0x5B, 0x2E, 0x0E, 0x52, 0xFD, 0xDF, 0x2F, 0x7B, 0xCA, 0x63, 0x50,
        0xA4, 0x67, 0x5D, 0x23, 0x17, 0xC0, 0x52, 0xE1, 0xA6, 0x30, 0x7C, 0x2B, 0xB6, 0x70, 0x36, 0x5B,
        0x2A, 0x27, 0x69, 0x33, 0xF5, 0x63, 0x7B, 0x36, 0x3F, 0x26, 0x9B, 0xA3, 0xED, 0x7A, 0x53, 0x00,
        0xA4, 0x48, 0xB3, 0x50, 0x9E, 0x14, 0xA0, 0x52, 0xDE, 0x7E, 0x10, 0x2B, 0x1B, 0x77, 0x6E,
    };
    if (file.size() < 0x1000) return false;
    Bytes data(file.begin(), file.end() - 32); // (then the hash)
    for (size_t i = 0; i < data.size(); i++) data[i] ^= kPad[i % sizeof kPad];
    const View at = data;
    std::map<uint32_t, Bytes> objects;
    for (size_t p = 0; p < data.size();) {
        const uint32_t key = at.U32(p);
        uint32_t state = key;
        int byte = 0;
        const auto advance = [&] {
            state ^= state << 2;
            state ^= state >> 15;
            state ^= state << 13;
        };
        const auto next = [&]() -> uint8_t {
            const uint8_t out = (uint8_t)(state >> (byte * 8));
            if (++byte == 4) {
                byte = 0;
                advance();
            }
            return out;
        };
        const auto next32 = [&] {
            uint32_t out = 0;
            for (int i = 0; i < 4; i++) out |= (uint32_t)next() << (i * 8);
            return out;
        };
        const auto sizeOf = [](int type) -> size_t { return type == 3 || type == 8 || type == 12 ? 1 : type == 9 || type == 13 ? 2 : type == 10 || type == 14 || type == 16 ? 4 : type == 11 || type == 15 || type == 17 ? 8 : 0; };
        for (uint32_t ones = key; ones != 0; ones &= ones - 1) advance();
        const int type = at[p + 4] ^ next();
        p += 5;
        if (type >= 1 && type <= 3) continue; // a yes or no
        size_t length;
        if (type == 4) {
            length = at.U32(p) ^ next32();
            p += 4;
        } else if (type == 5) {
            const size_t count = at.U32(p) ^ next32(), each = sizeOf(at[p + 4] ^ next());
            if (each == 0 || count > data.size()) return false;
            length = count * each;
            p += 5;
        } else if (length = sizeOf(type); length == 0) {
            return false;
        }
        at.Need(p, length);
        if (type == 4 && length >= 0x800) {
            Bytes& out = objects[key];
            out.resize(length);
            for (size_t i = 0; i < length; i++) out[i] = data[p + i] ^ next();
        }
        p += length;
    }
    const auto boxes = objects.find(0x0D66012C), arceus = objects.find(0x47E1CEAB);
    const auto party = objects.find(0x2985FE5D), party9 = objects.find(0x3AA1A9AD);
    if (arceus != objects.end() && party != objects.end()) {
        save.game = &GameOf("pla");
        ReadParty(save, party->second, PA8, 0x178);
        ReadBoxes(save, arceus->second, PA8, 960, 0x168);
    } else if (boxes != objects.end() && party != objects.end()) {
        save.game = &GameOf("swsh");
        ReadParty(save, party->second, PK8, 0x158);
        ReadBoxes(save, boxes->second, PK8, 960, 0x158);
    } else if (boxes != objects.end() && party9 != objects.end()) {
        // Legends: Z-A has more after each, 0x40 bytes in a box and 0x88 in the party
        const bool legends = boxes->second.size() >= 960 * 0x198;
        const size_t stride = legends ? 0x198 : 0x158;
        save.game = &GameOf(legends ? "za" : "sv");
        ReadParty(save, party9->second, legends ? PA9 : PK9, legends ? 0x1E0 : 0x158);
        ReadBoxes(save, boxes->second, legends ? PA9 : PK9, 960, stride);
    } else {
        return false;
    }
    return true;
}

// Brilliant Diamond and Shining Pearl, whose saves grew with every update of the game
bool ReadBdsp(View data, Save& save) {
    static const size_t kSizes[] = { 0xE9828, 0xEDC20, 0xEED8C, 0xEF0A4 };
    if (std::find(std::begin(kSizes), std::end(kSizes), data.size) == std::end(kSizes)) return false;
    save.game = &GameOf("bdsp");
    ReadParty(save, data.Part(0x14098, 6 * 0x158), PK8, 0x158);
    ReadBoxes(save, data.Part(0x14EF4, 1200 * 0x158), PK8, 1200, 0x158);
    return !save.mons.empty();
}

bool ReadAny(Bytes& data, Save& save) {
    const size_t size = data.size();
    const auto fresh = [&] {
        save = {};
        return true;
    };
    for (const Flat& game : kFlat)
        if (size == game.size && ReadFlat(data, game, save)) return true;
    if (size == 0x100000 && fresh() && ReadLetsGo(data, save)) return true;
    if (fresh() && ReadBdsp(data, save)) return true;
    // GameCube saves on their own have a header of 0x40 bytes that begins with the game's code
    if (size > 0x40 && size % 0x2000 == 0x40) {
        const std::string code(data.begin(), data.begin() + 3);
        const View inside = View(data).Part(0x40, size - 0x40);
        if (code == "GC6" && fresh()) return ReadColosseum(inside, save);
        if (code == "GXX" && fresh()) return ReadXd(inside, save);
    }
    // Emulators can add a clock or a note after the cartridge's own bytes
    if (size >= 0x80000 && size < 0x80400 && fresh() && (ReadDsFourth(View(data).Part(0, 0x80000), save) || ReadDsFifth(View(data).Part(0, 0x80000), save))) return true;
    if (size >= 0xE000 && size < 0x20400 && fresh() && ReadGba(data, save)) return true;
    if (size >= 0x8000 && size < 0x10400 && fresh() && ReadGameBoy(data, save)) return true;
    return size >= 0x80000 && fresh() && ReadBlocks(data, save);
}

} // namespace

const std::vector<Game>& Games() {
    static const std::vector<Game> kGames = {
        { "rby", "Red/Blue/Yellow", 1 }, { "gs", "Gold/Silver", 2 }, { "crystal", "Crystal", 2 },
        { "rs", "Ruby/Sapphire", 3 }, { "emerald", "Emerald", 3 }, { "frlg", "FireRed/LeafGreen", 3 }, { "colosseum", "Colosseum", 3 }, { "xd", "XD", 3 },
        { "dp", "Diamond/Pearl", 4 }, { "platinum", "Platinum", 4 }, { "hgss", "HeartGold/SoulSilver", 4 },
        { "bw", "Black/White", 5 }, { "b2w2", "Black 2/White 2", 5 }, { "xy", "X/Y", 6 }, { "oras", "Omega Ruby/Alpha Sapphire", 6 },
        { "sm", "Sun/Moon", 7 }, { "usum", "Ultra Sun/Ultra Moon", 7 }, { "lgpe", "Let's Go", 7 },
        { "swsh", "Sword/Shield", 8 }, { "bdsp", "Brilliant Diamond/Shining Pearl", 8 }, { "pla", "Legends: Arceus", 8 },
        { "sv", "Scarlet/Violet", 9 }, { "za", "Legends: Z-A", 9 },
    };
    return kGames;
}

bool Read(std::vector<uint8_t> data, Save& save) {
    try {
        return ReadAny(data, save) && save.game != nullptr;
    } catch (const std::out_of_range&) {
        return false;
    }
}

} // namespace SavedMons
