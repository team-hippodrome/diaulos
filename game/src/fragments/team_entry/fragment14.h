#ifndef _FRAGMENT14_H_
#define _FRAGMENT14_H_

#include "global.h"
#include "6AA80.h"
#include "43700.h"
#include "63CF0.h"
#include "fragments/menu_widget_library/fragment11.h"
#include "mod_rentals.h" // PORT: a custom cup's Pokémon among the rentals

// PORT: fragment14's screen state is one 0x1A170-byte block on the N64 (D_81317800), carved into sub-objects at fixed
// offsets that the code reached as base + offset. Those sub-objects hold pointers, so on the host they are the typed
// members of Fragment14State below. N64 offsets are given in the comments.

struct Fragment14State;
struct Fragment14Grid;

typedef struct unk_func_8130D45C {
    s16 unk_00;
    s16 unk_02;
    s16 unk_04;
    s16 unk_06;
} unk_func_8130D45C;

typedef struct unk_D_8130EB04 {
    /* 0x00 */ s32 unk_00[8];
} unk_D_8130EB04; // size = 0x20

// The Pokemon detail view (fragment14_104FC0.c): 0x74 bytes on the N64, at the start of the state.
typedef struct Fragment14Detail {
    /* 0x00 */ s32 dirty;
    /* 0x04 */ s32 sfx;
    /* 0x08 */ s16 x;
    /* 0x0A */ s16 y;
    /* 0x0C */ u16 unk_0C;
    /* 0x0E */ u16 unk_0E;
    /* 0x10 */ u16 unk_10;
    /* 0x12 */ u16 unk_12;
    /* 0x14 */ unk_func_8130D45C from;
    /* 0x1C */ unk_func_8130D45C to;
    /* 0x24 */ s32 id;             // the shown entry's id word (PARTY_PANEL_ENTRY_ID)
    /* 0x28 */ f32 cursorPhase;
    /* 0x2C */ f32 progress;
    /* 0x30 */ f32 moveProgress;
    /* 0x34 */ u8 state;
    /* 0x35 */ u8 mode;
    /* 0x36 */ s8 cursor;
    /* 0x37 */ u8 controller;
    /* 0x38 */ s8 move;
    /* 0x39 */ u8 item;
    /* 0x3C */ unk_D_8130EB04 unk_3C;
    /* 0x5C */ struct Fragment14Grid *grid; // the state's grid, or NULL
    /* 0x60 */ u8 *image;                  // ModelPreview_Render
    /* 0x64 */ void *resource;             // PokeIcon_AllocLoadContext
    /* 0x68 */ ModelPreviewState *model;
    /* 0x6C */ PartyPanelEntry *data;
    /* 0x70 */ s32 timer;
} Fragment14Detail;

// The grid picker (fragment14_FD770.c): 0x90 bytes on the N64, no pointers, so the host layout is the N64's.
typedef struct Fragment14Grid {
    /* 0x00 */ u8 raw[0x90];
} Fragment14Grid;
_Static_assert(sizeof(Fragment14Grid) == 0x90, "Fragment14Grid keeps the N64 layout");

// One rental list row (func_81307D08): five sort orders pointing into Fragment14RentalList.storage.
// PORT: 16 bits each (were bytes): with the custom cups' Pokémon (mod_rentals.h) the list can be longer than 255
typedef struct Fragment14RentalRow {
    /* 0x00 */ u16 count;
    /* 0x01 */ u8 unk_01;
    /* 0x04 */ u16 *items[5]; // the first: the species, plus MOD_RENTAL_SPECIES for a cup's
} Fragment14RentalRow; // size = 0x18 on the N64

// A page of four rental Pokemon, in a ring (func_81307570).
typedef struct Fragment14RentalPage {
    /* 0x0000 */ PartyPanelEntry entries[4];
    /* 0x33A0 */ struct Fragment14RentalPage *next;
    /* 0x33A4 */ struct Fragment14RentalPage *prev;
    /* 0x33A8 */ s16 unk_33A8;
    /* 0x33AA */ s16 unk_33AA;
    /* 0x33AC */ u8 pad[4];
} Fragment14RentalPage; // size = 0x33B0 on the N64

// The rental list (fragment14_FF070.c, func_8130A460..func_8130A778): N64 state + 0xDA8.
typedef struct Fragment14RentalList {
    /* 0x00000 */ s16 color[4];
    /* 0x00008 */ Fragment14RentalRow rows[16];
    /* 0x00188 */ Fragment14RentalPage pages[6];
    /* 0x137A8 */ Fragment14RentalPage *page;
    /* 0x137AC */ struct Fragment14State *owner;
    /* 0x137B0 */ u8 *table;            // the owner's rentalTable
    /* 0x137B4 */ s16 column;
    /* 0x137B6 */ s16 row;
    /* 0x137B8 */ f32 unk_137B8;
    /* 0x137BC */ f32 unk_137BC;
    /* 0x137C0 */ f32 x;
    /* 0x137C4 */ f32 unk_137C4;
    /* 0x137C8 */ f32 y;
    /* 0x137CC */ f32 unk_137CC;
    /* 0x137D0 */ f32 scale;
    /* 0x137D4 */ s16 timer;
    /* 0x137D6 */ s16 delay;
    /* 0x137D8 */ u16 mask;
    /* 0x137DA */ u8 unk_137DA[2];
    /* 0x137DC */ s32 unk_137DC;       // y still easing (func_81309EB0)
    /* 0x137E0 */ s32 unk_137E0;       // x still easing
    /* 0x137E4 */ s32 dirty;
    /* 0x137E8 */ s32 unk_137E8;
    /* 0x137EC */ s32 unk_137EC;
    /* 0x137F0 */ s32 unk_137F0;
    /* 0x137F4 */ u8 deck;
    /* 0x137F5 */ u8 state;
    /* 0x137F6 */ u8 unk_137F6;
    /* 0x137F7 */ u8 controller;
    /* 0x137F8 */ s8 slot;
    /* 0x137F9 */ u8 scroll;
    /* 0x137FA */ u8 nextState;
    /* 0x137FB */ u8 deckCount;
    /* 0x137FC */ u16 storage[15 * 5 * 0x1E + 5 * MOD_RENTAL_ROWS]; // the rows' sort orders (func_81307D08)
    u8 portFromLevel[6][4]; // PORT: the level each page's Pokemon has on the cartridge (level adjustment)
    s16 portScrollRows; // PORT: how many rows state 8 slides by (1, or a page: better rental navigation)
} Fragment14RentalList;

// The box view (fragment14_102A70.c): three party panels in a ring. N64 state + 0xD18, over the grid and the list.
typedef struct Fragment14BoxView {
    /* 0x0000 */ s16 color[4];
    /* 0x0008 */ PartyPanel panels[3];
    /* 0xE8E8 */ PartyPanel *current;
    /* 0xE8EC */ struct Fragment14State *owner;
    /* 0xE8F0 */ f32 unk_E8F0;
    /* 0xE8F4 */ f32 unk_E8F4;
    /* 0xE8F8 */ f32 unk_E8F8;
    /* 0xE8FC */ f32 unk_E8FC;
    /* 0xE900 */ f32 unk_E900;
    /* 0xE904 */ f32 unk_E904;
    /* 0xE908 */ s32 unk_E908;
    /* 0xE90C */ s32 unk_E90C;
    /* 0xE910 */ u8 controller;
    /* 0xE911 */ u8 first;
    /* 0xE912 */ u8 state;
    /* 0xE913 */ u8 unk_E913;
    /* 0xE914 */ u8 unk_E914;
    /* 0xE915 */ u8 unk_E915;
} Fragment14BoxView;

// The yes/no panel (fragment14_FCD40.c): N64 state + 0xF630.
typedef struct Fragment14ConfirmPanel {
    /* 0x00 */ struct Fragment14State *owner;
    /* 0x04 */ s16 origin[4];
    /* 0x0C */ f32 unk_0C;
    /* 0x10 */ f32 unk_10;
    /* 0x14 */ s32 unk_14;
    /* 0x18 */ u8 cursor;
    /* 0x19 */ u8 controller;
    /* 0x1A */ u8 state;
} Fragment14ConfirmPanel;

typedef struct {
    // Second argument to the string lookups Text_GetString/Text_FormatString.
    /* 0x0 */ u16 unk_00;
    /* 0x2 */ u16 sfx;
    /* 0x4 */ s16 value;
    /* 0x6 */ s16 unk_06;
} Frag14Entry;
typedef Frag14Entry Frag14EntryExt;

// A menu box's definition (fragment data, 0x24 bytes on the N64).
typedef struct {
    /* 0x00 */ u32 unk_00;    // 0 or 0x01000000; the high byte is read as an s8 color index
    /* 0x04 */ s32 unk_04;    // icon flag
    /* 0x08 */ s16 anchor_x;
    /* 0x0A */ s16 anchor_y;
    // -1 = box starts at the anchor, 0 = centered on it, 1 = ends at it.
    /* 0x0C */ s16 align_x;
    /* 0x0E */ s16 align_y;
    /* 0x10 */ s8 unk_10;
    /* 0x11 */ s8 unk_11;
    /* 0x12 */ s8 unk_12;
    /* 0x13 */ s8 unk_13;
    /* 0x14 */ s8 font;
    /* 0x15 */ s8 unk_15;
    /* 0x16 */ s8 line_height;
    /* 0x17 */ s8 unk_17;
    /* 0x18 */ s16 fallback;
    /* 0x1A */ u16 cancelSfx;
    /* 0x1C */ u16 entry_count;
    /* 0x1E */ u16 unk_1E;
    /* 0x20 */ Frag14Entry *entries;
} Frag14Record;

// A menu box's state (fragment14_109280.c): 0x20 bytes on the N64.
typedef struct {
    /* 0x00 */ Frag14Record *owner;
    /* 0x04 */ f32 unk_04;
    /* 0x08 */ f32 unk_08;
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s16 box_x;
    /* 0x12 */ s16 box_y;
    /* 0x14 */ s16 box_width;
    /* 0x16 */ s16 box_height;
    /* 0x18 */ u8 status;
    /* 0x19 */ s8 index;
    /* 0x1A */ s8 unk_1A;
    /* 0x1B */ u8 pad1B;
    // Set when any two consecutive entries have different values.
    /* 0x1C */ s32 unk_1C;
} Frag14State;

// The slot/controller dialog (fragment14_1077C0.c): N64 state + 0xF64C.
typedef struct Fragment14SlotDialog {
    /* 0x00 */ Frag14State menu;
    /* 0x20 */ s16 colorA[4];
    /* 0x28 */ s16 colorB[4];
    /* 0x30 */ f32 unk_30;
    /* 0x34 */ f32 unk_34;
    /* 0x38 */ u8 unk_38; // phase byte (see func_8131109C)
    /* 0x39 */ u8 unk_39; // passed to func_81311C70 as its third argument
    /* 0x3A */ u8 unk_3A;
    /* 0x3C */ s32 unk_3C;
    /* 0x40 */ s32 unk_40;
    /* 0x44 */ s32 unk_44;
    /* 0x48 */ s32 unk_48; // entry index (see func_8131109C)
    /* 0x4C */ u8 *color;   // the owner's color
    /* 0x50 */ u8 *frameId; // the owner's imageId
    /* 0x54 */ char names[4][12];
    /* 0x84 */ u16 ids[4];
    /* 0x8C */ u8 unk_8C[4]; // per-entry byte indexed by unk_48; func_8130F970 tests it against 2
    /* 0x90 */ s32 unk_90[4];
    /* 0xA0 */ s32 unk_A0;
    /* 0xA4 */ s8 unk_A4;
    /* 0xA5 */ s8 unk_A5;
    /* 0xA8 */ s32 unk_A8; // any-selectable flag (set by func_8130FB58)
    /* 0xAC */ s32 unk_AC;
} Fragment14SlotDialog; // size = 0xB0 on the N64
typedef Fragment14SlotDialog unk_func_81310800;

// The party panel the player builds (fragment14_FAD40.c): N64 state + 0x15370.
typedef struct Fragment14PartyPanel {
    /* 0x0000 */ PartyPanel base;
    /* 0x4DA0 */ struct Fragment14State *owner;
    /* 0x4DA4 */ f32 unk_4DA4;
    /* 0x4DA8 */ f32 unk_4DA8;
    /* 0x4DAC */ s32 dirty;
    /* 0x4DB0 */ s32 unk_4DB0;
    /* 0x4DB4 */ s32 unk_4DB4;
    /* 0x4DB8 */ s32 unk_4DB8;
    /* 0x4DBC */ s8 unk_4DBC;
    /* 0x4DBD */ u8 state;
    /* 0x4DBE */ u8 savedOrder[6];
    /* 0x4DC4 */ u8 unk_4DC4;
    u8 portItemEdit;   // PORT: states 18 and 10 edit one Pokemon's item for the rental list (LZ)
    u8 portItemReturn; // PORT: the slot the cursor goes back to after it
} Fragment14PartyPanel;

// The whole screen (D_81317800).
typedef struct Fragment14State {
    /* 0x00000 */ Fragment14Detail detail;
    /* 0x00074 */ Frag14State menu;
    /* 0x00098 */ u8 emptyIcon[0xC80];          // Icon_LoadForPokemon's empty-slot icon
    /* 0x00D18 */ Fragment14Grid grid;
    /* 0x00DA8 */ Fragment14RentalList list;
    /* 0x15370 */ Fragment14PartyPanel party;
    // PORT: the box view (N64 + 0xD18), the confirm panel (+0xF630) and the slot dialog (+0xF64C) overlay the grid
    // and the list on the N64 (box mode); separate members here.
    Fragment14BoxView box;
    Fragment14ConfirmPanel confirm;
    Fragment14SlotDialog dialog;
    /* 0x1A138 */ s32 mode;
    /* 0x1A13C */ s32 unk_1A13C;
    /* 0x1A140 */ u8 active;
    /* 0x1A141 */ s8 requested;
    /* 0x1A142 */ s8 slot;
    /* 0x1A143 */ s8 selected;
    /* 0x1A144 */ u8 color[4];
    /* 0x1A148 */ unk_D_8009DF70_24 *data;
    /* 0x1A14C */ u8 *rentalTable;
    /* 0x1A150 */ u8 *imageId;
    /* 0x1A154 */ s16 rect[4];
    /* 0x1A15C */ s16 rect2[4];
    /* 0x1A164 */ char *title;
    /* 0x1A168 */ s32 status;
    /* 0x1A16C */ s32 pending;
} Fragment14State;

extern Frag14Record D_81311D60[1], D_81311D84[1], D_81311DA8[2], D_81311DF0[1], D_81311E14[2], D_81311E5C[6], D_81311F40[1], D_81311FA0[3], D_8131200C[2], D_81312054[2];
extern Frag14Entry D_81312470[1], D_813125F0[3], D_81312608[1], D_81312610[2], D_81312620[3];

extern Fragment14State D_81317800;
extern u8 *D_81331970;   // the image id (cleared on entry)
extern void *D_81331974; // the widget tree
extern u8 *D_81331978;   // the rental table (func_80071B20)
extern unk_D_8009DF70_24 *D_8133197C; // the setup record
extern void *D_81331980; // the archive
extern s32 D_81331984;

typedef struct unk_D_81312944 {
    /* 0x0 */ char unk_0;
} unk_D_81312944;


typedef struct unk_D_8130FD10 {
    /* 0x0 */ s16 unk_0[4];
} unk_D_8130FD10; // size = 0x8

typedef struct {
    f32 angles[4];
} Fragment14Angles;

typedef struct {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
} Fragment14PanelRect;

struct Fragment14GridOrigin {
    u32 header;
    s16 x, y;
};

/* Function prototypes */
void func_8130A5D0(Fragment14RentalList *arg0);
s32 func_8130A708(Fragment14RentalList *arg0);
s32 func_8130A760(Fragment14RentalList *arg0);
void func_8130A88C(Fragment14RentalRow *arg0);
f32 func_8130A98C(Fragment14BoxView *arg0);
s32 func_8130A9C8(Fragment14BoxView *arg0);
s32 func_8130A9DC(Fragment14BoxView *arg0);
s32 func_8130AA18(Fragment14BoxView *arg0);
s32 func_8130AA54(Fragment14BoxView *arg0, s32 arg1);
void func_8130AC40(Fragment14BoxView *arg0, PartyPanel *arg1, s32 arg2, f32 arg3);
void func_8130AF94(Fragment14BoxView *arg0);
void func_8130B06C(Fragment14BoxView *arg0);
void func_8130B0E0(Fragment14BoxView *arg0);
void func_8130B12C(Fragment14BoxView *arg0);
PartyPanel *func_8130B1F4(Fragment14BoxView *arg0);
f32 func_8130B4E8(Fragment14BoxView *arg0, s16 *rect);
s32 func_8130B74C(Fragment14BoxView *arg0);
s32 func_8130B770(Fragment14BoxView *arg0);
s32 func_8130B7F8(Fragment14BoxView *arg0);
s32 func_8130B88C(Fragment14BoxView *arg0);
void func_8130B91C(Fragment14BoxView *arg0);
void func_8130B95C(Fragment14BoxView *arg0);
void func_8130B9A0(Fragment14BoxView *arg0);
void func_8130B9F4(Fragment14BoxView *arg0);
void func_8130BA48(Fragment14BoxView *arg0);
s32 func_8130BADC(Fragment14BoxView *arg0);
s32 func_8130BC44(Fragment14BoxView *arg0);
s32 func_8130BD2C(Fragment14BoxView *arg0);
s32 func_8130BDB8(Fragment14BoxView *arg0);
s32 func_8130BF1C(Fragment14BoxView *arg0);
s32 func_8130BFCC(Fragment14BoxView *arg0);
s32 func_8130BFF0(Fragment14BoxView *arg0);
s32 func_8130C0BC(Fragment14BoxView *arg0);
s32 func_8130C14C(Fragment14BoxView *arg0);
s32 func_8130C270(Fragment14BoxView *arg0);
void func_8130C570(s16 *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4, BattleRules *arg5);
s32 func_8130CDD4(Fragment14BoxView *arg0);
s32 func_8130CE30(Fragment14Detail *arg0);
s32 func_8130CE3C(Fragment14Detail *arg0);
s32 func_8130CEAC(Fragment14Detail *arg0);
f32 func_8130CEF0(Fragment14Detail *arg0, u8 *arg1);
f32 func_8130D098(Fragment14Detail *arg0, unk_func_8130D45C *arg1);
f32 func_8130D1FC(Fragment14Detail *arg0, unk_func_8130D45C *arg1);
f32 func_8130D340(Fragment14Detail *arg0, unk_func_8130D45C *arg1);
void func_8130D45C(Fragment14Detail *arg0, unk_func_8130D45C* arg1, unk_func_8130D45C* arg2);
void func_8130D4E0(Fragment14Detail *arg0, s16 *pos);
void func_8130D6A4(Fragment14Detail *arg0);
void func_8130DA04(Fragment14Detail *arg0, void *arg1);
void func_8130EA8C(Fragment14Detail *arg0, PartyPanelEntry *arg1);
void func_8130EC94(Fragment14Detail *arg0);
void func_8130EC9C(Fragment14Detail *arg0);
void func_8130EF88(Fragment14Detail *arg0);
void func_8130F09C(Fragment14Detail *arg0);
void func_8130F0FC(Fragment14Detail *arg0);
void func_8130F184(Fragment14Detail *arg0);
void func_8130F218(Fragment14Detail *arg0);
void func_8130F270(Fragment14Detail *arg0);
s32 func_8130F630(Fragment14SlotDialog *arg0);
void func_8130F69C(void);
f32 func_8130F6A4(Fragment14SlotDialog *arg0, s16 *arg1, u8 *arg2);
f32 func_8130F794(Fragment14SlotDialog *arg0, s16 *arg1);
void func_8130F8B4(Fragment14SlotDialog *arg0, s32 arg1);
s32 func_8130F970(Fragment14SlotDialog *arg0, s32 arg1);
void func_8130FA0C(Fragment14SlotDialog *arg0);
void func_8130FB58(Fragment14SlotDialog *arg0);
void func_8130FBC0(Fragment14SlotDialog *arg0);
void func_8130FE28(Fragment14SlotDialog *arg0);
s32 func_8130FE8C(Fragment14SlotDialog *arg0);
s32 func_8130FE9C(Fragment14SlotDialog *arg0);
void func_8130FEB8(void);
void func_8130FEC0(Fragment14SlotDialog *arg0, f32 arg1);
s32 func_8130FF18(Fragment14SlotDialog *arg0);
f32 func_8130FF70(f32 arg0);
f32 func_8130FFE0(f32 arg0, f32 arg1);
f64 MathUtil_Atan2d_fragment14(f64 arg0, f64 arg1);
s32 func_8131058C(Fragment14SlotDialog *arg0);
s32 func_813107A0(Fragment14SlotDialog *arg0);
s32 func_81310800(unk_func_81310800 *arg0);
void func_81310A14(Fragment14SlotDialog *arg0);
void func_81310BF8(Fragment14SlotDialog *arg0);
s32 func_813110F0(Frag14State *arg0, Frag14Record *arg1, s32 arg2);
f32 func_81311368(Frag14State *arg0, s16 *arg1);
void func_813114B8(Frag14State *arg0, s16 arg1);
void func_81311894(Frag14State *arg0);
void func_813119E4(Frag14State *arg0);
void func_81311A3C(Frag14State *arg0);
void func_81311A90(Frag14State *arg0);
void func_81311A9C(Frag14State *arg0);
void func_81300020(s32 arg0);
s32 func_81300064(s32 arg0);
void func_813000DC(Fragment14PartyPanel *arg0);
s32 func_813000E4(Fragment14State *arg0);
void func_81300244(Fragment14State *arg0, s32 arg1, s32 arg2);
s32 func_813002D0(Fragment14State *arg0);
s32 func_81300314(Fragment14State *arg0, s32 arg1, s32 arg2);
void func_81300350(void);
void func_81300570(Fragment14State *arg0);
void func_81300B48(Fragment14State *arg0);
s32 Fragment14_GetSelectionExitStatus(Fragment14State *arg0);
void func_81300BA0(Fragment14State *arg0);
void func_81300E34(Fragment14State *arg0);
void Fragment14_InitSelectionAdvance(Fragment14State *arg0);
void Fragment14_InitSelectionPreview(Fragment14State *arg0);
void func_813010B0(Fragment14State *arg0);
void Fragment14_InitSelectedController(Fragment14State *arg0);
s8 func_8130125C(Fragment14State *arg0, unk_D_8009DF70_60 *arg1);
void Fragment14_InitSelectionPanelMode0(Fragment14State *arg0);
void Fragment14_InitSelectionPanelMode2(Fragment14State *arg0);
void Fragment14_InitSelectionPanelMode1(Fragment14State *arg0);
void func_813014D0(Fragment14State *arg0);
void func_8130150C(Fragment14State *arg0);
void Fragment14_UpdateSlotDialog(Fragment14State *arg0, void *arg1);
void Fragment14_UpdateSelectionPreview(Fragment14State *arg0, void *arg1);
void Fragment14_UpdateSelectionPage(Fragment14State *arg0, void *arg1);
void Fragment14_UpdateControllerDialog(Fragment14State *arg0, void *arg1);
void Fragment14_UpdateSelectionCommit(Fragment14State *arg0, void *arg1);
void func_81301BDC(Fragment14State *arg0, void *arg1);
void func_81301C54(Fragment14State *arg0, void *arg1);
void func_81301CCC(Fragment14State *arg0, void *arg1);
void func_81301CD8(Fragment14State *arg0, void *arg1);
void func_81301CE4(Fragment14State *arg0, void *arg1);
void func_81301D94(Fragment14State *arg0, void *arg1);
void func_81301DD8(Fragment14State *arg0, void *arg1);
void func_81301E80(Fragment14State *arg0, void *arg1);
void func_81301EC4(Fragment14State *arg0, void *arg1);
void func_81301F08(Fragment14State *arg0, void *arg1);
void func_81301F4C(Fragment14State *arg0, void *arg1);
void func_81301F58(Fragment14State *arg0, void *arg1);
void Fragment14_EnterSelectionState(Fragment14State *arg0, s32 arg1);
s32 func_81302290(Fragment14State *arg0);
s32 func_813022D8(Fragment14State *arg0);
s32 func_813022F4(Fragment14State *arg0, PartyPanel *arg1);
void func_81302390(void *arg0);
void func_81302438(void *arg0);
void func_8130251C(void);
void func_81302634(void);
void func_8130267C(unk_D_8009DF70_24 *arg0);
void func_81302854(void);
void *Fragment14_PreloadSelectionResource(unk_D_8009DF70_24 *arg0);
s32 func_813029F0(uintptr_t arg0, uintptr_t arg1);
s32 func_81302BC0(Fragment14PartyPanel *arg0);
s32 func_81302C40(Fragment14PartyPanel *arg0);
s32 func_81302C64(Fragment14PartyPanel *arg0);
s32 func_81302CA4(Fragment14PartyPanel *arg0);
f32 func_81302CB4(Fragment14PartyPanel *arg0, s16 *arg1);
void func_813031D8(Fragment14PartyPanel *arg0);
void func_81303228(Fragment14PartyPanel *arg0);
void func_81303230(Fragment14PartyPanel *arg0);
void func_81303240(Fragment14PartyPanel *arg0);
void func_81303248(Fragment14PartyPanel *arg0);
void func_813032B0(Fragment14PartyPanel *arg0);
void func_813032D0(Fragment14PartyPanel *arg0);
void func_81303364(Fragment14PartyPanel *arg0);
void func_813033DC(Fragment14PartyPanel *arg0);
void func_8130345C(Fragment14PartyPanel *arg0);
void func_813034E8(Fragment14PartyPanel *arg0);
Frag14Record *func_813035A0(Fragment14PartyPanel *arg0);
void func_81303648(Fragment14PartyPanel *arg0, void *arg1);
void func_813037F0(Fragment14PartyPanel *arg0);
void func_813038D0(Fragment14PartyPanel *arg0);
s32 func_81303A38(Fragment14PartyPanel *arg0);
s32 Fragment14_PortAnyParty(Fragment14PartyPanel *arg0); // PORT: the "Any Pokémon in the party" cheat
void func_81303A88(Fragment14PartyPanel *arg0);
void func_81303BF4(Fragment14PartyPanel *arg0);
void func_81303CA0(Fragment14PartyPanel *arg0);
void func_81303D04(Fragment14PartyPanel *arg0);
void func_81303D60(Fragment14PartyPanel *arg0);
void func_81303E20(Fragment14PartyPanel *arg0);
void func_81303EA8(Fragment14PartyPanel *arg0);
s32 func_81304248(Fragment14PartyPanel *arg0);
s32 func_81304678(Fragment14PartyPanel *arg0, PartyPanelEntry *arg1);
s32 func_81304884(Fragment14PartyPanel *arg0, s32 arg1);
void func_813049AC(Fragment14PartyPanel *arg0, s16 *arg1);
s32 func_81304A08(Fragment14PartyPanel *arg0, unk_D_8009DF70_58 *out);
void func_81304BB0(Fragment14ConfirmPanel *arg0, s32 arg1);
void func_81304C58(Fragment14ConfirmPanel *arg0, u8 *arg1);
f32 Fragment14_InterpolatePanelRectangle(Fragment14ConfirmPanel *arg0, u8 *arg1);
s32 func_81304E14(Fragment14ConfirmPanel *arg0);
s32 func_81304E24(Fragment14ConfirmPanel *arg0);
s32 Fragment14_UpdatePanelInput(Fragment14ConfirmPanel *arg0);
s32 func_8130500C(Fragment14ConfirmPanel *arg0);
s32 func_81305068(Fragment14ConfirmPanel *arg0);
s32 func_813050C0(Fragment14ConfirmPanel *arg0);
void Fragment14_UpdatePanelState(Fragment14ConfirmPanel *arg0, void *arg1);
void Fragment14_DrawPanelContents(Fragment14PanelRect *rectangle, f32 arg1, s32 arg2, f32 *arg3, void *arg4);
void Fragment14_DrawSelectionPanel(Fragment14ConfirmPanel *arg0, void *arg1);
s32 Fragment14_GetPanelResult(Fragment14ConfirmPanel *arg0);
s32 func_813055E0(void *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_8130560C(void *arg0, s32 arg1);
s32 func_81305634(void *arg0);
f32 func_813056A0(void *arg0);
f32 func_8130571C(void *arg0);
f32 Fragment14_ComputeGridRectangles(void *arg0, void *arg1, void *arg2, void *arg3);
void Fragment14_ComputeGridCursorPosition(u8 *arg0, s16 *arg1);
void func_81305BA8(void *arg0, s32 *arg1, s32 *arg2);
void Fragment14_ConfirmGridSelection(u8 *arg0);
void func_813061E8(u8 *arg0);
void func_81306208(u8 *arg0);
void func_81306264(u8 *arg0);
void func_813062C0(u8 *arg0);
void Fragment14_ScrollGridForward(u8 *arg0);
void func_813064E8(u8 *arg0);
void func_8130662C(u8 *grid);
void func_81306780(u8 *arg0);
void Fragment14_UpdateGridCursorStep(u8 *arg0);
void func_813068FC(void *arg0);
void func_81306954(void *arg0);
void func_813069B0(u8 *arg0);
void Fragment14_UpdateGridState(u8 *arg0, void *arg1);
void Fragment14_BeginGridClose(u8 *arg0);
s32 func_81306EE0(Fragment14RentalList *arg0, s32 arg1);
s32 func_81306F20(Fragment14RentalList *arg0);
void func_8130707C(Fragment14RentalList *arg0, s32 arg1);
void func_81307128(Fragment14RentalList *arg0, s32 arg1, s32 arg2);
void func_813071FC(void);
Fragment14RentalPage *func_81307204(Fragment14RentalPage *arg0, s32 arg1);
s32 func_81307228(Fragment14RentalList *arg0);
void func_81307570(Fragment14RentalList *arg0, void *arg1, s32 arg2, s32 arg3);
void func_81307C94(Fragment14RentalList *arg0);
void func_81307D08(Fragment14RentalList *arg0);
s32 func_81308014(void);
void func_81308F54(Fragment14RentalList *arg0);
void func_8130911C(Fragment14RentalList *arg0);
void func_813091E0(Fragment14RentalList *arg0);
void func_8130924C(Fragment14RentalList *arg0);
void func_81309394(Fragment14RentalList *arg0);
void func_813094E0(Fragment14RentalList *arg0);
void func_81309550(Fragment14RentalList *arg0);
void func_813095C4(Fragment14RentalList *arg0, u16 arg1, s32 arg2);
void func_813096B4(Fragment14RentalList *arg0);
void func_81309820(Fragment14RentalList *arg0);
void func_813098B0(Fragment14RentalList *arg0);
void func_81309ACC(Fragment14RentalList *arg0);
void func_81309AE0(Fragment14RentalList *arg0);
void func_81309D34(Fragment14RentalList *arg0);
void func_81309DD8(Fragment14RentalList *arg0);
f32 func_81309E80(f32 arg0);
void func_81309EB0(Fragment14RentalList *arg0);

void func_8130DEB8(Fragment14Detail *arg0, void *arg1);
void func_8130E99C(Fragment14Detail *arg0, Fragment14Grid *arg1, void *arg2, ModelPreviewState *arg3);
void func_8130EB04(Fragment14Detail *arg0, s16 arg1, PartyPanelEntry *arg2, s16 arg3, unk_D_8130EB04 *arg4, unk_func_8130D45C *arg5, unk_func_8130D45C *arg6, s32 arg7);
void func_8130F2C4(Fragment14Detail *arg0, u8 *arg1);
s16 func_8130F578(Fragment14Detail *arg0, s32 *arg1);
void func_8130F5AC(Fragment14Detail *arg0);

void func_81311650(Frag14State *arg0, void *arg1);
void func_81311AAC(Frag14State *arg0, void *arg1);
void func_81311B98(Frag14State *arg0, void *arg1, s32 arg2, s32 arg3);
void func_81311C18(Frag14State *arg0);
s32 func_81311C70(void *arg0, void *arg1, s32 arg2, s32 arg3);
void func_81311CFC(Frag14State *arg0);

void func_81304C3C(Fragment14ConfirmPanel *arg0, struct Fragment14State *arg1, s32 arg2);

void func_81305A10(void *arg0, void *arg1, f32 arg2);
void func_81305C54(void *arg0, void *arg1, f32 arg2);
void func_81305FB4(void *arg0, void *arg1, f32 arg2);
void func_813060C8(void *arg0, void *arg1);
void func_813068C0(void *arg0);
s16 func_81306B0C(void *arg0);
void Fragment14_ResetGrid(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, void *arg4);
void func_81306C18(u8 *arg0, s32 arg1, unk_D_8130EB04 *arg2, s32 arg3);

f32 func_8130F7B8(Fragment14SlotDialog *arg0, s16 *arg1);
void func_8130FC80(Fragment14SlotDialog *arg0, s32 arg1, s32 arg2, u8 *arg3, u8 *arg4);
void func_8130FD10(Fragment14SlotDialog *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, unk_D_8130FD10 *arg6, unk_D_8130FD10 *arg7, s32 arg8, s32 arg9);
s32 func_813102A4(Fragment14SlotDialog *arg0, s32 arg1, s32 arg2);
void func_81310894(Fragment14SlotDialog *arg0, void *arg1);
void func_81311030(Fragment14SlotDialog *arg0, void *arg1);
s32 func_8131109C(Fragment14SlotDialog *arg0);

s32 func_81302BB0(Fragment14PartyPanel *arg0);
void func_81302E58(Fragment14PartyPanel *arg0, s32 arg1);
void func_81302EE4(Fragment14PartyPanel *arg0, struct Fragment14State *arg1, const char *arg2, s32 arg3, unk_D_8009DF70_60 *arg4, u8 *arg5);
void func_8130302C(Fragment14PartyPanel *arg0, void *arg1);
void func_81303EF4(Fragment14PartyPanel *arg0, void *arg1);
s32 func_81304178(Fragment14PartyPanel *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_81304208(Fragment14PartyPanel *arg0);
s32 func_813042E4(Fragment14PartyPanel *arg0);
s32 func_8130437C(Fragment14PartyPanel *arg0);
s32 func_81304444(Fragment14PartyPanel *arg0, PartyPanelEntry *arg1, s32 arg2);
s32 func_8130456C(Fragment14PartyPanel *arg0, PartyPanelEntry *arg1);
void func_81304788(Fragment14PartyPanel *arg0, s32 *arg1, s32 arg2);
s32 func_81304AD0(Fragment14PartyPanel *arg0);

// PORT: better rental navigation (hippodrome-utils docs/specs/BETTER_RENTAL_NAVIGATION.md; fragment14_FAD40.c)
s32 Fragment14_PortHoveredEntry(Fragment14PartyPanel *arg0);
s32 Fragment14_PortHoverNext(Fragment14PartyPanel *arg0);
s32 Fragment14_PortEditItem(Fragment14PartyPanel *arg0);
s32 Fragment14_PortListCursorShown(Fragment14RentalList *arg0); // (fragment14_FF070.c)
s32 Fragment14_PortGridShown(Fragment14Grid *arg0);             // (fragment14_FD770.c)
// PORT: level adjustment (hippodrome-utils docs/specs/LEVEL_ADJUSTMENT.md)
void Fragment14_PortLevelPanel(Fragment14RentalList *arg0, void *arg1); // (fragment14_FF070.c)

f32 func_81306F74(Fragment14RentalList *arg0, s16 *arg1);
void func_8130728C(Fragment14RentalList *arg0, void *arg1, s32 arg2, s32 arg3);
void func_813074E4(Fragment14RentalList *arg0, void *arg1, s32 arg2, s32 arg3);
s32 func_81307600(Fragment14RentalList *arg0, s32 arg1);
s32 func_8130785C(Fragment14RentalList *arg0, Fragment14RentalPage *arg1, s32 arg2);
void func_81307DC0(Fragment14RentalList *arg0, struct Fragment14State *arg1, s32 arg2, s32 arg3, u8 *arg4);
void func_81308078(Fragment14RentalList *arg0, s16 x0, s16 y, s16 x1, s16 y1, Fragment14RentalPage *arg5);
void func_8130881C(Fragment14RentalList *arg0, void *arg1);
void func_81308E3C(Fragment14RentalList *arg0);
void func_81309740(Fragment14RentalList *arg0, s32 arg1, s32 arg2);
void func_81309928(Fragment14RentalList *arg0);
void func_81309D00(Fragment14RentalList *arg0);
void func_8130A044(Fragment14RentalList *arg0, void *arg1);

s32 func_8130A460(Fragment14RentalList *arg0, s32 arg1, s32 arg2, s16 *arg3);
s32 func_8130A570(Fragment14RentalList *arg0, s32 arg1);
void func_8130A5E4(Fragment14RentalList *arg0);
void func_8130A778(Fragment14RentalRow *arg0, s32 arg1, u8 (*callback)(u16));
u8 func_8130A880(u8 arg0);
void func_8130A8E0(Fragment14BoxView *arg0, s32 arg1);
f32 func_8130AAA8(Fragment14BoxView *arg0, f32 arg1, f32 arg2);
void func_8130AEF4(Fragment14BoxView *arg0, PartyPanel *arg1, s32 arg2);
void func_8130B220(Fragment14BoxView *arg0, struct Fragment14State *arg1, s32 arg2, s32 arg3);
void func_8130B320(Fragment14BoxView *arg0, s16 *arg1, s32 arg2, s32 arg3);
f32 func_8130B3B8(Fragment14BoxView *arg0, s16 *arg1);
s32 func_8130B620(Fragment14BoxView *arg0, s32 arg1);
void func_8130C334(Fragment14BoxView *arg0, void *arg1);
void func_8130CB5C(Fragment14BoxView *arg0, void *arg1);

void func_813000BC(Fragment14State *arg0, s32 arg1);
void Fragment14_UpdateTitleText(Fragment14State *arg0, s32 arg1);
void Fragment14_ConfigureControllerSelection(Fragment14State *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void Fragment14_AdvanceSelectionSlot(Fragment14State *arg0, s32 arg1);
void func_81300830(Fragment14State *arg0, u8 *arg1, unk_D_8009DF70_24 *arg2, u8 *arg3);
void func_81300BE8(Fragment14State *arg0, Fragment14PartyPanel *arg1, s32 arg2);
void func_81301648(Fragment14State *arg0, void *arg1);
void func_81301D28(Fragment14State *arg0, void *arg1);
void func_81301E14(Fragment14State *arg0, void *arg1);
void func_8130209C(Fragment14State *arg0, void *arg1);
void Fragment14_DrawSelectionState(Fragment14State *arg0, void *arg1);
s32 func_813026D0(s32 arg0);

#endif // _FRAGMENT14_H_
