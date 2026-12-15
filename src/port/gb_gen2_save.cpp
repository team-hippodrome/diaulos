#include "gb_gen2_save.h"
#include "gb_mon_origin.h"
#include "gb_jp_save.h"
#include "gb_kr_names.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace Port {
namespace {
#include "gb_gen2_names.inc"

constexpr uint8_t kEnd = 0x50;
constexpr uint8_t kEggSpecies = 0xFD;

struct Gen2Copy { uint16_t cart, western, length; };
struct Gen2Name { uint16_t cart, western; uint8_t cartLength, westernLength, maxChars; };
// One side's save layout (offsets in battery RAM).
struct Gen2Side {
    uint16_t gameData, gameDataEnd, checksum, checkValue1, checkValue2, curBox, boxNames, party, currentBox;
    int boxCount;
    uint16_t boxes[14];
    uint16_t magikarp;
    int magikarpInMm;
    int mailAuthorOffset;
    uint16_t mails[32];
    uint16_t backupOptions, rtcFlags, luckyNumber;
};
struct Gen2Pair {
    Gen2Side cart, western;
    const Gen2Copy* copies;
    size_t copyCount;
    const Gen2Name* names;
    size_t nameCount;
};
#include "gb_gen2_layouts.inc"

constexpr int kBoxMonSize = 32, kPartyMonSize = 48;
constexpr int kWesternNameLength = 11, kWesternBoxCap = 20, kWesternBoxNameLength = 9;

// ---- what differs between the Japanese and Korean games ----
// A block of the main save that the game keeps a backup copy of.
struct BackupBlock {
    uint16_t main, backup, length;
    bool summed; // part of the backup checksum
};
struct CartGame {
    const Gen2Pair* pair;
    bool korean;
    int nameLength;    // bytes of a name field (with its terminator)
    int boxCap;        // Pokémon per box
    int boxNameLength; // bytes of a box name (with its terminator)
    const uint8_t* speciesName(int species) const { return speciesNames + (species - 1) * speciesNameLength; }
    const uint8_t* speciesNames;
    int speciesNameLength;
    std::vector<uint8_t> eggName;
    std::vector<uint8_t> defaultBoxName; // followed by the box number in digits
    // The backup copy: these blocks, and either its own checksum (backupChecksum, with check values 0x63/0x7F at
    // backupCheckValue1/2) or, when backupChecksum is 0, a mirror of the whole main copy with its checksum.
    std::vector<BackupBlock> backup;
    uint16_t backupChecksum, backupCheckValue1, backupCheckValue2;
};

const CartGame& CartGameOf(Gen2Cart kind) {
    // Japanese: the main copy 0x2000-0x2D0F mirrored at 0x7200 (pokesilver SaveBackupData)
    static const CartGame japanese{&kJapaneseGoldSilver, false, 6, 30, 9, &kGen2SpeciesNameJp[0][0], 5,
                                  {0x8F, 0x9D, 0x09},       // タマゴ
                                  {0x1C, 0xAC, 0x87, 0x8C}, // ボックス (pokesilver SetDefaultBoxNames, full-width digit)
                                  {{0x2000, 0x7200, 0x0D10, false}}, 0, 0, 0};
    // Korean: the blocks the Korean ROM's SaveBackupOptions/PlayerData/PokemonData copy, summed by its
    // SaveBackupChecksum into 0x7E6B (code at ROM 0x14E2F-0x14EF0); egg name 알 (ROM 0xE016), default box name 박스N
    // (ROM 0x5D8E)
    static const CartGame korean{&kKoreanGoldSilver, true, 11, 20, 17, &kGen2SpeciesNameKr[0][0], 10,
                                {0x06, 0xCB},
                                {0x04, 0xDA, 0x06, 0x4A},
                                {{0x2000, 0x7E30, 0x008, false},
                                 {0x23D1, 0x106B, 0x4C9, true},
                                 {0x28CC, 0x1534, 0x4DF, true},
                                 {0x2009, 0x1A13, 0x226, true},
                                 {0x222F, 0x3DD8, 0x1A2, true},
                                 {0x289A, 0x7E39, 0x032, true}},
                                0x7E6B, 0x7E38, 0x7E6D};
    // Japanese Crystal: as Japanese Gold/Silver (pokesilver-style mirror at 0x7200, its save code at ROM 0x14E27)
    static const CartGame japaneseCrystal{&kJapaneseCrystal, false, 6, 30, 9, &kGen2SpeciesNameJp[0][0], 5,
                                         {0x8F, 0x9D, 0x09}, {0x1C, 0xAC, 0x87, 0x8C},
                                         {{0x2000, 0x7200, 0x0D10, false}}, 0, 0, 0};
    switch (kind) {
        case Gen2Cart::KoreanGoldSilver: return korean;
        case Gen2Cart::JapaneseCrystal: return japaneseCrystal;
        default: return japanese;
    }
}

// A cartridge name (up to 'length' bytes) as a western one of at most maxChars letters.
std::array<uint8_t, 11> NameToWestern(const CartGame& f, const uint8_t* name, int length, int maxChars) {
    if (f.korean) return KoreanNameToWestern(name, static_cast<size_t>(length), maxChars);
    uint8_t buffer[11];
    memset(buffer, kEnd, sizeof buffer);
    memcpy(buffer, name, std::min(length, 10));
    return JapaneseNameToWestern(buffer, maxChars);
}
// A western name in the cartridge's character set, 'length' bytes.
std::vector<uint8_t> NameFromWestern(const CartGame& f, const uint8_t* western, int length) {
    std::vector<uint8_t> out(static_cast<size_t>(length), kEnd);
    if (f.korean) {
        const auto k = WesternNameToKorean(western);
        std::copy(k.begin(), k.begin() + std::min<int>(length, 11), out.begin());
        return out;
    }
    const auto j = WesternNameToJapanese(western);
    std::copy(j.begin(), j.begin() + std::min<int>(length, 6), out.begin());
    return out;
}

bool SameName(const uint8_t* a, const uint8_t* b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) return false;
        if (a[i] == kEnd) return true;
    }
    return true;
}

uint16_t Sum16(const uint8_t* p, size_t n) {
    uint16_t sum = 0;
    while (n--) sum = static_cast<uint16_t>(sum + *p++);
    return sum;
}
bool ChecksumValid(const uint8_t* ram, const Gen2Side& s) {
    const uint16_t sum = Sum16(ram + s.gameData, s.gameDataEnd - s.gameData);
    return ram[s.checksum] == (sum & 0xFF) && ram[s.checksum + 1] == (sum >> 8);
}
void SetChecksum(uint8_t* ram, const Gen2Side& s) {
    const uint16_t sum = Sum16(ram + s.gameData, s.gameDataEnd - s.gameData);
    ram[s.checksum] = static_cast<uint8_t>(sum);
    ram[s.checksum + 1] = static_cast<uint8_t>(sum >> 8);
}

// ---- the cartridge's backup copy ----
uint16_t BackupSum(const uint8_t* ram, const CartGame& f) {
    uint16_t sum = 0;
    for (const BackupBlock& b : f.backup)
        if (b.summed) sum = static_cast<uint16_t>(sum + Sum16(ram + b.backup, b.length));
    return sum;
}
bool BackupValid(const uint8_t* ram, const CartGame& f) {
    if (!f.backupChecksum) { // a mirror of the main copy: its own checksum, moved with it
        Gen2Side mirror = f.pair->cart;
        const int delta = f.backup[0].backup - f.backup[0].main;
        mirror.gameData += delta;
        mirror.gameDataEnd += delta;
        mirror.checksum += delta;
        return ChecksumValid(ram, mirror);
    }
    const uint16_t sum = BackupSum(ram, f);
    return ram[f.backupCheckValue1] == 0x63 && ram[f.backupCheckValue2] == 0x7F &&
           ram[f.backupChecksum] == (sum & 0xFF) && ram[f.backupChecksum + 1] == (sum >> 8);
}
void RestoreFromBackup(uint8_t* ram, const CartGame& f) {
    for (const BackupBlock& b : f.backup) memcpy(ram + b.main, ram + b.backup, b.length);
    if (f.backupChecksum) {
        ram[f.pair->cart.checkValue1] = 0x63;
        ram[f.pair->cart.checkValue2] = 0x7F;
        SetChecksum(ram, f.pair->cart);
    }
}
void WriteBackup(uint8_t* ram, const CartGame& f) {
    for (const BackupBlock& b : f.backup) memcpy(ram + b.backup, ram + b.main, b.length);
    if (f.backupChecksum) {
        ram[f.backupCheckValue1] = 0x63;
        ram[f.backupCheckValue2] = 0x7F;
        const uint16_t sum = BackupSum(ram, f);
        ram[f.backupChecksum] = static_cast<uint8_t>(sum);
        ram[f.backupChecksum + 1] = static_cast<uint8_t>(sum >> 8);
    }
}

// ---- Pokémon lists ----
struct Mon {
    uint8_t listSpecies = 0;
    uint8_t data[kPartyMonSize] = {};
    std::vector<uint8_t> ot, nick;
};
using MonList = std::vector<Mon>;

MonList ReadList(const uint8_t* p, int cap, int monSize, int nameLength) {
    MonList list;
    const int count = p[0] <= cap ? p[0] : 0;
    const uint8_t* mons = p + 1 + cap + 1;
    const uint8_t* ots = mons + cap * monSize;
    const uint8_t* nicks = ots + cap * nameLength;
    for (int i = 0; i < count; i++) {
        Mon m;
        m.listSpecies = p[1 + i];
        memcpy(m.data, mons + i * monSize, monSize);
        m.ot.assign(ots + i * nameLength, ots + (i + 1) * nameLength);
        m.nick.assign(nicks + i * nameLength, nicks + (i + 1) * nameLength);
        list.push_back(std::move(m));
    }
    return list;
}
void WriteList(uint8_t* p, int cap, int monSize, int nameLength, const MonList& list) {
    const int count = std::min<int>(static_cast<int>(list.size()), cap);
    p[0] = static_cast<uint8_t>(count);
    uint8_t* mons = p + 1 + cap + 1;
    uint8_t* ots = mons + cap * monSize;
    uint8_t* nicks = ots + cap * nameLength;
    for (int i = 0; i < count; i++) {
        p[1 + i] = list[i].listSpecies;
        memcpy(mons + i * monSize, list[i].data, monSize);
        memcpy(ots + i * nameLength, list[i].ot.data(), nameLength);
        memcpy(nicks + i * nameLength, list[i].nick.data(), nameLength);
    }
    p[1 + count] = 0xFF;
}

int Species(const Mon& m) { return m.data[0] >= 1 && m.data[0] <= 251 ? m.data[0] : 0; }
// Species, OT ID, experience, DVs and the presented names: what identifies a Pokémon however Stadium moves it.
std::string MonKey(const Mon& m) {
    std::string key(reinterpret_cast<const char*>(m.data), 1);
    key.append(reinterpret_cast<const char*>(m.data + 6), 5);
    key.append(reinterpret_cast<const char*>(m.data + 21), 2);
    key.append(m.nick.begin(), m.nick.end());
    key.append(m.ot.begin(), m.ot.end());
    return key;
}
std::string NameKey(const std::vector<uint8_t>& n) { return std::string(n.begin(), n.end()); }

std::vector<uint8_t> WesternBytes(const std::array<uint8_t, 11>& a) { return std::vector<uint8_t>(a.begin(), a.end()); }
std::vector<uint8_t> WesternText(const char* ascii) {
    std::vector<uint8_t> out(kWesternNameLength, kEnd);
    EncodeWesternText(ascii, out.data(), kWesternNameLength - 1);
    return out;
}

Mon MonToWestern(const CartGame& f, const Mon& cart, Gen2SaveMap& map) {
    Mon m = cart;
    const int species = Species(cart);
    if (cart.listSpecies == kEggSpecies) {
        m.nick = WesternText("EGG");
    } else if (species && SameName(cart.nick.data(), f.speciesName(species), f.speciesNameLength) &&
               (std::find(f.speciesName(species), f.speciesName(species) + f.speciesNameLength, kEnd) !=
                    f.speciesName(species) + f.speciesNameLength ||
                static_cast<int>(cart.nick.size()) <= f.speciesNameLength || cart.nick[f.speciesNameLength] == kEnd)) {
        m.nick.assign(kWesternNameLength, kEnd);
        memcpy(m.nick.data(), kGen2SpeciesNameWestern[species - 1], 10);
    } else {
        m.nick = WesternBytes(NameToWestern(f, cart.nick.data(), f.nameLength, 10));
    }
    m.ot = WesternBytes(NameToWestern(f, cart.ot.data(), f.nameLength, 7));
    std::vector<uint8_t> names = cart.nick;
    names.insert(names.end(), cart.ot.begin(), cart.ot.end());
    map.mons.emplace(MonKey(m), names);
    RecordGbMonOrigin("2" + MonKey(m), f.korean ? GbScript::Korean : GbScript::Japanese, cart.nick, cart.ot);
    map.nicks.emplace(NameKey(m.nick), cart.nick);
    map.ots.emplace(NameKey(m.ot), cart.ot);
    return m;
}

// The OT a Japanese cartridge gives a Pokémon from a western or Korean one: セイヨウ ("the West") or カンコク ("Korea").
std::vector<uint8_t> JapaneseOriginOt(GbScript origin, int length) {
    const auto kana = RomajiToJapanese(origin == GbScript::Korean ? "KANKOKU" : "SEIYOU", static_cast<size_t>(length - 1));
    std::vector<uint8_t> out(static_cast<size_t>(length), kEnd);
    std::copy(kana.begin(), kana.end(), out.begin());
    return out;
}

Mon MonFromWestern(const CartGame& f, const Mon& western, const Gen2SaveMap& map) {
    Mon m = western;
    const auto known = map.mons.find(MonKey(western));
    if (known != map.mons.end()) {
        m.nick.assign(known->second.begin(), known->second.begin() + f.nameLength);
        m.ot.assign(known->second.begin() + f.nameLength, known->second.end());
        return m;
    }
    // A Pokémon this cartridge didn't present: the trade rules in gb_mon_origin.h.
    const GbMonOrigin origin = FindGbMonOrigin("2" + MonKey(western));
    const GbScript script = f.korean ? GbScript::Korean : GbScript::Japanese;
    if (origin.script == script && static_cast<int>(origin.nick.size()) == f.nameLength &&
        static_cast<int>(origin.ot.size()) == f.nameLength) {
        m.nick = origin.nick;
        m.ot = origin.ot;
        return m;
    }
    const int species = Species(western);
    if (!f.korean) {
        m.nick.assign(f.nameLength, kEnd);
        if (western.listSpecies == kEggSpecies) std::copy(f.eggName.begin(), f.eggName.end(), m.nick.begin());
        else if (species) memcpy(m.nick.data(), f.speciesName(species), std::min(f.speciesNameLength, f.nameLength - 1));
        else m.nick = NameFromWestern(f, western.nick.data(), f.nameLength);
        m.ot = JapaneseOriginOt(origin.script, f.nameLength);
        return m;
    }
    if (auto n = map.nicks.find(NameKey(western.nick)); n != map.nicks.end()) {
        m.nick = n->second;
    } else if (western.listSpecies == kEggSpecies) {
        m.nick.assign(f.nameLength, kEnd);
        std::copy(f.eggName.begin(), f.eggName.end(), m.nick.begin());
    } else if (species && SameName(western.nick.data(), kGen2SpeciesNameWestern[species - 1], 10)) {
        m.nick.assign(f.nameLength, kEnd);
        memcpy(m.nick.data(), f.speciesName(species), std::min(f.speciesNameLength, f.nameLength - 1));
    } else {
        m.nick = NameFromWestern(f, western.nick.data(), f.nameLength);
        if (m.nick[0] == kEnd && species) memcpy(m.nick.data(), f.speciesName(species), std::min(f.speciesNameLength, f.nameLength - 1));
    }
    if (auto o = map.ots.find(NameKey(western.ot)); o != map.ots.end()) m.ot = o->second;
    else m.ot = NameFromWestern(f, western.ot.data(), f.nameLength);
    return m;
}

// ---- box names and mail ----
// The games' default box name (ボックスN, 박스N; N in digits, 0xF6-0xFF) is presented as the western BOXN.
bool DefaultBoxName(const CartGame& f, const uint8_t* name, int& number) {
    const size_t n = f.defaultBoxName.size();
    if (memcmp(name, f.defaultBoxName.data(), n) != 0) return false;
    number = 0;
    size_t i = n;
    for (; i < static_cast<size_t>(f.boxNameLength) && name[i] >= 0xF6; i++) number = number * 10 + (name[i] - 0xF6);
    return i > n && i < static_cast<size_t>(f.boxNameLength) && name[i] == kEnd && number >= 1;
}
void WriteDefaultBoxName(const CartGame& f, uint8_t* out, int number) {
    memset(out, kEnd, f.boxNameLength);
    std::copy(f.defaultBoxName.begin(), f.defaultBoxName.end(), out);
    size_t i = f.defaultBoxName.size();
    if (number >= 10) out[i++] = static_cast<uint8_t>(0xF6 + number / 10);
    out[i] = static_cast<uint8_t>(0xF6 + number % 10);
}

// A Korean mail message (two lines separated by 0x4E), each line romanized to 16 letters by the name tiers.
std::string KoreanMailToRomaji(const uint8_t* cart, int length) {
    std::string text;
    int start = 0;
    for (int i = 0; i <= length; i++) {
        if (i < length && cart[i] != 0x4E && cart[i] != kEnd) continue;
        if (!text.empty()) text += '\n';
        text += RomanizeKorean(DecodeKoreanName(cart + start, static_cast<size_t>(i - start)), 16);
        if (i >= length || cart[i] == kEnd) break;
        start = i + 1;
    }
    for (char& c : text) // ♂/♀ are not in the western mail font's lower half; keep them as letters do
        if (c == '\x01' || c == '\x02') c = ' ';
    return text;
}

int MailSize(const Gen2Side& s, const CartGame* f) { return s.mailAuthorOffset + (f ? f->nameLength : kWesternNameLength) - 1 + 4; }

void MailToWestern(const CartGame& f, const uint8_t* cart, uint8_t* western, const Gen2Pair& p) {
    // message: up to two lines of 16 letters, separated by 0x4E
    std::string text = f.korean ? KoreanMailToRomaji(cart, p.cart.mailAuthorOffset - 1)
                                : JapaneseTextToRomaji(cart, p.cart.mailAuthorOffset);
    const size_t br = text.find('\n');
    std::string line1 = br == std::string::npos ? text : text.substr(0, br);
    std::string line2 = br == std::string::npos ? std::string() : text.substr(br + 1);
    if (br == std::string::npos && line1.size() > 16) {
        line2 = line1.substr(16);
        line1.resize(16);
    }
    memset(western, kEnd, p.western.mailAuthorOffset);
    const size_t n1 = EncodeWesternText(line1, western, 16);
    if (n1 < 16) western[n1] = kEnd;
    western[16] = 0x4E;
    EncodeWesternText(line2, western + 17, 16);
    // author, author ID, species, type
    const int cartAuthor = f.nameLength - 1, westernAuthor = kWesternNameLength - 1;
    const auto author = NameToWestern(f, cart + p.cart.mailAuthorOffset, cartAuthor, 7);
    memcpy(western + p.western.mailAuthorOffset, author.data(), westernAuthor);
    memcpy(western + p.western.mailAuthorOffset + westernAuthor, cart + p.cart.mailAuthorOffset + cartAuthor, 4);
}

void MailFromWestern(const CartGame& f, const uint8_t* western, uint8_t* cart, const Gen2Pair& p) {
    memset(cart, kEnd, p.cart.mailAuthorOffset);
    if (f.korean) {
        const size_t room = static_cast<size_t>(p.cart.mailAuthorOffset - 1);
        std::vector<uint8_t> message = WesternTextToKorean(western, 16, room);
        const std::vector<uint8_t> line2 = WesternTextToKorean(western + 17, 16, room);
        if (!line2.empty() && message.size() + 1 + line2.size() <= room) {
            message.push_back(0x4E);
            message.insert(message.end(), line2.begin(), line2.end());
        }
        std::copy(message.begin(), message.end(), cart);
    } else {
        std::string text = WesternTextToAscii(western, 16);
        const std::string line2 = WesternTextToAscii(western + 17, 16);
        if (!line2.empty()) text += "\n" + line2;
        const std::vector<uint8_t> kana = RomajiToJapanese(text, static_cast<size_t>(p.cart.mailAuthorOffset - 1));
        std::copy(kana.begin(), kana.end(), cart);
    }
    const int cartAuthor = f.nameLength - 1, westernAuthor = kWesternNameLength - 1;
    const auto author = NameFromWestern(f, western + p.western.mailAuthorOffset, cartAuthor);
    memcpy(cart + p.cart.mailAuthorOffset, author.data(), cartAuthor);
    memcpy(cart + p.cart.mailAuthorOffset + cartAuthor, western + p.western.mailAuthorOffset + westernAuthor, 4);
}

bool Changed(const uint8_t* view, const Gen2SaveMap& map, size_t offset, size_t length) {
    return map.presented.size() < offset + length || memcmp(view + offset, map.presented.data() + offset, length) != 0;
}

int WesternBoxListSize() { return 1 + kWesternBoxCap + 1 + kWesternBoxCap * (kBoxMonSize + 2 * kWesternNameLength); }

} // namespace

const char* Gen2CartName(Gen2Cart kind) {
    switch (kind) {
        case Gen2Cart::JapaneseGoldSilver: return "Japanese Gold/Silver";
        case Gen2Cart::KoreanGoldSilver: return "Korean Gold/Silver";
        case Gen2Cart::JapaneseCrystal: return "Japanese Crystal";
        default: return "western";
    }
}

Gen2Cart DetectGen2Cart(const uint8_t* rom, size_t size) {
    if (size < 0x150) return Gen2Cart::None;
    const char* title = reinterpret_cast<const char*>(rom + 0x134);
    const bool goldSilver = memcmp(title, "POKEMON_GLD", 11) == 0 || memcmp(title, "POKEMON_SLV", 11) == 0;
    if (goldSilver && rom[0x142] == 'J' && rom[0x14A] == 0 && rom[0x149] == 3) return Gen2Cart::JapaneseGoldSilver;
    if (goldSilver && rom[0x142] == 'K' && rom[0x149] == 3) return Gen2Cart::KoreanGoldSilver; // game code AAUK/AAXK
    if (memcmp(title, "PM_CRYSTAL", 10) == 0 && rom[0x142] == 'J' && rom[0x14A] == 0 && rom[0x149] == 5)
        return Gen2Cart::JapaneseCrystal; // BXTJ, 64 KB battery RAM
    return Gen2Cart::None;
}

std::vector<uint8_t> WesternGen2RomImage(const std::vector<uint8_t>& rom) {
    std::vector<uint8_t> image = rom;
    image[0x14A] = 1;
    uint8_t header = 0;
    for (int i = 0x134; i <= 0x14C; i++) header = static_cast<uint8_t>(header - image[i] - 1);
    image[0x14D] = header;
    uint16_t global = 0;
    for (size_t i = 0; i < image.size(); i++)
        if (i != 0x14E && i != 0x14F) global = static_cast<uint16_t>(global + image[i]);
    image[0x14E] = static_cast<uint8_t>(global >> 8);
    image[0x14F] = static_cast<uint8_t>(global);
    return image;
}

void Gen2CartToWestern(Gen2Cart kind, const uint8_t* cartRam, size_t cartSize, uint8_t* view, Gen2SaveMap& map) {
    const CartGame& f = CartGameOf(kind);
    const Gen2Pair& p = *f.pair;
    map = Gen2SaveMap{};
    map.kind = kind;
    memset(view, 0, kGen2ViewSize);
    if (cartSize < 0x8000) return;
    // The game loads its backup copy when the main one is damaged; so does the view.
    std::vector<uint8_t> source(cartRam, cartRam + cartSize);
    if (!ChecksumValid(source.data(), p.cart) && BackupValid(source.data(), f)) {
        RestoreFromBackup(source.data(), f);
        map.usedBackup = true;
    }
    const uint8_t* cart = source.data();

    for (size_t i = 0; i < p.copyCount; i++)
        if (p.copies[i].cart + p.copies[i].length <= cartSize)
            memcpy(view + p.copies[i].western, cart + p.copies[i].cart, p.copies[i].length);
    for (size_t i = 0; i < p.nameCount; i++) {
        const Gen2Name& n = p.names[i];
        const auto western = NameToWestern(f, cart + n.cart, n.cartLength, n.maxChars);
        memset(view + n.western, kEnd, n.westernLength);
        memcpy(view + n.western, western.data(), std::min<int>(n.westernLength, 11));
    }
    view[p.western.checkValue1] = cart[p.cart.checkValue1];
    view[p.western.checkValue2] = cart[p.cart.checkValue2];
    view[p.western.rtcFlags] = cart[p.cart.rtcFlags];
    memcpy(view + p.western.luckyNumber, cart + p.cart.luckyNumber, 3);

    // Magikarp record: millimetres (big-endian) -> feet and inches
    if (p.cart.magikarpInMm && !p.western.magikarpInMm) {
        const int mm = (cart[p.cart.magikarp] << 8) | cart[p.cart.magikarp + 1];
        const int inches = (mm * 10 + 127) / 254;
        view[p.western.magikarp] = static_cast<uint8_t>(inches / 12);
        view[p.western.magikarp + 1] = static_cast<uint8_t>(inches % 12);
    }

    // party
    MonList party;
    for (const auto& m : ReadList(cart + p.cart.party, 6, kPartyMonSize, f.nameLength)) party.push_back(MonToWestern(f, m, map));
    WriteList(view + p.western.party, 6, kPartyMonSize, kWesternNameLength, party);

    // boxes: the current one lives in sBox, the others in their bank slots
    const int current = cart[p.cart.curBox] < p.cart.boxCount ? cart[p.cart.curBox] : 0;
    MonList boxes[14];
    for (int b = 0; b < p.cart.boxCount; b++) {
        const uint8_t* list = b == current ? cart + p.cart.currentBox : cart + p.cart.boxes[b];
        const MonList cartBox = ReadList(list, f.boxCap, kBoxMonSize, f.nameLength);
        for (size_t i = 0; i < cartBox.size(); i++) {
            const Mon m = MonToWestern(f, cartBox[i], map);
            if (i < static_cast<size_t>(kWesternBoxCap)) boxes[b].push_back(m);
            else boxes[p.cart.boxCount + b / 2].push_back(m); // only Japanese boxes hold more than 20
        }
        if (b % 2 == 0 && p.cart.boxCount < p.western.boxCount)
            map.overflowSplit[b / 2] = static_cast<int>(boxes[p.cart.boxCount + b / 2].size());
    }
    view[p.western.curBox] = static_cast<uint8_t>(current);
    for (int k = 0; k < p.western.boxCount; k++) WriteList(view + p.western.boxes[k], kWesternBoxCap, kBoxMonSize, kWesternNameLength, boxes[k]);
    WriteList(view + p.western.currentBox, kWesternBoxCap, kBoxMonSize, kWesternNameLength, boxes[current]);

    // box names
    for (int k = 0; k < p.western.boxCount; k++) {
        uint8_t* out = view + p.western.boxNames + k * kWesternBoxNameLength;
        memset(out, kEnd, kWesternBoxNameLength);
        char text[16];
        int number;
        if (k < p.cart.boxCount) {
            const uint8_t* name = cart + p.cart.boxNames + k * f.boxNameLength;
            if (DefaultBoxName(f, name, number)) {
                snprintf(text, sizeof text, "BOX%d", number);
                EncodeWesternText(text, out, kWesternBoxNameLength - 1);
            } else {
                const auto n = NameToWestern(f, name, f.boxNameLength, kWesternBoxNameLength - 1);
                memcpy(out, n.data(), kWesternBoxNameLength - 1);
            }
        } else {
            const int first = 2 * (k - p.cart.boxCount) + 1;
            if (first + 1 <= p.cart.boxCount) snprintf(text, sizeof text, "BOX%d&%d", first, first + 1);
            else snprintf(text, sizeof text, "BOX%d-2", first);
            EncodeWesternText(text, out, kWesternBoxNameLength - 1);
        }
    }

    // mail
    for (int i = 0; i < 32; i++) {
        MailToWestern(f, cart + p.cart.mails[i], view + p.western.mails[i], p);
        const uint8_t* m = view + p.western.mails[i];
        map.mails.emplace(std::string(m, m + MailSize(p.western, nullptr)),
                          std::vector<uint8_t>(cart + p.cart.mails[i], cart + p.cart.mails[i] + MailSize(p.cart, &f)));
    }
    // the mailbox and its backup: a count before their first letter
    view[p.western.mails[12] - 1] = cart[p.cart.mails[12] - 1];
    view[p.western.mails[22] - 1] = cart[p.cart.mails[22] - 1];

    if (ChecksumValid(cart, p.cart)) {
        SetChecksum(view, p.western);
    } else {
        SetChecksum(view, p.western);
        view[p.western.checksum] ^= 0xFF; // damaged on the cartridge: damaged in the view
    }
    map.presented.assign(view, view + kGen2ViewSize);
}

void WesternToGen2Cart(const uint8_t* view, uint8_t* cart, size_t cartSize, const Gen2SaveMap& map) {
    if (map.kind == Gen2Cart::None || cartSize < 0x8000) return;
    const CartGame& f = CartGameOf(map.kind);
    const Gen2Pair& p = *f.pair;
    const bool mainChanged = Changed(view, map, 0x2000, p.western.checkValue2 + 1 - 0x2000);
    if (mainChanged && map.usedBackup) RestoreFromBackup(cart, f); // the view showed the backup: start from it
    bool any = false;

    for (size_t i = 0; i < p.copyCount; i++) {
        const Gen2Copy& c = p.copies[i];
        if (c.cart + c.length <= cartSize && Changed(view, map, c.western, c.length)) {
            memcpy(cart + c.cart, view + c.western, c.length);
            any = true;
        }
    }
    for (size_t i = 0; i < p.nameCount; i++) {
        const Gen2Name& n = p.names[i];
        if (!Changed(view, map, n.western, n.westernLength)) continue;
        const auto bytes = NameFromWestern(f, view + n.western, n.cartLength);
        memcpy(cart + n.cart, bytes.data(), n.cartLength);
        any = true;
    }
    if (Changed(view, map, p.western.rtcFlags, 1)) { cart[p.cart.rtcFlags] = view[p.western.rtcFlags]; }
    if (Changed(view, map, p.western.luckyNumber, 3)) { memcpy(cart + p.cart.luckyNumber, view + p.western.luckyNumber, 3); }
    if (p.cart.magikarpInMm && !p.western.magikarpInMm && Changed(view, map, p.western.magikarp, 2)) {
        const int mm = (view[p.western.magikarp] * 12 + view[p.western.magikarp + 1]) * 254 / 10;
        cart[p.cart.magikarp] = static_cast<uint8_t>(mm >> 8);
        cart[p.cart.magikarp + 1] = static_cast<uint8_t>(mm);
        any = true;
    }

    // party
    const int partySize = 1 + 6 + 1 + 6 * (kPartyMonSize + 2 * kWesternNameLength);
    if (Changed(view, map, p.western.party, partySize)) {
        MonList party;
        for (const auto& m : ReadList(view + p.western.party, 6, kPartyMonSize, kWesternNameLength)) party.push_back(MonFromWestern(f, m, map));
        WriteList(cart + p.cart.party, 6, kPartyMonSize, f.nameLength, party);
        any = true;
    }

    // boxes: rebuilt when any box changed (Stadium writes the bank slots; sBox is the GB game's copy of the current one)
    bool boxesChanged = Changed(view, map, p.western.curBox, 1);
    for (int k = 0; k < p.western.boxCount && !boxesChanged; k++) boxesChanged = Changed(view, map, p.western.boxes[k], WesternBoxListSize());
    const int westernCurrent = view[p.western.curBox] < p.western.boxCount ? view[p.western.curBox] : 0;
    if (!boxesChanged && Changed(view, map, p.western.currentBox, WesternBoxListSize())) boxesChanged = true;
    if (boxesChanged) {
        MonList boxes[14];
        for (int k = 0; k < p.western.boxCount; k++) {
            // the current box: the bank slot if Stadium changed it, else sBox (the same Pokémon unless Stadium wrote it)
            const bool useCurrent = k == westernCurrent && !Changed(view, map, p.western.boxes[k], WesternBoxListSize());
            const uint8_t* list = useCurrent ? view + p.western.currentBox : view + p.western.boxes[k];
            for (const auto& m : ReadList(list, kWesternBoxCap, kBoxMonSize, kWesternNameLength)) boxes[k].push_back(MonFromWestern(f, m, map));
        }
        MonList cartBoxes[14];
        for (int b = 0; b < p.cart.boxCount; b++) cartBoxes[b] = boxes[b];
        for (int j = 0; p.cart.boxCount + j < p.western.boxCount; j++) {
            const MonList& extra = boxes[p.cart.boxCount + j];
            MonList& a = cartBoxes[2 * j];
            const bool hasB = 2 * j + 1 < p.cart.boxCount;
            MonList dummy;
            MonList& b = hasB ? cartBoxes[2 * j + 1] : dummy;
            const size_t roomA = f.boxCap - std::min<size_t>(a.size(), f.boxCap);
            const size_t roomB = hasB ? f.boxCap - std::min<size_t>(b.size(), f.boxCap) : 0;
            const size_t split = map.overflowSplit[j] < 0 ? extra.size() : static_cast<size_t>(map.overflowSplit[j]);
            size_t toA = std::min<size_t>({split, extra.size(), roomA});
            if (extra.size() - toA > roomB) toA = std::min(extra.size(), roomA);
            a.insert(a.end(), extra.begin(), extra.begin() + toA);
            b.insert(b.end(), extra.begin() + toA, extra.begin() + std::min(extra.size(), toA + roomB));
        }
        const int current = westernCurrent < p.cart.boxCount ? westernCurrent : cart[p.cart.curBox] % p.cart.boxCount;
        cart[p.cart.curBox] = static_cast<uint8_t>(current);
        for (int b = 0; b < p.cart.boxCount; b++) WriteList(cart + p.cart.boxes[b], f.boxCap, kBoxMonSize, f.nameLength, cartBoxes[b]);
        WriteList(cart + p.cart.currentBox, f.boxCap, kBoxMonSize, f.nameLength, cartBoxes[current]);
        any = true;
    }

    // box names Stadium renamed
    for (int k = 0; k < p.cart.boxCount; k++) {
        const size_t at = p.western.boxNames + k * kWesternBoxNameLength;
        if (!Changed(view, map, at, kWesternBoxNameLength)) continue;
        uint8_t name[11];
        memset(name, kEnd, sizeof name);
        memcpy(name, view + at, kWesternBoxNameLength);
        uint8_t* out = cart + p.cart.boxNames + k * f.boxNameLength;
        const std::string text = WesternTextToAscii(name, kWesternBoxNameLength);
        int number = 0;
        bool isDefault = text.size() >= 4 && text.size() <= 5 && text.compare(0, 3, "BOX") == 0;
        for (size_t i = 3; isDefault && i < text.size(); i++) {
            isDefault = text[i] >= '0' && text[i] <= '9';
            number = number * 10 + (text[i] - '0');
        }
        if (isDefault && number >= 1 && number <= p.cart.boxCount) {
            WriteDefaultBoxName(f, out, number);
        } else {
            const auto bytes = NameFromWestern(f, name, f.boxNameLength);
            memcpy(out, bytes.data(), f.boxNameLength);
        }
        any = true;
    }

    // mail Stadium wrote
    const int westernMailSize = MailSize(p.western, nullptr);
    for (int i = 0; i < 32; i++) {
        if (!Changed(view, map, p.western.mails[i], westernMailSize)) continue;
        const uint8_t* m = view + p.western.mails[i];
        const auto known = map.mails.find(std::string(m, m + westernMailSize)); // a letter Stadium moved
        if (known != map.mails.end()) std::copy(known->second.begin(), known->second.end(), cart + p.cart.mails[i]);
        else MailFromWestern(f, m, cart + p.cart.mails[i], p);
    }
    for (int i : {12, 22})
        if (Changed(view, map, p.western.mails[i] - 1, 1)) cart[p.cart.mails[i] - 1] = view[p.western.mails[i] - 1];

    // checksums and the backup copy. A view whose checksum Stadium left wrong (or broke on purpose) leaves the
    // cartridge's wrong too.
    (void)any;
    if (mainChanged) {
        cart[p.cart.checkValue1] = view[p.western.checkValue1];
        cart[p.cart.checkValue2] = view[p.western.checkValue2];
        SetChecksum(cart, p.cart);
        if (!ChecksumValid(view, p.western)) cart[p.cart.checksum] ^= 0xFF;
        WriteBackup(cart, f);
    }
}

} // namespace Port
