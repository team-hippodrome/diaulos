#include "global.h"
#include "69F70.h"
#include "3280.h"
#include "65820.h"
#include "6AA80.h"
#include "26CC0.h"
#include "35D60.h"
#include "DiaulosPort.h"


extern SceneConfig69900 D_8009DF40;
extern s16 func_80064CC4(void);
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void *func_8006C58C(void);
extern void (*Fragment_Load(s32, u8 *, u8 *))(void);
// PORT: Fragment_LoadAndCall is declared in port_types.h
extern void Audio_SelectStageAudioConfig(u16);
extern void Audio_RequestIfChanged(s32);
extern void *func_8006C644(void);
extern s32 func_8006A328(u16);
extern s32 func_8006A2F8(u16);
extern s32 func_8006A2EC(void);

extern u8 fragment27_ROM_START[];

/* Game state 14 (entered from the main menu areas, result 1): battle setup in
 * mode 0x500, then battle prep, battle order select and the battle engine in a
 * loop until the setup reports the end.
 * pj64 (Dec 20 hunt on a382167): hit entering Battle Now from Area Select, called from Game_Thread+0x1E4. */
void Game_State14_BattleNow(void) {
    u32 state;
    intptr_t temp; // PORT: holds BattleSetup_BuildOrderSelectArgs's pointer, then a result
    SceneContext69900 *context;
    s32 fragment_b;
    s32 pad[4];
    SceneConfig69900 config;

    config = D_8009DF40;
    state = 4;
    main_pool_push_state(0x62747063);
    context = BattleScene_ResetParticipantModelFlags(1);
    BattleSetup_SetModeCode(0x500);
    BattleSetup_SetRules(0xC);
    fragment_b = BattleSetup_GetModeCode() & 0xFFFF;
    BattleSetup_SetTrainerSet((u16)fragment_b, BattleSetup_GetRoom(), BattleSetup_IsRound2());
    config.words[1] = (func_80064CC4() == 0) ? -1 : 1;
    func_8006ABD8(&config);
    func_8006AC28(0);
    do {
        main_pool_push_state(0x62746C70);
        switch (state) {
        case 4:
            Audio_SetModeBlocking(9, 0, 0);
            if (func_8006C58C() != 0) {
                Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 16,
                                     fragment20_ROM_START, fragment21_ROM_START, 1, (uintptr_t)context->unk_2C);
                BattleSetup_SetBattleIndex(*(s16 *)((u8 *)context->unk_2C + 0x88));
                BattleSetup_SetBattleCount(*(s16 *)((u8 *)context->unk_2C + 0x8A));
                fragment_b = BattleSetup_GetModeCode() & 0xFFFF;
                BattleSetup_SetStage(BattleSetup_GetStageForRoom((u16)fragment_b, BattleSetup_GetRoom(), BattleSetup_GetBattleIndex()));
                BattleSetup_ApplyPrepTeams();
                state = 5;
            }
            break;
        case 5:
            temp = (intptr_t)BattleSetup_BuildOrderSelectArgs();
            if (temp != 0) {
                Fragment_Load((((u32)D_84200000 & 0x0FF00000) >> 20) - 16, fragment80_ROM_START, fragment81_ROM_START);
                Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 16, fragment11_ROM_START, fragment12_ROM_START);
                if (Fragment_LoadAndCall((((u32)D_81400000 & 0x0FF00000) >> 20) - 16,
                                         ((u8 *)fragment12_ROM_START), fragment13_ROM_START, 0, (uintptr_t)temp) != 1) {
                    state = 0;
                } else {
                    state = 6;
                }
            }
            break;
        case 6:
            Audio_SelectStageAudioConfig((u16)BattleSetup_GetStage());
            Audio_SetModeBlocking(8, 0, 0x28);
            state = 8;
            Audio_RequestIfChanged(0x5A);
            Fragment_Load((((u32)D_81100000 & 0x0FF00000) >> 20) - 16, fragment27_ROM_START, fragment28_ROM_START);
            Fragment_LoadAndCall((((u32)D_84100000 & 0x0FF00000) >> 20) - 16,
                                 fragment79_ROM_START, fragment80_ROM_START, (u32)BattleSetup_GetStage(), (uintptr_t)BattleSetup_BuildBattleArgs());
            break;
        case 8:
            Audio_SetModeBlocking(10, 0, 0);
            if (func_8006C644() != 0) {
                temp = Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 16,
                                             fragment20_ROM_START, fragment21_ROM_START, 2, (uintptr_t)context->unk_2C);
                func_8006A328(2);
                switch (temp) {
                case 1:
                    state = 4;
                    break;
                case 6:
                    state = 4;
                    func_8006A2F8(2);
                    break;
                default:
                    state = 0;
                    break;
                }
            }
            break;
        }
        main_pool_pop_state(0x62746C70);
    } while (state != 0);
    func_8006A2EC();
    main_pool_pop_state(0x62747063);
    Game_SetState(2);
}

/* Returns state arg0 unchanged unless the PI is idle and the low halfword of cartridge ROM word 0x504 (inside the IPL3
 * boot code; 0xA460 in the retail ROM, from 0x3C01A460) differs, in which case it returns -32. Game_State15_Run passes its
 * after-battle state through it; -32 matches none of its cases, so a ROM with altered boot code hangs there. */
s32 Game_CheckBootCodeForState(s32 arg0) {
    OSIntMask mask = osSetIntMask(OS_IM_NONE);

    // PORT: the PI is never busy here, and the cartridge word is read from the loaded ROM
    if (1) {
        if ((port_rom_read_u32(0x504) & 0xFFFF) != 0xA460) {
            arg0 = -32;
        }
    }
    osSetIntMask(mask);
    return arg0;
}

/* mkdraft:Game_RunEnding begin */
extern s32 Audio_SetModeBlocking(s32, s32, s32);
// PORT: Fragment_LoadAndCall is declared in port_types.h
// PORT: D_82900000 is declared in a header
extern u8 D_82E00000;
extern u8 fragment67_ROM_START[];
extern u8 fragment68_ROM_START[];

/* Runs the ending: the demo scenes fragment in mode 2, then the credits
 * (fragment 66). Returns 1 when the credits finished with a nonzero result. */
s32 Game_RunEnding(void) {
    // FAKE: a one-element array preserves the retail halfword packet stack slot.
    s32 seg1;
    s32 seg2;
    s16 var_v0[1];
    s32 var_v1;

    Audio_SetModeBlocking(0xD, 0, 0);
    // PORT: the parade and the credits are made for the 4:3 picture (models pop in at its sides): always shown 4:3
    Port_ForceClassicAspect(1);
    seg1 = (((u32)&D_82900000 & 0x0FF00000) >> 20) - 16;
    Fragment_LoadAndCall(seg1, fragment67_ROM_START, fragment68_ROM_START, 2, 0);
    var_v0[0] = BattleSetup_IsRound2();
    seg2 = (((u32)&D_82E00000 & 0x0FF00000) >> 20) - 16;
    if (Fragment_LoadAndCall(seg2, fragment66_ROM_START, fragment67_ROM_START, 0, (uintptr_t)var_v0) != 0) {
        var_v1 = 1;
    } else {
        var_v1 = 0;
    }
    Port_ForceClassicAspect(0);
    return var_v1;
}
/* mkdraft:Game_RunEnding end */

extern s32 Audio_SetModeBlocking(s32, s32, s32);
extern void (*Fragment_Load(s32, u8 *, u8 *))(void);
// PORT: Fragment_LoadAndCall is declared in port_types.h
// PORT: D_87F00000 is declared in a header
extern u8 D_83400000;

/* Runs the prize Pokemon award fragment (fragment 58) with the minigame shared
 * library loaded.
 * pj64 (Dec 20 hunt on a382167): hit winning Baton Pass Farfetch'd after beating VS Rival with a Gen 2 Crystal cart team, called from Game_State15_Run+0x49C. */
void Game_RunPrizeAward(void) {
    // FAKE: a one-element array preserves the retail halfword packet stack slot.
    s16 var_v0[1];

    Audio_SetModeBlocking(12, 0, 0);
    var_v0[0] = BattleSetup_IsRound2();
    Fragment_Load((((u32)&D_87F00000 & 0x0FF00000) >> 20) - 16,
                  fragment64_ROM_START, fragment65_ROM_START);
    Fragment_LoadAndCall((((u32)&D_83400000 & 0x0FF00000) >> 20) - 16,
                         fragment58_ROM_START, fragment59_ROM_START, 0, (uintptr_t)var_v0);
}

extern SceneConfig69900 D_8009DF50;
extern s32 func_8006A2EC(void);
extern void Audio_SelectStageAudioConfig(u16);
extern void *func_8006C58C(void);
extern void *func_8006C644(void);
extern s32 Game_CheckBootCodeForState(s32);
extern s32 Audio_SetModeBlocking(s32, s32, s32);
extern void Audio_RequestIfChanged(s32);
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern u8 fragment67_ROM_START[];
extern u8 fragment68_ROM_START[];
extern u8 fragment15_ROM_START[];
extern u8 fragment27_ROM_START[];

/* Game state 15 (Stadium select result 6): battle setup in mode 0x600, opening
 * demo scene, team entry, battle prep, battle order select and the battle
 * engine for each round, then the ending or prize award when it is won. */
void Game_State15_Run(void) {
    s32 state;
    intptr_t temp; // PORT: also holds BattleSetup_BuildTeamEntryArgs's pointer
    intptr_t selected; // PORT: holds BattleSetup_BuildOrderSelectArgs's pointer
    s32 flag;
    SceneContext69900 *context;
    s32 fragment_b;
    s32 temp_v0;
    SceneConfig69900 config;
    s32 temp_v0_2;

    config = D_8009DF50;
    state = 0xE;
    flag = 0;
    main_pool_push_state(0x62747063);
    context = BattleScene_ResetParticipantModelFlags(1);
    BattleSetup_SetModeCode(0x600);
    BattleSetup_SetRules(0xB);
    fragment_b = BattleSetup_GetModeCode() & 0xFFFF;
    BattleSetup_SetTrainerSet((u16)fragment_b, BattleSetup_GetRoom(), BattleSetup_IsRound2());
    func_8006ABD8(&config);
    func_8006AC28(0);
    BattleSetup_SetStage(0x1D);
    do {
        main_pool_push_state(0x62746C70);
        switch (state) {
        case 14:
            temp = (((u32)&D_82900000 & 0x0FF00000) >> 20) - 16;
            Audio_SetModeBlocking(7, 0, 0);
            state = 3;
            Fragment_LoadAndCall(temp, fragment67_ROM_START, fragment68_ROM_START, 3, 0);
            break;
        case 3:
            Audio_SetModeBlocking(7, 0, 0);
            temp = (intptr_t)BattleSetup_BuildTeamEntryArgs();
            if (temp != 0) {
                Fragment_Load((((u32)D_81700000 & 0x0FF00000) >> 20) - 16, fragment18_ROM_START, fragment19_ROM_START);
                Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 16, fragment11_ROM_START, fragment12_ROM_START);
                if (Fragment_LoadAndCall((((u32)D_81300000 & 0x0FF00000) >> 20) - 16,
                                         fragment14_ROM_START, fragment15_ROM_START, 0, (uintptr_t)temp) != 1) {
                    state = 0;
                } else {
                    state = 4;
                }
            }
            break;
        case 4:
            Audio_SetModeBlocking(9, 0, 0);
            state = 5;
            if (func_8006C58C() != 0) {
                Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 16,
                                     fragment20_ROM_START, fragment21_ROM_START, 1, (uintptr_t)context->unk_2C);
                BattleSetup_SetBattleIndex(*(s16 *)((u8 *)context->unk_2C + 0x88));
                BattleSetup_SetBattleCount(*(s16 *)((u8 *)context->unk_2C + 0x8A));
            }
            break;
        case 5:
            selected = (intptr_t)BattleSetup_BuildOrderSelectArgs();
            if (selected != 0) {
                Fragment_Load((((u32)D_84200000 & 0x0FF00000) >> 20) - 16, fragment80_ROM_START, fragment81_ROM_START);
                Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 16, fragment11_ROM_START, fragment11_ROM_END);
                if (Fragment_LoadAndCall((((u32)D_81400000 & 0x0FF00000) >> 20) - 16,
                                         ((u8 *)fragment12_ROM_START), fragment13_ROM_START, 0, (uintptr_t)selected) != 1) {
                    state = 3;
                } else {
                    state = 6;
                }
            }
            break;
        case 6:
            Audio_SelectStageAudioConfig((u16)BattleSetup_GetStage());
            Audio_SetModeBlocking(8, func_8006A51C(BattleSetup_GetRules()), BattleSetup_GetBattleIndex() + 1);
            Audio_RequestIfChanged(0x5A);
            Fragment_Load((((u32)D_81100000 & 0x0FF00000) >> 20) - 16, fragment27_ROM_START, fragment28_ROM_START);
            Fragment_LoadAndCall((((u32)D_84100000 & 0x0FF00000) >> 20) - 16, fragment79_ROM_START, fragment80_ROM_START, (u32)BattleSetup_GetStage(), (uintptr_t)BattleSetup_BuildBattleArgs());
            state = Game_CheckBootCodeForState(8);
            break;
        case 8:
            Audio_SetModeBlocking(0xA, 0, 0);
            if (func_8006C644() != 0) {
                temp = Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 16,
                                             fragment20_ROM_START, fragment21_ROM_START, 2, (uintptr_t)context->unk_2C);
                switch (temp) {
                    case 2:
                        state = 0xF;
                        break;
                    case 3:
                    case 4:
                        state = 3;
                        break;
                    default:
                        state = 0;
                        break;
                }
            }
            break;
        case 15:
            if (Game_RunEnding() != 0) {
                state = 0x10;
            } else {
                state = 0;
                flag = 1;
            }
            break;
        case 16:
            state = 0;
            flag = 1;
            Game_RunPrizeAward();
            break;
        }
        main_pool_pop_state(0x62746C70);
    } while (state != 0);
    func_8006A2EC();
    main_pool_pop_state(0x62747063);
    if (flag != 0) {
        Game_SetState(0x11);
    } else {
        Game_SetState(3);
    }
}
