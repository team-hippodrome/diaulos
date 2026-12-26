#ifndef _LIBAUDIO_OS_H_
#define _LIBAUDIO_OS_H_

#include "global.h"


/* Function prototypes */
void Audio_InvalDCache(void *arg0, s32 arg1);
void Audio_WritebackDCache(void *arg0, s32 arg1);
s32 Audio_AiSetNextBuffer(void *bufPtr, s32 size);
void AudioDisk_SelectDiskType(s32 arg0);
s32 AudioDisk_GetLbaByteSize(s32 arg0);
s32 AudioDisk_AdvanceLbaByBytes(s32 *arg0, s32 *arg1);

#endif // _LIBAUDIO_OS_H_
