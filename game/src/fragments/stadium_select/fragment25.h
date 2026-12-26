#ifndef _FRAGMENT25_H_
#define _FRAGMENT25_H_

#include "global.h"

#include "4EE50.h" // PORT: UiNode for the typed node accesses
#include "controller.h"

// White City (fragment25): the hub map whose ring of three sparkles circles the selected building, and whose
// buttons lead to the Stadium, Gym Leader Castle, Free Battle and the other modes. fragment25_main runs it and
// returns the chosen record's `result`.
//
// PORT: the structs below are typed from the decomp's raw-offset accesses (the N64 offsets are the comments). Those
// holding pointers (the state, the menu, the ring set) are host structs: their fields after the first pointer move.

// One trail point ring of a sparkle (func_82101B94, 0x2C bytes): its heading, the last four positions and which of
// them is the head.
typedef struct WhiteCitySparkle {
    /* 0x00 */ f32 angle;
    /* 0x04 */ Vec2f trail[4];
    /* 0x24 */ u32 head; // index of the newest trail point
    /* 0x28 */ f32 turnRate;
} WhiteCitySparkle; // size = 0x2C

// The three sparkles that chase the selected building (func_82101E70, 0xA0 bytes on the N64).
typedef struct WhiteCitySparkles {
    /* 0x00 */ WhiteCitySparkle sparkles[3];
    /* 0x84 */ WhiteCitySparkle *order[3]; // the sparkles, sorted by distance to the target (func_821020B0)
    /* 0x90 */ f32 unk_90;
    /* 0x94 */ f32 spacing; // angle between trail points, and the speed step
    /* 0x98 */ f32 unk_98;
    /* 0x9C */ f32 unk_9C;
} WhiteCitySparkles;

// One map button in the fragment's data (0x34 bytes, big-endian; the lifter swaps it through D_82103D70's type). A
// list ends with a record whose imageId is 0.
typedef struct WhiteCityButtonRecord {
    /* 0x00 */ s32 imageId;     // the button's UiImageNode id in the layout (four characters)
    /* 0x04 */ s32 labelId;     // its UiTextNode id
    /* 0x08 */ s32 result;      // what fragment25_main returns when the button is chosen (8 = no fade-out sound)
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s32 nameEntry;   // archive 0x1C entry of the button's name
    /* 0x14 */ s32 infoEntry;   // archive 0x1C entry of its description
    /* 0x18 */ u16 imageArchive; // the button's image while it is on the map
    /* 0x1A */ u16 imageEntry;
    /* 0x1C */ s32 neighborIds[4]; // imageId of the button reached with each of D_82104104's buttons, or 0
    /* 0x2C */ f32 targetX;     // where the sparkles circle, as a fraction of the image: -1 left .. 1 right
    /* 0x30 */ f32 targetY;
} WhiteCityButtonRecord; // size = 0x34

typedef struct WhiteCityButton WhiteCityButton;
// A button on screen (func_82101728, 0x20 bytes on the N64).
struct WhiteCityButton {
    /* 0x00 */ UiImageNode *image;
    /* 0x04 */ UiTextNode *label;
    /* 0x08 */ WhiteCityButtonRecord *record;
    /* 0x0C */ WhiteCityButton *neighbors[4];
    /* 0x1C */ u16 layoutImageEntry; // the image entry the layout gave the node
};

// The map's buttons (func_82101728, 0xC bytes on the N64).
typedef struct WhiteCityMenu {
    /* 0x00 */ WhiteCityButton *buttons;
    /* 0x04 */ WhiteCityButton *current;
    /* 0x08 */ s32 count;
} WhiteCityMenu;

// Save-data options the map reads and writes back (func_82100658 loads them, func_82100A40 saves them on change).
typedef struct WhiteCityOptions {
    /* 0x00 */ u8 unk_00; // unlock cutscene level reached (0..2)
    /* 0x01 */ u8 unk_01;
    /* 0x02 */ u8 unk_02[16];
    /* 0x12 */ u8 unk_12;
    /* 0x13 */ u8 unk_13;
    /* 0x14 */ u8 unk_14[14];
    /* 0x22 */ u16 unk_22;
    /* 0x24 */ u8 unk_24[12];
} WhiteCityOptions; // size = 0x30

// The map's state (D_82104170, 0xA0 bytes on the N64).
typedef struct WhiteCityState {
    /* 0x00 */ WhiteCitySparkles *sparkles;
    /* 0x04 */ s32 result; // D_82104174: fragment25_main's return value
    /* 0x08 */ f32 zoom;
    /* 0x0C */ u8 *background;  // ResourceManager_LoadImage
    /* 0x10 */ void *layout;    // the UI script (UiScript_Load)
    /* 0x14 */ UiNode *root;
    /* 0x18 */ UiTextNode *info; // D_82104188: the 'wi_c' window
    /* 0x1C */ WhiteCityMenu *menu; // D_8210418C
    /* 0x20 */ s32 unk_20;
    /* 0x24 */ s32 phase; // 0 fading in, 1 choosing, 2 fading out, 3 done
    /* 0x28 */ s32 unk_28;
    /* 0x2C */ s32 unk_2C;
    /* 0x30 */ s32 unk_30;
    /* 0x34 */ s32 unk_34;
    /* 0x38 */ s32 unk_38;
    /* 0x3C */ u8 unk_3C; // unlock cutscene to play (1 or 2)
    /* 0x3D */ u8 unk_3D; // unlock banner timer
    /* 0x3E */ u8 pad_3E[2];
    /* 0x40 */ WhiteCityOptions saved;
    /* 0x70 */ WhiteCityOptions options;
} WhiteCityState;

/* Function prototypes */
void func_82100020(s32 x, s32 y, s32 width, s32 height, u8 *prim, u8 *env);
void func_82100214(s32 x, s32 y, s32 width, s32 height);
s32 func_82100514(s32 arg0, UiNode *arg1, UiTextNode *arg2);
void func_82100658(WhiteCityOptions *arg0);
void func_821006AC(UiNode *arg0, s32 arg1);
s32 func_82100764(f32 arg0);
s32 func_821008BC(WhiteCityState *state);
void func_82100A40(WhiteCityState *arg0);
s32 func_82100AEC(s32 a, UiNode *p);
s32 func_82100B2C(s32 a, UiNode *p);
s32 func_82100B6C(s32 arg0, UiNode *arg1);
s32 func_82100C14(s32 arg0, UiNode *arg1);
void func_82100C50(WhiteCityState *arg0, s32 arg1);
s32 func_82100CD8(WhiteCityState *arg0);
void func_82100D20(WhiteCityState *arg0);
s32 func_82100D9C(WhiteCityState *arg0);
void func_82100F68(WhiteCityState *arg0);
void func_82101040(WhiteCityState *arg0);
void func_82101094(WhiteCityState *arg0, s32 arg1, s32 arg2);
void func_82101420(WhiteCityState *arg0);
void func_8210144C(WhiteCityState *arg0, s32 arg1);
void func_82101648(WhiteCityState *arg0);
s32 fragment25_main(s32 arg0, s32 arg1);
s32 func_821016F0(WhiteCityButtonRecord *arg0);
WhiteCityMenu *func_82101728(void *arg0, s32 arg1, WhiteCityButtonRecord *arg2, UiNode *arg3, s32 arg4);
WhiteCityButton *func_821019AC(WhiteCityMenu *arg0, ControllerState *arg1);
void func_82101A30(WhiteCityMenu *arg0);
f32 func_82101AB4(WhiteCityButton *arg0);
f32 func_82101AFC(WhiteCityButton *arg0);
f32 func_82101B44(WhiteCityButton *arg0);
Vec2f *func_82101B80(WhiteCitySparkle *arg0);
WhiteCitySparkle *func_82101B94(void *arg0, WhiteCitySparkle *arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7);
void func_82101CB4(WhiteCitySparkle *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5);
void func_82101D88(WhiteCitySparkles *arg0, f32 arg1, f32 arg2, f32 arg3);
WhiteCitySparkles *func_82101E70(void *arg0, WhiteCitySparkles *arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6,
                                 f32 arg7, f32 arg8, f32 arg9);
void func_82101FB4(WhiteCitySparkle *arg0, f32 *arg1, f32 arg2);
void func_821020B0(WhiteCitySparkle **list, f32 *target);
s32 func_82102190(WhiteCitySparkles *arg0, f32 arg1, f32 arg2, f32 arg3);
void func_821023F4(WhiteCitySparkles *arg0);
void func_82102444(WhiteCitySparkle *arg0, s32 arg1);
f32 func_821028E0(f32 arg0, f32 arg1);
void func_82102B80(f32 *arg0, f32 arg1, f32 arg2);
void func_82102B94(f32 *arg0, f32 arg1, f32 arg2);
void func_82102BE8(f32 *arg0, f32 *arg1);
void func_82102C0C(f32 *arg0, const f32 *arg1);
void func_82102C30(u8 *arg0, u8 *arg1, u8 *arg2);
void func_82102C54(f32 *arg0, const f32 *arg1, const f32 *arg2);
f32 func_82102C78(f32 *arg0);
f32 func_82102C98(f32 *arg0);
f32 func_82102CB4(u8 *arg0, u8 *arg1);
f32 func_82102CE4(f32 *arg0, f32 *arg1);
f32 func_82102D10(f32 *arg0);
void func_82102D34(f32 *arg0);
void func_82102DB8(Vec2f *arg0, Vec2f *arg1, f32 arg2);

// PORT: the map's state is C-owned (host layout); the lifter maps D_82104170 to it.
extern WhiteCityState D_82104170;
// The button lists, by unk_28 * 4 + unk_34 * 2 + unk_2C (lifted as host pointers to swapped records).
extern WhiteCityButtonRecord *D_82103D70[9];

#endif // _FRAGMENT25_H_
