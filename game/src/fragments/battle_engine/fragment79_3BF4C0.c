#include "global.h"
#include "fragment79.h"
#include "638E0.h"
#include "moves.h"

extern MoveStatRecord *BattleCom_GetMonTrackedRecord(u8 arg0, u8 arg1); // PORT: as defined in fragment79_3C50B0.c (was declared with one argument)
extern s32 BattleCom_HasMonTrackedFlag(u8, u8, s32);

/* Computes a side's probability (0..255) of executing its move under Freeze, Sleep, Confusion, Attract, Paralysis, and recharge. */
void BattleCom_CalcMoveExecutionChance(u8 *plan, u8 side) {
    u8 *slot;
    unk_func_84154C10 *own;
    unk_func_84154C10 *other;
    u8 move;
    u8 a1;
    u8 a3;
    u8 x;

    own = BattleCom_GetSimActiveMon(side);
    other = BattleCom_GetSimActiveMon(1 - side);
    // PORT: decomp FAKE dropped: it reads an uninitialised local (UB; clang may compile the path into a trap)
    slot = plan;
    slot += side;
    slot += 4;
    move = slot[2];
    if (own->hp == 0) {
        slot[4] = 1;
        return;
    }
    if (other->hp == 0) {
        return;
    }
    if (own->subStatus4 & SUBSTATUS4_RECHARGE) {
        return;
    }
    if (own->subStatus3 & SUBSTATUS3_FLINCHED) {
        return;
    }
    slot[4] = 0xFF;
    a1 = own->statusCondition;
    if (a1 & STATUS_FREEZE) {
        if (move != FLAME_WHEEL && move != SACRED_FIRE) {
            slot[4] = 0x19;
        }
    } else if (own->statusCondition & STATUS_SLEEP_MASK) {
        a1 = BattleCom_GetSimSideState(side)->unk_01;
        a3 = BattleCom_GetMonTrackedRecord(side, a1)->unk_0C[1]; // PORT: retail passes a1 (lbu a1, 1(v0)); it was dropped
        if (BattleCom_HasMonTrackedFlag(side, a1, 0x20) != 0) {
            if (a3 < 2 && move != SLEEP_TALK && move != SNORE) {
                slot[4] = 1;
            } else {
                slot[4] = 0xFF;
            }
        } else {
            if (a3 <= 0) {
                x = 1;
            } else if (a3 < 3) {
                x = ((BattleCom_GetTurnRandomByte() & 3) + 1) * (a3 + 1) << 4;
            } else {
                x = 0xFF;
            }
            if (move != SLEEP_TALK && move != SNORE) {
                slot[4] = x;
            } else {
                slot[4] = 0xFF - x;
            }
        }
    }
    if (own->subStatus3 & SUBSTATUS3_CONFUSED) {
        slot[4] = slot[4] * 0.7;
    }
    if (own->subStatus1 & SUBSTATUS1_IN_LOVE) {
        slot[4] = slot[4] * 0.7;
    }
    if (own->statusCondition & STATUS_PARALYSIS) {
        slot[4] = slot[4] * 0.8;
    }
    switch (Move_GetEffect(move)) {
        case 0x27:
        case 0x4B:
        case 0x91:
        case 0x9B:
            if (slot[4] < 0xFF) {
                slot[4] = slot[4] * 0.7;
            }
            break;
        case 0x97:
            if (slot[4] < 0xFF) {
                if (BattleCom_GetSimWeather() != 2) {
                    slot[4] = slot[4] * 0.7;
                }
            }
            break;
    }
}

extern void BattleCom_InitAccuracyContext(Fragment79AccuracyContext *, u8, u8);

/* Computes and stores a side's effective move accuracy in eval.unk06[side]. */
void BattlePlan_UpdateMoveAccuracy(u8 *plan, u8 side) {
    u8 move;
    u8 *entry;
    Fragment79AccuracyContext context; // PORT: typed (was u8[12]; holds two pointers)
    entry = (u8 *)((uintptr_t)plan + (u32)side);
    move = entry[6];
    BattleCom_GetSimActiveMon(side);
    if (move != 0) {
        BattleCom_InitAccuracyContext((u8 *)&context, side, move);
        BattleCom_EvaluateMoveAccuracy((u8 *)&context);
        entry[10] = context.accuracy;
    }
}

extern void BattleCom_PlanMoveDamageAndHeal(void *, u8);

/* Evaluates and doubles Pursuit (228) damage when simulating an opposing switch-out. */
void BattlePlan_ApplyPursuitMultiplier(u8 *state, u8 side) {
    u8 *entry;
    if (*(u8 *)((uintptr_t)state + (u32)side + 6) == 228) {
        BattleCom_PlanMoveDamageAndHeal(state, side);
        entry = (u8 *)((uintptr_t)state + ((u32)side << 1));
        entry += 4;
        *(u16 *)(entry + 10) *= 2;
    }
}

/* Adds Spikes entry-hazard damage (1/8 max HP) to eval.unk22[side] when switching into Spikes. */
void BattleCom_ApplySpikesSwitchDamage(void *plan, u8 side) {
    Frag79Eval *base; /* PORT: holds a pointer (was s32) */
    unk_D_8419E780 *mon;
    s16 amount;

    mon = BattleCom_GetSimSideState(side);
    if ((mon->unk_03 & 1) == 0) return;
    if (BattleCom_SimMonHasType((u8 *) mon + 8, 2) != 0) return;
    base = (uintptr_t)plan + 4;
    amount = BattleCom_CalcClampedHpFraction(mon->mon.hp, mon->mon.maxHp, 3);
    base->unk22[(u32)side] += amount;
}
