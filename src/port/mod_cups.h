#ifndef MOD_CUPS_H
#define MOD_CUPS_H
// Custom cups (docs/CUP_MODS.md): a mod folder with a cup.json, which names rentals and trainers made of the game's Pokémon
// and those of the loaded mods. mod_cups.cpp reads them and serves a cup being played as the game's own tables and texts,
// mod_cup_game.c has the Custom Cups menu and plays the cup.
#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>

int Port_ModCups_Count(void);
// What the menu shows, in the game's text. problem: empty when the cup can be played
typedef struct ModCupInfo {
    const char *name, *description, *problem;
    int level, trainers, rentals, cleared;
} ModCupInfo;
void Port_ModCups_Info(int cup, ModCupInfo* info);
void Port_ModCups_Run(void); // the menu, and the cups played from it

// The main menu's C-Left: Request notes it, Take answers whether it was pressed, once
void Port_ModCups_Request(void);
int Port_ModCups_Take(void);

const char* Port_GameTextWrapped(const char* utf8, int width); // as game text, in lines; until the next call

int Port_ModCup_Begin(int cup); // 0: it cannot be played
void Port_ModCup_End(void);
int Port_ModCup_Active(void);
const char* Port_ModCup_Arena(void); // the id of the arena mod its battles are in. null: the game's own stage
int Port_ModCup_Trainers(void);
void Port_ModCup_SetBattle(int battle); // the trainer whose team is on the other side
void Port_ModCup_Cleared(void);
// For the suspend record: how the cup stands before its battle `battle`. Suspended: the cup the record on disk is of, or
// -1. Standing: reads it back once that cup has begun; 0 if it does not fit
void Port_ModCup_Note(int battle, const uint8_t* standing, int size);
int Port_ModCups_Suspended(void);
int Port_ModCup_Standing(uint8_t* standing, int size);

// A cup being played, where the game asks for its own data
#define MOD_CUP_MODE 0x10   // the cups' family of modes, with rules of its own (as the game's Event Battle rules)
#define MOD_CUP_TABLE 0x90  // battle-prep table: past the game's 72 and the port's own
#define MOD_CUP_MAX_TRAINERS 8
uint8_t* Port_ModCup_Table(void);                      // battle-prep rows. A table of main_pool_alloc's
uint8_t* Port_ModCup_RentalTable(uint8_t* own);        // own unless a cup is played
uint8_t Port_ModCup_NameRank(uint8_t species);          // the place of a rental's name in the rental screen's A to Z
const char* Port_ModCup_Name(void);                    // null unless a cup is played
int Port_ModCup_Level(void);
const char* Port_ModCup_Text(int file, int entry);     // null: not the cup's
int Port_ModCup_TextCount(int file);                   // 0: not the cup's
int Port_ModCup_Silent(int group, int entry);          // the trainer has nothing to say at this moment of the battle
uint8_t* Port_ModCup_Picture(uint8_t* destination, int id, int index, int* handled);

#ifdef __cplusplus
}

#include <array>
#include <string>

namespace ModCups {
// What a Pokémon of the cup has that the game's rows do not hold
struct Extra {
    std::string ability;
    std::array<int, 6> ivs, evs; // hp atk def spa spd spe
};
const Extra* ExtraOf(int side, const uint8_t* row); // null: not one of the cup's
} // namespace ModCups
#endif
#endif
