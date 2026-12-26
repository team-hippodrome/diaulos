#include "global.h"
#include "fragment50.h"
#include "fragments/minigame_shared_library/fragment64.h"
#include "36300.h"
#include "3EA20.h"
#include "4CC20.h"
#include "3280.h"
#include "3A00.h"


// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
#include "fragment64_shared.h"
extern void ModelRenderer_ClearDisplayObject(void *);
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
extern s32 ModelAnim_SetAnimation(void *, s32);
// PORT: func_87F025B8 is declared in port_types.h
// PORT: func_87F02684 is declared in port_types.h
// PORT: ModelLibrary_Load is declared in 4CC20.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h

// PORT: func_87F0252C is declared in port_types.h

void SceneModels_SelectAlternateAnimation(void) {
    switch (*(s32 *)(FURRET_ADDR(232))) {
    case 1: break;
    case 2:
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00 == 0) {
            ModelRenderer_ClearDisplayObject((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00);
            Model_InitDisplayObject(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0, -1, FURRET_HOST->playerResources[((MinigameModelSlot *)D_87F119DC)->dataIndex][1]);
            if (Math_NextLcg() % 5 == 0) {
                ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 4);
                ModelAnim_SetFrame(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 7);
            } else {
                ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 3);
                ModelAnim_SetFrame(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 7);
            }
        }
        break;
    }
}

void func_8620736C(void) {
    func_87F02684(&FURRET_HOST->pool3);
}

void func_8620739C(void) {
    func_87F0277C(&FURRET_HOST->pool3);
}

void SceneModels_CreatePairs(void) {
    s32 index;
    MinigameModelSlot *item;
    for (index = 0; index < 4; index++) {
        item = func_87F025B8(&FURRET_HOST->pool3, SceneModels_SelectAlternateAnimation);
        if (item != 0) {
            ModelRenderer_ClearDisplayObject((u8 *)&item->model);
            Model_InitDisplayObject((u8 *)&item->model, 0, -1, FURRET_HOST->playerResources[index][0]);
            ModelAnim_SetAnimation((u8 *)&item->model, 0);
            ModelAnim_SetFrame((u8 *)&item->model, Math_NextLcg() % (item->model.unk_040.unk_04->unk_0A + 1));
            func_87F06430((f32 *)&item->model.unk_024, index); // PORT: was (item + 72), the N64 byte offset of the model position
            item->model.unk_030.z = 0.08f;
            item->model.unk_030.y = 0.08f;
            item->model.unk_030.x = 0.08f;
            item->model.unk_024.y -= 7.0f;
            item->dataIndex = index;
        }
        item = func_87F025B8(&FURRET_HOST->pool3, 0);
        if (item != 0) {
            ModelRenderer_ClearDisplayObject((u8 *)&item->model);
            Model_InitDisplayObject((u8 *)&item->model, 0, -1, FURRET_HOST->messagePanel);
            func_87F06430((f32 *)&item->model.unk_024, index); // PORT: was (item + 72), the N64 byte offset of the model position
            item->model.unk_030.z = 0.125f;
            item->model.unk_030.y = 0.125f;
            item->model.unk_030.x = 0.125f;
            item->model.unk_024.x += 2.5f;
            item->model.unk_024.y -= 23.0f;
        }
    }
}

void func_862075BC(void) {
    void *handle;
    ModelLibrary_Load(0xB7);
    handle = MainPool_AllocState(main_pool_get_available(), 0);
    FURRET_HOST->messagePanel = ModelLibrary_BuildModel(handle, 0xB7, 0);
    MainPool_FinalizeAllocation(handle);
    func_87F0252C(D_87F15B70, &FURRET_HOST->pool3, FURRET_HOST->pool3Slots, 8);
}
