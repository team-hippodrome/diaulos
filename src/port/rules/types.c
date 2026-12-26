// Battle rules: the types of Pokémon and moves, and which beats which.
#include "rule_answers.h"
#include "moves.h"
#include "pokemon.h"
#include "types.h"

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

// The beta's chart (pret/pokegold-spaceworld, data/types/type_matchups.asm). The code itself holds that Normal and
// Fighting do nothing to Ghost, because Foresight undoes it.
static u8 sBetaChart[] = {
    NORMAL, ROCK, 5, NORMAL, DARK, 20, FIRE, FIRE, 5, FIRE, WATER, 5, FIRE, GRASS, 20, FIRE, ICE, 20, FIRE, BUG, 20,
    FIRE, ROCK, 5, FIRE, DRAGON, 5, WATER, FIRE, 20, WATER, WATER, 5, WATER, ELECTRIC, 5, WATER, GRASS, 5,
    WATER, GROUND, 20, WATER, ROCK, 20, WATER, DRAGON, 5, WATER, STEEL, 20, ELECTRIC, WATER, 20,
    ELECTRIC, ELECTRIC, 5, ELECTRIC, GRASS, 5, ELECTRIC, GROUND, 0, ELECTRIC, FLYING, 20, ELECTRIC, DRAGON, 5,
    ELECTRIC, STEEL, 20, GRASS, FIRE, 5, GRASS, WATER, 20, GRASS, GRASS, 5, GRASS, POISON, 5, GRASS, GROUND, 20,
    GRASS, FLYING, 5, GRASS, BUG, 5, GRASS, ROCK, 20, GRASS, DRAGON, 5, ICE, FIRE, 5, ICE, WATER, 5, ICE, GRASS, 20,
    ICE, ICE, 5, ICE, GROUND, 20, ICE, FLYING, 20, ICE, DRAGON, 20, FIGHTING, NORMAL, 20, FIGHTING, ICE, 20,
    FIGHTING, POISON, 5, FIGHTING, FLYING, 5, FIGHTING, PSYCHIC, 5, FIGHTING, BUG, 5, FIGHTING, ROCK, 20,
    FIGHTING, STEEL, 5, POISON, GRASS, 20, POISON, POISON, 5, POISON, GROUND, 5, POISON, BUG, 20, POISON, ROCK, 5,
    POISON, GHOST, 5, POISON, STEEL, 5, GROUND, FIRE, 20, GROUND, ELECTRIC, 20, GROUND, GRASS, 5,
    GROUND, POISON, 20, GROUND, FLYING, 0, GROUND, BUG, 5, GROUND, ROCK, 20, FLYING, ELECTRIC, 5, FLYING, GRASS, 20,
    FLYING, FIGHTING, 20, FLYING, BUG, 20, FLYING, ROCK, 5, PSYCHIC, FIGHTING, 20, PSYCHIC, POISON, 20,
    PSYCHIC, PSYCHIC, 5, PSYCHIC, DARK, 5, BUG, FIRE, 5, BUG, GRASS, 20, BUG, FIGHTING, 5, BUG, POISON, 20,
    BUG, FLYING, 5, BUG, PSYCHIC, 20, BUG, GHOST, 5, BUG, DARK, 20, ROCK, FIRE, 20, ROCK, ICE, 20,
    ROCK, FIGHTING, 5, ROCK, GROUND, 5, ROCK, FLYING, 20, ROCK, BUG, 20, ROCK, STEEL, 5, GHOST, NORMAL, 0,
    GHOST, PSYCHIC, 20, GHOST, DARK, 5, DRAGON, DRAGON, 20, DARK, NORMAL, 5, DARK, PSYCHIC, 20, DARK, GHOST, 20,
    DARK, DARK, 20, STEEL, WATER, 5, STEEL, ELECTRIC, 5, STEEL, ROCK, 20, STEEL, STEEL, 0,
    0xFF,
};

static const struct {
    u8 species, first, second;
} kBetaTypes[] = {
    { MAGNEMITE, ELECTRIC, ELECTRIC }, { MAGNETON, ELECTRIC, ELECTRIC }, { HOOTHOOT, FLYING, FLYING },
    { NOCTOWL, FLYING, FLYING },       { BELLOSSOM, GRASS, POISON },     { SUNFLORA, GRASS, PSYCHIC },
    { UMBREON, POISON, POISON },       { UNOWN, NORMAL, NORMAL },        { GIRAFARIG, DARK, NORMAL },
    { SNUBBULL, PSYCHIC, PSYCHIC },    { QWILFISH, WATER, WATER },       { SCIZOR, BUG, FLYING },
    { SNEASEL, DARK, DARK },           { DELIBIRD, WATER, ICE },         { HOUNDOOM, FIRE, FIRE },
    { SMOOCHUM, ICE, ICE },            { HO_OH, FLYING, FLYING },
};

static const u8 kBetaNormalMoves[] = {
    KARATE_CHOP, BITE, SAND_ATTACK, PURSUIT, MUD_SLAP, SPIKES, DETECT, RAIN_DANCE, SUNNY_DAY,
};

// The own chart without two lines: Steel no longer resists Ghost and Dark.
static u8* LatestChart(const u8* own) {
    static u8 sChart[3 * 128];
    u8* to = sChart;

    for (; own[0] != 0xFF && to < sChart + sizeof(sChart) - 3; own += 3) {
        if (own[1] == STEEL && (own[0] == GHOST || own[0] == DARK)) continue;
        to[0] = own[0];
        to[1] = own[1];
        to[2] = own[2];
        to += 3;
    }
    to[0] = 0xFF;
    return sChart;
}

u8* PortRule_TypeChart(u8* own) {
    if (RULE_IS(DAMAGE_TYPE_CHART, LATEST) && Rules_ModeFollowsThem()) return LatestChart(own);
    return RULE_IS(DAMAGE_TYPE_CHART, BETA) && Rules_ModeFollowsThem() ? sBetaChart : own;
}

u8 PortRule_SpeciesType(u8 own, u8 species, s32 second) {
    u32 i;

    if (!RULE_IS(POKEMON_TYPES, BETA) || !Rules_ModeFollowsThem()) return own;
    for (i = 0; i < COUNT(kBetaTypes); i++) {
        if (kBetaTypes[i].species == species) return second ? kBetaTypes[i].second : kBetaTypes[i].first;
    }
    return own;
}

u8 PortRule_MoveType(u8 own, u8 move) {
    u32 i;

    if (!RULE_IS(MOVES_TYPES, BETA) || !Rules_ModeFollowsThem()) return own;
    for (i = 0; i < COUNT(kBetaNormalMoves); i++) {
        if (kBetaNormalMoves[i] == move) return NORMAL;
    }
    return own;
}
