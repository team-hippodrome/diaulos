#include "replay_steer.h" // PORT: Showdown replays in Mobile Stadium (src/port/replay_steer.c)
#include "enhancements/battle_cards.h" // PORT: summary cards, speed estimates, trainer memory
#include "enhancements/cheats_battle.h" // PORT: the launcher's battle cheats
#include "global.h"
#include "fragment79.h"
#include "6AA80.h" // PORT: unk_D_8009DF70_1C, the battle block sBattleContext points to
#include "enhancements/enhancements.h" // PORT: Earl's battle remarks (glc_extra_trainers.c)
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)
#include "rules/port_rules.h" // PORT: the battle rules (src/port/rules)
#include "color_adjustment.h"

// PORT: Earl's remarks after a hit (glc_extra_trainers.c): his EXPLOSION into a ROCK / GHOST / STEEL type, or a move
// his Pokémon is immune to. Goes into the record of the hit's message, as the game's own reactions do.
static void PortGlcExtra_AfterHit(s32 immune) {
    s32 attackerSpeaks = 0;
    s32 entry = Port_GlcExtra_HitComment(((u8 *)sBattleTeams[sBattleAttackerSide])[0x49B], ((u8 *)sBattleTeams[sBattleDefenderSide])[0x49B],
                                         sBattleCurrentMoveId, sBattleActiveMons[sBattleDefenderSide][1], sBattleActiveMons[sBattleDefenderSide][2], immune,
                                         &attackerSpeaks);
    if (entry >= 0) {
        BattleSnapshot_SetCurrentDialogue(attackerSpeaks ? sBattleAttackerSide : sBattleDefenderSide, -1, 60, entry);
    }
}
#include "moves.h" // PORT: WING_ATTACK/HORN_ATTACK for BattleMove_AnnounceUse

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
char* HAL_Memset(char*, s32, u32);
s32 Item_BoostsType(u8, u8);
u8 Pokemon_GetType1(u8);
u8 Pokemon_GetType2(u8);
s32 func_80064474(u8, u16);


/* Existing retail debug literal immediately preceding this TU's early tables. */
const char D_8418AD80[] = "SendFightThread\n";


extern StatStageMultiplier sAccuracyStageMultipliers[];
// Apply accuracy and inverse evasion stages, flooring each result at one.
// The u16 working value preserves the retail product and quotient truncations.
void Battle_ApplyAccuracyEvasionStages(u8 *accuracy, u8 accuracy_stage, u8 evasion_stage) {
    u16 scaled_accuracy;

    scaled_accuracy = *accuracy;
    u16 before = *accuracy; // PORT
    scaled_accuracy *= sAccuracyStageMultipliers[(u8)(accuracy_stage - 1)].numerator;
    scaled_accuracy /= sAccuracyStageMultipliers[(u8)(accuracy_stage - 1)].denominator;
    scaled_accuracy = PortRule_AccuracyAt(scaled_accuracy, before, accuracy_stage - 1); // PORT: rule: accuracy and evasion
    if (scaled_accuracy == 0) {
        scaled_accuracy = 1;
    }
    before = scaled_accuracy; // PORT
    scaled_accuracy *= sAccuracyStageMultipliers[(u8)(13 - evasion_stage)].numerator;
    scaled_accuracy /= sAccuracyStageMultipliers[(u8)(13 - evasion_stage)].denominator;
    scaled_accuracy = PortRule_AccuracyAt(scaled_accuracy, before, 13 - evasion_stage); // PORT: rule: accuracy and evasion
    if (scaled_accuracy == 0) {
        scaled_accuracy = 1;
    }
    if (scaled_accuracy >= 256) {
        scaled_accuracy = 255;
    }
    *accuracy = scaled_accuracy;
}

/* mkdraft:BattleDamage_ComputeFlailReversalPower begin */

u8 BattleDamage_ComputeFlailReversalPower(u16 numerator, u16 denominator) {
    s32 scaled = (numerator * 48) / denominator;
    s32 index = 0;
    do {
        if (sFlailReversalPowerTable[index * 2] >= scaled) {
            break;
        }
        index++;
    } while (sPresentOutcomeTable != &sFlailReversalPowerTable[index * 2]);
    return sFlailReversalPowerTable[index * 2 + 1];
}
/* mkdraft:BattleDamage_ComputeFlailReversalPower end */

extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
void BattleSnapshot_BuildUserActionFailHeader(u8 arg0) {
    if (sBattleActivePartyMons[arg0][0x24] & 7) {
        BattleSnapshot_BuildCurrentHeader(arg0, 4);
    } else if (sBattleActivePartyMons[arg0][0x24] & 0x20) {
        BattleSnapshot_BuildCurrentHeader(arg0, 2);
    } else {
        BattleSnapshot_BuildCurrentHeader(arg0, 3);
    }
}

extern void BattleSnapshot_SetCurrentSideFlags(u8, u8);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1) {
    BattleSnapshot_SetCurrentMoveId(arg1);
    if (sBattleActivePartyMons[arg0][0x24] & 7) {
        BattleSnapshot_BuildCurrentHeader(arg0, 0xB);
    } else if (sBattleActivePartyMons[arg0][0x24] & 0x20) {
        BattleSnapshot_BuildCurrentHeader(arg0, 0xD);
    } else {
        BattleSnapshot_BuildCurrentHeader(arg0, 0xA);
    }
    if (sBattleSubstituteHitState != 0) {
        BattleSnapshot_SetCurrentSideFlags(arg0, 1);
    }
}

extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_SetCurrentSideFlags(u8 arg0, u8 arg1);
void BattleSnapshot_BuildTargetMissHeader(u8 arg0, u8 arg1) {
    BattleSnapshot_SetCurrentMoveId(arg1);
    BattleSnapshot_SetCurrentHitResult(1);
    BattleSnapshot_SetBookmarkedHitResult(0, 1);
    if (sBattleActivePartyMons[arg0][0x24] & 7) {
        BattleSnapshot_BuildCurrentHeader(arg0, 0x13);
    } else if (sBattleActivePartyMons[arg0][0x24] & 0x20) {
        BattleSnapshot_BuildCurrentHeader(arg0, 0x12);
    } else {
        BattleSnapshot_BuildCurrentHeader(arg0, 0x11);
    }
    if (sBattleSubstituteHitState != 0) {
        BattleSnapshot_SetCurrentSideFlags(arg0, 1);
    }
}

extern void BattleSnapshot_SetCurrentMoveId(u8);
void BattleSnapshot_BuildDestinyBondKoHeader(u8 arg0) {
    BattleSnapshot_SetCurrentMoveId(0xC2);
    BattleSnapshot_BuildCurrentHeader(arg0, 0x55);
}

extern u8 sBattleDisplayCritResult;
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleDialogue_ArmEvent(u8, u8);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8, s16, u16, u8, u8);
// PORT: func_8004C54C is declared in port_types.h
void BattleSnapshot_AppendCritOrOhkoMessage(u8 arg0) {
    u8 other = 1 - arg0;

    switch (sBattleDisplayCritResult) {
    case 1:
        BattleSnapshot_SetCurrentTextMeta(arg0, -1);
        BattleSnapshot_AppendCurrentText(41);
        BattleDialogue_ArmEvent(arg0, 4);
        BattleDialogue_ArmEvent(other, 3);
        if (BattleSnapshot_TryQueueCurrentDialogue(other, -1, 60, 3, 0) == 0) {
            func_8004C54C(26, (sBattleActivePartyMons[arg0] + 0x34));
            func_8004C54C(28, (sBattleActivePartyMons[other] + 0x34));
            BattleSnapshot_TryQueueCurrentDialogue(arg0, -1, 60, 4, 0);
            func_8004C54C(26, (sBattleActivePartyMons[other] + 0x34));
            func_8004C54C(28, (sBattleActivePartyMons[arg0] + 0x34));
        }
        break;
    case 2:
        BattleSnapshot_SetCurrentTextMeta(arg0, -1);
        BattleSnapshot_AppendCurrentText(62);
        break;
    }
}

extern u8 sBattleDisplayCritResult, sBattleDisplayEffectiveness;
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AppendCurrentText(u16);
void BattleSnapshot_AppendEffectivenessMessage(u8 arg0) {
    if (sBattleDisplayCritResult != 2) {
        if (sBattleDisplayEffectiveness >= 0xB) {
            BattleSnapshot_SetCurrentTextMeta(arg0, -1);
            BattleSnapshot_AppendCurrentText(0x25);
        } else if (sBattleDisplayEffectiveness < 0xA) {
            BattleSnapshot_SetCurrentTextMeta(arg0, -1);
            BattleSnapshot_AppendCurrentText(0x44);
            PortGlcExtra_AfterHit(0); // PORT: Earl
        }
    }
}

extern s32 *Item_GetName(u8);
// PORT: func_8004C54C is declared in port_types.h
void BattleSnapshot_AppendEndureOrBandMessage(u8 arg0) {
    switch (sBattleSurvivalTrigger) {
    case 1:
        BattleSnapshot_SetCurrentTextMeta(arg0, -1);
        BattleSnapshot_AppendCurrentText(0x62);
        break;
    case 2:
        BattleSnapshot_SetCurrentTextMeta(arg0, -1);
        func_8004C54C(0x2A, Item_GetName(sBattleDefenderHeldItem));
        BattleSnapshot_AppendCurrentText(0x86);
        break;
    }
}

void BattleSnapshot_AppendSubstituteHitMessage(u8 arg0) {
    if (sBattleSubstituteHitState == 0) return;
    BattleSnapshot_SetCurrentTextMeta(arg0, -1);
    BattleSnapshot_AppendCurrentText(0x7D);
}

extern void BattleSnapshot_BookmarkWriteSlot(u8);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void BattleSnapshot_QueueSubstituteBreak(u8 arg0) {
    if (sBattleSubstituteHitState == 2) {
        BattleSnapshot_SetCurrentTextMeta(arg0, -1);
        BattleSnapshot_AppendCurrentText(0x7B);
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        BattleSnapshot_BuildCurrentHeader(arg0, 0x27);
        BattleSnapshot_BookmarkWriteSlot(3);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern u8 Move_GetEffect(u8);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern u8 sBattleDisplayEffectiveness;
void BattleSnapshot_UpdateCurrentHitResult(void) {
    if (sBattleDisplayCritResult == 1 || sBattleDisplayCritResult == 2) { BattleSnapshot_SetCurrentHitResult(4); BattleSnapshot_SetBookmarkedHitResult(0, 4); }
    else if (sBattleDisplayEffectiveness >= 0xB) { BattleSnapshot_SetCurrentHitResult(3); BattleSnapshot_SetBookmarkedHitResult(0, 3); }
    else if (sBattleDisplayEffectiveness < 0xA) { BattleSnapshot_SetCurrentHitResult(2); BattleSnapshot_SetBookmarkedHitResult(0, 2); }
    else { BattleSnapshot_SetCurrentHitResult(0); BattleSnapshot_SetBookmarkedHitResult(0, 0); }
    if (sBattleCurrentMoveId == 0x14 || sBattleCurrentMoveId == 0x23 || sBattleCurrentMoveId == 0x84) { BattleSnapshot_SetCurrentHitResult(5); BattleSnapshot_SetBookmarkedHitResult(0, 5); }
    if (Move_GetEffect(sBattleCurrentMoveId) == 0x75) { BattleSnapshot_SetCurrentHitResult(5); BattleSnapshot_SetBookmarkedHitResult(0, 5); }
}

void BattleSnapshot_BuildTurnStartHeader(u8 arg0) {
    if (sBattleActivePartyMons[arg0][0x24] & 7) {
        BattleSnapshot_BuildCurrentHeader(arg0, 8);
    } else if (sBattleActivePartyMons[arg0][0x24] & 0x20) {
        BattleSnapshot_BuildCurrentHeader(arg0, 9);
    } else {
        BattleSnapshot_BuildCurrentHeader(arg0, 7);
    }
}

extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
void BattleSnapshot_BuildSwitchOutHeader(u8 arg0) {
    u8 *ptr = sBattleActivePartyMons[arg0];
    if (*(u16 *)(ptr + 0x26) == 0) {
        BattleSnapshot_BuildCurrentHeader(arg0, 0x37);
    } else if (ptr[0x24] & 7) {
        BattleSnapshot_BuildCurrentHeader(arg0, 0x1F);
    } else if (ptr[0x24] & 0x20) {
        BattleSnapshot_BuildCurrentHeader(arg0, 0x20);
    } else {
        BattleSnapshot_BuildCurrentHeader(arg0, 0x1E);
    }
    BattleSnapshot_SetCurrentSideChange(arg0, -1, 0, 5);
}

extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
void BattleSnapshot_BuildSwitchInHeader(u8 arg0, s32 arg1, s32 arg2) {
    if (arg1 != 0) {
        if (sBattleActivePartyMons[arg0][0x24] & 7) {
            BattleSnapshot_BuildCurrentHeader(arg0, 0x2A);
        } else if (sBattleActivePartyMons[arg0][0x24] & 0x20) {
            BattleSnapshot_BuildCurrentHeader(arg0, 0x2B);
        } else {
            BattleSnapshot_BuildCurrentHeader(arg0, 0x29);
        }
    } else if (arg2 != 0) {
        if (sBattleActivePartyMons[arg0][0x24] & 7) {
            BattleSnapshot_BuildCurrentHeader(arg0, 0x39);
        } else if (sBattleActivePartyMons[arg0][0x24] & 0x20) {
            BattleSnapshot_BuildCurrentHeader(arg0, 0x3A);
        } else {
            BattleSnapshot_BuildCurrentHeader(arg0, 0x38);
        }
    } else {
        if (sBattleActivePartyMons[arg0][0x24] & 7) {
            BattleSnapshot_BuildCurrentHeader(arg0, 0x23);
        } else if (sBattleActivePartyMons[arg0][0x24] & 0x20) {
            BattleSnapshot_BuildCurrentHeader(arg0, 0x24);
        } else {
            BattleSnapshot_BuildCurrentHeader(arg0, 0x21);
        }
    }
}

extern void BattleSnapshot_SetCurrentHitResult(s32); extern void BattleSnapshot_OrCurrentAnimFlags(u8);
extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern u8 sBattleAttackerSide;
void BattleSnapshot_BuildStatChangeHeader(u8 arg0) {
    if (arg0 == sBattleAttackerSide) {
        BattleSnapshot_BuildCurrentHeader(arg0, 0x41);
    } else {
        BattleSnapshot_BuildTargetHitHeader(arg0, sBattleCurrentMoveId);
        BattleSnapshot_OrCurrentAnimFlags(8);
        BattleSnapshot_SetCurrentHitResult(5);
    }
}

extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
// PORT: func_8004C54C is declared in port_types.h
void BattleText_BindActiveMonNames(u8 arg0) {
    u8 other;

    func_8004C54C(0x19, Species_GetName(sBattleActiveMons[arg0][0]));
    func_8004C54C(0x1A, (sBattleActivePartyMons[arg0] + 0x34));
    other = 1 - arg0;
    func_8004C54C(0x1B, Species_GetName(sBattleActiveMons[other][0]));
    func_8004C54C(0x1C, (sBattleActivePartyMons[other] + 0x34));
}

s32 BattleUtil_IsByteInTerminatedList(u8 arg0, u8 *arg1) {
    while (*arg1 != 0xFF) {
        if (*arg1 == arg0) {
            return 1;
        }
        arg1++;
    }
    return 0;
}

static u8 sBattleRngBuffer[10];
extern void Math_SeedLcg(u32);
extern u32 Math_NextLcg(void);
void Battle_SeedRandomByteBuffer(u32 seed) {
    s32 i;
    const f32 byte_scale = 255.0f;

    osSetIntMask(1);
    Math_SeedLcg(((seed & 0xFFFF0000) >> 16) | ((seed & 0xFFFF) << 16));

    for (i = 0; i < 10; i++) {
        sBattleRngBuffer[i] = (u32)((Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * byte_scale);
    }

    osSetIntMask(0x3FFF01);
}


u8 BattleRng_NextByte(void) {
    s32 i;

    if (sBattleRngBufferIndex >= 10) {
        for (i = 0; i < 10; i++) {
            sBattleRngBuffer[i] = sBattleRngBuffer[i] * 5 + 1;
        }
        sBattleRngBufferIndex = 0;
    }
    return sBattleRngBuffer[sBattleRngBufferIndex++];
}

extern u8 sBattleRngBuffer[];
u8 BattleRng_GetBufferByte(u8 arg0) {
    return sBattleRngBuffer[arg0];
}

u8 BattleRng_GetBufferIndex(void) {
    return sBattleRngBufferIndex;
}

extern u8 Item_GetEffect(u8);
extern s32 BattleUtil_IsByteInTerminatedList(u8, u8 *);
s32 BattleItem_IsConsumableHeldItem(u8 arg0) {
    return BattleUtil_IsByteInTerminatedList((u8)Item_GetEffect(arg0), sConsumableHeldItemEffects);
}

u8 BattleUtil_SwapByteNibbles(u8 arg0) {
    return (arg0 << 4) | (arg0 >> 4);
}

extern u8 Move_GetType(u8);
s32 BattleMove_IsSpecialCategory(u8 arg0) {
    if (PortRule_MoveIsPhysical(Move_GetType(arg0) < 0x14, arg0)) return 0; // PORT: rule: physical or special
    return 1;
}

extern u8 sBattleCritFlag, sBattleAttackerSide, sBattleDefenderSide;
s32 BattleDamage_ShouldUseModifiedStats(u8 arg0) {
    if (sBattleCritFlag == 0) return 1;
    if (PortRule_CriticalIgnoresAll()) return 0; // PORT: rule: critical hits and stat changes
    if (arg0 == 0) {
        if (sBattleActiveMons[sBattleDefenderSide][0x1F] < sBattleActiveMons[sBattleAttackerSide][0x1E]) return 1;
        return 0;
    }
    if (sBattleActiveMons[sBattleDefenderSide][0x22] < sBattleActiveMons[sBattleAttackerSide][0x21]) return 1;
    return 0;
}

extern s8 sBattleCurrentMoveType;
extern s8 sBattleCurrentMovePower;
extern u8 sBattleCurrentMoveEffect;
extern u8 sBattleAttackerSide;
extern u8 Move_GetType(u8);
extern u8 Move_GetPower(u8);
extern u8 Move_GetAccuracy(u8);
extern u8 Move_GetEffect(u8);
extern s32 *Move_GetName(u8);
// PORT: func_8004C54C is declared in port_types.h
// Loads move metadata, records its move slot, and selects its effect command stream.
// The copy includes the 0xFF terminator and is limited to the 30-byte command buffer.
void Battle_LoadMoveCommandStream(u8 move_id) {
    u8 *source;
    u8 *destination;
    u8 slot_move;
    s32 i;
    Port_XcheckMoveCommand(move_id);
    sBattleCurrentMoveId = move_id;
    sBattleCurrentMoveSlot = 0;
    sBattleCurrentMoveType = Move_GetType(sBattleCurrentMoveId);
    sBattleCurrentMovePower = Move_GetPower(sBattleCurrentMoveId);
    sBattleCurrentMoveAccuracy = Move_GetAccuracy(sBattleCurrentMoveId);
    sBattleCurrentMoveEffect = Move_GetEffect(sBattleCurrentMoveId);
    func_8004C54C(29, Move_GetName(sBattleCurrentMoveId));
    i = 0;
    source = sBattleActiveMons[sBattleAttackerSide];
    do {
        slot_move = source[5];
        if (slot_move != 0 && slot_move == sBattleCurrentMoveId) {
            sBattleCurrentMoveSlot = i;
            break;
        }
        source++;
    } while ((s32)++i < 4);
    for (destination = sBattleCommandStream, source = sMoveEffectCommandStreams[sBattleCurrentMoveEffect], i = 0xFF;;) {
        ++destination;
        destination[-1] = *source;
        if (destination[-1] == i) {
            break;
        }
        source++;
        if (destination == sBattleCommandStreamEnd) {
            break;
        }
    }
}

extern u8 sBattleAttackerSide;
void BattleCommand_RestartForCalledMove(void) {
    sBattleActiveMons[sBattleAttackerSide][0x29] = 1;
    sBattleCommandCursor = -1;
}

void BattleCommand_SeekForwardToOpcode(u8 arg0) {
    while ((sBattleCommandStream[sBattleCommandCursor] != 0xFF) && (sBattleCommandStream[sBattleCommandCursor] != arg0)) {
        sBattleCommandCursor++;
    }
}

void BattleCommand_SeekBackwardToOpcode(u8 arg0) {
    while ((sBattleCommandCursor > 0) && (arg0 != sBattleCommandStream[sBattleCommandCursor])) {
        sBattleCommandCursor--;
    }
    sBattleCommandCursor--;
}

void BattleCommand_TerminateStream(void) {
    sBattleCommandStream[sBattleCommandCursor + 1] = 0xFF;
    sBattleCommandStream[sBattleCommandCursor + 2] = 0xFF;
    sBattleCommandStream[sBattleCommandCursor + 3] = 0xFF;
}

void BattleStats_ApplyStageMultiplier(u8 *arg0, u16 arg1, u8 arg2) {
    if (arg2 != 0) {
        *(u16 *)arg0 = (arg1 * sStatStageMultipliers[(arg2 - 1) * 2]) / sStatStageMultipliers[(arg2 - 1) * 2 + 1];
        if (*(u16 *)arg0 == 0) {
            *(u16 *)arg0 = 1;
        }
        if (*(u16 *)arg0 >= 1000) {
            *(u16 *)arg0 = 999;
        }
    }
}

void BattleStats_ApplyInverseStageMultiplier(u8 *arg0, u16 arg1, u8 arg2) {
    if (arg2 != 0) {
        *(u16 *)arg0 = (arg1 * sStatStageMultipliers[(arg2 - 1) * 2 + 1]) / sStatStageMultipliers[(arg2 - 1) * 2];
        if (*(u16 *)arg0 == 0) {
            *(u16 *)arg0 = 1;
        }
        if (*(u16 *)arg0 >= 1000) {
            *(u16 *)arg0 = 999;
        }
    }
}

extern void BattleStats_ApplyStageMultiplier(u8 *, u16, u8);
void BattleStats_RecalculateAllModified(u8 *arg0, u8 arg1) {
    u16 flags;
    s32 i;

    i = 0;
    do {
        BattleStats_ApplyStageMultiplier(arg0 + (i << 1) + 0x3C, *(u16 *)(arg0 + (i << 1) + 0x32), *(u8 *)(arg0 + i + 0x1E)); // PORT: no (u32) pointer casts
        i = (i + 1) & 0xFF;
    } while (i < 5);
    flags = arg1; // PORT: was *(u16 *)((u8 *)&arg1 - 1), the zero byte above arg1 on the N64 stack
    if (!arg0) {
    }
    if (flags & 0x40) {
        *(u16 *)((u8 *)arg0 + 0x40) >>= PortRule_ParalysisShift(2); // PORT: no (u32) math; rule: Speed under paralysis
    }
    if (flags & 0x10) {
        *(u16 *)((u8 *)arg0 + 0x3C) >>= 1; // PORT: no (u32) math
    }
}

extern void BattleStats_ApplyStageMultiplier(u8 *arg0, u16 arg1, u8 arg2);
void BattleStats_RecalculateSingleStat(u8 arg0, u8 arg1) {
    u8 *base;
    u16 *entry;

    base = sBattleActiveMons[arg0];
    entry = (u16 *)base + arg1;
    BattleStats_ApplyStageMultiplier((u8 *)(entry + 0x1E), entry[0x19], (base + 0x1E)[arg1]);
    PortRule_StatWorkedOut(entry + 0x1E, arg1, sBattleActivePartyMons[arg0][0x24]); // PORT: rule: burn and paralysis cuts
}

extern void BattleStats_RecalculateAllModified(u8 *, u8);
extern void Battle_QueueHpLossFeedback(u8);
extern void Battle_RefreshSideAfterSwitch(u8);
void BattleStats_RecalculateSideStats(u8 arg0) {
    BattleStats_RecalculateAllModified(sBattleActiveMons[arg0], sBattleActivePartyMons[arg0][0x24]);
}

extern void BattleSnapshot_SetCurrentSideStatus(u8, s16, u16);
extern void BattleCom_ClearMonTrackedFlag(u8, u8, u8);
extern s32 BattleItem_TryCureMajorStatus(u8);
extern u8 sBattleAttackerSide;
s32 BattleItem_TryCureMajorStatus(u8 arg0) {
    s32 kind;
    u8 flags;

    kind = Item_GetEffect(sBattleActivePartyMons[arg0][1]);
    flags = sBattleActivePartyMons[arg0][0x24];
    switch (kind) {
    case 10:
        if ((flags & 0x8) == 0) {
            return 0;
        }
        break;
    case 11:
        if ((flags & 0x20) == 0) {
            return 0;
        }
        break;
    case 12:
        if ((flags & 0x10) == 0) {
            return 0;
        }
        break;
    case 13:
        if ((flags & 0x7) == 0) {
            return 0;
        }
        break;
    case 14:
        if ((flags & 0x40) == 0) {
            return 0;
        }
        break;
    case 15:
        if ((flags & 0x7F) == 0) {
            return 0;
        }
        break;
    default:
        return 0;
    }
    BattleSnapshot_SetCurrentSideStatus(arg0, -1, 0);
    BattleSnapshot_SetCurrentTextMeta(arg0, -1);
    BattleSnapshot_AppendCurrentText(72);
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    if (flags & 0x20) {
        BattleSnapshot_BuildCurrentHeader(arg0, 44);
    } else if (flags & 7) {
        BattleSnapshot_BuildCurrentHeader(arg0, 29);
        BattleCom_ClearMonTrackedFlag(sBattleAttackerSide, ((u8 *)sBattleTeams[sBattleAttackerSide])[0xA], 0x20);
    } else {
        BattleSnapshot_BuildCurrentHeader(arg0, 86);
    }
    BattleSnapshot_AdvanceWriteSlot();
    sBattleActivePartyMons[arg0][0x24] = 0;
    sBattleActiveMons[arg0][0x14] = 0;
    sBattleActiveMons[arg0][0x11] &= 0xFFFE;
    sBattleActiveMons[arg0][0xD] &= 0xFFFE;
    if (kind == 15) {
        sBattleActiveMons[arg0][0xF] &= 0xFF7F;
    }
    BattleStats_RecalculateSideStats(arg0);
    if (BattleItem_IsConsumableHeldItem(sBattleActivePartyMons[arg0][1])) {
        sBattleActivePartyMons[arg0][1] = 0;
    }
    return 1;
}

void BattleItem_TryCureConfusion(u8 arg0) {
    s32 result;

    if (sBattleActiveMons[arg0][0xF] & 0x80) {
        result = Item_GetEffect(sBattleActivePartyMons[arg0][1]);
        if (result == 16 || result == 15) {
            sBattleActiveMons[arg0][0xF] &= ~0x80;
            BattleSnapshot_SetCurrentTextMeta(arg0, -1);
            func_8004C54C(28, sBattleActivePartyMons[arg0] + 0x34);
            func_8004C54C(42, Item_GetName(sBattleActivePartyMons[arg0][1]));
            BattleSnapshot_AppendCurrentText(95);
            BattleSnapshot_BuildCurrentHeader(arg0, 86);
            BattleSnapshot_AdvanceWriteSlot();
            sBattleActivePartyMons[arg0][1] = 0;
        }
    }
}

extern u8 sBattleCurrentMoveEffect;
s32 BattleStats_IsBlockedByMist(u8 arg0) {
    if ((s32) sBattleCurrentMoveEffect < 0x12) {
        return 0;
    }
    if ((s32) sBattleCurrentMoveEffect < 0x19) {
        return ((*(u8 *)((u8 *)(sBattleActiveMons[arg0]) + (0x10))) & 2) != 0;
    }
    if ((s32) sBattleCurrentMoveEffect < 0x3A) {
        return 0;
    }
    if ((s32) sBattleCurrentMoveEffect < 0x41) {
        return ((*(u8 *)((u8 *)(sBattleActiveMons[arg0]) + (0x10))) & 2) != 0;
    }
    if ((s32) sBattleCurrentMoveEffect < 0x44) {
        return 0;
    }
    if ((s32) sBattleCurrentMoveEffect < 0x4B) {
        return ((*(u8 *)((u8 *)(sBattleActiveMons[arg0]) + (0x10))) & 2) != 0;
    }
    return 0;
}

s32 BattleStats_CanModifyStage(u8 arg0, u8 arg1, u8 arg2) {
    if (arg2 == 0) {
        if (*(sBattleActiveMons[arg0] + arg1 + 0x1E) >= 0xD) return 0;
        if (arg1 != 5 && arg1 != 6 && *(u16 *)(sBattleActiveMons[arg0] + 0x3C + arg1 * 2) >= 0x3E7) return 0;
    } else {
        if (*(sBattleActiveMons[arg0] + arg1 + 0x1E) < 2) return 0;
        if (arg1 != 5 && arg1 != 6 && *(u16 *)(sBattleActiveMons[arg0] + 0x3C + arg1 * 2) < 2) return 0;
    }
    return 1;
}

extern u8 sBattleMoveFailed;
s32 BattleStats_CanApplyTargetStageChange(u8 arg0, u8 arg1) {
    if (sBattleMoveFailed != 0) {
        return 0;
    }
    if (sBattleSecondaryEffectBlocked != 0) {
        return 0;
    }
    if (arg1 == 1) {
        if (sBattleActiveMons[arg0][0x10] & 0x10) {
            return 0;
        }
        if (sBattleActiveMons[arg0][0xF] & 0x60) {
            return 0;
        }
    }
    return 1;
}

extern s32 BattleStats_CanModifyStage(u8 arg0, u8 arg1, u8 arg2);
extern u8 sBattleMoveFailed;
void BattleStats_ApplyGuardedStageChange(u8 side, u8 stat, u8 amount, u8 lower) {
    amount = PortRule_StagesOf(amount, sBattleCurrentMoveId, stat); // PORT: rule: moves' numbers
    sBattleStatChangeParam = stat | ((amount - 1) << 4);
    if (BattleStats_CanApplyTargetStageChange(side, lower) == 0) {
        sBattleStatChangeResult = 1;
        sBattleMoveFailed = 1;
        return;
    }
    if (lower == 1 && BattleStats_IsBlockedByMist(side) != 0) {
        sBattleStatChangeResult = 3;
        sBattleMoveFailed = 1;
        return;
    }
    if (BattleStats_CanModifyStage(side, stat, lower) != 0) {
        *(sBattleActiveMons[side] + stat + 0x1E) += (1 - lower * 2) * amount;
        if (*(sBattleActiveMons[side] + stat + 0x1E) >= 0xE) {
            *(sBattleActiveMons[side] + stat + 0x1E) = 0xD;
            }
        if (*(sBattleActiveMons[side] + stat + 0x1E) <= 0) {
            *(sBattleActiveMons[side] + stat + 0x1E) = 1;
        }
        if (stat < 5) {
            BattleStats_RecalculateSingleStat(side, stat);
        }
        if (stat == 6 && sBattleCurrentMoveId == 0x6B) {
            sBattleActiveMons[side][0x2A] = 1;
        }
        sBattleStatChangeResult = 0;
        return;
    }
    sBattleStatChangeResult = 2;
    sBattleMoveFailed = 1;
}

extern s32 BattleStats_CanModifyStage(u8 arg0, u8 arg1, u8 arg2);
void BattleStats_ApplyUnguardedStageChange(u8 arg0, u8 arg1, u8 arg2, u8 arg3) {
    arg1 = arg1 & 0xFF;
    sBattleStatChangeParam = arg1 | ((arg2 - 1) << 4);
    if (arg3 == 1 && BattleStats_IsBlockedByMist(arg0) != 0) {
        sBattleStatChangeResult = 3;
        return;
    }
    if (BattleStats_CanModifyStage(arg0, arg1, arg3) != 0) {
        *(sBattleActiveMons[arg0] + arg1 + 0x1E) += (1 - arg3 * 2) * arg2;
        if (*(sBattleActiveMons[arg0] + arg1 + 0x1E) >= 0xE) {
            *(sBattleActiveMons[arg0] + arg1 + 0x1E) = 0xD;
            }
        if (*(sBattleActiveMons[arg0] + arg1 + 0x1E) <= 0) {
            *(sBattleActiveMons[arg0] + arg1 + 0x1E) = 1;
        }
        if (arg1 < 4) {
            BattleStats_RecalculateSingleStat(arg0, arg1);
        }
        if (arg1 == 6 && sBattleCurrentMoveId == 0x6B) {
            sBattleActiveMons[arg0][0x2A] = 1;
        }
        sBattleStatChangeResult = 0;
        return;
    }
    sBattleStatChangeResult = 2;
}

/* mkdraft:BattleParty_CountAliveMons begin */


s32 BattleParty_CountAliveMons(u8 arg0) {
    u8 count = 0;
    u8 *ptr = sBattleTeams[arg0];
    s32 i = 0;

    if (ptr[8] > 0) {
        do {
            if (*(u16 *)(ptr + i + 0x3E) > 0) {
                count++;
            }
            i += 0x58;
        } while (i < ptr[8] * 0x58);
    }
    ptr[9] = count;
    return count;
}
/* mkdraft:BattleParty_CountAliveMons end */

s32 BattleParty_CountAliveInRange(u8 arg0, u8 arg1, u8 arg2) {
    u8 count = 0;
    s32 i;

    for (i = arg1; i < arg2; i++) {
        if (*(u16 *)((u8 *)sBattleTeams[arg0] + i * 0x58 + 0x3E) > 0) {
            count++;
        }
    }
    return count;
}

extern s32 BattleParty_CountActiveTrainerAlive(u8); extern s32 BattleParty_CountPartnerTrainerAlive(u8); extern s32 BattleParty_CountAliveMons(u8); extern s32 BattleParty_CountAliveInRange(u8, u8, u8); extern s32 BattleEffect_IsValidConversionMoveSlot(u8);
s32 BattleParty_CountActiveTrainerAlive(u8 arg0) { // PORT: was void; callers read v0, BattleParty_CountAliveInRange's result
    u8 *ptr = sBattleTeams[arg0];

    if (ptr[0xA] < ptr[3]) {
        return BattleParty_CountAliveInRange(arg0, 0, ptr[3]);
    } else {
        return BattleParty_CountAliveInRange(arg0, ptr[3], ptr[8]);
    }
}

s32 BattleParty_CountPartnerTrainerAlive(u8 arg0) { // PORT: returns BattleParty_CountAliveInRange's result (v0); the decomp has no return
    u8 *ptr = sBattleTeams[arg0];

    if (ptr[0xA] < ptr[3]) {
        return BattleParty_CountAliveInRange(arg0, ptr[3], ptr[8]);
    } else {
        return BattleParty_CountAliveInRange(arg0, 0, ptr[3]);
    }
}

extern s32 BattleParty_CountPartnerTrainerAlive(u8);
extern s32 BattleParty_CountAliveMons(u8);
s32 BattleParty_HasSwitchableMon(u8 arg0) {
    if (((u8 *) sBattleTeams[arg0])[0x12] != 0) {
        return 0 < BattleParty_CountPartnerTrainerAlive(arg0);
    } else {
        return BattleParty_CountAliveMons(arg0) >= 2;
    }
}

extern void BattleSnapshot_SetCurrentHitResult(s32); extern u8 sActiveSnapshotFlags; extern u8 sMetronomeExcludedMoves[];
extern s32 BattleParty_CountAliveMons(u8);
s32 BattleParty_CountActiveSideAlive(u8 arg0) {
    if (((u8 *) sBattleTeams[arg0])[0x12] != 0) {
        return BattleParty_CountActiveTrainerAlive(arg0); // PORT: v0
    } else {
        return BattleParty_CountAliveMons(arg0);
    }
}

s32 BattleTurn_IsActingFirst(void) {
    return sBattleAttackerSide == sBattleFirstMoverSide;
}

s32 BattleMon_HasType(u8 arg0, u8 arg1)
{
  s32 result = arg1 == sBattleActiveMons[arg0][1];
  u8 *ptr = sBattleActiveMons[arg0];
  if (result == 0)
  {
    result = arg1 == ptr[2];
  }
  return result;
}

s32 BattleMon_FindMoveSlotOneBased(u8 arg0, u8 arg1) {
    u8 *ptr;
    s32 i;
    u8 value;
    arg1 &= 0xFF;
    ptr = sBattleActiveMons[arg0];
    i = 0;
    while (1) {
        value = ptr[i + 5]; // PORT: was *(u8 *)((unsigned long)ptr + i + 5): a long is 32 bits on Windows, the pointer was cut
        if (value != 0) {
            if (value == arg1) {
                return (i + 1) & 0xFF;
            }
            i = (i + 1) & 0xFF;
            if (i < 4) {
                continue;
            }
        }
        return 0;
    }
}

extern u8 Move_GetEffect(u8);
s32 BattleMove_IsMultiTurnOrBideEffect(u8 arg0) {
    switch (Move_GetEffect(arg0)) {
    case 0x91:
        return 1;
    case 0x27:
        return 1;
    case 0x4B:
        return 1;
    case 0x97:
        return 1;
    case 0x9B:
        return 1;
    case 0x1A:
        return 1;
    }
    return 0;
}

extern s32 BattleMove_IsMultiTurnOrBideEffect(u8);
s32 BattleMove_IsSleepTalkEffectExcluded(u8 move) {
    return BattleMove_IsMultiTurnOrBideEffect(move);
}

void BattleMove_ClearMultiTurnState(u8 arg0) {
    sBattleActiveMons[arg0][0xD] &= 0xFFBF;
    sBattleActiveMons[arg0][0xF] &= 0xFFEC;
    if (((u8 *)sBattleTeams[arg0])[1] == 0x13 || ((u8 *)sBattleTeams[arg0])[1] == 0x5B) {
        sBattleActiveMons[arg0][0xF] &= 0xFF9F;
    }
    sBattleActiveMons[arg0][0x18] = 0;
    PortRule_TrapEnds(arg0); // PORT: rule: Wrap and similar moves
}

s32 BattleMove_IsLockedInMultiTurn(u8 arg0) {
    u8 *ptr = sBattleActiveMons[arg0];
    if (ptr[0x10] & 0x20) {
        return 1;
    }
    if (ptr[0xF] & 0x13) {
        return 1;
    }
    if (ptr[0xD] & 0x40) {
        return 1;
    }
    return 0;
}

void BattleTurn_AbortMoveExecution(void) {
    sBattleTurnAborted = 1;
    sBattleCurrentDamage = 0;
}

extern u16 sBattleCalcAttackStat, sBattleCalcDefenseStat;
extern u8 sBattleAttackerSide;
extern s8 sBattleCurrentMovePower;
void BattleDamage_PrepareConfusionSelfHit(void) { s32 offset = sBattleAttackerSide * 4; u8 *src = sBattleActiveMons[(offset) / 4] /* PORT: was a 4-byte stride */; sBattleCurrentDamage = 0; sBattleCalcAttackStat = *(u16 *)(src + 0x3C); sBattleCalcDefenseStat = *(u16 *)(src + 0x3E); if (((u8 *)sBattleTeams[(offset) / 4] /* PORT: was a 4-byte stride */)[0xB] & 0x10) sBattleCalcDefenseStat = sBattleCalcDefenseStat << 1; if (sBattleCalcAttackStat >= 0x100 || sBattleCalcDefenseStat >= 0x100) { sBattleCalcAttackStat >>= 2; if (!sBattleCalcAttackStat) sBattleCalcAttackStat = 1; sBattleCalcDefenseStat >>= 2; if (!sBattleCalcDefenseStat) sBattleCalcDefenseStat = 1; } sBattleCurrentMovePower = 0x28; sBattleCalcAttackerLevel = (sBattleActivePartyMons[(offset) / 4] /* PORT: was a 4-byte stride */)[0x1D]; }

extern void Battle_LoadMoveCommandStream(u8);
extern u8 sBattleAttackerSide;
void BattleMove_PrepareActiveMoveStream(void) {
    s32 result;

    sBattleActiveMons[sBattleAttackerSide][3] = ((u8 *)sBattleTeams[sBattleAttackerSide])[1];
    result = BattleMon_FindMoveSlotOneBased(sBattleAttackerSide, sBattleActiveMons[sBattleAttackerSide][3]);
    if (result != 0) {
        sBattleActiveMons[sBattleAttackerSide][4] = result - 1;
    }
    Battle_LoadMoveCommandStream(sBattleActiveMons[sBattleAttackerSide][3]);
}

s32 BattleMon_CalcClampedHpFractionLoss(u8 arg0, u8 arg1) {
    u16 *ptr = (u16 *)sBattleActivePartyMons[arg0];
    s32 result;
    u16 limit;
    result = (u16)(ptr[0x14] >> arg1);
    limit = ptr[0x13];
    if (result > limit) {
        result = limit & 0xFFFF;
    }
    return result;
}

s32 BattleMon_CalcClampedHpFractionHeal(u8 arg0, u8 arg1) { struct Record { u8 pad[0x26]; u16 b; u16 a; }; struct Record *record = (struct Record *)sBattleActivePartyMons[arg0]; s32 result = (record->a >> arg1) & 0xFFFF; if (record->a < record->b + result) result = (record->a - record->b) & 0xFFFF; return result; }

/* mkdraft:BattleMon_DeductHp begin */
extern float sqrtf(float value);

u16 BattleMon_DeductHp(u8 arg0, u16 arg1)
{
  u8 *ptr = sBattleActivePartyMons[arg0];
  u16 take = arg1;
  if (PortCheat_ShieldDamage(arg0, arg1)) // PORT: cheat Infinite HP (src/port/enhancements/cheats_battle.c)
  {
    return 0;
  }
  PortRule_LosesHp(arg0, *((u16 *) (ptr + 0x26)) <= arg1); // PORT: rule: both last Pokémon faint
  arg0 = 0;
  if ((*((u16 *) (ptr + 0x26))) < arg1)
  {
    arg1 = *((u16 *) (ptr + 0x26));
    take = arg1;
  }
  *((u16 *) (ptr + 0x26)) = (*((u16 *) (ptr + 0x26))) - take;
  return arg1;
}
/* mkdraft:BattleMon_DeductHp end */

u16 BattleMon_RestoreHp(u8 arg0, u16 arg1) {
    u8 *ptr = sBattleActivePartyMons[arg0];

    if (*(u16 *)(ptr + 0x28) < *(u16 *)(ptr + 0x26) + arg1) {
        arg1 = *(u16 *)(ptr + 0x28) - *(u16 *)(ptr + 0x26);
    }
    *(u16 *)(ptr + 0x26) += arg1;
    return arg1;
}

extern u16 BattleMon_DeductHp(u8, u16);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
void BattleTurn_ApplyConfusionSelfDamage(void) {
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(0x5C);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 1);
    BattleSnapshot_AdvanceWriteSlot();
    sBattleCritFlag = 0;
    BattleDamage_PrepareConfusionSelfHit();
    BattleDamage_AccumulateBaseDamage();
    sBattleCurrentDamage = BattleMon_DeductHp(sBattleAttackerSide, sBattleCurrentDamageLow);
    BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, -sBattleCurrentDamage, 1);
}

void BattleStats_ResetSideStages(u8 arg0) {
    sBattleActiveMons[arg0][0x1E] = 7;
    sBattleActiveMons[arg0][0x1F] = 7;
    sBattleActiveMons[arg0][0x20] = 7;
    sBattleActiveMons[arg0][0x21] = 7;
    sBattleActiveMons[arg0][0x22] = 7;
    sBattleActiveMons[arg0][0x23] = 7;
    sBattleActiveMons[arg0][0x24] = 7;
}

void BattleMon_ClearVolatileState(u8 arg0) { s32 offset; u8 **other; sBattleActiveMons[arg0][0x26]=0; sBattleActiveMons[arg0][0x27]=0; sBattleActiveMons[arg0][0x0D]=0; sBattleActiveMons[arg0][0x0E]=0; sBattleActiveMons[arg0][0x0F]=0; sBattleActiveMons[arg0][0x10]=0; sBattleActiveMons[arg0][0x11]=0; sBattleActiveMons[arg0][0x15]=0; offset=arg0<<2; offset=-offset; other=&sBattleActiveMons[1 - arg0]; /* PORT: the other side (was a 4-byte stride back from sBattleActiveMon1) */ sBattleActiveMons[arg0][0x18]=0; sBattleActiveMons[arg0][0x19]=0; sBattleActiveMons[arg0][0x1D]=0; sBattleActiveMons[arg0][0x25]=0; sBattleActiveMons[arg0][0x2A]=0; sBattleActiveMons[arg0][0x1B]=0; (*other)[0x26]=0; (*other)[0x1B]=0; (*other)[0x11]&=0xFF7F; ((u8 *)sBattleTeams[arg0])[6]=0; PortRule_ScreensLeave(arg0); /* PORT: rule: Reflect and Light Screen */ }

void BattleMon_ClearBothInfatuation(void) {
    sBattleActiveMons[0][0xD] &= 0xFF7F;
    sBattleActiveMons[1][0xD] &= 0xFF7F;
}

extern void BattleSnapshot_BuildTargetMissHeader(u8, u8);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void BattleSnapshot_QueueMoveNoEffect(u8 arg0, u8 arg1, u8 arg2) {
    BattleSnapshot_SetCurrentTextMeta(arg0, -1);
    if ((arg2 != 0) && (sBattleActiveMons[arg1][0xD] & 4)) {
        BattleSnapshot_AppendCurrentText(0xA5);
    } else {
        BattleSnapshot_AppendCurrentText(0xA4);
    }
    BattleSnapshot_BuildTargetMissHeader(arg1, sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
}

void BattleSnapshot_QueueMoveMissed(u8 arg0, u8 arg1, u8 arg2) {
    BattleSnapshot_SetCurrentTextMeta(arg0, -1);
    if ((arg2 != 0) && (sBattleActiveMons[arg1][0xD] & 4)) {
        BattleSnapshot_AppendCurrentText(0x56);
    } else {
        BattleSnapshot_AppendCurrentText(0x55);
    }
    BattleSnapshot_BuildTargetMissHeader(arg1, sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
}

extern void BattleSnapshot_BuildTargetMissHeader(u8, u8);
void BattleSnapshot_QueueTargetMoveFailed(u8 arg0) {
    BattleSnapshot_SetCurrentTextMeta(arg0, -1);
    BattleSnapshot_AppendCurrentText(0xB5U);
    BattleSnapshot_BuildTargetMissHeader((1 - arg0) & 0xFF, sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
}

void BattleSnapshot_QueueUserMoveFailed(u8 arg0) {
    BattleSnapshot_SetCurrentTextMeta(arg0, -1);
    BattleSnapshot_AppendCurrentText(0xB5U);
    BattleSnapshot_BuildUserActionFailHeader(arg0);
    BattleSnapshot_AdvanceWriteSlot();
}

extern void BattleSnapshot_BuildTargetMissHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void BattleSnapshot_QueueMoveFailedOrProtected(u8 arg0) {
    BattleSnapshot_SetCurrentTextMeta(arg0, -1);
    if ((sBattleActiveMons[1 - (arg0)])[0xD] & 4) {
        BattleSnapshot_AppendCurrentText(0xB6);
    } else {
        BattleSnapshot_AppendCurrentText(0xB5);
    }
    BattleSnapshot_BuildTargetMissHeader((1 - arg0) & 0xFF, sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
}

extern void Announcer_SetSelectedMove(s32, s32);
extern u8 Move_GetEffect(u8);
void BattleMove_ResolveSelectedMoves(void) {
    s32 side;
    u8 effect;
    for (side = 0; side < 2; side = (u8)(side + 1)) {
        if (((u8 *)sBattleTeams[side])[0] != 255) {
            if (((u8 *)sBattleTeams[side])[0] < 4) {
                if (sBattleActiveMons[side][17] & 0x10) {
                    ((u8 *)sBattleTeams[side])[1] = sBattleActiveMons[side][39];
                } else if (sBattleActiveMons[side][15] & 1) {
                    ((u8 *)sBattleTeams[side])[1] = 117;
                } else if ((*(((u8 *)sBattleTeams[side])[0] + sBattleActiveMons[side] + 9) & 0x3F) > 0) {
                    ((u8 *)sBattleTeams[side])[1] = *(((u8 *)sBattleTeams[side])[0] + sBattleActiveMons[side] + 5);
                } else {
                    ((u8 *)sBattleTeams[side])[1] = 165;
                }
                // PORT: the gag Metronome Mode (gags.h): any move picked is Metronome; Bide's (117) still builds up
                if (Port_Gags_MetronomeMode() && !(sBattleActiveMons[side][15] & 1)) {
                    ((u8 *)sBattleTeams[side])[1] = METRONOME;
                }
            } else {
                ((u8 *)sBattleTeams[side])[1] = 0;
            }
        }
        if (BattleMove_IsLockedInMultiTurn(side) == 0) sBattleActiveMons[side][41] = 0;
        effect = Move_GetEffect(((u8 *)sBattleTeams[side])[1]);
        if (effect != 119) sBattleActiveMons[side][24] = 0;
        if ((u8)effect != 81) {
            sBattleActiveMons[side][16] &= ~0x40;
            sBattleActiveMons[side][29] = 0;
        }
        if ((u8)effect != 111 && (u8)effect != 116) sBattleActiveMons[side][25] = 0;
        Announcer_SetSelectedMove(side & 0xFF, ((u8 *)sBattleTeams[side])[1] > 0 ? ((u8 *)sBattleTeams[side])[1] : -1);
    }
}

// Hidden Power base power from a packed DV word (attack, defense, speed and special
// nibbles from high to low): (5 * (top bit of each DV) + (special DV & 3)) / 2 + 31.
s32 BattleDamage_CalcHiddenPowerPower(u16 dvs) {
    u16 power = ((dvs & 0x8000) >> 12) | ((dvs & 0x800) >> 9) | ((dvs & 0x80) >> 6) | ((dvs & 8) >> 3);

    power *= 5;
    power += dvs & 3;
    power >>= 1;
    power += 31;
    return PortRule_HiddenPowerPower(power); // PORT: rule: moves' numbers
}

s32 BattleDamage_CalcHiddenPowerType(u16 arg0) {
    u8 value;

    value = (((arg0 & 0x3000) >> 10) | ((arg0 & 0x300) >> 8)) + 1;
    if (value >= 6) {
        value++;
        if (value >= 10) {
            value += 10;
        }
    }
    return value;
}


s32 BattleParty_HasAliveMonWithStatus(u8 arg0, u16 arg1) {
    s32 i = 0;
    u8 *ptr = sBattleTeams[arg0];

    for (; i < ptr[8]; i++) {
        if ((*(u16 *)(ptr + i * 0x58 + 0x3E) != 0) && (*(u8 *)(ptr + i * 0x58 + 0x3C) & arg1)) {
            return 1;
        }
    }
    return 0;
}

// PORT: Text_GetString is declared in port_types.h
void BattleText_BindStatName(u8 arg0) {
    switch (arg0) {
    case 0:
        func_8004C54C(43, Text_GetString(16, 9));
        break;
    case 1:
        func_8004C54C(43, Text_GetString(16, 11));
        break;
    case 2:
        func_8004C54C(43, Text_GetString(16, 13));
        break;
    case 3:
        func_8004C54C(43, Text_GetString(16, 14));
        break;
    case 4:
        func_8004C54C(43, Text_GetString(16, 15));
        break;
    case 5:
        func_8004C54C(43, Text_GetString(16, 12));
        break;
    case 6:
        func_8004C54C(43, Text_GetString(16, 10));
        break;
    case 7:
        func_8004C54C(43, Text_GetString(16, 8));
        break;
    }
}


// Stores (arg0 & 1) << 4 | (arg1 & 0xF) into the first 0xFF byte of the
// 12-byte table at sBattleContext + 0x9C8. Declared s32 but has no return on the
// path that reaches the end; its caller discards the result.
s32 BattleContext_RecordFaintOrder(u8 arg0, u8 arg1)
{
  s32 slot;
  slot = 0;
  if ((*((u8 *) (((u8 *) sBattleContext) + 0x9C8))) != 0xFF)
  {
 while (slot != 11) { slot++; // FAKE: one-line loop head (permuter layout)
      if ((*((u8 *) ((((u8 *) sBattleContext) + 0x9C8) + slot))) == 0xFF)
      {
        break;
        return slot; // FAKE: unreachable after break
      }
    }

  }
  *((u8 *) ((((u8 *) sBattleContext) + 0x9C8) + slot)) = ((arg0 & 1) << 4) | (arg1 & 0xF);
}

s32 BattleDialogue_CanComSpeak(u8 arg0) {
    u8 x = ((u8 *)sBattleTeams[arg0])[0x49A];

    if (((u8 *)sBattleTeams[arg0])[0x11] != 0) {
        return 0;
    }
    if (x > 0 && x < 0xFF) {
        return 1;
    }
    return 0;
}

extern void *BattleCom_GetMonTrackedRecord(u8, u8);
extern void BattleCom_ClearMonTrackedFlag(u8, u8, u8);
extern s32 *Move_GetName(u8);
extern void BattleSnapshot_SetCurrentSideStatus(u8, s16, u16);
// PORT: func_8004C54C is declared in port_types.h
extern void BattleText_BindActiveMonNames(u8 arg0);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16 arg0);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8 arg0, s16 arg1, u16 arg2, u8 arg3, u8 arg4);
extern void BattleDialogue_ArmEvent(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
extern u8 sBattleDisplayCritResult;
extern u8 sBattleDisplayEffectiveness;
void BattleTurn_CheckMoveStatus(void) {
    if (((u8 *)sBattleTeams[sBattleAttackerSide])[1] == 0) {
        BattleTurn_AbortMoveExecution();
        return;
    }
    sBattleMoveFailed = 0;
    sBattleSecondaryEffectBlocked = 0;
    sBattleKickCounter = 0;
    sBattleTypeModifier = 10;
    sBattleDisplayEffectiveness = 10;
    sBattleDisplayCritResult = 0;
    sBattleSubstituteHitState = 0;
    sBattleSurvivalTrigger = 0;
    sBattleLastAppliedDamage = 0;
    D_841951EA = 0;
    PortCheat_CureStatus(sBattleAttackerSide); // PORT: cheat Status always good (src/port/enhancements/cheats_battle.c)
    if (sBattleActiveMons[sBattleAttackerSide][16] & 0x20) {
        sBattleActiveMons[sBattleAttackerSide][16] &= ~0x20;
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(84);
        BattleSnapshot_AdvanceWriteSlot();
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
        BattleMove_ClearMultiTurnState(sBattleAttackerSide);
        BattleTurn_AbortMoveExecution();
        return;
    }
    if (sBattleActivePartyMons[sBattleAttackerSide][36] & 7) {
        // PORT: a Showdown replay's logged sleep turns (src/port/replay_steer.c)
        sBattleActivePartyMons[sBattleAttackerSide][36] = Port_ReplaySteer_SleepStatus(sBattleAttackerSide, sBattleActivePartyMons[sBattleAttackerSide][36]);
        ((u8 *)BattleCom_GetMonTrackedRecord(sBattleAttackerSide, ((u8 *)sBattleTeams[sBattleAttackerSide])[10]))[13]++;
        sBattleActivePartyMons[sBattleAttackerSide][36]--;
        if (sBattleActivePartyMons[sBattleAttackerSide][36] > 0) {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(168);
            BattleSnapshot_AdvanceWriteSlot();
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 4);
            if (((u8 *)sBattleTeams[sBattleAttackerSide])[1] != 173 && ((u8 *)sBattleTeams[sBattleAttackerSide])[1] != 214) {
                BattleSnapshot_AdvanceWriteSlot();
                BattleMove_ClearMultiTurnState(sBattleAttackerSide);
                BattleTurn_AbortMoveExecution();
                return;
            }
        } else {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(169);
            BattleSnapshot_AdvanceWriteSlot();
            BattleSnapshot_SetCurrentSideStatus(sBattleAttackerSide, -1, 0);
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 29);
            BattleMove_ClearMultiTurnState(sBattleAttackerSide);
            sBattleActiveMons[sBattleAttackerSide][13] &= ~1;
            BattleCom_ClearMonTrackedFlag(sBattleAttackerSide, ((u8 *)sBattleTeams[sBattleAttackerSide])[10], 0x20);
        }
    }
    if ((sBattleActivePartyMons[sBattleAttackerSide][36] & 0x20) && PortRule_ThawsBeforeMoving()) { // PORT: rule: thawing out, as Battle_RollFreezeThaw
        BattleSnapshot_AdvanceWriteSlot();
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        func_8004C54C(0x1C, sBattleActivePartyMons[sBattleAttackerSide] + 0x34);
        BattleSnapshot_SetCurrentSideStatus(sBattleAttackerSide, -1, 0);
        BattleSnapshot_AppendCurrentText(0x77);
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x2C);
        sBattleActivePartyMons[sBattleAttackerSide][36] = 0;
    }
    if (sBattleActivePartyMons[sBattleAttackerSide][36] & 0x20) {
        BattleSnapshot_AdvanceWriteSlot();
        if (((u8 *)sBattleTeams[sBattleAttackerSide])[1] != 172 && ((u8 *)sBattleTeams[sBattleAttackerSide])[1] != 221) {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(66);
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 2);
            BattleSnapshot_AdvanceWriteSlot();
            BattleMove_ClearMultiTurnState(sBattleAttackerSide);
            BattleTurn_AbortMoveExecution();
            return;
        } else {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_SetCurrentSideStatus(sBattleAttackerSide, -1, 0);
            BattleSnapshot_AppendCurrentText(77);
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 44);
            sBattleActivePartyMons[sBattleAttackerSide][36] &= ~0x20;
        }
    }
    if (PortRule_TrapHolds(sBattleAttackerSide)) { // PORT: rule: Wrap and similar moves
        BattleSnapshot_AdvanceWriteSlot();
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(183); // "It was trapped!"
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
        BattleMove_ClearMultiTurnState(sBattleAttackerSide);
        BattleTurn_AbortMoveExecution();
        return;
    }
    if (sBattleActiveMons[sBattleAttackerSide][15] & 8) {
        BattleSnapshot_AdvanceWriteSlot();
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(90);
        BattleText_BindActiveMonNames(sBattleDefenderSide);
        BattleDialogue_ArmEvent(sBattleDefenderSide, 6);
        BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 6, 7);
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
        sBattleActiveMons[sBattleAttackerSide][15] &= ~8;
        BattleMove_ClearMultiTurnState(sBattleAttackerSide);
        BattleTurn_AbortMoveExecution();
        return;
    }
    if (sBattleActiveMons[sBattleAttackerSide][21] > 0) {
        sBattleActiveMons[sBattleAttackerSide][21]--;
        sBattleActiveMons[sBattleAttackerSide][21] &= 0xF;
        if (sBattleActiveMons[sBattleAttackerSide][21] == 0) {
            sBattleActiveMons[sBattleAttackerSide][37] = 0;
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(159);
        }
    }
    if (sBattleActiveMons[sBattleAttackerSide][15] & 0x80) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        sBattleActiveMons[sBattleAttackerSide][19] = Port_ReplaySteer_ConfusionCounter(sBattleActiveMons[sBattleAttackerSide][19]); // PORT: replay steering
        sBattleActiveMons[sBattleAttackerSide][19]--;
        if (sBattleActiveMons[sBattleAttackerSide][19] == 0) {
            sBattleActiveMons[sBattleAttackerSide][15] &= ~0x80;
            BattleSnapshot_AppendCurrentText(93);
        } else {
            BattleSnapshot_AppendCurrentText(91);
            BattleSnapshot_AdvanceWriteSlot();
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 38);
            const s32 chance = PortRule_ConfusionHitChance(128); // PORT: rule: chance to hit itself
            if (Port_ReplaySteer_Roll(REPLAY_STEER_CONFUSION_HIT, BattleRng_NextByte(), chance) < chance) { // PORT: replay steering
                BattleSnapshot_AdvanceWriteSlot();
                sBattleActiveMons[sBattleAttackerSide][15] &= 0x80;
                BattleTurn_ApplyConfusionSelfDamage();
                BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 16);
                BattleSnapshot_AdvanceWriteSlot();
                BattleMove_ClearMultiTurnState(sBattleAttackerSide);
                BattleTurn_AbortMoveExecution();
                return;
            }
        }
    }
    if (sBattleActiveMons[sBattleAttackerSide][13] & 0x80) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(120);
        BattleSnapshot_AdvanceWriteSlot();
        if (Port_ReplaySteer_Roll(REPLAY_STEER_LOVE, BattleRng_NextByte(), 128) >= 128) { // PORT: replay steering
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(121);
            BattleMove_ClearMultiTurnState(sBattleAttackerSide);
            BattleTurn_AbortMoveExecution();
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 6);
            BattleSnapshot_AdvanceWriteSlot();
            return;
        } else {
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 6);
        }
    }
    if (((u8 *)sBattleTeams[sBattleAttackerSide])[1] != 0 && ((u8 *)sBattleTeams[sBattleAttackerSide])[1] == sBattleActiveMons[sBattleAttackerSide][37]) {
        sBattleActiveMons[sBattleAttackerSide][15] &= ~0x10;
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        func_8004C54C(29, Move_GetName(((u8 *)sBattleTeams[sBattleAttackerSide])[1]));
        BattleSnapshot_AppendCurrentText(42);
        BattleSnapshot_AdvanceWriteSlot();
        BattleMove_ClearMultiTurnState(sBattleAttackerSide);
        BattleTurn_AbortMoveExecution();
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    }
    if (sBattleActivePartyMons[sBattleAttackerSide][36] & 0x40) {
        if (Port_ReplaySteer_Roll(REPLAY_STEER_PARALYSIS, BattleRng_NextByte(), 63) < 63) { // PORT: replay steering
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(109);
            BattleSnapshot_AdvanceWriteSlot();
            BattleMove_ClearMultiTurnState(sBattleAttackerSide);
            BattleTurn_AbortMoveExecution();
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 54);
            BattleSnapshot_AdvanceWriteSlot();
        }
    }
}

extern void BattleMoveState_UpdateMoveSlot(u8, u8);
// PORT: func_8004C54C is declared in port_types.h
extern s32 *Move_GetName(u8);
extern s32 BattleUtil_IsByteInTerminatedList(u8 arg0, u8 *arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_AppendPrevText(u16 arg0);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8, s16, u16, u8, u8);
extern void BattleDialogue_ArmEvent(u8, u8);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetPrevTextMeta(u8 arg0, s16 arg1);
extern u8 sBattleAttackerSide;
extern u8 sBattleCurrentMoveEffect;
void BattleMove_AnnounceUse(void) {
    u16 message;
    if (sBattleActiveMons[sBattleAttackerSide][41] == 0) {
        sBattleActiveMons[sBattleAttackerSide][38] = sBattleCurrentMoveId;
        sBattleActiveMons[sBattleAttackerSide][39] = sBattleCurrentMoveId;
    }
    if (BattleUtil_IsByteInTerminatedList(sBattleCurrentMoveId, sMoveAnnounceUsedMoves1)) message = 185;
    else if (BattleUtil_IsByteInTerminatedList(sBattleCurrentMoveId, sMoveAnnounceUsedMoves2)) message = 166;
    else if (BattleUtil_IsByteInTerminatedList(sBattleCurrentMoveId, sMoveAnnounceUsedMoves3)) message = 184;
    // Move-text grammar lists (GSC's MoveGrammar): sMoveAnnounceAttackMoves holds the moves announced with text 101
    // "#26's #29 attack!". PORT: the original list keeps WING ATTACK and HORN ATTACK, so English shows
    // "WING ATTACK attack!"; those two take the plain "#26's #29!" (text 43) instead.
    else if (sBattleCurrentMoveId != WING_ATTACK && sBattleCurrentMoveId != HORN_ATTACK && BattleUtil_IsByteInTerminatedList(sBattleCurrentMoveId, sMoveAnnounceAttackMoves))
        message = 101;
    else message = 43;
    func_8004C54C(29, Move_GetName(sBattleCurrentMoveId));
    if (sBattleActiveMons[sBattleAttackerSide][41] != 0) {
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendPrevText(message);
    } else {
    BattleMoveState_UpdateMoveSlot(sBattleAttackerSide, ((u8 *)sBattleTeams[sBattleAttackerSide])[0]);
    // PORT: summary cards: this record says "<user> used <move>!". The move a SLEEP TALK, METRONOME or MIRROR MOVE calls
    // is announced into the same record (the branch above) and only the called move's own record follows.
    Port_EnhMoveAnnounced(sBattleSnapshotQueue[0x4D81], sBattleAttackerSide, sBattleCurrentMoveId);
    BattleDialogue_ArmEvent(sBattleAttackerSide, 8);
    BattleDialogue_ArmEvent(sBattleAttackerSide, 12);
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(message);
    if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -1, 60, 8, sBattleCurrentMoveId) == 0) {
        BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -1, 60, 12, sBattleCurrentMoveEffect);
    }
    if (sBattleCurrentMoveId != 228 || BattleSnapshot_GetCurrentCommand() != 0) BattleSnapshot_AdvanceWriteSlot();
    }
}


void BattleMove_DeductActiveMovePp(void) {
    if (sBattleActiveMons[sBattleAttackerSide][0x29] != 0) {
        return;
    }
    if (sBattleCurrentMoveId == 0xA5) {
        return;
    }
    if (sBattleActiveMons[sBattleAttackerSide][0xF] & 7) {
        return;
    }
    if (PortRule_TrapGoesOn(sBattleAttackerSide, sBattleCurrentMoveEffect)) { // PORT: rule: Wrap and similar moves
        return;
    }
    if (Port_Gags_MetronomeMode()) { // PORT: unlimited PP
        return;
    }
    if ((sBattleActiveMons[sBattleAttackerSide][sBattleCurrentMoveSlot + 9] & 0x3F) > 0) {
        if (PortCheat_KeepPp(sBattleAttackerSide)) { // PORT: cheat Infinite PP (src/port/enhancements/cheats_battle.c)
            return;
        }
        sBattleActiveMons[sBattleAttackerSide][sBattleCurrentMoveSlot + 9]--;
        if (sBattleActiveMons[sBattleAttackerSide][0x11] & 8) {
            return;
        }
        if (sBattleActivePartyMons[sBattleAttackerSide][sBattleCurrentMoveSlot + 2] == 0x66) {
            if (sBattleActiveMons[sBattleAttackerSide][sBattleCurrentMoveSlot + 5] != 0x66) {
                return;
            }
        }
        sBattleActivePartyMons[sBattleAttackerSide][sBattleCurrentMoveSlot + 0x18]--;
        return;
    }
    sBattleMoveFailed = 1;
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    if ((sBattleCurrentMoveEffect == 0x1A) || (sBattleCurrentMoveEffect == 0x1B) || (sBattleCurrentMoveEffect == 0x27) || (sBattleCurrentMoveEffect == 0x4B) || (sBattleCurrentMoveEffect == 0x75) || (sBattleCurrentMoveEffect == 0x91) || (sBattleCurrentMoveEffect == 0x97) || (sBattleCurrentMoveEffect == 0x9B)) {
        BattleSnapshot_AppendCurrentText(0x93);
    } else {
        BattleSnapshot_AppendCurrentText(0x92);
    }
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 5);
    BattleSnapshot_AdvanceWriteSlot();
    BattleCommand_TerminateStream();
}

extern u8 Item_GetEffect(u8);
extern s32 BattleUtil_IsByteInTerminatedList(u8 arg0, u8 *arg1);
extern u8 sBattleAttackerSide;
extern s8 sBattleCurrentMovePower;
void BattleDamage_RollCriticalHit(void) {
    u8 stage;
    u8 chance;    // PORT
    s32 high = 0; // PORT: a Lucky Punch or a Stick
    sBattleCritFlag = 0;
    sBattleDisplayCritResult = 0;
    if ((u8)sBattleCurrentMovePower != 0) {
        stage = 0;
        switch (sBattleActiveMons[sBattleAttackerSide][0]) {
        case 113:
            if (sBattleAttackerHeldItem == 30) {
                stage = 2;
                high = 1; // PORT
            }
            break;
        case 83:
            if (sBattleAttackerHeldItem == 105) {
                stage = 2;
                high = 1; // PORT
            }
            break;
        default:
            if (sBattleActiveMons[sBattleAttackerSide][16] & 4) {
                stage = 1;
            }
            if (BattleUtil_IsByteInTerminatedList(sBattleCurrentMoveId, sHighCritMoves)) {
                stage += 2;
            }
            if (Item_GetEffect(sBattleAttackerHeldItem) == 73) {
                stage++;
            }
            break;
        }
        // PORT: rule: critical-hit chance
        chance = PortRule_CriticalChance(sCritStageThresholds[stage], sBattleActiveMons[sBattleAttackerSide][0], sBattleActiveMons[sBattleAttackerSide][16] & 4,
                                         high ? 2 : BattleUtil_IsByteInTerminatedList(sBattleCurrentMoveId, sHighCritMoves) != 0,
                                         Item_GetEffect(sBattleAttackerHeldItem) == 73);
        // PORT: replay steering; the cross-check's roll (src/port/xcheck.c)
        if (Port_XcheckCriticalRoll(Port_ReplaySteer_Roll(REPLAY_STEER_CRITICAL, BattleRng_NextByte(), chance)) < chance) {
            sBattleCritFlag = 1;
            sBattleDisplayCritResult = 1;
        }
    }
}

extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern s8 sBattleCurrentMoveType;
extern s8 sBattleCurrentMovePower;
void BattleDamage_PrepareAttackDefense(void) {
    sBattleCurrentDamage = 0;
    if ((u8)sBattleCurrentMovePower == 0) return;
    if (PortRule_MoveIsPhysical((u8)sBattleCurrentMoveType < 20, sBattleCurrentMoveId)) { // PORT: rule: physical or special
        if (BattleDamage_ShouldUseModifiedStats(0)) {
            sBattleCalcAttackStat = ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_3C;
            sBattleCalcDefenseStat = ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_3E;
            if (((u8 *)sBattleTeams[sBattleDefenderSide])[11] & 16) sBattleCalcDefenseStat <<= 1;
        } else {
            sBattleCalcAttackStat = ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_32;
            sBattleCalcDefenseStat = ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_34;
        }
        PortRule_CriticalStats(0, &sBattleCalcAttackStat, &sBattleCalcDefenseStat); // PORT: rule: critical hits and stat changes
        if (sBattleAttackerHeldItem == 118 && (sBattleActiveMons[sBattleAttackerSide][0] == 104 || sBattleActiveMons[sBattleAttackerSide][0] == 105)) sBattleCalcAttackStat <<= 1;
    } else {
        if (BattleDamage_ShouldUseModifiedStats(1)) {
            sBattleCalcAttackStat = ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_42;
            sBattleCalcDefenseStat = ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_44;
            if (((u8 *)sBattleTeams[sBattleDefenderSide])[11] & 8) sBattleCalcDefenseStat <<= 1;
        } else {
            sBattleCalcAttackStat = ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_38;
            sBattleCalcDefenseStat = ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_3A;
        }
        PortRule_CriticalStats(3, &sBattleCalcAttackStat, &sBattleCalcDefenseStat); // PORT: rule: critical hits and stat changes
        // PORT: rule: Rock types in a sandstorm
        sBattleCalcDefenseStat = PortRule_SandGuards(sBattleCalcDefenseStat, ((u8 *)sBattleContext)[0x9C4], sBattleActiveMons[sBattleDefenderSide][1], sBattleActiveMons[sBattleDefenderSide][2]);
        if (sBattleAttackerHeldItem == 163 && sBattleActiveMons[sBattleAttackerSide][0] == 25) sBattleCalcAttackStat <<= 1;
    }
    if (sBattleCalcAttackStat >= 256 || sBattleCalcDefenseStat >= 256) {
        sBattleCalcAttackStat >>= 2;
        if (sBattleCalcAttackStat == 0) sBattleCalcAttackStat = 1;
        sBattleCalcDefenseStat >>= 2;
        if (sBattleCalcDefenseStat == 0) sBattleCalcDefenseStat = 1;
    }
    if (sBattleDefenderHeldItem == 35 && sBattleActiveMons[sBattleDefenderSide][0] == 132) {
        sBattleCalcDefenseStat = sBattleCalcDefenseStat + (sBattleCalcDefenseStat >> 1);
        if (sBattleCalcDefenseStat >= 256) {
            sBattleCalcAttackStat >>= 1;
            if (sBattleCalcAttackStat == 0) sBattleCalcAttackStat = 1;
            sBattleCalcDefenseStat >>= 1;
        }
    }
    sBattleCalcAttackerLevel = sBattleActivePartyMons[sBattleAttackerSide][29];
}

extern u8 Type_ApplyEffectiveness(s32 *, u8, u8, u8, s32);
extern void BattleDamage_ApplyWeatherModifier(s32 *, u8, u8);
extern s32 BattleMon_HasType(u8 arg0, u8 arg1);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern s8 sBattleCurrentMoveType;
extern u8 sBattleCurrentMoveEffect;
extern u8 sBattleMoveFailed;
void BattleDamage_ApplyTypeAndWeather(void) {
    u8 result;
    if (sBattleCurrentMoveId != 165) {
    if (BattleMon_HasType(sBattleAttackerSide, sBattleCurrentMoveType) != 0) {
            sBattleCurrentDamage += sBattleCurrentDamage >> 1;
            sBattleTypeModifier |= 0x80;
        }
        BattleDamage_ApplyWeatherModifier(&sBattleCurrentDamage, ((u8 *)sBattleContext)[2500], sBattleCurrentMoveType);
        if (sBattleCurrentMoveEffect == 151 && ((u8 *)sBattleContext)[2500] == 1) {
            sBattleCurrentDamage >>= 1;
        }
        result = Type_ApplyEffectiveness(&sBattleCurrentDamage, sBattleCurrentMoveType, sBattleActiveMons[sBattleDefenderSide][1], sBattleActiveMons[sBattleDefenderSide][2], (sBattleActiveMons[sBattleDefenderSide][13] & 8) != 0);
        if (result == 0) sBattleMoveFailed = 1;
        sBattleTypeModifier = (sBattleTypeModifier & 0x80) | result;
    }
}


// Same function as BattleRng_NextByte (undefined_syms.ld); this caller declares the return as
// unsigned short because that type puts the result in a separate temp, which IDO
// colors v1 via `move v1,v0` in both loop delay slots. The callee returns an lbu byte.
extern unsigned short func_84125080_u16();
void BattleDamage_ApplyRandomVariance(void) {
    u8 r;

    if (sBattleCurrentDamage >= 2) {
        r = BattleRng_NextByte();
        while (r < 217) {
            r = BattleRng_NextByte();
        }
        // PORT: a Showdown replay picks the roll that leaves the logged HP (src/port/replay_steer.c)
        sBattleCurrentDamage = Port_ReplaySteer_Active() ? Port_ReplaySteer_Damage(sBattleCurrentDamage, r) : (s32)(sBattleCurrentDamage * r) / 255;
        if (sBattleCurrentDamage == 0) {
            sBattleCurrentDamage++;
        }
    }
}

extern u8 sBattleCurrentMoveEffect; extern u8 sBattleMoveFailed;
void BattleMove_MarkMissed(void) { if (sBattleCurrentMoveEffect != 0x2D) sBattleCurrentDamage = 0; sBattleMoveFailed = 1; }

s32 BattleMove_ConsumeLockOnGuarantee(void)
{
  u8 *temp_v0;
  u8 temp_v1;
  temp_v0 = sBattleActiveMons[sBattleDefenderSide];
  if ((*((u8 *) (((u8 *) temp_v0) + 0x11))) & 0x20)
  {
    *((u8 *) (((u8 *) temp_v0) + 0x11)) = (u8) ((*((u8 *) (((u8 *) temp_v0) + 0x11))) & 0xFFDF);
    if (((*((u8 *) (((u8 *) sBattleActiveMons[sBattleDefenderSide]) + 0xF))) & 0x40) && (((sBattleCurrentMoveId == 0x59) || (sBattleCurrentMoveId == 0x5A)) || (sBattleCurrentMoveId == 0xDE)))
    {
      return 0;
    }
    return 1;
  }
  return 0;
}

extern u8 sBattleDefenderSide;
s32 BattleMove_IsBlockedBySemiInvulnerable(void) {
    s32 state;
    state = sBattleActiveMons[sBattleDefenderSide][0xF];
    if ((state & 0x60) == 0) {
        return 0;
    }
    if (state & 0x40) {
        if (sBattleCurrentMoveId == 0x10 || sBattleCurrentMoveId == 0x12 || sBattleCurrentMoveId == 0x57 || sBattleCurrentMoveId == 0xEF) {
            return 0;
        }
        return 1;
    }
    if (sBattleCurrentMoveId == 0x59 || sBattleCurrentMoveId == 0x5A || sBattleCurrentMoveId == 0xDE) {
        return 0;
    }
    return 1;
}


s32 BattleMove_IsThunderInRain(void) {
    if ((sBattleCurrentMoveId == 0x57) && ((*(u8 *)((u8 *)(sBattleContext) + (0x9C4))) == 1)) {
        return 1;
    }
    return 0;
}

extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleMove_ApplyAccuracyModifiers(void) {
    u8 *temp_v0;
    temp_v0 = sBattleActiveMons[sBattleDefenderSide];
    if (!(temp_v0[0xD] & 8)) {
        Battle_ApplyAccuracyEvasionStages(&sBattleCurrentMoveAccuracy, sBattleActiveMons[sBattleAttackerSide][0x23], temp_v0[0x24]);
    }
}

extern u8 Item_GetEffect(u8);
extern u8 Item_GetEffectParam(u8);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleCurrentMoveEffect;
void BattleMove_CheckHitAccuracy(void) {
    unsigned short value;
    s32 sureHit; // PORT
    if (PortCheat_ForceMiss(sBattleAttackerSide, sBattleDefenderSide)) { BattleMove_MarkMissed(); return; } // PORT: cheat Opponent never hits (cheats_battle.c)
    if ((sBattleCurrentMoveEffect == 8 && !(sBattleActivePartyMons[sBattleDefenderSide][0x24] & 7)) || (sBattleActiveMons[sBattleDefenderSide][0xD] & 4) || ((sBattleActiveMons[sBattleDefenderSide][0x10] & 0x10) && (sBattleCurrentMoveEffect == 3 || sBattleCurrentMoveEffect == 8))) { BattleMove_MarkMissed(); return; }
    if (BattleMove_ConsumeLockOnGuarantee() != 0) return;
    if (BattleMove_IsBlockedBySemiInvulnerable() != 0) { BattleMove_MarkMissed(); return; }
    if (BattleMove_IsThunderInRain() != 0 || (sBattleActiveMons[sBattleAttackerSide][0x10] & 1) || sBattleCurrentMoveEffect == 0x11 || sBattleDemoTeamsGenerated != 0) return;
    if (PortRule_TrapGoesOn(sBattleAttackerSide, sBattleCurrentMoveEffect)) return; // PORT: rule: Wrap and similar moves
    BattleMove_ApplyAccuracyModifiers();
    // PORT: a move of 100% accuracy the stages leave sure to hit (Bright Powder's cut comes next): a miss now tells the
    // viewer the target holds it (Port_EnhSureHitMissed, src/port/enhancements/battle_cards.c)
    sureHit = sBattleCurrentMoveAccuracy == 0xFF && Move_GetAccuracy(sBattleCurrentMoveId) == 0xFF;
    if (Item_GetEffect(sBattleDefenderHeldItem) == 0x4D) { value = Item_GetEffectParam(sBattleDefenderHeldItem); if (sBattleCurrentMoveAccuracy >= value) sBattleCurrentMoveAccuracy -= value; else sBattleCurrentMoveAccuracy = 0; }
    // PORT: the accuracy roll goes through the cross-check hook (PORT_XCHECK_HIT: every move hits; ares_ref's ARES_REF_HIT)
    if (PortCheat_SureHit(sBattleAttackerSide)) return; // PORT: cheat Your moves never miss (cheats_battle.c)
    if ((sBattleCurrentMoveAccuracy != 0xFF || PortRule_SureMovesMiss()) && // PORT: rule: moves with 100% accuracy
        Port_XcheckAccuracyRoll(Port_ReplaySteer_Roll(REPLAY_STEER_HIT, BattleRng_NextByte(), sBattleCurrentMoveAccuracy)) >= sBattleCurrentMoveAccuracy) {
        BattleMove_MarkMissed();
        if (sureHit && !PortRule_SureMovesMiss()) Port_EnhSureHitMissed(sBattleAttackerSide, sBattleDefenderSide, sBattleDefenderHeldItem); // PORT: Bright Powder worked it
    }
}

void BattleEffect_HandleMoveFailure(void) {
    if (sBattleMoveFailed != 0) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        if ((sBattleTypeModifier & 0x7F) == 0) {
            BattleSnapshot_AppendCurrentText(102);
            PortGlcExtra_AfterHit(1); // PORT: Earl
        } else if (sBattleCurrentMoveEffect == 148) {
            BattleSnapshot_AppendCurrentText(129);
            if (sBattleActiveMons[sBattleDefenderSide][13] & 0x4) BattleSnapshot_AppendCurrentText(182);
            else BattleSnapshot_AppendCurrentText(181);
        } else if (sBattleCritFlag != 255) {
            if (sBattleActiveMons[sBattleDefenderSide][13] & 0x4) BattleSnapshot_AppendCurrentText(86);
            else BattleSnapshot_AppendCurrentText(85);
        } else {
            BattleSnapshot_AppendCurrentText(191);
        }
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
        sBattleCritFlag = 0;
        if (sBattleCurrentMoveEffect == 45 && (sBattleTypeModifier & 0x7F)) {
            sBattleCurrentDamage >>= 3;
            if (sBattleCurrentDamage == 0) sBattleCurrentDamage = 1;
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(38);
            if (((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 < sBattleCurrentDamage) sBattleCurrentDamage = ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26;
            BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, (s16)-BattleMon_DeductHp(sBattleAttackerSide, (u16)sBattleCurrentDamage), 2);
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 20);
            BattleSnapshot_AdvanceWriteSlot();
        }
        if (sBattleCurrentMoveId == 251) {
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 40);
            BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
            sBattleActiveMons[sBattleAttackerSide][15] &= 0xFFFB;
        }
        BattleCommand_TerminateStream();
    }
}

extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern void BattleCommand_SeekForwardToOpcode(u8);
void BattleEffect_AccumulateBideDamage(void) {
    u8 *temp_v0;

    temp_v0 = sBattleActiveMons[sBattleDefenderSide];
    if (!((*(u8 *)((u8 *)temp_v0 + 0x10)) & 0x10)) {
        *(s32 *)((u8 *)temp_v0 + 0x4C) += sBattleCurrentDamage;
        temp_v0 = sBattleActiveMons[sBattleDefenderSide];
        if ((u32)(*(s32 *)((u8 *)temp_v0 + 0x4C)) >= 0x10000U) {
            *(s32 *)((u8 *)temp_v0 + 0x4C) = 0xFFFF;
        }
    }
}

extern void BattleCommand_FalseSwipe(void);
extern u8 Item_GetEffect(u8);
extern u8 Item_GetEffectParam(u8);
extern u8 sBattleDefenderSide;
void BattleDamage_ApplyDamageToTarget(void) {
    u8 chance;

    sBattleSurvivalTrigger = 0;
    if (sBattleActiveMons[sBattleDefenderSide][0xD] & 0x20) {
        BattleCommand_FalseSwipe();
        if (sBattleLethalDamageClamped == 1) {
            sBattleSurvivalTrigger = 1;
        }
    } else if (Item_GetEffect(sBattleDefenderHeldItem) == 0x4F) {
        chance = Item_GetEffectParam(sBattleDefenderHeldItem);
        if (Port_ReplaySteer_Roll(REPLAY_STEER_FOCUS_BAND, BattleRng_NextByte(), chance) < chance) { // PORT: replay steering
            BattleCommand_FalseSwipe();
            if (sBattleLethalDamageClamped == 1) {
                sBattleSurvivalTrigger = 2;
            }
        }
    }
    BattleEffect_AccumulateBideDamage();
    if (sBattleCurrentDamage != 0) {
        sBattleSubstituteHitState = 0;
        if (sBattleActiveMons[sBattleDefenderSide][0x10] & 0x10) {
            sBattleSubstituteHitState = 1;
            if (sBattleCurrentDamage >= ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_46) {
                sBattleActiveMons[sBattleDefenderSide][0x10] &= ~0x10;
                ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_46 = 0;
                sBattleSubstituteHitState = 2;
            } else {
                ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_46 -= sBattleCurrentDamage;
            }
            sBattleCurrentDamage = 0;
        } else {
            if (((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_26 < sBattleCurrentDamage) {
                sBattleCurrentDamage = ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_26;
            }
            if (PortCheat_ShieldDamage(sBattleDefenderSide, sBattleCurrentDamage)) { // PORT: cheat Infinite HP (cheats_battle.c)
                sBattleCurrentDamage = 0;
            }
            ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_26 -= sBattleCurrentDamage;
        }
        sBattleLastAppliedDamage = sBattleCurrentDamage;
    }
}

extern u8 sBattleCritFlag;


void BattleDamage_ResetCritFlag(void) {
    switch (sBattleCritFlag) {
    case 0:
        return;
    case 1:
        break;
    case 2:
        break;
    }
    sBattleCritFlag = 0;
}

/* mkdraft:BattleDamage_CacheEffectiveness begin */
extern u8 sBattleDisplayEffectiveness;


void BattleDamage_CacheEffectiveness(void) {
    s32 c, v;
    // FAKE: c is always 0, so uopt deletes the branch but keeps its join label
    // before the jr. as1 declines to move the store into the delay slot across
    // that label, which is what leaves the trailing nop. Without it: score 325.
    c = sBattleTypeModifier & 0;
    v = sBattleTypeModifier & 0x7F;
    if (c) {
    } else {
        sBattleDisplayEffectiveness = v;
    }
}
/* mkdraft:BattleDamage_CacheEffectiveness end */

// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleEffect_CheckTargetFaintAndDestinyBond(void) {
    s16 *status = &D_841951EC;
    *status = 0;
    if (((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_26 <= 0) {
        if (sBattleActiveMons[sBattleDefenderSide][0x11] & 0x40) {
            if (((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 > 0) {
                func_8004C54C(0x1A, sBattleActivePartyMons[sBattleAttackerSide] + 0x34);
                func_8004C54C(0x1C, sBattleActivePartyMons[sBattleDefenderSide] + 0x34);
                BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, -(s32)((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26, 2);
                BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
                BattleSnapshot_AppendCurrentText(0x83);
                BattleSnapshot_BuildDestinyBondKoHeader(sBattleAttackerSide);
                BattleSnapshot_AdvanceWriteSlot();
            }
            ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 = 0;
        }
        if (sBattleCurrentMoveId == 0xFB) {
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x28);
            BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
        }
        BattleCommand_TerminateStream();
    }
}

extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
void BattleEffect_BuildTargetRage(void) {
    if (sBattleMoveFailed == 0) {
        u8 *ptr = sBattleActiveMons[sBattleDefenderSide];
        if (ptr[0x10] & 0x40) {
            if (ptr[0x1D] < 0xFF) {
                if (!PortRule_RageRaisesAttack(sBattleDefenderSide)) // PORT: rule: Rage
                ptr[0x1D]++;
                BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
                BattleSnapshot_AppendCurrentText(0x43);
                BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 0x41);
                BattleSnapshot_AdvanceWriteSlot();
            }
        }
    }
}

extern s32 BattleItem_TryCureMajorStatus(u8);
extern void BattleSnapshot_SetPrevSideStatus(u8, u16, u16);
extern void BattleSnapshot_AppendPrevText(u16 arg0);
extern s32 BattleSnapshot_TryQueuePrevDialogue(u8 arg0, s16 arg1, u16 arg2, u8 arg3, u8 arg4);
extern void BattleSnapshot_SetPrevTextMeta(u8 arg0, s16 arg1);
void BattleEffect_ApplySecondaryPoison(void) {
    if ((sBattleActiveMons[sBattleDefenderSide][16] & 0x10) != 0) {
        return;
    }
    if (sBattleActivePartyMons[sBattleDefenderSide][36] != 0) {
        return;
    }
    if (PortRule_StatusMatchup(sBattleTypeModifier & 0x7F) == 0) { // PORT: rule: types that avoid a status
        return;
    }
    if (BattleMon_HasType(sBattleDefenderSide, 3) != 0) {
        return;
    }
    if (Item_GetEffect(sBattleDefenderHeldItem) == 20) {
        return;
    }
    if (sBattleSecondaryEffectBlocked != 0) {
        return;
    }
    if ((((u8 *)sBattleTeams[sBattleDefenderSide])[11] & 0x4) != 0) {
        return;
    }
    sBattleActivePartyMons[sBattleDefenderSide][36] |= 0x8;
    PortRule_Poisoned(sBattleDefenderSide, 0); // PORT: rule: Toxic after switching
    BattleSnapshot_SetPrevSideStatus(sBattleDefenderSide, 0xFFFF, 0x8);
    BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
    BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
    BattleSnapshot_SetPrevTextMeta(sBattleDefenderSide, -1);
    BattleSnapshot_AppendPrevText(148);
    if (BattleSnapshot_TryQueuePrevDialogue(sBattleAttackerSide, -2, 60, 6, 2) == 0) {
        BattleSnapshot_TryQueuePrevDialogue(sBattleDefenderSide, -2, 60, 5, 2);
    }
    BattleItem_TryCureMajorStatus(sBattleDefenderSide);
}

extern u8 Item_GetEffect(u8);
extern void BattleSnapshot_BuildTargetMissHeader(u8 arg0, u8 arg1);
extern s32 BattleItem_TryCureMajorStatus(u8 arg0);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8, s16, u16, u8, u8);
extern void BattleDialogue_ArmEvent(u8, u8);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideStatus(u8, s16, u16);
extern void * BattleCom_GetMonTrackedRecord(u8, u8);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
void BattleEffect_ApplySleep(void) {
    u8 choice;
    u8 next;

    if (Item_GetEffect(sBattleDefenderHeldItem) == 23) {
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(71);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    }
    if (sBattleActivePartyMons[sBattleDefenderSide][36] & 7) {
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(32);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    }
    // PORT: Sleep Clause: BattleParty_HasAliveMonWithStatus(sBattleDefenderSide, 7), which can leave out Pokémon asleep from Rest (sleep_clause.c)
    if (sBattleActivePartyMons[sBattleDefenderSide][36] || Port_SleepClause_Blocks(sBattleDefenderSide) ||
        (sBattleActiveMons[sBattleDefenderSide][16] & 0x10)) {
        BattleSnapshot_QueueMoveNoEffect(sBattleAttackerSide, sBattleDefenderSide, 0);
        return;
    }
    if (sBattleMoveFailed) {
        BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
        return;
    }
    for (;;) {
        choice = BattleRng_NextByte() & 7;
        next = choice;
        if (choice == 1) {
            next = BattleRng_NextByte() & 7;
        }
        if (next > 0 && next < 4) break;
    }
    sBattleActivePartyMons[sBattleDefenderSide][36] = PortRule_SleepCounter(next + 1); // PORT: rule: length of sleep
    Port_SleepClause_MoveSleep(sBattleDefenderSide); // PORT: this sleep counts for the Sleep Clause (sleep_clause.c)
    BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
    BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
    BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
    BattleSnapshot_AppendCurrentText(167);
    if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -2, 60, 6, 1) == 0)
        BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 5, 1);
    BattleSnapshot_SetCurrentSideStatus(sBattleDefenderSide, -1, 7);
    BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 12);
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    if (sBattleCurrentMoveId == 142) BattleSnapshot_SetCurrentHitResult(5);
    BattleSnapshot_AdvanceWriteSlot();
    if (!BattleItem_TryCureMajorStatus(sBattleDefenderSide)) BattleMove_ClearMultiTurnState(sBattleDefenderSide);
    ((u8 *)BattleCom_GetMonTrackedRecord(sBattleDefenderSide, ((u8 *)sBattleTeams[sBattleDefenderSide])[10]))[13] = 0;
}

extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
void BattleEffect_ApplyHpDrain(void) {
    u16 amount;

    amount = sBattleCurrentDamage >> 1;
    if (amount == 0) {
        amount++;
    }
    if (((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 + amount > ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_28) {
        amount = ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_28 - ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26;
    }
    ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 += amount;
    BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, amount, 1);
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(0xAF);
    switch (sBattleCurrentMoveId) {
        case 0x8D:
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x51);
            break;
        case 0x47:
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x54);
            break;
        case 0x48:
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x52);
            break;
        case 0xCA:
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x53);
            break;
        default:
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x4A);
            break;
    }
    BattleSnapshot_AdvanceWriteSlot();
}

extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
void BattleEffect_ApplyDreamEaterDrain(void) {
    u16 delta = (u16)(sBattleCurrentDamage >> 1);
    u16 old_value = ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26;
    u16 limit = ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_28;
    if (limit < old_value + delta) { delta = limit - old_value; }
    ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 = old_value + delta;
    BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, (s16)delta, 1);
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(0xBE);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x4A);
    BattleSnapshot_AdvanceWriteSlot();
}

extern s8 sBattleCurrentMoveType;
void BattleEffect_ApplySecondaryBurn(void) {
    if ((sBattleActiveMons[sBattleDefenderSide][16] & 0x10) == 0) {
        if (sBattleActivePartyMons[sBattleDefenderSide][36] != 0) {
            if ((sBattleActivePartyMons[sBattleDefenderSide][36] & 0x20) != 0) {
                BattleSnapshot_SetPrevSideStatus(sBattleDefenderSide, 0xFFFF, 0);
                BattleSnapshot_SetPrevTextMeta(sBattleDefenderSide, -1);
                BattleSnapshot_AppendPrevText(119);
                BattleSnapshot_BuildPrevHeader(sBattleDefenderSide, 15);
                sBattleActivePartyMons[sBattleDefenderSide][36] = 0;
            }
        } else {
            if (PortRule_StatusMatchup(sBattleTypeModifier & 0x7F) != 0 && // PORT: rule: types that avoid a status
                ((u8)sBattleCurrentMoveType == 0 || BattleMon_HasType(sBattleDefenderSide, (u8)sBattleCurrentMoveType) == 0) &&
                Item_GetEffect(sBattleDefenderHeldItem) != 21 &&
                sBattleSecondaryEffectBlocked == 0 &&
                (((u8 *)sBattleTeams[sBattleDefenderSide])[11] & 0x4) == 0) {
                ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_3C >>= 1;
                sBattleActivePartyMons[sBattleDefenderSide][36] |= 0x10;
                BattleSnapshot_SetPrevSideStatus(sBattleDefenderSide, 0xFFFF, 0x10);
                BattleSnapshot_SetPrevTextMeta(sBattleDefenderSide, -1);
                BattleSnapshot_AppendPrevText(188);
                BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
                BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
                if (BattleSnapshot_TryQueuePrevDialogue(sBattleAttackerSide, -2, 60, 6, 4) == 0) {
                    BattleSnapshot_TryQueuePrevDialogue(sBattleDefenderSide, -2, 60, 5, 4);
                }
                BattleItem_TryCureMajorStatus(sBattleDefenderSide);
            }
        }
    }
}

extern void BattleSnapshot_ClearCurrentSideFlags(u8, u8);
extern void BattleSnapshot_BuildBookmarkedHeader(u8, u8, u8);
void BattleEffect_ApplySecondaryFreeze(void) {
    u16 saved;

    if ((sBattleActiveMons[sBattleDefenderSide][0x10] & 0x10) != 0) {
        return;
    }
    if (sBattleActivePartyMons[sBattleDefenderSide][0x24] != 0) {
        return;
    }
    if (PortRule_StatusMatchup(sBattleTypeModifier & 0x7F) == 0) { // PORT: rule: types that avoid a status
        return;
    }
    if (((u8 *)sBattleContext)[0x9C4] == 2) {
        return;
    }
    if ((u8)sBattleCurrentMoveType != 0 && BattleMon_HasType(sBattleDefenderSide, (u8)sBattleCurrentMoveType) != 0) {
        return;
    }
    if (Item_GetEffect(sBattleDefenderHeldItem) == 22) {
        return;
    }
    if (sBattleSecondaryEffectBlocked != 0) {
        return;
    }
    if (BattleParty_HasAliveMonWithStatus(sBattleDefenderSide, 0x20) != 0) {
        return;
    }
    if (((u8 *)sBattleTeams[sBattleDefenderSide])[0xB] & 4) {
        return;
    }
    sBattleActivePartyMons[sBattleDefenderSide][0x24] |= 0x20;
    BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
    BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
    if (sBattleSubstituteHitState == 2) {
        BattleSnapshot_SetCurrentSideStatus(sBattleDefenderSide, -1, 0x20);
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(65);
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 59);
        BattleSnapshot_ClearCurrentSideFlags(sBattleDefenderSide, 6);
        if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -2, 60, 6, 5) == 0) {
            BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 5, 5);
        }
        BattleSnapshot_AdvanceWriteSlot();
    } else {
        BattleSnapshot_SetPrevSideStatus(sBattleDefenderSide, 65535, 0x20);
        BattleSnapshot_SetPrevTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendPrevText(65);
        BattleSnapshot_BuildPrevHeader(sBattleDefenderSide, 14);
        if (BattleSnapshot_TryQueuePrevDialogue(sBattleAttackerSide, -2, 60, 6, 5) == 0) {
            BattleSnapshot_TryQueuePrevDialogue(sBattleDefenderSide, -2, 60, 5, 5);
        }
    }
    if (BattleItem_TryCureMajorStatus(sBattleDefenderSide) == 0) {
        sBattleActiveMons[sBattleDefenderSide][0xD] &= ~0x20;
        sBattleActiveMons[sBattleDefenderSide][0xF] &= ~0x13;
        sBattleActiveMons[sBattleDefenderSide][0x18] = 0;
        if (sBattleActiveMons[sBattleDefenderSide][3] == 19 || sBattleActiveMons[sBattleDefenderSide][3] == 91) {
            sBattleActiveMons[sBattleDefenderSide][0xF] &= ~0x60;
        }
        sBattleActiveMons[sBattleDefenderSide][0x10] &= ~0x20;
        sBattleActiveMons[sBattleDefenderSide][0x28] = 1;
    }
    if (sBattleSubstituteHitState == 2 && (sBattleActiveMons[sBattleDefenderSide][3] == 19 || sBattleActiveMons[sBattleDefenderSide][3] == 91)) {
        saved = sBattleActivePartyMons[sBattleDefenderSide][0x24];
        sBattleActivePartyMons[sBattleDefenderSide][0x24] = 0;
        BattleSnapshot_BuildBookmarkedHeader(3, sBattleDefenderSide, 39);
        sBattleActivePartyMons[sBattleDefenderSide][0x24] = saved;
    }
}

void BattleEffect_ApplySecondaryParalyze(void) {
    if ((sBattleActiveMons[sBattleDefenderSide][16] & 0x10) == 0 &&
        sBattleActivePartyMons[sBattleDefenderSide][36] == 0 &&
        PortRule_ParalysisMatchup(sBattleTypeModifier & 0x7F) != 0 && // PORT: rule: types that avoid a status
        Item_GetEffect(sBattleDefenderHeldItem) != 24 &&
        sBattleSecondaryEffectBlocked == 0 &&
        (((u8 *)sBattleTeams[sBattleDefenderSide])[11] & 0x4) == 0) {
        sBattleActivePartyMons[sBattleDefenderSide][36] |= 0x40;
        BattleSnapshot_SetPrevSideStatus(sBattleDefenderSide, 0xFFFF, 0x40);
        BattleSnapshot_SetPrevTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendPrevText(108);
        BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
        BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
        if (BattleSnapshot_TryQueuePrevDialogue(sBattleAttackerSide, -2, 60, 6, 6) == 0) {
            BattleSnapshot_TryQueuePrevDialogue(sBattleDefenderSide, -2, 60, 5, 6);
        }
        ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_40 >>= PortRule_ParalysisShift(2); // PORT: rule: Speed under paralysis
        BattleItem_TryCureMajorStatus(sBattleDefenderSide);
    }
}

extern u8 sBattleAttackerSide;
extern void BattleSnapshot_SetCurrentSideChange(u8, s16, s16, u8);
extern void BattleSnapshot_SetCurrentSideStatus(u8, s16, u16);
void BattleEffect_ApplyBoomSelfKo(void) {
    BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, (s16)(-*(u16 *)((u8 *)(sBattleActivePartyMons[sBattleAttackerSide]) + 0x26)), 3);
    BattleSnapshot_SetCurrentSideStatus(sBattleAttackerSide, -1, 0);
    *(u8 *)((u8 *)(sBattleActivePartyMons[sBattleAttackerSide]) + 0x24) = 0;
    *(u16 *)((u8 *)(sBattleActivePartyMons[sBattleAttackerSide]) + 0x26) = 0;
    sBattleActiveMons[sBattleAttackerSide][0x10] &= 0xFF7F;
    sBattleActiveMons[sBattleAttackerSide][0x11] &= 0xFFBF;
}

extern void Battle_LoadMoveCommandStream(u8);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleEffect_ApplyMirrorMove(void) {
    u8 a2;

    sBattleActiveMons[sBattleAttackerSide][0x26] = 0;
    sBattleActiveMons[sBattleAttackerSide][0x27] = 0;

    a2 = sBattleActiveMons[sBattleDefenderSide][0x26];

    if (a2 == 0 || a2 == sBattleActiveMons[sBattleAttackerSide][5] || a2 == sBattleActiveMons[sBattleAttackerSide][6] || a2 == sBattleActiveMons[sBattleAttackerSide][7] || a2 == sBattleActiveMons[sBattleAttackerSide][8]) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x8C);
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
        BattleCommand_TerminateStream();
    } else {
        ((u8 *)sBattleTeams[sBattleAttackerSide])[0] = 0xFF;
        ((u8 *)sBattleTeams[sBattleAttackerSide])[1] = a2;
        Battle_LoadMoveCommandStream(a2);
        BattleCommand_RestartForCalledMove();
    }
}
void func_84129B60_padding1(void) {}

extern u8 sBattleAttackerSide;
s32 BattleEffect_IsValidConversionMoveSlot(u8 arg0) {
    u8 value;
    value = sBattleActiveMons[sBattleAttackerSide][arg0 + 5];
    if (value == 0) {
        return 0;
    }
    value = Move_GetType(value);
    if (value == 0x13) {
        return 0;
    }
    if (value == sBattleActiveMons[sBattleAttackerSide][1]) {
        return 0;
    }
    if (value == sBattleActiveMons[sBattleAttackerSide][2]) {
        return 0;
    }
    return 1;
}

s32 BattleEffect_HasValidConversionMove(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (BattleEffect_IsValidConversionMoveSlot((u8) i) != 0) {
            return 1;
        }
    }
    return 0;
}

char *Type_GetName(u8);
// PORT: func_8004C54C is declared in port_types.h
extern s32 BattleEffect_IsValidConversionMoveSlot(u8);
extern void BattleSnapshot_AppendPrevText(u16);
extern void BattleSnapshot_SetPrevTextMeta(u8, s16);
extern u8 sBattleAttackerSide;
void BattleEffect_ApplyConversion(void) {
    u8 var;

    if (BattleEffect_HasValidConversionMove() != 0) {
        do {
            var = BattleRng_NextByte() & 3;
        } while (BattleEffect_IsValidConversionMoveSlot(var) == 0);

        var = Move_GetType(sBattleActiveMons[sBattleAttackerSide][var + 5]);
        sBattleActiveMons[sBattleAttackerSide][1] = var;
        sBattleActiveMons[sBattleAttackerSide][2] = var;
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        func_8004C54C(0x2F, Type_GetName(var));
        BattleSnapshot_AppendPrevText(0x3C);
    } else {
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendPrevText(0xB5);
    }
}

extern u8 sBattleAttackerSide, sBattleDefenderSide;
// Resets all seven stat stages (bytes 0x1E-0x24, 7 = neutral; BattleStats_CanModifyStage bounds them to
// 1-13) of both active Pokemon, then has BattleStats_RecalculateSideStats recompute the five stats at 0x3C
// from those stages.
void BattleEffect_ApplyHaze(void) {
    s32 i;

    for (i = 0; i < 7; i++) {
        sBattleActiveMons[sBattleAttackerSide][i + 0x1E] = 7;
        sBattleActiveMons[sBattleDefenderSide][i + 0x1E] = 7;
    }
    PortRule_HazeClears(sBattleAttackerSide, sBattleDefenderSide); // PORT: rule: Haze
    BattleStats_RecalculateSideStats(sBattleAttackerSide);
    BattleStats_RecalculateSideStats(sBattleDefenderSide);
    BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendPrevText(104);
}

extern void BattleCommand_SeekForwardToOpcode(u8 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern s8 sBattleCurrentMovePower;
extern u8 sBattleMoveFailed;
void BattleEffect_UpdateOrUnleashBide(void) {
    if (sBattleActiveMons[sBattleAttackerSide][0xF] & 1) {
        sBattleActiveMons[sBattleAttackerSide][0x12]--;
        if (sBattleActiveMons[sBattleAttackerSide][0x12] > 0) {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(0x35);
            BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
            BattleSnapshot_AdvanceWriteSlot();
            BattleCommand_TerminateStream();
        } else {
            sBattleActiveMons[sBattleAttackerSide][0xF] &= ~1;
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(0x36);
            *(u8 *)&sBattleCurrentMovePower = 1;
            sBattleCurrentDamage = ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_4C * 2;
            ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_4C = 0;
            sBattleActiveMons[sBattleAttackerSide][0x29] = 0;
            sBattleCurrentMoveId = 0x75;
            if (sBattleCurrentDamage >= 0x10000) {
                sBattleCurrentDamage = 0xFFFF;
            }
            if (sBattleCurrentDamage == 0) {
                sBattleMoveFailed = 1;
            }
            BattleCommand_SeekForwardToOpcode(0x1B);
        }
    }
}

void BattleEffect_StartBide(void) {
    u8 *temp_v0;

    ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_0F |= 1;
    ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_4C = 0;
    ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_12 = (BattleRng_NextByte() & 1) + 2;
    BattleCommand_TerminateStream();
}

s32 BattleParty_HasSwitchableMon(u8);

s32 BattleEffect_CanForceSwitchOut(u8 arg0) {
    s32 var_a0;

    var_a0 = BattleTurn_IsActingFirst() == 0;
    if (var_a0 != 0) {
        var_a0 = BattleParty_HasSwitchableMon(arg0) != 0;
    }
    return var_a0;
}

s32 BattleEffect_IsInvalidForceSwitchSlot(u8 arg0,u8 arg1){s32 result=arg1;u8 *ptr=sBattleTeams[arg0];u8 *record=ptr;record+=(u32)arg1*0x58;if(result==ptr[0xA])return 1;if(result>=ptr[8])return 1;if(*(u16 *)(record+0x3E)==0)return 1;if(ptr[0x12]!=0){if(ptr[0xA]<ptr[3]){if(result<ptr[3])return 1;}else if(result>=ptr[3])return 1;}return 0;}

extern s32 BattleEffect_IsInvalidForceSwitchSlot(u8, u8);
// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_QueueTargetMoveFailed(u8 arg0);
extern void Battle_ApplySpikesDamage(u8 arg0);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
void BattleEffect_ForceSwitchOut(void) {
    if (BattleEffect_CanForceSwitchOut(sBattleDefenderSide) != 0) {
        if (sBattleMoveFailed != 0) BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
        else {
            u8 value; do { value = Port_ReplaySteer_Pick(REPLAY_STEER_DRAG, BattleRng_NextByte() & 7); /* PORT: replay steering */ } while (BattleEffect_IsInvalidForceSwitchSlot(sBattleDefenderSide, value) != 0);
            BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId); BattleSnapshot_AdvanceWriteSlot(); Battle_ApplyForcedSwitchIn(sBattleDefenderSide, value); BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
            func_8004C54C(0x1C, sBattleActivePartyMons[sBattleDefenderSide] + 0x34); BattleSnapshot_AppendCurrentText(0x45);
            if (sBattleActivePartyMons[sBattleDefenderSide][0x24] & 7) BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 0x2F); else if (sBattleActivePartyMons[sBattleDefenderSide][0x24] & 0x20) BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 0x2E); else BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 0x2D);
            BattleSnapshot_AdvanceWriteSlot(); Battle_ApplySpikesDamage(sBattleDefenderSide);
        }
    } else BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
}

extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleCurrentMoveEffect;
void BattleEffect_AdvanceMultiHitLoop(void) {
    u8 choice;
    u8 timer;
    if (sBattleActiveMons[sBattleAttackerSide][0xF] & 4) {
        sBattleActiveMons[sBattleAttackerSide][0x12]--;
        if (sBattleActiveMons[sBattleAttackerSide][0x12] != 0) goto update;
        sBattleActiveMons[sBattleAttackerSide][0xF] &= ~4;
        ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_4C = 0;
        if (sBattleCurrentMoveId == 0xFB) {
            BattleSnapshot_SetPrevAnimParams(0, 0);
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x28);
            BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
        }
        return;
    }
    sBattleActiveMons[sBattleAttackerSide][0xF] |= 4;
    switch (sBattleCurrentMoveEffect) {
    case 0x2C:
    case 0x4D:
        sBattleActiveMons[sBattleAttackerSide][0x12] = 1;
        ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_4C = 2;
        break;
    case 0x68:
        do { choice = BattleRng_NextByte() & 3; } while (choice == 0);
        choice = (u8)(PortRule_TripleKickHits(choice) - 1); // PORT: rule: moves' numbers
        if (choice > 0) {
            sBattleActiveMons[sBattleAttackerSide][0x12] = choice;
            choice = (u8)(choice + 1);
            ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_4C = choice;
        } else {
            sBattleActiveMons[sBattleAttackerSide][0xF] &= ~4;
            ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_4C = 1;
            BattleSnapshot_SetBookmarkedAnimParams(1, 0, 0);
            return;
        }
        break;
    case 0x9A:
        if (((u8 *)sBattleTeams[sBattleAttackerSide])[8] < 2) {
            sBattleActiveMons[sBattleAttackerSide][0xF] &= ~4;
            BattleSnapshot_SetPrevAnimParams(0, 0);
            BattleCommand_BeatUpFailText();
            BattleCommand_TerminateStream();
            return;
        }
        sBattleActiveMons[sBattleAttackerSide][0x12] = ((u8 *)sBattleTeams[sBattleAttackerSide])[8] - 1;
        ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_4C = ((u8 *)sBattleTeams[sBattleAttackerSide])[9];
        break;
    default:
        choice = BattleRng_NextByte() & 3;
        if (choice >= 2) choice = BattleRng_NextByte() & 3;
        choice = PortRule_Hits(choice); // PORT: rule: moves' numbers
        choice = Port_ReplaySteer_Pick(REPLAY_STEER_HITS, choice); // PORT: replay steering
        choice += 1;
        sBattleActiveMons[sBattleAttackerSide][0x12] = choice;
        choice = (u8)(choice + 1);
        ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_4C = choice;
    }
update:
    BattleCommand_SeekBackwardToOpcode(3);
}

void BattleEffect_ApplyFlinch(void) {
    if (!(((u8 *)sBattleActiveMons[sBattleDefenderSide])[0x10] & 0x10) &&
        !(((u8 *)sBattleActivePartyMons[sBattleDefenderSide])[0x24] & 0x27) &&
        (BattleTurn_IsActingFirst() != 0) &&
        (sBattleSecondaryEffectBlocked == 0)) {
        ((u8 *)sBattleActiveMons[sBattleDefenderSide])[0xF] |= 8;
        ((u8 *)sBattleActiveMons[sBattleDefenderSide])[0x10] &= 0xFFDF;
    }
}

extern u8 Move_GetAccuracy(u8);
void BattleEffect_ApplyOneHitKo(void) {
    sBattleCurrentDamage = 0;
    if (!(sBattleTypeModifier & 0x7F) || sBattleActivePartyMons[sBattleAttackerSide][29] < sBattleActivePartyMons[sBattleDefenderSide][29]) {
        sBattleCritFlag = 255;
        sBattleDisplayCritResult = 255;
        sBattleMoveFailed = 1;
    } else {
        u16 result = Move_GetAccuracy(sBattleCurrentMoveId);
        result += (sBattleActivePartyMons[sBattleAttackerSide][29] - sBattleActivePartyMons[sBattleDefenderSide][29]) * 2;
        if (result >= 256) {
            result = 255;
        }
        sBattleCurrentMoveAccuracy = result;
        BattleMove_CheckHitAccuracy();
        if (sBattleMoveFailed == 0) {
            sBattleCurrentDamage = 65535;
            sBattleCritFlag = 2;
            sBattleDisplayCritResult = 2;
        }
    }
}

extern s32 BattleParty_CountActiveSideAlive(u8 arg0);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleEffect_ApplyRecoilDamage(void) {
    s32 amount;
    s32 value;
    if (PortRule_RecoilTaken(BattleParty_CountActiveSideAlive(sBattleDefenderSide))) { // PORT: rule: recoil on the winning hit, was > 0
        amount = PortRule_Recoil(sBattleCurrentDamage >> 2, sBattleCurrentDamage, ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_28); // PORT: rule: moves' numbers
        if (amount == 0) amount++;
        value = ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26;
        if (value < amount) amount = value;
        PortRule_LosesHp(sBattleAttackerSide, amount >= value); // PORT: rule: both last Pokémon faint
        ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 = value - amount;
        BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, (s16)(-amount), 2);
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x38);
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x14);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern void BattleSnapshot_AppendPrevText(u16);
extern void BattleSnapshot_SetPrevTextMeta(u8, s16);
extern u8 sBattleAttackerSide;
void BattleEffect_ApplyMist(void) {
    u8 *ptr = sBattleActiveMons[sBattleAttackerSide];
    if (ptr[0x10] & 2) {
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendPrevText(0xB5);
    } else {
        ptr[0x10] |= 2;
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendPrevText(0x2F);
    }
}

extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void BattleEffect_ApplyFocusEnergy(void) {
    u8 *ptr = sBattleActiveMons[sBattleAttackerSide];
    if (ptr[0x10] & 4) {
        BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
        return;
    }
    ptr[0x10] |= 4;
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(0x58);
    BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
    BattleSnapshot_AdvanceWriteSlot();
}

void BattleEffect_ApplyConfusion(void) {
    u8 type;
    if (Item_GetEffect(sBattleDefenderHeldItem) == 25) {
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(71);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    } else {
        if ((sBattleActiveMons[sBattleDefenderSide][15] & 0x80) != 0) {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(96);
            BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
        } else if ((sBattleActiveMons[sBattleDefenderSide][16] & 0x10) != 0) {
            if (sBattleCurrentMoveEffect != 76 && sBattleCurrentMoveEffect != 92 && sBattleCurrentMoveEffect != 118) {
                BattleSnapshot_QueueMoveNoEffect(sBattleAttackerSide, sBattleDefenderSide, 1);
            }
        } else if (sBattleMoveFailed != 0) {
            if (sBattleCurrentMoveEffect != 76 && sBattleCurrentMoveEffect != 92 && sBattleCurrentMoveEffect != 118) {
                BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
            }
        } else {
            sBattleActiveMons[sBattleDefenderSide][19] = (BattleRng_NextByte() & 0x3) + 2;
            sBattleActiveMons[sBattleDefenderSide][15] |= 0x80;
            BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
            BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
            BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
            BattleSnapshot_AppendCurrentText(94);
            if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -2, 60, 6, 9) == 0) {
                BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 5, 9);
            }
            BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
            if (sBattleCurrentMoveId == 186) {
                BattleSnapshot_SetCurrentHitResult(5);
            } else {
                BattleSnapshot_SetCurrentHitResult(0);
            }
            BattleSnapshot_AdvanceWriteSlot();
            type = Item_GetEffect(sBattleDefenderHeldItem);
            if (type == 15 || type == 16) {
                sBattleActivePartyMons[sBattleDefenderSide][1] = 0;
                sBattleDefenderHeldItem = 0;
                sBattleActiveMons[sBattleDefenderSide][15] &= ~0x80;
                BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
                BattleSnapshot_AppendCurrentText(95);
                BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 86);
                BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
                BattleSnapshot_AdvanceWriteSlot();
            }
        }
    }
}

extern u8 Item_GetEffect(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_AppendPrevText(u16 arg0);
extern s32 BattleSnapshot_TryQueuePrevDialogue(u8 arg0, s16 arg1, u16 arg2, u8 arg3, u8 arg4);
extern void BattleDialogue_ArmEvent(u8, u8);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetPrevTextMeta(u8 arg0, s16 arg1);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleEffect_ApplySecondaryConfusion(void) {
    u8 type;
    if (Item_GetEffect(sBattleDefenderHeldItem) != 25 && sBattleSecondaryEffectBlocked == 0 && !(((u8 *)sBattleTeams[sBattleDefenderSide])[11] & 4) && !(sBattleActiveMons[sBattleDefenderSide][16] & 16) && !(sBattleActiveMons[sBattleDefenderSide][15] & 0x80)) {
        sBattleActiveMons[sBattleDefenderSide][19] = (BattleRng_NextByte() & 3) + 2;
        sBattleActiveMons[sBattleDefenderSide][15] |= 0x80;
        BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
        BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
        BattleSnapshot_SetPrevTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendPrevText(94);
        if (BattleSnapshot_TryQueuePrevDialogue(sBattleAttackerSide, -2, 60, 6, 9) == 0) {
            BattleSnapshot_TryQueuePrevDialogue(sBattleDefenderSide, -2, 60, 5, 9);
        }
        type = Item_GetEffect(sBattleDefenderHeldItem);
        if (type == 15 || type == 16) {
            sBattleActivePartyMons[sBattleDefenderSide][1] = 0;
            sBattleDefenderHeldItem = 0;
            sBattleActiveMons[sBattleDefenderSide][15] &= ~0x80;
            BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
            BattleSnapshot_AppendCurrentText(95);
            BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 86);
            BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
        }
    }
}

extern void *BattleCom_GetMonTrackedRecord(u8, u8);
extern s32 BattleCom_SetMonTrackedFlag(u8, u8, s32);
extern u8 sBattleAttackerSide;

void BattleEffect_ApplyRecoveryOrRest(void) {
    if (((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 >= ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_28) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x76);
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    }
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    if (sBattleCurrentMoveId == 0x9C) {
        sBattleActiveMons[sBattleAttackerSide][0x11] &= 0xFFFE;
        BattleCom_SetMonTrackedFlag(sBattleAttackerSide, ((u8 *)sBattleTeams[sBattleAttackerSide])[0xA], 0x20);
        ((u8 *)BattleCom_GetMonTrackedRecord(sBattleAttackerSide, ((u8 *)sBattleTeams[sBattleAttackerSide])[0xA]))[0xD] = 0;
        if (sBattleActivePartyMons[sBattleAttackerSide][0x24] != 0) {
            BattleSnapshot_AppendCurrentText(0x4F);
        } else {
            BattleSnapshot_AppendCurrentText(0x4E);
        }
        sBattleActivePartyMons[sBattleAttackerSide][0x24] = 3;
        Port_SleepClause_RestSleep(sBattleAttackerSide); // PORT: asleep from Rest (Sleep Clause, sleep_clause.c)
        BattleStats_RecalculateSideStats(sBattleAttackerSide);
        BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, (s16)BattleMon_RestoreHp(sBattleAttackerSide, ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_28), 1);
        BattleSnapshot_SetCurrentSideStatus(sBattleAttackerSide, -1, 7);
    } else {
        BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, (s16)BattleMon_RestoreHp(sBattleAttackerSide, (u16)BattleMon_CalcClampedHpFractionHeal(sBattleAttackerSide, 1)), 1);
    }
    BattleSnapshot_AppendCurrentText(0x50);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0);
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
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

extern ColorAdjustment Model_ComputeNicknameColorForSpecies(u8 *arg1, s32 arg2); // PORT: as defined in src/3FBE0.c

void BattleEffect_ApplyTransform(void) {
    s32 var_a1;
    u8 *temp_v0;
    u8 *temp_v0_2;
    u8 *temp_v0_3;
    u8 temp_a0;

    M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], s8 *, 0x26) = 0;
    M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], s8 *, 0x27) = 0;
    temp_v0 = sBattleActiveMons[sBattleDefenderSide];
    if ((M2C_FIELD(temp_v0, u8 *, 0x11) & 8) || (M2C_FIELD(temp_v0, u8 *, 0xF) & 0x60)) {
        BattleSnapshot_SetBookmarkedHitResult(0U, 1U);
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendPrevText(0xB5U);
        return;
    }
    temp_v0_2 = sBattleActiveMons[sBattleAttackerSide];
    M2C_FIELD(temp_v0_2, u8 *, 0x11) = (u8) (M2C_FIELD(temp_v0_2, u8 *, 0x11) | 8);
    M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], s8 *, 0x15) = 0;
    M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], s8 *, 0x25) = 0;
    *sBattleActiveMons[sBattleAttackerSide] = *sBattleActiveMons[sBattleDefenderSide];
    M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], u16 *, 0x2C) = (u16) M2C_FIELD(sBattleActiveMons[sBattleDefenderSide], u16 *, 0x2C);
    M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], u16 *, 0x2E) = (u16) M2C_FIELD(sBattleActiveMons[sBattleDefenderSide], u16 *, 0x2E);
    M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], u8 *, 0x2A) = (u8) M2C_FIELD(sBattleActiveMons[sBattleDefenderSide], u8 *, 0x2A);
    _bcopy(sBattleActiveMons[sBattleDefenderSide] + 5, sBattleActiveMons[sBattleAttackerSide] + 5, 4);
    _bcopy(sBattleActiveMons[sBattleDefenderSide] + 1, sBattleActiveMons[sBattleAttackerSide] + 1, 2);
    _bcopy(sBattleActiveMons[sBattleDefenderSide] + 0x32, sBattleActiveMons[sBattleAttackerSide] + 0x32, 0xA);
    _bcopy(sBattleActiveMons[sBattleDefenderSide] + 0x3C, sBattleActiveMons[sBattleAttackerSide] + 0x3C, 0xA);
    _bcopy(sBattleActiveMons[sBattleDefenderSide] + 0x1E, sBattleActiveMons[sBattleAttackerSide] + 0x1E, 7);
    // PORT: Model_ComputeNicknameColorForSpecies returns the tint by value, which IDO returns through a hidden pointer in a0: retail passes
    // the destination (+0x50, as Battle_InitializeActivePokemon's Model_ComputeNicknameColorVariant) first. Called with three arguments,
    // the host read the destination as the source record and dropped the result.
    *(ColorAdjustment *)(sBattleActiveMons[sBattleAttackerSide] + 0x50) = Model_ComputeNicknameColorForSpecies(sBattleActivePartyMons[sBattleAttackerSide], *sBattleActiveMons[sBattleDefenderSide]);
    var_a1 = 0;
    do {
        temp_v0_3 = &sBattleActiveMons[sBattleAttackerSide][var_a1];
        temp_a0 = M2C_FIELD(temp_v0_3, u8 *, 5);
        var_a1 = (var_a1 + 1) & 0xFF;
        if (temp_a0 == 0) {
            M2C_FIELD(temp_v0_3, s8 *, 9) = 0;
        } else if (temp_a0 == 0xA6) {
            M2C_FIELD(temp_v0_3, s8 *, 9) = 1;
        } else {
            M2C_FIELD(temp_v0_3, s8 *, 9) = 5;
        }
    } while (var_a1 < 4);
    BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendPrevText(0x3DU);
    BattleSnapshot_SetPrevSideAppearance(sBattleAttackerSide);
}

extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleCurrentMoveEffect;
void BattleEffect_ApplyScreen(void) {
    u8 *ptr;
    u8 flags;
    if (sBattleCurrentMoveEffect == 0x23) {
        ptr = (u8 *)sBattleTeams[sBattleAttackerSide];
        flags = ptr[0xB];
        if (flags & 8) {
            BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
            return;
        }
        ptr[0xB] = flags | 8;
        ((u8 *)sBattleTeams[sBattleAttackerSide])[0xD] = 5;
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x4B);
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
    } else if (sBattleCurrentMoveEffect == 0x41) {
        ptr = (u8 *)sBattleTeams[sBattleAttackerSide];
        flags = ptr[0xB];
        if (flags & 0x10) {
            BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
            return;
        }
        ptr[0xB] = flags | 0x10;
        ((u8 *)sBattleTeams[sBattleAttackerSide])[0xE] = 5;
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x4C);
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

void BattleEffect_ApplyPoisonOrToxic(void) {
    if (PortRule_StatusMatchup(sBattleTypeModifier & 0x7F) == 0 || // PORT: rule: types that avoid a status
        BattleMon_HasType(sBattleDefenderSide, 3) != 0) {
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(102);
        if ((sBattleTypeModifier & 0x7F) == 0) PortGlcExtra_AfterHit(1); // PORT: Earl
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    } else if ((sBattleActivePartyMons[sBattleDefenderSide][36] & 0x8) != 0) {
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(150);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    } else if (Item_GetEffect(sBattleDefenderHeldItem) == 20) {
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(71);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    } else {
        if (sBattleActivePartyMons[sBattleDefenderSide][36] != 0 || (sBattleActiveMons[sBattleDefenderSide][16] & 0x10) != 0) {
            BattleSnapshot_QueueMoveNoEffect(sBattleAttackerSide, sBattleDefenderSide, 0);
        } else if (sBattleMoveFailed != 0) {
            BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
        } else {
            sBattleActivePartyMons[sBattleDefenderSide][36] = sBattleActivePartyMons[sBattleDefenderSide][36] | 0x8;
            PortRule_Poisoned(sBattleDefenderSide, sBattleCurrentMoveEffect == 33); // PORT: rule: Toxic after switching
            BattleSnapshot_SetCurrentSideStatus(sBattleDefenderSide, -1, 0x8);
            BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
            BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
            if (sBattleCurrentMoveEffect == 33) {
                sBattleActiveMons[sBattleDefenderSide][17] |= 0x1;
                sBattleActiveMons[sBattleDefenderSide][20] = 0;
                BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
                BattleSnapshot_AppendCurrentText(149);
                if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -2, 60, 6, 3) == 0) {
                    BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 5, 3);
                }
            } else {
                BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
                BattleSnapshot_AppendCurrentText(148);
                if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -2, 60, 6, 2) == 0) {
                    BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 5, 2);
                }
            }
            BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
            BattleItem_TryCureMajorStatus(sBattleDefenderSide);
        }
    }
}

void BattleEffect_ApplyParalyze(void) {
    if (PortRule_ParalysisMatchup(sBattleTypeModifier & 0x7F) == 0) { // PORT: rule: types that avoid a status
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(102);
        PortGlcExtra_AfterHit(1); // PORT: Earl
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    } else if ((sBattleActivePartyMons[sBattleDefenderSide][36] & 0x40) != 0) {
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(110);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    } else if (Item_GetEffect(sBattleDefenderHeldItem) == 24) {
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(71);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    } else {
        if (sBattleActivePartyMons[sBattleDefenderSide][36] != 0 || (sBattleActiveMons[sBattleDefenderSide][16] & 0x10) != 0) {
            BattleSnapshot_QueueMoveNoEffect(sBattleAttackerSide, sBattleDefenderSide, 0);
        } else if (sBattleMoveFailed != 0) {
            BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
        } else {
            sBattleActivePartyMons[sBattleDefenderSide][36] = sBattleActivePartyMons[sBattleDefenderSide][36] | 0x40;
            BattleStats_RecalculateSideStats(sBattleDefenderSide);
            BattleSnapshot_SetCurrentSideStatus(sBattleDefenderSide, -1, 0x40);
            BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
            BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
            if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -2, 60, 6, 6) == 0) {
                BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 5, 6);
            }
            BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
            BattleSnapshot_AppendCurrentText(108);
            BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
            BattleItem_TryCureMajorStatus(sBattleDefenderSide);
        }
    }
}

extern s32 BattleMon_CalcClampedHpFractionLoss(u8 arg0, u8 arg1);
extern u16 BattleMon_DeductHp(u8, u16);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
void BattleEffect_ApplySubstitute(void) {
    u8 *resource;
    u8 flags;
    u16 value;
    flags = sBattleActiveMons[sBattleAttackerSide][0x10];
    if (0x10 & flags) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x7E);
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    }
    resource = sBattleActivePartyMons[sBattleAttackerSide];
    if (((*(u16 *)(resource + 0x28)) >> 2) >= *(u16 *)(resource + 0x26)) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x7F);
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    }
    sBattleActiveMons[sBattleAttackerSide][0x10] = flags | 0x10;
    value = (u8)BattleMon_CalcClampedHpFractionLoss(sBattleAttackerSide, 2);
    ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_46 = value;
    sBattleActiveMons[sBattleAttackerSide][0x1B] = 0;
    sBattleActiveMons[sBattleAttackerSide][0x1C] = 0;
    BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, (s16)(-BattleMon_DeductHp(sBattleAttackerSide, value)), 1);
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(0x7C);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0);
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
}

extern u8 sBattleAttackerSide; extern u8 *sBattleActiveMons[]; void BattleEffect_SetRechargeFlag(void) { sBattleActiveMons[sBattleAttackerSide][0x10] |= 0x20; }

extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
s32 BattleEffect_CanMimicTargetMove(void) {
    u8 value; u8 i;
    if (sBattleMoveFailed != 0) return 0;
    if ((sBattleActiveMons[sBattleDefenderSide][0xF] & 0x60) != 0) return 0;
    value = sBattleActiveMons[sBattleDefenderSide][0x26];
    if (value == 0 || value == 0xA5) return 0;
    for (i = 0; i < 4; i++) if (sBattleActiveMons[sBattleAttackerSide][i + 5] == value) return 0;
    return 1;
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

s32 *Move_GetName(u8);                              /* extern */

void BattleEffect_ApplyMimic(void) {
    M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], s8 *, 0x26) = 0;
    M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], s8 *, 0x27) = 0;
    if (BattleEffect_CanMimicTargetMove() != 0) {
        M2C_FIELD(&sBattleActiveMons[sBattleAttackerSide][sBattleCurrentMoveSlot], u8 *, 5) = (u8) M2C_FIELD(sBattleActiveMons[sBattleDefenderSide], u8 *, 0x26);
        M2C_FIELD(&sBattleActiveMons[sBattleAttackerSide][sBattleCurrentMoveSlot], s8 *, 9) = 5;
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        func_8004C54C(0x1EU, Move_GetName(M2C_FIELD(sBattleActiveMons[sBattleDefenderSide], u8 *, 0x26)));
        BattleSnapshot_AppendCurrentText(0x85U);
    } else {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        if (M2C_FIELD(sBattleActiveMons[sBattleDefenderSide], u8 *, 0xD) & 4) {
            BattleSnapshot_AppendCurrentText(0xB6U);
        } else {
            BattleSnapshot_AppendCurrentText(0xB5U);
        }
    }
    BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
    BattleSnapshot_AdvanceWriteSlot();
}

extern u8 sMetronomeExcludedMoves[]; extern s32 BattleUtil_IsByteInTerminatedList(u8, u8 *);
extern u8 sBattleAttackerSide;
s32 BattleEffect_IsMetronomeMoveExcluded(u8 arg0) {
    u8 i;

    if (arg0 == 0 || arg0 >= 0xFC) {
        return 1;
    }
    if (BattleUtil_IsByteInTerminatedList(arg0, sMetronomeExcludedMoves) != 0) {
        return 1;
    }
    for (i = 0; i < 4; i++) {
        if (sBattleActiveMons[sBattleAttackerSide][i + 5] == arg0) {
            return 1;
        }
    }
    return 0;
}

extern void Battle_LoadMoveCommandStream(u8);
extern u8 sBattleAttackerSide;
void BattleEffect_ApplyMetronome(void) {
    u8 value;
    sBattleActiveMons[sBattleAttackerSide][0x26] = 0;
    sBattleActiveMons[sBattleAttackerSide][0x27] = 0;
    do {
        value = BattleRng_NextByte() & 0xFF;
    } while (BattleEffect_IsMetronomeMoveExcluded(value));
    ((u8 *)sBattleTeams[sBattleAttackerSide])[0] = 0xFF;
    ((u8 *)sBattleTeams[sBattleAttackerSide])[1] = value;
    Battle_LoadMoveCommandStream(value);
    BattleCommand_RestartForCalledMove();
}

/* mkdraft:BattleEffect_ApplyLeechSeed begin */
extern void BattleDialogue_ArmEvent(u8, u8);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8, s16, u16, u8, u8);

void BattleEffect_ApplyLeechSeed(void) {
    s32 id;

    if (BattleMon_HasType(sBattleDefenderSide, 22) != 0) {
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(102);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    } else {
        id = sBattleDefenderSide;
        if ((sBattleActiveMons[id][0x10] & 0x10) || (sBattleActiveMons[id][0x10] & 0x80)) {
            BattleSnapshot_SetCurrentTextMeta(id, -1);
            BattleSnapshot_AppendCurrentText(87);
            BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
        } else if (sBattleMoveFailed != 0) {
            BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, id, 1);
        } else {
            sBattleActiveMons[id][0x10] |= 0x80;
            BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
            BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendCurrentText(186);
            if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -2, 60, 6, 13) == 0) {
                BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 5, 13);
            }
            BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
        }
    }
}
/* mkdraft:BattleEffect_ApplyLeechSeed end */

void BattleEffect_ApplySplash(void) {
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(0x87U);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0U);
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
}

void BattleEffect_ApplyDisable(void) {
    u8 turns;
    u8 move;
    move = sBattleActiveMons[sBattleDefenderSide][38];
    if (sBattleActiveMons[sBattleDefenderSide][21] > 0 || move == 0 || move == 165 || (*(sBattleActiveMons[sBattleDefenderSide][4] + (sBattleActiveMons[sBattleDefenderSide] + 9)) & 0x3F) == 0) {
        BattleSnapshot_QueueMoveFailedOrProtected(sBattleAttackerSide);
    } else if (sBattleMoveFailed != 0) {
        BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
    } else {
        do {
            turns = BattleRng_NextByte() & 0x7;
        } while (turns == 0);
        turns++;
        turns += BattleUtil_SwapByteNibbles(sBattleActiveMons[sBattleDefenderSide][4] + 1);
        sBattleActiveMons[sBattleDefenderSide][21] = turns;
        sBattleActiveMons[sBattleDefenderSide][37] = move;
        func_8004C54C(30, Move_GetName(move));
        BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
        BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(82);
        if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -2, 60, 6, 8) == 0) {
            BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 5, 8);
        }
        BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_SetCurrentHitResult(5);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern void BattleCommand_SeekForwardToOpcode(u8 arg0);
extern void BattleSnapshot_QueueTargetMoveFailed(u8 arg0);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleCurrentMoveEffect;
void BattleEffect_ApplyTwoTurnCharge(void) {
    if (sBattleActivePartyMons[sBattleAttackerSide][0x24] & 7) { BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide); BattleCommand_TerminateStream(); return; }
    if (sBattleActiveMons[sBattleAttackerSide][0x29] == 0) { sBattleActiveMons[sBattleAttackerSide][0x26] = sBattleCurrentMoveId; sBattleActiveMons[sBattleAttackerSide][0x27] = sBattleCurrentMoveId; BattleSnapshot_AdvanceWriteSlot(); }
    sBattleCurrentDamage = 0; BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1); BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    switch (sBattleCurrentMoveId) { case 0xD: BattleSnapshot_AppendCurrentText(0x51); BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x16); break; case 0x4C: BattleSnapshot_AppendCurrentText(0xAA); BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x17); break; case 0x82: BattleSnapshot_AppendCurrentText(0x9E); BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x18); break; case 0x8F: BattleSnapshot_AppendCurrentText(0x37); BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x19); break; case 0x13: BattleSnapshot_AppendCurrentText(0x69); BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x1A); break; case 0x5B: BattleSnapshot_AppendCurrentText(0x24); BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x1B); break; }
    sBattleActiveMons[sBattleAttackerSide][0xF] |= 0x10; switch (sBattleCurrentMoveId) { case 0x13: sBattleActiveMons[sBattleAttackerSide][0xF] |= 0x40; break; case 0x5B: sBattleActiveMons[sBattleAttackerSide][0xF] |= 0x20; break; }
    BattleSnapshot_AdvanceWriteSlot(); if (sBattleCurrentMoveEffect == 0x91) BattleCommand_SeekForwardToOpcode(0xFE); else BattleCommand_TerminateStream();
}

extern u8 sBattleAttackerSide;
extern void BattleCommand_SeekForwardToOpcode(u8);
void BattleCommand_CheckChargeTurn(void) {
    u8 *rec = sBattleActiveMons[sBattleAttackerSide];
    if (rec[0xF] & 0x10) {
        rec[0xF] &= 0xFF8F;
        BattleCommand_SeekForwardToOpcode(0x31);
    }
}

void BattleCommand_ApplyTrapTarget(void) {
    u8 *temp_v0;
    temp_v0 = sBattleActiveMons[sBattleDefenderSide];
    if ((temp_v0[0x1B] <= 0) && !(temp_v0[0x10] & 0x10)) {
        ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_1B =
            PortRule_TrapTurns((BattleRng_NextByte() & 3) + 3); // PORT: rule: Wrap and similar moves
        ((unk_D_84195208 *)sBattleActiveMons[sBattleDefenderSide])->unk_1C = sBattleCurrentMoveId;
    }
}

void BattleCommand_StartRampage(void) {
    u8 *temp_v0;

    if (!((*(u8 *)((u8 *)(sBattleActivePartyMons[sBattleAttackerSide]) + (0x24))) & 7)) {
        temp_v0 = sBattleActiveMons[sBattleAttackerSide];
        (*(u8 *)((u8 *)(temp_v0) + (0xF))) = (u8) ((*(u8 *)((u8 *)(temp_v0) + (0xF))) | 2);
        (*(s8 *)((u8 *)(sBattleActiveMons[sBattleAttackerSide]) + (0x12))) = (s8) (Port_ReplaySteer_Pick(REPLAY_STEER_RAMPAGE, BattleRng_NextByte() & 1) + 1); // PORT: replay steering
    }
}

extern void BattleCommand_SeekForwardToOpcode(u8);
extern u8 sBattleAttackerSide;
void BattleCommand_CheckRampage(void) {
    if ((sBattleActiveMons[sBattleAttackerSide][0xF] & 2) == 0) {
        return;
    }
    sBattleActiveMons[sBattleAttackerSide][0x12]--;
    if (sBattleActiveMons[sBattleAttackerSide][0x12] == 0) {
        sBattleActiveMons[sBattleAttackerSide][0xF] &= 0xFFFD;
        if ((((u8 *)sBattleTeams[sBattleAttackerSide])[0xB] & 4) == 0) {
            sBattleActiveMons[sBattleAttackerSide][0xF] |= 0x80;
            sBattleActiveMons[sBattleAttackerSide][0x13] = (BattleRng_NextByte() & 1) + 2;
        }
    }
    BattleCommand_SeekForwardToOpcode(0x34);
}

extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern s8 sBattleCurrentMovePower;
extern u8 sBattleCurrentMoveEffect;
extern u8 sBattleMoveFailed;
void BattleDamage_ApplySpecialFormula(void) {
    s32 limit;
    s32 roll;
    u8 bounded_roll;
    s32 level;
    switch (sBattleCurrentMoveEffect) {
    case 87:
        sBattleCurrentDamage = sBattleActivePartyMons[sBattleAttackerSide][29];
        break;
    case 88:
        level = sBattleActivePartyMons[sBattleAttackerSide][29];
        limit = (level >> 1) + level;
        do {
            roll = BattleRng_NextByte();
            bounded_roll = (u8)roll;
        } while (roll == 0 || bounded_roll > limit);
        sBattleCurrentDamage = roll;
        break;
    case 40:
        limit = *(u16 *)(sBattleActivePartyMons[sBattleDefenderSide] + 38) >> 1;
        if (limit == 0) limit++;
        sBattleCurrentDamage = limit;
        break;
    case 99:
        sBattleCurrentMovePower = BattleDamage_ComputeFlailReversalPower(*(u16 *)(sBattleActivePartyMons[sBattleAttackerSide] + 38), *(u16 *)(sBattleActivePartyMons[sBattleAttackerSide] + 40));
        BattleDamage_PrepareAttackDefense();
        BattleDamage_AccumulateBaseDamage();
        sBattleCurrentMovePower = 1;
        break;
    default:
        if ((sBattleCurrentMoveId == 49 || sBattleCurrentMoveId == 82) && ((((((unk_D_8009DF70_1C *)sBattleContext)->unk_9D4->unk_40 >> 27) & 1) == 0))) { /* PORT: typed; MSB-first flag bit */
            sBattleCurrentDamage = 0;
            sBattleMoveFailed = 1;
        } else {
            sBattleCurrentDamage = (u8)sBattleCurrentMovePower;
        }
        break;
    }
}

extern u8 Move_GetPower(u8);
extern u8 Type_GetEffectiveness(u8, u8, u8, s32);
extern s32 BattleMove_IsSpecialCategory(u8 arg0);
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
extern u8 sBattleDisplayEffectiveness;
void BattleCommand_Counter(void) {
    u8 field = sBattleActiveMons[sBattleDefenderSide][0x26];
    sBattleMoveFailed = 1;
    if (field != 0 && field != 0x44) {
        if (Type_GetEffectiveness(0, sBattleActiveMons[sBattleDefenderSide][1], sBattleActiveMons[sBattleDefenderSide][2], (sBattleActiveMons[sBattleDefenderSide][0xD] & 8) != 0) == 0) { sBattleTypeModifier = 0; sBattleDisplayEffectiveness = 0; return; }
        if (BattleTurn_IsActingFirst() == 0 && Move_GetPower(field) != 0 && BattleMove_IsSpecialCategory(field) != 1) {
            if (sBattleCurrentDamage != 0) { sBattleCurrentDamage *= 2; if (sBattleCurrentDamage >= 0x10000) sBattleCurrentDamage = 0xFFFF; sBattleMoveFailed = 0; }
        }
    }
}

extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
void BattleEffect_ApplyEncore(void) {
    u8 move;
    u8 slot;
    s32 raw_slot;
    move = sBattleActiveMons[sBattleDefenderSide][39];
    raw_slot = BattleMon_FindMoveSlotOneBased(sBattleDefenderSide, move);
    slot = raw_slot;
    if (move == 0 || move == 165 || move == 227 || move == 119 || raw_slot == 0 || (sBattleActiveMons[sBattleDefenderSide][raw_slot + 8] & 63) == 0 || (sBattleActiveMons[sBattleDefenderSide][17] & 16)) {
        BattleSnapshot_QueueMoveNoEffect(sBattleAttackerSide, sBattleDefenderSide, 0);
        return;
    }
    if (sBattleMoveFailed != 0) {
        BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
        return;
    }
    sBattleActiveMons[sBattleDefenderSide][17] |= 16;
    sBattleActiveMons[sBattleDefenderSide][22] = (BattleRng_NextByte() & 3) + 3;
    if (BattleTurn_IsActingFirst() != 0) {
        ((u8 *)sBattleTeams[sBattleDefenderSide])[1] = move;
        sBattleActiveMons[sBattleDefenderSide][3] = move;
        sBattleActiveMons[sBattleDefenderSide][4] = slot - 1;
    }
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(50);
    BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
    BattleSnapshot_SetCurrentHitResult(5);
    BattleSnapshot_AdvanceWriteSlot();
}

extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
void BattleEffect_ApplyPainSplit(void) {
    u16 average;
    s32 changes[2];
    s32 capped;
    if (sBattleActiveMons[sBattleDefenderSide][16] & 16) {
        BattleSnapshot_QueueMoveNoEffect(sBattleAttackerSide, sBattleDefenderSide, 0);
        return;
    }
    if (sBattleMoveFailed) {
        BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
        return;
    }
    average = ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 + ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_26;
    average >>= 1;
    capped = average < ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_28 ? average : ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_28;
    changes[sBattleAttackerSide] = capped - ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26;
    capped = average < ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_28 ? average : ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_28;
    changes[sBattleDefenderSide] = capped - ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_26;
    ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_26 += changes[sBattleAttackerSide];
    ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_26 += changes[sBattleDefenderSide];
    BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, changes[sBattleAttackerSide], 1);
    BattleSnapshot_SetCurrentSideChange(sBattleDefenderSide, -1, changes[sBattleDefenderSide], 1);
    sBattleCurrentDamage = 0;
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(70);
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0);
    BattleSnapshot_AdvanceWriteSlot();
}

extern void BattleSnapshot_QueueMoveFailedOrProtected(u8);
void BattleCommand_CheckSnoreSleep(void) {
    if (!((*(u8 *)((u8 *)(sBattleActivePartyMons[sBattleAttackerSide]) + (0x24))) & 7)) {
        sBattleCurrentDamage = 0;
        sBattleMoveFailed = 1;
        BattleSnapshot_QueueMoveFailedOrProtected(sBattleAttackerSide);
        BattleCommand_TerminateStream();
    }
}

extern u8 Type_GetEffectiveness(u8, u8, u8, s32);
extern u8 sBattleDefenderSide;
s32 BattleEffect_IsConversion2TypeValid(u8 arg0, u8 arg1) {
    u8 value = arg1;
    if ((value < 10) || ((value >= 20) && (value < 28))) {
        if (Type_GetEffectiveness(arg0, value, value, (sBattleActiveMons[sBattleDefenderSide][0xD] & 8) != 0) < 10) {
            return 1;
        }
    }
    return 0;
}

extern char *Type_GetName(u8);
// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_AppendPrevText(u16);
extern void BattleSnapshot_SetPrevTextMeta(u8, s16);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
void BattleCommand_Conversion2(void) {
    u8 status = sBattleActiveMons[sBattleDefenderSide][0x26];
    u8 result = Move_GetType(status);
    if (status == 0 || result == 0x13) {
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        if (sBattleActiveMons[sBattleDefenderSide][0xD] & 4) BattleSnapshot_AppendPrevText(0xB6);
        else BattleSnapshot_AppendPrevText(0xB5);
        return;
    }
    if (sBattleMoveFailed != 0) {
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        if (sBattleActiveMons[sBattleDefenderSide][0xD] & 4) BattleSnapshot_AppendPrevText(0x56);
        else BattleSnapshot_AppendPrevText(0x55);
        return;
    }
    for (;;) {
        u8 candidate = BattleRng_NextByte() & 0x1F;
        if (BattleEffect_IsConversion2TypeValid(result, candidate)) {
            sBattleActiveMons[sBattleAttackerSide][1] = candidate;
            sBattleActiveMons[sBattleAttackerSide][2] = candidate;
            BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
            func_8004C54C(0x2F, Type_GetName(candidate));
            BattleSnapshot_AppendPrevText(0x3C);
            return;
        }
    }
}

extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
void BattleCommand_LockOn(void) {
    u8 *ptr = sBattleActiveMons[sBattleDefenderSide];
    if (ptr[0x10] & 0x10) {
        BattleSnapshot_QueueMoveNoEffect(sBattleAttackerSide, sBattleDefenderSide, 0);
    } else if (sBattleMoveFailed != 0) {
        BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
    } else {
        ptr[0x11] |= 0x20;
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x6A);
        BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_SetCurrentHitResult(5);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

void BattleCommand_Sketch(void) {
    (*(s8 *)((u8 *)(sBattleActiveMons[sBattleAttackerSide]) + (0x26))) = 0;
    (*(s8 *)((u8 *)(sBattleActiveMons[sBattleAttackerSide]) + (0x27))) = 0;
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(0x87U);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0U);
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
}

void BattleCommand_DefrostOpponent(void) {
    u8 *temp_v0;

    temp_v0 = sBattleActivePartyMons[sBattleDefenderSide];
    if ((*(u8 *)((u8 *)(temp_v0) + (0x24))) & 0x20) {
        (*(u8 *)((u8 *)(temp_v0) + (0x24))) = 0U;
    }
}

s32 BattleMove_HasSleepTalkChoice(void) {
    s32 slot;
    if (sBattleMoveFailed != 0) return 0;
    if ((sBattleActivePartyMons[sBattleAttackerSide][36] & 7) == 0) return 0;
    for (slot = 0; slot < 4; slot = (u8)(slot + 1)) {
        sBattleCurrentMoveId = sBattleActiveMons[sBattleAttackerSide][slot + 5];
        if (sBattleCurrentMoveId == 0) return 0;
        if (BattleMove_IsSleepTalkEffectExcluded(sBattleCurrentMoveId) == 0 && sBattleCurrentMoveId != 214 && sBattleCurrentMoveId != sBattleActiveMons[sBattleAttackerSide][37]) return 1;
    }
    return 0;
}

s32 BattleMove_IsSleepTalkSlotEligible(u8 slot) {
    u8 move = sBattleActiveMons[sBattleAttackerSide][slot + 5];
    if (move == 0 || move == 214 || BattleMove_IsSleepTalkEffectExcluded(move) != 0 || move == sBattleActiveMons[sBattleAttackerSide][37]) return 0;
    return 1;
}

extern void Battle_LoadMoveCommandStream(u8);
extern void BattleSnapshot_QueueUserMoveFailed(u8 arg0);
extern u8 sBattleAttackerSide;
void BattleCommand_SleepTalk(void) {
    u8 choice;
    sBattleActiveMons[sBattleAttackerSide][0x26] = 0;
    sBattleActiveMons[sBattleAttackerSide][0x27] = 0;
    if (BattleMove_HasSleepTalkChoice() != 0) {
        do {
            choice = Port_ReplaySteer_Pick(REPLAY_STEER_SLEEP_TALK, BattleRng_NextByte() & 3); // PORT: replay steering
        } while (BattleMove_IsSleepTalkSlotEligible(choice) == 0);
        ((u8 *)sBattleTeams[sBattleAttackerSide])[0] = 0xFF;
        ((u8 *)sBattleTeams[sBattleAttackerSide])[1] = *((u8 *)sBattleActiveMons[sBattleAttackerSide] + choice + 5);
        Battle_LoadMoveCommandStream(*((u8 *)sBattleActiveMons[sBattleAttackerSide] + choice + 5));
        BattleCommand_RestartForCalledMove();
    } else {
        BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
    }
}

s32 BattleParty_CountActiveSideAlive(u8);
extern void BattleSnapshot_AppendPrevText(u16);
extern void BattleSnapshot_SetPrevTextMeta(u8, s16);
void BattleCommand_DestinyBond(void) {
    u8 *temp_v0;

    if (BattleParty_CountActiveSideAlive(sBattleAttackerSide) >= 2) {
        temp_v0 = sBattleActiveMons[sBattleAttackerSide];
        (*(u8 *)((u8 *)(temp_v0) + (0x11))) = (u8) ((*(u8 *)((u8 *)(temp_v0) + (0x11))) | 0x40);
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendPrevText(0x82);
        return;
    }
    BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
}

extern s32 *Move_GetName(u8);
// PORT: func_8004C54C is declared in port_types.h
extern void func_8004C594(s32, s32);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
void BattleCommand_Spite(void) {
    u8 amount;
    u8 move;
    s16 slot;
    s32 raw_slot;

    move = sBattleActiveMons[sBattleDefenderSide][0x26];
    raw_slot = BattleMon_FindMoveSlotOneBased(sBattleDefenderSide, move);
    slot = (u8)raw_slot;
    if (move == 0 || move == 0xA5 || raw_slot == 0 || !(sBattleActiveMons[sBattleDefenderSide][raw_slot + 8] & 0x3F)) {
        BattleSnapshot_QueueMoveNoEffect(sBattleAttackerSide, sBattleDefenderSide, 0);
        return;
    }
    if (sBattleMoveFailed != 0) {
        BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
        return;
    }
    slot = (u8)(slot - 1);
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    func_8004C54C(0x1E, Move_GetName(sBattleActiveMons[sBattleDefenderSide][slot + 5])); // PORT: the move name pointer went through the s32 local
    amount = (BattleRng_NextByte() & 3) + 2;
    if ((sBattleActiveMons[sBattleDefenderSide][slot + 9] & 0x3F) < amount) {
        sBattleActiveMons[sBattleDefenderSide][slot + 9] &= 0x3F;
        amount = sBattleActiveMons[sBattleDefenderSide][slot + 9];
    }
    sBattleActiveMons[sBattleDefenderSide][slot + 9] -= amount;
    func_8004C594(1, amount);
    if (!(sBattleActiveMons[sBattleDefenderSide][0x11] & 8)) {
        sBattleActivePartyMons[sBattleDefenderSide][slot + 0x18] -= amount;
    }
    BattleSnapshot_AppendCurrentText(0x98);
    BattleSnapshot_SetCurrentHitResult(5);
    BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
}

extern u8 sBattleDefenderSide;
void BattleCommand_FalseSwipe(void) {
    if (sBattleCurrentDamage < ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_26) {
        sBattleLethalDamageClamped = 0;
    } else {
        sBattleLethalDamageClamped = 1;
        sBattleCurrentDamage = ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_26 - 1;
        sBattleLastAppliedDamage = sBattleCurrentDamage;
        if (sBattleCritFlag == 2) {
            sBattleCritFlag = 0;
            sBattleDisplayCritResult = 0;
        }
    }
}

extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentMoveId(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_SetCurrentSideStatus(u8, s16, u16);
extern void BattleCom_ClearMonTrackedFlag(u8, u8, u8);
extern void BattleStats_RecalculateSideStats(u8 arg0);
extern u8 sBattleAttackerSide;
void BattleEffect_ClearPartyStatus(void) {
    u8 next_index;
    u16 previous_status;
    s32 index;
    u8 *pokemon;
    u8 *party;
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(180);
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0);
    BattleSnapshot_AdvanceWriteSlot();
    sBattleActiveMons[sBattleAttackerSide][13] &= ~1;
    pokemon = sBattleActivePartyMons[sBattleAttackerSide];
    previous_status = pokemon[36];
    pokemon[36] = 0;
    BattleSnapshot_SetCurrentSideStatus(sBattleAttackerSide, -1, 0);
    BattleStats_RecalculateSideStats(sBattleAttackerSide);
    if (previous_status & 0x20) {
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 44);
    } else if (previous_status & 7) {
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 29);
        BattleCom_ClearMonTrackedFlag(sBattleAttackerSide, ((u8 *)sBattleTeams[sBattleAttackerSide])[10], 0x20);
    } else {
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 86);
    }
    BattleSnapshot_AdvanceWriteSlot();
    index = 0;
    sBattleActiveMons[sBattleAttackerSide][20] = 0;
    party = (u8 *)sBattleTeams[sBattleAttackerSide];
    while (index < party[8]) {
        party[index * 88 + 60] = 0;
        next_index = index + 1;
        index = next_index;
        party = (u8 *)sBattleTeams[sBattleAttackerSide];
    }
}

extern u8 Item_GetEffectParam(u8);
extern u8 Item_GetEffect(u8);
// PORT: whether the running move can make its target flinch on its own: its command stream (sBattleCommandStream) has a flinch
// command, 0x1E (BattleEffect_ApplyFlinch: BITE, STOMP, SKY ATTACK, SNORE...) or 0x89 (BattleCommand_ApplyGuaranteedFlinch)
static s32 KingsRock_MoveCanFlinch(void) {
    s32 i;
    for (i = 0; i < 30 && sBattleCommandStream[i] != 0xFF; i++) {
        if (sBattleCommandStream[i] == 0x1E || sBattleCommandStream[i] == 0x89) return 1;
    }
    return 0;
}

void BattleCommand_ApplyHeldFlinch(void) {
    u8 limit;
    if ((sBattleMoveFailed == 0) &&
        (Item_GetEffect(sBattleAttackerHeldItem) == 0x4B) &&
        !(((u8 *)sBattleActiveMons[sBattleDefenderSide])[0x10] & 0x10)) {
        limit = Item_GetEffectParam(sBattleAttackerHeldItem);
        if (BattleRng_NextByte() < limit) {
            ((u8 *)sBattleActiveMons[sBattleDefenderSide])[0x10] &= 0xFFDF;
            ((u8 *)sBattleActiveMons[sBattleDefenderSide])[0xF] |= 8;
            Port_EnhKingsRockFlinch(sBattleAttackerSide, sBattleDefenderSide, sBattleAttackerHeldItem, KingsRock_MoveCanFlinch()); // PORT: cards
        }
    }
}

void BattleCommand_ScaleTripleKickDamage(void) {
    if (sBattleKickCounter != 0) {
        sBattleCurrentDamage *= sBattleKickCounter + 1;
        if (sBattleCurrentDamage >= 0x10000) sBattleCurrentDamage = 0xFFFF;
    }
}

void BattleCommand_IncrementKickCounter(void) {
    sBattleKickCounter += 1;
}

extern s32 Item_IsMail(s32);
extern void BattleSnapshot_AppendPrevText(u16);
extern void BattleSnapshot_SetPrevTextMeta(u8, s16);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleCommand_Thief(void) {
    u8 value;

    if (sBattleActivePartyMons[sBattleAttackerSide][1] == 0) {
        value = sBattleActivePartyMons[sBattleDefenderSide][1];
        if ((value != 0) && (Item_IsMail(value) == 0) && (sBattleSecondaryEffectBlocked == 0)) {
            sBattleActivePartyMons[sBattleAttackerSide][1] = sBattleActivePartyMons[sBattleDefenderSide][1];
            sBattleActivePartyMons[sBattleDefenderSide][1] = 0;
            BattleSnapshot_SetPrevTextMeta(sBattleDefenderSide, -1);
            BattleSnapshot_AppendPrevText(0x2D);
            BattleSnapshot_OrPrevAnimFlags(0x20);
        }
    }
}

extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_QueueTargetMoveFailed(u8 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleCommand_ApplyMeanLook(void) {
    if ((sBattleActiveMons[sBattleDefenderSide][0xF] & 0x60) != 0 || (sBattleActiveMons[sBattleAttackerSide][0x11] & 0x80) != 0) {
        BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
    } else {
        sBattleActiveMons[sBattleAttackerSide][0x11] |= 0x80;
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(0xAE);
        BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_QueueTargetMoveFailed(u8 arg0);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_AppendCurrentText(u16 arg0);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleCommand_Nightmare(void) {
    u8 *ptr = sBattleActiveMons[sBattleDefenderSide];
    if ((ptr[15] & 0x60) || (ptr[16] & 0x10) || !(sBattleActivePartyMons[sBattleDefenderSide][36] & 7) || (ptr[13] & 1)) {
        BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
    } else {
        ptr[13] |= 1;
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(30);
        BattleSnapshot_SetCurrentHitResult(5);
        BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    }
}
void BattleCommand_NoOp074(void) {
}

extern void BattleText_BindStatName(u8);
extern void BattleCommand_RaiseUserAttack(void);
extern void BattleCommand_RaiseUserDefense(void);
extern void BattleSnapshot_SetPrevSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
void BattleCommand_Curse(void) {
    u16 amount;
    u32 damage;
    u8 changed;
    if (PortRule_CurseCurses(BattleMon_HasType(sBattleAttackerSide, 8) != 0)) { // PORT: rule: Curse
        if ((sBattleActiveMons[sBattleDefenderSide][15] & 0x60) != 0 ||
            (sBattleActiveMons[sBattleDefenderSide][16] & 0x10) != 0 ||
            (sBattleActiveMons[sBattleDefenderSide][13] & 0x2) != 0) {
            BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
        } else {
            BattleCommand_EmitMoveUseAnim();
            sBattleActiveMons[sBattleDefenderSide][13] |= 0x2;
            amount = BattleMon_CalcClampedHpFractionLoss(sBattleAttackerSide, PortRule_CurseCostShift()); // PORT: rule: Curse
            damage = BattleMon_DeductHp(sBattleAttackerSide, amount);
            BattleSnapshot_SetPrevSideChange(sBattleAttackerSide, -1, (s16)(-damage), 1);
            BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
            BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
            BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_AppendPrevText(103);
            if (BattleSnapshot_TryQueuePrevDialogue(sBattleAttackerSide, -2, 60, 6, 11) == 0) {
                BattleSnapshot_TryQueuePrevDialogue(sBattleDefenderSide, -2, 60, 5, 11);
            }
            BattleSnapshot_OrPrevAnimFlags(0x80);
            BattleSnapshot_SetCurrentHitResult(5);
            BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
            BattleSnapshot_AdvanceWriteSlot();
        }
    } else if (BattleStats_CanModifyStage(sBattleAttackerSide, 0, 0) != 0 || BattleStats_CanModifyStage(sBattleAttackerSide, 1, 0) != 0) {
        sBattleMoveFailed = 0;
        changed = 0;
        BattleStats_ApplyUnguardedStageChange(sBattleAttackerSide, 2, 1, 1);
        if (sBattleStatChangeResult == 0) {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleText_BindStatName((u8)(sBattleStatChangeParam & 0xF));
            func_8004C54C(28, (sBattleActivePartyMons[sBattleAttackerSide] + 52));
            BattleSnapshot_AppendCurrentText(141);
            func_8004C54C(28, (sBattleActivePartyMons[sBattleDefenderSide] + 52));
            changed = 1;
        }
        sBattleMoveFailed = 0;
        BattleCommand_RaiseUserAttack();
        if (sBattleStatChangeResult == 0) {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleText_BindStatName((u8)(sBattleStatChangeParam & 0xF));
            BattleSnapshot_AppendCurrentText(143);
        }
        sBattleMoveFailed = 0;
        BattleCommand_RaiseUserDefense();
        if (sBattleStatChangeResult == 0) {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleText_BindStatName((u8)(sBattleStatChangeParam & 0xF));
            BattleSnapshot_AppendCurrentText(143);
        }
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        if (changed != 0) {
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 79);
        } else {
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 65);
        }
        BattleSnapshot_AdvanceWriteSlot();
    } else {
        BattleSnapshot_AdvanceWriteSlot();
        sBattleStatChangeResult = 2;
        sBattleStatChangeParam = 7;
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleText_BindStatName((u8)(sBattleStatChangeParam & 0xF));
        BattleSnapshot_AppendCurrentText(99);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern u8 sBattleAttackerSide;
s32 BattleEffect_RollProtectChance(void) {
    u8 pad[8];
    s32 count;
    u8 value;
    if (BattleTurn_IsActingFirst() != 0) {
        if (!(sBattleActiveMons[sBattleAttackerSide][0x10] & 0x10)) {
            count = PortRule_ProtectChance(sBattleActiveMons[sBattleAttackerSide][0x19]); // PORT: rule: Protect twice in a row
            if (count > 0) {
                do {
                    value = Port_ReplaySteer_Roll(REPLAY_STEER_PROTECT, BattleRng_NextByte(), count); // PORT: replay steering
                } while (value == 0);
                value = (value - 1) & 0xFF;
                if (value < count) {
                    sBattleActiveMons[sBattleAttackerSide][0x19]++;
                    return 1;
                }
            }
        }
    }
    sBattleActiveMons[sBattleAttackerSide][0x19] = 0;
    BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
    return 0;
}

void BattleCommand_Protect(void) {
    u8 *temp_v0;

    if (BattleEffect_RollProtectChance() != 0) {
        temp_v0 = sBattleActiveMons[sBattleAttackerSide];
        (*(u8 *)((u8 *)(temp_v0) + (0xD))) = (u8) ((*(u8 *)((u8 *)(temp_v0) + (0xD))) | 4);
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x74U);
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0U);
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleCommand_Spikes(void) {
    u8 *ptr = (u8 *)sBattleTeams[sBattleDefenderSide];
    if (!PortRule_SpikesLaid(sBattleDefenderSide, ptr[0xB] & 1)) { // PORT: rule: Spikes, was ptr[0xB] & 1
        BattleSnapshot_QueueMoveFailedOrProtected(sBattleAttackerSide);
        return;
    }
    ptr[0xB] |= 1;
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(0x70);
    BattleSnapshot_SetCurrentHitResult(5);
    BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
}

extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_QueueMoveFailedOrProtected(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
void BattleCommand_Foresight(void) {
    u8 *ptr;

    ptr = sBattleActiveMons[sBattleDefenderSide];
    if ((ptr[0xF] & 0x60) || (ptr[0xD] & 8)) {
        BattleSnapshot_QueueMoveFailedOrProtected(sBattleAttackerSide);
    } else if (sBattleMoveFailed != 0) {
        BattleSnapshot_QueueMoveMissed(sBattleAttackerSide, sBattleDefenderSide, 1);
    } else {
        ptr[0xD] |= 8;
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0);
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x84);
        BattleSnapshot_SetCurrentHitResult(5);
        BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

void BattleCommand_PerishSong(void) {
    if (((sBattleActiveMons[sBattleAttackerSide][13] & 0x10) && (sBattleActiveMons[sBattleDefenderSide][13] & 0x10)) || BattleParty_CountActiveSideAlive(sBattleAttackerSide) < 2) {
        BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
        return;
    }
    if ((sBattleActiveMons[sBattleAttackerSide][13] & 0x10) == 0) {
        sBattleActiveMons[sBattleAttackerSide][13] |= 0x10;
        sBattleActiveMons[sBattleAttackerSide][23] = 4;
    }
    if ((sBattleActiveMons[sBattleDefenderSide][13] & 0x10) == 0) {
        sBattleActiveMons[sBattleDefenderSide][13] |= 0x10;
        sBattleActiveMons[sBattleDefenderSide][23] = 4;
    }
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(63);
    BattleSnapshot_SetCurrentHitResult(5);
    BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 89);
    BattleSnapshot_AdvanceWriteSlot();
}

void BattleCommand_StartSandstorm(void) {
    s32 blowing = ((u8 *)sBattleContext)[2500] == 3;
    s32 turns = ((u8 *)sBattleContext)[2501];
    if (blowing && !PortRule_SandstormAgain(turns, sBattleAttackerSide)) { // PORT: rule: Sandstorm
        BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
    } else {
        ((u8 *)sBattleContext)[2500] = 3;
        ((u8 *)sBattleContext)[2501] = PortRule_SandstormTurns(blowing, turns, sBattleAttackerSide); // PORT: rule: Sandstorm
        BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
        BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendPrevText(178);
        if (BattleSnapshot_TryQueuePrevDialogue(sBattleAttackerSide, -1, 60, 6, 16) == 0) {
            BattleSnapshot_TryQueuePrevDialogue(sBattleDefenderSide, -1, 60, 5, 16);
        }
    }
}

void BattleCommand_Endure(void) {
    u8 *temp_v0;

    if (BattleEffect_RollProtectChance() != 0) {
        temp_v0 = sBattleActiveMons[sBattleAttackerSide];
        (*(u8 *)((u8 *)(temp_v0) + (0xD))) = (u8) ((*(u8 *)((u8 *)(temp_v0) + (0xD))) | 0x20);
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x61U);
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0U);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern void BattleCommand_SeekForwardToOpcode(u8);
void BattleCommand_CheckRollout(void) {
    u8 *temp_v0;

    temp_v0 = sBattleActiveMons[sBattleAttackerSide];
    if ((*(u8 *)((u8 *)(temp_v0) + (0xD))) & 0x40) {
        BattleCommand_SeekForwardToOpcode(2);
        return;
    }
    (*(s8 *)((u8 *)(temp_v0) + (0x12))) = 0;
}

extern u8 sBattleAttackerSide;
extern u8 sBattleMoveFailed;
void BattleCommand_RolloutPower(void) {
    u8 *ptr;
    s32 bit;
    if (!(sBattleActivePartyMons[sBattleAttackerSide][36] & 7)) {
        if (sBattleMoveFailed) {
            ptr = sBattleActiveMons[sBattleAttackerSide];
            ptr[13] &= 0xFFBF;
            return;
        }
        ptr = sBattleActiveMons[sBattleAttackerSide];
        ptr[18]++;
        ptr = sBattleActiveMons[sBattleAttackerSide];
        if (ptr[18] >= 5) {
            ptr[13] &= 0xFFBF;
        } else {
            ptr[13] |= 0x40;
        }
        ptr = sBattleActiveMons[sBattleAttackerSide];
        if (ptr[14] & 1) {
            bit = 1;
        } else {
            bit = 0;
        }
        sBattleCurrentDamage <<= ptr[18] + bit + 31;
        if (sBattleCurrentDamage >= 0x10000) {
            sBattleCurrentDamage = 0xFFFF;
        }
    }
}
void BattleCommand_NoOp084(void) {
}

extern u8 sBattleAttackerSide;
extern u8 sBattleMoveFailed;
void BattleAnim_Table_84186004_000(void) {
    if (sBattleMoveFailed != 0) {
        sBattleActiveMons[sBattleAttackerSide][0x18] = 0;
        return;
    }
    sBattleActiveMons[sBattleAttackerSide][0x18]++;
    if (sBattleActiveMons[sBattleAttackerSide][0x18] >= 6) {
        sBattleActiveMons[sBattleAttackerSide][0x18] = 5;
    }
    if (sBattleActiveMons[sBattleAttackerSide][0x18] > PortRule_FuryCutterMost(5)) sBattleActiveMons[sBattleAttackerSide][0x18] = PortRule_FuryCutterMost(5); // PORT: rule: moves' numbers
    sBattleCurrentDamage <<= sBattleActiveMons[sBattleAttackerSide][0x18] + 0x1F;
    if (sBattleCurrentDamage >= 0x10000) sBattleCurrentDamage = 0xFFFF;
}

s32 BattleEffect_CanApplyAttract(void) {
    u8 first_value;
    u8 second_value;

    if (sBattleMoveFailed != 0) {
        return 0;
    }
    if ((sBattleActiveMons[sBattleDefenderSide][0xF] & 0x60) != 0) {
        return 0;
    }
    if (sBattleActiveMons[sBattleDefenderSide][0xD] & 0x80) {
        return 0;
    }
    first_value = func_80064474(sBattleActivePartyMons[sBattleAttackerSide][0], ((unk_D_84195200 *)sBattleActivePartyMons[sBattleAttackerSide])->unk_16);
    second_value = func_80064474(sBattleActivePartyMons[sBattleDefenderSide][0], ((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_16);
    if (first_value == 0 || second_value == 0 || first_value == second_value) {
        return 0;
    }
    return 1;
}

extern void BattleSnapshot_SetCurrentMoveId(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleDialogue_ArmEvent(u8, u8);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AppendCurrentText(u16);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8, s16, u16, u8, u8);
extern void BattleSnapshot_SetCurrentHitResult(s32);
extern void BattleSnapshot_BuildTargetHitHeader(u8, u8);
extern void BattleSnapshot_QueueMoveFailedOrProtected(u8);

void BattleCommand_Attract(void) {
    if (BattleEffect_CanApplyAttract() != 0) {
        sBattleActiveMons[sBattleDefenderSide][0xD] |= 0x80;
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0);
        BattleSnapshot_AdvanceWriteSlot();
        BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
        BattleDialogue_ArmEvent(sBattleDefenderSide, 5);
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(122);
        if (BattleSnapshot_TryQueueCurrentDialogue(sBattleAttackerSide, -2, 60, 6, 10) == 0) {
            BattleSnapshot_TryQueueCurrentDialogue(sBattleDefenderSide, -2, 60, 5, 10);
        }
        BattleSnapshot_SetCurrentHitResult(5);
        BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    }
    BattleSnapshot_QueueMoveFailedOrProtected(sBattleAttackerSide);
}

extern s8 sBattleCurrentMovePower;

void BattleCommand_ReturnPower(void) {
    sBattleCurrentMovePower = (s8) ((s32) ((*(u8 *)((u8 *)(sBattleActivePartyMons[sBattleAttackerSide]) + (0x1C))) * 0xA) / 25);
}

extern s8 sBattleCurrentMoveType;
// PORT: func_8004C54C is declared in port_types.h
extern u8 Type_GetEffectiveness(u8, u8, u8, s32);
extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern s32 BattleMon_CalcClampedHpFractionHeal(u8 arg0, u8 arg1);
extern u16 BattleMon_RestoreHp(u8 arg0, u16 arg1);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_OrCurrentAnimFlags(u8);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern s8 sBattleCurrentMovePower;
extern u8 sBattleMoveFailed;
void BattleEffect_ApplyPresent(void) {
    u8 random;
    u8 (*table)[2];
    u8 bucket;
    int effectiveness;
    table = (u8 (*)[2])sPresentOutcomeTable;
    if (sBattleMoveFailed != 0) return;
    effectiveness = Type_GetEffectiveness((u8)sBattleCurrentMoveType, sBattleActiveMons[sBattleDefenderSide][1], sBattleActiveMons[sBattleDefenderSide][2], (sBattleActiveMons[sBattleDefenderSide][13] & 8) != 0);
    if (effectiveness != 0) {
        random = BattleRng_NextByte();
        bucket = 0;
        do {
            if ((*table)[0] >= random) {
                sBattleKickCounter = bucket;
                sBattleCurrentMovePower = (*table)[1];
                return;
            }
            bucket++;
            table++;
        } while ((*table)[0] != 255);
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0);
        BattleSnapshot_AdvanceWriteSlot();
        if (*(u16 *)(sBattleActivePartyMons[sBattleDefenderSide] + 38) == *(u16 *)(sBattleActivePartyMons[sBattleDefenderSide] + 40)) {
            BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
            BattleSnapshot_AppendCurrentText(154);
        } else {
            BattleSnapshot_SetCurrentSideChange(sBattleDefenderSide, -1, (s16)BattleMon_RestoreHp(sBattleDefenderSide, (u16)BattleMon_CalcClampedHpFractionHeal(sBattleDefenderSide, 2)), 1);
            func_8004C54C(26, (sBattleActivePartyMons[sBattleDefenderSide] + 52));
            BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
            BattleSnapshot_AppendCurrentText(80);
            func_8004C54C(26, (sBattleActivePartyMons[sBattleAttackerSide] + 52));
        }
        BattleSnapshot_SetCurrentHitResult(5);
        BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_OrCurrentAnimFlags(64);
        BattleSnapshot_AdvanceWriteSlot();
        BattleCommand_TerminateStream();
    }
}

extern u8 Item_GetEffectParam(u8);
extern s8 sBattleCurrentMoveType;
extern s8 sBattleCurrentMovePower;
extern u8 sBattleCurrentMoveEffect;
void BattleDamage_AccumulateBaseDamage(void) {
    u32 damage;
    if (sBattleCurrentMoveEffect == 7 && PortRule_ExplosionHalvesDefense()) sBattleCalcDefenseStat >>= 1; // PORT: rule: Explosion and Defense
    if (sBattleCalcDefenseStat == 0) sBattleCalcDefenseStat++;
    if (((u8)sBattleCurrentMovePower) != 0) {
        const s32 level = PortRule_CriticalLevel(sBattleCalcAttackerLevel, sBattleCritFlag == 1); // PORT: rule: critical-hit damage
        damage = ((level * 2 / 5 + 2) * ((u8)sBattleCurrentMovePower) * sBattleCalcAttackStat / sBattleCalcDefenseStat) / 50;
        if (Item_BoostsType(sBattleAttackerHeldItem, ((u8)sBattleCurrentMoveType)) != 0) {
            damage *= PortRule_ItemBoost(Item_GetEffectParam(sBattleAttackerHeldItem)) + 100; // PORT: rule: items that boost a type
            damage /= 100;
        }
        if (sBattleCritFlag == 1) {
            damage = PortRule_CriticalDamage(damage); // PORT: rule: critical-hit damage, was damage <<= 1
            if (damage >= 65536) damage = 65535;
        }
        sBattleCurrentDamage += damage;
        if (sBattleCurrentDamage >= 999) sBattleCurrentDamage = 996;
        sBattleCurrentDamage += 2;
    }
}

extern u8 sBattleAttackerSide;
extern s8 sBattleCurrentMovePower;
void BattleCommand_FrustrationPower(void) {
    sBattleCurrentMovePower = ((-(s32)sBattleActivePartyMons[sBattleAttackerSide][0x1C] * 10) + 0x9F6) / 25;
}

extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
void BattleCommand_Safeguard(void) {
    if ((((u8 *)sBattleTeams[sBattleAttackerSide])[0xB] & 4) != 0) { BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide); return; }
    ((u8 *)sBattleTeams[sBattleAttackerSide])[0xB] = ((u8 *)sBattleTeams[sBattleAttackerSide])[0xB] | 4; ((u8 *)sBattleTeams[sBattleAttackerSide])[0xC] = 5;
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1); BattleSnapshot_AppendCurrentText(0xA3); BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0); BattleSnapshot_AdvanceWriteSlot();
}

extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void BattleCommand_CheckSafeguard(void) {
    if (((u8 *)sBattleTeams[sBattleDefenderSide])[0xB] & 4) {
        sBattleMoveFailed = 1;
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        BattleSnapshot_AppendCurrentText(0x73);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
        BattleCommand_TerminateStream();
    }
}

void BattleSnapshot_SetCurrentAnimParams(u8, u8);
extern void func_8004C594(s32, s32);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern u8 sBattleAttackerSide;
extern s8 sBattleCurrentMovePower;
void BattleCommand_MagnitudePower(void) {
    u8 value;
    u8 count;
    u8 (*p)[2];
    u32 raw;

    raw = BattleRng_NextByte();
    value = raw;
    p = (u8 (*)[2])sMagnitudePowerTable;
    count = 4;
    if ((*p)[0] < (s32)raw) {
        do {
            count++;
            p++;
        } while ((*p)[0] < value);
    }
    sBattleCurrentMovePower = (*p)[1];
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    func_8004C594(1, count);
    BattleSnapshot_AppendCurrentText(0x6B);
    BattleSnapshot_SetCurrentAnimParams(count, count);
}

extern void Battle_ApplySwitchInState(u8);
extern s32 BattleParty_HasSwitchableMon(u8 arg0);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleCommand_BatonPass(void) {
    u8 *record;
    if (BattleParty_HasSwitchableMon(sBattleAttackerSide) != 0) {
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0);
        BattleSnapshot_AdvanceWriteSlot();
        Port_GlcExtra_NoteReturn(sBattleAttackerSide, 1); // PORT: BATON PASS is Earl's own choice of switch too
        Battle_ApplySwitchInState(sBattleAttackerSide);
        if ((sBattleActivePartyMons[sBattleAttackerSide][0x24] & 7) == 0) {
            record = sBattleActiveMons[sBattleAttackerSide];
            record[0xD] &= 0xFFFE;
        }
        sBattleActiveMons[sBattleAttackerSide][0x15] = 0;
        sBattleActiveMons[sBattleAttackerSide][0x25] = 0;
        BattleMon_ClearBothInfatuation();
        record = sBattleActiveMons[sBattleAttackerSide];
        record[0x11] &= 0xFFE7;
        sBattleActiveMons[sBattleAttackerSide][0x27] = 0;
        sBattleActiveMons[sBattleAttackerSide][0x1B] = 0;
        sBattleActiveMons[sBattleDefenderSide][0x1B] = 0;
    } else {
        BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
    }
}

extern u8 sBattleDefenderSide;
void BattleCommand_PursuitDouble(void) {
    void *rec = sBattleTeams[sBattleDefenderSide];
    u8 *flag = (u8 *) rec + 0x10;
    if (*flag != 0) {
        sBattleCurrentDamage = sBattleCurrentDamage << 1;
        if (sBattleCurrentDamage >= 0x10000) {
            sBattleCurrentDamage = 0xFFFF;
        }
    }
    *flag = 0;
}

extern u8 sBattleAttackerSide;
void BattleCommand_ClearHazards(void) {
    if (sBattleActiveMons[sBattleAttackerSide][0x10] & 0x80) {
        sBattleActiveMons[sBattleAttackerSide][0x10] &= 0xFF7F;
        BattleSnapshot_SetBookmarkedTextMeta(0, sBattleAttackerSide, -1);
        BattleSnapshot_AppendBookmarkedText(0, 0xAC);
    }
    if (((u8 *)sBattleTeams[sBattleAttackerSide])[0xB] & 1) {
        ((u8 *)sBattleTeams[sBattleAttackerSide])[0xB] &= 0xFFFE;
        BattleSnapshot_SetBookmarkedTextMeta(0, sBattleAttackerSide, -1);
        BattleSnapshot_AppendBookmarkedText(0, 0xAD);
    }
    if (sBattleActiveMons[sBattleAttackerSide][0x1B] > 0) {
        sBattleActiveMons[sBattleAttackerSide][0x1B] = 0;
        BattleSnapshot_SetBookmarkedTextMeta(0, sBattleAttackerSide, -1);
        BattleSnapshot_AppendBookmarkedText(0, 0xAB);
    }
    if (PortRule_SpinRaisesSpeed()) { // PORT: rule: moves' numbers, as AncientPower's stats
        BattleStats_ApplyUnguardedStageChange(sBattleAttackerSide, 2, 1, 0);
        if (sBattleStatChangeResult == 0) {
            BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
            BattleText_BindStatName(2);
            BattleSnapshot_AppendCurrentText(0x8F);
            BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x4E);
            BattleSnapshot_AdvanceWriteSlot();
        }
    }
}

extern void BattleSnapshot_SetPrevTextMeta(u8, s16);
extern void BattleSnapshot_AppendPrevText(u16);
extern void BattleSnapshot_SetPrevSideChange(u8, s16, s16, u8);
extern u8 sBattleAttackerSide;
void BattleEffect_HealByWeather(void) {
    u16 amount;
    u8 shift;
    s32 missing;
    s32 healing;
    u16 maximum_hp;
    u16 current_hp;
    u8 *pokemon;
    pokemon = sBattleActivePartyMons[sBattleAttackerSide];
    maximum_hp = *(u16 *)(pokemon + 40);
    current_hp = *(u16 *)(pokemon + 38);
    if (maximum_hp == current_hp) {
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendPrevText(118);
        return;
    }
    switch (((u8 *)sBattleContext)[2500]) {
    case 0:
        shift = 1;
        break;
    case 2:
        shift = 0;
        break;
    case 1:
    case 3:
        shift = 2;
        break;
    }
    missing = maximum_hp - current_hp;
    healing = maximum_hp >> shift;
    if (missing < healing) {
        amount = missing;
    } else {
        amount = healing;
    }
    *(u16 *)(pokemon + 38) = current_hp + amount;
    BattleSnapshot_SetPrevSideChange(sBattleAttackerSide, -1, amount, 1);
    BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendPrevText(80);
}

void BattleCommand_MorningSun(void) {
    BattleEffect_HealByWeather();
}

void BattleCommand_Synthesis(void) {
    BattleEffect_HealByWeather();
}

void BattleCommand_Moonlight(void) {
    BattleEffect_HealByWeather();
}

extern u8 sBattleAttackerSide; extern u8 *sBattleActiveMons[]; extern s8 sBattleCurrentMoveType; extern s8 sBattleCurrentMovePower; extern s32 BattleDamage_CalcHiddenPowerType(u16); extern s32 BattleDamage_CalcHiddenPowerPower(u16); extern void BattleDamage_PrepareAttackDefense(void);
void BattleCommand_HiddenPower(void) {
    u16 val = ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_2E;
    sBattleCurrentMoveType = BattleDamage_CalcHiddenPowerType(val);
    sBattleCurrentMovePower = BattleDamage_CalcHiddenPowerPower(val);
    BattleDamage_PrepareAttackDefense();
}

extern u8 sBattleAttackerSide;
extern void BattleDialogue_ArmEvent(u8, u8);
extern void BattleSnapshot_SetPrevTextMeta(u8, s16);
extern void BattleSnapshot_AppendPrevText(u16);
extern s32 BattleSnapshot_TryQueuePrevDialogue(u8, s16, u16, u8, u8);
void BattleCommand_StartRain(void) {
    (*(u8 *)((u8 *)sBattleContext + 0x9C4)) = 1;
    (*(u8 *)((u8 *)sBattleContext + 0x9C5)) = 5;
    BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
    BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendPrevText(0x23);
    BattleSnapshot_TryQueuePrevDialogue(sBattleAttackerSide, -1, 0x3C, 6, 0xF);
}

void BattleCommand_StartSun(void) {
    (*(u8 *)((u8 *)sBattleContext + 0x9C4)) = 2;
    (*(u8 *)((u8 *)sBattleContext + 0x9C5)) = 5;
    BattleDialogue_ArmEvent(sBattleAttackerSide, 6);
    BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendPrevText(0x8A);
    BattleSnapshot_TryQueuePrevDialogue(sBattleAttackerSide, -1, 0x3C, 6, 0xE);
}

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserAttack(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 0, 1, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserDefense(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 1, 1, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserSpeed(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 2, 1, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserSpAtk(void) { if (PortRule_GrowthRaisesAttack(sBattleCurrentMoveId)) BattleStats_ApplyUnguardedStageChange(sBattleAttackerSide, 0, 1, 0); /* PORT: rule: moves' numbers */ BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 3, 1, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserSpDef(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 4, 1, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserAccuracy(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 5, 1, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserEvasion(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 6, 1, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserAttack2(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 0, 2, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserDefense2(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 1, 2, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserSpeed2(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 2, 2, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserSpAtk2(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 3, 2, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserSpDef2(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 4, 2, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserAccuracy2(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 5, 2, 0); }

extern u8 sBattleAttackerSide; void BattleCommand_RaiseUserEvasion2(void) { BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, 6, 2, 0); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetAttack(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 0, 1, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetDefense(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 1, 1, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetSpeed(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 2, 1, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetSpAtk(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 3, 1, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetSpDef(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 4, 1, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetAccuracy(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 5, 1, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetEvasion(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 6, 1, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetAttack2(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 0, 2, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetDefense2(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 1, 2, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetSpeed2(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 2, 2, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetSpAtk2(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 3, 2, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetSpDef2(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 4, 2, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetAccuracy2(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 5, 2, 1); }

extern u8 sBattleDefenderSide; void BattleCommand_LowerTargetEvasion2(void) { BattleStats_ApplyGuardedStageChange(sBattleDefenderSide, 6, 2, 1); }

extern void BattleSnapshot_BuildStatChangeHeader(u8);
extern void BattleText_BindStatName(u8);
void BattleCommand_EmitStatUpMessage(void) {
    if (sBattleStatChangeResult == 0) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleText_BindStatName(sBattleStatChangeParam & 0xF & 0xFF);
        if (sBattleStatChangeParam & 0xF0) {
            BattleSnapshot_AppendCurrentText(0x90U);
        } else {
            BattleSnapshot_AppendCurrentText(0x8FU);
        }
        BattleSnapshot_BuildStatChangeHeader(sBattleAttackerSide);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleText_BindStatName(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_OrCurrentAnimFlags(u8 arg0);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleDefenderSide;
void BattleCommand_EmitStatDownMessage(void) {
    if (sBattleStatChangeResult == 0) {
        BattleText_BindStatName((u8)(sBattleStatChangeParam & 0xF));
        BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        switch (sBattleCurrentMoveId) {
            case 0x2D:
            case 0x51:
            case 0x67:
            case 0x6C:
            case 0xB2:
            case 0xCC:
            case 0xE6:
                BattleSnapshot_SetCurrentHitResult(5);
            case 0x1C:
            case 0x94:
                BattleSnapshot_AdvanceWriteSlot();
                BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
                if (sBattleStatChangeParam & 0xF0) {
                    BattleSnapshot_AppendCurrentText(0x8E);
                } else {
                    BattleSnapshot_AppendCurrentText(0x8D);
                }
                BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 0x42);
                break;
            case 0x27:
            case 0x2B:
            case 0x86:
            case 0xB8:
                BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
                if (sBattleStatChangeParam & 0xF0) {
                    BattleSnapshot_AppendCurrentText(0x8E);
                } else {
                    BattleSnapshot_AppendCurrentText(0x8D);
                }
                BattleSnapshot_SetCurrentHitResult(6);
                BattleSnapshot_OrCurrentAnimFlags(0x10);
                break;
            default:
                BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
                if (sBattleStatChangeParam & 0xF0) {
                    BattleSnapshot_AppendCurrentText(0x8E);
                } else {
                    BattleSnapshot_AppendCurrentText(0x8D);
                }
                BattleSnapshot_OrCurrentAnimFlags(0x10);
                BattleSnapshot_SetCurrentHitResult(5);
                break;
        }
        BattleSnapshot_AdvanceWriteSlot();
    }
}

void BattleCommand_ReportStatUpFailure(void) {
    switch (sBattleStatChangeResult) {                           /* irregular */
    case 1:
        BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
        return;
    case 2:
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleText_BindStatName(sBattleStatChangeParam & 0xF & 0xFF);
        BattleSnapshot_AppendPrevText(0x63);
        /* fallthrough */
    case 0:
        return;
    }
}

extern void BattleSnapshot_QueueTargetMoveFailed(u8 arg0);
extern void BattleText_BindStatName(u8);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleCommand_ReportStatDownFailure(void) {
    switch (sBattleStatChangeResult) {
    case 1:
        BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
        return;
    case 2:
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleText_BindStatName(sBattleStatChangeParam & 0xF & 0xFF);
        BattleSnapshot_AppendCurrentText(0x64);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    case 3:
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x30);
        BattleSnapshot_BuildTargetMissHeader(sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    case 0:
    default:
        return;
    }
}

extern u8 Move_GetEffectChance(u8);
extern u8 sBattleDefenderSide;
void BattleCommand_RollEffectChance(void) {
    u8 value;

    sBattleSecondaryEffectBlocked = 0;
    if ((sBattleActiveMons[sBattleDefenderSide][0x10] & 0x10) ||
        (value = Move_GetEffectChance(sBattleCurrentMoveId), Port_XcheckEffectRoll(Port_ReplaySteer_Roll(REPLAY_STEER_EFFECT, BattleRng_NextByte(), value)) >= value)) { // PORT: replay steering, xcheck
        sBattleSecondaryEffectBlocked = 1;
    }
}

extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
// PORT: func_8004C54C is declared in port_types.h
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
void BattleCommand_SwapAttackerDefender(void) {
    sBattleAttackerSide = 1 - sBattleAttackerSide;
    sBattleDefenderSide = 1 - sBattleDefenderSide;
    func_8004C54C(0x19, Species_GetName(sBattleActiveMons[sBattleAttackerSide][0]));
    func_8004C54C(0x1A, (sBattleActivePartyMons[sBattleAttackerSide] + 0x34));
    func_8004C54C(0x1B, Species_GetName(sBattleActiveMons[sBattleDefenderSide][0]));
    func_8004C54C(0x1C, (sBattleActivePartyMons[sBattleDefenderSide] + 0x34));
}

void BattleCommand_ApplyGuaranteedFlinch(void) {
    if (sBattleMoveFailed == 0) {
        if ((((u8 *)sBattleActiveMons[sBattleDefenderSide])[0x10] & 0x10) ||
            (((unk_D_84195200 *)sBattleActivePartyMons[sBattleDefenderSide])->unk_24 & 0x27) ||
            (BattleTurn_IsActingFirst() == 0)) {
            sBattleMoveFailed = 1;
            return;
        }
        ((u8 *)sBattleActiveMons[sBattleDefenderSide])[0xF] |= 8;
        ((u8 *)sBattleActiveMons[sBattleDefenderSide])[0x10] &= 0xFFDF;
    }
}

extern s32 BattleStats_CanModifyStage(u8, u8, u8);
extern s32 BattleMon_CalcClampedHpFractionLoss(u8 arg0, u8 arg1);
extern u16 BattleMon_DeductHp(u8, u16);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
void BattleCommand_BellyDrum(void) {
    if (BattleStats_CanModifyStage(sBattleAttackerSide, 0, 0) == 0 || (((u16 *)sBattleActivePartyMons[sBattleAttackerSide])[0x14] >> 1) >= ((u16 *)sBattleActivePartyMons[sBattleAttackerSide])[0x13]) {
        const s32 stages = PortRule_BellyDrumLowHpStages(); // PORT: rule: Belly Drum at half HP or less
        if (stages > 0) BattleStats_ApplyUnguardedStageChange(sBattleAttackerSide, 0, stages, 0); // PORT: (does nothing at the highest stage)
        BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
        return;
    }
    {
        s32 value = BattleMon_DeductHp(sBattleAttackerSide, (u16)BattleMon_CalcClampedHpFractionLoss(sBattleAttackerSide, 1));
        BattleSnapshot_SetCurrentSideChange(sBattleAttackerSide, -1, (s16)-value, 1);
        sBattleActiveMons[sBattleAttackerSide][0x1E] = 0xD;
        BattleStats_RecalculateSingleStat(sBattleAttackerSide, 0);
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x39);
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x41);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

/* mkdraft:BattleCommand_PsychUp begin */
extern u8 sBattleDefenderSide;
extern u8 sBattleAttackerSide;
extern void BattleStats_RecalculateSideStats(u8);
extern void BattleSnapshot_SetPrevTextMeta(u8, s16);
extern void BattleSnapshot_AppendPrevText(u16);
extern void BattleSnapshot_QueueUserMoveFailed(u8);

void BattleCommand_PsychUp(void) {
    s32 var_a1;
    s32 var_v0;
    s32 var_v0_2;

    var_a1 = 0;
    for (var_v0 = 0; var_v0 < 7; var_v0 = (var_v0 + 1) & 0xFF) {
        if (sBattleActiveMons[sBattleDefenderSide][var_v0 + 0x1E] != 7) {
            var_a1 = 1;
            break;
        }
    }
    if (var_a1 != 0) {
        for (var_v0_2 = 0; var_v0_2 < 7; var_v0_2 = (var_v0_2 + 1) & 0xFF) {
            sBattleActiveMons[sBattleAttackerSide][var_v0_2 + 0x1E] = sBattleActiveMons[sBattleDefenderSide][var_v0_2 + 0x1E];
        }
        BattleStats_RecalculateSideStats(sBattleAttackerSide);
        BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendPrevText(0x49);
        return;
    }
    BattleSnapshot_QueueUserMoveFailed(sBattleAttackerSide);
}
/* mkdraft:BattleCommand_PsychUp end */

extern u8 sBattleAttackerSide; extern u8 *sBattleActiveMons[]; void BattleCommand_SetRageFlag(void) { sBattleActiveMons[sBattleAttackerSide][0x10] |= 0x40; }

void BattleCommand_DoubleFlyingDamage(void) {
    if (sBattleActiveMons[sBattleDefenderSide][0xF] & 0x40) {
        sBattleCurrentDamage = sBattleCurrentDamage << 1;
        if (sBattleCurrentDamage >= 0x10000) {
            sBattleCurrentDamage = 0xFFFF;
        }
    }
}

void BattleCommand_DoubleUndergroundDamage(void) {
    if (sBattleActiveMons[sBattleDefenderSide][0xF] & 0x20) {
        sBattleCurrentDamage = sBattleCurrentDamage << 1;
        if (sBattleCurrentDamage >= 0x10000) {
            sBattleCurrentDamage = 0xFFFF;
        }
    }
}

extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
extern u8 sBattleDisplayEffectiveness;
extern u8 Type_GetEffectiveness(u8, u8, u8, s32);
extern u8 Move_GetPower(u8);
extern s32 BattleMove_IsSpecialCategory(u8);
void BattleCommand_MirrorCoat(void) {
    u8 field;
    u8 *rec;

    rec = sBattleActiveMons[sBattleDefenderSide];
    field = rec[0x26];
    sBattleMoveFailed = 1;
    if (field == 0 || field == 0xF3) {
        return;
    }
    if (Type_GetEffectiveness(0x18, rec[1], rec[2], (rec[0xD] & 8) != 0) == 0) {
        sBattleTypeModifier = 0;
        sBattleDisplayEffectiveness = 0;
        return;
    }
    if (BattleTurn_IsActingFirst() != 0) {
        return;
    }
    if (Move_GetPower(field) == 0) {
        return;
    }
    if (BattleMove_IsSpecialCategory(field) != 0) {
        if (sBattleCurrentDamage != 0) {
            sBattleCurrentDamage = sBattleCurrentDamage << 1;
            if (sBattleCurrentDamage >= 0x10000) {
                sBattleCurrentDamage = 0xFFFF;
            }
            sBattleMoveFailed = 0;
        }
    }
}

void BattleCommand_CheckFutureSight(void) {
    u8 *temp_v0;

    temp_v0 = sBattleActiveMons[sBattleAttackerSide];
    if (*(u8 *)((u8 *)temp_v0 + 0x1A) == 1) {
        *(u8 *)((u8 *)temp_v0 + 0x1A) = 0;
        sBattleCurrentDamage = ((unk_D_84195208 *)sBattleActiveMons[sBattleAttackerSide])->unk_30;
        BattleCommand_SeekForwardToOpcode(0x91);
    }
}

extern void BattleSnapshot_QueueTargetMoveFailed(u8 arg0);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern u8 sBattleAttackerSide;
void BattleCommand_FutureSight(void) {
    if (sBattleActiveMons[sBattleAttackerSide][0x29] == 0) {
        sBattleActiveMons[sBattleAttackerSide][0x26] = sBattleCurrentMoveId;
        sBattleActiveMons[sBattleAttackerSide][0x27] = sBattleCurrentMoveId;
    }
    if (sBattleActiveMons[sBattleAttackerSide][0x1A] != 0) {
        sBattleCurrentDamage = 0;
        BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
    } else {
        sBattleActiveMons[sBattleAttackerSide][0x1A] = 4;
        *(s16 *)(sBattleActiveMons[sBattleAttackerSide] + 0x30) = sBattleCurrentDamage;
        sBattleCurrentDamage = 0;
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x80);
        BattleCommand_EmitMoveUseAnim();
    }
    BattleCommand_TerminateStream();
}

void BattleCommand_DoubleMinimizeDamage(void) {
    if (sBattleActiveMons[sBattleDefenderSide][0x2A] != 0) {
        sBattleCurrentDamage = sBattleCurrentDamage << 1;
        if (sBattleCurrentDamage >= 0x10000) {
            sBattleCurrentDamage = 0xFFFF;
        }
    }
}


void BattleCommand_SkipSunCharge(void) {
    if ((*(u8 *)((u8 *)(sBattleContext) + (0x9C4))) == 2) {
        BattleCommand_SeekForwardToOpcode(0x31);
    }
}

void BattleCommand_ThunderAccuracy(void) {
    u8 value = *(u8 *)((u8 *)sBattleContext + 0x9C4);
    if (value != 1) {
        if (value == 2) {
            sBattleCurrentMoveAccuracy = 0x80;
        }
    } else {
        sBattleCurrentMoveAccuracy = 0xFF;
    }
}

void BattleCommand_Teleport(void) {
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    BattleSnapshot_AppendCurrentText(0xB5U);
    BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
    BattleSnapshot_AdvanceWriteSlot();
}

extern void BattleSnapshot_SetCurrentPartyMember(u8, u8);
void BattleCommand_BeatUp(void) {
    u8 slot;
    sBattleCurrentDamage = 0;
    if ((sBattleActiveMons[sBattleAttackerSide][15] & 0x4) == 0) {
        sBattleActiveMons[sBattleAttackerSide][18] = 0;
        sBattleBeatUpDidHit = 0;
    }
    slot = sBattleActiveMons[sBattleAttackerSide][18];
    if (*(u16 *)(((u8 *)sBattleTeams[sBattleAttackerSide] + (u32)slot * 88) + 62) == 0 || ((u8 *)sBattleTeams[sBattleAttackerSide] + (u32)slot * 88)[60] != 0) {
        BattleCommand_SeekForwardToOpcode(13);
        return;
    }
    sBattleBeatUpDidHit = 1;
    sBattleCalcAttackStat = *(u16 *)(((u8 *)sBattleTeams[sBattleAttackerSide] + (u32)slot * 88) + 66);
    sBattleCalcDefenseStat = *(u16 *)(sBattleActiveMons[sBattleDefenderSide] + 52);
    sBattleCalcAttackerLevel = ((u8 *)sBattleTeams[sBattleAttackerSide] + (u32)slot * 88)[53];
    BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
    func_8004C54C(26, ((u8 *)sBattleTeams[sBattleAttackerSide] + (u32)slot * 88 + 76));
    BattleSnapshot_AppendCurrentText(52);
    BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0);
    if (sBattleActiveMons[sBattleAttackerSide][15] & 0x4) {
        BattleSnapshot_SetCurrentAnimParams((u8)(*(s32 *)(sBattleActiveMons[sBattleAttackerSide] + 76) - slot), (u8)(*(s32 *)(sBattleActiveMons[sBattleAttackerSide] + 76) - 1));
    } else {
        BattleSnapshot_SetCurrentAnimParams(0, 1);
    }
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    BattleSnapshot_SetCurrentPartyMember(sBattleAttackerSide, slot);
    BattleSnapshot_AdvanceWriteSlot();
}

extern u8 sBattleAttackerSide;
void BattleCommand_ScaleRageDamage(void) {
    sBattleCurrentDamage *= sBattleActiveMons[sBattleAttackerSide][0x1D] + 1;
    if (sBattleCurrentDamage >= 0x10000) {
        sBattleCurrentDamage = 0xFFFF;
    }
}

extern u8 Type_GetEffectiveness(u8, u8, u8, s32);
void BattleCommand_CheckFixedDmgImmunity(void) {
    u8 *temp_v0;

    temp_v0 = sBattleActiveMons[sBattleDefenderSide];
    if (Type_GetEffectiveness(sBattleCurrentMoveType,
                      *(u8 *)((u8 *)temp_v0 + 1),
                      *(u8 *)((u8 *)temp_v0 + 2),
                      ((*(u8 *)((u8 *)temp_v0 + 0xD) & 8) != 0)) == 0) {
        sBattleCurrentDamage = 0;
        sBattleTypeModifier = 0;
        sBattleDisplayEffectiveness = 0;
        sBattleMoveFailed = 1;
    }
}

extern void BattleText_BindStatName(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleAttackerSide;
extern u8 sBattleMoveFailed;
void BattleCommand_AllStatsUp(void) {
    s32 done = 0;
    s32 i;
    for (i = 0; i < 5; i = (i + 1) & 0xFF) {
        sBattleMoveFailed = 0;
        BattleStats_ApplyGuardedStageChange(sBattleAttackerSide, (u8)i, 1, 0);
        if (sBattleStatChangeResult == 0) done = 1;
    }
    if (done != 0) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleText_BindStatName(7);
        BattleSnapshot_AppendCurrentText(0x8F);
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0x4E);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern void BattleCommand_EmitStandardImpact();
extern u8 sBattleMoveFailed;
extern void BattleSnapshot_QueueTargetMoveFailed(u8);
void BattleCommand_EmitBideImpact(void) {
    if (sBattleMoveFailed != 0) {
        if (sBattleTypeModifier & 0x7F) {
            BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
            return;
        }
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x66U);
        BattleSnapshot_BuildTargetMissHeader((s32) sBattleDefenderSide, sBattleCurrentMoveId);
        BattleSnapshot_AdvanceWriteSlot();
        return;
    }
    BattleCommand_EmitStandardImpact();
}


void BattleCommand_BeatUpFailText(void) {
    if (sBattleBeatUpDidHit == 0) {
        BattleSnapshot_QueueTargetMoveFailed(sBattleAttackerSide);
    }
}

void BattleCommand_ZeroDamageOnMiss(void) {
    if (sBattleMoveFailed != 0) sBattleCurrentDamage = 0;
}

void BattleCommand_ApplyTriAttackStatus(void) {
    u8 val;

    BattleCommand_RollEffectChance();
    do {
        val = BattleUtil_SwapByteNibbles(BattleRng_NextByte()) & 3;
    } while (val == 0);
    val = Port_ReplaySteer_Pick(REPLAY_STEER_TRI_ATTACK, val); // PORT: replay steering (1 paralysis, 2 freeze, 3 burn)
    switch (val) {
    case 1:
        BattleEffect_ApplySecondaryParalyze();
        break;
    case 2:
        BattleEffect_ApplySecondaryFreeze();
        break;
    case 3:
        BattleEffect_ApplySecondaryBurn();
        break;
    }
}

extern void BattleDamage_CacheEffectiveness();
void BattleCommand_SyncFirstHitEff(void) {
    if (!((*(u8 *)((u8 *)(sBattleActiveMons[sBattleAttackerSide]) + (0xF))) & 4)) {
        BattleDamage_CacheEffectiveness();
    }
}

extern u8 sBattleAttackerSide; extern u8 *sBattleActiveMons[]; void BattleCommand_ResetLoopCounter(void) { sBattleActiveMons[sBattleAttackerSide][0x12] = 0; }

void BattleCommand_SetDefenseCurlFlag(void) { sBattleActiveMons[sBattleAttackerSide][0xE] |= 1; }

extern void BattleSnapshot_SetCurrentHitResult(s32);
void BattleSnapshot_SetCurrentMoveId(u8 arg0);
void BattleSnapshot_BookmarkWriteSlot(u8 arg0);
void BattleCommand_EmitMoveUseAnim(void) {
    if (sBattleMoveFailed != 0) {
        BattleSnapshot_SetCurrentHitResult(1);
    }
    if ((sBattleCurrentMoveId == 0xAD) && !((*(u8 *)((u8 *)(sBattleActivePartyMons[sBattleAttackerSide]) + (0x24))) & 7)) {
        BattleSnapshot_BuildUserActionFailHeader(sBattleAttackerSide);
    } else {
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0U);
    }
    BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
    BattleSnapshot_BookmarkWriteSlot(0U);
    BattleSnapshot_AdvanceWriteSlot();
}

void BattleSnapshot_AppendCritOrOhkoMessage(u8);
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

s32 func_800630C0(u8);                              /* extern */
// PORT: BattleMoveState_CopyPartyStatToRecord is declared in fragment79.h

void BattleCommand_EmitStandardImpact(void) {
    BattleSnapshot_AppendCritOrOhkoMessage(sBattleDefenderSide);
    BattleSnapshot_AppendEffectivenessMessage(sBattleDefenderSide);
    BattleSnapshot_AppendEndureOrBandMessage(sBattleDefenderSide);
    BattleSnapshot_AppendSubstituteHitMessage(sBattleDefenderSide);
    if (sBattleCurrentMoveId == 6) {
        BattleSnapshot_SetCurrentTextMeta(sBattleAttackerSide, -1);
        BattleSnapshot_AppendCurrentText(0x88U);
    }
    BattleSnapshot_UpdateCurrentHitResult();
    BattleSnapshot_SetCurrentSideChange(sBattleDefenderSide, -1, (s16) ((s16) sBattleLastAppliedDamage * -1), 2U);
    if ((s16) sBattleLastAppliedDamage == M2C_FIELD(sBattleActivePartyMons[sBattleDefenderSide], u16 *, 0x28)) {
        if (BattleDialogue_CanComSpeak(sBattleDefenderSide) != 0) {
            BattleDialogue_ArmEvent(sBattleDefenderSide, 1U);
        } else if (BattleDialogue_CanComSpeak(sBattleAttackerSide) != 0) {
            BattleDialogue_ArmEvent(sBattleAttackerSide, 2U);
        }
    }
    if ((s16) sBattleLastAppliedDamage > 0) {
        if (M2C_FIELD(sBattleTeams[sBattleAttackerSide], u8 *, 0x49A) != 0) {
            if (func_800630C0(sBattleCurrentMoveId) != 0) {
                BattleMoveState_CopyPartyStatToRecord(sBattleDefenderSide, M2C_FIELD(sBattleTeams[sBattleDefenderSide], u8 *, 0xA), 1);
            } else {
                BattleMoveState_CopyPartyStatToRecord(sBattleDefenderSide, M2C_FIELD(sBattleTeams[sBattleDefenderSide], u8 *, 0xA), 4);
            }
        }
        if (M2C_FIELD(sBattleTeams[sBattleDefenderSide], u8 *, 0x49A) != 0) {
            if (func_800630C0(sBattleCurrentMoveId) != 0) {
                BattleMoveState_CopyPartyStatToRecord(sBattleAttackerSide, M2C_FIELD(sBattleTeams[sBattleAttackerSide], u8 *, 0xA), 0);
            } else {
                BattleMoveState_CopyPartyStatToRecord(sBattleAttackerSide, M2C_FIELD(sBattleTeams[sBattleAttackerSide], u8 *, 0xA), 3);
            }
        }
    }
    BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
    BattleSnapshot_BookmarkWriteSlot(2U);
    BattleSnapshot_AdvanceWriteSlot();
    BattleSnapshot_QueueSubstituteBreak(sBattleDefenderSide);
}

void BattleSnapshot_SetCurrentMoveId(u8 arg0);
void BattleSnapshot_SetCurrentAnimParams(u8 arg0, u8 arg1);
void BattleCommand_EmitTripleKickAnim(void) {
    s32 temp_v1;
    u8 *temp_v0;

    if ((*(u8 *)((u8 *)(sBattleActiveMons[sBattleAttackerSide]) + (0xF))) & 4) {
        BattleSnapshot_BuildCurrentHeader(sBattleAttackerSide, 0U);
        BattleSnapshot_SetCurrentMoveId(sBattleCurrentMoveId);
        temp_v0 = sBattleActiveMons[sBattleAttackerSide];
        temp_v1 = (*(s32 *)((u8 *)(temp_v0) + (0x4C)));
        BattleSnapshot_SetCurrentAnimParams((temp_v1 - (*(u8 *)((u8 *)(temp_v0) + (0x12)))) & 0xFF, (temp_v1 - 1) & 0xFF);
        BattleSnapshot_AdvanceWriteSlot();
    }
}

void BattleSnapshot_AppendCritOrOhkoMessage(u8);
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

void BattleCommand_EmitMultiHitImpact(void) {
    s32 temp_v1;
    u8 *var_v0;
    u8 var_a2;

    BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
    BattleSnapshot_AppendCritOrOhkoMessage(sBattleDefenderSide);
    var_v0 = sBattleActiveMons[sBattleAttackerSide];
    if (!(M2C_FIELD(var_v0, u8 *, 0xF) & 4)) {
        BattleSnapshot_AppendEffectivenessMessage(sBattleDefenderSide);
        BattleSnapshot_SetCurrentAnimParams(0U, 1U);
        BattleSnapshot_BookmarkWriteSlot(1U);
    } else {
        var_a2 = M2C_FIELD(var_v0, u8 *, 0x12);
        if (var_a2 == 1) {
            BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
            if (sBattleCurrentMoveId != 0xFB) {
                func_8004C594(1, M2C_FIELD(sBattleActiveMons[sBattleAttackerSide], s32 *, 0x4C));
                BattleSnapshot_AppendCurrentText(0x9CU);
            }
            BattleSnapshot_AppendEndureOrBandMessage(sBattleDefenderSide);
            var_v0 = sBattleActiveMons[sBattleAttackerSide];
            var_a2 = M2C_FIELD(var_v0, u8 *, 0x12);
        }
        temp_v1 = M2C_FIELD(var_v0, s32 *, 0x4C);
        BattleSnapshot_SetCurrentAnimParams((temp_v1 - var_a2) & 0xFF, (temp_v1 - 1) & 0xFF);
    }
    BattleSnapshot_AppendSubstituteHitMessage(sBattleDefenderSide);
    BattleSnapshot_UpdateCurrentHitResult();
    BattleSnapshot_SetCurrentSideChange(sBattleDefenderSide, -1, (s16) ((s16) sBattleLastAppliedDamage * -1), 2U);
    BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId);
    BattleSnapshot_AdvanceWriteSlot();
    BattleSnapshot_QueueSubstituteBreak(sBattleDefenderSide);
}

extern void BattleSnapshot_AppendCritOrOhkoMessage(u8);
extern void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleDefenderSide;
void BattleCommand_EmitTrappingImpact(void) { BattleSnapshot_AppendCritOrOhkoMessage(sBattleDefenderSide); BattleSnapshot_AppendEffectivenessMessage(sBattleDefenderSide); BattleSnapshot_AppendEndureOrBandMessage(sBattleDefenderSide); BattleSnapshot_AppendSubstituteHitMessage(sBattleDefenderSide); if (sBattleActiveMons[sBattleDefenderSide][0x1B] == 0 || !(sBattleActiveMons[sBattleDefenderSide][0x10] & 0x10) || *(s16 *)&sBattleLastAppliedDamage < ((u16 *)sBattleActivePartyMons[sBattleDefenderSide])[0x13]) { BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1); switch (sBattleCurrentMoveId) { case 0x14: BattleSnapshot_AppendCurrentText(0xA0); break; case 0x23: BattleSnapshot_AppendCurrentText(0x72); break; case 0x53: BattleSnapshot_AppendCurrentText(0xB7); break; case 0x80: BattleSnapshot_AppendCurrentText(0x53); break; case 0xFA: BattleSnapshot_AppendCurrentText(0xB7); break; } } BattleSnapshot_UpdateCurrentHitResult(); BattleSnapshot_SetCurrentSideChange(sBattleDefenderSide, -1, (s16)(-*(s16 *)&sBattleLastAppliedDamage), 2); BattleSnapshot_BuildTargetHitHeader(sBattleDefenderSide, sBattleCurrentMoveId); BattleSnapshot_AdvanceWriteSlot(); BattleSnapshot_QueueSubstituteBreak(sBattleDefenderSide); }

void BattleCommand_EmitSelfStatUpAnim(void) {
    u32 value;

    if (sBattleStatChangeResult == 0) {
        switch (sBattleCurrentMoveId) {
        case 14:
        case 96:
        case 97:
        case 104:
        case 106:
        case 107:
        case 110:
        case 111:
        case 112:
        case 133:
        case 151:
        case 159:
            BattleCommand_EmitStatUpMessage();
            break;
        default:
            BattleSnapshot_SetPrevTextMeta(sBattleAttackerSide, -1);
            BattleSnapshot_OrPrevAnimFlags(8);
            value = sBattleStatChangeParam;
            if (value & 0xF0) {
                BattleText_BindStatName(value & 0xF);
                BattleSnapshot_AppendPrevText(144);
            } else {
                BattleText_BindStatName(value & 0xF);
                BattleSnapshot_AppendPrevText(143);
            }
            break;
        }
    }
}

extern void BattleText_BindStatName(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleDefenderSide;
void BattleCommand_EmitSecondaryStatDown(void) {
    if (sBattleStatChangeResult == 0) {
        BattleSnapshot_BuildCurrentHeader(sBattleDefenderSide, 0x42);
        BattleSnapshot_SetCurrentTextMeta(sBattleDefenderSide, -1);
        {
            int status = sBattleStatChangeParam;
            u8 low = status & 0xF;
            if (status & 0xF0) {
                BattleText_BindStatName(low);
                BattleSnapshot_AppendCurrentText(0x8E);
            } else {
                BattleText_BindStatName(low);
                BattleSnapshot_AppendCurrentText(0x8D);
            }
        }
        BattleSnapshot_AdvanceWriteSlot();
    }
}

extern void (*sBattleCommandHandlers[])(void);
void BattleCommand_RunSequence(void) {
    s32 command = sBattleCommandStream[0];
    sBattleCommandCursor = 0;
    while (command < 254 && sBattleCommandCursor < 27) {
        sBattleCommandHandlers[command]();
        sBattleCommandCursor++;
        command = sBattleCommandStream[sBattleCommandCursor];
    }
}

void Battle_RunSideCommandSequence(u8 arg0) {
    if (((u8 *)sBattleTeams[arg0])[16] == 0) {
        sBattleAttackerSide = arg0;
        sBattleDefenderSide = 1 - arg0;
        sBattleAttackerHeldItem = sBattleActivePartyMons[sBattleAttackerSide][1];
        sBattleDefenderHeldItem = sBattleActivePartyMons[sBattleDefenderSide][1];
        BattleText_BindActiveMonNames(sBattleAttackerSide);
        func_8004C54C(42, Item_GetName(sBattleActivePartyMons[sBattleDefenderSide][1]));
        sBattleTurnAborted = 0;
        BattleSnapshot_ClearBookmarks();
        BattleTurn_CheckMoveStatus();
        if (sBattleTurnAborted == 0) {
            s32 aside; // PORT
            BattleMove_PrepareActiveMoveStream();
            aside = PortRule_SubstituteSteps(1); // PORT: rule: moves' numbers
            BattleCommand_RunSequence();
            if (aside) PortRule_SubstituteSteps(0); // PORT: rule: moves' numbers
        }
    }
}

// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern u8 sBattleMoveFailed;

void Battle_ProcessBerserkGene(void) {
    s32 i;
    s32 ret;
    u8 t;

    for (i = 0; i != 2; i++) {
        if (sBattleActivePartyMons[i][1] == 152) {
            sBattleActivePartyMons[i][1] = 0;
            sBattleActiveMons[i][0xF] |= 0x80;
            ret = BattleRng_NextByte();
            t = i;
            sBattleActiveMons[i][0x13] = (ret & 3) + 2;
            sBattleMoveFailed = 0;
            sBattleSecondaryEffectBlocked = 0;
            BattleStats_ApplyGuardedStageChange(t, 0, 2, 0);
            BattleSnapshot_SetCurrentTextMeta(t, -1);
            func_8004C54C(26, sBattleActivePartyMons[i] + 0x34);
            func_8004C54C(42, Text_GetString(8, 151));
            BattleSnapshot_AppendCurrentText(151);
            func_8004C54C(28, sBattleActivePartyMons[i] + 0x34);
            BattleSnapshot_AppendCurrentText(94);
            BattleSnapshot_BuildCurrentHeader(t, 65);
            BattleSnapshot_AdvanceWriteSlot();
        }
    }
}

#include "color_adjustment.h"
extern ColorAdjustment Model_ComputeNicknameColorVariant(u8 *);
extern u16 Pokemon_GetDisplaySpecies(u8 *);
extern void BattleCom_ClearSideTrackedFlag(u8, u8);
extern void BattleMoveState_CopySelectedMoves(u8);
extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
void Battle_InitializeActivePokemon(u8 arg0, u8 arg1) {
    u8 *base = (u8 *)sBattleTeams[arg0];
    u8 *rec = (u8 *)sBattleTeams[arg0];
    u8 *out = sBattleActiveMons[arg0];
    rec += (u32)arg1 * 0x58;
    rec += 0x18;
    base[0xA] = arg1;
    sBattleActivePartyMons[arg0] = rec;
    out[0] = rec[0];
    *(u16 *)(out + 0x2C) = Pokemon_GetDisplaySpecies(rec);
    out[1] = Pokemon_GetType1(rec[0]);
    out[2] = Pokemon_GetType2(rec[0]);
    _bcopy(rec + 2, out + 5, 4);
    _bcopy(rec + 0x18, out + 9, 4);
    *(u16 *)(out + 0x2E) = *(u16 *)(rec + 0x16);
    *(u16 *)(out + 0x32) = *(u16 *)(rec + 0x2A);
    *(u16 *)(out + 0x34) = *(u16 *)(rec + 0x2C);
    *(u16 *)(out + 0x36) = *(u16 *)(rec + 0x2E);
    *(u16 *)(out + 0x38) = *(u16 *)(rec + 0x30);
    *(u16 *)(out + 0x3A) = *(u16 *)(rec + 0x32);
    *(u16 *)(out + 0x3C) = *(u16 *)(rec + 0x2A);
    *(u16 *)(out + 0x3E) = *(u16 *)(rec + 0x2C);
    *(u16 *)(out + 0x40) = *(u16 *)(rec + 0x2E);
    *(u16 *)(out + 0x42) = *(u16 *)(rec + 0x30);
    *(u16 *)(out + 0x44) = *(u16 *)(rec + 0x32);
    *(u16 *)(out + 0x48) = *(u16 *)(rec + 0x26);
    *(ColorAdjustment *)(out + 0x50) = Model_ComputeNicknameColorVariant(rec);
    PortCheat_InitStats(arg0); // PORT: cheats Perfect stats / Opponent minimum stats (cheats_battle.c)
    if (rec[0x24] & 0x40) *(u16 *)(out + 0x40) >>= PortRule_ParalysisShift(2); // PORT: rule: Speed under paralysis
    if (rec[0x24] & 0x10) *(u16 *)(out + 0x3C) >>= 1;
    BattleCom_ClearSideTrackedFlag(arg0, 1);
    BattleMoveState_CopySelectedMoves(arg0);
    func_8004C54C(0x19, Species_GetName(rec[0]));
    func_8004C54C(0x1A, (rec + 0x34));
    { u8 **opponent = &sBattleActivePartyMons[1 - arg0]; /* PORT: the other side (was a 4-byte stride) */
      func_8004C54C(0x1B, Species_GetName((*opponent)[0]));
      func_8004C54C(0x1C, (*opponent + 0x34)); }
    BattleSnapshot_SetCurrentSideChange(arg0, -1, (s32)arg1, 4);
}

extern void Battle_InitializeActivePokemon(u8, u8);
void Battle_SwitchToSelectedPokemon(u8 arg0) {
    Battle_InitializeActivePokemon(arg0, ((u8 *) sBattleTeams[arg0])[0] - 4);
}

extern u16 BattleMon_DeductHp(u8 arg0, u16 arg1);
extern void BattleText_BindActiveMonNames(u8 arg0);
extern s32 BattleMon_CalcClampedHpFractionLoss(u8 arg0, u8 arg1);
extern u16 BattleMon_RestoreHp(u8 arg0, u16 arg1);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
s32 Battle_ApplyResidualStatusDamage(u8 side) {
    u16 amount;
    if (((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 == 0) return 0;
    PortCheat_CureStatus(side); // PORT: cheat Status always good (src/port/enhancements/cheats_battle.c)
    BattleText_BindActiveMonNames(side);
    if (sBattleActivePartyMons[side][36] & 8) {
        BattleSnapshot_SetCurrentTextMeta(side, -1);
        BattleSnapshot_AppendCurrentText(44);
        if (sBattleActiveMons[side][17] & 1) {
            sBattleActiveMons[side][20]++;
            amount = (((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_28 >> PortRule_ToxicShift(4)) * sBattleActiveMons[side][20]; // PORT: rule: damage from Toxic
            BattleSnapshot_BuildCurrentHeader(side, 61);
        } else {
            amount = BattleMon_CalcClampedHpFractionLoss(side, 3);
            BattleSnapshot_BuildCurrentHeader(side, 60);
        }
        amount = BattleMon_DeductHp(side, amount);
        BattleSnapshot_SetCurrentSideChange(side, -1, (s16)-amount, 1);
        BattleSnapshot_AdvanceWriteSlot();
    } else if (sBattleActivePartyMons[side][36] & 16) {
        BattleSnapshot_SetCurrentTextMeta(side, -1);
        BattleSnapshot_AppendCurrentText(189);
        amount = BattleMon_CalcClampedHpFractionLoss(side, PortRule_BurnShift(3)); // PORT: rule: damage from a burn
        amount = BattleMon_DeductHp(side, amount);
        BattleSnapshot_SetCurrentSideChange(side, -1, (s16)-amount, 1);
        BattleSnapshot_BuildCurrentHeader(side, 62);
        BattleSnapshot_AdvanceWriteSlot();
    }
    if (((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 == 0) return 0;
    if (sBattleActiveMons[side][16] & 128) {
        amount = BattleMon_CalcClampedHpFractionLoss(side, 3);
        amount = BattleMon_DeductHp(side, amount);
        BattleSnapshot_SetCurrentSideChange(side, -1, (s16)-amount, 1);
        amount = BattleMon_RestoreHp(1 - side, amount);
        BattleSnapshot_SetCurrentSideChange(1 - side, -1, (s16)amount, 1);
        BattleSnapshot_SetCurrentTextMeta(side, -1);
        BattleSnapshot_AppendCurrentText(187);
        BattleSnapshot_BuildCurrentHeader(side, 63);
        BattleSnapshot_AdvanceWriteSlot();
    }
    if (((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 == 0) return 0;
    if (sBattleActiveMons[side][13] & 1) {
        amount = BattleMon_CalcClampedHpFractionLoss(side, 2);
        amount = BattleMon_DeductHp(side, amount);
        BattleSnapshot_SetCurrentSideChange(side, -1, (s16)-amount, 1);
        BattleSnapshot_SetCurrentTextMeta(side, -1);
        BattleSnapshot_AppendCurrentText(31);
        BattleSnapshot_BuildCurrentHeader(side, 64);
        BattleSnapshot_AdvanceWriteSlot();
    }
    if (((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 == 0) return 0;
    if (sBattleActiveMons[side][13] & 2) {
        amount = BattleMon_CalcClampedHpFractionLoss(side, 2);
        amount = BattleMon_DeductHp(side, amount);
        BattleSnapshot_SetCurrentSideChange(side, -1, (s16)-amount, 1);
        BattleSnapshot_SetCurrentTextMeta(side, -1);
        BattleSnapshot_AppendCurrentText(139);
        BattleSnapshot_BuildCurrentHeader(side, 67);
        BattleSnapshot_AdvanceWriteSlot();
    }
    if (((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 == 0) return 0;
    return 1;
}

extern s32 BattleMon_CalcClampedHpFractionLoss(u8, u8);
extern u16 BattleMon_DeductHp(u8, u16);
// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void Battle_ApplySpikesDamage(u8 arg0) {
    u16 v0;
    s16 result;

    PortRule_PoisonedComesIn(arg0); // PORT: rule: Toxic after switching
    if (((u8 *) sBattleTeams[arg0])[0xB] & 1) {
        if (BattleMon_HasType(arg0, 2) == 0) {
            func_8004C54C(0x1A, sBattleActivePartyMons[arg0] + 0x34);
            BattleSnapshot_SetCurrentTextMeta(arg0, -1);
            BattleSnapshot_AppendCurrentText(0x71);
            BattleSnapshot_BuildCurrentHeader(arg0, 0x46);
            v0 = PortRule_SpikesDamage(arg0, BattleMon_CalcClampedHpFractionLoss(arg0, 3)); // PORT: rule: Spikes
            result = -BattleMon_DeductHp(arg0, v0);
            BattleSnapshot_SetCurrentSideChange(arg0, -1, result, 1);
            BattleSnapshot_AdvanceWriteSlot();
        }
    }
}

u8 BattleMove_GetCurrentPriority(u8 side) {
    u8 *table = sMoveEffectPriorities;
    s32 effect = Move_GetEffect(((u8 *)sBattleTeams[side])[1]);
    const u8 move = ((u8 *)sBattleTeams[side])[1]; // PORT: rule: moves that go first or last, in the three returns
    if (move == 233) return PortRule_Priority(0, move); // PORT: rule
    while (table[0] != 255) {
        if (effect == table[0]) return PortRule_Priority(table[1], move); // PORT: rule
        table += 2;
    }
    return PortRule_Priority(1, move); // PORT: rule
}

extern u8 BattleMove_GetCurrentPriority(u8);
s32 Battle_CompareMovePriority(void) {
    u8 first;
    s32 second;

    first = BattleMove_GetCurrentPriority(0);
    second = BattleMove_GetCurrentPriority(1);
    if (second == first) {
        return 0;
    }
    if (second < (s32)first) {
        return 1;
    }
    return 2;
}

s32 Battle_CompareSpeedOrder(void) {
    Port_EnhSpeedCompared(); // PORT: Speed orders the turn: speed estimates (src/port/enhancements/battle_cards.c)
    u16 y = ((unk_D_84195208 *)sBattleActiveMons[0])->unk_40;
    u16 x = ((unk_D_84195208 *)sBattleActiveMons[1])->unk_40;
    if (y == x) {
        if (BattleRng_NextByte() < 0x80) {
            return 1;
        }
        return 2;
    }
    if (x < y) {
        return 1;
    }
    return 2;
}

extern u8 Item_GetEffectParam(u8);
extern u8 Item_GetEffect(u8);
s32 Battle_SelectTurnOrder(void) {
    s32 quick[2];
    s32 action;
    u8 chance;
    const s32 invalidAction = 255;
    action = ((u8 *)sBattleTeams[0])[0];
    if (!(action < 4 || invalidAction == action)) {
        action = ((u8 *)sBattleTeams[1])[0];
        if (!(action < 4 || invalidAction == action)) return 5;
        return 3;
    }
    action = ((u8 *)sBattleTeams[1])[0];
    if (!(action < 4 || invalidAction == action)) return 4;
    // PORT: the N64 returns Battle_CompareMovePriority's result (still in v0) when it is not 0, 1 or 2; C falls off the end
    action = Battle_CompareMovePriority();
    switch (action) {
    case 0:
        quick[0] = Item_GetEffect(sBattleActivePartyMons[0][1]) == 74;
        quick[1] = Item_GetEffect(((u8 *)sBattleActivePartyMon1)[1]) == 74;
        if (BattleRng_NextByte() & 1) {
            if (quick[0]) {
                chance = Item_GetEffectParam(sBattleActivePartyMons[0][1]);
                if (BattleRng_NextByte() < chance) return 1;
            }
            if (quick[1]) {
                chance = Item_GetEffectParam(((u8 *)sBattleActivePartyMon1)[1]);
                if (BattleRng_NextByte() < chance) return 2;
            }
            return Battle_CompareSpeedOrder();
        } else {
            if (quick[1]) {
                chance = Item_GetEffectParam(((u8 *)sBattleActivePartyMon1)[1]);
                if (BattleRng_NextByte() < chance) return 2;
            }
            if (quick[0]) {
                chance = Item_GetEffectParam(sBattleActivePartyMons[0][1]);
                if (BattleRng_NextByte() < chance) return 1;
            }
            return Battle_CompareSpeedOrder();
        }
    case 1: return 1;
    case 2: return 2;
    }
    return action; // PORT: v0
}

extern void Battle_ResolveOpponentFaint(u8);
void Battle_CheckActiveFaints(void) {
    if ((*(u16 *)((u8 *)(*sBattleActivePartyMons) + (0x26))) == 0) {
        Battle_ResolveOpponentFaint(1);
    }
    if ((*(u16 *)((u8 *)(sBattleActivePartyMon1) + (0x26))) == 0) {
        Battle_ResolveOpponentFaint(0);
    }
}

// PORT: func_8004C54C is declared in port_types.h
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern u8 sBattleMoveFailed;
extern u8 sBattleDisplayCritResult;
extern u8 sBattleDisplayEffectiveness;
void Battle_ResolveFutureSight(void) {
    s32 side;
    s32 other;
    u8 saved;
    for (side = 0; side < 2; side++) {
        if (sBattleActiveMons[side][26] != 0) {
            sBattleActiveMons[side][26]--;
            if (sBattleActiveMons[side][26] == 1) {
                sBattleAttackerSide = side;
                other = 1 - side;
                sBattleDefenderSide = other;
                if (*(u16 *)(sBattleActivePartyMons[sBattleDefenderSide] + 38) > 0) {
                    // PORT: Focus Band / Future Sight fix (hippodrome-utils game_specific/2/FOCUS_BAND_FUTURE_SIGHT_FIX):
                    // the original keeps the held-item cache of the turn's last move, so the Focus Band check reads
                    // that move's defender's item. Reload it from the active rows for this hit, as
                    // Battle_RunSideCommandSequence does, and put the old cache back afterwards.
                    s32 fixItems = Port_Enh_FocusBandFutureSightFixEnabled();
                    u8 savedAtkItem = sBattleAttackerHeldItem;
                    u8 savedDefItem = sBattleDefenderHeldItem;
                    if (fixItems) {
                        sBattleAttackerHeldItem = sBattleActivePartyMons[sBattleAttackerSide][1];
                        sBattleDefenderHeldItem = sBattleActivePartyMons[sBattleDefenderSide][1];
                        func_8004C54C(42, Item_GetName(sBattleDefenderHeldItem));
                    }
                    saved = ((u8 *)sBattleTeams[side])[1];
                    ((u8 *)sBattleTeams[side])[1] = 248;
                    func_8004C54C(28, (sBattleActivePartyMons[sBattleDefenderSide] + 52));
                    BattleMove_PrepareActiveMoveStream();
                    sBattleMoveFailed = 0;
                    sBattleTypeModifier = 10;
                    sBattleDisplayEffectiveness = 10;
                    sBattleDisplayCritResult = 0;
                    sBattleSubstituteHitState = 0;
                    sBattleSurvivalTrigger = 0;
                    sBattleLastAppliedDamage = 0;
                    D_841951EA = 0;
                    BattleSnapshot_ClearBookmarks();
                    BattleCommand_RunSequence();
                    BattleSnapshot_SetBookmarkedTextMeta(2, other, -1);
                    BattleSnapshot_AppendBookmarkedText(2, 129);
                    sBattleCurrentDamage = 0;
                    ((u8 *)sBattleTeams[side])[1] = saved;
                    if (fixItems) { // PORT: Focus Band / Future Sight fix, see above
                        sBattleAttackerHeldItem = savedAtkItem;
                        sBattleDefenderHeldItem = savedDefItem;
                        func_8004C54C(42, Item_GetName(savedDefItem));
                    }
                }
            }
        }
    }
}

extern s32 BattleMon_CalcClampedHpFractionLoss(u8, u8);
extern u16 BattleMon_DeductHp(u8, u16);
// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void Battle_StepWeatherEffects(void) {
    s32 i;
    if (((u8 *)sBattleContext)[0x9C4]) {
        ((u8 *)sBattleContext)[0x9C5] = PortRule_WeatherTurnPasses(((u8 *)sBattleContext)[0x9C4], ((u8 *)sBattleContext)[0x9C5]); // PORT: rule: Sandstorm
        if (((u8 *)sBattleContext)[0x9C5] > 0) {
            BattleSnapshot_SetCurrentTextMeta(0, -1);
            switch (((u8 *)sBattleContext)[0x9C4]) {
            case 1: BattleSnapshot_AppendCurrentText(0x22); BattleSnapshot_BuildCurrentHeader(0, 0x32); break;
            case 2: BattleSnapshot_AppendCurrentText(0x3B); BattleSnapshot_BuildCurrentHeader(0, 0x31); break;
            case 3: BattleSnapshot_AppendCurrentText(0xB1); BattleSnapshot_BuildCurrentHeader(0, 0x30); break;
            }
            BattleSnapshot_AdvanceWriteSlot();
            if (((u8 *)sBattleContext)[0x9C4] == 3) {
                for (i = 0; i < 2; ++i) {
                    if (!(sBattleActiveMons[i][0xF] & 0x20) && // PORT: rule: Sandstorm
                        PortRule_SandstormHurts(BattleMon_HasType((u8)i, 5) == 0 && BattleMon_HasType((u8)i, 4) == 0 && BattleMon_HasType((u8)i, 9) == 0,
                                                ((u8 *)sBattleContext)[0x9C5], i)) {
                        BattleSnapshot_SetCurrentSideChange((u8)i, -1, (s16)(-BattleMon_DeductHp((u8)i, BattleMon_CalcClampedHpFractionLoss((u8)i, PortRule_SandstormShift(3)))), 1); // PORT: rule
                        BattleSnapshot_SetCurrentTextMeta((u8)i, -1);
                        func_8004C54C(0x1A, sBattleActivePartyMons[i] + 0x34);
                        BattleSnapshot_AppendCurrentText(0xB3); BattleSnapshot_BuildCurrentHeader((u8)i, 0x48); BattleSnapshot_AdvanceWriteSlot();
                    }
                }
            }
        } else {
            BattleSnapshot_SetCurrentTextMeta(0, -1);
            switch (((u8 *)sBattleContext)[0x9C4]) {
            case 1: BattleSnapshot_AppendCurrentText(0x21); BattleSnapshot_BuildCurrentHeader(0, 0x35); break;
            case 2: BattleSnapshot_AppendCurrentText(0x3A); BattleSnapshot_BuildCurrentHeader(0, 0x34); break;
            case 3: BattleSnapshot_AppendCurrentText(0xB0); BattleSnapshot_BuildCurrentHeader(0, 0x33); break;
            }
            BattleSnapshot_AdvanceWriteSlot(); ((u8 *)sBattleContext)[0x9C4] = 0;
        }
    }
}

// PORT: func_8004C54C is declared in port_types.h
extern s32 *Move_GetName(u8);
extern void BattleText_BindActiveMonNames(u8 arg0);
extern s32 BattleMon_CalcClampedHpFractionLoss(u8 arg0, u8 arg1);
extern u16 BattleMon_DeductHp(u8 arg0, u16 arg1);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_AppendCurrentText(u16);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8, s16, u16, u8, u8);
extern void BattleDialogue_ArmEvent(u8, u8);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
void Battle_ApplyTrappingDamage(void) {
    s32 i;
    u8 side;
    for (i = 0; i < 2; i++) {
        if (sBattleActiveMons[i][27] > 0 && !(sBattleActiveMons[i][16] & 16)) {
            side = i;
            BattleText_BindActiveMonNames(side);
            BattleSnapshot_SetCurrentTextMeta(side, -1);
            func_8004C54C(30, Move_GetName(sBattleActiveMons[i][28]));
            sBattleActiveMons[i][27]--;
            if (sBattleActiveMons[i][27] > 0 && !PortRule_TrapHurts()) continue; // PORT: rule: Wrap and similar moves
            if (sBattleActiveMons[i][27] > 0) {
            BattleSnapshot_SetCurrentSideChange(side, -1, (s16)-BattleMon_DeductHp(side, BattleMon_CalcClampedHpFractionLoss(side, PortRule_TrapDamageShift(4))), 1); // PORT: rule: Wrap and similar moves
                BattleDialogue_ArmEvent(side, 7);
                BattleSnapshot_TryQueueCurrentDialogue(side, -1, 60, 7, 0);
                BattleSnapshot_AppendCurrentText(161);
                switch (sBattleActiveMons[i][28]) {
            case 250: BattleSnapshot_BuildCurrentHeader(side, 80); break;
            case 83: BattleSnapshot_BuildCurrentHeader(side, 76); break;
            case 128: BattleSnapshot_BuildCurrentHeader(side, 88); break;
                default: BattleSnapshot_BuildCurrentHeader(side, 69); break;
                }
            } else {
                BattleSnapshot_AppendCurrentText(162);
                BattleSnapshot_BuildUserActionFailHeader(side);
            }
            BattleSnapshot_AdvanceWriteSlot();
        }
    }
}

extern void func_8004C594(s32, s32);
// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void Battle_StepPerishSongCounters(void) {
    s32 i;
    u8 id;

    for (i = 0; i != 2; i++) {
        id = i;
        if (sBattleActiveMons[i][0xD] & 0x10) {
            BattleSnapshot_SetCurrentTextMeta(id, -1);
            func_8004C54C(0x1A, (sBattleActivePartyMons[i] + 0x34));
            sBattleActiveMons[i][0x17]--;
            if (sBattleActiveMons[i][0x17] == 0) {
                sBattleActiveMons[i][0xD] &= ~0x10;
                func_8004C594(1, sBattleActiveMons[i][0x17]);
                BattleSnapshot_AppendCurrentText(0x28);
                BattleSnapshot_SetCurrentSideChange(id, -1, -*(u16 *)(sBattleActivePartyMons[i] + 0x26), 1);
                *(u16 *)(sBattleActivePartyMons[i] + 0x26) = 0;
                BattleSnapshot_BuildCurrentHeader(id, 0x57);
            } else {
                func_8004C594(1, sBattleActiveMons[i][0x17]);
                BattleSnapshot_AppendCurrentText(0x28);
                BattleSnapshot_BuildCurrentHeader(id, 0x49);
            }
            BattleSnapshot_AdvanceWriteSlot();
        }
    }
}

/* mkdraft:Battle_ProcessLeftoversHealing begin */
extern u8 Item_GetEffect(u8);
extern s32 BattleMon_CalcClampedHpFractionHeal(u8, u8);
extern u16 BattleMon_RestoreHp(u8, u16);
extern void BattleSnapshot_SetCurrentSideChange(u8, s16, s16, u8);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
// PORT: func_8004C54C is declared in port_types.h
extern s32 *Item_GetName(u8);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_AdvanceWriteSlot(void);

void Battle_ProcessLeftoversHealing(void) {
    s32 i;
    u8 player;
    s32 kind;

    kind = 3;
    for (i = 0; i < 2; i++) {
        s32 result;

        result = Item_GetEffect(sBattleActivePartyMons[i][1]);
        if (kind != result) {
            continue;
        }
        player = i;
        if (*(u16 *)(sBattleActivePartyMons[i] + 0x26) == *(u16 *)(sBattleActivePartyMons[i] + 0x28)) {
            continue;
        }
        BattleSnapshot_SetCurrentSideChange(player, -1, (s16)BattleMon_RestoreHp(player, (u16)BattleMon_CalcClampedHpFractionHeal(player, 4)), 1);
        BattleSnapshot_SetCurrentTextMeta(player, -1);
        func_8004C54C(0x1C, (sBattleActivePartyMons[i] + 0x34));
        func_8004C54C(0x2A, Item_GetName(sBattleActivePartyMons[i][1]));
        BattleSnapshot_AppendCurrentText(0x40);
        BattleSnapshot_BuildCurrentHeader(player, 0x4A);
        BattleSnapshot_AdvanceWriteSlot();
    }
}
/* mkdraft:Battle_ProcessLeftoversHealing end */

// PORT: func_8004C54C is declared in port_types.h
extern s32 * Item_GetName(u8);
extern u8 Item_GetEffect(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
void Battle_ProcessPpRestoringHeldItems(void) {
    s32 side;
    s32 slot;
    for (side = 0; side < 2; side++) {
        if (Item_GetEffect(sBattleActivePartyMons[side][1]) == 6) {
            for (slot = 0; slot < 4; slot = (u8)(slot + 1)) {
                if (sBattleActiveMons[side][slot + 5] == 0) break;
                if ((sBattleActiveMons[side][slot + 9] & 0x3F) == 0) {
                    if (sBattleActiveMons[side][slot + 5] == 166) sBattleActiveMons[side][slot + 9] += 1;
                    else sBattleActiveMons[side][slot + 9] += 5;
                    if (sBattleActivePartyMons[side][slot + 2] == sBattleActiveMons[side][slot + 5] && !(sBattleActiveMons[side][17] & 8)) {
                        if (sBattleActiveMons[side][slot + 5] == 166) sBattleActivePartyMons[side][slot + 24] += 1;
                        else sBattleActivePartyMons[side][slot + 24] += 5;
                    }
                    BattleSnapshot_SetCurrentTextMeta(side, -1);
                    func_8004C54C(26, (sBattleActivePartyMons[side] + 52));
                    func_8004C54C(42, Item_GetName(sBattleActivePartyMons[side][1]));
                    BattleSnapshot_AppendCurrentText(153);
                    BattleSnapshot_BuildCurrentHeader(side, 77);
                    BattleSnapshot_AdvanceWriteSlot();
                    sBattleActivePartyMons[side][1] = 0;
                }
            }
        }
    }
}

// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_SetCurrentSideStatus(u8 arg0, s16 arg1, u16 arg2);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void Battle_RollFreezeThaw(void) {
    s32 count;
    s32 offset = 0;
    for (count = 0; count != 2; count++) {
        if ((sBattleActivePartyMons[count][0x24] & 0x20) != 0) {
            if (sBattleActiveMons[count][0x28] == 0) {
                if (Port_ReplaySteer_RollSide(REPLAY_STEER_THAW, count, BattleRng_NextByte(), PortRule_ThawChance(0x19)) < PortRule_ThawChance(0x19)) { // PORT: replay steering; rule: thawing out
                    BattleSnapshot_SetCurrentTextMeta(count, -1);
                    func_8004C54C(0x1C, sBattleActivePartyMons[count] + 0x34);
                    BattleSnapshot_SetCurrentSideStatus(count, -1, 0);
                    BattleSnapshot_AppendCurrentText(0x77);
                    BattleSnapshot_BuildCurrentHeader(count, 0x2C);
                    BattleSnapshot_AdvanceWriteSlot();
                    sBattleActivePartyMons[count][0x24] = 0;
                }
            }
        }
        offset += 4;
    }
}

// PORT: func_8004C54C is declared in port_types.h
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void Battle_StepSafeguardTimers(void) {
    s32 i;

    for (i = 0; i != 2; i++) {
        if (((u8 *)sBattleTeams[i])[0xB] & 4) {
            ((u8 *)sBattleTeams[i])[0xC]--;
            if (((u8 *)sBattleTeams[i])[0xC] == 0) {
                ((u8 *)sBattleTeams[i])[0xB] &= ~4;
                BattleSnapshot_SetCurrentTextMeta(i, -1);
                func_8004C54C(0x1A, (sBattleActivePartyMons[i] + 0x34));
                BattleSnapshot_AppendCurrentText(0x59);
                BattleSnapshot_BuildUserActionFailHeader(i);
                BattleSnapshot_AdvanceWriteSlot();
            }
        }
    }
}

void Battle_StepScreenTimers(void) {
    s32 i;
    u8 **record;

    if (!PortRule_ScreensRunOut()) return; // PORT: rule: Reflect and Light Screen
    for (i = 0; i < 2; i++) {
        record = &sBattleTeams[i];
        if ((*record)[0xB] & 8) {
            (*record)[0xD]--;
            if ((*record)[0xD] == 0) {
                (*record)[0xB] &= ~8;
                BattleSnapshot_SetCurrentTextMeta(i, -1);
                func_8004C54C(26, sBattleActivePartyMons[i] + 0x34);
                BattleSnapshot_AppendCurrentText(74);
                BattleSnapshot_BuildUserActionFailHeader(i);
                BattleSnapshot_AdvanceWriteSlot();
            }
        }
        if ((*record)[0xB] & 0x10) {
            (*record)[0xE]--;
            if ((*record)[0xE] == 0) {
                (*record)[0xB] &= ~0x10;
                BattleSnapshot_SetCurrentTextMeta(i, -1);
                func_8004C54C(26, sBattleActivePartyMons[i] + 0x34);
                BattleSnapshot_AppendCurrentText(155);
                BattleSnapshot_BuildUserActionFailHeader(i);
                BattleSnapshot_AdvanceWriteSlot();
            }
        }
    }
}

void func_841330B4(void) {
}

extern s32 BattleItem_TryCureMajorStatus(u8);
void Battle_ProcessLowHpHeldItems(void) {
    s32 i;
    u8 side;
    u8 **entry;
    entry = sBattleActivePartyMons;
    i = 0;
    do {
        func_8004C54C(28, ((*entry) + 52));
        func_8004C54C(42, Item_GetName((*entry)[1]));
        if (Item_GetEffect((*entry)[1]) == 1) {
            if (*(u16 *)((*entry) + 38) < (*(u16 *)((*entry) + 40) >> 1)) {
                side = i;
                BattleSnapshot_SetCurrentSideChange(side, -1, (s16)BattleMon_RestoreHp(side, (u16)Item_GetEffectParam((*entry)[1])), 1);
                BattleSnapshot_SetCurrentTextMeta(side, -1);
                BattleSnapshot_AppendCurrentText(72);
                BattleSnapshot_BuildCurrentHeader(side, 74);
                BattleSnapshot_AdvanceWriteSlot();
                if (BattleItem_IsConsumableHeldItem((*entry)[1])) {
                    (*entry)[1] = 0;
                }
            }
        }
        side = i;
        BattleItem_TryCureMajorStatus(side);
        BattleItem_TryCureConfusion(side);
        i++;
        entry++;
    } while (i < 2);
}

// Same code as Battle_StepSafeguardTimers on sBattleActiveMons's records, with flag 0x10 at 0x11 and its
// counter at 0x16; GS also ends the effect early when the low six bits of the byte at
// 9 + record[4] are clear, and passes 0x1C to func_8004C54C and 0x31 to BattleSnapshot_AppendCurrentText.
void Battle_StepEncoreTimers(void) {
    s32 i;

    for (i = 0; i != 2; i++) {
        if (sBattleActiveMons[i][0x11] & 0x10) {
            sBattleActiveMons[i][0x16]--;
            // FAKE: adding the index before the record pointer orders the addu operands like
            // the original; diff score 10 without it.
            if (sBattleActiveMons[i][0x16] == 0 || !((sBattleActiveMons[i][4] + sBattleActiveMons[i])[9] & 0x3F)) {
                sBattleActiveMons[i][0x11] &= ~0x10;
                BattleSnapshot_SetCurrentTextMeta(i, -1);
                func_8004C54C(0x1C, (sBattleActivePartyMons[i] + 0x34));
                BattleSnapshot_AppendCurrentText(0x31);
                BattleSnapshot_BuildUserActionFailHeader(i);
                BattleSnapshot_AdvanceWriteSlot();
            }
        }
    }
}

extern void BattleText_BindActiveMonNames(u8);
extern s32 BattleContext_RecordFaintOrder(u8, u8);
extern void Battle_RunSideCommandSequence(u8);
extern u8 Move_GetEffect(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AppendCurrentText(u16);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8 arg0, s16 arg1, u16 arg2, u8 arg3, u8 arg4);
extern void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
extern void BattleSnapshot_AdvanceWriteSlot(void);
s32 Battle_TriggerPursuitOnSwitch(u8 arg0) {
    u8 other = 1 - arg0;

    if (((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_26 == 0) {
        return 1;
    }
    if (Move_GetEffect(((u8 *)sBattleTeams[other])[1]) == 0x80) {
        Battle_RunSideCommandSequence(other);
        ((u8 *)sBattleTeams[other])[1] = 0;
        if (((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_26 == 0) {
            BattleContext_RecordFaintOrder(arg0, ((u8 *)sBattleTeams[arg0])[0xA]);
            BattleText_BindActiveMonNames(other);
            BattleSnapshot_TryQueueCurrentDialogue(other, -1, 0x3C, 2, 0);
            BattleText_BindActiveMonNames(arg0);
            BattleSnapshot_SetCurrentTextMeta(arg0, -1);
            BattleSnapshot_AppendCurrentText(0x6F);
            BattleSnapshot_BuildCurrentHeader(arg0, 0x1C);
            BattleSnapshot_AdvanceWriteSlot();
            return 1;
        }
    }
    return 0;
}

void Battle_ProcessEndOfTurnEffects(void) {
    Battle_CheckActiveFaints();
    Battle_ResolveFutureSight();
    Battle_CheckActiveFaints();
    Battle_StepWeatherEffects();
    Battle_CheckActiveFaints();
    if (PortRule_HurtsAtEndOfTurn()) { // PORT: rule: when status hurts: after Leftovers, the faster Pokémon first
        s32 first = PortRule_FasterSide();
        Battle_ProcessLeftoversHealing();
        Battle_ApplyResidualStatusDamage(first);
        Battle_ApplyResidualStatusDamage(1 - first);
        Battle_CheckActiveFaints();
    }
    Battle_ApplyTrappingDamage();
    Battle_CheckActiveFaints();
    Battle_StepPerishSongCounters();
    Battle_CheckActiveFaints();
    if (!PortRule_HurtsAtEndOfTurn()) Battle_ProcessLeftoversHealing(); // PORT: rule: when status hurts
    Battle_ProcessPpRestoringHeldItems();
    Battle_RollFreezeThaw();
    Battle_StepSafeguardTimers();
    Battle_StepScreenTimers();
    Battle_ProcessLowHpHeldItems();
    Battle_StepEncoreTimers();
}

// Selects a message and animation from opponent HP loss, with fainting overrides.
void Battle_QueueHpLossFeedback(u8 side) {
    s32 hp_loss_percent;
    u16 animation;
    u16 message;
    s32 opponent_side;

    BattleSnapshot_AdvanceWriteSlot();
    Battle_TriggerPursuitOnSwitch(side);
    // PORT: Earl remarks on his next send-out only when this Pokémon leaves by his choice (not fainted)
    Port_GlcExtra_NoteReturn(side, *(u16 *)(sBattleActivePartyMons[side] + 38) != 0);
    BattleSnapshot_SetCurrentTextMeta(side, -1);
    func_8004C54C(25, Species_GetName(sBattleActiveMons[(unsigned int)side][0]));
    func_8004C54C(26, (sBattleActivePartyMons[(unsigned int)side] + 52));
    opponent_side = 1 - side;
    hp_loss_percent =
        (*(u16 *)(sBattleActiveMons[opponent_side] + 72) -
         *(u16 *)(sBattleActivePartyMons[opponent_side] + 38)) *
        100 / *(u16 *)(sBattleActivePartyMons[opponent_side] + 40);
    if (hp_loss_percent <= 0) {
        animation = 8;
        message = 20;
    } else if (hp_loss_percent < 30) {
        animation = 9;
        message = 19;
    } else if (hp_loss_percent < 70) {
        animation = 10;
        message = 17;
    } else {
        animation = 11;
        message = 21;
    }
    if (BattleDialogue_CanComSpeak(side)) {
        if (*(u16 *)(sBattleActivePartyMons[(unsigned int)side] + 38) == 0) {
            animation = 20;
            message = 21;
        }
        if (BattleSnapshot_TryQueueCurrentDialogue(side, -1, 60, 1, 0) == 0) {
            BattleSnapshot_SetCurrentDialogue(side, -1, 60, animation);
        }
        goto finish;
    }
    if (!BattleDialogue_CanComSpeak(opponent_side)) {
        goto finish;
    }
    if (*(u16 *)(sBattleActivePartyMons[(unsigned int)side] + 38) != 0) {
        goto finish;
    }
    if (BattleParty_CountActiveSideAlive(side) > 0) {
        goto finish;
    }
    BattleText_BindActiveMonNames(opponent_side);
    BattleSnapshot_SetCurrentDialogue(opponent_side, -1, 60, 19);
    BattleText_BindActiveMonNames(side);
finish:
    BattleSnapshot_AppendCurrentText(message);
    BattleSnapshot_BuildSwitchOutHeader(side);
    BattleSnapshot_AdvanceWriteSlot();
}

void Battle_QueueSwitchInHpMessage(u8 arg0, s32 arg1, s32 arg2) {
    s32 ratio;
    u16 animation;
    u16 message;

    BattleSnapshot_SetCurrentTextMeta(arg0, -1);
    func_8004C54C(25, Species_GetName(sBattleActiveMons[arg0][0]));
    func_8004C54C(26, (sBattleActivePartyMons[arg0] + 52));
    if (((u8 *)sBattleContext)[2503]) {
        animation = 3;
        message = 22;
        BattleSnapshot_BuildCurrentHeader(arg0, 34);
    } else {
        *(u16 *)(sBattleActiveMons[1 - arg0] + 72) = *(u16 *)(sBattleActivePartyMons[1 - arg0] + 38);
        if (*(u16 *)(sBattleActiveMons[arg0] + 72) == 0) {
            *(u16 *)(sBattleActiveMons[arg0] + 72) = *(u16 *)(sBattleActivePartyMons[arg0] + 38);
        }
        ratio = (*(u16 *)((sBattleActivePartyMons[1 - (arg0)]) + 38)) * 25 / (*(u16 *)((sBattleActivePartyMons[1 - (arg0)]) + 40) >> 2);
        if (ratio >= 70 || (*(u16 *)((sBattleActivePartyMons[1 - (arg0)]) + 38)) == 0) {
            animation = 4;
            message = 22;
        } else if (ratio >= 40) {
            animation = 5;
            message = 18;
        } else if (ratio >= 10) {
            animation = 6;
            message = 16;
        } else {
            animation = 7;
            message = 39;
        }
        BattleSnapshot_BuildSwitchInHeader(arg0, arg1, arg2);
    }
    BattleSnapshot_AppendCurrentText(message);
    if (BattleDialogue_CanComSpeak(arg0)) {
        BattleSnapshot_SetCurrentDialogue(arg0, -1, 60, animation);
    }
    BattleSnapshot_AdvanceWriteSlot();
}

void Battle_ClearForcedSwitchMoveState(u8 arg0) {
    s32 offset;
    offset = arg0 << 2;
    offset = -offset;
    sBattleActiveMons[arg0][0x26] = 0;
    sBattleActiveMons[1 - arg0][0x26] = 0; // PORT: the other side (was sBattleActiveMon1 + offset at a 4-byte stride)
    sBattleActiveMons[1 - arg0][0x27] = 0;
    sBattleActiveMons[arg0][0x1B] = 0;
    ((u8 *)sBattleTeams[arg0])[1] = 0;
}

extern void BattleStats_ResetSideStages(u8);
extern void BattleMon_ClearVolatileState(u8);
extern void Battle_InitializeActivePokemon(u8, u8);
extern void Battle_ClearForcedSwitchMoveState(u8);
void Battle_ApplyForcedSwitchIn(u8 arg0, u8 arg1) {
    Battle_ClearForcedSwitchMoveState(arg0);
    Battle_InitializeActivePokemon(arg0, arg1);
    BattleMon_ClearVolatileState(arg0);
    BattleStats_ResetSideStages(arg0);
    BattleMon_ClearBothInfatuation();
}

extern void Battle_QueueSwitchInHpMessage(u8, s32, s32);
extern void Battle_LoadMoveCommandStream(u8);
extern void BattleStats_ResetSideStages(u8 side);
extern void BattleMon_ClearVolatileState(u8 side);
extern void Battle_SwitchToSelectedPokemon(u8 side);
extern void Battle_ApplySpikesDamage(u8 side);
void Battle_RefreshSideAfterSwitch(u8 side) {
    s32 fainted;
    sBattleActiveMons[side][16] &= ~0x40;
    fainted = 0;
    if (*(u16 *)(sBattleActivePartyMons[side] + 38) == 0) fainted = 1;
    Battle_SwitchToSelectedPokemon(side);
    BattleStats_ResetSideStages(side);
    Battle_QueueSwitchInHpMessage(side, fainted, 0);
    BattleMon_ClearVolatileState(side);
    BattleMon_ClearBothInfatuation();
    ((u8 *)sBattleTeams[side])[1] = 0;
    sBattleActiveMons[side][38] = 0;
    (sBattleActiveMons[1 - (side)])[38] = 0;
    sBattleActiveMons[side][39] = 0;
    sBattleTypeModifier = 0;
    Battle_LoadMoveCommandStream(0);
    Battle_ApplySpikesDamage(side);
}

void Battle_ExecuteManualSwitch(u8 arg0) {
    ((u8 *) sBattleTeams[arg0])[0x10] = 1;
    Battle_QueueHpLossFeedback(arg0);
    Battle_RefreshSideAfterSwitch(arg0);
}

extern void func_841383B4(u8, u8, u8);
extern void Battle_SwitchToSelectedPokemon(u8);
extern void BattleStats_RecalculateSideStats(u8);
extern void Battle_QueueSwitchInHpMessage(u8, s32, s32);
extern void Battle_ApplySpikesDamage(u8);
void Battle_ApplySwitchInState(u8 arg0) {
    s32 fainted;
    fainted = 0;
    BattleSnapshot_FlushAndWait();
    if (arg0) func_841383B4(12, 5, 1);
    else func_841383B4(5, 12, 1);
    if (*(u16 *)(sBattleActivePartyMons[arg0] + 38) == 0) fainted = 1;
    Battle_SwitchToSelectedPokemon(arg0);
    BattleStats_RecalculateSideStats(arg0);
    Battle_QueueSwitchInHpMessage(arg0, fainted, 1);
    ((u8 *)sBattleTeams[arg0])[1] = 0;
    sBattleActiveMons[arg0][38] = 0;
    (sBattleActiveMons[1 - (arg0)])[38] = 0;
    sBattleActiveMons[arg0][39] = 0;
    sBattleTypeModifier = 0;
    Battle_ApplySpikesDamage(arg0);
}

extern void Battle_SignalBattleEnd(u8);
extern void Battle_RefreshSideAfterSwitch(u8 side);
extern void BattleText_BindActiveMonNames(u8 arg0);
extern s32 BattleParty_CountActiveSideAlive(u8 arg0);
extern void BattleMon_ClearVolatileState(u8 arg0);
extern s32 BattleContext_RecordFaintOrder(u8 arg0, u8 arg1);
extern void Battle_QueueHpLossFeedback(u8);
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_AppendCurrentText(u16);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8, s16, u16, u8, u8);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void func_841383B4(u8, u8, u8);
extern u8 sBattleCurrentMoveEffect;
void Battle_ResolveOpponentFaint(u8 side) {
    s32 remaining[2];
    u8 peer;
    peer = 1 - side;
    sBattleActiveMons[side][0xF] &= 0xFFFB;
    ((unk_D_84195208 *)sBattleActiveMons[peer])->unk_4C = 0;
    BattleMon_ClearVolatileState(peer);
    BattleContext_RecordFaintOrder(peer, ((u8 *)sBattleTeams[peer])[0xA]);
    BattleText_BindActiveMonNames(side);
    BattleSnapshot_TryQueueCurrentDialogue(side, -1, 60, 2, 0);
    BattleText_BindActiveMonNames(peer);
    BattleSnapshot_SetCurrentTextMeta(peer, -1);
    BattleSnapshot_AppendCurrentText(111);
    BattleSnapshot_BuildCurrentHeader(peer, 28);
    BattleSnapshot_AdvanceWriteSlot();
    Battle_QueueHpLossFeedback(peer);
    remaining[peer] = BattleParty_CountActiveSideAlive(peer) > 0;
    if (((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 == 0) {
        sBattleActiveMons[peer][0xF] &= 0xFFFB;
        ((unk_D_84195208 *)sBattleActiveMons[side])->unk_4C = 0;
        BattleMon_ClearVolatileState(side);
        BattleText_BindActiveMonNames(side);
        BattleContext_RecordFaintOrder(side, ((u8 *)sBattleTeams[side])[0xA]);
        BattleSnapshot_TryQueueCurrentDialogue(peer, -1, 60, 2, 0);
        BattleSnapshot_SetCurrentTextMeta(side, -1);
        BattleSnapshot_AppendCurrentText(111);
        BattleSnapshot_BuildCurrentHeader(side, 28);
        BattleSnapshot_AdvanceWriteSlot();
        Battle_QueueHpLossFeedback(side);
        BattleSnapshot_FlushAndWait();
        remaining[side] = BattleParty_CountActiveSideAlive(side) > 0;
        if (remaining[0] == 0 && remaining[1] == 0) {
            Battle_SignalBattleEnd(PortRule_BothFainted(sBattleCurrentMoveEffect, side)); // PORT: rule: both last Pokémon faint
        } else if (remaining[0] == 0) {
            Battle_SignalBattleEnd(1);
        } else if (remaining[1] == 0) {
            Battle_SignalBattleEnd(0);
        }
        func_841383B4(5, 5, 0);
        Battle_RefreshSideAfterSwitch(side);
    } else {
        PortRule_LosesHp(-1, 1); // PORT: rule: both last Pokémon faint: this was one alone
        BattleSnapshot_FlushAndWait();
        if (remaining[peer] == 0) Battle_SignalBattleEnd(side);
        if (sBattleActivePartyMons != &sBattleActivePartyMons[side]) func_841383B4(5, 12, 0);
        else func_841383B4(12, 5, 0);
    }
    Battle_RefreshSideAfterSwitch(peer);
    BattleSnapshot_FlushAndWait();
}

extern void Battle_ResolveOpponentFaint(u8 side);
extern void Battle_RunSideCommandSequence(u8 arg0);
s32 Battle_ResolveSideAfterCommands(u8 side) {
    u8 peer;
    sBattleActiveMons[side][0x11] &= 0xFFBF;
    Battle_RunSideCommandSequence(side);
    peer = 1 - side;
    sBattleActiveMons[peer][0xD] &= 0xFFDB;
    sBattleActiveMons[peer][0x11] &= 0xFFBF;
    if (((unk_D_84195200 *)sBattleActivePartyMons[peer])->unk_26 == 0) {
        Battle_ResolveOpponentFaint(side);
        return 1;
    }
    if (((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 == 0) {
        Battle_ResolveOpponentFaint(peer);
        return 1;
    }
    if (!PortRule_HurtsAtEndOfTurn() && Battle_ApplyResidualStatusDamage(side) == 0) { // PORT: rule: when status hurts
        Battle_ResolveOpponentFaint(peer);
        return 1;
    }
    return 0;
}

s32 Battle_CanSelectTurnAction(u8 arg0) {
    if (sBattleActiveMons[arg0][0x10] & 0x20) return 0;
    sBattleActiveMons[arg0][0xF] &= 0xFFF7;
    if (sBattleActiveMons[arg0][0xF] & 0x12) return 0;
    if (sBattleActiveMons[arg0][0xD] & 0x40) return 0;
    if (PortRule_UserLockedIn(arg0)) return 0; // PORT: rule: Rage, Wrap and similar moves
    return 1;
}

// The engine asks for a side's action; for side 0 the turn's presentation is over and the command menu comes up.
u8 Battle_GetTurnChoicePromptMode(u8 arg0) { u8 result; u16 index; if (arg0 == 0) Port_XcheckCommandStart(); /* PORT: battle cross-check, src/port/xcheck.c */ PortCheat_CureStatus(arg0); /* PORT: cheat Status always good (cheats_battle.c) */ result = 1; index = arg0 * 4; ((u8 *)sBattleTeams[arg0])[0] = 0xFF; if (Battle_CanSelectTurnAction(arg0)) { if (sBattleActiveMons[arg0][0xF] & 1) { sBattleActiveMons[arg0][0x18] = 0; sBattleActiveMons[arg0][0x19] = 0; sBattleActiveMons[arg0][0x1D] = 0; sBattleActiveMons[arg0][0x10] &= 0xFFBF; } } else { result = 0xC; sBattleActiveMons[arg0][0x18] = 0; sBattleActiveMons[arg0][0x19] = 0; sBattleActiveMons[arg0][0x1D] = 0; if (!PortRule_RageLocksIn()) /* PORT: rule: Rage */ sBattleActiveMons[arg0][0x10] &= 0xFFBF; } return result; }

void Battle_ResetTeamTurnState(u8 arg0) {
    u8 **ptr = (u8 **)&sBattleTeams[arg0];
    (*ptr)[0] = 0xFF;
    (*ptr)[1] = 0;
    (*ptr)[6] = 0;
    (*ptr)[0xB] = 0;
    (*ptr)[0xC] = 0;
    (*ptr)[0xD] = 0;
    (*ptr)[0xE] = 0;
    (*ptr)[0xF] = 0;
    (*ptr)[0x10] = 0;
}

extern s32 BattleSetup_GetRules(void);
void Battle_InitPartnerSplitFlags(void) {
    s32 i; s32 flag;
    for (i = 0; i < 2; i++) {
        flag = ((u8 *)sBattleTeams[i])[2] == 2;
        if (flag != 0) flag = BattleSetup_GetRules() != 5;
        ((u8 *)sBattleTeams[i])[0x12] = flag;
    }
}

void Battle_InitializeBattleState(void) {
    u8 i;

    Battle_SeedRandomByteBuffer(*(u32 *)((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8); // PORT: typed (the seed osGetCount wrote)
    Battle_InitPartnerSplitFlags();
    ((u8 *)sBattleContext)[0x9C7] = 1;
    ((u8 *)sBattleContext)[0x9C4] = 0;
    ((u8 *)sBattleContext)[0x9C5] = 0;
    ((u8 *)sBattleContext)[0x9C6] = 0;
    // Mark every slot of the 12-byte table filled by BattleContext_RecordFaintOrder as empty (0xFF).
    HAL_Memset((u8 *)sBattleContext + 0x9C8, 0xFF, 12);
    for (i = 0; i < 2; i++) {
        Battle_ResetTeamTurnState(i);
        BattleMon_ClearVolatileState(i);
        sBattleActiveMons[i][0x12] = 0;
        sBattleActiveMons[i][0x13] = 0;
        sBattleActiveMons[i][0x14] = 0;
        sBattleActiveMons[i][0x15] = 0;
        sBattleActiveMons[i][0x16] = 0;
        sBattleActiveMons[i][0x17] = 0;
        sBattleActiveMons[i][0x18] = 0;
        sBattleActiveMons[i][0x19] = 0;
        sBattleActiveMons[i][0x1A] = 0;
        *(u16 *)(sBattleActiveMons[i] + 0x48) = *(u16 *)(sBattleActivePartyMons[i] + 0x26);
        BattleStats_ResetSideStages(i);
    }
    if (((u8 *)sBattleContext)[0x9C3] == 0) {
        BattleSnapshot_SetCurrentSideChange(0, -1, ((u8 *)sBattleTeams[0])[0xA], 4);
        Battle_QueueSwitchInHpMessage(0, 0, 0);
        BattleSnapshot_SetCurrentSideChange(1, -1, ((u8 *)sBattleTeams[1])[0xA], 4);
        Battle_QueueSwitchInHpMessage(1, 0, 0);
    }
    BattleMon_ClearBothInfatuation();
}

extern s32 Battle_ResolveSideAfterCommands(u8);
void Battle_ExecuteTurnActions(void) {
    u8 side;
    s32 result;
    s32 order = Battle_SelectTurnOrder();

    Port_EnhTurnOrder(order); // PORT: speed estimates (src/port/enhancements/battle_cards.c)
    order = PortCheat_MoveOrder(order); // PORT: cheat Always your turn first (after the estimates: they read the game's order)
    order = Port_ReplaySteer_Order(order); // PORT: a Showdown replay's logged turn order (src/port/replay_steer.c)
    switch (order) {
    case 1:
        BattleSnapshot_BuildCurrentHeader(0, 91);
        BattleSnapshot_SetCurrentSideChange(0, 5, 0, 6);
        sBattleFirstMoverSide = 0;
        result = Battle_ResolveSideAfterCommands(0);
        BattleSnapshot_FlushAndWait();
        ((u8 *)sBattleTeams[0])[6]++;
        if (result == 0) {
            BattleSnapshot_BuildTurnStartHeader(1);
            BattleSnapshot_SetCurrentSideChange(1, 5, 0, 6);
            Battle_ResolveSideAfterCommands(1);
            BattleSnapshot_FlushAndWait();
            sBattleTeams[1][6]++; /* PORT: was ((u8 *)D_841951FC[0])[6] */
        }
        break;
    case 2:
        BattleSnapshot_BuildCurrentHeader(1, 91);
        BattleSnapshot_SetCurrentSideChange(1, 5, 0, 6);
        sBattleFirstMoverSide = 1;
        result = Battle_ResolveSideAfterCommands(1);
        BattleSnapshot_FlushAndWait();
        ((u8 *)sBattleTeams[0])[6]++;
        if (result == 0) {
            BattleSnapshot_BuildTurnStartHeader(0);
            BattleSnapshot_SetCurrentSideChange(0, 5, 0, 6);
            Battle_ResolveSideAfterCommands(0);
            BattleSnapshot_FlushAndWait();
            sBattleTeams[1][6]++; /* PORT: was ((u8 *)D_841951FC[0])[6] */
        }
        break;
    case 3:
        BattleSnapshot_BuildCurrentHeader(0, 91);
        BattleSnapshot_SetCurrentSideChange(0, 5, 0, 6);
        sBattleFirstMoverSide = 0;
        Battle_ExecuteManualSwitch(0);
        result = Battle_ResolveSideAfterCommands(0);
        BattleSnapshot_FlushAndWait();
        ((u8 *)sBattleTeams[0])[6]++;
        if (result == 0) {
            BattleSnapshot_BuildTurnStartHeader(1);
            BattleSnapshot_SetCurrentSideChange(1, 5, 0, 6);
            Battle_ResolveSideAfterCommands(1);
            BattleSnapshot_FlushAndWait();
            sBattleTeams[1][6]++; /* PORT: was ((u8 *)D_841951FC[0])[6] */
        }
        break;
    case 4:
        BattleSnapshot_BuildCurrentHeader(1, 91);
        BattleSnapshot_SetCurrentSideChange(1, 5, 0, 6);
        sBattleFirstMoverSide = 1;
        Battle_ExecuteManualSwitch(1);
        result = Battle_ResolveSideAfterCommands(1);
        BattleSnapshot_FlushAndWait();
        sBattleTeams[1][6]++; /* PORT: was ((u8 *)D_841951FC[0])[6] */
        if (result == 0) {
            BattleSnapshot_BuildTurnStartHeader(0);
            BattleSnapshot_SetCurrentSideChange(0, 5, 0, 6);
            Battle_ResolveSideAfterCommands(0);
            BattleSnapshot_FlushAndWait();
            ((u8 *)sBattleTeams[0])[6]++;
        }
        break;
    case 5:
        side = BattleRng_NextByte() & 1;
        BattleSnapshot_BuildCurrentHeader(side, 91);
        BattleSnapshot_SetCurrentSideChange(side, 5, 0, 6);
        Battle_ExecuteManualSwitch(side);
        BattleSnapshot_FlushAndWait();
        ((u8 *)sBattleTeams[side])[6]++;
        BattleSnapshot_BuildTurnStartHeader(1 - side);
        BattleSnapshot_SetCurrentSideChange(1 - side, 5, 0, 6);
        Battle_ExecuteManualSwitch(1 - side);
        Battle_ResolveSideAfterCommands(1 - side);
        BattleSnapshot_FlushAndWait();
        ((u8 *)sBattleTeams[1 - side])[6]++;
        Battle_ResolveSideAfterCommands(side);
        BattleSnapshot_FlushAndWait();
        break;
    }
}
