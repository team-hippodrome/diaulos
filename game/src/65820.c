#include "global.h"
#include "DiaulosPort.h" // PORT: a Game Boy save another program changed
#include "65820.h"
#include "36220.h"
#include "4AAD0.h"
#include "517E0.h"
#include "56F90.h"
#include "65E20.h"
#include "6670.h"
#include "667B0.h"
#include "66990.h"
#include "66B50.h"
#include "66DF0.h"
#include "672F0.h"
#include "674C0.h"
#include "674D0.h"
#include "67F00.h"
#include "68F90.h"
#include "69650.h"
#include "69F70.h"
#include "6AA10.h"
#include "6DEC0.h"
#include "72C30.h"
#include "dp_intro.h"
#include "3280.h"
#include "35D60.h"
#include "47580.h"
#include "4C2E0.h"
#include "585D0.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void* Fragment_Load(s32, u8*, u8*);
// PORT: main_pool_try_free is declared in main_pool.h



/* Returns `arg0`, or -16 (no valid state) when the cartridge halfword at ROM
 * offset 0xE38 is not 0x828A while the PI is idle. Game_Thread passes every
 * game state through it. */
s32 Game_CheckRomSignature(s32 arg0) {
    OSIntMask mask = osSetIntMask(OS_IM_NONE);

    // PORT: the PI is never busy here, and the cartridge word is read from the loaded ROM
    if (1) {
        if ((port_rom_read_u32(0xE38) & 0xFFFF) != 0x828A) {
            arg0 = -16;
        }
    }
    osSetIntMask(mask);
    return arg0;
}

/* Returns the active Transfer Pak port D_80128BE0 (0-3), or -1 when none is set. Shared by every mode
 * that reads a Game Boy cartridge (Pokemon Lab, Trade Machine, Mystery Gift, GB Tower). Stadium 1 has the
 * same pair as GbSave_GetActivePort/SetActivePort. */
s32 GbSave_GetActivePort(void) {
    return D_80128BE0;
}

/* Sets the active Transfer Pak port D_80128BE0 to `value` (0-3); returns 0 for an out-of-range port.
 * Counterpart of GbSave_GetActivePort. */
s32 GbSave_SetActivePort(s32 value) { s32 result = 0; if (value >= 0 && value < 4) { D_80128BE0 = value; result = 1; } return result; }


/* Stores `arg0` in D_80128BE8 (read back by func_80064CC4). Game_State02_Run sets it from the area select result (+0x02) before entering state 14;
 * func_80068B78 sets 0. While it is 0, BattleSetup_BuildPrepArgs (mode kinds 0x200/0x500, and 0x700 with +0x1B == 3) copies D_80128BEA into its output
 * at +0xC, otherwise it writes -1; Game_State14_BattleNow turns it into -1 (0) or 1. Its meaning is not established.
 * pj64: not called on the Poke Cup path into battle, so it is not a hook for every route into state 14. */
void func_80064CB8(s32 arg0) {
    D_80128BE8 = arg0;
}


/*
 * Returns the s16 global D_80128BE8.
 * Called by Game_State14_BattleNow (//@src/69F70.c) and BattleSetup_BuildPrepArgs (//@src/6AA80.c).
 */
s16 func_80064CC4(void) {
    return D_80128BE8;
}


/* Stores `arg0` in D_80128BEA (read back by func_80064CDC). Game_State02_Run sets it from the area select result (+0x04) before entering state 14;
 * func_80068B78 sets it from a 2-bit setup field (bf_05). BattleSetup_BuildPrepArgs copies it to its output at +0xC while D_80128BE8 is 0.
 * Its meaning is not established.
 * pj64: not called on the Poke Cup path into battle. */
void func_80064CD0(s32 arg0) {
    D_80128BEA = arg0;
}


/*
 * Returns the s16 global D_80128BEA.
 * Called by BattleSetup_BuildPrepArgs (//@src/6AA80.c).
 */
s16 func_80064CDC(void) {
    return D_80128BEA;
}

void Port_FragmentFree(uintptr_t romStart);
// PORT: arg3/arg4 are pointer-wide: fragment entries receive pointers in them (Game_State02_Run passes &sp30)
s32 Fragment_LoadAndCall(s32 arg0, void* romStart, void* romEnd, uintptr_t arg3, uintptr_t arg4) {
    s32 result;
    S1_FragmentEntry func;

    func = Fragment_Load(arg0, romStart, romEnd);

    result = func(arg3, arg4);

#ifdef PORT_STATIC_FRAGMENTS
    Port_FragmentFree((uintptr_t)romStart); // PORT: func is the statically linked entry, not the loaded image
#else
    main_pool_try_free(func);
#endif

    return result;
}

/* Starts a controller read, waits for it and updates the controller states. */
void Game_ReadInputs(void) { Cont_StartReadInputs(); Cont_ReadInputs(); func_80049ED0(); }

extern void Display_ClearFramebufferLine(s32);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: Fragment_LoadAndCall is declared in port_types.h
void Game_ShutdownAndLoadFragment(s32 arg0, s32 arg1) {
    osViBlack(1U);
    Port_SuspendForChangedSave(arg0); // PORT: the run being played, if it stops because the Game Boy save changed
    GbTower_PowerOffAllPaks();
    Audio_StopProcessing();
    func_80064DF4();
    Display_ClearFramebufferLine(1);
    Display_ApplyPendingVideoMode();
    Display_WaitForFrames(0xA);
    main_pool_pop_state(0x47414D45);
    Fragment_LoadAndCall((((u32) &D_82A00000 & 0x0FF00000) >> 20) - 0x10,
        fragment23_ROM_START, fragment24_ROM_START, (u32) arg0, (u32) arg1);
}

/* Empty. Called before a shutdown by Game_ShutdownAndLoadFragment and the pre-NMI handler. In Stadium 1
 * the same call site reset the 64DD drive.
 * pj64 (Dec 20 hunt on a382167): hit in scene "soft reset prenmi", called from Sched_HandlePreNMI+0x44. */
void func_80064DF4(void) {
}

s32 Game_SetState(s32 value) { s32 result = 0; if (value != D_8009DE94) { D_80128BE4 = D_8009DE94; D_8009DE94 = value; result = 1; } return result; }


s32 Game_GetState(void) {
    return D_8009DE94;
}


/* Returns D_80128BE4, the game state that Game_SetState replaced at its last change. Game_State02_Run checks it for state 1. */
s32 Game_GetPreviousState(void) {
    return D_80128BE4;
}

// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
extern u8 fragment22_ROM_START;
// PORT: the debug menu (jrra's "Pokemon Stadium 2 Debug Menu Patch v1", 2019). The US ROM keeps the debug menu
// (fragment 68) and its tools, but the code that ran the chosen tool is gone. jrra's patch replaces the first
// instruction of Game_State11_Options with a jump to a new driver written over unused libultra code (ROM
// 0x7B4A4-0x7B959, 0x8007A8A4). This is that driver in C, read from the patched ROM. It runs instead of the options
// menu when the ROM carries the patch (Port_DebugMenuEnabled, ROM word 0x65A44) or the "Debug menu" enhancement is on.
typedef struct DebugMenuFragment {
    s32 slot;   // the fragment's segment: ((vram & 0x0FF00000) >> 20) - 0x10
    u32 romStart;
    u32 romEnd;
} DebugMenuFragment;

static const DebugMenuFragment sDebugMenuFragments[] = {
    { 0x70, 0x166040, 0x16D4D0 }, // fragment29 (pokemon_lab_support)
    { 0x7A, 0x1DA2E0, 0x1DC1D0 }, // fragment39 (lab_common_support)
    { 0x7C, 0x1E2E90, 0x1E4D70 }, // fragment41 (debug_clock_editor)
    { 0x7D, 0x1E4D70, 0x1E59F0 }, // fragment42 (debug_item_editor)
    { 0xE0, 0x357D20, 0x358830 }, // fragment68 (debug_menu)
    { 0xE1, 0x358830, 0x35DD90 }, // fragment69 (debug_model_viewer)
    { 0xE2, 0x35DD90, 0x35E900 }, // fragment70 (debug_screen_viewer)
    { 0xE3, 0x35E900, 0x35FC90 }, // fragment71 (debug_backup_editor)
    { 0xE4, 0x35FC90, 0x362890 }, // fragment72 (debug_creating_icon)
    { 0xE5, 0x362890, 0x363590 }, // fragment73 (debug_music_room)
    { 0xE6, 0x363590, 0x364500 }, // fragment74 (debug_trainer_viewer)
    { 0xE7, 0x3667F0, 0x3690C0 }, // fragment76 (debug_ai_editor)
    { 0xE8, 0x3690C0, 0x36DD90 }, // fragment77 (debug_pokemon_editor)
    { 0xE9, 0x36DD90, 0x36F890 }, // fragment78 (debug_gb_sram_editor)
    { 0xEA, 0x364500, 0x3667F0 }, // fragment75 (debug_ogawanoyu)
    { 0xEB, 0x0D0480, 0x0D4C30 }, // fragment9 (debug_registered_pokemon_editor)
    { 0xEC, 0x42F160, 0x4320C0 }, // fragment84 (debug_making_vs)
    { 0xED, 0x4320C0, 0x434720 }, // fragment85 (debug_message_debug)
    { 0xEE, 0x165EC0, 0x166040 }, // fragment28 (room_of_legend)
};

// The debug menu's choices (fragment 68 returns 1-16; 0 leaves): the tool's segment and whether it needs a
// Transfer Pak on controller 1 (otherwise the choice does nothing). 14 has no tool ("Room of Legend").
static const u8 sDebugMenuChoices[16][2] = {
    { 0x00, 0 }, { 0xE1, 0 }, { 0xE2, 0 }, { 0xE8, 0 }, { 0xE9, 1 }, { 0xEA, 0 }, { 0xE7, 0 }, { 0xE3, 0 },
    { 0xE4, 0 }, { 0xE5, 0 }, { 0xE6, 0 }, { 0xEB, 0 }, { 0xEC, 0 }, { 0xED, 0 }, { 0x00, 0 }, { 0x7C, 0 },
};

static const DebugMenuFragment* DebugMenu_FindFragment(s32 slot) {
    u32 i;

    for (i = 0; i < sizeof(sDebugMenuFragments) / sizeof(sDebugMenuFragments[0]); i++) {
        if (sDebugMenuFragments[i].slot == slot) {
            return &sDebugMenuFragments[i];
        }
    }
    return NULL;
}

static void DebugMenu_LoadFragment(s32 slot) {
    const DebugMenuFragment* f = DebugMenu_FindFragment(slot);

    if (f != NULL) {
        Fragment_Load(f->slot, (u8*)(uintptr_t)f->romStart, (u8*)(uintptr_t)f->romEnd);
    }
}

static s32 DebugMenu_RunFragment(s32 slot, s32 arg0, s32 arg1) {
    const DebugMenuFragment* f = DebugMenu_FindFragment(slot);

    if (f == NULL) {
        return 0;
    }
    return Fragment_LoadAndCall(f->slot, (u8*)(uintptr_t)f->romStart, (u8*)(uintptr_t)f->romEnd, arg0, arg1);
}

extern int Port_BootSceneDebugPending(void); // PORT: PORT_BOOT_SCENE=debug:<n> (src/port/boot_scene.cpp)
extern int Port_BootSceneDebugChoice(void); // PORT: PORT_BOOT_SCENE=debug:<n> (src/port/boot_scene.cpp)
extern s32 GbSave_GetPresentPortMask(void); // the controllers with a Game Boy Game Pak in a Transfer Pak (bit 0 = controller 1)
extern s32 Port_DebugMenuEnabled(void);
extern void Audio_RequestIfChanged(s32);
extern s32 Port_DebugMenu_ExtraCount(void); // PORT: the port's own debug menu rows (src/port/debug_menu_extras.c)
extern void Port_DebugMenu_RunExtra(s32 index);

// jrra's driver (0x8007AAD8). (It also tells a development board's host which tool runs, through PI registers at
// 0x18000200 when 0x180002EC reads "UDEV"; a retail cartridge never does, so that is left out.)
static void Game_State11_DebugMenu(void) {
    s32 choice = 0;

    s32 bootChoice = Port_BootSceneDebugChoice(); // PORT: PORT_BOOT_SCENE=debug:<n>: run this tool before the menu first shows

    for (;;) {
        if (bootChoice > 0) {
            choice = bootChoice;
            bootChoice = 0;
        } else {
            Audio_RequestIfChanged(0x29);
            main_pool_push_state(0x6462736C); // 'dbsl'
            choice = DebugMenu_RunFragment(0xE0, choice, 0);
            main_pool_pop_state(0x6462736C);
        }
        if (choice == 0) {
            Game_SetState(2);
            return;
        }
        if (choice < 0) {
            continue;
        }
        if (choice < 16) {
            if (sDebugMenuChoices[choice][0] == 0) {
                continue;
            }
            if (sDebugMenuChoices[choice][1] != 0 && !(GbSave_GetPresentPortMask() & 1)) {
                continue;
            }
            DebugMenu_RunFragment(sDebugMenuChoices[choice][0], 0, 0);
        } else if (choice > 16) {
            if (choice - 17 < Port_DebugMenu_ExtraCount()) { // PORT: a row the port adds (choice 17 + i)
                Port_DebugMenu_RunExtra(choice - 17);
                if (Game_GetState() != 11) { // PORT: the row asked for another state (Options -> title screen)
                    return;
                }
            }
        } else if (choice == 16) {
            // the item editor fills the Game Boy game's item cases: it needs the lab's libraries loaded first
            if (GbSave_GetPresentPortMask() & 1) {
                main_pool_push_state(0x6974656D); // 'item'
                DebugMenu_LoadFragment(0x70);
                DebugMenu_LoadFragment(0x7A);
                DebugMenu_RunFragment(0x7D, 0, 0);
                main_pool_pop_state(0x6974656D);
            }
        }
    }
}

void Game_State11_Options(void) {
    s32 sp24;

    if (Port_DebugMenuEnabled() || Port_BootSceneDebugPending()) { // PORT
        Game_State11_DebugMenu();
        return;
    }

    main_pool_push_state(0x6F70746E);
    sp24 = Fragment_LoadAndCall(((u32) ((s32) &D_82700000 & 0x0FF00000) >> 0x14) - 0x10, &fragment22_ROM_START, fragment23_ROM_START, 0U, 0U);
    main_pool_pop_state(0x6F70746E);
    if (sp24 == 0) {
        Game_SetState(2);
        return;
    }
    Game_SetState(1);
}

extern void Cont_SetupControllers();
void func_80035140(s32 value);
void ResourceManager_LoadBootText(void);
void SceneLoader_StartThread(void);
void func_8006D240(void);
void Game_ThreadInit(void) {
    __osSetFpcCsr(0x01000C01);
    Cont_SetupControllers();
    func_80035140(US_JP(1, 0));
    RomTable_Load();
    ResourceManager_LoadBootText();
    Font_LoadAnkTables();
    SceneLoader_StartThread();
    func_8006D240();
    Game_SetState(0x11);
    D_80128BE0 = -1;
    D_8009DE90 = 0;
    main_pool_push_state(0x47414D45);
}

/* On the first call only: initializes the save data and scans every
 * Transfer Pak port for Game Boy saves. */
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
void Game_InitSavesOnce(void) {
    if (D_8009DE90 == 0) {
        D_8009DE90 = 1;
        SpeciesModel_LoadTable();
        Save_InitAtBoot();
        main_pool_push_state(0x4750414B);
        GbSave_ScanAllPorts();
        main_pool_pop_state(0x4750414B);
    }
}

// PORT: Audio_SetModeBlocking is declared in 35D60.h
extern void Audio_RequestIfChanged(s32);
void Game_Thread(s32 arg0) {
    s32 state;

    Game_ThreadInit();
loop:
    state = Game_CheckRomSignature(D_8009DE94);
    switch (state) {
    case 17: Audio_SetModeBlocking(0, 0, 0); Game_State17_Boot(); break;
    case 1: Game_State01_TitleLoop(); break;
    case 2: Audio_SetModeBlocking(2, 0, 0); Audio_RequestIfChanged(0x25); Game_State02_Run(); break;
    case 3: Audio_SetModeBlocking(2, 0, 0); Audio_RequestIfChanged(0x25); Game_State03_StadiumSelect(); break;
    case 4: Game_State04_GbTower(); break;
    case 5: Audio_SetModeBlocking(3, 0, 0); Audio_RequestIfChanged(8); Game_State05_Run(); Game_SetState(3); break;
    case 6: Game_State06_Academy(); break;
    case 7: Audio_SetModeBlocking(5, 0, 0); Audio_RequestIfChanged(0x29); Game_State07_MyRoom(); break;
    case 8: Game_State08_Stadium(); break;
    case 9: Game_State09_GymLeaderCastle(); break;
    case 10: Audio_SetModeBlocking(6, 0, 0); Game_State10_MiniGames(0); Game_SetState(3); Audio_ResetRequestId(); break;
    case 11: Audio_SetModeBlocking(2, 0, 0); Audio_RequestIfChanged(0x2A); Game_State11_Options(); break;
    case 12: Audio_SetModeBlocking(0x1E, 0, 0); Game_State12_Nop(); break;
    case 13: Game_State13_EventBattle(); break;
    case 14: Game_State14_BattleNow(); break;
    case 15: Game_State15_Run(); break;
    case 16: Game_State16_FreeBattle(); break;
    case 18: Game_State18_Run(); break;
    case 19: Audio_RequestIfChanged(0x44); Game_State19_Run(); Game_SetState(2); break;
    default: break;
    }
    goto loop;
}

/*
 * Empty function. No caller found in code or data statically.
 */
void func_80065210(s32 arg0) { }
