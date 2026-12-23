// The European English ROM (NP3P) as the ROM the game runs from. The port's tables (src/port/generated) and the ROM
// offsets in the game code are the US ROM's. The European ROM holds the same data a little further along, so it is
// rearranged into the US layout once, in memory, when it is loaded; everything after that reads it as the US ROM.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Port {

// Whether a big-endian ROM's header names the European English release
bool IsEuropeanRom(const uint8_t* rom, size_t size);

// Rearranges a European English ROM into the US layout in place; false (the ROM unchanged) for any other ROM.
bool EuropeanRomToUsLayout(std::vector<uint8_t>& rom);

} // namespace Port
