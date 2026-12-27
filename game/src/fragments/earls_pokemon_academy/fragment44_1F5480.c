#include "global.h"
#include "fragment44.h"
#include "4CC20.h"


// Resets two flag halfwords (bit 0 of +0x02 in *D_8AF2C638/*D_8AF2C63C) and the two RGBA colors at
// +0x28/+0x2C of *D_8AF2C640/*D_8AF2C644, then highlights the pair selected by D_8AF2C654:
// 0 sets the *D_8AF2C63C flag and turns *D_8AF2C640's colors yellow, 1 does the same for
// *D_8AF2C638 and *D_8AF2C644.
void func_8AF07210(void) {
    D_8AF2C638->status &= ~1;
    D_8AF2C63C->status &= ~1;
    UiColor_Set(UI_TEXT(D_8AF2C640)->color, 0xC3A05AFF);
    UiColor_Set(UI_TEXT(D_8AF2C640)->color2, 0xE1C38CFF);
    UiColor_Set(UI_TEXT(D_8AF2C644)->color, 0xC3A05AFF);
    UiColor_Set(UI_TEXT(D_8AF2C644)->color2, 0xE1C38CFF);
    switch (D_8AF2C654) {
        case 0:
            D_8AF2C63C->status |= 1;
            UiColor_Set(UI_TEXT(D_8AF2C640)->color, 0xFFFF00FF);
            UiColor_Set(UI_TEXT(D_8AF2C640)->color2, 0xFFFF00FF);
            break;
        case 1:
            D_8AF2C638->status |= 1;
            UiColor_Set(UI_TEXT(D_8AF2C644)->color, 0xFFFF00FF);
            UiColor_Set(UI_TEXT(D_8AF2C644)->color2, 0xFFFF00FF);
            break;
    }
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

s32 func_80054794();                                /* extern */

void func_8AF07300(void) {
    if (func_80054794() == 7) {
        switch (D_8AF2C654) {                       /* switch 1; irregular */
        case 0:                                     /* switch 1 */
            UI_TEXT(D_8AF2C648)->entry = 0x26;
            return;
        case 1:                                     /* switch 1 */
            UI_TEXT(D_8AF2C648)->entry = 0x25;
            return;
        }
    } else {
        switch (D_8AF2C654) {                       /* switch 2; irregular */
        case 0:                                     /* switch 2 */
            UI_TEXT(D_8AF2C648)->entry = 2;
            return;
        case 1:                                     /* switch 2 */
            UI_TEXT(D_8AF2C648)->entry = 0x30;
            return;
        }
    }
}
// PORT: ResourceManager_GetTexture is declared in port_types.h
/* PORT: UiNode_SetCallback is declared in 4EE50.h */ // PORT: void * where the definition takes a pointer
// PORT: func_8AC00270 is declared in fragment43.h
// PORT: func_8AC02770 is declared in fragment43.h
// PORT: func_8AC027D0 is declared in fragment43.h
// PORT: func_8AC04744 is declared in fragment43.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AF00504 is declared in fragment44.h

// Builds the two-page element set: loads pages 0xD2 and 0x35, looks up the named elements
// csr0/csr1, txt0/txt1, msg_, back, wnd0 and eye_, and binds callbacks to the cursor, text
// and eye elements. D_8AF2C654 selects the highlighted pair (func_8AF07210): 1, or
// D_8AF2C656 when D_8AF26550 is 1.


void func_8AF073B4(void) {
    UiNode *page;

    D_8AF2C660 = 0;
    D_8AF2C664 = 0;
    D_8AF2C666 = 6;
    D_8AF26940 = 0;
    if (func_80054794() == 7) {
        D_8AF26940 = 1;
    }
    func_8AF00504(0xD2);
    func_8AF00504(0x35);
    page = func_8AF003A8(0xD2);
    D_8AF2C638 = (u8 *)func_8AC06D8C(page, 0x63737230);
    D_8AF2C63C = (u8 *)func_8AC06D8C(page, 0x63737231);
    UiNode_SetCallback(D_8AF2C638, (s32 *)func_8AF013D8, 0);
    UiNode_SetCallback(D_8AF2C63C, (s32 *)func_8AF013D8, 0);
    D_8AF2C638->status &= ~1;
    D_8AF2C63C->status &= ~1;
    D_8AF2C640 = (u8 *)func_8AC06D8C(page, 0x74787430);
    D_8AF2C644 = (u8 *)func_8AC06D8C(page, 0x74787431);
    D_8AF2C648 = (u8 *)func_8AC06D8C(page, 0x6D73675F);
    D_8AF2C650 = (u8 *)func_8AC06D8C(page, 0x6261636B);
    func_8AC04744((s32 *)D_8AF2C670, page, 0x776E6430, 0x6D73675F);
    UiNode_SetCallback(func_8AC06D8C(page, 0x6579655F), (s32 *)func_8AC00270, 0);
    if (D_8AF2C65C != 0) {
        D_8AF2C66A = -0x1E0;
    } else {
        D_8AF2C66A = 0;
    }
    D_8AF2C66E = D_8AF2C650->y;
    D_8AF2C650->y = D_8AF2C66E + D_8AF2C66A;
    D_8AF2C65C = 0;
    page = func_8AF003A8(0x35);
    func_8AC027D0(page, 0x74697431, D_8AF2C5A0, -1);
    func_8AC027D0(page, 0x74697432, D_8AF2C5D0, -1);
    func_8AC02770(page, 0x7469746C, D_8AF2C600, 9);
    D_8AF2C634 = ResourceManager_GetTexture(0x11E, 3);
    D_8AF2C64C = (u8 *)func_8AC06D8C(page, 0x7469746C);
    UI_TEXT(D_8AF2C64C)->archive = 0x36;
    UI_TEXT(D_8AF2C64C)->entry = 0xF;
    D_8AF2C654 = 1;
    if (D_8AF26550 == 1) {
        D_8AF2C654 = D_8AF2C656;
    }
    func_8AF07300();
    D_8AF2C658 = 0;
    D_8AF2BDDC = 1;
}

/* mkdraft:func_8AF0769C begin */

// PORT: func_8AC007FC is declared in fragment43.h
// PORT: func_8AC06A94 is declared in fragment43.h
extern void func_8AF00130(s32);

// Per-frame handler for the pair of candidate cards on the character-select screen.
// D_8AF2C66A is the pair's horizontal slide offset in screen units; negative offsets are stepped
// toward 0 by 40 per frame once D_8AF2C658, a 0..20 entry counter, passes 16, and the offset is
// added to D_8AF2C66E (the pair's resting X) into the field at +0x0A of *D_8AF2C650 while it
// slides. Once the slide settles (D_8AF2C66A == 0) the pair index D_8AF2C654 selected by
// func_8AF07210 is moved with 0x200/0x100 on the input word at +8 of *D_8AF263C0 and confirmed
// with 0x8000, which latches D_8AF2C656/D_8AF26550 and returns 7 (pair 0) or 0x24 (pair 1).
// 0x4000 instead sets D_8AF2C660, which makes every later call count D_8AF2C664 and return 1
// once D_8AF2C666 frames have elapsed.


s16 func_8AF0769C(void) {
    s32 selected_pair;
    s16 previous_pair;
    s16 result;

    result = 1;
    func_8AC06A94(D_8AF2C5D0, D_8AF2C5A0, D_8AF2C64C, D_8AF2C634);
    D_8AF2C612 = 9;
    if (D_8AF2C660 != 0) {
        D_8AF2C664 += 1;
        if (D_8AF2C666 < D_8AF2C664) {
            D_8AF2BA68 = 1;
        }
        return 1;
    }
    if (D_8AF2C658 >= 16) {
        func_8AC007FC();
    }
    if (D_8AF2C658 < 20) {
        D_8AF2C658 = D_8AF2C658 + 1;
    }
    if (D_8AF2C658 >= 16 && D_8AF2C66A < 0) {
        D_8AF2C66A += 40;
        if (D_8AF2C658 == 16) {
            func_8AF00130(0xA9);
        }
        if (D_8AF2C66A >= 0) {
            D_8AF2C66A = 0;
            func_8AF00130(0xEB);
        }
    }
    D_8AF2C650->y = D_8AF2C66E + D_8AF2C66A;
    if (D_8AF2C66A == 0) {
        // FAKE: D_8AF2C654 is read twice so the switch control lands in a 32-bit slot and the
        // pre-switch value in a 16-bit one; the cfe fuses both reads into one load and copies it
        // to $v0 (switch) and $a0 (sign-extended compare). Switching on the global directly with
        // a single saved value scores 20, and the 32-bit local also accounts for the 8-byte frame;
        // without it the return value is spilled at 0x1C(sp) instead of 0x18(sp).
        selected_pair = D_8AF2C654;
        previous_pair = D_8AF2C654;
        switch (selected_pair) {
        case 0:
            if (M2C_FIELD(D_8AF263C0, u16 *, 8) & 0x200) {
                D_8AF2C654 = 1;
            }
            break;
        case 1:
            if (M2C_FIELD(D_8AF263C0, u16 *, 8) & 0x100) {
                D_8AF2C654 = 0;
            }
            break;
        }
        if (previous_pair != D_8AF2C654) {
            func_8AF00130(1);
            func_8AF07300();
        }
        if (M2C_FIELD(D_8AF263C0, u16 *, 8) & 0x8000) {
            D_8AF2C656 = D_8AF2C654;
            D_8AF26550 = 1;
            switch (D_8AF2C654) {
            case 0:
                func_8AF00130(0xBE);
                func_8AF07FF0();
                result = 7;
                break;
            case 1:
                func_8AF00130(0xBE);
                result = 36;
                break;
            }
        } else if (M2C_FIELD(D_8AF263C0, u16 *, 8) & 0x4000) {
            func_8AF00130(3);
            D_8AF2C660 = 1;
        }
    }
    if (D_8AF2C66A == 0) {
        func_8AF07210();
    }
    return result;
}
/* mkdraft:func_8AF0769C end */

void func_8AF07954(void) { }
