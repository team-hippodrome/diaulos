#include "global.h"
#include "fragment44.h"
#include "4AC10.h"
#include "4CC20.h"
extern F44ListObject D_8AF388C0;
void func_8AF1E980(void) {
    *D_8AF27960 = D_8AF388C0;
    D_8AF3779A = D_8AF388BA;
}
void func_8AF1E9D4(void) {
    D_8AF388C0 = *D_8AF27960;
    D_8AF388BA = D_8AF3779A;
    D_8AF27964 = 1;
}

void func_8AF1EA34(F44ListObject *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4,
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

extern MenuScrollState D_8AF39190; extern s32 D_8AF27968; void func_8AF1EAC8(void) { _bzero(&D_8AF39190, 0xE); D_8AF27968 = 0; }

extern MenuScrollState D_8AF391A0;

extern void func_8AF00130(s32);
// PORT: func_8AC0686C is declared in fragment43.h
// PORT: func_8AC0619C is declared in fragment43.h
// PORT: func_8AC06220 is declared in fragment43.h
// PORT: func_8AC063AC is declared in fragment43.h

// PORT: func_8AF00504 is declared in fragment44.h

// PORT: func_8AF003A8 is declared in fragment44.h

/* PORT: func_8AC06E98 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c

/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c

// PORT: func_8AC03C28 is declared in fragment43.h

/* PORT: UiNode_SetCallback is declared in 4EE50.h */ // PORT: void * where the definition takes a pointer



/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c

// PORT: func_8AC06400 is declared in fragment43.h

// PORT: func_8AC02C80 is declared in fragment43.h

/* PORT: func_8AC05ED4 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c

// PORT: Text_GetString is declared in port_types.h

// PORT: func_8004C54C is declared in port_types.h



// PORT: func_8AC0651C is declared in fragment43.h

extern s32 func_8004C594(s32, s32);

void func_8AF1EAF4(void) {
    s32 pad0[4]; // FAKE: preserves the original frame size.
    UiNode *page;
    s32 height;
    F44ListBody payload;
    s32 visible;
    s16 *sel;
    UiNode *w1;
    UiNode *slif;
    UiNode *title;
    UiNode *pic1;
    UiNode *pic0;
    s16 *dest;
    u16 *flags;
    s32 id;
    func_8AF00504(137);
    page = func_8AF003A8(137);
    func_8AC06E98(page);
    w1 = func_8AC06D8C(page, 0x77695F31);
    title = func_8AC06D8C(page, 0x7469746C);
    UI_TEXT(title)->archive = 59;
    slif = func_8AC06D8C(page, 0x736C6966);
    UI_TEXT(slif)->archive = 59;
    UI_TEXT(slif)->entry = 28;
    slif->status &= ~2;
    pic0 = func_8AC06D8C(page, 0x70696330);
    pic1 = func_8AC06D8C(page, 0x70696363);
    pic0->status |= 1;
    UiNode_SetCallback(pic0, func_8AC03C28, (void *)pic1);
    D_8AF39110 = (void *)func_8AC06D8C(page, 0x6162746E);
    func_8AC05E40(page, 0x6162746E, D_8AF39118);
    func_8AC06400(D_8AF39118, D_8AF39110);
    func_8AC02C80(page, 0x725F6C5F, 0x725F725F, D_8AF38EE0);
    func_8AC05ED4(page, 0x79613175, D_8AF38DF0);
    func_8AC05ED4(page, 0x79613173, D_8AF38E68);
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
    payload.grid.speed = 13;
    payload.grid.columnStep = 85;
    payload.grid.rowStep = 65;
    payload.grid.columns = 6;
    payload.grid.visibleRows = 3;
    payload.grid.unk_3E = 1;
    payload.grid.left = 5;
    payload.grid.top = 0;
    payload.grid.cellTop = 65;
    func_8AF1EA34(D_8AF27960, 10, visible, height, 8, 0, 0, 0, 100, 100, 100, 4, 11, &payload);
    if (D_8AF27964 == 1) func_8AF1E980();
    func_8004C54C(61, Text_GetString(59, D_8AF3779A + 18));
    UI_TEXT(title)->entry = 196;
    sel = func_8AF01718(D_8AF2BA90[0], D_8AF3779A);
    flags = D_8AF2BA90[8];
    dest = D_8AF38F10;
    while (1) {
        id = *sel;
        if (id == -1) break;
        if (flags[id - 1] & 0x20) *dest++ = id;
        sel++;
    }
    *dest = -1;
    func_8AF02DA4(D_8AF27960, D_8AF38F10);
    func_8AC0651C(&D_8AF39190, (s16)((D_8AF27960->body.grid.count - 1) / 6), 60, 3, 10);
    if (D_8AF27968 != 0) {
        D_8AF39190 = D_8AF391A0;
        D_8AF27968 = 0;
    }
    func_8004C594(2, D_8AF27960->body.grid.count);
    slif->status |= 2;
}
s16 func_8AF1EEA8(void) {
    s16 result;
    F44ListObject *snapshot;
    u8 *bytes; // FAKE: u8 * copy of snapshot; without it the frame shrinks and result moves.
    u8 *sub;
    u8 *cfg;
    s16 index;
    s16 value;

    result = 0x1C;
    snapshot = D_8AF27960;
    bytes = (u8 *)snapshot;
    sub = bytes + 0x28;
    cfg = bytes + 0x44;
    if (func_8AF0326C(snapshot) == 0 && snapshot->body.grid.moving == 0) {
        if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) {
            func_8AF00130(3);
            result = 0x17;
            D_8AF27964 = 0;
        } else if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x8000) {
            D_8AF391A0 = D_8AF39190;
            D_8AF27968 = 1;
            index = snapshot->body.grid.column +
                    snapshot->body.grid.columns * snapshot->body.grid.row;
            value = snapshot->body.grid.items[index];
            if (index < snapshot->body.grid.count) {
                func_8AF00130(0xC2);
                snapshot->body.grid.selected = value;
                D_8AF2D302 = value;
                result = 0x1D;
                D_8AF2D300 = 0x1C;
                D_8AF2D304 = 1;
                func_8AF1E9D4();
            }
        }
    }
    func_8AC0686C(&D_8AF39190, snapshot->body.grid.row);
    func_8AC0619C((void *)D_8AF38DF0, (u16)D_8AF2BDC4 /* PORT: low half of the BE word */);
    func_8AC06220((void *)D_8AF38E68, (u16)D_8AF2BDC4 /* PORT: low half of the BE word */);
    func_8AC063AC((void *)D_8AF39118, (u16)D_8AF2BDC4 /* PORT: low half of the BE word */);
    return result;
}
// PORT: func_8AC007B8 is declared in fragment43.h
// PORT: func_8AC00738 is declared in fragment43.h
// PORT: func_8AC05F00 is declared in fragment43.h
// PORT: func_8AC0665C is declared in fragment43.h
// PORT: func_8AC0672C is declared in fragment43.h

// Same code as func_8AF1E1F4 in fragment44_20BDB0.c, for this file's snapshot D_8AF27960,
// list D_8AF39190 and strings D_8AF38DF0/D_8AF38E68.
//@src/fragments/44/fragment44_20BDB0.c
void func_8AF1F038(void) {
    F44ListObject *snapshot;
    u8 *bytes; // FAKE: a u8 * copy of snapshot; diff score 24 without it.
    u8 *sub;
    s32 x;
    s32 y;

    snapshot = D_8AF27960;
    bytes = (u8 *)snapshot;
    sub = bytes + 0x28;
    x = snapshot->body.grid.column * snapshot->body.grid.columnStep + snapshot->body.grid.left + snapshot->x - 4;
    y = snapshot->body.grid.cursorRow * snapshot->body.grid.rowStep + snapshot->body.grid.top + snapshot->y - 2;
    func_8AC007B8(snapshot->x, snapshot->y, snapshot->body.grid.width, 260);
    func_8AF02F18(snapshot);
    Ui_DrawGoldCorners(x, y, 88, 68);
    func_8AC00738();
    if (func_8AC0665C((s16 *)&D_8AF39190, snapshot->body.grid.row) != 0) {
        func_8AC05F00(D_8AF38DF0);
    }
    if (func_8AC0672C(&D_8AF39190, snapshot->body.grid.row) != 0) {
        func_8AC05F00(D_8AF38E68);
    }
}
