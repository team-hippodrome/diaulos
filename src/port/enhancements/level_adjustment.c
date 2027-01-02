// Level adjustment (hippodrome-utils docs/specs/LEVEL_ADJUSTMENT.md; off by default): on the team entry screen's
// Pokémon list, a cartridge's Pokémon whose level is outside the rules' range is leveled to fit (in Stadium 2 the
// Little Cup's Lv. 5, the Poké Cup's Lv. 50 to 55 with three adding up to 155 at most, and custom rules). Up goes to the
// rules' lowest level; down to their highest one, or with a total to the level every Pokémon brought can have (51 for
// the Poké Cup). hu_la_adjust refuses to go below the lowest level the species can be obtained at, or while the Pokémon
// knows a move it can't have at the new level (from level-up, breeding, TMs and the move tutor of any Gen 1 or 2 game).
// The game leaves Pokémon outside the levels out of the list; a refused one is listed grayed out instead, and a panel
// says why.
//
// Only the list's copy of the Pokémon changes: its level, its experience (the level's first point, since the game works
// the level out from it again, e.g. for a registered team) and its stats, from the same DVs and Stat Exp. The
// cartridge's save is never written.
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "71E10.h"
#include "47580.h"
#include "615D0.h"
#include "728D0.h"
#include "fragments/menu_widget_library/fragment11.h"

#include "language_rom.h"
#include "enhancements/enhancements.h"

#include <hippodrome/level_adjustment.h>

#define SPECIES_MAX 251

#define TEXT_SPECIES_NAMES 0 // Text_GetString table: entry species - 1
#define TEXT_MOVE_NAMES 6    // entry move - 1

// The party record (0x58 bytes; 615D0.c)
#define MON_SPECIES 0x00
#define MON_MOVES 0x02
#define MON_EXP 0x08
#define MON_LEVEL 0x1D
#define MON_MAX_HP 0x28

static hu_la_result Adjust(const BattleRules* rules, const u8* mon, s32 level) {
    hu_la_rules la;

    memset(&la, 0, sizeof la);
    la.min_level = rules->minLevel;
    la.max_level = rules->maxLevel;
    la.level_cap = rules->levelSumLimit;
    la.brought = (rules->unk_40 >> 31) != 0 ? 6 : 3; // (bit 31: all six battle, and their levels are added up)
    la.jp_blue = true;                              // Japanese cartridges work, so the Japanese Blue's trades count
    return hu_la_adjust(&la, mon[MON_SPECIES], level, &mon[MON_MOVES]);
}

// Whether the list shows a Pokémon the rules refuse: they allow its species, so only its level is in the way.
s32 Port_LevelAdjust_Lists(BattleRules* rules, const u8* mon) {
    const s32 species = mon[MON_SPECIES];

    return Port_Enh_LevelAdjustmentEnabled() && rules != NULL && species >= 1 && species <= SPECIES_MAX &&
           BitArray_Test(rules->allowed, species - 1) != 0;
}

// Levels the list's copy of a Pokémon to fit the rules, if it can be. Returns the level it had.
s32 Port_LevelAdjust_Fit(BattleRules* rules, u8* mon) {
    const s32 from = mon[MON_LEVEL];
    hu_la_result r;

    if (!Port_LevelAdjust_Lists(rules, mon)) {
        return from;
    }
    r = Adjust(rules, mon, from);
    if (r.status == HU_LA_UP || r.status == HU_LA_DOWN) {
        *(s32*)&mon[MON_EXP] = Pokemon_ExpForLevel(mon[MON_SPECIES], r.level);
        Pokemon_RecalcStats(mon); // the level from the experience, then the stats
    }
    if (Port_Enh_Log() && r.status != HU_LA_UNCHANGED) {
        fprintf(stderr, "[enh] level: species %d Lv. %d -> status %d Lv. %d (now Lv. %d, HP %d; blocked by %d: %d@%d %d@%d)\n",
                mon[MON_SPECIES], from, r.status, r.level, mon[MON_LEVEL], *(u16*)&mon[MON_MAX_HP], r.blocking_count,
                r.blocking[0], r.blocking_level[0], r.blocking[1], r.blocking_level[1]);
    }
    return from;
}

// ---- the panel for the Pokémon under the list's cursor, in the text's language and the game's font ----

// Over the cup's title at the top of the screen (640 x 480): nearer the list it would hide the team's second row.
#define PANEL_X 32
#define PANEL_W 576
#define PANEL_BOTTOM 74
#define PANEL_PAD 11
#define PANEL_FONT 4 // as the list's own names (func_81308078)
#define PANEL_LINE 18
#define PANEL_MAX_LINES 3

static char sPanel[768]; // wrapped; "" for none
static s32 sPanelLines;
static s32 sPanelRefused;

static void MoveList(const hu_la_result* r, char* out, size_t size) {
    size_t len = 0;
    s32 i;

    out[0] = '\0';
    for (i = 0; i < r->blocking_count && len < size; i++) {
        len += snprintf(out + len, size - len, "%s", i > 0 ? ", " : "");
        if (len < size) {
            len += snprintf(out + len, size - len, Port_GameTextString("PORT_LEVEL_ADJUST_MOVE"),
                            (const char*)Text_GetString(TEXT_MOVE_NAMES, r->blocking[i] - 1), r->blocking_level[i]);
        }
    }
}

static void PanelText(const BattleRules* rules, const u8* mon, s32 from, char* out, size_t size) {
    const char* name = Text_GetString(TEXT_SPECIES_NAMES, mon[MON_SPECIES] - 1);
    const hu_la_result r = Adjust(rules, mon, from);
    char moves[384];

    sPanelRefused = r.status == HU_LA_BLOCKED_MIN || r.status == HU_LA_BLOCKED_MOVES;
    switch (r.status) {
        case HU_LA_UP:
        case HU_LA_DOWN:
            snprintf(out, size, Port_GameTextString("PORT_LEVEL_ADJUST_CHANGED"), name, from, r.level);
            break;
        case HU_LA_BLOCKED_MIN:
            snprintf(out, size, Port_GameTextString("PORT_LEVEL_ADJUST_MIN"), name, r.level);
            break;
        case HU_LA_BLOCKED_MOVES:
            MoveList(&r, moves, sizeof moves);
            snprintf(out, size, Port_GameTextString("PORT_LEVEL_ADJUST_MOVES"), name, r.level, moves);
            break;
        default:
            break;
    }
}

// Each frame of the team entry screen, after its other widgets are registered in `tree`: `mon` is the Pokémon under
// the list's cursor and `from` the level it has on the cartridge (NULL when the cursor is on none).
void Port_LevelAdjust_PanelUpdate(void* tree, BattleRules* rules, const u8* mon, s32 from) {
    char text[sizeof sPanel];
    char wrapped[sizeof sPanel];
    const char* shown;
    const char* c;
    s32 height;
    s32 changed;

    text[0] = '\0';
    if (mon != NULL && Port_LevelAdjust_Lists(rules, mon)) {
        PanelText(rules, mon, from, text, sizeof text);
    }
    if (text[0] == '\0') {
        sPanel[0] = '\0';
        return;
    }
    Font_SetActive(PANEL_FONT, 1);
    shown = Port_TextWrap(text, wrapped, sizeof wrapped, PANEL_W - 2 * PANEL_PAD - 4, PANEL_MAX_LINES);
    changed = strcmp(shown, sPanel) != 0;
    if (changed) {
        snprintf(sPanel, sizeof sPanel, "%s", shown);
        sPanelLines = 1;
        for (c = sPanel; *c != '\0'; c++) {
            sPanelLines += *c == '\n';
        }
    }
    height = sPanelLines * PANEL_LINE + 2 * PANEL_PAD;
    func_81600A34(tree, sPanel, changed, PANEL_X, PANEL_BOTTOM - height, PANEL_W, height);
}

void Port_LevelAdjust_PanelDraw(void* tree) {
    const s32 height = sPanelLines * PANEL_LINE + 2 * PANEL_PAD;

    if (sPanel[0] == '\0' || func_81600DA8(tree, sPanel) == 0) {
        return;
    }
    func_816048E0(PANEL_X, PANEL_BOTTOM - height, PANEL_W, height, 0.0f);
    Font_ResetDrawState();
    Font_SetActive(PANEL_FONT, 1);
    Font_SetLineHeight(PANEL_LINE);
    if (sPanelRefused) {
        Font_SetEnvColor(0xFF, 0xD0, 0x60, 0xFF);
    } else {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    }
    Font_Printf(PANEL_X + PANEL_PAD, PANEL_BOTTOM - height + PANEL_PAD, "%s", sPanel);
    Font_EndDraw();
}
