#ifndef _FRAGMENT44_H_
#define _FRAGMENT44_H_

#include "global.h"
#include "6AA80.h"

/* Controller input state of fragment 44; D_8AF263C0 points to it. */
typedef struct MenuInputState {
    u8 header[6];
    /* 0x06 */ u16 held;
    /* 0x08 */ u16 pressed;
    /* 0x0A */ u16 released;
    /* 0x0C */ u16 repeat;
} MenuInputState;
extern MenuInputState *D_8AF263C0;

typedef struct unk_func_8AF0007C {
    u32 unk_00;
    s16 unk_04;
    u16 held;
    u16 pressed;
    u16 unk_0A;
    u16 repeat;
    u8 unk_0E[26];
} unk_func_8AF0007C;

#include "4EE50.h" // PORT: UiNode
#include "44300.h" // PORT: PokeIconList44300
#include "43700.h" // PORT: ModelPreviewState
#include "47580.h" // PORT: struct FontItemGroup
#include "fragments/academy_shared_library/fragment43.h" // PORT: the Academy library, declared once

// One loaded UI page (a layout from resource archive 6 built into a node tree): ten slots at D_8AF2BE98.
// PORT: the N64 slot is 0xC bytes with the page tree as a 32-bit word at 0x8; here it is a host pointer.
typedef struct F44PageSlot {
    /* 0x0 */ s16 serial; // load order (D_8AF2BF10 when loaded); 0 = free
    /* 0x2 */ s16 id;     // layout id in archive 6
    /* 0x4 */ s16 state;  // 1 = loaded by func_8AF00410 (not drawn by func_8AF00620)
    /* 0x8 */ UiNode *page;
} F44PageSlot; // size = 0xC on the N64

extern F44PageSlot D_8AF2BE98[10];

UiNode *func_8AF003A8(s16 arg0);
F44PageSlot *func_8AF00410(s16 arg0);
F44PageSlot *func_8AF00504(s16 arg0);
F44PageSlot *func_8AF0017C(s16 arg0);
F44PageSlot *func_8AF00240(s16 arg0);

typedef struct F44LoadInputs {
    u8 tag_key;
    s16 asset;
    s16 state;
} F44LoadInputs;

typedef struct F44LoadWork {
    F44PageSlot *found;
    s32 tag;
    F44PageSlot *entry;
    UiNode *record;
    void *stream; // PORT: the layout (was s32)
    void *pool;
    F44LoadInputs inputs;
} F44LoadWork;

typedef struct F44LoadState {
    s32 tag;
    u8 flag;
} F44LoadState;

struct Fragment44RowJob {
    s32 tag;
    void *owner;
    u16 *pixels;
    s16 width;
    s16 rows;
    s16 position;
    s16 step;
    s32 active;
};

struct ScrollInput {
    u8 header[6];
    u16 held;
    u16 pressed;
    u16 unknown;
    u16 repeat;
};

struct UnkEntry8 {
    u16 id;
    u16 v[3];
};

typedef struct { s32 unk_0; } unk_D_8AF2BFB4;
extern u8 *D_8AF2BDCC; // a texture (ResourceManager_GetTexture(0xAB, 2))

// PORT: host layouts for the Academy list object (D_8AF2A5B8, reached through D_8AF26460, D_8AF26560, D_8AF26930,
// D_8AF27130 and the other per-screen pointers). On the N64 an object is 0x52C bytes: a 0x28-byte header and a
// 0x504-byte body that is either a scrolling icon grid (the Pokedex-style pickers, func_8AF02DA4/func_8AF0326C)
// or the lesson book (func_8AF05C10/func_8AF065DC). Offsets in the comments are the N64 ones; both bodies hold
// pointers, so the host layout differs.

// A lesson record (D_8AF27E30, D_8AF28274, D_8AF284E4; 0x34 bytes on the N64).
struct unk_D_8AF27E30 {
    /* 0x00 */ u8 index; // 1-based; the rest of the word is zero
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ s32 key;  // id of the record's node on the lesson page
    /* 0x08 */ s32 unk_08; // the keys of the neighbouring records (0 for none)
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ s32 unk_14; // id of a node on the map page
    /* 0x18 */ s32 unk_18;
    /* 0x1C */ s32 unk_1C;
    /* 0x20 */ s32 unk_20; // the lesson the record opens
    /* 0x24 */ s32 unk_24;
    /* 0x28 */ s32 unk_28; // text entries
    /* 0x2C */ s32 unk_2C;
    /* 0x30 */ UiNode *node; // filled in by func_8AF04CC8
}; // size = 0x34 on the N64
extern struct unk_D_8AF27E30 D_8AF27E30[], D_8AF28274[], D_8AF284E4[];

// A test of the Academy (D_8AF279F0, D_8AF27BCC, D_8AF27D20: 7, 5 and 4 records; 0x44 bytes on the N64).
// func_8AF220E8 selects the table into D_8AF3A198; func_8AF2205C fills the host fields.
struct unk_D_8AF279F0 {
    /* 0x00 */ s16 id;        // the picture id (ResourceManager_LoadTrainerImage(0, id, n))
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ s32 unk_04;    // ids of three nodes of the test page
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s32 unk_10;    // the lesson book key and cursor key (func_8AF079FC)
    /* 0x14 */ s32 unk_14;
    /* 0x18 */ u8 picture[2]; // which of textures[] to draw: [0] normally, [1] for the selected cleared test
    /* 0x1A */ u8 species[3]; // the party the test asks for, in any order (func_8AF2228C)
    /* 0x1D */ u8 pad1D[3];
    /* 0x20 */ UiNode *nodes[5]; // the nodes of unk_04, unk_08, unk_0C, then 'ff_N' and 'fb_N'
    /* 0x34 */ u8 *textures[3];
    /* 0x40 */ s16 status;    // func_80054410: 1 cleared, 2 ...
    /* 0x42 */ u8 pad42[2];
};
extern struct unk_D_8AF279F0 D_8AF279F0[], D_8AF27BCC[], D_8AF27D20[];

// One page of the lesson book.
typedef struct F44BookPage {
    /* 0x0 */ UiNode *page;
    /* 0x4 */ UiNode *end;   // the page's 'endl' node
    /* 0x8 */ void *layout;  // UiScript_Load
} F44BookPage; // size = 0xC on the N64

typedef struct F44Book {
    /* 0x000 */ F44BookPage pages[100];
    /* 0x4B0 */ s32 count;
    /* 0x4B4 */ s32 pageId;
    /* 0x4B8 */ s32 key;     // the selected record (struct unk_D_8AF27E30.key)
    /* 0x4BC */ s32 unk_4BC; // copied with key from the record's unk_08
    /* 0x4C0 */ s32 cursorKey;
    /* 0x4C4 */ s32 unk_4C4;
    /* 0x4C8 */ UiNode *frame; // the 'waku' node
    /* 0x4CC */ s32 cursorX;
    /* 0x4D0 */ s32 cursorY;
    /* 0x4D4 */ s32 left;
    /* 0x4D8 */ s32 right;
    /* 0x4DC */ s32 top;
    /* 0x4E0 */ s32 bottom;
    /* 0x4E4 */ s32 scrollX;
    /* 0x4E8 */ s32 scrollY;
    /* 0x4EC */ s32 targetY;
    /* 0x4F0 */ s32 unk_4F0;
    /* 0x4F4 */ s32 unk_4F4;
    /* 0x4F8 */ s32 dir;
    /* 0x4FC */ s16 moving;
    /* 0x4FE */ s16 pad4FE;
    /* 0x500 */ struct unk_D_8AF27E30 *record;
} F44Book; // size = 0x504 on the N64

// One loaded icon of the grid.
typedef struct F44GridCell {
    /* 0x0 */ s16 active;
    /* 0x2 */ s16 unk_2;
    /* 0x4 */ s16 x;
    /* 0x6 */ s16 y;
    /* 0x8 */ s16 code;
    /* 0xA */ s16 unk_A;
    /* 0xC */ void *texture; // GfxImage_Allocate
} F44GridCell; // size = 0x10 on the N64

typedef struct F44Grid {
    /* 0x00 */ s16 width;
    /* 0x02 */ s16 height;
    /* 0x04 */ s32 scroll;
    /* 0x08 */ s32 targetScroll;
    /* 0x0C */ s16 column;
    /* 0x0E */ s16 cursorRow; // row on screen
    /* 0x10 */ s16 row;       // row in the list
    /* 0x12 */ s16 moving;
    /* 0x14 */ s16 speed;
    /* 0x16 */ s16 selected;
    /* 0x18 */ s16 mode;
    /* 0x1A */ s16 unk_1A;
    /* 0x1C */ s16 *items;    // -1-terminated
    /* 0x20 */ s32 count;
    /* 0x24 */ s32 columnStep; // N64 code also reads its low half as an s16
    /* 0x28 */ s32 rowStep;    // likewise
    /* 0x2C */ s32 columns;    // likewise
    /* 0x30 */ s32 lastRow;
    /* 0x34 */ s32 left;
    /* 0x38 */ s32 top;
    /* 0x3C */ s16 visibleRows;
    /* 0x3E */ s16 unk_3E;
    /* 0x40 */ s16 lastRow16;
    /* 0x42 */ s16 maxScroll;
    /* 0x44 */ s16 firstRow;
    /* 0x46 */ s16 loadRows;
    /* 0x48 */ s16 cellCount;
    /* 0x4A */ s16 cellTop;
    /* 0x4C */ F44GridCell cells[36];
} F44Grid; // size = 0x28C on the N64

typedef union F44ListBody {
    F44Grid grid;
    F44Book book;
} F44ListBody; // size = 0x504 on the N64

typedef struct F44ListObject {
    /* 0x00 */ s32 kind;
    /* 0x04 */ s32 unk_04;
    /* 0x08 */ s32 x;
    /* 0x0C */ s32 y;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ s32 unk_14;
    /* 0x18 */ s32 unk_18;
    /* 0x1C */ s32 unk_1C;
    /* 0x20 */ u8 unk_20[2];
    /* 0x22 */ u8 colors[6];
    /* 0x28 */ F44ListBody body;
} F44ListObject; // size = 0x52C on the N64

extern F44ListObject D_8AF2A5B8[4];
extern MenuScrollState D_8AF38828, D_8AF39588, D_8AF39930;
extern s16 D_8AF2BAD0[];
// Pointers to D_8AF2A5B8, one per screen.
extern F44ListObject *D_8AF26460, *D_8AF26560, *D_8AF26930, *D_8AF26944, *D_8AF26A20, *D_8AF26A30, *D_8AF27130, *D_8AF27150, *D_8AF27930, *D_8AF27940, *D_8AF27960, *D_8AF27970, *D_8AF279A0, *D_8AF279B0;

// A move of the library's move lists (D_8AF2D5C8 and D_8AF2D758, 20 entries; D_8AF2D8E8, 200). 0x14 bytes on the
// N64: byte 0 the move, 1-4 and 6-9 how each list learns it, 5 its type, 0xA a flag; the name text at 0xC.
typedef struct F44MoveSlot {
    /* 0x00 */ u8 b[12];
    /* 0x0C */ u8 *name; // Text_GetString(6, move - 1)
    /* 0x10 */ u8 c[4];  // flags of the other learn methods (func_8AF0BBF0)
} F44MoveSlot;
extern F44MoveSlot D_8AF2D5C8[], D_8AF2D758[], D_8AF2D8E8[];
extern F44MoveSlot *D_8AF2E888; // PORT: was u8 * in variables.h


struct MenuGridEntry {
    u8 kind;
    u8 palette;
    u8 unknown;
    u8 blink;
};

typedef struct {
    u32 w;
} F8AF13718_Word;


typedef struct Unk8AF19CB0 {
    u8 unk0;
    u8 unk1;
    u8 pad[2];
    void *unk4;
    void *unk8;
} Unk8AF19CB0;

typedef struct {
    /* 0x0 */ s16 pos;
    /* 0x2 */ s16 top;
    /* 0x4 */ s16 dir;
    /* 0x6 */ s16 unk[4];
} ScrollState; // size = 0xE





typedef struct Fragment44ImageReference {
    s32 value;
} Fragment44ImageReference;





typedef struct {
    /* 0x0 */ u16 a : 16;
    /* 0x2 */ u8 b : 8;
    /* 0x3 */ u8 c : 8;
} unk_func_8AF25A84;

/* Function prototypes */
#ifdef VERSION_JP
// The languages other than Japanese can lock part of the content. JP has no such check.
#define func_8AF00020() 1
#else
s32 func_8AF00020(void);
#endif
void func_8AF00620(void);
void func_8AF00690(void);
void func_8AF00760(void);
void func_8AF00760_padding(void);
void func_8AF00770(s16 arg0);
void func_8AF00D90(void);
void func_8AF00E24(void);
void func_8AF0145C(void);
s32 func_8AF01618(u8 arg0, u8 arg1);
void func_8AF016BC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, u8 *arg5);
void func_8AF016BC_padding(void);
void func_8AF01750(void);
void Font_EndTexturedTextRendering_fragment44(void);
void func_8AF017A4(void);
void func_8AF01910(void);
void func_8AF01A0C(s16 x, s16 y, s16 width, s16 height, void *image, s16 stride);
void func_8AF01EAC(void);
void func_8AF01FFC(void);
s32 func_8AF02208(s32 arg0, NodeA1FC *arg1);
void Fragment44_RenderScrollRecord(u8 *buffer, F44GridCell *record, s16 code, s16 index, s16 x, s16 y);
s32 func_8AF02584(u8 *arg0, F44ListObject *arg1, s16 arg2, s16 arg3, s16 arg4);
void Fragment44_CullScrollRecordsAbove(F44ListObject *arg0);
void Fragment44_CullScrollRecordsBelow(F44ListObject *arg0);
void func_8AF0299C(F44ListObject *arg0);
void Fragment44_PrepareTrailingScrollRow(F44ListObject *arg0);
void func_8AF02AE0(F44ListObject *arg0, struct Fragment44RowJob *job, s32 tag);
void func_8AF02DD0(F44GridCell *arg0);
void func_8AF02F18(F44ListObject *arg0);
void func_8AF0282C(struct Fragment44RowJob *job, s16 mode);
void func_8AF02DA4(F44ListObject *arg0, s16 *arg1);
s32 func_8AF0326C(F44ListObject *arg0);
s16 *func_8AF01718(s16 *arg0, s32 arg1);
void Fragment44_StepScrollUp(F44ListObject *arg0);
void Fragment44_StepScrollDown(F44ListObject *arg0);
void Fragment44_AlignAndStepScrollUp(F44ListObject *arg0);
void Fragment44_AlignAndStepScrollDown(F44ListObject *arg0);
void func_8AF035E0(F44Book *arg0);
void func_8AF03624(F44Book *arg0);
void func_8AF03798(void);
void func_8AF037EC(void);
s32 func_8AF03B38(void);
void func_8AF03B74(void);
s32 func_8AF03D34(s32 arg0, UiNode *arg1);
s32 func_8AF03DA8(s32 arg0, UiNode *arg1);
s32 func_8AF03DF0(s32 arg0, UiNode *arg1);
s32 func_8AF03F14(s32 arg0, UiNode *arg1);
s32 func_8AF03F4C(s32 arg0, UiNode *arg1);
s32 func_8AF03FF8(s32 arg0, UiNode *arg1);
s32 func_8AF04340(s32 arg0, UiNode *arg1);
s32 func_8AF04404(s32 arg0, UiNode *arg1);
s32 func_8AF044C4(s32 arg0, UiNode *arg1);
void func_8AF04514(UiNode *arg0);
void func_8AF04530(UiNode *arg0);
void func_8AF0454C(UiNode *arg0);
s32 func_8AF0455C(s32 arg0, UiNode *arg1);
void func_8AF04894(s32 arg0, UiNode *arg1);
s32 func_8AF04A14(s32 arg0, UiNode *arg1);
s32 func_8AF04A54(s32 arg0, UiNode *arg1);
void func_8AF04C50(F44ListObject *arg0, UiNode *arg1, struct unk_D_8AF27E30 *arg2);
void func_8AF04CC8(F44ListObject *arg0, UiNode *arg1, struct unk_D_8AF27E30 *arg2);
void func_8AF04E8C(UiNode *arg0);
void func_8AF04F38(UiNode *arg0);
void func_8AF0501C(F44ListObject *arg0, s32 arg1, s32 arg2);
void func_8AF05C10(F44ListObject *arg0);
struct unk_D_8AF27E30 *func_8AF05DC8(F44Book *arg0);
s32 func_8AF05E94(F44Book *arg0);
void func_8AF05EE0(F44ListObject *arg0);
s32 func_8AF06404(F44Book *arg0);
void func_8AF06450(F44ListObject *arg0, s32 arg1);
s32 func_8AF065DC(F44ListObject *arg0);
void func_8AF06E74(F44ListObject *arg0, s32 arg1);
void func_8AF06EA4(F44ListObject *volatile arg0);
void func_8AF070B4(void);
void func_8AF07110(void);
void func_8AF07160(void);
s32 func_8AF07180(void);
void func_8AF071A8(void);
void func_8AF07210(void);
void func_8AF07300(void);
void func_8AF073B4(void);
s16 func_8AF0769C(void);
void func_8AF07954(void);
void func_8AF07960(s16 arg0, s16 arg1);
void func_8AF07A90(void);
s32 func_8AF07BC0(void);
void func_8AF07C84(void);
void func_8AF07CB0(UiNode *arg0, s32 arg1, s32 arg2);
void func_8AF07CBC(void);
void func_8AF07EBC(void);
void func_8AF07FF0(void);
void func_8AF08000(void);
void func_8AF08390(void);
s16 func_8AF08538(s16 arg0);
s32 func_8AF08644(s16 arg0);
s16 func_8AF086C4(s16 arg0);
s16 func_8AF087D4(void);
void func_8AF0894C(void);
s32 func_8AF08980(s32 mode, UiNode *record);
s32 func_8AF08A1C(s32 mode, UiNode *record);
void func_8AF08AC0(void);
void func_8AF08B14(void);
void func_8AF08B68(UiNode *arg0, s32 arg1, s32 arg2);
void func_8AF08B74(void);
void func_8AF08CB4(void);
s16 func_8AF09130(void);
void func_8AF09B2C(void);
void func_8AF09B60(void);
void func_8AF09BC4(void);
void func_8AF09CF4(void);
s16 func_8AF0A0B4(void);
void func_8AF0A244(void);
void func_8AF0A340(void);
void func_8AF0A4AC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
s32 func_8AF0A6E4(s32 phase, UiNode *object);
s32 func_8AF0A800(ModelPreviewState *arg0);
s32 func_8AF0A850(s32 arg0, UiNode *arg1);
void func_8AF0A888(void);
void func_8AF0A900(s16 arg0);
void func_8AF0AB84(u8 arg0);
void func_8AF0ACDC(void);
void func_8AF0B724(s32 arg0, s32 arg1);
void func_8AF0B850(void);
void func_8AF0BB04(void);
s32 func_8AF0BB40(s16 move);
void func_8AF0BBF0(void *arg0);
void func_8AF0BD2C(void *arg0);
void func_8AF0C1D8(void *arg0);
s32 func_8AF0C5BC(s16 arg0, s16 arg1);
s16 func_8AF0C6F8(F44MoveSlot *arg0);
s16 func_8AF0C758(void);
s32 func_8AF0C7C8(F44MoveSlot *arg0, F44MoveSlot *arg1);
u8 func_8AF0C96C(u8 *arg0);
s32 func_8AF0D29C(s16 id);
void func_8AF0D704(void);
void func_8AF0D7C8(void);
void func_8AF0E084(void);
void func_8AF0E0D8(void);
void func_8AF0E130(void);
s16 func_8AF0E190(void);
void func_8AF0E838(void);
s32 func_8AF0EFF0(void *arg0);
void func_8AF0F2EC(void);
s32 func_8AF1000C(void);
s32 func_8AF1025C(s16 code);
void func_8AF102AC(s16 x, s16 y, u8 *image);
void func_8AF1043C(void);
void func_8AF10540(void);
void func_8AF10840(void);
void func_8AF108BC(void);
void func_8AF10938(UiNode *arg0, s32 arg1, s32 arg2);
void func_8AF10944(void);
void func_8AF10AB8(void);
void func_8AF10D08(void);
s16 func_8AF113D8(void);
void func_8AF12398(void);
void func_8AF123C0(void);
u8 *func_8AF1271C(u8 *output, s16 *table, u16 mask);
s32 func_8AF129F8(u8 arg0);
void func_8AF12A4C(u8 *record);
void func_8AF12E7C(void);
void func_8AF12EB8(void);
s32 func_8AF133C0(void);
void func_8AF13718(void);
void func_8AF13B30(void *arg0);
void func_8AF14648(void);
void func_8AF14D3C(void);
void func_8AF15080(void);
void func_8AF152A8(void);
void func_8AF15384(u8 arg0);
void func_8AF154EC(s32 arg0, s32 arg1);
s32 func_8AF15E80(s32 arg0, UiNode *arg1);
void func_8AF15EF0(void);
void func_8AF15F28(void);
s16 func_8AF16064(void);
void func_8AF1666C(void);
void func_8AF169A4(void);
s16 func_8AF16D2C(void);
void func_8AF16DC8(void);
void func_8AF16E60(void);
void func_8AF171D8(u8 *arg0);
void func_8AF1722C(void);
void func_8AF17264(void);
s16 func_8AF174DC(void);
void func_8AF176C4(void);
s32 func_8AF179C0(s32 mode, UiNode *record);
s32 func_8AF17A5C(s32 mode, UiNode *record);
void func_8AF17AF8(void);
s32 func_8AF17BA8();
void func_8AF17F0C(UiNode *arg0, s32 arg1, s32 arg2);
void func_8AF17F18(void);
void func_8AF1812C(void);
void func_8AF18190(void);
void func_8AF181F4(void);
void func_8AF18808(f32 *arg0, f32 arg1, f32 arg2);
void func_8AF18848(f32 *arg0, f32 arg1, f32 arg2);
s16 func_8AF18888(void);
void func_8AF19850(void);
u8 *func_8AF19908(u8 *arg0);
u8 *func_8AF19970(u8 *arg0);
s32 func_8AF19BA0(s32 arg0);
void func_8AF19CB0(s16 arg0, s16 arg1);
void func_8AF1A72C(void);
void func_8AF1A764(void);
s16 func_8AF1AE30(void);
void func_8AF1B23C(void);
void func_8AF1B4DC(void);
void func_8AF1B5E0(void);
s16 func_8AF1B770(void);
void func_8AF1B910(void);
s32 func_8AF1B960(s32 arg0, UiNode *arg1);
s32 func_8AF1B9C0(s32 arg0, UiNode *arg1);
s32 func_8AF1BA18(s32 arg0, UiNode *arg1);
s32 func_8AF1BAE8(s32 arg0, void *arg1);
void func_8AF1BB9C(void);
s32 func_8AF1BED8(void);
s32 func_8AF1BF00(void);
s16 func_8AF1BF38(void);
void func_8AF1C31C(void);
s32 func_8AF1C3A0(s32 mode, UiNode *record);
s32 func_8AF1C43C(s32 mode, UiNode *record);
s32 func_8AF1C4D8(s32 mode, UiNode *record);
void func_8AF1C574(void);
void func_8AF1C5F0(void);
void func_8AF1C66C(UiNode *arg0, s32 arg1, s32 arg2);
void func_8AF1C678(void);
void func_8AF1C830(void);
void func_8AF1CDAC(f32 *arg0, f32 arg1, f32 arg2);
void func_8AF1CDEC(f32 *arg0, f32 arg1, f32 arg2);
s16 func_8AF1CE2C(void);
void func_8AF1DB30(void);
void func_8AF1DB40(void);
void func_8AF1DBA4(void);
void func_8AF1DCD4(void);
s16 func_8AF1E034(void);
void func_8AF1E1F4(void);
void func_8AF1E45C(void);
void func_8AF1E4B0(void);
void func_8AF1E54C(void);
s16 func_8AF1E840(void);
void func_8AF1E8E4(void);
void func_8AF1E980(void);
void func_8AF1E9D4(void);
void func_8AF1EAF4(void);
s16 func_8AF1EEA8(void);
void func_8AF1F038(void);
s32 func_8AF1F1F0(s32 arg0, UiNode *arg1);
s32 func_8AF1F40C(u8 arg0, s16 arg1);
s32 func_8AF1F490(u8 arg0, s32 arg1);
s32 func_8AF1F514(s16 arg0);
s32 func_8AF1F590(s16 arg0);
void func_8AF1F5F0(void);
void func_8AF1F7B8(void);
void func_8AF1F898(void);
void func_8AF1FC80(void);
void func_8AF1FCA4(void);
s16 func_8AF2078C(void);
void func_8AF208D0(void);
s32 func_8AF20950(s32 arg0, UiNode *arg1);
void func_8AF20A78(UiNode *arg0, F44ListObject *destination);
void func_8AF20B7C(void);
s16 func_8AF20DB0(void);
void func_8AF20E4C(void);
void func_8AF20FF8(UiNode *arg0, F44ListObject *destination);
void func_8AF210FC(s16 arg0);
void func_8AF2123C(void);
s16 func_8AF21610(void);
void func_8AF21864(void);
void func_8AF21960(F43_49A8State *arg0, u16 *arg1);
s16 func_8AF21C04(void);
void func_8AF21C58(void);
void func_8AF21D14(void);
void func_8AF21EE0(void);
UiNode *func_8AF220E8(void);
void func_8AF221C4(void);
s32 func_8AF2228C(void);
s32 func_8AF22384(void);
void func_8AF22594(void);
void func_8AF233B4(void);
void func_8AF23B38(void);
void func_8AF2447C(void);
void func_8AF2458C(void);
void func_8AF24628(void);
void func_8AF24A7C(void);
void func_8AF24AE0(void);
void func_8AF25028(void);
void func_8AF25870(s16 arg0);
void func_8AF25908(void);
s16 func_8AF25974(void);
s16 func_8AF25A84(s16 arg0);
void func_8AF25DF0(void);
void func_8AF25EA0(void);
void func_8AF2610C(void);
void func_8AF26154(void);
void func_8AF261C0(void);
void func_8AF26234(void);
void func_8AF262AC(void);
void func_8AF26324(void);
void func_8AF263AC(void);


s32 func_8AF00360(s32 arg0);
void func_8AF0118C(s16 arg0, s16 arg1, void *arg2);
s16 func_8AF01530(s16 arg0);
s16 Trade_GetSelectedBox(s16 arg0);
u8 func_8AF01654(u8 arg0);
void func_8AF01C84(s32 arg0, s32 arg1, u8 *arg2);
void Fragment44_ShiftActiveScrollRecords(F44ListObject *arg0, s16 delta);
void Fragment44_InitializeScrollList(F44ListObject *arg0, s16 *arg1, struct Fragment44RowJob *job, s32 tag);
void func_8AF03678(F44Book *arg0, UiNode *arg1);
s32 func_8AF03878(s32 arg0, UiNode *arg1);
s32 func_8AF03BC4(s32 mode, UiNode *obj);
s32 func_8AF03E38(s32 arg0, UiNode *arg1);
s16 *func_8AF04D68(void);
s32 func_8AF04DB8(s32 id);
s32 func_8AF05E14(F44ListObject *arg0, s32 arg1);
F44BookPage *func_8AF04E2C(F44ListObject *arg0, s32 arg1);
s32 func_8AF013D8(s32 mode, UiNode *record);
void func_8AF079FC(s16 arg0, s16 arg1);
void func_8AF0A3A8(s32 x, s32 y, s16 index);
void func_8AF0CA00(s16 arg0);
void func_8AF0CE6C(s16 arg0, s16 arg1);
void func_8AF0D398(s16 arg0);
s32 func_8AF0F040(s32 mode, UiNode *record);
void func_8AF0F1A0(s32 mode, UiNode *record);
void func_8AF0F220(u8 code);
s32 func_8AF10570(s32 mode, UiNode *record);
s32 func_8AF1060C(s32 mode, UiNode *record);
s32 func_8AF106A8(s32 mode, UiNode *record);
s32 func_8AF10784(s32 mode, UiNode *record);
void func_8AF11358(f32 *arg0, f32 arg1, f32 arg2);
void func_8AF11398(f32 *arg0, f32 arg1, f32 arg2);
u8 *func_8AF12410(u8 *pixels, s16 count);
void func_8AF124A8(s16 category);
u8 *func_8AF125D0(s16 category);
void func_8AF127E8(s16 group, s16 selected);
s32 func_8AF12E30(s16 arg0);
void func_8AF14E40(s16 x, s16 y, s16 width, s16 height, u32 color);
void func_8AF15120(u8 arg0);
void func_8AF15584(s16 arg0, s16 arg1, s16 arg2);
void func_8AF15670(UiNode *arg0);
void func_8AF15954(s16 value, s16 x, s16 y);
void func_8AF15AD8(UiNode *arg0);
void func_8AF16774(u8 arg0);
void func_8AF16878(u8 arg0, u8 arg1);
s32 func_8AF16EB0(u8 arg0);
void func_8AF16EF0(s16 arg0);
s32 *func_8AF19880(s16 arg0);
s32 *func_8AF198C4(s16 arg0);
s32 *func_8AF199D8(s16 arg0);
s16 func_8AF19A1C(s16 arg0);
s32 func_8AF19AC4(u8 arg0);
s32 func_8AF19B40(u8 arg0);
s32 func_8AF19BDC(u8 arg0);
void func_8AF19E24(s16 arg0);
void func_8AF19E50(s16 arg0);
Unk8AF19CB0 *func_8AF19E7C(Unk8AF19CB0 *arg0, s16 *arg1, u16 arg2, s16 arg3);
Unk8AF19CB0 *func_8AF19FAC(Unk8AF19CB0 *arg0, s16 *arg1, u16 arg2, s16 arg3);
void func_8AF1A0DC(s16 arg0);
void func_8AF1A1B8(s16 arg0, s16 arg1);
void func_8AF1A2B8(Unk8AF19CB0 *arg0);
void func_8AF1B4D0(UiNode *arg0, s32 arg1, s32 arg2);
s32 func_8AF1E2F0(u8 arg0, u8 arg1);
s32 func_8AF1F130(s32 arg0, UiNode *arg1);
s32 func_8AF1F294(s32 arg0, UiNode *arg1);
s32 func_8AF1F978(void);
s32 func_8AF20ED0(s32 arg0, UiNode *arg1);
s32 func_8AF219B4(s32 arg0, UiNode *arg1);
void func_8AF21FBC(s16 arg0);
s32 func_8AF223C8(void);
void func_8AF22608(s16 arg0);
void func_8AF24508(s16 arg0);
s32 func_8AF25F40(s16 mode);


extern s32 D_8AF2BF10;
/* Row-job object passed by address to func_8AF0282C; the func_8AF02C28 callers pass its
   address as the output buffer. */
extern struct Fragment44RowJob D_8AF2BDE0, D_8AF2BDF8, D_8AF2BE10, D_8AF2BE28, D_8AF2BE48, D_8AF2BE60;
extern s16 D_8AF2E898;
extern s16 D_8AF2E89A;
extern s16 D_8AF2ECF8;
extern s16 D_8AF2ECFA;
extern s16 D_8AF2ECFC;
extern s16 D_8AF2ECFE;
extern s16 D_8AF2F990;
extern struct MenuGridEntry D_8AF316C8[];
extern s16 D_8AF37798;
extern u8 D_8AF37799;
extern F43_49A8State D_8AF39E00;
extern F43_49A8State D_8AF39E78;
extern F43_49A8State D_8AF39EF0;
extern F43_49A8State D_8AF39F68;
// PORT: the image states for UI nodes 'copr', 'silv' and 'gold' (func_8AF25028 binds them). They were
// declared as an N64-layout view (struct Panel44), so the lifter gave each only 0x78 bytes and func_8AC05E40's host
// F43_49A8State overran them.
extern F43_49A8State D_8AF3A470, D_8AF3A4E8, D_8AF3A560;
extern MenuScrollState D_8AF39FE0; // PORT: was u8
extern MenuScrollState D_8AF39FF0;
extern DualTexture43State D_8AF3A010[1];
extern UiNode *D_8AF3A03C;
extern UiNode *D_8AF3A040;
extern UiNode *D_8AF3A044;
extern UiNode *D_8AF3A048;
extern s16 D_8AF3A080;
extern s16 D_8AF3A082;
extern UiNode *D_8AF3A124;
extern struct unk_D_8AF279F0 *D_8AF3A198;
extern UiNode *D_8AF3A664;

extern F43_49A8State *D_8AF37718;

extern F43_49A8State *D_8AF2CAE4;

extern F43_49A8State *D_8AF300B8;

extern UiNode *D_8AF31184;

extern UiNode *D_8AF3118C;

extern UiNode *D_8AF35198;

extern struct unk_D_8AF27E30 *D_8AF2BF44; // the record under the cursor

extern UiNode *D_8AF37244;

extern UiNode *D_8AF31188;

extern UiNode *D_8AF30134;

extern UiNode *D_8AF3013C;

extern UiNode *D_8AF30144;

extern UiNode *D_8AF3014C;

extern F43_49A8State *D_8AF3771C;

extern F43_49A8State *D_8AF37720;

extern UiNode *D_8AF34FC8;

extern UiNode *D_8AF34FCC;

extern UiNode *D_8AF34FC0;

extern UiNode *D_8AF34FC4;

extern UiNode *D_8AF35194;

extern UiNode *D_8AF35184;

extern F43_49A8State *D_8AF2CAE8;

extern F43_49A8State *D_8AF300BC;

extern F43_49A8State *D_8AF300C0;

extern UiNode *D_8AF32E14;

extern UiNode *D_8AF2BF50;

extern UiNode *D_8AF2BF54; // the 'oya1' node


extern UiNode *D_8AF351A0;

extern UiNode *D_8AF2CB48;

extern UiNode *D_8AF2CB50;

extern UiNode *D_8AF31190;

extern UiNode *D_8AF2E8A4;

extern UiNode *D_8AF2D3C4;

extern UiNode *D_8AF2D3C8;

extern UiNode *D_8AF35020;

extern UiNode *D_8AF35028;

extern UiNode *D_8AF3518C;

extern UiNode *D_8AF35190;

extern UiNode *D_8AF3519C;

extern UiNode *D_8AF31180;

extern UiNode *D_8AF32E10;

extern UiNode *D_8AF3375C;

extern UiNode *D_8AF2BF68;

extern UiNode *D_8AF2E8C4;

extern UiNode *D_8AF342E8;

extern UiNode *D_8AF337E4;

extern UiNode *D_8AF32E0C;

extern UiNode *D_8AF33754;

extern UiNode *D_8AF33758;

extern UiNode *D_8AF32E08;

extern UiNode *D_8AF2E88C;

extern UiNode *D_8AF2E890;

extern UiNode *D_8AF2E8CC;

extern UiNode *D_8AF2E8A8;

extern UiNode *D_8AF2E8AC;

extern UiNode *D_8AF377BC;

extern UiNode *D_8AF377C4;

extern UiNode *D_8AF377CC;

extern UiNode *D_8AF37790;

extern F43_49A8State *D_8AF37708;

extern F43_49A8State *D_8AF3770C;

extern F43_49A8State *D_8AF37710;

extern F43_49A8State *D_8AF37714;

extern UiNode *D_8AF34FE0;

extern UiNode *D_8AF34FD0;

extern UiNode *D_8AF34FE4;

extern UiNode *D_8AF34FD4;

extern UiNode *D_8AF34FE8;

extern UiNode *D_8AF34FD8;

extern UiNode *D_8AF34FEC;

extern UiNode *D_8AF34FDC;

extern UiNode *D_8AF34FF0;

extern UiNode *D_8AF340B4;

extern UiNode *D_8AF340B8;

extern UiNode *D_8AF342EC;

extern UiNode *D_8AF342E4;

extern UiNode *D_8AF3517C;

extern UiNode *D_8AF37274;

extern UiNode *D_8AF2CB58;

extern F43_49A8State *D_8AF2CAD8;

extern F43_49A8State *D_8AF2CADC;

extern F43_49A8State *D_8AF2CAE0;

extern UiNode *D_8AF300C8;

extern UiNode *D_8AF300CC;

extern UiNode *D_8AF300D0;

extern UiNode *D_8AF30114;

extern F43_49A8State *D_8AF300A8;

extern F43_49A8State *D_8AF300AC;

extern F43_49A8State *D_8AF300B0;

extern F43_49A8State *D_8AF300B4;

extern UiNode *D_8AF31178;

extern UiNode *D_8AF3117C;

extern UiNode *D_8AF31194;

extern UiNode *D_8AF3A154;

extern NodeA1FC *D_8AF2BDD8; // PORT: the context block 66DF0.c passes to func_8AF02208
extern u32 D_8AF2BDC4;
extern s16 D_8AF2D302; // the selected species (Library, tests); PORT: N64 code reads its low byte as byte 1 or as D_8AF2D303
extern s16 *D_8AF2BA90[14]; // tables of archive D_47B920 (BinArchive_GetFile), swapped to host order at load; the decomp's D_8AF2BA94..D_8AF2BAC4 are its elements
// PORT: Academy globals with host types (were declared in variables.h with N64-width types)
extern UiNode *D_8AF2E8C0, *D_8AF2E8C8; // the frame and the Pokémon picture of the library page
extern UiNode *D_8AF2BF48;
extern UiNode *D_8AF2BF4C;
extern UiNode *D_8AF2BF58;
extern UiNode *D_8AF2BF5C;
extern UiNode *D_8AF2BF60;
extern UiNode *D_8AF2BF64;
extern DualTexture43State D_8AF2BF88[1];
extern F43Widget D_8AF2BFC0[1];
extern F43Widget D_8AF2BFF0[1];
extern F43Widget D_8AF2C028[1];
extern F43Widget D_8AF2C058[1];
extern F43_49A8State D_8AF2C098;
extern F43_49A8State D_8AF2C110;
extern F43_49A8State D_8AF2C188;
extern F43_49A8State D_8AF2C200;
extern F43_49A8State D_8AF2C278[1];
extern DualTexture43State D_8AF2C330[1];
extern DualTexture43State D_8AF2C35C[1];
extern DualTexture43State D_8AF2C388[1];
extern DualTexture43State D_8AF2C3B4[1];
extern DualTexture43State D_8AF2C3E0[1];
extern DualTexture43State D_8AF2C40C[1];
extern F43Widget D_8AF2C5A0[1];
extern F43Widget D_8AF2C5D0[1];
extern F43Widget D_8AF2C600[1];
extern UiNode *D_8AF2C638;
extern UiNode *D_8AF2C63C;
extern UiNode *D_8AF2C640;
extern UiNode *D_8AF2C644;
extern UiNode *D_8AF2C648;
extern UiNode *D_8AF2C64C;
extern UiNode *D_8AF2C650;
extern Growth43State D_8AF2C670[1];
extern F43_49A8State D_8AF2C690;
extern F43_49A8State D_8AF2C708;
extern F43_49A8State D_8AF2C780;
extern F43_49A8State D_8AF2C7F8;
extern F43_49A8State D_8AF2C870;
extern F43_49A8State D_8AF2C8E8;
extern UiNode *D_8AF2C964;
extern UiNode *D_8AF2C968;
extern UiNode *D_8AF2C96C;
extern UiNode *D_8AF2C970;
extern UiNode *D_8AF2C974;
extern UiNode *D_8AF2C978;
extern UiNode *D_8AF2C97C;
extern UiNode *D_8AF2C980;
extern UiNode *D_8AF2C984;
extern UiNode *D_8AF2C988;
extern UiNode *D_8AF2C98C;
extern UiNode *D_8AF2C990;
extern UiNode *D_8AF2C994;
extern DualTexture43State D_8AF2C998;
extern UiNode *D_8AF2C9C4;
extern UiNode *D_8AF2C9C8;
extern Growth43State D_8AF2C9D0;
extern DualTexture43State D_8AF2CAF0[1];
extern UiNode *D_8AF2CB20;
extern UiNode *D_8AF2CB24;
extern UiNode *D_8AF2CB28;
extern UiNode *D_8AF2CB2C;
extern UiNode *D_8AF2CB30;
extern UiNode *D_8AF2CB34;
extern UiNode *D_8AF2CB38;
extern UiNode *D_8AF2CB3C;
extern UiNode *D_8AF2CB40;
extern UiNode *D_8AF2CB44;
extern UiNode *D_8AF2CB4C;
extern UiNode *D_8AF2CB54;
extern DualTexture43State D_8AF2CC08;
extern F43_49A8State D_8AF2D168[1];
extern F43_49A8State D_8AF2D1E0[1];
extern UiNode *D_8AF2D268;
extern F43_49A8State D_8AF2D270;
extern UiNode *D_8AF2D380;
extern UiNode *D_8AF2D384;
extern UiNode *D_8AF2D388;
extern UiNode *D_8AF2D38C;
extern UiNode *D_8AF2D390[7]; // 'ca_1'..'ca_7'; the decomp's D_8AF2D394, D_8AF2D3A0 and D_8AF2D3A8 are its elements
extern UiNode *D_8AF2D3AC;
extern UiNode *D_8AF2D3B0;
extern UiNode *D_8AF2D3B4;
extern UiNode *D_8AF2D3B8;
extern UiNode *D_8AF2D3BC;
extern UiNode *D_8AF2D3C0;
extern UiNode *D_8AF2D3CC;
extern UiNode *D_8AF2D3D0;
extern UiNode *D_8AF2D440[15]; // the 15 type-matchup nodes (ids D_8AF26950)
extern UiNode *D_8AF2D47C;
extern UiNode *D_8AF2D480;
extern UiNode *D_8AF2D484;
extern UiNode *D_8AF2D488;
extern F43_49A8State D_8AF2D490;
extern DualTexture43State D_8AF2D598;
extern UiNode *D_8AF2E8D0;
extern UiNode *D_8AF2E8D4;
extern UiNode *D_8AF2E8D8;
extern UiNode *D_8AF2E8DC;
extern UiNode *D_8AF2E8E0;
extern UiNode *D_8AF2F98C;
extern DualTexture43State D_8AF2F9A0[1];
extern UiNode *D_8AF2FA8C;
extern UiNode *D_8AF2FA90;
extern F43Widget D_8AF2FA98[1];
extern F43Widget D_8AF2FAC8[1];
extern F43Widget D_8AF2FAF8[1];
extern F43Widget D_8AF2FB28[1];
extern F43Widget D_8AF2FB58[1];
extern F43Widget D_8AF2FB88[1];
extern F43Widget D_8AF2FBB8[1];
extern F43Widget D_8AF2FBE8[1];
extern UiNode *D_8AF300D4;
extern UiNode *D_8AF300D8;
extern UiNode *D_8AF300DC;
extern UiNode *D_8AF300E0;
extern DualTexture43State D_8AF300E8[1];
extern UiNode *D_8AF3011C;
extern UiNode *D_8AF30120;
extern UiNode *D_8AF30124;
extern UiNode *D_8AF30128;
extern UiNode *D_8AF3012C;
extern UiNode *D_8AF30130;
extern UiNode *D_8AF30138;
extern UiNode *D_8AF30140;
extern UiNode *D_8AF30148;
extern UiNode *D_8AF30150;
extern DualTexture43State D_8AF31028[1];
extern DualTexture43State D_8AF31058[1];
extern F43_49A8State D_8AF31088[1];
extern F43_49A8State D_8AF31100[1];
extern UiNode *D_8AF31D7C;
extern F43_49A8State D_8AF31D80[1];
extern F43_49A8State D_8AF33628[1];
extern F43_49A8State D_8AF336A0[1];
extern DualTexture43State D_8AF33728[1];
extern UiNode *D_8AF337E0;
extern DualTexture43State D_8AF33C88[1];
extern F43_49A8State D_8AF33CB8[1];
extern F43_49A8State D_8AF33D30[1];
extern F43_49A8State D_8AF340C0;
extern F43_49A8State D_8AF34138;
extern DualTexture43State D_8AF341C0[1];
extern UiNode *D_8AF341EC;
extern F43_49A8State D_8AF341F0;
extern F43_49A8State D_8AF34268;
extern UiNode *D_8AF342E0;
extern DualTexture43State D_8AF34D38;
extern F43_49A8State *D_8AF34F58;
extern F43_49A8State *D_8AF34F5C;
extern F43_49A8State *D_8AF34F60;
extern F43_49A8State *D_8AF34F64;
extern F43_49A8State *D_8AF34F68;
extern F43_49A8State *D_8AF34F6C;
extern F43_49A8State *D_8AF34F70;
extern F43_49A8State *D_8AF34F74;
extern F43_49A8State *D_8AF34F78;
extern F43_49A8State *D_8AF34F7C;
extern DualTexture43State D_8AF34F80;
extern UiNode *D_8AF34FB0;
extern UiNode *D_8AF34FB4;
extern UiNode *D_8AF34FB8;
extern UiNode *D_8AF34FBC;
extern UiNode *D_8AF35024;
extern UiNode *D_8AF3502C;
extern F43_49A8State D_8AF35058;
extern F43_49A8State D_8AF350D0;
extern DualTexture43State D_8AF35148;
extern UiNode *D_8AF35180;
extern UiNode *D_8AF37038[15];
extern F43_49A8State D_8AF37100[1];
extern F43_49A8State D_8AF37178[1];
extern F43_49A8State *D_8AF371F0;
extern UiNode *D_8AF371F4;
extern UiNode *D_8AF371F8;
extern UiNode *D_8AF371FC;
extern UiNode *D_8AF37200;
extern UiNode *D_8AF37204;
extern UiNode *D_8AF37208;
extern DualTexture43State D_8AF37210[1];
extern UiNode *D_8AF3723C;
extern UiNode *D_8AF37240;
extern UiNode *D_8AF37248;
extern UiNode *D_8AF37250;
extern UiNode *D_8AF37254;
extern UiNode *D_8AF37258;
extern UiNode *D_8AF3725C;
extern UiNode *D_8AF37260;
extern UiNode *D_8AF37264;
extern UiNode *D_8AF37268;
extern UiNode *D_8AF3726C;
extern UiNode *D_8AF37270;
extern F43_49A8State D_8AF37278[1];
extern F43_49A8State D_8AF372F0[1];
extern F43_49A8State D_8AF37368;
extern F43Widget D_8AF37410;
extern F43Widget D_8AF37440;
extern F43Widget D_8AF37470;
extern F43Widget D_8AF374A0;
extern F43Widget D_8AF374D0;
extern F43Widget D_8AF37500;
extern F43Widget D_8AF37530;
extern DualTexture43State D_8AF37568;
extern DualTexture43State D_8AF37728[1];
extern UiNode *D_8AF37758;
extern UiNode *D_8AF3775C;
extern UiNode *D_8AF37760;
extern UiNode *D_8AF37764;
extern UiNode *D_8AF37768;
extern UiNode *D_8AF3776C;
extern UiNode *D_8AF37770;
extern UiNode *D_8AF37774;
extern UiNode *D_8AF37778;
extern UiNode *D_8AF3777C;
extern UiNode *D_8AF37780;
extern UiNode *D_8AF37784;
extern UiNode *D_8AF37788;
extern UiNode *D_8AF3778C;
extern UiNode *D_8AF377C0;
extern UiNode *D_8AF377C8;
extern UiNode *D_8AF377D0;
extern F43_49A8State D_8AF37D98[1];
extern F43_49A8State D_8AF37E10[1];
extern UiNode *D_8AF37E88;
extern F43_49A8State D_8AF37E90[1];
extern DualTexture43State D_8AF37F08[1];
extern DualTexture43State D_8AF37FD8[1];
extern F43_49A8State D_8AF38738;
extern F43_49A8State D_8AF387B0;
extern F43_49A8State D_8AF38DF0[1];
extern F43_49A8State D_8AF38E68[1];
extern DualTexture43State D_8AF38EE0[1];
extern UiNode *D_8AF39110;
extern F43_49A8State D_8AF39118[1];
extern DualTexture43State D_8AF39438[1];
extern UiNode *D_8AF39464;
extern UiNode *D_8AF39468;
extern UiNode *D_8AF3946C;
extern UiNode *D_8AF39470;
extern UiNode *D_8AF39474;
extern UiNode *D_8AF39478;
extern UiNode *D_8AF3947C;
extern UiNode *D_8AF39480;
extern UiNode *D_8AF39484;
extern UiNode *D_8AF39488;
extern UiNode *D_8AF3948C;
extern UiNode *D_8AF39490;
extern UiNode *D_8AF39494;
extern UiNode *D_8AF39940;
extern DualTexture43State D_8AF39948;
extern UiNode *D_8AF3A000;
extern UiNode *D_8AF3A004;
extern UiNode *D_8AF3A08C;
extern UiNode *D_8AF3A090;
extern UiNode *D_8AF3A094;
extern UiNode *D_8AF3A098;
extern UiNode *D_8AF3A09C;
extern UiNode *D_8AF3A0A0;
extern UiNode *D_8AF3A0A4;
extern UiNode *D_8AF3A0A8;
extern UiNode *D_8AF3A0AC;
extern UiNode *D_8AF3A0B0;
extern UiNode *D_8AF3A0B4;
extern UiNode *D_8AF3A0B8;
extern UiNode *D_8AF3A0BC;
extern UiNode *D_8AF3A0C0;
extern DualTexture43State D_8AF3A0C8[1];
extern DualTexture43State D_8AF3A0F8[1];
extern UiNode *D_8AF3A128;
extern UiNode *D_8AF3A12C;
extern UiNode *D_8AF3A130;
extern UiNode *D_8AF3A134;
extern UiNode *D_8AF3A138;
extern UiNode *D_8AF3A13C;
extern UiNode *D_8AF3A150;
extern UiNode *D_8AF3A160;
extern UiNode *D_8AF3A164;
extern UiNode *D_8AF3A168;
extern F43_49A8State D_8AF3A1A8[1];
extern F43_49A8State D_8AF3A220[1];
extern F43_49A8State D_8AF3A298[1];
extern F43_49A8State D_8AF3A310[1];
extern UiNode *D_8AF3A3C0;
extern UiNode *D_8AF3A3DC;
extern UiNode *D_8AF3A3E0;
extern UiNode *D_8AF3A3E4;
extern UiNode *D_8AF3A3E8;
extern UiNode *D_8AF3A3EC;
extern UiNode *D_8AF3A3F0;
extern UiNode *D_8AF3A3F4;
extern UiNode *D_8AF3A3F8;
extern UiNode *D_8AF3A3FC;
extern UiNode *D_8AF3A400;
extern UiNode *D_8AF3A404;
extern UiNode *D_8AF3A5F4;
extern UiNode *D_8AF3A5F8;
extern UiNode *D_8AF3A5FC;
extern F43_49A8State D_8AF3A668;

/* PORT: declared locally before; host types */
extern UiNode *D_8AF2FA08[6];
extern UiNode *D_8AF2FA20[6];
extern UiNode *D_8AF2FA38[6];
extern UiNode *D_8AF2FA50[7];
extern UiNode *D_8AF2FA88;
extern UiNode *D_8AF351A4;
extern F43_49A8State D_8AF39498;
extern F43_49A8State D_8AF39510;
extern F43_49A8State D_8AF39840;
extern F43_49A8State D_8AF398B8;
extern UiNode *D_8AF3A3D8[12];
extern UiNode *D_8AF3A464;
extern UiNode *D_8AF3A468;
extern UiNode *D_8AF3A46C;
extern UiNode *D_8AF3A600;
extern UiNode *D_8AF3A604;
extern UiNode *D_8AF3A608;
extern UiNode *D_8AF3A60C;
extern UiNode *D_8AF3A610;
extern UiNode *D_8AF3A614;
extern UiNode *D_8AF3A618;
extern UiNode *D_8AF3A61C;
extern UiNode *D_8AF3A620;
extern UiNode *D_8AF3A624;
extern UiNode *D_8AF3A628;
extern UiNode *D_8AF3A62C;
extern UiNode *D_8AF3A630;
extern UiNode *D_8AF3A634;
extern UiNode *D_8AF3A638;
extern UiNode *D_8AF3A6E0;

extern F43TextEntry D_8AF265A8[]; // PORT: was a raw byte array; used as F43TextEntry
extern F43TextEntry D_8AF266E8[18]; // PORT: 18 entries; splat split the last one off as D_8AF26908 (its state)
extern F43_49A8State D_8AF2C9E8[]; // PORT: was a raw byte array; used as F43_49A8State
extern F43_49A8State D_8AF2CA60[]; // PORT: was a raw byte array; used as F43_49A8State
extern F43TextEntry D_8AF26A58[]; // PORT: was a raw byte array; used as F43TextEntry
extern F43TextEntry D_8AF26B98[]; // PORT: was a raw byte array; used as F43TextEntry
extern F43TextEntry D_8AF26DD8[]; // PORT: was a raw byte array; used as F43TextEntry
extern F43_49A8State D_8AF2FF40[]; // PORT: was a raw byte array; used as F43_49A8State
extern F43_49A8State D_8AF2FFB8[]; // PORT: was a raw byte array; used as F43_49A8State
extern F43_49A8State D_8AF30030[]; // PORT: was a raw byte array; used as F43_49A8State
extern MenuScrollState D_8AF33718[]; // PORT: was a raw byte array; used as MenuScrollState
extern F43TextEntry D_8AF274A0[]; // PORT: was a raw byte array; used as F43TextEntry
extern F43TextEntry D_8AF275E0[]; // PORT: was a raw byte array; used as F43TextEntry
extern F43TextEntry D_8AF277E0[]; // PORT: was a raw byte array; used as F43TextEntry
extern F43_49A8State D_8AF375A0[]; // PORT: was a raw byte array; used as F43_49A8State
extern F43_49A8State D_8AF37618[]; // PORT: was a raw byte array; used as F43_49A8State
extern F43_49A8State D_8AF37690[]; // PORT: was a raw byte array; used as F43_49A8State
extern MenuScrollState D_8AF2E9F8[], D_8AF2EA08[], D_8AF2EA18[]; // PORT: were raw byte arrays
extern F43_49A8State D_8AF2EA28[], D_8AF2EAA0[], D_8AF2EB18[], D_8AF2EB90[], D_8AF2EC08[], D_8AF2EC80[];
extern DualTexture43State D_8AF3A408[], D_8AF3A438[];
extern Growth43State D_8AF3A6E8[];
extern PokeIconList44300 *D_8AF26A44; // PORT: holds a pointer
extern F43TextEntry D_8AF30158[]; // 9 banks of 13 lines
// PORT: image animation key lists (they hold a pointer) and their cursors, typed so the lifter lays them out for the host.
extern unk_func_800505AC D_8AF26498, D_8AF2653C;
extern unk_func_80050528 D_8AF2C4E8, D_8AF2C550;
extern Gfx D_8AF26418[]; // PORT: the display list that ends textured text (was u8[], lifted as raw N64 bytes)
// PORT: -1-terminated s16 lists of lesson ids (func_8AF04D68), and the key frames of the D_8AF26498 / D_8AF2653C
// animations. Declared u8[] they were lifted as one raw byte block (s16 read in N64 byte order).
extern s16 D_8AF264A0[26], D_8AF264D4[18], D_8AF264F8[18];
extern unk_func_800505AC_entry D_8AF26478[8], D_8AF2651C[8];
// PORT: the screens' font queues (Font_ClearItemGroups groups, 0x10 bytes each on the N64, 0x20 on the host). Declared
// u8 they were sized for the N64 and the host records ran into the next globals.
extern struct FontItemGroup D_8AF2FF18[2], D_8AF31E10[3], D_8AF37080[7], D_8AF35030[2], D_8AF3A050[3], D_8AF3A3A0[2];
#endif // _FRAGMENT44_H_
