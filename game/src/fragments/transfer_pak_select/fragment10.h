#ifndef _FRAGMENT10_H_
#define _FRAGMENT10_H_

#include "global.h"

typedef struct {
    Vec2s p[4];
} PointRow;

typedef struct {
    PointRow row[2];
} PointGrid;

// The Transfer Pak select screen's state (D_828029A0 on the N64, 0xC0 bytes). PORT: a host struct, C-owned (the
// N64 block keeps pointers at +0x8, +0xB4 and +0xB8, which overlap their neighbours as 8-byte host pointers).
// The slot view at +0xC (func_82801510 and the rest of fragment10_D5250.c) holds only scalars and keeps its N64
// layout.
typedef struct TpakSelectState {
    /* 0x00 */ u8 unk_00[8];
    /* 0x08 */ void *tree;      // WidgetTree (func_81600E28)
    /* 0x0C */ u8 view[0xA8];   // slot view (func_82801510)
    /* 0xB4 */ void *background; // image file 341 (ResourceManager_LoadImage)
    /* 0xB8 */ TpakSelectParams *params; // the caller's parameter block (variables.h)
    /* 0xBC */ s32 fadedOut;     // D_82802A5C: the screen ended on a fade
} TpakSelectState;

/* Function prototypes */
void func_82800020(TpakSelectState *arg0, TpakSelectParams *arg1, s32 arg2);
void func_828000CC(TpakSelectState *arg0);
void func_8280018C(TpakSelectState *arg0, s32 arg1);
s32 fragment10_main(s32 arg0, TpakSelectParams *arg1);
void func_82800AE0(u8 *arg0);
s32 func_82800B94(u8 *arg0);
s32 func_82800BB4(u8 *arg0);
f32 func_82800E94(u8 *arg0, s16 *arg1, s32 arg2);
void func_8280105C(u8 *arg0, s16 *arg1, s32 arg2);
void func_82801144(void);
s32 func_828011F8(s32 arg0);
u8 func_828014AC(void);
s32 func_828016AC(u8 *arg0);
s32 func_828016BC(u8 *arg0);
s32 func_82801774(u8 *arg0);
s32 func_828019B4(u8 *arg0);
void func_82801A08(u8 *arg0);
void func_82802224(u8 *arg0, void *arg1);
s32 func_8280276C(u8 *arg0);
void func_828027C0(u8 *arg0);


s32 func_828001FC(TpakSelectState *arg0);
void func_82800620(s32 arg0, s32 arg1, f32 arg2);
void func_82800864(f32 arg0, s16* arg1);
void func_82800984(s32 arg0, f32 arg1);
void func_82800BC8(s32 arg0, f32 arg1);
s32 func_82801718(u8 *arg0, s32 arg1, s32 arg2);
void func_82801D7C(u8 *arg0, s32 arg1, s32 arg2);
void func_82801F88(u8 *arg0, s32 arg1);

#endif // _FRAGMENT10_H_
