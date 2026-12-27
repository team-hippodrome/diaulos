// The launcher's battle cheats (cheats.h) on the battle engine (cheats_battle.c), compiled with the game code: the
// engine (fragment79) calls these hooks. Each keeps the game's behaviour unless a cheat is on for that side.
#ifndef DIAULOS_CHEATS_BATTLE_H
#define DIAULOS_CHEATS_BATTLE_H

#include <stdint.h>

// Infinite HP: nonzero when the side takes no damage (the damage is then 0).
int32_t PortCheat_ShieldDamage(int32_t side, uint16_t damage);
// Infinite PP: nonzero when the side's move spends no PP.
int32_t PortCheat_KeepPp(int32_t side);
// Opponent never hits: nonzero when the hit check fails the user's move at the target.
int32_t PortCheat_ForceMiss(int32_t user, int32_t target);
// Your moves never miss: nonzero when the hit check skips the accuracy roll.
int32_t PortCheat_SureHit(int32_t user);
// Always your turn first: Battle_SelectTurnOrder's result, changed when a cheat says who acts first.
int32_t PortCheat_MoveOrder(int32_t order);
// Status always good: cures the side's active Pokémon (before its turn and before poison or burn hurt it).
void PortCheat_CureStatus(int32_t side);
// The presentation copies a battle record (BattleSnapshot_DequeueNext): the HUD shows a cure made in that record.
void PortCheat_RecordPresented(int32_t index);
// The battle's UI loop runs a frame.
void PortCheat_BattleFrame(void);
// A battle starts.
void PortCheat_BattleStart(void);
// Perfect stats / Opponent minimum stats: the battle stats of the Pokémon coming in on the side.
void PortCheat_InitStats(int32_t side);
// The debug menu's Move Debug (debug_move.c): its battle runs (the cheats above then work for both sides); L + R
// held together end it.
int Port_MoveDebug_Active(void);
int Port_MoveDebug_WantsExit(void);

#endif
