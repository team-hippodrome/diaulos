#include "global.h"
#include "fragment43.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void func_800542E4(s32, u8);
#include "4CC20.h"
#include "4F800.h"
#include "47580.h"
#include "44E70.h"
#include "3280.h"
#include "641E0.h"
#include "8470.h"
#include "C180.h"
#include "4AC10.h"
// PORT: Gfx_AllocDisplayList is declared in port_types.h



// PORT: Texture_Draw is declared in port_types.h


void fragment43_main(void) {
}

// Debug format strings of this file's late-rodata pool. They are not
// referenced by any code (only their block heads D_8AC07E50,
// D_8AC07F28 and D_8AC07FBC are, as sprintf/strcmp arguments); the
// const definitions reproduce the retail bytes at the head of the
// object's .rodata, one definition per 4-byte-padded string.
// Debug strings of the 8AC07E50 block; each padded to 4 bytes as in retail.
const char D_8AC07E50[] = "%02d";
const char D_8AC07E58[] = "LinkFreeZone  [%3d] size = %7d ";
const char D_8AC07E78[] = "=>";
const char D_8AC07E7C[] = "'%s'\n";
const char D_8AC07E84[] = "'ogUnlinkFreeZone [%s]\n";
const char D_8AC07E9C[] = "UnlinkFreeZone[%3d] size = %7d ";
const char D_8AC07EBC[] = "<=";
const char D_8AC07EC0[] = "'%s'";
const char D_8AC07EC8[] = "========== ERROR !!! UNLINK FREE SIZE ==========\n";
const char D_8AC07EFC[] = "\n";
const char D_8AC07F00[] = "ogUnlinkFreeZone %d og_link_depth = %d\n";

// Debug strings of the 8AC07F28 block; each padded to 4 bytes as in retail.
const s8 D_8AC07F28[] = "end";
const s8 D_8AC07F2C[] = "og_act_sub_SCB_ACT_IA() NULL Texture ! in [%s].\n";
const s8 D_8AC07F60[] = "ogCallBackScrClampU() texture = 0x%08x\n";
const s8 D_8AC07F88[] = "ogCallBackScrClampD() [%d , %d]  texture = 0x%08x \n";

// Debug strings of the 8AC07FBC block; each padded to 4 bytes as in retail.
const char D_8AC07FBC[] = "<COL1,PUSH,%d,%d,%d,255><COL2,PUSH,%d,%d,%d,255>";
const char D_8AC07FF0[] = "ogInitScrollWorkVer2() all_num %d  disp_rl_max %d disp_line_max %d  all_line %d \n";
const char D_8AC08044[] = " ";
const char D_8AC08048[] = "[%s]\n";
const char D_8AC08050[] = "[    ]\n";
const char D_8AC08058[] = "----- Tag List Start -----\n";
const char D_8AC08074[] = "----- Tag List End -----\n\n";
const char D_8AC08090[] = "%08x : ";
const char D_8AC08098[] = "%02x ";
const char D_8AC080A0[] = "\n";
const char D_8AC080A4[] = "\n";
const char D_8AC080A8[] = "///// dump_screen //////////\n";
const char D_8AC080C8[] = "////////// Chousa start !!! ////////// line(%d)\n";
const char D_8AC080FC[] = "///// found Error! Chousa line [%d] /////\n";

void Fragment43_CopyMenuColors(void) {
    typedef struct { u8 rgba[4]; } CopyColor;
    CopyColor *src = (CopyColor *)D_8AC07BA0;
    CopyColor *dst = (CopyColor *)D_8AC081B0;
    u32 i;
    for (i = 0; i < 18; i++) { dst[i] = src[i]; }
}

// Writes D_8AC081B0 = D_8AC07BA0 + bias for 18 four-byte entries, adding bias[0..3]
// to bytes 0..3 of each entry and saturating each sum at 0xFF.
void func_8AC0011C(u8 *bias) {
    u8 *dst;
    u8 *src;
    u16 sum0;
    u16 sum1;
    u16 sum2;
    u16 sum3;
    s32 i;

    dst = D_8AC081B0;
    src = D_8AC07BA0;
    for (i = 0; i < 18; i++) {
        sum0 = bias[0] + src[0];
        sum1 = bias[1] + src[1];
        sum2 = bias[2] + src[2];
        sum3 = bias[3] + src[3];
        if (sum0 >= 0x100) {
            sum0 = 0xFF;
        }
        if (sum1 >= 0x100) {
            sum1 = 0xFF;
        }
        if (sum2 >= 0x100) {
            sum2 = 0xFF;
        }
        if (sum3 >= 0x100) {
            sum3 = 0xFF;
        }
        dst[0] = sum0;
        dst[1] = sum1;
        dst[2] = sum2;
        dst[3] = sum3;
        src += 4;
        dst += 4;
    }
}

extern void UiImageNode_SetAnimationCursor(UiImageNode *arg0, u8 *arg1); // PORT: as defined in src/4F800.c
extern void UiImageNode_PlayAnimation(UiImageNode *arg0, void *arg1); // PORT: as defined in src/4F800.c
s32 func_8AC00270(s32 arg0, UiNode *arg1) // PORT: the node (was u8 *)
{
  unsigned int new_var2;
  new_var2 = 0x400;
  switch (arg0)
  {
    case 0:
      UiImageNode_SetAnimationCursor(UI_IMAGE(arg1), (u8 *)&D_8AC081F8);
      UiImageNode_PlayAnimation(UI_IMAGE(arg1), &D_8AC07C00);
      break;
    case 1:
      break;
  }
  D_8AC07C08 += new_var2;
  return 0;
}

extern u8 Save_GetAcademyEntry(s32);
void func_8AC002D8(s16 arg0, s16 arg1, u8 arg2)
{
  s32 temp_a2;
  s32 temp_v1;
  temp_v1 = 1 << arg0;
  temp_a2 = ((Save_GetAcademyEntry(arg1) & 0xFFFF) & (~temp_v1)) & 0xFF;
  if (arg2 != 0)
  {
    func_800542E4(arg1, (temp_v1 | temp_a2) & 0xFF/* PORT: extra argument dropped: temp_a2 */);
  }
}

s32 func_8AC00334(s16 arg0, s16 arg1) {
    return (Save_GetAcademyEntry((s32) arg1) >> arg0) & 1 & 0xFF;
}

extern u8 Save_GetAcademySectionClearFlag(s32);
extern s32 Save_SetAcademySectionClearFlag(s32, u8);
extern void Save_CommitTypedRecord(s32, s32);
extern s32 Save_FlushBank(s32);
s32 Fragment43_TryGrantCompletionReward(s16 arg0) {
    s32 i;
    s16 mode;
    s16 count;
    u8 all;
    u8 flag;
    mode = arg0;
    switch (mode) {
    case 0: count = 20; break;
    case 1: count = 11; break;
    case 2: count = 11; break;
    }
    all = 1;
    for (i = 0; i < count; i++) {
        all &= (u8)((Save_GetAcademyEntry(i) >> mode) & 1);
    }
    if (all == 0) {
        return 0;
    }
    switch (mode) {
    case 0: flag = Save_GetAcademySectionClearFlag(6); break;
    case 1: flag = Save_GetAcademySectionClearFlag(7); break;
    case 2: flag = Save_GetAcademySectionClearFlag(8); break;
    }
    if (flag == 0) {
    switch (mode) {
    case 0: Save_SetAcademySectionClearFlag(6, 1); break;
    case 1: Save_SetAcademySectionClearFlag(7, 1); break;
    case 2: Save_SetAcademySectionClearFlag(8, 1); break;
    }
    Save_CommitTypedRecord(19, 0);
    Save_FlushBank(3);
    return 1;
    }
    return 0;
}

extern u8 Save_GetAcademySectionClearFlag(s32);
s32 func_8AC004E0(s16 arg0) {
    s32 result = 0;
    switch (arg0) {
    case 0:
        if ((Save_GetAcademySectionClearFlag(0) == 1) && (Save_GetAcademySectionClearFlag(3) == 1) && (Save_GetAcademySectionClearFlag(6) == 1)) {
            result = 1;
        }
        break;
    case 1:
        if ((Save_GetAcademySectionClearFlag(1) == 1) && (Save_GetAcademySectionClearFlag(4) == 1) && (Save_GetAcademySectionClearFlag(7) == 1)) {
            result = 1;
        }
        break;
    case 2:
        if ((Save_GetAcademySectionClearFlag(2) == 1) && (Save_GetAcademySectionClearFlag(5) == 1) && (Save_GetAcademySectionClearFlag(8) == 1)) {
            result = 1;
        }
        break;
    }
    return result;
}

void func_8AC005D8(void) { gDPPipeSync(D_800D0510++); gDPSetScissor(D_800D0510++, G_SC_NON_INTERLACE, D_8AC08514, D_8AC08516, D_8AC08518, D_8AC0851A); }

// PORT: func_8AC005D8 is declared in fragment43.h
void func_8AC006B8(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    D_8AC08514 = (s16) arg0;
    D_8AC08516 = (s16) arg1;
    D_8AC08518 = (s16) arg2;
    D_8AC0851A = (s16) arg3;
    func_8AC005D8();
}

void func_8AC006F4(void) {
    D_8AC08514 = 0;
    D_8AC08516 = 0;
    D_8AC08518 = 0x280;
    D_8AC0851A = 0x1E0;
    func_8AC005D8();
}

void func_8AC00738(void) {
    D_8AC08514 = 0;
    D_8AC08516 = 0;
    D_8AC08518 = 0x280;
    D_8AC0851A = 0x1E0;
    func_8AC005D8();
}

// PORT: func_8AC005D8 is declared in fragment43.h
// PORT: v0 unused: fragment44 reads it only as `r * 0` (a matching fake).
void func_8AC0077C(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    D_8AC08514 = (s16) arg0; D_8AC08516 = (s16) arg1; D_8AC08518 = (s16) arg2; D_8AC0851A = (s16) arg3; func_8AC005D8();
}

extern s16 D_8AC08514; extern s16 D_8AC08516; extern s16 D_8AC08518; extern s16 D_8AC0851A; extern void func_8AC005D8();
void func_8AC007B8(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
 D_8AC08514 = (s16) arg0; D_8AC08516 = (s16) arg1; D_8AC08518 = (s16) (arg0 + arg2); D_8AC0851A = (s16) (arg1 + arg3); func_8AC005D8();
}

void func_8AC007FC(void) {
    D_8AC0851E = 1;
}

void func_8AC0080C(s16 arg0) {
    D_8AC08522 = arg0;
}

void func_8AC00824(void) {
    D_8AC0851E = 0;
}

void func_8AC00830(void) {
    D_8AC0851C = 2;
}

s32 func_8AC00840(void) {
    D_8AC08520 = 0;
    if (D_8AC0851E == 1) {
        if (D_8AC0851C > 0) {
            D_8AC0851C -= 1;
        } else {
            D_8AC08520 = -1;
        }
    } else {
        func_8AC00830();
    }
    if (D_8AC08522 > 0) {
        D_8AC08522 -= 1;
        return 1;
    }
    if (D_8AC08520 == 0) {
        return 1;
    }
    return 0;
}

s32 func_8AC008E4(void) {
    if (D_8AC08520 == 0) {
        return 1;
    }
    return 0;
}

void func_8AC00908(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4) {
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

void func_8AC00DE8(void) {
    D_8AC08524 = 0;
}

// PORT: UiTree_FindNode is declared in 4F800.h

// Looks up the nodes tagged "WP00" to "WP99" under arg0 (D_8AC07E50 is the format "%02d"),
// appends each one found to the D_8AC08528 list and sets bit 1 of its halfword at +2.
void func_8AC00DF4(UiNode *arg0) { // PORT: the page is a pointer (was s32)
    s32 i;
    UiNode *node;
    u16 digits;
    s8 text[4];
    u32 tag;

    tag = 0x57503030;
    if (D_8AC08524 >= 0 && D_8AC08524 < 100) {
        i = 0;
        do {
            sprintf((char *)text, D_8AC07E50, i);
            digits = (text[0] << 8) | text[1];
            tag = (tag & 0xFFFF0000) | (digits & 0xFFFF);
            node = UiTree_FindNode(arg0, tag);
            if (node != NULL) {
                D_8AC08528[D_8AC08524] = node;
                node->status |= UI_NODE_STATUS_VISIBLE;
                D_8AC08524++;
            }
            i++;
        } while (i != 100);
    }
}

void func_8AC00F04(u8 *arg0) { // PORT: the background image is a pointer (was s32)
    s32 i;
    UiNode *node;

    if ((D_8AC08524 >= 0) && (D_8AC08524 < 0x64)) {
        for (i = 0; i < D_8AC08524; i++) {
            node = D_8AC08528[i];
            if ((node != NULL) && ((node->status & UI_NODE_STATUS_VISIBLE) != 0)) {
                func_8AC00908(arg0, node->x, node->y, node->width, node->height);
            }
        }
    }
}

s32 func_8AC00FAC(u8 arg0) {
    s32 var_s0;
    u8 temp_v0;
    var_s0 = arg0;
loop_1:
    temp_v0 = Pokemon_GetPreEvolution(var_s0);
    if (temp_v0 != 0) {
        var_s0 = temp_v0 & 0xFF;
        goto loop_1;
    }
    return var_s0;
}

void func_8AC00FEC(void) {
    D_8AC086B8 = 1;
}

// PORT: main_pool_push_state is declared in main_pool.h

// Main-pool marks: the push mark (tag word, active byte) followed by the two
// pop marks. 24 bytes, pinned at 0x8AC09798 by
// linker_scripts/us/datamig_bss.ld.
//
// The record is declared inside func_8AC00FFC because that changes how IDO 7.1
// addresses it: a function-local static keeps the symbol in the `%hi`/`%lo`
// immediate pair (`lui $at, %hi(SYM)` then `sw .., %lo(SYM)+offset($at)`), while
// a file-scope static is materialized into a general register first
// (`lui a0, %hi(SYM)` / `addiu a0, a0, %lo(SYM)`) and costs an extra
// instruction for the same two stores.

void func_8AC00FFC(s32 arg0) {
    static struct {
        s32 pushTag;
        u8 pushActive;
    } sPoolMark;
    s32 i;
    s32 result;

    result = main_pool_push_state(arg0);
    sPoolMark.pushActive = 0;
    sPoolMark.pushTag = arg0;
    for (i = 0; i < D_8AC086B8; i++) {} // karodo: the retail build keeps this empty delay loop.
    D_8AC086C0[D_8AC086B8] = result;
    D_8AC086B8++;
}



// PORT: main_pool_pop_state is declared in main_pool.h

void func_8AC01064(s32 arg0) {
    static Fragment43PoolPopMark sPoolPopMark;
    s32 i;
    s32 result;
    sPoolPopMark.tag_before = arg0;
    sPoolPopMark.active_before = 0;
    StageLoader_WaitForRetrace();
    result = main_pool_pop_state(arg0);
    D_8AC086B8--;
    sPoolPopMark.active_after = 0;
    sPoolPopMark.tag_after = arg0;
    for (i = 0; i < D_8AC086B8; i++) {} // karodo: empty delay loop in retail.
    if (result) {}
}

extern void Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
s32 func_8AC010D4(u8 *arg0, u16 arg1, u16 arg2) {
    if (arg0 == NULL) {
        return 0;
    }
    Gfx_LoadTextureBlock(Texture_GetData(arg0), (*(u8 *)((u8 *)(arg0) + (4))), (*(u8 *)((u8 *)(arg0) + (5))), (*(u16 *)((u8 *)(arg0) + (0))), (s32) (*(u16 *)((u8 *)(arg0) + (2))), 1, 0, 0, 0, (s32) arg1, (s32) arg2, 0, 0);
    return 1;
}

void Fragment43_DrawDarkOverlayRect(s16 arg0, s16 arg1, s16 arg2, s16 arg3) {
    gSPDisplayList(D_800D0510++, D_8AC07C10);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0, 0, 0, 128);
    gDPLoadTextureBlock(D_800D0510++, D_8AC07D18, G_IM_FMT_IA, G_IM_SIZ_16b, 4, 1, 0, G_TX_CLAMP, G_TX_CLAMP, 0, 0, 0, 0);
    gSPTextureRectangle(D_800D0510++, arg0 * 4, arg1 * 4,
        (arg0 + arg2) * 4, (arg1 + arg3) * 4, G_TX_RENDERTILE, 0, 0, 0, 0);
}


// PORT: Text_GetString is declared in port_types.h
s16 func_8AC01354(F43TextEntry *arg0, s32 arg1) {
    s16 count;
    s32 i;
    s32 comparison;

    count = 0;
    for (i = 0; i < arg1; i++) {
        arg0->text = Text_GetString(arg0->archive, arg0->entry);
        arg0->width = Font_MeasureTextExtent(8, 0, arg0->text);
        comparison = HAL_Strcmp((const s8 *)arg0->text, D_8AC07F28);
        arg0++;
        if (comparison == 0) {
            break;
        }
        count++;
    }
    return count;
}

s32 Fragment43_DrawTextEntries(s16 arg0, s16 arg1, F43TextEntry *arg2, s32 arg3, s16 arg4) { // PORT: the entries are a pointer (was s32)
    typedef F43TextEntry TextEntry;
    s16 width = -1;
    s32 i;
    D_8AC099B8 = 0;
    D_8AC099BA = 0;
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    for (i = 0; i < arg3; i++, arg2++) {
        if (arg4 == i) {
            D_8AC099B8 = arg0 + arg2->x - 10;
            D_8AC099BA = arg1 + arg2->y - 5;
        }
        if (arg2->state > 0) {
            if (arg4 == i) {
                arg2->state = 2;
                width = Font_MeasureTextExtent(8, 0, arg2->text) + 20;
                Font_SetEnvColor(arg2->selected[0], arg2->selected[1], arg2->selected[2], arg2->selected[3]);
            } else {
                arg2->state = 1;
                Font_SetEnvColor(arg2->normal[0], arg2->normal[1], arg2->normal[2], arg2->normal[3]);
            }
            Font_Printf(arg0 + arg2->x, arg1 + arg2->y, arg2->text);
        }
    }
    Font_EndDraw();
    return width;
}

void func_8AC01574(s16 arg0, s16 arg1, F43TextEntry *arg2, s32 arg3, s16 arg4) {
    Fragment43_DrawTextEntries(arg0, arg1, arg2, arg3, arg4);
}

void func_8AC015B0(s16 arg0, s16 arg1, F43TextEntry *arg2, s32 arg3, s16 arg4) {
    s32 temp_v0;
    s16 temp_a2;
    temp_v0 = Fragment43_DrawTextEntries(arg0, arg1, arg2, arg3, arg4);
    temp_a2 = (s16) temp_v0;
    if (temp_v0 > 0) {
        Ui_DrawGoldCorners(D_8AC099B8, D_8AC099BA, temp_a2, 0x1E);
        return;
    }
    Ui_DrawGoldCorners(D_8AC099B8, D_8AC099BA, 0x1E, 0x1E);
}

void func_8AC01634(F43Widget *arg0) {
    arg0->node->x = arg0->u.pin.x - D_8AC099BC[0];
    arg0->node->y = arg0->u.pin.y - D_8AC099BC[1];
}

void func_8AC01664(F43Widget *arg0) {
    F43Widget *parent = arg0->u.follow.parent;

    arg0->node->x = (parent->x + arg0->u.follow.dx) - D_8AC099BC[0];
    arg0->node->y = (parent->y + arg0->u.follow.dy) - D_8AC099BC[1];
}

void func_8AC016A8(F43Widget *p) {
    s16 x, y, dx, dy;
    UiNode *dest;
    F43Widget *parent;
    u8 r, g, b, a;

    dest = p->node;
    parent = p->u.rect.parent;
    x = parent->x;
    y = parent->y;
    dx = p->u.rect.dx;
    dy = p->u.rect.dy;
    dest->x = x + dx - D_8AC099BC[0];
    dest->y = y + dy - D_8AC099BC[1];
    r = p->u.rect.color[0];
    g = p->u.rect.color[1];
    b = p->u.rect.color[2];
    a = p->u.rect.color[3];
    gSPDisplayList(D_800D0510++, D_80094DB8);
    Gfx_FillRectRgba((s16)(x + p->u.rect.left), (s16)(y + p->u.rect.top), (s16)(dx + p->u.rect.right),
                     (s16)(dy + p->u.rect.bottom), r, g, b, a);
}

void Fragment43_DrawForwardTextureStrip(F43Widget *arg0) {
    s16 x, y, dx, dy;
    F43Widget *parent;
    typeof(arg0->u.strip) *draw;

    draw = &arg0->u.strip;
    parent = draw->parent;
    x = parent->x;
    y = parent->y;
    dx = arg0->x - x;
    dy = draw->dy;
    gSPDisplayList(D_800D0510++, D_8AC07C10);
    gDPSetPrimColor(D_800D0510++, 0, 0, draw->prim[0], draw->prim[1], draw->prim[2], draw->prim[3]);
    gDPSetEnvColor(D_800D0510++, draw->env[0], draw->env[1], draw->env[2], draw->env[3]);
    Texture_LoadBlock(draw->texture);
    gSPTextureRectangle(D_800D0510++, (x + draw->left) << 2, (y + draw->top) << 2,
        (x + dx + draw->right) << 2, (y + dy + draw->bottom) << 2,
        G_TX_RENDERTILE, 0, 0, 0, 0x400);
}

void Fragment43_DrawReverseTextureStrip(F43Widget *arg0) {
    s16 x, y, dx, dy;
    F43Widget *parent;
    typeof(arg0->u.strip) *draw;

    draw = &arg0->u.strip;
    parent = draw->parent;
    x = parent->x;
    y = parent->y;
    dx = arg0->x - x;
    dy = draw->dy;
    gSPDisplayList(D_800D0510++, D_8AC07C10);
    gDPSetPrimColor(D_800D0510++, 0, 0, draw->prim[0], draw->prim[1], draw->prim[2], draw->prim[3]);
    gDPSetEnvColor(D_800D0510++, draw->env[0], draw->env[1], draw->env[2], draw->env[3]);
    Texture_LoadBlock(draw->texture);
    gSPTextureRectangle(D_800D0510++, (x + draw->left) << 2, (y + draw->top) << 2,
        (x + dx + draw->right) << 2, (y + dy + draw->bottom) << 2,
        G_TX_RENDERTILE, 0, draw->bottom << 5, 0, -0x400);
}

void func_8AC01B74(F43Widget *arg0) {
    UiNode *node;
    typeof(arg0->u.strip) *p;
    F43Widget *parent;
    s16 x, y, dx, dy;
    s32 x1, y1;

    p = &arg0->u.strip;
    node = arg0->node;
    parent = p->parent;
    x = parent->x;
    y = parent->y;
    dx = p->dx;
    dy = p->dy;
    x1 = x + dx;
    node->x = x1 - D_8AC099BC[0];
    y1 = y + dy;
    node->y = y1 - D_8AC099BC[1];
    gSPDisplayList(D_800D0510++, D_8AC07C10);
    gDPSetPrimColor(D_800D0510++, 0, 0, p->prim[0], p->prim[1], p->prim[2], p->prim[3]);
    gDPSetEnvColor(D_800D0510++, p->env[0], p->env[1], p->env[2], p->env[3]);
    Texture_LoadBlock(p->texture);
    // right and bottom are the width and height here
    gSPTextureRectangle(D_800D0510++, (x + p->left) << 2, (y + p->top) << 2,
        ((u32)x1 + p->right) << 2, (y1 + p->bottom) << 2,
        0, 0, 0, 0, 0x400);
}

void func_8AC01D88(F43Widget *p) {
    typeof(p->u.clip) *q = &p->u.clip;
    UiNode *output;
    F43Widget *parent;
    s16 x;
    s16 y;
    s16 dx;
    s16 dy;

    output = p->node;
    parent = q->parent;
    dx = q->dx;
    x = parent->x;
    dy = q->dy;
    y = parent->y;
    output->x = x + dx - D_8AC099BC[0];
    output->y = y + dy - D_8AC099BC[1];
    if (p->ready == 0) {
        p->ready = 1;
        return;
    }
    D_8AC099C0 = x + q->left;
    D_8AC099C2 = y + q->top;
    D_8AC099C4 = x + q->right + dx;
    D_8AC099C6 = y + q->bottom + dy;
    gSPDisplayList(D_800D0510++, D_8AC07C50);
    Texture_LoadBlock(q->texture);
    gSPTextureRectangle(D_800D0510++, D_8AC099C0 * 4, D_8AC099C2 * 4,
                        D_8AC099C4 * 4, D_8AC099C6 * 4,
                        G_TX_RENDERTILE, 0, 0, 0, 0x400);
}

void func_8AC01F20(F43Widget *arg0) {
    UiNode *node = arg0->node;

    if (arg0->ready == 0) {
        arg0->ready = 1;
        node->status &= ~UI_NODE_STATUS_VISIBLE;
        return;
    }
    node->status |= UI_NODE_STATUS_VISIBLE;
    func_8AC0077C(D_8AC099C0, D_8AC099C2, D_8AC099C4, D_8AC099C6);
}

void func_8AC01F8C(F43Widget *arg0) {
    gSPDisplayList(D_800D0510++, D_80094DB8);
    arg0->node->x = D_80087E50[(u16)((u32)arg0->u.wave.step * (arg0->u.wave.counter & arg0->u.wave.mask)) >> 4] *
                    arg0->u.wave.amplitude + arg0->nodeX;
    arg0->u.wave.counter++;
}

// Loader-cleared state between the main-pool marks and func_8AC0202C's
// D_8AC099C8 (0x8AC097B0-0x8AC099C8), used by functions still in asm. It keeps
// the function-local static below at its retail address in the .bss pinned by
// linker_scripts/us/datamig_bss.ld.
static u8 D_8AC097B0[0x218];

void func_8AC0202C(F43Widget *arg0) {
    static unk_D_8AC099C8 D_8AC099C8;
    typeof(arg0->u.image) *d;
    UiNode *node;
    u16 w, h;
    u8 er, eg, eb, ea;
    u32 pr;
    u8 pg, pb, pa;
    u16 x, y;
    u8 *e;
    u16 nw, nh;

    d = &arg0->u.image;
    node = arg0->node;
    x = arg0->x;
    y = arg0->y;
    if (node == NULL) {
        D_8AC099C8.unk_00 = 0;
        D_8AC099C8.unk_04 = 0;
        nw = 0;
        nh = 0;
    } else {
        D_8AC099C8.unk_00 = (void *)(intptr_t)node->id; // PORT: the node's id word
        D_8AC099C8.unk_04 = 0;
        nw = node->width;
        nh = node->height;
    }
    if (d->texture == NULL) {
        w = 0;
        h = 0;
    } else {
        w = *(u16 *)d->texture;
        h = ((u16 *)d->texture)[1];
    }
    pr = d->prim[0];
    pg = d->prim[1];
    pb = d->prim[2];
    pa = d->prim[3];
    e = d->env;
    er = e[0];
    eg = e[1];
    eb = e[2];
    ea = e[3];
    gSPDisplayList(D_800D0510++, D_8AC07C10);
    gDPSetPrimColor(D_800D0510++, 0, 0, pr, pg, pb, pa);
    gDPSetEnvColor(D_800D0510++, er, eg, eb, ea);
    if (d->texture != NULL) {
        Texture_LoadBlock(d->texture);
    }
    switch (d->mode) {
    case 0:
        Texture_Draw(x, y, d->texture, 0, 0);
        break;
    case 1:
        gSPTextureRectangleFlip(D_800D0510++, x * 4, y * 4, (x + h) * 4, (y + w) * 4, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
        break;
    case 2:
        gSPTextureRectangle(D_800D0510++, x * 4, y * 4, (x + w) * 4, (y + h) * 4, G_TX_RENDERTILE, w << 5, 0, -0x400, 0x400);
        break;
    case 3:
        gSPTextureRectangle(D_800D0510++, x * 4, y * 4, (x + w) * 4, (y + h) * 4, G_TX_RENDERTILE, 0, h << 5, 0x400, -0x400);
        break;
    case 4:
        gSPTextureRectangleFlip(D_800D0510++, x * 4, y * 4, (x + h) * 4, (y + w) * 4, G_TX_RENDERTILE, w << 5, 0, -0x400, 0x400);
        break;
    case 5:
        gSPTextureRectangleFlip(D_800D0510++, x * 4, y * 4, (x + h) * 4, (y + w) * 4, G_TX_RENDERTILE, 0, h << 5, 0x400, -0x400);
        break;
    case 6:
        gSPTextureRectangle(D_800D0510++, x * 4, y * 4, (x + nw) * 4, (y + nh) * 4, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
        break;
    }
}



// PORT: ResourceManager_GetTexture is declared in port_types.h

// The motion of a widget node: runs before every draw (event 1) with the widget as the node's user data.
s32 func_8AC02564(s32 arg0, UiNode *arg1) { // PORT: typed widget and node (were N64 offsets)
    F43Widget *s0 = arg1->userData;
    UiNode *v1 = s0->node;

    UiTree_GetDrawOrigin(D_8AC099BC);
    s0->x = v1->x + D_8AC099BC[0];
    s0->y = v1->y + D_8AC099BC[1];

    switch (arg0) {
    case 0:
        s0->ready = 0;
        switch (s0->kind) {
        case 6:
            s0->u.wave.counter = 0;
            break;
        case 10:
            s0->u.image.texture = ResourceManager_GetTexture(((UiImageNode *)v1)->archive, ((UiImageNode *)v1)->entry);
            v1->status &= ~UI_NODE_STATUS_VISIBLE;
            break;
        default:
            v1->status &= ~UI_NODE_STATUS_VISIBLE;
            break;
        }
        s0->startX = s0->x;
        s0->startY = s0->y;
        s0->nodeX = v1->x;
        s0->nodeY = v1->y;
        break;
    case 1:
        if (s0->ready > 0) {
            switch (s0->kind) {
            case 6:
            case 10:
                break;
            default:
                v1->status |= UI_NODE_STATUS_VISIBLE;
                break;
            }
        }
        switch (s0->kind) {
        case 1: func_8AC01634(s0); break;
        case 2: func_8AC01664(s0); break;
        case 3: func_8AC016A8(s0); break;
        case 7: Fragment43_DrawForwardTextureStrip(s0); break;
        case 8: Fragment43_DrawReverseTextureStrip(s0); break;
        case 4: func_8AC01B74(s0); break;
        case 5: func_8AC01D88(s0); break;
        case 9: func_8AC01F20(s0); break;
        case 6: func_8AC01F8C(s0); break;
        case 10: func_8AC0202C(s0); break;
        default: break;
        }
        if (s0->ready == 0) {
            s0->ready = 1;
        }
        break;
    }
    s0->kind = 0;
    return 0;
}

void func_8AC02770(UiNode *arg0, s32 arg1, F43Widget *arg2, s16 arg3) { // PORT: typed (were s32 / void *)
    UiNode *v0;

    bzero(arg2, sizeof(*arg2));
    v0 = func_8AC06D8C(arg0, arg1);
    arg2->node = v0;
    arg2->kind = arg3;
    UiNode_SetCallback(v0, func_8AC02564, arg2);
}

// Also tints the image node: render mode 1, prim color arg3 (0xRRGGBBAA).
void func_8AC027D0(UiNode *arg0, s32 arg1, F43Widget *arg2, u32 arg3) { // PORT: typed (were s32 / void *)
    UiImageNode *v0;

    v0 = (UiImageNode *)func_8AC06D8C(arg0, arg1);
    bzero(arg2, sizeof(*arg2));
    arg2->node = &v0->node;
    UiNode_SetCallback(&v0->node, func_8AC02564, arg2);
    UiColor_Set(v0->primColor, arg3);
    v0->renderMode = 1;
}

// Also tints the image node: render mode 2, prim color arg3 and env color arg4 (0xRRGGBBAA).
void func_8AC02830(UiNode *arg0, s32 arg1, F43Widget *arg2, u32 arg3, u32 arg4) { // PORT: typed (were s32 / void *)
    UiImageNode *v0;

    v0 = (UiImageNode *)func_8AC06D8C(arg0, arg1);
    bzero(arg2, sizeof(*arg2));
    arg2->node = &v0->node;
    UiNode_SetCallback(&v0->node, func_8AC02564, arg2);
    UiColor_Set(v0->primColor, arg3);
    UiColor_Set(v0->envColor, arg4);
    v0->renderMode = 2;
}

extern s32 Font_SetLetterSpacing(s32);
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...);// PORT: as defined in game/src/47580.c
// Draws the string in a text node's user data with the node's font and colors.
s32 func_8AC02898(s32 arg0, UiNode *arg1) { // PORT: typed text node (was an N64-offset struct)
    UiTextNode *text = (UiTextNode *)arg1;
    s16 pos[2];
    s16 x, y;

    switch (arg0) {
    case 0:
        arg1->status &= ~UI_NODE_STATUS_VISIBLE;
        break;
    case 1:
        UiTree_GetDrawOrigin(pos);
        x = pos[0] + arg1->x;
        y = pos[1] + arg1->y;
        Font_ResetDrawState();
        Font_SetActive(text->font, 0);
        Font_SetEnvColor(text->color[0], text->color[1], text->color[2], text->color[3]);
        Font_SetPrimColor(text->color2[0], text->color2[1], text->color2[2], text->color2[3]);
        Font_SetLetterSpacing(0);
        Font_SetLineHeight(text->spacing);
        Font_PrintfAligned(x, y, text->align, (const char *)arg1->userData);
        Font_EndDraw();
        break;
    }
    return 0;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
s32 func_8AC02998(s32 arg0, UiNode *arg1) { // PORT: typed node and block (were N64 offsets)
    DualTexture43State *temp_v1 = arg1->userData;

    switch (arg0) {
        case 0:
            temp_v1->image = ResourceManager_GetTexture(((UiImageNode *)arg1)->archive, ((UiImageNode *)arg1)->entry);
            break;
        case 1:
            UiTree_GetDrawOrigin(D_8AC099BC);
            temp_v1->left = arg1->x + D_8AC099BC[0];
            temp_v1->top = arg1->y + D_8AC099BC[1];
            break;
    }
    return 0;
}

extern s32 Texture_GetWidth(u16 *);
extern s32 Texture_GetHeight(u16 *);
// PORT: Gfx_LoadTextureTile is declared in 44E70.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
s32 Fragment43_SecondaryTextureCallback(s32 arg0, UiNode *arg1) { // PORT: typed image node (was an N64-offset struct)
    UiImageNode *node = (UiImageNode *)arg1;
    DualTexture43State *state;
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
    state = arg1->userData;
    switch (arg0) {
    case 0:
        state->second = (u8 *)ResourceManager_GetTexture(node->archive, node->entry);
        state->format = Texture_GetFormat(state->second);
        state->size = Texture_GetSize(state->second);
        state->width = Texture_GetWidth((u16 *)state->image);
        state->second_width = Texture_GetWidth((u16 *)state->second);
        state->height = Texture_GetHeight((u16 *)state->second);
        break;
    case 1:
        if (arg1->status & UI_NODE_STATUS_VISIBLE) {
            UiTree_GetDrawOrigin(D_8AC099BC);
            state->x = D_8AC099BC[0] + arg1->x;
            state->y = D_8AC099BC[1] + arg1->y;
            if (state->y > 0) {
                left = state->left + state->width;
                top = state->top;
                right = state->x;
                bottom = state->y + state->height;
                gSPDisplayList(D_800D0510++, D_8AC07C50);
                Gfx_LoadTextureTile((u8 *)state->second, state->format, state->size,
                    state->second_width, state->height, 4, 0, 4, (state->height - 1) << 2,
                    0, G_TX_CLAMP, G_TX_CLAMP, 0, 0, 0, 0);
                gDPPipeSync(D_800D0510++);
                gSPTextureRectangle(D_800D0510++, left << 2, top << 2,
                    right << 2, bottom << 2, G_TX_RENDERTILE, 0, 0, 0, 0x400);
            }
        }
        break;
    }
    return 0;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8AC02C80(UiNode *arg0, s32 arg1, s32 arg2, DualTexture43State *arg3) { // PORT: typed (were s32 / void *)
    bzero(arg3, sizeof(*arg3));
    arg3->first = func_8AC06D8C(arg0, arg1);
    arg3->second_node = func_8AC06D8C(arg0, arg2);
    UiNode_SetCallback(arg3->first, func_8AC02998, arg3);
    UiNode_SetCallback(arg3->second_node, Fragment43_SecondaryTextureCallback, arg3);
}

s32 func_8AC02D04(s32 arg0, UiNode *arg1) { // PORT: typed node and block (were N64 offsets)
    DualTexture43State *temp_v1 = arg1->userData;

    switch (arg0) {
        case 0:
            temp_v1->image = ResourceManager_GetTexture(((UiImageNode *)arg1)->archive, ((UiImageNode *)arg1)->entry);
            break;
        case 1:
            UiTree_GetDrawOrigin(D_8AC099BC);
            temp_v1->left = arg1->x + D_8AC099BC[0];
            temp_v1->top = arg1->y + D_8AC099BC[1];
            break;
    }
    return 0;
}

extern s32 Texture_GetWidth(u16 *);
extern s32 Texture_GetHeight(u16 *);
// PORT: Gfx_LoadTextureTile is declared in 44E70.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
s32 Fragment43_DualTextureCallback(s32 arg0, UiNode *arg1) { // PORT: typed image node (was an N64-offset struct)
    UiImageNode *node = (UiImageNode *)arg1;
    DualTexture43State *state;
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
    state = arg1->userData;
    switch (arg0) {
    case 0:
        state->second = (u8 *)ResourceManager_GetTexture(node->archive, node->entry);
        state->format = Texture_GetFormat(state->image);
        state->size = Texture_GetSize(state->image);
        state->width = Texture_GetWidth((u16 *)state->image);
        state->second_width = Texture_GetWidth((u16 *)state->second);
        state->height = Texture_GetHeight((u16 *)state->image);
        break;
    case 1:
        if (arg1->status & UI_NODE_STATUS_VISIBLE) {
            UiTree_GetDrawOrigin(D_8AC099BC);
            state->x = D_8AC099BC[0] + arg1->x;
            state->y = D_8AC099BC[1] + arg1->y;
            if (state->y > 0) {
                left = state->left;
                top = state->top;
                right = state->x + state->second_width;
                bottom = state->y;
                gSPDisplayList(D_800D0510++, D_8AC07C50);
                Gfx_LoadTextureTile((u8 *)state->image, state->format, state->size,
                    state->width, state->height, 0, 0, state->width - 1, state->height - 1,
                    0, G_TX_CLAMP, G_TX_CLAMP, 0, 0, 0, 0);
                gSPTextureRectangle(D_800D0510++, left << 2, top << 2,
                    right << 2, bottom << 2, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
            }
        }
        break;
    }
    return 0;
}

void func_8AC02FCC(UiNode *arg0, s32 arg1, s32 arg2, DualTexture43State *arg3) { // PORT: typed (were s32 / void *)
    bzero(arg3, sizeof(*arg3));
    arg3->first = func_8AC06D8C(arg0, arg1);
    arg3->second_node = func_8AC06D8C(arg0, arg2);
    UiNode_SetCallback(arg3->first, func_8AC02D04, arg3);
    UiNode_SetCallback(arg3->second_node, Fragment43_DualTextureCallback, arg3);
}

s32 func_8AC03050(s32 arg0, UiNode *arg1) { // PORT: typed node and block (were N64 offsets)
    DualTexture43State *temp_v1 = arg1->userData;

    switch (arg0) {
        case 0:
            temp_v1->image = ResourceManager_GetTexture(((UiImageNode *)arg1)->archive, ((UiImageNode *)arg1)->entry);
            break;
        case 1:
            UiTree_GetDrawOrigin(D_8AC099BC);
            temp_v1->left = arg1->x + D_8AC099BC[0];
            temp_v1->top = arg1->y + D_8AC099BC[1];
            break;
    }
    return 0;
}

extern s32 Texture_GetWidth(u16 *);
extern s32 Texture_GetHeight(u16 *);
// PORT: Gfx_LoadTextureTile is declared in 44E70.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
s32 Fragment43_ClippedTextureCallback(s32 arg0, UiNode *arg1) { // PORT: typed image node (was an N64-offset struct)
    UiImageNode *node = (UiImageNode *)arg1;
    DualTexture43State *state;
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
    state = arg1->userData;
    D_8AC07D20 = arg1->id;
    switch (arg0) {
    case 0:
        state->second = (u8 *)ResourceManager_GetTexture(node->archive, node->entry);
        state->format = Texture_GetFormat(state->second);
        state->size = Texture_GetSize(state->second);
        state->width = Texture_GetWidth((u16 *)state->image);
        state->second_width = Texture_GetWidth((u16 *)state->second);
        state->height = Texture_GetHeight((u16 *)state->image);
        break;
    case 1:
        if (arg1->status & UI_NODE_STATUS_VISIBLE) {
            UiTree_GetDrawOrigin(D_8AC099BC);
            state->x = D_8AC099BC[0] + arg1->x;
            state->y = D_8AC099BC[1] + arg1->y;
            if ((state->top < 480) && (state->y + state->height > 0)) {
                left = state->left + state->width;
                top = state->top - 1;
                right = state->x;
                bottom = state->y + state->height - 1;
                gSPDisplayList(D_800D0510++, D_8AC07C50);
                Gfx_LoadTextureTile((u8 *)state->image, state->format, state->size,
                    state->width, state->height, 0, 0, state->width - 1, state->height,
                    0, G_TX_CLAMP, G_TX_CLAMP, 0, 0, 0, 0);
                gSPTextureRectangle(D_800D0510++, left << 2, top << 2,
                    right << 2, bottom << 2, G_TX_RENDERTILE, 64, 0, 0, 0x400);
            }
        }
        break;
    }
    return 0;
}

void func_8AC03334(UiNode *arg0, s32 arg1, s32 arg2, DualTexture43State *arg3) { // PORT: typed (were s32 / void *)
    bzero(arg3, sizeof(*arg3));
    arg3->first = func_8AC06D8C(arg0, arg1);
    arg3->second_node = func_8AC06D8C(arg0, arg2);
    UiNode_SetCallback(arg3->first, func_8AC03050, arg3);
    UiNode_SetCallback(arg3->second_node, Fragment43_ClippedTextureCallback, arg3);
}

extern s32 Texture_GetWidth(u16 *);
extern s32 Texture_GetHeight(u16 *);
extern void Gfx_LoadMultiBlock(u8 *, s32, s32, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);


s32 func_8AC033B8(s32 arg0, UiNode *arg1) { // PORT: typed node (was an N64-offset struct)
    s16 pos[2];
    s16 x, y, w, h;
    Sprite43Tile *tile;
    u8 *data;
    s16 width, height, size;
    s16 format;
    u8 *image;
    u8 primR, primG, primB, primA, level;
    u8 envR, envG, envB, envA;

    tile = arg1->userData;
    image = tile->image;
    primR = tile->primR;
    primG = tile->primG;
    primB = tile->primB;
    primA = tile->primA;
    level = tile->level;
    envR = tile->envR;
    envG = tile->envG;
    envB = tile->envB;
    envA = tile->envA;
    switch (arg0) {
    case 0:
        break;
    case 1:
        UiTree_GetDrawOrigin(pos);
        x = arg1->x + pos[0];
        y = arg1->y + pos[1];
        w = arg1->width;
        h = arg1->height;
        data = Texture_GetData(image);
        width = Texture_GetWidth((u16 *)image);
        height = Texture_GetHeight((u16 *)image);

        size = Texture_GetSize(image);
        if (size == 0) {}  // FAKE
        format = Texture_GetFormat(image);
        gSPDisplayList(D_800D0510++, D_8AC07D28);
        switch (tile->mode) {
        case 1:
            gDPSetCombineLERP(D_800D0510++, NOISE, K5, PRIM_LOD_FRAC, PRIMITIVE, TEXEL1, TEXEL0, PRIMITIVE,
                              TEXEL0, ENVIRONMENT, COMBINED, NOISE, COMBINED, 0, 0, 0, PRIM_LOD_FRAC);
            break;
        case 2:
            gDPSetCombineLERP(D_800D0510++, NOISE, K5, PRIM_LOD_FRAC, PRIMITIVE, PRIMITIVE, TEXEL1,
                              ENVIRONMENT, TEXEL0, ENVIRONMENT, COMBINED, NOISE, COMBINED, 0, 0, 0,
                              PRIM_LOD_FRAC);
            break;
        case 3:
            gDPSetCombineLERP(D_800D0510++, NOISE, TEXEL0, PRIM_LOD_FRAC, PRIMITIVE, 0, 0, 0, PRIM_LOD_FRAC,
                              PRIMITIVE, ENVIRONMENT, COMBINED, ENVIRONMENT, 0, 0, 0, COMBINED);
            break;
        default:
            gDPSetCombineLERP(D_800D0510++, NOISE, K5, PRIM_LOD_FRAC, PRIMITIVE, TEXEL1, 0, TEXEL0, 0,
                              ENVIRONMENT, COMBINED, NOISE, COMBINED, 0, 0, 0, PRIM_LOD_FRAC);
            break;
        }
        gDPSetPrimColor(D_800D0510++, 0, level, primR, primG, primB, primA);
        gDPSetEnvColor(D_800D0510++, envR, envG, envB, envA);
        tile->x += tile->dx;
        tile->y += tile->dy;
        tile->left += tile->dleft;
        tile->top += tile->dtop;
        if (tile->mode != 2) {
            Gfx_LoadMultiBlock((u8 *)data, 0, 0, (u32)format, (u32)size, width, height, 1, 0,
                          tile->cms0, tile->cmt0, 5, 5, tile->shiftS0, tile->shiftT0);
            Gfx_LoadMultiBlock((u8 *)data, 0x100, 1, (u32)format, (u32)size, width, height, 1, 0,
                          tile->cms1, tile->cmt1, 5, 5, tile->shiftS1, tile->shiftT1);
        } else {
            Gfx_LoadMultiBlock((u8 *)data, 0, 0, (u32)format, (u32)size, width, height, 1, 0,
                          tile->cms0, tile->cmt0, 6, 6, tile->shiftS0, tile->shiftT0);
            Gfx_LoadMultiBlock((u8 *)data, 0, 1, (u32)format, (u32)size, width, height, 1, 0,
                          tile->cms1, tile->cmt1, 6, 6, tile->shiftS1, tile->shiftT1);
        }
        gDPSetTileSize(D_800D0510++, 0, tile->x, tile->y, tile->x + width - 1, tile->y + height - 1);
        gDPSetTileSize(D_800D0510++, 1, tile->left, tile->top, tile->left + width - 1,
                       tile->top + height - 1);
        gSPTextureRectangle(D_800D0510++, x << 2, y << 2, (x + w) << 2, (y + h) << 2, G_TX_RENDERTILE, 0,
                            0, 0x80, 0x200);
        break;
    }
    return 0;
}

s32 Fragment43_FillRectangleCallback(s32 arg0, UiNode *arg1) { // PORT: typed node (was N64 offsets)
    s16 pos[2];
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    u16 color = (u16)(uintptr_t)arg1->userData; // the fill color is the user data word
    switch (arg0) {
    case 0:
        break;
    case 1:
        UiTree_GetDrawOrigin(pos);
        x = arg1->x + pos[0];
        y = arg1->y + pos[1];
        w = arg1->width;
        h = arg1->height;
        gDPPipeSync(D_800D0510++);
        gDPSetCycleType(D_800D0510++, G_CYC_FILL);
        gDPSetRenderMode(D_800D0510++, G_RM_NOOP, G_RM_NOOP2);
        gDPSetFillColor(D_800D0510++, (color << 16) | color);
        gDPPipeSync(D_800D0510++);
        gDPFillRectangle(D_800D0510++, x, y, x + w, y + h);
        break;
    }
    return 0;
}

s32 func_8AC03AFC(s32 arg0, UiNode *arg1) { // PORT: typed text node (was N64 offsets)
    s16 pos[2];
    s32 pad; // FAKE
    s32 unused; // FAKE
    if ((arg0 != 0) && (arg0 == 1)) {
        UiTree_GetDrawOrigin(pos);
        {
            s16 x;
            Color_RGBA8 color;
            s16 y;
            s16 w;
            s16 h;
            x = arg1->x + pos[0];
            y = arg1->y + pos[1];
            w = arg1->width;
            h = arg1->height;
            color.r = ((UiTextNode *)arg1)->color[0];
            color.g = ((UiTextNode *)arg1)->color[1];
            color.b = ((UiTextNode *)arg1)->color[2];
            color.a = ((UiTextNode *)arg1)->color[3];
            gSPDisplayList(D_800D0510++, D_8AC07D90);
            gDPSetPrimColor(D_800D0510++, 0, 0, color.r, color.g, color.b, color.a);
            unused = x | y; // FAKE
            gDPFillRectangle(D_800D0510++, x, y, x + w, y + h);
        }
    }
    return 0;
}

// The image node takes its prim/env colors from the text node in its user data (color, color2).
s32 func_8AC03C28(s32 arg0, UiNode *arg1) { // PORT: typed nodes (were N64 offsets)
    UiImageNode *image = (UiImageNode *)arg1;
    UiTextNode *source = arg1->userData;

    switch (arg0) {
    case 0:
    case 1:
        memcpy(image->primColor, source->color, 4);
        memcpy(image->envColor, source->color2, 4);
        break;
    }
    return 0;
}

s32 func_8AC03C74(s16 arg0)
{
    s32 result;

    result = 0;
    if (arg0 < 2) {
        result = 1;
    } else if (arg0 < 5) {
        result = 2;
    } else if (arg0 < 9) {
        result = 3;
    } else if (arg0 < 0x11) {
        result = 4;
    } else if (arg0 < 0x21) {
        result = 5;
    } else if (arg0 < 0x41) {
        result = 6;
    } else if (arg0 < 0x81) {
        result = 7;
    } else if (arg0 < 0x101) {
        result = 8;
    }
    return result;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
s32 func_8AC03D24(s32 arg0, UiNode *arg1) // PORT: typed image node (was an N64-offset struct)
{
    s16 pos[2];
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    s32 unused;
    u8 *texture;
    u16 tw;
    u16 th;
    Color_RGBA8 prim;
    Color_RGBA8 env;
    UiImageNode *s = (UiImageNode *)arg1;

    prim.r = s->primColor[0]; prim.g = s->primColor[1]; prim.b = s->primColor[2]; prim.a = s->primColor[3];
    env.r = s->envColor[0]; env.g = s->envColor[1]; env.b = s->envColor[2]; env.a = s->envColor[3];
    switch (arg0) {
    case 0:
        arg1->status &= ~UI_NODE_STATUS_VISIBLE;
        break;
    case 1:
        UiTree_GetDrawOrigin(pos);
        x = pos[0] + arg1->x;
        y = pos[1] + arg1->y;
        w = arg1->width;
        h = arg1->height;
        texture = (u8 *)ResourceManager_GetTexture(s->archive, s->entry);
        tw = func_8AC03C74((s16)Texture_GetWidth((u16 *)texture));
        th = func_8AC03C74((s16)Texture_GetHeight((u16 *)texture));
        gSPDisplayList(D_800D0510++, D_8AC07CD8);
        gDPSetPrimColor(D_800D0510++, 0, 0, prim.r, prim.g, prim.b, prim.a);
        gDPSetEnvColor(D_800D0510++, env.r, env.g, env.b, env.a);
        func_8AC010D4(texture, tw, th);
        gSPTextureRectangle(D_800D0510++, x * 4, y * 4,
                            (x + w) * 4, (y + h) * 4,
                            G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
        break;
    }
    return 0;
}

void func_8AC03F64(s32 arg0, s32 arg1, s32 arg2, Color_RGBA8 color) {
    gSPDisplayList(D_800D0510++, D_8AC07D90);
    gDPSetPrimColor(D_800D0510++, 0, 0, color.r, color.g, color.b, color.a);
    gSPTextureRectangle(D_800D0510++, arg0 << 2, arg1 << 2, (arg0 + arg2) << 2, (arg1 + 2) << 2, 0, 0, 0, 0, 0x400);
}

void func_8AC0405C(s32 arg0, s32 arg1, s32 arg2, Color_RGBA8 color) {
    gSPDisplayList(D_800D0510++, D_8AC07D90);
    gDPSetPrimColor(D_800D0510++, 0, 0, color.r, color.g, color.b, color.a);
    gSPTextureRectangleFlip(D_800D0510++, arg0 << 2, arg1 << 2, (arg0 + 2) << 2, (arg1 + arg2) << 2, 0, 0, 0, 0x400, 0);
}

void func_8AC04154(s32 arg0, s32 arg1, s32 arg2, s32 arg3, Color_RGBA8 color) {
    gSPDisplayList(D_800D0510++, D_8AC07D90);
    gDPSetPrimColor(D_800D0510++, 0, 0, color.r, color.g, color.b, color.a);
    gSPTextureRectangle(D_800D0510++, arg0 << 2, arg1 << 2, arg2 << 2, (arg1 + 2) << 2, 0, 0, 0, 0, 0x400);
    gSPTextureRectangle(D_800D0510++, arg0 << 2, arg3 << 2, arg2 << 2, (arg3 + 2) << 2, 0, 0, 0, 0, 0x400);
    gSPTextureRectangleFlip(D_800D0510++, arg0 << 2, arg1 << 2, (arg0 + 2) << 2, arg3 << 2, 0, 0, 0, 0x400, 0);
    gSPTextureRectangleFlip(D_800D0510++, arg2 << 2, arg1 << 2, (arg2 + 2) << 2, arg3 << 2, 0, 0, 0, 0x400, 0);
}

void func_8AC043A8(s32 arg0, s32 arg1, s32 arg2)
{
    func_8AC03F64(arg0, arg1, arg2, *(Color_RGBA8 *)D_8AC07DD8);
}

void func_8AC043E0(s32 arg0, s32 arg1, s32 arg2) {
    func_8AC0405C(arg0, arg1, arg2, *(Color_RGBA8 *)D_8AC07DD8);
}

void func_8AC04418(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    func_8AC04154(arg0, arg1, arg2, arg3, *(Color_RGBA8 *)(void *)D_8AC07DD8);
}

s32 func_8AC0444C(s32 arg0, UiNode *arg1) { // PORT: typed text node (was N64 offsets)
    struct { s32 pad[2]; s16 angles[2]; } scratch;
    if ((arg0 != 0) && (arg0 == 1)) {
        UiTree_GetDrawOrigin(scratch.angles);
        {
            s16 x;
            Color_RGBA8 color;
            s16 y;
            s16 z;
            x = arg1->x + scratch.angles[0];
            y = arg1->y + scratch.angles[1];
            z = arg1->width;
            memcpy(&color, ((UiTextNode *)arg1)->color, 4);
            func_8AC03F64(x, y, z, color);
        }
    }
    return 0;
}

s32 func_8AC044DC(s32 arg0, UiNode *arg1) { // PORT: typed text node (was N64 offsets)
    struct { s32 pad[2]; s16 angles[2]; } scratch;
    if ((arg0 != 0) && (arg0 == 1)) {
        UiTree_GetDrawOrigin(scratch.angles);
        {
            s16 x;
            Color_RGBA8 color;
            s16 y;
            s16 z;
            x = arg1->x + scratch.angles[0];
            y = arg1->y + scratch.angles[1];
            z = arg1->height;
            memcpy(&color, ((UiTextNode *)arg1)->color, 4);
            func_8AC0405C(x, y, z, color);
        }
    }
    return 0;
}

s32 func_8AC0456C(s32 arg0, UiNode *arg1) { // PORT: typed text node (was N64 offsets)
    struct { s32 pad[2]; s16 angles[2]; } scratch;
    if ((arg0 != 0) && (arg0 == 1)) {
        UiTree_GetDrawOrigin(scratch.angles);
        {
            s16 x;
            s16 y;
            Color_RGBA8 color;
            s16 z;
            s16 w;
            x = arg1->x + scratch.angles[0];
            y = arg1->y + scratch.angles[1];
            z = arg1->width;
            w = arg1->height;
            memcpy(&color, ((UiTextNode *)arg1)->color, 4);
            func_8AC04154(x, y, x + z, y + w, color);
        }
    }
    return 0;
}

// PORT: func_8004C54C is declared in port_types.h
s32 func_8AC04604(s32 arg0, UiNode *arg1) { // PORT: typed node; the index is the user data word (was N64 offset 0x22)
    s32 red; s16 index; s16 *entry; char *buffer; f32 value; f32 inverse; index=(s16)(intptr_t)arg1->userData; switch(arg0) { case 0: D_8AC08508[index]=0; break; case 1: entry=&D_8AC08508[index]; value=D_80087E50[(u16)*entry>>4]*0.5f+0.5f; inverse=1.0f-value; buffer=D_8AC08208+(index<<7); red=(s32)(240.0f*value+255.0f*inverse); sprintf(buffer,D_8AC07FBC,red,(s32)(155.0f*value+150.0f*inverse),(s32)(100.0f*value+255.0f*inverse),red,(s32)(155.0f*value+150.0f*inverse),(s32)(100.0f*value+255.0f*inverse)); func_8004C54C(0x47,buffer); *entry+=0x790; } return 0; }


void func_8AC04744(Growth43State *arg0, UiNode *arg1, s32 arg2, s32 arg3) { // PORT: typed (were s32)
    UiNode *panel;

    panel = func_8AC06D8C(arg1, arg2);
    arg0->output = func_8AC06D8C(arg1, arg3);
    UiNode_SetCallback(panel, Fragment43_GrowthRectCallback, arg0);
}

s32 Fragment43_GrowthRectCallback(s32 arg0, UiNode *arg1) { // PORT: typed panel node (was an N64-offset struct)
    s32 current_size;
    Growth43State *state;
    UiPanelNode *panel = (UiPanelNode *)arg1;
    UiNode *node = arg1;
    s16 center_x;
    s16 center_y;
    s16 changed;

    s16 difference_x;
    s16 difference_y;
    state = arg1->userData;
    switch (arg0) {
    case 0:
        state->x = node->x;
        state->y = node->y;
        state->width = panel->fillWidth;
        state->height = panel->fillHeight;
        state->finished = 0;
        if (state->output != NULL) {
            state->output->status &= ~2;
        }
        center_x = node->x + state->width / 2;
        center_y = node->y + state->height / 2;
        node->x = center_x - 45;
        node->y = center_y - 7;
        node->width = 90;
        node->height = 14;
        panel->fillWidth = node->width - 8;
        panel->fillHeight = node->height - 8;
        break;
    case 1:
        if (state->finished == 0) {
            current_size = node->width;
            changed = 0;
            if (current_size < state->width) {
                node->x -= 45;
                node->width = current_size + 90;
                current_size = node->width;
                if (current_size >= state->width) {
                    difference_x = current_size - state->width;
                    node->x += difference_x / 2;
                    node->width = current_size - difference_x;
                }
                changed = 1;
            }
            current_size = node->height;
            if (current_size < state->height) {
                node->y -= 7;
                node->height = current_size + 14;
                current_size = node->height;
                if (current_size >= state->height) {
                    difference_y = current_size - state->height;
                    //!bug The vertical overshoot also changes the horizontal coordinate.
                    node->x += difference_y / 2;
                    node->height = current_size - difference_y;
                }
                changed = 1;
            }
            if (changed == 0) {
                state->finished = 1;
                if (state->output != NULL) {
                    state->output->status |= 2;
                }
            }
        }
        panel->fillWidth = node->width - 8;
        panel->fillHeight = node->height - 8;
        break;
    }
    return 0;
}

extern void UiTree_GetDrawOrigin(s16 *);
s32 func_8AC049A8(s32 arg0, UiNode *arg1) { // PORT: arg1 is the node; typed accesses (were N64 offsets)
    F43_49A8State *st;
    f32 h4;
    f32 x4;
    f32 y4;
    f32 w4;
    s32 pad130;
    s32 pad12C;
    s16 size;
    s16 pad128;
    u8 *res;
    s16 n;
    s32 pad11C;
    f32 sh4;
    s16 stride;
    f32 sx;
    f32 sy;
    Gfx *savedDl;
    s16 pos[2];
    s32 i;
    s32 pz[4]; // FAKE
    f32 yoff;

    st = arg1->userData;
    D_8AC07DDC = arg1->id;
    UiTree_GetDrawOrigin(pos);
    switch (arg0) {
    case 0:
        res = (u8 *)ResourceManager_GetTexture(st->node.archive, st->node.entry);
        st->tex = Texture_GetData(res);
        st->width = Texture_GetWidth((u16 *)res);
        st->height = Texture_GetHeight((u16 *)res);
        size = Texture_GetSize(res);
        st->sliceH = 0x1000 / (size * st->width);
        if (st->sliceH >= 2 && (st->sliceH & 1)) {
            st->sliceH--;
        }
        st->nSlices = st->height / st->sliceH;
        st->rem = st->height % st->sliceH;
        st->format = Texture_GetFormat(res);
        st->size = size;
        st->flipX = (arg1->flags & 1) != 0;
        st->flipY = (arg1->flags & 2) != 0;
        *(s32 *)&st->colR = -1;
        st->x = (f32)(arg1->x + pos[0]) + (f32)st->width * 0.5f;
        st->y = (f32)(arg1->y + pos[1]) + (f32)st->height * 0.5f;
        st->x2 = st->x;
        st->y2 = st->y;
        st->dl = NULL;
        st->scaleX = 1.0f;
        st->scaleY = 1.0f;
        arg1->status &= 0xFFFD;
        st->reinit = 0;
        break;
    case 1:
        res = (u8 *)ResourceManager_GetTexture(st->node.archive, st->node.entry);
        st->tex = Texture_GetData(res);
        if (st->reinit != 0) {
            st->x = (f32)(arg1->x + pos[0]) + (f32)st->width * 0.5f;
            st->y = (f32)(arg1->y + pos[1]) + (f32)st->height * 0.5f;
        }
        sx = st->scaleX;
        sy = st->scaleY;
        if (sx == 0.0f || sy == 0.0f) {
            break;
        }
        n = st->nSlices;
        if (st->useDl != 0) {
            st->dl = (Gfx *)Gfx_AllocDisplayList((n * 10 + 14) * sizeof(Gfx));
            savedDl = D_800D0510;
            D_800D0510 = st->dl;
        }
        w4 = (f32)st->width * sx * 4.0f;
        h4 = (f32)st->height * sy * 4.0f;
        sh4 = (f32)st->sliceH * sy * 4.0f;
        stride = st->width * 2 * st->sliceH;
        x4 = ((f32)pos[0] + st->x) * 4.0f - w4 * 0.5f;
        y4 = ((f32)pos[1] + st->y) * 4.0f - h4 * 0.5f;
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetEnvColor(D_800D0510++, st->colR, st->colG, st->colB, st->colA);
        for (i = 0; i < n; i++) {
            Gfx_LoadTextureBlock(st->tex + i * stride, st->format, st->size, st->width, st->sliceH, 1, 0, 2, 2, 0, 0, 0, 0);
            if (0) { if ((s16)x4) {} if ((s16)x4 == (s16)(x4 + w4)) {} } // FAKE: orders the x4 spill temps before yoff
            if (st->flipX) {
                yoff = y4; yoff += i * sh4;
                gSPScisTextureRectangle(D_800D0510++, (s16)x4, (s16)(yoff), (s16)(x4 + w4), (s16)(yoff + sh4), G_TX_RENDERTILE,
                                        (u16)st->width << 5, -16, -(u16)(1024.0f / sx), (u16)(1024.0f / sy));
            } else if (st->flipY) {
                yoff = (n - i) * sh4;
                gSPScisTextureRectangle(D_800D0510++, (s16)x4, (s16)(y4 + (n - i) * sh4), (s16)(x4 + w4), (s16)(y4 + yoff + sh4), G_TX_RENDERTILE,
                                        -16, (u16)st->sliceH << 5, (u16)(1024.0f / sx), -(u16)(1024.0f / sy));
            } else {
                yoff = i * sh4;
                gSPScisTextureRectangle(D_800D0510++, (s16)x4, (s16)(y4 + yoff), (s16)(x4 + w4), (s16)(y4 + yoff + sh4), G_TX_RENDERTILE,
                                        -16, -16, (u16)(1024.0f / sx), (u16)(1024.0f / sy));
            }
        }
        if (st->rem > 0) {
            Gfx_LoadTextureBlock(st->tex + stride * n, st->format, st->size, st->width, st->rem, 1, 0, 2, 2, 0, 0, 0, 0);
            if (st->flipX) {
                yoff = n * sh4;
                gSPScisTextureRectangle(D_800D0510++, (s16)x4, (s16)(y4 + yoff), (s16)(x4 + w4), (s16)(y4 + yoff + st->rem * 4.0f * sy), G_TX_RENDERTILE,
                                        (u16)st->width << 5, -16, -(u16)(1024.0f / sx), (u16)(1024.0f / sy));
            } else if (st->flipY) {
                yoff = 0.0f;
                gSPScisTextureRectangle(D_800D0510++, (s16)x4, (s16)(y4 + yoff), (s16)(x4 + w4), (s16)(y4 + yoff + st->rem * 4.0f * sy), G_TX_RENDERTILE,
                                        -16, (u16)st->rem << 5, (u16)(1024.0f / sx), -(u16)(1024.0f / sy));
            } else {
                yoff = n * sh4;
                gSPScisTextureRectangle(D_800D0510++, (s16)x4, (s16)(y4 + yoff), (s16)(x4 + w4), (s16)(y4 + yoff + st->rem * 4.0f * sy), G_TX_RENDERTILE,
                                        -16, -16, (u16)(1024.0f / sx), (u16)(1024.0f / sy));
            }
        }
        gSPDisplayList(D_800D0510++, D_80094F50);
        if (st->useDl != 0) {
            gSPEndDisplayList(D_800D0510);
            D_800D0510 = savedDl;
        }
        break;
    }
    return 0;
}



// Binds a sliced-image sprite to the image node `id` of `page`: state starts as a copy of the node
// (archive/entry are read back by func_8AC049A8), and the node's callback draws it from state.
void func_8AC05E40(void *page, s32 id, F43_49A8State *state) { // PORT: typed (were s32)
    UiNode *node;

    _bzero(state, sizeof(*state));
    node = func_8AC06D8C(page, id);
    state->node = *(UiImageNode *)node;
    state->useDl = 0;
    UiNode_SetCallback(node, func_8AC049A8, state);
}

// Same, but the callback records its drawing into state->dl for func_8AC05F00 to replay.
void func_8AC05ED4(void *page, s32 id, F43_49A8State *state) { // PORT: typed (were s32)
    func_8AC05E40(page, id, state);
    state->useDl = 1;
}

extern Gfx *D_800D0510;
void func_8AC05F00(F43_49A8State *state) { // PORT: typed (DL pointer was read as s32 at N64 offset 0x3C)
    if (state->useDl != 0) {
        gSPDisplayList(D_800D0510++, state->dl);
    }
}

void func_8AC05F38(F43_49A8State *arg0) {
    f32 step;

    if (1.0f < arg0->scaleX) {
        arg0->scaleX -= 0.05f;
        if (arg0->scaleX < 1.0f) {
            arg0->scaleX = 1.0f;
        }
    } else if (arg0->scaleX < 1.0f) {
        arg0->scaleX += 0.05f;
        if (1.0f < arg0->scaleX) {
            arg0->scaleX = 1.0f;
        }
    }
    step = 0.05f;
    if (1.0f < arg0->scaleY) {
        arg0->scaleY -= step;
        if (arg0->scaleY < 1.0f) {
            arg0->scaleY = 1.0f;
        }
    } else if (arg0->scaleY < 1.0f) {
        arg0->scaleY += step;
        if (1.0f < arg0->scaleY) {
            arg0->scaleY = 1.0f;
        }
    }
}

void func_8AC0602C(F43_49A8State *arg0, u16 arg1, s32 arg2) {
    f32 *temp_v0;
    f32 temp_fv0;

    if (arg2 != 0) {
        arg1 <<= 12;
        temp_v0 = &D_80088E50[arg1 >> 4];
        temp_fv0 = 0.3f;
        if (arg0) {
        }
        arg0->scaleX = 1.0f - (*temp_v0 * temp_fv0);
        arg0->scaleY = (*temp_v0 * temp_fv0) + 1.0f;
    } else {
        func_8AC05F38(arg0);
    }
    arg0->y = arg0->y2 + ((f32)arg0->height * 0.5f * (1.0f - arg0->scaleY));
}

void func_8AC060E4(F43_49A8State *arg0, u16 arg1, s32 arg2) {
    f32 *temp_v0;
    f32 temp_fv0;

    if (arg2 != 0) {
        arg1 <<= 12;
        temp_v0 = &D_80088E50[arg1 >> 4];
        temp_fv0 = 0.3f;
        if (arg0) {
        }
        arg0->scaleX = 1.0f - (*temp_v0 * temp_fv0);
        arg0->scaleY = (*temp_v0 * temp_fv0) + 1.0f;
    } else {
        func_8AC05F38(arg0);
    }
    arg0->y = arg0->y2 - ((f32)arg0->height * 0.5f * (1.0f - arg0->scaleY));
}

void func_8AC0619C(F43_49A8State *arg0, u16 arg1) {
    f32 *temp_v0;
    f32 temp_fv0;

    arg1 <<= 12;
    temp_v0 = &D_80088E50[arg1 >> 4];
    temp_fv0 = 0.3f;
    arg0->scaleX = 1.0f - (*temp_v0 * temp_fv0);
    arg0->scaleY = (*temp_v0 * temp_fv0) + 1.0f;
    arg0->y = arg0->y2 + ((f32)arg0->height * 0.5f * (1.0f - arg0->scaleY));
}

void func_8AC06220(F43_49A8State *arg0, u16 arg1) {
    f32 *temp_v0;
    f32 temp_fv0;

    arg1 <<= 12;
    temp_v0 = &D_80088E50[arg1 >> 4];
    temp_fv0 = 0.3f;
    arg0->scaleX = 1.0f - (*temp_v0 * temp_fv0);
    arg0->scaleY = (*temp_v0 * temp_fv0) + 1.0f;
    arg0->y = arg0->y2 - ((f32)arg0->height * 0.5f * (1.0f - arg0->scaleY));
}

void func_8AC062A4(F43_49A8State *arg0, u16 arg1) {
    f32 *temp_v0;
    f32 temp_fv0;

    arg1 <<= 12;
    temp_v0 = &D_80088E50[arg1 >> 4];
    temp_fv0 = 0.3f;
    arg0->scaleX = 1.0f - (*temp_v0 * temp_fv0);
    arg0->scaleY = (*temp_v0 * temp_fv0) + 1.0f;
    arg0->x = arg0->x2 + ((f32)arg0->width * 0.5f * (1.0f - arg0->scaleX));
}

void func_8AC06328(F43_49A8State *arg0, u16 arg1) {
    f32 *temp_v0;
    f32 temp_fv0;

    arg1 <<= 12;
    temp_v0 = &D_80088E50[arg1 >> 4];
    temp_fv0 = 0.3f;
    arg0->scaleX = 1.0f - (*temp_v0 * temp_fv0);
    arg0->scaleY = (*temp_v0 * temp_fv0) + 1.0f;
    arg0->x = arg0->x2 - ((f32)arg0->width * 0.5f * (1.0f - arg0->scaleX));
}

void func_8AC063AC(F43_49A8State *arg0, u16 arg1) {
    f32 *temp_v0;
    f32 temp_fv0;

    arg1 <<= 12;
    temp_v0 = &D_80088E50[arg1 >> 4];
    temp_fv0 = 0.2f;
    if (arg0) {
    }
    arg0->scaleX = (*temp_v0 * temp_fv0) + 1.0f;
    arg0->scaleY = (*temp_v0 * temp_fv0) + 1.0f;
}

void func_8AC06400(F43_49A8State *arg0, UiNode *arg1) { // PORT: typed (were N64 offsets)
    arg0->scaleX = 1.0f;
    arg0->scaleY = 1.0f;
    arg0->x = (f32)arg1->width * 0.5f + (f32)arg1->x;
    arg0->y = (f32)arg1->height * 0.5f + (f32)arg1->y;
}

s32 func_8AC06464(s16 arg0, void *arg1) {
    if (arg0 < (*(s16 *)((u8 *)(arg1) + (2)))) {
        return 1;
    }
    return 0;
}

s32 func_8AC06490(s16 arg0, void *arg1)
{
  if (((*((s16 *) (((u8 *) arg1) + 2))) + (*((s16 *) (((u8 *) arg1) + 0xA)))) < ((0, arg0)))
  {
    return 1;
  }
  return 0;
}

s32 func_8AC064C4(s16 arg0, s16 *arg1) {
    if (arg0 < *arg1) {
        return 1;
    }
    return 0;
}

s32 func_8AC064F0(s16 arg0, s16 *arg1) {
    if (*arg1 < arg0) {
        return 1;
    }
    return 0;
}

void func_8AC0651C(void *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4) {
    _bzero(arg0, 0xE);
    (*(s16 *)((u8 *)(arg0) + (6))) = arg1;
    (*(s16 *)((u8 *)(arg0) + (8))) = arg2;
    (*(s16 *)((u8 *)(arg0) + (0xA))) = arg3;
    (*(s16 *)((u8 *)(arg0) + (0xC))) = arg4;
}

void func_8AC06570(void *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5) {
    s16 difference = arg1 - arg3;
    s16 quotient = difference / arg3;
    s32 remainder = difference % arg3;
    if (remainder > 0) quotient++;
    *(s16 *)((u8 *)arg0 + 6) = quotient;
    *(s16 *)((u8 *)arg0 + 8) = arg2;
    *(s16 *)((u8 *)arg0 + 10) = arg4;
    *(s16 *)((u8 *)arg0 + 12) = arg5;
}

s32 func_8AC0660C(s16 arg0) {
    if (arg0 > 0) {
        return 1;
    }
    return 0;
}

s32 func_8AC06630(s16 arg0, void *arg1) {
    if (arg0 < (*(s16 *)((u8 *)(arg1) + (6)))) {
        return 1;
    }
    return 0;
}

s32 func_8AC0665C(s16 *arg0, s16 arg1) {
    s32 result = 0;
    s16 index = arg1;
    s16 count = arg0[1];
    if (func_8AC0660C(arg1)) {
        while (1) {
            index--;
            if (func_8AC06464(index, arg0)) {
                s16 temp;
                count--;
                if (func_8AC064C4((s16)(arg0[4] * (temp = count)), arg0)) {
                    result = 1;
                    break;
                }
            }
            if (!func_8AC0660C(index)) break;
        }
    }
    return result;
}

/* mkdraft:func_8AC0672C begin */
#pragma pack(1)
#pragma pack(0)
// PORT: func_8AC06490 is declared in fragment43.h

s32 func_8AC0672C(void *arg0, s16 arg1)
{
  s32 res = 0;
  unsigned int new_var;
  s16 s1 = (s16) arg1;
  s16 s2 = *((s16 *) (((u8 *) arg0) + 0x2));
  while (func_8AC06630(s1, arg0) != 0)
  {
    s1++;
    if (func_8AC06490(s1, arg0))
    {
      s2++;
      new_var = func_8AC064F0((s16) ((*((s16 *) (((u8 *) arg0) + 0x8))) * ((0, s2))), arg0) != 0;
      if (new_var)
      {
        res = 1;
        break;
      }
    }
  }

  if (1 == 0)
  {
    s1++;
  }
  return res;
}
/* mkdraft:func_8AC0672C end */

s32 func_8AC06800(void *arg0, s16 arg1) {
    s32 var_v1;

    var_v1 = 0;
    if (((*(s16 *)((u8 *)(arg0) + (0xA))) < (*(s16 *)((u8 *)(arg0) + (6)))) && (arg1 > 0)) {
        var_v1 = 1;
    }
    return var_v1;
}

s32 func_8AC06834(void *arg0, s16 arg1)
{
  s16 temp_v0;
  s32 var_v1;
 do { temp_v0 = *((s16 *) (((u8 *) arg0) + 6)); var_v1 = 0; if (((*((s16 *) (((u8 *) arg0) + 0xA))) < temp_v0) && (arg1 < temp_v0)) { var_v1 = 1; } } while (0);
  return var_v1;
}

// 14-byte vertical scroll state; func_8AC0651C clears it and sets last_row, row_height,
// visible_rows and step (fragment44_1FD260.c passes them as (count - 1) / 4, 20, its
// visible row count and 10).
//@src/fragments/44/fragment44_1FD260.c

// Moves first_row toward cursor_row (func_8AC06464 / func_8AC06490 test whether the cursor
// is above or below the visible window), then steps scroll_y toward first_row * row_height
// and records the movement direction as -1, 1 or 0.
void func_8AC0686C(MenuScrollState *scroll, s16 cursor_row) {
    if (func_8AC06464(cursor_row, scroll) != 0) {
        scroll->first_row--;
    }
    if (func_8AC06490(cursor_row, scroll) != 0) {
        scroll->first_row++;
    }
    if (func_8AC064C4(scroll->first_row * scroll->row_height, &scroll->scroll_y) != 0) {
        scroll->scroll_y -= scroll->step;
        scroll->direction = -1;
    } else if (func_8AC064F0(scroll->first_row * scroll->row_height, &scroll->scroll_y) != 0) {
        scroll->scroll_y += scroll->step;
        scroll->direction = 1;
    } else {
        scroll->direction = 0;
    }
}

void func_8AC0695C(F43Widget *arg0, F43Widget *arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, u32 arg8, u32 arg9,
                  u8 *arg10) { // PORT: typed (were N64 offsets); arg8/arg9 are 0xRRGGBBAA, arg10 the texture
    arg0->kind = 7;
    arg0->u.strip.parent = arg1;
    arg0->u.strip.dx = arg2;
    arg0->u.strip.dy = arg3;
    arg0->u.strip.left = arg4;
    arg0->u.strip.top = arg5;
    arg0->u.strip.right = arg6;
    arg0->u.strip.bottom = arg7;
    UiColor_Set(arg0->u.strip.prim, arg8);
    UiColor_Set(arg0->u.strip.env, arg9);
    arg0->u.strip.texture = arg10;
}

void func_8AC069C4(F43Widget *arg0, F43Widget *arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, u32 arg8, u32 arg9,
                  u8 *arg10) { // PORT: typed (were N64 offsets); arg8/arg9 are 0xRRGGBBAA, arg10 the texture
    arg0->kind = 4;
    arg0->u.strip.parent = arg1;
    arg0->u.strip.dx = arg2;
    arg0->u.strip.dy = arg3;
    arg0->u.strip.left = arg4;
    arg0->u.strip.top = arg5;
    arg0->u.strip.right = arg6;
    arg0->u.strip.bottom = arg7;
    UiColor_Set(arg0->u.strip.prim, arg8);
    UiColor_Set(arg0->u.strip.env, arg9);
    arg0->u.strip.texture = arg10;
}

void func_8AC06A2C(F43Widget *arg0, F43Widget *arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, u32 arg8, u32 arg9,
                  u8 *arg10) { // PORT: typed (were N64 offsets); arg8/arg9 are 0xRRGGBBAA, arg10 the texture
    arg0->kind = 8;
    arg0->u.strip.parent = arg1;
    arg0->u.strip.dx = arg2;
    arg0->u.strip.dy = arg3;
    arg0->u.strip.left = arg4;
    arg0->u.strip.top = arg5;
    arg0->u.strip.right = arg6;
    arg0->u.strip.bottom = arg7;
    UiColor_Set(arg0->u.strip.prim, arg8);
    UiColor_Set(arg0->u.strip.env, arg9);
    arg0->u.strip.texture = arg10;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// Grows the widget's clip texture (kind 5) from the image of owner's node to that width plus the text of c:
// the owner's node is recentered as it grows.
void func_8AC06A94(F43Widget *a, F43Widget *b, UiTextNode *c, u16 *arg3) { // PORT: typed (were N64-offset structs)
    u16 *h;
    const char *r;
    typeof(a->u.clip) *p;
    s16 d;

    p = &a->u.clip;
    a->kind = 5;
    if (a->ready == 0) {
        h = ResourceManager_GetTexture(((UiImageNode *)b->node)->archive, ((UiImageNode *)b->node)->entry);
        r = Text_GetString(c->archive, c->entry);
        p->parent = b;
        p->target = *h + Font_MeasureTextExtent(c->font, 0, r);
        p->dx = *h;
        p->dy = 0;
        p->step = (p->target - p->dx) / 6;
        p->left = *h;
        p->top = 0;
        p->right = 0;
        p->bottom = arg3[1];
        p->texture = (u8 *)arg3;
        a->ready = 1;
        c->node.status &= ~UI_NODE_STATUS_VISIBLE;
    } else {
        c->node.status |= UI_NODE_STATUS_VISIBLE;
        if (p->dx < p->target) {
            p->dx += p->step;
            if (p->dx > p->target) {
                p->dx = p->target;
            }
        }
        d = p->dx - a->startX + b->startX;
        b->node->x = b->nodeX - d / 2;
    }
}

void func_8AC06C10(F43Widget *p, F43Widget *q, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, u32 arg8, u32 arg9,
                   u8 *arg10) { // PORT: typed (were N64-offset structs)
    s16 delta;

    p->kind = 4;
    p->u.strip.parent = q;
    p->u.strip.dx = arg2;
    p->u.strip.dy = arg3;
    p->u.strip.left = arg4;
    p->u.strip.top = arg5;
    p->u.strip.right = arg6;
    p->u.strip.bottom = arg7;
    UiColor_Set(p->u.strip.prim, arg8);
    UiColor_Set(p->u.strip.env, arg9);
    p->u.strip.texture = arg10;
    if (p->ready == 0) {
        p->ready = 1;
        return;
    }
    delta = (arg2 - p->startX) + q->startX;
    q->node->x = q->nodeX - delta / 2;
}

void func_8AC06CC8(F43Widget *arg0, F43Widget *arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7,
                   u8 *arg8) { // PORT: typed (were N64 offsets)
    s16 delta;

    arg0->kind = 5;
    arg0->u.clip.parent = arg1;
    arg0->u.clip.dx = arg2;
    arg0->u.clip.dy = arg3;
    arg0->u.clip.left = arg4;
    arg0->u.clip.top = arg5;
    arg0->u.clip.right = arg6;
    arg0->u.clip.bottom = arg7;
    arg0->u.clip.texture = arg8;
    if (arg0->ready == 0) {
        arg0->ready = 1;
        return;
    }
    delta = arg1->startX + (arg2 - arg0->startX);
    arg1->node->x = arg1->nodeX - delta / 2;
}

void func_8AC06D70(F43Widget *arg0, u32 arg1, u32 arg2, u16 arg3) { // PORT: typed; colors are 0xRRGGBBAA
    arg0->kind = 10;
    UiColor_Set(arg0->u.image.prim, arg1);
    UiColor_Set(arg0->u.image.env, arg2);
    arg0->u.image.mode = arg3;
}

// Failed node lookups retain the missing ID and clear the adjacent byte.
// The fragment loader zeroes this runtime area after consuming relocation data.
//@src/2CA0.c
static F43LookupFailure sLookupFailure = { 0 };
UiNode *func_8AC06D8C(void *page, s32 id) { // PORT: page and result are node pointers (were s32)
    UiNode *result;
    F43LookupFailure *state = &sLookupFailure;

    result = UiTree_FindNode(page, id);
    if (result == NULL) {
        state->unk_04 = 0;
        state->id = id;
    }
    return result;
}

// Debug: walks the node tree recording each node's id (D_8AC08798: 8-byte records, D_8AC08790 deep).
void func_8AC06DC8(UiNode *arg0, UiNode *arg1) { // PORT: typed nodes (were N64 offsets)
    u8 *slot;

    slot = ((u8 *)D_8AC08798) + (D_8AC08790 * 8);
    D_8AC08790++;
    if (arg0 == NULL) {
        return;
    }
    // PORT: the record table D_8AC08798 holds 0xE8 / 8 = 29 records, and a walk that leaves a
    // NULL sibling without the matching decrement drifts past it (a Wisdom Test result page goes
    // several hundred deep). The port packs the next data right after the table, so the
    // overflow overwrote the confetti entries (D_8AC099D0) with node ids and the next draw
    // crashed on a garbage texture pointer. Nothing reads the records, so only the in-range
    // ones are written.
    if (D_8AC08790 <= 0xE8 / 8) {
        slot[4] = 0;
        *(s32 *)slot = arg0->id;
    }
    if (arg0->children != NULL) {
        func_8AC06DC8(arg0->children, arg0->children);
    }
    if (arg0->next != arg1) {
        func_8AC06DC8(arg0->next, arg1);
    }
    D_8AC08790--;
}

void func_8AC06E98(UiNode *arg0) {
    D_8AC08790 = 0;
    func_8AC06DC8(arg0, arg0);
}

void func_8AC06EC0(arg0, arg1)
s32 arg0;
u32 arg1;
{
    s32 count;
    s32 i;
    s32 j;

    count = (arg1 >> 4) + 1;
    if (arg1 != 0) {
        for (i = 0; i < count; i++) {
            for (j = 0; j < 16; j++) {
                if (--arg1 == 0) {
                    return;
                }
            }
        }
    }
}

extern void func_8AC06EC0();
void func_8AC06F28(void) {
#ifdef CC_CHECK
    /* IDO preserves the incoming registers for this unprototyped call. */
    ((void (*)())func_8AC06EC0)();
#else
    func_8AC06EC0(PORT_MISSING_ARG, PORT_MISSING_ARG);
#endif
}

void func_8AC06F48(s32 arg0, s32 arg1) {

}
