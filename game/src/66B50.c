#include "global.h"
#include "66B50.h"


extern u8 D_81600000[];
extern u8 D_81800000[];
extern u8 D_82800000[];

extern u8 fragment11_ROM_START[];
extern u8 fragment12_ROM_START[];
extern u8 fragment4_ROM_START[];
extern u8 fragment5_ROM_START[];
extern u8 fragment10_ROM_START[];

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void Fragment_Load(s32, void *, void *);
// PORT: Fragment_LoadAndCall is declared in port_types.h
extern void GbSave_SetActivePort(s32);
extern void Audio_EnableModeFlag(void);
extern void Audio_ResetRequestId(void);
extern void Save_EnsureBankLoaded(s32);
extern void Save_GetGbTowerSettings(void *);
extern void Save_SetGbTowerSettings(void *);
extern void Audio_WaitForPendingTasks(void);
extern void Display_ClearFramebufferLine(s32);
extern void Display_WaitForFrames(s32);
extern void Audio_SetProcessingEnabled(s32);
extern void GbTower_Start(void *);
extern void *GbTower_RecvExitMesg(void);// PORT: as defined in game/src/4F800.c
extern void GbTower_Stop(void *);
extern s32 GbSave_GetActivePort(void);
extern void Game_ShutdownAndLoadFragment(s32, s32);
extern void GbPak_PollConnection(void);
extern void GbTower_StartPortSession(s32);
extern void GbTower_ValidatePortCartridge(s32);
extern void Save_CommitTypedRecord(s32, s32);
extern void Save_FlushBank(s32);
extern void Game_SetState(s32);


/* Game state 4: GB Tower. Runs the Transfer Pak select screen, then starts the
 * Game Boy emulator for the chosen port and stops it when the player leaves. */
void Game_State04_GbTower(void) {
    Struct_80065F50_sp40 sp40;
    Struct_80065F50_sp38 sp38;
    TpakSelectParams sp30; // PORT: the Transfer Pak select parameters (was a struct with a void * flags word)
    s32 s0;

    main_pool_push_state(0x656D736C);
    Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 0x10, fragment11_ROM_START, fragment12_ROM_START);
    Fragment_Load((((u32)D_81800000 & 0x0FF00000) >> 20) - 0x10, fragment4_ROM_START, fragment5_ROM_START);

    sp30.image = 0;
    sp30.flags = 0x826E0400; // PORT: an s32 flags word (a void * put it at host offset 8, past fragment10's +4 read)
    sp30.controller = 0;

    s0 = Fragment_LoadAndCall((((u32)D_82800000 & 0x0FF00000) >> 20) - 0x10, fragment10_ROM_START, fragment11_ROM_START, 0, &sp30);
    main_pool_pop_state(0x656D736C);

    if (s0 >= 0 && s0 < 4) {
        GbSave_SetActivePort(s0);
        Audio_EnableModeFlag();
        Audio_ResetRequestId();
        main_pool_push_state(0x656D626B);
        Save_EnsureBankLoaded(3);
        Save_GetGbTowerSettings(&sp38);

        sp40.unk2 = sp38.unk0;
        sp40.unk3 = sp38.unk1;
        sp40.unk0 = sp38.unk4;
        sp40.unk4 = (sp38.unk2 & 1) != 0;

        main_pool_pop_state(0x656D626B);
        main_pool_push_state(0x656D756C);
        Audio_WaitForPendingTasks();
        Display_ClearFramebufferLine(1);
        Display_WaitForFrames(3);
        Audio_SetProcessingEnabled(1);
        GbTower_Start(&sp40);
        s0 = GbTower_RecvExitMesg();
        GbTower_Stop(&sp40);
        Display_ClearFramebufferLine(1);
        Display_WaitForFrames(3);
        Audio_SetProcessingEnabled(0);

        if (s0 != 0) {
            Game_ShutdownAndLoadFragment(GbSave_GetActivePort(), s0);
        }
        main_pool_pop_state(0x656D756C);
        main_pool_push_state(0x656D626B);

        for (s0 = 0; s0 != 16; s0++) {
            GbPak_PollConnection();
        }

        for (s0 = 0; s0 < 4; s0++) {
            if (GbSave_GetActivePort() == s0) {
                GbTower_StartPortSession(GbSave_GetActivePort());
            } else {
                GbTower_ValidatePortCartridge(s0);
            }
        }

        Save_EnsureBankLoaded(3);
        Save_GetGbTowerSettings(&sp38);

        sp38.unk0 = sp40.unk2;
        sp38.unk1 = sp40.unk3;
        sp38.unk4 = sp40.unk0;
        Save_SetGbTowerSettings(&sp38);

        Save_CommitTypedRecord(0x14, 0);
        Save_FlushBank(3);
        main_pool_pop_state(0x656D626B);
    }

    Game_SetState(3);
}
