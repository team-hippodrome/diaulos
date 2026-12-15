#pragma once
// Japanese and Korean Pokémon Gold/Silver and Japanese Crystal cartridges for the US Stadium 2.
//
// The US Stadium 2 only reads the western battery-RAM layout of Gold/Silver/Crystal (11-byte names, 14 boxes of
// 20 Pokémon), and only accepts a cartridge whose header has destination code 1. The Transfer Pak (transfer_pak.cpp)
// therefore presents a Japanese or Korean cartridge as a western one: its header with destination code 1, and its
// battery RAM converted to the western layout ("the view"). Stadium's writes to the view are converted back
// into the cartridge's own layout, and the GB Tower, which runs the game itself, keeps reading the RAM as it is.
//
// Korean Gold/Silver is a one-off localization of the western Gold/Silver: western save structure and 11-byte
// names, with the Korean character set and a few fields moved. Japanese Gold/Silver/Crystal have their own layout.
//
// The field-by-field mapping is generated from the games' disassemblies (gb_gen2_layouts.inc,
// tools/gb_layout/gen_gen2_layouts.py; Korean Gold/Silver, which has none, from the Korean ROM's save code).
// What gb_gen2_save.cpp converts itself:
//   - names: romanized (gb_jp_save.h / gb_kr_names.h); a Pokémon still called by its species name gets the English
//     species name, an Egg is "EGG". Converting back restores the cartridge's own bytes for every name that came from
//     it, and spells any other name in the cartridge's character set;
//   - PC boxes: Japanese box n (1-9) shows its first 20 Pokémon as box n; Pokémon 21-30 of boxes 1+2, 3+4, 5+6, 7+8
//     and 9 fill boxes 10-14 ("BOX1&2" ... "BOX9-2"). Korean boxes are already 14 of 20;
//   - mail messages, box names (the default ボックスN / 박스N is BOXN), the Magikarp record (millimetres in Japan and
//     Korea, feet and inches elsewhere);
//   - checksums, and the cartridge's backup copy of its save, rewritten from the main copy as the game itself does.
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Port {

enum class Gen2Cart { None, JapaneseGoldSilver, KoreanGoldSilver, JapaneseCrystal };
const char* Gen2CartName(Gen2Cart kind);

// Which Japanese or Korean Gold/Silver/Crystal this ROM (its header at least) is, None for any other cartridge.
Gen2Cart DetectGen2Cart(const uint8_t* rom, size_t size);
// The ROM image Stadium accepts: the same ROM with destination code 1 and the header checksum recomputed (Korean
// cartridges already have code 1).
std::vector<uint8_t> WesternGen2RomImage(const std::vector<uint8_t>& rom);

// What a conversion remembers, so that converting back gives the cartridge's own bytes for what didn't change.
struct Gen2SaveMap {
    Gen2Cart kind = Gen2Cart::None;
    std::vector<uint8_t> presented;                        // the view as it was built
    std::map<std::string, std::vector<uint8_t>> mons;      // Pokémon key + presented names -> cartridge nickname + OT
    std::map<std::string, std::vector<uint8_t>> nicks, ots; // presented name -> cartridge name
    std::map<std::string, std::vector<uint8_t>> mails;      // presented mail -> cartridge mail
    int overflowSplit[5] = {-1, -1, -1, -1, -1};           // Pokémon of box 10+j that came from Japanese box 2j+1
                                                           // (-1: unknown, the first box takes what fits)
    bool usedBackup = false;                               // the cartridge's main save was damaged; the view is its backup
};

// Cartridge battery RAM (32 KB; Japanese Crystal 64 KB) -> western layout (32 KB, kGen2ViewSize), with valid checksums when the cartridge's
// save is valid (main copy, else its backup).
constexpr size_t kGen2ViewSize = 0x8000;
void Gen2CartToWestern(Gen2Cart kind, const uint8_t* cart, size_t cartSize, uint8_t* view, Gen2SaveMap& map);
// The view -> cartridge battery RAM, updated in place: only what the view changed since it was built is written, and
// the checksums and the backup copy are rewritten.
void WesternToGen2Cart(const uint8_t* view, uint8_t* cart, size_t cartSize, const Gen2SaveMap& map);

} // namespace Port
