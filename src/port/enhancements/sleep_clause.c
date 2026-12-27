// Sleep Clause ignores Rest (hippodrome-utils docs/specs/SLEEP_CLAUSE_IGNORES_REST.md). Compiled with
// the game code. Stadium 2's Sleep Clause makes a sleep move fail while any Pokémon of the target's team with HP left
// is asleep (BattleEffect_ApplySleep: BattleParty_HasAliveMonWithStatus(target, 7)), even one that put itself to sleep with Rest. The COM's
// move scoring skips sleep moves on the same test (BattlePlan_ScoreSleep: BattleCom_TeamHasAliveStatusMask(target, 7)). With the option on
// (gEnhancements.SleepClauseIgnoresRest, on by default) a Pokémon asleep from its own Rest does not count, as in
// Showdown's Sleep Clause Mod.
//
// The party row's status byte (+0x24, sleep turns in bits 0-2) does not say where the sleep came from, so the port
// keeps one flag per party row: set when Rest puts the row to sleep (BattleEffect_ApplyRecoveryOrRest), cleared when a sleep move does
// (BattleEffect_ApplySleep). Nothing else in Gen 2 puts a Pokémon to sleep. A flag that outlives its sleep does no harm:
// only a row that is asleep is ever counted.
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "fragments/battle_engine/fragment79.h"

#include "enhancements/enhancements.h"
#include "replay_steer.h"
#include "showdown_battle.h"

enum { PARTY_ROWS = 12, ROW_SIZE = 0x58, ROWS_OFFSET = 0x18, ROW_STATUS = 0x24, ROW_HP = 0x26, STATUS_SLEEP = 7 };

static u8 sRestSleep[2][PARTY_ROWS];

// the party row index of `side`'s active Pokémon (sBattleActivePartyMons points into the team's rows), or -1
static int ActiveRow(u8 side) {
    intptr_t off;

    if (side > 1 || sBattleTeams[side] == NULL || sBattleActivePartyMons[side] == NULL) return -1;
    off = ((u8*)sBattleActivePartyMons[side]) - (((u8*)sBattleTeams[side]) + ROWS_OFFSET);
    if (off < 0 || off % ROW_SIZE != 0 || off / ROW_SIZE >= PARTY_ROWS) return -1;
    return (int)(off / ROW_SIZE);
}

void Port_SleepClause_BattleStart(void) {
    memset(sRestSleep, 0, sizeof(sRestSleep));
}

void Port_SleepClause_RestSleep(u8 side) {
    const int row = ActiveRow(side);

    if (row >= 0) sRestSleep[side][row] = 1;
    if (Port_Enh_Log()) fprintf(stderr, "[sleep-clause] side %d row %d fell asleep from Rest\n", side, row);
}

void Port_SleepClause_MoveSleep(u8 side) {
    const int row = ActiveRow(side);

    if (row >= 0) sRestSleep[side][row] = 0;
}

int Port_SleepClause_Blocks(u8 side) {
    const u8* team = (u8*)sBattleTeams[side];
    // a Showdown replay (replay_steer.c) was fought under Showdown's Sleep Clause Mod, whatever the option says
    // a Showdown battle uses the game's own clause, which Showdown's Stadium Sleep Clause models
    const int ignoreRest = !Port_ShowdownBattle_Active() &&
                           (Port_Enh_SleepClauseIgnoresRestEnabled() || Port_ReplaySteer_Active());
    int i;

    for (i = 0; i < team[8] && i < PARTY_ROWS; i++) {
        const u8* row = team + ROWS_OFFSET + i * ROW_SIZE;

        if (*(const u16*)(row + ROW_HP) == 0 || (row[ROW_STATUS] & STATUS_SLEEP) == 0) continue;
        if (ignoreRest && sRestSleep[side][i]) {
            if (Port_Enh_Log()) fprintf(stderr, "[sleep-clause] side %d row %d asleep from Rest: not counted\n", side, i);
            continue;
        }
        return 1;
    }
    return 0;
}
