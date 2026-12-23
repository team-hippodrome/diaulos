// The ROM the port runs with: the original North American Pokemon Stadium 2 cartridge dump or the European English one,
// checked by SHA-1 (rom_check.cpp). The port's tables (src/port/generated) come from the decomp's link map of the North
// American ROM, and the European one is rearranged to match (european_rom.h); any other dump (a revision, a hack or
// translation, a trimmed or damaged file) starts but reads its data from the wrong places and crashes later.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace Port {

// SHA-1 of the original "Pokemon Stadium 2 (USA).z64" (64 MiB, big-endian), as pokestadiumgs's matching build
constexpr const char* kRomSha1 = "d8343e69a7dc63b869cf6361d87cde64444281d3";
constexpr size_t kRomSize = 64 * 1024 * 1024;
// The same dump with jrra's "Pokemon Stadium 2 Debug Menu Patch v1" (jrra-np3e0-v1.xdelta): the options menu becomes
// the game's leftover debug menu. The patch changes only code the port runs from C (65820.c Game_State11_DebugMenu)
// and the header checksum, so the port's tables still fit it.
constexpr const char* kDebugMenuRomSha1 = "dc5ba4c48c4a72d986283afd9ac46e5beefc63bf";
// SHA-1 of the original "Pokemon Stadium 2 (Europe).z64", the English one (NP3P)
constexpr const char* kEuropeanRomSha1 = "f6a7e8146433a48bf101722e30bf86311a641f7b";

// lowercase hex SHA-1 of a buffer, or of a file ("" when the file cannot be read)
std::string Sha1Hex(const uint8_t* data, size_t size);
std::string Sha1HexFile(const std::string& path);

// "" when the ROM is one of the dumps above, else a short reason. PORT_ANY_ROM=1 accepts any ROM (debugging).
std::string CheckRomDump(const uint8_t* data, size_t size);
std::string CheckRomDumpFile(const std::string& path);

} // namespace Port
