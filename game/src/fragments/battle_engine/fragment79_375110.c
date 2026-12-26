#include "global.h"
#include "fragment79.h"
#include "fragments/battle_engine_support/fragment27.h"
#include "36300.h"
#include "BF50.h"


extern Vec3f *Vec3f_Normalize(Vec3f *);
Vec3f *ParticleMath_NormalizedDirection(Vec3f *arg0, Vec3f arg1, Vec3f arg2) {
    arg0->x = arg2.x - arg1.x;
    arg0->y = arg2.y - arg1.y;
    arg0->z = arg2.z - arg1.z;
    if (arg2.x == arg1.x && arg0->y == 0.0f && arg0->z == 0.0f) {
        arg0->x = 0.0f;
        arg0->y = 0.0f;
        arg0->z = 1.0f;
    } else {
        Vec3f_Normalize(arg0);
    }
    return arg0;
}

void BattleAnim_GetPointAlongCameraRay(u8 *arg0, f32 arg1) {
    *(f32 *)(arg0 + 0) = arg1 * *(f32 *)(sBattleAnimCameraSnapshotPtr + 0x58) + *(f32 *)(sBattleAnimCameraSnapshotPtr + 0x40);
    *(f32 *)(arg0 + 4) = arg1 * *(f32 *)(sBattleAnimCameraSnapshotPtr + 0x5C) + *(f32 *)(sBattleAnimCameraSnapshotPtr + 0x44);
    *(f32 *)(arg0 + 8) = arg1 * *(f32 *)(sBattleAnimCameraSnapshotPtr + 0x60) + *(f32 *)(sBattleAnimCameraSnapshotPtr + 0x48);
}

extern S1_unk_D_86002F34_00C *sBattleAnimCameraContext; // PORT: the particle camera (was u8 *)
// PORT: MathUtil_Atan2s is declared by the port (merge)
void BattleAnim_GetCameraEyeAngles(u8 *arg0, u8 *arg1) {
    f32 x = sBattleAnimCameraContext->unk_60.eye.x - sBattleAnimCameraContext->unk_60.at.x;
    f32 y = sBattleAnimCameraContext->unk_60.eye.y - sBattleAnimCameraContext->unk_60.at.y;
    f32 z = sBattleAnimCameraContext->unk_60.eye.z - sBattleAnimCameraContext->unk_60.at.z;
    *(s16 *)arg0 = MathUtil_Atan2s(sqrtf(x * x + z * z), y);
    *(s16 *)arg1 = MathUtil_Atan2s(z, x);
}

void BattleAnim_GetCameraEyeRotationY(u8 *arg0) {
    f32 x = sBattleAnimCameraContext->unk_60.eye.x - sBattleAnimCameraContext->unk_60.at.x;
    f32 z = sBattleAnimCameraContext->unk_60.eye.z - sBattleAnimCameraContext->unk_60.at.z;
    *(s16 *)arg0 = MathUtil_Atan2s(z, x);
}

void BattleAnim_GetCameraLookAngles(u8 *arg0, u8 *arg1) {
    f32 x = sBattleAnimCameraContext->unk_60.at.x - sBattleAnimCameraContext->unk_60.eye.x;
    f32 y = sBattleAnimCameraContext->unk_60.at.y - sBattleAnimCameraContext->unk_60.eye.y;
    f32 z = sBattleAnimCameraContext->unk_60.at.z - sBattleAnimCameraContext->unk_60.eye.z;
    *(s16 *)arg0 = MathUtil_Atan2s(sqrtf(x * x + z * z), y);
    *(s16 *)arg1 = MathUtil_Atan2s(z, x);
}

void BattleAnim_GetCameraLookRotationY(u8 *arg0) {
    f32 x = sBattleAnimCameraContext->unk_60.at.x - sBattleAnimCameraContext->unk_60.eye.x;
    f32 z = sBattleAnimCameraContext->unk_60.at.z - sBattleAnimCameraContext->unk_60.eye.z;
    *(s16 *)arg0 = MathUtil_Atan2s(z, x);
}

void BattleAnim_GetCachedEyeAngles(u8 *arg0, u8 *arg1) {
    *(s16 *)arg0 = *(s16 *)(sBattleAnimCameraSnapshotPtr + 0x76);
    *(s16 *)arg1 = *(s16 *)(sBattleAnimCameraSnapshotPtr + 0x78);
}

void BattleAnim_GetCachedEyeRotationY(u8 *arg0) {
    *(s16 *)arg0 = *(s16 *)(sBattleAnimCameraSnapshotPtr + 0x78);
}

void BattleAnim_GetCachedLookAngles(u8 *arg0, u8 *arg1) {
    *(s16 *)arg0 = *(s16 *)(*(u8 **)&sBattleAnimCameraSnapshotPtr + 0x70);
    *(s16 *)arg1 = *(s16 *)(*(u8 **)&sBattleAnimCameraSnapshotPtr + 0x72);
}

void BattleAnim_GetCachedLookRotationY(u8 *arg0) {
    *(s16 *)arg0 = *(s16 *)(sBattleAnimCameraSnapshotPtr + 0x72);
}


void BattleAnim_UpdateCamera(S1_unk_D_86002F34_00C *arg0) { // PORT: a camera node (was u8 *)
    u8 *var_s0;

    sBattleAnimCameraContext = arg0;
    sBattleAnimCameraSnapshotPtr = sBattleAnimCameraSnapshot;
    MtxF_Copy((u32 *)sBattleAnimCameraSnapshotPtr, (u32 *)&arg0->unk_60.mtxf); // PORT: typed (N64 +100)
    ParticleMath_CopyVec3f((f32 *)(sBattleAnimCameraSnapshotPtr + 64), &arg0->unk_60.eye.x); // PORT: typed (N64 +168)
    ParticleMath_CopyVec3f((f32 *)(sBattleAnimCameraSnapshotPtr + 76), &arg0->unk_60.at.x); // PORT: typed (N64 +180)
    var_s0 = sBattleAnimCameraSnapshotPtr;
    BattleAnim_GetCameraLookAngles(var_s0 + 112, var_s0 + 114);
    var_s0 = sBattleAnimCameraSnapshotPtr;
    BattleAnim_GetCameraEyeAngles(var_s0 + 118, var_s0 + 120);
    var_s0 = sBattleAnimCameraSnapshotPtr;
    ParticleMath_NormalizedDirection((Vec3f *)(var_s0 + 88),
                  *(Vec3f *)(var_s0 + 64), *(Vec3f *)(var_s0 + 76));
    var_s0 = sBattleAnimCameraSnapshotPtr;
    ParticleMath_NormalizedDirection((Vec3f *)(var_s0 + 100),
                  *(Vec3f *)(var_s0 + 76), *(Vec3f *)(var_s0 + 64));
}
