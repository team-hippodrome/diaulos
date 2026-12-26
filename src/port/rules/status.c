// Battle rules: status problems.
#include "rule_answers.h"
#include "fragments/battle_engine/fragment79.h"

#define STATUS_BURN 0x10
#define STATUS_PARALYSIS 0x40
#define STAT_ATTACK 0
#define STAT_SPEED 2

// The counter goes down before each action, and the Pokémon acts on the turn it reaches 0.
u8 PortRule_SleepCounter(u8 own) {
    u8 roll;
    s32 may_wake_at_once = RULE_IS(SLEEP_LENGTH, ZERO_TO_SIX);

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
    if (stat == STAT_SPEED && (status & STATUS_PARALYSIS)) *modified >>= 2;
    if (stat == STAT_ATTACK && (status & STATUS_BURN)) *modified >>= 1;
    if (*modified == 0) *modified = 1;
}

u8 PortRule_ThawChance(u8 own) {
    return RULE_IS(STATUS_THAW, FIRE_ONLY) ? 0 : own;
}

s32 PortRule_StatusMatchup(s32 matchup) {
    return matchup < 10 && RULE_IS(STATUS_TYPE_IMMUNITY, RESISTING) ? 0 : matchup;
}

s32 PortRule_ToxicShift(s32 own) {
    return RULE_IS(STATUS_TOXIC_GROWTH, EIGHTH) ? 3 : own;
}
