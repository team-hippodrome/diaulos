#include "global.h"
#include "fragment21.h"
#include "audio_cue_dispatch.h"
#include "4CC20.h"
#include "enhancements/enhancements.h" // PORT: the castle's Cup format

// PORT: the castle's Cup format (glc_cups.c): every node of the cursor's cup shows as hovered, not just the cursor's.
static s32 Castle_IsHovered(s32 idx) {
    return idx == gCastle.cursor ||
           Port_GlcCup_SameCup(gCastle.config->entries[idx].trainerId, gCastle.config->entries[gCastle.cursor].trainerId);
}

/* func_82500780 is in its own file so that its function static
 * D_82508F7C can be pinned (see datamig_bss.ld). PORT: that static is
 * gCastle.blinkCount, the 0x14 halfword of D_82508F68. */


#ifndef ROUND_MAX
#define ROUND_MAX(x) ((x) + ((x) > 0.0f ? 0.5f : -0.5f))
#endif

extern s32 D_82508798;
// PORT: ResourceManager_GetTexture is declared in port_types.h
// 'l_00'-style nodes of each entry; userData is the entry index, plus 0x100 for the entry's second node.
s32 func_82500780(s32 arg0, UiNode *arg1) {
    s32 idx;
    s32 sub;
    CastleSlot *slot;
    CastleMenuConfig *state;
    UiImageNode *image = UI_IMAGE(arg1);
    void *tex; // PORT: a pointer (was 32-bit)
    s32 show;
    f32 alpha;
    s32 flag;

    sub = (u32)(uintptr_t)arg1->userData >> 8;
    state = gCastle.config;
    idx = (s32)(uintptr_t)arg1->userData & 0xFF;
    slot = &gCastleSlots[idx];
    tex = ResourceManager_GetTexture(image->archive, image->entry);
    alpha = 0.0f;
    flag = 0;
    switch (arg0) {
        case 0:
            image->renderMode = 2;
            if (sub < 2) {
                slot->nodePos[sub].x = arg1->x;
                slot->nodePos[sub].y = arg1->y;
            }
            arg1->status &= 0xFFFD;
            break;
        case 1:
            if (slot->lcNode != NULL) {
                memcpy(image->primColor, UI_TEXT(slot->lcNode)->color, 4);
                memcpy(image->envColor, UI_TEXT(slot->lcNode)->color2, 4);
            }
            switch (state->mode) {
                case 2:
                    show = 1;
                    if (slot->enabled != 0) {
                        alpha = func_825003DC(D_82508798 - idx * 10, D_8250879C, D_825087A0, D_825087A4, D_825087A8, &flag);
                    } else {
                        show = 0;
                    }
                    break;
                case 1:
                    if (slot->enabled != 0) {
                        show = 1;
                        if (!Castle_IsHovered(idx)) {
                            alpha = 1.0f;
                        } else {
                            alpha = func_825003DC(D_82508798, D_825087AC, D_825087B0, D_825087B4, D_825087B8, &flag);
                        }
                    } else if (!Castle_IsHovered(idx)) {
                        show = 0;
                    } else {
                        alpha = func_825003DC(D_82508798, D_825087AC, D_825087B0, D_825087B4, D_825087B8, &flag);
                        show = 1;
                    }
                    break;
                default:
                    if (slot->enabled != 0) {
                        show = 1;
                        if (!Castle_IsHovered(idx)) {
                            alpha = 1.0f;
                        } else {
                            alpha = func_825003DC(D_82508798, D_825087AC, D_825087B0, D_825087B4, D_825087B8, &flag);
                            if (gCastle.waitTimer > 0 && flag != 0) {
                                if (gCastle.blinkCount < 4) {
                                    gCastle.blinkCount++;
                                }
                                if (gCastle.blinkCount == 2) {
                                    Audio_PlayCue(1);
                                }
                            }
                        }
                    } else {
                        show = 0;
                    }
                    break;
            }
            if (show) {
                image->primColor[3] = (s32)ROUND_MAX(255.0f * alpha);
                arg1->x = slot->nodePos[sub].x;
                arg1->y = slot->nodePos[sub].y;
                func_825004A4(arg1->x, arg1->y, (u16 *)tex, 1.0f, image->primColor, image->envColor, state->unk_10);
                if (flag != 0 && gCastle.waitTimer > 0) {
                    Audio_PlayCue(0x10F);
                }
            }
            if (idx == 0 && gCastle.paused == 0) {
                D_82508798++;
            }
            break;
    }
    return 0;
}
