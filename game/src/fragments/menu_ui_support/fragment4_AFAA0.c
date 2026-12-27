#include "global.h"
#include "fragment4.h"
#include "47580.h"
#include "4AC10.h"
#include "7A50.h"
#include "44E70.h"
#include "audio_cue_dispatch.h"


f64 func_818014C0(f64 arg0, f64 arg1) {
    extern f64 D_81805D08, D_81805D10, D_81805D18, D_81805D20, D_81805D28, D_81805D30;
    f64 ratio;
    f64 reduced;
    f64 fraction;
    s32 i;

    if ((arg1 == 0.0) && (arg0 == 0.0)) {
        return 0.0;
    }
    if (arg1 == 0.0) {
        if (arg0 > 0.0) {
            return D_81805D08;
        }
        return D_81805D10;
    }
    ratio = arg0 / arg1;
    reduced = ((ratio > 0.0 ? ratio : -ratio) <= 1.0) ? ratio : 1.0 / ratio;
    fraction = 0.0;
    for (i = 14; i > 0; i--) {
        fraction = (i * i) * reduced * reduced / ((2 * i + 1) + fraction);
    }
    reduced = reduced / (1.0 + fraction);
    if (ratio > 1.0) {
        reduced = D_81805D18 - reduced;
    }
    if (ratio < -1.0) {
        reduced = D_81805D20 - reduced;
    }
    if (arg1 > 0.0) {
        return reduced;
    }
    if (arg0 > 0.0) {
        return reduced + D_81805D28;
    }
    return reduced - D_81805D30;
}

f64 func_818014C0(f64, f64);

f32 func_81801748(void *arg0) {
    return (f32) func_818014C0((f64) (*(s16 *)((u8 *)(arg0) + (2))), (f64) (*(s16 *)((u8 *)(arg0) + (0))));
}

void func_81801780(void) {
    D_81805930 = &D_81805CE8;
}

void func_81801794(void) {
    D_81805930 = &D_81805CE0;
}

extern Rect818017A8 D_81805FE0;
void func_818017A8(void) {
    Gfx_SetScissorRect(&D_800D0510, D_81805930->x, D_81805930->y, D_81805930->w, D_81805930->h);
    D_81805FE0 = *D_81805930;
}

void func_81801810(u8 *arg0, s32 arg1, s32 arg2) {
    *(u16 *)arg0 = (u16)arg1;
    *(u16 *)(arg0 + 2) = (u16)arg2;
}

f32 func_8180181C(void *arg0) {
    s16 temp_v0;
    s16 temp_v1;

    temp_v0 = (*(s16 *)((u8 *)(arg0) + (0)));
    temp_v1 = (*(s16 *)((u8 *)(arg0) + (2)));
    return sqrtf((f32) ((temp_v0 * temp_v0) + (temp_v1 * temp_v1)));
}

void func_81801854(u8 *arg0, u8 *arg1, u8 *arg2) {
    *(s16 *)(arg0 + 0) = *(s16 *)(arg2 + 0) + *(s16 *)(arg1 + 0);
    *(s16 *)(arg0 + 2) = *(s16 *)(arg2 + 2) + *(s16 *)(arg1 + 2);
}

void func_81801878(u8 *arg0, u8 *arg1, u8 *arg2) { *(s16 *)(arg0 + 0) = *(s16 *)(arg1 + 0) - *(s16 *)(arg2 + 0); *(s16 *)(arg0 + 2) = *(s16 *)(arg1 + 2) - *(s16 *)(arg2 + 2); }

extern f32 __cosf(f32);
extern f32 __sinf(f32);
extern void func_81801810(u8 *, s32, s32);
void func_8180189C(u8 *arg0, void *arg1, f32 arg2) {
    struct { s16 x; s16 y; } *point;
    f32 sp20;
    f32 sp1C;
    f32 sp18;
    point = arg1;
    sp18 = __cosf(arg2);
    sp1C = __sinf(arg2);
    sp20 = __sinf(arg2);
    func_81801810(arg0, (s32)(((f32)point->x * sp18) - (sp1C * (f32)point->y)), (s32)((__cosf(arg2) * (f32)point->y) + ((f32)point->x * sp20)));
}

extern void func_8180194C(u8 *, u8 *, u8 *, f32);
void func_8180194C(u8 *arg0, u8 *arg1, u8 *arg2, f32 arg3) {
    *(s16 *)(arg0 + 0) = (s16)(*(s16 *)(arg1 + 0) +
        (*(s16 *)(arg2 + 0) - *(s16 *)(arg1 + 0)) * arg3);
    *(s16 *)(arg0 + 2) = (s16)(*(s16 *)(arg1 + 2) +
        (*(s16 *)(arg2 + 2) - *(s16 *)(arg1 + 2)) * arg3);
}

s32 func_818019B8(u8 *arg0, u8 *arg1) {
    s32 result = *(s16 *)(arg1 + 0) == *(s16 *)(arg0 + 0);
    if (result) {
        result = *(s16 *)(arg1 + 2) == *(s16 *)(arg0 + 2);
    }
    return result;
}

void func_818019E8(u8 *arg0) {
    if (*(s16 *)(arg0 + 4) < 0) *(s16 *)(arg0 + 4) = 0;
    if (*(s16 *)(arg0 + 6) < 0) *(s16 *)(arg0 + 6) = 0;
}

void func_81801A10(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    s32 value = arg4;
    *(u16 *)(arg0 + 4) = (u16)arg3;
    *(u16 *)(arg0 + 6) = (u16)value;
    *(u16 *)(arg0 + 0) = (u16)arg1;
    *(u16 *)(arg0 + 2) = (u16)arg2;
}

void func_81801A28(u8 *arg0, u8 *arg1, u8 *arg2) {
    *(s16 *)(arg0 + 0) = *(s16 *)(arg2 + 0) + *(s16 *)(arg1 + 0);
    *(s16 *)(arg0 + 2) = *(s16 *)(arg2 + 2) + *(s16 *)(arg1 + 2);
    *(s16 *)(arg0 + 4) = *(s16 *)(arg1 + 4) - *(s16 *)(arg2 + 0) - *(s16 *)(arg2 + 4);
    *(s16 *)(arg0 + 6) = *(s16 *)(arg1 + 6) - *(s16 *)(arg2 + 2) - *(s16 *)(arg2 + 6);
    func_818019E8(arg0);
}

s32 func_81801A94(s32 arg0, s32 arg1) {
    return arg1 < arg0 ? arg1 : arg0;
}

s32 func_81801AB0(s32 arg0, s32 arg1) {
    return arg0 < arg1 ? arg1 : arg0;
}

void func_81801ACC(u8 *arg0, u8 *arg1, u8 *arg2) {
    *(s16 *)(arg0 + 0) = func_81801AB0(*(s16 *)(arg1 + 0), *(s16 *)(arg2 + 0));
    *(s16 *)(arg0 + 2) = func_81801AB0(*(s16 *)(arg1 + 2), *(s16 *)(arg2 + 2));
    *(s16 *)(arg0 + 4) = func_81801A94(*(s16 *)(arg1 + 4) + *(s16 *)(arg1 + 0),
                                         *(s16 *)(arg2 + 4) + *(s16 *)(arg2 + 0))
                         - *(s16 *)(arg0 + 0);
    *(s16 *)(arg0 + 6) = func_81801A94(*(s16 *)(arg1 + 6) + *(s16 *)(arg1 + 2),
                                         *(s16 *)(arg2 + 6) + *(s16 *)(arg2 + 2))
                         - *(s16 *)(arg0 + 2);
    func_818019E8(arg0);
}

void func_81801B7C(u8 *arg0, u8 *arg1, u8 *arg2) {
    func_81801854(arg0, arg1, arg2);
    func_81801854(arg0 + 4, arg1 + 4, arg2 + 4);
}

s32 func_81801BC0(u8 *arg0, u8 *arg1) {
    return (*(s16 *)(arg1 + 0) >= *(s16 *)(arg0 + 0)) &&
           (*(s16 *)(arg0 + 0) + *(s16 *)(arg0 + 4) >= *(s16 *)(arg1 + 4) + *(s16 *)(arg1 + 0)) &&
           (*(s16 *)(arg1 + 2) >= *(s16 *)(arg0 + 2)) &&
           (*(s16 *)(arg0 + 2) + *(s16 *)(arg0 + 6) >= *(s16 *)(arg1 + 6) + *(s16 *)(arg1 + 2));
}

s32 func_81801C30(u8 *arg0, u8 *arg1) {
    return (*(s16 *)(arg0 + 0) + *(s16 *)(arg0 + 4) < *(s16 *)(arg1 + 0))
        || (*(s16 *)(arg1 + 0) + *(s16 *)(arg1 + 4) < *(s16 *)(arg0 + 0))
        || (*(s16 *)(arg0 + 2) + *(s16 *)(arg0 + 6) < *(s16 *)(arg1 + 2))
        || (*(s16 *)(arg1 + 2) + *(s16 *)(arg1 + 6) < *(s16 *)(arg0 + 2));
}

s32 func_81801C90(u8 *arg0) {
    return !func_81801C30(arg0, (u8 *)D_81805930);
}

extern void func_8180194C(u8 *, u8 *, u8 *, f32);
void func_81801CB8(u8 *arg0, u8 *arg1, u8 *arg2, f32 arg3) {
    func_8180194C(arg0, arg1, arg2, arg3);
    func_8180194C(arg0 + 4, arg1 + 4, arg2 + 4, arg3);
}

void func_81801D04(u8 *arg0) {
    s32 x, y, w, h;
    s32 max_x, max_y;
    x = *(s16 *)(arg0 + 0);
    y = *(s16 *)(arg0 + 2);
    w = *(s16 *)(arg0 + 4);
    h = *(s16 *)(arg0 + 6);
    max_x = D_81805930->w;
    max_y = D_81805930->h;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if ((x + w) >= max_x) { w = max_x - x; }
    if ((y + h) >= max_y) { h = max_y - y; }
    if (w <= 0 || h <= 0 || x >= max_x || y >= max_y || (x + w) <= 0 || (y + h) <= 0) {
        Gfx_SetScissorRect(&D_800D0510, 0, 0, 0, 0);
        func_81801A10((u8 *)&D_81805FE0, 0, 0, 0, 0);
    } else {
        Gfx_SetScissorRect(&D_800D0510, (s16)x, (s16)y, (s16)w, h);
        func_81801A10((u8 *)&D_81805FE0, x, y, w, h);
    }
}

void func_81801E3C(u8 *arg0, u8 *arg1) { u8 sp18[8]; func_81801A28(sp18, arg0, arg1); func_81801D04(sp18); }

s32 func_81801E70(u8 *arg0, u8 *arg1) {
    return func_818019B8(arg0, arg1) && func_818019B8(arg0 + 4, arg1 + 4);
}

void func_81801EB8(u8 *arg0) {}

void func_81801EC0(u8 *arg0, u8 *arg1) {
    *(s16 *)(arg1 + 0) = *(s16 *)(arg0 + 4) / 2 + *(s16 *)(arg0 + 0);
    *(s16 *)(arg1 + 2) = *(s16 *)(arg0 + 6) / 2 + *(s16 *)(arg0 + 2);
}

void func_81801F04(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) { *(u16 *)(arg0 + 0) = arg1; *(u16 *)(arg0 + 2) = arg2; *(u16 *)(arg0 + 4) = arg3; *(u16 *)(arg0 + 6) = arg4; }

void func_81801F1C(u8 *arg0, u8 *arg1, u8 *arg2) {
    *(s16 *)(arg0 + 0) = *(s16 *)(arg2 + 0) + *(s16 *)(arg1 + 0);
    *(s16 *)(arg0 + 2) = *(s16 *)(arg2 + 2) + *(s16 *)(arg1 + 2);
    *(s16 *)(arg0 + 4) = *(s16 *)(arg2 + 4) + *(s16 *)(arg1 + 4);
    *(s16 *)(arg0 + 6) = *(s16 *)(arg2 + 6) + *(s16 *)(arg1 + 6);
}

extern s32 ResourceManager_LoadTextureFile(u16 arg0); // PORT: as defined in src/4CC20.c
void func_81801F60(u8 *arg0) {
    ResourceManager_LoadTextureFile(*(s16 *)arg0);
}

extern void func_8004C4B0(s32);
void func_81801F80(u8 *arg0) {
    func_8004C4B0(*(s16 *)arg0);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
u8 *WidgetTexture_GetDescriptor(void *arg0) {
    u8 *value;

    if (((s16 *)arg0)[0] >= 0 && ((s16 *)arg0)[1] >= 0) {
        value = (u8 *)ResourceManager_GetTexture(((s16 *)arg0)[0], ((s16 *)arg0)[1]);
    } else {
        value = NULL;
    }
    return value;
}

extern s32 Texture_GetWidth(u16 *);
extern s32 Texture_GetHeight(u16 *);
// PORT: Texture_Draw is declared in port_types.h
void WidgetTexture_TileViewport(void *arg0, u8 red, u8 green, u8 blue) {
    u8 *texture;
    s32 x;
    s32 y;

    texture = WidgetTexture_GetDescriptor(arg0);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    gDPSetEnvColor(D_800D0510++, red, green, blue, 255);
    x = D_81805930->x;
    while (x < D_81805930->w) {
        y = D_81805930->y;
        while (y < D_81805930->h) {
            Texture_Draw(x, y, texture, 0, 0);
            y += Texture_GetHeight((u16 *)texture);
        }
        x += Texture_GetWidth((u16 *)texture);
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
}

u8 *WidgetText_GetString(void *arg0) {
    u8 *value;

    if (((s16 *)arg0)[0] >= 0 && ((s16 *)arg0)[1] >= 0) {
        value = Text_GetString(((s16 *)arg0)[0], ((s16 *)arg0)[1]);
    } else {
        value = D_81805D40;
    }
    return value;
}

extern void *Text_FormatString(void *, s32, s32, s32);
u8 *WidgetText_GetBufferedString(void *arg0) {
    u8 *value;

    if (((s16 *)arg0)[0] >= 0 && ((s16 *)arg0)[1] >= 0) {
        value = Text_FormatString(D_81805FF0, 255, ((s16 *)arg0)[0], ((s16 *)arg0)[1]);
    } else {
        value = D_81805D44;
    }
    return value;
}

void func_81802208(WidgetStyle *arg0, f32 arg1) { // PORT: a style pointer (was s32)
    if (arg1 < 1.0f) {
        gDPSetRenderMode(D_800D0510++, 0x00504240, 0);
        return;
    }
    switch (*(s8 *)(arg0 + 8)) {
    case 0:
        gDPSetRenderMode(D_800D0510++, 0x00504240, 0);
        break;
    case 1:
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        break;
    case 2:
        gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
        break;
    }
}

void func_81802308(WidgetStyle *arg0) { // PORT: a style pointer (was s32)
    if (*(s8 *)(arg0 + 0xA) >= 0) {
        gDPSetCombine(D_800D0510++,
            GCCc0w0(*(s8 *)(arg0 + 0xA), *(s8 *)(arg0 + 0xC), *(s8 *)(arg0 + 0xE), *(s8 *)(arg0 + 0x10)) | GCCc1w0(*(s8 *)(arg0 + 0x12), *(s8 *)(arg0 + 0x14)),
            GCCc0w1(*(s8 *)(arg0 + 0xB), *(s8 *)(arg0 + 0xD), *(s8 *)(arg0 + 0xF), *(s8 *)(arg0 + 0x11)) | GCCc1w1(*(s8 *)(arg0 + 0x13), *(s8 *)(arg0 + 0x16), *(s8 *)(arg0 + 0x18), *(s8 *)(arg0 + 0x15), *(s8 *)(arg0 + 0x17), *(s8 *)(arg0 + 0x19)));
    }
}

void func_81802438(WidgetStyle *arg0) { // PORT: a style pointer (was s32)
    switch (*(s8 *)(arg0 + 9)) {
        case 1:
            gSPDisplayList(D_800D0510++, D_81805940);
            break;
        case 2:
            gSPDisplayList(D_800D0510++, D_81805960.dl);
            break;
    }
}

void WidgetTexture_SetWeightedColors(void *arg0, f32 weight) {
    u8 *style = arg0;

    gDPSetPrimColor(D_800D0510++, 0, 0, style[4], style[5], style[6], (f32)style[7] * weight);
    gDPSetEnvColor(D_800D0510++, style[0], style[1], style[2], (f32)style[3] * weight);
}

extern void Font_SetPrimColorMode(s32, s32, s32, s32, s32);
void func_81802690(u8 *arg0, f32 arg1) {
    func_81802208(arg0, arg1);
    func_81802308(arg0);
    Font_SetEnvColorMode(0, arg0[0], arg0[1], arg0[2], (s32)((f32)arg0[3] * arg1));
    Font_SetPrimColorMode(0, arg0[4], arg0[5], arg0[6], (s32)((f32)arg0[7] * arg1));
}

/* mkdraft:func_81802754 begin */
extern void Font_SetEnvColorMode(s32, s32, s32, s32, s32);
extern void Font_SetPrimColorMode(s32, s32, s32, s32, s32);

// Blend eight bytes of arg0 and arg1 using the weight from func_818014A8, then
// pass the result in two runs of four to the color writers, alpha scaled by arg2.


void func_81802754(void *arg0, void *arg1, f32 arg2) {
    u8 *src0;
    f32 scale;
    f32 weight;
    u8 dest[8];
    u8 *dst;
    u8 *src1;
    u8 *end;

    scale = func_818014A8();
    weight = 1.0f - scale;
    func_81802208(arg0, arg2);
    func_81802308(arg0);
    dst = dest;
    src1 = arg1;
    src0 = arg0;
    end = dest + 8;
    for (; dst != end; dst += 4, src0 += 4, src1 += 4) {
        dst[0] = (u8)((f32)src0[0] * scale + (f32)src1[0] * weight);
        dst[1] = (u8)((f32)src0[1] * scale + (f32)src1[1] * weight);
        dst[2] = (u8)((f32)src0[2] * scale + (f32)src1[2] * weight);
        dst[3] = (u8)((f32)src0[3] * scale + (f32)src1[3] * weight);
    }
    Font_SetEnvColorMode(0, dest[0], dest[1], dest[2], (s32)((f32)dest[3] * arg2));
    Font_SetPrimColorMode(0, dest[4], dest[5], dest[6], (s32)((f32)dest[7] * arg2));
}
/* mkdraft:func_81802754 end */

void WidgetTexture_ApplyStyle(void *style, f32 weight) {
    func_81802438(style);
    func_81802208(style, weight);
    func_81802308(style);
    WidgetTexture_SetWeightedColors(style, weight);
}

s32 func_81802BF0(s32 arg0) {
    s32 count = 0;
    while (arg0 >= 2) {
        arg0 >>= 1;
        count++;
    }
    return count;
}

extern u8 *Texture_GetData(u8 *);
extern void Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
extern s32 func_81802BF0(s32);
s32 func_81802C14(u8 *arg0) {
    s32 result;
    s32 pad;
    s32 first;
    u8 *value;
    result = 0;
    if (arg0 != NULL) {
        result = 1;
        value = Texture_GetData(arg0);
        first = func_81802BF0((s32)*(u16 *)(arg0 + 0));
        Gfx_LoadTextureBlock(value, *(u8 *)(arg0 + 4), *(u8 *)(arg0 + 5), *(u16 *)(arg0 + 0), (s32)*(u16 *)(arg0 + 2), 1, 0, 0, 0, first, func_81802BF0((s32)*(u16 *)(arg0 + 2)), 0, 0);
    }
    return result;
}

extern s32 Texture_LoadBlock(u8 *);
// PORT: D_80094D90 is declared in a header
// PORT: D_80094DB8 is declared in a header
u8 *func_81802CA8(void *arg0, s32 arg1) { // PORT: arg0 is a WidgetTextureRef
    WidgetTextureRef *ref = arg0;
    u8 *value;
    value = WidgetTexture_GetDescriptor(arg0);
    if (value != NULL) {
        func_81802438(ref->style);
        if (arg1 != 0) {
            func_81802C14(value);
        } else {
            Texture_LoadBlock(value);
        }
    } else if (ref->style[3] >= 0xFF) {
        gSPDisplayList(D_800D0510++, D_80094D90);
    } else {
        gSPDisplayList(D_800D0510++, D_80094DB8);
    }
    func_81802208(ref->style, 1.0f);
    func_81802308(ref->style);
    WidgetTexture_SetWeightedColors(ref->style, 1.0f);
    return value;
}

void func_81802D98(void *arg0) {
    ResourceManager_LoadTextureFile(((WidgetFrameNineSlicePrefix *)arg0)->center.archive); // PORT: typed
    ResourceManager_LoadTextureFile(((WidgetFrameNineSlicePrefix *)arg0)->border.archive);
}

void func_81802DC8(u8 *arg0) {
    ResourceManager_LoadTextureFile(*(s16 *)arg0);
}

extern s32 ResourceManager_LoadTextureFile(u16 arg0); // PORT: as defined in src/4CC20.c
void func_81802DE8(u8 *arg0) { // PORT: walks WidgetTextureRecord (0x20 on the N64)
    WidgetTextureRecord *record = (WidgetTextureRecord *)arg0;
    while (record->archive >= 0) {
        ResourceManager_LoadTextureFile(record->archive);
        record++;
    }
}

void func_81802E34(u8 *arg0) {
    func_8004C4B0(*(s16 *)arg0);
}

extern void func_8004C4B0(s32);
void func_81802E54(u8 *arg0) { // PORT: walks Fragment4TextRecordView (0x20 on the N64)
    Fragment4TextRecordView *record = (Fragment4TextRecordView *)arg0;
    while (record->archive >= 0) {
        func_8004C4B0(record->archive);
        record++;
    }
}

extern void func_81800020(f32, f32, f32, f32, s32, s32, f32, f32);
void WidgetFrame_DrawNineSlice(WidgetFrameNineSlicePrefix *record, s32 x, s32 y, s32 width, s32 height) {
    WidgetFrameInsets *border;
    f32 scale_x;
    f32 scale_y;
    WidgetFrameInsets *center;

    border = &record->border.insets;
    if (width >= border->left + border->right && height >= border->top + border->bottom) {
        func_81802CA8(&record->border, 0);
        func_81800020((f32)x, (f32)y, border->left, border->top,
                     record->corners[0].s, record->corners[0].t, record->corners[0].scale * 0.03125f, record->corners[0].scale * 0.03125f);
        func_81800020((x + width) - border->right, (f32)y, border->right, border->top,
                     record->corners[1].s, record->corners[1].t, record->corners[1].scale * 0.03125f, record->corners[1].scale * 0.03125f);
        func_81800020((f32)x, (y + height) - border->bottom, border->left, border->bottom,
                     record->corners[2].s, record->corners[2].t, record->corners[2].scale * 0.03125f, record->corners[2].scale * 0.03125f);
        func_81800020((x + width) - border->right, (y + height) - border->bottom, border->right, border->bottom,
                     record->corners[3].s, record->corners[3].t, record->corners[3].scale * 0.03125f, record->corners[3].scale * 0.03125f);
        func_81800020((f32)x, border->top + y, border->left, height - border->bottom - border->top,
                     record->corners[2].s, record->corners[2].t, record->corners[0].scale * 0.03125f, 0.0f);
        func_81800020(border->left + x, (f32)y, width - border->left - border->right, border->top,
                     record->corners[1].s, record->corners[1].t, 0.0f, record->corners[1].scale * 0.03125f);
        func_81800020((x + width) - border->right, border->top + y, border->right, height - border->bottom - border->top,
                     record->corners[3].s, record->corners[3].t, record->corners[3].scale * 0.03125f, 0.0f);
        func_81800020(border->left + x, (y + height) - border->bottom, width - border->left - border->right, border->bottom,
                     record->corners[3].s, record->corners[3].t, 0.0f, record->corners[2].scale * 0.03125f);
        if (func_81802CA8(&record->center, record->center_height < 0 || record->center_width < 0) != NULL) {
            center = &record->center.insets;
            if (record->center_width >= 0) {
                scale_x = (f32)record->center_width / (f32)(width - center->left - center->right);
            } else {
                scale_x = 1.0f;
            }
            if (record->center_height >= 0) {
                scale_y = (f32)record->center_height / (f32)(height - center->top - center->bottom);
            } else {
                scale_y = 1.0f;
            }
            func_81800020(center->left + x, center->top + y, (f32)(width - center->left - center->right), (f32)(height - center->top - center->bottom),
                         record->center_s, record->center_t, scale_x, scale_y);
        } else {
            u8 *color = record->center.style;

            center = &record->center.insets;

            if (color[3] >= 255) {
                Gfx_FillRectRgb((s16)(center->left + x), (s16)(center->top + y),
                                (s16)(width - center->left - center->right),
                                (s16)(height - center->top - center->bottom),
                                color[0], color[1], color[2]);
            } else {
                Gfx_FillRectRgba((s16)(center->left + x), (s16)(center->top + y),
                                 (s16)(width - center->left - center->right),
                                 (s16)(height - center->top - center->bottom),
                                 color[0], color[1], color[2], color[3]);
            }
        }
    }
}

void func_8180351C(void *arg0) {
    WidgetTextSettings *settings = arg0; // PORT: typed
    Font_SetLineHeight((s32)settings->unk_06);
    Font_SetActive((s32)settings->unk_04, settings->unk_05 + 2);
}

extern void func_81802754(void *, void *, f32);
void WidgetText_DrawRecord(void *arg0, void *arg1, f32 weight, s32 variant) {
    Fragment4TextRecordView *record = arg0;
    u8 *text;

    if (record->blend != 0) {
        func_81802754(record->styles[(variant + 2) % 3], record->styles[(variant + 1) % 3], weight);
    } else {
        func_81802690(record->styles[variant], weight);
    }
    func_8180351C(&record->text_settings);
    text = WidgetText_GetBufferedString(record);
    Font_PrintfAligned(((s16 *)arg1)[0] + record->x, ((s16 *)arg1)[1] + record->y,
                 record->text_settings.unk_00, (const char *)text);
}

void WidgetText_DrawRecordList(u8 *record, void *origin, f32 weight, s32 variant) {
    Fragment4TextRecordView *text = (Fragment4TextRecordView *)record; // PORT: typed records
    while (text->archive >= 0) {
        WidgetText_DrawRecord(text, origin, weight, variant);
        text++;
    }
}

void WidgetText_DrawRecordWithSetup(void *record, void *origin, f32 weight, s32 variant) {
    Font_ResetDrawState();
    WidgetText_DrawRecord(record, origin, weight, variant);
    Font_EndDraw();
}

void WidgetText_DrawRecordListWithSetup(u8 *record, void *origin, f32 weight, s32 variant) {
    Fragment4TextRecordView *text = (Fragment4TextRecordView *)record; // PORT: typed records
    Font_ResetDrawState();
    while (text->archive >= 0) {
        WidgetText_DrawRecordWithSetup(text, origin, weight, variant);
        text++;
    }
    Font_EndDraw();
}

void func_818037A0(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3) {
    if (*(s16 *)(arg0 + 4) <= 0) *(s16 *)(arg0 + 4) = (s16)arg2;
    if (*(s16 *)(arg0 + 6) <= 0) *(s16 *)(arg0 + 6) = (s16)arg3;
    if (*(s16 *)(arg1 + 0) < 0) *(s16 *)(arg1 + 0) = *(s16 *)(arg0 + 0) % arg2;
    if (*(s16 *)(arg1 + 2) < 0) *(s16 *)(arg1 + 2) = *(s16 *)(arg0 + 2) % arg3;
    if (*(s16 *)(arg1 + 4) < 0) *(s16 *)(arg1 + 4) = (s16)arg2;
    if (*(s16 *)(arg1 + 6) < 0) *(s16 *)(arg1 + 6) = (s16)arg3;
}

extern s32 Texture_LoadBlock(u8 *);
void func_81803868(u8 *arg0, void *arg1, void *arg2) {
    Texture_LoadBlock(arg0);
    func_81800020((f32)*(s16 *)((u8 *)arg1 + 0), (f32)*(s16 *)((u8 *)arg1 + 2), (f32)*(s16 *)((u8 *)arg1 + 4), (f32)*(s16 *)((u8 *)arg1 + 6), (s32)*(s16 *)((u8 *)arg2 + 0), (s32)*(s16 *)((u8 *)arg2 + 2), (f32)(*(s16 *)((u8 *)arg2 + 4) / *(s16 *)((u8 *)arg1 + 4)), (f32)(*(s16 *)((u8 *)arg2 + 6) / *(s16 *)((u8 *)arg1 + 6)));
}
void func_81803868_padding(void) {}

void WidgetTexture_DrawRecord(u8 *record, u8 *origin, f32 weight, s32 variant) {
    u8 *texture;
    u32 size;
    Rect818017A8 destination;
    Rect818017A8 source_rect;
    s32 height;
    s32 width;

    texture = WidgetTexture_GetDescriptor(record);
    size = (u32)func_8180128C(texture);
    destination = ((WidgetTextureRecord *)record)->dest; // PORT: typed
    source_rect = ((WidgetTextureRecord *)record)->source;
    func_81801854((u8 *)&destination, (u8 *)&destination, origin);
    width = Texture_GetWidth((u16 *)texture);
    height = Texture_GetHeight((u16 *)texture);
    func_818037A0((u8 *)&destination, (u8 *)&source_rect, width, height);
    WidgetTexture_ApplyStyle(((WidgetTextureRecord *)record)->styles[variant], weight);
    if (size <= 4096U) {
        func_81803868(texture, &destination, &source_rect);
    } else {
        Texture_Draw(destination.x, destination.y, texture, 0, 1);
    }
}

void func_81803A74(u8 *arg0, u8 *arg1, f32 arg2, s32 arg3) { WidgetTextureRecord *record = (WidgetTextureRecord *)arg0; while (record->archive >= 0) { WidgetTexture_DrawRecord((u8 *)record, arg1, arg2, arg3); record++; } } // PORT: typed records

s32 func_81803AE4(u16 arg0) {
    if (arg0 & 0x8000)
        return 1;
    if (arg0 & 0x4000)
        return -1;
    return 0;
}

void func_81803B18(void *arg0) {
    WidgetSelectionScript *script = arg0; // PORT: typed
    s32 i;

    if (script->nodes != NULL) {
        for (i = 0; i < script->count; i++) {
            if (script->nodes[i].texts != NULL) {
                func_81802E54((u8 *)script->nodes[i].texts);
            }
            if (script->nodes[i].textures != NULL) {
                func_81802DE8((u8 *)script->nodes[i].textures);
            }
        }
    }
}

u8 *WidgetSelection_GetValuePointer(void *arg0, void *state) {
    WidgetSelectionScript *script = arg0;
    u8 *value;

    if (script->nodes != NULL && script->valueOffset != 0) {
        value = Fragment4_StateField(state, script->valueOffset); // PORT: the offset is the N64 one
    } else {
        value = NULL;
    }
    return value;
}

s32 WidgetSelection_GetMask(void *arg0, void *state) {
    WidgetSelectionScript *script = arg0;
    s32 value;

    if (script->nodes != NULL && script->maskOffset != 0) {
        value = *(s32 *)Fragment4_StateField(state, script->maskOffset); // PORT: the offset is the N64 one
    } else {
        value = 0;
    }
    return value;
}

// PORT: in this file 1 << (n + 0x1F) is written ((n + 0x1F) & 0x1F), the MIPS shift: an entry's mask bit is bit n - 1
// (a count of 32 or more is undefined in C, and clang folded the tests to 0).
s32 func_81803C14(void *arg0, void *arg1) { // PORT: pointers (were s32)
    s32 mask;
    u8 *value;

    mask = WidgetSelection_GetMask((void *)arg0, (void *)arg1);
    value = WidgetSelection_GetValuePointer((void *)arg0, (void *)arg1);
    if (value == 0) return 0;
    if (mask == 0) return 0;
    if (*value >= 0x21) return 0;
    return ((1 << ((*value + 0x1F) & 0x1F)) & mask) != 0;
}

void WidgetSelection_ResetToDefault(void *script, void *state) {
    u8 *selection;

    selection = WidgetSelection_GetValuePointer(script, state);
    if (((WidgetSelectionScript *)script)->nodes != NULL) {
        *selection = ((WidgetSelectionScript *)script)->initial;
    }
}

f32 WidgetSelection_WrapAngle(f32 arg0) {
    f32 bound;
    f32 step;
    bound = D_81805F68;
    if (arg0 >= bound) {
        step = D_81805F6C;
        do {
            arg0 -= step;
        } while (arg0 >= bound);
    }
    bound = D_81805F70;
    step = D_81805F74;
    if (arg0 <= bound) {
        do {
            arg0 += step;
        } while (arg0 <= bound);
    }
    return arg0;
}


f32 WidgetSelection_AngleDifference(f32 from, f32 to) {
    return WidgetSelection_WrapAngle(WidgetSelection_WrapAngle(to) - WidgetSelection_WrapAngle(from));
}

/* mkdraft:func_81803D80 begin */
extern WidgetSelection_DirectionAngles D_81805D48;
// PORT: the data after the four angles: a debug string (0x81805D58), then three text styles (0x81805D70, 0x81805D8C,
// 0x81805DA8) that the menus' text records point at. Named so the lifter ends D_81805D48 at its four angles: grown
// over the styles as angles, their bytes came out word-swapped.
extern u8 D_81805D58[];
extern WidgetStyle D_81805D70[];
__attribute__((used)) static void *const sFragment4DataSplits[] = { D_81805D58, D_81805D70 };


s32 func_81803D80(void *arg0, s32 arg1, s32 arg2, s32 arg3) {
    WidgetSelectionScript *script = arg0; // PORT: typed
    s32 wrap;
    s32 mask;
    Vec2s origin;
    s32 next;
    s32 best;
    Vec2s delta;
    Vec2s center;
    s32 index;
    s32 i;
    f32 angle;
    WidgetSelection_DirectionAngles angles;
    f32 best_angle;
    f32 distance;
    f32 best_distance;
    WidgetSelectionNode *node;
    s32 pad0; // FAKE: unreferenced; together with pad1 it sets the 0xB0 frame and the
    s32 pad1; // FAKE: spill offsets of the locals above.

    // Bit 29 of the selected-node word: set when the menu grants free cursor movement.
    wrap = WIDGET_SELECTION_HIDE_MASKED(script->flags);
    mask = arg3;
    index = arg1;
    if (!wrap) {
        mask = 0;
    }
    while (1) {
        node = &script->nodes[index - 1];
        next = node->neighbors[arg2];
        if (next <= 0) {
            break;
        }
        index = next;
        if (!(mask & (1 << ((next + 0x1F) & 0x1F)))) {
            break;
        }
    }

    if (wrap && ((mask & (1 << ((index + 0x1F) & 0x1F))) || (arg1 == index))) {
        func_81801EC0((u8 *)&script->nodes[arg1 - 1].rect, (u8 *)&origin);
        best_angle = 100.0f;
        best = arg1;
        best_distance = D_81805F78;
        for (i = 1; i <= script->count; i++) {
            angles = D_81805D48;
            node = &script->nodes[i - 1];
            if ((i != arg1) && (!(mask & (1 << ((i + 0x1F) & 0x1F))))) {
                func_81801EC0((u8 *)&node->rect, (u8 *)&center);
                func_81801878((u8 *)&delta, (u8 *)&center, (u8 *)&origin);
                angle = WidgetSelection_AngleDifference(angles.angles[arg2], func_81801748(&delta));
                if (angle > 0.0f) {
                    angle = WidgetSelection_AngleDifference(angles.angles[arg2], func_81801748(&delta));
                } else {
                    angle = -WidgetSelection_AngleDifference(angles.angles[arg2], func_81801748(&delta));
                }
                // Distance measured from the currently best angle.
                if (angle > best_angle) {
                    distance = angle - best_angle;
                } else {
                    distance = -(angle - best_angle);
                }
                if (distance < D_81805F7C) {
                    distance = func_8180181C(&delta);
                    if (distance < best_distance) {
                        best_distance = distance;
                        best_angle = angle;
                        best = i;
                    }
                } else {
                    if (index) { // FAKE
                    }
                    if (angle < best_angle) {
                        best_angle = angle;
                        best = i;
                        best_distance = func_8180181C(&delta);
                    }
                }
            }
        }
        // 100.0f sentinel: no node passed the angle test.
        if (best_angle < D_81805F80) {
            index = best;
        }
    }
    // Bit 29 of the flags word: (word << 2) >> 31 is 0 or -1, and != 0 makes the
    // test a boolean. Splitting the shift from the sign comparison (rather than
    // comparing `word << 2` directly) yields the load in $t7 and the shift in $t9.
    return WIDGET_SELECTION_HIDE_MASKED(script->flags) && (mask & (1 << ((index + 0x1F) & 0x1F))) ? arg1 : index;
}
/* mkdraft:func_81803D80 end */

/* mkdraft:func_81804088 begin */
// Named bits in the selection script's flag word at offset 16.


// Returns the selection value reached by moving from the entry arg2 toward the
// direction picked by arg1 (0-3, an index into the four angles at D_81805D48).
// When bit 29 of the flag word at offset 16 is set, entries whose bit in the
// arg3 mask is set are skipped and a masked landing entry keeps arg2.
extern s32 func_81803D80(void *, s32, s32, s32);


s32 func_81804088(void *arg0, void *arg1) {
    WidgetSelectionScript *script = arg0; // PORT: typed
    s32 current_value;
    u16 buttons;
    WidgetSelectionNode *volatile entry;
    s32 mask;
    s32 selection;
    u8 *value;
    s32 result;
    s32 index;

    buttons = ((Fragment4StateView *)arg1)->unk_16;
    mask = WidgetSelection_GetMask(arg0, arg1);
    if (!func_81804A20(arg1)) {
        return 0;
    }
    selection = -1;
    if (script->nodes != NULL) {
        value = WidgetSelection_GetValuePointer(arg0, arg1);
        if (*value == 0 || script->count < *value) {
            *value = script->initial;
        }
        if (WIDGET_SELECTION_HIDE_MASKED(script->flags)) {
            if (*value < 0x20 && (mask & (1 << ((*value + 0x1F) & 0x1F)))) {
                *value = script->initial;
            }
        }
        // Selected entry. No statement in this function reads the pointer.
        entry = &script->nodes[*value - 1];
        switch (func_81803AE4(buttons)) {
        case 1:
            if (script->callback != NULL) {
                if (mask & (1 << ((*value + 0x1F) & 0x1F))) {
                    Audio_PlayCue(5);
                } else {
                    script->callback(arg1, *value);
                }
            }
            return *value;
        case -1:
            if (script->callback != NULL) {
                script->callback(arg1, -1);
            }
            return -1;
        }
        current_value = *value;
        if (buttons & 0x800) {
            selection = 0;
        } else if (buttons & 0x400) {
            selection = 1;
        } else if (buttons & 0x200) {
            selection = 2;
        } else if (buttons & 0x100) {
            selection = 3;
        }
        if (selection >= 0) {
            result = func_81803D80(arg0, current_value, selection, mask);
            if (result != *value) {
                Audio_PlayCue(1);
                *value = result;
            }
        }
        return 0;
    } else {
        index = func_81803AE4(buttons);
        if (index != 0) {
            if (script->callback != NULL) {
                script->callback(arg1, index);
            }
        }
        return index;
    }
}
/* mkdraft:func_81804088 end */

/* mkdraft:func_818042E4 begin */


// Draws a selection script's entries: the textures of every entry, then the texts, with the selected entry (when
// arg4 is set and it is not masked) drawn last in variant 1. Masked entries use variant 2.
// PORT: rewritten over WidgetSelectionScript/WidgetSelectionNode (the N64 code walked 0x18-byte nodes).
void func_818042E4(void *arg0, u8 *arg1, void *arg2, f32 arg3, s32 arg4) {
    WidgetSelectionScript *script = arg0;
    WidgetSelectionNode *selected = NULL;
    s32 mask = 0;
    s32 i;
    u8 value;

    if (script->nodes == NULL) {
        return;
    }
    if (arg2 != NULL) {
        value = *WidgetSelection_GetValuePointer(arg0, arg2);
        mask = WidgetSelection_GetMask(arg0, arg2);
        if (value == 0 || script->count < value) {
            value = script->initial;
        }
        if (arg4 != 0 && (value >= 0x20 || !((1 << ((value + 0x1F) & 0x1F)) & mask))) {
            selected = &script->nodes[value - 1];
        }
    }
    for (i = 1; i <= script->count; i++) {
        WidgetSelectionNode *node = &script->nodes[i - 1];
        if (node != selected && node->textures != NULL) {
            func_81803A74((u8 *)node->textures, arg1, arg3, ((1 << ((i + 0x1F) & 0x1F)) & mask) ? 2 : 0);
        }
    }
    if (selected != NULL && selected->textures != NULL) {
        func_81803A74((u8 *)selected->textures, arg1, arg3, 1);
    }
    Font_ResetDrawState();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, (s32)(255.0f * arg3));
    for (i = 1; i <= script->count; i++) {
        WidgetSelectionNode *node = &script->nodes[i - 1];
        if (node != selected && node->texts != NULL) {
            WidgetText_DrawRecordList((u8 *)node->texts, arg1, arg3, ((1 << ((i + 0x1F) & 0x1F)) & mask) ? 2 : 0);
        }
    }
    if (selected != NULL && selected->texts != NULL) {
        WidgetText_DrawRecordList((u8 *)selected->texts, arg1, arg3, 1);
    }
    Font_EndDraw();
}
/* mkdraft:func_818042E4 end */

extern void Ui_DrawAnimatedTextureMarker(s16, s16);
extern void Ui_DrawTextureMarker(s32, s32);
extern void Ui_DrawGoldCorners(s32 arg0, s32 arg1, s32 arg2, s32 arg3); // PORT: as defined in src/4AC10.c
extern void Ui_DrawSelectionCorners(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4, u8 arg5, u8 arg6, s32 arg7); // PORT: as defined in src/4AC10.c
void WidgetSelection_DrawMarker(void *arg0, void *origin, s32 selected, f32 weight, s32 active) {
    WidgetSelectionScript *script = arg0; // PORT: typed
    Rect818017A8 rect;

    if (script->nodes != NULL) {
        rect = script->nodes[selected - 1].rect;
        func_81801854((u8 *)&rect, (u8 *)&rect, origin);
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255.0f * weight);
        if (WIDGET_SELECTION_MARKER_ICON(script->flags)) {
            if (active) {
                Ui_DrawAnimatedTextureMarker(rect.x, rect.y);
            } else {
                Ui_DrawTextureMarker(rect.x, rect.y);
            }
        } else {
            if (active) {
                Ui_DrawGoldCorners(rect.x, rect.y, rect.w, rect.h);
            } else {
                Ui_DrawSelectionCorners(rect.x, rect.y, rect.w, rect.h, 150, 150, 90, 0);
            }
        }
    }
}
