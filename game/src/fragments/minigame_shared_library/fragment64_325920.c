#include "global.h"
#include "fragment64.h"
#include "4CC20.h"
#include "38A00.h"
#include "3A00.h"
#include "3280.h"
#include "geo.h"



void func_87F02CB0(MinigameTwinklePool *arg0, s32 arg1) { // PORT: arg0 is the pool (was s32)
    func_87F02CE0(&D_80126420, arg0, arg1);
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_AllocAligned is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void *process_geo_layout(void *, void *);
// PORT: func_87F0252C is declared in port_types.h

// The twinkle pool (MinigameTwinklePool, fragment64_shared.h).
// PORT: typed with host structs (were N64 offsets): slots are MinigameModelSlot, records MinigameTwinkle.
void func_87F02CE0(void *arg0, MinigameTwinklePool *arg1, s32 arg2) {
    s32 i;
    void *pool;

    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg1->slots = MainPool_AllocAligned(pool, arg2 * sizeof(MinigameModelSlot), 4); // PORT: host sizes (were 396, 52)
    arg1->records = MainPool_AllocAligned(pool, arg2 * sizeof(MinigameTwinkle), 4);
    arg1->geo = process_geo_layout(pool, D_87F0F808);
    MainPool_FinalizeAllocation(pool);
    ResourceManager_LoadTextureFile(147);
    func_87F0252C(arg0, &arg1->pool, arg1->slots, arg2);
    for (i = 0; i < arg2; i++) {
        arg1->records[i].owner = arg1;
        arg1->slots[i].data = &arg1->records[i];
    }
}

extern f32 __sinf(f32);

// A twinkle's node callback (step 2): counts its life, pulses its scale, then moves it by its mode and builds its
// billboard matrix.
s32 func_87F02F00(s32 arg0, S1_GraphNode *arg1) {
    MinigameModelSlot *object = (MinigameModelSlot *)((S1_unk_D_86002F58_004_000 *)arg1)->unk_000.unk_14;
    MinigameTwinkle *record = object->data;
    S1_unk_D_86002F58_004_000 *model = &object->model;
    unk_87F02F00_matrix view;
    f32 offset_x;
    f32 offset_z;
    f32 t;

    if ((D_80094904 != record->stamp) && (arg0 == 2)) {
        object->frames++;
        if (object->frames > record->life) {
            func_87F026E8(&record->owner->pool, object);
        } else {
            t = (f32)object->frames / (f32)record->life;
            model->unk_030.x = model->unk_030.y = model->unk_030.z = record->size * __sinf(D_87F11470 * t);
            model->unk_01E.z += record->spin;
            switch (record->mode) {
            case 2:
            case 3:
                if (record->target != NULL) {
                    view = *(unk_87F02F00_matrix *)D_80094908->unk_60.mtxf.mf;
                    offset_x = record->radius * D_80088E50[(u16)model->unk_01E.z >> 4];
                    offset_z = record->radius * D_80087E50[(u16)model->unk_01E.z >> 4];
                    model->unk_024 = record->target->unk_024;
                    switch (record->mode) {
                    case 2:
                        model->unk_024.x += (view.mf[0][0] * offset_x) + (view.mf[1][0] * offset_z);
                        model->unk_024.y += (view.mf[0][1] * offset_x) + (view.mf[1][1] * offset_z);
                        model->unk_024.z += (view.mf[0][2] * offset_x) + (view.mf[1][2] * offset_z);
                        break;
                    case 3:
                        model->unk_024.x += offset_x;
                        model->unk_024.z -= offset_z;
                        break;
                    }
                }
                break;
            default:
                object->unk_10.x += record->velocity[0];
                object->unk_10.y += record->velocity[1];
                object->unk_10.z += record->velocity[2];
                model->unk_024.x += object->unk_10.x;
                model->unk_024.y += object->unk_10.y;
                model->unk_024.z += object->unk_10.z;
                model->unk_01E.z += record->spin;
                object->unk_10.x *= record->damping;
                object->unk_10.y *= record->damping;
                object->unk_10.z *= record->damping;
                break;
            }
            func_87F05FB0((f32 (*)[4])&model->unk_060, (f32 (*)[4])D_80094908->unk_60.mtxf.mf, &model->unk_024.x,
                          (u16 *)&model->unk_01E, &model->unk_030.x);
        }
    }
    record->stamp = D_80094904;
    return 0; // PORT: the decomp returned nothing (v0 held D_80094904's address high half; callers ignore it)
}

void func_87F03204(MinigameModelSlot *arg0, MinigameTwinkle *arg1) {
    switch (arg1->mode) {
    case 0:
        arg1->damping = 1.0f;
        arg1->spin = 0x1FF;
        return;
    case 1:
        arg0->unk_10.y = -arg1->size;
        arg1->spin = 0x1FF;
        arg1->damping = 1.0f;
        return;
    case 2:
    case 3:
        arg1->spin = 0x2FF;
        arg1->damping = 1.0f;
        return;
    }
}

extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
extern void GeoNode_SetCallback(S1_GraphNode *, s32 (*)(s32, S1_GraphNode *), void *);

// Starts a twinkle of mode arg1 at (x, y, z) living arg6 frames.
MinigameModelSlot *func_87F0328C(MinigameTwinklePool *arg0, s32 arg1, f32 x, f32 y, f32 z, f32 scale, s32 arg6) {
    MinigameModelSlot *object;
    MinigameTwinkle *state;

    object = func_87F025B8(&arg0->pool, NULL);
    if (object != NULL) {
        GeoNode_SetCallback((S1_GraphNode *)&object->model, func_87F02F00, object);
        ModelRenderer_ClearDisplayObject(&object->model);
        Model_InitDisplayObject((u8 *)&object->model, 0, -1, arg0->geo);
        object->model.unk_000.unk_02 |= 0x10;
        state = object->data;
        object->model.unk_024.x = x;
        object->model.unk_024.y = y;
        object->model.unk_024.z = z;
        object->model.unk_030.x = scale;
        object->model.unk_030.y = scale;
        object->model.unk_030.z = scale;
        state->mode = arg1;
        state->life = arg6;
        state->size = scale;
        state->environment[0] = state->environment[1] = state->environment[2] = state->environment[3] = 0xFF;
        state->primitive[0] = 0xFF; // PORT: by byte (was the word 0xFFFF00FF)
        state->primitive[1] = 0xFF;
        state->primitive[2] = 0x00;
        state->primitive[3] = 0xFF;
        state->damping = 1.0f;
        state->radius = 128.0f * scale;
        state->target = NULL;
        state->velocity[0] = 0.0f;
        state->velocity[1] = 0.0f;
        state->velocity[2] = 0.0f;
        func_87F03204(object, state);
    }
    return object;
}

extern void GeoRender_ApplyMaterialState(void);

void func_87F0339C(s32 arg0, void *arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameModelSlot *node;
    MinigameTwinkle *state;
    u8 *pixels;

    if (arg0 == 5) {
        context = D_8009491C;
        node = (MinigameModelSlot *)context->unk_000.unk_14;
        state = node->data;
        pixels = Texture_GetData((u8 *)ResourceManager_GetTexture(147, 0));
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, state->environment[0], state->environment[1], state->environment[2],
                       state->environment[3]);
        gDPSetPrimColor(D_800D0510++, 0, 0, state->primitive[0], state->primitive[1], state->primitive[2],
                        state->primitive[3]);
        gSPSegment(D_800D0510++, 15, pixels);
        gSPDisplayList(D_800D0510++, D_87F0F7A0);
        GeoRender_ApplyMaterialState();
    }
}

// PORT: func_87F02684 is declared in port_types.h

void func_87F034CC(F2684State *arg0) { // PORT: arg0 passes through in $a0 (the decomp dropped it)
    func_87F02684(arg0);
}
