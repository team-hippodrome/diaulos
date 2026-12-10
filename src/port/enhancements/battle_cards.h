// The summary bars' cards, speed estimates and trainer memory in battle (battle_cards.c), compiled with the game code:
// the battle engine (fragment79) calls these hooks.
#ifndef DIAULOS_BATTLE_CARDS_H
#define DIAULOS_BATTLE_CARDS_H

#include <stdint.h>

#include <hippodrome/trainer_memory.h>

// The battle's UI loop starts (func_8413D37C) / runs a frame (after Battle_UpdatePhase) / has ended.
void Port_EnhBattleBegin(void);
void Port_EnhBattleFrame(void);
void Port_EnhBattleEnd(void);
// The frame's display list is about to be sent (before func_80008648): the cards' 3D models are drawn.
void Port_EnhBattleDraw(void);
// enhancements.h: the battle's display list room for the cards' models.
int Port_Enh_BattleDisplayListRoom(void);
// The engine compares the two sides' Speed to order the turn (func_8413207C: same priority, no Quick Claw).
void Port_EnhSpeedCompared(void);
// The engine has ordered the turn (Battle_SelectTurnOrder's result: 1 side 0 first, 2 side 1 first, 3-5 switches).
void Port_EnhTurnOrder(int order);
// The engine writes "<user> used <move>!" about `side`'s Pokémon into battle record `record` (index in D_84195280;
// BattleMove_AnnounceUse), or starts record `record` afresh (move 0).
void Port_EnhMoveAnnounced(int record, int side, int move);
// The presentation copies battle record `record` to D_84199D80 (func_841358B0): its message comes up on screen.
void Port_EnhRecordPresented(int record);
// "<user> used <move>!" starts on screen (func_841125F4 set 2).
void Port_EnhMovePresented(int side, int move);
// A battle message (text file 16 entry `textId`, formatted as `line`) about `side`'s Pokémon comes up on screen
// (func_841374D0): the ones naming a held item reveal it.
void Port_EnhBattleText(int side, int textId, const char* line);
// The HUD shows `side`'s party row `row` sent out (a BattleSnapshot side change of kind 4).
void Port_EnhSentOut(int side, int row);

// The battle order screen (fragment12) draws a frame (before func_80008648) / has ended.
void Port_EnhOrderSelectFrame(void);
void Port_EnhOrderSelectEnd(void);

// The trainer memory key of the cup's / castle room's trainer number `trainer` (< 0: the one of this battle, D_8009DF70
// unk_12); 0 for a mode without memory.
int32_t PortEnh_TmKey(hu_tm_key* key, int32_t trainer);
// A GSC type id (the move data's) as hippodrome-utils' hu_type.
uint8_t PortEnh_HuType(uint8_t type);

// The trainer memory screen (memory_screen.c): the "Choose from which entry?" dialog (func_8131058C) runs a frame with
// controller `pad`. Nonzero when the memory screen took this frame's buttons.
int32_t Port_EnhEntryDialogFrame(int32_t pad);

#endif
