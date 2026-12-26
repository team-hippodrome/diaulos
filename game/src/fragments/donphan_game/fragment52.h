#ifndef _FRAGMENT52_H_
#define _FRAGMENT52_H_

#include "global.h"
#include "geo.h"
#include "fragment64_shared.h"
#include "72C30.h"
#include "fragments/minigame_shared_library/fragment64.h"
#include <stddef.h>

typedef struct {
    u8 pad[0x18];
    f32 unk_18;
    u8 pad_1C[0x2C];
    f32 unk_48;
} unk_func_864013A8;

typedef struct unk_func_86407290_1 {
    f32 unk_00;
    f32 unk_04;
    f32 unk_08;
} unk_func_86407290_1;

typedef struct unk_func_86407290 {
    u8 unk_00[20];
    unk_func_86407290_1 unk_14;
    unk_func_86407290_1 unk_20;
    unk_func_86407290_1 unk_2C;
    unk_func_86407290_1 unk_38;
    f32 unk_44;
    f32 unk_48;
    f32 unk_4C;
    f32 unk_50;
    f32 unk_54;
    f32 unk_58;
    s32 unk_5C;
    s32 unk_60;
    // Last frame applied by func_864073B0.
    u16 unk_64;
} unk_func_86407290;

typedef struct {
    Vec3f cur0;
    Vec3f cur1;
    Vec3f from;
    Vec3f unk38;
    Vec3f to;
    Vec3f unk50;
    s32 f5C;
    s32 f60;
} POSE;

typedef struct F52RelatedState {
    u8 pad00[0x20];
    /* 0x20 */ s32 state20;
} F52RelatedState;

/* PORT: the twelve-slot pool func_86409280 builds (0xB554 in the state; the slots draw texture 384): each slot's data
 * points at its record. 0x1368 bytes on the N64. */
/* PORT: the arena's ROM data, typed so the lifter byte-swaps its floats (and relocates the wall's pointer). */
/* How a wall or edge bounces a rolling mon back: the direction pair it takes and its power (a halfword). */
typedef struct DonphanBounce {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 z;
    /* 0x8 */ u16 power;
    /* 0xA */ u8 pad[2];
} DonphanBounce; // size = 0xC
/* A wall between two of the arena's corners (D_86409668); func_86400028 fills delta and normal at start-up. 0x18 bytes
 * on the N64, whose offsets are given; the pointer was 4 bytes. */
typedef struct DonphanWall {
    /* 0x00 */ u8 from;                 // corner index; the wall runs to the corner `to`
    /* 0x01 */ u8 to;
    /* 0x02 */ u8 pad[2];
    /* 0x04 */ f32 delta[2];            // to - from (x, z)
    /* 0x0C */ f32 normal[2];           // the unit normal of delta
    /* 0x14 */ const DonphanBounce *bounce;
} DonphanWall;
/* A corner post (D_864096E8): its corner index and the corner's position, copied at start-up. 0xC bytes. */
typedef struct DonphanPost {
    /* 0x0 */ u8 index;
    /* 0x1 */ u8 pad[3];
    /* 0x4 */ f32 pos[2];
} DonphanPost;
extern f32 D_86409668[8];               // the arena's four corners (x, z)
extern DonphanWall D_86409688[4];
extern DonphanPost D_864096E8[4];
extern DonphanBounce D_864095F8[4];     // 0: far edge, 1: left, 2: near edge, 3: right (D_864095F8, D_86409604, D_86409610, D_8640961C)

typedef struct DonphanRecord12 {
    /* 0x00 */ s32 index;                  // 0-2, the slot's place in the trio func_8640912C makes; func_864094BC matches it
    /* 0x04 */ u32 flags;
    /* 0x08 */ Gfx *displayList;
    /* 0x0C */ MinigameModelSlot *owner;   // the player's slot it belongs to
} DonphanRecord12;

typedef struct unk_func_86409280 {
    /* 0x00 */ F2684State pool;
    /* 0x14 */ MinigameModelSlot slots[12];
    DonphanRecord12 records[12];
    void *geo;                // process_geo_layout(D_86409840)
} unk_func_86409280;

/* PORT: Rampage Rolling's state (D_86409CB8; D_86416C00 points at it), as a host struct. The N64 block was 0xCEC8 bytes
 * of raw fields; the names mark where each member started (the N64 offset is in the comment). Scalars at the head keep
 * their N64 offsets (head[]): 0 / 4 / 8 are the camera constants func_86407610 sets, 0xC bit 31 the camera-debug toggle,
 * 0x10 the game state, 0x14.. the camera pose (POSE / unk_func_86407290), 0x68 the state after the wind-down. */
typedef struct DonphanGame {
    union {
        u8 head[0x6C];
        struct {
            /* 0x00 */ f32 unk_00;               // func_86407610: D_86409C38 / frame rate (the arena's half-width)
            /* 0x04 */ f32 unk_04;               // 51 / frame rate
            /* 0x08 */ s32 unk_08;               // 9
            /* 0x0C */ u32 cameraFlags;          // bit 31: the camera debug toggle (func_864079AC)
            /* 0x10 */ s32 state;
            u8 pad14[0x68 - 0x14];
            /* 0x68 */ s32 nextState;            // the state after the wind-down (8)
        };
    };
    /* 0x6C */ void *geo;                   // process_geo_layout(D_86409734)
    /* 0x70 */ MinigameSession *session;
    /* 0x74 */ MinigamePlayerGlow glow;     // func_87F0D48C
    /* 0x9C */ FadeTimer fade;              // func_87F0C650..
    /* 0xA8 */ MinigameInstructions instructions;
    /* 0xE0 */ F2684State pool0;            // func_87F0252C(D_87F15B70, ..): the four players' marks
    /* 0xF4 */ MinigameModelSlot slots0[4];
    /* 0x724 */ Fragment64PanelState panel; // func_87F09EBC
    /* 0x788 */ void *tintA[4];             // ModelLibrary_BuildTintedModel(pool, 0x6C, 0, tint) per player
    /* 0x798 */ void *tintB[4];             // ModelLibrary_BuildTintedModel(pool, 0x6C, 1, tint)
    /* 0x7A8 */ void *model7A8;             // ModelLibrary_BuildModel(pool, 0x71, 0)
    /* 0x7AC */ void *model7AC;             // ModelLibrary_BuildModel(pool, 0x71, 1)
    /* 0x7B0 */ void *graph;
    /* 0x7B4 */ void *geo7B4;               // process_geo_layout(D_86409928)
    /* 0x7B8 */ void *geo7B8;               // process_geo_layout(D_8640995C)
    /* 0x7BC */ F2684State pool1;           // the four players
    /* 0x7D0 */ MinigameModelSlot slots1[4];
    /* 0xE00 */ F2684State pool2;
    /* 0xE14 */ MinigameModelSlot slots2[24];
    /* 0x3334 */ F2684State pool3;
    /* 0x3348 */ MinigameModelSlot slots3[0x50];
    /* 0xAF08 */ F2684State pool4;
    /* 0xAF1C */ MinigameModelSlot items[4];
    /* 0xB54C */ Gfx *shadowDisplayList;    // func_87F08E3C(ResourceManager_GetTexture(0x133, 0), 0x0F000000): the shadows (func_86407BF0)
    /* 0xB550 */ Gfx *displayList;          // func_87F08E3C(ResourceManager_GetTexture(0x96, ..), 0x0F000000)
    /* 0xB554 */ unk_func_86409280 pool5;
    /* 0xC8BC */ S1_unk_D_86002F58_004_000 objA;
    /* 0xCA24 */ S1_unk_D_86002F58_004_000 objB;
    /* 0xCB8C */ u8 records[4][0x5C];       // slots1[k].data
    /* 0xCCFC */ u8 tiles[6][0x20];         // slots2[4n + m].data = tiles[n] + 8 * m
    /* 0xCDBC */ MinigamePlayerBadgePool badges; // func_87F029B8
    /* 0xCDDC */ MinigameTwinklePool twinkle;
    /* 0xCDFC */ u8 *leader;               // the record of the player in front (func_864033AC): its counter at +0xC is the menu node count
    /* 0xCE00 */ u8 tail[0xCEAC - 0xCE00];  // eased tiles (0x20 apart from 0xC) and the fade colours at 0..8
    /* 0xCEAC */ s32 counter;
    /* 0xCEB0 */ s32 phase;
    /* 0xCEB4 */ s32 result;                // returned by the fragment entry
    /* 0xCEB8 */ s32 unk_CEB8[4];           // func_8640... (BE0State a b c d)
    /* 0xCEC8 */ f32 matrix[32];            // func_87C037C0 fills two MtxF: the projection at 0 and the viewport one at 0x40 (func_87C03B60 reads it)
} DonphanGame;

/* Function prototypes */
void func_86400020(void);
s32 func_86400114(void *arg0, f32 arg1, void *arg2, void *arg3, void *arg4, f32 *arg5);
s32 func_864001E0(f32 *arg0, f32 arg1, f32 *arg2, f32 *arg3, f32 *arg4, f32 *arg5);
void func_864002CC(void);
void func_864004B4(s32 arg0, s32 arg1);
void func_864007B8(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
void func_86400804(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, s32 arg7);
void func_864009D4(void);
void func_864012A0_padding(void);
void func_864013A8(MinigameModelSlot *arg0, unk_func_864013A8 *arg1, const DonphanBounce *arg2);
void func_86401550(void);
void func_864018B0(MinigameModelSlot *arg0, u8 *arg1);
void func_86401920(MinigameModelSlot *arg0, MinigameModelSlot *arg1);
void func_86401D1C(void);
void func_86401DBC(MinigameModelSlot *arg0, u8 *arg1, f32 arg2);
s32 func_86401F60(MinigameModelSlot *arg0);
void func_86402304(MinigameModelSlot *arg0);
s32 func_864028B8(MinigameModelSlot *arg0, u8 *arg1, u16 *arg2);
void func_86402A2C(MinigameModelSlot *arg0);
void func_86402B1C(MinigameModelSlot *arg0, u16 arg1);
void func_864033AC(void);
void func_86403550(u8 *arg0);
f32 func_8640377C(MinigameModelSlot *arg0, void *arg1);
s32 func_864037C0(void *arg0, u8 *arg1, f32 arg2, f32 *arg3, f32 *arg4, void *arg5, f32 arg6);
f32 func_86403B3C(MinigameModelSlot *arg0, void *arg1, f32 arg2, f32 *arg3, void *arg4);
s32 func_86403CB4();
u16 func_86403F5C(MinigameModelSlot *arg0);
f32 func_86404724(void);
s32 func_86404824(MinigameModelSlot *arg0);
void func_86404A0C(MinigameModelSlot *arg0);
void func_86404D48(MinigameModelSlot *arg0, u8 *arg1);
void func_86405138(void);
void func_86405778(void);
void func_864057E0(void);
void func_86405BEC(void);
void func_86405CB4(void);
void func_86405E08(void);
void func_86405EA4(void);
s32 func_8640633C(void);
void func_864064DC(void);
void func_86406544(void);
void func_864066B4(void);
void func_86406710(void);
void func_864068A4(void);
void func_864069DC(void);
s32 func_86406CF8(s32 arg0, MinigameSession *arg1);
void func_86407034(void);
void func_8640708C(void);
s32 func_864073B0(s32 arg0, void *arg1);
void func_864079AC(void);
void func_86407A54(void);
void func_86407AA0(void);
void func_86407B54(void);
void func_86407BF0(s32 kind, s32 unused);
void func_86407CE0(s32 kind, S1_unk_D_86002F58_004_000* node);
void func_86407E00(u8 *arg0, f32 arg1, f32 arg2);
void func_86407E2C(u8 *arg0, f32 arg1, f32 arg2, s32 arg3);
void func_86407E58(u8 *arg0);
void func_86408048(void);
void func_864080A0(void);
void func_86408148(void);
void func_864081E8(void);
void func_8640826C(void);
void func_864082A8(void);
void func_86408BE0(void);
void func_86408C1C(void);
void func_86408D00(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
void func_86408F84(s32 arg0, s32 arg1);


void func_86400028(void);
s32 func_86403CDC(void *arg0, void *arg1, f32 arg2);
void func_86404D8C(void);
void func_8640533C(void);
void func_864055CC(void);
void func_86405F28(void);
void func_86406660(s32 arg0);
void func_86406C6C(void);
void func_86406EF0(void);
void func_86407290(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, s32 arg6);
void func_86407330(f32 a, f32 b, f32 c, f32 d, f32 e, f32 g);
void func_86408CA0(s32 arg0, s32 arg1);
void func_86408D4C(void);


/* PORT: the three graph containers GeoNode_CreateContainer fills (0x18 bytes each on the N64), host-sized */
extern S1_GraphNode D_86409C70[1];
extern S1_GraphNode D_86409C88[1];
extern S1_GraphNode D_86409CA0[1];

extern DonphanGame *D_86416C00;
extern DonphanGame D_86409CB8;

/* prototypes the .c files rely on */
void func_86409280(unk_func_86409280 *arg0, void *arg1);
void func_86409378(unk_func_86409280 *arg0, MinigameModelSlot *arg1, s32 arg2);
void func_864094BC(unk_func_86409280 *arg0, MinigameModelSlot *arg1, s32 arg2);
void func_8640912C(unk_func_86409280 *arg0, MinigameModelSlot *arg1);
void func_86407D58(void *argument);
#endif // _FRAGMENT52_H_
