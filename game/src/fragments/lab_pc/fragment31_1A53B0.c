#include <string.h>
#include "global.h"
#include "fragment31.h"
#include "C180.h"
#include "47580.h"
#include "fragment30_globals.h"


typedef struct LabPCListExchangeMotion {
    u8 *lists[2];
    s8 rows[2];
    u8 columns[2];
    s32 rename;
    s8 names[2][32];
} LabPCListExchangeMotion;


extern void func_8820AAD0(s16, s16, void *);

void LabPC_DrawListFadeHighlights(void) {
    s16 x;
    s16 y;
    LabPCListFadeMotion *motion = D_8800EF54;

    func_88230E38();
    x = motion->column * 297 + 71;
    y = motion->row * 27 + 125;
    gDPFillRectangle(D_800D0510++, x, y, x + 197, y + 26);
}

void LabPC_DrawListFadeEntry(void) {
    s16 half;
    s16 alpha;
    LabPCListFadeMotion *motion = D_8800EF54;

    func_88230D80(&half, &alpha);
    if (half < D_8800EF58) {
        Font_SetEnvColor(255, 255, 255, alpha);
        func_8820AAD0((s16)(motion->column * 297 + 77), (s16)(motion->row * 27 + 128), (u8 *)motion->list + 8);
    }
}

extern void func_88005B60(s32, void (*)(void), void (*)(void), void (*)(void));
void func_882322B8(void) {
    func_88005B60(9, LabPC_DrawListFadeHighlights, LabPC_DrawListFadeEntry, func_8820908C);
}

void LabPC_MarkUnflaggedListEntries(u8 *state) {
    u8 **entry = (u8 **)((Box *)state)->entries; // PORT: named pointer
    u32 i;

    for (i = 0; i < state[21]; i++, entry++) {
        if ((((*entry)[38] & 1) != 0) == 0) {
            (*entry)[36] = 70;
        }
    }
}

void LabPC_DrawListExchangeHighlights(void) {
    s32 i;
    s16 x;
    s16 y;
    LabPCListExchangeMotion *motion = D_8800EF54;

    gDPPipeSync(D_800D0510++);
    gDPSetFillColor(D_800D0510++, 0x2AFF2AFF);
    for (i = 0; i != 2; i++) {
        if (motion->rows[i] != -1) {
            x = motion->columns[i] * 311 + 52;
            y = motion->rows[i] * 27 + 125;
            gDPFillRectangle(D_800D0510++, x, y, x + 222, y + 25);
        }
    }
}

void LabPC_SetListExchangeAlphaCompare(u8 alpha) {
    gDPPipeSync(D_800D0510++);
    if (alpha == 255) {
        gDPSetAlphaCompare(D_800D0510++, G_AC_NONE);
    } else {
        gDPSetAlphaCompare(D_800D0510++, G_AC_DITHER);
    }
    Font_SetEnvColor(255, 255, 255, alpha);
}

// The list's entry pointer and four metadata bytes are exchanged together.



void LabPC_DrawListExchangeEntries(void) {
    LabPCListExchangeMotion *motion = (D_8800EF50.data);
    s32 i;
    s16 half;
    s16 alpha;
    s16 x;
    s16 y;
    u8 *saved_list;

    func_88230D80(&half, &alpha);
    if (half >= D_8800EF50.count) {
        alpha = -alpha;
        if (half == D_8800EF50.count) {
            switch (D_8800EF50.mode) {
            case 10:
            case 11:
            case 12:
                if (D_8800EF50.mode == 10) {
                    // PORT: the entries pointer is a host pointer at the end of Box, not the N64's word at +0x10
                    // (swapping 12 bytes from +0x10 overwrote the group pointer); the four bytes are capacity, count, ...
                    {
                        Box *box0 = (Box *)motion->lists[0];
                        Box *box1 = (Box *)motion->lists[1];
                        BoxEntry58 **entries = box0->entries;
                        u8 metadata[4];

                        box0->entries = box1->entries;
                        box1->entries = entries;
                        memcpy(metadata, &box0->capacity, 4);
                        memcpy(&box0->capacity, &box1->capacity, 4);
                        memcpy(&box1->capacity, metadata, 4);
                    }
                    *(s32 *)(motion->lists[1] + 12) = 1;
                    *(s32 *)(motion->lists[0] + 12) = *(s32 *)(motion->lists[1] + 12);
                } else {
                    func_88201E28(motion->lists[0], motion->lists[1]);
                    saved_list = motion->lists[0];
                    motion->lists[0] = motion->lists[1];
                    motion->lists[1] = saved_list;
                }
                if (motion->rename) {
                    for (i = 0; i != 2; i++) {
                        HAL_Strcpy(D_88234670[((Box *)motion->lists[i])->group->index - 1][motion->lists[i][4]], motion->names[i]);
                    }
                }
                switch (D_8800EF50.mode) {
                case 10:
                case 12:
                    for (i = 0; i != 2; i++) {
                        LabPC_MarkUnflaggedListEntries(motion->lists[i]);
                    }
                    break;
                }
                break;
            case 13:
                HAL_Strcpy(D_88234670[((Box *)motion->lists[0])->group->index - 1][motion->lists[0][4]], motion->names[0]);
                break;
            }
        }
    }
    for (i = 0; i != 2; i++) {
        if (motion->rows[i] != -1) {
            x = motion->columns[i] * 311 + 58;
            y = motion->rows[i] * 27 + 128;
            if (motion->rename) {
                LabPC_SetListExchangeAlphaCompare(alpha);
            } else {
                LabPC_SetListExchangeAlphaCompare(255);
            }
            func_882129DC(x, y, (const char *)D_88234670[((Box *)motion->lists[i])->group->index - 1][motion->lists[i][4]]);
            if (D_8800EF50.mode == 13) {
                LabPC_SetListExchangeAlphaCompare(255);
            } else {
                LabPC_SetListExchangeAlphaCompare(alpha);
            }
            func_88212A3C(x, y, motion->lists[i][21]);
        }
    }
}

void func_88232820(s32 arg0) {
    func_88005B60(arg0, LabPC_DrawListExchangeHighlights, LabPC_DrawListExchangeEntries, func_882114EC);
}
