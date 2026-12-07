// The Seeded Challenge Cup's seed window (seeded_cup.c keeps its state and publishes what it shows), drawn by ImGui
// over the Challenge Cup's division screen, on the game's 4:3 stage (640 x 480 units) scaled to the picture, as the
// trainer memory screen is (memory_screen.cpp). Closed, only a hint shows in the bottom right corner; open, a window
// in the middle shows the seed's 8 hexadecimal digits, the one being edited highlighted.
#include "enhancements.h"
#include "overlay_draw.h"

#include <libultraship/libultraship.h>
#include <ship/window/gui/Gui.h>
#include <ship/window/gui/GuiWindow.h>

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <memory>

using PortOverlay::Rgba;
using PortOverlay::Text;

namespace {

constexpr float kWinW = 360.0f, kWinH = 168.0f;
constexpr float kWinX = (640.0f - kWinW) / 2, kWinY = (480.0f - kWinH) / 2;

class SeedEntryWindow : public Ship::GuiWindow {
  public:
    SeedEntryWindow() : GuiWindow("gEnhancements.SeedEntryOverlay", "Challenge Cup seed") {
    }

    void Draw() override {
        PortEnhSeedView v;
        if (!Port_Enh_SeededCupEnabled() || !Port_Enh_LatestSeedEntry(&v)) return;
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        const float W = vp->Size.x, H = vp->Size.y;
        if (W <= 0 || H <= 0) return;
        const float aspect = Port::AspectSetting() == 1 ? 16.0f / 9.0f : 4.0f / 3.0f;
        const float picW = std::min(W, H * aspect), picH = picW / aspect;
        mScale = picH / 480.0f;
        mX0 = vp->Pos.x + (W - picH * 4.0f / 3.0f) / 2;
        mY0 = vp->Pos.y + (H - picH) / 2;
        mDl = ImGui::GetForegroundDrawList();
        mFont = Port::CardFont(14.0f * mScale);
        if (mFont == nullptr) mFont = ImGui::GetFont();

        if (!v.open && v.anim <= 0.0f) {
            DrawHint(v);
            return;
        }
        // the frame grows from its middle (and shrinks back when closed); the contents show once it is full size
        const float w = kWinW * v.anim, h = kWinH * v.anim;
        Rect(kWinX + (kWinW - w) / 2, kWinY + (kWinH - h) / 2, w, h, Rgba(0x08, 0x0C, 0x18, 0xF0), 6.0f);
        if (v.anim < 1.0f || !v.open) return;
        Rect(kWinX, kWinY, kWinW, 2.0f, Rgba(0xF8, 0xD8, 0x30, 0xFF), 0.0f);
        DrawContents(v);
    }

  protected:
    void DrawElement() override {
    }
    void UpdateElement() override {
    }

  private:
    ImDrawList* mDl = nullptr;
    ImFont* mFont = nullptr;
    float mScale = 1.0f, mX0 = 0.0f, mY0 = 0.0f;

    ImVec2 P(float x, float y) const {
        return ImVec2(mX0 + x * mScale, mY0 + y * mScale);
    }
    void Rect(float x, float y, float w, float h, ImU32 col, float round) {
        mDl->AddRectFilled(P(x, y), P(x + w, y + h), col, round * mScale);
    }
    void Txt(float x, float y, float size, float maxw, const char* s, ImU32 col) {
        Text(mDl, mFont, P(x, y).x, P(x, y).y, size * mScale, maxw * mScale, s, col);
    }
    float TextW(float size, const char* s) const {
        return mFont->CalcTextSizeA(size * mScale, FLT_MAX, 0, s).x / mScale;
    }
    void Centered(float y, float size, const char* s, ImU32 col) {
        const float w = std::min(TextW(size, s), kWinW - 24.0f);
        Txt(kWinX + (kWinW - w) / 2, y, size, kWinW - 24.0f, s, col);
    }

    void DrawHint(const PortEnhSeedView& v) {
        char buf[64];
        if (v.random) snprintf(buf, sizeof buf, "%s", Port_PortString("PORT_SEED_HINT"));
        else snprintf(buf, sizeof buf, "%s %08X", Port_PortString("PORT_SEED_HINT_SET"), (unsigned)v.value);
        const float w = TextW(14.0f, buf);
        Rect(620.0f - w - 12.0f, 452.0f, w + 12.0f, 22.0f, Rgba(0, 0, 0, 0xA0), 4.0f);
        Txt(620.0f - w - 6.0f, 455.0f, 14.0f, 0, buf, Rgba(0xFF, 0xFF, 0xFF, 0xFF));
    }

    void DrawContents(const PortEnhSeedView& v) {
        Centered(kWinY + 12.0f, 18.0f, Port_PortString("PORT_SEED_TITLE"), Rgba(0xFF, 0xFF, 0xFF, 0xFF));

        // the digits, each in its box; the one being edited highlighted, with arrows above and below it
        constexpr float box = 30.0f, gap = 6.0f, size = 26.0f;
        const float x0 = kWinX + (kWinW - (8 * box + 7 * gap)) / 2, y = kWinY + 58.0f;
        for (int i = 0; i < 8; i++) {
            const float x = x0 + i * (box + gap);
            const bool cur = i == v.cursor;
            Rect(x, y, box, box + 6.0f, cur ? Rgba(0x30, 0x50, 0x90, 0xFF) : Rgba(0x20, 0x28, 0x40, 0xFF), 4.0f);
            char d[2] = { "0123456789ABCDEF"[(v.value >> ((7 - i) * 4)) & 0xF], '\0' };
            Txt(x + (box - TextW(size, d)) / 2, y + 4.0f, size, 0, d, Rgba(0xFF, 0xFF, 0xFF, 0xFF));
            if (cur) {
                const float cx = x + box / 2;
                const ImU32 a = Rgba(0xF8, 0xD8, 0x30, 0xFF);
                mDl->AddTriangleFilled(P(cx, y - 12.0f), P(cx - 6.0f, y - 4.0f), P(cx + 6.0f, y - 4.0f), a);
                mDl->AddTriangleFilled(P(cx, y + box + 18.0f), P(cx - 6.0f, y + box + 10.0f),
                                       P(cx + 6.0f, y + box + 10.0f), a);
            }
        }
        if (v.last) {
            Centered(y + box + 22.0f, 12.0f, Port_PortString("PORT_SEED_LAST"), Rgba(0xA0, 0xA0, 0xA0, 0xFF));
        }
        Centered(kWinY + kWinH - 42.0f, 13.0f, Port_PortString("PORT_SEED_KEYS"), Rgba(0xC0, 0xC0, 0xC0, 0xFF));
        Centered(kWinY + kWinH - 24.0f, 13.0f, Port_PortString("PORT_SEED_BUTTONS"), Rgba(0xC0, 0xC0, 0xC0, 0xFF));
    }
};

} // namespace

void PortOverlay::InstallSeedEntry(void* gui) {
    auto w = std::make_shared<SeedEntryWindow>();
    static_cast<Ship::Gui*>(gui)->AddGuiWindow(w);
    w->Show();
}
