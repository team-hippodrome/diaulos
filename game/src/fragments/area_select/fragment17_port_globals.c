// PORT: fragment17 data the lifter cannot convert whole; owned here at host size.
#include "global.h"
#include "4EE50.h" // PORT: unk_func_80050528

// Game Boy cartridge entry per controller port (AreaSelectGbPortEntry, 0x14 bytes; AreaSelect_ScanGbPorts fills all four). The lifter
// made sGbPortEntries an alias 26 bytes into the 34-byte block of sMaikoSlideOutFlag, so the entries overran it (the main menu
// drew garbage with a cartridge in); sGbPort2Entry is entry 2 on the N64.
u8 sGbPortEntries[4 * 0x14];

// Render state for the area-select sprite slots (func_8220B... in 11A7F0). The lifter cut
// this display list after its first command. Same seven commands as retail
// 0x8220E010..0x8220E047.
Gfx sConfirmBurstSetupDL[] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTexturePersp(G_TP_NONE),
    gsDPSetCombine(0x309661, 0x552EFF7F),
    gsSPSetOtherMode(G_SETOTHERMODE_L, G_MDSFT_RENDERMODE, 29, 0x00504240),
    gsSPGeometryMode(G_ZBUFFER | G_LIGHTING, 0),
    gsSPEndDisplayList(),
};

// PORT: the last word of the 0x18-byte scene record at sSceneHeaderAlias (AreaSelect_InitSceneState stores its arg2, AreaSelect_UpdateFadeIn
// starts the "mo_l" flash when it is set). The decomp has no symbol for it, so nothing lifts it.
s32 D_8220EB94;

// PORT: the animation cursors AreaSelect_InitScene gives six image nodes of the sSubMenuUiTree tree (sSubMenuIconCursor0, AC, B8, C4, D0, DC on the
// N64, 0xC bytes each). The host cursor holds a pointer and is 0x10 bytes, so in the lifted block each one overran the
// next and the last wrote a pointer over sMobileFlashStateAlias, the "mo_l" flash state: the flash ran at once, set sMobileStadiumVisible
// and showed the MOBILE STADIUM entry.
unk_func_80050528 gFragment17ImageCursors[6];
