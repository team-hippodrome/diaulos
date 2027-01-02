// Battle rules: the types of Pokémon and moves, and which beats which.
#include "rule_answers.h"
#include "moves.h"
#include "pokemon.h"
#include "638E0.h"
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

// Fairy's rows. No move of these games that does damage is a Fairy move: the attacking ones are there for completeness.
static const u8 kFairyBetaChart[] = {
    TYPE_FAIRY, FIGHTING, 20, TYPE_FAIRY, BUG, 20, TYPE_FAIRY, DRAGON, 20, TYPE_FAIRY, DARK, 20, TYPE_FAIRY, FIRE, 5,
    TYPE_FAIRY, ICE, 5, TYPE_FAIRY, STEEL, 5, FIRE, TYPE_FAIRY, 20, ICE, TYPE_FAIRY, 20, STEEL, TYPE_FAIRY, 20,
    FIGHTING, TYPE_FAIRY, 5, BUG, TYPE_FAIRY, 5, DARK, TYPE_FAIRY, 5, DRAGON, TYPE_FAIRY, 0, 0xFF,
};
static const u8 kFairyChart[] = {
    TYPE_FAIRY, FIGHTING, 20, TYPE_FAIRY, DRAGON, 20, TYPE_FAIRY, DARK, 20, TYPE_FAIRY, FIRE, 5, TYPE_FAIRY, POISON, 5,
    TYPE_FAIRY, STEEL, 5, POISON, TYPE_FAIRY, 20, STEEL, TYPE_FAIRY, 20, FIGHTING, TYPE_FAIRY, 5, BUG, TYPE_FAIRY, 5,
    DARK, TYPE_FAIRY, 5, DRAGON, TYPE_FAIRY, 0, 0xFF,
};

// The Pokémon that became Fairy types in X and Y. Those with Fairy first had Normal in its place.
static const struct {
    u8 species, first, second;
} kFairies[] = {
    { CLEFAIRY, TYPE_FAIRY, TYPE_FAIRY }, { CLEFABLE, TYPE_FAIRY, TYPE_FAIRY },  { JIGGLYPUFF, NORMAL, TYPE_FAIRY },
    { WIGGLYTUFF, NORMAL, TYPE_FAIRY },   { MR_MIME, PSYCHIC, TYPE_FAIRY },      { CLEFFA, TYPE_FAIRY, TYPE_FAIRY },
    { IGGLYBUFF, NORMAL, TYPE_FAIRY },    { TOGEPI, TYPE_FAIRY, TYPE_FAIRY },    { TOGETIC, TYPE_FAIRY, FLYING },
    { MARILL, WATER, TYPE_FAIRY },        { AZUMARILL, WATER, TYPE_FAIRY },      { SNUBBULL, TYPE_FAIRY, TYPE_FAIRY },
    { GRANBULL, TYPE_FAIRY, TYPE_FAIRY },
};

static s32 ThereAreFairies(void) {
    return (RULE_IS(POKEMON_FAIRY, AS_LATER) || RULE_IS(POKEMON_FAIRY, KEEP_NORMAL) || RULE_IS(POKEMON_FAIRY, PIXILATE)) &&
           Rules_ModeFollowsThem();
}

static u8* AddRows(u8* to, const u8* rows, s32 steel_as_latest) {
    for (; rows[0] != 0xFF; rows += 3) {
        if (steel_as_latest && rows[1] == STEEL && (rows[0] == GHOST || rows[0] == DARK)) continue; // not resisted
        to[0] = rows[0];
        to[1] = rows[1];
        to[2] = rows[2];
        to += 3;
    }
    return to;
}

u8* PortRule_TypeChart(u8* own) {
    static u8 sChart[3 * 160]; // (the longest is the beta's 110 rows and Fairy's 14)
    u8* to;

    if (!Rules_ModeFollowsThem()) return own;
    if (RULE_IS(DAMAGE_TYPE_CHART, BETA)) own = sBetaChart;
    if (!RULE_IS(DAMAGE_TYPE_CHART, LATEST) && !ThereAreFairies()) return own;
    to = AddRows(sChart, own, RULE_IS(DAMAGE_TYPE_CHART, LATEST));
    if (ThereAreFairies()) to = AddRows(to, RULE_IS(DAMAGE_FAIRY_CHART, FINAL) ? kFairyChart : kFairyBetaChart, 0);
    to[0] = 0xFF;
    return sChart;
}

u8 PortRule_SpeciesType(u8 own, u8 species, s32 second) {
    u32 i;

    if (ThereAreFairies()) {
        for (i = 0; i < COUNT(kFairies); i++) {
            const u8 type = second ? kFairies[i].second : kFairies[i].first;

            if (kFairies[i].species != species) continue;
            if (RULE_IS(POKEMON_FAIRY, KEEP_NORMAL) && kFairies[i].first == kFairies[i].second && !second) return NORMAL;
            return type;
        }
    }
    if (!RULE_IS(POKEMON_TYPES, BETA) || !Rules_ModeFollowsThem()) return own;
    for (i = 0; i < COUNT(kBetaTypes); i++) {
        if (kBetaTypes[i].species == species) return second ? kBetaTypes[i].second : kBetaTypes[i].first;
    }
    return own;
}

u8 PortRule_MoveType(u8 own, u8 move) {
    u32 i;

    if ((move == MOONLIGHT || move == CHARM || move == SWEET_KISS) && ThereAreFairies()) return TYPE_FAIRY;
    if (move == CURSE && RULE_IS(MOVES_TYPES, LATEST) && Rules_ModeFollowsThem()) return GHOST;
    if (!RULE_IS(MOVES_TYPES, BETA) || !Rules_ModeFollowsThem()) return own;
    for (i = 0; i < COUNT(kBetaNormalMoves); i++) {
        if (kBetaNormalMoves[i] == move) return NORMAL;
    }
    return own;
}

// Struggle has no type in effect, and Hidden Power gets its own when it is used.
u8 PortRule_MoveTypeOf(u8 species, u8 move) {
    const u8 type = Move_GetType(move);
    u32 i;

    if (type != NORMAL || move == STRUGGLE || move == HIDDEN_POWER) return type;
    if (!RULE_IS(POKEMON_FAIRY, PIXILATE) || !Rules_ModeFollowsThem()) return type;
    for (i = 0; i < COUNT(kFairies); i++) {
        if (kFairies[i].species == species && kFairies[i].first == TYPE_FAIRY) return TYPE_FAIRY;
    }
    return type;
}
