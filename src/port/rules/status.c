// Battle rules: sleep, burn, paralysis.
#include "rule_answers.h"
#include "fragments/battle_engine/fragment79.h"

#define STATUS_BURN 0x10
#define STATUS_PARALYSIS 0x40
#define STAT_ATTACK 0
#define STAT_SPEED 2

// The counter goes down before each action, and the Pokémon acts on the turn it reaches 0.
u8 PortRule_SleepCounter(u8 own) {
    u8 roll;

    if (!RULE_IS(SLEEP_LENGTH, ONE_TO_SIX)) return own;
    do {
        roll = BattleRng_NextByte() & 7;
    } while (roll == 0 || roll == 7);
    return roll + 1;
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
