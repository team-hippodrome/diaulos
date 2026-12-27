#include "global.h"
#include "controller.h"
#include "fragment64.h"


// PORT: the reader is a MinigameInput (it was read at N64 offsets and kept the session pointer in an s32)
void func_87F0E390(MinigameInput *arg0, u8 *arg1) {
    arg0->idleFrames = 0;
    arg0->session = arg1;
}

u16 func_87F0E39C(MinigameInput *arg0, s32 arg1, s32 arg2) {
    s32 var_v1 = 0;

    switch (arg2) {
        case 0:
            var_v1 = D_800CE060[arg1].buttonsHeld;
            break;
        case 1:
            var_v1 = D_800CE060[arg1].buttonsPressed;
            break;
        case 2:
            var_v1 = D_800CE060[arg1].buttonsRepeat;
            break;
    }
    if (var_v1 != 0) {
        arg0->port = arg1;
    }
    return var_v1;
}

#ifndef VERSION_JP
// Every port players hold, or (none held) the idle press once arg1 frames pass; arg1 -1 never presses.
s32 func_87F0E420(MinigameInput *arg0, s32 arg1, s32 arg2) {
    u16 result;
    s32 i;

    arg0->port = -1;
    result = func_87F0E39C(arg0, 0, arg2);
    if (arg0->session[0x2182] != 0) {
        for (i = 0; i < 4; i++) {
            if (arg0->session[0x2182] & (1 << i)) {
                result |= func_87F0E39C(arg0, i, arg2);
            }
        }
    } else if (arg1 != -1) {
        if (arg1 < ++arg0->idleFrames) {
            result = 0xFFFF;
            arg0->idleFrames = 0;
        }
    }
    return result;
}
#endif

#ifndef VERSION_JP
void func_87F0E504(MinigameInput *arg0, s32 arg1) {
    func_87F0E420(arg0, arg1, 1);
}
#endif

// As func_87F0E420, from the first port players hold only.
s32 func_87F0E524(MinigameInput *arg0, s32 arg1, s32 arg2) {
    u16 result;
    s32 i;

    arg0->port = -1;
    result = func_87F0E39C(arg0, 0, arg2);
    if (arg0->session[0x2182] != 0) {
        for (i = 0; i < 4; i++) {
            if (arg0->session[0x2182] & (1 << i)) {
                result |= func_87F0E39C(arg0, i, arg2);
                break;
            }
        }
    } else if (arg1 != -1) {
        if (arg1 < ++arg0->idleFrames) {
            result = 0xFFFF;
            arg0->idleFrames = 0;
        }
    }
    return result;
}

s32 WidgetTree_RunMessagePanelSilent_fragment64(MinigameInput *arg0, s32 arg1) { return func_87F0E524(arg0, arg1, 0); }

s32 func_87F0E610(MinigameInput *arg0, s32 arg1) { return func_87F0E524(arg0, arg1, 1); }

s32 func_87F0E630(MinigameInput *arg0, s32 arg1) { return func_87F0E524(arg0, arg1, 2); }

s8 func_87F0E650(MinigameInput *arg0) { return arg0->port; }
