// Easy rentals: every rental Pokémon knows good moves. Only the moves change: levels, happiness, Stat Exp., DVs and items
// stay the table's own. gEnhancements.EasyRentals, OFF by default (PORT_EASY_RENTALS=0/1 overrides it).
#ifndef DIAULOS_EASY_RENTALS_H
#define DIAULOS_EASY_RENTALS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int Port_Enh_EasyRentalsEnabled(void);
void Port_Enh_SetEasyRentalsEnabled(int on);

// A copy of the rental table (rental_table.h) with the good moves; `table` itself when the option is off. Call it after
// Port_UberRentals_Table, so the uber rentals get theirs too, and before Port_Gags_RentalTable: the Missingno Rental
// keeps its own moves.
uint8_t* Port_EasyRentals_Table(uint8_t* table);

#ifdef __cplusplus
}
#endif

#endif // DIAULOS_EASY_RENTALS_H
