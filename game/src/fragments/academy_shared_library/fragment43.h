#ifndef _FRAGMENT43_H_
#define _FRAGMENT43_H_

#include "global.h"
#include "4EE50.h" // PORT: UiNode / UiImageNode

// PORT: the Academy library works on the 2D UI nodes of 4EE50.h. The N64 code reached them (and the blocks below) by
// N64 offsets; here they are host structs, so a node's fields past 0x10 (next/prev/children/callback/userData and
// everything after) are only reached through UiNode / UiPanelNode / UiImageNode / UiTextNode.

// A menu line drawn by Fragment43_DrawTextEntries (0x20 bytes on the N64; arrays of these are game data).
typedef struct F43TextEntry {
    /* 0x00 */ s16 state; // 0 hidden, 1 shown, 2 selected
    /* 0x02 */ s16 x;
    /* 0x04 */ s16 y;
    /* 0x06 */ s16 unk_06;
    /* 0x08 */ s32 archive; // the text (Text_GetString), resolved into text by func_8AC01354
    /* 0x0C */ s32 entry;
    /* 0x10 */ const char *text;
    /* 0x14 */ s16 width;
    /* 0x16 */ u8 normal[4];
    /* 0x1A */ u8 selected[4];
    /* 0x1E */ u8 unk_1E[2];
} F43TextEntry; // size = 0x20 on the N64

// A node animated by func_8AC02564 (attached by func_8AC02770 and friends; 0x30 bytes on the N64, owned by the
// caller). The motion (kind) runs before every draw of the node.
typedef struct F43Widget F43Widget;
struct F43Widget {
    /* 0x00 */ UiNode *node;
    /* 0x04 */ s16 ready;  // 0 until the first draw
    /* 0x06 */ s16 startX; // absolute position at attach
    /* 0x08 */ s16 startY;
    /* 0x0A */ s16 nodeX;  // the node's own position at attach
    /* 0x0C */ s16 nodeY;
    /* 0x0E */ s16 x;      // absolute position this frame
    /* 0x10 */ s16 y;
    /* 0x12 */ s16 kind;
    /* 0x14 */ union {
        struct { s16 x, y; } pin;                         // 1: pinned to an absolute position
        struct { F43Widget *parent; s16 dx, dy; } follow;   // 2: offset from another widget
        // 3: a filled rectangle around another widget
        struct { F43Widget *parent; s16 dx, dy, left, top, right, bottom; u8 color[4]; } rect;
        // 4 (right/bottom are width/height), 7 and 8 (texture strips, 8 flipped): a textured rectangle
        struct { F43Widget *parent; s16 dx, dy, left, top, right, bottom; u8 prim[4]; u8 env[4]; u8 *texture; } strip;
        // 5: a clipped texture that sets the scissor for kind 9; func_8AC06A94 grows it (target/step)
        struct { F43Widget *parent; s16 target, step, dx, dy, left, top, right, bottom; u8 *texture; } clip;
        struct { s16 amplitude; u16 counter, step, mask; } wave; // 6: x swings by a sine
        struct { u8 prim[4]; u8 env[4]; u8 *texture; u16 mode; } image; // 10: an image drawn at x, y
    } u;
}; // size = 0x30 on the N64

// Two nodes drawing two textures side by side (func_8AC02C80 / 02FCC / 03334; 0x2C bytes on the N64).
typedef struct DualTexture43State {
    /* 0x00 */ UiNode *first;
    /* 0x04 */ UiNode *second_node;
    /* 0x08 */ s16 left, top, x, y;
    /* 0x10 */ u8 *image;
    /* 0x14 */ u8 *second;
    /* 0x18 */ s32 format, size, width, second_width, height;
} DualTexture43State; // size = 0x2C on the N64

// A panel that grows from a 90x14 box to its size (func_8AC04744); output is shown when it is done.
typedef struct Growth43State {
    /* 0x00 */ UiNode *output;
    /* 0x04 */ s16 x, y, width, height, finished;
} Growth43State; // size = 0xE on the N64

typedef struct Sprite43Tile {
    u8 *image;
    s16 x, y;
    s16 left, top;
    s16 dx, dy;
    s16 dleft, dtop;
    u8 primR, primG, primB, primA;
    u8 level;
    u8 envR, envG, envB, envA;
    u8 shiftS0, shiftT0;
    u8 shiftS1, shiftT1;
    u8 mode;
    u8 unk_22[2];
    s32 cms0, cmt0;
    s32 cms1, cmt1;
} Sprite43Tile;

typedef struct {
    /* 0x00 */ UiImageNode node; // copy of the bound image node (func_8AC05E40)
    u8 *tex;
    Gfx *dl;
    f32 scaleX;
    f32 scaleY;
    f32 x;
    f32 y;
    f32 x2;
    f32 y2;
    s16 width;
    s16 height;
    s16 format;
    s16 size;
    s16 sliceH;
    s16 flipX;
    s16 flipY;
    s16 nSlices;
    s16 rem;
    u8 unk_6A[2];
    u8 colR; u8 colG; u8 colB; u8 colA;
    s16 useDl;
    u8 unk_72[2];
    s32 reinit;
} F43_49A8State;

typedef struct MenuScrollState {
    /* 0x0 */ s16 scroll_y;
    /* 0x2 */ s16 first_row;
    /* 0x4 */ s16 direction;
    /* 0x6 */ s16 last_row;
    /* 0x8 */ s16 row_height;
    /* 0xA */ s16 visible_rows;
    /* 0xC */ s16 step;
} MenuScrollState;

typedef struct unk_D_8AC099C8 {
    void *unk_00;
    u8 unk_04;
} unk_D_8AC099C8;

typedef struct {
    s32 tag_before;
    u8 active_before;
    s32 tag_after;
    u8 active_after;
} Fragment43PoolPopMark;

typedef struct F43LookupFailure {
    s32 id;
    u8 unk_04;
} F43LookupFailure;

typedef struct {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 scale_x;
    /* 0x0C */ f32 scale_y;
    /* 0x10 */ f32 vel_x;
    /* 0x14 */ f32 vel_y;
} Particle_8AC075A8; // size = 0x18

typedef struct {
    u8 unk_00;
    u8 unk_01;
    u8 unk_02;
} unk_func_8AC07AF4_00C;

typedef struct {
    s16 state;
    s16 unk_02;
    s16 unk_04;
    s16 unk_06;
    s16 unk_08;
    u8 unk_0A[2];
    unk_func_8AC07AF4_00C unk_0C;
    unk_func_8AC07AF4_00C unk_0F;
    u8 unk_12[2];
    u16 *resource; // PORT: the texture (was s32)
    Particle_8AC075A8 particles[16];
} Entry_8AC07A8C;

/* Function prototypes */
void fragment43_main(void);
void Fragment43_CopyMenuColors(void);
void func_8AC0011C(u8 *bias);
s32 func_8AC00270(s32 arg0, UiNode *arg1);
void func_8AC002D8(s16 arg0, s16 arg1, u8 arg2);
s32 func_8AC00334(s16 arg0, s16 arg1);
s32 Fragment43_TryGrantCompletionReward(s16 arg0);
s32 func_8AC004E0(s16 arg0);
void func_8AC005D8(void);
void func_8AC006B8(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8AC006F4(void);
void func_8AC00738(void);
void func_8AC0077C(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8AC007B8(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8AC007FC(void);
void func_8AC0080C(s16 arg0);
void func_8AC00824(void);
void func_8AC00830(void);
s32 func_8AC00840(void);
s32 func_8AC008E4(void);
void func_8AC00908(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
void func_8AC00DE8(void);
void func_8AC00DF4(UiNode *arg0);
void func_8AC00F04(u8 *arg0);
s32 func_8AC00FAC(u8 arg0);
void func_8AC00FEC(void);
void func_8AC00FFC(s32 arg0);
void func_8AC01064(s32 arg0);
s32 func_8AC010D4(u8 *arg0, u16 arg1, u16 arg2);
void Fragment43_DrawDarkOverlayRect(s16 arg0, s16 arg1, s16 arg2, s16 arg3);
s16 func_8AC01354(F43TextEntry *arg0, s32 arg1);
s32 Fragment43_DrawTextEntries(s16 arg0, s16 arg1, F43TextEntry *arg2, s32 arg3, s16 arg4);
void func_8AC01574(s16 arg0, s16 arg1, F43TextEntry *arg2, s32 arg3, s16 arg4);
void func_8AC015B0(s16 arg0, s16 arg1, F43TextEntry *arg2, s32 arg3, s16 arg4);
void func_8AC01634(F43Widget *arg0);
void func_8AC01664(F43Widget *arg0);
void func_8AC016A8(F43Widget *arg0);
void Fragment43_DrawForwardTextureStrip(F43Widget *arg0);
void Fragment43_DrawReverseTextureStrip(F43Widget *arg0);
void func_8AC01B74(F43Widget *arg0);
void func_8AC01D88(F43Widget *arg0);
void func_8AC01F20(F43Widget *arg0);
void func_8AC01F8C(F43Widget *arg0);
void func_8AC0202C(F43Widget *arg0);
s32 func_8AC02564(s32 arg0, UiNode *arg1);
void func_8AC02770(UiNode *arg0, s32 arg1, F43Widget *arg2, s16 arg3);
void func_8AC027D0(UiNode *arg0, s32 arg1, F43Widget *arg2, u32 arg3);
void func_8AC02830(UiNode *arg0, s32 arg1, F43Widget *arg2, u32 arg3, u32 arg4);
s32 func_8AC02898(s32 arg0, UiNode *arg1);
s32 func_8AC02998(s32 arg0, UiNode *arg1);
s32 Fragment43_SecondaryTextureCallback(s32 arg0, UiNode *arg1);
void func_8AC02C80(UiNode *arg0, s32 arg1, s32 arg2, DualTexture43State *arg3);
s32 func_8AC02D04(s32 arg0, UiNode *arg1);
s32 Fragment43_DualTextureCallback(s32 arg0, UiNode *arg1);
void func_8AC02FCC(UiNode *arg0, s32 arg1, s32 arg2, DualTexture43State *arg3);
s32 func_8AC03050(s32 arg0, UiNode *arg1);
s32 Fragment43_ClippedTextureCallback(s32 arg0, UiNode *arg1);
void func_8AC03334(UiNode *arg0, s32 arg1, s32 arg2, DualTexture43State *arg3);
s32 func_8AC033B8(s32 arg0, UiNode *arg1);
s32 Fragment43_FillRectangleCallback(s32 arg0, UiNode *arg1);
s32 func_8AC03AFC(s32 arg0, UiNode *arg1);
s32 func_8AC03C28(s32 arg0, UiNode *arg1);
s32 func_8AC03C74(s16 arg0);
s32 func_8AC03D24(s32 arg0, UiNode *arg1);
void func_8AC03F64(s32 arg0, s32 arg1, s32 arg2, Color_RGBA8 color);
void func_8AC0405C(s32 arg0, s32 arg1, s32 arg2, Color_RGBA8 color);
void func_8AC04154(s32 arg0, s32 arg1, s32 arg2, s32 arg3, Color_RGBA8 color);
void func_8AC043A8(s32 arg0, s32 arg1, s32 arg2);
void func_8AC043E0(s32 arg0, s32 arg1, s32 arg2);
void func_8AC04418(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_8AC0444C(s32 arg0, UiNode *arg1);
s32 func_8AC044DC(s32 arg0, UiNode *arg1);
s32 func_8AC0456C(s32 arg0, UiNode *arg1);
s32 func_8AC04604(s32 arg0, UiNode *arg1);
void func_8AC04744(Growth43State *arg0, UiNode *arg1, s32 arg2, s32 arg3);
s32 Fragment43_GrowthRectCallback(s32 arg0, UiNode *arg1);
s32 func_8AC049A8(s32 arg0, UiNode *arg1);
void func_8AC05E40(void *page, s32 id, F43_49A8State *state);
void func_8AC05ED4(void *page, s32 id, F43_49A8State *state);
void func_8AC05F00(F43_49A8State *state);
void func_8AC05F38(F43_49A8State *arg0);
void func_8AC0602C(F43_49A8State *arg0, u16 arg1, s32 arg2);
void func_8AC060E4(F43_49A8State *arg0, u16 arg1, s32 arg2);
void func_8AC0619C(F43_49A8State *arg0, u16 arg1);
void func_8AC06220(F43_49A8State *arg0, u16 arg1);
void func_8AC062A4(F43_49A8State *arg0, u16 arg1);
void func_8AC06328(F43_49A8State *arg0, u16 arg1);
void func_8AC063AC(F43_49A8State *arg0, u16 arg1);
void func_8AC06400(F43_49A8State *arg0, UiNode *arg1);
s32 func_8AC06464(s16 arg0, void *arg1);
s32 func_8AC06490(s16 arg0, void *arg1);
s32 func_8AC064C4(s16 arg0, s16 *arg1);
s32 func_8AC064F0(s16 arg0, s16 *arg1);
void func_8AC0651C(void *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
void func_8AC06570(void *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5);
s32 func_8AC0660C(s16 arg0);
s32 func_8AC06630(s16 arg0, void *arg1);
s32 func_8AC0665C(s16 *arg0, s16 arg1);
s32 func_8AC0672C(void *arg0, s16 arg1);
s32 func_8AC06800(void *arg0, s16 arg1);
s32 func_8AC06834(void *arg0, s16 arg1);
void func_8AC0686C(MenuScrollState *scroll, s16 cursor_row);
void func_8AC0695C(F43Widget *arg0, F43Widget *arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, u32 arg8, u32 arg9, u8 *arg10);
void func_8AC069C4(F43Widget *arg0, F43Widget *arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, u32 arg8, u32 arg9, u8 *arg10);
void func_8AC06A2C(F43Widget *arg0, F43Widget *arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, u32 arg8, u32 arg9, u8 *arg10);
void func_8AC06A94(F43Widget *a, F43Widget *b, UiTextNode *c, u16 *arg3);
void func_8AC06C10(F43Widget *p, F43Widget *q, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, u32 arg8, u32 arg9, u8 *arg10);
void func_8AC06CC8(F43Widget *arg0, F43Widget *arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, u8 *arg8);
void func_8AC06D70(F43Widget *arg0, u32 arg1, u32 arg2, u16 arg3);
UiNode *func_8AC06D8C(void *page, s32 id);
void func_8AC06DC8(UiNode *arg0, UiNode *arg1);
void func_8AC06E98(UiNode *arg0);
void func_8AC06F28(void);
void func_8AC06F48(s32 arg0, s32 arg1);
void func_8AC06F60(Entry_8AC07A8C *arg0);
void func_8AC07378(Entry_8AC07A8C *arg0);
void func_8AC075A8(void);
void func_8AC07A8C(void);
s32 func_8AC07AF4(s32 arg0, s32 arg1, u8 *arg2, u8 *arg3);


extern s16 D_8AC08514;
extern s16 D_8AC08516;
extern s16 D_8AC08518;
extern s16 D_8AC0851A;

// PORT: an image animation key list (it holds a pointer) and its cursor, typed so the lifter lays them out for the host.
extern unk_func_800505AC D_8AC07C00;
extern unk_func_800505AC_entry D_8AC07BE8[6]; // its key frames
extern unk_func_80050528 D_8AC081F8;
#endif // _FRAGMENT43_H_
