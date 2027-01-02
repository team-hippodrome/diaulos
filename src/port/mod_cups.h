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

int Port_ModCup_Begin(int cup, int resume); // 0: it cannot be played. resume: with the player's Pokémon of the suspend record
void Port_ModCup_End(void);
int Port_ModCup_Active(void);
const char* Port_ModCup_Arena(void); // the id of the arena mod its battles are in. null: the game's own stage
int Port_ModCup_Music(void); // the music of the battle's trainer (mod_music.h). 0: the game's own choice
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
// A Pokémon made of a row of the rental table: gives one out of a save file its nickname and PP Ups
void Port_ModCup_FinishRental(uint8_t* mon, const uint8_t* row);
const char* Port_ModCup_Text(int file, int entry);     // null: not the cup's
int Port_ModCup_TextCount(int file);                   // 0: not the cup's
int Port_ModCup_Silent(int group, int entry);          // the trainer has nothing to say at this moment of the battle
uint8_t* Port_ModCup_Picture(uint8_t* destination, int id, int index, int* handled);

// The player's own Pokémon for a cup, out of save files (cup_saves.cpp, docs/POKEMON_SAVES.md). Texts are the game's, and
// stay until the next call. Open: finds the saves the cup takes, and answers how many; Close forgets them
typedef struct CupSaveInfo {
    const char *game, *file;
    int mons, chosen;
} CupSaveInfo;
typedef struct CupSaveMonInfo {
    const char *name, *place, *details, *problem; // problem: empty when it can come along
    int box, level, chosen;
} CupSaveMonInfo;
#define CUP_SAVES_MOST 6 // Pokémon that can be brought
void Port_CupSaves_Init(void); // a save file can be dropped onto the window
int Port_CupSaves_Open(int cup);
void Port_CupSaves_Close(void);
void Port_CupSaves_Save(int save, CupSaveInfo* info);
void Port_CupSaves_Mon(int save, int mon, CupSaveMonInfo* info);
int Port_CupSaves_Toggle(int save, int mon); // 0: it cannot come along
int Port_CupSaves_Chosen(void);
const char* Port_CupSaves_Help(void); // how many can come, and at what level they battle
void Port_CupSaves_Bring(int cup); // the next Port_ModCup_Begin of this cup has those chosen

#ifdef __cplusplus
}

#include <array>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace ComWeights {
struct Settings;
}
namespace ShowdownRules {
struct Rules;
}

namespace ModCups {
// "music" of a cup's trainer or a select screen: the number of one of the game's songs, or an .ogg file in the folder (mod_music.h).
// Throws std::runtime_error
int ReadMusic(const nlohmann::json& music, const std::string& folder, const std::string& whose);

// What a Pokémon of the cup has that the game's rows do not hold
struct Extra {
    std::string ability;
    std::array<int, 6> ivs, evs; // hp atk def spa spd spe
    // Of one out of a save file
    std::string nature, nickname; // the simulator's name; in the game's text
    char gender = 0;              // 'M', 'F', 'N'; 0: its Attack DV tells
    std::array<int, 4> ppUps{};
    // Of a trainer's: whether it always comes, and how gladly it is brought (com_weights.h)
    bool ace = false;
    int bring = 128;
};
const Extra* ExtraOf(int side, const uint8_t* row); // null: not one of the cup's

// How the trainer on this side of the battle thinks (com_weights.h). null: it is not one of a cup's
const ComWeights::Settings* AiOf(int side);

// What a Pokémon out of a save file has to be to enter the cup ("limits"), by the simulator's ids
struct Limits {
    std::optional<std::set<std::string>> pokemon, moves; // none: all that the cup's rules have
    int minLevel = 0, maxLevel = 0;                      // 0: no level limits, it battles at the cup's level
    bool adjustLevels = false;                           // one outside them battles at the nearest level that is allowed
};

// "enforceLegality": what Showdown has to say yes to, for every Pokémon in the cup
enum class Legality {
    Off,
    On,    // it can learn its moves, in any game
    Strict // Showdown's team validator: moves, IVs, EVs, gender, color and the rest go together
};

// For cup_saves.cpp: a cup's level and limits, the saves it takes ("saves"; null: all), its rules while use runs ("" when done, else
// why not), and the Pokémon to bring, each written as a rental of cup.json with "nature", "nickname", "gender", "shiny"
// and "ppUps" beside
int LevelOf(int cup);
const Limits& LimitsOf(int cup);
Legality LegalityOf(int cup);
const std::vector<std::string>* SavesOf(int cup);
std::string WithRules(int cup, const std::function<void(const ShowdownRules::Rules&)>& use);
void Bring(int cup, const std::vector<std::string>& mons);
} // namespace ModCups
#endif
#endif
