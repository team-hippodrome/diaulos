#include "global.h"
#include "fragment63.h"
#include "3A00.h"
#include "3D630.h"
#include "3FBE0.h"
#include "40600.h"
#include "3280.h"
#include "4CC20.h"
#include "fragment64_shared.h"

// The effect's update: counts its frames and runs its own update (record 0x94).
void func_87E11CC0(void) {
    MinigameEffectRecord *record = (MinigameEffectRecord *)((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_14;
    void (*update)(void) = record->update;

    record->frame++;
    if (update != NULL) {
        update();
    }
}

void func_87E11D00(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameEffectRecord *record;
    s32 index;

    if (arg0 != 5) {
        return;
    }
    context = D_8009491C;
    record = (MinigameEffectRecord *)context->unk_000.unk_14; // PORT: typed
    gDPPipeSync(D_800D0510++);
    gDPSetCombine(D_800D0510++, 0xFCFFD3FF, 0xFFFCFE38);
    gDPSetEnvColor(D_800D0510++, 0, 0, 0, context->materialAlpha);
    index = (u32)record->frame % 7;
    gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(352, D_87E1AB14[index])));
    gSPDisplayList(D_800D0510++, record->owner->displayList);
    GeoRender_ApplyMaterialState();
}

void func_87E11E18(MinigameEffectPool *arg0, s32 arg1) {
    func_87E11E48(&D_80126420, arg0, arg1);
}

// PORT: MainPool_AllocAligned is declared in main_pool.h
extern Gfx *func_87F08E3C(void *, s32);

// Sets up a pool of count effect models (D_87E1AAE0) sharing one quad list; each slot gets a record.
void func_87E11E48(void *arg0, MinigameEffectPool *arg1, s32 arg2) {
    MinigameModelSlot *items;
    MinigameEffectRecord *records;
    void *pool;
    s32 i;

    ResourceManager_LoadTextureFile(352);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    items = MainPool_AllocAligned((MainPoolState *)pool, arg2 * sizeof(MinigameModelSlot), 4);
    records = MainPool_AllocAligned((MainPoolState *)pool, arg2 * sizeof(MinigameEffectRecord), 4);
    arg1->geo = process_geo_layout((S1_MemoryBlock *)pool, D_87E1AAE0);
    MainPool_FinalizeAllocation((S1_MemoryBlock *)pool);
    arg1->displayList = func_87F08E3C((void *)ResourceManager_GetTexture(352, D_87E1AB14[0]), 0x0F000000);
    func_87F0252C(arg0, &arg1->pool, items, arg2);
    for (i = 0; i < arg2; i++) {
        items[i].model.unk_000.unk_14 = (intptr_t)&records[i];
        records[i].frame = 0;
        records[i].owner = arg1;
        records[i].update = NULL;
        records[i].player = 0;
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// Takes an effect from the pool: its model, its update and its player.
MinigameModelSlot *func_87E12070(MinigameEffectPool *arg0, void (*update)(void), s32 player) {
    MinigameModelSlot *slot;
    MinigameEffectRecord *record;

    slot = func_87F025B8(&arg0->pool, func_87E11CC0);
    if (slot != NULL) {
        ModelRenderer_ClearDisplayObject(&slot->model);
        Model_InitDisplayObject(&slot->model, 0, -1, arg0->geo);
        slot->model.unk_000.unk_02 |= 8; // (N64 slot 0x26)
        record = (MinigameEffectRecord *)slot->model.unk_000.unk_14;
        record->update = update;
        record->player = player;
    }
    return slot;
}

// PORT: func_87F0277C is declared in port_types.h
void func_87E120F8(MinigameEffectPool *arg0) { // PORT: arg0 passes through in $a0 (the decomp dropped it)
    func_87F0277C(&arg0->pool);
}
