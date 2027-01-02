// Battle rules: the battle's random numbers (BattleRng_NextByte). Stadion's design.
#include "rule_answers.h"
#include "fragments/battle_engine/fragment79.h"

#define LIST 10
#define LIST_USED 9 // the Game Boy games never get to the tenth

static u32 sState;           // of the generators with one number
static u8 sAdd, sSub;        // the Game Boy's two bytes
static u8 sList[LIST_USED];  // what two linked Game Boys share
static u8 sUsed;             // of the list

// For every generator, whichever is on: the player can change the rule during the battle.
void PortRule_SeedsRandom(u32 seed) {
    s32 i;

    sState = seed;
    sAdd = seed >> 8;
    sSub = seed >> 16;
    sUsed = 0;
    for (i = 0; i < LIST_USED; i++) {
        seed = seed * 0x41C64E6D + 0x3039;
        sList[i] = (seed >> 16) % 0xFD; // 0xFD and up mean something else to the link, so the games draw these again
    }
}

static u32 NextNumber(void) {
    return sState = sState * 1103515245 + 24691;
}

static u8 FromList(void) {
    u8 roll = sList[sUsed++];
    s32 i;

    if (sUsed == LIST_USED) {
        sUsed = 0;
        for (i = 0; i < LIST_USED; i++) sList[i] = sList[i] * 5 + 1;
    }
    return roll;
}

// The divider is added to one byte and taken from another, each with the carry of the step before. It counts at 16384 Hz
// and runs on between two rolls, also through the roll that every frame makes. The clock here does not show that for
// rolls of one frame, so a number stands in for it: a loop that waits for a certain roll would not end otherwise. (The
// beta of 1997 also adds the line that the screen is at, which this covers too.)
static u8 FromDivider(void) {
    u8 divider = osGetCount() / 2861 + (NextNumber() >> 24);
    s32 sum = sAdd + divider;

    sAdd = sum;
    sSub = sSub - divider - (sum > 0xFF);
    return sSub;
}

static u8 HighQuality(void) {
    u32 z = sState += 0x9E3779B9;

    z = (z ^ (z >> 16)) * 0x85EBCA6B;
    z = (z ^ (z >> 13)) * 0xC2B2AE35;
    return (z ^ (z >> 16)) >> 24;
}

static s32 TwoPlayers(void) {
    return sBattleTeams[0]->comProfileId == 0 && sBattleTeams[1]->comProfileId == 0;
}

s32 PortRule_Rolls(u8* roll) {
    if (RULE_IS(RANDOM_GENERATOR, TIMER_MIX)) *roll = TwoPlayers() ? FromList() : FromDivider();
    else if (RULE_IS(RANDOM_GENERATOR, ONE_NUMBER)) *roll = NextNumber() >> 16;
    else if (RULE_IS(RANDOM_GENERATOR, HIGH_QUALITY)) *roll = HighQuality();
    else return 0;
    return 1;
}
