#include "global.h"
#include "fragment79.h"
#include "638E0.h"


extern u8 *BattleCom_GetMonTrackedRecord(u8 arg0, u8 arg1); // PORT: as defined in fragment79_3C50B0.c (was declared with one argument)
extern s32 BattleCom_HasMonTrackedFlag(u8, u8, s32);
void BattleCom_CalcMoveExecutionChance(u8 *plan, u8 side) {
    u8 *slot;
    u8 *own;
    u8 *other;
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
    if (*(u16 *)(own + 0x28) == 0) {
        slot[4] = 1;
        return;
    }
    if (*(u16 *)(other + 0x28) == 0) {
        return;
    }
    if (own[0x18] & 0x20) {
        return;
    }
    if (own[0x17] & 8) {
        return;
    }
    slot[4] = 0xFF;
    a1 = *(u16 *)(own + 0x26);
    if (a1 & 0x20) {
        if (move != 0xAC && move != 0xDD) {
            slot[4] = 0x19;
        }
    } else if (*(u16 *)(own + 0x26) & 7) {
        a1 = BattleCom_GetSimSideState(side)[1];
        a3 = BattleCom_GetMonTrackedRecord(side, a1)[0xD]; // PORT: retail passes a1 (lbu a1, 1(v0)); it was dropped
        if (BattleCom_HasMonTrackedFlag(side, a1, 0x20) != 0) {
            if (a3 < 2 && move != 0xD6 && move != 0xAD) {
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
            if (move != 0xD6 && move != 0xAD) {
                slot[4] = x;
            } else {
                slot[4] = 0xFF - x;
            }
        }
    }
    if (own[0x17] & 0x80) {
        slot[4] = slot[4] * 0.7;
    }
    if (own[0x15] & 0x80) {
        slot[4] = slot[4] * 0.7;
    }
    if (*(u16 *)(own + 0x26) & 0x40) {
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

extern void BattleCom_InitAccuracyContext(u8 *, u8, u8);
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
void BattlePlan_ApplyPursuitMultiplier(u8 *state, u8 side) {
    u8 *entry;
    if (*(u8 *)((uintptr_t)state + (u32)side + 6) == 228) {
        BattleCom_PlanMoveDamageAndHeal(state, side);
        entry = (u8 *)((uintptr_t)state + ((u32)side << 1));
        entry += 4;
        *(u16 *)(entry + 10) *= 2;
    }
}

void BattleCom_ApplySpikesSwitchDamage(void *plan, u8 side) {
    uintptr_t base; /* PORT: holds a pointer (was s32) */
    u8 *mon;
    s16 amount;

    mon = BattleCom_GetSimSideState(side);
    if ((mon[3] & 1) == 0) return;
    if (BattleCom_SimMonHasType(mon + 8, 2) != 0) return;
    base = (uintptr_t)plan + 4;
    amount = BattleCom_CalcClampedHpFraction(*(u16 *)(mon + 0x30), *(u16 *)(mon + 0x32), 3);
    ((u16 *)(uintptr_t)base)[(u32)side + 0x11] += amount;
}
