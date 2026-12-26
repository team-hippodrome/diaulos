#include "global.h"
#include "fragment44.h"
#include "47580.h"
#include "3A00.h"
#include "3280.h"
#include "3E40.h"
#include "269B0.h"
#include "4EE50.h"

void func_8AF035E0(F44Book *arg0) {
    u32 count = D_8AF2C548;
    if (count < 0xA) {
        u8 *dest = D_8AF2C4F8 + count * 8;
        *(s32 *)dest = arg0->scrollX;
        *(s32 *)(dest + 4) = arg0->scrollY;
        D_8AF2C548 = count + 1;
    }
}

void func_8AF03624(F44Book *arg0) {
    if (--D_8AF2C548 < 0xA) {
        arg0->scrollX = *(s32 *)(D_8AF2C4F8 + D_8AF2C548 * 8);
        arg0->scrollY = *(s32 *)(D_8AF2C4F8 + D_8AF2C548 * 8 + 4);
        arg0->targetY = arg0->scrollY;
    }
}

f32 Math_AbsF32(f32);
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c

void func_8AF03678(F44Book *arg0, UiNode *arg1)
{
  int new_var;
  s16 sp22;
  s16 temp_v1;
  func_8AF03624(arg0);
  temp_v1 = (sp22 = D_8AF2BF78 - func_8AC06D8C(arg1, arg0->key)->y);
  if (((f32) (((s32) D_8AF2BF78) / 2)) < Math_AbsF32((f32) (temp_v1 - (arg0->scrollY))))
  {
    arg0->scrollX = 0;
    arg0->scrollY = (s32) temp_v1;
    new_var = 0;
    if (temp_v1 > new_var)
    {
      arg0->scrollY = 0;
    }
    arg0->targetY = (s32) (arg0->scrollY);
  }
}

/* mkdraft:func_8AF03730 begin */

extern void UiImageNode_SetAnimationCursor(UiImageNode *arg0, u8 *arg1);
extern void UiImageNode_PlayAnimation(UiImageNode *arg0, void *arg1);

s32 func_8AF03730(s32 arg0, UiNode *arg1)
{
  unsigned int new_var2;

  new_var2 = 0x400;
  switch (arg0)
  {
    case 0:
      UiImageNode_SetAnimationCursor(UI_IMAGE(arg1), (u8 *)&D_8AF2C550);
      UiImageNode_PlayAnimation(UI_IMAGE(arg1), &D_8AF2653C);
      break;
    case 1:
      break;
  }
  D_8AF26544 += new_var2;
  return 0;
}
/* mkdraft:func_8AF03730 end */

void func_8AF03798(void) {
    s32 angle = D_8AF2C560;
    s32 increment;
    f32 result = D_80088E50[angle >> 4] * D_8AF28D4C + 1.0f;
    D_8AF2C278->scaleX = result;
    D_8AF2C278->scaleY = result;
    if (1) {
        increment = 0x2000;
    }
    D_8AF2C560 = angle + increment;
}

// PORT: func_8AC0619C is declared in fragment43.h
// PORT: func_8AC06220 is declared in fragment43.h
void func_8AF037EC(void) {
    switch (D_8AF2C094) {                           /* irregular */
    case 0:
        func_8AC0619C(&D_8AF2C188, D_8AF2BDC6);
        func_8AC06220(&D_8AF2C200, D_8AF2BDC6);
        return;
    case 1:
        func_8AC0619C(&D_8AF2C098, D_8AF2BDC6);
        func_8AC06220(&D_8AF2C110, D_8AF2BDC6);
        return;
    }
}

extern void Audio_PlayMoveSound(s32, u32, s32, s32);
extern void Audio_FadeOutPlayer1Slow(void);
extern s32 UiTree_GetDrawOrigin(s16 *);

s32 func_8AF03878(s32 arg0, UiNode *arg1) {
    s16 pad0;
    s16 angle;
    s16 idx;
    u16 val;
    s32 off;
    s16 ages[2];
    s16 *p;
    struct UnkEntry8 *entry;

    idx = (s16)(((s16)(intptr_t)arg1->userData) % 3);
    switch (arg0) {
    case 0:
        D_8AF2C2F4[idx] = 0;
        D_8AF2C2FC[idx] = 0x1E;
        D_8AF2C564 = 0;
        D_8AF2C324 = 0;
        D_8AF2C568 = 0;
        break;
    case 1:
        UiTree_GetDrawOrigin(ages);
        angle = arg1->y + ages[1];
        if (D_8AF2C568 == arg1->id && D_8AF2C324 != 0 && func_80026098() == 0) {
            D_8AF2C324 = 0;
            func_8AF07110();
            Audio_FadeOutPlayer1Slow();
        }
        off = idx * 2;
        p = &D_8AF2C2F4[idx];
        if (*p == 0 && D_8AF2BF74 == 0 && D_8AF2BF7C < angle &&
            angle < D_8AF2BF7C + D_8AF2BF78) {
            entry = (struct UnkEntry8 *)D_8AF2BA90[11];
        loopK:
            if (D_8AF2C090 == entry->id) {
entry = (struct UnkEntry8 *)((u8 *)entry + off + 2);
                val = *(u16 *)entry;
            } else {
                entry++;
                goto loopK;
            }
            switch ((u8)((val & 0x100) >> 8)) {
            case 0:
                D_8AF2C564 = 1;
                // FAKE: `& 0xFFFF` is a no-op on a u16, but it splits val into a second
                // web, which is what makes uopt colour the loaded value a0 and the switch
                // selector v1 (retail).  Without the mask the whole dispatch/tail colouring
                // flips and the asm-differ score is 300 instead of 0.
                *(u8 *)((u8 *)&D_8AF2C560 + 2) = val & 0xFFFF;
                D_8AF2C568 = arg1->id;
                func_8AF070B4();
                break;
            case 1:
                Audio_PlayMoveSound((u8)(val & 0xFF), 1, 0, off);
                break;
            }
            *p = 1;
        }
        if (*p == 1) {
            if (D_8AF2C2FC[idx] > 0) {
                if (D_8AF2C568 == arg1->id && D_8AF2C564 != 0 && D_8AF2C2FC[idx] < 0x1A) {
                    D_8AF2C564 = 0;
                    D_8AF2C324 = 1;
                    Audio_PlayGbCry(*(u8 *)((u8 *)&D_8AF2C560 + 2));
                }
                D_8AF2C2FC[idx] = D_8AF2C2FC[idx] - 1;
                if (D_8AF2C2FC[idx] == 0) {
                    Audio_FadeOutPlayer1Slow();
                    *p = 2;
                }
            }
        }
        break;
    }
    return 0;
}

s32 func_8AF03B38(void) {
    s32 i;
    s32 ret = 0;

    for (i = 0; i < 3; i++) {
        if (D_8AF2C2F4[i] == 1) {
            ret = 1;
        }
    }
    return ret;
}
extern void Audio_FadeOutPlayer1Slow(void);

void func_8AF03B74(void) {
    s32 i;

    for (i = 0; i < 3; i++) {
        D_8AF2C2F4[i] = 0;
        D_8AF2C2FC[i] = 0x1E;
    }
    Audio_FadeOutPlayer1Slow();
}
/* mkdraft:func_8AF03BC4 begin */
extern void Audio_PlayCue(s32);
extern s32 UiTree_GetDrawOrigin(s16 *);

// Per-object UI sound trigger. obj+0x22 selects one of 12 slots. Mode 0 clears the
// slot; mode 1 sets it and plays sound 0xDC + slot the first time the object's x
// coordinate (obj+0xA plus the second halfword of the rectangle filled by
// UiTree_GetDrawOrigin) falls inside the [D_8AF2BF7C, D_8AF2BF7C + D_8AF2BF78) window,
// provided D_8AF2BF74 is clear.
s32 func_8AF03BC4(s32 mode, UiNode *obj) {
    s16 x;
    // FAKE: unused local. It claims a 4-byte stack home that moves rect to sp+0x28;
    // without it the frame shifts and the diff scores 1218.
    s16 y;
    s16 index;
    s16 rect[4];
    s16 value;

    index = (((s16)(intptr_t)obj->userData) % 12);
    switch (mode) {
    case 0:
        ((s16 *)&D_8AF2C308)[index] = 0;
        break;
    case 1:
        UiTree_GetDrawOrigin(rect);
        x = obj->y + rect[1];
        if (((s16 *)&D_8AF2C308)[index] == 0 && D_8AF2BF74 == 0 &&
            x > *(s32 *)&D_8AF2BF7C && x < *(s32 *)&D_8AF2BF7C + D_8AF2BF78) {
            ((s16 *)&D_8AF2C308)[index] = 1;
            switch (index) {
            case 0: value = 220; break;
            case 1: value = 221; break;
            case 2: value = 222; break;
            case 3: value = 223; break;
            case 4: value = 224; break;
            case 5: value = 225; break;
            case 6: value = 226; break;
            case 7: value = 227; break;
            case 8: value = 228; break;
            case 9: value = 229; break;
            case 10: value = 230; break;
            case 11: value = 231; break;
            default: value = 220; break;
            }
            Audio_PlayCue(value);
        }
        break;
    }
    return 0;
}
/* mkdraft:func_8AF03BC4 end */

s32 func_8AF03D34(s32 arg0, UiNode *arg1) {
    F44Book *inner = arg1->userData;
    switch (arg0) {
    case 0:
        D_8AF2C56C = arg1->x;
        D_8AF2C570 = arg1->y;
        inner->scrollX = 0;
        inner->scrollY = 0;
        inner->targetY = 0;
        break;
    case 1:
        arg1->x = inner->scrollX + D_8AF2C56C;
        arg1->y = inner->scrollY + D_8AF2C570;
        break;
    }
    return 0;
}

s32 func_8AF03DA8(s32 arg0, UiNode *arg1) {
    if (arg0 != 0 && arg0 == 1) {
        if (D_8AF2BF44 != 0) {
            UI_TEXT(arg1)->archive = 0x37;
            UI_TEXT(arg1)->entry = D_8AF2BF44->unk_28;
            arg1->status |= 2;
        }
    }
    return 0;
}

s32 func_8AF03DF0(s32 arg0, UiNode *arg1) {
    if (arg0 != 0 && arg0 == 1) {
        if (D_8AF2BF44 != 0) {
            UI_TEXT(arg1)->archive = 0x37;
            UI_TEXT(arg1)->entry = D_8AF2BF44->unk_2C;
            arg1->status |= 2;
        }
    }
    return 0;
}

// func_8AC0077C and UiTree_GetDrawOrigin are void in their own files, but their return
// values are read here (FAKE): the live 64-bit v0/v1 result keeps v0 and v1 busy, so
// h, inner and w land in t0, t1 and t2 like retail.
// PORT: func_8AC0077C is declared in fragment43.h

s32 func_8AF03E38(s32 arg0, UiNode *arg1) {
    UiNode *inner = arg1->userData;
    s32 x;
    s32 y;
    s32 w;
    s32 bottom;
    s32 h;
    s32 r;
    s16 rect[2];

    switch (arg0) {
    case 0:
        break;
    case 1:
        r = UiTree_GetDrawOrigin(rect);
        x = rect[0] + inner->x;
        y = rect[1] + inner->y;
        w = inner->width;
        h = inner->height;
        D_8AF2BF78 = h;
        D_8AF2BF7C = y;
        bottom = y + h + r * 0; // FAKE r * 0
        h = 0; // FAKE: kills y + h so bottom stays a var in its own home
        func_8AC0077C(x, y, x + w, bottom); // PORT: void; r is only a matching fake
        r = 0;
        if (bottom) {} // FAKE
        if ((y + 0x37) < D_8AF26464) {
            D_8AF2BF6C = 1;
        } else {
            D_8AF2BF6C = 0;
        }
        if (D_8AF26468 < bottom + r * 0) { // FAKE r * 0
            D_8AF2BF70 = 1;
        } else {
            D_8AF2BF70 = 0;
        }
        break;
    }
    return 0;
}

// PORT: func_8AC00738 is declared in fragment43.h

s32 func_8AF03F14(s32 arg0, UiNode *arg1) {
    if ((arg0 != 0) && (arg0 == 1)) {
        func_8AC00738();
    }
    return 0;
}

// PORT: Text_GetString is declared in port_types.h
extern s32 Text_CountLines(u8 *arg0);// PORT: as defined in game/src/47580.c
s32 func_8AF03F4C(s32 arg0, UiNode *arg1) {
    union { s32 i; s32 pad[5]; } width;
    s32 value;
    switch (arg0) {
    case 0:
        D_8AF26470 = 0x1E0;
        break;
    case 1:
        width.i = UI_TEXT(arg1)->spacing;
        value = Text_CountLines(Text_GetString(UI_TEXT(arg1)->archive, UI_TEXT(arg1)->entry));
        D_8AF26470 = arg1->y + value * width.i - D_8AF2BF78 - width.i;
        if (D_8AF26470 <= 0) {
            D_8AF26470 = 1;
        }
        break;
    }
    return 0;
}

/* mkdraft:func_8AF03FF8 begin */

extern s32 func_8004C594(s32, s32);
extern void func_8AF00130(s32);

s32 func_8AF03FF8(s32 arg0, UiNode *arg1) {
    F44Book *node;
    s16 delta;
    s16 extent;
    s32 position;
    s32 bound;
    s32 step;
    s32 limit;

    node = arg1->userData;
    switch (arg0) {
    case 0:
        D_8AF2C574 = arg1->x;
        D_8AF2C578 = arg1->y;
        node->scrollX = 0;
        node->scrollY = 0;
        node->targetY = 0;
        break;
    case 1:
        if (D_8AF2BF74 == 0 && D_8AF2C094 == 1) {
            if (D_8AF2C2F0 != 0 && func_80026098() == 0 && D_8AF2C324 == 0 && (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x800) && func_8AF03B38() == 0) {
                delta = *(s16 *)((u8 *)node->frame + 0xE) + node->scrollY;
                if (delta > 0) {
                    node->targetY = 0;
                    if (D_8AF2C08A >= 2) {
                        func_8AF00130(0xC4);
                    }
                    D_8AF2C08A = 1;
                } else {
                    node->targetY = delta;
                    func_8AF00130(0xC4);
                    D_8AF2BF74 = 1;
                    D_8AF2C08A -= 1;
                }
                func_8004C594(2, D_8AF2C08A);
            } else if (D_8AF2C2F0 != 0 && func_80026098() == 0 && D_8AF2C324 == 0 && (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x8400) && func_8AF03B38() == 0) {
                extent = *(s16 *)((u8 *)node->frame + 0xE);
                delta = node->scrollY - extent;
                if (delta != (-D_8AF26470 - extent)) {
                    node->targetY = delta;
                    func_8AF00130(0xC4);
                    D_8AF2BF74 = 2;
                    D_8AF2C08A += 1;
                    func_8004C594(2, D_8AF2C08A);
                }
            } else {
                node->unk_4F4 = 0;
                node->unk_4F0 = 0;
            }
        }
        limit = node->targetY;
        if (limit > 0) {
            node->targetY = 0;
            limit = 0;
        }
        bound = -D_8AF26470;
        if (limit < bound) {
            node->targetY = bound;
            limit = bound;
        }
        position = node->scrollY;
        step = limit - position;
        limit = 0; // FAKE: register-only dead store that ends the limit web (score without it: 85)
        if (step >= 0x14) {
            step = 0x13;
        }
        if (step < -0x13) {
            step = -0x13;
        }
        node->scrollY = position + step;
        if (step != 0) {
            node->moving = 1;
        } else {
            node->moving = 0;
            D_8AF2BF74 = 0;
        }
        position = node->scrollY;
        if (position > 0) {
            node->scrollY = 0;
            position = 0;
        }
        bound = -D_8AF26470;
        if (position < bound) {
            node->scrollY = bound;
            position = bound;
        }
        D_8AF26474 = position;
        arg1->x = node->scrollX + D_8AF2C574;
        arg1->y = node->scrollY + D_8AF2C578;
        break;
    }
    return 0;
}
/* mkdraft:func_8AF03FF8 end */

s32 func_8AF04340(s32 arg0, UiNode *arg1) {
    F44Book *result;

    result = arg1->userData;
    switch (arg0) {
        case 0:
            D_8AF2C57C = arg1->y;
            break;
        case 1:
            if (D_8AF26470 == 0) {
                return 0;
            }
            D_8AF26474 = result->scrollY;
            arg1->y = D_8AF2C57C - (D_8AF2C088 - 30) * D_8AF26474 / (D_8AF26470 - 40);
            UiColor_Set(UI_IMAGE(arg1)->primColor, -1);
            break;
    }
    return 0;
}

s32 func_8AF04404(s32 arg0, UiNode *arg1) {
    F44Book *inner = arg1->userData;

    switch (arg0) {
        case 0:
            D_8AF2C580 = arg1->y;
            break;
        case 1:
            if (D_8AF26470 == 0) {
                return 0;
            }
            D_8AF26474 = inner->scrollY;
            arg1->y = D_8AF2C580 - (D_8AF2C088 - 30) * D_8AF26474 / D_8AF26470;
            UiColor_Set(UI_IMAGE(arg1)->primColor, -1);
            break;
    }
    return 0;
}

s32 func_8AF044C4(s32 arg0, UiNode *arg1) {
    F44Book *inner = arg1->userData;
    if (arg0 != 0 && arg0 == 1) {
        if (arg1->id == inner->key) {
            UiColor_Set(UI_TEXT(arg1)->color, 0xFFFF00FF);
            UiColor_Set(UI_TEXT(arg1)->color2, 0xFFFF00FF);
        } else {
            UiColor_Set(UI_TEXT(arg1)->color, -1);
            UiColor_Set(UI_TEXT(arg1)->color2, -1);
        }
    }
    return 0;
}

void func_8AF04514(UiNode *arg0) {
    (UI_IMAGE(arg0)->archive) = 0xB5;
    (UI_IMAGE(arg0)->entry) = 1;
    UiColor_Set(UI_IMAGE(arg0)->primColor, -1);
}

void func_8AF04530(UiNode *arg0) {
    (UI_IMAGE(arg0)->archive) = 0xB5;
    (UI_IMAGE(arg0)->entry) = 0;
    UiColor_Set(UI_IMAGE(arg0)->primColor, 0xDC0000FF);
}

void func_8AF0454C(UiNode *arg0) {
    UI_IMAGE(arg0)->archive = 0xB6;
    UI_IMAGE(arg0)->entry = 0;
}


// PORT: func_8AC00334 is declared in fragment43.h

extern void func_8AF01020(s16, s16);

s32 func_8AF0455C(s32 arg0, UiNode *arg1) {
    F44Book *inner;
    s32 x;
    s32 y;
    struct unk_D_8AF27E30 *node = arg1->userData;
    u8 flag;
    u8 *entry;
    s16 mode = 0;
    s16 pos[2];
    s32 i;
    UiNode *p;
    entry = D_8AF2BDD8->value;
    inner = &D_8AF26460->body.book;
    switch (D_8AF2BA6C) {
    case 3: break;
    case 4: mode = 1; break;
    case 5: mode = 2; break;
    }
    flag = func_8AC00334(mode, (s16)(node->index - 1));
    switch (arg0) {
    case 0:
        p = inner->frame;
        inner->left = p->x + 5;
        inner->top = p->y + 190;
        inner->right = p->width + p->x - 5;
        inner->bottom = p->height + p->y + 45;
        if (flag == 0) func_8AF04514(arg1);
        else func_8AF0454C(arg1);
        if (mode == *(s8 *)(entry + 0x16)) {
            for (i = 0; i < 10; i++) {
                if (node->index == *(s8 *)(entry + i + 4)) func_8AF04530(arg1);
            }
        }
        break;
    case 1:
        D_8AF2BF80 = 1;
        if (node->unk_0C == 0) {
            UiTree_GetDrawOrigin(pos);
            D_8AF26464 = arg1->y + pos[1];
        } else if (node->unk_10 == 0) {
            UiTree_GetDrawOrigin(pos);
            D_8AF26468 = arg1->y + pos[1];
        }
        if (UI_IMAGE(arg1)->entry == 0) flag = 0xFF;
        if (arg1->id == inner->cursorKey) {
            if (UiTree_GetDrawOrigin(pos)) {} // FAKE: keeps the s32 return out of the next block
            inner->cursorX = arg1->x + pos[0];
            inner->cursorY = arg1->y + pos[1];
            if (inner->bottom < inner->cursorY) {
                inner->scrollY -= 10;
                inner->dir = 1;
            } else if (inner->cursorY < inner->top) {
                inner->scrollY += 10;
                inner->dir = -1;
            } else {
                inner->dir = 0;
            }
            y = (s16)inner->cursorY;
            if ((s16)inner->cursorX != inner->cursorX || y != inner->cursorY) func_8AF00130(1);
            D_8AF2BF84 = inner->cursorX - 45;
            D_8AF2BF86 = inner->cursorY;
            func_8AF01020(D_8AF2BF84, D_8AF2BF86);
            if (flag == 0) UiColor_Set(UI_IMAGE(arg1)->primColor, 0xFFFF00FF);
        } else if (flag == 0) UiColor_Set(UI_IMAGE(arg1)->primColor, -1);
        break;
    }
    return 0;
}
extern s32 UiTree_GetDrawOrigin(s16 *);
// PORT: Text_GetString is declared in port_types.h
void func_8AF04894(s32 arg0, UiNode *arg1) {
    s16 pos[5];
    switch (arg0) {
    case 0:
        arg1->status &= ~2;
        D_8AF2C584 = Text_GetString(0x37, 0x1EE);
        D_8AF2C588 = Text_GetString(0x37, 0x1EF);
        D_8AF2C58C = Text_GetString(0x37, 0x1F0);
        break;
    case 1:
        UiTree_GetDrawOrigin(pos);
        pos[3] = arg1->x + pos[0];
        pos[2] = arg1->y + pos[1];
        Font_ResetDrawState();
        Font_SetActive(8, 0);
        Font_SetEnvColor(0xFF, 0xFF, 5, 0xFF);
        switch (D_8AF2BA6C) {
        case 3:
            Font_PrintfAligned(pos[3], pos[2], 1, D_8AF28A90, D_8AF2C584);
        break;
        case 4:
            Font_PrintfAligned(pos[3], pos[2], 1, D_8AF28A94, D_8AF2C588);
        break;
        case 5:
            Font_PrintfAligned(pos[3], pos[2], 1, D_8AF28A98, D_8AF2C58C);
        break;
        }
        Font_EndDraw();
        break;
    }
}

extern unk_D_8AF2BFB4 D_8AF2BFB4;
extern unk_D_8AF2BFB4 D_8AF2BFB8;
s32 func_8AF04A14(s32 arg0, UiNode *arg1) {
    switch (arg0) {
        case 0:
            UiColor_Set(UI_PANEL(arg1)->fillColor, D_8AF2BFB4.unk_0);
            UiColor_Set(UI_PANEL(arg1)->fillColor2, D_8AF2BFB8.unk_0);
            break;
        case 1: // karodo: empty arm; without it the switch compiles as an if
            break;
    }
    return 0;
}

/* mkdraft:func_8AF04A54 begin */

// Case 0 blends the working color D_8AF2C590 with D_8AF2C594, weighting the D_8AF2C594 bytes
// 217/292 and the D_8AF2C590 bytes 75/292, and stores the result in the two RGBA fields
// arg1+0x2C and arg1+0x30 (func_8AF04530 writes 0xDC0000FF, opaque red, to arg1+0x2C).
// unk_D_8AF2BFB4 and D_8AF2BFB4/D_8AF2BFB8 are declared for func_8AF04A14 above.
// The byte loads reach both words through these two pointers rather than through the symbols
// themselves so they cannot be hoisted above the word stores that initialize the words: the
// retail code loads each byte after the store that wrote it.

s32 func_8AF04A54(s32 arg0, UiNode *arg1) {
    s32 pad; // FAKE: never read or written; as the first auto it moves c from sp+0xC
             // to sp+0x10 and the frame from 0x10 to 0x18. Score 31 without it.
    Color_RGBA8 c;
    u8 *cur = D_8AF2C590;
    u8 *tgt = D_8AF2C594;

    switch (arg0) {
    case 0:
        D_8AF2C598 = arg1->x;
        D_8AF2C59A = arg1->y;
        UiColor_Set(D_8AF2C590, D_8AF2BFB4.unk_0); // PORT: the N64 copies the 0xRRGGBBAA words; bytes are RGBA
        UiColor_Set(D_8AF2C594, D_8AF2BFB8.unk_0);
        c.r = (tgt[0] * 217 + cur[0] * 75) / 292;
        c.g = (tgt[1] * 217 + cur[1] * 75) / 292;
        c.b = (tgt[2] * 217 + cur[2] * 75) / 292;
        c.a = (tgt[3] * 217 + cur[3] * 75) / 292;
        UI_IMAGE(arg1)->renderMode = 0x22;
        memcpy(UI_IMAGE(arg1)->primColor, &c, 4);
        memcpy(UI_IMAGE(arg1)->envColor, &c, 4);
        break;
    case 1: // karodo: empty arm; without it the switch compiles as an if
        break;
    }
    return 0;
}
/* mkdraft:func_8AF04A54 end */

// PORT: UiNode_SetCallback is declared in 4EE50.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
void func_8AF04C50(F44ListObject *arg0, UiNode *arg1, struct unk_D_8AF27E30 *arg2) {
    void *callback = func_8AF0455C;
    arg0->body.book.cursorKey = arg2->unk_14;
    arg0->body.book.record = arg2;
    while (1) {
        s32 value = arg2->unk_14;
        UiNode *found;
        if (value == 0) {
            break;
        }
        found = func_8AC06D8C(arg1, value);
        if (found != 0) {
            UiNode_SetCallback(found, callback, arg2);
        }
        arg2++;
    }
}

// PORT: UiNode_SetCallback is declared in 4EE50.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
void func_8AF04CC8(F44ListObject *arg0, UiNode *arg1, struct unk_D_8AF27E30 *arg2) {
    void *callback = func_8AF044C4;
    F44Book *offset;
    arg0->body.book.key = arg2->key; // a two-word copy on the N64
    arg0->body.book.unk_4BC = arg2->unk_08;
    arg0->body.book.record = arg2;
    while (1) {
        s32 value = arg2->key;
        UiNode *found;
        if (value == 0) break;
        offset = &arg0->body.book;
        found = func_8AC06D8C(arg1, value);
        offset->record->node = found; // always the first record, as on the N64
        if (found != 0) UiNode_SetCallback(found, callback, offset);
        arg2++;
    }
}

s16 *func_8AF04D68(void) { // PORT: the lists are s16 (was u8 *)
    s16 *result;

    switch (D_8AF2BA6C) {
    case 3:
        result = D_8AF264A0;
        break;
    case 4:
        result = D_8AF264D4;
        break;
    case 5:
        result = D_8AF264F8;
        break;
    default:
        result = NULL;
        break;
    }
    return result;
}

// Returns the index of id in the -1-terminated s16 list chosen by func_8AF04D68,
// or -1 if id is absent or no list exists for D_8AF2BA6C.
s32 func_8AF04DB8(s32 id) {
    s32 index;
    s16 *entry;
    s32 result = -1;

    entry = (s16 *)func_8AF04D68();
    if (entry == NULL) {
        return -1;
    }

    for (index = 0;; index++) {
        if (*entry == -1) {
            break;
        }
        if (id == *entry) {
            result = index;
            break;
        }
        entry++;
    }
    return result;
}
F44BookPage *func_8AF04E2C(F44ListObject *arg0, s32 arg1) {
    s32 index;

    index = func_8AF04DB8(arg1);
    if (index == -1) {
        return NULL;
    }
    if (index >= 100) {
        return NULL;
    }
    return &arg0->body.book.pages[index];
}

/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC03C28 is declared in fragment43.h
// PORT: UiNode_SetCallback is declared in 4EE50.h
void func_8AF04E8C(UiNode *arg0) {
    UiNode *result;
    s32 i;
    void *callback = func_8AC03C28;
    func_8AC06D8C(arg0, 0x706C7463);
    result = func_8AC06D8C(arg0, 0x69636E63);
    for (i = 0; i < 6; i++) {
        UiNode *value = func_8AC06D8C(arg0, 0x69636E30 + i);
        if (value) {
            UiNode_SetCallback(value, callback, result);
        }
    }
}

/* mkdraft:func_8AF04F38 begin */
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: UiNode_SetCallback is declared in 4EE50.h
// PORT: func_8AC04604 is declared in fragment43.h

void func_8AF04F38(UiNode *arg0) {
    UiNode *value;
    UiNode *handles[6];
    s32 i;
    void *callback = func_8AC04604;

    handles[0] = func_8AC06D8C(arg0, 0x74636131);
    handles[1] = func_8AC06D8C(arg0, 0x74636132);
    handles[2] = func_8AC06D8C(arg0, 0x74636133);
    handles[3] = func_8AC06D8C(arg0, 0x74636134);
    handles[4] = func_8AC06D8C(arg0, 0x74636135);
    handles[5] = func_8AC06D8C(arg0, 0x74636136);
    for (i = 0; i < 6; i++) {
        value = handles[i];
        if (value != 0) {
            UiNode_SetCallback(value, callback, (void *)(intptr_t)i);
        }
    }
}
/* mkdraft:func_8AF04F38 end */

extern void *UiScript_Load(s32);
// PORT: UiScript_Build is declared in 4EE50.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: func_8AC00DF4 is declared in fragment43.h
extern s32 UiScript_LoadResources(u8 *, s32 *);
// PORT: func_8AC03334 is declared in fragment43.h
extern void ResourceManager_LoadTextureFile(s32);
/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC06400 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC05ED4 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC027D0 is declared in fragment43.h
// PORT: func_8AC02C80 is declared in fragment43.h
extern void Audio_PlayMusic(s32);

void func_8AF0501C(F44ListObject *arg0, s32 arg1, s32 arg2) {
    void *state;
    void *heap;
    UiNode *slid;
    UiNode *obj;
    UiNode *mark;
    UiNode *cate;
    s32 idx;
    UiNode *waku;
    UiNode *oya;
    s32 sfx;
    F44BookPage *ent;
    UiNode *winc;
    UiNode *su;
    F44Book *base;

    winc = NULL;
    base = &arg0->body.book;
    D_8AF2C322 = 0;
    if (arg0->body.book.count < 100) {
        heap = UiScript_Load(arg1);
        state = MainPool_AllocState(main_pool_get_available(), 0);
        idx = func_8AF04DB8(arg1);
        obj = UiScript_Build(state, heap);
        MainPool_FinalizeAllocation(state);
        if (idx != -1 && idx < 100) {
            ent = &base->pages[idx];
            ent->page = obj;
            ent->end = func_8AC06D8C(obj, 0x656E646C);
            ent->layout = heap;
            func_8AC00DF4(ent->page);
            func_8AF04F38(ent->page);
            switch (D_8AF2BA6C) {
                case 3:
                    D_8AF2BFB4.unk_0 = 0xA07819FF;
                    D_8AF2BFB8.unk_0 = 0xE6DC64FF;
                    sfx = 0x11F;
                    break;
                case 4:
                    D_8AF2BFB4.unk_0 = 0x147D32FF;
                    D_8AF2BFB8.unk_0 = 0x64DB64FF;
                    sfx = 0x120;
                    break;
                case 5:
                    D_8AF2BFB4.unk_0 = 0x143C82FF;
                    D_8AF2BFB8.unk_0 = 0xA5C8FF;
                    sfx = 0x121;
                    break;
                default:
                    sfx = 0;
                    break;
            }
            switch (arg1) {
                case 0x59:
                    if (arg2 == 1) {
                        UiScript_LoadResources(ent->layout, 0);
                        func_8AF04C50(arg0, ent->page, D_8AF27E30);
                        func_8AF04CC8(arg0, ent->page, D_8AF27E30);
                        UiNode_SetCallback(ent->page, func_8AF03D34, base);
                        UiNode_SetCallback(ent->end, func_8AF03F4C, base);
                        func_8AC03334(ent->page, 0x74305F6C, 0x74305F72, D_8AF2C330);
                        func_8AC03334(ent->page, 0x74315F6C, 0x74315F72, D_8AF2C35C);
                        func_8AC03334(ent->page, 0x74325F6C, 0x74325F72, D_8AF2C388);
                        func_8AC03334(ent->page, 0x74335F6C, 0x74335F72, D_8AF2C3B4);
                        func_8AC03334(ent->page, 0x74345F6C, 0x74345F72, D_8AF2C3E0);
                        func_8AC03334(ent->page, 0x74355F6C, 0x74355F72, D_8AF2C40C);
                        func_8AF04E8C(ent->page);
                    }
                    break;
                case 0x42:
                    if (arg2 == 1) {
                        UiScript_LoadResources(ent->layout, 0);
                        func_8AF04C50(arg0, ent->page, D_8AF28274);
                        func_8AF04CC8(arg0, ent->page, D_8AF28274);
                        UiNode_SetCallback(ent->page, func_8AF03D34, base);
                        UiNode_SetCallback(ent->end, func_8AF03F4C, base);
                        func_8AC03334(ent->page, 0x74305F6C, 0x74305F72, D_8AF2C330);
                        func_8AC03334(ent->page, 0x74315F6C, 0x74315F72, D_8AF2C35C);
                        func_8AC03334(ent->page, 0x74325F6C, 0x74325F72, D_8AF2C388);
                        func_8AC03334(ent->page, 0x74335F6C, 0x74335F72, D_8AF2C3B4);
                        func_8AC03334(ent->page, 0x74345F6C, 0x74345F72, D_8AF2C3E0);
                        func_8AF04E8C(ent->page);
                    }
                    break;
                case 0x4D:
                    if (arg2 == 1) {
                        UiScript_LoadResources(ent->layout, 0);
                        func_8AF04C50(arg0, ent->page, D_8AF284E4);
                        func_8AF04CC8(arg0, ent->page, D_8AF284E4);
                        UiNode_SetCallback(ent->page, func_8AF03D34, base);
                        UiNode_SetCallback(ent->end, func_8AF03F4C, base);
                        func_8AC03334(ent->page, 0x74305F6C, 0x74305F72, D_8AF2C330);
                        func_8AC03334(ent->page, 0x74315F6C, 0x74315F72, D_8AF2C35C);
                        func_8AC03334(ent->page, 0x74325F6C, 0x74325F72, D_8AF2C388);
                        func_8AC03334(ent->page, 0x74335F6C, 0x74335F72, D_8AF2C3B4);
                        func_8AF04E8C(ent->page);
                    }
                    break;
                case 0x58:
                    UiScript_LoadResources(ent->layout, 0);
                    UiNode_SetCallback(func_8AC06D8C(ent->page, 0x6579655F), func_8AF03730, 0);
                    UiNode_SetCallback(ent->page, func_8AF03F14, base);
                    break;
                case 0x30:
                    ResourceManager_LoadTextureFile(sfx);
                    UiScript_LoadResources(ent->layout, 0);
                    D_8AF2BF64 = func_8AC06D8C(ent->page, 0x6F62695F);
                    su = func_8AC06D8C(ent->page, 0x735F755F);
                    D_8AF2C088 = func_8AC06D8C(ent->page, 0x735F645F)->y - su->y;
                    D_8AF2BF50 = func_8AC06D8C(ent->page, 0x6162746E);
                    func_8AC05E40(ent->page, 0x6162746E, D_8AF2C278);
                    func_8AC06400(D_8AF2C278, D_8AF2BF50);
                    D_8AF2BF50->status &= ~1;
                    mark = func_8AC06D8C(ent->page, 0x6D61726B);
                    UI_IMAGE(mark)->archive = sfx;
                    UI_IMAGE(mark)->entry = 0;
                    UiNode_SetCallback(ent->page, func_8AF03F14, base);
                    slid = func_8AC06D8C(ent->page, 0x736C6964);
                    UiNode_SetCallback(slid, func_8AF04404, base);
                    UiImageNode_SetAnimationCursor(UI_IMAGE(slid), (u8 *)&D_8AF2C4E8);
                    UiImageNode_PlayAnimation(UI_IMAGE(slid), &D_8AF26498);
                    cate = func_8AC06D8C(ent->page, 0x63617465);
                    UiNode_SetCallback(cate, func_8AF03DA8, cate);
                    UiNode_SetCallback(func_8AC06D8C(ent->page, 0x6B6F756D), func_8AF03DF0, base);
                    UiNode_SetCallback(func_8AC06D8C(ent->page, 0x66756B69), func_8AF04A54, 0);
                    func_8AC05ED4(ent->page, 0x79616A31, &D_8AF2C098);
                    func_8AC05ED4(ent->page, 0x79616A32, &D_8AF2C110);
                    oya = func_8AC06D8C(ent->page, 0x6F796131);
                    D_8AF2BF54 = oya;
                    D_8AF2BF54->status &= ~1;
                    winc = func_8AC06D8C(ent->page, 0x77696E63);
                    D_8AF2BF5C = func_8AC06D8C(ent->page, 0x6D696769);
                    D_8AF2BF58 = func_8AC06D8C(ent->page, 0x68696461);
                    UiNode_SetCallback(D_8AF2BF5C, func_8AF013D8, 0);
                    UiNode_SetCallback(D_8AF2BF58, func_8AF013D8, 0);
                    D_8AF2BF48 = func_8AC06D8C(ent->page, 0x74616731);
                    D_8AF2BF4C = func_8AC06D8C(ent->page, 0x74616732);
                    func_8AC027D0(ent->page, 0x4D617331, D_8AF2BFC0, D_8AF2BFB8.unk_0);
                    func_8AC027D0(ent->page, 0x4D617332, D_8AF2BFF0, D_8AF2BFB8.unk_0);
                    func_8AC027D0(ent->page, 0x4D617333, D_8AF2C028, D_8AF2BFB4.unk_0);
                    func_8AC027D0(ent->page, 0x4D617334, D_8AF2C058, D_8AF2BFB4.unk_0);
                    func_8AC02C80(ent->page, 0x725F6C5F, 0x725F725F, D_8AF2BF88);
                    break;
                case 4:
                    UiScript_LoadResources(ent->layout, 0);
                    waku = func_8AC06D8C(ent->page, 0x77616B75);
                    base->frame = waku;
                    UiNode_SetCallback(waku, func_8AF03E38, waku);
                    D_8AF2BF68 = func_8AC06D8C(ent->page, 0x6B6F6B31);
                    UiNode_SetCallback(D_8AF2BF68, func_8AF04A14, 0);
                    break;
                case 0x31:
                    ResourceManager_LoadTextureFile(sfx);
                    ResourceManager_LoadTextureFile(0xB5);
                    ResourceManager_LoadTextureFile(0xB6);
                    D_8AF2BF60 = func_8AC06D8C(ent->page, 0x6F62695F);
                    UiNode_SetCallback(ent->page, func_8AF03F14, base);
                    UiNode_SetCallback(func_8AC06D8C(ent->page, 0x7469746C), func_8AF04894, base);
                    slid = func_8AC06D8C(ent->page, 0x736C6964);
                    UiNode_SetCallback(slid, func_8AF04340, base);
                    UiImageNode_SetAnimationCursor(UI_IMAGE(slid), (u8 *)&D_8AF2C4E8);
                    UiImageNode_PlayAnimation(UI_IMAGE(slid), &D_8AF26498);
                    su = func_8AC06D8C(ent->page, 0x735F755F);
                    D_8AF2C088 = func_8AC06D8C(ent->page, 0x735F645F)->y - su->y;
                    UiNode_SetCallback(func_8AC06D8C(ent->page, 0x66756B69), func_8AF04A54, 0);
                    mark = func_8AC06D8C(ent->page, 0x6D61726B);
                    UI_IMAGE(mark)->archive = sfx;
                    UI_IMAGE(mark)->entry = 0;
                    func_8AC05ED4(ent->page, 0x79616A31, &D_8AF2C188);
                    func_8AC05ED4(ent->page, 0x79616A32, &D_8AF2C200);
                    func_8AC027D0(ent->page, 0x4D617331, D_8AF2BFC0, D_8AF2BFB8.unk_0);
                    func_8AC027D0(ent->page, 0x4D617332, D_8AF2BFF0, D_8AF2BFB8.unk_0);
                    func_8AC027D0(ent->page, 0x4D617333, D_8AF2C028, D_8AF2BFB4.unk_0);
                    func_8AC027D0(ent->page, 0x4D617334, D_8AF2C058, D_8AF2BFB4.unk_0);
                    func_8AC02C80(ent->page, 0x725F6C5F, 0x725F725F, D_8AF2BF88);
                    Audio_PlayMusic(7);
                    break;
                default:
                    UiNode_SetCallback(ent->page, func_8AF03FF8, base);
                    UiNode_SetCallback(ent->end, func_8AF03F4C, base);
                    break;
            }
            if (winc != NULL) {
                UiColor_Set(UI_PANEL(winc)->fillColor, D_8AF2BFB4.unk_0);
                UiColor_Set(UI_PANEL(winc)->fillColor2, D_8AF2BFB8.unk_0);
            }
            if (arg2 == 1) {
                ent->page->status |= 1;
                ent->page->status |= 2;
            } else {
                ent->page->status &= ~1;
                ent->page->status &= ~2;
            }
            D_8AF2C548 = 0;
            D_8AF2BF6C = 0;
            D_8AF2BF70 = 0;
        }
    }
}

// PORT: func_8AC00FFC is declared in fragment43.h
extern s32 func_8004C4B0(s32);
// PORT: func_8AC006F4 is declared in fragment43.h

// Resets the per-mode id buffer at arg0 + 0x28, then replays the id list
// returned by func_8AF04D68 through func_8AF0501C.
//
// func_8AF0501C reads the entry counter at arg0 + 0x4D8 (sub->unk_4B0) and
// returns without recording the id once the counter reaches 100, so the
// counter is incremented here after every call.

void func_8AF05C10(F44ListObject *arg0) {
    s32 var_a2;
    s16 temp_a1;
    s16 *var_s0;
    F44Book *sub;

    sub = &arg0->body.book;
    D_8AF2C2F0 = 0;
    if (D_8AF2BE80 == 0) {
        func_8AC00FFC(0x4F475343);
    }
    D_8AF2BE80 = 1;
    D_8AF2BF40 = 0;
    func_8004C4B0(0x37);
    func_8AC006F4();
    sub->unk_4BC &= 0x00FFFFFF; // PORT: a byte store at 0x4BC, the top byte of the big-endian word
    sub->count = 0;
    D_8AF2BF74 = 0;
    D_8AF2C094 = 0;
    var_s0 = (s16 *)func_8AF04D68();
    // func_8AF04D68 returns a -1-terminated list of ids (possibly NULL, empty).
    for (;;) {
        temp_a1 = *var_s0;
        if (temp_a1 == -1) {
            break;
        }
        // Selection flag: func_8AF0501C sets bits 0 and 1 of the record's
        // u16 status word when var_a2 is non-zero, and clears them when it is
        // zero. The mode's own id (D_8AF2BE84 2, 3 or 4) is selected, as are
        // 4, 0x31 and 0x58 in every mode.
        var_a2 = 0;
        switch (temp_a1) {
        case 0x59:
            if (D_8AF2BE84 == 2) {
                var_a2 = 1;
            }
            break;
        case 0x42:
            if (D_8AF2BE84 == 3) {
                var_a2 = 1;
            }
            break;
        case 0x4D:
            if (D_8AF2BE84 == 4) {
                var_a2 = 1;
            }
            break;
        case 4:
        case 0x31:
        case 0x58:
            var_a2 = 1;
            break;
        default:
            break;
        }
        func_8AF0501C(arg0, temp_a1, var_a2);
        var_s0++;
        sub->count += 1;
    }
    // Store the id of the mode's table set. func_8AF05E14 reads it back from
    // arg0 + 0x4DC (sub->pageId) and picks D_8AF27E30, D_8AF28274 or
    // D_8AF284E4 from it.
    switch (D_8AF2BE84) {
    case 2:
        sub->pageId = 0x59;
        break;
    case 3:
        sub->pageId = 0x42;
        break;
    case 4:
        sub->pageId = 0x4D;
        break;
    }
}

struct unk_D_8AF27E30 *func_8AF05DC8(F44Book *arg0) {
    struct unk_D_8AF27E30 *node;
    s32 key;
    s32 entry_key;
    struct unk_D_8AF27E30 *result;

    node = arg0->record;
    key = arg0->key;
    result = NULL;
    if (node == NULL) {
        return NULL;
    }
loop:
    entry_key = node->key;
    if (entry_key != 0) {
        if (entry_key == key) {
            result = node;
        } else {
            node++;
            goto loop;
        }
    }
    return result;
}

s32 func_8AF05E14(F44ListObject *arg0, s32 arg1) {
    s32 result;
    struct unk_D_8AF27E30 *node;
    s32 state;
    s32 entry;

    result = -1;
    state = arg0->body.book.pageId;
    switch (state) {
    default:
        break;
    case 0x59:
        node = D_8AF27E30;
        break;
    case 0x42:
        node = D_8AF28274;
        break;
    case 0x4D:
        node = D_8AF284E4;
        break;
    }
    while (1) {
        entry = node->key;
        if (entry == 0) {
            break;
        }
        if (arg1 == entry) {
            result = node->unk_20;
            break;
        }
        node++;
    }
    return result;
}

s32 func_8AF05E94(F44Book *arg0) {
    struct unk_D_8AF27E30 *node;
    s32 key;
    s32 entry_key;
    s32 result;

    node = arg0->record;
    key = arg0->key;
    result = -1;
    if (node == NULL) {
        return -1;
    }
loop:
    entry_key = node->key;
    if (entry_key != 0) {
        if (entry_key == key) {
            result = node->unk_20;
        } else {
            node++;
            goto loop;
        }
    }
    return result;
}
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC00FFC is declared in fragment43.h
extern s32 UiScript_LoadResources(u8 *, s32 *);
extern void Audio_PlayMusic(s32);

void func_8AF05EE0(F44ListObject *arg0) {
    F44Book *sub;
    F44BookPage *entry;
    UiNode *current;
    UiNode *old;
    UiNode *h14;
    UiNode *h2;
    UiNode *h7;
    UiNode *h6;
    UiNode *h13;
    UiNode *h10;
    UiNode *h15;
    UiNode *h8;
    UiNode *h9;
    UiNode *h11;
    UiNode *h1;
    UiNode *h3;
    UiNode *h12;
    UiNode *h5;
    UiNode *h4;
    u16 *tbl;
    s32 key;

    sub = &arg0->body.book;
    D_8AF2C322 = 0;
    func_8AF03B74();
    old = func_8AF04E2C(arg0, sub->pageId)->page;
    if ((D_8AF2C090 = func_8AF05E14(arg0, sub->key)) == -1) {
        return;
    }
    entry = func_8AF04E2C(arg0, D_8AF2C090);
    current = entry->page;
    sub->pageId = *(s32 *)&D_8AF2C090;
    D_8AF2C094 = 1;
    D_8AF2C2F0 = 0;

    h1 = func_8AC06D8C(entry->page, 0x53453031);
    h2 = func_8AC06D8C(entry->page, 0x53453032);
    h3 = func_8AC06D8C(entry->page, 0x53453033);
    if (h1 != 0) {
        UiNode_SetCallback(h1, (void *)&func_8AF03878, (void *)0);
    }
    if (h2 != 0) {
        UiNode_SetCallback(h2, (void *)&func_8AF03878, (void *)1);
    }
    if (h3 != 0) {
        UiNode_SetCallback(h3, (void *)&func_8AF03878, (void *)2);
    }

    h4 = func_8AC06D8C(entry->page, 0x4A565331);
    h5 = func_8AC06D8C(entry->page, 0x4A565332);
    h6 = func_8AC06D8C(entry->page, 0x4A565333);
    if (h4 != 0) {
        UiNode_SetCallback(h4, (void *)&func_8AF03BC4, (void *)0);
    }
    if (h5 != 0) {
        UiNode_SetCallback(h5, (void *)&func_8AF03BC4, (void *)1);
    }
    if (h6 != 0) {
        UiNode_SetCallback(h6, (void *)&func_8AF03BC4, (void *)2);
    }

    h7 = func_8AC06D8C(entry->page, 0x4A564431);
    h8 = func_8AC06D8C(entry->page, 0x4A564432);
    h9 = func_8AC06D8C(entry->page, 0x4A564433);
    if (h7 != 0) {
        UiNode_SetCallback(h7, (void *)&func_8AF03BC4, (void *)3);
    }
    if (h8 != 0) {
        UiNode_SetCallback(h8, (void *)&func_8AF03BC4, (void *)4);
    }
    if (h9 != 0) {
        UiNode_SetCallback(h9, (void *)&func_8AF03BC4, (void *)5);
    }

    h10 = func_8AC06D8C(entry->page, 0x4A564331);
    h11 = func_8AC06D8C(entry->page, 0x4A564332);
    h12 = func_8AC06D8C(entry->page, 0x4A564333);
    if (h10 != 0) {
        UiNode_SetCallback(h10, (void *)&func_8AF03BC4, (void *)6);
    }
    if (h11 != 0) {
        UiNode_SetCallback(h11, (void *)&func_8AF03BC4, (void *)7);
    }
    if (h12 != 0) {
        UiNode_SetCallback(h12, (void *)&func_8AF03BC4, (void *)8);
    }

    h13 = func_8AC06D8C(entry->page, 0x4A564531);
    h14 = func_8AC06D8C(entry->page, 0x4A564532);
    h15 = func_8AC06D8C(entry->page, 0x4A564533);
    if (h13 != 0) {
        UiNode_SetCallback(h13, (void *)&func_8AF03BC4, (void *)9);
    }
    if (h14 != 0) {
        UiNode_SetCallback(h14, (void *)&func_8AF03BC4, (void *)0xA);
    }
    if (h15 != 0) {
        UiNode_SetCallback(h15, (void *)&func_8AF03BC4, (void *)0xB);
    }

    func_8AF035E0(sub);
    sub->scrollX = 0;
    sub->scrollY = 0;
    sub->targetY = 0;
    D_8AF2BF50->status &= ~1;
    D_8AF2BF54->status &= ~1;
    D_8AF2C08A = 1;
    func_8004C594(2, D_8AF2C08A);
    D_8AF2C08C = 99;
    tbl = (u16 *)D_8AF2BA90[10];
loop:
    if (*tbl == D_8AF2C090) {
        D_8AF2C08C = tbl[1];
    } else {
        tbl += 2;
        goto loop;
    }
    func_8004C594(3, D_8AF2C08C);

    func_8AC00FFC(0x5273635A);
    D_8AF2BF40 = 1;
    UiScript_LoadResources(entry->layout, 0);
    current->status |= 1;
    current->status |= 2;
    old->status &= ~1;
    old->status &= ~2;
    old = func_8AF04E2C(arg0, 0x31)->page;
    old->status &= ~1;
    old->status &= ~2;
    current = func_8AF04E2C(arg0, 0x30)->page;
    current->status |= 1;
    current->status |= 2;
    D_8AF2646C = 0;
    Audio_PlayMusic(103);
}

s32 func_8AF06404(F44Book *arg0) {
    struct unk_D_8AF27E30 *node;
    s32 key;
    s32 entry_key;
    s32 result;

    node = arg0->record;
    key = arg0->key;
    result = -1;
    if (node == NULL) {
        return -1;
    }
loop:
    entry_key = node->key;
    if (entry_key != 0) {
        if (entry_key == key) {
            result = node->unk_24;
        } else {
            node++;
            goto loop;
        }
    }
    return result;
}
extern void Audio_PlayMusic(s32);
// PORT: func_8AC01064 is declared in fragment43.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
void func_8AF06450(F44ListObject *arg0, s32 arg1) {
    F44Book *sub = &arg0->body.book;
    UiNode *old;
    UiNode *current;
    F44BookPage *entry;
    D_8AF2C322 = 0;
    func_8AF03B74();
    D_8AF2C094 = 0;
    D_8AF2C2F0 = 0;
    old = func_8AF04E2C(arg0, sub->pageId)->page;
    current = func_8AF04E2C(arg0, arg1)->page;
    sub->pageId = arg1;
    func_8AF03678(sub, current);
    func_8AF07110();
    if (D_8AF2BF40 != 0) {
        func_8AC01064(0x5273635A);
        D_8AF2BF40 = 0;
    }
    current->status |= 1;
    current->status |= 2;
    old->status &= ~1;
    old->status &= ~2;
    old = func_8AF04E2C(arg0, 0x30)->page;
    old->status &= ~1;
    old->status &= ~2;
    current = func_8AF04E2C(arg0, 0x31)->page;
    current->status |= 1;
    current->status |= 2;
    D_8AF2BF60->status |= 1;
    entry = func_8AF04E2C(arg0, 0x58);
    current = entry->page;
    current->status |= 1;
    current->status |= 2;
    current = func_8AC06D8C(entry->page, 0x6A6F6261);
    current->status |= 1;
    current->status |= 2;
    Audio_PlayMusic(7);
}

// PORT: func_8AC008E4 is declared in fragment43.h

// PORT: func_8AC00824 is declared in fragment43.h

extern void func_8AF258B4(s32, s16);

// PORT: Util_Malloc is declared in port_types.h

// PORT: Util_Free is declared in port_types.h

s32 func_8AF065DC(F44ListObject *arg0) {
    s32 pad0[4]; /* FAKE: reserve the original frame's unused local slots. */
    s16 mode = 0;
    s32 pad1[2]; /* FAKE: preserve the original local-variable offsets. */
    F44Book *sub;
    s32 result;
    u8 *save;
    F44Book *temporary;
    s32 count;
    s32 pad2[1]; /* FAKE: preserve scratch-pointer stack slots. */
    if (func_8AC008E4() == 0) {
        if (D_8AF2C322 < 10) {
            if (D_8AF2BF60) D_8AF2BF60->status |= 1;
            if (D_8AF2BF64) D_8AF2BF64->status |= 1;
        } else {
            if (D_8AF2BF60) D_8AF2BF60->status &= ~1;
            if (D_8AF2BF64) D_8AF2BF64->status &= ~1;
        }
        D_8AF2C322++;
        if (D_8AF2C322 > 1000) D_8AF2C322 = 1000;
    } else {
        if (D_8AF2BF60) D_8AF2BF60->status |= 1;
        if (D_8AF2BF64) D_8AF2BF64->status |= 1;
    }
    if (arg0->kind == 4) {
    sub = &arg0->body.book;
    D_8AF2BF44 = func_8AF05DC8(sub);
    switch (sub->pageId) {
    case 89:
        func_8004C594(2, D_8AF2BF44->index);
        func_8004C594(3, 20); break;
    case 66:
        mode = 1;
        func_8004C594(2, D_8AF2BF44->index);
        func_8004C594(3, 11); break;
    case 77:
        mode = 2;
        func_8004C594(2, D_8AF2BF44->index);
        func_8004C594(3, 11); break;
    }
    func_8AF037EC();
    switch (D_8AF2C094) {
    case 0:
        if (D_8AF2C2F0 && !sub->dir && D_8AF2BF80 == 1) {
            if (*(u16 *)((u8 *)D_8AF263C0 + 12) & 0x800) {
                if (D_8AF2BF44 && D_8AF2BF44->unk_0C) {
                    func_8AF00130(1);
                    sub->key = D_8AF2BF44->unk_0C;
                    sub->cursorKey = D_8AF2BF44->unk_18;
                }
            } else if (*(u16 *)((u8 *)D_8AF263C0 + 12) & 0x400) {
                if (D_8AF2BF44 && D_8AF2BF44->unk_10) {
                    func_8AF00130(1);
                    sub->key = D_8AF2BF44->unk_10;
                    sub->cursorKey = D_8AF2BF44->unk_1C;
                }
            } else if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x8000) {
                result = func_8AF05E94(sub);
                if (result != -1 && result != sub->pageId) {
                    func_8AF00130(192);
                    func_8AF05EE0(arg0);
                }
            } else if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) {
                func_8AF00130(3);
                func_8AF258B4(0, mode);
                return -1;
            }
        }
        break;
    case 1:
        if (D_8AF2C08A == D_8AF2C08C && !D_8AF2BF74) {
            D_8AF2BF50->status |= 1;
            func_8AF03798();
        } else D_8AF2BF50->status &= ~1;
        if (D_8AF2C2F0 && !D_8AF2646C &&
            !(*(u16 *)((u8 *)D_8AF263C0 + 12) & 0x800) &&
            !(*(u16 *)((u8 *)D_8AF263C0 + 12) & 0x400) &&
            !(*(u16 *)((u8 *)D_8AF263C0 + 6) & 0x800) &&
            !(*(u16 *)((u8 *)D_8AF263C0 + 6) & 0x400) &&
            !(*(u16 *)((u8 *)D_8AF263C0 + 6) & 0x200) &&
            !(*(u16 *)((u8 *)D_8AF263C0 + 6) & 0x100)) {
            if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x8000) {
                if (D_8AF2C08A == D_8AF2C08C && !D_8AF2BF74) {
                    if (!D_8AF26564) {
                        D_8AF2C094 = 2;
                        D_8AF2C320 = 0;
                        D_8AF2BF54->status |= 1;
                        D_8AF2C328 = 0;
                        D_8AF2BF5C->status &= ~1;
                        D_8AF2BF58->status &= ~1;
                        D_8AF2BF50->status &= ~1;
                        func_8AF00130(194);
                    } else {
                        func_8AF00130(3);
                        func_8AF06404(sub);
                        if (D_8AF26564) { Audio_PlayMusic(7); return -2; }
                    }
                }
            } else if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) {
                if (func_8AF03B38() == 0) {
                    func_8AF00130(3);
                    result = func_8AF06404(sub);
                    if (D_8AF26564) { Audio_PlayMusic(7); return -2; }
                    if (result != -1 && result != sub->pageId) {
                        func_8AF06450(arg0, result);
                        func_8AC00824();
                    } else return -1;
                }
            }
        }
        break;
    case 2:
        count = D_8AF2C328;
        if (count >= 3) {
            D_8AF2BF68->status &= ~2;
            D_8AF2C328 = 3;
        } else D_8AF2C328 = count + 1;
        if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x8000) {
            if (D_8AF2C320 == 0) {
                save = D_8AF2BDD8->value;
                save[21] = D_8AF2BF44->index;
                temporary = Util_Malloc(sizeof(F44Book)); // 0x504 bytes on the N64
                func_8AF03624(temporary);
                *(s16 *)(save + 24) = temporary->scrollY;
                Util_Free(temporary);
                switch (D_8AF2BA6C) {
                default: save[3] = 0; break;
                case 3: save[3] = 0; break;
                case 4: save[3] = 1; break;
                case 5: save[3] = 2; break;
                }
                func_8AF00130(193);
                return -3;
            }
            func_8AF00130(3);
            result = func_8AF06404(sub);
            func_8AF06450(arg0, result);
            func_8AC00824();
            D_8AF2BF54->status &= ~1;
            D_8AF2BF68->status |= 2;
        } else if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) {
            D_8AF2BF54->status &= ~1;
            D_8AF2BF68->status |= 2;
            func_8AF00130(3);
            result = func_8AF06404(sub);
            func_8AF06450(arg0, result);
            func_8AC00824();
        } else if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x200) {
            if (D_8AF2C320 != 0) func_8AF00130(1);
            D_8AF2C320 = 0;
        } else if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x100) {
            if (D_8AF2C320 != 1) func_8AF00130(1);
            D_8AF2C320 = 1;
        }
        switch (D_8AF2C320) {
        case 0:
            UiColor_Set(UI_TEXT(D_8AF2BF48)->color, 0xFFFF00FF);
            UiColor_Set(UI_TEXT(D_8AF2BF48)->color2, 0xFFFF00FF);
            UiColor_Set(UI_TEXT(D_8AF2BF4C)->color, 0xFFFFFFFF);
            UiColor_Set(UI_TEXT(D_8AF2BF4C)->color2, 0xFFFFFFFF);
            D_8AF2BF58->status |= 1;
            D_8AF2BF5C->status &= ~1;
            break;
        case 1:
            UiColor_Set(UI_TEXT(D_8AF2BF48)->color, 0xFFFFFFFF);
            UiColor_Set(UI_TEXT(D_8AF2BF48)->color2, 0xFFFFFFFF);
            UiColor_Set(UI_TEXT(D_8AF2BF4C)->color, 0xFFFF00FF);
            UiColor_Set(UI_TEXT(D_8AF2BF4C)->color2, 0xFFFF00FF);
            D_8AF2BF58->status &= ~1;
            D_8AF2BF5C->status |= 1;
            break;
        }
        break;
    }
    D_8AF2BF80 = 0;
    }
    return 0;
}
extern void UiTree_Draw(UiNode *arg0);// PORT: as defined in game/src/4F800.c

// The N64 build declares this with an empty parameter list: func_8AF06EA4's two arguments stay in a0/a1 and
// reach func_8AF04E2C untouched, so the port passes them on explicitly.
void func_8AF06E74(F44ListObject *arg0, s32 arg1) {
    F44BookPage *temp_v0;

    temp_v0 = func_8AF04E2C(arg0, arg1);
    if (temp_v0 != NULL) {
        UiTree_Draw(temp_v0->page);
    }
}

// PORT: func_8AC05F00 is declared in fragment43.h
// PORT: func_8AC0695C is declared in fragment43.h
// PORT: func_8AC06A2C is declared in fragment43.h

// State machine for the mode stored in D_8AF2BA6C: func_8AF04D68 picks the
// -1-terminated s16 list of mode ids; for the "options" entry (0x31) it
// (re)builds the two option panels through func_8AC0695C/func_8AC06A2C, then
// func_8AF06E74 pushes the entry's object. On the first entry of the mode
// (D_8AF2C2F0 clear) it also raises a notification panel per visible option.
// FAKE: `volatile` holds the parameter in its 0x60(sp) home slot and reloads it
// for each func_8AF06E74 call; retail keeps that reload and spends the
// callee-saved registers on the loop-invariant panel addresses instead.
// Score without it: 1153.

void func_8AF06EA4(F44ListObject *volatile arg0) {
    s16 *state = func_8AF04D68();
    s16 value;

    while (1) {
        value = *state;
        if (value == -1) {
            break;
        }
        if (value == 49) {
            func_8AC0695C((void *)D_8AF2BFF0, (void *)D_8AF2BFC0, 0, 0, 8, 0, 0, 15, *(u32 *)&D_8AF2BFB8, *(u32 *)&D_8AF2BFB8, D_8AF2BDCC);
            func_8AC06A2C((void *)D_8AF2C058, (void *)D_8AF2C028, 0, 0, 8, 0, 0, 15, *(u32 *)&D_8AF2BFB4, *(u32 *)&D_8AF2BFB4, D_8AF2BDCC);
        }
        func_8AF06E74(arg0, value);
        state++;
    }

    if (D_8AF2C2F0 != 0) {
        switch (D_8AF2C094) {
        case 0:
            if (D_8AF2BF6C == 0) {
                func_8AC05F00(&D_8AF2C188);
            }
            if (D_8AF2BF70 == 0) {
                func_8AC05F00(&D_8AF2C200);
            }
            break;
        case 1:
        case 2:
            if (D_8AF2C08A >= 2) {
                func_8AC05F00(&D_8AF2C098);
            }
            if (D_8AF2C08A < D_8AF2C08C) {
                func_8AC05F00(&D_8AF2C110);
            }
            break;
        }
    }
    D_8AF2C2F0 = 1;
}

// PORT: main_pool_alloc is declared in main_pool.h
extern void Audio_InitializeBufferMemory(void *buffer);// PORT: as defined in game/src/269B0.c
// PORT: func_8AC00FFC is declared in fragment43.h

void func_8AF070B4(void) {
    if (D_8AF2646C == 0) {
        func_8AC00FFC(0x47425345);
        D_8AF2646C = 1;
        D_8AF2C020 = main_pool_alloc(0x8400, 0);
    }
    Audio_InitializeBufferMemory(D_8AF2C020);
}

extern void func_8002602C();
// PORT: func_8AC01064 is declared in fragment43.h
void func_8AF07110(void) {
    func_8002602C();
    if (D_8AF2646C != 0) {
        D_8AF2646C = 0;
        func_8AC01064(0x47425345);
    }
}
