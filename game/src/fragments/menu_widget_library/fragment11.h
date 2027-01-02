#ifndef _FRAGMENT11_H_
#define _FRAGMENT11_H_

#include "global.h"

// The widget tree (func_81600E28): the widgets drawn each frame with their rects, to work out which are covered.
// PORT: host layout; N64 offsets in the comments.
typedef struct WidgetTreeNode {
    /* 0x00 */ s16 x, y, width, height;
    /* 0x08 */ void *id;     // the widget's key: its definition's address (was an s32)
    /* 0x0C */ s16 unk_0C;   // frames spent not visible
    /* 0x10 */ struct WidgetTreeNode *prev;
    /* 0x14 */ struct WidgetTreeNode *next;
    /* 0x18 */ s32 visible;
    /* 0x1C */ s32 unk_1C;
} WidgetTreeNode; // size = 0x20 on the N64

typedef struct WidgetTreeList {
    /* 0x00 */ WidgetTreeNode *first;
    /* 0x04 */ WidgetTreeNode *last;
    /* 0x08 */ WidgetTreeNode *cursor; // the last node kept from the previous frame
} WidgetTreeList; // size = 0xC on the N64

typedef struct WidgetTree {
    /* 0x00 */ s32 node_count;
    /* 0x04 */ s32 list_index;
    /* 0x08 */ WidgetTreeNode *nodes;
    /* 0x0C */ s32 unk_0C;       // 1: a 640x480 screen (func_81600520)
    /* 0x10 */ WidgetTreeList lists[2];
    /* 0x28 */ WidgetTreeList *list;     // this frame's
    /* 0x2C */ WidgetTreeList *previous; // the previous frame's
} WidgetTree; // size = 0x30 on the N64

typedef struct { u8 unk_00[0x01]; u8 unk_01; u8 unk_02[US_JP(0x5E, 0x5A)]; } GbBoxEntry;

typedef struct { u8 data[0x90]; } GbPartyRecord;

typedef struct { u8 data[0x10]; } GbPairRecord;

typedef struct unk_func_81609A90 {
    u8 unk_00_80 : 1;
    u8 unk_00_40 : 1;
    u8 unk_00_20 : 1;
    u8 unk_00_10 : 1;
    u8 unk_00_08 : 1;
    u8 unk_00_04 : 1;
    u8 unk_00_02 : 1;
    u8 unk_00_01 : 1;
} unk_func_81609A90;

// One Pokemon on a party panel (fragment14's rental and box screens): the 0x58-byte party record, its id word and
// the 40x40 RGBA16 icon Icon_LoadForPokemon draws. No pointers, so the host layout is the N64's (0xCE8 bytes).
typedef struct PartyPanelEntry {
    /* 0x000 */ u8 species;
    /* 0x001 */ u8 item;        // also the battle order the order picker writes (fragment14 func_813038D0)
    /* 0x002 */ u8 unk_002[0x1B];
    /* 0x01D */ u8 level;
    /* 0x01E */ u8 flags;       // bit 0: not rentable; bit 2: from the rental table (func_8130785C)
    /* 0x01F */ u8 unk_01F[0x15];
    /* 0x034 */ char name[0x24];
    /* 0x058 */ u8 id[4];       // compared as one word (func_8130456C); func_8130785C fills it byte by byte
    /* 0x05C */ s32 unk_05C;
    /* 0x060 */ u8 icon[0xC80];
    /* 0xCE0 */ u8 unk_CE0[8];
} PartyPanelEntry;

#define PARTY_PANEL_ENTRY_ID(entry) (*(s32 *)(entry)->id)

typedef PartyPanelEntry Rec8160ABF0;

// A panel of six Pokemon (fragment11_E1E10's functions, fragment14): 0x4DA0 bytes on the N64.
// PORT: host layout; N64 offsets in the comments.
typedef struct PartyPanel {
    /* 0x0000 */ u8 *color;           // the frame color func_81602AEC fades toward a player's (was an s32)
    /* 0x0004 */ f32 cursorProgress;  // 0..4 while the cursor moves (func_8160B828)
    /* 0x0008 */ s8 cursor;
    /* 0x0009 */ s8 previousCursor;
    /* 0x000A */ u8 controller;
    /* 0x000B */ u8 flash[6];         // per-entry flash timers (func_8160A50C)
    /* 0x0011 */ char name[0xF];      // the trainer name
    /* 0x0020 */ PartyPanelEntry entries[6];
    /* 0x4D90 */ u16 trainerId;
    /* 0x4D94 */ struct PartyPanel *prev; // the box view's ring of three (fragment14 func_8130AF94)
    /* 0x4D98 */ struct PartyPanel *next;
    /* 0x4D9C */ u8 unk_4D9C[4];
} PartyPanel;

/* Function prototypes */
f32 fragment11_main(f32 arg0);
f32 func_8160006C(f32 arg0);
f32 func_816000D4(f32 arg0);
f32 func_8160014C(f32 arg0);
f32 func_816001D0(f32 arg0);
f32 func_8160024C(f32 arg0);
f32 func_8160029C(f32 arg0);
f32 func_816002E8(f32 arg0);
f32 func_81600340(f32 arg0);
void func_816003B0(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_816003C8(u8 *arg0);
void func_81600408(u8 *arg0);
s32 Rect_Contains(u8 *arg0, void *arg1);
s32 func_816004C0(u8 *arg0, u8 *arg1);
s32 func_81600520(void *arg0, s32 arg1);
s32 func_816005CC(u8 *arg0);
s32 func_816005E8(void *arg0, void *arg1);
void func_81600648(u8 *arg0);
void func_816006BC(u8 *arg0);
s32 func_8160072C(s16 *arg0);
void *func_81600744(void *arg0, void *arg1);
void *func_81600780(void *arg0, void *arg1);
WidgetTreeNode *func_816007BC(void *arg0);
WidgetTreeNode *func_816007F8(void *arg0, void *arg1);
void *func_81600848(void *arg0, void *arg1);
void func_816009C0(void *arg0, WidgetTreeNode *arg1, void *arg2, s32 arg3);
void func_81600B30(void *arg0);
void func_81600E04(void *arg0);
void func_81600F0C(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
void func_816007E0(void);
void func_816007E0_padding(void);
void func_816007E0_padding2(void);
void * func_81600884(void *arg0);
void func_816008EC(void *arg0, u8 *arg1);
void func_81600954(void *arg0);
void func_81600A34(void *arg0, void *id, s32 arg2, s32 x, s32 y, s32 width, s32 height);
void func_81600AF0(void *arg0, void *arg1, s32 arg2);
s32 func_81600DA8(void *arg0, void *arg1);
void * func_81600E28(void *pool, s32 arg1, s32 count);
void func_816013EC(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
void func_816018CC(s32 arg0);
s32 func_81601980(s32 *arg0, s32 arg1);
void func_81601A38(s32 *arg0, s32 arg1);
void func_81601A78(s32 *arg0, s32 arg1);
void func_81601B00(s32 *arg0, s32 arg1, s32 arg2);
void func_81601D24(s32 *arg0, s32 arg1);
s32 func_81601DE8(u8 arg0, u8 arg1);
s32 * func_816020BC(u8 arg0);
void * func_81602108(s32 arg0);
void func_81602134(u8 *arg0, s32 *arg1);
s32 func_816021E8(u8 *arg0, u8 arg1);
void func_81602240(f32 x, f32 y, f32 width, f32 height, s16 s, s16 t, f32 hscale, f32 vscale);
s32 func_81602AEC(u8 *arg0, u8 *arg1);
s32 * func_81602D70(s32 arg0);
void func_81602DA4(s32 arg0);
void func_8160317C(void);
void func_816031AC(void);
void func_816031F4(void);
void func_8160324C(f32 alpha);
void func_8160335C(u8 *arg0, s32 arg1);
s32 func_81603368(s32 arg0);
void func_81603598(s32 x, s32 y, s32 imageIndex, s32 iconIndex, f32 alpha);
void func_81603984(s32 arg0, s32 arg1);
void func_81603C84(s32 arg0, s32 arg1, s32 arg2);
void Fragment11_DrawBorderedPanelFill(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, u8 *arg5);
void func_816048E0(s32 arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
void func_816049BC(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void Fragment11_DrawScrollBarTrack(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_816054FC(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8160551C(void);
void func_81605908(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4);
void func_81605950(void);
void func_81605CDC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4);
void func_81606304(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, u8 species); // PORT: species: of the Pokémon that knows the move
void func_816068C0(s32 arg0, s32 arg1, u16 arg2, u16 arg3);
void func_81606B5C(s32 arg0, s32 arg1, u16 arg2, u16 arg3);
f32 func_81606E14(f32 arg0, s32 arg1);
void func_81606F88(s32 arg0, s32 arg1, f32 arg2, s32 arg3);
void func_81606FE0(s32 arg0, s32 arg1, f32 arg2, s32 arg3);
void func_8160710C(s32 arg0, s32 arg1);
void func_816071AC(s32 arg0, s32 arg1);
void func_8160724C(s16 *arg0, s16 *arg1);
void func_816072FC(void *arg0);
void func_8160732C(void *arg0, void *arg1);
void func_81607360(s16 *arg0);
void func_816073A0(void *arg0);
void Fragment11_DrawScrollBar(s32 arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
f32 func_8160762C(s32 arg0, s32 arg1, s32 *arg2, s32 *arg3);
void * func_81607680(u16 arg0, u16 arg1, u16 arg2);
void * func_8160771C(u16 arg0, u16 arg1, u16 arg2);
void func_81607834(u16 arg0, u16 arg1, u16 arg2);
void func_816078C4(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_81607DB0(s32 x, s32 y, s32 width, s32 height, f32 unused, u8 *color1, u8 *color2);
void func_816083A4(void);
void func_8160852C(void);
void func_8160877C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
char *func_816087C8(u8 *arg0);
void func_81608890(s32 arg0, s32 arg1, u8 *arg2);
void func_81608918(s32 arg0, s32 arg1, f32 *arg2);
s32 func_816089E0(void);
void func_81609170(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, f32 arg7, char *arg8);
f32 func_816092FC(void); // this frame's step in 30 Hz frames
void func_8160945C(s16 *arg0, s16 *arg1, s16 *arg2, f32 arg3);
void * func_81609530(s32 arg0);
void func_8160955C(s32 arg0, s32 arg1, s32 arg2);
void func_816098B0(void *arg0, Color_RGB8 *arg1);
void func_81609A90(s16 *arg0, s16 *arg1);
void func_81609CB8(void);
void func_8160A270(PartyPanel *arg0);
PartyPanel *func_8160A33C(PartyPanel *arg0, s32 arg1);
PartyPanel *func_8160A360(PartyPanel *arg0, s32 arg1);
void func_8160A384(PartyPanel *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_8160A438(PartyPanel *arg0, s32 arg1, s32 arg2);
s32 func_8160A50C(PartyPanel *arg0);
void func_8160A6AC(PartyPanel *arg0);
void func_8160A6D0(PartyPanel *arg0, s32 arg1);
void func_8160A72C(PartyPanel *arg0);
s32 func_8160A780(s32 arg0, s32 slot);
s32 func_8160A844(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3);
s32 func_8160A8DC(PartyPanel *arg0);
s32 func_8160B828(PartyPanel *arg0);
void func_8160ABF0(s32 arg0, s32 arg1, PartyPanelEntry *arg2, u8 *arg3, u8 *arg4, void *arg5, f32 arg6, s16 *arg7,
                   u8 *arg8, s32 arg9);
s32 func_8160A920(PartyPanel *arg0);
void func_8160A928(PartyPanel *arg0, s32 arg1);
void func_8160A94C(PartyPanel *arg0);
s32 func_8160A9CC(PartyPanel *arg0);
void func_8160A994(PartyPanel *arg0);
s32 func_8160A9F0(PartyPanel *arg0);
void func_8160B128(s32 x, s32 y, s32 arg2, s32 arg3, s32 arg4, s8 *arg5, u16 arg6, s32 arg7, f32 scale, s16 *rect);
void func_8160B3E0(PartyPanel *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, f32 arg6, void *arg7, s16 *arg8, s32 arg9, s32 arg10, s32 arg11, s32 arg12, u8 *arg13);
void func_8160B54C(s32 arg0, s32 arg1, s16 *arg2);
void func_8160B5BC(PartyPanel *arg0, s16 *arg1);
s32 func_8160B6E4(PartyPanel *arg0);
void func_8160B8A8(PartyPanel *arg0, s32 arg1, u8 *arg2);
s32 func_8160B8E0(PartyPanel *arg0, PartyPanelEntry *arg1, s32 arg2, s32 arg3);
s32 func_8160B9A0(PartyPanel *arg0, s32 arg1, s32 arg2);
void Particle_Field9A_SetXY_0A3A0(s16 *arg0, s16 arg1, s16 arg2);
void func_8160BA44(s32 arg0, s32 arg1, s32 arg2);
void func_8160BA54(s16 *arg0, s16 *arg1);
void func_8160BA78(s16 *arg0, s16 *arg1);
void func_8160BAC0(u8 *arg0, u8 *arg1, u8 *arg2);
s32 func_8160BAE4(s16 *arg0);
s32 func_8160BB30(s16 *arg0);
s32 func_8160BB60(s16 *arg0, s16 *arg1);
s32 func_8160BBCC(s16 *arg0, s16 *arg1);
s32 func_8160BC1C(u8 *arg0);


WidgetTreeNode *func_816007F8(void *arg0, void *arg1); // PORT: the port's declaration (merge)
void func_816009C0(void *arg0, WidgetTreeNode *arg1, void *arg2, s32 arg3); // PORT: the port's declaration (merge)
void func_816019C0(s32 *arg0, s32 arg1, s32 arg2);
s32 func_81601EAC(u8 arg0, u8 arg1);
s32 func_81601FA0(u8 arg0);
void Fragment11_SetClippedScissor(void *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
// PORT: func_81602940 is declared by the port (merge)
void func_81602DD8(void);
s32 func_81603404(s32 arg0, s32 arg1);
void Fragment11_DrawTexturedPanelBorder(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 *arg4, s32 *arg5);
void func_81604944(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 *arg4, s32 *arg5);
void func_81604A44(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
// PORT: func_81605598 is declared by the port (merge)
void func_816059CC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *color);
void func_81605D24(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4);
void func_81605F94(s32 arg0, s32 arg1, s32 arg2, u8 *arg3, f32 arg4);
void func_8160615C(s32 arg0, s32 arg1, s32 arg2, f32 arg3);
void func_81606694(s32 arg0, s32 arg1, s32 arg2);
void func_81606800(s32 arg0, s32 arg1);
void func_81606B5C(s32 arg0, s32 arg1, u16 arg2, u16 arg3);
void func_81606E84(s16 *arg0, s32 arg1, s32 arg2, f32 arg3, s32 arg4);
void func_81607360(s16 *arg0); // PORT: the port's declaration (merge)
void func_81607408(void);
void func_816077B8(u16 arg0, u16 arg1, u16 arg2);
void func_81607B1C(s32 x, s32 y, s32 width, s32 height, f32 alpha, u8 *color1, u8 *color2);
void func_81608044(s32 arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4, s32 *arg5);
void func_81608550(s32 arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
void func_81608A38(s32 arg0, s32 arg1, u8 arg2, f32 arg3);
f32 func_816092FC(void);
void func_81609344(s32 arg0,s32 arg1,s32 arg2,s32 arg3,s32 arg4);
s32 func_8160A2E8(s32 arg0);
s32 func_8160A31C(s32 arg0);
void func_8160A994(PartyPanel *arg0); // PORT: the port's declaration (merge)
// PORT: func_8160ABF0 is declared by the port (merge)
s32 func_8160B828(PartyPanel *arg0); // PORT: the port's declaration (merge)
f32 func_8160BCB0(f32 arg0, f32 arg1);


/* Decomp additions (sync): types and declarations the port header did not have yet. */
typedef struct unk_func_81600884_node {
    /* 0x00 */ s16 rect[4];
    /* 0x08 */ s32 id;
    /* 0x0C */ u8 unk_0C[20];
} unk_func_81600884_node; // size = 0x20
typedef struct unk_func_81600A34_List {
    u8 *head;
    u8 *tail;
} unk_func_81600A34_List;
typedef struct unk_func_81600E28_List {
    /* 0x00 */ u8 *head;
    /* 0x04 */ u8 *tail;
    /* 0x08 */ u8 *unk_08;
} unk_func_81600E28_List; // size = 0xC
typedef struct unk_func_81600E28 {
    /* 0x00 */ s32 node_count;
    /* 0x04 */ s32 list_index;
    /* 0x08 */ u8 *nodes;
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ unk_func_81600E28_List lists[2];
    /* 0x28 */ unk_func_81600E28_List *list;
    /* 0x2C */ u8 unk_2C[4];
} unk_func_81600E28; // size = 0x30

#endif // _FRAGMENT11_H_
