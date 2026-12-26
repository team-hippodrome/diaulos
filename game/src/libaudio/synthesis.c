#include "global.h"
#include "audio_functions.h"
#include "audio_stream.h"
#include "208A0.h"
#include "port_acmd.h"

// The N64 sound driver's synthesis (Majora's Mask names: src/audio/lib/synthesis.c): builds the audio microcode's
// command list for each update. Stadium 2's revision sits between Ocarina of Time and Majora's Mask: MM's command set
// and reverb, no comb filter, and stream channels (codec 5) fed by func_8000C85C.
//
// PORT: commands that carry a DRAM address record the full host pointer beside the command (PORT_ACMD_ADDR,
// src/port/audio_hle.cpp), since the 32-bit field cannot hold one. Sample data and ADPCM tables from the ROM are in
// N64 byte order (PORT_ACMD_BE); everything the microcode or the CPU writes (state, delay lines, output) holds
// host-order 16-bit samples (PORT_ACMD_NATIVE).

void AudioScript_ProcessSequences(s32 updateIndex);
// Copies 32 bytes from src to dst, hand-written assembly (hand_asm/20860/func_8001FC60.s); host version in
// src/port/game_asm.c
void func_8001FC60(void *dst, const void *src);

extern s32 D_8008FA40;                 // number of stream channels
extern s32 D_8008FA44;                 // next stream channel to take over
extern u32 D_8008FA4C;                 // envelope mixer opcode word
extern u32 D_8008FA50;                 // envelope mixer destinations: Haas delay on the left
extern u32 D_8008FA54;                 // envelope mixer destinations: Haas delay on the right
extern u32 D_8008FA58;                 // envelope mixer destinations: no Haas delay
extern s16 D_8008F28A[];               // the codebook for book offset 1 (host order)
extern f32 D_8008F708[];               // surround pan volumes
extern f32 D_8008F904[];               // surround effect decay gains
extern void *D_80122A28;               // custom sample source for codec 4 (MM gAudioCustomReverbFunction slot)
extern void *D_80122A2C;               // custom pass over the final mix (MM gAudioCustomSynthFunction)

// DMEM layout (MM synthesis.h names)
#define DMEM_TEMP 0x3B0
#define DMEM_UNCOMPRESSED_NOTE 0x570
#define DMEM_HAAS_TEMP 0x5B0
#define DMEM_SURROUND_TEMP 0x4B0
#define DMEM_LEFT_CH 0x930
#define DMEM_RIGHT_CH 0xAD0
#define DMEM_WET_TEMP 0x3D0
#define DMEM_WET_SCRATCH 0x710
#define DMEM_WET_LEFT_CH 0xC70
#define DMEM_WET_RIGHT_CH 0xE10
#define DMEM_1CH_SIZE (13 * 16 * 2)
#define DMEM_2CH_SIZE (2 * DMEM_1CH_SIZE)

#define AUDIO_CMD(pkt, word0, word1) \
    {                                \
        Acmd *_cmd = (Acmd *)(pkt);  \
        _cmd->words.w0 = (word0);    \
        _cmd->words.w1 = (word1);    \
    }
#define AUDIO_CMD_ADDR(pkt, word0, addr, kind) \
    {                                          \
        Acmd *_cmd = (Acmd *)(pkt);            \
        _cmd->words.w0 = (word0);              \
        _cmd->words.w1 = PORT_ACMD_ADDR(_cmd, addr, kind); \
    }

// Command encoders of the microcode's ABI (MM include/PR/abi.h: A_ADPCM 0x01, A_CLEARBUFF 0x02, A_ADDMIXER 0x04,
// A_RESAMPLE 0x05, A_RESAMPLE_ZOH 0x06, A_FILTER 0x07, A_SETBUFF 0x08, A_DMEMMOVE 0x0A, A_LOADADPCM 0x0B, A_MIXER 0x0C,
// A_INTERLEAVE 0x0D, A_HILOGAIN 0x0E, A_SETLOOP 0x0F, A_INTERL 0x11, A_ENVSETUP1 0x12, A_LOADBUFF 0x14,
// A_SAVEBUFF 0x15, A_ENVSETUP2 0x16, A_S8DEC 0x17)
#define aADPCMdec_GS(pkt, f, s) AUDIO_CMD_ADDR(pkt, _SHIFTL(0x01, 24, 8) | _SHIFTL(f, 16, 8), s, PORT_ACMD_NATIVE)
#define aClearBuffer_GS(pkt, d, c) AUDIO_CMD(pkt, _SHIFTL(0x02, 24, 8) | _SHIFTL(d, 0, 24), (unsigned int)(c))
#define aAddMixer_GS(pkt, count, dmemi, dmemo, a4)                                           \
    AUDIO_CMD(pkt, _SHIFTL(0x04, 24, 8) | _SHIFTL((count) >> 4, 16, 8) | _SHIFTL(a4, 0, 16), \
              _SHIFTL(dmemi, 16, 16) | _SHIFTL(dmemo, 0, 16))
#define aResample_GS(pkt, f, p, s) \
    AUDIO_CMD_ADDR(pkt, _SHIFTL(0x05, 24, 8) | _SHIFTL(f, 16, 8) | _SHIFTL(p, 0, 16), s, PORT_ACMD_NATIVE)
#define aResampleZoh_GS(pkt, pitch, pitchAccu) \
    AUDIO_CMD(pkt, _SHIFTL(0x06, 24, 8) | _SHIFTL(pitch, 0, 16), _SHIFTL(pitchAccu, 0, 16))
#define aSetBuffer_GS(pkt, f, i, o, c)                                            \
    AUDIO_CMD(pkt, _SHIFTL(0x08, 24, 8) | _SHIFTL(f, 16, 8) | _SHIFTL(i, 0, 16), \
              _SHIFTL(o, 16, 16) | _SHIFTL(c, 0, 16))
#define aDMEMMove_GS(pkt, i, o, c) \
    AUDIO_CMD(pkt, _SHIFTL(0x0A, 24, 8) | _SHIFTL(i, 0, 24), _SHIFTL(o, 16, 16) | _SHIFTL(c, 0, 16))
#define aLoadADPCM_GS(pkt, c, d, kind) AUDIO_CMD_ADDR(pkt, _SHIFTL(0x0B, 24, 8) | _SHIFTL(c, 0, 24), d, kind)
#define aMix_GS(pkt, f, g, i, o)                                                  \
    AUDIO_CMD(pkt, _SHIFTL(0x0C, 24, 8) | _SHIFTL(f, 16, 8) | _SHIFTL(g, 0, 16), \
              _SHIFTL(i, 16, 16) | _SHIFTL(o, 0, 16))
#define aInterleave_GS(pkt, o, l, r, c)                                                  \
    AUDIO_CMD(pkt, _SHIFTL(0x0D, 24, 8) | _SHIFTL((c) >> 4, 16, 8) | _SHIFTL(o, 0, 16), \
              _SHIFTL(l, 16, 16) | _SHIFTL(r, 0, 16))
#define aSetLoop_GS(pkt, a) AUDIO_CMD_ADDR(pkt, _SHIFTL(0x0F, 24, 8), a, PORT_ACMD_BE)
#define aInterl_GS(pkt, i, o, c) \
    AUDIO_CMD(pkt, _SHIFTL(0x11, 24, 8) | _SHIFTL(c, 0, 16), _SHIFTL(i, 16, 16) | _SHIFTL(o, 0, 16))
#define aLoadBuffer_GS(pkt, s, d, c, kind) \
    AUDIO_CMD_ADDR(pkt, _SHIFTL(0x14, 24, 8) | _SHIFTL((c) >> 4, 16, 8) | _SHIFTL(d, 0, 16), s, kind)
#define aSaveBuffer_GS(pkt, s, d, c) \
    AUDIO_CMD_ADDR(pkt, _SHIFTL(0x15, 24, 8) | _SHIFTL((c) >> 4, 16, 8) | _SHIFTL(s, 0, 16), d, PORT_ACMD_NATIVE)
#define aEnvSetup1_GS(pkt, a, b, c, d)                                            \
    AUDIO_CMD(pkt, _SHIFTL(0x12, 24, 8) | _SHIFTL(a, 16, 8) | _SHIFTL(b, 0, 16), \
              _SHIFTL(c, 16, 16) | _SHIFTL(d, 0, 16))
#define aEnvSetup2_GS(pkt, volLeft, volRight) \
    AUDIO_CMD(pkt, _SHIFTL(0x16, 24, 8), _SHIFTL(volLeft, 16, 16) | _SHIFTL(volRight, 0, 16))
// The opcode word comes in through bits (D_8008FA4C at the only call site).
#define aEnvMixer_GS(pkt, dmemi, count, swapLR, x0, x1, x2, x3, m, bits)                               \
    AUDIO_CMD(pkt,                                                                                      \
              (bits) | _SHIFTL((dmemi) >> 4, 16, 8) | _SHIFTL(count, 8, 8) | _SHIFTL(swapLR, 4, 1) |   \
                  _SHIFTL(x0, 3, 1) | _SHIFTL(x1, 2, 1) | _SHIFTL(x2, 1, 1) | _SHIFTL(x3, 0, 1),       \
              (unsigned int)(m))

#define ALIGN64(val) (((val) + 0x3F) & ~0x3F)

// GB-era stream channels (decoded by 208A0.c/20C50.c), started by samples with codec 5
typedef struct AudioStreamSlot {
    /* 0x00 */ AudioStream *stream;
    /* 0x04 */ s32 active;
    /* 0x08 */ s32 mode;
    /* 0x0C */ s16 *wrapBuffer; // 0x280 bytes: samples copied out when a read wraps the ring
    /* 0x10 */ s32 noteIndex;
    /* 0x14 */ s16 *pcmRing;    // the stream's decoded ring (stream + 0x198)
} AudioStreamSlot; // size = 0x18

extern AudioStreamSlot D_800D1220[7];

// Same code as Majora's Mask AudioSynth_AddReverbBufferEntry.
void AudioSynth_AddReverbBufferEntry(s32 numSamples, s32 updateIndex, s32 reverbIndex) {
    SynthesisReverb *reverb;
    ReverbBufferEntry *entry;
    s32 extraSamples;
    s32 numSamplesAfterDownsampling;
    s32 reverbBufPos;
    s32 temp_t2;
    s32 temp_t4;
    s32 count1;
    s32 count2;
    s32 nextReverbSubBufPos;

    reverb = &gAudioContext.synthesisReverbs[reverbIndex];
    entry = &reverb->bufEntry[reverb->curFrame][updateIndex];

    numSamplesAfterDownsampling = numSamples / reverb->downsampleRate;

    // Apply resampling effect
    if (reverb->resampleEffectOn) {
        if (reverb->downsampleRate == 1) {
            count1 = 0;
            count2 = 0;

            numSamplesAfterDownsampling += reverb->resampleEffectExtraSamples;

            entry->saveResampleNumSamples = numSamplesAfterDownsampling;
            entry->loadResamplePitch = ((u16)numSamplesAfterDownsampling << 15) / numSamples;
            entry->saveResamplePitch = (numSamples << 15) / (u16)numSamplesAfterDownsampling;

            while (TRUE) {
                temp_t2 = (entry->loadResamplePitch * numSamples * 2) + reverb->resampleEffectLoadUnk;
                temp_t4 = temp_t2 >> 16;

                if ((temp_t4 != numSamplesAfterDownsampling) && (count1 == 0)) {
                    entry->loadResamplePitch =
                        ((numSamplesAfterDownsampling << 16) - reverb->resampleEffectLoadUnk) / (numSamples * 2);
                    count1++;
                } else {
                    count1++;
                    if (temp_t4 > numSamplesAfterDownsampling) {
                        entry->loadResamplePitch--;
                    } else if (temp_t4 < numSamplesAfterDownsampling) {
                        entry->loadResamplePitch++;
                    } else {
                        break;
                    }
                }
            }

            reverb->resampleEffectLoadUnk = temp_t2 & 0xFFFF;

            while (TRUE) {
                temp_t2 = (entry->saveResamplePitch * numSamplesAfterDownsampling * 2) + reverb->resampleEffectSaveUnk;
                temp_t4 = temp_t2 >> 16;

                if ((temp_t4 != numSamples) && (count2 == 0)) {
                    entry->saveResamplePitch =
                        ((numSamples << 16) - reverb->resampleEffectSaveUnk) / (numSamplesAfterDownsampling * 2);
                    count2++;
                } else {
                    count2++;
                    if (temp_t4 > numSamples) {
                        entry->saveResamplePitch--;
                    } else if (temp_t4 < numSamples) {
                        entry->saveResamplePitch++;
                    } else {
                        break;
                    }
                }
            }

            reverb->resampleEffectSaveUnk = temp_t2 & 0xFFFF;
        }
    }

    extraSamples = (reverb->nextReverbBufPos + numSamplesAfterDownsampling) - reverb->delayNumSamples;
    reverbBufPos = reverb->nextReverbBufPos;

    // Add a reverb entry
    if (extraSamples < 0) {
        entry->size = numSamplesAfterDownsampling * sizeof(s16);
        entry->wrappedSize = 0;
        entry->startPos = reverb->nextReverbBufPos;
        reverb->nextReverbBufPos += numSamplesAfterDownsampling;
    } else {
        // End of the buffer is reached. Loop back around
        entry->size = (numSamplesAfterDownsampling - extraSamples) * sizeof(s16);
        entry->wrappedSize = extraSamples * sizeof(s16);
        entry->startPos = reverb->nextReverbBufPos;
        reverb->nextReverbBufPos = extraSamples;
    }

    entry->numSamplesAfterDownsampling = numSamplesAfterDownsampling;
    entry->numSamples = numSamples;

    // Add a sub-reverb entry
    if (reverb->subDelay != 0) {
        nextReverbSubBufPos = reverb->subDelay + reverbBufPos;
        if (nextReverbSubBufPos >= reverb->delayNumSamples) {
            nextReverbSubBufPos -= reverb->delayNumSamples;
        }

        entry = &reverb->subBufEntry[reverb->curFrame][updateIndex];
        numSamplesAfterDownsampling = numSamples / reverb->downsampleRate;
        extraSamples = (nextReverbSubBufPos + numSamplesAfterDownsampling) - reverb->delayNumSamples;

        if (extraSamples < 0) {
            entry->size = numSamplesAfterDownsampling * sizeof(s16);
            entry->wrappedSize = 0;
            entry->startPos = nextReverbSubBufPos;
        } else {
            // End of the buffer is reached. Loop back around
            entry->size = (numSamplesAfterDownsampling - extraSamples) * sizeof(s16);
            entry->wrappedSize = extraSamples * sizeof(s16);
            entry->startPos = nextReverbSubBufPos;
        }

        entry->numSamplesAfterDownsampling = numSamplesAfterDownsampling;
        entry->numSamples = numSamples;
    }
}

// Allocates the stream channels (the audio spec's low three bits of unk_07 give their count, at most 7).
void func_8000C614(s32 numStreams) {
    s32 i;
    AudioStreamSlot *slot;

    if (numStreams >= 8) {
        numStreams = 7;
    }
    D_8008FA40 = numStreams;
    for (i = 0; i < 7; i++) {
        slot = &D_800D1220[i];
        slot->active = 0;
        slot->mode = 0;
        if (i < D_8008FA40) {
            slot->stream = AudioHeap_Alloc(&gAudioContext.miscPool, sizeof(AudioStream)); // PORT: host size, was 0x25D8
            slot->wrapBuffer = AudioHeap_Alloc(&gAudioContext.miscPool, 0x280);
            if (slot->stream != NULL) {
                slot->pcmRing = (s16 *)&slot->stream->pcmBuffer;
            }
        } else {
            slot->stream = NULL;
        }
    }
}

// Refills the active stream channels' decoded rings, once per audio frame.
void func_8000C6D8(void) {
    AudioStreamSlot *slot;
    AudioStream *stream;
    s32 i;

    for (i = 0; i < D_8008FA40; i++) {
        slot = &D_800D1220[i];
        stream = slot->stream;
        if (stream == NULL) {
            continue;
        }
        if (slot->active != 0) {
            if ((u32)(stream->samplesDecoded - stream->samplesConsumed) <= 0x500 || slot->mode == 2) {
                AudioStream_RefillAndDecode(stream);
            }
            if ((u32)(stream->samplesDecoded - stream->samplesConsumed) <= 0x500 || slot->mode == 2) {
                AudioStream_RefillAndDecode(stream);
            }
            if ((u32)(stream->samplesDecoded - stream->samplesConsumed) <= 0x500 || slot->mode == 2) {
                AudioStream_RefillAndDecode(stream);
            }
        }
    }
}

// The streams' read function: from RAM when the address is a KSEG0 one, else a DMA from the cartridge.
// PORT: RAM data is a host pointer; func_8000C85C passes func_8000C800_Ram for samples in RAM instead.
void func_8000C800(s32 devAddr, void *ramAddr, s32 size, OSMesgQueue *retQueue) {
    AudioLoad_SyncDma((u32)devAddr, ramAddr, size, 2);
    osSendMesg(retQueue, (OSMesg)1, OS_MESG_NOBLOCK);
}

static uintptr_t sStreamRamBase[7]; // PORT: the host address of each RAM-resident stream, by slot

static void func_8000C800_Ram(s32 offset, void *ramAddr, s32 size, OSMesgQueue *retQueue) {
    // offset counts from the stream's start; the high bits pick the slot (see func_8000C85C)
    memcpy(ramAddr, (u8 *)sStreamRamBase[(u32)offset >> 28] + (offset & 0x0FFFFFFF), size);
    osSendMesg(retQueue, (OSMesg)1, OS_MESG_NOBLOCK);
}

// Returns the next count samples of the stream playing for note noteIndex (flags 1 starts it), or NULL.
s16 *func_8000C85C(Sample *sample, s32 count, s32 flags, s32 noteIndex) {
    s32 len;
    s32 progress;
    s16 *dst;
    s32 i;
    s32 index;
    AudioStreamSlot *slot;
    AudioStream *stream;

    if (D_800D1220[0].stream == NULL) {
        return NULL;
    }
    if (flags == 1) {
        for (index = 0; index < D_8008FA40; index++) {
            if (noteIndex == D_800D1220[index].noteIndex) {
                break;
            }
            if (D_800D1220[index].active == 0) {
                break;
            }
        }
        if (index == D_8008FA40) {
            index = D_8008FA44;
        }
        D_8008FA44 = (D_8008FA44 + 1) % D_8008FA40;
        stream = D_800D1220[index].stream;
        slot = &D_800D1220[index];
        slot->active = 1;
        slot->mode = 1;
        slot->noteIndex = noteIndex;
        progress = 0;
    } else {
        for (index = 0; index < D_8008FA40; index++) {
            if (noteIndex == D_800D1220[index].noteIndex) {
                break;
            }
        }
        if (index == D_8008FA40) {
            return NULL;
        }
        stream = D_800D1220[index].stream;
        slot = &D_800D1220[index];
        progress = stream->samplesConsumed;
    }

    switch (slot->mode) {
        case 0:
            break;
        case 1:
            if (sample->medium == MEDIUM_RAM) {
                // PORT: the N64 passes the KSEG0 address and tells RAM from ROM by its top bit
                sStreamRamBase[index] = (uintptr_t)sample->sampleAddr;
                AudioStream_OpenChannel(stream, (s32)((u32)index << 28), (S1_unk_D_800FCED8_190)func_8000C800_Ram);
            } else {
                AudioStream_OpenChannel(stream, (s32)(uintptr_t)sample->sampleAddr,
                                        (S1_unk_D_800FCED8_190)func_8000C800);
            }
            AudioStream_RefillAndDecode(stream);
            AudioStream_RefillAndDecode(stream);
            AudioStream_RefillAndDecode(stream);
            AudioStream_RefillAndDecode(stream);
            slot->mode = 2;
            stream->state = 2;
            break;
        case 2:
            if (stream->state == 2) {
                AudioStream_MarkLoaded(stream);
                slot->mode = 3;
            }
            break;
        case 3:
            len = AudioStream_ConsumeSamples(stream, count);
            if ((progress % 0xA00) + len >= 0xA00) {
                dst = slot->wrapBuffer;
                for (i = 0; i < len; i++) {
                    dst[i] = slot->pcmRing[(progress + i) % 0xA00];
                }
            } else {
                dst = slot->pcmRing + (progress % 0xA00);
            }
            Audio_WritebackDCache(dst, len * 2 + 0x10);
            if (len != count) {
                slot->mode = 0;
                AudioStream_Abort(stream);
                slot->active = 0;
            }
            return dst;
    }
    return NULL;
}

// MM AudioSynth_SyncSampleStates: copies each note's sample state into this update's list.
void AudioSynth_SyncSampleStates(s32 updateIndex) {
    s32 i;
    Note *note;
    NoteSampleState *noteSampleState;
    NoteSampleState *sampleState;
    u32 sampleStateOffset;

    sampleStateOffset = gAudioContext.numNotes * updateIndex;
    for (i = 0; i < gAudioContext.numNotes; i++) {
        note = &gAudioContext.notes[i];
        noteSampleState = &note->sampleState;
        sampleState = &gAudioContext.sampleStateList[sampleStateOffset + i];
        if (noteSampleState->bitField0.enabled) {
            *sampleState = *noteSampleState; // PORT: func_8001FC60 copies the N64's 32 bytes; the host state is larger
            noteSampleState->bitField0.needsInit = FALSE;
        } else {
            sampleState->bitField0.enabled = FALSE;
        }
        noteSampleState->harmonicIndexCurAndPrev = 0;
    }
}

// Same code as Majora's Mask AudioSynth_Update.
Acmd *AudioSynth_Update(Acmd *abiCmdStart, s32 *numAbiCmds, s16 *aiBufStart, s32 numSamplesPerFrame) {
    s32 numSamplesPerUpdate;
    s16 *curAiBufPos;
    Acmd *curCmd = abiCmdStart;
    s32 reverseUpdateIndex;
    s32 reverbIndex;
    SynthesisReverb *reverb;

    for (reverseUpdateIndex = gAudioContext.audioBufferParameters.updatesPerFrame; reverseUpdateIndex > 0;
         reverseUpdateIndex--) {
        AudioScript_ProcessSequences(reverseUpdateIndex - 1);
        AudioSynth_SyncSampleStates(gAudioContext.audioBufferParameters.updatesPerFrame - reverseUpdateIndex);
    }

    curAiBufPos = aiBufStart;
    gAudioContext.adpcmCodeBook = NULL;

    // Build the command list in several updates per frame
    for (reverseUpdateIndex = gAudioContext.audioBufferParameters.updatesPerFrame; reverseUpdateIndex > 0;
         reverseUpdateIndex--) {
        if (reverseUpdateIndex == 1) {
            // Final update takes the remaining samples
            numSamplesPerUpdate = numSamplesPerFrame;
        } else if ((numSamplesPerFrame / reverseUpdateIndex) >=
                   gAudioContext.audioBufferParameters.samplesPerUpdateMax) {
            numSamplesPerUpdate = gAudioContext.audioBufferParameters.samplesPerUpdateMax;
        } else if ((numSamplesPerFrame / reverseUpdateIndex) <=
                   gAudioContext.audioBufferParameters.samplesPerUpdateMin) {
            numSamplesPerUpdate = gAudioContext.audioBufferParameters.samplesPerUpdateMin;
        } else {
            numSamplesPerUpdate = gAudioContext.audioBufferParameters.samplesPerUpdate;
        }

        for (reverbIndex = 0; reverbIndex < gAudioContext.numSynthesisReverbs; reverbIndex++) {
            if (gAudioContext.synthesisReverbs[reverbIndex].useReverb) {
                AudioSynth_AddReverbBufferEntry(numSamplesPerUpdate,
                              gAudioContext.audioBufferParameters.updatesPerFrame - reverseUpdateIndex, reverbIndex);
            }
        }

        curCmd = AudioSynth_ProcessSamples(curAiBufPos, numSamplesPerUpdate, curCmd,
                               gAudioContext.audioBufferParameters.updatesPerFrame - reverseUpdateIndex);
        numSamplesPerFrame -= numSamplesPerUpdate;
        curAiBufPos += numSamplesPerUpdate * sizeof(s16);
    }

    // Update reverb frame info
    for (reverbIndex = 0; reverbIndex < gAudioContext.numSynthesisReverbs; reverbIndex++) {
        reverb = &gAudioContext.synthesisReverbs[reverbIndex];
        if (reverb->framesToIgnore != 0) {
            reverb->framesToIgnore--;
        }
        reverb->curFrame ^= 1;
    }

    *numAbiCmds = curCmd - abiCmdStart;
    return curCmd;
}

// MM AudioSynth_DisableSampleStates: a finished note stops in the later updates of this frame too.
void AudioSynth_DisableSampleStates(s32 updateIndex, s32 noteIndex) {
    NoteSampleState *sampleState;
    s32 i;

    for (i = updateIndex + 1; i < gAudioContext.audioBufferParameters.updatesPerFrame; i++) {
        sampleState = &gAudioContext.sampleStateList[(gAudioContext.numNotes * i) + noteIndex];
        if (!sampleState->bitField0.needsInit) {
            sampleState->bitField0.enabled = FALSE;
        } else {
            break;
        }
    }
}

// MM AudioSynth_LoadMixedReverbSamples
Acmd *AudioSynth_LoadMixedReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex) {
    ReverbBufferEntry *entry = &reverb->bufEntry[reverb->curFrame][updateIndex];

    cmd = AudioSynth_LoadReverbSamplesImpl(cmd, DMEM_WET_TEMP, entry->startPos, entry->size, reverb);
    if (entry->wrappedSize != 0) {
        cmd = AudioSynth_LoadReverbSamplesImpl(cmd, DMEM_WET_TEMP + entry->size, 0, entry->wrappedSize, reverb);
    }
    return cmd;
}

// MM AudioSynth_SaveMixedReverbSamples
Acmd *AudioSynth_SaveMixedReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex) {
    ReverbBufferEntry *entry = &reverb->bufEntry[reverb->curFrame][updateIndex];

    cmd = AudioSynth_SaveReverbSamplesImpl(cmd, DMEM_WET_TEMP, entry->startPos, entry->size, reverb);
    if (entry->wrappedSize != 0) {
        cmd = AudioSynth_SaveReverbSamplesImpl(cmd, DMEM_WET_TEMP + entry->size, 0, entry->wrappedSize, reverb);
    }
    return cmd;
}

// Same code as Majora's Mask AudioSynth_LeakReverb.
Acmd *AudioSynth_LeakReverb(Acmd *cmd, SynthesisReverb *reverb) {
    aDMEMMove_GS(cmd++, DMEM_WET_LEFT_CH, DMEM_WET_SCRATCH, DMEM_1CH_SIZE);
    aMix_GS(cmd++, DMEM_1CH_SIZE >> 4, reverb->leakRtl, DMEM_WET_RIGHT_CH, DMEM_WET_LEFT_CH);
    aMix_GS(cmd++, DMEM_1CH_SIZE >> 4, reverb->leakLtr, DMEM_WET_SCRATCH, DMEM_WET_RIGHT_CH);
    return cmd;
}

// Same code as Majora's Mask AudioSynth_LoadDownsampledReverbSamples.
Acmd *AudioSynth_LoadDownsampledReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex) {
    ReverbBufferEntry *entry = &reverb->bufEntry[reverb->curFrame][updateIndex];
    s16 offsetSize = (entry->startPos & 7) * sizeof(s16);
    s16 wrappedOffsetSize = (offsetSize + entry->size + 0xF) & ~0xF;

    cmd = AudioSynth_LoadReverbSamplesImpl(cmd, DMEM_WET_TEMP, entry->startPos - (offsetSize / (s32)sizeof(s16)), DMEM_1CH_SIZE, reverb);

    if (entry->wrappedSize != 0) {
        cmd = AudioSynth_LoadReverbSamplesImpl(cmd, DMEM_WET_TEMP + wrappedOffsetSize, 0, DMEM_1CH_SIZE - wrappedOffsetSize, reverb);
    }

    aSetBuffer_GS(cmd++, 0, DMEM_WET_TEMP + offsetSize, DMEM_WET_LEFT_CH, numSamplesPerUpdate * sizeof(s16));
    aResample_GS(cmd++, reverb->resampleFlags, reverb->downsamplePitch, reverb->leftLoadResampleBuf);
    aSetBuffer_GS(cmd++, 0, DMEM_WET_TEMP + DMEM_1CH_SIZE + offsetSize, DMEM_WET_RIGHT_CH,
                  numSamplesPerUpdate * sizeof(s16));
    aResample_GS(cmd++, reverb->resampleFlags, reverb->downsamplePitch, reverb->rightLoadResampleBuf);

    return cmd;
}

// Same code as Majora's Mask AudioSynth_SaveResampledReverbSamples.
Acmd *AudioSynth_SaveResampledReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex) {
    ReverbBufferEntry *entry = &reverb->bufEntry[reverb->curFrame][updateIndex];
    s16 numSamples = entry->numSamples;
    u32 size = numSamples * sizeof(s16);

    // Left channel
    aDMEMMove_GS(cmd++, DMEM_WET_LEFT_CH, DMEM_WET_TEMP, size);
    aSetBuffer_GS(cmd++, 0, DMEM_WET_TEMP, DMEM_WET_SCRATCH, entry->saveResampleNumSamples * sizeof(s16));
    aResample_GS(cmd++, reverb->resampleFlags, entry->saveResamplePitch, reverb->leftSaveResampleBuf);

    cmd = AudioSynth_SaveResampledReverbSamplesImpl(cmd, DMEM_WET_SCRATCH, entry->size, (uintptr_t)&reverb->leftReverbBuf[entry->startPos]);

    if (entry->wrappedSize != 0) {
        cmd = AudioSynth_SaveResampledReverbSamplesImpl(cmd, entry->size + DMEM_WET_SCRATCH, entry->wrappedSize, (uintptr_t)reverb->leftReverbBuf);
    }

    // Right channel
    aDMEMMove_GS(cmd++, DMEM_WET_RIGHT_CH, DMEM_WET_TEMP, size);
    aSetBuffer_GS(cmd++, 0, DMEM_WET_TEMP, DMEM_WET_SCRATCH, entry->saveResampleNumSamples * sizeof(s16));
    aResample_GS(cmd++, reverb->resampleFlags, entry->saveResamplePitch, reverb->rightSaveResampleBuf);

    cmd = AudioSynth_SaveResampledReverbSamplesImpl(cmd, DMEM_WET_SCRATCH, entry->size, (uintptr_t)&reverb->rightReverbBuf[entry->startPos]);

    if (entry->wrappedSize != 0) {
        cmd =
            AudioSynth_SaveResampledReverbSamplesImpl(cmd, entry->size + DMEM_WET_SCRATCH, entry->wrappedSize, (uintptr_t)reverb->rightReverbBuf);
    }

    return cmd;
}

// Same code as Majora's Mask AudioSynth_LoadResampledReverbSamples.
Acmd *AudioSynth_LoadResampledReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex) {
    ReverbBufferEntry *entry = &reverb->bufEntry[reverb->curFrame][updateIndex];
    s16 offsetSize = (entry->startPos & 7) * sizeof(s16);
    s16 wrappedOffsetSize = (offsetSize + entry->size + 0xF) & ~0xF;

    cmd = AudioSynth_LoadReverbSamplesImpl(cmd, DMEM_WET_TEMP, entry->startPos - (offsetSize / (s32)sizeof(s16)), DMEM_1CH_SIZE, reverb);

    if (entry->wrappedSize != 0) {
        cmd = AudioSynth_LoadReverbSamplesImpl(cmd, wrappedOffsetSize + DMEM_WET_TEMP, 0, DMEM_1CH_SIZE - wrappedOffsetSize, reverb);
    }

    aSetBuffer_GS(cmd++, 0, DMEM_WET_TEMP + offsetSize, DMEM_WET_LEFT_CH, numSamplesPerUpdate * sizeof(s16));
    aResample_GS(cmd++, reverb->resampleFlags, entry->loadResamplePitch, reverb->leftLoadResampleBuf);
    aSetBuffer_GS(cmd++, 0, DMEM_WET_TEMP + DMEM_1CH_SIZE + offsetSize, DMEM_WET_RIGHT_CH,
                  numSamplesPerUpdate * sizeof(s16));
    aResample_GS(cmd++, reverb->resampleFlags, entry->loadResamplePitch, reverb->rightLoadResampleBuf);

    return cmd;
}

// Same code as Majora's Mask AudioSynth_FilterReverb: runs each wet channel through its filter.
Acmd *AudioSynth_FilterReverb(Acmd *cmd, s32 size, SynthesisReverb *reverb) {
    if (reverb->filterLeft != NULL) {
        AudioSynth_LoadFilterSize(cmd++, size, reverb->filterLeft);
        AudioSynth_LoadFilterBuffer(cmd++, reverb->resampleFlags, DMEM_WET_LEFT_CH, reverb->filterLeftState);
    }
    if (reverb->filterRight != NULL) {
        AudioSynth_LoadFilterSize(cmd++, size, reverb->filterRight);
        AudioSynth_LoadFilterBuffer(cmd++, reverb->resampleFlags, DMEM_WET_RIGHT_CH, reverb->filterRightState);
    }
    return cmd;
}

// Same code as Majora's Mask AudioSynth_MixOtherReverbIndex.
Acmd *AudioSynth_MixOtherReverbIndex(Acmd *cmd, SynthesisReverb *reverb, s32 updateIndex) {
    SynthesisReverb *mixReverb;

    if (reverb->mixReverbIndex >= gAudioContext.numSynthesisReverbs) {
        return cmd;
    }

    mixReverb = &gAudioContext.synthesisReverbs[reverb->mixReverbIndex];
    if (mixReverb->downsampleRate == 1) {
        cmd = AudioSynth_LoadMixedReverbSamples(cmd, mixReverb, updateIndex);
        aMix_GS(cmd++, DMEM_2CH_SIZE >> 4, reverb->mixReverbStrength, DMEM_WET_LEFT_CH, DMEM_WET_TEMP);
        cmd = AudioSynth_SaveMixedReverbSamples(cmd, mixReverb, updateIndex);
    }

    return cmd;
}
void func_8000D7B8_padding(void) {
}

// MM AudioSynth_ClearBuffer
void AudioSynth_ClearBuffer(Acmd *cmd, s32 dmem, s32 size) {
    aClearBuffer_GS(cmd, dmem, size);
}

void func_8000D8A0(void) { // MM AudioSynth_Noop1..6
}
void func_8000D8A0_padding(void) {
}
void func_8000D8A0_padding2(void) {
}
void func_8000D8A0_padding3(void) {
}
void func_8000D8A0_padding4(void) {
}
void func_8000D8A0_padding5(void) {
}
void func_8000D8A0_padding6(void) {
}

// MM AudioSynth_SetBuffer
void AudioSynth_SetBuffer(Acmd *cmd, s32 flags, s32 dmemIn, s32 dmemOut, s32 size) {
    aSetBuffer_GS(cmd, flags, dmemIn, dmemOut, size);
}

void func_8000D90C(void) {
}
void func_8000D90C_padding(void) {
}

// MM AudioSynth_DMemMove
void AudioSynth_DMemMove(Acmd *cmd, s32 dmemIn, s32 dmemOut, s32 size) {
    aDMEMMove_GS(cmd, dmemIn, dmemOut, size);
}

void func_8000D948(void) {
}
void func_8000D948_padding(void) {
}
void func_8000D948_padding2(void) {
}
void func_8000D948_padding3(void) {
}

// MM AudioSynth_InterL
void AudioSynth_InterL(Acmd *cmd, s32 dmemIn, s32 dmemOut, s32 numSamples) {
    aInterl_GS(cmd, dmemIn, dmemOut, numSamples);
}

// MM AudioSynth_EnvSetup1
void AudioSynth_EnvSetup1(Acmd *cmd, s32 reverbVol, s32 rampReverb, s32 rampLeft, s32 rampRight) {
    aEnvSetup1_GS(cmd, reverbVol, rampReverb, rampLeft, rampRight);
}

void func_8000D9C0(void) {
}

// MM AudioSynth_LoadBuffer (the data comes from the CPU: host-order samples)
void AudioSynth_LoadBuffer(Acmd *cmd, s32 dmemDest, s32 size, void *addrSrc) {
    aLoadBuffer_GS(cmd, addrSrc, dmemDest, size, PORT_ACMD_NATIVE);
}

void func_8000D9F0(void) {
}

// MM AudioSynth_EnvSetup2
void AudioSynth_EnvSetup2(Acmd *cmd, s32 volLeft, s32 volRight) {
    aEnvSetup2_GS(cmd, volLeft, volRight);
}

void func_8000DA14(void) {
}
void func_8000DA14_padding(void) {
}
void func_8000DA14_padding2(void) {
}

// MM AudioSynth_S8Dec
void AudioSynth_S8Dec(Acmd *cmd, s32 flags, s16 *state) {
    AUDIO_CMD_ADDR(cmd, _SHIFTL(0x17, 24, 8) | _SHIFTL(flags, 16, 8), state, PORT_ACMD_NATIVE);
}

// MM AudioSynth_HiLoGain
void AudioSynth_HiLoGain(Acmd *cmd, s32 gain, s32 dmemIn, s32 dmemOut, s32 size) {
    AUDIO_CMD(cmd, _SHIFTL(0x0E, 24, 8) | _SHIFTL(gain, 16, 8) | _SHIFTL(size, 0, 16),
              _SHIFTL(dmemIn, 16, 16) | _SHIFTL(dmemOut, 0, 16));
}

// MM AudioSynth_UnkCmd19; Stadium 2's version writes no opcode, so the microcode treats it as a no-op
void AudioSynth_UnkCmd19(Acmd *cmd, s32 dmem1, s32 dmem2, s32 size, s32 arg4) {
    AUDIO_CMD(cmd, _SHIFTL(arg4, 16, 8) | _SHIFTL(size, 0, 16), _SHIFTL(dmem1, 16, 16) | _SHIFTL(dmem2, 0, 16));
}

void AudioSynth_Noop18(void) { // MM AudioSynth_Noop18..25
}
void func_8000DAA8_padding(void) {
}
void func_8000DAA8_padding2(void) {
}
void func_8000DAA8_padding3(void) {
}
void func_8000DAA8_padding4(void) {
}
void func_8000DAA8_padding5(void) {
}
void func_8000DAA8_padding6(void) {
}
void func_8000DAA8_padding7(void) {
}

// MM AudioSynth_LoadFilterBuffer
void AudioSynth_LoadFilterBuffer(Acmd *cmd, s32 flags, s32 buf, s16 *addr) {
    AUDIO_CMD_ADDR(cmd, _SHIFTL(0x07, 24, 8) | _SHIFTL(flags, 16, 8) | _SHIFTL(buf, 0, 16), addr, PORT_ACMD_NATIVE);
}

// MM AudioSynth_LoadFilterSize
void AudioSynth_LoadFilterSize(Acmd *cmd, s32 size, s16 *addr) {
    AUDIO_CMD_ADDR(cmd, _SHIFTL(0x07, 24, 8) | _SHIFTL(2, 16, 8) | _SHIFTL(size, 0, 16), addr, PORT_ACMD_NATIVE);
}

// MM AudioSynth_LoadReverbSamples (without downsampling)
Acmd *AudioSynth_LoadDefaultReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex) {
    ReverbBufferEntry *entry = &reverb->bufEntry[reverb->curFrame][updateIndex];

    cmd = AudioSynth_LoadReverbSamplesImpl(cmd, DMEM_WET_LEFT_CH, entry->startPos, entry->size, reverb);
    if (entry->wrappedSize != 0) {
        cmd = AudioSynth_LoadReverbSamplesImpl(cmd, DMEM_WET_LEFT_CH + entry->size, 0, entry->wrappedSize, reverb);
    }
    return cmd;
}

// MM AudioSynth_LoadSubReverbSamples
Acmd *AudioSynth_LoadSubReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex) {
    ReverbBufferEntry *entry = &reverb->subBufEntry[reverb->curFrame][updateIndex];

    cmd = AudioSynth_LoadReverbSamplesImpl(cmd, DMEM_WET_LEFT_CH, entry->startPos, entry->size, reverb);
    if (entry->wrappedSize != 0) {
        cmd = AudioSynth_LoadReverbSamplesImpl(cmd, DMEM_WET_LEFT_CH + entry->size, 0, entry->wrappedSize, reverb);
    }
    return cmd;
}

// Same code as Majora's Mask AudioSynth_SaveResampledReverbSamplesImpl. PORT: startAddr is a host address.
Acmd *AudioSynth_SaveResampledReverbSamplesImpl(Acmd *cmd, u16 dmem, u16 size, uintptr_t startAddr) {
    s32 startAddrAlignDropped;
    uintptr_t endAddr;
    s32 endAddrAlignDropped;

    endAddr = startAddr + size;

    endAddrAlignDropped = endAddr & 0xF;
    if (endAddrAlignDropped != 0) {
        aLoadBuffer_GS(cmd++, endAddr - endAddrAlignDropped, DMEM_TEMP, 16, PORT_ACMD_NATIVE);
        aDMEMMove_GS(cmd++, dmem, DMEM_TEMP + 0x10, size);
        aDMEMMove_GS(cmd++, DMEM_TEMP + endAddrAlignDropped, size + DMEM_TEMP + 0x10, 16 - endAddrAlignDropped);

        size += 16 - endAddrAlignDropped;
        dmem = DMEM_TEMP + 0x10;
    }

    startAddrAlignDropped = startAddr & 0xF;
    if (startAddrAlignDropped != 0) {
        aLoadBuffer_GS(cmd++, startAddr - startAddrAlignDropped, DMEM_TEMP, 16, PORT_ACMD_NATIVE);
        aDMEMMove_GS(cmd++, dmem, startAddrAlignDropped + DMEM_TEMP, size);

        size += startAddrAlignDropped;
        dmem = DMEM_TEMP;
    }

    aSaveBuffer_GS(cmd++, dmem, startAddr - startAddrAlignDropped, size);

    return cmd;
}

// Same code as Majora's Mask AudioSynth_LoadReverbSamplesImpl.
Acmd *AudioSynth_LoadReverbSamplesImpl(Acmd *cmd, u16 dmem, u16 startPos, s32 size, SynthesisReverb *reverb) {
    aLoadBuffer_GS(cmd++, &reverb->leftReverbBuf[startPos], dmem, size, PORT_ACMD_NATIVE);
    aLoadBuffer_GS(cmd++, &reverb->rightReverbBuf[startPos], dmem + DMEM_1CH_SIZE, size, PORT_ACMD_NATIVE);
    return cmd;
}

// Same code as Majora's Mask AudioSynth_SaveReverbSamplesImpl.
Acmd *AudioSynth_SaveReverbSamplesImpl(Acmd *cmd, u16 dmem, u16 startPos, s32 size, SynthesisReverb *reverb) {
    aSaveBuffer_GS(cmd++, dmem, &reverb->leftReverbBuf[startPos], size);
    aSaveBuffer_GS(cmd++, dmem + DMEM_1CH_SIZE, &reverb->rightReverbBuf[startPos], size);
    return cmd;
}

void func_8000DEA0(void) { // MM AudioSynth_Noop26
}

// MM AudioSynth_LoadSubReverbSamplesWithoutDownsample
Acmd *AudioSynth_LoadSubReverbSamplesWithoutDownsample(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex) {
    if (reverb->downsampleRate == 1) {
        cmd = AudioSynth_LoadSubReverbSamples(cmd, numSamplesPerUpdate, reverb, updateIndex);
    }
    return cmd;
}

// MM AudioSynth_LoadReverbSamples
Acmd *AudioSynth_LoadReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex) {
    if (reverb->downsampleRate == 1) {
        if (reverb->resampleEffectOn) {
            cmd = AudioSynth_LoadResampledReverbSamples(cmd, numSamplesPerUpdate, reverb, updateIndex);
        } else {
            cmd = AudioSynth_LoadDefaultReverbSamples(cmd, numSamplesPerUpdate, reverb, updateIndex);
        }
    } else {
        cmd = AudioSynth_LoadDownsampledReverbSamples(cmd, numSamplesPerUpdate, reverb, updateIndex);
    }
    return cmd;
}

// Same code as Majora's Mask AudioSynth_SaveReverbSamples.
Acmd *AudioSynth_SaveReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex) {
    ReverbBufferEntry *entry = &reverb->bufEntry[reverb->curFrame][updateIndex];
    s32 downsampleRate;
    s32 numSamples;

    if (reverb->downsampleRate == 1) {
        if (reverb->resampleEffectOn) {
            cmd = AudioSynth_SaveResampledReverbSamples(cmd, reverb, updateIndex);
        } else {
            // Save the wet channels to the ring buffer
            cmd = AudioSynth_SaveReverbSamplesImpl(cmd, DMEM_WET_LEFT_CH, entry->startPos, entry->size, reverb);
            if (entry->wrappedSize != 0) {
                // Ring buffer wrapped
                cmd = AudioSynth_SaveReverbSamplesImpl(cmd, DMEM_WET_LEFT_CH + entry->size, 0, entry->wrappedSize, reverb);
            }
        }
    } else {
        downsampleRate = reverb->downsampleRate;
        numSamples = 13 * 16;

        while (downsampleRate >= 2) {
            aInterl_GS(cmd++, DMEM_WET_LEFT_CH, DMEM_WET_LEFT_CH, numSamples);
            aInterl_GS(cmd++, DMEM_WET_RIGHT_CH, DMEM_WET_RIGHT_CH, numSamples);
            downsampleRate >>= 1;
            numSamples >>= 1;
        }

        if (entry->size != 0) {
            cmd = AudioSynth_SaveResampledReverbSamplesImpl(cmd, DMEM_WET_LEFT_CH, entry->size,
                                (uintptr_t)&reverb->leftReverbBuf[entry->startPos]);
            cmd = AudioSynth_SaveResampledReverbSamplesImpl(cmd, DMEM_WET_RIGHT_CH, entry->size,
                                (uintptr_t)&reverb->rightReverbBuf[entry->startPos]);
        }

        if (entry->wrappedSize != 0) {
            cmd = AudioSynth_SaveResampledReverbSamplesImpl(cmd, entry->size + DMEM_WET_LEFT_CH, entry->wrappedSize,
                                (uintptr_t)reverb->leftReverbBuf);
            cmd = AudioSynth_SaveResampledReverbSamplesImpl(cmd, entry->size + DMEM_WET_RIGHT_CH, entry->wrappedSize,
                                (uintptr_t)reverb->rightReverbBuf);
        }
    }

    reverb->resampleFlags = 0;

    return cmd;
}

// MM AudioSynth_SaveSubReverbSamples
Acmd *AudioSynth_SaveSubReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex) {
    ReverbBufferEntry *entry = &reverb->subBufEntry[reverb->curFrame][updateIndex];

    cmd = AudioSynth_SaveReverbSamplesImpl(cmd, DMEM_WET_LEFT_CH, entry->startPos, entry->size, reverb);
    if (entry->wrappedSize != 0) {
        cmd = AudioSynth_SaveReverbSamplesImpl(cmd, DMEM_WET_LEFT_CH + entry->size, 0, entry->wrappedSize, reverb);
    }
    return cmd;
}

// Same code as Majora's Mask AudioSynth_ProcessSamples.
Acmd *AudioSynth_ProcessSamples(s16 *aiBuf, s32 numSamplesPerUpdate, Acmd *cmd, s32 updateIndex) {
    u8 noteIndices[0x60];
    s32 noteCount = 0;
    s32 reverbIndex;
    s32 useReverb;
    u32 sampleStateOffset = gAudioContext.numNotes * updateIndex;
    s32 i;
    s32 size;
    NoteSampleState *sampleState;

    if (gAudioContext.numSynthesisReverbs == 0) {
        for (i = 0; i < gAudioContext.numNotes; i++) {
            if (gAudioContext.sampleStateList[sampleStateOffset + i].bitField0.enabled) {
                noteIndices[noteCount++] = i;
            }
        }
    } else {
        for (reverbIndex = 0; reverbIndex < gAudioContext.numSynthesisReverbs; reverbIndex++) {
            for (i = 0; i < gAudioContext.numNotes; i++) {
                sampleState = &gAudioContext.sampleStateList[sampleStateOffset + i];
                if (sampleState->bitField0.enabled && (sampleState->bitField1.reverbIndex == reverbIndex)) {
                    noteIndices[noteCount++] = i;
                }
            }
        }

        for (i = 0; i < gAudioContext.numNotes; i++) {
            sampleState = &gAudioContext.sampleStateList[sampleStateOffset + i];
            if (sampleState->bitField0.enabled &&
                (sampleState->bitField1.reverbIndex >= gAudioContext.numSynthesisReverbs)) {
                noteIndices[noteCount++] = i;
            }
        }
    }

    aClearBuffer_GS(cmd++, DMEM_LEFT_CH, DMEM_2CH_SIZE);

    i = 0;
    for (reverbIndex = 0; reverbIndex < gAudioContext.numSynthesisReverbs; reverbIndex++) {
        s32 subDelay;
        SynthesisReverb *reverb;

        reverb = &gAudioContext.synthesisReverbs[reverbIndex];
        useReverb = reverb->useReverb;
        if (useReverb) {
            cmd = AudioSynth_LoadReverbSamples(cmd, numSamplesPerUpdate, reverb, (s16)updateIndex);

            // Mix the wet channels into the dry ones
            aMix_GS(cmd++, DMEM_2CH_SIZE >> 4, reverb->volume, DMEM_WET_LEFT_CH, DMEM_LEFT_CH);

            subDelay = reverb->subDelay;
            if (subDelay != 0) {
                aDMEMMove_GS(cmd++, DMEM_WET_LEFT_CH, DMEM_WET_TEMP, DMEM_2CH_SIZE);
            }

            // Decay the wet channels; +0x8000 is -100%
            aMix_GS(cmd++, DMEM_2CH_SIZE >> 4, reverb->decayRatio + 0x8000, DMEM_WET_LEFT_CH, DMEM_WET_LEFT_CH);

            if (((reverb->leakRtl != 0) || (reverb->leakLtr != 0)) && (gAudioContext.soundMode != 3)) {
                cmd = AudioSynth_LeakReverb(cmd, reverb);
            }

            if (subDelay != 0) {
                if (reverb->mixReverbIndex != -1) {
                    cmd = AudioSynth_MixOtherReverbIndex(cmd, reverb, updateIndex);
                }
                cmd = AudioSynth_SaveReverbSamples(cmd, reverb, (s16)updateIndex);
                cmd = AudioSynth_LoadSubReverbSamplesWithoutDownsample(cmd, numSamplesPerUpdate, reverb, (s16)updateIndex);
                aMix_GS(cmd++, DMEM_2CH_SIZE >> 4, reverb->subVolume, DMEM_WET_TEMP, DMEM_WET_LEFT_CH);
            }
        }

        while (i < noteCount) {
            sampleState = &gAudioContext.sampleStateList[sampleStateOffset + noteIndices[i]];
            if (sampleState->bitField1.reverbIndex != reverbIndex) {
                break;
            }
            cmd = AudioSynth_ProcessSample(noteIndices[i], sampleState, &gAudioContext.notes[noteIndices[i]].synthesisState,
                                aiBuf, numSamplesPerUpdate, cmd, updateIndex);
            i++;
        }

        if (useReverb) {
            if ((reverb->filterLeft != NULL) || (reverb->filterRight != NULL)) {
                cmd = AudioSynth_FilterReverb(cmd, numSamplesPerUpdate * 2, reverb);
            }

            if (subDelay != 0) {
                cmd = AudioSynth_SaveSubReverbSamples(cmd, reverb, (s16)updateIndex);
            } else {
                if (reverb->mixReverbIndex != -1) {
                    cmd = AudioSynth_MixOtherReverbIndex(cmd, reverb, updateIndex);
                }
                cmd = AudioSynth_SaveReverbSamples(cmd, reverb, (s16)updateIndex);
            }
        }
    }

    while (i < noteCount) {
        cmd = AudioSynth_ProcessSample(noteIndices[i], &gAudioContext.sampleStateList[sampleStateOffset + noteIndices[i]],
                            &gAudioContext.notes[noteIndices[i]].synthesisState, aiBuf, numSamplesPerUpdate, cmd,
                            updateIndex);
        i++;
    }

    size = numSamplesPerUpdate * 2;
    aInterleave_GS(cmd++, DMEM_TEMP, DMEM_LEFT_CH, DMEM_RIGHT_CH, size);

    if (D_80122A2C != NULL) {
        cmd = ((Acmd * (*)(Acmd *, s32, s32)) D_80122A2C)(cmd, size * 2, updateIndex);
    }
    aSaveBuffer_GS(cmd++, DMEM_TEMP, aiBuf, size * 2);

    return cmd;
}

// Same code as Majora's Mask AudioSynth_ProcessSample, from an earlier revision without the wave and comb-filter paths
// and with stream channels (codec 5).
Acmd *AudioSynth_ProcessSample(u32 noteIndex, NoteSampleState *sampleState, NoteSynthesisState *synthState, s16 *aiBuf,
                    s32 numSamplesPerUpdate, Acmd *cmd, s32 updateIndex) {
    void *customSamples;
    Sample *sample;
    AdpcmLoop *loopInfo;
    s32 numSamplesUntilEnd;
    s32 numSamplesInThisIteration;
    s32 sampleFinished;
    s32 loopToPoint;
    s32 flags;
    u16 frequencyFixedPoint;
    s32 gain;
    s32 frameIndex;
    s32 skipBytes;
    s32 numSamplesToDecode;
    s32 numFirstFrameSamplesToIgnore;
    u8 *sampleAddr;
    u32 numSamplesToLoadFixedPoint;
    s32 numSamplesToLoadAdj;
    s32 numSamplesProcessed;
    s32 sampleEndPos;
    s32 numSamplesToProcess;
    s32 dmemUncompressedAddrOffset2;
    s32 numSamplesInFirstFrame;
    s32 numTrailingSamplesToIgnore;
    s32 frameSize;
    s32 numFramesToDecode;
    s32 skipInitialSamples;
    s32 zeroOffset;
    u8 *samplesToLoadAddr;
    s32 numParts;
    s32 curPart;
    s32 sampleDataChunkAlignPad;
    s32 haasEffectDelaySide;
    s32 numSamplesToLoadFirstPart;
    u16 sampleDmemBeforeResampling;
    s32 sampleAddrOffset;
    s32 dmemUncompressedAddrOffset1;
    Note *note;
    u32 numSamplesToLoad;
    u16 sampleDataChunkSize;
    s16 sampleDataDmemAddr;
    s16 *filter;
    s32 bookOffset;
    s32 finished;
    s16 *streamSamples;

    bookOffset = sampleState->bitField1.bookOffset;
    finished = sampleState->bitField0.finished;
    note = &gAudioContext.notes[noteIndex];
    if (sampleState->tunedSample == NULL) {
        return cmd;
    }
    flags = 0;
    skipBytes = 0;
    sampleDmemBeforeResampling = 0;

    if (sampleState->bitField0.needsInit == 1) {
        flags = 1;
        synthState->atLoopPoint = 0;
        synthState->stopLoop = 0;
        synthState->samplePosInt = note->playbackState.startSamplePos;
        synthState->samplePosFrac = 0;
        // Stadium 2: a note whose envelope's first bit is set starts at its target volume instead of ramping up
        if ((s32)note->playbackState.adsr.action.s.unused == 1) {
            synthState->curVolLeft = sampleState->targetVolLeft << 4;
            synthState->curVolRight = sampleState->targetVolRight << 4;
        } else {
            synthState->curVolLeft = 0;
            synthState->curVolRight = 0;
        }
        synthState->prevHaasEffectLeftDelaySize = 0;
        synthState->prevHaasEffectRightDelaySize = 0;
        synthState->curReverbVol = sampleState->targetReverbVol;
        synthState->numParts = 0;
        synthState->combFilterNeedsInit = 1;
        finished = 0;
        note->sampleState.bitField0.finished = 0;
        synthState->unk_07 = note->playbackState.unk_7C;
    }

    frequencyFixedPoint = sampleState->frequencyFixedPoint;
    numParts = sampleState->bitField1.hasTwoParts + 1;
    numSamplesToLoadFixedPoint = (frequencyFixedPoint * numSamplesPerUpdate * 2) + synthState->samplePosFrac;
    numSamplesToLoad = numSamplesToLoadFixedPoint >> 16;

    if (numSamplesToLoad == 0) {
        skipBytes = 0;
    }

    synthState->samplePosFrac = numSamplesToLoadFixedPoint & 0xFFFF;

    synthState->numParts = numParts;

    sample = sampleState->tunedSample->sample;
    loopInfo = sample->loop;

    if (note->playbackState.status != 0) {
        synthState->stopLoop = 1;
    }

    if ((loopInfo->header.count == 2) && synthState->stopLoop) {
        sampleEndPos = loopInfo->header.sampleEnd;
    } else {
        sampleEndPos = loopInfo->header.loopEnd;
    }

    sampleAddr = sample->sampleAddr;
    numSamplesToLoadFirstPart = 0;

    for (curPart = 0; curPart < numParts; curPart++) {
        numSamplesProcessed = 0;
        dmemUncompressedAddrOffset1 = 0;

        if (numParts == 1) {
            numSamplesToLoadAdj = numSamplesToLoad;
        } else if (numSamplesToLoad & 1) {
            numSamplesToLoadAdj = (numSamplesToLoad & ~1) + (curPart * 2);
        } else {
            numSamplesToLoadAdj = numSamplesToLoad;
        }

        if ((sample->codec == CODEC_ADPCM) || (sample->codec == CODEC_SMALL_ADPCM)) {
            if (gAudioContext.adpcmCodeBook != sample->book->codeBook) {
                u32 numEntries;
                s32 bookKind;

                switch (bookOffset) {
                    case 1:
                        gAudioContext.adpcmCodeBook = &D_8008F28A[0];
                        bookKind = PORT_ACMD_NATIVE;
                        break;

                    case 2:
                    case 3:
                    default:
                        gAudioContext.adpcmCodeBook = sample->book->codeBook;
                        bookKind = PORT_ACMD_BE;
                        break;
                }

                numEntries = 16 * sample->book->header.order * sample->book->header.numPredictors;
                aLoadADPCM_GS(cmd++, numEntries, gAudioContext.adpcmCodeBook, bookKind);
            }
        }

        while (numSamplesProcessed != numSamplesToLoadAdj) {
            sampleFinished = 0;
            loopToPoint = 0;
            dmemUncompressedAddrOffset2 = 0;

            numFirstFrameSamplesToIgnore = synthState->samplePosInt & 0xF;
            numSamplesUntilEnd = sampleEndPos - synthState->samplePosInt;
            numSamplesToProcess = numSamplesToLoadAdj - numSamplesProcessed;

            if ((numFirstFrameSamplesToIgnore == 0) && !synthState->atLoopPoint) {
                numFirstFrameSamplesToIgnore = 16;
            }
            numSamplesInFirstFrame = 16 - numFirstFrameSamplesToIgnore;

            if (numSamplesToProcess < numSamplesUntilEnd) {
                numFramesToDecode = (s32)(numSamplesToProcess - numSamplesInFirstFrame + 16 - 1) / 16;
                numSamplesToDecode = numFramesToDecode * 16;
                numTrailingSamplesToIgnore = numSamplesInFirstFrame + numSamplesToDecode - numSamplesToProcess;
            } else {
                numSamplesToDecode = numSamplesUntilEnd - numSamplesInFirstFrame;
                numTrailingSamplesToIgnore = 0;
                if (numSamplesToDecode <= 0) {
                    numSamplesToDecode = 0;
                    numSamplesInFirstFrame = numSamplesUntilEnd;
                }
                numFramesToDecode = (numSamplesToDecode + 16 - 1) / 16;
                if (loopInfo->header.count != 0) {
                    if ((loopInfo->header.count == 2) && synthState->stopLoop) {
                        sampleFinished = 1;
                    } else {
                        loopToPoint = 1;
                    }
                } else {
                    sampleFinished = 1;
                }
            }

            switch (sample->codec) {
                case CODEC_ADPCM:
                    frameSize = 9;
                    skipInitialSamples = 16;
                    zeroOffset = 0;
                    break;

                case CODEC_SMALL_ADPCM:
                    frameSize = 5;
                    skipInitialSamples = 16;
                    zeroOffset = 0;
                    break;

                case 7:
                    frameSize = 4;
                    skipInitialSamples = 16;
                    zeroOffset = 0;
                    break;

                case CODEC_S8:
                    frameSize = 16;
                    skipInitialSamples = 16;
                    zeroOffset = 0;
                    break;

                case 4:
                    // Samples from a custom source (D_80122A28); (void *)-1 ends the note, NULL drops this update
                    customSamples = (void *)(intptr_t)-1;
                    if (D_80122A28 != NULL) {
                        customSamples = ((void *(*)(Sample *, s32, s8, s32))D_80122A28)(sample, numSamplesToLoadAdj,
                                                                                         flags, noteIndex);
                    }

                    if (customSamples == (void *)(intptr_t)-1) {
                        sampleFinished = 1;
                    } else if (customSamples == NULL) {
                        return cmd;
                    } else {
                        AudioSynth_LoadBuffer(cmd++, DMEM_UNCOMPRESSED_NOTE, (numSamplesToLoadAdj + 16) * 2, customSamples);
                        flags = 0;
                        skipBytes = 0;
                        numSamplesProcessed = numSamplesToLoadAdj;
                        dmemUncompressedAddrOffset1 = numSamplesToLoadAdj;
                    }
                    goto skip;

                case 2:
                case 6:
                    AudioSynth_ClearBuffer(cmd++, DMEM_UNCOMPRESSED_NOTE, (numSamplesToLoadAdj + 16) * 2);
                    flags = 0;
                    skipBytes = 0;
                    numSamplesProcessed = numSamplesToLoadAdj;
                    dmemUncompressedAddrOffset1 = numSamplesToLoadAdj;
                    goto skip;

                case 5:
                    streamSamples = func_8000C85C(sample, numSamplesToLoadAdj, flags, noteIndex);
                    flags = 0;
                    numSamplesProcessed = numSamplesToLoadAdj;
                    dmemUncompressedAddrOffset1 = numSamplesToLoadAdj;
                    if (streamSamples == NULL) {
                        AudioSynth_ClearBuffer(cmd++, DMEM_UNCOMPRESSED_NOTE, (numSamplesToLoadAdj + 16) * 2);
                    } else {
                        AudioSynth_LoadBuffer(cmd++, DMEM_UNCOMPRESSED_NOTE, (numSamplesToLoadAdj + 16) * 2,
                                      (void *)((uintptr_t)streamSamples & ~0xF));
                    }
                    skipBytes = (uintptr_t)streamSamples & 0xF;
                    goto skip;

                default:
                    break;
            }

            if (numFramesToDecode != 0) {
                frameIndex = (synthState->samplePosInt + skipInitialSamples - numFirstFrameSamplesToIgnore) / 16;
                sampleAddrOffset = frameIndex * frameSize;

                if (sample->medium == MEDIUM_RAM) {
                    samplesToLoadAddr = sampleAddr + (zeroOffset + sampleAddrOffset);
                } else if (gAudioContext.unk_2D28) {
                    return cmd;
                } else if (sample->medium == MEDIUM_UNK) {
                    return cmd;
                } else {
                    // PORT: a cartridge sample's address is its ROM offset
                    samplesToLoadAddr = AudioLoad_DmaSampleData((u32)(uintptr_t)(sampleAddr + (zeroOffset + sampleAddrOffset)),
                                                      ((numFramesToDecode * frameSize) + 16 + 0xF) & ~0xF, flags,
                                                      &synthState->sampleDmaIndex, sample->medium);
                }

                if (samplesToLoadAddr == NULL) {
                    return cmd;
                }

                sampleDataChunkSize = ((numFramesToDecode * frameSize) + 16 + 0xF) & ~0xF;
                sampleDataDmemAddr = DMEM_LEFT_CH - sampleDataChunkSize;
                sampleDataChunkAlignPad = (uintptr_t)samplesToLoadAddr & 0xF;
                aLoadBuffer_GS(cmd++, samplesToLoadAddr - sampleDataChunkAlignPad, sampleDataDmemAddr,
                               sampleDataChunkSize, PORT_ACMD_BE);
            } else {
                numSamplesToDecode = 0;
                sampleDataChunkAlignPad = 0;
            }

            if (synthState->atLoopPoint) {
                aSetLoop_GS(cmd++, sample->loop->predictorState);
                flags = 2;
                synthState->atLoopPoint = 0;
            }

            if (numSamplesProcessed == 0) {
                skipBytes = numFirstFrameSamplesToIgnore * 2;
            } else {
                dmemUncompressedAddrOffset2 = (dmemUncompressedAddrOffset1 + 16 + 0xF) & ~0xF;
            }

            switch (sample->codec) {
                case CODEC_ADPCM:
                    sampleDataDmemAddr = DMEM_LEFT_CH - (((numFramesToDecode * frameSize) + 16 + 0xF) & ~0xF);
                    aSetBuffer_GS(cmd++, 0, sampleDataDmemAddr + sampleDataChunkAlignPad,
                                  DMEM_UNCOMPRESSED_NOTE + dmemUncompressedAddrOffset2, numSamplesToDecode * 2);
                    aADPCMdec_GS(cmd++, flags, synthState->synthesisBuffers->adpcmState);
                    break;

                case CODEC_SMALL_ADPCM:
                    sampleDataDmemAddr = DMEM_LEFT_CH - (((numFramesToDecode * frameSize) + 16 + 0xF) & ~0xF);
                    aSetBuffer_GS(cmd++, 0, sampleDataDmemAddr + sampleDataChunkAlignPad,
                                  DMEM_UNCOMPRESSED_NOTE + dmemUncompressedAddrOffset2, numSamplesToDecode * 2);
                    aADPCMdec_GS(cmd++, flags | 4, synthState->synthesisBuffers->adpcmState);
                    break;

                case CODEC_S8:
                    sampleDataDmemAddr = DMEM_LEFT_CH - (((numFramesToDecode * frameSize) + 16 + 0xF) & ~0xF);
                    AudioSynth_SetBuffer(cmd++, 0, sampleDataDmemAddr + sampleDataChunkAlignPad,
                                  DMEM_UNCOMPRESSED_NOTE + dmemUncompressedAddrOffset2, numSamplesToDecode * 2);
                    AudioSynth_S8Dec(cmd++, flags, synthState->synthesisBuffers->adpcmState);
                    break;

                case 7:
                default:
                    break;
            }

            if (numSamplesProcessed != 0) {
                aDMEMMove_GS(cmd++,
                             DMEM_UNCOMPRESSED_NOTE + dmemUncompressedAddrOffset2 + (numFirstFrameSamplesToIgnore * 2),
                             DMEM_UNCOMPRESSED_NOTE + dmemUncompressedAddrOffset1,
                             (numSamplesToDecode + numSamplesInFirstFrame - numTrailingSamplesToIgnore) * 2);
            }

            numSamplesInThisIteration = numSamplesToDecode + numSamplesInFirstFrame - numTrailingSamplesToIgnore;

            numSamplesProcessed += numSamplesInThisIteration;

            switch (flags) {
                case 1:
                    skipBytes = 16 * 2;
                    dmemUncompressedAddrOffset1 = (numSamplesToDecode + 16) * 2;
                    break;

                case 2:
                    dmemUncompressedAddrOffset1 = numSamplesInThisIteration * 2 + dmemUncompressedAddrOffset1;
                    break;

                default:
                    if (dmemUncompressedAddrOffset1 != 0) {
                        dmemUncompressedAddrOffset1 = numSamplesInThisIteration * 2 + dmemUncompressedAddrOffset1;
                    } else {
                        dmemUncompressedAddrOffset1 = (numFirstFrameSamplesToIgnore + numSamplesInThisIteration) * 2;
                    }
                    break;
            }

            flags = 0;

        skip:
            if (sampleFinished) {
                AudioSynth_ClearBuffer(cmd++, DMEM_UNCOMPRESSED_NOTE + dmemUncompressedAddrOffset1,
                              (numSamplesToLoadAdj - numSamplesProcessed) * 2);
                finished = 1;
                note->sampleState.bitField0.finished = 1;
                AudioSynth_DisableSampleStates(updateIndex, noteIndex);
                break;
            } else if (loopToPoint) {
                synthState->atLoopPoint = 1;
                synthState->samplePosInt = loopInfo->header.start;
            } else {
                synthState->samplePosInt += numSamplesToProcess;
            }
        }

        switch (numParts) {
            case 1:
                sampleDmemBeforeResampling = DMEM_UNCOMPRESSED_NOTE + skipBytes;
                break;

            case 2:
                switch (curPart) {
                    case 0:
                        AudioSynth_InterL(cmd++, DMEM_UNCOMPRESSED_NOTE + skipBytes, DMEM_WET_TEMP,
                                      ((numSamplesToLoadAdj / 2) + 7) & ~7);
                        numSamplesToLoadFirstPart = numSamplesToLoadAdj;
                        sampleDmemBeforeResampling = DMEM_WET_TEMP;
                        if (finished) {
                            AudioSynth_ClearBuffer(cmd++, sampleDmemBeforeResampling + numSamplesToLoadFirstPart,
                                          numSamplesToLoadAdj + 16);
                        }
                        break;

                    case 1:
                        AudioSynth_InterL(cmd++, DMEM_UNCOMPRESSED_NOTE + skipBytes,
                                      DMEM_WET_TEMP + numSamplesToLoadFirstPart, ((numSamplesToLoadAdj / 2) + 7) & ~7);
                        break;

                    default:
                        break;
                }
                break;

            default:
                break;
        }
        if (finished) {
            break;
        }
    }

    flags = 0;
    if (sampleState->bitField0.needsInit == 1) {
        sampleState->bitField0.needsInit = 0;
        flags = 1;
    }

    cmd = AudioSynth_FinalResample(cmd, synthState, numSamplesPerUpdate * 2, frequencyFixedPoint, sampleDmemBeforeResampling,
                        flags);

    if (bookOffset == 3) {
        AudioSynth_UnkCmd19(cmd++, DMEM_TEMP, DMEM_TEMP, numSamplesPerUpdate * 2, 0);
    }

    gain = sampleState->gain;
    if (gain != 0) {
        if (gain < 0x10) {
            gain = 0x10;
        }
        AudioSynth_HiLoGain(cmd++, gain, DMEM_TEMP, 0, (numSamplesPerUpdate + 16) * 2);
    }

    filter = sampleState->filter;
    if (filter != NULL) {
        AudioSynth_LoadFilterSize(cmd++, numSamplesPerUpdate * 2, filter);
        AudioSynth_LoadFilterBuffer(cmd++, flags, DMEM_TEMP, synthState->synthesisBuffers->filterState);
    }

    if ((sampleState->haasEffectLeftDelaySize != 0) || (synthState->prevHaasEffectLeftDelaySize != 0)) {
        haasEffectDelaySide = 1;
    } else if ((sampleState->haasEffectRightDelaySize != 0) || (synthState->prevHaasEffectRightDelaySize != 0)) {
        haasEffectDelaySide = 2;
    } else {
        haasEffectDelaySide = 0;
    }

    if (gAudioContext.soundMode == 4) {
        if (sampleState->surroundEffectIndex != 0xFF) {
            cmd = AudioSynth_ApplySurroundEffect(cmd, sampleState, synthState, numSamplesPerUpdate, DMEM_TEMP, flags);
        }
    }

    cmd = AudioSynth_ProcessEnvelope(cmd, sampleState, synthState, numSamplesPerUpdate, DMEM_TEMP, haasEffectDelaySide, flags);

    if (sampleState->bitField1.useHaasEffect) {
        if (!(flags & 1)) {
            flags = 0;
        }
        cmd = AudioSynth_ApplyHaasEffect(cmd, sampleState, synthState, numSamplesPerUpdate * 2, flags, haasEffectDelaySide);
    }

    return cmd;
}

// Same code as Majora's Mask AudioSynth_ApplySurroundEffect.
Acmd *AudioSynth_ApplySurroundEffect(Acmd *cmd, NoteSampleState *sampleState, NoteSynthesisState *synthState, s32 numSamplesPerUpdate,
                    s32 haasDmem, s32 flags) {
    s32 wetGain;
    u16 dryGain;
    s32 dmem = DMEM_SURROUND_TEMP;
    s32 size = numSamplesPerUpdate * 2;
    f32 decayGain;

    AudioSynth_DMemMove(cmd++, haasDmem, DMEM_HAAS_TEMP, size);
    dryGain = synthState->surroundEffectGain;

    if (flags == 1) {
        aClearBuffer_GS(cmd++, dmem, sizeof(synthState->synthesisBuffers->combFilterState));
        synthState->surroundEffectGain = 0;
    } else {
        wetGain = (dryGain * synthState->curReverbVol) >> 7;
        aLoadBuffer_GS(cmd++, synthState->synthesisBuffers->combFilterState, dmem,
                       sizeof(synthState->synthesisBuffers->combFilterState), PORT_ACMD_NATIVE);
        aMix_GS(cmd++, size >> 4, dryGain, dmem, DMEM_LEFT_CH);
        aMix_GS(cmd++, size >> 4, dryGain ^ 0xFFFF, dmem, DMEM_RIGHT_CH);
        aMix_GS(cmd++, size >> 4, wetGain, dmem, DMEM_WET_LEFT_CH);
        aMix_GS(cmd++, size >> 4, wetGain ^ 0xFFFF, dmem, DMEM_WET_RIGHT_CH);
    }

    aSaveBuffer_GS(cmd++, (u16)(dmem + (u16)size), synthState->synthesisBuffers->combFilterState,
                   sizeof(synthState->synthesisBuffers->combFilterState));

    decayGain = (sampleState->targetVolLeft + sampleState->targetVolRight) * (1.0f / 8192.0f);
    if (decayGain > 1.0f) {
        decayGain = 1.0f;
    }
    decayGain = decayGain * D_8008F904[0 - sampleState->surroundEffectIndex];
    synthState->surroundEffectGain = (decayGain * 32767.0f + synthState->surroundEffectGain) / 2;

    AudioSynth_DMemMove(cmd++, DMEM_HAAS_TEMP, haasDmem, size);
    return cmd;
}

// Same code as Majora's Mask AudioSynth_FinalResample.
Acmd *AudioSynth_FinalResample(Acmd *cmd, NoteSynthesisState *synthState, s32 size, u16 pitch, u16 inpDmem, s32 resampleFlags) {
    if (pitch == 0) {
        AudioSynth_ClearBuffer(cmd++, DMEM_TEMP, size);
    } else {
        aSetBuffer_GS(cmd++, 0, inpDmem, DMEM_TEMP, size);
        aResample_GS(cmd++, resampleFlags, pitch, synthState->synthesisBuffers->finalResampleState);
    }
    return cmd;
}

// Same code as Majora's Mask AudioSynth_ProcessEnvelope. Sound mode 4 selects the per-voice pan table D_8008F708;
// D_8008FA50/D_8008FA54/D_8008FA58 are the left-delay, right-delay, and default envelope mixer DMEM destination words,
// and D_8008FA4C is the envelope mixer opcode word.
Acmd *AudioSynth_ProcessEnvelope(Acmd *cmd, NoteSampleState *sampleState, NoteSynthesisState *synthState, s32 numSamplesPerUpdate,
                    u16 dmemSrc, s32 haasEffectDelaySide, s32 flags) {
    u32 dmemDests;
    u16 curVolLeft;
    u16 targetVolLeft;
    s32 curReverbVol;
    u16 curVolRight;
    s16 targetReverbVol;
    s16 rampLeft;
    s16 rampRight;
    s16 rampReverb;
    s16 curReverbVolAndFlags;
    u16 targetVolRight;
    f32 defaultPanVolume;

    targetReverbVol = sampleState->targetReverbVol;

    curVolLeft = synthState->curVolLeft;
    curVolRight = synthState->curVolRight;

    targetVolLeft = sampleState->targetVolLeft;
    targetVolLeft <<= 4;
    targetVolRight = sampleState->targetVolRight;
    targetVolRight <<= 4;

    if ((gAudioContext.soundMode == 4) && (sampleState->surroundEffectIndex != 0xFF)) {
        defaultPanVolume = D_8008F708[sampleState->surroundEffectIndex];
        targetVolLeft *= defaultPanVolume;
        targetVolRight *= defaultPanVolume;
    }

    if (targetVolLeft != curVolLeft) {
        rampLeft = (targetVolLeft - curVolLeft) / (numSamplesPerUpdate >> 3);
    } else {
        rampLeft = 0;
    }

    if (targetVolRight != curVolRight) {
        rampRight = (targetVolRight - curVolRight) / (numSamplesPerUpdate >> 3);
    } else {
        rampRight = 0;
    }

    curReverbVolAndFlags = synthState->curReverbVol;
    curReverbVol = curReverbVolAndFlags & 0x7F;

    if (curReverbVolAndFlags != targetReverbVol) {
        rampReverb = (((targetReverbVol & 0x7F) - curReverbVol) << 9) / (numSamplesPerUpdate >> 3);
        synthState->curReverbVol = targetReverbVol;
    } else {
        rampReverb = 0;
    }

    synthState->curVolLeft = curVolLeft + (rampLeft * (numSamplesPerUpdate >> 3));
    synthState->curVolRight = curVolRight + (rampRight * (numSamplesPerUpdate >> 3));

    if (sampleState->bitField1.useHaasEffect) {
        AudioSynth_ClearBuffer(cmd++, DMEM_HAAS_TEMP, DMEM_1CH_SIZE);
        AudioSynth_EnvSetup1(cmd++, curReverbVol * 2, rampReverb, rampLeft, rampRight);
        AudioSynth_EnvSetup2(cmd++, curVolLeft, curVolRight);

        switch (haasEffectDelaySide) {
            case 1:
                // Store the left dry channel in a temp space to be delayed
                dmemDests = D_8008FA50;
                break;

            case 2:
                // Store the right dry channel in a temp space to be delayed
                dmemDests = D_8008FA54;
                break;

            default:
                dmemDests = D_8008FA58;
                break;
        }
    } else {
        aEnvSetup1_GS(cmd++, curReverbVol * 2, rampReverb, rampLeft, rampRight);
        aEnvSetup2_GS(cmd++, curVolLeft, curVolRight);
        dmemDests = D_8008FA58;
    }

    aEnvMixer_GS(cmd++, dmemSrc, numSamplesPerUpdate, (curReverbVolAndFlags & 0x80) >> 7,
                 sampleState->bitField0.strongReverbRight, sampleState->bitField0.strongReverbLeft,
                 sampleState->bitField0.strongRight, sampleState->bitField0.strongLeft, dmemDests, D_8008FA4C);

    return cmd;
}

// Close to Majora's Mask AudioSynth_ApplyHaasEffect; Stadium 2 clears the delay area with A_CLEARBUFF on the A_INIT
// path even when the delay size is 0.
Acmd *AudioSynth_ApplyHaasEffect(Acmd *cmd, NoteSampleState *sampleState, NoteSynthesisState *synthState, s32 size, s32 flags,
                    s32 haasEffectDelaySide) {
    u16 dmemDest;
    u16 pitch;
    u8 prevHaasEffectDelaySize;
    u8 haasEffectDelaySize;

    switch (haasEffectDelaySide) {
        case 1:
            // Delay the sample on the left channel
            dmemDest = DMEM_LEFT_CH;
            haasEffectDelaySize = sampleState->haasEffectLeftDelaySize;
            prevHaasEffectDelaySize = synthState->prevHaasEffectLeftDelaySize;
            synthState->prevHaasEffectRightDelaySize = 0;
            synthState->prevHaasEffectLeftDelaySize = haasEffectDelaySize;
            break;

        case 2:
            // Delay the sample on the right channel
            dmemDest = DMEM_RIGHT_CH;
            haasEffectDelaySize = sampleState->haasEffectRightDelaySize;
            prevHaasEffectDelaySize = synthState->prevHaasEffectRightDelaySize;
            synthState->prevHaasEffectRightDelaySize = haasEffectDelaySize;
            synthState->prevHaasEffectLeftDelaySize = 0;
            break;

        default:
            return cmd;
    }

    if (flags != 1) {
        // Slightly adjust the sample rate in order to fit a change in sample delay
        if (haasEffectDelaySize != prevHaasEffectDelaySize) {
            pitch = (((size << 15) / 2) - 1) / ((size + haasEffectDelaySize - prevHaasEffectDelaySize - 2) / 2);
            aSetBuffer_GS(cmd++, 0, DMEM_HAAS_TEMP, DMEM_TEMP, size + haasEffectDelaySize - prevHaasEffectDelaySize);
            aResampleZoh_GS(cmd++, pitch, 0);
        } else {
            aDMEMMove_GS(cmd++, DMEM_HAAS_TEMP, DMEM_TEMP, size);
        }

        if (prevHaasEffectDelaySize != 0) {
            aLoadBuffer_GS(cmd++, synthState->synthesisBuffers->haasEffectDelayState, DMEM_HAAS_TEMP,
                           ALIGN16(prevHaasEffectDelaySize), PORT_ACMD_NATIVE);
            aDMEMMove_GS(cmd++, DMEM_TEMP, DMEM_HAAS_TEMP + prevHaasEffectDelaySize,
                         size + haasEffectDelaySize - prevHaasEffectDelaySize);
        } else {
            aDMEMMove_GS(cmd++, DMEM_TEMP, DMEM_HAAS_TEMP, size + haasEffectDelaySize);
        }
    } else {
        // Just apply a delay directly
        aDMEMMove_GS(cmd++, DMEM_HAAS_TEMP, DMEM_TEMP, size);
        aClearBuffer_GS(cmd++, DMEM_HAAS_TEMP, haasEffectDelaySize);
        aDMEMMove_GS(cmd++, DMEM_TEMP, DMEM_HAAS_TEMP + haasEffectDelaySize, size);
    }

    if (haasEffectDelaySize) {
        // Save excess samples for the next update
        aSaveBuffer_GS(cmd++, DMEM_HAAS_TEMP + size, synthState->synthesisBuffers->haasEffectDelayState,
                       ALIGN16(haasEffectDelaySize));
    }

    aAddMixer_GS(cmd++, ALIGN64(size), DMEM_HAAS_TEMP, dmemDest, 0x7FFF);

    return cmd;
}
