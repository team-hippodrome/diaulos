// Uber rentals (uber_rentals.h): the rows added to the rental table when the team entry screen opens (fragment14).
// Compiled with the game code, for the rules' own check of a species and level.
#include <string.h>

#include "global.h"
#include "moves.h"
#include "../../game/src/71E10.h"

#include "enhancements/rental_table.h"
#include "enhancements/uber_rentals.h"

#define SPECIES_DRAGONITE 149

// The battle family is the high byte of the mode (func_8006A600): 0 and 1 the Stadium cups, 2 Free Battle, 3 the castle
#define FAMILY_CASTLE 3

#define PARTY_FLAGS 0x1E // in a party row; its species is at 0
#define PARTY_FLAG_RENTAL 4

typedef struct UberRental {
    u8 species;
    u8 moves[4];
} UberRental;

static const UberRental kUbers[] = {
    { 150, { SHADOW_BALL, CONFUSION, TELEPORT, DISABLE } },       // Mewtwo
    { 151, { TRANSFORM, EGG_BOMB, TRI_ATTACK, SELFDESTRUCT } },   // Mew
    { 249, { GUST, FUTURE_SIGHT, ICY_WIND, WHIRLPOOL } },         // Lugia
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

    if (table == NULL || !Port_Enh_UberRentalsEnabled() || (mode >> 8) > FAMILY_CASTLE) {
        return table;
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

int32_t Port_UberRentals_IsRentalMove(const uint8_t* row, int32_t move) {
    u32 i;

    if (!(row[PARTY_FLAGS] & PARTY_FLAG_RENTAL)) {
        return 0;
    }
    for (i = 0; i < sizeof(kUbers) / sizeof(kUbers[0]); i++) {
        if (kUbers[i].species == row[0]) {
            return memchr(kUbers[i].moves, move, sizeof(kUbers[i].moves)) != NULL;
        }
    }
    return 0;
}
