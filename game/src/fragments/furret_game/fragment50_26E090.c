#include "global.h"

typedef struct { f32 x, y, z; } AuxPosition3;
#include "fragment50.h"
#include "fragments/minigame_shared_library/fragment64.h"
#include "38A00.h"
#include "3A00.h"
#include "3D630.h"
#include "40600.h"
#include "3280.h"
#include "4CC20.h"
#include "geo.h"


struct S1_GraphNode;
struct S1_MemoryBlock;

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u32 D_862091F0[];
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *Texture_GetData(u8 *);
extern void GeoRender_ApplyMaterialState(void);
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: func_87F024F4 is declared in port_types.h

void SceneAux_UpdatePosition(s32 event, S1_unk_D_86002F58_004_000 *node) {
    u32 index;
    if (event == 2) {
        index = ((u32)node->unk_000.unk_14);
        switch (index) {
            case 0:
                *(AuxPosition3 *)&node->unk_024 = *(AuxPosition3 *)(((u8 *)D_8620E198) + 466576);
                break;
            case 1:
                *(AuxPosition3 *)&node->unk_024 = *(AuxPosition3 *)(((u8 *)D_8620E198) + 466560);
                break;
            case 2:
                *(AuxPosition3 *)&node->unk_024 = *(AuxPosition3 *)(((u8 *)D_8620E198) + 466608);
                break;
            case 3:
                *(AuxPosition3 *)&node->unk_024 = *(AuxPosition3 *)(((u8 *)D_8620E198) + 466592);
                break;
        }
        node->unk_024.y += 1.0f;
    }
}

void SceneAux_RenderModel(s32 event, void *node) {
    S1_unk_D_86002F58_004_000 *current;
    if (event == 5) {
        current = D_8009491C;
        gDPPipeSync(D_800D0510++);
        gDPSetCombineLERP(D_800D0510++, 0, 0, 0, TEXEL0, ENVIRONMENT, 0, TEXEL0, 0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
        gDPSetEnvColor(D_800D0510++, 0, 0, 0, 150);
        gSPSegment(D_800D0510++, 15, Texture_GetData((u8 *)ResourceManager_GetTexture(434, (*(AuxTextureIds *)FURRET_ADDR(474296))[((u32)current->unk_000.unk_14)])));
        gSPDisplayList(D_800D0510++, FURRET_HOST->auxShadowDL);
        GeoRender_ApplyMaterialState();
    }
}

extern void GeoNode_SetCallback(struct S1_GraphNode *, AuxGraphCallback, void *); // PORT: called undeclared by the decomp (IDO declares it implicitly)
void SceneAux_CreateModels(void) {
    s32 index;
    MinigameModelSlot *item;
    for (index = 0; index < 4; index++) {
        item = func_87F025B8(&FURRET_HOST->auxPool, 0);
        if (item != 0) {
            GeoNode_SetCallback((struct S1_GraphNode *)&item->model, (AuxGraphCallback)SceneAux_UpdatePosition, item);
            ModelRenderer_ClearDisplayObject(&item->model);
            Model_InitDisplayObject(&item->model, 0, -1, FURRET_HOST->auxGeo);
            item->model.unk_000.unk_14 = index;
            item->model.unk_030.x = 9.0f;
            item->model.unk_030.y = 9.0f;
            item->model.unk_030.z = 9.0f;
            item->model.unk_01E.x = -14199;
            switch (index) {
                case 0: item->model.unk_01E.y = 8192; break;
                case 1: item->model.unk_01E.y = 24576; break;
                case 2: item->model.unk_01E.y = -8192; break;
                case 3: item->model.unk_01E.y = -24576; break;
            }
        }
    }
}

void SceneAux_LoadResources(void) {
    u8 *state;
    state = MainPool_AllocState(main_pool_get_available(), 0);
    FURRET_HOST->auxGeo = process_geo_layout((struct S1_MemoryBlock *)state, D_862091F0);
    MainPool_FinalizeAllocation((struct S1_MemoryBlock *)state);
    FURRET_HOST->auxShadowDL = func_87F08DF8((void *)ResourceManager_GetTexture(434, 6), 0.0f, -12.0f, 0x0F000000);
    func_87F024F4(&FURRET_HOST->auxPool, FURRET_HOST->auxSlots, 4);
    SceneAux_CreateModels();
}
