// Converts Gold/Silver/Crystal battery saves between a Japanese or Korean cartridge's layout and the western one, with the
// same code the Transfer Pak uses (src/port/gb_gen2_save.cpp). For checking the port against ares, which only runs
// the US Stadium with western carts: give ares the US game with the view this tool writes, and the port the
// Japanese or Korean game with its own save.
//   to-western   <rom> <cartridge.sav> <view.sav>    the view Stadium gets of the cartridge's save
//   from-western <rom> <view.sav> <cartridge.sav>    a cartridge save holding what the view holds (a western save
//                                                 converted into the Japanese or Korean layout; the cartridge file is updated if
//                                                 it exists, else made from zeroes)
// Build from the repository root:
//   clang++ -std=c++17 -Isrc/port tools/gb_gen2_convert.cpp src/port/gb_gen2_save.cpp src/port/gb_jp_save.cpp \
//       src/port/gb_kr_names.cpp src/port/gb_mon_origin.cpp -o /tmp/gb_gen2_convert
#include "gb_gen2_save.h"
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
std::vector<uint8_t> Read(const char* path, bool required = true) {
    std::vector<uint8_t> data;
    FILE* f = fopen(path, "rb");
    if (f == nullptr) {
        if (required) { fprintf(stderr, "cannot open %s\n", path); exit(1); }
        return data;
    }
    fseek(f, 0, SEEK_END);
    data.resize(static_cast<size_t>(ftell(f)));
    fseek(f, 0, SEEK_SET);
    if (fread(data.data(), 1, data.size(), f) != data.size()) { fprintf(stderr, "cannot read %s\n", path); exit(1); }
    fclose(f);
    return data;
}
void Write(const char* path, const std::vector<uint8_t>& data) {
    FILE* f = fopen(path, "wb");
    if (f == nullptr || fwrite(data.data(), 1, data.size(), f) != data.size()) { fprintf(stderr, "cannot write %s\n", path); exit(1); }
    fclose(f);
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 5) {
        fprintf(stderr, "usage: %s to-western|from-western <rom> <in.sav> <out.sav>\n", argv[0]);
        return 2;
    }
    const std::vector<uint8_t> rom = Read(argv[2]);
    const Port::Gen2Cart kind = Port::DetectGen2Cart(rom.data(), rom.size());
    if (kind == Port::Gen2Cart::None) { fprintf(stderr, "%s is not a Japanese or Korean Gold/Silver/Crystal ROM\n", argv[2]); return 1; }
    static const uint32_t ramSizes[] = {0, 0x800, 0x2000, 0x8000, 0x20000, 0x10000};
    const size_t cartSize = rom[0x149] < 6 ? ramSizes[rom[0x149]] : 0;
    std::vector<uint8_t> view(Port::kGen2ViewSize);
    Port::Gen2SaveMap map;
    if (strcmp(argv[1], "to-western") == 0) {
        std::vector<uint8_t> cart = Read(argv[3]);
        cart.resize(cartSize, 0);
        Port::Gen2CartToWestern(kind, cart.data(), cart.size(), view.data(), map);
        Write(argv[4], view);
        return 0;
    }
    if (strcmp(argv[1], "from-western") == 0) {
        view = Read(argv[3]);
        view.resize(Port::kGen2ViewSize, 0);
        std::vector<uint8_t> cart = Read(argv[4], false);
        cart.resize(cartSize, 0);
        map.kind = kind; // nothing presented: every field counts as written
        Port::WesternToGen2Cart(view.data(), cart.data(), cart.size(), map);
        Write(argv[4], cart);
        return 0;
    }
    fprintf(stderr, "unknown mode %s\n", argv[1]);
    return 2;
}
