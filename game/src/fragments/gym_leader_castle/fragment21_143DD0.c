#include "global.h"
#include "fragment21.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void Audio_FadeOutMusic(s32);
void Audio_FadeOutAllForStage(s32);
s32 func_82503988(void);
void func_82507BFC(void);
extern void Audio_RequestIfChanged(s32);
#include "4420.h"
#include "65820.h"
#include "6DDA0.h"
#include "78D0.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "3280.h"
#include "47580.h"
#include "4CC20.h"
#include "8470.h"
#include "fragments/battle_setup_ui_support/fragment18.h"
#include "controller.h"
extern void func_800355E4(s32);

extern void func_8004C4B0();
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
void func_82502854(s32 arg0);
s16 func_825028E8(u8 *arg0);
void func_82502EBC(s32 arg0, s32 arg1);
s32 func_82503DDC(void);

s32 func_82503E50(void) { s32 result; result = 0; if (func_82502104() != 0) { if (func_82502114() == 0x201) { result = 2; } else { result = 1; } } return result; }

s32 func_82503E98(void) {
    s32 result = 0;
    if (func_82507CF4() != 0) {
        result = 1;
    }
    return result;
}

s32 func_82503EC8(void) {
    s32 result = 0;
    if (func_82507CF4() != 0) {
        result = 1;
    }
    return result;
}

s32 func_82503EF8(void) {
    s32 result = 0;
    if (func_82507CF4() != 0) {
        result = 1;
    }
    return result;
}

s32 func_82503F28(s32 arg0, s32 arg1) {
    // PORT: the N64's function static D_82508F78 is gCastle.unk_10..blinkCount (D_82508F78..D_82508F7E).
    s32 state = arg0;
    CastleMenuConfig *a2 = gCastle.config;
    CastleMenuEntry *rec;
    CastleSlot *a1;

    switch (arg0) {
        case 0:
            if (StageContext_GetFadeMode() == 0) {
                if (func_82502E60(gCastle.menuKind, gCastle.cursor, D_82508680->value4, gCastleSlots,
                                  CASTLE_SAVE_MENU2_FLAGS(&gCastle)) == 0) {
                    state = 2;
                    func_82507AF4();
                    if (arg1 == 0) {
                        func_81700C0C(0);
                    }
                    gCastle.unk_16 = 1;
                } else {
                    state = 1;
                    gCastle.waitTimer = 0;
                    gCastle.blinkCount = 0;
                }
            }
            break;

        case 1:
            gCastle.waitTimer++;
            if (gCastle.waitTimer >= Display_GetRefreshRate() / 2 + 10) {
                gCastle.waitTimer = 0;
                gCastle.blinkCount = 0;
                state = 2;
                // N64: menuKind read as ((s16 *)&D_82508F78)[-8].
                if (!(gCastle.menuKind == 1 && a2->entries[gCastle.cursor].trainerId == 0xE)) {
                    func_82507AF4();
                    if (arg1 == 0) {
                        func_81700C0C(0);
                    }
                }
                gCastle.unk_16 = 1;
            }
            break;

        case 2:
            arg1 = func_82503988();
            if (arg1 != 0) {
                switch ((u32)arg1) {
                    case -1:
                        state = 8;
                        gCastleScreen.result_index = -1;
                        StageContext_SetClearColor(0xFFFF);
                        StageFade_StartFromTransparent(5);
                        Audio_FadeOutAllForStage(0xF);
                        goto end;
                    case -2:
                        state = 3;
                        gCastleScreen.result_index = -1;
                        gCastle.paused = 1;
                        break;
                    case -3:
                        state = 4;
                        gCastleScreen.result_index = -1;
                        break;
                    case -4:
                        state = 6;
                        break;
                    default:
                        rec = &a2->entries[arg1 - 1];
                        gCastleScreen.result_index = rec->id - 1;
                        a1 = &gCastleSlots[arg1 - 1];
                        if (a2->unk_08 == 0 && a1->trainerData[0] == 1) {
                            state = 7;
                            func_82507BFC();
                            Audio_PlayCue(0x8D);
                            Audio_FadeOutMusic(Display_GetRefreshRate());
                            goto end;
                        }
                        state = 5;
                        func_825038A4(a1);
                        if (rec->unk_24 != -1) {
                            func_82507B6C(0x31, rec->unk_24);
                        } else {
                            func_82507B6C(0x29, func_825028E8(a1->trainerData));
                        }
                        Audio_PlayCue(0x8C);
                        gCastle.unk_06 = 0;
                        break;
                }
            }
            break;

        // PORT: the decomp's case labels 3 to 6 do not match the retail jump table (jtbl_82508CD0, kept in the
        // fragment's data blob, so the decomp build still matches): states 3, 4, 5, 6 run the code it labelled
        // 6, 5, 3, 4. Checked in ares: after A on a trainer (state 5) the game waits for A/B in func_82503DDC.
        case 3:
            if (func_82503EF8() != 0) {
                state = 9;
            }
            break;

        case 4:
            if (func_82503EC8() != 0) {
                state = 9;
            }
            break;

        case 5:
            arg1 = func_82503DDC();
            if (arg1 != 0) {
                if (arg1 != -1) {
                    if (arg1 == 1) {
                        state = 7;
                        func_82507BFC();
                        Audio_PlayCue(0x8D);
                        Audio_FadeOutMusic(Display_GetRefreshRate());
                        goto end;
                    }
                } else {
                    state = 2;
                    gCastle.unk_06 = 1;
                }
            }
            break;

        case 6:
            arg1 = func_82503E50();
            if (arg1 != 0) {
                if (arg1 == 2) {
                    state = 8;
                    gCastleScreen.result_index = -2;
                    StageContext_SetClearColor(0xFFFF);
                    StageFade_StartFromTransparent(5);
                    Audio_FadeOutAllForStage(5);
                    goto end;
                }
                state = 2;
            }
            break;

        case 7:
            if (func_82503E98() != 0) {
                state = 8;
                StageContext_SetClearColor(0xFFFF);
                StageFade_StartFromTransparent(5);
                goto end;
            }
            break;

        case 8:
            if (StageContext_GetFadeMode() == 1) {
                state = 9;
            }
            break;
    }
end:
    return state;
}


// PORT: ResourceManager_Init is declared in port_types.h
extern void func_8004C4B0();
extern void func_8004C398();
extern void StageLoader_EmitSegments();
extern void Fragment21_UpdateContextAndRecords();
s32 func_825043AC(s32 arg0, s32 arg1) {
    s32 state = 0;
    s32 result;

    ResourceManager_Init(0x147);
    func_8004C4B0(0x31);
    func_8004C4B0(0x29);
    func_8004C4B0(0x2A);
    func_82502EBC(arg0, arg1);
    StageLoader_EmitSegments();
    if (StageContext_GetFadeMode() != 0) {
        StageLoader_RunFrames(2);
        StageFade_StartFromOpaque(5);
    }
    do {
        Game_ReadInputs();
        Fragment21_UpdateContextAndRecords();
        func_8170024C();
        func_8250202C();
        func_82503840();
        state = func_82503F28(state, arg1);
    } while (state != 9);
    StageLoader_WaitForRetrace();
    switch (gCastle.nextMenu) {
        case 1:
        case 2:
        case 3:
        case 4:
            result = gCastle.nextMenu;
            break;
        default:
            result = 5;
            break;
    }
    func_8004C398();
    Audio_PlayCue(0x122);
    return result;
}

// PORT: Fragment_LoadAndCall is declared in port_types.h
// PORT: BattleRules_GetPreset is declared in port_types.h
// PORT: D_82C00000 is declared in a header
extern u8 fragment83_ROM_START;
extern u8 fragment84_ROM_START;

void func_825044D0(void) {
    Fragment_LoadAndCall(((u32) ((s32) &D_82C00000 & 0x0FF00000) >> 0x14) - 0x10, &fragment83_ROM_START, &fragment84_ROM_START, 0x300, (uintptr_t)BattleRules_GetPreset(6));
}

void func_82504524(void) {
    CastleMenuEntry *entry;
    entry = &gCastle.config->entries[gCastle.cursor];
    D_82508680->value0 = gCastle.menuKind;
    switch (D_82508680->value0) {
        case 1:
            D_82508680->value1 = gCastle.cursor;
            if (entry->nextMenu != -1) {
                D_82508680->value1 -= 1;
                if (D_82508680->value1 < 0) {
                    D_82508680->value1 = 0;
                }
            }
            break;
        case 3:
            D_82508680->value2 = gCastle.cursor;
            break;
        case 2:
            D_82508680->value3 = gCastle.cursor;
            break;
    }
}

// Returns D_82508D0E + 1 when it is non-negative, 100 when it is -2 and 0 otherwise.
s32 func_825045EC(void) {
    s32 result = 0;
    s16 *value = &gCastleScreen.result_index;

    if (*value >= 0) {
        result = *value + 1;
    } else if (*value == -2) {
        result = 100;
    }
    return result;
}

extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h
extern void Save_EnsureBankLoaded(s32);
// PORT: StageContext_Activate is declared in port_types.h
extern void func_80047610(void);

extern void Audio_RequestIfChanged(s32);
extern void func_800355E4(s32);

// The fragment's entry (Fragment_LoadAndCall from 67F00.c): arg1 is BattleSetup_CreateGymLeaderCastleArgs's record. PORT: returns
// func_825045EC's result, which the N64 left in v0 (the caller switches on it).
s32 func_82504628(s32 arg0, InitCAE0 *arg1) {
    s32 state;
    s32 prev;
    void *config; // PORT: a pointer (was 32-bit)
    s32 back;

    state = arg1->value0;
    D_82508680 = arg1;
    prev = state;
    main_pool_push_state(0x47594D4C); // 'GYML'
    Gfx_InitDisplayListBuffers(0x10000, 0);
    config = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    Font_Init(28, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    Save_EnsureBankLoaded(3);
    func_82502854(state);
    StageContext_Activate(config);
    StageLoader_WaitForRetrace();
    if (func_8006D268(0x301) != 0) {
        Game_ReadInputs();
        if (D_80087200->buttonsHeld & 0x2000) {
            state = 0;
        }
    }
    do {
        main_pool_push_state(0x6C6F6F70); // 'loop'
        switch (state) {
            case 0:
                Audio_RequestIfChanged(62);
                prev = state;
                state = func_82504BA0(&gCastleScreen, state);
                break;
            case 4:
                func_825044D0();
                state = prev;
                prev = 4;
                break;
            default:
                back = prev == 4;
                prev = state;
                state = func_825043AC(state, back ? 1 : 0);
                func_82504524();
                break;
        }
        main_pool_pop_state(0x6C6F6F70);
    } while (state != 5);
    StageContext_Deactivate();
    func_80047610();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x47594D4C);
    return func_825045EC();
}
