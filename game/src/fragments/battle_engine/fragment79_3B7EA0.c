#include "global.h"
#include "fragment79.h"
#include "6AA80.h" // PORT: unk_D_8009DF70_1C, the battle block sBattleContext points to
#include "rules/port_rules.h" // PORT: the battle rules (src/port/rules)
extern u8 Type_GetEffectiveness(u8, u8, u8, s32); // PORT: declaration kept from the port branch (merge)
extern u8 Item_GetEffect(u8); // PORT: declaration kept from the port branch (merge)
extern u8 Type_ApplyEffectiveness(s32 *, u8, u8, u8, s32); // PORT: declaration kept from the port branch (merge)
extern u8 Item_GetEffectParam(u8); // PORT: declaration kept from the port branch (merge)
extern s32 Item_BoostsType(u8, u8); // PORT: declaration kept from the port branch (merge)
extern s32 Pokemon_IsMoveLegal(s32, s32, s32); // PORT: declaration kept from the port branch (merge)

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8 BattleDamage_ComputeFlailReversalPower(u16, u16);
s32 BattleDamage_CalcHiddenPowerPower(u16);
s32 BattleDamage_CalcHiddenPowerType(u16);



// Not referenced by code or data (debug format strings); they open this file's .rodata.
const char D_8418B780[] = "maxHitWaza = %11s\n";
const char D_8418B794[] = "now %11s atk %d dmg %d aph %d dph %d\n";
const char D_8418B7BC[] = "candidate %11s atk %d dmg %d maph %d mdph %d val %d\n";
const char D_8418B7F4[] = "change to %11s %3d\n";
void BattleCom_ExecuteTurnPipeline(void) {
    BattleCom_RollTurnRandomByte();
    BattleCom_MarkValidCandidates();
    BattleCom_EvaluateAllCandidates();
    func_84156814();
    BattleCom_CommitBestCommand();
}

void BattleCom_DecideSideTurn(u8 arg0) {
    BattleCom_RefreshAllTrackedStats();
    BattleCom_InitSimStateForSide(arg0);
    BattleCom_ExecuteTurnPipeline();
}

void BattleCom_InitBattleState(void) {
    BattleCom_ClearSimStateAndStack();
    BattleCom_InitAllTrackedMemory();
    BattleCom_ClearCandidatePlans();
}

extern s32 BattleCom_HasMonTrackedFlag(u8, u8, u8);
extern s32 func_800630C0(u8);

s32 BattleCom_ShouldAvoidCounterMove(u8 arg0, u8 arg1) {
    s32 v1;
    s32 p;
    s32 q;
    s32 x;

    p = BattleCom_HasMonTrackedFlag(arg0, BattleCom_GetSimSideState(arg0)[1], 0x4);
    q = BattleCom_HasMonTrackedFlag(arg0, BattleCom_GetSimSideState(arg0)[1], 0x8);
    x = func_800630C0(arg1);

    if (p != 0 && q != 0) {
        if (BattleCom_GetTurnRandomByte() & 1) {
            v1 = x;
        } else {
            v1 = x == 0;
        }
    } else if (p != 0) {
        v1 = x && (BattleCom_GetTurnRandomByte() & 1);
    } else if (q != 0) {
        v1 = (x == 0) && (BattleCom_GetTurnRandomByte() & 1);
    } else {
        v1 = 0;
    }
    return v1;
}
extern void BattleCom_InitAccuracyContext(void *, u8, u8);
extern void BattleCom_InitDamageContext(Fragment79DamageContext *arg0, u8 arg1, u8 arg2);
extern s32 BattleRecord_HasMove(u8 *, u8);
void BattleCom_EvalThreatMoveCandidate(u8 *arg0) {
    u8 side;
    u8 other;
    u8 move;
    Fragment79DamageContext calc;
    Fragment79AccuracyContext info; // PORT: typed (was u8[0xC]; holds two pointers)
    u8 *rec;
    u8 *otherRec;
    s32 v;

    side = arg0[0];
    move = arg0[1];
    other = 1 - side;
    rec = BattleCom_GetSimActiveMon(side);
    otherRec = BattleCom_GetSimActiveMon(other);

    if (arg0[1] == 0) {
        return;
    }
    BattleCom_InitDamageContext(&calc, side, move);
    BattleCom_InitAccuracyContext(&info, side, move);
    switch (calc.effect) {
        case 0x07:
            return;
        case 0x26:
            if (!(otherRec[0x19] & 0x20)) {
                return;
            }
            break;
        case 0x5C:
            if (*(u16 *)(rec + 0x26) & 0x20) {
                return;
            }
            break;
        case 0x6C:
        case 0x7D:
            if ((*(u16 *)(rec + 0x26) & 7) && !BattleRecord_HasMove(rec, 0xD6)) {
                return;
            }
            break;
        default:
            if (*(u16 *)(rec + 0x26) & 0x20) {
                return;
            }
            if ((*(u16 *)(rec + 0x26) & 7) && !BattleRecord_HasMove(rec, 0xD6)) {
                return;
            }
            if (calc.power == 0) {
                return;
            }
            break;
    }
    if (BattleCom_ShouldAvoidCounterMove(other, arg0[1]) != 0) {
        return;
    }
    BattleCom_EstimateMoveDamage(&calc);
    BattleCom_EvaluateMoveAccuracy((u8 *)&info);
    switch (calc.effect) {
        case 0x27:
        case 0x4B:
        case 0x50:
        case 0x91:
            calc.damage = calc.damage * 0.4;
            break;
        case 0x97:
            if (BattleCom_GetSimBattleState()[0x198] != 2) {
                calc.damage = calc.damage * 0.4;
            }
            break;
        case 0x9B:
            calc.damage = calc.damage * 0.65;
            break;
    }
    if (*(u16 *)(arg0 + 4) < calc.damage) {
        arg0[2] = move;
        *(u16 *)(arg0 + 4) = calc.damage;
    }
    v = info.accuracy * calc.damage / 255;
    if (arg0 == 0) {} // FAKE
    if (*(u16 *)(arg0 + 6) < v) {
        arg0[3] = move;
        *(u16 *)(arg0 + 6) = v;
    }
}

void BattleCom_ScanLegalThreatMoves(u8 *arg0) {
    s32 i;
    u8 *value;

    value = BattleCom_GetSimActiveMon(arg0[0]);
    i = 1;
    do {
        arg0[1] = (u8)i;
        if (Pokemon_IsMoveLegal(value[0], i & 0xFF, value[0xC]) != 0) {
            BattleCom_EvalThreatMoveCandidate(arg0);
        }
        i += 1;
    } while (i != 0xFC);
}

void BattleCom_ScanActiveThreatMoves(u8 *arg0) {
    s32 i;

    for (i = 0; i != 4; i++) {
        arg0[1] = sBattleActiveMons[arg0[0]][i + 5];
        BattleCom_EvalThreatMoveCandidate(arg0);
    }
}

extern u8 *BattleCom_GetActiveTrackedMoves(s32);
void BattleCom_ScanKnownThreatMoves(u8 *arg0) {
    s32 i = 0;
    while (i != 4) {
        u8 *value = BattleCom_GetActiveTrackedMoves(arg0[0]);
        arg0[1] = *(value + i + 1);
        if (arg0[1] > 0 && arg0[1] < 0xFC) {
            BattleCom_EvalThreatMoveCandidate(arg0);
        }
        i += 1;
    }
}

u8 BattleCom_GetForcedLockedMove(u8 arg0) {
    u8 index;
    s32 result;
    u8 *entry;
    u8 *ptr;
    entry = BattleCom_GetSimBattleState() + arg0 * 0xCC;
    index = arg0;
    ptr = entry + 8;
    if (entry[0x21] & 0x10) {
        return ptr[0x25];
    }
    result = ptr[0x17];
    if (result & 1) {
        return 0x75;
    }
    if (ptr[0x18] & 0x20) {
        return 0;
    }
    if ((result & 0x12) || (ptr[0x15] & 0x20)) {
        return sBattleTeams[index][1];
    }
    return 0xFF;
}

/* mkdraft:BattleCom_PredictBestAttackMove begin */


s32 BattleCom_PredictBestAttackMove(u8 arg0) {
    u8 value;
    // Candidate-search record shared with BattleCom_EvalThreatMoveCandidate and the candidate
    // enumerators above: bytes[0] is the current species and bytes[1] the
    // candidate being tried; BattleCom_EvalThreatMoveCandidate records its selections in
    // bytes[2] and bytes[3], with comparison values in bytes[4] and
    // bytes[6] (u16).
    u8 record[8];

    value = BattleCom_GetForcedLockedMove(arg0);
    if (value != 0xFF) {
        return value;
    }

    _bzero(record, 8);
    record[0] = arg0;
    value = BattleCom_GetRecordedMatchupMove(
        arg0,
        BattleCom_GetSimSideState(arg0)[1],
        BattleCom_GetSimSideState((1 - (u32)arg0) & 0xFF)[1]
    );
    record[1] = value;
    if (value != 0) {
        BattleCom_EvalThreatMoveCandidate(record);
        BattleCom_ScanKnownThreatMoves(record);
        return record[3];
    }
    if (BattleCom_HasMonTrackedFlag(arg0, BattleCom_GetSimSideState(arg0)[1], 2) != 0) {
        BattleCom_ScanActiveThreatMoves(record);
        return record[3];
    }
    BattleCom_ScanLegalThreatMoves(record);
    return record[3];
}
/* mkdraft:BattleCom_PredictBestAttackMove end */

extern s32 *Move_GetName(u8); // PORT: returns a pointer (was declared u8)
extern s32 BattleCom_PassDebugNameStub(void *, s32);
extern void BattleCom_InitDamageContext(Fragment79DamageContext *arg0, u8 arg1, u8 arg2);
extern void BattleCom_CalcScaledRatioByte(u8 *, u16, u16);
extern void BattleCom_SimSwitchSideActiveMon(u8, u8);
extern u32 Math_NextLcg(void);
extern void BattleCom_PopSimSnapshot(void);
void BattleCom_EvalOpponentSwitchTarget(u8 arg0) {
    u8 m;
    u8 r3;
    u8 r2;
    u8 r1;
    u8 r0;
    u8 move;
    u16 hp;
    F84148D54_Rec *recs;
    u8 **pp;
    u8 **slotp;
    s32 best_idx;
    u8 *ent;
    s32 best_score;
    s32 i;
    s32 score;
    u8 *opp;
    u8 *own;
    u16 dmg;
    u8 other;
    Fragment79DamageContext sp70;
    u8 sp68[8];

    if (&move) {} // FAKE: keeps move in memory so m below is a real per-pass copy
    best_idx = -1;
    best_score = 0x80000000;
    other = 1 - arg0;
    recs = (F84148D54_Rec *)BattleCom_GetSimBattleState();
    opp = recs[other].b;
    own = recs[arg0].b;
    BattleState_PushSnapshot();
    _bzero(sp68, 8);
    sp68[0] = other;
    BattleCom_ScanLegalThreatMoves(sp68);
    move = sp68[3];
    BattleCom_PassDebugNameStub((u8 *)Move_GetName(sp68[3]), 0);
    BattleCom_InitDamageContext(&sp70, other, move);
    BattleCom_EstimateMoveDamage(&sp70);
    BattleCom_CalcScaledRatioByte(&r0, sp70.damage, *(u16 *)(sp70.defender + 0x2A));
    _bzero(sp68, 8);
    sp68[0] = arg0;
    BattleCom_ScanLegalThreatMoves(sp68);
    BattleCom_InitDamageContext(&sp70, arg0, sp68[3]);
    BattleCom_EstimateMoveDamage(&sp70);
    hp = sp70.damage;
    BattleCom_CalcScaledRatioByte(&r1, sp70.damage, *(u16 *)(sp70.defender + 0x2A));
    BattleCom_PassDebugNameStub(sBattleActivePartyMons[arg0] + 0x34, 0);
    if (arg0 * 4) {} // FAKE: orders the arg0 * 4 spill slot
    for (i = 0; i < sBattleTeams[arg0][8]; i++) {
        ent = sBattleTeams[arg0] + i * 0x58 + 0x18;
        if (*(u16 *)(ent + 0x26) != 0) {
            score = 0;
            if (i != own[1]) {
                m = move + (u8)i * 0; // FAKE: (u8)i * 0 computes the u8 index first
                BattleCom_SimSwitchSideActiveMon(arg0, i);
                BattleCom_InitDamageContext(&sp70, other, move);
                BattleCom_EstimateMoveDamage(&sp70);
                dmg = sp70.damage * 1.5;
                if (own[3] & 1) {
                    dmg += *(u16 *)(ent + 0x28) >> 3;
                }
                BattleCom_CalcScaledRatioByte(&r2, dmg, *(u16 *)(ent + 0x28));
                _bzero(sp68, 8);
                sp68[0] = arg0;
                BattleCom_ScanLegalThreatMoves(sp68);
                BattleCom_InitDamageContext(&sp70, arg0, sp68[3]);
                BattleCom_EstimateMoveDamage(&sp70);
                BattleCom_CalcScaledRatioByte(&r3, sp70.damage, *(u16 *)(sp70.defender + 0x2A));
                if (!(dmg < *(u16 *)(ent + 0x26))) {
                    score = -200;
                }
                if (m != 0 && r0 > 0 && dmg == 0) {
                    score += Math_NextLcg() % 41 + 40;
                }
                if (r3 >= 0xB3 && r1 < 0x80) {
                    score += Math_NextLcg() % 41;
                    score += 10;
                    if (*(u16 *)(opp + 0x42) < *(u16 *)(ent + 0x2E)) {
                        score += 20;
                    }
                }
                if (r2 >= 0xB3) {
                    score -= Math_NextLcg() % 41 + 10;
                }
                if (r2 < 0x80 && r0 >= 0xB3) {
                    score += Math_NextLcg() % 41 + 10;
                }
                if (*(u16 *)(sBattleActivePartyMons[other] + 0x26) < hp) {
                    score -= 0x50;
                }
                if (best_score < score || (score == best_score && (best_idx == -1 || (Math_NextLcg() & 1)))) {
                    best_idx = i;
                    best_score = score;
                }
                BattleCom_PassDebugNameStub(ent + 0x34, 0);
            }
        }
    }
    BattleCom_PopSimSnapshot();
    if (best_idx != -1) {
        if (best_score < 0) {
            best_score = 0;
        }
        if (best_score >= 0xDA) {
            best_score = 0xD9;
        }
        sComPredictedSwitchPair[0] = best_idx;
        sComPredictedSwitchPair[1] = best_score;
    }
}


/* mkdraft:BattleCom_PredictOpponentSwitch begin */
extern void BattleCom_EvalOpponentSwitchTarget(u8);
// The definition takes a u8 battler index (//@src/fragments/79/fragment79_3B9B80.c),
// but this prototype is s32 so that IDO passes the index through instead of
// masking it with andi at each call site.
extern s32 BattleCom_HasTrainerProfileFlag(s32, u32);
extern s32 BattleCom_PassDebugNameStub(void *, s32);


void BattleCom_PredictOpponentSwitch(u8 arg0) {
    // IDO assigns spill slots in declaration order: idx -> 0x20(sp),
    // add -> 0x28(sp), ptr -> 0x1c(sp). Declaring add after ptr moves it to
    // 0x24(sp) and no longer matches.
    s32 idx;
    s32 add;
    u8 **ptr;

    // (1 - arg0) selects the other battler's entry; sBattleTeams is a
    // two-element table (BattleCom_LoadBothTrainerProfiles walks both entries).
    idx = (1 - arg0) & 0xFF;
    add = 0;
    sComPredictedSwitchPair[0] = 0;
    sComPredictedSwitchPair[1] = 0;
    if (BattleCom_HasTrainerProfileFlag(idx, 4) == 0) {
        ptr = &sBattleTeams[arg0];
        if (!(sBattleActiveMons[idx][17] & 0x80) && ((*ptr)[9] >= 2)) {
            BattleCom_EvalOpponentSwitchTarget(arg0);
            if ((sBattleActiveMons[arg0][13] & 0x10) && (sBattleActiveMons[arg0][23] == 1)) {
                add = 80;
            }
            sComPredictedSwitchPair[1] = (sComPredictedSwitchPair[1] + add >= 0x100) ? 0xFF : sComPredictedSwitchPair[1] + add;
            BattleCom_PassDebugNameStub(sComPredictedSwitchPair[0] * 88 + *ptr + 76, 0);
        }
    }
}
/* mkdraft:BattleCom_PredictOpponentSwitch end */

u8 *BattleCom_GetPredictedSwitchPair(void) {
    return sComPredictedSwitchPair;
}

u8 BattleCom_GetPredictedSwitchSlot(void) {
    return sComPredictedSwitchPair[0];
}

u8 BattleCom_GetPredictedSwitchScore(void) { return sComPredictedSwitchScore; }

void BattleCom_RollTurnRandomByte(void) {
    sComTurnRandomByte = Math_NextLcg();
}

u8 BattleCom_GetTurnRandomByte(void) { return sComTurnRandomByte; }


// Loads the attack and defense stats for the damage formula: types below 20 use the
// Attack/Defense words at attacker + 0x36 and defender + 0x38, the others the Special
// words at + 0x3C and + 0x3E. Doubles defense when the matching flag in unk_1C[3] is set,
// and applies the held-item doublers checked by species/item byte pairs: Cubone (104) or
// Marowak (105) with Thick Club (118), Pikachu (25) with Light Ball (163), and Ditto (132)
// with Metal Powder (35), which raises defense by half.
void BattleCom_LoadDamageCalcStats(Fragment79DamageContext *arg0) {
    if (arg0->power != 0) {
        if (PortRule_MoveIsPhysical(arg0->type < 20, arg0->unk_01)) { // PORT: rule: physical or special
            arg0->attack = *(u16 *)(arg0->attacker + 0x36);
            arg0->defense = *(u16 *)(arg0->defender + 0x38);
            if (arg0->unk_1C[3] & 0x10) {
                arg0->defense <<= 1;
            }
            if (arg0->attacker[1] == 118 && (arg0->attacker[0] == 104 || arg0->attacker[0] == 105)) {
                arg0->attack <<= 1;
            }
        } else {
            arg0->attack = *(u16 *)(arg0->attacker + 0x3C);
            arg0->defense = *(u16 *)(arg0->defender + 0x3E);
            if (arg0->unk_1C[3] & 8) {
                arg0->defense <<= 1;
            }
            // PORT: rule: Rock types in a sandstorm
            arg0->defense = PortRule_SandGuards(arg0->defense, ((u8 *)sBattleContext)[0x9C4], arg0->defender[2], arg0->defender[3]);
            if (arg0->attacker[1] == 163 && arg0->attacker[0] == 25) {
                arg0->attack <<= 1;
            }
        }
        if (arg0->defender[1] == 35 && arg0->defender[0] == 132) {
            arg0->defense += arg0->defense >> 1;
        }
        arg0->level = arg0->attacker[0xC];
    }
}

/* mkdraft:MoveDamage_ComputeBase_fragment79 begin */

void MoveDamage_ComputeBase_fragment79(Fragment79DamageContext *arg0) {
    Fragment79DamageContext *ctx = arg0;
    if (ctx->power != 0) {
        if (ctx->effect == 7 && PortRule_ExplosionHalvesDefense()) { // PORT: rule: Explosion and Defense
            ctx->defense >>= 1;
        }
        if (ctx->defense == 0) {
            ctx->defense++;
        }
        ctx->damage = (((ctx->level * 2 / 5 + 2) * ctx->power * ctx->attack) / ctx->defense) / 50;
        if (Item_BoostsType(ctx->attacker[1], ctx->type)) {
            ctx->damage *= PortRule_ItemBoost(Item_GetEffectParam(ctx->attacker[1])) + 100; // PORT: rule: items that boost a type
            ctx->damage /= 100;
        }
        if (ctx->damage >= 999) {
            ctx->damage = 996;
        }
        ctx->damage += 2;
    }
}
/* mkdraft:MoveDamage_ComputeBase_fragment79 end */

extern void BattleDamage_ApplyWeatherModifier(s32 *, u8, u8);
extern u8 Type_ApplyEffectiveness(s32 *, u8, u8, u8, s32);
void BattleCom_ApplyStabWeatherAndType(Fragment79DamageContext *arg0) {
    Fragment79DamageContext *ctx = arg0;

    if (ctx->unk_01 == 0xA5) {
        return;
    }
    if (ctx->type == ctx->attacker[2] || ctx->type == ctx->attacker[3]) {
        ctx->damage += ctx->damage >> 1;
    }
    BattleDamage_ApplyWeatherModifier(&ctx->damage, ctx->unk_06, ctx->type);
    if (ctx->effect == 0x97 && ctx->unk_06 == 1) {
        ctx->damage >>= 1;
    }
    Type_ApplyEffectiveness(&ctx->damage, ctx->type, ctx->defender[2], ctx->defender[3], (ctx->defender[0x15] & 8) != 0);
}

extern u8 Type_GetEffectiveness(u8, u8, u8, s32);
void BattleCom_ApplyFixedMoveImmunity(Fragment79DamageContext *ctx) { // PORT: typed (was raw N64 offsets)
    if (ctx->unk_01 == 0xA5) {
        return;
    }
    if (Type_GetEffectiveness(ctx->type, ctx->defender[2], ctx->defender[3],
                       (ctx->defender[0x15] & 8) != 0) == 0) {
        ctx->damage = 0;
    }
}

void BattleCom_ResolveDynamicMovePower(Fragment79DamageContext *ctx) { // PORT: typed (was raw N64 offsets)

    switch (ctx->effect) {
        case 99:
            ctx->power = BattleDamage_ComputeFlailReversalPower(*(u16 *)(ctx->attacker + 0x28),
                                                          *(u16 *)(ctx->attacker + 0x2A));
            BattleCom_LoadDamageCalcStats(ctx);
            break;
        case 121:
            BattleCom_LoadDamageCalcStats(ctx);
            ctx->power = ctx->attacker[0x14] * 10 / 25;
            break;
        case 122:
            BattleCom_LoadDamageCalcStats(ctx);
            ctx->power = 52;
            break;
        case 123:
            BattleCom_LoadDamageCalcStats(ctx);
            ctx->power = (-ctx->attacker[0x14] * 10 + 2550) / 25;
            break;
        case 126:
            BattleCom_LoadDamageCalcStats(ctx);
            ctx->power = 64;
            break;
        case 135:
            ctx->type = BattleDamage_CalcHiddenPowerType(*(u16 *)(ctx->attacker + 0x40));
            ctx->power = BattleDamage_CalcHiddenPowerPower(*(u16 *)(ctx->attacker + 0x40));
            BattleCom_LoadDamageCalcStats(ctx);
            break;
        default:
            BattleCom_LoadDamageCalcStats(ctx);
            break;
    }
}



// Same code as fragment80's MoveDamage_ApplyEffect_fragment80; GS reads the level at
// 0xC and HP at 0x28 of the Pokemon records, and effect 41 deals the move's power only
// while bit 27 of the rules flags (sBattleContext->unk_9D4->unk_40) is set (0 damage otherwise).
//@src/fragments/80/fragment80_41A5F0.c
void BattleCom_ComputeEffectDamage(Fragment79DamageContext *arg0) {
    Fragment79DamageContext *ctx = arg0;
    switch (ctx->effect) {
    case 38:
        if (ctx->attacker[0xC] >= ctx->defender[0xC]) {
            ctx->damage = 65535;
        }
        return;
    case 40:
        ctx->damage = *(u16 *)(ctx->defender + 0x28) >> 1;
        if (!ctx->damage) {
            ctx->damage++;
        }
        return;
    case 41:
        if ((((unk_D_8009DF70_1C *)sBattleContext)->unk_9D4->unk_40 >> 27) & 1) { // PORT: typed battle block; MSB-first flag bit
            ctx->damage = ctx->power;
        } else {
            ctx->damage = 0;
        }
        return;
    case 87:
        ctx->damage = ctx->attacker[0xC];
        return;
    case 88:
        ctx->damage = ctx->attacker[0xC] * 0.75;
        return;
    default:
        MoveDamage_ComputeBase_fragment79(ctx);
        return;
    }
}
void BattleCom_ApplyDamageTypeModifiers(Fragment79DamageContext *ctx) { // PORT: typed (was raw N64 offsets)
    if (ctx->unk_00 & 1) {
        return;
    }
    if (ctx->effect == 0x26 || ctx->effect == 0x28 || ctx->effect == 0x29 || ctx->effect == 0x57 || ctx->effect == 0x58 || ctx->effect == 0x94) {
        BattleCom_ApplyFixedMoveImmunity(ctx);
    } else {
        BattleCom_ApplyStabWeatherAndType(ctx);
    }
}

/* mkdraft:BattleCom_ApplyPostDamageEffects begin */


void BattleCom_ApplyPostDamageEffects(Fragment79DamageContext *ctx) { // PORT: typed (was raw N64 offsets)
    s32 mask;

    if (ctx->unk_00 & 2) {
        return;
    }
    switch (ctx->effect) {
    case 92:
        if ((*(u16 *)(ctx->attacker + 0x26) & 7) == 0) {
            ctx->damage = 0;
        }
        break;
    case 101:
        if (ctx->damage >= *(u16 *)(ctx->defender + 0x28)) {
            ctx->damage = *(u16 *)(ctx->defender + 0x28) - 1;
        }
        break;
    case 117:
        mask = (*(u8 *)(ctx->attacker + 0x16) & 1) ? 1 : 0;
        ctx->damage <<= *(u8 *)(ctx->attacker + 0x1A) + mask;
        if (ctx->damage >= 0x10000) {
            ctx->damage = 0xFFFF;
        }
        break;
    case 119:
        if (*(u8 *)(ctx->attacker + 0x20) != 0) {
            ctx->damage <<= (*(u8 *)(ctx->attacker + 0x20) + 0x1F) & 31; // PORT: MIPS sllv masks the amount (shift by count - 1)
        }
        if (ctx->damage >= 0x10000) {
            ctx->damage = 0xFFFF;
        }
        break;
    case 126:
    case 147:
        if (*(u8 *)(ctx->defender + 0x17) & 0x20) {
            ctx->damage <<= 1;
            if (ctx->damage >= 0x10000) {
                ctx->damage = 0xFFFF;
            }
        }
        break;
    case 146:
    case 149:
        if (*(u8 *)(ctx->defender + 0x17) & 0x40) {
            ctx->damage <<= 1;
            if (ctx->damage >= 0x10000) {
                ctx->damage = 0xFFFF;
            }
        }
        break;
    case 150:
        if (*(s32 *)(ctx->defender + 0x48) != 0) {
            ctx->damage <<= 1;
            if (ctx->damage >= 0x10000) {
                ctx->damage = 0xFFFF;
            }
        }
        break;
    }
}
/* mkdraft:BattleCom_ApplyPostDamageEffects end */

void BattleCom_ApplyAverageDamageRoll(Fragment79DamageContext *ctx) { // PORT: typed (was raw N64 offsets)
    if (ctx->effect == 0x26 || ctx->effect == 0x28 || ctx->effect == 0x29 || ctx->effect == 0x57 || ctx->effect == 0x58) {
        return;
    }
    if (ctx->unk_01 == 2 || ctx->unk_01 == 0xD || ctx->unk_01 == 0x4B || ctx->unk_01 == 0x98 || ctx->unk_01 == 0xA3 || ctx->unk_01 == 0xB1 || ctx->unk_01 == 0xEE) {
        return;
    }
    ctx->damage = (s32)((f64)ctx->damage * D_8418B9A0);
}

void BattleCom_EstimateMoveDamage(Fragment79DamageContext *arg0) {
    BattleCom_ResolveDynamicMovePower(arg0);
    BattleCom_ComputeEffectDamage(arg0);
    BattleCom_ApplyDamageTypeModifiers(arg0);
    BattleCom_ApplyAverageDamageRoll(arg0);
    BattleCom_ApplyPostDamageEffects(arg0);
}

/* mkdraft:BattleCom_InitDamageContext begin */
extern s32 *BattleCom_GetTrainerProfile(u8);
extern s8 Move_GetEffect(u8);
extern s8 Move_GetPower(u8);
extern u8 Move_GetType(u8);


void BattleCom_InitDamageContext(Fragment79DamageContext *arg0, u8 arg1, u8 arg2) { // PORT: typed
    u8 *records;
    s32 *info;
    u8 *defender;
    u8 *attacker;
    s32 record_offset;
    s32 negated_offset;

    records = BattleCom_GetSimBattleState();
    info = BattleCom_GetTrainerProfile(arg1);
    _bzero(arg0, sizeof(*arg0));
    if (*info & 1) {
        arg0->unk_00 |= 1;
    }
    arg0->unk_01 = arg2;
    arg0->effect = Move_GetEffect(arg2);
    arg0->power = Move_GetPower(arg2);
    arg0->type = Move_GetType(arg2);
    arg0->unk_06 = *(u8 *)(records + 0x198);
    // One 0xCC-byte record per side: the attacker at arg1, the defender at
    // 1 - arg1, i.e. -(arg1 * 0xCC) + 0xCC from the base. The typed index gives
    // the attacker pointer a multiply chain separate from the negated one.
    attacker = ((u8 (*)[0xCC])records)[arg1];
    record_offset = arg1 * 0xCC;
    negated_offset = record_offset * -1;
    defender = &records[negated_offset];
    defender += 0xCC;
    arg0->unk_18 = attacker;
    arg0->unk_1C = defender;
    arg0->attacker = attacker + 8;
    arg0->defender = defender + 8;
}
/* mkdraft:BattleCom_InitDamageContext end */

u8 BattleCom_CheckAutoMissCondition(u8 *arg0) {
    if (arg0[1] == 8) {
        if ((*(u16 *)(((Fragment79AccuracyContext *)arg0)->defender + 0x26) & 7) == 0) {
            return 1;
        }
    }
    if ((((Fragment79AccuracyContext *)arg0)->defender)[0x18] & 0x10) {
        if (arg0[1] == 3) {
            return 1;
        }
        if (arg0[1] == 8) {
            return 1;
        }
    }
    return 0;
}

s32 BattleCom_CheckLockOnAutoHit(u8 *arg0) {
    u8 *value;
    value = ((Fragment79AccuracyContext *)arg0)->defender;
    if (value[0x19] & 0x20) {
        if (value[0x17] & 0x40) {
            if (arg0[0] == 0x59 || arg0[0] == 0x5A || arg0[0] == 0xDE) {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}
void func_84149EC8_padding(void) {}

u8 BattleCom_ApplyThunderWeatherAcc(u8 *arg0) {
    if (arg0[0] == 0x57) {
        if (arg0[3] == 1) {
            return 1;
        }
        if (arg0[3] == 2) {
            arg0[2] = 0x80;
        }
    }
    return 0;
}

// PORT: Battle_ApplyAccuracyEvasionStages is declared in fragment79.h
void BattleCom_ApplyAccuracyStages(u8 *arg0) {
    u8 *value = ((Fragment79AccuracyContext *)arg0)->defender;
    if (!(value[0x15] & 8)) {
        Battle_ApplyAccuracyEvasionStages(arg0 + 2, (((Fragment79AccuracyContext *)arg0)->attacker)[0x12], value[0x13]); // PORT: the definition takes 3 arguments
    }
}

/* mkdraft:BattleCom_ComputeEffectiveAccuracy begin */


void BattleCom_ComputeEffectiveAccuracy(u8 *arg0) {
    s32 temp_v0_2;
    s32 temp_v1;
    u8 temp_v1_2;
    void *temp_v0;

    if (BattleCom_CheckAutoMissCondition(arg0) != 0) {
        arg0[2] = 0;
        return;
    }
    if (BattleCom_CheckLockOnAutoHit(arg0) != 0) {
        arg0[2] = 0xFF;
        return;
    }
    if (BattleCom_ApplyThunderWeatherAcc(arg0) != 0) {
        arg0[2] = 0xFF;
        return;
    }
    temp_v0 = ((Fragment79AccuracyContext *)arg0)->attacker;
    if (*(u8 *)((u8 *)temp_v0 + 0x18) & 1) {
        arg0[2] = 0xFF;
        return;
    }
    temp_v1 = arg0[1];
    if (temp_v1 == 0x11) {
        arg0[2] = 0xFF;
        return;
    }
    if (temp_v1 == 0x5C) {
        if (!(*(u16 *)((u8 *)temp_v0 + 0x26) & 7)) {
            arg0[2] = 0;
            return;
        }
    }
    BattleCom_ApplyAccuracyStages(arg0);
    if (Item_GetEffect(*(((Fragment79AccuracyContext *)arg0)->defender + 1)) == 0x4D) {
        temp_v0_2 = Item_GetEffectParam(*(((Fragment79AccuracyContext *)arg0)->defender + 1));
        temp_v1_2 = arg0[2];
        if ((s32)temp_v1_2 >= temp_v0_2) {
            // FAKE: the mask folds to nothing but consumes the temp-register slot
            // that colors subu as t7; without it the differ scores 10 (t6).
            arg0[2] = (temp_v1_2 - temp_v0_2) & 0xFF;
        } else {
            arg0[2] = 0;
        }
    }
}
/* mkdraft:BattleCom_ComputeEffectiveAccuracy end */

extern u8 Move_GetType(u8);
extern s32 BattleCom_GetSimTypeEffectiveness(u8 *, u8);
void BattleCom_CalcOhkoMoveAccuracy(u8 *arg0) {
    s32 difference;
    s32 result;
    difference = (((Fragment79AccuracyContext *)arg0)->attacker)[0xC] - (((Fragment79AccuracyContext *)arg0)->defender)[0xC];
    result = BattleCom_GetSimTypeEffectiveness(((Fragment79AccuracyContext *)arg0)->defender, Move_GetType(arg0[0]));
    if (result != 0 && difference >= 0) {
        arg0[2] += difference * 2;
    } else {
        arg0[2] = 0;
    }
}

void BattleCom_EvaluateMoveAccuracy(u8 *arg0) {
    if (arg0[1] == 0x26) {
        BattleCom_CalcOhkoMoveAccuracy(arg0);
    }
    BattleCom_ComputeEffectiveAccuracy(arg0);
}

/* mkdraft:BattleCom_InitAccuracyContext begin */
extern s8 Move_GetEffect(u8);
extern s8 Move_GetAccuracy(u8);

void BattleCom_InitAccuracyContext(void *arg0, unsigned char arg1, u8 arg2)
{
  u8 *sp24;
  int new_var2;
  unsigned char new_var;
  sp24 = BattleCom_GetSimBattleState();
  _bzero(arg0, sizeof(Fragment79AccuracyContext)); // PORT: host size
  *((u8 *) (((u8 *) arg0) + 0)) = arg2;
  new_var = arg1;
  *((s8 *) (((u8 *) arg0) + 1)) = Move_GetEffect(arg2);
  *((s8 *) (((u8 *) arg0) + 2)) = Move_GetAccuracy(arg2);
  *((u8 *) (((u8 *) arg0) + 3)) = sp24[0x198];
  new_var2 = new_var * 0xCC;
  ((Fragment79AccuracyContext *)arg0)->attacker = (&sp24[new_var2]) + 8;
  ((Fragment79AccuracyContext *)arg0)->defender = (&sp24[((s32) arg1) * (-((0, 0xCC)))]) + ((0, 0xD4));
}
/* mkdraft:BattleCom_InitAccuracyContext end */

u8 BattleCom_GetOffenseScoreWeight(void) { return sComOffenseScoreWeight; }

u8 BattleCom_GetDefenseScoreWeight(void) {
    return sComDefenseScoreWeight;
}

u16 BattleCom_GetSwitchBaseWeight(void) { return sComSwitchBaseWeight; }

u8 BattleCom_GetMajorStatusWeight(void) {
    return sComMajorStatusWeight;
}

u8 BattleCom_GetStatStageWeight(u8 arg0) {
    return sComStatStageWeights[arg0];
}

u8 BattleCom_GetFlinchScoreWeight(void) {
    return sComFlinchScoreWeight;
}

u8 func_8414A294(void) {
    return sComUnusedScoreWeight;
}

u8 BattleCom_GetVolatileStatusWeight(void) {
    return sComVolatileStatusWeight;
}

u8 BattleCom_GetUtilityEffectWeight(void) {
    return sComUtilityEffectWeight;
}

u8 BattleCom_GetWeatherScoreWeight(void) {
    return sComWeatherScoreWeight;
}

u8 BattleCom_GetMoveComboWeight(void) {
    return sComMoveComboWeight;
}

u8 BattleCom_GetDelayedMoveWeight(void) {
    return sComDelayedMoveWeight;
}

u8 BattleCom_GetRecoveryBonusWeight(void) {
    return sComRecoveryBonusWeight;
}
