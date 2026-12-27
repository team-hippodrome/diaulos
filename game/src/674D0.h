#ifndef _674D0_H_
#define _674D0_H_

#include "global.h"
#include "6AA80.h" // PORT: unk_D_8009DF70


typedef struct SceneConfig674D0 {
    s32 words[4];
} SceneConfig674D0;

typedef unk_D_8009DF70 SceneContext674D0; // PORT: the battle-setup context (was an N64-offset view)


/* Function prototypes */
s32 func_800668D0(s32 a);
s32 func_80066924(s32 arg0);
s32 func_8006694C(u16 arg0, UNUSED s32 arg1);
s32 Stadium_RunCupSelect(s32 arg0, u32 *arg1);
void Game_State08_Stadium(void);

#endif // _674D0_H_
