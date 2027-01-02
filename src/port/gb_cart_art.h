#pragma once
// The launcher's Game Boy cartridge pictures, rebuilt from the cartridge ROM itself: a Pokémon that fits each game,
// its front sprite decompressed from the ROM and colored with the game's own palette. Nothing is bundled: a ROM that
// is not a Pokémon Red/Green/Blue/Yellow/Gold/Silver/Crystal cartridge (or that the lookups below do not recognize)
// gets no picture.
//
// Which Pokémon: the cover legendary of each Gen 2 game (Gold: Ho-Oh, Silver: Lugia, Crystal: Suicune) and, so that
// they look at home beside those, the fully evolved starter of each Gen 1 game (Red: Charizard, Green: Venusaur,
// Blue: Blastoise); Yellow keeps Pikachu.
//
// Every table is found by content, not by address, so the same code reads the Japanese, Korean and Western releases.
// Gen 1 (Stadion's decoder):
// - the base stats table (28 bytes per Pokémon, Pokédex order) by Bulbasaur's entry: size byte and front pic pointer;
// - PokedexOrder (internal index -> Pokédex number) by its first 8 entries;
// - the pic bank by parsing UncompressMonSprite's "cp index / ld a, bank / jr c" chain (JP Red/Green split differ);
// - MonsterPalettes (Pokédex number -> SGB palette id) by its first 10 entries; SuperPalettes follows it.
// Gen 2 (pret/pokegold, pret/pokecrystal):
// - the base stats table (32 bytes per Pokémon) by Bulbasaur's entry: the pic size byte (0x55 / 0x66 / 0x77);
// - PokemonPicPointers (bank + address, front then back, 6 bytes per Pokémon) as the one run of 251 such entries;
//   the bank goes through FixPicBank, which differs per game (Gold/Silver: a $13/$14/$1F remap table, Crystal: the
//   stored bank plus PICS_FIX $36): each candidate is tried and the one whose LZ stream decodes is kept;
// - the pic: Gen 2's LZ format (home/decompress.asm), the first frame's tiles column-major;
// - PokemonPalettes (8 bytes per Pokémon: the normal pair, then the shiny pair; white and black around them) by its
//   entry 000; the shiny pair is the second half of each entry.
// - Crystal's front pic animations (engine/gfx/pic_animation.asm): the animation script, the frames and the bitmasks,
//   their tables found through the code that reads them (GetMonAnimPointer, GetMonFramesPointer,
//   GetMonBitmaskPointer). Gold and Silver have none.

#include <cstdint>
#include <string>
#include <vector>

namespace Port {

struct GbCartArt {
    // "red" | "green" | "blue" | "yellow" | "gold" | "silver" | "crystal" | "" (not a Pokémon cartridge we know)
    std::string version;
    int generation = 0;         // 1 or 2 (0 when version is "")
    int dex = 0;                // Pokédex number of the label Pokémon
    int width = 0, height = 0;  // sprite size in pixels (a multiple of 8; 0 when no sprite was found)
    std::vector<uint8_t> shade; // width * height shades, 0 (white) .. 3 (black), row-major
    uint32_t rgb[4] = { 0xE0F8D0, 0x88C070, 0x346856, 0x081820 }; // 0xRRGGBB per shade; DMG green without palette data
    bool romPalette = false;    // rgb[] came from the ROM's palette (SGB for Gen 1, GBC for Gen 2)
    bool shiny = false;         // rgb[] is the shiny palette (Gen 2 only)

    // Crystal's front pic animation (anim.asm, played on a loop): frames[0] is shade (the still picture); timeline
    // lists (frame, duration in 60 Hz ticks) as the script plays them, repeats expanded. Empty: no animation.
    std::vector<std::vector<uint8_t>> frames;
    std::vector<std::pair<int, int>> timeline;
    int timelineTicks = 0; // the sum of the timeline's durations
    // the picture to show `tick` 60 Hz ticks after the animation started (the still picture without one)
    const std::vector<uint8_t>& FrameAt(uint64_t tick) const;
};

// version from the header title (0x134), as the launcher names carts
std::string GbCartVersion(const std::vector<uint8_t>& rom);

// the Pokédex number the launcher draws for a version ("" -> 0)
int GbCartLabelDex(const std::string& version);

// decode the label Pokémon of a whole GB ROM image; false (art.width == 0) when it cannot be found. shiny: use the
// Pokémon's shiny palette (Gen 2; Gen 1 has none and ignores it).
bool DecodeGbCartArt(const std::vector<uint8_t>& rom, GbCartArt& art, bool shiny = false);

} // namespace Port
