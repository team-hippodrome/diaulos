#include "global.h"
#include "fragment79.h"
#include "638E0.h"
#include "36300.h"
#include "4420.h"
extern void _bzero(void *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void BattleCom_AdjustCandidateByEffect(u8*);



extern u8 BattleCom_GetDecidingSide(void);
// PORT: Dma_ReadRomChunks is declared by the port (merge)
extern u8 D_15833A0[];

// Copies the 0x44-byte record arg1 (1-based) of D_15833A0 into this side's
// block at +0x49C, after clearing it.  arg1 == 0xFF leaves the block alone,
// arg1 == 0 only clears it.
void BattleCom_LoadTrainerProfile(u8 arg0, volatile u8 arg1) {
    u8 *buf;
    u8 *end;

    {
        u8 scratch[0x4C];
        u8 idx = arg1;

        // FAKE: the block changes uopt's regions, so idx is spilled to the
        // same stack slot as buf (0x1C), as in the target.
        if (1) {
            buf = (u8 *)((uintptr_t)scratch & ~(uintptr_t)7); // PORT: no truncation
            if (idx != 0xFF) {
                _bzero(sBattleTeams[arg0] + 0x49C, 0x44);
                if (idx != 0) {
                    Dma_ReadRomChunks(buf, (end = D_15833A0 + arg1 * 0x44) - 0x44, end, 0);
                    _bcopy(buf, sBattleTeams[arg0] + 0x49C, 0x44);
                }
            }
        }
    }
}

u8 *BattleCom_GetTrainerProfile(u8 arg0) {
    return sBattleTeams[arg0] + 0x49C;
}

s32 BattleCom_HasTrainerProfileFlag(u8 arg0, u32 arg1) {
    return (*(u32 *)(sBattleTeams[arg0] + 0x49C) & arg1) != 0;
}

void BattleCom_LoadBothTrainerProfiles(void) {
    s32 i;
    u8 **p;
    p = sBattleTeams;
    i = 0;
    do {
        BattleCom_LoadTrainerProfile(i, (*p)[0x49A]);
        i++;
        p++;
    } while (i != 2);
}

void BattleCom_ResetStayPlanRecord(u8 *arg0, u8 arg1, u8 arg2) {
    s32 i;
    u8 *var_s0;
    u8 *temp_s2;

    *(s32 *)(arg0 + 0x10) = 0;
    *(s32 *)(arg0 + 0x14) = 0;
    *(s32 *)(arg0 + 0x18) = 0;
    *(s32 *)(arg0 + 0x0C) = 0;
    *(s32 *)(arg0 + 0x1C) = 0;
    *(s32 *)(arg0 + 0x20) = 0;
    *(s32 *)(arg0 + 0x24) = 0x80000000;
    var_s0 = arg0 + 0x28;
    i = 0;
    do {
        temp_s2 = var_s0;
        _bzero(var_s0, 0x40);
        i += 0x40;
        var_s0 += 0x40;
        temp_s2[arg1 + 6] = arg2;
    } while (i != 0x80);
}

void BattleCom_ResetSwitchPlanRecord(u8 *arg0, u8 arg1, u8 arg2, u8 arg3) {
    s32 i;
    u8 *var_s0;
    u8 *temp_s2;

    *(s32 *)(arg0 + 0x10) = 0;
    *(s32 *)(arg0 + 0x14) = 0;
    *(s32 *)(arg0 + 0x18) = 0;
    *(s32 *)(arg0 + 0x0C) = 0;
    *(s32 *)(arg0 + 0x1C) = 0;
    *(s32 *)(arg0 + 0x20) = 0;
    *(s32 *)(arg0 + 0x24) = 0x80000000;
    var_s0 = arg0 + 0x28;
    i = 0;
    do {
        temp_s2 = var_s0;
        _bzero(var_s0, 0x40);
        i += 0x40;
        var_s0 += 0x40;
        temp_s2[arg1 + 2] = arg2;
        temp_s2[arg1 + 6] = arg3;
    } while (i != 0x80);
}

extern u8 Move_GetEffect(u8);
extern u8 *BattleCom_GetTrainerProfile(u8);
#define rec ((A59CRec *)recp)
void BattleCom_AggregatePlanBranches(u8 *recp, u8 side) {
    u8 *fp;
    s32 i;
    A59CEnt *ent;
    A59CSub *sub;
    u8 other;
    s32 v;
    s32 v0, v1;
    s32 r0, r1, r2, r3;
    f32 f;
    s32 sum160;
    s32 sum15C;
    s32 adj;
    u16 hp[2];
    u16 hq[2];
    u16 hr[2];
    u16 hs[2];
    u8 a144[4];
    u8 a140[4];
    u8 a13C[4];
    u8 a138[4];
    u8 a134[4];
    s32 flag;
    s32 pad;
    f32 A[2];
    f32 B[2];
    s32 pad2[3];

    fp = BattleCom_GetTrainerProfile(side);
    rec->w10 = 0;
    rec->w14 = 0;
    rec->u2 = 0;
    rec->u4 = 0;
    sum160 = 0;
    sum15C = 0;
    flag = 0;
    adj = (fp[5] - 0x80) * 0.6;
    other = 1 - side;
    for (i = 0; i < rec->count; i++) {
        ent = &rec->ent[i];
        sub = &ent->sub;
        hp[side] = ((A59CMon *)sBattleTeams[side])[ent->idx[side]].hp;
        hp[other] = ((A59CMon *)sBattleTeams[other])[ent->idx[other]].hp;
        hq[side] = ((A59CMon *)sBattleTeams[side])[ent->idx[side]].hq;
        hq[other] = ((A59CMon *)sBattleTeams[other])[ent->idx[other]].hq;
        hr[side] = ((unk_D_84195208 *)sBattleActiveMons[side])->unk_46;
        hr[other] = ((unk_D_84195208 *)sBattleActiveMons[other])->unk_46;

        hs[side] = ((hp[other] < rec->ent[i].sub.hA[side]) ? hp[other] : sub->hA[side]) + ((hr[other] < sub->h16[side]) ? hr[other] : sub->h16[side]);
        hs[other] = ((hp[side] < sub->hA[other]) ? hp[side] : sub->hA[other]) + ((hr[side] < sub->h16[other]) ? hr[side] : sub->h16[other]);

        BattleCom_CalcScaledRatioByte(&a144[side], hs[side], hp[other]);
        BattleCom_CalcScaledRatioByte(&a144[other], hs[other], hq[side]);
        BattleCom_CalcScaledRatioByte(&a140[side], sub->h12[side], hq[side]);
        BattleCom_CalcScaledRatioByte(&a140[other], sub->h12[other], hq[other]);
        BattleCom_CalcScaledRatioByte(&a13C[side], sub->h1A[side], hp[side]);
        BattleCom_CalcScaledRatioByte(&a13C[other], sub->h1A[other], hp[other]);
        BattleCom_CalcScaledRatioByte(&a138[side], sub->h1E[side], hp[side]);
        BattleCom_CalcScaledRatioByte(&a138[other], sub->h1E[other], hp[other]);
        BattleCom_CalcScaledRatioByte(&a134[side], sub->h22[side], hp[side]);
        BattleCom_CalcScaledRatioByte(&a134[other], sub->h22[other], hp[other]);

        if (sub->c6[side] + adj > 255) {
            sub->c6[side] = 255;
        }
        if (sub->c6[side] + adj < 0) {
            sub->c6[side] = 0;
        }
        if (sub->c6[other] - adj > 255) {
            sub->c6[other] = 255;
        }
        if (sub->c6[other] - adj < 0) {
            sub->c6[other] = 0;
        }

        f = ent->b0 / 255.0f;
        A[0] = sub->c4[0] / 255.0f;
        A[1] = sub->c4[1] / 255.0f;
        B[0] = sub->c6[0] / 255.0f;
        B[1] = sub->c6[1] / 255.0f;

        if (sub->hA[0] >= hp[1]) {
            rec->u2 = A[0] * sub->c6[0] * f;
        }
        if (sub->hA[1] >= hp[0]) {
            rec->u4 = A[1] * sub->c6[1] * f;
        }
        if (Move_GetEffect(sub->b2[0]) == 7) {
            rec->u4 = 0xFF;
        }
        if (Move_GetEffect(sub->b2[1]) == 7) {
            rec->u2 = 0xFF;
        }

        if (!(ent->flags & 4) && sub->c4[side] > 0) {
            if (sub->hA[side] > 0) {
                flag = 1;
            }
            if (sub->h16[side] > 0) {
                flag = 1;
            }
            if (sub->flags & 2) {
                flag = 1;
            }
        }

        v0 = ((sub->hA[side] + sub->h16[side]) * A[side]) * sub->c6[side];
        v1 = ((sub->hA[other] + sub->h16[other]) * A[other]) * sub->c6[other];
        sum160 += v0 * f;
        sum15C += v1 * f;

        v0 = a144[side] * B[side];
        v1 = (a13C[side] - a140[side]) * B[side];
        v1 += a138[side] * (1.0 - B[side]);
        r0 = A[side] * v0;
        r1 = v1 * A[side] + a134[side];
        r2 = v0;
        r3 = v1;
        v1 = a144[other] * B[other];
        v0 = (a13C[other] - a140[other]) * B[other];
        v0 += a138[other] * (1.0 - B[other]);
        r0 += v0 * A[other];
        r1 += v1 * A[other];
        r2 += v0 * A[other];
        r3 += v1 * A[other];

        r0 *= BattleCom_GetOffenseScoreWeight();
        r1 *= BattleCom_GetDefenseScoreWeight();
        r2 *= BattleCom_GetOffenseScoreWeight();
        r3 *= BattleCom_GetDefenseScoreWeight();
        if (ent->flags & 1) {
            r1 <<= 2;
        }
        if (BattleCom_GetSimActiveMon(other)[0x19] & 0x40) {
            r0 >>= 2;
        }
        if ((rec->flags & 2) && !(rec->flags & 4)) {
            r0 = r0 * ((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 / ((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_28;
            r2 = r2 * ((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 / ((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_28;
        }
        sub->w2C[side] = r0;
        sub->w2C[other] = r1;
        rec->w10 += r0 * f * fp[8] + sub->hA[side] + sub->h16[side];
        rec->w10 -= r1 * f * fp[9];
        rec->w1C += r2 * f * fp[8] + sub->hA[side] + sub->h16[side];
        rec->w1C -= r3 * f * fp[9];

        v1 = sub->w34[side] * f;
        if (rec->flags & 2) {
            v1 = fp[7] * v1 / 0x9F6;
        }
        v0 = v1;
        v1 = (v1 * A[side]) * B[side];
        v0 = B[side] * v0;
        rec->w14 += v1 * fp[10];
        rec->w20 += v0 * fp[10];
    }
    rec->u6 = sum160 / 255;
    rec->u8_ = sum15C / 255;
    if (flag == 0) {
        rec->flags |= 0x10;
    }
}
#undef rec

/* mkdraft:BattleCom_SimulateAllCandidates begin */
extern u8 BattleCom_GetDecidingSide(void);
extern void BattleCom_PredictOpponentSwitch(u8);
extern void BattleCom_ResetStayPlanRecord(u8 *, u8, u8);
extern void BattleCom_ResetSwitchPlanRecord(u8 *, u8, u8, u8);
extern void BattleCom_AggregatePlanBranches(u8 *, u8);
extern s32 BattleCom_HasTrainerProfileFlag(u8, u32);

// 0x58-byte record stride: the target indexes the same base with a
// /4 quotient (record) and a %4 remainder (byte within the record).


void BattleCom_SimulateAllCandidates(void)
{
  s32 temp_v0;
  s32 var_s2;
  u8 *var_s0;
  u8 *temp_t0;
  u8 **slot;
  temp_v0 = BattleCom_GetDecidingSide();
  if (BattleCom_HasTrainerProfileFlag((u8) temp_v0, 4) == 0)
  {
    BattleCom_PredictOpponentSwitch(1 - temp_v0);
  }
  // The side's record pointer is re-read on every pass; the calls below can replace it.
  slot = &sBattleTeams[temp_v0];
  // Comma init/incr keeps both walkers in one for-clause; this is what lets the
  // loop-invariant &sBattleTeams / &sBattleActiveMons bases materialize before the
  // var_s0 / var_s2 initializations in the target's prologue.
  for (var_s0 = sComCandidatePlans, var_s2 = 0; var_s2 != 0x18; var_s2++, var_s0 += 0xA8)
  {
    if ((*var_s0) & 1)
    {
      temp_t0 = *slot;
      if ((var_s2 / 4) == temp_t0[0xA])
      {
        if (((&sBattleActiveMons[temp_v0][var_s2 % 4])[9] & 0x3F) > 0)
        {
          BattleCom_ResetStayPlanRecord(var_s0, temp_v0, (&sBattleActiveMons[temp_v0][var_s2 % 4])[5]);
        }
        else
        {
          BattleCom_ResetStayPlanRecord(var_s0, temp_v0, 0xA5);
        }
        BattleCom_SimulateStayCandidate(var_s0);
        BattleCom_AggregatePlanBranches(var_s0, temp_v0);
      }
      else
      {
        BattleCom_ResetSwitchPlanRecord(var_s0, temp_v0, var_s2 / 4, ((TeamRecord *) temp_t0)[var_s2 / 4].unk00[(var_s2 % 4) + 0x1A]);
        if ((BattleCom_HasTrainerProfileFlag(temp_v0, 2) == 0) || (BattleCom_HasCandidateFlag(var_s2, 4) != 0))
        {
          BattleCom_SimulateSwitchCandidate(var_s0);
          BattleCom_AggregatePlanBranches(var_s0, temp_v0);
        }
      }
    }
  }
}
/* mkdraft:BattleCom_SimulateAllCandidates end */

// sComCandidatePlans holds 24 0xA8-byte records; BattleCom_ClearCandidatePlans clears all 0xFC0 bytes.
void BattleCom_ApplyAllEffectAdjustments(void) {
    s32 var_s1;
    s32 i;
    u8 *entry;

    var_s1 = BattleCom_GetDecidingSide();
    for (i = 0; i < 24; i++) {
        entry = &sComCandidatePlans[i * 0xA8];
        if (entry[0] & 1) {
            if (!(entry[0] & 2) || BattleCom_HasTrainerProfileFlag(var_s1, 2) == 0) {
                BattleCom_AdjustCandidateByEffect(entry);
            }
        }
    }
}

extern u16 BattleCom_GetSwitchBaseWeight(void);
s32 BattleCom_CalcStatusStayBias(u8 side) {
    s32 result;

    result = 0;
    if (sBattleActivePartyMons[side][0x24] & 0x20) {
        result = BattleCom_GetSwitchBaseWeight() * 255;
    } else if (sBattleActivePartyMons[side][0x24] & 7) {
        result = BattleCom_GetSwitchBaseWeight() * 128;
    } else if (sBattleActivePartyMons[side][0x24] & 8) {
        if (sBattleActiveMons[side][0x11] & 1) {
            result = -(sBattleActiveMons[side][0x14] * BattleCom_GetSwitchBaseWeight() * 32);
        }
    }
    return result;
}

extern u16 BattleCom_GetSwitchBaseWeight(void);
s32 BattleCom_CalcPerishSongStayBias(u8 side) {
    u8 other;
    s32 result = 0;

    if (sBattleActiveMons[side][0xD] & 0x10) {
        if ((sBattleActiveMons[side][0x11] & 0x80) && (sBattleActiveMons[other = 1 - side][0xD] & 0x10)) {
            if (sBattleActiveMons[side][0x17] == 1) {
                result = -(BattleCom_GetSwitchBaseWeight() << 9);
            } else {
                result = BattleCom_GetSwitchBaseWeight() << 9;
            }
        } else {
            result = -((4 - sBattleActiveMons[side][0x17]) * (BattleCom_GetSwitchBaseWeight() << 7));
        }
    }
    return result;
}

/* mkdraft:BattleCom_CalcEvasionStayBonus begin */
extern u16 BattleCom_GetSwitchBaseWeight(void);

s32 BattleCom_CalcEvasionStayBonus(u8 arg0) {
    u32 factor;
    s32 ret;

    ret = 0;
    if (sBattleActiveMons[arg0][0x24] >= 8) {
        factor = BattleCom_GetSwitchBaseWeight();
        ret = ((sBattleActiveMons[arg0][0x24] << 6) - 0x1C0) * factor;
    }
    return ret;
}
/* mkdraft:BattleCom_CalcEvasionStayBonus end */

void BattleCom_ScoreSwitchAndStayBiases(void) {
    s32 side;
    u8 *party;
    u8 *e;
    s32 i;
    s32 val;
    u8 dmg;
    u8 best;
    u8 inv;
    u8 hp;
    s32 lo;
    u8 *mon;
    s32 a;
    u8 b;

    side = BattleCom_GetDecidingSide();
    best = 0xFF;
    inv = 0xFF - BattleCom_GetTrainerProfile(side)[6];
    party = sBattleTeams[side];
    lo = party[0xA] * 4;
    for (i = lo; i < lo + 4; i++) {
        e = &sComCandidatePlans[i * 0xA8];
        if (e[0] & 1) {
            BattleCom_CalcScaledRatioByte(&dmg, *(u16 *)(e + 8), ((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_28);
            if (dmg < best) {
                best = dmg;
            }
            *(s32 *)(e + 0xC) += (inv * *(u16 *)(e + side * 2 + 2) * (s32)BattleCom_GetSwitchBaseWeight()) / 0xFF;
        }
    }
    party = sBattleTeams[side];
    hp = (((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_26 * 0xFF) / ((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_28;
    for (i = 0; i < party[8] * 4; i++) {
        e = &sComCandidatePlans[i * 0xA8];
        if ((i & 3) == 0) {
            val = 0x80000000;
        }
        if (e[0] & 1) {
            if (val == 0x80000000) {
                val = (i / 4) * 0x58;
                if (e[0] & 2) {
                    mon = party + val; mon += 0x18;
                    party = sBattleTeams[side];
                    BattleCom_CalcScaledRatioByte(&dmg, *(u16 *)(e + 8), *(u16 *)(mon + 0x28));
                    do {
                        b = (*(u16 *)(mon + 0x26) * 0xFF) / *(u16 *)(mon + 0x28);
                        val = BattleCom_GetSwitchBaseWeight();
                    } while (0);
                    val = (best - dmg - inv - 0x7F) * val;

                    val = ((0xFF - hp) / 128) * val * ((0xFF - b) / 64);
                    party = sBattleTeams[side];
                } else {
                    val = BattleCom_CalcStatusStayBias(side);
                    val += BattleCom_CalcPerishSongStayBias(side);
                    val += BattleCom_CalcEvasionStayBonus(side);
                    party = sBattleTeams[side];
                }

            }
            *(s32 *)(e + 0xC) += val;
        }
    }
}

void BattleCom_FinalizeCandidateScores(void) {
    s32 i;
    u8 *entry;

    BattleCom_GetTrainerProfile(BattleCom_GetDecidingSide());
    for (i = 0; i < 24; i++) {
        entry = sComCandidatePlans + i * 168;
        if (entry[0] & 1) {
            *(u32 *)(entry + 36) = *(u32 *)(entry + 20) + *(u32 *)(entry + 12) +
                                   *(u32 *)(entry + 24) + *(u32 *)(entry + 16);
        }
    }
}

void BattleCom_EvaluateAllCandidates(void) {
    BattleCom_SimulateAllCandidates();
    BattleCom_ApplyAllEffectAdjustments();
    BattleCom_ScoreSwitchAndStayBiases();
    BattleCom_FinalizeCandidateScores();
}

void BattleCom_ClearCandidatePlans(void) {
    _bzero(sComCandidatePlans, 0xFC0);
}

s32 BattleCom_IsMoveAllowedOnLastMon(u8 arg0, u8 arg1) {
    u8 temp_v0;

    temp_v0 = Move_GetEffect(arg1);
    if (sBattleTeams[arg0][9] < 2) {
        if (temp_v0 == 7) return 0;
        if (temp_v0 == 0x62) return 0;
        if (temp_v0 == 0x72) return 0;
    }
    return 1;
}

s32 BattleCom_IsActiveMoveSelectable(u8 side, u8 slot) {
    s32 status;
    u8 *mon;
    u8 *move;

    status = Battle_HasMoveWithPp(side);
    if (sSideSelectionStates[side].kind == 5) {
        return 0;
    }
    mon = sBattleActiveMons[side];
    move = mon + slot; // PORT: was (u32) math
    if (move[5] == 0) {
        return 0;
    }
    if (move[9] == 0 && status != 0) {
        return 0;
    }
    if (move[5] == mon[0x25]) {
        return 0;
    }
    return 1;
}

/* mkdraft:BattleCom_IsSwitchCandidateSelectable begin */

// Selectability test for one party slot of side arg0. Returns 0 when the side is
// in state 2, when arg1 is outside the party (bound test against party[8]), when
// the slot's u16 at 0x3E is zero, or when byte 0x1A + arg2 of its 0x58-byte
// record is zero. Unless the side is in state 5, the choice is also rejected by
// slot 1 of the sBattleActiveMon1 record table carrying flag 0x80 in byte 0x11, by
// sBattleActiveMons[arg0][27] being nonzero, and by BattleCom_HasTrainerProfileFlag(arg0, 2) being
// nonzero.


s32 BattleCom_IsSwitchCandidateSelectable(u8 arg0, u8 arg1, u8 arg2) {
    // FAKE: u32 copy of arg1 that only steers codegen. The bound test below is
    // signed (slt), and the two record-stride products keep separate types
    // (mulu through slot, mul through arg1), so uopt emits retail's two shift
    // chains and leaves masked arg0 in $a0. Without the copy uopt promotes
    // arg1 into a fresh register, evicts arg0 to $a3 and the closest signed
    // spelling scores 76 differences; the closest copy-free source, an unsigned
    // bound test, scores 2 (sltu for slt).
    u32 slot = arg1;

    if (sSideSelectionStates[arg0].kind == 2) {
        return 0;
    }
    if ((s32)slot >= ((u8 *)sBattleTeams[arg0])[8]) {
        return 0;
    }
    if (*(u16 *)(((u8 *)sBattleTeams[arg0]) + slot * 88 + 62) == 0) {
        return 0;
    }
    if (((u8 *)sBattleTeams[arg0])[arg1 * 88 + 26 + arg2] == 0) {
        return 0;
    }
    if (sSideSelectionStates[arg0].kind != 5) {
        /* sBattleActiveMon1 names slot 1 of the two-pointer record table. */
        if (sBattleActiveMons[1 - arg0][17] & 0x80 /* PORT: the other side */) {
            return 0;
        }
        if (sBattleActiveMons[arg0][27] > 0) {
            return 0;
        }
        if (BattleCom_HasTrainerProfileFlag(arg0, 2) != 0) {
            return 0;
        }
    }
    return 1;
}
/* mkdraft:BattleCom_IsSwitchCandidateSelectable end */

extern u8 BattleCom_GetDecidingSide(void);
extern s32 BattleCom_IsActiveMoveSelectable(u8, u8);
extern s32 BattleCom_IsMoveAllowedOnLastMon(u8, u8);
extern s32 BattleCom_IsSwitchCandidateSelectable(u8, u8, u8);
extern struct unk_D_84195248 sSideSelectionStates[2]; // PORT: typed (N64 stride 0x18)


void BattleCom_MarkValidCandidates(void)
{
    unsigned char pad2;  // FAKE: unused
    unsigned char pad1;  // FAKE: unused
    int pad3;  // FAKE: unused
  // FAKE: unused stack slot; the target frame is 0x58 and sp48/sp44 land at 0x48/0x44.
  // The pad word sizes the frame:
  // IDO steps it 16-byte periodically, and pad[3] overshoots to
  // 0x60; one word lands exactly on 0x58.
  s32 pad0[1];
  s32 sp48;
  s32 sp44;
  s32 i;
  s32 flag;
  s32 idx;
  u8 *p;
  sp48 = BattleCom_GetDecidingSide();
  sp44 = 1 - sp48;
  flag = 1;
  for (i = 0; i < 0x18; i++) {
    p = sComCandidatePlans + i * 0xA8;
    *p = 0;
    idx = i / 4;
    if (idx == sBattleTeams[sp48][0xA])
    {
      if (BattleCom_IsActiveMoveSelectable(sp48, i % 4) && BattleCom_IsMoveAllowedOnLastMon(sp48, i % 4))
      {
        flag = 0;
        *p |= 1;
      }
    }
    else
      if (BattleCom_IsSwitchCandidateSelectable(sp48, idx, i % 4))
    {
      flag = 0;
      *p |= 3;
      if (sSideSelectionStates[sp48].kind == 5)
      {
        *p |= 4;
        if (sSideSelectionStates[sp44].kind == 5)
        {
          *p |= 8;
        }
      }
    }
  }

  // FAKE: dead load of sSideSelectionStates[0]. It is not in the target body, but it changes
  // the register pressure the uopt allocator sees for the second loop: without it
  // the constants 5 and 0x18 swap registers (s5 <-> s4).
  if (sSideSelectionStates[0].inputs[0] == NULL) {} // PORT: was a byte load of the first input pointer
  if (flag != 0)
  {
    for (i = 0; i != 0x18; i++)
    {
      idx = i / 4;
      if ((idx == sBattleTeams[sp48][0xA]) && BattleCom_IsActiveMoveSelectable(sp48, i % 4))
      {
        p = sComCandidatePlans + i * 0xA8;
        *p |= 1;
      }
    }
  }
}

/* mkdraft:BattleCom_PickRandomActiveMove begin */

u8 BattleCom_PickRandomActiveMove(void) {
    s32 i;
    s32 best;
    u32 bestVal;
    u8 *entry;

    best = -1;
    bestVal = 0;
    entry = sComCandidatePlans;
    for (i = 0; i != 24; i++, entry += 0xA8) {
        u8 flag = *entry;
        if ((flag & 1) != 0 && (flag & 2) == 0) {
            if ((flag & 0x10) == 0) {
                u32 val = Math_NextLcg();
                if (bestVal < val) {
                    bestVal = val;
                    best = i;
                } else if (bestVal == val) {
                    if (best == -1 || (Math_NextLcg() & 1) != 0) {
                        best = i;
                    }
                }
            } else {
                if (best == -1) {
                    best = i;
                }
            }
        }
    }
    if (best < 0) {
        best = 0;
    }
    return best;
}
/* mkdraft:BattleCom_PickRandomActiveMove end */

/* mkdraft:BattleCom_CommitBestCommand begin */
extern struct unk_D_84195248 sSideSelectionStates[2]; // PORT: typed (N64 stride 0x18)
extern s32 *Move_GetName(u8);
extern void BattleCom_SetSideTrackedFlag(u8, u8);
extern s32 BattleCom_HasSideTrackedFlag(u8, u8);
extern s32 BattleCom_PassDebugNameStub(void *, s32); // PORT: debug hook, takes a pointer

// Chooses this side's command for the turn and stores it in sSideSelectionStates[side].
// Two scans over the 24 sComCandidatePlans records keep the highest priority entry
// (record word 0x24) among records with and without flag bit 0x10; the
// non-0x10 pick is preferred, with the 0x10 pick used when none qualified.


void BattleCom_CommitBestCommand(void) {
    s32 pad[5]; // FAKE: fixes the 0x50 frame, which makes side spill to 0x38(sp); score 30 without it.
    s32 side;
    s32 side_offset;
    s32 party_slot;
    s32 move_slot;
    s32 base_index;
    s32 i;
    s32 best_value;
    s32 best_value_flag10;
    s32 best_index_flag10;
    s32 best_index;
    u8 **record_ptr;
    u8 *record;
    u8 *entry;
    u8 flag;
    struct unk_D_84195248 *command; // PORT: typed
    s32 roll;
    best_value = 0x80000000;
    best_value_flag10 = 0x80000000;
    best_index = -1;
    best_index_flag10 = -1;
    side = BattleCom_GetDecidingSide();
    entry = sComCandidatePlans;
    i = 0;
    for (;;) {
        flag = *((u8 *) (((u8 *) entry) + 0));
        if (flag & 1) {
            if (flag & 0x10) {
                if (best_value_flag10 < (*((s32 *) (((u8 *) entry) + 0x24)))) {
                    goto accept_entry_flag10;
                }
                if (best_value_flag10 != (*((s32 *) (((u8 *) entry) + 0x24)))) {
                    goto skip_entry_flag10;
                }
                if (best_index_flag10 == (-1)) {
                    goto accept_entry_flag10;
                }
                if (!(Math_NextLcg() & 1)) {
                    goto skip_entry_flag10;
                }
                accept_entry_flag10:
                best_value_flag10 = *((s32 *) (((u8 *) entry) + 0x24));

                best_index_flag10 = i;
                skip_entry_flag10:
                ;
            } else {
                if (best_value < (*((s32 *) (((u8 *) entry) + 0x24)))) {
                    goto accept_entry;
                }
                if (best_value != (*((s32 *) (((u8 *) entry) + 0x24)))) {
                    goto skip_entry;
                }
                if (best_index == (-1)) {
                    goto accept_entry;
                }
                if (!(Math_NextLcg() & 1)) {
                    goto skip_entry;
                }
                accept_entry:
                best_value = *((s32 *) (((u8 *) entry) + 0x24));

                best_index = i;
                skip_entry:
                ;
            }
        }
        i += 1;
        entry += 0xA8;
        if (i < 24) { continue; }
        break;
    }
    if ((best_index == (-1)) && (best_index_flag10 != (-1))) {
        best_index = best_index_flag10;
    }
    side_offset = side * 4;
    record_ptr = &sBattleTeams[side]; // PORT: pointer array (side_offset is the N64 stride)
    record = *record_ptr;
    party_slot = best_index / 4;
    if (party_slot == (*((u8 *) (((u8 *) record) + 0xA)))) {
        if (BattleCom_HasTrainerProfileFlag(side, 0x400U) != 0) {
            base_index = (*((u8 *) (((u8 *) (*record_ptr)) + 0xA))) * 4;
            if (((*((u8 *) (((u8 *) sComCandidatePlans) + (base_index * 0xA8)))) & 1) && (BattleCom_HasSideTrackedFlag(side, 1) == 0)) {
                best_index = base_index;
                BattleCom_SetSideTrackedFlag(side, 1);
            }
        } else if (BattleCom_HasTrainerProfileFlag(side, 0x200U) != 0) {
            // FAKE: empty if; keeps best_index_flag10 live across the 0x200
            // check so IDO assigns it $s5 and the -1 constant to $s4 (score 68
            // without it).
            if (best_index_flag10) {
            }
            best_index = BattleCom_PickRandomActiveMove();
        }
        move_slot = best_index % 4;
        BattleCom_PassDebugNameStub(Move_GetName(sBattleActiveMons[side][move_slot + 5]), 0); // PORT: pointer array
        roll = Math_NextLcg();
        command = &sSideSelectionStates[side]; // PORT: typed
        command->cpuCommand = (s8) ((roll & 7) | 0x20);
        command->cpuChoice = (s8) ((Math_NextLcg() & 7) | (move_slot * 0x10));
        return;
    }
    BattleCom_PassDebugNameStub(&((u8 (*)[0x58]) record)[party_slot][0x4C], 0);
    BattleCom_PassDebugNameStub(Move_GetName(((u8 *) (&((u8 (*)[0x58]) (*record_ptr))[party_slot][(best_index % 4) + 0x1A]))[0]), 0);
    roll = Math_NextLcg();
    command = &sSideSelectionStates[side]; // PORT: typed
    command->cpuCommand = (s8) ((roll & 7) | 0x50);
    command->cpuChoice = (s8) ((Math_NextLcg() & 7) | (party_slot * 0x10));
}
/* mkdraft:BattleCom_CommitBestCommand end */

s32 BattleCom_GetMovePriorityTier(u8 arg0) {
    switch (Move_GetEffect(arg0)) {
        case 111:
        case 116:
            return 3;
        case 103:
            return 2;
        case 28:
        case 89:
        case 144:
            return 0;
        default:
            if (arg0 == 233) {
                return 0;
            }
            return 1;
    }
}


// 0xCC-byte records at the base returned by BattleCom_GetSimBattleState.

// Comparator over the two record indices stored at bytes 0x19A/0x19B of BattleCom_GetSimBattleState's base:
// ranks each by BattleCom_GetMovePriorityTier(arg0[6 + index]) and returns 1 when the second ranks below the first,
// 0 when it ranks above; on a tie, returns whether the second record's unk_42 is below the first's.
s32 BattleCom_DoesComActFirst(u8 *arg0) {
    u8 *records = BattleCom_GetSimBattleState();
    u8 first_index = records[0x19A];
    u8 second_index = records[0x19B];
    u8 first;
    s32 second; // FAKE: s32 and narrowed only for the second comparison; diff score 120 without it.

    first = BattleCom_GetMovePriorityTier((arg0 + 6)[first_index]);
    second = BattleCom_GetMovePriorityTier((arg0 + 6)[second_index]);
    if (second < first) {
        return 1;
    }
    if (first < (u8)second) {
        return 0;
    }
    if (((unk_func_84154B0C *)records)[second_index].unk_42 < ((unk_func_84154B0C *)records)[first_index].unk_42) {
        return 1;
    }
    return 0;
}

s32 BattleCom_HasCandidateFlag(u8 arg0, u8 arg1) {
    return (sComCandidatePlans[arg0 * 0xA8] & arg1) != 0;
}

u8 *BattleCom_GetCandidatePlan(u8 arg0) {
    return sComCandidatePlans + arg0 * 0xA8;
}

// Returns the next free 0x40-byte slot of the array at +0x28 in a 0xA8-byte
// sComCandidatePlans record and increments the record's slot count at +1.
u8 *BattleCom_AllocPlanBranch(u8 *record) {
    u8 *slot = record;

    slot += record[1] * 0x40;
    slot += 0x28;
    record[1]++;
    if (0) {} // FAKE: diff score 200 without it.
    return slot;
}

void BattleCom_InitPlanBranchHeader(u8 *arg0, u8 arg1) {
    arg0[0] = arg1;
    arg0[2] = BattleCom_GetSimSideState(0)[1];
    arg0[3] = BattleCom_GetSimSideState(1)[1];
}
