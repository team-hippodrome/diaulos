#include "global.h"
#include "fragment79.h"

#include "moves.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8 BattleActor_GetSpecialCueBoneId(ActivePokemon *, s32);



void BattleAnim_QueueMoveBase(arg0, arg1, arg2)
    s32 arg0;
    ActivePokemon *arg1;
    ActivePokemon *arg2;
{
    sPrimaryAnimQueuedId = arg0;
    sPrimaryAnimPending = 1;
    sBattleAnimCurrentOwner = arg1;
    sBattleAnimSecondaryOwner = arg1;
    sBattleAnimTertiaryOwner = arg2;
    sBattleAnimImpactPhaseFlag = 0;
}

extern void BattleAnim_QueueMoveBase();
extern u32 sPrimaryAnimPhaseMode;
// PORT: retail falls through to BattleAnim_QueueMoveBase with its own a0-a2 untouched; callers pass (move, user, target)
void BattleAnim_QueueMoveAttack(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    BattleAnim_QueueMoveBase(arg0, arg1, arg2);
    sPrimaryAnimPhaseMode = 0;
}

extern void BattleAnim_QueueMoveBase();
extern u32 sPrimaryAnimPhaseMode;

void BattleAnim_QueueMoveImpact(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    BattleAnim_QueueMoveBase(arg0, arg1, arg2);
    sBattleAnimCurrentOwner = arg2;
    sPrimaryAnimPhaseMode = 2;
    sBattleAnimImpactPhaseFlag = 1;
}
void BattleAnim_SetImpactPhaseOnly(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    sBattleAnimCurrentOwner = arg2;
    sPrimaryAnimPhaseMode = 2;
    sBattleAnimImpactPhaseFlag = 1;
}

void BattleAnim_StopAllEffects(s32 arg0);
void BattleAnim_QueueMoveImpactChecked(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    if (((*(u8 *)((u8 *)(sActiveSnapshotPtr) + (9))) & 7) == 1) {
        switch (arg0) {                             /* irregular */
        case 0x2D:
            BattleAnim_QueueMoveImpact(arg0, arg1, arg2);
            return;
        case 0x2F:
            BattleAnim_QueueMoveImpact(arg0, arg1, arg2);
            return;
        case 0x30:
            BattleAnim_QueueMoveImpact(arg0, arg1, arg2);
            return;
        case 0x5F:
            BattleAnim_QueueMoveImpact(arg0, arg1, arg2);
            return;
        case 0x67:
            BattleAnim_QueueMoveImpact(arg0, arg1, arg2);
            return;
        case 0xAD:
            BattleAnim_QueueMoveImpact(arg0, arg1, arg2);
            return;
        case 0x39:
            BattleAnim_SetImpactPhaseOnly(arg0, arg1, arg2);
            return;
        case 0xC3:
            BattleAnim_QueueMoveImpact(arg0, arg1, arg2);
            return;
        default:
            BattleAnim_StopAllEffects(1);
            return;
        }
    } else {
        BattleAnim_QueueMoveImpact(arg0, arg1, arg2);
    }
}

extern u32 sPrimaryAnimPhaseMode;
extern u32 sDigMoundEventPending;
extern void BattleAnim_QueueMoveBase();
// PORT: as BattleAnim_QueueMoveAttack (retail forwards its a0-a2 untouched)
void BattleAnim_QueueMoveCharge(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    BattleAnim_QueueMoveBase(arg0, arg1, arg2);
    sPrimaryAnimPhaseMode = 1;
    if (arg0 == 0x5B) {
        sDigMoundEventPending = 1;
    }
}

void BattleAnim_QueueEventAnim(s32 arg0, ActivePokemon *arg1) {
    sSecondaryAnimQueuedId = arg0;
    sSecondaryAnimPending = 1;
    sBattleAnimCurrentOwner = arg1;
    if (arg0 == 0x12C) {
        sForcedSwitchFadeTrigger = 1;
    }
}

void BattleAnim_GetSharedAnchorPosition(void *arg0, s32 arg1) {
    u8 *p = (u8 *)&sParticleSharedAnchors + arg1 * 0xC;
    *(f32 *)((u8 *)arg0 + 0x0) = *(f32 *)(p + 0x0);
    *(f32 *)((u8 *)arg0 + 0x4) = *(f32 *)(p + 0x4);
    *(f32 *)((u8 *)arg0 + 0x8) = *(f32 *)(p + 0x8);
}

void BattleAnim_TriggerDigMoundEvent(s32 arg0) {
    s32 one = 1;
    if ((sDigMoundEventPending != 0) && (arg0 == one) && (one == sPrimaryAnimPhaseMode) && (sPrimaryAnimQueuedId == DIG)) {
        BattleAnim_QueueEventAnim(0x12D, sBattleAnimCurrentOwner);
        sDigMoundEventPending = 0;
    }
}

extern void Particle_ClearActiveForMoveEnd(); extern void BattleAnim_CleanupEffectCallbacks(); extern void BattleAnim_TriggerDigMoundEvent(); void BattleAnim_StopAllEffects(s32 arg0){ ParticleEmitter_ClearAll(); /* PORT: takes no argument */ Particle_ClearActiveForMoveEnd(arg0); BattleAnim_CleanupEffectCallbacks(arg0); BattleAnim_TriggerDigMoundEvent(arg0); }

/* mkdraft:BattleAnim_ReleaseOwnerPersistentEffects begin */
extern float sqrtf(float value);

void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *arg0)
{
  s32 var_s1;
  BattleParticle *var_s0;
  S1_unk_D_86002F58_004_000 *temp_v0;
  var_s0 = sParticlePool;
 var_s1 = 0; do { if (((var_s0->active != 0) && (Particle_HasFlags(var_s0, 0x10000) != 0)) && (arg0 == var_s0->owner)) { Particle_ClearFlags(var_s0, 0x10080U); if (Particle_HasFlags(var_s0, 0x8000) != 0) { Particle_Deactivate(var_s0); if (1) { } if (1) { } if (1) { } if (1) { } if (1) { } if (1) { } temp_v0 = var_s0->model;
        if (temp_v0 != NULL)
        {
          temp_v0->unk_000.unk_01 = (u8) (temp_v0->unk_000.unk_01 & (~1));
        }
      }
    }
    var_s1 += 1;
    var_s0++;
  }
  while (var_s1 != 0x12C);
}
/* mkdraft:BattleAnim_ReleaseOwnerPersistentEffects end */

/* mkdraft:BattleAnim_PruneOwnerPersistentEffects begin */
extern s32 BattleActor_GetSideIndex(ActivePokemon *);


void BattleAnim_PruneOwnerPersistentEffects(ActivePokemon *arg0) {
    s32 index;
    BattleParticle *entry;
    BattleEffectLook *child;
    BattleEffectLook *object;
    u8 result;

    entry = sParticlePool;
    for (index = 0; index < 300; index++, entry++) {
        if ((entry->active != 0) && (Particle_HasFlags(entry, 0x10000) != 0) &&
            (entry->owner == arg0)) {
            result = 0;
            // Both locals read the descriptor's look (N64: entry+0x10, then +0x14).
            object = Port_ParticleLook(entry);
            child = Port_ParticleLook(entry);
            // sActiveSnapshotPtr + 16 is an array of 16-byte species records; element 0 is
            // the flag word tested here.
            if (((((u16 (*)[8])((sActiveSnapshotPtr + 16)))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0) &&
                (child != NULL)) {
                // Species 18 in the 7-mask case.
                if (child->modelId == 18) {
                    result = 1;
                }
            }
            if (((((u16 (*)[8])((sActiveSnapshotPtr + 16)))[BattleActor_GetSideIndex(arg0)][0] == 0x20) &&
                 (object != NULL)) &&
                (object->modelId == 317)) {
                result = 1;
            }
            if (((((u16 (*)[8])((sActiveSnapshotPtr + 18)))[BattleActor_GetSideIndex(arg0)][0] & 4) != 0) &&
                (object != NULL)) {
                // Species 211 in the 4-mask case.
                if (object->modelId == 211) {
                    result = 1;
                }
            }
            if (result == 0) {
                Particle_ClearFlags(entry, 0x10080);
                if (Particle_HasFlags(entry, 0x8000) != 0) {
                    Particle_Deactivate(entry);
                    if (1) { } // karodo
                    if (entry->model != NULL) {
                        entry->model->unk_000.unk_01 &= ~1;
                    }
                }
            }
        }
    }
}
/* mkdraft:BattleAnim_PruneOwnerPersistentEffects end */

/* mkdraft:BattleAnim_ReleaseOwnerEffectsExceptDig begin */


void BattleAnim_ReleaseOwnerEffectsExceptDig(ActivePokemon *arg0) {
    BattleEffectLook *temp_v1;
    s32 var_s1;
    BattleParticle *var_s0;
    S1_unk_D_86002F58_004_000 *temp_v0_2;

    var_s0 = sParticlePool;
    for (var_s1 = 0; var_s1 != 0x12C; var_s0++) {
        if ((var_s0->active != 0) && (Particle_HasFlags(var_s0, 0x10000) != 0) && (arg0 == var_s0->owner) && ((temp_v1 = Port_ParticleLook(var_s0), (temp_v1 == NULL)) || (temp_v1->modelId != 0xD3))) {
            Particle_ClearFlags(var_s0, 0x10080);
            if (Particle_HasFlags(var_s0, 0x8000) != 0) {
                Particle_Deactivate(var_s0);
                if (0) { } // karodo: empty block after the call; without it IDO colors the 0xC pointer v1 instead of v0
                temp_v0_2 = var_s0->model;
                if (temp_v0_2 != NULL) {
                    temp_v0_2->unk_000.unk_01 = (u8) (temp_v0_2->unk_000.unk_01 & ~1);
                }
            }
        }
        var_s1 += 1;
    }
}
/* mkdraft:BattleAnim_ReleaseOwnerEffectsExceptDig end */

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif


void BattleAnim_HideOwnerStatusEffect(ActivePokemon *arg0, s32 arg1) {
    BattleEffectLook *look;
    s32 var_s1;
    BattleParticle *var_s0;

    var_s0 = sParticlePool;
    var_s1 = 0;
    do {
        if ((var_s0->active != 0) && (arg0 == var_s0->owner)) {
            look = Port_ParticleLook(var_s0);
            switch (arg1) {                         /* irregular */
            case 0:
                if ((look != NULL) && (look->modelId == 0xD3)) {
                    if (var_s0->model != NULL) {
                        var_s0->model->unk_000.unk_01 &= ~1;
                    }
                }
                break;
            case 1:
                if ((look != NULL) && (look->modelId == 0x13D)) {
                    if (var_s0->model != NULL) {
                        var_s0->model->unk_000.unk_01 &= ~1;
                    }
                }
                break;
            case 2:
                if ((look != NULL) && (look->modelId == 0x12)) {
                    Particle_SetFlags(var_s0, 0x100000);
                }
                break;
            }
        }
        var_s1 += 1;
        var_s0++;
    } while (var_s1 != 0x12C);
}
void BattleAnim_ShowOwnerStatusEffect(ActivePokemon *arg0, s32 arg1) {
    BattleParticle *record;
    BattleEffectLook *look;
    s32 found;
    s32 i;

    record = sParticlePool;
    found = 0;
    i = 0;
    do {
        if ((record->active != 0) && (record->owner == arg0)) {
            look = Port_ParticleLook(record);
            switch (arg1) {
                case 0:
                    if ((look != NULL) && (look->modelId == 211)) {
                        if (record->model != NULL) {
                            record->model->unk_000.unk_01 |= 1;
                            found = 1;
                        }
                    }
                    break;
                case 1:
                    if ((look != NULL) && (look->modelId == 317)) {
                        if (record->model != NULL) {
                            record->model->unk_000.unk_01 |= 1;
                            found = 1;
                        }
                    }
                    break;
                case 2:
                    if ((look != NULL) && (look->modelId == 18)) {
                        Particle_ClearFlags(record, 0x100000);
                        found = 1;
                    }
                    break;
            }
        }
        i++;
        if (found) {
            return;
        }
        record++;
    } while (i != 300);
}

void BattleAnim_StopWeatherEffect(s32 arg0) {
    BattleParticle *record;
    s32 i;
    s32 flag;

    record = sParticlePool;
    if (arg0 == 1) {
        ParticleEmitter_ClearAll();
        BattleAnim_QueueEventAnim(287, sBattleAnimCurrentOwner);
        return;
    }
    flag = 0x40080;
    for (i = 0; i != 300; i++) {
        if (record->active != 0) {
            if (Particle_HasFlags(record, 0x40000) != 0) {
                Particle_ClearFlags(record, flag);
            }
        }
        record++;
    }
}


void BattleAnim_InitEffectCallbackSlots(void) {
    s32 index;

    sEffectCallbackSlotCursor = 0;
    for (index = 0; index < 8; index++) {
        sEffectUpdateCallbacks[index] = NULL;
        sEffectDrawCallbacks[index] = NULL;
    }
    sProceduralEffectPersist = 0;
    sProceduralEffectStateFlag = 0;
}

/* mkdraft:BattleAnim_StartProceduralEffect begin */


void BattleAnim_StartProceduralEffect(s32 arg0) {
    sProceduralEffectStartTable[arg0](arg0);
    if (*(s8 *)((u8 *)&sEffectCallbackSlotCursor + 0) >= 8) {
        sEffectCallbackSlotCursor = 0;
    }
    // FAKE: dead address comparison forces IDO to materialize the destination base with `la`
    // (lui+addiu+addu) while the source load stays folded (lui %hi + addu + lw %lo); without
    // this line the store folds too and the function is 34 instructions (score 955).
    if (&sEffectUpdateCallbacks[*(s8 *)((u8 *)&sEffectCallbackSlotCursor + 0)] == NULL) {
    }
    sEffectUpdateCallbacks[*(s8 *)((u8 *)&sEffectCallbackSlotCursor + 0)] = sProceduralEffectUpdateTable[arg0];
    sEffectDrawCallbacks[*(s8 *)((u8 *)&sEffectCallbackSlotCursor + 0)] = sProceduralEffectDrawTable[arg0];
    *(s8 *)((u8 *)&sEffectCallbackSlotCursor + 0) += 1;
}
/* mkdraft:BattleAnim_StartProceduralEffect end */

/* mkdraft:BattleAnim_UpdateEffectCallbacks begin */
void BattleAnim_UpdateEffectCallbacks(void* arg0) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if ((sEffectUpdateCallbacks[i] != NULL) && (sEffectUpdateCallbacks[i]() != 0)) {
            sEffectUpdateCallbacks[i] = NULL;
            sEffectDrawCallbacks[i] = NULL;
        }
    }
}
/* mkdraft:BattleAnim_UpdateEffectCallbacks end */

/* mkdraft:BattleAnim_DrawEffectCallbacks begin */
void BattleAnim_DrawEffectCallbacks(void* arg0) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (sEffectDrawCallbacks[i] != NULL) {
            sEffectDrawCallbacks[i]();
        }
    }
}
/* mkdraft:BattleAnim_DrawEffectCallbacks end */

void BattleAnim_ClearEffectCallbackSlots(void) {
    s32 i;

    sEffectCallbackSlotCursor = 0;
    for (i = 0; i < 8; i++) {
        sEffectUpdateCallbacks[i] = NULL;
        sEffectDrawCallbacks[i] = NULL;
    }
}

void BattleAnim_ResetAllProceduralEffects(void) {
    s32 var_v0;

    sEffectCallbackSlotCursor = 0;
    for (var_v0 = 0; var_v0 < 8; var_v0++) {
        sEffectUpdateCallbacks[var_v0] = NULL;
        sEffectDrawCallbacks[var_v0] = NULL;
    }
    sProceduralEffectPersist = 0;
    sProceduralEffectStateFlag = 0;
    BattleAnim_ResetAuxAndTrailEffects();
}

void BattleAnim_CleanupEffectCallbacks(s32 arg0) {
    if (arg0 == 0) {
        if (sProceduralEffectPersist == 0) {
            BattleAnim_ClearEffectCallbackSlots();
        }
    } else {
        BattleAnim_ResetAllProceduralEffects();
    }
}

extern S1_unk_D_86002F34_00C *sBattleAnimCameraContext;
S1_unk_D_86002F34_00C *BattleAnim_GetCameraContext(void) { // PORT: a pointer (was u32)
    return sBattleAnimCameraContext;
}

extern s32 BattleActor_GetSpecies(ActivePokemon *arg0);
s32 BattleAnim_GetSecondaryOwnerSpecies(void) {
    // PORT: the decomp sync's merge lost this body (BattleActor_GetSpecies is declared by the port)
    return BattleActor_GetSpecies(sBattleAnimSecondaryOwner);
}

void BattleAnim_SetEffectStateFlag(u32 arg0) {
    sProceduralEffectStateFlag = arg0;
}

u32 BattleAnim_GetEffectStateFlag(void) {
    return sProceduralEffectStateFlag;
}

u32 BattleAnim_GetImpactPhaseFlag(void) {
    return sBattleAnimImpactPhaseFlag;
}

extern u32 BattleActor_GetEffectScale(ActivePokemon *arg0);
f32 BattleAnim_GetCurrentOwnerScale(void) {
    f32 var_ft1;
    u32 temp_v0;

    temp_v0 = BattleActor_GetEffectScale((u8 *) sBattleAnimCurrentOwner);
    var_ft1 = (f32) temp_v0;
    return var_ft1 * D_84188E20;
}

f32 BattleAnim_GetSecondaryOwnerScale(void) {
    f32 var_ft1;
    u32 temp_v0;

    temp_v0 = BattleActor_GetEffectScale(sBattleAnimSecondaryOwner);
    var_ft1 = (f32) temp_v0;
    return var_ft1 * D_84188E24;
}

f32 BattleAnim_GetTertiaryOwnerScale(void) {
    f32 var_ft1;
    u32 temp_v0;

    temp_v0 = BattleActor_GetEffectScale(sBattleAnimTertiaryOwner);
    var_ft1 = (f32) temp_v0;
    return var_ft1 * D_84188E28;
}

extern u8 BattleActor_GetSpecialCueScale(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
f32 BattleAnim_GetCurrentOwnerEventScale(void) {
    f32 var_ft1;
    u32 temp_v0;

    temp_v0 = BattleActor_GetSpecialCueScale(sBattleAnimCurrentOwner, sSecondaryAnimQueuedId);
    var_ft1 = (f32) temp_v0;
    return var_ft1 * D_84188E2C;
}

extern Vec3f *ParticleMath_RotateVec3fY(Vec3f *, Vec3f, Vec3s);
extern s32 BattleActor_GetEffectOffsetX(ActivePokemon *arg0);
extern s32 BattleActor_GetEffectOffsetY(ActivePokemon *arg0);
extern s32 BattleActor_GetEffectOffsetZ(ActivePokemon *arg0);
void BattleAnim_AddOwnerMoveAnchorOffset(ActivePokemon *arg0, Vec3f *pos) {
    Vec3f offset;
    Vec3f rotated;

    offset.x = (s8)BattleActor_GetEffectOffsetX(arg0);
    offset.y = (s8)BattleActor_GetEffectOffsetY(arg0);
    offset.z = (s8)BattleActor_GetEffectOffsetZ(arg0);
    ParticleMath_RotateVec3fY(&rotated, offset, *(Vec3s *)&arg0->displayObject.unk_01E.x);
    pos->x += rotated.x;
    pos->y += rotated.y;
    pos->z += rotated.z;
}

extern S1_Vec3f *GeoRender_FindAnchorPosition(u8 *, s16, S1_Vec3f *); // PORT: as in 229E0.h
s32 BattleActor_GetMoveAnchorBoneId(ActivePokemon *arg0);
extern void BattleActor_GetDefaultAnchorPosition(ActivePokemon *arg0, f32 *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
void BattleAnim_GetCurrentOwnerAnchorPos(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    if (GeoRender_FindAnchorPosition((u8 *)sBattleAnimCurrentOwner, BattleActor_GetMoveAnchorBoneId(sBattleAnimCurrentOwner), (S1_Vec3f *)arg0) == 0) {
        BattleActor_GetDefaultAnchorPosition(sBattleAnimCurrentOwner, arg0);
    }
    BattleAnim_AddOwnerMoveAnchorOffset(sBattleAnimCurrentOwner, arg0);
}

void BattleAnim_GetSecondaryOwnerAnchorPos(void *position) {
    if (GeoRender_FindAnchorPosition((u8 *)sBattleAnimSecondaryOwner, BattleActor_GetMoveAnchorBoneId(sBattleAnimSecondaryOwner), (S1_Vec3f *)position) == 0) {
        BattleActor_GetDefaultAnchorPosition(sBattleAnimSecondaryOwner, position);
    }
    BattleAnim_AddOwnerMoveAnchorOffset(sBattleAnimSecondaryOwner, position);
}

extern s32 BattleActor_GetHitAnchorBoneId(ActivePokemon *);
s32 BattleAnim_GetTertiaryOwnerHitAnchorPos(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    if (GeoRender_FindAnchorPosition((u8 *)sBattleAnimTertiaryOwner, BattleActor_GetHitAnchorBoneId(sBattleAnimTertiaryOwner), (S1_Vec3f *)arg0) == 0) {
        BattleActor_GetDefaultAnchorPosition(sBattleAnimTertiaryOwner, arg0);
    }
    BattleAnim_AddOwnerMoveAnchorOffset(sBattleAnimTertiaryOwner, arg0);
}

void BattleAnim_GetCurrentOwnerCenterPos(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    BattleActor_GetDefaultAnchorPosition(sBattleAnimCurrentOwner, arg0);
    BattleAnim_AddOwnerMoveAnchorOffset(sBattleAnimCurrentOwner, arg0);
}

void BattleAnim_GetSecondaryOwnerCenterPos(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    BattleActor_GetDefaultAnchorPosition(sBattleAnimSecondaryOwner, arg0);
    BattleAnim_AddOwnerMoveAnchorOffset(sBattleAnimSecondaryOwner, arg0);
}

void BattleAnim_GetTertiaryOwnerCenterPos(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    BattleActor_GetDefaultAnchorPosition(sBattleAnimTertiaryOwner, arg0);
    BattleAnim_AddOwnerMoveAnchorOffset(sBattleAnimTertiaryOwner, arg0);
}

/* mkdraft:BattleAnim_GetTertiaryOwnerTargetPos begin */

extern f32 BattleActor_GetHeightAboveBase(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
extern s32 BattleActor_GetSideIndex(ActivePokemon *);


void BattleAnim_GetTertiaryOwnerTargetPos(Vec3f *arg0) {
    if (GeoRender_FindAnchorPosition((u8 *)sBattleAnimTertiaryOwner, BattleActor_GetHitAnchorBoneId(sBattleAnimTertiaryOwner), (S1_Vec3f *)arg0) == 0) {
        arg0->x = sBattleAnimTertiaryOwner->displayObject.unk_024.x;
        arg0->z = sBattleAnimTertiaryOwner->displayObject.unk_024.z;
    }
    arg0->y = sBattleAnimTertiaryOwner->displayObject.unk_024.y + BattleActor_GetHeightAboveBase(sBattleAnimTertiaryOwner);
    BattleAnim_AddOwnerMoveAnchorOffset(sBattleAnimTertiaryOwner, arg0);
    if (((u16 (*)[8])sActiveSnapshotPtr)[BattleActor_GetSideIndex(sBattleAnimTertiaryOwner)][9] & 4) {
        arg0->z = 0.0f;
        if (arg0->y >= 30.0f) {
            arg0->y = 30.0f;
        }
    }
    if (arg0->y < 0.0f) {
        arg0->y = 0.0f;
    } else if (arg0->y > 200.0f) {
        arg0->y = 200.0f;
    }
}
/* mkdraft:BattleAnim_GetTertiaryOwnerTargetPos end */

extern u8 BattleActor_GetSpecialCueOffsetX(ActivePokemon *, s32);
extern u8 BattleActor_GetSpecialCueOffsetY(ActivePokemon *, s32);
extern u8 BattleActor_GetSpecialCueOffsetZ(ActivePokemon *, s32);
void BattleAnim_AddOwnerEventAnchorOffset(ActivePokemon *arg0, Vec3f *pos) {
    Vec3f offset;
    Vec3f rotated;

    offset.x = (s8)BattleActor_GetSpecialCueOffsetX(arg0, sSecondaryAnimQueuedId);
    offset.y = (s8)BattleActor_GetSpecialCueOffsetY(arg0, sSecondaryAnimQueuedId);
    offset.z = (s8)BattleActor_GetSpecialCueOffsetZ(arg0, sSecondaryAnimQueuedId);
    ParticleMath_RotateVec3fY(&rotated, offset, arg0->displayObject.unk_01E);
    pos->x += rotated.x;
    pos->y += rotated.y;
    pos->z += rotated.z;
}

void BattleAnim_GetCurrentOwnerEventAnchorPos(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    if (GeoRender_FindAnchorPosition((u8 *)sBattleAnimCurrentOwner, BattleActor_GetSpecialCueBoneId(sBattleAnimCurrentOwner, sSecondaryAnimQueuedId), (S1_Vec3f *)arg0) == 0) {
        BattleActor_GetDefaultAnchorPosition(sBattleAnimCurrentOwner, arg0);
    }
    BattleAnim_AddOwnerEventAnchorOffset(sBattleAnimCurrentOwner, arg0);
}


// OwnerLinkedFourStream_Start passes position by value and consumes a particle handle.
//@src/fragments/79/fragment79_3D4060.c
//!bug Retail stub falls through without defining its return value.
u8 *func_84109B88(Vec3f position, u8 kind) {
}

void func_84109B9C(u8 *arg0) {}

void func_84109BA4(u8 *particle, Vec3f position) {
}
