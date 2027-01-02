#include "global.h"
#include "fragment79.h"
#include "move_effects.h" // PORT: a mod's own move effects
#include "fragments/battle_engine_support/fragment27.h"
#include "3FBE0.h"
#include "38A00.h"
#include "3EA20.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void* GeoNode_CreateContainer(void*, void*);

extern void GeoNode_CreateModelPart(void *, u8 *, s32, u8 *, u8 *, u8 *); // PORT: void * where the definition takes a pointer
// PORT: D_800948DC is declared in a header
extern Vec3f D_800948E4; // PORT: the unit scale, typed as in 229E0.h (was u8[])

// PORT: D_800948D0 is declared in a header

/* Initializes a pooled effect model display object, appends it under the effect root node sEffectDisplayRootNode, and hides it initially. */
void BattleAnim_AttachEffectDisplayObject(S1_unk_D_86002F58_004_000 *arg0) {
    GeoNode_CreateModelPart(0, arg0, -1, (u8 *)&D_800948D0, (u8 *)&D_800948DC, (u8 *)&D_800948E4);
    GraphNode_AppendChild((u8 *)&sEffectDisplayRootNode, arg0);
    arg0->unk_000.unk_01 &= ~1;
}

/* Initializes the effect display root node sEffectDisplayRootNode and attaches all 32 pooled effect display objects in sEffectDisplayPool. */
void BattleAnim_InitEffectDisplayPool(void) {
    s32 i;

    GeoNode_CreateContainer(0, &sEffectDisplayRootNode);
    for (i = 0; i < 32; i++) { // PORT: indexes the typed shapes (was a 0x16C-byte stride)
        BattleAnim_AttachEffectDisplayObject((u8 *)&sEffectDisplayPool[i].shape);
        sEffectDisplayPool[i].inUse = 0;
    }
}

/* Returns the BattleParticle record back-pointer stored in an effect display object's node callback argument. */
BattleParticle *BattleAnim_GetEffectDisplayParticle(S1_unk_D_86002F58_004_000 *arg0) {
    return arg0->unk_000.unk_14; // PORT: typed (was the word at +0x14), the shape's particle
}

// Claims the first entry of sEffectDisplayPool whose unk_168 is 0 and sets it to 1;
// BattleAnim_FreeEffectDisplayObject clears it again. When all 32 entries are in use, passes
// "Can't Alloc Hms Effect Dynamic"
// to func_84105CA0 and returns NULL.
S1_unk_D_86002F58_004_000 *BattleAnim_AllocEffectDisplayObject(void) {
    s32 i;
    S1_unk_D_86002F58_004_000 *entry;

    entry = NULL;
    for (i = 0; i < 32; i++) {
        if (sEffectDisplayPool[i].inUse == 0) { // PORT: typed (was the word at +0x168 of a 0x16C-byte entry)
            sEffectDisplayPool[i].inUse = 1;
            entry = &sEffectDisplayPool[i].shape;
            break;
        }
    }
    if (entry == NULL) {
        func_84105CA0("Can't Alloc Hms Effect Dynamic");
    }
    return entry;
}

// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h

/* Frees a pooled effect display object in sEffectDisplayPool, clears its active flag bit, and resets its renderer state. */
void BattleAnim_FreeEffectDisplayObject(S1_unk_D_86002F58_004_000 *arg0) {
    s32 i;

    for (i = 0; i < 32; i++) {
        if (arg0 == &sEffectDisplayPool[i].shape) { // PORT: typed shapes (was a 0x16C-byte stride)
            break;
        }
    }
    if (i == 32) { // PORT: was the address sParticleCachedAnchorPos, the end of the N64 array
        func_84105CA0("Can't Remove Hms Shape");
    }
    sEffectDisplayPool[i].inUse = 0;
    sEffectDisplayPool[i].shape.unk_000.unk_02 &= ~2;
    ModelRenderer_ClearDisplayObject(&sEffectDisplayPool[i].shape);
}

/* Frees the effect display object attached to a particle record if one is bound. */
void BattleAnim_ReleaseParticleDisplayObject(BattleParticle *arg0) {
    S1_unk_D_86002F58_004_000 *ptr = arg0->model;
    if (ptr != NULL) BattleAnim_FreeEffectDisplayObject((u8 *)ptr);
}

extern void ModelAnim_SetFrame(u8 *, s16);

/* Sets the current keyframe of an effect display object's transform animation. */
void BattleAnim_SetModelAnimFrame(S1_unk_D_86002F58_004_000 *arg0, s16 arg1) {
    ModelAnim_SetFrame(arg0, arg1);
}

// PORT: sBattleAnimAssetPointers is declared in a header
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c

// PORT: the mod's effect (src/port/move_effects.h) a model of the pool belongs to; 0: none, or not one of the pool
u32 Port_EffectOfModel(const void *node) {
    const S1_unk_D_86002F58_004_000 *model = node;
    if ((u8 *)node < (u8 *)sEffectDisplayPool || (u8 *)node >= (u8 *)(sEffectDisplayPool + 32) || model->unk_000.unk_14 == 0) return 0;
    return ((BattleParticle *)model->unk_000.unk_14)->portEffect;
}

static void *Port_EffectAsset(const void *node, s16 id) {
    return Port_MoveEffects_Asset(Port_EffectOfModel(node), id, sBattleAnimAssetPointers[id]);
}

/* Initializes an effect display object's model geometry from battle animation asset slot sBattleAnimAssetPointers[arg1]. */
void BattleAnim_InitModel(S1_unk_D_86002F58_004_000 *arg0, s16 arg1) {
    Model_InitDisplayObject(arg0, 0, -1, Port_EffectAsset(arg0, arg1));
}

extern void ModelAnim_BindTransformCurve(u8 *, s32, void *, s32); // PORT: void * where the definition takes a pointer
u16 Port_ModelAnimEndFrame(const void *curve);

/* Binds a forward-playing transform animation curve from sBattleAnimAssetPointers[arg1] to an effect display object. */
void BattleAnim_BindModelAnim(S1_unk_D_86002F58_004_000 *arg0, s16 arg1) {
    ModelAnim_BindTransformCurve(arg0, 0, Port_EffectAsset(arg0, arg1), 0x10000);
}

/* Binds a reverse-playing transform animation curve from sBattleAnimAssetPointers[arg1] and seeks to its final frame. */
void BattleAnim_BindModelAnimReversed(S1_unk_D_86002F58_004_000 *arg0, s16 arg1) {
    ModelAnim_BindTransformCurve(arg0, 0, Port_EffectAsset(arg0, arg1), 0xFFFF0000);
    ModelAnim_SetFrame(arg0, (s16)(Port_ModelAnimEndFrame(((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_04) - 1)); // PORT: the curve's last frame (was N64 offsets 0x44, 0xA)
}

/* Seeks an effect display object's bound transform animation to its final frame. */
void BattleAnim_SetModelAnimEndFrame(u8* arg0) {
    ModelAnim_SetFrame(arg0, (s16)(Port_ModelAnimEndFrame(((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_04) - 1)); // PORT: the curve's last frame (was N64 offsets 0x44, 0xA)
}

/* Returns 1 if a display object's transform animation frame counter unk_040.unk_08 has reached zero, or 0 otherwise. */
s32 BattleAnim_IsModelAnimComplete(S1_unk_D_86002F58_004_000 *arg0) { s32 result = 0; if (arg0->unk_040.unk_08 == 0) { result = 1; } return result; }
 // PORT: unk_040.unk_08 (was N64 offset 0x48)

extern s32 GeoRender_FindAnchorPosition();

/* Computes a particle's world anchor position unk_38 from a shared anchor slot, arena origin, side offset, owner bone/center, underground clamp, or cached anchor sParticleCachedAnchorPos. */
void BattleAnim_UpdateParticleAnchor(BattleParticle *arg0) {
    BattleEffectEmitter *obj;
    s32 var;
    s32 index;

    // The vector at arg0+0x38 is written and also passed by address; giving it a
    // named f32* local costs one more stack slot and grows the frame.
    obj = arg0->descriptor;
    if (obj->spawn != NULL && obj->spawn->anchor != NULL && obj->spawn->anchor->kind == 1) {
        // Three-float offsets from sParticleSharedAnchors, indexed by the anchor's index.
        arg0->anchor.x = ((f32 (*)[3])((u8 *)sParticleSharedAnchors))[obj->spawn->anchor->index][0];
        arg0->anchor.y = ((f32 (*)[3])((u8 *)sParticleSharedAnchors))[obj->spawn->anchor->index][1];
        arg0->anchor.z = ((f32 (*)[3])((u8 *)sParticleSharedAnchors))[obj->spawn->anchor->index][2];
    } else {
        // obj+4 selects this branch chain; obj+8 carries the flags tested
        // further down.
        if (ParticleMath_HasBits((s32 *)&obj->flags, 0x1000000)) {
            arg0->anchor.x = 0.0f;
            arg0->anchor.y = 0.0f;
            arg0->anchor.z = 0.0f;
        } else if (ParticleMath_HasBits((s32 *)&obj->flags, 0x4000000)) {
            arg0->anchor.x = BattleActor_GetSideSign(arg0->owner) * -150.0f;
            arg0->anchor.y = 0.0f;
            arg0->anchor.z = 0.0f;
        } else if (ParticleMath_HasBits((s32 *)&obj->flags, 0x100000)) {
            BattleActor_GetDefaultAnchorPosition(arg0->owner, &arg0->anchor.x);
            if (obj != NULL) {
                if (ParticleMath_HasBits((s32 *)&obj->flags, 0x40000)) {
                    arg0->anchor.y = 0.0f;
                } else if (ParticleMath_HasBits((s32 *)&obj->flags, 0x80000)) {
                    arg0->anchor.y = BattleActor_GetGroundClearanceY((u8 *)arg0->owner);
                }
            }
        } else {
            if (ParticleMath_HasBits((s32 *)&obj->flags, 0x200000)) {
                var = 100;
            } else {
                var = arg0->side;
            }
            // The anchor is the third argument (a2) of
            // GeoRender_FindAnchorPosition; BattleActor_GetDefaultAnchorPosition rewrites it when the call returns 0.
            if (!GeoRender_FindAnchorPosition((u8 *)arg0->owner, (s16)var, (S1_Vec3f *)&arg0->anchor)) {
                BattleActor_GetDefaultAnchorPosition(arg0->owner, &arg0->anchor.x);
            }
            if (obj != NULL) {
                if (ParticleMath_HasBits((s32 *)&obj->flags, 0x40000)) {
                    arg0->anchor.y = 0.0f;
                } else if (ParticleMath_HasBits((s32 *)&obj->flags, 0x80000)) {
                    arg0->anchor.y = BattleActor_GetGroundClearanceY((u8 *)arg0->owner);
                }
            }
        }
        // sActiveSnapshotPtr holds 16-byte records; bit 2 of the halfword at +0x12
        // enables the block below, which rebuilds the vector from the owner's position.
        index = BattleActor_GetSideIndex(arg0->owner);
        if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) != 0) {
            if (!ParticleMath_HasBits((s32 *)&obj->flags2, 8)) {
                if (!ParticleMath_HasBits((s32 *)&obj->flags, 0x40000)) {
                    // PORT: typed (were the floats at +0x24 / +0x28 / +0x2C of the owner)
                    arg0->anchor.x = arg0->owner->displayObject.unk_024.x;
                    arg0->anchor.z = arg0->owner->displayObject.unk_024.z;
                    arg0->anchor.y = arg0->owner->displayObject.unk_024.y + BattleActor_GetHeightAboveBase(arg0->owner);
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
            arg0->anchor.x = ((f32 *)&sParticleCachedAnchorPos)[0];
            arg0->anchor.y = ((f32 *)&sParticleCachedAnchorPos)[1];
            arg0->anchor.z = ((f32 *)&sParticleCachedAnchorPos)[2];
        }
    }
}

/* mkdraft:BattleAnim_CreateParticleModel begin */
// BattleAnim_CreateParticleModel - matched in src/fragments/79/fragment79_373F70.c
// (replaces the GLOBAL_ASM pragma for asm/us/nonmatchings/fragments/79/
//  fragment79_373F70/BattleAnim_CreateParticleModel.s).
//
// File-scope declarations already present in fragment79_373F70.c:
//   extern u8 sParticleCachedAnchorPos[];
//   extern u8 sEffectDisplayPool[];
// and the functions defined above the splice point:
//   BattleAnim_AllocEffectDisplayObject, BattleAnim_InitModel, BattleAnim_BindModelAnim,
//   BattleAnim_BindModelAnimReversed, BattleAnim_SetModelAnimEndFrame.

// The four 3-float vectors summed by BattleAnim_CreateParticleModel at arg1+0x38, +0x2C, +0x44
// and +0x50. Reading their components through a struct pointer is what makes
// IDO emit the loads and adds in the retail object's order; the same sum over
// *(f32 *)(arg1 + n) casts orders the last add's operands differently.

// Allocates an effect object with BattleAnim_AllocEffectDisplayObject (an entry of sEffectDisplayPool),
// cross-links it with the record arg1 (obj+0x14 = arg1, arg1+0xC = obj) and
// binds the animations named by the s16 indices at *(u8 **)(model + 0x14).
// obj+0x24, +0x28 and +0x2C become the component-wise sum of the four vectors
// at arg1+0x38, +0x2C, +0x44 and +0x50; when bit 0x10 of the word at model+8
// is set, sParticleCachedAnchorPos also receives the sum of the first two.

/* Allocates and links an effect display object for a particle, resolves its initial anchor position, and binds its model geometry and animation. */
S1_unk_D_86002F58_004_000 *BattleAnim_CreateParticleModel(BattleEffectSpawn *arg0, BattleParticle *arg1, s32 arg2) {
    S1_unk_D_86002F58_004_000 *obj;
    ActivePokemon *state;
    BattleEffectEmitter *model;

    obj = (S1_unk_D_86002F58_004_000 *)BattleAnim_AllocEffectDisplayObject();
    state = arg1->owner;
    model = arg0->source;
    if (obj != NULL) {
        obj->unk_000.unk_14 = (intptr_t)arg1; // PORT: a host pointer (was a 32-bit word)
        arg1->model = obj;
        arg1->side = arg2;
        if (ParticleMath_HasBits((s32 *)&model->flags, 1)) {
            BattleAnim_GetPointAlongCameraRay((u8 *)&arg1->anchor, model->look->rayDistance);
        } else {
            BattleAnim_UpdateParticleAnchor(arg1);
        }
        obj->unk_024.x = arg1->anchor.x + arg1->origin.x + arg1->offset.x + arg1->travel.x;
        obj->unk_024.y = arg1->anchor.y + arg1->origin.y + arg1->offset.y + arg1->travel.y;
        obj->unk_024.z = arg1->anchor.z + arg1->origin.z + arg1->offset.z + arg1->travel.z;
        if (ParticleMath_HasBits((s32 *)&model->flags2, 0x10)) {
            ((f32 *)&sParticleCachedAnchorPos)[0] = arg1->anchor.x + arg1->origin.x;
            ((f32 *)&sParticleCachedAnchorPos)[1] = arg1->anchor.y + arg1->origin.y;
            ((f32 *)&sParticleCachedAnchorPos)[2] = arg1->anchor.z + arg1->origin.z;
        }
        Particle_RecordAnchorPosition(arg1->model, model);
        if (model->look->modelId) {
            BattleAnim_InitModel((u8 *)obj, model->look->modelId);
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
                BattleAnim_SetModelAnimEndFrame((u8 *)obj);
            }
        }
        obj->materialAlpha = arg1->primA;
    }
    return obj;
}

/* mkdraft:BattleAnim_CreateParticleModel end */

/* Allocates an effect display object placed 50 units along the camera ray and initializes asset 0x130 for a mode-4 screen overlay. */
S1_unk_D_86002F58_004_000 *BattleAnim_CreateCameraOverlayModel(BattleParticle *arg0) {
    S1_unk_D_86002F58_004_000 *value;
    value = (S1_unk_D_86002F58_004_000 *)BattleAnim_AllocEffectDisplayObject();
    if (value != NULL) {
        value->unk_000.unk_14 = (intptr_t)arg0; // PORT: a host pointer (was a 32-bit word)
        arg0->model = value;
        BattleAnim_GetPointAlongCameraRay(&value->unk_024, 50.0f);
        BattleAnim_InitModel((u8 *)value, 0x130);
    }
    return value;
}
