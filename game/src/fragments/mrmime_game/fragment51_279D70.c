#include "global.h"
#include "fragment51.h"
#include "3FBE0.h"
#include "fragment64_shared.h"
#include "geo.h"


/* mkdraft:func_86303F50 begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *Texture_GetData(u8 *arg0);// PORT: as defined in game/src/4CC20.c
extern void GeoRender_ApplyMaterialState(void);


void func_86303F50(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;

    if (arg0 == 5) {
        context = D_8009491C;
        // src/4CC20.c defines ResourceManager_GetTexture as s32 (s32, s32); the four-parameter
        // declaration shared with func_863040C4 is what the call uses. $a2/$a3
        // already hold the Gfx cursor and the node at this point, so the two extra
        // arguments add no instructions.
        gSPSegment(D_800D0510++, 0xF, Texture_GetData(ResourceManager_GetTexture(0x97, 0) /* PORT: two extra arguments dropped */));
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0x309BFF, 0x5FFEFE38);
        gDPSetPrimColor(D_800D0510++, context->materialAlpha, context->materialAlpha, context->unk_0A0.r, context->unk_0A0.g, context->unk_0A0.b, context->unk_0A0.a);
        gDPSetEnvColor(D_800D0510++, context->unk_03C.r, context->unk_03C.g, context->unk_03C.b, context->materialAlpha);
        gSPDisplayList(D_800D0510++, MM_HOST->auxDL);
        GeoRender_ApplyMaterialState();
    }
}
/* mkdraft:func_86303F50 end */

/* mkdraft:func_863040C4 begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *Texture_GetData(u8 *arg0);// PORT: as defined in game/src/4CC20.c
extern void GeoRender_ApplyMaterialState(void);


void func_863040C4(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *node;

    if (arg0 == 5) {
        node = D_8009491C;
        gSPSegment(D_800D0510++, 0xF, Texture_GetData(ResourceManager_GetTexture(0x97, 0) /* PORT: two extra arguments dropped */));
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0x371BFF, 0x5FFEFE38);
        gDPSetPrimColor(D_800D0510++, node->materialAlpha, node->materialAlpha, node->unk_0A0.r, node->unk_0A0.g, node->unk_0A0.b, node->unk_0A0.a);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, node->materialAlpha);
        gSPDisplayList(D_800D0510++, MM_HOST->auxDL);
        GeoRender_ApplyMaterialState();
    }
}
/* mkdraft:func_863040C4 end */

// PORT: func_87F026E8 is declared in port_types.h

void func_8630421C(void)
{
  s32 temp_v0;
  float new_var;
  ;
  if (((MinigameModelSlot *)D_87F119DC)->frames >= 8)
  {
    func_87F026E8(D_87F119D8, D_87F119DC);
    return;
  }
 dummy_label_621702: ;
  new_var = 1.0f - (((f32) (((MinigameModelSlot *)D_87F119DC)->frames)) / 7.0f);
  temp_v0 = (s8) ((u32) (200.0f * new_var));
  *((s8 *) &((MinigameModelSlot *)D_87F119DC)->model.materialAlpha) = temp_v0;
}
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
void func_86304318(f32 x, f32 y, f32 z, f32 scale, u8 kind) {
    MinigameModelSlot *object;
    S1_unk_D_86002F58_004_000 *base;

    object = func_87F025B8(&MM_HOST->pool1F84, func_8630421C);
    if (object != NULL) {
        base = &object->model;
        ModelRenderer_ClearDisplayObject(base);
        Model_InitDisplayObject((u8 *)base, 0, -1, MM_HOST->graph128);
        base->unk_024.x = x;
        base->unk_024.y = y;
        base->unk_024.z = z;
        base->unk_030.x = scale;
        base->unk_030.y = scale;
        base->unk_030.z = scale;
        base->unk_03C.rgba = D_86306FB8[kind][1];
        base->unk_0A0.rgba = D_86306FB8[kind][0];
        base->unk_000.unk_02 |= 8;
    }
}

/* mkdraft:func_863043E4 begin */
/* PORT: func_87F026E8 is declared in port_types.h */ // PORT: void * where the definition takes a pointer


void func_863043E4(void)
{
    MinigameModelSlot *parent;
    u8 *owner;
    f32 scale;

    parent = (MinigameModelSlot *)((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_14;
    if (!(parent->flags & 1))
    {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
    else
    {
        // 0x38 of D_87F119DC is the object the callback was created with
        // (func_86304544 stores the owner there); its 0x20 pointer is the
        // record whose 0x20 kind byte selects the D_86306FB8 entry.
        //@src/fragments/51/fragment51_279D70.c
        scale = D_86307540;
        owner = parent->data;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024 = parent->model.unk_024;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030 = parent->model.unk_030;
        *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.x) *= scale;
        *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.y) *= scale;
        *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.z) *= scale;
        *((s32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_03C.rgba) =
            D_86306FB8[*((s8 *) (((u8 *) owner) + 0x20)) + 1][1];
        *((s32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba) =
            D_86306FB8[*((s8 *) (((u8 *) owner) + 0x20)) + 1][0];
        func_86304318(*((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.x),
                      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.y),
                      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_024.z),
                      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.z) * D_86307544,
                      *((s8 *) (((u8 *) owner) + 0x20)) + 1);
    }
    if (*((s32 *) D_863075D8) == 5)
    {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}
/* mkdraft:func_863043E4 end */

void func_86304544(MinigameModelSlot *parent) {
    MinigameModelSlot *object;

    object = func_87F025B8(&MM_HOST->pool8298, func_863043E4);
    if (object != NULL) {
        f32 scale;
        u8 *owner;

        ModelRenderer_ClearDisplayObject(&object->model);
        Model_InitDisplayObject((u8 *)&object->model, 0, -1, MM_HOST->graph124);
        scale = D_86307548;
        owner = parent->data;
        object->model.unk_000.unk_14 = (intptr_t)parent;
        object->model.unk_030.x = scale;
        object->model.unk_030.y = scale;
        object->model.unk_030.z = scale;
        object->model.unk_03C.rgba = D_86306FB8[*(s8 *)(owner + 0x20) + 1][1];
        object->model.unk_0A0.rgba = D_86306FB8[*(s8 *)(owner + 0x20) + 1][0];
        object->model.materialAlpha = 255; // N64 slot +0x41
        object->model.unk_000.unk_02 |= 8;
    }
}
