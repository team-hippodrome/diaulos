#ifndef FRAGMENT30_GLOBALS_H
#define FRAGMENT30_GLOBALS_H

#include "global.h"

/*
 * Shared globals of the Pokemon Lab fragment group: fragment 30 (loaded at 0x88000000 while
 * fragments 29-42 run), plus cross-fragment globals owned by fragments 38 (0x8890xxxx) and
 * 39 (0x88A0xxxx).
 */

/* A blink/fade envelope (func_88000288 sets it up, Envelope_Advance steps it). */
typedef struct { s16 tick, value, start, end; u8 delay, rise, hold, fall; } Fragment29Envelope;

extern s32 D_880068B4;
extern s32 D_880068B8;

/* GB Tower port byte of fragment 30's small 5-byte block (port at +0, trainer id word at +2,
 * a byte at +4; the name array D_8800686D follows at +5): fragment30_16D4F0.c writes D_88006868,
 * an s16 at +2 and byte +4, and fragment42_code.c writes the same three fields. */
extern s8 D_88006868;

/* Text handle passed to Font_DrawString, pointer, and handles passed to Texture_LoadMultiBlock and friends. */
extern u8 *D_8800687C;
extern void *D_8800EF54; // alias of D_8800EF50.data (offset +0x04 of F29Callbacks)
extern u8 *D_8800ECC0;
extern u8 *D_8800ECC4;
extern u8 *D_8800ECC8;

/* Player-name string that follows D_88006868's 5-byte block; every use passes it to string
 * routines as a char pointer (HAL_Strcmp/HAL_Strcpy/Font_DrawString/func_8004C54C/GbSave_GetPlayerName). */
extern s8 D_8800686D[];

/* Fragment-30 byte read as a scalar by fragments 29-40 (passed to func_88000808/func_88000578/
 * fragment29_main and used in switches). */
extern u8 D_8800686C;

/* Fragment 29's callback table; fragment 31 reads the same object through its fields. */
typedef struct {
    s32 mode;
    void *data;
    s16 count, limit;
    void (*update)(void), (*tick)(void), (*done)(void);
} F29Callbacks;
extern F29Callbacks D_8800EF50;

/* Fragment 30's text-mask byte buffer: passed (or &D_88006020) to func_88002720/func_88002AA8
 * and friends; some files read its first bytes as small structs. */
typedef struct {
    s32 enabled;
    u8 *flags;
} F29TextMask;
// PORT: typed (was u8[]) so the lifter lifts it in host layout; a one-element array keeps the decomp's uses
extern F29TextMask D_88006020[1];

/* A selectable text menu: an F29TextLayout (the window's kind-0 content) followed by the cursor state.
 * func_88002AA8 fills it. 0x34 bytes on the N64; PORT: host layout (the strings pointer is 8 bytes), so a block
 * that embeds one must give it a host-typed field. */
typedef F29TextMask LabPCTextMask;
typedef struct LabPCTextList {
    /* 0x00 */ s16 x, y;
    /* 0x04 */ s32 align;
    /* 0x08 */ u8 **strings;
    /*      */ u16 count, width;
    /*      */ s32 font;
    /*      */ s16 spacing_x, spacing_y, left, right, top, bottom;
    /*      */ s32 constrain;
    /*      */ s32 active;
    /*      */ s16 selected;
    /*      */ LabPCTextMask mask;
} LabPCTextList;
LabPCTextList *func_88002AA8(void *node, s32 align, u8 **strings, u16 count, s32 font, s16 spacingX, s16 spacingY,
                             s16 left, s16 right, s16 top, s16 bottom, s32 constrain, s16 selection, void *mask);

/* Kind-2 window content: a one-line heading over a text menu, with a rule between them (func_88003858 sizes the
 * window, func_8821D930 draws it). N64: heading pointer at 0x08, font 0x0C, rule 0x14-0x18, menu at 0x1C (0x50 in
 * all). PORT: host layout. */
typedef struct LabHeadedText {
    /* 0x00 */ s16 x, y;
    /* 0x04 */ s32 align;
    /* 0x08 */ u8 *heading[1];
    /*      */ s32 font;
    /*      */ s16 spacingX, spacingY;
    /*      */ s16 ruleX, ruleY, ruleWidth;
    /*      */ LabPCTextList text;
} LabHeadedText;

/* Kind-1 window content: two string columns side by side (func_880036CC sizes the window to them).
 * N64: column 0x10 bytes (strings, count, selection, mask), pair 0x30 bytes. PORT: host layout. */
typedef struct LabListColumn {
    u8 **strings;
    u16 count;
    s16 selection;
    F29TextMask mask;
} LabListColumn;
typedef struct LabListPair {
    s32 unk_00;               // nonzero widens the window for a check column
    LabListColumn lists[2];
    s32 font;
    s16 spacingX, spacingY;
    u16 width, totalWidth;
} LabListPair;

/* A Lab UI window (0x44 bytes on the N64): the framed boxes of the Lab, Lab PC, trade machine and Pokédex menus.
 * func_88003A00 animates it open (state 1) and closed (state 3), and func_880040D4/func_88004180 call its update and
 * draw callbacks while it is open.
 * PORT: the scalar fields keep their N64 offsets, since many callers still reach them by byte offset; the four
 * callbacks, which the N64 keeps in 4-byte words at 0x34..0x40, are host pointers at the end (pack(4) keeps the first
 * at 0x34), so callers must name them. sizeof is 0x54 on the host, not 0x44. */
typedef void (*LabWindowCallback)(void);
#pragma pack(push, 4)
typedef struct LabWindow {
    /* 0x00 */ s16 x, y;               // current rect, grows toward the target while opening
    /* 0x04 */ u16 width, height;
    /* 0x08 */ s16 targetX, targetY;   // F29Rect starts here (8 bytes before it)
    /* 0x0C */ u16 targetWidth, targetHeight;
    /* 0x10 */ s32 anchor;             // func_88003480 mode
    /* 0x14 */ s32 style;              // 3 = zooms open; 1/2 framed boxes
    /* 0x18 */ u8 red, green, blue;
    /* 0x1C */ s32 state;              // 0 closed, 1 opening, 2 open, 3 closing
    /* 0x20 */ s8 timer;
    /* 0x24 */ s32 contentKind;        // 0 F29TextLayout, 1 two string lists, 2 heading + text
    /* 0x28 */ s32 updateEnabled;
    /* 0x2C */ s32 drawEnabled;
    /* 0x30 */ s32 frameVisible;
    /* 0x34 */ LabWindowCallback update;
    /*      */ LabWindowCallback draw;
    /*      */ LabWindowCallback onOpened;
    /*      */ LabWindowCallback onClosed;
} LabWindow;

/* fragment 30's six window slots (0x4C bytes each on the N64), handed out by func_88004804. */
typedef struct LabWindowNode {
    /* 0x00 */ u8 id;
    /* 0x01 */ u8 group;               // which of the four draw passes of func_88004180 draws it
    /* 0x02 */ u8 pad_02[2];
    /* 0x04 */ LabWindow window;
    /*      */ void *content;          // N64 0x48: the F29TextLayout (or list data) the window sizes itself to
} LabWindowNode;
#pragma pack(pop)
// PORT: C-owned (fragment29_port_globals.c): the lifter sized it as one 0x50-byte entry, so slots 1..5 overran
// into the next symbols. The decomp's D_8800ED9C/EDE8/EE34/EE80/EECC are &D_8800ED50[1..5].
extern LabWindowNode D_8800ED50[6];

/* The Lab's Pokémon storage model, built by func_88A00248 (fragment 39) from the Transfer Pak saves: a group per
 * source (the two Game Boy save kinds and the Stadium boxes), each with boxes of Pokémon records.
 * PORT: the scalar fields keep their N64 offsets, since much of the Lab PC reads them by byte offset; the pointers the
 * N64 keeps in 4-byte words (a record's box at 0, a box's group at 0 and entries at 0x10, a group's boxes at 0xC) are
 * host pointers at the end, and callers must name them. Strides are sizeof, not 0x60/0x18/0x14. */
struct Box;
struct BoxGroup;
typedef struct BoxEntry58 {
    /* 0x00 */ u8 unk_00[4];             // N64: the box pointer (see box)
    /* 0x04 */ s8 index;                 // position in its box
    /* 0x05 */ u8 unk_05[3];
    /* 0x08 */ u8 data[0x58];            // the Pokémon (Deck_ReadEntries)
    /* 0x60 */ struct Box *box;
} BoxEntry58;

typedef struct Box {
    /* 0x00 */ u8 unk_00[4];             // N64: the group pointer (see group)
    /* 0x04 */ u8 index;
    /* 0x08 */ s32 isParty;              // set for the first group's boxes
    /* 0x0C */ s32 changed;              // written back by func_88A0057C
    /* 0x10 */ u8 unk_10[4];             // N64: the entries pointer (see entries)
    /* 0x14 */ u8 capacity;
    /* 0x15 */ u8 count;
    /* 0x16 */ u8 unk_16;
    /* 0x18 */ struct BoxGroup *group;
    /*      */ BoxEntry58 **entries;
} Box;

typedef struct BoxGroup {
    /* 0x00 */ s32 type;                 // save record kind (D_88A01B70)
    /* 0x04 */ s32 port;
    /* 0x08 */ u8 index;
    /* 0x0C */ u8 unk_0C[4];             // N64: the boxes pointer (see boxes)
    /* 0x10 */ u8 count;
    /* 0x11 */ u8 count2;
    /* 0x12 */ u8 capacity;
    /* 0x14 */ Box **boxes;
} BoxGroup;
// PORT: payload is the window's content pointer and p0..p3 its callbacks (update, draw, onOpened, onClosed)
void func_880046EC(void *payload, s32 mode, s16 x, s16 y, s32 a, s32 b, u8 r, u8 g, u8 blue, LabWindowCallback p0,
                   LabWindowCallback p1, LabWindowCallback p2, LabWindowCallback p3, u8 delay, u8 kind, void *storage);
u8 func_88004804(void *payload, s32 mode, s16 x, s16 y, s32 a, s32 b, u8 r, u8 g, u8 blue, LabWindowCallback p0,
                 LabWindowCallback p1, LabWindowCallback p2, LabWindowCallback p3, u8 delay, u8 kind);
void func_880048D4(void *payload, s32 mode, s16 x, s16 y, s32 a, s32 b, u8 r, u8 g, u8 blue, LabWindowCallback p0,
                   LabWindowCallback p1, LabWindowCallback p2, LabWindowCallback p3, u8 delay, u8 kind, s32 slot);
void func_88003A00(u8 *window);
void func_88003FBC(void *window);

/* Bytes fragment 30 copies the GB Tower port D_88006868 into (D_8800EF41) and its neighbor. */
extern s8 D_8800EF41;
extern s8 D_8800EF40;
/* Text-block x/y origin set to (320, 240) / (380, 287) in fragments 29/31. */
extern s16 D_8800EF42;
extern s16 D_8800EF44;

/* Window-handle pointers fragment 30 stores (assigned from ResourceManager_GetTexture, passed to
 * Texture_LoadBlock/Texture_LoadMultiBlock in fragments 31/32). */
extern u8 *D_8800ECFC;
extern u8 *D_8800ED04;

/* RGB color fragment 30 stores for the current row (red/green/blue). */
typedef struct Color88217F70 {
    u8 red;
    u8 green;
    u8 blue;
} Color88217F70;
extern Color88217F70 D_88005FA0;

typedef struct {
    s32 enabled;
    u8 *flags;
} unk_func_881035C0;

typedef struct {
    /* 0x00 */ u8 unk_00[4];
    /* 0x04 */ u16 count;
    /* 0x06 */ s16 cursor;
    /* 0x08 */ u8 unk_08[8];
} unk_D_88104EA0_list; // size = 0x10

// PORT: the box model of fragment 39 (func_88A00248): its groups, boxes and records; C-owned
// (fragment39_port_globals.c) since the N64 keeps the three pointers in adjacent 4-byte words.
extern BoxGroup *D_88A01C30;
extern Box *D_88A01C34;
extern BoxEntry58 *D_88A01C38;
/* Fragment 39's item storage (func_88A00D0C). The cartridge-side copy D_88A01C60 (N64 0xB0 bytes) holds the
 * raw bag image Deck_ReadEntries fills, then three (count, list) pairs; the Lab copy D_88A01C64 (N64 0x114)
 * holds the bag as [item, quantity] pairs plus the three lists and per-list dirty flags.
 * PORT: scalars keep their N64 offsets (callers index both as bytes), list pointers moved to the end. */
typedef struct ItemDeckSource {
    /* 0x00 */ u8 bag[0x98];
    /* 0x98 */ u8 count1; u8 pad_99[3];
    /* 0x9C */ u8 n64_list1[4];
    /* 0xA0 */ u8 count2; u8 pad_A1[3];
    /* 0xA4 */ u8 n64_list2[4];
    /* 0xA8 */ u8 count3; u8 pad_A9[3];
    /* 0xAC */ u8 n64_list3[4];
    u8 *lists[3];
} ItemDeckSource;
typedef struct ItemStorage {
    /* 0x000 */ u8 total;
    /* 0x001 */ u8 counts[4];
    /* 0x005 */ u8 starts[4];
    /* 0x009 */ u8 bag[0xE6];          // [item, quantity] pairs
    /* 0x0EF */ u8 count1;
    /* 0x0F0 */ u8 n64_list1[4];
    /* 0x0F4 */ u8 count2; u8 pad_F5[3];
    /* 0x0F8 */ u8 n64_list2[4];
    /* 0x0FC */ u8 count3; u8 pad_FD[3];
    /* 0x100 */ u8 n64_list3[4];
    /* 0x104 */ s32 dirty[4];
    u8 *lists[3];
} ItemStorage;
#define ITEM_SOURCE ((ItemDeckSource *)D_88A01C60)
#define ITEM_STORAGE ((ItemStorage *)D_88A01C64)
extern u8 *D_88A01C60; // C-owned (fragment39_port_globals.c)
extern u8 *D_88A01C64;
extern u8 D_889041B8;

void D_88000E4C(void);
extern s8 D_889041A0;
extern u8 *D_8800ECF4;
/* Window handle read as s16 words at +0/+2 in fragment31_189760.c. */
extern u8 *D_8800ECF8;
/* Window buffer passed to Font_ClearItemGroups/Font_SetItemGroups in fragments 30/31/34. */
extern u8 D_8800ED08[];
extern s16 *D_8800ED00;
/* A scrolling selection driven by the D-pad / stick (func_880024FC sets it up, func_88002640 runs it each frame): while
 * a direction is held, phase advances by velocity and the selection steps once per period, wrapping in [0, count).
 * N64: 0x20 bytes with the selection pointer at 0. PORT: host layout (the N64 offsets wrote over the pointer's high
 * half). */
typedef struct Fragment29Node {
    /* 0x00 */ s8 *selection;
    /* 0x04 */ s16 mode;      // the held direction button (0x10, 0x20, 0x100, 0x200) or 0
    /* 0x08 */ s32 status;    // set when the direction changes mid-step: stop at the next step
    /* 0x0C */ u8 count;
    /* 0x0E */ u16 period;
    /* 0x10 */ u16 x;         // velocity with the fast buttons (0x110 / 0x220) held
    /* 0x12 */ u16 alt;       // velocity otherwise; 0 also turns off key repeat
    /* 0x14 */ s16 out;       // current velocity
    /* 0x16 */ s16 phase;
    /* 0x18 */ s16 enabled;   // direction buttons this node reacts to
    /* 0x1A */ s8 repeat;
    /* 0x1C */ s32 sound;
} Fragment29Node;

#endif // FRAGMENT30_GLOBALS_H
