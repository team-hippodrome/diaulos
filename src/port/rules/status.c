// Battle rules: status problems.
#include "rule_answers.h"
#include "moves.h"
#include "types.h"
#include "fragments/battle_engine/fragment79.h"

#define STATUS_POISON 8
#define STATUS_BURN 0x10
#define STATUS_PARALYSIS 0x40
#define TOXIC_TURNS 0x14
#define STAT_ATTACK 0
#define STAT_SPEED 2

extern u8 sBattleDefenderSide, sBattleCurrentMoveId; // the target, the move

// The counter goes down before each action, and the Pokémon acts on the turn it reaches 0.
u8 PortRule_SleepCounter(u8 own) {
    u8 roll;
    s32 may_wake_at_once = RULE_IS(SLEEP_LENGTH, ZERO_TO_SIX);

    if (RULE_IS(SLEEP_LENGTH, ONE_TO_THREE_EVEN)) {
        do {
            roll = BattleRng_NextByte() & 3;
        } while (roll == 0);
        return roll + 1;
    }
    if (RULE_IS(SLEEP_LENGTH, ONE_TO_FOUR)) return (BattleRng_NextByte() & 3) + 2;
    if (!may_wake_at_once && !RULE_IS(SLEEP_LENGTH, ONE_TO_SIX)) return own;
    do {
        roll = BattleRng_NextByte() & 7;
    } while (roll == 0 || (roll == 7 && !may_wake_at_once));
    return may_wake_at_once ? roll : roll + 1;
}

s32 PortRule_CutsStay(void) {
    return RULE_IS(STATUS_STAT_CUTS, STAY);
}

void PortRule_StatWorkedOut(u16* modified, s32 stat, s32 status) {
    if (!PortRule_CutsStay()) return;
    if (stat == STAT_SPEED && (status & STATUS_PARALYSIS)) *modified >>= PortRule_ParalysisShift(2);
    if (stat == STAT_ATTACK && (status & STATUS_BURN)) *modified >>= 1;
    if (*modified == 0) *modified = 1;
}

u8 PortRule_ThawChance(u8 own) {
    return RULE_IS(STATUS_THAW, FIRE_ONLY) || RULE_IS(STATUS_THAW, BEFORE_MOVING) ? 0 : own;
}

s32 PortRule_ThawsBeforeMoving(void) {
    return RULE_IS(STATUS_THAW, BEFORE_MOVING) && BattleRng_NextByte() < 51; // 20%
}

s32 PortRule_ParalysisShift(s32 own) {
    return RULE_IS(STATUS_PARALYSIS_SPEED, HALF) ? 1 : own;
}

s32 PortRule_BurnShift(s32 own) {
    return RULE_IS(STATUS_BURN_DAMAGE, SIXTEENTH) ? 4 : own;
}

// Crystal does not set the counter. It goes down before it is looked at, so from 0 it takes 256 turns.
u8 PortRule_BerserkGeneCounter(u8 own, u8 left) {
    return RULE_IS(ITEMS_BERSERK_GENE, VERY_LONG) ? left : own;
}

u8 PortRule_ConfusionHitChance(u8 own) {
    return RULE_IS(STATUS_CONFUSION_HIT, THIRD) ? 85 : own;
}

static s32 Powder(u8 move) {
    return move == POISONPOWDER || move == STUN_SPORE || move == SLEEP_POWDER || move == SPORE;
}

s32 PortRule_StatusMatchup(s32 matchup) {
    if (RULE_IS(STATUS_TYPE_IMMUNITY, LISTED_AND_MORE) && Powder(sBattleCurrentMoveId) && BattleMon_HasType(sBattleDefenderSide, GRASS)) return 0;
    return matchup < 10 && RULE_IS(STATUS_TYPE_IMMUNITY, RESISTING) ? 0 : matchup;
}

s32 PortRule_ParalysisMatchup(s32 matchup) {
    if (RULE_IS(STATUS_TYPE_IMMUNITY, LISTED_AND_MORE) && BattleMon_HasType(sBattleDefenderSide, ELECTRIC)) return 0;
    return PortRule_StatusMatchup(matchup);
}

// Who in each party is badly poisoned: the engine keeps that with the Pokémon in battle only.
static u8 sBadly[2];

void PortRule_Poisoned(s32 side, s32 toxic) {
    u8 slot = 1 << sBattleTeams[side]->activePartyIndex;

    if (toxic) sBadly[side] |= slot;
    else sBadly[side] &= ~slot;
}

void PortRule_PoisonedComesIn(s32 side) {
    if (!RULE_IS(STATUS_TOXIC_SWITCH, STAYS)) return;
    sBattleActiveMons[side]->subStatus5 &= ~1;
    if ((sBattleActivePartyMons[side]->statusCondition & STATUS_POISON) && (sBadly[side] >> sBattleTeams[side]->activePartyIndex & 1)) {
        sBattleActiveMons[side]->subStatus5 |= 1;
        ((u8*)sBattleActiveMons[side])[TOXIC_TURNS] = 0;
    }
}

s32 PortRule_ToxicShift(s32 own) {
    return RULE_IS(STATUS_TOXIC_GROWTH, EIGHTH) ? 3 : own;
}
