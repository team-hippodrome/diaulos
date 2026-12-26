#ifndef _FRAGMENT34_H_
#define _FRAGMENT34_H_

#include "global.h"
#include "geo.h"
#include "fragment30_globals.h"

typedef struct Item88500020 {
    s32 words[US_JP(0x16, 0x15)];
} Item88500020;

typedef union CopyRecord88500020 {
    s32 words[0x320];
    f64 align;
} CopyRecord88500020;

typedef struct unk_func_885011EC {
    u8 unk_00[44];
    s32 unk_2C;
    s32 unk_30;
    s32 unk_34;
} unk_func_885011EC;

/* D_8850D6D0: one side's state of the trade machine, allocated by func_88503830 (Util_Malloc(0xA4) on the N64) for
 * Game Pak side `side`. PORT: host layout; the N64 offsets are noted because the decomp reads them by byte offset.
 * The N64 kept pointers 4 bytes apart (0x14/0x18, 0x1C..0x28), which overlap on the host. */
typedef struct Fragment34State {
    /* 0x00 */ LabWindowNode *window0;      // func_88004804 slot at (side * 273 + 51, 32), no callbacks
    /* 0x04 */ LabWindowNode *window1;      // func_88004804 slot at (51, 73), callbacks func_88501570 etc.
    /* 0x08 */ u8 window0Timer;             // both count down from 2; at 0 the window's frame is shown
    /* 0x09 */ u8 window1Timer;
    /* 0x0A */ u8 side;                     // which Game Pak (0/1); selects the 0xA960 block of D_8850D6D8
    /* 0x0C */ s16 cursorX;                 // 0..5
    /* 0x0E */ s16 cursorY;                 // 0..4
    /* 0x10 */ u8 bufferShown;              // which of decoded[] is drawn
    /* 0x11 */ u8 bufferNext;               // which of decoded[] func_88500D60 fills next
    /* 0x14 */ u8 *decoded[2];              // capacity * 0xC80 bytes each, from the main pool
    /* 0x1C */ s16 *texture1C;              // ResourceManager_GetTexture(154, 0); [0], [1] = width, height
    /* 0x20 */ s16 *texture20;              // ResourceManager_GetTexture(241, 0)
    /* 0x24 */ s16 *texture24;              // ResourceManager_GetTexture(243, 0)
    /* 0x28 */ s16 *texture28;              // ResourceManager_GetTexture(252, 0)
    /* 0x2C */ u8 capacity;                 // GbSave_GetRecordCapacity(33)
    /* 0x2D */ u8 unk_2D;                   // 9 or 14 (Game_GetLanguageMode)
    /* 0x2E */ u8 rowCount;                 // rows read after row 0
    /* 0x2F */ u8 listCount;                // non-empty rows listed in list[]
    /* 0x30 */ s8 listSelected;             // driven by listScroll
    /* 0x31 */ u8 list[15];                 // list[0] = 0, then the row index of each non-empty row
    /* 0x40 */ Fragment29Node listScroll;   // N64 0x20 bytes: mode at 0x44, phase at 0x56
    /* 0x60 */ s32 unk_60;
    /* 0x64 */ s32 unk_64;
    /* 0x68 */ Fragment29Envelope envelope68;
    /* 0x74 */ Fragment29Envelope envelope74;
    /* 0x80 */ s32 unk_80;
    /* 0x84 */ s32 unk_84;
    /* 0x88 */ s32 dialogCancel;            // the cancel result of LabPC_OpenMessageDialog (func_88501274)
    /* 0x8C */ s16 layout[12];              // x positions and widths, two sets by Game_GetLanguageMode; N64 0x8C..0xA2
} Fragment34State;
#define F34_LAYOUT(o) (D_8850D6D0->layout[((o) - 0x8C) / 2]) // PORT: N64 offset 0x8C..0xA2 -> layout[]
extern Fragment34State *D_8850D6D0;

typedef struct {
    u32 pad00[7];
    u16 pad1C;
    u8 flags;
    u8 pad1F[7];
    u16 kind;
    u8 pad28[US_JP(0x30, 0x2C)];
} Record;

typedef struct {
    u8 unk_00;
    u8 type;
    u8 unk_02[18];
} Fragment34Entry;

typedef struct {
    u8 count;
    u8 pad01[3];
    u8 items[30][US_JP(0x58, 0x54)];
    u8 name[0x20];
} Fragment34BoxRow;

typedef struct {
    s8 id;
    u8 pad001[0xC8B];
    Fragment34BoxRow rows[1];
} Fragment34BoxGroup;

typedef struct { u8 pad00[0x30]; s8 cur; s8 sel[2]; } Fragment34SelView;

typedef struct { u8 pad00[0x2C]; u8 curRecord; } Fragment34RecordView;


/* D_885229B0: the trade machine's four slot records (0x194 bytes each on the N64; D_88523000 follows them). The
 * model object sits at 0x28. PORT: host layout: the model is the host struct (its N64 size was 0x168), so the record
 * is larger than 0x194 and the slots are walked by element, not by byte stride. */
typedef struct {
    /* 0x000 */ s32 unk_000;
    /* 0x004 */ s16 unk_004;
    /* 0x006 */ u8 unk_006[2];
    /* 0x008 */ s32 unk_008;            // readiness (func_88504828): 0 ready, 1..4 a reason (message 0x34/9..0xC)
    /* 0x00C */ s16 unk_00C;
    /* 0x00E */ s16 unk_00E;
    /* 0x010 */ s16 unk_010;
    /* 0x012 */ s16 unk_012;
    /* 0x014 */ s16 unk_014;
    /* 0x016 */ s16 unk_016;
    /* 0x018 */ s16 unk_018;
    /* 0x01A */ s16 unk_01A;
    /* 0x01C */ f32 unk_01C;
    /* 0x020 */ f32 unk_020;
    /* 0x024 */ f32 unk_024;
    /* 0x028 */ S1_unk_D_86002F58_004_000 model;
    /* 0x190 */ s16 unk_190;
} unk_D_885229B0;

/* D_88523010. N64: windows at 0x00..0x14, mode 0x18, selection 0x1C, timer 0x1E, transition 0x20, values 0x24..0x2C.
 * PORT: host layout; byte offsets in the decomp map to these fields. */
typedef struct F34ConfirmMenu {
    LabWindowNode *windows[6];
    s32 mode;
    s8 selection;
    s16 timer;
    s32 transition;
    s16 values[5];
} F34ConfirmMenu;

typedef struct MenuResult {
    s32 state;
    s32 unk_04;
    s32 unk_08;
} MenuResult;

typedef struct { u8 b[20]; } Ent8850779C;

typedef struct { s32 unk_00; s16 unk_02; s16 unk_04; s16 unk_06; s16 unk_08; s16 unk_0A; s16 unk_0C; s16 unk_0E; s16 unk_10; s16 unk_12; f32 unk_14; f32 unk_18; f32 unk_1C; } unk_D_88523100;

typedef struct { s32 unk_00; s16 unk_04; s16 unk_06; s16 unk_08; s16 unk_0A; s16 unk_0C; u16 unk_0E; f32 unk_10; u16 unk_14; u16 unk_16; s16 unk_18; } unk_D_88523030;

typedef struct { s16 unk_00; s16 unk_02; s16 unk_04; } unk_func_88509418_012;

typedef struct {
    s32 unk_00;
    s16 unk_04;
    s16 unk_06;
    s16 unk_08;
    s16 unk_0A;
    s16 unk_0C;
    s16 unk_0E;
    s16 unk_10;
    unk_func_88509418_012 unk_12[10];
} unk_func_88509418;

typedef struct Fragment34EvolutionState {
    /* 0x0 */ u8 species;
    /* 0x4 */ u8 *pokemon;
    /* 0x8 */ u8 view;
} Fragment34EvolutionState;

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} unk_D_88523148;
extern unk_D_88523148 D_88523148;

/* Function prototypes */
void func_88500020(void);
void func_88500460(s32 arg0);
void func_88500494(void);
s32 func_8850052C(void);
s8 func_88500E4C(void);
void func_88500E80(void);
void func_88500EF4(void);
void func_88500F08(void);
void func_885010EC(void);
void func_885011EC(u8* arg0);
s32 func_88501380(void);
void func_88501570(void);
void func_88501AE8(void);
void func_88503644(void);
void func_885037EC(void);
s32 func_885045B0(s32 mode, void *arg1); // PORT: as defined in src/fragments/trade_machine/fragment34_1C1BC0.c
void func_88504704(void);
s16 func_885047B4(u8 *arg0);
void func_88504828(void);
void func_88504D9C(void);
void func_88504EAC(void);
void func_88504EB8(void);
void func_88504EE8(void);
void func_88505264(unk_D_885229B0 *arg0);
void func_885053E8(void *arg0);
void func_88505440(unk_D_885229B0 *arg0);
void func_88505460(void *arg0);
void func_88505514(void *arg0);
void func_885055A0(void);
void func_88505718(void);
void func_885057BC(void);
void func_885057F4(void);
void func_885059B8(void);
void func_88505E9C(void);
void func_88506018(void);
void func_88506618(void);
void func_88506990(void);
void func_885069C0(void);
void func_88506A20(void);
void func_88507724(void);
void func_8850779C(void);
void func_88508780(u8 *arg0);
void func_885087D4(unk_D_88523100 *arg0);
void func_8850889C(unk_D_88523100 *arg0);
void TradeCable_UpdateLightWaitPulse(unk_D_88523100 *arg0);
void func_88508B98(unk_D_88523100 *arg0);
void func_88508BEC(u8 *arg0);
void TradeCable_UpdateLightFlashPulse(unk_D_88523100 *arg0);
void func_88508D34(unk_D_88523100 *arg0);
void func_88508E34(void);
void func_88509290(void);
void func_885093F0(void);
void func_88509538(u8 *arg0);
void func_885095EC(unk_func_88509418 *ball);
void TradeCable_SpawnBallTrailGhost(unk_func_88509418 *arg0);
void func_8850974C(u8 *arg0);
void func_88509870(u8 *arg0);
void func_8850998C(void);
void func_88509A38(void);
void func_88509E74(void);
void func_88509EC8(void);
void func_88509F40(void);
void func_88509F68(s16 arg0);
void func_8850A2F4(void);
void func_8850A3F0(void);
void func_8850A5CC(void);
void func_8850A614(void);
void func_8850A6C8(void);
void func_8850A710(void);
void func_8850A8BC(void);
void func_8850A958(void);
void func_8850A988(void);
void func_8850AAA8(void);
void func_8850ABCC(void);
void func_8850ACD8(void);
void func_8850B914(s16 arg0, s16 arg1, f32 arg2);
void func_8850B980(s16 arg0, s16 arg1, f32 arg2, s16 arg3, s16 arg4, s16 arg5);
void func_8850B9F4(s16 arg0, s16 arg1, f32 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6);
void func_8850BDE8(void);


void func_885002A0(s32 mode);
u8 * func_88500CF0(u8 arg0);
void func_88500D60(s8 arg0);
void func_88501274(s16 arg0);
s32 func_8850130C(u8 *arg0, s32 arg1, s32 arg2);
void func_88504AF0(s16 x, s16 y);
void func_88505038(void *arg0, s32 arg1);
void func_88505A7C(void);
void func_88505B58(void);
void func_88505EDC(void);
void func_88506AA8(void);
void func_8850716C(void);
void func_88507370(void);
void func_885075A8(void);
void func_88507FA8(s32 arg0);
void func_88508490(void);
void func_885084EC(u8 arg0, s32 arg1);
void func_88508F78(s16 x, s16 y, f32 scale, s16 idx);
void func_88509418(u8 arg0, s32 arg1);
void func_8850A0EC(s32 arg0);
void func_8850AFDC(u8 *arg0, s16 arg1, s16 arg2, f32 arg3, s16 arg4, s16 arg5, s16 arg6);
void func_8850B2DC(u8 *tex0, u8 *tex1, s16 x, s16 y, f32 scale, s16 arg5, s16 arg6, s16 arg7, u16 arg8, s16 arg9);
void func_8850BACC(s16 arg0, s16 arg1, f32 arg2, s16 arg3, s16 arg4, s16 arg5);
void func_8850C514(s16 arg0, s16 arg1, f32 arg2, s16 arg3, s16 arg4, s16 arg5);
s32 func_8850CED8(s32 arg0);


extern unk_D_885229B0 D_885229B0[4]; // PORT: C-owned (fragment34_port_globals.c); lifted as one record
extern F34ConfirmMenu *D_88523010;

/* Four 20-byte player-info records filled by func_88504704; byte offsets are used
   throughout (e.g. D_8850D67C + base->id * 20 for the sibling record), so the array
   is declared as bytes rather than Fragment34Entry. */
extern u8 D_8850D678[];
/* Trade menu state word plus the two result words; scalar users read/write .state. */
extern MenuResult D_88523018;

/* The trade machine menu state at D_885229A0 (0x24 bytes on the N64: four window slot pointers, the blink envelope at
 * 0x10, a flag at 0x1C and a word at 0x20).
 * PORT: the scalars stay at their N64 offsets in n64[]; the four window pointers go at the end. */
typedef struct TradeMenuState {
    u8 n64[0x24];
    LabWindowNode *windows[4]; // N64 0x00..0x0C: D_8800ED50 slots
} TradeMenuState;
#define TRADE_MENU ((TradeMenuState *)D_885229A0)
extern u8 *D_885229A0; // PORT: untyped (was unk_D_885229A0 *): the block is allocated and read at N64 offsets

// PORT: the trade machine's two geo layouts (process_geo_layout results; s32 slots on the N64), C-owned in
// fragment34_port_globals.c.
extern void *D_88523000;
extern void *D_88523004;

extern GfxImage *D_8852304C; // PORT: a GfxImage_Allocate render target (was s32), C-owned in fragment34_port_globals.c

#endif // _FRAGMENT34_H_
