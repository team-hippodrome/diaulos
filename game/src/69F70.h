#ifndef _69F70_H_
#define _69F70_H_

#include "global.h"
#include "6AA80.h" // PORT: unk_D_8009DF70


typedef struct SceneConfig69900 { s32 words[4]; } SceneConfig69900;

typedef unk_D_8009DF70 SceneContext69900; // PORT: the battle-setup context (was an N64-offset view)


/* Function prototypes */
void Game_State14_BattleNow(void);
s32 Game_RunEnding(void);
void Game_RunPrizeAward(void);
void Game_State15_Run(void);


s32 Game_CheckBootCodeForState(s32 arg0);

#endif // _69F70_H_
