#ifndef _FRAGMENT59_H_
#define _FRAGMENT59_H_

#include "global.h"
#include "geo.h"
#include "fragments/minigame_shared_graphics/fragment2.h" // PORT: func_81900164
#include "44300.h" // PORT: PokeIconList44300
#include "4EE50.h" // PORT: UiNode
#include "72C30.h" // PORT: MinigameSession
#include "fragment64_shared.h" // PORT: MinigameInstructions
#include "fragments/minigame_shared_library/fragment64.h" // PORT: FadeTimer, Fragment64PanelState


typedef struct unk_D_8691A448_entry {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s32 unk_10;
} unk_D_8691A448_entry; // size = 0x14

typedef struct unk_D_8691A448 {
    /* 0x000 */ unk_D_8691A448_entry entries[40];
    /* 0x320 */ s32 unk_320;
    /* 0x324 */ s32 unk_324;
    /* 0x328 */ s32 unk_328;
    /* 0x32C */ s32 unk_32C;
    /* 0x330 */ s32 unk_330;
    /* 0x334 */ s32 unk_334[4];
    /* 0x344 */ s32 unk_344[4];
    /* 0x354 */ s32 unk_354;
    /* 0x358 */ s32 unk_358;
    /* 0x35C */ s32 unk_35C;
    /* 0x360 */ s32 unk_360;
    /* 0x364 */ s32 unk_364;
    /* 0x368 */ s32 unk_368;
    /* 0x36C */ s32 unk_36C;
    /* 0x370 */ s32 unk_370;
    /* 0x374 */ s32 unk_374;
    /* 0x378 */ s32 unk_378;
    /* 0x37C */ s32 unk_37C;
    /* 0x380 */ s32 unk_380;
    /* 0x384 */ s32 unk_384;
    /* 0x388 */ s32 unk_388;
} unk_D_8691A448; // size = 0x38C

typedef struct unk_D_8691AB78 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ s32 active;
} unk_D_8691AB78; // size = 0xC

typedef struct unk_StateA448 {
    u8 pad[0x384];
    s32 unk_384;
    s32 unk_388;
} unk_StateA448;

typedef struct unk_StateA2A0 {
    u8 pad[0x184];
    s32 unk_184;
    u8 rest[0x10];
} unk_StateA2A0;

typedef struct {
    u32 id;
    s32 *frames;
    s32 count;
    Gfx *dlist;
} UnkE438;

typedef struct { u8 pad[0x14]; u8 *unk14; u8 *unk18; } SkelF9;

typedef struct { u8 pad0[0x48]; s32 f48; u8 pad4C[0x188-0x4C]; s32 f188; s32 f18C; s32 f190; } SA_t;

typedef struct unk_D_8690E558 {
    /* 0x00 */ f32 unk_00; // scale of the item model (spawn)
    /* 0x04 */ s32 unk_04;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C; // 0: the item is drawn from a texture sequence (func_8690B2A8)
    /* 0x10 */ s32 unk_10; // upper bound of the random count func_8690AD3C adds to unk_0C's value below
    /* 0x14 */ s32 unk_14;
    /* 0x18 */ s32 unk_18;
    /* 0x1C */ s32 unk_1C;
    /* 0x20 */ s32 unk_20;
} unk_D_8690E558; // size = 0x24

typedef struct unk_D_8690E7BC {
    /* 0x00 */ f32 unk_00;
    /* 0x04 */ f32 unk_04;
    /* 0x08 */ f32 unk_08;
} unk_D_8690E7BC; // size = 0xC

typedef struct S941C { u8 pad[0x48]; u32 e8; s32 ec; } S941C;

typedef struct {
    u32 unk00;
    u32 unk04;
    u32 unk08;
    u32 unk0C;
    u32 unk10;
    u32 unk14;
    f32 unk18;
    u32 unk1C;
    u32 unk20;
} UnkE564;

typedef struct { s32 unk_00[4][6][7]; } unk_D_8690ECD8_type;

typedef struct { s32 unk_00[7]; } unk_D_8690EF78_type;

/* PORT: D_8690EBA0, per player (8 bytes on the N64, so a host struct of shorts): the two animation event frames
 * ModelAnim_SetEventFrame sets on the player's pad model, 1,2 / 3,4 / 5,6 / 7,8 in the ROM (the first is the
 * resting frame, the second alternates with it every three frames in func_86909FAC). */
typedef struct CleffaPoseFrames {
    s16 unk_00;
    s16 frame_a;
    s16 unk_04;
    s16 frame_b;
} CleffaPoseFrames;


/* PORT: Copycat Cleffa's game state (D_8691AD60, 0x20 bytes on the N64; D_8691AD58 points at it). */
typedef struct CleffaGame {
    /* 0x00 */ s32 state;           // 0..2 instructions, 4 playing, ... 0xB/0xC wind-down; func_86901AA8's switch
    /* 0x04 */ s32 nextState;       // the state to go to after state 0xB
    /* 0x08 */ void *geo;           // process_geo_layout(D_8690EBC0): the stage's graph, drawn by Geo_RenderRootNode
    /* 0x0C */ MinigameSession *session;
    /* 0x10 */ s32 result;          // returned by the fragment entry
    /* 0x14 */ FadeTimer fade;      // func_87F0C650.. (3 words on the N64)
} CleffaGame; // size = 0x20 on the N64

/* Function prototypes */
s32 GeoCallback_InitCamera(s32 arg0, void *arg1);
s32 func_869000D0(s32 arg0, SceneDirectionalLight *arg1);
s32 func_86900138(s32 arg0, SceneDirectionalLight *arg1);
void func_86900138_padding(void);
void func_869001AC(void);
void func_869003C8(void);
void func_869004A4(void);
void func_8690073C(void);
void func_86901414(void);
void func_86901640(void);
void func_86901AA8(void);
void func_869020CC(void);
s32 func_86902134(s32 arg0, MinigameSession *arg1);
void func_8690241C(void);
void func_86902640(void);
s32 func_86904D48(void);
void func_869054CC(void);
void func_869054D4(void);
void func_86905630(void);
void func_86905804(void);
void func_8690580C(void);
void func_86907614(void);
void func_8690941C(void);
void func_86909EAC(void);
void func_86909FAC(void);
void func_8690AA64(void);
void func_8690ABCC(void);
void func_8690B2A8(s32 arg0, s32 arg1);
void func_8690B700(void);
void func_8690B848(void);
void func_8690B89C(void);
void func_8690B984(void);
s32 func_8690C46C(void);
void func_8690C6C4(s32 arg0);
void func_8690CA50(void);
void func_8690CCB8(void);
void func_8690D000(s32 arg0, s32 arg1);
void func_8690DC88(void);
void func_8690DF18(void);
void func_8690DF90(s32 arg0, s32 arg1);


s32 func_869004AC(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
s32 func_86900698(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
void func_869015F0(s32 arg0);
s32 func_869053B4(s32 arg0);
void func_8690AD3C(s32 arg0);
s32 func_8690C20C(s32 arg0);
void func_8690C7F0(s32 arg0);
void func_8690CF8C(s32 arg0);


extern s32 D_8690E11C;
extern s32 D_8690E120;
extern u8 D_8691A2A0[0x1A8];
#define D_8691A2C4 (*(s32 *)(D_8691A2A0 + 0x24))
#define D_8691A2C8 ((s32 *)(D_8691A2A0 + 0x28))
#define D_8691A2E8 (*(u32 *)(D_8691A2A0 + 0x48))
#define D_8691A2EC (*(s32 *)(D_8691A2A0 + 0x4C))
#define D_8691A300 (D_8691A2A0 + 0x60)
#define D_8691A314 (*(s32 *)(D_8691A2A0 + 0x74))
#define D_8691A318 (*(s32 *)(D_8691A2A0 + 0x78))
#define D_8691A31C (*(s32 *)(D_8691A2A0 + 0x7C))
#define D_8691A320 (D_8691A2A0 + 0x80)
#define D_8691A424 (*(s32 *)(D_8691A2A0 + 0x184))
#define D_8691A428 (D_8691A2A0 + 0x188)
#define D_8691A438 ((s32 *)(D_8691A2A0 + 0x198))
extern s32 D_8691AB68[4];
extern CleffaGame *D_8691AD58;

/* PORT: pointers that were declared s32 / u8 (variables.h): host-wide now. */
extern PokeIconList44300 *D_8690F9E0;     // the Pokémon icon list PokeIcon_CreateRenderList builds (PokeIcon_SetSlotPose/PokeIcon_SetSlotSpecies fill it)
extern u8 *D_8690F9E4;                    // PokeIcon_LoadPoseTable(1)
extern MinigameInstructions D_8690F9E8;   // N64: 0x38 bytes at 0x8690F9E8
extern Fragment64PanelState D_8690FA20;   // N64: starts at 0x8690FA20
extern UiNode *D_8690FAB0[4];             // UiScript_Build of the scripts D_8690FAD0 (D_8690FAB0, +4, D_8690FAB8, D_8690FABC)
extern UiNode *D_8690FAC0[4];             // UiScript_Build of the scripts D_8690FAE0 (D_8690FAC0, D_8690FAC4, D_8690FAC8, D_8690FACC)
extern void *D_8690FAD0[4];               // UiScript_Load(130, 131, 125, 133)
extern void *D_8690FAE0[4];               // UiScript_Load(126, 129, 127, 128)
extern void *D_8690FC94;                  // ModelLibrary_BuildFirstModel(pool, 0x75)
extern void *D_8690FE3C;                  // ... 0x74
extern void *D_8690FFE4;                  // ... 0x76
extern void *D_86911290;                  // process_geo_layout(pool, D_8690E124)
extern void *D_8691143C;                  // process_geo_layout(pool, D_8690E19C)
extern void *D_86919020;                  // process_geo_layout(pool, D_8690E1D0)
extern void *D_86919030[4];               // ModelLibrary_BuildFirstTintedModel models, one per player
extern void *D_86919CF0[4];               // ModelLibrary_BuildFirstModel(pool, 0x50, 0x64, 0x65, 0x66)

/* PORT: the stage's pools, host-sized: a pool (F2684State) and the MinigameModelSlot array it hands out (0x14 and 0x18C
 * bytes per slot on the N64), the graph nodes (S1_GraphNode) the pooled models hang off, and the three model arrays. */
extern CleffaPoseFrames D_8690EBA0[4];
extern unk_D_8690ECD8_type D_8690ECD8; // PORT: typed so the lifter byte-swaps the thresholds
extern unk_D_8690EF78_type D_8690EF78;
extern S1_GraphNode D_8690F920[1];
extern S1_GraphNode D_8690F938[1];
extern S1_GraphNode D_8690F950[1];
extern S1_GraphNode D_8690F968[1];
extern S1_GraphNode D_8690F980[1];
extern F2684State D_8690FAF0;
extern MinigameModelSlot D_8690FB08[1];
extern F2684State D_8690FC98;
extern MinigameModelSlot D_8690FCB0[1];
extern F2684State D_8690FE40;
extern MinigameModelSlot D_8690FE58[1];
extern F2684State D_8690FFE8;
extern MinigameModelSlot D_86910000[0xC];
extern F2684State D_86911298;
extern MinigameModelSlot D_869112B0[1];
extern F2684State D_86911448;
extern MinigameModelSlot D_86911460[0x50];
extern MinigamePlayerBadgePool D_8690F9A0; // PORT: the four player badges (func_87F029B8)
extern MinigamePlayerBadgePool D_8690F9C0;
extern MinigamePlayerGlow D_8690FA88;
extern S1_unk_D_86002F58_004_000 D_86919040[4]; // PORT: N64 stride 0x168; D_86919064 was its first position
extern S1_unk_D_86002F58_004_000 D_869195E0[4];
extern S1_unk_D_86002F58_004_000 D_86919D00[4];

#endif // _FRAGMENT59_H_
