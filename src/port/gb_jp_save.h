#pragma once
// Japanese Pokémon Red/Green/Blue/Yellow cartridges for the US Stadium.
//
// The US Stadium only takes western cartridges: its header checks want destination code 1 and a 1 MB ROM, and it reads
// the battery RAM in the western layout (11-byte names, 12 boxes of 20 Pokémon). A Japanese cartridge has the
// Japanese layout (6-byte names in kana, 8 boxes of 30), so the Transfer Pak (transfer_pak.cpp) presents it as an
// western one: a 1 MB ROM image with a western header, and battery RAM in the western layout, built from the
// cartridge's own RAM. Writes to that view are converted back into the Japanese RAM. The GB Tower runs the Japanese
// game itself and so reads the cartridge's RAM as it is.
//
// The 240 box slots map one to one: Japanese box n (1-8) shows its first 20 Pokémon as box n, and Pokémon 21-30 of
// boxes 1+2, 3+4, 5+6 and 7+8 fill boxes 9, 10, 11 and 12. Names are written in romaji (a Pokémon that keeps its
// species name gets the English species name); converting back restores the original kana for every name that came
// from the cartridge, and spells any other name in katakana.
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Port {

constexpr size_t kGbSaveSize = 0x8000;

// Whether this ROM (its first 0x150 bytes at least) is a Japanese Red/Green/Blue/Yellow cartridge with 32 KB of
// battery RAM.
bool IsJapaneseGen1Rom(const uint8_t* rom, size_t size);
// The ROM image the US Stadium accepts: at least 1 MB (a smaller ROM repeats, as its address lines do on the real
// cartridge), destination code 1, ROM size code 5, an MBC3 instead of an MBC1, with the header and global checksums
// recomputed.
std::vector<uint8_t> WesternRomImage(const std::vector<uint8_t>& rom);

// What a conversion remembers, so that converting back gives the cartridge's own bytes for what didn't change.
struct GbJpSaveMap {
    std::array<uint8_t, 11> player{}, rival{};             // the names as presented
    std::map<std::string, std::array<uint8_t, 12>> mons;   // Pokémon key + presented nickname/OT -> Japanese nickname+OT
    int overflowSplit[4] = {};                              // Pokémon of box 9+j that came from Japanese box 2j+1
    uint8_t currentBox = 0;                                 // Japanese current box byte
};

// Japanese battery RAM (32 KB) -> western layout (32 KB), with valid checksums.
void JapaneseSaveToWestern(const uint8_t* jp, uint8_t* western, GbJpSaveMap& map);
// Western layout -> Japanese battery RAM. 'jp' holds the cartridge's RAM and is updated in place; what has no
// counterpart in the western view (battle scratch data) stays as it is. Checksums are recomputed.
void WesternSaveToJapanese(const uint8_t* western, uint8_t* jp, const GbJpSaveMap& map);

// The trainer name and ID of a Japanese save in romaji, empty when its checksum is wrong.
bool JapaneseSaveTrainer(const uint8_t* jp, size_t size, std::string& name, unsigned& id);

// Name conversion (Game Boy character sets): a Japanese name (up to 5 kana, terminated by 0x50) to romaji, at most
// 'maxChars' letters, 0x50-terminated in 11 bytes; and a western name back to katakana.
std::array<uint8_t, 11> JapaneseNameToWestern(const uint8_t* jp, int maxChars);
std::array<uint8_t, 6> WesternNameToJapanese(const uint8_t* western);

// Longer text (mail): Japanese text of up to 'length' bytes in Hepburn romaji ('\n' for a line break, 0x4E), and
// romaji back to at most maxKana kana.
std::string JapaneseTextToRomaji(const uint8_t* jp, size_t length);
std::vector<uint8_t> RomajiToJapanese(const std::string& romaji, size_t maxKana);
// Western-set text as ASCII (upper case, '\n' for 0x4E, '\x01' ♂, '\x02' ♀) and back; Encode returns the bytes
// written (no terminator).
std::string WesternTextToAscii(const uint8_t* western, size_t length);
size_t EncodeWesternText(const std::string& text, uint8_t* out, size_t capacity);

} // namespace Port
