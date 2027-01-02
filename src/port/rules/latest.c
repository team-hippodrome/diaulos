// Battle rules: later games' numbers for the moves and Pokémon of this game. Scarlet and Violet's are Pokémon Showdown's,
// and moves that those games do not have are as in the last ones that did. HeartGold and SoulSilver's are their decomp's
// (files/poketool/waza); these games' base stats are still the ones of this game.
#include "rule_answers.h"
#include "moves.h"
#include "pokemon.h"
#include "types.h"
#include "615D0.h"
#include "638E0.h"
#include "fragments/battle_engine/fragment79.h"

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

extern u8 sBattleAttackerSide, sBattleDefenderSide, sBattleCurrentMoveId; // the user, the target, the move

// The effect is one of the engine's (its scripts, sMoveEffectCommandStreams). It changes where the side effect does: Acid lowers Special
// Defense, Crunch Defense, Waterfall makes flinch and Low Kick does not.
typedef struct {
    u8 move, effect, power, accuracy, pp, chance; // accuracy and chance in percent
} MoveNumbers;

static const MoveNumbers kMoves[] = {
    { RAZOR_WIND, 39, 80, 100, 10, 0 },         // Sun and Moon
    { SWORDS_DANCE, 50, 0, 100, 20, 0 },
    { FLY, 155, 90, 95, 15, 0 },
    { BIND, 42, 15, 85, 20, 0 },
    { VINE_WHIP, 0, 45, 100, 25, 0 },
    { JUMP_KICK, 45, 100, 95, 10, 0 },          // Sun and Moon
    { TACKLE, 0, 40, 100, 35, 0 },
    { WRAP, 42, 15, 90, 20, 0 },
    { THRASH, 27, 120, 100, 10, 0 },
    { PIN_MISSILE, 29, 25, 95, 20, 0 },
    { DISABLE, 86, 0, 100, 20, 0 },
    { ACID, 72, 40, 100, 30, 10 },
    { FLAMETHROWER, 4, 90, 100, 15, 10 },
    { HYDRO_PUMP, 0, 110, 80, 5, 0 },
    { SURF, 0, 90, 100, 15, 0 },
    { ICE_BEAM, 5, 90, 100, 10, 10 },
    { BLIZZARD, 5, 110, 70, 5, 10 },
    { SUBMISSION, 48, 80, 80, 20, 0 },          // Sword and Shield
    { LOW_KICK, 0, 1, 100, 20, 0 },
    { ABSORB, 3, 20, 100, 25, 0 },
    { MEGA_DRAIN, 3, 40, 100, 15, 0 },
    { GROWTH, 13, 0, 100, 20, 0 },
    { PETAL_DANCE, 27, 120, 100, 10, 0 },
    { FIRE_SPIN, 42, 35, 85, 15, 0 },
    { THUNDERBOLT, 6, 90, 100, 15, 10 },
    { THUNDER_WAVE, 67, 0, 90, 20, 0 },
    { THUNDER, 152, 110, 70, 10, 30 },
    { DIG, 155, 80, 100, 10, 0 },
    { TOXIC, 33, 0, 90, 10, 0 },
    { RECOVER, 32, 0, 100, 5, 0 },
    { MINIMIZE, 16, 0, 100, 10, 0 },
    { BARRIER, 51, 0, 100, 20, 0 },             // Sun and Moon
    { LICK, 6, 30, 100, 30, 30 },
    { SMOG, 2, 30, 70, 20, 40 },
    { FIRE_BLAST, 4, 110, 85, 5, 10 },
    { WATERFALL, 31, 80, 100, 15, 20 },
    { CLAMP, 42, 35, 85, 15, 0 },               // Sun and Moon
    { SKULL_BASH, 145, 130, 100, 10, 0 },       // Sword and Shield
    { SOFTBOILED, 32, 0, 100, 5, 0 },
    { HI_JUMP_KICK, 45, 130, 90, 10, 0 },
    { GLARE, 67, 0, 100, 30, 0 },
    { POISON_GAS, 66, 0, 90, 40, 0 },
    { LEECH_LIFE, 3, 80, 100, 10, 0 },
    { SKY_ATTACK, 75, 140, 90, 5, 30 },
    { BUBBLE, 70, 40, 100, 30, 10 },            // Sun and Moon
    { FLASH, 23, 0, 100, 20, 0 },               // Sun and Moon
    { PSYWAVE, 88, 1, 100, 15, 0 },             // Sun and Moon
    { ACID_ARMOR, 51, 0, 100, 20, 0 },
    { CRABHAMMER, 0, 100, 90, 10, 0 },
    { REST, 32, 0, 100, 5, 0 },
    { THIEF, 105, 60, 100, 25, 100 },
    { SNORE, 92, 50, 100, 15, 30 },
    { COTTON_SPORE, 60, 0, 100, 40, 0 },
    { SCARY_FACE, 60, 0, 100, 10, 0 },
    { ZAP_CANNON, 6, 120, 50, 5, 100 },
    { BONE_RUSH, 29, 25, 90, 10, 0 },
    { OUTRAGE, 27, 120, 100, 10, 0 },
    { GIGA_DRAIN, 3, 75, 100, 10, 0 },
    { SWAGGER, 118, 0, 85, 15, 100 },
    { MILK_DRINK, 32, 0, 100, 5, 0 },
    { FURY_CUTTER, 119, 40, 95, 20, 0 },
    { RAPID_SPIN, 129, 50, 100, 40, 0 },
    { CRUNCH, 69, 80, 100, 15, 20 },
    { FUTURE_SIGHT, 148, 120, 100, 10, 0 },
    { ROCK_SMASH, 69, 40, 100, 15, 50 },
    { WHIRLPOOL, 42, 35, 85, 15, 0 },
};

// HeartGold and SoulSilver's.
static const MoveNumbers kRemakesMoves[] = {
    { RAZOR_WIND, 39, 80, 100, 10, 0 },
    { FLY, 155, 90, 95, 15, 0 },
    { VINE_WHIP, 0, 35, 100, 15, 0 },
    { JUMP_KICK, 45, 85, 95, 25, 0 },
    { DISABLE, 86, 0, 80, 20, 0 },
    { ACID, 72, 40, 100, 30, 10 },
    { LOW_KICK, 0, 1, 100, 20, 0 },
    { ABSORB, 3, 20, 100, 25, 0 },
    { MEGA_DRAIN, 3, 40, 100, 15, 0 },
    { PETAL_DANCE, 27, 90, 100, 20, 0 },
    { DIG, 155, 80, 100, 10, 0 },
    { RECOVER, 32, 0, 100, 10, 0 },
    { WATERFALL, 31, 80, 100, 15, 20 },
    { HI_JUMP_KICK, 45, 100, 90, 20, 0 },
    { SKY_ATTACK, 75, 140, 90, 5, 30 },
    { FLASH, 23, 0, 100, 20, 0 },
    { ZAP_CANNON, 6, 120, 50, 5, 100 },
    { OUTRAGE, 27, 120, 100, 15, 0 },
    { GIGA_DRAIN, 3, 60, 100, 10, 0 },
    { CRUNCH, 69, 80, 100, 15, 20 },
    { ROCK_SMASH, 69, 40, 100, 15, 50 },
};

// Each species' weight in tenths of a kilogram, the same in HeartGold and SoulSilver as in Scarlet and Violet. This game's
// Pokédex has them too, but in pounds without decimals, which moves the six that are on an edge. The last is Missingno's (gags.c).
static const u16 kWeights[] = {
    69, 130, 1000, 85, 190, 905, 90, 225, 855, 29, 99, 320, 32, 100, 295, 18, 300, 395, 35, 185, 20, 380, 69, 650,
    60, 300, 120, 295, 70, 200, 600, 90, 195, 620, 75, 400, 99, 199, 55, 120, 75, 550, 54, 86, 186, 54, 295, 300,
    125, 8, 333, 42, 320, 196, 766, 280, 320, 190, 1550, 124, 200, 540, 195, 565, 480, 195, 705, 1300, 40, 64, 155,
    455, 550, 200, 1050, 3000, 300, 950, 360, 785, 60, 600, 150, 392, 852, 900, 1200, 300, 300, 40, 1325, 1, 1, 405,
    2100, 324, 756, 65, 600, 104, 666, 25, 1200, 65, 450, 498, 502, 655, 10, 95, 1150, 1200, 346, 350, 800, 80, 250,
    150, 390, 345, 800, 545, 560, 406, 300, 445, 550, 884, 100, 2350, 2200, 40, 65, 290, 245, 250, 365, 75, 350,
    115, 405, 590, 4600, 554, 526, 600, 33, 165, 2100, 1220, 40, 64, 158, 1005, 79, 190, 795, 95, 250, 888, 60, 325,
    212, 408, 108, 356, 85, 335, 750, 120, 225, 20, 30, 10, 15, 32, 20, 150, 78, 133, 615, 58, 85, 285, 380, 339, 5,
    10, 30, 115, 18, 85, 380, 85, 750, 265, 270, 21, 795, 10, 50, 285, 415, 72, 1258, 140, 648, 4000, 78, 487, 39,
    1180, 205, 540, 280, 88, 1258, 350, 550, 65, 558, 50, 120, 285, 160, 2200, 505, 108, 350, 1520, 335, 1200, 325,
    712, 580, 210, 480, 60, 235, 214, 755, 468, 1780, 1980, 1870, 720, 1520, 2020, 2160, 1990, 50,
    15908,
};

static const u8 kSpecialMoves[] = {
    RAZOR_WIND, GUST, SONICBOOM, ACID, EMBER, FLAMETHROWER, WATER_GUN, HYDRO_PUMP, SURF, ICE_BEAM, BLIZZARD,
    PSYBEAM, BUBBLEBEAM, AURORA_BEAM, HYPER_BEAM, ABSORB, MEGA_DRAIN, SOLARBEAM, PETAL_DANCE, DRAGON_RAGE,
    FIRE_SPIN, THUNDERSHOCK, THUNDERBOLT, THUNDER, CONFUSION, PSYCHIC_M, NIGHT_SHADE, SMOG, SLUDGE, FIRE_BLAST,
    SWIFT, DREAM_EATER, BUBBLE, PSYWAVE, TRI_ATTACK, SNORE, AEROBLAST, POWDER_SNOW, SLUDGE_BOMB, MUD_SLAP,
    OCTAZOOKA, ZAP_CANNON, ICY_WIND, GIGA_DRAIN, DRAGONBREATH, HIDDEN_POWER, TWISTER, MIRROR_COAT, ANCIENTPOWER,
    SHADOW_BALL, FUTURE_SIGHT, WHIRLPOOL,
};

enum { HP, ATTACK, DEFENSE, SPEED, SPECIAL_ATTACK, SPECIAL_DEFENSE };
static const struct {
    u8 species, stat, value;
} kBaseStats[] = {
    { BUTTERFREE, SPECIAL_ATTACK, 90 },
    { BEEDRILL, ATTACK, 90 },
    { PIDGEOT, SPEED, 101 },
    { ARBOK, ATTACK, 95 },
    { PIKACHU, DEFENSE, 40 }, { PIKACHU, SPECIAL_DEFENSE, 50 },
    { RAICHU, SPEED, 110 },
    { NIDOQUEEN, ATTACK, 92 },
    { NIDOKING, ATTACK, 102 },
    { CLEFABLE, SPECIAL_ATTACK, 95 },
    { WIGGLYTUFF, SPECIAL_ATTACK, 85 },
    { VILEPLUME, SPECIAL_ATTACK, 110 },
    { DUGTRIO, ATTACK, 100 },
    { POLIWRATH, ATTACK, 95 },
    { ALAKAZAM, SPECIAL_DEFENSE, 95 },
    { VICTREEBEL, SPECIAL_DEFENSE, 70 },
    { GOLEM, ATTACK, 120 },
    { FARFETCH_D, ATTACK, 90 },
    { DODRIO, SPEED, 110 },
    { ELECTRODE, SPEED, 150 },
    { EXEGGUTOR, SPECIAL_DEFENSE, 75 },
    { NOCTOWL, SPECIAL_ATTACK, 86 },
    { ARIADOS, SPECIAL_DEFENSE, 70 },
    { AMPHAROS, DEFENSE, 85 },
    { BELLOSSOM, DEFENSE, 95 },
    { AZUMARILL, SPECIAL_ATTACK, 60 },
    { JUMPLUFF, SPECIAL_DEFENSE, 95 },
    { QWILFISH, DEFENSE, 85 },
    { MAGCARGO, HP, 60 }, { MAGCARGO, SPECIAL_ATTACK, 90 },
    { CORSOLA, HP, 65 }, { CORSOLA, DEFENSE, 95 }, { CORSOLA, SPECIAL_DEFENSE, 95 },
    { MANTINE, HP, 85 },
};

static s32 Latest(void) {
    return RULE_IS(MOVES_NUMBERS, LATEST) && Rules_ModeFollowsThem();
}

static s32 Remakes(void) {
    return RULE_IS(MOVES_NUMBERS, REMAKES) && Rules_ModeFollowsThem();
}

u8 PortRule_MoveNumber(u8 own, u8 move, s32 field) {
    const MoveNumbers* row = kMoves;
    const MoveNumbers* end = kMoves + COUNT(kMoves);

    if (Remakes()) {
        row = kRemakesMoves;
        end = kRemakesMoves + COUNT(kRemakesMoves);
    } else if (!Latest()) {
        return own;
    }
    for (; row < end; row++) {
        if (row->move != move) continue;
        switch (field) {
        case MOVE_EFFECT: return row->effect;
        case MOVE_POWER: return row->power;
        case MOVE_ACCURACY: return row->accuracy * 255 / 100;
        case MOVE_PP: return row->pp;
        case MOVE_CHANCE: return row->chance * 255 / 100;
        }
    }
    return own;
}

// Low Kick goes by the target's weight. A power of 1 stands for one that varies, as with this game's own such moves:
// menus show dashes. target: its species, or 0 when there is none yet, for a middling 60.
u8 PortRule_PowerAgainst(u8 own, u8 move, u8 target) {
    static const struct {
        u16 above;
        u8 power;
    } kSteps[] = { { 2000, 120 }, { 1000, 100 }, { 500, 80 }, { 250, 60 }, { 100, 40 }, { 0, 20 } };
    const s32 remakes = Remakes(); // a weight on the edge counts as the lighter class there
    u32 i;

    if (move != LOW_KICK || !(remakes || Latest())) return own;
    if (target == 0 || target > COUNT(kWeights)) return 60;
    for (i = 0; kWeights[target - 1] < kSteps[i].above + remakes; i++) {}
    return kSteps[i].power;
}

static void MaxPp(BattleMon* pokemon) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (pokemon->moves[i] != 0) pokemon->pp[i] = Move_GetMaxPp(pokemon->moves[i], pokemon->pp[i]);
    }
}

// A registered team keeps the PP that its moves had when it was saved, so it comes to play with those of the rules.
void PortRule_FillPp(void* pokemon) {
    if (Rules_ModeFollowsThem()) MaxPp(pokemon);
}

// A suspended cup's team was read before its mode was set, so it has this game's own stats too.
void PortRule_ResumesPlay(void* pokemon) {
    BattleMon* mon = pokemon;

    if (!Rules_ModeFollowsThem()) return;
    Pokemon_RecalcStats(pokemon);
    mon->hp = mon->maxHp;
    MaxPp(mon);
}

// The save has this game's own PP, whatever the rules are: the PC shows a team too. (A saved Pokémon starts with the same
// bytes as one in play, PP included.)
void PortRule_SavePp(void* record) {
    if (!Latest() && !Remakes()) return;
    Port_Rules_KeepOwn(1);
    MaxPp(record);
    Port_Rules_KeepOwn(0);
}

// By type, Fairy is special (bike's decision; its number is among the physical ones).
s32 PortRule_MoveIsPhysical(u8 type, u8 move) {
    u32 i;

    if (!RULE_IS(MOVES_CATEGORY, BY_MOVE) || !Rules_ModeFollowsThem()) return type < FIRE && type != TYPE_FAIRY;
    for (i = 0; i < COUNT(kSpecialMoves); i++) {
        if (kSpecialMoves[i] == move) return 0;
    }
    return 1;
}

s32 PortRule_UsersMoveIsPhysical(u8 species, u8 move) {
    return PortRule_MoveIsPhysical(PortRule_MoveTypeOf(species, move), move);
}

u8 PortRule_BaseStat(u8 own, u8 species, u8 stat) {
    u32 i;

    if (!RULE_IS(POKEMON_BASE_STATS, LATEST) || !Rules_ModeFollowsThem()) return own;
    for (i = 0; i < COUNT(kBaseStats); i++) {
        if (kBaseStats[i].species == species && kBaseStats[i].stat == stat) return kBaseStats[i].value;
    }
    return own;
}

s32 PortRule_HiddenPowerPower(s32 own) {
    return Latest() ? 60 : own;
}

u8 PortRule_StagesOf(u8 own, u8 move, u8 stat) {
    if (!Latest()) return own;
    return (move == STRING_SHOT && stat == 2) || ((move == MINIMIZE || move == SWEET_SCENT) && stat == 6) ? 2 : own;
}

s32 PortRule_GrowthRaisesAttack(u8 move) {
    return move == GROWTH && Latest();
}

s32 PortRule_SpinRaisesSpeed(void) {
    return Latest();
}

// 0 to 3 for 2 to 5 hits: 35, 35, 15 and 15%
u8 PortRule_Hits(u8 own) {
    u8 roll;

    if (!Latest()) return own;
    do {
        roll = BattleRng_NextByte();
    } while (roll >= 240);
    return roll < 84 ? 0 : roll < 168 ? 1 : roll < 204 ? 2 : 3;
}

s32 PortRule_TripleKickHits(s32 own) {
    return Latest() || Remakes() ? 3 : own;
}

// It doubles with each use: 40, 80, 160
s32 PortRule_FuryCutterMost(s32 own) {
    return Latest() ? 3 : own;
}

s32 PortRule_Recoil(s32 own, s32 damage, s32 full_hp) {
    if (!Latest() && !Remakes()) return own;
    return sBattleCurrentMoveId == DOUBLE_EDGE ? damage / 3 : sBattleCurrentMoveId == STRUGGLE ? full_hp / 4 : own;
}

// Sounds pass through a Substitute: while such a move runs, the engine does not see it.
#define SUBSTITUTE 0x10

s32 PortRule_SubstituteSteps(s32 aside) {
    static u8 sSide;
    static const u8 kSounds[] = { GROWL, SING, SUPERSONIC, SCREECH, SNORE };
    u32 i;

    if (!aside) { // the move is over
        sBattleActiveMons[sSide]->subStatus4 |= SUBSTITUTE;
        return 0;
    }
    if (!Latest() || !(sBattleActiveMons[sBattleDefenderSide]->subStatus4 & SUBSTITUTE)) return 0;
    for (i = 0; i < COUNT(kSounds) && kSounds[i] != sBattleCurrentMoveId; i++) {}
    if (i == COUNT(kSounds)) return 0;
    sSide = sBattleDefenderSide;
    sBattleActiveMons[sSide]->subStatus4 &= ~SUBSTITUTE;
    return 1;
}
