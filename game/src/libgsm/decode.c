#include "global.h"
#include "libgsm/decode.h"
#include "audio_stream.h"
extern void _bzero(void *, s32);


// PORT: the two sample buffers are pointers (they were s32, which truncates them on a 64-bit host)
void Gsm_Short_Term_Synthesis_Filter(void *, s16 *, s16 *);
void Decoding_of_the_coded_Log_Area_Ratios(AnimState *arg0, GsmLarBlock *arg1, void *arg2, void *arg3) { // PORT: pointers, were s32
    GsmLarBlock *dst = &arg0->blocks[arg0->index];
    dst->unk0 = (s16)(((((arg1->unk0 - 0x20) << 10) * 0x3333 + 0x4000) >> 15) * 2);
    dst->unk2 = (s16)(((((arg1->unk2 - 0x20) << 10) * 0x3333 + 0x4000) >> 15) * 2);
    dst->unk4 = (s16)(((((arg1->unk4 - 0x10) << 10) * 0x3333 - 0x0332F000) >> 15) * 2);
    dst->unk6 = (s16)(((((arg1->unk6 - 0x10) << 10) * 0x3333 + 0x04003C00) >> 15) * 2);
    dst->unk8 = (s16)(((((arg1->unk8 - 8) << 10) * 0x4B17 - 0x0036E4E4) >> 15) * 2);
    dst->unkA = (s16)(((((arg1->unkA - 8) << 10) * 0x4444 + 0x03BBF800) >> 15) * 2);
    dst->unkC = (s16)(((((arg1->unkC - 4) << 10) * 0x7ADE + 0x0147936C) >> 15) * 2);
    dst->unkE = (s16)(((((arg1->unkE - 4) << 10) * 0x740C + 0x040D6B40) >> 15) * 2);
    Gsm_Short_Term_Synthesis_Filter(arg0, arg2, arg3);
    arg0->index ^= 1;
}

// hand-written assembly (src/libgsm/libgsm.s); host versions in src/port/game_asm.c
void Gsm_RPE_Decoding(s16 arg0, s16 arg1, void* arg2, s16* out);
void Gsm_Long_term_synthesis_filtering(void* arg0, s16 arg1, s16 arg2, s16* curves);
void Gsm_Decoder(GsmState* arg0, GsmLarBlock* arg1, s16* arg2, s16* arg3, s16* arg4, s16* arg5, GsmXmc* arg6, void* arg7) { // PORT: arg7 is a pointer, was s32
    s32 i;
    s16 sp44[40];

    for (i = 0; i < 4; i++) {
        Gsm_RPE_Decoding(*arg5, *arg4, arg6, sp44);
        Gsm_Long_term_synthesis_filtering(arg0, *arg2, *arg3, sp44);
        arg5++;
        arg3++;
        arg2++;
        arg4++;
        arg6++;
    }


#ifdef CC_CHECK
    Decoding_of_the_coded_Log_Area_Ratios((AnimState *)arg0, (GsmLarBlock *)arg1, (void *)arg0, arg7);
#else
    Decoding_of_the_coded_Log_Area_Ratios(arg0, arg1, arg0, arg7);
#endif
}

s32 Gsm_Decode(GsmState *arg0, GsmFrameChunk *arg1, void *arg2) { // PORT: arg2 is a pointer, was s32
    GsmLarBlock header;
    s16 spC8[4];
    s16 spC0[4];
    s16 spB8[4];
    s16 spB0[4];
    GsmXmc sp48[4];
    s32 i;

    header.unk0 = ((arg1[0].unk0 & 0xF) << 2) | ((arg1[0].unk1 >> 6) & 3);
    header.unk2 = arg1[0].unk1 & 0x3F;
    header.unk4 = (arg1[0].unk2 >> 3) & 0x1F;
    header.unk6 = ((arg1[0].unk2 & 7) << 2) | ((arg1[0].unk3 >> 6) & 3);
    header.unk8 = (arg1[0].unk3 >> 2) & 0xF;
    header.unkA = ((arg1[0].unk3 & 3) << 2) | ((arg1[0].unk4 >> 6) & 3);
    header.unkC = (arg1[0].unk4 >> 3) & 7;
    header.unkE = arg1[0].unk4 & 7;
    for (i = 0; i < 4; i++) {
        spC8[i] = (arg1[i].unk5 >> 1) & 0x7F;
        spB8[i] = ((arg1[i].unk5 & 1) << 1) | ((arg1[i].unk6 >> 7) & 1);
        spC0[i] = (arg1[i].unk6 >> 5) & 3;
        spB0[i] = ((arg1[i].unk6 & 0x1F) << 1) | ((arg1[i + 1].unk0 >> 7) & 1);
        sp48[i].xmc0 = (arg1[i + 1].unk0 >> 4) & 7;
        sp48[i].xmc1 = (arg1[i + 1].unk0 >> 1) & 7;
        sp48[i].flag0 = ((arg1[i + 1].unk0 & 1) << 2) | ((arg1[i + 1].unk1 >> 6) & 3);
        sp48[i].xmc3 = (arg1[i + 1].unk1 >> 3) & 7;
        sp48[i].xmc4 = arg1[i + 1].unk1 & 7;
        sp48[i].flag1 = (arg1[i + 1].unk2 >> 5) & 7;
        sp48[i].xmc6 = (arg1[i + 1].unk2 >> 2) & 7;
        sp48[i].xmc7 = ((arg1[i + 1].unk2 & 3) << 1) | ((arg1[i + 1].unk3 >> 7) & 1);
        sp48[i].flag2 = (arg1[i + 1].unk3 >> 4) & 7;
        sp48[i].unkA = (arg1[i + 1].unk3 >> 1) & 7;
        sp48[i].unkB = ((arg1[i + 1].unk3 & 1) << 2) | ((arg1[i + 1].unk4 >> 6) & 3);
        sp48[i].unkC = (arg1[i + 1].unk4 >> 3) & 7;
        sp48[i].unkD = arg1[i + 1].unk4 & 7;
    }
    Gsm_Decoder(arg0, &header, spC8, spB8, spC0, spB0, sp48, arg2);
    return 0;
}

// PORT: the compressed ring holds ROM bytes as DMA'd, so its 32-bit words are read big-endian
#define GSM_STREAM_WORD(state, pos) Port_ReadBE32(&((u32 *)(state)->unk_1598)[((pos) >> 5) & 0x3FF])
#define READ_BITS(dst, n) if (bits_left > (n)) { (dst) = window & ((1 << (n)) - 1); window >>= (n); bits_left -= (n); } else { (dst) = window & ((1 << bits_left) - 1); pos += 32; window = GSM_STREAM_WORD(state, pos); if (bits_left != (n)) { (dst) |= (window & ((1 << ((n) - bits_left)) - 1)) << bits_left; } window >>= (n) - bits_left; bits_left += 32 - (n); }
// Decodes one GSM 06.10 frame (160 samples) from the stream's compressed ring into arg1. PORT: takes the host
// AudioStream (the decomp viewed it through N64 offsets).
s32 Gsm_Decode_Stream(AudioStream* state, void* arg1) {
    s16 LARc[8];
    s16 Nc[4];
    s16 Mc[4];
    s16 bc[4];
    s16 x_max_cr[4];
    GsmXmc xM[4];
    s32 unused; // required for the stack layout to match
    s32 bits_left;
    s32 i;
    s32 pos;
    u32 window;
    s32 bitOffset;

    pos = state->lastChunkOffset;
    bitOffset = pos & 0x1F;
    window = GSM_STREAM_WORD(state, pos) >> bitOffset;
    bits_left = 32 - bitOffset;

    if ((state->unk_0000.unk_18A == 0) && (state->unk_0000.unk_18C == 0)) {
        READ_BITS(i, 1);
        if (i != 0) {
            READ_BITS(state->unk_0000.unk_18C, 4);
            state->unk_0000.unk_18C++;
        } else {
            READ_BITS(state->unk_0000.unk_18A, 7);
            state->unk_0000.unk_18A++;
        }
    }

    if (state->unk_0000.unk_18C != 0) {
        _bzero(arg1, 160 * sizeof(s16));
        state->unk_0000.unk_18C--;
    } else {
        READ_BITS(LARc[0], 6);
        READ_BITS(LARc[1], 6);
        READ_BITS(LARc[2], 5);
        READ_BITS(LARc[3], 5);
        READ_BITS(LARc[4], 4);
        READ_BITS(LARc[5], 4);
        READ_BITS(LARc[6], 3);
        READ_BITS(LARc[7], 3);

        for (i = 0; i < 4; i++) {
            READ_BITS(Nc[i], 7);
            READ_BITS(bc[i], 2);
            READ_BITS(Mc[i], 2);
            READ_BITS(x_max_cr[i], 6);
            READ_BITS(xM[i].xmc0, 3);
            READ_BITS(xM[i].xmc1, 3);
            READ_BITS(xM[i].flag0, 3);
            READ_BITS(xM[i].xmc3, 3);
            READ_BITS(xM[i].xmc4, 3);
            READ_BITS(xM[i].flag1, 3);
            READ_BITS(xM[i].xmc6, 3);
            READ_BITS(xM[i].xmc7, 3);
            READ_BITS(xM[i].flag2, 3);
            READ_BITS(xM[i].unkA, 3);
            READ_BITS(xM[i].unkB, 3);
            READ_BITS(xM[i].unkC, 3);
            READ_BITS(xM[i].unkD, 3);
        }

        state->unk_0000.unk_18A--;
        Gsm_Decoder((GsmState *)&state->unk_0000, LARc, Nc, bc, Mc, x_max_cr, xM, (void *)arg1);
    }

    state->lastChunkOffset = (pos & ~0x1F) - bits_left + 32;
    return 0;
}
