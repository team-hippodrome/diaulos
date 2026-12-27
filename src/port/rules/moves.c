// Battle rules: single moves.
#include "rule_answers.h"
#include "moves.h"
#include "types.h"
#include "fragments/battle_engine/fragment79.h"

#define EFFECT_TRAP 42

// A side's active Pokémon (sBattleActiveMons)
#define FLAGS_F 0xF
#define FLAGS_10 0x10
#define FLAGS_11 0x11
#define CONFUSION_TURNS 0x13
#define TOXIC_TURNS 0x14
#define DISABLE_TURNS 0x15
#define TRAP_TURNS 0x1B
#define TRAP_MOVE 0x1C
#define DISABLED_MOVE 0x25
// Its side (sBattleTeams)
#define SELECTED_MOVE 1
#define SCREENS 0x18

#define STATUS_SLEEP 7
#define STATUS_FREEZE 0x20

s32 PortRule_BellyDrumLowHpStages(void) {
    return RULE_IS(MOVES_BELLY_DRUM_LOW_HP, RAISES_ATTACK_2) ? 2 : 0;
}

// Scarlet and Violet's, six higher. Bide's is Sun and Moon's.
static u8 LatestPriority(u8 move) {
    switch (move) {
    case PROTECT: case DETECT: case ENDURE: return 10;
    case EXTREMESPEED: return 8;
    case QUICK_ATTACK: case MACH_PUNCH: case BIDE: return 7;
    case VITAL_THROW: return 5;
    case COUNTER: case MIRROR_COAT: return 1;
    case ROAR: case WHIRLWIND: case TELEPORT: return 0;
    }
    return 6;
}

// HeartGold and SoulSilver's order differs only in these two.
static u8 RemakesPriority(u8 move) {
    return move == EXTREMESPEED ? 7 : move == TELEPORT ? 6 : LatestPriority(move);
}

u8 PortRule_Priority(u8 own, u8 move) {
    if (RULE_IS(ORDER_PRIORITIES, LATEST)) return LatestPriority(move);
    if (RULE_IS(ORDER_PRIORITIES, REMAKES)) return RemakesPriority(move);
    if (!RULE_IS(ORDER_PRIORITIES, BETA)) return own;
    return move == QUICK_ATTACK || move == MACH_PUNCH ? 2 : move == COUNTER ? 0 : 1;
}

u8 PortRule_ProtectChance(u8 used_in_a_row) {
    if (RULE_IS(MOVES_PROTECT, HALVES_TO_EIGHTH) && used_in_a_row > 3) used_in_a_row = 3;
    if (RULE_IS(MOVES_PROTECT, THIRDS)) {
        s32 chance = 0xFF;
        while (used_in_a_row-- > 0) chance /= 3;
        return chance;
    }
    return RULE_IS(MOVES_PROTECT, ALWAYS) ? 0xFF : 0xFF >> used_in_a_row;
}

// Counter gives back twice this, unless the move has no power, as Guillotine.
s32 PortRule_MissedKoDamage(void) {
    return RULE_IS(MOVES_COUNTER_MISSED_KO, KNOCKS_OUT) ? 0xFFFF : 0;
}

s32 PortRule_ScreensRunOut(void) {
    return !RULE_IS(MOVES_SCREENS, UNTIL_LEAVING);
}

void PortRule_ScreensLeave(s32 side) {
    if (!PortRule_ScreensRunOut()) sBattleTeams[side]->sideScreens &= ~SCREENS;
}

// After the stat stages, which every Haze clears, and before the stats are worked out again.
void PortRule_HazeClears(s32 user, s32 target) {
    s32 side;
    u8 status;

    if (!RULE_IS(MOVES_HAZE, EVERYTHING)) return;
    status = sBattleActivePartyMons[target]->statusCondition;
    if (status != 0) {
        sBattleActivePartyMons[target]->statusCondition = 0;
        BattleSnapshot_SetPrevSideStatus(target, 60, 0); // on screen after 60 frames: Haze's animation has no hit to wait for (0xFFFF)
        sBattleActiveMons[target]->subStatus1 &= ~1; // Nightmare
        if (status & (STATUS_SLEEP | STATUS_FREEZE)) {
            BattleCom_ClearMonTrackedFlag(target, sBattleTeams[target]->activePartyIndex, 0x20); // what the computer remembers of it
            ((u8*)sBattleTeams[target])[SELECTED_MOVE] = 0; // too late to act this turn
        }
    }
    for (side = 0; side < 2; side++) {
        u8* own = (u8*)sBattleActiveMons[side];
        own[FLAGS_F] &= ~0x80; // confusion
        own[CONFUSION_TURNS] = 0;
        own[FLAGS_10] &= ~(1 | 2 | 4 | 0x80); // X Accuracy, Mist, Focus Energy, Leech Seed
        own[FLAGS_11] &= ~1;                  // Toxic: ordinary poison from here on
        own[TOXIC_TURNS] = 0;
        own[DISABLE_TURNS] = 0;
        own[DISABLED_MOVE] = 0;
        sBattleTeams[side]->sideScreens &= ~SCREENS;
    }
}

s32 PortRule_CurseCurses(s32 by_type) {
    return by_type || RULE_IS(MOVES_CURSE, ALWAYS_CURSES);
}

s32 PortRule_CurseCostShift(void) {
    return RULE_IS(MOVES_CURSE, ALWAYS_CURSES) ? 2 : 1;
}

s32 PortRule_RageRaisesAttack(s32 hit_side) {
    if (!RULE_IS(MOVES_RAGE, RAISES_ATTACK) && !RULE_IS(MOVES_RAGE, RAISES_ATTACK_FREELY)) return 0;
    BattleStats_ApplyUnguardedStageChange(hit_side, 0, 1, 0); // Attack, one stage, up
    return 1;
}

s32 PortRule_RageLocksIn(void) {
    return RULE_IS(MOVES_RAGE, RAISES_ATTACK);
}

// Without PP the user is let go: two Pokémon in a rage that cannot hurt each other would never end the battle.
static s32 LockedInRage(s32 side) {
    u8* own = (u8*)sBattleActiveMons[side];
    s32 i;

    if (!PortRule_RageLocksIn() || !(own[FLAGS_10] & 0x40) || ((u8*)sBattleTeams[side])[SELECTED_MOVE] != RAGE) return 0;
    for (i = 0; i < 4; i++) {
        if (own[5 + i] == RAGE) return (own[9 + i] & 0x3F) != 0;
    }
    return 0;
}

// 2 to 5 hits, more often 2 or 3 (3 in 8 each). The turn of the first hit counts.
u8 PortRule_TrapTurns(u8 own) {
    s32 roll;

    if (RULE_IS(MOVES_TRAPPING, HURTS_MORE)) return 5 + (BattleRng_NextByte() & 1); // the last turn only frees it
    if (PortRule_TrapHurts()) return own;
    roll = BattleRng_NextByte() & 3;
    if (roll >= 2) roll = BattleRng_NextByte() & 3;
    return roll + 2;
}

s32 PortRule_TrapHurts(void) {
    return !RULE_IS(MOVES_TRAPPING, HOLDS);
}

s32 PortRule_TrapDamageShift(s32 own) {
    return RULE_IS(MOVES_TRAPPING, HURTS_MORE) ? 3 : own;
}

s32 PortRule_TrapKeepsIn(s32 side, s32 turns_left) {
    if (RULE_IS(MOVES_TRAPPING, HURTS_MORE) && BattleMon_HasType(side, GHOST)) return 0;
    return turns_left > 0 && PortRule_TrapHurts();
}

s32 PortRule_TrapHolds(s32 side) {
    return ((u8*)sBattleActiveMons[side])[TRAP_TURNS] > 0 && ((u8*)sBattleTeams[side])[SELECTED_MOVE] != RAPID_SPIN && !PortRule_TrapHurts();
}

s32 PortRule_TrapGoesOn(s32 user, s32 effect) {
    return effect == EFFECT_TRAP && ((u8*)sBattleActiveMons[1 - user])[TRAP_TURNS] > 0 && !PortRule_TrapHurts();
}

void PortRule_TrapEnds(s32 user) {
    if (!PortRule_TrapHurts()) ((u8*)sBattleActiveMons[1 - user])[TRAP_TURNS] = 0;
}

s32 PortRule_UserLockedIn(s32 side) {
    if (((u8*)sBattleActiveMons[1 - side])[TRAP_TURNS] > 0 && !PortRule_TrapHurts()) {
        ((u8*)sBattleTeams[side])[SELECTED_MOVE] = ((u8*)sBattleActiveMons[1 - side])[TRAP_MOVE]; // Metronome may have called it
        return 1;
    }
    return LockedInRage(side);
}

static u8 sSpikes[2]; // layers

s32 PortRule_SpikesLaid(s32 side, s32 there) {
    s32 most = RULE_IS(MOVES_SPIKES, THREE_LAYERS) ? 3 : 1;

    if (!there) sSpikes[side] = 0;
    if (sSpikes[side] >= most) return 0;
    sSpikes[side]++;
    return 1;
}

// 1/8, 1/6 and 1/4 of the full HP
s32 PortRule_SpikesDamage(s32 side, s32 own) {
    if (!RULE_IS(MOVES_SPIKES, THREE_LAYERS) || sSpikes[side] < 2) return own;
    return sBattleActivePartyMons[side]->maxHp / (sSpikes[side] == 2 ? 6 : 4);
}

s32 PortRule_SandstormShift(s32 own) {
    return RULE_IS(MOVES_SANDSTORM, BOTH_SIDES_LESS) ? 4 : own;
}

// A sandstorm for one side has no end: the count of turns is the sides it hurts instead, with this bit.
#define SANDSTORM_SIDES 0x80

static s32 ForOtherSide(void) {
    return RULE_IS(MOVES_SANDSTORM, OTHER_SIDE);
}

s32 PortRule_SandstormAgain(s32 turns, s32 user) {
    return ForOtherSide() && !(turns & (1 << (1 - user)));
}

u8 PortRule_SandstormTurns(s32 blowing, s32 turns, s32 user) {
    if (!ForOtherSide()) return 5;
    return SANDSTORM_SIDES | (blowing ? turns : 0) | (1 << (1 - user));
}

u8 PortRule_WeatherTurnPasses(s32 weather, s32 turns) {
    return weather == 3 && ForOtherSide() ? turns : turns - 1;
}

s32 PortRule_SandstormHurts(s32 own, s32 turns, s32 side) {
    return ForOtherSide() ? (turns >> side) & 1 : own;
}
