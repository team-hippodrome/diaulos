#include "global.h"
#include "fragment79.h"
#include "638E0.h"


#include "moves.h"


void func_8414F260(void) {
}

void BattleCom_PenalizeEffectIfOppKos(void *arg0) {
    s32 value;
    s32 amount;

    value = ((u16 *)((u8 *)arg0 + 2))[(u8)(1 - BattleCom_GetDecidingSide())];
    amount = *(s32 *)((u8 *)arg0 + 0x14);
    if (value != 0) {
        if (amount < 0) {
            amount = -amount;
        }
        if (value < 0x80) {
        // karodo: empty check on the magnitude; the original keeps its branch.
        if (!amount) {
        }
            *(s32 *)((u8 *)arg0 + 0x18) = (value + 10) * -amount / 255;
        } else {
            *(s32 *)((u8 *)arg0 + 0x18) = -amount;
        }
    }
}

/* mkdraft:BattleCom_PenalizeEffectIfComKos begin */
extern u8 BattleCom_GetDecidingSide(void);
extern u8 *BattleCom_GetCandidatePlan(u8);

// Stores the magnitude at +0x14 of arg0, negated, at +0x18: scaled by (level + 10) / 255
// when the level is below 0x80, stored unscaled otherwise. The level is the largest of the
// four low bytes of the u16 selected by the side (at +2) in the sComCandidatePlans record that
// BattleCom_GetCandidatePlan returns; the record is selected by byte 0xA of the side record times 4 plus i.
// BattleCom_PenalizeEffectIfOppKos applies the same scaling to a single level read from a u16 table.


void BattleCom_PenalizeEffectIfComKos(void *arg0) {
    u8 side;
    s32 amount;
    s32 i;
    u8 max;
    s32 side_offset;
    u8 **entry;
    u8 level;

    // FAKE: BattleCom_GetDecidingSide returns u8, so the mask is a no-op; without it IDO drops the
    // andi (diff score 110).
    side = BattleCom_GetDecidingSide() & 0xFF;
    amount = *(s32 *)((u8 *)arg0 + 0x14);
    entry = &sBattleTeams[side];
    side_offset = side * 2;
    max = 0;
    for (i = 0; i != 4; i++) {
        // PORT: the u16 at +2 + side * 2 (A59CRec u2/u4) is native; retail reads its low byte, +3 on the N64
        level = *(u16 *)((u8 *)BattleCom_GetCandidatePlan((((*entry)[0xA] * 4) + i)) + side_offset + 2) & 0xFF;
        if (max < level) {
            max = level;
        }
    }
    if (max != 0) {
        if (amount < 0) {
            amount = -amount;
        }
        if (max < 0x80) {
            *(s32 *)((u8 *)arg0 + 0x18) = -amount * (max + 10) / 255;
            return;
        }
        *(s32 *)((u8 *)arg0 + 0x18) = -amount;
    }
}
/* mkdraft:BattleCom_PenalizeEffectIfComKos end */

void BattleCom_DeprioritizeNonKoMove(void *arg0) {
    u8 value = BattleCom_GetDecidingSide();
    if (*(u16 *)((u8 *)arg0 + value * 2 + 2) < 0xB2) {
        *(u8 *)arg0 |= 0x10;
    }
}

void BattleCom_CancelBonusIfOppHasEffect(u8 *arg0, u8 arg1) {
    u8 value = BattleCom_GetDecidingSide();
    if (BattleCom_SimMonHasMoveEffect(BattleCom_GetSimActiveMon(1 - value), arg1) != 0) {
        *(s32 *)(arg0 + 0x18) = *(s32 *)(arg0 + 0x18) - *(s32 *)(arg0 + 0x14);
    }
}

/* mkdraft:BattleCom_CancelBonusIfCanDealDmg begin */


void BattleCom_CancelBonusIfCanDealDmg(u8 *arg0, s32 arg1) { // PORT: arg0 is a pointer (was s32)
    s32 pad[2]; // FAKE: stack-frame padding only; without it the diff score rises to 50
    s32 sp34;
    s32 temp_s4;
    s32 temp_v1_2;
    s32 var_s0;
    u16 var_s2;
    u16 temp_v1;
    s32 var_v0;
    u8 *temp_s1;
    u8 temp_a0;
    u8 temp_v0;

    temp_v0 = BattleCom_GetDecidingSide();
    temp_s4 = temp_v0 & 0xFF;
    temp_a0 = (1 - temp_v0) & 0xFF;
    sp34 = *(s32 *)(arg0 + 0x14);
    temp_s1 = BattleCom_GetSimActiveMon(temp_a0);
    var_s2 = 0;
    for (var_s0 = 0; var_s0 != 4;) {
        temp_v1 = *(u16 *)(BattleCom_GetCandidatePlan(((*(u8 *)((u8 *)sBattleTeams[temp_s4] + 0xA) * 4) + var_s0) & 0xFF) + 6);
        var_s0 += 1;
        if ((s32)temp_v1 < (s32)*(u16 *)((u8 *)temp_s1 + 0x28)) {
            var_v0 = temp_v1;
        } else {
            var_v0 = *(u16 *)((u8 *)temp_s1 + 0x28);
        }
        temp_v1_2 = ((s32)(var_v0 * 0xFF) / (s32)*(u16 *)((u8 *)temp_s1 + 0x2A)) & 0xFF;
        if (var_s2 < temp_v1_2) {
            var_s2 = temp_v1_2 & 0xFF;
        }
    }
    if ((s32)(u8)arg1 < var_s2) {
        *(s32 *)(arg0 + 0x18) = *(s32 *)(arg0 + 0x18) - sp34;
    }
}
/* mkdraft:BattleCom_CancelBonusIfCanDealDmg end */

void BattleCom_PenalizeEffectOnEitherKo(void *arg0) {
    BattleCom_PenalizeEffectIfOppKos(arg0);
    BattleCom_PenalizeEffectIfComKos(arg0);
}

void BattleCom_AdjustBurnMoveVsFrozen(void *arg0) {
    u8 value;
    u8 *ptr;
    BattleCom_PenalizeEffectOnEitherKo(arg0);
    value = BattleCom_GetDecidingSide();
    ptr = BattleCom_GetSimActiveMon(1 - value);
    if (*(u16 *)(ptr + 0x26) & 0x20) {
        BattleCom_DeprioritizeNonKoMove(arg0);
    }
}

extern u8 *BattleCom_GetTrainerProfile(u8);
void BattleCom_AdjustEvasionBoostPlan(u8 *arg0) {
    u8 value = BattleCom_GetDecidingSide();
    u8 *ptr = BattleCom_GetTrainerProfile(value);
    if ((*(s32 *)ptr << 15) >= 0) {
        BattleCom_CancelBonusIfOppHasEffect(arg0, 0x11);
        BattleCom_CancelBonusIfOppHasEffect(arg0, 0x5E);
        BattleCom_CancelBonusIfOppHasEffect(arg0, 0x19);
        BattleCom_CancelBonusIfOppHasEffect(arg0, 0x71);
    }
}

void BattleCom_AdjustAccuracyDropPlan(void *arg0) {
    u8 value;
    u8 *ptr;
    BattleCom_PenalizeEffectIfComKos(arg0);
    value = BattleCom_GetDecidingSide();
    ptr = BattleCom_GetTrainerProfile(value);
    if ((*(s32 *)ptr << 15) >= 0) {
        BattleCom_CancelBonusIfOppHasEffect(arg0, 0x11);
        BattleCom_CancelBonusIfOppHasEffect(arg0, 0x5E);
        BattleCom_CancelBonusIfOppHasEffect(arg0, 0x19);
        BattleCom_CancelBonusIfOppHasEffect(arg0, 0x71);
    }
}

/* mkdraft:BattleCom_ScoreSleepTalkAverage begin */
extern u8 BattleCom_GetDecidingSide(void);
extern s32 BattleMove_IsMultiTurnOrBideEffect(u8 arg0);
extern u8 *BattleCom_GetCandidatePlan(u8 arg0);

// Averages the s32 fields at +0x1C and +0x20 of each qualifying move's sComCandidatePlans
// record (BattleCom_GetCandidatePlan) over the party record at sBattleActiveMons[side], then adds that
// average to the s32 accumulator at +0x18 of arg0. Move slots run from +5 to +8;
// a zero slot ends the scan, and slot +0x25 holds a move that is skipped.


void BattleCom_ScoreSleepTalkAverage(void *arg0) {
    u8 move;
    u8 side;
    s32 record_base;
    s32 total;
    s32 i;
    u8 *record;

    side = BattleCom_GetDecidingSide();
    total = 0;
    record_base = sBattleTeams[side][0xA] * 4;
    for (i = 0; i != 4; i++) {
        move = sBattleActiveMons[side][i + 5];
        if (move == 0) {
            break;
        }
        if (BattleMove_IsMultiTurnOrBideEffect(move) == 0 && move != SLEEP_TALK && move != sBattleActiveMons[side][0x25]) {
            record = BattleCom_GetCandidatePlan(record_base + i);
            total += *(s32 *)(record + 0x1C);
            total += *(s32 *)(record + 0x20);
        }
    }
    if (i >= 2) {
        total = total / i;
    }
    if (total < 0) {
        total = 1;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += total;
}
/* mkdraft:BattleCom_ScoreSleepTalkAverage end */

extern void BattleCom_CancelBonusIfCanDealDmg(u8 *arg0, s32 arg1);
void BattleCom_AdjustPerishSongPlan(u8 *arg0) {
    BattleCom_CancelBonusIfCanDealDmg(arg0, 83);
}

void BattleCom_AdjustEndurePlan(u8 *arg0) {
    u8 temp_v0;
    u8 temp_t7;

    temp_v0 = BattleCom_GetDecidingSide();
    temp_t7 = 1 - temp_v0;
    BattleCom_PenalizeEffectIfComKos((void *)arg0);
    if (*(u16 *)((u8 *)arg0 + temp_t7 * 2 + 2) == 0) {
        *(s32 *)((u8 *)arg0 + 0x18) = -*(s32 *)((u8 *)arg0 + 0x14);
    } else {
        *(s32 *)((u8 *)arg0 + 0x18) += *(s32 *)((u8 *)arg0 + 0x14) * *(u16 *)((u8 *)arg0 + temp_t7 * 2 + 2) / 128;
    }
}

/* mkdraft:BattleCom_AdjustAttractPlan begin */


void BattleCom_AdjustAttractPlan(void *arg0) {
    u8 temp_s0;
    s32 temp_s1;
    s32 var_s2;
    s32 var_s3;
    s32 var_s4;
    u8 *temp_v0;

    var_s3 = 0x80000000;
    var_s4 = 0x80000000;
    BattleCom_PenalizeEffectIfOppKos(arg0);
    BattleCom_PenalizeEffectIfComKos(arg0);
    var_s2 = 0;
    do {
        temp_s0 = var_s2;
        if (BattleCom_HasCandidateFlag(temp_s0, 1U) != 0) {
            temp_v0 = BattleCom_GetCandidatePlan(temp_s0);
            if (temp_v0 != arg0) {
                temp_s1 = *(s32 *)(temp_v0 + 0x14) + *(s32 *)(temp_v0 + 0xC) + *(s32 *)(temp_v0 + 0x10);
                if (BattleCom_HasCandidateFlag(temp_s0, 2U) != 0) {
                    if (var_s4 < temp_s1) {
                        var_s4 = temp_s1;
                    }
                } else if (var_s3 < temp_s1) {
                    var_s3 = temp_s1;
                }
            }
        }
        var_s2 += 1;
    } while (var_s2 != 0x18);
    if (var_s3 < var_s4) {
        *(s32 *)((u8 *)arg0 + 0x18) = *(s32 *)((u8 *)arg0 + 0x18) - *(s32 *)((u8 *)arg0 + 0x14);
    }
}
/* mkdraft:BattleCom_AdjustAttractPlan end */

void BattleCom_AdjustHazePlan(void *arg0) {
    u8 side = BattleCom_GetDecidingSide();
    u8 other = 1 - side;
    u8 ok = 1;
    u8 *self;
    u8 *mon;

    self = BattleCom_GetSimActiveMon(side);
    mon = BattleCom_GetSimActiveMon(other);
    if (mon[0xD] >= 10) {
        ok = 0;
    }
    if (mon[0x10] >= 10) {
        ok = 0;
    }
    if (BattleCom_GetSimSideState(side)[2] >= 2) {
        if (mon[0x13] >= 10) {
            ok = 0;
        }
        if (mon[0xE] >= 10) {
            ok = 0;
        }
        if (mon[0x11] >= 10) {
            ok = 0;
        }
    }
    if (ok) {
        BattleCom_PenalizeEffectIfOppKos(arg0);
    }
}


void BattleCom_AdjustCandidateByEffect(u8 *arg0) {
    switch (Move_GetEffect(((unk_func_8414FB24 *)arg0)->unk_2E[BattleCom_GetDecidingSide()])) {
        case 5:
        case 6:
        case 31:
        case 49:
        case 67:
        case 76:
        case 111:
        case 113:
            BattleCom_PenalizeEffectIfComKos(arg0);
            break;
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 26:
        case 30:
        case 46:
        case 47:
        case 50:
        case 51:
        case 52:
        case 53:
        case 54:
        case 55:
        case 81:
        case 82:
        case 84:
        case 109:
        case 129:
        case 138:
        case 139:
        case 140:
        case 142:
        case 145:
            BattleCom_PenalizeEffectIfOppKos(arg0);
            break;
        case 2:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 24:
        case 33:
        case 36:
        case 42:
        case 58:
        case 59:
        case 60:
        case 61:
        case 62:
        case 64:
        case 66:
        case 68:
        case 69:
        case 70:
        case 71:
        case 72:
        case 74:
        case 77:
        case 90:
        case 94:
        case 100:
        case 101:
        case 106:
        case 115:
        case 136:
        case 137:
        case 156:
            BattleCom_PenalizeEffectOnEitherKo(arg0);
            break;
        case 4:
            BattleCom_AdjustBurnMoveVsFrozen(arg0);
            break;
        case 16:
        case 56:
            BattleCom_AdjustEvasionBoostPlan(arg0);
            break;
        case 23:
        case 63:
        case 73:
            BattleCom_AdjustAccuracyDropPlan(arg0);
            break;
        case 97:
            BattleCom_ScoreSleepTalkAverage(arg0);
            break;
        case 25:
            BattleCom_AdjustHazePlan(arg0);
            break;
        case 114:
            BattleCom_AdjustPerishSongPlan((u8 *)arg0);
            break;
        case 116:
            BattleCom_AdjustEndurePlan((u8 *)arg0);
            break;
        case 120:
            BattleCom_AdjustAttractPlan(arg0);
            break;
    }
}
