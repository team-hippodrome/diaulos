#ifndef _FRAGMENT53_H_
#define _FRAGMENT53_H_

#include "global.h"
#include "geo.h"
#include "72C30.h" // PORT: MinigameSession
#include "fragment64_shared.h"
#include "fragments/minigame_shared_library/fragment64.h" // PORT: Fragment64PanelState

typedef struct { s32 f00; s32 f04; s32 f08; s32 f0C; s32 f10; s32 f14; s32 f18; s32 f1C; s32 f20; s32 f24; s32 f28; s32 f2C; s32 f30; s32 f34; s32 f38; s32 f3C; s32 f40; s32 f44; s32 f48; s32 f4C; s32 f50; s32 f54; s32 f58; s32 f5C; } Ctrl5E0;


struct Fragment53ActorState {
    u8 prefix[0xC];
    s32 animation;
    s32 pending;
    u8 middle14[4];
    s32 score;
    u8 middle1C[0x68];
    s32 result;
    s32 kind;
    u8 tail[0xC];
};

typedef struct F53Tint { s32 raw; } F53Tint;

typedef struct Fragment53FlashColor {
    s32 prim_r;
    s32 prim_g;
    s32 prim_b;
    s32 prim_a;
    s32 env_r;
    s32 env_g;
    s32 env_b;
} Fragment53FlashColor;

typedef struct {
    f32 scale;
    s32 height;
    s32 top;
    s32 speed;
} F53Course;



/* PORT: the index GeoNode_SetCallback stored in a node (the callbacks read it at N64 +0x14; a pointer slot on the host) */
#define F53_NODE_INDEX(node) ((s32)(intptr_t)((S1_GraphNode *)(node))->unk_14)

/* Function prototypes */
void func_86504EB0(s32 arg0, void *arg1); // PORT: as defined in fragment53_28E360.c
void func_8650515C(s32 arg0, void *arg1);
s32 func_86505858(s32 arg0, void *arg1);
s32 func_865058CC(s32 arg0, SceneDirectionalLight *arg1);
s32 func_86505934(s32 arg0, SceneDirectionalLight *arg1);
void func_865059A0(void);
void func_86505EA8(void);
void func_865064B0(void);
void func_86507AFC(void);
void func_86508294(void);
void Fragment53_DrawSceneFrame(void);
void Fragment53_InitActorModels(void);
void Fragment53_UpdateTimedSecondaryAnimation(s32 arg0);
void func_86508778(void);
void Fragment53_UpdateSecondaryAnimation(s32 arg0);
void func_86508890(void);
void func_86508A14(void);
void func_86508ABC(void);
s32 Fragment53_UpdateStartState(void);
void func_86508C2C(void);
void func_86509480(void);
void func_8650952C(void);
void func_86509D8C(void);
void func_8650A074(void);
void Fragment53_RunSceneTransition(void);
s32 Fragment53_RunScene(s32 arg0, void *context);
void func_86500780(s32 arg0, void *arg1); // PORT: as defined in fragment53_code.c
void func_86500D5C(s32 arg0, void *arg1); // PORT: as defined in fragment53_code.c
s32 func_8650123C(s32 arg0, s32 arg1);
void Fragment53_CountTrajectorySamplesInRange(void);
void Fragment53_SelectDifficultyOffset(void);
void func_86501F98(void);
void Fragment53_UpdateTrajectoryPosition(void);
void func_865020D8(void);
void func_86502524(void);
void func_86502620(void);
void Fragment53_InitRoundState(void);
void Fragment53_InitActorStateAndOrder(void);
void Fragment53_ApplyPendingPrimaryAnimation(s32 arg0);
void Fragment53_UpdatePrimaryAnimationState(s32 arg0);
void func_86503B98_padding(void);
void Fragment53_UpdateActorModelHeights(s32 arg0, void *arg1); // PORT: as defined in src/fragments/scyther_game/fragment53_code.c
s32 func_865046A8(s32 arg0, s32 arg1);


void func_86506B2C(s32 arg0);
void func_86506E78(s32 arg0, s32 arg1);
s32 func_86509E54(s32 arg0);
s32 func_86501280(void);
void func_86502B88(void);
void func_86502D80(s32 arg0);
void func_86503178(s32 arg0);
void func_865040E4(s32 arg0);


extern s32 D_8650C49C[4];
extern s32 D_8650D2EC[];
extern s32 D_8650D2FC[];
// PORT: the model-object arrays (host S1_unk_D_86002F58_004_000: 0x198 bytes, not the N64's 0x168). Arrays of four are
// one per player; D_865105B0 holds two per player (variables.h: D_8650DB80, D_8650EC60, D_8650F7A0, D_865105B0, D_865110F0).
extern S1_unk_D_86002F58_004_000 D_8650E120[4];
extern S1_unk_D_86002F58_004_000 D_8650E6C0[4];
extern S1_unk_D_86002F58_004_000 D_8650F200[4];
extern S1_unk_D_86002F58_004_000 D_86510010[4];
extern S1_unk_D_86002F58_004_000 D_8650FD40;
extern struct Fragment53ActorState D_86511698[4]; // PORT: sized (4 x 0x98; the lifter saw one element)

s32 func_87F08208(MinigameInstructions *arg0); // PORT: as defined in fragment64_3290A0.c

/* The mini-game session (the `context` Fragment53_RunScene is given): typed as MinigameSession, offsets 0x2180.. kept. */
extern MinigameSession *D_8650DB10;

extern S1_GraphNode D_8650D9A0[1]; // PORT: graph containers (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8650D9B8[1];
extern MinigamePlayerGlow D_8650DA38; // PORT: host-sized (func_87F0D48C)
extern Fragment64PanelState D_8650DA70; // PORT: host-sized (func_87F09EBC)
extern MinigameFxPool D_8650DA18; // PORT: burst pool (func_87F03BB0), host-sized

#endif // _FRAGMENT53_H_
