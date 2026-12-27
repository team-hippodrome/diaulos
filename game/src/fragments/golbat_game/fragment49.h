#ifndef _FRAGMENT49_H_
#define _FRAGMENT49_H_

#include "global.h"
#include "geo.h"
#include "fragment64_shared.h"
#include "fragments/minigame_shared_library/fragment64.h"
#include "72C30.h"

typedef union { f32 f; s32 i; } Coord86100F1C;

typedef struct { u8 pad[0x48]; Coord86100F1C x; Coord86100F1C y; Coord86100F1C z; } Object86100F1C;

typedef struct {
    char pad0[0x10];
    f32 unk10;
    f32 unk14;
    f32 unk18;
    char pad1C[0x28];
    s16 unk44;
    char pad46[2];
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
} Struct861034A8;

typedef struct { u8 data[0x2C]; } E8610;

typedef struct { u8 pad[0x8DE0]; E8610 entries[4]; } C8610;

typedef struct { u32 b31 : 1; u32 b30 : 1; u32 b29 : 1; u32 b28 : 1; u32 rest : 28; } Bf8610;

typedef struct {
    u8 pad0000[0x9768];
    f32 f9768;
    f32 f976C;
    f32 f9770;
    f32 f9774;
    f32 f9778;
    f32 f977C;
    s8 s9780;
    s8 s9781;
    s8 s9782;
    s8 s9783;
    f32 f9784;
    f32 f9788;
    f32 f978C;
    f32 f9790;
    f32 f9794;
    f32 f9798;
    f32 f979C;
    f32 f97A0;
    f32 f97A4;
    f32 f97A8;
    f32 f97AC;
    f32 f97B0;
    s32 f97B4;
    s32 f97B8;
    s32 f97BC;
    f32 f97C0;
    f32 f97C4;
    f32 f97C8;
    f32 f97CC;
    f32 f97D0;
    f32 f97D4;
    s8 s97D8;
} Context86107360;

typedef struct {
    u8 prim_r;
    u8 prim_g;
    u8 prim_b;
    u8 prim_a;
    u8 env_r;
    u8 env_g;
    u8 env_b;
    u8 env_a;
} Func86109D64Color;


/* PORT: one of the four players' records (N64 0x2C bytes at D_8610AD20 + 0x8DE0; the two words at the head were
 * pointers). func_86102630 picks the best-scoring one, func_86105204 steers an actor toward its position. */
typedef struct GolbatEntry {
    /* 0x00 */ MinigameModelSlot *object;   // the player's slot (its flags word is read for 0x10000000)
    /* 0x04 */ s32 score;
    /* 0x08 */ s32 flags;                   // bits steer the AI (func_86102D50 / func_86102E8C)
    /* 0x0C */ f32 dirX;                    // the heading func_861024C8 smooths
    /* 0x10 */ f32 dirY;
    /* 0x14 */ f32 dirZ;
    /* 0x18 */ f32 x, y, z;                 // the position the actor chases
    /* 0x24 */ u8 facing;                  // 0 right, 1 left
    /* 0x25 */ u8 pad_25;
    /* 0x26 */ s16 state26;                 // 0x8000: standing
    /* 0x28 */ s32 unk_28;
} GolbatEntry;

/* PORT: the record of one of the drifting pickups (pool2 slots' data, 8 bytes): a frame counter and the height it bobs around. */
typedef struct GolbatDrift {
    s32 counter;
    f32 y;
} GolbatDrift;

/* PORT: a Golbat's effect record (func_86109F78's 0x14-byte records at N64 0x644 of the 0x905C pool: the model, the
 * texture, the slot it belongs to, the counter and the index; three of the words were pointers). */
typedef struct GolbatGlowRecord {
    /* 0x00 */ void *model;
    /* 0x04 */ void *texture;
    /* 0x08 */ MinigameModelSlot *owner;
    /* 0x0C */ u32 counter;
    /* 0x10 */ u8 index;
} GolbatGlowRecord;

/* PORT: the pool at N64 0x905C (func_86109F78): a pool of four slots, their records and the sprite's geo. 0x698 bytes on the N64. */
typedef struct GolbatGlowPool {
    F2684State pool;
    MinigameModelSlot slots[4];
    GolbatGlowRecord records[4];
    void *geo;
} GolbatGlowPool;

/* PORT: Gutsy Golbat's state (D_8610AD28; D_8610AD20 points at it), as a host struct. The N64 block was 0x97EC bytes
 * of raw fields; the N64 offset of each member is in its comment. The pools (F2684State + their slots) and every
 * word that held a pointer are host-sized; the scalars at the tail keep their order. */
/* PORT: one 4-byte step of a spawn script (D_8610A250 ...), as read by func_86100418: its time (x255 of 1000 units), a
 * parameter and the kind (0..3 spawn, 4 ends the script). */
typedef struct GolbatEvent {
    /* 0x0 */ u8 time;
    /* 0x1 */ u8 param;
    /* 0x2 */ u8 kind;
    /* 0x3 */ u8 pad;
} GolbatEvent;
extern GolbatEvent *D_8610A7A0[]; /* PORT: the spawn scripts of the table at 0x8610A7A0 (pointers, host-sized) */

typedef struct Golbat49Game {
    /* 0x0000 */ MinigameSession *session;
    /* 0x0004 */ MinigamePlayerGlow glow;      // func_87F0D48C
    /* 0x002C */ FadeTimer fade;
    /* 0x0038 */ void *geo;                    // the scene root (process_geo_layout(D_8610A114))
    /* 0x003C */ s32 state;
    /* 0x0040 */ s32 nextState;
    /* 0x0044 */ MinigameInstructions instructions;
    /* 0x007C */ F2684State pool0;             // func_87F0252C(D_87F15B70, ..)
    /* 0x0090 */ MinigameModelSlot slots0[4];
    /* 0x06C0 */ void *geo6C0;
    /* 0x06C4 */ void *geo6C4;
    /* 0x06C8 */ void *geo6C8;
    /* 0x06CC */ void *model6CC[4];            // ModelLibrary_BuildFirstTintedModel(pool, 0x35, func_87F0AD50(session, 0, i))
    /* 0x06DC */ void *widget6DC;              // ModelLibrary_BuildFirstModel
    /* 0x06E0 */ Gfx *displayList6E0;
    /* 0x06E4 */ void *pokeIcon;               // PokeIcon_AllocLoadContext(1)
    /* 0x06E8 */ F2684State pool1;
    /* 0x06FC */ MinigameModelSlot slots1[4];
    /* 0x0D2C */ F2684State pool2;
    /* 0x0D40 */ MinigameModelSlot slots2[16];
    /* 0x2600 */ F2684State pool3;
    /* 0x2614 */ MinigameModelSlot slots3[0x40];
    /* 0x8914 */ F2684State pool4;
    /* 0x8928 */ MinigameModelSlot slots4[2];
    /* 0x8C40 */ F2684State pool5;
    /* 0x8C54 */ MinigameModelSlot slots5[1];
    /* 0x8DE0 */ GolbatEntry entries[4];
    /* 0x8E90 */ GolbatDrift data2[16];        // slots2[k].data
    /* 0x8F10 */ s32 data4[2];                 // slots4[k].data
    /* 0x8F18 */ s32 unk_8F18;
    /* 0x8F1C */ s32 unk_8F1C;
    /* 0x8F20 */ s32 unk_8F20;
    /* 0x8F24 */ f32 timer;
    /* 0x8F28 */ GolbatEvent *events[42];     // the spawn schedule, shuffled into D_8610A7A0's scripts
    /* 0x8FD0 */ GolbatEvent *current;
    /* 0x8FD4 */ s32 index;
    /* 0x8FD8 */ MinigamePlayerBadgePool badges;   // func_87F029B8
    /* 0x8FF8 */ MinigameTwinklePool twinkle;     // func_87F02CB0
    /* 0x9018 */ F34F0Pool follow;                // func_87F034F0
    /* 0x903C */ MinigameFxPool fx;               // func_87F03BB0
    /* 0x905C */ GolbatGlowPool glowPool;         // func_86109F78
    /* 0x96F4 */ s32 palette[4];
    /* 0x9704 */ Fragment64PanelState panel;      // func_87F09EBC
    /* 0x9768 */ f32 f9768, f976C, f9770, f9774, f9778, f977C;
    /* 0x9780 */ s8 s9780, s9781, s9782, s9783;
    /* 0x9784 */ f32 f9784, f9788, f978C, f9790, f9794, f9798, f979C, f97A0, f97A4, f97A8, f97AC, f97B0;
    /* 0x97B4 */ s32 f97B4, f97B8, f97BC;
    /* 0x97C0 */ f32 f97C0, f97C4, f97C8, f97CC, f97D0, f97D4;
    /* 0x97D8 */ s8 s97D8;
    /* 0x97D9 */ u8 u97D9;
    /* 0x97DA */ u8 pad97DA[2];
    /* 0x97DC */ s32 s97DC;
    /* 0x97E0 */ s32 s97E0;
    /* 0x97E4 */ s8 s97E4;
    /* 0x97E8 */ s32 s97E8;
} Golbat49Game;
extern Golbat49Game *D_8610AD20; // PORT: the state (was s32 holding the block's address)

/* Function prototypes */
void func_86100020(s8 *arg0, u8 arg1, f32 arg2, f32 arg3, f32 arg4);
void func_861000B8_padding(void);
void func_86100120(void);
void func_861003A4(void);
void func_86100418(void);
void func_8610068C(void);
void func_86100728(void);
void func_86100790(void);
void func_861007D8(void);
void func_86100874(void);
void func_861008E8(void);
void func_86100A58(void);
void func_86100A58_padding(void);
s32 func_86100ACC(s32 a, SceneDirectionalLight *p);
s32 func_86100B34(s32 arg0, SceneDirectionalLight *arg1);
s32 func_86100BA0(s32 arg0, void *arg1);
void func_86100BE0(MinigameModelSlot *arg0);
void func_86100CFC(MinigameModelSlot *arg0);
void func_86100DA8(MinigameModelSlot *arg0);
void func_86100F1C(MinigameModelSlot *arg0, GolbatEntry *arg1, s32 arg2);
void func_8610109C(MinigameModelSlot *arg0, MinigameModelSlot *arg1);
void func_86101558(f32 *arg0, f32 *arg1);
void func_86101558_padding(void);
void func_8610167C(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 *arg6, f32 *arg7);
void func_86101BD8(f32 *arg0, f32 *arg1);
void func_86101E04(f32 arg0, f32 arg1, s32 arg2);
void func_861021A8(f32 *arg0, f32 *arg1);
void func_861023D4(void);
void func_861024C8(GolbatEntry *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4);
void func_86102908(GolbatEntry *arg0, void (*arg1)(GolbatEntry *));
void func_86102B30(GolbatEntry *arg0, f32 *arg1, f32 *arg2);
void func_86102B64(GolbatEntry *arg0, f32 *arg1, f32 *arg2);
void func_86102D50(GolbatEntry *arg0);
s32 func_86102E8C(GolbatEntry *arg0);
void func_86102FF0(void);
void func_86103194(void);
s32 func_8610320C(void);
void func_861034A8(MinigameModelSlot *arg0, s32 arg1);
void func_8610362C(void);
void func_86103B74(void);
void func_86103C48(void);
void func_861047CC(MinigameModelSlot *arg0);
void func_861048FC(GolbatEntry *p);
void func_86104948(void);
void func_861049C0(void);
void func_861049C0_padding(void);
void func_86104A3C(void);
void func_86104BEC(GolbatEntry *arg0);
void func_86104CAC(void);
void func_86105008(void);
void func_86105070(MinigameModelSlot *arg0, GolbatEntry *arg1);
void func_8610519C(void);
void func_86105204(void);
void func_861054B0(void);
void func_861056C0(GolbatEntry *arg0, MinigameModelSlot *arg1);
void func_86105928(MinigameModelSlot *arg0);
void func_86105950(void);
void func_86105AD8(s32 arg0, s32 arg1);
void func_86105CD8(void);
void func_86105F68(s32 arg0, s32 arg1);
s32 func_861060F8(MinigameModelSlot *arg0, MinigameModelSlot *arg1);
void func_86106710(void);
s32 func_86106C28(void);
void func_86106C54(void);
void func_86106E7C(s32 arg0, s32 arg1);
void func_86107150(void *arg0);
void func_86107208(void);
void func_86107360(void);
void func_861075DC(void);
void func_86107A10(void);
void func_86107A10_padding(void);
void func_86107A20(void);
void func_86108018(void);
void func_8610880C(void);
s32 func_86108A50(GolbatEntry **arg0);
void func_86108B14(GolbatEntry **arg0, GolbatEntry **arg1);
void func_86108B28(GolbatEntry **arg0, s32 arg1);
void func_86108C90(void);
void func_86108EE4(void);
void func_8610916C(void);
void func_86109318(void);
void func_86109394(void);
void func_86109404(void);
void func_86109510(void);
void func_86109864(void);
s32 fragment49_main(s32 arg0, void *arg1);
void func_86109AE0(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
void func_86109D64(s32 arg0, s32 arg1);
void func_86109F78(GolbatGlowPool *arg0, void *arg1);


void func_861000B8(MinigameModelSlot *arg0, u16 arg1);
void func_861001A0(void);
void func_86100E20(MinigameModelSlot *arg0, s32 arg1);
f32 func_861015AC(f32 arg0, f32 arg1);
f32 func_86101758(f32 arg0, f32 arg1);
s32 func_861018D8(f32 arg0, f32 arg1);
MinigameModelSlot *func_86101964(f32 arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5);
f32 func_86101AEC(MinigameModelSlot *arg0, f32 *arg1, f32 *arg2);
s32 func_86101F60(f32 *x_delta, f32 *y_delta, s32 clamp_y);
GolbatEntry *func_86102630(GolbatEntry *arg0);
void func_86102720(GolbatEntry *arg0, void (*arg1)(GolbatEntry *), f32 arg2);
s32 func_86102C08(GolbatEntry *arg0, s32 arg1);
s32 func_861044EC(GolbatEntry *arg0);
void func_86105508(void);
void func_86105C30(f32 arg0);
void func_86106044(f32 arg0);
void func_861061B0(s32 arg0);
s32 func_86106504(void *arg0);
void func_86106630(MinigameModelSlot *arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7);
void func_86106688(void);
void func_86107098(s32 arg0, void *arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7);
void func_861072AC(f32 arg0);
void func_861086AC(void);
void func_86108BE0(GolbatEntry **arg0, u32 arg1);
void func_861094BC(s32 arg0);
void func_861095EC(void);
void func_86109EAC(GolbatGlowPool *arg0, s32 arg1, MinigameModelSlot *arg2);


/* Decomp additions (sync): types and declarations the port header did not have yet. */
typedef struct {
    u8 time;
    u8 param;
    u8 kind;
    u8 pad;
} Event86100418;
typedef struct {
    u8 unk_00[0xC];
    s32 flags;
    u8 unk_10[0x17C];
} Golbat49Slot; /* 0x18C bytes */
/* Game context that D_8610AD20 holds the address of (D_8610AD20 is an s32). */
typedef struct {
    /* 0x0000 */ s32 unk_00;
    /* 0x0004 */ u8 pad0004[0x34];
    /* 0x0038 */ s32 unk_38;
    /* 0x003C */ s32 mode;
    /* 0x0040 */ s32 unk_40;
    /* 0x0044 */ u8 pad0044[8];
    /* 0x004C */ s32 unk_4C;
    /* 0x0050 */ u8 pad0050[0x670];
    /* 0x06C0 */ s32 unk_6C0;
    /* 0x06C4 */ s32 unk_6C4;
    /* 0x06C8 */ s32 unk_6C8;
    /* 0x06CC */ u8 pad06CC[0x10];
    /* 0x06DC */ s32 unk_6DC;
    /* 0x06E0 */ s32 unk_6E0;
    /* 0x06E4 */ s32 unk_6E4;
    /* 0x06E8 */ u8 pad06E8[0x14];
    /* 0x06FC */ Golbat49Slot slots[4];
    /* 0x0D2C */ u8 pad0D2C[0x8DE0 - 0xD2C];
    /* 0x8DE0 */ E8610 entries[4];
    /* 0x8E90 */ u8 pad8E90[0x8F18 - 0x8E90];
    /* 0x8F18 */ s32 unk_8F18;
    /* 0x8F1C */ u8 pad8F1C[8];
    /* 0x8F24 */ f32 timer;
    /* 0x8F28 */ s32 sequence[42];
    /* 0x8FD0 */ Event86100418 *current;
    /* 0x8FD4 */ s32 index;
    /* 0x8FD8 */ u8 pad8FD8[0x96F4 - 0x8FD8];
    /* 0x96F4 */ s32 unk_96F4;
    /* 0x96F8 */ s32 unk_96F8;
    /* 0x96FC */ s32 unk_96FC;
    /* 0x9700 */ s32 unk_9700;
    /* 0x9704 */ u8 pad9704[0x9724 - 0x9704];
    /* 0x9724 */ s32 unk_9724;
    /* 0x9728 */ u8 pad9728[0x9768 - 0x9728];
    /* 0x9768 */ f32 f9768;
    f32 f976C;
    f32 f9770;
    f32 f9774;
    f32 f9778;
    f32 f977C;
    u8 s9780;
    s8 s9781;
    s8 s9782;
    s8 s9783;
    f32 f9784;
    f32 f9788;
    f32 f978C;
    f32 f9790;
    f32 f9794;
    f32 f9798;
    f32 f979C;
    f32 f97A0;
    f32 f97A4;
    f32 f97A8;
    f32 f97AC;
    f32 f97B0;
    s32 f97B4;
    s32 f97B8;
    s32 f97BC;
    f32 f97C0;
    f32 f97C4;
    f32 f97C8;
    f32 f97CC;
    f32 f97D0;
    f32 f97D4;
    s8 s97D8;
    u8 s97D9;
    u8 pad97DA[2];
    s32 unk_97DC;
    s32 unk_97E0;
    s8 s97E4;
    u8 pad97E5[3];
    s32 unk_97E8;
} Golbat49Context;

#endif // _FRAGMENT49_H_
