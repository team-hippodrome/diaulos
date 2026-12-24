#include "mods.h" // PORT: Pokémon from outside the game
#include "global.h"
#include "fragment79.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void ModelAnim_SetFrame(u8*, s16);
s32 func_8411E1F8(ActivePokemon *);
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
s32 SceneObject_SetModelVariant(u8*, s32, u16);



/* mkdraft:func_8411F340 begin */
extern void GfxImage_SetRenderTarget(Gfx **, void *);
extern void GfxImage_FillCurrent(Gfx **, u16);
extern void Geo_RenderRootNode(u8 *);
extern Gfx *D_800D0510;


void func_8411F340(u8 *arg0, void *arg1) {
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
/* mkdraft:func_8411F340 end */

extern u8 *D_84193DD0;
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void func_8003F114(u8 *, s16, s16, void *);
// PORT: func_8003F1DC is declared in port_types.h
void func_8411F400(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) { // PORT: arg0 is the camera (was s32)
    u8 *node;
    s32 animation;
    s32 index;

    if (arg1 == D_84191208) {
        node = (u8 *)&D_84193F88->model;
        animation = 1;
    } else {
        node = (u8 *)&D_84193F8C->model;
        animation = 2;
    }
    func_8003F1DC(node);
    func_8003F114(node, animation, arg1->unk_658,
                  PokeIcon_GetLoadedGeometry(arg1->unk_5C0));
    index = func_8411E1F8(arg1);
    // FAKE: the (u32) round trip on D_84193DD0; diff score 20 without it.
    SceneObject_SetModelVariant(node, arg1->displayObject.modelId, *(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x14));
    // PORT: a mod's Pokémon has its idle clip anywhere, and a camera of its own (func_8411F4F4)
    ModelAnim_SetResourceAnimation(arg1->unk_5C0, node, Port_ModHasModel(arg1->unk_658) ? arg1->animationRecords[0x139C] : 0);
    ModelAnim_SetFrame(node, Port_ModHasModel(arg1->unk_658) ? 0 : *(s16 *)(arg1->unk_668 + 0x10));
    node[2] &= ~0x40;
    Vec3f_SetComponentsDuplicate((f32 *)(node + 0x24), 0.0f, 0.0f, 0.0f);
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void func_8411F4F4(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    f32 distance;
    s16 turn;
    if (Port_ModBattlePortrait(arg1->unk_658, func_8411E1F8(arg1), &arg0->unk_60.at.x, &distance, &turn)) { // PORT: a mod's Pokémon
        Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye, distance, 0x500, turn);
        return;
    }
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, *(f32 *)(arg1->unk_668 + 8), *(f32 *)(arg1->unk_668 + 0xC), 0.0f);
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye, *(f32 *)(arg1->unk_668 + 4) /* PORT: an f32 (was read as s32) */, *(s16 *)(arg1->unk_668 + 0), *(s16 *)(arg1->unk_668 + 2));
}

extern void func_8411F400(S1_unk_D_86002F34_00C *, ActivePokemon *);
extern void func_8411F4F4(S1_unk_D_86002F34_00C *, ActivePokemon *);
void func_8411F558(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    func_8411F400(arg0, arg1);
    func_8411F4F4(arg0, arg1);
    arg0->unk_00.unk_01 |= 0x10;
}

// PORT: main_pool_alloc is declared in main_pool.h
void func_8411F598(void) {
    D_84193F80[0] = main_pool_alloc(sizeof(BattlePortraitModel), 0); // PORT: was 0x19C, the N64 size
    D_84193F80[1] = main_pool_alloc(sizeof(BattlePortraitModel), 0);
    D_84193F88 = D_84193F80[0];
    D_84193F8C = D_84193F80[1];
}

// PORT: func_8003F018 is declared in port_types.h
void func_8411F5F4(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) { // PORT: cameras (were s32)
    D_84193F88->camera = arg0;
    func_8003F018(&D_84193F88->model);
    func_8411F400(arg0, D_84191208);
    func_8411F4F4(arg0, D_84191208);
    D_84193F8C->camera = arg1;
    func_8003F018(&D_84193F8C->model);
    func_8411F400(arg1, D_8419120C);
    func_8411F4F4(arg1, D_8419120C);
}

void func_8411F688(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) {}

extern void func_8411F5F4(S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
s32 func_8411F694(s32 arg0, S1_unk_D_86002F34_00C *arg1, S1_unk_D_86002F34_00C *arg2) { // PORT: cameras (were s32)
    switch (arg0) {
    case 0: func_8411F598(); break;
    case 1:
    case 2: func_8411F688(arg1, arg2); break;
    case 3: func_8411F5F4(arg1, arg2); break;
    }
    return 0;
}
