#include "global.h"
#include "fragment79.h"
#include "638E0.h"
#include "63CF0.h"
#include "641E0.h"
#include "enhancements/enhancements.h" // PORT: Sleep Clause ignores Rest (sleep_clause.c)


extern u8 *BattleCom_GetMonTrackedRecord(u8 arg0, u8 arg1); // PORT: as defined in fragment79_3C50B0.c
extern s32 BattleCom_HasMonTrackedFlag(u8, u8, s32);
extern void BattleCom_InitAccuracyContext(u8 *, u8, u8);
extern void BattleCom_PlanMoveDamageAndHeal(void *, u8);
extern void * BattleCom_GetTrainerProfile(u8);
void BattlePlan_ScoreSleep(void *plan, u8 side, u8 chance) {
    u8 *other;
    u8 *own;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    s32 amount;
    u8 *table;
    base = (uintptr_t)plan + 4;
    other = BattleCom_GetSimSideState(1 - side);
    own = BattleCom_GetSimActiveMon(side);
    if (*(u16 *)(other + 46) != 0) return;
    if ((other[3] & 4) != 0) return;
    if ((other[32] & 0x10) != 0) return;
    if (Item_GetEffect(other[9]) == 23) return;
    if (Port_SleepClause_Blocks(1 - side) != 0) return; // PORT: Sleep Clause, was BattleCom_TeamHasAliveStatusMask(1 - side, 7) (sleep_clause.c)
    *(u8 *)base |= 2;
    table = BattleCom_GetTrainerProfile(side);
    amount = table[12] * BattleCom_GetMajorStatusWeight() * chance / 255;
    ((u32 *)base)[(u32)side + 13] += amount;
    if (BattleRecord_HasMove(own, 171) != 0) {
        ((u32 *)base)[(u32)side + 13] += amount;
    }
    if (BattleRecord_HasMove(own, 138) != 0) {
        ((u32 *)base)[(u32)side + 13] += amount;
    }
    *(u8 *)((uintptr_t)base + (u32)side + 8) = chance;
}

extern s32 BattleCom_GetSimTypeEffectiveness(u8 *, u8);
void BattlePlan_ScorePoison(u8 *plan, u8 side, u8 move, u8 chance) {
    u8 *own;
    u8 *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 move_type;
    s32 amount;
    u8 *cursor;
    base = (uintptr_t)plan + 4;
    own = BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimSideState((1 - (u32)side) & 0xFF);
    move_type = Move_GetType(move);
    if (*(u16 *)(other + 46) != 0) return;
    if ((other[3] & 4) != 0) return;
    if ((other[32] & 0x10) != 0) return;
    if (Item_GetEffect(other[9]) == 20) return;
    cursor = other + 8;
    if (BattleCom_SimMonHasType(cursor, 3) != 0) return;
    if (BattleCom_GetSimTypeEffectiveness(cursor, move_type) == 0) return;
    *(u8 *)((uintptr_t)base + (u32)side + 8) = chance;
    cursor = BattleCom_GetTrainerProfile(side);
    amount = cursor[13] * BattleCom_GetMajorStatusWeight() * chance / 255;
    ((u32 *)base)[(u32)side + 13] += amount;
    if (move == 92) { ((u32 *)base)[(u32)side + 13] += amount >> 1; }
    if (BattleCom_SimMonHasMoveEffect(own, 111) != 0) {
        ((u32 *)base)[(u32)side + 13] += amount;
    }
    *(u8 *)base |= 2;
}

void BattlePlan_ScoreBurn(void *plan, u8 side, u8 move, u8 chance) {
    u8 *other;
    u8 *own;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 move_type;
    s32 amount;
    u8 *table;
    base = (uintptr_t)plan + 4;
    other = BattleCom_GetSimSideState((1 - (u32)side) & 0xFF);
    own = BattleCom_GetSimActiveMon(side);
    move_type = Move_GetType(move);
    table = BattleCom_GetTrainerProfile(side);
    amount = table[14] * BattleCom_GetMajorStatusWeight() * chance / 255;
    if (*(u16 *)(other + 46) != 0) {
        if ((*(u16 *)(other + 46) & 0x20) != 0) {
            *(u8 *)((uintptr_t)base + (u32)side + 8) = chance;
            ((u32 *)base)[(u32)side + 13] -= amount;
        }
        return;
    }
    if ((other[3] & 4) != 0) return;
    if ((other[32] & 0x10) != 0) return;
    if (Item_GetEffect(other[9]) == 21) return;
    if (BattleCom_SimMonHasType(other + 8, move_type) != 0) return;
    if (BattleCom_GetSimTypeEffectiveness(other + 8, move_type) == 0) return;
    *(u8 *)base |= 2;
    *(u8 *)((uintptr_t)base + (u32)side + 8) = chance;
    ((u32 *)base)[(u32)side + 13] += amount;
    if (BattleCom_SimMonHasMoveEffect(own, 111) != 0) {
        ((u32 *)base)[(u32)side + 13] += amount;
    }
}

void BattlePlan_ScoreFreeze(void *plan, u8 side, u8 move, u8 chance) {
    u8 *other;
    u8 *cursor;
    u8 move_type;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 amount;
    u8 other_side;
    base = (uintptr_t)plan + 4;
    other_side = (1 - (u32)side) & 0xFF;
    other = BattleCom_GetSimSideState(other_side);
    move_type = Move_GetType(move);
    if (*(u16 *)(other + 46) != 0) return;
    if ((other[3] & 4) != 0) return;
    if ((other[32] & 0x10) != 0) return;
    if (Item_GetEffect(other[9]) == 22) return;
    if (BattleCom_GetSimBattleState()[408] == 2) return;
    cursor = other + 8;
    if (BattleCom_SimMonHasType(cursor, move_type) != 0) return;
    if (BattleCom_GetSimTypeEffectiveness(cursor, move_type) == 0) return;
    if (BattleCom_TeamHasAliveStatusMask(other_side, 0x20) != 0) return;
    *(u8 *)((uintptr_t)base + (u32)side + 8) = chance;
    amount = BattleCom_GetMajorStatusWeight();
    cursor = BattleCom_GetTrainerProfile(side);
    ((u32 *)base)[(u32)side + 13] += cursor[15] * amount * chance / 255;
}

void BattlePlan_ScoreParalysis(void *plan, u8 side, u8 move, u8 chance) {
    u8 *other;
    u8 *table;
    u8 move_type;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 amount;
    base = (uintptr_t)plan + 4;
    other = BattleCom_GetSimSideState((1 - (u32)side) & 0xFF);
    move_type = Move_GetType(move);
    if (*(u16 *)(other + 46) != 0) return;
    if ((other[3] & 4) != 0) return;
    if ((other[32] & 0x10) != 0) return;
    if (Item_GetEffect(other[9]) == 24) return;
    if (BattleCom_GetSimTypeEffectiveness(other + 8, move_type) == 0) return;
    *(u8 *)base |= 2;
    *(u8 *)((uintptr_t)base + (u32)side + 8) = chance;
    amount = BattleCom_GetMajorStatusWeight();
    table = BattleCom_GetTrainerProfile(side);
    ((u32 *)base)[(u32)side + 13] += table[16] * amount * chance / 255;
}

extern u8 BattleMoveState_FindStrongestMove(u8, u8);
extern u8 BattleCom_GetStatStageWeight(u8);
void BattlePlan_ScoreStatIncrease(u8 *plan, u8 side, u8 move, u8 chance, u8 stage, u8 gain) {
    u8 factor;
    u8 *own;
    u8 *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *table;
    s32 amount;
    own = BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimActiveMon(1 - side);
    base = (uintptr_t)plan + 4;
    table = BattleCom_GetTrainerProfile(side);
    if (move == 111 && (own[22] & 1) == 0 && BattleRecord_HasMove(own, 205) != 0) {
        *(u8 *)((uintptr_t)base + (u32)side + 8) = chance;
        ((u32 *)base)[(u32)side + 13] += table[11] * BattleCom_GetMoveComboWeight() * chance / 255;
    }
    if (((BattlePlanStageRecord *)own)->stages[stage] >= 13) return;
    if (stage < 5 && ((u16 *)(own + 54))[stage] >= 999) return;
    *(u8 *)((uintptr_t)base + (u32)side + 8) = chance;
    if (((BattlePlanStageRecord *)own)->stages[stage] + gain >= 14) {
        gain = 13 - ((BattlePlanStageRecord *)own)->stages[stage];
    }
    factor = (13 - ((BattlePlanStageRecord *)own)->stages[stage]) * gain;
    amount = (table + 23)[stage] * BattleCom_GetStatStageWeight(stage) * factor * chance / 255;
    ((u32 *)base)[(u32)side + 13] += amount;
    switch (stage) {
    case 0:
        if (BattleMoveState_FindStrongestMove(side, 0) != 0) ((u32 *)base)[(u32)side + 13] += amount >> 1;
        break;
    case 1:
        if (BattleMoveState_FindStrongestMove(1 - side, 0) != 0) ((u32 *)base)[(u32)side + 13] += amount >> 1;
        break;
    case 2:
        if (*(u16 *)(other + 58) < *(u16 *)(own + 58)) ((u32 *)base)[(u32)side + 13] = 0;
        break;
    case 3:
        if (BattleMoveState_FindStrongestMove(side, 1) != 0) ((u32 *)base)[(u32)side + 13] += amount >> 1;
        break;
    case 4:
        if (BattleMoveState_FindStrongestMove(1 - side, 1) != 0) ((u32 *)base)[(u32)side + 13] += amount >> 1;
        break;
    }
    if (BattleRecord_HasMove(own, 226) != 0 && ((u8 *)sBattleTeams[side])[9] >= 2) {
        ((u32 *)base)[(u32)side + 13] += amount;
    }
    *(u8 *)base |= 2;
}

void BattlePlan_ScoreStatReduction(u8 *plan, u8 side, u8 move, u8 chance, u8 stage, u8 drop) {
    u8 factor;
    u8 *own;
    u8 *other;
    u8 move_type;
    s32 amount;
    BattlePlanScoreHeader *header;
    u8 *table;
    own = BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimActiveMon(1 - side);
    header = (BattlePlanScoreHeader *)(plan + 4);
    if ((other[24] & 0x10) != 0) return;
    if ((other[24] & 2) != 0) return;
    if (((BattlePlanStageRecord *)other)->stages[stage] < 2) return;
    if (stage < 5 && ((u16 *)(other + 54))[stage] < 2) return;
    if (Move_GetPower(move) > 0) {
        move_type = Move_GetType(move);
        if (BattleCom_GetSimTypeEffectiveness(other, move_type) == 0) return;
    }
    header->selected[side] = chance;
    if (((BattlePlanStageRecord *)other)->stages[stage] - drop <= 0) {
        drop = ((BattlePlanStageRecord *)other)->stages[stage] - 1;
    }
    factor = (((BattlePlanStageRecord *)other)->stages[stage] - 1) * drop;
    table = BattleCom_GetTrainerProfile(side);
    amount = (table + 30)[stage] * BattleCom_GetStatStageWeight(stage) * factor * chance / 255;
    switch (stage) {
    case 0:
        if (BattleMoveState_FindStrongestMove(1 - side, 0) != 0) amount += amount >> 1;
        break;
    case 1:
        if (BattleMoveState_FindStrongestMove(side, 0) != 0) amount += amount >> 1;
        break;
    case 2:
        if (*(u16 *)(other + 58) < *(u16 *)(own + 58)) amount = 0;
        break;
    case 3:
        if (BattleMoveState_FindStrongestMove(1 - side, 1) != 0) amount += amount >> 1;
        break;
    case 4:
        if (BattleMoveState_FindStrongestMove(side, 1) != 0) amount += amount >> 1;
        break;
    }
    header->score[side] += amount;
    header->flags |= 2;
}

void BattlePlan_ScoreHaze(u8 *plan, u8 side) {
    s32 first_stage;
    s32 second_stage;
    BattlePlanStageRecord *records[2];
    s32 i;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    base = (uintptr_t)plan + 4;
    records[0] = (void *)BattleCom_GetSimActiveMon(0);
    records[1] = (void *)BattleCom_GetSimActiveMon(1);
    for (i = 0; i < 7; i++) {
        first_stage = records[0]->stages[i];
        if (first_stage >= 8) {
            BattlePlan_ScoreStatReduction(plan, 1, 114, 0xFF, i, first_stage - 7);
        } else if (first_stage < 7) {
            BattlePlan_ScoreStatIncrease(plan, 0, 114, 0xFF, i, 7 - first_stage);
        }
        second_stage = records[1]->stages[i];
        if (second_stage >= 8) {
            BattlePlan_ScoreStatReduction(plan, 0, 114, 0xFF, i, second_stage - 7);
        } else if (second_stage < 7) {
            BattlePlan_ScoreStatIncrease(plan, 1, 114, 0xFF, i, 7 - second_stage);
        }
    }
    *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
    *(u8 *)base |= 2;
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattlePlan_AddRampageBonus(u8 *plan, u8 side) {
    u8 *state;
    u8 *sub;
    u8 value;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *table;
    u8 amount;
    base = (uintptr_t)plan + 4;
    state = BattleCom_GetSimSideState(side);
    sub = state + 8;
    if ((state[3] & 4) == 0) {
        //!bug: Later comparisons test the stored Boolean, not the getter result.
        value = Item_GetEffect(sub[1]) != 25;
        if (value != 0 && value != 16 && value != 15) {
            *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
            amount = BattleCom_GetVolatileStatusWeight();
            table = BattleCom_GetTrainerProfile(side);
            ((u32 *)base)[(u32)side + 13] += table[18] * amount;
        }
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScorePhazeMove(void *arg0, u8 arg1) {
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *sub;
    u8 *state;
    s32 mult;
    u8 var;
    void *table;

    base = (uintptr_t)arg0 + 4;
    state = BattleCom_GetSimSideState((1 - (u32)arg1) & 0xFF);
    sub = state + 8;
    if (state[2] >= 2) {
        var = 0;
        table = BattleCom_GetTrainerProfile(arg1);
        mult = *(u8 *)((u8 *)table + 0x3F) * BattleCom_GetUtilityEffectWeight();
        if (sub[0xD] >= 9) {
            var = (sub[0xD] - 7) >> 1;
        }
        if (sub[0x10] >= 9) {
            var += (sub[0x10] - 7) >> 1;
        }
        *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
        *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += var * mult;
        *(u8 *)base |= 2;
    }
}

s32 BattleCom_IsValidConversionSlot(u8 *arg0, u8 arg1) {
    u8 value;
    u8 result;
    value = *(u8 *)((uintptr_t)arg0 + arg1 + 4);
    if (value == 0) return 0;
    result = Move_GetType(value);
    if (result == 0x13) return 0;
    if (BattleCom_SimMonHasType(arg0, result) != 0) return 0;
    return 1;
}


s32 BattleCom_HasValidConversionMove(u8 *arg0) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (BattleCom_IsValidConversionSlot(arg0, i) != 0) {
            return 1;
        }
    }
    return 0;
}

u8 BattlePlan_CountResistingMoveSlots(u8 side, u8 target_type) {
    u8 count;
    u8 *record;
    s32 i;
    u8 move_type;
    count = 0;
    record = BattleCom_GetSimActiveMon(side);
    for (i = 0; i < 4; i++) {
        if (BattleCom_IsValidConversionSlot(record, i) != 0) {
            move_type = Move_GetType(*(u8 *)((uintptr_t)record + (u32)i + 4));
            if (Type_GetEffectiveness(target_type, move_type, move_type, 0) < 10) {
                count++;
            }
        }
    }
    return count;
}

extern u8 BattleCom_PredictBestAttackMove(u8);
void BattlePlan_AddConversionBonus(u8 *plan, u8 side) {
    u8 other_side;
    u8 move;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *table;
    u8 incoming_type;
    u8 count;
    u8 amount;
    base = (uintptr_t)plan + 4;
    other_side = 1 - side;
    move = *(u8 *)((uintptr_t)plan + (u32)other_side + 6);
    if (move == 0) {
        move = BattleCom_PredictBestAttackMove(other_side);
    }
    if (BattleCom_HasValidConversionMove(BattleCom_GetSimActiveMon(side)) != 0) {
        *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
        amount = BattleCom_GetUtilityEffectWeight();
        table = BattleCom_GetTrainerProfile(side);
        incoming_type = Move_GetType(move);
        count = BattlePlan_CountResistingMoveSlots(side, incoming_type);
        ((u32 *)base)[(u32)side + 13] += count * table[48] * amount;
        *(u8 *)base |= 2;
    }
}

void BattlePlan_AddFlinchBonus(u8 *plan, u8 side, u8 chance) {
    u8 *other;
    BattlePlanScoreHeader *base;
    u8 *table;
    u8 amount;
    base = (void *)(plan + 4);
    other = BattleCom_GetSimActiveMon((1 - (u32)side) & 0xFF);
    if (((other[24] & 0x10) == 0) && ((*(u16 *)(other + 38) & 0x27) == 0)) {
        if (BattleCom_DoesComActFirst(plan) != 0) {
            base->selected[side] = chance;
            amount = BattleCom_GetFlinchScoreWeight();
            table = BattleCom_GetTrainerProfile(side);
            base->score[side] += table[17] * amount * chance / 255;
            base->flags |= 2;
        }
    }
}

extern u8 BattleCom_GetRecoveryBonusWeight(void);
extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreRecoveryBonus(void *arg0, u8 arg1, u8 arg2) {
    void *state;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 pad;
    void *table;
    s32 amount;
    state=BattleCom_GetSimActiveMon((s32)arg1);
    if (*(u16 *)((u8 *)state+0x2A)!=*(u16 *)((u8 *)state+0x28)) {
        base=(uintptr_t)arg0+4;
        table=BattleCom_GetTrainerProfile(arg1);
        amount=*(u8 *)((u8 *)table+0x3D) * BattleCom_GetRecoveryBonusWeight();
        *(u8 *)((u8 *)base+(u32)arg1+8)=0xFF;
        if (*(u8 *)((u8 *)arg0+1)&2) amount>>=2;
        *(s32 *)((u8 *)base+((u32)arg1<<2)+0x34)+=amount;
        *(u8 *)base|=2;
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
extern u8 * BattleCom_GetSimSideState(u8);
void BattleCom_ScoreLightScreen(void *arg0, u8 arg1) { uintptr_t base; /* PORT: holds a pointer (was s32) */ void *table; u32 *entry; u8 amount; base = (uintptr_t)arg0 + 4; if ((BattleCom_GetSimSideState(arg1)[3] & 8) == 0) { *(u8 *)((u8 *)base + arg1 + 8) = 0xFF; amount = BattleCom_GetUtilityEffectWeight(); table = BattleCom_GetTrainerProfile(arg1); entry = (u32 *)((u8 *)base + (arg1 << 2) + 0x34); *entry += *(u8 *)((u8 *)table + 0x25) * amount; *(u8 *)base |= 2; } }


void BattleCom_ScoreTriAttack(void *arg0, u8 arg1, u8 arg2) {
    u8 local = arg2 / 3;

    BattlePlan_ScoreBurn(arg0, arg1, 0xA1, local);
    BattlePlan_ScoreFreeze(arg0, arg1, 0xA1, local);
    BattlePlan_ScoreParalysis(arg0, arg1, 0xA1, local);
}

extern u8 BattleCom_GetPredictedSwitchScore(void);
extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScorePartialTrap(void *arg0, u8 arg1) {
    u8 *state;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    s32 amount;
    void *table;
    state = BattleCom_GetSimActiveMon((1 - (u32)arg1) & 0xFF);
    if (state[0x23] > 0) return;
    if (state[0x18] & 0x10) return;
    table = BattleCom_GetTrainerProfile(arg1);
    base = (uintptr_t)arg0 + 4;
    amount = *(u8 *)((u8 *)table + 0x2D) * BattleCom_GetUtilityEffectWeight();
    *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += amount;
    *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += (amount * BattleCom_GetPredictedSwitchScore()) / 128;
    if ((state[0x15] & 0x10) && state[0x1F] >= 2) *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += amount;
    *(u8 *)((u8 *)base + arg1 + 8) = 0xFF;
    *(u8 *)base |= 2;
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreMist(void *arg0, u8 arg1) {
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    void *state;
    void *table;
    u8 amount;
    base = (uintptr_t)arg0 + 4;
    state = BattleCom_GetSimActiveMon(arg1);
    if (0 == (*(u8 *)((u8 *)state + 0x18) & 2)) {
        *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
        amount = BattleCom_GetUtilityEffectWeight();
        table = BattleCom_GetTrainerProfile(arg1);
        *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += *(u8 *)((u8 *)table + 0x26) * amount;
        *(u8 *)base |= 2;
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreFocusEnergy(void *arg0, u8 arg1) {
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    void *state;
    void *table;
    u8 amount;
    base = (uintptr_t)arg0 + 4;
    state = BattleCom_GetSimActiveMon(arg1);
    if (0 == (*(u8 *)((u8 *)state + 0x18) & 4)) {
        *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
        amount = BattleCom_GetUtilityEffectWeight();
        table = BattleCom_GetTrainerProfile(arg1);
        *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += *(u8 *)((u8 *)table + 0x27) * amount;
        *(u8 *)base |= 2;
    }
}

extern u8 *BattleCom_GetSimActiveMon(u8);
extern s32 BattleCom_SimMonHasMoveEffect(u8 *, u8);
void BattleCom_ScoreConfusion(void *arg0, u8 arg1, u8 arg2) { // PORT: arg0 is the plan (was s32)
    u8 *state;
    u8 *sub;
    u8 *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    s32 amount;
    void *table;
    s32 unused;

    state = BattleCom_GetSimSideState((1 - (u32)arg1) & 0xFF);
    sub = state + 8;
    other = BattleCom_GetSimActiveMon(arg1);
    if (Item_GetEffect(sub[1]) == 0x19) return;
    if (sub[0x17] & 0x80) return;
    if (sub[0x18] & 0x10) return;
    base = (uintptr_t)arg0 + 4;
    if (state[3] & 4) return;
    *(u8 *)((u8 *)base + (u32)arg1 + 8) = arg2;
    table = BattleCom_GetTrainerProfile(arg1);
    amount = (*(u8 *)((u8 *)table + 0x12) * BattleCom_GetVolatileStatusWeight() * arg2) / 255;
    *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += amount;
    if (BattleCom_SimMonHasMoveEffect(other, 0x6F)) {
        *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += amount;
    }
    *(u8 *)base |= 2;
}

extern u8 *BattleCom_GetSimActiveMon(u8);
void BattleCom_ScoreTransform(void *arg0, u8 arg1) { uintptr_t base; /* PORT: holds a pointer (was s32) */ base = (uintptr_t)arg0 + 4; if ((*(u8 *)((u8 *)BattleCom_GetSimActiveMon((1 - arg1) & 0xFF) + 0x19) & 8) == 0) { *(u8 *)((u8 *)base + arg1 + 8) = 0xFF; *(u8 *)((u8 *)base) |= 2; } }

extern void *BattleCom_GetTrainerProfile(u8);
extern u8 * BattleCom_GetSimSideState(u8);
void BattleCom_ScoreReflect(void *arg0, u8 arg1) { void *state; void *table; uintptr_t base; /* PORT: holds a pointer (was s32) */ u8 value; state = BattleCom_GetSimSideState(arg1); base = (uintptr_t)arg0 + 4; if ((*(u8 *)((u8 *)state + 3) & 0x10) == 0) { *(u8 *)((u8 *)base + arg1 + 8) = 0xFF; value = BattleCom_GetUtilityEffectWeight(); table = BattleCom_GetTrainerProfile(arg1); *(u32 *)((u8 *)base + (arg1 << 2) + 0x34) += (*(u8 *)((u8 *)table + 0x28)) * value; *(u8 *)((u8 *)base) |= 2; } }

extern u8 *BattleCom_GetSimActiveMon(u8);
void BattleCom_ScoreSubstitute(void *arg0, u8 arg1) { void *state; uintptr_t base; /* PORT: holds a pointer (was s32) */ state = BattleCom_GetSimActiveMon(arg1); base = (uintptr_t)arg0 + 4; if (((*(u8 *)((u8 *)state + 0x18) & 0x10) == 0) && (((s32)*(u16 *)((u8 *)state + 0x2A) >> 2) < (s32)*(u16 *)((u8 *)state + 0x28))) { *(u8 *)((u8 *)base + arg1 + 8) = 0xFF; *(u8 *)((u8 *)base) |= 2; } }

void BattlePlan_AddMimicBonus(u8 *plan, u8 side) {
    u8 *own;
    u8 *other;
    u8 move;
    s32 i;
    u8 *table;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 amount;
    base = (uintptr_t)plan + 4;
    own = BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimActiveMon((1 - (u32)side) & 0xFF);
    move = other[36];
    if ((move != 0) && (move != 165)) {
        for (i = 0; i < 4; i++) {
            if (own[i + 4] == move) {
                return;
            }
        }
        *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
        amount = BattleCom_GetUtilityEffectWeight();
        table = BattleCom_GetTrainerProfile(side);
        ((u32 *)base)[(u32)side + 13] += table[62] * amount;
        *(u8 *)base |= 2;
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreMetronome(void *arg0, u8 arg1) {
    void *table;
    u32 *entry;
    u8 amount;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    base = (uintptr_t)arg0 + 4;
    *(u8 *)((u8 *)base + arg1 + 8) = 0xFF;
    amount = BattleCom_GetUtilityEffectWeight();
    table = BattleCom_GetTrainerProfile(arg1);
    entry = (u32 *)((u8 *)base + (arg1 << 2) + 0x34);
    *entry += *(u8 *)((u8 *)table + 0x2F) * amount;
    *(u8 *)base |= 2;
}

void BattlePlan_AddLeechSeedBonus(u8 *plan, u8 side) {
    u8 *own;
    u8 *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u32 amount;
    u8 *table;
    own = BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimActiveMon((1 - (u32)side) & 0xFF);
    base = (uintptr_t)plan + 4;
    if ((other[24] & 0x90) == 0 && BattleCom_SimMonHasType(other, 22) == 0) {
        *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
        table = BattleCom_GetTrainerProfile(side);
        amount = table[19] * BattleCom_GetVolatileStatusWeight();
        ((u32 *)base)[(u32)side + 13] += amount;
        if (BattleCom_SimMonHasMoveEffect(own, 111) != 0) {
            ((u32 *)base)[(u32)side + 13] += amount;
        }
        *(u8 *)base |= 2;
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreDisable(void *arg0, u8 arg1) {
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *state;
    u8 flag;

    base = (uintptr_t)arg0 + 4;
    state = BattleCom_GetSimActiveMon((1 - (u32)arg1) & 0xFF);
    flag = state[0x24];
    if (flag == 0) {
        return;
    }
    if (flag == 0xA5) {
        return;
    }
    if (state[0x1D] > 0) {
        return;
    }
    *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
    *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += *(u8 *)((u8 *)BattleCom_GetTrainerProfile(arg1) + 0x29) * BattleCom_GetUtilityEffectWeight();
    *(u8 *)base |= 2;
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreEncore(void *arg0, u8 arg1) {
    uintptr_t sp18; /* PORT: holds a pointer (was s32) */
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 value;
    void *table;
    u8 sp1F;

    table = BattleCom_GetSimActiveMon((1 - (u32)arg1) & 0xFF);
    value = *(u8 *)((u8 *)table + 0x25);
    if ((value != 0) && (value != 0xA5) && (value != 0xE3) && (value != 0x77)) {
        base = (uintptr_t)arg0 + 4;
        if (!(*(u8 *)((u8 *)table + 0x19) & 0x10)) {
            *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
            sp18 = base;
            sp1F = BattleCom_GetVolatileStatusWeight();
            table = BattleCom_GetTrainerProfile(arg1);
            *(u32 *)((u8 *)sp18 + ((u32)arg1 << 2) + 0x34) += *(u8 *)((u8 *)table + 0x14) * sp1F;
            *(u8 *)sp18 |= 2;
        }
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreConversion2(void *arg0, u8 arg1) {
    void *ptr1;
    s32 index;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 val1;
    u8 val2;
    s32 mult;
    void *ptr2;

    base = (uintptr_t)arg0 + 4;
    index = arg1;
    ptr1 = BattleCom_GetSimActiveMon(index);
    ptr2 = BattleCom_GetSimActiveMon((1 - index) & 0xFF);
    val1 = *(u8 *)((u8 *)ptr2 + 0x24);
    if (val1 != 0) {
        val2 = Move_GetType(val1);
        if ((val2 != 0x13) && (BattleCom_SimMonHasType(ptr1, val2) == 0)) {
            *(u8 *)((u8 *)base + index + 8) = 0xFF;
            ptr2 = BattleCom_GetTrainerProfile(index);
            mult = *(u8 *)((u8 *)ptr2 + 0x31) * BattleCom_GetUtilityEffectWeight();
            if (Type_GetEffectiveness(val2, *(u8 *)((u8 *)ptr1 + 2), *(u8 *)((u8 *)ptr1 + 3), 0) >= 0xB) {
                *(u32 *)((u8 *)base + (index << 2) + 0x34) += mult;
            }
            *(u8 *)base |= 2;
        }
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreLockOn(void *arg0, u8 arg1) {
    void *state;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    s32 amount;
    void *table;
    
    state = BattleCom_GetSimActiveMon((1 - (u32)arg1) & 0xFF);
    if (*(u8 *)((u8 *)state + 0x18) & 0x10) return;
    base = (uintptr_t)arg0 + 4;
    if (*(u8 *)((u8 *)state + 0x19) & 0x20) return;
    
    *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
    table = BattleCom_GetTrainerProfile(arg1);
    amount = BattleCom_GetUtilityEffectWeight();
    amount *= *(u8 *)((u8 *)table + 0x32);
    *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += amount;
    *(u8 *)base |= 2;
    
}

void BattleCom_ScoreDestinyBond(void *arg0, u8 arg1) {
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    base = (uintptr_t)arg0 + 4;
    if (((u8 *)sBattleTeams[arg1])[9] >= 2) {
        *(u8 *)((u8 *)base + arg1 + 8) = 0xFF;
        *(u8 *)base |= 2;
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreSpite(void *arg0, u8 arg1) {
    u8 scratch[8];
    void *table;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 mult;
    u8 value;

    value = *((u8 *)BattleCom_GetSimActiveMon((1 - (u32)arg1) & 0xFF) + 0x24);
    if ((value != 0) && (value != 0xA5)) {
        base = ((uintptr_t)arg0 + 4) ^ 0;
        *((u8 *)base + (u32)arg1 + 8) = 0xFF;
        mult = BattleCom_GetDelayedMoveWeight();
        table = BattleCom_GetTrainerProfile(arg1);
        *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += *((u8 *)table + 0x33) * mult;
        *(u8 *)base |= 2;
    }
}


// Counts the side's entries that are active and have hp left.
// K&R definition: `side` is a FAKE second parameter, written before it is
// read, so the side pointer is allocated to $a1 as in the target.
u8 BattleCom_CountStatusedAliveMons(u8 arg0) {
    u8 count = 0;
    s32 i;
    B0Ent841524B4 *e;

    for (i = 0; i < ((B0Side841524B4 **)sBattleTeams)[arg0]->count; i++) {
        e = &((B0Side841524B4 **)sBattleTeams)[arg0]->ents[i];
        if (e->hp > 0 && e->active) {
            count++;
        }
    }
    return count;
}

void BattlePlan_AddHealBellBonus(u8 *plan, u8 side) {
    u8 *own;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u32 amount;
    u8 *table;
    own = BattleCom_GetSimActiveMon(side);
    base = (uintptr_t)plan + 4;
    if (BattleCom_TeamHasAliveStatusMask(side, 0xFF) != 0 || (own[23] & 0x80) != 0) {
        *(u8 *)base |= 2;
        *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
        table = BattleCom_GetTrainerProfile(side);
        amount = table[52] * BattleCom_GetUtilityEffectWeight();
        // BattleCom_CountStatusedAliveMons has a K&R definition, so narrow the argument here.
        ((u32 *)base)[(u32)side + 13] += amount * BattleCom_CountStatusedAliveMons(side & 0xFF);
    }
}

void BattlePlan_AddStealableItemBonus(u8 *plan, u8 side) {
    u8 *own;
    u8 *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *table;
    u8 amount;
    own = BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimActiveMon((1 - (u32)side) & 0xFF);
    base = (uintptr_t)plan + 4;
    if (own[1] == 0 && other[1] != 0 && Item_IsMail(other[1]) == 0) {
        *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
        amount = BattleCom_GetUtilityEffectWeight();
        table = BattleCom_GetTrainerProfile(side);
        ((u32 *)base)[(u32)side + 13] += table[53] * amount;
        *(u8 *)base |= 2;
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreSleepTalk(void *arg0, u8 arg1) {
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    void *state;
    void *table;
    u8 amount;
    base = (uintptr_t)arg0 + 4;
    state = BattleCom_GetSimActiveMon(arg1);
    if (((*(u16 *)((u8 *)state + 0x26) & 7) != 0)) {
        *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
        amount = BattleCom_GetUtilityEffectWeight();
        table = BattleCom_GetTrainerProfile(arg1);
        *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += *(u8 *)((u8 *)table + 0x36) * amount;
        *(u8 *)base |= 2;
    }
}

extern u8 BattleCom_GetPredictedSwitchScore(void);
extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreMeanLook(void *arg0, u8 arg1)
{
    u8 *state;
    u8 *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    s32 amount;
    void *table;

    base = (uintptr_t)arg0 + 4;
    state = BattleCom_GetSimActiveMon(arg1);
    table = (void *)(u32)arg1;
    other = BattleCom_GetSimActiveMon((u8)(1 - (uintptr_t)table));
    if (!(state[0x19] & 0x80) && (*(u8 *)((u8 *)(sBattleTeams[1 - ((uintptr_t)table)]) + 9) >= 2) && (BattleCom_SimMonHasMoveEffect(other, 0x7F) == 0)) {
        table = BattleCom_GetTrainerProfile(arg1);
        amount = BattleCom_GetUtilityEffectWeight();
        amount *= *(u8 *)((u8 *)table + 0x2D);
        *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += amount;
        *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += (amount * BattleCom_GetPredictedSwitchScore()) / 128;
        if ((other[0x15] & 0x10) && (other[0x1F] >= 2)) {
            *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += amount;
        }
        *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
        *(u8 *)base |= 2;
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreNightmare(void *arg0, u8 arg1) {
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *state;
    void *table;

    state = BattleCom_GetSimActiveMon((1 - (u32)arg1) & 0xFF);
    if (!(state[0x18] & 0x10)) {
        if (*(u16 *)(state + 0x26) & 7) {
            base = (uintptr_t)arg0 + 4;
            if (!(state[0x15] & 1)) {
                *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
                table = BattleCom_GetTrainerProfile(arg1);
                *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) = *(u8 *)((u8 *)table + 0x16) * BattleCom_GetUtilityEffectWeight();
                *(u8 *)base |= 2;
            }
        }
    }
}

void BattlePlan_ScoreCurse(u8 *plan, u8 side) {
    u8 *own;
    u8 *other;
    u8 other_side;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *table;
    base = (uintptr_t)plan + 4;
    own = BattleCom_GetSimActiveMon(side);
    other_side = 1 - side;
    other = BattleCom_GetSimActiveMon(other_side);
    if (BattleCom_SimMonHasType(own, 8) != 0) {
        if (((other[21] & 2) == 0) && ((other[24] & 0x10) == 0)) {
            *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
            table = BattleCom_GetTrainerProfile(side);
            ((u32 *)base)[(u32)side + 13] = table[22] * BattleCom_GetUtilityEffectWeight();
            *(u8 *)base |= 2;
        }
    } else {
        BattlePlan_ScoreStatIncrease(plan, side, 174, 0xFF, 0, 1);
        BattlePlan_ScoreStatIncrease(plan, side, 174, 0xFF, 1, 1);
        BattlePlan_ScoreStatReduction(plan, other_side, 174, 0xFF, 2, 1);
    }
}

extern void * BattleCom_GetTrainerProfile(u8);


void BattleCom_ScoreProtect(void *arg0, u8 arg1) {
    u8 chance;
    u8 *own;
    u8 *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    s32 amount;
    void *table;
    own = BattleCom_GetSimActiveMon(arg1);
    other = BattleCom_GetSimActiveMon((1 - (u32)arg1) & 0xFF);
    base = (uintptr_t)arg0 + 4;
    chance = 0xFF >> own[0x21];
    *(u8 *)((u8 *)base + (u32)arg1 + 8) = chance;
    table = BattleCom_GetTrainerProfile(arg1);
    amount = *(u8 *)((u8 *)table + 0x37) * BattleCom_GetUtilityEffectWeight() * chance / 255;
    if (*(u8 *)(other + 0x17) & 0x10) ((u32 *)base)[(u32)arg1 + 13] += amount;
    if (*(u16 *)(other + 0x26) & 0x18) {
        ((u32 *)base)[(u32)arg1 + 13] += amount >> 1;
        if (*(u8 *)(other + 0x19) & 1) ((u32 *)base)[(u32)arg1 + 13] += amount;
    }
    if (*(u8 *)(other + 0x15) & 3) ((u32 *)base)[(u32)arg1 + 13] += amount;
    if (*(u8 *)(other + 0x15) & 0x10) {
        // FAKE: the constant branch changes the a1/a2 register assignment of the
        // bump; without it the differ scores 65.
        if (1) { ((u32 *)base)[(u32)arg1 + 13] += amount; }
    }
    *(u8 *)base |= 2;
}

extern void * BattleCom_GetTrainerProfile(u8);
extern u8 * BattleCom_GetSimSideState(u8);
void BattleCom_ScoreSpikes(void *arg0, u8 arg1) { uintptr_t base; /* PORT: holds a pointer (was s32) */ void *table; u32 *entry; u8 amount; base = (uintptr_t)arg0 + 4; if ((BattleCom_GetSimSideState((0x1 - (u32)arg1) & 0xFF)[3] & 1) == 0) { *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF; amount = BattleCom_GetUtilityEffectWeight(); table = BattleCom_GetTrainerProfile(arg1); entry = (u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34); *entry += *(u8 *)((u8 *)table + 0x38) * amount; *(u8 *)base |= 2; } }

s32 BattlePlan_HasOnlyNormalOrFightingMoves(u8 *state) {
    s32 i;
    u16 type;
    for (i = 0; i < 4; i++) {
        if (state[i + 4] == 0) {
            break;
        }
        type = Move_GetType(state[i + 4]);
        //!bug The retail code tests the power getter address instead of calling it.
        if (type != 0 && type != 1 && Move_GetPower != NULL) {
            return 0;
        }
    }
    return 1;
}

u8 BattlePlan_CountHitObstacles(u8 side) {
    u8 result;
    u8 *own;
    u8 *other;
    result = 0;
    own = BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimActiveMon((1 - side) & 0xFF);
    if (own[18] < 7) {
        result = 1;
    }
    if (other[19] >= 8) {
        result++;
    }
    if (BattleCom_SimMonHasType(other, 8) != 0 && BattlePlan_HasOnlyNormalOrFightingMoves(own) != 0) {
        result += 2;
    }
    return result;
}

void BattlePlan_AddHitObstacleBonus(u8 *plan, u8 side) {
    u8 count;
    u8 *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *table;
    u32 *score;
    u8 amount;
    BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimActiveMon((1 - (u32)side) & 0xFF);
    base = (uintptr_t)plan + 4;
    if ((other[21] & 8) == 0) {
        *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
        count = BattlePlan_CountHitObstacles(side);
        if (count > 0) {
            amount = BattleCom_GetUtilityEffectWeight();
            table = BattleCom_GetTrainerProfile(side);
            score = (u32 *)((uintptr_t)base + ((u32)side << 2));
            score[13] += count * table[57] * amount;
            *(u8 *)base |= 2;
        }
    }
}

void BattlePlan_AddPerishSongBonus(u8 *plan, u8 side) {
    u8 *own;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    s32 index;
    u32 amount;
    u8 *table;
    own = BattleCom_GetSimActiveMon(side);
    index = side;
    base = (uintptr_t)plan + 4;
    if ((BattleCom_GetSimActiveMon((1 - index) & 0xFF)[21] & 0x10) == 0 && ((u8 *)sBattleTeams[side])[9] >= 2) {
        *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
        table = BattleCom_GetTrainerProfile(side);
        amount = table[58] * BattleCom_GetUtilityEffectWeight();
        ((u32 *)base)[(u32)side + 13] += amount;
        if (sBattleTeams[1 - index][9] /* PORT: the other side (was a 4-byte stride back from D_841951FC) */ == 1) {
            ((u32 *)base)[(u32)side + 13] += amount * 3;
        }
        if (BattleCom_SimMonHasMoveEffect(own, 111) != 0) {
            ((u32 *)base)[(u32)side + 13] += amount;
        }
        *(u8 *)base |= 2;
    }
}

void BattlePlan_AddSandstormBonus(u8 *plan, u8 side) {
    u8 *own;
    u8 *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    s32 amount;
    u8 *table;
    base = (uintptr_t)plan + 4;
    own = BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimActiveMon((1 - (u32)side) & 0xFF);
    if (BattleCom_GetSimBattleState()[408] == 3) return;
    *(u8 *)((uintptr_t)base + (u32)side + 8) = 0xFF;
    table = BattleCom_GetTrainerProfile(side);
    amount = table[44] * BattleCom_GetWeatherScoreWeight();
    if (BattleCom_SimMonHasType(own, 5) != 0 || BattleCom_SimMonHasType(own, 4) != 0 || BattleCom_SimMonHasType(own, 9) != 0) {
        ((u32 *)base)[(u32)side + 13] += amount;
    }
    if (BattleCom_SimMonHasType(other, 5) != 0 || BattleCom_SimMonHasType(other, 4) != 0 || BattleCom_SimMonHasType(other, 9) != 0) {
        ((u32 *)base)[(u32)side + 13] -= amount;
    }
    if (BattleCom_SimMonHasMoveEffect(own, 111) != 0) {
        ((u32 *)base)[(u32)side + 13] += amount;
    }
    ((u32 *)base)[(u32)side + 13] += amount / 2;
    *(u8 *)base |= 2;
}

void BattlePlan_ScoreEndure(u8 *plan, u8 side) {
    u8 chance;
    u8 *own;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    s32 amount;
    u8 *table;
    base = (uintptr_t)plan + 4;
    own = BattleCom_GetSimActiveMon(side);
    chance = 0xFF >> own[33];
    plan[(u32)side + 12] = chance;
    table = BattleCom_GetTrainerProfile(side);
    amount = table[55] * BattleCom_GetUtilityEffectWeight() * chance / 255;
    if (BattleCom_SimMonHasMoveEffect(own, 99) != 0) {
        if (*(u16 *)(own + 40) * 48 / *(u16 *)(own + 42) >= 6) {
            ((u32 *)base)[(u32)side + 13] += amount;
        }
    }
    *(u8 *)base |= 2;
}

extern void BattleCom_ScoreConfusion(void *arg0, u8 arg1, u8 arg2);
extern u8 *BattleCom_GetSimActiveMon(u8);
void BattleCom_ScoreSwagger(void *arg0, u8 arg1, u8 arg2) { // PORT: arg0 is the plan (was s32)
    if ((s32) (*(u8 *)((u8 *)(BattleCom_GetSimActiveMon((1 - arg1) & 0xFF)) + (0xD))) < 0xD) {
        BattleCom_ScoreConfusion(arg0, arg1, arg2);
    }
}

extern s32 func_80064474(u8, u16);
extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreAttract(void *arg0, u8 arg1) {
    u8 val1;
    void *ptr1, *ptr2;
    s32 index;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 amount;
    u8 val2;

    base = (uintptr_t)arg0 + 4;
    index = arg1;
    ptr1 = BattleCom_GetSimActiveMon(index);
    ptr2 = BattleCom_GetSimActiveMon((1 - index) & 0xFF);
    if (!(*(u8 *)((u8 *)ptr2 + 0x15) & 0x80)) {
        val1 = func_80064474(*(u8 *)ptr1, *(u16 *)((u8 *)ptr1 + 0x40));
        val2 = func_80064474(*(u8 *)ptr2, *(u16 *)((u8 *)ptr2 + 0x40));
        if ((val1 != 0) && (val2 != 0) && (val1 != val2)) {
            *(u8 *)((u8 *)base + index + 8) = 0xFF;
            amount = BattleCom_GetVolatileStatusWeight();
            ptr1 = BattleCom_GetTrainerProfile(index);
            *(u32 *)((u8 *)base + (index << 2) + 0x34) += *(u8 *)((u8 *)ptr1 + 0x15) * amount;
            *(u8 *)base |= 2;
        }
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreSafeguard(void *arg0, u8 arg1) {
    u8 *state;
    u8 *sub;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    void *table;
    s32 unused;
    base = (uintptr_t)arg0 + 4;
    state = BattleCom_GetSimSideState(arg1);
    sub = state + 8;
    table = BattleCom_GetTrainerProfile(arg1);
    if (!(state[3] & 4)) {
        if (BattleCom_SimMonHasMoveEffect(sub, 0x1B) != 0) {
            *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += *(u8 *)((u8 *)table + 0xB) * BattleCom_GetMoveComboWeight();
        }
        *(u8 *)((u8 *)base + (u32)arg1 + 8) = 0xFF;
        *(u32 *)((u8 *)base + ((u32)arg1 << 2) + 0x34) += *(u8 *)((u8 *)table + 0x3B) * BattleCom_GetUtilityEffectWeight();
        *(u8 *)base |= 2;
    }
}

void BattlePlan_AddBatonPassBonus(u8 *plan, u8 side) {
    u8 *record;
    u8 *sub;
    s32 amount;
    u8 *table;
    s32 i;
    s32 stage_index;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    base = (uintptr_t)plan + 4;
    record = BattleCom_GetSimSideState(side);
    sub = record + 8;
    table = BattleCom_GetTrainerProfile(side);
    if (record[2] < 2) return;
    amount = table[46] * BattleCom_GetUtilityEffectWeight();
    if (record[1] != ((u8 *)sBattleTeams[side])[10]) {
        goto mark_plan;
    }
    i = 0;
    do {
        stage_index = i + 13;
        if (sub[stage_index] >= 8) {
            ((u32 *)base)[(u32)side + 13] += amount >> 2;
        }
        i++;
    } while (i < 7);
mark_plan:
    *(u8 *)base |= 2;
}

u8 *BattleCom_GetSimSideState(u8);
u8 BattleCom_CountRapidSpinHazards(u8 arg0) { u8 *state; u8 result; state = BattleCom_GetSimSideState(arg0); result = 0; if ((state[0x20] & 0x80) != 0) result = 1; if ((state[3] & 1) != 0) { result++; result &= 0xFF; } if (state[0x2B] > 0) result++; return result; }

void BattlePlan_AddConditionCountBonus(u8 *state, u8 side) {
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u32 *entry;
    u8 count;
    u8 amount;
    base = (uintptr_t)state + 4;
    state[(u32)side + 12] = 0xFF;
    amount = BattleCom_GetUtilityEffectWeight();
    count = BattleCom_CountRapidSpinHazards(side);
    entry = (u32 *)(base + ((u32)side << 2));
    entry[13] += ((u32)count << 7) * amount;
    *(u8 *)base |= 2;
}

extern u8 BattleCom_PredictBestAttackMove(u8);
void BattlePlan_AddRainDanceBonus(u8 *plan, u8 side) {
    u8 *own;
    BattlePlanScoreHeader *base;
    s32 amount;
    u8 *table;
    own = BattleCom_GetSimActiveMon(side);
    base = (void *)(plan + 4);
    if (BattleCom_GetSimBattleState()[408] != 1) {
        base->selected[side] = 0xFF;
        table = BattleCom_GetTrainerProfile(side);
        amount = table[43] * BattleCom_GetWeatherScoreWeight();
        if (BattleRecord_HasPoweredMoveOfType(own, 21) != 0) {
            base->score[side] += amount;
        }
        if (Move_GetType(BattleCom_PredictBestAttackMove((1 - (u32)side) & 0xFF)) == 20) {
            base->score[side] += amount;
        }
        if (BattleRecord_HasMove(own, 87) != 0) {
            base->score[side] += amount;
        }
        base->score[side] += amount / 2;
        base->flags |= 2;
    }
}

void BattlePlan_AddSunnyDayBonus(u8 *plan, u8 side) {
    u8 *own;
    BattlePlanScoreHeader *base;
    s32 amount;
    u8 *table;
    own = BattleCom_GetSimActiveMon(side);
    base = (void *)(plan + 4);
    if (BattleCom_GetSimBattleState()[408] != 2) {
        base->selected[side] = 0xFF;
        table = BattleCom_GetTrainerProfile(side);
        amount = table[42] * BattleCom_GetWeatherScoreWeight();
        if (BattleRecord_HasPoweredMoveOfType(own, 20) != 0) {
            base->score[side] += amount;
        }
        if (Move_GetType(BattleCom_PredictBestAttackMove((1 - (u32)side) & 0xFF)) == 21) {
            base->score[side] += amount;
        }
        if (BattleRecord_HasMove(own, 76) != 0) {
            base->score[side] += amount;
        }
        base->score[side] += amount / 2;
        base->flags |= 2;
    }
}

void BattleCom_ScoreBellyDrum(void *arg0, u8 arg1)
{
  u8 *state;
  int new_var;
  state = BattleCom_GetSimActiveMon(arg1);
  new_var = 4;
  BattleCom_GetSimActiveMon((1 - ((u32) arg1)) & 0xFF);
  if ((((*((u16 *) (state + 0x28))) >= ((*((u16 *) (state + 0x2A))) >> 1)) && (state[0xD] < 0xD)) && ((*((u16 *) (state + 0x36))) < 0x3E7))
  {
    BattlePlan_ScoreStatIncrease(arg0, arg1, 0xBB, 0xFF, 0, 0xD);
    *(((u8 *) arg0) + new_var) |= 2;
  }
}

s32 BattlePlan_HasUnfavorableStages(u8 *plan, u8 side) {
    s32 i;
    BattlePlanStageRecord *own;
    BattlePlanStageRecord *other;
    own = (void *)BattleCom_GetSimActiveMon(side);
    other = (void *)BattleCom_GetSimActiveMon((1 - (u32)side) & 0xFF);
    for (i = 0; i < 7; i++) {
        if (own->stages[i] < 7) {
            return 1;
        }
        if (other->stages[i] > 7) {
            return 1;
        }
    }
    return 0;
}

void BattlePlan_AddPsychUpBonus(u8 *plan, u8 side) {
    BattlePlanStageRecord *own;
    s32 i;
    s32 difference;
    BattlePlanStageRecord *other;
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    base = (uintptr_t)plan + 4;
    own = (void *)BattleCom_GetSimActiveMon(side);
    other = (void *)BattleCom_GetSimActiveMon((1 - (u32)side) & 0xFF);
    if (BattlePlan_HasUnfavorableStages(plan, side) != 0) {
        for (i = 0; i < 7; i++) {
            difference = other->stages[i] - own->stages[i];
            if (difference > 0) {
                BattlePlan_ScoreStatIncrease(plan, side, 244, 0xFF, i, difference);
            }
        }
        *(u8 *)base |= 2;
    }
}

extern void * BattleCom_GetTrainerProfile(u8);
void BattleCom_ScoreFutureSight(void *arg0, u8 arg1)
{
  uintptr_t base; /* PORT: holds a pointer (was s32) */
  void *table;
  u8 *new_var;
  volatile unsigned char amount;
  base = (uintptr_t)arg0 + 4; // PORT: no (s32) on the pointer (it truncated the plan's address)
  if ((*((u8 *) (((u8 *) BattleCom_GetSimActiveMon(arg1)) + 0x22))) == 0)
  {
    *((u8 *) ((((u8 *) ((uintptr_t)base)) + ((u32) arg1)) + 8)) = 0xFF;
    amount = BattleCom_GetDelayedMoveWeight();
    table = BattleCom_GetTrainerProfile(arg1);
    new_var = (u8 *) table;
    *((u32 *) ((((u8 *) ((uintptr_t)base)) + (((u32) arg1) << 2)) + 0x34)) += (*((u8 *) (new_var + 0x3C))) * amount;
    *((u8 *) ((uintptr_t)base)) |= 2;
  }
}



void BattleCom_ScoreMoveSecondaryEffect(void *arg0, u8 arg1) {
    s32 unused; // FAKE: unused; without it the byte locals move to 0x2e/0x2f.
    u8 selected_move;
    u8 roll;

    selected_move = *(u8 *)((u8 *)arg0 + arg1 + 6);
    roll = Move_GetEffectChance(selected_move);
    if (selected_move == 0)
        return;
    if (BattleCom_GetDecidingSide() == arg1) {
        do {
            switch (Move_GetEffect(selected_move)) {
            case 1:
            BattlePlan_ScoreSleep(arg0, arg1, 0xFF);
                break;
            case 33:
            case 66:
            BattlePlan_ScorePoison(arg0, arg1, selected_move, 0xFF);
                break;
            case 2:
            case 77:
            BattlePlan_ScorePoison(arg0, arg1, selected_move, roll);
                break;
            case 4:
            case 108:
            case 125:
            BattlePlan_ScoreBurn(arg0, arg1, selected_move, roll);
                break;
            case 5:
            BattlePlan_ScoreFreeze(arg0, arg1, selected_move, roll);
                break;
            case 67:
            BattlePlan_ScoreParalysis(arg0, arg1, selected_move, 0xFF);
                break;
            case 6:
            case 152:
            BattlePlan_ScoreParalysis(arg0, arg1, selected_move, roll);
                break;
            case 10:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 0, 1);
                break;
            case 50:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 0, 2);
                break;
            case 139:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, roll, 0, 2);
                break;
            case 11:
            case 145:
            case 156:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 1, 1);
                break;
            case 51:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 1, 2);
                break;
            case 138:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, roll, 1, 2);
                break;
            case 12:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 2, 1);
                break;
            case 52:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 2, 2);
                break;
            case 13:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 3, 1);
                break;
            case 53:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 3, 2);
                break;
            case 14:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 4, 1);
                break;
            case 54:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 4, 2);
                break;
            case 15:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 5, 1);
                break;
            case 55:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 5, 2);
                break;
            case 16:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 6, 1);
                break;
            case 56:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, 0xFF, 6, 2);
                break;
            case 140:
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, roll, 0, 1);
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, roll, 1, 1);
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, roll, 2, 1);
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, roll, 3, 1);
            BattlePlan_ScoreStatIncrease(arg0, arg1, selected_move, roll, 4, 1);
                break;
            case 18:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 0, 1);
                break;
            case 58:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 0, 2);
                break;
            case 68:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, roll, 0, 1);
                break;
            case 19:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 1, 1);
                break;
            case 59:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 1, 2);
                break;
            case 69:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, roll, 1, 1);
                break;
            case 20:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 2, 1);
                break;
            case 60:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 2, 2);
                break;
            case 70:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, roll, 2, 1);
                break;
            case 21:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 3, 1);
                break;
            case 61:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 3, 2);
                break;
            case 71:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, roll, 3, 1);
                break;
            case 22:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 4, 1);
                break;
            case 62:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 4, 2);
                break;
            case 72:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, roll, 4, 1);
                break;
            case 23:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 5, 1);
                break;
            case 63:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 5, 2);
                break;
            case 73:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, roll, 5, 1);
                break;
            case 24:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 6, 1);
                break;
            case 64:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, 0xFF, 6, 2);
                break;
            case 74:
            BattlePlan_ScoreStatReduction(arg0, arg1, selected_move, roll, 6, 1);
                break;
            case 25:
            BattlePlan_ScoreHaze(arg0, arg1);
                break;
            case 27:
            BattlePlan_AddRampageBonus(arg0, arg1);
                break;
            case 28:
            BattleCom_ScorePhazeMove(arg0, arg1);
                break;
            case 30:
            BattlePlan_AddConversionBonus(arg0, arg1);
                break;
            case 141:
            BattlePlan_AddFlinchBonus(arg0, arg1, 0xFF);
                break;
            case 31:
            case 146:
            BattlePlan_AddFlinchBonus(arg0, arg1, roll);
                break;
            case 32:
            case 132:
            case 133:
            case 134:
            BattleCom_ScoreRecoveryBonus(arg0, arg1, selected_move);
                break;
            case 35:
            BattleCom_ScoreLightScreen(arg0, arg1);
                break;
            case 36:
            BattleCom_ScoreTriAttack(arg0, arg1, roll);
                break;
            case 42:
            BattleCom_ScorePartialTrap(arg0, arg1);
                break;
            case 46:
            BattleCom_ScoreMist(arg0, arg1);
                break;
            case 47:
            BattleCom_ScoreFocusEnergy(arg0, arg1);
                break;
            case 49:
            BattleCom_ScoreConfusion(arg0, arg1, 0xFF);
                break;
            case 76:
            BattleCom_ScoreConfusion(arg0, arg1, roll);
                break;
            case 57:
            BattleCom_ScoreTransform(arg0, arg1);
                break;
            case 65:
            BattleCom_ScoreReflect(arg0, arg1);
                break;
            case 79:
            BattleCom_ScoreSubstitute(arg0, arg1);
                break;
            case 82:
            BattlePlan_AddMimicBonus(arg0, arg1);
                break;
            case 83:
            BattleCom_ScoreMetronome(arg0, arg1);
                break;
            case 84:
            BattlePlan_AddLeechSeedBonus(arg0, arg1);
                break;
            case 86:
            BattleCom_ScoreDisable(arg0, arg1);
                break;
            case 90:
            BattleCom_ScoreEncore(arg0, arg1);
                break;
            case 93:
            BattleCom_ScoreConversion2(arg0, arg1);
                break;
            case 94:
            BattleCom_ScoreLockOn(arg0, arg1);
                break;
            case 98:
            BattleCom_ScoreDestinyBond(arg0, arg1);
                break;
            case 100:
            BattleCom_ScoreSpite(arg0, arg1);
                break;
            case 102:
            BattlePlan_AddHealBellBonus(arg0, arg1);
                break;
            case 105:
            BattlePlan_AddStealableItemBonus(arg0, arg1);
                break;
            case 97:
            BattleCom_ScoreSleepTalk(arg0, arg1);
                break;
            case 106:
            BattleCom_ScoreMeanLook(arg0, arg1);
                break;
            case 107:
            BattleCom_ScoreNightmare(arg0, arg1);
                break;
            case 109:
            BattlePlan_ScoreCurse(arg0, arg1);
                break;
            case 111:
            BattleCom_ScoreProtect(arg0, arg1);
                break;
            case 112:
            BattleCom_ScoreSpikes(arg0, arg1);
                break;
            case 113:
            BattlePlan_AddHitObstacleBonus(arg0, arg1);
                break;
            case 114:
            BattlePlan_AddPerishSongBonus(arg0, arg1);
                break;
            case 115:
            BattlePlan_AddSandstormBonus(arg0, arg1);
                break;
            case 116:
            BattlePlan_ScoreEndure(arg0, arg1);
                break;
            case 118:
            BattleCom_ScoreSwagger(arg0, arg1, roll);
                break;
            case 120:
            BattleCom_ScoreAttract(arg0, arg1);
                break;
            case 124:
            BattleCom_ScoreSafeguard(arg0, arg1);
                break;
            case 127:
            BattlePlan_AddBatonPassBonus(arg0, arg1);
                break;
            case 129:
            BattlePlan_AddConditionCountBonus(arg0, arg1);
                break;
            case 136:
            BattlePlan_AddRainDanceBonus(arg0, arg1);
                break;
            case 137:
            BattlePlan_AddSunnyDayBonus(arg0, arg1);
                break;
            case 142:
            BattleCom_ScoreBellyDrum(arg0, arg1);
                break;
            case 143:
            BattlePlan_AddPsychUpBonus(arg0, arg1);
                break;
            case 148:
            BattleCom_ScoreFutureSight(arg0, arg1);
            }
        } while (0);
    }
}
