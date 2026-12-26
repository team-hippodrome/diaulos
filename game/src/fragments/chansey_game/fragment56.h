#ifndef _FRAGMENT56_H_
#define _FRAGMENT56_H_

#include "global.h"
#include "geo.h"
#include "fragment64_shared.h"

typedef struct Fragment56PointGroupView {
    u8 unk_000[8];
    s32 difficulty;
    u8 unk_00C[4];
    s32 mode;
    u8 unk_014[8];
    s32 selection;
    u8 unk_020[4];
    s32 target;
    u8 unk_028[36];
    s32 pool_cursor;
    s32 active[40];
    f32 timer;
    f32 threshold;
    f32 margin;
    f32 speed;
    f32 base_speed;
    u8 unk_104[8];
    s32 unk_10C;
    s32 randomize;
    s32 selected;
    u8 unk_118[12];
} Fragment56PointGroupView;

typedef struct Fragment56CatchRecord {
    u8 unk_00[4];
    s32 unk_04;
    s32 unk_08;
    u8 unk_0C[28];
} Fragment56CatchRecord;

typedef S1_unk_D_86002F58_004_000 Fragment56PointModelView; // PORT: the host model node (0x198 bytes; 0x168 on the N64)

typedef struct Fragment56PointRecord {
    s32 state;
    f32 angle;
    s16 spin;
    s16 unk_00A;
    f32 apex_time;
    f32 elapsed;
    f32 unk_014;
} Fragment56PointRecord;

typedef S1_unk_D_86002F58_004_000 Fragment56MovingModel; // PORT: the host model node (0x198 bytes; 0x168 on the N64)

typedef struct Fragment56MotionRecord {
    s32 state;
    s32 variant;
    s32 ticks;
    f32 horizontal_divisor;
    f32 vertical_multiplier;
    f32 initial_x;
    f32 initial_y;
    f32 horizontal_offset;
} Fragment56MotionRecord;


/* Function prototypes */
s32 func_86800020(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void Fragment56_TextureFadeCallback(s32 event, void *arg1);
void Fragment56_AnimatedTextureCallback(s32 event, void *node);
s32 func_868003E4(s32 arg0, void *arg1);
s32 func_86800434(s32 arg0, SceneDirectionalLight *arg1);
s32 func_8680049C(s32 arg0, SceneDirectionalLight *arg1);
void func_86800508(void);
void func_86800594(void);
void func_86800A7C(void);
void Fragment56_UpdateScaledParameters(void);
void Fragment56_InitStateRecords(void);
void func_8680105C(s32 arg0);
void func_868014C0(s32 arg0);
void func_868014C0_padding(void);
s32 func_86801E8C(s32 arg0, void *arg1); // PORT: as defined in fragment56_code.c
void func_86802740(void);
void func_86802EE8(void);
void func_8680349C(s32 arg0);
void func_868039F8(void);
void func_86803EA4(void);
void func_86803ED8(void);
s32 func_868040EC(s32 arg0, s32 arg1);
void func_868044D4(void);
void func_868048C8(void);
void func_86804C5C(void);
void Fragment56_UpdatePoolCompletion(void);
void Fragment56_InitModelGroups(void);
void func_86805C88(void);
void func_86805D50(void);
void Fragment56_ResetMovingModels(void);
void func_86806044(s32 arg0);
void Fragment56_UpdateMovingModels(void);
void func_868063CC(void);
void func_8680649C(void);
void func_8680660C(void);
void func_868066B8(void);
void Fragment56_UpdateModelGridTransforms(void);
void Fragment56_UpdateModelAnimations(void);
void Fragment56_RunSceneLoop(void);
s32 func_8680729C(s32 arg0, void *arg1);


void Fragment56_UpdateBallisticModels(s32 group_index);
void func_86803618(s32 arg0);
void func_8680422C(s32 arg0);
void func_86804EE0(void);
void func_8680537C(void);
s32 func_86806E94(s32 arg0);


extern s32 D_86807C70;
extern s32 D_86807C78;
extern Fragment56PointModelView D_86809208[4][40];
extern Fragment56MovingModel D_8681E388[4];
extern Fragment56PointModelView D_868086C8[4];
extern Fragment56PointModelView D_86808C68[4];
extern Fragment56PointModelView D_8681E928[2];
extern Fragment56PointModelView D_86817308[4][20];
extern Fragment56PointModelView D_8681EBF8[4][40];
extern u8 D_8682CD18[0x1900]; // PORT: 4 groups x 40 x 40 bytes (splat cut it at D_8682CD20)
extern Fragment56PointGroupView D_8682EE18[4];

/* Accessed through D_86808590 in fragment chansey_game; fields are the offsets those accesses use. */
typedef struct unk_D_86808590 {
    /* 0x00 */ char unk_00[US_JP(0x2180, 0x2018)];
    /* 0x2180 */ u8 unk_2180;
} unk_D_86808590;
extern unk_D_86808590 *D_86808590;
/* PORT: host-sized (N64 0x68 / 0x38 bytes); lifted as aliases before, so their host fields overran D_86808590. */
extern Fragment64PanelState D_868084F0;
extern MinigameInstructions D_86808558;
extern u8 gF56State[0x6C];
#define F56S(type, off) (*(type *)(gF56State + (off)))
#define D_8682F2A8 F56S(s32, 0x00)
#define D_8682F2B0 F56S(s32, 0x08)
#define D_8682F2B4 F56S(s32, 0x0C)
#define D_8682F2B8 F56S(s32, 0x10)
#define D_8682F2BC F56S(s32, 0x14)
#define D_8682F2D4 F56S(s32, 0x2C)
#define D_8682F2E4 F56S(s32, 0x3C)
#define D_8682F2EC F56S(s32, 0x44)
#define D_8682F2FC F56S(f32, 0x54)
#define D_8682F300 F56S(f32, 0x58)
#define D_8682F304 F56S(f32, 0x5C)
#define D_8682F30C F56S(f32, 0x64)
#define D_8682F310 F56S(s32, 0x68)
extern S1_GraphNode D_868084D0; // PORT: graph container (host-sized)

#endif // _FRAGMENT56_H_
