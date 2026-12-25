#ifndef _69650_H_
#define _69650_H_

#include "global.h"
#include "6AA80.h" // PORT: unk_D_8009DF70



typedef struct SceneConfig69650 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
} SceneConfig69650;

// PORT: the Free Battle setup record (0x5C, scalars only, so its layout is the N64's). FreeBattle_RunRules allocates it and
// passes it to fragment6 (the rules screen), which fills it in; func_80068B78 applies it.
typedef struct FreeBattleConfig {
    /* 0x00 */ u8 unk_00;   // 3 - unk_00 goes to FREE_BATTLE_SETUP_BF05
    /* 0x01 */ u8 unk_01;   // the built-in rules set (BattleRules_GetPreset) for mode 5
    /* 0x02 */ u8 mode;     // 1..4: a fixed set, 5: built-in by unk_01, 6: saved custom set unk_03
    /* 0x03 */ u8 unk_03;   // the saved custom set, 1-based
    /* 0x04 */ u8 unk_04;   // the selected row of the available list, 1-based (scrolled by unk_07)
    /* 0x05 */ u8 unk_05;
    /* 0x06 */ u8 unk_06;
    /* 0x07 */ u8 unk_07;   // the available list's scroll
    /* 0x08 */ u8 screen;   // the rules screen to reopen (fragment6's variant), 0: start over
} FreeBattleConfig;

typedef struct FreeBattleSetup {
    /* 0x00 */ s8 controller;
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ FreeBattleConfig config;
    /* 0x0D */ u8 pad0D[3];
    /* 0x10 */ BattleRules rules;
    /* 0x54 */ s8 unk_54;
    /* 0x55 */ s8 unk_55;
    /* 0x56 */ s8 unk_56;
    /* 0x57 */ s8 unk_57;
    /* 0x58 */ u8 flags[4]; // an N64 bitfield word (u32 bf_00:5, bf_05:2, bf_07:1, bf_08:1), MSB first: the macros below
} FreeBattleSetup;
_Static_assert(sizeof(FreeBattleSetup) == 0x5C, "FreeBattleSetup is the N64's 0x5C");

#define FREE_BATTLE_SETUP_BF00(s) ((s)->flags[0] >> 3)        // passed to BattleSetup_SetStage (D_831038E0 by list row)
#define FREE_BATTLE_SETUP_BF05(s) (((s)->flags[0] >> 1) & 3)  // passed to func_80064CD0
#define FREE_BATTLE_SETUP_CANCELLED(s) ((s)->flags[0] & 1)    // B pressed on the first screen
#define FREE_BATTLE_SETUP_BF08(s) ((s)->flags[1] >> 7)        // uses unk_54..57 as four entries
static inline void FreeBattleSetup_SetBF00(FreeBattleSetup *s, u32 v) { s->flags[0] = (s->flags[0] & 0x07) | ((v & 0x1F) << 3); }
static inline void FreeBattleSetup_SetBF05(FreeBattleSetup *s, u32 v) { s->flags[0] = (s->flags[0] & 0xF9) | ((v & 3) << 1); }
static inline void FreeBattleSetup_SetCancelled(FreeBattleSetup *s, u32 v) { s->flags[0] = (s->flags[0] & 0xFE) | (v & 1); }
static inline void FreeBattleSetup_SetBF08(FreeBattleSetup *s, u32 v) { s->flags[1] = (s->flags[1] & 0x7F) | ((v & 1) << 7); }

typedef FreeBattleSetup Unk68B78;

typedef unk_D_8009DF70 SceneContext69650; // PORT: the battle-setup context (was an N64-offset view)


/* Function prototypes */
void func_80068A50(void *arg0, void *arg1);
void func_80068AB0(u32 arg0);
void func_80068B78(Unk68B78 *arg0);
s32 FreeBattle_RunRules(void *arg0);
void Game_State16_FreeBattle(void);

#endif // _69650_H_
