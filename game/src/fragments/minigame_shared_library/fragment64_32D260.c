#include "global.h"
#include "fragment64.h"
#include "44E70.h"
#include "3280.h"
#include "4CC20.h"
#include "3A00.h"
#include "4EE50.h"
#include "4F800.h"


void func_87F0A5F0(s32 arg0) { s32 sp18[2]; _bcopy(&arg0, &sp18[0], 4); }

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_AllocAligned is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: pointers (were s32); the block is a Fragment64BarLayout, 0xC bytes on the N64
void *func_87F0A61C(void) {
    void *ptr = MainPool_AllocState(main_pool_get_available(), 0);
    void *result = MainPool_AllocAligned(ptr, sizeof(Fragment64BarLayout), 4);
    MainPool_FinalizeAllocation(ptr);
    return result;
}

// PORT: an image node by field (were N64 offsets); the colours are RGBA words (0xRRGGBBAA), stored as the N64's
// big-endian word stores lay them out
void func_87F0A66C(u8 *arg0, u32 *arg1, u32 *arg2) {
    UiImageNode *node = (UiImageNode *)arg0;
    s32 i;

    node->renderMode = 2;
    for (i = 0; i < 4; i++) {
        node->primColor[i] = *arg1 >> (24 - i * 8);
        node->envColor[i] = *arg2 >> (24 - i * 8);
    }
}

void func_87F0A688(TreeNode_80050428 *arg0, s32 arg1, s32 arg2) {
    u8 *entry = UiTree_FindNode(arg0, arg1);
    if (entry == NULL) {
        func_87F0A5F0(arg1);
    } else {
        ((UiImageNode *)entry)->entry = arg2; // PORT: field (was N64 offset 0x26)
    }
}

void func_87F0A6C8(TreeNode_80050428 *arg0, s32 arg1, u32 *arg2, u32 *arg3) {
    u8 *entry = UiTree_FindNode(arg0, arg1);
    if (entry == NULL) {
        func_87F0A5F0(arg1);
    } else {
        func_87F0A66C(entry, arg2, arg3);
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void UiTree_GetDrawOrigin(s16 *);
void func_87F0A714(s32 arg0, UiImageNode *arg1) { // PORT: the image node (was an N64-layout mirror)
    struct { s16 position[2]; u32 unused; } scratch;
    Fragment64BarLayout *layout;
    s16 *texture;

    switch (arg0) {
        case 0:
            layout = arg1->node.userData;
            UiTree_GetDrawOrigin(scratch.position);
            layout->x = arg1->node.x + scratch.position[0];
            layout->y = arg1->node.y + scratch.position[1];
            arg1->node.status &= 0xFFFD;
            break;
        case 1:
            layout = arg1->node.userData;
            gSPDisplayList(D_800D0510++, D_80094E38);
            gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, 0, 0, 0, TEXEL0, PRIMITIVE,
                              ENVIRONMENT, TEXEL0, ENVIRONMENT, 0, 0, 0, TEXEL0);
            gDPSetPrimColor(D_800D0510++, 0, 0, arg1->primColor[0], arg1->primColor[1], arg1->primColor[2], arg1->primColor[3]);
            gDPSetEnvColor(D_800D0510++, arg1->envColor[0], arg1->envColor[1], arg1->envColor[2], arg1->envColor[3]);
            texture = (s16 *)ResourceManager_GetTexture(arg1->archive, arg1->entry);
            Texture_LoadBlock((u8 *)texture);
            switch (layout->orientation) {
                case 0:
                    GfxRect_DrawTextured(layout->x, layout->y, layout->bounds[2] - layout->x, texture[1], 0, 0, 0x400,
                                         0x400, 0);
                    break;
                case 1:
                    GfxRect_DrawTextured(layout->x, layout->y, texture[0], layout->bounds[3] - layout->y, 0, 0, 0x400,
                                         0x400, 0);
                    break;
            }
            break;
    }
}

extern void UiTree_GetDrawOrigin(s16 *);

void func_87F0A91C(s32 arg0, u8 *arg1) {
    struct { s16 position[2]; u32 unused; } scratch;
    Fragment64BarLayout *layout;

    switch (arg0) {
        case 0:
            layout = ((UiNode *)arg1)->userData; // PORT: fields (were N64 offsets)
            UiTree_GetDrawOrigin(scratch.position);
            layout->x = ((UiNode *)arg1)->x + scratch.position[0];
            layout->y = ((UiNode *)arg1)->y + scratch.position[1];
            break;
        case 1:
            break;
    }
}

struct TargetGraphNode;
void func_87F0A714(s32, UiImageNode *);
void func_87F0A988(TreeNode_80050428 *arg0, s32 arg1, s32 arg2, s32 arg3, u32 *arg4, u32 *arg5) {
    u8 *first;
    u8 *second;

    first = UiTree_FindNode(arg0, arg2);
    if (first == NULL) {
        func_87F0A5F0(arg2);
        return;
    }
    second = UiTree_FindNode(arg0, arg3);
    if (second == NULL) {
        func_87F0A5F0(arg3);
        return;
    }
    func_87F0A66C(first, arg4, arg5);
    func_87F0A66C(second, arg4, arg5);
    UiNode_SetCallback((struct TargetGraphNode *)first, (s32 (*)(s32, struct TargetGraphNode *))func_87F0A714, (void *)func_87F0A61C());
    UiNode_SetCallback((struct TargetGraphNode *)second, (s32 (*)(s32, struct TargetGraphNode *))func_87F0A91C, (void *)func_87F0A61C());
    // PORT: the layouts by field (were N64 offsets); bounds points at the second layout, whose x/y are bounds[2]/[3]
    ((Fragment64BarLayout *)((UiNode *)first)->userData)->orientation = arg1;
    ((Fragment64BarLayout *)((UiNode *)second)->userData)->orientation = arg1;
    ((Fragment64BarLayout *)((UiNode *)first)->userData)->bounds = ((UiNode *)second)->userData;
    ((Fragment64BarLayout *)((UiNode *)second)->userData)->bounds = NULL;
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif


void func_87F0AA80(TreeNode_80050428 *arg0, s32 arg1, void *arg2) { // PORT: pointers (were s32)
    u8 *sp24;
    void *sp20;
    void *sp1C;
    void *temp_v0;

    sp24 = UiTree_FindNode(arg0, arg1);
    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    sp1C = temp_v0;
    sp20 = MainPool_AllocAligned(temp_v0, sizeof(unk_func_80050528), 4); // PORT: host size (0xC on the N64)
    MainPool_FinalizeAllocation(sp1C);
    if (sp24 == NULL) {
        func_87F0A5F0(arg1);
        return;
    }
    UiImageNode_SetAnimationCursor(sp24, sp20);
    UiImageNode_PlayAnimation(sp24, arg2);
}
/* Warning: struct TreeNode_80050428 is not defined (only forward-declared) */
void *func_87F0AB08(TreeNode_80050428 *arg0, s32 arg1, void (*arg2)(s32, u8 *), void *arg3) {
    void *entry = UiTree_FindNode(arg0, arg1);

    if (entry == NULL) {
        func_87F0A5F0(arg1);
    } else {
        UiNode_SetCallback(entry, (TargetGraphCallback)arg2, arg3);
    }
    return entry;
}
