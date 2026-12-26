// Battle cheats (cheats.h, as Stadion and Plethron have them): the game side. Compiled with the game code, since it
// reads the battle engine's blocks, but kept in the port, so game/ holds only decomp code. The engine (fragment79,
// the Game Boy-style engine that runs on its own thread) calls these hooks; each one keeps the game's own behaviour
// unless a cheat is on for that side (Port_CheatPlayers).
//
// A cheat is set per player (controller port). A side belongs to the players whose controllers drive it (team bytes
// 4 and 5, one or two controllers: team byte 2), and only to human trainers: the COM (AI level, team byte 0x49A, not
// 0) never gets a player's cheats, nor does a replay or the title's demo battle.
//
// Everything here changes the running battle only: the active party row (sBattleActivePartyMons[side]: HP, status) and the battle
// state (sBattleActiveMons[side]: stats, confusion, toxic). The battle's party rows are a copy made for the battle, never the
// N64 save or a Game Boy cartridge.
#include <stdio.h>

#include "global.h"
#include "variables.h"
#include "fragments/battle_engine/fragment79.h"

#include "DiaulosPort.h"
#include "cheats.h"
#include "enhancements/cheats_battle.h"

extern u32 Pokemon_CalculateStat(s32 stat, s32 species, u16 stat_exp, u16 level, u16 dvs); // game/src/615D0.c
// sBattleSnapshotQueue: the battle's records (30 of 0x280 bytes; byte 0x4D81: the record being written)

// one line on stderr each time a cheat changes what happens (test runs check them; a battle prints a handful)
#define CHEAT_LOG(...) fprintf(stderr, "[cheats] " __VA_ARGS__)

// Team block (sBattleTeams[side]) bytes
#define TEAM_CONTROLLERS 2   // 1 or 2 controllers drive the side
#define TEAM_INPUT0 4        // their controller ports
#define TEAM_INPUT1 5
#define TEAM_COM_LEVEL 0x49A // the COM's AI parameters; 0 for a human trainer
// Party row (sBattleActivePartyMons[side], 0x58 bytes, native order)
#define ROW_SPECIES 0x00
#define ROW_LEVEL 0x1D
#define ROW_STATUS 0x24 // Game Boy status bits: 0-2 sleep turns, 3 poison, 4 burn, 5 freeze, 6 paralysis
#define ROW_STATS 0x2A  // u16 Attack, Defense, Speed, Sp. Atk, Sp. Def
// Battle state (sBattleActiveMons[side]) bytes
#define ST_SUBSTATUS3 0x0F // 0x80 confused
#define ST_SUBSTATUS5 0x11 // 0x01 badly poisoned (toxic)
#define ST_CONFUSE_COUNT 0x13
#define ST_TOXIC_COUNT 0x14
#define ST_RAW_STATS 0x32 // u16 x5, as ROW_STATS
#define ST_STATS 0x3C     // u16 x5 after stat stages, paralysis and burn
#define ST_STAT(st, base, i) (*(u16*)((st) + (base) + (i) * 2))

#define RECORD_READ 0x4D80  // the next record the presentation copies
#define RECORD_WRITE 0x4D81 // the record the engine writes
#define PHASE_COMMAND 1     // sBattlePhase: the sides pick their actions (every record of the turn has been shown)
#define STATUS_BURN 0x10
#define STATUS_PARALYSIS 0x40

// The players (bit n = controller port n) whose controllers drive this side; 0 for the COM, a replay or the demo.
static s32 Cheat_SidePlayers(s32 side) {
    u8* team;
    s32 players;

    if (side < 0 || side > 1 || sBattleContext == NULL || (team = (u8*)sBattleTeams[side]) == NULL) {
        return 0;
    }
    if (team[TEAM_COM_LEVEL] != 0 || sBattleDemoMode[0] != 0 || ((u8*)sBattleContext)[0x9C2] == 2) {
        return 0; // the COM; a replay; the title's demo battle
    }
    players = 1 << (team[TEAM_INPUT0] & 3);
    if (team[TEAM_CONTROLLERS] == 2) {
        players |= 1 << (team[TEAM_INPUT1] & 3);
    }
    return players;
}

// the cheat is on for a player of this side. The debug menu's Move Debug (debug_move.c) turns on every move hitting,
// Infinite HP, Infinite PP and Status always good for both sides, the COM's too, so its battle goes on.
static s32 Cheat_OnFor(s32 cheat, s32 side) {
    s32 players = Port_CheatPlayers(cheat);

    if (Port_MoveDebug_Active() && (cheat == PORT_CHEAT_NEVER_MISS || cheat == PORT_CHEAT_INFINITE_HP ||
                                    cheat == PORT_CHEAT_INFINITE_PP || cheat == PORT_CHEAT_NO_STATUS)) {
        return 1;
    }

    return players != 0 && (Cheat_SidePlayers(side) & players) != 0;
}

// Infinite HP: the damage this side's Pokémon would take (a move's damage, BattleDamage_ApplyDamageToTarget; recoil, poison, burn,
// weather, traps, Leech Seed and the rest, BattleMon_DeductHp) is not taken. A substitute still takes its own damage.
int32_t PortCheat_ShieldDamage(int32_t side, uint16_t damage) {
    if (damage == 0 || !Cheat_OnFor(PORT_CHEAT_INFINITE_HP, side)) {
        return 0;
    }
    CHEAT_LOG("Infinite HP: side %d took no damage (%d, HP %d/%d)\n", side, damage, *(u16*)(((u8*)sBattleActivePartyMons[side]) + 0x26),
              *(u16*)(((u8*)sBattleActivePartyMons[side]) + 0x28));
    return 1;
}

// Infinite PP: the move's PP is not spent (BattleMove_DeductActiveMovePp)
int32_t PortCheat_KeepPp(int32_t side) {
    if (!Cheat_OnFor(PORT_CHEAT_INFINITE_PP, side)) {
        return 0;
    }
    CHEAT_LOG("Infinite PP: side %d spent no PP\n", side);
    return 1;
}

// Opponent never hits: the hit check (BattleMove_CheckHitAccuracy) fails a move the other side aims at this side
int32_t PortCheat_ForceMiss(int32_t user, int32_t target) {
    if (user == target || !Cheat_OnFor(PORT_CHEAT_FOE_NEVER_HITS, target)) {
        return 0;
    }
    CHEAT_LOG("Opponent never hits: side %d's move missed\n", user);
    return 1;
}

// Your moves never miss: the hit check skips the accuracy roll (the checks before it, such as Protect or a target in
// the air, still apply)
int32_t PortCheat_SureHit(int32_t user) {
    if (!Cheat_OnFor(PORT_CHEAT_NEVER_MISS, user)) {
        return 0;
    }
    CHEAT_LOG("Your moves never miss: side %d skipped the accuracy roll\n", user);
    return 1;
}

// Always your turn first: Battle_SelectTurnOrder's result when both sides use a move (1: side 0 first, 2: side 1).
// Switches (3, 4, 5) keep coming first, as in the game.
int32_t PortCheat_MoveOrder(int32_t order) {
    s32 first0 = Cheat_OnFor(PORT_CHEAT_MOVE_FIRST, 0);
    s32 first1 = Cheat_OnFor(PORT_CHEAT_MOVE_FIRST, 1);
    s32 result = order;

    if (order != 1 && order != 2) {
        return order;
    }
    if (first0 && !first1) {
        result = 1;
    } else if (first1 && !first0) {
        result = 2;
    }
    if (first0 || first1) {
        CHEAT_LOG("Always your turn first: side %d acts first (the game picked side %d)\n", result - 1, order - 1);
    }
    return result;
}

// The record (sBattleSnapshotQueue index) at whose presentation the HUD drops a side's cured status; -1 none. The engine runs
// ahead of the presentation, so the HUD keeps the status until the records before the cure have been shown.
static volatile s32 sCureRecord[2] = { -1, -1 };

// Status always good: called before the side's turn (BattleTurn_CheckMoveStatus), before poison and burn hurt it
// (Battle_ApplyResidualStatusDamage) and when the engine asks for the side's action (Battle_GetTurnChoicePromptMode). No message is added: the HUD's status mark goes when the next record shows.
// (The game's own status records, BattleSnapshot_SetCurrentSideStatus, only take effect through a cure's animation, such as waking up.)
void PortCheat_CureStatus(int32_t side) {
    u8* row;
    u8* st;
    u8 status;

    if (!Cheat_OnFor(PORT_CHEAT_NO_STATUS, side) || (row = (u8*)sBattleActivePartyMons[side]) == NULL || (st = (u8*)sBattleActiveMons[side]) == NULL) {
        return;
    }
    status = row[ROW_STATUS];
    if (status == 0 && !(st[ST_SUBSTATUS3] & 0x80) && !(st[ST_SUBSTATUS5] & 0x01)) {
        return;
    }
    CHEAT_LOG("Status always good: side %d status %02X confused %d toxic %d cured\n", side, status,
              (st[ST_SUBSTATUS3] & 0x80) != 0, (st[ST_SUBSTATUS5] & 0x01) != 0);
    if (status & STATUS_PARALYSIS) {
        // paralysis quartered the battle Speed (Battle_InitializeActivePokemon, as the Game Boy games): give it back
        u32 v = ST_STAT(st, ST_STATS, 2) * 4;
        ST_STAT(st, ST_STATS, 2) = v > 999 ? 999 : v;
    }
    if (status & STATUS_BURN) {
        // burn halved the battle Attack
        u32 v = ST_STAT(st, ST_STATS, 0) * 2;
        ST_STAT(st, ST_STATS, 0) = v > 999 ? 999 : v;
    }
    row[ROW_STATUS] = 0;
    st[ST_SUBSTATUS3] &= ~0x80;
    st[ST_CONFUSE_COUNT] = 0;
    st[ST_SUBSTATUS5] &= ~0x01;
    st[ST_TOXIC_COUNT] = 0;
    if (status != 0) {
        sCureRecord[side] = ((u8*)&sBattleSnapshotQueue)[RECORD_WRITE];
    }
}

// The presentation copies record `index` (BattleSnapshot_DequeueNext): a cure's record clears the HUD's status mark.
void PortCheat_RecordPresented(int32_t index) {
    s32 side;

    for (side = 0; side < 2; side++) {
        if (sCureRecord[side] == index) {
            sCureRecord[side] = -1;
            ((struct BattleSnapshotDisplayState*)sSideDisplayStates)[side].status = 0;
        }
    }
}

// The battle's UI loop runs a frame: a cure made after the turn's last record (the engine asking for the next action)
// shows once the command phase is up and every record has been shown.
void PortCheat_BattleFrame(void) {
    s32 side;

    if (sBattlePhase != PHASE_COMMAND || ((u8*)&sBattleSnapshotQueue)[RECORD_READ] != ((u8*)&sBattleSnapshotQueue)[RECORD_WRITE]) {
        return;
    }
    for (side = 0; side < 2; side++) {
        if (sCureRecord[side] >= 0) {
            sCureRecord[side] = -1;
            ((struct BattleSnapshotDisplayState*)sSideDisplayStates)[side].status = 0;
        }
    }
}

// A battle starts (Battle_InitState): no cure is waiting.
void PortCheat_BattleStart(void) {
    sCureRecord[0] = sCureRecord[1] = -1;
}

// Perfect stats / Opponent minimum stats: a Pokémon coming in (Battle_InitializeActivePokemon) battles with the
// stats the game's own formula (Pokemon_CalculateStat) gives for DVs 15 and stat exp 65535, or DVs 0 and stat exp 0.
// HP stays as it is. Called before the game applies paralysis and burn to the battle stats.
void PortCheat_InitStats(int32_t side) {
    u8* row = (u8*)sBattleActivePartyMons[side];
    u8* st = (u8*)sBattleActiveMons[side];
    s32 perfect;
    s32 minimum;
    s32 i;

    if (row == NULL || st == NULL || row[ROW_SPECIES] == 0 || row[ROW_SPECIES] > 251) {
        return;
    }
    perfect = Cheat_OnFor(PORT_CHEAT_PERFECT_STATS, side);
    minimum = Cheat_OnFor(PORT_CHEAT_FOE_MIN_STATS, 1 - side);
    if (perfect == minimum) { // neither, or both (players ticked both against each other: leave the game's stats)
        return;
    }
    for (i = 0; i < 5; i++) {
        u16 v = (u16)Pokemon_CalculateStat(i + 1, row[ROW_SPECIES], perfect ? 0xFFFF : 0, row[ROW_LEVEL],
                                           perfect ? 0xFFFF : 0);
        ST_STAT(st, ST_RAW_STATS, i) = v;
        ST_STAT(st, ST_STATS, i) = v;
    }
    CHEAT_LOG("%s: side %d species %d L%d Atk %d Def %d Spd %d SpA %d SpD %d\n",
              perfect ? "Perfect stats" : "Opponent minimum stats", side, row[ROW_SPECIES], row[ROW_LEVEL],
              ST_STAT(st, ST_STATS, 0), ST_STAT(st, ST_STATS, 1), ST_STAT(st, ST_STATS, 2), ST_STAT(st, ST_STATS, 3),
              ST_STAT(st, ST_STATS, 4));
}
