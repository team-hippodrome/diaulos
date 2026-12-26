#ifndef _FRAGMENT63_H_
#define _FRAGMENT63_H_

#include "global.h"
#include "color_adjustment.h"
#include "fragment64_shared.h"
#include "47580.h"
#include "4EE50.h"
#include "4F800.h"
#include "controller.h"

/* PORT: the select screen's view block (func_87E1144C; D_87E1BA20->unk_24C8), as a host struct: 0x93C bytes on the
 * N64, whose offsets are given. Its UI trees, model pool and geo root hold host pointers. */
typedef struct MinigameSelectTree {
    /* 0x00 */ struct UiNode *tree; // UiScript_Build
    /* 0x04 */ u8 alpha;            // faded by func_87E11534; drawn while nonzero (func_87E11A5C)
} MinigameSelectTree;               // 8 bytes on the N64

/* An idle animation (func_87E0FBB4 blinks, func_87E0FC90/func_87E0FDB4 sequences); 0x18 bytes, all words. */
typedef struct MinigameSelectIdle {
    /* 0x00 */ u32 sequenceTimer;
    /* 0x04 */ u32 blinkTimer;
    /* 0x08 */ u32 blinkFrame;
    /* 0x0C */ u32 sequence;      // index into a MinigameSelectSequence table
    /* 0x10 */ s32 sequenceFrame; // -1 when idle
    /* 0x14 */ u32 flags;         // bit 0 blinking, bit 1 playing a sequence
} MinigameSelectIdle;

typedef struct MinigameSelectSequence {
    /* 0x00 */ u32 *frames;
    /* 0x04 */ u32 count;
} MinigameSelectSequence; // 8 bytes on the N64 (D_87E1A870, D_87E1A988, D_87E1AA10)

typedef struct MinigameSelectStick {
    /* 0x00 */ u32 frames;
    /* 0x04 */ u32 state; // func_87E0F740
} MinigameSelectStick;

typedef struct MinigameSelectView {
    /* 0x000 */ u8 *text;      // message being typed out (func_87E0F188 / func_87E0F1C4)
    /* 0x004 */ u8 textActive; // bit 0
    /* 0x006 */ s16 textPos;
    /* 0x008 */ s32 unk_08;
    /* 0x00C */ s32 unk_0C;
    /* 0x010 */ s32 unk_10;
    /* 0x014 */ s32 unk_14;
    /* 0x018 */ s32 unk_18;
    /* 0x01C */ MinigameSelectTree unk_1C[2];
    /* 0x02C */ MinigameSelectTree unk_2C[50];
    /* 0x1BC */ MinigameSelectTree unk_1BC[4];
    /* 0x1DC */ MinigameSelectTree unk_1DC[1];
    /* 0x1E4 */ MinigameSelectIdle unk_1E4;
    /* 0x1FC */ MinigameSelectIdle unk_1FC;
    /* 0x214 */ MinigameSelectIdle unk_214;
    /* 0x22C */ struct FontItemGroup fontGroups[9]; // Font_ClearItemGroups
    /* 0x2BC */ s32 errors;    // UiScript_LoadResources results, read by fragment63_303990.c
    /* 0x2C0 */ s32 frame;
    /* 0x2C4 */ u8 *session;   // read at N64 offsets (0x2182 ...)
    /* 0x2C8 */ F2684State pool;
    /* 0x2DC */ MinigameModelSlot slots[4];
    /* 0x90C */ void *modelData; // process_geo_layout, passed to Model_InitDisplayObject
    /* 0x910 */ s32 unk_910;     // func_87F08DF8
    /* 0x914 */ MinigameSelectStick sticks[4];
    /* 0x934 */ void *geoRoot;
    /* 0x938 */ s8 cursor;
    /* 0x93A */ u16 unk_93A;     // Save_GetQuizBestScore
} MinigameSelectView;
extern MinigameSelectView *D_87E1EBB8;



/* PORT: the select screen's four-card menu (func_87E02794; D_87E1BA20->unk_28, D_87E1EB50), as a host struct: 0x288
 * bytes on the N64, whose offsets are given. The choice goes to the session's byte 0x2180. */
typedef struct MinigameSelectCard {
    /* 0x00 */ s32 frame;
    /* 0x04 */ s32 kind;
    /* 0x08 */ Gfx *displayList; // func_87F08E7C
    /* 0x0C */ void *image;      // render target (GfxImage_Allocate)
    /* 0x10 */ u8 motion[0x88];  // func_87F0B1A4's interpolation record; its word at 0x84 is nonzero while moving
} MinigameSelectCard;           // 0x98 bytes on the N64

typedef struct MinigameSelectCardMenu {
    /* 0x000 */ s32 phase;
    /* 0x004 */ s32 selected;
    /* 0x008 */ F2684State pool;
    /* 0x01C */ MinigameSelectCard cards[4];
    /* 0x27C */ void *modelData;
    /* 0x280 */ u8 *session;
    /* 0x284 */ s8 column;
    /* 0x285 */ s8 row;
} MinigameSelectCardMenu;


/* PORT: the select screen's four-level menu (func_87E04ED4; D_87E1BA20->unk_4B8, D_87E1EB80), as a host struct:
 * 0x27C bytes on the N64, whose offsets are given. The choice goes to the session's byte 0x2181, in reverse order. */
typedef struct MinigameSelectLevelCard {
    /* 0x00 */ s32 index;
    /* 0x04 */ void *image;      // render target (GfxImage_Allocate), drawn by func_87E05258
    /* 0x08 */ Gfx *displayList; // func_87F08E7C
    /* 0x0C */ u8 motion[0x88];  // func_87F0B1A4's interpolation record; its word at 0x84 is nonzero while moving
} MinigameSelectLevelCard;      // 0x94 bytes on the N64

typedef struct MinigameSelectLevelMenu {
    /* 0x000 */ s32 phase;
    /* 0x004 */ s32 selected;
    /* 0x008 */ F2684State pool;
    /* 0x01C */ MinigameSelectLevelCard cards[4];
    /* 0x26C */ void *modelData; // process_geo_layout
    /* 0x270 */ u8 *session;
    /* 0x274 */ u16 unlocks[4];  // func_8005493C: the saved unlock flags; bit 2 of [0] opens the first level
} MinigameSelectLevelMenu;

/* PORT: the select screen's twelve-game picker (func_87E078DC; D_87E1BA20->unk_734, D_87E1EB90), as host structs:
 * 0x190 bytes on the N64, whose offsets are given. The choice goes to the session's byte 0x2183. */
typedef struct MinigameSelectGameCard {
    /* 0x00 */ u8 motion[0x88];  // func_87F0B1A4's interpolation record; its word at 0x84 is nonzero while moving
    /* 0x88 */ s32 unk_88;       // passed to func_87E067F0, which ignores it
    /* 0x8C */ Gfx *displayList; // func_87F08E7C
    /* 0x90 */ void *image;      // render target (GfxImage_Allocate), drawn by func_87E06808
    /* 0x94 */ f32 unk_94;
    /* 0x98 */ s8 index;
} MinigameSelectGameCard;       // 0x9C bytes on the N64

typedef struct MinigameSelectGamePokemon {
    /* 0x00 */ s32 game;         // the game whose Pokémon it shows (-1 none)
    /* 0x04 */ s32 which;        // 0 or 1: D_87E19F64[game][which]
    /* 0x08 */ u8 motion[0x88];
    /* 0x90 */ SceneLoadContext *icon; // PokeIcon_AllocLoadContext
} MinigameSelectGamePokemon;    // 0x94 bytes on the N64

/* One Pokémon pose of D_87E19F64 (ROM data, 0x44 bytes, no pointers). */
typedef struct MinigameSelectPokemonPose {
    /* 0x00 */ s32 species;
    /* 0x04 */ s32 animations[4];    // the first, then one at random each time it finishes
    /* 0x14 */ s32 chosenAnimation;  // once the game is confirmed
    /* 0x18 */ s32 eventTracks[4];   // paired with animations[]
    /* 0x28 */ s32 idleEventTrack;   // now and then (5%)
    /* 0x2C */ f32 scale;
    /* 0x30 */ Vec3s rotation;
    /* 0x38 */ Vec3f position;
} MinigameSelectPokemonPose;

typedef struct MinigameSelectGameCursor {
    /* 0x00 */ s32 kind;             // 0 the cursor, 1 its shadow
    /* 0x04 */ MinigameModelSlot *slot;
    /* 0x08 */ MinigameModelSlot *target; // the card the cursor sits on; the cursor, for the shadow
    /* 0x0C */ void *texture;        // ResourceManager_GetTexture
    /* 0x10 */ Gfx *displayList;
    /* 0x14 */ u8 motion[0x88];
} MinigameSelectGameCursor;     // 0x9C bytes on the N64

typedef struct MinigameSelectGameIcon {
    /* 0x0 */ void *texture;         // ResourceManager_GetTexture
    /* 0x4 */ u8 alpha;
} MinigameSelectGameIcon;       // 8 bytes on the N64

typedef struct MinigameSelectGameBanner {
    /* 0x00 */ Gfx *displayList;
    /* 0x04 */ void *image;          // render target, drawn by func_87E0664C
    /* 0x08 */ u8 motion[0x88];
    /* 0x90 */ MinigameSelectGameIcon icons[12];
} MinigameSelectGameBanner;

typedef struct MinigameSelectGameMenu {
    /* 0x000 */ u32 frame;
    /* 0x004 */ s32 phase;
    /* 0x008 */ s32 selected;
    /* 0x00C */ s32 target;          // the game the computer steps toward (func_87E07A2C)
    /* 0x010 */ u8 unk_10[8];
    /* 0x018 */ F2684State pool;        // the banner and the twelve cards
    /* 0x02C */ F2684State pokemonPool;
    /* 0x040 */ F2684State cursorPool;
    /* 0x054 */ MinigameModelSlot *cursorSlot;
    /* 0x058 */ MinigameSelectGameBanner banner;
    /* 0x148 */ SlotPanelBackground panel; // func_87F0BD30, drawn by func_87F0BD48
    /* 0x150 */ MinigameSelectGameCard *cards;        // 12
    /* 0x154 */ MinigameSelectGamePokemon *pokemon;   // 2
    /* 0x158 */ MinigameSelectGameCursor *cursors;    // 2
    /* 0x15C */ u8 unk_15C[4];
    /* 0x160 */ void *bannerModel;   // process_geo_layout
    /* 0x164 */ void *cardModel;
    /* 0x168 */ void *cursorModel;
    /* 0x16C */ u8 unk_16C[4];
    /* 0x170 */ u8 *session;
    /* 0x174 */ s32 mode;            // 0 a roulette picks the game, 1 a player (or the computer) chooses
    /* 0x178 */ s32 port;            // the choosing controller
    /* 0x17C */ u32 timer;
    /* 0x180 */ s32 steps;
    /* 0x184 */ s32 stepsNeeded;
    /* 0x188 */ u32 roulettePhase;
    /* 0x18C */ u8 flags;            // bit 7: confirmed
} MinigameSelectGameMenu;

/* PORT: the four score panels of fragment63_310270 (main menu N64 +0x8C), as host structs; N64 offsets given. */
typedef struct MinigameScoreMark {
    /* 0x0 */ u8 flags;           // 1 shown, 2 pulsing (new), 4 dimmed (lost), 8 a place to fill
    /* 0x1 */ u8 unk_01[3];
    /* 0x4 */ union {
        SlotPanelColor color;     // while drawn
        s32 value;                // -1 after a reset
    };
} MinigameScoreMark;
typedef struct MinigameScorePanel {
    /* 0x00 */ u8 motion[0x88];   // func_87F0B1A4's record; its word at 0x84 is nonzero while moving
    /* 0x88 */ MinigamePlayerRecord *record;
    /* 0x8C */ MinigameScoreMark marks[9];
    /* 0xD4 */ s32 resource;      // portrait (file 434)
    /* 0xD8 */ u32 tick;
    /* 0xDC */ SlotPanelBackground background;
    /* 0xE4 */ SlotPanelColor color;
    /* 0xE8 */ u8 index;
    /* 0xE9 */ u8 flags;          // 0x80: one of the best (or worst) scores
    /* 0xEA */ u8 unk_EA[2];
} MinigameScorePanel;             // 0xEC bytes on the N64
typedef struct MinigameScorePanels {
    /* 0x000 */ s32 phase;
    /* 0x004 */ u8 *session;      // read at N64 offsets (0x2188 ...)
    /* 0x008 */ void *geo;        // process_geo_layout(D_87E1A400)
    /* 0x00C */ s32 unk_0C;
    /* 0x010 */ MinigameRenderPool panel;
    /* 0x028 */ MinigameScorePanel entries[4];
    /* 0x3D8 */ MinigameEffectPool effects;
    /* 0x3F4 */ s32 mode;         // 0 cycling, 1 chosen, 2 giving, 3 taking, 4 idle
    /* 0x3F8 */ s32 count;
    /* 0x3FC */ s32 timer;
    /* 0x400 */ s32 cycles;
    /* 0x404 */ s32 cycleLimit;
    /* 0x408 */ s8 selected;
} MinigameScorePanels;            // 0x40C bytes on the N64

/* PORT: the eight rule icons of fragment63_315A90 (main menu N64 +0x628), as host structs; N64 offsets given. */
typedef struct MinigameRuleIcon {
    /* 0x00 */ s32 kind;          // 0-7: which icon (4-7 flash in the player colours)
    /* 0x04 */ void *texture;     // ResourceManager_GetTexture
    /* 0x08 */ Gfx *displayList;  // func_87F08E3C(texture)
    /* 0x0C */ u8 motion[0x88];   // func_87F0B1A4's record; its word at 0x84 (icon 0x90) is nonzero while moving
} MinigameRuleIcon;               // 0x94 bytes on the N64
typedef struct MinigameRuleIcons {
    /* 0x00 */ u8 *session;
    /* 0x04 */ F2684State pool;
    /* 0x18 */ void *geo;         // process_geo_layout(D_87E1AB30)
} MinigameRuleIcons;              // 0x1C bytes on the N64

/* PORT: the winners' podium of fragment63_317060 (main menu N64 +0x644), as host structs; N64 offsets given. */
typedef struct MinigamePodiumMon {
    /* 0x0 */ u8 *mon;                  // a party record in the session (session + player * 0x6C0 + i * 0x5C + 0x30)
    /* 0x4 */ ColorAdjustment adjustment;
    /* 0x8 */ u8 flags;                 // 0x80 grew this round (word bit 31), 0x40 present (bit 30)
    /* 0x9 */ u8 unk_09[3];
} MinigamePodiumMon;
typedef struct MinigamePodiumRecord {   // slot model.unk_000.unk_14 of the confetti pool
    /* 0x0 */ s32 state;                // 0 idle, 1 falling, 2 rising away
    /* 0x4 */ void *data;               // the list the material callback draws
} MinigamePodiumRecord;
typedef struct MinigamePodiumPokemon {  // slot data of the Pokémon pool
    /* 0x0 */ SceneLoadContext *resource;
    /* 0x4 */ struct MinigamePodium *owner;
    /* 0x8 */ s32 index;                // the party record shown (mons[])
    /* 0xC */ u32 *pose;                // its row of D_87E1ADC0
} MinigamePodiumPokemon;
typedef struct MinigamePodium {
    /* 0x000 */ u8 *session;
    /* 0x004 */ F2684State confetti;    // 0x21
    /* 0x018 */ F2684State pokemon;     // 1
    /* 0x02C */ F2684State extras;      // 2: shadow and ball
    /* 0x040 */ MinigameModelSlot *shadow;
    /* 0x044 */ Gfx *displayList;       // func_87F08E3C(file 0x166)
    /* 0x048 */ u8 *colors;             // D_87E1AD88
    /* 0x04C */ u8 unk_4C[8];
    /* 0x054 */ void *confettiGeo;      // process_geo_layout(D_87E1ACE0)
    /* 0x058 */ void *streamerGeo;      // process_geo_layout(D_87E1AD14)
    /* 0x05C */ void *ballGeo;          // archive model 0xDC
    /* 0x060 */ void *shadowGeo;        // archive model 0xDD
    /* 0x064 */ MinigameEffectPool effects;
    /* 0x080 */ s32 ringCount;
    /* 0x084 */ f32 ringAngle;
    /* 0x088 */ MinigamePodiumMon mons[18];
    /* 0x160 */ s32 timer;
    /* 0x164 */ s32 state;
    /* 0x168 */ s32 nextState;
    /* 0x16C */ f32 progress;
    /* 0x170 */ void *geoRoot;          // process_geo_layout(D_87E1B1B0)
} MinigamePodium;                       // 0x174 bytes on the N64

/* PORT: the up/down number picker of fragment63_30E370 (func_87E0ADA8), as a host struct: 0x3C bytes on the N64,
 * whose offsets are given. Embedded in the game menu at N64 +0x24 (fragment63_30B540). */
typedef struct MinigamePickerMotion {
    /* 0x00 */ u8 motion[0x88];                  // func_87F0B1A4's record; its word at 0x84 is nonzero while moving
    /* 0x88 */ struct MinigameCountPicker *owner;
} MinigamePickerMotion;
typedef struct MinigameCountPicker {
    /* 0x00 */ s32 phase;     // 0 opening, 1 choosing, 2 confirmed, 3 cancelled
    /* 0x04 */ s32 hideArrows;
    /* 0x08 */ s32 *value;
    /* 0x0C */ s32 min;
    /* 0x10 */ s32 max;
    /* 0x14 */ f32 scroll;    // eases towards *value * 32
    /* 0x18 */ void *geo;     // process_geo_layout(D_87E1A200)
    /* 0x1C */ MinigameRenderPool panel;
    /* 0x34 */ MinigamePickerMotion *motion;
    /* 0x38 */ s32 frames;
} MinigameCountPicker;

/* PORT: the six result cards of fragment63_30F070 (main menu N64 +0x60), as host structs; N64 offsets given. */
typedef struct MinigameResultCard {
    /* 0x00 */ u8 *row;          // three bytes of the result table: count, kind, mark
    /* 0x04 */ void *frame;      // images (ResourceManager_GetTexture)
    /* 0x08 */ void *label;
    /* 0x0C */ void *badge;
    /* 0x10 */ void *mark;
    /* 0x14 */ u8 motion[0x88];  // func_87F0B1A4's record; its word at 0x84 (card 0x98) is nonzero while moving
} MinigameResultCard;           // 0x9C bytes on the N64
typedef struct MinigameResultCards {
    /* 0x00 */ s32 phase;
    /* 0x04 */ u8 *session;      // read at N64 offsets (0x2188 ...)
    /* 0x08 */ void *geo;        // process_geo_layout(D_87E1A2C0)
    /* 0x0C */ MinigameRenderPool panel;
    /* 0x24 */ u8 *table;        // D_87E1A2F4 ... D_87E1A358, six rows of three bytes
    /* 0x28 */ s32 messageId;
} MinigameResultCards;          // 0x2C bytes on the N64
extern MinigameSelectPokemonPose *D_87E19F64[][2]; // PORT: typed (was u8 *: the poses were read as big-endian bytes)

typedef struct unk_func_87E03470 {
    s32 unk_00;
    Gfx *unk_04; // PORT: a display list (func_87F08DF8; was s32)
    u8 *unk_08;
    f32 unk_0C;
    f32 unk_10;
} unk_func_87E03470; // 0x14 bytes on the N64

/* PORT: the select screen's player menu (func_87E03594; D_87E1BA20->unk_2B0, D_87E1EB78), as a host struct: 0x208
 * bytes on the N64, whose offsets are given. */
typedef struct MinigameSelectPortIcon {
    /* 0x0 */ Gfx *displayList;
    /* 0x4 */ void *texture; // func_87E03020: the inserted Game Boy cartridge's picture, or NULL
    /* 0x8 */ u8 port;
} MinigameSelectPortIcon;   // 0xC bytes on the N64

typedef struct MinigameSelectPlayerMenu {
    /* 0x000 */ s32 phase;
    /* 0x004 */ s32 selected;
    /* 0x008 */ F2684State cardPool;
    /* 0x01C */ MinigameSelectCard cards[2];
    /* 0x14C */ F2684State iconPool;
    /* 0x160 */ unk_func_87E03470 icons[4];
    /* 0x1B0 */ F2684State portPool;
    /* 0x1C4 */ MinigameSelectPortIcon ports[4];
    /* 0x1F4 */ void *geoRoot;    // drawn into the first card
    /* 0x1F8 */ void *cardModel;
    /* 0x1FC */ void *iconModel;
    /* 0x200 */ void *portModel;
    /* 0x204 */ u8 *session;
} MinigameSelectPlayerMenu;

/* PORT: the difficulty / turn-count menu (func_87E18A14: three link rows on a rendered panel), as host structs.
 * N64 offsets are given. One row's record is MinigameDifficultyRow, the panel's MinigameRenderData.data. */
typedef struct MinigameDifficultyRow {
    /* 0x00 */ s32 value;      // 0..2, compared against MinigameDifficultyMenu.selected
    /* 0x04 */ s32 heldFrames; // frames the row has been selected
    /* 0x08 */ u8 motion[0x88];
} MinigameDifficultyRow;      // 0x90 bytes on the N64

typedef struct MinigameDifficultyMenu {
    /* 0x00 */ s32 selected;
    /* 0x04 */ s32 phase;
    /* 0x08 */ s32 result;     // 1..3 picked, 4 back
    /* 0x0C */ MinigameRenderPool panel;
    /* 0x24 */ void *geo;
    /* 0x28 */ s32 messageId;  // 0x2C (CPU level) or 0x2D
} MinigameDifficultyMenu;     // 0x2C bytes on the N64

/* The rules flow of the select screen (func_87E17F74; D_87E1BA20->unk_2260). */
typedef struct MinigameRulesFlow {
    /* 0x000 */ s32 step;      // 1 CPU level, 3 player menu, 4 second level menu
    /* 0x004 */ MinigameDifficultyMenu cpuMenu;
    /* 0x030 */ MinigameSelectPlayerMenu playerMenu;
    /* 0x238 */ MinigameDifficultyMenu turnMenu;
    /* 0x264 */ u8 *session;   // read at N64 offsets (0x21F8, 0x2200, 0x2204, 0x2184)
} MinigameRulesFlow;          // 0x268 bytes on the N64

/* PORT: the who-goes-first die (func_87E179F4; main +0x7BC, D_87E1EC88), as host structs. N64 offsets are given.
 * The die's physics block runs at main +0xB04 (die +0x348). */
typedef struct MinigameDiePhysics {
    /* 0x000 */ f32 matrix[16];     // orientation rows (x, y, z) and centre, copied to the model (MtxF)
    /* 0x040 */ f32 points[8][6];   // the eight corners: position, velocity
    /* 0x100 */ f32 speed;
    /* 0x104 */ void *geo;          // process_geo_layout(D_87E1B310)
    /* 0x108 */ Gfx *displayList;
    /* 0x10C */ F2684State pool;    // not used by the code seen
    /* 0x120 */ MinigameModelSlot slots[8];
    /* 0xD80 */ f32 gravity;
    /* 0xD84 */ f32 damping;
    /* 0xD88 */ f32 spring;
    /* 0xD8C */ f32 shot;
} MinigameDiePhysics;              // 0xD90 bytes on the N64

typedef struct MinigameDice {
    /* 0x0000 */ s8 result;         // the face rolled, -1 none
    /* 0x0001 */ s8 phase;          // 1 spin, 2 thrown, 3 rolling, 4 landed, 5 done
    /* 0x0002 */ s8 port;
    /* 0x0003 */ u8 thrown;         // set for the frame the die is thrown
    /* 0x0004 */ s32 frames;
    /* 0x0008 */ u8 *session;
    /* 0x000C */ void *geo;         // its root's +0xC field is the camera (func_87C037C0)
    /* 0x0010 */ void *model;       // archive model 0x98 (ModelLibrary_BuildFirstModel)
    /* 0x0014 */ void *shadowGeo;
    /* 0x0018 */ Gfx *displayList;
    /* 0x001C */ F2684State pool;
    /* 0x0030 */ MinigameModelSlot slots[2];
    /* 0x0348 */ MinigameDiePhysics physics;
    /* 0x10D8 */ u8 projection[0x80]; // two float matrices (func_87C037C0)
    /* 0x1158 */ f32 camera[0x5C / 4]; // unk_func_87F0C358 (func_87F0C094): scalars only
} MinigameDice;                    // 0x11B4 bytes on the N64

/* PORT: the select screen's main menu: play, results, podium (func_87E08BEC; D_87E1BA20->unk_8C4), as a host struct:
 * 0x199C bytes on the N64, whose offsets are given. */
typedef struct MinigameSelectMain {
    /* 0x0000 */ s32 result;        // func_87E0A620's return value
    /* 0x0004 */ s32 state;
    /* 0x0008 */ s32 substate;
    /* 0x000C */ s32 mode;
    /* 0x0010 */ s32 nextMode;
    /* 0x0014 */ s32 outcome;       // 0..3 prize kinds, 4 no prize, 5 no pak player
    /* 0x0018 */ ControllerState *controller;
    /* 0x001C */ s32 game;          // the face the die rolled, then the game played
    /* 0x0020 */ u8 *session;       // read at N64 offsets (scalar fields only)
    /* 0x0024 */ MinigameCountPicker picker;
    /* 0x0060 */ MinigameResultCards cards;
    /* 0x008C */ MinigameScorePanels panels;
    /* 0x0498 */ MinigameSelectGameMenu gameMenu;
    /* 0x0628 */ MinigameRuleIcons icons;
    /* 0x0644 */ MinigamePodium podium;
    /* 0x07B8 */ u32 frames;
    /* 0x07BC */ MinigameDice dice;
    /* 0x1970 */ MinigamePlayerGlow glow;
    /* 0x1998 */ s32 player;
} MinigameSelectMain;             // 0x199C bytes on the N64

/* PORT: the select screen's tracking model, which follows another model (func_87E13380; D_87E1BA20->unk_2E08, D_87E1EBD8), as a host struct:
 * 0x2EC bytes on the N64, whose offsets are given. */
typedef struct MinigameSelectTracker {
    /* 0x000 */ u32 flags;           // bit 0 shown, bit 1 moving, bit 2 animating
    /* 0x004 */ s32 variant;         // picks textures[] / displayLists[]
    /* 0x008 */ s32 unk_08;
    /* 0x00C */ MinigameModelSlot *target; // the model it follows (func_87E13558)
    /* 0x010 */ Vec3f offset;
    /* 0x01C */ Vec3f wobble;
    /* 0x028 */ void *geoRoot;
    /* 0x02C */ F2684State pool;
    /* 0x040 */ MinigameModelSlot slot;
    /* 0x1CC */ u8 motion[0x88];     // func_87F0B1A4's interpolation record (floats and words; its word at 0x84 is
                                     // nonzero while moving)
    /* 0x254 */ void *modelData;     // process_geo_layout
    /* 0x258 */ void *textures[2];
    /* 0x260 */ Gfx *displayLists[2];
    /* 0x268 */ u32 frame;
    /* 0x26C */ u8 projection[0x80]; // two float matrices (func_87C037C0)
} MinigameSelectTracker;
extern MinigameSelectTracker *D_87E1EBD8;

/* PORT: idle-animation sequence tables, typed so their frame pointers lift (were s32[] in variables.h) */
extern MinigameSelectSequence D_87E1A870[6];
extern MinigameSelectSequence D_87E1A988[3];
extern MinigameSelectSequence D_87E1AA10[6];
// PORT: the sequences' frame lists (texture entries, -1 for none). Declared so the lifter lays them out: no C code names
// them, so the pointers in the tables above had nothing to resolve to.
extern u32 D_87E1A7BC[3], D_87E1A7C8[14], D_87E1A838[3], D_87E1A844[3], D_87E1A850[4], D_87E1A860[4], D_87E1A8D8[8],
    D_87E1A8F8[15], D_87E1A934[21], D_87E1A9D8[3], D_87E1A9E4[3], D_87E1A9F0[4], D_87E1AA00[4];
extern struct unk_func_800505AC D_87E1A5E4; // an image animation key list (4F800.h), lifted with its pointer


typedef struct unk_func_87E00D54_Record {
    /* 0x000 */ u8 unk_000[US_JP(0x6B8, 0x670)];
    /* 0x6B8 */ u32 unk_6B8_31 : 1;
                u32 unk_6B8_30 : 1;
                u32 unk_6B8_00 : 30;
    /* 0x6BC */ u8 unk_6BC[4];
} unk_func_87E00D54_Record;

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} Func87E01868Vec;

typedef struct { u8 pad_60[0x60]; u8 red; u8 green; u8 blue; } Func87E0375CColor;

typedef struct {
  s32 unk_0;
  s32 unk_4;
  s32 unk_8;
} unk_D_87E1973C;

typedef struct { u8 pad_00[US_JP(0x2180, 0x2018)]; u8 mode; } F1E24ObjB;

typedef struct { u8 pad_00[4]; s32 value; u8 pad_08[0x278]; F1E24ObjB *obj; s8 out_284; s8 out_285; } F1E24StateB;


typedef struct {
    u32 unk_00_31 : 1;
    u32 unk_00_30 : 1;
    u32 unk_00_29 : 30;
} unk_func_87E04048;

typedef struct unk_func_87E04400 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} unk_func_87E04400;

typedef struct { s32 id; u8 pad[0x12]; u8 flags; u8 tail; } F98UnsignedRecord;








typedef struct TreeNode_80050428 TreeNode_80050428;


typedef struct unk_func_87E13558 {
    f32 unk_00;
    f32 unk_04;
    f32 unk_08;
} unk_func_87E13558;

typedef struct { s16 unk_00[3]; } unk_func_87E12D80_rotation;

typedef struct Func87E13268_State {
    u8 pad0[0x254];
    s32 field254;
    s32 field258;
    s32 field25C;
    s32 field260;
    s32 field264;
} Func87E13268_State;













typedef struct {
    u8 pad0[6];
    u16 buttonsHeld;
    u8 pad1[0x10];
    f32 stickXNorm;
    f32 stickYNorm;
    u8 pad2[8];
} CtrlTemp;

typedef struct {
    s8 used;
    u8 pad1[0x1F];
    u8 level;
    u8 pad21[0x17];
    s8 name[10];
    u8 pad42[US_JP(0x1A, 0x16)];
} F87E1921C_Entry; /* size 0x5C */

typedef struct {
    u8 pad0[0x30];
    F87E1921C_Entry entries[18];
    u8 pad6A8[0x10];
    u32 active : 1;
    u32 rest : 31;
    u8 pad6BC[4];
} F87E1921C_Player; /* size 0x6C0 */

typedef struct {
    F87E1921C_Player *players;
    u32 enabled : 1;
    u32 rest : 31;
} F87E1921C_State;

/* Function prototypes */
void func_87E00020(void);
void func_87E00030(void);
void func_87E00044(void);
void func_87E0006C(void);
void func_87E000D4(void);
void func_87E00100(s32 arg0);
void func_87E00148(void);
void func_87E00184(void);
void func_87E001CC(void);
void func_87E00204(void);
void func_87E0027C(void);
void func_87E002E4(void);
void func_87E00320(s32 *arg0);
void func_87E00360(void);
void func_87E00394(void);
void func_87E00590(void);
void func_87E005C0(void);
void func_87E0072C(void);
void func_87E00BDC(s32 *arg0);
void func_87E00C70(s32 *arg0);
void func_87E00D54(void);
void func_87E00E04(s32 *arg0);
void func_87E00ED4(s32 *arg0);
void func_87E00F4C(s32 *arg0);
void func_87E0101C(s32 *state);
void func_87E01128(s32 *arg0);
void func_87E0123C(s32 *arg0);
void func_87E013AC(void);
s32 func_87E01424(s32 arg0, u8 *arg1);
void func_87E015F4(Vec3f *arg0, s8 *arg1);
MinigamePlayerGlow *func_87E0167C(void);
MinigameInput *func_87E016C8(void);
void *func_87E01800(s32 arg0);
void func_87E01868(void);
void func_87E01A5C(s32 arg0, s32 arg1);
void func_87E01F04(MinigameSelectCardMenu *arg0);
void func_87E01EB0(MinigameSelectCardMenu *arg0);
s32 func_87E021CC(MinigameSelectCardMenu *arg0);
void func_87E01F44(MinigameSelectCardMenu *arg0);
void func_87E02150(s32 *arg0);
void func_87E02538(MinigameSelectCardMenu *arg0);
void func_87E0276C(MinigameSelectCardMenu *arg0);
void func_87E028D8(MinigameSelectPlayerMenu *arg0);
void func_87E02A28(void);
void func_87E02A70(MinigameSelectPlayerMenu *arg0);
void func_87E02B60(void);
void func_87E02F40(s32 arg0, s32 arg1);
void D_87E03018(void);
void func_87E03020(MinigameSelectPortIcon *arg0);
void func_87E030F0(s32 arg0, s32 arg1);
void func_87E031C0(MinigameSelectPlayerMenu *arg0);
void func_87E03470(MinigameSelectPlayerMenu *arg0);
void func_87E03518(MinigameSelectPlayerMenu *arg0);
void func_87E035E4(void);
void func_87E0375C(s32 arg0, s32 arg1);
void func_87E03850(MinigameSelectPlayerMenu *arg0);
void func_87E03A08(MinigameSelectPlayerMenu *arg0);
void func_87E03B70(MinigameSelectPlayerMenu *arg0);
void func_87E03CBC(MinigameSelectPlayerMenu *arg0);
s32 func_87E03D48(MinigameSelectPlayerMenu *arg0);
void func_87E03D80(MinigameSelectPlayerMenu *arg0);
void func_87E03E48(MinigameSelectPlayerMenu *arg0);
s32 func_87E03FF0(MinigameSelectPlayerMenu *arg0);
s32 func_87E04030(MinigameSelectPlayerMenu *arg0);
void func_87E04048(MinigameSelectPlayerMenu *arg0);
s32 func_87E04114(MinigameSelectPlayerMenu *arg0);
s32 func_87E043F0(MinigameSelectLevelMenu *arg0);
void func_87E04400(MinigameSelectLevelMenu *arg0);
void func_87E044B8(void);
void func_87E0469C(s32 arg0, s32 arg1);
void func_87E04790(MinigameSelectLevelMenu *arg0);
void func_87E049A4(MinigameSelectLevelMenu *arg0);
void func_87E04A14(MinigameSelectLevelMenu *arg0);
s32 func_87E04AC4(MinigameSelectLevelMenu *arg0);// PORT: as defined in game/src/fragments/minigame_select/fragment63_307D60.c
void func_87E04AFC(MinigameSelectLevelMenu *arg0);
void func_87E04D2C(MinigameSelectLevelMenu *arg0);
s32 func_87E04ED4(MinigameSelectLevelMenu *arg0);
void func_87E05128(void);
void func_87E05148(MinigameSelectLevelMenu *arg0);
void func_87E05258(MinigameSelectLevelMenu *arg0);
void func_87E053D0(MinigameSelectLevelMenu *arg0);
void func_87E04AA4(MinigameSelectLevelMenu *arg0);
void func_87E055B0(void);
void func_87E05874(s32 arg0, s32 arg1);
void func_87E059F4(s32 arg0, s32 arg1);
void func_87E05BF0(s32 arg0, s32 arg1);
void func_87E05CE4(SceneLoadContext *arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4);
void func_87E06068(MinigameSelectGameMenu *arg0);
void func_87E06100(MinigameSelectGameMenu *arg0);
void func_87E06290(MinigameSelectGameMenu *arg0);
u32 func_87E067F0(s32 arg0, s32 arg1);
void func_87E06908(void);
void func_87E069A4(MinigameSelectGameMenu *arg0);
void func_87E06B18(MinigameSelectGameMenu *arg0);
void func_87E06B54(MinigameSelectGameMenu *arg0);
void func_87E06BCC(MinigameSelectGameMenu *arg0);
void func_87E06CB4(MinigameSelectGameMenu *arg0);
void func_87E06D84(MinigameSelectGameMenu *arg0);
s32 func_87E06E48(MinigameSelectGameMenu *arg0);
void func_87E07194(MinigameSelectGameMenu *arg0);
s32 func_87E07278(MinigameSelectGameMenu *arg0);
void func_87E07330(MinigameSelectGameMenu *arg0);
void func_87E0736C(MinigameSelectGameMenu *arg0);
u16 func_87E074BC(MinigameSelectGameMenu *arg0);
void func_87E076E0(MinigameSelectGameMenu *arg0);
s32 func_87E07A2C(MinigameSelectGameMenu *arg0);
void func_87E07BD0(void);
void func_87E07CD0(void);
s32 func_87E07E08(u8 *arg0);
void func_87E07F18(u8 *arg0);
s32 func_87E07F4C(u8 *arg0);
void func_87E07F98(u8 *arg0);
s32 func_87E0808C(u8 *arg0);
void func_87E08168(u8 *arg0);
void func_87E081A0(u8 *arg0);
s32 func_87E0835C(MinigameSelectMain *arg0, s32 arg1);
s32 func_87E08564(s32 arg0);
void func_87E087B0(MinigameSelectMain *arg0);
void func_87E088E0(MinigameSelectMain *p);
void func_87E08B90(MinigameSelectMain *arg0);
void func_87E08CD8(MinigameSelectMain *arg0);
void func_87E08D70(MinigameSelectMain *arg0);
void func_87E08EF0(MinigameSelectMain *arg0);
void func_87E094C0(MinigameSelectMain *arg0);
void func_87E09514(MinigameSelectMain *arg0);
void func_87E09654(MinigameSelectMain *arg0);
s32 func_87E09BDC(MinigameSelectMain *arg0, s32 arg1);
void func_87E09C20(MinigameSelectMain *arg0);
void func_87E09F20(MinigameSelectMain *arg0);
void func_87E0A1B8(MinigameSelectMain *arg0);
void func_87E0A2D4(MinigameSelectMain *arg0);
void func_87E0A5BC(MinigameSelectMain *arg0);
s32 func_87E0A620(MinigameSelectMain *arg0);
void func_87E0A724(MinigameSelectMain *arg0);
void func_87E0A8E0(MinigameSelectMain *arg0);
void func_87E0AA00(MinigameCountPicker *arg0);

void func_87E0B834(MinigameResultCards *arg0);
void func_87E0B884(MinigameResultCards *arg0);
void func_87E0B9F0(MinigameResultCards *arg0);
void func_87E0BB5C(MinigameResultCards *arg0);
void func_87E0BE28(MinigameResultCards *arg0);
void func_87E0BE48(MinigameResultCards *arg0);
s32 func_87E0BE78(MinigameResultCards *arg0);
void func_87E0BEB4(MinigameResultCards *arg0);
void func_87E0BFFC(MinigameResultCards *arg0, s32 sel, s32 mode);
void func_87E0C290(MinigameResultCards *arg0, s32 selected);
void func_87E0C390(MinigameResultCards *arg0);
void func_87E0C3F8(MinigameResultCards *arg0);
void func_87E0C454(MinigameResultCards *arg0, s32 arg1);
void func_87E0C4B4(MinigameResultCards *arg0);
void func_87E0C590(MinigameResultCards *arg0, s32 arg1);
void WidgetTree_RunMessagePanelSilent_fragment63(MinigameResultCards *arg0, s32 arg1);
void func_87E0C5E4(MinigameResultCards *arg0);
void func_87E0C608(MinigameResultCards *arg0, s32 arg1);
void func_87E0C628(MinigameResultCards *arg0, u8 *session);
s32 func_87E0C664(MinigameResultCards *arg0);
void func_87E0C6CC(MinigameRenderData *arg0);
void func_87E0C8DC(MinigameResultCards *arg0);

void func_87E0AA8C(void);
void func_87E0AAE4(s32 arg0, s32 arg1);
void func_87E0AB9C(void);
void func_87E0ABBC(MinigameCountPicker *arg0);
void func_87E0AC0C(MinigameCountPicker *arg0);
void func_87E0AC8C(MinigameCountPicker *arg0);
void func_87E0AE64(MinigameCountPicker *arg0);
void func_87E0AF44(MinigameCountPicker *arg0);
void func_87E0B2CC(MinigameRenderData *arg0);
void func_87E0B700(void);
void func_87E0B73C(s32 arg0, s32 arg1);
int ListSlots_FindSelectedRecord(MinigameScorePanels *context);
void func_87E0CA2C(MinigameScorePanels *arg0, s32 arg1);
void func_87E0CBC8(MinigameScorePanels *arg0);
void func_87E0CC18(MinigameScorePanels *arg0);
void func_87E0CD84(MinigameScorePanels *arg0);
void func_87E0CDAC(MinigameScorePanels *arg0);
void func_87E0CDDC(MinigameScorePanels *arg0, s32 arg1, s32 arg2);
void func_87E0CE60(MinigameScorePanels *arg0, s32 arg1, s32 arg2);
void ListSlots_ResetEntryState(MinigameScorePanels *arg0, s32 arg1);
void func_87E0D0A0(MinigameScorePanels *arg0);
void func_87E0D18C(MinigameScorePanels *arg0);
void ListSlots_StartAlternatingAnimations(MinigameScorePanels *state);
void func_87E0D3A0(MinigameScorePanels *arg0);
void func_87E0D3C0(MinigameScorePanels *arg0);
void func_87E0D3F4(MinigameScorePanels *arg0);
void func_87E0D41C(MinigameScorePanels *arg0);
void func_87E0D43C(MinigameScorePanels *arg0);
void func_87E0D500(MinigameScorePanels *arg0);
void ListSlots_UpdateAlternatingAnimations(MinigameScorePanels *state);
void func_87E0D6BC(MinigameScorePanels *arg0);
void func_87E0D73C(MinigameScorePanels *arg0);
void func_87E0D75C(MinigameScorePanels *arg0);
s32 func_87E0D7D8(MinigameScorePanels *arg0);
void func_87E0D8EC(MinigameScorePanels *arg0);
void func_87E0DA4C(MinigameScorePanels *arg0);
void func_87E0DAE0(MinigameScorePanels *arg0, u8 *session);
void ListSlots_UpdateEntryCycling(MinigameScorePanels *context);
s32 func_87E0DC78(MinigameScorePanels *arg0);
void func_87E0DE34(MinigameScorePanels *arg0);
s32 func_87E0E110(MinigameScorePanels *arg0);
void func_87E0E2C8(MinigameModelSlot *arg0);
void func_87E0E3EC(MinigameScorePanels *arg0);
s32 func_87E0E714(MinigameScorePanels *arg0);
s32 func_87E0E850(MinigameScorePanels *arg0);
s32 ListSlots_UpdateState(MinigameScorePanels *state);
void ListSlots_DrawPanel(MinigameRenderData *context);
void func_87E0F124(MinigameScorePanels *arg0);
MinigameModelSlot *func_87E0F144(MinigameScorePanels *arg0, s32 arg1);
void func_87E123B8(MinigameRuleIcons *arg0);
void func_87E12568(MinigameRuleIcons *arg0);
void func_87E12674(MinigameRuleIcons *arg0, u8 *session);
void func_87E126B4(MinigameRuleIcons *arg0);
void func_87E126D4(MinigameRuleIcons *arg0, f32 (*positions)[3], s32 kind, s32 duration, s32 flags);
void func_87E127B8(MinigameRuleIcons *arg0, s32 kind, MinigameModelSlot **slot, MinigameRuleIcon **icon);
void func_87E127FC(MinigameRuleIcons *arg0);
void func_87E12830(MinigameRuleIcons *arg0);
void func_87E12900(MinigameRuleIcons *arg0);
void func_87E129D0(MinigameRuleIcons *arg0);
void func_87E12AA0(MinigameRuleIcons *arg0, s32 arg1, MinigameModelSlot *arg2);
void func_87E12B34(MinigameRuleIcons *arg0);
void func_87E12BE8(MinigameRuleIcons *arg0);
void func_87E12C1C(MinigameRuleIcons *arg0);
void func_87E12C50(MinigameRuleIcons *arg0);
void func_87E12C84(MinigameRuleIcons *arg0);
void func_87E12CB8(MinigameRuleIcons *arg0);
void func_87E12D28(MinigameRuleIcons *arg0);
s32 func_87E12D48(MinigameRuleIcons *arg0);
s32 func_87E136F0(s32 arg0, void *arg1);
void func_87E13924(MinigameModelSlot *arg0, MinigamePodium *arg1);
MinigameModelSlot *func_87E13C94(MinigamePodium *arg0);
void func_87E13F84(MinigamePodium *arg0, s32 arg1);
void func_87E1425C(MinigamePodium *arg0);
void func_87E14480(SceneLoadContext *resource, MinigamePodiumMon *slot, u8 *model, s32 arg3, s32 arg4);
s32 func_87E14578(MinigamePodiumPokemon *arg0, s32 *arg1, s32 *arg2);
s32 func_87E146DC(MinigameModelSlot *arg0, MinigamePodiumPokemon *arg1, s32 arg2);
void func_87E14898(MinigamePodiumPokemon *arg0);
void func_87E14984(MinigamePodiumPokemon *arg0);
void func_87E14E08(MinigamePodium *arg0);
void func_87E14F98(MinigamePodium *arg0);
void func_87E14FF4(MinigamePodium *arg0, u8 *session);
void func_87E15324(MinigamePodium *arg0);
void func_87E1532C(MinigamePodium *arg0);
void func_87E15334(MinigamePodium *arg0);
void func_87E15430(MinigamePodium *arg0);
void func_87E15478(MinigamePodium *arg0);
void func_87E154E4(MinigamePodium *arg0);
void func_87E15504(MinigamePodium *arg0, s32 arg1);
void func_87E155DC(MinigamePodium *arg0);
void func_87E155E8(MinigamePodium *arg0, s32 arg1, s32 arg2, u8 *mon, s32 grew, s32 present);
void WidgetTree_OpenMessagePanel_fragment63(MinigamePodium *arg0);
s32 func_87E15698(MinigamePodium *arg0);
s32 func_87E07E38(u8 *arg0);
s32 func_87E083CC(MinigameSelectMain *arg0, s32 arg1);
void func_87E08BEC(MinigameSelectMain *arg0, u8 *arg1);
void func_87E0A918(MinigameSelectMain *arg0);
s32 func_87E17EB8(MinigameDice *arg0);
void func_87E179F4(MinigameDice *arg0, u8 *session);
s32 func_87E17B34(MinigameDice *arg0);
void func_87E17D40(MinigameDice *arg0);
void func_87E0C93C(void);
void func_87E0C974(s32 arg0, s32 arg1);
void func_87E0CB88(void);
void ListSlots_UpdateTransferAnimation(void);
void func_87E0E32C(void);
void func_87E0F170(void);
void func_87E0F33C(void);
void func_87E0F664(s32 arg0, s32 arg1);
void func_87E0FBB4(s32 arg0, u8 *arg1, u32 arg2, u32 arg3);
void func_87E0FC90(s32 arg0, u8 *arg1, MinigameSelectSequence *arg2, u32 arg3, u32 arg4);
void func_87E0FDB4(s32 arg0, u32 *arg1, MinigameSelectSequence *arg2, s32 arg3, u32 arg4);
void func_87E0FFA0(void *arg0, s32 arg1);
void func_87E10094(s32 arg0, void *arg1);
void func_87E10154(s32 arg0, void *arg1);
void func_87E10214(s32 arg0, void *arg1);
s32 func_87E102D4(s32 arg0, u8 *arg1);
void func_87E10500(s32 arg0, u8 *arg1);
void func_87E105FC(void *arg0, u8 arg1);
void func_87E10628(void);
void func_87E10670(void);
void func_87E1078C(void);
void func_87E1097C(MinigameSelectTree *arg0, s32 arg1);
void func_87E109FC(MinigameSelectTree *arg0, s32 arg1);
void func_87E10B30(void);
void func_87E10F74(struct FontItemGroup *arg0, s32 arg1);
void func_87E10FD0(struct FontItemGroup *arg0, s32 arg1);
void func_87E1102C(struct FontItemGroup *arg0, s32 arg1);
void func_87E11088(struct FontItemGroup *arg0, s32 arg1);
void func_87E110E4(struct FontItemGroup *arg0, s32 arg1);
void func_87E11148(struct FontItemGroup *arg0, s32 arg1);
void func_87E11248(MinigameSelectView *arg0);
void func_87E113C8(void);
void func_87E1142C(void);
void func_87E1144C(MinigameSelectView *arg0, u8 *arg1);// PORT: as defined in game/src/fragments/minigame_select/fragment63_312AE0.c
void func_87E1162C(s32 *arg0, s32 *arg1, s32 *arg2);
void func_87E119DC(void);
void func_87E11AB8(void);
void func_87E11CC0(void);
void func_87E11D00(s32 arg0, s32 arg1);
void func_87E11E18(MinigameEffectPool *arg0, s32 arg1);
void func_87E11E48(void *arg0, MinigameEffectPool *arg1, s32 arg2);
void func_87E120F8(MinigameEffectPool *arg0);
void func_87E12120(void);
void func_87E121AC(s32 arg0, s32 arg1);
void func_87E12D80(void);
void func_87E130F0(s32 arg0, s32 arg1);
void func_87E131D8(MinigameSelectTracker *arg0);
void func_87E13248(void);
void func_87E13268(MinigameSelectTracker *arg0);
void func_87E1331C(MinigameSelectTracker *arg0);
void func_87E13558(MinigameModelSlot *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4);
void func_87E13480(s32 arg0);
void func_87E13380(MinigameSelectTracker *arg0);
void func_87E133F0(void);
void func_87E13458(void);
void func_87E134E8(void);
void func_87E13654(void);
void func_87E1366C(void);
s32 func_87E13688(void);
s32 func_87E1369C(void);
void func_87E1374C(void);
void func_87E13848(s32 arg0, s32 arg1);
void func_87E13D18(s32 arg0, s32 arg1);
void func_87E13E04(void);
void func_87E14458(void);
void func_87E14A60(void);
void func_87E14BA8(void);
void func_87E14D24(void);
void func_87E156A0(MinigameDice *arg0);
void func_87E15874(f32 *arg0, f32 *arg1, f32 *arg2);
void func_87E15920(s32 arg0, s32 arg1);
void func_87E15920_padding(void);
void func_87E15A08(MinigameDiePhysics *arg0);
void func_87E15A78(void *arg0);
void func_87E15AD0(f32 *arg0);
void func_87E16200(f32 *arg0, f32 *arg1, f32 *arg2);
void func_87E1643C(void *arg0, void *arg1, void *arg2, void *arg3);
void func_87E16488(void *arg0);
void func_87E16738(void *arg0);
void func_87E16894(void *arg0);
void func_87E16AA4(void *arg0);
void func_87E16B50(void *arg0);
void func_87E16DC0(void *a0);
void func_87E16FC4(void *arg0);
s32 func_87E172F0(f32 arg0, f32 arg1, s32 arg2);
s32 func_87E1733C(u8 *arg0);
s32 func_87E17484(void *arg0);
s32 func_87E176A0(s32 arg0, void *arg1);
void func_87E176FC(s32 arg0, s32 arg1);
void func_87E176FC_padding(void);
void func_87E17928(MinigameDice *arg0);
s32 func_87E17EA8(MinigameDice *arg0);
s32 func_87E17EC8(MinigameDice *arg0);
void func_87E17ED0(MinigameRulesFlow *arg0);
void func_87E17F48(void);
void func_87E17F74(MinigameRulesFlow *arg0, u8 *arg1);
void func_87E18034(MinigameRulesFlow *arg0, s32 arg1);
s32 func_87E18054(MinigameRulesFlow *arg0);
s32 func_87E18120(MinigameRulesFlow *arg0);
void func_87E181B4(MinigameRulesFlow *arg0, s32 arg1);
s32 func_87E182A8(MinigameRulesFlow *arg0);
void func_87E183A0(MinigameRulesFlow *arg0);
void func_87E18410(MinigameRenderData *arg0);
void func_87E18504(void);
void func_87E18738(s32 arg0, s32 arg1);
void func_87E18828(MinigameDifficultyMenu *arg0);
void func_87E189E8(MinigameDifficultyMenu *arg0);
void func_87E18A14(MinigameDifficultyMenu *arg0, s32 arg1, s32 arg2);
void func_87E18B0C(MinigameDifficultyMenu *arg0);
void func_87E18D20(MinigameDifficultyMenu *arg0);
s32 func_87E18F08(MinigameDifficultyMenu *arg0);
void func_87E191B0(u8 *arg0, s32 arg1);
void func_87E191C4(void *arg0);
void func_87E1921C(F87E1921C_State *state);


void func_87E00648(s32 arg0);
void func_87E00A84(void);
void func_87E015C0(s32 arg0);
void func_87E01628(void);
s32 func_87E016D8(void *arg0);
void *func_87E01720(s32 arg0, s32 arg1, s32 arg2, s32 arg3, void *arg4);
void *func_87E01798(s32 arg0);
void *func_87E017CC(s32 arg0);
void *func_87E01834(s32 arg0);
void func_87E01B50(MinigameSelectCardMenu *arg0);
void func_87E01DB4(MinigameSelectCardMenu *arg0);
void func_87E01E24(MinigameSelectCardMenu *arg0);
s32 func_87E01F0C(MinigameSelectCardMenu *arg0);// PORT: as defined in game/src/fragments/minigame_select/fragment63_305090.c
void func_87E02438(void);
void func_87E02470(MinigameSelectCardMenu *arg0);
void func_87E02794(MinigameSelectCardMenu *arg0, u8 *arg1);
void func_87E027E0(MinigameSelectPlayerMenu *arg0);
void func_87E03448(MinigameSelectPlayerMenu *arg0);
void func_87E03594(MinigameSelectPlayerMenu *arg0, u8 *arg1);
void func_87E03D28(MinigameSelectPlayerMenu *arg0);
void func_87E03CEC(MinigameSelectPlayerMenu *arg0);
void func_87E0520C(MinigameSelectLevelMenu *arg0, u8 *arg1);
s32 func_87E05400(u32 arg0);
void func_87E05458(MinigameModelSlot *arg0);
void func_87E05944(void);
void func_87E05AB0(void);
void func_87E05D74(void);
void func_87E0664C(MinigameSelectGameMenu *arg0);
void func_87E06808(MinigameSelectGameMenu *arg0);
void func_87E06D8C(MinigameSelectGameMenu *arg0, u8 *arg1);
void func_87E06EC0(MinigameSelectGameMenu *arg0);
void func_87E079FC(MinigameSelectGameMenu *arg0);
void func_87E07B74(MinigameSelectGameMenu *arg0);
s32 func_87E078DC(MinigameSelectGameMenu *arg0);
void func_87E07040(u8 *arg0, MinigameModelSlot *arg1, s32 arg2);
void func_87E072FC(MinigameSelectGameMenu *a, u16 b);
void func_87E07AC4(MinigameSelectGameMenu *arg0, s32 arg1);
void func_87E0664C();
void func_87E07C20(s32 arg0);
void func_87E07C90(void);
void func_87E07CB0(void);
s32 func_87E07DD0(u8 *arg0);
s32 func_87E07ED8(u8 *arg0);
void func_87E080F8(u8 *arg0);
void func_87E082E4(MinigameSelectMain *arg0, s32 arg1);
void func_87E085CC(MinigameSelectMain *arg0, s32 arg1);
void func_87E08810(MinigameSelectMain *arg0);
void func_87E08844(MinigameSelectMain *arg0, s32 arg1);
void func_87E08B14(MinigameSelectMain *arg0);
s32 func_87E08E8C(MinigameSelectMain *state, s32 port, u32 threshold);
void func_87E0A7A0(MinigameSelectMain *arg0);
void func_87E0A7C8(MinigameSelectMain *arg0);
void func_87E0A800(MinigameSelectMain *arg0);
void func_87E0A838(MinigameSelectMain *arg0);
void func_87E0A870(MinigameSelectMain *arg0);
void func_87E0A8A8(MinigameSelectMain *arg0);
void func_87E0AC6C(MinigameCountPicker *arg0);
void func_87E0ADA8(MinigameCountPicker *arg0, s32 arg1, s32 *arg2, s32 arg3, s32 arg4);
void func_87E0B6D4(MinigameCountPicker *arg0);
void func_87E0B7F4(void);
void func_87E0F188(u8 *arg0);
void func_87E0BEB4();
s32 func_87E0F1C4(void);
void func_87E0F288(MinigameModelSlot *arg0, s32 arg1);
void func_87E0F740(u8 *arg0, s32 arg1);
void func_87E0F74C(s32 arg0, void *arg1);
s32 func_87E10598(s32 arg0, void *arg1);
void func_87E1087C(MinigameSelectTree *arg0, s32 arg1);
void func_87E10F50(s32 arg0);
s32 func_87E11534(s32 count, s32 selected, MinigameSelectTree *entry, u8 inc, u8 dec);
void func_87E11850(s32 arg0);
void func_87E11924(s32 arg0);
void func_87E11A5C(s32 arg0, MinigameSelectTree *arg1);// PORT: as defined in game/src/fragments/minigame_select/fragment63_312AE0.c
void func_87E11B30(s32 arg0);
void func_87E11BA4(s32 arg0);
void func_87E11C38(s32 arg0);
MinigameModelSlot *func_87E12070(MinigameEffectPool *arg0, void (*update)(void), s32 player);
void func_87E15E18(f32 *arg0, f32 *arg1, s32 *arg2, s32 arg3);
void func_87E1614C(f32 *arg0, f32 *arg1, s32 *arg2, s32 arg3, s32 *arg4, s32 arg5);
void func_87E177E0(void);
void func_87E17DAC(MinigameDice *arg0, s32 arg1);
void func_87E17F14(MinigameRulesFlow *arg0);
s32 func_87E181D0(MinigameRulesFlow *arg0);
s32 func_87E18ECC(MinigameDifficultyMenu *arg0);
void func_87E1918C(MinigameDifficultyMenu *arg0);
extern MinigameDifficultyMenu *D_87E1EC90; // PORT: typed (was u32 *)


extern S1_GraphNode D_87E1EBC0; // PORT: a graph container node (GeoNode_CreateContainer), host-sized

extern MinigameDice *D_87E1EC88; // PORT: typed (was u8 *)

/* The Mini-Game Park select screen's state (D_87E1BA28, pointed to by D_87E1BA20; 0x3128 bytes on the N64).
 * PORT: a host struct, C-owned (fragment63_303990.c). The sub-screens' blocks (func_87E02794's at 0x28, ...) keep
 * their N64 byte layout until they are typed. */

typedef struct unk_D_87E1BA20 {
    /* 0x0000 */ u8 *session;        // the Mini-Game Park session record (fragment63_main's arg1; read at N64 offsets)
    /* 0x0004 */ void *images[3];    // background images (ResourceManager_LoadImage(18)), by background mode
    /* 0x0010 */ s32 bgMode;
    /* 0x0014 */ s32 prevBgMode;
    /* 0x0018 */ u32 bgFade;         // 0..9
    /* 0x001C */ s32 result;         // fragment63_main's return value
    /* 0x0020 */ void *geoRoot;      // process_geo_layout(D_87E19670)
    /* 0x0024 */ s32 phase;          // which sub-screen runs (func_87E00A84)
    /* 0x0028 */ MinigameSelectCardMenu unk_28;   // func_87E02794 (top menu)
    /* 0x02B0 */ MinigameSelectPlayerMenu unk_2B0;  // func_87E03594
    /* 0x04B8 */ MinigameSelectLevelMenu unk_4B8;  // func_87E0520C
    /* 0x0734 */ MinigameSelectGameMenu unk_734;  // func_87E06D8C
    /* 0x08C4 */ MinigameSelectMain unk_8C4; // func_87E08BEC
    /* 0x2260 */ MinigameRulesFlow unk_2260; // func_87E17F74
    /* 0x24C8 */ MinigameSelectView unk_24C8; // func_87E1144C (D_87E1EBB8)
    /* 0x2E04 */ s32 unk_2E04;
    /* 0x2E08 */ MinigameSelectTracker unk_2E08; // func_87E13380
    /* 0x30F4 */ u8 unk_30F4[0x14];  // func_87F0DBE0
    /* 0x3108 */ MinigameInput unk_3108;   // func_87F0E390
    /* 0x3114 */ s32 unk_3114;
    /* 0x3118 */ u8 unk_3118[0x10];
} unk_D_87E1BA20;
extern unk_D_87E1BA20 *D_87E1BA20; // PORT: typed (was u8 *: the block was read at N64 offsets)

extern MinigameSelectPlayerMenu *D_87E1EB78; // PORT: typed (was u8 *, read at N64 offsets)

extern MinigameSelectLevelMenu *D_87E1EB80; // PORT: typed (was unk_D_87E1EB80, its N64 offsets)

extern MinigameSelectCardMenu *D_87E1EB50; // PORT: typed (was unk_D_87E1EB50, its N64 offsets)


extern MinigameSelectGameMenu *D_87E1EB90; // PORT: typed (was u8 *, read at N64 offsets)


#endif // _FRAGMENT63_H_
