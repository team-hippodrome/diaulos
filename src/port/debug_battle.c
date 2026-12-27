// Battle Debug: a row the port adds to the debug menu (debug_menu_extras.c). It lists every trainer of the game's
// battle-prep tables, round 1 or 2: the Gym Leader Castle, the extra castle trainers (CAL, EARL; glc_extra_trainers.c),
// the Academy's classroom battles, the Rival, and the Stadium cups (Little, Poké in its four classes, Prime, Challenge
// in its four classes). It plays a battle against the one picked with all of the trainer's own data: team, COM AI
// profile, lines and picture (the row's text group), rules, stage and music. Where the mode lets the player pick a
// team (the castle, the Rival, the Little/Poké/Prime cups) the team entry screen comes first; the Academy's battles
// bring both teams and the Challenge Cup rolls random ones, as in the game (yours too at every trainer, where the cup
// keeps the one it rolled at the first: Port_BattleDebug_TakePlayerRoll).
//
// Each battle is set up the way its mode's driver sets one up: the castle (Game_State09_GymLeaderCastle, 67F00.c: the gym's node
// gives the music, func_80067930), the cups (Game_State08_Stadium, 674D0.c), the Academy (66DF0.c) and the Rival
// (69F70.c). The mode code and room pick the battle-prep table (BattleSetup_GetTrainerSetForRoom), rules (BattleSetup_GetRulesForRoom) and stage
// (BattleSetup_GetStageForRoom); the row picks the trainer. The drivers' states run here: team entry, battle prep, order select,
// battle, after the battle; then back here instead of to the mode's menu. While it runs (Port_BattleDebug_Active):
// - the castle's Cup format is off (Port_GlcCup_Active), so a castle trainer is the castle's own and not the cup's
//   (but with Cup and its Balanced Kanto Cup difficulty on, the Kanto leaders field the 4th Cup's Balanced teams);
// - battle prep keeps the castle and Rival progress in the save as it is (fragment20_128B10.c skips func_826036DC
//   and func_826037BC) and counts no Challenge Cup attempt (RecordSelection_InitializePartyRecords); the cups' clear
//   (the parade, state 9 of their driver) is not run;
// - an extra trainer's row is served as a one-row battle-prep table of its own (Port_BattleDebug_LoadTable), and the
//   battle uses the trainer's own stage and music, as in the Cup format. The room is the Elite Four's (the 5th cup's
//   entry, where the Cup format plays CAL and EARL).
// Continues in the Gym Leader Castle work as in the castle: with them on, Continue after a loss replays the battle.
//
// Showdown battles (showdown_battle.cpp): Z switches who decides the battles, the game or Showdown's simulator. A
// Showdown battle that had to stop left a suspend record: Start resumes it from the turn it stopped in.
//
// Controls: Up/Down pick (Left/Right a page, C-Up/C-Down the previous/next mode), L or R the round, A battle, B back.
// Test route: PORT_BOOT_SCENE=debug:17 opens it (tools/screen_diff/routes/battle_debug_earl.route).
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "main_pool.h"
#include "controller.h"
#include "67F00.h"
#include "6AA80.h"
#include "229E0.h"

#include "enhancements/enhancements.h"
#include "DiaulosPort.h"
#include "mod_cups.h"
#include "showdown_battle.h"
#include "simulator_setup.h"

#define ROW_SIZE 0x98
#define TEXT_CLASSES 0x29      // trainer classes (row byte 0 - 1)
#define TEXT_NAMES 0x2A        // trainer names (row byte 1 - 1)
#define TEXT_STAGES 0x2C       // the Free Battle stage list's names (entries 32-63)
#define CASTLE_FIRST_GYM 5     // Violet Gym (castle node 1)
#define CASTLE_LAST_GYM 24     // Silver Cave, Red (node 20)
#define CASTLE_ELITE_FOUR 14   // node 10
#define CASTLE_FIRST_KANTO 16  // Lt. Surge (node 12)
#define CASTLE_LAST_KANTO 23   // Blue (node 19)
#define CASTLE_TABLE_R1(gym) (13 + (gym) - CASTLE_FIRST_GYM) // BattleSetup_GetTrainerSetForRoom(0x300, gym, 0)
#define CASTLE_TABLE_R2_OFFSET 27                            // BattleSetup_GetTrainerSetForRoom(0x300, gym, 1)
// The extra trainers' one-row table: a battle-prep table number past the archive's 72 files and the Cup format's ten
// (glc_cups.c, 72-81).
#define DEBUG_TABLE 0x7E
#define MAX_ENTRIES 256
#define VISIBLE_ROWS 12

// Stage names (text file 0x2C, the Free Battle stage list) for the list's group column: 38-46 the Johto gyms in node
// order (VIOLET GYM ... BLACKTHORN CITY), 47-50 ELITE FOUR / WILL ... KAREN, 51 CHAMPION, 52-59 the Kanto leaders in
// node order (VERMILION CITY ... VIRIDIAN CITY), 60 SILVER CAVE; 32 FREE BATTLE (CAL's stage), 37 CLASSROOM (EARL's).
#define STAGE_TEXT_FREE_BATTLE 32
#define STAGE_TEXT_POKE_CUP 33
#define STAGE_TEXT_CHALLENGE_CUP 34
#define STAGE_TEXT_LITTLE_CUP 35
#define STAGE_TEXT_PRIME_CUP 36
#define STAGE_TEXT_CLASSROOM 37
#define STAGE_TEXT_VS_RIVAL 61
#define BALL_TEXT_FIRST 9 // text file 0x2C 9-12: POKé BALL, GREAT BALL, ULTRA BALL, MASTER BALL (cup classes 1-4)

// Mode codes (D_8009DF70->unk_00): the family in the high byte, the cup in the low one.
#define MODE_LITTLE_CUP 0x000
#define MODE_POKE_CUP 0x001
#define MODE_CHALLENGE_CUP 0x002
#define MODE_PRIME_CUP 0x003
#define MODE_CASTLE 0x300
#define MODE_ACADEMY 0x400
#define MODE_RIVAL 0x600
#define ACADEMY_FIRST_ROOM 25 // 66DF0.c: the class (0-2) + 25
#define STAGE_TEXT_VIOLET 38
#define STAGE_TEXT_ELITE_FOUR 47
#define STAGE_TEXT_CHAMPION 51

// Battle music of the extra trainers' stages, as the Cup format plays them (glc_cups.c): Free Battle's (69650.c) and
// the Academy's (66DF0.c).
#define MUSIC_FREE_BATTLE_BANK 17
#define MUSIC_FREE_BATTLE_TRACK 0xA
#define MUSIC_ACADEMY_BANK 18
#define MUSIC_ACADEMY_TRACK 0

extern u8 fragment15_ROM_START[];
extern u8 fragment27_ROM_START[];
extern u8 fragment82_ROM_START[];

extern SceneContext67B8C* func_8006A160(s32 arg0, void* arg1, void* arg2);
extern s32 BattleSetup_GetTrainerSetForRoom(u16 code, s32 room, s32 round2);
extern s32 BattleSetup_GetRulesForRoom(u16 code, s32 room, s32 round2);
extern s32 func_8006A51C(s32 rules);
extern s32 BattleSetup_ApplyPrepTeams(void);
extern s32 BattleSetup_IsAcademyTrainerSet(s32 table);
extern NodeA1FC* func_8006A1FC(void* arg0);
// The drivers' scene configs (16 bytes: the controllers of the four slots): the castle's, the cups' (674D0.c), the
// Academy's (66DF0.c: its 16 bytes run into D_8009DEDC) and the Rival's (69F70.c).
extern s32 D_8009DED0[3];
extern u8 D_8009DEF8[];
extern u8 D_8009DF50[];
extern void func_80067930(s32 node, s32* bank, s32* track);
extern s32 BattleSetup_GetStageForRoom(u16 code, s32 kind, s32 level);
extern s32 func_8006A2F8(u16 value);
extern s32 func_8006A328(u16 value);
extern s32 BattleSetup_SetModeCode(u16 value);
extern s32 BattleSetup_SetRoom(s32 value);
extern s32 BattleSetup_SetRules(s32 value);
extern s32 BattleSetup_SetTrainerSet(u16 arg0, s32 arg1, s32 arg2);
extern s32 func_8006ABD8(void* arg0);
extern s32 func_8006AC28(s32 value);
extern s32 BattleSetup_SetBattleIndex(s32 value);
extern s32 BattleSetup_GetBattleIndex(void);
extern s32 BattleSetup_SetBattleCount(s32 value);
extern s32 BattleSetup_SetStage(s32 value);
extern s32 BattleSetup_GetStage(void);
extern void func_8006A2EC(void);
extern unk_D_8009DF70_2C* func_8006C58C(void);
extern unk_D_8009DF70_2C* func_8006C644(void);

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

typedef struct Entry {
    u16 code; // mode (MODE_*)
    s8 gym;   // room: castle gym 5-24, cup class 1-4, Academy 25-27
    s8 row;   // row in the room's battle-prep table
    s8 extra; // GLC_EXTRA_* or -1
    u8 klass; // row byte 0: class + 1
    u8 name;  // row byte 1: name + 1
    u8 count; // the gym's row count
} Entry;

static Entry sEntries[MAX_ENTRIES];
static s32 sEntryCount;
static s32 sCursor;
static s32 sTop;
static s32 sRound2;
static s32 sHasSuspended; // Showdown's suspend record is there
static s32 sActive;
static Entry sPlaying;
static s32 sResuming;  // the battle is a suspended Showdown battle
static s32 sMoveDebug; // the battle is Move Debug's (debug_move.c)
static s32 sPlayerRoll; // Challenge Cup: the player's random team has not been rolled yet

s32 Port_BattleDebug_Active(void) {
    return sActive;
}

// Battle prep (RecordSelection_InitializePartyRecords) rolls the player's Challenge Cup team at the first trainer and
// keeps it after that. A battle picked further down the class has no team to keep: 1 the first time it asks, so that
// one is rolled; a Continue after a loss then keeps it, as in the cup.
s32 Port_BattleDebug_TakePlayerRoll(void) {
    s32 roll = sActive && sPlayerRoll;
    sPlayerRoll = 0;
    return roll;
}

s32 Port_MoveDebug_Active(void) {
    return sActive && sMoveDebug;
}

// ---- the list ----

static void AddEntry(u16 code, s32 gym, s32 row, s32 extra, const u8* data, s32 count) {
    Entry* e;
    if (sEntryCount >= MAX_ENTRIES || data == NULL) {
        return;
    }
    e = &sEntries[sEntryCount++];
    e->code = code;
    e->gym = gym;
    e->row = row;
    e->extra = extra;
    e->klass = data[0];
    e->name = data[1];
    e->count = count;
}

static void AddTable(void* archive, u16 code, s32 room, s32 file) {
    // (the archive keeps what BinArchive_GetFile returns: not ours to free)
    u8* table = archive != NULL && file >= 0 ? BinArchive_GetFile(archive, file) : NULL;
    s32 i;
    if (table == NULL) {
        return;
    }
    if (BattleSetup_IsAcademyTrainerSet(file) == 1) {
        // the Academy's tables hold pairs: the student's team, then the opponent; battle prep's battle n is pair n
        // (fragment20_1280F0.c rowIndices)
        for (i = 0; i < table[0] / 2; i++) {
            AddEntry(code, room, i, -1, table + 4 + (i * 2 + 1) * ROW_SIZE, table[0] / 2);
        }
        return;
    }
    for (i = 0; i < table[0] && table[4 + i * ROW_SIZE] != 0xFF; i++) {
        AddEntry(code, room, i, -1, table + 4 + i * ROW_SIZE, table[0]);
    }
}

static void BuildList(void) {
    void* archive = BinArchive_Open((void*)(uintptr_t)(u32)RomTable_GetArchiveAddress(0xB), 0, 1, 0);
    s32 gym, i;
    u8 row[ROW_SIZE];

    sEntryCount = 0;
    // the castle (its tables directly: BattleSetup_GetTrainerSetForRoom gives the Cup format's while that is on)
    for (gym = CASTLE_FIRST_GYM; gym <= CASTLE_LAST_GYM; gym++) {
        AddTable(archive, MODE_CASTLE, gym, CASTLE_TABLE_R1(gym) + (sRound2 ? CASTLE_TABLE_R2_OFFSET : 0));
    }
    for (i = 0; i < GLC_EXTRA_COUNT; i++) {
        Port_GlcExtra_WriteRow(i, sRound2, row);
        AddEntry(MODE_CASTLE, CASTLE_ELITE_FOUR, 0, i, row, 1);
    }
    for (i = 0; i < 3; i++) {
        AddTable(archive, MODE_ACADEMY, ACADEMY_FIRST_ROOM + i, BattleSetup_GetTrainerSetForRoom(MODE_ACADEMY, ACADEMY_FIRST_ROOM + i, sRound2));
    }
    AddTable(archive, MODE_RIVAL, 0, BattleSetup_GetTrainerSetForRoom(MODE_RIVAL, 0, sRound2));
    AddTable(archive, MODE_LITTLE_CUP, 1, BattleSetup_GetTrainerSetForRoom(MODE_LITTLE_CUP, 1, sRound2));
    for (i = 1; i <= 4; i++) {
        AddTable(archive, MODE_POKE_CUP, i, BattleSetup_GetTrainerSetForRoom(MODE_POKE_CUP, i, sRound2));
    }
    AddTable(archive, MODE_PRIME_CUP, 1, BattleSetup_GetTrainerSetForRoom(MODE_PRIME_CUP, 1, sRound2));
    for (i = 1; i <= 4; i++) {
        AddTable(archive, MODE_CHALLENGE_CUP, i, BattleSetup_GetTrainerSetForRoom(MODE_CHALLENGE_CUP, i, sRound2));
    }
    if (sCursor >= sEntryCount) {
        sCursor = sEntryCount > 0 ? sEntryCount - 1 : 0;
    }
}

// The C-Up/C-Down jumps: the castle, the extra trainers, the Academy, the Rival and each cup.
static s32 SectionOf(const Entry* e) {
    if (e->extra >= 0) {
        return 1;
    }
    return e->code == MODE_CASTLE ? 0 : e->code + 2;
}

// Cup classes: the ball's name beside the cup's.
static s32 BallTextOf(const Entry* e) {
    if (e->code == MODE_POKE_CUP || e->code == MODE_CHALLENGE_CUP) {
        return BALL_TEXT_FIRST + e->gym - 1;
    }
    return -1;
}

static s32 StageTextOf(const Entry* e) {
    switch (e->code) {
    case MODE_LITTLE_CUP:
        return STAGE_TEXT_LITTLE_CUP;
    case MODE_POKE_CUP:
        return STAGE_TEXT_POKE_CUP;
    case MODE_PRIME_CUP:
        return STAGE_TEXT_PRIME_CUP;
    case MODE_CHALLENGE_CUP:
        return STAGE_TEXT_CHALLENGE_CUP;
    case MODE_ACADEMY:
        return STAGE_TEXT_CLASSROOM;
    case MODE_RIVAL:
        return STAGE_TEXT_VS_RIVAL;
    }
    if (e->extra >= 0) {
        return e->extra == GLC_EXTRA_CAL ? STAGE_TEXT_FREE_BATTLE : STAGE_TEXT_CLASSROOM;
    }
    if (e->gym < CASTLE_ELITE_FOUR) {
        return STAGE_TEXT_VIOLET + e->gym - CASTLE_FIRST_GYM;
    }
    if (e->gym == CASTLE_ELITE_FOUR) {
        return STAGE_TEXT_ELITE_FOUR + (e->row < 4 ? e->row : 0);
    }
    return STAGE_TEXT_CHAMPION + e->gym - (CASTLE_ELITE_FOUR + 1);
}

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

static void Draw(void) {
    s32 i;
    char buf[64];

    BgStage_DrawFrame();
    FillRect(0, 0, 640, 480, RGBA5551(16, 24, 64));
    FillRect(24, 94 + (sCursor - sTop) * 26, 592, 26, RGBA5551(48, 72, 144));

    Font_ResetDrawState();
    Font_SetActive(16, 0);
    Font_EnableTwoCycleTexturing();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_SetPrimColor(0, 0, 0xFF, 0xFF);
    Font_DrawAlignedText(320, 30, 1, "Battle Debug");
    Font_DisableTwoCycleTexturing();

    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    snprintf(buf, sizeof buf, "Round %d   (L/R)", sRound2 ? 2 : 1);
    Font_DrawAlignedText(320, 62, 1, buf);
    for (i = 0; i < VISIBLE_ROWS && sTop + i < sEntryCount; i++) {
        const Entry* e = &sEntries[sTop + i];
        s32 y = 98 + i * 26;
        if (sTop + i == sCursor) {
            Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        }
        Font_DrawAlignedText(40, y, 0, Text(TEXT_STAGES, StageTextOf(e)));
        if (BallTextOf(e) >= 0) {
            Font_DrawAlignedText(200, y, 0, Text(TEXT_STAGES, BallTextOf(e)));
        }
        Font_DrawAlignedText(340, y, 0, Text(TEXT_CLASSES, e->klass - 1));
        Font_DrawAlignedText(610, y, 2, Text(TEXT_NAMES, e->name - 1));
    }
    Font_SetEnvColor(0xC0, 0xC0, 0xC0, 0xFF);
    snprintf(buf, sizeof buf, "%d / %d    A: Battle   B: Back", sEntryCount > 0 ? sCursor + 1 : 0, sEntryCount);
    Font_DrawAlignedText(320, 420, 1, buf);
#ifndef __ANDROID__ // (Showdown battles are desktop only)
    snprintf(buf, sizeof buf, "Z: %s decides%s", Port_ShowdownBattle_Enabled() ? "Showdown" : "Stadium 2",
             sHasSuspended ? "    Start: Resume" : "");
    Font_DrawAlignedText(320, 446, 1, buf);
#endif
    Font_EndDraw();
    BgStage_AdvanceFrame();
}

// fragment 68's menu states: 0 fading in, 1 picking, 2 fading out, 3 done.
static s32 Update(s32 state, s32* picked) {
    ControllerState* pad = D_80087200;
    s32 previous = sCursor;
    s32 leaving = 0;

    switch (state) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            state = 1;
        }
        break;
    case 1:
        if (pad->buttonsPressed & (L_TRIG | R_TRIG)) {
            sRound2 ^= 1;
            BuildList();
            Audio_PlayCue(1);
        }
        if (sEntryCount > 0) {
            if (pad->buttonsRepeat & U_JPAD) {
                sCursor = sCursor > 0 ? sCursor - 1 : sEntryCount - 1;
            }
            if (pad->buttonsRepeat & D_JPAD) {
                sCursor = sCursor + 1 < sEntryCount ? sCursor + 1 : 0;
            }
            if (pad->buttonsRepeat & L_JPAD) {
                sCursor = sCursor >= VISIBLE_ROWS ? sCursor - VISIBLE_ROWS : 0;
            }
            if (pad->buttonsRepeat & R_JPAD) {
                sCursor = sCursor + VISIBLE_ROWS < sEntryCount ? sCursor + VISIBLE_ROWS : sEntryCount - 1;
            }
            if (pad->buttonsRepeat & D_CBUTTONS) { // the next mode's first trainer (or the first row)
                s32 section = SectionOf(&sEntries[sCursor]);
                while (sCursor < sEntryCount && SectionOf(&sEntries[sCursor]) == section) {
                    sCursor++;
                }
                if (sCursor >= sEntryCount) {
                    sCursor = 0;
                }
            }
            if (pad->buttonsRepeat & U_CBUTTONS) { // this mode's first trainer, or the previous mode's
                s32 section;
                if (sCursor > 0 && SectionOf(&sEntries[sCursor - 1]) != SectionOf(&sEntries[sCursor])) {
                    sCursor--;
                } else if (sCursor == 0) {
                    sCursor = sEntryCount - 1;
                }
                section = SectionOf(&sEntries[sCursor]);
                while (sCursor > 0 && SectionOf(&sEntries[sCursor - 1]) == section) {
                    sCursor--;
                }
            }
        }
        if (previous != sCursor) {
            Audio_PlayCue(1);
        }
        if (pad->buttonsPressed & Z_TRIG) {
            Port_ShowdownBattle_Toggle();
            Audio_PlayCue(1);
        }
        if (((pad->buttonsPressed & A_BUTTON) && sEntryCount > 0) ||
            ((pad->buttonsPressed & START_BUTTON) && sHasSuspended)) {
            *picked = pad->buttonsPressed & A_BUTTON ? 1 : 2;
            if ((*picked == 2 || Port_ShowdownBattle_Enabled()) && Port_SimulatorSetup_Needed()) {
                Audio_PlayCue(2);
                Port_SimulatorSetup_Ask(); // the battle takes another press
                break;
            }
            leaving = 1;
            Audio_PlayCue(2);
            Audio_FadeOutAllForStage(15); // the music fades out with the screen, as the main menu's does (fragment17): the
                               // team entry's Audio_SetModeBlocking waits for it to end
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
    if (sCursor < sTop) {
        sTop = sCursor;
    } else if (sCursor >= sTop + VISIBLE_ROWS) {
        sTop = sCursor - VISIBLE_ROWS + 1;
    }
    return state;
}

// The picker, set up as fragment 68 sets up the debug menu. 1: sPlaying holds the trainer to fight; 2: resume the
// suspended Showdown battle.
static s32 Pick(void) {
    StageContextRecord* config;
    s32 state = 0;
    s32 picked = 0;

    sHasSuspended = Port_ShowdownBattle_HasSuspended();
    main_pool_push_state(0x64626274); // 'dbbt'
    Gfx_InitDisplayListBuffers(0x10000, 0);
    config = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    ResourceManager_Init(3);
    func_8004C4B0(TEXT_CLASSES);
    func_8004C4B0(TEXT_NAMES);
    func_8004C4B0(TEXT_STAGES);
    Font_Init(0x1B, 0);
    Cont_EnableStickAsDpad(D_80087200);
    StageContext_Activate(config);
    BuildList();
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(5);
    do {
        Game_ReadInputs();
        Draw();
        state = Update(state, &picked);
    } while (state != 3);
    if (picked == 1) {
        sPlaying = sEntries[sCursor];
    }
    StageContext_Deactivate();
    Cont_ResetInputModes();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x64626274);
    return picked;
}

// ---- the battle ----

// The Kanto leaders' tables with the Cup format and its Balanced Kanto Cup difficulty on: a copy whose rows are the
// 4th Cup's (glc_kanto_balance.c), so Battle Debug fights the teams the cup plays. Otherwise the game's own table.
static u8* KantoBalanced(void* archive, s32 file, u8* game) {
    s32 round2 = file >= CASTLE_TABLE_R1(CASTLE_FIRST_KANTO) + CASTLE_TABLE_R2_OFFSET;
    s32 gym = file - CASTLE_TABLE_R1(CASTLE_FIRST_GYM) + CASTLE_FIRST_GYM - (round2 ? CASTLE_TABLE_R2_OFFSET : 0);
    u8* table;
    s32 i, size;
    if (game == NULL || gym < CASTLE_FIRST_KANTO || gym > CASTLE_LAST_KANTO || Port_Enh_GlcContinuesMode() != 2 ||
        !Port_Enh_GlcKantoBalanced()) {
        return game;
    }
    for (i = 0; i < game[0] && game[4 + i * ROW_SIZE] != 0xFF; i++) {
    }
    size = 4 + (i + 1) * ROW_SIZE; // the rows and the 0xFF row after them
    table = main_pool_alloc(size, 0);
    if (table == NULL) {
        return game;
    }
    memcpy(table, game, size);
    for (i = 0; i < table[0] && table[4 + i * ROW_SIZE] != 0xFF; i++) {
        Port_GlcKanto_BalanceRow(archive, gym - 4, round2, table + 4 + i * ROW_SIZE); // (node = gym - 4)
    }
    return table;
}

// Battle prep's table load (fragment20_1280F0.c): the extra trainer's one-row table, else the castle's own (through
// the Cup format's loader, which leaves the game's files alone; the Kanto leaders' Balanced while the Cup format and
// Balanced are on).
void* Port_BattleDebug_LoadTable(void* archive, s32 file) {
    u8* table;
    if (file == MOD_CUP_TABLE && Port_ModCup_Active()) {
        return Port_ModCup_Table();
    }
    if (sActive && sMoveDebug) {
        // Move Debug: the classroom's first pair (the student's row, then the opponent's), both teams rewritten
        u8* game = Port_GlcCup_LoadTable(archive, file);
        if (game == NULL || game[0] < 2) {
            return game;
        }
        table = main_pool_alloc(4 + 3 * ROW_SIZE, 0);
        if (table == NULL) {
            return game;
        }
        memcpy(table, game, 4 + 2 * ROW_SIZE);
        memset(table + 4 + 2 * ROW_SIZE, 0xFF, ROW_SIZE);
        table[0] = 2;
        Port_MoveDebug_WriteTeam(table + 4);
        Port_MoveDebug_WriteTeam(table + 4 + ROW_SIZE);
        return table;
    }
    if (!sActive || file != DEBUG_TABLE || sPlaying.extra < 0) {
        return KantoBalanced(archive, file, Port_GlcCup_LoadTable(archive, file));
    }
    // a count byte (+ 3 pad), the row, then a 0xFF row like the game's tables; from battle prep's pool state
    table = main_pool_alloc(4 + 2 * ROW_SIZE, 0);
    if (table == NULL) {
        return NULL;
    }
    memset(table, 0, 4);
    memset(table + 4 + ROW_SIZE, 0xFF, ROW_SIZE);
    table[0] = 1;
    Port_GlcExtra_WriteRow(sPlaying.extra, sRound2, table + 4);
    return table;
}

static s32 StageOf(const Entry* e, s32 battle) {
    if (e->extra >= 0) {
        return Port_GlcExtra_Stage(e->extra);
    }
    return BattleSetup_GetStageForRoom(e->code, e->gym, battle);
}

// Whether the player picks a team (the Academy's battles bring both teams; the Challenge Cup rolls random ones): the
// cups' driver skips its team entry for the Challenge Cup and battle prep fills the teams (BattleSetup_ApplyPrepTeams after it).
static s32 HasTeamEntry(const Entry* e) {
    return e->code != MODE_ACADEMY && e->code != MODE_CHALLENGE_CUP;
}

static void StartMusic(const Entry* e, s32 battle, s32 bank, s32 track) {
    if (e->code == MODE_ACADEMY) { // 66DF0.c
        Audio_SetModeBlocking(8, MUSIC_ACADEMY_BANK, MUSIC_ACADEMY_TRACK);
    } else if (e->code != MODE_CASTLE) { // the cups (674D0.c) and the Rival (69F70.c): by the rules
        Audio_SetModeBlocking(8, func_8006A51C(BattleSetup_GetRules()), battle + 1);
    } else if (e->extra == GLC_EXTRA_CAL) {
        Audio_SetModeBlocking(8, MUSIC_FREE_BATTLE_BANK, MUSIC_FREE_BATTLE_TRACK);
    } else if (e->extra >= 0) {
        Audio_SetModeBlocking(8, MUSIC_ACADEMY_BANK, MUSIC_ACADEMY_TRACK);
    } else if (track != -1) {
        Audio_SetModeBlocking(8, bank, battle + track);
    } else {
        Audio_SetModeBlocking(8, bank, battle + 1);
    }
}

// The drivers' states 3-8 (team entry, battle prep, order select, battle, after the battle) for one trainer; 0 ends.
static void Play(const Entry* e) {
    SceneConfig67B8C config = *(SceneConfig67B8C*)&D_8009DF10;
    SceneContext67B8C* context;
    u8 save[0x28];
    u8 teams[0x210];
    u8 academy[36];
    s32 state;
    s32 bank = 0, track = -1;
    void* arg;

    main_pool_push_state(0x62747063);
    sActive = 1;
    sPlayerRoll = e->code == MODE_CHALLENGE_CUP;
    if (e->code == MODE_ACADEMY) {
        NodeA1FC* lesson;
        config = *(SceneConfig67B8C*)D_8009DED0;
        context = func_8006A160(0, NULL, NULL);
        // the Academy's menu (fragment 44) hands its class and battle over in this block
        memset(academy, 0, sizeof academy);
        lesson = func_8006A1FC(academy);
        if (lesson != NULL) {
            lesson->unk_00 = e->gym - ACADEMY_FIRST_ROOM;
            lesson->unk_01 = e->row;
        }
        BattleSetup_SetBattleCount(1);
    } else {
        if (e->code == MODE_RIVAL) {
            config = *(SceneConfig67B8C*)D_8009DF50;
        } else if (e->code != MODE_CASTLE) {
            config = *(SceneConfig67B8C*)D_8009DEF8;
        }
        context = func_8006A160(1, save, teams);
    }
    func_8006AC28(0);
    func_8006ABD8(&config);
    BattleSetup_SetModeCode(e->code);
    func_8006B7D8(0);
    if (sRound2) {
        func_8006A2F8(1);
    } else {
        func_8006A328(1);
    }
    // the room, its rules and its battle-prep table, as the mode's driver sets them
    BattleSetup_SetRoom(e->gym);
    BattleSetup_SetRules(BattleSetup_GetRulesForRoom(e->code, e->gym, sRound2));
    BattleSetup_SetTrainerSet(e->code, e->gym, sRound2);
    if (e->code == MODE_CASTLE) {
        func_80067930(e->gym - 4, &bank, &track); // the castle's music: the gym's node (gym = node + 4)
    }
    if (e->extra >= 0) {
        context->unk_10 = DEBUG_TABLE;
    }
    BattleSetup_SetBattleIndex(e->extra >= 0 ? 0 : e->row);
    BattleSetup_SetStage(StageOf(e, BattleSetup_GetBattleIndex()));
    fprintf(stderr, "[battle-debug] mode 0x%X room %d row %d extra %d round %d table %d\n", e->code, e->gym, e->row,
            e->extra, sRound2 + 1, context->unk_10);
    state = sResuming ? 6 : HasTeamEntry(e) ? 3 : 4;

    do {
        main_pool_push_state(0x62746C70);
        switch (state) {
        case 3: // team entry
            BattleSetup_ResetTeamEntry();
            Audio_SetModeBlocking(7, 0, 0);
            arg = BattleSetup_BuildTeamEntryArgs();
            state = 0;
            if (arg != NULL) {
                Fragment_Load((((u32)D_81700000 & 0x0FF00000) >> 20) - 0x10, fragment18_ROM_START, fragment19_ROM_START);
                Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 0x10, fragment11_ROM_START, fragment12_ROM_START);
                if (Fragment_LoadAndCall((((u32)D_81300000 & 0x0FF00000) >> 20) - 0x10, fragment14_ROM_START,
                                         fragment15_ROM_START, 0, (uintptr_t)arg) == 1) {
                    state = 4;
                }
            }
            break;
        case 4: // battle prep (the trainer's greeting)
            if ((e->code & 0xFF00) == 0) {
                // the cups' driver maps the COM team picker (fragment 81) first: the Challenge Cup's random teams
                Fragment_Load((((u32)D_84300000 & 0x0FF00000) >> 20) - 0x10, fragment81_ROM_START, fragment82_ROM_START);
            }
            Audio_SetModeBlocking(9, 0, 0);
            state = 5;
            if (func_8006C58C() != 0) {
                Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 0x10, fragment20_ROM_START,
                                     fragment21_ROM_START, 1, (uintptr_t)context->unk_2C);
                if (e->code != MODE_ACADEMY) { // (the Academy's driver keeps its own battle and stage)
                    BattleSetup_SetBattleIndex(*(s16*)((u8*)context->unk_2C + 0x88));
                    BattleSetup_SetBattleCount(*(s16*)((u8*)context->unk_2C + 0x8A));
                    BattleSetup_SetStage(StageOf(e, BattleSetup_GetBattleIndex()));
                }
                if (!HasTeamEntry(e)) {
                    BattleSetup_ApplyPrepTeams(); // the teams battle prep made (the Academy's, the Challenge Cup's)
                }
            }
            break;
        case 5: // order select
            arg = BattleSetup_BuildOrderSelectArgs();
            if (arg != NULL) {
                Fragment_Load((((u32)D_84200000 & 0x0FF00000) >> 20) - 0x10, fragment80_ROM_START, fragment81_ROM_START);
                Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 0x10, fragment11_ROM_START, fragment12_ROM_START);
                state = Fragment_LoadAndCall((((u32)D_81400000 & 0x0FF00000) >> 20) - 0x10, fragment12_ROM_START,
                                             fragment13_ROM_START, 0, (uintptr_t)arg) == 1
                            ? 6
                            : (HasTeamEntry(e) ? 3 : 0);
            }
            break;
        case 6: { // the battle
            s32 kind = BattleSetup_GetStage();
            Audio_SelectStageAudioConfig(kind);
            state = 8;
            StartMusic(e, BattleSetup_GetBattleIndex(), bank, track);
            Audio_RequestIfChanged(0x5A);
            Port_GlcExtra_AnnouncerRules(kind); // CAL: the Prime Cup's rules line, as in the castle driver (67F00.c)
            Fragment_Load((((u32)D_81100000 & 0x0FF00000) >> 20) - 0x10, fragment27_ROM_START, fragment28_ROM_START);
            {
                unk_D_8009DF70_1C* block = BattleSetup_BuildBattleArgs();
                ShowdownBattleSetup setup = { e->code, e->gym, e->row, e->extra, sRound2, kind };
                if (sResuming) {
                    Port_ShowdownBattle_Resume(&setup, block->unk_000[0], sizeof block->unk_000);
                    sResuming = 0;
                }
                Port_ShowdownBattle_SetSetup(&setup);
            }
            if (kind >= 0) {
                Fragment_LoadAndCall((((u32)D_84100000 & 0x0FF00000) >> 20) - 0x10, fragment79_ROM_START,
                                     fragment80_ROM_START, kind, (uintptr_t)BattleSetup_BuildBattleArgs());
            }
            break;
        }
        case 8: // after the battle
            Audio_SetModeBlocking(0xA, 0, 0);
            state = 0;
            if (!sMoveDebug && func_8006C644() != 0) { // (Move Debug goes straight back to its picker)
                s32 result = Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 0x10,
                                                  fragment20_ROM_START, fragment21_ROM_START, 2,
                                                  (uintptr_t)context->unk_2C);
                if (Port_Enh_GlcContinuesMode() != 0) {
                    func_8006B7D8(*(s16*)((u8*)context->unk_2C + 0x8C));
                }
                fprintf(stderr, "[battle-debug] after the battle: %d\n", result);
                if (result == 1 || result == 6) { // Continue (the cups', or the castle's with its Continues): again
                    state = 4;
                }
            }
            Port_ShowdownBattle_AfterResults();
            break;
        }
        main_pool_pop_state(0x62746C70);
    } while (state != 0);
    func_8006A2EC();
    sActive = 0;
    main_pool_pop_state(0x62747063);
    Audio_SetModeBlocking(2, 0, 0); // the debug menu's (Game_Thread state 11)
}

// Move Debug (debug_move.c): the Academy's first classroom battle, whose two teams battle prep's table load rewrites
// (Port_MoveDebug_WriteTeam); no team entry, no screen after the battle.
void Port_BattleDebug_PlayMoveDebug(void) {
    Entry e;
    s32 round2 = sRound2;

    memset(&e, 0, sizeof e);
    e.code = MODE_ACADEMY;
    e.gym = ACADEMY_FIRST_ROOM;
    e.row = 0;
    e.extra = -1;
    sRound2 = 0;
    sMoveDebug = 1;
    Play(&e);
    sMoveDebug = 0;
    sRound2 = round2;
}

// The suspended Showdown battle: straight to the battle, whose block the record holds
static void Resume(void) {
    static u8 teams[2 * 0x4E0];
    ShowdownBattleSetup setup;
    Entry e;

    if (!Port_ShowdownBattle_Resume(&setup, teams, sizeof teams)) {
        return;
    }
    memset(&e, 0, sizeof e);
    e.code = setup.code;
    e.gym = setup.gym;
    e.row = setup.row;
    e.extra = setup.extra;
    sRound2 = setup.round2;
    sResuming = 1;
    Play(&e);
}

void Port_BattleDebug_Run(void) {
    s32 picked;
    while ((picked = Pick()) != 0) {
        if (picked == 2) {
            Resume();
        } else {
            Play(&sPlaying);
        }
    }
}
