// European English ROM to US layout (european_rom.h). The addresses come from the decomp's matching builds of both ROMs
// (pokestadiumgs yamls/{us,eu}/rom.yaml, linker_scripts/eu). Machine code moves along with the data but is not
// corrected: the port never runs it.
#include "european_rom.h"
#include "rom_check.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <utility>

namespace {

// From US ROM offset `us` up to the next row, the European ROM has the same bytes at `eu`.
struct Move {
    uint32_t us, eu;
};
constexpr Move kMoves[] = {
    { 0x0, 0x0 },           { 0x2CA0, 0x2C70 },     { 0x57C0, 0x57A0 },       { 0x186C0, 0x18650 },
    { 0x207E0, 0x20780 },   { 0x229E0, 0x229D0 },   { 0x28D40, 0x28D20 },     { 0x35BE0, 0x35CB0 },
    { 0x35D40, 0x35E20 },   { 0x746D0, 0x74830 },   { 0xE1E10, 0xE1F80 },     { 0x2361E0, 0x2364C0 },
    { 0x23C2E0, 0x23C660 }, { 0x154F190, 0x154F530 }, // the sequences before this one are 0x20 bytes longer
    { 0x1606560, 0x1606560 }, // the archives start at the same page in both
};

// N64 addresses from `eu` up to the next row are `toUs` further along in the US build. Up to kDataStart the rows are
// the resident code's functions; then resident data and bss, fragment 11 (menu widgets) and fragment 45 (Pokémon Quiz).
struct AddressRange {
    uint32_t eu;
    int32_t toUs;
};
constexpr uint32_t kDataStart = 0x80085000;
constexpr AddressRange kAddresses[] = {
    { 0x80000400, 0 },      { 0x80001AFC, 0x4 },    { 0x80001C88, 0x20 },   { 0x80001C90, 0x44 },
    { 0x80001C98, 0x18 },   { 0x80001CAC, 0x30 },   { 0x80004BA0, 0x20 },   { 0x80015DE0, 0x78 },
    { 0x80017A50, 0x70 },   { 0x8001FB80, 0x60 },   { 0x80021DD0, 0x10 },   { 0x80028120, 0x20 },
    { 0x80034CF8, -0xB0 },  { 0x80034DD0, -0xD8 },  { 0x800350B0, -0xD0 },  { 0x80035220, -0xE0 },
    { 0x80073918, -0xF0 },  { 0x80073B48, -0x15C }, { 0x80073C30, -0x160 }, { 0x801345E0, 0 },
    { 0x81607724, -0x8 },   { 0x816077C8, -0x10 },  { 0x8160D790, 0 },      { 0x8AB0FE90, -0x88 },
    { 0x8AB10820, -0xC4 },  { 0x8AB10BD0, -0x100 }, { 0x8AB10E64, -0x13C }, { 0x8AB11204, -0x170 },
    { 0x8AB175B4, -0x17C }, { 0x8AC00000, 0 },
};

// The resident image and the fragments (US offsets): the only data with addresses that differ between the ROMs
constexpr uint32_t kImagesStart = 0x1000, kImagesEnd = 0x437610;
// Fragment 1's callback slots, `j function; nop` (data_lift.c Lift_ResolveCode)
constexpr uint32_t kJumpStubsStart = 0xA8A80, kJumpStubsEnd = 0xAD260;

// Numbers in the data (US offsets) that read like the address of something that moved: colours, coordinates and the like
constexpr uint32_t kNotAddresses[] = {
    0x88978, 0x8F288, 0x8F2A8, 0x8F2C8, 0x8F2E8, 0x93AF0, 0x93ED4,  0x93F9C,  0x94194,
    0x941D4, 0x94664, 0x9AFCC, 0x9BAD4, 0x9BC10, 0x1CE290, 0x3F26F4, 0x3F2854,
};

// Values the US build has elsewhere in its data (US offsets)
struct Word {
    uint32_t us, value;
};
constexpr Word kWords[] = {
    // the headers of fragments 11 and 45: relocation table offset, size in the ROM, size in RAM
    { 0xD7BB4, 0xC300 },    { 0xD7BB8, 0xD770 },    { 0xD7BBC, 0xC300 },
    { 0x225194, 0x11D00 },  { 0x225198, 0x17160 },  { 0x22519C, 0x17460 },
    // four of the five audio set-ups (libaudio/heap.c gAudioSpecs): 28,800 Hz with a sound task every other frame, for 60 Hz video.
    // The European ones are 30,000 Hz with a task every frame, for 50 Hz.
    { 0x95258, 28800 },     { 0x95268, 0x06000200 }, { 0x952C8, 28800 },    { 0x952D8, 0x06000200 },
    { 0x95300, 28800 },     { 0x95310, 0x06000200 }, { 0x95338, 28800 },    { 0x95348, 0x06000200 },
};

constexpr uint32_t kSequenceTable = 0x87020;  // US 0x80086420: 16 bytes, then {offset, size, two more words} each
constexpr uint32_t kSequences = 0x14D6660;    // D_14D6660
constexpr uint32_t kSequencesEnd = 0x154F190; // D_154F190, the announcer's cue banks
constexpr uint32_t kEuSequences = 0x14D69E0;
constexpr uint32_t kUnusedRom = 0x1606560, kUnusedRomEnd = 0x1608000; // 0xFF padding before the archives
// A sequence starts with its tempo (0xDD n). Many are timed to the video frame: 225 at 60 Hz, 187 at 50 Hz (226C0.c
// Audio_Update sets the same two numbers from code).
constexpr uint8_t kTempoCommand = 0xDD, kTempo50Hz = 187, kTempo60Hz = 225;

uint32_t Read(const std::vector<uint8_t>& rom, uint32_t at) {
    return ((uint32_t)rom[at] << 24) | ((uint32_t)rom[at + 1] << 16) | ((uint32_t)rom[at + 2] << 8) | rom[at + 3];
}

void Write(std::vector<uint8_t>& rom, uint32_t at, uint32_t value) {
    for (int i = 0; i < 4; i++) {
        rom[at + i] = (uint8_t)(value >> (24 - 8 * i));
    }
}

uint32_t UsAddress(uint32_t eu) {
    const AddressRange* next = std::upper_bound(std::begin(kAddresses), std::end(kAddresses), eu,
                                                [](uint32_t v, const AddressRange& r) { return v < r.eu; });
    return next == std::begin(kAddresses) ? eu : eu + (uint32_t)std::prev(next)->toUs;
}

void FixAddresses(std::vector<uint8_t>& rom) {
    for (uint32_t at = kImagesStart; at < kImagesEnd; at += 4) {
        const uint32_t v = Read(rom, at);
        uint32_t us = v;
        if (at >= kJumpStubsStart && at < kJumpStubsEnd && (v >> 26) == 2 && Read(rom, at + 4) == 0) {
            us = 0x08000000 | ((UsAddress(0x80000000 | ((v & 0x03FFFFFF) << 2)) & 0x0FFFFFFF) >> 2);
        } else if ((v >= kDataStart || v % 4 == 0) && // (a function's address is a multiple of 4)
                   v != 0x80004000 && v != 0x80008000 && // pairs of round numbers, in many places
                   !std::binary_search(std::begin(kNotAddresses), std::end(kNotAddresses), at)) {
            us = UsAddress(v);
        }
        if (us != v) {
            Write(rom, at, us);
        }
    }
}

// The sequences keep their European order and bytes. They are 0x20 bytes too long for the US gap, so the last one goes
// into unused ROM.
bool PlaceSequences(std::vector<uint8_t>& rom, const std::vector<uint8_t>& eu) {
    const uint32_t count = Read(rom, kSequenceTable) >> 16;
    if (count == 0 || count > 256) {
        return false;
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t entry = kSequenceTable + 16 + 16 * i;
        const uint32_t offset = Read(rom, entry), size = Read(rom, entry + 4);
        if (offset > eu.size() - kEuSequences || size > eu.size() - kEuSequences - offset) {
            return false;
        }
        uint32_t to = kSequences + offset;
        if (to + size > kSequencesEnd) {
            if (i != count - 1 || size > kUnusedRomEnd - kUnusedRom) {
                return false;
            }
            to = kUnusedRom;
            Write(rom, entry, to - kSequences);
        }
        std::copy_n(eu.begin() + kEuSequences + offset, size, rom.begin() + to);
        if (size >= 2 && rom[to] == kTempoCommand && rom[to + 1] == kTempo50Hz) {
            rom[to + 1] = kTempo60Hz;
        }
    }
    return true;
}

} // namespace

bool Port::IsEuropeanRom(const uint8_t* rom, size_t size) {
    return size == kRomSize && memcmp(rom + 0x3B, "NP3P", 4) == 0;
}

bool Port::EuropeanRomToUsLayout(std::vector<uint8_t>& rom) {
    if (!IsEuropeanRom(rom.data(), rom.size())) {
        return false;
    }
    std::vector<uint8_t> us(rom.size());
    for (size_t i = 0; i < std::size(kMoves); i++) {
        const uint32_t end = i + 1 < std::size(kMoves) ? kMoves[i + 1].us : (uint32_t)rom.size();
        std::copy_n(rom.begin() + kMoves[i].eu, end - kMoves[i].us, us.begin() + kMoves[i].us);
    }
    FixAddresses(us);
    for (const Word& w : kWords) {
        Write(us, w.us, w.value);
    }
    if (!PlaceSequences(us, rom)) {
        return false;
    }
    rom = std::move(us);
    return true;
}
