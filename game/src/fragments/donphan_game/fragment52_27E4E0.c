#include "global.h"
#include "fragment64_shared.h"
#include "controller.h" // PORT: D_800CE060 (was a local u8[])
#include "geo.h" // PORT: the render globals
#include "fragment52.h"
#include "8470.h"
#include "3FBE0.h"
#include "dp_intro.h"
#include "36300.h"
#include "fragments/minigame_physics_support/fragment65.h"
#include "3A00.h"
#include "39C70.h"
#include "BF50.h"
#include "audio_cue_dispatch.h"
#include "3280.h"
#include "7A50.h"
#include "65820.h"
#include "fragments/minigame_shared_library/fragment64.h"


// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8* Asset_LoadToSegment(s32, u8*, u8*, s32);
void Gfx_FreeDisplayListBuffers(void);
void Gfx_InitDisplayListBuffers(s32, s32);
s32 ModelAnim_HasCrossedFrame(void*, s16);
void ModelAnim_SetFrame(u8*, s16);
s32 ModelAnim_SetSpeed(u8*, s32);
void Cont_ResetInputModes(void);
// PORT: StageContext_Activate is declared in port_types.h
void StageContext_Deactivate(void);
void Audio_HandleEngineCommand(u16);
u8* Font_Init(s32, s32);
void func_80047610(void);
// PORT: ResourceManager_Init is declared in port_types.h
void func_8004C398(void);
s32 ResourceManager_LoadTextureFile(s32);
void func_864081E8(void);
void func_87F061D0(void);
void func_87F0CB24(void);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h



void func_86400020(void) {
}

void func_86400028(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        DonphanWall *wall = &D_86409688[i];
        f32 *from = &D_86409668[wall->from * 2];
        f32 *to = &D_86409668[wall->to * 2];

        wall->delta[0] = to[0] - from[0];
        wall->delta[1] = to[1] - from[1];
        func_87D00648(wall->normal, from, to);
        func_87D0059C(wall->normal, &wall->normal[1]);
    }
    for (i = 0; i < 4; i++) {
        DonphanPost *post = &D_864096E8[i];

        post->pos[0] = D_86409668[post->index * 2];
        post->pos[1] = D_86409668[post->index * 2 + 1];
        func_87D0059C(&post->pos[0], &post->pos[1]);
    }
}

extern f32 func_87D00720(void *, void *, void *, f32 *, f32 *);
extern s32 func_87D00670(void *, void *, f32 *, void *, void *, f32 *);

s32 func_86400114(void *arg0, f32 arg1, void *arg2, void *arg3, void *arg4, f32 *arg5) {
    f32 sp30[2];
    f32 sp2C;
    s32 sp28;
    f32 sp24;
    f32 sp20;

    sp28 = 0;
    func_87D00720(arg0, arg2, arg3, sp30, &sp2C);
    if ((sp2C < arg1) &&
        (func_87D00670(arg0, arg4, &sp24, arg2, arg3, &sp20) != 0) &&
        (sp20 >= 0.0f) && (sp20 <= 1.0f)) {
        *arg5 = arg1 - sp2C;
        sp28 = 1;
    }
    return sp28;
}

/* mkdraft:func_864001E0 begin */
s32 func_864001E0(f32 *arg0, f32 arg1, f32 *arg2, f32 *arg3, f32 *arg4, f32 *arg5) {
    f32 normal_x;
    f32 normal_y;
    f32 delta_y;
    f32 distance;
    f32 delta_x;
    s32 within_radius;

    within_radius = 0;
    arg4[0] = arg0[0] - arg2[0];
    delta_x = arg4[0];
    arg4[1] = arg0[1] - arg2[1];
    delta_y = arg4[1];
    distance = sqrtf((delta_x * delta_x) + (delta_y * delta_y));
    if (distance < arg1) {
        if (distance == 0.0f) {
            arg4[0] = arg3[0];
            arg4[1] = arg3[1];
        } else {
            arg4[0] = delta_x / distance;
            arg4[1] = delta_y / distance;
        }
        normal_y = arg4[1];
        if (((normal_y * arg3[1]) + (arg3[0] * arg4[0])) >= 0.0f) {
            *arg5 = arg1 - distance;
        } else {
            // The retail routine writes the normal back unchanged on this path.
            normal_x = arg4[0];
            arg4[0] = normal_x;
            arg4[1] = normal_y;
            *arg5 = arg1 + distance;
        }
        within_radius = 1;
    }
    return within_radius;
}
/* mkdraft:func_864001E0 end */

/* PORT: func_87F026E8 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
extern void *D_87F119DC;

/* Per-frame update callback of the D_87F119DC node (registered through
 * func_87F025B8 in func_86400804; the fragment 64 walker invokes it at
 * node offset 8 and increments the 0x1C counter it tests here):
 * position (0x48/0x4C/0x50) += velocity (0x10/0x14/0x18); scale
 * (0x54/0x58/0x5C) *= growth factor, where flag 0x10000000 in word 0xC
 * selects D_86409990 (35/33, 1.0606060f) over D_86409994 (1.05f);
 * velocity decays, x/z (0x10/0x18) *= D_86409998 (0.8f) and y (0x14) *=
 * D_8640999C (0.95f); s16 0x46 += 0xFF (255); once the walker's counter
 * at 0x1C reaches the rounded 10Hz frame count ((f32)Display_GetRefreshRate() /
 * 60.0f * 6.0f; Display_GetRefreshRate returns 50 or 60 from osTvType), hands the
 * node to func_87F026E8(D_87F119D8, D_87F119DC) - the same dequeue call
 * as func_8630421C in fragment 51. */
void func_864002CC(void) {
    f32 var_fv0;
    f32 var_fv1;
    s32 var_a0;

    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y += ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z += ((MinigameModelSlot *)D_87F119DC)->unk_10.z;
    var_fv0 = (((MinigameModelSlot *)D_87F119DC)->flags & 0x10000000) ? 1.06f : 1.05f;
    var_fv1 = 0.8f;
    if (var_fv1 == var_fv1) {} // FAKE: fully-DCE'd self-compare (nothing reaches the ROM - not original karodo); the dead compare still mentions var_fv1 in uopt's FPR walk, demoting it behind var_fv0 (f0) so var_fv1 takes f2
    ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x = ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x * var_fv0;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y * var_fv0;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z = ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z * var_fv0;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.x = ((MinigameModelSlot *)D_87F119DC)->unk_10.x * var_fv1;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.y = ((MinigameModelSlot *)D_87F119DC)->unk_10.y * 0.95f;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.z = ((MinigameModelSlot *)D_87F119DC)->unk_10.z * var_fv1;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_01E.z = ((MinigameModelSlot *)D_87F119DC)->model.unk_01E.z + 0xFF;
    if ((((f32)Display_GetRefreshRate() / 60.0f) * 6.0f) >= 0.0f) {
        var_a0 = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 6.0f) + 0.5f);
    } else {
        var_a0 = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 6.0f) - 0.5f);
    }
    if (((MinigameModelSlot *)D_87F119DC)->frames >= var_a0) {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void *Texture_GetData(void *);
extern void GeoRender_ApplyMaterialState(void);
extern Gfx *D_800D0510;
/* Draws one HUD-style quad: picks a palette entry from D_86409718 and a colour from the
 * object's flags at 0xC, fades it out by the rounded 10Hz frame count, then queues
 * pipe-sync / env-colour / segment / display-list into D_800D0510 and flushes. */


void func_864004B4(s32 arg0, s32 arg1) {
    MinigameModelSlot *obj;
    f32 alpha;
    u8 r;
    u8 g;
    u8 b;
    u8 idx;
    if (arg0 != 5) {
        return;
    }
    obj = (MinigameModelSlot *)D_8009491C->unk_000.unk_14;
    idx = D_86409718[(obj->frames % 16) / 2];
    alpha = 255.0f; alpha -= (255.0f * (f32)obj->frames) / (f32)((((f32)Display_GetRefreshRate() / 60.0f) * 6.0f) >= 0.0f ? (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 6.0f) + 0.5f) : (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 6.0f) - 0.5f));
    if (obj->flags & 0x01000000) {
        r = 0x8C;
        g = 0x8C;
        b = 0xC8;
    } else if (obj->flags & 0x02000000) {
        r = 0x8C;
        g = 0xC8;
        b = 0x8C;
    } else if (obj->flags & 0x04000000) {
        r = 0xDC;
        g = 0x8C;
        b = 0x8C;
    } else if (obj->flags & 0x08000000) {
        r = 0xDC;
        g = 0x8C;
        b = 0x8C;
    } else {
        r = 0xC8;
        g = 0xAA;
        b = 0x82;
    }
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, r, g, b, alpha);
    gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(0x9F, idx)));
    gSPDisplayList(D_800D0510++, D_864098C0);
    GeoRender_ApplyMaterialState();
}

extern void func_87F05FB0(f32 out[4][4], f32 basis[4][4], f32 *pos, u16 *angles, void *arg4);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_328C20.c
void func_864007B8(s32 arg0, S1_unk_D_86002F58_004_000 *arg1) {
    if (arg0 == 2) {
        func_87F05FB0(&arg1->unk_060, D_80094908->unk_60.mtxf.mf, &arg1->unk_024, &arg1->unk_01E, &arg1->unk_030);
    }
}

extern void GeoNode_SetCallback(void *, void *, void *);
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
// PORT: D_86416C00 is declared in a header
void func_86400804(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, s32 arg7) {
    MinigameModelSlot *object;
    // karodo: unused declaration. IDO reserves its home slot at 0x30(sp), which keeps the
    // spilled object+0x24 common subexpression at 0x24(sp) as in the original frame layout.
    u8 *sp30;
    u32 sp2C;
    s32 var_v1;

    object = func_87F025B8((&D_86416C00->pool3), (void *)func_864002CC);
    if (object != NULL) {
        GeoNode_SetCallback(((u8 *)&object->model), (void *)func_864007B8, object);
        ModelRenderer_ClearDisplayObject(((u8 *)&object->model));
        Model_InitDisplayObject(((u8 *)&object->model), 0, -1, D_86416C00->geo7B8);
        *(u8 *)&object->model.unk_000.unk_02 |= 0x10;
        sp2C = Math_NextLcg();
        if ((((f32)Display_GetRefreshRate() / 60.0f) * 6.0f) >= 0.0f) {
            var_v1 = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 6.0f) + 0.5f);
        } else {
            var_v1 = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 6.0f) - 0.5f);
        }
        *(u32 *)&object->frames = sp2C % (u32)((var_v1 >> 2) + 1);
        *(f32 *)&object->model.unk_024.x = arg0;
        *(f32 *)&object->model.unk_024.y = arg1;
        *(f32 *)&object->model.unk_024.z = arg2;
        *(f32 *)&object->model.unk_030.x = arg3;
        *(f32 *)&object->model.unk_030.y = arg3;
        *(f32 *)&object->model.unk_030.z = arg3;
        *(f32 *)&object->unk_10.x = arg4;
        *(f32 *)&object->unk_10.y = arg5;
        *(f32 *)&object->unk_10.z = arg6;
        *(s32 *)&object->flags = *(s32 *)&object->flags | arg7;
    }
}

/* mkdraft:func_864009D4 begin */
/* PORT: func_87F026E8 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
extern void *D_87F119DC;
// PORT: D_86416C00 is declared in a header

// Per-frame callback of the D_87F119DC effect node. func_864012A0 registers it
// through func_87F025B8((&D_86416C00->pool2), func_864009D4) and sets the fields
// read here: word 0xC = 0x10000000, counter 0x1C = 0, position 0x48/0x4C/0x50 =
// its three f32 arguments, scale 0x54/0x58/0x5C = 2.5f, velocity 0x10/0x14/0x18
// = 0.0f, and the u8 at (*(node + 0x20)) + 4.
//
// Position 0x48/0x4C/0x50 += velocity 0x10/0x14/0x18, velocity *= 0.95f, and the
// s32 addressed by node + 0x20 is incremented. Word 0xC selects one of three
// stages; each compares the frame counter at 0x1C (incremented by the walker
// that invokes the callback - func_864002CC reads the same counter) against a
// frame count scaled from 60 Hz, then zeroes 0x1C:
//   bit28 set (by func_864012A0): 5 frames, clear bit28, set bit29;
//   bit28 and bit30 clear (the only arm left for bit29): 175 frames, clear
//     bit29, set bit30;
//   bit30 set: 10 frames, then decrement the s32 at 0x4BC8 of record
//     (*(u8 *) (node + 0x20) + 4) in the ((u8 *)D_86416C00) + 0x8000 array of 0x5C-byte
//     records, and hand the node to func_87F026E8(D_87F119D8, D_87F119DC).
// The frame count is ((f32)Display_GetRefreshRate() / 60.0f) * N and Display_GetRefreshRate
// returns 50 or 60 from osTvType, so N is a 60 Hz frame count scaled to the
// console's refresh rate; func_864002CC converts the same way.


void func_864009D4(void) {
    s32 *counter;
    u8 *entry;
    s32 state;
    s32 threshold;

    counter = ((MinigameModelSlot *)D_87F119DC)->data;
    *counter += 1;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y += ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z += ((MinigameModelSlot *)D_87F119DC)->unk_10.z;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.x *= 0.95f;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.y *= 0.95f;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.z *= 0.95f;
    state = ((MinigameModelSlot *)D_87F119DC)->flags;
    if (state & 0x10000000) {
        if ((((f32)Display_GetRefreshRate() / 60.0f) * 5.0f) >= 0.0f) {
            threshold = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 5.0f) + 0.5f);
        } else {
            threshold = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 5.0f) - 0.5f);
        }
        if (((MinigameModelSlot *)D_87F119DC)->frames >= threshold) {
            ((MinigameModelSlot *)D_87F119DC)->flags &= 0xEFFFFFFF;
            ((MinigameModelSlot *)D_87F119DC)->flags |= 0x20000000;
            ((MinigameModelSlot *)D_87F119DC)->frames = 0;
        }
    } else if (state & 0x40000000) {
        if ((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) >= 0.0f) {
            threshold = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) + 0.5f);
        } else {
            threshold = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) - 0.5f);
        }
        if (((MinigameModelSlot *)D_87F119DC)->frames >= threshold) {
            entry = D_86416C00->records[*(u8 *)((u8 *)counter + 4)];
            *(s32 *)(entry + 0x3C) -= 1;
            func_87F026E8(D_87F119D8, D_87F119DC);
        }
    } else {
        if ((((f32)Display_GetRefreshRate() / 60.0f) * 175.0f) >= 0.0f) {
            threshold = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 175.0f) + 0.5f);
        } else {
            threshold = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 175.0f) - 0.5f);
        }
        if (((MinigameModelSlot *)D_87F119DC)->frames >= threshold) {
            ((MinigameModelSlot *)D_87F119DC)->flags &= 0xDFFFFFFF;
            ((MinigameModelSlot *)D_87F119DC)->flags |= 0x40000000;
            ((MinigameModelSlot *)D_87F119DC)->frames = 0;
        }
    }
}
/* mkdraft:func_864009D4 end */

extern float sqrtf(float value);
// PORT: D_86416C00 is declared in a header
extern void GeoRender_ApplyMaterialState(void);
extern u8 D_864095D0;


void func_86400DDC(s32 arg0, s32 arg1)
{
  u8 level;
  MinigameModelSlot *model;
  u8 *child;
  u8 alpha;
  u8 *colors;
  u8 *env_colors;
  // Never read. Its presence alone moves the "segment" Gfx pointer from
  // 0x1c(sp) to the retail 0x18(sp).
  s32 random;
  if (arg0 == 5)
  {
    model = (MinigameModelSlot *) D_8009491C->unk_000.unk_14;
    child = model->data;
    alpha = (&D_86409720)[(*((s32 *) child)) & 0xF];
    level = child[4];
    colors = (&D_864095D0) + ((level << 2) << 1);
    env_colors = colors + 4;
    if (model->flags & 0x10000000)
    {
      level = (u8) ((200.0f * ((f32) model->frames)) / ((f32) (((((((f32) Display_GetRefreshRate()) / 60.0f) * 5.0f) >= 0.0f) ? (s32) (((((f32) Display_GetRefreshRate()) / 60.0f) * 5.0f) + 0.5f) : (s32) (((((f32) Display_GetRefreshRate()) / 60.0f) * 5.0f) - 0.5f)))));
      // FAKE: empty loop, nothing reaches the ROM. Deleting it makes the differ
      // score 295 instead of 0 (it only shifts IDO's statement numbering).
      do
      {
      }
      while (0);
    }
    else
      if (model->flags & 0x40000000)
    {
      level = (u8) (200.0f - ((200.0f * ((f32) model->frames)) / ((f32) (((((((f32) Display_GetRefreshRate()) / 60.0f) * 10.0f) >= 0.0f) ? (s32) (((((f32) Display_GetRefreshRate()) / 60.0f) * 10.0f) + 0.5f) : (s32) (((((f32) Display_GetRefreshRate()) / 60.0f) * 10.0f) - 0.5f))))));
    }
    else
    {
      level = 200;
    }
    {
      Gfx *_g = (Gfx *) ((*((Gfx **) (&D_800D0510)))++);
      _g->words.w0 = (unsigned int) ((((unsigned int) 0xe7) & ((0x01 << 8) - 1)) << 24);
      _g->words.w1 = 0;
    }
    ;
    {
      Gfx *_g = (Gfx *) ((*((Gfx **) (&D_800D0510)))++);
      _g->words.w0 = ((unsigned int) ((((unsigned int) 0xfc) & ((0x01 << 8) - 1)) << 24)) | ((unsigned int) ((((unsigned int) ((((((unsigned int) ((((unsigned int) 3) & ((0x01 << 4) - 1)) << 20)) | ((unsigned int) ((((unsigned int) 1) & ((0x01 << 5) - 1)) << 15))) | ((unsigned int) ((((unsigned int) 5) & ((0x01 << 3) - 1)) << 12))) | ((unsigned int) ((((unsigned int) 1) & ((0x01 << 3) - 1)) << 9))) | (((unsigned int) ((((unsigned int) 15) & ((0x01 << 4) - 1)) << 5)) | ((unsigned int) ((((unsigned int) 31) & ((0x01 << 5) - 1)) << 0))))) & ((0x01 << 24) - 1)) << 0)); _g->words.w1 = (unsigned int) ((((((unsigned int) ((((unsigned int) 5) & ((0x01 << 4) - 1)) << 28)) | ((unsigned int) ((float) ((((unsigned int) 5) & ((0x01 << 3) - 1)) << 15)))) | ((unsigned int) ((((unsigned int) 7) & ((0x01 << 3) - 1)) << 12))) | ((unsigned int) ((((unsigned int) 7) & ((0x01 << 3) - 1)) << 9))) | (((((((unsigned int) ((((unsigned int) 15) & ((0x01 << 4) - 1)) << 24)) | ((unsigned int) ((((unsigned int) 7) & ((0x01 << 3) - 1)) << 21))) | ((unsigned int) ((((unsigned int) 7) & ((0x01 << 3) - 1)) << 18))) | ((unsigned int) ((((unsigned int) 0) & ((0x01 << 3) - 1)) << 6))) | ((unsigned int) ((((unsigned int) 7) & ((0x01 << 3) - 1)) << 3))) | ((unsigned int) ((((unsigned int) 0) & ((0x01 << 3) - 1)) << 0))));
    }
    ;
    {
      Gfx *_g = (Gfx *) ((*((Gfx **) (&D_800D0510)))++);
      _g->words.w0 = (((unsigned int) ((((unsigned int) 0xfa) & ((0x01 << 8) - 1)) << 24)) | ((unsigned int) ((((unsigned int) 0) & ((0x01 << 8) - 1)) << 8))) | ((unsigned int) ((((unsigned int) 0) & ((0x01 << 8) - 1)) << 0));
      _g->words.w1 = ((((unsigned int) ((((unsigned int) colors[1]) & ((0x01 << 8) - 1)) << 16)) | ((unsigned int) ((((unsigned int) colors[2]) & ((0x01 << 8) - 1)) << 8))) | ((unsigned int) ((((unsigned int) level) & ((0x01 << 8) - 1)) << 0))) | ((unsigned int) ((((unsigned int) colors[0]) & ((0x01 << 8) - 1)) << 24));
    }
    ;
    {
      Gfx *_g = (Gfx *) ((*((Gfx **) (&D_800D0510)))++);
      _g->words.w0 = (unsigned int) ((((unsigned int) 0xfb) & ((0x01 << 8) - 1)) << 24);
      _g->words.w1 = ((((unsigned int) ((((unsigned int) env_colors[1]) & ((0x01 << 8) - 1)) << 16)) | ((unsigned int) ((((unsigned int) env_colors[2]) & ((0x01 << 8) - 1)) << 8))) | ((unsigned int) ((((unsigned int) level) & ((0x01 << 8) - 1)) << 0))) | ((unsigned int) ((((unsigned int) env_colors[0]) & ((0x01 << 8) - 1)) << 24));
    }
    ;
    gSPSegment(D_800D0510++, 0xF, Texture_GetData(ResourceManager_GetTexture(0x96, alpha) /* PORT: an extra argument dropped */)); /* PORT: was a hand-built segment word storing a (u32) host pointer */
    gSPDisplayList(D_800D0510++, D_86416C00->displayList);
    GeoRender_ApplyMaterialState();
  }
}

// PORT: D_86416C00 is declared in a header
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
void func_864012A0(void *arg0, f32 arg1, f32 arg2, f32 arg3) {
    MinigameModelSlot *object;
    u8 *child;
    u8 *base;

    object = func_87F025B8((&D_86416C00->pool2), (void *)func_864009D4);
    if (object != 0) {
        child = *(u8 **)&object->data;
        *(u8 **)&object->model.unk_000.unk_14 = object;
        base = ((u8 *)&object->model);
        ModelRenderer_ClearDisplayObject(base);
        Model_InitDisplayObject(base, 0, -1, D_86416C00->geo7B4);
        *(s32 *)&object->flags |= 0x10000000;
        *(s32 *)&object->frames = 0;
        *(f32 *)&object->model.unk_024.x = arg1;
        *(f32 *)&object->model.unk_024.y = arg2;
        *(f32 *)&object->model.unk_024.z = arg3;
        *(s16 *)&object->model.unk_01E.x = -0x4000;
        *(f32 *)&object->model.unk_030.x = 2.5f;
        *(f32 *)&object->model.unk_030.y = 2.5f;
        *(f32 *)&object->model.unk_030.z = 2.5f;
        *(f32 *)&object->unk_10.x = 0.0f;
        *(f32 *)&object->unk_10.y = 0.0f;
        *(f32 *)&object->unk_10.z = 0.0f;
        *(s32 *)(child + 0x00) = 0;
        *(u8 *)(child + 0x04) = *(s32 *)((u8 *)arg0 + 0x00);
        *(u8 *)(child + 0x05) = *(s32 *)((u8 *)arg0 + 0x0C);
        *(u8 *)(child + 0x06) = *(s32 *)((u8 *)arg0 + 0x04);
    }
}
void func_864012A0_padding(void) {
}

/* mkdraft:func_864013A8 begin */


// PORT: D_86416C00 is declared in a header

// Frame update for the node in arg0. arg0+0x1C takes the TV refresh rate
// (Display_GetRefreshRate returns 50 or 60) as ((f32)refresh / 60.0f) * 2.0f, rounded to
// s32, times 1 - arg1's 0x18 float / the f32 at D_86416C00; 0x10000000 is then
// ORed into arg0+0xC. When arg2 is non-NULL, bit 18 of the 0x0C word (the sign
// of the word shifted left 13) selects the -0.1 decay of arg0+0x10 and
// arg0+0x18 over copying arg2's floats at 0 and 4 into them and arg2's 0x8
// halfword into the f32 at arg1+0x48.


void func_864013A8(MinigameModelSlot *arg0, unk_func_864013A8 *arg1, const DonphanBounce *arg2) {
    f32 rate = 2.0f;
    s32 value;
    if ((((f32)Display_GetRefreshRate() / 60.0f) * rate) >= 0.0f) {
        value = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * rate) + 0.5f);
    } else {
        value = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * rate) - 0.5f); } *(s32 *)&arg0->frames = (s32)((f32)value * (1.0f - arg1->unk_18 / D_86416C00->unk_00)); // FAKE: this store shares a line with the else assignment and its closing brace; IDO's local scheduler breaks the load-order tie by source line, and splitting them schedules the arg1 spill reload ahead of the D_86416C00 pointer load. diff score 60 without it.
    *(s32 *)&arg0->flags |= 0x10000000;
    if (arg2 != NULL) {
        if ((*(s32 *)&arg0->flags << 13) < 0) {
            *(f32 *)&arg0->unk_10.x *= -0.1f;
            *(f32 *)&arg0->unk_10.z *= -0.1f;
        } else {
            arg1->unk_48 = (f32)arg2->power;
            *(f32 *)&arg0->unk_10.x = arg2->x;
            *(f32 *)&arg0->unk_10.z = arg2->z;
        }
    }
}
/* mkdraft:func_864013A8 end */


void func_86401550(void) {
    MinigameModelSlot *state;
    u8 *entry;
    u8 *entry2;
    f32 sp94[2];
    s32 j;
    f32 sp8C;
    s32 i;
    s32 k;
    u8 *child;
    f32 sp78[2];

    state = D_86416C00->slots1;
    for (i = 0; i != 4; i++) {
        child = *(u8 **)&state->data;
        for (j = 0; j < 4; j++) {
            const DonphanWall *wall = &D_86409688[j];

            sp94[0] = *(f32 *)&state->model.unk_024.x;
            sp94[1] = *(f32 *)&state->model.unk_024.z;
            if (func_86400114(sp94, 23.2f, &D_86409668[wall->from * 2], (void *)wall->delta, (void *)wall->normal, &sp8C) != 0) {
                *(f32 *)&state->model.unk_024.x += wall->normal[0] * sp8C;
                *(f32 *)&state->model.unk_024.z += wall->normal[1] * sp8C;
                if (wall->normal[1] * *(f32 *)&state->unk_10.z + *(f32 *)&state->unk_10.x * wall->normal[0] < 0.0f) {
                    func_864013A8(state, child, wall->bounce);
                    *(s32 *)&state->flags |= 0x04000000;
                }
            }
        }
        for (j = 0; j < 4; j++) {
            const DonphanPost *post = &D_864096E8[j];

            sp94[0] = *(f32 *)&state->model.unk_024.x;
            sp94[1] = *(f32 *)&state->model.unk_024.z;
            if (func_864001E0(sp94, 23.2f, &D_86409668[post->index * 2], (f32 *)post->pos, sp78, &sp8C) != 0) {
                *(f32 *)&state->model.unk_024.x += sp78[0] * sp8C;
                *(f32 *)&state->model.unk_024.z += sp78[1] * sp8C;
            }
        }
        if (*(f32 *)&state->model.unk_024.x < -309.8f) {
            *(f32 *)&state->model.unk_024.x = -309.8f;
            if (*(f32 *)&state->unk_10.x < 0.0f) {
                func_864013A8(state, child, &D_864095F8[1]);
            }
        }
        if (309.8f < *(f32 *)&state->model.unk_024.x) {
            *(f32 *)&state->model.unk_024.x = 309.8f;
            if (*(f32 *)&state->unk_10.x * -1.0f < 0.0f) {
                func_864013A8(state, child, &D_864095F8[3]);
            }
        }
        if (*(f32 *)&state->model.unk_024.z < -254.3f) {
            *(f32 *)&state->model.unk_024.z = -254.3f;
            if (*(f32 *)&state->unk_10.z < 0.0f) {
                func_864013A8(state, child, &D_864095F8[0]);
            }
        }
        if (254.3f < *(f32 *)&state->model.unk_024.z) {
            *(f32 *)&state->model.unk_024.z = 254.3f;
            // FAKE: the trailing x * 0.0f folds to 0.0f, so the test is unchanged; the second
            // reference makes uopt share the 0x18 load in temp-pool $f8 and keeps -1.0f as
            // mul.s's fs operand. Without it the whole function scores 10 with only that
            // mul.s's operands swapped.
            if (-1.0f * *(f32 *)&state->unk_10.z < *(f32 *)&state->unk_10.z * 0.0f) {
                func_864013A8(state, child, &D_864095F8[2]);
            }
        }
        state++;
    }
}

extern void Audio_PlaySoundForPlayer(s32, u8, void *);
void func_864018B0(MinigameModelSlot *arg0, u8 *arg1) {
    if (!(*(s32 *)&arg0->flags & 0x20000000)) {
        *(s32 *)(arg1 + 0x38) = 0x14;
        *(f32 *)(arg1 + 0x1C) = 0.0f;
        *(s32 *)&arg0->flags |= 0x20000000;
        *(f32 *)&arg0->unk_10.y = 46.4f;
        Audio_PlaySoundForPlayer(0x5F03, *(u8 *)(arg1 + 3), arg1 + 0x58);
    }
}

extern f32 sqrtf(f32);
// PORT: D_86416C00 is declared in a header


void func_86401920(MinigameModelSlot *arg0, MinigameModelSlot *arg1) {
    Vec3f v;
    f32 dist;
    f32 diff;
    u8 *pa;
    u8 *pb;

    v.x = *(f32 *)&arg1->model.unk_024.x - *(f32 *)&arg0->model.unk_024.x;
    v.y = *(f32 *)&arg1->model.unk_024.y - *(f32 *)&arg0->model.unk_024.y;
    v.z = *(f32 *)&arg1->model.unk_024.z - *(f32 *)&arg0->model.unk_024.z;
    dist = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (dist < 46.4f) {
        diff = 46.4f - dist;
        pa = *(u8 **)&arg0->data;
        pb = *(u8 **)&arg1->data;
        if (dist > 0.0f) {
            v.x = v.x / dist;
            v.y = v.y / dist;
            v.z = v.z / dist;
        } else {
            v.x = 2.0f * (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) - 1.0f;
            v.y = 2.0f * (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) - 1.0f;
            v.z = 2.0f * (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) - 1.0f;
            func_87D005E8(&v.x, &v.y, &v.z);
        }
        *(f32 *)(pa + 0x2C) = *(f32 *)(pa + 0x2C) + (-v.x * diff * 0.5f);
        *(f32 *)(pa + 0x30) = *(f32 *)(pa + 0x30) + (-v.y * diff * 0.5f);
        *(f32 *)(pa + 0x34) = *(f32 *)(pa + 0x34) + (-v.z * diff * 0.5f);
        *(f32 *)(pb + 0x2C) = *(f32 *)(pb + 0x2C) + (v.x * diff * 0.5f);
        *(f32 *)(pb + 0x30) = *(f32 *)(pb + 0x30) + (v.y * diff * 0.5f);
        *(f32 *)(pb + 0x34) = *(f32 *)(pb + 0x34) + (v.z * (46.4f - dist) * 0.5f);
        if ((D_86416C00->unk_00 * 0.9f * 0.5f < *(f32 *)(pa + 0x1C)) && ((*(f32 *)&arg0->unk_10.z * v.y) + (*(f32 *)&arg0->unk_10.x * v.x) >= 0.0f) && (*(f32 *)(pb + 0x1C) < (D_86416C00->unk_00 * 0.9f * 0.5f))) {
            func_864018B0(arg1, pb);
        }
        if ((D_86416C00->unk_00 * 0.9f * 0.5f < *(f32 *)(pb + 0x1C)) && ((*(f32 *)&arg1->unk_10.z * -v.y) + (*(f32 *)&arg1->unk_10.x * -v.x) >= 0.0f) && (*(f32 *)(pa + 0x1C) < (D_86416C00->unk_00 * 0.9f * 0.5f))) {
            func_864018B0(arg0, pa);
        }
        if ((*(s32 *)&arg0->flags & 0x80000000) && !(*(s32 *)&arg1->flags & 0x80000000)) {
            *(f32 *)&arg0->unk_10.y = 34.800003f;
        }
        if ((*(s32 *)&arg1->flags & 0x80000000) && !(*(s32 *)&arg0->flags & 0x80000000)) {
            *(f32 *)&arg1->unk_10.y = 34.800003f;
        }
    }
}

// PORT: D_86416C00 is declared in a header
void func_86401D1C(void) {
    MinigameModelSlot *slots = D_86416C00->slots1;
    s32 i;
    s32 j;

    for (i = 0; i != 3; i++) {
        for (j = i + 1; j < 4; j++) {
            func_86401920(&slots[i], &slots[j]);
        }
    }
}

/* mkdraft:func_86401DBC begin */
// PORT: D_86416C00 is declared in a header

void func_86401DBC(MinigameModelSlot *arg0, u8 *arg1, f32 arg2) {
    s32 flags;
    f32 scale;
    f32 random;
    s32 mask;
    if (*(f32 *)&arg0->model.unk_024.y <= 0.0f) {
        if (D_86416C00->unk_00 * (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) < arg2) {
            mask = 0x10000000;
            if (*(u32 *)&arg0->flags & 0x01000000) {
                flags = 0x01000000 << *(s32 *)((u8 *)arg1 + 0);
            } else {
                flags = mask;
            }
            if (*(u32 *)&arg0->flags & 0x80000000) {
                scale = 1.0f;
            } else if (*(f32 *)((u8 *)arg1 + 0x1C) > 0.0f) {
                scale = 1.5f;
            } else {
                scale = 0.75f;
            }
            random = Port_IdoU32ToF32(Math_NextLcg());
            scale *= (random / 4294967296.0f) + 0.5f;
            func_86400804(
                *(f32 *)&arg0->model.unk_024.x,
                *(f32 *)&arg0->model.unk_024.y,
                *(f32 *)&arg0->model.unk_024.z,
                scale,
                -*(f32 *)&arg0->unk_10.x * arg2,
                5.0f,
                -*(f32 *)&arg0->unk_10.z * arg2,
                flags
            );
        }
    }
}
/* mkdraft:func_86401DBC end */

s32 func_86401F60(MinigameModelSlot *arg0) {
    f32 temp_fv0;
    f32 temp_fv1;
    s32 var_v1;

    temp_fv0 = *(f32 *)&arg0->model.unk_024.x;
    var_v1 = 0;
    if (*(f32 *)&arg0->model.unk_024.x <= -309.8f) {
        var_v1 = 0x200;
    }
    if (309.8f <= *(f32 *)&arg0->model.unk_024.x) {
        var_v1 = (var_v1 | 0x100) & 0xFFFF;
    }
    temp_fv1 = *(f32 *)&arg0->model.unk_024.z;
    if (temp_fv1 <= -254.3f) {
        var_v1 = (var_v1 | 0x800) & 0xFFFF;
    }
    if (254.3f <= temp_fv1) {
        var_v1 = (var_v1 | 0x400) & 0xFFFF;
    }
    if ((*(f32 *)&arg0->model.unk_024.x <= -148.0f) &&
        (-171.2f <= *(f32 *)&arg0->model.unk_024.x) &&
        (temp_fv1 > -92.5f) && (temp_fv1 < 92.5f)) {
        var_v1 = (var_v1 | 0x100) & 0xFFFF;
    }
    if ((*(f32 *)&arg0->model.unk_024.x >= 148.0f) &&
        (*(f32 *)&arg0->model.unk_024.x <= 171.2f) &&
        (temp_fv1 > -92.5f) && (temp_fv1 < 92.5f)) {
        var_v1 = (var_v1 | 0x200) & 0xFFFF;
    }
    if ((temp_fv1 <= -92.5f) && (-115.7f <= temp_fv1) &&
        (*(f32 *)&arg0->model.unk_024.x > -148.0f) &&
        (*(f32 *)&arg0->model.unk_024.x < 148.0f)) {
        var_v1 = (var_v1 | 0x400) & 0xFFFF;
    }
    if ((temp_fv1 >= 92.5f) && (temp_fv1 <= 115.7f) &&
        (*(f32 *)&arg0->model.unk_024.x > -148.0f) &&
        (*(f32 *)&arg0->model.unk_024.x < 148.0f)) {
        var_v1 = (var_v1 | 0x800) & 0xFFFF;
    }
    return var_v1;
}


// arg1 holds direction bits 0x100-0x800. The bits func_86401F60 returns for the position limits
// and the bits the mode at state + 4 excludes are cleared; the highest remaining bit selects a
// record. If the pair at +0x10/+0x18 has a non-negative dot product with the record's (x, z), the
// record's pair replaces it and the record's halfword at +8 is stored as a float at state + 0x48.
void func_86402158(MinigameModelSlot *arg0, u16 arg1) {
    u8 *state;
    s32 pad;
    const DonphanBounce *record;

    state = *(u8 **)&arg0->data;
    record = NULL;
    if (*(u32 *)&arg0->flags & 0x90000000) {
        arg1 = 0;
    }
    arg1 &= ~func_86401F60(arg0);
    switch (*(u32 *)(state + 4)) {
        case 0:
            arg1 &= 0xF6FF;
            break;
        case 1:
            arg1 &= 0xF5FF;
            break;
        case 2:
            arg1 &= 0xF9FF;
            break;
        case 3:
            arg1 &= 0xFAFF;
            break;
        case 6:
            arg1 &= 0xFEFF;
            break;
        case 7:
            arg1 &= 0xFDFF;
            break;
        case 4:
            arg1 &= 0xF7FF;
            break;
        case 5:
            arg1 &= 0xFBFF;
            break;
    }

    if (arg1 & 0x800) {
        record = &D_864095F8[3];
    } else if (arg1 & 0x400) {
        record = &D_864095F8[1];
    } else if (arg1 & 0x200) {
        record = &D_864095F8[0];
    } else if (arg1 & 0x100) {
        record = &D_864095F8[2];
    }
    if (record != NULL && 0.0f <= (*(f32 *)&arg0->unk_10.z * record->z) +
                                          (record->x * *(f32 *)&arg0->unk_10.x)) {
        *(f32 *)(state + 0x48) = record->power;
        *(f32 *)&arg0->unk_10.x = record->x;
        *(f32 *)&arg0->unk_10.z = record->z;
    }
}

/* mkdraft:func_86402304 begin */
extern float sqrtf(float value);
extern void Audio_PlaySoundForPlayer(s32, u8, void *);
// PORT: D_86416C00 is declared in a header


void func_86402304(MinigameModelSlot *arg0) {
    f32 temp_fa0;
    f32 temp_fv1;
    s32 temp_t6;
    s32 temp_v0;
    s32 temp_v1;
    s32 var_t3;
    s32 var_v1;
    s32 var_v1_2;
    u8 *temp_s1;
    MinigameModelSlot *var_s0;
    u8 *child;

    var_s0 = D_86416C00->pool2.head;
    temp_s1 = *(u8 **)&arg0->data;
    if (var_s0 != NULL) {
        do {
            child = *(u8 **)&var_s0->data;
            if ((*(u8 *)(child + 4) != *(s32 *)(temp_s1 + 0)) && (*(s32 *)&var_s0->flags & 0x20000000)) {
                temp_fv1 = *(f32 *)&arg0->model.unk_024.x - *(f32 *)&var_s0->model.unk_024.x;
                temp_fa0 = *(f32 *)&arg0->model.unk_024.z - *(f32 *)&var_s0->model.unk_024.z;
                if (sqrtf((temp_fv1 * temp_fv1) + (temp_fa0 * temp_fa0)) < 30.0f) {
                    temp_v0 = *(s32 *)&arg0->flags;
                    if (!(temp_v0 & 0x40000) && !(temp_v0 & 0x80000000)) {
                        *(f32 *)(temp_s1 + 0x1C) = 0.0f;
                        *(f32 *)&arg0->unk_10.y = 34.800003f;
                        var_v1 = *(s32 *)(temp_s1 + 0x14);
                        switch (var_v1) {
                        case 0:
                            if ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) >= 0.0f) {
                                var_t3 = (s32) ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) + 0.5f);
                                *(s32 *)(temp_s1 + 0x38) = var_t3;
                            } else {
                                *(s32 *)(temp_s1 + 0x38) = (s32) ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) - 0.5f);
                            }
                            break;
                        case 1:
                            if ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) >= 0.0f) {
                                var_v1 = (s32) ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) + 0.5f);
                            } else {
                                var_v1 = (s32) ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) - 0.5f);
                            }
                            *(s32 *)(temp_s1 + 0x38) = (s32) ((f32) var_v1 * 0.7f);
                            break;
                        case 2:
                        case 3:
                            if ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) >= 0.0f) {
                                var_v1_2 = (s32) ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) + 0.5f);
                            } else {
                                var_v1_2 = (s32) ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) - 0.5f);
                            }
                            *(s32 *)(temp_s1 + 0x38) = (s32) ((f32) var_v1_2 * 0.4f);
                            break;
                        }
                        *(s32 *)&arg0->flags |= 0x80000000;
                        Audio_PlaySoundForPlayer(0x5F03, *(u8 *)(temp_s1 + 3), temp_s1 + 0x58);
                    }
                    *(s32 *)&var_s0->flags |= 0x40000000;
                    *(s32 *)&var_s0->flags &= 0xDFFFFFFF;
                    *(s32 *)&var_s0->frames = 0;
                }
            }
            var_s0 = var_s0->next;
        } while (var_s0 != NULL);
    }
}
/* mkdraft:func_86402304 end */

void func_86402688(MinigameModelSlot *arg0, u16 arg1) {
    u8 *state;
    s32 random_value;
    s32 next_random;

    state = *(u8 **)&arg0->data;
    if (*(s32 *)&arg0->flags & 0x02000000) {
        if ((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) >= 0.0f) {
            random_value = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) + 0.5f);
        } else {
            random_value = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) - 0.5f);
        }
        if (random_value < *(s32 *)&arg0->frames) {
            *(s32 *)&arg0->flags &= 0xFDFFFFFF;
        } else if (arg1 & 0x8000) {
            if ((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) >= 0.0f) {
                next_random = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) + 0.5f);
            } else {
                next_random = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) - 0.5f);
            }
            *(f32 *)(state + 0x18) += (556.80005f / (f32)Display_GetRefreshRate()) * 0.8f *
                                      (1.0f - ((f32)*(s32 *)&arg0->frames / (f32)next_random));
            *(s32 *)&arg0->flags &= 0xFDFFFFFF;
            *(s32 *)(state + 0x20) = 0x1E;
        }
    }
}

/* mkdraft:func_864028B8 begin */
extern void Audio_PlaySoundForPlayer(s32, u8, void *);


s32 func_864028B8(MinigameModelSlot *arg0, u8 *arg1, u16 *arg2) {
    s32 flags;
    s32 ret;
    s32 state;

    flags = *(s32 *)&arg0->flags;
    ret = 1;
    if (flags & 0x20000000) {
        *(u32 *)&arg0->flags = flags & 0x7FFFFFFF;
        if (--*(s32 *)(arg1 + 0x38) > 0) {
            if (*(s32 *)(arg1 + 0x38) >= 18) {
                *(u32 *)&arg0->model.unk_0A0.rgba = 0xFF6464C8;
            } else {
                *(u32 *)&arg0->model.unk_0A0.rgba = 0xFF000000;
            }
            if (*(s32 *)(arg1 + 0x38) % 5 == 0) {
                Audio_PlaySoundForPlayer(0x5404, *(u8 *)(arg1 + 3), arg1 + 0x58);
            }
            *arg2 &= 0xF0FF;
            state = *(s32 *)(arg1 + 0x14);
            switch (state) {
                case 0:
                    *(f32 *)(arg1 + 0x18) *= 0.9f;
                    break;
                case 1:
                    *(f32 *)(arg1 + 0x18) *= 0.92f;
                    break;
                case 2:
                    *(f32 *)(arg1 + 0x18) *= 0.95f;
                    break;
                case 3:
                    *(f32 *)(arg1 + 0x18) *= 0.95f;
                    break;
            }
            ret = 0;
        } else {
            *(f32 *)&arg0->unk_10.y = 0.0f;
            *(u32 *)&arg0->flags &= 0xDFFFFFFF;
            *(f32 *)&arg0->model.unk_024.y = 0.0f;
        }
    }
    return ret;
}
/* mkdraft:func_864028B8 end */


void func_86402A2C(MinigameModelSlot *arg0) {
    s32 flags = *(s32 *)&arg0->flags;

    if ((flags & 0x80000000) && !(flags & 0x40000)) {
        if (*(f32 *)&arg0->model.unk_024.y < 92.8f) {
            *(f32 *)&arg0->unk_10.y = *(f32 *)&arg0->unk_10.y + 9.280001f;
            if ((f64)34.80000114440918 < (f64)*(f32 *)&arg0->unk_10.y) {
                *(f32 *)&arg0->unk_10.y = 34.800003f;
            }
        } else {
            *(f32 *)&arg0->unk_10.y = *(f32 *)&arg0->unk_10.y - 9.280001f;
        }
    } else {
        *(f32 *)&arg0->unk_10.y = *(f32 *)&arg0->unk_10.y - 9.280001f;
    }
    *(f32 *)&arg0->model.unk_024.y = *(f32 *)&arg0->unk_10.y + *(f32 *)&arg0->model.unk_024.y;
    if (*(f32 *)&arg0->model.unk_024.y < 0.0f) {
        *(f32 *)&arg0->model.unk_024.y = 0.0f;
        *(f32 *)&arg0->unk_10.y = *(f32 *)&arg0->unk_10.y * -0.75f;
    }
}

// PORT: D_86416C00 is declared in a header

extern void func_87C03B60(u8 *, void *, void *);
void func_864012A0(void *, f32, f32, f32);
void func_86402158(MinigameModelSlot *, u16);
void func_86402688(MinigameModelSlot *, u16);


void func_86402B1C(MinigameModelSlot *arg0, u16 arg1) {
    u8 *state;
    f32 step;
    u8 *pos;
    f32 limit;
    s32 value;

    state = *(u8 **)&arg0->data;
    pos = state + 0x58;
    func_87C03B60((u8 *)D_86416C00->matrix, &arg0->model.unk_024, pos);
    if (*(s32 *)(state + 0xC) >= 2) {
        *(s32 *)(state + 0x20) -= 1;
        if (*(s32 *)(state + 0x20) <= 0) {
            *(s32 *)(state + 0x20) = 0;
        }
    } else {
        *(s32 *)(state + 0x20) = 1;
    }
    *(f32 *)(state + 0x24) = *(f32 *)&arg0->model.unk_024.x;
    *(f32 *)(state + 0x28) = *(f32 *)&arg0->model.unk_024.z;
    func_86402688(arg0, arg1);
    if (*(s32 *)&arg0->flags & 0x10000000) {
        if ((((f32)Display_GetRefreshRate() / 60.0f) * 2) >= 0.0f) {
            value = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 2) + 0.5f);
        } else {
            value = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 2) - 0.5f);
        }
        if (value < *(s32 *)&arg0->frames) {
            *(s32 *)&arg0->flags &= ~0x10000000;
        }
    }
    if (*(s32 *)&arg0->flags & 0x40000) {
        limit = 0.97f;
        limit -= 0.025f * (f32)*(s32 *)(state + 0x14);
        *(f32 *)(state + 0x18) *= limit;
        *(f32 *)(state + 0x1C) *= limit * 0.5f;
        arg1 = 0;
        func_86402304(arg0);
    } else {
        func_86402158(arg0, arg1);
        step = D_86416C00->unk_04 * 0.22f * 60.0f / (f32)Display_GetRefreshRate();
        if (*(s32 *)(state + 0xC) < D_86416C00->unk_08 - 1) {
            step += 0.0f / (f32)Display_GetRefreshRate() * (f32)*(s32 *)(state + 0x14);
        }
        if (*(f32 *)&arg0->model.unk_024.y <= 0.0f) {
            value = *(s32 *)(state + 0x14);
            limit = D_86416C00->unk_00;
            switch (value) {
                case 0:
                    limit *= 0.85f;
                    break;
                case 1:
                    limit *= 0.9f;
                    break;
                case 2:
                    limit *= 0.95f;
                    break;
                case 3:
                    break;
            }
            *(f32 *)(state + 0x18) += step;
            if (limit < *(f32 *)(state + 0x18)) {
                *(f32 *)(state + 0x18) = limit;
            }
        }
        *(f32 *)(state + 0x1C) *= 0.9f;
        if (*(f32 *)(state + 0x1C) < D_86416C00->unk_00 * 0.9f * 0.1f) {
            *(f32 *)(state + 0x1C) = 0.0f;
        }
    }
    *(f32 *)&arg0->model.unk_024.x += *(f32 *)&arg0->unk_10.x * (*(f32 *)(state + 0x18) + *(f32 *)(state + 0x1C));
    *(f32 *)&arg0->model.unk_024.z += *(f32 *)&arg0->unk_10.z * (*(f32 *)(state + 0x18) + *(f32 *)(state + 0x1C));
    func_86402A2C(arg0);
    if (func_864028B8(arg0, state, &arg1)) {
        if (*(s32 *)&arg0->flags & 0x80000000) {
            if (--*(s32 *)(state + 0x38) > 0) {
                if (*(s32 *)(state + 0x38) % 5 == 0) {
                    Audio_PlaySoundForPlayer(0x5404, *(u8 *)(state + 3), pos);
                }
                arg1 &= 0xF0FF;
                *(s16 *)&arg0->model.unk_01E.y += 0x1FFF;
                *(f32 *)(state + 0x4C) = (f32)*(s16 *)&arg0->model.unk_01E.y;
                value = *(s32 *)(state + 0x14);
                switch (value) {
                    case 0:
                        *(f32 *)(state + 0x18) *= 0.9f;
                        break;
                    case 1:
                        *(f32 *)(state + 0x18) *= 0.92f;
                        break;
                    case 2:
                        *(f32 *)(state + 0x18) *= 0.95f;
                        break;
                    case 3:
                        *(f32 *)(state + 0x18) *= 0.95f;
                        break;
                }
                *(f32 *)(state + 0x18) = 0.0f;
            } else {
                *(s32 *)&arg0->flags &= 0x7FFFFFFF;
            }
        } else {
            limit = *(f32 *)(state + 0x48) - *(f32 *)(state + 0x4C);
            if (limit > 32767.0f) {
                limit = 65535.0f - limit;
            }
            if (limit < -32767.0f) {
                limit = 65535.0f + limit;
            }
            *(f32 *)(state + 0x4C) += limit * 0.5f;
            if ((f64)*(f32 *)(state + 0x4C) < 0.0) {
                *(f32 *)(state + 0x4C) += 65535.0f;
            }
            if (*(f32 *)(state + 0x4C) > 65535.0f) {
                *(f32 *)(state + 0x4C) -= 65535.0f;
            }
            *(s16 *)&arg0->model.unk_01E.y = (u16)*(f32 *)(state + 0x4C);
            func_86402304(arg0);
        }
    }
    if (*(s32 *)(state + 0x44) > 0 && !(*(s32 *)&arg0->flags & 0x20000000) && !(*(s32 *)&arg0->flags & 0x80000000) && *(f32 *)&arg0->model.unk_024.y <= 0.0f) {
        *(s32 *)&arg0->flags |= 0x08000000;
        if (arg1 & 0x8000) {
            *(s32 *)(state + 0x40) = 0;
            if (*(s32 *)(state + 0xC) >= 2) {
                *(f32 *)(state + 0x1C) = D_86416C00->unk_00 * 0.9f * 0.3f;
            } else {
                *(f32 *)(state + 0x18) = D_86416C00->unk_00;
                *(f32 *)(state + 0x1C) = D_86416C00->unk_00 * 0.9f;
            }
            func_864012A0(state, *(f32 *)&arg0->model.unk_024.x, *(f32 *)&arg0->model.unk_024.y + 23.2f, *(f32 *)&arg0->model.unk_024.z);
            *(s32 *)&arg0->frames = 0;
            *(s32 *)&arg0->flags |= 0x01000000;
            *(s32 *)(state + 0x44) -= 1;
            func_864094BC((&D_86416C00->pool5), arg0, *(s32 *)(state + 0x44));
            Audio_PlaySoundForPlayer(0x4F06, *(u8 *)(state + 3), pos);
        }
    } else {
        *(s32 *)&arg0->flags &= ~0x08000000;
    }
    if (*(s32 *)&arg0->flags & 0x01000000) {
        *(f32 *)(state + 0x18) = *(f32 *)(state + 0x18);
        if ((((f32)Display_GetRefreshRate() / 60.0f) * 8.0f) >= 0.0f) {
            value = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 8.0f) + 0.5f);
        } else {
            value = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 8.0f) - 0.5f);
        }
        if (value < *(s32 *)&arg0->frames) {
            *(s32 *)&arg0->flags &= ~0x01000000;
        }
    }
}

/* mkdraft:func_864033AC begin */
// PORT: D_86416C00 is declared in a header

// Sorts pointers to the four records at ((u8 *)&D_86416C00->records) (stride 0x5C) in
// descending order of the f32 at +0x10, stores the winning record's pointer at
// ((u8 *)D_86416C00) + 0x8000 + 0x4DFC, then writes each record's sorted position
// (0 = highest f32) into the s32 at +0x14.


void func_864033AC(void) {
    u8 *entries[4];
    s32 i;
    s32 j;
    u8 *p;

    for (i = 0; i < 4; i++) {
        entries[i] = ((u8 *)&D_86416C00->records) + i * 0x5C;
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3 - i; j++) {
            if (*(f32 *)(entries[j] + 0x10) < *(f32 *)(entries[j + 1] + 0x10)) {
                p = entries[j];
                entries[j] = entries[j + 1];
                entries[j + 1] = p;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            D_86416C00->leader = entries[0];
        }
        *(s32 *)(entries[i] + 0x14) = i;
    }
}
/* mkdraft:func_864033AC end */

// Stores at arg0 + 0x50 the frame count of 175 frames at 60 Hz, converted to the rate
// Display_GetRefreshRate reports, times a random factor whose range depends on the byte at +0x2181:
// [1, 2), [0.3, 0.5), [0.2, 0.5) or 0.
void func_86403550(u8 *arg0) {
    f32 scale;
    s32 value;

    value = (s8)D_86416C00->session->unk_2181;
    switch (value) {
        case 0:
            scale = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f + 1.0f;
            break;
        case 1:
            scale = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f * 0.2f + 0.3f;
            break;
        case 2:
            scale = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f * 0.3f + 0.2f;
            break;
        case 3:
            scale = 0.0f;
            break;
    }

    value = (Display_GetRefreshRate() / 60.0f * 175.0f >= 0.0f) ? Display_GetRefreshRate() / 60.0f * 175.0f + 0.5f
                                                       : Display_GetRefreshRate() / 60.0f * 175.0f - 0.5f;
    *(s32 *)(arg0 + 0x50) = value * scale;
}

f32 func_8640377C(MinigameModelSlot *arg0, void *arg1) {
    f32 values[2];
    f32 *first = &values[0];
    f32 *second = &values[1];

    *first = *(f32 *)&arg0->model.unk_024.x - *(f32 *)((u8 *)arg1 + 0);
    *second = *(f32 *)&arg0->model.unk_024.z - *(f32 *)((u8 *)arg1 + 4);
    return func_87D0059C(first, second);
}

// PORT: D_86416C00 is declared in a header
extern s32 func_87D00670(void *, void *, f32 *, void *, void *, f32 *);
extern float sqrtf(float value);

s32 func_864037C0(void *arg0, u8 *arg1, f32 arg2, f32 *arg3, f32 *arg4, void *arg5, f32 arg6) {
    f32 far;
    f32 offset;
    f32 delta;
    // Entry-time position, at 0x98(sp) and 0x94(sp). Two scalars, not f32[2]:
    // with the array IDO reuses the comparison's previous[0] load in the
    // distance term and emits three loads instead of the retail tail's four.
    // Scalars take home slots in declaration order (first = highest), so the
    // y slot is declared before the x slot.
    f32 previous_y;
    f32 previous_x;
    f32 p3;
    f32 node_position[2];
    f32 second;
    f32 first;
    f32 p4;
    f32 near;
    f32 current_x;
    f32 current_y;
    MinigameModelSlot *node;
    u8 *state;
    s32 result;

    node = D_86416C00->pool2.head;
    current_x = arg3[0];
    previous_x = current_x;
    current_y = arg3[1];
    previous_y = current_y;
    result = 0;
    if (node != 0) {
        do {
            state = *(u8 **)&node->data;
            if (*(s32 *)arg1 != *(u8 *)(state + 4) &&
                (*(u32 *)&node->flags & 0x30000000) != 0 &&
                *(s32 *)(arg1 + 0x50) < *(s32 *)&node->frames) {
                node_position[0] = *(f32 *)&node->model.unk_024.x;
                node_position[1] = *(f32 *)&node->model.unk_024.z;
                if (func_87D00670(arg3, arg4, &second, node_position, arg5, &first) != 0) {
                    if (arg2 < second) {
                        delta = second - arg2;
                    } else {
                        delta = -(second - arg2);
                    }
                    if (delta < 30.0f && first < 30.0f) {
                        result = 1;
                    }
                    if (first < 30.0f && -(arg6 + 30.0f) < first) {
                        near = second - 30.0f;
                        far = second + 30.0f;
                        if (first > 0.0f) {
                            offset = first;
                        } else {
                            offset = -first;
                        }
                        if (offset < 30.0f) {
                            if (0.0f < far && far < arg2) {
                                arg3[0] += arg4[0] * far;
                                arg3[1] += arg4[1] * far;
                                arg2 = func_8640377C(arg0, arg3);
                            }
                            if (near < arg2 && arg2 < far) {
                                if ((arg2 - near) < (far - arg2)) {
                                    offset = near;
                                } else {
                                    offset = far;
                                }
                                arg3[0] += arg4[0] * offset;
                                arg3[1] += arg4[1] * offset;
                                arg2 = func_8640377C(arg0, arg3);
                            }
                        } else if (near < 0.0f && 0.0f < far) {
                            arg3[0] += arg4[0] * far;
                            arg3[1] += arg4[1] * far;
                            arg2 = func_8640377C(arg0, arg3);
                        }
                    }
                }
            }
            node = node->next;
        } while (node != 0);
        current_x = arg3[0];
        current_y = arg3[1];
    }
    if (previous_x != current_x || previous_y != current_y) {
        if (138.6f < sqrtf((previous_x - current_x) * (previous_x - current_x) +
                           (previous_y - current_y) * (previous_y - current_y))) {
            arg3[0] = previous_x;
            arg3[1] = previous_y;
        }
    }
    return result;
}

/* mkdraft:func_86403B3C begin */


f32 func_86403B3C(MinigameModelSlot *arg0, void *arg1, f32 arg2, f32 *arg3, void *arg4) {
    f32 current;
    f32 result;
    f32 near[2];
    f32 far[2];
    f32 second;
    f32 first;
    void *tag;
    MinigameModelSlot *node;

    node = D_86416C00->pool1.head;
    result = 0.0f;
    while (node != NULL) {
        tag = *(void **)&node->data;
        if (arg1 != tag) {
            near[0] = *(f32 *)&arg0->model.unk_024.x;
            near[1] = *(f32 *)&arg0->model.unk_024.z;
            far[0] = *(f32 *)&node->model.unk_024.x;
            far[1] = *(f32 *)&node->model.unk_024.z;
            if (func_87D00670(near, arg3, &second, far, arg4, &first) != 0) {
                if (arg2 < second) {
                    current = second - arg2;
                } else {
                    current = second - arg2;
                    current = -current;
                }
                if (current < 46.4f && first > 0.0f && result < first) {
                    result = first;
                }
            }
        }
        node = node->next;
    }
    return result;
}
/* mkdraft:func_86403B3C end */

// PORT: D_86416C00 is declared in a header
// Walks the list at ((u8 *)D_86416C00) + 0xE0C to its end. There is no return statement:
// the walk leaves the final (NULL) link in v0, and func_86403CDC tests that value.
// The unprototyped K&R definition lets that caller pass its arg1 as well.
s32 func_86403CB4() {
    MinigameModelSlot *node;

    node = D_86416C00->pool2.head;
    while (node != NULL) {
        node = node->next;
    }
    return 0; // PORT: v0 is the walk's cursor, NULL at the end
}

s32 func_86403CDC(void *arg0, void *arg1, f32 arg2) {
    s32 result;
    s32 mode;

    result = 0;
    mode = (s8)D_86416C00->session->unk_2181;
    switch (mode) {
    case 0:
        if (func_86403CB4() == 0) {
            if (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f < D_86409648[*(s32 *)((u8 *)arg1 + 4)] * 0.2f) {
                result = 0x8000;
            }
        }
        break;
    case 1:
        if (func_86403CB4() == 0) {
            if (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f < D_86409648[*(s32 *)((u8 *)arg1 + 4)] * 0.7f) {
                result = 0x8000;
            }
        }
        break;
    case 2:
        if (func_86403CB4() == 0) {
            if (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f < D_86409648[*(s32 *)((u8 *)arg1 + 4)]) {
                result = 0x8000;
            }
        }
        break;
    case 3:
        if (*(s32 *)((u8 *)arg1 + 4) == 0 || *(s32 *)((u8 *)arg1 + 4) == 1 || *(s32 *)((u8 *)arg1 + 4) == 3 || *(s32 *)((u8 *)arg1 + 4) == 2) {
            if (func_86403CB4() == 0) {
                if (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f < D_86409648[*(s32 *)((u8 *)arg1 + 4)]) {
                    result = 0x8000;
                }
            }
        }
        break;
    }
    return (u16)result;
}

// PORT: D_86416C00 is declared in a header
extern s32 func_86403CDC(void *, void *, f32);


u16 func_86403F5C(MinigameModelSlot *arg0) {
    u8 *state;
    u16 result;
    f32 pos[2];
    f32 dir1[2];
    f32 dir0[2];
    f32 sp5C;
    f32 sp58;
    s32 kind;
    s32 sp50;
    s32 count;
    u32 sp48;
    s32 v;

    state = *(u8 **)&arg0->data;
    result = 0;
    switch (*(u32 *)(state + 4)) {
    case 0:
    case 4:
        dir0[1] = 1.0f;
        dir1[0] = -1.0f;
        dir1[1] = 0.0f;
        dir0[0] = 0.0f;
        pos[0] = -148.0f - (*(f32 *)(state + 0x54) + 23.2f);
        pos[1] = *(f32 *)&arg0->model.unk_024.z;
        sp5C = 122.5f - *(f32 *)&arg0->model.unk_024.z;
        if (pos[0] < *(f32 *)&arg0->model.unk_024.x) {
            sp58 = *(f32 *)&arg0->model.unk_024.x - pos[0];
        } else {
            sp58 = -(*(f32 *)&arg0->model.unk_024.x - pos[0]);
        }
        break;
    case 1:
    case 7:
        dir1[1] = 1.0f;
        dir0[0] = 1.0f;
        dir1[0] = 0.0f;
        dir0[1] = 0.0f;
        pos[0] = *(f32 *)&arg0->model.unk_024.x;
        pos[1] = *(f32 *)(state + 0x54) + 23.2f + 92.5f;
        sp5C = 178.0f - *(f32 *)&arg0->model.unk_024.x;
        if (pos[1] < *(f32 *)&arg0->model.unk_024.z) {
            sp58 = *(f32 *)&arg0->model.unk_024.z - pos[1];
        } else {
            sp58 = -(*(f32 *)&arg0->model.unk_024.z - pos[1]);
        }
        break;
    case 2:
    case 5:
        dir1[0] = 1.0f;
        dir1[1] = 0.0f;
        dir0[0] = 0.0f;
        dir0[1] = -1.0f;
        pos[0] = *(f32 *)(state + 0x54) + 23.2f + 148.0f;
        pos[1] = *(f32 *)&arg0->model.unk_024.z;
        sp5C = *(f32 *)&arg0->model.unk_024.z - -122.5f;
        if (pos[0] < *(f32 *)&arg0->model.unk_024.x) {
            sp58 = *(f32 *)&arg0->model.unk_024.x - pos[0];
        } else {
            sp58 = -(*(f32 *)&arg0->model.unk_024.x - pos[0]);
        }
        break;
    case 3:
    case 6:
        dir1[1] = -1.0f;
        dir0[0] = -1.0f;
        dir1[0] = 0.0f;
        dir0[1] = 0.0f;
        pos[0] = *(f32 *)&arg0->model.unk_024.x;
        pos[1] = -92.5f - (*(f32 *)(state + 0x54) + 23.2f);
        if (*(s32 *)(state + 0xC) == 1) {
            sp5C = *(f32 *)&arg0->model.unk_024.x - 45.0f;
        } else {
            sp5C = *(f32 *)&arg0->model.unk_024.x - -178.0f;
        }
        if (pos[1] < *(f32 *)&arg0->model.unk_024.z) {
            sp58 = *(f32 *)&arg0->model.unk_024.z - pos[1];
        } else {
            sp58 = -(*(f32 *)&arg0->model.unk_024.z - pos[1]);
        }
        break;
    }
    v = func_864037C0(arg0, state, sp58, pos, dir1, dir0, sp5C);
    if ((s8)D_86416C00->session->unk_2181 == 3 && *(s32 *)(state + 0xC) == 9) {
        v = 1;
    }
    switch (*(u32 *)(state + 4)) {
    case 0:
        if (*(f32 *)&arg0->model.unk_024.x < pos[0]) {
            v = 0x400;
        } else {
            v = 0x200;
        }
        result = v;
        break;
    case 1:
        if (pos[1] < *(f32 *)&arg0->model.unk_024.z) {
            v = 0x100;
        } else {
            v = 0x400;
        }
        result = v;
        break;
    case 3:
        if (*(f32 *)&arg0->model.unk_024.z < pos[1]) {
            v = 0x200;
        } else {
            v = 0x800;
        }
        result = v;
        break;
    case 2:
        if (pos[0] < *(f32 *)&arg0->model.unk_024.x) {
            v = 0x800;
        } else {
            v = 0x100;
        }
        result = v;
        break;
    case 4:
    case 5:
        if (v) {
            if (*(f32 *)&arg0->model.unk_024.x < pos[0] - D_86416C00->unk_00) {
                result = 0x100;
            } else if (pos[0] + D_86416C00->unk_00 < *(f32 *)&arg0->model.unk_024.x) {
                result = 0x200;
            } else if (*(u32 *)(state + 4) == 4) {
                result = 0x400;
            } else {
                result = 0x800;
            }
        } else if (*(u32 *)(state + 4) == 4) {
            result = 0x400;
        } else {
            result = 0x800;
        }
        break;
    case 6:
    case 7:
        if (*(s32 *)(state + 0xC) == 0 && *(u32 *)(state + 4) == 6) {
            result = 0x200;
        } else if (v) {
            if (*(f32 *)&arg0->model.unk_024.z < pos[1] - D_86416C00->unk_00) {
                result = 0x400;
            } else if (pos[1] + D_86416C00->unk_00 < *(f32 *)&arg0->model.unk_024.z) {
                result = 0x800;
            } else if (*(u32 *)(state + 4) == 6) {
                result = 0x200;
            } else {
                result = 0x100;
            }
        } else if (*(u32 *)(state + 4) == 6) {
            result = 0x200;
        } else {
            result = 0x100;
        }
        break;
    }
    if (*(u32 *)&arg0->flags & 0x02000000) {
        kind = (s8)D_86416C00->session->unk_2181;
        switch (kind) {
        case 0:
            sp50 = 0;
            break;
        case 1:
            sp48 = Math_NextLcg();
            if ((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) >= 0.0f) {
                count = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) + 0.5f);
            } else {
                count = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) - 0.5f);
            }
            sp50 = (sp48 % (u32)(count + 1)) == 0;
            break;
        case 2:
            sp48 = Math_NextLcg();
            if ((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) >= 0.0f) {
                count = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) + 0.5f);
            } else {
                count = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 10.0f) - 0.5f);
            }
            sp50 = (sp48 % (u32)((count >> 2) + 1)) == 0;
            break;
        case 3:
            sp50 = 1;
            break;
        }
        if (sp50 != 0) {
            result |= 0x8000;
        }
    } else {
        if (((*(s32 *)(state + 0x40))++ < 6) ^ 1) {
            result |= func_86403CDC(arg0, state, func_86403B3C(arg0, state, sp58, dir1, dir0));
        }
    }
    return result;
}

f32 func_86404724(void) {
    s8 kind;
    f32 result;

    kind = (s8)D_86416C00->session->unk_2181;
    switch (kind) {
    case 0:
        result = Port_IdoU32ToF32(Math_NextLcg());
        result = (((result / 4294967296.0f) + (result / 4294967296.0f)) - 1.0f) * 23.2f * 6.0f;
        break;
    case 1:
        result = Port_IdoU32ToF32(Math_NextLcg());
        result = (((result / 4294967296.0f) + (result / 4294967296.0f)) - 1.0f) * 23.2f * 2.0f;
        break;
    default:
        result = 0.0f;
        break;
    }
    return result;
}

// Classifies the x/z position at 0x48/0x50 into a zone: corners 0-3 (each also sets one
// flag bit at 0xC), then edges 4-7, and stores it at child + 4. When the zone changes,
// child + 0x54 receives a new value from func_86404724.
// Declared s32 with no return statement, as if the original omitted void. This function's code
// is the same either way; func_86404D8C needs $v0 to look defined after the call (the ROM puts its
// zone-mode pointer in $v1).
s32 func_86404824(MinigameModelSlot *arg0) {
    u8 *child;
    s32 previous_zone;

    child = *(u8 **)&arg0->data;
    previous_zone = *(s32 *)(child + 4);
    if (*(f32 *)&arg0->model.unk_024.x <= -124.8f && *(f32 *)&arg0->model.unk_024.z <= -69.3f) {
        *(u32 *)&arg0->flags |= 0x100000;
        *(s32 *)(child + 4) = 0;
    } else if (*(f32 *)&arg0->model.unk_024.x <= -124.8f && 69.3f <= *(f32 *)&arg0->model.unk_024.z) {
        *(u32 *)&arg0->flags |= 0x200000;
        *(s32 *)(child + 4) = 1;
    } else if (124.8f <= *(f32 *)&arg0->model.unk_024.x && 69.3f <= *(f32 *)&arg0->model.unk_024.z) {
        *(u32 *)&arg0->flags |= 0x800000;
        *(s32 *)(child + 4) = 2;
    } else if (124.8f <= *(f32 *)&arg0->model.unk_024.x && *(f32 *)&arg0->model.unk_024.z <= -69.3f) {
        *(u32 *)&arg0->flags |= 0x400000;
        *(s32 *)(child + 4) = 3;
    } else if (*(f32 *)&arg0->model.unk_024.z <= -92.5f) {
        *(s32 *)(child + 4) = 6;
    } else if (*(f32 *)&arg0->model.unk_024.z >= 92.5f) {
        *(s32 *)(child + 4) = 7;
    } else if (*(f32 *)&arg0->model.unk_024.x <= -148.0f) {
        *(s32 *)(child + 4) = 4;
    } else if (*(f32 *)&arg0->model.unk_024.x >= 148.0f) {
        *(s32 *)(child + 4) = 5;
    }
    if (previous_zone != *(s32 *)(child + 4)) {
        *(f32 *)(child + 0x54) = func_86404724();
    }
}

/* mkdraft:func_86404A0C begin */
extern void ModelAnim_SetAnimation(u8 *, s32);


void func_86404A0C(MinigameModelSlot *arg0) {
    u8 *child;
    s32 mode;

    mode = D_86416C00->state;
    child = *(u8 **)&arg0->data;
    switch (mode) {
    case 4:
        if (*(s32 *)&arg0->flags & 0x40000) {
            if ((void *)arg0->model.unk_000.unk_0C != D_86416C00->tintA[*(s32 *)child]) {
                ModelRenderer_ClearDisplayObject(((u8 *)&arg0->model));
                Model_InitDisplayObject(((u8 *)&arg0->model), 0, -1, D_86416C00->tintA[*(s32 *)child]);
            }
            ModelAnim_SetAnimation(((u8 *)&arg0->model), 0);
        } else if (*(s32 *)(child + 0x20) > 0) {
            if ((void *)arg0->model.unk_000.unk_0C != D_86416C00->tintB[*(s32 *)child]) {
                ModelRenderer_ClearDisplayObject(((u8 *)&arg0->model));
                Model_InitDisplayObject(((u8 *)&arg0->model), 0, -1, D_86416C00->tintB[*(s32 *)child]);
            }
            ModelAnim_SetAnimation(((u8 *)&arg0->model), 4);
            Audio_PlaySoundForPlayer(0x5001, *(u8 *)(child + 3), child + 0x58);
        } else {
            if ((void *)arg0->model.unk_000.unk_0C != D_86416C00->tintA[*(s32 *)child]) {
                ModelRenderer_ClearDisplayObject(((u8 *)&arg0->model));
                Model_InitDisplayObject(((u8 *)&arg0->model), 0, -1, D_86416C00->tintA[*(s32 *)child]);
                ModelAnim_SetFrame(((u8 *)&arg0->model), (s16)(Math_NextLcg() % 7));
            }
            ModelAnim_SetAnimation(((u8 *)&arg0->model), 1);
            if (ModelAnim_HasCrossedFrame(((u8 *)&arg0->model), 1) != 0) {
                Audio_PlaySoundForPlayer(0x5F00, *(u8 *)(child + 3), child + 0x58);
            }
            if (*(s32 *)&arg0->flags & 0x20000000) {
                ModelAnim_SetSpeed(((u8 *)&arg0->model), 0x20000);
            } else {
                ModelAnim_SetSpeed(((u8 *)&arg0->model), 0x10000);
            }
        }
        break;
    case 5:
        if ((void *)arg0->model.unk_000.unk_0C != D_86416C00->tintA[*(s32 *)child]) {
            ModelRenderer_ClearDisplayObject(((u8 *)&arg0->model));
            Model_InitDisplayObject(((u8 *)&arg0->model), 0, -1, D_86416C00->tintA[*(s32 *)child]);
        }
        if (*(s32 *)&arg0->flags & 0x20000) {
            if (*(s32 *)&arg0->flags & 0x10000) {
                ModelAnim_SetAnimation(((u8 *)&arg0->model), 2);
                if (*(u8 *)(child + 0x5A) < 2) {
                    if (ModelAnim_HasCrossedFrame(((u8 *)&arg0->model), 4) != 0) {
                        Audio_PlaySoundForPlayer(0x5F06, *(u8 *)(child + 3), child + 0x58);
                        *(u8 *)(child + 0x5A) += 1;
                    }
                }
            } else {
                if (arg0->model.unk_040.unk_00 != 3) {
                    ModelAnim_SetAnimation(((u8 *)&arg0->model), 3);
                    arg0->model.unk_040.unk_04->unk_06 = 0x32;
                }
                if (ModelAnim_HasCrossedFrame(((u8 *)&arg0->model), 0xF) != 0) {
                    Audio_PlaySoundForPlayer(0x5F05, *(u8 *)(child + 3), child + 0x58);
                }
            }
        } else {
            ModelAnim_SetAnimation(((u8 *)&arg0->model), 0);
        }
        break;
    }
}
/* mkdraft:func_86404A0C end */

void func_86404D48(MinigameModelSlot *arg0, u8 *arg1) {
    *(f32 *)&arg0->model.unk_024.x += *(f32 *)(arg1 + 0x2C);
    *(f32 *)&arg0->model.unk_024.y += *(f32 *)(arg1 + 0x30);
    *(f32 *)&arg0->model.unk_024.z += *(f32 *)(arg1 + 0x34);
    *(f32 *)(arg1 + 0x2C) = 0.0f;
    *(f32 *)(arg1 + 0x30) = 0.0f;
    *(f32 *)(arg1 + 0x34) = 0.0f;
}

// Per-frame update of the four 0x18C-byte records at D_86416C00->slots1. Pass 1 classifies
// each record's zone, feeds it controller input (pad buttons for human players, func_86403F5C
// otherwise) and counts frames. Pass 2 moves the record, takes the angle from the zone offset
// in D_86409628 as a 0..1 fraction, rotated by a quarter turn per child + 8, and on a goal
// (fraction < 0.25 with all of flags 0xF00000 set) decrements child + 0xC and calls
// func_86403550. Pass 3 adjusts the goal counter at child + 0x44 and plays the result sounds.
// The loops share i, which keeps loop 1's exit test as slti like the ROM.


extern void Audio_PlayDefaultSound(s32);
extern void func_86408CA0(s32, s32);

void func_86404D8C(void) {
    u8 *obj;
    u16 buttons;
    s32 flags[4];
    f32 *ofs;
    s32 unused; // FAKE: an unused local; without it f's spill slot moves from sp+0x64 to sp+0x68.
    u8 *rec;
    ControllerState *pad;
    MinigameSession *mode;
    s32 i;
    f32 f;
    MinigameModelSlot *state;

    state = D_86416C00->slots1;
    pad = D_800CE060;
    for (i = 0; i < 4; i++, state++, pad++) {
        func_86404824(state);
        mode = D_86416C00->session;
        if (mode->unk_2180 != 4 && (mode->unk_2182 & (1 << i))) {
            buttons = pad->buttonsHeld & 0xF00;
            buttons |= pad->buttonsPressed;
        } else {
            buttons = func_86403F5C(state);
        }
        func_86402B1C(state, buttons);
        *(s32 *)&state->frames += 1;
    }
    func_86401D1C();

    state = D_86416C00->slots1;
    for (i = 0; i < 4; i++) {
        obj = *(u8 **)&state->data;
        ofs = D_86409628[*(s32 *)(obj + 4)];
        flags[i] = 0;
        func_86404D48(state, obj);
        f = MathUtil_Atan2s(ofs[0] * 23.2f + *(f32 *)&state->model.unk_024.x, -(ofs[1] * 23.2f + *(f32 *)&state->model.unk_024.z)) / 65535.0f;
        switch (*(s32 *)(obj + 8)) {
        case 2:
            f -= 0.75f;
            break;
        case 0:
            f -= 0.25f;
            break;
        case 1:
            f -= 0.5f;
            break;
        }
        if (f < 0.0f) {
            f += 1.0f;
        }
        if (1.0f < f) {
            f -= 1.0f;
        }
        if (f < 0.25f && (*(s32 *)&state->flags & 0xF00000) == 0xF00000) {
            *(s32 *)(obj + 0xC) -= 1;
            *(s32 *)&state->flags &= 0xFF0FFFFF;
            func_86403550(obj);
            flags[i] = 1;
        }
        if (!(*(s32 *)&state->flags & 0x40000)) {
            *(f32 *)(obj + 0x10) = (f32)(D_86416C00->unk_08 - *(s32 *)(obj + 0xC)) + f;
        }
        func_86404A0C(state);
        func_86401DBC(state, obj, *(f32 *)(obj + 0x18));
        state++;
    }
    func_864033AC();

    state = D_86416C00->slots1;
    for (i = 0; i < 4; i++) {
        rec = *(u8 **)&state->data;
        if (flags[i] != 0) {
            if (*(s32 *)(rec + 0xC) > 0) {
                *(s32 *)(rec + 0x44) += *(s32 *)(rec + 0x14);
                if (*(s32 *)(rec + 0x44) >= 4) {
                    *(s32 *)(rec + 0x44) = 3;
                }
                func_86409378((&D_86416C00->pool5), state, *(s32 *)(rec + 0x44));
            } else {
                while (*(s32 *)(rec + 0x44) > 0) {
                    *(s32 *)(rec + 0x44) -= 1;
                    func_864094BC((&D_86416C00->pool5), state, *(s32 *)(rec + 0x44));
                }
            }
            if (*(s32 *)(rec + 0x14) == 0) {
                if (*(s32 *)(rec + 0xC) == 1) {
                    Audio_PlayDefaultSound(0x5F0A);
                    func_86408CA0(0x64, 0x1E);
                } else if (*(s32 *)(rec + 0xC) >= 2) {
                    Audio_PlayDefaultSound(0x5F09);
                }
            }
        }
        state++;
    }
}

extern void func_86407290(f32, f32, f32, f32, f32, f32, s32); //@src/fragments/52/fragment52_285750.c

// Averages the positions (+0x48/+0x4C/+0x50) of the four 0x18C-byte records from
// D_86416C00->slots1 whose word +0xC has flag 0x10000, or of all four when none has it, and
// passes func_86407290 two points offset from that average.
void func_86405138(void) {
    f32 x;
    f32 y;
    f32 z;
    s32 i;
    s32 count;
    MinigameModelSlot *p;

    count = 0;
    p = D_86416C00->slots1;
    x = y = z = 0.0f;
    for (i = 0; i < 4; i++) {
        if (*(s32 *)&p->flags & 0x10000) {
            count++;
        }
        p++;
    }
    if (count == 0) {
        count = 4;
        p = D_86416C00->slots1;
        for (i = 0; i < 4; i++, p++) {
            x += *(f32 *)&p->model.unk_024.x;
            y += *(f32 *)&p->model.unk_024.y;
            z += *(f32 *)&p->model.unk_024.z;
        }
    } else {
        p = D_86416C00->slots1;
        for (i = 0; i < 4; i++, p++) {
            if (*(s32 *)&p->flags & 0x10000) {
                x += *(f32 *)&p->model.unk_024.x;
                y += *(f32 *)&p->model.unk_024.y;
                z += *(f32 *)&p->model.unk_024.z;
            }
        }
    }
    if (count >= 2) {
        x /= count;
        y /= count;
        z /= count;
    }
    func_86407290(x - 200.0f, y + 450.0f, z + 80.0f, x + 90.0f, y - 40.0f, z, 60);
}

// Sine and cosine tables indexed by a 16-bit angle >> 4, as in SINS/COSS. //@include/229E0.h
extern f32 D_80087E50[];
extern f32 D_80088E50[];

// For each of the four 396-byte records from D_86416C00->slots1, updates the node scale at
// child + 0x18 (child = record + 0x20): while flag 0x20000 at +0xC is set, the scale grows by
// 0.13 for the first 20 frames counted at +0x1C and then decays by 0.9; otherwise it decays by
// 0.94. The position at +0x48/+0x50 advances by the direction at +0x10/+0x18 times the scale.
// In the second pass, a record whose scale has dropped below 1 and whose flag 0x20000 is clear
// sets flag 0x10000000 on the entry indexed by child + 0 in the 396-byte array at
// ((u8 *)D_86416C00) + 0xCDD0, sets its own flag 0x20000 (record 0 first calls func_86405138), and,
// unless flag 0x10000 is set, restarts the counter, points +0x10/+0x18 along the angle at +0x44
// (cosine, negated sine) and clears the scale.
void func_8640533C(void) {
    MinigameModelSlot *state;
    u8 *child;
    s32 i;

    state = D_86416C00->slots1;
    for (i = 0; i < 4; i++, state++) {
        child = *(u8 **)&state->data;
        *(s32 *)(child + 0x20) = 0;
        func_86404824(state);
        if (*(s32 *)&state->flags & 0x20000) {
            if (++*(s32 *)&state->frames < 20) {
                *(f32 *)(child + 0x18) += 0.13f;
            } else {
                *(f32 *)(child + 0x18) *= 0.9f;
            }
            *(f32 *)&state->model.unk_024.x += *(f32 *)&state->unk_10.x * *(f32 *)(child + 0x18);
            *(f32 *)&state->model.unk_024.z += *(f32 *)&state->unk_10.z * *(f32 *)(child + 0x18);
        } else {
            *(f32 *)(child + 0x18) *= 0.94f;
            *(f32 *)&state->model.unk_024.x += *(f32 *)&state->unk_10.x * *(f32 *)(child + 0x18);
            *(f32 *)&state->model.unk_024.z += *(f32 *)&state->unk_10.z * *(f32 *)(child + 0x18);
        }
        func_86402A2C(state);
    }
    func_86401D1C();
    state = D_86416C00->slots1;
    for (i = 0; i != 4; i++, state++) {
        child = *(u8 **)&state->data;
        func_86404D48(state, child);
        func_86401DBC(state, child, *(f32 *)(child + 0x18));
        if (*(f32 *)(child + 0x18) < 1.0f && !(*(s32 *)&state->flags & 0x20000)) {
            D_86416C00->badges.slots[*(s32 *)child].flags |= 0x10000000;
            if (i == 0) {
                func_86405138();
            }
            *(s32 *)&state->flags |= 0x20000;
            if (!(*(s32 *)&state->flags & 0x10000)) {
                *(s32 *)&state->frames = 0;
                *(f32 *)&state->unk_10.x = D_80088E50[*(u16 *)&state->model.unk_01E.y >> 4];
                *(f32 *)&state->unk_10.z = -D_80087E50[*(u16 *)&state->model.unk_01E.y >> 4];
                *(f32 *)(child + 0x18) = 0.0f;
            }
        }
        func_86404A0C(state);
    }
}


// For each of the four 0x18C-byte records from D_86416C00->slots1, decays the node scale at
// +0x18 by 0.8 and advances +0x48 by +0x10 times that scale. Once the scale drops below 1 it
// is cleared (record 0 first calls func_86407290 while it is still positive) and, when +0x64
// is 1, the animation at +0x24 restarts at a random frame 0-15.
void func_864055CC(void) {
    MinigameModelSlot *state;
    u8 *node;
    u8 *child;
    s32 i;

    state = D_86416C00->slots1;
    for (i = 0; i < 4; i++, state++) {
        node = *(u8 **)&state->data;
        *(f32 *)(node + 0x18) *= 0.8f;
        *(f32 *)&state->model.unk_024.x += *(f32 *)&state->unk_10.x * *(f32 *)(node + 0x18);
        if (*(f32 *)(node + 0x18) < 1.0f) {
            if (i == 0 && *(f32 *)(node + 0x18) > 0.0f) {
                func_86407290(0.0f, 1049.5f, 553.0f, 0.0f, 30.0f, 30.0f, 80);
            }
            *(f32 *)(node + 0x18) = 0.0f;
            if (state->model.unk_040.unk_00 == 1) {
                ModelAnim_SetAnimation(((u8 *)&state->model), 0);
                ModelAnim_SetFrame(((u8 *)&state->model), (s16)(Math_NextLcg() & 0xF));
            }
        }
    }
    func_86401D1C();
    state = D_86416C00->slots1;
    for (i = 0; i < 4; i++, state++) {
        child = *(u8 **)&state->data;
        func_86404D48(state, child);
        func_86401DBC(state, child, *(f32 *)(child + 0x18));
    }
}

extern void func_86404D8C();
extern void func_8640533C();
extern void func_864055CC();
void func_86405778(void) {
    s32 temp_v0;

    temp_v0 = (D_86416C00->state);
    switch (temp_v0) {                              /* irregular */
    case 3:
        func_864055CC();
        return;
    case 4:
        func_86404D8C();
        return;
    default:
        func_8640533C();
        return;
    }
}

/* mkdraft:func_864057E0 begin */
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void func_86407D58(void *);

// PORT: D_86416C00 is declared in a header


void func_864057E0(void) {
    u8 *child;
    s32 i;
    s32 j;
    s32 indices[4];
    s32 k;
    s32 temp;
    MinigameModelSlot *object;
    u8 *unk;
    MinigamePlayerBadge *badge;
    MinigameModelSlot *badgeSlot;

    for (i = 0; i < 4; i++) {
        indices[i] = i;
    }
    for (i = 0; i < (Math_NextLcg() % 101) * 4; i++) {
        j = Math_NextLcg() & 3;
        k = Math_NextLcg() & 3;
        temp = indices[j];
        indices[j] = indices[k];
        indices[k] = temp;
    }
    for (i = 0; i != 4; i++) {
        object = func_87F025B8((&D_86416C00->pool1), NULL);
        if (object != NULL) {
            unk = *(u8 **)&object->data;
            child = ((u8 *)&object->model);
            ModelRenderer_ClearDisplayObject(child);
            Model_InitDisplayObject(child, 0, -1, D_86416C00->tintA[i]);
            ModelAnim_SetAnimation(child, 1);
            ModelAnim_SetFrame(child, (s16)(Math_NextLcg() % 7));
            *(s32 *)(unk + 0x00) = i;
            *(f32 *)(unk + 0x18) = 20.0f;
            *(f32 *)(unk + 0x1C) = 0.0f;
            *(s32 *)(unk + 0x20) = 0;
            *(s32 *)(unk + 0x0C) = D_86416C00->unk_08;
            *(f32 *)(unk + 0x2C) = 0.0f;
            *(f32 *)(unk + 0x30) = 0.0f;
            *(f32 *)(unk + 0x34) = 0.0f;
            *(s32 *)(unk + 0x40) = 0;
            *(f32 *)(unk + 0x54) = func_86404724();
            *(f32 *)(unk + 0x10) = 0.0f;
            *(s32 *)(unk + 0x14) = i;
            *(s32 *)(unk + 0x3C) = 0;
            *(s32 *)(unk + 0x44) = 0;
            *(u8 *)(unk + 0x5A) = 0;
            func_86403550(unk);
            *(u32 *)&object->flags |= 0x42000000;
            *(f32 *)&object->model.unk_024.y = 0.0f;
            // The pool words are 0x3D23D70B and 0x42147AE2, one above 0.04f and 37.12f;
            // these spellings round to them.
            *(f32 *)&object->model.unk_030.z = 0.040000003f;
            *(f32 *)&object->model.unk_030.y = 0.040000003f;
            *(f32 *)&object->model.unk_030.x = 0.040000003f;
            *(f32 *)&object->model.unk_024.x = indices[i] * 37.120003f + 116.0f;
            *(f32 *)&object->model.unk_024.z = (f64)indices[i] * 41.7600013732910185 + -254.300003051757812;
            *(s16 *)&object->model.unk_01E.y = -0x4001;
            *(f32 *)&object->unk_10.y = 0.0f;
            *(f32 *)&object->unk_10.z = 0.0f;
            *(f32 *)&object->unk_10.x = -1.0f;
            *(s32 *)(unk + 0x08) = 0;
            *(s32 *)(unk + 0x04) = 0;
            *(f32 *)(unk + 0x24) = *(f32 *)&object->model.unk_024.x;
            *(f32 *)(unk + 0x28) = *(f32 *)&object->model.unk_024.z;
            *(f32 *)(unk + 0x48) = *(f32 *)(unk + 0x4C) = (f32)*(s16 *)&object->model.unk_01E.y;
            D_86416C00->badges.slots[*(s32 *)unk].flags &= 0xEFFFFFFF;
            badge = &D_86416C00->badges.badges[i];
            badge->anchor = &object->model;
            badge->offset.x = 0.0f;
            badge->offset.y = 75.0f;
            badge->offset.z = 0.0f;
            badgeSlot = &D_86416C00->badges.slots[i];
            badgeSlot->model.unk_030.x = 1.5f;
            badgeSlot->model.unk_030.y = 1.5f;
            badgeSlot->model.unk_030.z = 1.5f;
            badge->color[0] = 0xFF;
            badge->color[1] = 0xFF;
            badge->color[2] = 0xFF;
            badge->color[3] = 0xAF;
            func_86407D58(object);
            func_8640912C(&D_86416C00->pool5, object);
        }
    }
}
/* mkdraft:func_864057E0 end */

// PORT: ModelRenderer_AttachDisplayObjectTo is declared in port_types.h
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: D_86416C00 is declared in a header
// The three 0.37f stores are separate literals: the ROM holds three 0.37f words at
// 0x86409B78-0x86409B80 even though the compiled code loads only one of them.
void func_86405BEC(void) {
    S1_unk_D_86002F58_004_000 *obj;
    f32 value;
    obj = &D_86416C00->objA;
    ModelRenderer_AttachDisplayObjectTo(obj, D_86409C70);
    ModelRenderer_ClearDisplayObject(obj);
    Model_InitDisplayObject((u8 *)obj, 0, -1, D_86416C00->model7A8);
    obj->unk_030.z = 0.37f;
    obj->unk_030.y = 0.37f;
    obj->unk_030.x = 0.37f;
    obj = &D_86416C00->objB;
    ModelRenderer_AttachDisplayObject(obj);
    ModelRenderer_ClearDisplayObject(obj);
    Model_InitDisplayObject((u8 *)obj, 0, -1, D_86416C00->model7AC);
    value = 0.37f;
    obj->unk_030.z = value;
    obj->unk_030.y = value;
    obj->unk_030.x = value;
}

// PORT: D_86416C00 is declared in a header
/* PORT: func_87F026E8 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
extern void func_86409240(struct F2684State *);
extern void func_86407330(f32, f32, f32, f32, f32, f32);
extern void func_87F0CB58(void);

// Field accesses (not `*(s32 *)(((u8 *)D_86416C00) + n)`) make IDO split each displacement
// at 0x7FFF (`addiu at, base, 0x7FFF`); the pointer-arithmetic spelling instead
// materializes 0x8000 and adds it.

// Each loop attaches a run of 0x18C-byte entries to the list head 0x14 bytes
// before the run's first entry: 4 entries at 0x7D0, 24 at 0xE14, 80 at 0x3348.
// The first two loops count with `i < n` (slti); the 80-entry loop counts with
// `i != 80` (bne against a register holding 0x50), so the source compares differ.
// unk_CDFC receives a pointer to ((u8 *)&D_86416C00->records), unk_CEAC is cleared.
// func_86407330 takes six f32 parameters and stores them at ((u8 *)D_86416C00)+0x14..0x28
// //@asm/us/nonmatchings/fragments/52/fragment52_285750/func_86407330.s


void func_86405CB4(void) {
    s32 i;

    Math_SeedLcg(Port_XcheckOsGetCount(6, "func_86405CB4", (u32)osGetTime())); // PORT: mini-game cross-check (xcheck.c)
    for (i = 0; i < 4; i++) {
        func_87F026E8(&D_86416C00->pool1, &D_86416C00->slots1[i]);
    }
    for (i = 0; i < 24; i++) {
        func_87F026E8(&D_86416C00->pool2, &D_86416C00->slots2[i]);
    }
    for (i = 0; i != 80; i++) {
        func_87F026E8(&D_86416C00->pool3, &D_86416C00->slots3[i]);
    }
    func_86407B54();
    func_86409240(&D_86416C00->pool5.pool);
    func_8640708C();
    D_86416C00->leader = D_86416C00->records[0];
    D_86416C00->counter = 0;
    func_86407330(120.0f, 430.0f, 40.0f, 120.0f, 0.0f, -210.0f);
    func_864080A0();
    func_86408BE0();
    func_87F0CB58();
}

// PORT: D_86416C00 is declared in a header
// PORT: func_87F0277C is declared in port_types.h

extern void Audio_FadeOutMusic(s32);
extern void Audio_PlayDefaultSound(s32);
extern void func_86406660(s32);
void func_86405E08(void) {
    s32 state;

    func_87F0277C((&D_86416C00->pool0));
    state = func_87F08208((&D_86416C00->instructions));
    switch (state) {
    case 1:
        StageContext_SetClearColor(0xFFFF);
        StageFade_StartFromTransparent(0x14);
        D_86416C00->state = 2;
        Audio_FadeOutMusic(0x28);
        Audio_PlayDefaultSound(0xCF0B);
        break;
    case 2:
        func_86406660(0);
        Audio_PlayCue(3);
        break;
    }
}

// PORT: D_86416C00 is declared in a header
extern void func_87C037C0(u8 *, void *); // PORT: void * where the definition takes a pointer
extern void func_87F00688(void);
// PORT: func_87F0277C is declared in port_types.h

void func_86405EA4(void) {
    func_87C037C0((u8 *)D_86416C00->matrix, ((S1_unk_D_86002F58_004_000_000 *)D_86416C00->instructions.geo)->unk_0C);
    if (StageContext_GetFadeMode() == 1) {
        func_86407034();
        func_864057E0();
        StageFade_StartFromOpaque(0x14);
        D_86416C00->state = 3;
        func_87F00688();
    }
    func_87F0277C((&D_86416C00->pool0));
}

// PORT: D_86416C00 is declared in a header
// include/color_adjustment.h declares this union; it is flattened to one line here because this
// file does not include that header.
// The tag and members are the header's.
extern void func_87F0C650(void *);
extern void func_87F0C694(void *, s32);
extern void *ModelLibrary_Load(s32);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern u8 *ModelLibrary_BuildModel(void *, s32, s32);
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern ColorAdjustment func_87F0AD50(void *, s32, s32);
extern void *ModelLibrary_BuildTintedModel(void *, s32, s32, ColorAdjustment); // PORT: void * where the definition takes a pointer
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx *func_87F08E3C(void *, s32);
extern void func_87F024CC(void);
extern s32 func_86407610(void);
extern void *GeoNode_CreateContainer(void *, void *);
extern void func_87F01870(void *);
extern void func_87F01F34(void *);
extern void func_87F00030(void);
extern void func_87F0C980(void);
// PORT: func_87F024F4 is declared in port_types.h
// PORT: func_87F0252C is declared in port_types.h


extern void func_86400028(void);
extern void func_87F00688(void);

// Scene-entry rebuild of the renderer state block D_86416C00: registers the four indexed
// colour adjustments (tint func_87F0AD50(*(u8 **)(obj + 0x70), 6, i) stored to +0x788/+0x798 +
// 4*i), an 0x0F000000-flagged alloc at +0xB550, and three GeoNode_CreateContainer table registrations,
// then fills two pointer tables: four pointers at +0x7F0 + 0x18C*k, each obj + 0x5C*k +
// 0xCB8C, and over six steps of 0x630 the pointers obj + 0x20*n + 0xCCFC/0xCD04/0xCD0C/0xCD14
// to +0xE34/0xFC0/0x114C/0x12D8 + 0x630*n. When byte 0x2180 of the struct at
// *(u8 **)(obj + 0x70) reads 4 the tail also runs func_87F0C694(obj + 0x9C, 0x14) up front
// and, at the end, stores 3 to obj + 0x10 and runs three setup calls.


void func_86405F28(void)
{
  u8 *pool;
  s32 i;
  volatile s32 spare;
  ColorAdjustment tint;
  s32 j;
  spare = D_864097EC;
  func_87F0C650((&D_86416C00->fade));
  if ((D_86416C00->session->unk_2180) == 4)
  {
    func_87F0C694((&D_86416C00->fade), 0x14);
  }
  ModelLibrary_Load(0x71);
  pool = MainPool_AllocState(main_pool_get_available(), 0);
  D_86416C00->geo = process_geo_layout(pool, D_86409734);
  D_86416C00->model7A8 = ModelLibrary_BuildModel(pool, 0x71, 0);
  D_86416C00->model7AC = ModelLibrary_BuildModel(pool, 0x71, 1);
  D_86416C00->geo7B4 = process_geo_layout(pool, D_86409928);
  D_86416C00->geo7B8 = process_geo_layout(pool, D_8640995C);
  MainPool_FinalizeAllocation(pool);
  // PORT: the decomp has a dummy `if (i == 4) {}` here (a FAKE that steers uopt's register
  // allocation for the tint loop counter). `i` is uninitialised at that point, so clang treats
  // the read as UB and compiles everything after it to a trap (SIGTRAP at scene entry).
  for (i = 0; i < 4; i++)
  {
    ModelLibrary_Load(0x6C);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    tint = func_87F0AD50(D_86416C00->session, 6, i);
    D_86416C00->tintA[i] = ModelLibrary_BuildTintedModel(pool, 0x6C, 0, tint);
    D_86416C00->tintB[i] = ModelLibrary_BuildTintedModel(pool, 0x6C, 1, tint);
    MainPool_FinalizeAllocation(pool);
  }

  // FAKE: `i ^= 0` stores `i` back unchanged and emits no instructions; it gives `i` a web
  // after the tint loop, which is what makes that loop end `slti at,s2,4; bnez` instead of
  // `li at,4; bne s2,at`. Removing it scores 440 (8 rows).
  i ^= 0;
  D_86416C00->displayList = func_87F08E3C(ResourceManager_GetTexture(0x96, D_86409720), 0x0F000000);
  ModelRenderer_InitDisplayRoots();
  func_87F024CC();
  func_86407610();
  GeoNode_CreateContainer((void *) 0, D_86409C70);
  GeoNode_CreateContainer((void *) 0, D_86409C88);
  GeoNode_CreateContainer((void *) 0, D_86409CA0);
  func_87F01870(D_86416C00->session);
  func_87F01F34(D_86416C00->session);
  func_87F00030();
  func_87F0C980();
  func_87F024F4((&D_86416C00->pool1), D_86416C00->slots1, 4);
  // Init order and the value's spelling are load-bearing:
  // - `dof = 0, j = 0` (this order) makes as1 emit the two zero moves as the retail
  //   `move v0,zero; move a0,zero`; `j = 0, dof = 0` emits them the other way (2 rows).
  // - the value must be the plain `(base + j) + 0xCB8C`: a `(j * 1)` copy leaves a dead
  //   preheader move and pushes the counter back to $a1 (6 rows).
  for (j = 0; j < 4; j++)
  {
    D_86416C00->slots1[j].data = D_86416C00->records[j];
  }
  func_87F0252C(D_86409C88, (&D_86416C00->pool2), D_86416C00->slots2, 0x18);
  for (j = 0; j < 6; j++)
  {
    D_86416C00->slots2[j * 4 + 0].data = D_86416C00->tiles[j] + 0x00;
    D_86416C00->slots2[j * 4 + 1].data = D_86416C00->tiles[j] + 0x08;
    D_86416C00->slots2[j * 4 + 2].data = D_86416C00->tiles[j] + 0x10;
    D_86416C00->slots2[j * 4 + 3].data = D_86416C00->tiles[j] + 0x18;
  }
  func_87F024F4((&D_86416C00->pool3), D_86416C00->slots3, 0x50);
  func_86407AA0();
  func_86409280(&D_86416C00->pool5, D_86409CA0);
  func_87F0252C(D_87F15B70, (&D_86416C00->pool0), D_86416C00->slots0, 4);
  func_86405BEC();
  func_87F029B8(&D_86416C00->badges, D_86416C00->session->unk_2182);
  func_87F0D48C((&D_86416C00->glow), D_86416C00->session, 0);
  func_87F02CB0((&D_86416C00->twinkle), 0x1E);
  func_86400028();
  D_86416C00->phase = 0;
  func_86405CB4();
  // Tail of the same obj + 0x2180 == 4 branch as the entry guard: the two per-scene
  // registrations func_86407034/func_864057E0, the store of render mode 3 to obj + 0x10,
  // and the final setup call func_87F00688.
  if ((D_86416C00->session->unk_2180) == 4)
  {
    func_86407034();
    func_864057E0();
    D_86416C00->state = 3;
    func_87F00688();
  }
}

/* mkdraft:func_8640633C begin */
// PORT: D_86416C00 is declared in a header
extern void Audio_PlaySoundWithDuration(s32, s32);
extern void Audio_PlayDefaultSound(s32);
extern void func_87F0CA58(void);


s32 func_8640633C(void) {
    s32 should_stop;
    s32 result;
    s32 count;
    MinigameModelSlot *p;
    s32 i;
    s32 k;
    MinigameModelSlot *obj;
    u8 *entry;
    s32 flags;

    should_stop = 0;
    result = 0;
    count = 0;
    p = D_86416C00->slots1;
    for (k = 0; k < 4; k++) {
        if (*(s32 *)&p->flags & 0x40000) {
            count++;
        }
        p++;
    }
    obj = D_86416C00->slots1;
    i = 0;
    do {
        entry = *(u8 **)&obj->data;
        if (*(s32 *)(entry + 0xC) <= 0) {
            if (count == 4) {
                result = 1;
            }
            if (count == 0) {
                should_stop = 1;
                *(s32 *)&obj->flags |= 0x10000;
            }
            flags = *(s32 *)&obj->flags;
            if (!(flags & 0x40000)) {
                *(s32 *)&obj->flags = flags | 0x40000;
                *(f32 *)(entry + 0x10) = 10000.0f - (f32)*(s32 *)(entry + 0x14);
                if (*(s32 *)&obj->flags & 0x10000) {
                    Audio_PlaySoundWithDuration(0x1C07, 0x44);
                    Audio_PlayDefaultSound(0x5F08);
                } else {
                    Audio_PlayDefaultSound(0x5F08);
                }
            }
        }
        i++;
        obj++;
    } while (i != 4);
    if (should_stop != 0) {
        func_87F0CA58();
        func_8640826C();
    }
    return result;
}
/* mkdraft:func_8640633C end */

extern void Audio_PlaySoundForPlayer(s32, u8, void *);
extern void func_86406660(s32 arg0);
void func_864064DC(void) {
    s32 v1;

    func_864066B4();
    v1 = Fragment64_UpdateBounceAndConfirm((&D_86416C00->panel));
    if (v1 != 0) {
        if (D_86416C00->session->unk_2180 == 1) {
            func_86406660(2);
        } else {
            D_86416C00->state = 6;
        }
    }
}

extern void GfxImage_ClearDepthRectangle(void *, s32, s32, s32, s32);
extern Gfx *D_800D0510;
// PORT: D_86416C00 is declared in a header
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void func_87F022F0(void);
extern void func_87F01D44(void);
void func_86406544(void) {
    s32 flags;

    BgStage_DrawFrame();
    GfxImage_FillCurrent(&D_800D0510, 0x401);
    GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 0x140, 0xF0);
    if (func_87F00930() == 0) {
        GeoRender_AdvanceFrameCounter();
    }
    Geo_RenderRootNode(D_86416C00->geo);
    func_864082A8();
    if (D_86416C00->state == 5) {
        func_87F0A5BC((&D_86416C00->panel));
    }
    flags = D_86416C00->phase;
    if (flags & 1) {
        func_87F07FE8((&D_86416C00->instructions));
        flags = D_86416C00->phase;
    }
    if (flags & 2) {
        func_87F022F0();
    }
    if (func_87F00930() == 1) {
        func_87F01D44();
    }
    func_87F0C88C((&D_86416C00->fade));
    BgStage_AdvanceFrame();
}

void func_86406660(s32 arg0) {
    (D_86416C00->result) = arg0;
    (D_86416C00->state) = 7;
    (D_86416C00->nextState) = 8;
    StageContext_SetClearColor(0xFFFF);
    StageFade_StartFromTransparent(0xA);
}

// PORT: func_87F0277C is declared in port_types.h
extern void func_86409260(void *);
void func_864066B4(void) {
    func_86405778();
    func_87F0277C((&D_86416C00->pool2));
    func_87F0277C((&D_86416C00->pool3));
    func_86409260(&D_86416C00->pool5.pool);
    func_86401550();
}

void func_86406710(void) {
    MinigameModelSlot *node;
    s32 i;
    s32 a; // FAKE

    func_864066B4();
    if (func_8640633C() != 0) {
        node = D_86416C00->pool2.head;
        while (node != NULL) {
            node->frames = 0;
            node->flags &= 0xCFFFFFFF;
            node->flags |= 0x40000000;
            node = node->next;
        }
        if (D_86416C00->session->unk_2180 == 4) {
            func_87F0C930((&D_86416C00->fade));
            return;
        }
        D_86416C00->state = 5;
        D_86416C00->counter = 0;
        if ((D_86416C00->slots1[0].flags & 0x10000) && (D_86416C00->slots1[1].flags & 0x10000) &&
            (D_86416C00->slots1[2].flags & 0x10000) && (D_86416C00->slots1[3].flags & 0x10000)) {
            for (i = 0; i < 4; i++) {
                D_86416C00->slots1[i].flags &= ~0x10000;
            }
        }
        // FAKE: the dead assignment to a
        Fragment64_StartPlayerPanel((&D_86416C00->panel), (u8 *)D_86416C00->session, 6,
                                    a = D_86416C00->slots1[0].flags & 0x10000,
                                    D_86416C00->slots1[1].flags & 0x10000,
                                    D_86416C00->slots1[2].flags & 0x10000,
                                    D_86416C00->slots1[3].flags & 0x10000);
        func_87F0CB24();
        func_864081E8();
    }
}

extern s32 func_87F01A40(void);
extern void func_86408CA0(s32, s32);
extern void func_87F0CA30(void);
extern void Audio_PlayDefaultSound(s32);
extern void func_86406660(s32 arg0);
// PORT: D_86416C00 is declared in a header
void func_864068A4(void) {
    s32 state;
    s32 i;
    ControllerState *record;
    MinigameModelSlot *object;
    if (StageContext_GetFadeMode() == 0) {
        state = func_87F01A40();
    } else {
        state = 2;
    }
    switch (state) {
    case 0:
    case 2:
        func_864066B4();
        record = D_800CE060;
        object = D_86416C00->slots1;
        for (i = 0; i < 4; i++, record++, object++) {
            if (record->buttonsPressed & 0x8000) {
                object->flags &= 0xFDFFFFFF;
            }
        }
        if (func_87F006AC() == 1) {
            Audio_PlayDefaultSound(0x5F07);
        }
        if (func_87F006AC() == 2) {
            D_86416C00->state = 4;
            Audio_PlayDefaultSound(0x5F08);
            func_86408CA0(0x22, 0x1E);
            func_87F0CA30();
            func_86408148();
        }
        break;
    case 3:
        func_86406660(0);
        break;
    case 4:
        func_86406660(1);
        break;
    }
}

extern s32 func_87F02104(void);
extern void func_87F0C9D0(s32);
void func_864069DC(void) {
    func_87C037C0((u8 *)D_86416C00->matrix, ((S1_unk_D_86002F58_004_000_000 *)D_86416C00->geo)->unk_0C);
    func_86408C1C();
    if (func_87F00930() == 0) {
        func_87F006BC();
    }
    switch (D_86416C00->state) {
    case 0:
        D_86416C00->phase = 1;
        if (StageContext_GetFadeMode() == 0) {
            D_86416C00->state = 1;
        }
        break;
    case 1:
        func_86405E08();
        break;
    case 2:
        func_86405EA4();
        break;
    case 3:
        D_86416C00->phase = 0;
        func_864068A4();
        break;
    case 4:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            func_86406710();
            break;
        case 3:
            func_86406660(0);
            break;
        case 4:
            func_86406660(1);
            break;
        }
        break;
    case 5:
        func_864064DC();
        break;
    case 6:
        D_86416C00->phase = 2;
        switch (func_87F02104()) {
        case 1:
            StageContext_SetClearColor(0);
            D_86416C00->state = 7;
            D_86416C00->nextState = 0;
            StageFade_StartFromTransparent(10);
            break;
        case 2:
            func_86406660(0);
            break;
        case 3:
            func_86406660(1);
            break;
        }
        break;
    case 7:
        if (StageContext_GetFadeMode() == 1) {
            D_86416C00->state = D_86416C00->nextState;
            if (D_86416C00->state == 0) {
                func_86405CB4();
                StageFade_StartFromOpaque(10);
            }
        }
        break;
    }
    func_87F0D5B8((&D_86416C00->glow));
    if (func_87F0C6F4((&D_86416C00->fade)) != 0) {
        D_86416C00->result = 3;
        D_86416C00->state = 8;
    }
    func_87F0C9D0(func_87F00930());
}

void func_86406C6C(void)
{

  StageLoader_RunFrames(2);
  StageFade_StartFromOpaque(0xA);
  do
  {
    D_86416C00->counter = D_86416C00->counter + 1;
    Game_ReadInputs();
    func_864069DC();
    func_86406544();
  }
  while (D_86416C00->state != 8);
}

extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];
// PORT: D_800CE100 is declared in a header
extern void func_86405F28(void);
extern void func_86406C6C(void);

// Same code as fragment50's func_86205308 on this fragment's state D_86409CB8 (stage
// context at 0x70); GS loads different resources (291; 150, 159, 434, 385-387),
// passes 100 to func_87F06EAC, passes the word at 0xB0 with bit 2 set to
// Font_Init, and returns the word at 0xCEB4.
//@src/fragments/50/fragment50_266A60.c
s32 func_86406CF8(s32 arg0, MinigameSession *arg1) {
    StageContextRecord *var_v0;
    u8 *ptr;
    u8 *end;

    main_pool_push_state(0x4D59524D); // 'MYRM'
    D_86416C00 = &D_86409CB8;
    D_86416C00->session = arg1;
    if (D_86416C00->session->unk_2180 == 4) {
        Audio_HandleEngineCommand(4095);
    }
    Gfx_InitDisplayListBuffers(0x20000, 0);
    var_v0 = StageContext_Allocate(0, 0, 2, 1, 2, 1);
    ResourceManager_Init(291);
    func_87F09EBC((&D_86416C00->panel), D_86416C00->session);
    func_87F06EAC(100, (&D_86416C00->instructions), D_86416C00->session);
    ResourceManager_LoadTextureFile(150);
    ResourceManager_LoadTextureFile(159);
    ResourceManager_LoadTextureFile(434);
    ResourceManager_LoadTextureFile(385);
    ResourceManager_LoadTextureFile(386);
    ResourceManager_LoadTextureFile(387);
    func_87F061D0();
    Font_Init(D_86416C00->instructions.status | 2, 0);
    Asset_LoadToSegment(1, D_446E30, D_447D00, 0); // PORT: segment of D_1000000 (0x01000000)
    // FAKE: both assignments share one source line, as in func_86205308; diff score 30
    // without it.
    ptr = (u8 *)D_800CE060, end = (u8 *)&D_800CE060[4]; // PORT: host ControllerState stride, stop at the array end (D_800CE100 is not adjacent on the host)
    do {
        Cont_EnableStickAsDpad((ControllerState *)ptr);
        ptr += sizeof(ControllerState);
    } while (ptr != end);
    func_86405F28();
    StageContext_Activate(var_v0);
    func_86406C6C();
    StageContext_Deactivate();
    Cont_ResetInputModes();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x4D59524D); // 'MYRM'
    func_87F0F480((State_87F0F480 *)D_86416C00->session);
    Audio_HandleEngineCommand(4094);
    return D_86416C00->result;
}
