// Drawing helpers the port's ImGui overlays share (summary_bars.cpp, memory_screen.cpp).
#ifndef DIAULOS_OVERLAY_DRAW_H
#define DIAULOS_OVERLAY_DRAW_H

#include <imgui.h>

#include <algorithm>
#include <cfloat>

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

// The trainer memory screen's window (memory_screen.cpp), added with the summary bars'.
void InstallMemoryScreen(void* gui);

// The Seeded Challenge Cup's seed window (seed_entry.cpp), added with the summary bars'.
void InstallSeedEntry(void* gui);

} // namespace PortOverlay

#endif
