#ifndef _FRAGMENT19_H_
#define _FRAGMENT19_H_

#include "global.h"
#include "geo.h"

#include "4EE50.h"
#include "517E0.h"

// An RGBA color copied between UI nodes (UiTextNode.color/color2) and the cup rows' saved colors; the N64 code moved it
// as one 32-bit word.
typedef struct unk_D_82305EB0 {
    /* 0x00 */ u8 rgba[4];
} unk_D_82305EB0; // size = 0x4

// Row slide-in state (func_8230099C starts it, func_82300AF8 steps it, func_82300A78 starts the slide-out).
typedef struct F19TransitionHeader {
    /* 0x00 */ unk_D_82305EB0 color; // the highlighted row's text color (func_823016B4, func_82301814)
    /* 0x04 */ s16 state;            // 0 idle, 1 sliding in, 2 shown, 3 sliding out
    /* 0x06 */ s16 rowsStarted;      // rows whose slide has begun: one more every third frame
} F19TransitionHeader;

typedef struct F19TransitionRows {
    /* 0x00 */ s16 frame;
    /* 0x02 */ s16 slideX[4];     // horizontal offset added to each row's nodes
    /* 0x0A */ s16 slideTimer[4]; // -1 until the row starts
    /* 0x12 */ s16 alpha[4];      // 0..255, the row text's alpha
    /* 0x1A */ s16 fadeTimer[4];
} F19TransitionRows; // size = 0x22

typedef struct WipeCell_8230010C {
    s16 timer;
    s16 pad;
    f32 alpha;
} WipeCell_8230010C;

// The 15x20 grid of 32x32 cells that cross-fades the cup background (func_8230010C, func_823003B4).
typedef struct Wipe_8230010C {
    /* 0x00 */ s16 state; // 0 idle, 1 running, 2 done
    /* 0x02 */ s16 counter;
    /* 0x04 */ s16 reverse;
    /* 0x06 */ s16 pad;
    /* 0x08 */ WipeCell_8230010C cells[15 * 20];
} Wipe_8230010C;

// The cup select screen's state, N64 0x82305E68..0x82306844 (D_82305E68 and the names inside it, D_82305E6A..
// D_82305EE8). PORT: C-owned host struct; the N64 kept the pointers at 0x2C..0x44 as 32-bit words.
typedef struct CupSelectState {
    /* 0x00 */ s16 frameCount;         // short delays (func_82303488, func_82303508, func_8230362C state 6)
    /* 0x02 */ s16 cursorCup;          // D_82305E6A: highlighted row of D_82305A74, moved by func_823030C4
    /* 0x04 */ s16 chosenCup;          // D_82305E6C: row confirmed with A, -1 after B, -2 after the rules button
    /* 0x06 */ s16 cursorLevel;        // D_82305E6E: func_82303308, below levelCount[chosenCup]
    /* 0x08 */ s16 chosenLevel;        // D_82305E70: -1 until a level is confirmed
    /* 0x0A */ u16 flags;              // D_82305E72: 1 rules buttons shown, 2 cup logos shown, 4 glints frozen
    /* 0x0C */ u16 nameArchive[4];     // archive and entry of each row's name text (func_823016B4)
    /* 0x14 */ u16 nameEntry[4];
    /* 0x1C */ u16 levelCount[4];      // D_82305E84: levels selectable per cup (func_823020EC)
    /* 0x24 */ u16 clearedLevels[4];   // D_82305E8C: per-cup level bits from the save (func_82302258)
    /* 0x2C */ void *wipeImage;        // D_82305E94: func_8004D690(12)
    /* 0x30 */ u8 *cupImage;           // D_82305E98: the chosen row's background, func_8004D690
    /* 0x34 */ void *uiScript;         // D_82305E9C: UI layout 0x72 (func_8004DC6C)
    /* 0x38 */ UiNode *uiTree;         // D_82305EA0: func_8004EB58
    /* 0x3C */ UiNode *windowColor;    // D_82305EA4: node 'wi_c', whose colors tint the window (func_82301EF0)
    /* 0x40 */ struct BattleRules *rules; // D_82305EA8: rules record shown by fragment 83 (func_800718B8)
    /* 0x44 */ void *geoRoot;          // D_82305EAC: geo layout D_82305B34
    /* 0x48 */ F19TransitionHeader transition; // D_82305EB0
    /* 0x50 */ F19TransitionRows rows; // D_82305EB8
    /* 0x72 */ s16 pad_72;
    /* 0x74 */ s16 windowState;        // D_82305EDC: 0 closed, 1 opening, 2 open, 3 closing (func_82300F6C)
    /* 0x76 */ s16 windowCounter;      // D_82305EDE
    /* 0x78 */ f32 windowOpen;         // D_82305EE0: 0..1, scales the window height
    /* 0x7C */ Wipe_8230010C wipe;     // D_82305EE4
} CupSelectState;

extern CupSelectState gCupSelect;

// One row of the cup list (D_82305A74[4]: LITTLE CUP, POKé CUP, PRIME CUP, CHALLENGE CUP in the ares picture of the
// screen). ROM data; PORT: typed so the lifter swaps the halfwords.
typedef struct unk_D_82305A74 {
    /* 0x00 */ u16 cupId;        // func_8006A600's code and func_82305988's style
    /* 0x02 */ s16 levelMax;     // ball classes the cup has (1 = no class select)
    /* 0x04 */ s16 descEntry;    // description text, archive 0x2E (func_82301638)
    /* 0x06 */ s16 imageEntry;   // picture in the 'imge' node (func_82301964)
    /* 0x08 */ s16 background;   // file of the background the wipe fades to (func_8004D690)
    /* 0x0A */ s16 needsEntry;   // 0: no Pokémon entry step after the cup (func_8230362C)
    /* 0x0C */ s16 slideStart;   // the row starts sliding once transition.rowsStarted passes this
    /* 0x0E */ s16 unk_0E;       // the row's offscreen x offset
    /* 0x10 */ s16 next[4];      // row reached by up, down, left, right (-1: none), func_823030C4
    /* 0x18 */ s16 unk_18;       // badge twinkle offset from the badge node
    /* 0x1A */ s16 unk_1A;
    /* 0x1C */ s16 unk_1C[4];    // twinkle size per level bit
} unk_D_82305A74; // size = 0x24

#define F19_CUP_CHALLENGE 3 // D_82305A74 row of the CHALLENGE CUP (its badges: sBadgeChallenge, clearedLevels[3])

// The row bars behind the cup names (D_82305B04[8], func_823014EC). ROM data.
typedef struct F19RowBar {
    /* 0x00 */ s16 flip;
    /* 0x02 */ Color_RGB8 color;
    /* 0x05 */ u8 pad_05;
} F19RowBar; // size = 0x6

extern unk_D_82305A74 D_82305A74[4];
extern F19RowBar D_82305B04[8];
// The Stadium save record the cups read their cleared classes from (func_80055EF0); unk_06..unk_09 are the bits of rows
// 0, 1, 3, 2 (func_823020EC, func_82302258).
extern unk_func_80055EF0 D_82305D70;

typedef struct unk_D_82305D88_entry {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ u16 state;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 size;
    /* 0x0A */ s16 phase;
    /* 0x0C */ s16 timer;
} unk_D_82305D88_entry;

// A cleared-level badge row: the nodes 'b_cp', 'ni_0'..'ni_3', 'u_cp' and 'ch_0'..'ch_3' each show one level bit of a
// cup (func_82301B2C), with a twinkle from D_82305D88 on it. N64 0x10 bytes at D_82306850, D_82306860[4], D_823068A0,
// D_823068B0[4]. PORT: C-owned (holds pointers).
typedef struct unk_func_82301B2C {
    /* 0x00 */ s16 cup;           // row of D_82305A74
    /* 0x02 */ s16 bit;           // level bit tested in *cleared
    /* 0x04 */ u16 *cleared;      // gCupSelect.clearedLevels[cup]
    /* 0x08 */ s16 x;             // the node's position when attached
    /* 0x0A */ s16 y;
    /* 0x0C */ s16 *twinkle;      // func_823010EC's D_82305D88 entry, or NULL
} unk_func_82301B2C;

// The two models of one level banner and their slide (func_823053A8, func_82303E14). N64 0x2F0 bytes.
typedef struct Rec_823053A8 {
    /* 0x000 */ S1_unk_D_86002F58_004_000 obj;  // geo layout D_82305C70, callback func_82304260
    /* 0x168 */ S1_unk_D_86002F58_004_000 obj2; // geo layout D_82305CA4, callback func_823043D8
    /* 0x2D0 */ void *texture;  // func_8004C990(D_82305BB0[i]): the level number drawn by func_82304C88
    /* 0x2D4 */ s16 state;      // 0 hidden, 1 sliding in, 2 shown, 3 sliding out, 4 moving to its place
    /* 0x2D6 */ s16 timer;
    /* 0x2D8 */ s16 unk_2D8;
    /* 0x2DA */ s16 rotZ;       // copied to the models' z rotation
    /* 0x2DC */ s16 index;
    /* 0x2DE */ Vec2s offset;   // current slide offset
    /* 0x2E2 */ Vec2s pos;      // D_82305BD8[i]
    /* 0x2E6 */ Vec2s slideFrom;
    /* 0x2EA */ Vec2s slideTo;
    /* 0x2EE */ s16 pad_2EE;
} Rec_823053A8;

// The level banners' state, N64 0x82306AF8 (D_82306AF8..D_82306AFE) followed by D_82306B00[4]. PORT: C-owned.
typedef struct F19BannerState {
    /* 0x00 */ s16 count;  // banners shown at full alpha (func_82305988's arg1); the rest are dimmed
    /* 0x02 */ s16 state;  // D_82306AFA: 0 idle, 1 slide in, 3 slide out, 4 move (func_82305914)
    /* 0x04 */ s16 style;  // D_82306AFC: 1 or 2 picks the colors of func_823049A8/func_82304C88
    /* 0x06 */ s16 timer;
    /* 0x08 */ Rec_823053A8 banners[4];
} F19BannerState;

extern F19BannerState gCupSelectBanners;

/* Function prototypes */
void func_8230009C(void);
s32 func_823000E8(void);
s32 func_823000F8(void);
void func_8230010C(Wipe_8230010C *w);
void func_82300368(void);
void func_823003B4(Wipe_8230010C *arg0);
void func_8230099C(void);
void func_82300A78(void);
s32 func_82300AB4(void);
s32 func_82300AD4(void);
void func_82300AF8(void);
void func_82300F00(void);
void func_82300F1C(void);
void func_82300F34(void);
s32 func_82300F4C(void);
void func_82300F6C(void);
void func_82301088(void);
void * func_823010EC(s32 arg0, s32 arg1, s16 arg2);
void func_82301140(s32 arg0, s32 arg1, s16 arg2);
s32 func_82301428(void);
s32 func_82301494(s32 value);
s32 func_82301D78(s32 arg0, UiNode *arg1);
void func_82301DA0(s32 x, s32 y, s32 width, s32 height);
void func_823020EC(CupSelectState *arg0);
void func_82302258(CupSelectState *arg0);
void func_82302320(s32 arg0, s32 arg1);
void func_82302B44(void);
void func_82302B8C(s32 x, s32 y, s32 width, s32 height, Color_RGB8 *color, s32 flip);
void func_82302D2C(s32 x, s32 y, s32 width, s32 height);
void func_82303038(void);
s32 func_823030A4(void);
s32 func_823030C4(void);
s32 func_82303488(void);
s32 func_82303508(void);
s32 func_8230362C(s32 arg0, s32 arg1);
s32 func_82303B5C(void);
s32 func_82303B94(s32 arg0, s8 *arg1);
void func_82303E14(Rec_823053A8 *arg0);
s32 func_82304260(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
s32 func_823043D8(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
s32 func_823049A8(s32 arg0, s32 arg1);
s32 func_82304C88(s32 arg0, s32 arg1);
s32 func_823052FC(s32 arg0, s32 arg1);
void func_823053A8(void);
void func_823055DC(F19BannerState *arg0);
void func_82305914(void);
void func_82305988(u16 arg0, s32 arg1);
void func_823059D4(void);
void func_823059F0(void);
void func_82305A0C(void);
s32 func_82305A4C(void);


void func_82300020(s32 arg0);
void func_8230125C(void);
s32 func_82301434(s32 arg0, UiNode *arg1);
s32 func_823014EC(s32 arg0, UiNode *arg1);
s32 func_823015B0(s32 arg0, UiNode *arg1);
s32 func_82301638(s32 arg0, UiNode *arg1);
s32 func_823016B4(s32 arg0, UiNode *arg1);
s32 func_82301814(s32 arg0, UiNode *arg1);
s32 func_82301964(s32 arg0, UiNode *arg1);
s32 func_823019F4(s32 arg0, UiNode *arg1);
s32 func_82301B2C(s32 arg0, UiNode *arg1);
s32 func_82301C80(s32 arg0, UiNode *arg1);
s32 func_82301EF0(s32 arg0, UiNode *arg1);
s32 func_82303A04(s32 arg0, s32 arg1);
void func_82303D60(Vec2s *arg0, Vec2s *arg1, Vec2s *arg2);
s32 func_82303D84(u32 arg0);
s32 func_82304520(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
void func_82304608(s32 x, s32 y, void *texture, u8 *colorTop, u8 *colorBottom, s32 alpha);
void func_82304F5C(s32 x, s32 y, void *texture, void *colorTop, void *colorBottom, s32 alpha);
void func_8230583C(F19BannerState *arg0);


extern Vec2s D_82306AF4;


#endif // _FRAGMENT19_H_
