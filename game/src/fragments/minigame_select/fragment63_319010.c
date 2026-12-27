#include "global.h"
#include "DiaulosPort.h" // PORT: Port_StickClaim (analog to digital)
#include "fragment64_shared.h"
#include "geo.h"
#include "color_adjustment.h"
#include "fragment63.h"
#include "dp_intro.h"
#include "fragments/minigame_actor_framework/fragment48.h"
#include "fragments/minigame_physics_support/fragment65.h"
#include "4CC20.h"
#include "3280.h"
#include "3FBE0.h"
#include "3D630.h"
#include "40600.h"
#include "36300.h"
#include "39C70.h"
#include "controller.h"

// The die camera node: the geo root's +0xC field (N64 offset), typed as in fragment63_303990.
#define DICE_CAMERA(dice) (((S1_unk_D_86002F58_004_000_000 *)(dice)->geo)->unk_0C)

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void *ModelLibrary_BuildFirstModel(void *, s32);
// PORT: ResourceManager_LoadTextureFile is declared in 4CC20.h
// PORT: ModelLibrary_Load is declared in 4CC20.h
// PORT: main_pool_get_available is declared in main_pool.h
void* GeoNode_CreateContainer(void*, void*);



extern void GeoCamera_SetEyeAtUp(void *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, u16 arg7);// PORT: as defined in game/src/38A00.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: func_87F025B8 is declared in port_types.h
extern void func_87F0455C(void);
// PORT: func_87F04314 is declared in fragment64_shared.h
// Sets the die physics' tuning and registers them with the debug editor.
void func_87E156A0(MinigameDice *arg0) {
    MinigameDiePhysics *physics = &arg0->physics;

    physics->gravity = -0.1f;
    physics->damping = 0.9999f;
    physics->spring = 0.7f;
    physics->shot = 1.09f;
    func_87F0455C();
    func_87F04314(0, 0, 0, "GRAVITY", 12, 0, 10, 3, 3, &physics->gravity, &D_87F0FB6C, &D_87F0FB70);
    func_87F04314(0, 0, 1, "VL DEC ", 12, 1, 10, 3, 7, &physics->damping, &D_87F0FB6C, &D_87F0FB70);
    func_87F04314(0, 0, 2, "SPRING ", 12, 2, 10, 3, 3, &physics->spring, &D_87F0FB6C, &D_87F0FB70);
    func_87F04314(0, 0, 3, "SHOT   ", 12, 3, 10, 3, 3, &physics->shot, &D_87F0FB6C, &D_87F0FB70);
}

void func_87E15874(f32 *arg0, f32 *arg1, f32 *arg2) {
    arg0[0] = arg1[0] * arg2[0] + arg1[1] * arg2[4] + arg1[2] * arg2[8] + arg2[12];
    arg0[1] = arg1[0] * arg2[1] + arg1[1] * arg2[5] + arg1[2] * arg2[9] + arg2[13];
    arg0[2] = arg1[0] * arg2[2] + arg1[1] * arg2[6] + arg1[2] * arg2[10] + arg2[14];
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *Texture_GetData(u8 *);
extern void GeoRender_ApplyMaterialState(void);
void func_87E15920(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    void *temp_v0;
    if (arg0 == 5) {
        context = D_8009491C;
        temp_v0 = context->unk_000.unk_14;
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCFC38);
        gSPSegment(D_800D0510++, 0xF,
                   Texture_GetData((u8 *)ResourceManager_GetTexture(
                       0x1B2, ((s32)context->unk_03C.rgba) + 2)));
        gSPDisplayList(D_800D0510++, ((MinigameDiePhysics *)temp_v0)->displayList); // PORT: typed (was N64 +0x108)
        GeoRender_ApplyMaterialState();
    }
}
void func_87E15920_padding(void) {}

void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: ResourceManager_GetTexture is declared in port_types.h
Gfx *func_87F08E3C(void *arg0, s32 arg1);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
void func_87E15A08(MinigameDiePhysics *arg0) {
    void *pool;

    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->geo = process_geo_layout(pool, D_87E1B310);
    MainPool_FinalizeAllocation(pool);
    arg0->displayList = func_87F08E3C(ResourceManager_GetTexture(0x1B2, 6), 0x0F000000);
}

void func_87E15A78(void *arg0) {
    if (((*(f32 *)((u8 *)(arg0) + (0))) == 0.0f) && ((*(f32 *)((u8 *)(arg0) + (4))) == 0.0f) && ((*(f32 *)((u8 *)(arg0) + (8))) == 0.0f)) {
        (*(f32 *)((u8 *)(arg0) + (0))) = 1.0f;
    }
}

extern void Vec3f_Normalize(f32 *);
extern void Vec3f_CrossProduct(f32 *, f32 *, f32 *);
extern Vec3f *Vec3f_SetComponentsDuplicate(Vec3f *arg0, f32 x, f32 y, f32 z); // PORT: as defined in src/36300.c
extern f32 D_87E1B344[][3];
void func_87E15AD0(f32 *arg0) {
    s32 stride; // FAKE: a variable stride keeps the three element addresses as i * 6 products
    f32 px;
    f32 py;
    f32 pz;
    s32 pad[3]; // FAKE
    f32 v80[3];
    f32 v74[3];
    f32 v68[3];
    u32 a;
    u32 b;
    u32 c;
    s32 i;
    f32 x;

    a = Math_NextLcg();
    b = Math_NextLcg();
    c = Math_NextLcg();
    Vec3f_SetComponentsDuplicate(v80, Port_IdoU32ToF32(a) / 4294967296.0f * 2.0f - 1.0f, Port_IdoU32ToF32(b) / 4294967296.0f * 2.0f - 1.0f,
                                 Port_IdoU32ToF32(c) / 4294967296.0f * 2.0f - 1.0f);
    func_87E15A78(v80);
    Vec3f_Normalize(v80);
    a = Math_NextLcg();
    b = Math_NextLcg();
    c = Math_NextLcg();
    // FAKE: the 1.00f spelling stops IDO from sharing the 1.0f register with the first vector
    Vec3f_SetComponentsDuplicate(v68, Port_IdoU32ToF32(a) / 4294967296.0f * 2.0f - 1.00f, Port_IdoU32ToF32(b) / 4294967296.0f * 2.0f - 1.00f,
                                 Port_IdoU32ToF32(c) / 4294967296.0f * 2.0f - 1.00f);
    func_87E15A78(v68);
    Vec3f_Normalize(v68);
    Vec3f_CrossProduct(v74, v68, v80);
    Vec3f_Normalize(v74);
    Vec3f_CrossProduct(v68, v80, v74);
    Vec3f_Normalize(v68);
    arg0[0] = v80[0];
    arg0[1] = v80[1];
    arg0[2] = v80[2];
    arg0[3] = 0.0f;
    arg0[4] = v74[0];
    arg0[5] = v74[1];
    arg0[6] = v74[2];
    arg0[7] = 0.0f;
    arg0[8] = v68[0];
    arg0[9] = v68[1];
    arg0[10] = v68[2];
    arg0[11] = 0.0f;
    arg0[12] = x = 0.0f;
    arg0[13] = 600.0f;
    stride = 6;
    arg0[14] = x;
    arg0[15] = 1.0f;
    for (i = 0; i < 8; i++) {
        px = D_87E1B344[i][0] + x;
        py = D_87E1B344[i][1] + 600.0f;
        pz = D_87E1B344[i][2] + x;
        Vec3f_SetComponentsDuplicate(&arg0[16 + i * stride], px, py, pz);
        Vec3f_SetComponentsDuplicate(&arg0[19 + i * stride], 0.0f, 0.0f, 0.0f);
        func_87E15874(&arg0[16 + i * stride], D_87E1B344[i], arg0);
        arg0[19 + i * 6] += x;
        arg0[20 + i * 6] += x;
        arg0[21 + i * 6] += x;
    }
}

void func_87E15E18(f32 *arg0, f32 *arg1, s32 *arg2, s32 arg3) {
    s32 i;
    f32 *p;

    arg0[0] = 0.0f;
    arg0[1] = 0.0f;
    arg0[2] = 0.0f;
    for (i = 0; i < arg3; ++i) {
        p = (f32 *)((u8 *)arg1 + arg2[i] * 0x18);
        arg0[0] += p[0];
        arg0[1] += p[1];
        arg0[2] += p[2];
    }
    arg0[0] /= arg3;
    arg0[1] /= arg3;
    arg0[2] /= arg3;
}

extern void func_87E15E18(f32 *, f32 *, s32 *, s32);
extern void Vec3f_Normalize(f32 *);
void func_87E1614C(f32 *arg0, f32 *arg1, s32 *arg2, s32 arg3, s32 *arg4, s32 arg5) {
    s32 pad;
    f32 first[3];
    f32 second[3];

    func_87E15E18(first, arg1, arg2, arg3);
    func_87E15E18(second, arg1, arg4, arg5);
    arg0[0] = second[0] - first[0];
    arg0[1] = second[1] - first[1];
    arg0[2] = second[2] - first[2];
    if ((arg0[0] != 0.0f) || (arg0[1] != 0.0f) || (arg0[2] != 0.0f)) {
        Vec3f_Normalize(arg0);
    }
}

extern void Vec3f_CrossProduct(f32 *, f32 *, f32 *);
extern void Vec3f_Normalize(f32 *);
void func_87E16200(f32 *arg0, f32 *arg1, f32 *arg2) {
    f32 v64[3];
    f32 v58[3];
    f32 v4C[3];
    f32 v40[3];
    f32 v34[3];
    f32 v28[3];
    Vec3f_CrossProduct(v40, arg2, arg0);
    Vec3f_Normalize(v40);
    Vec3f_CrossProduct(v28, arg0, arg1);
    Vec3f_Normalize(v28);
    Vec3f_CrossProduct(v58, arg1, arg2);
    Vec3f_Normalize(v58);
    Vec3f_CrossProduct(v34, arg0, arg1);
    Vec3f_Normalize(v34);
    Vec3f_CrossProduct(v64, arg1, arg2);
    Vec3f_Normalize(v64);
    Vec3f_CrossProduct(v4C, arg2, arg0);
    Vec3f_Normalize(v4C);
    arg0[0] += v58[0] + v64[0]; arg0[1] += v58[1] + v64[1]; arg0[2] += v58[2] + v64[2];
    arg0[0] /= 3.0f; arg0[1] /= 3.0f; arg0[2] /= 3.0f;
    Vec3f_Normalize(arg0);
    arg1[0] += v40[0] + v4C[0]; arg1[1] += v40[1] + v4C[1]; arg1[2] += v40[2] + v4C[2];
    arg1[0] /= 3.0f; arg1[1] /= 3.0f; arg1[2] /= 3.0f;
    Vec3f_Normalize(arg1);
    arg2[0] += v28[0] + v34[0]; arg2[1] += v28[1] + v34[1]; arg2[2] += v28[2] + v34[2];
    arg2[0] /= 3.0f; arg2[1] /= 3.0f; arg2[2] /= 3.0f;
    Vec3f_Normalize(arg2);
}

void func_87E1643C(void *arg0, void *arg1, void *arg2, void *arg3) {
    (*(f32 *)((u8 *)(arg0) + (0))) = (f32) (*(f32 *)((u8 *)(arg1) + (0)));
    (*(f32 *)((u8 *)(arg0) + (4))) = (f32) (*(f32 *)((u8 *)(arg1) + (4)));
    (*(f32 *)((u8 *)(arg0) + (8))) = (f32) (*(f32 *)((u8 *)(arg1) + (8)));
    (*(f32 *)((u8 *)(arg0) + (0x10))) = (f32) (*(f32 *)((u8 *)(arg2) + (0)));
    (*(f32 *)((u8 *)(arg0) + (0x14))) = (f32) (*(f32 *)((u8 *)(arg2) + (4)));
    (*(f32 *)((u8 *)(arg0) + (0x18))) = (f32) (*(f32 *)((u8 *)(arg2) + (8)));
    (*(f32 *)((u8 *)(arg0) + (0x20))) = (f32) (*(f32 *)((u8 *)(arg3) + (0)));
    (*(f32 *)((u8 *)(arg0) + (0x24))) = (f32) (*(f32 *)((u8 *)(arg3) + (4)));
    (*(f32 *)((u8 *)(arg0) + (0x28))) = (f32) (*(f32 *)((u8 *)(arg3) + (8)));
}

extern void func_87E1614C(f32 *, f32 *, s32 *, s32, s32 *, s32);
void func_87E16488(void *arg0) {
    f32 *p;
    s32 i;
    f32 v4C[3];
    f32 v40[3];
    f32 v34[3];
    f32 count = 8.0f;

    *(f32 *)((u8 *)arg0 + 0x30) = 0.0f;
    *(f32 *)((u8 *)arg0 + 0x34) = 0.0f;
    *(f32 *)((u8 *)arg0 + 0x38) = 0.0f;
    p = (f32 *)((u8 *)arg0 + 0x40);
    for (i = 0; i < 8; i++) {
        *(f32 *)((u8 *)arg0 + 0x30) += p[0];
        *(f32 *)((u8 *)arg0 + 0x34) += p[1];
        *(f32 *)((u8 *)arg0 + 0x38) += p[2];
        p += 6;
    }
    *(f32 *)((u8 *)arg0 + 0x30) /= count;
    *(f32 *)((u8 *)arg0 + 0x34) /= count;
    *(f32 *)((u8 *)arg0 + 0x38) /= count;
    func_87E1614C(v4C, (f32 *)((u8 *)arg0 + 0x40), D_87E1B3A4, 4, D_87E1B3B4, 4);
    func_87E1614C(v40, (f32 *)((u8 *)arg0 + 0x40), D_87E1B3C4, 4, D_87E1B3D4, 4);
    func_87E1614C(v34, (f32 *)((u8 *)arg0 + 0x40), D_87E1B3E4, 4, D_87E1B3F4, 4);
    func_87E16200(v4C, v40, v34);
    func_87E1643C(arg0, v4C, v40, v34);
}

extern f32 D_87E1B344[8][3];


void func_87E16738(void *arg0) {
    f32 *p;
    s32 i;
    f32 vec[3];
    f32 d0, d1, d2;

    p = (f32 *)((u8 *)arg0 + 0x40);
    for (i = 0; i < 8; i++, p += 6) {
        p[3] *= ((MinigameDiePhysics *)arg0)->damping;
        p[4] *= ((MinigameDiePhysics *)arg0)->damping;
        p[5] *= ((MinigameDiePhysics *)arg0)->damping;
        p[4] += ((MinigameDiePhysics *)arg0)->gravity;
        func_87E15874(vec, D_87E1B344[i], arg0);
        d0 = vec[0] - p[0];
        d1 = vec[1] - p[1];
        d2 = vec[2] - p[2];
        p[3] += d0 * ((MinigameDiePhysics *)arg0)->spring;
        p[4] += d1 * ((MinigameDiePhysics *)arg0)->spring;
        p[5] += d2 * ((MinigameDiePhysics *)arg0)->spring;
        p[0] = vec[0];
        p[1] = vec[1];
        p[2] = vec[2];
        p[0] += p[3];
        p[1] += p[4];
        p[2] += p[5];
    }
}

extern void func_87C037C0(void *, void *);
extern void Audio_PlaySoundForPlayer(u16, u8, void *);

// Bounces the 8 records at arg0+0x40 (6 floats each: position, then velocity) off y = 0, playing
// sound 0x8F01 when the rebound exceeds 5, and clamps x to -500..2700 and z to -1600..500 while
// the word at D_87E1EC88+4 is below 60.
void func_87E16894(void *arg0) {
    s32 i;
    f32 *p;
    s8 pos[4]; // PORT: func_87C03B60's screen position (was one f32 for the frame size; it writes two bytes)

    p = (f32 *)((u8 *)arg0 + 0x40);
    for (i = 0; i != 8; i++, p += 6) {
        if (p[1] < 0.0f) {
            p[1] = 0.0f;
            p[4] *= -1.2f;
            p[3] *= 0.3f;
            p[5] *= 0.3f;
            if (p[4] > 5.0f) {
                func_87C037C0(D_87E1EC88->projection, DICE_CAMERA(D_87E1EC88));
                func_87C03B60(D_87E1EC88->projection, (Vec3f *)p, pos);
                Audio_PlaySoundForPlayer(0x8F01, D_87E1EC88->port, pos);
            }
        }
        if (D_87E1EC88->frames < 60) {
            if (p[0] < -500.0f) {
                p[0] = -500.0f;
                p[3] *= -0.4f;
            }
            if (p[0] > 2700.0f) {
                p[0] = 2700.0f;
                p[3] *= -0.4f;
            }
            if (p[2] < -1600.0f) {
                p[2] = -1600.0f;
                p[5] *= -0.4f;
            }
            if (p[2] > 500.0f) {
                p[2] = 500.0f;
                p[5] *= -0.4f;
            }
        }
    }
}

extern Vec3f *Vec3f_SetComponentsDuplicate(Vec3f *arg0, f32 x, f32 y, f32 z); // PORT: as defined in src/36300.c
extern void Vec3f_Normalize(f32 *);
extern void Vec3f_CrossProduct(f32 *, f32 *, f32 *);
void func_87E16AA4(void *arg0) {
    f32 v0[3];
    f32 v1[3];
    f32 v2[3];
    u8 pad[72];
    Vec3f_SetComponentsDuplicate(v0, *(f32 *)((u8 *)arg0 + 0), *(f32 *)((u8 *)arg0 + 4), *(f32 *)((u8 *)arg0 + 8));
    Vec3f_SetComponentsDuplicate(v1, *(f32 *)((u8 *)arg0 + 0x10), *(f32 *)((u8 *)arg0 + 0x14), *(f32 *)((u8 *)arg0 + 0x18));
    Vec3f_SetComponentsDuplicate(v2, *(f32 *)((u8 *)arg0 + 0x20), *(f32 *)((u8 *)arg0 + 0x24), *(f32 *)((u8 *)arg0 + 0x28));
    Vec3f_Normalize(v0);
    Vec3f_CrossProduct(v1, v2, v0);
    Vec3f_Normalize(v1);
    Vec3f_CrossProduct(v2, v0, v1);
    Vec3f_Normalize(v2);
    func_87E1643C(arg0, v0, v1, v2);
}

extern Vec3f *Vec3f_SetComponentsDuplicate(Vec3f *arg0, f32 x, f32 y, f32 z); // PORT: as defined in src/36300.c
// The file declares D_800CE060 as u8[] further down (line ~544), so a typed
// `extern ControllerState D_800CE060[4]` is a hard conflicting-types error at
// that later declaration. The array-pointer cast below keeps the declaration
// compatible while giving ugen the *array* subscript lowering (base web created
// before the index-scale multiply) that the retail object shows.


void func_87E16B50(void *arg0) {
    f32 direction[3];
    // FAKE: no source object. The 56 bytes leave frame bytes 0x4C-0x8B unreferenced
    // as in the target and place direction at 0x8C with vec at 0x40.
    u8 pad[56];
    f32 *src;
    f32 *dst;
    f32 vec[3];
    ControllerState *ctrl;

    // Store through a different symbol label at the same address (D_87E1B3F4+0x10
    // == D_87E1B404): uopt shares a symbol address across references, and the
    // retail object has two folded lui/%lo references instead of a base register.
    *(s32 *)((u8 *)D_87E1B3F4 + 0x10) = D_87E1B404 + 1;
    if ((1 << D_87E1EC88->port) & D_87E1EC88->session[0x2182]) {
        // Array-pointer cast, not ((CtrlTemp *)D_800CE060)[i]: the array
        // subscript shares one base+index web with the two reads below and
        // emits lui a2 / addiu a2 / addu a0,a2,t3 / move v1,a0 as retail.
        ctrl = &D_800CE060[D_87E1EC88->port];
        Port_StickClaim(PORT_STICK_XY); // PORT: the stick is read here (analog to digital leaves it alone)
        if (ctrl->stickXNorm != 0.0f || ctrl->stickYNorm != 0.0f) {
            direction[0] = ctrl->stickXNorm;
            direction[2] = -ctrl->stickYNorm;
        } else {
            // (x > 0) rather than (x != 0) selects the slt-zero compare the target uses.
            direction[0] = (f32)(((ctrl->buttonsHeld & 0x100) > 0) - ((ctrl->buttonsHeld & 0x200) > 0)) * 64.0f;
            direction[2] = (f32)(((ctrl->buttonsHeld & 0x400) > 0) - ((ctrl->buttonsHeld & 0x800) > 0)) * 64.0f;
        }
        direction[1] = 0.0f;
        if (direction[0] != direction[1] * 0.0f || direction[1] != 0.0f || direction[2] != direction[1]) {
            direction[2] = 0.0f;
            direction[0] *= 0.0390625f;
            func_87D00354(arg0, direction);
        }
    }
    // Reached on both guard outcomes; the board writes and trail below are not guarded.
    direction[0] = 0.8f;
    // Integer 0 keeps this store off the guard's constant zero register: the target
    // materializes a fresh zero (mtc1 $zero,$ft1) at .L87E16CD0.
    direction[1] = 0;
    direction[2] = -3.2f;
    func_87D00354(arg0, direction);
    func_87E16AA4(arg0);
    *(f32 *)((u8 *)arg0 + 0x34) = 600.0f;
    // Integer 0 in both zero stores. Written as 0.0f they merge with the guard's
    // constant zero, which then occupies a callee-saved FP register and adds
    // sdc1/bump of the frame to 0xA0.
    *(f32 *)((u8 *)arg0 + 0x30) = 0;
    *(f32 *)((u8 *)arg0 + 0x38) = 0;
    *(f32 *)((u8 *)arg0 + 0x3C) = 1.0f;
    // dst before src: the target emits addiu $s0,$s4,0x40 ahead of the two symbol bases.
    dst = (f32 *)((u8 *)arg0 + 0x40);
    src = (f32 *)D_87E1B344; do {
        func_87E15874(vec, src, arg0);
        dst[3] = vec[0] - dst[0];
        dst[4] = vec[1] - dst[1];
        dst[5] = vec[2] - dst[2];
        Vec3f_SetComponentsDuplicate(dst, vec[0], vec[1], vec[2]);
        src += 3;
        dst += 6;
    } while (src != (f32 *)D_87E1B3A4);
}

void func_87E16DC0(void *a0) {
    u8 *arg0 = a0;
    f32 acc[3];
    f32 zero;
    s32 pad; // FAKE
    f32 *p;
    f32 *base;
    s32 i;

    base = (f32 *)(arg0 + 0x40);
    // PORT: decomp FAKE dropped: it reads an uninitialised local (UB; clang may compile the path into a trap)
    p = base;
    for (i = 0; i < 8; i++) {
        p[3] += 3.0f * ((MinigameDiePhysics *)arg0)->shot;
        if (zero) {} // FAKE
        p[4] += 20.0f * ((MinigameDiePhysics *)arg0)->shot;
        p[5] += -0.7f * ((MinigameDiePhysics *)arg0)->shot;
        p += 6;
    }
    zero = 0.0f;
    Vec3f_SetComponentsDuplicate(acc, zero, zero, 0.0f);
    p = base;
    for (i = 0; i < 8; i++) {
        acc[0] += p[3];
        acc[1] += p[4];
        acc[2] += p[5];
        p += 6;
    }
}

void func_87E16FC4(void *arg0) {
    s32 i;

    switch (D_87E1EC88->phase) {
    case 1:
        for (i = 0; i < ((((60.0f / Display_GetRefreshRate() * 8.0f)) >= 0.0f) ? (s32)((60.0f / Display_GetRefreshRate() * 8.0f) + 0.5f) : (s32)((60.0f / Display_GetRefreshRate() * 8.0f) - 0.5f)); i++) {
            func_87E16B50(arg0);
        }
        break;
    case 2:
        D_87E1EC88->frames = 0;
        func_87E16DC0(arg0);
        break;
    case 3:
        for (i = 0; i < ((((60.0f / Display_GetRefreshRate() * 20.0f)) >= 0.0f) ? (s32)((60.0f / Display_GetRefreshRate() * 20.0f) + 0.5f) : (s32)((60.0f / Display_GetRefreshRate() * 20.0f) - 0.5f)); i++) {
            func_87E16738(arg0);
            func_87E16894(arg0);
            func_87E16488(arg0);
        }
        break;
    case 4:
    case 5:
        break;
    }
}

s32 func_87E172F0(f32 arg0, f32 arg1, s32 arg2) {
    s32 result;
    result = 0;
    if (0.99f < arg1) {
        result = 1;
    } else if (arg1 < -0.99f) {
        result = -1;
    }
    return result;
}

s32 func_87E1733C(u8 *arg0) {
    u8 pad[8];
    f32 value;
    s32 result = -1;

    value = func_87E172F0(*(f32 *)(arg0 + 0), *(f32 *)(arg0 + 4), *(s32 *)(arg0 + 8));
    if (value != 0.0f) {
        if (value == 1.0f) {
            result = 3;
        } else {
            result = 2;
        }
    } else {
        value = func_87E172F0(*(f32 *)(arg0 + 0x10), *(f32 *)(arg0 + 0x14), *(s32 *)(arg0 + 0x18));
        if (value != 0.0f) {
            if (value == 1.0f) {
                result = 0;
            } else {
                result = 5;
            }
        } else {
            value = func_87E172F0(*(f32 *)(arg0 + 0x20), *(f32 *)(arg0 + 0x24), *(s32 *)(arg0 + 0x28));
            if (value != 0.0f) {
                if (value == 1.0f) {
                    result = 1;
                } else {
                    result = 4;
                }
            }
        }
    }
    return result;
}

/* mkdraft:func_87E17484 begin */
extern Vec3f *Vec3f_SetComponentsDuplicate(Vec3f *arg0, f32 x, f32 y, f32 z); // PORT: as defined in src/36300.c
f32 sqrtf(f32);


s32 func_87E17484(void *arg0) {
    f32 *p;
    s32 result;
    s32 i;
    f32 sum[3];

    result = 0;
    Vec3f_SetComponentsDuplicate(sum, 0.0f, 0.0f, 0.0f);
    p = (f32 *)((u8 *)arg0 + 0x40);
    for (i = 0; i < 8; i++) {
        sum[0] += p[3];
        sum[1] += p[4];
        sum[2] += p[5];
        p += 6;
    }
    sum[0] /= 8;
    sum[1] /= 8;
    sum[2] /= 8;
    *(f32 *)((u8 *)arg0 + 0x100) = sqrtf(sum[2] * sum[2] + (sum[1] * sum[1] + sum[0] * sum[0]));
    if (*(f32 *)((u8 *)arg0 + 0x100) < 0.025f && -0.025f < *(f32 *)((u8 *)arg0 + 0x100)) {
        result = 1;
    }
    return result;
}
/* mkdraft:func_87E17484 end */

// The die camera, from the scalars at die +0x1158 (unk_func_87F0C358).
s32 func_87E176A0(s32 arg0, void *arg1) { // PORT: arg1 is the camera node (a pointer; was s32, which truncated it)
    f32 *camera = D_87E1EC88->camera;

    GeoCamera_SetEyeAtUp(arg1, camera[0], camera[1], camera[2], camera[3], camera[4], camera[5], 0);
    return 1;
}

// In mode 5, draws the die (unk_14 is the die; N64 +0x18 is its display list).
void func_87E176FC(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameDice *dice;

    if (arg0 == 5) {
        context = D_8009491C;
        dice = (MinigameDice *)context->unk_000.unk_14;
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCFC38);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(0x1B2, 6)));
        gSPDisplayList(D_800D0510++, dice->displayList);
        GeoRender_ApplyMaterialState();
    }
}
void func_87E176FC_padding(void) {}

// The die model's update: sounds by phase, then the physics matrix.
void func_87E177E0(void) {
    MinigameModelSlot *slot = D_87F119DC;
    s8 screen[8];

    func_87C037C0(D_87E1EC88->projection, DICE_CAMERA(D_87E1EC88));
    func_87C03B60(D_87E1EC88->projection, (Vec3f *)&slot->model.unk_024, screen);
    switch (D_87E1EC88->phase) {
    case 0:
    case 2:
    case 4:
        break;
    case 1:
        Audio_PlaySoundForPlayer(0xC009, D_87E1EC88->port, screen);
        break;
    case 3:
        if (slot->flags & 0x20000000) {
            Audio_PlaySoundForPlayer(0xCF0D, D_87E1EC88->port, screen);
            slot->flags &= ~0x20000000;
        }
        break;
    case 5:
        slot->model.unk_030.x *= 0.8f;
        slot->model.unk_030.y *= 0.8f;
        slot->model.unk_030.z *= 0.8f;
        break;
    }
    MtxF_Copy((void *)&slot->model.unk_060, D_87E1EC88->physics.matrix);
}

void func_87E17928(MinigameDice *arg0) {
    MinigameModelSlot *entry;
    f32 scale;

    entry = func_87F025B8(&arg0->pool, func_87E177E0);
    if (entry != NULL) {
        ModelRenderer_ClearDisplayObject(&entry->model);
        Model_InitDisplayObject((u8 *)&entry->model, 0, -1, arg0->model);
        scale = 1.2f;
        entry->model.unk_000.unk_01 &= ~1;
        entry->model.unk_000.unk_02 |= 0x10;
        entry->model.unk_030.x = scale;
        entry->model.unk_030.y = scale;
        entry->model.unk_030.z = scale;
        entry->model.unk_024.x = -1000.0f;
        entry->model.unk_024.y = 0.0f;
        entry->model.unk_024.z = 1000.0f;
        entry->unk_10.x = 80.0f;
        entry->unk_10.y = 400.0f;
        entry->unk_10.z = -20.0f;
    }
}

extern void func_87F0C094(void *, f32, f32, f32, f32, s32, s32);
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script); // PORT: as defined in game/src/40600.c
extern Gfx *func_87F08E3C(void *arg0, s32 arg1); // PORT: as defined in fragment64_32AEF0.c

void func_87E179F4(MinigameDice *arg0, u8 *session) {
    void *pool;

    D_87E1EC88 = arg0;
    arg0->frames = 0;
    arg0->session = session;
    arg0->phase = 0;
    func_87E156A0(arg0);
    func_87F0C094(arg0->camera, 1274.0f, 945.0f, -1018.0f, 7139.0f, -0x238E, 0);
    ResourceManager_LoadTextureFile(0x1B2);
    ModelLibrary_Load(0x98);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->geo = process_geo_layout(pool, D_87E1B270);
    arg0->model = ModelLibrary_BuildFirstModel(pool, 0x98); // PORT: pool and result are pointers
    arg0->shadowGeo = process_geo_layout(pool, D_87E1B2DC);
    MainPool_FinalizeAllocation(pool);
    arg0->displayList = func_87F08E3C(ResourceManager_GetTexture(0x1B2, 6), 0x0F000000);
    GeoNode_CreateContainer(0, &D_87E1EC70);
    func_87F0252C(&D_87E1EC70, &arg0->pool, arg0->slots, 2);
    func_87F0252C(&D_87E1EC70, &arg0->physics.pool, arg0->physics.slots, 8);
    func_87E15A08(&arg0->physics);
}

extern void Audio_PlayDefaultSound(s32);

// Runs the die: a human port throws it with A, a computer port after a random wait.
s32 func_87E17B34(MinigameDice *arg0) {
    s32 result = 0;
    s8 value;

    D_87E1EC88 = arg0;
    arg0->frames++;
    arg0->thrown = 0;
    if (arg0->phase != 0) {
        func_87E16FC4(&arg0->physics);
    }
    switch (arg0->phase) {
    case 1:
        if ((1 << arg0->port) & arg0->session[0x2182]) {
            if (D_800CE060[arg0->port].buttonsPressed & 0x8000) { // PORT: indexed (was port * 40 + 8)
                arg0->phase = 2;
            }
        } else if ((u32)arg0->frames > ((Math_NextLcg() % 31u) + 15u)) {
            arg0->phase = 2;
        }
        if (arg0->phase == 2) {
            arg0->slots[0].flags |= 0x20000000; // PORT: the first slot's flag word (N64 die +0x3C)
            arg0->thrown = 1;
        }
        break;
    case 2:
        arg0->phase = 3;
        break;
    case 3:
        if (func_87E17484(&arg0->physics)) {
            value = func_87E1733C((u8 *)&arg0->physics);
            arg0->result = value;
            if (value != -1) {
                arg0->phase = 4;
                arg0->frames = 0;
                Audio_PlayDefaultSound(0xCF0A);
            }
        }
        break;
    case 4:
        if (arg0->frames >= Display_GetRefreshRate() / 3) {
            arg0->phase = 5;
        }
        break;
    case 5:
        result = 1;
        break;
    }
    func_87F0277C(&arg0->pool);
    return result;
}

extern void GfxImage_ClearDepthRectangle(Gfx **, s32, s32, s32, s32);
extern void Geo_RenderRootNode(u8 *node); // PORT: as defined in game/src/39C70.c

void func_87E17D40(MinigameDice *arg0) {
    D_87E1EC88 = arg0;
    GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 320, 240);
    Geo_RenderRootNode(arg0->geo);
}

// Resets the die for port arg1's throw.
void func_87E17DAC(MinigameDice *arg0, s32 arg1) {
    MinigameModelSlot *slot;

    D_87E1EC88 = arg0;
    func_87F02684(&arg0->pool);
    func_87E17928(arg0);
    arg0->result = -1;
    arg0->frames = 0;
    arg0->port = arg1;
    arg0->phase = 1;
    slot = &arg0->slots[0];
    slot->model.unk_000.unk_01 |= 1;
    slot->model.unk_030.x = 1.2f;
    slot->model.unk_030.y = 1.2f;
    slot->model.unk_030.z = 1.2f;
    slot->model.unk_024.x = -1000.0f;
    slot->model.unk_024.y = 0.0f;
    slot->model.unk_024.z = 1000.0f;
    slot->unk_10.x = 80.0f;
    slot->unk_10.y = 400.0f;
    slot->unk_10.z = -20.0f;
    // PORT: the N64 also sets bit 0 of die byte 0x1BD, byte 1 of the unused second slot's prev pointer; dropped.
    func_87E15AD0(arg0->physics.matrix);
}

s32 func_87E17EA8(MinigameDice *arg0) {
    return arg0->phase == 5;
}

s32 func_87E17EB8(MinigameDice *arg0) {
    return arg0->thrown == 1;
}

s32 func_87E17EC8(MinigameDice *arg0) {
    return arg0->phase;
}

// The rules flow (MinigameRulesFlow, fragment63.h): CPU level menu, player menu, then the second level menu.
// PORT: typed with host structs (were N64 offsets). The session record keeps its N64 layout.
#define SESSION_S32(flow, offset) (*(s32 *)((flow)->session + (offset)))

void func_87E17ED0(MinigameRulesFlow *arg0) {
    main_pool_push_state(0x4D51454A);
    func_87E03594(&arg0->playerMenu, arg0->session);
    func_87E03CEC(&arg0->playerMenu);
}

void func_87E17F14(MinigameRulesFlow *arg0) {
    func_87E03D28(&arg0->playerMenu);
    func_87E01628();
    main_pool_pop_state(0x4D51454A);
}

void func_87E17F48(void) {
    func_87E01628();
    main_pool_pop_state(0x4D514D53);
}

void func_87E17F74(MinigameRulesFlow *arg0, u8 *arg1) {
    main_pool_push_state(0x4D514D53);
    arg0->session = arg1;
    switch (SESSION_S32(arg0, 0x21F8)) {
    case 0:
    case 1:
        arg0->step = 1;
        func_87E18A14(&arg0->cpuMenu, SESSION_S32(arg0, 0x2200), 0x2C);
        break;
    case 2:
        arg0->step = 3;
        func_87E17ED0(arg0);
        break;
    case 3:
        arg0->step = 4;
        func_87E18A14(&arg0->turnMenu, SESSION_S32(arg0, 0x2204), 0x2D);
        break;
    }
}

void func_87E18034(MinigameRulesFlow *arg0, s32 arg1) {
    SESSION_S32(arg0, 0x2200) = arg1;
    SESSION_S32(arg0, 0x2184) = 3;
    arg0->step = 1;
}

s32 func_87E18054(MinigameRulesFlow *arg0) {
    s32 result = 0;
    s32 state;

    state = func_87E18F08(&arg0->cpuMenu);
    if (state != 0) {
        func_87E189E8(&arg0->cpuMenu);
        switch (state) {
        case 1:
            func_87E18034(arg0, 0);
            result = 2;
            break;
        case 2:
            func_87E18034(arg0, 1);
            result = 2;
            break;
        case 3:
            func_87E18034(arg0, 2);
            result = 2;
            break;
        case 4:
            result = 1;
            break;
        }
    }
    return result;
}

s32 func_87E18120(MinigameRulesFlow *arg0) {
    s32 result = 0;
    s32 state;

    state = func_87E04114(&arg0->playerMenu);
    if (state != 2) {
        func_87E17F14(arg0);
        switch (state) {
        case 0:
            arg0->step = 4;
            func_87E18A14(&arg0->turnMenu, SESSION_S32(arg0, 0x2204), 0x2D);
            break;
        case 1:
            result = 1;
            break;
        }
    }
    return result;
}

void func_87E181B4(MinigameRulesFlow *arg0, s32 arg1) {
    SESSION_S32(arg0, 0x2204) = arg1;
    SESSION_S32(arg0, 0x2184) = 4;
    arg0->step = 4;
}

s32 func_87E181D0(MinigameRulesFlow *arg0) {
    s32 result = 0;
    s32 state;

    state = func_87E18F08(&arg0->turnMenu);
    if (state != 0) {
        func_87E189E8(&arg0->turnMenu);
        switch (state) {
        case 1:
            func_87E181B4(arg0, 0);
            result = 2;
            break;
        case 2:
            func_87E181B4(arg0, 1);
            result = 2;
            break;
        case 3:
            func_87E181B4(arg0, 2);
            result = 2;
            break;
        case 4:
            arg0->step = 3;
            func_87E17ED0(arg0);
            break;
        }
    }
    return result;
}

s32 func_87E182A8(MinigameRulesFlow *arg0) {
    s32 result = 0;

    switch (arg0->step) {
    case 1:
        result = func_87E18054(arg0);
        break;
    case 3:
        result = func_87E18120(arg0);
        break;
    case 4:
        result = func_87E181D0(arg0);
        break;
    }
    if (result == 2) {
        switch (arg0->step) {
        case 0:
            SESSION_S32(arg0, 0x21F8) = 0;
            break;
        case 1:
            SESSION_S32(arg0, 0x21F8) = 1;
            break;
        case 3:
            SESSION_S32(arg0, 0x21F8) = 2;
            break;
        case 4:
            SESSION_S32(arg0, 0x21F8) = 3;
            break;
        }
    }
    return result;
}

void func_87E183A0(MinigameRulesFlow *arg0) {
    switch (arg0->step) {
    case 1:
        func_87E1918C(&arg0->cpuMenu);
        break;
    case 3:
        func_87E03448(&arg0->playerMenu);
        break;
    case 4:
        func_87E1918C(&arg0->turnMenu);
        break;
    }
}
