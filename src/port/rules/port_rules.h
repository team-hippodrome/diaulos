// The battle rules' hooks: what the battle engine asks where the games disagree (rules.json lists every such question).
// One function per question, in a .c file beside this one. The engine calls each in one line marked "PORT:" and, where a
// rule has a value of the game's own, passes it in and gets it back while the rule is on this game's answer.
//
// How to add one: write the rule or option into rules.json, run tools/gen_rules.py (it says how that file works), write
// the function here. A function asks for the answer to its question (RULE_IS), never for a game: two games may agree on
// one question and not on the next. tools/check_rules.py holds all of this to it. Stadion's design.
//
// The computer opponent: its damage estimates follow the rules (types, power, stats, items), because they share the
// functions they work with. Its strategies do not: some trainers are a bit foolish on purpose (bike's decision).
#ifndef PORT_RULES_H
#define PORT_RULES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// rules.cpp. Outside a battle the answers are the player's too, for the computer's choice of its party before one.
int Port_RuleAnswer(int rule);
void Port_Rules_KeepOwn(int keep); // the running battle keeps this game's own rules
void Port_Rules_Log(void);

// battle.c
void PortRule_BattleBegins(void); // Battle_InitState: which battles keep this game's own rules
void PortRule_BattleEnds(void);
int32_t PortRule_ExploderLoses(int32_t effect); // both last Pokémon fainted; effect: of the move that did it

// status.c
uint8_t PortRule_SleepCounter(uint8_t own); // for the status byte: one more than the turns that are lost
void PortRule_StatWorkedOut(uint16_t* modified, int32_t stat, int32_t status); // from its stage. stat: 0 Attack, 2 Speed
int32_t PortRule_CutsStay(void);
uint8_t PortRule_ThawChance(uint8_t own); // of 256, at the end of each turn
int32_t PortRule_StatusMatchup(int32_t matchup); // times ten, of the move that burns, freezes...; 0: the status fails
int32_t PortRule_ToxicShift(int32_t own); // the damage grows by the full HP >> this

// damage.c
int32_t PortRule_ItemBoosts(int32_t item, int32_t type);
int32_t PortRule_ItemBoost(int32_t own); // in percent
int32_t PortRule_RecoilTaken(int32_t opponents_left);
uint8_t PortRule_CriticalChance(uint8_t own, uint8_t species, int32_t focus, int32_t high, int32_t item); // of 256
int32_t PortRule_CriticalDoublesDamage(void);
int32_t PortRule_CriticalLevel(int32_t level, int32_t critical);
int32_t PortRule_CriticalIgnoresAll(void);
int32_t PortRule_AccuracyAt(int32_t own, int32_t accuracy, int32_t index); // index: 0 for a stage of -6, 12 for +6
int32_t PortRule_SureMovesMiss(void);

// types.c
uint8_t* PortRule_TypeChart(uint8_t* own); // attacker, defender, times ten; ends with 0xFF
uint8_t PortRule_SpeciesType(uint8_t own, uint8_t species, int32_t second);
uint8_t PortRule_MoveType(uint8_t own, uint8_t move);

// moves.c
int32_t PortRule_BellyDrumLowHpStages(void); // how many stages Attack still rises
uint8_t PortRule_Priority(uint8_t own, uint8_t move); // 0 last, 1, 2, 3 first
uint8_t PortRule_ProtectChance(uint8_t used_in_a_row); // of 255
void PortRule_ScreensLeave(int32_t side); // its Pokémon has left
int32_t PortRule_ScreensRunOut(void);
void PortRule_HazeClears(int32_t user, int32_t target);
int32_t PortRule_CurseCurses(int32_t by_type); // by_type: the user is a Ghost
int32_t PortRule_CurseCostShift(void); // the full HP >> this
int32_t PortRule_RageRaisesAttack(int32_t hit_side); // 1: it did, in place of the counter
// Wrap and the like. The target's block holds the turns left and the move.
uint8_t PortRule_TrapTurns(uint8_t own);
int32_t PortRule_TrapHurts(void);
int32_t PortRule_TrapKeepsIn(int32_t turns_left);
int32_t PortRule_TrapHolds(int32_t side); // it loses its turn
int32_t PortRule_TrapGoesOn(int32_t user, int32_t effect); // the user hits again
void PortRule_TrapEnds(int32_t user); // the user could not act
int32_t PortRule_UserLockedIn(int32_t side); // by such a move or by Rage: no order this turn
int32_t PortRule_RageLocksIn(void);
// Sandstorm. turns: what the engine counts; without an end it says whom it hurts.
int32_t PortRule_SandstormAgain(int32_t turns, int32_t user); // it has a use although one is blowing
uint8_t PortRule_SandstormTurns(int32_t blowing, int32_t turns, int32_t user);
uint8_t PortRule_WeatherTurnPasses(int32_t weather, int32_t turns);
int32_t PortRule_SandstormHurts(int32_t own, int32_t turns, int32_t side); // own: its type is not safe

#ifdef __cplusplus
}
#endif
#endif
