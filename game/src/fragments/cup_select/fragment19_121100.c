#include "global.h"
#include "fragment19.h"
#include "enhancements/enhancements.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8 StageContext_GetFadeMode(void);
void StageContext_SetClearColor(u16);
s32 StageFade_StartFromOpaque(s32);
s32 StageFade_StartFromTransparent(s32);
void func_800086A4(s32);
void func_80035424(s32);
void func_8004657C(void);
// PORT: func_8004C09C is declared in port_types.h
void func_80064D28(void);
s32 func_8170024C(void);
s32 func_81700B8C(s32, const char*);
s32 func_81700C0C(s32);
s32 func_81700D44(s32);
void func_82305914(void);
void func_82305988(u16, s32);
void func_823059D4(void);
void func_823059F0(void);
void func_82305A0C(void);



// PORT: one C-owned host struct for this file's N64 .bss (0x82305E68..0x82306844); the decomp's statics and the
// D_82305E6A..D_82305EE8 names inside it are its fields (see CupSelectState in fragment19.h).
CupSelectState gCupSelect;

// Cleared-class badges of the cup rows, nodes 'b_cp' (row 0), 'ni_0'..'ni_3' (row 1), 'u_cp' (row 2) and 'ch_0'..'ch_3'
// (row 3); N64 D_82306850, D_82306860[4], D_823068A0, D_823068B0[4]. PORT: C-owned, they hold pointers.
static unk_func_82301B2C sBadgeLittle;
static unk_func_82301B2C sBadgePoke[4];
static unk_func_82301B2C sBadgePrime;
static unk_func_82301B2C sBadgeChallenge[4];

// Starts the background wipe; arg0 != 0 runs it in reverse (cells fade out).
void func_82300020(s32 arg0) {
    Wipe_8230010C *wipe = &gCupSelect.wipe;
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

extern void func_82300020(s32);
void func_8230009C(void) {
    Wipe_8230010C *state = &gCupSelect.wipe;
    if (D_82305A70[2] == 0) {
        state->state = 0;
        state->counter = 0;
        state->reverse = 0;
    } else {
        func_82300020(1);
    }
}


s32 func_823000E8(void) {
    return gCupSelect.wipe.state == 0;
}

s32 func_823000F8(void) {
    return gCupSelect.wipe.state == 2;
}

// One cell of the 15x20 screen-wipe grid at D_82305EE4 (rows of 20, stored flat).

// Steps the grid wipe: opens alternating rows from opposite sides, fades each opened
// cell over sDuration frames, and sets the state to 2 (or 0 when reversed) once every
// cell is done. sDuration is a function static (at 0x82305B84, see datamig_bss.ld):
// as an extern IDO reloads it after every cell store instead of keeping it in a temp.
void func_8230010C(Wipe_8230010C *w) {
    static s32 sDuration = 10;
    s32 done = 1;
    s32 lim;
    s32 i;
    s32 j;
    WipeCell_8230010C *cell;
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
                if (cell->timer < sDuration) {
                    cell->timer++;
                    cell->alpha = (f32)cell->timer / (f32)sDuration;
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

// Runs func_8230010C on D_82305EE4 only while that state halfword is 1; states 0 and 2
// (tested by func_823000E8 and func_823000F8) do nothing here.
void func_82300368(void) {
    s16 *state; // FAKE: switching on D_82305EE4 directly does not match; diff score 275 without it.

    state = &gCupSelect.wipe.state;
    // karodo; diff score 275 without it.
    if (1) {}
    switch (*state) {
        case 0:
            break;

        case 1:
            func_8230010C(&gCupSelect.wipe);
            break;

        case 2:
            break;
    }
}


// PORT: D_80094E38 is declared in a header

extern Gfx *D_800D0510;


void func_823003B4(Wipe_8230010C *arg0) {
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
    WipeCell_8230010C *entry;
    func_8004657C();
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
extern void func_800468A0(u8 *);
s32 func_823008CC(s32 arg0) {
    s32 pad0; // FAKE
    s32 pad1; // FAKE
    s32 result;

    result = 0;
    switch (gCupSelect.wipe.state) {
        case 0:
            if (arg0 == 0) {
                func_800468A0(gCupSelect.wipeImage);
            }
            break;
        case 1:
            if (arg0 == 0) {
                if (gCupSelect.wipe.reverse != 0) {
                    func_800468A0(gCupSelect.wipeImage);
                }
            } else {
                func_823003B4(&gCupSelect.wipe);
            }
            if (gCupSelect.wipe.reverse == 0) {
                result = 1;
            }
            break;
        case 2:
            if (arg0 != 0) {
                func_800468A0(gCupSelect.cupImage);
            }
            result = 1;
            break;
    }
    return result;
}

/* mkdraft:func_8230099C begin */

void func_8230099C(void) {
    s32 i;
    const s32 enabled = 1;
    if (gCupSelect.transition.state != 0) return;
    gCupSelect.transition.state = enabled;
    gCupSelect.transition.rowsStarted = -enabled;
    gCupSelect.rows.frame = 0;
    for (i = 0; i < 4; i++) {
        gCupSelect.rows.slideX[i] = D_82305A74[i].unk_0E;
        gCupSelect.rows.slideTimer[i] = -1;
        gCupSelect.rows.alpha[i] = 0;
        gCupSelect.rows.fadeTimer[i] = 0;
    }
}
/* mkdraft:func_8230099C end */

void func_82300A78(void) {
    s16 *state = &gCupSelect.transition.state;
    s16 *fields = gCupSelect.rows.slideTimer;
    if (*state != 2) return;
    *state = 3;
    fields[1] = 0;
    fields[2] = 0;
    fields[0] = 0;
    fields[3] = 0;
}

s32 func_82300AB4(void) {
    s32 result = 0;
    if (gCupSelect.transition.state == 0) result = 1;
    return result;
}

s32 func_82300AD4(void) {
    s32 result = 0;
    if (gCupSelect.transition.state == 2) result = 1;
    return result;
}

extern void func_800226C0(s32 arg0);


// Slides each row in (case 1), then fades it in; case 3 slides all rows back out.
// The frame counts are function statics in this file's .data (0x82305B88..0x82305B93),
// so uopt keeps them in registers across the loops.
void func_82300AF8(void) {
    static s32 sSlideInFrames = 5;
    static s32 sSlideOutFrames = 5;
    static s32 sFadeFrames = 10;
    s32 i;
    unk_D_82305A74 *ent;
    s32 done;
    s16 v;
    unk_D_82305A74 *ent2;
    // Writing the counter through a pointer stops uopt from keeping unk_06 in a register
    // across the store, so the second unk_06 read stays in the same temp, as in retail.
    s16 *p = &gCupSelect.rows.frame;

    switch (gCupSelect.transition.state) {
        case 0:
        case 2:
            break;
        case 1:
            if (gCupSelect.transition.rowsStarted < 4) {
                v = *p + 1;
                *p = v;
                if (v % 3 == 0) {
                    gCupSelect.transition.rowsStarted = gCupSelect.transition.rowsStarted + 1;
                }
            }
            for (i = 0, ent = D_82305A74; i < 4; i++, ent++) {
                if (ent->slideStart < gCupSelect.transition.rowsStarted) {
                    if (gCupSelect.rows.slideTimer[i] < sSlideInFrames) {
                        gCupSelect.rows.slideTimer[i]++;
                    }
                    if (gCupSelect.rows.slideTimer[i] == 0) {
                        if (gCupSelect.rows.slideX[i] < 0) {
                            func_800226C0(0xA5);
                        } else {
                            func_800226C0(0xA6);
                        }
                    }
                    if (gCupSelect.rows.slideTimer[i] < sSlideInFrames) {
                        gCupSelect.rows.slideX[i] = ent->unk_0E - gCupSelect.rows.slideTimer[i] * ent->unk_0E / sSlideInFrames;
                    } else {
                        gCupSelect.rows.slideX[i] = 0;
                        if (gCupSelect.rows.fadeTimer[i] < sFadeFrames) {
                            gCupSelect.rows.fadeTimer[i]++;
                        }
                        if (gCupSelect.rows.fadeTimer[i] < sFadeFrames) {
                            gCupSelect.rows.alpha[i] = gCupSelect.rows.fadeTimer[i] * 255 / sFadeFrames;
                        } else {
                            gCupSelect.rows.alpha[i] = 255;
                        }
                    }
                }
            }
            done = 1;
            for (i = 0; i < 4; i++) {
                if (gCupSelect.rows.alpha[i] < 255) {
                    done = 0;
                }
            }
            if (done) {
                gCupSelect.transition.state = 2;
            }
            break;
        case 3:
            done = 1;
            for (i = 0, ent = (unk_D_82305A74 *)D_82305A74, ent2 = &D_82305A74[1]; i < 4; i += 2, ent += 2, ent2 += 2) {
                if (gCupSelect.rows.slideTimer[i] < sSlideOutFrames) {
                    gCupSelect.rows.slideTimer[i]++;
                }
                if (gCupSelect.rows.slideTimer[i] < sSlideOutFrames) {
                    done = 0;
                    gCupSelect.rows.slideX[i] = gCupSelect.rows.slideTimer[i] * ent->unk_0E / sSlideOutFrames;
                } else {
                    gCupSelect.rows.slideX[i] = ent->unk_0E;
                }
                if (gCupSelect.rows.slideTimer[i + 1] < sSlideOutFrames) {
                    gCupSelect.rows.slideTimer[i + 1]++;
                }
                if (gCupSelect.rows.slideTimer[i + 1] < sSlideOutFrames) {
                    done = 0;
                    gCupSelect.rows.slideX[i + 1] = gCupSelect.rows.slideTimer[i + 1] * ent2->unk_0E / sSlideOutFrames;
                } else {
                    gCupSelect.rows.slideX[i + 1] = ent2->unk_0E;
                }
            }
            if (done) {
                gCupSelect.transition.state = 0;
            }
            break;
    }
}


void func_82300F00(void) { gCupSelect.windowState = 0; gCupSelect.windowCounter = 0; gCupSelect.windowOpen = 0.0f; }

void func_82300F1C(void) {
    gCupSelect.windowState = 1;
    gCupSelect.windowCounter = 0;
}

void func_82300F34(void) {
    gCupSelect.windowState = 3;
    gCupSelect.windowCounter = 0;
}

s32 func_82300F4C(void) {
    s32 result = 0;
    if (gCupSelect.windowState == 0) result = 1;
    return result;
}

/* mkdraft:func_82300F6C begin */

void func_82300F6C(void) {
    s16 *counter;
    s16 *state;
    f32 *progress;
    s32 limit;

    state = &gCupSelect.windowState;
    counter = &gCupSelect.windowCounter;
    progress = &gCupSelect.windowOpen;
    switch (*state) {
    case 1:
        limit = D_82305B94;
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
        limit = D_82305B98;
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
/* mkdraft:func_82300F6C end */

void func_82301088(void) {
    _bzero(&D_82305D88, 224);
}

void *func_823010B0(void) {
    s32 i;
    void *result = NULL;

    for (i = 0; i < 16; i++) {
        if (*(u16 *)((u8 *)&D_82305D88 + i * 14 + 2) == 0) {
            result = (u8 *)&D_82305D88 + i * 14;
            break;
        }
    }
    return result;
}

void *func_823010B0();

void *func_823010EC(s32 arg0, s32 arg1, s16 arg2) {
    void *temp_v0;

    temp_v0 = func_823010B0();
    if (temp_v0 != NULL) {
        (*(s16 *)((u8 *)(temp_v0) + (2))) = 1;
        (*(s16 *)((u8 *)(temp_v0) + (4))) = (s16) arg0;
        (*(s16 *)((u8 *)(temp_v0) + (6))) = (s16) arg1;
        (*(s16 *)((u8 *)(temp_v0) + (0xA))) = arg2;
    }
    return temp_v0;
}

/* mkdraft:func_82301140 begin */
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

void func_82301140(s32 arg0, s32 arg1, s16 arg2) {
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
/* mkdraft:func_82301140 end */

extern Gfx *D_800D0510;
// PORT: D_80094E78 is declared in a header
extern f32 D_80088E50[];
// PORT: func_8004C990 is declared in port_types.h
extern s32 func_8004D1FC(u8 *);
extern s32 MathUtil_Random16(void);


// Walks the 16 twinkle entries of 0x0E bytes at D_82305D88 (texture file 147 entry 0, the six-pointed star glint).
// The termination test stays at the bottom in `if (++entry == ...) break;` form
// instead of a do-while condition: written as the for-init, the entry address joins
// uopt's loop-invariant hoist group, so the preheader at 0x823012E8 emits `lui %hi`
// for D_82305D88, D_80088E50 and D_82305E68 in that order and the three matching
// `addiu %lo` in reverse. A do-while that assigns `entry` in a plain preheader
// statement puts the D_82305D88 `addiu` first and leaves three words wrong.


void func_8230125C(void) {
    unk_D_82305D88_entry *entry;
    u16 *fl;

    gSPDisplayList(D_800D0510++, D_80094E78);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0, 0xFF);
    func_8004D1FC((u8 *)func_8004C990(147, 0));
    // Address of the per-frame "disable" flag word. Reached through this pointer so
    // uopt rematerializes it as `lui %hi` plus a folded `lhu %lo` at each of the three
    // reads; reading gCupSelect.flags directly hoists the address into a ninth saved
    // register and the frame grows from 0x40 to 0x48.
    fl = &gCupSelect.flags;
    for (entry = (unk_D_82305D88_entry *)&D_82305D88;;) {
        if (entry->unk_00 != 0) {
            switch (entry->state) {
                case 1:
                    entry->size = (s32)(D_80088E50[(u16)entry->phase >> 4] * 16.0f) + 0x10;
                    func_82301140(entry->x, entry->y, entry->size);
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
        // PORT: the 16 entries end at the next .bss object (D_82305E68 on the N64), now C-owned elsewhere
        if (++entry == (unk_D_82305D88_entry *)&D_82305D88 + 16) {
            break;
        }
    }
}

s32 func_82301428(void) {
    return gCupSelect.cursorLevel;
}

// Cup logo images ('BABY', 'NINT', 'CHLG'): shown while gCupSelect.flags bit 1 is set.
s32 func_82301434(s32 arg0, UiNode *arg1) {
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

s32 func_82301494(s32 value) {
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
// PORT: D_80094E38 is declared in a header
s32 func_823014EC(s32 arg0, UiNode *arg1) {
    s32 slot;
    s32 index;
    F19RowBar *entry;

    index = (s32)(intptr_t)arg1->userData;
    entry = &D_82305B04[index];
    slot = func_82301494(index);
    if ((arg0 != 0) && (arg0 == 1)) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        func_82302B8C(arg1->x + gCupSelect.rows.slideX[slot], arg1->y, arg1->width, arg1->height, &entry->color,
                      entry->flip);
    }
    return 0;
}

// Rules buttons ('RTRG', 'RULE'): shown once the window is open and gCupSelect.flags bit 0 is set.
s32 func_823015B0(s32 arg0, UiNode *arg1) {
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

// The highlighted cup's description text ('slif'): text 0x2E entry D_82305A74[cursorCup].descEntry.
s32 func_82301638(s32 arg0, UiNode *arg1) {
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
        UI_TEXT(arg1)->entry = D_82305A74[index].descEntry;
        break;
    default:
        break;
    }
    return 0;
}

extern unk_D_82305EB0 D_823068F0[];
extern unk_D_82305EB0 D_82306900[];
// A cup's name text ('nam0'..'nam3'): slides with its row; the highlighted row takes gCupSelect.transition.color.
s32 func_823016B4(s32 arg0, UiNode *arg1) {
    s32 slot;
    s32 index;
    UiTextNode *text = UI_TEXT(arg1);

    index = (s32)(intptr_t)arg1->userData;
    slot = func_82301494(index);
    switch (arg0) {
        case 0:
            D_82306910[index][0] = arg1->x;
            D_82306910[index][1] = arg1->y;
            gCupSelect.nameArchive[slot] = text->archive;
            gCupSelect.nameEntry[slot] = text->entry;
            memcpy(&D_823068F0[slot], text->color, 4);
            memcpy(&D_82306900[slot], text->color2, 4);
            // PORT: the N64 read the alpha's low byte (offset 0x63 of the big-endian halfword)
            text->color[3] = text->color2[3] = (u8)gCupSelect.rows.alpha[slot];
            break;
        case 1:
            arg1->x = D_82306910[index][0] + gCupSelect.rows.slideX[slot];
            if (slot != gCupSelect.cursorCup) {
                memcpy(text->color, &D_823068F0[slot], 4);
                memcpy(text->color2, &D_82306900[slot], 4);
            } else {
                memcpy(text->color, &gCupSelect.transition.color, 4);
                memcpy(text->color2, &gCupSelect.transition.color, 4);
            }
            text->color[3] = text->color2[3] = (u8)gCupSelect.rows.alpha[slot];
            break;
        default:
            break;
    }
    return 0;
}

extern unk_D_82305EB0 D_82306930[];
extern unk_D_82305EB0 D_82306940[];
// A cup's level range text ('lv_0'..'lv_2'), like func_823016B4.
s32 func_82301814(s32 arg0, UiNode *arg1) {
    s32 slot;
    s32 index;
    UiTextNode *text = UI_TEXT(arg1);

    index = (s32)(intptr_t)arg1->userData;
    slot = func_82301494(index);
    switch (arg0) {
        case 0:
            D_82306950[index][0] = arg1->x;
            D_82306950[index][1] = arg1->y;
            memcpy(&D_82306930[slot], text->color, 4);
            memcpy(&D_82306940[slot], text->color2, 4);
            text->color[3] = text->color2[3] = (u8)gCupSelect.rows.alpha[slot];
            break;
        case 1:
            arg1->x = D_82306950[index][0] + gCupSelect.rows.slideX[slot];
            if (slot != gCupSelect.cursorCup) {
                memcpy(text->color, &D_82306930[slot], 4);
                memcpy(text->color2, &D_82306940[slot], 4);
            } else {
                memcpy(text->color, &gCupSelect.transition.color, 4);
                memcpy(text->color2, &gCupSelect.transition.color, 4);
            }
            text->color[3] = text->color2[3] = (u8)gCupSelect.rows.alpha[slot];
            break;
        default:
            break;
    }
    return 0;
}

// The highlighted cup's picture ('imge'): entry D_82305A74[cursorCup].imageEntry of its archive.
s32 func_82301964(s32 arg0, UiNode *arg1) {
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
        UI_IMAGE(arg1)->entry = D_82305A74[index].imageEntry;
        break;
    default:
        break;
    }
    return 0;
}

// The cursor hand ('te_0'..'te_3'): drawn at the highlighted row, bobbing over a 12-frame cycle.
s32 func_823019F4(s32 arg0, UiNode *arg1) {
    s16 *pos;
    s32 offset;
    s32 index;

    index = (s32)(intptr_t)arg1->userData;
    switch (arg0) {
        case 0:
            UI_IMAGE(arg1)->renderMode = 0x21;
            pos = D_82306970[index];
            pos[0] = arg1->x;
            pos[1] = arg1->y;
            break;
        case 1:
            arg1->status &= 0xFFFD;
            if (func_82300AD4() == 0) {
                break;
            }
            if (index == gCupSelect.cursorCup) {
                arg0 = D_82305B9C;
                arg1->status |= 2;
                if (arg0 < 6) {
                    offset = arg0;
                } else {
                    offset = 12 - arg0;
                }
                if (arg1->flags & 1) {
                    offset = -offset;
                }
                pos = D_82306970[index];
                arg1->x = pos[0] + offset;
                arg1->y = pos[1];
            }
            if (!(gCupSelect.flags & 4) && index == 0) {
                arg0 = (s16)((arg0 + 1) % 12);
                D_82305B9C = arg0;
            }
            break;
        default:
            break;
    }
    return 0;
}


// A cleared-level badge (see unk_func_82301B2C): shown when its bit is set, fading in with its cup's row; its
// twinkle runs once the row has stopped.
s32 func_82301B2C(s32 arg0, UiNode *arg1) {
    s32 one;
    unk_func_82301B2C *sub;
    s16 index;
    s16 bit;
    u16 *flags;
    unk_D_82305A74 *entry;
    UiImageNode *image = UI_IMAGE(arg1);

    sub = (unk_func_82301B2C *)arg1->userData;
    one = 1;
    index = sub->cup;
    bit = sub->bit;
    flags = sub->cleared;
    switch (arg0) {
        case 0:
            image->renderMode = 0x21;
            sub->x = arg1->x;
            sub->y = arg1->y;
            if (*flags & (1 << bit)) {
                entry = &D_82305A74[index];
                sub->twinkle = func_823010EC(sub->x + entry->unk_18, sub->y + entry->unk_1A, entry->unk_1C[bit]);
            } else {
                sub->twinkle = NULL;
            }
            break;
        case 1:
            if (*flags & (1 << bit)) {
                arg1->status |= 2;
                image->primColor[3] = image->envColor[3] = (u8)gCupSelect.rows.alpha[index];
                arg1->x = gCupSelect.rows.slideX[index] + sub->x;
                if (sub->twinkle != NULL) { // PORT: NULL when the bit was clear at attach time
                    if (gCupSelect.rows.alpha[index] == 0xFF && gCupSelect.rows.slideX[index] == 0) {
                        *sub->twinkle = one;
                    } else {
                        *sub->twinkle = 0;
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

/* mkdraft:func_82301C80 begin */
extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header

// The description window's frame ('i_wi'), its height scaled by gCupSelect.windowOpen.
s32 func_82301C80(s32 arg0, UiNode *arg1) {
    s32 height;
    s32 trim;
    float scaled;
    if ((arg0 != 0) && (arg0 == 1)) {
        scaled = (f32)arg1->height * gCupSelect.windowOpen;
        height = (s32)(((f32)arg1->height * gCupSelect.windowOpen) + ((scaled > 0.0f) ? 0.5f : -0.5f));
        trim = (arg1->height - height) / 2;
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        func_82302D2C(arg1->x, arg1->y + trim, arg1->width, height);
    }
    return 0;
}
/* mkdraft:func_82301C80 end */

s32 func_82301D78(s32 arg0, UiNode *arg1) {
    switch (arg0) {
        case 0:
            gCupSelect.windowColor = arg1;
            break;
        case 1:
            break;
        default:
            break;
    }
    return 0;
}

// PORT: func_8004C990 is declared in port_types.h
extern s32 func_8004D1FC(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
void func_82301DA0(s32 x, s32 y, s32 width, s32 height) {
    u8 *tex;
    f32 step;
    f32 pad; // FAKE
    s32 w;
    s32 h;
    f32 scale;

    tex = (u8 *)func_8004C990(44, 0);
    if (tex == NULL) {
        return;
    }
    w = width - 16;
    h = height - 16;
    scale = (f32)w / (f32)(u32)*(u16 *)tex;
    if (scale > 0.0f && w > 0 && h > 0) {
        func_8004D1FC(tex);
        step = 1024.0f / scale;
        // FAKE: the unsigned 16U keeps IDO from reusing w and h across the call.
        GfxRect_DrawTextured(x + 8, y + 8, width - 16U, height - 16U, 0, 0,
                             (s32)(((step > 0.0f) ? 0.5f : -0.5f) + step), 1024, 0);
    }
}

/* mkdraft:func_82301EF0 begin */
extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: D_80094E78 is declared in a header


// The description window's fill ('s_wi'), tinted with the colors of node 'wi_c'.
s32 func_82301EF0(s32 arg0, UiNode *arg1) {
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
        if (gCupSelect.windowColor != NULL) {
            // the N64 read the node's words at 0x28 (environment) and 0x2C (primitive)
            color = UI_TEXT(gCupSelect.windowColor);
            gDPSetEnvColor(D_800D0510++, color->color[0], color->color[1], color->color[2], color->color[3]);
            gDPSetPrimColor(D_800D0510++, 0, 0, color->color2[0], color->color2[1], color->color2[2], 0xFF);
        }
        func_82301DA0(arg1->x, arg1->y + trim, arg1->width, height);
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        func_82302D2C(arg1->x, arg1->y + trim, arg1->width, height);
    }
    return 0;
}
/* mkdraft:func_82301EF0 end */

void func_823020EC(CupSelectState *arg0) {
    s32 i;
    s32 j;
    u8 flags;

    for (i = 0; i < 4; i++) {
        flags = 0;
        switch (i) {
            case 0:
                flags = D_82305D70.unk_06;
                break;
            case 1:
                flags = D_82305D70.unk_07;
                break;
            case 2:
                flags = D_82305D70.unk_09;
                break;
            case 3:
                flags = D_82305D70.unk_08;
                break;
        }
        arg0->levelCount[i] = 1;
        for (j = 0; j < 4; j++) {
            if (flags & (1 << j)) {
                arg0->levelCount[i] = j + 2;
                if (D_82305A74[i].levelMax < arg0->levelCount[i]) {
                    arg0->levelCount[i] = D_82305A74[i].levelMax;
                }
            }
        }
    }
}

void func_82302258(CupSelectState *arg0) {
    s32 i;
    u8 value;

    for (i = 0; i < 4; i++) {
        value = 0;
        switch (i) {
            case 0:
                value = D_82305D70.unk_06;
                break;
            case 1:
                value = D_82305D70.unk_07;
                break;
            case 2:
                value = D_82305D70.unk_09;
                break;
            case 3:
                value = D_82305D70.unk_08;
                break;
        }
        arg0->clearedLevels[i] = value;
    }
}

extern s32 func_8004C8C0(u16);
extern void *func_8004DC6C(s32);
extern void func_8004DCFC(u8 *, s32 *);
extern void *func_8005049C(void *, s32);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern s32 func_8004C4B0(s32);
// PORT: func_8004C874 is declared in port_types.h
extern void *process_geo_layout(void *, void *);
extern void ModelRenderer_InitDisplayRoots(void);
extern void func_817000A4(void);
extern s32 func_81700974(s32, s32, s32, s32, const char *, u8 *, u8 *, s32); // PORT: as defined in fragment18 (arg4 is the text)
extern void func_81700C70(s32);

extern Color_RGB8 D_82305BA0;
extern Color_RGB8 D_82305BA4;

void func_82302320(s32 arg0, s32 arg1) {
    CupSelectState *setup = &gCupSelect;
    s32 i;
    void *node;
    s32 fl;
    Color_RGB8 px = D_82305BA0;
    Color_RGB8 py = D_82305BA4;
    s32 one;
    F19TransitionHeader *hdr = &gCupSelect.transition;
    F19TransitionRows *rows = &gCupSelect.rows;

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
    setup->chosenCup = -one;
    setup->cursorLevel = 0;
    gCupSelect.chosenLevel = -one;
    setup->rules = NULL;
    UiColor_Set(hdr->color.rgba, 0xFFFF00FF);
    setup->cupImage = NULL;
    hdr->state = 0;
    hdr->rowsStarted = -one;
    // FAKE: the never-taken loop below is fully unrolled, and uopt does not refold its leftover
    // `fl | 0`, so `fl |= 3` stays retail's `or a0,zero,zero; ori a0,a0,3` instead of `li 3`.
    fl = 0;
    rows->frame = 0;
    for (arg0 = 0; arg0 < 4; arg0++) {
        if (arg0 == 4) {
            fl = fl | arg0 * 0;
        }
    }
    fl |= 3;
    gCupSelect.flags = fl;
    for (i = 0; i < 4; i++) {
        rows->slideX[i] = D_82305A74[i].unk_0E;
        rows->slideTimer[i] = -one;
        rows->alpha[i] = 0;
        rows->fadeTimer[i] = 0;
    }
    func_82301088();
    setup->uiScript = func_8004DC6C(0x72);
    if (setup->uiScript != NULL) {
        func_8004DCFC((u8 *)setup->uiScript, 0);
    }
    func_8004C8C0(0x49);
    func_8004C8C0(0x4D);
    func_8004C8C0(0x4B);
    func_8004C8C0(0x2C);
    func_8004C8C0(0x93);
    func_8004C4B0(0x2E);
    node = MainPool_AllocState(main_pool_get_available(), 0);
    setup->uiTree = func_8004EB58(node, setup->uiScript);
    setup->geoRoot = process_geo_layout(node, D_82305B34);
    MainPool_FinalizeAllocation(node);
    func_8004E308(func_8005049C(setup->uiTree, 0x42414259), func_82301434, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x4E494E54), func_82301434, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x43484C47), func_82301434, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x52545247), func_823015B0, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x52554C45), func_823015B0, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x625F7031), func_823014EC, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x625F7032), func_823014EC, (void *)1);
    func_8004E308(func_8005049C(setup->uiTree, 0x6E5F7031), func_823014EC, (void *)2);
    func_8004E308(func_8005049C(setup->uiTree, 0x6E5F7032), func_823014EC, (void *)3);
    func_8004E308(func_8005049C(setup->uiTree, 0x755F7031), func_823014EC, (void *)4);
    func_8004E308(func_8005049C(setup->uiTree, 0x755F7032), func_823014EC, (void *)5);
    func_8004E308(func_8005049C(setup->uiTree, 0x635F7031), func_823014EC, (void *)6);
    func_8004E308(func_8005049C(setup->uiTree, 0x696D6765), func_82301964, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x695F7769), func_82301C80, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x77695F63), func_82301D78, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x735F7769), func_82301EF0, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x736C6966), func_82301638, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x6E616D30), func_823016B4, 0);
    func_8004E308(func_8005049C(setup->uiTree, 0x6C765F30), func_82301814, (void *)1);
    func_8004E308(func_8005049C(setup->uiTree, 0x6E616D31), func_823016B4, (void *)2);
    func_8004E308(func_8005049C(setup->uiTree, 0x6C765F31), func_82301814, (void *)3);
    func_8004E308(func_8005049C(setup->uiTree, 0x6E616D32), func_823016B4, (void *)4);
    func_8004E308(func_8005049C(setup->uiTree, 0x6C765F32), func_82301814, (void *)5);
    func_8004E308(func_8005049C(setup->uiTree, 0x6E616D33), func_823016B4, (void *)6);
    for (i = 0; i < 4; i++) {
        func_8004E308(func_8005049C(setup->uiTree, 0x74655F30 + i), func_823019F4, (void *)(intptr_t)i);
    }
    func_823020EC(setup);
    func_82302258(setup);
    sBadgeLittle.cup = 0;
    sBadgeLittle.bit = 0;
    sBadgeLittle.cleared = &setup->clearedLevels[0];
    func_8004E308(func_8005049C(setup->uiTree, 0x625F6370), func_82301B2C, &sBadgeLittle);
    for (i = 0; i < 4; i++) {
        sBadgePoke[i].cup = 1;
        sBadgePoke[i].bit = i;
        sBadgePoke[i].cleared = &setup->clearedLevels[1];
        func_8004E308(func_8005049C(setup->uiTree, 0x6E695F30 + i), func_82301B2C, &sBadgePoke[i]);
    }
    sBadgePrime.cup = 2;
    sBadgePrime.bit = 0;
    sBadgePrime.cleared = &setup->clearedLevels[2];
    func_8004E308(func_8005049C(setup->uiTree, 0x755F6370), func_82301B2C, &sBadgePrime);
    for (i = 0; i != 4; i++) {
        sBadgeChallenge[i].cup = 3;
        sBadgeChallenge[i].bit = i;
        sBadgeChallenge[i].cleared = &setup->clearedLevels[3];
        func_8004E308(func_8005049C(setup->uiTree, 0x63685F30 + i), func_82301B2C, &sBadgeChallenge[i]);
    }
    ModelRenderer_InitDisplayRoots();
    func_823053A8();
    func_8230009C();
    func_817000A4();
    node = func_8005049C(setup->uiTree, 0x62617230);
    func_81700974(0, 0, ((UiNode *)node)->y, 0x10, func_8004C874(0x2E, 0xD), &px, &py, *(s16 *)D_82305A70);
    node = func_8005049C(setup->uiTree, 0x62617231);
    func_81700974(2, 0, ((UiNode *)node)->y, 8, 0, &px, &py, 0);
    if (arg1 == 0) {
        func_81700C70(0);
    }
    func_82300F00();
}

extern void func_800498C4(void);
extern void func_800496A4(s32, s32);
extern void func_8004972C(s32, s32, s32, s32);
extern void func_800499EC(void);
void func_82302B44(void) {
    func_800498C4();
    func_800496A4(8, 0);
    func_8004972C(0, 0xFF, 0xFF, 0xFF);
    func_800499EC();
}

extern Gfx *D_800D0510;
// PORT: func_8004C990 is declared in port_types.h
extern s32 func_8004D1FC(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
void func_82302B8C(s32 x, s32 y, s32 width, s32 height, Color_RGB8 *color, s32 flip) {
    u8 *tex;
    f32 scale;
    s32 s;
    f32 step;

    tex = (u8 *)func_8004C990(77, 0);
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
            func_8004D1FC(tex);
            step = 1024.0f / scale;
            GfxRect_DrawTextured(x, y, width, height, s, 0, (s32)(((step > 0.0f) ? 0.5f : -0.5f) + step), 1024, 0);
        }
    }
}

// PORT: func_8004C990 is declared in port_types.h
extern s32 func_8004D1FC(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);

// Close to func_8260B8CC (fragment20); draws resource 75 instead of 81, returns early when
// func_8004C990 finds no resource or height is not positive, and passes the resource to
// func_8004D1FC before drawing. Same body as func_82100214 (fragment25).
void func_82302D2C(s32 x, s32 y, s32 width, s32 height) {
    void *resource; // PORT: a pointer (was 32-bit)
    s32 tile_width;
    s32 tile_height;

    resource = func_8004C990(75, 0);
    if (resource != 0 && height > 0) {
        tile_width = ((u16 *)resource)[0] / 4;
        tile_height = ((u16 *)resource)[1];
        func_8004D1FC((u8 *)resource);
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

extern void func_80008648();
extern void BgStage_DrawFrame();
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void func_800503A4(u8 *arg0);// PORT: as defined in game/src/4F800.c
extern void func_81700908();
s32 func_823008CC(s32);
extern void func_8230125C();

void func_82303038(void) {
    BgStage_DrawFrame();
    if (func_823008CC(0) == 0) {
        func_800503A4((u8 *)gCupSelect.uiTree);
        func_81700908();
        func_82302B44();
        func_8230125C();
        Geo_RenderRootNode(gCupSelect.geoRoot);
    }
    func_823008CC(1);
    func_80008648();
}

s32 func_823030A4(void) {
    return func_823000E8();
}

extern void func_800226C0(s32 arg0);
extern s32 func_8006A600(s32 arg0, s32 arg1, s32 arg2);
/* PORT: func_800718B8 is declared in port_types.h */ // PORT: returns the rules record
extern void *D_80087200;

// Movement-table walk for one entry of D_82305A74 (0x24 bytes per entry). The four
// direction bits of the button word at D_80087200+8 select one neighbour index each
// (0x10/0x12/0x14/0x16, negative = not a legal move); the walked index is compared
// against the function-entry value to decide whether the menu position moved.
// The index and the button-word base are read through pointer locals so they stay in
// registers across the four checks instead of being reloaded at each use.


s32 func_823030C4(void) {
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
    unk_D_82305A74 *entry;

    result = 0;
    start_index = *index_ptr;
    if (func_82300AD4() == 0) {
        return 0;
    }
    if (func_82305A4C() == 0) {
        return 0;
    }
    buttons = *(u16 *)((u8 *)(*pool_ptr) + 8);
    if (buttons & 0x800) {
        entry = &D_82305A74[*index_ptr];
        next_a = entry->next[0];
        if (next_a >= 0) {
            (*index_ptr) = next_a;
            buttons = *(u16 *)((u8 *)(*pool_ptr) + 8);
        }
    }
    if (buttons & 0x400) {
        entry = &D_82305A74[*index_ptr];
        next_b = entry->next[1];
        if (next_b >= 0) {
            (*index_ptr) = next_b;
            buttons = *(u16 *)((u8 *)(*pool_ptr) + 8);
        }
    }
    if (buttons & 0x200) {
        entry = &D_82305A74[*index_ptr];
        next_c = entry->next[2];
        if (next_c >= 0) {
            (*index_ptr) = next_c;
            buttons = *(u16 *)((u8 *)(*pool_ptr) + 8);
        }
    }
    if (buttons & 0x100) {
        entry = &D_82305A74[*index_ptr];
        next_d = entry->next[3];
        if (next_d >= 0) {
            (*index_ptr) = next_d;
        }
    }
    if (start_index != (*index_ptr)) {
        func_800226C0(1);
    }
    {
        entry = &D_82305A74[*index_ptr];
        buttons_final = *(u16 *)((u8 *)(*pool_ptr) + 8);
        if (buttons_final & 0x8000) {
            result = 1;
            gCupSelect.chosenCup = (*index_ptr);
            func_800226C0(0x8C);
        } else if (buttons_final & 0x4000) {
            result = 1;
            gCupSelect.chosenCup = -1;
            func_800226C0(3);
        } else if (buttons_final & 0x10) {
            call_result = func_8006A600(entry->cupId, 1, (s32) * (s16 *)D_82305A70);
            result = 1;
            gCupSelect.chosenCup = -2;
            gCupSelect.rules = func_800718B8(call_result);
            func_800226C0(0xD2);
        }
    }
    return result;
}

/* mkdraft:func_82303308 begin */
extern void *D_80087200;
s32 func_82305A28();
extern void func_800226C0(s32 arg0);

// Controller-driven counter: gCupSelect.cursorLevel is stepped down/up by the 0x200/0x100
// flags at D_80087200+0x8 and clamped to [0, ceiling], ceiling = levelCount[chosenCup]. When the counter differs from the value saved at entry,
// func_800226C0(1) is called. The 0x8000/0x4000 flags latch gCupSelect.chosenLevel from the
// counter (or -1) and return 1; otherwise the function returns 0.

s32 func_82303308(void)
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
    s16 *counterPtr = &gCupSelect.cursorLevel;

    result = 0;
    ceiling = gCupSelect.levelCount[gCupSelect.chosenCup];
    previous = gCupSelect.cursorLevel;
    if (func_82300F4C() == 0)
    {
        return 0;
    }
    if (func_82305A28() == 0)
    {
        return 0;
    }
    // PORT: Seeded Challenge Cup enhancement. Z opens the seed window, which then takes the buttons.
    // (ControllerState buttonsPressed at 8, buttonsRepeat at 0xC)
    if (Port_Enh_SeedCupDivisionInput(gCupSelect.chosenCup == F19_CUP_CHALLENGE, *(u16 *) ((u8 *) D_80087200 + 8),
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
        func_800226C0(1);
    }
    buttons = *((u16 *) (((u8 *) D_80087200) + 8));
    if (buttons & 0x8000)
    {
        result = 1;
        selected = *counterPtr;
        gCupSelect.chosenLevel = selected;
        func_800226C0(0x8D);
        Port_Enh_SeedCupDivisionChosen(gCupSelect.chosenCup == F19_CUP_CHALLENGE); // PORT: Seeded Challenge Cup
    }
    else if (buttons & 0x4000)
    {
        result = 1;
        gCupSelect.chosenLevel = -1;
        func_800226C0(3);
    }
    return result;
}
/* mkdraft:func_82303308 end */

s32 func_82303488(void) { s32 result = 0; s16 *counter = &gCupSelect.frameCount; if (func_82300AB4()) result = 1; if (func_82300F4C()) result |= 2; if (result == 3) { if (++counter[0] < 2) result = 0; } else result = 0; return result; }

extern void StageLoader_WaitForRetrace(void);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: func_8004D690 is declared in port_types.h
extern void func_80008624(void);
extern void func_82300020(s32);
extern s32 func_80001FF0(void);
extern void func_800225C4(s32);

s32 func_82303508(void) {
    s32 result;
    s32 ready;
    unk_D_82305A74 *entry;
    s16 *counter;

    result = 0;
    entry = &D_82305A74[gCupSelect.chosenCup];
    counter = &gCupSelect.frameCount;
    ready = func_82305A4C();
    if (ready == 0) {
        return 0;
    }
    if (gCupSelect.cupImage == NULL) {
        if (++counter[0] >= 2) {
            StageLoader_WaitForRetrace();
            main_pool_pop_state(0x63776C70);
            gCupSelect.cupImage = func_8004D690(entry->background);
            main_pool_push_state(0x63776C70);
            func_80008624();
            func_82300020(0);
            counter[0] = 0;
        }
    } else if (func_823000F8() != 0) {
        if (++counter[0] >= 2) {
            result = 1;
            func_800225C4(func_80001FF0());
        }
    }
    return result;
}

s32 func_8230362C(s32 arg0, s32 arg1) {
    s32 result;
    CupSelectState *timer = &gCupSelect;
    unk_D_82305A74 *entry;
    result = arg0;
    switch (arg0) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            result = 2;
            if (arg1 != 0) {
                func_81700C0C(0);
            }
            func_8230099C();
            func_82300F1C();
        }
        break;
    case 1:
        if (func_823030A4() != 0) {
            result = 2;
            if (arg1 != 0) {
                func_81700C0C(0);
            }
            func_8230099C();
            func_82300F1C();
            D_82305A70[2] = 0;
        }
        break;
    case 2:
        if (func_823030C4() != 0) {
            timer->cursorLevel = 0;
            timer->chosenLevel = -1;
            if (timer->chosenCup >= 0) {
                entry = &D_82305A74[timer->chosenCup];
                if (entry->levelMax >= 2) {
                    timer->cursorLevel = timer->levelCount[timer->chosenCup] - 1;
                    func_81700B8C(2, (const char *)func_8004C874(timer->nameArchive[timer->chosenCup], timer->nameEntry[timer->chosenCup]));
                    func_81700C0C(2);
                    result = 3;
                    func_82305988(entry->cupId, timer->levelCount[timer->chosenCup]);
                    func_823059D4();
                    func_82300A78();
                    timer->flags &= 0xFFFE;
                    func_82300F34();
                } else if (entry->needsEntry == 0) {
                    result = 5;
                    timer->cupImage = NULL;
                    timer->flags |= 4;
                    timer->frameCount = 0;
                } else {
                    result = 6;
                    timer->frameCount = 0;
                    func_80035424(15);
                }
            } else if (timer->chosenCup == -2) {
                result = 4;
                timer->frameCount = 0;
                func_82300A78();
                func_82300F34();
            } else {
                result = 7;
                StageContext_SetClearColor(1);
                StageFade_StartFromTransparent(5);
                func_80035424(15);
            }
        }
        break;
    case 4:
        if (func_82303488() != 0) {
            result = 8;
        }
        break;
    case 3:
        if (func_82303308() != 0) {
            if (timer->chosenLevel >= 0) {
                unk_D_82305A74 *entry;
                entry = &D_82305A74[timer->chosenCup];
                if (entry->needsEntry == 0) {
                    result = 5;
                    timer->cupImage = NULL;
                    timer->flags |= 4;
                    timer->frameCount = 0;
                } else {
                    result = 6;
                    timer->frameCount = 0;
                    func_80035424(15);
                }
                func_82305A0C();
            } else {
                result = 2;
                func_81700D44(2);
                func_823059F0();
                func_8230099C();
                timer->flags |= 1;
                func_82300F1C();
            }
        }
        break;
    case 5:
        if (func_82303508() != 0) {
            result = 8;
        }
        break;
    case 6:
        if (++timer->frameCount >= 20) {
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
s32 func_82303A04(s32 arg0, s32 arg1) {
    s32 result;
    s32 state;
    unk_D_82305A74 *entry;

    result = 0;
    state = 0;
    if (D_82305A70[2] != 0) {
        state = 1;
    }
    func_8004C09C(263);
    gCupSelect.wipeImage = func_8004D690(12);
    func_82302320(arg0, arg1);
    main_pool_push_state(0x63776C70);
    entry = &D_82305A74[gCupSelect.cursorCup];
    gCupSelect.cupImage = func_8004D690(entry->background);
    func_80008624();
    if (StageContext_GetFadeMode() != 0) {
        func_800086A4(2);
        StageFade_StartFromOpaque(5);
    }
    do {
        func_80064D28();
        func_82300368();
        func_8170024C();
        func_82300AF8();
        func_82300F6C();
        func_82305914();
        func_82303038();
        state = func_8230362C(state, arg1);
    } while (state != 8);
    if (gCupSelect.chosenCup == -2) {
        result = 2;
    }
    StageLoader_WaitForRetrace();
    main_pool_pop_state(0x63776C70);
    return result;
}

s32 func_82303B5C(void) {
    s16 *p = &gCupSelect.chosenCup;
    s32 var_v1 = 0;
    s32 var_a0 = 0;
    if (*p >= 0) var_v1 = *p + 1;
    if (gCupSelect.chosenLevel >= 0) var_a0 = gCupSelect.chosenLevel + 1;
    return (var_a0 << 16) | var_v1;
}

/* mkdraft:func_82303B94 begin */
extern u8 *Asset_LoadToSegment(s32, u8 *, u8 *, s32);
// PORT: Fragment_LoadAndCall is declared in port_types.h
extern u8 *func_80047588(s32 flags, s32 side);// PORT: as defined in game/src/47580.c
extern void func_80047610(void);
extern void func_8004C398(void);
extern void func_80055948(s32);
extern void func_80008624(void);
extern void StageLoader_WaitForRetrace(void);
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern s32 func_82303A04(s32, s32);
extern u8 D_1000000;
extern u8 D_446E30;
extern u8 D_447D00;
// PORT: D_82C00000 is declared in a header
extern u8 fragment83_ROM_START;
extern u8 fragment84_ROM_START;

// Fragment entry. Returns func_82303B5C's (chosenLevel + 1) << 16 | (chosenCup + 1), 0 after B. PORT: retail is void
// and returns func_82303B5C's result left in v0; func_800669C4 uses it.
s32 func_82303B94(s32 arg0, s8 *arg1) {
    struct BattleRules **D_82305EA8_ptr = &gCupSelect.rules;
    s32 var_a1;
    u32 var_s0;
    s32 var_s2;
    s32 var_s3;

    var_s2 = arg0;
    var_s0 = 1;
    var_s3 = 1;
    D_82305A70 = arg1;
    Port_Enh_SeedCupLeft(); // PORT: Seeded Challenge Cup: the cup list is up again
    main_pool_push_state(0x4350534C);
    func_80047588(0x1C, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, &D_446E30, &D_447D00, 0);
    func_80055948(3);
    var_a1 = 0;
    // FAKE: the redundant else arm keeps the two-arm block uopt folds into beqz/b/li (plain ``if (x) var_a1 = 1;'' gives no branch); 300 without
    if (*(s16 *) D_82305A70 != 0) {
        var_a1 = 1;
    } else {
        var_a1 = 0;
    }
    func_80055EF0(&D_82305D70, var_a1);
    func_80008624();
    do {
        main_pool_push_state(0x6C6F6F70);
        // FAKE: the (s32) dispatch keeps the case constants from being CSE'd with ``var_s0 = 1'' below (uncast switch gives move s0,s4); 200 without
        switch ((s32) var_s0) {
            case 1:
                var_s0 = func_82303A04(var_s2, var_s3);
                var_s3 = 0;
                func_8004C398();
                break;
            case 2:
                var_s0 = 1;
                if ((*D_82305EA8_ptr) != NULL) {
                    Fragment_LoadAndCall(((u32) ((s32) &D_82C00000 & 0x0FF00000) >> 0x14) - 0x10, &fragment83_ROM_START, &fragment84_ROM_START, 0, (uintptr_t)*D_82305EA8_ptr);
                }
                var_s2 = (gCupSelect.cursorCup + 1) & 0xFFFF;
                break;
        }
        main_pool_pop_state(0x6C6F6F70);
    } while (var_s0 != 0);
    StageLoader_WaitForRetrace();
    func_80047610();
    main_pool_pop_state(0x4350534C);
    return func_82303B5C();
}
/* mkdraft:func_82303B94 end */
