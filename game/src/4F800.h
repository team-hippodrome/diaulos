#ifndef _4F800_H_
#define _4F800_H_

#include "global.h"

// PORT: unk_func_800505AC / unk_func_80050528 (the image animation key list and cursor) live in 4EE50.h.

typedef struct Pair4EC00G { u8 bytes[4]; } Pair4EC00G;

// PORT: the UI node types (Node_8004ECD4, TreeNode_80050428) are UiNode and its kinds in 4EE50.h
#include "4EE50.h"
typedef struct unk_func_8004EC00 {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ s16 unk_02;
} unk_func_8004EC00;


typedef union UiPanelImageKey {
    struct { u16 archive, entry; } id;
    u32 packed;
} UiPanelImageKey;

typedef union UiPanelTint {
    u32 packed;
    u8 rgba[4];
    struct { u8 r, g, b, a; } channels;
} UiPanelTint;



typedef void (*CallbackThread_80050700)();

typedef void (*CallbackThread_800507B8)();

typedef struct Copy8_80050994 { u8 bytes[8]; } Copy8_80050994;

typedef struct unk_D_801281B0 {
    /* 0x0000 */ u8 pad_0000[0x21E0];
    /* 0x21E0 */ OSMesg unk_21E0[1];
    /* 0x21E4 */ OSMesgQueue unk_21E4;
    /* 0x21FC */ s32 unk_21FC;
    /* 0x2200 */ s32 unk_2200;
    /* 0x2204 */ u8 *unk_2204;
    /* 0x2208 */ Copy8_80050994 unk_2208;
} unk_D_801281B0;

/* Function prototypes */
s32 Ui_IsOnScreen(s16 x, s16 y);
void Color_CopyRGB(u8 *arg0, const u8 *arg1);
void func_8004EE94(void);
void Ui_DrawMirroredTextureBorder(s32 x, s32 y, s32 width, s32 height, TextureRenderHeader *texture);
void UiPanelNode_Draw(UiNode *node, s32 x, s32 y);
void UiImageNode_SetRenderState(UiImageNode *node);
void UiImageNode_DrawTiled(UiImageNode *node, s32 x, s32 y);
void UiImageNode_Draw(UiNode *arg0, s32 arg1, s32 arg2);
void UiTextNode_Draw(UiNode *node, s32 x, s32 y);
void UiTree_Draw(UiNode *arg0);
UiNode *UiTree_FindNode(UiNode *arg0, s32 arg1);
void UiTree_GetDrawOrigin(s16 *arg0);
void func_80050528(u8 *arg0);
void UiImageNode_SetAnimationCursor(UiImageNode *arg0, u8 *arg1);
void UiImageNode_PlayAnimation(UiImageNode *arg0, void *arg1); // PORT: arg1 is an unk_func_800505AC * (was s32)
s32 UiAnimationCursor_NextFrame(u8 *cursor);
s32 UiAnimationCursor_Step(u8 *cursor);
s32 UiImageNode_IsAnimationOnLastFrame(UiImageNode *arg0);
void GbTower_AudioThread(s32 arg0);
void GbTower_EmuThread(s32 arg0);
u8 * GbTower_LoadPartyIcons(void);
void GbTower_Start(void *arg0);
void * GbTower_RecvExitMesg(void);
void GbTower_Stop(void *arg0);


void UiNode_PushDrawOrigin(s32 arg0, s32 arg1);
void UiNode_DrawChildren(UiNode *arg0, s32 arg1, s32 arg2); // PORT: typed node
void func_8004EE04(UiNode *arg0, s32 arg1, s32 arg2); // PORT: typed node
void UiImageNode_DrawUnscaled(UiImageNode *node, s32 x, s32 y); // PORT: typed node
u8 UiText_GetAlignment(u8 arg0);

#endif // _4F800_H_
