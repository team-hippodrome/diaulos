#include "global.h"
#include "fragment79.h"
#include "23DA0.h"
#include "36300.h"


ActivePokemon *BattleDispatch_GetActorBySide(s32 arg0) {
    if (arg0 == 0) {
        return sSide0BattleActor;
    }
    return sSide1BattleActor; // PORT: a pointer (the decomp's (s32) cast truncates it on the host)
}

s32 BattleDispatch_GetSideByActor(ActivePokemon *arg0) { if (arg0 == sSide0BattleActor) return 0; return 1; }

extern u8 *sActiveSnapshotPtr; extern void BattleSnapshot_SetDuration(u16);
s32 BattleDispatch_IsSideFlying(s32 arg0) { if (((*(u16 *)((u8 *)sActiveSnapshotPtr + (arg0 << 4) + 0x12)) & 0x2) != 0) { BattleSnapshot_SetDuration(0); return 1; } return 0; }

extern u8 *sActiveSnapshotPtr; extern void BattleSnapshot_SetDuration(u16);
s32 BattleDispatch_IsSideUnderground(s32 arg0) { if (((*(u16 *)((u8 *)sActiveSnapshotPtr + (arg0 << 4) + 0x12)) & 0x4) != 0) { BattleSnapshot_SetDuration(0); return 1; } return 0; }

s32 BattleDispatch_IsSideFrozen(s32 arg0) {
    if (*(u16 *)((u8 *)sActiveSnapshotPtr + (arg0 << 4) + 0x10) == 0x20) {
        BattleSnapshot_SetDuration(0);
        return 1;
    }
    return 0;
}

s32 BattleDispatch_IsSideSleeping(s32 arg0) {
    if (*(u16 *)((u8 *)sActiveSnapshotPtr + (arg0 << 4) + 0x10) == 7) {
        BattleSnapshot_SetDuration(0);
        return 1;
    }
    return 0;
}

extern u8 *sActiveSnapshotPtr; extern void BattleSnapshot_SetDuration(u16);
s32 BattleDispatch_IsSideFainted(s32 arg0) { if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (arg0 << 4) + 0xE)) == 0) { BattleSnapshot_SetDuration(0); return 1; } return 0; }

extern void BattleCam_RestoreFullscreenViewport(void);
extern void Audio_FadeOutPlayer1Slow(void);
// PORT: BattleDispatch_GetActorBySide is declared by the port (merge)
extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c
void BattleDispatch_StartIdleCameraShot(s32 arg0, s32 arg1) {
    BattleCam_RestoreFullscreenViewport();
    Audio_FadeOutPlayer1Slow();
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x1F);
}

// PORT: Math_NextLcg is declared by the port (merge)
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c
// PORT: BattleDispatch_GetActorBySide is declared by the port (merge)
extern void BattleSnapshot_SetDuration(u16 arg0);
void BattleDispatch_StartArenaOverview(s32 arg0, s32 arg1) { // PORT: side and value (were void *)
    u32 v0;

    BattleSnapshot_SetDuration(0x64);
    BattleAnim_SetActorCallbackSet(sSide0BattleActor, 0);
    BattleAnim_SetActorCallbackSet(sSide1BattleActor, 0);
    v0 = Math_NextLcg();
    (sMainCamController->unk_98) = sArenaOverviewPresetPool[v0 % 5];
    BattleAnim_SetMainCameraStageSet(BattleDispatch_GetActorBySide(arg0), 0xA);
}

extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
void BattleDispatch_StartTurnFocus(s32 arg0, s32 arg1) {
    BattleSnapshot_SetDuration(0x12C);
    BattleAnim_SetActorCallbackSet(sSide0BattleActor, 0x1B);
    BattleAnim_SetActorCallbackSet(sSide1BattleActor, 0x1B);
    BattleAnim_SignalPrimaryEventFlag(BattleDispatch_GetActorBySide(arg0));
    sMainCamController->unk_98 = 0;
    BattleAnim_SetMainCameraStageSet(BattleDispatch_GetActorBySide(arg0), 0x12);
}

extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1); void BattleDispatch_StartBeatUpMove(s32 arg0, s32 arg1) { BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x16); } // PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c

extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1); void BattleDispatch_StartStandardMove(s32 arg0, s32 arg1) { BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 2); } // PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c

extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1); void BattleDispatch_StartChargeMove(s32 arg0, s32 arg1) { BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 8); } // PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c

extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1); void BattleDispatch_StartFlyAscent(s32 arg0, s32 arg1) { BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 6); } // PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c

extern void BattleAnim_SetActorCallbackSet(ActivePokemon *arg0, s32 arg1); void BattleDispatch_StartDigBurrow(s32 arg0, s32 arg1) { BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 7); } // PORT: as defined in game/src/fragments/battle_engine/fragment79_380A00.c

void BattleDispatch_StartDigEmerge(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0xF);
}
void func_8411FB2C_padding(void) {}

void BattleDispatch_StartConfusionHit(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x10);
}

void BattleDispatch_StartStatusFocus(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x11);
}

void BattleDispatch_StartHitReaction(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 4);
}

void BattleDispatch_StartFaintSequence(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 5);
}

void BattleDispatch_StartWakeUpSequence(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x13);
}

void BattleDispatch_StartModelRestore(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x17);
}

void BattleDispatch_StartModelReload(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 3);
}

void BattleDispatch_StartDualSendOut(s32 arg0, s32 arg1) {
    if (sSendOutCamTrackId == 5) {
        BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(0), 0x22);
    } else {
        BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(0), 0x18);
    }
}

void BattleDispatch_StartSwitchIn(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0xC);
}

void BattleDispatch_StartForcedSwitchIn(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x19);
}

void BattleDispatch_StartRecallSwitchOut(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x12);
}

void BattleDispatch_StartConfusionAnim(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x14);
}

void BattleDispatch_StartResidualEffect(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 9);
}

void BattleDispatch_StartSubstituteMove(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0xB);
}

void BattleDispatch_StartTransformMove(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0xD);
}

void BattleDispatch_StartSubstituteBreak(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x15);
}

void BattleDispatch_StartWeatherOrParalysis(s32 arg0, s32 arg1) {
    BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(arg0), 0x1C);
}

s32 BattleSnapshot_ConsumeTrigger(void) {
    if ((*(u8 *)((u8 *)(sActiveSnapshotPtr) + (2))) == 0) {
        return 1;
    }
    (*(u8 *)((u8 *)(sActiveSnapshotPtr) + (2))) = 0U;
    return 0;
}

void BattleSnapshot_SetCommand(u8 arg0, u16 arg1, u8 arg2) {
    sActiveSnapshotPtr[0] = arg0;
    *(u16 *)(sActiveSnapshotPtr + 4) = arg1;
    sActiveSnapshotPtr[2] = 1;
    sActiveSnapshotPtr[8] = arg2;
}

void BattleSnapshot_SetDuration(u16 arg0) {
    *(u16 *)(sActiveSnapshotPtr + 6) = arg0;
}

void BattleSnapshot_TickDuration(void) {
    if (*(u16 *)(sActiveSnapshotPtr + 6) != 0) {
        *(u16 *)(sActiveSnapshotPtr + 6) -= 1;
    }
}

// Record that sActiveSnapshotPtr points to. unk_00 selects one of the 16-byte unk_10 entries;
// BattleDispatch_IsSideFlying tests bit 0x2 of unk_10[arg0].unk_02, the halfword tested here for 0x10/0x20/0x40.
typedef struct unk_D_84193DD0 {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 unk_01[3];
    /* 0x04 */ u16 unk_04;
    /* 0x06 */ u16 unk_06;
    /* 0x08 */ u8 unk_08;
    /* 0x09 */ u8 unk_09[7];
    /* 0x10 */ unk_D_84193DD0_entry unk_10[1];
} unk_D_84193DD0;
extern void BattleCam_SetShakeAmplitude(f32 arg0);
extern void BattleAnim_StopWeatherEffect(s32);
extern u8 sIdleWeatherSpawned;
void BattleDispatch_ProcessSnapshotCommand(void) {
    s32 flags;
    s32 cmd;

    if (BattleSnapshot_ConsumeTrigger() != 0) {
        return;
    }
    BattleCam_SetShakeAmplitude(0.0f);
    BattleSnapshot_SetDuration(100);
    switch (((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04) {
    case 92:
    case 93:
    case 94:
    case 95:
    case 96:
    case 97:
    case 98:
    case 99:
    case 100:
    case 104:
    case 105:
        BattleAnim_SyncBothSubstituteModels();
        BattleDispatch_StartIdleCameraShot(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 90:
        sIdleWeatherSpawned = 0;
        BattleAnim_SyncBothSubstituteModels();
        BattleDispatch_StartArenaOverview(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 91:
        flags = ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_10[((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00].unk_02;
        if (flags & 0x10) {
            BattleAnim_StopWeatherEffect(1);
        } else if (flags & 0x20) {
            BattleAnim_StopWeatherEffect(0);
        } else if (flags & 0x40) {
            BattleAnim_StopWeatherEffect(2);
        }
        BattleAnim_SyncBothSubstituteModels();
        BattleDispatch_StartTurnFocus(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 0:
        cmd = ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_08;
        if (cmd == 91) {
            BattleDispatch_StartDigEmerge(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        } else if (cmd == 164) {
            BattleDispatch_StartSubstituteMove(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        } else if (cmd == 144) {
            BattleDispatch_StartTransformMove(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        } else if (cmd == 251) {
            BattleDispatch_StartBeatUpMove(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        } else if (cmd > 0 && cmd < 251) {
            BattleDispatch_StartStandardMove(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        }
        break;
    case 26:
        BattleDispatch_StartFlyAscent(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 27:
        BattleDispatch_StartDigBurrow(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 22:
    case 23:
    case 24:
    case 25:
        BattleDispatch_StartChargeMove(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 1:
        BattleDispatch_StartConfusionHit(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 6:
    case 60:
    case 61:
    case 62:
    case 63:
    case 64:
    case 65:
    case 66:
    case 67:
    case 68:
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
    case 74:
    case 76:
    case 77:
    case 78:
    case 79:
    case 80:
    case 81:
    case 82:
    case 83:
    case 84:
    case 85:
    case 86:
    case 87:
    case 88:
    case 89:
        BattleDispatch_StartResidualEffect(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 44:
        BattleDispatch_StartStatusFocus(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 59:
    case 75:
        BattleDispatch_StartHitReaction(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 55:
        BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00), 32);
        break;
    case 28:
        BattleDispatch_StartFaintSequence(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 29:
        BattleDispatch_StartWakeUpSequence(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 38:
        BattleDispatch_StartConfusionAnim(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 34:
        BattleDispatch_StartDualSendOut(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 45:
    case 46:
    case 47:
        BattleDispatch_StartForcedSwitchIn(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 33:
    case 35:
    case 36:
        BattleDispatch_StartSwitchIn(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 41:
    case 42:
    case 43:
    case 56:
    case 57:
    case 58:
        sIdleWeatherSpawned = 0;
        BattleAnim_ClearActiveEffects();
        BattleDispatch_StartSwitchIn(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 30:
    case 31:
    case 32:
        BattleDispatch_StartRecallSwitchOut(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
        BattleAnim_SyncBothSubstituteModels();
    case 54:
        BattleDispatch_StartWeatherOrParalysis(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 39:
        BattleDispatch_StartSubstituteBreak(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 37:
        BattleDispatch_StartModelReload(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 40:
        BattleDispatch_StartModelRestore(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00, ((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_04);
        break;
    case 101:
        if (sSendOutCamTrackId == 5) {
            BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(0), 33);
        } else {
            BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(0), 26);
        }
        break;
    case 102:
        BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(0), 29);
        break;
    case 103:
        BattleAnim_SetActorCallbackSet(BattleDispatch_GetActorBySide(((unk_D_84193DD0 *)sActiveSnapshotPtr)->unk_00), 30);
        break;
    }
}
