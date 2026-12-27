#ifndef _7A50_H_
#define _7A50_H_

#include "global.h"

typedef struct S1_unk_D_80068BB0 {
	/* 0x00 */ u16 fmt;
	/* 0x02 */ u16 size;
	/* 0x04 */ u16 width;
	/* 0x06 */ u16 height;
	/* 0x08 */ u8* img_p;
	/* 0x0C */ struct S1_unk_D_80068BB0* depth_p;
} S1_unk_D_80068BB0;

/* Function prototypes */
S1_unk_D_800A7440* GfxRect_SetBounds(S1_unk_D_800A7440* arg0, s16 x1, s16 y1, s16 x2, s16 y2);
s32 GfxRect_ClipToScissor(S1_unk_D_800A7440 *arg0);
// PORT: 2D drawing past the 4:3 frame's sides in a widescreen picture (see 7A50.c gPortWide2DMargin)
extern s32 gPortWide2DMargin;
void Gfx_SetWide2DMargin(s32 margin, s32 screenWidth);
// PORT: gSPTextureRectangle, or its wide form (signed coordinates) while gPortWide2DMargin is set and the rectangle
// starts left of x 0 or above y 0 (the plain form's coordinates are unsigned). Only then: smooth motion's 2D in-between
// pictures pair plain rectangles only, so a panel sliding inside the screen (My Room's decoration list) keeps them.
#define gSPPortTextureRectangle(pkt, xl, yl, xh, yh, tile, s, t, dsdx, dtdy)                                      \
    do {                                                                                                         \
        if (gPortWide2DMargin > 0 && ((xl) < 0 || (yl) < 0)) {                                                   \
            gSPWideTextureRectangle(pkt, xl, yl, xh, yh, tile, s, t, dsdx, dtdy);                                \
        } else {                                                                                                 \
            gSPTextureRectangle(pkt, xl, yl, xh, yh, tile, s, t, dsdx, dtdy);                                    \
        }                                                                                                        \
    } while (0)
void Gfx_SetScissorRect(Gfx **displayList, s16 x, s16 y, s16 width, s16 height);
void GfxImage_Initialize(GfxImage *arg0, s32 fmt, s32 size, s32 width, s32 height, uintptr_t img_p); // PORT: host types, as in 7A50.c
// PORT: GfxImage_Allocate is declared in port_types.h
void GfxImage_AttachDepthBuffer(u8 *arg0, u8 *arg1);
void GfxImage_ResetCurrent(void);
GfxImage *GfxImage_GetCurrent(void); // PORT: returns the bound GfxImage (was s32)
void GfxImage_SetRenderTarget(Gfx **displayList, GfxImage *image);
void GfxImage_FillCurrent(void *arg0, u16 arg1);



#endif // _7A50_H_
