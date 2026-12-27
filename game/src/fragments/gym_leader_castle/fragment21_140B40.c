#include "global.h"
#include "enhancements/enhancements.h" // PORT: extra Gym Leader Castle trainers, the castle's Cup format
#include "fragment21.h"
#include "4F800.h" // PORT: UiTextNode_Draw / UiImageNode_Draw for the Cup format's labels
#include <string.h>

// PORT: the fragment's .bss state, C-owned and host-typed (see fragment21.h).
Fragment21SelectionState gCastleScreen; // D_82508D00
CastleSlot gCastleSlots[10];            // D_82508D10
CastleState gCastle;                    // D_82508F68
InitCAE0 *D_82508680;

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: BinArchive_GetFile is declared in port_types.h
void Save_CommitTypedRecord(s32, s32);
s32 Save_FlushBank(s32);
void Save_SetRoundProgress(void*, s32);
s32 func_82507BBC(void);
void func_82507BD0(void);


/* Declarations carried over from fragment21_13FFA0.c, which this file
 * continued before func_82500780 was given its own file. */
extern f32 D_80088E50[];
extern Gfx *D_800D0510;
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
// PORT: D_80094E78 is declared in a header
extern s32 Texture_LoadBlock(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
#ifndef ROUND_MAX
#define ROUND_MAX(x) ((x) + ((x) > 0.0f ? 0.5f : -0.5f))
#endif

// 'y_00'-style node of each entry: bobs next to the cursor entry while input is open.
// PORT: the castle's Cup format (glc_cups.c) points a hand at every gym of the cursor's cup, as Stadion does; the
// Elite Four room keeps one (its four rooms and Lance are one cup).
static s32 Castle_CupHand(s32 index) {
    return gCastle.config != &D_825086CC && gCastleSlots[index].visible != 0 &&
           Port_GlcCup_SameCup(gCastle.config->entries[index].trainerId,
                               gCastle.config->entries[gCastle.cursor].trainerId);
}

s32 func_82500BC0(s32 arg0, UiNode *arg1) {
    s32 index;
    CastleSlot *slot;
    s32 offset;

    index = (s32)(intptr_t)arg1->userData;
    slot = &gCastleSlots[index];
    switch (arg0) {
        case 0:
            UI_IMAGE(arg1)->renderMode = 0x21;
            slot->yPos.x = arg1->x;
            slot->yPos.y = arg1->y;
            break;
        case 1:
            if (gCastle.unk_16 != 0) {
                if (index != gCastle.cursor && !Castle_CupHand(index)) {
                    arg1->status &= 0xFFFD;
                    arg0 = D_825087BC;
                } else {
                    arg0 = D_825087BC;
                    arg1->status |= 2;
                    if (arg0 < 6) {
                        offset = arg0;
                    } else {
                        offset = 12 - arg0;
                    }
                    arg1->x = slot->yPos.x + offset;
                    arg1->y = slot->yPos.y;
                }
            } else {
                arg1->status &= 0xFFFD;
                arg0 = D_825087BC;
            }
            if (index == 0 && gCastle.paused == 0) {
                arg0 = (s16)((arg0 + 1) % 12);
                D_825087BC = arg0;
            }
            break;
    }
    return 0;
}

// 'r_cl': colour holder of the window frame.
s32 func_82500CF0(s32 arg0, UiNode *arg1) { s32 index = (s32)(intptr_t)arg1->userData; if (arg0 != 0) { if (arg0 != 1) { } } else { gCastle.fade.clNodes[index] = arg1; } return 0; }

// 'r_rg': the frame image, faded with the window.
s32 func_82500D24(s32 arg0, UiNode *arg1) { s32 index = (s32)(intptr_t)arg1->userData; switch (arg0) { case 0: gCastle.fade.rgNodes[index] = arg1; break; case 1: UI_IMAGE(arg1)->primColor[3] = gCastle.fade.alpha; break; } return 0; }

extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_LoadBlock(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
// 'clmp': stretches its image left and right of the 'r_rg' frame.
s32 func_82500D68(s32 arg0, UiNode *arg1) {
    s32 index;
    u8 *tex;
    s32 w;
    u16 *bar;
    UiImageNode *rec;
    s32 x;
    s32 y;
    s32 h;

    index = (s32)(intptr_t)arg1->userData;
    switch (arg0) {
        case 0:
            arg1->status &= 0xFFFD;
            break;
        case 1:
            tex = (u8 *)ResourceManager_GetTexture(UI_IMAGE(arg1)->archive, UI_IMAGE(arg1)->entry);
            if (tex == NULL) {
                break;
            }
            rec = UI_IMAGE(gCastle.fade.rgNodes[index]);
            if (rec == NULL) {
                break;
            }
            bar = (u16 *)ResourceManager_GetTexture(rec->archive, rec->entry); // texture header: width, height
            gSPDisplayList(D_800D0510++, D_80094E38);
            gDPSetEnvColor(D_800D0510++, 255, 255, 255, gCastle.fade.alpha);
            Texture_LoadBlock(tex);
            y = rec->node.y;
            h = bar[1];
            w = rec->node.x;
            GfxRect_DrawTextured(0, y, w, h, 0, 0, 0, 1024, 0);
            x = bar[0] + rec->node.x;
            GfxRect_DrawTextured(x, y, 640 - x, h, 0, 0, 0, 1024, 0);
            break;
    }
    return 0;
}

extern Gfx *D_800D0510;
// PORT: D_80094E78 is declared in a header
// PORT: D_80094F50 is declared in a header
// PORT: Texture_Draw is declared in port_types.h

void func_82500EF4(s32 x, s32 y, void *tex, u8 *env, u8 *prim) {
    gSPDisplayList(D_800D0510++, D_80094E78);
    gDPSetAlphaDither(D_800D0510++, G_AD_NOISE);
    gDPSetAlphaCompare(D_800D0510++, G_AC_DITHER);
    gDPSetEnvColor(D_800D0510++, ((Color_RGBA8 *)env)->r, ((Color_RGBA8 *)env)->g, ((Color_RGBA8 *)env)->b, ((Color_RGBA8 *)env)->a);
    gDPSetPrimColor(D_800D0510++, 0, 0, ((Color_RGBA8 *)prim)->r, ((Color_RGBA8 *)prim)->g, ((Color_RGBA8 *)prim)->b, ((Color_RGBA8 *)prim)->a);
    Texture_Draw(x, y, tex, 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h

// 'r_li': drawn in the 'r_cl' colours.
s32 func_82501034(s32 arg0, UiNode *arg1) {
    s32 index;
    UiImageNode *image = UI_IMAGE(arg1);
    UiNode *colors;

    index = (s32)(intptr_t)arg1->userData;
    switch (arg0) {
        case 0:
            image->renderMode = 2;
            arg1->status &= 0xFFFD;
            break;
        case 1:
            colors = gCastle.fade.clNodes[index];
            if (colors != NULL) {
                memcpy(image->primColor, UI_TEXT(colors)->color, 4);
                memcpy(image->envColor, UI_TEXT(colors)->color2, 4);
            }
            image->primColor[3] = gCastle.fade.unk_0A;
            func_82500EF4(arg1->x, arg1->y, ResourceManager_GetTexture(image->archive, image->entry), image->primColor, image->envColor);
            break;
    }
    return 0;
}

// 'wind': the window panel; follows the fade's size while it opens.
s32 func_825010F8(s32 arg0, UiNode *arg1) {
    s32 index;
    s32 dx;
    Fragment21Fade *fade = &gCastle.fade;
    UiPanelNode *panel = UI_PANEL(arg1);

    index = (s32)(intptr_t)arg1->userData;
    switch (arg0) {
        case 0:
            fade->windPos[index].x = arg1->x;
            fade->windPos[index].y = arg1->y;
            fade->windWidth[index] = arg1->width;
            fade->windHeight[index] = arg1->height;
            fade->fillWidth[index] = panel->fillWidth;
            fade->fillHeight[index] = panel->fillHeight;
            break;
        case 1:
            if (fade->flags & 1) {
                arg1->status |= 2;
                arg1->width = fade->width;
                arg1->height = fade->height;
                dx = arg1->width - fade->windWidth[index];
                arg0 = arg1->height - fade->windHeight[index];
                panel->fillWidth = fade->fillWidth[index] + dx;
                if (panel->fillWidth < 0) {
                    panel->fillWidth = 0;
                }
                panel->fillHeight = fade->fillHeight[index] + arg0;
                if (panel->fillHeight < 0) {
                    panel->fillHeight = 0;
                }
                arg1->x = fade->windPos[index].x + (fade->windWidth[index] - arg1->width) / 2;
            } else {
                arg1->status &= 0xFFFD;
            }
            break;
    }
    return 0;
}

// 'slif': shown once the window has its full size.
s32 func_82501244(s32 arg0, UiNode *arg1) { s32 index; Fragment21Fade *fade = &gCastle.fade; index = (s32)(intptr_t)arg1->userData; if ((arg0 != 0) && (arg0 == 1)) { if ((fade->windWidth[index] == fade->width) && (fade->windHeight[index] == fade->height)) { arg1->status |= 2; } else { arg1->status &= 0xFFFD; } } return 0; }

extern void *UiScript_Load(s32);
extern void UiScript_LoadResources(u8 *, s32 *);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void func_825012B4(void) {
    CastleMenuConfig *cfg;
    s32 i;
    void *resource;
    void *pool;
    UiNode *tree;

    cfg = gCastle.config;
    for (i = 0; i < 2; i++) {
        if (cfg->uiScripts[i] >= 0) {
            resource = UiScript_Load(cfg->uiScripts[i]);
            if (resource != NULL) {
                UiScript_LoadResources((u8 *)resource, NULL);
                pool = MainPool_AllocState(main_pool_get_available(), 0);
                gCastle.fade.trees[i] = UiScript_Build(pool, resource);
                MainPool_FinalizeAllocation(pool);
            } else {
                gCastle.fade.trees[i] = NULL;
            }
            gCastle.fade.clNodes[i] = NULL;
            tree = gCastle.fade.trees[i];
            if (tree != NULL) {
                UiNode_SetCallback(UiTree_FindNode(tree, 0x725F636C /* 'r_cl' */), func_82500CF0, (void *)(intptr_t)i);
                UiNode_SetCallback(UiTree_FindNode(tree, 0x725F7267 /* 'r_rg' */), func_82500D24, (void *)(intptr_t)i);
                UiNode_SetCallback(UiTree_FindNode(tree, 0x636C6D70 /* 'clmp' */), func_82500D68, (void *)(intptr_t)i);
                UiNode_SetCallback(UiTree_FindNode(tree, 0x725F6C69 /* 'r_li' */), func_82501034, (void *)(intptr_t)i);
                UiNode_SetCallback(UiTree_FindNode(tree, 0x77696E64 /* 'wind' */), func_825010F8, (void *)(intptr_t)i);
                UiNode_SetCallback(UiTree_FindNode(tree, 0x736C6966 /* 'slif' */), func_82501244, (void *)(intptr_t)i);
            }
        }
    }
}

/* mkdraft:func_82501490 begin */
//
// Fragment21 (0x82501490) cursor/selection result query. `mode` selects one of
// three rules; the rule value is the function result:
//
//   mode 1: config->0x26 == 0xB returns 0x100 unless flags bit 0 is set,
//           config->0x26 == 0xE returns 0x101 unless flags bit 1 is set,
//           and any other value returns 0.
//   mode 2: config->0x26 == 0xE returns 0x200 when kind == 3, else 0;
//           config->0x26 == 0xF compares the halfword at
//           ((s16 *)D_82508680)[1] against 0xF and, when it matches, stores -1
//           there and returns 0x201 (the store is skipped when `counter` is
//           non-zero); any other value returns 0.
//   mode 3: config->0x26 == 0x18 returns 0, flags bit 2 clear returns 0x300,
//           flags bit 3 set returns 0, otherwise 0x301 if all eight low bits of
//           D_82508FCE are set and 0 if one is clear.
//
s32 func_82501490(s32 mode, s32 kind, CastleMenuEntry *config, u8 flags, s32 counter) {
    s32 result = 0;
    u16 *maskBits;
    s32 index;

    switch (mode) {
    default:
        goto finished;

    case 1:
        // PORT: the castle's Cup format (glc_cups.c) hides the Elite Four's node, so their intro plays at once
        if (Port_GlcCup_Active() && Port_GlcCup_EliteFourIntroDue(D_82508680->flag != 0, flags)) {
            result = 0x101;
            goto finished;
        }
        switch (config->trainerId) {
        case 0xB:
            if (flags & 1) {
                break;
            }
            result = 0x100;
            goto finished;
        case 0xE:
            if (flags & 2) {
                break;
            }
            result = 0x101;
            goto finished;
        default:
            goto finished;
        }
        break;

    case 2:
        switch (config->trainerId) {
        case 0xE:
            if (kind != 3) {
                break;
            }
            result = 0x200;
            goto finished;
        case 0xF:
            if (D_82508680->value4 != 0xF) {
                break;
            }
            result = 0x201;
            if (counter != 0) {
                break;
            }
            D_82508680->value4 = -1;
            goto finished;
        default:
            goto finished;
        }
        break;

    case 3:
        if (config->trainerId == 0x18) {
            break;
        }
        if (!(flags & 4)) {
            result = 0x300;
            goto finished;
        }
        if (flags & 8) {
            break;
        }
        maskBits = &gCastle.save.unk_02;
        result = 0x301;
        index = 0;
        while (1) {
            if ((*maskBits & (1 << index)) == 0) {
                result = 0;
                goto finished;
            }
            index++;
            if (index == 8) {
                break;
            }
        }
    }
finished:
    return result;
}
/* mkdraft:func_82501490 end */

extern void Audio_RequestIfChanged(s32);
void func_825015D8(u16 arg0)
{
    Fragment21Fade *fade = &gCastle.fade;
    fade->id = arg0;
    fade->flags = 0;
    fade->mode = 1;
    fade->timer = 0;
    fade->state = 0;
    fade->unk_0A = 0;
    fade->alpha = 0;
    fade->width = 0x30;
    fade->height = 0x30;
    fade->flags &= 0xFFFE;
    func_825085E4();
    switch (arg0) {
        case 0x100:
            Audio_RequestIfChanged(0x45);
            fade->flags |= 2;
            break;
        case 0x101:
            Audio_RequestIfChanged(0x55);
            fade->flags &= 0xFFFD;
            fade->flags |= 8;
            break;
        case 0x200:
            Audio_RequestIfChanged(0x5B);
            fade->flags |= 2;
            fade->flags |= 4;
            break;
        case 0x201:
            Audio_RequestIfChanged(0x5C);
            fade->flags |= 2;
            break;
        case 0x300:
            Audio_RequestIfChanged(0x54);
            fade->flags |= 2;
            fade->flags |= 8;
            fade->flags |= 0x10;
            break;
        case 0x301:
            Audio_RequestIfChanged(0x5D);
            fade->flags |= 2;
            fade->flags |= 4;
            break;
        default:
            Audio_RequestIfChanged(0x45);
            break;
    }
}

void func_82501754(Fragment21Fade *fade) {
    s32 mask = 0;
    s32 enabled;

    switch (fade->id) {
        case 0x100:
            mask = 1;
            break;
        case 0x101:
            mask = 2;
            break;
        case 0x300:
            mask = 4;
            break;
        case 0x301:
            mask = 8;
            break;
    }

    if (mask != 0) {
        CASTLE_SAVE_FLAGS_SET(&gCastle, mask);
        enabled = (D_82508680->flag != 0) ? 1 : 0;
        if (Port_GlcCup_Active()) {
            // PORT: the castle's Cup format (glc_cups.c) keeps its cutscene flags apart from the save, which holds
            // the castle's own progress (the map shows a view of the cup progress)
            Port_GlcCup_SetDemo(enabled, CASTLE_SAVE_FLAGS(&gCastle));
            return;
        }
        Save_SetRoundProgress(&gCastle.save, enabled);
        Save_CommitTypedRecord(20, 0);
        Save_FlushBank(3);
    }
}

extern void Audio_PlayCue(s32);
void func_82501814(Fragment21Fade *fade) {
    static s16 D_825087C0 = 0x1E;
    static s16 D_825087C4 = 0xA;
    static s16 D_825087C8 = 0x1E;
    static s16 D_825087CC = 0x4;
    static s16 D_825087D0 = 0x4;
    s32 idx;
    s16 *cnt = &gCastle.cursor;
    CastleMenuConfig *state;
    CastleMenuEntry *rec;
    CastleSlot *slot;
    s16 end2;
    s32 d;
    f32 x;

    idx = fade->id & 0xFF;
    switch (fade->state) {
    case 0:
        if (func_8250865C() != 0) {
            state = gCastle.config;
            if (fade->flags & 4) {
                if (fade->id == 0x301) {
                    *cnt = 8;
                } else {
                    *cnt += 1;
                }
            }
            rec = &state->entries[*cnt];
            slot = &gCastleSlots[*cnt];
            fade->timer = 0;
            fade->state = 1;
            Audio_PlayCue(0x119);
            func_82501754(fade);
            func_82502528();
            if (fade->flags & 2) {
                Fragment21_SetRecordColorTransition(0, UI_TEXT(slot->wiNode)->color, rec->unk_22, 0x31,
                                                    rec->unk_22, func_82502924(slot->trainerData),
                                                    CastleSlot_LastImage(slot));
                if (rec->unk_2C != 0) {
                    func_82507B18();
                } else {
                    Fragment21_RequestClose();
                }
                Port_GlcCupCards_CursorMoved(); // PORT: the castle's Cup format
            }
        }
        break;
    case 1:
        fade->timer += 1;
        if (fade->timer < D_825087C0) {
            x = ((f32)fade->timer * 255.0f) / (f32)D_825087C0;
            fade->unk_0A = (s32)(x + ((x > 0.0f) ? 0.5f : -0.5f));
        } else if (fade->timer < D_825087C0 + D_825087C4) {
            fade->unk_0A = 0xFF;
        } else {
            end2 = D_825087C0 + D_825087C4 + D_825087C8;
            if (fade->timer < end2) {
                d = fade->timer - D_825087C0 - D_825087C4;
                x = ((f32)d * 255.0f) / (f32)D_825087C8;
                fade->alpha = (s32)(x + ((x > 0.0f) ? 0.5f : -0.5f));
                fade->unk_0A = 0xFF - fade->alpha;
                if (d == D_825087C8 / 2) {
                    Audio_PlayCue(0x118);
                }
            } else {
                fade->timer = 0;
                fade->state = 2;
                fade->alpha = 0xFF;
                fade->unk_0A = 0;
                fade->flags |= 1;
            }
        }
        break;
    case 2:
        fade->timer += 1;
        if (fade->timer < D_825087CC) {
            if (fade->timer == 1) {
                Audio_PlayCue(0x11A);
            }
            x = ((f32)fade->timer * (f32)(fade->windWidth[idx] - 0x30)) / (f32)D_825087CC;
            fade->width = (s32)(x + ((x > 0.0f) ? 0.5f : -0.5f)) + 0x30;
        } else if (fade->timer < D_825087CC + D_825087D0) {
            d = fade->timer - D_825087CC;
            fade->width = fade->windWidth[idx];
            x = ((f32)(fade->windHeight[idx] - 0x30) * (f32)d) / (f32)D_825087D0;
            fade->height = (s32)(x + ((x > 0.0f) ? 0.5f : -0.5f)) + 0x30;
        } else {
            fade->width = fade->windWidth[idx];
            fade->height = fade->windHeight[idx];
            fade->state = 0x64;
        }
        break;
    case 0x64:
        fade->mode = 2;
        fade->timer = 0;
        fade->state = 0;
        fade->alpha = 0xFF;
        fade->unk_0A = 0;
        break;
    }
}

void func_82501CDC(Fragment21Fade *fade) {
    if (D_80087200->buttonsPressed & 0x8000) {
        fade->mode = 3;
        fade->timer = 0;
        fade->state = 0;
        fade->alpha = 0xFF;
        fade->unk_0A = 0;
    }
}


extern void Audio_PlayCue(s32);
extern void Audio_FadeOutMusic(s32);
extern s32 Display_GetRefreshRate(void);

void func_82501D18(Fragment21Fade *fade) {
    /* Timing statics; like func_82501814's, IDO only keeps them in
     * registers the retail way when they are function-scope statics. */
    static s16 D_825087D4 = 0xA;
    static s16 D_825087D8 = 4;
    static s16 D_825087DC = 4;
    s32 d;
    s32 idx;
    f32 t;
    f32 x;
    f32 t2;

    idx = fade->id & 0xFF;
    switch (fade->state) {
    case 0:
        fade->timer++;
        if (fade->timer < D_825087DC) {
            t = (f32)fade->timer / (f32)D_825087DC;
            if (fade->timer == 1) {
                Audio_PlayCue(0x11C);
            }
            x = (f32)(0x30 - fade->windHeight[idx]) * t;
            fade->height = (s32)(x + ((x > 0.0f) ? 0.5f : -0.5f)) + fade->windHeight[idx];
        } else if (fade->timer < D_825087D8 + D_825087DC) {
            d = fade->timer - D_825087DC;
            t2 = (f32)d / (f32)D_825087D8;
            fade->height = 0x30;
            fade->width = (s32)((f32)(0x30 - fade->windWidth[idx]) * t2 + (((f32)(0x30 - fade->windWidth[idx]) * t2 > 0.0f) ? 0.5f : -0.5f)) + fade->windWidth[idx];
        } else {
            fade->timer = 0;
            fade->state = 1;
            fade->flags &= ~1;
            fade->width = 0x30;
            fade->height = 0x30;
            Audio_PlayCue(gCastle.config->sfx);
        }
        break;
    case 1:
        fade->timer++;
        if (fade->timer < D_825087D4) {
            x = ((f32)fade->timer * 255.0f) / (f32)D_825087D4;
            fade->alpha = 0xFF - (s32)(x + ((x > 0.0f) ? 0.5f : -0.5f));
        } else {
            fade->timer = 0;
            fade->state = 2;
            fade->alpha = 0;
            func_82508620();
            if (fade->flags & 8) {
                Audio_FadeOutMusic(Display_GetRefreshRate() * 2);
            }
        }
        break;
    case 2:
        if (func_82508670()) {
            fade->state = 100;
            fade->timer = 0;
        }
        break;
    case 100:
        fade->mode = 0;
        fade->timer = 0;
        fade->state = 0;
        if (fade->flags & 0x10) {
            Audio_RequestIfChanged(gCastle.config->bgm);
        }
        break;
    }
}

/* Filler for D_825087E0..D_82508D07, which stay in the fragment21 data blob.
 * It keeps func_82502854's D_82508D08 at its retail offset from the
 * timing statics above (this .data is pinned in datamig_bss.ld). */
static u8 sFragment21DataGap[0x528] = { 0 };

void func_8250202C(void) {
    func_82508268();
    switch (gCastle.fade.mode) {                    /* irregular */
    case 1:
        func_82501814(&gCastle.fade);
        return;
    case 2:
        func_82501CDC(&gCastle.fade);
        return;
    case 3:
        func_82501D18(&gCastle.fade);
        return;
    }
}

extern void CellularTransition_Draw(void);
void func_825020A8(void) { u32 index; if (gCastle.fade.mode != 0) { CellularTransition_Draw(); if (func_8250865C() != 0) { index = gCastle.fade.id & 0xFF; UiTree_Draw(gCastle.fade.trees[index]); } } }


s32 func_82502104(void) {
    return gCastle.fade.mode == 0;
}

s32 func_82502114(void) {
    return gCastle.fade.id;
}

#ifndef ROUND_MAX
#define ROUND_MAX(x) ((x) + ((x) > 0.0f ? 0.5f : -0.5f))
#endif

// Cursor colours from the 'bg_c' text node's two colours, scaled by the cursor's place in the list.
void func_82502120(u8 *p0, u8 *p1, s32 arg2, s32 arg3, s32 arg4)
{
    UiTextNode *node = UI_TEXT(gCastle.bgColorNode);
    f32 scale;
    if (node != NULL)
    {
        if (arg4 < 0)
        {
            scale = 0.0f;
        }
        else
        {
            scale = ((f32) (arg2 - arg4)) / ((f32) ((arg3 - arg4) - 1));
            if (scale < 0.0f)
            {
                scale = 0.0f;
            }
        }
        p0[0] = (u8) ((s32) ROUND_MAX(((f32) node->color[0]) * scale));
        p0[1] = (u8) ((s32) ROUND_MAX(((f32) node->color[1]) * scale));
        p0[2] = (u8) ((s32) ROUND_MAX(((f32) node->color[2]) * scale));
        p0[3] = 0xFF;
        p1[0] = (u8) ((s32) ROUND_MAX(((f32) node->color2[0]) * scale));
        p1[1] = (u8) ((s32) ROUND_MAX(((f32) node->color2[1]) * scale));
        p1[2] = (u8) ((s32) ROUND_MAX(((f32) node->color2[2]) * scale));
        p1[3] = 0xFF;
    }
    else
    {
        // PORT: the N64 stored the word 0xFF (R, G, B = 0, A = 0xFF)
        UiColor_Set(p0, 0xFF);
        UiColor_Set(p1, 0xFF);
    }
}

s32 func_82502404(s16 *arg0, s16 *arg1, s32 arg2, u16 arg3, u8 arg4, s32 arg5, s32 arg6) {
    s32 result;
    s32 enabled;
    s32 i;
    s32 mask;
    s32 bit;

    result = 0;
    enabled = 0;
    switch (arg2) {
        case 2:
            if (arg5 == 0) {
                result = 1;
            } else if (D_82508680->value4 == 0xE) {
                result = 1;
            }
            if (arg6 == 0xE) {
                enabled = 1;
            } else {
                enabled = result;
            }
            break;
        case 3:
            if (arg6 == 0x18) {
                result = 1;
                mask = arg3;
                for (i = 0; i < 8; i++) {
                    bit = 1 << i;
                    if (!(mask & bit)) {
                        result = 0;
                        break;
                    }
                }
            } else {
                result = 1;
                mask = arg3;
            }
            bit = 1 << arg5;
            enabled = (mask & bit) != 0;
            break;
        case 1:
            if (arg5 == 0) {
                result = 1;
            } else {
                result = (arg3 & (1 << (arg5 - 1))) != 0;
            }
            enabled = result;
            break;
    }
    if (Port_GlcCup_HidesNode(arg2, arg6)) {
        result = 0; // PORT: the castle's Cup format (glc_cups.c): no Elite Four node on Johto's map, no Red on Kanto's
        enabled = 0;
    }
    *arg0 = result;
    *arg1 = enabled;
    return result;
}

// Clear bits of the current menu (save.unk_00 menu 1, save.pad_04 menu 2, save.unk_02 menu 3).
static u16 Castle_MenuClearBits(s32 menuKind) {
    switch (menuKind) {
    case 2:
        return CASTLE_SAVE_MENU2_FLAGS(&gCastle);
    case 3:
        return gCastle.save.unk_02;
    default:
        return gCastle.save.unk_00;
    }
}

void func_82502528(void) {
    u16 flags;
    s32 index;
    CastleMenuConfig *config = gCastle.config;

    flags = Castle_MenuClearBits(gCastle.menuKind);
    for (index = 0; index < config->count; index++) {
        func_82502404(&gCastleSlots[index].visible, &gCastleSlots[index].enabled, gCastle.menuKind, flags,
                      CASTLE_SAVE_FLAGS(&gCastle), index, config->entries[index].trainerId);
    }
}

extern s32 func_8006AB68(s32, s32, s32);
extern void func_8004C4B0();
// PORT: Text_GetString is declared in port_types.h
extern void Text_GetFaceTagArgs(s32 *, s32 *, void *);
extern u8* ResourceManager_LoadTrainerImage(u8* destination, s32 id, s32 index);// PORT: as defined in game/src/4CC20.c
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h


void func_82502634(s32 arg0, u16 arg1, u8 arg2, UiNode *arg3, CastleMenuEntry *arg4, s32 arg5) {
    s32 i;
    s32 j;
    s32 n;
    void *ret;
    MsgTable *tbl;
    MsgEntry *sub;
    CastleSlot *p0;
    CastleMenuEntry *rp;
    s32 a;
    s32 b;

    Port_GlcCupCards_LoadColors(); // PORT: the castle's Cup format: each gym's card colour (glc_cup_cards.c)
    for (i = 0; i < arg5; i++) {
        p0 = &gCastleSlots[i];
        rp = &arg4[i];
        func_82502404(&p0->visible, &p0->enabled, arg0, arg1, arg2, i, rp->trainerId);
        p0->lcNode = UiTree_FindNode(arg3, rp->nodeLC);
        p0->wiNode = UiTree_FindNode(arg3, rp->nodeWI);
        {
            s32 tableId = func_8006AB68(0x300, rp->trainerId, D_82508680->flag);
            // PORT: Port_GlcCup_LoadTable gives the castle's Cup format its cup tables (glc_cups.c), else BinArchive_GetFile
            p0->trainerData = Port_GlcCup_LoadTable(gCastleScreen.archive, tableId);
            Port_GlcExtra_TestPatchTable(p0->trainerData, tableId); // PORT: extra Gym Leader Castle trainers
        }
        if (p0->trainerData != NULL) {
            n = p0->trainerData[0];
            for (j = 0; j < 8; j++) {
                p0->images[j] = NULL;
                if (j < n) {
                    tbl = (MsgTable *)p0->trainerData;
                    sub = &tbl->e[j];
                    a = -1;
                    b = -1;
                    main_pool_push_state(0x746D7367); // 'tmsg'
                    func_8004C4B0(sub->id + 0x4C);
                    ret = Text_GetString(sub->id + 0x4C, 0);
                    if (ret != NULL) {
                        Text_GetFaceTagArgs(&a, &b, ret);
                    }
                    main_pool_pop_state(0x746D7367); // 'tmsg'
                    if (a != -1 && b != -1) {
                        p0->images[j] = ResourceManager_LoadTrainerImage(0, a, b);
                    }
                }
            }
        }
    }
}

// PORT: BinArchive_Open is declared in port_types.h
extern s32 RomTable_GetArchiveAddress(s32);
extern void Save_GetRoundProgress(void *, s32);
void func_82502854(s32 arg0) {
    s32 enabled;
    gCastleScreen.archive = BinArchive_Open((void *)(uintptr_t)RomTable_GetArchiveAddress(0xB), 0, 1, 1);
    gCastleScreen.cursor_index = 0;
    gCastleScreen.result_index = -1;
    memset(&gCastle, 0, sizeof(gCastle));
    gCastle.nextMenu = -1;
    enabled = (D_82508680->flag != 0) ? 1 : 0;
    Save_GetRoundProgress(&gCastle.save, enabled);
    if (Port_GlcCup_Active()) {
        // PORT: the castle's Cup format (glc_cups.c): the map shows the cup progress, not the castle's own
        u16 menu2;
        u8 demo;
        Port_GlcCup_MapBits(enabled, &gCastle.save.unk_00, &gCastle.save.unk_02, &menu2, &demo);
        CASTLE_SAVE_MENU2_FLAGS(&gCastle) = menu2;
        CASTLE_SAVE_FLAGS(&gCastle) = demo;
    }
}

s16 func_825028E8(u8 *arg0)
{
  s16 var_v1;
  var_v1 = -1;
  if (arg0 != NULL)
  {
    var_v1 = ((MsgTable *)arg0)->e[*arg0 - 1].pad[0] - 1;
  }
  return var_v1;
}

s16 func_82502924(u8 *arg0) {
    s16 result = -1;

    if (arg0) {
        result = ((MsgTable *)arg0)->e[*arg0 - 1].pad[1] - 1;
    }
    return result;
}


// Window records of the selected entry: positions and sizes from the menu tree's nodes.
static UiNode *Castle_FindNode(s32 id) {
    return UiTree_FindNode(gCastleScreen.uiTree, id);
}

void func_82502960(void) {
    s32 extra_w;
    CastleSlot *entry = &gCastleSlots[gCastle.cursor];
    CastleMenuConfig *menu = gCastle.config;
    CastleMenuEntry *selected = &menu->entries[gCastle.cursor];
    UiNode *node;
    s32 width;
    s32 height = 0;
    Vec2s p0;
    Vec2s p1;
    Vec2s p2;
    Vec2s p3;
    s32 w1 = 0;
    s32 h1 = 0;
    Vec2s p4;
    Vec2s p5;
    Vec2s corners[4];
    Vec2s extra;
    s32 k_width;
    s32 i;
    u8 color[4];

    p0.x = p0.y = 0;
    p1 = p0;
    p2 = p0;
    p3 = p0;
    memset(color, 0xFF, sizeof(color)); // N64: s32 -1
    width = 0;
    if (entry->wiNode != NULL) {
        memcpy(color, UI_TEXT(entry->wiNode)->color, 4);
    }
    func_8250684C();

    node = Castle_FindNode(0x4B5F5749); // 'K_WI'
    if (node != NULL) {
        p0.x = node->x;
        p0.y = node->y;
        width = node->width;
        height = node->height;
    }
    node = Castle_FindNode(0x475F4E4D); // 'G_NM'
    if (node != NULL) {
        p1.x = node->x;
        p1.y = node->y;
    }
    node = Castle_FindNode(0x545F3031); // 'T_01'
    if (node != NULL) {
        p2.x = node->x;
        p2.y = node->y;
    }
    node = Castle_FindNode(0x4B303030); // 'K000'
    if (node != NULL) {
        p3.x = node->x;
        p3.y = node->y;
    }
    node = Castle_FindNode(0x6B5F7730); // 'k_w0'
    k_width = node != NULL ? node->width : width;

    Fragment21_SetRecordDefaults(&p0, width, height, k_width, &p1, &p2, &p3, menu->unk_14, menu->unk_16);

    extra.x = extra.y = 0;
    if (menu->nodeIds[0] != 0) {
        node = Castle_FindNode(menu->nodeIds[0]);
        if (node != NULL) {
            extra.x = node->x;
            extra.y = node->y;
            extra_w = node->width;
            func_82506AA4((s16 *)&extra, extra_w, node->height);
        }
    }

    p4.x = p4.y = 0;
    p5 = p4;
    for (i = 0; i < 4; i++) {
        corners[i] = p4;
    }
    if (menu->nodeIds[1] != 0) {
        node = Castle_FindNode(menu->nodeIds[1]);
        if (node != NULL) {
            p4.x = node->x;
            p4.y = node->y;
            w1 = node->width;
            h1 = node->height;
        }
    }
    if (menu->nodeIds[2] != 0) {
        node = Castle_FindNode(menu->nodeIds[2]);
        if (node != NULL) {
            p5.x = node->x;
            p5.y = node->y;
        }
    }
    for (i = 0; i < 4; i++) {
        if (menu->nodeIds[3 + i] != 0) {
            node = Castle_FindNode(menu->nodeIds[3 + i]);
            if (node != NULL) {
                corners[i].x = node->x;
                corners[i].y = node->y;
            }
        }
    }

    func_825069F0(&p4, w1, h1, &p5, &corners[0], &corners[1], &corners[2], &corners[3]);
    Fragment21_CreateType1Record(0, color, selected->unk_22, func_82502924(entry->trainerData), CastleSlot_LastImage(entry));
    if (selected->unk_2C != 0) {
        Fragment21_CreateType1RecordWithValues(1, color, selected->unk_22, entry->images[0], entry->images[1], entry->images[2], entry->images[3]);
    }
    Port_GlcCupCards_HoverMade(); // PORT: the castle's Cup format shows a Johto cup's three leaders
    func_82507D90();
}

// Index of the entry with this trainer id (0 if none).
s32 func_82502DDC(CastleMenuEntry *arg0, s32 arg1, u16 arg2)
{
  s32 i;
  for (i = 0; i < arg1; i++)
  {
    if (arg2 == arg0[i].trainerId)
    {
      return i;
    }
  }
  return 0;
}

// Index + 1 of the entry with this trainer id (0 if none).
s32 func_82502E20(CastleMenuEntry *arg0, s32 arg1, s32 arg2)
{
  s32 result = 0;
  s32 i;
  for (i = 0; i < arg1; i++)
  {
    if (arg2 == arg0[i].trainerId)
    {
      result = i + 1;
      break;
    }
  }
  return result;
}

s32 func_82502E60(s32 arg0, s32 arg1, s32 arg2, CastleSlot *arg3, u16 arg4) {
    s32 result = 0;
    if (arg0 == 1 && arg2 != -1) {
        if (arg1 < 9) {
            if (arg3[arg1 + 1].visible == 0) result = 1;
        } else if ((arg4 & 1) == 0) { result = 1; }
    }
    return result;
}


// PORT: ResourceManager_LoadImage is declared in port_types.h
extern void Audio_PlayCue(s32);
extern void Audio_RequestIfChanged(s32);
extern void func_817000A4(void);
extern s32 func_81700974(s32, s32, s32, s32, const char *, u8 *, u8 *, s32); // PORT: as defined in fragment18 (arg4 is the text)
extern void func_81700C70(s32);
extern void UiScript_LoadResources(u8 *, s32 *);
// PORT: Text_GetString is declared in port_types.h
void func_82502EBC(s32 arg0, s32 arg1) {
    void *res;
    s32 a0v;
    u16 flags;
    CastleMenuConfig *cfg;
    CastleMenuEntry *list;
    s32 count;
    s32 v;
    s32 i;
    s32 v4C;
    s32 idx;
    s32 v44;
    s32 flag3C;
    void *pool;
    InitCAE0 *args = D_82508680;

    gCastle.menuKind = arg0;
    gCastle.bgColorNode = NULL;
    gCastle.unk_16 = 0;
    switch (arg0) {
    case 2:
        gCastleScreen.image = ResourceManager_LoadImage(0x1B);
        res = UiScript_Load(0xD1);
        cfg = &D_825086CC;
        list = cfg->entries;
        count = cfg->count;
        flag3C = 1;
        v4C = 0x66;
        a0v = cfg->sfx;
        v44 = 0xE;
        flags = CASTLE_SAVE_MENU2_FLAGS(&gCastle);
        gCastle.unk_04 = 0;
        break;
    case 3:
        gCastleScreen.image = ResourceManager_LoadImage(0xD);
        res = UiScript_Load(0xD4);
        cfg = &D_82508714;
        list = cfg->entries;
        count = cfg->count;
        flag3C = 1;
        v4C = 0x47;
        a0v = cfg->sfx;
        v44 = 0xF;
        flags = gCastle.save.unk_02;
        gCastle.unk_04 = 1;
        break;
    default:
        gCastleScreen.image = ResourceManager_LoadImage(0x1A);
        res = UiScript_Load(0xCB);
        cfg = &D_82508684;
        list = cfg->entries;
        count = cfg->count;
        flag3C = 0;
        if ((CASTLE_SAVE_FLAGS(&gCastle) & 1) &&
            (Port_GlcCup_Active() ? Port_GlcCup_RocketHoldsCastle(D_82508680->flag != 0) // PORT: Cup format
                                  : !(gCastle.save.unk_00 & 0x40))) {
            v4C = 0x45;
        } else {
            v4C = 0x3E;
        }
        a0v = D_82508684.sfx;
        v44 = 0xD;
        flags = gCastle.save.unk_00;
        gCastle.unk_04 = (CASTLE_SAVE_MENU2_FLAGS(&gCastle) & 2) != 0;
        break;
    }
    Audio_PlayCue(a0v);
    if (res != NULL) {
        UiScript_LoadResources((u8 *)res, 0);
    }
    if (res != NULL) {
        pool = MainPool_AllocState(main_pool_get_available(), 0);
        gCastleScreen.uiTree = UiScript_Build(pool, res);
        MainPool_FinalizeAllocation(pool);
    }
    func_82502634(arg0, flags, CASTLE_SAVE_FLAGS(&gCastle), gCastleScreen.uiTree, list, count);
    if (cfg != NULL) {
        switch (gCastle.menuKind) {
        case 1:
            if (args->value1 == -1) {
                args->value1 = 0;
                if (gCastleSlots[0].visible != 0) {
                    args->value1 = 0;
                }
                for (i = 1; i < 9; i++) {
                    if (gCastleSlots[i].visible != 0) {
                        args->value1 = i;
                    }
                }
            } else if (args->value1 == -2) {
                args->value1 = func_82502DDC(list, count, args->value5);
            }
            idx = func_82502E20(cfg->entries, cfg->count, args->value4);
            if (arg1 == 0) {
                s32 nextCup = Port_GlcCup_NextEntryGym(args->value4);
                if (nextCup >= 0) {
                    // PORT: the castle's Cup format (glc_cups.c): as the game moves the cursor to the node a gym win
                    // opens, a cleared cup moves it to the next cup's first node, so the Rocket takeover plays at once
                    s32 at = func_82502E20(cfg->entries, cfg->count, nextCup) - 1;
                    if (at >= 0 && gCastleSlots[at].visible != 0) {
                        args->value1 = at;
                    }
                } else if (args->value4 != -1) {
                    if (func_82502E60(gCastle.menuKind, args->value1 + 1, args->value4, gCastleSlots,
                                      CASTLE_SAVE_MENU2_FLAGS(&gCastle)) != 0) {
                        args->value1 = idx;
                    }
                }
            }
            gCastle.cursor = args->value1;
            break;
        case 3:
            v = args->value2;
            if (args->value2 == -1) {
                args->value2 = 5;
                v = args->value2;
            } else if (v == -2) {
                args->value2 = func_82502DDC(list, count, args->value5);
                v = args->value2;
            }
            gCastle.cursor = v;
            args->value3 = 0;
            break;
        case 2:
            v = args->value3;
            if (args->value3 == -1) {
                args->value3 = 0;
                v = args->value3;
            } else if (v == -2) {
                args->value3 = func_82502DDC(list, count, args->value5);
                v = args->value3;
            }
            if (v == 0 && args->value4 == 0xE) {
                args->value3 = 3;
                v = args->value3;
            }
            gCastle.cursor = v;
            for (i = 0; i < D_82508684.count; i++) {
                if (D_82508684.entries[i].nextMenu != -1) {
                    args->value1 = i - 1;
                    if (args->value1 < 0) {
                        args->value1 = 0;
                    }
                }
            }
            break;
        default:
            gCastle.cursor = 0;
            break;
        }
        gCastle.unk_06 = 1;
        // PORT: the N64 kept this group (D_82508F70..D_82508F76) in a function static at its address.
        gCastle.paused = 0;
        gCastle.nextMenu = -1;
        gCastle.entryCount = cfg->count;
        gCastle.unk_0E = cfg->unk_20;
        gCastle.config = cfg;
        ResourceManager_LoadTextureFile(cfg->unk_22);
    }
    if (flag3C != 0) {
        if (func_82501490(arg0, gCastle.cursor, &list[gCastle.cursor], CASTLE_SAVE_FLAGS(&gCastle), 1) != 0) {
            v4C = -1;
        }
    }
    if (arg1 == 0 && v4C != -1) {
        Audio_RequestIfChanged(v4C);
    }
    UiNode_SetCallback(Castle_FindNode(0x725F6274 /* 'r_bt' */), func_82500020, (void *)0);
    UiNode_SetCallback(Castle_FindNode(0x72756C65 /* 'rule' */), func_82500020, (void *)0);
    UiNode_SetCallback(Castle_FindNode(0x62675F63 /* 'bg_c' */), func_82500064, (void *)0);
    UiNode_SetCallback(Castle_FindNode(0x79616A69 /* 'yaji' */), func_8250008C, (void *)0);
    UiNode_SetCallback(Castle_FindNode(0x6D646F6C /* 'mdol' */), func_82500120, (void *)0);
    UiNode_SetCallback(Castle_FindNode(0x635F6274 /* 'c_bt' */), func_825001B4, (void *)0);
    UiNode_SetCallback(Castle_FindNode(0x6B616E74 /* 'kant' */), func_825001B4, (void *)1);
    if (list != NULL) {
        for (i = 0; i < count; i++) {
            if (list[i].nodeJ != 0) {
                UiNode_SetCallback(Castle_FindNode(list[i].nodeJ), func_825001F8, (void *)(intptr_t)i);
            }
            if (list[i].nodeL != 0) {
                UiNode_SetCallback(Castle_FindNode(list[i].nodeL), func_82500780, (void *)(intptr_t)i);
            }
            if (list[i].nodeL2 != 0) {
                UiNode_SetCallback(Castle_FindNode(list[i].nodeL2), func_82500780, (void *)(intptr_t)(i | 0x100));
            }
            if (list[i].nodeY != 0) {
                UiNode_SetCallback(Castle_FindNode(list[i].nodeY), func_82500BC0, (void *)(intptr_t)i);
            }
        }
    }
    func_817000A4();
    func_81700974(0, 0, 0x30, 0x10, Text_GetString(0x31, v44), D_825087E0, D_825087E4, args->flag);
    if (arg1 != 0) {
        func_81700C70(0);
    }
    func_82502960();
    func_825012B4();
}

void func_82503748(void) {
}

extern Gfx *D_800D0510;
extern void Gfx_DrawTiledBackground();
void func_82503750(void) {
    Color_RGBA8 prim;
    Color_RGBA8 env;

    func_82502120((u8 *)&prim, (u8 *)&env, Port_GlcCup_DimEntry(gCastle.cursor), gCastle.entryCount, gCastle.config->unk_1A); // PORT: Cup format
    gSPDisplayList(D_800D0510++, D_82508760);
    gDPSetPrimColor(D_800D0510++, 0, 0xFF, prim.r, prim.g, prim.b, 0xFF);
    gDPSetEnvColor(D_800D0510++, env.r, env.g, env.b, 0xFF);
    Gfx_DrawTiledBackground(gCastleScreen.image);
}

extern void BgStage_AdvanceFrame();
extern void BgStage_DrawFrame();
extern void func_81700908();
extern void func_8250771C();

// PORT: the castle's Cup format (glc_cups.c): labels for the C buttons that switch maps (fragment21_140B40.c
// func_82503988): on the Johto and Kanto maps "C-Up ELITE FOUR" above the game's own C-Right / C-Left label, on the
// Elite Four's map "C-Left JOHTO ..." and "C-Right KANTO ...". Drawn like the game's own label (the 'c_bt' icon:
// image archive 51; the 'kant' text: font 8, text file 49), with nodes of the same settings.
#define CUP_LABEL_ICON_ARCHIVE 51
#define CUP_LABEL_TEXT_FILE 49
static void Castle_DrawCupLabel(s32 x, s32 y, s32 icon, s32 text) {
    UiImageNode image;
    UiTextNode label;
    memset(&image, 0, sizeof(image));
    image.node.type = UI_NODE_IMAGE;
    image.node.status = UI_NODE_STATUS_ACTIVE | UI_NODE_STATUS_VISIBLE;
    image.node.width = 24;
    image.node.height = 24;
    image.archive = CUP_LABEL_ICON_ARCHIVE;
    image.entry = icon;
    image.renderMode = 1;
    memset(image.primColor, 0xFF, 4);
    memset(image.envColor, 0xFF, 4);
    UiImageNode_Draw(&image.node, x, y);
    memset(&label, 0, sizeof(label));
    label.node.type = UI_NODE_TEXT;
    label.node.status = UI_NODE_STATUS_ACTIVE | UI_NODE_STATUS_VISIBLE;
    label.node.width = 32;
    label.node.height = 24;
    label.font = 8;
    label.spacing = 22;
    label.align = 0x22; // left-aligned
    memset(label.color, 0xFF, 4);
    memset(label.color2, 0xFF, 4);
    label.archive = CUP_LABEL_TEXT_FILE;
    label.entry = text;
    UiTextNode_Draw(&label.node, x + 28, y);
}

// Archive 51 icons (checked by drawing entries 0-15): 0 A, 4 C-Left, 5 C-Right, 6 C-Up, 7 Start.
#define CUP_ICON_C_LEFT 4
#define CUP_ICON_C_RIGHT 5
#define CUP_ICON_C_UP 6
// Text file 49: 25 ELITE FOUR, 38 KANTO GYM LEADER CASTLE, 40 JOHTO GYM LEADER CASTLE.
#define CUP_TEXT_ELITE_FOUR 25
#define CUP_TEXT_KANTO 38
#define CUP_TEXT_JOHTO 40
// The game's own map-switch label (the 'c_bt' icon + 'kant' text) sits at (324, 419); ours go one row above.
#define CUP_LABEL_X 324
#define CUP_LABEL_Y 419
#define CUP_LABEL_ROW 26
// On the Elite Four's map the bottom right holds the ELITE FOUR window (top edge y 330): the labels sit above it.
#define CUP_E4_LABEL_Y 304

static void Castle_DrawCupLabels(void) {
    if (!Port_GlcCup_Active() || !Port_GlcCup_EliteFourOpen(D_82508680->flag != 0)) {
        return;
    }
    if (ResourceManager_GetTexture(CUP_LABEL_ICON_ARCHIVE, 0) == NULL) {
        ResourceManager_LoadTextureFile(CUP_LABEL_ICON_ARCHIVE); // the Elite Four's UI script loads no icon file of its own
    }
    if (gCastle.menuKind == 2) {
        Castle_DrawCupLabel(CUP_LABEL_X, CUP_E4_LABEL_Y - CUP_LABEL_ROW, CUP_ICON_C_LEFT, CUP_TEXT_JOHTO);
        Castle_DrawCupLabel(CUP_LABEL_X, CUP_E4_LABEL_Y, CUP_ICON_C_RIGHT, CUP_TEXT_KANTO);
    } else {
        Castle_DrawCupLabel(CUP_LABEL_X, CUP_LABEL_Y - CUP_LABEL_ROW, CUP_ICON_C_UP, CUP_TEXT_ELITE_FOUR);
    }
}

void func_82503840(void) {
    BgStage_DrawFrame();
    if (func_8250865C() == 0) {
        func_82503750();
        UiTree_Draw(gCastleScreen.uiTree);
        Castle_DrawCupLabels(); // PORT: the castle's Cup format
        func_8250771C();
        func_81700908();
    }
    func_825020A8();
    BgStage_AdvanceFrame();
}

void func_825038A4(CastleSlot *arg0) {
    MsgTable *tbl = (MsgTable *)arg0->trainerData;
    s32 var_s3 = tbl->count - 1;
    s32 var_s0;
    MsgEntry *var_v0;

    if (Port_GlcCupCards_MakeRows(arg0)) { // PORT: the castle's Cup format lays its 8 cards out in two sets of 4
        return;
    }

    for (var_s0 = 0; var_s0 < var_s3; var_s0++) {
        var_v0 = &tbl->e[var_s0];
        func_82506BEC(var_s0, var_s3, (s16)(var_v0->pad[0] - 1),
                      (s16)(var_v0->pad[1] - 1), arg0->images[var_s0]);
    }
}

s32 func_82503954(s32 arg0) {
    s32 result = arg0;
    if ((arg0 >= 0) && (gCastleSlots[arg0].visible == 0)) {
        result = -1;
    }
    return result;
}

extern s32 Display_GetRefreshRate(void);
extern void Audio_FadeOutMusic(s32);
s32 func_82503988(void) {
    s32 ret;
    CastleMenuConfig *menu;
    CastleMenuEntry *rec;
    CastleSlot *slot;
    s32 prev;
    s32 flag;
    u16 res;
    s32 r;
    u16 b;

    ret = 0;
    menu = gCastle.config;
    rec = &menu->entries[gCastle.cursor];
    prev = gCastle.cursor;
    flag = 0;
    if ((gCastle.menuKind == 1) && (menu->entries[gCastle.cursor].trainerId == 0xE)) {
    } else if (func_82507B58() == 0) {
        return 0;
    }
    b = D_80087200->buttonsRepeat;
    if (b & 0x800) {
        r = func_82503954(rec->next[0]);
    } else if (b & 0x400) {
        r = func_82503954(rec->next[1]);
    } else if (b & 0x200) {
        r = func_82503954(rec->next[2]);
    } else if (b & 0x100) {
        r = func_82503954(rec->next[3]);
    } else {
        r = -1;
    }
    // PORT: the castle's Cup format (glc_cups.c) moves the cursor a whole cup at a time, like Stadion (every node of
    // a cup shows as hovered): UP / RIGHT to the next cup on this map, DOWN / LEFT to the one before, onto its first
    // node. With no such cup, a node of the cursor's cup that leaves the map that way (Clair's UP to the Elite Four)
    // still does.
    if ((b & 0xF00) && Port_GlcCup_Active()) {
        s32 dir = (b & 0x800) ? 0 : (b & 0x400) ? 1 : (b & 0x200) ? 2 : 3;
        s32 cup = Port_GlcCup_CupOfGym(menu->entries[prev].trainerId);
        s32 i;
        r = -1;
        if (cup >= 0) {
            s32 step = (dir == 0 || dir == 3) ? 1 : -1;
            s32 target;
            // the nearest cup that way with a node on this map (the Johto map's Elite Four node is the 5th cup's)
            for (target = cup + step; r < 0 && target >= 0 && target < 5; target += step) {
                s32 entry = Port_GlcCup_EntryGym(target);
                for (i = 0; i < menu->count; i++) { // the cup's first node, else any of its nodes on this map
                    if (gCastleSlots[i].visible != 0 && menu->entries[i].trainerId == entry) {
                        r = i;
                        break;
                    }
                }
                for (i = 0; r < 0 && i < menu->count; i++) {
                    if (gCastleSlots[i].visible != 0 && Port_GlcCup_CupOfGym(menu->entries[i].trainerId) == target) {
                        r = i;
                    }
                }
            }
            for (i = 0; r < 0 && i < menu->count; i++) {
                if (Port_GlcCup_SameCup(menu->entries[i].trainerId, menu->entries[prev].trainerId) &&
                    func_82503954(menu->entries[i].next[dir]) == -2) {
                    r = -2;
                }
            }
        }
    }
    switch (r) {
        case -2:
            flag = 1;
            break;
        case -1:
            break;
        default:
            gCastle.cursor = r;
            break;
    }
    rec = &menu->entries[gCastle.cursor];
    slot = &gCastleSlots[gCastle.cursor];
    res = func_82501490(gCastle.menuKind, gCastle.cursor, rec, CASTLE_SAVE_FLAGS(&gCastle), 0);
    if (prev != gCastle.cursor) {
        if (slot->wiNode != NULL && res == 0) {
            Fragment21_SetRecordColorTransition(0, UI_TEXT(slot->wiNode)->color, rec->unk_22, 0x31,
                                                rec->unk_22, func_82502924(slot->trainerData),
                                                CastleSlot_LastImage(slot));
        }
        if (rec->unk_2C != 0) {
            func_82507B18();
        } else {
            Fragment21_RequestClose();
        }
        Port_GlcCupCards_CursorMoved(); // PORT: the castle's Cup format
        Audio_PlayCue(1);
    }
    if (res != 0) {
        ret = -4;
        func_825015D8(res);
    } else if (rec->nextMenu != -1) {
        ret = -3;
        gCastle.nextMenu = rec->nextMenu;
        func_82507BFC();
        D_82508680->value4 = -1;
        Audio_PlayCue(0x10E);
    } else {
        s32 jump = -1;
        b = D_80087200->buttonsPressed;
        // PORT: the castle's Cup format (glc_cups.c): the Elite Four come after the Kanto cup, so C-Up on the Johto or
        // Kanto map goes to the Elite Four once they are open, and C-Left / C-Right there go back to Johto / Kanto.
        if (Port_GlcCup_Active() && Port_GlcCup_EliteFourOpen(D_82508680->flag != 0)) {
            if (gCastle.menuKind != 2 && (b & 0x0008)) {
                jump = 2;
            } else if (gCastle.menuKind == 2 && (b & 0x0002)) {
                jump = 1;
            } else if (gCastle.menuKind == 2 && (b & 0x0001)) {
                jump = 3;
            }
        }
        if (jump >= 0) {
            ret = -3;
            gCastle.nextMenu = jump;
            func_82507BFC();
            Audio_PlayCue(0x10E);
        } else if (b & 0x8000) {
            ret = gCastle.cursor + 1;
        } else if (rec->unk_2E != 0 && (b & 0x4000)) {
            if (menu->unk_0A == 1) {
                ret = -3;
                gCastle.nextMenu = menu->unk_26;
                func_82507BFC();
                Audio_PlayCue(0x10E);
            } else {
                ret = -1;
                Audio_PlayCue(3);
            }
        } else if ((gCastle.unk_04 != 0 && (menu->buttons & b)) || flag) {
            ret = -3;
            gCastle.nextMenu = menu->unk_26;
            func_82507BFC();
            Audio_PlayCue(0x10E);
            if (!flag) {
                Audio_PlayCue(0x12);
                Audio_FadeOutMusic(Display_GetRefreshRate());
            }
        } else if (menu->unk_0C != 0 && (b & 0x10)) {
            func_82507C48();
            ret = -2;
            gCastle.nextMenu = 4;
            Audio_PlayCue(0xD2);
        }
    }
    return ret;
}

s32 func_82503DDC(void)
{
  s32 sp1C;
  sp1C = 0;
  if (func_82507BBC() == 0)
  {
    return 0;
  }
  if (D_80087200->buttonsPressed & 0x8000)
  {
    sp1C = 1;
  }
  else if (D_80087200->buttonsPressed & 0x4000)
  {
    func_82507BD0();
    sp1C = -1;
    Audio_PlayCue(3);
  }
  return sp1C;
}
