#include "global.h"
#include "fragment44.h"
#include "641E0.h"
#include "4CC20.h"
extern void _bzero(void *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: func_8AC00738 is declared in fragment43.h
// PORT: func_8AC007B8 is declared in fragment43.h
// PORT: func_8AC05F00 is declared in fragment43.h
// PORT: func_8AC06800 is declared in fragment43.h
// PORT: func_8AC06834 is declared in fragment43.h



s32 func_8AF1E2F0(u8 arg0, u8 arg1) {
    s32 nibble = arg1 & 0xF;
    if ((nibble == (arg0 & 0xF)) || (nibble == ((arg0 & 0xF0) >> 4))) {
        return 1;
    }
    return 0;
}

extern s32 func_80064474(u8, u16);
// Writes to arg0, terminated by -1, each species from Pokemon_GetSpeciesByJohtoDexNumber(1) through
// Pokemon_GetSpeciesByJohtoDexNumber(251) whose nibble-packed group byte (func_8AF01654) has arg1
// in either nibble (func_8AF1E2F0). Other than for groups 13 and 15, the
// species must also pass func_80064474(species, 128), which returns 0 only for
// genderless species. Group 16, also used when arg1 is 0, selects species whose
// group byte is 0. The two nibbles look like Gen 2's two egg groups; that
// reading is not confirmed against decoded data.
//@src/fragments/44/fragment44_1EE290.c
void func_8AF1E32C(s16 *arg0, u8 arg1) {
    s32 i;
    u8 species;
    u8 groups;

    if (arg1 == 0) {
        arg1 = 16;
    }
    for (i = 0; i < 251; i++) {
        species = Pokemon_GetSpeciesByJohtoDexNumber(i + 1);
        groups = func_8AF01654(species);
        switch (arg1) {
            case 13:
            case 15:
                if (func_8AF1E2F0(groups, arg1) != 0) {
                    *arg0++ = species;
                }
                break;
            case 16:
                if (groups == 0) {
                    *arg0++ = species;
                }
                break;
            default:
                if (func_80064474(species, 128) != 0 && func_8AF1E2F0(groups, arg1) != 0) {
                    *arg0++ = species;
                }
                break;
        }
    }
    *arg0 = -1;
}

extern F44ListObject D_8AF38208;
void func_8AF1E45C(void) {
    *D_8AF27940 = D_8AF38208;
    D_8AF3779C = D_8AF38206;
}

void func_8AF1E4B0(void) {
}

void func_8AF1E4B8(F44ListObject *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4,
                    u8 arg5, u8 arg6, u8 arg7, u8 arg8, u8 arg9, u8 arg10,
                    s32 arg11, s32 arg12, const F44ListBody *arg13) {
    arg0->unk_18 = arg1;
    arg0->x = arg2;
    arg0->y = arg3;
    arg0->unk_10 = arg4;
    arg0->colors[0] = arg5;
    arg0->colors[1] = arg6;
    arg0->colors[2] = arg7;
    arg0->colors[3] = arg8;
    arg0->colors[4] = arg9;
    arg0->colors[5] = arg10;
    arg0->kind = arg11;
    arg0->unk_14 = -1;
    arg0->unk_1C = arg12;
    arg0->body = *arg13;
}

/* mkdraft:func_8AF1E54C begin */
// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AC06E98 is declared in fragment43.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: UiNode_SetCallback is declared in 4EE50.h */ // PORT: void * where the definition takes a pointer
// PORT: func_8AC03C28 is declared in fragment43.h
// PORT: func_8AC02C80 is declared in fragment43.h
/* PORT: func_8AC05ED4 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
// Returns 1 on success. The return type also decides the register of the last
// reload: declaring it void selects v0 instead of v1. //@{src/4CC20.c}
extern s32 func_8004C594(s32, s32);
// PORT: func_8AC0651C is declared in fragment43.h


void func_8AF1E54C(void) {
    s32 pad0;  // FAKE: two spare slots raise the frame from 0x580 to 0x588;
    s32 pad1;  // FAKE: diff score 10 without both.
    u8 *state;  // FAKE: unused; diff score 118 without it.
    s32 height;
    F44ListBody payload;
    s32 visible;
    s32 idx;
    UiNode *w1;
    UiNode *slif;
    UiNode *title;
    UiNode *page;
    u8 *sprite;  // FAKE: unused; diff score 8 without it.
    UiNode *pic0;
    UiNode *pic1;

    func_8AF00504(0x92);
    page = func_8AF003A8(0x92);
    func_8AC06E98((void *)page);
    pic0 = func_8AC06D8C(page, 0x70696330);
    pic1 = func_8AC06D8C(page, 0x70696363);
    pic0->status |= 1;
    UiNode_SetCallback(pic0, (s32 *)func_8AC03C28, (s32 *)pic1);
    w1 = func_8AC06D8C(page, 0x77695F31);
    title = func_8AC06D8C(page, 0x7469746C);
    UI_TEXT(title)->archive = 0x3B;
    slif = func_8AC06D8C(page, 0x736C6966);
    UI_TEXT(slif)->archive = 0x3B;
    UI_TEXT(slif)->entry = 0x1C;
    slif->status &= ~2;
    func_8AC02C80(page, 0x725F6C5F, 0x725F725F, D_8AF37FD8);
    func_8AC05ED4(page, 0x79613175, &D_8AF38738);
    func_8AC05ED4(page, 0x79613173, &D_8AF387B0);
    visible = w1->x;
    height = w1->y;
    _bzero(&payload, sizeof(payload));
    payload.grid.width = w1->width;
    payload.grid.height = w1->height;
    payload.grid.scroll = 0;
    payload.grid.targetScroll = 0;
    payload.grid.column = 0;
    payload.grid.cursorRow = 0;
    payload.grid.moving = 0;
    payload.grid.speed = 0xD;
    payload.grid.columnStep = 0x55;
    payload.grid.rowStep = 0x41;
    payload.grid.columns = 6;
    payload.grid.visibleRows = 3;
    payload.grid.unk_3E = 1;
    payload.grid.left = 5;
    payload.grid.top = 0;
    payload.grid.cellTop = 0x41;
    func_8AF1E4B8(D_8AF27940, 0xA, visible, height, 8, 0, 0, 0, 0x64, 0x64, 0x64, 4, 0xB, &payload);
    if (D_8AF27954 == 1) {
        func_8AF1E45C();
    }
    idx = D_8AF27944[D_8AF3779C];
    func_8004C54C(0x45, Text_GetString(0x3B, idx + 0xEB));
    UI_TEXT(title)->entry = 0xFD;
    func_8AF1E32C((s16 *)D_8AF38008, idx);
    func_8AF02DA4(D_8AF27940, D_8AF38008);
    D_8AF27940->body.grid.mode = 1;
    func_8AC0651C(&D_8AF38828, (s16)((D_8AF27940->body.grid.count - 1) / 6), 0x3C, 3, 0xA);
    func_8004C594(2, D_8AF27940->body.grid.count);
    slif->status |= 2;
}
/* mkdraft:func_8AF1E54C end */


extern void func_8AF00130(s32);
// PORT: func_8AC0686C is declared in fragment43.h
// PORT: func_8AC0619C is declared in fragment43.h
// PORT: func_8AC06220 is declared in fragment43.h
s16 func_8AF1E840(void) {
    s16 result = 0x19;
    F44ListObject *state = D_8AF27940;

    if (func_8AF0326C(state) == 0) {
        if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) {
            func_8AF00130(3);
            result = 0x17;
            D_8AF27954 = 0;
        }
    }
    func_8AC0686C(&D_8AF38828, state->body.grid.row);
    func_8AC0619C(&D_8AF38738, D_8AF2BDC6);
    func_8AC06220(&D_8AF387B0, D_8AF2BDC6);
    return result;
}

void func_8AF1E8E4(void) {
    F44ListObject *state;
    u8 *sprite;
    s32 pad[2]; // FAKE: unused stack padding; diff score 10 without it.
    s32 one = 1; // FAKE: always-true condition variable; diff score 23 without it and its if.

    state = D_8AF27940;
    func_8AC007B8(state->x, state->y, state->body.grid.width, 260);
    if (one) {
        func_8AF02F18(state);
        func_8AC00738();
    }
    if (func_8AC06800(&D_8AF38828, state->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF38738);
    }
    if (func_8AC06834(&D_8AF38828, state->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF387B0);
    }
}
