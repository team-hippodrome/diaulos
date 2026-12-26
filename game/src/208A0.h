#ifndef _208A0_H_
#define _208A0_H_

#include "global.h"


/* Function prototypes */
#include "audio_stream.h"
void AudioStream_OpenChannel(AudioStream *stream, s32 devAddr, S1_unk_D_800FCED8_190 readFunc);
void AudioStream_RefillAndDecode(AudioStream *stream);                  // AudioStream_RefillAndDecode
u32 AudioStream_ConsumeSamples(AudioStream *stream, u32 count);         // AudioStream_ConsumeSamples
void AudioStream_MarkLoaded(AudioStream *stream);                   // AudioStream_MarkLoaded
void AudioStream_Abort(AudioStream *stream);                   // AudioStream_Abort

#endif // _208A0_H_
