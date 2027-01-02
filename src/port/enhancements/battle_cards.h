// The summary bars' cards, speed estimates and trainer memory in battle (battle_cards.c), compiled with the game code:
// the battle engine (fragment79) calls these hooks.
#ifndef DIAULOS_BATTLE_CARDS_H
#define DIAULOS_BATTLE_CARDS_H

#include <stdint.h>

#include <hippodrome/trainer_memory.h>

// The battle's UI loop starts (Battle_MainLoop) / runs a frame (after Battle_UpdatePhase) / has ended.
void Port_EnhBattleBegin(void);
void Port_EnhBattleFrame(void);
void Port_EnhBattleEnd(void);
// The frame's display list is about to be sent (before BgStage_AdvanceFrame): the cards' 3D models are drawn.
void Port_EnhBattleDraw(void);
// enhancements.h: the battle's display list room for the cards' models.
int Port_Enh_BattleDisplayListRoom(void);
// The engine compares the two sides' Speed to order the turn (Battle_CompareSpeedOrder: same priority, no Quick Claw).
void Port_EnhSpeedCompared(void);
// The engine has ordered the turn (Battle_SelectTurnOrder's result: 1 side 0 first, 2 side 1 first, 3-5 switches).
void Port_EnhTurnOrder(int order);
// The engine writes "<user> used <move>!" about `side`'s Pokémon into battle record `record` (index in sBattleSnapshotQueue;
// BattleMove_AnnounceUse), or starts record `record` afresh (move 0).
void Port_EnhMoveAnnounced(int record, int side, int move);
// The engine writes a BEAT UP strike by `side`'s party row `row` ("<Pokémon>'s attack!") into battle record `record`
// (BattleCommand_BeatUp).
void Port_EnhBeatUpStrike(int record, int side, int row);
// The presentation copies battle record `record` to sActiveSnapshot (BattleSnapshot_DequeueNext): its message comes up on screen.
void Port_EnhRecordPresented(int record);
// "<user> used <move>!" starts on screen (BattleAnim_SetActorCallbackSet set 2).
void Port_EnhMovePresented(int side, int move);
// The engine's accuracy roll: `attacker`'s move of 100% accuracy, sure to hit after both sides' accuracy and evasion
// stages, missed `target`, whose held `item` (Bright Powder, the only cut left) did it (BattleMove_CheckHitAccuracy).
void Port_EnhSureHitMissed(int attacker, int target, int item);
// The engine's King's Rock roll (command 0x44) made `target` flinch from `attacker`'s move, its held `item` being King's
// Rock; `ownFlinchChance` when the move can also flinch on its own (then nothing can be worked out).
void Port_EnhKingsRockFlinch(int attacker, int target, int item, int ownFlinchChance);
// A battle message (text file 16 entry `textId`, formatted as `line`) about `side`'s Pokémon comes up on screen
// (BattleAnnouncer_FlushTextBlock): the ones naming a held item reveal it.
void Port_EnhBattleText(int side, int textId, const char* line);
// The HUD shows `side`'s party row `row` sent out (a BattleSnapshot side change of kind 4).
void Port_EnhSentOut(int side, int row);
// The party row the HUD shows for `side` (the send-out last shown, a BattleSnapshot side change of kind 4); -1 none yet.
int32_t Port_EnhShownRow(int32_t side);
// Party row `row` of `side` as the screen last showed it, while the engine has already sent it out ahead of the HUD
// (across a switch the engine works out the whole turn first: end-of-turn burn or poison damage, Spikes, a status).
// Nonzero, with its HP and GB status bits, while that holds; 0 when the party row itself is what the screen shows.
int32_t Port_EnhHeldPartyRow(int32_t side, int32_t row, uint16_t* hp, uint8_t* status);

// The battle order screen (fragment12) draws a frame (before BgStage_AdvanceFrame) / has ended.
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
// The same on the rental list that follows it (func_8130A044, BETTER_RENTAL_NAVIGATION.md), where only C-Left opens it.
// `input`: the list takes buttons this frame, so it can open. `hint`: show the hint.
int32_t Port_EnhRentalListFrame(int32_t pad, int32_t input, int32_t hint);

#endif
