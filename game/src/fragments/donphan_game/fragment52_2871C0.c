#include "global.h"
#include "fragment64_shared.h"
#include "geo.h" // PORT: the render globals
#include "fragment52.h"
#include "3FBE0.h"
#include "3280.h"
#include "3A00.h"
#include "4CC20.h"


extern void func_87F05FB0(f32 out[4][4], f32 basis[4][4], f32 *pos, u16 *angles, void *arg4);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_328C20.c
void func_86408D00(s32 arg0, S1_unk_D_86002F58_004_000 *arg1) {
    if (arg0 == 2) {
        func_87F05FB0(&arg1->unk_060, D_80094908->unk_60.mtxf.mf, &arg1->unk_024, &arg1->unk_01E, &arg1->unk_030);
    }
}

/* mkdraft:func_86408D4C begin */


void func_86408D4C(void)
{
  DonphanRecord12 *record;
  s32 flags;
  s32 masked;
  f32 alpha;
  f32 beta;
  record = (DonphanRecord12 *) ((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_14;
  if (record->flags & 0x10000000)
  {
    *((Vec3f *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) = record->owner->model.unk_024;
    *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) += (-30.0f) + (30.0f * ((f32) record->index));
    *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) += 110.0f;
    *((s16 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_01E.z) += 0xFFF;
    flags = record->flags;
    if (flags & 0x20000000)
    {
      alpha = ((f32) (*((s32 *) &((MinigameModelSlot *)D_87F119DC)->frames))) / 10.0f;
      if ((*((s32 *) &((MinigameModelSlot *)D_87F119DC)->frames)) >= 11)
      {
        masked = flags & 0xDFFFFFFF;
        record->flags = masked;
        flags = masked;
      }
      else
      {
        *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.x) = ((1.0f - alpha) * 1.5f) + 1.5f;
        beta = *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.x);
        *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.z) = beta;
        *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.y) = beta;
      }
    }
    flags = record->flags;
    if (flags & 0x40000000)
    {
      alpha = ((f32) (*((s32 *) &((MinigameModelSlot *)D_87F119DC)->frames))) / 10.0f;
      if ((*((s32 *) &((MinigameModelSlot *)D_87F119DC)->frames)) >= 11)
      {
        record->flags = flags & 0xAFFFFFFF;
        return;
      }
      *((s16 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_01E.z) += 0xFFF;
      *((s32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba) = -1;
      *((u8 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a) = (u8) ((1.0f - alpha) * 255.0f);
      *((u8 *) &((MinigameModelSlot *)D_87F119DC)->model.materialAlpha) = *((u8 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a);
    }
  }
}
/* mkdraft:func_86408D4C end */

/* mkdraft:func_86408F84 begin */
extern Gfx *D_800D0510;
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void GeoRender_ApplyMaterialState(void);
extern u8 D_864095D0[];


void func_86408F84(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    DonphanRecord12 *state;
    u8 *node;
    u8 *prim;
    u8 *env;

    if (arg0 == 5) {
        context = D_8009491C;
        state = (DonphanRecord12 *)context->unk_000.unk_14;
        if (state->flags & 0x10000000) {
            node = state->owner->data;
            prim = D_864095D0 + (*(s32 *)node << 3);
            env = D_864095D0 + (*(s32 *)node << 3) + 4;
            gDPPipeSync(D_800D0510++);
            gDPSetEnvColor(D_800D0510++, 0, 0, 0, 0x80);
            gDPSetCombine(D_800D0510++, 0x30D3FF, 0x5FFEFE38);
            // Both palette colors take their opacity from the context.
            gDPSetColor(D_800D0510++, G_SETPRIMCOLOR,
                (_SHIFTL(context->materialAlpha, 0, 8) |
                 ((_SHIFTL(prim[1], 16, 8) | _SHIFTL(prim[2], 8, 8)) |
                  _SHIFTL(prim[0], 24, 8))));
            gDPSetColor(D_800D0510++, G_SETENVCOLOR,
                (_SHIFTL(context->materialAlpha, 0, 8) |
                 ((_SHIFTL(env[1], 16, 8) | _SHIFTL(env[2], 8, 8)) |
                  _SHIFTL(env[0], 24, 8))));
            gSPSegment(D_800D0510++, 15, Texture_GetData(ResourceManager_GetTexture(384, 0)));
            gSPDisplayList(D_800D0510++, state->displayList);
            GeoRender_ApplyMaterialState();
        }
    }
}
/* mkdraft:func_86408F84 end */

extern s32 GeoNode_SetCallback(void *, void *, void *);
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
void func_8640912C(unk_func_86409280 *arg0, MinigameModelSlot *arg1) {
    MinigameModelSlot *object;
    S1_unk_D_86002F58_004_000 *base;
    DonphanRecord12 *child;
    s32 i;

    for (i = 0; i != 3; i++) {
        object = func_87F025B8(&arg0->pool, (void *)func_86408D4C);
        if (object != NULL) {
            base = &object->model;
            GeoNode_SetCallback(base, (void *)func_86408D00, (void *)object->model.unk_000.unk_14);
            ModelRenderer_ClearDisplayObject(base);
            Model_InitDisplayObject((u8 *)base, 0, -1, arg0->geo);
            child = (DonphanRecord12 *)object->model.unk_000.unk_14;
            object->model.unk_0A0.rgba = -0x100;
            object->model.unk_000.unk_02 |= 0x10;
            object->model.materialAlpha = 0xFF;
            object->model.unk_030.z = 1.5f;
            object->model.unk_030.y = 1.5f;
            object->model.unk_030.x = 1.5f;
            child->index = i;
            child->owner = arg1;
            child->flags = 0;
        }
    }
}
// PORT: func_87F02684 is declared in port_types.h
void func_86409240(struct F2684State *arg0) { // PORT: arg0 passes through in $a0 (the decomp dropped it)
    func_87F02684(arg0);
}

// PORT: func_87F0277C is declared in port_types.h
void func_86409260(void *arg0) { // PORT: arg0 passes through in $a0 (the decomp dropped it)
    func_87F0277C(arg0);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern Gfx *func_87F08E3C(void *, s32);
// PORT: func_87F0252C is declared in port_types.h
void func_86409280(unk_func_86409280 *arg0, void *arg1) {
    S1_MemoryBlock *pool;
    Gfx *dl;
    s32 i;

    ResourceManager_LoadTextureFile(384);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->geo = process_geo_layout(pool, D_86409840);
    MainPool_FinalizeAllocation(pool);
    dl = func_87F08E3C(ResourceManager_GetTexture(384, 0), 0x0F000000);
    func_87F0252C(arg1, &arg0->pool, arg0->slots, 12);
    for (i = 0; i < 12; i++) {
        arg0->slots[i].model.unk_000.unk_14 = (intptr_t)&arg0->records[i];
        arg0->records[i].displayList = dl;
    }
}

void func_86409378(unk_func_86409280 *arg0, MinigameModelSlot *arg1, s32 arg2) {
    s32 i;

    for (i = 0; i < 12; i++) {
        DonphanRecord12 *value = &arg0->records[i];
        if (value->owner != arg1) continue;
        if (value->index >= arg2) continue;
        value->flags |= 0x30000000;
        value->flags &= ~0x40000000;
        arg0->slots[i].frames = 0;
        arg0->slots[i].model.unk_0A0.rgba = -0x100;
        arg0->slots[i].model.materialAlpha = 0xFF;
    }
}

// Same 12-entry scan as func_86409378, but matches the index exactly and sets 0x50000000 /
// clears 0x20000000 in the flags of each matching record.
void func_864094BC(unk_func_86409280 *arg0, MinigameModelSlot *arg1, s32 arg2) {
    s32 i;

    for (i = 0; i < 12; i++) {
        DonphanRecord12 *object = &arg0->records[i];
        if (object->owner != arg1) continue;
        if (object->index != arg2) continue;
        object->flags |= 0x50000000;
        object->flags &= ~0x20000000;
        arg0->slots[i].frames = 0;
    }
}
