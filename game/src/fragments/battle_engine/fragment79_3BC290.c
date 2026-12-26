#include "global.h"
#include "fragment79.h"
#include "638E0.h"



#include "moves.h"

void BattleCom_PlanStandardDamage(u8 *arg0, u8 arg1, u8 arg2) {
    Fragment79DamageContext rec; // PORT: typed (was u8[0x20])
    u8 pad[8];

    BattleCom_InitDamageContext(&rec, arg1, arg2);
    BattleCom_EstimateMoveDamage(&rec);
    if (*(u16 *)(rec.defender + 0x42) > 0) {
        *(u16 *)((u8 *)arg0 + arg1 * 2 + 0x1A) = rec.damage;
    } else {
        *(u16 *)((u8 *)arg0 + arg1 * 2 + 0xE) = rec.damage;
    }
}

void BattleEffects_PlanCalculatedRecovery(void *state, u8 side, u8 move) {
    s32 half;
    s32 missing;
    Fragment79DamageContext calculation;
    u8 *selected;

    BattleCom_InitDamageContext(&calculation, side, move);
    BattleCom_EstimateMoveDamage(&calculation);
    half = calculation.damage >> 1;
    if (*(u16 *)(calculation.defender + 0x42) == 0) {
        missing = *(u16 *)(calculation.attacker + 0x2A) - *(u16 *)(calculation.attacker + 0x28);
        selected = ((u8 *)state + side * 2 + 4);
        *(u16 *)(selected + 0xA) = calculation.damage;
        if (half < missing) {
            *(u16 *)(selected + 0x12) = half;
        } else {
            *(u16 *)(selected + 0x12) = missing;
        }
    }
}


void BattleCom_PlanBoomSelfKo(void *arg0, u8 arg1, u8 arg2) {
    unk_func_8414CB10 info; //!bug: never filled in before info.mon is read
    Fragment79DamageContext rec; // PORT: the user, below
    u8 *mon;
    u8 *selected;

    BattleCom_InitDamageContext(&rec, arg1, arg2);
    info.mon = rec.attacker; // PORT: the N64 read what the damage estimate before this call had left on the stack
    if (sBattleTeams[arg1][9] == 1) {
        *(u16 *)((u8 *)arg0 + arg1 * 2 + 0xE) = 0;
    }
    mon = info.mon;
    selected = ((u8 *)arg0 + arg1 * 2 + 4);
    *(u16 *)(selected + 0x1A) = *(u16 *)(mon + 0x28);
    *(u16 *)(selected + 0x1E) = *(u16 *)(mon + 0x28);
}




void BattleCom_PlanMultiHitDamage(u8 *arg0, u8 arg1, u8 arg2) {
    s32 hp;
    s32 step;
    s32 amount;
    s32 i;
    Fragment79DamageContext calculation;
    Fragment79EffectView *view;

    BattleCom_InitDamageContext(&calculation, arg1, arg2);
    BattleCom_EstimateMoveDamage(&calculation);
    if (*(u8 *)((u8 *)&calculation + 2) == 0xFF) {} // FAKE: empty compare; without it uopt copies the switch's selector load ($5 -> $2) and the function scores 20, with it 0

    amount = calculation.damage;
    hp = *(u16 *)(calculation.defender + 0x42);
    view = (Fragment79EffectView *)((u8 *)arg0 + 4);
    switch (*(u8 *)((u8 *)&calculation + 2)) {
    case 0x1D:
        step = 3;
        *(u8 *)view |= 1;
        break;
    case 0x2C:
    case 0x4D:
        step = 2;
        break;
    }
    for (i = 0; i < step; i++) {
        if (hp > 0) {
            view->amount_16[arg1] += hp;
            hp -= amount;
        } else {
            view->amount_0A[arg1] += amount;
        }
    }
}

void BattleCom_PlanTripleKickDamage(void *state, u8 side, u8 move) {
    s32 hp;
    s32 amount;
    s32 i;
    s32 count;
    Fragment79DamageContext calculation;

    BattleCom_InitDamageContext(&calculation, side, move);
    BattleCom_EstimateMoveDamage(&calculation);
    amount = calculation.damage;
    hp = *(u16 *)(calculation.defender + 0x42);
    count = 2;
    for (i = 0; i < count; i++) {
        if (hp > 0) {
            hp -= amount * (i + 1);
            *(u16 *)(((u8 *)state + side * 2 + 4) + 0x16) += amount * (i + 1);
        } else {
            *(u16 *)(((u8 *)state + side * 2 + 4) + 0xA) += amount * (i + 1);
        }
    }
}

void BattleCom_PlanFractionRecovery(u8 *arg0, u8 arg1, u8 arg2) {
    u8 *value;
    value = BattleCom_GetSimActiveMon(arg1);
    *(u16 *)(arg0 + arg1 * 2 + 0x16) =
        BattleCom_CalcClampedHealAmount(((unk_D_84195200 *)value)->unk_28, ((unk_D_84195200 *)value)->unk_2A, arg2);
}

void BattleEffects_PlanSharedHP(void *state, u8 side) {
    s32 own_hp;
    s32 other_hp;
    const u8 *opponent;
    const u8 *mon;
    Fragment79EffectView *view;
    s32 average;
    s32 target;
    s32 own_delta;
    s32 other_delta;

    mon = BattleCom_GetSimActiveMon(side);
    opponent = BattleCom_GetSimActiveMon((u8)(1 - side));
    view = (Fragment79EffectView *)((u8 *)state + 4);
    own_hp = ((unk_D_84195200 *)mon)->unk_28;
    other_hp = ((unk_D_84195200 *)opponent)->unk_28;
    average = (own_hp + other_hp) >> 1;
    if (average < ((unk_D_84195200 *)mon)->unk_2A) {
        target = average;
    } else {
        target = ((unk_D_84195200 *)mon)->unk_2A;
    }
    own_delta = target - own_hp;
    if (average < ((unk_D_84195200 *)opponent)->unk_2A) {
        target = average;
    } else {
        target = ((unk_D_84195200 *)opponent)->unk_2A;
    }
    other_delta = target - other_hp;
    if (own_delta > 0) {
        view->amount_12[side] = own_delta;
    } else {
        view->amount_1A[side] = -own_delta;
    }
    if (other_delta > 0) {
        view->amount_0E[side] = other_delta;
    } else {
        view->amount_0A[side] = -other_delta;
    }
}

void BattleCom_PlanCrashRecoilDamage(u8 *arg0, u8 arg1, u8 arg2) {
    Fragment79DamageContext rec; // PORT: typed (was u8[0x20])
    u8 *value;

    BattleCom_InitDamageContext(&rec, arg1, arg2);
    BattleCom_EstimateMoveDamage(&rec);
    value = (u8 *)arg0 + arg1 * 2 + 4;
    if (*(u16 *)(rec.defender + 0x42) > 0) {
        *(u16 *)(value + 0x16) = rec.damage;
    } else {
        *(u16 *)(value + 0xA) = rec.damage;
    }
    *(u16 *)(value + 0x1E) = rec.damage >> 3;
}

void BattleCom_PlanRecoilMoveDamage(u8 *arg0, u8 arg1, u8 arg2) {
    Fragment79DamageContext rec; // PORT: typed (was u8[0x20])
    u8 *value;

    BattleCom_InitDamageContext(&rec, arg1, arg2);
    BattleCom_EstimateMoveDamage(&rec);
    value = (u8 *)arg0 + arg1 * 2 + 4;
    if (*(u16 *)(rec.defender + 0x42) > 0) {
        *(u16 *)(value + 0x16) = rec.damage;
    } else {
        *(u16 *)(value + 0xA) = rec.damage;
    }
    *(u16 *)(value + 0x1A) = rec.damage >> 2;
}


extern void BattleCom_LoadSimSwitchInMon(void *, u8, u8);


void BattleCom_PlanBeatUpDamage(void *state, u8 side, u8 move) {
    s32 hp;
    struct { Fragment79DamageContext ctx; s32 unk_20; s32 hp; } calc; // PORT: typed; N64 used 0x24 of the 0x28-byte frame slot as hp
    s32 amount;
    u8 inner[0x4C]; // mon record filled by BattleCom_LoadSimSwitchInMon (it writes 0x4C bytes: the last is a word at +0x48); calc+0x10 is pointed at it
    s32 i;

    calc.hp = 0; // PORT: retail reads this stack word before ever writing it
    BattleCom_InitDamageContext(&calc.ctx, side, move);
    if (*(u16 *)(calc.ctx.attacker + 0x26) == 0) {
        BattleCom_EstimateMoveDamage(&calc.ctx);
        hp = calc.hp;
        amount = calc.ctx.damage;
        if (hp > 0) {
            *(u16 *)(((u8 *)state + side * 2 + 4) + 0x16) += hp;
            hp -= amount;
            calc.hp = hp;
        } else {
            *(u16 *)(((u8 *)state + side * 2 + 4) + 0xA) += amount;
        }
    }
    hp = calc.hp;
    for (i = calc.ctx.unk_18[0]; i >= 0; i--) {
        if (i != calc.ctx.unk_18[1]
            && *(u8 *)((u8 *)sBattleTeams[side] + i * 0x58 + 0x3C) == 0) {
            BattleCom_LoadSimSwitchInMon(inner, side, i);
            calc.ctx.attacker = inner;
            BattleCom_EstimateMoveDamage(&calc.ctx);
            amount = calc.ctx.damage;
            if (hp > 0) {
                *(u16 *)(((u8 *)state + side * 2 + 4) + 0x16) += hp;
                hp -= amount;
            } else {
                *(u16 *)(((u8 *)state + side * 2 + 4) + 0xA) += amount;
            }
        }
    }
}

/* mkdraft:BattleCom_PlanMoveDamageAndHeal begin */


void BattleCom_PlanMoveDamageAndHeal(void *state, u8 side) {
    u8 move;
    u8 weather;
    s32 pad; // FAKE: unreferenced; grows the frame from 0x20 to 0x28 and places the byte copy of move at 0x27 instead of 0x1E; diff score 154 without it.

    move = *((u8 *)state + side + 6);
    if (move != 0) {
        switch (Move_GetEffect(move)) {
            case 0:
            case 2:
            case 4:
            case 5:
            case 6:
            case 17:
            case 26:
            case 27:
            case 31:
            case 34:
            case 36:
            case 38:
            case 39:
            case 40:
            case 41:
            case 42:
            case 68:
            case 69:
            case 70:
            case 71:
            case 72:
            case 73:
            case 74:
            case 75:
            case 76:
            case 80:
            case 81:
            case 87:
            case 88:
            case 92:
            case 99:
            case 101:
            case 103:
            case 105:
            case 108:
            case 117:
            case 119:
            case 121:
            case 122:
            case 123:
            case 125:
            case 126:
            case 128:
            case 129:
            case 135:
            case 138:
            case 139:
            case 140:
            case 145:
            case 146:
            case 147:
            case 149:
            case 150:
            case 151:
            case 152:
            case 155:
                BattleCom_PlanStandardDamage((u8 *)state, side, move);
                break;
            case 3:
            case 8:
                BattleEffects_PlanCalculatedRecovery(state, side, move);
                break;
            case 7:
                BattleCom_PlanStandardDamage((u8 *)state, side, move);
                BattleCom_PlanBoomSelfKo(state, side, move);
                break;
            case 29:
            case 44:
            case 77:
                BattleCom_PlanMultiHitDamage((u8 *)state, side, move);
                break;
            case 104:
                BattleCom_PlanTripleKickDamage((u8 *)state, side, move);
                break;
            case 32:
                if (move == 156) {
                    BattleCom_PlanFractionRecovery((u8 *)state, side, 0);
                } else {
                    BattleCom_PlanFractionRecovery((u8 *)state, side, 1);
                }
                break;
            case 132:
            case 133:
            case 134:
                // Byte 408 of the BattleCom_GetSimBattleState() base; the BattlePlan_AddRainDanceBonus and
                // BattlePlan_AddSunnyDayBonus planners read it as 1 (rain) and 2 (sun).
                //@src/fragments/79/fragment79_3BF4C0.c
                weather = ((u8 *)BattleCom_GetSimBattleState())[408];
                if (weather != 1) {
                    if (weather == 2) {
                        BattleCom_PlanFractionRecovery((u8 *)state, side, 0);
                    } else {
                        BattleCom_PlanFractionRecovery((u8 *)state, side, 1);
                    }
                } else {
                    BattleCom_PlanFractionRecovery((u8 *)state, side, 2);
                }
                break;
            case 91:
                BattleEffects_PlanSharedHP(state, side);
                break;
            case 45:
                BattleCom_PlanCrashRecoilDamage((u8 *)state, side, move);
                break;
            case 48:
                BattleCom_PlanRecoilMoveDamage((u8 *)state, side, move);
                break;
            case 154:
                BattleCom_PlanBeatUpDamage((u8 *)state, side, move);
                break;
        }
    }
}
/* mkdraft:BattleCom_PlanMoveDamageAndHeal end */

void BattleEffects_PlanResidualDamage(void *state, u8 side) {
    const u8 *opponent;
    const u8 *mon;
    s32 status;
    Fragment79EffectView *view;

    mon = BattleCom_GetSimActiveMon(side);
    opponent = BattleCom_GetSimActiveMon((u8)(1 - side));
    view = (Fragment79EffectView *)((u8 *)state + 4);
    status = ((unk_D_84195200 *)mon)->unk_26;
    if (status & 8) {
        if (mon[0x19] & 1) {
            view->amount_22[side] += (((unk_D_84195200 *)mon)->unk_2A >> 4) * (mon[0x1C] + 1);
        } else {
            view->amount_22[side] += ((unk_D_84195200 *)mon)->unk_2A >> 3;
        }
    } else if (status & 0x10) {
        view->amount_22[side] += ((unk_D_84195200 *)mon)->unk_2A >> 3;
    }
    if (mon[0x18] & 0x80) {
        view->amount_22[side] += ((unk_D_84195200 *)mon)->unk_2A >> 3;
    }
    if (opponent[0x18] & 0x80) {
        view->amount_26[side] += ((unk_D_84195200 *)opponent)->unk_2A >> 3;
    }
    if (mon[0x15] & 1) {
        view->amount_22[side] += ((unk_D_84195200 *)mon)->unk_2A >> 2;
    }
    if (mon[0x15] & 2) {
        view->amount_22[side] += ((unk_D_84195200 *)mon)->unk_2A >> 2;
    }
    if ((mon[0x15] & 0x10) && mon[0x1F] == 1) {
        view->amount_22[side] = ((unk_D_84195200 *)mon)->unk_28;
    }
}

extern u8 Move_GetEffect(u8 arg0);
void BattleCom_ToggleChargeTurnFlags(u8 *arg0, u8 arg1) {
    u8 *value;
    u8 move;

    value = BattleCom_GetSimActiveMon(arg1);
    move = *((u8 *)arg0 + arg1 + 6);
    switch (Move_GetEffect(move)) {
        case 0x27:
        case 0x4B:
        case 0x97:
            if (value[0x17] & 0x10) {
                value[0x17] &= ~0x10;
            } else {
                value[0x17] |= 0x10;
            }
            break;
        case 0x9B:
            if (value[0x17] & 0x10) {
                value[0x17] &= ~0x70;
            } else {
                value[0x17] |= 0x10;
                switch (move) {
                    case 0x13:
                        value[0x17] |= 0x40;
                        break;
                    case 0x5B:
                        value[0x17] |= 0x20;
                        break;
                }
            }
            break;
    }
}

void BattleCom_ApplyResidualDamageToHp(u8 *arg0, u8 arg1) {
    u8 *value;
    s32 diff;

    value = BattleCom_GetSimActiveMon(arg1);
    diff = *(u16 *)(value + 0x28) - *(u16 *)((u8 *)arg0 + arg1 * 2 + 0x26);
    if (diff < 0) {
        *(u16 *)(value + 0x28) = 0;
    } else if (diff > *(u16 *)(value + 0x2A)) {
        *(u16 *)(value + 0x28) = *(u16 *)(value + 0x2A);
    } else {
        *(u16 *)(value + 0x28) = diff;
    }
}

s32 BattleCom_HasMonTrackedFlag(u8 arg0, u8 arg1, u8 arg2);
u8 *BattleCom_GetSimSideState(u8 arg0);
u8 Move_GetEffect(u8 arg0);
s32 BattleCom_HasMonTrackedFlag(u8 arg0, u8 arg1, u8 arg2);
u8 *BattleCom_GetSimSideState(u8 arg0);
u8 Move_GetEffect(u8 arg0);
// Same layout as fragment79_3B9B80.c's Frag79Eval (entry + 4); [2] arrays are
// indexed by side.


s32 BattleCom_IsChargingIntoDestinyBond(u8 arg0, u8 arg1) {
    s32 sp1C;
    u8 temp_v0;

    sp1C = 0;
    if (BattleCom_HasMonTrackedFlag(arg0, *(u8 *)((u8 *)(BattleCom_GetSimSideState(arg0)) + (1)), 0x10U) != 0) {
        temp_v0 = Move_GetEffect(arg1);
        switch (temp_v0) { /* irregular */
        case 0x27:
        case 0x4B:
        case 0x91:
            sp1C = 1;
            break;
        case 0x97:
            if (BattleCom_GetSimWeather() != 2) {
                sp1C = 1;
            }
            break;
        }
    }
    return sp1C;
}

void BattleCom_ApplyTurnOrderKoEffects(Frag79Entry *arg0, u8 arg1) {
    u8 other;
    u8 value;
    u8 *mon;
    u8 *opponent;
    Frag79Eval *view;

    other = 1 - arg1;
    mon = BattleCom_GetSimActiveMon(arg1);
    opponent = BattleCom_GetSimActiveMon(other);
    view = &arg0->eval;
    if (view->unk0A[arg1] >= ((unk_D_84195200 *)opponent)->unk_28) {
        if (view->unk01 == arg1) {
            if (arg1 != BattleCom_GetDecidingSide()) {
                value = (255 - (view->unk04[arg1] * view->unk06[arg1]) / 255) * view->unk04[other] / 255;
                if (view->unk04[other] != 0 && value == 0)
                    value++;
                view->unk04[other] = value;
            }
            if ((opponent[25] & 0x40) || BattleCom_IsChargingIntoDestinyBond(other, view->moves[arg1])) {
                view->unk1A[arg1] = ((unk_D_84195200 *)mon)->unk_28;
            }
        } else if (BattleCom_HasMonTrackedFlag(other, BattleCom_GetSimSideState(other)[1], 16)) {
            view->unk1A[arg1] = ((unk_D_84195200 *)mon)->unk_28;
        }
    }
}
extern void BattleCom_CalcMoveExecutionChance(void *, u8);
// PORT: BattlePlan_UpdateMoveAccuracy is declared in fragment79.h
extern void BattleCom_PlanMoveDamageAndHeal(void *, u8);
extern void BattleCom_ScoreMoveSecondaryEffect(void *, u8);
void BattleEffects_CopyOpposingMove(void *state) {
    u8 side;
    u8 other;
    const u8 *mon;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    mon = BattleCom_GetSimActiveMon(other);
    view = (Fragment79EffectView *)((u8 *)state + 4);

    if (view->selected_side == side) {
        view->moves[side] = mon[0x24];
    } else {
        view->moves[side] = view->moves[other];
    }
    BattleCom_CalcMoveExecutionChance(state, side);
    BattlePlan_UpdateMoveAccuracy(state, side);
    BattleCom_PlanMoveDamageAndHeal(state, side);
    BattleCom_ScoreMoveSecondaryEffect(state, side);
}

void BattleCom_PenalizeTwoTurnCharge(void *state) {
    u8 side;
    u8 other;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    view = (Fragment79EffectView *)((u8 *)state + 4);
    switch (Move_GetEffect(*((u8 *)state + other + 6))) {
    case 0x1A:
    case 0x27:
    case 0x4B:
    case 0x50:
    case 0x91:
        return;
    }
    if (view->moves[side] == SOLARBEAM && BattleCom_GetSimWeather() == 2) {
        return;
    }
    view->amount_0A[other] *= 2;
}

void BattleCom_PenalizeHyperBeamRecharge(void *state) {
    u8 side;
    u8 other;
    const u8 *mon;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    view = (Fragment79EffectView *)((u8 *)state + 4);
    mon = BattleCom_GetSimActiveMon(side);
    BattleCom_GetSimActiveMon(other);
    do { // FAKE
        Move_GetEffect(*((u8 *)state + other + 6));
    } while (0);
    view->amount_1A[side] += view->amount_0A[other];
    if (((unk_D_84195200 *)mon)->unk_28 < view->amount_1A[side]) {
        view->amount_1A[side] = ((unk_D_84195200 *)mon)->unk_28;
    }
}

extern s32 func_800630C0(u8);
void BattleEffects_AddMoveTypeResponse(Fragment79EffectView *view, u8 side) {
    u8 other;
    const u8 *selected;

    selected = (const u8 *)view + side;
    if (selected[2] == 0x44 && func_800630C0(view->moves[(u8)(1 - side)]) != 0) {
        other = 1 - side;
        if (BattleCom_SimMonHasType(BattleCom_GetSimActiveMon(other), 0x8) == 0) {
            view->amount_1A[other] = view->amount_0A[other] * 2 + view->amount_1A[other];
            if (side == BattleCom_GetDecidingSide()) {
                view->unk_00 |= 2;
            }
        }
    } else if (selected[2] == 0xF3 && func_800630C0(view->moves[(u8)(1 - side)]) == 0) {
        other = 1 - side;
        if (BattleCom_SimMonHasType(BattleCom_GetSimActiveMon(other), 0x1B) == 0) {
            view->amount_1A[other] = view->amount_0A[other] * 2 + view->amount_1A[other];
            if (side == BattleCom_GetDecidingSide()) {
                view->unk_00 |= 2;
            }
        }
    }
}





void BattleCom_EvalCounterMirrorCoat(u8 *arg0, u8 arg1) {
    u8 other;
    u8 *mon;
    u8 *opponent;
    Fragment79EffectView *view;

    other = (1 - arg1) & 0xFF;
    mon = BattleCom_GetSimActiveMon(arg1);
    opponent = BattleCom_GetSimActiveMon(other);
    view = (Fragment79EffectView *) (arg0 + 4);

    if ((*((u16 *) (mon + 0x28))) >= (*((u16 *) ((arg0 + (other * 2)) + 0xE)))) {
        switch (Move_GetEffect(view->moves[other])) {
            case 0x27:
            case 0x4B:
            case 0x91:
            case 0x97:
                if ((arg1 != BattleCom_GetDecidingSide()) || (opponent[0x17] & 0x10)) {
                    BattleEffects_AddMoveTypeResponse(view, arg1);
                }
                break;
            case 0x50:
                if (!(opponent[0x18] & 0x20)) {
                    BattleEffects_AddMoveTypeResponse(view, arg1);
                }
                break;
            case 0x59:
            case 0x90:
                break;
            default:
                BattleEffects_AddMoveTypeResponse(view, arg1);
                break;
        }
    }
}



void BattleCom_AdjustFlyDigTurnDamage(void *state) {
    u8 side;
    u8 other;
    s32 result;
    const u8 *mon;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    BattleCom_GetSimActiveMon(side);
    mon = BattleCom_GetSimActiveMon(other);
    view = (Fragment79EffectView *)((u8 *)state + 4);

    if (view->selected_side == side) {
        result = Move_GetEffect(view->moves[other]);
        switch (result) {
        case 0x92:
        case 0x95:
        case 0x98:
            if (view->moves[side] == DIG) {
                view->amount_0A[other] = 0;
            } else {
                view->amount_0A[other] *= 2;
            }
            break;
        case 0x7E:
        case 0x93:
            if (view->moves[side] == FLY) {
                view->amount_0A[other] = (u32)((f64)view->amount_0A[other] * 0.5);
            } else {
                view->amount_0A[other] *= 3;
            }
            break;
        case 0x26:
            if (view->moves[other] != FISSURE || view->moves[side] == DIG) {
                view->amount_0A[other] = 0;
            }
            break;
        case 0x9B:
            if (mon[0x17] & 0x10) {
                view->amount_0A[other] = (u32)((f64)view->amount_0A[other] * 0.5);
            }
            break;
        }
    } else {
        result = Move_GetEffect(view->moves[other]);
        switch (result) {
        case 0x92:
        case 0x95:
        case 0x98:
            if (view->moves[side] != DIG) {
                view->amount_0A[other] *= 2;
            }
            break;
        case 0x7E:
        case 0x93:
            if (view->moves[side] != FLY) {
                view->amount_0A[other] *= 3;
            }
            break;
        case 0x9B:
            if (!(mon[0x17] & 0x10)) {
                view->amount_0A[other] = (u32)((f64)view->amount_0A[other] * 0.5);
            }
            break;
        }
    }
}

void BattleEffects_SetOpposingAmountFromHP(void *state) {
    u8 side;
    u8 other;
    const u8 *mon;
    const u8 *opponent;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    mon = BattleCom_GetSimActiveMon(side);
    opponent = BattleCom_GetSimActiveMon(other);
    view = (Fragment79EffectView *)((u8 *)state + 4);

    if (view->selected_side == side) {
        if (((unk_D_84195200 *)mon)->unk_28 < view->amount_0A[other]) {
            view->amount_1A[other] = ((unk_D_84195200 *)opponent)->unk_28;
        }
    }
}

extern s32 BattleCom_HasMonTrackedFlag(u8, u8, u8);
extern s32 func_800630C0(u8);


void BattleCom_PredictCounterRetaliation(u8 *arg0, u8 arg1, s32 arg2) {
    u8 other_index;
    u32 record_index;
    u8 *base;
    u8 *opponent;

    other_index = 1 - arg1;
    record_index = arg1;
    BattleCom_GetSimActiveMon(record_index);
    opponent = BattleCom_GetSimActiveMon(other_index);
    base = arg0 + 4;
    if ((u32)other_index == arg0[5]) {
        // FAKE: this (u8 *)round trip puts the pointer in the first ADDU source
        // slot; with plain arg0 + record_index * 2 the function scores 10.
        if (*(u16 *)(opponent + 0x28) < *(u16 *)((u8 *)arg0 + record_index * 2 + 0xE)) {
            return;
        }
    }
    if (opponent[0x19] & 0x10) {
        return;
    }
    // FAKE: the (u8 *)round trips on base below put the pointer in the first
    // ADDU source slot; as plain base[...] accesses the function scores 165.
    if (func_800630C0(*(u8 *)((u8 *)base + record_index + 2))) {
        if (BattleCom_GetTurnRandomByte() < 0x80 || arg2 != 0 || (arg0[1] & 2)) {
            if (BattleCom_HasMonTrackedFlag(other_index, BattleCom_GetSimSideState(other_index)[1], 4)) {
                if (*(u8 *)((u8 *)base + other_index + 6) *
                        *(u16 *)((u8 *)base + other_index * 2 + 0xA) <
                    *(u8 *)((u8 *)base + record_index + 6) *
                        *(u16 *)((u8 *)base + record_index * 2 + 0xA)) {
                    base[1] = record_index;
                    *(u8 *)((u8 *)base + other_index + 2) = 0x44;
                    *(u8 *)((u8 *)base + other_index + 8) = 0;
                }
            }
        } else if (*(u8 *)((u8 *)base + other_index + 2) == 0x44) {
            base[1] = record_index;
            *(u8 *)((u8 *)base + other_index + 2) = 0xF3;
            *(u8 *)((u8 *)base + other_index + 8) = 0;
        }
    } else {
        if (BattleCom_GetTurnRandomByte() >= 0x80 || arg2 != 0 || (arg0[1] & 2)) {
            if (BattleCom_HasMonTrackedFlag(other_index, BattleCom_GetSimSideState(other_index)[1], 8)) {
                if (*(u8 *)((u8 *)base + other_index + 6) *
                        *(u16 *)((u8 *)base + other_index * 2 + 0xA) <
                    *(u8 *)((u8 *)base + record_index + 6) *
                        *(u16 *)((u8 *)base + record_index * 2 + 0xA)) {
                    base[1] = record_index;
                    *(u8 *)((u8 *)base + other_index + 2) = 0xF3;
                    *(u8 *)((u8 *)base + other_index + 8) = 0;
                }
            }
        } else if (*(u8 *)((u8 *)base + other_index + 2) == 0xF3) {
            base[1] = record_index;
            *(u8 *)((u8 *)base + other_index + 2) = 0x44;
            *(u8 *)((u8 *)base + other_index + 8) = 0;
        }
    }
}

void BattleEffects_ClearInsufficientAmount(void *state) {
    u8 side;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    view = (Fragment79EffectView *)((u8 *)state + 4);

    if (view->selected_side == side) {
        if (view->amount_0A[(u8)(1 - side)] < view->amount_1A[side]) {
            view->amount_0A[side] = 0;
        }
    } else {
        if (view->amount_0A[(u8)(1 - side)] * 2 < view->amount_1A[side]) {
            view->amount_0A[side] = 0;
        }
    }
}

void BattleEffects_DoubleConditionalScale(void *state) {
    u8 side;
    u8 other;
    const u8 *mon;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    mon = BattleCom_GetSimActiveMon(side);
    BattleCom_GetSimActiveMon(other);
    view = (Fragment79EffectView *)((u8 *)state + 4);

    if (view->selected_side == side) {
        if (view->amount_12[side] + ((unk_D_84195200 *)mon)->unk_28 < ((unk_D_84195200 *)mon)->unk_2A &&
            view->amount_0A[other] < view->amount_12[side]) {
            view->scale_34[side] *= 2;
        }
    }
}

extern u8 BattleCom_GetDecidingSide();
extern s32 BattleCom_SimMonHasMoveEffect(u8 *, u8);
void BattleCom_TripleRolloutValue(u8 *arg0)
{
  struct LocalState
  {
    u8 pad[0xA];
    u16 amount[2];
  };
  u8 current;
  u8 other;
  u8 *value;
  u8 *opponent;
  struct LocalState *state;
  current = BattleCom_GetDecidingSide();
  other = 1 - current;
  value = BattleCom_GetSimActiveMon(current);
  opponent = BattleCom_GetSimActiveMon(other);
  state = (struct LocalState *) (arg0 + 4);
  if (current == (*(arg0 + 5)))
  {
    if (state->amount[other] < (*((u16 *) (value + 0x28))))
    {
      if (BattleCom_SimMonHasMoveEffect(opponent, 0x6F) == 0)
      {
        state->amount[current] *= 3;
      }
    }
  }
  else
    if ((state->amount[other] * 2) < (*((u16 *) (value + 0x28))))
  {
    if (BattleCom_SimMonHasMoveEffect(opponent, 0x6F) == 0)
    {
      state->amount[current] *= 3;
    }
  }
}

void BattleCom_ZeroAccAgainstProtect(u8 *arg0) {
    u8 side;
    u8 other;
    u8 pad[4];
    u8 *rec;
    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    BattleCom_GetSimActiveMon(side);
    rec = BattleCom_GetSimActiveMon(other);
    if (BattleCom_SimMonHasMoveEffect(rec, 0x6F) != 0 || BattleCom_SimMonHasMoveEffect(rec, 0x74) != 0)
        *(u8 *)((u8 *)arg0 + side + 0xA) = 0;
}

void BattleEffects_DoubleScaleForIncomingAmount(void *state) {
    u8 side;
    u8 other;
    const u8 *mon;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    mon = BattleCom_GetSimActiveMon(side);
    BattleCom_GetSimActiveMon(other);
    view = (Fragment79EffectView *)((u8 *)state + 4);

    if (((unk_D_84195200 *)mon)->unk_28 < view->amount_0A[other] ||
        (view->selected_side == other && ((unk_D_84195200 *)mon)->unk_28 < view->amount_0A[other] * 2)) {
        view->scale_34[side] *= 2;
    }
}

/* mkdraft:BattleCom_ApplyComTurnInteractions begin */
extern u8 BattleCom_GetDecidingSide(void);
extern u8 *BattleCom_GetSimActiveMon(u8);
extern u8 Move_GetEffect(u8);
extern void BattleCom_EvalCounterMirrorCoat(u8 *arg0, u8 arg1);


void BattleCom_ApplyComTurnInteractions(u8 *arg0) {
    u8 side;
    u8 other;
    s32 move;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    BattleCom_GetSimActiveMon(side);
    BattleCom_GetSimActiveMon(other);
    move = Move_GetEffect(*((u8 *)arg0 + side + 6));
    switch (move) {
    case 0x9:
        BattleEffects_CopyOpposingMove((void *)arg0);
        return;
    case 0x27:
    case 0x4B:
    case 0x91:
    case 0x97:
        BattleCom_PenalizeTwoTurnCharge((void *)arg0);
        BattleCom_ZeroAccAgainstProtect(arg0);
        BattleCom_PredictCounterRetaliation(arg0, side, 1);
        return;
    case 0x50:
        BattleCom_PenalizeHyperBeamRecharge((void *)arg0);
        BattleCom_PredictCounterRetaliation(arg0, side, 0);
        return;
    case 0x59:
    case 0x90:
        BattleCom_EvalCounterMirrorCoat(arg0, side);
        return;
    case 0x20:
    case 0x84:
    case 0x85:
    case 0x86:
        BattleEffects_DoubleConditionalScale((void *)arg0);
        return;
    case 0x7:
        BattleEffects_ClearInsufficientAmount((void *)arg0);
        return;
    case 0x9B:
        BattleCom_AdjustFlyDigTurnDamage(arg0);
        BattleCom_ZeroAccAgainstProtect(arg0);
        BattleCom_PredictCounterRetaliation(arg0, side, 1);
        return;
    case 0x62:
        BattleEffects_SetOpposingAmountFromHP((void *)arg0);
        return;
    case 0x75:
        BattleCom_TripleRolloutValue(arg0);
        BattleCom_PredictCounterRetaliation(arg0, side, 1);
        return;
    case 0x7F:
        BattleEffects_DoubleScaleForIncomingAmount((void *)arg0);
        return;
    default:
        BattleCom_PredictCounterRetaliation(arg0, side, 0);
        return;
    }
}
/* mkdraft:BattleCom_ApplyComTurnInteractions end */

/* mkdraft:BattleCom_ApplyOppFlyDigImmunity begin */

// Clears amount_0A of the active side when the guard bit selected by its move is set in the
// opposing side record, and clears amount_0A of the inactive side unless the guard bit is set.
// move is the byte at +2 of view + side, with view at arg0 + 4; bits 0x40, 0x20 and 0x10 of
// byte 0x17 in the record gate move groups 0x59/0x5A/0xDE, 0x10/0x12/0x57/0xEF and all
// other moves respectively. Byte arg0 + 5 is the active side; when side differs from it,
// Move_GetEffect runs the move and the guard bit 0x10 is tested against the other side.


void BattleCom_ApplyOppFlyDigImmunity(u8 *arg0) {
    u8 side;
    u8 other;
    u8 *entry;
    u8 *mon;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    BattleCom_GetSimActiveMon(side);
    mon = BattleCom_GetSimActiveMon(other);
    // FAKE: the mask is a no-op; without it IDO rematerialises view from the stack slot after
    // the branch instead of keeping arg0 in a3 (diff score 552).
    view = (Fragment79EffectView *)(arg0 + 4);
    entry = (u8 *)view + side;

    if (side == *((u8 *)arg0 + 5)) {
        switch (entry[2]) {
        case 0x59:
        case 0x5A:
        case 0xDE:
            if (*(u8 *)(mon + 0x17) & 0x40) {
                view->amount_0A[side] = 0;
            }
            break;
        case 0x10:
        case 0x12:
        case 0x57:
        case 0xEF:
            if (*(u8 *)(mon + 0x17) & 0x20) {
                view->amount_0A[side] = 0;
            }
            break;
        default:
            if (*(u8 *)(mon + 0x17) & 0x10) {
                view->amount_0A[side] = 0;
            }
            break;
        }
    } else {
        Move_GetEffect(entry[2]);
        if (!(*(u8 *)(mon + 0x17) & 0x10)) {
            view->amount_0A[other] = 0;
        }
    }
}
/* mkdraft:BattleCom_ApplyOppFlyDigImmunity end */

void BattleEffects_ApplyOpposingByteWeight(u8 *state) { // PORT: a pointer (was s32)
    u8 side;
    u8 other;
    s32 divisor;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    divisor = 255;
    *((u8 *)state + side + 0xA) =
        *((u8 *)state + side + 0xA) *
        (divisor - *((u8 *)state + other + 0xC)) / divisor;
}

extern void BattleCom_EvalCounterMirrorCoat(u8 *arg0, u8 arg1);
extern void BattleCom_ApplyOppFlyDigImmunity(u8 *arg0);
extern void BattleEffects_ApplyOpposingByteWeight(u8 *state);
void BattleCom_ApplyOppTurnInteractions(u8 *arg0) {
    u8 current;
    u8 other;

    current = BattleCom_GetDecidingSide();
    other = 1 - current;
    BattleCom_GetSimActiveMon(current);
    BattleCom_GetSimActiveMon(other);
    switch (Move_GetEffect(*((u8 *)arg0 + other + 6))) {
    case 0x6F:
        BattleEffects_ApplyOpposingByteWeight(arg0);
        break;
    case 0x59:
    case 0x90:
        BattleCom_EvalCounterMirrorCoat(arg0, other);
        break;
    case 0x30:
        *(u16 *)((u8 *)arg0 + other * 2 + 0x1E) = 0;
        break;
    case 0x9B:
        BattleCom_ApplyOppFlyDigImmunity(arg0);
        break;
    }
}

void BattleEffects_HalveAmountsForStatus(void *state) {
    u8 side;
    u8 other;
    const u8 *opponent;
    Fragment79EffectView *view;

    side = BattleCom_GetDecidingSide();
    other = 1 - side;
    BattleCom_GetSimActiveMon(side);
    opponent = BattleCom_GetSimActiveMon(other);
    view = (Fragment79EffectView *)((u8 *)state + 4);
    if (((unk_D_84195200 *)opponent)->unk_26 & 0x27) {
        view->amount_0A[side] >>= 1;
        view->amount_16[side] >>= 1;
    }
}

extern void BattleCom_ApplyTurnOrderKoEffects(Frag79Entry *, u8);
extern void BattleCom_ApplyComTurnInteractions(u8 *arg0);
extern void BattleCom_ApplyOppTurnInteractions(u8 *arg0);
u8 BattleCom_GetDecidingSide();
void BattleCom_ResolveStayTurnEffects(u8 *arg0) {
    u8 sp1F;
    u8 sp1E;
    u8 temp_v0;

    temp_v0 = BattleCom_GetDecidingSide();
    sp1F = temp_v0;
    sp1E = 1 - temp_v0;
    BattleCom_ApplyComTurnInteractions(arg0);
    BattleCom_ApplyOppTurnInteractions(arg0);
    BattleCom_ApplyTurnOrderKoEffects(arg0, sp1F);
    BattleCom_ApplyTurnOrderKoEffects(arg0, sp1E);
}

void BattleCom_ResolveSwitchTurnEffects(u8 *arg0) {
    u8 sp27;
    u8 sp26;
    u8 temp_v0;

    temp_v0 = BattleCom_GetDecidingSide();
    sp27 = temp_v0;
    sp26 = 1 - temp_v0;
    BattleCom_ApplyComTurnInteractions(arg0);
    BattleCom_ApplyOppTurnInteractions(arg0);
    BattleEffects_HalveAmountsForStatus(arg0);
    BattleCom_ApplyTurnOrderKoEffects(arg0, sp27);
    BattleCom_ApplyTurnOrderKoEffects(arg0, sp26);
}
