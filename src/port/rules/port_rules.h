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

// damage.c
int32_t PortRule_ItemBoosts(int32_t item, int32_t type);
int32_t PortRule_RecoilTaken(int32_t opponents_left);

// moves.c
int32_t PortRule_BellyDrumLowHpStages(void); // how many stages Attack still rises

#ifdef __cplusplus
}
#endif
#endif
