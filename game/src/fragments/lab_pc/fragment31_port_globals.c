#include "global.h"
#include "fragment31.h"
#include "fragments/pokemon_lab_support/fragment29.h"

// PORT: Lab PC asset pointers (ResourceManager_GetTexture results) that the N64 keeps in 4-byte slots of fragment 31's bss; the
// lifter gave several of them one shared block (D_88234580 + 8 / + 72), so host pointers overlapped. C-owned here.
u8 *D_8823457C;
u8 *D_88234580;
void *D_88234588[4]; // the four 0xFB images (the decomp declared it a Quad800548C4 of s32)
u8 *D_882345C8;
struct ModelPreviewState *D_882347E0; // the Lab PC's Pokémon preview (ModelPreview_Create)
u8 *D_882347E4;                       // its rendered image (ModelPreview_Render)
// the Lab PC frame images (ResourceManager_GetTexture(0xF, n), fragment31_179030.c) and one more (0x1C, 1); 4-byte slots on the N64
u8 *D_88234598;
u8 *D_8823459C;
u8 *D_882345A0;
u8 *D_882345A4;
u8 *D_882345A8;
u8 *D_882345AC;
u8 *D_882345B0;
u8 *D_882345B4;
u8 *D_882345B8;
u8 *D_882345BC;
u8 *D_882345C0;
u8 *D_882345C4;
u8 *D_882345CC;
// The main menu and the data after it (0x88234680..0x882346CB): C-owned together, since the menu holds pointers
LabPcMainMenu D_88234680;
Fragment29Envelope D_882346B0;
Fragment29Envelope D_882346BC;
s16 D_882346C8;
u16 D_882346CA;

// PORT: the four Lab PC storage lists (N64 stride 12: count, capacity, entries, changed). The lifter split the block
// into D_88234630 / D_8823463C / D_88234648 with differing pointer widening; C-owned here as one host array.
LabPCStorageList D_88234630[4];

// PORT: box-name tables (see fragment31.h); D_88234670 is &D_8823466C[1].
s8 **D_8823466C[5];

// PORT: the Lab PC storage-screen control block (Util_Malloc(0x78), fragment31_183700.c); a 4-byte slot on the N64.
u8 *D_88234720;
