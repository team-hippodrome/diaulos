#ifndef SHOWDOWN_BATTLE_H
#define SHOWDOWN_BATTLE_H
// Battles decided by Pokémon Showdown's simulator (showdown_battle.cpp; docs/SHOWDOWN_BATTLES.md)

// One thing the end of a turn shows, in the order the simulator's Log has it (showdown_residual.c plays them)
enum {
    SHOWDOWN_RESIDUAL_WEATHER,         // value: 1 rain, 2 sun, 3 sandstorm goes on
    SHOWDOWN_RESIDUAL_WEATHER_END,
    SHOWDOWN_RESIDUAL_SANDSTORM,       // value: the HP side is left with
    SHOWDOWN_RESIDUAL_WRAP,            // value: HP
    SHOWDOWN_RESIDUAL_WRAP_END,
    SHOWDOWN_RESIDUAL_PERISH,          // value: the count
    SHOWDOWN_RESIDUAL_LEFTOVERS,       // value: HP
    SHOWDOWN_RESIDUAL_PP_BERRY,
    SHOWDOWN_RESIDUAL_THAW,
    SHOWDOWN_RESIDUAL_SAFEGUARD_END,
    SHOWDOWN_RESIDUAL_LIGHT_SCREEN_END,
    SHOWDOWN_RESIDUAL_REFLECT_END,
    SHOWDOWN_RESIDUAL_HP_BERRY,        // value: HP
    SHOWDOWN_RESIDUAL_STATUS_BERRY,
    SHOWDOWN_RESIDUAL_CONFUSION_BERRY,
    SHOWDOWN_RESIDUAL_DISABLE_END,
    SHOWDOWN_RESIDUAL_ENCORE_END,
};
typedef struct ShowdownResidual {
    int kind, side, value;
} ShowdownResidual;

#ifdef __cplusplus
extern "C" {
#endif
// Battle Debug's switch (Z) and PORT_SHOWDOWN_BATTLES=1
int Port_ShowdownBattle_Enabled(void);
void Port_ShowdownBattle_Toggle(void);
// Whether the simulator decides the battle being fought
int Port_ShowdownBattle_Active(void);
// Battle_InitState with both teams loaded, before the leads are set up: a resumed battle's rows and active Pokémon
void Port_ShowdownBattle_LoadRows(void);
// Battle_InitState's end: a new battle starts in the simulator (seed: the battle's own)
void Port_ShowdownBattle_Start(unsigned seed);
// The engine is about to ask for commands (func_841383B4): what it played is compared with the simulator's state,
// which then replaces it. 1 if that ended a move a side was locked into
int Port_ShowdownBattle_Settle(void);
// The commands are in: they go to the simulator, and its next Log steers what the engine plays next
void Port_ShowdownBattle_Chosen(void);
// The side's HP is about to become hp by a heal, drain, recoil or status: 1 or -1 to add when the simulator rounded it the
// other way, else 0
int Port_ShowdownBattle_RoundHp(int side, int hp);
// The end of the turn as the simulator had it: fills out[max] and returns how many
int Port_ShowdownBattle_ResidualEvents(ShowdownResidual* out, int max);
// Plays them (showdown_residual.c); 0 when the simulator does not decide this battle
int Port_ShowdownBattle_PlayResidual(void);
// The game declares the winner (0 1P, 1 2P, 2 a draw); the battle screen closes
void Port_ShowdownBattle_Won(int winner);
void Port_ShowdownBattle_End(void);
// What the simulator did cannot be shown: writes why into the suspend record and stops the program
void Port_ShowdownBattle_Gap(const char* what);

// The suspend record: Battle Debug's part of it (which battle; debug_battle.c)
typedef struct ShowdownBattleSetup {
    int code, gym, row, extra, round2, stage;
} ShowdownBattleSetup;
void Port_ShowdownBattle_SetSetup(const ShowdownBattleSetup* setup);
int Port_ShowdownBattle_HasSuspended(void);
// Reads the record and arms the resume: setup, and the battle block's first size bytes as they were at the start
int Port_ShowdownBattle_Resume(ShowdownBattleSetup* setup, unsigned char* block, int size);
#ifdef __cplusplus
}
#endif
#endif
