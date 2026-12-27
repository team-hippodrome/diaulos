// The game's own ♂ / ♀ symbols for the port's ImGui overlays (the summary cards' gender marks), as the game draws
// them after a name (the battle order screen, fragment12's func_81405CC4; the battle HUD): glyphs of its font, read
// from the ROM, not the overlay font's Unicode ones.
//
// The fonts (47580.c): a header at ROM 0x437670 (the decomp's D_437670: u8 mode, u8 extra count, u16 bitmap offset,
// three big-endian table offsets) and an archive of six PERS-SZP (Yay0) files at ROM 0x437750 (D_437750, opened by
// Font_OpenArchive), one per font size (Font_IdToSlot: font 1, 2, 4, 8, 0x10, 0x20 -> files 0-5). The US header's mode is
// 1, so a character's glyph is Font_GetAnkGlyphIndex's: its second table at index code - 0x90 for codes 0x90-0xFF. A file is
// the glyphs' advance widths (one byte per glyph) and from the bitmap offset the glyphs, w x h IA8 each (Font_DrawGlyph
// loads them as G_IM_FMT_IA 8b). 0xA9 = ♂ and 0xBE = ♀ (text table 13 entries 29 and 30, which the order screen draws
// after a Pokémon; Nidoran's species names end with them).
#include "overlay_draw.h"

#include <libultraship/libultraship.h>
#include <fast/Fast3dWindow.h>
#include <fast/interpreter.h>

#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <vector>

extern "C" {
const uint8_t* Port_RomBytes(void);  // os_devices.cpp
size_t Port_RomLength(void);
void Yay0_Decompress(void* src, void* dst); // stubs.c
}

namespace Port {
std::shared_ptr<Fast::Fast3dWindow> GetWindow(); // Engine.cpp
} // namespace Port

namespace {

constexpr uint32_t kFontHeader = 0x437670;
constexpr uint32_t kFontArchive = 0x437750;
// the largest font, font 0x10 (24 x 24, file 4; Font_LoadSizes loads it as 0x18 x 0x18): the sharpest when scaled
constexpr int kFontFile = 4, kCellW = 24, kCellH = 24;

uint32_t Be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

// the glyph's pixels as RGBA8 (the IA8 intensity as grey, its alpha as alpha), cut to its inked columns
bool ReadGlyph(uint8_t character, std::vector<uint8_t>& rgba, int& w, int& h) {
    const uint8_t* rom = Port_RomBytes();
    const size_t romSize = Port_RomLength();
    if (rom == nullptr || romSize < kFontArchive + 0x10 + (kFontFile + 1) * 0x10 || character < 0x90) return false;
    const uint8_t* header = rom + kFontHeader;
    const uint16_t bitmapOffset = (uint16_t)((header[2] << 8) | header[3]);
    const uint32_t table = Be32(header + 8);
    if (header[0] == 0 || table == 0 || table + (character - 0x90) >= kFontArchive - kFontHeader) return false;
    const uint8_t index = header[table + (character - 0x90)];

    const uint8_t* archive = rom + kFontArchive;
    if (Be32(archive + 12) <= (uint32_t)kFontFile) return false;
    const uint8_t* entry = archive + 0x10 + kFontFile * 0x10;
    const uint32_t offset = Be32(entry), size = Be32(entry + 4);
    if ((size_t)kFontArchive + offset + size > romSize || size < 0x28) return false;
    const uint8_t* file = archive + offset;
    if (memcmp(file, "PERS-SZP", 8) != 0) return false;
    const uint8_t* yay0 = file + Be32(file + 8);
    if (memcmp(yay0, "Yay0", 4) != 0) return false;
    std::vector<uint8_t> font(Be32(yay0 + 4));
    Yay0_Decompress((void*)yay0, font.data());
    const size_t at = bitmapOffset + (size_t)index * kCellW * kCellH;
    if (at + kCellW * kCellH > font.size()) return false;
    const uint8_t* ia = font.data() + at;

    int x0 = kCellW, x1 = -1;
    for (int y = 0; y < kCellH; y++) {
        for (int x = 0; x < kCellW; x++) {
            if (ia[y * kCellW + x] & 0x0F) {
                x0 = std::min(x0, x);
                x1 = std::max(x1, x);
            }
        }
    }
    if (x1 < x0) return false;
    w = x1 - x0 + 1;
    h = kCellH;
    rgba.assign((size_t)w * h * 4, 0);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const uint8_t p = ia[y * kCellW + x0 + x];
            uint8_t* o = &rgba[((size_t)y * w + x) * 4];
            o[0] = o[1] = o[2] = (uint8_t)((p >> 4) * 17);
            o[3] = (uint8_t)((p & 0x0F) * 17);
        }
    }
    return true;
}

struct Glyph {
    bool tried = false;
    PortOverlay::GameGlyph glyph{};
};
std::map<uint8_t, Glyph> gGlyphs;

} // namespace

// made on first use (render thread); nullptr when the ROM has no such glyph
const PortOverlay::GameGlyph* PortOverlay::GetGameGlyph(uint8_t character) {
    Glyph& g = gGlyphs[character];
    if (!g.tried) {
        std::vector<uint8_t> rgba;
        int w = 0, h = 0;
        auto window = Port::GetWindow();
        auto interp = window ? window->GetInterpreterWeak().lock() : nullptr;
        if (!interp) return nullptr; // (tried again next time)
        g.tried = true;
        if (ReadGlyph(character, rgba, w, h)) {
            auto* api = interp->GetCurrentRenderingAPI();
            const uint32_t tex = api->NewTexture();
            api->SelectTexture(0, tex);
            api->SetSamplerParameters(0, true, 0, 0);
            api->UploadTexture(rgba.data(), w, h);
            g.glyph.texture = api->GetTextureById((int)tex);
            g.glyph.width = (float)w / kCellH;
        }
    }
    return g.glyph.texture ? &g.glyph : nullptr;
}
