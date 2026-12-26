#ifndef AUDIO_STREAM_H
#define AUDIO_STREAM_H
// A compressed audio stream channel (208A0.c, decoded by Gsm_Decode_Stream in libgsm/decode.c), played through samples with
// codec 5 by the synthesis (libaudio/synthesis.c func_8000C85C). Shared so the synthesis allocates the host size.
#include "global.h"

typedef struct S1_unk_D_800FCED8_0000 S1_unk_D_800FCED8_0000;
typedef struct S1_unk_D_800FCED8 S1_unk_D_800FCED8;
typedef struct S1_unk_D_800FCED8_01598 S1_unk_D_800FCED8_01598;
typedef struct S1_unk_D_800FCED8_0198 S1_unk_D_800FCED8_0198;
struct S1_unk_D_800FCED8_0000 {
    /* 0x000 */ char unk000[0x166];
    /* 0x166 */ s16 unk_166;
    /* 0x168 */ char unk168[0x22];
    /* 0x18A */ s16 speech_frames_remaining; // GsmStreamInner (libgsm/decode.h)
    /* 0x18C */ s16 silence_frames_remaining;
    /* 0x18E */ s16 unk18E;
};
struct S1_unk_D_800FCED8_01598 {
    /* 0x00 */ u32 unk_00;
    /* 0x04 */ u32 unk_04;
};
struct S1_unk_D_800FCED8_0198 {
    /* 0x000 */ char unk_0000[0x1400];
};
typedef void (*S1_unk_D_800FCED8_190)(s32, S1_unk_D_800FCED8_01598*, s32, OSMesgQueue*);
struct S1_unk_D_800FCED8 {
    /* 0x0000 */ S1_unk_D_800FCED8_0000 unk_0000; // AudioStream_OpenChannel: _bzero'd each open, unk_166 set to 0x28
    /* 0x0190 */ S1_unk_D_800FCED8_190 dmaReadFunc; // AudioStream_OpenChannel's arg2 (e.g. AudioStream_DmaReadChunk)
    /* 0x0194 */ s32 dmaBaseAddr; // AudioStream_OpenChannel's arg1; base ROM offset for DMA reads
    /* 0x0198 */ S1_unk_D_800FCED8_0198 pcmBuffer; // decoded PCM ring buffer; func_80045FF0's decode destination, aliased via D_800FCEE0[i] = this+0x198
    /* 0x1598 */ S1_unk_D_800FCED8_01598 unk_1598[512]; // 4,096-byte compressed ring; DMA index is (dmaBytesRequested & 0xFFF) >> 3
    /* 0x2598 */ u16 chunksRemaining; // AudioStream_RefillAndDecode: decremented per decoded frame
    /* 0x259A */ u16 unk_259A; // set from unk_1598[0]'s header once per chunk; never read afterward
    /* 0x259C */ u32 chunkDwordsRemaining; // AudioStream_RefillAndDecode: decremented by 0x100 as compressed data is DMA'd
    /* 0x25A0 */ OSMesgQueue dmaMsgQueue;
    /* 0x25B8 */ OSMesg dmaMsgBuf;
    /* 0x25BC */ u32 lastChunkOffset; // set to 0x60 on first chunk; feeds dmaBytesConsumed's (>>3 & ~3) calc
    /* 0x25C0 */ u32 dmaBytesConsumed; // derived from lastChunkOffset after each decode iteration
    /* 0x25C4 */ u32 dmaBytesRequested; // AudioStream_RefillAndDecode: incremented by 0x400 per DMA read
    /* 0x25C8 */ s32 samplesConsumed; // AudioStream_ConsumeSamples's playback cursor
    /* 0x25CC */ u32 samplesDecoded; // AudioStream_RefillAndDecode's decode-produced cursor
    /* 0x25D0 */ s8 dmaPending; // AudioStream_RefillAndDecode: 0/1, a DMA read is currently in flight
    /* 0x25D1 */ s8 state; // 0=idle,1=loading,2=readyToMark,3=playing,4=aborted/done (AudioStream_MarkLoaded/Abort)
    /* 0x25D2 */ s8 decodeBudget; // AudioStream_RefillAndDecode: caps decode iterations per call
    /* 0x25D3 */ char unk25D3[0x5];
};
typedef S1_unk_D_800FCED8 AudioStream;

#endif
