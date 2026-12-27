#include "global.h"
#include "geo_camera.h" // PORT: SceneDirectionalLight, the camera
#include "fragment67.h"
#include "memmap.h" // PORT: Port_CallBlobEntry
#include "40600.h"
#include "geo.h"

typedef struct {
    u8 r, g, b, a;
} Fragment67Color;

extern s16 D_82919D2E;
extern s16 D_82919D30;
s32 func_829057F0(s32 arg0, SceneDirectionalLight *arg1) {
    if (arg0 == 2) {
        ((SceneDirectionalLight *)arg1)->color.r = 0xFF;
        ((SceneDirectionalLight *)arg1)->color.g = 0xFF;
        ((SceneDirectionalLight *)arg1)->color.b = 0xFF;
        ((SceneDirectionalLight *)arg1)->pitch = D_82919D2E + 0x2000;
        ((SceneDirectionalLight *)arg1)->yaw = D_82919D30 + 0x2000;
    }
    return 0;
}


// PORT: Vec3f_CalculateDistanceAngles is declared in 229E0.h
extern s32 D_82919D24;
extern u8 D_82919DD0[];
extern u8 D_829120C0[];
extern void Vec3f_CalculateDistanceAngles(S1_Vec3f *arg0, S1_Vec3f *arg1, f32 *arg2, s16 *arg3, s16 *arg4); // PORT: as defined in src/36300.c

// D_829120C0 holds 12-byte rows of three 4-byte colors, indexed by D_82919D24, and
// D_82919DD0 holds three 4-byte tints (func_82906170 resets them to white). This writes the
// row's first color into arg1, scaled by the first tint unless that tint is white.
s32 func_82905830(s32 arg0, SceneDirectionalLight *arg1) {
    s16 pad0;
    s16 pad1;
    s16 pad2;
    f32 sp30; // PORT: the distance Vec3f_CalculateDistanceAngles stores (was s16, which the f32 store overran)
    s16 sp2E;
    s16 sp2C;

    if (arg0 == 0) {
        ((SceneDirectionalLight *)arg1)->color.r = D_829120C0[D_82919D24 * 12];
        ((SceneDirectionalLight *)arg1)->color.g = D_829120C0[D_82919D24 * 12 + 1];
        ((SceneDirectionalLight *)arg1)->color.b = D_829120C0[D_82919D24 * 12 + 2];
    }
    if (arg0 == 2) {
        if ((((Color_RGBA8 *)D_82919DD0)->r & ((Color_RGBA8 *)D_82919DD0)->g &
             ((Color_RGBA8 *)D_82919DD0)->b) == 0xFF) {
            ((SceneDirectionalLight *)arg1)->color.r = D_829120C0[D_82919D24 * 12];
            ((SceneDirectionalLight *)arg1)->color.g = D_829120C0[D_82919D24 * 12 + 1];
            ((SceneDirectionalLight *)arg1)->color.b = D_829120C0[D_82919D24 * 12 + 2];
        } else {
            ((SceneDirectionalLight *)arg1)->color.r = (((Color_RGBA8 *)D_82919DD0)->r * D_829120C0[D_82919D24 * 12]) / 255;
            ((SceneDirectionalLight *)arg1)->color.g = (((Color_RGBA8 *)D_82919DD0)->g * D_829120C0[D_82919D24 * 12 + 1]) / 255;
            ((SceneDirectionalLight *)arg1)->color.b = (((Color_RGBA8 *)D_82919DD0)->b * D_829120C0[D_82919D24 * 12 + 2]) / 255;
        }
        Vec3f_CalculateDistanceAngles(&((S1_unk_D_86002F34_00C *)((void *)D_80094908))->unk_60.at, &((S1_unk_D_86002F34_00C *)((void *)D_80094908))->unk_60.eye, /* PORT: typed (N64 +0xB4 / +0xA8) */ &sp30, &sp2E, &sp2C);
        ((SceneDirectionalLight *)arg1)->pitch = sp2E + 0x2000;
        ((SceneDirectionalLight *)arg1)->yaw = sp2C - 0x2000;
    }
    return 0;
}

/* mkdraft:func_82905A88 begin */

// PORT: Vec3f_CalculateDistanceAngles is declared in 229E0.h
extern s32 D_82919D24;
extern u8 D_82919DD0[];
extern u8 D_829120C0[];
extern void Vec3f_CalculateDistanceAngles(S1_Vec3f *arg0, S1_Vec3f *arg1, f32 *arg2, s16 *arg3, s16 *arg4); // PORT: as defined in src/36300.c

// Second color of D_829120C0's 12-byte row for D_82919D24, scaled by the second tint in
// D_82919DD0 unless that tint is white, then writes the second anchored screen point.


s32 func_82905A88(s32 arg0, SceneDirectionalLight *arg1) {
    // FAKE: the three pads are unused. Together with the three temporaries below they make the
    // 12-byte s16 block IDO places at 0x2C..0x37, which puts sp30/sp2E/sp2C at 0x30/0x2E/0x2C.
    // Diff score 27 without them (only the three stack offsets differ).
    s16 pad0;
    s16 pad1;
    s16 pad2;
    f32 sp30; // PORT: the distance Vec3f_CalculateDistanceAngles stores (was s16, which the f32 store overran)
    s16 sp2E;
    s16 sp2C;

    if (arg0 == 0) {
        ((SceneDirectionalLight *)arg1)->color.r = D_829120C0[D_82919D24 * 12 + 4];
        ((SceneDirectionalLight *)arg1)->color.g = D_829120C0[D_82919D24 * 12 + 5];
        ((SceneDirectionalLight *)arg1)->color.b = D_829120C0[D_82919D24 * 12 + 6];
    }
    if (arg0 == 2) {
        if ((((Color_RGBA8 *)(D_82919DD0 + 4))->r & ((Color_RGBA8 *)(D_82919DD0 + 4))->g &
             ((Color_RGBA8 *)(D_82919DD0 + 4))->b) == 0xFF) {
            ((SceneDirectionalLight *)arg1)->color.r = D_829120C0[D_82919D24 * 12 + 4];
            ((SceneDirectionalLight *)arg1)->color.g = D_829120C0[D_82919D24 * 12 + 5];
            ((SceneDirectionalLight *)arg1)->color.b = D_829120C0[D_82919D24 * 12 + 6];
        } else {
            ((SceneDirectionalLight *)arg1)->color.r = (((Color_RGBA8 *)(D_82919DD0 + 4))->r * D_829120C0[D_82919D24 * 12 + 4]) / 255;
            ((SceneDirectionalLight *)arg1)->color.g = (((Color_RGBA8 *)(D_82919DD0 + 4))->g * D_829120C0[D_82919D24 * 12 + 5]) / 255;
            ((SceneDirectionalLight *)arg1)->color.b = (((Color_RGBA8 *)(D_82919DD0 + 4))->b * D_829120C0[D_82919D24 * 12 + 6]) / 255;
        }
        Vec3f_CalculateDistanceAngles(&((S1_unk_D_86002F34_00C *)((void *)D_80094908))->unk_60.at, &((S1_unk_D_86002F34_00C *)((void *)D_80094908))->unk_60.eye, /* PORT: typed (N64 +0xB4 / +0xA8) */ &sp30, &sp2E, &sp2C);
        ((SceneDirectionalLight *)arg1)->pitch = -0x2000 - sp2E;
        ((SceneDirectionalLight *)arg1)->yaw = sp2C + 0x6000;
    }
    return 0;
}
/* mkdraft:func_82905A88 end */

// func_82905830's color step for the row's third color (the ambient) and the third tint.
// PORT: arg1 is the ambient light node (S1_unk_D_86002F34_alt19, three color bytes; was written through
// SceneDirectionalLight, whose color bytes are named in reverse on a little-endian host), as BattleStage_AmbientLightCallback.
s32 func_82905CE4(s32 arg0, u8 *arg1) {
    if (arg0 == 0) {
        ((S1_unk_D_86002F34_alt19 *)arg1)->r = D_829120C0[D_82919D24 * 12 + 8];
        ((S1_unk_D_86002F34_alt19 *)arg1)->g = D_829120C0[D_82919D24 * 12 + 9];
        ((S1_unk_D_86002F34_alt19 *)arg1)->b = D_829120C0[D_82919D24 * 12 + 10];
    }
    if (arg0 == 2) {
        if ((((Color_RGBA8 *)(D_82919DD0 + 8))->r & ((Color_RGBA8 *)(D_82919DD0 + 8))->g &
             ((Color_RGBA8 *)(D_82919DD0 + 8))->b) == 0xFF) {
            ((S1_unk_D_86002F34_alt19 *)arg1)->r = D_829120C0[D_82919D24 * 12 + 8];
            ((S1_unk_D_86002F34_alt19 *)arg1)->g = D_829120C0[D_82919D24 * 12 + 9];
            ((S1_unk_D_86002F34_alt19 *)arg1)->b = D_829120C0[D_82919D24 * 12 + 10];
        } else {
            ((S1_unk_D_86002F34_alt19 *)arg1)->r = (((Color_RGBA8 *)(D_82919DD0 + 8))->r * D_829120C0[D_82919D24 * 12 + 8]) / 255;
            ((S1_unk_D_86002F34_alt19 *)arg1)->g = (((Color_RGBA8 *)(D_82919DD0 + 8))->g * D_829120C0[D_82919D24 * 12 + 9]) / 255;
            ((S1_unk_D_86002F34_alt19 *)arg1)->b = (((Color_RGBA8 *)(D_82919DD0 + 8))->b * D_829120C0[D_82919D24 * 12 + 10]) / 255;
        }
    }
    return 0;
}

s32 func_82905EE4(s32 arg0, u8 *arg1) {
    ((SceneDirectionalLight *)arg1)->color.r = 100;
    ((SceneDirectionalLight *)arg1)->color.g = 100;
    ((SceneDirectionalLight *)arg1)->color.b = 100;
    return 0;
}

// PORT: the switch node's selection through the host node (was a raw +0x1A: the host graph node is larger, so the
// selector was written into the node's pointers and Geo_NodeSwitchCase walked off its children)
s32 func_82905F00(s32 arg0, u8 *arg1) {
    S1_unk_D_86002F34_alt3 *node = (S1_unk_D_86002F34_alt3 *)arg1;

    if (arg0 == 0) {
        node->unk_1A = 0;
    }
    if (arg0 == 2) {
        if (gF67Champion.state >= 7) {
            node->unk_1A = 1;
        } else {
            node->unk_1A = 0;
        }
    }
    return 0;
}



s32 func_82905F40(s32 arg0) {
    u8 alpha;
    s32 r;
    s32 g;
    s32 b;
    s32 *p = &arg0; // FAKE: forces the narrow-parameter home store sw a0,0(sp)
    u16 v = arg0;
    r = (v >> 11) & 0x1F;
    g = (v >> 6) & 0x1F;
    b = (v >> 1) & 0x1F;
    alpha = ((Color_RGBA8 *)&D_80128C5C)->a;
    if (alpha) {
        r = (((((r * 8) + (r >> 2)) * (0xFF - alpha)) + (((Color_RGBA8 *)&D_80128C5C)->r * alpha)) / 255) >> 3;
        g = (((((g * 8) + (g >> 2)) * (0xFF - alpha)) + (((Color_RGBA8 *)&D_80128C5C)->g * alpha)) / 255) >> 3;
        b = (((((b * 8) + (b >> 2)) * (0xFF - alpha)) + (((Color_RGBA8 *)&D_80128C5C)->b * alpha)) / 255) >> 3;
    }
    return ((((r << 11) | (g << 6)) | (b << 1)) | 1) & 0xFFFF;
}

/* mkdraft:func_829060BC begin */
// PORT: D_800D0510 is declared in 229E0.h
// PORT: GfxImage_ClearDepthRectangle is declared in 229E0.h
extern void GfxImage_FillCurrent(void *, u16);
extern s32 func_82905F40(s32);

// PORT: the display list cursor is passed by address (was D_800D0510 by value, which the callee dereferenced as the cursor)
void func_829060BC(void) {
    s32 value = D_82919DC8;
    if (value == 0) {
        GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 0x140, 0xF0);
    } else if (value == -1) {
        GfxImage_FillCurrent(&D_800D0510, 1);
    } else if ((u32)value < 0x10000) {
        s32 converted = func_82905F40(value & 0xFFFF);
        GfxImage_FillCurrent(&D_800D0510, converted & 0xFFFF);
    } else {
        GfxImage_FillCurrent(&D_800D0510, 1);
    }
}
/* mkdraft:func_829060BC end */


void func_82906164(f32 arg0) {
    D_80128C54[1] = arg0;
}


void func_82906170(u8 arg0, u8 arg1, u8 arg2, u8 arg3) {
    u8 *ptr = (u8 *)&D_80128C5C;
    u8 *color = D_82919DD0;

    ptr[0] = arg0;
    ptr[1] = arg1;
    ptr[2] = arg2;
    // FAKE: the mask and the chained store below together select $t7 for 0xFF;
    // diff score 50 without either one.
    ptr[3] = arg3 & 0xFFFF;
    color[2] = 0xFF;
    color[1] = 0xFF;
    color[0] = 0xFF;
    color[6] = 0xFF;
    color[5] = 0xFF;
    color[10] = (color[4] = 0xFF);
    color[9] = 0xFF;
    color[8] = 0xFF;
}

extern void func_82906170(u8, u8, u8, u8);
// PORT: process_geo_layout is declared in 229E0.h

// PORT: arg2 is the stage file the archive loaded: a relocatable blob whose entry is MIPS code, which cannot run on the
// host (the decomp called it as arg2(0, 0) and arg2(1, 0)); Port_CallBlobEntry interprets it (as fragment46's func_8AE00CC8).
void func_829061CC(s32 arg0, void *arg1, void *arg2) {
    D_82919D24 = arg0;
    func_82906170(255, 255, 255, 0);
    func_82906164(1.0f);
    D_82919DC0 = (s32)Port_CallBlobEntry(arg2, 0, 0);
    D_82919DC4 = process_geo_layout(arg1, D_82912228);
    D_82919DC8 = (s32)Port_CallBlobEntry(arg2, 1, 0);
}

void func_82906264(void *arg0) { // PORT: the stage blob (see func_829061CC)
    D_82919DC0 = (s32)Port_CallBlobEntry(arg0, 0, 0);
    D_82919DC8 = (s32)Port_CallBlobEntry(arg0, 1, 0);
}
