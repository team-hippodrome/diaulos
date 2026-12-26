#include "global.h"
#include "44E70.h"
#include "47580.h"
#include "4EE50.h"
#include "audio_cue_dispatch.h"
#include "35D60.h"
#include "38A00.h"
#include "39C70.h"
#include "3A00.h"
#include "3D630.h"
#include "3FBE0.h"
#include "40600.h"
#include "3280.h"
#include "4F800.h"
#include "4CC20.h"
#include "7A50.h"
#include "fragment17.h"
#include "port_endian.h" // PORT
#include "229E0.h" // PORT: S1_GraphNode
extern void *D_80087200; // PORT: declaration kept from the port branch (merge)


// The constructor enumerates 100 rectangle names for each clipping buffer.

// AreaSelect_InitCursor initializes enabled in six consecutive 28-byte records.
// PORT: sAreaCursorEntries is a view of the loaded image (fragment17.h)
// Loader-cleared transition record at 0x822106B0 (a .bss static, pinned in
// datamig_bss.ld; +0x20/+0x22 are cleared by AreaSelect_InitCursorModel). The scene's state machine
// value is at +2 (also read as sCursorFsmState); AreaSelect_UpdateCursorBounceRecover sets the 0x14/0x18
// scales and the 0x1E screen position when its zoom finishes.
// PORT: F17TransitionRecord is in fragment17.h; the record is the single owner of sCursorStateAlias..D_822106D7
F17TransitionRecord sCursorState;
// PORT: extern s16 sCursorPosX, sCursorPosY; (now fields of sCursorState, fragment17.h)
extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
// PORT: Vec3f_SetComponentsDuplicate is declared in 229E0.h
extern void UiTree_Draw(UiNode *arg0); // PORT: as defined in src/4F800.c

// Declarations shared with fragment17_1162A0.c (one object before the split).
// PORT: Gfx_AllocDisplayList is declared in port_types.h
extern Gfx *Gfx_AllocDisplayList(s32);

extern u8 StageContext_GetFadeMode(void); // PORT: as defined in src/8470.c
extern u8 StageContext_GetFadeMode(void); // PORT: as defined in src/8470.c
extern s32 StageFade_StartFromTransparent(s32 duration); // PORT: as defined in src/8470.c
// PORT: GfxImage_Allocate is declared in port_types.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: ResourceManager_LoadImage is declared in port_types.h
extern UiNode *UiTree_FindNode(UiNode *arg0, s32 arg1); // PORT: as defined in src/4F800.c
extern s32 Save_SuspendHeaderIsValid(u16 *arg0);// PORT: as defined in game/src/517E0.c
extern s32 Save_IsRivalBeaten(s32);
extern s32 AreaSelect_OptionTextColorCb(s32, void *);
extern s32 AreaSelect_MessageWindowSlideCb(s32, void *);
// PORT: main_pool_get_available is declared in main_pool.h
extern u8 func_800060E8(void);
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: Text_GetString is declared in port_types.h

extern void BgStage_DrawFrame();
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void StageContext_SetClearColor(u16);
extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
extern s32 BgStage_AdvanceFrame(void); // PORT: as defined in src/8470.c
extern void Audio_FadeOutMusic(s32);
extern void Audio_FadeOutAllForStage(s32);
// PORT: GeoNode_SetCallback is declared in 229E0.h
extern void GeoRender_ApplyMaterialState(void);
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
extern void Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
extern void Gfx_DrawScreenBackground(u8 *arg0);
extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...); // PORT: as defined in src/47580.c
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...); // PORT: as defined in src/47580.c
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_SetPrimColor(s32, s32, s32, s32);
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);
extern s32 ResourceManager_LoadTextureFile(u16 arg0); // PORT: as defined in src/4CC20.c
extern void UiImageNode_SetAnimationCursor(UiImageNode *arg0, u8 *arg1); // PORT: as defined in src/4F800.c
extern void UiImageNode_PlayAnimation(UiImageNode *arg0, void *arg1); // PORT: as defined in src/4F800.c
extern void Save_GetOptions(u8 *);
extern void func_81600F0C(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4); // PORT: as defined in src/fragments/menu_widget_library/fragment11_D7BC0.c
extern void AreaSelect_InitFadeState(void);
extern void AreaSelect_StartConfirmBurst(s32, s32, u8 *, u8 *);
extern void AreaSelect_DrawLandingEffects();
extern void AreaSelect_InitSuspendPrompt(void *arg0); // PORT: as defined in src/fragments/area_select/fragment17_11B210.c
extern void AreaSelect_DrawSuspendPrompt();
/* Initializes the Ditto cursor shadow (idx 0, bank 0xC6:0) and sprite (idx 1, bank 0xC5:0) models and sets up sCursorState (starts at y = -32 waiting to drop if fresh entry, else idle at initial area). */
s32 AreaSelect_InitCursorModel(void *arg0) {
    F17TransitionRecord *rec = &sCursorState;
    s32 idx = ((S1_unk_D_86002F58_004_000 *)arg0)->unk_000.unk_14;
    AreaSelectChoiceEntry *e;

    if (idx == 0) {
        rec->transition.unk_02 = 0;
        rec->unk_06 = 0;
        if (rec->unk_00 < 0) {
            rec->transition.state = 0;
            rec->unk_08 = 1;
        } else {
            rec->transition.state = 3;
            rec->unk_08 = rec->unk_00;
        }
        *(s16 *)&rec->unk_0A[0] = -1;
        *(s16 *)&rec->unk_0A[4] = 0;
        *(s16 *)&rec->unk_0A[6] = 0;
        rec->unk_14 = 0.75f;
        rec->unk_18 = 0.75f;
        e = &sAreaCursorEntries[rec->unk_08];
        if ((s32)Port_ReadBE32(&e->flipCursor) /* PORT: big-endian record */ != 0) {
            rec->unk_06 |= 1;
        } else {
            rec->unk_06 &= ~1;
        }
        (&sCursorState.unk_1C)[0] = (s16)Port_ReadBE16(&e->cursorPos.x) /* PORT: big-endian record */;
        if (rec->unk_00 < 0) {
            (&sCursorState.unk_1C)[1] = -0x20;
        } else {
            (&sCursorState.unk_1C)[1] = (s16)Port_ReadBE16(&e->cursorPos.y) /* PORT: big-endian record */;
        }
        rec->unk_20 = 0;
        rec->unk_22 = 0;
    }
    ((AreaSelectCursorModelRecord *)arg0)->unk_16C = ResourceManager_GetTexture( // PORT: arg0 is the record's model (offset 0)
        sCursorTextureIds[idx][0], sCursorTextureIds[idx][1]);
}

// PORT: extern s16 sCursorLerpStart; (now fields of sCursorState, fragment17.h)
// Moves the menu selection (sCursorState.unk_08) in direction arg0 and starts the
// transition when it changes. Writing the record through a local pointer gives retail's
// per-access `lui` (shared for the +2/+4 pair) instead of a hoisted base register.
/* Moves selection in direction 0..3 (U/D/L/R) using sAreaCursorEntries neighbors, starts the 5-frame lerp (state 4), and plays SFX 0x34 or 1. Contains an original bug: case 3 (Right) checks the left neighbor's enabled flag instead of the right neighbor's. */
void AreaSelect_MoveCursorSelection(s32 arg0) {
    s16 prev = sCursorState.unk_08;
    AreaSelectChoiceEntry *cur = &sAreaCursorEntries[sCursorState.unk_08];
    AreaSelectChoiceEntry *nw;
    s16 n;
    F17TransitionRecord *rec = &sCursorState;

    switch (arg0) {
    case 0:
        n = (s16)Port_ReadBE16(&cur->upNeighbor) /* PORT: big-endian record */;
        if (n >= 0 && sAreaCursorEntries[n].enabled != 0) {
            rec->unk_08 = n;
        }
        break;
    case 1:
        n = (s16)Port_ReadBE16(&cur->downNeighbor) /* PORT: big-endian record */;
        if (n >= 0 && sAreaCursorEntries[n].enabled != 0) {
            rec->unk_08 = n;
        }
        break;
    case 2:
        n = (s16)Port_ReadBE16(&cur->leftNeighbor) /* PORT: big-endian record */;
        if (n >= 0 && sAreaCursorEntries[n].enabled != 0) {
            rec->unk_08 = n;
        }
        break;
    case 3:
        n = (s16)Port_ReadBE16(&cur->rightNeighbor) /* PORT: big-endian record */;
        //!bug: checks leftNeighbor instead of rightNeighbor `n`.
        if (n >= 0 && sAreaCursorEntries[(s16)Port_ReadBE16(&cur->leftNeighbor) /* PORT: big-endian record */].enabled != 0) {
            rec->unk_08 = n;
        }
        break;
    }
    if (prev != rec->unk_08) {
        nw = &sAreaCursorEntries[rec->unk_08];
        rec->transition.state = 4;
        rec->transition.unk_02 = 0;
        if ((s32)Port_ReadBE32(&nw->flipCursor) /* PORT: big-endian record */ == 0) {
            rec->unk_06 &= ~1;
        } else {
            rec->unk_06 |= 1;
        }
        *(unk_func_8220AC64_pair *)&sCursorState.unk_24 = *(unk_func_8220AC64_pair *)&sCursorState.unk_1C;
        if ((s32)Port_ReadBE32(&cur->isGate) /* PORT: big-endian record */ != 0 || (s32)Port_ReadBE32(&nw->isGate) /* PORT: big-endian record */ != 0) {
            Audio_PlayCue(0x34);
        } else {
            Audio_PlayCue(1);
        }
    }
}

/* Returns 1.5f - scaleY to compute the volume-preserving squash-and-stretch horizontal scale centered around 0.75f. */
f32 AreaSelect_CalcComplementScale(f32 arg0) {
    return 1.5f - arg0;
}

extern void AreaSelect_SpawnLandingEffect(s32, s32);
/* Cursor state 1: drops the Ditto cursor from y = -32 under gravity (frame^2 * 3.0f) down to the floor, squashing it on impact, spawning the landing ring, and playing SFX 0x36. */
void AreaSelect_UpdateCursorDropIn(void) {
    s32 pad[5]; // FAKE: places the `done` spill at 0x18 in the 0x38 frame
    AreaSelectTransitionState *transition;
    F17TransitionRecord *record;
    s32 done;
    s16 *state;
    f32 frame;
    f32 position;
    f32 limit;
    f32 width;
    f32 scale;

    transition = &sCursorState.transition;
    record = &sCursorState;
    state = (s16 *)&sCursorState;
    state[2]++;
    done = 0;
    frame = state[2];
    scale = frame * sCursorDropAccel;
    width = 35.0f;
    limit = 320.0f + width;
    position = frame * scale + -32.0f;
    scale = limit - width * 0.4f;
    if (position > scale) {
        position = scale;
        done = 1;
    }
    record->unk_1E = (position > 0.0f ? 0.5f : -0.5f) + position;
    // Clamped directly in the record: uopt keeps unk_18 in a register and writes
    // it back in the call's delay slot.
    record->unk_18 = (limit - position) / 35.0f * 0.75f;
    if (record->unk_18 > 0.75f) {
        record->unk_18 = 0.75f;
    }
    record->unk_14 = AreaSelect_CalcComplementScale(record->unk_18);
    record->unk_20 = 0;
    record->unk_22 = 0;
    if (done) {
        transition->state = 2;
        transition->unk_02 = 0;
        AreaSelect_SpawnLandingEffect(record->unk_1C, record->unk_1E);
        Audio_PlayCue(0x36);
    }
}

/* Cursor state 2: holds the squashed landing pose for 2 frames, then springs scaleY back from 0.30 to 0.75 over 5 frames before entering idle (state 3). */
// PORT: extern s16 sCursorTimer, sCursorBobAngle; (now fields of sCursorState, fragment17.h)
void AreaSelect_UpdateCursorBounceRecover(void) {
    AreaSelectTransitionState *transition;
    f32 *scales;
    s32 done;
    s16 *state;
    f32 progress;
    f32 scale;
    f32 width;
    f32 position;
    F17TransitionRecord *record;
    transition = &sCursorState.transition;
    record = &sCursorState;
    scales = ((f32 *)&sCursorState);
    state = (s16 *)&sCursorState;
    state[2]++;
    done = 0;
    if (state[2] >= 2) {
        width = sCursorState.transition.unk_02 - 2;
        progress = width / 5.0f;
        if (progress >= 1.0f) {
            progress = 1.0f;
            done = 1;
        }
        scale = (0.6f * progress + 0.4f) * 0.75f;
        scales[6] = scale;
        scales[5] = AreaSelect_CalcComplementScale(scale);
        width = 35.0f;
        position = 320.0f + width - scales[6] * width;
        ((s16 *)scales)[15] = (position > 0.0f ? 0.5f : -0.5f) + position;
        if (done) {
            transition->state = 3;
            transition->unk_02 = 0;
            (*(s16 *)&sCursorState.unk_0A[4]) = 0;
            scales[5] = 0.75f;
            record->unk_18 = 0.75f;
            record->unk_1E = 320;
        }
    }
}

// PORT: extern s16 sCursorLerpStart; (now fields of sCursorState, fragment17.h)
// Idle animation and input for the transition menu: bobs the record's scale
// (state[6]/unk_14), sways the cursor (unk_1C/1E by unk_20/22) and handles A/B
// and the D-pad.
/* Cursor state 3: bobs and sways the Ditto cursor (+-10 px) while reading P1 input. A opens Battle Now! submenu (area 0, SFX 0xA3) or starts confirm wind-up (areas 1..5); B returns -2; D-pad calls MoveCursorSelection. */
void AreaSelect_UpdateCursorIdle(void) {
    s16 *state;
    f32 r;
    AreaSelectChoiceEntry *entry;
    s16 a;
    u16 btn;
    s32 pad; // FAKE
    s32 sel;
    f32 r2;
    F17TransitionRecord *rec;

    rec = &sCursorState;
    state = (s16 *)&sCursorState;
    entry = &sAreaCursorEntries[state[4]];
    state[7] += 0x1800;
    ((f32 *)state)[6] = (D_80087E50[(u16)state[7] >> 4] * 0.20000005f + 1.0f) * 0.75f;
    r2 = AreaSelect_CalcComplementScale(((f32 *)state)[6]);
    a = *(s16 *)&rec->unk_0A[6] + 0x1000;
    rec->unk_14 = r2;
    r = D_80087E50[(u16)a >> 4] * 10.0f;
    *(s16 *)&rec->unk_0A[6] = a;
    if (!(rec->unk_06 & 1)) {
        r = 0 - r;
    }
    rec->unk_20 = (r > 0.0f ? 0.5f : -0.5f) + r;
    rec->unk_1C = (s16)Port_ReadBE16(&entry->cursorPos.x) /* PORT: BE */ + rec->unk_20;
    r2 = D_80087E50[*(u16 *)&rec->unk_0A[6] >> 4] * 10.0f;
    rec->unk_22 = -(s32)(s16)(s32)((r2 > 0.0f ? 0.5f : -0.5f) + r2);
    rec->unk_1E = (s16)Port_ReadBE16(&entry->cursorPos.y) /* PORT: BE */ + rec->unk_22;
    if (*(s16 *)&rec->unk_0A[0] == -1) {
        do { btn = *(u16 *)((u8 *)D_80087200 + 8); } while (0); // FAKE
        if (btn & 0x8000) {
            sel = 0;
            switch (rec->unk_08) {
                case 0:
                    *(s16 *)&rec->unk_0A[0] = rec->unk_08;
                    Audio_PlayCue(0xA3);
                    break;
                case 1:
                    sel = 1;
                    Audio_PlayCue(0x37);
                    break;
                case 2:
                    sel = 1;
                    Audio_PlayCue(0x38);
                    break;
                default:
                    sel = 1;
                    Audio_PlayCue(0x37);
                    break;
            }
            if (sel) {
                rec->transition.state = 5;
                rec->transition.unk_02 = 0;
                *(Vec2s *)&sCursorState.unk_24 = *(Vec2s *)&rec->unk_1C;
                rec->unk_14 = 0.75f;
                rec->unk_18 = 0.75f;
            }
        } else if (btn & 0x4000) {
            *(s16 *)&rec->unk_0A[0] = -2;
            Audio_PlayCue(3);
        } else if (*(u16 *)((u8 *)D_80087200 + 0xC) & 0x800) {
            AreaSelect_MoveCursorSelection(0);
        } else if (*(u16 *)((u8 *)D_80087200 + 0xC) & 0x400) {
            AreaSelect_MoveCursorSelection(1);
        } else if (*(u16 *)((u8 *)D_80087200 + 0xC) & 0x200) {
            AreaSelect_MoveCursorSelection(2);
        } else if (*(u16 *)((u8 *)D_80087200 + 0xC) & 0x100) {
            AreaSelect_MoveCursorSelection(3);
        }
    }
}

// PORT: extern s16 sCursorSwayAngle, sCursorLerpStart; (now fields of sCursorState, fragment17.h)
// Lerps the transition record's position (unk_1C/1E) from the saved start point
// sCursorLerpStart/D_822106D6 toward the entry's target over five frames. FAKE forms
// reproduce retail's load order: D_822106D6 is read through the record base
// (0x822106B0 + 0x26) so it stays after the unk_1C store.
/* Cursor state 4: linearly interpolates the Ditto cursor from sCursorLerpStart to the newly selected area's anchor over 5 frames, then returns to state 3. */
void AreaSelect_UpdateCursorMove(void) {
    s16 *state = (s16 *)&sCursorState;
    s16 *entry;
    s16 *pt; // FAKE: second name for sCursorState.unk_24
    s32 z = 0; // FAKE: zero index
    F17TransitionRecord *rec = &sCursorState;
    f32 progress;
    f32 v;
    f32 v2;

    entry = (s16 *)&sAreaCursorEntries[state[4]];
    state[2]++;
    pt = &sCursorState.unk_24;
    if (state[2] < 5) {
        progress = sCursorState.transition.unk_02 / 5.0f;
        v = ((s16)Port_ReadBE16(&entry[6]) - ((Vec2s *)&sCursorState.unk_24)->x) * progress + ((Vec2s *)pt)->x;
        (&sCursorState)[z].unk_1C = ((v > 0.0f) ? 0.5f : -0.5f) + v;
        v2 = *(s16 *)((u8 *)rec + 0x26) + ((s16)Port_ReadBE16(&entry[7]) - *(s16 *)((u8 *)rec + 0x26)) * progress;
        (&sCursorState)[z].unk_1E = ((v2 > 0.0f) ? 0.5f : -0.5f) + v2;
    } else {
        rec->transition.state = 3;
        rec->transition.unk_02 = 0;
        (*(s16 *)&sCursorState.unk_0A[6]) = 0;
        rec->unk_1C = (s16)Port_ReadBE16(&entry[6]);
        rec->unk_1E = (s16)Port_ReadBE16(&entry[7]);
    }
}

// Moves the transition record's position (unk_1C/1E) from sCursorLerpStart/D6 toward the
// selected entry's corner over five frames, then snaps it and starts state 6.
/* Cursor state 5: pulls the Ditto cursor back by (+-16, +16) over 5 frames as an anticipation wind-up before diving into the chosen gate or plate. */
void AreaSelect_UpdateCursorConfirmWindUp(void) {
    s16 *state = (s16 *)&sCursorState;
    F17TransitionRecord *rec = &sCursorState;
    AreaSelectChoiceEntry *entry;
    s16 tx;
    f32 progress;
    f32 x;
    f32 y;

    entry = &sAreaCursorEntries[state[4]];
    state[2]++;
    if (((u16 *)state)[3] & 1) {
        tx = (s16)Port_ReadBE16(&entry->cursorPos.x) /* PORT: BE */ - 16;
    } else {
        tx = (s16)Port_ReadBE16(&entry->cursorPos.x) /* PORT: BE */ + 16;
    }
    if (sCursorState.transition.unk_02 < 5) {
        progress = sCursorState.transition.unk_02 / 5.0f;
        x = state[18] + (tx - state[18]) * progress;
        state[14] = (x > 0.0f ? 0.5f : -0.5f) + x;
        y = state[19] + ((s16)Port_ReadBE16(&entry->cursorPos.y) /* PORT: BE */ + 16 - state[19]) * progress;
        state[15] = (y > 0.0f ? 0.5f : -0.5f) + y;
        sCursorState.unk_20 = (s32)((x > 0.0f ? 0.5f : -0.5f) + x) - state[18];
        sCursorState.unk_22 = (s32)((y > 0.0f ? 0.5f : -0.5f) + y) - (s16)Port_ReadBE16(&entry->cursorPos.y) /* PORT: BE */;
    } else {
        rec->transition.state = 6;
        rec->transition.unk_02 = 0;
        rec->unk_1C = tx;
        rec->unk_1E = (s16)Port_ReadBE16(&entry->cursorPos.y) /* PORT: BE */ + 16;
        *(unk_func_8220AC64_pair *)&sCursorState.unk_24 = *(unk_func_8220AC64_pair *)&sCursorState.unk_1C;
    }
}

// Second half of the selection transition: lerps the record position toward the
// selected entry's rect, snaps it into state 7 on the fifth frame, then sets the
// zoom scale (C4/C8) from the remaining distance. The `x < 0` int literal makes
// IDO load a fresh 0.0f as retail does, and the (s32) round casts give retail's
// t-register rotation.
/* Cursor state 6: holds 5 frames, then darts into (x + exitOffset) over 5 frames while shrinking to 10% scale; commits confirmed result and transitions to state 7 (hidden). */
void AreaSelect_UpdateCursorConfirmEnter(void) {
    s16 *state = (s16 *)&sCursorState;
    F17TransitionRecord *rec = &sCursorState;
    s16 *choice;
    f32 progress;
    f32 base;
    f32 target;
    f32 x;
    f32 y;
    f32 scale;
    f32 factor;
    s32 n;

    choice = (s16 *)&sAreaCursorEntries[state[4]];
    state[2]++;
    if (state[2] >= 5) {
        n = sCursorState.transition.unk_02 - 5;
        progress = n / 5.0f;
        target = (s16)Port_ReadBE16(&choice[8]) + (s16)Port_ReadBE16(&choice[6]);
        base = state[18];
        x = (target - base) * progress + base;
        state[14] = (x > 0.0f ? 0.5f : -0.5f) + x;
        y = state[19] + ((s16)Port_ReadBE16(&choice[7]) + (s16)Port_ReadBE16(&choice[9]) - state[19]) * progress;
        state[15] = (y > 0.0f ? 0.5f : -0.5f) + y;
        sCursorState.unk_20 = (s32)((x > 0.0f ? 0.5f : -0.5f) + x) - state[18];
        sCursorState.unk_22 = (s32)((y > 0.0f ? 0.5f : -0.5f) + y) - (s16)Port_ReadBE16(&choice[7]);
        if (n == 5) {
            rec->transition.state = 7;
            rec->transition.unk_02 = 0;
            rec->unk_1C = target;
            rec->unk_1E = (s16)Port_ReadBE16(&choice[9]) + (s16)Port_ReadBE16(&choice[7]);
            (*(s16 *)&sCursorState.unk_0A[0]) = rec->unk_08;
        }
        x = target - sCursorState.unk_1C; // distance left
        if (x < 0) {
            x = -x;
        }
        scale = (x / 40.0f + 0.4f) * 0.75f;
        if (scale > 0.75f) {
            scale = 0.75f;
        }
        rec->unk_14 = scale;
        base = AreaSelect_CalcComplementScale(scale);
        scale = sCursorState.unk_14;
        factor = 1.0f - 0.9f * progress;
        scale *= factor;
        sCursorState.unk_18 = base * factor;
        rec->unk_14 = scale;
    }
}

/* Cursor state 7: zeroes scaleX and scaleY to keep the Ditto cursor hidden during the confirm burst, suspend prompt, and exit fade. */
void AreaSelect_UpdateCursorHidden(void) {
    ((f32 *)&sCursorState)[5] = 0.0f;
    ((f32 *)&sCursorState)[6] = 0.0f;
}

/* Dispatches the Ditto cursor FSM (sCursorState.state, 0..7) to the corresponding state updater each frame. */
s32 AreaSelect_StepCursorState(void) {
    switch (sCursorState.transition.state) {
        case 0:
            break;
        case 1:
            AreaSelect_UpdateCursorDropIn();
            break;
        case 2:
            AreaSelect_UpdateCursorBounceRecover();
            break;
        case 3:
            AreaSelect_UpdateCursorIdle();
            break;
        case 4:
            AreaSelect_UpdateCursorMove();
            break;
        case 5:
            AreaSelect_UpdateCursorConfirmWindUp();
            break;
        case 6:
            AreaSelect_UpdateCursorConfirmEnter();
            break;
        case 7:
            AreaSelect_UpdateCursorHidden();
            break;
    }
}

/* Updates the cursor floor shadow's position (x, swayY + 350) and shrinks its scale proportionally to height above y = 320. */
s32 AreaSelect_UpdateCursorShadowTransform(void *arg0) {
    s32 pad[4]; // FAKE: reserves the 0x38-byte frame, as in sibling AreaSelect_UpdateCursorSpriteTransform.
    f32 fade;
    f32 x;
    f32 y;

    fade = 1.0f - (f32)(320 - sCursorState.unk_1E) / 360.0f;
    if (fade < 0.001f) {
        fade = 0.0f;
    } else if (1.0f < fade) {
        fade = 1.0f;
    }
    x = sCursorState.unk_14 * fade;
    y = sCursorState.unk_18 * fade;
    if (sCursorState.unk_06 & 1) {
        x = 0.0f - x;
    }
    Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)arg0)->unk_024.x, (f32)sCursorState.unk_1C - 320.0f, 240.0f - (f32)(sCursorState.unk_22 + 0x15E), -579.0f);
    Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)arg0)->unk_030.x, x, y, 1.0f);
}

// Sets the vectors at arg0 + 0x24 to the screen point (sCursorPosX, sCursorPosY) relative to the
// 640x480 center at depth -579, and at arg0 + 0x30 to (x, sCursorScaleY, 1), where x is
// sCursorStateAlias[5], negated when bit 0 of the halfword at sCursorStateAlias + 6 is set.
/* Updates the main Ditto cursor geo node's screen-relative position (x - 320, 240 - y, -579) and horizontal-flip scale (+-scaleX, scaleY, 1). */
s32 AreaSelect_UpdateCursorSpriteTransform(void *arg0) {
    s32 pad[4]; // FAKE: reserves the 0x30-byte frame; diff score 58 without it.
    f32 x;

    x = ((f32 *)&sCursorState)[5];
    if (*(u16 *)((u8 *)&sCursorState + 6) & 1) {
        x = 0.0f - x;
    }
    Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)arg0)->unk_024.x, sCursorState.unk_1C - 320.0f, 240.0f - sCursorState.unk_1E, -579.0f);
    Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)arg0)->unk_030.x, x, sCursorState.unk_18, 1.0f);
}

/* Geo callback shared by the shadow (0) and cursor sprite (1). Mode 0 calls InitCursorModel; mode 2 steps the FSM (idx 0) and updates the respective transform. */
s32 AreaSelect_CursorGeoCb(s32 arg0, void *arg1) { s32 flag = (s32)(intptr_t)((S1_GraphNode *)arg1)->unk_14; /* PORT: typed (the geo command's parameter word) */ switch (arg0) { case 0: AreaSelect_InitCursorModel(arg1); break; case 2: if (flag == 0) { AreaSelect_StepCursorState(); AreaSelect_UpdateCursorShadowTransform(arg1); } else { AreaSelect_UpdateCursorSpriteTransform(arg1); } break; } return 0; }

/* Renders the 8-bit cursor shadow texture as a single centered strip with alpha fading out as the cursor rises above y = 320 (over 200 px). */
void AreaSelect_DrawCursorShadowSprite(void *texture) { // PORT: a pointer (was s32)
    s32 alpha;
    s32 strip_count;
    Vtx *vertices;
    u8 *image;
    s32 width;
    s32 remaining_height;
    s32 index;
    s32 strip_height;
    s32 y;
    f32 fade;
    f32 alpha_value;
    f32 rounding;
    s32 left_x;
    s32 right_x;
    s32 pixel_offset;
    s16 bottom_y;
    s16 texture_t;

    strip_count = 1;
    vertices = (Vtx *)Gfx_AllocDisplayList(strip_count * 4 * sizeof(Vtx));
    width = ((AreaSelectTextureHeader *)texture)->width;
    remaining_height = ((AreaSelectTextureHeader *)texture)->height;
    y = remaining_height / 2;
    image = Texture_GetData((u8 *)texture);
    if (vertices != NULL) {
        fade = 1.0f - (f32)(320 - sCursorState.unk_1E) / 200.0f;
        if (fade < 0.001f) {
            fade = 0.0f;
        } else if (fade > 1.0f) {
            fade = 1.0f;
        }
        alpha_value = 255.0f * fade;
        if (alpha_value > 0.0f) {
            rounding = 0.5f;
        } else {
            rounding = -0.5f;
        }
        gSPDisplayList(D_800D0510++, sCursorSpriteGfx);
        alpha = (s32)(rounding + alpha_value);
        gDPSetEnvColor(D_800D0510++, 255, 255, 255, alpha);
        left_x = -(width / 2);
        right_x = left_x + width;
        for (index = 0; index < strip_count; index++) {
            if (remaining_height < 34) {
                strip_height = remaining_height;
            } else {
                strip_height = 34;
            }
            pixel_offset = index * (width * 34);
            texture_t = strip_height << 5;
            bottom_y = y - strip_height;
            Gfx_SetVertexAttributes(vertices, (s16)left_x, (s16)y, 0, 0, 0, 255, 255, 255, 255);
            Gfx_SetVertexAttributes(vertices + 1, (s16)left_x, bottom_y, 0, 0, strip_height << 5, 255, 255, 255, 255);
            Gfx_SetVertexAttributes(vertices + 2, (s16)right_x, bottom_y, 0, (s16)(width << 5), texture_t, 255, 255, 255, 255);
            Gfx_SetVertexAttributes(vertices + 3, (s16)right_x, (s16)y, 0, (s16)(width << 5), 0, 255, 255, 255, 255);
            Gfx_LoadTextureBlock((u8 *)(image + pixel_offset), ((AreaSelectTextureHeader *)texture)->format,
                          ((AreaSelectTextureHeader *)texture)->size, width, strip_height,
                          1, 0, 2, 2, 0, 0, 0, 0);
            gSPVertex(D_800D0510++, vertices, 4, 0);
            gSP2Triangles(D_800D0510++, 0, 1, 2, 0, 0, 2, 3, 0);
            vertices += 4;
            y -= strip_height;
            remaining_height -= strip_height;
        }
    }
}

extern void GeoRender_ApplyMaterialState();
extern void AreaSelect_DrawCursorShadowSprite(void *);
extern AreaSelectCursorModelRecord sCursorModels[2];
/* Geo draw callback (mode 5) for the cursor shadow model; invokes AreaSelect_DrawCursorShadowSprite. */
s32 AreaSelect_CursorShadowDrawCb(s32 arg0, s32 arg1) {
    if ((arg0 != 0) && (arg0 == 5) && (sCursorModels[0].unk_16C != NULL)) { // PORT: sCursorShadowTexture
        AreaSelect_DrawCursorShadowSprite(sCursorModels[0].unk_16C);
        GeoRender_ApplyMaterialState();
    }
    return 0;
}

/* Renders the 16-bit pink Ditto cursor texture in 3 horizontal strips (max 24 rows each), darkening its env brightness as y moves higher above y = 320 (over 360 px). */
void AreaSelect_DrawCursorSprite(void *texture) { // PORT: a pointer (was s32)
    s32 intensity;
    Vtx *vertices;
    s32 width;
    s32 remaining_height;
    u8 *image;
    s32 index;
    s32 y;
    s32 strip_height;
    f32 fade;
    f32 intensity_value;
    f32 rounding;
    s32 left_x;
    s32 right_x;
    s16 bottom_y;
    s16 texture_t;

    vertices = (Vtx *)Gfx_AllocDisplayList(3 * 4 * sizeof(Vtx));
    width = ((AreaSelectTextureHeader *)texture)->width;
    remaining_height = ((AreaSelectTextureHeader *)texture)->height;
    y = remaining_height / 2;
    image = Texture_GetData((u8 *)texture);
    if (vertices != NULL) {
        fade = 1.0f - (f32)(320 - sCursorState.unk_1E) / 360.0f;
        if (fade < 0.001f) {
            fade = 0.0f;
        } else if (fade > 1.0f) {
            fade = 1.0f;
        }
        intensity_value = 255.0f * fade;
        if (intensity_value > 0.0f) {
            rounding = 0.5f;
        } else {
            rounding = -0.5f;
        }
        gSPDisplayList(D_800D0510++, sCursorSpriteGfx);
        intensity = (s32)(rounding + intensity_value);
        gDPSetEnvColor(D_800D0510++, intensity, intensity, intensity, 255);
        left_x = -(width / 2);
        right_x = left_x + width;
        for (index = 0; index < 3; index++) {
            if (remaining_height < 24) {
                strip_height = remaining_height;
            } else {
                strip_height = 24;
            }
            texture_t = strip_height << 5;
            bottom_y = y - strip_height;
            Gfx_SetVertexAttributes(vertices, (s16)left_x, (s16)y, 0, 0, 0, 255, 255, 255, 255);
            Gfx_SetVertexAttributes(vertices + 1, (s16)left_x, bottom_y, 0, 0, strip_height << 5, 255, 255, 255, 255);
            Gfx_SetVertexAttributes(vertices + 2, (s16)right_x, bottom_y, 0, (s16)(width << 5), texture_t, 255, 255, 255, 255);
            Gfx_SetVertexAttributes(vertices + 3, (s16)right_x, (s16)y, 0, (s16)(width << 5), 0, 255, 255, 255, 255);
            Gfx_LoadTextureBlock((u8 *)(image + index * (width * 48)), ((AreaSelectTextureHeader *)texture)->format,
                          ((AreaSelectTextureHeader *)texture)->size, width, strip_height,
                          1, 0, 2, 2, 0, 0, 0, 0);
            gSPVertex(D_800D0510++, vertices, 4, 0);
            gSP2Triangles(D_800D0510++, 0, 1, 2, 0, 0, 2, 3, 0);
            vertices += 4;
            y -= strip_height;
            remaining_height -= strip_height;
        }
    }
}

extern void AreaSelect_DrawCursorSprite(void *);
/* Geo draw callback (mode 5) for the main Ditto cursor model; invokes AreaSelect_DrawCursorSprite. */
s32 AreaSelect_CursorSpriteDrawCb(s32 arg0, s32 arg1) {
    if ((arg0 != 0) && (arg0 == 5) && (sCursorModels[1].unk_16C != NULL)) { // PORT: sCursorSpriteTexture
        AreaSelect_DrawCursorSprite(sCursorModels[1].unk_16C);
        GeoRender_ApplyMaterialState();
    }
    return 0;
}

// PORT: C-owned: two records (the lifted symbol is one record long; the second was D_82210848..D_822109B8)
AreaSelectCursorModelRecord sCursorModels[2];
/* Enables choices 0..4, sets choice 5 (Mobile Stadium) enabled = arg1, clamps initial selection, and builds both cursor geo models. */
void AreaSelect_InitCursor(s32 arg0, s32 arg1) {
    s32 index;
    struct S1_MemoryBlock *pool;
    AreaSelectCursorModelRecord *record;
    AreaSelectCursorModelRecord *entry;
    AreaSelectChoiceEntry *choice;
    s16 *selection;

    selection = (s16 *)&sCursorState;
    for (index = 0; index < 6; index++) {
        choice = &sAreaCursorEntries[index];
        if (index == 5) {
            choice->enabled = arg1;
        } else {
            choice->enabled = 1;
        }
    }
    *selection = arg0;
    do {
        choice = &sAreaCursorEntries[*selection];
        if (choice->enabled != 0) {
            break;
        }
        if (*selection > 0) {
            --*selection;
        }
    } while (*selection > 0);
    pool = (struct S1_MemoryBlock *)MainPool_AllocState(main_pool_get_available(), 0);
    for (index = 0; index < 2; index++) {
        entry = &sCursorModels[index];
        entry->layout = process_geo_layout(pool, sCursorGeoLayouts[index]);
    }
    MainPool_FinalizeAllocation(pool);
    for (index = 0; index < 2; index++) {
        record = &sCursorModels[index];
        ModelRenderer_AttachDisplayObject(&record->model);
        GeoNode_SetCallback(&record->model, AreaSelect_CursorGeoCb, (void *)index);
        Model_InitDisplayObject(&record->model, 0, -1, record->layout);
    }
}

/* mkdraft:AreaSelect_StartCursorDropIn begin */

/* Starts the cursor drop-in (state 0 -> 1, timer = 0) and returns 1 when transitioning from the waiting state. */
s32 AreaSelect_StartCursorDropIn(void) {
    AreaSelectTransitionState *state = &sCursorState.transition;
    s32 ret = 0;
    // PORT: was *(s16 *)(sDifficultyColor2Cache + 0x1A), i.e. 0x822106B2, the state at sCursorState + 2. Since the record is
    // C-owned that word in the lifted block stayed 0, so the drop restarted every time: back from a mode the cursor fell
    // again from the top on the selected painting's column, and the frames of that fall that the menu's partial
    // backdrop redraw (WP rectangles) never repaints stayed on screen as flickering cursor pieces (Event Battle).
    if (state->state == 0) {
        state->state = 1;
        state->unk_02 = 0;
        ret = 1;
    }
    return ret;
}
/* mkdraft:AreaSelect_StartCursorDropIn end */

/* Starts the confirm wind-up/dive (state 3 -> 5) from idle, saves start pos, resets scales to 0.75, clears result to -1, and plays SFX 57. */
// PORT: extern s16 sCursorLerpStart; (now fields of sCursorState, fragment17.h)
s32 AreaSelect_StartCursorConfirm(void) {
    AreaSelectTransitionState *state = &sCursorState.transition;
    s32 result = 0;

    if (state->state == 3) { // PORT: was *(s16 *)(sDifficultyColor2Cache + 0x1A), sCursorState's state (see AreaSelect_StartCursorDropIn)
        state->state = 5;
        state->unk_02 = 0;
        *(unk_func_8220AC64_pair *)&sCursorState.unk_24 = *(unk_func_8220AC64_pair *)&sCursorState.unk_1C;
        sCursorState.unk_14 = 0.75f;
        sCursorState.unk_18 = 0.75f;
        (*(s16 *)&sCursorState.unk_0A[0]) = -1;
        Audio_PlayCue(57);
        result = 1;
    }
    return result;
}

/* Resets sCursorState.result (D_822106BA) to -1 so the player can continue browsing after canceling the Battle Now! submenu. */
void AreaSelect_ClearCursorResult(void) {
    (*(s16 *)&sCursorState.unk_0A[0]) = -1;
}

/* Returns sCursorState.result (confirmed area 0..5, -1 if browsing, or -2 if canceled with B). */
s32 AreaSelect_GetCursorResult(void) {
    return (*(s16 *)&sCursorState.unk_0A[0]);
}

/* Returns the currently highlighted area index (0..5). */
s32 AreaSelect_GetSelectedArea(void) {
    return sCursorState.unk_08;
}

/* Copies the Ditto cursor's current (x, y) screen coordinates into out[0..1]. */
void AreaSelect_GetCursorPosition(s16 *arg0) {
    arg0[0] = sCursorState.unk_1C;
    arg0[1] = sCursorState.unk_1E;
}

/* Overrides sAreaCursorEntries[area].cursorPos (x, y) for area < 6. */
// PORT: the choice records live in fragment17's loaded image in N64 byte order (fragment17.h), and every reader uses
// Port_ReadBE16 on them: these three copy the cursor point (+0xC/+0xE) and the painting offset (+0x10/+0x12) between
// the records and host-order Vec2s pairs. Native s16 accesses here sent the cursor to byte-swapped coordinates when it
// flew into the selected painting (it vanished off screen, and the rings and twinkles never started).
void AreaSelect_SetAreaCursorPosition(s32 arg0, void *arg1) {
    AreaSelectChoiceEntry *entry;

    if (arg0 < 6) {
        entry = &sAreaCursorEntries[arg0];
        Port_WriteBE16(&entry->cursorPos.x, ((s16 *)arg1)[0]);
        Port_WriteBE16(&entry->cursorPos.y, ((s16 *)arg1)[1]);
    }
}

/* Reads sAreaCursorEntries[area].cursorPos (x, y) for area < 6. */
void AreaSelect_GetAreaCursorPosition(s32 arg0, void *arg1) {
    AreaSelectChoiceEntry *entry;

    if (arg0 < 6) {
        entry = &sAreaCursorEntries[arg0];
        ((s16 *)arg1)[0] = (s16)Port_ReadBE16(&entry->cursorPos.x);
        ((s16 *)arg1)[1] = (s16)Port_ReadBE16(&entry->cursorPos.y);
    }
}

/* Overrides sAreaCursorEntries[area].exitOffset (dx, dy) for area < 6. */
void AreaSelect_SetAreaCursorOffset(s32 arg0, void *arg1) {
    AreaSelectChoiceEntry *entry;

    if (arg0 < 6) {
        entry = &sAreaCursorEntries[arg0];
        Port_WriteBE16(&entry->exitOffset.x, ((s16 *)arg1)[0]);
        Port_WriteBE16(&entry->exitOffset.y, ((s16 *)arg1)[1]);
    }
}

/* Returns 1 if area (0..5) is one of the 3 Pokemon gates (0..2), else 0 (top-row buttons 3..5). */
s32 AreaSelect_GetAreaGateFlag(s32 arg0) {
    s32 result = 0;
    if ((arg0 >= 0) && (arg0 < 6)) {
        // PORT: was *(s32 *)(sAreaCursorGateFlags + arg0 * 0x1C): the lifted sAreaCursorGateFlags is one record long, so entries 1-5
        // read past it. Read the record's word from the loaded image instead (big-endian there).
        result = (s32)Port_ReadBE32(&sAreaCursorEntries[arg0].isGate);
    }
    return result;
}

/* Returns 1 when sCursorState.state == 3 (idle/browsing); used to gate the C-Right Round 2 toggle so it only fires when stationary. */
s32 AreaSelect_IsCursorIdle(void) {
    return sCursorState.transition.state == 3;
}
