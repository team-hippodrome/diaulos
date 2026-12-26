#ifndef _FRAGMENT21_H_
#define _FRAGMENT21_H_

#include "global.h"

#include "4EE50.h"
#include "4F800.h"
#include "4CC20.h"
#include "controller.h"
#include "517E0.h"
#include "6AA80.h"

// PORT: the fragment's state is host-typed (the N64 code reached it by offset from D_82508F68, D_82508D10 and
// D_82508FF0, with copies of some words in function statics). Field comments give the N64 offset and address.

typedef struct {
    s32 value;
} Fragment21Word; // copied as a struct (one lw/sw pair per field)

// One entry of a castle menu (ROM data, 0x30 bytes). The node ids differ per menu, e.g. the first menu's entry 0
// uses 'j_00', 'y_00', 'l_00', 'lc_0' and 'wi_0'.
typedef struct CastleMenuEntry {
    /* 0x00 */ s32 id;        // the fragment's result is id (D_82508D0E = id - 1)
    /* 0x04 */ s8 next[4];    // entry reached with up, down, left, right (-1 none, -2 leave the menu)
    /* 0x08 */ s32 nodeJ;     // UI node drawn by func_825001F8 ('j_00')
    /* 0x0C */ s32 nodeY;     // UI node driven by func_82500BC0 ('y_00')
    /* 0x10 */ s32 nodeL;     // UI node driven by func_82500780 ('l_00')
    /* 0x14 */ s32 nodeL2;    // second func_82500780 node (0 in the first menu)
    /* 0x18 */ s32 nodeLC;    // colour holder node ('lc_0')
    /* 0x1C */ s32 nodeWI;    // colour holder node ('wi_0')
    /* 0x20 */ s16 nextMenu;  // != -1: choosing the entry opens that menu
    /* 0x22 */ s16 unk_22;
    /* 0x24 */ s16 unk_24;    // != -1: text entry shown by func_82507B6C(0x31, ...)
    /* 0x26 */ s16 trainerId; // func_8006AB68(0x300, trainerId, ...) file
    /* 0x28 */ s16 unk_28;
    /* 0x2A */ s16 unk_2A;
    /* 0x2C */ s16 unk_2C;
    /* 0x2E */ s16 unk_2E;    // B leaves the menu
} CastleMenuEntry; // size = 0x30

// One castle menu (ROM data D_82508684, D_825086CC, D_82508714, 0x48 bytes each).
typedef struct CastleMenuConfig {
    /* 0x00 */ s32 bgm;
    /* 0x04 */ s32 sfx;
    /* 0x08 */ s16 unk_08;
    /* 0x0A */ s16 unk_0A;
    /* 0x0C */ s16 unk_0C;    // Z (0x10) opens menu 4
    /* 0x0E */ s16 mode;      // func_82500780's blink mode
    /* 0x10 */ s16 unk_10;
    /* 0x12 */ s16 unk_12;
    /* 0x14 */ s16 unk_14;
    /* 0x16 */ s16 unk_16;
    /* 0x18 */ s16 count;
    /* 0x1A */ s16 unk_1A;
    /* 0x1C */ CastleMenuEntry *entries;
    /* 0x20 */ s16 unk_20;
    /* 0x22 */ s16 unk_22;
    /* 0x24 */ u16 buttons;   // buttons that leave the menu to menu unk_26
    /* 0x26 */ s16 unk_26;
    /* 0x28 */ s32 nodeIds[7];
    /* 0x44 */ s16 uiScripts[2];
} CastleMenuConfig; // size = 0x48

// Per-entry runtime record (D_82508D10[10], 0x3C bytes on the N64).
typedef struct CastleSlot {
    /* 0x00 */ s16 visible;
    /* 0x02 */ s16 enabled;
    /* 0x04 */ UiNode *lcNode;   // entry nodeLC
    /* 0x08 */ UiNode *wiNode;   // entry nodeWI
    /* 0x0C */ u8 *trainerData;  // BinArchive_GetFile file: count byte, then 0x98-byte records from offset 4
    /* 0x10 */ Vec2s yPos;       // func_82500BC0 node (nodeY) position
    /* 0x14 */ Vec2s nodePos[2]; // func_82500780 positions (nodeL, nodeL2)
    /* 0x1C */ void *images[8];  // ResourceManager_LoadTrainerImage image of each record
} CastleSlot;

// Image of the last trainerData record (N64: ((s32 *)(slot + 0x18))[count]). PORT: with no records the N64 read
// nodePos[1] as a word; NULL here.
static inline void *CastleSlot_LastImage(CastleSlot *slot) {
    s32 n = slot->trainerData != NULL ? slot->trainerData[0] : 0;
    return n == 0 ? NULL : slot->images[n - 1];
}

// D_82508D00..D_82508D0F. func_82504BA0's selection screen uses the same record through D_825087F0.
typedef struct Fragment21SelectionState {
    /* 0x00 */ void *image;     // ResourceManager_LoadImage background
    /* 0x04 */ UiNode *uiTree;  // UiScript_Build tree
    /* 0x08 */ void *archive;   // BinArchive_Open(RomTable_GetArchiveAddress(0xB))
    /* 0x0C */ s16 cursor_index;
    /* 0x0E */ s16 result_index; // D_82508D0E: -1 back, -2 exit, else the chosen entry id - 1
} Fragment21SelectionState;

// D_82508F88: the fade/frame record of the selected entry's window.
typedef struct Fragment21Fade {
    /* 0x00 */ u16 id;
    /* 0x02 */ u16 flags;
    /* 0x04 */ s16 mode;      // D_82508F8C: 1 func_82501814, 2 func_82501CDC, 3 func_82501D18
    /* 0x06 */ s16 timer;
    /* 0x08 */ s16 state;
    /* 0x0A */ s16 unk_0A;    // D_82508F92
    /* 0x0C */ s16 alpha;     // D_82508F94
    /* 0x0E */ s16 width;     // D_82508F96
    /* 0x10 */ s16 height;    // D_82508F98
    /* 0x14 */ UiNode *trees[2];   // D_82508F9C: UiScript_Build of config->uiScripts[i]
    /* 0x1C */ UiNode *clNodes[2]; // D_82508FA4: 'r_cl'
    /* 0x24 */ UiNode *rgNodes[2]; // D_82508FAC: 'r_rg'
    /* 0x2C */ Vec2s windPos[2];   // D_82508FB4: 'wind' panel
    /* 0x34 */ s16 windWidth[2];
    /* 0x38 */ s16 windHeight[2];
    /* 0x3C */ s16 fillWidth[2];
    /* 0x40 */ s16 fillHeight[2];
} Fragment21Fade;

// D_82508F68 (0x7C bytes on the N64, cleared by func_82502854).
typedef struct CastleState {
    /* 0x00 */ s16 menuKind;   // func_82502EBC arg0: 1 D_82508684, 2 D_825086CC, 3 D_82508714
    /* 0x02 */ s16 cursor;     // D_82508F6A
    /* 0x04 */ s16 unk_04;     // D_82508F6C
    /* 0x06 */ s16 unk_06;     // D_82508F6E: input enabled
    /* 0x08 */ s16 paused;     // D_82508F70
    /* 0x0A */ s16 nextMenu;   // D_82508F72
    /* 0x0C */ s16 entryCount; // D_82508F74
    /* 0x0E */ s16 unk_0E;     // D_82508F76
    /* 0x10 */ s16 unk_10;     // D_82508F78
    /* 0x12 */ s16 waitTimer;  // D_82508F7A
    /* 0x14 */ s16 blinkCount; // D_82508F7C
    /* 0x16 */ s16 unk_16;     // D_82508F7E
    /* 0x18 */ UiNode *bgColorNode;     // D_82508F80: 'bg_c'
    /* 0x1C */ CastleMenuConfig *config; // D_82508F84
    /* 0x20 */ Fragment21Fade fade;      // D_82508F88
    /* 0x64 */ unk_func_80055EF0 save;   // D_82508FCC: unk_00 menu 1, unk_02 menu 3, pad_04 menu 2 clear bits
} CastleState;

// The N64 code reads and sets the byte at save.unk_0C (round record +0xC, the Back Up Editor's GYMLEADER-DEMO row).
// PORT: a byte access: the word's high byte (>> 24) is +0xF on the host, which the save and the editor never set.
#define CASTLE_SAVE_FLAGS(st) (((u8 *)(st)->save.unk_0C)[0])
#define CASTLE_SAVE_FLAGS_SET(st, mask) (((u8 *)(st)->save.unk_0C)[0] |= (u8)(mask))
#define CASTLE_SAVE_MENU2_FLAGS(st) (*(u16 *)(st)->save.pad_04)

extern Fragment21SelectionState gCastleScreen; // D_82508D00
extern CastleSlot gCastleSlots[10];            // D_82508D10
extern CastleState gCastle;                    // D_82508F68
extern InitCAE0 *D_82508680;                   // the fragment's argument (BattleSetup_CreateGymLeaderCastleArgs)
extern Fragment21SelectionState *D_825087F0;
extern CastleMenuConfig D_82508684;
extern CastleMenuConfig D_825086CC;
extern CastleMenuConfig D_82508714;

// One trainerData record.
typedef struct { u8 pad[3]; u8 id; u8 rest[0x94]; } MsgEntry;

typedef struct { u8 count; u8 pad[3]; MsgEntry e[8]; } MsgTable;

typedef struct {
    u16 width;
    u16 height;
} Fragment21TextureHeader;

typedef struct {
    /* 0x00 */ s16 state;
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ s16 unk_04;
    /* 0x06 */ u16 flags;
    /* 0x08 */ s16 unk_08;
    /* 0x0A */ s16 primary_record_count;
    /* 0x0C */ s16 secondary_record_count;
    /* 0x0E */ s16 unk_0E;
    /* 0x10 */ s16 unk_10;
    /* 0x12 */ s16 unk_12;
} Fragment21Header;

// A drawn window record (0x64 bytes on the N64; the image words are host pointers here).
typedef struct Fragment21PoolNode {
    /* 0x00 */ s16 kind;
    /* 0x02 */ s16 id;
    /* 0x04 */ s16 variant;
    /* 0x06 */ s16 unk_06;
    /* 0x08 */ s16 phase;
    /* 0x0A */ s16 unk_0A; // draw order
    /* 0x0C */ s16 timer;
    /* 0x0E */ s16 frame;
    /* 0x10 */ s16 offset_x, offset_y;
    /* 0x14 */ s16 transition_offset_x, transition_offset_y;
    /* 0x18 */ s16 x, y;
    /* 0x1C */ s16 start_x, start_y;
    /* 0x20 */ s16 target_x, target_y;
    /* 0x24 */ s16 width, height;
    /* 0x28 */ s16 opacity;
    /* 0x2A */ s16 unk_2A, unk_2C, unk_2E, unk_30, unk_32;
    /* 0x34 */ void *image;
    /* 0x38 */ void *images[4];
    /* 0x48 */ u8 color[4];
    /* 0x4C */ s16 start_width, target_width;
    /* 0x50 */ u8 start_color[4];
    /* 0x54 */ u8 target_color[4];
    /* 0x58 */ s16 unk_58, unk_5A, unk_5C, unk_5E;
    /* 0x60 */ void *next_image;
} Fragment21PoolNode;

typedef struct F21TextOffsets {
    s16 x0, y0, x1, y1;
} F21TextOffsets;

// D_82508FF0 (0x68C bytes on the N64). Everything before the records keeps its N64 layout.
typedef struct Fragment21Context {
    /* 0x00 */ Fragment21Header header;   // D_82508FF0
    /* 0x14 */ s16 textArchive;           // D_82509004: func_82507B6C arg0
    /* 0x16 */ s16 textEntry;             // D_82509006: func_82507B6C arg1
    /* 0x18 */ Vec2s recordPos;           // D_82509008
    /* 0x1C */ F21TextOffsets textOffsets; // D_8250900C
    /* 0x24 */ Vec2s imageOffset;         // D_82509014
    /* 0x28 */ s16 scissor[4];            // D_82509018: x, y, width, height
    /* 0x30 */ s16 unk_30;                // D_82509020
    /* 0x32 */ s16 unk_32;                // D_82509022
    /* 0x34 */ Vec2s pos34;               // D_82509024
    /* 0x38 */ Vec2s textPos;             // D_82509028
    /* 0x3C */ s16 image_positions[4][2]; // D_8250902C
    /* 0x4C */ Fragment21PoolNode nodes[16];
} Fragment21Context;

extern Fragment21Context D_82508FF0;

// D_82509680: the cellular wipe (0x12C8 bytes on the N64).
typedef struct CellularTransition {
    /* 0x00 */ s16 state;
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ u16 flags;
    /* 0x06 */ u16 steps;
    /* 0x08 */ u8 cells[4800]; // 160 x 120 two-bit cells
} CellularTransition;

extern CellularTransition D_82509680;

/* Function prototypes */
s32 func_82500020(s32 event, UiNode *node);
s32 func_82500064(s32 event, UiNode *node);
s32 func_8250008C(s32 event, UiNode *node);
s32 func_82500120(s32 event, UiNode *node);
s32 func_825001B4(s32 event, UiNode *node);
s32 func_825001F8(s32 event, UiNode *node);
s32 func_82500780(s32 event, UiNode *node);
f32 func_825003DC(u32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 *arg5);
void func_825004A4(s32 arg0, s32 arg1, u16 *arg2, f32 arg3, u8 *arg4, u8 *arg5, s32 arg6);
s32 func_82500BC0(s32 event, UiNode *node);
s32 func_82500CF0(s32 event, UiNode *node);
s32 func_82500D24(s32 event, UiNode *node);
s32 func_82500D68(s32 event, UiNode *node);
s32 func_82501034(s32 event, UiNode *node);
s32 func_825010F8(s32 event, UiNode *node);
s32 func_82501244(s32 event, UiNode *node);
void func_825012B4(void);
void func_82501754(Fragment21Fade *fade);
void func_82501814(Fragment21Fade *fade);
void func_82501CDC(Fragment21Fade *fade);
void func_82501D18(Fragment21Fade *fade);
void func_8250202C(void);
s32 func_82502104(void);
s32 func_82502114(void);
s32 func_82502404(s16 *arg0, s16 *arg1, s32 arg2, u16 arg3, u8 arg4, s32 arg5, s32 arg6);
void func_82502528(void);
void func_82502634(s32 arg0, u16 arg1, u8 arg2, UiNode *arg3, CastleMenuEntry *arg4, s32 arg5);
s16 func_82502924(u8 *arg0);
void func_82502960(void);
void func_82503748(void);
void func_82503840(void);
void func_825038A4(CastleSlot *arg0);
s32 func_82503988(void);
s32 func_82503E50(void);
s32 func_82503E98(void);
s32 func_82503EC8(void);
s32 func_82503EF8(void);
s32 func_825043AC(s32 arg0, s32 arg1);
void func_825044D0(void);
void func_82504524(void);
s32 func_825045EC(void);
s32 func_82504628(s32 arg0, InitCAE0 *arg1);
void func_82504810(void);
void func_8250498C(void);
s32 Fragment21_UpdateSelectionInput(void);
void func_82504D40(Fragment21PoolNode *arg0, Vec2s *arg1);
void func_82504D94(Fragment21PoolNode *arg0, s32 arg1);
void func_82504E38(void *arg0, Fragment21PoolNode *arg1);
void func_82504FB4(void *arg0, Fragment21PoolNode *arg1);
void func_825050EC(void *arg0, Fragment21PoolNode *arg1);
void func_825052A0(void *arg0, Fragment21PoolNode *arg1);
void Fragment21_DrawTexturedBorder(s32 x, s32 y, s32 width, s32 height);
void func_8250610C(Fragment21PoolNode *arg0);
void func_825064A4(Fragment21PoolNode *arg0);
void func_8250684C(void);
Fragment21PoolNode *Fragment21_FindFreeRecord(void);
void func_825069F0(Vec2s *arg0, s32 arg1, s32 arg2, Vec2s *arg3, Vec2s *arg4, Vec2s *arg5, Vec2s *arg6, Vec2s *arg7);
void func_82506AA4(s16 *arg0, s32 arg1, s32 arg2);
void func_82507000(s16 *arg0);
void Fragment21_UpdateLayoutTransition(Fragment21Context *context);
void func_82507250(Fragment21Context *arg0);
void Fragment21_UpdateCloseTransition(Fragment21Context *context);
void Fragment21_UpdateContextAndRecords(void);
void func_82507B18(void);
s32 func_82507B58(void);
s32 func_82507BBC(void);
void func_82507BD0(void);
void func_82507BFC(void);
void func_82507C48(void);
void Fragment21_RequestClose(void);
void func_82507D90(void);
void CellularTransition_SeedCells(CellularTransition *arg0);
s32 CellularTransition_FindEmptyNeighbors(s32 *arg0, u8 *arg1, s32 arg2, s16 *arg3);
void func_82508014(CellularTransition *arg0);
void func_82508268(void);
void func_825082C8(CellularTransition *arg0);
void CellularTransition_Draw(void);
s32 func_82508670(void);
s32 func_825085E4(void);
s32 func_82508620(void);
void func_82507AF4(void);
void func_82507B6C(s16 arg0, s16 arg1);
void func_82500EF4(s32 x, s32 y, void *tex, u8 *env, u8 *prim);
void func_82505A64(Fragment21PoolNode *arg0, s32 arg1, s32 arg2);
void func_82506BEC(s32 arg0, s32 arg1, s16 arg2, s16 arg3, void *arg4);
void Fragment21_SetRecordDefaults(Vec2s *arg0, s32 arg1, s32 arg2, s32 arg3, Vec2s *arg4, Vec2s *arg5, Vec2s *arg6, s32 arg7, s32 arg8);
void Fragment21_CreateType1Record(s32 arg0, u8 *arg1, s16 arg2, s16 arg3, void *arg4);
void Fragment21_CreateType1RecordWithValues(s32 arg0, u8 *arg1, s16 arg2, void *arg3, void *arg4, void *arg5, void *arg6);
s16 func_825028E8(u8 *arg0);
s32 func_82503DDC(void);
s32 func_82504B04(s32 arg0);


s32 func_82501490(s32 mode, s32 kind, CastleMenuEntry *entry, u8 flags, s32 counter);
void func_825015D8(u16 arg0);
void func_825020A8(void);
void func_82502120(u8 *prim, u8 *env, s32 arg2, s32 arg3, s32 arg4);
void func_82502854(s32 arg0);
s32 func_82502DDC(CastleMenuEntry *arg0, s32 arg1, u16 arg2);
s32 func_82502E20(CastleMenuEntry *arg0, s32 arg1, s32 arg2);
s32 func_82502E60(s32 arg0, s32 arg1, s32 arg2, CastleSlot *arg3, u16 arg4);
void func_82502EBC(s32 arg0, s32 arg1);
void func_82503750(void);
s32 func_82503954(s32 arg0);
s32 func_82503F28(s32 arg0, s32 arg1);
void func_8250483C(void);
s32 func_82504BA0(Fragment21SelectionState *arg0, s32 arg1);
void func_82504C50(Fragment21PoolNode *arg0, s32 arg1);
void func_82504CC8(Fragment21PoolNode *arg0, s32 arg1);
void func_82505420(Fragment21PoolNode *arg0);
Fragment21PoolNode *Fragment21_FindRecord(s32 kind, s32 id);
void func_82506FB8(s32 arg0);
void func_8250771C(void);
s32 func_82507CF4(void);
s32 Fragment21_SetRecordColorTransition(s32 record_id, u8 *target_color, s16 arg2, s16 arg3, s16 arg4, s16 arg5, void *arg6);
s32 func_8250865C(void);


#endif // _FRAGMENT21_H_
