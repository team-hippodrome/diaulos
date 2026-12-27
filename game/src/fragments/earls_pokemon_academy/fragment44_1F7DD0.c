#include "global.h"
#include "fragment44.h"
#include "4AC10.h"


extern F44ListObject D_8AF2CC38;

void func_8AF09B60(void) {
    *D_8AF26930 = D_8AF2CC38;
    D_8AF2C9E0 = D_8AF2CC34;
    D_8AF2C9E2 = D_8AF2CC36;
}


void func_8AF09BC4(void) {
    D_8AF2CC38 = *D_8AF26930;
    D_8AF2CC34 = D_8AF2C9E0;
    D_8AF2CC36 = D_8AF2C9E2;
    D_8AF26934 = 1;
}

void func_8AF09C34(F44ListObject *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4,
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

// 14-byte snapshot header. Copying it as one object is what makes IDO expand the
// assignment into the retail word reads at 0, 8, 4 and the halfword read at 0xC,
// instead of the lwl/lwr pairs a pointer cast produces.
extern MenuScrollState D_8AF2D258; extern s32 D_8AF26938; void func_8AF09CC8(void) { _bzero(&D_8AF2D258, 0xE); D_8AF26938 = 0; }

// PORT: func_8004C54C is declared in port_types.h
s32 func_8004C594(s32, s32);
// PORT: Text_GetString is declared in port_types.h
// PORT: func_8AC02C80 is declared in fragment43.h
/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC05ED4 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC06400 is declared in fragment43.h
// PORT: func_8AC0651C is declared in fragment43.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC06E98 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AF00504 is declared in fragment44.h
extern MenuScrollState D_8AF2D2E8;


void func_8AF09CF4(void) {
    UiNode *page;
    s16 *sel;
    s32 arg2;
    s32 arg3;
    F44ListBody config;
    u8 *dst; // FAKE: never read; reserves the 0x54 stack slot. Diff score 36 without it.
    UiNode *node_wi;
    UiNode *btn;
    UiNode *title;

    func_8AF00504(0x89);
    page = func_8AF003A8(0x89);
    func_8AC06E98(page);
    node_wi = func_8AC06D8C(page, 0x77695F31);
    title = func_8AC06D8C(page, 0x7469746C);
    UI_TEXT(title)->archive = 0x3B;
    btn = func_8AC06D8C(page, 0x736C6966);
    UI_TEXT(btn)->archive = 0x3B;
    UI_TEXT(btn)->entry = 0x1C;
    btn->status &= 0xFFFD;
    func_8AC02C80(page, 0x725F6C5F, 0x725F725F, &D_8AF2CC08);
    D_8AF2D268 = func_8AC06D8C(page, 0x6162746E);
    func_8AC05E40(page, 0x6162746E, &D_8AF2D270);
    func_8AC06400(&D_8AF2D270, D_8AF2D268);
    func_8AC05ED4(page, 0x79613175, D_8AF2D168);
    func_8AC05ED4(page, 0x79613173, D_8AF2D1E0);
    arg2 = node_wi->x;
    arg3 = node_wi->y;
    _bzero(&config, sizeof(config));
    config.grid.width = node_wi->width;
    config.grid.height = node_wi->height;
    config.grid.speed = 0xD;
    config.grid.columnStep = 0x55;
    config.grid.rowStep = 0x41;
    config.grid.columns = 6;
    config.grid.visibleRows = 3;
    config.grid.scroll = 0;
    config.grid.targetScroll = 0;
    config.grid.column = 0;
    config.grid.cursorRow = 0;
    config.grid.moving = 0;
    config.grid.unk_3E = 1;
    config.grid.left = 5;
    config.grid.top = 0;
    config.grid.cellTop = 0x41;
    func_8AF09C34(D_8AF26930, 0xA, arg2, arg3, 8, 0, 0, 0, 0x64, 0x64, 0x64,
                  4, 0xB, &config);
    if (D_8AF26934 == 1) {
        func_8AF09B60();
    }
    switch (D_8AF2CB80) {
    case 0:
        func_8004C54C(0x3D, Text_GetString(0x3B, D_8AF2C9E0 + 0x12));
        UI_TEXT(title)->entry = 0xC4;
        sel = func_8AF01718(D_8AF2BA90[0], D_8AF2C9E0);
        break;
    case 1:
        func_8004C54C(0x3D, Text_GetString(0xC, D_8AF263C4[D_8AF2C9E2]));
        UI_TEXT(title)->entry = 0xC3;
        sel = func_8AF01718(D_8AF2BAD0, D_8AF2C9E2);
        break;
    default:
        UI_TEXT(title)->entry = 0xC4;
        sel = func_8AF01718(D_8AF2BA90[0], D_8AF2C9E0);
        break;
    }
    func_8AF02DA4(D_8AF26930, sel);
    func_8AC0651C((u8 *)&D_8AF2D258, (s16)((D_8AF26930->body.grid.count - 1) / 6), 0x3C, 3, 0xA);
    if (D_8AF26938 != 0) {
        D_8AF2D258 = D_8AF2D2E8;
        D_8AF26938 = 0;
    }
    func_8004C594(2, D_8AF26930->body.grid.count);
    btn->status |= 2;
}


// PORT: func_8AC0619C is declared in fragment43.h
// PORT: func_8AC06220 is declared in fragment43.h
// PORT: func_8AC063AC is declared in fragment43.h
// PORT: func_8AC0686C is declared in fragment43.h
extern void func_8AF00130(s32 code);


s16 func_8AF0A0B4(void) {
    s16 result;
    F44ListObject *snapshot;
    u8 *bytes; // FAKE: u8 * copy of snapshot; without it the frame shrinks to 0x38 and result moves to 0x36 (diff 813).
    u8 *sub;
    u8 *cfg;
    s16 index;
    s16 value;

    result = 9;
    snapshot = D_8AF26930;
    bytes = (u8 *)snapshot;
    sub = bytes + 0x28;
    cfg = bytes + 0x44;
    if (func_8AF0326C(snapshot) == 0 && snapshot->body.grid.moving == 0) {
        if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) {
            func_8AF00130(3);
            result = 8;
            D_8AF26934 = 0;
        } else if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x8000) {
            D_8AF2D2E8 = D_8AF2D258;
            D_8AF26938 = 1;
            index = snapshot->body.grid.column +
                    snapshot->body.grid.columns * snapshot->body.grid.row;
            value = snapshot->body.grid.items[index];
            if (index < snapshot->body.grid.count) {
                func_8AF00130(0xC2);
                snapshot->body.grid.selected = value;
                D_8AF2D302 = value;
                result = 10;
                D_8AF2D300 = 9;
                D_8AF2D304 = 1;
                func_8AF09BC4();
            }
        }
    }
    func_8AC0686C(&D_8AF2D258, snapshot->body.grid.row);
    func_8AC0619C((void *)D_8AF2D168, (u16)D_8AF2BDC4 /* PORT: low half of the BE word */);
    func_8AC06220((void *)D_8AF2D1E0, (u16)D_8AF2BDC4 /* PORT: low half of the BE word */);
    func_8AC063AC((void *)&D_8AF2D270, (u16)D_8AF2BDC4 /* PORT: low half of the BE word */);
    return result;
}

// PORT: func_8AC007B8 is declared in fragment43.h
// PORT: func_8AC00738 is declared in fragment43.h
// PORT: func_8AC05F00 is declared in fragment43.h
// PORT: func_8AC0665C is declared in fragment43.h
// PORT: func_8AC0672C is declared in fragment43.h

// Same code as func_8AF1E1F4 in fragment44_20BDB0.c, for this file's snapshot D_8AF26930,
// list D_8AF2D258 and strings D_8AF2D168/D_8AF2D1E0.
//@src/fragments/44/fragment44_20BDB0.c
void func_8AF0A244(void) {
    F44ListObject *snapshot;
    u8 *bytes; // FAKE: a u8 * copy of snapshot; diff score 24 without it.
    u8 *sub;
    s32 x;
    s32 y;

    snapshot = D_8AF26930;
    bytes = (u8 *)snapshot;
    sub = bytes + 0x28;
    x = snapshot->body.grid.column * snapshot->body.grid.columnStep + snapshot->body.grid.left + snapshot->x - 4;
    y = snapshot->body.grid.cursorRow * snapshot->body.grid.rowStep + snapshot->body.grid.top + snapshot->y - 2;
    func_8AC007B8(snapshot->x, snapshot->y, snapshot->body.grid.width, 260);
    func_8AF02F18(snapshot);
    Ui_DrawGoldCorners(x, y, 88, 68);
    func_8AC00738();
    if (func_8AC0665C((s16 *)&D_8AF2D258, snapshot->body.grid.row) != 0) {
        func_8AC05F00(D_8AF2D168);
    }
    if (func_8AC0672C(&D_8AF2D258, snapshot->body.grid.row) != 0) {
        func_8AC05F00(D_8AF2D1E0);
    }
}
