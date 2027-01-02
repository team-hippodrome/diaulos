// The suspended battle that a changed Game Boy save leaves behind. Compiled with the game code.
//
// When another program changes a linked Game Boy save while the game runs, the game stops at the Transfer Pak error
// screen (src/port/transfer_pak.cpp, Port_GbSaveDisturbed), and the run being played would be lost. Before that
// screen, the game's own suspend data is written, as by the result menu's "Suspend": the main menu offers the run
// again after a restart, from the start of the battle (the record has no place for a battle's turns).
//
// Only what that menu can suspend is: the Stadium cups and the Gym Leader Castle, whose drivers (Game_State08_Stadium,
// Game_State09_GymLeaderCastle) call the hooks here. Like that menu, a run with a custom cup's Pokémon on the team is
// left out: the save would hold only the number it has borrowed (src/port/mod_rentals.h). The custom cups keep their
// own record (src/port/mod_cup_game.c).
#include <stdio.h>

#include "global.h"
#include "6AA80.h"
#include "517E0.h"
#include "DiaulosPort.h"
#include "mod_rentals.h"

// 517E0.c; 517E0.h does not have them
extern s32 Save_EnsureBankLoaded(s32 bank);
extern s32 Save_FlushBank(s32 bank);

// Both drivers' states
#define STATE_PREP 4   // the battle's intro
#define STATE_ORDER 5  // the team order
#define STATE_BATTLE 6
#define STATE_RESULT 8 // the result screen and its menu

// The battle prep block's fields (BattleSetup_BuildPrepArgs)
#define PREP_RESULT 7        // u8: 0 and 4 a win (func_826058CC)
#define PREP_BATTLE_COUNT 0x8A // s16
#define PREP_CONTINUES 0x8C  // s16: the result screen adds the one a perfect win earns, its menu takes the one spent

typedef enum SuspendPoint {
    SUSPEND_NONE,   // no run, or one that is over
    SUSPEND_BATTLE, // the battle setup's battle is next or being fought
    SUSPEND_WON,    // it was won: the next one is suspended
    SUSPEND_LOST,   // it was lost: suspending spends a continue, as in the menu
} SuspendPoint;

static SuspendPoint sPoint;
static s32 sContinues; // left when the battle was lost

static s16 PrepField(const u8* prep, s32 offset) {
    return *(const s16*)(prep + offset);
}

void Port_SuspendRunState(int state) {
    switch (state) {
        case STATE_PREP:
            sPoint = SUSPEND_BATTLE;
            break;
        case STATE_ORDER:
        case STATE_BATTLE:
        case STATE_RESULT:
            break;
        default: // the cup list, the castle's map, team entry, the victory scenes
            sPoint = SUSPEND_NONE;
            break;
    }
}

void Port_SuspendBattleResult(const u8* prep) {
    sContinues = PrepField(prep, PREP_CONTINUES);
    if (prep[PREP_RESULT] == 0 || prep[PREP_RESULT] == 4) {
        sPoint = BattleSetup_IsFinalBattle() ? SUSPEND_NONE : SUSPEND_WON;
    } else {
        sPoint = (sContinues > 0) ? SUSPEND_LOST : SUSPEND_NONE;
    }
}

static s32 HasTeam(void) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (*(const u8*)&D_8009DF70->unk_24->unk_000[0][i] != 0) {
            return 1;
        }
    }
    return 0; // the Challenge Cup's first intro: no team is rolled yet, so there is no run to keep
}

void Port_SuspendForChangedSave(int port) {
    const SuspendPoint point = sPoint;
    const u8* prep;
    s32 continues;

    sPoint = SUSPEND_NONE;
    if (!Port_GbSaveDisturbed(port) || point == SUSPEND_NONE || D_8009DF70 == NULL || !HasTeam() ||
        Port_ModRentals_OnTeam()) {
        return;
    }
    prep = (const u8*)D_8009DF70->unk_2C;
    if (point == SUSPEND_BATTLE) {
        continues = D_8009DF70->unk_18;
        if (PrepField(prep, PREP_BATTLE_COUNT) > 0) { // the first intro has it before the driver stores it
            BattleSetup_SetBattleCount(PrepField(prep, PREP_BATTLE_COUNT));
        }
    } else {
        continues = (point == SUSPEND_LOST) ? sContinues - 1 : PrepField(prep, PREP_CONTINUES);
    }
    if (!Save_EnsureBankLoaded(3)) {
        fprintf(stderr, "[gbpak] run not suspended: no memory for the save\n");
        return;
    }
    BattleSetup_SaveSuspendData(point == SUSPEND_WON, continues);
    Save_FlushBank(3);
    fprintf(stderr, "[gbpak] run suspended: mode 0x%x, room %d, battle %d, %d continue(s)\n", D_8009DF70->unk_00,
            D_8009DF70->unk_02, D_8009DF70->unk_12 + (point == SUSPEND_WON) + 1, (int)continues);
}
