#ifndef _72C30_H_
#define _72C30_H_

#include "global.h"


typedef union unk_func_800720A8_1 {
    u8 unk_00;
    struct {
        u8 unk_00 : 1;
        u8 unk_01 : 1;
        u8 unk_02 : 1;
        u8 unk_03 : 5;
    } unk_01;
    u16 unk_02;
} unk_func_800720A8_1;

typedef struct unk_func_800720A8_2 {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ u8 unk_04[18];
    /* 0x16 */ unk_func_800720A8_1 unk_16;
} unk_func_800720A8_2;

typedef struct unk_func_800720A8 {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ u8 unk_04;
    /* 0x05 */ u8 unk_05;
    /* 0x06 */ u8 unk_06;
    /* 0x07 */ u8 unk_07;
    /* 0x08 */ unk_func_800720A8_2 unk_08[4];
    /* 0x68 */ s32 unk_68;
    /* 0x6C */ u8 unk_6C[2];
    /* 0x6E */ u8 unk_6E;
    /* 0x6F */ u8 pad_6F[1];
} unk_func_800720A8;

/* The mini-game session (D_801291E0): every player's Game Boy party, the mon each mini-game gives them, and the
 * Mini-Game Park results. Fragment 63 and the mini-games get it as their `session` argument and read it at the N64
 * offsets below. PORT: C-owned in 72C30.c at host size. The N64 kept a pointer table at the start of each port (12
 * words: the mon each mini-game uses, in func_87F064EC order); 8-byte host pointers do not fit there, so they moved to
 * the host-only `mons` after the N64 layout, and every other field keeps its N64 offset. */
typedef struct unk_D_801291E0 {
    /* 0x0000 */ u8 ports[4][0x6C0];      // per controller port: (0x00 the N64 mon pointers, now `mons`), 0x30 the 18
                                          // Game Boy mons (0x5C each), 0x6A8.., 0x6B8 flags (0x80 pak present)
    /* 0x1B00 */ u8 defaultMons[18][0x5C]; // what func_87F0EA40 picks from for a port without a Game Boy party
    /* 0x2178 */ u8 pad_2178[8];
    /* 0x2180 */ u8 unk_2180;
    /* 0x2181 */ u8 unk_2181;
    /* 0x2182 */ u8 unk_2182;              // bit i: port i is a human player
    /* 0x2183 */ u8 unk_2183;              // was the symbol D_8012B363
    /* 0x2184 */ s32 unk_2184;             // was D_8012B364
    /* 0x2188 */ unk_func_800720A8 unk_2188; // was D_8012B368; unk_08[i] are the player records (MinigamePlayerRecord)
    /* 0x21F8 */ s32 unk_21F8[4];
    /* 0x2208: the end of the N64 session */
    u8 *mons[4][12];                       // PORT: host only, the N64 pointer table of each port (see above)
} unk_D_801291E0;
typedef unk_D_801291E0 MinigameSession;
// The mon (a 0x5C-byte record) port `port` plays mini-game `game` (func_87F064EC order) with.
#define MG_SESSION_MON(session, port, game) (((MinigameSession *)(session))->mons[(port)][(game)])

typedef struct unk_D_8012B3E8 {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ s8 unk_02;
    /* 0x03 */ u8 pad_03[11];
    /* 0x0E */ u8 unk_0E;
    /* 0x0F */ u8 unk_0F;
    /* 0x10 */ u8 pad_10[4];
    /* 0x14 */ u8 unk_14;
} unk_D_8012B3E8;


/* Function prototypes */
void Minigame_ProcessPlayerEvents(u8 *arg0, u8 arg1, s32 arg2);
void Minigame_UpdateControllerState(u8 *arg0, u8 arg1);
void Minigame_ResetRecord(unk_func_800720A8 *arg0);
void Minigame_SetPlayerMask(s8 arg0);
void Minigame_ResetPlayerSubstate(s32 *arg0);
void Minigame_InitSessionState(u8 *arg0);
void Minigame_SetModeDefaults(u8 *arg0);
void Minigame_MapControllerButtons(u8 *arg0, u8 *arg1);
void Minigame_UpdatePlayerCounters(void);
void Minigame_SetupQuizConfig(u8 *arg0);
void func_80072738_padding(void);
void Minigame_ProcessInput(u8 *arg0);
void Minigame_ResetControllerPoll(u8 *arg0);
void Minigame_ResetRoundPlayers(u8 *arg0);
void Game_State10_MiniGames(s32 arg0);


void Minigame_SetupTiebreakerQuizConfig(u8 *arg0, u8 *arg1, s32 arg2);


#endif // _72C30_H_
