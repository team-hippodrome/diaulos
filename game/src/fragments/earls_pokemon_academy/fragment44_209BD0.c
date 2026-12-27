#include "global.h"
#include "fragment44.h"
#include "47580.h"
#include "4AC10.h"
#include "4CC20.h"
#include "4F800.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: func_8AC0077C is declared in fragment43.h




s32 func_8AF1B960(s32 arg0, UiNode *arg1) {
    s16 position[2];

    switch (arg0) {
        case 0:
            break;
        case 1:
            UiTree_GetDrawOrigin(position);
            D_8AF37560 = arg1->x + position[0];
            D_8AF37562 = arg1->y + position[1];
            break;
    }
    return 0;
}

s32 func_8AF1B9C0(s32 arg0, UiNode *arg1) {
    s16 width;
    s16 height;

    switch (arg0) {
        case 0:
            break;
        case 1:
            // func_8AC0077C takes corner coordinates; func_8AC007B8 takes the same
            // rectangle as an origin plus width and height.
            //@src/fragments/43/fragment43_1E5A10.c
            width = D_8AF37240->width;
            height = D_8AF37240->height;
            func_8AC0077C(D_8AF37560, D_8AF37562, D_8AF37560 + width, D_8AF37562 + height);
            break;
    }
    return 0;
}

// PORT: Text_GetString is declared in port_types.h

s32 func_8AF1BA18(s32 arg0, UiNode *arg1) {
    switch (arg0) {
        case 0:
            D_8AF27494 = 480;
            break;
        case 1:
            D_8AF3759C = UI_TEXT(arg1)->spacing;
            D_8AF37594 = Text_CountLines(Text_GetString(UI_TEXT(arg1)->archive, UI_TEXT(arg1)->entry));
            D_8AF37598 = D_8AF37594 * D_8AF3759C;
            D_8AF27494 = arg1->y + D_8AF37598 - D_8AF37240->height - D_8AF3759C;
            if (D_8AF27494 <= 0) {
                D_8AF27494 = 1;
            }
            break;
    }
    return 0;
}

#ifndef M2C_FIELD /* mkdraft: m2c --valid-syntax helpers */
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

s32 func_8AF1BAE8(s32 arg0, void *arg1) {
    s16 temp_a0;
    s16 sp24;
    s16 temp_a2;
    s16 temp_a3;

    if ((arg0 != 0) && (arg0 == 1)) {
        temp_a0 = M2C_FIELD(arg1, s16 *, 8);
        sp24 = M2C_FIELD(arg1, s16 *, 0xA);
        temp_a2 = M2C_FIELD(arg1, s16 *, 0xC);
        temp_a3 = M2C_FIELD(arg1, s16 *, 0xE);
        if (D_8AF27490 != 0x27) {
            if (D_8AF27490 == 0x46) {
                Ui_DrawGradientQuad((s32) temp_a0, (s32) sp24, (s32) temp_a2, (s32) temp_a3, &D_8AF27480, &D_8AF27484);
            }
        } else {
            Ui_DrawGradientQuad((s32) temp_a0, (s32) sp24, (s32) temp_a2, (s32) temp_a3, &D_8AF27488, &D_8AF2748C);
        }
    }
    return 0;
}

void func_8AF1BB84(s16 arg0) {
    D_8AF27490 = arg0;
}

/* mkdraft:func_8AF1BB9C begin */
// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: UiNode_SetCallback is declared in 4EE50.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC06E98 is declared in fragment43.h
// PORT: func_8AC02C80 is declared in fragment43.h
// PORT: func_8AC02770 is declared in fragment43.h
/* PORT: func_8AC05ED4 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c


void func_8AF1BB9C(void) {
    UiNode *node;

    func_8AF00504(0x84);
    func_8AF00410(D_8AF27490);
    node = func_8AF003A8(D_8AF27490);
    D_8AF37244 = node->children;
    UiNode_SetCallback(D_8AF37244, (s32 *)func_8AF1B9C0, NULL);
    D_8AF37248 = func_8AC06D8C(node, 0x656E646C);
    UiNode_SetCallback(D_8AF37248, (s32 *)func_8AF1BA18, NULL);
    node = func_8AF003A8(0x84);
    func_8AC06E98(node);
    D_8AF37240 = func_8AC06D8C(node, 0x77695F31);
    UiNode_SetCallback(D_8AF37240, (s32 *)func_8AF1B960, NULL);
    D_8AF37240->children = D_8AF37244;
    func_8AC02C80(D_8AF37240, 0x72626E31, 0x72626E32, &D_8AF37568);
    func_8AC06E98(D_8AF37240);
    UiNode_SetCallback(func_8AC06D8C(node, 0x6E756E6F), (s32 *)func_8AF1BAE8, NULL);
    D_8AF37260 = func_8AC06D8C(node, 0x686F5F31);
    D_8AF37264 = func_8AC06D8C(node, 0x686F5F32);
    D_8AF37268 = func_8AC06D8C(node, 0x686F5F33);
    D_8AF3726C = func_8AC06D8C(node, 0x686F5F34);
    func_8AC02770(node, 0x686F5F31, &D_8AF37410, 0xA);
    func_8AC02770(node, 0x686F5F32, &D_8AF37440, 0xA);
    func_8AC02770(node, 0x686F5F33, &D_8AF37470, 0xA);
    func_8AC02770(node, 0x686F5F34, &D_8AF374A0, 0xA);
    D_8AF37250 = func_8AC06D8C(node, 0x6B695F31);
    D_8AF37254 = func_8AC06D8C(node, 0x6B695F32);
    D_8AF37258 = func_8AC06D8C(node, 0x6B695F33);
    D_8AF3725C = func_8AC06D8C(node, 0x6B695F34);
    func_8AC02770(node, 0x6B695F31, &D_8AF374D0, 0xA);
    func_8AC02770(node, 0x6B695F33, &D_8AF37500, 0xA);
    func_8AC05ED4(node, 0x79615F32, D_8AF37278);
    func_8AC05ED4(node, 0x79616A69, D_8AF372F0);
    D_8AF37274 = func_8AC06D8C(node, 0x6162746E);
    func_8AC05E40(node, 0x6162746E, &D_8AF37368);
    D_8AF37270 = func_8AC06D8C(node, 0x6B616765);
    func_8AC02770(node, 0x6B616765, &D_8AF37530, 0xA);
}
/* mkdraft:func_8AF1BB9C end */


s32 func_8AF1BED8(void) {
    if ((D_8AF37244->y) < 0) {
        return 1;
    }
    return 0;
}


s32 func_8AF1BF00(void) {
    if (-D_8AF27494 < (D_8AF37244->y)) {
        return 1;
    }
    return 0;
}

/* mkdraft:func_8AF1BF38 begin */

// PORT: func_8AC007FC is declared in fragment43.h
// PORT: func_8AC0619C is declared in fragment43.h
// PORT: func_8AC06220 is declared in fragment43.h
// PORT: func_8AC063AC is declared in fragment43.h
// PORT: func_8AC06D70 is declared in fragment43.h
extern void func_8AF00130(s32 code);


s16 func_8AF1BF38(void) {
    s16 result;

    func_8AC007FC();
    result = 0x16;
    switch (D_8AF37564) {
        case 0:
            if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) {
                func_8AF00130(3);
                result = 0x15;
            } else if ((*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x8000) && (func_8AF1BF00() == 0)) {
                func_8AF00130(0xC0);
                result = 0x15;
            } else if ((func_8AF1BED8() != 0) && (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x800)) {
                func_8AF00130(0xC4);
                D_8AF37564 = 1;
                D_8AF37566 = D_8AF37240->height + D_8AF37244->y;
            } else if ((func_8AF1BF00() != 0) && (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x8400)) {
                func_8AF00130(0xC4);
                D_8AF37564 = 2;
                D_8AF37566 = D_8AF37244->y - D_8AF37240->height;
            }
            break;
        case 1:
            D_8AF37244->y += 0x14;
            if (D_8AF37566 < D_8AF37244->y) {
                D_8AF37244->y = D_8AF37566;
                D_8AF37564 = 0;
            }
            break;
        case 2:
            D_8AF37244->y -= 0x14;
            if (D_8AF37244->y < D_8AF37566) {
                D_8AF37244->y = D_8AF37566;
                D_8AF37564 = 0;
            }
            break;
    }
    if (D_8AF27490 != 0x27) {
        if (D_8AF27490 == 0x46) {
            func_8AC06D70(&D_8AF37410, 0xE6DC64FF, 0x643C00FF, 6);
            func_8AC06D70(&D_8AF37440, 0xE6DC64FF, 0x643C00FF, 2);
            func_8AC06D70(&D_8AF37470, 0xE6DC64FF, 0x643C00FF, 6);
            func_8AC06D70(&D_8AF374A0, 0xE6DC64FF, 0x643C00FF, 2);
        }
    } else {
        func_8AC06D70(&D_8AF37410, 0x147D32FF, 0x64DB64FF, 6);
        func_8AC06D70(&D_8AF37440, 0x147D32FF, 0x64DB64FF, 2);
        func_8AC06D70(&D_8AF37470, 0x147D32FF, 0x64DB64FF, 6);
        func_8AC06D70(&D_8AF374A0, 0x147D32FF, 0x64DB64FF, 2);
    }
    func_8AC06D70(&D_8AF374D0, -1, 0xFF, 6);
    func_8AC06D70(&D_8AF37500, -1, 0xFF, 6);
    func_8AC06D70(&D_8AF37530, 0x80, 0x40, 6);
    func_8AC0619C(D_8AF37278, D_8AF2BDC6);
    func_8AC06220(D_8AF372F0, D_8AF2BDC6);
    if ((func_8AF1BF00() == 0) && (D_8AF37564 == 0)) {
        D_8AF37274->status |= 1;
        func_8AC063AC(&D_8AF37368, D_8AF2BDC6);
    } else {
        D_8AF37274->status &= 0xFFFE;
    }
    return result;
}
/* mkdraft:func_8AF1BF38 end */

// PORT: func_8AC05F00 is declared in fragment43.h

void func_8AF1C31C(void) {
    Font_ResetDrawState();
    Font_SetActive(16, 0);
    Font_SetEnvColor(255, 255, 255, 255);
    Font_EndDraw();
    if (func_8AF1BED8() != 0) {
        func_8AC05F00(D_8AF37278);
    }
    if (func_8AF1BF00() != 0) {
        func_8AC05F00(D_8AF372F0);
    }
}
