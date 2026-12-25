#include "enhancements/battle_cards.h" // PORT: summary cards, speed estimates, trainer memory
#include "enhancements/hue_choice.h" // PORT: LZ's shiny choice in battle
#include "global.h"
#include "fragment79.h"
u16 Port_ModelAnimEndFrame(const void *curve); // PORT: game/src/3EA20.c (an animation curve's end frame, raw or host data)
#include "port_endian.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 ModelAnim_IsFinished(void*);
void ModelAnim_SetFrame(u8*, s16);
void Announcer_CommentOnBattleEnd(void);
void ModelAnim_ResumeEventTrack(u8*);
void BattleAnim_ReleaseOwnerEffectsExceptDig(ActivePokemon *);
s32 BattleActor_GetSideIndex(ActivePokemon *);


extern void BattleAnim_ResetSubCameraStages(void);
extern void BattleAnim_ResetMainCameraStages();
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void BattleAnim_PrepareSoloActorForCamera(S1_unk_D_86002F34_00C *, ActivePokemon *);
extern void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
extern u8 *sActiveSnapshotPtr;
extern void BattleSnapshot_SetDuration(s32);
extern s32 sActiveCamStageIndex;
extern void BattleCam_ApplyPresetWithFaintHeight(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void BattleCam_UpdateOrbitAroundAnchor(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern void BattleCam_ApplyRawOffsetPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void BattleCam_InitArenaOverviewPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void BattleActor_SetSplitAnimType(ActivePokemon *);
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern void BattleCam_RestoreFullscreenViewport(void);
extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern void BattleCam_UpdateOrbitFromSideFacing(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);

extern void BattleCam_DampenTargetHeight(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleCam_UpdateOrbitFromSideFacing(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleAnim_UpdateBurrowCamera(u8 *arg0, ActivePokemon *arg1) {
    ((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy = 45.0f; // PORT: was *(f32 *)(arg0 + 0x2C), the N64 offset
    BattleCam_DampenTargetHeight(arg0, arg1);
    BattleCam_UpdateOrbitFromSideFacing(arg0, arg1);
}

extern void BattleCam_UpdateOrbitAroundAnchor(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleAnim_UpdateDigEmergeCamera(u8 *arg0, void *arg1) {
    ((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy = 45.0f; // PORT: was *(f32 *)(arg0 + 0x2C), the N64 offset
    BattleCam_UpdateOrbitAroundAnchor(arg0, arg1);
}

extern void BattleCam_ApplyRawOffsetPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void BattleCam_InitArenaOverviewPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern s32 sActiveCamStageIndex;
void BattleAnim_InitArenaPresetCamera(u8 *arg0, void *arg1) {
    sActiveCamController = BattleCam_GetController(arg0);
    BattleCam_InitArenaOverviewPreset(arg0, arg1, sActiveCamController->unk_98);
    sActiveCamController->stages[sActiveCamStageIndex].update = sCameraStageNoop;
}

void func_8411123C(u8 *arg0, s32 arg1) {}

void BattleAnim_ResetMainCameraStages(void) {
    s32 i;

    for (i = 0; i < 7; i++) {
        sMainCamController->stages[i].update = sCameraStageNoop;
    }
}

void BattleAnim_ResetSubCameraStages(void) {
    s32 i;

    for (i = 0; i < 7; i++) {
        sSubCamController->stages[i].update = sCameraStageNoop;
    }
}

void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1) {
    BattleCameraStepSet *temp_v0;

    temp_v0 = &sCameraStageSetTable[arg1];
    sMainCamController->stages[0].update = temp_v0->steps[0];
    sMainCamController->stages[1].update = temp_v0->steps[1];
    sMainCamController->stages[2].update = temp_v0->steps[2];
    sMainCamController->stages[3].update = temp_v0->steps[3];
    sMainCamController->stages[4].update = temp_v0->steps[4];
    sMainCamController->stages[5].update = temp_v0->steps[5];
    sMainCamController->stages[6].update = temp_v0->steps[6];
    sMainCamController->stages[0].context = arg0;
    sMainCamController->stages[1].context = arg0;
    sMainCamController->stages[2].context = arg0;
    sMainCamController->stages[3].context = arg0;
    sMainCamController->stages[4].context = arg0;
    sMainCamController->stages[5].context = arg0;
    sMainCamController->stages[6].context = arg0;
}

void BattleAnim_SetSubCameraStageSet(ActivePokemon *arg0, s32 arg1) {
    BattleCameraStepSet *temp_v0;

    temp_v0 = &sCameraStageSetTable[arg1];
    sSubCamController->stages[0].update = temp_v0->steps[0];
    sSubCamController->stages[1].update = temp_v0->steps[1];
    sSubCamController->stages[2].update = temp_v0->steps[2];
    sSubCamController->stages[3].update = temp_v0->steps[3];
    sSubCamController->stages[4].update = temp_v0->steps[4];
    sSubCamController->stages[5].update = temp_v0->steps[5];
    sSubCamController->stages[6].update = temp_v0->steps[6];
    sSubCamController->stages[0].context = arg0;
    sSubCamController->stages[1].context = arg0;
    sSubCamController->stages[2].context = arg0;
    sSubCamController->stages[3].context = arg0;
    sSubCamController->stages[4].context = arg0;
    sSubCamController->stages[5].context = arg0;
    sSubCamController->stages[6].context = arg0;
}

extern Vec3f sAudioArenaOrigin;
extern Vec3f sAudioReferencePoint;
extern void Audio_SetSoundPosition(s32, f32, s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateAudioProjections(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) { // PORT: typed cameras (eye / at were N64 offsets 168 / 180)
    Vec3f origin = sAudioArenaOrigin;
    Vec3f reference = sAudioReferencePoint;
    f32 distance;
    s16 angle;
    s16 pitch;
    f32 reference_distance;
    s16 reference_angle;
    s16 reference_pitch;
    Port_XcheckCamera(1, &arg0->unk_24.fovy, &arg0->unk_60.eye.x, &arg0->unk_60.at.x);
    Port_XcheckCamera(2, &arg1->unk_24.fovy, &arg1->unk_60.eye.x, &arg1->unk_60.at.x);
    Vec3f_CalculateDistanceAngles((u8 *)&sSide0BattleActor->displayObject.unk_024, &arg0->unk_60.eye, &distance, &angle, &pitch);
    Audio_SetSoundPosition(0, (f32)pitch, (s32)distance);
    if (*(u16 *)((u8 *)sActiveSnapshotPtr + 4) == 34 || *(u16 *)((u8 *)sActiveSnapshotPtr + 4) == 101) {
        if (sSubBattleCamera.unk_00.unk_01 & 16) {
            Vec3f_CalculateDistanceAngles((u8 *)&sSide1BattleActor->displayObject.unk_024, &arg1->unk_60.eye, &distance, &angle, &pitch);
        } else {
            Vec3f_CalculateDistanceAngles((u8 *)&sSide1BattleActor->displayObject.unk_024, &arg0->unk_60.eye, &distance, &angle, &pitch);
        }
    } else {
        Vec3f_CalculateDistanceAngles((u8 *)&sSide1BattleActor->displayObject.unk_024, &arg0->unk_60.eye, &distance, &angle, &pitch);
    }
    Audio_SetSoundPosition(1, (f32)pitch, (s32)distance);
    if (sSubBattleCamera.unk_00.unk_01 & 16) {
        Vec3f_CalculateDistanceAngles(&arg1->unk_60.at, &arg1->unk_60.eye, &distance, &angle, &pitch);
        Vec3f_CalculateDistanceAngles(&origin, &reference, &reference_distance, &reference_angle, &reference_pitch);
        pitch = reference_pitch - pitch;
        Vec3f_CalculateDistanceAngles(&arg1->unk_60.eye, &reference, &distance, &reference_angle, &reference_pitch);
        Audio_SetSoundPosition(2, (f32)pitch, (s32)distance);
    } else {
        Vec3f_CalculateDistanceAngles(&arg0->unk_60.at, &arg0->unk_60.eye, &distance, &angle, &pitch);
        Vec3f_CalculateDistanceAngles(&origin, &reference, &reference_distance, &reference_angle, &reference_pitch);
        pitch = reference_pitch - pitch;
        Vec3f_CalculateDistanceAngles(&arg0->unk_60.eye, &reference, &distance, &reference_angle, &reference_pitch);
        Audio_SetSoundPosition(2, (f32)pitch, (s32)distance);
    }
}

extern s32 sActiveCamStageIndex;
void BattleAnim_RunCameraStageCallbacks(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) { // PORT: typed cameras
    for (sActiveCamStageIndex = 0; sActiveCamStageIndex < 7; sActiveCamStageIndex++) {
        sMainCamController->stages[sActiveCamStageIndex].update(arg0, sMainCamController->stages[sActiveCamStageIndex].context);
    }
    for (sActiveCamStageIndex = 0; sActiveCamStageIndex < 7; sActiveCamStageIndex++) {
        sSubCamController->stages[sActiveCamStageIndex].update(arg1, sSubCamController->stages[sActiveCamStageIndex].context);
    }
    BattleAnim_UpdateAudioProjections(arg0, arg1);
}

s32 BattleAnim_DispatchCameraLifecycle(s32 arg0, u8 *arg1, u8 *arg2) {
    extern void BattleCam_AllocControllers(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1);
    extern void BattleAnim_RunCameraStageCallbacks(S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);

    switch (arg0) {
    case 0:
        BattleCam_AllocControllers(arg1, arg2);
        break;
    case 1:
    case 2:
        BattleAnim_RunCameraStageCallbacks(arg1, arg2);
        break;
    case 3:
        BattleCam_ResetCameraPlanes(arg1, arg2);
        break;
    }
    return 0;
}

// PORT: main_pool_alloc is declared in main_pool.h
void BattleAnim_AllocateSideObjects(void) {
    sBattleActors[0] = main_pool_alloc(sizeof(ActivePokemon), 0); // PORT: was 2040 (0x7F8), the N64 size
    sBattleActors[1] = main_pool_alloc(sizeof(ActivePokemon), 0); // PORT: was 2040 (0x7F8), the N64 size
    _bzero(sBattleActors[0], sizeof(ActivePokemon));
    _bzero(sBattleActors[1], sizeof(ActivePokemon));
    sSide0BattleActor = sBattleActors[0];
    sSide1BattleActor = sBattleActors[1];
    sSide0BattleActor->unk_66C = sBattleActiveMons[0];
    sSide1BattleActor->unk_66C = sBattleActiveMons[1];
    sSide0BattleActor->teamRoster = sBattleTeams[0];
    sSide0BattleActor->unk_674 = sBattleActivePartyMons[0];
    sSide1BattleActor->teamRoster = sBattleTeams[1];
    sSide1BattleActor->unk_674 = sBattleActivePartyMons[1];
    sBattleSceneDebugState = main_pool_alloc(148, 0);
}

extern u16 sCamPresetPoolStandard[6];
extern u32 Math_NextLcg(void);
void BattleAnim_SelectCameraPreset(BattleCameraController *arg0, u16 arg1) {
    s32 selector = arg1;
    switch (selector) {
    case 40: arg0->unk_98 = sCamPresetPoolStandard[Math_NextLcg() % 6]; break;
    case 41: arg0->unk_98 = sCamPresetPoolAngled[Math_NextLcg() % 4]; break;
    case 42: arg0->unk_98 = sCamPresetPoolForwardLead[Math_NextLcg() % 6]; break;
    case 43: arg0->unk_98 = sCamPresetPoolForwardAngled[Math_NextLcg() % 4]; break;
    case 44: arg0->unk_98 = sCamPresetPoolSweepIn[Math_NextLcg() % 3]; break;
    case 45: arg0->unk_98 = sCamPresetPoolHighForward[Math_NextLcg() % 3]; break;
    case 46: arg0->unk_98 = sCamPresetPoolLowStandard[Math_NextLcg() % 3]; break;
    case 47: arg0->unk_98 = sCamPresetPoolSideStandard[Math_NextLcg() % 3]; break;
    case 48: arg0->unk_98 = sCamPresetPoolSideForward[Math_NextLcg() % 3]; break;
    case 49: arg0->unk_98 = sCamPresetPoolBreathAttack[Math_NextLcg() % 4]; break;
    case 50: arg0->unk_98 = sCamPresetPoolBreathTarget[Math_NextLcg() % 3]; break;
    default: arg0->unk_98 = selector; break;
    }
}

extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
// An explicit comparison-fixture clock jump must not alias an actor's cached
// last-render stamp. Preserve animation/event frames and only invalidate the
// update guards, symmetrically with the original reference driver.
void Port_XcheckInvalidateActorAnimationStamps(unsigned clock) {
    ActivePokemon *actors[2] = { sSide0BattleActor, sSide1BattleActor };
    s32 i;
    for (i = 0; i < 2; i++) {
        if (actors[i] != NULL) {
            actors[i]->displayObject.unk_040.unk_12 = (u16)(clock - 1);
            actors[i]->displayObject.unk_054.unk_0A = (u16)(clock - 1);
        }
    }
}

void BattleAnim_FinishActorAction(ActivePokemon *arg0) {
    // Read-only presentation completion probe; callback reset alone is not an
    // effect-end boundary because particles and effect scripts can outlive it.
    extern void Port_XcheckVisualActorDone(unsigned side);
    if (arg0 == sSide0BattleActor || arg0 == sSide1BattleActor) {
        Port_XcheckVisualActorDone(arg0 == sSide0BattleActor ? 1 : 2);
    }
    arg0->unk_7E8 = 0;
    BattleSnapshot_SetDuration(0);
    BattleAnim_ClearActorTransformState(arg0);
}

extern void BattleAnim_StopAllEffects(s32);
void BattleAnim_ClearActiveEffects(void) {
    BattleAnim_StopAllEffects(1);
}
void func_84111C1C_padding(void) {}

extern s32 Audio_FadeOutPlayer1Slow(void);
void BattleAnim_ClearEffectsAndFadeSfx(void) {
    (void)BattleAnim_StopAllEffects(1);
    (void)Audio_FadeOutPlayer1Slow();
}

void BattleAnim_ClearTransientEffects(void) {
    BattleAnim_StopAllEffects(0);
}

extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);

s32 BattleAnim_UsesFullSleepAnim(ActivePokemon *arg0) {
    u8 *result;
    u8 *v0;

    v0 = arg0->displayObject.unk_000.unk_0C;
    result = (u8 *)Port_ModelAnimationBank(v0, 0); // PORT: was a call through the asset's N64 +0x2C getter
    if ((*(u8 *)(result + 5) - 1 < 0) || (BattleScene_U16ArrayContains(arg0->displayObject.modelId, (s32 *)sFullSleepAnimSpecies, 0x12) != 0)) { // PORT: the bank's eventCount (+5 on both)
        return 1;
    }
    return 0;
}

extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);

s32 BattleAnim_ShouldSkipEventTrack(ActivePokemon *arg0) {
    u8 *result;
    u8 *v0;

    v0 = arg0->displayObject.unk_000.unk_0C;
    result = (u8 *)Port_ModelAnimationBank(v0, 0); // PORT: was a call through the asset's N64 +0x2C getter
    if ((*(u8 *)(result + 5) - 1 < 0) || (BattleScene_U16ArrayContains(arg0->displayObject.modelId, (s32 *)sSkipEventTrackSpecies, 0x12) != 0)) { // PORT: the bank's eventCount (+5 on both)
        return 1;
    }
    return 0;
}

void BattleAnim_SetActorAnimation(ActivePokemon *arg0, s32 arg1) {
    // PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
    // PORT: a doll in place of a missing model is the actor's own, not Substitute's shared one
    if (arg0->unk_658 == 0xFC && arg0->displayObject.unk_000.unk_0C == PokeIcon_GetLoadedGeometry(sSubstituteModelContext)) {
        ModelAnim_SetResourceAnimation(sSubstituteModelContext, arg0, arg1);
    } else {
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, arg0, arg1);
    }
}

extern void Audio_PlayVoiceCue(s32, s16, s16, s32, s32);
void BattleAnim_SetActorFrameWithVoice(ActivePokemon *arg0, s32 arg1) {
    if ((arg0->displayObject.unk_024.y) == 0.0f) {
        Audio_PlayVoiceCue(BattleActor_GetSideIndex(arg0) & 0xFF, (arg0->displayObject.modelId), (arg0->displayObject.unk_040.unk_00), 0, arg1);
    } else {
        Audio_PlayVoiceCue(BattleActor_GetSideIndex(arg0) & 0xFF, (arg0->displayObject.modelId), (arg0->displayObject.unk_040.unk_00), 1, arg1);
    }
    ModelAnim_SetFrame(arg0, (s16) arg1);
}

// PORT: ModelAnim_SetEventTrack is declared in port_types.h
// PORT: the matching K&R form hides arg1, which the callers pass in a1 and ModelAnim_SetEventTrack reads from it
void BattleAnim_SetActorEventTrack(ActivePokemon *arg0, s32 arg1) {
    if ((arg0->displayObject.unk_054.unk_02 & 1) == 0) {
        ModelAnim_SetEventTrack(arg0, arg1);
    }
}

extern void ModelAnim_SetEventFrame(void *, s16);
s32 BattleAnim_ShouldSkipEventTrack();

void BattleAnim_SetActorEventFrame(ActivePokemon *arg0, s32 arg1) {
    if (!((arg0->displayObject.unk_054.unk_02) & 1) && (BattleAnim_ShouldSkipEventTrack(arg0) == 0)) {
        ModelAnim_SetEventFrame(arg0, arg1);
    }
}

extern u8 *sActiveSnapshotPtr;
extern s32 BattleAnim_UsesFullSleepAnim(ActivePokemon *);
extern s32 BattleAnim_ShouldSkipEventTrack(ActivePokemon *);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
extern s32 ModelAnim_IsEventTrackDone();
void BattleAnim_ClearFinishedEventTrack(ActivePokemon *arg0) {
    u16 flags;
    if ((arg0->displayObject.unk_054.unk_02 & 1) != 0) return;
    if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] == 32) return;
    if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0) return;
    if (BattleAnim_UsesFullSleepAnim(arg0) != 0) return;
    if (BattleAnim_ShouldSkipEventTrack(arg0) != 0) return;
    flags = arg0->unk_7F4;
    if ((flags & 2) == 0 && (flags & 1) == 0 &&
        arg0->displayObject.unk_054.unk_04 != 0 && ModelAnim_IsEventTrackDone(arg0) != 0) {
        ModelAnim_SetEventTrack(arg0, -1);
    }
}

s32 ModelAnim_IsEventTrackDone();
s32 BattleAnim_IsEventTrackComplete(ActivePokemon *arg0) {
    if ((arg0->displayObject.unk_054.unk_04) == 0) {
        return 1;
    }
    if (ModelAnim_IsEventTrackDone(arg0) != 0) { // PORT: retail passes its a0 through (was called with no argument)
        return 1;
    }
    return 0;
}

extern void func_8003EF60(u8 *arg0); // PORT: as defined in src/3EA20.c
// PORT: retail passes its a0 (the actor) straight through to func_8003EF60, which sets bit 0 of the event-channel
// flags. Declared (void) and called with no argument, the host set that bit at whatever address was left in rdi.
void BattleAnim_PauseActorEventTrack(ActivePokemon *arg0) {
    func_8003EF60((u8 *)arg0);
}

extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
void BattleAnim_PlaySleepingHitAnim(ActivePokemon *arg0) {
    s16 temp = arg0->displayObject.modelId;
    if (temp == 0x64) {
        BattleAnim_SetActorAnimation(arg0, 7);
    } else if (temp == 0x6E) {
        BattleAnim_SetActorAnimation(arg0, 7);
    } else if (temp == 0xA9) {
        BattleAnim_SetActorAnimation(arg0, 7);
    } else {
        BattleAnim_SetActorAnimation(arg0, *(u8 *)((u8 *)arg0->animationRecords + 0x13D8));
    }
    BattleAnim_SetActorFrameWithVoice(arg0, 0);
}

void func_841120A4(ActivePokemon *arg0) {}

extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
void BattleAnim_PlayRecordAlignedFrame(ActivePokemon *arg0, s32 arg1, s32 arg2) {
    s32 temp_v0;
    temp_v0 = arg1 * 0x14;
    BattleAnim_SetActorAnimation(arg0, *(u8 *)(arg0->animationRecords + temp_v0));
    BattleAnim_SetActorEventTrack(arg0, *(s8 *)(arg0->animationRecords + temp_v0 + 1));
    BattleAnim_SetActorFrameWithVoice(arg0, (Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04) * // PORT: end frames (raw BE curve data)
        ((arg2 / Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04)) + 1)) - arg2);
}

extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1) { BattleAnim_SetActorAnimation(arg0, *(u8 *)((u8 *)arg0->animationRecords + arg1 * 0x14)); BattleAnim_SetActorEventTrack(arg0, *(s8 *)((u8 *)arg0->animationRecords + arg1 * 0x14 + 1)); BattleAnim_SetActorFrameWithVoice(arg0, 0); BattleAnim_SetActorEventFrame(arg0, 0); }

void BattleAnim_SetAnimationAndFrame(ActivePokemon *arg0, s32 animation, s32 event, s32 frame) {
    BattleAnim_SetActorAnimation(arg0, animation);
    BattleAnim_SetActorEventTrack(arg0, event);
    BattleAnim_SetActorFrameWithVoice(arg0, frame);
    BattleAnim_SetActorEventFrame(arg0, frame);
}

/* mkdraft:BattleAnim_PlayActorCueAtFrame begin */
void BattleAnim_PlayActorCueAtFrame(ActivePokemon *arg0, s32 arg1, s32 arg2) {
    BattleAnim_SetActorAnimation(arg0, *(u8 *)((u8 *)arg0->animationRecords + arg1 * 0x14));
    BattleAnim_SetActorEventTrack(arg0, *(u8 *)((u8 *)arg0->animationRecords + arg1 * 0x14 + 1));
    BattleAnim_SetActorFrameWithVoice(arg0, arg2);
    BattleAnim_SetActorEventFrame(arg0, arg2);
}
/* mkdraft:BattleAnim_PlayActorCueAtFrame end */

void BattleAnim_ResumeActorAnimation(ActivePokemon *arg0) {
    ModelAnim_ResumeEventTrack(arg0);
    arg0->displayObject.unk_000.unk_02 = arg0->displayObject.unk_000.unk_02 | 0x20;
    ModelAnim_SetEventTrack(arg0, -1);
    ModelAnim_SetEventFrame(arg0, 0);
}

extern s32 BattleAnim_UsesFullSleepAnim(ActivePokemon *);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *, s32);
void BattleAnim_StartSleepAnimation(ActivePokemon *arg0) { if (BattleAnim_UsesFullSleepAnim(arg0) != 0) { BattleAnim_PlayActorCueRecord(arg0, 0x105); } else { arg0->unk_7F4 |= 1; BattleAnim_SetActorEventTrack(arg0, *(u8 *)(arg0->animationRecords + 0x1465)); } }

/* mkdraft:BattleAnim_ApplySleepPose begin */
void BattleAnim_ApplySleepPose(ActivePokemon *arg0) {
    if (BattleAnim_UsesFullSleepAnim(arg0) != 0) {
        BattleAnim_SetActorAnimation(arg0, *(u8 *)(arg0->animationRecords + 0x1464));
        if (arg0->displayObject.modelId == 0x6E) {
            BattleAnim_SetActorEventTrack(arg0, *(s8 *)(arg0->animationRecords + 0x1465));
            if (*(s8 *)(arg0->animationRecords + 0x1465) >= 0) {
                BattleAnim_SetActorEventFrame(arg0, arg0->displayObject.unk_054.unk_04->unk_0A - 1);
            }
        }
        if (ModelAnim_IsFinished(arg0) != 0) {
            BattleAnim_SetActorFrameWithVoice(arg0, 0);
        }
    } else {
        arg0->unk_7F4 |= 1;
        BattleAnim_SetActorAnimation(arg0, *(u8 *)(arg0->animationRecords + 0x1464));
        BattleAnim_SetActorEventTrack(arg0, *(s8 *)(arg0->animationRecords + 0x1465));
        if (*(s8 *)(arg0->animationRecords + 0x1465) >= 0) {
            BattleAnim_SetActorEventFrame(arg0, arg0->displayObject.unk_054.unk_04->unk_0A - 1);
        }
    }
}
/* mkdraft:BattleAnim_ApplySleepPose end */

s32 BattleAnim_LoopFullSleepAnim(ActivePokemon *arg0) { if (BattleAnim_UsesFullSleepAnim(arg0)) { if (ModelAnim_IsFinished(arg0) != 0) { BattleAnim_SetActorFrameWithVoice(arg0, 0); } return 0; } return 0; }

extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);

void BattleAnim_ApplyFreezePose(ActivePokemon *arg0) {
        if (arg0->displayObject.modelId == 0xFC) {
        BattleAnim_SetActorAnimation(arg0, arg0->animationRecords[0x139C]);
        BattleAnim_SetActorFrameWithVoice(arg0, 0);
        arg0->displayObject.unk_000.unk_02 &= 0xFFDF;
        BattleAnim_PauseActorEventTrack(arg0);
        arg0->unk_7F4 |= 2;
        return;
    }
    BattleAnim_SetActorAnimation(arg0, arg0->animationRecords[0x13D8]);
    BattleAnim_SetActorEventTrack(arg0, arg0->animationRecords[0x13D9]);
    if (BattleScene_U16ArrayContains(arg0->displayObject.modelId, sFreezeFrameZeroSpecies, 10) != 0) {
        BattleAnim_SetActorFrameWithVoice(arg0, 0);
        BattleAnim_SetActorEventFrame(arg0, 0);
    } else {
        BattleAnim_SetActorFrameWithVoice(arg0, 6);
        BattleAnim_SetActorEventFrame(arg0, 6);
    }
    arg0->displayObject.unk_000.unk_02 &= 0xFFDF;
    BattleAnim_PauseActorEventTrack(arg0);
    arg0->unk_7F4 |= 2;
}


void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0) {
    sActiveSnapshotPtr[1] |= 1;
}

void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0) {
    sActiveSnapshotPtr[1] |= 4;
}

void func_8411259C(void) {
}

void BattleAnim_ResetActorCallbacks(ActivePokemon *arg0) {
    s32 i;

    for (i = 0; i < 7; i++) {
        arg0->callbacks[i] = sActorCallbackNoop;
    }
}

// Sets an actor's seven presentation callbacks to set arg1 of sActorCallbackSetTable. Set 2 is "<user> used <move>!" on the user's
// actor (the move's animation follows: set 4 attacks, BattleAnim_BeginMoveAnimation; set 9 stat changes, ...).
void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1) {
    ActivePokemonCallbackSet *temp_v0;

    if (arg1 == 2) { // PORT: battle cross-check: a move's presentation starts (src/port/xcheck.c)
        Port_XcheckMoveStart(arg0 == sSide0BattleActor);
    }
    // PORT: summary cards: the move is revealed when it is presented: set 2, and the sets of the two-turn moves' charge
    // turns (6 Fly, 7 Dig, 8 the others: SolarBeam, Skull Bash, Sky Attack...) and of Dig's strike from underground
    // (15), which does not go through set 2 (seen in Free Battle runs with each move), and TRANSFORM's (13), whose card
    // then turns into the target. Moves with yet other sets (SUBSTITUTE 11, CURSE, BIDE, BEAT UP) are revealed when
    // their "used" message comes up (BattleSnapshot_DequeueNext).
    if (arg1 == 2 || arg1 == 6 || arg1 == 7 || arg1 == 8 || arg1 == 13 || arg1 == 15) {
        Port_EnhMovePresented(arg0 == sSide0BattleActor ? 0 : 1, sActiveSnapshotPtr ? sActiveSnapshotPtr[8] : 0);
    }

    temp_v0 = &sActorCallbackSetTable[arg1];
    arg0->callbacks[0] = temp_v0->steps[0];
    arg0->callbacks[1] = temp_v0->steps[1];
    arg0->callbacks[2] = temp_v0->steps[2];
    arg0->callbacks[3] = temp_v0->steps[3];
    arg0->callbacks[4] = temp_v0->steps[4];
    arg0->callbacks[5] = temp_v0->steps[5];
    arg0->callbacks[6] = temp_v0->steps[6];
}

void BattleAnim_RunObjectCallbacks(ActivePokemon *arg0) {
    for (sActiveActorCallbackSlot = 0; sActiveActorCallbackSlot < 7; sActiveActorCallbackSlot++) {
        arg0->callbacks[sActiveActorCallbackSlot](arg0);
    }
    (arg0->unk_7E8)++;
}

extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleAnim_ResetActorCallbacks(ActivePokemon *);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *, s32);
void BattleAnim_ResetOpponentToIdle(ActivePokemon *arg0) {
    BattleAnim_ResetActorCallbacks(BattleActor_GetOpponent(arg0));
    BattleAnim_PlayActorCueRecord(BattleActor_GetOpponent(arg0), 0xFB);
}

void BattleAnim_CopySpeciesMetrics(ActivePokemon *arg0) {
    void *temp_v0;

    temp_v0 = (arg0->unk_664);
    (arg0->unk_644) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x20)));
    (arg0->unk_640) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x1C)));
    (arg0->unk_654) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0xC)));
    (arg0->unk_64C) = (f32) (*(f32 *)((u8 *)(temp_v0) + (4)));
    (arg0->unk_650) = (f32) (*(f32 *)((u8 *)(temp_v0) + (8)));
    (arg0->unk_654) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0xC)));
    (arg0->unk_634) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x10)));
    (arg0->unk_638) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x14)));
    (arg0->unk_63C) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x18)));
    (arg0->unk_648) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x14)));
}

extern void Dma_ReadRomChunks(u8 *, u8 *, u8 *, s32);
void BattleAnim_LoadModelResource(ActivePokemon *arg0) {
    u8 *start;
    u8 *end;
    s32 *entry;
    entry = ((s32 (*)[4])sSpeciesCueArchive)[arg0->unk_658];
    start = (u8 *)(entry[0] + *(s32 *)(sSpeciesCueArchive + 4));
    end = start + entry[1];
    Dma_ReadRomChunks(sSpeciesCueTableBuffer + BattleActor_GetSideIndex(arg0) * 5600, start, end, 0);
    arg0->animationRecords = sSpeciesCueTableBuffer + BattleActor_GetSideIndex(arg0) * 5600;
}

void BattleAnim_LoadInitialCueTable(ActivePokemon *arg0) {
    BattleAnim_LoadModelResource(arg0);
}

/* mkdraft:BattleAnim_InitActorAfterimages begin */
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void SceneObject_SetModelVariant(u8 *, s32, u16);
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
extern u8 *sActiveSnapshotPtr;

void BattleAnim_InitActorAfterimages(ActivePokemon *arg0) {
    s32 index;
    s32 i;
    u8 *elem;

    for (i = 0; i < 2; i++) {
        elem = (u8 *)&arg0->afterimages[i].displayObject;
        ModelRenderer_AttachDisplayObject(elem);
        ModelRenderer_ClearDisplayObject(elem);
        Model_InitDisplayObject(elem, 0, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
        index = BattleActor_GetSideIndex(arg0);
        SceneObject_SetModelVariant(arg0, arg0->displayObject.modelId, *(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x14));
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, elem, 0); // PORT: elem was cast to s32
        *(u8 *)(elem + 2) &= ~0x40;
        *(u8 *)(elem + 1) &= ~1;
    }
}
/* mkdraft:BattleAnim_InitActorAfterimages end */

// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
extern void SceneObject_SetModelVariant(u8 *, s32, u16);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_AttachActorModel(ActivePokemon *arg0, S1_unk_D_86002F58_004_000 *arg1, s16 arg2) {
    s32 index;
    ModelRenderer_AttachDisplayObject((u8 *)arg1);
    ModelRenderer_ClearDisplayObject((u8 *)arg1);
    Model_InitDisplayObject((u8 *)arg1, arg2, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
    index = BattleActor_GetSideIndex(arg0);
    SceneObject_SetModelVariant((u8 *)arg1, arg1->modelId, *(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x14));
    ModelAnim_SetResourceAnimation(arg0->unk_5C0, (u8 *)arg1, *(u8 *)(arg0->animationRecords + 0x139C));
    ModelAnim_SetEventTrack((u8 *)arg1, *(u8 *)(arg0->animationRecords + 0x139D));
}

void BattleAnim_InitActorDisplayModel(ActivePokemon *arg0, s16 arg1, void *arg2) { // PORT: arg2 is the geometry pointer (was s32)
    extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
    extern void SceneObject_SetModelVariant(u8 *, s32, u16);
    s32 index;

    Model_InitDisplayObject(arg0, 0, arg1, arg2);
    index = BattleActor_GetSideIndex(arg0);
    SceneObject_SetModelVariant(arg0, arg1,
        *(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x14));
}

/* mkdraft:BattleAnim_RefreshActorAfterimages begin */
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void SceneObject_SetModelVariant(u8 *, s32, u16);
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
extern u8 *sActiveSnapshotPtr;

void BattleAnim_RefreshActorAfterimages(ActivePokemon *arg0) {
    s32 index;
    s32 i;
    u8 *elem;

    for (i = 0; i < 2; i++) {
        elem = (u8 *)&arg0->afterimages[i].displayObject;
        ModelRenderer_ClearDisplayObject(elem);
        Model_InitDisplayObject(elem, 0, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
        index = BattleActor_GetSideIndex(arg0);
        SceneObject_SetModelVariant(elem, arg0->displayObject.modelId, *(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x14));
        ModelAnim_SetFrame(elem, 0);
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, elem, 0); // PORT: elem was cast to s32
        *(u8 *)(elem + 2) &= ~0x40;
        *(u8 *)(elem + 1) &= ~1;
    }
}
/* mkdraft:BattleAnim_RefreshActorAfterimages end */

void BattleAnim_ReloadModelCueTable(ActivePokemon *arg0) {
    BattleAnim_LoadModelResource(arg0);
}

// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void BattleAnim_HideOwnerStatusEffect(ActivePokemon *, s32);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_LoadSpecialModel(ActivePokemon *arg0) {
    if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 4) != 0) {
        if (arg0->unk_658 == 50 || arg0->unk_658 == 51) {
            return;
        }
    }
    if (arg0->unk_658 != 252) {
        arg0->unk_658 = 252;
        BattleAnim_ReloadModelCueTable(arg0);
        BattleAnim_LoadSpeciesTableRecords(arg0);
        ModelRenderer_ClearDisplayObject(arg0);
        BattleAnim_InitActorDisplayModel(arg0, 252, PokeIcon_GetLoadedGeometry(sSubstituteModelContext)); // PORT: read loadedModel->geometry[0] at N64 offsets
        BattleAnim_PlayActorCueRecord(arg0, 251);
        BattleAnim_CopySpeciesMetrics(arg0);
        func_841242C0();
        if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] == 0x20) {
            BattleAnim_HideOwnerStatusEffect(arg0, 1);
        }
        if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0) {
            BattleAnim_HideOwnerStatusEffect(arg0, 2);
        }
        arg0->unk_7EA = 0;
    }
}

extern void BattleAnim_ShowOwnerStatusEffect(ActivePokemon *, s32);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern u8 * sActiveSnapshotPtr;
void BattleAnim_RefreshSpeciesModel(ActivePokemon *arg0) {
    if (arg0->unk_65C == arg0->unk_658) return;
    arg0->unk_658 = arg0->unk_65C;
    BattleAnim_ReloadModelCueTable(arg0);
    BattleAnim_LoadSpeciesTableRecords(arg0);
    ModelRenderer_ClearDisplayObject(arg0);
    BattleAnim_InitActorDisplayModel(arg0, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
    if (arg0->unk_658 == 50 || arg0->unk_658 == 51) arg0->displayObject.unk_000.unk_02 &= ~0x40;
    BattleAnim_PlayActorCueRecord(arg0, 251);
    BattleAnim_CopySpeciesMetrics(arg0);
    func_841242C0();
    BattleActor_ResetStagePosition(arg0);
    if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] == 32) BattleAnim_ShowOwnerStatusEffect(arg0, 1);
    if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0) BattleAnim_ShowOwnerStatusEffect(arg0, 2);
    arg0->unk_7EA = 0;
    arg0->unk_7F4 = 0;
}

extern void BattleAnim_RefreshSpeciesModel();
void BattleAnim_SyncBothSubstituteModels(void) {
    if ((*(u16 *)((u8 *)(sActiveSnapshotPtr) + (0x12))) & 1) {
        BattleAnim_LoadSpecialModel(sSide0BattleActor);
    } else {
        BattleAnim_RefreshSpeciesModel(sSide0BattleActor);
    }
    if ((*(u16 *)((u8 *)(sActiveSnapshotPtr) + (0x22))) & 1) {
        BattleAnim_LoadSpecialModel(sSide1BattleActor);
        return;
    }
    BattleAnim_RefreshSpeciesModel(sSide1BattleActor);
}

extern void BattleAnim_RefreshSpeciesModel();
void BattleAnim_SyncActiveSubstituteModel(ActivePokemon *arg0) {
// PORT: BattleDispatch_GetActorBySide is declared by the port (merge)
    s32 index;

    index = BattleActor_GetSideIndex(BattleDispatch_GetActorBySide(*(u8 *)sActiveSnapshotPtr)); // PORT: the actor went through the s32 local
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 1) != 0) {
        BattleAnim_LoadSpecialModel(arg0);
        return;
    }
    BattleAnim_RefreshSpeciesModel(arg0);
}


void BattleAnim_RestoreFromSubstitute(ActivePokemon *arg0) {
    if ((arg0->displayObject.modelId) == 0xFC) {
        BattleAnim_RefreshSpeciesModel(arg0);
    }
}

// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void BattleThumbnail_RefreshActor(S1_unk_D_86002F34_00C *, ActivePokemon *);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
void BattleAnim_RebuildSpeciesModel(ActivePokemon *arg0) {
    arg0->unk_658 = arg0->unk_65C;
    BattleAnim_ReloadModelCueTable(arg0);
    BattleAnim_LoadSpeciesTableRecords(arg0);
    ModelRenderer_ClearDisplayObject(arg0);
    BattleAnim_InitActorDisplayModel(arg0, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
    if (arg0->unk_658 == 0x32 || arg0->unk_658 == 0x33) {
        arg0->displayObject.unk_000.unk_02 &= 0xFFBF;
    }
    BattleAnim_PlayActorCueRecord(arg0, 0xFB);
    BattleAnim_CopySpeciesMetrics(arg0);
    func_841242C0();
    BattleActor_ResetStagePosition(arg0);
    if (sSide0BattleActor == arg0) {
        BattleThumbnail_RefreshActor(sSide0ThumbnailState->camera, arg0);
    } else {
        BattleThumbnail_RefreshActor(sSide1ThumbnailState->camera, arg0);
    }
    BattleAnim_RefreshActorAfterimages(arg0);
    arg0->unk_7EA = 0;
    arg0->unk_7F4 = 0;
}

// PORT: SceneLoader_RequestModelLoad is declared in port_types.h
void BattleAnim_RequestSpeciesModelLoad(u8 *arg0, u16 arg1, Func80041FA0State arg2, s32 arg3) {
    SceneLoader_RequestModelLoad(arg0, arg1, arg2, arg3);
}

void BattleAnim_SetActorCameraDataPtr(ActivePokemon *arg0, u8 *arg1) { // PORT: arg1 is a pointer (was s32)
    arg0->unk_678 = arg1;
}

void BattleAnim_SetActorMetricsDataPtr(ActivePokemon *arg0, u8 *arg1) { // PORT: arg1 is a pointer (was s32)
    arg0->unk_664 = arg1;
}

void BattleAnim_SetActorAuxDataPtr(ActivePokemon *arg0, u8 *arg1) { // PORT: arg1 is a pointer (was s32)
    arg0->unk_668 = arg1;
}

// Zero-valued absolute symbol in linker_scripts/us/pokegs.ld; the base built from
// it assembles to `lui $t8, 0; addiu $t8, $t8, 0`.
extern u8 _gp;
extern u8 D_49B780[];
extern void Dma_ReadRomChunks(u8 *, u8 *, u8 *, s32);
extern void BattleAnim_SetActorCameraDataPtr(ActivePokemon *, u8 *);
extern void BattleAnim_SetActorMetricsDataPtr(ActivePokemon *, u8 *);
extern void BattleAnim_SetActorAuxDataPtr(ActivePokemon *, u8 *);


// PORT: the per-species battle records BattleAnim_LoadSpeciesTableRecords copies from ROM stay big-endian; these swap the fields the
// battle reads (the others are left as stored).
static void Port_SwapSpeciesOffsets(u8 *p) { // 0x20 (unk_678): f32 x, y, z, 0xC; s16 0x10, 0x12
    Port_SwapWords(p, 4);
    Port_SwapHalves(p + 0x10, 2);
}
static void Port_SwapSpeciesScales(u8 *p) { // 0x30 (unk_664): f32 words
    Port_SwapWords(p, 12);
}
static void Port_SwapSpeciesE98(u8 *p) { // 0x20 (unk_668): s16 0, 2; f32 4, 8, 0xC; s16 0x10, 0x12
    Port_SwapHalves(p, 2);
    Port_SwapWords(p + 4, 3);
    Port_SwapHalves(p + 0x10, 2);
}

void BattleAnim_LoadSpeciesTableRecords(ActivePokemon *arg0) {
    u8 *p1;
    u8 *e1;
    u8 *p2;
    u8 *e2;
    u8 *p3;
    u8 *e3;
    u8 *p4;
    // FAKE: e1..e4 are never read. IDO still reserves four bytes of frame for each
    // declared-but-dead pointer local, which widens the frame from 0x38 to the ROM's
    // 0x48; drop them and the frame and every spill slot shrink.
    u8 *e4;

    // p1..p4 are D_49B780 plus a 24-bit table offset: the ROM adds the data-section
    // base (D_22E0, D_5730, _gp, D_8970) to the row offset, then keeps the low 24
    // bits. Spelled as a subtraction of the negated offset because IDO preserves a
    // subtraction's source order when it folds the negation away, which puts the
    // base in the first addu source operand as the ROM does; `base + masked` emits
    // the operands swapped.
    p1 = (u8 *)((s32)&D_49B780 - (0 - (((s32)((arg0->unk_658 * 0x30 - 0x30) + &D_22E0)) & 0xFFFFFF)));
    p2 = (u8 *)((s32)&D_49B780 - (0 - (((s32)((arg0->unk_658 * 0x20 - 0x20) + &D_5730)) & 0xFFFFFF)));
    p3 = (u8 *)((s32)&D_49B780 - (0 - (((s32)((arg0->unk_658 * 0x20 - 0x20) + &_gp)) & 0xFFFFFF)));
    p4 = (u8 *)((s32)&D_49B780 - (0 - (((s32)((arg0->unk_658 * 0x50 - 0x50) + &D_8970)) & 0xFFFFFF)));
    if (arg0 == sSide0BattleActor) {
        Dma_ReadRomChunks(sSpeciesSpecialCueAnchors + BattleActor_GetSideIndex(arg0) * 0x50, p4, p4 + 0x50, 0);
        Dma_ReadRomChunks(sSpeciesCloseUpCamData + BattleActor_GetSideIndex(arg0) * 0x20, p3, p3 + 0x20, 0); Port_SwapSpeciesOffsets(sSpeciesCloseUpCamData + BattleActor_GetSideIndex(arg0) * 0x20); // PORT
        Dma_ReadRomChunks(sSpeciesMetricsData + BattleActor_GetSideIndex(arg0) * 0x30, p1, p1 + 0x30, 0); Port_SwapSpeciesScales(sSpeciesMetricsData + BattleActor_GetSideIndex(arg0) * 0x30); // PORT
        if (arg0->unk_658 != 0xFC || arg0->unk_65C == 0xFC) { // PORT: or a doll in place of a missing model
            Dma_ReadRomChunks(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20, p2, p2 + 0x20, 0); Port_SwapSpeciesE98(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20); // PORT
        }
    } else {
        Dma_ReadRomChunks(sSpeciesSpecialCueAnchors + BattleActor_GetSideIndex(arg0) * 0x50, p4, p4 + 0x50, 0);
        Dma_ReadRomChunks(sSpeciesCloseUpCamData + BattleActor_GetSideIndex(arg0) * 0x20, p3, p3 + 0x20, 0); Port_SwapSpeciesOffsets(sSpeciesCloseUpCamData + BattleActor_GetSideIndex(arg0) * 0x20); // PORT
        Dma_ReadRomChunks(sSpeciesMetricsData + BattleActor_GetSideIndex(arg0) * 0x30, p1, p1 + 0x30, 0); Port_SwapSpeciesScales(sSpeciesMetricsData + BattleActor_GetSideIndex(arg0) * 0x30); // PORT
        if (arg0->unk_658 != 0xFC || arg0->unk_65C == 0xFC) { // PORT: as above
            Dma_ReadRomChunks(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20, p2, p2 + 0x20, 0); Port_SwapSpeciesE98(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20); // PORT
            *(f32 *)(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20 + 8) *= -1.0f;
            *(s16 *)(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20 + 2) *= -1;
            if (*(s16 *)(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20 + 0x12) /* PORT: D_84193EAA is an N64 alias */ != 0x200) {
                p2 = (u8 *)((((s32)((*(s16 *)(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20 + 0x12) /* PORT: D_84193EAA is an N64 alias */ * 0x20 - 0x40) + &D_5730)) & 0xFFFFFF) + (s32)&D_49B780);
                Dma_ReadRomChunks(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20, p2, p2 + 0x20, 0); Port_SwapSpeciesE98(sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20); // PORT
            }
        }
    }
    arg0->unk_67C = sSpeciesSpecialCueAnchors + BattleActor_GetSideIndex(arg0) * 0x50; // PORT: the pointers here were s32
    BattleAnim_SetActorCameraDataPtr(arg0, sSpeciesCloseUpCamData + BattleActor_GetSideIndex(arg0) * 0x20);
    BattleAnim_SetActorMetricsDataPtr(arg0, sSpeciesMetricsData + BattleActor_GetSideIndex(arg0) * 0x30);
    if (arg0->unk_658 != 0xFC || arg0->unk_65C == 0xFC) { // PORT: as above
        BattleAnim_SetActorAuxDataPtr(arg0, sSpeciesThumbnailFraming + BattleActor_GetSideIndex(arg0) * 0x20);
    }
}

s32 BattleAnim_IsResourceLoadBusy(ActivePokemon *arg0) {
    return sMoveResourceRequest.flags & 0xD0; // PORT: was sMoveResourceRequestFlags
}

extern s32 SceneLoader_PollResourceListRequest(SceneBackgroundRequest *);
s32 BattleAnim_PollResourceListLoad(ActivePokemon *arg0) {
    SceneLoader_PollResourceListRequest(&sMoveResourceRequest);
    return sMoveResourceRequest.flags & 0xC0; // PORT: was sMoveResourceRequestFlags
}

extern void BattleAnim_RegisterAllAssetTables(SceneBackgroundRequest *);

s32 BattleAnim_TryCommitLoadedResources(ActivePokemon *arg0) {
    extern void Port_XcheckEffectLoad(int);
    s32 pending = BattleAnim_PollResourceListLoad(arg0);
    Port_XcheckEffectLoad(pending == 0);
    if (pending == 0) {
        BattleAnim_RegisterAllAssetTables(&sMoveResourceRequest);
        return 1;
    }
    return 0;
}

extern void BattleAnim_RequestMoveResourcesDefault(SceneBackgroundRequest *, s16);
void BattleAnim_RequestBaseResourceList(s32 arg0) {
    BattleSnapshot_SetDuration(0xFFFF);
    BattleAnim_RequestMoveResourcesDefault(&sMoveResourceRequest, 0);
}

extern void BattleAnim_RequestMoveResources(SceneBackgroundRequest *, s16);
void BattleAnim_RequestMoveResourceList(ActivePokemon *arg0) {
    BattleSnapshot_SetDuration(0xFFFF);
    BattleAnim_RequestMoveResources(&sMoveResourceRequest, arg0->unk_618);
}

extern u8 Move_GetEffect(u8);
void BattleAnim_RequestHitResourceList(ActivePokemon *arg0) {
    BattleSnapshot_SetDuration(0xFFFF);
    if (arg0->unk_618 != 0xF8) {
        if (Move_GetEffect(sActiveSnapshotPtr[8]) != 0x4D &&
            Move_GetEffect(sActiveSnapshotPtr[8]) != 0x1D) {
            return;
        }
    }
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_RequestMoveResources(&sMoveResourceRequest, arg0->unk_618);
}

void BattleAnim_RequestResourceListById(s32 arg0) {
    BattleAnim_RequestMoveResources(&sMoveResourceRequest, (s16)arg0);
}

extern u8 sSendOutCamTrackBuffer[];
extern u8 D_49B780[];
extern void Dma_ReadRomChunks(u8 *, u8 *, u8 *, s32);
void BattleAnim_LoadCameraTrackResource(u8 arg0) {
    u8 *rom;
    if (sBattleArenaId == 20 && arg0 == 0) arg0 = 1;
    if (sBattleArenaId == 25 && arg0 == 3) arg0 = 1;
    sSendOutCamTrackId = arg0;
    rom = D_49B780 + (sSendOutCamTrackRomOffsets[sSendOutCamTrackId] & 0xFFFFFF);
    Dma_ReadRomChunks(sSendOutCamTrackBuffer, rom, rom + sSendOutCamTrackDescs[sSendOutCamTrackId][12], 0); // PORT: was sSendOutCamTrackByteSizes[n][0], the same halfword
    // PORT: the track is six channels of s16 keyframes (BattleCam_StepSendOutTrack), big-endian in ROM: swap them to host order.
    Port_SwapHalves(sSendOutCamTrackBuffer, (u16)sSendOutCamTrackDescs[sSendOutCamTrackId][12] / 2);
}

extern u8 D_49B780[];
extern u8 sBattleCameraPresets[];
extern void Dma_ReadRomChunks(u8 *, u8 *, u8 *, s32);
void BattleAnim_LoadSpeciesCameraPreset(ActivePokemon *arg0) {
    u8 *rom;
    unk_func_84113658 *destination;
    unk_func_84113658 record;
    rom = D_49B780 + (((u32)D_E0A0 + (arg0->displayObject.modelId - 1) * 16) & 0xFFFFFF);
    Dma_ReadRomChunks((u8 *)&record, rom, rom + 16, 0);
    destination = (unk_func_84113658 *)(sBattleCameraPresets + 1092);
    destination->unk_00 = record.unk_00;
    destination->unk_02 = record.unk_02;
    destination->unk_04 = record.unk_04;
    destination->unk_08 = record.unk_08;
    destination->unk_0A = record.unk_0A;
    destination->unk_0C = record.unk_0C;
}

extern u8 * sActiveSnapshotPtr;
void BattleAnim_ClearStaleStatusEffects(ActivePokemon *arg0) {
    s32 index;
    if ((arg0->unk_7F4 & 0x10) != 0) {
        index = BattleActor_GetSideIndex(arg0);
        if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) == 0) { arg0->unk_7F4 &= 0xFFEF; BattleAnim_PruneOwnerPersistentEffects(arg0); }
    }
    if ((arg0->unk_7F4 & 0x20) != 0) {
        index = BattleActor_GetSideIndex(arg0);
        if (*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x10) != 0x20) { arg0->unk_7F4 &= 0xFFDF; BattleAnim_PruneOwnerPersistentEffects(arg0); }
    }
    if ((arg0->unk_7F4 & 0x40) != 0) {
        index = BattleActor_GetSideIndex(arg0);
        if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x10) & 7) == 0) { arg0->unk_7F4 &= 0xFFBF; BattleAnim_PruneOwnerPersistentEffects(arg0); }
    }
}

void func_841137F0(ActivePokemon *arg0) {}

extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
void BattleAnim_LoopIdleAnimation(ActivePokemon *arg0) { if ((arg0->unk_7E8 % 0xC8) == 0) { BattleAnim_SetActorEventTrack(arg0, (arg0->animationRecords)[0x139D]); BattleAnim_SetActorEventFrame(arg0, 0); } if (ModelAnim_IsFinished(arg0) != 0) { if (arg0->displayObject.unk_040.unk_00 != (arg0->animationRecords)[0x139C]) { BattleAnim_SetActorAnimation(arg0, (arg0->animationRecords)[0x139C]); } else { BattleAnim_SetActorFrameWithVoice(arg0, 0); } } }

extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
void BattleAnim_LoopFlyingIdleAnimation(ActivePokemon *arg0) { if ((arg0->unk_7E8 % 0xC8) == 0) { BattleAnim_SetActorEventTrack(arg0, (arg0->animationRecords)[0x1479]); BattleAnim_SetActorEventFrame(arg0, 0); } if (ModelAnim_IsFinished(arg0) != 0 || arg0->displayObject.unk_040.unk_00 != (arg0->animationRecords)[0x1478]) { BattleAnim_SetActorAnimation(arg0, (arg0->animationRecords)[0x1478]); BattleAnim_SetActorFrameWithVoice(arg0, 0); } }

extern void BattleAnim_PlayActorCueAtFrame(ActivePokemon *, s32, s32);
void BattleAnim_HoldDiglettBurrowPose(ActivePokemon *arg0) {
    s32 index;

    index = BattleActor_GetSideIndex(arg0);
    if (((*(u16 *)((u8 *)(sActiveSnapshotPtr) + (index << 4) + 0x12)) & 4) != 0) {
        if (arg0->displayObject.modelId == 0x32) {
            BattleAnim_PlayActorCueAtFrame(arg0, 0x102, 0x28);
            return;
        }
    }
    index = BattleActor_GetSideIndex(arg0);
    if (((*(u16 *)((u8 *)(sActiveSnapshotPtr) + (index << 4) + 0x12)) & 4) != 0) {
        if (arg0->displayObject.modelId == 0x33) {
            BattleAnim_PlayActorCueAtFrame(arg0, 0x102, 0x30);
        }
    }
}

extern void BattleAnim_PlayActorCueAtFrame(ActivePokemon *, s32, s32);
extern void BattleActor_HideAndPauseStatusVfx();
extern u8 * sActiveSnapshotPtr;
s32 BattleAnim_ApplyStatusOrStatePose(ActivePokemon *arg0) {
    s32 result;
    s32 index;
    result = 0;
    index = BattleActor_GetSideIndex(arg0);
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 2) != 0) { BattleAnim_LoopFlyingIdleAnimation(arg0); result = 1; goto done; }
    index = BattleActor_GetSideIndex(arg0);
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) != 0 && arg0->displayObject.modelId != 0x32 && arg0->displayObject.modelId != 0x33) { BattleActor_HideAndPauseStatusVfx(arg0); result = 1; goto done; }
    index = BattleActor_GetSideIndex(arg0);
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) != 0 && arg0->displayObject.modelId == 0x32) { BattleAnim_PlayActorCueAtFrame(arg0, 0x102, 0x28); result = 1; goto done; }
    index = BattleActor_GetSideIndex(arg0);
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) != 0 && arg0->displayObject.modelId == 0x33) { BattleAnim_PlayActorCueAtFrame(arg0, 0x102, 0x30); result = 1; goto done; }
    index = BattleActor_GetSideIndex(arg0);
    if (*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x10) == 0x20) { BattleAnim_ApplyFreezePose(arg0); result = 1; goto done; }
    index = BattleActor_GetSideIndex(arg0);
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x10) & 7) != 0) { BattleAnim_ApplySleepPose(arg0); result = 1; goto done; }
    index = BattleActor_GetSideIndex(arg0);
    if (*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x0E) == 0) { BattleActor_HideAndPauseStatusVfx(arg0); result = 1; }
done: return result;
}

void BattleAnim_EnterIdleState(ActivePokemon *arg0) {
    if ((BattleAnim_ApplyStatusOrStatePose(arg0) == 0) && ((arg0->displayObject.unk_040.unk_00) != 0)) {
        BattleAnim_PlayActorCueRecord(arg0, 0xFB);
    }
    BattleAnim_ClearStaleStatusEffects(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_PlayActorCueRecord(ActivePokemon *, s32);
void BattleAnim_EnterMinimizedIdleState(ActivePokemon *arg0) {
    s32 index;

    if ((BattleAnim_ApplyStatusOrStatePose(arg0) == 0) && (arg0->displayObject.unk_040.unk_00 != 0)) {
        BattleAnim_PlayActorCueRecord(arg0, 0xFB);
    }
    BattleAnim_ClearStaleStatusEffects(arg0);
    index = BattleActor_GetSideIndex(arg0);
    if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 8) != 0) {
        Vec3f_SetComponentsDuplicate((f32 *)&arg0->displayObject.unk_030.x,
            0.8000000119f, 0.8000000119f, 0.8000000119f);
    }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

void BattleAnim_UpdateIdleLoop(ActivePokemon *arg0) {
    if (BattleAnim_ApplyStatusOrStatePose(arg0) == 0) {
        BattleAnim_LoopIdleAnimation(arg0);
    }
}

void BattleAnim_ResetActorToIdlePose(ActivePokemon *arg0) {
    if ((BattleAnim_ApplyStatusOrStatePose(arg0) == 0) && ((arg0->displayObject.unk_040.unk_00) != 0)) {
        BattleAnim_PlayActorCueRecord(arg0, 0xFB);
    }
    BattleAnim_ClearStaleStatusEffects(arg0);
}

extern void BattleAnim_RequestResourceListById(s32);
extern u8 sIdleWeatherSpawned;
extern u8 * sActiveSnapshotPtr;
void BattleAnim_RequestWeatherVfxResources(ActivePokemon *arg0) {
    s32 index;
    if (sIdleWeatherSpawned == 0) { BattleAnim_ClearActiveEffects(); }
    if (sIdleWeatherSpawned == 0) {
        index = BattleActor_GetSideIndex(arg0);
        if (((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12)) & 0x10) != 0) { BattleAnim_RequestResourceListById(0x11C); }
        else { index = BattleActor_GetSideIndex(arg0); if (((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12)) & 0x20) != 0) { BattleAnim_RequestResourceListById(0x11E); } else { index = BattleActor_GetSideIndex(arg0); if (((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12)) & 0x40) != 0) BattleAnim_RequestResourceListById(0x11D); } }
    }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_LoadSpeciesCameraPreset(ActivePokemon *);
// PORT: BattleDispatch_GetActorBySide is declared by the port (merge)
extern void Announcer_CommentOnTimeUp(void);
extern u32 Math_NextLcg(void);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleSnapshot_SetDuration(s32);
extern u8 sIdleWeatherSpawned;
extern u8 * sActiveSnapshotPtr;
void BattleAnim_ConfigureGuardedCategoryCamera(ActivePokemon *arg0) {
    u8 blocked = 0;
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) return;
    if (sIdleWeatherSpawned == 0) {
        if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 16) != 0) BattleAnim_QueueEventAnim(284, arg0);
        else if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 32) != 0) BattleAnim_QueueEventAnim(286, arg0);
        else if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 64) != 0) BattleAnim_QueueEventAnim(285, arg0);
    }
    sIdleWeatherSpawned = 1;
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
    case 104:
        Announcer_CommentOnTimeUp();
        BattleSnapshot_SetDuration(150);
        BattleAnim_SetMainCameraStageSet(arg0, 4);
        BattleAnim_SetActorCallbackSet((void *)sSide1BattleActor, 0);
        BattleAnim_SetActorCallbackSet((void *)sSide0BattleActor, 0);
        break;
    case 105:
        BattleSnapshot_SetDuration(150);
        Announcer_CommentOnBattleEnd();
        BattleAnim_SetMainCameraStageSet(arg0, 4);
        BattleAnim_SetActorCallbackSet((void *)sSide1BattleActor, 0);
        BattleAnim_SetActorCallbackSet((void *)sSide0BattleActor, 0);
        break;
    case 92:
        BattleSnapshot_SetDuration(300);
        BattleAnim_SetMainCameraStageSet(arg0, 4);
        BattleAnim_SetActorCallbackSet((void *)sSide1BattleActor, 0);
        BattleAnim_SetActorCallbackSet((void *)sSide0BattleActor, 0);
        break;
    case 93:
        BattleSnapshot_SetDuration(300);
        BattleAnim_SetActorCallbackSet((void *)sSide1BattleActor, 0);
        BattleAnim_SetActorCallbackSet((void *)sSide0BattleActor, 0);
        BattleAnim_SetMainCameraStageSet(arg0, 8);
        break;
    case 94:
        BattleSnapshot_SetDuration(300);
        BattleAnim_SetActorCallbackSet((void *)sSide1BattleActor, 0);
        BattleAnim_SetActorCallbackSet((void *)sSide0BattleActor, 0);
        BattleAnim_SetMainCameraStageSet(arg0, 9);
        break;
    case 95:
        if (BattleDispatch_IsSideFrozen(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideUnderground(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideFainted(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            BattleSnapshot_SetDuration(45);
            sMainCamController->unk_98 = sIdleRoarCamPresetPool[Math_NextLcg() % 7U];
            if (sMainCamController->unk_98 == 5) {
                BattleAnim_SetActorCallbackSet((void *)BattleActor_GetOpponent(arg0), 0);
                BattleAnim_SetMainCameraStageSet(arg0, 12);
                if (BattleDispatch_IsSideFrozen(BattleActor_GetSideIndex(arg0)) != 0 || BattleDispatch_IsSideSleeping(BattleActor_GetSideIndex(arg0)) != 0) BattleAnim_SetActorCallbackSet(arg0, 0);
                else BattleAnim_SetActorCallbackSet(arg0, 1);
            } else {
                BattleAnim_SetMainCameraStageSet(arg0, 0);
                if (BattleDispatch_IsSideFrozen(BattleActor_GetSideIndex(arg0)) != 0 || BattleDispatch_IsSideSleeping(BattleActor_GetSideIndex(arg0)) != 0) BattleAnim_SetActorCallbackSet(arg0, 0);
                else BattleAnim_SetActorCallbackSet(arg0, 1);
            }
        }
        break;
    case 96:
        if (BattleDispatch_IsSideFlying(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideUnderground(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideFainted(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            BattleSnapshot_SetDuration(61);
            sMainCamController->unk_98 = sIdleOrbitCamPresetPool[Math_NextLcg() % 6U];
            BattleAnim_SetMainCameraStageSet(arg0, 0);
            BattleAnim_SetActorCallbackSet(arg0, 0);
        }
        break;
    case 97:
        if (BattleDispatch_IsSideFlying(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideUnderground(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideFainted(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideFrozen(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            BattleSnapshot_SetDuration(61);
            BattleAnim_SetMainCameraStageSet(arg0, 7);
            BattleAnim_SetActorCallbackSet(arg0, 0);
        }
        break;
    case 98:
        if (BattleDispatch_IsSideFlying(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideUnderground(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideFainted(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideSleeping(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideFrozen(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            BattleSnapshot_SetDuration(100);
            BattleAnim_SetMainCameraStageSet(BattleDispatch_GetActorBySide(BattleActor_GetSideIndex(arg0)), 14);
            BattleAnim_SetActorCallbackSet((void *)BattleActor_GetOpponent(arg0), 0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
        }
        break;
    case 100:
        BattleSnapshot_SetDuration(80);
        BattleAnim_SetMainCameraStageSet(arg0, 28);
        BattleAnim_SetActorCallbackSet((void *)sSide1BattleActor, 0);
        BattleAnim_SetActorCallbackSet((void *)sSide0BattleActor, 0);
        break;
    case 99:
        if (BattleDispatch_IsSideFlying(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideUnderground(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideFainted(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideSleeping(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (BattleDispatch_IsSideFrozen(BattleActor_GetSideIndex(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            BattleAnim_LoadSpeciesCameraPreset(arg0);
            BattleSnapshot_SetDuration(50);
            sMainCamController->unk_98 = 39;
            BattleAnim_SetMainCameraStageSet(arg0, 12);
            BattleAnim_SetActorCallbackSet((void *)BattleActor_GetOpponent(arg0), 0);
            BattleAnim_SetActorCallbackSet(arg0, 0);
        }
        break;
    }
    if (blocked != 0) arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

void BattleAnim_TriggerMoveEffectAndSfx(ActivePokemon *arg0) {
    extern void BattleAnim_QueueMoveAttack(s32, ActivePokemon *, ActivePokemon *);
    extern void Audio_PlayMoveSound(int, u32, s32, ...);
    ActivePokemon *result;

    result = BattleActor_GetOpponent(arg0);
    BattleAnim_QueueMoveAttack(arg0->unk_618, arg0, result);
    if ((sActiveSnapshotPtr[9] & 7) == 1) {
        Audio_PlayMoveSound(arg0->unk_618,
            arg0->unk_658, 2, arg0);
        return;
    }
    Audio_PlayMoveSound(arg0->unk_618,
        arg0->unk_658, 0, arg0);
}

extern void Audio_PlayMoveSound(int, u32, s32, ...);
void BattleAnim_PlayMoveSfxOnly(ActivePokemon *arg0) {
    if (((*(u8 *)((u8 *)(sActiveSnapshotPtr) + (9))) & 7) == 1) {
        Audio_PlayMoveSound((arg0->unk_618), (arg0->unk_658), 2, arg0);
        return;
    }
    Audio_PlayMoveSound((arg0->unk_618), (arg0->unk_658), 0, arg0);
}

extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *);
void BattleAnim_ApplyAnimationRecord(ActivePokemon *arg0, s32 index) {
    u8 *entry;

    Port_XcheckAnimationRecord(arg0 == sSide0BattleActor, index);

    entry = arg0->animationRecords + index * 20;
    arg0->unk_616 = entry[0];
    arg0->unk_617 = entry[1];
    arg0->unk_619 = entry[11];
    arg0->unk_61A = entry[10];
    arg0->unk_61B = entry[6];
    arg0->unk_620 = entry[9];
    arg0->unk_61C = entry[2];
    arg0->unk_61D = entry[3];
    arg0->unk_628 = entry[12];
    arg0->unk_62A = entry[13];
    arg0->unk_62C = entry[14];
    arg0->unk_661 = entry[15];
    ((ActivePokemon *)BattleActor_GetOpponent(arg0))->unk_628 = (((ActivePokemon *)BattleActor_GetOpponent(arg0))->animationRecords)[index * 20 + 16];
    ((ActivePokemon *)BattleActor_GetOpponent(arg0))->unk_62A = (((ActivePokemon *)BattleActor_GetOpponent(arg0))->animationRecords)[index * 20 + 17];
    ((ActivePokemon *)BattleActor_GetOpponent(arg0))->unk_62C = (((ActivePokemon *)BattleActor_GetOpponent(arg0))->animationRecords)[index * 20 + 18];
    ((ActivePokemon *)BattleActor_GetOpponent(arg0))->unk_661 = (((ActivePokemon *)BattleActor_GetOpponent(arg0))->animationRecords)[index * 20 + 19];
}

extern void BattleAnim_SelectCameraPreset(BattleCameraController *, u16);
extern void BattleAnim_ApplyAnimationRecord(ActivePokemon *, s32);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
void BattleAnim_ConfigureMoveTransform(ActivePokemon *arg0) {
    u8 id;
    if ((arg0->unk_7EC & 1) == 0) {
        BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16(D_841849B6 + (arg0->unk_618 * 8))); // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
        id = arg0->unk_618;
        if (id == 0x39) { arg0->unk_61F = 10; }
        else if (id == 0x42) { arg0->unk_61F = 4; }
        else if (id == 0x45) { arg0->unk_61F = 8; }
        else if (id == 0x60) { arg0->unk_61F = 13; }
        else if (id == 0x61) { arg0->unk_61F = 6; }
        else if (id == 0x68) { arg0->unk_61F = 7; }
        else if (id == 0x6E && BattleScene_U16ArrayContains(arg0->displayObject.modelId, sWithdrawBuiltInShellSpecies, 6) == 0) {
            arg0->unk_61F = 12;
        }
        else if (arg0->unk_618 == 0x7F) { arg0->unk_61F = 14; }
        else if (arg0->unk_618 == 0xB9) { arg0->unk_61F = 25; }
        else if (arg0->unk_618 == 0xE5) { arg0->unk_61F = 19; }
        else if (arg0->unk_618 == 0x6B) { arg0->unk_61F = 9; }
        else if (arg0->unk_618 == 0xBB) { arg0->unk_61F = 26; }
        else if (arg0->unk_618 == 0xC2) { arg0->unk_61F = 24; }
        else { arg0->unk_61F = 0xFF; }
        BattleAnim_ApplyAnimationRecord(arg0, arg0->unk_618 - 1);
    }
}

void BattleAnim_StartMoveResourceLoad(ActivePokemon *arg0) {
    (arg0->unk_618) = (u8) (*(u8 *)((u8 *)(sActiveSnapshotPtr) + (8)));
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_RequestMoveResourceList(arg0);
    (arg0->unk_7F6) = 5;
    (arg0->unk_7E8) = 0;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SyncActiveSubstituteModel(ActivePokemon *arg0);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_BeginMoveExecution(ActivePokemon *a){s32 i;if(!BattleAnim_TryCommitLoadedResources(a))return;if(a->unk_618==164)BattleAnim_SyncActiveSubstituteModel(a);else BattleAnim_RestoreFromSubstitute(a);BattleAnim_ConfigureMoveTransform(a);BattleAnim_ResetOpponentToIdle(a);if(sMainCamController->unk_98!=33){if(a->unk_618==19){sMainCamController->unk_98=14;BattleAnim_SetMainCameraStageSet(a,5);}else if(a->unk_618==57)BattleAnim_SetMainCameraStageSet(a,13);else if(a->unk_618==127)BattleAnim_SetMainCameraStageSet(a,3);else if(a->unk_618==229)BattleAnim_SetMainCameraStageSet(a,17);else BattleAnim_SetMainCameraStageSet(a,0);}if(a->unk_618==19)a->unk_7F4|=8;a->unk_7E8=0;if(a->unk_619<0){a->unk_7E8=a->unk_619;BattleAnim_PlayRecordAlignedFrame(a,251,-a->unk_7E8);}a->unk_7F6=0;a->unk_61A=a->unk_61A-a->unk_61B;a->unk_619=a->unk_619-a->unk_61B;BattleSnapshot_SetDuration(600);if(a->unk_618==156)BattleAnim_PlayRecordAlignedFrame(a,251,a->unk_619);else if(a->unk_618==173){i=BattleActor_GetSideIndex(a);if((*(u16 *)((u8 *)sActiveSnapshotPtr+(i<<4)+16)&7)!=0)BattleAnim_ApplySleepPose(a);}a->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;}

extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void Announcer_HandleMoveEvent(s32, s32, u32, s32);
extern void Model_SetEnvMapMode();
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
extern void BattleAnim_HideOwnerStatusEffect(ActivePokemon *, s32);
extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern void BattleAnim_SetActorAnimation(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateMoveTimeline(ActivePokemon *arg0) {
    if (arg0->unk_7E8 == 0) {
        Announcer_HandleMoveEvent((u8)BattleActor_GetSideIndex(arg0), arg0->unk_618, arg0->displayObject.modelId, 0);
        BattleAnim_SetActorAnimation(arg0, arg0->unk_616);
        BattleAnim_SetActorEventTrack(arg0, arg0->unk_617);
        BattleAnim_SetActorEventFrame(arg0, arg0->unk_61B);
        BattleAnim_SetActorFrameWithVoice(arg0, arg0->unk_61B);
        if (arg0->unk_618 == 185) BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        if (arg0->unk_618 == 173 && (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0) BattleAnim_ApplySleepPose(arg0);
    }
    if (arg0->unk_7E8 == arg0->unk_620 && (sActiveSnapshotPtr[9] & 8) != 0) {
        Audio_PlayBattleSfx(15, 0, 0);
        BattleAnim_QueueEventAnim(252, arg0);
    }
    if (arg0->unk_619 + 1 == arg0->unk_7E8 && sMainCamController->unk_98 == 4) sMainCamController->unk_88 = 60.0f;
    if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0 && arg0->unk_619 + 1 == arg0->unk_7E8 && arg0->unk_618 != 156) BattleAnim_HideOwnerStatusEffect(arg0, 2);
    if (arg0->unk_619 == arg0->unk_7E8) {
        if (arg0->unk_618 == 226 && (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0) {
            BattleAnim_ResumeActorAnimation(arg0);
            BattleAnim_ReleaseOwnerPersistentEffects(arg0);
        }
        if (arg0->unk_618 != 185 && arg0->unk_618 != 187) BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        BattleCam_SetShakeAmplitude(0.0f);
        if (arg0->unk_618 == 89 || arg0->unk_618 == 90) BattleCam_SetShakeAmplitude(45.0f);
        if (arg0->unk_618 == 222 || arg0->unk_618 == 175 || arg0->unk_618 == 218 || arg0->unk_618 == 216) BattleCam_SetShakeAmplitude(55.0f);
        if (arg0->unk_618 == 106) Model_SetEnvMapMode(arg0, 1);
        if (BattleScene_U16ArrayContains(arg0->unk_618, sActorRenderFlag2Moves, 10) != 0) arg0->displayObject.unk_000.unk_02 |= 2;
        if (arg0->unk_618 == 110) {
            if (BattleScene_U16ArrayContains(arg0->displayObject.modelId, sWithdrawBuiltInShellSpecies, 6) == 0) BattleAnim_TriggerMoveEffectAndSfx(arg0);
            else BattleAnim_PlayMoveSfxOnly(arg0);
        } else if (arg0->unk_618 == 122) {
            if (BattleScene_U16ArrayContains(arg0->displayObject.modelId, sLickBuiltInTongueSpecies, 14) == 0) BattleAnim_TriggerMoveEffectAndSfx(arg0);
            else BattleAnim_PlayMoveSfxOnly(arg0);
        } else if (arg0->unk_618 == 205) {
            if (BattleScene_U16ArrayContains(arg0->displayObject.modelId, sRolloutBuiltInBallSpecies, 6) == 0) BattleAnim_TriggerMoveEffectAndSfx(arg0);
            else BattleAnim_PlayMoveSfxOnly(arg0);
        } else if (arg0->unk_618 == 174) {
            if ((sActiveSnapshotPtr[9] & 128) != 0) BattleAnim_TriggerMoveEffectAndSfx(arg0);
        } else BattleAnim_TriggerMoveEffectAndSfx(arg0);
    }
    if (arg0->unk_619 + 15 == arg0->unk_7E8 && arg0->unk_618 == 243) Model_SetEnvMapMode(arg0, 2);
    if (arg0->unk_619 + 1 == arg0->unk_7E8 && (arg0->unk_618 == 232 || arg0->unk_618 == 231 || arg0->unk_618 == 211)) Model_SetEnvMapMode(arg0, 2);
    if (BattleScene_U16ArrayContains(arg0->unk_618, sDelayedEventSignalMoves, 14) == 0) {
        if ((s32) arg0->unk_61A - 30 >= arg0->unk_619) {
            if (arg0->unk_619 == arg0->unk_7E8) BattleAnim_SignalPrimaryEventFlag(arg0);
        } else {
            if (arg0->unk_7E8 == 0) BattleAnim_SignalPrimaryEventFlag(arg0);
        }
    } else {
        if (arg0->unk_618 == 153 || arg0->unk_618 == 120) {
            if (arg0->unk_61A < arg0->unk_619 + 30) {
                if (arg0->unk_619 == arg0->unk_7E8) BattleAnim_SignalPrimaryEventFlag(arg0);
            } else {
                if (arg0->unk_619 + 30 == arg0->unk_7E8) BattleAnim_SignalPrimaryEventFlag(arg0);
            }
        }
        if (arg0->unk_618 == 135) {
            if (arg0->unk_61A < arg0->unk_619 + 70) {
                if (arg0->unk_619 == arg0->unk_7E8) BattleAnim_SignalPrimaryEventFlag(arg0);
            } else {
                if (arg0->unk_619 + 70 == arg0->unk_7E8) BattleAnim_SignalPrimaryEventFlag(arg0);
            }
        }
        if (arg0->unk_618 == 208) {
            if (arg0->unk_61A < arg0->unk_619 + 54) {
                if (arg0->unk_619 == arg0->unk_7E8) BattleAnim_SignalPrimaryEventFlag(arg0);
            } else {
                if (arg0->unk_619 + 54 == arg0->unk_7E8) BattleAnim_SignalPrimaryEventFlag(arg0);
            }
        }
        if (arg0->unk_618 == 234 || arg0->unk_618 == 235 || arg0->unk_618 == 236) {
            if (arg0->unk_61A < arg0->unk_619 + 95) {
                if (arg0->unk_619 == arg0->unk_7E8) BattleAnim_SignalPrimaryEventFlag(arg0);
            } else {
                if (arg0->unk_619 + 95 == arg0->unk_7E8) BattleAnim_SignalPrimaryEventFlag(arg0);
            }
        }
    }
    if (arg0->unk_61A == 0) {
        if (ModelAnim_IsFinished(arg0) != 0) {
            arg0->unk_7F4 &= 0xFFF7;
            arg0->unk_7F4 &= 0xFFFE;
            arg0->unk_7F6 = 4;
            BattleAnim_FinishActorAction(arg0);
            if (arg0->unk_618 == 185 || arg0->unk_618 == 104) arg0->displayObject.materialAlpha = 255;
        }
    } else {
        if (arg0->unk_618 == 173 && (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0) BattleAnim_LoopFullSleepAnim(arg0);
        else {
            if (ModelAnim_IsFinished(arg0) != 0) BattleAnim_PlayActorCueRecord(arg0, 251);
        }
        if (arg0->unk_61A == arg0->unk_7E8) {
            arg0->unk_7F4 &= 0xFFF7;
            arg0->unk_7F4 &= 0xFFFE;
            arg0->unk_7F6 = 4;
            BattleAnim_FinishActorAction(arg0);
            if (arg0->unk_618 == 185 || arg0->unk_618 == 104) arg0->displayObject.materialAlpha = 255;
        }
    }
    if (arg0->unk_618 == 185) {
        if (arg0->unk_7E8 > 0) BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    } else if (arg0->unk_618 == 187) {
        if (arg0->unk_619 + 51 == arg0->unk_7E8) BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        if (arg0->unk_7E8 >= arg0->unk_619 + 51) BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    } else {
        if (arg0->unk_7E8 >= arg0->unk_619) BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    }
}

extern void BattleAnim_QueueMoveAttack(s32, ActivePokemon *, ActivePokemon *);
extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0);
extern ActivePokemon *BattleActor_GetOpponent();
void BattleAnim_UpdateTimedFinishPhase(ActivePokemon *object) {
    ActivePokemon *arg0 = object;
    if (arg0->unk_619 == arg0->unk_7E8) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_SignalSecondaryEventFlag(arg0);
        if (sMainCamController->unk_98 == 4) sMainCamController->unk_88 = 60.0f;
        BattleAnim_QueueMoveAttack(arg0->unk_618, arg0, BattleActor_GetOpponent(arg0));
        Audio_PlayBattleSfx(12, arg0->displayObject.modelId, 0);
        BattleAnim_StartSleepAnimation(arg0);
        BattleAnim_QueueEventAnim(256, arg0);
        arg0->unk_7F4 |= 0x40;
    }
    BattleAnim_LoopFullSleepAnim(arg0);
    if (arg0->unk_61A == 0) {
        if (ModelAnim_IsFinished(arg0) != 0) {
            arg0->unk_7F4 &= ~1;
            arg0->unk_7F6 = 4;
            BattleAnim_FinishActorAction(arg0);
        }
    } else {
        if (arg0->unk_61A == arg0->unk_7E8) {
            arg0->unk_7F4 &= ~1;
            arg0->unk_7F6 = 4;
            BattleAnim_FinishActorAction(arg0);
        }
    }
}

extern void BattleAnim_UpdateTimedFinishPhase(ActivePokemon *);
void BattleAnim_UpdateMoveExecution(ActivePokemon *arg0) {
    if ((BattleAnim_IsResourceLoadBusy(arg0) == 0) && ((arg0->unk_7F6) == 0)) {
        if ((arg0->unk_618) == 0x9C) {
            BattleAnim_UpdateTimedFinishPhase(arg0);
            return;
        }
        BattleAnim_UpdateMoveTimeline(arg0);
    }
}

void BattleAnim_StartFlyCharge(ActivePokemon *arg0) {
    (arg0->unk_618) = 0x13;
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_RequestMoveResourceList(arg0);
    (arg0->unk_7E8) = 0;
    (arg0->unk_7F6) = 5;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_ApplyAnimationRecord(ActivePokemon *, s32);
void BattleAnim_ConfigureFlyAscentRecord(ActivePokemon *arg0) {
    if ((arg0->unk_7EC & 1) == 0) {
        arg0->unk_61F = 3;
        BattleAnim_ApplyAnimationRecord(arg0, 0x100);
    }
}

extern void Announcer_HandleMoveEvent(s32, s32, u32, s32);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_BeginFlyAscent(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) return;
    BattleAnim_RestoreFromSubstitute((void *)arg0);
    BattleAnim_ConfigureFlyAscentRecord(arg0);
    BattleAnim_ResetOpponentToIdle(arg0);
    arg0->unk_7E8 = 0;
    BattleSnapshot_SetDuration(0x258);
    if (sMainCamController->unk_98 != 0x21) {
        sMainCamController->unk_98 = 0;
        BattleAnim_SetMainCameraStageSet(arg0, 3);
    }
    BattleAnim_SetActorEventTrack(arg0, arg0->unk_617);
    BattleAnim_SetActorAnimation(arg0, arg0->unk_616);
    BattleAnim_SetActorEventFrame(arg0, 0);
    BattleAnim_SetActorFrameWithVoice(arg0, 0);
    Announcer_HandleMoveEvent(BattleActor_GetSideIndex(arg0) & 0xFF, 0x13, arg0->displayObject.modelId, 4);
    arg0->unk_7F6 = 0;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_QueueMoveCharge(s32, ActivePokemon *, ActivePokemon *);
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern void Audio_PlayMoveSound(int, u32, s32, ...);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateAscentPhase(ActivePokemon *arg0) {
    ActivePokemon *a = arg0;
    s32 trigger;
    s32 elapsed;
    if (ModelAnim_IsFinished(a) != 0) BattleAnim_PlayActorCueRecord(arg0, 262);
    trigger = a->unk_619;
    elapsed = a->unk_7E8;
    if (trigger == elapsed) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_QueueMoveCharge(a->unk_618, a, BattleActor_GetOpponent(arg0));
        Audio_PlayMoveSound(sActiveSnapshotPtr[8], a->unk_658, 4);
        BattleAnim_InitMovementByType(a, a->unk_61F);
    }
    trigger = a->unk_619;
    elapsed = a->unk_7E8;
    if (elapsed >= trigger) BattleAnim_UpdateMovementByType(a, a->unk_61F);
    if (a->displayObject.unk_024.y - a->unk_650 >= 200.0f) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        a->displayObject.unk_024.y = a->unk_650 + 200.0f;
        BattleAnim_ClearActorTransformState(a);
        a->unk_7E8 = 0;
        a->unk_7F6 = 1;
        BattleAnim_PlayActorCueRecord(arg0, 262);
    }
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *, s32);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_UpdateFlyHoldPhase(ActivePokemon *arg0) {
    s16 var_v0;

    var_v0 = ((ActivePokemon *)arg0)->unk_7E8;
    if (var_v0 == 1) {
        sMainCamController->unk_98 = 8;
        BattleAnim_SetMainCameraStageSet(arg0, 0xF);
        var_v0 = ((ActivePokemon *)arg0)->unk_7E8;
    }
    if (var_v0 == 0x1E) {
        BattleSnapshot_SetDuration(0);
    }
    if (ModelAnim_IsFinished(arg0) != 0) {
        BattleAnim_PlayActorCueRecord(arg0, 0x106);
    }
}

extern void BattleAnim_UpdateAscentPhase(ActivePokemon *);
extern void BattleAnim_UpdateFlyHoldPhase(ActivePokemon *);
void BattleAnim_UpdateFlyCharge(ActivePokemon *arg0) {
    s8 temp_v0;

    if (BattleAnim_IsResourceLoadBusy(arg0) == 0) {
        if ((arg0->unk_618) == 0x13) {
            BattleAnim_ApplyStatusOrStatePose(BattleActor_GetOpponent(arg0));
        }
        temp_v0 = (arg0->unk_7F6);
        switch (temp_v0) {                          /* irregular */
        case 0:
            BattleAnim_UpdateAscentPhase(arg0);
            return;
        case 1:
            BattleAnim_UpdateFlyHoldPhase(arg0);
            break;
        }
    }
}

void BattleAnim_StartDigCharge(ActivePokemon *arg0) {
    (arg0->unk_618) = 0x5B;
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_RequestMoveResourceList(arg0);
    BattleSnapshot_SetDuration(0x258);
    (arg0->unk_7F6) = 5;
    (arg0->unk_7E8) = 0;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

void BattleAnim_ConfigureDigBurrowRecord(ActivePokemon *arg0) {
    if (!((arg0->unk_7EC) & 1)) {
        (sMainCamController->unk_98) = 0x10;
        (arg0->unk_61F) = 5;
        BattleAnim_ApplyAnimationRecord(arg0, 0x102);
    }
}

extern f32 BattleActor_GetModelHeight(ActivePokemon *);
extern void BattleAnim_SetActorAnimation(ActivePokemon *arg0, s32 arg1);
extern void BattleActor_HideAndPauseStatusVfx();
void BattleAnim_UpdateDigSinkDepth(ActivePokemon *arg0) {
    if (ModelAnim_IsFinished(arg0)) {
        BattleAnim_SetActorEventTrack(arg0, *(s8 *)(arg0->animationRecords + 0x139D));
        BattleAnim_SetActorAnimation(arg0, *(u8 *)(arg0->animationRecords + 0x139C));
    }
    if (arg0->displayObject.unk_024.y <= -BattleActor_GetModelHeight(arg0) * 3.0f) {
        arg0->displayObject.unk_000.unk_02 &= ~2;
        BattleActor_HideAndPauseStatusVfx(arg0);
        arg0->unk_7F6 = 3;
        arg0->unk_7E8 = 0;
    }
}

void BattleAnim_UpdateDiglettBurrowFinish(ActivePokemon *arg0)
{
  if (ModelAnim_IsFinished(arg0) != 0) // PORT: was PORT_MISSING_ARG (retail's a0 is still arg0)
  {
    (arg0->displayObject.unk_000.unk_02) = (u8) (((arg0->displayObject.unk_000.unk_02)) & 0xFFFD);
    (arg0->unk_7F6) = 3;
    (arg0->unk_7E8) = 0;
  }
  if (arg0)
  {
  }
}

extern void Announcer_HandleMoveEvent(s32, s32, u32, s32);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_BeginDigBurrow(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) return;
    BattleAnim_RestoreFromSubstitute((void *)arg0);
    BattleAnim_ConfigureDigBurrowRecord(arg0);
    BattleAnim_ResetOpponentToIdle(arg0);
    arg0->unk_7E8 = 0;
    BattleSnapshot_SetDuration(0x258);
    arg0->unk_7F6 = 0;
    if (sMainCamController->unk_98 != 0x21) {
        sMainCamController->unk_98 = 0;
        BattleAnim_SetMainCameraStageSet(arg0, 0);
    }
    BattleAnim_PlayActorCueAtFrame(arg0, 0xFB, Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04) - 0xF); // PORT: end frame (raw BE curve data)
    Announcer_HandleMoveEvent(BattleActor_GetSideIndex(arg0) & 0xFF, 0x5B, arg0->displayObject.modelId, 4);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern s32 BattleActor_GetDefaultFacingAngle(ActivePokemon *);
extern void Audio_PlayMoveSound(int, u32, s32, ...);
extern void BattleAnim_QueueMoveCharge(s32, ActivePokemon *, ActivePokemon *);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SetActorAnimation(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern s32 BattleAnim_IsResourceLoadBusy(ActivePokemon *arg0);
// PORT: BattleAnim_UpdateDiglettBurrowFinish is declared by the port (merge)
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
void BattleAnim_UpdateBurrowTransition(ActivePokemon *arg0) {
    if (BattleAnim_IsResourceLoadBusy(arg0) != 0) return;
    switch (arg0->unk_7F6) {
    case 0:
        if (arg0->unk_7E8 == 25) arg0->unk_7F6 = 1;
        break;
    case 1:
        if (!(arg0->displayObject.modelId == 50 || arg0->displayObject.modelId == 51)) {
            BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
            BattleAnim_QueueMoveCharge(arg0->unk_618, arg0, BattleActor_GetOpponent(arg0));
        }
        if (sMainCamController->unk_98 != 33) {
            sMainCamController->unk_98 = 16;
            BattleAnim_SetMainCameraStageSet(arg0, 2);
        }
        BattleAnim_SetActorEventTrack(arg0, arg0->unk_617);
        BattleAnim_SetActorAnimation(arg0, arg0->unk_616);
        BattleAnim_SetActorEventFrame(arg0, 0);
        BattleAnim_SetActorFrameWithVoice(arg0, 0);
        BattleAnim_SignalPrimaryEventFlag(arg0);
        Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 4);
        arg0->unk_7F6 = 2;
        arg0->unk_7F4 |= 16;
        break;
    case 2:
        if (!(arg0->displayObject.modelId == 50 || arg0->displayObject.modelId == 51)) BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
        if ((arg0->displayObject.modelId == 50 || arg0->displayObject.modelId == 51)) BattleAnim_UpdateDiglettBurrowFinish(arg0);
        else BattleAnim_UpdateDigSinkDepth(arg0);
        break;
    case 3:
        if (arg0->unk_7E8 == 30) {
            BattleAnim_FinishActorAction(arg0);
            arg0->displayObject.unk_01E.y = BattleActor_GetDefaultFacingAngle(arg0);
        }
        break;
    }
}

void BattleAnim_StartDigEmerge(ActivePokemon *arg0) {
    (arg0->unk_7E8) = 0;
    (arg0->unk_7F6) = 5;
    (arg0->unk_618) = 0x5B;
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_RequestMoveResourceList(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

void BattleAnim_ConfigureDigEmergeRecord(ActivePokemon *arg0) { if ((arg0->unk_7EC & 1) == 0) { s32 index = (s32) arg0->unk_618 - 1; sMainCamController->unk_98 = 14; arg0->unk_61F = 255; BattleAnim_ApplyAnimationRecord(arg0, index); } }

extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
void BattleAnim_UpdateDigEmergeFinish(ActivePokemon *arg0) {
    s16 temp_v0;

    temp_v0 = (arg0->displayObject.modelId);
    if ((temp_v0 == 0x32) || (temp_v0 == 0x33)) {
        if (ModelAnim_IsFinished(arg0) != 0) {
            BattleAnim_ReleaseOwnerPersistentEffects(arg0);
            BattleAnim_FinishActorAction(arg0);
            (arg0->unk_7F6) = 1;
        }
    } else if ((arg0->unk_7E8) == 0x19) {
        BattleAnim_ReleaseOwnerPersistentEffects(arg0);
        BattleAnim_FinishActorAction(arg0);
        (arg0->unk_7F6) = 1;
    }
}

extern void Announcer_HandleMoveEvent(s32, s32, u32, s32);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_BeginDigEmerge(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) {
        return;
    }
    BattleAnim_ConfigureDigEmergeRecord(arg0);
    BattleAnim_ResetOpponentToIdle(arg0);
    arg0->unk_7E8 = 0;
    BattleSnapshot_SetDuration(0x258);
    if (sMainCamController->unk_98 != 0x21) {
        BattleAnim_SetMainCameraStageSet(arg0, 6);
    }
    BattleAnim_SetActorEventTrack(arg0, arg0->unk_617);
    BattleAnim_SetActorAnimation(arg0, arg0->unk_616);
    BattleAnim_SetActorFrameWithVoice(arg0, arg0->unk_61B);
    BattleAnim_SetActorEventFrame(arg0, 0);
    Announcer_HandleMoveEvent(BattleActor_GetSideIndex(arg0) & 0xFF, 0x5B, arg0->displayObject.modelId, 0);
    arg0->unk_7F6 = 0;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void Audio_PlayMoveSound(int, u32, s32, ...);
extern void BattleAnim_QueueMoveAttack(s32, ActivePokemon *, ActivePokemon *);
void BattleAnim_UpdateDigEmerge(ActivePokemon *arg0) {
    ActivePokemon *result;
    if (BattleAnim_IsResourceLoadBusy(arg0) != 0) return;
    if (arg0->unk_7F6 != 0) return;
    if (arg0->unk_7E8 == 2) {
        if ((arg0->displayObject.modelId != 0x32) && (arg0->displayObject.modelId != 0x33)) {
            result = BattleActor_GetOpponent(arg0);
            BattleAnim_QueueMoveAttack(arg0->unk_618, arg0, result);
        }
        Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 0);
        BattleAnim_SignalPrimaryEventFlag(arg0);
        arg0->unk_7F4 &= 0xFFEF;
    }
    BattleAnim_UpdateDigEmergeFinish(arg0);
}

extern u8 * sActiveSnapshotPtr;
void BattleAnim_StartChargeMove(ActivePokemon *arg0) {
    (arg0->unk_618) = (u8) (*((u8 *) (((u8 *) sActiveSnapshotPtr) + 8)));
    (arg0->unk_7E8) = 0;
    (arg0->unk_7F6) = 5;
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_RequestMoveResourceList(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}


/* mkdraft:BattleAnim_ConfigureChargeMoveRecord begin */


void BattleAnim_ConfigureChargeMoveRecord(ActivePokemon *arg0) {
    s32 index;

    if ((arg0->unk_7EC & 1) == 0) {
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x16) {
            index = 0xFF;
        }
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x17) {
            index = 0x101;
        }
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x18) {
            index = 0x103;
        }
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x19) {
            index = 0x104;
        }
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x16) {
            BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16((const u8 *)&sRazorWindChargeCamPreset)); // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
        }
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x17) {
            BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16((const u8 *)&sSolarBeamChargeCamPreset)); // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
        }
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x18) {
            BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16((const u8 *)&sSkullBashChargeCamPreset)); // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
        }
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x19) {
            BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16((const u8 *)&sSkyAttackChargeCamPreset)); // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
        }
        arg0->unk_61F = 0xFF;
        BattleAnim_ApplyAnimationRecord(arg0, index);
    }
}
/* mkdraft:BattleAnim_ConfigureChargeMoveRecord end */

extern void Announcer_HandleMoveEvent(s32, s32, u32, s32);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_BeginChargeMove(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) return;
    BattleAnim_RestoreFromSubstitute((void *)arg0);
    BattleAnim_ResetOpponentToIdle(arg0);
    BattleAnim_ConfigureChargeMoveRecord(arg0);
    if (sMainCamController->unk_98 != 0x21) BattleAnim_SetMainCameraStageSet(arg0, 0);
    BattleAnim_SetActorEventTrack(arg0, arg0->unk_617);
    BattleAnim_SetActorAnimation(arg0, arg0->unk_616);
    BattleAnim_SetActorFrameWithVoice(arg0, arg0->unk_61B);
    BattleAnim_SetActorEventFrame(arg0, 0);
    if (arg0->unk_61A == 0) {
        arg0->unk_7E8 = arg0->unk_61B - 1;
        BattleSnapshot_SetDuration(0x258);
    } else {
        arg0->unk_7E8 = arg0->unk_61B;
        BattleSnapshot_SetDuration(0x258);
    }
    Announcer_HandleMoveEvent(BattleActor_GetSideIndex(arg0) & 0xFF, arg0->unk_618, arg0->displayObject.modelId, 4);
    arg0->unk_7F6 = 0;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_QueueMoveCharge(s32, ActivePokemon *, ActivePokemon *);
extern void Model_SetEnvMapMode();
extern void Audio_PlayMoveSound(int, u32, s32, ...);
extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleSnapshot_SetDuration(s32);
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateChargeTimeline(ActivePokemon *arg0) {
    ActivePokemon *a = arg0;
    if (a->unk_619 == a->unk_7E8) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_QueueMoveCharge(a->unk_618, a, BattleActor_GetOpponent(arg0));
        if (sMainCamController->unk_98 == 4) {
            sMainCamController->unk_88 = 60.0f;
        }
        BattleCam_SetShakeAmplitude(0.0f);
        if (sActiveSnapshotPtr[8] == 0x59) {
            BattleCam_SetShakeAmplitude(45.0f);
        }
        if (sActiveSnapshotPtr[8] == 0x6A) {
            Model_SetEnvMapMode(a, 1);
        }
        Audio_PlayMoveSound(a->unk_618, a->unk_658, 4);
    }
    if (a->unk_61A == 0) {
        if (ModelAnim_IsFinished(a)) {
            BattleSnapshot_SetDuration(0);
            BattleAnim_ClearActorTransformState(a);
            a->unk_7E8 = 0;
            a->unk_7F6 = 1;
        }
    } else {
        if (ModelAnim_IsFinished(a)) {
            BattleAnim_PlayActorCueRecord(arg0, 0xFB);
        }
        if (a->unk_61A == a->unk_7E8) {
            BattleSnapshot_SetDuration(0);
            BattleAnim_ClearActorTransformState(a);
            a->unk_7E8 = 0;
            a->unk_7F6 = 1;
        }
    }
}

extern void BattleAnim_PlayActorCueRecord(ActivePokemon *, s32);
void BattleAnim_UpdateChargeMove(ActivePokemon *arg0) {
    extern void BattleAnim_UpdateChargeTimeline(ActivePokemon *);

    if (BattleAnim_IsResourceLoadBusy(arg0) == 0) {
        s8 temp_v0 = arg0->unk_7F6;
        switch (temp_v0) {
        case 0:
            BattleAnim_UpdateChargeTimeline(arg0);
            return;
        case 1:
            if (ModelAnim_IsFinished(arg0) != 0) {
                BattleAnim_PlayActorCueRecord(arg0, 0xFB);
            }
            break;
        }
    }
}

void BattleAnim_ConfigureBeatUpRecord(ActivePokemon *arg0) {
    if ((arg0->unk_7EC & 1) == 0) {
        s32 index = arg0->unk_618 - 1;
        arg0->unk_616 = *(u8 *)(arg0->animationRecords + (index * 0x14));
        BattleAnim_ApplyAnimationRecord(arg0, index);
    }
}

extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_StartBeatUpAllyLoad(ActivePokemon *arg0) {
    f64 reservation;
    u8 index;
    s32 value;

    arg0->unk_618 = sActiveSnapshotPtr[8];
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleSnapshot_SetDuration(0x258);
    arg0->unk_65C = *(u16 *)(((u8 (*)[0x10])sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg0)] + 0xC);
    index = BattleActor_GetSideIndex(arg0);
    value = Port_BattleShiny(BattleActor_GetSideIndex(arg0), Pokemon_IsShinyDvs(*(u16 *)(((u8 (*)[0x10])sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg0)] + 0x14))); // PORT: LZ's shiny choice (hue_choice.c)
    BattleAnim_RequestSpeciesModelLoad(arg0->unk_5C0, arg0->unk_65C, *(Func80041FA0State *)(((u8 (*)[0x10])sActiveSnapshotPtr)[index] + 0x18), value);
    BattleAnim_ReleaseOwnerPersistentEffects(arg0);
    BattleAnim_ResetOpponentToIdle(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SelectCameraPreset(BattleCameraController *, u16);
// PORT: SceneLoader_PollModelLoad is declared in port_types.h
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
void BattleAnim_SwapBeatUpAllyModel(ActivePokemon *arg0) {
    BattleAnim_ApplyStatusOrStatePose(BattleActor_GetOpponent(arg0));
    if (SceneLoader_PollModelLoad(arg0->unk_5C0) != 0) {
        BattleAnim_ResetOpponentToIdle(arg0);
        BattleAnim_ClearEffectsAndFadeSfx();
        BattleAnim_RestoreFromSubstitute(arg0);
        BattleAnim_RebuildSpeciesModel(arg0);
        BattleAnim_ConfigureBeatUpRecord(arg0);
        arg0->unk_7F6 = 1;
        arg0->unk_7E8 = 0;
        BattleAnim_SelectCameraPreset(sMainCamController,
            Port_ReadBE16(D_841849B6 + (arg0->unk_618 << 3))); // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
        BattleAnim_SetMainCameraStageSet(arg0, 0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void Announcer_HandleMoveEvent(s32, s32, u32, s32);
extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_BeginBeatUpAllyAnim(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) != 0) {
        BattleAnim_SetActorEventTrack(arg0, arg0->unk_617);
        BattleAnim_SetActorAnimation(arg0, arg0->unk_616);
        BattleAnim_SetActorEventFrame(arg0, arg0->unk_61B);
        BattleAnim_SetActorFrameWithVoice(arg0, arg0->unk_61B);
        if (arg0->unk_61A == 0) {
            arg0->unk_7E8 = arg0->unk_61B - 1;
            BattleSnapshot_SetDuration(0x258);
        } else {
            arg0->unk_7E8 = arg0->unk_61B;
            BattleSnapshot_SetDuration(0x258);
        }
        BattleAnim_SignalPrimaryEventFlag(arg0);
        arg0->unk_7F6 = 3;
        Announcer_HandleMoveEvent(BattleActor_GetSideIndex(arg0) & 0xFF, arg0->unk_618, arg0->displayObject.modelId, 0);
    }
}

extern void Audio_PlayMoveSound(int, u32, s32, ...);
extern void BattleAnim_QueueMoveAttack(s32, ActivePokemon *, ActivePokemon *);
extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleSnapshot_SetDuration(s32);
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateBeatUpAllyAttack(ActivePokemon *arg0) {
    if (arg0->unk_619 == arg0->unk_7E8) {
        BattleCameraController *state = sMainCamController;
        if (state->unk_98 == 4) state->unk_88 = 60.0f;
        BattleCam_SetShakeAmplitude(0.0f);
        if ((sActiveSnapshotPtr[9] & 7) == 1) Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 2);
        else Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 0);
        BattleAnim_QueueMoveAttack(arg0->unk_618, arg0, BattleActor_GetOpponent(arg0));
    }
    if (arg0->unk_61A == 0) {
        if (ModelAnim_IsFinished(arg0) != 0) {
            BattleAnim_ClearActorTransformState(arg0);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 4;
            BattleSnapshot_SetDuration(0);
        }
    } else {
        if (ModelAnim_IsFinished(arg0) != 0) BattleAnim_PlayActorCueRecord(arg0, 0xFB);
        if (arg0->unk_61A == arg0->unk_7E8) {
            BattleAnim_ClearActorTransformState(arg0);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 4;
            BattleSnapshot_SetDuration(0);
        }
    }
}

extern void BattleAnim_SetAnimationAndFrame(ActivePokemon *, s32, s32, s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateBeatUpSequence(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
        case 1:
            arg0->unk_618 = sActiveSnapshotPtr[8];
            arg0->unk_7EA = 0;
            arg0->unk_7F6 = 2;
            break;
        case 2:
            BattleAnim_BeginBeatUpAllyAnim(arg0);
            break;
        case 3:
            BattleAnim_UpdateBeatUpAllyAttack(arg0);
            break;
        case 4:
            BattleAnim_SetAnimationAndFrame(arg0, arg0->unk_616, arg0->unk_617, arg0->unk_61A);
            break;
    }
}

extern u32 Math_NextLcg(void);
void BattleAnim_ConfigureConfusionHitRecord(ActivePokemon *arg0) {
    extern u16 sCamPresetPoolStandard[6];
    extern u32 Math_NextLcg(void);
    s32 sp1C;

    if ((arg0->unk_7EC & 1) == 0) {
        sp1C = arg0->unk_618 - 1;
        sMainCamController->unk_98 =
            *(u16 *)((u8 *)&sCamPresetPoolStandard +
                ((Math_NextLcg() % 6) * 2));
        arg0->unk_61F = 0xFF;
        BattleAnim_ApplyAnimationRecord(arg0, sp1C);
    }
}

void BattleAnim_StartConfusionSelfHit(ActivePokemon *arg0) {
    (arg0->unk_7E8) = 0;
    (arg0->unk_7F6) = 5;
    (arg0->unk_618) = 1;
    BattleAnim_ClearStaleStatusEffects(arg0);
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_RequestMoveResourceList(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_BeginConfusionSelfHit(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) != 0) {
        BattleAnim_RestoreFromSubstitute(arg0);
        arg0->unk_7F6 = 0;
        BattleAnim_ConfigureConfusionHitRecord(arg0);
        BattleAnim_ResetOpponentToIdle(arg0);
        BattleAnim_SetMainCameraStageSet(arg0, 0);
        BattleAnim_SetActorEventTrack(arg0, arg0->unk_617);
        BattleAnim_SetActorAnimation(arg0, arg0->unk_616);
        BattleAnim_SetActorEventFrame(arg0, 0);
        BattleAnim_SetActorFrameWithVoice(arg0, arg0->unk_61B);
        arg0->unk_7E8 = arg0->unk_61B;
        BattleSnapshot_SetDuration(0x258);
        BattleAnim_SignalPrimaryEventFlag(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void BattleSnapshot_SetDuration(s32);
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
void BattleAnim_UpdateConfusionHitFinish(ActivePokemon *arg0) {
    if (arg0->unk_61A == 0) {
        if (ModelAnim_IsFinished((void *)arg0)) {
            BattleSnapshot_SetDuration(0);
            BattleAnim_ClearActorTransformState(arg0);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 1;
        }
    } else if (arg0->unk_61A == arg0->unk_7E8) {
        BattleAnim_ClearActorTransformState(arg0);
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 1;
        BattleSnapshot_SetDuration(0);
    }
}

s32 BattleAnim_IsResourceLoadBusy(ActivePokemon *arg0);
s32 BattleAnim_IsResourceLoadBusy(ActivePokemon *);

void BattleAnim_UpdateConfusionSelfHit(ActivePokemon *arg0)
{
  if ((BattleAnim_IsResourceLoadBusy(arg0) == 0) && (((arg0->unk_7F6)) == 0))
  {
    if (((arg0->unk_619)) == ((arg0->unk_7E8)))
    {
      BattleAnim_QueueMoveAttack(arg0->unk_618, arg0, BattleActor_GetOpponent(arg0));
      Audio_PlayMoveSound(0x12C, (arg0->unk_658), 0);
    }
    BattleAnim_UpdateConfusionHitFinish(arg0);
  }
}

extern ActivePokemon *BattleActor_GetOpponent();
extern ActivePokemon *BattleActor_GetOpponent();
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
extern ActivePokemon *BattleActor_GetOpponent();
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
extern void Audio_PlayMoveSound(int, u32, s32, ...);
extern void BattleAnim_QueueMoveAttack(s32, ActivePokemon *, ActivePokemon *);
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleAnim_QueueMoveAttack(s32, ActivePokemon *, ActivePokemon *);
extern ActivePokemon *BattleActor_GetOpponent();
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);

extern void BattleSnapshot_SetDuration(s32);
extern u8 sHitKoShortenedFlag;
extern u8 * sActiveSnapshotPtr;
void BattleAnim_SetHitReactionDuration(ActivePokemon *arg0, s16 arg1) {
    arg0->unk_61A = arg1;
    if (sActiveSnapshotPtr[9] & 0x10) {
        if (arg0->unk_61A - arg0->unk_620 < 40) {
            arg0->unk_61A += 40 - (arg0->unk_61A - arg0->unk_620);
        }
    }
    if (arg0->unk_619 <= 0) {
        arg0->unk_7E8 = arg0->unk_619 - 1;
    }
    BattleSnapshot_SetDuration(0x258);
    sHitKoShortenedFlag = 0;
}

void BattleAnim_ConfigureAnimationCamera(ActivePokemon *arg0) {
    if (arg0->unk_7EC & 1) return;
    arg0->unk_619 = (arg0->unk_618 * 20 + (arg0->animationRecords))[-13];
    arg0->unk_61A = (arg0->unk_618 * 20 + (arg0->animationRecords))[-10];
    arg0->unk_620 = (arg0->unk_618 * 20 + (arg0->animationRecords))[-12];
    arg0->unk_61C = (arg0->animationRecords)[5082];
    arg0->unk_61D = (arg0->animationRecords)[5083];
    arg0->unk_628 = (arg0->unk_618 * 20 + (arg0->animationRecords))[-4];
    arg0->unk_62A = (arg0->unk_618 * 20 + (arg0->animationRecords))[-3];
    arg0->unk_62C = (arg0->unk_618 * 20 + (arg0->animationRecords))[-2];
    arg0->unk_661 = (arg0->unk_618 * 20 + (arg0->animationRecords))[-1];
    if (arg0->unk_618 == 23 || arg0->unk_618 == 34) arg0->unk_61F = 15;
    else if (arg0->unk_618 == 205) arg0->unk_61F = 18;
    else if (BattleScene_U16ArrayContains(arg0->unk_618, sLassoSqueezeHitMoves, 10) != 0) arg0->unk_61F = 16;
    else if (arg0->unk_618 == 18 || arg0->unk_618 == 46) arg0->unk_61F = 21;
    else arg0->unk_61F = 255;
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
    case 16: case 20: case 75: BattleAnim_SelectCameraPreset(sMainCamController, 40); break;
    case 17: sMainCamController->unk_98 = sCamPresetPoolStandard[Math_NextLcg() % 6]; break;
    case 13: BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16(D_841849BA + arg0->unk_618 * 8)); break; // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
    case 15: BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16(D_841849BA + arg0->unk_618 * 8)); break; // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
    case 21: sMainCamController->unk_98 = 3; break;
    case 14: case 59: BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16(D_841849BA + arg0->unk_618 * 8)); break; // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
    case 18: sMainCamController->unk_98 = 3; break;
    case 11: BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16(D_841849BA + arg0->unk_618 * 8)); break; // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
    case 12: BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16(D_841849BA + arg0->unk_618 * 8)); break; // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
    case 19: sMainCamController->unk_98 = 22; break;
    default: BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16(D_841849BA + arg0->unk_618 * 8)); break; // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
    }
}

extern void BattleAnim_SetHitReactionDuration(ActivePokemon *, s16);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern u8 * sActiveSnapshotPtr;
// PORT: for unk_619 > 0 the retail code reads `timer` from a stack slot it never wrote (sw skipped by the bgtz); clang
// takes that path as impossible and always passed unk_619 - 1 (0 for the usual unk_619 = 1), so the hit reaction's
// animation started at the wrong frame. ares (Battle Now!, 10 hit reactions, peek at 0x84116EB4) had small positive
// words there every time (7, 0x2D, 0x3C, 0x3D, 1): the N64 takes the unk_7E8 branch. Same case as stadion's Hyper Beam
// strands (Plethron stadion_bugfix_ref 055).
void BattleAnim_ComputeHitReactionDuration(ActivePokemon *arg0) { s16 height; s32 timer; if (arg0->unk_619 <= 0) timer = arg0->unk_619 - 1; else timer = 0; BattleAnim_PlayActorCueRecord(arg0, 0xFE); height = (s16)Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04); /* PORT: the curve's end frame (raw big-endian model data; a native read gave 0x6800 for 104, so the hit reaction ended at once) */ if (timer < 0) BattleAnim_PlayRecordAlignedFrame(arg0, 0xFB, -timer); else BattleAnim_PlayRecordAlignedFrame(arg0, 0xFB, arg0->unk_7E8); if (height < 0x50) height = 0x50; if ((sActiveSnapshotPtr[9] & 7) == 2 || (sActiveSnapshotPtr[9] & 7) == 5) height = (s16)0x3C; BattleAnim_SetHitReactionDuration(arg0, height); }

void BattleAnim_BeginMoveAnimation(ActivePokemon *arg0) {
    BattleSnapshot_SetDuration(300);
    if (*(u16 *)(sActiveSnapshotPtr + 4) == 16 || *(u16 *)(sActiveSnapshotPtr + 4) == 20 || *(u16 *)(sActiveSnapshotPtr + 4) == 75) {
        arg0->unk_618 = 1;
    } else {
        arg0->unk_618 = sActiveSnapshotPtr[8];
    }
    if (*(u16 *)(sActiveSnapshotPtr + 4) != 18 && *(u16 *)(sActiveSnapshotPtr + 4) != 19 && *(u16 *)(sActiveSnapshotPtr + 4) != 17) {
        if (sActiveSnapshotPtr[8] == 18 || sActiveSnapshotPtr[8] == 46) {
            BattleAnim_ReleaseOwnerPersistentEffects(arg0);
        }
    }
    BattleAnim_ClearTransientEffects();
    if (arg0->unk_7EC & 1) {
        BattleAnim_RequestMoveResourceList(arg0);
    } else {
        BattleAnim_RequestHitResourceList(arg0);
    }
    if (BattleScene_U16ArrayContains(arg0->unk_618, sActorRenderFlag2Moves, 10) != 0) {
        arg0->displayObject.unk_000.unk_02 |= 2;
    }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_ConfigureAnimationCamera(ActivePokemon *);
extern void Audio_PlayMoveSound(int, u32, s32, ...);
extern void Announcer_HandleMoveEvent(s32, s32, u32, s32);
extern u8 Move_GetEffect(u8);
extern void BattleAnim_QueueMoveImpactChecked(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SyncActiveSubstituteModel(ActivePokemon *arg0);
extern void BattleAnim_SetHitReactionDuration(ActivePokemon *arg0, s16 arg1);
extern ActivePokemon *BattleActor_GetOpponent();
extern u8 * sActiveSnapshotPtr;
void BattleAnim_InitializeCategoryAction(ActivePokemon *arg0) {
    s16 duration;
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) return;
    if (*(u16 *)(sActiveSnapshotPtr + 4) != 16 && *(u16 *)(sActiveSnapshotPtr + 4) != 20 && *(u16 *)(sActiveSnapshotPtr + 4) != 75) BattleAnim_SyncActiveSubstituteModel(arg0);
    BattleAnim_PlayActorCueRecord(BattleActor_GetOpponent(arg0), 251);
    BattleAnim_ConfigureAnimationCamera(arg0);
    arg0->unk_7F6 = 0;
    arg0->unk_7E8 = 0;
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
    case 17:
        BattleAnim_PlayActorCueRecord(arg0, 251);
        BattleAnim_ApplyStatusOrStatePose(arg0);
        BattleAnim_SetHitReactionDuration(arg0, 60);
        BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 5);
        break;
    case 13: case 15: case 21:
        BattleAnim_PlayActorCueRecord(arg0, 254);
        BattleAnim_ApplyFreezePose(arg0);
        BattleAnim_SetHitReactionDuration(arg0, 60);
        break;
    case 14: case 59:
        BattleAnim_PlayActorCueRecord(arg0, 254);
        duration = Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04); // PORT: end frame (raw BE curve data)
        if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 4) != 0) BattleAnim_ApplyStatusOrStatePose(arg0);
        else BattleAnim_PlayActorCueRecord(arg0, 251);
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 59) BattleAnim_SetHitReactionDuration(arg0, 60);
        else BattleAnim_SetHitReactionDuration(arg0, duration);
        break;
    case 18:
        BattleAnim_ApplyFreezePose(arg0);
        BattleAnim_SetHitReactionDuration(arg0, 60);
        BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 5);
        break;
    case 12:
        BattleAnim_PlayActorCueRecord(arg0, 254);
        duration = Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04); // PORT: end frame (raw BE curve data)
        BattleAnim_PlayActorCueRecord(arg0, 251);
        BattleAnim_SetHitReactionDuration(arg0, duration);
        break;
    case 19:
        BattleAnim_ApplySleepPose(arg0);
        BattleAnim_SetHitReactionDuration(arg0, 60);
        BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 5);
        break;
    case 11:
        BattleAnim_PlayActorCueRecord(arg0, 254);
        BattleAnim_PlayActorCueRecord(arg0, 251);
        BattleAnim_ApplySleepPose(arg0);
        BattleAnim_SetHitReactionDuration(arg0, 60);
        break;
    case 10:
        if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 2) != 0) {
            BattleAnim_ApplyStatusOrStatePose(arg0);
            BattleAnim_SetHitReactionDuration(arg0, 60);
        } else if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 4) != 0) {
            BattleAnim_ApplyStatusOrStatePose(arg0);
            BattleAnim_SetHitReactionDuration(arg0, 60);
        } else BattleAnim_ComputeHitReactionDuration(arg0);
        break;
    case 75:
    default:
        BattleAnim_ComputeHitReactionDuration(arg0);
        BattleAnim_SetHitReactionDuration(arg0, 70);
        break;
    }
    BattleAnim_ResetOpponentToIdle(arg0);
    if (sMainCamController->unk_98 != 33) BattleAnim_SetMainCameraStageSet(arg0, 1);
    if (Move_GetEffect(sActiveSnapshotPtr[8]) == 77 || Move_GetEffect(sActiveSnapshotPtr[8]) == 29 || sActiveSnapshotPtr[8] == 251 || sActiveSnapshotPtr[8] == 167) {
        if (sActiveSnapshotPtr[11] != sActiveSnapshotPtr[10]) {
            if (sActiveSnapshotPtr[11] != sActiveSnapshotPtr[10]) arg0->unk_61A = 40;
        }
    }
    if (arg0->unk_618 == 217 || arg0->unk_618 == 168) {
        if ((sActiveSnapshotPtr[9] & 64) != 0 || (sActiveSnapshotPtr[9] & 32) != 0) Announcer_HandleMoveEvent((u8)BattleActor_GetSideIndex(arg0), arg0->unk_618, arg0->displayObject.modelId, 11);
        else Announcer_HandleMoveEvent((u8)BattleActor_GetSideIndex(arg0), arg0->unk_618, arg0->displayObject.modelId, 1);
    } else if ((sActiveSnapshotPtr[9] & 7) == 1) Announcer_HandleMoveEvent((u8)BattleActor_GetSideIndex(arg0), arg0->unk_618, arg0->displayObject.modelId, 2);
    else Announcer_HandleMoveEvent((u8)BattleActor_GetSideIndex(arg0), arg0->unk_618, arg0->displayObject.modelId, 1);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    BattleAnim_HoldDiglettBurrowPose(arg0);
}

void BattleAnim_ShortenDurationOnKo(ActivePokemon *arg0) {
    extern f32 BattleHud_GetDisplayedHp(s32);
    extern u8 sHitKoShortenedFlag;
    s32 temp_v0;

    if ((BattleHud_GetDisplayedHp(BattleActor_GetSideIndex(arg0) & 0xFF) == 0.0f) &&
        (sHitKoShortenedFlag == 0)) {
        temp_v0 = ((ActivePokemon *)arg0)->unk_7E8 + 0x32;
        if (temp_v0 < (s32)((ActivePokemon *)arg0)->unk_61A) {
            ((ActivePokemon *)arg0)->unk_61A = (u8)temp_v0;
        }
        sHitKoShortenedFlag = 1;
    }
}

void BattleAnim_CheckHitReactionEnd(ActivePokemon *arg0) {
    s32 state;
    BattleAnim_ShortenDurationOnKo(arg0);
    state = arg0->unk_61A;
    if (state == 0xF) {
        if (arg0->unk_7E8 == state) {
            BattleAnim_FinishActorAction(arg0);
            arg0->unk_7E8 = 0x12C;
            arg0->unk_7F6 = 1;
        }
    } else if (arg0->unk_7E8 == state) {
        arg0->unk_7F4 &= 0xFFFE;
        arg0->unk_7F4 &= 0xFFFD;
        BattleAnim_FinishActorAction(arg0);
        arg0->unk_7E8 = 0x12C;
        arg0->unk_7F6 = 1;
    }
}

extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
void BattleAnim_TriggerCriticalHitVfx(ActivePokemon *arg0) {
    if (((arg0->unk_7E8) == (arg0->unk_619)) && ((*(u8 *)((u8 *)(sActiveSnapshotPtr) + (9))) & 0x10)) {
        Audio_PlayBattleSfx(0x10, 0, 0);
        BattleAnim_QueueEventAnim(0xFD, arg0);
    }
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
void BattleAnim_UpdateMoveFramesAndCamera(ActivePokemon *arg0) {
    if (arg0->unk_618 == 199) arg0->unk_61A = 120;
    if (arg0->unk_618 == 205) arg0->unk_61A = 90;
    if (arg0->unk_618 == 18) arg0->unk_61A = 50;
    if (arg0->unk_618 == 46) arg0->unk_61A = 50;
    if (arg0->unk_618 == 180) arg0->unk_61A = 120;
    if (arg0->unk_618 == 193) {
        arg0->unk_61A = 80;
        arg0->unk_619 = 0;
        if (arg0->unk_7E8 % 12 == 0) {
            if (arg0->unk_7E8 < 37) {
                sMainCamController->unk_98 = sForesightCamPresetSeq[arg0->unk_7E8 / 12];
                BattleAnim_SetMainCameraStageSet(arg0, 1);
            }
        }
    }
}

extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_ApplyHitCameraShake(ActivePokemon *arg0) {
    if ((s8) arg0->unk_619 + 1 != arg0->unk_7E8) return;
    if ((sActiveSnapshotPtr[9] & 7) == 2) BattleCam_SetShakeAmplitude(10.0f);
    if ((sActiveSnapshotPtr[9] & 7) == 0) BattleCam_SetShakeAmplitude(15.0f);
    if ((sActiveSnapshotPtr[9] & 7) == 3) BattleCam_SetShakeAmplitude(20.0f);
    if ((sActiveSnapshotPtr[9] & 7) == 4) BattleCam_SetShakeAmplitude(25.0f);
}

void BattleAnim_PlayTargetHitCue(ActivePokemon *arg0) {
    s32 temp_v0;

    if ((*(u16 *)((u8 *)(sActiveSnapshotPtr) + (4))) == 0xE) {
        BattleAnim_PlayActorCueRecord(arg0, 0xFE);
        return;
    }
    temp_v0 = (*(u8 *)((u8 *)(sActiveSnapshotPtr) + (9))) & 7;
    if ((temp_v0 != 6) && ((arg0->unk_618) != 0xD4) && (temp_v0 != 2) && (temp_v0 != 5)) {
        BattleAnim_PlayActorCueRecord(arg0, 0xFE);
    }
}

void BattleAnim_PlayTargetHitAnimOnly(ActivePokemon *arg0) {
    extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
    s32 temp_v0;

    temp_v0 = sActiveSnapshotPtr[9] & 7;
    if ((temp_v0 != 6) && (temp_v0 != 2) && (temp_v0 != 5)) {
        BattleAnim_SetActorAnimation(arg0,
            *(u8 *)((u8 *)arg0->animationRecords + 0x13D8));
        BattleAnim_SetActorFrameWithVoice(arg0, 0);
    }
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PrepareSoloActorForCamera(S1_unk_D_86002F34_00C *, ActivePokemon *);
void BattleAnim_TriggerLockOnHitCamera(ActivePokemon *arg0) {

    if (((arg0->unk_619 + 2) == arg0->unk_7E8) &&
        (arg0->unk_618 == 0xC7)) {
        BattleAnim_PrepareSoloActorForCamera(sMainCamController->camera, arg0);
        BattleCam_ApplyPresetWithFaintHeight(sMainCamController->camera, arg0,
            sMainCamController->unk_98);
        BattleAnim_SetMainCameraStageSet(arg0, 0x19);
    }
}

extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void Audio_PlayCry(s32, s32);
extern void Audio_PlayMoveSound(int, u32, s32, ...);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_DispatchActionFeedback(ActivePokemon *arg0) {
    s32 selection;
    selection = arg0->unk_618;
    if (arg0->unk_618 == 48) {
        if ((sActiveSnapshotPtr[9] & 7) != 5) {
            Audio_PlayBattleSfx(8, 0, 0);
        }
        Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 1);
    } else if (selection == 217 || selection == 168) {
        if ((sActiveSnapshotPtr[9] & 0x40) != 0 || (sActiveSnapshotPtr[9] & 0x20) != 0) {
            Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 11);
        } else {
            Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 1);
        }
    } else {
        Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 1);
        if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] != 32 &&
            (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) == 0) {
            if ((sActiveSnapshotPtr[9] & 7) == 3 || (sActiveSnapshotPtr[9] & 7) == 4) Audio_PlayCry(arg0->displayObject.modelId, 6);
            else Audio_PlayCry(arg0->displayObject.modelId, 5);
        }
    }
}

void BattleAnim_SignalHitCompletionTiming(ActivePokemon *arg0)
{
  u8 temp_v0;
  ;
  if (((arg0->unk_618)) == 0xD9)
  {
    if ((((arg0->unk_619)) + 0x39) == ((arg0->unk_7E8)))
    {
      BattleAnim_SignalPrimaryEventFlag(arg0);
    }
  }
  else
    if (((arg0->unk_618)) == 0xCD)
  {
    if ((((arg0->unk_619)) + 0x13) == ((arg0->unk_7E8)))
    {
      BattleAnim_SignalPrimaryEventFlag(arg0);
    }
  }
  else
    if (((arg0->unk_619)) == ((arg0->unk_7E8)))
  {
    BattleAnim_SignalPrimaryEventFlag(arg0);
  }
}

s32 BattleAnim_ShouldTriggerHitEffect(ActivePokemon *arg0) {
    if (((arg0->unk_619) == (arg0->unk_7E8)) && (((*(u8 *)((u8 *)(sActiveSnapshotPtr) + (9))) & 7) != 6)) {
        return 1;
    }
    return 0;
}

extern void BattleAnim_QueueMoveImpactChecked(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0);
// PORT: BattleAnim_SignalHitCompletionTiming is declared by the port (merge)
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleSnapshot_SetDuration(s32);
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
void BattleAnim_UpdateUndergroundHitReaction(ActivePokemon *arg0) {
    u8 pad[8];
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    BattleAnim_ApplyStatusOrStatePose(arg0);
    if (BattleAnim_ShouldTriggerHitEffect(arg0)) {
        if (BattleScene_U16ArrayContains(arg0->unk_618, sLassoSqueezeHitMoves, 10) == 0) {
            BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        }
        BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        BattleAnim_DispatchActionFeedback(arg0);
    }
    BattleAnim_ApplyHitCameraShake(arg0);
    BattleAnim_SignalHitCompletionTiming(arg0);
    BattleAnim_TriggerLockOnHitCamera(arg0);
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        BattleAnim_SignalSecondaryEventFlag(arg0);
    }
    if (arg0->unk_61A == arg0->unk_7E8) {
        BattleAnim_ClearActorTransformState(arg0);
        BattleSnapshot_SetDuration(0);
    }
}

extern void BattleAnim_QueueMoveImpactChecked(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0);
// PORT: BattleAnim_SignalHitCompletionTiming is declared by the port (merge)
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleSnapshot_SetDuration(s32);
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
void BattleAnim_UpdateFlyingHitReaction(ActivePokemon *arg0) {
    u8 pad[8];
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (ModelAnim_IsFinished((void *)arg0)) {
        BattleAnim_PlayActorCueRecord(arg0, 0x106);
    }
    if (BattleAnim_ShouldTriggerHitEffect(arg0)) {
        BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        BattleAnim_DispatchActionFeedback(arg0);
    }
    BattleAnim_ApplyHitCameraShake(arg0);
    BattleAnim_SignalHitCompletionTiming(arg0);
    BattleAnim_TriggerLockOnHitCamera(arg0);
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        BattleAnim_SignalSecondaryEventFlag(arg0);
    }
    if (arg0->unk_61A == arg0->unk_7E8) {
        BattleAnim_ClearActorTransformState(arg0);
        BattleSnapshot_SetDuration(0);
    }
}

extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void BattleAnim_QueueMoveImpactChecked(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern s32 BattleAnim_UsesFullSleepAnim(ActivePokemon *);
extern void BattleAnim_SetActorAnimation(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PlayActorCueAtFrame(ActivePokemon *, s32, s32);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0);
// PORT: BattleAnim_SignalHitCompletionTiming is declared by the port (merge)
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateTimedMoveEvents(ActivePokemon *arg0) {
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (arg0->unk_7E8 == 0) {
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 11) {
            if (BattleAnim_UsesFullSleepAnim(arg0) != 0) {
                if (arg0->displayObject.modelId == 252) {
                    if ((sActiveSnapshotPtr[9] & 7) != 2) BattleAnim_PlayTargetHitAnimOnly(arg0);
                } else {
                    if ((sActiveSnapshotPtr[9] & 7) != 2) BattleAnim_PlaySleepingHitAnim(arg0);
                }
            } else {
                BattleAnim_ApplySleepPose(arg0);
                BattleAnim_PlayTargetHitAnimOnly(arg0);
            }
        } else {
            BattleAnim_PlayTargetHitCue(arg0);
        }
    }
    BattleAnim_TriggerCriticalHitVfx(arg0);
    if (BattleAnim_ShouldTriggerHitEffect(arg0) != 0) {
        BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
        case 16: Audio_PlayBattleSfx(17, 0, 0); break;
        case 20: Audio_PlayBattleSfx(18, 0, 0); break;
        default: BattleAnim_DispatchActionFeedback(arg0); break;
        }
    }
    BattleAnim_SignalHitCompletionTiming(arg0);
    BattleAnim_TriggerLockOnHitCamera(arg0);
    BattleAnim_ApplyHitCameraShake(arg0);
    if (arg0->unk_7E8 >= arg0->unk_619 + 20 && arg0->unk_618 == 205) {
        if (arg0->unk_658 == 16 || arg0->unk_658 == 17 || arg0->unk_658 == 18) {
            BattleAnim_PlayActorCueAtFrame(arg0, 254, 1);
        } else if (arg0->displayObject.modelId == 101) {
            BattleAnim_SetActorAnimation(arg0, 8);
        } else {
            BattleAnim_PlayActorCueAtFrame(arg0, 251, 1);
        }
    }
    if (arg0->unk_7E8 >= arg0->unk_619) {
        BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    }
    if (arg0->unk_619 + 10 == arg0->unk_7E8) BattleAnim_SignalSecondaryEventFlag(arg0);
    if (ModelAnim_IsFinished(arg0) != 0) {
        BattleAnim_SetActorAnimation(arg0, (arg0->animationRecords)[5020]);
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 11) BattleAnim_ApplySleepPose(arg0);
    }
    BattleAnim_CheckHitReactionEnd(arg0);
}

extern void BattleAnim_QueueMoveImpactChecked(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_HideOwnerStatusEffect(ActivePokemon *, s32);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateFreezeHitReaction(ActivePokemon *arg0) {
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (arg0->unk_7E8 == 0) {
        BattleAnim_PlayActorCueRecord(arg0, 0xFE);
    }
    if (BattleAnim_ShouldTriggerHitEffect(arg0) != 0) {
        BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        BattleAnim_DispatchActionFeedback(arg0);
        Audio_PlayBattleSfx(9, 0, 0);
        arg0->unk_7F4 |= 0x20;
    }
    BattleAnim_ApplyHitCameraShake(arg0);
    BattleAnim_SignalHitCompletionTiming(arg0);
    BattleAnim_TriggerCriticalHitVfx(arg0);
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        BattleAnim_SignalSecondaryEventFlag(arg0);
    }
    if (BattleScene_U16ArrayContains(arg0->displayObject.modelId, sFreezeFrameZeroSpecies, 10)) {
        if ((arg0->displayObject.unk_040.unk_08 >> 16) == 0) BattleAnim_ApplyFreezePose(arg0);
    } else if ((arg0->displayObject.unk_040.unk_08 >> 16) == 6) BattleAnim_ApplyFreezePose(arg0);
    if (arg0->unk_7E8 == 8) BattleAnim_QueueEventAnim(0xFE, arg0);
    if (arg0->unk_7E8 == 9) {
        s32 i = BattleActor_GetSideIndex(arg0);
        if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (i << 4) + 0x12) & 2) ||
            ((i = BattleActor_GetSideIndex(arg0)), (*(u16 *)((u8 *)sActiveSnapshotPtr + (i << 4) + 0x12) & 4))) BattleAnim_HideOwnerStatusEffect(arg0, 1);
    }
    BattleAnim_ApplyStatusOrStatePose(arg0);
    BattleAnim_CheckHitReactionEnd(arg0);
}

extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_HideOwnerStatusEffect(ActivePokemon *, s32);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateFreezeAfterSubBreak(ActivePokemon *a){s32 i;if(a->unk_7E8==0)BattleAnim_PlayActorCueRecord(a,0xFE);if(BattleAnim_ShouldTriggerHitEffect(a)){BattleAnim_DispatchActionFeedback(a);Audio_PlayBattleSfx(9,0,0);a->unk_7F4|=0x20;}BattleAnim_SignalHitCompletionTiming(a);if(a->unk_619+10==a->unk_7E8)BattleAnim_SignalSecondaryEventFlag(a);if(BattleScene_U16ArrayContains(a->displayObject.modelId,sFreezeFrameZeroSpecies,10)){if((a->displayObject.unk_040.unk_08>>16)==0)BattleAnim_ApplyFreezePose(a);}else if((a->displayObject.unk_040.unk_08>>16)==6)BattleAnim_ApplyFreezePose(a);if(a->unk_7E8==8)BattleAnim_QueueEventAnim(0xFE,a);if(a->unk_7E8==9){i=BattleActor_GetSideIndex(a);if((*(u16*)((u8*)sActiveSnapshotPtr+(i<<4)+0x12)&2)||(i=BattleActor_GetSideIndex(a),(*(u16*)((u8*)sActiveSnapshotPtr+(i<<4)+0x12)&4)))BattleAnim_HideOwnerStatusEffect(a,1);}BattleAnim_ApplyStatusOrStatePose(a);BattleAnim_CheckHitReactionEnd(a);}

extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern void BattleAnim_QueueMoveImpactChecked(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0);
// PORT: BattleAnim_SignalHitCompletionTiming is declared by the port (merge)
extern ActivePokemon *BattleActor_GetOpponent();
void BattleAnim_UpdateFrozenTargetHit(ActivePokemon *arg0) {
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (BattleAnim_ShouldTriggerHitEffect(arg0)) {
        BattleAnim_ApplyHitCameraShake(arg0);
        BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        BattleAnim_DispatchActionFeedback(arg0);
        if (arg0->unk_618 != 0xCD) {
            BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        }
    }
    BattleAnim_ApplyHitCameraShake(arg0);
    BattleAnim_TriggerLockOnHitCamera(arg0);
    BattleAnim_SignalHitCompletionTiming(arg0);
    if ((arg0->unk_618 != 0xCD) && (arg0->unk_7E8 >= arg0->unk_619)) {
        BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    }
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        BattleAnim_SignalSecondaryEventFlag(arg0);
    }
    BattleAnim_TriggerCriticalHitVfx(arg0);
    BattleAnim_CheckHitReactionEnd(arg0);
}

extern void BattleAnim_QueueMoveImpactChecked(s32, ActivePokemon *, ActivePokemon *);
extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
void BattleAnim_UpdateThawOnHit(ActivePokemon *arg0) {
    if (BattleAnim_ShouldTriggerHitEffect(arg0) != 0) {
        BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        BattleAnim_DispatchActionFeedback(arg0);
        arg0->unk_7F4 &= 0xFFFD;
        ModelAnim_ResumeEventTrack(arg0);
        arg0->displayObject.unk_000.unk_02 |= 0x20;
        BattleAnim_ReleaseOwnerPersistentEffects(arg0);
        arg0->unk_7F4 &= 0xFFDF;
    }
    BattleAnim_ApplyHitCameraShake(arg0);
    BattleAnim_SignalHitCompletionTiming(arg0);
    BattleAnim_TriggerCriticalHitVfx(arg0);
    if (ModelAnim_IsFinished(arg0) != 0) {
        BattleAnim_SetActorAnimation(arg0, (arg0->animationRecords)[0x139C]);
    }
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        BattleAnim_SignalSecondaryEventFlag(arg0);
    }
    BattleAnim_CheckHitReactionEnd(arg0);
}

extern void BattleAnim_QueueMoveImpactChecked(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
void BattleAnim_UpdateSleepInflictHit(ActivePokemon *arg0) {
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (BattleAnim_ShouldTriggerHitEffect(arg0) != 0) {
        BattleAnim_QueueMoveImpactChecked(arg0->unk_618, BattleActor_GetOpponent(arg0), arg0);
        BattleAnim_PlayActorCueRecord(arg0, 0x105);
        BattleAnim_QueueEventAnim(0x100, arg0);
        Audio_PlayBattleSfx(0xC, arg0->displayObject.modelId, 0);
        BattleAnim_DispatchActionFeedback(arg0);
        arg0->unk_7F4 |= 0x40;
    }
    BattleAnim_ApplyHitCameraShake(arg0);
    BattleAnim_SignalHitCompletionTiming(arg0);
    BattleAnim_LoopFullSleepAnim(arg0);
    BattleAnim_TriggerCriticalHitVfx(arg0);
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        BattleAnim_SignalSecondaryEventFlag(arg0);
    }
    BattleAnim_HoldDiglettBurrowPose(arg0);
    BattleAnim_CheckHitReactionEnd(arg0);
}

void BattleAnim_UpdateMissedMoveTarget(ActivePokemon *arg0) {
    extern void BattleAnim_CheckHitReactionEnd(ActivePokemon *);

    if (arg0->unk_7E8 == 0) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_ApplyStatusOrStatePose(arg0);
    }
    BattleAnim_ApplyStatusOrStatePose(arg0);
    BattleAnim_CheckHitReactionEnd(arg0);
}


void BattleAnim_UpdateMissedMoveFrozenTarget(ActivePokemon *arg0) {
    if ((arg0->unk_7E8) == 0) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_ApplyStatusOrStatePose(arg0);
    }
    BattleAnim_CheckHitReactionEnd(arg0);
}

void BattleAnim_UpdateMissedMoveSleepingTarget(ActivePokemon *arg0) {
    if ((arg0->unk_7E8) == 0) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_ApplyStatusOrStatePose(arg0);
    }
    BattleAnim_LoopFullSleepAnim(arg0);
    BattleAnim_CheckHitReactionEnd(arg0);
}

extern s32 BattleAnim_IsResourceLoadBusy(ActivePokemon *arg0);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_DispatchAnimationStart(ActivePokemon *arg0) {
    if (BattleAnim_IsResourceLoadBusy(arg0) == 0 && arg0->unk_7F6 == 0) {
        switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
        case 17: BattleAnim_UpdateMissedMoveTarget(arg0); break;
        case 13: BattleAnim_UpdateFrozenTargetHit(arg0); break;
        case 14: BattleAnim_UpdateFreezeHitReaction(arg0); break;
        case 18: BattleAnim_UpdateMissedMoveFrozenTarget(arg0); break;
        case 12: BattleAnim_UpdateSleepInflictHit(arg0); break;
        case 19: BattleAnim_UpdateMissedMoveSleepingTarget(arg0); break;
        case 15:
        case 21: BattleAnim_UpdateThawOnHit(arg0); break;
        case 59: BattleAnim_UpdateFreezeAfterSubBreak(arg0); break;
        case 10:
            if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 4) {
                BattleAnim_UpdateUndergroundHitReaction(arg0);
            } else if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 2) {
                BattleAnim_UpdateFlyingHitReaction(arg0);
            } else {
                BattleAnim_UpdateTimedMoveEvents(arg0);
            }
            break;
        case 75:
        default: BattleAnim_UpdateTimedMoveEvents(arg0); break;
        }
    }
}

extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_InitResidualEffectRow(ActivePokemon *arg0) {
    extern void BattleCam_RestoreFullscreenViewport(void);
    BattleCam_RestoreFullscreenViewport();
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleSnapshot_SetDuration(0x50);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 1;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_RequestMoveResources(SceneBackgroundRequest *, s16);
extern void BattleAnim_RequestResourceListById(s32 arg0);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_DispatchCategoryRecord(ActivePokemon *arg0) {
    BattleSnapshot_SetDuration(80);
    if (arg0->unk_7E8 < 2) return;
    arg0->unk_7F6 = 2;
    switch (*(u16 *)((u8 *)sActiveSnapshotPtr + 4)) {
        case 65: BattleAnim_RequestResourceListById(252); break;
        case 78: BattleAnim_RequestResourceListById(272); break;
        case 79: BattleAnim_RequestResourceListById(273); break;
        case 66: BattleAnim_RequestResourceListById(253); break;
        case 76: BattleAnim_RequestResourceListById(255); break;
        case 6: BattleAnim_RequestResourceListById(264); break;
        case 70: BattleAnim_RequestResourceListById(267); break;
        case 64: BattleAnim_RequestResourceListById(266); break;
        case 67: BattleAnim_RequestResourceListById(265); break;
        case 73: BattleAnim_RequestResourceListById(271); break;
        case 87: BattleAnim_RequestResourceListById(296); break;
        case 74: BattleAnim_RequestResourceListById(269); break;
        case 77: BattleAnim_RequestResourceListById(270); break;
        case 80: BattleAnim_RequestResourceListById(280); break;
        case 81: BattleAnim_RequestResourceListById(279); break;
        case 82: BattleAnim_RequestResourceListById(277); break;
        case 83: BattleAnim_RequestResourceListById(278); break;
        case 84: BattleAnim_RequestResourceListById(276); break;
        case 85: BattleAnim_RequestResourceListById(291); break;
        case 72: BattleAnim_RequestResourceListById(293); break;
        case 86: BattleAnim_RequestResourceListById(295); break;
        case 88: BattleAnim_RequestResourceListById(297); break;
        case 89: BattleAnim_RequestMoveResources(&sMoveResourceRequest, 195); break;
    }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SelectCameraPreset(BattleCameraController *arg0, u16 arg1);
extern void Announcer_HandleMoveEvent(s32, s32, u32, s32);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_RefreshCategoryCamera(ActivePokemon *arg0) {
    s16 previous;
    BattleCameraController *camera;
    if (arg0->unk_7F6 == 1) return;
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) return;
    BattleAnim_RestoreFromSubstitute(arg0);
    arg0->unk_7E8 = 0;
    BattleSnapshot_SetDuration(80);
    BattleAnim_ResetOpponentToIdle(arg0);
    BattleAnim_ClearActiveEffects();
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
    case 6:
    case 60:
    case 61:
    case 73:
    case 85:
    case 87:
    case 88:
    case 89:
        sMainCamController->unk_98 = 0;
        BattleAnim_ResetActorToIdlePose(arg0);
        break;
    case 79:
        if (sActiveSnapshotPtr[8] == 174) Announcer_HandleMoveEvent((u8)BattleActor_GetSideIndex(arg0), sActiveSnapshotPtr[8], arg0->displayObject.modelId, 1);
        /* fall through */
    case 62:
    case 63:
    case 64:
    case 65:
    case 66:
    case 67:
    case 68:
    case 69:
    case 70:
    case 72:
    case 74:
    case 76:
    case 77:
    case 78:
    case 80:
    case 81:
    case 82:
    case 83:
    case 84:
    case 86:
        BattleAnim_ResetActorToIdlePose(arg0);
        camera = sMainCamController;
        previous = camera->unk_98;
        do {
            BattleAnim_SelectCameraPreset(camera, 40);
            camera = sMainCamController;
        } while (previous == camera->unk_98);
        break;
    case 71:
    case 75:
    default:
        break;
    }
    if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] == 32) BattleAnim_ApplyFreezePose(arg0);
    else if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0) BattleAnim_ApplySleepPose(arg0);
    BattleAnim_SetMainCameraStageSet(arg0, 0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void Audio_StopBattleSfx(u32 arg0, s32 arg1);
extern void BattleAnim_QueueMoveAttack(s32, ActivePokemon *, ActivePokemon *);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0);
extern s32 BattleAnim_IsResourceLoadBusy(ActivePokemon *arg0);
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleSnapshot_SetDuration(s32);
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateCategoryActionTimeline(ActivePokemon *arg0) {
    if (arg0->unk_7F6 == 1) return;
    if (BattleAnim_IsResourceLoadBusy(arg0) != 0) return;
    if (arg0->unk_7E8 == 2) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_SignalSecondaryEventFlag(arg0);
        switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
        case 69:
            if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 4) == 0) {
                BattleAnim_QueueEventAnim(261, arg0);
                Audio_PlayBattleSfx(30, 0, 0);
                BattleAnim_InitMovementByType(arg0, 16);
            }
            break;
        case 72:
            BattleAnim_QueueEventAnim(293, arg0);
            Audio_PlayBattleSfx(21, 0, 0);
            break;
        case 60:
        case 61:
        case 68:
            BattleAnim_QueueEventAnim(257, arg0);
            Audio_PlayBattleSfx(11, 0, 0);
            break;
        case 62:
            BattleAnim_QueueEventAnim(258, arg0);
            Audio_PlayBattleSfx(13, 0, 0);
            break;
        case 63:
            BattleAnim_QueueEventAnim(259, arg0);
            Audio_PlayBattleSfx(14, 0, 0);
            break;
        case 65:
            Audio_PlayBattleSfx(15, 0, 0);
            BattleAnim_QueueEventAnim(252, arg0);
            break;
        case 78:
            Audio_PlayBattleSfx(31, 0, 0);
            BattleAnim_QueueEventAnim(272, arg0);
            break;
        case 66:
            Audio_PlayBattleSfx(16, 0, 0);
            BattleAnim_QueueEventAnim(253, arg0);
            break;
        case 76:
            BattleAnim_QueueEventAnim(255, arg0);
            Audio_PlayBattleSfx(34, 0, 0);
            break;
        case 6:
            BattleAnim_QueueEventAnim(264, arg0);
            Audio_PlayBattleSfx(24, 0, 0);
            break;
        case 70:
            BattleAnim_QueueEventAnim(267, arg0);
            Audio_PlayBattleSfx(22, 0, 0);
            break;
        case 64:
            BattleAnim_QueueEventAnim(266, arg0);
            Audio_PlayBattleSfx(20, 0, 0);
            break;
        case 67:
            BattleAnim_QueueEventAnim(265, arg0);
            Audio_PlayBattleSfx(19, 0, 0);
            break;
        case 73:
            Audio_PlayBattleSfx(25, 0, 0);
            BattleAnim_QueueEventAnim(271, arg0);
            break;
        case 74:
            BattleAnim_QueueEventAnim(269, arg0);
            Audio_PlayBattleSfx(29, 0, 0);
            break;
        case 87:
            Audio_PlayBattleSfx(46, 0, 0);
            BattleAnim_QueueEventAnim(296, arg0);
            break;
        case 77:
            BattleAnim_QueueEventAnim(270, arg0);
            Audio_PlayBattleSfx(29, 0, 0);
            break;
        case 79:
            Audio_PlayBattleSfx(15, 0, 0);
            BattleAnim_QueueEventAnim(273, arg0);
            break;
        case 80:
            BattleAnim_QueueEventAnim(280, arg0);
            Audio_PlayBattleSfx(35, 0, 0);
            break;
        case 81:
            BattleAnim_QueueEventAnim(279, arg0);
            Audio_PlayBattleSfx(33, 0, 0);
            break;
        case 82:
            BattleAnim_QueueEventAnim(277, arg0);
            Audio_PlayBattleSfx(33, 0, 0);
            break;
        case 83:
            BattleAnim_QueueEventAnim(278, arg0);
            Audio_PlayBattleSfx(33, 0, 0);
            break;
        case 84:
            BattleAnim_QueueEventAnim(276, arg0);
            Audio_PlayBattleSfx(33, 0, 0);
            break;
        case 85:
            BattleAnim_QueueEventAnim(291, arg0);
            Audio_PlayBattleSfx(37, 0, 0);
            break;
        case 86:
            BattleAnim_QueueEventAnim(269, arg0);
            Audio_PlayBattleSfx(295, 0, 0);
            break;
        case 88:
            BattleAnim_QueueEventAnim(297, arg0);
            Audio_PlayBattleSfx(36, 0, 0);
            break;
        case 89:
            BattleAnim_QueueMoveAttack(195, arg0, BattleActor_GetOpponent(arg0));
            Audio_PlayBattleSfx(47, 0, 0);
            break;
        }
    }
    if (*(u16 *)(sActiveSnapshotPtr + 4) == 69 && arg0->unk_7E8 >= 2) BattleAnim_UpdateMovementByType(arg0, 16);
    BattleAnim_ResetActorToIdlePose(arg0);
    if ((((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][0] & 7) != 0) BattleAnim_LoopFullSleepAnim(arg0);
    if (arg0->unk_7E8 == 71) {
        BattleAnim_ClearActiveEffects();
        arg0->unk_7F4 &= 0xFFFE;
        arg0->unk_7F4 &= 0xFFFD;
        BattleAnim_ClearActorTransformState(arg0);
        BattleSnapshot_SetDuration(0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 69) Audio_StopBattleSfx(30, 0);
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 80) Audio_StopBattleSfx(35, 0);
    }
}

extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_InitWeatherOrParalysisRow(ActivePokemon *arg0) {
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleSnapshot_SetDuration(0x50);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 1;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_RequestMoveResources(SceneBackgroundRequest *, s16);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_RequestResourceListById(s32 arg0);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_DispatchDelayedCategory(ActivePokemon *arg0) {
    if (arg0->unk_7E8 < 2) return;
    arg0->unk_7F6 = 2;
    BattleSnapshot_SetDuration(80);
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
    case 49: BattleAnim_RequestResourceListById(262); break;
    case 52: BattleAnim_RequestResourceListById(289); break;
    case 50: BattleAnim_RequestResourceListById(263); break;
    case 53: BattleAnim_RequestResourceListById(287); break;
    case 54: BattleAnim_RequestResourceListById(268); break;
    case 48: BattleAnim_RequestMoveResources(&sMoveResourceRequest, 275); break;
    case 51: BattleAnim_RequestResourceListById(288); break;
    }
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
        BattleAnim_ResetActorToIdlePose((u8 *)sSide0BattleActor);
        BattleAnim_ResetActorToIdlePose((u8 *)sSide1BattleActor);
        if (sMainCamController->unk_98 != 33) {
            BattleAnim_SetMainCameraStageSet(arg0, 29);
        }
        break;
    }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_WaitWeatherOrParalysisLoad(ActivePokemon *arg0) {
    if (arg0->unk_7F6 != 1) {
        if (BattleAnim_TryCommitLoadedResources(arg0) != 0) {
            arg0->unk_7E8 = 0;
            BattleSnapshot_SetDuration(0x64);
            if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x36) {
                BattleAnim_RestoreFromSubstitute(arg0);
                BattleAnim_ResetActorToIdlePose(arg0);
                sMainCamController->unk_98 = 0;
                BattleAnim_SetMainCameraStageSet(arg0, 0);
                BattleAnim_InitMovementByType(arg0, 0x17);
            }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
        }
    }
}

/* mkdraft:BattleAnim_UpdateWeatherOrParalysis begin */
extern u8 *sActiveSnapshotPtr;
extern s32 BattleAnim_IsResourceLoadBusy(ActivePokemon *);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
extern void BattleSnapshot_SetDuration(s32);
extern void Audio_StopBattleSfx(u32, s32);

void BattleAnim_UpdateWeatherOrParalysis(ActivePokemon *arg0) {
    if (arg0->unk_7F6 == 1) {
        return;
    }
    if (BattleAnim_IsResourceLoadBusy(arg0) != 0) {
        return;
    }
    if (arg0->unk_7E8 == 2) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_SignalSecondaryEventFlag(arg0);
        switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
            case 0x31:
                BattleAnim_QueueEventAnim(0x106, arg0);
                Audio_PlayBattleSfx(0x1A, 0, 0);
                break;
            case 0x34:
                BattleAnim_QueueEventAnim(0x121, arg0);
                Audio_PlayBattleSfx(0x1A, 0, 0);
                break;
            case 0x32:
                BattleAnim_QueueEventAnim(0x107, arg0);
                Audio_PlayBattleSfx(0x1B, 0, 0);
                break;
            case 0x35:
                BattleAnim_QueueEventAnim(0x11F, arg0);
                Audio_PlayBattleSfx(0x29, 0, 0);
                break;
            case 0x30:
                BattleAnim_QueueEventAnim(0x113, arg0);
                Audio_PlayBattleSfx(0x1C, 0, 0);
                break;
            case 0x33:
                BattleAnim_QueueEventAnim(0x120, arg0);
                Audio_PlayBattleSfx(0x2A, 0, 0);
                break;
            case 0x36:
                Audio_PlayBattleSfx(0x17, 0, 0);
                BattleAnim_QueueEventAnim(0x10C, arg0);
                break;
        }
    }
    if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x36) {
        BattleAnim_UpdateMovementByType(arg0, 0x17);
    }
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
        case 0x34:
        case 0x35:
            BattleAnim_UpdateIdleLoop((u8 *)sSide0BattleActor);
            BattleAnim_UpdateIdleLoop((u8 *)sSide1BattleActor);
            break;
        case 0x36:
            BattleAnim_UpdateIdleLoop(arg0);
            break;
    }
    if (arg0->unk_7E8 == 0x33) {
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 0x36) {
            BattleAnim_ClearActiveEffects();
        }
        arg0->unk_7F4 &= ~1;
        arg0->unk_7F4 &= ~2;
        BattleAnim_ClearActorTransformState(arg0);
        BattleSnapshot_SetDuration(0);
        switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
            case 0x31:
            case 0x34:
                Audio_StopBattleSfx(0x1A, 0);
                break;
            case 0x32:
            case 0x35:
                Audio_StopBattleSfx(0x1B, 0);
                break;
            case 0x30:
            case 0x33:
                Audio_StopBattleSfx(0x1C, 0);
                break;
        }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}
/* mkdraft:BattleAnim_UpdateWeatherOrParalysis end */

#ifdef CC_CHECK
#define CALL_FUNC_84111C8C(x) ((s32 (*)(u8 *))BattleAnim_UsesFullSleepAnim)(x)
#else
#define CALL_FUNC_84111C8C(x) BattleAnim_UsesFullSleepAnim(x)
#endif
void BattleAnim_InitWakeUpSequence(ActivePokemon *arg0) {
#ifndef CC_CHECK
    extern s32 BattleAnim_UsesFullSleepAnim();
#endif
    struct {
        u8 *saved;
        s32 unused;
    } local;
    u8 *table;
    s32 index;

    table = arg0->displayObject.unk_000.unk_0C;
    local.saved = (u8 *)Port_ModelAnimationBank(table, 0); // PORT: was a call through the asset's N64 +0x2C getter
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_ResetOpponentToIdle(arg0);
    BattleSnapshot_SetDuration(0x258);
    index = BattleActor_GetSideIndex(arg0);

    if (*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) {
        BattleAnim_ApplyStatusOrStatePose(arg0);
        sMainCamController->unk_98 = 0;
        BattleAnim_SetMainCameraStageSet(arg0, 0);
        BattleAnim_ReleaseOwnerEffectsExceptDig(arg0);
        arg0->unk_7F4 &= ~1;
        ModelAnim_ResumeEventTrack(arg0);
        arg0->unk_7F4 &= ~0x40;
        arg0->unk_7F6 = 4;
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_SignalSecondaryEventFlag(arg0);
    } else {
        BattleAnim_SetMainCameraStageSet(arg0, 7);
        BattleAnim_PlayActorCueRecord(arg0, 0xFB);
        if (CALL_FUNC_84111C8C(arg0)) {
            BattleAnim_PlayRecordAlignedFrame(arg0, 0x105, 0x14);
        } else {
            BattleAnim_SetActorEventTrack(arg0, (arg0->animationRecords)[0x152D]);
            if (*(s8 *)(arg0->animationRecords + 0x152D) < 0 || local.saved[5] <= 0) {
                BattleAnim_PlayRecordAlignedFrame(arg0, 0x105, 0x14);
            } else {
                BattleAnim_PlayRecordAlignedFrame(arg0, 0xFB, arg0->displayObject.unk_054.unk_04->unk_0A + 0x36);
            }
        }
        BattleAnim_ApplySleepPose(arg0);
    }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}
#undef CALL_FUNC_84111C8C

extern void BattleAnim_SetActorAnimation(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0);
extern s32 BattleAnim_UsesFullSleepAnim(ActivePokemon *);
void BattleAnim_UpdateModelEventSequence(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 0:
        if (arg0->unk_7E8 == 20) {
            arg0->unk_7F4 &= ~1;
            ModelAnim_ResumeEventTrack(arg0);
            arg0->unk_7F4 &= ~0x40;
            BattleAnim_ReleaseOwnerEffectsExceptDig(arg0);
            if (BattleAnim_UsesFullSleepAnim(arg0)) {
                BattleAnim_SetActorAnimation(arg0, (arg0->animationRecords)[5420]);
                BattleAnim_SetActorFrameWithVoice(arg0, 0);
                arg0->unk_7F6 = 1;
            } else {
                BattleAnim_SetActorEventTrack(arg0, (arg0->animationRecords)[5421]);
                BattleAnim_SetActorEventFrame(arg0, 0);
                arg0->unk_7F6 = 1;
            }
        }
        break;
    case 1:
        if (BattleAnim_UsesFullSleepAnim(arg0)) {
            if (ModelAnim_IsFinished(arg0)) {
                BattleAnim_SetActorAnimation(arg0, (arg0->animationRecords)[5020]);
                BattleAnim_SetActorFrameWithVoice(arg0, 0);
                arg0->unk_7E8 = 0;
                arg0->unk_7F6 = 2;
                BattleAnim_SignalPrimaryEventFlag(arg0);
                BattleAnim_SignalSecondaryEventFlag(arg0);
            }
        } else {
            if (BattleAnim_IsEventTrackComplete(arg0)) {
                BattleAnim_SetActorEventTrack(arg0, (arg0->animationRecords)[5021]);
                BattleAnim_SetActorEventFrame(arg0, 0);
                arg0->unk_7E8 = 0;
                arg0->unk_7F6 = 2;
                BattleAnim_SignalPrimaryEventFlag(arg0);
                BattleAnim_SignalSecondaryEventFlag(arg0);
            }
        }
        break;
    case 2:
        if (arg0->unk_7E8 == 30) {
            BattleAnim_FinishActorAction(arg0);
            arg0->unk_7F6 = 3;
        }
        break;
    case 4:
        BattleAnim_ApplyStatusOrStatePose(arg0);
        if (arg0->unk_7E8 == 60) {
            BattleAnim_FinishActorAction(arg0);
            arg0->unk_7F6 = 5;
        }
        break;
    }
}

extern void BattleCam_RestoreFullscreenViewport();
void BattleAnim_InitStatusCheckRow(ActivePokemon *arg0) {
    BattleSnapshot_SetDuration(0x3E);
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleCam_RestoreFullscreenViewport();
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0);
extern void BattleAnim_SyncActiveSubstituteModel(ActivePokemon *arg0);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_InitializeCategorySequence(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) return;
    BattleAnim_ResetOpponentToIdle(arg0);
    BattleAnim_SyncActiveSubstituteModel(arg0);
    arg0->unk_7E8 = 0;
    BattleSnapshot_SetDuration(62);
    arg0->unk_61A = 60;
    sMainCamController->unk_98 = 0;
    BattleAnim_SetMainCameraStageSet(arg0, 0);
    arg0->unk_61F = 255;
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
    case 44:
        arg0->unk_7F6 = 0;
        if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 4) {
            BattleAnim_ApplyStatusOrStatePose(arg0);
        } else {
            BattleAnim_ApplyFreezePose(arg0);
        }
        break;
    case 2:
        arg0->unk_7F6 = 0;
        BattleAnim_ApplyFreezePose(arg0);
        break;
    case 3:
    case 5:
        BattleAnim_ResetActorToIdlePose(arg0);
        break;
    case 4:
        BattleAnim_ApplySleepPose(arg0);
        break;
    case 7:
        BattleAnim_PlayActorCueRecord(arg0, 251);
        if (((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][1] & 2) {
            sMainCamController->unk_98 = 37;
        } else {
            sMainCamController->unk_98 = 36;
        }
        arg0->unk_61A = 35;
        BattleSnapshot_SetDuration(37);
        BattleAnim_ResetActorToIdlePose(arg0);
        break;
    case 8:
        arg0->unk_61A = 35;
        sMainCamController->unk_98 = 36;
        BattleAnim_ApplySleepPose(arg0);
        BattleSnapshot_SetDuration(37);
        break;
    case 9:
        sMainCamController->unk_98 = 38;
        arg0->unk_61A = 35;
        BattleAnim_ApplyFreezePose(arg0);
        BattleSnapshot_SetDuration(37);
        break;
    }
    BattleAnim_SignalPrimaryEventFlag(arg0);
    BattleAnim_SignalSecondaryEventFlag(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

/* mkdraft:BattleAnim_UpdateStatusCheckSequence begin */
void BattleAnim_UpdateStatusCheckSequence(ActivePokemon *arg0) {
    s16 val;
    s32 index;

    if (BattleAnim_IsResourceLoadBusy(arg0) != 0) {
        return;
    }
    switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
        case 0x2C:
            index = BattleActor_GetSideIndex(arg0);
            if (*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12) & 4) {
                BattleAnim_ApplyStatusOrStatePose(arg0);
                arg0->unk_7F4 &= ~2;
                BattleAnim_ResumeActorAnimation(arg0);
                BattleAnim_ReleaseOwnerEffectsExceptDig(arg0);
                arg0->unk_7F4 &= ~0x20;
            } else {
                switch (arg0->unk_7F6) {
                    case 0:
                        if (arg0->unk_7E8 == 0x23) {
                            arg0->unk_7F6 = 1;
                            arg0->unk_7F4 &= ~2;
                            ModelAnim_ResumeEventTrack(arg0);
                            arg0->displayObject.unk_000.unk_02 |= 0x20;
                            BattleAnim_ReleaseOwnerEffectsExceptDig(arg0);
                            arg0->unk_7F4 &= ~0x20;
                        }
                        break;
                    case 1:
                        val = (arg0->displayObject.unk_040.unk_08 >> 16) - 1;
                        if (val < 0) {
                            arg0->unk_7F6 = 2;
                            BattleAnim_PlayActorCueRecord(arg0, 0xFB);
                        }
                        BattleAnim_SetActorEventFrame(arg0, val);
                        BattleAnim_SetActorFrameWithVoice(arg0, val);
                        break;
                }
            }
            break;
        case 3:
        case 5:
            BattleAnim_UpdateIdleLoop(arg0);
            break;
        case 7:
            if (arg0->unk_7E8 >= 0x23) {
                BattleActor_ShowModel((u8 *)BattleActor_GetOpponent(arg0));
            }
            BattleAnim_UpdateIdleLoop(arg0);
            break;
        case 4:
        case 8:
            BattleAnim_LoopFullSleepAnim(arg0);
            break;
    }
    if (arg0->unk_61A == arg0->unk_7E8) {
        BattleAnim_FinishActorAction(arg0);
        arg0->unk_7F4 &= ~1;
        arg0->unk_7F4 &= ~2;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}
/* mkdraft:BattleAnim_UpdateStatusCheckSequence end */

extern void BattleAnim_SyncActiveSubstituteModel(ActivePokemon *);
void BattleAnim_InitConfusionCheckRow(ActivePokemon *arg0) {
    BattleSnapshot_SetDuration(0x1F);
    BattleAnim_SyncActiveSubstituteModel(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_SetupConfusionCheckCamera(ActivePokemon *arg0) {
    s32 index;

    if (BattleAnim_TryCommitLoadedResources(arg0) != 0) {
        BattleAnim_ResetOpponentToIdle(arg0);
        arg0->unk_7E8 = 0;
        BattleSnapshot_SetDuration(0x1F);
        index = BattleActor_GetSideIndex(arg0);
        if (((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x12)) & 2) != 0) {
            sMainCamController->unk_98 = 0x24;
        } else {
            sMainCamController->unk_98 = 0;
        }
        BattleAnim_SetMainCameraStageSet(arg0, 0);
        BattleAnim_ResetActorToIdlePose(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
void BattleAnim_UpdateConfusionCheck(ActivePokemon *arg0) {
    if (BattleAnim_IsResourceLoadBusy(arg0) != 0) return;

    BattleAnim_UpdateIdleLoop((u8 *)arg0);
    if (arg0->unk_7E8 == 2) {
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_QueueEventAnim(0x104, arg0);
        Audio_PlayBattleSfx(8, 0, 0);
    }
    if (arg0->unk_7E8 == 0x1E) {
        arg0->unk_7F4 &= 0xFFFE;
        arg0->unk_7F4 &= 0xFFFD;
        BattleAnim_ClearActorTransformState((u8 *)arg0);
        arg0->unk_7E8 = 0;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

void BattleAnim_ClampFaintFinalFrame(ActivePokemon *arg0) {
    u8 *temp_v0;
    u8 *temp_v1;
    s32 temp_a3;
    temp_v0 = arg0->displayObject.unk_000.unk_0C;
    temp_v1 = (u8 *)Port_ModelAnimationBank(temp_v0, 0); // PORT: was a call through the asset's N64 +0x2C getter
    if (arg0->unk_7E8 >= arg0->unk_61A) {
        BattleAnim_SetActorEventTrack(arg0, *(s8 *)(arg0->animationRecords + 0x13C5));
        if (*(s8 *)(arg0->animationRecords + 0x13C5) >= 0) {
            if (temp_v1[5] > 0) { // the bank's eventCount (+5 on both)
                temp_a3 = Port_ModelAnimEndFrame(arg0->displayObject.unk_054.unk_04) - 1; // PORT: the event header's end frame (raw BE data; N64 +0xA)
                if (temp_a3 < arg0->unk_61A) {
                    BattleAnim_SetActorEventFrame(arg0, temp_a3);
                } else {
                    BattleAnim_SetActorEventFrame(arg0, arg0->unk_61A);
                }
            }
        }
    }
}

void BattleAnim_InitFaintTimingAndCamera(ActivePokemon *arg0) {
    extern u8 sFaintCamPresetPool;
    extern u32 Math_NextLcg(void);
    void *temp_v1;

    if ((arg0->unk_7EC & 1) == 0) {
        // The fainting selector is a raw byte table, unlike the neighboring
        // lifted u16 selector arrays (17 must remain 17, not 0x1100).
        sMainCamController->unk_98 = Port_ReadBE16((u8 *)&sFaintCamPresetPool + (Math_NextLcg() % 3) * 2);
        temp_v1 = arg0->animationRecords;
        arg0->unk_619 = *(u8 *)((u8 *)temp_v1 + 0x13CF);
        arg0->unk_61A = *(u8 *)((u8 *)temp_v1 + 0x13CE);
        arg0->unk_620 = *(u8 *)((u8 *)temp_v1 + 0x13CD);
    }
}

extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_InitFaintRow(ActivePokemon *arg0) {
    extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);

    BattleSnapshot_SetDuration(0x258);
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_ReleaseOwnerPersistentEffects(arg0);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 3;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_RequestResourceListById(s32);
extern s32 BattleScene_U16ArrayContains(u16, s32 *, s32);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_LoadFaintEffectResources(ActivePokemon *arg0) {
    if (arg0->unk_7E8 >= 2) {
        arg0->unk_7F6 = 5;
        BattleSnapshot_SetDuration(0x258);
        if (BattleScene_U16ArrayContains(arg0->displayObject.modelId, (s32 *)&sFaintFloatingSpecies, 0x32)) {
            BattleAnim_RequestResourceListById(0x11A);
            arg0->unk_7E8 = 0;
        } else {
            BattleAnim_RequestResourceListById(0x11A);
            arg0->unk_7E8 = 0;
        }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void Audio_PlayCry(s32, s32);
extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_StartFaintAnimation(ActivePokemon *arg0) {
    if (arg0->unk_7F6 == 3) return;
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) return;
    BattleAnim_ResetOpponentToIdle(arg0);
    arg0->unk_7F4 = 0;
    BattleAnim_ResumeActorAnimation(arg0);
    BattleAnim_ReleaseOwnerPersistentEffects(arg0);
    Audio_PlayCry(arg0->unk_658, 1);
    BattleAnim_InitFaintTimingAndCamera(arg0);
    arg0->unk_7E8 = 0;
    BattleSnapshot_SetDuration(0x258);
    if (sMainCamController->unk_98 != 0x21) BattleAnim_SetMainCameraStageSet(arg0, 0xB);
    arg0->unk_7EA = 0;
    BattleAnim_PlayActorCueRecord(arg0, 0xFD);
    arg0->unk_7F6 = 0;
    BattleAnim_SignalPrimaryEventFlag(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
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

u8 BattleActor_GetSpecialCueBoneId(ActivePokemon *, M2C_UNK);                   /* extern */

void BattleAnim_UpdateFaintSequence(ActivePokemon *arg0) {
    if ((arg0->unk_7F6 != 3) && (BattleAnim_IsResourceLoadBusy(arg0) == 0)) {
        if (arg0->unk_7F6 == 0) {
            if (arg0->unk_619 == arg0->unk_7E8) {
                if (BattleActor_GetSpecialCueBoneId(arg0, 0x119) != 0xFF) {
                    BattleAnim_QueueEventAnim(0x119, arg0);
                    Audio_PlayBattleSfx(7, (s32) arg0->displayObject.modelId, 0);
                }
                BattleAnim_SignalSecondaryEventFlag(arg0);
            }
            if (arg0->unk_61A == arg0->unk_7E8) {
                Audio_PlayBattleSfx(6, 0, 0);
                BattleAnim_QueueEventAnim(0x11A, arg0);
                BattleSnapshot_SetDuration(0);
                arg0->unk_7F6 = 2;
            }
        }
        if ((arg0->unk_7EC & 1) && ((arg0->unk_61A + 0x19) == arg0->unk_7E8)) {
            BattleActor_HideAndPauseStatusVfx(arg0);
        }
        BattleAnim_ClampFaintFinalFrame(arg0);
    }
}

void BattleAnim_InitFaintedRecallRow(ActivePokemon *arg0) {
    BattleSnapshot_SetDuration(0x50);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleActor_HideAndPauseStatusVfx();
void BattleAnim_UpdateFaintedRecall(ActivePokemon *arg0) {
    s32 temp_v0;

    temp_v0 = *(u16 *)((u8 *)sActiveSnapshotPtr + 6);
    if (temp_v0 == 0x4D) {
        BattleAnim_SignalSecondaryEventFlag(arg0);
        BattleAnim_SignalPrimaryEventFlag(arg0);
        temp_v0 = *(u16 *)((u8 *)sActiveSnapshotPtr + 6);
    }
    if (temp_v0 == 0x37) {
        BattleActor_HideAndPauseStatusVfx(arg0);
    }
    BattleAnim_ClampFaintFinalFrame(arg0);
}

extern void BattleSnapshot_SetDuration(s32);
extern s32 Pokemon_IsShinyDvs(s32);
extern u8 *sActiveSnapshotPtr;
void BattleAnim_ResetPackedModelState(ActivePokemon *arg0) {
    s32 variant;
    struct {
        u16 format_input;
        u8 side;
    } model;
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleSnapshot_SetDuration(300);
    model.side = BattleActor_GetSideIndex(arg0);
    model.format_input = ((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][2];
    variant = Port_BattleShiny(model.side, Pokemon_IsShinyDvs(model.format_input)); // PORT: LZ's shiny choice (hue_choice.c)
    BattleAnim_RequestSpeciesModelLoad(arg0->unk_5C0, arg0->unk_65C,
        *(Func80041FA0State *)(((u8 (*)[16])(sActiveSnapshotPtr + 16))[model.side] + 8), variant);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
void BattleAnim_PollModelReload(ActivePokemon *arg0) {
    // PORT: SceneLoader_PollModelLoad is declared in port_types.h
    extern void BattleAnim_RebuildSpeciesModel(ActivePokemon *);

    if (SceneLoader_PollModelLoad(arg0->unk_5C0) != 0) {
        BattleAnim_RebuildSpeciesModel(arg0);
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 1;
        sMainCamController->unk_98 = 0;
        BattleAnim_SetMainCameraStageSet(arg0, 0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

void BattleAnim_FinishModelReload(ActivePokemon *arg0) {
    if (((arg0->unk_7F6) != 0) && ((arg0->unk_7E8) == 4)) {
        BattleAnim_ClearActorTransformState(arg0);
        BattleSnapshot_SetDuration(0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_InitBeatUpModelRestore(ActivePokemon *arg0) {
    s32 first;
    s32 second;
    u8 saved;
    s32 result;

    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleSnapshot_SetDuration(0x12C);
    first = BattleActor_GetSideIndex(arg0);
    arg0->unk_65C = *(u16 *)((u8 *)sActiveSnapshotPtr + (first << 4) + 0xC);
    BattleAnim_ReleaseOwnerPersistentEffects(arg0);
    saved = (u8)BattleActor_GetSideIndex(arg0);
    second = BattleActor_GetSideIndex(arg0);
    result = Port_BattleShiny(second, Pokemon_IsShinyDvs(*(u16 *)((u8 *)sActiveSnapshotPtr + (second << 4) + 0x14))); // PORT: LZ's shiny choice (hue_choice.c)
    BattleAnim_RequestSpeciesModelLoad(arg0->unk_5C0, arg0->unk_65C, *(Func80041FA0State *)((u8 *)sActiveSnapshotPtr + (saved << 4) + 0x18), result);
    BattleAnim_ResetOpponentToIdle(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

// PORT: SceneLoader_PollModelLoad is declared in port_types.h
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
void BattleAnim_PollBeatUpModelRestore(ActivePokemon *arg0) {
    // PORT: SceneLoader_PollModelLoad is declared in port_types.h
    extern void BattleAnim_RebuildSpeciesModel(ActivePokemon *);
    extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
    s32 index;

    BattleAnim_ApplyStatusOrStatePose(BattleActor_GetOpponent(arg0));
    if (SceneLoader_PollModelLoad(arg0->unk_5C0) != 0) {
        BattleAnim_RebuildSpeciesModel(arg0);
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 1;
        index = BattleActor_GetSideIndex(arg0);
        if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x10) & 7) != 0) {
            BattleAnim_QueueEventAnim(0x100, arg0);
        }
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_FinishBeatUpModelRestore(ActivePokemon *arg0) {
    if (arg0->unk_7F6 != 0) {
        BattleAnim_ApplyStatusOrStatePose(BattleActor_GetOpponent(arg0));
        if (arg0->unk_7E8 == 4) {
            BattleAnim_ClearActorTransformState(arg0);
            BattleSnapshot_SetDuration(0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
        }
    }
}

extern void BattleAnim_RequestResourceListById(s32);
void BattleAnim_InitSwitchOutRecallRow(ActivePokemon *arg0) {
    arg0->unk_618 = 1;
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_RequestResourceListById(0x126);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern u32 Math_NextLcg(void);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_StartSwitchOutRecall(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) return;
    BattleAnim_ResetOpponentToIdle(arg0); arg0->unk_7E8 = 0; BattleSnapshot_SetDuration(0x258);
    sMainCamController->unk_98 = *(u16 *)((u8 *)&sRecallSwitchOutCamPresetPool + ((Math_NextLcg() & 3) << 1)); BattleAnim_SetMainCameraStageSet(arg0, 0x1B); Audio_PlayBattleSfx(6, 0, 0);
    switch (*(u16 *)((u8 *)sActiveSnapshotPtr + 4)) { case 0x20: sMainCamController->unk_98 = 0x11; BattleAnim_ReleaseOwnerPersistentEffects(arg0); BattleAnim_ApplyFreezePose(arg0); break; case 0x1E: BattleAnim_SetActorAnimation(arg0, *(u8 *)(arg0->animationRecords + 0x139C)); break; case 0x1F: BattleAnim_ReleaseOwnerPersistentEffects(arg0); BattleAnim_SetActorAnimation(arg0, *(u8 *)(arg0->animationRecords + 0x139C)); BattleAnim_ApplySleepPose(arg0); break; default: break; }
    BattleAnim_SignalPrimaryEventFlag(arg0); BattleAnim_QueueEventAnim(0x126, arg0);arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_FinishSwitchOutRecall(ActivePokemon *arg0) {
    if (BattleAnim_IsResourceLoadBusy(arg0) == 0) {
        if (arg0->unk_7E8 == 0x46) {
            arg0->unk_7F4 = arg0->unk_7F4 & 0xFFFE;
            arg0->unk_7F4 = arg0->unk_7F4 & 0xFFFD;
            BattleAnim_ClearActorTransformState((u8 *)arg0);
            arg0->unk_7E8 = 0;
            BattleSnapshot_SetDuration(0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
        }
    }
}

void BattleAnim_UpdateModelSwapRoar(ActivePokemon *arg0) {
    s8 temp_v0;

    temp_v0 = (arg0->unk_7F6);
    switch (temp_v0) {                              /* irregular */
    case 1:
        (arg0->unk_7F6) = 2;
        return;
    case 2:
        BattleAnim_PlayActorCueRecord(arg0, 0xFC);
        (arg0->unk_7F6) = 3;
        return;
    case 3:
        if (ModelAnim_IsFinished(arg0) != 0) {
            BattleAnim_ClearActorTransformState(arg0);
            BattleAnim_PlayActorCueRecord(arg0, 0xFB);
            BattleSnapshot_SetDuration(0);
        }
        return;
    }
}

extern s32 Pokemon_IsShinyDvs(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_RequestTransformModelLoad(ActivePokemon *arg0) { s32 first; s32 second; u8 saved; s32 result; first = BattleActor_GetSideIndex(arg0); arg0->unk_65C = *(u16 *)((u8 *)sActiveSnapshotPtr + (first << 4) + 0xC); saved = (u8)BattleActor_GetSideIndex(arg0); second = BattleActor_GetSideIndex(arg0); result = Port_BattleShiny(second, Pokemon_IsShinyDvs(*(u16 *)((u8 *)sActiveSnapshotPtr + (second << 4) + 0x14))); BattleAnim_RequestSpeciesModelLoad(arg0->unk_5C0, arg0->unk_65C, *(Func80041FA0State *)((u8 *)sActiveSnapshotPtr + (saved << 4) + 0x18), result); arg0->unk_7F6 = 3; } // PORT: LZ's shiny choice (hue_choice.c)

extern void Audio_PlayMoveSound(int, u32, s32, ...);
// PORT: SceneLoader_PollModelLoad is declared in port_types.h
extern void BattleAnim_QueueMoveAttack(s32, ActivePokemon *, ActivePokemon *);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *BattleActor_GetOpponent();
void BattleAnim_PollTransformModelLoad(ActivePokemon *arg0) {
    u8 *entry;
    if (SceneLoader_PollModelLoad(arg0->unk_5C0)) {
        Audio_PlayMoveSound(arg0->unk_618, arg0->unk_658, 0);
        BattleAnim_QueueMoveAttack(arg0->unk_618, arg0, BattleActor_GetOpponent(arg0));
        BattleAnim_ResetOpponentToIdle(arg0);
        BattleAnim_RebuildSpeciesModel(arg0);
        entry = arg0->unk_618 * 0x14 + arg0->animationRecords;
        arg0->unk_628 = entry[-8];
        arg0->unk_62A = entry[-7];
        arg0->unk_62C = entry[-6];
        arg0->unk_661 = entry[-5];
        arg0->unk_7E8 = 0;
        sMainCamController->unk_98 = 0;
        BattleAnim_SetMainCameraStageSet(arg0, 0);
        arg0->unk_7F6 = 4;
    }
}

void BattleAnim_LoadTransformMoveParams(ActivePokemon *arg0) {
    u8 *entry;
    s32 index;
    if ((arg0->unk_7EC & 1) == 0) {
        sMainCamController->unk_98 = 0;
        index = arg0->unk_618 - 1;
        entry = arg0->animationRecords + (index * 0x14);
        arg0->unk_616 = entry[0];
        arg0->unk_61F = 0xFF;
        arg0->unk_617 = entry[1];
        arg0->unk_619 = entry[0xB];
        arg0->unk_61A = entry[0xA];
        arg0->unk_61B = entry[6];
        arg0->unk_620 = entry[9];
        arg0->unk_61C = entry[2];
        arg0->unk_61D = entry[3];
        arg0->unk_628 = entry[0xC];
        arg0->unk_62A = entry[0xD];
        arg0->unk_62C = entry[0xE];
        arg0->unk_661 = entry[0xF];
    }
}

void BattleAnim_InitTransformMoveRow(ActivePokemon *arg0) {
    BattleAnim_ClearEffectsAndFadeSfx();
    (arg0->unk_7F6) = 0;
    (arg0->unk_618) = (u8) (*(u8 *)((u8 *)(sActiveSnapshotPtr) + (8)));
    BattleAnim_RequestMoveResourceList(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SelectCameraPreset(BattleCameraController *, u16);
extern void BattleAnim_SetActorAnimation(ActivePokemon *arg0, s32 arg1);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_StartTransformMove(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0)) {
        arg0->unk_7E8 = 0;
        BattleAnim_LoadTransformMoveParams(arg0);
        BattleAnim_SelectCameraPreset(sMainCamController, Port_ReadBE16(D_841849B6 + arg0->unk_618 * 8)); // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
        BattleAnim_SetMainCameraStageSet(arg0, 0);
        BattleAnim_SetActorEventTrack(arg0, arg0->unk_617);
        BattleAnim_SetActorAnimation(arg0, arg0->unk_616);
        BattleAnim_SetActorFrameWithVoice(arg0, arg0->unk_61B);
        BattleAnim_SetActorEventFrame(arg0, arg0->unk_61B);
        if (arg0->unk_61A == 0) {
            arg0->unk_7E8 = arg0->unk_61B - 1;
            BattleSnapshot_SetDuration(500);
        } else {
            arg0->unk_7E8 = arg0->unk_61B;
            BattleSnapshot_SetDuration(500);
        }
        arg0->unk_7F6 = 1;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *);
void BattleAnim_UpdateTransformCast(ActivePokemon *arg0) { if (arg0->unk_619 == arg0->unk_7E8) { arg0->unk_7F6 = 2; if (sMainCamController->unk_98 == 4) sMainCamController->unk_88 = 60.0f; BattleAnim_SignalPrimaryEventFlag(arg0); } if (ModelAnim_IsFinished(arg0) != 0) { BattleAnim_SetActorEventTrack(arg0, (arg0->animationRecords)[0x139D]); BattleAnim_SetActorAnimation(arg0, (arg0->animationRecords)[0x139C]); } }

extern void BattleAnim_RequestTransformModelLoad(ActivePokemon *);
extern void BattleSnapshot_SetDuration(s32);
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
void BattleAnim_UpdateTransformSequence(ActivePokemon *arg0) {
    s8 status;
    status = arg0->unk_7F6;
    switch (status) {
    case 1:
        BattleAnim_UpdateTransformCast(arg0);
        break;
    case 2:
        BattleAnim_RequestTransformModelLoad(arg0);
        break;
    case 3:
        BattleAnim_PollTransformModelLoad(arg0);
        break;
    case 4:
        if (arg0->unk_7E8 == 0x28) {
            BattleAnim_ClearActorTransformState(arg0);
            BattleSnapshot_SetDuration(0);
            arg0->unk_7F6 = 5;
        }
        break;
    }
}

void BattleAnim_InitSubstituteCreateRow(ActivePokemon *arg0)
{
  int new_var;
  new_var = 0xA4;
  (arg0->unk_7E8) = 0;
  (arg0->unk_7F6) = 0;
  BattleSnapshot_SetDuration(0x64);
  (arg0->unk_618) = new_var;
  BattleAnim_ClearEffectsAndFadeSfx();
  BattleAnim_RequestMoveResourceList(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SelectCameraPreset(BattleCameraController *, u16);
extern void Announcer_HandleMoveEvent(s32, s32, u32, s32);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *, s32);
void BattleAnim_StartSubstituteCreate(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) == 0) {
        return;
    }
    BattleAnim_ResetOpponentToIdle(arg0);
    arg0->unk_7E8 = 0;
    BattleAnim_PlayActorCueRecord(arg0, 0xFB);
    BattleAnim_SelectCameraPreset(sMainCamController,
        Port_ReadBE16(D_841849B6 + (arg0->unk_618 << 3))); // PORT: BE read (raw ROM bytes in the lifted sArenaOverviewCamPresets block; native reads gave 0x2800 for 40)
    BattleAnim_SetMainCameraStageSet(arg0, 0);
    arg0->unk_7F6 = 1;
    Announcer_HandleMoveEvent(BattleActor_GetSideIndex(arg0) & 0xFF,
        arg0->unk_618, arg0->displayObject.modelId, 0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *);
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_UpdateSubstituteCreate(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        if (arg0->unk_7E8 != 30) break;
        arg0->unk_7F6 = 2;
        BattleAnim_TriggerMoveEffectAndSfx(arg0);
        break;
    case 2:
        arg0->unk_7E8 = 0;
        BattleAnim_LoadSpecialModel(arg0);
        BattleActor_ResetStagePosition(arg0);
        sMainCamController->unk_98 = 0;
        BattleAnim_SetMainCameraStageSet(arg0, 0);
        arg0->unk_7EA = 0;
        arg0->unk_7F6 = 3;
        BattleAnim_SignalPrimaryEventFlag(arg0);
        break;
    case 3:
        if (arg0->unk_7E8 == 40) {
            BattleSnapshot_SetDuration(0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
        }
        break;
    }
}

extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_InitSubstituteBreakRow(ActivePokemon *arg0) {
    extern void BattleAnim_PruneOwnerPersistentEffects(ActivePokemon *);

    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleSnapshot_SetDuration(0x3E8);
    BattleAnim_LoadSpecialModel(arg0);
    arg0->unk_618 = 0x90;
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_PruneOwnerPersistentEffects(arg0);
    BattleAnim_RequestMoveResourceList(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

void BattleAnim_StartSubstituteBreak(ActivePokemon *arg0) {
    BattleAnim_ApplyStatusOrStatePose(arg0);
    BattleAnim_HoldDiglettBurrowPose(arg0);
    if (BattleAnim_TryCommitLoadedResources(arg0) != 0) {
        BattleAnim_ResetOpponentToIdle(arg0);
        BattleAnim_PlayActorCueRecord(arg0, 0xFB);
        (sMainCamController->unk_98) = 0;
        BattleAnim_SetMainCameraStageSet(arg0, 0);
        (arg0->unk_7F6) = 1;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void BattleAnim_QueueMoveAttack(s32, ActivePokemon *, ActivePokemon *);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern void BattleAnim_SignalSecondaryEventFlag(ActivePokemon *arg0);
extern void BattleAnim_RefreshSpeciesModel();
extern ActivePokemon *BattleActor_GetOpponent();
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateSubstituteBreak(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        if (arg0->unk_7E8 == 30) {
            arg0->unk_7F6 = 2;
            BattleAnim_QueueMoveAttack(0x90, arg0, BattleActor_GetOpponent(arg0));
            Audio_PlayBattleSfx(0x2D, 0, 0);
        }
        break;
    case 2:
        arg0->unk_7E8 = 0;
        BattleAnim_RefreshSpeciesModel(arg0);
        sMainCamController->unk_98 = 0;
        BattleAnim_SetMainCameraStageSet(arg0, 0);
        arg0->unk_7EA = 0;
        arg0->unk_7F6 = 3;
        BattleAnim_SignalPrimaryEventFlag(arg0);
        BattleAnim_SignalSecondaryEventFlag(arg0);
        if (((u16 (*)[8])(sActiveSnapshotPtr + 0x10))[BattleActor_GetSideIndex(arg0)][0] == 0x20) {
            BattleAnim_ApplyFreezePose(arg0);
        } else if (((u16 (*)[8])(sActiveSnapshotPtr + 0x10))[BattleActor_GetSideIndex(arg0)][0] & 7) {
            BattleAnim_ApplySleepPose(arg0);
        }
        break;
    case 3:
        if (arg0->unk_7E8 == 50) {
            BattleSnapshot_SetDuration(0);
            arg0->unk_7F6 = 4;
        }
        break;
    }
    BattleAnim_HoldDiglettBurrowPose(arg0);
}

void BattleAnim_SyncForcedSwitchSpecies(ActivePokemon *arg0) {
    s32 index;
    if ((arg0->unk_7EC & 1) == 0) {
        index = BattleActor_GetSideIndex(arg0);
        arg0->unk_65C = *(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0xC);
    }
}

extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_InitForcedSwitchInRow(ActivePokemon *arg0) {
    s32 reservation;
    u8 padding;
    u8 index;
    s32 value;
    BattleAnim_SyncForcedSwitchSpecies((arg0->unk_7F6 = 0, arg0));
    BattleSnapshot_SetDuration(0x12C);
    arg0->unk_7E8 = 0;
    index = BattleActor_GetSideIndex(arg0);
    value = Port_BattleShiny(BattleActor_GetSideIndex(arg0), Pokemon_IsShinyDvs(*(u16 *)(((u8 (*)[0x10])sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg0)] + 0x14))); // PORT: LZ's shiny choice (hue_choice.c)
    BattleAnim_RequestSpeciesModelLoad(arg0->unk_5C0, arg0->unk_65C, *(Func80041FA0State *)(((u8 (*)[0x10])sActiveSnapshotPtr)[index] + 0x18), value);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

// PORT: SceneLoader_PollModelLoad is declared in port_types.h
void BattleAnim_PollForcedSwitchInLoad(ActivePokemon *arg0) {
    if (SceneLoader_PollModelLoad((arg0->unk_5C0)) != 0) {
        BattleAnim_ResetOpponentToIdle(arg0);
        BattleAnim_ClearStaleStatusEffects(arg0);
        BattleAnim_RebuildSpeciesModel(arg0);
        BattleSnapshot_SetDuration(0x384);
        (arg0->unk_7EA) = 0;
        (arg0->unk_7E8) = 0;
        (arg0->unk_7F6) = 1;
        (arg0->displayObject.materialAlpha) = 0;
        BattleAnim_QueueEventAnim(0x12C, arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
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

void BattleAnim_UpdateForcedSwitchIn(ActivePokemon *arg0) {
    s8 temp_v0;
    u16 temp_v0_2;
    u16 temp_v0_3;

    temp_v0 = arg0->unk_7F6;
    switch (temp_v0) {                              /* switch 1; irregular */
    case 1:                                         /* switch 1 */
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 2;
        if (sMainCamController->unk_98 != 0x21) {
            arg0->unk_7EA = 0;
            sMainCamController->unk_98 = 0;
            BattleAnim_SetMainCameraStageSet(arg0, 0);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        if (arg0->unk_7E8 == 5) {
            temp_v0_2 = M2C_FIELD(sActiveSnapshotPtr, u16 *, 4);
            switch (temp_v0_2) {                    /* switch 2; irregular */
            case 45:                                /* switch 2 */
                BattleAnim_PlayActorCueRecord(arg0, 0xFB);
                break;
            case 46:                                /* switch 2 */
                BattleAnim_ApplyFreezePose(arg0);
                break;
            case 47:                                /* switch 2 */
                BattleAnim_ApplySleepPose(arg0);
                break;
            }
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 3;
            BattleAnim_SignalPrimaryEventFlag(arg0);
            return;
        }
        break;
    case 3:                                         /* switch 1 */
        temp_v0_3 = M2C_FIELD(sActiveSnapshotPtr, u16 *, 4);
        switch (temp_v0_3) {                        /* switch 3; irregular */
        case 45:                                    /* switch 3 */
            if (arg0->unk_7E8 == 0x3C) {
                BattleAnim_ClearActorTransformState(arg0);
                BattleSnapshot_SetDuration(0);
                arg0->unk_7F6 = 6;
                return;
            }
            break;
        case 47:                                    /* switch 3 */
            if (arg0->unk_7E8 == 6) {
                BattleAnim_QueueEventAnim(0x100, arg0);
            }
            BattleAnim_LoopFullSleepAnim(arg0);
            if (arg0->unk_7E8 == 0x3C) {
                arg0->unk_7F4 = (u16) (arg0->unk_7F4 & 0xFFFE);
                BattleAnim_ClearActorTransformState(arg0);
                BattleSnapshot_SetDuration(0);
                arg0->unk_7F6 = 6;
                return;
            }
            break;
        case 46:                                    /* switch 3 */
            if (arg0->unk_7E8 == 6) {
                BattleAnim_QueueEventAnim(0xFE, arg0);
            }
            if (arg0->unk_7E8 == 0x3C) {
                arg0->unk_7F4 = (u16) (arg0->unk_7F4 & 0xFFFD);
                BattleAnim_ClearActorTransformState(arg0);
                BattleSnapshot_SetDuration(0);
                arg0->unk_7F6 = 6;
            }
            break;
        }
        break;
    }
}

void BattleAnim_SyncSendOutSpecies(ActivePokemon *arg0) {
    s32 index;
    if ((arg0->unk_7EC & 1) == 0) {
        index = BattleActor_GetSideIndex(arg0);
        arg0->unk_65C = *(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0xC);
    }
}

extern void BattleActor_HideAndPauseStatusVfx(ActivePokemon *);
extern u32 Math_NextLcg(void);
extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleAnim_ResetMainCameraStages(void);
extern void BattleSnapshot_SetDuration(s32);
extern void BattleCam_InitSideOriginPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2);// PORT: as defined in game/src/fragments/battle_engine/fragment79_37A6E0.c
extern u8 * sActiveSnapshotPtr;
void BattleAnim_InitializePackedModelState(ActivePokemon *arg0) {
    extern u8 sSendOutCamPresetPool[];
    s32 variant;
    struct {
        u16 format_input;
        u8 side;
    } model;
    BattleAnim_ClearActiveEffects();
    BattleAnim_ResetOpponentToIdle(arg0);
    BattleActor_HideAndPauseStatusVfx(arg0);
    arg0->unk_7F6 = 0;
    BattleAnim_SyncSendOutSpecies(arg0);
    BattleSnapshot_SetDuration(300);
    arg0->unk_7E8 = 0;
    if (sMainCamController->unk_98 != 33) {
        BattleAnim_ResetMainCameraStages();
        // This selector table is also raw bytes; preserve the N64 halfword order.
        sMainCamController->unk_98 = Port_ReadBE16(sSendOutCamPresetPool + (Math_NextLcg() & 1) * 2);
        BattleCam_InitSideOriginPreset(sMainCamController->camera, arg0, sMainCamController->unk_98);
    }
    model.side = BattleActor_GetSideIndex(arg0);
    model.format_input = ((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][2];
    variant = Port_BattleShiny(model.side, Pokemon_IsShinyDvs(model.format_input)); // PORT: LZ's shiny choice (hue_choice.c)
    BattleAnim_RequestSpeciesModelLoad(arg0->unk_5C0, arg0->unk_65C,
        *(Func80041FA0State *)(((u8 (*)[16])(sActiveSnapshotPtr + 16))[model.side] + 8), variant);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

// PORT: SceneLoader_PollModelLoad is declared in port_types.h
extern void BattleAnim_RequestResourceListById(s32);
void BattleActor_HideAndPauseStatusVfx(ActivePokemon *arg0);
void BattleAnim_PollSendOutModelLoad(ActivePokemon *arg0) {
    BattleActor_HideAndPauseStatusVfx(arg0);
    if (SceneLoader_PollModelLoad((arg0->unk_5C0)) != 0) {
        BattleAnim_ResetOpponentToIdle(arg0);
        BattleAnim_ClearStaleStatusEffects(arg0);
        BattleAnim_RebuildSpeciesModel(arg0);
        BattleSnapshot_SetDuration(0x384);
        (arg0->unk_7EA) = 0;
        (arg0->unk_7E8) = 0;
        (arg0->unk_7F6) = 1;
        BattleAnim_ResetOpponentToIdle(arg0);
        (arg0->displayObject.materialAlpha) = 0;
        BattleAnim_RequestResourceListById(0x122);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
        BattleActor_HideAndPauseStatusVfx(arg0);
    }
}

extern void BattleCam_ApproachSwitchInOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);
extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void Audio_PlayCry(s32, s32);
extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern void BattleActor_HideAndPauseStatusVfx();
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern void BattleSnapshot_SetDuration(s32);
extern void BattleAnim_ClearActorTransformState(ActivePokemon *);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateCategoryCameraSequence(ActivePokemon *arg0) {
    s16 saved_camera;
    switch (arg0->unk_7F6) {
    case 1:
        arg0->displayObject.materialAlpha = 0;
        BattleActor_HideAndPauseStatusVfx(arg0);
        if (BattleAnim_TryCommitLoadedResources(arg0) != 0) {
            arg0->displayObject.materialAlpha = 0;
            BattleActor_ShowModel(arg0);
            BattleAnim_QueueEventAnim(290, arg0);
            Audio_PlayBattleSfx(5, 0, 0);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 2;
            sMainCamController->unk_44 = 0.0f;
            switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
            case 33: case 34: case 41: case 56:
                BattleAnim_PlayActorCueRecord(arg0, 251);
                break;
            case 36: case 43: case 58:
                BattleAnim_ApplyFreezePose(arg0);
                break;
            case 35: case 42: case 57:
                ModelAnim_ResumeEventTrack(arg0);
                BattleAnim_ApplySleepPose(arg0);
                break;
            }
        }
        break;
    case 2:
        saved_camera = sMainCamController->unk_98;
        if (sMainCamController->unk_98 == 0) sMainCamController->unk_98 = 6;
        else sMainCamController->unk_98 = 0;
        if (arg0->unk_7E8 == 1) {
            BattleCam_LoadOrbitPreset(sMainCamController->camera, arg0, sMainCamController, arg0->displayObject.unk_01E.y);
            sMainCamController->unk_3C = 0;
        }
        if (arg0->unk_7E8 == 49) {
            if (Port_BattleShiny(BattleActor_GetSideIndex(arg0), Pokemon_IsShinyDvs(((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][2])) == 1) Audio_PlayBattleSfx(61, 0, 0); // PORT: LZ's shiny choice (hue_choice.c)
            else Audio_PlayBattleSfx(60, 0, 0);
        }
        if (arg0->unk_7E8 == 62) sMainCamController->unk_44 = 0.0f;
        if (arg0->unk_7E8 < 62) BattleCam_ApproachSwitchInOrbit(sMainCamController->camera, arg0, 50.0f, 70.0f, 0.0f, 0);
        else BattleCam_ApproachSwitchInOrbit(sMainCamController->camera, arg0, 75.0f, 30.0f, 0.5f, 7281);
        sMainCamController->unk_98 = saved_camera;
        if (arg0->unk_7E8 >= 97) {
            if (sMainCamController->unk_98 != 33) {
                arg0->unk_7EA = 0;
                if (sMainCamController->unk_98 == 0) sMainCamController->unk_98 = 6;
                else sMainCamController->unk_98 = 0;
                BattleAnim_SetMainCameraStageSet(arg0, 26);
            }
            arg0->unk_7F4 = 0;
            arg0->unk_7F6 = 3;
        }
        break;
    case 3:
        if (*(u16 *)(sActiveSnapshotPtr + 4) == 33 || *(u16 *)(sActiveSnapshotPtr + 4) == 34 || *(u16 *)(sActiveSnapshotPtr + 4) == 41 || *(u16 *)(sActiveSnapshotPtr + 4) == 56) {
            BattleAnim_PlayActorCueRecord(arg0, 252);
            Audio_PlayCry(arg0->unk_658, 4);
        }
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 4;
        BattleAnim_SignalPrimaryEventFlag(arg0);
        break;
    case 4:
        if (arg0->unk_7E8 == 5) arg0->unk_7F6 = 5;
        break;
    case 5:
        switch (*(u16 *)(sActiveSnapshotPtr + 4)) {
        case 33: case 34: case 41: case 56:
            if (ModelAnim_IsFinished(arg0)) {
                BattleAnim_ClearActorTransformState(arg0);
                BattleSnapshot_SetDuration(0);
                BattleAnim_PlayActorCueRecord(arg0, 251);
                arg0->unk_7F6 = 6;
            }
            break;
        case 35: case 42: case 57:
            if (Port_BattleShiny(BattleActor_GetSideIndex(arg0), Pokemon_IsShinyDvs(((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][2])) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
                if (arg0->unk_7E8 == 16) BattleAnim_QueueEventAnim(256, arg0);
            } else {
                if (arg0->unk_7E8 == 6) BattleAnim_QueueEventAnim(256, arg0);
            }
            BattleAnim_LoopFullSleepAnim(arg0);
            if (arg0->unk_7E8 == 80) {
                arg0->unk_7F4 &= 0xFFFE;
                BattleAnim_ClearActorTransformState(arg0);
                BattleSnapshot_SetDuration(0);
                arg0->unk_7F6 = 6;
            }
            break;
        case 36: case 43: case 58:
            if (Port_BattleShiny(BattleActor_GetSideIndex(arg0), Pokemon_IsShinyDvs(((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][2])) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
                if (arg0->unk_7E8 == 16) BattleAnim_QueueEventAnim(254, arg0);
            } else {
                if (arg0->unk_7E8 == 6) BattleAnim_QueueEventAnim(254, arg0);
            }
            if (arg0->unk_7E8 == 80) {
                arg0->unk_7F4 &= 0xFFFD;
                BattleAnim_ClearActorTransformState(arg0);
                BattleSnapshot_SetDuration(0);
                arg0->unk_7F6 = 6;
            }
            break;
        }
        break;
    }
}

extern void BattleCam_ApproachSwitchInOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);

/* mkdraft:BattleAnim_UpdateIntroRevealCamera begin */
extern void BattleCam_ApproachSwitchInOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);


void BattleAnim_UpdateIntroRevealCamera(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2) {
    arg1->unk_98 = 0;
    if (sSide0BattleActor->unk_7E8 == 1) {
        BattleCam_LoadOrbitPreset(arg1->camera, arg0, arg1, arg0->displayObject.unk_01E.y);
    }
    if (sSide0BattleActor->unk_7E8 == arg2 - 0x23) {
        arg1->unk_44 = 0.0f;
    }
    if (sSide0BattleActor->unk_7E8 < arg2 - 0x23) {
        BattleCam_ApproachSwitchInOrbit(arg1->camera, arg0, 50.0f, 70.0f, 0.0f, 0);
    } else {
        BattleCam_ApproachSwitchInOrbit(arg1->camera, arg0, 75.0f, 30.0f, 0.5f, 0x1C71);
    }
}
/* mkdraft:BattleAnim_UpdateIntroRevealCamera end */

extern void BattleAnim_ResetActorCallbacks(ActivePokemon *);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_InitIntroSendOutRow(ActivePokemon *arg0) {
    BattleAnim_ResetActorCallbacks(sSide1BattleActor);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleSnapshot_SetDuration(0x320);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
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

void BattleCam_InitSideOriginPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2);               /* extern */ // PORT: as defined in game/src/fragments/battle_engine/fragment79_37A6E0.c

void BattleAnim_StartIntroFirstMonReveal(ActivePokemon *arg0) {
    BattleAnim_PlayActorCueRecord(sSide0BattleActor, 0xFC);
    Audio_PlayCry(sSide0BattleActor->displayObject.modelId, 4);
    BattleAnim_PlayActorCueRecord(sSide1BattleActor, 0xFB);
    sSide0BattleActor->unk_7EA = 0;
    sSide1BattleActor->unk_7EA = 0;
    sSide0BattleActor->unk_7F6 = 1;
    sMainCamController->unk_98 = 0;
    BattleAnim_SetMainCameraStageSet(arg0, 0x1A);
    sSubCamController->unk_98 = 0;
    BattleCam_InitSideOriginPreset(sSubCamController->camera, sSide1BattleActor, sSubCamController->unk_98);
    BattleActor_ShowModel((u8 *) arg0);
    arg0->displayObject.materialAlpha = 0;
    BattleActor_SetSplitAnimType((u8 *) sSide1BattleActor);
    BattleActor_HideAndPauseStatusVfx((u8 *) sSide1BattleActor);
    BattleAnim_SignalPrimaryEventFlag(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleCam_SetViewportRect(BattleCameraController *arg0, s16 a1, s16 a2, s16 a3, s16 a4);
extern void BattleAnim_UpdateIntroRevealCamera(ActivePokemon *, BattleCameraController *, s32);
extern s32 Math_StepToS32(s32, s32, s32, s32);
extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void Audio_PlayCry(s32, s32);
extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
extern void BattleCam_InitSideOriginPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2);// PORT: as defined in game/src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleAnim_ResetMainCameraStages(void);
extern void BattleAnim_ResetSubCameraStages(void);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern void BattleActor_HideAndPauseStatusVfx();
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateSideTrackViewportTransition(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        if (ModelAnim_IsFinished((u8 *)sSide0BattleActor)) {
            BattleAnim_PlayActorCueRecord(sSide0BattleActor, 251);
            BattleAnim_PlayRecordAlignedFrame((u8 *)sSide1BattleActor, 251, 31);
            BattleCam_SetViewportRect(sMainCamController, 0, 0, 320, 240);
            BattleCam_SetViewportRect(sSubCamController, 320, 0, 0, 240);
            arg0->unk_7F6 = 2;
            BattleAnim_ClearActiveEffects();
            BattleAnim_SetMainCameraStageSet(sSide0BattleActor, 21);
            BattleAnim_SetSubCameraStageSet(sSide1BattleActor, 22);
        }
        break;
    case 2:
        sSubCamController->unk_9E = Math_StepToS32(sSubCamController->unk_9E, 320, 30, 30);
        sSubCamController->unk_9A = 320 - sSubCamController->unk_9E;
        sMainCamController->unk_9E = 320 - sSubCamController->unk_9E;
        if (sSubCamController->unk_9E == 30) {
            BattleAnim_QueueEventAnim(292, sSide1BattleActor);
            if (Port_BattleShiny(1, Pokemon_IsShinyDvs(*(u16 *)(sActiveSnapshotPtr + 36))) == 1) Audio_PlayBattleSfx(61, 0, 0); // PORT: LZ's shiny choice (hue_choice.c)
            else Audio_PlayBattleSfx(60, 0, 0);
        }
        if (sSubCamController->unk_9E == 320) {
            BattleAnim_ResetSubCameraStages();
            BattleAnim_ResetMainCameraStages();
            sSubCamController->unk_98 = 0;
            BattleCam_InitSideOriginPreset(sSubCamController->camera, sSide1BattleActor, sSubCamController->unk_98);
            BattleActor_HideAndPauseStatusVfx(sSide1BattleActor);
            BattleCam_ActivateSecondaryCamera();
            BattleActor_HideAndPauseStatusVfx(sSide0BattleActor);
            BattleActor_ShowModel(sSide1BattleActor);
            sSide1BattleActor->displayObject.materialAlpha = 0;
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 3;
            BattleSnapshot_SetDuration(0);
        } else {
            BattleCam_RefreshSplitViewports();
        }
        break;
    case 3:
        BattleSnapshot_SetDuration(800);
        arg0->unk_7E8 = 0;
        BattleAnim_UpdateIntroRevealCamera(sSide1BattleActor, sSubCamController, 40);
        arg0->unk_7F6 = 4;
        break;
    case 4:
        BattleAnim_UpdateIntroRevealCamera(sSide1BattleActor, sSubCamController, 40);
        if (arg0->unk_7E8 == 40) {
            BattleAnim_SetSubCameraStageSet(sSide1BattleActor, 26);
            sMainCamController->unk_98 = 0;
            BattleAnim_SetMainCameraStageSet(sSide1BattleActor, 26);
            BattleAnim_PlayActorCueRecord(sSide1BattleActor, 252);
            Audio_PlayCry(sSide1BattleActor->unk_658, 4);
            BattleAnim_SignalPrimaryEventFlag(sSide1BattleActor);
            BattleSnapshot_SetDuration(800);
            arg0->unk_7F6 = 5;
        }
        break;
    case 5:
        if (ModelAnim_IsFinished((u8 *)sSide1BattleActor)) {
            BattleAnim_ReleaseOwnerPersistentEffects((u8 *)sSide0BattleActor);
            BattleAnim_ReleaseOwnerPersistentEffects((u8 *)sSide1BattleActor);
            arg0->unk_7E8 = 0;
            BattleSnapshot_SetDuration(0);
            arg0->unk_7F6 = 6;
            BattleAnim_PlayActorCueRecord(sSide1BattleActor, 251);
        }
        break;
    }
}

extern void BattleCam_StepOrBlendSendOutTrack(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s16 arg5);
extern void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
void BattleAnim_UpdateIntroOrbitCamera(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2) { // PORT: typed controller (was void * at N64 offsets)
    arg1->unk_98 = 0;
    if (sSide0BattleActor->unk_7E8 == 1) {
        BattleCam_LoadOrbitPreset(arg1->camera, arg0, arg1, arg0->displayObject.unk_01E.y);
        arg1->unk_3C = 0;
    }
    if (arg2 == sSide0BattleActor->unk_7E8) {
        arg1->unk_44 = 0.0f;
    }
    if (sSide0BattleActor->unk_7E8 < arg2) {
        BattleCam_StepOrBlendSendOutTrack(arg1->camera, arg0, 50.0f, 30.0f, 0.0f, 0);
    } else {
        BattleCam_StepOrBlendSendOutTrack(arg1->camera, arg0, 80.0f, 30.0f, 0.5f, 0x1C71);
    }
}

#define C8_PREFIX(A) BattleAnim_ResetActorCallbacks(sSide1BattleActor); (A)->unk_7E8 = 0; (A)->unk_7F6 = 0; BattleSnapshot_SetDuration(0x320); BattleAnim_RequestResourceListById(0x112); BattleCam_EnableHorizontalSplit(); BattleAnim_ResetMainCameraStages(); BattleCam_InitSendOutTrack(sMainCamController->camera, sSide0BattleActor, sMainCamController->unk_98); BattleAnim_ResetSubCameraStages(); BattleCam_InitSendOutTrack(sSubCamController->camera, sSide1BattleActor, sSubCamController->unk_98);
#define C8_STORE(A) (A)->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop
void BattleAnim_InitIntroDualBallRow(ActivePokemon *arg0) {
    BattleAnim_ResetActorCallbacks(sSide1BattleActor);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleSnapshot_SetDuration(0x320);
    BattleAnim_RequestResourceListById(0x112);
    BattleCam_EnableHorizontalSplit();
    BattleAnim_ResetMainCameraStages();
    BattleCam_InitSendOutTrack(sMainCamController->camera, sSide0BattleActor, sMainCamController->unk_98);
    BattleAnim_ResetSubCameraStages();
    BattleCam_InitSendOutTrack(sSubCamController->camera, sSide1BattleActor, sSubCamController->unk_98);
    sSide0BattleActor->displayObject.unk_000.unk_01 &= 0xFFFE;
    sSide1BattleActor->displayObject.unk_000.unk_01 &= 0xFFFE;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

void BattleAnim_StartIntroDualBallThrow(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) != 0) {
        BattleAnim_QueueEventAnim(0x112, arg0);
        (arg0->unk_7E8) = 0;
        (arg0->unk_7F6) = 1;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void BattleAnim_UpdateIntroOrbitCamera(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2);
extern s32 Math_StepToS32(s32, s32, s32, s32);
extern void Audio_PlayBattleSfx(s32, s32, s32);
extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleCam_RestoreFullscreenViewport(void);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateIntroDualBallThrow(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        BattleAnim_UpdateIntroOrbitCamera(sSide0BattleActor, sMainCamController, 0x78);
        BattleAnim_UpdateIntroOrbitCamera(sSide1BattleActor, sSubCamController, 0x78);
        if (arg0->unk_7E8 >= 0x3C) {
            s32 value = Math_StepToS32(sMainCamController->unk_A0, 0xF0, 4, 4);
            sMainCamController->unk_A0 = value;
            sSubCamController->unk_9C = sMainCamController->unk_A0;
            sSubCamController->unk_A0 = 0xF0 - sMainCamController->unk_A0;
            if (sMainCamController->unk_A0 == 0xF0) { BattleCam_ActivatePrimaryCamera(); arg0->unk_7F6 = 2; } else BattleCam_RefreshSplitViewports();
        }
        if (arg0->unk_7E8 == 0) { Audio_PlayBattleSfx(4, 0, 0); Audio_PlayBattleSfx(4, 1, 0); }
        break;
    case 2:
        if (arg0->unk_7E8 == 0x6B) { s32 i = BattleActor_GetSideIndex(arg0); if (Port_BattleShiny(i, Pokemon_IsShinyDvs(*(u16 *)((u8 *)sActiveSnapshotPtr + (i << 4) + 0x14))) == 1) Audio_PlayBattleSfx(0x3D, 0, 0); else Audio_PlayBattleSfx(0x3C, 0, 0); } // PORT: LZ's shiny choice (hue_choice.c)
        BattleAnim_UpdateIntroOrbitCamera(sSide0BattleActor, sMainCamController, 0x78);
        BattleAnim_UpdateIntroOrbitCamera(sSide1BattleActor, sSubCamController, 0x78);
        if (arg0->unk_7E8 == 0xA0) { BattleCam_RestoreFullscreenViewport(); BattleSnapshot_SetDuration(0); arg0->unk_7F6 = 3; }
        break;
    }
}

extern void BattleAnim_ResetActorCallbacks(ActivePokemon *);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_InitTrack5SendOutRow(ActivePokemon *arg0) {
    BattleAnim_ResetActorCallbacks(sSide1BattleActor);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleSnapshot_SetDuration(0x320);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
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

void BattleAnim_LoadCameraTrackResource(u8);                     /* extern */

void BattleAnim_StartTrack5FirstMonReveal(ActivePokemon *arg0) {
    BattleAnim_PlayActorCueRecord(sSide0BattleActor, 0xFC);
    Audio_PlayCry(sSide0BattleActor->displayObject.modelId, 4);
    BattleAnim_PlayActorCueRecord(sSide1BattleActor, 0xFB);
    sSide0BattleActor->unk_7EA = 0;
    sSide1BattleActor->unk_7EA = 0;
    sSide0BattleActor->unk_7F6 = 1;
    sMainCamController->unk_98 = 0;
    BattleAnim_SetMainCameraStageSet(arg0, 0x1A);
    BattleAnim_ResetSubCameraStages();
    BattleAnim_LoadCameraTrackResource(4);
    BattleCam_InitSendOutTrack(M2C_FIELD(sSubCamController, u8 **, 0), sSide1BattleActor, (s32) sSubCamController->unk_98);
    BattleActor_ShowModel((u8 *) arg0);
    arg0->displayObject.materialAlpha = 0;
    BattleActor_SetSplitAnimType((u8 *) sSide1BattleActor);
    BattleActor_HideAndPauseStatusVfx((u8 *) sSide1BattleActor);
    BattleAnim_SignalPrimaryEventFlag(arg0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleCam_SetViewportRect(BattleCameraController *arg0, s16 a1, s16 a2, s16 a3, s16 a4);
extern s32 Math_StepToS32(s32, s32, s32, s32);
extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void Audio_PlayCry(s32, s32);
extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
extern void BattleAnim_ResetMainCameraStages(void);
extern void BattleAnim_ResetSubCameraStages(void);
extern void BattleAnim_PlayActorCueRecord(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0);
extern void BattleAnim_UpdateIntroOrbitCamera(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2);
extern void BattleActor_HideAndPauseStatusVfx();
// PORT: BattleActor_ShowModel is declared by the port (merge)
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateSideViewportTransition(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        if (ModelAnim_IsFinished((u8 *)sSide0BattleActor)) {
            BattleAnim_PlayActorCueRecord(sSide0BattleActor, 251);
            BattleAnim_PlayRecordAlignedFrame((u8 *)sSide1BattleActor, 251, 31);
            BattleCam_SetViewportRect(sMainCamController, 0, 0, 320, 240);
            BattleCam_SetViewportRect(sSubCamController, 320, 0, 0, 240);
            arg0->unk_7F6 = 2;
            BattleAnim_ClearActiveEffects();
        }
        break;
    case 2:
        sSubCamController->unk_9E = Math_StepToS32(sSubCamController->unk_9E, 320, 30, 30);
        sSubCamController->unk_9A = 320 - sSubCamController->unk_9E;
        sMainCamController->unk_9E = 320 - sSubCamController->unk_9E;
        if (sSubCamController->unk_9E == 320) {
            BattleAnim_ResetSubCameraStages();
            BattleAnim_ResetMainCameraStages();
            BattleActor_HideAndPauseStatusVfx(sSide1BattleActor);
            BattleCam_ActivateSecondaryCamera();
            BattleActor_HideAndPauseStatusVfx(sSide0BattleActor);
            BattleActor_HideAndPauseStatusVfx(sSide1BattleActor);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 3;
            BattleSnapshot_SetDuration(0);
            BattleAnim_UpdateIntroOrbitCamera((u8 *)sSide1BattleActor, sSubCamController, 120);
            BattleAnim_QueueEventAnim(299, sSide1BattleActor);
            Audio_PlayBattleSfx(4, 1, 0);
        } else {
            BattleCam_RefreshSplitViewports();
        }
        break;
    case 3:
        BattleSnapshot_SetDuration(180);
        BattleAnim_UpdateIntroOrbitCamera((u8 *)sSide1BattleActor, sSubCamController, 120);
        arg0->unk_7F6 = 4;
        break;
    case 4:
        if (arg0->unk_7E8 == 107) {
            if (Port_BattleShiny(BattleActor_GetSideIndex(sSide1BattleActor), Pokemon_IsShinyDvs(((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(sSide1BattleActor)][2])) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
                Audio_PlayBattleSfx(61, 0, 0);
            } else {
                Audio_PlayBattleSfx(60, 0, 0);
            }
        }
        BattleAnim_UpdateIntroOrbitCamera((u8 *)sSide1BattleActor, sSubCamController, 120);
        if (arg0->unk_7E8 == 160) {
            BattleActor_ShowModel(sSide1BattleActor);
            sSide1BattleActor->displayObject.materialAlpha = 0;
            BattleAnim_SetSubCameraStageSet(sSide1BattleActor, 26);
            BattleAnim_PlayActorCueRecord(sSide1BattleActor, 252);
            Audio_PlayCry(sSide1BattleActor->unk_658, 4);
            BattleAnim_SignalPrimaryEventFlag(sSide1BattleActor);
            BattleSnapshot_SetDuration(800);
            arg0->unk_7F6 = 5;
        }
        break;
    case 5:
        if (ModelAnim_IsFinished((u8 *)sSide1BattleActor)) {
            BattleAnim_ReleaseOwnerPersistentEffects((u8 *)sSide0BattleActor);
            BattleAnim_ReleaseOwnerPersistentEffects((u8 *)sSide1BattleActor);
            arg0->unk_7E8 = 0;
            BattleSnapshot_SetDuration(0);
            arg0->unk_7F6 = 6;
            BattleAnim_PlayActorCueRecord(sSide1BattleActor, 251);
        }
        break;
    }
}

extern void BattleAnim_ResetMainCameraStages();
extern void BattleAnim_ResetActorCallbacks(ActivePokemon *);
extern void BattleAnim_RequestResourceListById(s32);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_InitTrack5IntroBallRow(ActivePokemon *arg0) {
    BattleAnim_ResetActorCallbacks(sSide1BattleActor);
    BattleAnim_ResetSubCameraStages();
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleSnapshot_SetDuration(0x320);
    BattleAnim_RequestResourceListById(0x12A);
    BattleAnim_ResetMainCameraStages();
    BattleCam_InitSendOutTrack(sMainCamController->camera, sSide0BattleActor, sMainCamController->unk_98);
    sSide0BattleActor->displayObject.unk_000.unk_01 &= 0xFFFE;
    sSide1BattleActor->displayObject.unk_000.unk_01 &= 0xFFFE;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

void BattleAnim_WaitTrack5IntroBallLoad(ActivePokemon *arg0) {
    if (BattleAnim_TryCommitLoadedResources(arg0) != 0) {
        (arg0->unk_7E8) = 0;
        (arg0->unk_7F6) = 1;
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void Audio_PlayBattleSfx(s32, s32, s32);
extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleAnim_QueueEventAnim(s32, ActivePokemon *);
extern void BattleAnim_UpdateIntroOrbitCamera(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2);
extern void BattleSnapshot_SetDuration(s32);
extern u8 * sActiveSnapshotPtr;
void BattleAnim_UpdateTimedEffectSequence(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        BattleAnim_UpdateIntroOrbitCamera((void *)sSide0BattleActor, sMainCamController, 220);
        if (arg0->unk_7E8 == 100) {
            BattleAnim_QueueEventAnim(298, arg0);
            Audio_PlayBattleSfx(4, 0, 0);
            arg0->unk_7F6 = 2;
        }
        break;
    case 2:
        if (arg0->unk_7E8 == 207) {
            if (Port_BattleShiny(BattleActor_GetSideIndex(arg0), Pokemon_IsShinyDvs(((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][2])) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
                Audio_PlayBattleSfx(61, 0, 0);
            } else {
                Audio_PlayBattleSfx(60, 0, 0);
            }
        }
        BattleAnim_UpdateIntroOrbitCamera((void *)sSide0BattleActor, sMainCamController, 220);
        if (arg0->unk_7E8 == 260) {
            BattleSnapshot_SetDuration(0);
            arg0->unk_7F6 = 3;
        }
        break;
    }
}

void BattleAnim_Dispatch_204(ActivePokemon *arg0) {}

void BattleAnim_Dispatch_205(ActivePokemon *arg0) {}

extern void BattleAnim_ReleaseOwnerPersistentEffects(ActivePokemon *);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *BattleActor_GetOpponent(ActivePokemon *arg0);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_Dispatch_211(ActivePokemon *arg0) {
    u8 *result;
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    BattleSnapshot_SetDuration(0x154);
    BattleAnim_ResetOpponentToIdle(arg0);
    arg0->displayObject.unk_000.unk_01 |= 1;
    result = (u8 *)BattleActor_GetOpponent(arg0);
    result[1] = (u8)(result[1] & 0xFFFE);
    BattleAnim_ClearEffectsAndFadeSfx();
    BattleAnim_ResumeActorAnimation(arg0);
    BattleAnim_ReleaseOwnerPersistentEffects(arg0);
    arg0->unk_7EA = 0;
    BattleAnim_SetMainCameraStageSet(arg0, 0x18);
    Announcer_CommentOnBattleEnd();
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1);
extern void BattleSnapshot_SetDuration(s32);
void BattleAnim_UpdateVictoryCamera(ActivePokemon *arg0) {
    f32 position[3];
    f32 distance;
    s16 angleY;
    s16 angleX;

    switch (arg0->unk_7F6) {
    case 0:
        Camera_ComputeEyeFromAngles(&sMainBattleCamera.unk_60.at, (u8 *)position, sMainCamController->unk_40, sMainCamController->unk_3C, sMainCamController->unk_3E);
        Vec3f_CalculateDistanceAngles(&sMainBattleCamera.unk_60.eye, position, (f32 *)&distance, &angleY, &angleX);
        if ((distance <= 1.75f) && (arg0->unk_7E8 >= 6)) {
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 1;
            BattleAnim_SetMainCameraStageSet(arg0, 7);
        }
        break;
    case 1:
        if (arg0->unk_7E8 == 50) {
            arg0->unk_7F6 = 2;
            BattleSnapshot_SetDuration(0);
        }
        break;
    }
}

extern void Audio_PlayCry(s32, s32);
void BattleAnim_InitIdleRoarRow(ActivePokemon *arg0) {
    (arg0->unk_7E8) = 0;
    if (BattleAnim_ApplyStatusOrStatePose(arg0) == 0) {
        BattleAnim_PlayActorCueRecord(arg0, 0xFC);
        Audio_PlayCry((arg0->unk_658), 2);
    }
    BattleSnapshot_SetDuration(0x12C);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

void BattleAnim_UpdateIdleRoar(ActivePokemon *arg0) {
    BattleAnim_ApplyStatusOrStatePose(arg0);
    if ((arg0->displayObject.modelId) == 0xFC) {
        if ((arg0->unk_7E8) == 0x3C) {
            BattleSnapshot_SetDuration(0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
        }
    } else if ((ModelAnim_IsFinished(arg0) != 0) || ((arg0->unk_7E8) == 0x78)) {
        BattleSnapshot_SetDuration(0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
    }
}

extern void BattleAnim_SetActorAnimation(ActivePokemon *, s32);
void BattleAnim_InitDebugAnimPlaybackRow(ActivePokemon *arg0) {
    arg0->unk_7E8 = 0;
    BattleAnim_SetActorEventTrack(arg0, -1);
    BattleAnim_SetActorAnimation(arg0, *(s8 *)(sBattleSceneDebugState + 0x7C));
    BattleAnim_SetActorEventFrame(arg0, 0);
    BattleAnim_SetActorFrameWithVoice(arg0, 0);
arg0->callbacks[sActiveActorCallbackSlot] = sActorCallbackNoop;
}

extern void BattleAnim_PlayActorCueRecord(ActivePokemon *, s32);
extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1);
void BattleAnim_UpdateDebugAnimPlayback(ActivePokemon *arg0) {
    if (ModelAnim_IsFinished(arg0) != 0) {
        BattleAnim_PlayActorCueRecord(arg0, 0xFB);
        BattleAnim_ClearActorTransformState((u8 *)arg0);
        BattleAnim_SetActorCallbackSet(arg0, 0);
        arg0->unk_7E8 = 0;
    }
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

s32 BattleSetup_GetModeCode();                                /* extern */
s32 BattleSetup_GetBattleIndex();                                /* extern */
void BattleAnim_LoadCameraTrackResource(u8);                         /* extern */

void BattleAnim_SelectIntroCameraTrack(void) {
    s32 temp_v1;

    temp_v1 = BattleSetup_GetModeCode() & 0xFF00;
    switch (temp_v1) {                              /* irregular */
    case 0x300:
        if ((sBattleArenaId >= 9) && (sBattleArenaId < 0xD)) {
            BattleAnim_LoadCameraTrackResource(5);
            return;
        }
        if (BattleSetup_GetBattleIndex() == 0) {
            BattleAnim_LoadCameraTrackResource(5);
            return;
        }
        BattleAnim_LoadCameraTrackResource((Math_NextLcg() % 5U) & 0xFF);
        return;
    case 0x0:
        BattleAnim_LoadCameraTrackResource((Math_NextLcg() % 5U) & 0xFF);
        return;
    case 0x400:
        BattleAnim_LoadCameraTrackResource((Math_NextLcg() % 5U) & 0xFF);
        return;
    case 0x200:
        if ((sBattleArenaId >= 0x17) && (sBattleArenaId < 0x1D)) {
            BattleAnim_LoadCameraTrackResource((Math_NextLcg() % 5U) & 0xFF);
            return;
        }
        BattleAnim_LoadCameraTrackResource(5);
        return;
    case 0x600:
        BattleAnim_LoadCameraTrackResource(5);
        return;
    default:
        BattleAnim_LoadCameraTrackResource((Math_NextLcg() % 5U) & 0xFF);
        return;
    }
}

// PORT: SceneLoader_WaitModelLoad is declared in port_types.h
extern void SceneLoader_InitResourceListRequest(SceneBackgroundRequest *, void *);
extern s32 Pokemon_IsShinyDvs(s32);
extern void BattleAnim_ResetActorCallbacks(ActivePokemon *arg0);
extern void BattleActor_ResetStagePosition(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern u8 * sActiveSnapshotPtr;
void BattleAnim_InitializeActorFromSide(ActivePokemon *arg0) {
    u16 *requested_species;
    s32 variant;
    u8 side;
    arg0->unk_5BC.word = 0;
    requested_species = (u16 *)&arg0->unk_65C;
    arg0->unk_65C = arg0->unk_658 = ((s16 (*)[8])sActiveSnapshotPtr)[BattleActor_GetSideIndex(arg0)][6];
    side = BattleActor_GetSideIndex(arg0);
    variant = Port_BattleShiny(BattleActor_GetSideIndex(arg0), Pokemon_IsShinyDvs(((u16 (*)[8])(sActiveSnapshotPtr + 16))[BattleActor_GetSideIndex(arg0)][2])); // PORT: LZ's shiny choice (hue_choice.c)
    BattleAnim_RequestSpeciesModelLoad(arg0->unk_5C0, *requested_species, *(Func80041FA0State *)(((u8 (*)[16])(sActiveSnapshotPtr + 16))[side] + 8), variant);
    SceneLoader_WaitModelLoad(arg0->unk_5C0);
    BattleAnim_LoadInitialCueTable(arg0);
    BattleAnim_LoadSpeciesTableRecords(arg0);
    BattleAnim_AttachActorModel(arg0, &arg0->displayObject, 0);
    if (arg0 == sSide0BattleActor) *(s16 *)(sBattleSceneDebugState + 116) = arg0->unk_658;
    *(s16 *)(sBattleSceneDebugState + 118) = arg0->unk_658;
    BattleAnim_CopySpeciesMetrics(arg0);
    func_841242C0();
    if (arg0->unk_658 == 50 || arg0->unk_658 == 51) arg0->displayObject.unk_000.unk_02 &= ~0x40;
    if (arg0 == sSide0BattleActor) BattleAnim_ResetActorCallbacks(arg0);
    SceneLoader_InitResourceListRequest(&sMoveResourceRequest, sMoveVfxLoadContext);
    BattleActor_ResetStagePosition(arg0);
    BattleAnim_ResetActorCallbacks(arg0);
    BattleAnim_InitActorAfterimages(arg0);
    arg0->unk_7EA = 0;
    arg0->unk_61F = 255;
    arg0->unk_7EC &= ~1;
    if (arg0 == sSide0BattleActor) sBattleSceneDebugState[52] = 1;
    else sBattleSceneDebugState[65] = 1;
}

void BattleAnim_InitializeBattleActors(void) {
    extern u8 sBattleDebugPaused;
    extern u8 sBattleDebugStepFrame;
    extern u8 sIdleWeatherSpawned;
    extern void BattleAnim_InitializeActorFromSide(ActivePokemon *);
    extern void BattleAnim_SelectIntroCameraTrack(void);

    ((ActivePokemon *)*(u8 **)&sSide0BattleActor)->unk_7EC = 0;
    ((ActivePokemon *)*(u8 **)&sSide1BattleActor)->unk_7EC = 0;
    ((ActivePokemon *)*(u8 **)&sSide0BattleActor)->unk_7F4 = 0;
    ((ActivePokemon *)*(u8 **)&sSide1BattleActor)->unk_7F4 = 0;
    BattleAnim_InitializeActorFromSide(*(u8 **)&sSide0BattleActor);
    BattleAnim_InitializeActorFromSide(*(u8 **)&sSide1BattleActor);
    sBattleDebugPaused = 0;
    sBattleDebugStepFrame = 0;
    sIdleWeatherSpawned = 0;
    BattleAnim_SelectIntroCameraTrack();
}

void BattleAnim_StepActorCallbacks(ActivePokemon *arg0) {
    BattleAnim_RunObjectCallbacks(arg0);
}

/* mkdraft:BattleAnim_UpdateActorsNormal begin */
extern void BattleAnim_StepActorCallbacks();

void BattleAnim_UpdateActorsNormal(void) {
    sSide0BattleActor->unk_7EC &= ~1;
    sSide1BattleActor->unk_7EC &= ~1;
    BattleDispatch_ProcessSnapshotCommand();
    BattleAnim_StepActorCallbacks((u8 *)sSide0BattleActor);
    BattleAnim_StepActorCallbacks((u8 *)sSide1BattleActor);
    func_841120A4((u8 *)sSide0BattleActor);
    func_841120A4((u8 *)sSide1BattleActor);
    BattleSnapshot_TickDuration();
    BattleAnim_ClearFinishedEventTrack((u8 *)sSide0BattleActor);
    BattleAnim_ClearFinishedEventTrack((u8 *)sSide1BattleActor);
}
/* mkdraft:BattleAnim_UpdateActorsNormal end */

extern u8 sBattleDebugPaused;
extern u8 sBattleDebugStepFrame;
extern void BattleAnim_StepActorCallbacks(ActivePokemon *arg0);
void BattleAnim_UpdateBothSideCallbacks(void) {
    sSide0BattleActor->unk_7EC |= 1;
    sSide1BattleActor->unk_7EC |= 1;
    if (sBattleDebugPaused == 0) {
        BattleDebug_DispatchActorMode();
        BattleDispatch_ProcessSnapshotCommand();
        BattleAnim_StepActorCallbacks((u8 *)sSide0BattleActor);
        BattleAnim_StepActorCallbacks((u8 *)sSide1BattleActor);
        BattleSnapshot_TickDuration();
    } else {
        BattleDebug_DispatchActorMode();
        BattleDispatch_ProcessSnapshotCommand();
        if (sBattleDebugStepFrame != 0) BattleAnim_StepActorCallbacks((u8 *)sSide0BattleActor);
        if (sBattleDebugStepFrame != 0) BattleAnim_StepActorCallbacks((u8 *)sSide1BattleActor);
        func_841120A4((u8 *)sSide0BattleActor);
        func_841120A4((u8 *)sSide1BattleActor);
        if (sBattleDebugStepFrame != 0) BattleSnapshot_TickDuration();
    }
    BattleAnim_ClearFinishedEventTrack((u8 *)sSide0BattleActor);
    BattleAnim_ClearFinishedEventTrack((u8 *)sSide1BattleActor);
}

s32 BattleAnim_DispatchLifecycle(s32 arg0) {
    /* Case bodies are emitted in *source* order, not case-value order --
     * recovered from jtbl_841893D4's actual call targets: retail's switch
     * declares case 30 before case 3 and case 5. */
    switch (arg0) {
    case 0: BattleAnim_AllocateSideObjects(); break;
    case 1:
    case 2: BattleAnim_UpdateActorsNormal(); break;
    case 30: BattleAnim_UpdateBothSideCallbacks(); break;
    case 3: BattleAnim_InitializeBattleActors(); break;
    case 5: BattleAnim_DispatchDebugDraw(); break;
    }
    return 0;
}
