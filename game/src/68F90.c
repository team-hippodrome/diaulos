#include "global.h"
#include "68F90.h"
#include "3280.h"
#include "65820.h"
#include "26CC0.h"
#include "35D60.h"
#include "517E0.h"
#include "615D0.h"


/*
 * Selects a 16-bit id and a level from the high halfword of arg0: 0x30000 -> 0x100, 0x20000 -> 0x101,
 * 0x40000 -> 0x102 (level 1-3 for low halfword 0-2; other low halfwords keep level 4), 0x10000 -> 0x103, 0x50000 -> 0x110. Default id 0xFFFF,
 * level 4. Passes the pair to BattleSetup_SetModeCode and BattleSetup_SetRoom.
 * Called by Game_State13_EventBattle (same file).
 * pj64 (Dec 20 hunt on a382167): hit configuring a 2P Event Battle, called from Game_State13_EventBattle+0x184.
 */
void func_80068390(s32 arg0) {
    u16 var_a1;
    s16 var_a2;

    var_a1 = 0xFFFF;
    var_a2 = 4;
    switch (arg0 & 0xFFFF0000) {
        case 0x30000:
            var_a1 = 0x100;
            break;
        case 0x20000:
            var_a1 = 0x101;
            break;
        case 0x40000:
            var_a1 = 0x102;
            switch (arg0 & 0xFFFF) {
                case 0:
                    var_a2 = 1;
                    break;
                case 1:
                    var_a2 = 2;
                    break;
                case 2:
                    var_a2 = 3;
                    break;
                case 3:
                    break;
            }
            break;
        case 0x10000:
            var_a1 = 0x103;
            break;
        case 0x50000:
            var_a1 = 0x110;
            break;
    }
    BattleSetup_SetModeCode(var_a1);
    BattleSetup_SetRoom(var_a2);
}
extern void Save_EnsureBankLoaded(s32);
/*
 * If the flag byte at unk_423 of the scene sub-context (SceneContext68F90 unk_20) is nonzero, stores BattleSetup_GetModeCode and
 * BattleSetup_GetRoom in unk_488 and unk_48A, loads asset 0x1A through Deck_Open, runs func_8006249C and Deck_Close, and
 * returns 1. Otherwise returns 0.
 * Called by Game_State13_EventBattle (same file).
 * pj64 (Dec 20 hunt on a382167): hit after finishing a 2P Event Battle, called from Game_State13_EventBattle+0x49C.
 */
// PORT: Deck_WriteEntries is declared in 615D0.h
s32 func_80068464(u8 *arg0) {
    u8 *temp_s0;
    u8 *temp_v0;
    void *sp24;
    s32 result;

    temp_s0 = *(u8 **)(arg0 + 0x20);
    result = 0;
    if (temp_s0[0x423] != 0) {
        *(s16 *)(temp_s0 + 0x488) = BattleSetup_GetModeCode();
        *(s16 *)(temp_s0 + 0x48A) = BattleSetup_GetRoom();
        Save_EnsureBankLoaded(3);
        temp_v0 = Deck_Open(0x1A, 0, 0, 1);
        sp24 = temp_v0;
        Deck_WriteEntries(temp_s0, 1, temp_v0);
        Deck_Close(sp24);
        Save_FlushDirtyBanks();
        result = 1;
    }
    return result;
}

// PORT: D_8009DF20 is declared in a header
extern void func_80068390(s32);
extern s32 func_8006A2EC(void);
extern void Audio_SelectStageAudioConfig(u16);
extern void *func_8006C58C(void);// PORT: as defined in game/src/6AA80.c
extern void *func_8006C644(void);// PORT: as defined in game/src/6AA80.c
extern s32 Audio_SetModeBlocking(s32, s32, s32);
extern void Audio_RequestIfChanged(s32);
extern void *Fragment_Load(s32, void *, void *);
// PORT: Fragment_LoadAndCall is declared in port_types.h
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern u8 D_81600000[];
extern u8 fragment11_ROM_START[];
extern u8 fragment12_ROM_START[];
extern u8 fragment82_ROM_START[];
extern u8 fragment82_ROM_START[];
extern u8 fragment27_ROM_START[];

/* Game state 13: Event Battle. Runs the event battle menu (fragment 24), team
 * entry, battle prep, battle order select and the battle engine in a loop. */
void Game_State13_EventBattle(void) {
    s32 state;
    u32 mode;
    SceneContext68F90 *context;
    s32 fragment_a;
    s32 fragment_b;
    s32 value;
    s32 temp_s1;
    s32 temp_s0;
    s32 temp_v0;
    s32 temp_v0_2;
    s32 temp_v0_3;
    SceneConfig68F90 config;
    s32 temp_v0_4;

    config = *(SceneConfig68F90 *)&D_8009DF20;
    mode = 0x10000;
    state = 7;
    main_pool_push_state(0x62747063);
    context = BattleScene_ResetParticipantModelFlags(0);
    BattleSetup_CreateEventBattleBlock();
    func_8006B790(1);
    do {
        main_pool_push_state(0x62746C70);
        switch (state) {
        case 7:
            Audio_SetModeBlocking(7, 0, 0);
            Audio_RequestIfChanged(0x19);
            if (context->unk_34 != NULL) {
                fragment_a = (((u32)D_81700000 & 0x0FF00000) >> 20) - 16;
                fragment_b = (((u32)D_81600000 & 0x0FF00000) >> 20) - 16;
                context->unk_34->unk_00 = BattleSetup_AllocEventBattleSides(); // PORT: typed InitA278
                Fragment_Load(fragment_a, fragment18_ROM_START, fragment19_ROM_START);
                Fragment_Load(fragment_b, fragment11_ROM_START, fragment12_ROM_START);
                mode = Fragment_LoadAndCall((((u32)D_82B00000 & 0x0FF00000) >> 20) - 16,
                                             fragment24_ROM_START, fragment25_ROM_START, mode, (uintptr_t)context->unk_34);
                if (mode == 0) {
                    state = 0;
                } else {
                    state = 4;
                    func_80068390(mode);
                    if ((BattleSetup_GetModeCode() & 0xFF) != 0x10) {
                        temp_s1 = BattleSetup_GetModeCode() & 0xFFFF;
                        temp_s0 = BattleSetup_GetRoom();
                        BattleSetup_SetRules(BattleSetup_GetRulesForRoom(temp_s1 & 0xFFFF, temp_s0, BattleSetup_IsRound2()));
                    } else {
                        BattleSetup_SetCustomRules(&context->unk_34->rules);
                    }
                    func_8006ABD8(&config);
                    func_8006AC28(0);
                }
                BattleSetup_LoadTeamEntrySides(context->unk_34->unk_00, (BattleSetup_GetModeCode() & 0xFF) != 2);
                context->unk_34->unk_00 = NULL;
            } else {
                state = 0;
            }
            break;
        case 4:
            Audio_SetModeBlocking(9, 0, 0);
            state = 5;
            if (func_8006C58C() != 0) {
                Fragment_Load((((u32)D_84300000 & 0x0FF00000) >> 20) - 16, fragment81_ROM_START, fragment82_ROM_START);
                Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 16,
                                     fragment20_ROM_START, fragment21_ROM_START, 1, (uintptr_t)context->unk_2C);
                BattleSetup_SetBattleIndex(*(s16 *)((u8 *)context->unk_2C + 0x88));
                BattleSetup_SetBattleCount(*(s16 *)((u8 *)context->unk_2C + 0x8A));
                temp_s1 = BattleSetup_GetModeCode() & 0xFFFF;
                temp_s0 = BattleSetup_GetRoom();
                BattleSetup_SetStage(BattleSetup_GetStageForRoom(temp_s1 & 0xFFFF, temp_s0, BattleSetup_GetBattleIndex()));
            }
            break;
        case 5: {
            void *selected = BattleSetup_BuildOrderSelectArgs();
            if (selected != NULL) {
                Fragment_Load((((u32)D_84200000 & 0x0FF00000) >> 20) - 16, fragment80_ROM_START, fragment81_ROM_START);
                fragment_b = (((u32)D_81600000 & 0x0FF00000) >> 20) - 16;
                Fragment_Load(fragment_b, fragment11_ROM_START, fragment11_ROM_END);
                if (Fragment_LoadAndCall((((u32)D_81400000 & 0x0FF00000) >> 20) - 16, fragment12_ROM_START, fragment13_ROM_START, 0, (uintptr_t)selected) != 1) {
                    state = 3;
                } else {
                    state = 6;
                }
            }
            break;
        }
        case 6:
            if (context->unk_34->value4 != 0) { // PORT: typed
                context->unk_1C->unk_9C0 = context->unk_34->value6;
                context->unk_1C->unk_9C1 = context->unk_34->value8;
            } else {
                context->unk_1C->unk_9C0 = 0;
                context->unk_1C->unk_9C1 = 0;
            }
            state = 8;
            Audio_SelectStageAudioConfig((u16) BattleSetup_GetStage());
            Audio_SetModeBlocking(8, func_8006A51C(BattleSetup_GetRules()), 0xB);
            Audio_RequestIfChanged(0x5A);
            fragment_a = (((u32)D_81100000 & 0x0FF00000) >> 20) - 16;
            Fragment_Load(fragment_a, fragment27_ROM_START, fragment28_ROM_START);
            fragment_b = (((u32)D_84100000 & 0x0FF00000) >> 20) - 16;
            value = BattleSetup_GetStage();
            Fragment_LoadAndCall(fragment_b, fragment79_ROM_START, fragment80_ROM_START, value, (uintptr_t)BattleSetup_BuildBattleArgs());
            func_80068464((u8 *)context);
            break;
        case 8:
            Audio_SetModeBlocking(0xA, 0, 0);
            if (func_8006C644() != 0) {
                Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 16,
                                     fragment20_ROM_START, fragment21_ROM_START, 2, (uintptr_t)context->unk_2C);
                state = 7;
            }
            break;
        }
        main_pool_pop_state(0x62746C70);
    } while (state != 0);
    func_8006A2EC();
    main_pool_pop_state(0x62747063);
    Game_SetState(2);
}
