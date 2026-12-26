#include "global.h"
#include "208A0.h"
#include "libgsm/decode.h"
#include "audio_stream.h"


void AudioStream_OpenChannel(S1_unk_D_800FCED8* arg0, s32 arg1, S1_unk_D_800FCED8_190 arg2) {
    _bzero(&arg0->unk_0000, sizeof(S1_unk_D_800FCED8_0000));

    arg0->unk_0000.unk_166 = 0x28;
    arg0->dmaReadFunc = arg2;
    arg0->dmaBaseAddr = arg1;

    osCreateMesgQueue(&arg0->dmaMsgQueue, &arg0->dmaMsgBuf, 1);

    if ((arg1 == 0) || (arg2 == 0)) {
        arg0->state = 0;
    } else {
        arg0->state = 1;
    }

    arg0->dmaPending = 0;
    arg0->chunksRemaining = arg0->chunkDwordsRemaining = arg0->unk_259A = 0;
    arg0->lastChunkOffset = 0;
    arg0->dmaBytesRequested = 0;
    arg0->dmaBytesConsumed = 0;
    arg0->samplesDecoded = 0;
    arg0->samplesConsumed = 0;
    arg0->decodeBudget = 2;
}

void AudioStream_RefillAndDecode(S1_unk_D_800FCED8* channel) {
    s32 request_bytes;
    s32 budget;
    u32 buffered;

    // Snapshot the signed-byte limit; decrement the budget as a word.
    budget = channel->decodeBudget;
    if (channel->dmaPending != 0 && osRecvMesg(&channel->dmaMsgQueue, NULL, OS_MESG_NOBLOCK) >= 0) {
        if (channel->dmaBytesRequested == 0) {
            // PORT: the stream header words are ROM bytes, read big-endian
            channel->chunksRemaining = (Port_ReadBE32(&channel->unk_1598[0].unk_04) >> 16) & 0xFFFF;
            channel->unk_259A = Port_ReadBE32(&channel->unk_1598[0].unk_04) & 0xFFFF;
            channel->chunkDwordsRemaining = Port_ReadBE32(&channel->unk_1598[1].unk_00) & 0xFFFFFF;
            channel->lastChunkOffset = 96;
        }
        channel->dmaBytesRequested += 0x400;
        if (channel->chunkDwordsRemaining >= 257) {
            channel->chunkDwordsRemaining -= 0x100;
        } else {
            channel->chunkDwordsRemaining = 0;
        }
        channel->dmaPending = 0;
    }
    if (channel->dmaPending == 0 && (channel->state == 1 || channel->state == 2 || channel->state == 3)) {
        if (channel->dmaBytesRequested - channel->dmaBytesConsumed < 3073) {
            if (channel->dmaBytesRequested == 0) {
                request_bytes = 0x400;
            } else if (channel->chunkDwordsRemaining >= 257) {
                request_bytes = 0x400;
            } else {
                request_bytes = channel->chunkDwordsRemaining * 4;
            }
            if (request_bytes > 0) {
                channel->dmaPending = 1;
                channel->dmaReadFunc(channel->dmaBaseAddr + channel->dmaBytesRequested,
                    &channel->unk_1598[(channel->dmaBytesRequested & 0xFFF) >> 3],
                    request_bytes, &channel->dmaMsgQueue);
            }
        }
    }
    buffered = channel->samplesDecoded - channel->samplesConsumed;
    while (buffered < 2400 && (channel->state == 1 || channel->chunksRemaining > 0) &&
           channel->dmaBytesRequested - channel->dmaBytesConsumed >= 37 && budget > 0) {
        Gsm_Decode_Stream(channel, channel->pcmBuffer.unk_0000 + (((channel->samplesDecoded % 2560) >> 2) * 8));
        channel->dmaBytesConsumed = (channel->lastChunkOffset >> 3) & ~3;
        channel->samplesDecoded += 160;
        channel->chunksRemaining--;
        buffered = channel->samplesDecoded - channel->samplesConsumed;
        budget--;
    }
    if (channel->state == 1 && buffered >= 2240) {
        channel->state = 2;
    }
}

// AudioStream_ConsumeSamples: takes up to count decoded samples, returns how many
u32 AudioStream_ConsumeSamples(AudioStream *stream, u32 count) {
    u32 available;
    u32 taken;
    if (stream->state == 3) {
        available = stream->samplesDecoded - stream->samplesConsumed;
        if (count < available) taken = count;
        else {
            taken = available;
            if (stream->chunksRemaining <= 0) stream->state = 4;
        }
        stream->samplesConsumed += taken;
        return taken;
    }
    return 0;
}

// AudioStream_MarkLoaded
void AudioStream_MarkLoaded(AudioStream *stream) { if (stream->state == 2) { stream->state = 3; } }

// AudioStream_Abort
void AudioStream_Abort(AudioStream *stream) {
    stream->state = 4;
}
