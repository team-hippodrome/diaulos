// Hue choice (hippodrome-utils docs/specs/HUE_CHANGE.md), compiled with the game code. See hue_choice.c.
#ifndef DIAULOS_HUE_CHOICE_H
#define DIAULOS_HUE_CHOICE_H

#include <ultra64.h>

struct ControllerState;

// The hue to build `mon`'s model and icon with (a party record, the layout Model_ComputeNicknameColorVariant reads), `game_shift` being
// the game's own from its nickname. `species` is the one whose hue range applies: the record's own, or the target's
// for Transform (Model_ComputeNicknameColorForSpecies).
s16 Port_HueShift(const u8* mon, s32 species, s16 game_shift);
// The team entry screen's Pokémon card (fragment14 func_8130EC9C, its input state): L / R step the hue by 15°, the
// stick turns it smoothly, the D-pad's left / right by 1°, Z goes back to the game's own hue. 1 when the hue changed (the card then reloads the model).
s32 Port_HuePickerInput(const u8* mon, const struct ControllerState* cont);
// Called every frame the card takes input: while the hue choice is on, LZ is the card's (shiny) and not a second Z
// there (DiaulosPort.h Port_LZClaim), and the stick's left / right turn the hue rather than act as the D-pad
// (Port_StickClaim, the analog to digital enhancement).
void Port_HuePickerClaim(void);
// The hue bar along the bottom of the card's model picture (x, y, w, h: the picture, in the screen's coordinates).
void Port_HuePickerDraw(s32 x, s32 y, s32 w, s32 h, const u8* mon);

// Shiny (Stadium 2 only, HUE_CHANGE.md): LZ on the card turns a Pokémon shiny, or back. Where the game asks
// Pokemon_IsShinyDvs about a party record (DVs at +0x16), it asks Port_MonShiny instead; Port_ShinyOf takes the game's answer
// from elsewhere. Both are the game's own while the hue choice is off.
s32 Port_MonShiny(const u8* mon);
s32 Port_ShinyOf(const u8* mon, s32 game_shiny);
// The battle's presentation records (fragment79 sBattleSnapshotQueue) hold DVs only: Port_BattleRecordClear when a record is
// emptied, Port_BattleRecordSide when it takes a side's DVs from party row `row` (record -1: the record the screen
// reads, written there directly), Port_BattleRecordShown when record
// `record` is copied to the one the screen reads (-1: a record built there directly), and Port_BattleShiny(side, the
// game's answer from those DVs) where the battle asks.
void Port_BattleRecordClear(s32 record);
void Port_BattleRecordSide(s32 record, s32 side, const u8* row);
void Port_BattleRecordShown(s32 record);
s32 Port_BattleShiny(s32 side, s32 game_shiny);

#endif
