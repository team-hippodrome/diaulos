// The side summary bars (hippodrome-utils docs/specs/PARTY_SUMMARY_BARS.md), Stadion's summary_bars.cpp: a column of
// cards on each side of the game's picture during a battle, the left trainer's party on the left and the right one's
// on the right. They are drawn by ImGui in the window's room beside the picture, never over it: a 4:3 picture in a
// wider window, or a 16:9 picture on an ultrawide screen. When the window has no such room there are no bars; the
// game's own picture and HUD are never moved or covered.
//
// The battle code (battle_cards.c) publishes what the cards show each frame; this file only draws it. Each card: the
// name and level, an HP bar (the numbers for the player's own side only) with a status dot, one row per move (its
// type's colour; "-" while not revealed) and the Speed or its estimated range. Its picture is its own animated copy of
// the Pokémon's 3D model (card_models.c draws them into one off-screen picture per side, which this file creates).
#include "enhancements.h"
#include "overlay_draw.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <libultraship/libultraship.h>
#include <ship/window/gui/Gui.h>
#include <ship/window/gui/GuiWindow.h>
#include <fast/Fast3dWindow.h>
#include <fast/interpreter.h>

#include <algorithm>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

// The game's HP bar colour rule (641E0.c), the one the battle HUD's bars use (func_8413F988): 0 green, 1 yellow, 2 red,
// 3 for 0 HP. Its thresholds (fill of 48 >= 24 green, >= 10 yellow) differ from the Game Boy's that hippodrome-utils'
// hu_hp_band_of follows (>= 27), so near half HP the cards would show yellow over a green HUD bar.
extern "C" int32_t func_80064590(uint16_t hp, uint16_t maxHp);

namespace Port {
std::shared_ptr<Fast::Fast3dWindow> GetWindow(); // Engine.cpp
} // namespace Port

namespace {

// the cards' model pictures (card_models.c draws into them): created on the render thread, read by the game thread.
// One picture per side, a row of cells each.
std::atomic<int> gCardFb[2] = { 0, 0 };
ImTextureID gCardTexture[2] = { 0, 0 };

void EnsureCardPictures() {
    auto window = Port::GetWindow();
    auto interp = window ? window->GetInterpreterWeak().lock() : nullptr;
    if (!interp) return;
    for (int s = 0; s < 2; s++) {
        if (gCardFb[s].load() <= 0) {
            // fixed size, no widescreen adjustment: the game's coordinates are the picture's pixels
            const int fb = gfx_create_framebuffer(PORT_ENH_CARD_ATLAS_W, PORT_ENH_CARD_CELL, PORT_ENH_CARD_ATLAS_W,
                                                  PORT_ENH_CARD_CELL, 0, false);
            if (fb > 0) gCardFb[s].store(fb);
        }
        if (gCardFb[s].load() > 0) {
            gCardTexture[s] = (ImTextureID)interp->GetCurrentRenderingAPI()->GetFramebufferTextureId(gCardFb[s].load());
        }
    }
}

using PortOverlay::Rgba;
using PortOverlay::Text;

// the cards need at least this much room beside the picture (a fraction of the window's height): a 4:3 picture in
// a 16:9 window leaves 0.22, a 16:9 picture in a 21:9 window 0.29, a 4:3 picture in a 16:10 window only 0.13 (no bars)
constexpr float kMinSide = 0.18f;

void DrawMoveName(ImDrawList* dl, ImFont* font, float x, float y, float row, float width, const char* name,
                  ImU32 color) {
    if (name == nullptr || *name == '\0' || width <= 0) return;
    const float size = row * 0.86f;
    const float textWidth = font->CalcTextSizeA(size, FLT_MAX, 0, name).x;
    const float overflow = textWidth - width;
    float offset = 0;
    float drawSize = size;
    float spaceTrim = 0;

    if (overflow > width * 0.10f) {
        // Pause at each end so both the start and the end of the name can be read.
        const double hold = 0.75;
        const double travel = overflow / (size * 2.0);
        const double leg = hold + travel;
        const double phase = std::fmod(ImGui::GetTime(), 2 * leg);
        const double progress = std::clamp((std::fmod(phase, leg) - hold) / travel, 0.0, 1.0);
        offset = overflow * (float)(phase < leg ? progress : 1.0 - progress);
    } else if (overflow > 0) {
        const auto spaces = std::count(name, name + std::char_traits<char>::length(name), ' ');
        const float spaceWidth = font->CalcTextSizeA(size, FLT_MAX, 0, " ").x;
        // Prefer slightly tighter word spacing to changing the text size. Unspaced names
        // can still fit small overflows with a size adjustment of less than ten percent.
        if (spaces > 0 && overflow <= spaces * spaceWidth * 0.5f) {
            spaceTrim = overflow / spaces;
        } else {
            drawSize *= width / textWidth;
        }
    }

    const float textY = y + (row - drawSize) / 2;
    dl->PushClipRect(ImVec2(x, y), ImVec2(x + width, y + row), true);
    if (spaceTrim > 0) {
        float wordX = x;
        const float advance = font->CalcTextSizeA(size, FLT_MAX, 0, " ").x - spaceTrim;
        for (const char* word = name; *word;) {
            const char* end = word;
            while (*end && *end != ' ') ++end; // ASCII space never splits a UTF-8 codepoint.
            dl->AddText(font, size, ImVec2(wordX, textY), color, word, end);
            wordX += font->CalcTextSizeA(size, FLT_MAX, 0, word, end).x;
            word = *end ? end + 1 : end;
            if (*end) wordX += advance;
        }
    } else {
        dl->AddText(font, drawSize, ImVec2(x - offset, textY), color, name);
    }
    dl->PopClipRect();
}

void DrawCard(ImDrawList* dl, ImFont* f, const PortEnhBattleView& v, int s, int i, ImVec2 p0, ImVec2 p1) {
    const hu_card& c = v.sides[s].cards[i];
    const hu_card_state state = hu_card_get_state(&c);
    const bool own = (s == v.viewer);
    const float w = p1.x - p0.x, h = p1.y - p0.y;
    const float pad = std::max(2.0f, h * 0.06f);
    const bool active = (c.flags & HU_CARD_F_ACTIVE) != 0;
    const int alpha = (state == HU_CARD_NOT_PICKED || state == HU_CARD_FAINTED) ? 150 : 255;

    dl->AddRectFilled(p0, p1, active ? Rgba(0x28, 0x34, 0x58, 0xF0) : Rgba(0x14, 0x18, 0x28, 0xE8), h * 0.12f);
    if (active) dl->AddRect(p0, p1, Rgba(0xF8, 0xD8, 0x30, 0xFF), h * 0.12f, 0, std::max(1.0f, h * 0.025f));

    // the picture, on the card's outer side (the left trainer's on the left, the right trainer's on the right), the
    // text column beside it
    const bool right = (s == 1);
    const float m = std::min(h - 2 * pad, w * 0.34f);
    const ImVec2 m0(right ? p1.x - pad - m : p0.x + pad, p0.y + (h - m) / 2), m1(m0.x + m, m0.y + m);
    dl->AddRectFilled(m0, m1, Rgba(0x30, 0x3C, 0x60, 0xFF), m * 0.18f);
    if (v.modelReady[s][i] && gCardTexture[s]) {
        // the right trainer's cards show their models mirrored, so they face the left trainer's
        const float cu = 1.0f / HU_SIDE_MAX, u0 = i * cu, u1 = (i + 1) * cu;
        const ImVec2 uv0(right ? u1 : u0, 0.0f), uv1(right ? u0 : u1, 1.0f);
        dl->AddImageRounded(gCardTexture[s], m0, m1, uv0, uv1, IM_COL32_WHITE, m * 0.18f);
    } else {
        char dex[8];
        snprintf(dex, sizeof dex, "%u", v.species[s][i]);
        const float ds = m * 0.32f;
        const ImVec2 d = f->CalcTextSizeA(ds, FLT_MAX, 0, dex);
        dl->AddText(f, ds, ImVec2((m0.x + m1.x - d.x) / 2, (m0.y + m1.y - d.y) / 2), Rgba(0xFF, 0xFF, 0xFF, 0xB0), dex);
    }
    if (c.flags & HU_CARD_F_SUBSTITUTE) {
        dl->AddRect(m0, m1, Rgba(0xFF, 0xFF, 0xFF, 0xC0), m * 0.18f, 0, std::max(1.0f, m * 0.05f));
    }

    // The text column: name, HP, one move per row, then Speed.
    const float x = right ? p0.x + pad : m1.x + pad, tw = (right ? m0.x : p1.x) - pad - x;
    const float row = (h - 2 * pad) / (HU_CARD_MOVES + 3), ts = row * 0.86f;
    float y = p0.y + pad;
    const ImU32 white = Rgba(0xFF, 0xFF, 0xFF, alpha);
    {
        char lv[8];
        snprintf(lv, sizeof lv, "L%u", c.level);
        const float lw = f->CalcTextSizeA(ts * 0.8f, FLT_MAX, 0, lv).x;
        // the gender mark after the name: the game's own ♂ / ♀ glyph (font 0x10's 24-row cell, the symbol on the rows
        // of the font's capitals), centred on the name's capitals and a little taller, so its strokes stay readable
        const PortOverlay::GameGlyph* mark = nullptr;
        if (v.gender[s][i] == 1 || v.gender[s][i] == 2) {
            mark = PortOverlay::GetGameGlyph(v.gender[s][i] == 1 ? PORT_GLYPH_MALE : PORT_GLYPH_FEMALE);
        }
        const float gh = ts * 1.1f, gw = mark != nullptr ? gh * mark->width : 0.0f, gap = ts * 0.2f;
        const float nameRoom = tw - lw - pad - (mark != nullptr ? gw + gap : 0.0f);
        Text(dl, f, x, y, ts, nameRoom, v.names[s][i], white);
        if (mark != nullptr) {
            const float nw = std::min(f->CalcTextSizeA(ts, FLT_MAX, 0, v.names[s][i]).x, nameRoom);
            const ImVec2 g0(x + nw + gap, y + ts * 0.42f - gh / 2);
            dl->AddImage(mark->texture, g0, ImVec2(g0.x + gw, g0.y + gh), ImVec2(0, 0), ImVec2(1, 1), white);
        }
        dl->AddText(f, ts * 0.8f, ImVec2(x + tw - lw, y + ts * 0.15f), Rgba(0xD0, 0xD0, 0xD0, alpha), lv);
    }
    y += row;
    // HP: the bar in the HUD bar's colour (the game's own rule); the numbers only for the side whose HP the player
    // may know
    {
        const float bh = row * 0.42f;
        char hp[16];
        snprintf(hp, sizeof hp, "%u/%u", c.hp, c.max_hp);
        const float hs = ts * 0.75f;
        const float hw = f->CalcTextSizeA(hs, FLT_MAX, 0, hp).x;
        const float bw = own ? std::max(tw * 0.3f, tw - hw - bh * 2.2f) : tw - bh * 2.2f;
        const ImVec2 b0(x, y + (row - bh) / 2), b1(x + bw, b0.y + bh);
        dl->AddRectFilled(b0, b1, Rgba(0x30, 0x30, 0x30, alpha), bh / 2);
        const int fill = hu_hp_fill(c.hp, c.max_hp, 480);
        if (fill > 0) {
            static const ImU32 bands[3] = { IM_COL32(0x48, 0xD8, 0x60, 0xFF), IM_COL32(0xF8, 0xD0, 0x30, 0xFF),
                                            IM_COL32(0xF0, 0x48, 0x38, 0xFF) };
            const int32_t band = std::clamp<int32_t>(func_80064590(c.hp, c.max_hp), 0, 2);
            dl->AddRectFilled(b0, ImVec2(b0.x + bw * fill / 480.0f, b1.y), bands[band], bh / 2);
        }
        if (c.status != HU_STATUS_NONE) { // the status colour as a dot after the bar
            const hu_rgb sc = hu_status_color((hu_status)c.status);
            dl->AddCircleFilled(ImVec2(b1.x + bh * 0.9f, (b0.y + b1.y) / 2), bh * 0.6f, Rgba(sc.r, sc.g, sc.b, 0xFF));
        }
        if (own) Text(dl, f, x + tw - hw, y + (row - hs) / 2, hs, hw + 1, hp, white);
    }
    y += row;
    for (int k = 0; k < HU_CARD_MOVES; k++) {
        const float moveY = y + k * row;
        if (hu_card_move_visible(&c, k)) {
            if (c.moves[k] == 0) continue; // an empty slot
            const hu_rgb tc = hu_type_text_color((hu_type)v.moveTypes[s][i][k]);
            DrawMoveName(dl, f, x, moveY, row, tw, v.moves[s][i][k], Rgba(tc.r, tc.g, tc.b, alpha));
        } else if (c.moves[k] != 0 || !own) {
            DrawMoveName(dl, f, x, moveY, row, tw, "-", Rgba(0xFF, 0xFF, 0xFF, 0x70));
        }
    }
    y += HU_CARD_MOVES * row;
    {
        const hu_speed_range r = v.speed[s][i];
        char sp[64];
        const char* label = Port_PortString("PORT_SUMMARY_SPEED");
        if (r.min == r.max) snprintf(sp, sizeof sp, "%s %u", label, r.min);
        else snprintf(sp, sizeof sp, "%s %u-%u", label, r.min, r.max);
        const float ss = ts * 0.85f;
        Text(dl, f, x, y, ss, tw, sp, Rgba(0x90, 0xD8, 0xFF, alpha));
        // the held item once known, after the Speed at the right end of the line: down to 80% of the line's size to
        // fit the room left, and scrolling like a move name past that
        if (v.items[s][i][0] != '\0') {
            const ImU32 ic = Rgba(0xF8, 0xD8, 0x78, alpha);
            const float spw = f->CalcTextSizeA(ss, FLT_MAX, 0, sp).x + ss * 0.6f;
            const float room = tw - spw;
            const float nameW = f->CalcTextSizeA(ss, FLT_MAX, 0, v.items[s][i]).x;
            const float fit = (nameW > 0) ? std::min(1.0f, room / nameW) : 1.0f;
            if (fit >= 0.8f) {
                const float is = ss * fit;
                dl->AddText(f, is, ImVec2(x + tw - nameW * fit, y + (ss - is) * 0.8f), ic, v.items[s][i]);
            } else if (room > 0) {
                const float is = ss * 0.8f, irow = is / 0.86f; // (DrawMoveName's text is 0.86 of its row)
                DrawMoveName(dl, f, x + spw, y + (ss - is) * 0.8f - (irow - is) / 2, irow, room, v.items[s][i], ic);
            }
        }
    }
}

class SummaryBarsWindow : public Ship::GuiWindow {
  public:
    SummaryBarsWindow() : GuiWindow("gEnhancements.SummaryBarsOverlay", "Summary bars") {
    }
    void Draw() override {
        if (!Port_Enh_SummaryBarsEnabled()) return;
        EnsureCardPictures();
        PortEnhBattleView v;
        if (!Port_Enh_LatestBattle(&v)) return;
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        const float W = vp->Size.x, H = vp->Size.y;
        if (W <= 0 || H <= 0) return;
        // (the battle order screen is a 2D screen: it stays 4:3 in widescreen too)
        const bool wide = Port::AspectSetting() == 1 && !v.orderSelect;
        const float picW = std::min(W, H * (wide ? 16.0f / 9.0f : 4.0f / 3.0f));
        const float side = (W - picW) / 2;
        if (side < kMinSide * H) return; // no room beside the picture: no bars

        // a window of its own, kept just above libultraship's game view ("Main Game") and under every other window
        ImGui::SetNextWindowPos(vp->Pos);
        ImGui::SetNextWindowSize(vp->Size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
        ImGui::Begin("##summarybars", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoBackground |
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav |
                         ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::PopStyleVar(2);
        // (the game view is docked in "Main - Deck", which is what sits in the display order and holds the menu bar:
        // the cards stay under that bar)
        ImGui::BringWindowToDisplayBack(ImGui::GetCurrentWindow());
        float top = vp->Pos.y;
        if (ImGuiWindow* game = ImGui::FindWindowByName("Main Game")) {
            ImGuiWindow* deck = game->RootWindowDockTree ? game->RootWindowDockTree : game;
            ImGui::BringWindowToDisplayBack(deck);
            if (deck->Flags & ImGuiWindowFlags_MenuBar) top = std::max(top, deck->MenuBarRect().Max.y);
        }
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->PushClipRect(ImVec2(vp->Pos.x, top), ImVec2(vp->Pos.x + W, vp->Pos.y + H), false);
        const float margin = H * 0.012f, gap = H * 0.008f;
        const float cw = std::min(side - 2 * margin, H * 0.34f);
        const float ch = (H - 2 * margin - (HU_SIDE_MAX - 1) * gap) / HU_SIDE_MAX;
        // (the smallest text with a '-' in it: the Speed line, DrawCard's ts * 0.85)
        ImFont* f = Port::CardFont(ch / (HU_CARD_MOVES + 3) * 0.86f * 0.85f);
        if (f == nullptr) f = ImGui::GetFont();
        for (int s = 0; s < 2; s++) {
            const hu_side& sd = v.sides[s];
            // each column sits in the middle of its band beside the picture
            const float x0 = vp->Pos.x + (s == 0 ? (side - cw) / 2 : W - side + (side - cw) / 2);
            for (int i = 0; i < sd.count && i < HU_SIDE_MAX; i++) {
                const float y0 = vp->Pos.y + margin + i * (ch + gap);
                DrawCard(dl, f, v, s, i, ImVec2(x0, y0), ImVec2(x0 + cw, y0 + ch));
            }
        }
        dl->PopClipRect();
        ImGui::End();
    }

  protected:
    void DrawElement() override {
    }
    void UpdateElement() override {
    }
};

} // namespace

extern "C" int Port_Enh_CardModelFramebuffer(int side) {
    return (side == 0 || side == 1) ? gCardFb[side].load() : 0;
}

extern "C" void Port_Enh_InstallOverlay(void* gui) {
    static bool added = false;
    if (added || gui == nullptr) return;
    added = true;
    auto w = std::make_shared<SummaryBarsWindow>();
    static_cast<Ship::Gui*>(gui)->AddGuiWindow(w);
    w->Show();
    PortOverlay::InstallMemoryScreen(gui);
    PortOverlay::InstallSeedEntry(gui);
}
