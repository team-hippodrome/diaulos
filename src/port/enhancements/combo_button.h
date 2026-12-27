// Combo button (hippodrome-utils docs/specs/COMBO_BUTTON.md), compiled with the game code: the battle engine
// (fragment79) calls these hooks. See combo_button.c.
#ifndef DIAULOS_COMBO_BUTTON_H
#define DIAULOS_COMBO_BUTTON_H

#include <ultra64.h>

struct BattlePanel;

// Once per battle UI frame, after Port_OrderQueueFrame: says where each controller is (DiaulosPort.h Port_ComboContext).
void Port_ComboBattleFrame(void);
// The HUD panel whose button icons are drawn next (BattleUi_DrawButtonIconsWidget).
void Port_ComboIconPanel(const struct BattlePanel* panel);
// Draws the combo's glyph for button icon `icon` (texture file 0x1E) of that panel at (x, y) and returns 1; 0: draw the
// game's own icon.
s32 Port_ComboDrawIcon(s16 x, s16 y, u16 icon);

#endif
