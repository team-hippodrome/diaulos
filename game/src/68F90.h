#ifndef _68F90_H_
#define _68F90_H_

#include "global.h"
#include "6AA80.h" // PORT: unk_D_8009DF70


typedef struct SceneConfig68F90 { s32 words[4]; } SceneConfig68F90;

typedef unk_D_8009DF70 SceneContext68F90; // PORT: the battle-setup context (was an N64-offset view)

typedef struct SceneSub68F90 {
    s32 unk_00;
    s16 unk_04;
    s16 unk_06;
    s16 unk_08;
    u8 unk_0C[0x8C];
    s16 unk_88;
    s16 unk_8A;
} SceneSub68F90;


/* Function prototypes */
s32 func_80068464(u8 *arg0);
void Game_State13_EventBattle(void);


void func_80068390(s32 arg0);

#endif // _68F90_H_
