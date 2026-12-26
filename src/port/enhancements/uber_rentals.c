// Uber rentals (uber_rentals.h): the rows added to the rental table when the team entry screen opens (fragment14).
// Compiled with the game code, for the rules' own check of a species and level.
#include <string.h>

#include "global.h"
#include "moves.h"
#include "../../game/src/71E10.h"

#include "cheats.h"
#include "enhancements/rental_table.h"
#include "enhancements/uber_rentals.h"

#define SPECIES_DRAGONITE 149

// The battle family is the high byte of the mode (BattleSetup_GetRulesForRoom): 0 and 1 are the Stadium cups, 2 is Free Battle, 3 the
// Gym Leader Castle and 6 vs Rival. The spec does not name the others.
static s32 HasUberRentals(u16 mode) {
    s32 family = mode >> 8;
    return family <= 3 || family == 6;
}

typedef struct UberRental {
    u8 species;
    u8 moves[4];
} UberRental;

static const UberRental kUbers[] = {
    { 150, { SHADOW_BALL, CONFUSION, TELEPORT, DISABLE } },       // Mewtwo
    { 151, { TRANSFORM, EGG_BOMB, TRI_ATTACK, SELFDESTRUCT } },   // Mew
    { 249, { GUST, SAFEGUARD, ICY_WIND, WHIRLPOOL } },            // Lugia
    { 250, { SLEEP_TALK, REST, GUST, CURSE } },                   // Ho-Oh
    { 251, { SOLARBEAM, CONFUSION, SWEET_SCENT, FUTURE_SIGHT } }, // Celebi
};

// The first row of `species` or, without one, of a later species (the game's tables are in species order)
static s32 FindRow(const u8* table, s32 species) {
    s32 i;
    for (i = 0; i < table[0]; i++) {
        if (table[RENTAL_ROWS + i * RENTAL_ROW_SIZE + RENTAL_SPECIES] >= species) {
            break;
        }
    }
    return i;
}

static s32 HasSpecies(const u8* table, s32 row, s32 species) {
    return row < table[0] && table[RENTAL_ROWS + row * RENTAL_ROW_SIZE + RENTAL_SPECIES] == species;
}

uint8_t* Port_UberRentals_Table(uint8_t* table, struct BattleRules* rules, uint16_t mode) {
    static u8 extended[RENTAL_TABLE_SIZE];
    u8 model[RENTAL_ROW_SIZE];
    s32 dragonite;
    u32 i;

    if (table == NULL || !Port_Enh_UberRentalsEnabled() || !HasUberRentals(mode)) {
        return table;
    }
    // The "Any Pokémon in the party" cheat: the five are in the list whatever the rules (the team entry screen still
    // checks them for a player without the cheat).
    if (Port_CheatPlayers(PORT_CHEAT_ANY_PARTY) != 0) {
        rules = NULL;
    }
    // Level, happiness, Stat Exp. and DVs are rental Dragonite's (rental Tyranitar has the same). The Little Cup's
    // table has neither, and its rules none of the five.
    dragonite = FindRow(table, SPECIES_DRAGONITE);
    if (!HasSpecies(table, dragonite, SPECIES_DRAGONITE) ||
        table[0] + sizeof(kUbers) / sizeof(kUbers[0]) > RENTAL_MAX_ROWS) {
        return table;
    }
    memcpy(model, table + RENTAL_ROWS + dragonite * RENTAL_ROW_SIZE, sizeof(model));
    memcpy(extended, table, RENTAL_ROWS + table[0] * RENTAL_ROW_SIZE);

    for (i = 0; i < sizeof(kUbers) / sizeof(kUbers[0]); i++) {
        const UberRental* uber = &kUbers[i];
        s32 at = FindRow(extended, uber->species);
        u8* row = extended + RENTAL_ROWS + at * RENTAL_ROW_SIZE;

        if (HasSpecies(extended, at, uber->species) ||
            !func_8007126C(rules, uber->species - 1, model[RENTAL_LEVEL])) {
            continue;
        }
        memmove(row + RENTAL_ROW_SIZE, row, (extended[0] - at) * RENTAL_ROW_SIZE);
        memcpy(row, model, RENTAL_ROW_SIZE);
        row[RENTAL_SPECIES] = uber->species;
        row[RENTAL_ITEM] = 0;
        memcpy(row + RENTAL_MOVES, uber->moves, sizeof(uber->moves));
        row[RENTAL_PP_UPS] = 0;
        extended[0]++;
    }
    return extended;
}
