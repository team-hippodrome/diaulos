#include "global.h"
#include "fragment79.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 Math_StepToS32(s32, s32, s32, s32);
void* Vec3s_SetComponents(void*, s16, s16, s16);


extern u8 *sActiveSnapshotPtr;
extern void BattleSnapshot_SetDuration(u16);
extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c
extern s32 Math_NextLcg(void);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *, s32);
extern void BattleCam_SetShakeAmplitude(f32 arg0);

f32 *BattleAnim_Vec3fCopy(f32 *arg0, f32 *arg1) {
    arg0[0] = arg1[0];
    arg0[1] = arg1[1];
    arg0[2] = arg1[2];
    return arg0;
}

s16 *BattleAnim_Vec3sCopy(s16 *arg0, s16 *arg1) {
    arg0[0] = arg1[0];
    arg0[1] = arg1[1];
    arg0[2] = arg1[2];
    return arg0;
}

s32 BattleAnim_StepToS16(s16* arg0, s16 arg1, s16 arg2) {
    s16 temp_v0 = arg1 - *arg0;

    if (arg2 < 0) {
        arg2 *= -1;
    }

    if (temp_v0 > 0) {
        temp_v0 -= arg2;
        if (temp_v0 >= 0) {
            *arg0 = arg1 - temp_v0;
        } else {
            *arg0 = arg1;
        }
    } else {
        temp_v0 += arg2;
        if (temp_v0 <= 0) {
            *arg0 = arg1 - temp_v0;
        } else {
            *arg0 = arg1;
        }
    }

    if (arg1 == *arg0) {
        return 0;
    }

    return 1;
}

void BattleAnim_ApproachF(f32 *arg0, f32 arg1, f32 arg2) {
    *arg0 = *arg0 + (arg1 - *arg0) * arg2;
    if (*arg0 < D_84189C30 && *arg0 > D_84189C38) {
        *arg0 = 0.0f;
    }
}

extern f32 D_80087E50[];
extern f32 D_80088E50[0x1000];
void BattleAnim_Vec3fSetPolarXZ(void *arg0, f32 arg1, s16 arg2) {
    s32 index;

    index = ((u16) arg2) >> 4;
    (*(f32 *)((u8 *)(arg0) + (0))) = D_80088E50[index] * arg1;
    (*(f32 *)((u8 *)(arg0) + (8))) = D_80087E50[index] * arg1;
}

extern f32 D_80087E50[];
extern f32 D_80088E50[0x1000];
void BattleAnim_InitSwayOffset(ActivePokemon *arg0, f32 arg1, s16 arg2) {
    (arg0->launchSpeed) = arg1;
    (arg0->unk_5F0.z) = D_80088E50[(u16) arg2 >> 4] * arg1;
    (arg0->unk_5F0.y) = D_80087E50[(u16) arg2 >> 4] * arg1;
    (arg0->swayDamping) = D_84189C40;
}
// Close to Pokemon Stadium's BattleAnim_UpdateSwayPhysicsToTarget; GS takes the downward
// pull as arg4 instead of a 20.0f constant and steers along rotationY + 0x4000 instead of
// an angle argument.
// The callers in this file declare arg1 (target speed) and arg2 (step) as s32 and pass
// IEEE float bit patterns, so both are read back here as f32.
// Field names follow the Pokemon Stadium twin's BattlePlayerEntity (launchSpeed, swayDamping).
extern f32 Math_StepToF(f32, f32, f32, f32);
extern void Vec3f_AddInPlace(f32 *, f32 *);
void BattleAnim_UpdateSwayPhysics(ActivePokemon *arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4) {
    f32 sp54;
    f32 sp50;
    UNUSED f32 sp4C;
    UNUSED s32 pad;
    Vec3f sp3C;
    UNUSED s32 pad2;
    f32 temp_fa1;
    f32 temp_fa2;
    f32 var_fa0;

    sp54 = arg0->swayDamping;
    sp50 = arg0->launchSpeed;
    arg0->launchSpeed = Math_StepToF(sp50, *(f32 *)&arg1, *(f32 *)&arg2, *(f32 *)&arg2);

    var_fa0 = arg0->launchSpeed;
    if (*(f32 *)&arg1 <= var_fa0) {
        if (&arg0->unk_5F0) {} // FAKE: removing this empty address test gives diff score 1433
        var_fa0 = 0.0f;
    }

    sp3C.z = D_80088E50[(u16)arg3 >> 4] * var_fa0;
    sp3C.y = D_80087E50[(u16)arg3 >> 4] * var_fa0;

    temp_fa1 = -sp54 * ((sp50 * arg0->unk_5F0.z) + sp3C.z);
    temp_fa2 = -arg4 - (sp54 * ((sp50 * arg0->unk_5F0.y) + sp3C.y));

    arg0->unk_5F0.z = arg0->unk_5F0.z + sp3C.z + (temp_fa1 * D_84189C44);
    arg0->unk_5F0.y = arg0->unk_5F0.y + sp3C.y + (temp_fa2 * D_84189C48);
    sp3C.y = arg0->unk_5F0.y;
    arg0->unk_5F0.x = 0.0f;

    BattleAnim_Vec3fSetPolarXZ(&sp3C, arg0->unk_5F0.z, arg0->displayObject.unk_01E.y + 0x4000);
    Vec3f_AddInPlace((f32 *)&arg0->displayObject.unk_024, (f32 *)&sp3C);
}

void BattleAnim_HideActorAfterimages(arg0)
ActivePokemon *arg0;
{ s32 i; s32 mask; i = 0; mask = -2; do { arg0->afterimages[i].displayObject.unk_000.unk_01 &= mask; i++; } while (i != 2); } // PORT: walked a byte pointer from 0x2D9 in N64-size (0x170) steps

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
void BattleAnim_ResetActorAndCameraUp(ActivePokemon *arg0) {
    BattleActor_ResetStagePosition(arg0);
    Vec3f_SetComponentsDuplicate(&sMainCamController->camera->unk_60.up.x, 0.0f, 1.0f, 0.0f);
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->displayObject.unk_030.x, 1.0f, 1.0f, 1.0f);
    (arg0->displayObject.unk_000.unk_02) &= 0xFFFD;
    BattleAnim_HideActorAfterimages(arg0);
    (arg0->displayObject.textureMode) = 0;
    (arg0->unk_61F) = 0xFF;
}

void BattleAnim_ClearActorTransformState(ActivePokemon *arg0)
{
  (arg0->displayObject.unk_000.unk_02) = (u8) (((arg0->displayObject.unk_000.unk_02)) & 0xFFFD);
  (arg0->unk_61F) = 0xFF;
  BattleAnim_HideActorAfterimages(arg0); // PORT: retail calls it with no argument, a0 still holding arg0
}

extern s32 BattleActor_GetSideIndex(ActivePokemon *);
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern void BattleActor_HideAndPauseStatusVfx(ActivePokemon *);
extern void BattleAnim_ShowOwnerStatusEffect(ActivePokemon *, s32);
extern void BattleAnim_HideOwnerStatusEffect(ActivePokemon *, s32);
extern u8 *sActiveSnapshotPtr;
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleAnim_InitActorFromActionFlags(ActivePokemon *arg0) {
    BattleActor_ResetStagePosition(arg0);
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->displayObject.unk_030.x, 1.0f, 1.0f, 1.0f);
    if ((((u16 (*)[8])(sActiveSnapshotPtr + 18))[BattleActor_GetSideIndex(arg0)][0] & 2) != 0 || (arg0->unk_7F4 & 8) != 0) {
        arg0->displayObject.unk_024.y = arg0->unk_650 + 200.0f;
    }
    if ((((u16 (*)[8])(sActiveSnapshotPtr + 18))[BattleActor_GetSideIndex(arg0)][0] & 4) != 0) {
        if (arg0->displayObject.modelId != 50 && arg0->displayObject.modelId != 51) BattleActor_HideAndPauseStatusVfx(arg0);
    }
    arg0->displayObject.textureMode = 0;
    if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0 && arg0->displayObject.modelId != 252) BattleAnim_ShowOwnerStatusEffect(arg0, 2);
    if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] == 32 && arg0->displayObject.modelId != 252) BattleAnim_ShowOwnerStatusEffect(arg0, 1);
    if ((arg0->unk_7F4 & 4) != 0) BattleActor_HideAndPauseStatusVfx(arg0);
    if ((arg0->displayObject.unk_054.unk_02 & 1) != 0 && (arg0->unk_7F4 & 2) == 0 && (arg0->unk_7F4 & 1) == 0) BattleAnim_ResumeActorAnimation(arg0);
    if (((u16 (*)[8])(sActiveSnapshotPtr + 14))[BattleActor_GetSideIndex(arg0)][0] == 0) BattleActor_HideAndPauseStatusVfx(arg0);
    if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0 && (arg0->displayObject.unk_000.unk_01 & 1) == 0) BattleAnim_HideOwnerStatusEffect(arg0, 2);
    if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] == 32 && (arg0->displayObject.unk_000.unk_01 & 1) == 0) BattleAnim_HideOwnerStatusEffect(arg0, 1);
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern u8 *sActiveSnapshotPtr;
void BattleAnim_PrepareBothActorsForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) { // PORT: typed camera / context (were void *)
    f32 f1;
    arg1->unk_7EA = 0;
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.up.x, 0.0f, 1.0f, 0.0f); // PORT: typed (was N64 offset 0xC0)
    BattleActor_ShowModel((u8 *) sSide0BattleActor);
    BattleActor_ShowModel((u8 *) sSide1BattleActor);
    BattleAnim_InitActorFromActionFlags(sSide0BattleActor);
    BattleAnim_InitActorFromActionFlags(sSide1BattleActor);
    if (*(u16 *)((u8 *) sActiveSnapshotPtr + 0x12) & 8) {
        Vec3f_SetComponentsDuplicate((f32 *)&sSide0BattleActor->displayObject.unk_030.x, D_84189C4C, D_84189C4C, D_84189C4C);
    }
    f1 = D_84189C54;
    if (*(u16 *)((u8 *) sActiveSnapshotPtr + 0x22) & 8) {
        Vec3f_SetComponentsDuplicate((f32 *)&sSide1BattleActor->displayObject.unk_030.x, f1, f1, f1);
    }
    BattleCam_SetShakeAmplitude(0.0f);
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
extern void BattleCam_SetShakeAmplitude(f32 arg0);
void BattleAnim_PrepareOpponentForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) { // PORT: typed camera / context (were void *)
    (arg1->unk_7EA) = 0;
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.up.x, 0.0f, 1.0f, 0.0f); // PORT: typed (was N64 offset 0xC0)
    BattleActor_ShowModel((u8 *) sSide0BattleActor);
    BattleActor_ShowModel((u8 *) sSide1BattleActor);
    BattleAnim_InitActorFromActionFlags(BattleActor_GetOpponent(arg1));
    BattleCam_SetShakeAmplitude(0.0f);
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern u8 *sActiveSnapshotPtr;
void BattleAnim_PrepareArenaActorsForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) { // PORT: typed camera / context (were void *)
    f32 f1;
    arg1->unk_7EA = 0;
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.up.x, 0.0f, 1.0f, 0.0f); // PORT: typed (was N64 offset 0xC0)
    BattleActor_ShowModel((u8 *) sSide0BattleActor);
    BattleActor_ShowModel((u8 *) sSide1BattleActor);
    BattleAnim_InitActorFromActionFlags(sSide0BattleActor);
    BattleAnim_InitActorFromActionFlags(sSide1BattleActor);
    if (*(u16 *)((u8 *) sActiveSnapshotPtr + 0x12) & 8) {
        Vec3f_SetComponentsDuplicate((f32 *)&sSide0BattleActor->displayObject.unk_030.x, D_84189C58, D_84189C58, D_84189C58);
    }
    f1 = D_84189C60;
    if (*(u16 *)((u8 *) sActiveSnapshotPtr + 0x22) & 8) {
        Vec3f_SetComponentsDuplicate((f32 *)&sSide1BattleActor->displayObject.unk_030.x, f1, f1, f1);
    }
    BattleCam_SetShakeAmplitude(0.0f);
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleActor_ShowSelfHideOpponent(ActivePokemon *arg0);
void BattleCam_SetShakeAmplitude(f32 arg0);
void BattleAnim_PrepareSoloActorForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    (arg1->unk_7EA) = 0;
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.up.x, 0.0f, 1.0f, 0.0f);
    BattleActor_ShowSelfHideOpponent(arg1);
    BattleAnim_InitActorFromActionFlags(sSide0BattleActor);
    BattleAnim_InitActorFromActionFlags(sSide1BattleActor);
    BattleCam_SetShakeAmplitude(0.0f);
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern void BattleActor_ShowSelfHideOpponent(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
extern void BattleCam_SetShakeAmplitude(f32 arg0);
void BattleAnim_ResetSoloActorForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) { // PORT: typed camera / context (were void *)
    (arg1->unk_7EA) = 0;
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.up.x, 0.0f, 1.0f, 0.0f); // PORT: typed (was N64 offset 0xC0)
    BattleActor_ResetStagePosition(arg1);
    Vec3f_SetComponentsDuplicate((f32 *)&arg1->displayObject.unk_030.x, 1.0f, 1.0f, 1.0f);
    BattleActor_ShowSelfHideOpponent(arg1);
    (arg1->displayObject.textureMode) = 0;
    BattleCam_SetShakeAmplitude(0.0f);
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c
extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern void BattleAnim_InitSwayOffset(ActivePokemon *, f32, s16);
void BattleAnim_PrepareFlyCameraActors(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) { // PORT: typed camera / context (were void *)
    (arg1->unk_7EA) = 0;
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.up.x, 0.0f, 1.0f, 0.0f); // PORT: typed (was N64 offset 0xC0)
    BattleActor_ShowModel((u8 *) sSide0BattleActor);
    BattleActor_ShowModel((u8 *) sSide1BattleActor);
    BattleAnim_InitActorFromActionFlags(sSide0BattleActor);
    BattleAnim_InitActorFromActionFlags(sSide1BattleActor);
    BattleAnim_SetActorCallbackSet(BattleActor_GetOpponent(arg1), 0);
    BattleCam_SetShakeAmplitude(0.0f);
}

extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *);
extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void BattleCam_SetShakeAmplitude(f32 arg0);
void BattleAnim_PrepareDigEmergeCameraActors(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1)
{
  s32 temp_v1;
  (arg1->unk_7EA) = 0;
  BattleActor_ResetStagePosition(sSide0BattleActor);
  BattleActor_ResetStagePosition(sSide1BattleActor);
  BattleActor_ShowModel((u8 *) sSide0BattleActor);
  BattleActor_ShowModel((u8 *) sSide1BattleActor);
  temp_v1 = (s32) arg1;
  BattleAnim_InitActorFromActionFlags(sSide0BattleActor);
  BattleAnim_InitActorFromActionFlags(sSide1BattleActor);
  BattleAnim_SetActorCallbackSet(BattleActor_GetOpponent(arg1), 0); // PORT: was temp_v1, arg1 kept in an s32
  Vec3f_SetComponentsDuplicate((f32 *) ((u8 *)&arg0->unk_60.up), 0.0f, 1.0f, 0.0f);
  temp_v1 = (arg1->displayObject.modelId);
  if ((temp_v1 != 0x32) && (((arg1->displayObject.modelId)) != 0x33))
  {
    (arg1->displayObject.unk_000.unk_01) &= 0xFFFE;
    (arg1->displayObject.unk_024.y) = 30.0f;
    if (arg1)
    {
    }
  }
  BattleCam_SetShakeAmplitude(0.0f);
}

extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
void BattleActor_HideAndPauseStatusVfx(ActivePokemon *arg0);
// PORT: BattleActor_ShowModel is declared by the port (merge)
void BattleCam_SetShakeAmplitude(f32 arg0);
void BattleActor_ShowSelfHideOpponent(ActivePokemon *arg0);
ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
void BattleActor_HideAndPauseStatusVfx(ActivePokemon *arg0);
// PORT: BattleActor_ShowModel is declared by the port (merge)
void BattleCam_SetShakeAmplitude(f32 arg0);
void BattleAnim_HideActorAndShowOpponent(ActivePokemon *arg0) {
    (arg0->unk_7EA) = 0;
    BattleActor_ResetStagePosition(BattleActor_GetOpponent(arg0));
    BattleActor_HideAndPauseStatusVfx((u8 *) arg0);
    BattleActor_ShowModel(BattleActor_GetOpponent(arg0));
    BattleAnim_InitActorFromActionFlags(BattleActor_GetOpponent(arg0));
    BattleCam_SetShakeAmplitude(0.0f);
}

void BattleAnim_ShowActorAfterimages(ActivePokemon *arg0) {
    s32 var_s1;
    u8 *var_s0;
    u8 *var_s2;
    u8 *var_s3;
    u8 *var_s4;
    // PORT: the decomp walked the afterimages with byte pointers stepping by their N64 size (0x170)
    var_s1 = 0;
    do {
        PokemonAfterimage *image = &arg0->afterimages[var_s1];
        image->unk_16C = 0;
        image->displayObject.materialAlpha = 0x80;
        image->displayObject.unk_000.unk_01 |= 1;
        BattleAnim_Vec3fCopy(&image->displayObject.unk_024.x, (f32 *)&arg0->displayObject.unk_024.x);
        BattleAnim_Vec3sCopy(&image->displayObject.unk_01E.x, (s16 *)&arg0->displayObject.unk_01E.x);
        BattleAnim_Vec3fCopy(&image->displayObject.unk_030.x, (f32 *)&arg0->displayObject.unk_030.x);
        var_s1 += 1;
        image->displayObject.unk_01E.y = arg0->displayObject.unk_01E.y;
    } while (var_s1 != 2);
}

/* mkdraft:BattleAnim_UpdateAfterimageTrails begin */
extern Vec3f sAfterimageTrailRatios;
extern Vec3s sAfterimageRotationYStepLag;
extern void ModelAnim_SetFrame(u8 *, s16);
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h

// Places each of the two attached objects on the line from arg0->unk_024 to its own
// unk_024, at a fraction of that distance, and steps its unk_020 rotation toward
// arg0->unk_020 by the caller's step minus that object's reduction.

void BattleAnim_UpdateAfterimageTrails(ActivePokemon *arg0, s16 step) {
    s32 i;
    f32 distance;
    s16 rotationX;
    s16 rotationY;
    UNUSED s32 pad;   // FAKE: unused 4-byte stack home; diff score 25 without it.
    Vec3f ratio = sAfterimageTrailRatios;
    Vec3s reduction = sAfterimageRotationYStepLag;

    for (i = 0; i < 2; i++) {
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, (u8 *)&arg0->afterimages[i].displayObject,
                      arg0->displayObject.unk_040.unk_00);
        ModelAnim_SetFrame((u8 *)&arg0->afterimages[i].displayObject, (s16)(arg0->displayObject.unk_040.unk_08 >> 16));
        Vec3f_CalculateDistanceAngles((u8 *)&arg0->displayObject.unk_024, (u8 *)&arg0->afterimages[i].displayObject.unk_024, &distance, &rotationX,
                      &rotationY);
        Camera_ComputeEyeFromAngles((u8 *)&arg0->displayObject.unk_024, (u8 *)&arg0->afterimages[i].displayObject.unk_024, distance * ((f32 *)&ratio)[i],
                      rotationX, rotationY);
        BattleAnim_StepToS16((s16 *)((u8 *)&arg0->afterimages[i].displayObject.unk_01E.y), arg0->displayObject.unk_01E.y,
                             step - ((s16 *)&reduction)[i]);
    }
}
/* mkdraft:BattleAnim_UpdateAfterimageTrails end */

extern void BattleAnim_InitSwayOffset(ActivePokemon *, f32, s16);
void BattleAnim_InitFlyAscentMotion(ActivePokemon *arg0) {
    Vec3f_SetComponentsDuplicate((u8 *)&arg0->unk_5E4, 0.0f, 0.0f, 0.0f);
    Vec3f_SetComponentsDuplicate((u8 *)&arg0->unk_5F0, 0.0f, 0.0f, 0.0f);
    BattleAnim_InitSwayOffset(arg0, sSwayLaunchSpeedDefault, 0x4000);
}

extern void BattleAnim_UpdateSwayPhysics(ActivePokemon *, s32, s32, s32, f32);
void BattleAnim_UpdateFlyAscentMotion(ActivePokemon *arg0) { f32 d = arg0->displayObject.unk_024.y - arg0->unk_650; if (((arg0->displayObject.unk_024.y - arg0->unk_650)) >= 200.0f) { arg0->displayObject.unk_024.y = arg0->unk_650 + 200.0f; return; } BattleAnim_UpdateSwayPhysics(arg0, 0x3FB9999A, 0x3C75C28F, 0x4000, 18.0f); ; if (((arg0->displayObject.unk_024.y - arg0->unk_650)) >= 200.0f) { arg0->displayObject.unk_024.y = arg0->unk_650 + 200.0f; } }

s32 BattleAnim_StepRotationYAndCheckTarget(ActivePokemon *arg0, s16 arg1, s16 arg2) {
    if (arg0 != sSide0BattleActor) {
        arg2 = -arg2;
    }
    arg0->unk_604 -= arg1;
    if (arg1 > 0) {
        if ((arg0->unk_604 <= arg2) && (arg0->unk_604 > arg2 - arg1)) {
            return 1;
        }
    } else {
        if ((arg0->unk_604 >= arg2) && (arg0->unk_604 < arg2 - arg1)) {
            return 1;
        }
    }
    return 0;
}

void BattleAnim_InitSubmissionSpin(ActivePokemon *arg0) {
    (arg0->unk_5FE) = 0;
    (arg0->unk_5FC) = 0;
    (arg0->unk_623) = 0;
    (arg0->unk_624) = 0;
    (arg0->unk_604) = (s16) (arg0->displayObject.unk_01E.y);
    BattleAnim_InitSwayOffset(arg0, sSwayLaunchSpeedDefault, 0x4000);
}

extern s32 BattleActor_GetSideSign(ActivePokemon *);
extern s32 BattleAnim_StepRotationYAndCheckTarget(ActivePokemon *arg0, s16 arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_38FB60.c
void BattleAnim_UpdateStagedTurn(ActivePokemon *arg0) {
    f32 remaining;
    f32 fraction;
    s16 step;
    if (arg0->unk_623 < 3) {
        arg0->unk_5FE = Math_StepToS32(arg0->unk_5FE, 13104, 364, 364);
        if (BattleAnim_StepRotationYAndCheckTarget(arg0, arg0->unk_5FE, (s16)(BattleActor_GetSideSign(arg0) * 16384)) != 0) {
            arg0->unk_623 += 1;
        }
    }
    if (arg0->unk_623 >= 3 && arg0->unk_624 == 0) {
        remaining = 16384 - arg0->unk_604;
        fraction = (131072.0 - remaining) / 131072.0;
        if (fraction >= 1.0f) fraction -= 1.0f;
        step = (s16)(arg0->unk_5FE * fraction * D_84189C68);
        if (step < 3640) step = 3640;
        arg0->unk_624 = BattleAnim_StepRotationYAndCheckTarget(arg0, step, (s16)(BattleActor_GetSideSign(arg0) * 16384));
        if (arg0->unk_624 != 0) {
            if (arg0 == sSide0BattleActor) arg0->unk_604 = 16384;
            else arg0->unk_604 = -16384;
        }
    }
    arg0->displayObject.unk_01E.y = arg0->unk_604;
}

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

void BattleAnim_InitRapidSpinMotion(ActivePokemon *arg0) {
    f32 *temp_a0;

    arg0->unk_5FE = 0;
    arg0->unk_5FC = 0;
    arg0->unk_623 = 0;
    arg0->unk_624 = 0;
    arg0->unk_604 = (s16) arg0->displayObject.unk_01E.y;
    temp_a0 = (u8 *)&arg0->unk_5E4;
    arg0->unk_60C = (f32) (arg0->displayObject.unk_030.y * D_84189C70); // PORT: typed (was temp_a0 + 0x28)
    Vec3f_SetComponentsDuplicate(temp_a0, 0.0f, 0.0f, 0.0f);
    Vec3f_SetComponentsDuplicate((u8 *)&arg0->unk_5F0, 0.0f, 0.0f, 0.0f);
    BattleAnim_InitSwayOffset(arg0, 1.0f, 0x4000);
}
/* mkdraft:BattleAnim_UpdateRapidSpinMotion begin */
extern s32 BattleActor_GetSideSign(ActivePokemon *);
extern s32 BattleAnim_StepRotationYAndCheckTarget(ActivePokemon *arg0, s16 arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_38FB60.c
extern void BattleAnim_UpdateSwayPhysics(ActivePokemon *, s32, s32, s32, f32);
extern void BattleAnim_ApproachF(f32 *, f32, f32);

void BattleAnim_UpdateRapidSpinMotion(ActivePokemon *arg0) {
    f32 remaining;
    f32 fraction;
    s16 step;
    if (arg0->unk_623 >= 4) {
        BattleAnim_UpdateSwayPhysics(arg0, 0x3F9EB852, 0x3C1374BC, 0x4000, 18.0f);
        if (arg0->unk_650 > arg0->displayObject.unk_024.y) {
            arg0->displayObject.unk_024.y = arg0->unk_650;
        }
    }
    if (arg0->unk_623 < 13) {
        if (arg0->unk_623 >= 4) {
            BattleAnim_ApproachF((f32 *)&arg0->displayObject.unk_030.y, arg0->unk_60C, 0.2f);
        }
        arg0->unk_5FE = Math_StepToS32(arg0->unk_5FE, 0x3A4C, 0x2D8, 0x2D8);
        if (BattleAnim_StepRotationYAndCheckTarget(arg0, -(s16)arg0->unk_5FE, (s16)(BattleActor_GetSideSign(arg0) << 14)) != 0) {
            arg0->unk_623 += 1;
        }
    }
    if (arg0->unk_623 >= 13 && arg0->unk_624 == 0) {
        BattleAnim_ApproachF((f32 *)&arg0->displayObject.unk_030.y, arg0->unk_60C / D_84189C74, 0.2f);
        remaining = 16384 - arg0->unk_604;
        fraction = (131072.0 - remaining) / 131072.0;
        if (fraction >= 1.0f) {
            fraction -= 1.0f;
        }
        step = (s16)(arg0->unk_5FE * fraction * D_84189C78);
        if (step < 0x1554) {
            step = 0x1554;
        }
        arg0->unk_624 = BattleAnim_StepRotationYAndCheckTarget(arg0, -step, (s16)(BattleActor_GetSideSign(arg0) << 14));
        if (arg0->unk_624 != 0) {
            if (arg0 == sSide0BattleActor) {
                arg0->unk_604 = 0x4000;
            } else {
                arg0->unk_604 = -0x4000;
            }
            arg0->displayObject.unk_030.y = arg0->unk_60C / D_84189C80;
        }
    }
    arg0->displayObject.unk_01E.y = arg0->unk_604;
}
/* mkdraft:BattleAnim_UpdateRapidSpinMotion end */

void BattleAnim_InitFaceAwayTurn(ActivePokemon *arg0) {
    arg0->unk_5FE = 0;
    arg0->unk_5FC = 0;
    arg0->unk_623 = 0;
    arg0->unk_624 = 0;
    arg0->unk_604 = arg0->displayObject.unk_01E.y;
}

s32 BattleAnim_StepRotationYAndCheckTarget(ActivePokemon *arg0, s16 arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_38FB60.c
void BattleAnim_UpdateFaceAwayTurn(ActivePokemon *arg0) {
    extern s32 BattleActor_GetSideSign(ActivePokemon *);
    if ((arg0->unk_623) == 0) {
        (arg0->unk_5FE) = Math_StepToS32((s32) (arg0->unk_5FE), 0x2C14, 0xB6, 0xB6);
        if (BattleAnim_StepRotationYAndCheckTarget(arg0, (arg0->unk_5FE), (s16) (BattleActor_GetSideSign(arg0) * -0x4000)) != 0) {
            (arg0->unk_623) = (s8) ((arg0->unk_623) + 1);
        }
    }
    if ((arg0->unk_623) == 1) {
        (arg0->unk_604) = (s16) (BattleActor_GetSideSign(arg0) * -0x4000);
    }
    (arg0->displayObject.unk_01E.y) = (s16) (arg0->unk_604);
}

void BattleAnim_InitDigSpinMotion(ActivePokemon *arg0) {
    arg0->unk_5FE = 0;
    arg0->unk_5FC = 0;
    arg0->unk_623 = 0;
    arg0->unk_624 = 0;
    arg0->unk_604 = arg0->displayObject.unk_01E.y;
}

extern s32 BattleAnim_StepRotationYAndCheckTarget(ActivePokemon *arg0, s16 arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_38FB60.c
void BattleAnim_UpdateDigSpinMotion(ActivePokemon *arg0) {
    extern s32 BattleActor_GetSideSign(ActivePokemon *);
    extern f32 BattleActor_GetModelHeight(ActivePokemon *);
    if (arg0->unk_623 < 3) {
        arg0->unk_5FE = Math_StepToS32(arg0->unk_5FE, 0x3FFC, 0x16C, 0x16C);
        if (BattleAnim_StepRotationYAndCheckTarget(arg0, arg0->unk_5FE, (s16)(BattleActor_GetSideSign(arg0) << 14)) != 0) {
            arg0->unk_623 = arg0->unk_623 + 1;
        }
    }
    if (arg0->unk_623 >= 3) {
        BattleAnim_StepRotationYAndCheckTarget(arg0, arg0->unk_5FE, (s16)(BattleActor_GetSideSign(arg0) << 14));
        arg0->displayObject.unk_024.y = (f32)Math_StepToS32((s32)arg0->displayObject.unk_024.y, (s32)((f64)(-BattleActor_GetModelHeight(arg0)) * 3.5), 5, 5);
    }
    arg0->displayObject.unk_01E.y = arg0->unk_604;
}

void BattleAnim_InitAgilityOscillation(ActivePokemon *arg0) {
    arg0->unk_5FE = 0;
    arg0->unk_5FC = 0;
    arg0->unk_623 = 0;
    arg0->unk_624 = 0;
    arg0->unk_60C = 0.0f;
    BattleAnim_ShowActorAfterimages(arg0);
}

extern Vec3f sAgilityOffsetInit;
extern Vec3f sParalysisShiverOffsetInit;
extern f32 D_80087E50[];
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern void BattleAnim_UpdateAfterimageTrails(ActivePokemon *arg0, s16 step); // PORT: as defined in src/fragments/battle_engine/fragment79_38FB60.c
extern void BattleAnim_Vec3fSetPolarXZ(void *arg0, f32 arg1, s16 arg2);
extern void BattleAnim_ApproachF(f32 *arg0, f32 arg1, f32 arg2);
void BattleAnim_UpdateWideOscillation(ActivePokemon *arg0) {
    f32 distance;
    Vec3f offset = sAgilityOffsetInit;
    switch (arg0->unk_624) {
    case 0:
        BattleAnim_ApproachF((f32 *)&arg0->unk_60C, 50.0f, 0.1f);
        arg0->unk_5FE += 3640;
        distance = arg0->unk_60C * D_80087E50[(u16)arg0->unk_5FE >> 4];
        BattleAnim_Vec3fSetPolarXZ((f32 *)&offset, distance, arg0->displayObject.unk_01E.y);
        BattleActor_ResetStagePosition(arg0);
        Vec3f_AddInPlace((f32 *)&arg0->displayObject.unk_024.x, (f32 *)&offset);
        if (arg0->unk_60C > 49.0f) arg0->unk_624 = 1;
        BattleAnim_UpdateAfterimageTrails(arg0, 0);
        break;
    case 1:
        BattleAnim_ApproachF((f32 *)&arg0->unk_60C, 0.0f, 0.1f);
        arg0->unk_5FE += 3640;
        distance = arg0->unk_60C * D_80087E50[(u16)arg0->unk_5FE >> 4];
        BattleAnim_Vec3fSetPolarXZ((f32 *)&offset, distance, arg0->displayObject.unk_01E.y);
        BattleActor_ResetStagePosition(arg0);
        Vec3f_AddInPlace((f32 *)&arg0->displayObject.unk_024.x, (f32 *)&offset);
        if (arg0->unk_60C <= 0.5f) BattleActor_ResetStagePosition(arg0);
        BattleAnim_UpdateAfterimageTrails(arg0, 0);
        break;
    }

}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern f32 D_80087E50[];
extern f32 D_80088E50[0x1000];
void BattleAnim_InitSeismicTossFlip(ActivePokemon *arg0) {
    Vec3f_SetComponentsDuplicate(&sMainCamController->camera->unk_60.up.x, 0.0f, 1.0f, 0.0f);
    (arg0->unk_5FE) = 0;
    (arg0->unk_600) = 0;
    (arg0->unk_5FC) = 0;
    (arg0->unk_623) = 0;
    (arg0->unk_60C) = 0.0f;
}

/* mkdraft:BattleAnim_UpdateSeismicTossFlip begin */
extern f32 D_80087E50[];
extern f32 D_80088E50[];
extern f32 sqrtf(f32);
#define COSS(x) D_80088E50[(u16)(x) >> 4]
#define SINS(x) D_80087E50[(u16)(x) >> 4]

// Rotates the camera up axis at 0xC0 by the facing angle at 0x600 about the axis
// perpendicular to the eye(0xA8)->look-at(0xB4) view direction (BattleAnim_GetCameraLookAngles takes the
// view yaw from the same 0xB4 - 0xA8 difference).

void BattleAnim_UpdateSeismicTossFlip(ActivePokemon *arg0) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 dirX;
    f32 dirY;
    f32 dirZ;
    f32 oneMinusCos;

    BattleAnim_StepToS16((s16 *)&arg0->unk_5FC, 0x5B0, 0x3C);
    BattleAnim_StepToS16((s16 *)&arg0->unk_600, -0x8000, arg0->unk_5FC);

    dx = sMainCamController->camera->unk_60.at.x - sMainCamController->camera->unk_60.eye.x;
    dy = sMainCamController->camera->unk_60.at.y - sMainCamController->camera->unk_60.eye.y;
    dz = sMainCamController->camera->unk_60.at.z - sMainCamController->camera->unk_60.eye.z;

    distance = sqrtf(dx * dx + dy * dy + dz * dz);

    dirX = dx / distance;
    dirY = dy / distance;
    dirZ = dz / distance;

    oneMinusCos = 1.0 - COSS(arg0->unk_600);

    sMainCamController->camera->unk_60.up.x = (oneMinusCos * dirX * dirY) - (SINS(arg0->unk_600) * dirZ);
    sMainCamController->camera->unk_60.up.y = COSS(arg0->unk_600) + ((oneMinusCos * dirY) * dirY);
    sMainCamController->camera->unk_60.up.z = (SINS(arg0->unk_600) * dirX) + ((oneMinusCos * dirY) * dirZ);
    if (arg0->displayObject.unk_024.y < 0.0f) {
        arg0->displayObject.unk_024.y = 0.0f;
    }
}
/* mkdraft:BattleAnim_UpdateSeismicTossFlip end */

extern ActorOscillationStep sDoubleTeamInitPhases;
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void ModelAnim_SetFrame(u8 *, s16);

void BattleAnim_InitDoubleTeamClones(ActivePokemon *arg0) {
    s32 i;
    ActorOscillationStep angles = sDoubleTeamInitPhases;
    for (i = 0; i < 2; i++) {
        PokemonAfterimage *node = &arg0->afterimages[i]; // PORT: was a byte pointer, arg0 + i * 0x170
        node->unk_16C = 0;
        node->unk_16A = ((s16 *)(&angles))[i];
        node->displayObject.materialAlpha = 0;
        node->displayObject.unk_000.unk_01 |= 1;
        BattleAnim_Vec3fCopy((f32 *)((u8 *)&arg0->afterimages[i].displayObject.unk_024), (f32 *)&arg0->displayObject.unk_024.x);
        BattleAnim_Vec3sCopy((s16 *)((u8 *)&arg0->afterimages[i].displayObject.unk_01E), (s16 *)&arg0->displayObject.unk_01E.x);
        Vec3f_SetComponentsDuplicate((f32 *)((u8 *)&arg0->afterimages[i].displayObject.unk_030), 1.0f, 1.0f, 1.0f);
        ModelAnim_SetFrame((u8 *)((u8 *)&arg0->afterimages[i].displayObject), (s16)((arg0->displayObject.unk_040.unk_08) >> 16));
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, (u8 *)&arg0->afterimages[i].displayObject, /* PORT: was cast to s32 */ arg0->displayObject.unk_040.unk_00);
    }
}

void BattleAnim_UpdateDoubleTeamClones(ActivePokemon *arg0) {
    typedef struct {
        f32 v[4];
    } BA_Vec4_L;

    s32 i;
    f32 tmp;
    Vec3f sp5C;
    f32 sp4C[4];

    *(Vec3f *)&sp5C = *(Vec3f *)sDoubleTeamOffsetInit;
    *(BA_Vec4_L *)sp4C = *(BA_Vec4_L *)sDoubleTeamCloneSigns;
    for (i = 0; i < 2; i++) {
        arg0->afterimages[i].displayObject.materialAlpha = Math_StepToS32(arg0->afterimages[i].displayObject.materialAlpha, 0x80, 0xF, 0xF);
        arg0->afterimages[i].unk_16C = Math_StepToS32(arg0->afterimages[i].unk_16C, 0x222, 0x64, 0x64);
        arg0->afterimages[i].unk_16A += arg0->afterimages[i].unk_16C;
        tmp = (D_80087E50[(u16)arg0->afterimages[i].unk_16A >> 4] * arg0->unk_64C / 4) * sp4C[i];
        BattleAnim_Vec3fSetPolarXZ(&sp5C, tmp, arg0->displayObject.unk_01E.y);
        arg0->afterimages[i].displayObject.unk_024.x = arg0->displayObject.unk_024.x + sp5C.x;
        arg0->afterimages[i].displayObject.unk_024.y = arg0->displayObject.unk_024.y + sp5C.y;
        arg0->afterimages[i].displayObject.unk_024.z = arg0->displayObject.unk_024.z + sp5C.z;
        ModelAnim_SetFrame((u8 *)&arg0->afterimages[i].displayObject, arg0->displayObject.unk_040.unk_08 >> 0x10);
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, (u8 *)&arg0->afterimages[i].displayObject, arg0->displayObject.unk_040.unk_00);
    }

    if (arg0->afterimages[0].unk_16A >= 0 && arg0->afterimages[0].unk_16A < 0x4000) {
        arg0->displayObject.materialAlpha = ((D_80088E50[(u16)arg0->afterimages[0].unk_16A >> 4] * D_84189C84 + 1.0f) * 255.0f);
    } else if (arg0->afterimages[0].unk_16A >= 0x4000 && arg0->afterimages[0].unk_16A < 0x8000) {
        arg0->displayObject.materialAlpha = ((D_80088E50[(u16)(arg0->afterimages[0].unk_16A + 0x8000) >> 4] * D_84189C88 + 1.0f) * 255.0f);
    } else if (arg0->afterimages[0].unk_16A >= -0x8000 && arg0->afterimages[0].unk_16A < -0x4000) {
        arg0->displayObject.materialAlpha = ((D_80087E50[(u16)arg0->afterimages[0].unk_16A >> 4] * D_84189C8C + 1.0f) * 255.0f);
    } else if (arg0->afterimages[0].unk_16A >= -0x4000 && arg0->afterimages[0].unk_16A < 0) {
        arg0->displayObject.materialAlpha = ((D_80087E50[(u16)arg0->afterimages[0].unk_16A >> 4] * D_84189C90 + 1.0f) * 255.0f);
    }
    if (arg0->displayObject.materialAlpha < 0x81) {
        arg0->displayObject.materialAlpha = 0x80;
    }
}
// Three-angle rotation table copied from the fragment data blob; the retail
// function copies all six bytes to a stack local before the record loop.
extern AfterimageRotation sFaintAttackInitPhases;
extern void ModelAnim_SetFrame(u8 *arg0, s16 value);

void BattleAnim_InitFaintAttackClones(ActivePokemon *arg0) {
    s32 i;
    AfterimageRotation rotations = sFaintAttackInitPhases;
    for (i = 0; i < 2; i++) {
        arg0->afterimages[i].unk_16C = 0;
        arg0->afterimages[i].unk_16A = rotations.v[i];
        arg0->afterimages[i].displayObject.materialAlpha = 0;
        arg0->afterimages[i].displayObject.unk_000.unk_01 |= 1;
        BattleAnim_Vec3fCopy((f32 *)((u8 *)&arg0->afterimages[i].displayObject.unk_024), (f32 *)&arg0->displayObject.unk_024.x);
        BattleAnim_Vec3sCopy((s16 *)((u8 *)&arg0->afterimages[i].displayObject.unk_01E), (s16 *)&arg0->displayObject.unk_01E.x);
        Vec3f_SetComponentsDuplicate((f32 *)((u8 *)&arg0->afterimages[i].displayObject.unk_030), 1.0f, 1.0f, 1.0f);
        ModelAnim_SetFrame((f32 *)((u8 *)&arg0->afterimages[i].displayObject), arg0->displayObject.unk_040.unk_08 >> 16);
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, (f32 *)((u8 *)&arg0->afterimages[i].displayObject), arg0->displayObject.unk_040.unk_00);
    }
}

extern f32 D_80087E50[];
extern f32 D_80088E50[];
extern void BattleAnim_Vec3fSetPolarXZ(void *, f32, s16);
extern void ModelAnim_SetFrame(u8 *, s16);

void BattleAnim_UpdateFaintAttackClones(ActivePokemon *arg0) {
    s32 i;
    f32 tmp;
    Vec3f sp64;
    f32 sp54[4];
    s16 angle;
    s16 fangle;

    *(Vec3f *)&sp64 = *(Vec3f *)sFaintAttackOffsetInit;
    *(BA_Vec4 *)sp54 = *(BA_Vec4 *)sFaintAttackCloneSigns;
    for (i = 0; i < 2; i++) {
        arg0->afterimages[i].displayObject.materialAlpha = Math_StepToS32(arg0->afterimages[i].displayObject.materialAlpha, 0x80, 0xF, 0xF);
        arg0->afterimages[i].unk_16C = Math_StepToS32(arg0->afterimages[i].unk_16C, 0x222, 0x64, 0x64);
        arg0->afterimages[i].unk_16A = arg0->afterimages[i].unk_16C + arg0->afterimages[i].unk_16A;
        angle = arg0->afterimages[i].unk_16A;
        if (angle >= 0x4000) {
            arg0->afterimages[i].unk_16A = 0x3F46;
            angle = arg0->afterimages[i].unk_16A;
        }
        tmp = (D_80087E50[(u16)angle >> 4] * arg0->unk_64C / 4) * sp54[i];
        BattleAnim_Vec3fSetPolarXZ(&sp64, tmp, arg0->displayObject.unk_01E.y);
        arg0->afterimages[i].displayObject.unk_024.x = arg0->displayObject.unk_024.x + sp64.x;
        arg0->afterimages[i].displayObject.unk_024.y = arg0->displayObject.unk_024.y + sp64.y;
        arg0->afterimages[i].displayObject.unk_024.z = arg0->displayObject.unk_024.z + sp64.z;
        ModelAnim_SetFrame((u8 *)&arg0->afterimages[i].displayObject, arg0->displayObject.unk_040.unk_08 >> 0x10);
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, (u8 *)&arg0->afterimages[i].displayObject, arg0->displayObject.unk_040.unk_00);
    }

    fangle = arg0->afterimages[0].unk_16A;
    if (fangle >= 0 && fangle < 0x4000) {
        arg0->displayObject.materialAlpha = ((D_80088E50[(u16)fangle >> 4] * D_84189C94 + 1.0f) * 255.0f);
    } else if (fangle >= 0x4000 && fangle < 0x8000) {
        arg0->displayObject.materialAlpha = ((D_80088E50[(u16)(fangle + 0x8000) >> 4] * D_84189C98 + 1.0f) * 255.0f);
    } else if (fangle >= -0x8000 && fangle < -0x4000) {
        arg0->displayObject.materialAlpha = ((D_80087E50[(u16)fangle >> 4] * D_84189C9C + 1.0f) * 255.0f);
    } else if (fangle >= -0x4000 && fangle < 0) {
        arg0->displayObject.materialAlpha = ((D_80087E50[(u16)fangle >> 4] * D_84189CA0 + 1.0f) * 255.0f);
    }
    if (arg0->displayObject.materialAlpha < 0x81) {
        arg0->displayObject.materialAlpha = 0x80;
    }
}

void func_84122990(ActivePokemon *arg0) {}

extern f32 Math_StepToF(f32, f32, f32, f32);
void BattleAnim_UpdateMinimizeShrink(ActivePokemon *arg0) {
    f32 rate;
    f32 result;
    if (D_84189CA8 == arg0->displayObject.unk_030.y) {
        return;
    }
    rate = D_84189CB0;
    result = Math_StepToF(arg0->displayObject.unk_030.x, D_84189CB4, rate, rate);
    arg0->displayObject.unk_030.x = result;
    arg0->displayObject.unk_030.y = result;
    arg0->displayObject.unk_030.z = result;
}

void BattleAnim_InitSurfTerrainRide(ActivePokemon *arg0) {
    arg0->unk_623 = 0;
}

extern f32 BattleAnim_SampleTerrainHeightAndSlope(f32, f32, f32 *);
void BattleAnim_UpdateTerrainPose(ActivePokemon *arg0) {
    f32 slope;
    arg0->displayObject.unk_024.y = arg0->unk_650 + BattleAnim_SampleTerrainHeightAndSlope(arg0->displayObject.unk_024.x, arg0->displayObject.unk_024.z, &slope);
    arg0->displayObject.unk_01E.x = (s16)slope * 182;
}

void BattleAnim_InitMeditateStretch(ActivePokemon *arg0) {
    (arg0->unk_5FC) = 0x16C; (arg0->unk_5FE) = 0; (arg0->unk_600) = 0;
    (arg0->unk_60C) = D_84189CB8;
    (arg0->unk_5F0.x) = arg0->displayObject.unk_030.x;
    (arg0->unk_5E4.x) = arg0->displayObject.unk_030.x;
    (arg0->unk_5F0.y) = arg0->displayObject.unk_030.y;
    (arg0->unk_5F0.z) = arg0->displayObject.unk_030.z;
    (arg0->unk_624) = 0;
}

/* mkdraft:BattleAnim_UpdateMeditateStretch begin */
extern f32 D_80087E50[];

void BattleAnim_UpdateMeditateStretch(ActivePokemon *arg0) {
    f32 distance;
    f32 base;
    f32 limit;
    switch (arg0->unk_624) {
    case 0:
        if ((arg0->unk_5FC >= 0) && (arg0->unk_5FC < 0x8001)) {
            arg0->unk_5FC += 0x2D;
        }
        arg0->unk_600 = D_80087E50[(u16)(arg0->unk_5FC) >> 4] * 182.0f * 15.0f;
        if ((arg0->unk_5FE >= 0) && (arg0->unk_5FE < 0x4001)) {
            arg0->unk_5FE += arg0->unk_600;
        }
        base = arg0->unk_5E4.x;
        arg0->displayObject.unk_030.x = base - (arg0->unk_60C * D_80087E50[(u16)(arg0->unk_5FE) >> 4]);
        arg0->displayObject.unk_030.y = (arg0->unk_60C * D_80087E50[(u16)(arg0->unk_5FE) >> 4]) + base;
        arg0->displayObject.unk_030.z = base - (arg0->unk_60C * D_80087E50[(u16)(arg0->unk_5FE) >> 4]);
        // FAKE: the repeated half-open test reproduces the target's two `slti v1,0x4000`
        // guards; a single such test scores 320, `>= 0x4000 && < 0x8000` scores 500.
        if ((arg0->unk_5FE >= 0x4000) && (arg0->unk_5FE >= 0x4000)) {
            arg0->unk_600 = 0x1554;
            arg0->unk_624 = 1;
        }
        return;
    case 1:
        // FAKE: one read of D_84189CBC into a local makes IDO fold %lo into the load
        // (`lui at,%hi` + `lwc1 %lo(at)`) and reuse the value in both comparisons;
        // reading the global in both comparisons scores 1255.
        limit = D_84189CBC;
        arg0->unk_5FE += arg0->unk_600;
        distance = arg0->unk_60C * D_80087E50[(u16)(arg0->unk_5FE) >> 4];
        if (distance <= limit) {
            arg0->unk_600 += 0x444;
            arg0->unk_60C *= D_84189CC0;
        }
        base = arg0->unk_5E4.x;
        arg0->displayObject.unk_030.x = base - (arg0->unk_60C * D_80087E50[(u16)(arg0->unk_5FE) >> 4]);
        arg0->displayObject.unk_030.y = (arg0->unk_60C * D_80087E50[(u16)(arg0->unk_5FE) >> 4]) + base;
        arg0->displayObject.unk_030.z = base - (arg0->unk_60C * D_80087E50[(u16)(arg0->unk_5FE) >> 4]);
        if (arg0->unk_60C <= limit) {
            arg0->displayObject.unk_030.x = base;
            arg0->displayObject.unk_030.y = base;
            arg0->displayObject.unk_030.z = base;
        }
        break;
    }
}
/* mkdraft:BattleAnim_UpdateMeditateStretch end */

void BattleAnim_InitBellyDrumBounce(ActivePokemon *arg0) {
    f32 temp_fv0;

    (arg0->unk_5FE) = 0;
    (arg0->unk_600) = 0xAAA;
    temp_fv0 = (arg0->displayObject.unk_030.x);
    (arg0->unk_60C) = (f32) D_84189CC4;
    (arg0->unk_5F0.x) = temp_fv0;
    (arg0->unk_5E4.x) = temp_fv0;
    (arg0->unk_5F0.y) = (f32) (arg0->displayObject.unk_030.y);
    (arg0->unk_5F0.z) = (f32) (arg0->displayObject.unk_030.z);
}

extern f32 D_80087E50[];
void BattleAnim_UpdateBellyDrumBounce(ActivePokemon *arg0)
{
  f32 *sample;
  f32 base;
  f32 amplitude;
  s16 velocity;
  velocity = (arg0->unk_600);
  do { (arg0->unk_5FE) += velocity; (arg0->unk_600) = velocity + 0x4FA; sample = &D_80087E50[((u16) ((arg0->unk_5FE))) >> 4]; (arg0->unk_60C) *= D_84189CC8; amplitude = (arg0->unk_60C); base = (arg0->unk_5E4.x); (arg0->displayObject.unk_030.x) = base - ((*sample) * amplitude); (arg0->displayObject.unk_030.y) = ((*sample) * amplitude) + base; } while (0);
  (arg0->displayObject.unk_030.z) = base - ((*sample) * amplitude);
  if (amplitude <= D_84189CCC)
  {
    (arg0->displayObject.unk_030.x) = base;
    (arg0->displayObject.unk_030.y) = base;
    (arg0->displayObject.unk_030.z) = base;
  }
}

void BattleAnim_InitWaterfallClimb(ActivePokemon *arg0) {
    Vec3f_SetComponentsDuplicate((u8 *)&arg0->unk_5E4, 0.0f, 0.0f, 0.0f);
    Vec3f_SetComponentsDuplicate((u8 *)&arg0->unk_5F0, 0.0f, 0.0f, 0.0f);
    BattleAnim_InitSwayOffset(arg0, sSwayLaunchSpeedDefault, 0x4000);
}

extern void BattleAnim_UpdateSwayPhysics(ActivePokemon *, s32, s32, s32, f32);
void BattleAnim_UpdateWaterfallClimb(ActivePokemon *arg0) {
    if (arg0->displayObject.unk_024.y - arg0->unk_650 >= 90.0f) {
        arg0->displayObject.unk_024.y = arg0->unk_650 + 90.0f;
        return;
    }
    BattleAnim_UpdateSwayPhysics(arg0, 0x40000000, 0x3B03126F, 0x4000, 18.0f);
    if (arg0->displayObject.unk_024.y - arg0->unk_650 >= 90.0f) {
        arg0->displayObject.unk_024.y = arg0->unk_650 + 90.0f;
    }
}

typedef Vec3f S1_Vec3f;
void GalleryCamera_RotateVecByMatrix(S1_Vec3f* arg0, MtxF* arg1) {
    f32 x = (arg1->mf[0][0] * arg0->x) + (arg1->mf[0][1] * arg0->y) + (arg1->mf[0][2] * arg0->z);
    f32 y = (arg1->mf[1][0] * arg0->x) + (arg1->mf[1][1] * arg0->y) + (arg1->mf[1][2] * arg0->z);
    f32 z = (arg1->mf[2][0] * arg0->x) + (arg1->mf[2][1] * arg0->y) + (arg1->mf[2][2] * arg0->z);

    arg0->x = x;
    arg0->y = y;
    arg0->z = z;
}

extern S1_Vec3f sSignedMotionTransInit;
extern S1_Vec3f sBlowAwayTransInit;
extern Vec3s sSignedMotionRotationInit;
extern Vec3s sBlowAwayRotationInit;
extern void MtxF_SetRotationTranslationF(void *, void *, void *);
extern s32 BattleActor_GetSideSign(ActivePokemon *);
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleAnim_InitSignedRotatedMotion(ActivePokemon *arg0) {
    MtxF matrix;
    S1_Vec3f translation = sSignedMotionTransInit;
    Vec3s rotation = sSignedMotionRotationInit;
    S1_Vec3f position;
    sMotionPreVelDamping = D_84189CD0;
    sMotionLaunchImpulse = 29.5f;
    sMotionPostVelDrag = D_84189CD4;
    sMotionTimeScaleFactor = 0.75f;
    rotation.y = arg0->displayObject.unk_01E.y;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = (f32)BattleActor_GetSideSign(arg0) * sMotionLaunchImpulse;
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5E4.x, 0.0f, 0.0f, 0.0f);
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5F0.x, 0.0f, 0.0f, 0.0f);
    MtxF_SetRotationTranslationF(&matrix, &translation, &rotation);
    GalleryCamera_RotateVecByMatrix(&position, &matrix);
    arg0->unk_5E4.x = -position.x;
    arg0->unk_5E4.y = -position.y;
    arg0->unk_5E4.z = -position.z;
}

void BattleAnim_UpdateSignedRotatedMotion(ActivePokemon *arg0) {
    arg0->unk_5F0.x *= sMotionPreVelDamping;
    arg0->unk_5F0.z *= sMotionPreVelDamping;
    arg0->unk_5E4.x *= sMotionTimeScaleFactor;
    arg0->unk_5E4.y *= sMotionTimeScaleFactor;
    arg0->unk_5E4.z *= sMotionTimeScaleFactor;
    arg0->unk_5F0.x += arg0->unk_5E4.x;
    arg0->unk_5F0.y += arg0->unk_5E4.y;
    arg0->unk_5F0.z += arg0->unk_5E4.z;
    arg0->unk_5F0.x *= sMotionPostVelDrag;
    arg0->unk_5F0.y *= sMotionPostVelDrag;
    arg0->unk_5F0.z *= sMotionPostVelDrag;
    arg0->unk_5F0.x *= sMotionTimeScaleFactor;
    arg0->unk_5F0.y *= sMotionTimeScaleFactor;
    arg0->unk_5F0.z *= sMotionTimeScaleFactor;
    arg0->displayObject.unk_024.x += arg0->unk_5F0.x;
    arg0->displayObject.unk_024.z += arg0->unk_5F0.z;
}

void BattleAnim_InitRotatedMotion(ActivePokemon *arg0) {
    MtxF matrix;
    S1_Vec3f translation = sBlowAwayTransInit;
    Vec3s rotation = sBlowAwayRotationInit;
    S1_Vec3f position;
    sMotionPreVelDamping = 0.5f;
    sMotionLaunchImpulse = 50.0f;
    sMotionPostVelDrag = D_84189CD8;
    sMotionTimeScaleFactor = D_84189CDC;
    rotation.y = arg0->displayObject.unk_01E.y;
    position.z = -sMotionLaunchImpulse;
    position.x = 0.0f;
    position.y = 0.0f;
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5E4.x, 0.0f, 0.0f, 0.0f);
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5F0.x, 0.0f, 0.0f, 0.0f);
    MtxF_SetRotationTranslationF(&matrix, &translation, &rotation);
    GalleryCamera_RotateVecByMatrix(&position, &matrix);
    arg0->unk_5E4.x = -position.x;
    arg0->unk_5E4.y = -position.y;
    arg0->unk_5E4.z = -position.z;
    arg0->unk_623 = 0;
}

extern f32 Math_StepToF(f32, f32, f32, f32);
void BattleAnim_UpdateRotatedMotion(ActivePokemon *arg0) {
    f32 step;
    f32 result;
    arg0->unk_5F0.x *= sMotionPreVelDamping;
    arg0->unk_5F0.y *= sMotionPreVelDamping;
    arg0->unk_5F0.z *= sMotionPreVelDamping;
    arg0->unk_5E4.x *= sMotionTimeScaleFactor;
    arg0->unk_5E4.y *= sMotionTimeScaleFactor;
    arg0->unk_5E4.z *= sMotionTimeScaleFactor;
    arg0->unk_5F0.x += arg0->unk_5E4.x;
    arg0->unk_5F0.y += arg0->unk_5E4.y;
    arg0->unk_5F0.z += arg0->unk_5E4.z;
    arg0->unk_5F0.x *= sMotionPostVelDrag;
    arg0->unk_5F0.y *= sMotionPostVelDrag;
    arg0->unk_5F0.z *= sMotionPostVelDrag;
    arg0->unk_5F0.x *= sMotionTimeScaleFactor;
    arg0->unk_5F0.y *= sMotionTimeScaleFactor;
    arg0->unk_5F0.z *= sMotionTimeScaleFactor;
    (arg0->unk_623)++;
    arg0->displayObject.unk_024.x += arg0->unk_5F0.x;
    arg0->displayObject.unk_024.z += arg0->unk_5F0.z;
    arg0->unk_5E4.y = -3.0f;
    if (arg0->unk_623 >= 5) {
        step = D_84189CE0;
        result = Math_StepToF(arg0->displayObject.unk_030.x, D_84189CE4, step, step);
        step = D_84189CE8;
        arg0->displayObject.unk_030.x = result;
        result = Math_StepToF(arg0->displayObject.unk_030.y, D_84189CEC, step, step);
        step = D_84189CF0;
        arg0->displayObject.unk_030.y = result;
        result = Math_StepToF(arg0->displayObject.unk_030.z, D_84189CF4, step, step);
        arg0->displayObject.unk_030.z = result;
    }
}

extern S1_Vec3f sPokeBallThrowTransInit;
extern Vec3s sPokeBallThrowRotationInit;
extern void MtxF_SetRotationTranslationF(void *, void *, void *);
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern s32 BattleActor_GetSideSign(ActivePokemon *);
void BattleAnim_InitAuxiliaryGravityMotion(ActivePokemon *arg0) {
    MtxF matrix;
    S1_Vec3f translation = sPokeBallThrowTransInit;
    Vec3s rotation = sPokeBallThrowRotationInit;
    S1_Vec3f position;
    sMotionPreVelDamping = 0.5f;
    sMotionLaunchImpulse = D_84189CF8;
    sMotionPostVelDrag = D_84189CFC;
    sMotionTimeScaleFactor = D_84189D00;
    rotation.y *= BattleActor_GetSideSign(arg0);
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = sMotionLaunchImpulse;
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5E4.x, 0.0f, 0.0f, 0.0f);
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5F0.x, 0.0f, 0.0f, 0.0f);
    Vec3s_SetComponents((s16 *)&arg0->pokeBall.unk_01E.x, 0, (s16)(BattleActor_GetSideSign(arg0) * 16384), 0);
    if (arg0 == sSide0BattleActor) {
        Vec3f_SetComponentsDuplicate((f32 *)&arg0->pokeBall.unk_024.x, (f32)BattleActor_GetSideSign(arg0) * D_84189D04, 20.0f, 0.0f);
    } else {
        Vec3f_SetComponentsDuplicate((f32 *)&arg0->pokeBall.unk_024.x, (f32)BattleActor_GetSideSign(arg0) * D_84189D08, 20.0f, 0.0f);
    }
    ModelAnim_SetFrame((u8 *)&arg0->pokeBall, 0);
    MtxF_SetRotationTranslationF(&matrix, &translation, &rotation);
    GalleryCamera_RotateVecByMatrix(&position, &matrix);
    arg0->unk_5E4.x = -position.x;
    arg0->unk_5E4.y = -position.y;
    arg0->unk_5E4.z = -position.z;
    arg0->unk_5F0.y = 50.0f;
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleAnim_UpdateAuxiliaryGravityMotion(ActivePokemon *arg0) {
    arg0->unk_5E4.y = -1.0f;
    arg0->unk_5E4.x *= sMotionTimeScaleFactor;
    arg0->unk_5E4.y *= sMotionTimeScaleFactor;
    arg0->unk_5E4.z *= sMotionTimeScaleFactor;
    arg0->unk_5F0.x += arg0->unk_5E4.x;
    arg0->unk_5F0.y += arg0->unk_5E4.y;
    arg0->unk_5F0.z += arg0->unk_5E4.z;
    arg0->unk_5F0.x *= sMotionPostVelDrag;
    arg0->unk_5F0.y *= sMotionPostVelDrag;
    arg0->unk_5F0.z *= sMotionPostVelDrag;
    arg0->unk_5F0.x *= sMotionTimeScaleFactor;
    arg0->unk_5F0.y *= sMotionTimeScaleFactor;
    arg0->unk_5F0.z *= sMotionTimeScaleFactor;
    arg0->pokeBall.unk_024.x += arg0->unk_5F0.x;
    arg0->pokeBall.unk_024.y += arg0->unk_5F0.y;
    arg0->pokeBall.unk_024.z += arg0->unk_5F0.z;
    if (arg0->pokeBall.unk_024.y <= 5.0f) {
        Vec3s_SetComponents((s16 *)&arg0->pokeBall.unk_01E.x, 0, 16384, 0);
        arg0->pokeBall.unk_024.y = 5.0f;
        Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5F0.x, 0.0f, 0.0f, 0.0f);
        Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5E4.x, 0.0f, 0.0f, 0.0f);
    } else {
        arg0->pokeBall.unk_01E.x += 10922;
        arg0->pokeBall.unk_01E.z += 7281;
        arg0->pokeBall.unk_01E.y += 10922;
    }
}

void BattleAnim_InitSquishHitReaction(ActivePokemon *arg0) {
    (arg0->unk_600) = 0x71C;
    (arg0->unk_60C) = (f32) D_84189D0C;
    (arg0->unk_5F0.x) = (f32) (arg0->displayObject.unk_030.x);
    (arg0->unk_5F0.y) = (f32) (arg0->displayObject.unk_030.y);
    (arg0->unk_5F0.z) = (f32) (arg0->displayObject.unk_030.z);
}

/* mkdraft:BattleAnim_UpdateSquishHitReaction begin */

void BattleAnim_UpdateSquishHitReaction(ActivePokemon *arg0) {
    s16 angle;
    f32 rate;

    rate = D_84189D10;
    arg0->unk_600 += 0xCCC;
    angle = arg0->unk_600;
    arg0->unk_60C = Math_StepToF(arg0->unk_60C, 0.0f, rate, rate);
    if (angle > 0) {
        angle = -angle;
    }
    arg0->displayObject.unk_030.x = 1.0f - (arg0->unk_60C * D_80087E50[((u16)angle) >> 4]);
    arg0->displayObject.unk_030.y = (arg0->unk_60C * D_80087E50[((u16)angle) >> 4]) + 1.0f;
    arg0->displayObject.unk_030.z = 1.0f - (arg0->unk_60C * D_80087E50[((u16)angle) >> 4]);
}
/* mkdraft:BattleAnim_UpdateSquishHitReaction end */

void func_84123914(ActivePokemon *arg0) {}

extern f32 Math_StepToF(f32, f32, f32, f32);
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleAnim_UpdateWithdrawShrink(ActivePokemon *arg0) {
    extern f32 D_84189D14, D_84189D18, D_84189D1C, D_84189D28;
    extern f64 D_84189D20;
    f32 step;
    f32 result;
    step = D_84189D14;
    result = Math_StepToF(arg0->displayObject.unk_030.x, 0.0f, step, step);
    step = D_84189D18;
    arg0->displayObject.unk_030.x = result;
    result = Math_StepToF(arg0->displayObject.unk_030.y, 0.0f, step, step);
    step = D_84189D1C;
    arg0->displayObject.unk_030.y = result;
    result = Math_StepToF(arg0->displayObject.unk_030.z, 0.0f, step, step);
    arg0->displayObject.unk_030.z = result;
    if (arg0->displayObject.unk_030.y <= D_84189D20) {
        Vec3f_SetComponentsDuplicate((f32 *)&arg0->displayObject.unk_030.x, D_84189D28, D_84189D28, D_84189D28);
    }
}

void func_841239E0(ActivePokemon *arg0) {}

extern void BattleAnim_ApproachF(f32 *arg0, f32 arg1, f32 arg2);
void BattleAnim_UpdateLassoHitSqueeze(ActivePokemon *arg0)
{
  f32 sp1C;
  int new_var;
  sp1C = (1.0f - Strip400_GetTailFadeRatio()) * D_84189D2C;
  BattleAnim_ApproachF((f32 *) &arg0->displayObject.unk_030.x, 1.0f - sp1C, 0.5f);
  BattleAnim_ApproachF((f32 *) &arg0->displayObject.unk_030.y, 1.0f + sp1C, 0.5f);
  new_var = 0x38;
  BattleAnim_ApproachF(&arg0->displayObject.unk_030.z, 1.f - sp1C, 0.5f); // PORT: was arg0 + new_var (0x38)
}

extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void BattleAnim_InitSwayOffset(ActivePokemon *, f32, s16);
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern void BattleActor_ShowSelfHideOpponent(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern void BattleSnapshot_SetDuration(u16);
extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c
extern s32 Math_NextLcg(void);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *, s32);
void BattleAnim_InitRolloutHitReaction(ActivePokemon *arg0) {
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5E4.x, 0.0f, 0.0f, 0.0f);
    Vec3f_SetComponentsDuplicate((f32 *)&arg0->unk_5F0.x, 0.0f, 0.0f, 0.0f);
    BattleAnim_InitSwayOffset(arg0, 0.9f, 0x4000);
    (arg0->unk_606) = 0;
    (arg0->unk_602) = 0;
    (arg0->unk_623) = 0;
}

/* mkdraft:BattleAnim_UpdateRolloutHitReaction begin */
extern f32 D_80087E50[];
extern f32 D_80088E50[0x1000];
extern void BattleActor_GetDefaultStagePosition(ActivePokemon *, f32 *);
extern void BattleAnim_ApproachF(f32 *, f32, f32);
extern s32 BattleAnim_StepToS16(s16 *, s16, s16);
extern void BattleAnim_UpdateSwayPhysics(ActivePokemon *, s32, s32, s32, f32);

void BattleAnim_UpdateRolloutHitReaction(ActivePokemon *arg0) {
    f32 sp44[3];
    f32 temp_fv0;
    f32 temp_fv0_2;
    s32 temp_t2;  // FAKE: unused; reserves the 4-byte home slot at 0x38.  Dropping it costs 6 diff lines.
    f32 sp34;
    s32 temp_v0;  // FAKE: unused; reserves the 4-byte home slot at 0x30.  Dropping it costs 5 diff lines.
    s16 sp2E;
    s16 sp2C;

    arg0->unk_623 += 1;
    if (arg0->unk_623 >= 0x13) {
        BattleAnim_ApproachF((f32 *)&arg0->displayObject.unk_030.z, 0.2f, 0.5f);
        BattleAnim_StepToS16((s16 *)&arg0->unk_606, -0x4000, 0xAAA);
        if (arg0->unk_606 == -0x4000) {
            Vec3f_CalculateDistanceAngles(&sMainCamController->camera->unk_60.at, &sMainCamController->camera->unk_60.eye, &sp34, &sp2E, &sp2C);
            BattleActor_GetDefaultStagePosition(arg0, sp44);
            arg0->unk_602 = arg0->unk_602 + 0x71C;
            temp_fv0 = D_80087E50[((u16)arg0->unk_602) >> 4] * 12.0f;
            arg0->displayObject.unk_024.x = sp44[0] + D_80087E50[((u16)(sp2C + 0x4000)) >> 4] * temp_fv0;
            arg0->displayObject.unk_024.z = sp44[2] + D_80088E50[((u16)(sp2C + 0x4000)) >> 4] * temp_fv0;
            BattleAnim_UpdateSwayPhysics(arg0, 0x3F71EB85, 0x3CCCCCCD, 0x4000, D_84189D30);
            sp2E = (s16)(s32)(D_80087E50[((u16)arg0->unk_602) >> 4] * 12.0f * 262.0f);
            temp_fv0_2 = arg0->unk_650 + 2.0f;
            if (arg0->displayObject.unk_024.y < temp_fv0_2) {
                arg0->displayObject.unk_024.y = temp_fv0_2;
            }
        } else {
            arg0->displayObject.unk_01E.x = arg0->unk_606;
        }
    }
}
/* mkdraft:BattleAnim_UpdateRolloutHitReaction end */

void BattleAnim_InitParalysisShiver(ActivePokemon *arg0) {
    arg0->unk_5FE = 0;
    arg0->unk_5FC = 0;
    arg0->unk_623 = 0;
    arg0->unk_624 = 0;
    arg0->unk_60C = 0.0f;
}

extern void BattleAnim_Vec3fSetPolarXZ(void *arg0, f32 arg1, s16 arg2);
extern void BattleAnim_ApproachF(f32 *arg0, f32 arg1, f32 arg2);
void BattleAnim_UpdateTimedOscillation(ActivePokemon *arg0) {
    f32 distance;
    Vec3f offset = sParalysisShiverOffsetInit;
    switch (arg0->unk_624) {
    case 0:
        arg0->unk_623 += 1;
        BattleAnim_ApproachF((f32 *)&arg0->unk_60C, 0.6f, 0.4f);
        arg0->unk_5FE += 25486;
        distance = arg0->unk_60C * D_80087E50[(u16)arg0->unk_5FE >> 4];
        BattleAnim_Vec3fSetPolarXZ((f32 *)&offset, distance, arg0->displayObject.unk_01E.y);
        BattleActor_ResetStagePosition(arg0);
        Vec3f_AddInPlace((f32 *)&arg0->displayObject.unk_024.x, (f32 *)&offset);
        if (arg0->unk_623 >= 31) arg0->unk_624 = 1;
        break;
    case 1:
        BattleAnim_ApproachF((f32 *)&arg0->unk_60C, 0.0f, 0.1f);
        arg0->unk_5FE += 16384;
        distance = arg0->unk_60C * D_80087E50[(u16)arg0->unk_5FE >> 4];
        BattleAnim_Vec3fSetPolarXZ((f32 *)&offset, distance, arg0->displayObject.unk_01E.y);
        BattleActor_ResetStagePosition(arg0);
        Vec3f_AddInPlace((f32 *)&arg0->displayObject.unk_024.x, (f32 *)&offset);
        if (arg0->unk_60C <= 0.5f) BattleActor_ResetStagePosition(arg0);
        break;
    }

}

void BattleAnim_InitDestinyBondStretch(ActivePokemon *arg0) { f32 v = arg0->displayObject.unk_030.y; f32 s = D_84189D34; arg0->unk_5E4.y = v + v; arg0->unk_5E4.z = arg0->displayObject.unk_030.z * s;arg0->unk_5E4.x = arg0->displayObject.unk_030.x * s;arg0->unk_623 = 0; arg0->unk_60C = 0.0f; }

extern f32 Math_StepToF(f32, f32, f32, f32);
void BattleAnim_UpdateDestinyBondStretch(ActivePokemon *arg0) {
    arg0->unk_623 = arg0->unk_623 + 1;
    if (arg0->unk_623 >= 0xF) {
        f32 limit = D_84189D38;
        f32 step = D_84189D3C;
        f32 current = arg0->unk_60C;
        arg0->unk_60C = Math_StepToF(current, step, limit, limit);
        arg0->displayObject.unk_030.y = Math_StepToF(
            arg0->displayObject.unk_030.y, arg0->unk_5E4.y,
            arg0->unk_60C, arg0->unk_60C);
        arg0->displayObject.unk_030.z = Math_StepToF(
            arg0->displayObject.unk_030.z, arg0->unk_5E4.z,
            arg0->unk_60C, arg0->unk_60C);
        arg0->displayObject.unk_030.x = Math_StepToF(
            arg0->displayObject.unk_030.x, arg0->unk_5E4.x,
            arg0->unk_60C, arg0->unk_60C);
    }
}

void BattleAnim_InitMovementByType(ActivePokemon *arg0, s32 arg1) {
    switch (arg1) {
        case 3:
            BattleAnim_InitFlyAscentMotion(arg0);
            break;
        case 4:
            BattleAnim_InitSubmissionSpin(arg0);
            break;
        case 5:
            BattleAnim_InitDigSpinMotion(arg0);
            break;
        case 6:
            BattleAnim_InitAgilityOscillation(arg0);
            break;
        case 7:
            BattleAnim_InitDoubleTeamClones(arg0);
            break;
        case 8:
            BattleAnim_InitSeismicTossFlip(arg0);
            break;
        case 9:
            func_84122990(arg0);
            break;
        case 10:
            BattleAnim_InitSurfTerrainRide(arg0);
            break;
        case 13:
            BattleAnim_InitMeditateStretch(arg0);
            break;
        case 14:
            BattleAnim_InitWaterfallClimb(arg0);
            break;
        case 15:
            BattleAnim_InitSquishHitReaction(arg0);
            break;
        case 12:
            func_84123914(arg0);
            break;
        case 16:
            func_841239E0(arg0);
            break;
        case 18:
            BattleAnim_InitRolloutHitReaction(arg0);
            break;
        case 19:
            BattleAnim_InitRapidSpinMotion(arg0);
            break;
        case 20:
            BattleAnim_InitFaceAwayTurn(arg0);
            break;
        case 11:
            BattleAnim_InitSignedRotatedMotion(arg0);
            break;
        case 21:
            BattleAnim_InitRotatedMotion(arg0);
            break;
        case 22:
            BattleAnim_InitAuxiliaryGravityMotion(arg0);
            break;
        case 23:
            BattleAnim_InitParalysisShiver(arg0);
            break;
        case 24:
            BattleAnim_InitDestinyBondStretch(arg0);
            break;
        case 25:
            BattleAnim_InitFaintAttackClones(arg0);
            break;
        case 26:
            BattleAnim_InitBellyDrumBounce(arg0);
            break;
    }
}

void BattleAnim_UpdateMovementByType(ActivePokemon *arg0, s32 arg1) {
    switch (arg1) {
        case 3:
            BattleAnim_UpdateFlyAscentMotion(arg0);
            break;
        case 4:
            BattleAnim_UpdateStagedTurn(arg0);
            break;
        case 5:
            BattleAnim_UpdateDigSpinMotion(arg0);
            break;
        case 6:
            BattleAnim_UpdateWideOscillation(arg0);
            break;
        case 7:
            BattleAnim_UpdateDoubleTeamClones(arg0);
            break;
        case 8:
            BattleAnim_UpdateSeismicTossFlip(arg0);
            break;
        case 9:
            BattleAnim_UpdateMinimizeShrink(arg0);
            break;
        case 10:
            BattleAnim_UpdateTerrainPose(arg0);
            break;
        case 13:
            BattleAnim_UpdateMeditateStretch(arg0);
            break;
        case 14:
            BattleAnim_UpdateWaterfallClimb(arg0);
            break;
        case 15:
            BattleAnim_UpdateSquishHitReaction(arg0);
            break;
        case 12:
            BattleAnim_UpdateWithdrawShrink(arg0);
            break;
        case 16:
            BattleAnim_UpdateLassoHitSqueeze(arg0);
            break;
        case 18:
            BattleAnim_UpdateRolloutHitReaction(arg0);
            break;
        case 19:
            BattleAnim_UpdateRapidSpinMotion(arg0);
            break;
        case 20:
            BattleAnim_UpdateFaceAwayTurn(arg0);
            break;
        case 11:
            BattleAnim_UpdateSignedRotatedMotion(arg0);
            break;
        case 21:
            BattleAnim_UpdateRotatedMotion(arg0);
            break;
        case 22:
            BattleAnim_UpdateAuxiliaryGravityMotion(arg0);
            break;
        case 23:
            BattleAnim_UpdateTimedOscillation(arg0);
            break;
        case 24:
            BattleAnim_UpdateDestinyBondStretch(arg0);
            break;
        case 25:
            BattleAnim_UpdateFaintAttackClones(arg0);
            break;
        case 26:
            BattleAnim_UpdateBellyDrumBounce(arg0);
            break;
    }
}
