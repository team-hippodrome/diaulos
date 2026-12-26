#ifndef _LIBGSM_DECODE_H_
#define _LIBGSM_DECODE_H_

#include "global.h"

typedef struct { s16 unk0,unk2,unk4,unk6,unk8,unkA,unkC,unkE; } GsmLarBlock;

typedef struct { char pad[0x168]; GsmLarBlock blocks[2]; s16 index; } AnimState;

typedef struct GsmXmc {
    s16 xmc0;
    s16 xmc1;
    s16 flag0;
    s16 xmc3;
    s16 xmc4;
    s16 flag1;
    s16 xmc6;
    s16 xmc7;
    s16 flag2;
    s16 unkA;
    s16 unkB;
    s16 unkC;
    s16 unkD;
} GsmXmc;

typedef struct GsmState {
    char pad0[0x168];
    GsmLarBlock unk168[2];
    s16 unk188;       // 0x188
} GsmState;

typedef struct GsmFrameChunk {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    u8 unk4;
    u8 unk5;
    u8 unk6;
} GsmFrameChunk;

typedef struct { char pad[0x18A]; s16 unk_18A; s16 unk_18C; s16 unk_18E; } GsmStreamInner;


/* Function prototypes */
void Decoding_of_the_coded_Log_Area_Ratios(AnimState *arg0, GsmLarBlock *arg1, void *arg2, void *arg3); // PORT: host types, as in libgsm/decode.c
void Gsm_Decoder(GsmState* arg0, GsmLarBlock* arg1, s16* arg2, s16* arg3, s16* arg4, s16* arg5, GsmXmc* arg6, void* arg7); // PORT: host types, as in libgsm/decode.c
s32 Gsm_Decode(GsmState *arg0, GsmFrameChunk *arg1, void *arg2); // PORT: host types, as in libgsm/decode.c
struct S1_unk_D_800FCED8;
s32 Gsm_Decode_Stream(struct S1_unk_D_800FCED8* state, void* arg1); // GSM 06.10 frame decode

#endif // _LIBGSM_DECODE_H_
