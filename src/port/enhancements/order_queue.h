// Order queueing (hippodrome-utils docs/specs/ORDER_QUEUEING.md), compiled with the game code: the battle engine
// (fragment79) calls these hooks. See order_queue.c.
#ifndef DIAULOS_ORDER_QUEUE_H
#define DIAULOS_ORDER_QUEUE_H

#include <ultra64.h>

// A battle's UI loop starts (Battle_MainLoop): nothing queued, the window shut.
void Port_OrderQueueBattleBegin(void);
// Once per battle UI frame, after Battle_UpdatePhase: reads the queue's buttons while the turn plays out, drops orders
// that became illegal, starts entering a queued order when the side's command menu comes up.
void Port_OrderQueueFrame(void);
// The battle asks `side` for its action this frame (BattleSelection_UpdateAllSides, before the side's own menu input
// BattleSelection_UpdateHumanInput): enters the queued order through the game's own menu functions.
void Port_OrderQueueCommandFrame(u8 side);
// The queue's own menu `side` is in, or while a queued order is being entered the menu it goes to: Z takes the order
// back there (the combo button leaves Z alone then). PORT_QUEUE_MENU_NONE when neither.
#define PORT_QUEUE_MENU_NONE 0
#define PORT_QUEUE_MENU_MOVES 1
#define PORT_QUEUE_MENU_PARTY 2
s32 Port_OrderQueueMenu(s32 side);
// The queue window's HUD panels (BattlePanel records, 0x28 bytes each) for this frame; the battle HUD
// (BattleHud_Render) draws them after its own panels in each of its passes.
u8* Port_OrderQueuePanels(s32* count);
// Extra contents of a queue panel, drawn after the battle HUD's icon pass (BattleUi_DrawButtonIconsWidget) and text pass (BattleUi_DrawTextWidget)
// have drawn it.
void Port_OrderQueueDrawIcon(u8* panel);
void Port_OrderQueueDrawText(u8* panel);
// The opacity a window panel's text is drawn at this frame (it fades as the window opens and closes).
u8 Port_OrderQueueTextOpacity(const u8* panel);
// The HP and status a party list draws for party row `row` (the value it would draw passed in): a window panel shows
// the Pokémon out as the HUD shows it, since the engine is already at the end of the turn.
u16 Port_OrderQueuePartyHp(const u8* panel, s32 row, u16 hp);
u8 Port_OrderQueuePartyStatus(const u8* panel, s32 row, u8 status);

#endif
