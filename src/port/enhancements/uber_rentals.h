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
// Free Battle and the Gym Leader Castle, where `rules` allow them. One the table already has (Mew and Celebi in Prime
// Cup round 2) keeps its own row. `table` itself when nothing is added.
uint8_t* Port_UberRentals_Table(uint8_t* table, struct BattleRules* rules, uint16_t mode);
// 1 when party row `row` (0x58 bytes) is one of these rentals and `move` is in its set. The illegal-move check behind the
// pink trainer name asks: Lugia learns Future Sight at level 99, and the castle's rentals are level 50. The setting does
// not matter, since a saved team keeps its rentals after it is turned off.
int32_t Port_UberRentals_IsRentalMove(const uint8_t* row, int32_t move);

#ifdef __cplusplus
}
#endif

#endif // DIAULOS_UBER_RENTALS_H
