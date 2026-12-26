#include "global.h"
#include "fragment64.h"
#include "4CC20.h"
#include "38A00.h"
#include "3A00.h"
#include "3280.h"
#include "geo.h"


// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_AllocAligned is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void *process_geo_layout(void *, void *);
// PORT: func_87F024F4 is declared in port_types.h

void func_87F03BB0(MinigameFxPool *arg0, s32 arg1) {
    s32 i;
    void *pool;

    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->slots = MainPool_AllocAligned(pool, arg1 * sizeof(MinigameModelSlot), 4); // PORT: host sizes (were 396, 32)
    arg0->records = MainPool_AllocAligned(pool, arg1 * sizeof(MinigameFx), 4);
    arg0->geo = process_geo_layout(pool, D_87F0FAA8);
    MainPool_FinalizeAllocation(pool);
    ResourceManager_LoadTextureFile(159);
    func_87F0252C(D_80126420, &arg0->pool, arg0->slots, arg1);
    for (i = 0; i < arg1; i++) {
        arg0->records[i].owner = arg0;
        arg0->slots[i].data = &arg0->records[i];
    }
}

// PORT: func_87F026E8 is declared in port_types.h
extern void func_87F05FB0(f32 [4][4], f32 [4][4], f32 *, u16 *, void *);
s32 func_87F03D9C(s32 arg0, S1_GraphNode *arg1) {
    MinigameModelSlot *object = (MinigameModelSlot *)((S1_unk_D_86002F58_004_000 *)arg1)->unk_000.unk_14;
    MinigameFx *record = object->data;
    S1_unk_D_86002F58_004_000 *model = &object->model;

    if (D_80094904 != record->stamp && arg0 == 2) {
        object->frames++;
        record->frame += record->frameStep;
        if (object->frames > record->life) {
            func_87F026E8(&record->owner->pool, object);
        } else {
            model->unk_024.x += object->unk_10.x;
            model->unk_024.y += object->unk_10.y;
            model->unk_024.z += object->unk_10.z;
            model->unk_01E.z += record->spin;
            model->unk_030.x *= record->scaleStep;
            model->unk_030.y *= record->scaleStep;
            model->unk_030.z *= record->scaleStep;
            func_87F05FB0((f32 (*)[4])&model->unk_060, (f32 (*)[4])D_80094908->unk_60.mtxf.mf, &model->unk_024.x,
                          (u16 *)&model->unk_01E, &model->unk_030.x);
        }
    }
    record->stamp = D_80094904;
    return 0; // PORT: the decomp returned nothing; callers ignore the result
}

void func_87F03EDC(MinigameModelSlot *arg0, MinigameFx *arg1) {
    switch (arg1->mode) {
    case 0:
        arg1->scaleStep = D_87F11480;
        arg1->spin = 0xF;
        break;
    case 1:
        arg0->unk_10.y = arg1->size;
        arg1->scaleStep = D_87F11484;
        arg1->spin = 0xFF;
        break;
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data); // PORT: as defined in src/3FBE0.c

extern void GeoNode_SetCallback(S1_GraphNode* arg0, S1_func_D_86002F34_000_010 arg1, void* arg2); // PORT: as defined in src/38A00.c
MinigameModelSlot *func_87F03F38(MinigameFxPool *arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, s32 arg6) {
    MinigameModelSlot *obj;
    MinigameFx *sub;

    obj = func_87F025B8(&arg0->pool, NULL);
    if (obj != NULL) {
        GeoNode_SetCallback((S1_GraphNode *)&obj->model, func_87F03D9C, obj);
        ModelRenderer_ClearDisplayObject(&obj->model);
        Model_InitDisplayObject((u8 *)&obj->model, 0, -1, arg0->geo);
        sub = obj->data;
        obj->model.unk_000.unk_02 |= 0x10;
        obj->model.unk_024.x = arg2;
        obj->model.unk_024.y = arg3;
        obj->model.unk_024.z = arg4;
        obj->model.unk_030.x = arg5;
        obj->model.unk_030.y = arg5;
        obj->model.unk_030.z = arg5;
        sub->mode = arg1;
        sub->life = arg6;
        sub->size = arg5;
        sub->environment.r = sub->environment.g = sub->environment.b = sub->environment.a = 0xFF; // PORT: by byte (was the word -1)
        sub->frame = 0;
        sub->frameStep = 0x80;
        func_87F03EDC(obj, sub);
    }
    return obj;
}
/* mkdraft:func_87F04018 begin */


// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void GeoRender_ApplyMaterialState(void);


void func_87F04018(s32 arg0, s32 arg1) {
    // Declaration order fixes IDO's stack slots: scale spills to 0x18(sp) and state to 0x24(sp).
    void *context;
    void *node;
    MinigameFx *state;
    s32 index;
    u8 *pixels;
    f32 scale;

    if (arg0 == 5) {
        context = D_8009491C;
        node = D_8009491C->unk_000.unk_14;
        state = ((MinigameModelSlot *)node)->data;
        scale = 2.0f * (1.0f - (f32)((MinigameModelSlot *)node)->frames / (f32)state->life);
        if (scale > 1.0f) {
            scale = 1.0f;
        }
        // High byte of the u16 at state+0x1C selects the byte D_87F0F670 passes to ResourceManager_GetTexture.
        index = (state->frame >> 8) % 8;
        pixels = Texture_GetData((u8 *)ResourceManager_GetTexture(159, D_87F0F670[index]));
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, state->environment.r, state->environment.g,
                       state->environment.b, (u32)((f32)state->environment.a * scale));
        gDPSetPrimColor(D_800D0510++, 0, 0, state->environment.r, state->environment.g,
                        state->environment.b, 0xFF);
        gSPSegment(D_800D0510++, 0xF, pixels);
        gSPDisplayList(D_800D0510++, D_87F0FA40);
        GeoRender_ApplyMaterialState();
    }
}
/* mkdraft:func_87F04018 end */
