#include "global.h"
#include "fragment47.h"
#include "3FBE0.h"
#include "44E70.h"
#include "4CC20.h"
#include "72540.h"
#include "BF50.h"
#include "fragment64_shared.h"



const Fragment47AnimRecord D_8600D540[] = {
    { -1, 0, 1, 1.0f }, { -1, 0, 1, 1.0f }, { -1, 0, 0, 1.0f }, { 0, 0, 1, 0.3f }, { 0, 0, 0, 0.2f },
    { 0, 0, 1, 0.3f }, { -1, 0, 0, 1.0f }, { 1, 0, 1, 1.0f }, { -1, 0, 0, 1.0f }, { 2, 0, 1, 1.0f },
    { -1, 0, 0, 1.0f }, { 3, 0, 1, 1.0f }, { 4, 0, 1, 1.0f },
};
const s16 D_8600D5DC[] = { 5, 5, 5, 4, -3, 4, 4, 4, 5, -4 };
const s16 D_8600D5F0[] = { 6, -2 };
const s16 D_8600D5F4[] = { 2, 2, 8, 9, 9, 9, -6, 0 };
const s16 D_8600D604[] = { 8, 3, -4, 0 };
const s16 D_8600D60C[] = { 11, 12, 12, 12, 12, 12, -4, 0 };
const s16 D_8600D61C[] = { 10, 2, 2, -4 };
const char D_8600D624[] = "Illegal dynamic\n";


void func_86000BB0(u8 *arg0) {
    s32 i;

    *(s32 *)(arg0 + 0xF0) = 0;
    for (i = 0; i < 10; i++) {
        *(f32 *)(arg0 + i * 0x18 + 0x00) = 0.0f;
        *(f32 *)(arg0 + i * 0x18 + 0x04) = 0.0f;
        *(f32 *)(arg0 + i * 0x18 + 0x08) = 0.0f;
        *(f32 *)(arg0 + i * 0x18 + 0x10) = 0.0f;
        *(f32 *)(arg0 + i * 0x18 + 0x14) = 0.0f;
        *(s32 *)(arg0 + i * 0x18 + 0x0C) = -1;
    }
}


void func_86000C6C(u8* arg0, s32 arg1, unk_func_86000C6C* arg2, f32 arg3, f32 arg4) {
    u8* entry = arg0;

    entry += *(s32*)(arg0 + 240) * 24;
    *(unk_func_86000C6C*)entry = *arg2;
    *(s32*)(entry + 12) = arg1;
    *(f32*)(entry + 16) = arg3;
    *(f32*)(entry + 20) = arg4;
    *(s32*)(arg0 + 240) = (*(s32*)(arg0 + 240) + 1) % 10;
}


extern Fragment47TrailColorTable D_8600D1A0;
// PORT: ResourceManager_GetTexture is declared in port_types.h

void func_86000CCC(Fragment47TrailBuffer *arg0) {
    void *resource; // PORT: a pointer (was 32-bit)
    s32 inner_gradient;
    s32 outer_gradient;
    Fragment47TrailRecord *records;
    s16 inner_texture_step;
    Fragment47TrailRecord *inner_record;
    s32 i;
    s16 outer_texture_step;
    f32 radius;
    Fragment47TrailRecord *outer_record;

    records = arg0->records;
    resource = ResourceManager_GetTexture(151, 0);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
    Texture_LoadBlock((u8 *)resource);
    gSPTexture(D_800D0510++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    gDPSetTexturePersp(D_800D0510++, G_TP_NONE);
    gDPSetDepthSource(D_800D0510++, G_ZS_PRIM);
    gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT,
        ENVIRONMENT, 0, TEXEL0, 0, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT,
        ENVIRONMENT, 0, TEXEL0, 0);
    radius = 18.0f;
    for (i = 0; i < 10; i++) {
        outer_record = records;
        outer_record += ((arg0->index - i + 9) % 10);
        if (!(outer_record->unk_10 <= 0)) {
            outer_gradient = (s32)(16384.0f / radius);
            outer_texture_step = (s16)outer_gradient;
            gDPSetPrimDepth(D_800D0510++, (u32)outer_record->depth & 0x7FFF, 0);
            gDPSetPrimColor(D_800D0510++, 255, 255, D_8600D1A0.colors[outer_record->color_index].primitive[0],
                D_8600D1A0.colors[outer_record->color_index].primitive[1],
                D_8600D1A0.colors[outer_record->color_index].primitive[2],
                D_8600D1A0.colors[outer_record->color_index].primitive[3]);
            gDPSetEnvColor(D_800D0510++, D_8600D1A0.colors[outer_record->color_index].environment[0],
                D_8600D1A0.colors[outer_record->color_index].environment[1],
                D_8600D1A0.colors[outer_record->color_index].environment[2],
                (u32)D_8600D1A0.colors[outer_record->color_index].environment[3] * (1.0f - (f32)i / 10.0f) * outer_record->opacity);
            gSPScisTextureRectangle(D_800D0510++,
                (outer_record->x - radius) * 4.0f, (outer_record->y - radius) * 4.0f,
                (outer_record->x + radius) * 4.0f, (outer_record->y + radius) * 4.0f,
                G_TX_RENDERTILE, 0, 0, outer_texture_step, outer_texture_step);
        }
    }
    gDPSetEnvColor(D_800D0510++, 255, 255, 255, 128);
    gDPSetPrimColor(D_800D0510++, 255, 255, 255, 255, 255, 255);
    radius = 6.0f;
    for (i = 0; i != 10; i++) {
        inner_record = records;
        inner_record += ((arg0->index - i + 9) % 10);
        if (!(inner_record->unk_10 <= 0)) {
            inner_gradient = (s32)(16384.0f / radius);
            inner_texture_step = (s16)inner_gradient;
            gDPSetPrimDepth(D_800D0510++, (u32)inner_record->depth & 0x7FFF, 0);
            gDPSetEnvColor(D_800D0510++, 255, 255, 255,
                (1.0f - (f32)i / 10.0f) * 128.0f * inner_record->opacity);
            gSPScisTextureRectangle(D_800D0510++,
                (inner_record->x - radius) * 4.0f, (inner_record->y - radius) * 4.0f,
                (inner_record->x + radius) * 4.0f, (inner_record->y + radius) * 4.0f,
                G_TX_RENDERTILE, 0, 0, inner_texture_step, inner_texture_step);
        }
    }
}

void func_86001838(u8 *arg0, S1_unk_D_86002F58_004_000 *arg1) {
    Fragment47Ambient *obj = (Fragment47Ambient *)arg1->unk_000.unk_14;
    func_87C01CBC(&obj->anim);
    arg1->unk_024.x = (f32)*(f64 *)(obj->body + 0);
    arg1->unk_024.y = (f32)*(f64 *)(obj->body + 8);
    arg1->unk_024.y -= 26.0f;
    arg1->unk_024.z = (f32)*(f64 *)(obj->body + 0x10);
}

extern void func_87F06430(f32 *, s32);
void func_860018A8(Fragment47Ambient *arg0) {
    f32 values[3];
    f32 constant;

    arg0->active = 0;
    func_86007AF8(arg0->body, 14.0);
    func_87F06430(values, arg0->index);
    constant = 0.07f;
    *(f64 *)(arg0->body + 0) = (f64)values[0];
    *(f64 *)(arg0->body + 8) = (f64)values[1];
    *(f64 *)(arg0->body + 0x10) = (f64)values[2];
    arg0->node.unk_030.x = constant;
    arg0->node.unk_030.y = constant;
    arg0->node.unk_030.z = constant;
}

// Converts the f64 position at arg0 to f32, passes it through func_87C03B60
// with *(arg0 + 0x1870) + 0x8150 to fill the s8 pair at 0x1890, then scales that
// pair by 1.33 and clamps it to [-127, 127]. Callers in this file
// then pass the pair at 0x1890 to the sound-event functions Audio_PlaySoundForPlayer and
// func_800278C0.
//@src/229E0.c
void func_86001924(void *arg0) {
    f32 vec[3];
    u8 *base;

    base = F47P(arg0)->state + 0x8150;
    func_87C03B60(base, func_87C007B0(vec, arg0), (s8 *)((u8 *)arg0 + 0x1890));
    vec[0] = *(s8 *)((u8 *)arg0 + 0x1890) * 1.33f;
    vec[1] = *(s8 *)((u8 *)arg0 + 0x1891) * 1.33f;
    if (vec[0] <= -127.0f) {
        *(s8 *)((u8 *)arg0 + 0x1890) = -127;
    } else if (vec[0] >= 127.0f) {
        *(s8 *)((u8 *)arg0 + 0x1890) = 127;
    } else {
        *(s8 *)((u8 *)arg0 + 0x1890) = vec[0];
    }
    if (vec[1] <= -127.0f) {
        *(s8 *)((u8 *)arg0 + 0x1891) = -127;
    } else if (vec[1] >= 127.0f) {
        *(s8 *)((u8 *)arg0 + 0x1891) = 127;
    } else {
        *(s8 *)((u8 *)arg0 + 0x1891) = vec[1];
    }
}

void func_86001A58(Fragment47Ambient *arg0, s32 arg1) {
    arg0->index = arg1;
}

// PORT: ModelRenderer_AttachDisplayObjectTo is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c

extern void GeoNode_SetCallback(S1_GraphNode* arg0, S1_func_D_86002F34_000_010 arg1, void* arg2); // PORT: as defined in src/38A00.c
extern void func_86001B1C(Fragment47Ambient *);
void func_86001A60(Fragment47Ambient *arg0, void **arg1) {
    S1_unk_D_86002F58_004_000 *temp_s0 = &arg0->node;
    ModelRenderer_AttachDisplayObjectTo(temp_s0, D_87F15B70);
    ModelRenderer_ClearDisplayObject(temp_s0);
    Model_InitDisplayObject((u8 *)temp_s0, 0, -1, arg1[arg0->index]);
    func_87C01888(&arg0->anim, temp_s0, D_8600D540);
    GeoNode_SetCallback((S1_GraphNode *)temp_s0, (S1_func_D_86002F34_000_010)func_86001838, arg0);
    func_86001B1C(arg0);
}

void func_86001AFC(Fragment47Ambient *arg0) {
    func_87C01A90(&arg0->anim);
}

void func_86001B1C(Fragment47Ambient *arg0) {
    func_860018A8(arg0);
    arg0->anim.finished = 0;
    func_87C01E30(&arg0->anim, (const s16 *)((u8 *)D_8600D5DC + (MathUtil_Random_ZeroOne() > 0.5f) * 0xA), 0);
    arg0->anim.position = (s32)(MathUtil_Random_ZeroOne() * 4.0f);
    func_87C01F6C(&arg0->anim, MathUtil_Random_ZeroOne() * 0.02f + 0.99f);
    func_87C01E98(&arg0->anim, MathUtil_Random_ZeroOne(), MathUtil_Random_ZeroOne());
}

extern void func_87C00120(void *, f64, f64, f64);


void func_86001BFC(Fragment47Ambient *arg0) {
    arg0->active = 1;
    arg0->anim.finished = 0;
    func_87C01E30(&arg0->anim, D_8600D61C, 0);
    func_87C00120(arg0->body + 0x120,
        *(f64 *)(arg0->body + 0) + MathUtil_Random_ZeroOne() * 1500.0f - 750.0,
        *(f64 *)(arg0->body + 8),
        *(f64 *)(arg0->body + 0x10) + MathUtil_Random_ZeroOne() * 10.0f - 5.0);
    *(s32 *)(arg0->body + 0x138) = MathUtil_Random_ZeroOne() < 0.5f;
}

extern void *func_87C00718(void *, void *, f64);
void func_86001CE8(Fragment47Ambient *arg0, f32 *arg1, f32 *arg2) {
    Fragment47SteeringVector normalized;
    Fragment47SteeringVector delta;

    *arg1 = 0.0f;
    *arg2 = 0.0f;
    if (arg0->active && arg0->anim.finished) {
        func_87C00718(&normalized, func_87C00160(&delta, arg0->body + 0x120, arg0->body), 140.0);
        if (*(s32 *)(arg0->body + 0x138) != 0) {
            *arg1 = (f32)normalized.z;
            *arg2 = (f32)normalized.x;
        } else {
            *arg1 = (f32)-normalized.z;
            *arg2 = (f32)-normalized.x;
        }
    }
}

void func_86001DBC(u8 *arg0) { F47N_U8(&F47P(arg0)->overlay, 0x1) &= 0xFFFE; }

extern s32 func_8600472C(u8 *arg0);
void func_86001DCC(u8 *arg0) {
    f32 factor;
    f32 radius_scale;
    f32 scale;
    f64 phase;
    f64 split;

    radius_scale = (f32)(*(f64 *)(arg0 + 0x17C8) / 200.0);
    if (*(s32 *)(arg0 + 0x1828) != 3) {
        F47N_U8(&F47P(arg0)->effect, 0x1) &= 0xFFFE;
        return;
    }
    if (func_8600472C(arg0) != 0) {
        factor = (f32)*(f64 *)(D_8600DE30 + 0x2B0);
    } else {
        phase = *(f64 *)(arg0 + 0x17E8);
        if (phase > 0.0) {
            split = *(f64 *)(D_8600DE30 + 0x2D8);
            if (split <= 0.0) {
                factor = (f32)(*(f64 *)(D_8600DE30 + 0x2C0) +
                    (phase / *(f64 *)(D_8600DE30 + 0xC8)) *
                    (*(f64 *)(D_8600DE30 + 0x2B8) - *(f64 *)(D_8600DE30 + 0x2C0)));
            } else if (split < phase) {
                factor = (f32)(*(f64 *)(D_8600DE30 + 0x2C0) +
                    ((*(f64 *)(D_8600DE30 + 0x2B8) - *(f64 *)(D_8600DE30 + 0x2C0)) *
                    (phase - split) / (*(f64 *)(D_8600DE30 + 0xC8) - split)));
            } else {
                factor = (f32)(*(f64 *)(D_8600DE30 + 0x2C0) +
                    ((*(f64 *)(D_8600DE30 + 0x2C8) - *(f64 *)(D_8600DE30 + 0x2C0)) *
                    (split - phase) / split));
            }
        } else {
            F47N_U8(&F47P(arg0)->effect, 0x1) &= 0xFFFE;
            return;
        }
    }
    scale = radius_scale * factor;
    F47N_U8(&F47P(arg0)->effect, 0x1) |= 1;
    F47N_U8(&F47P(arg0)->effect, 0x1D) = 255;
    F47N_F32(&F47P(arg0)->effect, 0x30) = scale;
    F47N_F32(&F47P(arg0)->effect, 0x34) = scale;
    F47N_F32(&F47P(arg0)->effect, 0x38) = scale;
    func_860041E8(arg0, (void *)&F47P(arg0)->effect.unk_060, (f32)*(f64 *)(arg0 + 0xC8));
}

extern f32 __sinf(f32);
extern f32 __cosf(f32);
extern f64 D_8600DED8;
void func_86001F44(u8 *arg0) {
    struct Temp {
        u8 pad[8];
        f64 value;
    };
    struct Temp *temp;

    temp = (struct Temp *)(F47P(arg0)->state + 0x6668);
    *(f64 *)arg0 = (f64)__sinf((f32)*(f64 *)(arg0 + 0x17D8)) *
        (temp->value + D_8600DED8);
    *(f64 *)(arg0 + 0x10) = (f64)__cosf((f32)*(f64 *)(arg0 + 0x17D8)) *
        (temp->value + D_8600DED8);
}

extern f32 __cosf(f32);
void func_86001FCC(void *arg0) {
    u8 *base;

    base = F47P(arg0)->state + 0x6668;
    func_86001F44(arg0);
    *(f64 *)((u8 *)arg0 + 0x8) = func_86009C98(base, *(f64 *)arg0, *(f64 *)((u8 *)arg0 + 0x10));
    *(f64 *)((u8 *)arg0 + 0x18) = -*(f64 *)(D_8600DE30 + 0xB0) * (f64)__sinf((f32)*(f64 *)((u8 *)arg0 + 0x17D8));
    *(f64 *)((u8 *)arg0 + 0x20) = *(f64 *)(D_8600DE30 + 0xB8);
    *(f64 *)((u8 *)arg0 + 0x28) = -D_8600DEE0 * (f64)__cosf((f32)*(f64 *)((u8 *)arg0 + 0x17D8));
}

extern f64 D_8600DF00;
extern void func_87C00120(void *, f64, f64, f64);
void func_86002070(void *arg0, s32 index, f32 radius, void *input_callback, void *context) {
    u8 *object = arg0;
    s32 i;

    F47P(object)->inputCallback = input_callback;
    *(f64 *)(object + 0x17C8) = (f64)radius;
    *(s32 *)(object + 0x1810) = index;
    *(f64 *)(object + 0x1858) = 0.0;
    func_87C00908(object + 0x1838, 0.0, 0.0, 0.0);
    func_86007AF8(object, *(f64 *)(object + 0x17C8));
    *(s32 *)(object + 0x1820) = 0;
    *(f32 *)(object + 0x1804) = 0.0f;
    *(f32 *)(object + 0x1800) = 0.0f;
    F47P(object)->state = context;
    *(s32 *)(object + 0x1828) = 0;
    *(s32 *)(object + 0x1814) = 0;
    *(s32 *)(object + 0x1818) = -1;
    *(f64 *)(object + 0x17D0) = 0.0;
    *(f64 *)(object + 0x17D8) = D_8600D1C8[*(s32 *)(object + 0x1810)];
    *(f64 *)(object + 0x1860) = 0.0;
    *(f64 *)(object + 0x17E0) = 0.0;
    *(f64 *)(object + 0x17E8) = D_8600DF00;
    *(f64 *)(object + 0x17F0) = 0.0;
    *(f32 *)(object + 0x1808) = 1.0f;
    *(f64 *)(object + 0x17F8) = -1.0;
    func_86000BB0(object + 0x189C);
    func_86001FCC(object);
    func_87C00120(object + 0x1878, 0.0, 0.0,
        *(f64 *)(F47P(object)->state + 0x6670) * 0.6);
    // func_8600AE6C uses signed slot values plus one as texture-table indices.
    //@src/fragments/47/fragment47_2507E0.c
    for (i = 0; i != 8; i++) {
        ((s8 *)object)[0x1990 + i] = -1;
    }
}

void func_860021C4(u8 *arg0, s32 arg1, f32 arg2, void *arg3, void *arg4) {
    f32 random;

    func_86002070(arg0, arg1, arg2, arg3, arg4);
    func_86003EFC(arg0, 0);
    random = MathUtil_Random_ZeroOne();
    func_87C01F6C(&F47P(arg0)->anim, random * 0.02f + 0.99f);
}

// Vector layouts used by GeoNode_CreateModelPart.
//@src/229E0.c
struct S1_MainPoolState;
struct S1_unk_D_86002F58_004_000;
extern struct S1_unk_D_86002F58_004_000 *GeoNode_CreateModelPart(struct S1_MainPoolState *, void *, s16, Vec3f *, Vec3s *, Vec3f *);
extern Vec3f D_8600D1E8;
extern Vec3s D_8600D1F4;
extern Vec3f D_8600D1FC;
void func_86002234(u8 *arg0, s32 arg1, f32 arg2, void *arg3, void *arg4) {
    Vec3f position;
    Vec3s rotation;
    Vec3f scale;

    position = D_8600D1E8;
    rotation = D_8600D1F4;
    scale = D_8600D1FC;
    GeoNode_CreateModelPart(NULL, &F47P(arg0)->main, -1, &position, &rotation, &scale);
    func_86002070(arg0, arg1, arg2, arg3, arg4);
}

extern void Audio_PlaySoundForPlayer(s32, u8, void *);
extern f64 D_8600DEF0;

s32 func_860022F8(u8 *arg0) {
    if (*(f64 *)(arg0 + 0x17E8) <= 0.0 && *(f64 *)(arg0 + 0x17E0) <= 0.0 &&
        *(s32 *)(arg0 + 0x1828) == 3 && *(f64 *)(arg0 + 0x17D0) <= 0.0) {
        *(f64 *)(arg0 + 0x17E0) = D_8600DEF0;
        func_86001924(arg0);
        Audio_PlaySoundForPlayer(0x4F02, arg0[0x1813], arg0 + 0x1890);
        func_87C01DB8(&F47P(arg0)->anim, 1, 0);
        return 1;
    }
    if (*(s32 *)(arg0 + 0x1828) == 1) {
        func_86003EFC(arg0, 2);
    }
    return 0;
}

void func_860023CC(u8 *arg0, f64 arg1) {
    f32 value;
    f32 scaled;
    *(f64 *)(arg0 + 0x17C8) = arg1;
    func_86007B4C(arg0, arg1);
    value = (f32)(arg1 / 200.0);
    F47N_F32(&F47P(arg0)->main, 0x30) = value;
    F47N_F32(&F47P(arg0)->main, 0x34) = value;
    F47N_F32(&F47P(arg0)->main, 0x38) = value;
    scaled = value * 1.1f;
    F47N_F32(&F47P(arg0)->secondary, 0x30) = scaled;
    F47N_F32(&F47P(arg0)->secondary, 0x34) = scaled;
    F47N_F32(&F47P(arg0)->secondary, 0x38) = scaled;
}

void func_86002444(u8 *arg0, s32 arg1) {
    if (arg1) {
        F47N_U8(&F47P(arg0)->main, 0x1) |= 1;
    } else {
        F47N_U8(&F47P(arg0)->main, 0x1) &= 0xFFFE;
    }
}

// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
void func_86002470(u8 *object, unk_func_80071984 *resource_file, void **models) {
    f32 base_scale;
    MinigamePlayerBadge *badge;
    MinigameModelSlot *slot;
    u8 *main_model;
    u8 *secondary;
    u8 *effect;
    u8 *overlay;
    s32 resource_id;

    base_scale = (f32)(*(f64 *)(object + 0x17C8) / 200.0);
    func_86007BE4(object, *(s32 *)(object + 0x1810));
    func_86001FCC(object);
    main_model = &F47P(object)->main;
    ModelRenderer_AttachDisplayObject(main_model);
    secondary = &F47P(object)->secondary;
    ModelRenderer_AttachDisplayObject(secondary);
    effect = &F47P(object)->effect;
    ModelRenderer_AttachDisplayObject(effect);
    overlay = &F47P(object)->overlay;
    ModelRenderer_AttachDisplayObject(overlay);
    Model_InitDisplayObject(main_model, 0, -1, models[*(s32 *)(object + 0x1810)]);
    Model_InitDisplayObject(secondary, 0, -1, func_80071ADC(resource_file, 79));
    resource_id = 0;
    switch (*(s32 *)(object + 0x1810)) {
        case 0:
            resource_id = 197;
            break;
        case 1:
            resource_id = 198;
            break;
        case 2:
            resource_id = 195;
            break;
        case 3:
            resource_id = 196;
            break;
    }
    Model_InitDisplayObject(effect, 0, -1, func_80071ADC(resource_file, resource_id));
    switch (*(s32 *)(object + 0x1810)) {
        case 0:
            resource_id = 191;
            break;
        case 1:
            resource_id = 192;
            break;
        case 2:
            resource_id = 194;
            break;
        case 3:
            resource_id = 193;
            break;
    }
    Model_InitDisplayObject(overlay, 0, -1, func_80071ADC(resource_file, resource_id));
    F47N_U8(&F47P(object)->effect, 0x2) |= 0x10;
    F47N_U8(&F47P(object)->overlay, 0x2) |= 0x10;
    F47N_U8(&F47P(object)->main, 0x2) |= 0x10;
    F47N_U8(&F47P(object)->secondary, 0x2) |= 0x10;
    F47N_F32(&F47P(object)->effect, 0x30) = base_scale * 5.0f;
    F47N_F32(&F47P(object)->effect, 0x34) = base_scale * 5.0f;
    F47N_F32(&F47P(object)->effect, 0x38) = base_scale * 5.0f;
    F47N_U8(&F47P(object)->effect, 0x1D) = 255;
    F47N_F32(&F47P(object)->main, 0x30) = base_scale;
    F47N_F32(&F47P(object)->main, 0x34) = base_scale;
    F47N_F32(&F47P(object)->main, 0x38) = base_scale;
    F47N_F32(&F47P(object)->secondary, 0x30) = base_scale;
    F47N_F32(&F47P(object)->secondary, 0x34) = base_scale;
    F47N_F32(&F47P(object)->secondary, 0x38) = base_scale;
    GeoNode_SetCallback(main_model, (void (*)(s32, u8 *))func_86002780, object);
    GeoNode_SetCallback(secondary, (void (*)(s32, u8 *))func_8600297C, object);

    // Reuse the setup pointers for position, scene-scale, and color records.
    badge = &gF47.badges.badges[*(s32 *)(object + 0x1810)];
    badge->anchor = (S1_unk_D_86002F58_004_000 *)main_model;
    badge->offset.x = 0.0f;
    badge->offset.y = (f32)D_8600DE48;
    badge->offset.z = 0.0f;
    slot = &gF47.badges.slots[*(s32 *)(object + 0x1810)];
    slot->model.unk_030.x = 10.0f;
    slot->model.unk_030.y = 10.0f;
    slot->model.unk_030.z = 10.0f;
    badge->color[0] = 255;
    badge->color[1] = 255;
    badge->color[2] = 255;
    badge->color[3] = 200;

    func_87C01888(&F47P(object)->anim, main_model, D_8600D540);
}

extern s32 func_87F00930(void);
s32 func_86002780(s32 event, S1_unk_D_86002F58_004_000 *node) {
    u8 *object;
    f32 base_scale;
    f32 horizontal_scale;
    f32 multiplier;

    object = (u8 *)node->unk_000.unk_14;
    base_scale = (f32)(*(f64 *)(object + 0x17C8) / 200.0);
    F47N_U8(&F47P(object)->main, 0x2) |= 0x10;
    if (event != 2) {
        return 0;
    }
    func_87F00930();
    func_86003FDC(object, &node->unk_060, (f32)-*(f64 *)(object + 0xC8));
    func_86001DBC(object);
    func_86001DCC(object);
    F47N_U8(&F47P(object)->overlay, 0x1D) = 5;
    func_87C01CBC(&F47P(object)->anim);
    F47N_F32(&F47P(object)->main, 0x30) = base_scale;
    F47N_F32(&F47P(object)->main, 0x34) = base_scale;
    F47N_F32(&F47P(object)->main, 0x38) = base_scale;
    if (*(f64 *)(object + 0x17E0) > 0.0) {
        F47N_U8(&F47P(object)->main, 0xA0) = 255;
        F47N_U8(&F47P(object)->main, 0xA1) = 255;
        F47N_U8(&F47P(object)->main, 0xA2) = 255;
        F47N_U8(&F47P(object)->main, 0xA3) = 0;
        *(f32 *)(object + 0x1808) = (f32)func_87C00090((f64)*(f32 *)(object + 0x1808), 1.5, 0.2);
    } else if (*(s32 *)(object + 0x1828) == 3 &&
               *(f64 *)(object + 0x17D0) > 0.0 && *(s32 *)(object + 0x1898) != 0) {
        F47N_U8(&F47P(object)->main, 0xA0) = 255;
        F47N_U8(&F47P(object)->main, 0xA1) = 127;
        F47N_U8(&F47P(object)->main, 0xA2) = 127;
        F47N_U8(&F47P(object)->main, 0xA3) = 150;
        *(f32 *)(object + 0x1808) = (f32)func_87C00090((f64)*(f32 *)(object + 0x1808), 1.0, 0.2);
    } else {
        F47N_U8(&F47P(object)->main, 0xA0) = 255;
        F47N_U8(&F47P(object)->main, 0xA1) = 255;
        F47N_U8(&F47P(object)->main, 0xA2) = 255;
        F47N_U8(&F47P(object)->main, 0xA3) = 0;
        *(f32 *)(object + 0x1808) = (f32)func_87C00090((f64)*(f32 *)(object + 0x1808), 1.0, 0.2);
    }
    multiplier = sqrtf(1.0f / *(f32 *)(object + 0x1808));
    horizontal_scale = base_scale * multiplier;
    F47N_F32(&F47P(object)->main, 0x30) = horizontal_scale;
    F47N_F32(&F47P(object)->main, 0x38) = horizontal_scale;
    F47N_F32(&F47P(object)->main, 0x34) = *(f32 *)(object + 0x1808) * base_scale;
    return 1;
}

s32 func_8600297C(u8 *arg0, S1_unk_D_86002F58_004_000 *arg1) {
    u8 *state = (u8 *)arg1->unk_000.unk_14;
    F47N_U8(&F47P(state)->secondary, 0x2) |= 0x10;
    if (arg0 != 2) return 0;
    func_860043B4(state, &arg1->unk_060);
    return 1;
}
void func_8600297C_padding(void) {}

extern void func_86003EFC(); extern f64 func_87C00090(f64,f64,f64); extern f64 MathUtil_Atan2d_fragment48(f64,f64); extern f64 D_8600E028;
void func_860029D0(u8 *arg0) {
    u8 *obj = F47P(arg0)->state;
    if (*(s32 *)(obj + 0x7518) == 3) {
        func_86003EFC(arg0, 1);
        return;
    }
    *(f64 *)(arg0 + 0x1860) = func_87C00090(
        *(f64 *)(arg0 + 0x1860), 0.0,
        *(f64 *)(obj + 0x6890) * D_8600E028);
    *(f64 *)(arg0 + 0x1858) = MathUtil_Atan2d_fragment48(
        -*(f64 *)(arg0 + 0), -*(f64 *)(arg0 + 0x10));
}

extern f64 fragment48_main(f64);
void func_86002A58(u8 *arg0) {
    *(f64 *)(arg0 + 0x17D0) -= *(f64 *)(F47P(arg0)->state + 0x6890);
    F47N_U8(&F47P(arg0)->main, 0x1D) = 100;
    if (*(f64 *)(arg0 + 0x17D0) <= 0.0) {
        *(f64 *)(arg0 + 0x17D0) = 0.0;
        if (func_86004494(arg0, *(f64 *)(D_8600DE30 + 0x160)) != 0) {
            func_86003EFC(arg0, 3);
        }
    } else {
        *(f64 *)(arg0 + 0x1860) = func_87C00090(*(f64 *)(arg0 + 0x1860), *(f64 *)(D_8600DE30 + 0x88), *(f64 *)(D_8600DE30 + 0x1F8) * *(f64 *)(F47P(arg0)->state + 0x6890));
    }
    *(f64 *)(arg0 + 0x1858) = fragment48_main(*(f64 *)(arg0 + 0x1860) + *(f64 *)(arg0 + 0x1858));
    func_860032DC(arg0);
}

extern f64 fragment48_main(f64);
extern f64 MathUtil_Atan2d_fragment48(f64,f64);
void func_86002B20(u8 *arg0) {
    u8 *temp_v0;

    temp_v0 = F47P(arg0)->state;
    *(f64 *)(arg0 + 0x17D0) -= *(f64 *)(temp_v0 + 0x6890);
    if (*(f64 *)(arg0 + 0x17D0) <= 0.0) {
        *(f64 *)(arg0 + 0x17D0) = 0.0;
        func_86003EFC(arg0, 2);
    } else {
        if (F47P(arg0)->anim.held != 0) {
            *(f64 *)(arg0 + 0x1860) = func_87C00090(
                *(f64 *)(arg0 + 0x1860),
                *(f64 *)(D_8600DE30 + 0x88),
                *(f64 *)(D_8600DE30 + 0x1F8) * *(f64 *)(temp_v0 + 0x6890));
            *(f64 *)(arg0 + 0x1858) = fragment48_main(
                *(f64 *)(arg0 + 0x1860) + *(f64 *)(arg0 + 0x1858));
        } else {
            *(f64 *)(arg0 + 0x1860) = 31.415928f;
            *(f64 *)(arg0 + 0x1858) = MathUtil_Atan2d_fragment48(
                -*(f64 *)(arg0 + 0), -*(f64 *)(arg0 + 0x10));
        }
    }
    func_860032DC(arg0);
}

extern f64 fragment48_main(f64);
void func_86002BF0(u8 *arg0) {
    f64 var_fa1;
    u8 *temp_v1;

    if (*(f32 *)(arg0 + 0x180C) > 0.0f) {
        *(f32 *)(arg0 + 0x180C) -= *(f64 *)(F47P(arg0)->state + 0x6890);
        if (*(f32 *)(arg0 + 0x180C) <= 0.0f) {
            *(f32 *)(arg0 + 0x180C) = 0.0f;
        }
    }
    if (*(f64 *)(arg0 + 0x17F0) > 0.0) {
        *(f64 *)(arg0 + 0x17F0) -= *(f64 *)(F47P(arg0)->state + 0x6890);
    }
    if (*(f64 *)(arg0 + 0x17F0) < 0.0) {
        *(f64 *)(arg0 + 0x17F0) = 0.0;
    }
    temp_v1 = F47P(arg0)->state;
    if (*(f64 *)(arg0 + 0x17D0) > 0.0) {
        *(f64 *)(arg0 + 0x17D0) -= *(f64 *)(temp_v1 + 0x6890);
        *(f64 *)(arg0 + 0x1860) = func_87C00090(
            *(f64 *)(arg0 + 0x1860),
            *(f64 *)(D_8600DE30 + 0xA0),
            *(f64 *)(D_8600DE30 + 0x1F8) * *(f64 *)(temp_v1 + 0x6890));
    } else {
        if (*(f64 *)(arg0 + 0x17E0) > 0.0) {
            var_fa1 = *(f64 *)(D_8600DE30 + 0x98);
        } else {
            var_fa1 = *(f64 *)(D_8600DE30 + 0x88) +
                      (*(f64 *)(arg0 + 0x17E8) / *(f64 *)(D_8600DE30 + 0xC8)) *
                      (*(f64 *)(D_8600DE30 + 0x98) - *(f64 *)(D_8600DE30 + 0x88));
        }
        *(f64 *)(arg0 + 0x17D0) = 0.0;
        *(f64 *)(arg0 + 0x1860) = func_87C00090(
            *(f64 *)(arg0 + 0x1860),
            var_fa1,
            *(f64 *)(D_8600DE30 + 0x1F8) * *(f64 *)(temp_v1 + 0x6890));
        func_87C01DB8(&F47P(arg0)->anim, 0, 0);
    }
    *(f64 *)(arg0 + 0x1858) = fragment48_main(*(f64 *)(arg0 + 0x1860) + *(f64 *)(arg0 + 0x1858));
    func_860032DC(arg0);
    if (func_86009C08(F47P(arg0)->state + 0x6668, arg0) == 0) {
        func_86003EFC(arg0, 4);
    }
}

extern f64 MathUtil_Atan2d_fragment48(f64,f64);
void func_86002DA8(u8 *arg0) {
    f64 distance;
    f64 magnitude;

    distance = func_86004EA8(F47P(arg0)->state, arg0);
    *(f64 *)(arg0 + 0x1860) = func_87C00090(*(f64 *)(arg0 + 0x1860), 0.0,
        *(f64 *)(F47P(arg0)->state + 0x6890) * D_8600E028);
    *(f64 *)(arg0 + 0x1858) = MathUtil_Atan2d_fragment48(-*(f64 *)arg0, -*(f64 *)(arg0 + 0x10));
    if (func_86009C08(F47P(arg0)->state + 0x6668, arg0) != 0) {
        *(f64 *)(arg0 + 0x17D8) = MathUtil_Atan2d_fragment48(*(f64 *)arg0, *(f64 *)(arg0 + 0x10));
        func_86001F44(arg0);
    }
    if (*(f64 *)(arg0 + 0x17F0) > 0.0) {
        *(f64 *)(arg0 + 0x17F0) -= *(f64 *)(F47P(arg0)->state + 0x6890);
    }
    if (*(f64 *)(arg0 + 0x17F0) < 0.0) {
        *(f64 *)(arg0 + 0x17F0) = 0.0;
    }
    magnitude = *(f64 *)(arg0 + 0x20) > 0.0
        ? *(f64 *)(arg0 + 0x20) : -*(f64 *)(arg0 + 0x20);
    if (magnitude < 100.0 && distance <= *(f64 *)(D_8600DE30 + 0x1E8) + *(f64 *)(arg0 + 0xC8)) {
        *(f64 *)(arg0 + 0x18) = 0.0;
        *(f64 *)(arg0 + 0x28) = 0.0;
        *(f64 *)(arg0 + 0x20) = 0.0;
        if (F47P(arg0)->anim.sequence == NULL) {
            *(f64 *)(arg0 + 0x17D0) = *(f64 *)(D_8600DE30 + 0x1E0);
            func_87C01E30(&F47P(arg0)->anim, D_8600D604, 0);
        } else {
            *(f64 *)(arg0 + 0x17D0) -= *(f64 *)(F47P(arg0)->state + 0x6890);
            if (*(f64 *)(arg0 + 0x17D0) <= 0.0) {
                *(f64 *)(arg0 + 0x17D0) = 0.0;
                func_86003EFC(arg0, 1);
            }
        }
    }
}

void func_86002F5C(u8 *arg0) {
    *(f64 *)(arg0 + 0x1860) = func_87C00090(
        *(f64 *)(arg0 + 0x1860), 0.0,
        *(f64 *)(F47P(arg0)->state + 0x6890) * D_8600E028);
    *(f64 *)(arg0 + 0x1858) = 0.0;
}

extern f64 fragment48_main(f64);
void func_86002FB4(u8 *arg0) {
    u8 sp20[0x18];
    F47P(arg0)->inputCallback = (void *)func_86000AE0;
    *(f64 *)(arg0 + 0x1860) = func_87C00090(
        *(f64 *)(arg0 + 0x1860),
        *(f64 *)(D_8600DE30 + 0x88),
        *(f64 *)(D_8600DE30 + 0x1F8) * *(f64 *)(F47P(arg0)->state + 0x6890));
    func_87C00160(sp20, arg0, arg0 + 0x1878);
    *(f64 *)(sp20 + 8) = 0.0;
    if (func_87C0068C(sp20) < *(f64 *)(arg0 + 0x17C8) * 0.5) {
        func_86003EFC(arg0, 5);
    }
    *(f64 *)(arg0 + 0x1858) = fragment48_main(
        *(f64 *)(arg0 + 0x1860) + *(f64 *)(arg0 + 0x1858));
    func_860032DC(arg0);
}

void func_86003080(u8 *arg0) {
    func_87C002A8(arg0 + 0x18, arg0 + 0x18, 0.4);
    *(f64 *)(arg0 + 0x1860) = func_87C00090(
        *(f64 *)(arg0 + 0x1860), 0.0,
        *(f64 *)(F47P(arg0)->state + 0x6890) * D_8600E028 * 10.0);
    *(f64 *)(arg0 + 0x1858) = fragment48_main(*(f64 *)(arg0 + 0x1860) + *(f64 *)(arg0 + 0x1858));
    func_860032DC(arg0);
    func_87C01E30(&F47P(arg0)->anim, D_8600D60C, 0);
}

void func_86003124(u8 *arg0) {
    func_87C002A8(arg0 + 0x18, arg0 + 0x18, 0.4);
    *(f64 *)(arg0 + 0x1860) = func_87C00090(
        *(f64 *)(arg0 + 0x1860), 0.0,
        *(f64 *)(F47P(arg0)->state + 0x6890) * D_8600E028 * 10.0);
    *(f64 *)(arg0 + 0x1858) = fragment48_main(*(f64 *)(arg0 + 0x1860) + *(f64 *)(arg0 + 0x1858));
    func_860032DC(arg0);
    func_87C01E30(&F47P(arg0)->anim, D_8600D60C, 0);
}

s32 func_860031C8(u8 *arg0) {
    s32 state;
    s32 result;

    if (*(f64 *)(arg0 + 0xC8) + D_8600E018 < func_86004EA8(F47P(arg0)->state, arg0)) {
        return 0;
    }
    state = *(s32 *)(arg0 + 0x1828);
    if (state == 6) {
        return 1;
    }
    if (state == 1) {
        return 0.0 >= *(f64 *)(arg0 + 0x17D0);
    }
    if (state == 2) {
        return 0.0 >= *(f64 *)(arg0 + 0x17D0);
    }
    if (state != 3) {
        return 0;
    }
    if (0.0 < *(f64 *)(arg0 + 0x17D0)) {
        return 0;
    }
    return 1;
}

extern f64 D_8600DED0;
extern s32 func_8600472C(u8 *);
extern void func_800278C0(u16, u8, u8 *, f32);
void func_860032DC(u8 *arg0) {
    f32 value;
    u16 mode;
    value = -1.0f;
    if (*(s32 *)(arg0 + 0x1828) == 5) return;
    if (*(s32 *)(arg0 + 0x1828) == 7) return;
    if (*(s32 *)(arg0 + 0x1828) == 8) return;
    if (func_8600472C(arg0) != 0) value = 1.75f;
    else if (func_860047E8(arg0) != 0) value = 1.0f;
    else if (D_8600DED0 <= *(f64 *)(arg0 + 0x1860)) value = 1.25f;
    if (value > 0.0f) {
        mode = 0x4000;
        func_86001924(arg0);
        if (func_8600472C(arg0) != 0) mode = 0x4401;
        func_800278C0(mode, arg0[0x1813], arg0 + 0x1890, value);
    }
}

extern f64 D_8600DEA0;
extern f64 D_8600DEA8;
extern f64 D_8600DEF8;
extern f64 D_8600DF10;
extern f64 D_8600DFF8;
extern f64 D_8600E000;
extern void func_87C00120(void *, f64, f64, f64);

void func_860033E8(u8 *arg0) {
    f64 multiplier;
    f64 quaternion[4];
    f64 vector[3];

    F47N_F32(&F47P(arg0)->main, 0x24) = (f32)*(f64 *)arg0;
    F47N_F32(&F47P(arg0)->main, 0x28) = (f32)*(f64 *)(arg0 + 8);
    F47N_F32(&F47P(arg0)->main, 0x2C) = (f32)*(f64 *)(arg0 + 0x10);
    func_87C00120(arg0 + 0x30, 0.0, 0.0, 0.0);
    if (*(f64 *)(arg0 + 0x17F8) > 0.0) {
        *(f64 *)(arg0 + 0x17F8) -= *(f64 *)(F47P(arg0)->state + 0x6890);
        if (*(f64 *)(arg0 + 0x17F8) <= 0.0) {
            *(f64 *)(arg0 + 0x17F8) = -1.0;
        }
    }
    switch (*(u32 *)(arg0 + 0x1828)) {
    case 0:
        func_860029D0(arg0);
        break;
    case 2:
        func_86002A58(arg0);
        break;
    case 1:
        func_86002B20(arg0);
        break;
    case 4:
        func_86002DA8(arg0);
        break;
    case 3:
        func_86002BF0(arg0);
        break;
    case 5:
        func_86002F5C(arg0);
        break;
    case 6:
        func_86002FB4(arg0);
        break;
    case 7:
        func_86003124(arg0);
        break;
    case 8:
        func_86003080(arg0);
        break;
    }
    *(f64 *)(arg0 + 0xE8) = D_8600DEA0;
    if (func_8600A04C(F47P(arg0)->state + 0x66B8, arg0, quaternion) == 0 &&
        func_8600A04C(F47P(arg0)->state + 0x6668, arg0, quaternion) == 0) {
        func_87C00908(quaternion, 0.0, 0.0, 0.0);
    }
    if (func_860031C8(arg0) != 0) {
        multiplier = D_8600DFF8;
        func_87C00120(vector,
            (f64)*(f32 *)(arg0 + 0x1804) * multiplier * 0.01,
            0.0, (f64)*(f32 *)(arg0 + 0x1800) * multiplier * 0.01);
        func_87C00C80(quaternion, vector);
    }
    func_87C01140(arg0 + 0x1838, arg0 + 0x1838, quaternion, D_8600E000);
    func_87C00AE4(arg0 + 0x1838, arg0 + 0x1838);
    if (*(f64 *)(arg0 + 0x17E0) > 0.0) {
        *(f64 *)(arg0 + 0x17E0) -= *(f64 *)(F47P(arg0)->state + 0x6890);
        *(f64 *)(arg0 + 0x17D0) = 0.0;
        *(f64 *)(arg0 + 0x17E8) = *(f64 *)(D_8600DE30 + 0xC8);
        func_86007A80(arg0, *(f64 *)(D_8600DE30 + 0xD8) * *(f64 *)(D_8600DE30 + 0x10));
        if (*(f64 *)(arg0 + 0x17E0) <= 0.0) {
            *(f64 *)(arg0 + 0x17E0) = 0.0;
            *(f64 *)(arg0 + 0x17E8) = D_8600DEF8;
            func_87C01DB8(&F47P(arg0)->anim, 0, 0);
        }
    } else {
        *(f64 *)(arg0 + 0x17E0) = 0.0;
        func_86007A80(arg0, D_8600DE40);
        if (*(s32 *)(arg0 + 0x1828) == 3 && *(f64 *)(arg0 + 0x17D0) > 0.0) {
            func_86007A80(arg0, D_8600DE40 * D_8600DF10);
            *(f64 *)(arg0 + 0xE8) = D_8600DEA8;
        }
        *(f64 *)(arg0 + 0x17E8) -= *(f64 *)(F47P(arg0)->state + 0x6890);
        if (*(f64 *)(arg0 + 0x17E8) < 0.0) {
            *(f64 *)(arg0 + 0x17E8) = 0.0;
        }
    }
    func_87C01A90((&F47P(arg0)->anim));
}

void func_86003754(u8 *arg0) {}

void func_8600375C(u8 *arg0, u8 *arg1, f64 arg2) {
    u8 sp38[0x18];
    u8 sp20[0x18];
    func_87C00308(sp20, arg0, arg1, 0.5);
    func_87C00160(sp38, arg1, arg0);
    func_87C00718(sp38, sp38, arg2);
    func_86007E4C(arg1, sp20, sp38);
}

extern f64 D_8600DF18;
extern s32 func_8600472C(u8 *);
void func_860037D8(u8 *arg0, u8 *arg1, s32 *arg2, f64 *arg3) {
    *arg2 = (*(s32 *)((u8 *)(arg1) + (0x1810)));
    if (func_8600472C(arg0) == 0) {
        func_87C01DB8(&F47P(arg0)->anim, 7, 1);
        if (func_8600472C(arg1) != 0) {
            (*(s32 *)((u8 *)(arg0) + (0x1898))) = 1;
            *arg3 = D_8600DF18;
            return;
        }
        *arg3 = D_8600DF20;
        (*(s32 *)((u8 *)(arg0) + (0x1898))) = 0;
    }
}

extern void Audio_PlaySoundWithPan(u16, void *);

void func_86003868(u8 *first, u8 *second, void *sound_context, f64 impact) {
    s32 next_index_first;
    s32 next_index_second;
    f64 next_timer_first;
    f64 next_timer_second;
    s32 special_pair;

    next_index_first = *(s32 *)(first + 0x1818);
    next_index_second = *(s32 *)(second + 0x1818);
    next_timer_first = *(f64 *)(first + 0x17D0);
    next_timer_second = *(f64 *)(second + 0x17D0);
    special_pair = func_8600472C(first) != 0 || func_8600472C(second) != 0;
    func_860037D8(first, second, &next_index_first, &next_timer_first);
    func_860037D8(second, first, &next_index_second, &next_timer_second);

    if (*(f64 *)(D_8600DE30 + 0x2A0) < impact && special_pair) {
        Audio_PlaySoundWithPan(20228, sound_context);
    } else if (*(f64 *)(D_8600DE30 + 0x298) < impact) {
        Audio_PlaySoundWithPan(20231, sound_context);
    } else if (*(f64 *)(D_8600DE30 + 0x290) < impact) {
        Audio_PlaySoundWithPan(20227, sound_context);
    }

    *(s32 *)(first + 0x1818) = next_index_first;
    *(s32 *)(second + 0x1818) = next_index_second;
    *(f64 *)(first + 0x17D0) = next_timer_first;
    *(f64 *)(second + 0x17D0) = next_timer_second;
    if (*(f64 *)(first + 0x17D0) < *(f64 *)(D_8600DE30 + 0xF0)) {
        *(f64 *)(first + 0x17F0) = *(f64 *)(D_8600DE30 + 0xF0);
    } else {
        *(f64 *)(first + 0x17F0) = *(f64 *)(first + 0x17D0);
    }
    if (*(f64 *)(second + 0x17D0) < *(f64 *)(D_8600DE30 + 0xF0)) {
        *(f64 *)(second + 0x17F0) = *(f64 *)(D_8600DE30 + 0xF0);
    } else {
        *(f64 *)(second + 0x17F0) = *(f64 *)(second + 0x17D0);
    }
    *(f64 *)(first + 0x17F8) = *(f64 *)(D_8600DE30 + 0x200);
    *(f64 *)(second + 0x17F8) = *(f64 *)(D_8600DE30 + 0x200);
}

void func_86003A0C(u8 *arg0) {
    *(s32 *)(arg0 + 0x1868) = 0;
    *(s32 *)(arg0 + 0x186C) = 0;
    func_87C01E30((u8 *)&F47P(arg0)->anim, (u8 *)D_8600D5DC + (MathUtil_Random_ZeroOne() > 0.5f) * 0xA, 0);
    func_87C01E98((u8 *)&F47P(arg0)->anim, MathUtil_Random_ZeroOne(), MathUtil_Random_ZeroOne());
}

extern void Audio_PlaySoundForPlayer(s32, u8, void *);
extern f64 MathUtil_Atan2d_fragment48(f64, f64);
void func_86003A98(u8 *arg0) {
    *(s32 *)(arg0 + 0x1868) = 0;
    *(s32 *)(arg0 + 0x186C) = 0;
    func_86001924(arg0);
    Audio_PlaySoundForPlayer(0x4F06, arg0[0x1813], arg0 + 0x1890);
    func_87C01E30(&F47P(arg0)->anim, D_8600D5F0, 0);
    *(f64 *)(arg0 + 0x17D0) = D_8600E020;
    *(f64 *)(arg0 + 0x17D8) = MathUtil_Atan2d_fragment48(*(f64 *)arg0, *(f64 *)(arg0 + 0x10));
    func_86001FCC(arg0);
}

extern void Audio_PlayObjectSound(u16, u8);
extern f64 MathUtil_Atan2d_fragment48(f64,f64);
extern void Audio_PlaySoundForPlayer(s32, u8, void *);
void func_86003B10(u8 *arg0) {
    s32 index;
    s32 offset;
    u8 *record;

    *(s32 *)(arg0 + 0x1868) = 1;
    *(s32 *)(arg0 + 0x186C) = 0;
    *(s32 *)(arg0 + 0x1820) += 1;
    func_86001924(arg0);
    Audio_PlaySoundForPlayer(0x4F05, arg0[0x1813], arg0 + 0x1890);
    *(f64 *)(arg0 + 0x17D8) = MathUtil_Atan2d_fragment48(-*(f64 *)arg0, -*(f64 *)(arg0 + 0x10));
    index = 0;
    offset = 0;
    *(f64 *)(arg0 + 8) += D_8600E018;
    if (*(f64 *)(arg0 + 0x17F8) > 0.0) {
        do {
            record = F47P(arg0)->state + offset;
            if (*(s32 *)(record + 0x1828) == 3 && index == *(s32 *)(arg0 + 0x1818)) {
                record[0x1990 + *(s32 *)(record + 0x1814)] = (u8)*(s32 *)(arg0 + 0x1810);
                record = F47P(arg0)->state + offset;
                *(s32 *)(record + 0x1814) += 1;
                Audio_PlayObjectSound(0xF04, (u8)index);
            }
            index++;
            offset += 0x1998;
        } while (index != 4);
        *(f64 *)(arg0 + 0x17F8) = -1.0;
    }
    if (D_8600E038 != 0 && *(s32 *)(arg0 + 0x1820) >= D_8600E038) {
        func_86003EFC(arg0, 8);
    }
}

extern void func_87C01DB8(); extern void func_87C00120(void *,f64,f64,f64); extern f64 MathUtil_Atan2d_fragment48(f64,f64); extern f64 D_8600DE68; extern f64 D_8600DE78;
void func_86003C68(u8 *arg0) {
    *(s32 *)(arg0+0x1868)=1;
    *(s32 *)(arg0+0x186C)=0;
    func_87C01DB8(&F47P(arg0)->anim,0,0);
    *(f64 *)(arg0+0x1858)=MathUtil_Atan2d_fragment48(-*(f64 *)arg0,-*(f64 *)(arg0+0x10));
    func_87C00120(arg0+0x30,0.0,D_8600DE78,0.0);
    *(f64 *)(arg0+0x17D0)=D_8600DE68;
    F47N_U8(&F47P(arg0)->main, 0x1D)=0x64;
}

void func_86003CFC(u8 *arg0) {
    *(s32 *)(arg0 + 0x1868) = 1;
    *(s32 *)(arg0 + 0x186C) = 1;
    func_87C01DB8(&F47P(arg0)->anim, 0, 0);
    F47N_U8(&F47P(arg0)->main, 0x1D) = 0xFF;
    *(f64 *)(arg0 + 0x17D0) = 0.0;
    *(f64 *)(arg0 + 0x17E0) = 0.0;
}

void func_86003D54(u8 *arg0) {
    *(s32 *)(arg0 + 0x1868) = 0;
    *(s32 *)(arg0 + 0x186C) = 1;
    func_87C01E30(&F47P(arg0)->anim, D_8600D5F4, 0);
    F47N_U8(&F47P(arg0)->main, 0x1D) = 0xFF;
    *(f64 *)(arg0 + 0x1858) = 0.0;
}

void func_86003DAC(u8 *arg0) {
    *(s32 *)(arg0 + 0x1868) = 1;
    *(s32 *)(arg0 + 0x186C) = 1;
    F47N_U8(&F47P(arg0)->main, 0x1D) = 0xFF;
    F47P(arg0)->inputCallback = (void *)func_86000AE0;
}

void func_86003DD0(u8 *arg0) {
    *(s32 *)(arg0+0x1868)=0;
    *(s32 *)(arg0+0x186C)=1;
    func_87C01E30(&F47P(arg0)->anim,D_8600D60C,0);
    func_87C00120(arg0+0x18,0.0,0.0,0.0);
    func_87C00120(arg0+0x30,0.0,0.0,0.0);
    F47N_U8(&F47P(arg0)->main, 0x1D)=0xFF;
}

void func_86003E5C(u8 *arg0) {
    *(s32 *)(arg0+0x1868)=1;
    *(s32 *)(arg0+0x186C)=1;
    func_87C01E30(&F47P(arg0)->anim,D_8600D60C,1);
    func_87C00120(arg0+0x18,0.0,0.0,0.0);
    func_87C00120(arg0+0x30,0.0,0.0,0.0);
    F47N_U8(&F47P(arg0)->main, 0x1D)=0xFF;
    *(f64 *)(arg0+0xC8) *= 3.0;
}

void func_86003EFC(void *arg0, s32 arg1) {
    u8 *object = arg0;

    *(s32 *)(object + 0x1828) = arg1;
    F47N_U8(&F47P(object)->main, 0x1D) = 255;
    *(f32 *)(object + 0x180C) = 0.0f;
    *(f64 *)(object + 0x17E0) = 0.0;
    switch (arg1) {
    case 0:
        func_86003A0C(object);
        break;
    case 2:
        func_86003C68(object);
        break;
    case 1:
        func_86003A98(object);
        break;
    case 4:
        func_86003B10(object);
        break;
    case 3:
        func_86003CFC(object);
        break;
    case 5:
        func_86003D54(object);
        break;
    case 6:
        func_86003DAC(object);
        break;
    case 7:
        func_86003DD0(object);
        break;
    case 8:
        func_86003E5C(object);
        break;
    }
}

void func_86003FDC(u8 *arg0, u8 *arg1, f32 arg2) {
    f64 direction[3];
    f64 final_rotation[4];
    f64 wobble[4];
    f64 heading[4];
    f64 product[4];
    MinigamePlayerBadge *badge;

    if ((*(s32 *)(arg0 + 0x1828) == 1 && F47P(arg0)->anim.held != 0) ||
        (*(s32 *)(arg0 + 0x1828) == 3 && *(f64 *)(arg0 + 0x17D0) > 0.0)) {
        func_87C00908(wobble, 0.0, 0.0,
            (f64)(__sinf((f32)(*(f64 *)(F47P(arg0)->state + 0x6888) * 0.02f)) * 0.03f));
    } else {
        func_87C008B0(wobble);
    }
    func_87C00908(heading, 0.0, *(f64 *)(arg0 + 0x1858), 0.0);
    func_87C00944(final_rotation, arg0 + 0x1838,
        func_87C00944(product, heading, wobble));
    func_87C00AE4(final_rotation, final_rotation);
    func_87C013CC(final_rotation, arg1);
    func_87C015E4(final_rotation, direction);
    func_87C002A8(direction, direction, 1.0);
    badge = &gF47.badges.badges[*(s32 *)(arg0 + 0x1810)];
    badge->offset.x = (f32)(*(f64 *)(D_8600DE30 + 0x18) * direction[0]);
    badge->offset.y = (f32)(*(f64 *)(D_8600DE30 + 0x18) * direction[1]);
    badge->offset.z = (f32)(*(f64 *)(D_8600DE30 + 0x18) * direction[2]);
    *(f32 *)(arg1 + 0x30) = (f32)((f64)arg2 * direction[0] + *(f64 *)arg0);
    *(f32 *)(arg1 + 0x34) = (f32)((f64)arg2 * direction[1] + *(f64 *)(arg0 + 8));
    *(f32 *)(arg1 + 0x38) = (f32)((f64)arg2 * direction[2] + *(f64 *)(arg0 + 0x10));
}

void func_860041E8(u8 *arg0, u8 *arg1, f32 arg2) {
    f64 direction[3];
    f64 final_rotation[4];
    f64 wobble[4];
    MinigamePlayerBadge *badge;
    f32 *record_x;
    f32 *record_y;
    f32 *record_z;
    f64 *position;
    f32 *out_x;
    f32 *out_y;
    f32 *out_z;
    u8 *orientation;

    if ((*(s32 *)(arg0 + 0x1828) == 1 && F47P(arg0)->anim.held != 0) ||
        (*(s32 *)(arg0 + 0x1828) == 3 && *(f64 *)(arg0 + 0x17D0) > 0.0)) {
        func_87C00908(wobble, 0.0, 0.0,
            (f64)(__sinf((f32)(*(f64 *)(F47P(arg0)->state + 0x6888) * 0.02f)) * 0.03f));
    } else {
        func_87C008B0(wobble);
    }
    orientation = arg0 + 0x1838;
    func_87C00944(final_rotation, orientation, wobble);
    func_87C00AE4(final_rotation, final_rotation);
    func_87C013CC(final_rotation, arg1);
    func_87C015E4(final_rotation, direction);
    func_87C002A8(direction, direction, 1.0);
    badge = &gF47.badges.badges[*(s32 *)(arg0 + 0x1810)];
    record_x = &badge->offset.x;
    *record_x = (f32)(*(f64 *)(D_8600DE30 + 0x18) * direction[0]);
    record_y = &badge->offset.y;
    *record_y = (f32)(*(f64 *)(D_8600DE30 + 0x18) * direction[1]);
    record_z = &badge->offset.z;
    *record_z = (f32)(*(f64 *)(D_8600DE30 + 0x18) * direction[2]);
    position = (f64 *)arg0;
    out_x = (f32 *)(arg1 + 0x30);
    *out_x = (f32)((f64)arg2 * direction[0] + position[0]);
    out_y = (f32 *)(arg1 + 0x34);
    *out_y = (f32)((f64)arg2 * direction[1] + position[1]);
    out_z = (f32 *)(arg1 + 0x38);
    *out_z = (f32)((f64)arg2 * direction[2] + position[2]);
}

extern s32 func_86009F28(void *, void *, void *);
void func_860043B4(register u8 *arg0, void *arg1) {
    Fragment47SteeringVector sp40;
    V4 sp20;
    if (func_86009F28(F47P(arg0)->state + 0x66B8, arg0, &sp40) != 0) {
        func_8600A04C(F47P(arg0)->state + 0x66B8, arg0, &sp20);
    } else if (func_86009F28(F47P(arg0)->state + 0x6668, arg0, &sp40) != 0) {
        func_8600A04C(F47P(arg0)->state + 0x6668, arg0, &sp20);
    } else {
        func_87C008B0(&sp20);
        func_87C00814(F47P(arg0)->state + 0x6848, arg0, &sp40);
    }
    func_87C013CC(&sp20, arg1);
    ((f32 *)((u8 *)arg1 + 0x30))[0]=(f32)sp40.x;
    ((f32 *)((u8 *)arg1 + 0x30))[1]=(f32)sp40.y;
    ((f32 *)((u8 *)arg1 + 0x30))[2]=(f32)sp40.z;
}

s32 func_86004494(void *arg0, f64 arg1) {
    s32 var_s1;
    s32 var_s3;
    s32 var_s4;
    u8 *temp_s0;
    var_s1 = 0;
    if (1) {
        var_s3 = 0;
        var_s4 = 4;
        while (var_s1 != var_s4) {
            temp_s0 = (F47P(arg0)->state) + var_s3;
            if ((var_s1 != (*((s32 *)(((u8 *)arg0) + 0x1810)))) && ((((*((f64 *)(((u8 *)arg0) + 0x17C8))) + (*((f64 *)(temp_s0 + 0x17C8)))) + arg1) > func_87C006F0(arg0, temp_s0))) return 0;
            var_s1 += 1;
            var_s3 += 0x1998;
        }
    }
    return 1;
}

extern f64 D_8600DEF8;
extern f32 __sinf(f32);
void func_86004544(u8 *arg0) {
    u8 pad[4];
    s32 blue;
    s32 width;
    s32 index;
    s32 flag;
    Gfx *dl;

    flag = 0;
    if (*(f64 *)(arg0 + 0x17E8) <= 0.0) {
        flag = 1;
    }
    if (flag != 0) {
        flag = func_860047AC(arg0) != 0;
    }
    blue = (s32)(flag ? __sinf((f32)(*(f64 *)(F47P(arg0)->state + 0x6888) * 50.0)) * 100.0f + 155.0f : 255.0f);
    width = (s32)(flag ? 48.0 : 48.0 - (*(f64 *)(arg0 + 0x17E8) / D_8600DEF8) * 48.0);
    gSPDisplayList(D_800D0510++, D_80094D90);
    index = *(s32 *)(arg0 + 0x1810) * 4;
    Gfx_FillRectRgb(*(s16 *)((u8 *)D_8600D20A + index), *(s16 *)((u8 *)D_8600D21A + index), 50, 10, 0, 0, 0);
    index = *(s32 *)(arg0 + 0x1810) * 4;
    Gfx_FillRectRgb((s16)(*(s32 *)((u8 *)D_8600D208 + index) + 1), (s16)(*(s32 *)((u8 *)D_8600D218 + index) + 1), (s16)width, 8, 255, 255, blue);
}

s32 func_8600472C(u8 *arg0) {
    s32 result = ((*(u32 *)(arg0 + 0x1828) ^ 3) < 1);
    if (result) {
        result = 0;
        if (0.0 < *(f64 *)(arg0 + 0x17E0)) {
            result = 1;
        }
    }
    return result;
}

s32 func_8600476C(u8 *arg0) {
    s32 result = ((*(u32 *)(arg0 + 0x1828) ^ 3) < 1);
    if (result) {
        result = 0;
        if (0.0 < *(f64 *)(arg0 + 0x17D0)) {
            result = 1;
        }
    }
    return result;
}

extern s32 func_8600472C(u8 *);
s32 func_860047AC(u8 *arg0) {
    s32 result = func_8600472C(arg0) == 0;
    if (result) {
        result = func_8600476C(arg0) == 0;
    }
    return result;
}

s32 func_860047E8(u8 *arg0) {
    s32 var_v1;

    var_v1 = 0;
    if ((*(f64 *)((u8 *)(arg0) + (0x17E8))) > 0.0) {
        var_v1 = 1;
    }
    if (var_v1 != 0) {
        var_v1 = func_860047AC(arg0) != 0;
    }
    return var_v1;
}
