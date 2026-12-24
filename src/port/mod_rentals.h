#ifndef MOD_RENTALS_H
#define MOD_RENTALS_H
// The new Pokémon of the custom cups (mod_cups.h) as rentals beside the game's own (docs/CUP_MODS.md): an option for Free
// Battle or every rental screen, off by default (gEnhancements.ModRentals, PORT_MOD_RENTALS).
//
// They stand beside every Pokémon of the game, whose species is a byte with nearly all numbers used:
// - On the entry screen a record of theirs has MOD_RENTAL_FLAG, and its numbers are the mods' own: 151 with the flag is a
//   mod's Pokémon, without it Mew. What the game looks up by number is the game's, but for the mods' while
//   Port_ModRentals_Show(1) holds.
// - When the teams stand (Port_ModRentals_Leave), those on them take numbers that nobody else in the mode's battles has, and
//   those hold until the entry screen comes back or the mode ends.
// The rules of their cup count only for them, and only a battle with one of them is Showdown's.
#include <stdint.h>

#define MOD_RENTAL_FLAG 0x40     // in a Pokémon record's flags (0x1E)
#define MOD_RENTAL_SPECIES 0x100 // in the rental list's sort orders
#define MOD_RENTAL_ROWS 512      // the rental list's longest

#ifdef __cplusplus
extern "C" {
#endif

enum { MOD_RENTALS_OFF, MOD_RENTALS_FREE_BATTLE, MOD_RENTALS_ALL };
int Port_Enh_ModRentalsMode(void);
void Port_Enh_SetModRentalsMode(int mode);

// The numbers the trainers' teams go by
typedef struct ModRentalsUse {
    uint8_t species[256], moves[256];
} ModRentalsUse;

// mod_rentals.c. setup: the entry screen's record (unk_D_8009DF70_24). own: the rental table it shows, or one without the
// Missingno Rental, which the simulator does not have
uint8_t* Port_ModRentals_Table(uint8_t* own, void* setup);
void Port_ModRentals_Leave(void* setup);
int Port_ModRentals_OnTeam(void); // whether the player's team has one: "Suspend" would save its number only

// mod_cups.cpp. mons: the teams' records, count of them, stride bytes apart
uint8_t* Port_ModRentals_Open(uint8_t* own, uint8_t* mons, int count, int stride);
void Port_ModRentals_Close(uint8_t* mons, int count, int stride, const ModRentalsUse* trainers);
int Port_ModRentals_Count(void);              // how many follow the rental table's own
uint8_t* Port_ModRentals_Row(int index);      // one's row, as the table's
void Port_ModRentals_Show(int shown);         // on the entry screen: whether the numbers are the mods'
int Port_ModRentals_Number(const uint8_t* mon); // the Pokédex number to show: theirs follow the game's
void Port_ModRentals_End(void); // the mode is over: the numbers are the game's again
int Port_ModRentals_Is(int species); // whether the number is a mod's now
uint8_t Port_ModRentals_NameRank(uint8_t species); // of a mod's number: the place in the rental list's A to Z

#ifdef __cplusplus
}
#endif
#endif
