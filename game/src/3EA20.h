#ifndef _3EA20_H_
#define _3EA20_H_

#include "global.h"
#include "geo.h"


s32 ModelAnim_IsFinished(void *arg0); // PORT: as in 229E0.h
s32 ModelAnim_SetSpeed(u8 *arg0, s32 arg1); // PORT: as defined in src/3EA20.c
void ModelAnim_SetFrame(u8 *arg0, s16 value); // PORT: as defined in src/3EA20.c
void ModelAnim_SetEventFrame(u8 *arg0, s16 value); // PORT: as defined in src/3EA20.c
void func_8003EF60(u8 *arg0); // PORT: as defined in src/3EA20.c
void ModelAnim_ResumeEventTrack(u8 *arg0); // PORT: as defined in src/3EA20.c
s32 ModelAnim_IsEventTrackDone(u8 *arg0); // PORT: as defined in src/3EA20.c

#endif // _3EA20_H_
