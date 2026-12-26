#ifndef _67F00_H_
#define _67F00_H_

#include "global.h"
#include "6AA80.h" // PORT: unk_D_8009DF70

typedef struct unk_func_80067300 {
    s16 unk_00;
    s16 unk_02;
    s16 unk_04;
} unk_func_80067300;

typedef struct { s32 words[US_JP(24, 23)]; } Func80067454Copy;

typedef struct Func800675A0Source {
    Func80067454Copy records[6];
    u8 pad240[4];
    s8 index;
    s8 value245;
    u8 value246;
} Func800675A0Source;

typedef struct Func800675A0Dest {
    u16 value0;
    s16 value2;
    Func80067454Copy record;
} Func800675A0Dest;

typedef struct SceneConfig67B8C {
    s32 words[4];
} SceneConfig67B8C;

typedef unk_D_8009DF70 SceneContext67B8C; // PORT: the battle-setup context (was an N64-offset view)

typedef struct UnkCAE0 {
    u8 unk_00[8];
    s16 unk_08;
    s16 unk_0A;
    s16 unk_0C;
    s16 unk_0E;
} UnkCAE0;

/* Function prototypes */
s32 GymLeaderCastle_RunClearScene(u8 *arg0);
void MoveRelearner_BuildSceneArgs(Func800675A0Dest *arg0, Func800675A0Source *arg1);
void GymLeaderCastle_RunMoveRelearner(void *arg0);
s32 func_800678CC(s32 arg0);
void func_80067AE0(s32 arg0, s32 *arg1, s32 *arg2);
s32 func_80067B48(s32 arg0);
void Game_State09_GymLeaderCastle(void);

#endif // _67F00_H_
