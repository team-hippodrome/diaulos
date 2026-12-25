#include "global.h"
#include "fragment79.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void ModelAnim_SetFrame(u8*, s16);
s32 BattleActor_GetSideIndex(ActivePokemon *);
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
s32 SceneObject_SetModelVariant(u8*, s32, u16);



/* mkdraft:BattleThumbnail_RenderToBuffer begin */
extern void GfxImage_SetRenderTarget(Gfx **, void *);
extern void GfxImage_FillCurrent(Gfx **, u16);
extern void Geo_RenderRootNode(u8 *);
extern Gfx *D_800D0510;


void BattleThumbnail_RenderToBuffer(u8 *arg0, void *arg1) {
    S1_unk_D_86002F34_00C *sub = ((S1_GraphNode *)arg0)->unk_0C; // PORT: typed (was the word at N64 +0xC)
    S1_unk_D_86002F34_00C_018 saved; // PORT: the camera viewport (was UnkStruct8411F340 at N64 +0x18)

    if (sub->unk_00.unk_01 & 0x10) {
        saved = sub->unk_18;
        sub->unk_18.x = 0;
        sub->unk_18.y = 0;
        sub->unk_18.width = 0x20;
        sub->unk_18.height = 0x20;
        GfxImage_SetRenderTarget(&D_800D0510, arg1);
        GfxImage_FillCurrent(&D_800D0510, 0x4A53);
        Geo_RenderRootNode(arg0);
        sub->unk_00.unk_01 &= ~0x10;
        sub->unk_18 = saved;
    }
}
/* mkdraft:BattleThumbnail_RenderToBuffer end */

extern u8 *sActiveSnapshotPtr;
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
void BattleThumbnail_InitActorModel(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) { // PORT: arg0 is the camera (was s32)
    u8 *node;
    s32 animation;
    s32 index;

    if (arg1 == sSide0BattleActor) {
        node = (u8 *)&sSide0ThumbnailState->model;
        animation = 1;
    } else {
        node = (u8 *)&sSide1ThumbnailState->model;
        animation = 2;
    }
    ModelRenderer_ClearDisplayObject(node);
    Model_InitDisplayObject(node, animation, arg1->unk_658,
                  PokeIcon_GetLoadedGeometry(arg1->unk_5C0));
    index = BattleActor_GetSideIndex(arg1);
    // FAKE: the (u32) round trip on sActiveSnapshotPtr; diff score 20 without it.
    SceneObject_SetModelVariant(node, arg1->displayObject.modelId, *(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x14));
    ModelAnim_SetResourceAnimation(arg1->unk_5C0, node, 0);
    ModelAnim_SetFrame(node, *(s16 *)(arg1->unk_668 + 0x10));
    node[2] &= ~0x40;
    Vec3f_SetComponentsDuplicate((f32 *)(node + 0x24), 0.0f, 0.0f, 0.0f);
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleThumbnail_UpdateCameraAngles(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, *(f32 *)(arg1->unk_668 + 8), *(f32 *)(arg1->unk_668 + 0xC), 0.0f);
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye, *(f32 *)(arg1->unk_668 + 4) /* PORT: an f32 (was read as s32) */, *(s16 *)(arg1->unk_668 + 0), *(s16 *)(arg1->unk_668 + 2));
}

extern void BattleThumbnail_InitActorModel(S1_unk_D_86002F34_00C *, ActivePokemon *);
extern void BattleThumbnail_UpdateCameraAngles(S1_unk_D_86002F34_00C *, ActivePokemon *);
void BattleThumbnail_RefreshActor(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    BattleThumbnail_InitActorModel(arg0, arg1);
    BattleThumbnail_UpdateCameraAngles(arg0, arg1);
    arg0->unk_00.unk_01 |= 0x10;
}

// PORT: main_pool_alloc is declared in main_pool.h
void BattleThumbnail_AllocateContexts(void) {
    sThumbnailStates[0] = main_pool_alloc(sizeof(BattlePortraitModel), 0); // PORT: was 0x19C, the N64 size
    sThumbnailStates[1] = main_pool_alloc(sizeof(BattlePortraitModel), 0);
    sSide0ThumbnailState = sThumbnailStates[0];
    sSide1ThumbnailState = sThumbnailStates[1];
}

// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
void BattleThumbnail_SetupBothSides(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) { // PORT: cameras (were s32)
    sSide0ThumbnailState->camera = arg0;
    ModelRenderer_AttachDisplayObject(&sSide0ThumbnailState->model);
    BattleThumbnail_InitActorModel(arg0, sSide0BattleActor);
    BattleThumbnail_UpdateCameraAngles(arg0, sSide0BattleActor);
    sSide1ThumbnailState->camera = arg1;
    ModelRenderer_AttachDisplayObject(&sSide1ThumbnailState->model);
    BattleThumbnail_InitActorModel(arg1, sSide1BattleActor);
    BattleThumbnail_UpdateCameraAngles(arg1, sSide1BattleActor);
}

void func_8411F688(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) {}

extern void BattleThumbnail_SetupBothSides(S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
s32 BattleThumbnail_DispatchLifecycle(s32 arg0, S1_unk_D_86002F34_00C *arg1, S1_unk_D_86002F34_00C *arg2) { // PORT: cameras (were s32)
    switch (arg0) {
    case 0: BattleThumbnail_AllocateContexts(); break;
    case 1:
    case 2: func_8411F688(arg1, arg2); break;
    case 3: BattleThumbnail_SetupBothSides(arg1, arg2); break;
    }
    return 0;
}
