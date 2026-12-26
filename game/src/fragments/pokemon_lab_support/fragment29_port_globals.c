#include "global.h"

// PORT: the Lab's asset pointers (fragment 29 bss, 0x8800ECC0-0x8800ED07: ResourceManager_GetTexture results that fragments 30-34
// store and draw with). On the N64 each is a 4-byte slot and the lifter gave some of them one shared block, so host
// pointers overlapped their neighbours; they are C-owned here with their host types.
u8 *D_8800ECC0;
u8 *D_8800ECC4;
u8 *D_8800ECC8;
u8 *D_8800ECCC;
u8 *D_8800ECD0;
u8 *D_8800ECD4;
u8 *D_8800ECD8;
u8 *D_8800ECDC;
u8 *D_8800ECE0;
u8 *D_8800ECE4;
u8 *D_8800ECE8;
u8 *D_8800ECEC;
u8 *D_8800ECF0;
u8 *D_8800ECF4;
u8 *D_8800ECF8;
u8 *D_8800ECFC;
s16 *D_8800ED00;
u8 *D_8800ED04;

#include "fragment30_globals.h"
// PORT: the six Lab window slots (see LabWindowNode).
LabWindowNode D_8800ED50[6];

// PORT: fragment 30 bss pointers that sit in 4-byte slots right before scalar data the lifter keeps in N64 layout
// (D_88006880's struct, D_880068B4): the Lab's font state and a fragment 37 byte table. C-owned so their host
// pointers no longer overlap the next symbol.
u8 *D_8800687C;
u8 *D_880068AC; // the Lab/Pokédex background texture (ResourceManager_LoadImage), a 4-byte slot in D_88006860's block
u8 *D_880068B0;

#include "47580.h"
// PORT: the Lab's font item groups (fragment 30/31/34 hand them to Font_ClearItemGroups/Font_SetItemGroups, up to 2). On the N64
// a group is 0x10 bytes, so the lifter gave D_8800ED08 0x20 bytes; host groups are 0x20 bytes each, and clearing them
// every frame (Font_ResetDrawState) zeroed the D-pad repeat counters at D_8800ED30, so a held D-pad repeated right away.
u8 D_8800ED08[2 * sizeof(struct FontItemGroup)] __attribute__((aligned(8)));

// PORT: the preview backdrop's blink envelope (func_88005048) and texture (func_88004FF0). The lifter gave the envelope
// 4 of its 12 bytes, and the texture a 4-byte slot before the scalars at D_8800EF40.
u8 D_8800EF30[sizeof(Fragment29Envelope)] __attribute__((aligned(8)));
u8 *D_8800EF3C;
