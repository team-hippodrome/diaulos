#include "global.h"
#include "6AA10.h"
#include "3280.h"
#include "65820.h"
#include "6AA80.h"
#include "69650.h"
#include "fragments/mobile_stadium/fragment7.h"
#include "enhancements/enhancements.h"
#include <string.h>
extern void _bzero(void *, s32);

#ifdef VERSION_JP
#include "26CC0.h"
#include "35D60.h"
#include "517E0.h"
#include "615D0.h"
#include "6AA80.h"

#define EVENT_NAME_LENGTH 0x16

/* The 31 bytes that the event battle menu (fragment 7) keeps between visits. */
typedef struct EventMenuState {
    u8 bytes[31];
} EventMenuState;

/* One side's team, as BattleSetup_AllocEventBattleSides allocates it. */
typedef struct EventBattleSide {
    /* 0x000 */ s8 count;
    /* 0x001 */ u8 pad_001[3];
    /* 0x004 */ s8 name[12];
    /* 0x010 */ unk_D_8009DF70_58 pokemon[6];
} EventBattleSide; /* size = 0x208 */

/* One side's team as the event battle menu returns it. */
typedef struct EventMenuTeam {
    /* 0x000 */ s8 name[0x10];
    /* 0x010 */ unk_D_8009DF70_58 pokemon[6];
} EventMenuTeam; /* size = 0x208 */

/* One side as the saved event battle stores it. */
typedef struct EventBattleSavedSide {
    /* 0x000 */ u8 gbName[6];
    /* 0x006 */ u8 unk_006;
    /* 0x007 */ u8 unk_007;
    /* 0x008 */ s8 name[0x16];
    /* 0x01E */ u16 unk_01E;
    /* 0x020 */ u8 pokemon[6][0x3C];
    /* 0x188 */ u8 pad_188[0x4C];
} EventBattleSavedSide; /* size = 0x1D4 */

typedef struct EventBattleSaved {
    /* 0x000 */ EventBattleSavedSide sides[2];
    /* 0x3A8 */ u8 pad_3A8[0x6C];
    /* 0x414 */ u8 rules[0x64];
    /* 0x478 */ u16 mode;
    /* 0x47A */ u16 room;
} EventBattleSaved;

/* Rule block: the number at 0x34 is the rule set, 14 for custom rules. */
typedef struct EventBattleRules {
    /* 0x00 */ u8 pad_00[0x34];
    /* 0x34 */ s16 ruleSet;
    /* 0x36 */ u8 pad_36[0xE];
} EventBattleRules; /* size = 0x44 */

typedef struct EventMenuArgs {
    /* 0x00 */ EventBattleSaved *saved;
    /* 0x04 */ EventMenuTeam *sides[2];
    /* 0x0C */ EventBattleRules *rules;
    /* 0x10 */ s32 choice;
    /* 0x14 */ s32 unk_14;
    /* 0x18 */ s32 unk_18;
    /* 0x1C */ EventMenuState state;
} EventMenuArgs; /* size = 0x3C */

typedef struct EventBattleConfig {
    s32 words[4];
} EventBattleConfig;

extern EventBattleConfig D_jp_8009F740;
extern u8 D_83000000[];
extern u8 fragment3_ROM_END[];
extern u8 fragment8_ROM_START[];
extern u8 fragment81_ROM_START[];
extern u8 fragment82_ROM_START[];
extern u8 fragment27_ROM_START[];
extern s8 *HAL_Strcpy(s8 *, s8 *);
extern void func_80064CB8(s32);
extern void func_80064CD0(s32);
extern void Fragment_Load(s32, void *, void *);
extern s32 Fragment_LoadAndCall(s32, void *, void *, s32, void *);

/* Sets the event battle mode code and room for rule set arg0. */
void func_80069E10(u32 arg0) {
    u16 mode;
    s16 room;

    mode = 0xFFFF;
    room = 4;
    switch (arg0) {
        case 0:
            mode = 0x700;
            break;
        case 1:
            mode = 0x702;
            room = 1;
            break;
        case 2:
            mode = 0x702;
            room = 2;
            break;
        case 3:
            mode = 0x702;
            room = 3;
            break;
        case 4:
            mode = 0x702;
            break;
        case 5:
            mode = 0x720;
            break;
        case 7:
            mode = 0x701;
            room = 1;
            break;
        case 8:
            mode = 0x701;
            room = 2;
            break;
        case 9:
            mode = 0x701;
            room = 3;
            break;
        case 10:
            mode = 0x701;
            break;
        case 12:
        case 13:
            mode = 0x703;
            break;
        case 14:
            mode = 0x710;
            break;
    }
    BattleSetup_SetModeCode(mode);
    BattleSetup_SetRoom(room);
}

/* Expands both teams of the saved event battle arg1 into arg0. */
void func_jp_8006AA58(EventBattleSide *arg0, EventBattleSaved *arg1) {
    s32 i;
    s32 j;
    EventBattleSide *side;
    EventBattleSavedSide *saved;

    for (i = 0; i < 2; i++) {
        saved = &arg1->sides[i];
        side = &arg0[i];
        GbText_DecodeName(side->name, saved->gbName);
        side->count = 0;
        for (j = 0; j < 6; j++) {
            func_80051830(&side->pokemon[j], saved->pokemon[j]);
            if (*(u8 *)&side->pokemon[j] != 0) {
                side->count++;
            }
        }
    }
}

/* Copies the two teams that arg1 points at into arg0 and counts their Pokemon. */
void func_jp_8006AB34(EventBattleSide *arg0, EventMenuTeam **arg1) {
    s32 i;
    s32 j;
    EventBattleSide *side;
    EventMenuTeam *source;

    for (i = 0; i < 2; i++) {
        source = arg1[i];
        side = &arg0[i];
        HAL_Strcpy(side->name, source->name);
        side->count = 0;
        for (j = 0; j < 6; j++) {
            side->pokemon[j] = source->pokemon[j];
            if (*(u8 *)&side->pokemon[j] != 0) {
                side->count++;
            }
        }
    }
}

/* Fills the argument block of the event battle menu (fragment 7). */
void func_jp_8006AC7C(EventMenuArgs *arg0, unk_D_8009DF70 *arg1, EventMenuTeam **arg2, EventBattleRules *arg3,
                      EventMenuState *arg4) {
    s32 i;

    if (arg0 != NULL) {
        arg0->saved = (EventBattleSaved *)arg1->unk_20;
        for (i = 0; i < 2; i++) {
            arg0->sides[i] = arg2[i];
        }
        arg0->rules = arg3;
        arg0->state = *arg4;
    }
}

/* Runs the event battle menu (fragment 7) and sets up the battle that the player chose there: the saved event battle
 * (choices 1 and 2) or two teams picked in the menu (choice 3). Writes each side's name, arg3 and arg4 values for
 * func_8006C5AC. Returns the next state of Game_State18_Run. */
s32 func_jp_8006AD50(s32 arg0, unk_D_8009DF70 *arg1, s8 (*arg2)[EVENT_NAME_LENGTH], s32 *arg3, s32 *arg4,
                     EventMenuState *arg5) {
    s32 result;
    s32 i;
    EventMenuArgs *args;
    EventBattleSavedSide *saved;
    s32 kind;
    s32 sp70;
    EventBattleRules *rules;
    u16 mode;
    EventMenuTeam *sides[2];
    EventBattleConfig config;
    s32 pad; // FAKE: unused stack space

    sp70 = 0;
    rules = main_pool_alloc(0x44, 0);
    args = main_pool_alloc(0x3C, 0);
    config = D_jp_8009F740;
    for (i = 0; i < 2; i++) {
        sides[i] = main_pool_alloc(0x208, 0);
    }
    Audio_SetModeBlocking(7, 0, 0);
    func_800355E4(0x41);
    Fragment_Load((((u32)D_81A00000 & 0x0FF00000) >> 20) - 0x10, fragment3_ROM_START, fragment3_ROM_END);
    Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 0x10, fragment11_ROM_START, fragment12_ROM_START);
    Fragment_Load((((u32)D_81800000 & 0x0FF00000) >> 20) - 0x10, fragment4_ROM_START, fragment5_ROM_START);
    func_jp_8006AC7C(args, arg1, sides, rules, arg5);
    Fragment_LoadAndCall((((u32)D_83000000 & 0x0FF00000) >> 20) - 0x10, fragment7_ROM_START, fragment8_ROM_START, 0,
                         args);
    *arg5 = args->state;
    kind = 0;
    switch (args->choice) {
        case 0:
            result = 0;
            break;
        case 1:
            result = 4;
            kind = 1;
            sp70 = 2;
            config.words[1] = 1;
            break;
        case 2:
            result = 4;
            kind = 2;
            config.words[1] = -1;
            break;
        case 3:
            result = 4;
            kind = 3;
            config.words[1] = -1;
            break;
        default:
            result = 0;
            break;
    }
    if (result != 0) {
        func_8006ABD8(&config);
        func_8006B790(sp70);
        *(void **)arg1->unk_34 = BattleSetup_AllocEventBattleSides();
        switch (kind) {
            case 1:
            case 2:
                for (i = 0; i < 2; i++) {
                    saved = &((EventBattleSaved *)arg1->unk_20)->sides[i];
                    HAL_Strcpy(arg2[i], saved->name);
                    arg3[i] = saved->unk_006;
                    arg4[i] = saved->unk_007;
                }
                mode = ((EventBattleSaved *)arg1->unk_20)->mode & 0xFF;
                BattleSetup_SetModeCode(mode | 0x700);
                BattleSetup_SetRoom(((EventBattleSaved *)arg1->unk_20)->room);
                if (mode != 0x10) {
                    BattleSetup_SetRules(BattleSetup_GetRulesForRoom(((EventBattleSaved *)arg1->unk_20)->mode,
                                                                     ((EventBattleSaved *)arg1->unk_20)->room, 0));
                } else {
                    BattleSetup_SetCustomRules(((EventBattleSaved *)arg1->unk_20)->rules);
                }
                func_jp_8006AA58(*(EventBattleSide **)arg1->unk_34, (EventBattleSaved *)arg1->unk_20);
                break;
            case 3:
                for (i = 0; i < 2; i++) {
                    arg3[i] = 0x40;
                    if (i != 0) {
                        arg4[i] = 1;
                    } else if (args->unk_14 == 0) {
                        arg4[i] = 1;
                    } else {
                        arg4[i] = 0;
                    }
                }
                func_80069E10(rules->ruleSet);
                func_80064CB8(0);
                func_80064CD0(args->unk_18);
                if (rules->ruleSet != 14) {
                    BattleSetup_SetRules(rules->ruleSet);
                } else {
                    BattleSetup_SetCustomRules(rules);
                }
                func_jp_8006AB34(*(EventBattleSide **)arg1->unk_34, sides);
                break;
        }
        func_8006B7B4(kind);
        BattleSetup_LoadTeamEntrySides(*(u8 **)arg1->unk_34, 1);
        *(void **)arg1->unk_34 = NULL;
    }
    return result;
}

/* Game state 18: the event battle menu of the JP version. Runs the menu, battle prep, battle order select and the
 * battle engine in a loop until the player leaves. */
void Game_State18_Run(void) {
    s32 i;
    unk_D_8009DF70 *context;
    s32 mode;
    s32 room;
    void *selected;
    s32 pad[2]; // FAKE: unused stack space
    s32 state;
    s8 names[2][EVENT_NAME_LENGTH];
    s32 sp94[2];
    s32 sp8C[2];
    EventMenuState menuState;
    s32 fragment_a;
    s32 fragment_b;

    state = 11;
    _bzero(&menuState, sizeof(menuState));
    main_pool_push_state(0x62747063);
    context = BattleScene_ResetParticipantModelFlags(0);
    BattleSetup_SetModeCode(2);
    BattleSetup_CreateEventBattleBlock();
    func_8006AC28(0);
    BattleSetup_SetBattleCount(1);
    do {
        main_pool_push_state(0x62746C70);
        switch (state) {
            case 11:
                for (i = 0; i < 2; i++) {
                    _bzero(names[i], EVENT_NAME_LENGTH);
                    sp94[i] = -1;
                    sp8C[i] = -1;
                }
                state = func_jp_8006AD50(state, context, names, sp94, sp8C, &menuState);
                break;
            case 4:
                state = 5;
                Audio_SetModeBlocking(9, 0, 0);
                if (func_8006C58C() != 0) {
                    for (i = 0; i < 2; i++) {
                        func_8006C5AC(i, names[i], sp94[i], sp8C[i]);
                    }
                    Fragment_Load((((u32)D_84300000 & 0x0FF00000) >> 20) - 0x10, fragment81_ROM_START,
                                  fragment82_ROM_START);
                    Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 0x10, fragment20_ROM_START,
                                         fragment21_ROM_START, 1, context->unk_2C);
                    BattleSetup_SetBattleIndex(context->unk_2C->unk_088);
                    if (context->unk_1B != 3) {
                        BattleSetup_SetStage(
                            BattleSetup_GetStageForRoom(((EventBattleSaved *)context->unk_20)->mode,
                                                        ((EventBattleSaved *)context->unk_20)->room,
                                                        BattleSetup_GetBattleIndex()));
                    } else {
                        mode = BattleSetup_GetModeCode() & 0xFFFF;
                        room = BattleSetup_GetRoom();
                        BattleSetup_SetStage(BattleSetup_GetStageForRoom(mode, room, BattleSetup_GetBattleIndex()));
                    }
                }
                break;
            case 5:
                selected = BattleSetup_BuildOrderSelectArgs();
                if (selected != NULL) {
                    Fragment_Load((((u32)D_84200000 & 0x0FF00000) >> 20) - 0x10, fragment80_ROM_START,
                                  fragment81_ROM_START);
                    state = 6;
                    Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 0x10, fragment11_ROM_START,
                                  fragment12_ROM_START);
                    Fragment_LoadAndCall((((u32)D_81400000 & 0x0FF00000) >> 20) - 0x10, fragment12_ROM_START,
                                         fragment13_ROM_START, 0, selected);
                }
                break;
            case 6:
                Audio_SelectStageAudioConfig(BattleSetup_GetStage());
                Audio_SetModeBlocking(8, func_8006A51C(BattleSetup_GetRules()), 0xB);
                func_800355E4(0x5A);
                Fragment_Load((((u32)D_81100000 & 0x0FF00000) >> 20) - 0x10, fragment27_ROM_START,
                              fragment28_ROM_START);
                if (Fragment_LoadAndCall((((u32)D_84100000 & 0x0FF00000) >> 20) - 0x10, fragment79_ROM_START,
                                         fragment80_ROM_START, BattleSetup_GetStage(),
                                         BattleSetup_BuildBattleArgs()) == 1) {
                    state = 11;
                } else {
                    state = 8;
                }
                break;
            case 8:
                Audio_SetModeBlocking(0xA, 0, 0);
                if (func_8006C644() != 0) {
                    for (i = 0; i < 2; i++) {
                        func_8006C5AC(i, names[i], sp94[i], sp8C[i]);
                    }
                    state = 11;
                    Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 0x10, fragment20_ROM_START,
                                         fragment21_ROM_START, 2, context->unk_2C);
                }
                break;
        }
        main_pool_pop_state(0x62746C70);
    } while (state != 0);
    func_8006A2EC();
    main_pool_pop_state(0x62747063);
    Game_SetState(2);
}
#else
/*
 * Empty placeholder (padding) function. No caller found in code or data statically.
 */
void func_80069E10(void) {}
/*
 * Empty placeholder (padding) function. No caller found in code or data statically.
 */
void func_80069E10_padding(void) {}
/*
 * Empty placeholder (padding) function. No caller found in code or data statically.
 */
void func_80069E10_padding2(void) {}
/*
 * Empty placeholder (padding) function. No caller found in code or data statically.
 */
void func_80069E10_padding3(void) {}
/*
 * Empty placeholder (padding) function. No caller found in code or data statically.
 */
void func_80069E10_padding4(void) {}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h

// Mobile Stadium (the Japanese version's main menu entry, rebuilt for the US version behind
// gEnhancements.MobileStadium). The mode loop below is the Japanese Game_State18_Run (ROM 0x6B200): modes 4, 5, 6
// and 8 are the Free Battle machine of Game_State16_FreeBattle (team order, battle, results) and mode 11 runs fragment 7.
extern void Fragment_Load(s32, void *, void *);
extern s32 Audio_SetModeBlocking(s32, s32, s32);
extern void Audio_RequestIfChanged(s32);
extern void Audio_SelectStageAudioConfig(u16);
extern void func_80064CB8(s32);
extern void func_80053A50(u8 *, u8 *);
extern s8 *HAL_Strcpy(s8 *, s8 *);
extern void *func_8006C58C(void);
extern u8 *func_8006C644(void);
extern void func_8006C5AC(s32, void *, s32, s32);
extern s32 func_8006ABD8(void *);
extern s32 func_8006AC28(s32);
extern s32 BattleSetup_SetBattleIndex(s32);
extern s32 BattleSetup_GetBattleIndex(void);
extern s32 BattleSetup_SetBattleCount(s32);
extern s32 BattleSetup_GetStageForRoom(u16, s32, s32);
extern s32 BattleSetup_SetStage(s32);
extern s32 func_8006B790(s32);
extern s32 func_8006B7B4(s32);
extern s32 BattleSetup_SetModeCode(u16);
extern s32 BattleSetup_GetRoom(void);
extern void func_8006A2EC(void);
extern s32 BattleSetup_GetRulesForRoom(u16, s32, s32);
extern void func_80068AB0(u32);
extern u8 D_81600000[], D_81800000[], D_81A00000[], D_81400000[], D_82600000[], D_84100000[], D_84200000[], D_84300000[], D_81100000[];
extern u8 fragment3_ROM_START[], fragment4_ROM_START[], fragment5_ROM_START[], fragment7_ROM_START[], fragment8_ROM_START[];
extern u8 fragment11_ROM_START[], fragment11_ROM_END[], fragment12_ROM_START[], fragment13_ROM_START[];
extern u8 fragment20_ROM_START[], fragment21_ROM_START[], fragment27_ROM_START[], fragment28_ROM_START[];
extern u8 fragment79_ROM_START[], fragment80_ROM_START[], fragment81_ROM_START[], fragment82_ROM_START[];

#define MOBILE_FRAGMENT_SLOT(vram) (((((u32)(uintptr_t)(vram)) & 0x0FF00000) >> 20) - 0x10)

// JP 0x8006AA58: the two team parts of the context (the 476-byte parts of a Mobile team record: Fragment7ExportTeam, name
// in the Game Boy character set at +0, trainer ID at +0x24, 60-byte Pokemon from +0x28) in the 0x220-byte form of the
// battle (name and trainer ID from +0, 88-byte Pokemon from +0x10, as the record banks give them). The JP loop has
// 468-byte parts with the Pokemon at +0x20 and so cannot be taken as it is.
extern s8 *GbText_DecodeString(s8 *, u8 *);
extern void func_80051830(u8 *, u8 *);
static void Mobile_ExportTeams(u8 *dst, u8 *src) {
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        Fragment7ExportTeam *part = (Fragment7ExportTeam *)(src + i * 0x1DC);
        u8 *block = dst + i * 0x220;

        GbText_DecodeString((s8 *)block, part->name);
        *(u16 *)(block + 0xC) = part->trainer_id;
        for (j = 0; j < 6; j++) {
            func_80051830(block + 0x10 + j * 0x58, (u8 *)&part->entries[j]);
        }
    }
}

// JP 0x8006AB34: the two 0x220-byte teams fragment 7 returned, into the 0x440 block of the battle.
static void Mobile_ImportTeams(u8 *dst, u8 **blocks) {
    s32 i;

    for (i = 0; i < 2; i++) {
        memcpy(dst + i * 0x220, blocks[i], 0x220);
    }
}

// JP 0x8006AD50: runs fragment 7 (the record banks) and sets up the battle it asks for. Returns the next mode: 4 to
// battle, 0 to leave.
static s32 Mobile_RunSelection(SceneContext69650 *ctx, u8 teams[2][22], s32 a[2], s32 b[2], u8 *config) {
    Fragment7ResumePanel *panel;
    BattleRules *rules;
    u8 *blocks[2];
    SceneConfig69650 setup;
    s32 next;
    s32 kind;
    s32 value;
    s32 i;
    s32 j;

    value = 0;
    rules = main_pool_alloc(sizeof(BattleRules), 0);
    panel = main_pool_alloc(sizeof(Fragment7ResumePanel), 0);
    setup = *(SceneConfig69650 *)&D_8009DF30; // PORT: as func_80068B78 does
    for (i = 0; i < 2; i++) {
        blocks[i] = main_pool_alloc(0x220, 0);
    }
    Audio_SetModeBlocking(7, 0, 0);
    Audio_RequestIfChanged(0x41);
    Fragment_Load(MOBILE_FRAGMENT_SLOT(D_81A00000), fragment3_ROM_START, fragment4_ROM_START);
    Fragment_Load(MOBILE_FRAGMENT_SLOT(D_81600000), fragment11_ROM_START, fragment12_ROM_START);
    Fragment_Load(MOBILE_FRAGMENT_SLOT(D_81800000), fragment4_ROM_START, fragment5_ROM_START);
    if (panel != NULL) {
        _bzero(panel, sizeof(*panel));
        panel->teams = ctx->unk_20;
        panel->blocks[0] = blocks[0];
        panel->blocks[1] = blocks[1];
        panel->rules = rules;
        memcpy(&panel->settings, config, 31);
    }
    Fragment_LoadAndCall(MOBILE_FRAGMENT_SLOT(0x83000000u), fragment7_ROM_START, fragment8_ROM_START, 0, (uintptr_t)panel);
    memcpy(config, &panel->settings, 31);
    switch (panel->changed) {
    case 0:
        next = 0;
        kind = 0;
        break;
    case 1:
        next = 4;
        kind = 1;
        value = 2;
        setup.unk_04 = 1;
        break;
    case 2:
        next = 4;
        kind = 2;
        setup.unk_04 = -1;
        break;
    case 3:
        next = 4;
        kind = 3;
        setup.unk_04 = -1;
        break;
    default:
        next = 0;
        kind = 0;
        break;
    }
    if (next == 0) {
        return 0;
    }
    func_8006ABD8(&setup);
    func_8006B790(value);
    ctx->unk_34->unk_00 = BattleSetup_AllocEventBattleSides();
    if (kind == 1 || kind == 2) {
        for (i = 0; i < 2; i++) {
            u8 *record = ctx->unk_20 + i * 0x1DC;

            HAL_Strcpy((s8 *)teams[i], (s8 *)(record + 13));
            a[i] = record[11];
            b[i] = record[12];
        }
        {
            u16 mode = *(u16 *)(ctx->unk_20 + 0x488);
            u16 variant = *(u16 *)(ctx->unk_20 + 0x48A);

            BattleSetup_SetModeCode((mode & 0xFF) | 0x700);
            BattleSetup_SetRoom(variant);
            if ((mode & 0xFF) == 0x10) {
                BattleSetup_SetCustomRules(ctx->unk_20 + 0x424);
            } else {
                BattleSetup_SetRules(BattleSetup_GetRulesForRoom(mode, variant, 0));
            }
        }
        Mobile_ExportTeams((u8 *)ctx->unk_34->unk_00, ctx->unk_20);
    } else {
        for (i = 0; i < 2; i++) {
            a[i] = 0x40;
            if (i == 0) {
                b[i] = panel->flag != 0 ? 0 : 1;
            } else {
                b[i] = 1;
            }
        }
        // JP 0x8006A990 is this US function with the Mobile mode (0x7xx) for 0x2xx
        func_80068AB0(rules->unk_34);
        BattleSetup_SetModeCode((BattleSetup_GetModeCode() & 0xFF) | 0x700);
        func_80064CB8(0);
        func_80064CD0(panel->unk_18);
        if (rules->unk_34 != 0xE) {
            BattleSetup_SetRules(rules->unk_34);
        } else {
            BattleSetup_SetCustomRules(rules);
        }
        Mobile_ImportTeams((u8 *)ctx->unk_34->unk_00, blocks);
    }
    func_8006B7B4(kind);
    BattleSetup_LoadTeamEntrySides(ctx->unk_34->unk_00, 1);
    ctx->unk_34->unk_00 = NULL;
    (void)j;
    return next;
}

void Game_State18_Run(void) {
    u8 config[31];
    u8 teams[2][22];
    s32 a[2];
    s32 b[2];
    s32 i;
    s32 mode;
    SceneContext69650 *ctx;

    if (!Port_Enh_MobileStadiumEnabled()) {
        u8 sp1C[0x7C];
        _bzero(sp1C, 0x1F);
        main_pool_push_state(0x62747063);
        main_pool_pop_state(0x62747063);
        Game_SetState(2);
        return;
    }
    mode = 11;
    _bzero(config, 31);
    main_pool_push_state(0x62747063);
    ctx = BattleScene_ResetParticipantModelFlags(0);
    BattleSetup_SetModeCode(2);
    BattleSetup_CreateEventBattleBlock();
    func_8006AC28(0);
    BattleSetup_SetBattleCount(1);
    _bzero(teams, sizeof(teams));
    for (i = 0; i < 2; i++) {
        a[i] = -1;
        b[i] = -1;
    }
    do {
        main_pool_push_state(0x62746C70);
        switch (mode) {
        case 11:
            mode = Mobile_RunSelection(ctx, teams, a, b, config);
            break;
        case 4:
            mode = 5;
            Audio_SetModeBlocking(9, 0, 0);
            if (func_8006C58C() != 0) {
                for (i = 0; i < 2; i++) {
                    func_8006C5AC(i, teams[i], a[i], b[i]);
                }
                Fragment_Load(MOBILE_FRAGMENT_SLOT(D_84300000), fragment81_ROM_START, fragment82_ROM_START);
                Fragment_LoadAndCall(MOBILE_FRAGMENT_SLOT(D_82600000), fragment20_ROM_START, fragment21_ROM_START, 1,
                                     (uintptr_t)ctx->unk_2C);
                BattleSetup_SetBattleIndex(*(s16 *)((u8 *)ctx->unk_2C + 0x88));
                BattleSetup_SetBattleCount(*(s16 *)((u8 *)ctx->unk_2C + 0x8A));
                if (ctx->unk_1B != 3) {
                    BattleSetup_SetStage(BattleSetup_GetStageForRoom(*(u16 *)(ctx->unk_20 + 0x488), *(u16 *)(ctx->unk_20 + 0x48A), BattleSetup_GetBattleIndex()));
                } else {
                    u16 code = BattleSetup_GetModeCode();

                    BattleSetup_SetStage(BattleSetup_GetStageForRoom(code, BattleSetup_GetRoom(), BattleSetup_GetBattleIndex()));
                }
            }
            break;
        case 5: {
            void *selected = BattleSetup_BuildOrderSelectArgs();

            if (selected != NULL) {
                mode = 6;
                Fragment_Load(MOBILE_FRAGMENT_SLOT(D_84200000), fragment80_ROM_START, fragment81_ROM_START);
                Fragment_Load(MOBILE_FRAGMENT_SLOT(D_81600000), fragment11_ROM_START, fragment11_ROM_END);
                Fragment_LoadAndCall(MOBILE_FRAGMENT_SLOT(D_81400000), fragment12_ROM_START, fragment13_ROM_START, 0,
                                     (uintptr_t)selected);
            }
            break;
        }
        case 6: {
            s32 value;

            Audio_SelectStageAudioConfig(BattleSetup_GetStage());
            Audio_SetModeBlocking(8, func_8006A51C(BattleSetup_GetRules()), 0xB);
            Audio_RequestIfChanged(0x5A);
            Fragment_Load(MOBILE_FRAGMENT_SLOT(D_81100000), fragment27_ROM_START, fragment28_ROM_START);
            value = BattleSetup_GetStage();
            mode = Fragment_LoadAndCall(MOBILE_FRAGMENT_SLOT(D_84100000), fragment79_ROM_START, fragment80_ROM_START, value,
                                        (uintptr_t)BattleSetup_BuildBattleArgs()) == 1 ? 11 : 8;
            break;
        }
        case 8:
            Audio_SetModeBlocking(0xA, 0, 0);
            if (func_8006C644() != NULL) {
                mode = 11;
                for (i = 0; i < 2; i++) {
                    func_8006C5AC(i, teams[i], a[i], b[i]);
                }
                Fragment_LoadAndCall(MOBILE_FRAGMENT_SLOT(D_82600000), fragment20_ROM_START, fragment21_ROM_START, 2,
                                     (uintptr_t)ctx->unk_2C);
            }
            break;
        default:
            break;
        }
        main_pool_pop_state(0x62746C70);
    } while (mode != 0);
    func_8006A2EC();
    main_pool_pop_state(0x62747063);
    Game_SetState(2);
}
#endif
