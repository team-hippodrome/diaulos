#ifndef _8470_H_
#define _8470_H_

#include "global.h"


// PORT: StageContextRecord is defined in port_types.h (the images are host pointers)

typedef struct {
    /* 0x00 */ s8 unk_00;
    /* 0x01 */ s8 unk_01;
    /* 0x02 */ s8 unk_02;
    /* 0x03 */ s8 unk_03;
    /* 0x04 */ void *unk_04;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;
} unk_D_800D0540;


/* Function prototypes */
void StageFade_Update(void);
s32 StageFade_Start(s32 duration);
s32 StageFade_StartFromOpaque(s32 duration);
s32 StageFade_StartFromTransparent(s32 duration);
void StageFade_SetMode(s32 arg0);
void Profiler_SetDisplayModes(s32 arg0, s32 arg1);
void Gfx_SetDefaultRenderState(void);
void Gfx_SetDefaultGeometryState(void);
void StageLoader_ResetGraphicsState(void);
void StageLoader_SetupFrame(void);
void StageLoader_SwapDisplayListAndReset(void);
void StageLoader_BeginFrame(void);
void StageLoader_FillFrame(void);
// PORT: StageContext_Allocate is declared in port_types.h
u8 StageContext_GetFadeMode(void);
void StageContext_SaveAndSwitch(void *arg0);
// PORT: StageContext_Activate is declared in port_types.h
void StageContext_Deactivate(void);
void StageLoader_WaitForRetrace(void);
s32 BgStage_AdvanceFrame(void);
void StageLoader_RunFrames(s32 frames);
void StageContext_SetClearColor(u16 arg0);
void BgStage_DrawFrame(void);
// PORT: StageContext_GetCurrentImage is declared in port_types.h
s32 func_80008970(void);
s32 StageContext_IsHighResolution(void);


// PORT: StageContext_GetCurrent is declared in port_types.h

#endif // _8470_H_
