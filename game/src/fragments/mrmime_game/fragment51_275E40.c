#include "global.h"
#include "fragment64_shared.h"
#include "geo.h"
#include "controller.h"
#include "fragment51.h"
#include "27590.h"
#include "3280.h"
#include "4420.h"
#include "44E70.h"
#include "47580.h"
#include "4CC20.h"
#include "65820.h"
#include "78D0.h"
#include "7A50.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void func_86305B44(void);



extern void StageFade_StartFromTransparent(s32);
extern void StageContext_SetClearColor(s32);
void func_86300020(s32 arg0) {
    (*(s32 *)((u8 *)(D_863075D8) + (0x8F58))) = arg0;
    (*(s32 *)((u8 *)(D_863075D8) + (0))) = 7;
    (*(s32 *)((u8 *)(D_863075D8) + (4))) = 8;
    StageContext_SetClearColor(0xFFFF);
    StageFade_StartFromTransparent(0xA);
}


extern Fragment51PlayerRecord D_863072F8[4];
s32 Fragment51_CountTopScorers(s32 *top_score) {
    s32 ties = 0;
    s32 i;
    *top_score = 0;
    for (i = 0; i < 4; i++) {
        if ((i == 0) || (*top_score < ((Fragment51PlayerRecord *)D_863072F8)[i].score)) {
            *top_score = ((Fragment51PlayerRecord *)D_863072F8)[i].score;
        }
    }
    for (i = 0; i < 4; i++) {
        if (((Fragment51PlayerRecord *)D_863072F8)[i].score == *top_score) ties++;
    }
    return ties;
}

extern void func_87D00648(void *, void *, void *);
extern void func_87D0059C(void *, void *);

typedef struct {
    char unk00[8];
    u8 unk08;
    u8 unk09;
    char unk0A[2];
} Unk_86307254;

extern Unk_86307254 D_86307254[];
void func_86300120(void) {
    Unk_86307254 *entry;
    s32 i;
    u8 *p1;
    u8 *p2;

    entry = D_86307254;
    i = 0;
    if (D_863072B4 > 0) {
        do {
            p1 = (u8 *)D_863071F0[entry->unk08];
            p2 = (u8 *)D_863071F0[entry->unk09];
            func_87D00648(entry, p1, p2);
            func_87D0059C(entry, (u8 *)entry + 4);
            i += 1;
            entry = (Unk_86307254 *)((u8 *)entry + 0xC);
        } while (i < D_863072B4);
    }
}

extern Fragment51PlayerRecord D_863072F8[4];
void Fragment51_UpdateScores(void) {
    u8 *actor_state;
    s32 player_index;
    s32 quadrant;
    s32 i;
    Fragment51PlayerRecord *hit;
    actor_state = ((MinigameModelSlot *)D_87F119DC)->data;
    player_index = *(s8 *)(actor_state + 0x20);
    if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x <= 0.0f) {
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y > 0.0f) quadrant = 0;
        else quadrant = 2;
    } else {
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y > 0.0f) quadrant = 1;
        else quadrant = 3;
    }
    switch (*(u8 *)((u8 *)D_863075D8 + 0x8F50)) {
    case 0:
        for (i = 0; i < 4; i++) {
            if (i != quadrant) ((Fragment51PlayerRecord *)D_863072F8)[i].score++;
        }
        if ((player_index != -1) && (player_index != quadrant)) {
            ((Fragment51PlayerRecord *)D_863072F8)[player_index].score++;
        }
        break;
    case 1:
        hit = &((Fragment51PlayerRecord *)D_863072F8)[quadrant];
        hit->score--;
        if (hit->score < 0) hit->score = 0;
        if (player_index != -1) {
            ((Fragment51PlayerRecord *)D_863072F8)[player_index].score++;
        }
        break;
    case 2:
        if ((player_index != -1) && (player_index != quadrant)) {
            hit = &((Fragment51PlayerRecord *)D_863072F8)[quadrant];
            hit->score--;
            ((Fragment51PlayerRecord *)D_863072F8)[player_index].score++;
        } else {
            hit = &((Fragment51PlayerRecord *)D_863072F8)[quadrant];
            hit->score--;
        }
        if (hit->score < 0) hit->score = 0;
        break;
    }
}


void func_863003DC(MinigameModelSlot *arg0)
{
  f32 offset_x;
  f32 offset_y;
  u8 *entry_indices;
  f32 *src;
  f32 *dst;
  int i;

  // Both tables hold four 8-byte entries of two floats (asm/us/data/fragments/51/
  // fragment51_data.data.s: D_86307190 and D_863071F0); the byte offsets 0x10/0x14 are
  // scaled by the context field at 0x8F24 and the products are kept for the loop.
  offset_x = *(f32 *) ((u8 *) D_863075D8 + 0x8F24) * arg0->unk_10.x;
  offset_y = *(f32 *) ((u8 *) D_863075D8 + 0x8F24) * arg0->unk_10.y;
  arg0->model.unk_024.x = offset_x;
  arg0->model.unk_024.y = offset_y;
  entry_indices = arg0->data;
  for (i = 0; i < 3; i++)
  {
    dst = D_863071F0[entry_indices[i]];
    src = D_86307190[entry_indices[i]];
    dst[0] = src[0] + offset_x;
    dst[1] = src[1] + offset_y;
  }
}
/* mkdraft:func_863003DC end */

extern void func_863003DC(MinigameModelSlot *);
void func_86300494(void) {
    s32 i;

    for (i = 0; i != 4; i += 1) {
        func_863003DC(&MM_HOST->pool1488Slots[i]);
    }
}

void func_863004E8(void) {
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *Texture_GetData(u8 *);
extern void GeoRender_ApplyMaterialState(void);
void func_863004F0(s32 arg0, s32 arg1) {
    if (arg0 == 5) {
        gDPPipeSync(D_800D0510++);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(0x93, 0)));
        gDPSetEnvColor(D_800D0510++, 0x7F, 0x7F, 0x7F, 0xFF);
        gSPDisplayList(D_800D0510++, D_863070F0);
        GeoRender_ApplyMaterialState();
    }
}

/* mkdraft:func_863005B8 begin */
extern f32 __cosf(f32);
extern f32 __sinf(f32);
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
//!bug: declared to return a value but never returns one; the caller ignores it.


s32 func_863005B8(void) {
    s32 i;
    MinigameModelSlot *obj;
    f32 step;
    f32 angle;
    step = HALF_PI_F;
    angle = 0.1f;
    for (i = 0; i < 4; i++) {
        obj = func_87F025B8(&MM_HOST->pool1488, func_863004E8);
        if (obj != NULL) {
            ModelRenderer_ClearDisplayObject((u8 *)&obj->model);
            Model_InitDisplayObject((u8 *)&obj->model, 0, -1, MM_HOST->models100[i + 1]);
            obj->model.unk_030.z = angle;
            obj->model.unk_030.y = angle;
            obj->model.unk_030.x = angle;
            obj->unk_10.x = __cosf((f32)(i + 1) * step);
            obj->unk_10.y = __sinf((f32)(i + 1) * step);
            obj->unk_10.z = 0.0f;
            obj->data = D_863072EC[i];
        }
    }
}
/* mkdraft:func_863005B8 end */

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
//!bug: declared to return a value but never returns one; the caller ignores it.
s32 func_863006F8(void) {
    s32 i;
    MinigameModelSlot *obj;

    for (i = 0; i < 3; i++) {
        obj = func_87F025B8(&MM_HOST->pool1ACC, NULL);
        if (obj != NULL) {
            ModelRenderer_ClearDisplayObject((u8 *)&obj->model);
            Model_InitDisplayObject((u8 *)&obj->model, 0, -1, MM_HOST->models114[i]);
            obj->model.unk_030.z = 0.1f;
            obj->model.unk_030.y = 0.1f;
            obj->model.unk_030.x = 0.1f;
        }
    }
}

u32 Math_NextLcg();
void func_863007B8(void *arg0) {
    (*(f32 *)((u8 *)(arg0) + (0x38))) = (f32) (((Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) - 0.5f) * 0.5f);
}

extern void func_87D00720(f32 *, f32 *, f32 *, f32 *, f32 *);
extern s32 func_87D00670(f32 *, f32 *, f32 *, f32 *, f32 *, f32 *);


s32 func_86300818(f32 *arg0, f32 *arg1, f32 *arg2, f32 arg3) {
    u8 *child;
    MinigameModelSlot *node;
    u8 *obj;
    f32 scale;
    s8 mode;  // Unused: reserving a home for it keeps projected/origin/pos at their target offsets; removing the declaration shifts those slots +4 and scores 99.
    struct { f32 x; f32 y; } pos;
    s32 found;
    f32 projected[2];
    f32 limit;
    f32 best;
    f32 perp;
    f32 t;
    f32 dist;
    f32 ratio;
    f32 halfwidth;
    f32 length;
    f32 origin[2];
    f32 out[2];
    f32 x;
    f32 y;

    child = ((MinigameModelSlot *)D_87F119DC)->data;
    *arg1 = 3.4028235e38f;
    node = MM_HOST->poolDB4.head;
    found = 0;
    best = 3.4028235e38f;
    limit = arg3;
    while (node != NULL) {
        obj = node->data;
        if ((*(s8 *)((u8 *)D_863075D8 + 0x8FE0) == 0) && ((1 << *(s8 *)(obj + 0x20)) & *(u8 *)(MM_HOST->session + 0x2182))) {
            limit *= 0.1f;
        }
        switch (*(s8 *)((u8 *)D_863075D8 + 0x8FE0)) {
        case 0:
            scale = 0.0f;
            break;
        case 1:
            scale = 0.25f;
            break;
        case 2:
            scale = 5.0f;
            break;
        case 3:
            scale = 1.0f;
            break;
        }
        pos.x = (*(f32 *)(obj + 0x10) * scale) + node->unk_10.x;
        pos.y = (*(f32 *)(obj + 0x14) * scale) + node->unk_10.y;
        if (((*(f32 *)(child + 0x24) * pos.y) + (*(f32 *)(child + 0x20) * pos.x)) < 0.0f) {
            projected[0] = (*(f32 *)(child + 0x20) * 50.54625) + ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
            projected[1] = (*(f32 *)(child + 0x24) * 50.54625) + ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y;
            origin[0] = node->model.unk_024.x;
            origin[1] = node->model.unk_024.y;
            func_87D00720(origin, projected, (f32 *)(child + 0x18), out, &length);
            dist = sqrtf((node->unk_10.y * node->unk_10.y) + (node->unk_10.x * node->unk_10.x));
            func_87D00670(projected, (f32 *)(child + 0x18), &perp, (f32 *)obj, (f32 *)&pos, &t);
            if (((*(f32 *)(obj + 0x18) + dist) <= limit) || (t < 0.0f)) {
                halfwidth = *(f32 *)((u8 *)D_863075D8 + 0x8F24) * 1.4142135f;
                if (((-halfwidth < perp) && (perp < halfwidth)) || (length < 63.0f)) {
                    x = (pos.x * t) + *(f32 *)(obj + 0);
                    y = (pos.y * t) + *(f32 *)(obj + 4);
                    if (dist != 0.0f) {
                        ratio = sqrtf((x * x) + (y * y)) / dist;
                        if (ratio < best) {
                            arg0[0] = x;
                            arg0[1] = y;
                            best = ratio;
                            found = 1;
                            *arg1 = length;
                            *arg2 = dist;
                        }
                    }
                }
            }
        }
        node = node->next;
    }
    if (found != 0) {
        arg0[0] += (((-*(f32 *)(child + 0x20)) * (101.0925 * *(f32 *)(child + 0x34))) + (*(f32 *)(child + 0x18) * 120.0f * *(f32 *)(child + 0x38)));
        arg0[1] += (((-*(f32 *)(child + 0x20)) * (101.0925 * *(f32 *)(child + 0x34))) + (*(f32 *)(child + 0x18) * 120.0f * *(f32 *)(child + 0x38)));
    }
    return found;
}

extern u32 Math_NextLcg();
void func_86300C74(s32 *arg0) {
    struct LocalRange {
        u8 pad00[0x10];
        f32 lower;
        f32 upper;
        u8 pad18[0x18];
        f32 target;
    } *p;

    p = *(struct LocalRange **)(u8 *)&((MinigameModelSlot *)D_87F119DC)->data;
    if (((MinigameModelSlot *)D_87F119DC)->flags & 0x80000000) {
        p->target = (Math_NextLcg() / 4294967296.0f) * (p->upper - p->lower) + p->lower;
        ((MinigameModelSlot *)D_87F119DC)->flags &= 0x7FFFFFFF;
    } else {
        *arg0 = p->target - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
        if (((*arg0 > 0.0f) ? *arg0 : -*arg0) < 5.0f) {
            if ((Math_NextLcg() % 101) < 5) {
                ((MinigameModelSlot *)D_87F119DC)->flags |= 0x80000000;
            }
        } else if (*arg0 > 0.0f) {
            *arg0 = 0x10;
        } else {
            *arg0 = -0x10;
        }
    }
}

extern s32 func_86300818(f32 *, f32 *, f32 *, f32);
extern u32 Math_NextLcg(void);
void Fragment51_ComputeActorInput(s32 *arg0, s32 *arg1) {
    f32 scale;
    s32 i;
    // PORT: on the N64, func_86300818's arg0[1] write fell into unused padding past x, so y stayed the length. On host
    // it overran x. xy[2] gives arg0[1] its own slot, and y is left as the length, as on console.
    f32 xy[2]; // func_86300818 writes two floats here; the second went to unused stack padding on the N64
    f32 y;     // gets *arg1 (the length) only
    f32 z;
    *arg0 = *arg1 = 0;
    scale = (*(f32 *)((u8 *)D_863075D8 + 0x8F3C));
    for (i = 0; i < (MM_HOST->poolDB4.used) - 1; i++) {
        scale *= (*(f32 *)((u8 *)D_863075D8 + 0x8F40));
    }
    if (func_86300818(xy, &y, &z, scale) != 0) {
        *arg0 = xy[0] - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
        if ((Math_NextLcg() / 4294967296.0f) < (*(f32 *)((u8 *)D_863075D8 + 0x8F44))) {
            if (y < 42.0f) {
                *arg1 = 0x8000;
            }
        }
    } else {
        func_86300C74(arg0);
    }
}

extern void func_87F06094(f32 *, u16 *);
extern void MtxF_Multiply(void *, void *, void *);
void func_86300EF8(MinigameModelSlot *arg0) {
    f32 unused[2][4][4]; // FAKE: unreferenced; retail's frame has 0x80 more bytes of locals
    f32 rotation[4][4];
    f32 axes[4][4];

    func_87F06094((f32 *)rotation, (u16 *)&arg0->model.unk_01E);
    axes[0][0] = 1.0f;
    axes[0][1] = 0.0f;
    axes[0][2] = 0.0f;
    axes[0][3] = 0.0f;
    axes[1][0] = 0.0f;
    axes[1][1] = 0.0f;
    axes[1][2] = 1.0f;
    axes[1][3] = 0.0f;
    axes[2][0] = 0.0f;
    axes[2][1] = -1.0f;
    axes[2][2] = 0.0f;
    axes[2][3] = 0.0f;
    axes[3][0] = 0.0f;
    axes[3][1] = 0.0f;
    axes[3][2] = 0.0f;
    axes[3][3] = 1.0f;
    MtxF_Multiply(&arg0->model.unk_060, axes, rotation);
    arg0->model.unk_060.mf[3][0] = arg0->model.unk_024.x;
    arg0->model.unk_060.mf[3][1] = arg0->model.unk_024.y;
    arg0->model.unk_060.mf[3][2] = arg0->model.unk_024.z;
    arg0->model.unk_060.mf[3][3] = 1.0f;
}

extern void MtxF_Copy(u32 *dest, u32 *src);
void func_86300FB4(void) {
    MinigameModelSlot *state = D_87F119DC;
    MinigameModelSlot *source = state->data;
    MtxF_Copy((u32 *)&state->model.unk_060, (u32 *)&source->model.unk_060);
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
extern s32 ModelAnim_SetAnimation(void *, s32);
extern s32 ModelAnim_SetSpeed(u8 *, s32);
void *Fragment51_CloneScaledActor(void *arg0) {
    MinigameModelSlot *node;
    node = func_87F025B8(&MM_HOST->pool770, func_86300FB4);
    if (node != NULL) {
        ModelRenderer_ClearDisplayObject((u8 *)&node->model);
        ModelAnim_SetAnimation((u8 *)&node->model, 2);
        ModelAnim_SetSpeed((u8 *)&node->model, 0x20000);
        node->model.unk_000.unk_02 |= 0x10;
        node->data = arg0;
        MtxF_Copy((u32 *)&node->model.unk_060, (u32 *)&((MinigameModelSlot *)arg0)->model.unk_060);
        node->model.unk_030 = ((MinigameModelSlot *)arg0)->model.unk_030;
        node->model.unk_030.x *= 0.9f;
        node->model.unk_030.y *= 0.9f;
    }
    return node;
}

extern s32 ModelAnim_IsFinished(void *);
extern s32 ModelAnim_SetSpeed(u8 *, s32);
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern s32 ModelAnim_SetAnimation(void *, s32);
void Fragment51_UpdatePlayerAnimations(void *arg0) {
    switch (((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00) {
    case 0:
        if (ModelAnim_IsFinished((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00)) {
            ModelRenderer_ClearDisplayObject((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00);
            Model_InitDisplayObject(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0, -1, MM_HOST->playerResources[*(s32 *)arg0][D_8630745E]);
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), D_8630745F);
            Model_InitDisplayObject((u8 *)&((Fragment51PlayerRecord *)arg0)->companion->model, 0, -1, MM_HOST->model120);
            ModelAnim_SetAnimation((u8 *)&((Fragment51PlayerRecord *)arg0)->companion->model, 1);
        }
        break;
    case 1:
        if (ModelAnim_IsFinished((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00)) {
            ModelRenderer_ClearDisplayObject((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00);
            Model_InitDisplayObject(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0, -1, MM_HOST->playerResources[*(s32 *)arg0][D_86307458]);
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), D_86307459);
            ModelAnim_SetSpeed(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0x10000);
            ModelAnim_SetAnimation((u8 *)&((Fragment51PlayerRecord *)arg0)->companion->model, 2);
            ModelAnim_SetSpeed((u8 *)&((Fragment51PlayerRecord *)arg0)->companion->model, 0x10000);
        }
        break;
    default:
        return;
    }
}

extern s32 ModelAnim_IsFinished();
extern s32 ModelAnim_SetAnimation(void *, s32);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
void Fragment51_UpdateResultAnimations(void *arg0) {
    u8 *selection;
    s32 animation;
    s32 speed;
    s32 value;
    s32 winner_count;

    if ((((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00 == 0) ||
        ((((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00 == 1) && ModelAnim_IsFinished((void *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00))) {
        winner_count = Fragment51_CountTopScorers(&value);
        if ((winner_count < 4) && (value == ((s32 (*)[19])D_86307334)[*(s32 *)arg0][0])) {
            selection = D_86307460;
            animation = 3;
            speed = 0x40;
        } else {
            selection = D_86307462;
            animation = 4;
            speed = 0x28;
        }
        ModelRenderer_ClearDisplayObject((void *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00);
        Model_InitDisplayObject((void *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00, 0, -1,
                     MM_HOST->playerResources[*(s32 *)arg0][selection[0]]);
        ModelAnim_SetAnimation((void *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00, selection[1]);
        ModelAnim_SetEventTrack((void *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00, 0);
        *(s16 *)((u8 *)((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_04 + 6) = speed;
        ModelAnim_SetAnimation((void *)&((Fragment51PlayerRecord *)arg0)->companion->model, animation);
        ((Fragment51PlayerRecord *)arg0)->companion->model.unk_040.unk_04->unk_06 = speed;
    }
}

extern s32 ModelAnim_SetAnimation(void *, s32);

extern s32 func_8003F210(void *, s32);



void func_863013C8(void)
{
  u8 *actor;
  f32 temp_fv0;
  s32 stick_x;
  f32 diff;
  s32 stick_y;
  ControllerState *ctrl;
  s32 kind;
  s32 rounded;
  s32 magnitude;
  /* Dead store kept on purpose: holding the 3 in a variable (instead of the
     literal 3 in the kind test below) is what makes IDO emit the comparison
     as "bnel t0,a0" (constant in t0 first). A literal there gives
     "bnel a0,t0" and scores 19. */
  magnitude = 3;
  actor = *((u8 **) &((MinigameModelSlot *)D_87F119DC)->dataIndex);
  ctrl = &D_800CE060[*((s32 *) actor)];

  switch (*((s32 *) ((u8 *) D_863075D8)))
  {
    case 3:
      Fragment51_UpdatePlayerAnimations(actor);
      break;

    case 5:

    case 6:
      Fragment51_UpdateResultAnimations(actor);
      break;

    case 4:
      if (((*(u8 *)(MM_HOST->session + 0x2180)) != 4) && ((*((s32 *) &((MinigameModelSlot *)D_87F119DC)->flags)) & 0x10000000))
    {
      temp_fv0 = ctrl->stickXNorm;
      if (temp_fv0 >= 0.0f)
      {
        rounded = (s32) (temp_fv0 + 0.5f);
      }
      else
      {
        rounded = (s32) (temp_fv0 - 0.5f);
      }
      stick_x = (s32) (((f32) rounded) + (((f32) ((((ctrl->buttonsHeld & 0x100) > 0) - ((ctrl->buttonsHeld & 0x200) > 0)) << 6)) * 0.75f));
      kind = *((s32 *) actor);
      if ((kind == 0) || (magnitude == kind))
      {
        temp_fv0 = ctrl->stickYNorm;
        if (temp_fv0 >= 0.0f)
        {
          rounded = (s32) (temp_fv0 + 0.5f);
        }
        else
        {
          rounded = (s32) (temp_fv0 - 0.5f);
        }
        kind = (rounded & 0xFFFFFFFFu) + ((((ctrl->buttonsHeld & 0x800) > 0) - ((ctrl->buttonsHeld & 0x400) > 0)) << 6);
      }
      else
      {
        temp_fv0 = ctrl->stickYNorm;
        if (temp_fv0 >= 0.0f)
        {
          rounded = (s32) (temp_fv0 + 0.5f);
        }
        else
        {
          rounded = (s32) (temp_fv0 - 0.5f);
        }
        kind = ((((ctrl->buttonsHeld & 0x400) > 0) - ((ctrl->buttonsHeld & 0x800) > 0)) << 6) - rounded;
      }
      if (((f32) stick_x) > 0.0f)
      {
        magnitude = stick_x;
      }
      else
      {
        magnitude = -stick_x;
      }
      if (((f32) kind) > 0.0f)
      {
        rounded = kind;
      }
      else
      {
        rounded = -kind;
      }
      if (magnitude < rounded)
      {
        stick_x = kind;
      }
      stick_y = ctrl->buttonsPressed;
    }
    else
    {
      Fragment51_ComputeActorInput(&stick_x, &stick_y);
    }
      if (stick_x > 0x40)
    {
      stick_x = 0x40;
    }
      if (stick_x < (-0x40))
    {
      stick_x = -0x40;
    }
      *((f32 *) (actor + 0x28)) = *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x);
      *((f32 *) (actor + 0x2C)) = *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.y);
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) = (*((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x)) + (((f32) stick_x) * 0.09f);
      temp_fv0 = *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x);
      if (temp_fv0 < *((f32 *) (actor + 0x10)))
    {
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) = *((f32 *) (actor + 0x10));
      temp_fv0 = *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x);
    }
      if (*((f32 *) (actor + 0x14)) < temp_fv0)
    {
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) = *((f32 *) (actor + 0x14));
      temp_fv0 = *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x);
    }
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) = (*((f32 *) (actor + 0xC))) + ((*((f32 *) (actor + 8))) * temp_fv0);
      temp_fv0 = *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x);
      /* Absolute difference spelled as the ternary the retail code uses;
         the literal 0.0f later reuses $f12 from the neg.s here. */
      diff = (*((f32 *) (actor + 0x28)) < temp_fv0) ? (temp_fv0 - *((f32 *) (actor + 0x28))) : -(temp_fv0 - *((f32 *) (actor + 0x28)));
      if (diff > 4.032f)
    {
      if (!((*((s32 *) &((MinigameModelSlot *)D_87F119DC)->flags)) & 0x01000000))
      {
        Audio_PlayObjectSound(0x6F01, ((Fragment51PlayerRecord *)actor)->player_index);
        // FAKE: unreachable self-test; needed to keep the retail store
        // address register assignment.
        if ((!D_863075D8) && (!D_863075D8))
        {
        }
        *((s32 *) &((MinigameModelSlot *)D_87F119DC)->flags) |= 0x01000000;
      }
    }
    else
    {
      *((s32 *) &((MinigameModelSlot *)D_87F119DC)->flags) &= 0xFEFFFFFF;
    }
      if ((*((s32 *) &((MinigameModelSlot *)D_87F119DC)->flags)) & 0x40000000)
    {
      rounded = *((s32 *) &((MinigameModelSlot *)D_87F119DC)->frames);
      if (rounded >= 0x1F)
      {
        *((s32 *) &((MinigameModelSlot *)D_87F119DC)->flags) &= 0xBFFFFFFF;
        *((s8 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a) = 0;
        rounded = *((s32 *) &((MinigameModelSlot *)D_87F119DC)->frames);
      }
      if (rounded >= 0x19)
      {
        ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0);
        ModelAnim_SetAnimation((u8 *)&((Fragment51PlayerRecord *)actor)->companion->model, 2);
      }
    }
    else
      if (stick_y & 0x8000)
    {
      *((s32 *) &((MinigameModelSlot *)D_87F119DC)->frames) = 0;
      *((s32 *) &((MinigameModelSlot *)D_87F119DC)->flags) |= 0x40000000;
      ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 1);
      ModelAnim_SetAnimation((u8 *)&((Fragment51PlayerRecord *)actor)->companion->model, 0);
      Audio_PlayObjectSound(0x6F00, ((Fragment51PlayerRecord *)actor)->player_index);
    }
      break;

  }


  func_86300EF8(D_87F119DC);
}

typedef struct { f32 r, g, b; } Fragment51EnvironmentColor;
extern Gfx D_86307020[];
void Fragment51_DrawTintedMaterial(s32 arg0, void *arg1) {
    S1_unk_D_86002F58_004_000 *scene_object;
    u8 *material;
    Color_RGBf color;
    if (arg0 == 5) {
        color.r = 255.0f;
        scene_object = D_8009491C;
        material = (u8 *)scene_object->unk_000.unk_14;
        if (((*(u32 *)(material + 0xC)) & 0x40000000) != 0) {
            color.g = color.b = ((f32)(*(s32 *)(material + 0x1C)) / 31.0f) * 255.0f;
        } else {
            color.g = color.b = 255.0f;
        }
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, color.r, color.g, color.b, 255);
        gSPDisplayList(D_800D0510++, D_86307020);
        GeoRender_ApplyMaterialState();
    }
}

extern void func_863013C8(void);
extern void GeoNode_SetCallback(void *, s32 (*)(s32, void *), void *);
extern s32 ModelAnim_SetSpeed(u8 *, s32);
extern u32 Math_NextLcg();
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern s32 ModelAnim_SetAnimation(void *, s32);
// PORT: func_87F025B8 is declared in port_types.h
void Fragment51_InitPlayerActor(s32 player_index) {
    Fragment51PlayerActor *actor;
    Fragment51PlayerRecord *player;
    f32 angle;
    f32 width;
    actor = func_87F025B8(&MM_HOST->players, func_863013C8);
    if (actor != NULL) {
        player = (Fragment51PlayerRecord *)actor->data;
        ModelRenderer_ClearDisplayObject(&actor->model);
        Model_InitDisplayObject((u8 *)&actor->model, 0, -1, MM_HOST->playerResources[player_index][D_8630745C]);
        ModelAnim_SetAnimation(&actor->model, D_8630745D);
        ModelAnim_SetSpeed((u8 *)&actor->model, 0x20000);
        GeoNode_SetCallback(&actor->model, NULL, actor);
        actor->model.unk_024.x = -player->spawn_x * 220.0f;
        actor->model.unk_024.y = -player->spawn_y * 220.0f;
        actor->model.unk_024.z = 0.0f;
        angle = (player->angle_degrees / 360.0f) * 65535.0f;
        if (angle >= 0.0f) actor->model.unk_01E.z = (s32)(angle + 0.5f);
        else actor->model.unk_01E.z = (s32)(angle - 0.5f);
        actor->unk_10.x = actor->unk_10.y = actor->unk_10.z = 0.0f;
        actor->model.unk_000.unk_02 |= 0x10;
        actor->model.unk_030.x = actor->model.unk_030.y = actor->model.unk_030.z = 0.15f;
        func_86300EF8(actor);
        player->intercept = actor->model.unk_024.y - player->slope * actor->model.unk_024.x;
        width = ((((Fragment51PlayerSetupContext *)D_863075D8)->offset_scale + ((Fragment51PlayerSetupContext *)D_863075D8)->offset_scale) * 0.7071067691f - 120.0f) * 0.7071067691f * 0.5f;
        player->min_x = actor->model.unk_024.x - width;
        player->max_x = actor->model.unk_024.x + width;
        player->score = 0;
        player->position_x = actor->model.unk_024.x;
        player->position_y = actor->model.unk_024.y;
        player->unk_38 = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f - 0.5f;
        player->unk_34 = 0.5;
        player->companion = Fragment51_CloneScaledActor(actor);
        player->companion_x = player->companion->model.unk_024.x;
        player->companion_y = player->companion->model.unk_024.y;
        if (*(u8 *)((u8 *)MM_HOST->session + 0x2182) & (1 << player_index)) actor->flags |= 0x10000000;
        else actor->flags |= 0x20000000;
        actor->flags |= 0x80000000;
    }
}

extern void Fragment51_InitPlayerActor(s32);

void func_86301E14(void) {
    s32 var_s0;

    var_s0 = 0;
    do {
        Fragment51_InitPlayerActor(var_s0);
        var_s0 += 1;
    } while (var_s0 != 4);
}

// PORT: func_87F02684 is declared in port_types.h
void func_86301E54(void) {
    typedef struct {
        u8 pad[0x8F24];
        f32 angle;
        s32 one;
        s32 zero;
        s32 copy;
        u8 pad2[0x18];
        s32 source;
    } State;

    func_87F02684(&MM_HOST->poolDB4);
    func_87F02684(&MM_HOST->players);
    func_87F02684(&MM_HOST->pool770);
    func_87F02684(&MM_HOST->pool8298);
    func_87F02684(&MM_HOST->pool1F84);
    ((State *)D_863075D8)->angle = 180.0f;
    func_86300494();
    ((State *)D_863075D8)->zero = 0;
    ((State *)D_863075D8)->one = 1;
    ((State *)D_863075D8)->copy = ((State *)D_863075D8)->source;
    func_8630470C();
}

#include "color_adjustment.h"
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: ModelLibrary_Load is declared in 4CC20.h
#include "3A00.h"
#include "40600.h"
#include "39C70.h"
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: ModelLibrary_Load is declared in 4CC20.h
extern u8 *ModelLibrary_BuildModel(void *, s32, s32);
extern void *ModelLibrary_BuildFirstModel(void *, s32);
extern void *ModelLibrary_BuildFirstTintedModel(void *, s32, Fragment51InitTint);
extern Fragment51InitTint func_87F0AD50(void *, s32, s32); // PORT: the session is a pointer
extern void func_87F0C650(void *);
extern void func_87F0C694(void *, s32);
extern void func_87F01870(void *);
extern void func_87F01F34(void *);
extern void func_87F00030(void);
extern void ModelRenderer_InitDisplayRoots(void);
extern void *GeoNode_CreateContainer(void *, void *);
extern void func_87F024CC(void);
// PORT: func_87F024F4 is declared in port_types.h
// PORT: func_87F0252C is declared in port_types.h
extern Gfx *func_87F08E3C(void *, s32);
extern void func_86303C00(void *);
extern void func_87F00688(void);
// PORT: ResourceManager_GetTexture is declared in port_types.h
void Fragment51_InitScene(void) {
    u8 *pool;
    s32 i;
    Fragment51PlayerRecord *player;
    Fragment51InitContext *context;
    Fragment51InitTint tint;
    func_87F0C650((u8 *)D_863075D8 + 0x38);
    if (*(u8 *)((u8 *)MM_HOST->session + 0x2180) == 4) {
        func_87F0C694((u8 *)D_863075D8 + 0x38, 20);
    }
    ModelLibrary_Load(120);
    ModelLibrary_Load(141);
    ModelLibrary_Load(146);
    ModelLibrary_Load(154);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    MM_HOST->scene = process_geo_layout(pool, D_86306EA0);
    MM_HOST->models114[0] = ModelLibrary_BuildModel(pool, 120, 0);
    MM_HOST->models114[1] = ModelLibrary_BuildModel(pool, 120, 1);
    MM_HOST->models114[2] = ModelLibrary_BuildModel(pool, 120, 2);
    MM_HOST->models100[0] = ModelLibrary_BuildModel(pool, 154, 0);
    MM_HOST->models100[1] = ModelLibrary_BuildModel(pool, 120, 3);
    MM_HOST->models100[2] = ModelLibrary_BuildModel(pool, 120, 4);
    MM_HOST->models100[3] = ModelLibrary_BuildModel(pool, 120, 5);
    MM_HOST->models100[4] = ModelLibrary_BuildModel(pool, 120, 6);
    MM_HOST->model120 = ModelLibrary_BuildModel(pool, 141, 0);
    MM_HOST->graph124 = process_geo_layout(pool, D_86306F50);
    MM_HOST->graph128 = process_geo_layout(pool, D_86306F84);
    MainPool_FinalizeAllocation(pool);
    for (i = 0; i < 4; i++) {
        ModelLibrary_Load(218);
        pool = MainPool_AllocState(main_pool_get_available(), 0);
        tint = func_87F0AD50(MM_HOST->session, 4, i);
        MM_HOST->playerResources[i][0] = ModelLibrary_BuildFirstTintedModel(pool, 218, tint);
        MainPool_FinalizeAllocation(pool);
        ModelLibrary_Load(129);
        pool = MainPool_AllocState(main_pool_get_available(), 0);
        tint = func_87F0AD50(MM_HOST->session, 4, i);
        MM_HOST->playerResources[i][1] = ModelLibrary_BuildFirstTintedModel(pool, 129, tint);
        MainPool_FinalizeAllocation(pool);
    }
    func_87F01870(MM_HOST->session);
    func_87F01F34(MM_HOST->session);
    func_87F00030();
    ModelRenderer_InitDisplayRoots();
    GeoNode_CreateContainer(NULL, D_863075C0);
    func_87F024CC();
    func_87F024F4(&MM_HOST->pool1488, MM_HOST->pool1488Slots, 4);
    func_863005B8();
    func_87F024F4(&MM_HOST->players, MM_HOST->playerSlots, 4);
    for (i = 0, player = D_863072F8; player < D_863072F8 + 4; i++, player++) {
        MM_HOST->playerSlots[i].data = player;
    }
    func_87F024F4(&MM_HOST->pool770, MM_HOST->pool770Slots, 4);
    func_87F0252C(D_863075C0, &MM_HOST->pool1ACC, MM_HOST->pool1ACCSlots, 3);
    func_863006F8();
    func_87F0252C(D_863075C0, &MM_HOST->pool1F84, MM_HOST->pool1F84Slots, 64);
    func_87F024F4(&MM_HOST->poolDB4, MM_HOST->poolDB4Slots, 4);
    for (i = 0; i < 4; i++) {
        MM_HOST->poolDB4Slots[i].data = &((Fragment51InitActorData *)MM_ADDR(0x13F8))[i];
    }
    func_87F024F4(&MM_HOST->pool8298, MM_HOST->pool8298Slots, 4);
    MM_HOST->auxDL = func_87F08E3C((void *)ResourceManager_GetTexture(151, 0), 0x0F000000);
    func_87F0D48C(&MM_HOST->glow, MM_HOST->session, 0);
    func_863048D4();
    func_86300120();
    ((Fragment51InitContext *)D_863075D8)->unk_8F54 = 0;
    func_86303C00(&((Fragment51InitConfig *)D_86307428)[((Fragment51InitContext *)D_863075D8)->config_index]);
    for (i = 0; i < 4; i++) {
        context = (Fragment51InitContext *)D_863075D8;
        ((Fragment51InitContext *)D_863075D8)->player_codes[i] = (*(u8 *)((u8 *)MM_HOST->session + 0x2182) & (1 << i) ? 6 : 2) + i;
    }
    func_86301E54();
    if (*(u8 *)((u8 *)MM_HOST->session + 0x2180) == 4) {
        func_86301E14();
        ((Fragment51InitContext *)D_863075D8)->state = 3;
        func_87F00688();
    }
}

// PORT: func_87F0277C is declared in port_types.h
void func_86302404(void) {
    s32 i;

    for (i = 0; i != 3; i += 1) {
        func_87F0277C(&MM_HOST->players);
        func_87F0277C(&MM_HOST->poolDB4);
        func_86305B44();
        func_87F0277C(&MM_HOST->pool8298);
        func_87F0277C(&MM_HOST->pool1F84);
    }
    func_87F0277C(&MM_HOST->pool770);
    func_87F0277C(&MM_HOST->pool1488);
}


extern Fragment51PlayerRecord D_863072F8[4];
extern void func_87F0C930(void *);
extern void Fragment64_StartPlayerPanel(void *, void *, s32, s32, s32, s32, s32);
extern s32 Fragment64_UpdateBounceAndConfirm(void *);
void Fragment51_UpdateResults(void) {
    s32 top_score;
    ((Fragment51ResultFrameContext *)D_863075D8)->result_frame = ((Fragment51ResultFrameContext *)D_863075D8)->result_frame + 1;
    if (((Fragment51ResultFrameContext *)D_863075D8)->result_frame == 8) {
        if (Fragment51_CountTopScorers(&top_score) < 4) {
            if ((*(u8 *)((u8 *)MM_HOST->session + 0x2180)) == 4) {
                func_87F0C930((u8 *)D_863075D8 + 0x38);
            } else {
                Fragment64_StartPlayerPanel(&MM_HOST->panel, MM_HOST->session, 4,
                              top_score == ((Fragment51PlayerRecord *)D_863072F8)[0].score,
                              top_score == ((Fragment51PlayerRecord *)D_863072F8)[1].score,
                              top_score == ((Fragment51PlayerRecord *)D_863072F8)[2].score,
                              top_score == ((Fragment51PlayerRecord *)D_863072F8)[3].score);
            }
        } else {
            if ((*(u8 *)((u8 *)MM_HOST->session + 0x2180)) == 4) {
                func_87F0C930((u8 *)D_863075D8 + 0x38);
            } else {
                Fragment64_StartPlayerPanel(&MM_HOST->panel, MM_HOST->session, 4, 0, 0, 0, 0);
            }
        }
    }
    if (Fragment64_UpdateBounceAndConfirm(&MM_HOST->panel) != 0) {
        if ((*(u8 *)((u8 *)MM_HOST->session + 0x2180)) == 1) {
            func_86300020(2);
        } else {
            *(s32 *)D_863075D8 = 6;
        }
    }
    func_86302404();
}

extern void func_87F06240(s32, s32, f32, f32, s32);
void func_86302634(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    s32 x;
    s32 y;

    if (arg0 < 10) {
        x = arg1 + arg3;
        y = arg2 + arg4;
        func_87F06240(x, y, 0.57f, 0.57f, arg0 % 10);
    } else {
        x = arg1 + arg5;
        y = arg2 + arg6;
        func_87F06240(x, y, 0.57f, 0.57f, arg0 / 10);
        func_87F06240(x + 13, y, 0.57f, 0.57f, arg0 % 10);
    }
}

/* mkdraft:func_8630271C begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_LoadBlock(u8 *arg0);
extern void func_87F061F0(void);
extern void func_87F06240(s32, s32, f32, f32, s32);


void func_8630271C(void) {
    u16 *p;
    f32 scale;
    f32 xa;
    s32 amount;
    f32 ya;
    f32 bx;
    f32 by;
    s32 second;
    // FAKE: ten unused words reserve the 0x90-byte frame; without them the
    // differ scores 490 (the spill slots of p, amount and first shift down).
    s32 pad[10];
    s32 first;

    if ((*(u8 *)((u8 *)MM_HOST->session + 0x2180)) != 4) {
        gSPDisplayList(D_800D0510++, D_80094E38);

        /* Four 0x6F-byte tiles from the box index stored at D_863075D8+0x8FDC. */
        p = (u16 *)ResourceManager_GetTexture(0x1B2, *(u8 *)((u8 *)D_863075D8 + 0x8FDC));
        Texture_LoadBlock((u8 *)p);
        scale = 0.8f;
        xa = (f32)p[0] * scale;
        if (xa > 0.0f) {
            bx = 0.5f;
        } else {
            bx = -0.5f;
        }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) {
            by = 0.5f;
        } else {
            by = -0.5f;
        }
        GfxRect_DrawTextured(0x1C, 0x10, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);

        p = (u16 *)ResourceManager_GetTexture(0x1B2, *(u8 *)((u8 *)D_863075D8 + 0x8FDD));
        Texture_LoadBlock((u8 *)p);
        xa = (f32)p[0] * scale;
        if (xa > 0.0f) {
            bx = 0.5f;
        } else {
            bx = -0.5f;
        }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) {
            by = 0.5f;
        } else {
            by = -0.5f;
        }
        GfxRect_DrawTextured(0x108, 0x10, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);

        p = (u16 *)ResourceManager_GetTexture(0x1B2, *(u8 *)((u8 *)D_863075D8 + 0x8FDE));
        Texture_LoadBlock((u8 *)p);
        xa = (f32)p[0] * scale;
        if (xa > 0.0f) {
            bx = 0.5f;
        } else {
            bx = -0.5f;
        }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) {
            by = 0.5f;
        } else {
            by = -0.5f;
        }
        GfxRect_DrawTextured(0x1C, 0xCB, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);

        p = (u16 *)ResourceManager_GetTexture(0x1B2, *(u8 *)((u8 *)D_863075D8 + 0x8FDF));
        Texture_LoadBlock((u8 *)p);
        xa = (f32)p[0] * scale;
        if (xa > 0.0f) {
            bx = 0.5f;
        } else {
            bx = -0.5f;
        }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) {
            by = 0.5f;
        } else {
            by = -0.5f;
        }
        GfxRect_DrawTextured(0x108, 0xCB, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);

        func_87F0D600(&MM_HOST->glow, 0, 0x1C, 0x10, scale, scale);
        func_87F0D600(&MM_HOST->glow, 1, 0x108, 0x10, scale, scale);
        func_87F0D600(&MM_HOST->glow, 2, 0x1C, 0xCB, scale, scale);
        func_87F0D600(&MM_HOST->glow, 3, 0x108, 0xCB, scale, scale);

        /* Number of columns of the tile grid that fit: (total + half a period - 1)
           over half a period, where both periods come from Display_GetRefreshRate. */
        first = Display_GetRefreshRate();
        second = Display_GetRefreshRate();
        amount = (*(s32 *)((u8 *)D_863075D8 + 0x8F30) + (first >> 1) - 1) / (second >> 1);
        func_87F061F0();

        gDPSetPrimColor(D_800D0510++, 0, 0, 0x37, 0xA0, 0xFF, 0xFF);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
        if (amount < 10) {
            func_87F06240(0x10D, 0x6C, 0.78f, 0.78f, amount % 10);
        } else {
            func_87F06240(0x104, 0x6C, 0.78f, 0.78f, amount / 10);
            func_87F06240(0x115, 0x6C, 0.78f, 0.78f, amount % 10);
        }

        gSPDisplayList(D_800D0510++, D_80094F50);
        func_87F061F0();
        gDPSetPrimColor(D_800D0510++, 0, 0, 0, 0, 0x9B, 0xFF);
        gDPSetEnvColor(D_800D0510++, 0xAA, 0xF5, 0xFF, 0xFF);
        func_86302634(*(s32 *)D_86307334, 0x1C, 0x10, 0x22, 2, 0x1C, 2);

        gDPSetPrimColor(D_800D0510++, 0, 0, 0, 0x64, 0, 0xFF);
        gDPSetEnvColor(D_800D0510++, 0xC8, 0xFF, 0x9B, 0xFF);
        func_86302634(D_86307380, 0x108, 0x10, -0x13, 2, -0xD, 2);

        gDPSetPrimColor(D_800D0510++, 0, 0, 0x78, 0, 0, 0xFF);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xA0, 0xBE, 0xFF);
        func_86302634(D_863073CC, 0x1C, 0xCB, 0x22, 2, 0x1C, 2);

        gDPSetPrimColor(D_800D0510++, 0, 0, 0xD2, 0x5A, 0, 0xFF);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0x8C, 0xFF);
        func_86302634(D_86307418, 0x108, 0xCB, -0x13, 2, -0xD, 2);
    }
}
/* mkdraft:func_8630271C end */

extern void BgStage_DrawFrame(void);
extern void GfxImage_ClearDepthRectangle(Gfx **, s32, s32, s32, s32);
// PORT: Geo_RenderRootNode is declared in 39C70.h
extern void func_87F0A5BC(void *);
extern void func_87F07FE8(void *);
extern void func_87F022F0(void);
extern void func_87F01D44(void);
extern void func_87F0C88C(void *);
extern s32 BgStage_AdvanceFrame(void);
extern u32 func_87F00930(void);
void Fragment51_DrawSceneFrame(void) {
    BgStage_DrawFrame();
    GfxImage_FillCurrent(&D_800D0510, 0xA655);
    GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 320, 240);
    if (func_87F00930() == 0) {
        GeoRender_AdvanceFrameCounter();
    }
    Geo_RenderRootNode(MM_HOST->scene);
    if (*(s32 *)D_863075D8 == 5) {
        func_8630271C();
        if ((*(s32 *)((u8 *)D_863075D8 + 0x8F2C)) >= 8) {
            func_87F0A5BC(&MM_HOST->panel);
        }
    } else {
        if (((*(s32 *)((u8 *)D_863075D8 + 0x8F54)) & 1) == 0) {
            func_8630271C();
        }
    }
    if (((*(s32 *)((u8 *)D_863075D8 + 0x8F54)) & 1) != 0) {
        func_87F07FE8(&MM_HOST->instructions);
    }
    if (((*(s32 *)((u8 *)D_863075D8 + 0x8F54)) & 2) != 0) {
        func_87F022F0();
    }
    if (func_87F00930() == 1) {
        func_87F01D44();
    }
    func_87F0C88C((u8 *)D_863075D8 + 0x38);
    BgStage_AdvanceFrame();
}

extern s32 func_87F08208(void *);
extern void StageContext_SetClearColor(s32);
extern void StageFade_StartFromTransparent(s32);
extern void Audio_FadeOutMusic(s32);
extern void Audio_PlayDefaultSound(s32);
extern void func_86300020(s32);
void func_86303110(void) {
    s32 temp_v0;

    func_863048A8();
    temp_v0 = func_87F08208(&MM_HOST->instructions);
    switch (temp_v0) {
    case 1:
        StageContext_SetClearColor(0xFFFF);
        StageFade_StartFromTransparent(0x14);
        *(s32 *)D_863075D8 = 2;
        Audio_FadeOutMusic(0x28);
        Audio_PlayDefaultSound(0xCF0B);
        break;
    case 2:
        func_86300020(0);
        Audio_PlayCue(3);
        break;
    }
}

extern void func_86306D3C(void);
void Fragment51_UpdateSpawnCount(void) {
    if (((Fragment51SpawnContext *)D_863075D8)->remaining_frames > 0) {
        ((Fragment51SpawnContext *)D_863075D8)->elapsed_frames += 1;
        if ((Display_GetRefreshRate() >> 1) * 3 < ((Fragment51SpawnContext *)D_863075D8)->elapsed_frames) {
            ((Fragment51SpawnContext *)D_863075D8)->desired_count += 1;
            if (((Fragment51SpawnContext *)D_863075D8)->desired_count >= 4) {
                ((Fragment51SpawnContext *)D_863075D8)->desired_count = 3;
            }
            ((Fragment51SpawnContext *)D_863075D8)->elapsed_frames = 0;
        }
        // PORT: the ball pool's in-use count lives in the host pool (was N64 offset 0xDB8, poolDB4.used)
        if (MM_HOST->poolDB4.used < ((Fragment51SpawnContext *)D_863075D8)->desired_count) {
            func_86306D3C();
        }
    }
}

extern void Audio_PlayDefaultSound(s32);
extern Fragment51PlayerRecord D_863072F8[4];
void Fragment51_UpdateRoundProgress(void) {
    Fragment51PlayerRecord *score_record;
    s32 i;
    s32 j;
    s32 count;
    score_record = (Fragment51PlayerRecord *)D_863072F8;
    switch (((Fragment51ProgressContext *)D_863075D8)->rule_mode) {
    case 0:
        for (i = 0; i < 4; i++, score_record++) {
            if (((Fragment51ProgressContext *)D_863075D8)->score_limit < score_record->score) {
                ((Fragment51ProgressContext *)D_863075D8)->result_frame = 0;
                ((Fragment51ProgressContext *)D_863075D8)->state = 5;
            }
        }
        break;
    case 1:
    case 2:
        ((Fragment51ProgressContext *)D_863075D8)->remaining_frames -= 1;
        if (((Fragment51ProgressContext *)D_863075D8)->remaining_frames < 0) {
            ((Fragment51ProgressContext *)D_863075D8)->remaining_frames = 0;
            ((Fragment51ProgressContext *)D_863075D8)->result_frame = 0;
            ((Fragment51ProgressContext *)D_863075D8)->state = 5;
        }
        for (j = 0; j < 4; j++, score_record++) {
            if (score_record->score >= ((Fragment51ProgressContext *)D_863075D8)->score_limit) {
                ((Fragment51ProgressContext *)D_863075D8)->result_frame = 0;
                ((Fragment51ProgressContext *)D_863075D8)->state = 5;
            }
        }
        if (((Fragment51ProgressContext *)D_863075D8)->remaining_frames % (Display_GetRefreshRate() >> 1) + 1 == (Display_GetRefreshRate() >> 1)) {
            count = (((Fragment51ProgressContext *)D_863075D8)->remaining_frames + (Display_GetRefreshRate() >> 1) - 1) / (Display_GetRefreshRate() >> 1);
            if (count == 0) Audio_PlayDefaultSound(0xCF06);
            else if (count < 4) Audio_PlayDefaultSound(0xCF00);
        }
        break;
    }
}

extern void func_86302404();
extern void Fragment51_UpdateSpawnCount();
extern void Fragment51_UpdateRoundProgress();
s32 Display_GetRefreshRate(void);
void Audio_RequestTempoRamp(u8 arg0);
void func_8630352C(void) {
    if ((*(s32 *)((u8 *)(D_863075D8) + (0x8F30))) < ((Display_GetRefreshRate() >> 1) * 0x1E)) {
        Audio_RequestTempoRamp(6U);
    }
    Fragment51_UpdateSpawnCount();
    func_86302404();
    Fragment51_UpdateRoundProgress();
    if (D_863072E8 != 4) {
loop_3:
        goto loop_3;
    }
}

extern u8 StageContext_GetFadeMode(void);
extern void StageFade_StartFromOpaque(s32);
extern void func_87F00688(void);
void func_863035B0(void) {
    func_863048A8();
    if (StageContext_GetFadeMode() == 1) {
        func_8630487C();
        func_86301E14();
        StageFade_StartFromOpaque(0x14);
        *(s32 *)D_863075D8 = 3;
        func_87F00688();
    }
}

extern s32 func_87F01A40(void);
extern u32 func_87F006AC(void);
extern void Audio_PlayMusic(s32);
// PORT: func_87F0277C is declared in port_types.h
extern void Audio_PlayDefaultSound(s32);
extern void func_86300020(s32 arg0);
void func_86303610(void) {
    s32 state;

    if (StageContext_GetFadeMode() == 0) {
        state = func_87F01A40();
    } else {
        state = 2;
    }
    switch (state) {
    case 0:
    case 2:
        if (func_87F006AC() == 1) {
            Audio_PlayDefaultSound(0x2F00);
        }
        if (func_87F006AC() == 2) {
            *(s32 *)D_863075D8 = 4;
            Audio_PlayDefaultSound(0x2F01);
            Audio_PlayMusic(0x23);
        }
        break;
    case 3:
        func_86300020(0);
        break;
    case 4:
        func_86300020(1);
        break;
    }
    func_87F0277C(&MM_HOST->players);
    func_87F0277C(&MM_HOST->pool770);
}

extern void func_87C037C0(void *, void *);
extern u32 func_87F00930(void);
extern s32 func_87F006BC(void);
extern s32 func_87F02104(void);
extern s32 func_87F0C6F4(void *);
void Fragment51_UpdateState(void) {
    func_87C037C0((u8 *)D_863075D8 + 0x8F5C, ((S1_GraphNode *)MM_HOST->scene)->unk_0C);
    if (func_87F00930() == 0) {
        func_87F006BC();
    }
    switch ((*(s32 *)((u8 *)D_863075D8 + 0))) {
    case 0:
        (*(s32 *)((u8 *)D_863075D8 + 0x8F54)) = 1;
        if (StageContext_GetFadeMode() == 0) {
            (*(s32 *)((u8 *)D_863075D8 + 0)) = 1;
        }
        break;
    case 1:
        func_86303110();
        break;
    case 2:
        func_863035B0();
        break;
    case 3:
        (*(s32 *)((u8 *)D_863075D8 + 0x8F54)) = 0;
        func_86303610();
        break;
    case 4:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            func_8630352C();
            break;
        case 3:
            func_86300020(0);
            break;
        case 4:
            func_86300020(1);
            break;
        }
        break;
    case 5:
        Fragment51_UpdateResults();
        break;
    case 6:
        (*(s32 *)((u8 *)D_863075D8 + 0x8F54)) = 2;
        switch (func_87F02104()) {
        case 1:
            StageContext_SetClearColor(0);
            (*(s32 *)((u8 *)D_863075D8 + 0)) = 7;
            (*(s32 *)((u8 *)D_863075D8 + 4)) = 0;
            StageFade_StartFromTransparent(10);
            break;
        case 2:
            func_86300020(0);
            break;
        case 3:
            func_86300020(1);
            break;
        }
        break;
    case 7:
        if (StageContext_GetFadeMode() == 1) {
            (*(s32 *)((u8 *)D_863075D8 + 0)) = (*(s32 *)((u8 *)D_863075D8 + 4));
            if ((*(s32 *)((u8 *)D_863075D8 + 0)) == 0) {
                func_86301E54();
                StageFade_StartFromOpaque(10);
            }
        }
        break;
    }
    func_87F0D5B8(&MM_HOST->glow);
    if (func_87F0C6F4((u8 *)D_863075D8 + 0x38) != 0) {
        (*(s32 *)((u8 *)D_863075D8 + 0x8F58)) = 3;
        (*(s32 *)((u8 *)D_863075D8 + 0)) = 8;
    }
}

extern void StageLoader_RunFrames(s32);
extern void StageFade_StartFromOpaque(s32);
void func_86303974(void) {
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(0xA);
    do {
        Game_ReadInputs();
        Fragment51_UpdateState();
        Fragment51_DrawSceneFrame();
    } while (*(s32 *)D_863075D8 != 8);
}

extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void Audio_HandleEngineCommand(u16);
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
extern void func_87F09EBC(void *, void *);
extern void func_87F06EAC(s32, void *, void *);
extern void func_87F061D0(void);
// PORT: StageContext_Activate is declared in port_types.h
extern void StageContext_Deactivate(void);
extern void func_80047610(void);
extern void func_8004C398(void);
extern s32 func_87F0F480(void *);
s32 Fragment51_Run(s32 arg0, void *arg1) {
    void *display; // PORT: a pointer (was 32-bit)
    ControllerState *controller;
    ControllerState *controllers_end;
    main_pool_push_state(0x4D59524D);
    D_863075D8 = &D_863075E0;
    MM_HOST->session = arg1;
    if (*(u8 *)((u8 *)MM_HOST->session + 0x2182) == 15) {
        *(s8 *)((u8 *)D_863075D8 + 0x8FE0) = 1;
    } else {
        *(s8 *)((u8 *)D_863075D8 + 0x8FE0) = *(s8 *)((u8 *)MM_HOST->session + 0x2181);
    }
    if (*(u8 *)((u8 *)MM_HOST->session + 0x2180) == 4) Audio_HandleEngineCommand(0xFFF);
    Gfx_InitDisplayListBuffers(0x20000, 0);
    display = StageContext_Allocate(0, 0, 2, 1, 2, 1);
    ResourceManager_Init(291);
    func_87F09EBC(&MM_HOST->panel, MM_HOST->session);
    func_87F06EAC(153, &MM_HOST->instructions, MM_HOST->session);
    ResourceManager_LoadTextureFile(260);
    ResourceManager_LoadTextureFile(147);
    ResourceManager_LoadTextureFile(307);
    ResourceManager_LoadTextureFile(151);
    ResourceManager_LoadTextureFile(434);
    ResourceManager_LoadTextureFile(415);
    func_87F061D0();
    Font_Init(MM_HOST->instructions.status | 8, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    controller = D_800CE060; controllers_end = &D_800CE060[4];
    do {
        Cont_EnableStickAsDpad(controller);
        controller++;
    } while (controller != controllers_end);
    Fragment51_InitScene();
    StageContext_Activate(display);
    func_86303974();
    StageContext_Deactivate();
    Cont_ResetInputModes();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x4D59524D);
    func_87F0F480(MM_HOST->session);
    Audio_HandleEngineCommand(0xFFE);
    return *(s32 *)((u8 *)D_863075D8 + 0x8F58);
}
