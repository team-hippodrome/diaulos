#include "global.h"
#include "fragment66.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: UiNode_SetCallback is declared in 4EE50.h
// PORT: UiTree_FindNode is declared in 4F800.h
#include "4420.h"
#include "47580.h"
#include "4EE50.h"
#include "4F800.h"
#include "65820.h"
#include "78D0.h"
#include "7A50.h"
#include "dp_intro.h"
#include "39C70.h"
#include "3D630.h"
#include "44E70.h"
#include "3280.h"
#include "3A00.h"
#include "40600.h"
#include "4CC20.h"
#include "controller.h"

// PORT: the two model objects (D_82E05660, D_82E057C8 on the N64, 0x168 bytes each) are host structs, which are larger
// than the lifted storage (pointers), so they are file-local.
static S1_unk_D_86002F58_004_000 sF66ModelObj0, sF66ModelObj1;
#define sF66Model0 ((u8 *)&sF66ModelObj0)
#define sF66Model1 ((u8 *)&sF66ModelObj1)

/* The three render targets are adjacent words (D_82E07600 + index * 4) on the N64; on the host they are three
 * separate 8-byte variables, so the index cannot be a byte stride. */
static GfxImage *Fragment66_RenderTarget(s32 index) {
    switch (index) {
    case 0: return D_82E07600;
    case 1: return D_82E07604;
    default: return D_82E07608;
    }
}
/* Two six-word bounds records used by the event callbacks and renderer. */
static F66OutputBounds sFirstBounds;
static F66OutputBounds sSecondBounds;

static u8 sBoundsToViewGap[0x7D0];
// PORT: the view dimensions follow D_82E06138 (aliased in the lifted storage), so they are that storage, not a separate static
#define sOwnedView (*(F66OwnedViewPrefix *)(void *)&D_82E06138)
static u8 sViewToEventGap[0x2918];

#ifndef CC_CHECK
F66RecView;
#define F66_RECS ((F66RecView *)D_82E05968)
#else
#define F66_RECS ((F66RecView *)0)
#endif
// PORT: the lifted D_82E07130 is 4 bytes, but the scene keeps its frame counter (timer 0's first word), 100 timers and
// the end frame (N64 offset 0x4B4) there. The timers hold host pointers (24 bytes each, 12 on the N64), so the end frame
// is its own field after them, and the block is file-local.
static struct {
    F66Timer timers[100];
    s32 endFrame;
} sF66Timers;
#define D_82E07130 (sF66Timers.timers[0].unk0)
#define F66_TIMERS (sF66Timers.timers)
#define F66_END_FRAME (sF66Timers.endFrame)
extern F66TimerTable D_82E04F84;

// PORT: the credit lines' nodes by index (D_82E085C0/D_82E085C4 held them as 32-bit words)
// PORT: per-credit-line tables the lifted data gives 4 bytes of storage each (they are indexed up to 99), so they are file-local
static s32 sF66_7620[100];
static s32 sF66_77B0[100];
static s32 sF66_7940[100];
static s32 sF66_7AD0[100];
static s32 sF66_7C60[100];
static s32 sF66_7DF0[100];
static s32 sF66_7F80[100];
static s32 sF66_8110[100];
static s32 sF66_82A0[100];
static s32 sF66_8430[100];
static s32 sF66_88E0[100];
static s32 sF66_8750[100];
static s32 sF66_8A80[12];
static u8 *sF66Events[101];
// PORT: three adjacent node pointers (D_82E075E8, D_82E075EC, D_82E075F0, indexed from the first)
static u8 *sF66Cards[3];
// PORT: the credit text lines (string pointers) were kept in D_82E06168, an s32 array (its words at 0xFA0.. are scalars)
static const char *sF66Lines[1000];
extern s32 D_82E0710C, D_82E07110, D_82E07114, D_82E07118, D_82E0711C, D_82E07120, D_82E07124;

s32 func_82E00020(s32 arg0, u8 *arg1) {
    s32 numerator = 5;
    s32 denominator = 6;
    s32 diff;

    switch (arg0) {
    case 0:
        sF66_7620[*(u32 *)(arg1 + 0x30)] = *(s16 *)(arg1 + 8);
        sF66_77B0[*(u32 *)(arg1 + 0x30)] = *(s16 *)(arg1 + 0xA);
        sF66_7940[*(u32 *)(arg1 + 0x30)] = *(u8 *)(arg1 + 0x3C) - 0x80;
        sF66_7AD0[*(u32 *)(arg1 + 0x30)] = 0x80 - *(u8 *)(arg1 + 0x3D);
        F66_TIMERS[*(u32 *)(arg1 + 0x30)].time = *(u8 *)(arg1 + 0x3F) + (*(u8 *)(arg1 + 0x3E) << 8);
        F66_RECS[*(u32 *)(arg1 + 0x30)].source = ((*(u8 *)(arg1 + 0x42) << 8) + *(u8 *)(arg1 + 0x43))
            - (*(u8 *)(arg1 + 0x3E) << 8) - *(u8 *)(arg1 + 0x3F);
        F66_TIMERS[*(u32 *)(arg1 + 0x30)].owner = arg1;
        if (D_82E05650 == 0) {
            F66_TIMERS[*(u32 *)(arg1 + 0x30)].time = (F66_TIMERS[*(u32 *)(arg1 + 0x30)].time * numerator) / denominator;
            F66_RECS[*(u32 *)(arg1 + 0x30)].source = (F66_RECS[*(u32 *)(arg1 + 0x30)].source * numerator) / denominator;
        }
        *(u16 *)(arg1 + 2) &= 0xFFFE;
        break;
    case 1:
        diff = D_82E07130 - F66_TIMERS[*(u32 *)(arg1 + 0x30)].time;
        if (diff < F66_RECS[*(u32 *)(arg1 + 0x30)].old) {
            if (D_82E05650 != 0) {
                *(s16 *)(arg1 + 8) = sF66_7620[*(u32 *)(arg1 + 0x30)] + (sF66_7940[*(u32 *)(arg1 + 0x30)] * diff) / 10;
                do { *(s16 *)(arg1 + 0xA) = sF66_77B0[*(u32 *)(arg1 + 0x30)] + (sF66_7AD0[*(u32 *)(arg1 + 0x30)] * diff) / 10; } while (0);
                break;
            }
            *(s16 *)(arg1 + 8) = sF66_7620[*(u32 *)(arg1 + 0x30)] + ((sF66_7940[*(u32 *)(arg1 + 0x30)] * diff * denominator) / numerator) / 10;
            *(s16 *)(arg1 + 0xA) = sF66_77B0[*(u32 *)(arg1 + 0x30)] + ((sF66_7AD0[*(u32 *)(arg1 + 0x30)] * diff * denominator) / numerator) / 10;
            break;
        }
        *(u16 *)(arg1 + 2) &= 0xFFFE;
        break;
    }
    return 0;
}

// Depends on the file's existing func_82E00020 declarations: F66RecView,
// F66Timer, D_82E05968, F66_RECS and F66_TIMERS (fragment66_code.c).

s32 func_82E0048C(s32 phase, u8 *memory) {
    s32 diff;
    s32 angle;
    s32 value;
    f32 ratio;

    if (phase != 0 && phase == 1) {
        diff = D_82E07130 - F66_TIMERS[*(u32 *)(memory + 0x30)].time;
        if (diff < F66_RECS[*(u32 *)(memory + 0x30)].x) {
            ratio = (180.0f * (f32)diff / (f32)(F66_RECS[*(u32 *)(memory + 0x30)].x - F66_RECS[*(u32 *)(memory + 0x30)].state) - 90.0f) * 182.0416718f;
            if (ratio >= 0.0f) {
                angle = (s32)(ratio + 0.5f);
            } else {
                angle = (s32)(ratio - 0.5f);
            }
            value = (s32)((D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
        } else if (diff < F66_RECS[*(u32 *)(memory + 0x30)].adjusted) {
            value = 0xFF;
        } else if (diff < F66_RECS[*(u32 *)(memory + 0x30)].old) {
            ratio = (180.0f * (f32)(diff - F66_RECS[*(u32 *)(memory + 0x30)].adjusted) / (f32)(F66_RECS[*(u32 *)(memory + 0x30)].old - F66_RECS[*(u32 *)(memory + 0x30)].adjusted) - 90.0f) * 182.0416718f;
            if (ratio >= 0.0f) {
                angle = (s32)(ratio + 0.5f);
            } else {
                angle = (s32)(ratio - 0.5f);
            }
            value = (s32)(255.0f - (D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
        } else {
            value = 0;
            *(u16 *)(memory + 2) &= 0xFFFE;
        }
        switch (*(u8 *)memory) {
        case 3:
            UiColor_Set((u8 *)(memory + 0x40), value | 0xFFFFFF00); // PORT: RGBA bytes
            break;
        case 4:
            *(u8 *)(memory + 0x3F) = value;
            *(u8 *)(memory + 0x43) = value;
            break;
        }
    }
    return 0;
}

/* Same storage as D_82E06138 (aliases.ld), with the callback's coordinate view.
 * Keep the direct scalar store separate from the following structured accesses. */
extern F66ViewState D_82E06138_view;
s32 func_82E00700(s32 kind, u8* event) {
    switch (kind) {
    case 0:
        switch (*(u32*)(event + 0x30)) {
        case 0:
            D_82E06138.value = event[0x3F] + (event[0x3E] << 8);
            D_82E06138_view.x = *(s16*)(event + 8) - 160;
            D_82E06138_view.y = 120 - *(s16*)(event + 0xA);
            if (D_82E05650 == 0) {
                D_82E06138_view.value = (D_82E06138_view.value * 5) / 6;
            }
            *(u16*)(event + 2) &= 0xFFFE;
            break;
        case 1:
            D_82E06138_view.secondX = *(s16*)(event + 8) - 160;
            D_82E06138_view.secondY = 120 - *(s16*)(event + 0xA);
            *(u16*)(event + 2) &= 0xFFFE;
            break;
        }
        break;
    case 1:
        break;
    }
    return 0;
}

s32 func_82E007F0(s32 arg0, u8 *arg1) {
    switch (arg0) {
    case 0:
        F66_END_FRAME = arg1[0x3F] + (arg1[0x3E] << 8); // PORT: the end frame (D_82E075E4 on the N64) is the timer block's own field
        if (D_82E05650 == 0) {
            F66_END_FRAME = (F66_END_FRAME * 5) / 6;
        }
        *(u16 *)(arg1 + 2) &= ~1;
        break;
    case 1:
        break;
    }
    return 0;
}

/* mkdraft:func_82E00868 begin */

/* Copy event bounds and dimensions, scaling by 5/6 in the alternate mode.
 * The loader clears the owned runtime records after consuming relocations. */
s32 func_82E00868(s32 kind, void *data) {
    s32 numerator = 5;
    s32 denominator = 6;
    u8 *event = data;
    s32 selector;

    switch (kind) {
    case 0:
        selector = *(s32 *)(event + 0x30);
        switch (selector) {
        case 0:
            sFirstBounds.left = 0;
            sFirstBounds.right = event[0x3C];
            sFirstBounds.top = (event[0x3E] << 8) + event[0x3F] - event[0x3D];
            sFirstBounds.bottom = event[0x3F] + (event[0x3E] << 8);
            sFirstBounds.dimensions.width = event[0x3C];
            sFirstBounds.dimensions.height = event[0x3D];
            if (D_82E05650 == 0) {
                sFirstBounds.right = (event[0x3C] * numerator) / denominator;
                sFirstBounds.top = (((event[0x3E] << 8) + event[0x3F]) * numerator) / denominator - (event[0x3D] * numerator / denominator);
                sFirstBounds.bottom = ((event[0x3F] + (event[0x3E] << 8)) * numerator) / denominator;
                sFirstBounds.dimensions.width = (event[0x3C] * numerator) / denominator;
                sFirstBounds.dimensions.height = (event[0x3D] * numerator) / denominator;
            }
            break;
        case 1:
            sSecondBounds.left = 0;
            sSecondBounds.right = event[0x3C];
            sSecondBounds.top = (event[0x3E] << 8) + event[0x3F] - event[0x3D];
            sSecondBounds.bottom = event[0x3F] + (event[0x3E] << 8);
            sSecondBounds.dimensions.width = event[0x3C];
            sSecondBounds.dimensions.height = event[0x3D];
            D_82E06144 = event[0x3F] + (event[0x3E] << 8);
            sOwnedView.dimensions[0] = event[0x41] + (event[0x40] << 8);
            sOwnedView.dimensions[1] = event[0x43] + (event[0x42] << 8);
            if (D_82E05650 == 0) {
                sSecondBounds.right = (event[0x3C] * numerator) / denominator;
                sSecondBounds.top = (((event[0x3E] << 8) + event[0x3F]) * numerator) / denominator - (event[0x3D] * numerator / denominator);
                sSecondBounds.bottom = ((event[0x3F] + (event[0x3E] << 8)) * numerator) / denominator;
                sSecondBounds.dimensions.width = (event[0x3C] * numerator) / denominator;
                sSecondBounds.dimensions.height = (event[0x3D] * numerator) / denominator;
                D_82E06144 = ((event[0x3F] + (event[0x3E] << 8)) * numerator) / denominator;
                sOwnedView.dimensions[0] = ((event[0x41] + (event[0x40] << 8)) * numerator) / denominator;
                sOwnedView.dimensions[1] = ((event[0x43] + (event[0x42] << 8)) * numerator) / denominator;
            }
            break;
        }
        *(u16 *)(event + 2) &= 0xFFFE;
        break;
    case 1:
        break;
    }
    return 0;
}
/* mkdraft:func_82E00868 end */

// PORT: Text_GetString is declared in port_types.h
/* Declared int-returning (the real one is void) so v0 stays pinned across the call, as in retail. */
extern s32 Font_SetPrimColorMode(s32, s32, s32, s32, s32);

// Pixels that credits block `id` has scrolled: its frame count times the scroll speed (tenths of a pixel in US).
#ifdef VERSION_JP
#define CREDITS_SCROLL_OFFSET(id) (D_82E06168[0xFA0 / 4] * D_82E08750[id])
#else
#define CREDITS_SCROLL_OFFSET(id) ((D_82E06168[0xFA0 / 4] * D_82E08750[id]) / 10)
#endif

s32 func_82E00E5C(s32 kind, u8 *event) {
    s32 i;
    s32 count;
    s32 step;

    switch (kind) {
    case 0:
        sF66_7C60[*(s32 *)(event + 0x30)] = event[0x3C];
        sF66_7DF0[*(s32 *)(event + 0x30)] = event[0x3D];
        sF66_7F80[*(s32 *)(event + 0x30)] = event[0x3E];
        sF66_8110[*(s32 *)(event + 0x30)] = event[0x3F];
        sF66_82A0[*(s32 *)(event + 0x30)] = event[0x41] + (event[0x40] << 8) - 1;
        sF66_8430[*(s32 *)(event + 0x30)] = event[0x43] + (event[0x42] << 8) - 1;
        sF66_88E0[*(s32 *)(event + 0x30)] = 1;
        i = sF66_82A0[*(s32 *)(event + 0x30)];
        while (i <= sF66_8430[*(s32 *)(event + 0x30)]) {
            sF66Lines[i] = Text_GetString(0x35, i);
            i++;
        }
        if (*(s32 *)(event + 0x30) == 0) {
            F66_TIMERS[*(s32 *)(event + 0x30)].owner = event;
        }
        sF66Events[*(s32 *)(event + 0x30)] = event;
        sF66_8750[*(s32 *)(event + 0x30)] = 0;
        *(u16 *)(event + 2) &= 0xFFFE;
        break;
    case 1:
        Font_ResetDrawState();
        Font_EnableTwoCycleTexturing();
        if (sF66_8110[*(s32 *)(event + 0x30)] != 2) {
        switch (D_82E07118) {
        case 0x14:
            Font_SetActive(8, 0);
            step = D_82E07120;
            break;
        case 0x18:
            Font_SetActive(0x10, 0);
            step = D_82E07124;
            break;
        }
        Font_SetEnvColorMode(0, sF66_7C60[*(s32 *)(event + 0x30)], sF66_7DF0[*(s32 *)(event + 0x30)], sF66_7F80[*(s32 *)(event + 0x30)], 0xFF);
        Font_SetPrimColorMode(0, 0xFF, 0xFF, 0xFF, 0xFF);
        count = 0;
        for (i = sF66_82A0[*(s32 *)(event + 0x30)]; i <= sF66_8430[*(s32 *)(event + 0x30)]; ) {
            Font_PrintfAligned(D_82E0710C, 480 - (D_82E07108 * sF66_8750[*(s32 *)(event + 0x30)]) / 10 + step * count, 2, "%s", sF66Lines[i]);
            i++;
            if (i <= sF66_8430[*(s32 *)(event + 0x30)]) {
                Font_PrintfAligned(D_82E07114, 480 - (D_82E07108 * sF66_8750[*(s32 *)(event + 0x30)]) / 10 + step * count, 0, "%s", sF66Lines[i]);
            }
            i++;
            count++;
        }
        if (sF66_88E0[*(s32 *)(event + 0x30)] != 0) {
            if (step * count - (D_82E07108 * sF66_8750[*(s32 *)(event + 0x30)]) / 10 < 0) {
                if (*(s32 *)(event + 0x30) < (u32)D_82E07128) {
                    *(u16 *)(sF66Events[*(s32 *)(event + 0x30) + 1] + 2) |= 1; // PORT: D_82E085C4[idx] is the word after D_82E085C0[idx]: the next line
                }
                sF66_88E0[*(s32 *)(event + 0x30)] = 0;
            }
        }
        if (480 - (D_82E07108 * sF66_8750[*(s32 *)(event + 0x30)]) / 10 + step * count < 0) {
            if (D_82E07128 == *(s32 *)(event + 0x30)) {
                ((s32 *)&sSecondBounds)[2] = ((s32 *)&D_82E07130)[0] - D_82E06138.value + 1;
                ((s32 *)&sSecondBounds)[3] = ((s32 *)&sSecondBounds)[5] + ((s32 *)&D_82E07130)[0] - D_82E06138.value + 1;
                F66_END_FRAME = ((s32 *)&sSecondBounds)[5] + ((s32 *)&D_82E07130)[0] + 1;
                D_82E06138.unused0C = ((s32 *)&sSecondBounds)[5] + ((s32 *)&D_82E07130)[0] - D_82E06138.value + 1;
            }
            *(u16 *)(event + 2) &= 0xFFFE;
        }
        } else {
        switch (D_82E0711C) {
        case 0x14:
            Font_SetActive(8, 0);
            step = D_82E07120;
            break;
        case 0x18:
            Font_SetActive(0x10, 0);
            step = D_82E07124;
            break;
        }
        Font_SetEnvColorMode(0, sF66_7C60[*(s32 *)(event + 0x30)], sF66_7DF0[*(s32 *)(event + 0x30)], sF66_7F80[*(s32 *)(event + 0x30)], 0xFF);
        Font_SetPrimColorMode(0, 0xFF, 0xFF, 0xFF, 0xFF);
        count = 0;
        for (i = sF66_82A0[*(s32 *)(event + 0x30)]; i <= sF66_8430[*(s32 *)(event + 0x30)]; ) {
            Font_PrintfAligned(D_82E07110, 480 - (D_82E07108 * sF66_8750[*(s32 *)(event + 0x30)]) / 10 + step * count, 1, "%s", sF66Lines[i]);
            i++;
            count++;
        }
        if (sF66_88E0[*(s32 *)(event + 0x30)] != 0) {
            if (step * count - (D_82E07108 * sF66_8750[*(s32 *)(event + 0x30)]) / 10 < 0) {
                if (*(s32 *)(event + 0x30) < (u32)D_82E07128) {
                    *(u16 *)(sF66Events[*(s32 *)(event + 0x30) + 1] + 2) |= 1; // PORT: D_82E085C4[idx] is the word after D_82E085C0[idx]: the next line
                }
                sF66_88E0[*(s32 *)(event + 0x30)] = 0;
            }
        }
        if (480 - (D_82E07108 * sF66_8750[*(s32 *)(event + 0x30)]) / 10 + step * count < 0) {
            if (D_82E07128 == *(s32 *)(event + 0x30)) {
                ((s32 *)&sSecondBounds)[2] = ((s32 *)&D_82E07130)[0] - D_82E06138.value + 1;
                ((s32 *)&sSecondBounds)[3] = ((s32 *)&sSecondBounds)[5] + ((s32 *)&D_82E07130)[0] - D_82E06138.value + 1;
                F66_END_FRAME = ((s32 *)&sSecondBounds)[5] + ((s32 *)&D_82E07130)[0] + 1;
                D_82E06138.unused0C = ((s32 *)&sSecondBounds)[5] + ((s32 *)&D_82E07130)[0] - D_82E06138.value + 1;
            }
            *(u16 *)(event + 2) &= 0xFFFE;
        }
        }
        Font_DisableTwoCycleTexturing();
        Font_EndDraw();
        sF66_8750[*(s32 *)(event + 0x30)]++;
        break;
    }
    return 0;
}


s32 func_82E017E0(s32 kind, u8* event) {
    switch (kind) {
    case 0:
        switch (*(u32*)(event + 0x30)) {
        case 0:
            D_82E0710C = *(s16*)(event + 8);
            D_82E07118 = event[0x3C];
            break;
        case 1:
            D_82E07110 = *(s16*)(event + 8);
            D_82E0711C = event[0x3C];
            break;
        case 2:
            D_82E07114 = *(s16*)(event + 8);
            break;
        case 3:
            D_82E07120 = event[0x3C];
            break;
        case 4:
            D_82E07124 = event[0x3C];
            break;
        }
        break;
    case 1:
        break;
    }
    return 0;
}

s32 func_82E01898(s32 kind, u8* event) {
    s32 numerator = 5;
    s32 denominator = 6;
    switch (kind) {
    case 0:
        D_82E06138.value = event[0x3D] + (event[0x3C] << 8);
        D_82E0713C = event[0x3F] + (event[0x3E] << 8);
        if (D_82E05650 == 0) {
            D_82E06138.value = ((event[0x3D] + (event[0x3C] << 8)) * numerator) / denominator;
            D_82E0713C = ((event[0x3F] * numerator) / denominator) + (event[0x3E] << 8);
        }
        *(u16*)(event + 2) &= 0xFFFE;
        break;
    case 1:
        break;
    }
    return 0;
}

s32 func_82E019B0(s32 arg0, u8 *arg1) {
    switch (arg0) {
        case 0:
            D_82E07128 = arg1[0x3C];
            D_82E0615C = arg1[0x3F] + (arg1[0x3E] << 8);
            *(u16 *)(arg1 + 2) &= 0xFFFE;
            break;
        case 1:
            break;
    }
    return 0;
}

/* mkdraft:func_82E01A00 begin */

/* Initialize the alternate bounds and the view dimensions from node parameters. */
s32 func_82E01A00(s32 kind, u8 *state)
{
  F66OwnedViewPrefix *view = &sOwnedView;
  F66DimensionPair *dimensions = &sSecondBounds.dimensions;
  s32 numerator = 5;
  s32 denominator = 6;
  switch (kind)
  {
    case 0:
      sSecondBounds.left = 0;
      sSecondBounds.right = state[0x3C];
      sSecondBounds.top = 0xFFFF - state[0x3D];
      sSecondBounds.bottom = 0xFFFF;
      dimensions->width = state[0x3C];
      dimensions->height = state[0x3D];
      D_82E07108 = state[0x3E];
      view->dimensions[0] = state[0x41] + (state[0x40] << 8);
      view->dimensions[1] = state[0x43] + (state[0x42] << 8);
      D_82E06138.unused0C = 0xFFFF;
      if (D_82E05650 == 0)
    {
      sSecondBounds.right = (state[0x3C] * numerator) / denominator;
      sSecondBounds.top = 0xFFFF - ((state[0x3D] * numerator) / denominator);
      sSecondBounds.bottom = 0xFFFF;
      dimensions->width = (state[0x3C] * numerator) / denominator;
      dimensions->height = (state[0x3D] * numerator) / denominator;
      D_82E07108 = (state[0x3E] * denominator) / numerator;
      view->dimensions[0] = ((state[0x41] + (state[0x40] << 8)) * numerator) / denominator;
      view->dimensions[1] = ((state[0x43] + (state[0x42] << 8)) * numerator) / denominator;
      D_82E06138.unused0C = 0xFFFF;
    }
      *((u16 *) (state + 2)) &= 0xFFFE;
      break;

    case 1:
      break;

  }

  return 0;
}
/* mkdraft:func_82E01A00 end */


s32 func_82E01CE8(s32 kind, u8 *event) {
    static s32 D_82E05444 = 1;
    static s32 D_82E05448 = 0;
    static s32 D_82E0544C = 0;
    static s32 D_82E08A70;
    static s32 D_82E08A74;
    static s32 D_82E08A78;
    s32 angle;
    f32 ratio;
    s32 i;

    switch (kind) {
    case 0:
        F66_TIMERS[*(u32 *)(event + 0x30)].time = event[0x3F] + (event[0x3E] << 8);
        if (D_82E05650 == 0) {
            F66_TIMERS[*(u32 *)(event + 0x30)].time = ((event[0x3F] + (event[0x3E] << 8)) * 5) / 6;
            D_82E08A70 = 25;
        } else {
            D_82E08A70 = 30;
        }
        F66_TIMERS[*(u32 *)(event + 0x30)].owner = event;
        D_82E0544C = 0;
        D_82E08A78 = 0;
        *(u16 *)(event + 2) &= ~1;
        D_82E08A74 = 0;
        D_82E05448 = 0;
        break;
    case 1:
        if (D_82E05448 == 0) {
            if (D_82E08A74 < sFirstBounds.dimensions.width) {
                ratio = (180.0f * (f32)D_82E08A74 / (f32)sFirstBounds.dimensions.width - 90.0f) * 182.0416718f;
                if (ratio >= 0.0f) {
                    angle = (s32)(ratio + 0.5f);
                } else {
                    angle = (s32)(ratio - 0.5f);
                }
                D_82E07614 = (s32)((D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
            } else if (D_82E08A74 >= sFirstBounds.dimensions.width) {
                D_82E07614 = 0xFF;
            }
        }
        if (D_82E05448 == 0) {
            if (D_82E08A70 < D_82E08A74 && D_82E08A74 < sFirstBounds.dimensions.width + D_82E08A70) {
                ratio = (180.0f * (f32)(D_82E08A74 - D_82E08A70) / (f32)sFirstBounds.dimensions.width - 90.0f) * 182.0416718f;
                if (ratio >= 0.0f) {
                    angle = (s32)(ratio + 0.5f);
                } else {
                    angle = (s32)(ratio - 0.5f);
                }
                D_82E07618 = (s32)((D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
            } else if (D_82E08A74 >= sFirstBounds.dimensions.width + D_82E08A70) {
                D_82E07618 = 0xFF;
                D_82E08A74 = 0;
                D_82E05448 = 1;
            }
        }
        if (D_82E07610 != 0) {
            if ((*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) && D_82E05448 != 0) {
                D_82E0544C = 1;
            }
        } else {
            if (((*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) || (*(u16 *)((u8 *)D_80087200 + 8) & 0x4000) ||
                 (*(u16 *)((u8 *)D_80087200 + 8) & 0x800) || (*(u16 *)((u8 *)D_80087200 + 8) & 0x400) ||
                 (*(u16 *)((u8 *)D_80087200 + 8) & 0x100) || (*(u16 *)((u8 *)D_80087200 + 8) & 0x200) ||
                 (*(u16 *)((u8 *)D_80087200 + 8) & 8) || (*(u16 *)((u8 *)D_80087200 + 8) & 4) || (*(u16 *)((u8 *)D_80087200 + 8) & 1) ||
                 (*(u16 *)((u8 *)D_80087200 + 8) & 2) || (*(u16 *)((u8 *)D_80087200 + 8) & 0x2000) ||
                 (*(u16 *)((u8 *)D_80087200 + 8) & 0x10) || (*(u16 *)((u8 *)D_80087200 + 8) & 0x20) ||
                 (*(u16 *)((u8 *)D_80087200 + 8) & 0x1000)) &&
                D_82E05448 != 0) {
                D_82E0544C = 1;
            }
        }
        if (D_82E0544C != 0) {
            if (D_82E08A74 < sFirstBounds.dimensions.height) {
                ratio = (180.0f * (f32)D_82E08A74 / (f32)sFirstBounds.dimensions.height - 90.0f) * 182.0416718f;
                if (ratio >= 0.0f) {
                    angle = (s32)(ratio + 0.5f);
                } else {
                    angle = (s32)(ratio - 0.5f);
                }
                D_82E07614 = D_82E07618 = (s32)(255.0f - (D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
            } else {
                D_82E05440 = 1;
                D_82E07614 = 0;
                D_82E07618 = 0;
                *(u16 *)(event + 2) &= ~1;
            }
        }
        if (D_82E05448 == 0 || D_82E0544C != 0) {
            D_82E08A74++;
        }
        if (D_82E07610 != 0) {
            for (i = 0; i < 3; i++) {
                *(u16 *)(sF66Cards[i] + 2) &= ~1;
            }
            D_82E08A78 = (D_82E08A78 + 1) % 4;
            if (D_82E05448 != 0) {
                switch (D_82E05444) {
                case 1:
                    *(u16 *)(sF66Cards[1] + 2) |= 1;
                    if (D_82E08A78 == 0) {
                        D_82E05444 = 2;
                    }
                    break;
                case 2:
                    *(u16 *)(sF66Cards[2] + 2) |= 1;
                    if (D_82E08A78 == 0) {
                        D_82E05444 = 3;
                    }
                    break;
                case 3:
                    *(u16 *)(sF66Cards[1] + 2) |= 1;
                    if (D_82E08A78 == 0) {
                        D_82E05444 = 4;
                    }
                    break;
                case 4:
                    *(u16 *)(sF66Cards[0] + 2) |= 1;
                    if (D_82E08A78 == 0) {
                        D_82E05444 = 1;
                    }
                    break;
                }
            } else {
                *(u16 *)(sF66Cards[0] + 2) |= 1;
            }
        }
        break;
    }
    return 0;
}

s32 func_82E02378(s32 arg0, u8 *arg1) {
    switch (arg0) {
    case 0:
        switch (*(u32 *)(arg1 + 0x30)) {
        case 0:
            break;
        case 1:
            sF66Cards[0] = arg1;
            *(u16 *)(arg1 + 2) &= ~1;
            break;
        case 2:
            sF66Cards[1] = arg1;
            *(u16 *)(arg1 + 2) &= ~1;
            break;
        case 3:
            sF66Cards[2] = arg1;
            *(u16 *)(arg1 + 2) &= ~1;
            break;
        }
        break;
    case 1:
        if (arg1[0] == 3) {
            switch (*(u32 *)(arg1 + 0x30)) {
            case 0:
                UiColor_Set((u8 *)(arg1 + 0x40), D_82E07614 | 0xFFFFFF00); // PORT: RGBA bytes
                break;
            case 1:
            case 2:
            case 3:
                UiColor_Set((u8 *)(arg1 + 0x40), D_82E07618 | 0xFFFFFF00); // PORT: RGBA bytes
                break;
            }
        }
        break;
    }
    return 0;
}

s32 func_82E0248C(s32 arg0, u8 *arg1) {
    s32 mode;
    switch (arg0) {
    case 0:
        mode = 6;
        D_82E06158 = arg1[0x3D] + (arg1[0x3C] << 8);
        if (D_82E05650 == 0) {
            D_82E06158 = ((arg1[0x3D] + (arg1[0x3C] << 8)) * 5) / mode;
        }
        *(u16 *)(arg1 + 2) &= ~1;
        break;
    case 1:
        break;
    }
    return 0;
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: GfxImage_Allocate is declared in port_types.h
extern void ModelRenderer_InitDisplayRoots(void);
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
// PORT: main_pool_push_state is declared in main_pool.h
extern void Audio_PlayMusic(s32);
extern u8 D_82E04EB0[], D_82E04F1C[], D_82E04F50[];
extern s32 D_82E05650;
// PORT: the geo roots and the archive-8 resource are host pointers (D_82E05654.. and D_82E075F4 were s32 words)
static void *sF66Root0, *sF66Root1, *sF66Root2;
static u8 *sF66Resource;
void func_82E02508(void) {
    void* pool;
    if (Display_GetRefreshRate() == 60) {
        D_82E05650 = 1;
    } else {
        D_82E05650 = 0;
    }
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    sF66Root0 = process_geo_layout(pool, D_82E04EB0);
    sF66Root1 = process_geo_layout(pool, D_82E04F1C);
    sF66Root2 = process_geo_layout(pool, D_82E04F50);
    MainPool_FinalizeAllocation(pool);
    D_82E07600 = GfxImage_Allocate(0, 2, 320, 240, 0);
    D_82E07604 = GfxImage_Allocate(0, 2, 320, 240, 0);
    D_82E07608 = GfxImage_Allocate(0, 2, 320, 240, 0);
    ModelRenderer_InitDisplayRoots();
    ModelRenderer_AttachDisplayObject(sF66Model0);
    ModelRenderer_AttachDisplayObject(sF66Model1);
    main_pool_push_state(0x64617461);
    func_82E04040(D_82E0543C++);
    Audio_PlayMusic(0x52);
}

extern void BgStage_DrawFrame(void);
extern void GfxImage_FillRectangle(Gfx **, s32, s32, s32, s32, s32);
// PORT: ResourceManager_LoadImage is declared in port_types.h
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void BgStage_AdvanceFrame(void);
void func_82E02658(void) {
    BgStage_DrawFrame();
    if (D_82E0543C != 8) {
        GfxImage_FillCurrent(&D_800D0510, 1);
    } else {
        GfxImage_FillRectangle(&D_800D0510, 0x28, 0, 0x230, 0x1E0, 1);
    }
    if (D_82E07130 == 0) {
        GfxImage_SetRenderTarget(&D_800D0510, D_82E07600);
        func_82E02CA4(sF66Resource);
    }
    if (D_82E0543C == 8) {
        if (D_82E07130 == 1) {
            main_pool_push_state(0x6A706567);
            sF66Resource = ResourceManager_LoadImage(0x21);
            GfxImage_SetRenderTarget(&D_800D0510, D_82E07604);
            func_82E02CA4(sF66Resource);
            main_pool_pop_state(0x6A706567);
        } else if (D_82E07130 == 2) {
            main_pool_push_state(0x6A706567);
            sF66Resource = ResourceManager_LoadImage(0x1F);
            GfxImage_SetRenderTarget(&D_800D0510, D_82E07608);
            func_82E02CA4(sF66Resource);
            main_pool_pop_state(0x6A706567);
        }
        BgStage_DrawFrame();
        func_82E02EB0(0xA0, 0x78, (u8 *)Fragment66_RenderTarget(D_82E06164)->img_p);
        func_82E02F00(0xA0, 0x78, D_82E06163);
    }
    GeoRender_AdvanceFrameCounter();
    Geo_RenderRootNode(sF66Root0);
    UiTree_Draw(D_82E0760C);
    BgStage_AdvanceFrame();
}

extern u8 StageContext_GetFadeMode(void);
extern void StageFade_StartFromTransparent(s32);
extern void Audio_FadeOutMusic(s32);

s32 func_82E02828(s32 arg0) {
    s32 state = arg0;
    switch (arg0) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            state = 1;
        }
        break;
    case 1:
        func_82E030B0();
        if (D_82E05440 != 0) {
            state = 2;
            StageFade_StartFromTransparent(5);
            Audio_FadeOutMusic(0xA);
        }
        break;
    case 2:
        if (StageContext_GetFadeMode() == 1) {
            state = 3;
        }
        break;
    }
    return state;
}

extern void StageFade_StartFromOpaque(s32);
extern void StageLoader_RunFrames(s32);
s32 func_82E02828(s32);
void func_82E028D0(void) {
    s32 var_s0;

    var_s0 = 0;
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(5);
    do {
        Game_ReadInputs();
        var_s0 = func_82E02828(var_s0);
        func_82E02658();
    } while (var_s0 != 3);
}

/* mkdraft:func_82E0292C begin */
extern s32 Save_EnsureBankLoaded(s32);
extern void Save_GetRoundProgress(void *, s32);
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
extern s32 func_8004C4B0(s32);
extern u8 D_1000000[], D_446E30[], D_447D00[];
// PORT: StageContext_Activate is declared in port_types.h
extern void StageContext_Deactivate(void);
extern void func_80047610(void);
extern void func_8004C398(void);

s32 func_82E0292C(s32 arg0, s16 *arg1) {
    void *configuration; // PORT: a pointer (was 32-bit)
    u8 data[0x20];

    Save_EnsureBankLoaded(3);
    Save_GetRoundProgress(data, *arg1 ? 1 : 0);
    if (data[0xD] == 0) {
        D_82E07610 = 1;
    } else {
        D_82E07610 = 0;
    }
    main_pool_push_state(0x454E4447);
    Gfx_InitDisplayListBuffers(0x10000, 0);
    configuration = StageContext_Allocate(1, 1, 2, 0, 2, 1);
    ResourceManager_Init(0x107);
    func_8004C4B0(0x35);
    D_82E05930 = Font_Init(0x3F, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_82E02508();
    StageContext_Activate(configuration);
    func_82E028D0();
    StageContext_Deactivate();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x454E4447);
    return D_82E07610;
}
/* mkdraft:func_82E0292C end */

void Font_EndTexturedTextRendering_fragment66(void) { gSPDisplayList(D_800D0510++, D_82E05450); /* PORT: was a hand-built G_DL storing a (u32) host pointer */ }

void func_82E02A9C(void) {
}

/* mkdraft:func_82E02AA4 begin */
void func_82E02AA4(u8 *arg0) { // PORT: the image pointer (was s32)
    s32 i;
    s32 j;
    s32 width = 320;
    s32 height = 240;
    s32 yl;
    s32 yh;

    for (i = 0; i < height; i += 16) {
        yh = (i + 16) << 2;
        for (j = 0; j < width; j += 16) {
            gDPLoadTextureBlock(D_800D0510++, arg0, G_IM_FMT_RGBA, G_IM_SIZ_16b, 16, 16, 0,
                                G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            yl = i << 2;
            arg0 += 0x200;
            gSPTextureRectangle(D_800D0510++, j << 2, yl, (j + 16) << 2, yh,
                                G_TX_RENDERTILE, 0, 0, 1024, 1024);
        }
    }
}
/* mkdraft:func_82E02AA4 end */

void func_82E02CA4(u8 *arg0) {
    Font_EndTexturedTextRendering_fragment66();
    func_82E02AA4(arg0);
}

void func_82E02CCC(s32 arg0, s32 arg1, u8 *arg2)
{
  s32 temp_t5;
  s32 var_t4;
  s32 height;
  s32 c0;
 do { c0 = arg0; height = 0xF0; for (var_t4 = arg1; var_t4 < (arg1 + height); var_t4 += 6) { temp_t5 = var_t4 + 6; { Gfx *_g = D_800D0510++; _g->words.w1 = (uintptr_t) arg2; _g->words.w0 = 0xFD10013F; } { Gfx *_g = D_800D0510++; _g->words.w1 = 0x07080200; _g->words.w0 = 0xF510A000; } arg2 += 0xF00; { Gfx *_g = D_800D0510++; _g->words.w1 = 0; _g->words.w0 = 0xE6000000; } { Gfx *_g = D_800D0510++; _g->words.w0 = 0xF4000000; _g->words.w1 = 0x074FC014; } gDPPipeSync(D_800D0510++); { Gfx *_g = D_800D0510++; _g->words.w1 = 0x80200; _g->words.w0 = 0xF510A000; } { Gfx *_g = D_800D0510++; _g->words.w0 = 0xF2000000; _g->words.w1 = 0x4FC014; } { Gfx *_g = D_800D0510++; _g->words.w0 = (((((c0 + 0x140) << 2) & 0xFFF) << 0xC) | 0xE4000000) | ((temp_t5 << 2) & 0xFFF); _g->words.w1 = (((c0 << 2) & 0xFFF) << 0xC) | ((var_t4 << 2) & 0xFFF); } { Gfx *_g = D_800D0510++; _g->words.w1 = 0; _g->words.w0 = 0xE1000000; } { Gfx *_g = D_800D0510++; _g->words.w0 = 0xF1000000; _g->words.w1 = 0x04000400; } } } while (0);
}

void func_82E02EB0(s32 arg0, s32 arg1, u8 *arg2) { // PORT: arg2 is the image pointer (was s32)
    Font_EndTexturedTextRendering_fragment66();
    func_82E02CCC(arg0, arg1, arg2);
}
void func_82E02EB0_padding(void) {}
void func_82E02EB0_padding2(void) {}
void func_82E02EB0_padding3(void) {}

void func_82E02F00(s32 x, s32 y, u8 opacity) {
    gSPDisplayList(D_800D0510++, D_82E05500);
    gDPSetEnvColor(D_800D0510++, 0, 0, 0, 255 - opacity);
    gSPScisTextureRectangle(D_800D0510++, x << 2, y << 2,
                           (x + 320) << 2, (y + 240) << 2,
                           G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
}

#define PH82E05950 ((F66Phase *)&sSecondBounds)
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data); // PORT: as defined in src/3FBE0.c
extern void ModelRenderer_ClearDisplayObject(void*);


void func_82E030B0(void) {
    s32 i;
    f32 ratio;
    s32 angle;
    u16 rot;
    s32 x0, y0, x1, y1;
    s32 start;
    s32 dur;
    s32 now;
    s32 fadeStart, fadeEnd;
    s32 elapsed;
    s32 alpha;
    s32 value;
    s32 off;
    s32 b1; // FAKE: unused, but needed for the codegen

    D_82E07130++;
    if (D_82E0543C != 11) {
        if (D_82E07130 == F66_END_FRAME) {
            D_82E0543C = D_82E0543C % 11;
            func_82E04040(D_82E0543C);
            D_82E0543C++;
            D_82E07130++;
        }
    }
    if (8 != D_82E0543C) {
        for (i = 0; i < 100; i += 4) {
            if (D_82E07130 == F66_TIMERS[i].time && F66_TIMERS[i].owner != 0) {
                *(u16 *)((u8 *)F66_TIMERS[i].owner + 2) |= 1;
            }
            if (D_82E07130 == F66_TIMERS[i + 1].time && F66_TIMERS[i + 1].owner != 0) {
                *(u16 *)((u8 *)F66_TIMERS[i + 1].owner + 2) |= 1;
            }
            if (D_82E07130 == F66_TIMERS[i + 2].time && F66_TIMERS[i + 2].owner != 0) {
                *(u16 *)((u8 *)F66_TIMERS[i + 2].owner + 2) |= 1;
            }
            if (D_82E07130 == F66_TIMERS[i + 3].time && F66_TIMERS[i + 3].owner != 0) {
                *(u16 *)((u8 *)F66_TIMERS[i + 3].owner + 2) |= 1;
            }
        }
    } else {
        // PORT: scene 8 has one timer: the first timer's time and owner (the N64 read them as raw words)
        if (D_82E07130 == F66_TIMERS[1].unk0 && F66_TIMERS[0].owner != 0) {
            *(u16 *)((u8 *)F66_TIMERS[0].owner + 2) |= 1;
        }
    }
    if (8 == D_82E0543C) {
        func_82E0393C();
        return;
    }
    if (11 == D_82E0543C) {
        return;
    }

    if (D_82E07130 >= D_82E06138.value) {
        elapsed = D_82E07130 - D_82E06138.value;
        if (D_82E07130 < D_82E06138.value + D_82E06138.unused0C) {
            x0 = D_82E06138.x;
            y0 = D_82E06138.y;
            x1 = D_82E06138.secondX;
            y1 = D_82E06138.secondY;
            start = D_82E06138.value;
            now = D_82E07130;
            dur = D_82E06138.unused0C;
            if (D_82E07130 == D_82E06138.value + 3) {
                ModelRenderer_ClearDisplayObject(sF66Model0);
                sF66ModelObj0.unk_024.x = (f32)((x1 - x0) * (now - start) / dur + x0);
                sF66ModelObj0.unk_024.y = (f32)((y1 - y0) * (now - start) / dur + y0);
                sF66ModelObj0.materialAlpha = 0;
                Model_InitDisplayObject(sF66Model0, 0, -1, sF66Root1);
                sF66ModelObj0.materialAlpha = 0;
            }
            sF66ModelObj0.unk_024.x = (f32)((x1 - x0) * (now - start) / dur + x0);
            sF66ModelObj0.unk_024.y = (f32)((y1 - y0) * (now - start) / dur + y0);

            fadeStart = ((s32 *)&D_82E06138)[6];
            fadeEnd = 0; // FAKE
            if (D_82E07130 < fadeStart) {
                alpha = 0;
                fadeEnd = ((s32 *)&D_82E06138)[7];
            } else {
                fadeEnd = ((s32 *)&D_82E06138)[7];
                if (D_82E07130 < fadeEnd) {
                    alpha = ((D_82E07130 - fadeStart) * 255) / (fadeEnd - fadeStart);
                } else {
                    ((u8 *)&sF66ModelObj0)[1] &= ~1;
                    alpha = 0xFF;
                }
            }
            sF66ModelObj1.unk_024.x = (f32)((x1 - x0) * (now - start) / dur + x0);
            sF66ModelObj1.unk_024.y = (f32)((y1 - y0) * (now - start) / dur + y0);
            sF66ModelObj1.materialAlpha = alpha;
            if (D_82E07130 >= fadeStart && D_82E07130 < fadeEnd && D_82E07130 == (fadeStart + 3 | (D_82E07130 ^ D_82E07130))) {
                ModelRenderer_ClearDisplayObject(sF66Model1);
                sF66ModelObj1.unk_024.x = (f32)((x1 - x0) * (now - start) / dur + x0);
                sF66ModelObj1.unk_024.y = (f32)((y1 - y0) * (now - start) / dur + y0);
                Model_InitDisplayObject(sF66Model1, 0, -1, sF66Root2); sF66ModelObj1.materialAlpha = alpha; sF66ModelObj1.unk_024.x = (f32)((x1 - x0) * (now - start) / dur + x0); sF66ModelObj1.unk_024.y = (f32)((y1 - y0) * (now - start) / dur + y0);
            }

            if (elapsed < PH82E05950->rise) {
                ratio = (180.0f * (f32)elapsed / (f32)(PH82E05950->rise - PH82E05950->start) - 90.0f) * 182.0416718f;
                if (ratio >= 0.0f) {
                    angle = (s32)(ratio + 0.5f);
                } else {
                    angle = (s32)(ratio - 0.5f);
                }
                value = (s32)((D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
            } else if (elapsed < PH82E05950->hold) {
                value = 0xFF;
            } else if (elapsed < PH82E05950->fall) {
                ratio = (180.0f * (f32)(elapsed - PH82E05950->hold) / (f32)(PH82E05950->fall - PH82E05950->hold) - 90.0f) * 182.0416718f;
                if (ratio >= 0.0f) {
                    angle = (s32)(ratio + 0.5f);
                } else {
                    angle = (s32)(ratio - 0.5f);
                }
                value = (s32)(255.0f - (D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
            } else {
                value = 0;
            }
            sF66ModelObj0.materialAlpha = value;

            off = (s32)((f32)*(u16 *)((u8 *)&D_82E06138 + 0x20) * ((1.0f - D_80088E50[((u16)sF66ModelObj0.unk_01E.y) >> 4]) * 2.0f + 0.5f));
            rot = (u16)((sF66ModelObj0.unk_01E.y + off) % 0xFFFF);
            if (elapsed < PH82E05950->rise) {
                if (rot < 0xBFFF) {
                    rot = 0;
                }
            } else if (elapsed < PH82E05950->hold) {
                if (rot < 0xBFFF) {
                    rot = 0;
                }
            } else if (elapsed < PH82E05950->fall) {
                if (rot >= 0x4000) {
                    rot = 0x3FFF;
                }
                do {} while (0); // FAKE
            }
            if (elapsed == 0) {
                rot = 0xBFFF;
            }
        }
        if (0) { if (rot) {} } // FAKE
    }
    if (D_82E06138.value + D_82E06138.unused0C == D_82E07130 + 1) {
        ((u8 *)&sF66ModelObj0)[1] &= ~1;
        ((u8 *)&sF66ModelObj1)[1] &= ~1;
    }
    sF66ModelObj1.unk_01E.y = rot;
    sF66ModelObj0.unk_01E.y = sF66ModelObj1.unk_01E.y;
}

void func_82E0393C(void) {
    f32 ratio;
    s32 angle;

    if (D_82E07130 == 0) {
        sF66_8A80[0] = D_82E06138.value;
        sF66_8A80[1] = ((s32 *)&sSecondBounds)[4] + sF66_8A80[0];
        sF66_8A80[3] = D_82E06138.value + (((s32 *)&D_82E06138)[0x24 / 4] - D_82E06138.value) / 3;
        sF66_8A80[2] = sF66_8A80[3] - ((s32 *)&sSecondBounds)[5];
        sF66_8A80[4] = sF66_8A80[3] + 1;
        sF66_8A80[5] = ((s32 *)&sSecondBounds)[4] + sF66_8A80[4];
        sF66_8A80[7] = D_82E06138.value + ((((s32 *)&D_82E06138)[0x24 / 4] - D_82E06138.value) * 2) / 3;
        sF66_8A80[6] = sF66_8A80[7] - ((s32 *)&sSecondBounds)[5];
        sF66_8A80[8] = sF66_8A80[7] + 1;
        sF66_8A80[9] = ((s32 *)&sSecondBounds)[4] + sF66_8A80[8];
        sF66_8A80[11] = ((s32 *)&D_82E06138)[0x24 / 4];
        sF66_8A80[10] = sF66_8A80[11] - ((s32 *)&sSecondBounds)[5];
    }

    ((s32 *)&D_82E06138)[0x28 / 4] = 0;
    if (D_82E07130 >= sF66_8A80[0] && D_82E07130 <= sF66_8A80[3]) {
        ((s32 *)&D_82E06138)[0x2C / 4] = 0;
        if (D_82E07130 < sF66_8A80[1]) {
            ratio = ((f32)(D_82E07130 - sF66_8A80[0]) * 180.0f / (f32)((s32 *)&sSecondBounds)[4] - 90.0f) * 182.0416718f;
            if (ratio >= 0.0f) {
                angle = (s32)(ratio + 0.5f);
            } else {
                angle = (s32)(ratio - 0.5f);
            }
            ((s32 *)&D_82E06138)[0x28 / 4] = (s32)((D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
            return;
        }
        if (D_82E07130 < sF66_8A80[2]) {
            ((s32 *)&D_82E06138)[0x28 / 4] = 0xFF;
            return;
        }
        if (D_82E07130 < sF66_8A80[3]) {
            ratio = ((f32)(D_82E07130 - sF66_8A80[2]) * 180.0f / (f32)((s32 *)&sSecondBounds)[5] - 90.0f) * 182.0416718f;
            if (ratio >= 0.0f) {
                angle = (s32)(ratio + 0.5f);
            } else {
                angle = (s32)(ratio - 0.5f);
            }
            ((s32 *)&D_82E06138)[0x28 / 4] = (s32)(255.0f - (D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
        }
        return;
    }

    if (D_82E07130 >= sF66_8A80[4] && D_82E07130 <= sF66_8A80[7]) {
        ((s32 *)&D_82E06138)[0x2C / 4] = 1;
        if (D_82E07130 < sF66_8A80[5]) {
            ratio = ((f32)(D_82E07130 - sF66_8A80[4]) * 180.0f / (f32)((s32 *)&sSecondBounds)[4] - 90.0f) * 182.0416718f;
            if (ratio >= 0.0f) {
                angle = (s32)(ratio + 0.5f);
            } else {
                angle = (s32)(ratio - 0.5f);
            }
            ((s32 *)&D_82E06138)[0x28 / 4] = (s32)((D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
            return;
        }
        if (D_82E07130 < sF66_8A80[6]) {
            ((s32 *)&D_82E06138)[0x28 / 4] = 0xFF;
            return;
        }
        if (D_82E07130 < sF66_8A80[7]) {
            ratio = ((f32)(D_82E07130 - sF66_8A80[6]) * 180.0f / (f32)((s32 *)&sSecondBounds)[5] - 90.0f) * 182.0416718f;
            if (ratio >= 0.0f) {
                angle = (s32)(ratio + 0.5f);
            } else {
                angle = (s32)(ratio - 0.5f);
            }
            ((s32 *)&D_82E06138)[0x28 / 4] = (s32)(255.0f - (D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
        }
        return;
    }

    if (D_82E07130 >= sF66_8A80[8] && D_82E07130 <= sF66_8A80[11]) {
        ((s32 *)&D_82E06138)[0x2C / 4] = 2;
        if (D_82E07130 < sF66_8A80[9]) {
            ratio = ((f32)(D_82E07130 - sF66_8A80[8]) * 180.0f / (f32)((s32 *)&sSecondBounds)[4] - 90.0f) * 182.0416718f;
            if (ratio >= 0.0f) {
                angle = (s32)(ratio + 0.5f);
            } else {
                angle = (s32)(ratio - 0.5f);
            }
            ((s32 *)&D_82E06138)[0x28 / 4] = (s32)((D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
            return;
        }
        if (D_82E07130 < sF66_8A80[10]) {
            ((s32 *)&D_82E06138)[0x28 / 4] = 0xFF;
            return;
        }
        if (D_82E07130 < sF66_8A80[11]) {
            ratio = ((f32)(D_82E07130 - sF66_8A80[10]) * 180.0f / (f32)((s32 *)&sSecondBounds)[5] - 90.0f) * 182.0416718f;
            if (ratio >= 0.0f) {
                angle = (s32)(ratio + 0.5f);
            } else {
                angle = (s32)(ratio - 0.5f);
            }
            ((s32 *)&D_82E06138)[0x28 / 4] = (s32)(255.0f - (D_80087E50[(angle & 0xFFFF) >> 4] * 0.5f + 0.5f) * 255.0f);
        }
    }
}

// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void *UiScript_Load(s32);
extern void UiScript_LoadResources(u8*, s32*);
// PORT: UiScript_Build is declared in 4EE50.h
void func_82E04040(s32 scene) {
    void* allocation;
    u8* resource;
    /* Valid scene indices are 0..10, as in the original switch. */
    main_pool_pop_state(0x64617461);
    main_pool_push_state(0x64617461);
    ModelRenderer_ClearDisplayObject(sF66Model0);
    ModelRenderer_ClearDisplayObject(sF66Model1);
    switch (scene) {
    case 0:
        sF66Resource = ResourceManager_LoadImage(0x22);
        resource = (u8*)UiScript_Load(0xE4);
        break;
    case 1:
        sF66Resource = ResourceManager_LoadImage(0x23);
        resource = (u8*)UiScript_Load(0xE8);
        break;
    case 2:
        sF66Resource = ResourceManager_LoadImage(0x24);
        resource = (u8*)UiScript_Load(0xCD);
        break;
    case 3:
        sF66Resource = ResourceManager_LoadImage(0x25);
        resource = (u8*)UiScript_Load(0xD0);
        break;
    case 4:
        sF66Resource = ResourceManager_LoadImage(0x26);
        resource = (u8*)UiScript_Load(0xCF);
        break;
    case 5:
        sF66Resource = ResourceManager_LoadImage(0x27);
        resource = (u8*)UiScript_Load(0xE9);
        break;
    case 6:
        sF66Resource = ResourceManager_LoadImage(0x28);
        resource = (u8*)UiScript_Load(0x90);
        break;
    case 7:
        sF66Resource = ResourceManager_LoadImage(0x29);
        resource = (u8*)UiScript_Load(0x97);
        break;
    case 8:
        sF66Resource = ResourceManager_LoadImage(0x2A);
        resource = (u8*)UiScript_Load(0xCC);
        break;
    case 9:
        sF66Resource = ResourceManager_LoadImage(0x2B);
        resource = (u8*)UiScript_Load(0x9E);
        break;
    case 10:
        resource = (u8*)UiScript_Load(0x8F);
        break;
    }
    UiScript_LoadResources(resource, 0);
    allocation = MainPool_AllocState(main_pool_get_available(), 0);
    D_82E0760C = (u8*)UiScript_Build(allocation, resource);
    MainPool_FinalizeAllocation(allocation);
    func_82E0424C(scene);
    func_82E04734();
}

void func_82E0424C(s32 arg0) {
    s32 pad[5];
    s32 i;
    u32 j;
    s32 index;
    s32 id;
    s32 id2;
    s32 max;

    *(F66TimerTable *)&D_82E07130 = D_82E04F84;
    D_82E07130 = -1; // PORT: the table's first word (the frame counter's start) is -1 in the ROM; the lifted copy reads 0
    switch (arg0) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 8: case 9:
        for (i = 0, index = 0; index != 100; i += 0x100, index += 10) {
            id = 0x675F3030 + (i & 0xFFFFFFFF);
            j = 0;
            id2 = 0x635F3030 + (i & 0xFFFFFFFF);
            for (; j != 10; j++) {
                UiNode_SetCallback(UiTree_FindNode(D_82E0760C, id + j), func_82E00020, (s32)(index + j));
                UiNode_SetCallback(UiTree_FindNode(D_82E0760C, id2 + j), func_82E0048C, (s32)(index + j));
            }
        }
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x696D6773), func_82E00700, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x696D6765), func_82E00700, 1);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x6A5F696F), func_82E00868, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x655F696F), func_82E00868, 1);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x655F7370), func_82E0248C, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x656E6466), func_82E007F0, 0);
        break;
    case 7:
        for (i = 0, index = 0, max = 100; index != max; i += 0x100, index += 10) {
            j = 0;
            id = 0x675F3030 + (i & 0xFFFFFFFF);
            for (; j != 10; j++) {
                UiNode_SetCallback(UiTree_FindNode(D_82E0760C, id + j), func_82E00E5C, (s32)(index + j));
            }
        }
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x706F5F31), func_82E017E0, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x706F5F32), func_82E017E0, 1);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x706F5F33), func_82E017E0, 2);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x3230666F), func_82E017E0, 3);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x3234666F), func_82E017E0, 4);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x696D6731), func_82E01898, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x655F696F), func_82E01A00, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x655F7370), func_82E0248C, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x656E6467), func_82E019B0, 0);
        break;
    case 10:
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x675F7469), func_82E01CE8, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x6A5F696F), func_82E00868, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x7469746C), func_82E02378, 0);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x615F6231), func_82E02378, 1);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x615F6232), func_82E02378, 2);
        UiNode_SetCallback(UiTree_FindNode(D_82E0760C, 0x615F6233), func_82E02378, 3);
        break;
    }
}

void func_82E04734(void) {
    s32 i;
    for (i = 0; i < 100; i++) {
        D_82E05968[i].state = 0;
        D_82E05968[i].x = sFirstBounds.dimensions.width;
        D_82E05968[i].adjusted = D_82E05968[i].source - sFirstBounds.dimensions.height;
        D_82E05968[i].old = D_82E05968[i].source;
    }
}

// PORT: Gfx_AllocDisplayList is declared in port_types.h

void func_82E047C4(u8 *arg0) { // PORT: arg0 is the image pointer (was s32)
    Vtx *vertices;
    s32 y;
    s32 count;
    s32 offset;
    u8 *image;
    u8 alpha;

    vertices = (Vtx *)Gfx_AllocDisplayList(0xA00);
    count = 0xF0;
    y = 0x78;
    if (vertices != 0) {
        alpha = sF66ModelObj0.materialAlpha;
        gSPDisplayList(D_800D0510++, D_82E05550);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, alpha);
        // 40 rows of 6 pixels: 0x25800 / 0xF00. `count` steps 6 per row
        // like `y`, and its final value is never read.
        for (offset = 0, image = arg0; offset != 0x25800;
             offset += 0xF00, image += 0xF00) {
            Gfx_SetVertexAttributes(vertices, -0xA0, y, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            Gfx_SetVertexAttributes(vertices + 1, -0xA0, y - 6, 0, 0, 0xC0, 0xFF, 0xFF, 0xFF, 0xFF);
            Gfx_SetVertexAttributes(vertices + 2, 0xA0, y - 6, 0, 0x2800, 0xC0, 0xFF, 0xFF, 0xFF, 0xFF);
            Gfx_SetVertexAttributes(vertices + 3, 0xA0, y, 0, 0x2800, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            gDPSetTextureImage(D_800D0510++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, image);
            gDPSetTile(D_800D0510++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 0x50, 0, G_TX_LOADTILE, 0,
                       G_TX_CLAMP, 0, 0, G_TX_CLAMP, 0, 0);
            gDPLoadSync(D_800D0510++);
            gDPLoadTile(D_800D0510++, G_TX_LOADTILE, 0, 0, 0x4FC, 0x14);
            gDPPipeSync(D_800D0510++);
            gDPSetTile(D_800D0510++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 0x50, 0, G_TX_RENDERTILE, 0,
                       G_TX_CLAMP, 0, 0, G_TX_CLAMP, 0, 0);
            gDPSetTileSize(D_800D0510++, G_TX_RENDERTILE, 0, 0, 0x4FC, 0x14);
            gSPVertex(D_800D0510++, vertices, 4, 0);
            gSP2Triangles(D_800D0510++, 0, 1, 2, 0, 0, 2, 3, 0);
            vertices += 4;
            // The unsigned 6 keeps this update distinct from the `y - 6`
            // vertex arguments, so uopt does not reuse the truncated loop
            // value there; `y` stays in $s4 and the tail is `addiu s4,s4,-6`.
            y -= 6U;
            count -= 6;
        }
        // FAKE: two dead compares. The first keeps the write-only counter
        // alive for uopt's register walk; the second makes that walk reach
        // the counter just before the shared 0xF510A000 tile-constant web,
        // so they take the last two slots in order: $s7 and $fp. Without
        // both the counter is deleted (198 instructions, score 2405); with
        // either one alone the counter and tile constant swap registers
        // (score 40).
        if (count) { }
        if (count == 0xF510A000) { }
    }
}

s32 func_82E04AE4(s32 arg0, s32 arg1) {
    if ((arg0 != 0) && (arg0 == 5)) {
        func_82E047C4((u8 *)Fragment66_RenderTarget(0)->img_p);
        GeoRender_ApplyMaterialState();
    }
    return 0;
}

/* mkdraft:func_82E04B28 begin */
// PORT: Gfx_AllocDisplayList is declared in port_types.h

void func_82E04B28(u8 *arg0) { // PORT: arg0 is the image pointer (was s32)
    Vtx *vertices;
    u8 *image;
    s32 y;
    s32 height; // Counts 0xF0 down in step with y and is never read; the empty `if` at the end of the function keeps it live in $fp.
    s32 offset;
    s16 top;
    s16 bottom;
    s32 alpha;

    vertices = Gfx_AllocDisplayList(0xA00);
    height = 0xF0;
    y = 0x78;
    if (vertices != 0) {
        gSPDisplayList(D_800D0510++, D_82E05578);
        alpha = sF66ModelObj1.materialAlpha;
        if (sF66ModelObj0.materialAlpha < alpha) {
            alpha = sF66ModelObj0.materialAlpha;
        }
        gDPSetEnvColor(D_800D0510++, 0xF0, 0xC8, 0x7D, alpha);
        offset = 0;
        image = arg0;
        for (; offset < 0x25800; offset += 0xF00) {
            top = y;
            Gfx_SetVertexAttributes(vertices, -0xA0, top, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            // The unsigned 6 keeps this subtraction a distinct expression from the loop update `y += -6`, so the
            // untruncated difference gets a register of its own instead of being reused from the loop tail; the
            // assignment keeps the low halfword. With a signed 6, uopt CSEs the two and diff score is 2230.
            bottom = y - 6U;
            Gfx_SetVertexAttributes(vertices + 1, -0xA0, bottom, 0, 0, 0xC0, 0xFF, 0xFF, 0xFF, 0xFF);
            Gfx_SetVertexAttributes(vertices + 2, 0xA0, bottom, 0, 0x2800, 0xC0, 0xFF, 0xFF, 0xFF, 0xFF);
            Gfx_SetVertexAttributes(vertices + 3, 0xA0, top, 0, 0x2800, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            gDPSetTextureImage(D_800D0510++, G_IM_FMT_IA, G_IM_SIZ_16b, 320, image);
            gDPSetTile(D_800D0510++, G_IM_FMT_IA, G_IM_SIZ_16b, 0x50, 0, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0, G_TX_CLAMP, 0, 0);
            gDPLoadSync(D_800D0510++);
            gDPLoadTile(D_800D0510++, G_TX_LOADTILE, 0, 0, 0x13F << 2, 5 << 2);
            gDPPipeSync(D_800D0510++);
            gDPSetTile(D_800D0510++, G_IM_FMT_IA, G_IM_SIZ_16b, 0x50, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, 0, 0, G_TX_CLAMP, 0, 0);
            gDPSetTileSize(D_800D0510++, G_TX_RENDERTILE, 0, 0, 0x13F << 2, 5 << 2);
            gSPVertex(D_800D0510++, vertices, 4, 0);
            gSP2Triangles(D_800D0510++, 0, 1, 2, 0, 0, 2, 3, 0);
            image += 0xF00;
            vertices += 4;
            y += -6;
            height += -6;
        }
    }
    if (height) { // FAKE: empty; keeps the write-only height counter in $fp. Without it that callee-saved register holds the hoisted 0xFD70013F instead and diff score is 2390.
    }
}
/* mkdraft:func_82E04B28 end */

s32 func_82E04E60(s32 arg0, s32 arg1) {
    if ((arg0 != 0) && (arg0 == 5)) {
        func_82E04B28((u8 *)Fragment66_RenderTarget(0)->img_p);
        GeoRender_ApplyMaterialState();
    }
    return 0;
}
