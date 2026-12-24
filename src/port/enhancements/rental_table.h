// A file of the game's rental archive (func_80071B20), for the enhancements that add rentals to it: a count, padding to
// RENTAL_ROWS, then the rows, big-endian as in the ROM.
#ifndef DIAULOS_RENTAL_TABLE_H
#define DIAULOS_RENTAL_TABLE_H

#define RENTAL_ROWS 4
#define RENTAL_ROW_SIZE 0x18
#define RENTAL_LEVEL 0 // in a row; happiness is at 9, Stat Exp. from 0xA and the DVs at 0x14
#define RENTAL_SPECIES 1
#define RENTAL_ITEM 2
#define RENTAL_MOVES 4
#define RENTAL_PP_UPS 8
#define RENTAL_MAX_ROWS 254 // what a row of the rental list holds (Fragment14RentalRow)
#define RENTAL_TABLE_SIZE (RENTAL_ROWS + RENTAL_MAX_ROWS * RENTAL_ROW_SIZE)

#endif // DIAULOS_RENTAL_TABLE_H
