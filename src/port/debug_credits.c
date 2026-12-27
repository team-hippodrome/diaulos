// Credits: a row the port adds to the debug menu (debug_menu_extras.c). It plays the ending the game shows after a
// cup or the Rival is won: the ending scene (fragment 67 mode 2), then the credits (fragment 66), through the game's
// own Game_RunEnding (69F70.c), as the cup states run it.
//
// Both rounds show the same ending: neither fragment reads the round's number. The credits read one byte of the
// round's progress record (func_82E0292C: byte 0xD of the round record, unset until the ending has been seen), which
// only changes how the closing title card is left (A alone the first time, any button after).
//
// Test route: PORT_BOOT_SCENE=debug:19 opens it (tools/screen_diff/routes/credits_debug.route).
#include "global.h"
#include "main_pool.h"

#include "DiaulosPort.h"

extern s32 Game_RunEnding(void);        // 69F70.c: the ending
extern void Audio_FadeOutAllForStage(s32 frames); // fades the music out
extern s32 Audio_SetModeBlocking(s32, s32, s32);

void Port_CreditsDebug_Run(void) {
    Audio_FadeOutAllForStage(15); // the debug menu's music: Audio_SetModeBlocking waits for it to end
    main_pool_push_state(0x64626372); // 'dbcr'
    Game_RunEnding();
    main_pool_pop_state(0x64626372);
    Audio_SetModeBlocking(2, 0, 0); // the debug menu's (Game_Thread state 11)
}
