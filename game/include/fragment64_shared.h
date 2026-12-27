#ifndef FRAGMENT64_SHARED_H
#define FRAGMENT64_SHARED_H

#include "global.h"
#include "geo.h"

/*
 * Entry of the update list run by func_87F0277C (//@src/fragments/minigame_shared_library/fragment64_324FB0.c): for each
 * entry with bit 0 of unk_0C set it calls unk_08 and increments unk_1C. D_87F119DC is the entry being
 * updated; the update callbacks of fragments 49-64 read their entry through it. unk_20 points to
 * data owned by the entry's fragment. Layout from the accesses in those fragments; unlisted bytes
 * are not accessed through D_87F119DC.
 */
typedef struct unk_func_87F0277C {
    /* 0x00 */ struct unk_func_87F0277C *unk_00;
    /* 0x04 */ struct unk_func_87F0277C *unk_04;
    /* 0x08 */ void (*unk_08)(void);
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ S1_Vec3f unk_10;
    /* 0x1C */ s32 unk_1C;
    /* 0x20 */ void *unk_20;
    /* 0x24 */ u8 unk_24;
    /* 0x25 */ u8 unk_25;
    /* 0x26 */ char unk_26[0x12];
    /* 0x38 */ void *unk_38;
    /* 0x3C */ char unk_3C[0x4];
    /* 0x40 */ u8 unk_40;
    /* 0x41 */ u8 unk_41;
    /* 0x42 */ S1_Vec3s unk_42;
    /* 0x48 */ S1_Vec3f unk_48;
    /* 0x54 */ S1_Vec3f unk_54;
    /* 0x60 */ u8 unk_60;
    /* 0x61 */ u8 unk_61;
    /* 0x62 */ u8 unk_62;
    /* 0x63 */ u8 unk_63;
    /* 0x64 */ s16 unk_64;
    /* 0x66 */ char unk_66[0x2];
    /* 0x68 */ void *unk_68;
    /* 0x6C */ s32 unk_6C;
    /* 0x70 */ char unk_70[0xC];
    /* 0x7C */ s32 unk_7C;
    /* 0x80 */ char unk_80[0x44];
    /* 0xC4 */ s32 unk_C4;
} unk_func_87F0277C;

/* PORT: the pooled model object behind unk_func_87F0277C, as a host struct: the list links, the update callback and
 * its state (N64 0x00-0x23), then the model object (S1_unk_D_86002F58_004_000, N64 0x24-0x18B), whose fields
 * unk_func_87F0277C flattens (unk_24 = model.unk_000.unk_00, unk_38 = model.unk_000.unk_14, ...). 0x18C bytes on the
 * N64; the pools (F2684State) step by sizeof(MinigameModelSlot). */
typedef struct MinigameModelSlot {
    /* 0x00 */ struct MinigameModelSlot *prev;
    /* 0x04 */ struct MinigameModelSlot *next;
    /* 0x08 */ void (*update)(void); // func_87F0277C calls it with D_87F119DC = this slot
    /* 0x0C */ s32 flags;            // bit 0: in use
    /* 0x10 */ S1_Vec3f unk_10;
    /* 0x1C */ s32 frames;           // counted by func_87F0277C
    /* 0x20 */ union {
        void *data;    // owned by the slot's fragment
        s32 dataIndex; // or an index (a player, a table row), as some fragments keep there
    };
    /* 0x24 */ S1_unk_D_86002F58_004_000 model;
} MinigameModelSlot;

/* PORT: the pool of MinigameModelSlot (func_87F0252C): the slots array, and the in-use list in allocation order.
 * 0x14 bytes on the N64. */
typedef struct F2684State {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 used;
    /* 0x08 */ MinigameModelSlot *items;
    /* 0x0C */ MinigameModelSlot *head;
    /* 0x10 */ MinigameModelSlot *tail;
} F2684State;

/* PORT: one record of the pool func_87F034F0 builds (32 bytes on the N64; slot->data points here): a sprite effect
 * stepped by func_87F03730, optionally following a model (target). */
typedef struct F34F0Record {
    /* 0x00 */ struct F34F0Pool *owner;
    /* 0x04 */ S1_Vec3f pos;            // offset from the target when there is one
    /* 0x10 */ S1_unk_D_86002F58_004_000 *target;
    /* 0x14 */ s32 life;                // frames
    /* 0x18 */ u16 stamp;               // D_80094904 when last stepped
    /* 0x1A */ u16 age;                 // frames, picks the texture variant
    /* 0x1C */ u8 kind;                 // 0 or 1: picks the geo and textures
} F34F0Record;

/* PORT: the pool of those records (func_87F034F0): 0x24 bytes on the N64. */
typedef struct F34F0Pool {
    /* 0x00 */ F2684State pool;
    /* 0x14 */ MinigameModelSlot *slots;
    /* 0x18 */ F34F0Record *records;
    /* 0x1C */ void *geo[2];            // by kind
} F34F0Pool;

typedef struct {
    s32 mode;
    f32 x, y, width, velocity;
    Color_RGBA8 color;
    s32 frame;
} Fragment64MotionState;

typedef struct {
    u8 unk_00[10];
    s16 unk_0A;
} Fragment64ModelPosition;

/* PORT: the mini-games' input reader (func_87F0E390 / func_87F0E524), as a host struct: 0xC bytes on the N64, whose
 * offsets are given. With no player on any port (session byte 0x2182), it counts frames and, past the caller's
 * limit, presses every button once (0xFFFF). */
typedef struct MinigameInput {
    /* 0x0 */ s32 idleFrames;
    /* 0x4 */ u8 *session;  // byte 0x2182: the ports players hold
    /* 0x8 */ s8 port;      // the port that pressed, -1 none (func_87F0E650)
} MinigameInput;

typedef struct {
    void *archives[4];                                // UiScript_Load(0x5D + i): the UI scripts
    union {
        Fragment64ModelPosition *trees[4];             // UiScript_Build of each script
        struct {
            Fragment64ModelPosition *model_one, *model_two, *model_three, *default_model;
        };
    };
    s32 status;                                       // UiScript_LoadResources of each script, ORed
    Fragment64ModelPosition * model;
    f32 y, velocity;
    s32 wait_frames, elapsed_frames, flags;
    Fragment64MotionState panel;
    MinigameInput input; // PORT: 24 bytes on the host (was u8[12]); Fragment64_UpdateBounceAndConfirm writes it
} Fragment64PanelState;

/* PORT: the pre-game countdown (D_87F11768 = &D_87F11770; func_87F00030 sets it up, func_87F006BC steps it,
 * func_87F0085C prints "%d" while count > 0 and "GO" at 0). 0x1C4 bytes on the N64; holds pointers, so typed. */
typedef struct MinigameCountdown {
    /* 0x000 */ s32 framesPerCount; // 20
    /* 0x004 */ s32 timer;          // framesPerCount * 5, counted down
    /* 0x008 */ s32 flags;          // bit 0: finished, bit 1: running
    /* 0x00C */ s32 state;          // returned by func_87F006BC: 1 counting, 2 at one, 3 at "GO"
    /* 0x010 */ s32 count;          // timer / framesPerCount
    /* 0x014 */ f32 fraction;       // progress through the current count
    /* 0x018 */ Gfx *countDL;       // drawn while count > 0 (func_87F003F8)
    /* 0x01C */ Gfx *finalDL;       // drawn at count 0
    /* 0x020 */ F2684State pool;    // one model slot
    /* 0x034 */ MinigameModelSlot slots[1];
    /* 0x1C0 */ void *geo;          // process_geo_layout(D_87F0F5B8)
} MinigameCountdown;

/* PORT: a twinkle (func_87F0328C, fragment64_325920): a pulsing six-pointed star glint drawn with texture file 147
 * entry 0 (32x32 IA8; the main-menu cursor trail uses the same texture). A slot's record. Its scalars stay at their N64 offsets, which
 * mini-games write directly (colours at 0x10, damping 0x18, velocity 0x20); the two pointers moved to the end.
 * 0x34 bytes on the N64. */
typedef struct MinigameTwinkle {
    /* 0x00 */ f32 size;
    /* 0x04 */ s32 life;            // frames
    /* 0x08 */ u32 unk_08;          // N64: the owner pool (now `owner`)
    /* 0x0C */ u8 mode;             // 0 drift, 1 fall, 2 orbit `target` in view space, 3 orbit flat
    /* 0x0D */ u8 unk_0D;
    /* 0x0E */ u16 stamp;           // the last frame counted (D_80094904)
    /* 0x10 */ u8 environment[4];   // r, g, b, a
    /* 0x14 */ u8 primitive[4];
    /* 0x18 */ f32 damping;
    /* 0x1C */ s16 spin;
    /* 0x1E */ u8 unk_1E[2];
    /* 0x20 */ f32 velocity[3];
    /* 0x2C */ u32 unk_2C;          // N64: the target model (now `target`)
    /* 0x30 */ f32 radius;
    struct MinigameTwinklePool *owner;
    struct S1_unk_D_86002F58_004_000 *target;
} MinigameTwinkle;

/* The twinkle pool (func_87F02CE0): 0x20 bytes on the N64. */
typedef struct MinigameTwinklePool {
    /* 0x00 */ F2684State pool;
    /* 0x14 */ MinigameModelSlot *slots;
    /* 0x18 */ MinigameTwinkle *records;
    /* 0x1C */ void *geo;
} MinigameTwinklePool;

/* PORT: an effect sprite (func_87F03F38, fragment64_326820): a slot's record, drawn with texture file 159 (func_87F04018).
 * Scalars stay at their N64 offsets; the owner pointer moved to the end. 0x20 bytes on the N64. */
typedef struct MinigameFx {
    /* 0x00 */ f32 size;
    /* 0x04 */ s32 life;            // frames
    /* 0x08 */ u32 unk_08;          // N64: the owner pool (now `owner`)
    /* 0x0C */ u8 mode;
    /* 0x0D */ u8 unk_0D;
    /* 0x0E */ u16 stamp;           // the last frame counted (D_80094904)
    /* 0x10 */ Color_RGBA8 environment;
    /* 0x14 */ s16 spin;
    /* 0x16 */ u8 unk_16[2];
    /* 0x18 */ f32 scaleStep;       // scale multiplier per frame
    /* 0x1C */ u16 frame;           // high byte picks the texture entry (D_87F0F670)
    /* 0x1E */ u16 frameStep;
    struct MinigameFxPool *owner;
} MinigameFx;

/* The effect pool (func_87F03BB0): 0x20 bytes on the N64. */
typedef struct MinigameFxPool {
    /* 0x00 */ F2684State pool;
    /* 0x14 */ MinigameModelSlot *slots;
    /* 0x18 */ MinigameFx *records;
    /* 0x1C */ void *geo;
} MinigameFxPool;

/* A panel colour: named bytes in N64 (big-endian word) order. Set it by byte (func_87F0BD30), never as .packed. */
typedef union SlotPanelColor {
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    } channels;
    u32 packed;
} SlotPanelColor;

typedef struct SlotPanelBackground {
    u16 width;
    u16 height;
    SlotPanelColor color;
} SlotPanelBackground;
void func_87F0BD30(SlotPanelBackground *arg0, u16 arg1, u16 arg2, s32 arg3);
void func_87F0BD48(SlotPanelBackground *arg0);

// The pool API (func_87F0252C ...) is declared in port_types.h

/* PORT: a panel drawn into its own picture (func_87F0AEC0), as a host struct: 0x10 bytes on the N64. func_87F0ADE0
 * gives every slot of a MinigameRenderPool one of these through model.unk_000.unk_14; func_87F0AF4C points the
 * colour image at each in-use slot's picture and calls its draw callback, and the model's material callback then
 * maps the picture onto the slot's quad (segment 0xF = image->img_p, the list = displayList). */
typedef struct MinigameRenderData {
    /* 0x0 */ Gfx *displayList;                          // the textured quad (func_87F08E7C)
    /* 0x4 */ GfxImage *image;                           // the picture (GfxImage_Allocate)
    /* 0x8 */ void (*draw)(struct MinigameRenderData *); // draws into image
    /* 0xC */ void *data;                                // the caller's object
} MinigameRenderData;

/* PORT: a pool of MinigameModelSlot whose slots are pictures (func_87F0ADE0): 0x18 bytes on the N64. */
typedef struct MinigameRenderPool {
    /* 0x00 */ F2684State pool;
    /* 0x14 */ MinigameRenderData *data; // count of them, one a slot
} MinigameRenderPool;

void func_87F0ADE0(MinigameRenderPool *arg0, u32 count);
MinigameModelSlot *func_87F0AEC0(MinigameRenderPool *arg0, void (*update)(void), s32 segment, s32 width, s32 height,
                                 void (*draw)(MinigameRenderData *), void *data);
void func_87F0AF4C(MinigameRenderPool *arg0);

/* PORT: a player's record in the mini-game session (N64 session + 0x2190 + i * 0x18; the session itself is read at
 * N64 offsets). The flags byte holds what the decomp read as bits 15..13 of the word at 0x14 (big-endian): use the
 * byte on the host, since a bitfield or a word shift would pick other bits there. */
typedef struct MinigamePlayerRecord {
    /* 0x00 */ s32 score;
    /* 0x04 */ u8 unk_04[0x12];
    /* 0x16 */ u8 flags; // MG_PLAYER_*
    /* 0x17 */ u8 unk_17;
} MinigamePlayerRecord;
#define MG_PLAYER_SELECTED 0x80 // word bit 15 (the decomp's "marked" / "selected")
#define MG_PLAYER_TESTED 0x40   // word bit 14: (w << 17) >> 31
#define MG_PLAYER_FLAG20 0x20   // word bit 13: (w << 18) >> 31
#define MG_SESSION_PLAYER(session, i) ((MinigamePlayerRecord *)((u8 *)(session) + 0x2190 + (i) * 0x18))

/* PORT: the pool of little effect models of fragment63_312AE0 (func_87E11E48), as host structs; N64 offsets given. */
typedef struct MinigameEffectPool {
    /* 0x00 */ F2684State pool;
    /* 0x14 */ Gfx *displayList; // func_87F08E3C
    /* 0x18 */ void *geo;        // process_geo_layout(D_87E1AAE0)
} MinigameEffectPool;            // 0x1C bytes on the N64
typedef struct MinigameEffectRecord {
    /* 0x00 */ s32 player;
    /* 0x04 */ u8 motion[0x88];  // func_87F0B1A4's record; its word at 0x84 (record 0x88) is nonzero while moving
    /* 0x8C */ s32 frame;
    /* 0x90 */ MinigameEffectPool *owner;
    /* 0x94 */ void (*update)(void);
} MinigameEffectRecord;          // 0x98 bytes on the N64

/* PORT: the players' highlight (func_87F0D48C, fragment64_32FE10): a colour cycling through D_87F112F4 and a model
 * pool of player rings. 0x28 bytes on the N64, whose offsets are given. Mini-games that embed it in a state blob
 * at an N64 offset (furret +0xF8, donphan +0x74, golbat +4, hitmontop +0x74F0) need that blob typed too. */
typedef struct MinigamePlayerGlow {
    /* 0x00 */ u8 *session;        // the player records at 0x2190 (MG_SESSION_PLAYER)
    /* 0x04 */ s32 frame;
    /* 0x08 */ SlotPanelColor color; // set by byte (func_87F0D1A8)
    /* 0x0C */ F2684State pool;
    /* 0x20 */ void *geo;
    /* 0x24 */ Gfx *displayList;
} MinigamePlayerGlow;

/* One ring's callback data (a slot's model.unk_000.unk_14; 0xC bytes on the N64). */
typedef struct MinigamePlayerGlowRing {
    /* 0x0 */ s32 player;
    /* 0x4 */ struct S1_unk_D_86002F58_004_000 *source; // the model the ring follows
    /* 0x8 */ MinigamePlayerGlow *owner;
} MinigamePlayerGlowRing;

/* PORT: a player's badge (func_87F029EC, fragment64_324FB0): the shield-shaped tag above a mini-game player's model,
 * drawn with texture file 0x1B2 (36x28 RGBA32: entry 1 is a grey "COM", entry 6 a blue "1P"; dumped from the port).
 * 0x18 bytes on the N64, whose offsets are given; the anchor was a 4-byte pointer. */
typedef struct MinigamePlayerBadge {
    /* 0x00 */ struct S1_unk_D_86002F58_004_000 *anchor; // the model whose position it follows, NULL: only the offset
    /* 0x04 */ Vec3f offset;
    /* 0x10 */ u8 player;                               // the port, 0-3: the texture entry is taken from D_87F0F640/50[player]
    /* 0x11 */ u8 human;                                // 1 << player if that port is a human (session byte 0x2182): D_87F0F650
    /* 0x12 */ u8 color[4];                             // env colour, R G B A
} MinigamePlayerBadge;

/* PORT: the four badges of a mini-game (func_87F029B8): 0x20 bytes on the N64, the layout of MinigameTwinklePool. */
typedef struct MinigamePlayerBadgePool {
    /* 0x00 */ F2684State pool;
    /* 0x14 */ MinigameModelSlot *slots;
    /* 0x18 */ MinigamePlayerBadge *badges;
    /* 0x1C */ void *geo;       // process_geo_layout(D_87F0F728)
} MinigamePlayerBadgePool;

u8 *func_87F0D1A0(MinigamePlayerGlow *arg0);
void func_87F0D44C(MinigamePlayerGlow *arg0);

extern void *D_87F119DC; // PORT: untyped (was unk_func_87F0277C *): the fragments read this object at N64 byte offsets, and unk_func_87F0277C has pointer fields

/* Queue state func_87F0277C (//@src/fragments/minigame_shared_library/fragment64_324FB0.c) stores in D_87F119D8;
 * its type is unknown. */
extern void *D_87F119D8;


/* Byte buffer in fragment 64's overlay that fragments 47-61 pass to ModelRenderer_AttachDisplayObjectTo/func_87F0252C
 * (every use is address-only). */
extern S1_GraphNode D_87F15B70[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized

/* Scene buffer passed as the output buffer to func_87F0D48C in fragments 49/59 (decayed);
 * fragment64 hands its address to GeoNode_CreateContainer/func_87F029EC. */
extern S1_GraphNode D_87F119C0[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized



/* The in-game menu of UI script 0x75 (func_87F01F34 builds it, func_87F02104 runs it: three options cycled with up and
 * down, START picks; its images read "Play again", "Play a different game", "Quit" (seen in Delibird's results, port
 * and ares); mini-games call it when START is pressed mid-game). PORT: as a host struct, N64 offsets given
 * (the decomp's unk_D_87F11980, completed); its storage is D_87F11988. Name its options once their text is checked. */
typedef struct unk_D_87F11980 {
    /* 0x00 */ void *archive;           // UiScript_Load(0x75)
    /* 0x04 */ struct UiNode *tree;     // UiScript_Build
    /* 0x08 */ s32 status;              // UiScript_LoadResources
    /* 0x0C */ s32 selected;            // 1..3
    /* 0x10 */ u32 flags;               // 0x10000000: reset on the next update (save the controllers' flags)
    /* 0x14 */ MinigameInput input;     // input.session (N64 0x18) is the session
    /* 0x20 */ u16 controllerFlags[4];  // ControllerState.flags saved while the menu is open
    /* 0x28 */ u8 alpha;                // fades in by 0x14 a frame up to 0xB4
} unk_D_87F11980;
extern unk_D_87F11980 *D_87F11980; // PORT: typed (was a byte view read at N64 offsets)
extern unk_D_87F11980 D_87F11988;  // PORT: host-sized storage (was u8 in variables.h)
/* PORT: the instructions screen shown before each mini-game (func_87F06EAC, fragment64_3290A0: the title, the four
 * player rows with their 1P-4P / COM badge, name and colour, the rules text and the controls), as a host struct. The
 * mini-games embed it in their state. 0x38 bytes on the N64. */
typedef struct MinigameInstructions {
    /* 0x00 */ void *archive;            // UiScript_Load(game): the screen's UI script
    /* 0x04 */ struct UiNode *tree;      // UiScript_Build: its node tree (nodes looked up by id, e.g. 'PM1C')
    /* 0x08 */ u32 status;               // UiScript_LoadResources; bits 0-1 set once built
    /* 0x0C */ void *geo;                // D_87F10D00: the 3D scene behind the panel
    /* 0x10 */ u8 humanPorts;            // session byte 0x2182: bit i draws badge 1P+i, else COM (texture 0x1AB)
    /* 0x14 */ const char *names[4];     // each row's mon name: its Game Boy nickname (record + 0x38), or a name from
                                         // text file 0x44 ("PICHUP", "PICHUR".. in ares for COM rows)
    /* 0x24 */ s8 fromGameBoy[4];        // the row's mon came from a Game Boy party (draws texture 0x1AC over it)
    /* 0x28 */ u32 frames;
    /* 0x2C */ MinigameInput input;
} MinigameInstructions;

void func_87F0E390(MinigameInput *arg0, u8 *arg1);
u16 func_87F0E39C(MinigameInput *arg0, s32 arg1, s32 arg2);
s32 func_87F0E420(MinigameInput *arg0, s32 arg1, s32 arg2);
void func_87F0E504(MinigameInput *arg0, s32 arg1);
s32 func_87F0E524(MinigameInput *arg0, s32 arg1, s32 arg2);
s32 WidgetTree_RunMessagePanelSilent_fragment64(MinigameInput *arg0, s32 arg1);
s32 func_87F0E610(MinigameInput *arg0, s32 arg1);
s32 func_87F0E630(MinigameInput *arg0, s32 arg1);
s8 func_87F0E650(MinigameInput *arg0);
/* PORT: one parameter of the mini-games' debug tuning panel (func_87F04314 adds it, func_87F04894 edits it with the
 * stick and C buttons, func_87F05204 draws it): the callers label them "GRAVITY", "SP DEC", "CAM LOK X" (furret),
 * "SCROLL SPD", "FLAP TYPE" (golbat). 0x1C bytes on the N64, whose offsets are given; the four pointers were words. */
typedef struct MinigameDebugParam {
    /* 0x00 */ s8 labelColumn;   // grid cell of the label (7 x 10 pixel cells)
    /* 0x01 */ s8 labelRow;
    /* 0x04 */ const char *label;
    /* 0x08 */ s8 column;        // grid cell of the value's last digit
    /* 0x09 */ s8 row;
    /* 0x0A */ s8 kind;          // 0 free, 1 label only, 2 s8, 3 u8, 4 s16, 5 u16, 6/8 s32, 7/9 u32, 10 f32, 11 f64
    /* 0x0B */ s8 width;         // digits left of the point the cursor may edit
    /* 0x0C */ s8 decimals;      // digits right of it
    /* 0x10 */ void *value;
    /* 0x14 */ void *min;
    /* 0x18 */ void *max;
} MinigameDebugParam;

/* PORT: the panel's parameters and its 38 x 19 grid of parameter indices (-1 empty), per bank (3; L / R switch).
 * C-owned at host size (u8 blocks of 3 * 0xA80 and 3 * 0xB48 bytes on the N64). */
extern MinigameDebugParam D_87F13BD8[3][0x60];
extern s32 D_87F11A00[3][38 * 19];
s32 func_87F04314(s16 bank, s8 labelColumn, s8 labelRow, const char *label, s8 column, s8 row, s8 kind, s8 width,
                  s8 decimals, void *value, void *min, void *max);

#endif // FRAGMENT64_SHARED_H
