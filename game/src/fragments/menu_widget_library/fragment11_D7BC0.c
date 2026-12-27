#include "global.h"
#include "fragment11.h"
#include "4420.h"
#include "audio_cue_dispatch.h"
#include "36220.h"
#include "3A00.h"
#include "controller.h"


f32 fragment11_main(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    return arg0;
}

f32 __sinf(f32, f32);
f32 func_8160006C(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    return __sinf(arg0 * D_8160BF40, arg0);
}

f32 __cosf(f32, f32);
f32 func_816000D4(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    return 1.0f - __cosf(arg0 * D_8160BF44, arg0);
}

f32 __sinf(f32, f32);
f32 func_8160014C(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    return (__sinf((arg0 * D_8160BF48) - D_8160BF4C, arg0) * 0.5f) + 0.5f;
}

f32 __cosf(f32, f32);
f32 func_816001D0(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    return 0.5f - (__cosf(arg0 * D_8160BF50, arg0) * 0.5f);
}

f32 func_8160024C(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    return arg0 * arg0;
}

f32 func_8160029C(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    return sqrtf(arg0);
}

f32 func_816002E8(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    return arg0 * arg0 * arg0;
}

f32 func_81600340(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    arg0 = (arg0 - 0.5f) * 2.0f;
    return (arg0 * arg0 * arg0 * 0.5f) + 0.5f;
}

// PORT: the widget tree (func_816003B0..func_81600E28) rewritten over WidgetTree/WidgetTreeNode (fragment11.h): the
// N64 code walked 0x20-byte nodes and a 0x30-byte context by offset, and kept the node ids (widget definition
// addresses) in s32s.
void func_816003B0(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) { *(u16 *)(arg0 + 0) = arg1; *(u16 *)(arg0 + 2) = arg2; *(u16 *)(arg0 + 4) = arg3; *(u16 *)(arg0 + 6) = arg4; }

void func_816003C8(u8 *arg0) {
    WidgetTreeNode *node = (WidgetTreeNode *)arg0;

    node->prev = NULL;
    node->next = NULL;
    node->id = NULL;
    node->visible = 0;
    node->unk_0C = 0;
    func_816003B0(arg0, 0, 0, 0, 0);
}

// Unlinks a node and clears it.
void func_81600408(u8 *arg0) {
    WidgetTreeNode *node = (WidgetTreeNode *)arg0;

    if (node->prev != NULL) {
        node->prev->next = node->next;
    }
    if (node->next != NULL) {
        node->next->prev = node->prev;
    }
    func_816003C8(arg0);
}

/* mkdraft:Rect_Contains begin */
s32 Rect_Contains(u8 *arg0, void *arg1) {
    return (*(s16 *)((u8 *)arg1 + 0) >= *(s16 *)(arg0 + 0)) &&
           (*(s16 *)(arg0 + 0) + *(s16 *)(arg0 + 4) >= *(s16 *)((u8 *)arg1 + 4) + *(s16 *)((u8 *)arg1 + 0)) &&
           (*(s16 *)((u8 *)arg1 + 2) >= *(s16 *)(arg0 + 2)) &&
           (*(s16 *)(arg0 + 2) + *(s16 *)(arg0 + 6) >= *(s16 *)((u8 *)arg1 + 6) + *(s16 *)((u8 *)arg1 + 2));
}
/* mkdraft:Rect_Contains end */

s32 func_816004C0(u8 *arg0, u8 *arg1) {
    return (*(s16 *)(arg0 + 0) + *(s16 *)(arg0 + 4) < *(s16 *)(arg1 + 0))
        || (*(s16 *)(arg1 + 0) + *(s16 *)(arg1 + 4) < *(s16 *)(arg0 + 0))
        || (*(s16 *)(arg0 + 2) + *(s16 *)(arg0 + 6) < *(s16 *)(arg1 + 2))
        || (*(s16 *)(arg1 + 2) + *(s16 *)(arg1 + 6) < *(s16 *)(arg0 + 2));
}

s32 func_81600520(void *arg0, s32 arg1) {
    typedef struct {
        s16 x;
        s16 y;
        s16 width;
        s16 height;
    } Rect;
    Rect *rect = (Rect *)arg0;
    s16 temp_v0;
    s16 temp_v0_2;
    s16 temp_v0_3;
    s16 temp_v0_4;
    s32 var_v1;
    s32 var_v1_2;

    if (arg1 != 0) {
        temp_v0 = rect->x;
        var_v1_2 = temp_v0 < 1;
        if (var_v1_2 != 0) {
            var_v1_2 = temp_v0 + rect->width >= 0x280;
            if (var_v1_2 != 0) {
                temp_v0_2 = rect->y;
                var_v1_2 = temp_v0_2 < 1;
                if (var_v1_2 != 0) {
                    var_v1_2 = temp_v0_2 + rect->height >= 0x1E0;
                }
            }
        }
        return var_v1_2;
    }
    temp_v0_3 = rect->x;
    var_v1 = temp_v0_3 < 1;
    if (var_v1 != 0) {
        var_v1 = temp_v0_3 + rect->width >= 0x140;
        if (var_v1 != 0) {
            temp_v0_4 = rect->y;
            var_v1 = temp_v0_4 < 1;
            if (var_v1 != 0) {
                var_v1 = temp_v0_4 + rect->height >= 0xF0;
            }
        }
    }
    return var_v1;
}

s32 func_816005CC(u8 *arg0) {
    return ((u32)*(s16 *)(arg0 + 6) * (u32)*(s16 *)(arg0 + 4)) != 0;
}

s32 func_816005E8(void *arg0, void *arg1) {
    s32 var_v1;

    var_v1 = (*(s16 *)((u8 *)(arg1) + (0))) == (*(s16 *)((u8 *)(arg0) + (0)));
    if (var_v1 != 0) {
        var_v1 = (*(s16 *)((u8 *)(arg1) + (2))) == (*(s16 *)((u8 *)(arg0) + (2)));
        if (var_v1 != 0) {
            var_v1 = (*(s16 *)((u8 *)(arg1) + (4))) == (*(s16 *)((u8 *)(arg0) + (4)));
            if (var_v1 != 0) {
                var_v1 = (*(s16 *)((u8 *)(arg1) + (6))) == (*(s16 *)((u8 *)(arg0) + (6)));
            }
        }
    }
    return var_v1;
}

void func_81600648(u8 *arg0) {
    WidgetTreeNode *node = (WidgetTreeNode *)arg0;
    WidgetTreeNode *var_s0;

    if (func_816005CC(arg0) == 0) {
        node->visible = 0;
        return;
    }
    var_s0 = node->next;
    node->visible = 1;
    while (var_s0 != NULL) {
        if (func_816004C0((u8 *)var_s0, arg0) == 0) {
            func_81600648((u8 *)var_s0);
        }
        var_s0 = var_s0->next;
    }
}

void func_816006BC(u8 *arg0) {
    WidgetTreeNode *node = (WidgetTreeNode *)arg0;
    WidgetTreeNode *var_s0;

    if ((node->visible != 0) && (func_816005CC(arg0) != 0)) {
        for (var_s0 = node->prev; var_s0 != NULL; var_s0 = var_s0->prev) {
            if (Rect_Contains(arg0, var_s0) != 0) {
                var_s0->visible = 0;
            }
        }
    }
}

s32 func_8160072C(s16 *arg0) {
    return (u32)arg0[3] * (u32)arg0[2];
}

// The node of widget `id` in the current frame's list.
void *func_81600744(void *arg0, void *arg1) {
    WidgetTreeNode *node;

    for (node = ((WidgetTree *)arg0)->list->first; node != NULL; node = node->next) {
        if (arg1 == node->id) {
            return node;
        }
    }
    return NULL;
}

// The node of widget `id` in the previous frame's list.
void *func_81600780(void *arg0, void *arg1) {
    WidgetTreeNode *node;

    for (node = ((WidgetTree *)arg0)->previous->first; node != NULL; node = node->next) {
        if (arg1 == node->id) {
            return node;
        }
    }
    return NULL;
}

// The first node added this frame (after the list's cursor).
WidgetTreeNode *func_816007BC(void *arg0) {
    WidgetTreeList *list = ((WidgetTree *)arg0)->list;

    return list->cursor != NULL ? list->cursor->next : list->first;
}

void func_816007E0(void) {}
void func_816007E0_padding(void) {}
void func_816007E0_padding2(void) {}

// The node of widget `id` among those added this frame.
WidgetTreeNode *func_816007F8(void *arg0, void *arg1) {
    WidgetTreeNode *node;

    for (node = func_816007BC(arg0); node != NULL; node = node->next) {
        if (arg1 == node->id) {
            return node;
        }
    }
    return NULL;
}

// The node of widget `id` among those kept from before this frame (from the cursor back).
void *func_81600848(void *arg0, void *arg1) {
    WidgetTreeNode *node;

    for (node = ((WidgetTree *)arg0)->list->cursor; node != NULL; node = node->prev) {
        if (arg1 == node->id) {
            return node;
        }
    }
    return NULL;
}

void *func_81600884(void *arg0) {
    WidgetTree *tree = arg0;
    s32 node_index;

    for (node_index = 0; node_index < tree->node_count; node_index++) {
        if (tree->nodes[node_index].id == NULL) {
            func_816003C8((u8 *)&tree->nodes[node_index]);
            return &tree->nodes[node_index];
        }
    }
    return NULL;
}

void func_816008EC(void *arg0, u8 *arg1) {
    WidgetTreeList *list = ((WidgetTree *)arg0)->list;
    WidgetTreeNode *node = (WidgetTreeNode *)arg1;

    if (node == list->first) {
        list->first = node->next;
    }
    if (node == list->cursor) {
        list->cursor = node->prev;
    }
    if (node == list->last) {
        list->last = node->prev;
    }
    func_81600408(arg1);
}

// Starts a frame: the lists swap, and the new current list's nodes are marked not visible.
void func_81600954(void *arg0) {
    WidgetTree *tree = arg0;
    WidgetTreeNode *node;

    tree->previous = &tree->lists[tree->list_index];
    tree->list_index = 1 - tree->list_index;
    tree->list = &tree->lists[tree->list_index];
    tree->list->cursor = tree->list->last;
    for (node = tree->list->last; node != NULL; node = node->prev) {
        node->visible = 0;
    }
}

void func_816009C0(void *arg0, WidgetTreeNode *arg1, void *arg2, s32 arg3) {
    WidgetTreeNode *previous;

    func_816007F8(arg0, arg2);
    arg1->unk_1C = arg3;
    if (arg3 == 0) {
        previous = func_81600780(arg0, arg2);
        if (previous == NULL || previous->unk_1C == 1) {
            arg3 = 1;
        }
    }
    arg1->visible = arg3;
}

// Adds widget `id` with its rect to this frame's list.
void func_81600A34(void *arg0, void *id, s32 arg2, s32 x, s32 y, s32 width, s32 height) {
    WidgetTreeList *list;
    WidgetTreeNode *node;

    if (id != NULL) {
        node = func_81600884(arg0);
        if (node != NULL) {
            func_816003B0((u8 *)node, x, y, width, height);
            node->id = id;
            func_816009C0(arg0, node, id, arg2);
            list = ((WidgetTree *)arg0)->list;
            if (list->first != NULL) {
                list->last->next = node;
                node->prev = list->last;
                list->last = node;
            } else {
                list->last = node;
                list->first = list->last;
            }
        }
    }
}

void func_81600AF0(void *arg0, void *arg1, s32 arg2) {
    WidgetTreeNode *node;

    node = func_816007F8(arg0, arg1);
    if (node != NULL) {
        func_816009C0(arg0, node, arg1, arg2);
    }
}

// Ends a frame: works out which of this frame's widgets are visible, and drops the nodes kept from before.
void func_81600B30(void *arg0) {
    WidgetTree *tree = arg0;
    WidgetTreeNode *node;
    WidgetTreeNode *cand;
    WidgetTreeNode *cur;
    WidgetTreeNode *next;
    WidgetTreeNode *temp;
    s32 area;
    s32 found;

    for (node = tree->list->cursor; node != NULL; node = node->prev) {
        temp = func_816007F8(arg0, node->id);
        if (temp != NULL) {
            if (func_816005E8(node, temp) != 0) {
                if (temp->visible == 0) {
                    temp->unk_0C = node->unk_0C;
                } else {
                    temp->unk_0C = 0;
                }
                continue;
            }
            temp->visible = 1;
        }
        cand = NULL;
        for (cur = func_816007BC(arg0); cur != NULL; cur = cur->next) {
            if (Rect_Contains((u8 *)cur, node) != 0) {
                if ((cand != NULL) && (cur->visible == 0)) {
                    area = func_8160072C((s16 *)cur);
                    if (func_8160072C((s16 *)cand) < area) {
                        continue;
                    }
                }
                cand = cur;
            } else if ((cand == NULL) && (func_81600520(cur, tree->unk_0C) != 0)) {
                cand = cur;
            }
        }
        if (cand != NULL) {
            cand->visible = 1;
        }
    }

    node = func_816007BC(arg0);
    while (node != NULL) {
        if (node->visible == 0) {
            if (node->unk_0C < 2) {
                node->unk_0C++;
            } else if (func_81600848(arg0, node->id) != NULL) {
                found = 0;
                for (cur = func_816007BC(arg0); (cur != NULL) && (cur != node); cur = cur->next) {
                    if ((cur->visible != 0) && (func_816004C0((u8 *)node, (u8 *)cur) == 0)) {
                        found = 1;
                        break;
                    }
                }
                if (found == 0) {
                    node = node->next;
                    continue;
                }
            }
        } else {
            node->unk_0C = 0;
        }
        func_81600648((u8 *)node);
        node = node->next;
    }

    tree->list->first = func_816007BC(arg0);
    node = tree->list->cursor;
    while (node != NULL) {
        next = node->prev;
        func_816008EC(arg0, (u8 *)node);
        node = next;
    }
    tree->list->cursor = tree->list->last;
    for (node = tree->list->last; node != NULL; node = node->prev) {
        func_816006BC((u8 *)node);
    }
}

// Whether widget `id` was visible this frame (1 when it is not in the tree).
s32 func_81600DA8(void *arg0, void *arg1) {
    WidgetTreeNode *node;

    node = func_81600744(arg0, arg1);
    if (node == NULL) {
        return 1;
    }
    if (node->width <= 0) {
        return 0;
    }
    if (node->height <= 0) {
        return 0;
    }
    return node->visible;
}

void func_81600E04(void *arg0) {
}

// PORT: MainPool_AllocAligned is declared in main_pool.h


void *func_81600E28(void *pool, s32 arg1, s32 count) {
    WidgetTree *ctx;
    u8 *nodes;
    s32 node_count = count * 4 + 1;
    s32 i;

    ctx = MainPool_AllocAligned(pool, sizeof(WidgetTree), 4);
    nodes = MainPool_AllocAligned(pool, node_count * sizeof(WidgetTreeNode), 4);
    ctx->nodes = (WidgetTreeNode *)nodes;
    ctx->node_count = node_count;
    for (i = 0; i < node_count; i++) {
        func_816003C8((u8 *)&ctx->nodes[i]);
    }
    for (i = 0; i < 2; i++) {
        ctx->list_index = i;
        ctx->list = &ctx->lists[i];
        ctx->list->last = NULL;
        ctx->list->first = ctx->list->cursor = ctx->list->last;
    }
    ctx->unk_0C = arg1;
    return ctx;
}

void func_81600F0C(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4) {
    s32 right;
    s32 bottom;
    s32 x1;
    s32 pad[5];
    s32 div = 32;
    s32 xx;
    s32 cols;
    s32 rows;
    s32 tx;
    s32 ty;

    if (arg1 < 0) {
        arg3 += arg1;
        arg1 = 0;
    }
    if (arg2 < 0) {
        arg4 += arg2;
        arg2 = 0;
    }
    right = arg1 + arg3;
    if (right >= 0x281) {
        do {
            if (arg1 > 0x280) {
                arg1 = 0x280;
            }
            arg3 = 0x280 - arg1;
        } while (0);
        right = arg3 + arg1;
    }
    bottom = arg2 + arg4;
    if (bottom >= 0x1E1) {
        do {
            if (arg2 > 0x1E0) {
                arg2 = 0x1E0;
            }
            arg4 = 0x1E0 - arg2;
        } while (0);
        bottom = arg4 + arg2;
    }
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetTexturePersp(D_800D0510++, G_TP_NONE);
    gDPSetScissor(D_800D0510++, G_SC_NON_INTERLACE, arg1, arg2, right, bottom);
    gDPSetCombineMode(D_800D0510++, G_CC_DECALRGB, G_CC_DECALRGB);
    gDPPipeSync(D_800D0510++);
    x1 = right;
    bottom = arg4 + arg2;
    for (; arg2 < bottom;) {
        ty = arg2 % div;
        rows = div - ty;
        if (arg2 + rows > bottom) {
            rows = bottom - arg2;
        }
        for (xx = arg1; xx < x1;) {
            tx = xx % div;
            cols = div - tx;
            if (xx + cols > right) {
                cols = right - xx;
            }
            gDPLoadTextureBlock(D_800D0510++, arg0 + (((arg2 / div) * 20) + (xx / div)) * 0x200, G_IM_FMT_RGBA,
                                G_IM_SIZ_16b, 16, 16, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP,
                                G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(D_800D0510++, xx << 2, arg2 << 2, (xx + cols) << 2, (arg2 + rows) << 2, G_TX_RENDERTILE, tx << 4, ty << 4, 0x200, 0x200);
            xx = xx + cols;
        }
        arg2 = arg2 + rows;
    }
    gDPSetScissor(D_800D0510++, G_SC_NON_INTERLACE, 0, 0, 640, 480);
}

void func_816013EC(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4) {
    s32 right;
    s32 bottom;
    s32 x1;
    s32 pad[5];
    s32 div = 16;
    s32 xx;
    s32 cols;
    s32 rows;
    s32 tx;
    s32 ty;

    if (arg1 < 0) {
        arg3 += arg1;
        arg1 = 0;
    }
    if (arg2 < 0) {
        arg4 += arg2;
        arg2 = 0;
    }
    right = arg1 + arg3;
    if (right >= 0x141) {
        do {
            if (arg1 > 0x140) {
                arg1 = 0x140;
            }
            arg3 = 0x140 - arg1;
        } while (0);
        right = arg3 + arg1;
    }
    bottom = arg2 + arg4;
    if (bottom >= 0xF1) {
        do {
            if (arg2 > 0xF0) {
                arg2 = 0xF0;
            }
            arg4 = 0xF0 - arg2;
        } while (0);
        bottom = arg4 + arg2;
    }
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetTexturePersp(D_800D0510++, G_TP_NONE);
    gDPSetScissor(D_800D0510++, G_SC_NON_INTERLACE, arg1, arg2, right, bottom);
    gDPSetCombineMode(D_800D0510++, G_CC_DECALRGB, G_CC_DECALRGB);
    gDPPipeSync(D_800D0510++);
    x1 = right;
    bottom = arg4 + arg2;
    for (; arg2 < bottom;) {
        ty = arg2 % div;
        rows = div - ty;
        if (arg2 + rows > bottom) {
            rows = bottom - arg2;
        }
        for (xx = arg1; xx < x1;) {
            tx = xx % div;
            cols = div - tx;
            if (xx + cols > right) {
                cols = right - xx;
            }
            gDPLoadTextureBlock(D_800D0510++, arg0 + (((arg2 / div) * 20) + (xx / div)) * 0x200, G_IM_FMT_RGBA,
                                G_IM_SIZ_16b, 16, 16, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP,
                                G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(D_800D0510++, xx << 2, arg2 << 2, (xx + cols) << 2, (arg2 + rows) << 2, G_TX_RENDERTILE, tx << 4, ty << 4, 0x400, 0x400);
            xx = xx + cols;
        }
        arg2 = arg2 + rows;
    }
    gDPSetScissor(D_800D0510++, G_SC_NON_INTERLACE, 0, 0, 320, 240);
}

extern void Dma_CopyChunks(u8 *arg0, u8 *arg1, u8 *arg2);// PORT: as defined in game/src/4420.c

extern void *osViGetCurrentFramebuffer(void);
void func_816018CC(s32 arg0) {
    s32 pad_frame[2];
    s32 sp1C;
    void *sp18;
    s32 temp_v1;
    s32 var_v0;

    if ((*(u16 *)((u8 *)D_8008720C + 6) & 0x2000) && (*(u16 *)((u8 *)D_8008720C + 8) & 0x8000)) {
        sp18 = osViGetCurrentFramebuffer();
        sp1C = RomTable_GetArchiveAddress(9);
        temp_v1 = RomTable_GetArchiveAddress(9);
        if (arg0 != 0) {
            var_v0 = 4;
        } else {
            var_v0 = 1;
        }
        Dma_CopyChunks((s32)(u32)sp18, sp1C, temp_v1 + (var_v0 * 0x25800));
        Audio_PlayCue(2);
    }
}
