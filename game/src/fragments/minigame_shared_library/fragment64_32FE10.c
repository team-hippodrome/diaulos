#include "global.h"
#include "geo.h"
#include "fragment64.h"
#include "44E70.h"
#include "4CC20.h"
#include "3280.h"
#include "38A00.h"
#include "3A00.h"


u8 *func_87F0D1A0(MinigamePlayerGlow *arg0) {
    return &arg0->color.channels.r;
}

/* mkdraft:func_87F0D1A8 begin */


void func_87F0D1A8(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4) {
    f32 frac;
    f32 inv;
    s32 idx;
    s32 next;
    f32 v;

    frac = (f32)(arg3 % arg4) / (f32)arg4;
    idx = (arg3 % (arg2 * arg4)) / arg4;
    inv = 1.0f - frac;
    next = idx + 1;
    if (next >= arg2) {
        next = next - arg2;
    }
    v = frac * *(u8 *)(next * 4 + (u8 *)arg1) + *(u8 *)(idx * 4 + (u8 *)arg1) * inv;
    if (v >= 0.0f) {
        ((u8 *)arg0)[0] = (u8)(s32)(v + 0.5f);
    } else {
        ((u8 *)arg0)[0] = (u8)(s32)(v - 0.5f);
    }
    v = frac * *(u8 *)(next * 4 + 1 + (u8 *)arg1) + *(u8 *)(idx * 4 + 1 + (u8 *)arg1) * inv;
    if (v >= 0.0f) {
        ((u8 *)arg0)[1] = (u8)(s32)(v + 0.5f);
    } else {
        ((u8 *)arg0)[1] = (u8)(s32)(v - 0.5f);
    }
    v = frac * *(u8 *)(next * 4 + 2 + (u8 *)arg1) + *(u8 *)(idx * 4 + 2 + (u8 *)arg1) * inv;
    if (v >= 0.0f) {
        ((u8 *)arg0)[2] = (u8)(s32)(v + 0.5f);
    } else {
        ((u8 *)arg0)[2] = (u8)(s32)(v - 0.5f);
    }
    ((u8 *)arg0)[3] = 0xFF;
}
/* mkdraft:func_87F0D1A8 end */

// The players' highlight (MinigamePlayerGlow, fragment64_shared.h).
// PORT: typed with host structs (were N64 offsets); the N64 offsets are given in fragment64_shared.h.
extern u8 D_87F112F4[];
extern Gfx *func_87F08E3C(void *, s32);
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script); // PORT: as defined in src/40600.c
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data); // PORT: as defined in src/3FBE0.c
extern void GeoNode_SetCallback(S1_GraphNode *arg0, S1_func_D_86002F34_000_010 arg1, void *arg2); // PORT: as defined in src/38A00.c
extern void GeoRender_ApplyMaterialState(void);

#define GLOW_PLAYER(glow, i) ((MinigamePlayerRecord *)MG_SESSION_PLAYER((glow)->session, (i)))

void func_87F0D44C(MinigamePlayerGlow *arg0) {
    func_87F0D1A8(&arg0->color, D_87F112F4, 0x20, arg0->frame, 8);
}

void func_87F0D48C(MinigamePlayerGlow *arg0, u8 *session, void *graph) {
    void *pool;
    MinigameModelSlot *objects;
    MinigamePlayerGlowRing *data;
    s32 i;

    arg0->session = session;
    arg0->frame = 0;
    arg0->geo = NULL;
    func_87F0D44C(arg0);
    ResourceManager_LoadTextureFile(372);
    if (graph != NULL) {
        arg0->displayList = func_87F08E3C(ResourceManager_GetTexture(372, 0), 0x0F000000);
        pool = MainPool_AllocState(main_pool_get_available(), 0);
        arg0->geo = process_geo_layout(pool, D_87F112C0);
        MainPool_FinalizeAllocation(pool);
        objects = main_pool_alloc(4 * sizeof(MinigameModelSlot), 0); // PORT: host sizes (were 1584 and 48)
        data = main_pool_alloc(4 * sizeof(MinigamePlayerGlowRing), 0);
        func_87F0252C(graph, &arg0->pool, objects, 4);
        for (i = 0; i < 4; i++) {
            objects[i].model.unk_000.unk_14 = (intptr_t)&data[i];
            data[i].player = i;
            data[i].source = NULL;
            data[i].owner = arg0;
        }
    }
}

void func_87F0D5B8(MinigamePlayerGlow *arg0) {
    if (func_87F00930() == 0) {
        arg0->frame++;
    }
    func_87F0D44C(arg0);
    func_87F0277C(&arg0->pool);
}

// Draws the highlight picture (texture 0x174) centred on (arg2, arg3) for a player whose record has flag 0x20.
void func_87F0D600(MinigamePlayerGlow *arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4, f32 arg5) {
    u8 *color;
    u16 *image;
    s32 halfW;
    s32 halfH;
    f32 w;
    f32 h;
    f32 sx;
    f32 sy;

    if (GLOW_PLAYER(arg0, arg1)->flags & MG_PLAYER_FLAG20) { // PORT: the flag byte (was bit 13 of the word at 0x14)
        color = func_87F0D1A0(arg0);
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x00504340, 0);
        image = ResourceManager_GetTexture(0x174, 0);
        Texture_LoadBlock((u8 *)image);
        gDPSetCombine(D_800D0510++, 0xFF9BFF, 0xFF36FF7F);
        gDPSetEnvColor(D_800D0510++, color[0], color[1], color[2], color[3]);
        halfW = (6.0f * arg4 >= 0.0f) ? (s32)(6.0f * arg4 + 0.5f) : (s32)(6.0f * arg4 - 0.5f);
        halfH = (4.0f * arg5 >= 0.0f) ? (s32)(4.0f * arg5 + 0.5f) : (s32)(4.0f * arg5 - 0.5f);
        w = (f32)image[0] * arg4;
        h = (f32)image[1] * arg5;
        sx = 1024.0f / arg4;
        sy = 1024.0f / arg5;
        GfxRect_DrawTextured((s16)(arg2 - halfW), (s16)(arg3 - halfH), (s16)(s32)(w + ((w > 0.0f) ? 0.5f : -0.5f)),
                             (s16)(s32)(h + ((h > 0.0f) ? 0.5f : -0.5f)), 0, 0,
                             (s16)(s32)(sx + ((sx > 0.0f) ? 0.5f : -0.5f)), (s16)(s32)(sy + ((sy > 0.0f) ? 0.5f : -0.5f)),
                             0);
        gSPDisplayList(D_800D0510++, D_80094F50);
    }
}

// A ring's callback: at step 2 it follows its source model and takes the highlight colour.
s32 func_87F0D96C(s32 arg0, S1_unk_D_86002F58_004_000 *arg1) {
    MinigamePlayerGlowRing *ring;

    if (arg0 == 2) {
        ring = (MinigamePlayerGlowRing *)arg1->unk_000.unk_14;
        if (ring->source != NULL) {
            arg1->unk_024 = ring->source->unk_024;
            arg1->unk_030 = ring->source->unk_030;
            arg1->unk_01E = ring->source->unk_01E;
            // PORT: by name (unk_03C is a Color_RGBA8_u32, whose bytes are reversed on the host; the renderer reads .r/.g/.b)
            arg1->unk_03C.r = func_87F0D1A0(ring->owner)[0];
            arg1->unk_03C.g = func_87F0D1A0(ring->owner)[1];
            arg1->unk_03C.b = func_87F0D1A0(ring->owner)[2];
            arg1->unk_03C.a = func_87F0D1A0(ring->owner)[3];
        }
    }
    return 1;
}

// In mode 5, draws a ring whose player has flag 0x20, in the highlight colour.
void func_87F0DA08(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *state;
    MinigamePlayerGlowRing *ring;
    Color_RGBA8_u32 *c;

    state = D_8009491C;
    if (arg0 != 5) {
        return;
    }
    ring = (MinigamePlayerGlowRing *)state->unk_000.unk_14;
    if (GLOW_PLAYER(ring->owner, ring->player)->flags & MG_PLAYER_FLAG20) {
        c = &state->unk_03C;
        gDPSetCombine(D_800D0510++, 0xFCFF9BFF, 0xFFFEFE38);
        gDPSetEnvColor(D_800D0510++, c->r, c->g, c->b, c->a); // PORT: by name (was bytes 0..3, reversed on the host)
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(0x174, 0)));
        gSPDisplayList(D_800D0510++, ring->owner->displayList);
        GeoRender_ApplyMaterialState();
    }
}

// Adds a ring for player arg1 that follows the model `source` (another pool's model).
void func_87F0DB3C(MinigamePlayerGlow *arg0, s32 arg1, void *source) {
    MinigameModelSlot *object;
    MinigamePlayerGlowRing *data;

    if (arg0->geo != NULL) {
        object = func_87F025B8(&arg0->pool, NULL);
        if (object != NULL) {
            data = (MinigamePlayerGlowRing *)object->model.unk_000.unk_14;
            ModelRenderer_ClearDisplayObject(&object->model);
            Model_InitDisplayObject((u8 *)&object->model, 0, -1, arg0->geo);
            GeoNode_SetCallback((S1_GraphNode *)&object->model, (S1_func_D_86002F34_000_010)func_87F0D96C, data);
            data->player = arg1;
            data->source = source;
        }
    }
}
