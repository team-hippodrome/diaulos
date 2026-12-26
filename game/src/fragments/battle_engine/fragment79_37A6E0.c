#include "global.h"
#include "fragment79.h"


void BattleCam_SetViewportRect(BattleCameraController *arg0, s16 a1, s16 a2, s16 a3, s16 a4) {
    arg0->unk_9A = a1;
    arg0->unk_9C = a2;
    arg0->unk_9E = a3;
    arg0->unk_A0 = a4;
}

extern void GeoCamera_SetViewport(u8 *, s16, s16, s16, s16);
extern void GeoCamera_SetPerspective(u8 *, f32, f32, f32); // PORT: fovy is a float (was declared s32, which shifted every float argument)
void GeoCamera_SetEyeAtUp(void *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, u16 arg7); // PORT: as in 229E0.h (the local prototype passed the eye as s32, converting the floats)
void BattleCam_ApplyViewportAndView(S1_unk_D_86002F34_00C *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4) { GeoCamera_SetViewport(arg0, arg1, arg2, arg3, (s16)arg4); /* PORT: was *(s16 *)((u8 *)&arg4 + 2), the BE low half */ GeoCamera_SetPerspective(arg0, arg0->unk_24.fovy, 20.0f, 6400.0f); GeoCamera_SetEyeAtUp(arg0, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z, arg0->unk_60.at.x, arg0->unk_60.at.y, arg0->unk_60.at.z, 0); }

extern void BattleCam_ApplyViewportAndView(S1_unk_D_86002F34_00C *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);
void BattleCam_EnableHorizontalSplit(void) {
    extern void BattleCam_ApplyViewportAndView(S1_unk_D_86002F34_00C *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);

    BattleCam_SetViewportRect(sMainCamController, 0, 0, 0x140, 0x78);
    BattleCam_ApplyViewportAndView(&sMainBattleCamera,
        sMainCamController->unk_9A,
        sMainCamController->unk_9C,
        sMainCamController->unk_9E,
        (s32)sMainCamController->unk_A0);
    BattleCam_SetViewportRect(sSubCamController, 0, 0x78, 0x140, 0x78);
    BattleCam_ApplyViewportAndView(&sSubBattleCamera,
        sSubCamController->unk_9A,
        sSubCamController->unk_9C,
        sSubCamController->unk_9E,
        (s32)sSubCamController->unk_A0);
    sSubBattleCamera.unk_00.unk_01 = (u8)(sSubBattleCamera.unk_00.unk_01 | 0x10);
}

extern void BattleCam_ApplyViewportAndView(S1_unk_D_86002F34_00C *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);
void BattleCam_EnableVerticalSplit(void) {
    BattleCam_SetViewportRect(sMainCamController, 0, 0, 0xA0, 0xF0);
    BattleCam_ApplyViewportAndView(&sMainBattleCamera,
        sMainCamController->unk_9A,
        sMainCamController->unk_9C,
        sMainCamController->unk_9E,
        (s32)sMainCamController->unk_A0);
    BattleCam_SetViewportRect(sSubCamController, 0xA0, 0, 0xA0, 0xF0);
    BattleCam_ApplyViewportAndView(&sSubBattleCamera,
        sSubCamController->unk_9A,
        sSubCamController->unk_9C,
        sSubCamController->unk_9E,
        (s32)sSubCamController->unk_A0);
    sSubBattleCamera.unk_00.unk_01 = (u8)(sSubBattleCamera.unk_00.unk_01 | 0x10);
}

void BattleCam_RefreshSplitViewports(void) {
    extern void BattleCam_ApplyViewportAndView(S1_unk_D_86002F34_00C *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);
    BattleCam_ApplyViewportAndView(&sMainBattleCamera,
        sMainCamController->unk_9A,
        sMainCamController->unk_9C,
        sMainCamController->unk_9E,
        (s32)sMainCamController->unk_A0);
    BattleCam_ApplyViewportAndView(&sSubBattleCamera,
        sSubCamController->unk_9A,
        sSubCamController->unk_9C,
        sSubCamController->unk_9E,
        (s32)sSubCamController->unk_A0);
    sSubBattleCamera.unk_00.unk_01 = (u8)(sSubBattleCamera.unk_00.unk_01 | 0x10);
}

extern void BattleActor_ClearAnimType(ActivePokemon *);
extern void BattleCam_ApplyViewportAndView(S1_unk_D_86002F34_00C *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);
extern void BattleAnim_ResetSubCameraStages(void);
void BattleCam_RestoreFullscreenViewport(void) {
    if (sSubBattleCamera.unk_00.unk_01 & 0x10) {
        sMainCamController->unk_9A = 0;
        sMainCamController->unk_9C = 0;
        sMainCamController->unk_9E = 0x140;
        sMainCamController->unk_A0 = 0xF0;
        BattleCam_ApplyViewportAndView(&sMainBattleCamera, sMainCamController->unk_9A, sMainCamController->unk_9C, sMainCamController->unk_9E, (s32)sMainCamController->unk_A0);
        sSubBattleCamera.unk_00.unk_01 &= 0xFFEF;
        sMainBattleCamera.unk_00.unk_01 |= 0x10;
    }
    BattleAnim_ResetSubCameraStages();
    BattleActor_ClearAnimType((u8 *)sSide0BattleActor);
    BattleActor_ClearAnimType((u8 *)sSide1BattleActor);
}

extern void BattleCam_ApplyViewportAndView(S1_unk_D_86002F34_00C *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);
extern void BattleAnim_ResetMainCameraStages();
void BattleCam_ActivateSecondaryCamera(void) {
    BattleCam_ApplyViewportAndView(&sSubBattleCamera, (sSubCamController->unk_9A), (sSubCamController->unk_9C), (sSubCamController->unk_9E), (s32) (sSubCamController->unk_A0));
    sMainBattleCamera.unk_00.unk_01 = (u8) (sMainBattleCamera.unk_00.unk_01 & 0xFFEF);
    BattleAnim_ResetMainCameraStages();
}

extern void BattleAnim_ResetSubCameraStages();
void BattleCam_ActivatePrimaryCamera(void) {
    BattleCam_ApplyViewportAndView(&sMainBattleCamera, (sMainCamController->unk_9A), (sMainCamController->unk_9C), (sMainCamController->unk_9E), (s32) (sMainCamController->unk_A0));
    sSubBattleCamera.unk_00.unk_01 = (u8) (sSubBattleCamera.unk_00.unk_01 & 0xFFEF);
    BattleAnim_ResetSubCameraStages();
}

void BattleCam_AllocControllers(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) {
// PORT: main_pool_alloc is declared in main_pool.h
    sMainCamController = main_pool_alloc(sizeof(BattleCameraController), 0); // PORT: was 0xA4, the N64 size
    sMainCamController->camera = arg0;
    sSubCamController = main_pool_alloc(sizeof(BattleCameraController), 0); // PORT: was 0xA4, the N64 size
    sSubCamController->camera = arg1;
}

extern void BattleAnim_ResetMainCameraStages();
void BattleCam_ResetCameraPlanes(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) { // PORT: typed cameras (were u8 * at N64 offsets)
    arg0->unk_24.near = 20.0f;
    arg0->unk_24.far = 6400.0f;
    arg0->unk_24.fovy = 45.0f;
    arg1->unk_24.near = 20.0f;
    arg1->unk_24.far = 6400.0f;
    arg1->unk_24.fovy = 45.0f;
    BattleAnim_ResetMainCameraStages();
    BattleAnim_ResetSubCameraStages();
}

BattleCameraController *BattleCam_GetController(S1_unk_D_86002F34_00C *arg0) {
    if (arg0 == sMainCamController->camera) return sMainCamController;
    return sSubCamController;
}

extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);

void BattleCam_LoadActorBaseMetrics(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2) {
    sActiveCamController = BattleCam_GetController(arg0);
    sActiveCamController->unk_84 = arg1->unk_644;
    sActiveCamController->unk_80 = arg1->unk_640;
    sActiveCamController->unk_7C = arg1->unk_654;
    sActiveCamController->unk_74 = arg1->unk_64C;
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_5C, arg1->unk_634,
                                 arg1->unk_638, arg1->unk_63C);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_50, arg1->unk_634,
                                 arg1->unk_638, arg1->unk_63C);
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, sActiveCamController->unk_5C, sActiveCamController->unk_60,
                                 sActiveCamController->unk_64);
}

/* mkdraft:BattleCam_ApplyRawOffsetPreset begin */
extern u8 sCamLockedFacingTransforms;
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *);
extern void BattleCam_LoadActorBaseMetrics(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);

void BattleCam_ApplyRawOffsetPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2) {
    s16 var_s2;
    s16 var_t6 = 1;
    BattleCameraPreset preset;

    sActiveCamController = BattleCam_GetController(arg0);
    if (BattleScene_U16ArrayContains(arg1->unk_61F, (s32 *)&sCamLockedFacingTransforms, 8) != 0) {
        var_s2 = (s16)BattleActor_GetDefaultFacingAngle(arg1);
    } else {
        var_s2 = arg1->displayObject.unk_01E.y;
    }
    if (var_s2 < 0) {
        var_t6 = -1;
    }
    BattleCam_LoadActorBaseMetrics(arg0, arg1, var_s2);
    preset = Port_CameraPreset(arg2); // PORT: typed BE read (was sBattleCameraPresets + arg2 * 0x1C)
    sActiveCamController->unk_90 = preset.pitch;
    sActiveCamController->unk_92 = (preset.yaw * var_t6) + var_s2;
    sActiveCamController->unk_74 *= preset.distance;
    sActiveCamController->unk_88 = preset.fovy;
    arg0->unk_24.fovy = 45.0f;
    sActiveCamController->unk_88 = 45.0f;
    Camera_ComputeEyeFromAngles((u8 *)&sActiveCamController->unk_50, &arg0->unk_60.eye, sActiveCamController->unk_74, sActiveCamController->unk_90, (s32)sActiveCamController->unk_92);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_68, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
}
/* mkdraft:BattleCam_ApplyRawOffsetPreset end */

void BattleCam_SetShakeAmplitude(f32 arg0) {
    sMainCamController->unk_8C = arg0;
    sMainCamController->unk_96 = 0;
}

void BattleCam_SetAnchorFromActorBone(ActivePokemon *arg0) { // PORT: the context (BattleActor_GetCameraBoneAnchor reads its species and position)
    extern void BattleActor_GetCameraBoneAnchor(ActivePokemon *, f32 *);
    extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
    f32 values[3];

    BattleActor_GetCameraBoneAnchor(arg0, values);
    Vec3f_SetComponentsDuplicate((f32 *)&sMainCamController->unk_5C,
        values[0], values[1] + sMainCamController->unk_7C, values[2]);
    Vec3f_SetComponentsDuplicate((f32 *)&sMainCamController->unk_50,
        values[0], values[1] + sMainCamController->unk_7C, values[2]);
}

extern void BattleAnim_ApproachF(u8 *, f32, f32);
void BattleCam_ApproachWideOrbitEye(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, u8 *arg3) {
    f32 target[3];
    f32 pos[3];
    f32 distance;
    s16 angle1;
    s16 angle0;

    BattleAnim_ApproachF((u8 *)&arg2->unk_44, 0.15f, 0.03f);
    Camera_ComputeEyeFromAngles(arg3, (u8 *)target, arg2->unk_40 * 1.3f, arg2->unk_3C, arg2->unk_3E);
    Vec3f_SetComponentsDuplicate(pos, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
    Vec3f_CalculateDistanceAngles(pos, target, &distance, &angle0, &angle1);
    Camera_ComputeEyeFromAngles((u8 *)pos, &arg0->unk_60.eye, arg2->unk_44 * distance, angle0, angle1);
    if (arg0->unk_60.eye.y <= 10.0f) {
        arg0->unk_60.eye.y = 10.0f;
    }
}

extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern void BattleAnim_ApproachF(u8 *, f32, f32);
void BattleCam_ApproachPresetOrbitEye(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, u8 *arg3) {
    extern s32 sCamSnapOrbitPresets[];
    f32 target[3];
    f32 pos[3];
    f32 distance;
    s16 angle1;
    s16 angle0;
    f32 padding[2];
    f32 scaled;
    if (BattleScene_U16ArrayContains(arg2->unk_98, sCamSnapOrbitPresets, 12) != 0) {
        Camera_ComputeEyeFromAngles(arg3, (u8 *)target, arg2->unk_40, arg2->unk_3C, arg2->unk_3E);
        Vec3f_SetComponentsDuplicate(pos, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
        Vec3f_CalculateDistanceAngles(pos, target, (f32 *)&distance, &angle0, &angle1);
        Camera_ComputeEyeFromAngles((u8 *)pos, &arg0->unk_60.eye, distance, angle0, angle1);
        if (arg0->unk_60.eye.y <= 10.0f) {
            arg0->unk_60.eye.y = 10.0f;
        }
    } else {
        BattleAnim_ApproachF((u8 *)&arg2->unk_44, arg2->unk_4C, arg2->unk_48);
        Camera_ComputeEyeFromAngles(arg3, (u8 *)target, arg2->unk_40, arg2->unk_3C, arg2->unk_3E);
        Vec3f_SetComponentsDuplicate(pos, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
        Vec3f_CalculateDistanceAngles(pos, target, (f32 *)&distance, &angle0, &angle1);
        Camera_ComputeEyeFromAngles((u8 *)pos, &arg0->unk_60.eye, arg2->unk_44 * distance, angle0, angle1);
        if (arg0->unk_60.eye.y <= 10.0f) {
            arg0->unk_60.eye.y = 10.0f;
        }
    }
}

void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3) {
    s32 var_v0;
    BattleCameraPreset preset;

    var_v0 = 1;
    if (arg3 < 0) {
        var_v0 = -1;
    }
    preset = Port_CameraPreset(arg2->unk_98); // PORT: typed BE read (was sBattleCameraPresets + unk_98 * 0x1C)
    arg2->unk_3C = preset.orbitPitch;
    arg2->unk_3E = (preset.orbitYaw * var_v0) + arg3;
    arg2->unk_40 = arg1->unk_64C * preset.orbitDistance;
    arg2->unk_4C = preset.unk_14;
    arg2->unk_48 = preset.unk_18;
}

extern f32 D_80087E50[];
extern f32 D_80088E50[];
void BattleCam_RotateVec3fXZ(f32 *arg0, f32 *arg1, s16 arg2) {
    s32 index;

    index = (u16)arg2 >> 4;
    arg0[0] = arg1[0] * D_80088E50[index] + arg1[2] * D_80087E50[index];
    arg0[2] = -arg1[0] * D_80087E50[index] + arg1[2] * D_80088E50[index];
}

/* mkdraft:BattleCam_ComputeActorTargetPoint begin */
extern u8 *sActiveSnapshotPtr;
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern f32 BattleActor_GetCameraBaseDistance(ActivePokemon *);
extern void BattleCam_RotateVec3fXZ(f32 *arg0, f32 *arg1, s16 arg2);
extern void BattleActor_GetOffsetBoneAnchor(ActivePokemon *, void *, BattleCameraController *);
extern s32 BattleActor_GetSideIndex(ActivePokemon *);
extern f32 D_80087E50[];
extern f32 D_80088E50[];
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);

// Sets the model target point at sActiveCamController + 0x5C and + 0x50 from position, which
// BattleCam_RotateVec3fXZ fills from arg1 + 0x634 and the yaw tables at D_80087E50/D_80088E50.
// Height is arg1 + 0x638 plus a 200 unit base with species offsets from arg1 + 0x1A.
// The result is copied to the eye at arg0 + 0xB4. While the arg1 + 0x7EA flag is set,
// BattleActor_GetOffsetBoneAnchor supplies an alternate position whose distance is compared against the
// radius at sActiveCamController + 0x80 before the eye is refreshed.


void BattleCam_ComputeActorTargetPoint(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2, s32 arg3, s32 arg4) {
    f32 position[3];
    s16 species;
    f32 height;
    f32 offset;
    f32 distance;
    s16 angle1;
    s16 angle2;
    s32 unused0; // FAKE: unused local preserves the original 0x58 byte stack frame; diff score 256 without it.

    sActiveCamController = BattleCam_GetController(arg0);
    sActiveCamController->unk_84 = arg1->unk_644;
    sActiveCamController->unk_80 = arg1->unk_640;
    sActiveCamController->unk_7C = arg1->unk_654;
    sActiveCamController->unk_74 = arg1->unk_64C;
    if (BattleScene_U16ArrayContains((u16)arg3, (s32 *)&sCamForwardLeadPresets, 24) != 0) {
        if (arg1->displayObject.modelId == 95) {
            sActiveCamController->unk_78 = BattleActor_GetCameraBaseDistance(arg1) * 0.2f;
        } else {
            sActiveCamController->unk_78 = BattleActor_GetCameraBaseDistance(arg1) * 0.6f;
        }
    } else {
        sActiveCamController->unk_78 = 0.0f;
    }
    BattleCam_RotateVec3fXZ(position, (f32 *)&arg1->unk_634, arg2);
    position[0] += arg1->displayObject.unk_024.x;
    position[2] += arg1->displayObject.unk_024.z;
    position[0] += sActiveCamController->unk_78 * D_80087E50[(u16)arg2 >> 4];
    position[2] += sActiveCamController->unk_78 * D_80088E50[(u16)arg2 >> 4];
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_5C, position[0], arg1->unk_638, position[2]);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_50, position[0], arg1->unk_638, position[2]);
    if (((*(u16 *)(((u8 (*)[16])(u8 *)sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg1)] + 0x12) & 2) != 0) ||
        ((arg1->unk_7F4 & 8) != 0)) {
        offset = 200.0f + arg1->unk_638;
        height = offset;
        species = arg1->displayObject.modelId;
        if (species == 163) {
            height = offset + 30.0f;
        }
        if (species == 84) {
            height = offset + 50.0f;
        }
        if (species == 85) {
            height = offset + 50.0f;
        }
        Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_5C, position[0], height, position[2]);
        Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_50, position[0], height, position[2]);
    }
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + 4) == 8) || (*(u16 *)((u8 *)sActiveSnapshotPtr + 4) == 4)) {
        if ((*(u16 *)(((u8 (*)[16])(u8 *)sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg1)] + 0x12) & 4) != 0) {
            sActiveCamController->unk_60 = 30.0f;
            sActiveCamController->unk_54 = 30.0f;
        }
    } else {
        if (((*(u16 *)(((u8 (*)[16])(u8 *)sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg1)] + 0x12) & 4) != 0) ||
            ((arg1->unk_7F4 & 0x10) != 0)) {
            sActiveCamController->unk_60 = 30.0f;
            sActiveCamController->unk_54 = 30.0f;
        }
    }
    if (*(u16 *)(((u8 (*)[16])(u8 *)sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg1)] + 0xE) == 0) {
        if (arg4 == 1) {
            sActiveCamController->unk_60 = 50.0f;
            sActiveCamController->unk_54 = 50.0f;
        }
    }
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, sActiveCamController->unk_5C, sActiveCamController->unk_60, sActiveCamController->unk_64);
    if (arg1->unk_7EA != 0) {
        if (*(u16 *)(((u8 (*)[16])(u8 *)sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg1)] + 0x10) != 0x20) {
            BattleActor_GetOffsetBoneAnchor(arg1, position, sActiveCamController);
            Vec3f_CalculateDistanceAngles(position, (u8 *)&sActiveCamController->unk_50, &distance, &angle1, &angle2);
            if (sActiveCamController->unk_80 < distance) {
                Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_5C, position[0], position[1], position[2]);
                Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, sActiveCamController->unk_5C, sActiveCamController->unk_60, sActiveCamController->unk_64);
            }
        }
    }
}
/* mkdraft:BattleCam_ComputeActorTargetPoint end */


extern s16 sSendOutCamTrackBuffer[];

extern s16 BattleActor_GetSideSign(ActivePokemon *);

extern void BattleCam_StepSendOutTrack(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);

void BattleCam_StepSendOutTrack(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    f32 scale;
    s16 side;
    sActiveCamController = BattleCam_GetController(arg0);
    side = BattleActor_GetSideSign((void *)arg1);
    if (sSendOutCamTrackId == 5) scale = 0.085f;
    else scale = 0.1f;
    sActiveCamController->unk_68 += 1.0f;
    if (sActiveCamController->unk_68 >= sSendOutCamTrackDescs[sSendOutCamTrackId][0]) {
        sActiveCamController->unk_68 = sSendOutCamTrackDescs[sSendOutCamTrackId][0];
    }
    arg0->unk_60.eye.z = ((f32)(&sSendOutCamTrackBuffer[sSendOutCamTrackDescs[sSendOutCamTrackId][6]])[(s16)sActiveCamController->unk_68] * scale) * (D_80088E50[(u16)(arg1->displayObject.unk_01E.y + 0x4000) >> 4] * side);
    sActiveCamController->unk_6C += 1.0f;
    if (sActiveCamController->unk_6C >= sSendOutCamTrackDescs[sSendOutCamTrackId][1]) {
        sActiveCamController->unk_6C = sSendOutCamTrackDescs[sSendOutCamTrackId][1];
    }
    arg0->unk_60.eye.y = (f32)(&sSendOutCamTrackBuffer[sSendOutCamTrackDescs[sSendOutCamTrackId][7]])[(s16)sActiveCamController->unk_6C] * 0.1f;
    sActiveCamController->unk_70 += 1.0f;
    if (sActiveCamController->unk_70 >= sSendOutCamTrackDescs[sSendOutCamTrackId][2]) {
        sActiveCamController->unk_70 = sSendOutCamTrackDescs[sSendOutCamTrackId][2];
    }
    arg0->unk_60.eye.x = ((f32)(&sSendOutCamTrackBuffer[sSendOutCamTrackDescs[sSendOutCamTrackId][8]])[(s16)sActiveCamController->unk_70] * scale) * side + (side * -150);
    sActiveCamController->unk_5C += 1.0f;
    if (sActiveCamController->unk_5C >= sSendOutCamTrackDescs[sSendOutCamTrackId][3]) {
        sActiveCamController->unk_5C = sSendOutCamTrackDescs[sSendOutCamTrackId][3];
    }
    arg0->unk_60.at.z = ((f32)(&sSendOutCamTrackBuffer[sSendOutCamTrackDescs[sSendOutCamTrackId][9]])[(s16)sActiveCamController->unk_5C] * scale) * (D_80088E50[(u16)(arg1->displayObject.unk_01E.y + 0x4000) >> 4] * side);
    sActiveCamController->unk_60 += 1.0f;
    if (sActiveCamController->unk_60 >= sSendOutCamTrackDescs[sSendOutCamTrackId][4]) {
        sActiveCamController->unk_60 = sSendOutCamTrackDescs[sSendOutCamTrackId][4];
    }
    arg0->unk_60.at.y = (f32)(&sSendOutCamTrackBuffer[sSendOutCamTrackDescs[sSendOutCamTrackId][10]])[(s16)sActiveCamController->unk_60] * 0.1f;
    sActiveCamController->unk_64 += 1.0f;
    if (sActiveCamController->unk_64 >= sSendOutCamTrackDescs[sSendOutCamTrackId][5]) {
        sActiveCamController->unk_64 = sSendOutCamTrackDescs[sSendOutCamTrackId][5];
    }
    arg0->unk_60.at.x = ((f32)(&sSendOutCamTrackBuffer[sSendOutCamTrackDescs[sSendOutCamTrackId][11]])[(s16)sActiveCamController->unk_64] * scale) * side + (side * -150);
}

extern void BattleCam_StepSendOutTrack(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void BattleAnim_PrepareSoloActorForCamera(S1_unk_D_86002F34_00C *, ActivePokemon *);
void BattleCam_InitSendOutTrack(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2) {
    BattleCameraController *temp_v0;
    temp_v0 = BattleCam_GetController(arg0);
    sActiveCamController = temp_v0;
    BattleAnim_PrepareSoloActorForCamera(arg0, arg1);
    sActiveCamController->unk_50 = BattleActor_GetSideSign(arg1) * -150.0f;
    sActiveCamController->unk_54 = 20.0f;
    sActiveCamController->unk_58 = 0.0f;
    sActiveCamController->unk_74 = 180.0f;
    arg0->unk_24.fovy = 45.0f;
    sActiveCamController->unk_88 = 45.0f;
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_68, -1.0f, -1.0f, -1.0f);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_5C, -1.0f, -1.0f, -1.0f);
    BattleCam_StepSendOutTrack(arg0, arg1);
}

/* mkdraft:BattleCam_StepOrBlendSendOutTrack begin */
extern s32 BattleAnim_StepToS16(s16 *, s16, s16);


void BattleCam_StepOrBlendSendOutTrack(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s16 arg5) {
    f32 target[3];
    f32 pos[3];
    f32 pad1[3]; // FAKE: never referenced; the original frame leaves 12 unused bytes between pos and distance (score without it: 134).
    f32 distance;
    s16 angle1;
    s16 angle0;
    s32 pad2[2]; // FAKE: never referenced; restores the original 0x60-byte frame (score without it: 146).

    sActiveCamController = BattleCam_GetController(arg0);
    if (arg4 != 0.0f) {
        BattleAnim_StepToS16((s16 *)&sActiveCamController->unk_3C, -0xFA4, arg5);
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_44, 0.15f, 0.03f);
        BattleAnim_ApproachF(&arg0->unk_60.at.y, arg3, sActiveCamController->unk_44 * arg4);
        sActiveCamController->unk_54 = arg0->unk_60.at.y;
        Camera_ComputeEyeFromAngles((u8 *)&sActiveCamController->unk_50, (u8 *)target, arg2, sActiveCamController->unk_3C, sActiveCamController->unk_3E);
        Vec3f_SetComponentsDuplicate(pos, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
        Vec3f_CalculateDistanceAngles(pos, (u8 *)target, &distance, &angle0, &angle1);
        Camera_ComputeEyeFromAngles((u8 *)pos, &arg0->unk_60.eye, sActiveCamController->unk_44 * distance, angle0, angle1);
        return;
    }
    BattleCam_StepSendOutTrack(arg0, arg1);
}
/* mkdraft:BattleCam_StepOrBlendSendOutTrack end */

/* mkdraft:BattleCam_InitSideOriginPreset begin */
// BattleCam_InitSideOriginPreset battle-camera setter; sibling of BattleCam_ApplyRawOffsetPreset (same store pairs).
// The Camera_ComputeEyeFromAngles first argument must be spelled arg0 + 0xB4, not sActiveCamController + 0x10
// (a different address: sActiveCamController = BattleCam_GetController(arg0) = arg0 + 0x64, so +0x10 is
// arg0 + 0x74): the target hoists `addiu a0, s0, 0xB4` out of arg0 across the
// multu/mflo pair, which only schedules when a0 is arg0-relative.
extern u8 sCamLockedFacingTransforms;
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *);
extern void BattleAnim_PrepareSoloActorForCamera(S1_unk_D_86002F34_00C *, ActivePokemon *);
extern void BattleCam_ComputeActorTargetPoint(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2, s32 arg3, s32 arg4);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);


void BattleCam_InitSideOriginPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2) {
    s16 angle;
    s16 side;
    BattleCameraPreset record;
    f32 speed;
    side = 1;
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareSoloActorForCamera(arg0, arg1);
    if (BattleScene_U16ArrayContains(arg1->unk_61F, (s32 *)&sCamLockedFacingTransforms, 8)) { angle = BattleActor_GetDefaultFacingAngle(arg1); } else { angle = arg1->displayObject.unk_01E.y; }
    if (angle < 0) { side = -1; }
    sActiveCamController->unk_44 = 0.0f;
    BattleCam_ComputeActorTargetPoint(arg0, arg1, angle, arg2, 1);
    record = Port_CameraPreset(arg2); // PORT: typed BE read (was sBattleCameraPresets + arg2 * 0x1C)
    sActiveCamController->unk_90 = record.pitch;
    sActiveCamController->unk_92 = (record.yaw * side) + angle;
    sActiveCamController->unk_74 *= record.distance;
    sActiveCamController->unk_88 = record.fovy;
    arg0->unk_24.fovy = 45.0f;
    sActiveCamController->unk_88 = 45.0f;
    speed = (f32)side * -150.0f;
    arg0->unk_60.at.x = speed;
    sActiveCamController->unk_50 = speed;
    arg0->unk_60.at.y = 20.0f;
    sActiveCamController->unk_54 = 20.0f;
    arg0->unk_60.at.z = 0.0f;
    sActiveCamController->unk_58 = 0.0f;
    sActiveCamController->unk_74 = 50.0f;
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye, sActiveCamController->unk_74, sActiveCamController->unk_90, (s32)sActiveCamController->unk_92);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_68, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
}
/* mkdraft:BattleCam_InitSideOriginPreset end */

extern s32 BattleAnim_StepToS16(s16 *, s16, s16);
extern void BattleAnim_ApproachF(u8 *, f32, f32);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);

void BattleCam_ApproachSwitchInOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5) {
    f32 target[3];
    f32 pos[3];
    f32 distance;
    s16 angle1;
    s16 angle0;

    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_StepToS16((s16 *)&sActiveCamController->unk_3C, -0xE38, (s16)arg5); // PORT: was *(s16 *)((u8 *)&arg5 + 2), the BE low half
    BattleAnim_ApproachF(&arg0->unk_60.at.y, arg3, sActiveCamController->unk_44 * arg4);
    sActiveCamController->unk_54 = arg0->unk_60.at.y;
    BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_44, 0.15f, 0.03f);
    Camera_ComputeEyeFromAngles((u8 *)&sActiveCamController->unk_50, (u8 *)target, arg2, sActiveCamController->unk_3C, sActiveCamController->unk_3E);
    Vec3f_SetComponentsDuplicate(pos, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
    Vec3f_CalculateDistanceAngles(pos, target, (f32 *)&distance, &angle0, &angle1);
    Camera_ComputeEyeFromAngles((u8 *)pos, &arg0->unk_60.eye, sActiveCamController->unk_44 * distance, angle0, angle1);
}

void BattleCam_ApproachElevatedOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, u8 *arg3) {
    f32 target[3];
    f32 pos[3];
    f32 distance;
    s16 angle1;
    s16 angle0;
    s32 pad[2]; // FAKE: unused; restores the original 0x50-byte frame.

    BattleAnim_StepToS16((s16 *)&arg2->unk_3C, 0xAAA, 100);
    BattleAnim_ApproachF((u8 *)&arg2->unk_44, 0.2f, 0.06f);
    Camera_ComputeEyeFromAngles(arg3, (u8 *)target, arg2->unk_40, arg2->unk_3C, arg2->unk_3E);
    Vec3f_SetComponentsDuplicate(pos, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
    Vec3f_CalculateDistanceAngles(pos, target, &distance, &angle0, &angle1);
    Camera_ComputeEyeFromAngles((u8 *)pos, &arg0->unk_60.eye, arg2->unk_44 * distance, angle0, angle1);
    if (arg0->unk_60.eye.y <= 5.0f) {
        arg0->unk_60.eye.y = 5.0f;
    }
}

extern u8 sCamLockedFacingTransforms;
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *);
extern void BattleCam_ComputeActorTargetPoint(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2, s32 arg3, s32 arg4);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleCam_ApplyPresetWithFaintHeight(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2) {
    s16 var_a2;
    s16 var_t6 = 1;
    BattleCameraPreset preset;

    sActiveCamController = BattleCam_GetController(arg0);
    if (BattleScene_U16ArrayContains(arg1->unk_61F, (s32 *)&sCamLockedFacingTransforms, 8) != 0) {
        var_a2 = (s16)BattleActor_GetDefaultFacingAngle(arg1);
    } else {
        var_a2 = arg1->displayObject.unk_01E.y;
    }
    if (var_a2 < 0) {
        var_t6 = -1;
    }
    sActiveCamController->unk_44 = 0.0f;
    BattleCam_ComputeActorTargetPoint(arg0, arg1, var_a2, arg2, 1);
    preset = Port_CameraPreset(arg2); // PORT: typed BE read (was sBattleCameraPresets + arg2 * 0x1C)
    sActiveCamController->unk_90 = preset.pitch;
    sActiveCamController->unk_92 = (preset.yaw * var_t6) + var_a2;
    sActiveCamController->unk_74 *= preset.distance;
    sActiveCamController->unk_88 = preset.fovy;
    if ((arg2 == 0x24) || (arg2 == 37) || (arg2 == 38)) { // PORT: records 37 / 38 (were sBattleCameraPresetWide37 / sBattleCameraPresetWide38)
        arg0->unk_24.fovy = 80.0f;
        sActiveCamController->unk_88 = 80.0f;
    } else {
        arg0->unk_24.fovy = 45.0f;
        sActiveCamController->unk_88 = 45.0f;
    }
    Camera_ComputeEyeFromAngles((u8 *)&sActiveCamController->unk_50, &arg0->unk_60.eye, sActiveCamController->unk_74, sActiveCamController->unk_90, (s32)sActiveCamController->unk_92);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_68, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
}

extern void BattleCam_ComputeActorTargetPoint(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2, s32 arg3, s32 arg4);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *);
void BattleCam_ApplyPresetDirect(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2) {
    s16 var_a2;
    s16 var_t6 = 1;
    BattleCameraPreset preset;

    sActiveCamController = BattleCam_GetController(arg0);
    if (BattleScene_U16ArrayContains(arg1->unk_61F, (s32 *)&sCamLockedFacingTransforms, 8) != 0) {
        var_a2 = (s16)BattleActor_GetDefaultFacingAngle(arg1);
    } else {
        var_a2 = arg1->displayObject.unk_01E.y;
    }
    if (var_a2 < 0) {
        var_t6 = -1;
    }
    sActiveCamController->unk_44 = 0.0f;
    BattleCam_ComputeActorTargetPoint(arg0, arg1, var_a2, arg2, 0);
    preset = Port_CameraPreset(arg2); // PORT: typed BE read (was sBattleCameraPresets + arg2 * 0x1C)
    sActiveCamController->unk_90 = preset.pitch;
    sActiveCamController->unk_92 = (preset.yaw * var_t6) + var_a2;
    sActiveCamController->unk_74 *= preset.distance;
    sActiveCamController->unk_88 = preset.fovy;
    if ((arg2 == 0x24) || (arg2 == 37) || (arg2 == 38)) { // PORT: records 37 / 38 (were sBattleCameraPresetWide37 / sBattleCameraPresetWide38)
        arg0->unk_24.fovy = 80.0f;
        sActiveCamController->unk_88 = 80.0f;
    } else {
        arg0->unk_24.fovy = 45.0f;
        sActiveCamController->unk_88 = 45.0f;
    }
    Camera_ComputeEyeFromAngles((u8 *)&sActiveCamController->unk_50, &arg0->unk_60.eye, sActiveCamController->unk_74, sActiveCamController->unk_90, (s32)sActiveCamController->unk_92);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_68, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
}

/* mkdraft:BattleCam_HoldCurrentEye begin */
extern u8 sCamLockedFacingTransforms;
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);


void BattleCam_HoldCurrentEye(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2) {
    s16 var_a2;

    sActiveCamController = BattleCam_GetController(arg0);
    var_a2 = arg1->unk_61F;
    if (BattleScene_U16ArrayContains(var_a2, (s32 *)&sCamLockedFacingTransforms, 8) != 0) {
        BattleActor_GetDefaultFacingAngle(arg1);
    } else {
        var_a2 = arg1->displayObject.unk_01E.y;
        // FAKE: self-assign keeps var_a2 live across the branch, which forces the sActiveCamController `la` temp into t0 on both paths
        var_a2 = var_a2;
    }
    sActiveCamController->unk_44 = 0.0f;
    arg0->unk_24.fovy = 45.0f;
    sActiveCamController->unk_88 = 45.0f;
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_68, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
}
/* mkdraft:BattleCam_HoldCurrentEye end */

extern u8 sCamLockedFacingTransforms;
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *);
extern void BattleCam_RotateVec3fXZ(f32 *arg0, f32 *arg1, s16 arg2);
extern void BattleActor_GetOffsetBoneAnchor(ActivePokemon *, void *, BattleCameraController *);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);

/* arg2 is an index into the 0x1C-byte camera parameter table at sBattleCameraPresets.
   The retail code reads it as a full word (lw at 0x48(sp), no sign extension),
   so the definition takes s32 even though callers pass an s16. */


void BattleCam_ApplyLiveAnchorPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2) {
    s16 var_s2;
    s16 var_t6 = 1;
    f32 sp30[3];
    BattleCameraPreset preset;

    sActiveCamController = BattleCam_GetController(arg0);
    if (BattleScene_U16ArrayContains(arg1->unk_61F, (s32 *)&sCamLockedFacingTransforms, 8) != 0) {
        var_s2 = (s16)BattleActor_GetDefaultFacingAngle(arg1);
    } else {
        var_s2 = arg1->displayObject.unk_01E.y;
    }
    sActiveCamController->unk_78 = 0.0f;
    if (var_s2 < 0) {
        var_t6 = -1;
    }
    sActiveCamController->unk_44 = 0.0f;
    sActiveCamController->unk_84 = arg1->unk_644;
    sActiveCamController->unk_80 = arg1->unk_640;
    sActiveCamController->unk_7C = arg1->unk_654;
    sActiveCamController->unk_74 = arg1->unk_64C;
    BattleCam_RotateVec3fXZ(sp30, (f32 *)&arg1->unk_634, var_s2);
    sp30[0] += arg1->displayObject.unk_024.x;
    sp30[2] += arg1->displayObject.unk_024.z;
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_5C, sp30[0],
                                 arg1->unk_638, sp30[2]);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_50, sp30[0],
                                 arg1->unk_638, sp30[2]);
    BattleActor_GetOffsetBoneAnchor((void *)arg1, sp30, sActiveCamController);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_5C, sp30[0], sp30[1], sp30[2]);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_50, sp30[0], sp30[1], sp30[2]);
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, sp30[0], sp30[1], sp30[2]);
    preset = Port_CameraPreset(arg2); // PORT: typed BE read (was sBattleCameraPresets + arg2 * 0x1C)
    sActiveCamController->unk_90 = preset.pitch;
    sActiveCamController->unk_92 = (preset.yaw * var_t6) + var_s2;
    sActiveCamController->unk_74 *= preset.distance;
    sActiveCamController->unk_88 = preset.fovy;
    arg0->unk_24.fovy = 45.0f;
    sActiveCamController->unk_88 = 45.0f;
    Camera_ComputeEyeFromAngles((u8 *)&sActiveCamController->unk_50, &arg0->unk_60.eye, sActiveCamController->unk_74,
                  sActiveCamController->unk_90, (s32)sActiveCamController->unk_92);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_68, arg0->unk_60.eye.x,
                                 arg0->unk_60.eye.y, arg0->unk_60.eye.z);
}

extern void BattleActor_GetOffsetBoneAnchor(ActivePokemon *, void *, BattleCameraController *);
extern void BattleAnim_ApproachF(u8 *, f32, f32);
void BattleAnim_UpdateCameraHeightTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    f32 position[3];
    f64 separation;
    f32 distance;
    s16 angle_x;
    s16 angle_y;
    sActiveCamController = BattleCam_GetController(arg0);
    BattleActor_GetOffsetBoneAnchor(arg1, position, sActiveCamController);
    Vec3f_CalculateDistanceAngles(position, (u8 *)&sActiveCamController->unk_50, &distance, &angle_x, &angle_y);
    separation = distance;
    if (sActiveCamController->unk_80 * 0.6 < separation) {
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, position[1], 0.3f);
    }
    arg0->unk_60.at.y = sActiveCamController->unk_60; // PORT: was *(f32 *)(arg0 + 184), the N64 offset of at.y (on a typed pointer)
}

void BattleCam_RaiseEyeToTargetHeight(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    extern void BattleAnim_ApproachF(u8 *, f32, f32);
    if (arg0->unk_60.at.y <= arg0->unk_60.eye.y) {
        return;
    }
    BattleAnim_ApproachF(&arg0->unk_60.eye.y, arg0->unk_60.at.y, 0.02f);
}

void BattleCam_DampenTargetHeight(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    f32 target[3];
    f32 pos[3]; // FAKE: unused; restores the original 0x50-byte frame.
    f32 distance;
    s16 angle0;
    s16 angle1;

    sActiveCamController = BattleCam_GetController(arg0);
    if (sActiveCamController->unk_60 <= 0.0f) {
        return;
    }
    BattleActor_GetOffsetBoneAnchor(arg1, target, sActiveCamController);
    Vec3f_CalculateDistanceAngles(target, (u8 *)&sActiveCamController->unk_50, &distance, &angle0, &angle1);
    if (sActiveCamController->unk_80 < distance) {
        Camera_ComputeEyeFromAngles((u8 *)target, (u8 *)&sActiveCamController->unk_5C, sActiveCamController->unk_84 * 0.9f * distance, angle0, angle1);
        arg0->unk_60.at.y = sActiveCamController->unk_60;
    }
}

/* mkdraft:BattleCam_TrackActorWithDeadzone begin */
extern void BattleActor_GetOffsetBoneAnchor(ActivePokemon *, void *, BattleCameraController *);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);


void BattleCam_TrackActorWithDeadzone(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    f32 target[3];
    f32 pos[3]; // FAKE: unused; restores the original 0x58-byte frame.
    f32 distance;
    f32 offset;
    s16 angle0;
    s16 angle1;

    offset = 0.0f;
    sActiveCamController = BattleCam_GetController(arg0);
    if (arg1->unk_7EA == 1) {
        BattleActor_GetOffsetBoneAnchor(arg1, target, sActiveCamController);
    } else {
        Vec3f_SetComponentsDuplicate(target, sActiveCamController->unk_50, sActiveCamController->unk_54, sActiveCamController->unk_58);
    }
    arg1->unk_7EA = 1;
    Vec3f_CalculateDistanceAngles(target, &arg0->unk_60.at, &distance, &angle0, &angle1);
    if (BattleScene_U16ArrayContains((u16)arg1->displayObject.modelId, (s32 *)&sCamDeadzoneSkipSpecies, 0x38) != 0) {
        return;
    }
    if (arg1->displayObject.modelId == 0xA1) {
        offset = 2.0f;
    }
    if (distance > sActiveCamController->unk_80) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.2f + offset, angle0, angle1);
    } else if (distance > sActiveCamController->unk_80 * 0.9f) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.3f + offset, angle0, angle1);
    } else if (distance > sActiveCamController->unk_80 * 0.8f) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.4f + offset, angle0, angle1);
    } else if (distance > sActiveCamController->unk_80 * 0.7f) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.5f + offset, angle0, angle1);
    } else if (distance > sActiveCamController->unk_80 * 0.6f) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.6f + offset, angle0, angle1);
    } else if (distance > sActiveCamController->unk_80 * 0.5f) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.7f + offset, angle0, angle1);
    } else if (distance > sActiveCamController->unk_80 * 0.4f) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.8f, angle0, angle1);
    } else if (distance > sActiveCamController->unk_80 * 0.3f) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.9f, angle0, angle1);
    } else if (distance > sActiveCamController->unk_80 * 0.2f) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.9f, angle0, angle1);
    } else if (distance > sActiveCamController->unk_80 * 0.1f) {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.9f, angle0, angle1);
    } else {
        Camera_ComputeEyeFromAngles((u8 *)target, &arg0->unk_60.at, distance * 0.9f, angle0, angle1);
    }
}
/* mkdraft:BattleCam_TrackActorWithDeadzone end */

void BattleAnim_AdjustCameraDistanceMild(BattleCameraController *arg0, f32 distance, s16 angle_x, s16 angle_y, u8 *origin, u8 *target) {
    if (distance > arg0->unk_80 * 1.5f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.68f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.4f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.71f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.3f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.72f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.2f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.73f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.1f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.74f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.0f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.75f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.9f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.76f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.8f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.78f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.7f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.80f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.6f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.86f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.5f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.95f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.4f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.99f, angle_x, angle_y);
    }
}

void BattleAnim_AdjustCameraDistanceLowerBands(BattleCameraController *arg0, f32 distance, s16 angle_x, s16 angle_y, u8 *origin, u8 *target) {
    if (distance > arg0->unk_80 * 1.6f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.6f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.5f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.75f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.4f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.85f, angle_x, angle_y);
    }
}

void BattleAnim_AdjustCameraDistanceStrong(BattleCameraController *arg0, f32 distance, s16 angle_x, s16 angle_y, u8 *origin, u8 *target) {
    if (distance > arg0->unk_80 * 1.5f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.3f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.4f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.41f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.3f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.42f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.2f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.43f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.1f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.44f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 1.0f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.45f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.9f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.56f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.8f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.58f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.7f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.6f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.6f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.66f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.5f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.75f, angle_x, angle_y);
    } else if (distance > arg0->unk_80 * 0.4f) {
        Camera_ComputeEyeFromAngles(origin, target, distance * 0.89f, angle_x, angle_y);
    }
}

void BattleAnim_AdjustCameraDistance(BattleCameraController *arg0, f32 distance, s16 pitch, s16 angle, u8 *from, u8 *to) {
    if (distance > arg0->unk_80 * 1.7f) {
        Camera_ComputeEyeFromAngles(from, to, distance * 0.6f, pitch, angle);
    } else if (distance > arg0->unk_80 * 1.6f) {
        Camera_ComputeEyeFromAngles(from, to, distance * 0.75f, pitch, angle);
    } else if (distance > arg0->unk_80 * 1.5f) {
        Camera_ComputeEyeFromAngles(from, to, distance * 0.85f, pitch, angle);
    }
}

/* mkdraft:BattleCam_TrackActorTarget begin */
extern void BattleAnim_ApproachF(u8 *, f32, f32);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern u8 *sActiveSnapshotPtr;
extern s32 BattleActor_GetSideIndex(ActivePokemon *);
extern void BattleActor_GetOffsetBoneAnchor(ActivePokemon *, void *, BattleCameraController *);
// Camera placement for the model behind arg0 (sActiveCamController = BattleCam_GetController(arg0)) during
// a move (arg1). Four early returns skip frames where the table entry selected by
// BattleActor_GetSideIndex(arg1) out of sActiveSnapshotPtr has 0x4 set at +0x12 or 0x20 at +0x10, where
// arg1->unk7F4 has 0x10 set, or where the arg1->unk34 timer is at or below 0.1.
//
// pos is filled by BattleActor_GetOffsetBoneAnchor on the first frame (arg1->unk7EA != 1) and from
// sActiveCamController->unk50/54/58 on later frames; arg1->unk7EA is then set to 1. Beyond
// unk80 of the model the target is arg0->unkB4 and Vec3f_CalculateDistanceAngles measures pos against
// it; otherwise the target is unk5C, Vec3f_CalculateDistanceAngles measures unk50 against it, and
// Camera_ComputeEyeFromAngles pulls target 0.9 of the way toward unk50. Both paths copy the target
// back into sActiveCamController->unk5C/unk64 and arg0->unkB4/unkBC.
//
// `height` is sActiveCamController->unk54 for move 0xE8 and in the near path, and the previous
// pos[1] otherwise. One of the BattleAnim_AdjustCameraDistance variants is picked from
// the |height - unk60| error against the unk80 distance bands, and
// BattleAnim_ApproachF(sActiveCamController + 0x60, height, rate) moves unk60 by that fraction.
//
// The arg1->unk1A move table: 0xE8, 0x24 and 0xE2 use AdjustCameraDistanceLowerBands,
// 0x57, 0x9C, 0x49 and 0x71 use AdjustCameraDistanceStrong, 0x9B uses
// AdjustCameraDistance (and the 1.2f/1.1f rate pair), everything else
// AdjustCameraDistanceMild.


void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1)
{
  f32 pos[3];
  f32 target[3];
  f32 height;
  f32 distance;
  s16 angle0;
  s16 angle1;
  f32 var_fv0;
  sActiveCamController = BattleCam_GetController(arg0);
  if ((*((u16 *) (((u8 *) ((u8 (*)[0x10]) sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg1)]) + 0x12))) & 4)
  {
    return;
  }
  if (((arg1->unk_7F4)) & 0x10)
  {
    return;
  }
  if ((*((u16 *) (((u8 *) ((u8 (*)[0x10]) sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg1)]) + 0x10))) == 0x20)
  {
    return;
  }
  if (((arg1->displayObject.unk_030.y)) <= 0.1f)
  {
    return;
  }
  {
    if (((arg1->unk_7EA)) == 1)
    {
      BattleActor_GetOffsetBoneAnchor(arg1, pos, sActiveCamController);
    }
    else
    {
      Vec3f_SetComponentsDuplicate(pos, sActiveCamController->unk_50, sActiveCamController->unk_54, sActiveCamController->unk_58);
    }
    (arg1->unk_7EA) = 1;
    Vec3f_CalculateDistanceAngles(pos, (u8 *)&sActiveCamController->unk_50, &distance, &angle0, &angle1);
    if (sActiveCamController->unk_80 < distance)
    {
      Vec3f_CalculateDistanceAngles(pos, &arg0->unk_60.at, &distance, &angle0, &angle1);
      if (((arg1->displayObject.modelId)) == 0xE8)
      {
        var_fv0 = sActiveCamController->unk_54;
        height = var_fv0;
      }
      else
      {
        height = pos[1];
        var_fv0 = sActiveCamController->unk_54;
      }
      pos[1] = var_fv0;
      Vec3f_SetComponentsDuplicate(target, sActiveCamController->unk_5C, pos[1], sActiveCamController->unk_64);
      if (((arg1->displayObject.modelId)) == 0xE8)
      {
        BattleAnim_AdjustCameraDistanceLowerBands(sActiveCamController, distance, angle0, angle1, (u8 *) pos, (u8 *) target);
      }
      else
        if (((arg1->displayObject.modelId)) == 0x24)
      {
        BattleAnim_AdjustCameraDistanceLowerBands(sActiveCamController, distance, angle0, angle1, (u8 *) pos, (u8 *) target);
      }
      else
        if (((arg1->displayObject.modelId)) == 0x57)
      {
        BattleAnim_AdjustCameraDistanceStrong(sActiveCamController, distance, angle0, angle1, (u8 *) pos, (u8 *) target);
      }
      else
        if (((arg1->displayObject.modelId)) == 0x9C)
      {
        BattleAnim_AdjustCameraDistanceStrong(sActiveCamController, distance, angle0, angle1, (u8 *) pos, (u8 *) target);
      }
      else
        if (((arg1->displayObject.modelId)) == 0x49)
      {
        BattleAnim_AdjustCameraDistanceStrong(sActiveCamController, distance, angle0, angle1, (u8 *) pos, (u8 *) target);
      }
      else
        if (((arg1->displayObject.modelId)) == 0xE2)
      {
        BattleAnim_AdjustCameraDistanceLowerBands(sActiveCamController, distance, angle0, angle1, (u8 *) pos, (u8 *) target);
      }
      else
        if (((arg1->displayObject.modelId)) == 0x9B)
      {
        BattleAnim_AdjustCameraDistance(sActiveCamController, distance, angle0, angle1, (u8 *) pos, (u8 *) target);
      }
      else
        if (((arg1->displayObject.modelId)) == 0x71)
      {
        BattleAnim_AdjustCameraDistanceStrong(sActiveCamController, distance, angle0, angle1, (u8 *) pos, (u8 *) target);
      }
      else
      {
        BattleAnim_AdjustCameraDistanceMild(sActiveCamController, distance, angle0, angle1, (u8 *) pos, (u8 *) target);
      }
      sActiveCamController->unk_5C = target[0];
      arg0->unk_60.at.x = sActiveCamController->unk_5C;
      sActiveCamController->unk_64 = target[2];
      arg0->unk_60.at.z = sActiveCamController->unk_64;
      distance = height - sActiveCamController->unk_60;
      if (distance < 0.0f)
      {
        distance *= -1.0f;
      }
      if (((arg1->displayObject.modelId)) == 0x9B)
      {
        if ((sActiveCamController->unk_80 * 1.2f) < distance)
        {
          BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, height, 0.05f);
        }
        else
          if ((sActiveCamController->unk_80 * 1.1f) < distance)
        {
          BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, height, 0.04f);
        }
      }
      else
        if (sActiveCamController->unk_80 < distance)
      {
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, height, 0.18f);
      }
      else
        if ((sActiveCamController->unk_80 * 0.9f) < distance)
      {
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, height, 0.15f);
      }
      else
        if ((sActiveCamController->unk_80 * 0.8f) < distance)
      {
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, height, 0.13f);
      }
      else
        if ((sActiveCamController->unk_80 * 0.7f) < distance)
      {
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, height, 0.1f);
      }
      else
        if ((sActiveCamController->unk_80 * 0.6f) < distance)
      {
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, height, 0.08f);
      }
      else
        if ((sActiveCamController->unk_80 * 0.5f) < distance)
      {
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, height, 0.06f);
      }
      arg0->unk_60.at.y = sActiveCamController->unk_60;
      return;
    }
    Vec3f_CalculateDistanceAngles((u8 *)&sActiveCamController->unk_50, (u8 *)&sActiveCamController->unk_5C, &distance, &angle0, &angle1);
    var_fv0 = sActiveCamController->unk_54;
    height = sActiveCamController->unk_54;
    Vec3f_SetComponentsDuplicate(target, sActiveCamController->unk_5C, var_fv0, sActiveCamController->unk_64);
    Camera_ComputeEyeFromAngles((u8 *)&sActiveCamController->unk_50, (u8 *) target, distance * 0.9f, angle0, angle1);
    sActiveCamController->unk_5C = target[0];
    arg0->unk_60.at.x = sActiveCamController->unk_5C;
    sActiveCamController->unk_64 = target[2];
    arg0->unk_60.at.z = sActiveCamController->unk_64;
    BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_60, height, 0.15f);
    arg0->unk_60.at.y = sActiveCamController->unk_60;
  }
}
/* mkdraft:BattleCam_TrackActorTarget end */

extern void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
extern void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern u8 sCamLockedFacingTransforms;
s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *arg0);
void BattleCam_UpdateOrbitAroundTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    s16 var_a3;

    sActiveCamController = BattleCam_GetController(arg0);
    if (BattleScene_U16ArrayContains((arg1->unk_61F), &sCamLockedFacingTransforms, 8) != 0) {
        if ((arg1->unk_61F) == 4) {
            BattleCam_TrackActorTarget(arg0, arg1);
        }
        var_a3 = BattleActor_GetDefaultFacingAngle(arg1);
    } else {
        var_a3 = (arg1->displayObject.unk_01E.y);
    }
    BattleCam_LoadOrbitPreset(arg0, arg1, sActiveCamController, var_a3);
    BattleCam_ApproachPresetOrbitEye(arg0, arg1, sActiveCamController, &arg0->unk_60.at);
}

extern void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *arg0);
void BattleCam_UpdateOrbitAroundAnchor(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    s16 var_a3;

    sActiveCamController = BattleCam_GetController(arg0);
    if (BattleScene_U16ArrayContains((arg1->unk_61F), &sCamLockedFacingTransforms, 8) != 0) {
        var_a3 = BattleActor_GetDefaultFacingAngle(arg1);
    } else {
        var_a3 = (arg1->displayObject.unk_01E.y);
    }
    BattleCam_LoadOrbitPreset(arg0, arg1, sActiveCamController, var_a3);
    BattleCam_ApproachPresetOrbitEye(arg0, arg1, sActiveCamController, (u8 *)&sActiveCamController->unk_50);
}

s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern u8 *sActiveSnapshotPtr;
s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *arg0);
void BattleCam_UpdateOrbitUnlessCommand17(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    s16 var_a3;

    sActiveCamController = BattleCam_GetController(arg0);
    if ((*(u16 *)((u8 *)(sActiveSnapshotPtr) + (4))) != 0x11) {
        if (BattleScene_U16ArrayContains((arg1->unk_61F), &sCamLockedFacingTransforms, 8) != 0) {
            var_a3 = BattleActor_GetDefaultFacingAngle(arg1);
        } else {
            var_a3 = (arg1->displayObject.unk_01E.y);
        }
        BattleCam_LoadOrbitPreset(arg0, arg1, sActiveCamController, var_a3);
        BattleCam_ApproachPresetOrbitEye(arg0, arg1, sActiveCamController, (u8 *)&sActiveCamController->unk_50);
    }
}

void BattleCam_UpdateOrbitFromSideFacing(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleCam_LoadOrbitPreset(arg0, arg1, sActiveCamController, (s16) (BattleActor_GetSideSign(arg1) << 0xE));
    BattleCam_ApproachPresetOrbitEye(arg0, arg1, sActiveCamController, (u8 *)&sActiveCamController->unk_50);
}

/* mkdraft:BattleCam_SetSpeciesCloseUpShot begin */
extern f32 D_80087E50[];
extern f32 D_80088E50[];
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void BattleAnim_PrepareSoloActorForCamera(S1_unk_D_86002F34_00C *, ActivePokemon *);


void BattleCam_SetSpeciesCloseUpShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    f32 sp44;
    f32 sp40;
    f32 zf; // FAKE: 4th Vec3f argument kept in a named local; diff score 20 when inlined into the call
    f32 sp38;
    s16 sp36;
    s16 sp34; // FAKE: the s16 assignment truncates BattleActor_GetSideSign's product in place; diff score 368 with an s32 local

    BattleAnim_PrepareSoloActorForCamera(arg0, arg1);
    arg0->unk_24.fovy = 80.0f;
    // ROM 0x8410E930 / 0x8410E984 use lhu for the rotation-table index.
    sp44 = *(f32 *)(arg1->unk_678 + 4) + arg1->displayObject.unk_024.y;
    sp40 = (arg1->displayObject.unk_024.x + (*(f32 *)(arg1->unk_678) * (f32)BattleActor_GetSideSign(arg1) * D_80088E50[(u16)arg1->displayObject.unk_01E.y >> 4])) - (*(f32 *)(arg1->unk_678 + 8) * D_80087E50[(u16)arg1->displayObject.unk_01E.y >> 4]);
    zf = (arg1->displayObject.unk_024.z + (*(f32 *)(arg1->unk_678) * (f32)BattleActor_GetSideSign(arg1) * D_80087E50[(u16)arg1->displayObject.unk_01E.y >> 4])) + (*(f32 *)(arg1->unk_678 + 8) * D_80088E50[(u16)arg1->displayObject.unk_01E.y >> 4]);
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, sp40, sp44, zf);
    sp38 = *(f32 *)(arg1->unk_678 + 0xC);
    sp36 = *(s16 *)(arg1->unk_678 + 0x10);
    sp34 = *(s16 *)(arg1->unk_678 + 0x12) * BattleActor_GetSideSign(arg1);
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye, sp38, sp36, sp34);
}
/* mkdraft:BattleCam_SetSpeciesCloseUpShot end */

void BattleCam_InitArenaOverviewPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2) {
    BattleCameraPreset entry;
    f32 *pos;
    u8 *eye;
    f32 **pp;

    eye = &arg0->unk_60.at; // FAKE
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareArenaActorsForCamera(arg0, arg1);
    sActiveCamController->unk_44 = 0.0f;
    entry = Port_CameraPreset(arg2 - 5); // PORT: typed BE read (the decomp spelled it sArenaOverviewCamPresets + arg2 * 0x1C, 5 records before sBattleCameraPresets)
    sActiveCamController->unk_90 = entry.pitch;
    sActiveCamController->unk_92 = entry.yaw;
    sActiveCamController->unk_74 = entry.distance * 50.0f;
    arg0->unk_24.fovy = sActiveCamController->unk_88 = entry.fovy;
    pos = (f32 *)eye;
    Vec3f_SetComponentsDuplicate(pos, 0.0f, 40.0f, 0.0f);
    Camera_ComputeEyeFromAngles((u8 *)pos, &arg0->unk_60.eye, sActiveCamController->unk_74, sActiveCamController->unk_90, sActiveCamController->unk_92);
    pp = &pos; // FAKE
}

extern s32 Display_GetRefreshRate(void);
extern void BattleAnim_ApproachF(u8 *, f32, f32);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);

// PORT: an old-style definition with implicit int parameters (arg0 is the camera); the step that calls it,
// BattleCam_UpdateArenaOverviewOrbit, passed its own camera and context through in a0/a1.
f32 BattleCam_StepArenaOverviewOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    BattleCameraPreset preset;
    f32 target[3];
    f32 pos[3];
    f32 distance;
    s16 angle1;
    s16 angle0;

    sActiveCamController = BattleCam_GetController(arg0);
    preset = Port_CameraPreset(sActiveCamController->unk_98 - 5); // PORT: typed BE read (was ((unk_D_841844D0 *)sArenaOverviewCamPresets)[unk_98])
    sActiveCamController->unk_3C = preset.orbitPitch;
    sActiveCamController->unk_3E = preset.orbitYaw;
    sActiveCamController->unk_40 = preset.orbitDistance * 50.0f;
    if (Display_GetRefreshRate() == 0x32) {
        sActiveCamController->unk_4C = preset.unk_14 * 1.1f;
        sActiveCamController->unk_48 = preset.unk_18 * 1.3f;
    } else {
        sActiveCamController->unk_4C = preset.unk_14;
        sActiveCamController->unk_48 = preset.unk_18;
    }
    BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_44, sActiveCamController->unk_4C, sActiveCamController->unk_48);
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, (u8 *)target, sActiveCamController->unk_40, sActiveCamController->unk_3C, sActiveCamController->unk_3E);
    Vec3f_SetComponentsDuplicate(pos, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
    Vec3f_CalculateDistanceAngles(pos, target, &distance, &angle0, &angle1);
    Camera_ComputeEyeFromAngles((u8 *)pos, &arg0->unk_60.eye, sActiveCamController->unk_44 * distance, angle0, angle1);
    return distance;
}

extern void BattleSnapshot_SetDuration(s32);
extern s32 sActiveCamStageIndex;
void BattleCam_UpdateArenaOverviewOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) { // PORT: a camera step; was (void)
    if (BattleCam_StepArenaOverviewOrbit(arg0, arg1) <= 1.75f) { // PORT: was PORT_MISSING_ARG twice (a0/a1 passed through)
        BattleSnapshot_SetDuration(0);
        sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
    }
}

extern u8 *sActiveSnapshotPtr;
extern void BattleCam_RotateVec3fXZ(f32 *arg0, f32 *arg1, s16 arg2);
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *);
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);

// Aims the battle camera arg0 at the model obj = BattleActor_GetOpponent(arg1) of the
// actor arg1. arg0 is a S1_unk_D_86002F34_00C camera: 0xA8 is unk_60.eye and
// 0xB4 is unk_60.at (0x60 + 0x48/0x54), while 0x2C is unk_24.fovy, here set to
// 35 through sActiveCamController + 0x88, the fov target that BattleAnim_ApproachF steps 0x2C
// toward.
//@include/229E0.h
// The eye is arg1's offset 0x634 rotated about Y by arg1's 0x20
// (BattleCam_RotateVec3fXZ), with x replaced by BattleActor_GetSideSign(arg1) * -160, z cleared,
// and y taken from arg1's height offset 0x638. The at point reuses that
// rotation with obj's 0x20 and adds obj's 0x24/0x2C. Its height depends on
// dist = (arg1 0x28 + 0x638) - (obj 0x28 + 0x638), where obj's height is 0 when
// the sActiveSnapshotPtr record's +0x12 bit 4 is set:
//   dist <= -20: arg1 0x28 - 0x638 clamped to 10 is written to arg0 + 0xB4, and
//                the camera height is obj 0x28 + 0x638 - 0x650 plus 10% of 0x638;
//   dist >=  20: arg1 0x28 + 150% of 0x638 goes to arg0 + 0xB4, and the camera
//                height is obj 0x28 + 0x638 - 0x650 minus 10% of 0x638, plus 70%
//                of 0x638 when arg1's 0x1A is 0xD0;
//   otherwise:   obj 0x28 + 0x638 - 0x650 supplies both; BattleAnim_UpdateFlyAscentMotion bounds
//                0x28 against 0x650, which is obj's base height.
//@src/fragments/79/fragment79_38EFE0.c
// A set bit 4 forces the camera height to 10. The final point is copied to the
// camera state at sActiveCamController + 0x50, and Vec3f_CalculateDistanceAngles writes its distance and
// two rotation angles from the eye into that state at 0x40, 0x3C and 0x3E.


void BattleCam_SetupOverShoulderShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2) {
    f32 vec[3];
    ActivePokemon *obj;
    f32 y1;
    f32 pad_48; // FAKE: unused local; the three pad_* declarations give retail's slots vec 0x54, y1 0x4C, y2 0x40; diff score 369 without this one.
    f32 pad_44; // FAKE: unused local; diff score 369 without it.
    f32 y2;
    f32 dist;
    s32 index;
    f32 pad_34; // FAKE: unused local; diff score 377 without it.

    obj = BattleActor_GetOpponent(arg1);
    sActiveCamController = BattleCam_GetController(arg0);
    sActiveCamController->unk_88 = 35.0f;
    arg0->unk_24.fovy = sActiveCamController->unk_88;
    sActiveCamController->unk_44 = 0.0f;
    BattleCam_RotateVec3fXZ(vec, (f32 *)&arg1->unk_634, arg1->displayObject.unk_01E.y);
    vec[0] = BattleActor_GetSideSign(arg1) * -160.0f;
    vec[2] = 0.0f;
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.eye.x, vec[0], arg1->unk_638, 0.0f);
    BattleCam_RotateVec3fXZ(vec, (f32 *)&arg1->unk_634, obj->displayObject.unk_01E.y);
    vec[0] += obj->displayObject.unk_024.x;
    vec[2] += obj->displayObject.unk_024.z;
    y1 = arg1->displayObject.unk_024.y + arg1->unk_638;
    y2 = obj->displayObject.unk_024.y + obj->unk_638;
    index = BattleActor_GetSideIndex(obj);
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) != 0) {
        y2 = 0.0f;
    }
    dist = y1 - y2;
    if (dist <= -20.0f) {
        vec[1] = arg1->displayObject.unk_024.y - arg1->unk_638;
        if (vec[1] < 10.0f) {
            vec[1] = 10.0f;
        }
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, vec[0], vec[1], vec[2]);
        // FAKE: the multiplied height offset is written first; diff score 10 with the sum first.
        vec[1] = obj->unk_638 * 0.1f + (obj->unk_638 + obj->displayObject.unk_024.y);
        vec[1] = vec[1] - obj->unk_650;
    } else if (dist >= 20.0f) {
        vec[1] = arg1->unk_638 * 1.5f + arg1->displayObject.unk_024.y;
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, vec[0], vec[1], vec[2]);
        vec[1] = (obj->displayObject.unk_024.y + obj->unk_638) - obj->unk_638 * 0.1f - obj->unk_650;
        if (arg1->displayObject.modelId == 0xD0) {
            vec[1] = vec[1] + obj->unk_638 * 0.7f;
        }
    } else {
        // FAKE: obj's height offset is added before its height; diff score 15 the other way around.
        vec[1] = obj->unk_638 + obj->displayObject.unk_024.y;
        vec[1] = vec[1] - obj->unk_650;
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, vec[0], vec[1], vec[2]);
    }
    index = BattleActor_GetSideIndex(obj);
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) != 0) {
        vec[1] = 10.0f;
    }
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_50, vec[0], vec[1], vec[2]);
    Vec3f_CalculateDistanceAngles(&arg0->unk_60.eye, vec, (f32 *)&sActiveCamController->unk_40, (s16 *)&sActiveCamController->unk_3C,
                  (s16 *)&sActiveCamController->unk_3E);
}

void BattleCam_UpdateOverShoulderPan(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    f32 distance;

    sActiveCamController = BattleCam_GetController(arg0);
    // FAKE: empty test of distance before it is assigned grows the stack frame; diff score 42 without it.
    // PORT: decomp FAKE dropped: it reads an uninitialised local (UB; clang may compile the path into a trap)
    BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_44, 0.3f, 0.005f);
    BattleAnim_ApproachF(&arg0->unk_60.at.y, sActiveCamController->unk_54, sActiveCamController->unk_44);
    distance = arg0->unk_60.at.y - sActiveCamController->unk_54;
    if ((*(u16 *)(sActiveSnapshotPtr + 6) < 41) && (distance < 0.1)) {
        BattleSnapshot_SetDuration(0);
        sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
    }
}

extern void BattleCam_RotateVec3fXZ(f32 *arg0, f32 *arg1, s16 arg2);
extern void BattleActor_GetOffsetBoneAnchor(ActivePokemon *, void *, BattleCameraController *);
extern s32 sActiveCamStageIndex;
extern u8 * sActiveSnapshotPtr;
void BattleCam_InitTurnStartFocus(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    f32 sp3C[3];
    f32 sp30[3];
    f32 sp24[3];
    s32 index;

    sActiveCamController = BattleCam_GetController(arg0);
    sActiveCamController->unk_94 = 0;
    sActiveCamController->unk_A2 = 0;
    index = BattleActor_GetSideIndex(arg1);
    if (*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x10) == 0x20) {
        sActiveCamController->unk_98 = 0x26;
    } else {
        sActiveCamController->unk_98 = 0x24;
    }
    sActiveCamController->unk_44 = 0.0f;
    sActiveCamController->unk_48 = 0.0f;
    sActiveCamController->unk_84 = arg1->unk_644;
    sActiveCamController->unk_80 = arg1->unk_640;
    sActiveCamController->unk_7C = arg1->unk_654;
    sActiveCamController->unk_74 = arg1->unk_64C;
    sActiveCamController->unk_78 = 0.0f;
    BattleCam_RotateVec3fXZ(sp3C, &arg1->unk_634, arg1->displayObject.unk_01E.y);
    sp3C[0] += arg1->displayObject.unk_024.x;
    sp3C[2] += arg1->displayObject.unk_024.z;
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_5C, sp3C[0], arg1->unk_638, sp3C[2]);
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_50, sp3C[0], arg1->unk_638, sp3C[2]);
    index = BattleActor_GetSideIndex(arg1);
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 2) != 0) {
        BattleActor_GetOffsetBoneAnchor(arg1, sp30, sActiveCamController);
        Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_5C, sp3C[0], sp30[1], sp3C[2]);
        Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_50, sp3C[0], sp30[1], sp3C[2]);
    }
    index = BattleActor_GetSideIndex(arg1);
    if (((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) != 0) ||
        ((arg1->unk_7F4 & 0x10) != 0)) {
        sActiveCamController->unk_60 = 30.0f;
        sActiveCamController->unk_54 = 30.0f;
    }
    Vec3f_SetComponentsDuplicate((f32 *)&sActiveCamController->unk_68, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
    sActiveCamController->unk_88 = 80.0f;
}

/* mkdraft:BattleCam_UpdateTurnStartFocus begin */
extern s32 Display_GetRefreshRate();

// sp40 receives the three floats Vec3f_SetComponentsDuplicate writes, and its 12-byte
// home is what places sp4C at sp+0x4C; sp4C is only reached through its address.


void BattleCam_UpdateTurnStartFocus(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    s16 temp_a0;
    u8 *sp28;
    f32 sp4C[3]; // PORT: the eye target, a Vec3f (was s32: Camera_ComputeEyeFromAngles wrote 12 bytes over the locals)
    f32 sp40[3];
    s32 sp3C;
    s16 sp3A;
    s16 sp38;
    s16 temp_v0_2;
    s16 sp34;
    s16 sp36;

    sp34 = 1;
    sActiveCamController = BattleCam_GetController(arg0);
    temp_a0 = sActiveCamController->unk_A2;
    switch (temp_a0) {
    case 0:
        BattleAnim_ApproachF(&arg0->unk_24.fovy, sActiveCamController->unk_88, 0.02f);
        temp_v0_2 = arg1->displayObject.unk_01E.y;
        if (temp_v0_2 < 0) {
            sp34 = -1;
        }
        sp36 = temp_v0_2;
        BattleAnim_ApproachF((u8 *)&sActiveCamController->unk_44, sActiveCamController->unk_4C, sActiveCamController->unk_48);
        sp28 = &arg0->unk_60.at;
        Vec3f_CalculateDistanceAngles((u8 *)&sActiveCamController->unk_50, sp28, &sp3C, &sp38, &sp3A);
        Vec3f_SetComponentsDuplicate(sp40, arg0->unk_60.at.x, arg0->unk_60.at.y, arg0->unk_60.at.z);
        Vec3f_CalculateDistanceAngles(sp40, (u8 *)&sActiveCamController->unk_50, &sp3C, &sp38, &sp3A);
        Camera_ComputeEyeFromAngles((u8 *)sp40, sp28, *(f32 *)&sp3C * sActiveCamController->unk_44, sp38, (s32)sp3A);
        BattleCam_LoadOrbitPreset(arg0, arg1, sActiveCamController, sp36);
        if (Display_GetRefreshRate() == 0x32) {
            sActiveCamController->unk_48 *= 1.3f;
        }
        if (((u16 (*)[8])(sActiveSnapshotPtr + 0x12))[BattleActor_GetSideIndex(arg1)][0] & 2) {
            sActiveCamController->unk_40 *= 1.3f;
            sActiveCamController->unk_3E = sp34 * 0x1555;
        }
        Camera_ComputeEyeFromAngles((u8 *)&sActiveCamController->unk_50, sp4C, sActiveCamController->unk_40, sActiveCamController->unk_3C, sActiveCamController->unk_3E);
        Vec3f_SetComponentsDuplicate(sp40, arg0->unk_60.eye.x, arg0->unk_60.eye.y, arg0->unk_60.eye.z);
        Vec3f_CalculateDistanceAngles(sp40, sp4C, &sp3C, &sp38, &sp3A);
        Camera_ComputeEyeFromAngles((u8 *)sp40, &arg0->unk_60.eye, *(f32 *)&sp3C * sActiveCamController->unk_44, sp38, (s32)sp3A);
        if (*(f32 *)&sp3C <= 1.75f) {
            sActiveCamController->unk_A2 = 1;
        }
        sActiveCamController->unk_94 = 0;
        break;
    case 1:
        sActiveCamController->unk_94 = sActiveCamController->unk_94 + 1;
        if (sActiveCamController->unk_94 == 0x14) {
            BattleSnapshot_SetDuration(0);
            sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
        }
        break;
    }
}
/* mkdraft:BattleCam_UpdateTurnStartFocus end */

extern s32 sActiveCamStageIndex;
void BattleCam_CaptureEyeToTargetAngles(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    BattleCameraController *temp_v0;
    temp_v0 = BattleCam_GetController(arg0);
    sActiveCamController = temp_v0;
    Vec3f_CalculateDistanceAngles(&arg0->unk_60.eye, &arg0->unk_60.at, (f32 *)&sActiveCamController->unk_74, (s16 *)&sActiveCamController->unk_90, (s16 *)&sActiveCamController->unk_92);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

void BattleCam_PanTargetToNegativePi(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    extern s32 BattleAnim_StepToS16(s16 *, s16, s16);
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_StepToS16((s16 *)&sActiveCamController->unk_92, -0x8000, 0x71C);
    Camera_ComputeEyeFromAngles(&arg0->unk_60.eye, &arg0->unk_60.at,
        sActiveCamController->unk_74,
        sActiveCamController->unk_90,
        (s32)sActiveCamController->unk_92);
}

extern s32 sActiveCamStageIndex;
void BattleCam_CaptureAndOffsetRotationY(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    Vec3f_CalculateDistanceAngles(&arg0->unk_60.eye, &arg0->unk_60.at, (f32 *)&sActiveCamController->unk_74, (s16 *)&sActiveCamController->unk_90, (s16 *)&sActiveCamController->unk_92);
    sActiveCamController->unk_92 += 0x5555;
    Camera_ComputeEyeFromAngles(&arg0->unk_60.eye, &arg0->unk_60.at, sActiveCamController->unk_74, sActiveCamController->unk_90, (s32)sActiveCamController->unk_92);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

void BattleCam_PanTargetToQuarterTurn(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    extern s32 BattleAnim_StepToS16(s16 *, s16, s16);
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_StepToS16((s16 *)&sActiveCamController->unk_92, 0x4000, 0x71C);
    Camera_ComputeEyeFromAngles(&arg0->unk_60.eye, &arg0->unk_60.at,
        sActiveCamController->unk_74,
        sActiveCamController->unk_90,
        (s32)sActiveCamController->unk_92);
}

void BattleCam_InitHorizontalSplitView(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    extern s32 sActiveCamStageIndex;
    extern BattleCameraController *BattleCam_GetController(S1_unk_D_86002F34_00C *arg0);
    extern void BattleCam_EnableHorizontalSplit(void);

    sActiveCamController = BattleCam_GetController(arg0);
    arg0->unk_24.fovy = 30.0f;
    if (sActiveCamController == sMainCamController) {
        BattleCam_EnableHorizontalSplit();
    }
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

void BattleCam_SetSplitSideEyePreset(S1_unk_D_86002F34_00C *arg0, f32 arg1) {
    BattleCameraController *value;

    value = sActiveCamController = BattleCam_GetController(arg0);
    // FAKE: the multiply by one keeps 30.0f out of the register the later calls reuse;
    // diff score 255 without it.
    arg0->unk_24.fovy = 30.0f * 1.0f;
    Vec3f_SetComponentsDuplicate(&sActiveCamController->camera->unk_60.at.x, 0.0f, 30.0f, 0.0f);
    if (sActiveCamController == sMainCamController) {
        // FAKE: reloading through value selects $v1; diff score 30 without it.
        value = sActiveCamController;
        Vec3f_SetComponentsDuplicate(&value->camera->unk_60.eye.x, 100.0f, 30.0f, 0.0f);
    } else {
        Vec3f_SetComponentsDuplicate(&sActiveCamController->camera->unk_60.eye.x, -100.0f, 30.0f, 0.0f);
    }
}


void BattleAnim_ModelDispatch_162(S1_unk_D_86002F34_00C *arg0, s32 arg1) {}

void BattleAnim_ModelDispatch_163(S1_unk_D_86002F34_00C *arg0, s32 arg1) {}

// PORT: BattleCam_ApplyPresetWithFaintHeight is declared by the port (merge)
extern s32 sActiveCamStageIndex;
void BattleCam_InitBattleEndWideShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    if (arg1->displayObject.modelId == 0x5F) {
        sActiveCamController->unk_98 = 0x23;
    } else if (arg1->displayObject.modelId == 0xF9) {
        sActiveCamController->unk_98 = 0x23;
    } else {
        sActiveCamController->unk_98 = 0x22;
    }
    BattleCam_ApplyPresetWithFaintHeight(arg0, arg1, sActiveCamController->unk_98);
    arg0->unk_24.fovy = 70.0f;
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleAnim_ApproachF(u8 *, f32, f32);
extern void BattleCam_UpdateOrbitAroundAnchor(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateBattleEndZoomOut(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_ApproachF((u8 *)&arg0->unk_24.fovy, 45.0f, 0.02f); // PORT: was arg0 + 0x2C, the N64 offset (on a typed pointer)
    BattleCam_UpdateOrbitAroundAnchor(arg0, arg1);
}

extern void BattleAnim_PrepareBothActorsForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38FB60.c
extern s32 sActiveCamStageIndex;
extern u8 * sActiveSnapshotPtr;
void BattleCam_SetFixedArenaWideShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    arg0->unk_24.fovy = 45.0f;
    BattleAnim_PrepareBothActorsForCamera(arg0, arg1);
    sActiveCamController->unk_90 = 0x222;
    sActiveCamController->unk_92 = 0;
    sActiveCamController->unk_74 = 500.0f;
    if ((*(u16 *)(sActiveSnapshotPtr + 0x12) & 2) != 0 || (*(u16 *)(sActiveSnapshotPtr + 0x22) & 2) != 0) {
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, 0.0f, 180.0f, 0.0f);
    } else {
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, 0.0f, 40.0f, 0.0f);
    }
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.eye.x, -323.0f, 394.0f, 268.0f);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern u8 *sActiveSnapshotPtr;
extern s32 sActiveCamStageIndex;
extern void BattleAnim_PrepareBothActorsForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38FB60.c
extern f32 *Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleCam_InitLowArenaOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    arg0->unk_24.fovy = 45.0f;
    BattleAnim_PrepareBothActorsForCamera(arg0, arg1);
    sActiveCamController->unk_90 = 0x222;
    sActiveCamController->unk_92 = 0;
    sActiveCamController->unk_74 = 500.0f;
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + 0x12) & 2) || (*(u16 *)((u8 *)sActiveSnapshotPtr + 0x22) & 2)) {
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, 0.0f, 180.0f, 0.0f);
        sActiveCamController->unk_90 = (s16)-0x888;
    } else {
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, 0.0f, 40.0f, 0.0f);
    }
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye,
        sActiveCamController->unk_74,
        sActiveCamController->unk_90,
        (s32)sActiveCamController->unk_92);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

void BattleCam_UpdateLowArenaOrbit(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    BattleCameraController *temp_v0;

    temp_v0 = BattleCam_GetController(arg0);
    sActiveCamController = temp_v0;
    (temp_v0->unk_92) = (s16) ((temp_v0->unk_92) + 0xE8);
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye, (sActiveCamController->unk_74), (sActiveCamController->unk_90), (s32) (sActiveCamController->unk_92));
    if ((f64) arg0->unk_60.eye.y <= 10.0) {
        arg0->unk_60.eye.y = 10.0f;
    }
}

void BattleCam_InitHighArenaOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    arg0->unk_24.fovy = 45.0f;
    BattleAnim_PrepareBothActorsForCamera(arg0, arg1);
    sActiveCamController->unk_90 = 0x1C70;
    sActiveCamController->unk_92 = 0;
    sActiveCamController->unk_74 = 550.0f;
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + 0x12) & 2) || (*(u16 *)((u8 *)sActiveSnapshotPtr + 0x22) & 2)) {
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, 0.0f, 180.0f, 0.0f);
    } else {
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, 0.0f, 40.0f, 0.0f);
    }
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye,
        sActiveCamController->unk_74,
        sActiveCamController->unk_90,
        (s32)sActiveCamController->unk_92);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

void BattleCam_UpdateHighArenaOrbit(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    BattleCameraController *temp_v0;

    temp_v0 = BattleCam_GetController(arg0);
    sActiveCamController = temp_v0;
    (temp_v0->unk_92) = (s16) ((temp_v0->unk_92) + 0xE8);
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye, (sActiveCamController->unk_74), (sActiveCamController->unk_90), (s32) (sActiveCamController->unk_92));
}

void BattleCam_InitEllipticArenaOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    arg0->unk_24.fovy = 45.0f;
    BattleAnim_PrepareBothActorsForCamera(arg0, arg1);
    sActiveCamController->unk_90 = 0x9F4;
    sActiveCamController->unk_92 = 0;
    sActiveCamController->unk_74 = 550.0f;
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + 0x12) & 2) || (*(u16 *)((u8 *)sActiveSnapshotPtr + 0x22) & 2)) {
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, 0.0f, 180.0f, 0.0f);
        sActiveCamController->unk_90 = (s16)-0x9F4;
    } else {
        Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x, 0.0f, 40.0f, 0.0f);
    }
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye,
        sActiveCamController->unk_74,
        sActiveCamController->unk_90,
        (s32)sActiveCamController->unk_92);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

void BattleCam_UpdateEllipticArenaOrbit(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    BattleCameraController *temp_v0;

    temp_v0 = BattleCam_GetController(arg0);
    sActiveCamController = temp_v0;
    (temp_v0->unk_92) = (s16) ((temp_v0->unk_92) + 0xE8);
    Camera_ComputeEyeFromAngles(&arg0->unk_60.at, &arg0->unk_60.eye, (sActiveCamController->unk_74), (sActiveCamController->unk_90), (s32) (sActiveCamController->unk_92));
    arg0->unk_60.eye.z = (f32) ((f64) arg0->unk_60.eye.z * 0.599999999999999978);
}

extern s32 sActiveCamStageIndex;

/* mkdraft:BattleCam_SetArenaFixedCamera begin */
void BattleCam_SetArenaFixedCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    arg0->unk_24.fovy = (f32)Port_CameraShot(sBattleArenaId, 6); // PORT: BE read (was D_84185264 + index * 0xE)
    BattleAnim_PrepareBothActorsForCamera(arg0, arg1);
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.at.x,
        (f32)Port_CameraShot(sBattleArenaId, 0),
        (f32)Port_CameraShot(sBattleArenaId, 1),
        (f32)Port_CameraShot(sBattleArenaId, 2));
    Vec3f_SetComponentsDuplicate(&arg0->unk_60.eye.x,
        (f32)Port_CameraShot(sBattleArenaId, 3),
        (f32)Port_CameraShot(sBattleArenaId, 4),
        (f32)Port_CameraShot(sBattleArenaId, 5));
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}
/* mkdraft:BattleCam_SetArenaFixedCamera end */

extern void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
extern void BattleCam_ApplyPresetWithFaintHeight(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern s32 sActiveCamStageIndex;
void BattleCam_InitHalfDistanceLevelShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1)
{
    BattleCam_ApplyPresetWithFaintHeight(arg0, arg1, (sActiveCamController = BattleCam_GetController(arg0))->unk_98 /* PORT: typed (was + 0x98) */);
    BattleCam_LoadOrbitPreset(arg0, (void *)arg1, sActiveCamController, arg1->displayObject.unk_01E.y);
    Camera_ComputeEyeFromAngles((u8 *)&sActiveCamController->unk_50, &arg0->unk_60.eye, sActiveCamController->unk_74 / (f32)2, 0, sActiveCamController->unk_92);
    sActiveCamController->unk_3C = 0;
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleCam_HoldCurrentEye(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void BattleAnim_PrepareSoloActorForCamera(S1_unk_D_86002F34_00C *, ActivePokemon *);
void BattleCam_InitRecallHold(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareSoloActorForCamera(arg0, arg1);
    BattleCam_HoldCurrentEye(arg0, arg1, (sActiveCamController->unk_98));
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleCam_ApplyPresetWithFaintHeight(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
void BattleCam_InitSingleActorPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareSoloActorForCamera(arg0, arg1);
    BattleCam_ApplyPresetWithFaintHeight(arg0, arg1, (sActiveCamController->unk_98));
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleCam_ApplyPresetDirect(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void BattleAnim_ResetSoloActorForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38FB60.c
void BattleCam_InitFaintPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_ResetSoloActorForCamera(arg0, arg1);
    BattleCam_ApplyPresetDirect(arg0, arg1, (sActiveCamController->unk_98));
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleCam_SetupOverShoulderShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2);
extern void BattleAnim_HideActorAndShowOpponent(ActivePokemon *);
void BattleCam_InitOverShoulderShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_HideActorAndShowOpponent(arg1);
    BattleCam_SetupOverShoulderShot(arg0, arg1, 0);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleAnim_PrepareBothActorsForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38FB60.c
void BattleCam_InitBothActorsPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareBothActorsForCamera(arg0, arg1);
    BattleCam_ApplyPresetWithFaintHeight(arg0, arg1, (sActiveCamController->unk_98));
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleAnim_PrepareOpponentForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38FB60.c
void BattleCam_InitLiveAnchorPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareOpponentForCamera(arg0, arg1);
    BattleCam_ApplyLiveAnchorPreset(arg0, arg1, (sActiveCamController->unk_98));
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleAnim_PrepareFlyCameraActors(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38FB60.c
void BattleCam_InitFlyAscentHold(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareFlyCameraActors(arg0, arg1);
    BattleCam_HoldCurrentEye(arg0, arg1, (sActiveCamController->unk_98));
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleAnim_PrepareDigEmergeCameraActors(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38FB60.c
void BattleCam_InitDigEmergeHold(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_PrepareDigEmergeCameraActors(arg0, arg1);
    BattleCam_HoldCurrentEye(arg0, arg1, (sActiveCamController->unk_98));
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleCam_ApplyRawOffsetPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void BattleCam_InitArenaOverviewPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern s32 sActiveCamStageIndex;
void BattleCam_InitRawOffsetPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleCam_ApplyRawOffsetPreset(arg0, arg1, sActiveCamController->unk_98);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

extern void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern void BattleCam_UpdateOrbitAroundAnchor(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern void BattleAnim_UpdateCameraWave(u8 *, ActivePokemon *);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern void BattleAnim_ApproachF(u8 *, f32, f32);
extern u8 sCamLockedFacingTransforms;
void BattleCam_UpdateStandardTracking(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_ApproachF((u8 *)&arg0->unk_24.fovy, sActiveCamController->unk_88, 0.05f); // PORT: was arg0 + 0x2C, the N64 offset (on a typed pointer)
    if (BattleScene_U16ArrayContains(arg1->unk_61F, (s32 *)&sCamLockedFacingTransforms, 8) == 0) {
        BattleCam_TrackActorTarget(arg0, arg1);
    }
    if (BattleScene_U16ArrayContains(sActiveCamController->unk_98, (s32 *)sCamTargetOrbitPresets, 0x1C) != 0) {
        BattleCam_UpdateOrbitAroundTarget(arg0, arg1);
    } else {
        BattleCam_UpdateOrbitAroundAnchor(arg0, arg1);
    }
    BattleAnim_UpdateCameraWave(arg0, arg1);
}

extern void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);

void BattleCam_UpdateFaintTracking(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_ApproachF(&arg0->unk_24.fovy, sActiveCamController->unk_88, 0.05f);
    BattleCam_TrackActorWithDeadzone(arg0, arg1);
    BattleCam_LoadOrbitPreset(arg0, arg1, sActiveCamController, arg1->displayObject.unk_01E.y);
    BattleCam_ApproachWideOrbitEye(arg0, arg1, sActiveCamController, &arg0->unk_60.at);
}

extern void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
extern void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern void BattleAnim_ApproachF(u8 *, f32, f32);
void BattleCam_UpdateRecallTracking(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_ApproachF(&arg0->unk_24.fovy, sActiveCamController->unk_88, 0.05f);
    if (10.0f < arg0->unk_60.at.y) {
        BattleCam_TrackActorTarget(arg0, arg1);
    } else {
        arg0->unk_60.at.y = 10.0f;
    }
    BattleCam_LoadOrbitPreset(arg0, arg1, sActiveCamController, arg1->displayObject.unk_01E.y);
    BattleCam_ApproachWideOrbitEye(arg0, arg1, sActiveCamController, &arg0->unk_60.at);
}

extern void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern void BattleAnim_ApproachF(u8 *, f32, f32);
void BattleCam_UpdateRevealOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleAnim_ApproachF(&arg0->unk_24.fovy, sActiveCamController->unk_88, 0.05f);
    BattleCam_TrackActorTarget(arg0, arg1);
    BattleCam_ApproachElevatedOrbit(arg0, arg1, sActiveCamController, &arg0->unk_60.at);
}
