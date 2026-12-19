// Options: a row the port adds to the debug menu (debug_menu_extras.c). With the debug menu on, the main menu's
// Options opens the debug menu instead (Game_State11_Options, 65820.c), so this row is the way to the game's own
// Options menu (fragment 22): it runs it as Game_State11_Options does, with its music, then goes back to the debug
// menu. When Options asks for the title screen (fragment 22 returns non-zero), the debug menu is left for it, as the
// main menu's Options would.
//
// Test route: PORT_BOOT_SCENE=debug:20 opens it (tools/screen_diff/routes/options_debug.route).
#include "global.h"
#include "main_pool.h"

#include "DiaulosPort.h"

extern void Audio_RequestIfChanged(s32);
extern s32 Game_SetState(s32);
extern u8 fragment22_ROM_START;

void Port_OptionsDebug_Run(void) {
    s32 result;

    Audio_RequestIfChanged(0x2A); // the Options music (Game_Thread state 11); same audio mode as the debug menu
    main_pool_push_state(0x6F70746E); // 'optn'
    // 0x17: fragment 22's segment, ((0x82700000 & 0x0FF00000) >> 20) - 0x10
    result = Fragment_LoadAndCall(0x17, &fragment22_ROM_START, fragment23_ROM_START, 0U, 0U);
    main_pool_pop_state(0x6F70746E);
    if (result != 0) {
        Game_SetState(1);
    }
}
