// Hue choice (hippodrome-utils docs/specs/HUE_CHANGE.md), compiled with the game code. See hue_choice.c.
#ifndef DIAULOS_HUE_CHOICE_H
#define DIAULOS_HUE_CHOICE_H

#include <ultra64.h>

struct ControllerState;

// The hue to build `mon`'s model and icon with (a party record, the layout func_8003F5AC reads), `game_shift` being
// the game's own from its nickname. `species` is the one whose hue range applies: the record's own, or the target's
// for Transform (func_8003F6E0).
s16 Port_HueShift(const u8* mon, s32 species, s16 game_shift);
// The team entry screen's Pokémon card (fragment14 func_8130EC9C, its input state): L / R step the hue by 15°, the
// stick turns it smoothly, Z goes back to the game's own hue. 1 when the hue changed (the card then reloads the model).
s32 Port_HuePickerInput(const u8* mon, const struct ControllerState* cont);
// The hue bar along the bottom of the card's model picture (x, y, w, h: the picture, in the screen's coordinates).
void Port_HuePickerDraw(s32 x, s32 y, s32 w, s32 h, const u8* mon);

#endif
