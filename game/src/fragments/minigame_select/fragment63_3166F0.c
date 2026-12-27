#include "fragment64_shared.h"
#include "global.h"
#include "geo.h"
#include "fragment63.h"
#include "39C70.h"
#include "3D630.h"
#include "3FBE0.h"
#include "3A00.h"
#include "4CC20.h"
#include "40600.h"
#include "3280.h"
extern Gfx *func_87F08E3C(void *arg0, s32 arg1); // PORT: as defined in fragment64_32AEF0.c
#include "229E0.h"


/* PORT: func_87F0277C is declared in port_types.h */// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_324FB0.c

extern void func_87F0B4AC(void *, void *, void *, void *);


// PORT: the tracker (MinigameSelectTracker) and its slot by field; they were read at N64 offsets.
void func_87E12D80(void) {
    MinigameModelSlot *slot = D_87F119DC;
    MinigameSelectTracker *state = (MinigameSelectTracker *)slot->model.unk_000.unk_14;
    f32 angle;
    if (state->flags & 1) {
        func_87F0B4AC(state->motion, &slot->model.unk_024, &slot->model.unk_030, &slot->model.unk_01E);
        if (*(s32 *)(state->motion + 0x84) != 0) {
            state->frame = 0;
        } else {
            if (state->flags & 2) {
                state->flags &= ~1;
                state->target = NULL;
            }
            switch (state->variant) {
            case 0:
                angle = (state->frame % 360) * 15.0f * 182.04167f;
                state->wobble.x = D_80087E50[(u16)((angle >= 0.0f) ? (s32)(angle + 0.5f) : (s32)(angle - 0.5f)) >> 4] * 5.0f;
                state->wobble.y = 0.0f;
                state->wobble.z = 0.0f;
                break;
            case 1:
                angle = (state->frame % 360) * 15.0f * 182.04167f;
                state->wobble.x = D_80087E50[(u16)((angle >= 0.0f) ? (s32)(angle + 0.5f) : (s32)(angle - 0.5f)) >> 4] * 5.0f;
                state->wobble.y = -D_80087E50[(u16)((angle >= 0.0f) ? (s32)(angle + 0.5f) : (s32)(angle - 0.5f)) >> 4] * 5.0f;
                state->wobble.z = 0.0f;
                break;
            }
            if (state->target != NULL) {
                slot->model.unk_024 = state->target->model.unk_024;
                slot->model.unk_01E = state->target->model.unk_01E;
                slot->model.unk_000.unk_01 |= 1;
            } else {
                slot->model.unk_000.unk_01 &= 0xFFFE;
                slot->model.unk_024.x = 0.0f;
                slot->model.unk_024.y = 0.0f;
                slot->model.unk_024.z = 0.0f;
            }
            slot->model.unk_024.x += state->offset.x + state->wobble.x;
            slot->model.unk_024.y += state->offset.y + state->wobble.y;
            slot->model.unk_024.z += state->offset.z + state->wobble.z;
        }
    } else {
        slot->model.unk_000.unk_01 &= 0xFFFE;
    }
}
// Same code as fragment63's func_87E05874, but GS selects the texture and the display list by the tracker's variant.
//@src/fragments/63/fragment63_308D70.c
void func_87E130F0(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameSelectTracker *temp_v0;

    if (arg0 == 5) {
        context = D_8009491C;
        temp_v0 = (MinigameSelectTracker *)context->unk_000.unk_14;
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData(temp_v0->textures[temp_v0->variant]));
        gSPDisplayList(D_800D0510++, temp_v0->displayLists[temp_v0->variant]);
        GeoRender_ApplyMaterialState();
    }
}
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
void func_87E131D8(MinigameSelectTracker *arg0) {
    MinigameModelSlot *temp_v0;
    u8 *temp_a0;

    temp_v0 = func_87F025B8(&arg0->pool, func_87E12D80);
    if (temp_v0 != NULL) {
        temp_a0 = (u8 *)&temp_v0->model;
        ModelRenderer_ClearDisplayObject(temp_a0);
        Model_InitDisplayObject(temp_a0, 0, -1, arg0->modelData);
        temp_v0->model.unk_000.unk_14 = (intptr_t)arg0;
        temp_v0->model.unk_000.unk_01 &= 0xFFFE;
    }
}

void func_87E13248(void) {
    ResourceManager_LoadTextureFile(361);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: func_87F0252C is declared in port_types.h

void func_87E13268(MinigameSelectTracker *arg0) {
    void *sp24;
    void *temp_v0;
    extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c

    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    sp24 = temp_v0;
    arg0->modelData = process_geo_layout(temp_v0, &D_87E1ACA0);
    MainPool_FinalizeAllocation(sp24);
    arg0->textures[0] = ResourceManager_GetTexture(0x169, 1);
    arg0->textures[1] = ResourceManager_GetTexture(0x169, 2);
    arg0->displayLists[0] = func_87F08E3C(arg0->textures[0], 0x0F000000);
    arg0->displayLists[1] = func_87F08E3C(arg0->textures[1], 0x0F000000);
    func_87F0252C(&D_87E1EBC0, &arg0->pool, &arg0->slot, 1);
    func_87E131D8(arg0);
}

void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void func_87E1331C(MinigameSelectTracker *arg0) {
    void *sp1C;
    void *temp_v0;

    GeoNode_CreateContainer(0, &D_87E1EBC0);
    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    sp1C = temp_v0;
    arg0->geoRoot = process_geo_layout(temp_v0, &D_87E1AC40);
    MainPool_FinalizeAllocation(sp1C);
}

void func_87E13380(MinigameSelectTracker *arg0) {
    D_87E1EBD8 = arg0;
    arg0->flags = 4;
    arg0->variant = 0;
    arg0->target = NULL;
    arg0->frame = 0;
    arg0->unk_08 = 6;
    arg0->offset.z = 0.0f;
    arg0->offset.y = 0.0f;
    arg0->offset.x = 0.0f;
    arg0->wobble.z = 0.0f;
    arg0->wobble.y = 0.0f;
    arg0->wobble.x = 0.0f;
    func_87E13248();
    func_87E1331C(arg0);
    func_87E13268(arg0);
}

void func_87E133F0(void) {
    func_87F0277C(&D_87E1EBD8->pool);
    if (D_87E1EBD8->flags & 4) {
        D_87E1EBD8->frame++;
        if (D_87E1EBD8->frame >= 0xFFFFFF01U) {
            D_87E1EBD8->frame = 0U;
        }
    }
}

extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
void func_87E13458(void) {
    Geo_RenderRootNode(D_87E1EBD8->geoRoot);
}

void func_87E13480(s32 arg0) { D_87E1EBD8->variant = arg0; } // PORT: the variant index (was stored through a u8 *)

void func_87E13490(void) {
    D_87E1EBD8->flags |= 1;
    D_87E1EBD8->flags &= 0xFFFFFFFD;
}

void func_87E134C0(void) {
    D_87E1EBD8->flags &= 0xFFFFFFFE;
    D_87E1EBD8->target = NULL;
}

extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
void func_87E134E8(void) {
    func_87F0B1A4(D_87E1EBD8->motion, &D_87E1EBD8->slot.model.unk_024.x, D_87E1EBD8->slot.model.unk_024.x + -520.0f,
                  D_87E1EBD8->slot.model.unk_024.y, D_87E1EBD8->slot.model.unk_024.z, 0xF, 0x2000);
    D_87E1EBD8->flags |= 2;
}

void func_87E13558(MinigameModelSlot *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4) {
    if ((D_87E1EBD8->flags & 1) && !(D_87E1EBD8->flags & 2)) {
        if (D_87E1EBD8->target == NULL) {
            D_87E1EBD8->slot.model.unk_024 = arg0->model.unk_024;
            D_87E1EBD8->offset.x = arg1;
            D_87E1EBD8->offset.y = arg2;
            D_87E1EBD8->offset.z = arg3;
            D_87E1EBD8->frame = 0;
        }
        if (D_87E1EBD8->target != arg0) {
            D_87E1EBD8->target = arg0;
            func_87F0B1A4(D_87E1EBD8->motion, &D_87E1EBD8->slot.model.unk_024.x,
                D_87E1EBD8->offset.x + D_87E1EBD8->target->model.unk_024.x,
                D_87E1EBD8->offset.y + D_87E1EBD8->target->model.unk_024.y,
                D_87E1EBD8->offset.z + D_87E1EBD8->target->model.unk_024.z, arg4, 0);
        }
    }
}

void func_87E13654(void) {
    D_87E1EBD8->flags |= 4;
}

void func_87E1366C(void) {
    D_87E1EBD8->flags &= 0xFFFFFFFB;
}

s32 func_87E13688(void) {
    return *(s32 *)(D_87E1EBD8->motion + 0x84) == 0;
}

s32 func_87E1369C(void) {
    s32 result = *(s32 *)(D_87E1EBD8->motion + 0x84) == 0;
    if ((result == 0) && (*(s32 *)(D_87E1EBD8->motion + 0x70) / 2 < *(s32 *)(D_87E1EBD8->motion + 0x6C))) {
        result = 1;
    }
    return result;
}
