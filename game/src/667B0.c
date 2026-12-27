#include "global.h"
#include "667B0.h"
#include "enhancements/enhancements.h"
#include "mod_cups.h" // PORT


extern u8 fragment11_ROM_START[];
extern u8 fragment12_ROM_START[];
extern u8 fragment17_ROM_START[];
extern u8 D_81600000[];
extern void GbPak_DisablePullShutdown(u8);
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void func_8006CC0C(void);
extern void Fragment_Load(s32, void *, void *);
extern s32 Game_GetPreviousState(void);
// PORT: Fragment_LoadAndCall is declared in port_types.h
extern void func_80064CB8(s32);
extern void func_80064CD0(s32);
extern void Game_SetState(s32);
extern void StadiumSelect_SetLastDestination(s32);
extern void func_8006CBFC(void);
static s32 sFromCustomCups; // PORT: the main menu was left for the custom cups
void Game_State02_Run(void) {
    s32 ret;
    s32 i;
    Unk667B0 sp30;

    for (i = 0; i < 4; i++) {
        GbPak_DisablePullShutdown(i);
    }

    main_pool_push_state(0x67626368);
    func_8006CC0C();
    Fragment_Load               ((((u32)D_81600000 & 0x0FF00000) >> 20) - 0x10, fragment11_ROM_START, fragment12_ROM_START);
    // PORT: coming back from the custom cups is not coming from the title: no Game Pak Check
    if (Game_GetPreviousState() == 1 && !sFromCustomCups) {
        D_8009DEB0 = 0;
    }
    ret = Fragment_LoadAndCall((((u32)D_82200000 & 0x0FF00000) >> 20) - 0x10, fragment17_ROM_START, fragment18_ROM_START, D_8009DEB0, &sp30);
    D_8009DEB0 = ret;
    main_pool_pop_state(0x67626368);

    sFromCustomCups = 0;
    if (Port_ModCups_Take()) { // PORT: the main menu's Custom Cups (src/port/mod_cup_game.c)
        D_8009DEB0 = 2; // (back with the hand at White City)
        sFromCustomCups = 1;
        Port_ModCups_Run();
        Game_SetState(2);
        return;
    }

    switch (ret) {
        case 1:
            func_80064CB8(sp30.unk_02);
            func_80064CD0(sp30.unk_04);
            Game_SetState(14);
            break;
        case 2:
            Game_SetState(3);
            StadiumSelect_SetLastDestination(1);
            break;
        case 3:
            Game_SetState(13);
            break;
        case 5:
            Game_SetState(11);
            break;
#ifdef VERSION_JP
        case 6:
            Game_SetState(18);
            break;
#endif
        case 4:
            Game_SetState(19);
            break;
        case 6:
            // PORT: the Japanese version's Mobile Stadium entry (gEnhancements.MobileStadium; its menu entry is off otherwise)
            Game_SetState(Port_Enh_MobileStadiumEnabled() ? 18 : 1);
            break;
        case 7:
            switch (sp30.unk_08 & 0xFF00) {
                case 0:
                    func_8006CBFC();
                    Game_SetState(8);
                    break;
                case 0x300:
                    func_8006CBFC();
                    Game_SetState(9);
                    break;
                default:
                    Game_SetState(3);
                    break;
            }
            break;
        default:
            Game_SetState(1);
            break;
    }
}
