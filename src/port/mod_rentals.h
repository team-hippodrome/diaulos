#ifndef MOD_RENTALS_H
#define MOD_RENTALS_H
// The new Pokémon of the custom cups (mod_cups.h) as rentals beside the game's own (docs/CUP_MODS.md): an option for Free
// Battle or every rental screen, off by default (gEnhancements.ModRentals, PORT_MOD_RENTALS).
//
// The game keeps a species in a byte and its rental lists use nearly all numbers, so each of them takes the number of a
// Pokémon that is not in the list, or else of the weakest one that is, which then leaves the list. They keep their numbers
// while the mode is played. The rules of their cup count only for them, and only a battle with one of them is Showdown's.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { MOD_RENTALS_OFF, MOD_RENTALS_FREE_BATTLE, MOD_RENTALS_ALL };
int Port_Enh_ModRentalsMode(void);
void Port_Enh_SetModRentalsMode(int mode);

// The numbers something else on the screen or in the mode's battles goes by
typedef struct ModRentalsUse {
    uint8_t species[256], moves[256];
} ModRentalsUse;

// mod_rentals.c. setup: the entry screen's record (unk_D_8009DF70_24). own: the rental table it would show
uint8_t* Port_ModRentals_Table(uint8_t* own, void* setup);
int Port_ModRentals_OnTeam(void); // whether the player's team has one: "Suspend" would save its number only

// mod_cups.cpp. own with the new Pokémon, or own itself if there are none
uint8_t* Port_ModRentals_Fill(uint8_t* own, const ModRentalsUse* use);
void Port_ModRentals_End(void); // the mode is over: the numbers are the game's again
int Port_ModRentals_Is(int species);
uint8_t Port_ModRentals_NameRank(uint8_t species); // the place in the rental list's A to Z

#ifdef __cplusplus
}
#endif
#endif
