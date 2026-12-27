#include "global.h"
#include "fragment44.h"
#include "4F800.h"
#include "4C2E0.h"
#include "4CC20.h"
extern void _bzero(void *, s32);


/* mkdraft:func_8AF20950 begin */
// PORT: func_8AC007B8 is declared in fragment43.h
// PORT: func_8AC00738 is declared in fragment43.h

s32 func_8AF20950(s32 arg0, UiNode *arg1) {
    struct { s32 pad[2]; s16 angles[2]; } scratch;
    F44ListObject *ptr;
    s16 x;
    s16 y;
    s16 z;
    s16 w;

    ptr = arg1->userData;
    if ((arg0 != 0) && (arg0 == 1)) {
        UiTree_GetDrawOrigin(scratch.angles);
        x = arg1->x + scratch.angles[0];
        y = arg1->y + scratch.angles[1];
        z = arg1->width;
        w = arg1->height;
        ptr->x = x;
        ptr->y = y;
        func_8AC007B8(x, y, z, w);
        func_8AF02F18(ptr);
        func_8AC00738();
    }
    return 0;
}
/* mkdraft:func_8AF20950 end */


void func_8AF209E4(F44ListObject *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4,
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


void func_8AF20A78(UiNode *arg0, F44ListObject *destination) {
    F44ListBody packet;
    UiNode *node;
    F44ListBody *settings;
    s32 x;
    s32 y;

    node = arg0;
    settings = &packet;
    x = node->x;
    y = node->y;
    _bzero(settings, sizeof(packet));
    settings->grid.width = node->width;
    settings->grid.height = node->height;
    settings->grid.speed = 13;
    settings->grid.columnStep = 85;
    settings->grid.rowStep = 65;
    settings->grid.columns = 6;
    settings->grid.visibleRows = 3;
    settings->grid.scroll = 0;
    settings->grid.targetScroll = 0;
    settings->grid.column = 0;
    settings->grid.cursorRow = 0;
    settings->grid.moving = 0;
    settings->grid.unk_3E = 1;
    settings->grid.left = 5;
    settings->grid.top = 0;
    settings->grid.cellTop = 65;
    func_8AF209E4(destination, 10, x, y, 8, 0, 0, 0, 100, 100, 100, 4, 11, settings);
}

/* mkdraft:func_8AF20B7C begin */
// PORT: D_8AF39840 is declared in fragment44.h
// PORT: D_8AF398B8 is declared in fragment44.h

extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
// PORT: func_8004C54C is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
// PORT: UiNode_SetCallback is declared in 4EE50.h
// PORT: func_8AC02C80 is declared in fragment43.h
/* PORT: func_8AC05ED4 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC0651C is declared in fragment43.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC06E98 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AF00504 is declared in fragment44.h
// PORT: Fragment44_InitializeScrollList is declared in fragment44.h
extern void func_8AF1E32C(s16 *, u8);


void func_8AF20B7C(void) {
    UiNode *page;
    s32 pad[326]; /* FAKE: unused; forces the 0x550-byte frame (score 7834 without) */
    UiNode *node;
    u8 *state;
    u8 dead; /* FAKE: unused; packs grp into 0x2A instead of 0x2B (score 2 without) */
    u8 grp;

    Species_GetName(D_8AF37798);
    func_8AF00504(139);
    page = func_8AF003A8(139);
    func_8AC06E98(page);
    D_8AF39940 = func_8AC06D8C(page, 0x77695F31);
    UiNode_SetCallback(D_8AF39940, func_8AF20950, D_8AF279A0);
    func_8AC02C80(page, 0x725F6C5F, 0x725F725F, &D_8AF39948);
    func_8AC05ED4(page, 0x79613175, &D_8AF39840);
    func_8AC05ED4(page, 0x79613173, &D_8AF398B8);
    func_8AF20A78(D_8AF39940, D_8AF279A0);
    grp = func_8AF01654(D_8AF37799) & 0xF;
    if (grp == 0) {
        grp = 0x10;
    }
    func_8AF1E32C(&D_8AF39640, grp);
    func_8004C54C(68, Text_GetString(59, grp + 235));
    node = func_8AC06D8C(page, 0x736C6966);
    UI_TEXT(node)->archive = 59;
    node->status = node->status & 0xFFFD;
    switch (grp) {
    default:
        UI_TEXT(node)->entry = 260;
        break;
    case 16:
        UI_TEXT(node)->entry = 256;
        break;
    case 15:
        UI_TEXT(node)->entry = 0xFF;
        break;
    case 13:
        UI_TEXT(node)->entry = 276;
        break;
    }
    func_8004C54C(25, Species_GetName(D_8AF37798));
    Fragment44_InitializeScrollList(D_8AF279A0, &D_8AF39640, &D_8AF2BE28, 0x494C5331);
    D_8AF279A0->body.grid.mode = 1;
    func_8AC0651C(&D_8AF39930, (D_8AF279A0->body.grid.count - 1) / 6, 60, 3, 10);
    /* FAKE: single-trip loop; makes IDO allocate the final node reload to v0 (score 15 without) */
    do {
        node->status = node->status | 2;
    } while (0);
}
/* mkdraft:func_8AF20B7C end */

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

/* PORT: func_8AC0619C is declared in fragment43.h */              /* extern */
/* PORT: func_8AC06220 is declared in fragment43.h */              /* extern */
/* PORT: func_8AC0686C is declared in fragment43.h */              /* extern */
M2C_UNK func_8AF00130(M2C_UNK);                     /* extern */

// PORT: D_8AF39840 is declared in fragment44.h
// PORT: D_8AF398B8 is declared in fragment44.h

s16 func_8AF20DB0(void) {
    s16 sp1E;
    F44ListObject *sp18;

    sp1E = 0x1A;
    sp18 = D_8AF279A0;
    if ((func_8AF0326C(D_8AF279A0) == 0) && (M2C_FIELD(D_8AF263C0, u16 *, 8) & 0x4000)) {
        func_8AF00130(3);
        sp1E = 0x18;
    }
    func_8AC0686C(&D_8AF39930, sp18->body.grid.row);
    func_8AC0619C(&D_8AF39840, D_8AF2BDC6);
    func_8AC06220(&D_8AF398B8, D_8AF2BDC6);
    return sp1E;
}
/* PORT: func_8AC00738 is declared in fragment43.h */                           /* extern */
/* PORT: func_8AC05F00 is declared in fragment43.h */                       /* extern */
/* PORT: func_8AC06800 is declared in fragment43.h */                  /* extern */
/* PORT: func_8AC06834 is declared in fragment43.h */                  /* extern */
// PORT: D_8AF39840 is declared in fragment44.h
// PORT: D_8AF398B8 is declared in fragment44.h

void func_8AF20E4C(void) {
    F44ListObject *sp24;

    sp24 = D_8AF279A0;
    func_8AC00738();
    if (func_8AC06800(&D_8AF39930, sp24->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF39840);
    }
    if (func_8AC06834(&D_8AF39930, sp24->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF398B8);
    }
}
