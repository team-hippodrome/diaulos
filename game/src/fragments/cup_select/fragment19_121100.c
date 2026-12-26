#include "global.h"
#include "fragment19.h"
#include "enhancements/enhancements.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8 StageContext_GetFadeMode(void);
void StageContext_SetClearColor(u16);
s32 StageFade_StartFromOpaque(s32);
s32 StageFade_StartFromTransparent(s32);
void StageLoader_RunFrames(s32);
void Audio_FadeOutAllForStage(s32);
void Gfx_ResetScreenScissor(void);
// PORT: ResourceManager_Init is declared in port_types.h
void Game_ReadInputs(void);
s32 func_8170024C(void);
s32 func_81700B8C(s32, const char*);
s32 func_81700C0C(s32);
s32 func_81700D44(s32);
void CupSelect_UpdateBanners(void);
void CupSelect_ConfigureBanners(u16, s32);
void CupSelect_StartBannersSlideIn(void);
void CupSelect_StartBannersSlideOut(void);
void CupSelect_StartBannersConfirmExit(void);



// PORT: one C-owned host struct for this file's N64 .bss (0x82305E68..0x82306844); the decomp's statics and the
// sCursorCup..sBgWipeReverse names inside it are its fields (see CupSelectState in fragment19.h).
CupSelectState gCupSelect;

// Cleared-class badges of the cup rows, nodes 'b_cp' (row 0), 'ni_0'..'ni_3' (row 1), 'u_cp' (row 2) and 'ch_0'..'ch_3'
// (row 3); N64 sLittleCupTrophy, sPokeCupTrophies[4], sPrimeCupTrophy, sChallengeCupTrophies[4]. PORT: C-owned, they hold pointers.
static CupSelectTrophyContext sBadgeLittle;
static CupSelectTrophyContext sBadgePoke[4];
static CupSelectTrophyContext sBadgePrime;
static CupSelectTrophyContext sBadgeChallenge[4];

// Starts the background wipe; arg0 != 0 runs it in reverse (cells fade out).
/* Initializes the 15x20 tile background wipe; arg0 != 0 runs it in reverse (fading out cup wallpaper). */
void CupSelect_StartBgWipe(s32 arg0) {
    CupSelectBgWipe *wipe = &gCupSelect.wipe;
    f32 value;
    s32 i;

    wipe->reverse = arg0;
    wipe->state = 1;
    wipe->counter = -1;
    if (wipe->reverse == 0) {
        value = 0.0f;
    } else {
        value = 1.0f;
    }
    for (i = 0; i < 300; i++) {
        wipe->cells[i].timer = -1;
        wipe->cells[i].alpha = value;
    }
}

extern void CupSelect_StartBgWipe(s32);
/* Clears background wipe state on fresh entry, or starts a reverse tile wipe when returning from Pokemon Entry. */
void CupSelect_InitBgWipeState(void) {
    CupSelectBgWipe *state = &gCupSelect.wipe;
    if (sCupSelectParams[2] == 0) {
        state->state = 0;
        state->counter = 0;
        state->reverse = 0;
    } else {
        CupSelect_StartBgWipe(1);
    }
}

/* Returns 1 if the 15x20 background tile wipe is idle (state 0). */
s32 CupSelect_IsBgWipeIdle(void) {
    return gCupSelect.wipe.state == 0;
}

/* Returns 1 if the forward 15x20 background tile wipe has finished covering the screen (state 2). */
s32 CupSelect_IsBgWipeComplete(void) {
    return gCupSelect.wipe.state == 2;
}

// One cell of the 15x20 screen-wipe grid at sBgWipeStateVal (rows of 20, stored flat).

// Steps the grid wipe: opens alternating rows from opposite sides, fades each opened
// cell over sBgWipeCellFadeFrames frames, and sets the state to 2 (or 0 when reversed) once every
// cell is done. sBgWipeCellFadeFrames is a function static (at 0x82305B84, see datamig_bss.ld):
// as an extern IDO reloads it after every cell store instead of keeping it in a temp.
/* Steps the 15x20 tile wipe grid one frame, sweeping alternating rows from opposite screen edges. */
void CupSelect_StepBgWipeGrid(CupSelectBgWipe *w) {
    static s32 sBgWipeCellFadeFrames = 10;
    s32 done = 1;
    s32 lim;
    s32 i;
    s32 j;
    CupSelectBgWipeCell *cell;
    s32 idx;

    w->counter++;
    lim = w->counter * 2;
    if (lim >= 20) {
        lim = 19;
    }
    for (i = 0; i < 15; i++) {
        for (j = 0; j < 20; j++) {
            idx = i * 20 + j;
            cell = &w->cells[idx];
            if (!(i & 1)) {
                if (j <= lim && cell->timer < 0) {
                    cell->timer = 0;
                }
            } else {
                if (j >= 19 - lim && cell->timer < 0) {
                    cell->timer = 0;
                }
            }
            if (cell->timer >= 0) {
                if (cell->timer < sBgWipeCellFadeFrames) {
                    cell->timer++;
                    cell->alpha = (f32)cell->timer / (f32)sBgWipeCellFadeFrames;
                } else {
                    cell->alpha = 1.0f;
                }
                if (w->reverse) {
                    cell->alpha = 1.0f - cell->alpha;
                }
            }
        }
    }
    for (i = 0; i < 15; i++) {
        for (j = 0; j < 20; j++) {
            idx = i * 20 + j;
            cell = &w->cells[idx];
            if (!w->reverse) {
                if (cell->alpha < 1.0f) {
                    done = 0;
                    break;
                }
            } else {
                if (0.0f < cell->alpha) {
                    done = 0;
                    break;
                }
            }
        }
    }
    if (done) {
        if (!w->reverse) {
            w->state = 2;
            w->counter = 0;
        } else {
            w->state = 0;
            w->counter = 0;
        }
    }
}

// Runs CupSelect_StepBgWipeGrid on sBgWipeStateVal only while that state halfword is 1; states 0 and 2
// (tested by CupSelect_IsBgWipeIdle and CupSelect_IsBgWipeComplete) do nothing here.
/* Per-frame background wipe updater; advances the 15x20 tile grid while state is active (1). */
void CupSelect_UpdateBgWipe(void) {
    s16 *state; // FAKE: switching on sBgWipeStateVal directly does not match; diff score 275 without it.

    state = &gCupSelect.wipe.state;
    // karodo; diff score 275 without it.
    if (1) {}
    switch (*state) {
        case 0:
            break;

        case 1:
            CupSelect_StepBgWipeGrid(&gCupSelect.wipe);
            break;

        case 2:
            break;
    }
}


// PORT: D_80094E38 is declared in a header

extern Gfx *D_800D0510;


/* Draws the 15x20 mosaic grid of 32x32 screen tiles (16x16 RGBA16 blocks scaled 2x) from sCupBgImage. */
void CupSelect_DrawBgWipeGrid(CupSelectBgWipe *arg0) {
    s32 pad[1]; // FAKE: reserves original stack slots.
    s32 x;
    s32 y;
    s32 width;
    s32 height;
    s32 index;
    s32 step;
    u8 **texture_base = &gCupSelect.cupImage;
    u8 alpha;
    f32 alpha_value;
    CupSelectBgWipeCell *entry;
    Gfx_ResetScreenScissor();
    width = 640;
    height = 480;
    step = 32;
    for (y = 0; y < height; y += step) {
        for (x = 0; x < width; x += step) {
            u8 *texture;
            texture = NULL;
            index = (y / step) * 20 + (x / step);
            if (arg0->cells[index].alpha == 1.0f) {
                texture = *texture_base + index * 512;
            }
            if (texture != NULL) {
                gDPLoadTextureBlock(D_800D0510++, (u8 *)texture, G_IM_FMT_RGBA, G_IM_SIZ_16b, 16, 16, 0,
                    G_TX_CLAMP,G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
                gSPTextureRectangle(D_800D0510++, x<<2,y<<2,(x+step)<<2,(y+step)<<2,G_TX_RENDERTILE,0,0,512,512);
            }
        }
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    for (y = 0; y < height; y += step) {
        for (x = 0; x < width; x += step) {
            u8 *texture;
            index = (y / step) * 20 + (x / step);
            entry = &arg0->cells[index];
            if (entry->alpha > 0.0f && entry->alpha < 1.0f) {
                texture = *texture_base + index * 512;
                gDPPipeSync(D_800D0510++);
                gDPSetEnvColor(D_800D0510++,255,255,255,(s32)((entry->alpha * 255.0f) + ((entry->alpha * 255.0f) > 0.0f ? 0.5f : -0.5f)));
                gDPLoadTextureBlock(D_800D0510++, (u8 *)texture, G_IM_FMT_RGBA, G_IM_SIZ_16b, 16,16,0,
                    G_TX_CLAMP,G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
                gSPTextureRectangle(D_800D0510++,x<<2,y<<2,(x+step)<<2,(y+step)<<2,G_TX_RENDERTILE,0,0,512,512);
            }
        }
    }
}
extern void Gfx_DrawScreenBackground(u8 *);
/* Draws the background pass (arg0 == 0 behind UI, arg0 == 1 over UI); returns 1 when UI drawing should be skipped. */
s32 CupSelect_DrawBgLayer(s32 arg0) {
    s32 pad0; // FAKE
    s32 pad1; // FAKE
    s32 result;

    result = 0;
    switch (gCupSelect.wipe.state) {
        case 0:
            if (arg0 == 0) {
                Gfx_DrawScreenBackground(gCupSelect.wipeImage);
            }
            break;
        case 1:
            if (arg0 == 0) {
                if (gCupSelect.wipe.reverse != 0) {
                    Gfx_DrawScreenBackground(gCupSelect.wipeImage);
                }
            } else {
                CupSelect_DrawBgWipeGrid(&gCupSelect.wipe);
            }
            if (gCupSelect.wipe.reverse == 0) {
                result = 1;
            }
            break;
        case 2:
            if (arg0 != 0) {
                Gfx_DrawScreenBackground(gCupSelect.cupImage);
            }
            result = 1;
            break;
    }
    return result;
}


/* Starts the staggered horizontal slide-in of all four cup labels when the row transition state is hidden (0). */
void CupSelect_StartCupLabelSlideIn(void) {
    s32 i;
    const s32 enabled = 1;
    if (gCupSelect.transition.state != 0) return;
    gCupSelect.transition.state = enabled;
    gCupSelect.transition.labelsStarted = -enabled;
    gCupSelect.rows.frameCounter = 0;
    for (i = 0; i < 4; i++) {
        gCupSelect.rows.xOffsets[i] = sCupEntries[i].slideStartX;
        gCupSelect.rows.slideTimers[i] = -1;
        gCupSelect.rows.alphas[i] = 0;
        gCupSelect.rows.fadeTimers[i] = 0;
    }
}

/* Starts the simultaneous horizontal slide-out of all four cup labels when they are fully shown (state 2). */
void CupSelect_StartCupLabelSlideOut(void) {
    s16 *state = &gCupSelect.transition.state;
    s16 *fields = gCupSelect.rows.slideTimers;
    if (*state != 2) return;
    *state = 3;
    fields[1] = 0;
    fields[2] = 0;
    fields[0] = 0;
    fields[3] = 0;
}

/* Returns 1 if all four cup labels have finished sliding off-screen (state 0). */
s32 CupSelect_AreCupLabelsHidden(void) {
    s32 result = 0;
    if (gCupSelect.transition.state == 0) result = 1;
    return result;
}

/* Returns 1 if all four cup labels have finished sliding and fading in (state 2). */
s32 CupSelect_AreCupLabelsShown(void) {
    s32 result = 0;
    if (gCupSelect.transition.state == 2) result = 1;
    return result;
}

extern void Audio_PlayCue(s32 arg0);


// Slides each row in (case 1), then fades it in; case 3 slides all rows back out.
// The frame counts are function statics in this file's .data (0x82305B88..0x82305B93),
// so uopt keeps them in registers across the loops.
/* Steps the cup-label slide-in/fade-in (state 1) and slide-out (state 3) animations each frame. */
void CupSelect_UpdateCupLabelSlide(void) {
    static s32 sSlideInFrames = 5;
    static s32 sSlideOutFrames = 5;
    static s32 sFadeFrames = 10;
    s32 i;
    CupSelectCupEntry *ent;
    s32 done;
    s16 v;
    CupSelectCupEntry *ent2;
    // Writing the counter through a pointer stops uopt from keeping unk_06 in a register
    // across the store, so the second unk_06 read stays in the same temp, as in retail.
    s16 *p = &gCupSelect.rows.frameCounter;

    switch (gCupSelect.transition.state) {
        case 0:
        case 2:
            break;
        case 1:
            if (gCupSelect.transition.labelsStarted < 4) {
                v = *p + 1;
                *p = v;
                if (v % 3 == 0) {
                    gCupSelect.transition.labelsStarted = gCupSelect.transition.labelsStarted + 1;
                }
            }
            for (i = 0, ent = sCupEntries; i < 4; i++, ent++) {
                if (ent->slideOrder < gCupSelect.transition.labelsStarted) {
                    if (gCupSelect.rows.slideTimers[i] < sSlideInFrames) {
                        gCupSelect.rows.slideTimers[i]++;
                    }
                    if (gCupSelect.rows.slideTimers[i] == 0) {
                        if (gCupSelect.rows.xOffsets[i] < 0) {
                            Audio_PlayCue(0xA5);
                        } else {
                            Audio_PlayCue(0xA6);
                        }
                    }
                    if (gCupSelect.rows.slideTimers[i] < sSlideInFrames) {
                        gCupSelect.rows.xOffsets[i] = ent->slideStartX - gCupSelect.rows.slideTimers[i] * ent->slideStartX / sSlideInFrames;
                    } else {
                        gCupSelect.rows.xOffsets[i] = 0;
                        if (gCupSelect.rows.fadeTimers[i] < sFadeFrames) {
                            gCupSelect.rows.fadeTimers[i]++;
                        }
                        if (gCupSelect.rows.fadeTimers[i] < sFadeFrames) {
                            gCupSelect.rows.alphas[i] = gCupSelect.rows.fadeTimers[i] * 255 / sFadeFrames;
                        } else {
                            gCupSelect.rows.alphas[i] = 255;
                        }
                    }
                }
            }
            done = 1;
            for (i = 0; i < 4; i++) {
                if (gCupSelect.rows.alphas[i] < 255) {
                    done = 0;
                }
            }
            if (done) {
                gCupSelect.transition.state = 2;
            }
            break;
        case 3:
            done = 1;
            for (i = 0, ent = (CupSelectCupEntry *)sCupEntries, ent2 = &sCupEntries[1]; i < 4; i += 2, ent += 2, ent2 += 2) {
                if (gCupSelect.rows.slideTimers[i] < sSlideOutFrames) {
                    gCupSelect.rows.slideTimers[i]++;
                }
                if (gCupSelect.rows.slideTimers[i] < sSlideOutFrames) {
                    done = 0;
                    gCupSelect.rows.xOffsets[i] = gCupSelect.rows.slideTimers[i] * ent->slideStartX / sSlideOutFrames;
                } else {
                    gCupSelect.rows.xOffsets[i] = ent->slideStartX;
                }
                if (gCupSelect.rows.slideTimers[i + 1] < sSlideOutFrames) {
                    gCupSelect.rows.slideTimers[i + 1]++;
                }
                if (gCupSelect.rows.slideTimers[i + 1] < sSlideOutFrames) {
                    done = 0;
                    gCupSelect.rows.xOffsets[i + 1] = gCupSelect.rows.slideTimers[i + 1] * ent2->slideStartX / sSlideOutFrames;
                } else {
                    gCupSelect.rows.xOffsets[i + 1] = ent2->slideStartX;
                }
            }
            if (done) {
                gCupSelect.transition.state = 0;
            }
            break;
    }
}


// #64FFFF
/* Resets the bottom description and preview window animation to closed (state 0, timer 0, scale 0.0f). */
void CupSelect_ResetInfoWindow(void) { gCupSelect.windowState = 0; gCupSelect.windowCounter = 0; gCupSelect.windowOpen = 0.0f; }

/* Starts the 5-frame vertical unfold animation for the cup description and arena preview windows. */
void CupSelect_OpenInfoWindow(void) {
    gCupSelect.windowState = 1;
    gCupSelect.windowCounter = 0;
}

/* Starts the 5-frame vertical collapse animation for the cup description and arena preview windows. */
void CupSelect_CloseInfoWindow(void) {
    gCupSelect.windowState = 3;
    gCupSelect.windowCounter = 0;
}

/* Returns 1 if the description and arena preview windows are fully closed (state 0). */
s32 CupSelect_IsInfoWindowClosed(void) {
    s32 result = 0;
    if (gCupSelect.windowState == 0) result = 1;
    return result;
}


/* Steps the description and preview window scale factor between 0.0f and 1.0f. */
void CupSelect_UpdateInfoWindow(void) {
    s16 *counter;
    s16 *state;
    f32 *progress;
    s32 limit;

    state = &gCupSelect.windowState;
    counter = &gCupSelect.windowCounter;
    progress = &gCupSelect.windowOpen;
    switch (*state) {
    case 1:
        limit = sInfoWindowOpenFrames;
        *counter += 1;
        if (*counter < limit) {
            *progress = (f32)*counter / (f32)limit;
            return;
        }
        *state = 2;
        *progress = 1.0f;
        *counter = 0;
        break;
    case 2:
        break;
    case 3:
        limit = sInfoWindowCloseFrames;
        *counter += 1;
        if (*counter < limit) {
            *progress = 1.0f - ((f32)*counter / (f32)limit);
            return;
        }
        *state = 0;
        *progress = 0.0f;
        *counter = 0;
        break;
    }
}

/* Zero-initializes all 16 cleared-trophy glint slots (224 bytes) in sTrophyGlints. */
void CupSelect_ClearTrophyGlints(void) {
    _bzero(&sTrophyGlints, 224);
}

/* Returns the first inactive (state == 0) slot in the 16-entry sTrophyGlints pool, or NULL if full. */
void *CupSelect_AllocTrophyGlint(void) {
    s32 i;
    void *result = NULL;

    for (i = 0; i < 16; i++) {
        if (*(u16 *)((u8 *)&sTrophyGlints + i * 14 + 2) == 0) {
            result = (u8 *)&sTrophyGlints + i * 14;
            break;
        }
    }
    return result;
}

void *CupSelect_AllocTrophyGlint();

/* Allocates a cleared-trophy glint slot and initializes its screen coordinates (arg0, arg1) and starting cosine phase (arg2). */
void *CupSelect_SpawnTrophyGlint(s32 arg0, s32 arg1, s16 arg2) {
    CupSelectTrophyGlint *glint;

    glint = CupSelect_AllocTrophyGlint();
    if (glint != NULL) {
        glint->state = 1;
        glint->x = (s16) arg0;
        glint->y = (s16) arg1;
        glint->phase = arg2;
    }
    return glint;
}

/* mkdraft:CupSelect_DrawGlintSprite begin */
extern Gfx *D_800D0510;
// Filled textured rectangle from corner (arg0*4-offset, arg1*4-offset) to
// (corner + 4*arg2, corner + 4*arg2), offset = arg2*2, with texel steps
// 0x8000/arg2. The right-edge sums are named s32 locals whose addend is written
// as `4 * arg2` rather than through a `size` local: a shared `size = arg2 * 4`
// expression is commoned before `x` is computed, and x and size then swap
// registers (diff score 50, 7 register lines, same instructions).
// G_TEXRECT keeps 12-bit xl/yl/xh/yh and 16-bit dsdx/dtdy, so the four packet
// corners and both texel steps are truncated to 16 bits here by the (s16) casts.
//@{lib/ultralib/include/PR/gbi.h} gSPTextureRectangle

/* Emits a centered gSPTextureRectangle of size arg2 x arg2 pixels around (arg0, arg1) for a 32x32 glint texture. */
void CupSelect_DrawGlintSprite(s32 arg0, s32 arg1, s16 arg2) {
    s16 x;
    s16 y;
    s32 offset;
    s32 xh;
    s32 yh;
    if (arg2 < 2) {
        return;
    }
    offset = arg2 * 2;
    x = arg0 * 4 - offset;
    y = arg1 * 4 - offset;
    xh = x + 4 * arg2;
    yh = y + 4 * arg2;
    gSPTextureRectangle(D_800D0510++, (s16)x, (s16)y, (s16)xh, (s16)yh, G_TX_RENDERTILE, 0, 0,
                        (s16)(0x8000 / arg2), (s16)(0x8000 / arg2));
}

extern Gfx *D_800D0510;
// PORT: D_80094E78 is declared in a header
extern f32 D_80088E50[];
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_LoadBlock(u8 *);
extern s32 MathUtil_Random16(void);


// Walks the 16 twinkle entries of 0x0E bytes at sTrophyGlints (texture file 147 entry 0, the six-pointed star glint).
// The termination test stays at the bottom in `if (++entry == ...) break;` form
// instead of a do-while condition: written as the for-init, the entry address joins
// uopt's loop-invariant hoist group, so the preheader at 0x823012E8 emits `lui %hi`
// for sTrophyGlints, D_80088E50 and sCupSelectStateWords in that order and the three matching
// `addiu %lo` in reverse. A do-while that assigns `entry` in a plain preheader
// statement puts the sTrophyGlints `addiu` first and leaves three words wrong.

/* Updates and draws all active yellow star glints over cleared cup trophies. */
void CupSelect_UpdateAndDrawTrophyGlints(void) {
    CupSelectTrophyGlint *entry;
    u16 *fl;

    gSPDisplayList(D_800D0510++, D_80094E78);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0, 0xFF); // #FFFF00
    Texture_LoadBlock((u8 *)ResourceManager_GetTexture(147, 0));
    // Address of the per-frame "disable" flag word. Reached through this pointer so
    // uopt rematerializes it as `lui %hi` plus a folded `lhu %lo` at each of the three
    // reads; reading gCupSelect.flags directly hoists the address into a ninth saved
    // register and the frame grows from 0x40 to 0x48.
    fl = &gCupSelect.flags;
    for (entry = (CupSelectTrophyGlint *)&sTrophyGlints;;) {
        if (entry->visible != 0) {
            switch (entry->state) {
                case 1:
                    entry->size = (s32)(D_80088E50[(u16)entry->phase >> 4] * 16.0f) + 0x10;
                    CupSelect_DrawGlintSprite(entry->x, entry->y, entry->size);
                    if (!(*fl & 4)) {
                        entry->phase += 0x1000;
                    }
                    if ((u16)entry->phase == 0x8000) {
                        entry->state = 2;
                        entry->timer = (MathUtil_Random16() & 7) + 20;
                    }
                    break;

                case 2:
                    if (!(*fl & 4)) {
                        entry->timer--;
                        if (entry->timer == 0) {
                            entry->state = 1;
                        }
                    }
                    break;
            }
        }
        // PORT: the 16 entries end at the next .bss object (sCupSelectStateWords on the N64), now C-owned elsewhere
        if (++entry == (CupSelectTrophyGlint *)&sTrophyGlints + 16) {
            break;
        }
    }
}

/* Returns the currently highlighted ball-class division index (0..3: Poke, Great, Ultra, Master Ball). */
s32 CupSelect_GetDivisionCursor(void) {
    return gCupSelect.cursorDivision;
}

/* UI node callback for 1:1 full-res stadium detail patches ('BABY' = Little/Baby Cup, 'NINT' = Poke/Nintendo Cup, 'CHLG' = Challenge Cup) stamped over the 2x-upscaled 320x240 Stadium map; gated by sUiFlags bit 1. */
// Cup logo images ('BABY', 'NINT', 'CHLG'): shown while gCupSelect.flags bit 1 is set.
s32 CupSelect_StadiumDetailNodeCallback(s32 arg0, UiNode *arg1) {
    switch (arg0) {
    case 0:
        UI_IMAGE(arg1)->renderMode = 0x11;
        break;
    case 1:
        if (gCupSelect.flags & 2) {
            arg1->status |= 2;
        } else {
            arg1->status &= 0xFFFD;
        }
        break;
    default:
        break;
    }
    return 0;
}

/* Maps a pair-indexed cup UI node ID (0..7) to its cup slot index (0..3). */
s32 CupSelect_NodeIndexToCupSlot(s32 value) {
    s32 result = 0;
    switch (value) {
    case 0:
        result = 0;
        break;
    case 1:
        result = 0;
        break;
    case 2:
        result = 1;
        break;
    case 3:
        result = 1;
        break;
    case 4:
        result = 2;
        break;
    case 5:
        result = 2;
        break;
    case 6:
        result = 3;
        break;
    case 7:
        result = 3;
        break;
    default:
        break;
    }
    return result;
}

extern Gfx *D_800D0510;
/* UI node callback for cup label background ribbons ('b_p1'..'c_p1'); draws tinted strips offset by cup label slideX. */
// PORT: D_80094E38 is declared in a header
s32 CupSelect_CupLabelBarNodeCallback(s32 arg0, UiNode *arg1) {
    s32 slot;
    s32 index;
    F19RowBar *entry;

    index = (s32)(intptr_t)arg1->userData;
    entry = &sCupLabelBars[index];
    slot = CupSelect_NodeIndexToCupSlot(index);
    if ((arg0 != 0) && (arg0 == 1)) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        CupSelect_DrawCupLabelBarStrip(arg1->x + gCupSelect.rows.xOffsets[slot], arg1->y, arg1->width, arg1->height, &entry->color,
                      entry->flip);
    }
    return 0;
}

/* UI node callback for the 'RULES [R]' prompt ('RTRG' and 'RULE'); shown only when the info window is open and sUiFlags bit 0 is set. */
// Rules buttons ('RTRG', 'RULE'): shown once the window is open and gCupSelect.flags bit 0 is set.
s32 CupSelect_RulesButtonNodeCallback(s32 arg0, UiNode *arg1) {
    switch (arg0) {
    case 0:
        break;
    case 1:
        if (gCupSelect.windowOpen < 1.0f) {
            arg1->status &= 0xFFFD;
        } else {
            arg1->status |= 2;
            if (gCupSelect.flags & 1) {
                arg1->status |= 2;
            } else {
                arg1->status &= 0xFFFD;
            }
        }
        break;
    default:
        break;
    }
    return 0;
}

/* UI node callback for the cup description text ('slif'); selects text archive 0x2E entry 8..11 for the highlighted cup. */
// The highlighted cup's description text ('slif'): text 0x2E entry sCupEntries[cursorCup].descEntry.
s32 CupSelect_CupDescTextNodeCallback(s32 arg0, UiNode *arg1) {
    s16 index;
    index = gCupSelect.cursorCup;
    switch (arg0) {
    case 0:
        break;
    case 1:
        if (gCupSelect.windowOpen < 1.0f) {
            arg1->status &= 0xFFFD;
            break;
        }
        arg1->status |= 2;
        UI_TEXT(arg1)->archive = 0x2E;
        UI_TEXT(arg1)->entry = sCupEntries[index].descTextEntry;
        break;
    default:
        break;
    }
    return 0;
}

extern CupSelectColorWord sCupNameSavedColor1[];
extern CupSelectColorWord sCupNameSavedColor2[];
/* UI node callback for cup name labels ('nam0'..'nam3'); slides, fades, caches text IDs for the division header, and highlights active cup yellow. */
// A cup's name text ('nam0'..'nam3'): slides with its row; the highlighted row takes gCupSelect.transition.color.
s32 CupSelect_CupNameTextNodeCallback(s32 arg0, UiNode *arg1) {
    s32 slot;
    s32 index;
    UiTextNode *text = UI_TEXT(arg1);

    index = (s32)(intptr_t)arg1->userData;
    slot = CupSelect_NodeIndexToCupSlot(index);
    switch (arg0) {
        case 0:
            sCupNameBasePos[index][0] = arg1->x;
            sCupNameBasePos[index][1] = arg1->y;
            gCupSelect.nameArchive[slot] = text->archive;
            gCupSelect.nameEntry[slot] = text->entry;
            memcpy(&sCupNameSavedColor1[slot], text->color, 4);
            memcpy(&sCupNameSavedColor2[slot], text->color2, 4);
            // PORT: the N64 read the alpha's low byte (offset 0x63 of the big-endian halfword)
            text->color[3] = text->color2[3] = (u8)gCupSelect.rows.alphas[slot];
            break;
        case 1:
            arg1->x = sCupNameBasePos[index][0] + gCupSelect.rows.xOffsets[slot];
            if (slot != gCupSelect.cursorCup) {
                memcpy(text->color, &sCupNameSavedColor1[slot], 4);
                memcpy(text->color2, &sCupNameSavedColor2[slot], 4);
            } else {
                memcpy(text->color, &gCupSelect.transition.highlightColor, 4);
                memcpy(text->color2, &gCupSelect.transition.highlightColor, 4);
            }
            text->color[3] = text->color2[3] = (u8)gCupSelect.rows.alphas[slot];
            break;
        default:
            break;
    }
    return 0;
}

extern CupSelectColorWord sCupLevelSavedColor1[];
extern CupSelectColorWord sCupLevelSavedColor2[];
/* UI node callback for cup level-range subtitles ('lv_0'..'lv_2'); mirrors cup-name sliding, fading, and yellow highlight. */
// A cup's level range text ('lv_0'..'lv_2'), like CupSelect_CupNameTextNodeCallback.
s32 CupSelect_CupLevelTextNodeCallback(s32 arg0, UiNode *arg1) {
    s32 slot;
    s32 index;
    UiTextNode *text = UI_TEXT(arg1);

    index = (s32)(intptr_t)arg1->userData;
    slot = CupSelect_NodeIndexToCupSlot(index);
    switch (arg0) {
        case 0:
            sCupLevelBasePos[index][0] = arg1->x;
            sCupLevelBasePos[index][1] = arg1->y;
            memcpy(&sCupLevelSavedColor1[slot], text->color, 4);
            memcpy(&sCupLevelSavedColor2[slot], text->color2, 4);
            text->color[3] = text->color2[3] = (u8)gCupSelect.rows.alphas[slot];
            break;
        case 1:
            arg1->x = sCupLevelBasePos[index][0] + gCupSelect.rows.xOffsets[slot];
            if (slot != gCupSelect.cursorCup) {
                memcpy(text->color, &sCupLevelSavedColor1[slot], 4);
                memcpy(text->color2, &sCupLevelSavedColor2[slot], 4);
            } else {
                memcpy(text->color, &gCupSelect.transition.highlightColor, 4);
                memcpy(text->color2, &gCupSelect.transition.highlightColor, 4);
            }
            text->color[3] = text->color2[3] = (u8)gCupSelect.rows.alphas[slot];
            break;
        default:
            break;
    }
    return 0;
}

/* UI node callback for the bottom-left arena preview thumbnail ('imge'); displays the highlighted cup's stadium image. */
// The highlighted cup's picture ('imge'): entry sCupEntries[cursorCup].imageEntry of its archive.
s32 CupSelect_CupPreviewImageNodeCallback(s32 arg0, UiNode *arg1) {
    s16 index;
    index = gCupSelect.cursorCup;
    switch (arg0) {
    case 0:
        UI_IMAGE(arg1)->renderMode = 0x11;
        break;
    case 1:
        if (gCupSelect.windowOpen < 1.0f) {
            arg1->status &= 0xFFFD;
            break;
        }
        arg1->status |= 2;
        UI_IMAGE(arg1)->entry = sCupEntries[index].previewImageEntry;
        break;
    default:
        break;
    }
    return 0;
}

/* UI node callback for the four pointing hand cursors ('te_0'..'te_3'); shows active hand and bobs horizontally. */
// The cursor hand ('te_0'..'te_3'): drawn at the highlighted row, bobbing over a 12-frame cycle.
s32 CupSelect_CursorHandNodeCallback(s32 arg0, UiNode *arg1) {
    s16 *pos;
    s32 offset;
    s32 index;

    index = (s32)(intptr_t)arg1->userData;
    switch (arg0) {
        case 0:
            UI_IMAGE(arg1)->renderMode = 0x21;
            pos = sCursorHandBasePos[index];
            pos[0] = arg1->x;
            pos[1] = arg1->y;
            break;
        case 1:
            arg1->status &= 0xFFFD;
            if (CupSelect_AreCupLabelsShown() == 0) {
                break;
            }
            if (index == gCupSelect.cursorCup) {
                arg0 = sCursorBobPhase;
                arg1->status |= 2;
                if (arg0 < 6) {
                    offset = arg0;
                } else {
                    offset = 12 - arg0;
                }
                if (arg1->flags & 1) {
                    offset = -offset;
                }
                pos = sCursorHandBasePos[index];
                arg1->x = pos[0] + offset;
                arg1->y = pos[1];
            }
            if (!(gCupSelect.flags & 4) && index == 0) {
                arg0 = (s16)((arg0 + 1) % 12);
                sCursorBobPhase = arg0;
            }
            break;
        default:
            break;
    }
    return 0;
}


/* UI node callback for cleared-cup trophies ('b_cp', 'ni_0'..'ni_3', 'u_cp', 'ch_0'..'ch_3'). */
// A cleared-level badge (see CupSelectTrophyContext): shown when its bit is set, fading in with its cup's row; its
// twinkle runs once the row has stopped.
s32 CupSelect_ClearedTrophyNodeCallback(s32 arg0, UiNode *arg1) {
    s32 one;
    CupSelectTrophyContext *sub;
    s16 index;
    s16 bit;
    u16 *flags;
    CupSelectCupEntry *entry;
    UiImageNode *image = UI_IMAGE(arg1);

    sub = (CupSelectTrophyContext *)arg1->userData;
    one = 1;
    index = sub->cupSlot;
    bit = sub->trophyBit;
    flags = sub->clearMask;
    switch (arg0) {
        case 0:
            image->renderMode = 0x21;
            sub->baseX = arg1->x;
            sub->baseY = arg1->y;
            if (*flags & (1 << bit)) {
                entry = &sCupEntries[index];
                sub->glintVisible = CupSelect_SpawnTrophyGlint(sub->baseX + entry->glintOffsetX, sub->baseY + entry->glintOffsetY, entry->glintPhases[bit]);
            } else {
                sub->glintVisible = NULL;
            }
            break;
        case 1:
            if (*flags & (1 << bit)) {
                arg1->status |= 2;
                image->primColor[3] = image->envColor[3] = (u8)gCupSelect.rows.alphas[index];
                arg1->x = gCupSelect.rows.xOffsets[index] + sub->baseX;
                if (sub->glintVisible != NULL) { // PORT: NULL when the bit was clear at attach time
                    if (gCupSelect.rows.alphas[index] == 0xFF && gCupSelect.rows.xOffsets[index] == 0) {
                        *sub->glintVisible = one;
                    } else {
                        *sub->glintVisible = 0;
                    }
                }
            } else {
                arg1->status &= 0xFFFD;
            }
            break;
        default:
            break;
    }
    return 0;
}

/* mkdraft:CupSelect_ImageWindowFrameNodeCallback begin */
extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header

/* UI node callback for the arena preview thumbnail border ('i_wi'); draws a vertically scaled 9-slice frame. */
// The description window's frame ('i_wi'), its height scaled by gCupSelect.windowOpen.
s32 CupSelect_ImageWindowFrameNodeCallback(s32 arg0, UiNode *arg1) {
    s32 height;
    s32 trim;
    float scaled;
    if ((arg0 != 0) && (arg0 == 1)) {
        scaled = (f32)arg1->height * gCupSelect.windowOpen;
        height = (s32)(((f32)arg1->height * gCupSelect.windowOpen) + ((scaled > 0.0f) ? 0.5f : -0.5f));
        trim = (arg1->height - height) / 2;
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        CupSelect_DrawNineSliceBorder(arg1->x, arg1->y + trim, arg1->width, height);
    }
    return 0;
}

/* UI node callback for the color-carrier node ('wi_c'); caches its pointer for CupSelect_DescWindowFrameNodeCallback. */
s32 CupSelect_WindowColorNodeCallback(s32 arg0, UiNode *arg1) {
    switch (arg0) {
        case 0:
            gCupSelect.infoWindowColorNode = arg1;
            break;
        case 1:
            break;
        default:
            break;
    }
    return 0;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_LoadBlock(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
/* Draws the horizontally stretched interior fill texture (archive 44, entry 0) inside a framed window. */
void CupSelect_DrawWindowInteriorFill(s32 x, s32 y, s32 width, s32 height) {
    u8 *tex;
    f32 step;
    f32 pad; // FAKE
    s32 w;
    s32 h;
    f32 scale;

    tex = (u8 *)ResourceManager_GetTexture(44, 0);
    if (tex == NULL) {
        return;
    }
    w = width - 16;
    h = height - 16;
    scale = (f32)w / (f32)(u32)*(u16 *)tex;
    if (scale > 0.0f && w > 0 && h > 0) {
        Texture_LoadBlock(tex);
        step = 1024.0f / scale;
        // FAKE: the unsigned 16U keeps IDO from reusing w and h across the call.
        GfxRect_DrawTextured(x + 8, y + 8, width - 16U, height - 16U, 0, 0,
                             (s32)(((step > 0.0f) ? 0.5f : -0.5f) + step), 1024, 0);
    }
}

/* mkdraft:CupSelect_DescWindowFrameNodeCallback begin */
extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: D_80094E78 is declared in a header


/* UI node callback for the bottom description window ('s_wi'); renders both its tinted fill and 9-slice border. */
// The description window's fill ('s_wi'), tinted with the colors of node 'wi_c'.
s32 CupSelect_DescWindowFrameNodeCallback(s32 arg0, UiNode *arg1) {
    s32 height;
    s32 trim;
    UiTextNode *color;
    float scaled;

    if ((arg0 != 0) && (arg0 == 1)) {
        scaled = (f32)arg1->height * gCupSelect.windowOpen;
        height = (s32)(((f32)arg1->height * gCupSelect.windowOpen) + ((scaled > 0.0f) ? 0.5f : -0.5f));
        trim = (arg1->height - height) / 2;
        gSPDisplayList(D_800D0510++, D_80094E78);
        gDPSetCombine(D_800D0510++, 0xFC50FEA1, 0x33FDFAFD);
        if (gCupSelect.infoWindowColorNode != NULL) {
            // the N64 read the node's words at 0x28 (environment) and 0x2C (primitive)
            color = UI_TEXT(gCupSelect.infoWindowColorNode);
            gDPSetEnvColor(D_800D0510++, color->color[0], color->color[1], color->color[2], color->color[3]);
            gDPSetPrimColor(D_800D0510++, 0, 0, color->color2[0], color->color2[1], color->color2[2], 0xFF);
        }
        CupSelect_DrawWindowInteriorFill(arg1->x, arg1->y + trim, arg1->width, height);
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        CupSelect_DrawNineSliceBorder(arg1->x, arg1->y + trim, arg1->width, height);
    }
    return 0;
}

/* Computes the number of unlocked divisions (1..max) per cup from sStadiumSaveRecord clear bitmasks. */
void CupSelect_CalcUnlockedDivisions(CupSelectState *arg0) {
    s32 i;
    s32 j;
    u8 flags;

    for (i = 0; i < 4; i++) {
        flags = 0;
        switch (i) {
            case 0:
                flags = sStadiumSaveRecord.unk_06;
                break;
            case 1:
                flags = sStadiumSaveRecord.unk_07;
                break;
            case 2:
                flags = sStadiumSaveRecord.unk_09;
                break;
            case 3:
                flags = sStadiumSaveRecord.unk_08;
                break;
        }
        arg0->unlockedDivisions[i] = 1;
        for (j = 0; j < 4; j++) {
            if (flags & (1 << j)) {
                arg0->unlockedDivisions[i] = j + 2;
                if (sCupEntries[i].maxDivisions < arg0->unlockedDivisions[i]) {
                    arg0->unlockedDivisions[i] = sCupEntries[i].maxDivisions;
                }
            }
        }
    }
}

/* Copies each cup's cleared-division bitmask from sStadiumSaveRecord into sClearedCupMasks. */
void CupSelect_LoadClearedCupMasks(CupSelectState *arg0) {
    s32 i;
    u8 value;

    for (i = 0; i < 4; i++) {
        value = 0;
        switch (i) {
            case 0:
                value = sStadiumSaveRecord.unk_06;
                break;
            case 1:
                value = sStadiumSaveRecord.unk_07;
                break;
            case 2:
                value = sStadiumSaveRecord.unk_09;
                break;
            case 3:
                value = sStadiumSaveRecord.unk_08;
                break;
        }
        arg0->clearedCupMasks[i] = value;
    }
}

extern s32 ResourceManager_LoadTextureFile(u16);
extern void *UiScript_Load(s32);
extern void UiScript_LoadResources(u8 *, s32 *);
extern void *UiTree_FindNode(void *, s32);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern s32 func_8004C4B0(s32);
// PORT: Text_GetString is declared in port_types.h
extern void *process_geo_layout(void *, void *);
extern void ModelRenderer_InitDisplayRoots(void);
extern void func_817000A4(void);
extern s32 func_81700974(s32, s32, s32, s32, const char *, u8 *, u8 *, s32); // PORT: as defined in fragment18 (arg4 is the text)
extern void func_81700C70(s32);

extern Color_RGB8 sHeaderBarColorPrimary;
extern Color_RGB8 sHeaderBarColorSecondary;

/* Initializes Cup Select state, loads UI script 0x72 and texture/text archives, attaches all callbacks, and sets up header bars. */
void CupSelect_InitScreen(s32 arg0, s32 arg1) {
    CupSelectState *setup = &gCupSelect;
    s32 i;
    void *node;
    s32 fl;
    Color_RGB8 px = sHeaderBarColorPrimary;
    Color_RGB8 py = sHeaderBarColorSecondary;
    s32 one;
    CupSelectCupLabelSlideHeader *hdr = &gCupSelect.transition;
    CupSelectCupLabelSlideTracks *tracks = &gCupSelect.rows;

    // Constants written through `one` so uopt does not colour 1/-1 across the stores.
    one = 1;
    switch (arg0) {
        default:
            setup->cursorCup = one;
            break;
        case 1:
            setup->cursorCup = 0;
            break;
        case 2:
            setup->cursorCup = one;
            break;
        case 3:
            setup->cursorCup = 2;
            break;
        case 4:
            setup->cursorCup = 3;
            break;
    }
    setup->confirmedCup = -one;
    setup->cursorDivision = 0;
    gCupSelect.confirmedDivision = -one;
    setup->selectedRulesData = NULL;
    UiColor_Set(hdr->highlightColor.rgba, 0xFFFF00FF);
    setup->cupImage = NULL;
    hdr->state = 0;
    hdr->labelsStarted = -one;
    // FAKE: the never-taken loop below is fully unrolled, and uopt does not refold its leftover
    // `fl | 0`, so `fl |= 3` stays retail's `or a0,zero,zero; ori a0,a0,3` instead of `li 3`.
    fl = 0;
    tracks->frameCounter = 0;
    for (arg0 = 0; arg0 < 4; arg0++) {
        if (arg0 == 4) {
            fl = fl | arg0 * 0;
        }
    }
    fl |= 3;
    gCupSelect.flags = fl;
    for (i = 0; i < 4; i++) {
        tracks->xOffsets[i] = sCupEntries[i].slideStartX;
        tracks->slideTimers[i] = -one;
        tracks->alphas[i] = 0;
        tracks->fadeTimers[i] = 0;
    }
    CupSelect_ClearTrophyGlints();
    setup->uiLayoutScript = UiScript_Load(0x72);
    if (setup->uiLayoutScript != NULL) {
        UiScript_LoadResources((u8 *)setup->uiLayoutScript, 0);
    }
    ResourceManager_LoadTextureFile(0x49);
    ResourceManager_LoadTextureFile(0x4D);
    ResourceManager_LoadTextureFile(0x4B);
    ResourceManager_LoadTextureFile(0x2C);
    ResourceManager_LoadTextureFile(0x93);
    func_8004C4B0(0x2E);
    node = MainPool_AllocState(main_pool_get_available(), 0);
    setup->uiTreeRoot = UiScript_Build(node, setup->uiLayoutScript);
    setup->geoRootNode = process_geo_layout(node, sCupSelectGeoLayout);
    MainPool_FinalizeAllocation(node);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x42414259), CupSelect_StadiumDetailNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x4E494E54), CupSelect_StadiumDetailNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x43484C47), CupSelect_StadiumDetailNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x52545247), CupSelect_RulesButtonNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x52554C45), CupSelect_RulesButtonNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x625F7031), CupSelect_CupLabelBarNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x625F7032), CupSelect_CupLabelBarNodeCallback, (void *)1);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6E5F7031), CupSelect_CupLabelBarNodeCallback, (void *)2);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6E5F7032), CupSelect_CupLabelBarNodeCallback, (void *)3);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x755F7031), CupSelect_CupLabelBarNodeCallback, (void *)4);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x755F7032), CupSelect_CupLabelBarNodeCallback, (void *)5);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x635F7031), CupSelect_CupLabelBarNodeCallback, (void *)6);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x696D6765), CupSelect_CupPreviewImageNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x695F7769), CupSelect_ImageWindowFrameNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x77695F63), CupSelect_WindowColorNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x735F7769), CupSelect_DescWindowFrameNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x736C6966), CupSelect_CupDescTextNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6E616D30), CupSelect_CupNameTextNodeCallback, 0);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6C765F30), CupSelect_CupLevelTextNodeCallback, (void *)1);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6E616D31), CupSelect_CupNameTextNodeCallback, (void *)2);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6C765F31), CupSelect_CupLevelTextNodeCallback, (void *)3);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6E616D32), CupSelect_CupNameTextNodeCallback, (void *)4);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6C765F32), CupSelect_CupLevelTextNodeCallback, (void *)5);
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6E616D33), CupSelect_CupNameTextNodeCallback, (void *)6);
    for (i = 0; i < 4; i++) {
        UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x74655F30 + i), CupSelect_CursorHandNodeCallback, (void *)(intptr_t)i);
    }
    CupSelect_CalcUnlockedDivisions(setup);
    CupSelect_LoadClearedCupMasks(setup);
    sBadgeLittle.cupSlot = 0;
    sBadgeLittle.trophyBit = 0;
    sBadgeLittle.clearMask = &setup->clearedCupMasks[0];
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x625F6370), CupSelect_ClearedTrophyNodeCallback, &sBadgeLittle);
    for (i = 0; i < 4; i++) {
        sBadgePoke[i].cupSlot = 1;
        sBadgePoke[i].trophyBit = i;
        sBadgePoke[i].clearMask = &setup->clearedCupMasks[1];
        UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x6E695F30 + i), CupSelect_ClearedTrophyNodeCallback, &sBadgePoke[i]);
    }
    sBadgePrime.cupSlot = 2;
    sBadgePrime.trophyBit = 0;
    sBadgePrime.clearMask = &setup->clearedCupMasks[2];
    UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x755F6370), CupSelect_ClearedTrophyNodeCallback, &sBadgePrime);
    for (i = 0; i != 4; i++) {
        sBadgeChallenge[i].cupSlot = 3;
        sBadgeChallenge[i].trophyBit = i;
        sBadgeChallenge[i].clearMask = &setup->clearedCupMasks[3];
        UiNode_SetCallback(UiTree_FindNode(setup->uiTreeRoot, 0x63685F30 + i), CupSelect_ClearedTrophyNodeCallback, &sBadgeChallenge[i]);
    }
    ModelRenderer_InitDisplayRoots();
    CupSelect_InitBanners();
    CupSelect_InitBgWipeState();
    func_817000A4();
    node = UiTree_FindNode(setup->uiTreeRoot, 0x62617230);
    func_81700974(0, 0, ((UiNode *)node)->y, 0x10, Text_GetString(0x2E, 0xD), &px, &py, *(s16 *)sCupSelectParams);
    node = UiTree_FindNode(setup->uiTreeRoot, 0x62617231);
    func_81700974(2, 0, ((UiNode *)node)->y, 8, 0, &px, &py, 0);
    if (arg1 == 0) {
        func_81700C70(0);
    }
    CupSelect_ResetInfoWindow();
}

extern void Font_ResetDrawState(void);
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_EndDraw(void);
/* Resets font state to style (8, 0) with white color (#FFFFFF) and flushes queued text. */
void CupSelect_FlushQueuedText(void) {
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    Font_SetEnvColor(0, 0xFF, 0xFF, 0xFF);
    Font_EndDraw();
}

extern Gfx *D_800D0510;
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_LoadBlock(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
/* Draws a tinted horizontal gradient strip from texture (77, 0), optionally mirrored horizontally when flip != 0. */
void CupSelect_DrawCupLabelBarStrip(s32 x, s32 y, s32 width, s32 height, Color_RGB8 *color, s32 flip) {
    u8 *tex;
    f32 scale;
    s32 s;
    f32 step;

    tex = (u8 *)ResourceManager_GetTexture(77, 0);
    if (tex != NULL) {
        scale = (f32)width / (f32)(u32)*(u16 *)tex;
        if (scale > 0.0f && width > 0 && height > 0) {
            gDPPipeSync(D_800D0510++);
            gDPSetEnvColor(D_800D0510++, color->r, color->g, color->b, 255);
            s = 0;
            if (flip != 0) {
                s = (*(u16 *)tex - 1) << 5;
                scale = 0.0f - scale;
            }
            Texture_LoadBlock(tex);
            step = 1024.0f / scale;
            GfxRect_DrawTextured(x, y, width, height, s, 0, (s32)(((step > 0.0f) ? 0.5f : -0.5f) + step), 1024, 0);
        }
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_LoadBlock(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);

// Close to func_8260B8CC (fragment20); draws resource 75 instead of 81, returns early when
// ResourceManager_GetTexture finds no resource or height is not positive, and passes the resource to
// Texture_LoadBlock before drawing. Same body as func_82100214 (fragment25).
/* Draws an 8-quad 9-slice window border from the 4-tile horizontal strip in texture (75, 0). */
void CupSelect_DrawNineSliceBorder(s32 x, s32 y, s32 width, s32 height) {
    void *resource; // PORT: a pointer (was 32-bit)
    s32 tile_width;
    s32 tile_height;

    resource = ResourceManager_GetTexture(75, 0);
    if (resource != 0 && height > 0) {
        tile_width = ((u16 *)resource)[0] / 4;
        tile_height = ((u16 *)resource)[1];
        Texture_LoadBlock((u8 *)resource);
        GfxRect_DrawTextured(x, y, tile_width, tile_height, 0, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x + tile_width, y, width - tile_width * 2, tile_height,
                             tile_width << 5, 0, 0, 1024, 0);
        GfxRect_DrawTextured(x + width - tile_width, y, tile_width, tile_height,
                             tile_width << 5, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x, y + tile_height, tile_width, height - tile_height * 2,
                             (tile_width * 2) << 5, 0, 1024, 0, 0);
        GfxRect_DrawTextured(x, y + height - tile_height, tile_width, tile_height,
                             (tile_width * 2) << 5, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x + tile_width, y + height - tile_height,
                             width - tile_width * 2, tile_height,
                             (tile_width * 3) << 5, 0, 0, 1024, 0);
        GfxRect_DrawTextured(x + width - tile_width, y + height - tile_height,
                             tile_width, tile_height, (tile_width * 3) << 5, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x + width - tile_width, y + tile_height,
                             tile_width, height - tile_height * 2,
                             (tile_width * 3) << 5, 0, 1024, 0, 0);
    }
}

extern void BgStage_AdvanceFrame();
extern void BgStage_DrawFrame();
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void UiTree_Draw(u8 *arg0);// PORT: as defined in game/src/4F800.c
extern void func_81700908();
s32 CupSelect_DrawBgLayer(s32);
extern void CupSelect_UpdateAndDrawTrophyGlints();

/* Renders one complete Cup Select frame: background pass 0, UI/header/text/glints/3D banners, wipe pass 1, and frame submit. */
void CupSelect_DrawFrame(void) {
    BgStage_DrawFrame();
    if (CupSelect_DrawBgLayer(0) == 0) {
        UiTree_Draw((u8 *)gCupSelect.uiTreeRoot);
        func_81700908();
        CupSelect_FlushQueuedText();
        CupSelect_UpdateAndDrawTrophyGlints();
        Geo_RenderRootNode(gCupSelect.geoRootNode);
    }
    CupSelect_DrawBgLayer(1);
    BgStage_AdvanceFrame();
}

/* Returns 1 once the reverse entry background wipe has finished (wrapper for CupSelect_IsBgWipeIdle). */
s32 CupSelect_IsEntryWipeFinished(void) {
    return CupSelect_IsBgWipeIdle();
}

extern void Audio_PlayCue(s32 arg0);
extern s32 BattleSetup_GetRulesForRoom(s32 arg0, s32 arg1, s32 arg2);
/* PORT: BattleRules_GetPreset is declared in port_types.h */ // PORT: returns the rules record
extern void *D_80087200;

// Movement-table walk for one entry of sCupEntries (0x24 bytes per entry). The four
// direction bits of the button word at D_80087200+8 select one neighbour index each
// (0x10/0x12/0x14/0x16, negative = not a legal move); the walked index is compared
// against the function-entry value to decide whether the menu position moved.
// The index and the button-word base are read through pointer locals so they stay in
// registers across the four checks instead of being reloaded at each use.

/* Processes cup-list controller input (4-way neighbor graph, A confirm, B cancel, R Rules Viewer). */
s32 CupSelect_HandleCupInput(void) {
    s32 result;
    s16 *index_ptr = &gCupSelect.cursorCup;
    void **pool_ptr = &D_80087200;
    s32 start_index;
    s16 next_a;
    s16 next_b;
    s16 next_c;
    s16 next_d;
    s32 call_result;
    u32 buttons;
    u32 buttons_final;
    CupSelectCupEntry *entry;

    result = 0;
    start_index = *index_ptr;
    if (CupSelect_AreCupLabelsShown() == 0) {
        return 0;
    }
    if (CupSelect_AreBannersHidden() == 0) {
        return 0;
    }
    buttons = *(u16 *)((u8 *)(*pool_ptr) + 8);
    if (buttons & 0x800) {
        entry = &sCupEntries[*index_ptr];
        next_a = entry->neighbors[0];
        if (next_a >= 0) {
            (*index_ptr) = next_a;
            buttons = *(u16 *)((u8 *)(*pool_ptr) + 8);
        }
    }
    if (buttons & 0x400) {
        entry = &sCupEntries[*index_ptr];
        next_b = entry->neighbors[1];
        if (next_b >= 0) {
            (*index_ptr) = next_b;
            buttons = *(u16 *)((u8 *)(*pool_ptr) + 8);
        }
    }
    if (buttons & 0x200) {
        entry = &sCupEntries[*index_ptr];
        next_c = entry->neighbors[2];
        if (next_c >= 0) {
            (*index_ptr) = next_c;
            buttons = *(u16 *)((u8 *)(*pool_ptr) + 8);
        }
    }
    if (buttons & 0x100) {
        entry = &sCupEntries[*index_ptr];
        next_d = entry->neighbors[3];
        if (next_d >= 0) {
            (*index_ptr) = next_d;
        }
    }
    if (start_index != (*index_ptr)) {
        Audio_PlayCue(1);
    }
    {
        entry = &sCupEntries[*index_ptr];
        buttons_final = *(u16 *)((u8 *)(*pool_ptr) + 8);
        if (buttons_final & 0x8000) {
            result = 1;
            gCupSelect.confirmedCup = (*index_ptr);
            Audio_PlayCue(0x8C);
        } else if (buttons_final & 0x4000) {
            result = 1;
            gCupSelect.confirmedCup = -1;
            Audio_PlayCue(3);
        } else if (buttons_final & 0x10) {
            call_result = BattleSetup_GetRulesForRoom(entry->cupId, 1, (s32) * (s16 *)sCupSelectParams);
            result = 1;
            gCupSelect.confirmedCup = -2;
            gCupSelect.selectedRulesData = BattleRules_GetPreset(call_result);
            Audio_PlayCue(0xD2);
        }
    }
    return result;
}

/* mkdraft:CupSelect_HandleDivisionInput begin */
extern void *D_80087200;
s32 CupSelect_AreBannersShown();
extern void Audio_PlayCue(s32 arg0);

// Controller-driven counter: gCupSelect.cursorLevel is stepped down/up by the 0x200/0x100
// flags at D_80087200+0x8 and clamped to [0, ceiling], ceiling = levelCount[chosenCup]. When the counter differs from the value saved at entry,
// Audio_PlayCue(1) is called. The 0x8000/0x4000 flags latch gCupSelect.chosenLevel from the
// counter (or -1) and return 1; otherwise the function returns 0.

/* Processes ball-class division input (Left/Right clamped to unlocked count, A confirm, B cancel). */
s32 CupSelect_HandleDivisionInput(void)
{
    s32 result;
    s32 pad[2]; // Stack spacer: ceiling at 0x20(sp), result at 0x2C(sp).
    s32 ceiling;
    s32 previous;
    s16 counterDown;
    s16 selected;
    s16 counterUp;
    s32 current;
    s32 buttons;
    // Pointer form: each access reloads gCupSelect.cursorLevel through %hi/%lo, matching
    // the two lui/addiu pairs in the target.
    s16 *counterPtr = &gCupSelect.cursorDivision;

    result = 0;
    ceiling = gCupSelect.unlockedDivisions[gCupSelect.confirmedCup];
    previous = gCupSelect.cursorDivision;
    if (CupSelect_IsInfoWindowClosed() == 0)
    {
        return 0;
    }
    if (CupSelect_AreBannersShown() == 0)
    {
        return 0;
    }
    // PORT: Seeded Challenge Cup enhancement. Z opens the seed window, which then takes the buttons.
    // (ControllerState buttonsPressed at 8, buttonsRepeat at 0xC)
    if (Port_Enh_SeedCupDivisionInput(gCupSelect.confirmedCup == F19_CUP_CHALLENGE, *(u16 *) ((u8 *) D_80087200 + 8),
                                      *(u16 *) ((u8 *) D_80087200 + 0xC))) {
        Port_Enh_SeedCupPublish();
        return 0;
    }
    Port_Enh_SeedCupPublish();
    if ((*((u16 *) (((u8 *) D_80087200) + 8))) & 0x200)
    {
        counterDown = (*counterPtr) - 1;
        *counterPtr = counterDown;
        if (counterDown < 0)
        {
            *counterPtr = 0;
        }
    }
    if ((*((u16 *) (((u8 *) D_80087200) + 8))) & 0x100)
    {
        counterUp = (*counterPtr) + 1;
        *counterPtr = counterUp;
        if (counterUp >= ceiling)
        {
            counterUp = ceiling - 1;
            *counterPtr = counterUp;
        }
    }
    current = *counterPtr;
    if (previous != current)
    {
        Audio_PlayCue(1);
    }
    buttons = *((u16 *) (((u8 *) D_80087200) + 8));
    if (buttons & 0x8000)
    {
        result = 1;
        selected = *counterPtr;
        gCupSelect.confirmedDivision = selected;
        Audio_PlayCue(0x8D);
        Port_Enh_SeedCupDivisionChosen(gCupSelect.confirmedCup == F19_CUP_CHALLENGE); // PORT: Seeded Challenge Cup
    }
    else if (buttons & 0x4000)
    {
        result = 1;
        gCupSelect.confirmedDivision = -1;
        Audio_PlayCue(3);
    }
    return result;
}

/* Returns 1 once cup labels and info windows are both hidden and 2 settle frames have elapsed. */
s32 CupSelect_WaitRulesExitReady(void) { s32 result = 0; s16 *counter = &gCupSelect.delayFrames; if (CupSelect_AreCupLabelsHidden()) result = 1; if (CupSelect_IsInfoWindowClosed()) result |= 2; if (result == 3) { if (++counter[0] < 2) result = 0; } else result = 0; return result; }

extern void StageLoader_WaitForRetrace(void);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: ResourceManager_LoadImage is declared in port_types.h
extern void StageLoader_EmitSegments(void);
extern void CupSelect_StartBgWipe(s32);
extern s32 Display_GetRefreshRate(void);
extern void Audio_FadeOutMusic(s32);

/* Loads the confirmed cup's wallpaper, runs the forward 15x20 tile wipe, and fades BGM once complete. */
s32 CupSelect_UpdateConfirmBgWipe(void) {
    s32 result;
    s32 ready;
    CupSelectCupEntry *entry;
    s16 *counter;

    result = 0;
    entry = &sCupEntries[gCupSelect.confirmedCup];
    counter = &gCupSelect.delayFrames;
    ready = CupSelect_AreBannersHidden();
    if (ready == 0) {
        return 0;
    }
    if (gCupSelect.cupImage == NULL) {
        if (++counter[0] >= 2) {
            StageLoader_WaitForRetrace();
            main_pool_pop_state(0x63776C70);
            gCupSelect.cupImage = ResourceManager_LoadImage(entry->bgWallpaperId);
            main_pool_push_state(0x63776C70);
            StageLoader_EmitSegments();
            CupSelect_StartBgWipe(0);
            counter[0] = 0;
        }
    } else if (CupSelect_IsBgWipeComplete() != 0) {
        if (++counter[0] >= 2) {
            result = 1;
            Audio_FadeOutMusic(Display_GetRefreshRate());
        }
    }
    return result;
}

/* Advances the 8-state Cup Select screen FSM (0: fade-in, 1: reverse wipe, 2: cup select, 3: division select, 4: rules exit, 5: bg wipe exit, 6: Challenge delay, 7: fade-out, 8: done). */
s32 CupSelect_StepStateMachine(s32 arg0, s32 arg1) {
    s32 result;
    CupSelectState *timer = &gCupSelect;
    CupSelectCupEntry *entry;
    result = arg0;
    switch (arg0) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            result = 2;
            if (arg1 != 0) {
                func_81700C0C(0);
            }
            CupSelect_StartCupLabelSlideIn();
            CupSelect_OpenInfoWindow();
        }
        break;
    case 1:
        if (CupSelect_IsEntryWipeFinished() != 0) {
            result = 2;
            if (arg1 != 0) {
                func_81700C0C(0);
            }
            CupSelect_StartCupLabelSlideIn();
            CupSelect_OpenInfoWindow();
            sCupSelectParams[2] = 0;
        }
        break;
    case 2:
        if (CupSelect_HandleCupInput() != 0) {
            timer->cursorDivision = 0;
            timer->confirmedDivision = -1;
            if (timer->confirmedCup >= 0) {
                entry = &sCupEntries[timer->confirmedCup];
                if (entry->maxDivisions >= 2) {
                    timer->cursorDivision = timer->unlockedDivisions[timer->confirmedCup] - 1;
                    func_81700B8C(2, (const char *)Text_GetString(timer->nameArchive[timer->confirmedCup], timer->nameEntry[timer->confirmedCup]));
                    func_81700C0C(2);
                    result = 3;
                    CupSelect_ConfigureBanners(entry->cupId, timer->unlockedDivisions[timer->confirmedCup]);
                    CupSelect_StartBannersSlideIn();
                    CupSelect_StartCupLabelSlideOut();
                    timer->flags &= 0xFFFE;
                    CupSelect_CloseInfoWindow();
                } else if (entry->useFadeExit == 0) {
                    result = 5;
                    timer->cupImage = NULL;
                    timer->flags |= 4;
                    timer->delayFrames = 0;
                } else {
                    result = 6;
                    timer->delayFrames = 0;
                    Audio_FadeOutAllForStage(15);
                }
            } else if (timer->confirmedCup == -2) {
                result = 4;
                timer->delayFrames = 0;
                CupSelect_StartCupLabelSlideOut();
                CupSelect_CloseInfoWindow();
            } else {
                result = 7;
                StageContext_SetClearColor(1);
                StageFade_StartFromTransparent(5);
                Audio_FadeOutAllForStage(15);
            }
        }
        break;
    case 4:
        if (CupSelect_WaitRulesExitReady() != 0) {
            result = 8;
        }
        break;
    case 3:
        if (CupSelect_HandleDivisionInput() != 0) {
            if (timer->confirmedDivision >= 0) {
                CupSelectCupEntry *entry;
                entry = &sCupEntries[timer->confirmedCup];
                if (entry->useFadeExit == 0) {
                    result = 5;
                    timer->cupImage = NULL;
                    timer->flags |= 4;
                    timer->delayFrames = 0;
                } else {
                    result = 6;
                    timer->delayFrames = 0;
                    Audio_FadeOutAllForStage(15);
                }
                CupSelect_StartBannersConfirmExit();
            } else {
                result = 2;
                func_81700D44(2);
                CupSelect_StartBannersSlideOut();
                CupSelect_StartCupLabelSlideIn();
                timer->flags |= 1;
                CupSelect_OpenInfoWindow();
            }
        }
        break;
    case 5:
        if (CupSelect_UpdateConfirmBgWipe() != 0) {
            result = 8;
        }
        break;
    case 6:
        if (++timer->delayFrames >= 20) {
            result = 7;
            StageContext_SetClearColor(1);
            StageFade_StartFromTransparent(5);
        }
        break;
    case 7:
        if (StageContext_GetFadeMode() == 1) {
            result = 8;
        }
        break;
    }
    return result;
}
/* Loads the Stadium background, initializes Cup Select, and runs the per-frame update/draw loop until state 8. */
s32 CupSelect_RunScreenLoop(s32 arg0, s32 arg1) {
    s32 result;
    s32 state;
    CupSelectCupEntry *entry;

    result = 0;
    state = 0;
    if (sCupSelectParams[2] != 0) {
        state = 1;
    }
    ResourceManager_Init(263);
    gCupSelect.wipeImage = ResourceManager_LoadImage(12);
    CupSelect_InitScreen(arg0, arg1);
    main_pool_push_state(0x63776C70);
    entry = &sCupEntries[gCupSelect.cursorCup];
    gCupSelect.cupImage = ResourceManager_LoadImage(entry->bgWallpaperId);
    StageLoader_EmitSegments();
    if (StageContext_GetFadeMode() != 0) {
        StageLoader_RunFrames(2);
        StageFade_StartFromOpaque(5);
    }
    do {
        Game_ReadInputs();
        CupSelect_UpdateBgWipe();
        func_8170024C();
        CupSelect_UpdateCupLabelSlide();
        CupSelect_UpdateInfoWindow();
        CupSelect_UpdateBanners();
        CupSelect_DrawFrame();
        state = CupSelect_StepStateMachine(state, arg1);
    } while (state != 8);
    if (gCupSelect.confirmedCup == -2) {
        result = 2;
    }
    StageLoader_WaitForRetrace();
    main_pool_pop_state(0x63776C70);
    return result;
}

/* Packs the confirmed cup and division indices as 1-based halfwords ((div + 1) << 16) | (cup + 1), or 0 on cancel. */
s32 CupSelect_PackSelectionResult(void) {
    s16 *p = &gCupSelect.confirmedCup;
    s32 var_v1 = 0;
    s32 var_a0 = 0;
    if (*p >= 0) var_v1 = *p + 1;
    if (gCupSelect.confirmedDivision >= 0) var_a0 = gCupSelect.confirmedDivision + 1;
    return (var_a0 << 16) | var_v1;
}

/* mkdraft:CupSelect_Main begin */
extern u8 *Asset_LoadToSegment(s32, u8 *, u8 *, s32);
// PORT: Fragment_LoadAndCall is declared in port_types.h
extern u8 *Font_Init(s32 flags, s32 side);// PORT: as defined in game/src/47580.c
extern void func_80047610(void);
extern void func_8004C398(void);
extern void Save_EnsureBankLoaded(s32);
extern void StageLoader_EmitSegments(void);
extern void StageLoader_WaitForRetrace(void);
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern s32 CupSelect_RunScreenLoop(s32, s32);
extern u8 D_1000000;
extern u8 D_446E30;
extern u8 D_447D00;
// PORT: D_82C00000 is declared in a header
extern u8 fragment83_ROM_START;
extern u8 fragment84_ROM_START;

/* Fragment 19 entry point; loads Stadium save data and alternates between Cup Select and Rules Viewer (fragment 83). */
// Fragment entry. Returns CupSelect_PackSelectionResult's (chosenLevel + 1) << 16 | (chosenCup + 1), 0 after B. PORT: retail is void
// and returns CupSelect_PackSelectionResult's result left in v0; Stadium_RunCupSelect uses it.
s32 CupSelect_Main(s32 arg0, s8 *arg1) {
    struct BattleRules **selectedRulesPtr = &gCupSelect.selectedRulesData;
    s32 var_a1;
    u32 var_s0;
    s32 var_s2;
    s32 var_s3;

    var_s2 = arg0;
    var_s0 = 1;
    var_s3 = 1;
    sCupSelectParams = arg1;
    Port_Enh_SeedCupLeft(); // PORT: Seeded Challenge Cup: the cup list is up again
    main_pool_push_state(0x4350534C);
    Font_Init(0x1C, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, &D_446E30, &D_447D00, 0);
    Save_EnsureBankLoaded(3);
    var_a1 = 0;
    // FAKE: the redundant else arm keeps the two-arm block uopt folds into beqz/b/li (plain ``if (x) var_a1 = 1;'' gives no branch); 300 without
    if (*(s16 *) sCupSelectParams != 0) {
        var_a1 = 1;
    } else {
        var_a1 = 0;
    }
    Save_GetRoundProgress(&sStadiumSaveRecord, var_a1);
    StageLoader_EmitSegments();
    do {
        main_pool_push_state(0x6C6F6F70);
        // FAKE: the (s32) dispatch keeps the case constants from being CSE'd with ``var_s0 = 1'' below (uncast switch gives move s0,s4); 200 without
        switch ((s32) var_s0) {
            case 1:
                var_s0 = CupSelect_RunScreenLoop(var_s2, var_s3);
                var_s3 = 0;
                func_8004C398();
                break;
            case 2:
                var_s0 = 1;
                if ((*selectedRulesPtr) != NULL) {
                    Fragment_LoadAndCall(((u32) ((s32) &D_82C00000 & 0x0FF00000) >> 0x14) - 0x10, &fragment83_ROM_START, &fragment84_ROM_START, 0, (uintptr_t)*selectedRulesPtr);
                }
                var_s2 = (gCupSelect.cursorCup + 1) & 0xFFFF;
                break;
        }
        main_pool_pop_state(0x6C6F6F70);
    } while (var_s0 != 0);
    StageLoader_WaitForRetrace();
    func_80047610();
    main_pool_pop_state(0x4350534C);
// !bug: CupSelect_Main is declared void and discards this return value; callers in
    // src/674D0.c only receive the packed cup/division because $v0 holds it at jr $ra.
    //@src/674D0.c
    return CupSelect_PackSelectionResult();
}
