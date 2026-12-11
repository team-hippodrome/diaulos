// Drawing helpers the port's ImGui overlays share (summary_bars.cpp, memory_screen.cpp).
#ifndef DIAULOS_OVERLAY_DRAW_H
#define DIAULOS_OVERLAY_DRAW_H

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <cstdint>

namespace Port {
int AspectSetting();            // Engine.cpp: 0 = 4:3, 1 = 16:9
ImFont* CardFont(float pixels); // launcher.cpp
} // namespace Port

namespace PortOverlay {

inline ImU32 Rgba(int r, int g, int b, int a) {
    return IM_COL32(std::clamp(r, 0, 255), std::clamp(g, 0, 255), std::clamp(b, 0, 255), std::clamp(a, 0, 255));
}

// Text at `size` pixels, squeezed down (to 70%) when it is wider than `maxw`, then clipped.
inline void Text(ImDrawList* dl, ImFont* f, float x, float y, float size, float maxw, const char* s, ImU32 col) {
    if (s == nullptr || *s == '\0') return;
    const float w = f->CalcTextSizeA(size, FLT_MAX, 0, s).x;
    if (maxw <= 0) {
        dl->AddText(f, size, ImVec2(x, y), col, s);
        return;
    }
    if (w > maxw) size = std::max(size * 0.7f, size * maxw / w);
    dl->PushClipRect(ImVec2(x, y - size), ImVec2(x + maxw, y + size * 2), true);
    dl->AddText(f, size, ImVec2(x, y), col, s);
    dl->PopClipRect();
}

// One of the game's own font glyphs (game_glyphs.cpp), for the symbols the overlay font draws differently: 0xA9 ♂
// and 0xBE ♀. `width` is its inked width over its height (draw it h tall and h * width wide).
struct GameGlyph {
    ImTextureID texture;
    float width;
};
// nullptr if the ROM's font has none (render thread)
const GameGlyph* GetGameGlyph(uint8_t character);
#define PORT_GLYPH_MALE 0xA9
#define PORT_GLYPH_FEMALE 0xBE

// The trainer memory screen's window (memory_screen.cpp), added with the summary bars'.
void InstallMemoryScreen(void* gui);

// The Seeded Challenge Cup's seed window (seed_entry.cpp), added with the summary bars'.
void InstallSeedEntry(void* gui);

} // namespace PortOverlay

#endif
