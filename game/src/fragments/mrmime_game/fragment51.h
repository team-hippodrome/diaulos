#ifndef _FRAGMENT51_H_
#define _FRAGMENT51_H_

#include "global.h"
#include "color_adjustment.h"
#include "fragment64_shared.h"

typedef struct { u8 unk_00[224]; void *resources[4][2]; } Fragment51TransitionResources;

typedef struct Func86301250ResourceGrid { u8 pad[0xE0]; void *resources[4][2]; } Func86301250ResourceGrid;

typedef struct Func86301250ResourceRow { void *slots[2]; } Func86301250ResourceRow;

typedef struct Func86301250ResourceRows { u8 pad[0xE0]; Func86301250ResourceRow rows[4]; } Func86301250ResourceRows;

typedef struct {
    u8 unk_00[2];
    u8 flags;
    u8 unk_03[27];
    s16 rotation[3];
    Vec3f position;
    Vec3f scale;
    u8 unk_3C[300];
} Fragment51PlayerModel;

typedef struct {
    u8 unk_00[12];
    u32 game_context;  // PORT: N64 pointer words (the host keeps them in MM_HOST); u32 keeps the N64 offsets
    u8 unk_10[208];
    u32 resources[4][2];
    u8 unk_100[0x8E24];
    f32 offset_scale;
} Fragment51PlayerSetupContext;

typedef ColorAdjustment Fragment51InitTint;

typedef struct {
    u8 unk_00[32];
    void *user_data;
    u8 unk_24[360];
} Fragment51InitActor;

typedef struct {
    u8 bytes[36];
} Fragment51InitActorData;

typedef struct {
    u8 bytes[12];
} Fragment51InitConfig;

typedef struct {
    s32 state;
    u8 unk_04[4];
    u32 scene;  // PORT: N64 pointer words (the host keeps them in MM_HOST); u32 keeps the N64 offsets
    u32 game_context;
    u8 unk_10[208];
    u32 player_resources[4][2];
    u32 models_100[5];
    u32 models_114[3];
    u32 model_120;
    u32 graph_124;
    u32 graph_128;
    u8 unk_12C[0x8DF4];
    s32 resource_8F20;
    u8 unk_8F24[48];
    s32 unk_8F54;
    u8 unk_8F58[132];
    u8 player_codes[4];
    s8 config_index;
} Fragment51InitContext;

typedef struct {
    u8 unk_0000[0x8F2C];
    s32 result_frame;
} Fragment51ResultFrameContext;

typedef struct {
    u8 unk_0000[0x8F28]; // PORT: 0xDB8 was the ball pool's in-use count (MM_HOST->poolDB4.used on the host)
    s32 desired_count;
    s32 elapsed_frames;
    s32 remaining_frames;
} Fragment51SpawnContext;

typedef struct {
    s32 state;
    u8 unk_0004[0x8F28];
    s32 result_frame;
    s32 remaining_frames;
    u8 unk_8F34[20];
    s32 score_limit;
    u8 unk_8F4C[4];
    u8 rule_mode;
} Fragment51ProgressContext;

typedef struct {
    s32 words[3];
} Fragment51Vec3;

typedef struct {
    /* 0x0000 */ u8 unk_0000[0x8F34];
    /* 0x8F34 */ f32 ballSpeed;
    /* 0x8F38 */ f32 smashDecay;
    /* 0x8F3C */ Fragment51Vec3 unk_8F3C;
    /* 0x8F48 */ s32 goalScore;
    /* 0x8F4C */ s32 time;
    /* 0x8F50 */ u8 unk_8F50;
} Fragment51SettingsState;

typedef struct unk_func_86303E54 {
    u8 unk_00[0x8F51];
    u8 unk_8F51_flag : 1;
} unk_func_86303E54;

typedef MinigameModelSlot Fragment51PlayerActor;
/* One player's record (D_863072F8[i], the player slot's data). */
typedef struct Fragment51PlayerRecord {
    s32 player_index;
    f32 angle_degrees;
    f32 slope;
    f32 intercept;
    f32 min_x;
    f32 max_x;
    f32 axis_x;       // N64 0x18
    f32 axis_y;       // N64 0x1C
    f32 spawn_x;
    f32 spawn_y;
    f32 position_x;
    f32 position_y;
    s32 unk_30;
    f32 unk_34;
    f32 unk_38;
    s32 score;
    Fragment51PlayerActor *companion;
    f32 companion_x;
    f32 companion_y;
} Fragment51PlayerRecord;

/* PORT: func_86305B44's per-player collision scratch (a stack local on the N64, whose pointers were 4 bytes: the raw
 * +4/+8/+0xC/+0x78/+0x7C offsets are the named fields here, the f32 block at N64 0x10-0x6F is a[]). */
typedef struct unk_func_86305B44 {
    s32 index;                      // N64 0x00
    MinigameModelSlot *entry;       // N64 0x04: the player's slot
    Fragment51PlayerRecord *node;   // N64 0x08: entry->data
    MinigameModelSlot *ball;        // N64 0x0C: the ball slot being tested
    f32 a[24];                      // N64 0x10-0x6F, see F51A()
    f32 alpha;                      // N64 0x70
    f32 length;                     // N64 0x74
    f32 *segStart;                  // N64 0x78
    f32 *segEnd;                    // N64 0x7C
    f32 anchor[2];                  // N64 0x80
    f32 dot;                        // N64 0x88
} unk_func_86305B44;
#define F51A(s, off) ((s)->a[((off) - 0x10) / 4])

typedef struct unk_D_863072B8 {
    u8 vector_index;
    char unk01[3];
    Vec2f dir;
} unk_D_863072B8;

/* Function prototypes */
s32 Fragment51_CountTopScorers(s32 *top_score);
void func_86300120(void);
void Fragment51_UpdateScores(void);
void func_86300494(void);
void func_863004E8(void);
void func_863004F0(s32 arg0, s32 arg1);
s32 func_863005B8(void);
s32 func_863006F8(void);
void func_863007B8(void *arg0);
void func_86300C74(s32 *arg0);
void Fragment51_ComputeActorInput(s32 *arg0, s32 *arg1);
void func_86300EF8(MinigameModelSlot *arg0);
void func_86300FB4(void);
void * Fragment51_CloneScaledActor(void *arg0);
void Fragment51_UpdatePlayerAnimations(void *arg0);
void Fragment51_UpdateResultAnimations(void *arg0);
void Fragment51_DrawTintedMaterial(s32 arg0, void *arg1);
void func_86301E14(void);
void func_86301E54(void);
void Fragment51_InitScene(void);
void Fragment51_UpdateResults(void);
void func_86302634(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void func_8630271C(void);
void Fragment51_DrawSceneFrame(void);
void func_86303110(void);
void func_8630352C(void);
void func_863035B0(void);
void func_86303610(void);
void Fragment51_UpdateState(void);
void func_86303974(void);
s32 Fragment51_Run(s32 arg0, void *arg1);
void func_86303E54(void);
void func_86303F00(void);
void func_86303F50(s32 arg0, s32 arg1);
void func_863040C4(s32 arg0, s32 arg1);
void func_86304620(void);
void func_8630470C(void);
void func_8630487C(void);
void func_863048A8(void);
void func_863048D4(void);
void func_86304DF0(f32 *arg0, f32 *arg1, f32 *arg2, MinigameModelSlot *arg3, Fragment51PlayerRecord *arg4);
void func_8630500C(unk_func_86305B44 *a);
void func_86305038(unk_func_86305B44 *arg0, u8 *arg1);
s32 func_8630557C(unk_func_86305B44 *arg0, MinigameModelSlot *arg1, f32 *arg2, f32 arg3, f32 arg4, s32 *arg5);
s32 func_86305694(unk_func_86305B44 *arg0);
void func_86305790(void);
void func_86305790_padding(void);
void func_863057A0(u8 *arg0, u8 *arg1, u8 *arg2, u8 *arg3, f32 arg4, f32 arg5);
void func_86305B44(void);
void func_86305BC0(MinigameModelSlot *arg0, u8 *arg1, u8 *arg2, f32 scale);
void func_86305C78(MinigameModelSlot* arg0, f32* arg1);
void func_86305D88(MinigameModelSlot *arg0);
void func_86305E20(MinigameModelSlot *arg0);
void func_863060CC(MinigameModelSlot *arg0);


void func_86300020(s32 arg0);
void func_863003DC(MinigameModelSlot *arg0);
s32 func_86300818(f32 *arg0, f32 *arg1, f32 *arg2, f32 arg3);
void func_863013C8(void);
void Fragment51_InitPlayerActor(s32 player_index);
void func_86302404(void);
void Fragment51_UpdateSpawnCount(void);
void Fragment51_UpdateRoundProgress(void);
void func_86304318(f32 x, f32 y, f32 z, f32 scale, u8 kind);
void func_863043E4(void);
s32 func_86304920(f32 point_x, f32 point_z, f32 first_x, f32 first_z, f32 second_x, f32 second_z, f32 third_x, f32 third_z, f32 fourth_x, f32 fourth_z);
void func_86305144(unk_func_86305B44 *arg0, s32 arg1);
s32 func_86305448(unk_func_86305B44 *arg0);
void func_86305840(unk_func_86305B44 *arg0);
void func_86305A04(struct unk_func_86305B44 *arg0);
void func_86305FD8(MinigameModelSlot *arg0);
void func_863060FC(void **arg0);
void func_86306710(void **arg0);
void func_86306AC0(void **arg0);
void func_86306D3C(void);

/* PORT: Barrier Ball's state. The N64 block (0x8FE4 bytes) keeps its scalars at N64 offsets (n64[], read through the
 * view structs above and MM_ADDR); everything that holds a pointer, and every pool of MinigameModelSlot (0x18C bytes on
 * the N64, bigger on the host), lives in Fragment51Host after it, typed. The N64 bytes where those sat are unused.
 * The pools are named by their N64 offset until what they hold is checked against a texture or text. */
typedef struct Fragment51Host {
    void *scene;                          // N64 0x08: process_geo_layout(D_86306EA0)
    u8 *session;                          // N64 0x0C: the mini-game session (the fragment's second argument)
    MinigamePlayerGlow glow;              // N64 0x10
    MinigameInstructions instructions;    // N64 0x44
    Fragment64PanelState panel;           // N64 0x7C
    void *playerResources[4][2];          // N64 0xE0: ModelLibrary_BuildFirstTintedModel(pool, 218 / 129, tint) per player
    void *models100[5];                   // N64 0x100: archive 154 model 0, archive 120 models 3..6
    void *models114[3];                   // N64 0x114: archive 120 models 0..2
    void *model120;                       // N64 0x120: message panel (ModelLibrary_BuildModel(pool, 141, 0))
    void *graph124;                       // N64 0x124: process_geo_layout(D_86306F50)
    void *graph128;                       // N64 0x128: process_geo_layout(D_86306F84)
    F2684State players;                   // N64 0x12C: the four players' models (user_data = D_863072F8[i])
    MinigameModelSlot playerSlots[4];     // N64 0x140
    F2684State pool770;                   // N64 0x770
    MinigameModelSlot pool770Slots[4];    // N64 0x784
    F2684State poolDB4;                   // N64 0xDB4 (used = N64 0xDB8 actor_count, head = N64 0xDC0)
    MinigameModelSlot poolDB4Slots[4];    // N64 0xDC8
    F2684State pool1488;                  // N64 0x1488
    MinigameModelSlot pool1488Slots[4];   // N64 0x149C
    F2684State pool1ACC;                  // N64 0x1ACC
    MinigameModelSlot pool1ACCSlots[3];   // N64 0x1AE0
    F2684State pool1F84;                  // N64 0x1F84
    MinigameModelSlot pool1F84Slots[64];  // N64 0x1F98
    F2684State pool8298;                  // N64 0x8298
    MinigameModelSlot pool8298Slots[4];   // N64 0x82AC
    F2684State pool88DC;                  // N64 0x88DC
    MinigameModelSlot pool88DCSlots[4];   // N64 0x88F0
    Gfx *auxDL;                           // N64 0x8F20: func_87F08E3C(ResourceManager_GetTexture(151, 0), 0x0F000000)
} Fragment51Host;

#define FRAGMENT51_N64_SIZE 0x8FE4
typedef struct Fragment51State {
    u8 n64[FRAGMENT51_N64_SIZE];
    Fragment51Host host;
} Fragment51State;
extern Fragment51State D_863075E0;
extern Fragment51State *D_863075D8;
/* PORT: the graph container (GeoNode_CreateContainer), host-sized (was u8[] at N64 size: the host node overran D_863075D8). */
extern S1_GraphNode D_863075C0[1];
#define MM_HOST (&D_863075D8->host)
#define MM_ADDR(off) ((u8 *)D_863075D8 + (off)) // a field of the N64 part

/* PORT: these overlays address the N64 blob (Fragment51State.n64); keep their N64 offsets */
_Static_assert(offsetof(Fragment51PlayerSetupContext, offset_scale) == 0x8F24, "N64 offset");
_Static_assert(offsetof(Fragment51InitContext, unk_8F54) == 0x8F54, "N64 offset");
_Static_assert(offsetof(Fragment51InitContext, config_index) == 0x8FE0, "N64 offset");
_Static_assert(offsetof(Fragment51SpawnContext, desired_count) == 0x8F28, "N64 offset");

#endif // _FRAGMENT51_H_
