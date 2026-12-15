// Checks the trade rules for Pokémon moved through Stadium into Japanese and Korean Gold/Silver/Crystal cartridges
// (src/port/gb_mon_origin.h): each case puts a Pokémon into a cartridge's view, converts the view back into the
// cartridge and presents the cartridge again, then checks the names the cartridge now holds.
// Needs the ROMs and battery saves (not in the repository). Build and run from the repository root:
//   clang++ -std=c++17 -Isrc/port tools/test_gb_trades.cpp src/port/gb_gen2_save.cpp src/port/gb_jp_save.cpp \
//       src/port/gb_kr_names.cpp src/port/gb_mon_origin.cpp -o /tmp/test_gb_trades
//   /tmp/test_gb_trades <JP Gold ROM> <JP Gold .sav> <KR Gold ROM> <KR Gold .sav> <JP Crystal ROM> <JP Crystal .sav>
#include "gb_gen2_save.h"
#include "gb_jp_save.h"
#include "gb_mon_origin.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {
int gFailures = 0;

std::vector<uint8_t> Read(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
}

// The western party list: count, 6 species + 0xFF, 6 x 48-byte Pokémon, 6 OT names, 6 nicknames (11 bytes each).
struct PartyMon {
    uint8_t species = 0;
    uint8_t data[48] = {};
    uint8_t ot[11] = {}, nick[11] = {};
};

PartyMon Get(const std::vector<uint8_t>& view, size_t party, int i) {
    PartyMon m;
    m.species = view[party + 1 + i];
    memcpy(m.data, &view[party + 8 + i * 48], 48);
    memcpy(m.ot, &view[party + 8 + 6 * 48 + i * 11], 11);
    memcpy(m.nick, &view[party + 8 + 6 * 48 + 6 * 11 + i * 11], 11);
    return m;
}
void Put(std::vector<uint8_t>& view, size_t party, int i, const PartyMon& m) {
    view[party + 1 + i] = m.species;
    memcpy(&view[party + 8 + i * 48], m.data, 48);
    memcpy(&view[party + 8 + 6 * 48 + i * 11], m.ot, 11);
    memcpy(&view[party + 8 + 6 * 48 + 6 * 11 + i * 11], m.nick, 11);
}
std::string Key(const PartyMon& m) { // gb_gen2_save.cpp's MonKey, generation prefix included
    std::string key = "2";
    key.append(reinterpret_cast<const char*>(m.data), 1);
    key.append(reinterpret_cast<const char*>(m.data + 6), 5);
    key.append(reinterpret_cast<const char*>(m.data + 21), 2);
    key.append(reinterpret_cast<const char*>(m.nick), 11);
    key.append(reinterpret_cast<const char*>(m.ot), 11);
    return key;
}
std::string Ascii(const uint8_t* s) { return Port::WesternTextToAscii(s, 11); }
std::string Hex(const std::vector<uint8_t>& b) {
    std::string out;
    char buf[4];
    for (uint8_t c : b) { snprintf(buf, sizeof buf, "%02X ", c); out += buf; }
    return out;
}

void Expect(const std::string& what, const std::string& got, const std::string& want) {
    if (got != want) {
        printf("FAIL %s: got \"%s\", want \"%s\"\n", what.c_str(), got.c_str(), want.c_str());
        gFailures++;
    } else {
        printf("ok   %s: %s\n", what.c_str(), got.c_str());
    }
}

struct Cart {
    Port::Gen2Cart kind;
    std::vector<uint8_t> ram, view;
    Port::Gen2SaveMap map;
    size_t party;
    void Present() {
        view.assign(Port::kGen2ViewSize, 0);
        map = Port::Gen2SaveMap{};
        Port::Gen2CartToWestern(kind, ram.data(), ram.size(), view.data(), map);
    }
    void WriteBack() { Port::WesternToGen2Cart(view.data(), ram.data(), ram.size(), map); }
};

Cart Load(const char* romPath, const char* savPath, size_t party, size_t ramSize) {
    const auto rom = Read(romPath);
    Cart c{Port::DetectGen2Cart(rom.data(), rom.size()), Read(savPath), {}, {}, party};
    c.ram.resize(ramSize, 0);
    c.Present();
    return c;
}

// Moves 'mon' into party slot 'slot' of 'to', writes it back and presents the cartridge again; returns the slot's
// presented Pokémon and the cartridge's own names for it.
PartyMon Trade(Cart& to, int slot, const PartyMon& mon, Port::GbMonOrigin& own) {
    Put(to.view, to.party, slot, mon);
    to.WriteBack();
    to.Present();
    const PartyMon got = Get(to.view, to.party, slot);
    own = Port::FindGbMonOrigin(Key(got));
    return got;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 7) {
        fprintf(stderr, "usage: %s <JP Gold ROM> <sav> <KR Gold ROM> <sav> <JP Crystal ROM> <sav>\n", argv[0]);
        return 2;
    }
    Cart jpGold = Load(argv[1], argv[2], 0x288A, 0x8000);
    Cart krGold = Load(argv[3], argv[4], 0x288A, 0x8000);
    Cart jpCrystal = Load(argv[5], argv[6], 0x2865, 0x10000);

    // A western Pokémon: another OT ID, a 10-letter nickname.
    PartyMon western = Get(jpGold.view, jpGold.party, 0);
    western.data[6] ^= 0x5A;
    western.data[7] ^= 0xA5;
    memset(western.nick, 0x50, 11);
    memset(western.ot, 0x50, 11);
    const char* nick = "Fuzzytails"; // mixed case: EncodeWesternText writes upper case only
    for (int i = 0; nick[i]; i++)
        western.nick[i] = static_cast<uint8_t>(nick[i] >= 'a' ? 0xA0 + (nick[i] - 'a') : 0x80 + (nick[i] - 'A'));
    Port::EncodeWesternText("RED", western.ot, 7);

    const PartyMon fromJp = Get(jpGold.view, jpGold.party, 1);
    const Port::GbMonOrigin fromJpOwn = Port::FindGbMonOrigin(Key(fromJp));
    const PartyMon fromKr = Get(krGold.view, krGold.party, 1);
    printf("Japanese Gold Pokémon: %s / %s (own bytes %s/ %s)\n", Ascii(fromJp.nick).c_str(), Ascii(fromJp.ot).c_str(),
           Hex(fromJpOwn.nick).c_str(), Hex(fromJpOwn.ot).c_str());
    printf("Korean Gold Pokémon: %s / %s\n", Ascii(fromKr.nick).c_str(), Ascii(fromKr.ot).c_str());

    Port::GbMonOrigin own;
    PartyMon got;

    got = Trade(jpGold, 0, western, own);
    Expect("western -> Japanese Gold, nickname", Ascii(got.nick), "CYNDAQUIL");
    Expect("western -> Japanese Gold, OT", Ascii(got.ot), "SEIYOU");
    Expect("western -> Japanese Gold, OT bytes", Hex(own.ot), Hex([] {
               auto k = Port::RomajiToJapanese("SEIYOU", 5);
               k.resize(6, 0x50);
               return k;
           }()));

    got = Trade(jpGold, 2, fromKr, own);
    Expect("Korean -> Japanese Gold, nickname", Ascii(got.nick), "PIDGEY");
    Expect("Korean -> Japanese Gold, OT", Ascii(got.ot), "KANKOKU");

    got = Trade(jpCrystal, 2, fromJp, own);
    Expect("Japanese Gold -> Japanese Crystal, nickname bytes", Hex(own.nick), Hex(fromJpOwn.nick));
    Expect("Japanese Gold -> Japanese Crystal, OT bytes", Hex(own.ot), Hex(fromJpOwn.ot));

    got = Trade(krGold, 0, western, own);
    Expect("western -> Korean Gold, nickname", Ascii(got.nick), "FUZZYTAILS");
    Expect("western -> Korean Gold, OT", Ascii(got.ot), "RED");

    got = Trade(krGold, 2, fromJp, own);
    Expect("Japanese Gold -> Korean Gold, nickname", Ascii(got.nick), Ascii(fromJp.nick));
    Expect("Japanese Gold -> Korean Gold, OT", Ascii(got.ot), Ascii(fromJp.ot));

    printf(gFailures ? "%d failed\n" : "all passed\n", gFailures);
    return gFailures ? 1 : 0;
}
