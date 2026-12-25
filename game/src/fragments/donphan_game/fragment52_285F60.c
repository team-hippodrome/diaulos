#include "global.h"
#include "fragment52.h"
#include "38A00.h"
#include "3D630.h"
#include "3FBE0.h"
#include "40600.h"
#include "3280.h"
#include "3A00.h"
#include "4CC20.h"


extern u8 D_86409800[];
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx *func_87F08E3C(void*, s32);
// PORT: func_87F0252C is declared in port_types.h
// PORT: func_87F026E8 is declared in port_types.h
void func_86407AA0(void) {
    void* pool;
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    D_86416C00->graph = process_geo_layout(pool, D_86409800);
    MainPool_FinalizeAllocation(pool);
    ResourceManager_LoadTextureFile(0x157);
    ResourceManager_LoadTextureFile(0x133);
    D_86416C00->shadowDisplayList = func_87F08E3C(ResourceManager_GetTexture(0x133, 0), 0x0F000000);
    func_87F0252C(D_86409C70, &D_86416C00->pool4, D_86416C00->items, 4);
}

void func_86407B54(void) {
    s32 i;
    MinigameModelSlot* item;
    item = D_86416C00->items;
    i = 0;
    while (i < D_86416C00->pool4.count) {
        func_87F026E8(&D_86416C00->pool4, item);
        item++;
        i++;
    }
}

void func_86407BF0(s32 kind, s32 unused) {
    if (kind == 5) {
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 0, 0, 0, 0x80);
        gDPSetCombineLERP(D_800D0510++, 0, 0, 0, ENVIRONMENT, ENVIRONMENT, 0, TEXEL0, 0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData(ResourceManager_GetTexture(0x133, 0))); /* PORT: was a hand-built segment word storing a (u32) host pointer */
        gSPDisplayList(D_800D0510++, D_86416C00->shadowDisplayList);
        GeoRender_ApplyMaterialState();
    }
}

// The shadow beneath a player's slot (func_86407D58): follows the slot (the model's callback data) on the floor.
void func_86407CE0(s32 kind, S1_unk_D_86002F58_004_000* node) {
    MinigameModelSlot* item;
    F52RelatedState* relation;
    f32 first;
    f32 second;
    item = (MinigameModelSlot *)node->unk_000.unk_14;
    relation = (F52RelatedState *)item->data;
    if (kind == 2) {
        node->unk_024.x = item->model.unk_024.x;
        node->unk_024.y = 0.0f;
        node->unk_024.z = item->model.unk_024.z;
        node->unk_01E.y = item->model.unk_01E.y;
        if (relation->state20 > 0) {
            first = 2.534400225f;
            node->unk_030.z = first;
            node->unk_030.y = first;
            node->unk_030.x = first;
        } else {
            first = 2.534400225f;
            second = 5.28f;
            node->unk_030.x = first;
            node->unk_030.z = second;
            node->unk_030.y = second;
        }
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h

extern void GeoNode_SetCallback(void*, void (*)(s32, S1_unk_D_86002F58_004_000*), void*); // PORT: called undeclared by the decomp (IDO declares it implicitly)
void func_86407D58(void* argument) {
    MinigameModelSlot* item;
    /* Keep these statements grouped: their line relationship affects IDO scheduling. */
    item = func_87F025B8(&D_86416C00->pool4, 0); if (item != 0) { GeoNode_SetCallback(&item->model, func_86407CE0, argument); ModelRenderer_ClearDisplayObject(&item->model);
        Model_InitDisplayObject((u8*)&item->model, 0, -1, D_86416C00->graph);
        item->model.unk_030.x = 2.534400225f;
        item->model.unk_030.y = item->model.unk_030.z = 5.28f;
        item->model.unk_01E.x = -0x4000;
    }
}
