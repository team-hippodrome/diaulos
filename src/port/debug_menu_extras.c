// The debug menu's rows the port adds after the ROM's 16 (fragment 68 draws them in its second column; the driver,
// Game_State11_DebugMenu in 65820.c, runs choice 17 + index). One line per row: its name's translation/port.csv row
// (drawn in the current text language; a name with no row is drawn as written), and the function that runs it (called
// with the debug menu's own fragment unloaded, as the ROM's tools are).
#include "DiaulosPort.h"
#include "language_rom.h"

extern void Port_BattleDebug_Run(void); // debug_battle.c
extern void Port_MoveDebug_Run(void);   // debug_move.c
extern void Port_CreditsDebug_Run(void); // debug_credits.c
extern void Port_OptionsDebug_Run(void); // debug_options.c

typedef struct DebugMenuExtra {
    const char* name; // port.csv id
    void (*run)(void);
} DebugMenuExtra;

static const DebugMenuExtra sExtras[] = {
    { "DEBUG_MENU_BATTLE_DEBUG", Port_BattleDebug_Run },
    { "DEBUG_MENU_MOVE_DEBUG", Port_MoveDebug_Run },
    { "DEBUG_MENU_CREDITS", Port_CreditsDebug_Run },
    { "DEBUG_MENU_OPTIONS", Port_OptionsDebug_Run },
};

#define EXTRA_COUNT ((int)(sizeof(sExtras) / sizeof(sExtras[0])))

int Port_DebugMenu_ExtraCount(void) {
    return EXTRA_COUNT;
}

const char* Port_DebugMenu_ExtraName(int index) {
    return index >= 0 && index < EXTRA_COUNT ? Port_GameTextString(sExtras[index].name) : "";
}

void Port_DebugMenu_RunExtra(int index) {
    if (index >= 0 && index < EXTRA_COUNT) {
        sExtras[index].run();
    }
}
