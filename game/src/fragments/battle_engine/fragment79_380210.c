#include "global.h"
#include "DiaulosPort.h" // PORT: Port_StickClaim (analog to digital)
#include "controller.h"
#include "fragment79.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 BattleActor_GetSideIndex(ActivePokemon *);


extern u8 sCamLockedFacingTransforms;
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern void BattleAnim_ApproachF(u8 *, f32, f32);
extern void BattleAnim_PrepareSoloActorForCamera(S1_unk_D_86002F34_00C *, ActivePokemon *);
extern void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern u8 *sActiveSnapshotPtr;
extern s32 sActiveCamStageIndex;
// PORT: BattleCam_ApplyPresetWithFaintHeight is declared by the port (merge)
extern void BattleAnim_UpdateCameraWave(u8 *, ActivePokemon *);

extern void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
void BattleCam_UpdateSurfTracking(u8 *arg0, ActivePokemon *arg1) {
    extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
    extern void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
    extern void BattleCam_UpdateOrbitAroundTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
    extern u8 sCamLockedFacingTransforms;

    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_ApproachF((u8 *)&((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy, sActiveCamController->unk_88, 0.05f); // PORT: was arg0 + 0x2C, the N64 offset
    if (BattleScene_U16ArrayContains(arg1->unk_61F,
            (s32 *)&sCamLockedFacingTransforms, 8) == 0) {
        BattleCam_TrackActorTarget(arg0, arg1);
        BattleCam_UpdateOrbitAroundTarget(arg0, arg1);
    }
}

extern void BattleActor_SetSplitAnimType(ActivePokemon *);
// PORT: BattleCam_ApplyPresetWithFaintHeight is declared by the port (merge)
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern s32 sActiveCamStageIndex;
void BattleCam_InitVerticalSplitPreset(u8 *arg0, u8 *arg1) {
 sActiveCamController=BattleCam_GetController(arg0);
 if(sActiveCamController==sMainCamController){BattleCam_EnableVerticalSplit();BattleActor_ShowModel(arg1);}else{BattleActor_SetSplitAnimType(arg1);}
 BattleCam_ApplyPresetWithFaintHeight(arg0,arg1,sActiveCamController->unk_98);
 sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

// PORT: BattleCam_ApplyPresetWithFaintHeight is declared by the port (merge)
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern void BattleActor_SetSplitAnimType(ActivePokemon *arg0);
extern s32 sActiveCamStageIndex;
void BattleCam_InitSplitSidePreset(u8 *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    if (sActiveCamController == sMainCamController) {
        BattleActor_ShowModel((u8 *)arg1);
    } else {
        BattleActor_SetSplitAnimType((u8 *)arg1);
    }
    BattleCam_ApplyPresetWithFaintHeight(arg0, arg1, sActiveCamController->unk_98);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern f32 D_80088E50[];
extern f32 D_80087E50[];
void BattleAnim_UpdateCameraWave(u8 *arg0, ActivePokemon *arg1) {
    f32 vertical;
    f32 distance;
    f32 offset;
    s16 angle;
    s16 elevation;
    sActiveCamController = BattleCam_GetController(arg0);
    if (sActiveCamController != sSubCamController) {
        // PORT: the camera's eye and at (N64 offsets 168 and 180)
        Vec3f_CalculateDistanceAngles(&((S1_unk_D_86002F34_00C *)arg0)->unk_60.eye, &((S1_unk_D_86002F34_00C *)arg0)->unk_60.at, &distance, &elevation, &angle);
        sActiveCamController->unk_96 += 14560;
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_8C, 0.0f, 0.16f);
        // ROM 0x84110BBC uses lhu: wrap the phase before indexing the cosine table.
        offset = sActiveCamController->unk_8C * D_80088E50[(u16)sActiveCamController->unk_96 >> 4];
        vertical = offset / 3.0f;
        ((S1_unk_D_86002F34_00C *)arg0)->unk_60.eye.y += vertical;
        ((S1_unk_D_86002F34_00C *)arg0)->unk_60.at.y += vertical;
        ((S1_unk_D_86002F34_00C *)arg0)->unk_60.eye.x += offset * D_80087E50[(u16)(angle + 16384) >> 4];
        ((S1_unk_D_86002F34_00C *)arg0)->unk_60.at.x += offset * D_80087E50[(u16)(angle + 16384) >> 4];
    }
}

extern u8 *sActiveSnapshotPtr;
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleAnim_UpdateCameraFromInput(u8 *arg0, u8 *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    ((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy = 45.0f; // PORT: was *(f32 *)(arg0 + 44), the N64 offset
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
    case 48: case 49: case 50: case 51: case 52: case 53:
        Vec3f_SetComponentsDuplicate(&sActiveCamController->camera->unk_60.at.x, 0.0f, 40.0f, 0.0f);
        if (D_80087200->buttonsHeld & 0x400) sActiveCamController->unk_74 -= 8;
        if (D_80087200->buttonsHeld & 0x800) sActiveCamController->unk_74 += 8;
        sSide1BattleActor->displayObject.unk_000.unk_01 |= 1;
        break;
    default:
        if (*(s16 *)(sBattleSceneDebugState + 144) != 0) {
            if (D_80087200->buttonsHeld & 4) sActiveCamController->camera->unk_60.at.y -= 4;
            if (D_80087200->buttonsHeld & 8) sActiveCamController->camera->unk_60.at.y += 4;
            if (D_80087200->buttonsHeld & 1) sActiveCamController->camera->unk_60.at.x -= 4;
            if (D_80087200->buttonsHeld & 2) sActiveCamController->camera->unk_60.at.x += 4;
            if (D_80087200->buttonsHeld & 0x400) sActiveCamController->unk_74 -= 8;
            if (D_80087200->buttonsHeld & 0x800) sActiveCamController->unk_74 += 8;
            break;
        }
    }
    Port_StickClaim(PORT_STICK_XY); // PORT: the stick is read here (analog to digital leaves it alone)
    if (D_80087200->stickXNorm != 0.0f) {
        sActiveCamController->unk_92 += (s16)(D_80087200->stickXNorm * 8.0f);
    }
    if (D_80087200->stickYNorm != 0.0f) {
        sActiveCamController->unk_90 += (s16)(D_80087200->stickYNorm * 8.0f);
    }
    Camera_ComputeEyeFromAngles(&sActiveCamController->camera->unk_60.at, &sActiveCamController->camera->unk_60.eye,
        sActiveCamController->unk_74, sActiveCamController->unk_90, sActiveCamController->unk_92);
}

extern void BattleAnim_UpdateCameraWave(u8 *, ActivePokemon *);
extern void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
void BattleCam_UpdateHitReaction(u8 *arg0, ActivePokemon *arg1) {
    s32 index;

    index = BattleActor_GetSideIndex(arg1);
    if (((*(u16 *)((u8 *)(sActiveSnapshotPtr) + (index << 4) + 0x12)) & 2) == 0) {
        BattleCam_TrackActorTarget(arg0, (void *)arg1);
    }
    if (BattleScene_U16ArrayContains(sActiveCamController->unk_98,
            (s32 *)&sCamHitTargetOrbitPresets, 0x10) != 0) {
        BattleCam_UpdateOrbitAroundTarget(arg0, (void *)arg1);
    } else {
        BattleCam_UpdateOrbitUnlessCommand17(arg0, (void *)arg1);
    }
    BattleAnim_UpdateCameraWave(arg0, arg1);
}

extern void BattleAnim_GetSharedAnchorPosition(u8 *, s32);
void BattleCam_SyncTargetToEffect(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_GetSharedAnchorPosition(&arg0->unk_60.at, 0);
}

extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
void BattleCam_InitResetPositionPreset(u8 *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareSoloActorForCamera(arg0, arg1);
    BattleActor_ResetStagePosition(arg1);
    BattleCam_ApplyPresetWithFaintHeight(arg0, arg1, (sActiveCamController->unk_98));
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

void BattleCam_UpdateHeightFollow(u8 *arg0, u8 *arg1) {
    ((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy = 45.0f; // PORT: was *(f32 *)(arg0 + 0x2C), the N64 offset
    BattleAnim_UpdateCameraHeightTarget(arg0, arg1);
}

void BattleCam_InitDigBurrowPreset(u8 *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareSoloActorForCamera(arg0, arg1);
    BattleCam_ApplyPresetWithFaintHeight(arg0, arg1, (sActiveCamController->unk_98));
    BattleActor_ResetStagePosition(arg1);
    BattleActor_ShowModel((u8 *) arg1);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}
