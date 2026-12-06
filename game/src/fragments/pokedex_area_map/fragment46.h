#ifndef _FRAGMENT46_H_
#define _FRAGMENT46_H_

#include "global.h"
#include "fragments/academy_shared_library/fragment43.h" // PORT: the Academy library, declared once
#include "geo.h"
#include "4EE50.h" // PORT: UiNode and the node subtypes

// 0x10 bytes, no pointers: the same layout on the N64 and the host. position is the x, y, z of the area on the map.
typedef struct Fragment46LookupEntry { s16 key; u8 pad2[2]; s32 value; s16 position[3]; s16 pad0E; } Fragment46LookupEntry;

typedef struct {
    u32 x;
    u32 y;
    u32 z;
} Triple32;

// PORT: host layout of an area record. The archive stores 0x28-byte records whose eight words are offsets from the
// archive base; func_8AE06198 expands them into an array of these, with the offsets turned into host pointers.
// N64 offsets: 0x00 unk0, 0x02 variant, 0x04..0x20 eight table pointers, 0x24 tail (0x28 bytes).
typedef struct Fragment46Record { s16 unk0; s16 variant; u8 *unk4; u8 *unk8; u8 *unkC; u8 *unk10; u8 *unk14; u8 *unk18; u8 *unk1C; u8 *unk20; s32 tail; } Fragment46Record;
typedef Fragment46Record Record28;


typedef struct {
    u8 pad0[2];
    s16 saved;
    u8 pad4[4];
    Fragment46LookupEntry *result;
    u8 tail[4];
} Fragment46SearchLocals16;

/* Function prototypes */
void func_8AE00040(void);
void func_8AE000C8(void);
void func_8AE0014C(void);
void func_8AE001D4(void);
void func_8AE00230(s32 arg0);
s32 func_8AE002AC(s32 arg0, SceneDirectionalLight *arg1); // PORT: as defined in src/fragments/pokedex_area_map/fragment46_code.c
s32 func_8AE00314(s32 arg0, SceneDirectionalLight *arg1); // PORT: as defined in src/fragments/pokedex_area_map/fragment46_code.c
void func_8AE003F8(void);
void func_8AE0043C(void);
void Fragment46_BuildLookupMatrices(void);
void func_8AE00C94(u8 arg0, u8 arg1, u8 arg2);
void func_8AE00CBC(f32 arg0);
Fragment46LookupEntry * func_8AE00E54(s16 arg0);
Fragment46Record *func_8AE00F24(void);
u8 * func_8AE00F84(u8 *arg0, u8 arg1);
s32 func_8AE01164(void *arg0, u8 *arg1, s32 arg2);
s32 func_8AE011E0(void *arg0, u8 *arg1);
s32 func_8AE01248(void *arg0, u8 *arg1);
s32 func_8AE012B0(u8 *arg0, u8 *arg1);
s32 func_8AE01334(void *arg0, u8 *arg1);
void func_8AE01394(void);
s32 Fragment46_CollectRecordData(u8 *arg0, s16 arg1, s16 arg2);
s32 Fragment46_RefreshSavedSelection(void);
void func_8AE01EA4(void);
void func_8AE01F74(void);
s32 func_8AE02868(s32 arg0, UiNode *arg1);
s32 func_8AE028B0(s32 arg0, UiNode *arg1);
s32 func_8AE028F8(s32 arg0, UiNode *arg1);
void func_8AE029D0(void);
char *func_8AE03214(s16 arg0);
void func_8AE038DC(s32 arg0, s32 arg1, void *arg2);
void func_8AE03D94(void);
void func_8AE04470_padding(void);
void func_8AE04478(void);
void func_8AE04EB8(s32 arg0, s32 arg1);
void func_8AE04FA8(s16 *arg0, s16 arg1, s16 arg2);
void func_8AE050AC(s16 *arg0, s16 arg1, s16 arg2);
void func_8AE0575C(s16 *arg0);
void Fragment46_UpdateSelectionVisibility(void);
void func_8AE05910(s16 arg0);
void func_8AE05964(void);
void func_8AE059A8(void *arg0, void *arg1);
void func_8AE05B1C(void);
Fragment46LookupEntry * func_8AE05B24(void);
Fragment46LookupEntry * func_8AE05BF0(void);
void func_8AE06118(void);
Fragment46Record *func_8AE06198(void *arg0, s32 arg1, u16 arg2);
s32 func_8AE0626C(s32 arg0, s32 arg1);


void Fragment46_PlaySound(s32 sound);
void func_8AE00380(void);
void func_8AE004C0(Fragment46LookupEntry *arg0, Mtx *arg1, Mtx *arg2, u8 arg3);
UiNode *func_8AE00C1C(s32 arg0);
void func_8AE00CC8(S1_MemoryBlock *arg0);
s32 func_8AE00FC4(u8 *arg0, u8 *arg1);
void * func_8AE01564(s16 arg0, s16 arg1);
s32 func_8AE015C4(s16 arg0, s16 arg1);
void Fragment46_FindNeighborVariants(s16 arg0, s16 arg1);
s16 func_8AE017A4(s16 arg0);
void func_8AE018C4(s16 arg0, u8 *arg1);
void func_8AE019A0(s16 arg0, u8 *arg1);
void func_8AE01A90(s16 arg0, u8 *arg1);
void func_8AE01B88(s16 arg0, u8 *arg1);
void func_8AE01CCC(s16 arg0, u8 *arg1);
void func_8AE01DC0(s16 arg0, u8 *arg1);
void Fragment46_InitializeSelection(void);
s32 func_8AE02398(s32 arg0, UiNode *arg1);
s32 func_8AE02470(s32 arg0, UiNode *arg1);
s32 func_8AE02568(s32 arg0, UiNode *arg1);
s32 func_8AE026C8(s32 arg0, UiNode *arg1);
void func_8AE027B0(s32 arg0, UiNode *arg1, u16 *arg2, s16 *arg3, s32 arg4);
void Fragment46_DrawVariantDetails(s32 arg0, s32 arg1, u8 *arg2, s32 arg3);
void func_8AE035BC(s32 arg0, s32 arg1, u8 *arg2);
void Fragment46_DrawCategoryDetails(s32 arg0, s32 arg1, u8 *arg2);
void Fragment46_DrawRecordRange(s32 arg0, s32 arg1, u8 *arg2);
void func_8AE04618(s16 arg0, s16 arg1, s16 w, s16 h);
void func_8AE04BFC(s32 arg0, s32 arg1, u16 arg2);
void Fragment46_DrawSelectionFrame(void);
Fragment46LookupEntry * func_8AE0559C(s16 arg0);
s16 func_8AE0566C(s16 arg0);
void Fragment46_HandleSelectionInput(void);


extern Fragment46LookupEntry D_8AE08508[];
extern Triple32 D_8AE098B8;
extern Triple32 D_8AE098C8;

// The area map camera (a graph node of the geo layout); fields by name (the N64 code read it at offsets 0x34, 0xA8, 0xB4...).
extern S1_unk_D_86002F34_00C *D_8AE084BC;

#endif // _FRAGMENT46_H_
