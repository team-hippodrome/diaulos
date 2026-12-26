#include "global.h"
#include "fragment64.h"
#include "3A00.h"
#include "3280.h"
#include "geo.h"


// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_AllocAligned is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void *process_geo_layout(void *, void *);
extern s32 ResourceManager_LoadTextureFile(u16);
// PORT: func_87F0252C is declared in port_types.h

void func_87F034F0(void *arg0, F34F0Pool *arg1, s32 arg2) {
    s32 i;
    void *pool;

    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg1->slots = MainPool_AllocAligned(pool, arg2 * sizeof(MinigameModelSlot), 4); // PORT: host sizes (were 396, 32)
    arg1->records = MainPool_AllocAligned(pool, arg2 * sizeof(F34F0Record), 4);
    arg1->geo[0] = process_geo_layout(pool, D_87F0F8E8);
    arg1->geo[1] = process_geo_layout(pool, D_87F0F9C8);
    MainPool_FinalizeAllocation(pool);
    ResourceManager_LoadTextureFile(224);
    ResourceManager_LoadTextureFile(225);
    func_87F0252C(arg0, &arg1->pool, arg1->slots, arg2);
    for (i = 0; i < arg2; i++) {
        arg1->records[i].owner = arg1;
        arg1->slots[i].data = &arg1->records[i];
    }
}



void func_87F03700(F34F0Pool *arg0, s32 arg1) {
    func_87F034F0(&D_80126420, arg0, arg1);
}

// PORT: func_87F026E8 is declared in port_types.h
extern void func_87F05FB0(f32 [4][4], f32 [4][4], f32 *, u16 *, void *);
s32 func_87F03730(s32 arg0, S1_unk_D_86002F58_004_000 *arg1) {
    MinigameModelSlot *object = (MinigameModelSlot *)arg1->unk_000.unk_14;
    S1_unk_D_86002F58_004_000 *model = &object->model;
    F34F0Record *record = object->data;

    if (D_80094904 != record->stamp && arg0 == 2) {
        object->frames++;
        record->age++;
        if (object->frames > record->life) {
            func_87F026E8(&record->owner->pool, object);
        } else {
            switch (record->kind) {
            case 0:
                model->unk_01E.z += 127;
                break;
            case 1:
                break;
            }
            model->unk_024.x = record->pos.x;
            model->unk_024.y = record->pos.y;
            model->unk_024.z = record->pos.z;
            if (record->target != NULL) {
                model->unk_024.x += record->target->unk_024.x;
                model->unk_024.y += record->target->unk_024.y;
                model->unk_024.z += record->target->unk_024.z;
            }
            func_87F05FB0(model->unk_060.mf, (f32 (*)[4])(D_80094908->unk_60.mtxf.mf), &model->unk_024.x,
                          (u16 *)&model->unk_01E, &model->unk_030.x);
        }
    }
    record->stamp = D_80094904;
    //!bug The graph dispatcher consumes a result, but this callback defines none.
    //@src/340C0.c
}

// PORT: func_87F025B8 is declared in port_types.h
extern void GeoNode_SetCallback(S1_GraphNode *, S1_func_D_86002F34_000_010, void *);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(void *, s16, s16, void *);
MinigameModelSlot *func_87F03884(F34F0Pool *arg0, s32 arg1, S1_unk_D_86002F58_004_000 *arg2, f32 arg3, f32 arg4,
                     f32 arg5, s16 arg6, f32 arg7, s32 arg8) {
    MinigameModelSlot *object;
    F34F0Record *record;
    S1_unk_D_86002F58_004_000 *model;

    object = func_87F025B8(&arg0->pool, NULL);
    if (object != NULL) {
        model = &object->model;
        GeoNode_SetCallback((S1_GraphNode *)&model->unk_000, (S1_func_D_86002F34_000_010)func_87F03730, object);
        ModelRenderer_ClearDisplayObject(model);
        Model_InitDisplayObject(model, 0, -1, arg0->geo[0]); // PORT: both kinds use geo[0] (the decomp read +28 in each case)
        record = object->data;
        model->unk_000.unk_02 |= 0x10;
        record->kind = arg1;
        record->life = arg8;
        record->stamp = D_80094904;
        record->age = 0;
        record->pos.x = arg3;
        record->pos.y = arg4;
        record->pos.z = arg5;
        record->target = arg2;
        model->unk_024.x = arg3;
        model->unk_024.y = record->pos.y;
        model->unk_024.z = record->pos.z;
        if (record->target != NULL) {
            model->unk_024.x += record->target->unk_024.x;
            model->unk_024.y += record->target->unk_024.y;
            model->unk_024.z += record->target->unk_024.z;
        }
        model->unk_030.x = arg7;
        model->unk_030.y = arg7;
        model->unk_030.z = arg7;
        model->unk_01E.z = arg6;
    }
    return object;
}

/* mkdraft:func_87F039F0 begin */
extern void GeoRender_ApplyMaterialState(void);
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *Texture_GetData(u8 *arg0);// PORT: as defined in game/src/4CC20.c

// On animation event 5, selects the palette row from the object's entry byte and
// emits pipe sync, env/prim color, a texture segment and a display list, then
// calls GeoRender_ApplyMaterialState.


void func_87F039F0(s32 arg0, s32 arg1) {
    s32 pad[4]; // FAKE: unused frame slots at 0x20-0x2F; texture and list land at 0x1C and 0x18 only because of them; diff score 26 without.
    u8 *texture; // PORT: a host pointer (was s32)
    u8 *list;
    u8 *entry;
    s32 index;

    if (arg0 == 5) {
        // karodo: both reads below are dead, but each makes one pointer load of
        // the entry chain a two-use web, so uopt colors the two heads $v0/$v1
        // instead of the single-use $t6/$t7; that shifts the tail's t-register
        // ring to start at $t9. Diff score 210 without the first line, 230
        // without the second, 230 without both.
        if (D_8009491C == 0) {}
        if (D_8009491C->unk_000.unk_14 == 0) {}
        entry = (u8 *)((MinigameModelSlot *)D_8009491C->unk_000.unk_14)->data;
        // FAKE: the entry byte is loaded into the first parameter, whose variable
        // is already colored $a0 (it is compared with 5 and never spilled), so the
        // reassigned web keeps $a0, where the target's lbu lands. Loading into a
        // local, into the stack-homed second parameter, or reading ((F34F0Record *)entry)->kind
        // directly colors the load $v0. Diff score 15 without this assignment.
        arg0 = ((F34F0Record *)entry)->kind;
        switch (arg0) {
        case 0:
            index = ((F34F0Record *)entry)->age;
            index %= 16;
            index /= 2;
            texture = Texture_GetData(ResourceManager_GetTexture(0xE0, D_87F0F660[index]) /* PORT: an extra argument dropped */);
            list = (u8 *)D_87F0F880;
            break;
        case 1:
            index = ((F34F0Record *)entry)->age;
            index %= 16;
            index /= 2;
            texture = Texture_GetData(ResourceManager_GetTexture(0xE1, D_87F0F668[index]) /* PORT: an extra argument dropped */);
            list = (u8 *)D_87F0F960;
            break;
        }
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
        gDPSetPrimColor(D_800D0510++, 0, 0, 255, 255, 0, 255);
        gSPSegment(D_800D0510++, 0xF, texture); /* PORT: was a hand-built segment word storing a (u32) host pointer */
        gSPDisplayList(D_800D0510++, list);
        GeoRender_ApplyMaterialState();
    }
}
/* mkdraft:func_87F039F0 end */

// PORT: func_87F02684 is declared in port_types.h
void func_87F03B8C(F2684State *arg0) { // PORT: arg0 passes through in $a0 (the decomp dropped it)
    func_87F02684(arg0);
}
