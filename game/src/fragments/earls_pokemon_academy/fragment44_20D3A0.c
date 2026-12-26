#include "global.h"
#include "fragment44.h"
#include "4AC10.h"
#include "4F800.h"
#include "4C2E0.h"
#include "4CC20.h"
extern void _bzero(s32 *, s32);
extern void _bzero(s32 *, s32);


// PORT: Fragment43_DrawDarkOverlayRect is declared in fragment43.h
s32 func_8AF1F130(s32 arg0, UiNode *arg1) {
    struct { s32 pad[2]; s16 angles[2]; } scratch;
    s32 type;
    s32 var_v1;

    var_v1 = 0;
    if ((arg0 != 0) && (arg0 == 1)) {
        type = arg1->id;
        if ((type == 0x6B726F31) && (D_8AF39228 == 1)) {
            var_v1 = 1;
        }
        if ((type == 0x6B726F32) && (D_8AF39228 == 0)) {
            var_v1 = 1;
        }
        if (var_v1 != 0) {
            UiTree_GetDrawOrigin(scratch.angles);
            {
                s16 x;
                s16 y;
                x = scratch.angles[0] + arg1->x;
                y = scratch.angles[1] + arg1->y;
                Fragment43_DrawDarkOverlayRect(x, y, arg1->width, arg1->height);
            }
        }
    }
    return 0;
}

// PORT: func_8AC007B8 is declared in fragment43.h
// PORT: func_8AC00738 is declared in fragment43.h

s32 func_8AF1F1F0(s32 arg0, UiNode *arg1) {
    struct { s32 pad[2]; s16 angles[2]; } scratch;
    static struct {
        s32 tag;
        u8 active;
    } state;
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
        state.active = 0;
        state.tag = arg1->id;
        func_8AC007B8(x, y, z, w);
        func_8AF02F18(ptr);
        func_8AC00738();
    }
    return 0;
}

s32 func_8AF1F294(s32 arg0, UiNode *arg1) {
    s16 angles[2];
    s32 var_v1;

    var_v1 = 0;
    if (arg1->id == 0x77616B31) {
        if (D_8AF39228 == 0) {
            var_v1 = 1;
        }
    } else if (arg1->id == 0x77616B32) {
        if (D_8AF39228 == 1) {
            var_v1 = 1;
        }
    }
    if (var_v1 == 0) {
        return 0;
    }
    if ((arg0 != 0) && (arg0 == 1)) {
        UiTree_GetDrawOrigin(angles);
        {
            s16 x;
            s16 y;
            s16 z;
            s16 w;
            x = angles[0] + arg1->x;
            y = angles[1] + arg1->y;
            z = arg1->width;
            w = arg1->height;
            Ui_DrawGoldCorners(x - 5, y - 5, z + 10, w + 10);
        }
    }
    return 0;
}


void func_8AF1F378(F44ListObject *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4,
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

/* mkdraft:func_8AF1F40C begin */


s32 func_8AF1F40C(u8 arg0, s16 arg1) {
    u8 nibbles[4];
    u8 val;
    u8 bh;
    u8 bl;

    // The two nibble bytes must land at sp+0x1E/0x1F (a u8[2] is 4-byte
    // aligned and lands at sp+0x1C), so keep a 4-byte scratch buffer and use
    // its top half.
    nibbles[3] = (arg0 & 0xF0) >> 4;
    nibbles[2] = arg0 & 0xF;
    val = func_8AF01654(arg1);
    bh = (val & 0xF0) >> 4;
    bl = val & 0xF;
    if ((nibbles[3] == bh) || (nibbles[3] == bl) || (nibbles[2] == bh) ||
        (nibbles[2] == bl)) {
        return 1;
    }
    return 0;
}
/* mkdraft:func_8AF1F40C end */

/* mkdraft:func_8AF1F490 begin */


s32 func_8AF1F490(u8 arg0, s32 arg1) {
    u8 val;
    u8 fh;
    u8 fl;
    u8 sh;
    u8 sl;
    s32 tmp;

    tmp = arg0;
    val = func_8AF01654(tmp);
    fh = (val & 0xF0) >> 4;
    fl = val & 0xF;
    val = func_8AF01654(arg1);
    sh = (val & 0xF0) >> 4;
    sl = val & 0xF;
    if ((fh == sh) || (fh == sl) || (fl == sh) || (fl == sl)) {
        return 1;
    }
    return 0;
}
/* mkdraft:func_8AF1F490 end */

s32 func_8AF1F514(s16 arg0) {
    s32 var_v1 = 0;

    switch (arg0) {
        case 29:
        case 30:
        case 31:
        case 113:
        case 115:
        case 124:
        case 238:
        case 241:
        case 242:
            var_v1 = 1;
            break;
    }
    return var_v1;
}

s32 func_8AF1F590(s16 arg0) {
    s32 var_v1;

    var_v1 = 0;
    if ((arg0 == 0x20) || (arg0 == 0x21) || (arg0 == 0x22) || (arg0 == 0x6A) || (arg0 == 0x6B) || (arg0 == 0x80) || (arg0 == 0xEC) || (arg0 == 0xED)) {
        var_v1 = 1;
    }
    return var_v1;
}

extern u8 Pokemon_GetSpeciesByJohtoDexNumber(u8);
// PORT: func_8AC00FAC is declared in fragment43.h

void func_8AF1F5F0(void) {
 u8 *var_s0;
 s16 var_s1;
 s16 *var_s2;
 s32 var_s3;
 u8 var_s4;
 s32 var_s8;
 s32 var_v0;
 s32 temp_s0;
 func_8AF01718(D_8AF2BA90[0], D_8AF3779A);
 var_s2 = D_8AF39230;
 for (var_s8 = 1; var_s8 != 252; var_s8++) {
    var_v0 = Pokemon_GetSpeciesByJohtoDexNumber(var_s8);
    var_s1 = var_v0;
    var_s4 = func_8AF01654(var_v0 & 0xFF);
    if (func_8AF1F590(D_8AF2D302)) {
       temp_s0 = func_8AC00FAC((u8)D_8AF2D302 /* PORT: low byte */) & 0xFF;
       var_v0 = func_8AC00FAC(var_s1);
       if (temp_s0 == var_v0) {
          if (!func_8AF1E2F0(var_s4, 15)) *var_s2++ = var_s1;
       }
    } else {
       var_s3 = 0;
       var_s0 = D_8AF27988;
       do {
          if (D_8AF2D302 == var_s0[0]) {
             var_s3 = 1;
             if ((var_s1 == 132) || (func_8AF1F40C(var_s0[1], var_s1) && !func_8AF1F514(var_s1) && !func_8AF1E2F0(var_s4, 15))) {
                *var_s2++ = var_s1;
             }
          }
          var_s0 += 2;
       } while (var_s0 != D_8AF27996);
       if (!var_s3) {
          if (var_s1 == 132 || (func_8AF1F490(D_8AF2D302, var_s1) && !func_8AF1F514(var_s1) && !func_8AF1E2F0(var_s4, 15))) {
             *var_s2++ = var_s1;
          }
       }
    }
 }
 *var_s2 = -1;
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

u8 Pokemon_GetSpeciesByJohtoDexNumber(u8);                               /* extern */
/* PORT: func_8AC00FAC is declared in fragment43.h */                               /* extern */

void func_8AF1F7B8(void) {
    s16 *var_s4;
    s32 var_s0;
    s32 r;
    s16 temp_v0;
    u8 temp_s2;
    s32 temp_s3;

    func_8AF01718(D_8AF2BA90[0], D_8AF3779A);
    var_s4 = &D_8AF39230;
    for (var_s0 = 1; var_s0 != 0xFC; var_s0++) {
        r = Pokemon_GetSpeciesByJohtoDexNumber(var_s0);
        temp_v0 = r;
        temp_s2 = func_8AF01654(r & 0xFF);
        temp_s3 = func_8AC00FAC((u8)D_8AF2D302 /* PORT: low byte */) & 0xFF;
        r = func_8AC00FAC(temp_v0);
        if (temp_s3 == r) {
            if (func_8AF1E2F0(temp_s2, 0xF) == 0) {
                *var_s4 = temp_v0;
                var_s4++;
            }
        }
    }
    *var_s4 = -1;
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

u8 Pokemon_GetSpeciesByJohtoDexNumber(u8);                               /* extern */
/* PORT: func_8AC00FAC is declared in fragment43.h */                               /* extern */

void func_8AF1F898(void) {
    s16 *var_s4;
    s32 var_s0;
    s32 r;
    s16 temp_v0;
    u8 temp_s2;
    s32 temp_s3;

    func_8AF01718(D_8AF2BA90[0], D_8AF3779A);
    var_s4 = &D_8AF27974;
    for (var_s0 = 1; var_s0 != 0xFC; var_s0++) {
        r = Pokemon_GetSpeciesByJohtoDexNumber(var_s0);
        temp_v0 = r;
        temp_s2 = func_8AF01654(r & 0xFF);
        temp_s3 = func_8AC00FAC((u8)D_8AF2D302 /* PORT: low byte */) & 0xFF;
        r = func_8AC00FAC(temp_v0);
        if (temp_s3 == r) {
            if (func_8AF1E2F0(temp_s2, 0xF) == 0) {
                *var_s4 = temp_v0;
                var_s4++;
            }
        }
    }
    *var_s4 = -1;
}
/* mkdraft:func_8AF1F978 begin */
// PORT: func_8AC00FFC is declared in fragment43.h
void func_8AF1F378(F44ListObject *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4,
                    u8 arg5, u8 arg6, u8 arg7, u8 arg8, u8 arg9, u8 arg10,
                    s32 arg11, s32 arg12, const F44ListBody *arg13);
// PORT: Fragment44_InitializeScrollList is declared in fragment44.h
// PORT: func_8AC0651C is declared in fragment43.h
extern s32 func_8004C594(s32, s32);


s32 func_8AF1F978(void) {
    s32 x;
    s32 y;
    // Filled below, then copied whole into D_8AF27970 + 0x28 by func_8AF1F378, whose
    // last statement is *(F44ListBody *)(arg0 + 0x28) = *arg13 (0x504 bytes).
    F44ListBody area;
    // FAKE: buf is the address of area for the whole body. The extra stack slot sets the
    // frame to 0x560 and the stores through this pointer let IDO reload D_8AF3946C for
    // the +0xE read (lui/addiu then lw t8,(v0); lw t0,(v0)). Stores through area directly
    // give a 0x558 frame and one shared load, scoring 1056.
    F44ListBody *buf;

    func_8AC00FFC(0x4649434E);
    x = D_8AF3946C->x;
    y = D_8AF3946C->y;
    buf = &area;
    _bzero(buf, sizeof(*buf));
    buf->grid.width = D_8AF3946C->width;
    buf->grid.height = D_8AF3946C->height;
    buf->grid.speed = 0xD;
    buf->grid.columnStep = 0x55;
    buf->grid.rowStep = 0x41;
    buf->grid.columns = 3;
    buf->grid.visibleRows = 3;
    buf->grid.scroll = 0;
    buf->grid.targetScroll = 0;
    buf->grid.column = 0;
    buf->grid.cursorRow = 0;
    buf->grid.moving = 0;
    buf->grid.unk_3E = 1;
    buf->grid.left = 5;
    buf->grid.top = 0;
    buf->grid.cellTop = 0x41;
    func_8AF1F378(D_8AF27970, 0xA, x, y, 8, 0, 0, 0, 0x64, 0x64, 0x64, 4, 0xB, buf);
    // D_8AF39430 is the mode. Each of the four objects D_8AF39488/8C/90/94 has a
    // 16-bit field at +0x2: bit 1 of the 88/8C pair and bit 0 of the 90/94 pair
    // are assigned here, and mode 3 leaves the 90/94 bit-0 bits clear.
    if (D_8AF39430 == 3) {
        func_8AF1F7B8();
        D_8AF39488->status &= ~2;
        D_8AF3948C->status |= 2;
        D_8AF39490->status &= ~1;
        D_8AF39494->status &= ~1;
    } else if (D_8AF39430 == 0) {
        switch (D_8AF39228) {
        case 0:
            func_8AF1F7B8();
            D_8AF39488->status |= 2;
            D_8AF3948C->status &= ~2;
            D_8AF39490->status &= ~1;
            D_8AF39494->status |= 1;
            break;
        case 1:
            func_8AF1F5F0();
            D_8AF39488->status &= ~2;
            D_8AF3948C->status |= 2;
            D_8AF39490->status |= 1;
            D_8AF39494->status &= ~1;
            break;
        default:
            func_8AF1F5F0();
            break;
        }
    } else {
        func_8AF1F5F0();
    }
    Fragment44_InitializeScrollList(D_8AF27970, D_8AF39230, &D_8AF2BE28, 0x45474931);
    D_8AF27970->body.grid.mode = 2;
    func_8AC0651C(&D_8AF39588, (D_8AF27970->body.grid.count - 1) / 3, 0x3C, 3, 0xA);
    // Callers in this fragment declare the function M2C_UNK (s32); the result of
    // func_8004C594 is the only value the body produces.
    return func_8004C594(2, D_8AF27970->body.grid.count);

}
/* mkdraft:func_8AF1F978 end */

// PORT: func_8AC01064 is declared in fragment43.h
void func_8AF1FC80(void) {
    func_8AC01064(0x4649434E);
  }


// PORT: D_8AF39498 is declared in fragment44.h
// PORT: D_8AF39510 is declared in fragment44.h
// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AC06E98 is declared in fragment43.h
// PORT: func_8AC06D8C is declared in fragment43.h
// PORT: UiNode_SetCallback is declared in 4EE50.h
// PORT: func_8AC02C80 is declared in fragment43.h
// PORT: func_8AC05ED4 is declared in fragment43.h
extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
// PORT: func_8004C54C is declared in port_types.h
void func_8AF1FCA4(void) {
    UiNode *root;
    s32 pad0[1]; // FAKE
    s32 x;
    s32 y;
    F44ListBody buf[1];
    UiNode *slif;
    F44ListBody *pb;
    UiNode *osu;
    UiNode *mesu;
    s32 pad2[2]; // FAKE

    D_8AF39228 = 0;
    _bzero(D_8AF27970, 4 * sizeof(F44ListObject));
    _bzero(&D_8AF39588, 0xE);
    _bzero(D_8AF39598, 0xE);
    _bzero(D_8AF395A8, 0xE);
    func_8AF00504(0x8D);
    root = func_8AF003A8(0x8D);
    func_8AC06E98(root);
    D_8AF3946C = func_8AC06D8C(root, 0x77695F33);
    UiNode_SetCallback(D_8AF3946C, func_8AF1F1F0, D_8AF27970);
    D_8AF39464 = func_8AC06D8C(root, 0x77695F31);
    UiNode_SetCallback(D_8AF39464, func_8AF1F1F0, &D_8AF27970[1]);
    D_8AF39468 = func_8AC06D8C(root, 0x77695F32);
    UiNode_SetCallback(D_8AF39468, func_8AF1F1F0, &D_8AF27970[2]);
    D_8AF39470 = func_8AC06D8C(root, 0x77695F34);
    UiNode_SetCallback(D_8AF39470, func_8AF1F1F0, &D_8AF27970[3]);
    D_8AF39474 = func_8AC06D8C(root, 0x77695F35);
    UiNode_SetCallback(D_8AF39474, func_8AF1F1F0, &D_8AF27970[1]);
    D_8AF39478 = func_8AC06D8C(root, 0x77616B31);
    D_8AF3947C = func_8AC06D8C(root, 0x77616B32);
    D_8AF39480 = func_8AC06D8C(root, 0x77616B34);
    D_8AF39484 = func_8AC06D8C(root, 0x77616B35);
    UiNode_SetCallback(D_8AF39478, func_8AF1F294, 0);
    UiNode_SetCallback(D_8AF3947C, func_8AF1F294, 0);
    osu = func_8AC06D8C(root, 0x6F73755F);
    mesu = func_8AC06D8C(root, 0x6D657375);
    D_8AF39490 = func_8AC06D8C(root, 0x6B726F31);
    D_8AF39494 = func_8AC06D8C(root, 0x6B726F32);
    UiNode_SetCallback(D_8AF39490, func_8AF1F130, 0);
    UiNode_SetCallback(D_8AF39494, func_8AF1F130, 0);
    D_8AF39488 = func_8AC06D8C(root, 0x706C7331);
    D_8AF3948C = func_8AC06D8C(root, 0x706C7332);
    slif = func_8AC06D8C(root, 0x736C6966);
    UI_TEXT(slif)->archive = 0x3B;
    UI_TEXT(slif)->entry = 0x105;
    slif->status &= ~2;
    func_8AC02C80(root, 0x725F6C5F, 0x725F725F, D_8AF39438);
    func_8AC05ED4(root, 0x635F755F, (u8 *)&D_8AF39498);
    func_8AC05ED4(root, 0x635F6C5F, (u8 *)&D_8AF39510);
    switch (D_8AF2D302) {
    case 0xEC:
    case 0xED:
    case 0x6A:
    case 0x6B:
    case 0x80:
    case 0x20:
    case 0x21:
    case 0x22:
        D_8AF39430 = 1;
        UI_TEXT(slif)->entry = 0x106;
        break;
    case 0xEE:
    case 0xF1:
    case 0xF2:
    case 0x71:
    case 0x73:
    case 0x7C:
    case 0x1D:
    case 0x1E:
    case 0x1F:
        D_8AF39430 = 2;
        UI_TEXT(slif)->entry = 0x107;
        break;
    case 0xE9:
    case 0x51:
    case 0x52:
    case 0x64:
    case 0x65:
    case 0x78:
    case 0x79:
    case 0x84:
    case 0x89:
        D_8AF39430 = 3;
        UI_TEXT(slif)->entry = 0x108;
        UI_TEXT(mesu)->entry = 0xFB;
        UI_TEXT(osu)->entry = 0xFB;
        break;
    default:
        D_8AF39430 = 0;
        break;
    }
    switch (D_8AF39430) {
    case 0:
        D_8AF39478->status |= 1;
        D_8AF3947C->status |= 1;
        D_8AF39480->status &= ~1;
        D_8AF39484->status &= ~1;
        D_8AF39464->status |= 1;
        D_8AF39468->status |= 1;
        D_8AF39470->status &= ~1;
        D_8AF39474->status &= ~1;
        break;
    case 1:
        D_8AF39488->status &= ~1;
        D_8AF39490->status &= ~1;
        D_8AF39494->status &= ~1;
        D_8AF39478->status &= ~1;
        D_8AF3947C->status &= ~1;
        D_8AF39480->status &= ~1;
        D_8AF39484->status |= 1;
        D_8AF39464->status &= ~1;
        D_8AF39468->status &= ~1;
        D_8AF39470->status &= ~1;
        D_8AF39474->status |= 1;
        break;
    case 2:
        D_8AF39488->status &= ~1;
        D_8AF39490->status &= ~1;
        D_8AF39494->status &= ~1;
        D_8AF39478->status &= ~1;
        D_8AF3947C->status &= ~1;
        D_8AF39480->status |= 1;
        D_8AF39484->status &= ~1;
        D_8AF39464->status &= ~1;
        D_8AF39468->status &= ~1;
        D_8AF39470->status |= 1;
        D_8AF39474->status &= ~1;
        break;
    case 3:
        D_8AF39488->status &= ~1;
        D_8AF39490->status &= ~1;
        D_8AF39494->status &= ~1;
        D_8AF39478->status &= ~1;
        D_8AF3947C->status &= ~1;
        D_8AF39480->status &= ~1;
        D_8AF39484->status |= 1;
        D_8AF39464->status &= ~1;
        D_8AF39468->status &= ~1;
        D_8AF39470->status &= ~1;
        D_8AF39474->status |= 1;
        break;
    }
    func_8004C54C(0x19, Species_GetName(D_8AF2D302));
    if (D_8AF39430 != 2) {
        UiNode *obj;

        switch (D_8AF39430) {
            case 1:
            case 3:
                obj = D_8AF39474;
                break;
            default:
                obj = D_8AF39464;
                break;
        }
        x = obj->x;
        y = obj->y;
        _bzero(buf, sizeof(buf));
        buf->grid.width = obj->width;
        buf->grid.height = obj->height;
        buf->grid.speed = 0xD;
        buf->grid.columnStep = 0x55;
        buf->grid.rowStep = 0x41;
        buf->grid.columns = 1;
        buf->grid.visibleRows = 1;
        buf->grid.unk_3E = 1;
        buf->grid.left = 5;
        buf->grid.cellTop = 0x41;
        buf->grid.scroll = 0;
        buf->grid.targetScroll = 0;
        buf->grid.column = 0;
        buf->grid.cursorRow = 0;
        buf->grid.moving = 0;
        buf->grid.top = 0;
        func_8AF1F378(&D_8AF27970[1], 0xA, x, y, 8, 0, 0, 0, 0x64, 0x64, 0x64, 4, 0xB, buf);
        Fragment44_InitializeScrollList(&D_8AF27970[1], D_8AF27984, &D_8AF2BE48, 0x45474932);
        D_8AF27970[1].body.grid.mode = 2;
    }
    {
        s32 pad4[2]; // FAKE
        F44ListObject *p;

        _bzero(buf, sizeof(buf));
        pb = buf;
        if (D_8AF39430 == 2) {
            x = D_8AF39470->x;
            y = D_8AF39470->y;
            pb->grid.width = D_8AF39470->width;
            pb->grid.height = D_8AF39470->height;
            pb->grid.columns = 1;
            pb->grid.visibleRows = 1;
            p = &D_8AF27970[3];
        } else {
            x = D_8AF39468->x;
            y = D_8AF39468->y;
            pb->grid.width = D_8AF39468->width;
            pb->grid.height = D_8AF39468->height;
            pb->grid.columns = 2;
            pb->grid.visibleRows = 3;
            p = &D_8AF27970[2];
        }
        pb->grid.speed = 0xD;
        pb->grid.columnStep = 0x55;
        pb->grid.rowStep = 0x41;
        pb->grid.unk_3E = 1;
        pb->grid.left = 5;
        pb->grid.cellTop = 0x41;
        pb->grid.scroll = 0;
        pb->grid.targetScroll = 0;
        pb->grid.column = 0;
        pb->grid.cursorRow = 0;
        pb->grid.moving = 0;
        pb->grid.top = 0;
        func_8AF1F378(p, 0xA, x, y, 8, 0, 0, 0, 0x64, 0x64, 0x64, 4, 0xB, buf);
        func_8AF1F898();
        Fragment44_InitializeScrollList(p, D_8AF27974, &D_8AF2BE60, 0x45474933);
        p->body.grid.mode = 2;
        func_8AF1F978();
    }
    slif->status |= 2;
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

/* PORT: func_8AC0619C is declared in fragment43.h */              /* extern */
/* PORT: func_8AC06220 is declared in fragment43.h */              /* extern */
/* PORT: func_8AC0686C is declared in fragment43.h */              /* extern */
M2C_UNK func_8AF00130(M2C_UNK);                     /* extern */

// PORT: D_8AF39498 is declared in fragment44.h
// PORT: D_8AF39510 is declared in fragment44.h

s16 func_8AF2078C(void) {
    s16 sp1E;
    F44ListObject *sp18;
    u16 temp_v1;

    sp1E = 0x1D;
    sp18 = D_8AF27970;
    if ((func_8AF0326C(D_8AF27970) == 0) && (sp18->body.grid.moving == 0)) {
        temp_v1 = M2C_FIELD(D_8AF263C0, u16 *, 8);
        if (temp_v1 & 0x4000) {
            func_8AF00130(3);
            func_8AF1FC80();
            sp1E = 0x1C;
        } else if (D_8AF39430 == 0) {
            switch (D_8AF39228) {                   /* irregular */
            case 0:
                if (temp_v1 & 0x400) {
                    func_8AF00130(1);
                    D_8AF39228 = 1;
                    func_8AF1FC80();
                    func_8AF1F978();
                }
                break;
            case 1:
                if (temp_v1 & 0x800) {
                    func_8AF00130(1);
                    D_8AF39228 = 0;
                    func_8AF1FC80();
                    func_8AF1F978();
                }
                break;
            }
        }
    }
    func_8AC0686C(&D_8AF39588, sp18->body.grid.row);
    func_8AC0619C(&D_8AF39498, D_8AF2BDC6);
    func_8AC06220(&D_8AF39510, D_8AF2BDC6);
    return sp1E;
}
/* PORT: func_8AC05F00 is declared in fragment43.h */                       /* extern */
/* PORT: func_8AC0665C is declared in fragment43.h */                  /* extern */
/* PORT: func_8AC0672C is declared in fragment43.h */                  /* extern */
// PORT: D_8AF39498 is declared in fragment44.h
// PORT: D_8AF39510 is declared in fragment44.h

void func_8AF208D0(void) {
    F44ListObject *sp24;

    sp24 = D_8AF27970;
    func_8AC00738();
    if (func_8AC0665C(&D_8AF39588, sp24->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF39498);
    }
    if (func_8AC0672C(&D_8AF39588, sp24->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF39510);
    }
}
