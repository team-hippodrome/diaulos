#include "global.h"
#include "fragment44.h"
#include "4CC20.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void Ui_DrawGoldCorners(s32, s32, s32, s32);
// PORT: func_8AC007B8 is declared in fragment43.h
// PORT: func_8AC05F00 is declared in fragment43.h
extern F44ListObject D_8AF37868;

void func_8AF1DB40(void) {
    *D_8AF27930 = D_8AF37868;
    D_8AF37798 = D_8AF37860;
    D_8AF2C9E2 = D_8AF37862;
}


void func_8AF1DBA4(void) {
    D_8AF37868 = *D_8AF27930;
    D_8AF37860 = D_8AF37798;
    D_8AF37862 = D_8AF2C9E2;
    D_8AF27934 = 1;
}


void func_8AF1DC14(F44ListObject *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4,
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


extern MenuScrollState D_8AF37F38; extern s32 D_8AF27938; void func_8AF1DCA8(void) { _bzero(&D_8AF37F38, 0xE); D_8AF27938 = 0; }

// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AC06D8C is declared in fragment43.h
// PORT: UiNode_SetCallback is declared in 4EE50.h
// PORT: func_8AC03C28 is declared in fragment43.h
// PORT: func_8AC05E40 is declared in fragment43.h
// PORT: func_8AC05ED4 is declared in fragment43.h
// PORT: func_8AC02C80 is declared in fragment43.h
// PORT: func_8AC06400 is declared in fragment43.h
// PORT: func_8AC0651C is declared in fragment43.h
extern MenuScrollState D_8AF37F48;
// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
extern s32 func_8004C594(s32, s32);
void func_8AF1DCD4(void) {
    s32 pad0[3]; // FAKE
    s32 h;
    F44ListBody buf;
    s32 pad2; // FAKE
    s32 w;
    UiNode *n1;
    UiNode *n3;
    UiNode *n2;
    UiNode *n0;
    UiNode *root;
    void *res; // PORT: a pointer (was 32-bit)

    func_8AF00504(0x89);
    root = func_8AF003A8(0x89);
    n0 = func_8AC06D8C(root, 0x70696330);
    n1 = func_8AC06D8C(root, 0x70696363);
    n0->status |= 1;
    UiNode_SetCallback(n0, func_8AC03C28, n1);
    n1 = func_8AC06D8C(root, 0x77695F31);
    n2 = func_8AC06D8C(root, 0x7469746C);
    UI_TEXT(n2)->archive = 0x3B;
    n3 = func_8AC06D8C(root, 0x736C6966);
    UI_TEXT(n3)->archive = 0x3B;
    UI_TEXT(n3)->entry = 0x1C;
    n3->status &= ~2;
    D_8AF37E88 = func_8AC06D8C(root, 0x6162746E);
    func_8AC05E40(root, 0x6162746E, D_8AF37E90);
    func_8AC06400(D_8AF37E90, D_8AF37E88);
    func_8AC02C80(root, 0x725F6C5F, 0x725F725F, D_8AF37F08);
    func_8AC05ED4(root, 0x79613175, D_8AF37D98);
    func_8AC05ED4(root, 0x79613173, D_8AF37E10);
    w = n1->x;
    h = n1->y;
    _bzero(&buf, sizeof(buf));
    buf.grid.width = n1->width;
    buf.grid.height = n1->height;
    buf.grid.speed = 0xD;
    buf.grid.columnStep = 0x55;
    buf.grid.rowStep = 0x41;
    buf.grid.columns = 6;
    buf.grid.visibleRows = 3;
    buf.grid.scroll = 0;
    buf.grid.targetScroll = 0;
    buf.grid.column = 0;
    buf.grid.cursorRow = 0;
    buf.grid.moving = 0;
    buf.grid.unk_3E = 1;
    buf.grid.left = 5;
    buf.grid.top = 0;
    buf.grid.cellTop = 0x41;
    func_8AF1DC14(D_8AF27930, 0xA, w, h, 8, 0, 0, 0, 0x64, 0x64, 0x64, 4, 0xB, &buf);
    if (D_8AF27934 == 1) {
        func_8AF1DB40();
    }
    res = Text_GetString(0x3B, D_8AF37798 + 0x12);
    func_8004C54C(0x3D, res);
    UI_TEXT(n2)->entry = 0xC4;
    res = func_8AF01718(D_8AF2BA90[0], D_8AF37798);
    func_8AF02DA4(D_8AF27930, res);
    func_8AC0651C(&D_8AF37F38, (s16)((D_8AF27930->body.grid.count - 1) / 6), 0x3C, 3, 0xA);
    if (D_8AF27938 != 0) {
        D_8AF37F38 = D_8AF37F48;
        D_8AF27938 = 0;
    }
    func_8004C594(2, D_8AF27930->body.grid.count);
    n3->status |= 2;
}






extern void func_8AF00130(s32);


// PORT: func_8AC0686C is declared in fragment43.h

// PORT: func_8AC0619C is declared in fragment43.h

// PORT: func_8AC06220 is declared in fragment43.h

// PORT: func_8AC063AC is declared in fragment43.h

s16 func_8AF1E034(void) {
    s16 result;
    F44ListObject *snapshot;
    u8 *sub;
    u8 *cfg;
    unsigned long buttons;
    s16 state;
    s16 value;
    u8 code;
    result = 24;
    snapshot = D_8AF27930;
    sub = (u8 *)snapshot + 40;
    cfg = (u8 *)snapshot + 68; // port_lint: ok n64_offset (never read)
    if (func_8AF0326C(snapshot) == 0 && (state = snapshot->body.grid.moving) == 0) {
        {
            buttons = *(u16 *)((u8 *)D_8AF263C0 + 8);
            buttons ^= 0;
            if (buttons & 0x4000) {
                func_8AF00130(3);
                result = 23;
                D_8AF27934 = 0;
            } else if (state == 0 && (buttons & 0x8000)) {
                D_8AF37F48 = D_8AF37F38;
                D_8AF27938 = 1;
                state = (s16)(snapshot->body.grid.column + snapshot->body.grid.columns * snapshot->body.grid.row);
                value = snapshot->body.grid.items[state];
                if (state < snapshot->body.grid.count) {
                    code = func_8AF01654(value);
                    snapshot->body.grid.selected = value;
                    D_8AF2D302 = value;
                    func_8AF1DBA4();
                    D_8AF37798 = value;
                    if ((code & 0xF) == ((code & 0xF0) >> 4)) result = 26;
                    else result = 27;
                    func_8AF00130(194);
                }
            }
        }
    }
    func_8AC0686C(&D_8AF37F38, snapshot->body.grid.row);
    func_8AC0619C(D_8AF37D98, D_8AF2BDC6);
    func_8AC06220(D_8AF37E10, D_8AF2BDC6);
    func_8AC063AC(D_8AF37E90, D_8AF2BDC6);
    return result;
}

// PORT: func_8AC00738 is declared in fragment43.h
// PORT: func_8AC0665C is declared in fragment43.h
// PORT: func_8AC0672C is declared in fragment43.h
void func_8AF1E1F4(void) {
    F44ListObject *snapshot;
    u8 *bytes; // FAKE: a u8 * copy of snapshot; diff score 24 without it.
    u8 *sub;
    s32 x;
    s32 y;

    snapshot = D_8AF27930;
    bytes = (u8 *)snapshot;
    sub = bytes + 0x28;
    x = snapshot->body.grid.column * snapshot->body.grid.columnStep + snapshot->body.grid.left + snapshot->x - 4;
    y = snapshot->body.grid.cursorRow * snapshot->body.grid.rowStep + snapshot->body.grid.top + snapshot->y - 2;
    func_8AC007B8(snapshot->x, snapshot->y, snapshot->body.grid.width, 260);
    func_8AF02F18(snapshot);
    Ui_DrawGoldCorners(x, y, 88, 68);
    func_8AC00738();
    if (func_8AC0665C((s16 *)&D_8AF37F38, snapshot->body.grid.row) != 0) {
        func_8AC05F00(D_8AF37D98);
    }
    if (func_8AC0672C(&D_8AF37F38, snapshot->body.grid.row) != 0) {
        func_8AC05F00(D_8AF37E10);
    }
}
