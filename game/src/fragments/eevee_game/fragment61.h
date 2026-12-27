#ifndef _FRAGMENT61_H_
#define _FRAGMENT61_H_

#include "global.h"
#include "geo.h"
#include "fragment64_shared.h"

typedef struct {
    u8 unk_00[0x14];
    f32 vel[4][2];
    u8 unk_34[0x48 - 0x34];
    f32 mag[4];
    f32 angle[4];
    s32 mode;
    s32 all;
    u8 unk_70[0x4B4 - 0x70];
} Blob86B007D0;

typedef struct {
    /* 0x000 */ s32 unk_000;
    /* 0x004 */ u8 unk_004[0x34 - 0x04];
    /* 0x034 */ s32 panelMode[4];
    /* 0x044 */ u8 unk_044[0xF8 - 0x44];
    /* 0x0F8 */ f32 phase;
    /* 0x0FC */ u8 unk_0FC[0x17C - 0xFC];
    /* 0x17C */ s32 targetCount[4];
    /* 0x18C */ s32 count[4];
    /* 0x19C */ s32 unk_19C;
    /* 0x1A0 */ s32 countDone;
    /* 0x1A4 */ u8 unk_1A4[0x274 - 0x1A4];
    /* 0x274 */ s32 panelArg[4];
    /* 0x284 */ s32 timer;
    /* 0x288 */ u8 unk_288[0x35C - 0x288];
    /* 0x35C */ s32 unk_35C;
    /* 0x360 */ u8 unk_360[0x4B4 - 0x360];
} State86B17A78;

typedef struct { f32 x, y, z, w; } V16;

typedef struct { s32 w; } F61Col4;

typedef struct {
    s32 x[10];
} Rec40;

/* Function prototypes */
s32 func_86B00020(s32 arg0, void *camera);
s32 func_86B000F0(s32 arg0, SceneDirectionalLight *arg1);
s32 func_86B00158(s32 arg0, SceneDirectionalLight *arg1);
s32 func_86B001C4(s32 arg0, s32 arg1);
void func_86B007D0(void);
void func_86B00994(void);
void func_86B00994_padding(void);
void func_86B00A3C(void);
void func_86B014E8(void);
void func_86B01A94(void);
void func_86B02180(void);
s32 func_86B021E8(s32 arg0, void *arg1);
void func_86B03628(void);
void func_86B04870(void);
void func_86B05194(void);
void func_86B05428(void);
void func_86B05484(f32 arg0, f32 arg1, f32 arg2, s32 arg3);
s32 func_86B05548(s32 *arg0);
s32 func_86B05610(f32 arg0);
void func_86B057B0(void);
s16 func_86B07D58(f32 arg0, f32 arg1);
void func_86B07D94(s32 arg0, s32 arg1);
s16 func_86B07FB0(s16 arg0, s16 arg1, s16 arg2, s32 arg3);
s32 func_86B08088(s16 arg0, s16 arg1);
f32 func_86B080D4(f32 arg0, f32 arg1);
f32 func_86B08120(f32 arg0, f32 arg1);
void func_86B081B4(void);
void func_86B08978(void);
void func_86B08B74(void);
void func_86B08CEC(void);
void func_86B08CF4(void);
void func_86B08E08(void);
void func_86B08E10(void);
void func_86B08F18(void);
void func_86B08F20(void);
void func_86B09378(void);
void func_86B09380(void);
void func_86B09478(void);
void func_86B09480(void);
void func_86B0952C(void);
void func_86B095B4(s32 arg0, Gfx *arg1);
void func_86B09834(void);
void func_86B0990C(void);
void func_86B0B04C(void);
void func_86B0B500(void);
void func_86B0B6CC(s32 arg0, s32 arg1);
void func_86B0B9A0(void);
void func_86B0BA28(s32 arg0, s32 arg1);
void func_86B0BB24(s32 arg0);


void func_86B01720(s32 arg0);
s32 func_86B023FC(s32 arg0, u8 *arg1); // PORT: as defined in src/fragments/eevee_game/fragment61_code.c
s32 func_86B03228(s32 arg0, s32 arg1);
s32 func_86B0355C(s32 arg0, u8 *arg1); // PORT: as defined in src/fragments/eevee_game/fragment61_code.c
void func_86B04500(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_86B04970(s32 arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4, f32 arg5, f32 arg6);
void func_86B052BC(s32 arg0);
f32 func_86B05738(f32 arg0);
void func_86B08214(void);
void D_86B0B600(void);
void func_86B0B608(s32 arg0);
void func_86B0B7B4(void);
s32 func_86B0BF2C(u8 *arg0);
void func_86B0CB1C(s32 arg0);


extern s32 D_86B0D160;
extern S1_unk_D_86002F58_004_000 D_86B16DA0[4]; // PORT: host-typed (the lifted storage is host-sized)
extern S1_unk_D_86002F58_004_000 D_86B17340[4]; // PORT: as D_86B16DA0; D_86B17364 is D_86B17340[0].unk_024
extern S1_unk_D_86002F58_004_000 D_86B17910;

/* PORT: the game's main state block (D_86B181C8, 0x28 bytes on the N64), as a host struct: the session and scene
 * pointers are host pointers. */
typedef struct EeveeMainState {
    /* 0x00 */ s32 state;
    /* 0x04 */ s32 nextState;
    /* 0x08 */ void *scene;    // process_geo_layout(D_86B0D9A8)
    /* 0x0C */ u8 *session;    // the Mini-Game Park session (players at 0x2180..)
    /* 0x10 */ u8 unk_10[8];
    /* 0x18 */ s32 result;     // func_86B021E8's return value
    /* 0x1C */ u8 fade[0xC]; // a FadeTimer (fragment64.h: func_87F0C650 / func_87F0C88C)
} EeveeMainState;
extern EeveeMainState D_86B181C8;
// PORT: the instructions/results panel and the players' highlight, typed so the lifter sizes them for the host
// (were u8[0x20] / u8[0x40]; both sit past the image's data, so they start zeroed).
extern Fragment64PanelState D_86B0E0E0;
extern MinigamePlayerGlow D_86B0E148;
// PORT: the instructions screen (func_87F06EAC), typed (was void *); D_86B0E0B0 was its status word.
extern MinigameInstructions D_86B0E0A8;
extern EeveeMainState *D_86B181C0;

/* PORT: pointers the game keeps in bss (were s32 or N64-sized), with their real extents */
extern void *D_86B0E7F0;
extern void *D_86B0E99C;
extern void *D_86B180D4;
extern void *D_86B0E188;
extern void *D_86B0E18C;
extern void *D_86B0E190;
extern void *D_86B0E194;
extern void *D_86B0E198;
extern void *D_86B0E19C;
extern void *D_86B0E1A0;
extern void *D_86B0E1A4;
extern void *D_86B17908;
extern void *D_86B18178;
extern Gfx *D_86B0E7F4;
extern void *D_86B0E0A4; // ResourceManager_LoadImage(44)
extern void *D_86B180F8[4];
extern void *D_86B18108[4];
extern void *D_86B18118[4];
extern void *D_86B18128[10];
extern void *D_86B18150[10];
extern s32 D_86B181A8[6];
extern u8 *D_86B18180[10];
extern u8 *D_86B180E0[6];
extern void *D_86B16D90[4];

/* PORT: the model pools (func_87F024F4 / func_87F0252C) and their slots, host-typed so the lifted storage is
 * host-sized (N64 slot count = bss extent / 0x18C) */
extern F2684State D_86B0E9A0;
extern MinigameModelSlot D_86B0E9B8[3];
extern F2684State D_86B0EE60;
extern MinigameModelSlot D_86B0EE78[39];
extern F2684State D_86B12AD0;
extern MinigameModelSlot D_86B12AF0[10];
extern F2684State D_86B13A68;
extern MinigameModelSlot D_86B13A80[33];
extern F2684State D_86B0E1A8;
extern MinigameModelSlot D_86B0E1C0[4];
extern F2684State D_86B0E7F8;
extern MinigameModelSlot D_86B0E810[1];
extern F2684State D_86B17F30;
extern MinigameModelSlot D_86B17F48[1];

/* Accessed through D_86B1817C in fragment eevee_game; fields are the offsets those accesses use. */
typedef struct unk_D_86B1817C {
    /* 0x00 */ u16 unk_00;
    /* 0x02 */ u16 unk_02;
} unk_D_86B1817C;
extern unk_D_86B1817C *D_86B1817C;

#endif // _FRAGMENT61_H_
