#include "global.h"
#include "fragment64.h"


extern s32 func_8002806C(void);
extern void func_800225C4(s32);
s32 func_87F0F480(State_87F0F480 *arg0) {
    s32 result; s32 count;
    result = func_8002806C();
    if (arg0->unk_2184 == 2) {
        // PORT: the players' selected flags (the flags byte of each record, not a little-endian halfword's top bit)
        count = ((MG_SESSION_PLAYER(arg0, 0)->flags & MG_PLAYER_SELECTED) != 0)
              + ((MG_SESSION_PLAYER(arg0, 1)->flags & MG_PLAYER_SELECTED) != 0)
              + ((MG_SESSION_PLAYER(arg0, 2)->flags & MG_PLAYER_SELECTED) != 0)
              + ((MG_SESSION_PLAYER(arg0, 3)->flags & MG_PLAYER_SELECTED) != 0);
        if (count == 1) func_800225C4(0x28);
    } else if (result != 0x48) {
        func_800225C4(0x28);
    }
    return result;
}
