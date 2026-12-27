// Combo button (hippodrome-utils docs/specs/COMBO_BUTTON.md). Map: holding LZ in the battle's move and Pokémon menus
// makes the face buttons the C buttons and Z R; with more than three Pokémon, where B and A pick party members too, L is
// B, R is A and Start is L. Guard: in a battle the C buttons work only while LZ is held. With either, LZ is never a
// second Z in a battle. The input side is hippodrome/combo_button.h's hu_combo_update, on every controller read
// (os_devices.cpp, osContGetReadData). Here the battle says which menu each controller is in, and the menus' button
// icons show the buttons that press them while Map's combo is on.
#include "global.h"
#include "variables.h"
#include "44E70.h"
#include "fragments/battle_engine/fragment79.h"

#include "DiaulosPort.h"
#include "enhancements/combo_button.h"
#include "enhancements/enhancements.h"
#include "enhancements/order_queue.h"

#include <hippodrome/combo_button.h>

#define PHASE_COMMAND 1 // sBattlePhase: the sides pick their actions

// The HUD panel kinds whose icons are pick buttons: the move list (9), one move (10), the party of three (11) or more
// (12) and one party member (13)
#define PANEL_MOVES 9
#define PANEL_MOVE 10
#define PANEL_MEMBER 13

// The controller's buttons in texture file 0x1E, by the icon number BattleUi_DrawControllerButtonIcon takes
static const u16 kIconButton[6] = { HU_N64_A, HU_N64_B, HU_N64_CDOWN, HU_N64_CLEFT, HU_N64_CRIGHT, HU_N64_CUP };

static s32 sIconPad = -1; // the controller that uses the panel being drawn, -1: none
static s32 sIconWide;     // and whether its party menu uses A and B

static s32 IsTagTeam(s32 side) {
    return sBattleTeams[side]->trainerType == 2;
}

static s32 IsWide(s32 side) { // BattleSelection_HandleRosterInput's choice of menu
    return !IsTagTeam(side) && sBattleTeams[side]->pickedCount >= 4;
}

// The sides whose menus a player works (BattleSelection_UpdateAllSides).
static s32 IsPlayers(s32 side) {
    return sBattleTeams[side] != NULL && !(sBattleComControlEnabled[side] && sBattleTeams[side]->comProfileId != 0);
}

static s32 PadOf(s32 side, s32 trainer) {
    const BattleSideSelectionState* state = &sSideSelectionStates[side];
    return trainer ? state->controllerPort1 : state->controllerPort0;
}

void Port_ComboBattleFrame(void) {
    s32 i, s;

    if (Port_Enh_ComboMode() == HU_COMBO_OFF || sBattleDemoMode[0] != 0 || ((u8*)sBattleContext)[0x9C2] == 2) {
        return; // off, the title's demo battle, or a replay
    }
    for (i = 0; i < 4; i++) {
        Port_ComboContext(i, HU_COMBO_CTX_BATTLE);
    }
    for (s = 0; s < 2; s++) {
        s32 queue = Port_OrderQueueMenu(s);
        s32 phase = sSideSelectionStates[s].menuPhase;
        s32 moves, party;

        if (!IsPlayers(s)) {
            continue;
        }
        if (sBattlePhase == PHASE_COMMAND) {
            moves = phase >= 2 && phase <= 4; // the menu, all its rows (R held), one row (D-pad held)
            party = phase >= 5 && phase <= 7;
        } else {
            moves = queue == PORT_QUEUE_MENU_MOVES;
            party = queue == PORT_QUEUE_MENU_PARTY;
        }
        if (moves) {
            Port_ComboContext(PadOf(s, sSideSelectionStates[s].activeTrainer),
                              queue ? HU_COMBO_CTX_QUEUE_PICK : HU_COMBO_CTX_PICK);
        } else if (party) {
            s32 context = IsWide(s) ? (queue ? HU_COMBO_CTX_QUEUE_PICK_WIDE : HU_COMBO_CTX_PICK_WIDE)
                                    : (queue ? HU_COMBO_CTX_QUEUE_PICK : HU_COMBO_CTX_PICK);
            Port_ComboContext(PadOf(s, 0), context);
            if (IsTagTeam(s)) {
                Port_ComboContext(PadOf(s, 1), context); // both trainers pick from it
            }
        }
    }
}

void Port_ComboIconPanel(const struct BattlePanel* panel) {
    s32 side = panel->unk_01 & 1;
    s32 trainer = 0;

    sIconPad = -1;
    if (panel->kind < PANEL_MOVES || panel->kind > PANEL_MEMBER || Port_Enh_ComboMode() != HU_COMBO_MAP ||
        sBattleTeams[side] == NULL || !IsPlayers(side)) {
        return;
    }
    if (panel->kind <= PANEL_MOVE) {
        trainer = sSideSelectionStates[side].activeTrainer;
    } else if (IsTagTeam(side)) { // each trainer's own half (BattleSelection_HandleCoopRosterInput)
        trainer = panel->unk_02 != BattleHud_GetDetailPartnerSlot((u8)side);
    }
    if (Port_ComboActive(PadOf(side, trainer))) {
        sIconPad = PadOf(side, trainer);
        sIconWide = panel->kind > PANEL_MOVE && IsWide(side);
    }
}

// The game's icons are 16 x 16: a button 14 across, with its shadow at the right and bottom. A glyph is drawn 16 x 14
// (a disc 14 across, a shoulder button's bar 16 x 10), from a texture twice that size.
#define ICON_W 16
#define ICON_H 14
#define GLYPH_W (2 * ICON_W)
#define GLYPH_H (2 * ICON_H)
static u8 sGlyphTexture[HU_GLYPH_COUNT][GLYPH_W * GLYPH_H * 4];
static u8 sGlyphReady[HU_GLYPH_COUNT];

s32 Port_ComboDrawIcon(s16 x, s16 y, u16 icon) {
    const u8* rgb;
    hu_glyph glyph;

    if (sIconPad < 0 || icon >= sizeof(kIconButton) / sizeof(kIconButton[0])) {
        return 0;
    }
    glyph = hu_combo_glyph_for((hu_glyph_style)Port_Enh_ComboGlyphs(), kIconButton[icon], sIconWide != 0);
    if (glyph == HU_GLYPH_NONE) {
        return 0;
    }
    if (!sGlyphReady[glyph]) {
        hu_combo_glyph_render(glyph, GLYPH_W, GLYPH_H, sGlyphTexture[glyph]);
        sGlyphReady[glyph] = 1;
    }
    BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF); // the glyph has its own colours (and fades with the queue's window)
    gDPLoadTextureBlock(D_800D0510++, sGlyphTexture[glyph], G_IM_FMT_RGBA, G_IM_SIZ_32b, GLYPH_W, GLYPH_H, 0,
                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                        G_TX_NOLOD);
    if (!hu_glyph_is_shoulder(glyph)) {
        x -= (ICON_W - ICON_H) / 2; // the disc is in the middle of the texture: put it where the game's button is
    }
    GfxRect_DrawTextured(x, y, ICON_W, ICON_H, 0, 0, 0x800, 0x800, 0);
    // back to the icons' colour: the panels set it once for several
    rgb = icon == 0 ? sAButtonHighlightRgb : icon == 1 ? D_84186F6C : sCButtonIconRgb;
    BattleUi_SetPrimColor(rgb[0], rgb[1], rgb[2], 0xFF);
    return 1;
}
