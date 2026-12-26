// Move Debug: a row the port adds to the debug menu (debug_menu_extras.c). Pick a Pokémon and a move; both sides of
// a battle then field that Pokémon knowing only that move, so each turn shows the move from both ends: the Pokémon
// using it, then the same Pokémon taking it (its hit reaction).
//
// The battle is the Academy's first classroom battle (Battle Debug's player, debug_battle.c: no team entry, both
// teams come from battle prep's table, whose two rows Port_MoveDebug_WriteTeam rewrites). While it runs
// (Port_MoveDebug_Active) the battle cheats' hooks (enhancements/cheats_battle.c) work for both sides: every move hits,
// nobody loses HP or PP, and status (sleep, freeze, confusion...) is cured before each action, so the battle goes on
// until L + R are held together (the battle fades out as the title's demo battle does on START), then the picker
// comes back with the same Pokémon and move.
//
// Controls: Up/Down the Pokémon or the move, Left/Right -1/+1, C-Left/C-Right -10/+10, A battle, B back.
// Test route: PORT_BOOT_SCENE=debug:18 opens it (tools/screen_diff/routes/move_debug.route).
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "main_pool.h"
#include "controller.h"

#include "DiaulosPort.h"

#define TEXT_SPECIES_NAMES 0 // Text_GetString table: entry species - 1
#define TEXT_MOVE_NAMES 6    // entry move - 1
#define SPECIES_COUNT 251
#define MOVE_COUNT 251
#define ROW_SIZE 0x98      // battle-prep row: class + 1, name + 1, COM AI profile, text group, count, -, -, -, mons
#define ROW_COUNT 4
#define ROW_MONS 8
#define MON_SIZE 24        // packed: level, species, held item, -, four moves, PP Ups, happiness, Stat Exp, DVs
#define MON_SPECIES 1
#define MON_ITEM 2
#define MON_MOVES 4
#define MON_PP_UPS 8

extern void Gfx_InitDisplayListBuffers(s32, s32);
extern void Gfx_FreeDisplayListBuffers(void);
extern u8* Font_Init(s32 flags, s32 side);
extern void func_80047610(void);
extern void func_8004C398(void);
extern s32 func_8004C4B0(s32 table);
extern void StageContext_Deactivate(void);
extern void BgStage_AdvanceFrame(void);
extern void StageLoader_RunFrames(s32 frames);
extern void BgStage_DrawFrame(void);
extern void StageFade_StartFromOpaque(s32);
extern void StageFade_StartFromTransparent(s32);
extern u8 StageContext_GetFadeMode(void);
extern void Game_ReadInputs(void);
extern void Audio_PlayCue(u32 sound);
extern void Audio_FadeOutAllForStage(s32 frames);
extern void Font_EnableTwoCycleTexturing(void);
extern void Font_DisableTwoCycleTexturing(void);
extern void Font_DrawAlignedText(s32 x, s32 y, s32 mode, const char* text);
extern void Font_SetActive(s32 a0, s32 a1);
extern void Font_SetEnvColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_SetPrimColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);

static s32 sSpecies = 25; // PIKACHU
static s32 sMove = 85;    // THUNDERBOLT
static s32 sField;        // 0 the Pokémon, 1 the move

// Both rows of the battle's table (the student's and the opponent's): every Pokémon of the row becomes the picked
// one, holding nothing and knowing only the picked move. Level, happiness, Stat Exp and DVs stay the row's.
void Port_MoveDebug_WriteTeam(u8* row) {
    s32 i, count = row[ROW_COUNT];

    for (i = 0; i < count && i < 6; i++) {
        u8* m = row + ROW_MONS + i * MON_SIZE;
        m[MON_SPECIES] = sSpecies;
        m[MON_ITEM] = 0;
        m[MON_MOVES] = sMove;
        m[MON_MOVES + 1] = m[MON_MOVES + 2] = m[MON_MOVES + 3] = 0;
        m[MON_PP_UPS] = 0;
    }
    fprintf(stderr, "[move-debug] species %d move %d (%d Pokémon)\n", sSpecies, sMove, count);
}

// The battle's UI frame (fragment79): L + R held together, one of them pressed now, ends Move Debug's battle.
s32 Port_MoveDebug_WantsExit(void) {
    ControllerState* pad = D_80087200;

    if (!Port_MoveDebug_Active()) {
        return 0;
    }
    return (pad->buttonsHeld & (L_TRIG | R_TRIG)) == (L_TRIG | R_TRIG) &&
           (pad->buttonsPressed & (L_TRIG | R_TRIG)) != 0;
}

// ---- the picker ----

static const char* Text(s32 file, s32 entry) {
    const char* t = entry >= 0 ? Text_GetString(file, entry) : NULL;
    return t != NULL ? t : "";
}

static void FillRect(s32 x, s32 y, s32 w, s32 h, u16 rgba5551) {
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_FILL);
    gDPSetRenderMode(D_800D0510++, G_RM_NOOP, G_RM_NOOP2);
    gDPSetFillColor(D_800D0510++, ((u32)rgba5551 << 16) | rgba5551);
    gDPFillRectangle(D_800D0510++, x, y, x + w - 1, y + h - 1);
    gDPPipeSync(D_800D0510++);
}

#define RGBA5551(r, g, b) (u16)((((r) >> 3) << 11) | (((g) >> 3) << 6) | (((b) >> 3) << 1) | 1)

static void DrawField(s32 field, s32 y, const char* label, s32 number, const char* name) {
    char buf[16];

    if (sField == field) {
        Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
    } else {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    }
    Font_DrawAlignedText(80, y, 0, label);
    snprintf(buf, sizeof buf, "%03d", number);
    Font_DrawAlignedText(260, y, 0, buf);
    Font_DrawAlignedText(330, y, 0, name);
}

static void Draw(void) {
    BgStage_DrawFrame();
    FillRect(0, 0, 640, 480, RGBA5551(16, 24, 64));
    FillRect(64, 156 + sField * 60, 512, 34, RGBA5551(48, 72, 144));

    Font_ResetDrawState();
    Font_SetActive(16, 0);
    Font_EnableTwoCycleTexturing();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_SetPrimColor(0, 0, 0xFF, 0xFF);
    Font_DrawAlignedText(320, 30, 1, "Move Debug");
    Font_DisableTwoCycleTexturing();

    DrawField(0, 164, "Pokemon", sSpecies, Text(TEXT_SPECIES_NAMES, sSpecies - 1));
    DrawField(1, 224, "Move", sMove, Text(TEXT_MOVE_NAMES, sMove - 1));
    Font_SetEnvColor(0xC0, 0xC0, 0xC0, 0xFF);
    Font_DrawAlignedText(320, 330, 1, "Left/Right: 1   C-Left/C-Right: 10");
    Font_DrawAlignedText(320, 360, 1, "In battle, L + R together: back here");
    Font_DrawAlignedText(320, 420, 1, "A: Battle   B: Back");
    Font_EndDraw();
    BgStage_AdvanceFrame();
}

static s32 Wrap(s32 value, s32 step, s32 count) {
    value = (value - 1 + step) % count;
    return (value < 0 ? value + count : value) + 1;
}

// fragment 68's menu states: 0 fading in, 1 picking, 2 fading out, 3 done.
static s32 Update(s32 state, s32* picked) {
    ControllerState* pad = D_80087200;
    s32 step = 0;
    s32 leaving = 0;

    switch (state) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            state = 1;
        }
        break;
    case 1:
        if (pad->buttonsRepeat & (U_JPAD | D_JPAD)) {
            sField ^= 1;
            Audio_PlayCue(1);
        }
        if (pad->buttonsRepeat & L_JPAD) {
            step = -1;
        } else if (pad->buttonsRepeat & R_JPAD) {
            step = 1;
        } else if (pad->buttonsRepeat & L_CBUTTONS) {
            step = -10;
        } else if (pad->buttonsRepeat & R_CBUTTONS) {
            step = 10;
        }
        if (step != 0) {
            if (sField == 0) {
                sSpecies = Wrap(sSpecies, step, SPECIES_COUNT);
            } else {
                sMove = Wrap(sMove, step, MOVE_COUNT);
            }
            Audio_PlayCue(1);
        }
        if (pad->buttonsPressed & A_BUTTON) {
            *picked = 1;
            leaving = 1;
            Audio_PlayCue(2);
            Audio_FadeOutAllForStage(15); // the music fades with the screen (Battle Debug's picker: audio mode changes wait for it)
        } else if (pad->buttonsPressed & B_BUTTON) {
            *picked = 0;
            leaving = 1;
            Audio_PlayCue(3);
        }
        if (leaving) {
            state = 2;
            StageFade_StartFromTransparent(5);
        }
        break;
    case 2:
        if (StageContext_GetFadeMode() == 1) {
            state = 3;
        }
        break;
    }
    return state;
}

// The picker, set up as fragment 68 sets up the debug menu (as Battle Debug's). 1: battle.
static s32 Pick(void) {
    StageContextRecord* config;
    s32 state = 0;
    s32 picked = 0;

    main_pool_push_state(0x64626D76); // 'dbmv'
    Gfx_InitDisplayListBuffers(0x10000, 0);
    config = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    ResourceManager_Init(3);
    func_8004C4B0(TEXT_SPECIES_NAMES);
    func_8004C4B0(TEXT_MOVE_NAMES);
    Font_Init(0x1B, 0);
    Cont_EnableStickAsDpad(D_80087200);
    StageContext_Activate(config);
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(5);
    do {
        Game_ReadInputs();
        Draw();
        state = Update(state, &picked);
    } while (state != 3);
    StageContext_Deactivate();
    Cont_ResetInputModes();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x64626D76);
    return picked;
}

void Port_MoveDebug_Run(void) {
    while (Pick()) {
        Port_BattleDebug_PlayMoveDebug();
    }
}
