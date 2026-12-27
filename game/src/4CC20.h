#ifndef _4CC20_H_
#define _4CC20_H_

#include "global.h"


typedef struct TextureSelectionState {
    /* 0x00 */ s16 index;
    /* 0x02 */ s16 spacing;
    /* 0x04 */ u8* texture;
} TextureSelectionState;

typedef struct unk_func_8004C3B0_entry {
    /* 0x00 */ u32 unk_00;
    /* 0x04 */ u32 unk_04;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;
} unk_func_8004C3B0_entry;

typedef struct unk_func_8004C3B0 {
    /* 0x00 */ u8 pad_00[4];
    /* 0x04 */ u32 unk_04;
    /* 0x08 */ u8 pad_08[4];
    /* 0x0C */ u32 unk_0C;
    /* 0x10 */ unk_func_8004C3B0_entry unk_10[1];
} unk_func_8004C3B0;

typedef struct unk_D_80097120 {
    /* 0x00 */ u16 unk_00;
    /* 0x02 */ u8 pad_02[2];
    /* 0x04 */ s32 unk_04;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ s32 unk_14;
    /* 0x18 */ s32 unk_18;
    /* 0x1C */ s32 unk_1C;
    /* 0x20 */ s32 unk_20;
    /* 0x24 */ s32 unk_24;
    /* 0x28 */ s32 unk_28;
    /* 0x2C */ s32 unk_2C[128];
} unk_D_80097120;

typedef struct unk_func_8004C7A0 {
    /* 0x00 */ u32 unk_00;
    /* 0x04 */ u32 unk_04[1];
} unk_func_8004C7A0;

typedef struct unk_func_8004D878 {
    /* 0x00 */ u8 pad_00[0x16];
    /* 0x16 */ u16 unk_16;
} unk_func_8004D878;

typedef struct unk_func_8004DA18 {
    /* 0x00 */ u8 pad_00[0x18];
    /* 0x18 */ u16 unk_18;
    /* 0x1A */ u8 pad_1A[2];
    /* 0x1C */ u16 unk_1C;
    /* 0x1E */ u8 pad_1E[2];
    /* 0x20 */ u16 unk_20;
    /* 0x22 */ u8 pad_22[2];
    /* 0x24 */ u16 unk_24;
} unk_func_8004DA18;

typedef struct unk_func_8004DA8C {
    /* 0x00 */ u8 pad_00[0x10];
    /* 0x10 */ u16 unk_10;
    /* 0x12 */ u16 unk_12;
    /* 0x14 */ u8 pad_14[1];
    /* 0x15 */ u8 unk_15;
} unk_func_8004DA8C;

typedef struct unk_func_8004DAF0 {
    /* 0x00 */ u8 pad_00[0x10];
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ u8 pad_14[0xC];
    /* 0x20 */ u16 unk_20;
} unk_func_8004DAF0;

typedef struct unk_func_8004DF38 {
    /* 0x00 */ u8 pad_00[0x2C];
    /* 0x2C */ s32 unk_2C;
} unk_func_8004DF38;


/* Function prototypes */
void ResourceManager_LoadBootText(void);
void func_8004C088(u8 *block, intptr_t arg); // PORT: host types, as in 4CC20.c
// PORT: ResourceManager_Init is declared in port_types.h
void func_8004C3A4(u8 *unused, intptr_t arg1); // PORT: host types, as in 4CC20.c
void Text_ExpandVariables(s8* output, s32 capacity, s8* input);
// PORT: Text_GetString is declared in port_types.h
void * Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 ResourceManager_LoadTextureFile(u16 arg0);


// PORT: BinArchive_GetLoadedFile is declared in port_types.h
// PORT: ResourceManager_LoadFile is declared in port_types.h
// PORT: ResourceManager_FreeFile is declared in port_types.h
void* Text_LookupString(void* destination, s32 capacity, s32 archiveId, s32 entryId);
s32 func_8004C948(s32 arg0);
s32 Texture_GetFormat(u8 *arg0);
s32 Texture_GetSize(u8 *arg0);
s32 Texture_GetPixelDataSize(u8 *arg0);
s32 Texture_DrawChunked(s32 arg0, s32 arg1, s32 arg2, s32 arg3, TextureRenderHeader *arg4, s32 arg5, s32 arg6, s32 arg7);
// PORT: Texture_DrawFlipped is declared in port_types.h
// PORT: func_8004D1C4 is declared in port_types.h
s32 Texture_LoadMultiBlock(u8 *arg0, s32 arg1, s32 arg2);
s32 TextureFont_Begin(s32 archive, s32 entry);
void TextureFont_SetSpacing(s32 arg0);
void TextureFont_DrawString(s32 x, s32 y, u8* text);
void TextureFont_Printf(s32 x, s32 y, s32 alignment, const char* format, ...);
// PORT: ResourceManager_LoadImage is declared in port_types.h
void *ResourceManager_GetCachedTiledImage(s32 arg0); // PORT: returns a host pointer
void *ModelLibrary_Load(s32 arg0); // PORT: returns a host pointer
void *func_8004DE3C(void *arg0, s32 arg1); // PORT: arg0 is a pool state (was s32)
s32 ModelLibrary_GetFirstLayout(s32 arg0);
void *ModelLibrary_BuildFirstModel(void *arg0, s32 arg1); // PORT: pool and result are pointers
u8* ModelLibrary_BuildModel(void *pool, s32 id, s32 index); // PORT: pool is a pointer
uintptr_t func_8004DE84(s32 id, s32 index); // PORT: the N64 address of a model layout
void *ModelLibrary_BuildTintedModel(void *pool, s32 id, s32 index, ColorAdjustment tint);

// PORT: func_8004C54C is declared in port_types.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
u8 *Texture_GetData(u8 *arg0);
// PORT: Texture_Draw is declared in port_types.h
s32 Texture_LoadBlock(u8 *arg0);

void *ResourceManager_GetArchive(s32 index); // PORT: archives[index] of the resource manager

#endif // _4CC20_H_
