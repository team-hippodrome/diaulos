#include "global.h"
#include "fragment2.h"
#include "47580.h"
#include "3FBE0.h"
#include "3280.h"
#include "3A00.h"
#include "4CC20.h"
#include "geo.h"
// Defined here (pinned at 0x81900820 by datamig_bss.ld) so as1 can fold the
// shared `lui $at` for stores to its fields, as in func_81900020.
static Fragment2State D_81900820;
// FAKE: fills 0x81900DE0..0x81900DFB (D_81900DE0, D_81900DF8 and neighbours)
// so func_8190037C's sBlinkTimer stays at 0x81900DFC.
static u8 sFragment2StatePad[0x1C];

extern S1_GraphNode D_81900DE0[1]; // PORT: a graph container node (was s32)
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void GeoNode_CreateContainer(void *, void *);
// PORT: ModelRenderer_AttachDisplayObjectTo is declared in port_types.h
extern Gfx *func_87F08E3C(void *arg0, s32 arg1);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
void func_81900020(void *arg0) {
    Fragment2State *st = &D_81900820;
    void *pool;
    s32 i;

    D_81900710 = 0x800;
    D_81900714 = 0.0f;
    D_81900DF8 = 0;
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    if (D_81900718 == 0) {
        D_8190083C = process_geo_layout(pool, D_8190071C);
    } else {
        D_8190083C = process_geo_layout(pool, D_81900750);
    }
    MainPool_FinalizeAllocation(pool);
    st->scale = 0.0f;
    st->unk_014 = 0;
    ResourceManager_LoadTextureFile(0x1B1);
    D_81900838 = func_87F08E3C(ResourceManager_GetTexture(0x1B1, 0), 0x0F000000);
    GeoNode_CreateContainer(NULL, D_81900DE0);
    for (i = 0; i < 4; i++) {
        ModelRenderer_AttachDisplayObjectTo(&st->models[i], D_81900DE0);
        st->active[i] = 0;
    }
}

void func_81900154(void) {
    D_81900718 = 1;
}

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
void func_81900164(void *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4) {
    S1_unk_D_86002F58_004_000 *model;

    D_81900820.scale = arg3;
    D_81900820.active[arg4] = 1;
    D_81900820.unk_014 = 0;
    model = &D_81900820.models[arg4];
    Model_InitDisplayObject(model, 0, -1, D_81900820.unk_01C);
    D_81900820.models[arg4].unk_030.z = 0.0f;
    D_81900820.models[arg4].unk_030.y = 0.0f;
    D_81900820.models[arg4].unk_030.x = 0.0f;
    D_81900820.models[arg4].unk_024.x = arg1;
    D_81900820.models[arg4].unk_024.y = arg2;
    D_81900820.models[arg4].unk_000.unk_14 = arg4;
}

// Each active model pulses: both scale fields get half the base scale plus a
// sine-table term (|sin| * half) indexed by the phase in unk_014.
void func_81900214(void *arg0) {
    s16 phase;
    f32 halfA;
    s32 i;
    f32 v;
    f32 a;
    u16 idx;
    f32 two;
    s32 z = 0; // FAKE: zero index gives each state access its own lui
    s32 *active;

    two = 2.0f; // a variable, not a literal, keeps div.s (x / 2.0f becomes mul 0.5)
    active = D_81900820.active;
    for (i = 0; i < 4; i++) {
        idx = (u16)(phase = (&D_81900820)[z].unk_014); // FAKE: s16 middle step
        if (active[i] == 0) {
        } else {
            v = D_80087E50[idx >> 4];
            a = (v < 0.0f) ? -v : v;
            halfA = (&D_81900820)[z].scale / two;
            v = (&D_81900820)[z].scale / two;
            D_81900820.models[i].unk_030.x = D_81900820.models[i].unk_030.y = a * halfA + v;
        }
    }
    (&D_81900820)[z].unk_014 += D_81900710;
}

// Draws three debug readouts while any of the four models is active. The
// readout whose index matches D_81900DF8 blinks: it is hidden for the first
// 10 of every 21 frames. sBlinkTimer lives at 0x81900DFC, past the fragment's
// loaded data (pinned in datamig_bss.ld).
void func_8190037C(s32 arg0) {
    s32 i;
    static s32 sBlinkTimer;
    s32 any = 0;

    for (i = 0; i < 4; i++) {
        if (D_81900820.active[i] == 1) {
            any = 1;
        }
    }
    if (any) {
        Font_ResetDrawState();
        sBlinkTimer++;
        if (sBlinkTimer > 20) {
            sBlinkTimer = 0;
        }
        Font_SetActive(1, 0);
        Font_SetEnvColor(255, 255, 255, 255);
        if (D_81900DF8 != 0 || sBlinkTimer >= 10) {
            Font_PrintfAligned(100, 40, 1, D_81900800, D_81900710);
        }
        if (D_81900DF8 != 1 || sBlinkTimer >= 10) {
            Font_PrintfAligned(100, 50, 1, D_8190080C, D_81900820.scale);
        }
        if (D_81900DF8 != 2 || sBlinkTimer >= 10) {
            Font_PrintfAligned(100, 60, 1, D_81900818, D_81900714);
        }
        Font_EndDraw();
    }
}

/* mkdraft:func_81900500 begin */
// Partial view of the active scene object at D_8009491C: only the field this
// function reads is typed.

// Row of D_81900784. Each channel is stored as its own word (the accesses are
// lw, not lbu) and gDPSetPrimColor/gDPSetEnvColor keep only its low 8 bits.
// The env color reuses primAlpha because the table has no separate env alpha.

extern Fragment2Color D_81900784[];
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void GeoRender_ApplyMaterialState(void);

void func_81900500(s32 arg0, s32 arg1) {
    s32 pad; // FAKE: unused stack slot the retail frame reserves (score 16 without it)
    S1_unk_D_86002F58_004_000 *sceneObject;
    void *asset; // PORT: a pointer (was 32-bit)

    if (arg0 == 5) {
        sceneObject = D_8009491C;
        asset = ResourceManager_GetTexture(0x1B1, 0);
        gDPPipeSync(D_800D0510++);
        gDPSetPrimColor(D_800D0510++, 0, 0,
                        D_81900784[sceneObject->unk_000.unk_14].primRed,
                        D_81900784[sceneObject->unk_000.unk_14].primGreen,
                        D_81900784[sceneObject->unk_000.unk_14].primBlue,
                        D_81900784[sceneObject->unk_000.unk_14].primAlpha);
        gDPSetEnvColor(D_800D0510++,
                       D_81900784[sceneObject->unk_000.unk_14].envRed,
                       D_81900784[sceneObject->unk_000.unk_14].envGreen,
                       D_81900784[sceneObject->unk_000.unk_14].envBlue,
                       D_81900784[sceneObject->unk_000.unk_14].primAlpha);
        gDPSetCombine(D_800D0510++, 0x30B3FF, 0x5FFEFE38);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)asset));
        gSPDisplayList(D_800D0510++, D_81900838);
        GeoRender_ApplyMaterialState();
    }
}
/* mkdraft:func_81900500 end */

// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern S1_GraphNode D_81900DE0[1]; // PORT: a graph container node (was s32)
void func_819006A0(void *arg0)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        ModelRenderer_ClearDisplayObject(&D_81900820.models[i]);
        D_81900820.active[i] = 0;
    }
    D_81900834 = 0;
}
