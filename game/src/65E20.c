#include "global.h"
#include "DiaulosPort.h"
#include "65E20.h"
#include "6AA80.h" // PORT: unk_D_8009DF70_1C, BattleRules


/* mkdraft:Title_RunSceneCommand begin */
// PORT: D_82900000 is declared in a header
extern u8 D_82E00000[];
extern u8 D_83400000[];
extern u8 D_87F00000[];
extern u8 fragment4_ROM_START[];
extern u8 fragment27_ROM_START[];
extern u8 fragment67_ROM_START;
extern u8 fragment68_ROM_START;
extern SceneFragmentEntry Fragment_Load(s32, u8 *, u8 *);
// PORT: Fragment_LoadAndCall is declared in port_types.h
// PORT: main_pool_alloc is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void Audio_ResetModeSelector(void);
extern s32 Audio_SetModeBlocking(s32, s32, s32);
extern void Audio_SelectStageAudioConfig(u16);
extern void Audio_RequestIfChanged(s32);
extern s32 Game_SetState(s32);


void Title_RunSceneCommand(u32 arg0, s32 arg1) {
    /* FAKE: single-use pointer copy. It claims a 4-byte home in this frame; without it the
       frame shifts and the diff scores 60. */
    u8 *D_81100000_ptr = D_81100000;
    unk_D_8009DF70_1C *sp38; /* PORT: typed. The 0x9DC battle block; unk_9D4 and unk_9D8 are written in case 1 */
    u8 *sp34;       /* main_pool_alloc(0x490) block; +0x3B8 is stored into sp38->unk_9D8 */
    s16 sp30[2];    /* case 11 clears halfword 0, then fragment 58 receives the address */
    s32 sp2C;       /* case 13 clears all 4 bytes, then fragment 66 receives the address */
    s16 sp24[3];    /* case 18 sets 1, 1, 0, then fragment 1 receives the address */
    unk_8006C714_result *temp_v0; // PORT: a pointer

    main_pool_push_state(0x64627567);
    switch (arg0) {
    case 0:
        Game_SetState(0xC);
        break;
    case 1:
        Audio_SelectStageAudioConfig((u16) arg1);
        Audio_SetModeBlocking(8, 0, 1);
        Audio_RequestIfChanged(3);
        sp38 = main_pool_alloc(sizeof(unk_D_8009DF70_1C), 0);
        _bzero((void *) sp38, sizeof(unk_D_8009DF70_1C));
        sp34 = main_pool_alloc(0x490, 0);
        _bzero((void *) sp34, 0x490);
        sp38->unk_9D8 = sp34 + 0x3B8;
        sp38->unk_9D4 = BattleRules_GetPreset(0xC);
        Fragment_Load(((u32) ((s32) D_81100000_ptr & 0x0FF00000) >> 20) - 0x10,
            fragment27_ROM_START, fragment28_ROM_START);
        Fragment_LoadAndCall(((u32) ((s32) D_84100000 & 0x0FF00000) >> 20) - 0x10,
            fragment79_ROM_START, fragment80_ROM_START, (u32) arg1, (uintptr_t)sp38);
        Audio_SetModeBlocking(1, 0, 0);
        break;
    case 2:
        Game_SetState(5);
        break;
    case 3:
        Game_SetState(6);
        break;
    case 4:
        Game_SetState(8);
        break;
    case 5:
        Game_SetState(9);
        break;
    case 6:
        Game_SetState(0x13);
        break;
    case 7:
        Fragment_Load(((u32) ((s32) D_8AC00000 & 0x0FF00000) >> 20) - 0x10,
            fragment43_ROM_START, fragment44_ROM_START);
        Fragment_LoadAndCall(((u32) ((s32) D_8AE00000 & 0x0FF00000) >> 20) - 0x10,
            fragment46_ROM_START, fragment47_ROM_START, 0U, 0U);
        break;
    case 8:
        Game_SetState(0xA);
        break;
    case 9:
        Game_SetState(4);
        break;
    case 10:
        Audio_SetModeBlocking(2, 0, 0);
        Fragment_LoadAndCall(((u32) ((s32) &D_82900000 & 0x0FF00000) >> 20) - 0x10,
            &fragment67_ROM_START, &fragment68_ROM_START, 4U, 0U);
        break;
    case 11:
        Audio_SetModeBlocking(0xC, 0, 0);
        Fragment_Load(((u32) ((s32) D_87F00000 & 0x0FF00000) >> 20) - 0x10,
            fragment64_ROM_START, fragment65_ROM_START);
        sp30[0] = 0;
        Fragment_LoadAndCall(((u32) ((s32) &D_83400000 & 0x0FF00000) >> 20) - 0x10,
            fragment58_ROM_START, fragment59_ROM_START, 0U, (uintptr_t)sp30);
        break;
    case 12:
        Audio_SetModeBlocking(0xA, 0, 0);
        temp_v0 = BattleSetup_CreateDemoSceneArgs();
        if (temp_v0 != NULL) {
            Fragment_LoadAndCall(((u32) ((s32) &D_82900000 & 0x0FF00000) >> 20) - 0x10,
                &fragment67_ROM_START, &fragment68_ROM_START, 1U, (uintptr_t)temp_v0);
        }
        break;
    case 13:
        _bzero(&sp2C, 4);
        Audio_SetModeBlocking(0xD, 0, 0);
        Port_ForceClassicAspect(1); // PORT: the credits are always shown 4:3, as in Game_RunEnding
        Fragment_LoadAndCall(((u32) ((s32) &D_82E00000 & 0x0FF00000) >> 20) - 0x10,
            fragment66_ROM_START, &fragment67_ROM_START, 0U, (uintptr_t) &sp2C);
        Port_ForceClassicAspect(0);
        break;
    case 14:
        Game_SetState(0x12);
        break;
    case 15:
        Audio_SetModeBlocking(0xD, 0, 0);
        Port_ForceClassicAspect(1); // PORT: the ending's parade is always shown 4:3, as in Game_RunEnding
        Fragment_LoadAndCall(((u32) ((s32) &D_82900000 & 0x0FF00000) >> 20) - 0x10,
            &fragment67_ROM_START, &fragment68_ROM_START, 2U, 0U);
        Port_ForceClassicAspect(0);
        break;
    case 16:
        Audio_SetModeBlocking(7, 0, 0);
        Fragment_LoadAndCall(((u32) ((s32) &D_82900000 & 0x0FF00000) >> 20) - 0x10,
            &fragment67_ROM_START, &fragment68_ROM_START, 3U, 0U);
        break;
    case 17:
        Audio_SetModeBlocking(0xC, 0, 0);
        Fragment_Load(((u32) ((s32) D_81A00000 & 0x0FF00000) >> 20) - 0x10,
            fragment3_ROM_START, fragment4_ROM_START);
        Fragment_Load(((u32) ((s32) D_87F00000 & 0x0FF00000) >> 20) - 0x10,
            fragment64_ROM_START, fragment65_ROM_START);
        Fragment_LoadAndCall(((u32) ((s32) D_83300000 & 0x0FF00000) >> 20) - 0x10,
            fragment57_ROM_START, fragment58_ROM_START, 0U, 0U);
        break;
    case 18:
        sp24[0] = 1;
        sp24[1] = 1;
        sp24[2] = 0;
        Audio_ResetModeSelector();
        Audio_SetModeBlocking(0xA, 0, 0);
        Fragment_Load(((u32) ((s32) D_87F00000 & 0x0FF00000) >> 20) - 0x10,
            fragment64_ROM_START, fragment65_ROM_START);
        Fragment_LoadAndCall(((u32) ((s32) D_83500000 & 0x0FF00000) >> 20) - 0x10,
            fragment1_ROM_START, fragment2_ROM_START, 0U, (uintptr_t) sp24);
        break;
    }
    main_pool_pop_state(0x64627567);
}
/* mkdraft:Title_RunSceneCommand end */

extern s32 Audio_SetModeBlocking(s32, s32, s32);
extern void Audio_RequestIfChanged(s32);
// PORT: Fragment_LoadAndCall is declared in port_types.h
extern u8 fragment17_ROM_START;
extern int Port_BootSceneCommand(unsigned *command); // PORT: PORT_BOOT_SCENE (src/port/boot_scene.cpp)
s32 Game_RunTitleScreen(void) {
    unsigned bootCommand; // PORT
    Audio_SetModeBlocking(1, 0, 0);
    // PORT: PORT_BOOT_SCENE=scene:<case>[:<arg>]: the command the title screen would return, without the title screen
    if (Port_BootSceneCommand(&bootCommand)) {
        return (s32)bootCommand;
    }
    Audio_RequestIfChanged(0x24);
    return Fragment_LoadAndCall(((u32)((s32)&D_82000000 & 0x0FF00000) >> 20) - 0x10,
        &fragment16_ROM_START, &fragment17_ROM_START, 0, 0);
}

extern unk_D_8009DEA4 D_8009DEA4;

void Title_RunDemoBattle(u32 arg0) {
    unk_D_8009DF70_1C *record; // PORT: typed (0x9DC on the N64)
    u8 *buffer;
    s32 selection;
    unk_D_8009DEA4 choices = D_8009DEA4;

    buffer = (u8 *)main_pool_alloc(1168, 0);
    _bzero(buffer, 1168);
    record = main_pool_alloc(sizeof(unk_D_8009DF70_1C), 0);
    _bzero(record, sizeof(unk_D_8009DF70_1C));
    record->unk_9C3 = 1;
    record->unk_9D8 = buffer + 952;
    record->unk_9D4 = BattleRules_GetPreset(12);
    selection = choices.values[arg0 % 6U];
    Audio_SelectStageAudioConfig(selection);
    Audio_SetModeBlocking(8, 19, 0);
    Audio_RequestIfChanged(90);
    Fragment_Load(((u32)((s32)D_81100000 & 0x0FF00000) >> 20) - 16,
        fragment27_ROM_START, fragment28_ROM_START);
    Fragment_Load(((u32)((s32)D_84400000 & 0x0FF00000) >> 20) - 16,
        fragment86_ROM_START, fragment87_ROM_START);
    Fragment_LoadAndCall(((u32)((s32)D_84100000 & 0x0FF00000) >> 20) - 16,
        fragment79_ROM_START, fragment80_ROM_START, selection, (uintptr_t)record);
}

extern void Audio_ResetRequestId(void);
extern void Game_State10_MiniGames(s32);
void Title_RunAttractDemo(u32 arg0) {
    s32 temp_v0;
    temp_v0 = arg0 & 1;
    switch (temp_v0) {
    case 0:
        Title_RunDemoBattle(arg0 >> 1);
        Audio_ResetRequestId();
        return;
    case 1:
        Audio_SetModeBlocking(6, 0, 0);
        Game_State10_MiniGames(1);
        Audio_ResetRequestId();
        if (((arg0 >> 1) % 3U) == 2) {
            Audio_SetModeBlocking(0, 0, 0);
            Game_State17_Boot();
        }
        return;
    }
}

extern s32 Game_GetState(void);

void Game_State01_TitleLoop(void) {
    u16 iteration = 0;
    u32 command;
    u32 high_byte;
    u32 middle_byte;
    u32 low_byte;

    while (Game_GetState() == 1) {
        command = Game_RunTitleScreen();
        low_byte = command & 0xFF;
        middle_byte = (command >> 8) & 0xFF;
        high_byte = (command >> 16) & 0xFF;
        D_8009DEA0 = high_byte;
        main_pool_push_state('loop');
        switch (low_byte) {
        case 2:
            Title_RunSceneCommand(middle_byte, high_byte);
            Audio_ResetRequestId();
            break;
        case 1:
            Title_RunAttractDemo(iteration);
            iteration++;
            break;
        default:
            Game_SetState(2);
            break;
        }
        main_pool_pop_state('loop');
    }
}

// PORT: D_82900000 is declared in a header
extern u8 fragment15_ROM_START;
extern u8 fragment67_ROM_START;
extern u8 fragment68_ROM_START;
extern void Port_BootSceneApply(void); // PORT: PORT_BOOT_SCENE (src/port/boot_scene.cpp)
void Game_State17_Boot(void) {
    Fragment_LoadAndCall(((u32)((s32)&D_83F00000 & 0x0FF00000) >> 20) - 0x10,
        &fragment15_ROM_START, &fragment16_ROM_START, 0, 0);
    Fragment_LoadAndCall(((u32)((s32)&D_82900000 & 0x0FF00000) >> 20) - 0x10,
        &fragment67_ROM_START, &fragment68_ROM_START, 0, 0);
    Game_SetState(1);
    Port_BootSceneApply(); // PORT: PORT_BOOT_SCENE: the first boot goes on into the requested scene
}
