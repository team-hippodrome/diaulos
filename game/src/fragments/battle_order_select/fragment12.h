#ifndef _FRAGMENT12_H_
#define _FRAGMENT12_H_

#include "global.h"
#include "6AA80.h"
#include "fragments/menu_widget_library/fragment11.h"

typedef struct Fragment12Row {
    /* 0x000 */ f32 values[0x80];
    /* 0x200 */ f32 unk_200;
    /* 0x204 */ f32 unk_204;
    /* 0x208 */ s16 unk_208;
    /* 0x20A */ u8 unk_20A;
    /* 0x20B */ u8 unk_20B;
    /* 0x20C */ s32 unk_20C;
} Fragment12Row; // size = 0x210

typedef struct Fragment12Slot {
    /* 0x00 */ f32 unk_00;
    /* 0x04 */ f32 unk_04;
    /* 0x08 */ s16 unk_08;
} Fragment12Slot; // size = 0xC

typedef struct Fragment12Rows {
    /* 0x000 */ Fragment12Row rows[6];
    /* 0xC60 */ Fragment12Slot slots[6];
    /* 0xCA8 */ f32 unk_CA8;
    /* 0xCAC */ f32 unk_CAC;
    /* 0xCB0 */ s8 unk_CB0;
} Fragment12Rows;

// PORT: the team order screen's state (D_81407BB8) is host structs: the sides and selections point at each other,
// and each selection keeps its trainer image, so nothing past the first pointer keeps its N64 offset. The N64 offsets
// and sizes are in the comments; only the pointer-free records (Fragment12Rows, Fragment12ChoicePanel and the head of
// Fragment12Selection) keep them on the host as well.
typedef unk_D_8009DF70_58 Fragment12SelectionEntry; // one 0x58-byte Pokemon record (unk_D_8009DF70_28.unk_000)

// The two-row "OK? / Cancel" style prompt below a selection panel (func_81403FDC..func_814046C4): 0x18 bytes.
typedef struct Fragment12ChoicePanel {
    /* 0x00 */ s32 value;       // the number Fragment12_DrawValueMessagePanel shows (kinds 3 and 4)
    /* 0x04 */ f32 transition;  // 0..16 frames of the open/close animation
    /* 0x08 */ f32 cursorPhase; // func_81608918's cursor animation
    /* 0x0C */ u8 state;        // 0 closed, 1 opening, 2 open, 3 closing, 4 closed with a result
    /* 0x0D */ u8 layout;       // the selection's position (D_81407968's third index)
    /* 0x0E */ s8 kind;         // which panel: 0 choice, 1 compact choice, 2 message, 3/4 value message; -1 none
    /* 0x0F */ s8 controller;   // the controller that answers it, -1 for the CPU
    /* 0x10 */ s8 cursor;       // the highlighted row; -2 cancelled
    /* 0x11 */ s8 countdown;    // CPU answer delay (func_814028F0)
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ s32 compact;     // D_81407968's first index
} Fragment12ChoicePanel; // size = 0x18

struct Fragment12Side;

// One player's pick of the Pokemon that go into battle (func_81404A08): 0x4D68 bytes on the N64.
typedef struct Fragment12Selection {
    /* 0x0000 */ f32 transition;         // 0..16 frames of the panel animation
    /* 0x0004 */ u16 timer;              // level-sum limit (BattleRules.levelSumLimit, 600 when none)
    /* 0x0006 */ u8 state;               // func_81405514's handler
    /* 0x0007 */ u8 player;              // the player number (colours, func_81602D70)
    /* 0x0008 */ s8 controller;          // -1 for the CPU
    /* 0x0009 */ s8 position;            // the panel's screen corner (0..3)
    /* 0x000A */ s8 order[6];            // the picked entries, -1 empty
    /* 0x0010 */ s8 cursor;              // the entry whose details are shown, -1 none
    /* 0x0011 */ s8 countdown;           // CPU pick delay (func_814028F0)
    /* 0x0012 */ s8 count;               // how many to pick
    /* 0x0013 */ u8 pad13;
    /* 0x0014 */ s32 showDetails;        // the image and label panels are drawn
    /* 0x0018 */ s32 detailsHeld;        // Z held: show the details panel
    /* 0x001C */ s32 unk_1C;
    /* 0x0020 */ s32 unk_20;             // set by controller button 0x1000 when unk_1C: ends the screen
    /* 0x0024 */ Fragment12ChoicePanel panel;
    /* 0x003C */ struct Fragment12Side *side;
    /* 0x0040 */ u8 icons[6][0xC80];     // 40x40 RGBA16 icons (Icon_LoadForPokemon)
    /* 0x4B40 */ Fragment12SelectionEntry entries[6];
    /* 0x4D50 */ char name[0xC];
    /* 0x4D5C */ u8 *trainerImage;       // a 0x2008-byte texture in Fragment12State.trainerImages, or NULL
    /* 0x4D60 */ s32 unk_4D60;           // nonzero: no controller reads
    /* 0x4D64 */ u8 pad4D64[4];
} Fragment12Selection; // size = 0x4D68 on the N64

// One side of the battle (the left/right animated column): 0xCC8 bytes on the N64.
typedef struct Fragment12Side {
    /* 0x000 */ Fragment12Selection *selections[2];
    /* 0x008 */ Fragment12Rows rows;
    /* 0xCBC */ f32 transition;  // 0..16 frames of the slide-in
    /* 0xCC0 */ u8 phase;        // 0 hidden, 1 sliding in, 2 shown, 3 sliding out
    /* 0xCC1 */ u8 padCC1;
    /* 0xCC2 */ u8 count;        // sum of the selections' counts
    /* 0xCC3 */ u8 padCC3;
    /* 0xCC4 */ s32 orientation; // 0 top, 1 bottom
} Fragment12Side; // size = 0xCC8 on the N64

// D_81407BB8: 0x18F60 bytes on the N64.
typedef struct Fragment12State {
    /* 0x00000 */ Fragment12Side sides[2];
    /* 0x01990 */ Fragment12Selection selections[4];
    /* 0x14F30 */ unk_D_8009DF70_28 *setup;
    /* 0x14F34 */ u8 pad14F34[4];
    /* 0x14F38 */ u8 trainerImages[2][0x2008]; // ResourceManager_LoadTrainerImage
    /* 0x18F48 */ s32 active[4];
    /* 0x18F58 */ s32 finished;
    /* 0x18F5C */ s32 activated;
} Fragment12State;

extern Fragment12State D_81407BB8; // PORT: C-owned (fragment12_E7C00.c)

/* Function prototypes */
void func_81400124(void);
void func_814002E8(void);
void *func_81400398(unk_D_8009DF70_28 *arg0);
s32 fragment12_main(s32 arg0, void *arg1);
void func_814005B0(void);
void Fragment12_DrawChoicePanel(s32 x, s32 y, s32 width, s32 height, f32 transition, s32 translucent, s32 selected_row, f32 *cursor_phase);
void Fragment12_DrawCompactChoicePanel(s32 x, s32 y, s32 width, s32 height, f32 transition, s32 translucent, s32 selected_row, f32 *cursor_phase);
void Fragment12_DrawMessagePanel(s32 x, s32 y, s32 width, s32 height, f32 transition, s32 translucent);
void Fragment12_DrawValueMessagePanel(s32 x, s32 y, s32 width, s32 height, s32 value, f32 transition, s32 translucent);
void Fragment12_DrawCompactValueMessagePanel(s32 x, s32 y, s32 width, s32 height, s32 value, f32 transition, s32 translucent);
void func_81401178(s32 arg0);
void func_81401394(void);
void func_81401404(s32 arg0, s32 arg1, f32 arg2);
void func_814014C8(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, u8 *arg6, u8 *arg7);
void func_8140225C(s32 x, s32 y, s32 mode, u8 type);
s32 func_814028F0(void);
void func_81402930(void *arg0, f32 arg1, s32 arg2, s32 arg3);
void func_81402978(void *arg0, f32 arg1, s32 arg2);
void Fragment12_RankActiveRows(Fragment12Row **output, Fragment12Row *rows, s32 sample_index);
void func_81402CD8(void *arg0, f32 arg1);
void func_81402D08(void *arg0);
void Fragment12_AssignActiveRowsToSlots(Fragment12Rows *state);
s32 func_81403710(Fragment12Side *arg0);
s32 Fragment12_GetInterpolatedPanelY(Fragment12Side *state);
void func_81403828(Fragment12Side *arg0, s16 *arg1);
void func_81403894(Fragment12Side *arg0, s32 arg1);
void func_814038D4(Fragment12Side *arg0, Fragment12Selection *arg1);
void func_81403918(Fragment12Side *arg0, s32 arg1, s32 arg2);
void func_81403A18(Fragment12Side *arg0);
s32 func_81403A64(Fragment12Side *arg0);
s32 func_81403A74(Fragment12Side *arg0);
s32 func_81403AE0(Fragment12Side *arg0);
s32 func_81403B18(Fragment12Side *arg0);
void func_81403CD0(Fragment12Side *arg0, void *arg1);
void func_81403E2C(Fragment12Side *arg0);
void func_81403E7C(Fragment12ChoicePanel *arg0, s16 *arg1);
struct ControllerState *func_81403FAC(Fragment12ChoicePanel *arg0);
void func_81403FDC(Fragment12ChoicePanel *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_81404030(Fragment12ChoicePanel *arg0);
s32 func_81404040(Fragment12ChoicePanel *arg0);
s32 func_814040D8(Fragment12ChoicePanel *arg0);
s32 func_81404334(Fragment12ChoicePanel *arg0);
void func_8140438C(Fragment12ChoicePanel *arg0, void *arg1);
void func_81404470(Fragment12ChoicePanel *arg0, void *arg1);
s32 func_8140463C(Fragment12ChoicePanel *arg0, s32 arg1, s32 arg2);
void func_814046C4(Fragment12ChoicePanel *arg0);
s32 func_81404700(Fragment12Selection *arg0);
void func_81404724(Fragment12Selection *arg0, s16 *out);
void Fragment12_GetInterpolatedPanelRect(Fragment12Selection *state, s16 *rect, s32 remap_mode);
struct ControllerState *func_814049CC(Fragment12Selection *arg0);
void func_81404BEC(Fragment12Selection *arg0);
s32 func_81404C2C(Fragment12Selection *arg0);
s32 func_81404C3C(Fragment12Selection *arg0);
s32 func_81404C94(Fragment12Selection *arg0);
s32 func_81404D00(Fragment12Selection *arg0);
s32 func_81404DE4(u16 arg0);
void func_81404DE4_padding(void);
s32 Fragment12_HandleSelectionInput(Fragment12Selection *state);
s32 func_814050EC(Fragment12Selection *state);
s32 func_81405208(Fragment12Selection *state);
s32 func_814052F4(Fragment12Selection *state);
void func_814053E4(Fragment12Selection *arg0, void *arg1, s32 arg2);
void func_81405514(Fragment12Selection *arg0, void *arg1);
void func_814057CC(s32 arg0, s32 arg1, u8 *arg2, u8 *arg3);
void Fragment12_DrawImageAndLabelPanels(Fragment12Selection *state, void *manager);
void Fragment12_DrawSelectionPanels(Fragment12Selection *state, void *manager);
void func_81406A30(Fragment12Selection *arg0);
s32 func_81406A74(Fragment12Selection *arg0);
s32 func_81406A9C(Fragment12Selection *arg0);
void func_814071C4(Fragment12State *arg0);
void func_81407310(Fragment12State *arg0);

void func_814029AC(void *arg0, f32 arg1);
void func_81403244(Fragment12Rows *arg0, s32 arg1, s32 arg2);
void func_81403400(void *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_81403938(Fragment12Side *arg0);
void func_81403B7C(Fragment12Side *arg0, void *arg1);
void func_814047C0(Fragment12Selection *arg0, s16 *out);
void func_81404A08(Fragment12Selection *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, Fragment12SelectionEntry *arg5, Fragment12Side *arg6, s32 arg7, s32 arg8, s32 arg9, char *arg10, u8 *arg11, s32 arg12);
s32 func_81404CA4(Fragment12Selection *arg0);
s32 func_81404D44(Fragment12Selection *arg0);
s32 func_81404DA0(Fragment12Selection *arg0, s32 arg1);
void func_814054CC(Fragment12Selection *arg0, void *arg1);
void func_81405CC4(Fragment12Selection *arg0, s32 arg1, s32 arg2);
void func_81406AAC(Fragment12State *arg0, unk_D_8009DF70_28 *arg1);
void func_81406EA8(Fragment12State *arg0);
void func_81406F44(Fragment12State *arg0, void *arg1);
void func_81407118(Fragment12State *arg0, void *arg1);
s32 func_81407258(Fragment12State *arg0);
void func_81400020(void *arg0);
void func_81400098(void *arg0);
void func_81400194(void);
s32 func_81400218(s32 arg0);
void func_814011B4(s32 arg0, s32 arg1, f32 arg2, f32 arg3);
void Fragment12_DrawUpperAnimatedPanel(s32 x, s32 y, u8 type_index, u8 *edge_color, u8 *fill_color, s32 ornament_count);
void Fragment12_DrawLowerAnimatedPanel(s32 x, s32 y, u8 type_index, u8 *edge_color, u8 *fill_color, s32 ornament_count);
void func_814024B4(s32 x, s32 y, s32 index);
void Fragment12_DrawScrollingFooter(s32 single_copy, s32 include_suffix);
s32 func_814028A0(s32 arg0);
#endif // _FRAGMENT12_H_
