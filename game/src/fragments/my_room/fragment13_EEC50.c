#include "global.h"
#include "enhancements/japanese_decor.h" // PORT: the Japanese My Room decorations
#include "DiaulosPort.h" // PORT: Port_StickClaim (analog to digital)
#include "controller.h"
#include "fragment13.h"
#include "47580.h"
#include "4CC20.h"
#include "fragments/menu_widget_library/fragment11.h"
#include "585D0.h"
#include "56F90.h"
#include "fragments/minigame_shared_math/fragment3.h"
#include "BF50.h"
#include "44E70.h"
#include "dp_intro.h"
#include "8470.h"
#include "fragments/my_room_decor/fragment87.h"
#include "36300.h"
#include "C180.h"
#include "6670.h"
#include "7A50.h"
#include "39C70.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 func_8004C4B0(s32);



/* Shared named constants precede this file's compiler-owned switch tables. */
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F00.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F04.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F08.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F0C.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F10.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F14.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F20.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F2C.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F38.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F40.s")
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/my_room/fragment13_EEC50/D_82408F78.s")


// PORT: D_82407370 is declared in fragment13.h

/* The item-pointer field repeats at the anchor record's 0x3C-byte stride. */
// PORT: D_824073A4[i].items is D_82407370[i].items (fragment13.h)


extern Gfx *D_800D0510;
void Fragment13_DrawClippedTextureRect(f32 arg0, f32 arg1, f32 arg2, f32 arg3, s16 arg4, s16 arg5, f32 arg6, f32 arg7) {
    f32 right;
    f32 bottom;
    // PORT: the screen's left and right edges: 0 and 320, or the widescreen picture's while MyRoom_BeginWide2D is on
    f32 left_edge = -(f32)gPortWide2DMargin;
    f32 right_edge = 320.0f + (f32)gPortWide2DMargin;
    if (arg2 < 0.0f || arg3 < 0.0f || arg0 > right_edge || arg1 > 240.0f) {
        return;
    }
    right = arg0 + arg2;
    if (right < left_edge) {
        return;
    }
    bottom = arg1 + arg3;
    if (bottom < 0.0f) {
        return;
    }
    if (arg0 < left_edge) {
        arg2 += arg0 - left_edge;
        arg4 -= (arg0 - left_edge) * arg6;
        arg0 = left_edge;
    }
    if (arg1 < 0.0f) {
        arg3 += arg1;
        arg5 -= arg1 * arg7;
        arg1 = 0.0f;
    }
    right = arg0 + arg2;
    if (right > right_edge) {
        arg2 -= right_edge - arg0;
        right = arg0 + arg2;
    }
    bottom = arg1 + arg3;
    if (bottom > 240.0f) {
        arg3 -= 240.0f - arg1;
        bottom = arg1 + arg3;
    }
    if (gPortWide2DMargin > 0) { // PORT: left of x 0 too (7A50.h)
        gSPPortTextureRectangle(D_800D0510++, ((s32)arg0) * 4, ((s32)arg1) * 4, ((s32)right) * 4, ((s32)bottom) * 4,
                                G_TX_RENDERTILE, arg4 * 32, arg5 * 32, (s16)(s32)(arg6 * 1024.0f),
                                (s16)(s32)(arg7 * 1024.0f));
        return;
    }
    gSPScisTextureRectangle(D_800D0510++, ((s32)arg0) * 4, ((s32)arg1) * 4,
                           ((s32)right) * 4, ((s32)bottom) * 4, G_TX_RENDERTILE,
                           arg4 * 32, arg5 * 32, (s16)(s32)(arg6 * 1024.0f),
                           (s16)(s32)(arg7 * 1024.0f));
}

// PORT: My Room in a widescreen picture. The original screen is a 4:3 backdrop (a band above and below the room view,
// a strip on each side of it) around a framed 3D view of the room; the 3D room already runs on past the 4:3 sides.
// While MyRoom_BeginWide2D is on, the backdrop and the frame run on to the picture's edges with the view: the bands
// get mirrored copies beside them, the side strips and the frame move out by the margin, and the view's scissor follows
// the frame. The texts and button pictures stay where they are. Nothing changes at 4:3.
s32 MyRoom_WideMargin(void) {
    return Port_WideMarginN64(); // N64 pixels beside the 4:3 frame, rounded up: 2D drawing is cut there
}

// How far the frame and the side strips move out: the exact margin rounded down (53 at 16:9), so the frame keeps the
// gap to the picture's edges it has at 4:3 (11 on the left and 9 on the right, 1/3 more each in 16:9).
s32 MyRoom_FrameShift(void) {
    return (s32)Port_WideMarginN64Exact();
}

void MyRoom_BeginWide2D(void) {
    s32 margin = MyRoom_WideMargin();
    if (margin > 0) {
        gDPPortNoCut(D_800D0510++);
        Gfx_SetWide2DMargin(margin, 320);
    }
}

void MyRoom_EndWide2D(void) {
    if (gPortWide2DMargin > 0) {
        Gfx_SetWide2DMargin(0, 0);
        gDPPortAnchorEnd(D_800D0510++);
    }
}

// The room view's scissor (x 13..307, y 39..200 at 4:3), widened with the frame. A 3D scene's scissor is stretched
// over the whole widescreen picture by the renderer (0..320 covers it all), so the widened 4:3-area x is mapped back
// into that 0..320 range, in quarter pixels.
void MyRoom_SetViewScissor(void) {
    f32 margin = Port_WideMarginN64Exact();
    s32 shift = MyRoom_FrameShift();
    f32 scale;
    s32 left;
    s32 right;

    if (shift <= 0) {
        Gfx_SetScissorRect(&D_800D0510, 13, 39, 294, 161);
        return;
    }
    scale = 320.0f / (320.0f + 2.0f * margin);
    left = (s32)(((13 - shift) + margin) * scale * 4.0f + 0.5f);
    right = (s32)(((307 + shift) + margin) * scale * 4.0f + 0.5f);
    gDPPipeSync(D_800D0510++);
    gDPSetScissorFrac(D_800D0510++, G_SC_NON_INTERLACE, left, 39 * 4, right, 200 * 4);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_82401000(void) {
    func_8004C4B0(0x3C);
    ResourceManager_LoadTextureFile(0x94);
    ResourceManager_LoadTextureFile(0x1E);
    ResourceManager_LoadTextureFile(0x21);
    ResourceManager_LoadTextureFile(0x1F);
    ResourceManager_LoadTextureFile(0xE7);
    ResourceManager_LoadTextureFile(0xE9);
    ResourceManager_LoadTextureFile(0xEA);
    ResourceManager_LoadTextureFile(0xE8);
    ResourceManager_LoadTextureFile(0xEB);
    ResourceManager_LoadTextureFile(0x12);
    D_82407840 = ResourceManager_GetTexture(0xEA, 6);
    D_82407848 = ResourceManager_GetTexture(0xE8, 0);
    D_82407838 = ResourceManager_GetTexture(0x1E, 0);
    D_8240783C = ResourceManager_GetTexture(0x1E, 1);
    D_82407830 = ResourceManager_GetTexture(0x94, 0);
    D_82407844 = ResourceManager_GetTexture(0xEA, 5);
    D_82407834 = ResourceManager_GetTexture(0xEA, 4);
    D_8240784C = ResourceManager_GetTexture(0xEA, 1);
    D_82407850 = ResourceManager_GetTexture(0xEA, 2);
    D_82407854 = ResourceManager_GetTexture(0xEA, 3);
    D_82407858 = ResourceManager_GetTexture(0xEA, 0);
    D_82407868 = ResourceManager_GetTexture(0xEB, 0);
    D_82407864 = ResourceManager_GetTexture(0xEB, 1);
    D_8240785C = ResourceManager_GetTexture(0xEB, 2);
    D_82407860 = ResourceManager_GetTexture(0xEB, 3);
}

extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: D_80094F50 is declared in a header
// PORT: D_80094DB8 is declared in a header
void func_82401198(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (arg2 < 4 || arg3 < 4) {
        return;
    }
    Texture_LoadBlock((void *)D_82407840);
    gSPDisplayList(D_800D0510++, D_80094E38);
    arg0 -= 2;
    arg1 -= 2;
    arg2 += 2;
    arg3 += 2;
    Fragment13_DrawClippedTextureRect(arg0, arg1, 4.0f, 4.0f, 0, 0, 1.0f, 1.0f);
    Fragment13_DrawClippedTextureRect((arg0 + arg2) - 4, arg1, 4.0f, 4.0f, 4, 0, 1.0f, 1.0f);
    Fragment13_DrawClippedTextureRect(arg0, (arg1 + arg3) - 4, 4.0f, 4.0f, 8, 0, 1.0f, 1.0f);
    Fragment13_DrawClippedTextureRect((arg0 + arg2) - 4, (arg1 + arg3) - 4, 4.0f, 4.0f, 0xC, 0, 1.0f, 1.0f);
    Fragment13_DrawClippedTextureRect(arg0, arg1 + 4, 4.0f, arg3 - 8, 0, 4, 1.0f, 0.0f);
    Fragment13_DrawClippedTextureRect(arg0 + 4, arg1, arg2 - 8, 4.0f, 4, 0, 0.0f, 1.0f);
    Fragment13_DrawClippedTextureRect((arg0 + arg2) - 4, arg1 + 4, 4.0f, arg3 - 8, 0xC, 0, 1.0f, 0.0f);
    Fragment13_DrawClippedTextureRect(arg0 + 4, (arg1 + arg3) - 4, arg2 - 8, 4.0f, 0xC, 0, 0.0f, 1.0f);
    gSPDisplayList(D_800D0510++, D_80094F50);
    gSPDisplayList(D_800D0510++, D_80094DB8);
    gDPSetRenderMode(D_800D0510++, 0x00504240, 0);
    Gfx_FillRectRgba(arg0 - 1, arg1 - 1, arg2 + 2, 6, 0, 0, 0, 0);
    Gfx_FillRectRgba(arg0 - 1, (arg1 + arg3) - 6, arg2 + 2, 6, 0, 0, 0, 0);
    Gfx_FillRectRgba(arg0 - 1, arg1 + 4, 6, arg3 - 8, 0, 0, 0, 0);
    Gfx_FillRectRgba((arg0 + arg2) - 5, arg1 + 4, 6, arg3 - 8, 0, 0, 0, 0);
}

void Fragment13_DrawTexturedPanelBorder(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (arg2 >= 4 && arg3 >= 4) {
        Texture_LoadBlock(D_82407844);
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0, 0x0F0A7008);
        Fragment13_DrawClippedTextureRect(arg0, arg1, 4.0f, 4.0f, 0, 0, 1.0f, 1.0f);
        Fragment13_DrawClippedTextureRect((arg0 + arg2) - 4, arg1, 4.0f, 4.0f, 4, 0, 1.0f, 1.0f);
        Fragment13_DrawClippedTextureRect(arg0, (arg1 + arg3) - 4, 4.0f, 4.0f, 0, 4, 1.0f, 1.0f);
        Fragment13_DrawClippedTextureRect((arg0 + arg2) - 4, (arg1 + arg3) - 4, 4.0f, 4.0f, 4, 4, 1.0f, 1.0f);
        Fragment13_DrawClippedTextureRect(arg0, arg1 + 4, 4.0f, arg3 - 8, 0, 4, 1.0f, 0.0f);
        Fragment13_DrawClippedTextureRect(arg0 + 4, arg1, arg2 - 8, 4.0f, 4, 0, 0.0f, 1.0f);
        Fragment13_DrawClippedTextureRect((arg0 + arg2) - 4, arg1 + 4, 4.0f, arg3 - 8, 4, 4, 1.0f, 0.0f);
        Fragment13_DrawClippedTextureRect(arg0 + 4, (arg1 + arg3) - 4, arg2 - 8, 4.0f, 4, 4, 0.0f, 1.0f);
        gSPDisplayList(D_800D0510++, D_80094F50);
    }
}

void Fragment13_DrawPanelCorners(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (arg2 >= 4 && arg3 >= 4) {
        arg2++;
        arg3++;
        Texture_LoadBlock(D_82407834);
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0, 0x0F0A7008);
        gDPSetEnvColor(D_800D0510++, 0xF8, 0xFF, 0x7C, 0xFF);
        gDPPipeSync(D_800D0510++);
        Fragment13_DrawClippedTextureRect((f32)arg0, (f32)arg1, 8.0f, 8.0f, 0, 0, 1.0f, 1.0f);
        Fragment13_DrawClippedTextureRect((f32)(arg0 + arg2 - 8), (f32)arg1, 8.0f, 8.0f, 8, 0, 1.0f, 1.0f);
        Fragment13_DrawClippedTextureRect((f32)arg0, (f32)(arg1 + arg3 - 8), 8.0f, 8.0f, 0, 8, 1.0f, 1.0f);
        Fragment13_DrawClippedTextureRect((f32)(arg0 + arg2 - 8), (f32)(arg1 + arg3 - 8), 8.0f, 8.0f, 8, 8, 1.0f, 1.0f);
        gSPDisplayList(D_800D0510++, D_80094F50);
    }
}

void Fragment13_DrawColoredPanelFill(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4) {
    Texture_LoadBlock(D_82407848);
    gSPDisplayList(D_800D0510++, D_80094E38);
    /* Preserve RGB bit positions and the original color-pack evaluation tree. */
    gDPSetColor(D_800D0510++, G_SETENVCOLOR, (_SHIFTL(arg4[1], 16, 8) | _SHIFTL(arg4[2], 8, 8) | _SHIFTL(arg4[0], 24, 8) | _SHIFTL(0xFF, 0, 8)));
    gDPSetRenderMode(D_800D0510++, 0, 0x0F0A4000);
    gSPScisTextureRectangle(D_800D0510++, arg0 * 4, arg1 * 4, (arg0 + arg2) * 4, (arg1 + arg3) * 4, G_TX_RENDERTILE, 0, 0, (u32)(65536.0f / (f32)arg2), 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

// PORT: func_8004C54C is declared in port_types.h
extern void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3);// PORT: as defined in game/src/4CC20.c
void func_82401DD4(void *arg0) { // PORT: the player name (was s32)
    s32 temp[32];
    void *value; // PORT: a pointer (was s32)
    Font_SetActive(4, 1);
    func_8004C54C(0x14, arg0);
    value = Text_FormatString(temp, 0x40, 0x3C, 0);
    Font_PrintfAligned(0xA0, 0x12, 1, (const char *)value);
}

extern Gfx *D_800D0510;
void func_82401E30(s32 arg0, s32 arg1) {
    gDPSetEnvColor(D_800D0510++, 0xAA, 0xAA, 0xFF, 0xFF);
    Texture_LoadBlock(D_82407838);
    Fragment13_DrawClippedTextureRect((f32)arg0, (f32)arg1, (f32)*(u16 *)D_82407838, (f32)*(u16 *)(D_82407838 + 2), 0, 0, 1.0f, 1.0f);
}

void func_82401F08(s32 arg0, s32 arg1) {
    gDPSetEnvColor(D_800D0510++, 0xAA, 0xFF, 0xAA, 0xFF);
    Texture_LoadBlock(D_8240783C);
    Fragment13_DrawClippedTextureRect((f32)arg0, (f32)arg1, (f32)*(u16 *)D_8240783C, (f32)*(u16 *)(D_8240783C + 2), 0, 0, 1.0f, 1.0f);
}

extern Gfx *D_800D0510;
void func_82401FE0(s32 arg0, s32 arg1) {
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
    Texture_LoadBlock(D_82407830);
    Fragment13_DrawClippedTextureRect((f32)arg0, (f32)arg1, (f32)*(u16 *)D_82407830, (f32)*(u16 *)(D_82407830 + 2), 0, 0, 1.0f, 1.0f);
}

// PORT: Text_GetString is declared in port_types.h
extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...);// PORT: as defined in game/src/47580.c
void Fragment13_DrawSelectionFooter(s32 arg0, void *arg1) {
    Gfx *packet;

    if (arg0) {
        Font_ResetDrawState();
        func_82401DD4(arg1);
        Font_EndDraw();
        return;
    }
    packet = D_800D0510++;
    gSPDisplayList(packet, D_80094E38);
    func_82401E30(28, 207);
    func_82401F08(240, 207);
    packet = D_800D0510++;
    gSPDisplayList(packet, D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(2, 1);
    Font_Printf(44, 209, Text_GetString(60, 3));
    Font_Printf(256, 209, Text_GetString(60, 5));
    Font_EndDraw();
}

extern void func_82401DD4(void *);
extern void func_82401F08(s32, s32);
// PORT: Text_GetString is declared in port_types.h
extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...);// PORT: as defined in game/src/47580.c
extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: D_80094F50 is declared in a header
void func_824021AC(s32 arg0, void *arg1) {
    if (arg0 != 0) {
        Font_ResetDrawState();
        func_82401DD4(arg1);
        Font_EndDraw();
        return;
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    func_82401F08(0xF0, 0xCF);
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(2, 1);
    Font_Printf(0x100, 0xD1, Text_GetString(0x3C, 5));
    Font_EndDraw();
}

extern void func_82401DD4(void *);
extern void func_82401FE0(s32, s32);
extern void func_82401E30(s32, s32);
extern void func_82401F08(s32, s32);
// PORT: Text_GetString is declared in port_types.h
extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...);// PORT: as defined in game/src/47580.c
extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: D_80094F50 is declared in a header
void func_8240227C(s32 arg0, void *arg1) {
    if (arg0 != 0) {
        Font_ResetDrawState();
        func_82401DD4(arg1);
        Font_EndDraw();
        return;
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    func_82401FE0(0x1F, 0xCD);
    func_82401E30(0x92, 0xCF);
    func_82401F08(0xF2, 0xCF);
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(2, 1);
    Font_Printf(0x35, 0xD1, Text_GetString(0x3C, 1));
    Font_Printf(0xA2, 0xD1, Text_GetString(0x3C, 2));
    Font_Printf(0x102, 0xD1, Text_GetString(0x3C, 0x41));
    Font_EndDraw();
}

extern Gfx * D_800D0510;
void Fragment13_DrawTintedPanel(void *context, s32 x_center, s32 y_center, u16 *size, void *selector, f32 amount, u8 *color) {
    f32 texture_scale;
    f32 blend;
    s32 width;
    s32 height;
    s32 x;
    s32 y;
    u8 red;
    u8 green;
    u8 blue;
    texture_scale = 1.0f + amount;
    blend = amount > 0.0f ? (amount > 1.0f ? 1.0f : amount) : 0.0f;
    width = size[0] * texture_scale;
    height = (size[1] - 3) * texture_scale;
    x = size[0] / 2 + x_center - width / 2;
    y = (size[1] - 3) / 2 + y_center - height / 2;
    if (func_81600DA8(context, selector)) {
        if (1.0f + amount < D_82408F04) {
            texture_scale = D_82408F04;
        }
        Texture_LoadBlock((u8 *)size);
        red = (u32)((f32)(u32)color[0] + (f32)(220 - color[0]) * blend);
        green = (u32)((f32)(u32)color[1] + (f32)(220 - color[1]) * blend);
        blue = (u32)((f32)(u32)color[2] + (f32)(220 - color[2]) * blend);
        gDPSetEnvColor(D_800D0510++, red, green, blue, 255);
        Fragment13_DrawClippedTextureRect(x, y, width, height, 0, 0, 1.0f / texture_scale, 1.0f / texture_scale);
    }
}

void func_824027F4(void *arg0, s32 x_center, s32 y_center, u16 *size, void *arg4, f32 amount) {
    f32 blend;
    f32 scale;
    s32 width;
    s32 height;
    s32 x;
    s32 y;

    scale = 1.0f + amount;
    // karodo: the clamped blend is computed as in the tinted sibling Fragment13_DrawTintedPanel but never used.
    if (amount > 0.0f) {
        if (amount > 1.0f) {
            blend = 1.0f;
        } else {
            blend = amount;
        }
    } else {
        blend = 0.0f;
    }
    width = size[0] * scale;
    height = size[1] * scale;
    x = size[0] / 2 + x_center - width / 2;
    y = (size[1] - 3) / 2 + y_center - height / 2;
    func_81600A34(arg0, arg4, 0, x, y, width, height);
}

void Fragment13_DrawSelectionHeader(s32 arg0, void *arg1) {
    Gfx *packet;

    if (!arg0) {
        return;
    }
    packet = D_800D0510++;
    gSPDisplayList(packet, D_80094E38);
    func_82401E30(31, 20);
    func_82401F08(241, 20);
    packet = D_800D0510++;
    gSPDisplayList(packet, D_80094F50);
    Font_ResetDrawState();
    func_82401DD4(arg1);
    Font_SetActive(2, 1);
    Font_Printf(47, 22, Text_GetString(60, 4));
    Font_Printf(257, 22, Text_GetString(60, 5));
    Font_EndDraw();
}

s32 func_824029E4(struct Fragment13GroupedList *arg0, s16 arg1) { // PORT: the list (was s32)
    if (arg1 < 0) {
        return 8;
    }
    return arg0->counts[arg1] + 1;
}

void *Fragment13_GetGroupedItemLabel(struct Fragment13GroupedList *arg0, s32 arg1, s16 arg2) {
    if (arg2 >= func_824029E4(arg0, (s16)arg1)) {
        return D_82408F00;
    } else if (arg1 < 0) {
        return Text_GetString(0x3C, arg2 + 6);
    } else if (func_824029E4(arg0, (s16)arg1) == arg2 + 1) {
        return Text_GetString(0x3C, 0x3D);
    } else {
        s16 label = D_82407370[arg1].items[(arg0->entries + arg0->starts[arg1])[arg2]].labelIndex;

        if (label >= JP_DECOR_ITEM) { // PORT: a Japanese decoration
            return (void *)Port_JpDecor_Name(label - JP_DECOR_ITEM);
        }
        return Text_GetString(0x3C, label);
    }
}

void Fragment13_DrawScrollIndicatorPanel(void *arg0, void *list, f32 selection, s16 group, f32 amount, s32 base_y, s32 show, s32 direction) {
    void *context = arg0;
    s32 y;
    s32 x;
    s32 index;
    f32 fraction;
    f32 pulse;
    f32 triangle;
    y = (s32)((f32)(base_y - 240) * amount + 240.0f);
    if (y < 241) {
        func_81600A34(context, (void *)3, 1, 90, y, 140, 24);
        if (show) {
            y = (s32)selection;
            fraction = selection - (f32)y;
            index = -(s32)*(u16 *)D_8240784C;
            x = (s32)((f32)(76 - index) * amount + (f32)index);
            index = y;
            pulse = fraction > 0.5f ? 1.0f - fraction : fraction;
            triangle = pulse;
            if (direction) {
                pulse = index > 0 ? 0.0f : -1.0f + fraction;
                func_824027F4(context, x, base_y + 2, (u16 *)D_8240784C, (void *)11, pulse);
                func_824027F4(context, (s32)(-90.0f * amount + 320.0f), base_y + 2, (u16 *)D_82407850, (void *)10,
                    index < func_824029E4(list, group) - 2 ? triangle :
                    index >= func_824029E4(list, group) ? D_82408F08 : -fraction);
            } else {
                pulse = index > 0 ? triangle : -1.0f + fraction;
                func_824027F4(context, x, base_y + 2, (u16 *)D_8240784C, (void *)11, pulse);
                func_824027F4(context, (s32)(-90.0f * amount + 320.0f), base_y + 2, (u16 *)D_82407850, (void *)10,
                    index < func_824029E4(list, group) - 2 ? 0.0f :
                    index >= func_824029E4(list, group) ? D_82408F0C : -fraction);
            }
        }
    }
}

extern Color_RGB8 D_82407870;
extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
// PORT: D_80094E38 is declared in a header
// PORT: D_80094F50 is declared in a header
extern Gfx * D_800D0510;
void Fragment13_DrawScrollingLabelPanel(void *context, void *list, f32 selection, s16 group, f32 amount, s32 base_y, s32 show, s32 direction) {
    s32 y;
    s32 x;
    s32 index;
    f32 fraction;
    Color_RGB8 tint;
    f32 pulse;
    s32 clip_y;
    s32 clip_height;
    f32 triangle;
    s32 text_y;
    tint = D_82407870;
    index = (s32)selection;
    fraction = selection - (f32)index;
    y = (s32)((f32)(base_y - 240) * amount + 240.0f);
    if (y < 241) {
        if (func_81600DA8((void *)context, (void *)3)) {
            func_82401198(90, y, 140, 22);
            clip_y = y + 2;
            clip_height = 222 - y;
            if (clip_y < 240 && clip_height >= 2) {
                Fragment13_DrawColoredPanelFill(92, clip_y, 134, 16, D_82407874);
                Gfx_SetScissorRect(&D_800D0510, 92, clip_y, 134, clip_height);
                Font_ResetDrawState();
                Font_SetActive(2, 1);
                text_y = y + 4;
                Font_PrintfAligned((s32)(160.0f - 140.0f * fraction), text_y, 1, (const char *)Fragment13_GetGroupedItemLabel(list, group, (s16)index));
                if (index < func_824029E4(list, group)) {
                    Font_PrintfAligned((s32)((1.0f - fraction) * 140.0f + 160.0f), text_y, 1, (const char *)Fragment13_GetGroupedItemLabel(list, group, (s16)(index + 1)));
                }
                Font_EndDraw();
                Gfx_SetScissorRect(&D_800D0510, 0, 0, 320, 240);
            }
        }
        if (show) {
            index = -(s32)*(u16 *)D_8240784C;
            x = (s32)((f32)(76 - index) * amount + (f32)index);
            index = (s32)selection;
            fraction = selection - (f32)index;
            pulse = fraction > 0.5f ? 1.0f - fraction : fraction;
            triangle = pulse;
            gSPDisplayList(D_800D0510++, D_80094E38);
            if (direction) {
                pulse = index > 0 ? 0.0f : -1.0f + fraction;
                Fragment13_DrawTintedPanel((void *)context, x, base_y + 2, (u16 *)D_8240784C, (void *)11, pulse, (u8 *)&tint);
                pulse = index < 6 ? triangle : index >= 7 ? D_82408F10 : -fraction;
                Fragment13_DrawTintedPanel((void *)context, (s32)(-90.0f * amount + 320.0f), base_y + 2, (u16 *)D_82407850, (void *)10, pulse, (u8 *)&tint);
            } else {
                pulse = index > 0 ? triangle : -1.0f + fraction;
                Fragment13_DrawTintedPanel((void *)context, x, base_y + 2, (u16 *)D_8240784C, (void *)11, pulse, (u8 *)&tint);
                pulse = index < 6 ? 0.0f : index >= 7 ? D_82408F14 : -fraction;
                Fragment13_DrawTintedPanel((void *)context, (s32)(-90.0f * amount + 320.0f), base_y + 2, (u16 *)D_82407850, (void *)10, pulse, (u8 *)&tint);
            }
            gSPDisplayList(D_800D0510++, D_80094F50);
        }
    }
}

// PORT: D_824073AA[i].count is D_82407370[i].count (fragment13.h)
void Fragment13_DrawPageIndicatorPanel(void *arg0, s32 group, f32 amount, s32 end, s32 start, f32 progress) {
    f32 pulse;
    f32 animated_y;
    s32 y;
    f32 position;
    f32 phase;
    f32 last_page;
    s32 pages;
    s32 columns = 5;
    f32 triangle;
    pages = (D_82407370[group].count + 4) / columns;
    last_page = (f32)(pages - 1);
    animated_y = -72.0f * amount + 240.0f;
    y = (s32)animated_y;
    position = (f32)(end / columns - start / columns) * progress + (f32)(start / columns);
    phase = position - (f32)(s32)position;
    pulse = phase > 0.5f ? 1.0f - phase : phase;
    triangle = pulse;
    if (y < 241) {
        func_81600A34(arg0, (void *)2, 1, 41, y, 242, 74);
        if (position >= 1.0f) {
            pulse = start < end ? 0.0f : triangle;
            func_824027F4(arg0, 35, y + 9, (u16 *)D_82407854, (void *)8, pulse);
        } else if (position >= 0.0f) {
            pulse = -1.0f + position;
            func_824027F4(arg0, 35, y + 9, (u16 *)D_82407854, (void *)8, pulse);
        }
        if (position < pages - 2) {
            pulse = start < end ? triangle : 0.0f;
            func_824027F4(arg0, 35, y + 37, (u16 *)D_82407858, (void *)9, pulse);
        } else if (position < last_page) {
            pulse = (last_page - position) + -1.0f;
            func_824027F4(arg0, 35, y + 37, (u16 *)D_82407858, (void *)9, pulse);
        }
    }
}

void func_82403624(void *arg0, void *arg1, s32 group, f32 amount, s32 end, s32 start, f32 progress) {
 extern s32 Fragment13_GetGroupedListItem(struct Fragment13GroupedList *, s32, s32);
 extern void func_82403C84(s32,s32,s32,s32,s32);
 extern u8 D_82407880[], D_82407884[];
 extern s32 func_824048A0(void *, s32);
 s32 base_y;
 s32 page;
 s32 y;
 s32 height;
 s32 col;
 s32 row;
 f32 position;
 f32 pulse;
 f32 phase;
 s32 pages;
 s32 item;
 s32 item_y;
 s32 mapped;
 s32 marked;
 s32 item_x;
 struct Fragment13GroupedList *list = (void *)((u8 *)arg1 + 0x54);
 y = (s32)(-70.0f * amount + 238.0f);
 pages = (*(s16 *)((u8 *)arg1 + group * 2 + 0x154) + 4) / 5;
 if (start >= *(s16 *)((u8 *)arg1 + group * 2 + 0x154)) start = ((s16 *)arg1)[group + 170];
 if (end >= list->counts[group]) end = list->counts[group];
 position = (f32)(end / 5 - start / 5) * progress + (f32)(start / 5);
 page = (s32)position;
 pulse = (f32)page;
 phase = position - pulse;
 pulse = phase > 0.5f ? 1.0f - phase : phase;
 phase = pulse;
 if (y < 240) {
  if (func_81600DA8((void *)arg0, (void *)2)) {
   height = 68;
   if (y + 72 > 240) height = 236 - y;
   if (height > 0) {
    func_82401198(41,y,242,74);
    Fragment13_DrawColoredPanelFill(43,y+2,236,height,D_82407880);
    Gfx_SetScissorRect(&D_800D0510,43,y+4,236,height);
    base_y = y + 11;
    for (col=0;col<5;col++) {
     for (row=page-1;row<(s32)position+2;row++) {
      item = row*5+col;
      if (item < 0 || item > list->counts[group]) continue;
      item_y = base_y + 47.0f * (row-position);
      if (item_y > 240) continue;
      item_x = col*44+53;
      Fragment13_DrawTexturedPanelBorder(item_x,item_y,40,40);
      mapped = Fragment13_GetGroupedListItem(list,group,item);
      marked = func_824048A0(arg1,item);
      func_82403C84(item_x+2,item_y+2,group,mapped,marked);
     }
    }
    Fragment13_DrawPanelCorners(53.0f+((f32)(end%5-start%5)*progress+(f32)(start%5))*44.0f,base_y,40,40);
    Gfx_SetScissorRect(&D_800D0510,0,0,320,240);
   }
  }
  gSPDisplayList(D_800D0510++,D_80094E38);
  gDPSetRenderMode(D_800D0510++,0,0x0F0A7008);
  if (position >= 1.0f) {
 pulse = start<end?0.0f:phase;
 Fragment13_DrawTintedPanel((void *)arg0,35,y+9,(u16 *)D_82407854,(void *)8,pulse,D_82407884);
 }
  else if (position >= 0.0f) {
 pulse = -1.0f+position;
 Fragment13_DrawTintedPanel((void *)arg0,35,y+9,(u16 *)D_82407854,(void *)8,pulse,D_82407884);
 }
  if (position < pages-2) Fragment13_DrawTintedPanel((void *)arg0,35,y+37,(u16 *)D_82407858,(void *)9,start<end?phase:0.0f,D_82407884);
  else if (position < (f32)(pages-1)) Fragment13_DrawTintedPanel((void *)arg0,35,y+37,(u16 *)D_82407858,(void *)9,((f32)(pages-1)-position)+-1.0f,D_82407884);
  gSPDisplayList(D_800D0510++,D_80094F50);
 }
}
/* mkdraft:func_82403C84 begin */
extern s32 Texture_GetWidth(u16 *);
extern s32 Texture_GetHeight(u16 *);
extern void Fragment13_DrawClippedTextureRect(f32 arg0, f32 arg1, f32 arg2, f32 arg3, s16 arg4, s16 arg5, f32 arg6, f32 arg7);
// PORT: D_80094EC0 is declared in a header


void func_82403C84(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    u32 size;
    void *assets[2]; // PORT: texture pointers (were s32)
    s32 i;

    size = 0;
    if (arg0 + 0x24 < 0) return;
    if (arg0 >= 0x141) return;
    if (arg1 + 0x24 < 0) return;
    if (arg1 >= 0xF1) return;
    if (arg1 < 0x64) return;
    if (arg3 >= 0 && arg3 < D_82407370[arg2].count) {
        assets[0] = ResourceManager_GetTexture(0xE7, Fragment13_ItemWord(&D_82407370[arg2].items[arg3], 1)); // PORT: N64 byte order
        assets[1] = ResourceManager_GetTexture(0xE9, Fragment13_ItemWord(&D_82407370[arg2].items[arg3], 2)); // PORT: N64 byte order
        if (D_82407370[arg2].items[arg3].labelIndex >= JP_DECOR_ITEM) { // PORT: a Japanese decoration's own pictures
            void *picture = Port_JapaneseDecor_Picture(0, Fragment13_ItemWord(&D_82407370[arg2].items[arg3], 1));
            void *palette = Port_JapaneseDecor_Picture(1, Fragment13_ItemWord(&D_82407370[arg2].items[arg3], 2));

            if (picture != NULL && palette != NULL) {
                assets[0] = picture;
                assets[1] = palette;
            }
        }
    } else {
        assets[0] = ResourceManager_GetTexture(0xE7, 7);
        assets[1] = ResourceManager_GetTexture(0xE9, 7);
    }
    for (i = 0; i < 2; i++) {
        s32 scale = 8;
        Texture_LoadMultiBlock(assets[i], size >> 3, i);
        switch (Texture_GetSize(assets[i])) {
        case 1:
            break;
        case 0:
            scale = 4;
            break;
        case 2:
            scale = 0x10;
            break;
        case 3:
            scale = 0x20;
            break;
        }
        size += (s32)((u32)scale * (u32)Texture_GetWidth(assets[i]) * (u32)Texture_GetHeight(assets[i])) / 8;
    }
    gSPDisplayList(D_800D0510++, D_80094EC0);
    if (arg4 != 0) {
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0x64);
    }
    Fragment13_DrawClippedTextureRect((f32)arg0, (f32)arg1, (f32)Texture_GetWidth(assets[0]), (f32)Texture_GetHeight(assets[0]), 0, 0, 1.0f, 1.0f);
    gSPDisplayList(D_800D0510++, D_80094F50);
}
/* mkdraft:func_82403C84 end */


// PORT: widescreen: the frame's outer edge is a soft (half transparent) texture border. The game draws the frame every
// frame over the backdrop it keeps in the frame buffer, so on the N64 the edge builds up to solid black within a few
// frames; beside the 4:3 frame the backdrop is drawn anew every frame (MyRoom_DrawWideBackdrop), where one pass left a
// grey edge that changed at the 4:3 sides. The frame is drawn a few more times there, cut to the margins (a 2D
// scissor is stretched over the whole widescreen picture, so the margins are 0..edge and 320-edge..320 of it).
void MyRoom_BuildUpFrameEdgeInMargins(void) {
    f32 margin = Port_WideMarginN64Exact();
    s32 shift = MyRoom_FrameShift();
    s32 edge;
    s32 side;
    s32 pass;

    if (gPortWide2DMargin <= 0 || shift <= 0) {
        return;
    }
    edge = (s32)(margin * 320.0f / (320.0f + 2.0f * margin) * 4.0f + 0.5f); // 10.2 (40.0 at 16:9)
    for (side = 0; side < 2; side++) {
        gDPPipeSync(D_800D0510++);
        if (side == 0) {
            gDPSetScissorFrac(D_800D0510++, G_SC_NON_INTERLACE, 0, 0, edge, 240 * 4);
        } else {
            gDPSetScissorFrac(D_800D0510++, G_SC_NON_INTERLACE, 320 * 4 - edge, 0, 320 * 4, 240 * 4);
        }
        for (pass = 0; pass < 7; pass++) {
            func_82401198(11 - shift, 37, 300 + 2 * shift, 167);
        }
    }
    Gfx_SetScissorRect(&D_800D0510, 0, 0, 320, 240);
}

// PORT: widescreen: the backdrop beside the 4:3 frame. The game draws its backdrop only when a part of it changes and
// keeps it in the frame buffer, but the renderer clears the margins beside the 4:3 frame every frame, so this part is
// drawn every frame, before the scene: the bands mirrored on each side of themselves (flag 1 of Texture_DrawChunked flips a
// picture), so they run on without a seam, and the side strips at the picture's edges, under the frame's sides.
// Everything here lies outside the 4:3 frame (the 2D clip is the margin's), so the N64 picture is not touched.
extern S1_unk_D_800A7440 D_800D0530; // the 2D clip (7A50.c)
void MyRoom_DrawWideBackdrop(void) {
    u8 *bands[2];
    s32 bandY[2];
    s32 i;
    s32 width;
    s32 shift;

    if (gPortWide2DMargin <= 0) {
        return;
    }
    bands[0] = D_8240785C;
    bandY[0] = 0;
    bands[1] = D_82407860;
    bandY[1] = 0xCA;
    shift = MyRoom_FrameShift();
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    // the 2D clip only (the renderer's scissor stays the whole screen): left margin, x below 0 (the clip's left side is
    // on the screen's edge, so it reaches the margin; the pictures there end at x -1), then the right one, from x 320
    GfxRect_SetBounds(&D_800D0530, 0, 0, 0, 239);
    for (i = 0; i < 2; i++) {
        if (bands[i] != NULL) {
            width = *(u16 *)bands[i];
            Texture_DrawFlipped(-width, bandY[i], bands[i], 0, 1, 0);
        }
    }
    if (D_82407868 != NULL) {
        Texture_Draw(-shift, 0x26, D_82407868, 0, 0);
    }
    GfxRect_SetBounds(&D_800D0530, 319, 0, 319, 239);
    for (i = 0; i < 2; i++) {
        if (bands[i] != NULL) {
            width = *(u16 *)bands[i];
            Texture_DrawFlipped(width, bandY[i], bands[i], 0, 1, 0);
        }
    }
    if (D_82407864 != NULL) {
        Texture_Draw(0x134 + shift, 0x26, D_82407864, 0, 0);
    }
    GfxRect_SetBounds(&D_800D0530, 0, 0, 319, 239);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

f32 func_82403F10(void) {
    s32 sp1C;

    sp1C = func_80008970();
    return ((f32) sp1C * 60.0f) / (f32) Display_GetRefreshRate();
}

extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: D_80094F50 is declared in a header
// PORT: Texture_Draw is declared in port_types.h
void func_82403F58(void) {
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    Texture_Draw(0, 0, D_8240785C, 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: D_80094F50 is declared in a header
// PORT: Texture_Draw is declared in port_types.h
void func_82404000(void) {
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    Texture_Draw(0, 0xCA, D_82407860, 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

void func_824040A8(void) {
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    Texture_Draw(0, 0x26, D_82407868, 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

void func_82404150(void) {
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    Texture_Draw(0x134, 0x26, D_82407864, 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

void func_824041F8(void) {
    func_82403F58();
    func_82404000();
    func_824040A8();
    func_82404150();
}

extern f32 (*D_8160BD08)(f32);
s32 func_82404230(void *arg0) {
    return (s32) (((f32) (-((s32) (*((s16 *) (6 + ((u8 *) arg0))))))) + (((f32) ((*((s16 *) (((u8 *) arg0) + 2))) - (-((s32) (*((s16 *) (((u8 *) arg0) + 6))))))) * D_8160BD08((*((f32 *) (((u8 *) arg0) + 0x1C))) / ((f32) 8))));
}

// PORT: Text_GetString is declared in port_types.h
extern s32 Text_CountLines(u8 *arg0);// PORT: as defined in game/src/47580.c
extern s32 Font_MeasureTextExtent(s32 font, s32 flags, const char *format, ...);// PORT: as defined in game/src/47580.c
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8240429C(u8 *arg0) {
    // PORT: the strings and images are kept as handles (Port_PtrToHandle) in their N64 4-byte slots
    *(u32 *)(arg0 + 8) = Port_PtrToHandle(Text_GetString(0x3C, 0x3E));
    *(u32 *)(arg0 + 0xC) = Port_PtrToHandle(Text_GetString(0x3C, 0x3F));
    *(u32 *)(arg0 + 0x10) = Port_PtrToHandle(Text_GetString(0x3C, 0x40));
    Text_CountLines(Port_HandleToPtr(*(u32 *)(arg0 + 8)));
    *(s16 *)(arg0 + 4) = Font_MeasureTextExtent(2, 1, Port_HandleToPtr(*(u32 *)(arg0 + 8)));
    *(u32 *)(arg0 + 0x14) = Port_PtrToHandle(ResourceManager_GetTexture(0x12, 3));
    *(u32 *)(arg0 + 0x18) = Port_PtrToHandle(ResourceManager_GetTexture(0x12, 2));
    *(s16 *)(arg0 + 4) = 0xAF;
    *(s16 *)(arg0 + 6) = 0x4C;
    *(s16 *)(arg0 + 0) = 0x48;
    *(s16 *)(arg0 + 2) = 0x40;
    *(u8 *)(arg0 + 0x21) = 0;
    *(s8 *)(arg0 + 0x20) = -1;
    *(f32 *)(arg0 + 0x1C) = 0.0f;
}

s32 func_82404360(u8 *arg0) {
    *(s8 *)(arg0 + 0x20) = -1;
    *(f32 *)(arg0 + 0x1C) = 0.0f;
    return 0;
}

s32 func_82404378(void *arg0)
{
  f32 new_var2;
  u8 *new_var;
  new_var2 = func_82403F10();
  *((f32 *) (((u8 *) arg0) + 0x1C)) = (f32) ((*((f32 *) (((u8 *) arg0) + 0x1C))) + new_var2);
  if ((*((f32 *) (((u8 *) arg0) + 0x1C))) >= 8.0f)
  {
    new_var = (u8 *) arg0;
    *((f32 *) (new_var + 0x1C)) = 8.0f;
    *((s8 *) (new_var + 0x21)) = 2;
    *((s8 *) (((u8 *) arg0) + 0x20)) = 0;
  }
  return 0;
}

s32 func_824043D8(void *arg0) {
    (*(f32 *)((u8 *)(arg0) + (0x1C))) = (f32) ((*(f32 *)((u8 *)(arg0) + (0x1C))) - func_82403F10());
    if ((*(f32 *)((u8 *)(arg0) + (0x1C))) <= 0.0f) {
        (*(f32 *)((u8 *)(arg0) + (0x1C))) = 0.0f;
        (*(s8 *)((u8 *)(arg0) + (0x21))) = 4;
    }
    return 0;
}

s32 func_82404430(u8 *arg0) {
    *(f32 *)(arg0 + 0x1C) = 0.0f;
    return 0;
}

/* Sound requests carry a sound word and, for contextual requests, a context. */
extern void Audio_PlayCue(s32, ...);
s32 Fragment13_HandleConfirmationInput(u8 *arg0) {
    s32 buttons;

    *(f32 *)(arg0 + 0x1C) = 8.0f;
    buttons = D_80087200->buttonsPressed;
    if ((buttons & 0x100) && *(s8 *)(arg0 + 0x20) <= 0) {
        Audio_PlayCue(1);
        *(s8 *)(arg0 + 0x20) = 1;
    } else if ((buttons & 0x200) && *(s8 *)(arg0 + 0x20) > 0) {
        Audio_PlayCue(1);
        *(s8 *)(arg0 + 0x20) = 0;
    } else if (buttons & 0x8000) {
        *(u8 *)(arg0 + 0x21) = 3;
        switch (*(s8 *)(arg0 + 0x20)) {
        case 0:
            Audio_PlayCue(0x14A);
            break;
        case 1:
            Audio_PlayCue(0x14);
            break;
        }
        Audio_PlayCue(0xAA);
        return 1;
    } else if (buttons & 0x4000) {
        *(s8 *)(arg0 + 0x20) = 2;
        Audio_PlayCue(3);
        Audio_PlayCue(0xAA);
        *(u8 *)(arg0 + 0x21) = 3;
    } else {
        return 0;
    }
    return 1;
}

s8 func_82404564(void *arg0) {
    u8 temp_v0;

    temp_v0 = (*(u8 *)((u8 *)(arg0) + (0x21)));
    if (temp_v0 != 0) {
        if (temp_v0 == 4) {
            (*(u8 *)((u8 *)(arg0) + (0x21))) = 0U;
            return (*(s8 *)((u8 *)(arg0) + (0x20)));
        }
        goto block_4;
    }
    (*(u8 *)((u8 *)(arg0) + (0x21))) = 1U;
    Audio_PlayCue(0xA9, arg0);
block_4:
    return -1;
}

void Fragment13_UpdateConfirmationDialog(u8 *arg0, void *arg1) {
    s32 result = 0;

    switch (arg0[0x21]) {
    case 1:
        result = func_82404378(arg0);
        break;
    case 2:
        result = Fragment13_HandleConfirmationInput(arg0);
        break;
    case 3:
        result = func_824043D8(arg0);
        break;
    case 0:
        result = func_82404360(arg0);
        break;
    case 4:
        result = func_82404430(arg0);
        break;
    }
    if (arg0[0x21] != 0 && arg0[0x21] != 4) {
        func_81600A34(arg1, arg0, result, *(s16 *)arg0, func_82404230(arg0),
                      *(s16 *)(arg0 + 4), *(s16 *)(arg0 + 6));
    }
}

extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
void Fragment13_DrawConfirmationDialog(struct Fragment13DialogView *arg0, void *arg1) {
    s32 x;
    s32 y;
    s32 width;
    s32 height;

    x = arg0->x;
    y = func_82404230(arg0);
    width = arg0->width;
    height = arg0->height;
    if (arg0->state != 0 && arg0->state != 4) {
        if (func_81600DA8(arg1, arg0)) {
            func_82401198(x, y, width, height);
            Fragment13_DrawColoredPanelFill(x + 2, y + 2, width - 6, height - 6, D_82408BB0);
            Gfx_SetScissorRect(&D_800D0510, x + 2, y + 2, width - 6, height);
            gSPDisplayList(D_800D0510++, D_80094E38);
            Texture_Draw(x + 25, y + 54, Port_HandleToPtr(arg0->selected == 0 ? arg0->leftImage : arg0->rightImage), 0, 0);
            Texture_Draw(x + 102, y + 54, Port_HandleToPtr(arg0->selected == 0 ? arg0->rightImage : arg0->leftImage), 0, 0);
            gSPDisplayList(D_800D0510++, D_80094F50);
            Font_ResetDrawState();
            Font_SetActive(2, 0);
            Font_SetLineHeight(14);
            Font_Printf(x + 10, y + 8, Port_HandleToPtr(arg0->title));
            Font_Printf(x + 43, y + 56, Port_HandleToPtr(arg0->leftLabel));
            Font_Printf(x + 120, y + 56, Port_HandleToPtr(arg0->rightLabel));
            Font_EndDraw();
            Gfx_SetScissorRect(&D_800D0510, 0, 0, 320, 240);
        }
    }
}

s32 func_824048A0(void *arg0, s32 arg1) {
    s32 temp_v0;

    temp_v0 = (*(s32 *)((u8 *)(arg0) + (0x1DC)));
    if ((temp_v0 == 4) && (arg1 == (*(s32 *)((u8 *)(arg0) + (0x1A8))))) {
        return 1;
    }
    if ((temp_v0 == 5) && (arg1 == (*(s32 *)((u8 *)(arg0) + (0x1A4))))) {
        return 1;
    }
    return 0;
}

void Fragment13_InitGroupedList(struct Fragment13GroupedList *arg0) {
    s32 index;
    s32 group;
    s32 item;

    /* Keep the body on its own source line for the original IDO schedule. */
    for (index = 0; index < 128; index++) {
        arg0->entries[index] = -1;
    }
    index = 0;
    for (group = 0; group < 8; group++) {
        arg0->counts[group] = 0;
        arg0->starts[group] = index;
        for (item = 0; item < D_82407370[group].count; item++) {
            arg0->entries[index] = item;
            index++;
            arg0->counts[group]++;
        }
        arg0->entries[index] = -1;
        index++;
    }
}

s32 Fragment13_GetGroupedListItem(struct Fragment13GroupedList *arg0, s32 group, s32 index) {
    if (arg0->counts[group] <= index) {
        return -1;
    }
    return (arg0->entries + arg0->starts[group])[index];
}


void Fragment13_InitAvailableGroupedList(struct Fragment13GroupedList *arg0, s32 handle) {
    s32 cursor = 0;
    s32 group;
    s32 item;
    struct Fragment13GroupItem *entry;

    for (group = 0; group < 8; group++) {
        arg0->counts[group] = 0;
        arg0->starts[group] = cursor;
        for (item = 0; item < D_82407370[group].count; item++) {
            entry = &D_82407370[group].items[item];
            if (entry->id == 0x2A4 || entry->id == 0x2AF || GbSave_TestEventFlag(handle, (u16)entry->id)) {
                arg0->entries[cursor] = item;
                cursor++;
                arg0->counts[group]++;
            }
        }
        arg0->entries[cursor] = -1;
        cursor++;
    }
}


s32 Fragment13_HasSelectionChanges(struct Fragment13GroupSelection *arg0) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (arg0->current[i] != arg0->previous[i]) {
            return 1;
        }
    }
    return 0;
}

extern u8 GbSave_GetRoomDecoration(s32, u8);

void Fragment13_LoadGroupSelections(struct Fragment13GroupSelection *arg0) {
    s32 group;
    s32 item;
    u8 value;

    for (group = 0; group < 8; group++) {
        value = GbSave_GetRoomDecoration(arg0->handle, D_82408F38[group]);
        arg0->current[group] = -1;
        for (item = 0; item < arg0->list.counts[group]; item++) {
            if (D_82407370[group].items[arg0->list.entries[arg0->list.starts[group] + item]].value == value) {
                arg0->current[group] = item;
                // PORT: the Clefairy and PIPPI posters are one value in the save: go on to the Japanese one if it was placed
                if (Port_JpDecor_Placed(arg0->handle, value) &&
                    D_82407370[group].items[arg0->list.entries[arg0->list.starts[group] + item]].labelIndex < JP_DECOR_ITEM) {
                    continue;
                }
                break;
            }
        }
    }
}

extern void RoomDecor_SetByCategory_fragment87(u8, u8, u8);

void Fragment13_ApplyGroupSelections(struct Fragment13GroupSelection *arg0) {
    s32 group;
    s32 itemIndex;
    struct Fragment13GroupItem *entry;
    s32 key;
    s32 value;

    GbPak_EnablePullShutdown(*((u8 *)arg0 + 0x193));
    for (group = 0; group < 8; group++) {
        value = D_82407370[group].defaultValue;
        key = D_82408F38[group];
        if (arg0->current[group] >= 0) {
            itemIndex = (arg0->list.entries + arg0->current[group])[arg0->list.starts[group]];
            entry = &D_82407370[group].items[itemIndex];
            if (GbSave_TestEventFlag(arg0->handle, (u16)entry->id)) {
                value = entry->value;
            } else if (key == 0 && entry->value == 2) {
                value = entry->value;
            } else if (key == 3 && entry->value == 16) {
                value = entry->value;
            }
            Port_JpDecor_SetPlaced(arg0->handle, entry->value, entry->labelIndex >= JP_DECOR_ITEM); // PORT
        }
        RoomDecor_SetByCategory_fragment87(*((u8 *)arg0 + 0x193), (u8)key, (u8)value);
    }
    func_81B00F78(*((u8 *)arg0 + 0x193));
    GbPak_DisablePullShutdown(*((u8 *)arg0 + 0x193));
    *(s32 *)((u8 *)arg0 + 0x210) = 1;
}

s32 func_82404DD8(u8 *arg0) {
    return func_81A00074(arg0 + 0x24C, *(s32 *)(arg0 + 0x190));
}

void func_82404E00(void *arg0, void *arg1, void *arg2, f32 arg3)
{
  f32 temp_fa1;
  f32 temp_fv0;
  f32 temp_fv1;
  f32 new_var;
 do { temp_fv0 = *((f32 *) (((u8 *) arg1) + 0)); *((f32 *) (((u8 *) arg0) + 0)) = (f32) ((((*((f32 *) (((u8 *) arg2) + 0))) - temp_fv0) * arg3) + temp_fv0); temp_fv1 = *((f32 *) (((u8 *) arg1) + 4)); new_var = arg3; *((f32 *) (((u8 *) arg0) + 4)) = (f32) ((((*((f32 *) (((u8 *) arg2) + 4))) - temp_fv1) * new_var) + temp_fv1); temp_fa1 = *((f32 *) (((u8 *) arg1) + 8)); *((f32 *) (((u8 *) arg0) + 8)) = (f32) ((((*((f32 *) (((u8 *) arg2) + 8))) - temp_fa1) * new_var) + temp_fa1); } while (0);
}

extern f32 (*D_8160BD1C)(f32);

void Fragment13_UpdateGroupTransition(void *arg0) {
    f32 factor;

    if ((*(s32 *)((u8 *)arg0 + 0x1DC)) != (*(s32 *)((u8 *)arg0 + 0x1E0))) {
        (*(f32 *)((u8 *)arg0 + 0x200)) += func_82403F10();
        if ((*(f32 *)((u8 *)arg0 + 0x200)) >= 20.0f) {
            (*(s32 *)((u8 *)arg0 + 0x1E0)) = (*(s32 *)((u8 *)arg0 + 0x1DC));
            (*(f32 *)((u8 *)arg0 + 0x200)) = 0.0f;
        }
    }
    factor = D_8160BD1C((*(f32 *)((u8 *)arg0 + 0x200)) / 20.0f);
    func_82404E00((u8 *)arg0 + 0x174, (u8 *)&D_82407370[(*(s32 *)((u8 *)arg0 + 0x1E0))] + 0x1C, (u8 *)&D_82407370[(*(s32 *)((u8 *)arg0 + 0x1DC))] + 0x1C, factor);
    func_82404E00((u8 *)arg0 + 0x180, (u8 *)&D_82407370[(*(s32 *)((u8 *)arg0 + 0x1E0))] + 0x28, (u8 *)&D_82407370[(*(s32 *)((u8 *)arg0 + 0x1DC))] + 0x28, factor);
}

void func_82404F64(void *arg0) {
    (*(u8 *)((u8 *)(&D_82408160) + (0))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x47)));
    (*(u8 *)((u8 *)(&D_82408160) + (1))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x48)));
    (*(u8 *)((u8 *)(&D_82408160) + (2))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x49)));
    (*(u8 *)((u8 *)(&D_82408168) + (0))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x4A)));
    (*(u8 *)((u8 *)(&D_82408168) + (1))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x4B)));
    (*(u8 *)((u8 *)(&D_82408168) + (2))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x4C)));
    (*(u8 *)((u8 *)(&D_82407DE8) + (0))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x4D)));
    (*(u8 *)((u8 *)(&D_82407DE8) + (1))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x4E)));
    (*(u8 *)((u8 *)(&D_82407DE8) + (2))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x4F)));
    (*(u8 *)((u8 *)(&D_82407DF0) + (0))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x50)));
    (*(u8 *)((u8 *)(&D_82407DF0) + (1))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x51)));
    (*(u8 *)((u8 *)(&D_82407DF0) + (2))) = (u8) (*(u8 *)((u8 *)(arg0) + (0x52)));
}

void func_82404FE8(s16 *arg0, s16 *arg1, void *arg2) {
    f32 temp_ft4;
    f32 temp_fv1;

    temp_fv1 = (*(f32 *)((u8 *)(arg2) + (0)));
    temp_ft4 = (*(f32 *)((u8 *)(arg2) + (8)));
    *arg0 = MathUtil_Atan2s(sqrtf((temp_fv1 * temp_fv1) + (temp_ft4 * temp_ft4)), (*(f32 *)((u8 *)(arg2) + (4))));
    *arg1 = MathUtil_Atan2s((*(f32 *)((u8 *)(arg2) + (8))), (*(f32 *)((u8 *)(arg2) + (0))));
}

// PORT: GbSave_ReadRtcTimeWithSavedOffset is declared in 585D0.h
void func_8240504C(void *arg0, s32 arg1) {
    *(f32 *)((u8 *)arg0 + 0) = 0.0f;
    if ((arg1 >= 0) && (arg1 < 4)) {
        GbSave_ReadRtcTimeWithSavedOffset((u8)arg1, (u8 *)arg0 + 4, (u8 *)arg0 + 6, (u8 *)arg0 + 7, (u8 *)arg0 + 8);
    }
}

/* mkdraft:func_824050A8 begin */


void func_824050A8(void *arg0, f32 arg1)
{
  u8 *clock = arg0;
  int hours_carry;
  s32 carry;
  f32 seconds_accum;
  s32 seconds_byte;
  s32 hours_byte;
  *((f32 *) clock) += func_82403F10() * arg1;
  seconds_accum = *((f32 *) clock);
  carry = ((s32) seconds_accum) / 60;
  *((f32 *) clock) = seconds_accum - ((f32) (carry * 60));
  clock[8] = clock[8] + carry;
  seconds_byte = clock[8];
  carry = seconds_byte / 60;
  clock[8] = seconds_byte - carry * 60;
  clock[7] = clock[7] + carry;
  hours_carry = clock[7] / 60;
  clock[7] -= hours_carry * 60;
  clock[6] = clock[6] + hours_carry;
  hours_byte = clock[6];
  carry = hours_byte / 24;
  clock[6] = hours_byte - carry * 24;
  *((u16 *) (clock + 4)) += carry;
  *((u16 *) (clock + 4)) %= 7;
}
/* mkdraft:func_824050A8 end */

void Fragment13_LerpRgb(void *arg0, void *arg1, void *arg2, f32 arg3) {
    u8 *dst = arg0;
    u8 *a = arg1;
    u8 *b = arg2;
    dst[0] = (u32)((f32)(u32)a[0] + (f32)(b[0] - a[0]) * arg3);
    dst[1] = (u32)((f32)(u32)a[1] + (f32)(b[1] - a[1]) * arg3);
    dst[2] = (u32)((f32)(u32)a[2] + (f32)(b[2] - a[2]) * arg3);
}

void func_82405494(void *arg0, void *arg1, void *arg2, f32 arg3)
{
  f32 temp_fa1;
  f32 temp_fv0;
  f32 temp_fv1;
  f32 new_var;
 do { temp_fv0 = *((f32 *) (((u8 *) arg1) + 0)); *((f32 *) (((u8 *) arg0) + 0)) = (f32) ((((*((f32 *) (((u8 *) arg2) + 0))) - temp_fv0) * arg3) + temp_fv0); temp_fv1 = *((f32 *) (((u8 *) arg1) + 4)); new_var = arg3; *((f32 *) (((u8 *) arg0) + 4)) = (f32) ((((*((f32 *) (((u8 *) arg2) + 4))) - temp_fv1) * new_var) + temp_fv1); temp_fa1 = *((f32 *) (((u8 *) arg1) + 8)); *((f32 *) (((u8 *) arg0) + 8)) = (f32) ((((*((f32 *) (((u8 *) arg2) + 8))) - temp_fa1) * new_var) + temp_fa1); } while (0);
}

extern void func_82405494(void *arg0, void *arg1, void *arg2, f32 arg3);
void func_824054E4(u8 *arg0, u8 *arg1, u8 *arg2, f32 arg3) {
    s32 i;
    for (i = 0; i < 0x20; i += 0x10) {
        Fragment13_LerpRgb(arg0 + i, arg1 + i, arg2 + i, arg3);
        func_82405494(arg0 + i + 4, arg1 + i + 4, arg2 + i + 4, arg3);
    }
    Fragment13_LerpRgb(arg0 + 0x20, arg1 + 0x20, arg2 + 0x20, arg3);
    Fragment13_LerpRgb(arg0 + 0x23, arg1 + 0x23, arg2 + 0x23, arg3);
    Fragment13_LerpRgb(arg0 + 0x26, arg1 + 0x26, arg2 + 0x26, arg3);
    Fragment13_LerpRgb(arg0 + 0x29, arg1 + 0x29, arg2 + 0x29, arg3);
    Fragment13_LerpRgb(arg0 + 0x2C, arg1 + 0x2C, arg2 + 0x2C, arg3);
    arg0[0x2F] = (u32)((f32)(u32)arg1[0x2F] + (f32)((s32)arg2[0x2F] - (s32)arg1[0x2F]) * arg3);
}


/* mkdraft:func_82405718 begin */


extern Fragment13ColorKeyframe D_82408F40[];
extern Fragment13ColorKeyframe D_82408F78[];


void func_82405718(void *dst, void *state) {
    Fragment13KeyframeColor *arg0 = dst;
    f32 frame_counter;
    s32 phase;
    s32 index;
    s32 blink;
    f32 total;
    Fragment13ColorKeyframe *node;
    Fragment13ColorKeyframe *base;
    Fragment13ColorKeyframe *end;
    f32 ratio;

    phase = ((u8 *) state)[6];
    frame_counter = *((f32 *) ((u8 *) state));
    total = (((((f32) ((u8 *) state)[8]) + (frame_counter / 60.0f)) / 60.0f) + ((f32) ((u8 *) state)[7])) / 60.0f;
    if (phase >= 22) {
        phase -= 24;
    }
    if ((((phase == D_82408F40[4].start) || (phase == D_82408F40[0].start)) && (((u8 *) state)[7] == 0)) && (((u8 *) state)[8] == 0)) {
        blink = (((s32) frame_counter) / 20) % 2;
        if (blink) {
            index = (phase == D_82408F40[4].start) ? 3 : 4;
            *arg0 = D_82408F40[index].color;
            return;
        }
    }
    // FAKE: these initializations share a line with `do` so that all three `la`
    // pseudo-ops carry one .loc line number. IDO's assembler reverses the addiu
    // halves of a run of `la` only while that number stays the same, and retail
    // emits base's addiu after node's and end's. node starts one 56-byte
    // keyframe before base, at D_82408F40.
    base = D_82408F78; node = (Fragment13ColorKeyframe *) ((u8 *) D_82408F78 - sizeof(Fragment13ColorKeyframe)); end = (Fragment13ColorKeyframe *) ((u8 *) D_82408F78 + (0x82409058 - 0x82408F78)); /* PORT: jtbl_82409058 is the end of D_82408F78 (no pointers: same layout on the host) */ do {
        if ((phase >= node->start) && (phase < node->end)) {
            *arg0 = node->color;
            return;
        }
        if ((node >= base) && (phase < node->start)) {
            ratio = (((((f32) phase) + total) - ((f32) (node - 1)->end))) / (((f32) (node->start - (node - 1)->end)));
            func_824054E4((u8 *) arg0, (u8 *) (node - 1), (u8 *) node, ratio); // port_lint: ok n64_offset (node - 1 is the previous keyframe element)
            return;
        }
        node++;
    } while (node != end);
}
/* mkdraft:func_82405718 end */

extern void GeoLight_SetPointLight(void *, void *, u8, u8, u8);
extern void GeoLight_SetDirection(void *, s16, s16);
// PORT: the light, ambient and clock-hand callbacks take typed graph nodes (geo layout D_82407570 attaches them to
// commands 0x14 directional light, 0x16 ambient light and 0x1F model part); they wrote N64 offsets 0x14..0x22.
void Fragment13_UpdateSceneLightNode(s32 arg0, void *arg1) {
    SceneDirectionalLight *light = arg1;
    u8 *data = light->node.unk_14;
    s32 kind;
    s16 vector[3];
    s16 pitch;
    s16 yaw;

    if (arg0 == 2) {
        light->color.a = 0;
        light->color.r = data[0x24];
        light->color.g = data[0x25];
        light->color.b = data[0x26];
        kind = data[6];
        if (kind >= 19 && kind < 22) {
            Vec3s_FromVec3f(vector, data + 0x28);
            GeoLight_SetPointLight(arg1, vector, 18, 0, 0);
        } else {
            func_82404FE8(&pitch, &yaw, data + 0x28);
            GeoLight_SetDirection(arg1, pitch, yaw);
        }
    }
}

void Fragment13_UpdateSceneDirectionalLightNode(s32 arg0, void *arg1) {
    SceneDirectionalLight *light = arg1;
    u8 *data = light->node.unk_14;
    s16 pitch;
    s16 yaw;

    if (arg0 == 2) {
        func_82404FE8(&pitch, &yaw, data + 0x38);
        light->pitch = pitch;
        light->yaw = yaw;
        light->color.a = 0;
        light->color.r = data[0x34];
        light->color.g = data[0x35];
        light->color.b = data[0x36];
    }
}

void func_82405A58(s32 arg0, void *arg1) {
    S1_unk_D_86002F34_alt19 *ambient = arg1;
    u8 *data = ambient->unk_00.unk_14;

    if (arg0 == 2) {
        ambient->r = data[0x44];
        ambient->g = data[0x45];
        ambient->b = data[0x46];
    }
}

void Fragment13_UpdateClockHourHand(s32 arg0, void *arg1) {
    S1_unk_D_86002F58_004_000 *hand = arg1;
    u8 *data = (u8 *)hand->unk_000.unk_14;
    s32 angle;

    if (arg0 == 2) {
        /* Preserve the integer angle and truncate before negating. */
        angle = (s32)((((f32)data[7] + *(f32 *)data / 60.0f) / 60.0f + (f32)data[6]) / 12.0f * 65535.0f);
        hand->unk_01E.z = -angle;
    }
}

void Fragment13_UpdateClockMinuteHand(s32 arg0, void *arg1) {
    S1_unk_D_86002F58_004_000 *hand = arg1;
    u8 *data = (u8 *)hand->unk_000.unk_14;
    f32 value;

    if (arg0 == 2) {
        /* The fractional term comes first in the original IDO expression. */
        value = (f32)data[8] / 60.0f + (f32)data[7];
        hand->unk_01E.z = (s16)(-(value * 65535.0f / 60.0f));
    }
}

void func_82405BAC(s32 arg0, void *arg1) {
    S1_unk_D_86002F58_004_000 *hand = arg1;
    u8 *ptr = (u8 *)hand->unk_000.unk_14;
    if (arg0 == 2) {
        f32 value = (f32)ptr[8];
        hand->unk_01E.z = (s16)(-(value * 65535.0f / 60.0f));
    }
}

extern Vec3f D_82408F20;
extern Vec3f D_82408F2C;

void Fragment13_ResetGroupCamera(struct Fragment13CameraState *arg0) {
    arg0->target = D_82407370[arg0->group].target;
    arg0->target.y = D_82408F2C.y;
    arg0->offsetX = arg0->target.x - D_82408F2C.x;
    arg0->offsetZ = arg0->target.z - D_82408F2C.z;
    if (arg0->offsetZ < D_82408BAC) {
        arg0->offsetZ = D_82408BAC;
    }
    if (arg0->offsetX < D_82408BA4) {
        arg0->offsetX = D_82408BA4;
    }
    if (D_82408BA8 < arg0->offsetZ) {
        arg0->offsetZ = D_82408BA8;
    }
    if (D_82408BA0 < arg0->offsetX) {
        arg0->offsetX = D_82408BA0;
    }
    arg0->eye = D_82408F20;
    arg0->eye.x += arg0->offsetX;
    arg0->eye.z += arg0->offsetZ;
}

void Fragment13_InitGroupState(struct Fragment13GroupState *arg0, s32 handle, void *arg2, s32 arg3) { // PORT: arg2 is the room model root
    s32 i;
    Vec3f *target;
    s32 info[4];
    Vec3f position;
    arg0->handle = handle;
    Fragment13_InitGroupedList(&arg0->list);
    Fragment13_InitAvailableGroupedList(&arg0->list, handle);
    arg0->eye = D_82408F20;
    target = &arg0->target;
    *target = D_82408F2C;
    GbSave_GetTrainerIdAndName(handle, (s32 *)info);
    HAL_Strcpy(arg0->name, (s8 *)info + 2);
    position = *target;
    arg0->group = arg0->previousGroup = Fragment13_FindNearestGroup(&position);
    arg0->offsetX = 0.0f;
    arg0->offsetZ = D_82408BAC;
    arg0->idle = 1;
    arg0->dirty = 0;
    arg0->state = 0;
    arg0->previousState = 0;
    arg0->timer = 0.0f;
    arg0->transition = 0.0f;
    arg0->selectionTimer = 0.0f;
    arg0->field18C = arg3;
    arg0->targetState = arg0->idle;
    arg0->field214 = Port_PtrToHandle(arg2); // PORT: a handle in the N64 4-byte slot (see Port_HandleToPtr)
    arg0->selected = -1;
    arg0->field1F4 = 0;
    /* The original counter-only loop is present at 0x82405E54-0x82405E60. */
    for (i = 0; i < 8; i++) {
    }
    Fragment13_LoadGroupSelections((struct Fragment13GroupSelection *)arg0);
    Cont_ResetInputModes();
    func_8240504C(arg0, handle);
    func_82405718((u8 *)arg0 + 0x24, arg0);
    func_8240429C(arg0->panel);
    for (i = 0; i < 8; i++) {
        arg0->previous[i] = arg0->current[i];
    }
}

extern Gfx *D_800D0510;
extern void GeoCamera_SetEyeAtUp(void *, f32, f32, f32, f32, f32, f32, u16);
// PORT: as defined in game/src/38A00.c (all six coordinates are f32; the s32 prototype matched the N64
// register convention, where the first three travel in a1..a3, and on the host passed float bits as integers)
extern void GeoCamera_SetPerspective(void *, f32, f32, f32);
extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
s32 func_82405EE0(s32 arg0, void *arg1) {
    void *record;

    record = ((S1_GraphNode *)arg1)->unk_14; // PORT: node data (was N64 +0x14)
    if (arg0 == 0) {
        return 1;
    }
    GeoCamera_SetEyeAtUp(arg1, *(f32 *)((u8 *)record + 0x174), *(f32 *)((u8 *)record + 0x178), *(f32 *)((u8 *)record + 0x17C), *(f32 *)((u8 *)record + 0x180), *(f32 *)((u8 *)record + 0x184), *(f32 *)((u8 *)record + 0x188), 0);
    GeoCamera_SetPerspective(arg1, 23.1f, 64.0f, 10000.0f);
    if (arg0 == 5) {
        Gfx_SetScissorRect(&D_800D0510, 0xD, 0x27, 0x126, 0xA1);
    }
    return 1;
}

s32 Fragment13_StepVectorToward(Vec3f *arg0, Vec3f *arg1, f32 step) {
    f32 dx, dy, dz;
    f32 distance;

    dx = arg1->x - arg0->x;
    dy = arg1->y - arg0->y;
    dz = arg1->z - arg0->z;
    distance = sqrtf(dx * dx + dy * dy + dz * dz);
    if (step < 0.0f || distance < step) {
        *arg0 = *arg1;
        return 0;
    }
    arg0->x = arg0->x + dx / distance * step;
    arg0->y = arg0->y + dy / distance * step;
    arg0->z = arg0->z + dz / distance * step;
    return 1;
}

/* mkdraft:func_82406060 begin */
extern s32 Fragment13_HasSelectionChanges(struct Fragment13GroupSelection *arg0);
// PORT: Fragment13_FindNearestGroup is declared in fragment13.h
// PORT: D_800CE050 is declared in a header

// Per-frame mover for one fragment-13 record. The mode buttons at
// D_800CE060+0xC re-target it (0x82404AE8 lookup, or a group selection through
// 0x82407170); otherwise the analog stick drives the x/z velocity at
// +0x1F8/+0x1FC, which is integrated, damped by 0.95 while +0x20C is set,
// clamped, and used to step the motion vectors at +0x174 and +0x180
// (0x82405F8C).
//
// D_800CE050, D_800CE060 and D_800CE070 are overlapping views of the same
// controller block (D_800CE060 is ControllerState[4]; D_800CE060 =
// D_800CE050 + 0x10, D_800CE070 = D_800CE050 + 0x20). Spelling one address
// through different bases keeps uopt from merging the loads, and the linked
// instruction bytes are the same for every spelling.


void func_82406060(void *arg0) {
#ifndef VERSION_JP
    s32 result;
#endif
    f32 time_scale;
    f32 x_step;
    f32 z_step;
    Vec3f position;
    Vec3f target_position;
    Vec3f target_velocity;
    // FAKE: declared, never referenced. Retail reserves 0x3C bytes of locals,
    // and without this word the 0x20 spill slot moves to 0x1C (score 28).
#ifndef VERSION_JP
    f32 pad_a;
#endif
    // FAKE: one base register for the four button tests, as retail's repeated
    // `lhu 6(v1)` does; testing D_800CE060+6 inline at each site scores 38.
    u16 *btns;

#ifndef VERSION_JP
    result = 0;
    x_step = 0.0f;
    z_step = 0.0f;
#endif
    btns = &D_800CE060[0].buttonsHeld; // PORT: typed (was D_800CE060 + 6)

    if (D_800CE060[0].buttonsRepeat & 0x4000) { // PORT: typed (was D_800CE060 + 0xC)
        // 0x82404AE8 loads the record through its argument (`move $a1,$a0;
        // lw $t6,0x194($a1)`), so the pointer has to be passed.
#ifdef VERSION_JP
        if (func_82404AE8(arg0) != 0) {
#else
        result = Fragment13_HasSelectionChanges(arg0);
        if (result != 0) {
#endif
            *((s32 *)((u8 *)arg0 + 0x1E4)) = 3;
        } else {
            *((s32 *)((u8 *)arg0 + 0x1E4)) = 4;
        }
        Audio_PlayCue(3);
#ifndef VERSION_JP
        result = 1;
#endif
    } else if (D_800CE060[0].buttonsRepeat & 0x8000) { // PORT: was D_800CE050 + 0x1C (a separate symbol on the host)
        position = *((Vec3f *)((u8 *)arg0 + 0x180));
#ifdef VERSION_JP
        *((s32 *)((u8 *)arg0 + 0x1DC)) = *((s32 *)((u8 *)arg0 + 0x1E0)) = func_82407170(&position);
#else
        result = Fragment13_FindNearestGroup(&position);
        *((s32 *)((u8 *)arg0 + 0x1E0)) = result;
        *((s32 *)((u8 *)arg0 + 0x1DC)) = result;
#endif
        *((s32 *)((u8 *)arg0 + 0x20C)) = 0;
        *((s32 *)((u8 *)arg0 + 0x1E4)) = 1;
        Cont_EnableStickAsDpad(D_80087200);
        Audio_PlayCue(2);
#ifdef VERSION_JP
    }

    {
#else
        result = 1;
    }

    if (result == 0) {
#endif
        Port_StickClaim(PORT_STICK_XY); // PORT: the stick moves the cursor here (analog to digital leaves it alone)
        // FAKE: D_800CE070+8 and D_800CE050+0x2C (same block, 0x10 apart) are
        // the analog X/Y inputs; the two bases keep the loads distinct.
        x_step = D_800CE060[0].stickXNorm * 0.015625f; // PORT: was D_800CE070 + 8
        z_step = 0.0f - (D_800CE060[0].stickYNorm * 0.015625f); // PORT: was D_800CE050 + 0x2C

        if ((*btns) & 0x800) {
            z_step = -1.0f;
        }
        if ((*btns) & 0x100) {
            x_step = 1.0f;
        }
        if ((*btns) & 0x400) {
            z_step = 1.0f;
        }
        if ((*btns) & 0x200) {
            x_step = -1.0f;
        }
    }

    if (x_step > 0.0f) {
        time_scale = x_step;
    } else {
        time_scale = -x_step;
    }
    if (time_scale > 0.5f ||
        (time_scale = (z_step > 0.0f ? z_step : -z_step), time_scale > 0.5f)) {
        *((s32 *)((u8 *)arg0 + 0x20C)) = 0;
    }

    *((f32 *)((u8 *)arg0 + 0x1FC)) = z_step * func_82403F10() * D_82408BB4 + *((f32 *)((u8 *)arg0 + 0x1FC));
    *((f32 *)((u8 *)arg0 + 0x1F8)) = x_step * func_82403F10() * D_82408BB4 + *((f32 *)((u8 *)arg0 + 0x1F8));

    if (*((s32 *)((u8 *)arg0 + 0x20C)) != 0) {
        // 0.95f is the value at 0x82409078 (asm .late_rodata 0x3F733333); the
        // literal emits into this object's .rodata at the same offset.
        z_step = 0.95f;
        *((f32 *)((u8 *)arg0 + 0x1FC)) =
            ((*((f32 *)((u8 *)arg0 + 0x1FC))) - D_82408BA8) * z_step + D_82408BA8;
        *((f32 *)((u8 *)arg0 + 0x1F8)) =
            *((f32 *)((u8 *)arg0 + 0x1F8)) * z_step;
    }

    if (*((f32 *)((u8 *)arg0 + 0x1FC)) < D_82408BAC) {
        *((f32 *)((u8 *)arg0 + 0x1FC)) = D_82408BAC;
    }
    if (*((f32 *)((u8 *)arg0 + 0x1F8)) < D_82408BA4) {
        *((f32 *)((u8 *)arg0 + 0x1F8)) = D_82408BA4;
    }
    if (*((f32 *)((u8 *)arg0 + 0x1FC)) > D_82408BA8) {
        *((f32 *)((u8 *)arg0 + 0x1FC)) = D_82408BA8;
    }
    if (*((f32 *)((u8 *)arg0 + 0x1F8)) > D_82408BA0) {
        *((f32 *)((u8 *)arg0 + 0x1F8)) = D_82408BA0;
    }

    target_position = D_82408F20;
    target_velocity = D_82408F2C;

    target_position.x += *((f32 *)((u8 *)arg0 + 0x1F8));
    target_position.z += *((f32 *)((u8 *)arg0 + 0x1FC));
    target_velocity.x += *((f32 *)((u8 *)arg0 + 0x1F8));
    target_velocity.z += *((f32 *)((u8 *)arg0 + 0x1FC));

    Fragment13_StepVectorToward((u8 *)arg0 + 0x174, &target_position, -1.0f);
    Fragment13_StepVectorToward((u8 *)arg0 + 0x180, &target_velocity, -1.0f);
}
/* mkdraft:func_82406060 end */

/* mkdraft:func_8240641C begin */
void func_8240641C(void *arg0) {
    struct Fragment13GroupState *state = arg0;
    u16 *buttons = &D_800CE060[0].buttonsRepeat;
#ifndef VERSION_JP
    s32 updated;
#endif
    s32 group;

#ifndef VERSION_JP
    updated = 0;
#endif
    if (*buttons & 0x4000) {
        state->state = 0;
        Cont_ResetInputModes();
        Fragment13_ResetGroupCamera(arg0);
        Audio_PlayCue(3);
#ifndef VERSION_JP
        updated = 1;
#endif
    } else if (*buttons & 0x8000) {
        group = state->group;
        if (state->list.counts[group] > 0) {
            state->state = 2;
            state->end = state->start = state->current[group];
            state->selected = state->current[group];
            Audio_PlayCue(2);
#ifndef VERSION_JP
            updated = 1;
#endif
        } else {
            Audio_PlayCue(5);
#ifndef VERSION_JP
            updated = 1;
#endif
        }
    }
    if (state->previousGroup == state->group) {
        state->timer = 0.0f;
#ifdef VERSION_JP
        {
#else
        if (updated == 0) {
#endif
            if (*buttons & 0x100) {
                group = state->group;
                if (group < 7) {
                    state->group = group + 1;
                    Audio_PlayCue(1);
                }
            }
            if (*buttons & 0x200) {
                group = state->group;
                if (group > 0) {
                    state->group = group - 1;
                    Audio_PlayCue(1);
                }
            }
        }
    }
    Fragment13_UpdateGroupTransition(arg0);
}
/* mkdraft:func_8240641C end */

extern void Audio_PlayCue(s32 arg0, ...);
extern s32 func_824048A0(void *arg0, s32 arg1);


void func_82406560(void *arg0)
{
  u8 *state = arg0;
  s32 page;
  s32 current;
  s32 value;
#ifndef VERSION_JP
  s32 changed = 0;
#endif
  ControllerState *controller = &D_800CE060[0]; // PORT: typed (was a byte pointer)
  if ((*((s32 *) (state + 0x1D4))) < 0)
  {
    *((s32 *) (state + 0x1D4)) = *((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154));
  }
  if (controller->buttonsRepeat & 0x4000)
  {
    *((s32 *) ((state + ((*((s32 *) (state + 0x1DC))) * 4)) + 0x194)) = *((s32 *) (state + 0x1F0));
    *((s32 *) (state + 0x1E4)) = 1;
    Cont_EnableStickAsDpad(D_80087200);
    Audio_PlayCue(3);
    return;
  }
  if ((*((s32 *) (state + 0x1D4))) != (*((s32 *) (state + 0x1D8))))
  {
    *((f32 *) (state + 0x208)) = func_82403F10() + (*((f32 *) (state + 0x208)));
    if ((*((f32 *) (state + 0x208))) >= 6.0f)
    {
      *((f32 *) (state + 0x208)) = 0.0f;
      *((s32 *) (state + 0x1D8)) = *((s32 *) (state + 0x1D4));
    }
  }
  else
  {
    page = (*((s32 *) (state + 0x1D4))) / 5;
    value = ((*((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154))) + 5) / 5;
    current = *((s32 *) (state + 0x1D4));
    if (((*((s32 *) (state + 0x1D4))) > 0) && (controller->buttonsRepeat & 0x200))
    {
      current--;
#ifndef VERSION_JP
      // FAKE: empty statement present only for register allocation; without it the
      // candidate scores 210.
      if (!state)
      {
      }
#endif
      if (current > ((*((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154))) - 1))
      {
        current = (*((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154))) - 1;
      }
    }
    else
      if (((*((s32 *) (state + 0x1D4))) < ((value * 5) - 1)) && (controller->buttonsRepeat & 0x100))
    {
      current = *((s32 *) (state + 0x1D4));
      current = current + 1;
      if (current > (*((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154))))
      {
        current = *((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154));
      }
#ifndef VERSION_JP
      changed = 1;
#endif
    }
    else
      if ((page > 0) && (controller->buttonsRepeat & 0x800))
    {
      current = *((s32 *) (state + 0x1D4));
      current = current - 5;
#ifndef VERSION_JP
      changed = 1;
#endif
    }
    else
      if ((page < (value - 1)) && (controller->buttonsRepeat & 0x400))
    {
      current += 5;
#ifndef VERSION_JP
      changed = 1;
#endif
    }
    if (current > (*((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154))))
    {
      current = *((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154));
    }
    if (current != (*((s32 *) (state + 0x1D4))))
    {
      *((s32 *) (state + 0x1D8)) = *((s32 *) (state + 0x1D4));
      *((s32 *) (state + 0x1D4)) = current;
      *((f32 *) (state + 0x208)) = 0.0f;
      Audio_PlayCue(1);
    }
    else
      if ((controller->buttonsRepeat & 0x8000) && (!changed))
    {
      if ((func_824048A0(state, (*((s32 *) (state + 0x1D4)))) != 0) || ((*((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154))) < (*((s32 *) (state + 0x1D4)))))
      {
        Audio_PlayCue(5);
      }
      else
        if ((*((s32 *) (state + 0x1D4))) == (*((s16 *) (((u8 (*)[2]) ((u8 *) state))[*((s32 *) (state + 0x1DC))] + 0x154))))
      {
        Audio_PlayCue(0xB5);
        *((s32 *) (state + 0x1E4)) = 1;
        *((s32 *) ((state + ((*((s32 *) (state + 0x1DC))) * 4)) + 0x194)) = -1;
        Cont_EnableStickAsDpad(D_80087200);
      }
      else
      {
        Audio_PlayCue(0xB4);
        *((s32 *) (state + 0x1E4)) = 1;
        *((s32 *) ((state + ((*((s32 *) (state + 0x1DC))) * 4)) + 0x194)) = *((s32 *) (state + 0x1D4));
        *((s32 *) (state + 0x1F4)) = MathUtil_Random16() % 4;
        Cont_EnableStickAsDpad(D_80087200);
      }
    }
  }
  Fragment13_UpdateGroupTransition(state);
}

extern void Fragment13_DrawScrollIndicatorPanel(void *, void *, f32, s16, f32, s32, s32, s32);
extern void Fragment13_DrawPageIndicatorPanel(void *, s32, f32, s32, s32, f32);
void Fragment13_UpdateGroupListTransition(void *arg0, void *arg1) {
    f32 factor;

    factor = D_8160BD08(*(f32 *)((u8 *)arg0 + 0x204) / 10.0f);
    if (*(s32 *)((u8 *)arg0 + 0x1E4) == *(s32 *)((u8 *)arg0 + 0x1EC)) {
        *(f32 *)((u8 *)arg0 + 0x204) = func_82403F10() + *(f32 *)((u8 *)arg0 + 0x204);
        if (*(f32 *)((u8 *)arg0 + 0x204) >= 10.0f) {
            *(f32 *)((u8 *)arg0 + 0x204) = 10.0f;
        }
    } else {
        *(f32 *)((u8 *)arg0 + 0x204) = *(f32 *)((u8 *)arg0 + 0x204) - func_82403F10();
        if (*(f32 *)((u8 *)arg0 + 0x204) <= 0.0f) {
            *(f32 *)((u8 *)arg0 + 0x204) = 0.0f;
            if (*(s32 *)((u8 *)arg0 + 0x1EC) == 2 && *(s32 *)((u8 *)arg0 + 0x1E4) == 1) {
                Audio_PlayCue(0xAA);
            } else if (*(s32 *)((u8 *)arg0 + 0x1E4) == 2) {
                Audio_PlayCue(0xA9);
            }
            *(s32 *)((u8 *)arg0 + 0x1EC) = *(s32 *)((u8 *)arg0 + 0x1E4);
        }
    }
    switch (*(s32 *)((u8 *)arg0 + 0x1EC)) {
    case 0:
        return;
    case 1:
        Fragment13_DrawScrollIndicatorPanel(arg1, (u8 *)arg0 + 0x54, func_82407088(arg0), -1, factor, 184, 1,
                      *(s32 *)((u8 *)arg0 + 0x1E0) < *(s32 *)((u8 *)arg0 + 0x1DC));
        return;
    case 2:
        Fragment13_DrawPageIndicatorPanel(arg1, *(s32 *)((u8 *)arg0 + 0x1DC), factor, *(s32 *)((u8 *)arg0 + 0x1D4),
                      *(s32 *)((u8 *)arg0 + 0x1D8), *(f32 *)((u8 *)arg0 + 0x208) / 6.0f);
        Fragment13_DrawScrollIndicatorPanel(arg1, (u8 *)arg0 + 0x54, Fragment13_GetInterpolatedListPosition(arg0), (s16)(*(s32 *)((u8 *)arg0 + 0x1DC)),
                      factor, 154, 0, *(s32 *)((u8 *)arg0 + 0x1E0) < *(s32 *)((u8 *)arg0 + 0x1DC));
        return;
    }
}

extern void func_824050A8(void *, f32);
extern void func_82406560(void *);
void Fragment13_UpdateGroupScene(u8 *arg0, void *arg1) {
    s32 changed;
    u8 *dialog;

    changed = *(s32 *)(arg0 + 0x1E4) != *(s32 *)(arg0 + 0x1E8);
    func_824050A8(arg0, D_82408BB8 != 0 ? 1.0f : 3000.0f);
    func_82404F64(arg0);
    func_82405718(arg0 + 0x24, arg0);
    func_81600A34(arg1, (void *)1, 0, 0, 0, 320, 240);
    func_81600A34(arg1, (void *)4, changed, 0, 0, 320, 38);
    func_81600A34(arg1, (void *)5, changed, 0, 202, 320, 38);
    func_81600A34(arg1, (void *)7, changed, 0, 38, 12, 164);
    func_81600A34(arg1, (void *)6, changed, 308, 38, 12, 164);
    func_81600A34(arg1, Port_HandleToPtr(*(u32 *)(arg0 + 0x214)), 1, 11, 37, 300, 167); // PORT: handle
    switch (*(u32 *)(arg0 + 0x1E8) = *(u32 *)(arg0 + 0x1E4)) {
    case 0:
        func_82406060(arg0);
        break;
    case 1:
        func_8240641C(arg0);
        break;
    case 2:
        func_82406560(arg0);
        break;
    case 3:
        switch (func_82404564(arg0 + 0x228)) {
        case 0:
            Fragment13_ApplyGroupSelections((struct Fragment13GroupSelection *)arg0);
            *(u32 *)(arg0 + 0x1E4) = 4;
            Audio_PlayCue(0x14A);
            break;
        case 1:
            *(s32 *)(arg0 + 0x210) = 0;
            *(u32 *)(arg0 + 0x1E4) = 4;
            break;
        case 2:
            *(u32 *)(arg0 + 0x1E4) = 0;
            break;
        }
        break;
    case 4:
        return;
    }
    dialog = arg0 + 0x228;
    Fragment13_UpdateGroupListTransition(arg0, arg1);
    Fragment13_UpdateConfirmationDialog(dialog, arg1);
}

s32 func_82406CCC(u8 *arg0) {
    return *(s32 *)(arg0 + 0x1E4) == 4;
}

extern void Fragment13_DrawScrollingLabelPanel(void *, void *, f32, s16, f32, s32, s32, s32);
extern void func_82403624(void *, void *, s32, f32, s32, s32, f32);
void func_82406CDC(void *arg0, void *arg1) { f32 scale; s32 state; scale = D_8160BD08(*(f32 *)((u8 *)arg0 + 0x204) / 10.0f); state = *(s32 *)((u8 *)arg0 + 0x1EC); switch (state) { case 0: return; case 1: Fragment13_DrawScrollingLabelPanel(arg1, (u8 *)arg0 + 0x54, func_82407088(arg0), -1, scale, 0xB8, 1, *(s32 *)((u8 *)arg0 + 0x1E0) < *(s32 *)((u8 *)arg0 + 0x1DC)); return; case 2: func_82403624(arg1, arg0, *(s32 *)((u8 *)arg0 + 0x1DC), scale, *(s32 *)((u8 *)arg0 + 0x1D4), *(s32 *)((u8 *)arg0 + 0x1D8), *(f32 *)((u8 *)arg0 + 0x208) / 6.0f); Fragment13_DrawScrollingLabelPanel(arg1, (u8 *)arg0 + 0x54, Fragment13_GetInterpolatedListPosition(arg0), (s16)*(s32 *)((u8 *)arg0 + 0x1DC), scale, 0x9A, 0, *(s32 *)((u8 *)arg0 + 0x1E0) < *(s32 *)((u8 *)arg0 + 0x1DC)); return; } }

extern void GfxImage_ClearDepthRectangle(Gfx **, s32, s32, s32, s32);
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
void Fragment13_DrawGroupScene(u8 *arg0, void *arg1) {
    s32 full;

    full = func_81600DA8(arg1, (void *)1);
    // PORT: the backdrop, the header and the footer are drawn only on the frames where they change (a screen fade, a
    // new mode) and kept in the frame buffer afterwards: such a frame must be drawn even when frames are being skipped
    // (running fast, or catching up after a slow frame), or the picture keeps an older state of them for good (the
    // last fade-in step: a whitened header and footer)
    if (full || func_81600DA8(arg1, (void *)4) || func_81600DA8(arg1, (void *)5) || func_81600DA8(arg1, (void *)6) ||
        func_81600DA8(arg1, (void *)7)) {
        Port_MustDrawThisFrame();
    }
    if (full || func_81600DA8(arg1, (void *)4)) {
        func_82403F58();
        switch (*(s32 *)(arg0 + 0x1E4)) {
        case 0:
            func_8240227C(1, arg0 + 0x218);
            break;
        case 1:
            Fragment13_DrawSelectionFooter(1, arg0 + 0x218);
            break;
        case 2:
            Fragment13_DrawSelectionHeader(1, arg0 + 0x218);
            break;
        case 3:
            func_824021AC(1, arg0 + 0x218);
            break;
        }
    }
    if (full || func_81600DA8(arg1, (void *)5)) {
        func_82404000();
        switch (*(s32 *)(arg0 + 0x1E4)) {
        case 0:
            func_8240227C(0, arg0 + 0x218);
            break;
        case 1:
            Fragment13_DrawSelectionFooter(0, arg0 + 0x218);
            break;
        case 2:
            Fragment13_DrawSelectionHeader(0, arg0 + 0x218);
            break;
        case 3:
            func_824021AC(0, arg0 + 0x218);
            break;
        }
    }
    if (full || func_81600DA8(arg1, (void *)7)) {
        func_824040A8();
    }
    if (full || func_81600DA8(arg1, (void *)6)) {
        func_82404150();
    }
    if (func_81600DA8(arg1, Port_HandleToPtr(*(u32 *)(arg0 + 0x214)))) { // PORT: handle
        // PORT: widescreen: the view and its frame run on to the picture's edges (MyRoom_FrameShift, 0 at 4:3). The
        // depth clear stays 4:3: a fill rectangle's x can't go below 0, and the picture's depth is cleared each frame.
        GfxImage_ClearDepthRectangle(&D_800D0510, 13, 39, 294, 161);
        MyRoom_SetViewScissor();
        Geo_RenderRootNode(Port_HandleToPtr(*(u32 *)(arg0 + 0x214))); // PORT: handle
        Gfx_SetScissorRect(&D_800D0510, 0, 0, 320, 240);
        func_82401198(11 - MyRoom_FrameShift(), 37, 300 + 2 * MyRoom_FrameShift(), 167);
        MyRoom_BuildUpFrameEdgeInMargins(); // PORT: widescreen
    }
    func_82406CDC(arg0, arg1);
    Fragment13_DrawConfirmationDialog((void *)(arg0 + 0x228), arg1);
    func_81A0022C(arg0 + 0x24C);
}

extern f32 (*D_8160BD1C)(f32);
f32 func_82407088(void *arg0) {
    f32 factor;
    f32 start;
    factor = D_8160BD1C(*(f32 *)((u8 *)arg0 + 0x200) / 20.0f);
    start = (f32)*(s32 *)((u8 *)arg0 + 0x1E0);
    return ((f32)*(s32 *)((u8 *)arg0 + 0x1DC) - start) * factor + start;
}

extern f32 (*D_8160BD00)(f32);
f32 Fragment13_GetInterpolatedListPosition(void *arg0) {
    f32 factor;
    f32 base;
    s32 start;
    s32 end;
    s32 limit;
    struct Fragment13GroupState *state;

    state = arg0;
    factor = D_8160BD00(state->selectionTimer / 6.0f);
    end = state->end;
    start = state->start;
    limit = state->list.counts[state->group];
    if (start >= limit) {
        start = limit;
    }
    base = (f32)start;
    if (end >= limit) {
        end = limit;
    }
    return ((f32)end - base) * factor + base;
}

s32 Fragment13_FindNearestGroup(Vec3f *arg0) {
    s32 best = 100000000;
    s32 nearest = 0;
    s32 i;
    s32 distance;

    for (i = 0; i < 8; i++) {
        /* Inline terms retain the original two-at-a-time IDO loop. */
        distance = (s32)((arg0->x - D_82407370[i].x) * (arg0->x - D_82407370[i].x) + (arg0->z - D_82407370[i].z) * (arg0->z - D_82407370[i].z));
        if (distance < best) {
            best = distance;
            nearest = i;
        }
    }
    return nearest;
}

extern void func_824001C0(void *, s32 *, s32, s32, s32, void *);
void Fragment13_SyncSceneSelections(struct Fragment13GroupState *arg0, void *arg1, void *arg2) {
    s32 values[8];
    s32 i;

    for (i = 0; i < 8; i++) {
        values[i] = (arg0->list.entries + arg0->current[i])[arg0->list.starts[i]];
    }
    func_824001C0(arg1, values, arg0->group, (*(u8 *)((u8 *)arg0 + 6) >= 6 && *(u8 *)((u8 *)arg0 + 6) < 23), (arg0->state == 1 || arg0->state == 2), arg2);
}

