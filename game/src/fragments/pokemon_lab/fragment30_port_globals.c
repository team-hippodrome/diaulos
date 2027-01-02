// PORT: fragment30 data the lifter cannot convert whole; owned here at host size.
#include "global.h"

// Render state for the Lab room background tiles (func_881015A8). The lifter cut this
// display list after its first command (a later label falls inside it), so the port ran on
// into D_88104DB8's colors. Same six commands as retail 0x88104D88..0x88104DB7.
Gfx D_88104D88[] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetCombine(0xFFFFFF, 0xFFFCF87C),
    gsSPSetOtherMode(G_SETOTHERMODE_L, G_MDSFT_RENDERMODE, 29, 0x0F0A4000),
    gsDPSetTexturePersp(G_TP_NONE),
    gsSPEndDisplayList(),
};
