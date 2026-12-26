#include "global.h"
#include "fragment79.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void* GeoNode_CreateContainer(void*, void*);



extern void GeoNode_CreateModelPart(void *, u8 *, s32, u8 *, u8 *, u8 *); // PORT: void * where the definition takes a pointer
extern void func_80038F8C(u8 *, u8 *);
// PORT: D_800948DC is declared in a header
extern Vec3f D_800948E4; // PORT: the unit scale, typed as in 229E0.h (was u8[])
// PORT: D_800948D0 is declared in a header
void func_841046E0(u8 *arg0) {
    GeoNode_CreateModelPart(0, arg0, -1, (u8 *)&D_800948D0, (u8 *)&D_800948DC, (u8 *)&D_800948E4);
    func_80038F8C((u8 *)&D_84190030, arg0);
    arg0[1] &= 0xFFFE;
}


void func_8410474C(void) {
    s32 i;

    GeoNode_CreateContainer(0, &D_84190030);
    for (i = 0; i < 32; i++) { // PORT: indexes the typed shapes (was a 0x16C-byte stride)
        func_841046E0((u8 *)&D_8418D2A0[i].shape);
        D_8418D2A0[i].inUse = 0;
    }
}

BattleParticle *func_841047A4(S1_unk_D_86002F58_004_000 *arg0) {
    return (BattleParticle *)arg0->unk_000.unk_14; // PORT: typed (was the word at +0x14), the shape's particle
}

// Claims the first 0x16C-byte entry of D_8418D2A0 whose word at +0x168 is 0
// and sets that word to 1; func_84104818 clears it again. When every entry up
// to D_84190020 is in use, passes "Can't Alloc Hms Effect Dynamic"
// to func_84105CA0 and returns NULL.
u8 *func_841047AC(void) {
    s32 i;
    u8 *entry;

    entry = NULL;
    i = 0;
    do {
        if (D_8418D2A0[i].inUse == 0) { // PORT: typed (was the word at +0x168 of a 0x16C-byte entry)
            D_8418D2A0[i].inUse = 1;
            entry = (u8 *)&D_8418D2A0[i];
            break;
        }
        i++;
    } while (i != 32); // PORT: was until the address D_84190020, the end of the N64 array
    if (entry == NULL) {
        func_84105CA0("Can't Alloc Hms Effect Dynamic");
    }
    return entry;
}

// PORT: func_8003F1DC is declared in port_types.h

void func_84104818(u8 *arg0) {
    s32 i;

    for (i = 0; i < 32; i++) {
        if (arg0 == (u8 *)&D_8418D2A0[i]) { // PORT: typed shapes (was a 0x16C-byte stride)
            break;
        }
    }
    if (i == 32) { // PORT: was the address D_84190020, the end of the N64 array
        func_84105CA0("Can't Remove Hms Shape");
    }
    D_8418D2A0[i].inUse = 0;
    D_8418D2A0[i].shape.unk_000.unk_02 &= 0xFFFD;
    func_8003F1DC(&D_8418D2A0[i]);
}
void func_8410488C(BattleParticle *arg0) {
    S1_unk_D_86002F58_004_000 *ptr = arg0->model;
    if (ptr != NULL) func_84104818((u8 *)ptr);
}

extern void ModelAnim_SetFrame(u8 *, s16);
void BattleAnim_SetModelAnimFrame(u8 *arg0, s16 arg1) {
    ModelAnim_SetFrame(arg0, arg1);
}

// PORT: D_8418CA20 is declared in a header
extern void func_8003F114(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
void func_841048E0(u8 *arg0, s16 arg1) {
    func_8003F114(arg0, 0, -1, D_8418CA20[arg1]);
}

extern void ModelAnim_BindTransformCurve(u8 *, s32, void *, s32); // PORT: void * where the definition takes a pointer
u16 Port_ModelAnimEndFrame(const void *curve);
void BattleAnim_BindModelAnim(u8 *arg0, s16 arg1) {
    ModelAnim_BindTransformCurve(arg0, 0, D_8418CA20[arg1], 0x10000);
}

void BattleAnim_BindModelAnimReversed(u8 *arg0, s16 arg1) {
    ModelAnim_BindTransformCurve(arg0, 0, D_8418CA20[arg1], 0xFFFF0000);
    ModelAnim_SetFrame(arg0, (s16)(Port_ModelAnimEndFrame(((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_04) - 1)); // PORT: the curve's last frame (was N64 offsets 0x44, 0xA)
}

void func_841049B4(u8* arg0) {
    ModelAnim_SetFrame(arg0, (s16)(Port_ModelAnimEndFrame(((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_04) - 1)); // PORT: the curve's last frame (was N64 offsets 0x44, 0xA)
}

s32 BattleAnim_IsModelAnimComplete(u8 *arg0) { s32 result = 0; if (((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_08 == 0) { result = 1; } return result; } // PORT: unk_040.unk_08 (was N64 offset 0x48)

extern u8 D_8418C958[];
extern s32 ParticleMath_HasBits(s32 *arg0, s32 arg1);
extern s32 GeoRender_FindAnchorPosition();
extern void func_8411DCCC(ActivePokemon *arg0, f32 *arg1);
extern f32 func_8411E1BC(ActivePokemon *arg0);
extern s32 func_8411E1D4(ActivePokemon *arg0);
extern f32 func_8411EF90(u8 *arg0);
extern s32 func_8411E1F8(ActivePokemon *arg0);
extern u8 *D_84193DD0;


void func_84104A00(BattleParticle *arg0) {
    BattleEffectEmitter *obj;
    s32 var;
    s32 index;

    // The vector at arg0+0x38 is written and also passed by address; giving it a
    // named f32* local costs one more stack slot and grows the frame.
    obj = arg0->descriptor;
    if (obj->spawn != NULL && obj->spawn->anchor != NULL && obj->spawn->anchor->kind == 1) {
        // Three-float offsets from D_8418C958, indexed by the anchor's index.
        arg0->anchor.x = ((f32 (*)[3])D_8418C958)[obj->spawn->anchor->index][0];
        arg0->anchor.y = ((f32 (*)[3])D_8418C958)[obj->spawn->anchor->index][1];
        arg0->anchor.z = ((f32 (*)[3])D_8418C958)[obj->spawn->anchor->index][2];
    } else {
        // obj+4 selects this branch chain; obj+8 carries the flags tested
        // further down.
        if (ParticleMath_HasBits((s32 *)&obj->flags, 0x1000000)) {
            arg0->anchor.x = 0.0f;
            arg0->anchor.y = 0.0f;
            arg0->anchor.z = 0.0f;
        } else if (ParticleMath_HasBits((s32 *)&obj->flags, 0x4000000)) {
            arg0->anchor.x = func_8411E1D4(arg0->owner) * -150.0f;
            arg0->anchor.y = 0.0f;
            arg0->anchor.z = 0.0f;
        } else if (ParticleMath_HasBits((s32 *)&obj->flags, 0x100000)) {
            func_8411DCCC(arg0->owner, &arg0->anchor.x);
            if (obj != NULL) {
                if (ParticleMath_HasBits((s32 *)&obj->flags, 0x40000)) {
                    arg0->anchor.y = 0.0f;
                } else if (ParticleMath_HasBits((s32 *)&obj->flags, 0x80000)) {
                    arg0->anchor.y = func_8411EF90((u8 *)arg0->owner);
                }
            }
        } else {
            if (ParticleMath_HasBits((s32 *)&obj->flags, 0x200000)) {
                var = 100;
            } else {
                var = arg0->side;
            }
            // The anchor is the third argument (a2) of
            // GeoRender_FindAnchorPosition; func_8411DCCC rewrites it when the call returns 0.
            if (!GeoRender_FindAnchorPosition((u8 *)arg0->owner, (s16)var, (S1_Vec3f *)&arg0->anchor)) {
                func_8411DCCC(arg0->owner, &arg0->anchor.x);
            }
            if (obj != NULL) {
                if (ParticleMath_HasBits((s32 *)&obj->flags, 0x40000)) {
                    arg0->anchor.y = 0.0f;
                } else if (ParticleMath_HasBits((s32 *)&obj->flags, 0x80000)) {
                    arg0->anchor.y = func_8411EF90((u8 *)arg0->owner);
                }
            }
        }
        // D_84193DD0 holds 16-byte records; bit 2 of the halfword at +0x12
        // enables the block below, which rebuilds the vector from the owner's position.
        index = func_8411E1F8(arg0->owner);
        if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 4) != 0) {
            if (!ParticleMath_HasBits((s32 *)&obj->flags2, 8)) {
                if (!ParticleMath_HasBits((s32 *)&obj->flags, 0x40000)) {
                    // PORT: typed (were the floats at +0x24 / +0x28 / +0x2C of the owner)
                    arg0->anchor.x = arg0->owner->displayObject.unk_024.x;
                    arg0->anchor.z = arg0->owner->displayObject.unk_024.z;
                    arg0->anchor.y = arg0->owner->displayObject.unk_024.y + func_8411E1BC(arg0->owner);
                    if (arg0->anchor.y >= 30.0f) {
                        arg0->anchor.y = 30.0f;
                    }
                    if (ParticleMath_HasBits((s32 *)&obj->flags, 0x80000)) {
                        arg0->anchor.y = 0.0f;
                    }
                }
            }
        }
        if (ParticleMath_HasBits((s32 *)&obj->flags2, 0x20)) {
            arg0->origin.x = 0.0f;
            arg0->origin.y = 0.0f;
            arg0->origin.z = 0.0f;
            arg0->anchor.x = D_84190020[0];
            arg0->anchor.y = D_84190020[1];
            arg0->anchor.z = D_84190020[2];
        }
    }
}

/* mkdraft:func_84104D28 begin */
// func_84104D28 - matched in src/fragments/79/fragment79_373F70.c
// (replaces the GLOBAL_ASM pragma for asm/us/nonmatchings/fragments/79/
//  fragment79_373F70/func_84104D28.s).
//
// File-scope declarations already present in fragment79_373F70.c:
//   extern u8 D_84190020[];
//   extern u8 D_8418D2A0[];
// and the functions defined above the splice point:
//   func_841047AC, func_841048E0, BattleAnim_BindModelAnim,
//   BattleAnim_BindModelAnimReversed, func_841049B4.


// The four 3-float vectors summed by func_84104D28 at arg1+0x38, +0x2C, +0x44
// and +0x50. Reading their components through a struct pointer is what makes
// IDO emit the loads and adds in the retail object's order; the same sum over
// *(f32 *)(arg1 + n) casts orders the last add's operands differently.

extern s32 ParticleMath_HasBits(s32 *arg0, s32 arg1);

extern void BattleAnim_GetPointAlongCameraRay(u8 *, f32);

// Allocates an effect object with func_841047AC (an entry of D_8418D2A0),
// cross-links it with the record arg1 (obj+0x14 = arg1, arg1+0xC = obj) and
// binds the animations named by the s16 indices at *(u8 **)(model + 0x14).
// obj+0x24, +0x28 and +0x2C become the component-wise sum of the four vectors
// at arg1+0x38, +0x2C, +0x44 and +0x50; when bit 0x10 of the word at model+8
// is set, D_84190020 also receives the sum of the first two.


S1_unk_D_86002F58_004_000 *func_84104D28(BattleEffectSpawn *arg0, BattleParticle *arg1, s32 arg2) {
    S1_unk_D_86002F58_004_000 *obj;
    ActivePokemon *state;
    BattleEffectEmitter *model;

    obj = (S1_unk_D_86002F58_004_000 *)func_841047AC();
    state = arg1->owner;
    model = arg0->source;
    if (obj != NULL) {
        obj->unk_000.unk_14 = (intptr_t)arg1; // PORT: a host pointer (was a 32-bit word)
        arg1->model = obj;
        arg1->side = arg2;
        if (ParticleMath_HasBits((s32 *)&model->flags, 1)) {
            BattleAnim_GetPointAlongCameraRay((u8 *)&arg1->anchor, model->look->rayDistance);
        } else {
            func_84104A00(arg1);
        }
        obj->unk_024.x = arg1->anchor.x + arg1->origin.x + arg1->offset.x + arg1->travel.x;
        obj->unk_024.y = arg1->anchor.y + arg1->origin.y + arg1->offset.y + arg1->travel.y;
        obj->unk_024.z = arg1->anchor.z + arg1->origin.z + arg1->offset.z + arg1->travel.z;
        if (ParticleMath_HasBits((s32 *)&model->flags2, 0x10)) {
            D_84190020[0] = arg1->anchor.x + arg1->origin.x;
            D_84190020[1] = arg1->anchor.y + arg1->origin.y;
            D_84190020[2] = arg1->anchor.z + arg1->origin.z;
        }
        func_84102750(arg1->model, model);
        if (model->look->modelId) {
            func_841048E0((u8 *)obj, model->look->modelId);
            if (state->displayObject.unk_000.unk_02 & 2) { // PORT: typed (was byte 2 of the owner)
                obj->unk_000.unk_02 |= 2;
            }
            if (ParticleMath_HasBits((s32 *)&model->flags2, 2)) {
                obj->animType = 3;
            }
        }
        if (model->look->animId) {
            if (ParticleMath_HasBits((s32 *)&model->flags, 0x4000)) {
                BattleAnim_BindModelAnimReversed((u8 *)obj, model->look->animId);
            } else {
                BattleAnim_BindModelAnim((u8 *)obj, model->look->animId);
            }
            if (ParticleMath_HasBits((s32 *)&model->flags, 0x8000)) {
                func_841049B4((u8 *)obj);
            }
        }
        obj->materialAlpha = arg1->primA;
    }
    return obj;
}
/* mkdraft:func_84104D28 end */

extern void BattleAnim_GetPointAlongCameraRay(u8 *, f32);
extern void func_841048E0(u8 *, s16);
S1_unk_D_86002F58_004_000 *func_84104F54(BattleParticle *arg0) {
    S1_unk_D_86002F58_004_000 *value;
    value = (S1_unk_D_86002F58_004_000 *)func_841047AC();
    if (value != NULL) {
        value->unk_000.unk_14 = (intptr_t)arg0; // PORT: a host pointer (was a 32-bit word)
        arg0->model = value;
        BattleAnim_GetPointAlongCameraRay((u8 *)&value->unk_024, 50.0f);
        func_841048E0((u8 *)value, 0x130);
    }
    return value;
}

u32 Port_MoveShow_TintOf(void *node) {
    if ((u8 *)node < (u8 *)D_8418D2A0 || (u8 *)node >= (u8 *)&D_8418D2A0[32] || ((S1_unk_D_86002F58_004_000 *)node)->unk_000.unk_14 == 0) return 0;
    return ((BattleParticle *)((S1_unk_D_86002F58_004_000 *)node)->unk_000.unk_14)->portTint;
}
