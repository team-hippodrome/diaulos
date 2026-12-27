#ifndef _DP_INTRO_H_
#define _DP_INTRO_H_

#include "global.h"



typedef struct FramebufferInfo {
    u8 padding00[4];
    u16 unk4;
    u8 padding06[2];
    void *unk8;
} FramebufferInfo;

typedef struct ProvisionalContext {
    u8 padding000[0x1C8];
    s32 unk1C8;

    u8 padding1CC[0x814];
    FramebufferInfo *unk9E0;

    u8 padding9E4[0xA8];
    f32 unkA8C;

    u8 paddingA90[3];
    u8 unkA93;
    s32 unkA94;

    u8 paddingA98[4];
    s32 unkA9C;

    u8 unkAA0;
    u8 unkAA1;
    u8 unkAA2;
    u8 paddingAA3;
    s32 unkAA4;

    u8 paddingAA8[4];
    FramebufferInfo *unkAAC;

    u8 unkAB0;
    u8 unkAB1;
    u8 unkAB2;
    u8 unkAB3;

    u8 paddingAB4[8];
    s32 unkABC;
} ProvisionalContext;

typedef struct unk_func_80001FA8 {
    u8 unk_00;
    u8 unk_01;
    u8 unk_02;
    u8 unk_03;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
} unk_func_80001FA8;

typedef struct unk_D_800CD020 {
    u8 pad_00[0xA38];
    s16 unk_A38;
} unk_D_800CD020;

typedef struct FourWords {
    u32 word0;
    u32 word4;
    u32 word8;
    u32 wordC;
} FourWords;


/* Function prototypes */
void DisplayTask_Submit(void *arg0, void *arg1, s32 arg2);
void Vi_SelectMode(s8 arg0, s8 arg1);
void DisplayWorker_SetBufferConfig(u8 *arg0);
s32 DisplayWorker_ProcessFrame(void);
void DisplayWorker_DrainEvents(void);
void func_80001CA8(void);
void func_80001CD4(void);
void Thread5_CreateThread(void);
s32 func_80001E70(void);
s32 Display_GetFramebufferClearColor(void);
s32 Display_IsCurrentFramebuffer(void);
void Display_WaitForCompletion(void);
// PORT: Display_QueueFramebufferRequest is declared in port_types.h
void Display_WaitForFrames(s32 arg0);
s32 func_80001FE4(void);
s32 Display_GetRefreshRate(void);
u8 func_80002014(void);
void Display_ApplyPendingVideoMode(void);
s32 Display_IsFrameReady(void);
void Display_EnableBlackout(void);
void Display_DisableBlackout(void);
f32 Display_GetViYScale(void);


void DisplayWorker_ThreadMain(UNUSED void *arg0);
s32 Display_IsTvTypeSupported(s32 arg0);
void Display_SetBufferConfig(u8 *arg0, u8 arg1, u8 arg2, u8 arg3, u8 arg4, void *arg5, s32 arg6, uintptr_t arg7); // PORT: host pointers


/* Decomp additions (sync): types and declarations the port header did not have yet. */
typedef struct S1_SchedClient {
    /* 0x000 */ OSThread thread;
    /* 0x1B0 */ OSMesg msgs[4];
    /* 0x1C0 */ OSMesgQueue queue;
    /* 0x1D8 */ struct S1_SchedClient *next;
    /* 0x1DC */ s32 type;
} S1_SchedClient; // size = 0x1E0
typedef struct UnkStruct800AA9E0 {
    /* 0x000 */ S1_SchedClient client;
    /* 0x1E0 */ u8 stack[0x800]; // Thread5_CreateThread passes &unk_9E0 as the stack top.
    /* 0x9E0 */ FramebufferInfo *unk_9E0;
    /* 0x9E4 */ OSMesg unk_9E4;
    /* 0x9E8 */ OSMesg unk_9E8;
    /* 0x9EC */ OSMesgQueue unk_9EC;
    /* 0xA04 */ OSMesgQueue unk_A04;
    /* 0xA1C */ u8 unk_A1C[4];
    /* 0xA20 */ S1_UnkStruct80001380 unk_A20;
    /* 0xA88 */ s16 unk_A88;
    /* 0xA8A */ u8 unk_A8A;
    /* 0xA8B */ u8 unk_A8B;
    /* 0xA8C */ f32 unk_A8C;
    /* 0xA90 */ unk_func_80001FA8 unk_A90;
    /* 0xAA0 */ unk_func_80001FA8 unk_AA0;
    /* 0xAB0 */ unk_func_80001FA8 unk_AB0;
} UnkStruct800AA9E0; // size = 0xAC0

#endif // _DP_INTRO_H_
