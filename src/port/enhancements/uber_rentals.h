// Uber rentals (hippodrome-utils docs/specs/game_specific/2/UBER_RENTALS.md): Mewtwo, Mew, Lugia, Ho-Oh and Celebi as
// rentals with poor moves. gEnhancements.UberRentals, OFF by default (PORT_UBER_RENTALS=0/1 overrides it).
#ifndef DIAULOS_UBER_RENTALS_H
#define DIAULOS_UBER_RENTALS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int Port_Enh_UberRentalsEnabled(void);
void Port_Enh_SetUberRentalsEnabled(int on);

struct BattleRules;
// The rental table (rental_table.h) of battle mode `mode` with the five added in species order, in the Stadium cups,
// Free Battle, vs Rival and the Gym Leader Castle, where `rules` allow them. One the table already has (Mew and Celebi
// in Prime Cup round 2; vs Rival has the round 1 table in both rounds) keeps its own row. `table` itself when nothing
// is added.
uint8_t* Port_UberRentals_Table(uint8_t* table, struct BattleRules* rules, uint16_t mode);

#ifdef __cplusplus
}
#endif

#endif // DIAULOS_UBER_RENTALS_H
