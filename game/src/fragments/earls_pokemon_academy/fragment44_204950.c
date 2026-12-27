#include "global.h"
#include "fragment44.h"
#include "4CC20.h"
#include "638E0.h"
#include "641E0.h"
extern void _bzero(s32 *, s32);
extern void _bzero(s32 *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void Font_Printf(s32, s32, const char*, ...);
void Font_SetActive(s32, s32);
void Font_SetEnvColor(s32, s32, s32, s32);
void Font_ResetDrawState(void);
void Font_EndDraw(void);
void* Species_GetName(s32);
s32 func_8004C4B0(s32);
// PORT: func_8AC00738 is declared in fragment43.h
// PORT: func_8AC007B8 is declared in fragment43.h
// PORT: func_8AC05F00 is declared in fragment43.h
// PORT: func_8AC0665C is declared in fragment43.h
// PORT: func_8AC0672C is declared in fragment43.h



void func_8AF166E0(F44ListObject *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4,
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

// Lists in D_8AF33DC0, terminated by -1, every species from Pokemon_GetSpeciesByJohtoDexNumber(1)
// through Pokemon_GetSpeciesByJohtoDexNumber(251) whose first or second type (Pokemon_GetType1,
// Pokemon_GetType2) maps through func_8AF01530 to arg0; D_8AF340BC counts them.
//@src/641E0.c
void func_8AF16774(u8 arg0) {
    s16 *entry = D_8AF33DC0;
    s32 i;
    s16 species;
    u8 type1;
    u8 type2;

    D_8AF340BC = 0;
    for (i = 1; i < 252; i++) {
        species = Pokemon_GetSpeciesByJohtoDexNumber(i);
        type1 = func_8AF01530(Pokemon_GetType1(species));
        type2 = func_8AF01530(Pokemon_GetType2(species));
        if (type1 == arg0 || type2 == arg0) {
            Species_GetName(species);
            *entry = species;
            entry++;
            D_8AF340BC++;
        }
    }
    *entry = -1;
    D_8AF341BE = arg0;
    D_8AF341BF = arg0;
}

void func_8AF16878(u8 arg0, u8 arg1) {
    s16 *entry = D_8AF33DC0;
    s32 i;
    s16 species;
    u8 type1;
    u8 type2;

    D_8AF340BC = 0;
    for (i = 1; i < 252; i++) {
        species = Pokemon_GetSpeciesByJohtoDexNumber(i);
        type1 = func_8AF01530(Pokemon_GetType1(species));
        type2 = func_8AF01530(Pokemon_GetType2(species));
        if (((type1 == arg0) && (type2 == arg1)) ||
            ((type1 == arg1) && (type2 == arg0))) {
            Species_GetName(species);
            *entry = species;
            entry++;
            D_8AF340BC++;
        }
    }
    *entry = -1;
    D_8AF341BE = arg0;
    D_8AF341BF = arg1;
}

// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AC06E98 is declared in fragment43.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC05ED4 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC02C80 is declared in fragment43.h
// PORT: func_8AC0651C is declared in fragment43.h
// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
extern void func_8004C594(s32, s32);



void func_8AF169A4(void) {
    UiNode *page;
    void *name;
    s32 b;
    UiNode *wi1;
    u8 *sprite;
    s32 a;
    F44ListBody conf;

    if (D_8AF341BE != D_8AF341BF) {
        func_8AF00504(0x92);
        page = func_8AF003A8(0x92);
    } else {
        func_8AF00504(0x89);
        page = func_8AF003A8(0x89);
    }
    func_8AC06E98((void *)page);
    wi1 = (void *)func_8AC06D8C(page, 0x77695F31);
    D_8AF340B4 = (void *)func_8AC06D8C(page, 0x7469746C);
    UI_TEXT(D_8AF340B4)->archive = 0x3B;
    UI_TEXT(D_8AF340B4)->entry = 0xC3;
    if (D_8AF341BE != D_8AF341BF) {
        name = Text_GetString(0xC, D_8AF263C4[D_8AF341BE]);
        sprintf((char *)&D_8AF27150[1] /* PORT: the next list object is scratch text */, D_8AF298E0, name,
                Text_GetString(0xC, D_8AF263C4[D_8AF341BF]));
    } else {
        sprintf((char *)&D_8AF27150[1] /* PORT: the next list object is scratch text */, D_8AF298E8,
                Text_GetString(0xC, D_8AF263C4[D_8AF341BE]));
    }
    func_8004C54C(0x3D, &D_8AF27150[1]);
    D_8AF340B8 = (void *)func_8AC06D8C(page, 0x736C6966);
    UI_TEXT(D_8AF340B8)->archive = 0x3B;
    UI_TEXT(D_8AF340B8)->entry = 0x1C;
    func_8004C594(2, D_8AF340BC);
    func_8AC05ED4(page, 0x79613175, &D_8AF340C0);
    func_8AC05ED4(page, 0x79613173, &D_8AF34138);
    func_8AC02C80(page, 0x725F6C5F, 0x725F725F, D_8AF341C0);
    if (D_8AF341BE == D_8AF341BF) {
        D_8AF341EC = (void *)func_8AC06D8C(page, 0x6162746E);
        D_8AF341EC->status &= ~1;
    }
    b = wi1->x;
    a = wi1->y;
    _bzero(&conf, sizeof(conf));
    conf.grid.width = wi1->width;
    conf.grid.height = wi1->height;
    conf.grid.scroll = 0;
    conf.grid.targetScroll = 0;
    conf.grid.column = 0;
    conf.grid.cursorRow = 0;
    conf.grid.moving = 0;
    conf.grid.speed = 0xD;
    conf.grid.columnStep = 0x55;
    conf.grid.rowStep = 0x41;
    conf.grid.columns = 6;
    conf.grid.visibleRows = 3;
    conf.grid.unk_3E = 1;
    conf.grid.left = 5;
    conf.grid.top = 0;
    conf.grid.cellTop = 0x41;
    func_8AF166E0(D_8AF27150, 0xA, b, a, 8, 0, 0, 0, 0x64, 0x64, 0x64, 4, 0xB, &conf);
    func_8AF02DA4(D_8AF27150, D_8AF33DC0);
    D_8AF27150->body.grid.mode = 1;
    func_8AC0651C(&D_8AF341B0, (D_8AF27150->body.grid.count - 1) / 6, 0x3C, 3, 0xA);
}


extern void func_8AF00130(s32);
// PORT: func_8AC0686C is declared in fragment43.h
// PORT: func_8AC0619C is declared in fragment43.h
// PORT: func_8AC06220 is declared in fragment43.h
s16 func_8AF16D2C(void) {
    s16 result = 0x11;
    F44ListObject *state = D_8AF27150;
    if (func_8AF0326C(state) == 0) {
        if ((*(u16 *)((u8 *)D_8AF263C0 + 8)) & 0x4000) {
            func_8AF00130(3);
            result = 0x10;
        }
    }
    func_8AC0686C(&D_8AF341B0, state->body.grid.row);
    func_8AC0619C(&D_8AF340C0, D_8AF2BDC6);
    func_8AC06220(&D_8AF34138, D_8AF2BDC6);
    return result;
}

void func_8AF16DC8(void) {
    F44ListObject *state;
    u8 *sprite;
    s32 one = 1; // FAKE: always-true condition variable; diff score 23 without it and its if.

    state = D_8AF27150;
    func_8AC007B8(state->x, state->y, state->body.grid.width, 260);
    if (one) {
        func_8AF02F18(state);
        func_8AC00738();
    }
    if (func_8AC0665C(&D_8AF341B0, state->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF340C0);
    }
    if (func_8AC0672C(&D_8AF341B0, state->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF34138);
    }
}

/* mkdraft:func_8AF16E60 begin */

void func_8AF16E60(void) {
    s16 *source;
    s16 index;
    s16 value;
    s16 sentinel;

    source = D_8AF2BA90[1];
    index = 0;
    sentinel = -1;
    for (;;) {
        value = *source;
        if (sentinel != value) {
            *((u8 *)&D_8AF34C38 + index) = value;
            index++;
            index = (s16) index;
            if (index >= 250) {
                break;
            }
        }
        source++;
    }
}
/* mkdraft:func_8AF16E60 end */

s32 func_8AF16EB0(u8 arg0) {
    u16 *entry;
    u16 value;
    s32 result;
    entry = D_8AF2BA90[5];
    entry += arg0;
    value = *--entry;
    result = 0;
    if (value & 1) {
        return 1;
    }
    return result;
}

/* mkdraft:func_8AF16EF0 begin */
// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h


void func_8AF16EF0(s16 arg0) {
    u8 *destination;
    s32 index;
    s16 count;
    s16 category;
    s16 mapped;
    s16 id;
    s16 pad;

    category = (s16)arg0;
    sprintf(D_8AF345F0, D_8AF29910, Text_GetString(0xC, D_8AF263C4[category]));
    func_8AF16E60();
    _bzero((s32 *)D_8AF34818, 0x2EE);
    count = 0;
    destination = (u8 *)D_8AF34818;
    for (index = 0; index < 250; index++) {
        id = D_8AF34C38[index];
        mapped = func_8AF01530(Move_GetType(id));
        if (id == 0xA5) {
            continue;
        }
        if (mapped != category) {
            continue;
        }
        if (func_8AF16EB0(id) != 0) {
            continue;
        }
        // FAKE: decomp slop, empty body. It compiles to nothing, but naming `id`
        // here makes the allocator put the strength-reduced source pointer in $s3
        // and the copy of `id` stored as the first output byte in $s4.
        if (id == 0xA5) {
        }
        destination[0] = id;
        destination[1] = mapped;
        destination[2] = 0;
        destination += 3;
        count++;
    }
    pad = 4 - count % 4;
    if (pad < 4) {
        pad += 4;
    }
    for (index = 0; index < pad; index++) {
        destination[0] = 0xFF;
        destination[1] = 0;
        destination[2] = 0;
        destination += 3;
    }
    destination[0] = 0xFE;
    destination += 3;
    for (index = 0; index < 7; index++) {
        destination[0] = 0xFF;
        destination[1] = 0;
        destination[2] = 0;
        destination += 3;
    }
    D_8AF34D66 = 0;
    for (index = 0; index != 250; index++) {
        id = D_8AF34C38[index];
        mapped = func_8AF01530(Move_GetType(id));
        if (id == 0xA5) {
            continue;
        }
        if (mapped != category) {
            continue;
        }
        if (func_8AF16EB0(id) == 0) {
            continue;
        }
        // FAKE: decomp slop, empty body; see the identical device in the first loop.
        if (id == 0xA5) {
        }
        destination[0] = id;
        destination[1] = mapped;
        destination[2] = 1;
        destination += 3;
        D_8AF34D66++;
    }
    func_8004C54C(0x3E, Text_GetString(0xC, D_8AF263C4[category]));
    D_8AF34D64 = category;
}
/* mkdraft:func_8AF16EF0 end */

extern void func_8004C594(s32, s32);
void func_8AF171D8(u8 *arg0) {
    (UI_TEXT(D_8AF342E0)->archive) = 0x3B;
    (UI_TEXT(D_8AF342E0)->entry) = (s16) (D_8AF34D64 + 0xDB);
    func_8004C594(2, D_8AF34800);
}


void func_8AF1722C(void) {
    D_8AF347F4 = 0;
    D_8AF347F6 = 0;
    _bzero(&D_8AF34808, 0xE);
}

/* mkdraft:func_8AF17264 begin */
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC06E98 is declared in fragment43.h
// PORT: func_8AC02C80 is declared in fragment43.h
/* PORT: func_8AC05ED4 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC0651C is declared in fragment43.h
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AF00504 is declared in fragment44.h


void func_8AF17264(void) {
    s32 pad[3];
    s16 sp2A;
    UiNode *temp_v0_3;
    UiNode *temp_v0_4;
    UiNode *temp_v0_5;
    s32 var_a0;
    u8 *var_v1;
    UiNode *temp_v0;

    func_8AF1722C();
    func_8004C4B0(6);
    func_8004C4B0(7);
    func_8AF00504(0x74);
    temp_v0 = func_8AF003A8(0x74);
    func_8AC06E98(temp_v0);
    D_8AF34800 = 0;
    D_8AF34C32 = 0;
    var_v1 = (u8 *) D_8AF34818;
    var_a0 = 0;
loop_1:
    var_a0 += 1;
    if ((s32) var_v1[0] > 0) {
        D_8AF34C32 += 1;
        if ((var_v1[0] != 0xFF) && (var_v1[0] != 0xFE)) {
            D_8AF34800 += 1;
        }
        var_v1 += 3;
        if (var_a0 != 0xFA) {
            goto loop_1;
        }
    }
    temp_v0_3 = func_8AC06D8C(temp_v0, 0x7469746C);
    D_8AF342EC = temp_v0_3;
    UI_TEXT(D_8AF342EC)->archive = 0x3B;
    UI_TEXT(D_8AF342EC)->entry = 0xC5;
    temp_v0_4 = func_8AC06D8C(temp_v0, 0x736C6966);
    D_8AF342E4 = temp_v0_4;
    UI_TEXT(D_8AF342E4)->archive = 0x3B;
    UI_TEXT(D_8AF342E4)->entry = 0x67;
    D_8AF342E0 = func_8AC06D8C(temp_v0, 0x62756E31);
    temp_v0_5 = func_8AC06D8C(temp_v0, 0x77695F31);
    D_8AF342E8 = temp_v0_5;
    D_8AF347F0 = D_8AF342E8->x;
    D_8AF347F2 = D_8AF342E8->y;
    sp2A = (s16) ((s16) (D_8AF342E8->height) / 20);
    D_8AF347F8 = Text_GetString(0x3B, 0x3D);
    D_8AF347FC = Text_GetString(0x3B, 0x46);
    func_8AC02C80(temp_v0, 0x725F6C5F, 0x725F725F, &D_8AF34D38);
    func_8AC05ED4(temp_v0, 0x79615F75, &D_8AF341F0);
    func_8AC05ED4(temp_v0, 0x79615F73, &D_8AF34268);
    func_8AF171D8((D_8AF347F4 * 3) + &D_8AF34818[D_8AF347F6 * 4][0]);
    func_8AC0651C(&D_8AF34808, (s16) ((s32) (D_8AF34C32 - 1) / 4), 0x14, sp2A, 0xA);
}
/* mkdraft:func_8AF17264 end */

/* mkdraft:func_8AF174DC begin */
// PORT: func_8AC007FC is declared in fragment43.h
// PORT: func_8AC0660C is declared in fragment43.h
// PORT: func_8AC06630 is declared in fragment43.h

s16 func_8AF174DC(void) {
    s16 result;
    UNUSED s16 pad1;
    UNUSED s16 pad2;
    UNUSED s16 pad3;
    s16 x;
    s16 y;
    UNUSED s32 pad4;
    s32 flag;

    x = D_8AF347F4;
    y = D_8AF347F6;
    func_8AC007FC();
    result = 0x12;
    func_8AC0686C(&D_8AF34808, D_8AF347F6);
    if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) {
        func_8AF00130(3);
        result = 0x10;
    } else if (D_8AF3480C == 0) {
        flag = 0;
        if ((*(u16 *)((u8 *)D_8AF263C0 + 6) & 0x800) && (func_8AC0660C(D_8AF3480A) != 0)) {
            func_8AF00130(1);
            flag = 1;
            D_8AF347F6 = D_8AF3480A - 1;
        } else if (*(u16 *)((u8 *)D_8AF263C0 + 6) & 0x400) {
            if (func_8AC06630(D_8AF3480A + D_8AF34812, &D_8AF34808) != 0) {
                func_8AF00130(1);
                flag = 1;
                D_8AF347F6 = D_8AF3480A + D_8AF34812 + 1;
            }
        }
        if (flag != 0) {
            func_8AC0686C(&D_8AF34808, D_8AF347F6);
        }
    }
    if ((x != D_8AF347F4) || (y != D_8AF347F6)) {
        // The [][3] row scaling keeps (D_8AF347F6 * 4) and the *3 as two separate
        // multiplies; a flat `* 4 * 3` gets reassociated by cfe into IDO's canonical
        // *12 expansion, which orders the shift/subtract differently than retail.
        func_8AF171D8((D_8AF347F4 * 3) + &D_8AF34818[D_8AF347F6 * 4][0]);
    }
    func_8AC0619C(&D_8AF341F0, D_8AF2BDC6);
    func_8AC06220(&D_8AF34268, D_8AF2BDC6);
    return result;
}
/* mkdraft:func_8AF174DC end */

// PORT: func_8AC04418 is declared in fragment43.h
// PORT: func_8AC0077C is declared in fragment43.h

void func_8AF176C4(void) {
    // Function-scope static: retail reloads it with separate lui/lh and lui/sh.
    static s16 sRedrawCount = 0;
    s32 i;
    s32 j;
    u8 *entry;
    u8 *color;
    s32 pad[2]; // FAKE: frame padding
    s16 rows;
    s16 y;
    s16 right;
    s16 bottom;
    s16 x;
    s16 px;
    s16 py;
    u8 id;
    u8 alpha;
    s16 pad2; // FAKE
    s16 skip;
    s32 pad3; // FAKE

    skip = *(s16 *)(((u8 *)D_8AF342E8) + 0xE) / 16;
    rows = (D_8AF34C32 + 3) / 4 - 1;
    x = *(s16 *)(((u8 *)D_8AF342E8) + 0x8);
    y = *(s16 *)(((u8 *)D_8AF342E8) + 0xA);
    right = *(s16 *)(((u8 *)D_8AF342E8) + 0xC) + *(s16 *)(((u8 *)D_8AF342E8) + 0x8);
    bottom = *(s16 *)(((u8 *)D_8AF342E8) + 0xE) + *(s16 *)(((u8 *)D_8AF342E8) + 0xA);
    func_8AC04418(*(s16 *)(((u8 *)D_8AF342E8) + 0x8), y, right, bottom);
    func_8AC0077C(x, y, right, bottom);
    Font_ResetDrawState();
    Font_SetActive(4, 0);
    entry = D_8AF34818[0];
    for (i = 0; i < rows + 1; i++) {
        for (j = 0; j < 4; j++, entry += 3) {
            id = entry[0];
            if (id == 0) {
                i = skip;
                break;
            }
            px = *(s16 *)(((u8 *)D_8AF342E8) + 0x8) + j * 130 + 6;
            py = *(s16 *)(((u8 *)D_8AF342E8) + 0xA) + i * 20 - *(s16 *)&D_8AF34808 + 4;
            if (py > y - 20 && py < bottom + 20) {
                if (D_8AF34D66 > 0 && id == 0xFE) {
                    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
                    Font_Printf(px, py, Text_GetString(0x3B, 0xC6));
                } else if (id != 0xFF) {
                    alpha = (entry[2] == 0) ? 0xFF : 0xA0;
                    color = &D_8AC081B0[entry[1]];
                    Font_SetEnvColor(color[0], color[1], color[2], alpha);
                    Font_Printf(px, py, Text_GetString(6, id - 1));
                }
            }
        }
    }
    Font_EndDraw();
    func_8AC00738();
    if (func_8AC0665C(&D_8AF34808, D_8AF347F6) != 0) {
        func_8AC05F00(&D_8AF341F0);
    }
    if (func_8AC0672C(&D_8AF34808, D_8AF347F6) != 0) {
        func_8AC05F00(&D_8AF34268);
    }
    sRedrawCount++;
}
