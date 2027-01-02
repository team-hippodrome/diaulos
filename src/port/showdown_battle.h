#ifndef SHOWDOWN_BATTLE_H
#define SHOWDOWN_BATTLE_H
// Battles decided by Pokémon Showdown's simulator (showdown_battle.cpp; docs/SHOWDOWN_BATTLES.md)

// One thing the end of a turn shows, in the order the simulator's Log has it (showdown_residual.c plays them)
enum {
    SHOWDOWN_RESIDUAL_WEATHER,         // value: 1 rain, 2 sun, 3 sandstorm goes on
    SHOWDOWN_RESIDUAL_WEATHER_END,
    SHOWDOWN_RESIDUAL_SANDSTORM,       // value: the HP side is left with
    SHOWDOWN_RESIDUAL_WRAP,            // value: HP
    SHOWDOWN_RESIDUAL_WRAP_END,
    SHOWDOWN_RESIDUAL_PERISH,          // value: the count
    SHOWDOWN_RESIDUAL_LEFTOVERS,       // value: HP
    SHOWDOWN_RESIDUAL_PP_BERRY,
    SHOWDOWN_RESIDUAL_THAW,
    SHOWDOWN_RESIDUAL_SAFEGUARD_END,
    SHOWDOWN_RESIDUAL_LIGHT_SCREEN_END,
    SHOWDOWN_RESIDUAL_REFLECT_END,
    SHOWDOWN_RESIDUAL_HP_BERRY,        // value: HP
    SHOWDOWN_RESIDUAL_STATUS_BERRY,
    SHOWDOWN_RESIDUAL_CONFUSION_BERRY,
    SHOWDOWN_RESIDUAL_DISABLE_END,
    SHOWDOWN_RESIDUAL_ENCORE_END,
};
typedef struct ShowdownResidual {
    int kind, side, value;
} ShowdownResidual;

#ifdef __cplusplus
extern "C" {
#endif
// Battle Debug's switch (Z) and PORT_SHOWDOWN_BATTLES=1
int Port_ShowdownBattle_Enabled(void);
void Port_ShowdownBattle_Toggle(void);
// Whether the simulator decides the battle being fought
int Port_ShowdownBattle_Active(void);
// Whether it decides those of the mode on the screen: Stadium 2's rules or a rules file's hold in them, not the player's
// battle rules (rules/battle.c)
int Port_ShowdownBattle_Decides(void);
// Battle_InitState with both teams loaded, before the leads are set up: a resumed battle's rows and active Pokémon
void Port_ShowdownBattle_LoadRows(void);
// Battle_InitState's end: a new battle starts in the simulator (seed: the battle's own)
void Port_ShowdownBattle_Start(unsigned seed);
// The engine is about to ask for commands (BattleThread_RequestTurnChoices): what it played is compared with the simulator's state,
// which then replaces it. 1 if that ended a move a side was locked into
int Port_ShowdownBattle_Settle(void);
// The commands are in: they go to the simulator, and its next Log steers what the engine plays next
void Port_ShowdownBattle_Chosen(void);
// What a rules file changes in the game's own tables while such a battle runs: the types the menus show and the COM
// thinks with. own: the game's value, or that of the
// battle rules (rules/port_rules.h), whose TYPE_FAIRY is the number for Fairy here too
int Port_ShowdownBattle_MoveType(int move, int own);
// The same for what else the game's move table (D_8009782A) has
enum { SHOWDOWN_MOVE_EFFECT, SHOWDOWN_MOVE_POWER, SHOWDOWN_MOVE_ACCURACY, SHOWDOWN_MOVE_PP, SHOWDOWN_MOVE_CHANCE };
int Port_ShowdownBattle_MoveData(int what, int move, int own);
int Port_ShowdownBattle_MaxPp(int move, int ppUps, int own);
// For the COM's judgment of a move. IsPhysical: since Gen 4 not by its type. SecondEffect: the game has one effect for a
// move, the rules can have two; -1 if there is no second. FailsOn: its status does nothing to a Pokémon of these types.
// PowerAgainst: Low Kick's goes by the target's weight. SelfdestructHalves: the target's Defense, until Gen 4
int Port_ShowdownBattle_IsPhysical(int move, int own);
int Port_ShowdownBattle_SecondEffect(int move);
int Port_ShowdownBattle_FailsOn(int move, int type1, int type2);
int Port_ShowdownBattle_PowerAgainst(int move, int species, int own);
int Port_ShowdownBattle_SelfdestructHalves(void);
int Port_ShowdownBattle_HiddenPowerType(int own);
int Port_ShowdownBattle_SpeciesType(int species, int second, int own);
int Port_ShowdownBattle_BaseStat(int species, int stat); // -1: the game's own
// A Pokémon or move the game does not have goes by a number of the game's that the battle has no other use for. Its name
// (null: the number is the game's own), and whether the Pokémon is shown as the Substitute's doll for want of a model
const char* Port_ShowdownBattle_SpeciesName(int species);
const char* Port_ShowdownBattle_MoveName(int move);
const char* Port_ShowdownBattle_MoveDescription(int move); // the same for what the move panels say; "": nothing is known
int Port_ShowdownBattle_NoModel(int species);
const char* Port_ShowdownBattle_ItemName(int item); // (a Mega Stone or Z-Crystal)
// A move that Taunt, a Choice item or the like forbids now, and the PP that the menu shows (HideDisabledPp)
int Port_ShowdownBattle_MoveBarred(int side, int slot);
int Port_ShowdownBattle_ShownPp(int side, int slot, int pp);
// The announcer's lines for a Pokemon sent out and for the move played now, which has the animation of `shown`. 0: none
int Port_ShowdownBattle_SendOutLine(int species);
int Port_ShowdownBattle_MoveLine(int shown);
int Port_ShowdownBattle_HasModLine(int shown); // whether that is a line of a mod's
const unsigned char* Port_ShowdownBattle_TypeChart(const unsigned char* own); // attacker, defender, times 10; ends with 0xFF
// The battle has other rules than the game's (PORT_SHOWDOWN_RULES): Run plays it from the simulator's events alone
// (showdown_player.cpp), in place of the engine's turn loop
int Port_ShowdownBattle_PlaysEvents(void);
void Port_ShowdownBattle_Run(void);
// The side's HP is about to become hp by a heal, drain, recoil or status: 1 or -1 to add when the simulator rounded it the
// other way, else 0
int Port_ShowdownBattle_RoundHp(int side, int hp);
// The end of the turn as the simulator had it: fills out[max] and returns how many
int Port_ShowdownBattle_ResidualEvents(ShowdownResidual* out, int max);
// Plays them (showdown_residual.c); 0 when the simulator does not decide this battle
int Port_ShowdownBattle_PlayResidual(void);
// The game declares the winner (0 1P, 1 2P, 2 a draw); the battle screen closes
void Port_ShowdownBattle_Won(int winner);
void Port_ShowdownBattle_End(void);
void Port_ShowdownBattle_AfterResults(void); // the results are off the screen: the borrowed numbers are the game's again
// What the simulator did cannot be shown: writes why into the suspend record and stops the program
void Port_ShowdownBattle_Gap(const char* what);

// The suspend record: Battle Debug's part of it (which battle; debug_battle.c)
typedef struct ShowdownBattleSetup {
    int code, gym, row, extra, round2, stage;
} ShowdownBattleSetup;
void Port_ShowdownBattle_SetSetup(const ShowdownBattleSetup* setup);
int Port_ShowdownBattle_HasSuspended(void);
// Reads the record and arms the resume: setup, and the battle block's first size bytes as they were at the start
int Port_ShowdownBattle_Resume(ShowdownBattleSetup* setup, unsigned char* block, int size);
#ifdef __cplusplus
}

#include <string>
#include <vector>

namespace ShowdownRules {
struct Rules;
}

// Custom cups (mod_cups.cpp): every battle is the simulator's, under the cup's rules file, which hold in its menus too
namespace ShowdownCup {
std::string Missing(); // why no cup can be played here; empty: nothing
// Loads the rules with the mods. The caller marks the numbers the game's own have and finds those of the rest, then Keep
// notes them: they stay the same until Release
ShowdownRules::Rules* Hold(const std::string& rulesFile, std::string& error);
void Keep();
// Between Hold and Release: what is not legal about each of the Pokémon ("sets" of showdown_legality.h, as JSON); nothing:
// it is legal. Throws std::runtime_error when they cannot be checked
std::vector<std::vector<std::string>> Check(const std::string& sets, bool strict);
// After Keep: the rules are there for the stand-ins only, among the game's own Pokémon, and a battle without one of them is
// the game's (mod_rentals.h)
void Share();
// Shared rules get other numbers: gives them back without any. The caller has them taken, then Keep
ShowdownRules::Rules* Renumber();
// Shared rules: while hidden, every number is the game's own
void Hide(bool hidden);
bool Hidden();
void Release();
// The cup's part of the suspend record, as JSON text. Suspended: that of the record on disk, empty if it is not a cup's
void SetRecord(const std::string& json);
std::string Suspended();
} // namespace ShowdownCup
#endif
#endif
