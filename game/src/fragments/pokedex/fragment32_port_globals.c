#include "global.h"

// PORT: the Pokédex's asset pointers (ResourceManager_GetTexture results stored by func_883051E4). On the N64 each is a 4-byte slot
// and the lifter gave them one block with the data after them (D_88308968), so host pointers overlapped their
// neighbours; they are C-owned here with their host types.
u8 *D_8830893C;
u8 *D_88308940;
u8 *D_88308948[5];
u8 *D_8830895C;
u8 *D_88308960;
u8 *D_88308964;

// PORT: the two model previews' images (ModelPreview_Render), 4-byte slots next to scalar state on the N64.
u8 *D_88308DEC;
u8 *D_88308DF4;
#include "fragment30_globals.h"
Fragment29Node D_88308ED0[2]; // PORT: host size; the Pokédex scrolling selections (N64 0x20 bytes each)

// PORT: the type search's selectors (D_88601894, D_88601895) and result count (sPokedexResultCount): the lifter aliased the three
// bytes to one host address, so they are C-owned (see fragment32.h).
s8 gPokedexTypeSel[2];
u8 sPokedexResultCount;
