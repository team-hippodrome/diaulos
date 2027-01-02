// The loader of Stadium 2's N64 sound driver (MM src/audio/lib/load.c).
// PORT: typed with the host structures of game/include/audio_lib.h; the decomp reached the context by N64 offset and
// kept addresses in s32. Two host changes:
// - Sound fonts. The N64 relocates a font in place (its offsets become addresses). The host builds the font's
//   instruments, drums, sound effects, samples, loops and books as host structures from the loaded bytes, which stay
//   as the ROM stores them (see AudioLoad_BuildFont). Envelopes, ADPCM codebooks and loop predictor states are read
//   in their big-endian form.
// - The audio tables (sequences, fonts, sample banks) are big-endian bytes in the lifted data; AudioLoad_Init puts
//   them in host order once. The sequence-to-font table stays big-endian (it mixes bytes and 16-bit offsets).
#include "global.h"
#include "audio_lib.h"
#include "audio_functions.h"
#include "mod_music.h" // PORT: Port_ModMusic_Started
#include "language_rom.h" // PORT: the announcer of a European ROM (the Options' VOICE row)
#include <stdlib.h>
#include <string.h>

extern AudioFrameDmaReq D_800D13B8[64];
extern AudioHeapInitSizes D_800A42A4;
extern s32 D_800D1300;
extern OSMesgQueue D_800D1320;
extern OSMesg D_800D1338[];
extern void *D_80122A20;
extern void *D_80122A28;
extern void *D_80122A2C;
extern s32 osTvType;

// Same code as Majora's Mask AudioLoad_Dma's caller in Stadium 2: queues a sample DMA for this audio frame
// (func_80013A8C issues them).
s32 func_80013A40(u32 devAddr, u8 *ramAddr, u32 size, s32 medium) {
    AudioFrameDmaReq *req;

    if (gAudioContext.curAudioFrameDmaCount == 64) {
        return -1;
    }
    req = &D_800D13B8[gAudioContext.curAudioFrameDmaCount++];
    req->devAddr = devAddr;
    req->ramAddr = ramAddr;
    req->size = size;
    req->medium = medium;
    return 0; // PORT: the decomp has no return on success; no caller reads it
}

// Issues the sample DMAs queued this audio frame.
void func_80013A8C(void) {
    AudioFrameDmaReq *req;
    u32 i;

    for (i = 0; i < (u32)gAudioContext.curAudioFrameDmaCount; i++) {
        req = &D_800D13B8[i];
        AudioLoad_Dma(&gAudioContext.curAudioFrameDmaIoMesgBuf[i], OS_MESG_PRI_NORMAL, OS_READ, req->devAddr,
                      req->ramAddr, req->size, &gAudioContext.curAudioFrameDmaQueue, req->medium, "BUFFER");
    }
    gAudioContext.curAudioFrameDmaCount = 0;
}

// Same code as Majora's Mask AudioLoad_DecreaseSampleDmaTtls.
void AudioLoad_DecreaseSampleDmaTtls(void) {
    u32 i;

    for (i = 0; i < gAudioContext.sampleDmaListSize1; i++) {
        SampleDma *dma = &gAudioContext.sampleDmas[i];

        if (dma->ttl != 0) {
            dma->ttl--;
            if (dma->ttl == 0) {
                dma->reuseIndex = gAudioContext.sampleDmaReuseQueue1WrPos;
                gAudioContext.sampleDmaReuseQueue1[gAudioContext.sampleDmaReuseQueue1WrPos] = i;
                gAudioContext.sampleDmaReuseQueue1WrPos++;
            }
        }
    }

    for (i = gAudioContext.sampleDmaListSize1; i < gAudioContext.sampleDmaCount; i++) {
        SampleDma *dma = &gAudioContext.sampleDmas[i];

        if (dma->ttl != 0) {
            dma->ttl--;
            if (dma->ttl == 0) {
                dma->reuseIndex = gAudioContext.sampleDmaReuseQueue2WrPos;
                gAudioContext.sampleDmaReuseQueue2[gAudioContext.sampleDmaReuseQueue2WrPos] = i;
                gAudioContext.sampleDmaReuseQueue2WrPos++;
            }
        }
    }

    gAudioContext.unused29B8 = 0;
}

// Close to Ocarina of Time AudioLoad_DmaSampleData: Stadium 2 checks only the remembered short-lived DMA, marks a
// fresh DMA with ttl 3 and queues it through func_80013A40.
void *AudioLoad_DmaSampleData(u32 devAddr, u32 size, s32 arg2, u8 *dmaIndexRef, s32 medium) {
    s32 hasDma = FALSE;
    SampleDma *dma;
    s32 bufferPos;
    u32 i;
    u32 dmaDevAddr;
    u32 dmaIndex;

    if ((arg2 != 0) || (*dmaIndexRef >= gAudioContext.sampleDmaListSize1)) {
        for (i = gAudioContext.sampleDmaListSize1; i < gAudioContext.sampleDmaCount; i++) {
            dma = &gAudioContext.sampleDmas[i];
            bufferPos = devAddr - dma->devAddr;
            if ((0 <= bufferPos) && ((u32)bufferPos <= dma->size - size)) {
                if ((dma->ttl == 0) &&
                    (gAudioContext.sampleDmaReuseQueue2RdPos != gAudioContext.sampleDmaReuseQueue2WrPos)) {
                    if (dma->reuseIndex != gAudioContext.sampleDmaReuseQueue2RdPos) {
                        gAudioContext.sampleDmaReuseQueue2[dma->reuseIndex] =
                            gAudioContext.sampleDmaReuseQueue2[gAudioContext.sampleDmaReuseQueue2RdPos];
                        gAudioContext
                            .sampleDmas[gAudioContext.sampleDmaReuseQueue2[gAudioContext.sampleDmaReuseQueue2RdPos]]
                            .reuseIndex = dma->reuseIndex;
                    }
                    gAudioContext.sampleDmaReuseQueue2RdPos++;
                }
                dma->ttl = 32;
                *dmaIndexRef = (u8)i;
                return &dma->ramAddr[devAddr - dma->devAddr];
            }
        }
        if ((gAudioContext.sampleDmaReuseQueue2RdPos != gAudioContext.sampleDmaReuseQueue2WrPos) && (arg2 != 0)) {
            dmaIndex = gAudioContext.sampleDmaReuseQueue2[gAudioContext.sampleDmaReuseQueue2RdPos];
            gAudioContext.sampleDmaReuseQueue2RdPos++;
            dma = &gAudioContext.sampleDmas[dmaIndex];
            hasDma = TRUE;
        }
    } else {
        dma = &gAudioContext.sampleDmas[*dmaIndexRef];
        bufferPos = devAddr - dma->devAddr;
        if ((0 <= bufferPos) && ((u32)bufferPos <= dma->size - size)) {
            if (dma->ttl == 0) {
                if (dma->reuseIndex != gAudioContext.sampleDmaReuseQueue1RdPos) {
                    gAudioContext.sampleDmaReuseQueue1[dma->reuseIndex] =
                        gAudioContext.sampleDmaReuseQueue1[gAudioContext.sampleDmaReuseQueue1RdPos];
                    gAudioContext
                        .sampleDmas[gAudioContext.sampleDmaReuseQueue1[gAudioContext.sampleDmaReuseQueue1RdPos]]
                        .reuseIndex = dma->reuseIndex;
                }
                gAudioContext.sampleDmaReuseQueue1RdPos++;
            }
            dma->ttl = 2;
            return dma->ramAddr + (devAddr - dma->devAddr);
        }
    }

    if (!hasDma) {
        if (gAudioContext.sampleDmaReuseQueue1RdPos == gAudioContext.sampleDmaReuseQueue1WrPos) {
            return NULL;
        }
        dmaIndex = gAudioContext.sampleDmaReuseQueue1[gAudioContext.sampleDmaReuseQueue1RdPos++];
        dma = &gAudioContext.sampleDmas[dmaIndex];
        hasDma = TRUE;
    }

    dmaDevAddr = devAddr & ~0xF;
    dma->ttl = 3;
    dma->devAddr = dmaDevAddr;
    dma->sizeUnused = dma->size;
    func_80013A40(dmaDevAddr, dma->ramAddr, dma->size, medium);
    *dmaIndexRef = dmaIndex;
    return (devAddr - dmaDevAddr) + dma->ramAddr;
}

// Same code as Ocarina of Time AudioLoad_InitSampleDmaBuffers.
void AudioLoad_InitSampleDmaBuffers(s32 numNotes) {
    SampleDma *dma;
    s32 i;
    s32 t2;
    s32 j;

    gAudioContext.sampleDmaBufSize = gAudioContext.sampleDmaBufSize1;
    gAudioContext.sampleDmas = AudioHeap_Alloc(&gAudioContext.miscPool, 4 * gAudioContext.numNotes * sizeof(SampleDma) *
                                                                         gAudioContext.audioBufferParameters.specUnk4);
    t2 = 3 * gAudioContext.numNotes * gAudioContext.audioBufferParameters.specUnk4;
    for (i = 0; i < t2; i++) {
        dma = &gAudioContext.sampleDmas[gAudioContext.sampleDmaCount];
        dma->ramAddr = AudioHeap_AllocAttemptExternal(&gAudioContext.miscPool, gAudioContext.sampleDmaBufSize);
        if (dma->ramAddr == NULL) {
            break;
        } else {
            AudioHeap_WritebackAndUncache(dma->ramAddr, gAudioContext.sampleDmaBufSize);
            dma->size = gAudioContext.sampleDmaBufSize;
            dma->devAddr = 0;
            dma->sizeUnused = 0;
            dma->unused = 0;
            dma->ttl = 0;
            gAudioContext.sampleDmaCount++;
        }
    }

    for (i = 0; (u32)i < gAudioContext.sampleDmaCount; i++) {
        gAudioContext.sampleDmaReuseQueue1[i] = i;
        gAudioContext.sampleDmas[i].reuseIndex = i;
    }

    for (i = gAudioContext.sampleDmaCount; i < 0x100; i++) {
        gAudioContext.sampleDmaReuseQueue1[i] = 0;
    }

    gAudioContext.sampleDmaReuseQueue1RdPos = 0;
    gAudioContext.sampleDmaReuseQueue1WrPos = gAudioContext.sampleDmaCount;
    gAudioContext.sampleDmaListSize1 = gAudioContext.sampleDmaCount;
    gAudioContext.sampleDmaBufSize = gAudioContext.sampleDmaBufSize2;

    for (j = 0; j < gAudioContext.numNotes; j++) {
        dma = &gAudioContext.sampleDmas[gAudioContext.sampleDmaCount];
        dma->ramAddr = AudioHeap_AllocAttemptExternal(&gAudioContext.miscPool, gAudioContext.sampleDmaBufSize);
        if (dma->ramAddr == NULL) {
            break;
        } else {
            AudioHeap_WritebackAndUncache(dma->ramAddr, gAudioContext.sampleDmaBufSize);
            dma->size = gAudioContext.sampleDmaBufSize;
            dma->devAddr = 0;
            dma->sizeUnused = 0;
            dma->unused = 0;
            dma->ttl = 0;
            gAudioContext.sampleDmaCount++;
        }
    }

    for (i = gAudioContext.sampleDmaListSize1; (u32)i < gAudioContext.sampleDmaCount; i++) {
        gAudioContext.sampleDmaReuseQueue2[i - gAudioContext.sampleDmaListSize1] = i;
        gAudioContext.sampleDmas[i].reuseIndex = i - gAudioContext.sampleDmaListSize1;
    }

    for (i = gAudioContext.sampleDmaCount; i < 0x100; i++) {
        gAudioContext.sampleDmaReuseQueue2[i] = gAudioContext.sampleDmaListSize1;
    }

    gAudioContext.sampleDmaReuseQueue2RdPos = 0;
    gAudioContext.sampleDmaReuseQueue2WrPos = gAudioContext.sampleDmaCount - gAudioContext.sampleDmaListSize1;
}

// Same code as Majora's Mask AudioLoad_IsFontLoadComplete.
s32 AudioLoad_IsFontLoadComplete(s32 fontId) {
    if (fontId == 0xFF) {
        return TRUE;
    }
    if (gAudioContext.fontLoadStatus[fontId] >= 2) {
        return TRUE;
    }
    if (gAudioContext.fontLoadStatus[AudioLoad_GetRealTableIndex(1, fontId)] >= 2) {
        return TRUE;
    }
    return FALSE;
}

// Same code as Majora's Mask AudioLoad_IsSeqLoadComplete.
s32 AudioLoad_IsSeqLoadComplete(s32 seqId) {
    if (seqId == 0xFF) {
        return TRUE;
    }
    if (gAudioContext.seqLoadStatus[seqId] >= 2) {
        return TRUE;
    }
    if (gAudioContext.seqLoadStatus[AudioLoad_GetRealTableIndex(0, seqId)] >= 2) {
        return TRUE;
    }
    return FALSE;
}

// Same code as Majora's Mask AudioLoad_IsSampleLoadComplete.
s32 AudioLoad_IsSampleLoadComplete(s32 sampleBankId) {
    if (sampleBankId == 0xFF) {
        return TRUE;
    }
    if (gAudioContext.sampleFontLoadStatus[sampleBankId] >= 2) {
        return TRUE;
    }
    if (gAudioContext.sampleFontLoadStatus[AudioLoad_GetRealTableIndex(2, sampleBankId)] >= 2) {
        return TRUE;
    }
    return FALSE;
}

// Same code as Majora's Mask AudioLoad_SetFontLoadStatus.
void AudioLoad_SetFontLoadStatus(s32 fontId, s32 loadStatus) {
    if ((fontId != 0xFF) && (gAudioContext.fontLoadStatus[fontId] != 5)) {
        gAudioContext.fontLoadStatus[fontId] = loadStatus;
    }
}

// Same code as Majora's Mask AudioLoad_SetSeqLoadStatus.
void AudioLoad_SetSeqLoadStatus(s32 seqId, s32 loadStatus) {
    if ((seqId != 0xFF) && (gAudioContext.seqLoadStatus[seqId] != 5)) {
        gAudioContext.seqLoadStatus[seqId] = loadStatus;
    }
}

// Same code as Majora's Mask AudioLoad_SetSampleFontLoadStatusAndApplyCaches.
void AudioLoad_SetSampleFontLoadStatusAndApplyCaches(s32 sampleBankId, s32 loadStatus) {
    if (sampleBankId != 0xFF) {
        if (gAudioContext.sampleFontLoadStatus[sampleBankId] != 5) {
            gAudioContext.sampleFontLoadStatus[sampleBankId] = loadStatus;
        }

        if ((gAudioContext.sampleFontLoadStatus[sampleBankId] == 5) ||
            (gAudioContext.sampleFontLoadStatus[sampleBankId] == 2)) {
            AudioHeap_ApplySampleBankCache(sampleBankId);
        }
    }
}

// Same code as Majora's Mask AudioLoad_SetSampleFontLoadStatus.
void AudioLoad_SetSampleFontLoadStatus(s32 sampleBankId, s32 loadStatus) {
    if ((sampleBankId != 0xFF) && (gAudioContext.sampleFontLoadStatus[sampleBankId] != 5)) {
        gAudioContext.sampleFontLoadStatus[sampleBankId] = loadStatus;
    }
}

// Same code as Majora's Mask AudioLoad_InitTable.
void AudioLoad_InitTable(AudioTable *table, u32 romAddr, u16 unkMediumParam) {
    s32 i;

    table->unkMediumParam = unkMediumParam;
    table->romAddr = romAddr;

    for (i = 0; i < table->numEntries; i++) {
        if ((table->entries[i].size != 0) && (table->entries[i].medium == MEDIUM_CART)) {
            table->entries[i].romAddr += romAddr;
        }
    }
}

// The sequence-to-fonts table (big-endian): a 16-bit offset per sequence to a count byte and that many font ids.
static u8 *AudioLoad_SeqFontList(s32 seqId, s32 *outNumFonts) {
    s32 index = Port_ReadBE16(&gAudioContext.sequenceFontTable[seqId * 2]);

    *outNumFonts = gAudioContext.sequenceFontTable[index++];
    return &gAudioContext.sequenceFontTable[index];
}

// Same code as Majora's Mask AudioLoad_SyncLoadSeqFonts: loads the sequence's fonts, the last one is the default.
void *AudioLoad_SyncLoadSeqFonts(s32 seqId, u32 *outDefaultFontId) {
    s32 numFonts;
    u8 *fonts = AudioLoad_SeqFontList(seqId, &numFonts);
    void *soundFontData = NULL;
    s32 fontId = 0xFF;

    while (numFonts > 0) {
        fontId = *fonts++;
        soundFontData = AudioLoad_SyncLoadFont(fontId);
        numFonts--;
    }

    *outDefaultFontId = fontId;
    return soundFontData;
}

// Same code as Majora's Mask AudioLoad_SyncLoadSeqParts.
void AudioLoad_SyncLoadSeqParts(s32 seqId, s32 arg1, s32 arg2, OSMesgQueue *arg3) {
    u32 defaultFontId;

    if (arg1 & 2) {
        AudioLoad_SyncLoadSeqFonts(seqId, &defaultFontId);
    }
    if (arg1 & 1) {
        AudioLoad_SyncLoadSeq(seqId);
    }
    if (arg2 != 0) {
        osSendMesg(arg3, (OSMesg)(uintptr_t)(arg2 << 24), OS_MESG_NOBLOCK);
    }
}

// Same code as Majora's Mask AudioLoad_SyncLoadSample.
s32 AudioLoad_SyncLoadSample(Sample *sample, s32 fontId) {
    u8 *sampleAddr;

    if (sample->isRelocated == 1) {
        if (sample->medium != MEDIUM_RAM) {
            sampleAddr = AudioHeap_AllocSampleCache(sample->size, fontId, sample->sampleAddr, sample->medium, 1);
            if (sampleAddr == NULL) {
                return -1;
            }

            if (sample->medium == MEDIUM_UNK) {
                AudioLoad_SyncDmaUnkMedium((uintptr_t)sample->sampleAddr, sampleAddr, sample->size,
                              gAudioContext.sampleBankTable->unkMediumParam);
            } else {
                AudioLoad_SyncDma((uintptr_t)sample->sampleAddr, sampleAddr, sample->size, sample->medium);
            }
            sample->medium = MEDIUM_RAM;
            sample->sampleAddr = sampleAddr;
        }
    }
    return 0; // PORT: the decomp has no return on the success path; callers ignore the value
}

// Same code as Majora's Mask AudioLoad_SyncLoadInstrument (instId 0x7F loads drum drumId).
s32 AudioLoad_SyncLoadInstrument(s32 fontId, s32 instId, s32 drumId) {
    if (instId < 0x7F) {
        Instrument *instrument = AudioPlayback_GetInstrumentInner(fontId, instId);

        if (instrument == NULL) {
            return -1;
        }
        if (instrument->normalRangeLo != 0) {
            AudioLoad_SyncLoadSample(instrument->lowPitchTunedSample.sample, fontId);
        }
        AudioLoad_SyncLoadSample(instrument->normalPitchTunedSample.sample, fontId);
        if (instrument->normalRangeHi != 0x7F) {
            return AudioLoad_SyncLoadSample(instrument->highPitchTunedSample.sample, fontId); // PORT: v0
        }
    } else if (instId == 0x7F) {
        Drum *drum = AudioPlayback_GetDrum(fontId, drumId);

        if (drum == NULL) {
            return -1;
        }
        AudioLoad_SyncLoadSample(drum->tunedSample.sample, fontId);
        return 0;
    }
    return 0; // PORT: the decomp has no return here; the thread command that calls it ignores the value
}

// Same code as Majora's Mask AudioLoad_AsyncLoad.
void AudioLoad_AsyncLoad(s32 tableType, s32 id, s32 nChunks, s32 retData, OSMesgQueue *retQueue) {
    if (AudioLoad_AsyncLoadInner(tableType, id, nChunks, retData, retQueue) == NULL) {
        osSendMesg(retQueue, (OSMesg)(uintptr_t)0xFFFFFFFF, OS_MESG_NOBLOCK);
    }
}

// Same code as Majora's Mask AudioLoad_AsyncLoadSeq.
void AudioLoad_AsyncLoadSeq(s32 seqId, s32 arg1, s32 retData, OSMesgQueue *retQueue) {
    AudioLoad_AsyncLoad(0, seqId, 0, retData, retQueue);
}

// Same code as Majora's Mask AudioLoad_AsyncLoadSampleBank.
void AudioLoad_AsyncLoadSampleBank(s32 sampleBankId, s32 arg1, s32 retData, OSMesgQueue *retQueue) {
    AudioLoad_AsyncLoad(2, sampleBankId, 0, retData, retQueue);
}

// Same code as Majora's Mask AudioLoad_AsyncLoadFont.
void AudioLoad_AsyncLoadFont(s32 fontId, s32 arg1, s32 retData, OSMesgQueue *retQueue) {
    AudioLoad_AsyncLoad(1, fontId, 0, retData, retQueue);
}

// Same code as Majora's Mask AudioLoad_GetFontsForSequence: the sequence's font ids, or NULL if it has none.
u8 *AudioLoad_GetFontsForSequence(s32 seqId, u32 *outNumFonts) {
    s32 numFonts;
    u8 *fonts = AudioLoad_SeqFontList(seqId, &numFonts);

    *outNumFonts = numFonts;
    if (numFonts == 0) {
        return NULL;
    }
    return fonts;
}

// Same code as Majora's Mask AudioLoad_DiscardSeqFonts.
void AudioLoad_DiscardSeqFonts(s32 seqId) {
    s32 numFonts;
    u8 *fonts = AudioLoad_SeqFontList(seqId, &numFonts);
    s32 fontId;

    while (numFonts > 0) {
        numFonts--;
        fontId = AudioLoad_GetRealTableIndex(1, *fonts++);
        if (AudioHeap_SearchPermanentCache(1, fontId) == NULL) {
            AudioLoad_DiscardFont(fontId);
            AudioLoad_SetFontLoadStatus(fontId, 0);
        }
    }
}

// Same code as Majora's Mask AudioLoad_DiscardFont.
void AudioLoad_DiscardFont(s32 fontId) {
    u32 i;
    AudioCache *pool = &gAudioContext.fontCache;
    AudioPersistentCache *persistent;

    if (fontId == pool->temporary.entries[0].id) {
        pool->temporary.entries[0].id = -1;
    } else if (fontId == pool->temporary.entries[1].id) {
        pool->temporary.entries[1].id = -1;
    }

    persistent = &pool->persistent;
    for (i = 0; i < persistent->numEntries; i++) {
        if (fontId == persistent->entries[i].id) {
            persistent->entries[i].id = -1;
        }
    }

    AudioHeap_DiscardFont(fontId);
}

// Same code as Majora's Mask func_8018FA60: sets the address or size of a table entry held in RAM (medium 5).
// PORT: the entry's address is a u32; a host RAM address cannot be stored there, so medium 5 loads are refused
// (AudioLoad_SyncLoad / AudioLoad_AsyncLoadInner). Stadium 2 is not known to use them.
void func_800149A8(s32 tableType, s32 id, s32 type, s32 data) {
    AudioTableEntry *entry = &AudioLoad_GetLoadTable(tableType)->entries[id];

    if (entry->medium == MEDIUM_RAM_UNLOADED) {
        switch (type) {
            case 0:
                entry->romAddr = data;
                return;
            case 1:
                entry->size = data;
                break;
        }
    }
}

// Same code as Majora's Mask AudioLoad_SyncInitSeqPlayer.
s32 AudioLoad_SyncInitSeqPlayer(s32 playerIndex, s32 seqId, s32 arg2) {
    if (gAudioContext.resetTimer != 0) {
        return 0;
    }
    AUDIO_SEQ_PLAYER(playerIndex)->skipTicks = 0;
    return AudioLoad_SyncInitSeqPlayerInternal(playerIndex, seqId, arg2);
}

// Same code as Majora's Mask AudioLoad_SyncInitSeqPlayerSkipTicks.
s32 AudioLoad_SyncInitSeqPlayerSkipTicks(s32 playerIndex, s32 seqId, s32 skipTicks) {
    if (gAudioContext.resetTimer != 0) {
        return 0;
    }
    AUDIO_SEQ_PLAYER(playerIndex)->skipTicks = skipTicks;
    return AudioLoad_SyncInitSeqPlayerInternal(playerIndex, seqId, 0);
}

// Same code as Majora's Mask AudioLoad_SyncInitSeqPlayerInternal.
s32 AudioLoad_SyncInitSeqPlayerInternal(s32 playerIndex, s32 seqId, s32 arg2) {
    SequencePlayer *seqPlayer = AUDIO_SEQ_PLAYER(playerIndex);
    u8 *seqData;
    s32 numFonts;
    u8 *fonts;
    s32 fontId;

    AudioScript_SequencePlayerDisable(seqPlayer);

    fontId = 0xFF;
    fonts = AudioLoad_SeqFontList(seqId, &numFonts);
    while (numFonts > 0) {
        fontId = *fonts++;
        AudioLoad_SyncLoadFont(fontId);
        numFonts--;
    }

    seqData = AudioLoad_SyncLoadSeq(seqId);
    if (seqData == NULL) {
        return 0;
    }

    AudioScript_ResetSequencePlayer(seqPlayer);
    seqPlayer->seqId = seqId;
    if (fontId != 0xFF) {
        seqPlayer->defaultFont = AudioLoad_GetRealTableIndex(1, fontId);
    } else {
        seqPlayer->defaultFont = 0xFF;
    }
    seqPlayer->seqData = seqData;
    seqPlayer->scriptState.pc = seqData;
    seqPlayer->enabled = TRUE;
    seqPlayer->scriptState.depth = 0;
    seqPlayer->delay = 0;
    seqPlayer->finished = FALSE;
    seqPlayer->playerIndex = playerIndex;
    if (playerIndex == 0) {
        Port_ModMusic_Started(seqId - 0x27); // PORT: a mod's music file can take the song's place (mod_music.h)
    }
    return 0; // PORT: v0 held the last call's result; only AudioLoad_SyncInitSeqPlayer / AudioLoad_SyncInitSeqPlayerSkipTicks forward it and their
              // callers discard it
}

// Same code as Majora's Mask AudioLoad_SyncLoadSeq.
u8 *AudioLoad_SyncLoadSeq(s32 seqId) {
    s32 didAllocate;

    if (gAudioContext.seqLoadStatus[AudioLoad_GetRealTableIndex(0, seqId)] == 1) {
        return NULL;
    }
    return AudioLoad_SyncLoad(0, seqId, &didAllocate);
}

// Same code as Majora's Mask AudioLoad_GetSampleBank.
uintptr_t AudioLoad_GetSampleBank(u32 sampleBankId, u32 *outMedium) {
    return AudioLoad_TrySyncLoadSampleBank(sampleBankId, outMedium, TRUE);
}

// Same code as Majora's Mask AudioLoad_TrySyncLoadSampleBank: the bank's RAM address (outMedium RAM) or its ROM
// address (outMedium the table's medium).
uintptr_t AudioLoad_TrySyncLoadSampleBank(u32 sampleBankId, u32 *outMedium, s32 noLoad) {
    void *ramAddr;
    AudioTable *sampleBankTable;
    u32 realTableId = AudioLoad_GetRealTableIndex(2, sampleBankId);
    s8 cachePolicy;
    s32 didAllocate;

    sampleBankTable = AudioLoad_GetLoadTable(2);
    ramAddr = AudioLoad_SearchCaches(2, realTableId);
    if (ramAddr != NULL) {
        if (gAudioContext.sampleFontLoadStatus[realTableId] != 1) {
            AudioLoad_SetSampleFontLoadStatus(realTableId, 2);
        }
        *outMedium = MEDIUM_RAM;
        return (uintptr_t)ramAddr;
    }

    cachePolicy = sampleBankTable->entries[sampleBankId].cachePolicy;
    if ((cachePolicy == 4) || (noLoad == TRUE)) {
        *outMedium = sampleBankTable->entries[sampleBankId].medium;
        return sampleBankTable->entries[realTableId].romAddr;
    }

    ramAddr = AudioLoad_SyncLoad(2, sampleBankId, &didAllocate);
    if (ramAddr != NULL) {
        *outMedium = MEDIUM_RAM;
        return (uintptr_t)ramAddr;
    }

    *outMedium = sampleBankTable->entries[sampleBankId].medium;
    return sampleBankTable->entries[realTableId].romAddr;
}

// The sample banks a font's samples are relocated against (MM AudioLoad_SyncLoadFont's set-up).
static void AudioLoad_GetBankReloc(s32 fontId, SampleBankRelocInfo *reloc, s32 noLoad) {
    reloc->sampleBankId1 = gAudioContext.soundFontList[fontId].sampleBankId1;
    reloc->sampleBankId2 = gAudioContext.soundFontList[fontId].sampleBankId2;
    if (reloc->sampleBankId1 != 0xFF) {
        reloc->baseAddr1 = AudioLoad_TrySyncLoadSampleBank(reloc->sampleBankId1, &reloc->medium1, noLoad);
    } else {
        reloc->baseAddr1 = 0;
    }
    if (reloc->sampleBankId2 != 0xFF) {
        reloc->baseAddr2 = AudioLoad_TrySyncLoadSampleBank(reloc->sampleBankId2, &reloc->medium2, noLoad);
    } else {
        reloc->baseAddr2 = 0;
    }
}

// Same code as Majora's Mask AudioLoad_SyncLoadFont.
void *AudioLoad_SyncLoadFont(s32 fontId) {
    void *fontData;
    s32 didAllocate;
    SampleBankRelocInfo sampleBankReloc;
    s32 realFontId = AudioLoad_GetRealTableIndex(1, fontId);

    if (gAudioContext.fontLoadStatus[realFontId] == 1) {
        return NULL;
    }

    AudioLoad_GetBankReloc(realFontId, &sampleBankReloc, FALSE);

    fontData = AudioLoad_SyncLoad(1, fontId, &didAllocate);
    if (fontData == NULL) {
        return NULL;
    }
    if (didAllocate == TRUE) {
        AudioLoad_RelocateFontAndPreloadSamples(realFontId, fontData, &sampleBankReloc, FALSE);
    }

    return fontData;
}

// Same code as Majora's Mask AudioLoad_SyncLoad.
void *AudioLoad_SyncLoad(s32 tableType, s32 id, s32 *didAllocate) {
    u32 size;
    AudioTable *table;
    s32 medium;
    s32 loadStatus;
    u32 romAddr;
    s32 cachePolicy;
    void *ramAddr;
    u32 realId;

    realId = AudioLoad_GetRealTableIndex(tableType, id);
    ramAddr = AudioLoad_SearchCaches(tableType, realId);
    if (ramAddr != NULL) {
        *didAllocate = FALSE;
        loadStatus = 2;
    } else {
        table = AudioLoad_GetLoadTable(tableType);
        size = table->entries[realId].size;
        size = ALIGN16(size);
        medium = table->entries[id].medium;
        cachePolicy = table->entries[id].cachePolicy;
        romAddr = table->entries[realId].romAddr;
        switch (cachePolicy) {
            case 0:
                ramAddr = AudioHeap_AllocPermanent(tableType, realId, size);
                if (ramAddr == NULL) {
                    return ramAddr;
                }
                break;

            case 1:
                ramAddr = AudioHeap_AllocCached(tableType, size, 1, realId);
                if (ramAddr == NULL) {
                    return ramAddr;
                }
                break;

            case 2:
                ramAddr = AudioHeap_AllocCached(tableType, size, 0, realId);
                if (ramAddr == NULL) {
                    return ramAddr;
                }
                break;

            case 3:
            case 4:
                ramAddr = AudioHeap_AllocCached(tableType, size, 2, realId);
                if (ramAddr == NULL) {
                    return ramAddr;
                }
                break;
        }

        *didAllocate = TRUE;

        if (medium == MEDIUM_RAM_UNLOADED) {
            // PORT: romAddr would be an N64 RAM address (see func_800149A8); not available on the host.
            return NULL;
        } else if (medium == MEDIUM_UNK) {
            AudioLoad_SyncDmaUnkMedium(romAddr, ramAddr, size, (s16)table->unkMediumParam);
        } else {
            AudioLoad_SyncDma(romAddr, ramAddr, size, medium);
        }

        loadStatus = (cachePolicy == 0) ? 5 : 2;
    }

    switch (tableType) {
        case 0:
            AudioLoad_SetSeqLoadStatus(realId, loadStatus);
            break;

        case 1:
            AudioLoad_SetFontLoadStatus(realId, loadStatus);
            break;

        case 2:
            AudioLoad_SetSampleFontLoadStatusAndApplyCaches(realId, loadStatus);
            break;

        default:
            break;
    }

    return ramAddr;
}

// Same code as Majora's Mask AudioLoad_GetRealTableIndex (an entry of size 0 points at another).
u32 AudioLoad_GetRealTableIndex(s32 tableType, u32 id) {
    AudioTable *table = AudioLoad_GetLoadTable(tableType);

    if (table->entries[id].size == 0) {
        id = table->entries[id].romAddr;
    }
    return id;
}

// Same code as Majora's Mask AudioLoad_SearchCaches.
void *AudioLoad_SearchCaches(s32 tableType, s32 id) {
    void *ramAddr;

    ramAddr = AudioHeap_SearchPermanentCache(tableType, id);
    if (ramAddr != NULL) {
        return ramAddr;
    }
    ramAddr = AudioHeap_SearchCaches(tableType, 2, id);
    if (ramAddr != NULL) {
        return ramAddr;
    }
    return NULL;
}

// Same code as Majora's Mask AudioLoad_GetLoadTable.
AudioTable *AudioLoad_GetLoadTable(s32 tableType) {
    AudioTable *table;

    switch (tableType) {
        case 0:
            table = gAudioContext.sequenceTable;
            break;
        case 1:
            table = gAudioContext.soundFontTable;
            break;
        case 2:
            table = gAudioContext.sampleBankTable;
            break;
        default:
            table = NULL;
            break;
    }
    return table;
}

// ---- PORT: host sound fonts ------------------------------------------------------------------------------------
// A font's raw bytes (as loaded from the ROM, big-endian) hold offsets from the font's start:
//   u32 drums offset, u32 sound effects offset, u32 instrument offsets[numInstruments]
//   drum (0x10):        u8 decayIndex, u8 pan, u8 isRelocated, pad, u32 sample, f32 tuning, u32 envelope
//   instrument (0x20):  u8 isRelocated, u8 rangeLo, u8 rangeHi, u8 decayIndex, u32 envelope, 3 x {u32 sample, f32 tuning}
//   sound effect (8):   u32 sample, f32 tuning
//   sample (0x10):      u32 bits (codec, medium, flags, size), u32 bank offset, u32 loop, u32 book
//   loop (0x10, + 0x20 predictor state when count != 0), book (s32 order, s32 numPredictors, s16 codebook[])
// The host structures are built in one allocation per font load. A font's previous build is kept for one more load
// (notes may still point at its samples while the new one is set up) and freed after that.

typedef struct AudioHostFont {
    u8 *arena;
    size_t size;
    size_t used;
} AudioHostFont;

static AudioHostFont sHostFonts[100][2]; // current and previous build per font

static void *AudioLoad_HostAlloc(AudioHostFont *font, size_t size) {
    void *ptr;

    size = (size + 15) & ~(size_t)15;
    if (font->used + size > font->size) {
        fprintf(stderr, "[audio] font arena overflow\n");
        return NULL;
    }
    ptr = font->arena + font->used;
    font->used += size;
    return ptr;
}

#define AUDIO_FONT_MAX_SAMPLES 2048 // some fonts have more than 256 distinct samples

typedef struct AudioFontBuild {
    AudioHostFont *font;
    u8 *raw;
    u32 rawSize;
    SampleBankRelocInfo *reloc;
    u32 sampleOffsets[AUDIO_FONT_MAX_SAMPLES];
    Sample *samples[AUDIO_FONT_MAX_SAMPLES];
    s32 numSamples;
} AudioFontBuild;

static u32 AudioLoad_RawU32(AudioFontBuild *build, u32 offset) {
    return Port_ReadBE32(build->raw + offset);
}

static f32 AudioLoad_RawF32(AudioFontBuild *build, u32 offset) {
    u32 bits = Port_ReadBE32(build->raw + offset);
    f32 value;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

// Builds (once per font load) the host Sample at raw offset `offset`: MM AudioLoad_RelocateSample.
static Sample *AudioLoad_BuildSample(AudioFontBuild *build, u32 offset) {
    Sample *sample;
    u32 bits;
    u32 loopOffset;
    u32 bookOffset;
    s32 i;

    for (i = 0; i < build->numSamples; i++) {
        if (build->sampleOffsets[i] == offset) {
            return build->samples[i];
        }
    }
    if (build->numSamples == AUDIO_FONT_MAX_SAMPLES) {
        fprintf(stderr, "[audio] font has more than %d samples\n", AUDIO_FONT_MAX_SAMPLES);
        return NULL;
    }

    sample = AudioLoad_HostAlloc(build->font, sizeof(Sample));
    if (sample == NULL) {
        return NULL;
    }
    build->sampleOffsets[build->numSamples] = offset;
    build->samples[build->numSamples++] = sample;

    bits = AudioLoad_RawU32(build, offset);
    sample->unk_0 = (bits >> 31) & 1;
    sample->codec = (bits >> 28) & 7;
    sample->medium = (bits >> 26) & 3;
    sample->unk_bit26 = (bits >> 25) & 1;
    sample->isRelocated = (bits >> 24) & 1;
    sample->size = bits & 0xFFFFFF;
    sample->sampleAddr = (u8 *)(uintptr_t)AudioLoad_RawU32(build, offset + 4);
    loopOffset = AudioLoad_RawU32(build, offset + 8);
    bookOffset = AudioLoad_RawU32(build, offset + 12);
    sample->loop = NULL;
    sample->book = NULL;

    if ((sample->size != 0) && (sample->isRelocated != 1)) {
        AdpcmLoop *loop = AudioLoad_HostAlloc(build->font, sizeof(AdpcmLoop));
        u32 order;
        u32 numPredictors;
        AdpcmBook *book;

        if (loop != NULL) {
            loop->header.start = AudioLoad_RawU32(build, loopOffset);
            loop->header.loopEnd = AudioLoad_RawU32(build, loopOffset + 4);
            loop->header.count = AudioLoad_RawU32(build, loopOffset + 8);
            loop->header.sampleEnd = AudioLoad_RawU32(build, loopOffset + 12);
            if ((loop->header.count != 0) && (loopOffset + 0x30 <= build->rawSize)) {
                memcpy(loop->predictorState, build->raw + loopOffset + 0x10, sizeof(loop->predictorState));
            } else {
                memset(loop->predictorState, 0, sizeof(loop->predictorState));
            }
        }
        sample->loop = loop;

        order = AudioLoad_RawU32(build, bookOffset);
        numPredictors = AudioLoad_RawU32(build, bookOffset + 4);
        if ((order > 16) || (numPredictors > 16)) {
            order = numPredictors = 0;
        }
        book = AudioLoad_HostAlloc(build->font, sizeof(AdpcmBookHeader) + order * numPredictors * 16);
        if (book != NULL) {
            book->header.order = order;
            book->header.numPredictors = numPredictors;
            memcpy(book->codeBook, build->raw + bookOffset + 8, order * numPredictors * 16);
        }
        sample->book = book;

        switch (sample->medium) {
            case 0:
                sample->sampleAddr = (u8 *)((uintptr_t)sample->sampleAddr + build->reloc->baseAddr1);
                sample->medium = build->reloc->medium1;
                break;

            case 1:
                sample->sampleAddr = (u8 *)((uintptr_t)sample->sampleAddr + build->reloc->baseAddr2);
                sample->medium = build->reloc->medium2;
                break;

            case 2:
            case 3:
                break;
        }

        sample->isRelocated = TRUE;

        if (sample->unk_bit26 && (sample->medium != MEDIUM_RAM)) {
            gAudioContext.usedSamples[gAudioContext.numUsedSamples++] = sample;
        }
    }
    return sample;
}

static void AudioLoad_BuildTunedSample(AudioFontBuild *build, TunedSample *tunedSample, u32 offset) {
    tunedSample->sample = AudioLoad_BuildSample(build, AudioLoad_RawU32(build, offset));
    tunedSample->tuning = AudioLoad_RawF32(build, offset + 4);
}

// Same code as Majora's Mask AudioLoad_RelocateFont, building host structures (see above) instead of relocating
// the font in place.
void AudioLoad_RelocateFont(s32 fontId, u8 *fontData, SampleBankRelocInfo *sampleBankReloc) {
    static AudioFontBuild build;
    SoundFont *font = &gAudioContext.soundFontList[fontId];
    s32 numDrums = font->numDrums;
    s32 numInstruments = font->numInstruments;
    s32 numSfx = font->numSfx;
    AudioHostFont *hostFont;
    u32 rawSize;
    u32 listOffset;
    u32 offset;
    s32 i;

    // The font's size in the table bounds the reads.
    rawSize = gAudioContext.soundFontTable->entries[fontId].size;

    // Retire the previous build; free the one before it.
    free(sHostFonts[fontId][1].arena);
    sHostFonts[fontId][1] = sHostFonts[fontId][0];
    hostFont = &sHostFonts[fontId][0];
    hostFont->size = 64 * 1024 + (size_t)rawSize * 4;
    hostFont->arena = calloc(1, hostFont->size);
    hostFont->used = 0;

    build.font = hostFont;
    build.raw = fontData;
    build.rawSize = rawSize;
    build.reloc = sampleBankReloc;
    build.numSamples = 0;

    font->drums = NULL;
    font->soundEffects = NULL;
    font->instruments = NULL;

    listOffset = AudioLoad_RawU32(&build, 0);
    if ((listOffset != 0) && (numDrums != 0)) {
        font->drums = AudioLoad_HostAlloc(hostFont, numDrums * sizeof(Drum *));
        for (i = 0; i < numDrums; i++) {
            Drum *drum;

            offset = AudioLoad_RawU32(&build, listOffset + i * 4);
            if (offset == 0) {
                font->drums[i] = NULL;
                continue;
            }
            drum = AudioLoad_HostAlloc(hostFont, sizeof(Drum));
            drum->adsrDecayIndex = fontData[offset];
            drum->pan = fontData[offset + 1];
            drum->isRelocated = TRUE;
            AudioLoad_BuildTunedSample(&build, &drum->tunedSample, offset + 4);
            drum->envelope = (EnvelopePoint *)(fontData + AudioLoad_RawU32(&build, offset + 12));
            font->drums[i] = drum;
        }
    }

    listOffset = AudioLoad_RawU32(&build, 4);
    if ((listOffset != 0) && (numSfx != 0)) {
        font->soundEffects = AudioLoad_HostAlloc(hostFont, numSfx * sizeof(SoundEffect));
        for (i = 0; i < numSfx; i++) {
            offset = listOffset + i * 8;
            if (AudioLoad_RawU32(&build, offset) == 0) {
                font->soundEffects[i].tunedSample.sample = NULL;
                font->soundEffects[i].tunedSample.tuning = AudioLoad_RawF32(&build, offset + 4);
                continue;
            }
            AudioLoad_BuildTunedSample(&build, &font->soundEffects[i].tunedSample, offset);
        }
    }

    if (numInstruments > 126) {
        numInstruments = 126;
    }

    font->instruments = AudioLoad_HostAlloc(hostFont, (numInstruments + 1) * sizeof(Instrument *));
    for (i = 0; i < numInstruments; i++) {
        Instrument *inst;

        offset = AudioLoad_RawU32(&build, 8 + i * 4);
        if (offset == 0) {
            font->instruments[i] = NULL;
            continue;
        }
        inst = AudioLoad_HostAlloc(hostFont, sizeof(Instrument));
        inst->isRelocated = TRUE;
        inst->normalRangeLo = fontData[offset + 1];
        inst->normalRangeHi = fontData[offset + 2];
        inst->adsrDecayIndex = fontData[offset + 3];
        inst->envelope = (EnvelopePoint *)(fontData + AudioLoad_RawU32(&build, offset + 4));
        if (inst->normalRangeLo != 0) {
            AudioLoad_BuildTunedSample(&build, &inst->lowPitchTunedSample, offset + 8);
        } else {
            inst->lowPitchTunedSample.sample = NULL;
            inst->lowPitchTunedSample.tuning = AudioLoad_RawF32(&build, offset + 12);
        }
        AudioLoad_BuildTunedSample(&build, &inst->normalPitchTunedSample, offset + 16);
        if (inst->normalRangeHi != 0x7F) {
            AudioLoad_BuildTunedSample(&build, &inst->highPitchTunedSample, offset + 24);
        } else {
            inst->highPitchTunedSample.sample = NULL;
            inst->highPitchTunedSample.tuning = AudioLoad_RawF32(&build, offset + 28);
        }
        font->instruments[i] = inst;
    }
    if (getenv("PORT_TRACE_FONTS") != NULL) {
        fprintf(stderr, "[audio] font %d: %d drums %d sfx %d instruments, %d samples, raw 0x%X\n", fontId, numDrums,
                numSfx, numInstruments, build.numSamples, rawSize);
    }
}

// Same code as Majora's Mask AudioLoad_SyncDma.
void AudioLoad_SyncDma(uintptr_t devAddr, u8 *ramAddr, u32 size, s32 medium) {
    OSMesgQueue *msgQueue = &gAudioContext.syncDmaQueue;
    OSIoMesg *ioMesg = &gAudioContext.syncDmaIoMesg;

    size = ALIGN16(size);

    Audio_InvalDCache(ramAddr, size);

    while (TRUE) {
        if (size < 0x400) {
            break;
        }
        AudioLoad_Dma(ioMesg, OS_MESG_PRI_HIGH, OS_READ, devAddr, ramAddr, 0x400, msgQueue, medium, "FastCopy");
        osRecvMesg(msgQueue, NULL, OS_MESG_BLOCK);
        size -= 0x400;
        devAddr += 0x400;
        ramAddr += 0x400;
    }

    if (size != 0) {
        AudioLoad_Dma(ioMesg, OS_MESG_PRI_HIGH, OS_READ, devAddr, ramAddr, size, msgQueue, medium, "FastCopy");
        osRecvMesg(msgQueue, NULL, OS_MESG_BLOCK);
    }
}

// Same code as Majora's Mask AudioLoad_SyncDmaUnkMedium (empty in Stadium 2).
void AudioLoad_SyncDmaUnkMedium(uintptr_t devAddr, u8 *ramAddr, u32 size, s32 unkMediumParam) {
}

// Same code as Majora's Mask AudioLoad_Dma. D_8008FA70 is the DMA handler (osEPiStartDma unless AudioLoad_SetDmaHandler
// sets another).
extern s32 (*D_8008FA70)(OSPiHandle *, OSIoMesg *, s32);
s32 AudioLoad_Dma(OSIoMesg *mesg, u32 priority, s32 direction, uintptr_t devAddr, void *ramAddr, u32 size,
                  OSMesgQueue *reqQueue, s32 medium, const char *dmaFuncType) {
    OSPiHandle *handle;

    if (gAudioContext.resetTimer > 16) {
        return -1;
    }

    switch (medium) {
        case MEDIUM_CART:
            handle = gAudioContext.cartHandle;
            break;

        case MEDIUM_DISK_DRIVE:
            handle = gAudioContext.driveHandle;
            break;

        default:
            return 0;
    }

    if ((size % 0x10) != 0) {
        size = ALIGN16(size);
    }

    mesg->hdr.pri = priority;
    mesg->hdr.retQueue = reqQueue;
    mesg->dramAddr = ramAddr;
    mesg->devAddr = devAddr;
    mesg->size = size;
    handle->transferInfo.cmdType = 2;
    D_8008FA70(handle, mesg, direction);
    return 0;
}

// Same code as Majora's Mask AudioLoad_Unused1.
void AudioLoad_Unused1(void) {
}

// Same code as Majora's Mask AudioLoad_SyncLoadSimple.
void AudioLoad_SyncLoadSimple(s32 tableType, s32 id) {
    s32 didAllocate;

    AudioLoad_SyncLoad(tableType, id, &didAllocate);
}

// Same code as Majora's Mask AudioLoad_AsyncLoadInner. The completion message packs the caller's value, the table
// type, the real index and the load status into bytes 3 to 0.
void *AudioLoad_AsyncLoadInner(s32 tableType, s32 id, s32 nChunks, s32 retData, OSMesgQueue *retQueue) {
    u32 size;
    AudioTable *table;
    void *ramAddr;
    s32 medium;
    s8 cachePolicy;
    u32 romAddr;
    s32 loadStatus;
    u32 realId = AudioLoad_GetRealTableIndex(tableType, id);

    switch (tableType) {
        case 0:
            if (gAudioContext.seqLoadStatus[realId] == 1) {
                return NULL;
            }
            break;

        case 1:
            if (gAudioContext.fontLoadStatus[realId] == 1) {
                return NULL;
            }
            break;

        case 2:
            if (gAudioContext.sampleFontLoadStatus[realId] == 1) {
                return NULL;
            }
            break;
    }

    ramAddr = AudioLoad_SearchCaches(tableType, realId);
    if (ramAddr != NULL) {
        loadStatus = 2;
        osSendMesg(retQueue, (OSMesg)(uintptr_t)((u32)retData << 24), OS_MESG_NOBLOCK);
    } else {
        table = AudioLoad_GetLoadTable(tableType);
        size = table->entries[realId].size;
        size = ALIGN16(size);
        medium = table->entries[id].medium;
        cachePolicy = table->entries[id].cachePolicy;
        romAddr = table->entries[realId].romAddr;
        loadStatus = 2;

        switch (cachePolicy) {
            case 0:
                ramAddr = AudioHeap_AllocPermanent(tableType, realId, size);
                if (ramAddr == NULL) {
                    return ramAddr;
                }
                loadStatus = 5;
                break;

            case 1:
                ramAddr = AudioHeap_AllocCached(tableType, size, 1, realId);
                if (ramAddr == NULL) {
                    return ramAddr;
                }
                break;

            case 2:
                ramAddr = AudioHeap_AllocCached(tableType, size, 0, realId);
                if (ramAddr == NULL) {
                    return ramAddr;
                }
                break;

            case 3:
            case 4:
                ramAddr = AudioHeap_AllocCached(tableType, size, 2, realId);
                if (ramAddr == NULL) {
                    return ramAddr;
                }
                break;
        }

        if (medium == MEDIUM_RAM_UNLOADED) {
            // PORT: see AudioLoad_SyncLoad.
            return NULL;
        }

        if (medium == MEDIUM_UNK) {
            AudioLoad_StartAsyncLoadUnkMedium((s16)table->unkMediumParam, romAddr, ramAddr, size, medium, nChunks, retQueue,
                          ((u32)retData << 24) | (tableType << 16) | (realId << 8) | loadStatus);
        } else {
            AudioLoad_StartAsyncLoad(romAddr, ramAddr, size, medium, nChunks, retQueue,
                          ((u32)retData << 24) | (tableType << 16) | (realId << 8) | loadStatus);
        }

        loadStatus = 1;
    }

    switch (tableType) {
        case 0:
            AudioLoad_SetSeqLoadStatus(realId, loadStatus);
            break;

        case 1:
            AudioLoad_SetFontLoadStatus(realId, loadStatus);
            break;

        case 2:
            AudioLoad_SetSampleFontLoadStatusAndApplyCaches(realId, loadStatus);
            break;

        default:
            break;
    }

    return ramAddr;
}

// Same code as Majora's Mask AudioLoad_ProcessLoads.
void AudioLoad_ProcessLoads(s32 resetStatus) {
    AudioLoad_ProcessSlowLoads(resetStatus);
    AudioLoad_ProcessSamplePreloads(resetStatus);
    AudioLoad_ProcessAsyncLoads(resetStatus);
}

// Same code as Majora's Mask AudioLoad_SetDmaHandler.
void AudioLoad_SetDmaHandler(s32 (*callback)(OSPiHandle *, OSIoMesg *, s32)) {
    D_8008FA70 = callback;
}

// Same code as Majora's Mask AudioLoad_SetUnusedHandler.
extern void *D_8008FA74;
void AudioLoad_SetUnusedHandler(void *callback) {
    D_8008FA74 = callback;
}

// Same code as Ocarina of Time AudioLoad_InitSoundFontMeta.
void AudioLoad_InitSoundFont(s32 fontId) {
    SoundFont *font = &gAudioContext.soundFontList[fontId];
    AudioTableEntry *entry = &gAudioContext.soundFontTable->entries[fontId];

    font->sampleBankId1 = (entry->shortData1 >> 8) & 0xFF;
    font->sampleBankId2 = (entry->shortData1) & 0xFF;
    font->numInstruments = (entry->shortData2 >> 8) & 0xFF;
    font->numDrums = entry->shortData2 & 0xFF;
    font->numSfx = entry->shortData3;
}

// PORT: an audio table as lifted (the ROM's big-endian bytes) to host order, in place. Its fields are all 16- and
// 32-bit numbers, so the N64 layout is kept.
static void AudioLoad_TableToHostOrder(AudioTable *table) {
    s32 i;

    table->numEntries = (s16)PORT_BE16(table->numEntries);
    table->unkMediumParam = (s16)PORT_BE16(table->unkMediumParam);
    table->romAddr = PORT_BE32(table->romAddr);
    for (i = 0; i < table->numEntries; i++) {
        AudioTableEntry *entry = &table->entries[i];

        entry->romAddr = PORT_BE32(entry->romAddr);
        entry->size = PORT_BE32(entry->size);
        entry->shortData1 = (s16)PORT_BE16(entry->shortData1);
        entry->shortData2 = (s16)PORT_BE16(entry->shortData2);
        entry->shortData3 = (s16)PORT_BE16(entry->shortData3);
    }
}

// PORT: the host audio heap. The N64 heap (D_800D2D80, D_800A42A4.heapSize bytes) is sized for N64 structures; the
// host's notes, channels, sample states and fonts are wider, so the heap is twice the N64 size and the init pool has
// room for the wider font list. The extra room ends up in the misc pool (AudioHeap_ResetLoad).
#define PORT_AUDIO_HEAP_SCALE 2
#define PORT_AUDIO_INIT_POOL_EXTRA 0x4000

// Close to Majora's Mask AudioLoad_Init; Stadium 2 creates the external-load and preload-sample queues with 32
// messages instead of 16. D_80122A20 is the custom update function AudioThread_UpdateImpl calls.
void AudioLoad_Init(void *heap, s32 heapSize) {
    static s32 sTablesInHostOrder = FALSE;
    static u8 *sHostHeap = NULL;
    s32 numFonts;
    void *addr;
    s32 i;
    s32 initPoolSize;

    D_80122A20 = NULL;
    D_80122A28 = NULL;
    D_80122A2C = NULL;

    for (i = 0; i < 4; i++) {
        gAudioContext.customSeqFunctions[i] = NULL;
    }

    gAudioContext.resetTimer = 0;
    gAudioContext.unk_2D28 = FALSE;

    memset(&gAudioContext, 0, sizeof(gAudioContext));

#ifdef VERSION_EU
    switch (OS_TV_PAL) { // FAKE
#else
    switch (osTvType) {
#endif
        case OS_TV_PAL:
            gAudioContext.unk_2CF0 = 20.03042f;
            gAudioContext.refreshRate = 50;
            break;

        case OS_TV_MPAL:
            gAudioContext.unk_2CF0 = 16.546f;
            gAudioContext.refreshRate = 60;
            break;

        case OS_TV_NTSC:
        default:
            gAudioContext.unk_2CF0 = 16.713f;
            gAudioContext.refreshRate = 60;
            break;
    }

    AudioThread_InitMesgQueues();

    for (i = 0; i < 3; i++) {
        gAudioContext.numSamplesPerFrame[i] = 160;
    }

    gAudioContext.totalTaskCount = 0;
    gAudioContext.rspTaskIndex = 0;
    gAudioContext.curAiBufferIndex = 0;
    gAudioContext.soundMode = 0;
    gAudioContext.curTask = NULL;
    gAudioContext.rspTask[0].task.t.data_size = 0;
    gAudioContext.rspTask[1].task.t.data_size = 0;

    osCreateMesgQueue(&gAudioContext.syncDmaQueue, &gAudioContext.syncDmaMesg, 1);
    osCreateMesgQueue(&gAudioContext.curAudioFrameDmaQueue, gAudioContext.curAudioFrameDmaMesgBuf, 64);
    osCreateMesgQueue(&gAudioContext.externalLoadQueue, gAudioContext.externalLoadMesgBuf, 32);
    osCreateMesgQueue(&gAudioContext.preloadSampleQueue, gAudioContext.preloadSampleMesgBuf, 32);
    gAudioContext.curAudioFrameDmaCount = 0;
    gAudioContext.sampleDmaCount = 0;
    gAudioContext.cartHandle = osCartRomInit();

    initPoolSize = D_800A42A4.initPoolSize + PORT_AUDIO_INIT_POOL_EXTRA;
    if (heap == NULL) {
        gAudioContext.audioHeapSize = D_800A42A4.heapSize * PORT_AUDIO_HEAP_SCALE + PORT_AUDIO_INIT_POOL_EXTRA;
        if (sHostHeap == NULL) {
#ifdef _WIN32 // PORT: MinGW/UCRT has no aligned_alloc
            sHostHeap = _aligned_malloc(ALIGN16(gAudioContext.audioHeapSize), 16);
#else
            sHostHeap = aligned_alloc(16, ALIGN16(gAudioContext.audioHeapSize));
#endif
        }
        gAudioContext.audioHeap = sHostHeap;
    } else {
        gAudioContext.audioHeap = heap;
        gAudioContext.audioHeapSize = heapSize;
    }

    memset(gAudioContext.audioHeap, 0, gAudioContext.audioHeapSize & ~7);

    AudioHeap_InitMainPool(initPoolSize);

    for (i = 0; i < 3; i++) {
        gAudioContext.aiBuffers[i] = AudioHeap_AllocZeroed(&gAudioContext.initPool, 1344 * sizeof(s16));
    }

    if (!sTablesInHostOrder) {
        // PORT: the announcer's fonts and banks can be a European ROM's (language_rom.h)
        Port_LangRomPatchAudioTables(D_80085D60, D_80086330);
        AudioLoad_TableToHostOrder((AudioTable *)D_80086420);
        AudioLoad_TableToHostOrder((AudioTable *)D_80085D60);
        AudioLoad_TableToHostOrder((AudioTable *)D_80086330);
        sTablesInHostOrder = TRUE;
    }
    gAudioContext.sequenceTable = (AudioTable *)D_80086420;
    gAudioContext.soundFontTable = (AudioTable *)D_80085D60;
    gAudioContext.sampleBankTable = (AudioTable *)D_80086330;
    gAudioContext.sequenceFontTable = D_80086CC0;

    gAudioContext.numSequences = gAudioContext.sequenceTable->numEntries;

    gAudioContext.specId = 0;
    gAudioContext.resetStatus = 1;
    AudioHeap_ResetStep();

    AudioLoad_InitTable(gAudioContext.sequenceTable, (u32)(uintptr_t)D_14D6660, 0);
    AudioLoad_InitTable(gAudioContext.soundFontTable, (u32)(uintptr_t)D_4AD450, 0);
    AudioLoad_InitTable(gAudioContext.sampleBankTable, (u32)(uintptr_t)D_50F7E0, 0);

    numFonts = gAudioContext.soundFontTable->numEntries;
    gAudioContext.soundFontList = AudioHeap_Alloc(&gAudioContext.initPool, numFonts * sizeof(SoundFont));

    for (i = 0; i < numFonts; i++) {
        AudioLoad_InitSoundFont(i);
    }

    if (addr = AudioHeap_Alloc(&gAudioContext.initPool, D_800A42A4.permanentPoolSize), addr == NULL) {
        D_800A42A4.permanentPoolSize = 0;
    }

    AudioHeap_InitPool(&gAudioContext.permanentPool, addr, D_800A42A4.permanentPoolSize);
    D_8008FA78 = TRUE;
    osSendMesg(gAudioContext.taskStartQueueP, (OSMesg)(intptr_t)gAudioContext.totalTaskCount, OS_MESG_NOBLOCK);
}

// Same code as Majora's Mask AudioLoad_InitSlowLoads.
void AudioLoad_InitSlowLoads(void) {
    gAudioContext.slowLoads[0].status = 0;
    gAudioContext.slowLoads[1].status = 0;
}

// Same code as Majora's Mask AudioLoad_SlowLoadSample.
s32 AudioLoad_SlowLoadSample(s32 fontId, s32 instId, s8 *isDone) {
    Sample *sample;
    AudioSlowLoad *slowLoad;

    sample = AudioLoad_GetFontSample(fontId, instId);
    if (sample == NULL) {
        *isDone = 0;
        return -1;
    }

    if (sample->medium == MEDIUM_RAM) {
        *isDone = 2;
        return 0;
    }

    slowLoad = &gAudioContext.slowLoads[gAudioContext.slowLoadPos];
    if (slowLoad->status == 3) {
        slowLoad->status = 0;
    }

    slowLoad->sample = *sample;
    slowLoad->isDone = isDone;
    slowLoad->curRamAddr = AudioHeap_AllocSampleCache(sample->size, fontId, sample->sampleAddr, sample->medium, 0);

    if (slowLoad->curRamAddr == NULL) {
        if ((sample->medium == MEDIUM_UNK) || (sample->codec == CODEC_S16_INMEMORY)) {
            *isDone = 0;
            return -1;
        } else {
            *isDone = 3;
            return -1;
        }
    }

    slowLoad->status = 1;
    slowLoad->bytesRemaining = ALIGN16(sample->size);
    slowLoad->ramAddr = slowLoad->curRamAddr;
    slowLoad->curDevAddr = (u32)(uintptr_t)sample->sampleAddr;
    slowLoad->medium = sample->medium;
    slowLoad->seqOrFontId = fontId;
    slowLoad->instId = instId;
    if (slowLoad->medium == MEDIUM_UNK) {
        slowLoad->unkMediumParam = gAudioContext.sampleBankTable->unkMediumParam;
    }

    gAudioContext.slowLoadPos ^= 1;
    return 0;
}

// Same code as Majora's Mask AudioLoad_GetFontSample (instruments below 0x80, drums below 0x100, then effects).
Sample *AudioLoad_GetFontSample(s32 fontId, s32 instId) {
    Sample *sample;

    if (instId < 0x80) {
        Instrument *instrument = AudioPlayback_GetInstrumentInner(fontId, instId);

        if (instrument == NULL) {
            return NULL;
        }
        sample = instrument->normalPitchTunedSample.sample;
    } else if (instId < 0x100) {
        Drum *drum = AudioPlayback_GetDrum(fontId, instId - 0x80);

        if (drum == NULL) {
            return NULL;
        }
        sample = drum->tunedSample.sample;
    } else {
        SoundEffect *soundEffect = AudioPlayback_GetSoundEffect(fontId, instId - 0x100);

        if (soundEffect == NULL) {
            return NULL;
        }
        sample = soundEffect->tunedSample.sample;
    }
    return sample;
}

void func_8001603C_padding(void) {
}

// Same code as Majora's Mask AudioLoad_FinishSlowLoad.
void AudioLoad_FinishSlowLoad(AudioSlowLoad *slowLoad) {
    Sample *sample;

    if (slowLoad->sample.sampleAddr == NULL) {
        return;
    }

    sample = AudioLoad_GetFontSample(slowLoad->seqOrFontId, slowLoad->instId);
    if (sample == NULL) {
        return;
    }

    slowLoad->sample = *sample;
    sample->sampleAddr = slowLoad->ramAddr;
    sample->medium = MEDIUM_RAM;
}

// Same code as Majora's Mask AudioLoad_ProcessSlowLoads.
// PORT: the Options' VOICE row switched the announcer (language_rom.h): its fonts' and banks' table entries take the
// new cartridge addresses, and the announcer fonts already loaded are read again in place (every language's font has
// the US size) and rebuilt against the new banks. The Options screen plays no voice, so no note uses them meanwhile;
// AudioLoad_RelocateFont keeps a font's previous build alive for one more load anyway.
static void AudioLoad_SwitchAnnouncer(void) {
    static const s32 kEntries[3] = { 5, 6, 8 };
    u32 font[3], fontSize[3], bank[3], bankSize[3];
    SampleBankRelocInfo reloc;
    s32 i;
    void *ram;

    if (!Port_AnnouncerTakeSwitch(font, fontSize, bank, bankSize)) {
        return;
    }
    for (i = 0; i < 3; i++) {
        gAudioContext.soundFontTable->entries[kEntries[i]].romAddr = font[i];
        gAudioContext.sampleBankTable->entries[kEntries[i]].romAddr = bank[i];
        gAudioContext.sampleBankTable->entries[kEntries[i]].size = bankSize[i];
    }
    for (i = 0; i < 3; i++) {
        ram = AudioLoad_SearchCaches(1, kEntries[i]);
        if (ram == NULL || gAudioContext.fontLoadStatus[kEntries[i]] == 1) {
            continue;
        }
        AudioLoad_GetBankReloc(kEntries[i], &reloc, TRUE);
        AudioLoad_SyncDma(font[i], ram, fontSize[i], gAudioContext.soundFontTable->entries[kEntries[i]].medium);
        AudioLoad_RelocateFont(kEntries[i], ram, &reloc);
    }
}

void AudioLoad_ProcessSlowLoads(s32 resetStatus) {
    AudioSlowLoad *slowLoad;
    s32 i;

    AudioLoad_SwitchAnnouncer(); // PORT

    for (i = 0; i < 2; i++) {
        slowLoad = &gAudioContext.slowLoads[i];
        switch (gAudioContext.slowLoads[i].status) {
            case 2:
                if (slowLoad->medium != MEDIUM_UNK) {
                    osRecvMesg(&slowLoad->msgQueue, NULL, OS_MESG_BLOCK);
                }

                if (resetStatus != 0) {
                    slowLoad->status = 3;
                    continue;
                }
                // fallthrough
            case 1:
                slowLoad->status = 2;
                if (slowLoad->bytesRemaining == 0) {
                    AudioLoad_FinishSlowLoad(slowLoad);
                    slowLoad->status = 3;
                    *slowLoad->isDone = 1;
                } else if (slowLoad->bytesRemaining < 0x400) {
                    if (slowLoad->medium == MEDIUM_UNK) {
                        AudioLoad_DmaSlowCopyUnkMedium(slowLoad->curDevAddr, slowLoad->curRamAddr, slowLoad->bytesRemaining,
                                      slowLoad->unkMediumParam);
                    } else {
                        AudioLoad_DmaSlowCopy(slowLoad, slowLoad->bytesRemaining);
                    }
                    slowLoad->bytesRemaining = 0;
                } else {
                    if (slowLoad->medium == MEDIUM_UNK) {
                        AudioLoad_DmaSlowCopyUnkMedium(slowLoad->curDevAddr, slowLoad->curRamAddr, 0x400, slowLoad->unkMediumParam);
                    } else {
                        AudioLoad_DmaSlowCopy(slowLoad, 0x400);
                    }
                    slowLoad->bytesRemaining -= 0x400;
                    slowLoad->curRamAddr += 0x400;
                    slowLoad->curDevAddr += 0x400;
                }
                break;
        }
    }
}

// Same code as Majora's Mask AudioLoad_DmaSlowCopy.
void AudioLoad_DmaSlowCopy(AudioSlowLoad *slowLoad, s32 size) {
    Audio_InvalDCache(slowLoad->curRamAddr, size);
    osCreateMesgQueue(&slowLoad->msgQueue, &slowLoad->msg, 1);
    AudioLoad_Dma(&slowLoad->ioMesg, OS_MESG_PRI_NORMAL, OS_READ, slowLoad->curDevAddr, slowLoad->curRamAddr, size,
                  &slowLoad->msgQueue, slowLoad->medium, "SLOWCOPY");
}

// Same code as Majora's Mask AudioLoad_DmaSlowCopyUnkMedium (empty).
void AudioLoad_DmaSlowCopyUnkMedium(uintptr_t devAddr, u8 *ramAddr, s32 size, s32 arg3) {
}

// Same code as Ocarina of Time AudioLoad_SlowLoadSeq.
s32 AudioLoad_SlowLoadSeq(s32 seqId, u8 *ramAddr, s8 *isDone) {
    AudioSlowLoad *slowLoad;
    AudioTable *seqTable;
    u32 size;

    seqId = AudioLoad_GetRealTableIndex(0, seqId);
    seqTable = AudioLoad_GetLoadTable(0);
    slowLoad = &gAudioContext.slowLoads[gAudioContext.slowLoadPos];
    if (slowLoad->status == 3) {
        slowLoad->status = 0;
    }

    slowLoad->sample.sampleAddr = NULL;
    slowLoad->isDone = isDone;
    size = seqTable->entries[seqId].size;
    size = ALIGN16(size);
    slowLoad->curRamAddr = ramAddr;
    slowLoad->status = 1;
    slowLoad->bytesRemaining = size;
    slowLoad->ramAddr = ramAddr;
    slowLoad->curDevAddr = seqTable->entries[seqId].romAddr;
    slowLoad->medium = seqTable->entries[seqId].medium;
    slowLoad->seqOrFontId = seqId;

    if (slowLoad->medium == MEDIUM_UNK) {
        slowLoad->unkMediumParam = seqTable->unkMediumParam;
    }

    gAudioContext.slowLoadPos ^= 1;
    return 0;
}

// Same code as Majora's Mask AudioLoad_InitAsyncLoads.
void AudioLoad_InitAsyncLoads(void) {
    s32 i;

    for (i = 0; i < 32; i++) {
        gAudioContext.asyncLoads[i].status = 0;
    }
}

// Same code as Majora's Mask AudioLoad_StartAsyncLoadUnkMedium.
AudioAsyncLoad *AudioLoad_StartAsyncLoadUnkMedium(s32 unkMediumParam, uintptr_t devAddr, void *ramAddr, s32 size, s32 medium,
                              s32 nChunks, OSMesgQueue *retQueue, s32 retMsg) {
    AudioAsyncLoad *asyncLoad = AudioLoad_StartAsyncLoad(devAddr, ramAddr, size, medium, nChunks, retQueue, retMsg);

    if (asyncLoad == NULL) {
        return NULL;
    }
    osSendMesg(&gAudioContext.asyncLoadUnkMediumQueue, asyncLoad, OS_MESG_NOBLOCK);
    asyncLoad->unkMediumParam = unkMediumParam;
    return asyncLoad;
}

// Same code as Majora's Mask AudioLoad_StartAsyncLoad.
AudioAsyncLoad *AudioLoad_StartAsyncLoad(uintptr_t devAddr, void *ramAddr, u32 size, s32 medium, s32 nChunks,
                              OSMesgQueue *retQueue, s32 retMsg) {
    AudioAsyncLoad *asyncLoad;
    s32 i;

    for (i = 0; i < 32; i++) {
        if (gAudioContext.asyncLoads[i].status == 0) {
            asyncLoad = &gAudioContext.asyncLoads[i];
            break;
        }
    }

    if (i == 32) {
        return NULL;
    }

    asyncLoad->status = 1;
    asyncLoad->curDevAddr = devAddr;
    asyncLoad->ramAddr = ramAddr;
    asyncLoad->curRamAddr = ramAddr;
    asyncLoad->bytesRemaining = size;

    if (nChunks == 0) {
        asyncLoad->chunkSize = 0x1000;
    } else if (nChunks == 1) {
        asyncLoad->chunkSize = size;
    } else {
        asyncLoad->chunkSize = ALIGN256((s32)size / nChunks);
        if (asyncLoad->chunkSize < 0x100) {
            asyncLoad->chunkSize = 0x100;
        }
    }

    asyncLoad->retQueue = retQueue;
    asyncLoad->delay = 3;
    asyncLoad->medium = medium;
    asyncLoad->retMsg = retMsg;
    osCreateMesgQueue(&asyncLoad->msgQueue, &asyncLoad->msg, 1);
    return asyncLoad;
}

// Ocarina of Time AudioLoad_ProcessAsyncLoads.
void AudioLoad_ProcessAsyncLoads(s32 resetStatus) {
    AudioAsyncLoad *asyncLoad;
    OSMesg msg;
    s32 i;

    if (gAudioContext.resetTimer == 1) {
        return;
    }

    if (gAudioContext.curUnkMediumLoad == NULL) {
        if (resetStatus != 0) {
            // Clear and ignore queue if resetting.
            do {
            } while (osRecvMesg(&gAudioContext.asyncLoadUnkMediumQueue, &msg, OS_MESG_NOBLOCK) != -1);
        } else if (osRecvMesg(&gAudioContext.asyncLoadUnkMediumQueue, &msg, OS_MESG_NOBLOCK) == -1) {
            gAudioContext.curUnkMediumLoad = NULL;
        } else {
            gAudioContext.curUnkMediumLoad = msg;
        }
    }

    if (gAudioContext.curUnkMediumLoad != NULL) {
        AudioLoad_ProcessAsyncLoadUnkMedium(gAudioContext.curUnkMediumLoad, resetStatus);
    }

    for (i = 0; i < 32; i++) {
        if (gAudioContext.asyncLoads[i].status == 1) {
            asyncLoad = &gAudioContext.asyncLoads[i];
            if (asyncLoad->medium != MEDIUM_UNK) {
                AudioLoad_ProcessAsyncLoad(asyncLoad, resetStatus);
            }
        }
    }
}

// Same code as Majora's Mask AudioLoad_ProcessAsyncLoadUnkMedium (empty).
void AudioLoad_ProcessAsyncLoadUnkMedium(AudioAsyncLoad *asyncLoad, s32 resetStatus) {
}

// Same code as Majora's Mask AudioLoad_FinishAsyncLoad.
void AudioLoad_FinishAsyncLoad(AudioAsyncLoad *asyncLoad) {
    u32 retMsg = asyncLoad->retMsg;
    u32 fontId;
    OSMesg doneMsg;
    SampleBankRelocInfo sampleBankReloc;

    switch ((retMsg >> 16) & 0xFF) {
        case 0:
            AudioLoad_SetSeqLoadStatus((retMsg >> 8) & 0xFF, retMsg & 0xFF);
            break;

        case 2:
            AudioLoad_SetSampleFontLoadStatusAndApplyCaches((retMsg >> 8) & 0xFF, retMsg & 0xFF);
            break;

        case 1:
            fontId = (retMsg >> 8) & 0xFF;
            AudioLoad_GetBankReloc(fontId, &sampleBankReloc, TRUE);
            AudioLoad_SetFontLoadStatus(fontId, retMsg & 0xFF);
            AudioLoad_RelocateFontAndPreloadSamples(fontId, asyncLoad->ramAddr, &sampleBankReloc, TRUE);
            break;

        default:
            break;
    }

    doneMsg = (OSMesg)(uintptr_t)asyncLoad->retMsg;
    asyncLoad->status = 0;
    osSendMesg(asyncLoad->retQueue, doneMsg, OS_MESG_NOBLOCK);
}

// Same code as Majora's Mask AudioLoad_ProcessAsyncLoad.
void AudioLoad_ProcessAsyncLoad(AudioAsyncLoad *asyncLoad, s32 resetStatus) {
    AudioTable *sampleBankTable = gAudioContext.sampleBankTable;

    if (asyncLoad->delay >= 2) {
        asyncLoad->delay--;
        return;
    }

    if (asyncLoad->delay == 1) {
        asyncLoad->delay = 0;
    } else if (resetStatus != 0) {
        osRecvMesg(&asyncLoad->msgQueue, NULL, OS_MESG_BLOCK);
        asyncLoad->status = 0;
        return;
    } else if (osRecvMesg(&asyncLoad->msgQueue, NULL, OS_MESG_NOBLOCK) == -1) {
        return;
    }

    if (asyncLoad->bytesRemaining == 0) {
        AudioLoad_FinishAsyncLoad(asyncLoad);
        return;
    }

    if (asyncLoad->bytesRemaining < asyncLoad->chunkSize) {
        if (asyncLoad->medium == MEDIUM_UNK) {
            AudioLoad_AsyncDmaUnkMedium(asyncLoad->curDevAddr, asyncLoad->curRamAddr, asyncLoad->bytesRemaining,
                          sampleBankTable->unkMediumParam);
        } else if (asyncLoad->medium == MEDIUM_RAM_UNLOADED) {
            AudioLoad_AsyncDmaRamUnloaded(asyncLoad, asyncLoad->bytesRemaining);
        } else {
            AudioLoad_AsyncDma(asyncLoad, asyncLoad->bytesRemaining);
        }
        asyncLoad->bytesRemaining = 0;
    } else {
        if (asyncLoad->medium == MEDIUM_UNK) {
            AudioLoad_AsyncDmaUnkMedium(asyncLoad->curDevAddr, asyncLoad->curRamAddr, asyncLoad->chunkSize,
                          sampleBankTable->unkMediumParam);
        } else if (asyncLoad->medium == MEDIUM_RAM_UNLOADED) {
            AudioLoad_AsyncDmaRamUnloaded(asyncLoad, asyncLoad->chunkSize);
        } else {
            AudioLoad_AsyncDma(asyncLoad, asyncLoad->chunkSize);
        }
        asyncLoad->bytesRemaining -= asyncLoad->chunkSize;
        asyncLoad->curDevAddr += asyncLoad->chunkSize;
        asyncLoad->curRamAddr += asyncLoad->chunkSize;
    }
}

// Same code as Majora's Mask AudioLoad_AsyncDma.
void AudioLoad_AsyncDma(AudioAsyncLoad *asyncLoad, s32 size) {
    size = ALIGN16(size);
    Audio_InvalDCache(asyncLoad->curRamAddr, size);
    osCreateMesgQueue(&asyncLoad->msgQueue, &asyncLoad->msg, 1);
    AudioLoad_Dma(&asyncLoad->ioMesg, OS_MESG_PRI_NORMAL, OS_READ, asyncLoad->curDevAddr, asyncLoad->curRamAddr, size,
                  &asyncLoad->msgQueue, asyncLoad->medium, "BGCOPY");
}

// Same code as Majora's Mask AudioLoad_AsyncDmaRamUnloaded. PORT: curDevAddr would be an N64 RAM address (medium
// 5, see func_800149A8); the host never starts such a load, so this only completes it.
void AudioLoad_AsyncDmaRamUnloaded(AudioAsyncLoad *asyncLoad, s32 size) {
    size = ALIGN16(size);
    Audio_InvalDCache(asyncLoad->curRamAddr, size);
    osCreateMesgQueue(&asyncLoad->msgQueue, &asyncLoad->msg, 1);
    osSendMesg(&asyncLoad->msgQueue, NULL, OS_MESG_NOBLOCK);
}

// Same code as Majora's Mask AudioLoad_AsyncDmaUnkMedium (empty).
void AudioLoad_AsyncDmaUnkMedium(uintptr_t devAddr, void *ramAddr, s32 size, s32 unkMediumParam) {
}

// MM AudioLoad_RelocateSample. PORT: the host builds a font's samples when it relocates the font
// (AudioLoad_BuildTunedSample from AudioLoad_RelocateFont), so nothing calls this; it stays for the function table.
void AudioLoad_RelocateSample(TunedSample *tunedSample, uintptr_t fontDataAddr, SampleBankRelocInfo *sampleBankReloc) {
    fprintf(stderr, "[audio] AudioLoad_RelocateSample called: samples are relocated by AudioLoad_RelocateFont on the host\n");
}

// Same code as Ocarina of Time / Majora's Mask AudioLoad_RelocateFontAndPreloadSamples (the relocation builds host
// structures, see AudioLoad_RelocateFont).
void AudioLoad_RelocateFontAndPreloadSamples(s32 fontId, void *fontData, SampleBankRelocInfo *sampleBankReloc, s32 isAsync) {
    AudioPreloadReq *preload;
    AudioPreloadReq *topPreload;
    Sample *sample;
    s32 nChunks;
    u8 *sampleRamAddr;
    s32 preloadInProgress;
    s32 i;

    preloadInProgress = FALSE;
    if (gAudioContext.preloadSampleStackTop != 0) {
        preloadInProgress = TRUE;
    } else {
        D_800D1300 = 0;
    }

    gAudioContext.numUsedSamples = 0;
    AudioLoad_RelocateFont(fontId, fontData, sampleBankReloc);

    for (i = 0; i < gAudioContext.numUsedSamples; i++) {
        if (gAudioContext.preloadSampleStackTop == 120) {
            break;
        }

        sample = gAudioContext.usedSamples[i];
        sampleRamAddr = NULL;
        if (sample->medium == sampleBankReloc->medium1) {
            sampleRamAddr = AudioHeap_AllocSampleCache(sample->size, sampleBankReloc->sampleBankId1, sample->sampleAddr,
                                          sample->medium, isAsync ? 0 : 1);
        } else if (sample->medium == sampleBankReloc->medium2) {
            sampleRamAddr = AudioHeap_AllocSampleCache(sample->size, sampleBankReloc->sampleBankId2, sample->sampleAddr,
                                          sample->medium, isAsync ? 0 : 1);
        } else if (sample->medium == MEDIUM_DISK_DRIVE) {
            sampleRamAddr = AudioHeap_AllocSampleCache(sample->size, 0xFE, sample->sampleAddr, sample->medium, isAsync ? 0 : 1);
        }
        if (sampleRamAddr == NULL) {
            continue;
        }

        if (!isAsync) {
            if (sample->medium == MEDIUM_UNK) {
                AudioLoad_SyncDmaUnkMedium((uintptr_t)sample->sampleAddr, sampleRamAddr, sample->size,
                              gAudioContext.sampleBankTable->unkMediumParam);
            } else {
                AudioLoad_SyncDma((uintptr_t)sample->sampleAddr, sampleRamAddr, sample->size, sample->medium);
            }
            sample->sampleAddr = sampleRamAddr;
            sample->medium = MEDIUM_RAM;
        } else {
            preload = &gAudioContext.preloadSampleStack[gAudioContext.preloadSampleStackTop];
            preload->sample = sample;
            preload->ramAddr = sampleRamAddr;
            preload->encodedInfo = (gAudioContext.preloadSampleStackTop << 24) | 0xFFFFFF;
            preload->isFree = FALSE;
            preload->endAndMediumKey = (u32)(uintptr_t)sample->sampleAddr + sample->size + sample->medium;
            gAudioContext.preloadSampleStackTop++;
        }
    }
    gAudioContext.numUsedSamples = 0;

    if ((gAudioContext.preloadSampleStackTop != 0) && !preloadInProgress) {
        topPreload = &gAudioContext.preloadSampleStack[gAudioContext.preloadSampleStackTop - 1];
        sample = topPreload->sample;
        nChunks = (sample->size >> 12) + 1;
        AudioLoad_StartAsyncLoad((uintptr_t)sample->sampleAddr, topPreload->ramAddr, sample->size, sample->medium, nChunks,
                      &gAudioContext.preloadSampleQueue, topPreload->encodedInfo);
    }
}

// Same code as Ocarina of Time AudioLoad_ProcessSamplePreloads.
s32 AudioLoad_ProcessSamplePreloads(s32 resetStatus) {
    Sample *sample;
    AudioPreloadReq *preload;
    u32 preloadIndex;
    u32 key;
    u32 nChunks;
    u32 size;
    u8 *sampleAddr;
    OSMesg msg;

    if (gAudioContext.preloadSampleStackTop > 0) {
        if (resetStatus != 0) {
            osRecvMesg(&gAudioContext.preloadSampleQueue, &msg, OS_MESG_NOBLOCK);
            gAudioContext.preloadSampleStackTop = 0;
            return 0;
        }
        if (osRecvMesg(&gAudioContext.preloadSampleQueue, &msg, OS_MESG_NOBLOCK) == -1) {
            return 0;
        }

        preloadIndex = (u32)(uintptr_t)msg >> 24;
        preload = &gAudioContext.preloadSampleStack[preloadIndex];

        if (preload->isFree == FALSE) {
            sample = preload->sample;
            key = (u32)(uintptr_t)sample->sampleAddr + sample->size + sample->medium;
            if (key == preload->endAndMediumKey) {
                sample->sampleAddr = preload->ramAddr;
                sample->medium = MEDIUM_RAM;
            }
            preload->isFree = TRUE;
        }

        for (;;) {
            if (gAudioContext.preloadSampleStackTop <= 0) {
                break;
            }
            preload = &gAudioContext.preloadSampleStack[gAudioContext.preloadSampleStackTop - 1];
            if (preload->isFree == TRUE) {
                gAudioContext.preloadSampleStackTop--;
                continue;
            }

            sample = preload->sample;
            sampleAddr = sample->sampleAddr;
            size = sample->size;
            nChunks = (size >> 12) + 1;
            key = (u32)(uintptr_t)sampleAddr + size + sample->medium;
            if (key != preload->endAndMediumKey) {
                preload->isFree = TRUE;
                gAudioContext.preloadSampleStackTop--;
            } else {
                size = sample->size;
                AudioLoad_StartAsyncLoad((uintptr_t)sampleAddr, preload->ramAddr, size, sample->medium, nChunks,
                              &gAudioContext.preloadSampleQueue, preload->encodedInfo);
                break;
            }
        }
    }
    return 1;
}

// Same code as Majora's Mask AudioLoad_AddToSampleSet.
s32 AudioLoad_AddToSampleSet(Sample *sample, s32 numSamples, Sample **sampleSet) {
    s32 i;

    for (i = 0; i < numSamples; i++) {
        if (sample->sampleAddr == sampleSet[i]->sampleAddr) {
            break;
        }
    }

    if (i == numSamples) {
        sampleSet[numSamples] = sample;
        numSamples++;
    }
    return numSamples;
}

// Same code as Majora's Mask AudioLoad_GetSamplesForFont.
s32 AudioLoad_GetSamplesForFont(s32 fontId, Sample **sampleSet) {
    s32 i;
    s32 numSamples = 0;
    s32 numDrums = gAudioContext.soundFontList[fontId].numDrums;
    s32 numInstruments = gAudioContext.soundFontList[fontId].numInstruments;

    for (i = 0; i < numDrums; i++) {
        Drum *drum = AudioPlayback_GetDrum(fontId, i);

        if (drum == NULL) {
            continue;
        }
        numSamples = AudioLoad_AddToSampleSet(drum->tunedSample.sample, numSamples, sampleSet);
    }

    for (i = 0; i < numInstruments; i++) {
        Instrument *instrument = AudioPlayback_GetInstrumentInner(fontId, i);

        if (instrument == NULL) {
            continue;
        }
        if (instrument->normalRangeLo != 0) {
            numSamples = AudioLoad_AddToSampleSet(instrument->lowPitchTunedSample.sample, numSamples, sampleSet);
        }
        if (instrument->normalRangeHi != 0x7F) {
            numSamples = AudioLoad_AddToSampleSet(instrument->highPitchTunedSample.sample, numSamples, sampleSet);
        }
        numSamples = AudioLoad_AddToSampleSet(instrument->normalPitchTunedSample.sample, numSamples, sampleSet);
    }

    return numSamples;
}

// Same code as Majora's Mask AudioLoad_AddUsedSample: samples flagged for preloading that are not in RAM.
void AudioLoad_AddUsedSample(TunedSample *tunedSample) {
    Sample *sample = tunedSample->sample;

    if ((sample->size != 0) && sample->unk_bit26 && (sample->medium != MEDIUM_RAM)) {
        gAudioContext.usedSamples[gAudioContext.numUsedSamples++] = sample;
    }
}

// Majora's Mask AudioLoad_PreloadSamplesForFont.
void AudioLoad_PreloadSamplesForFont(s32 fontId, s32 async, SampleBankRelocInfo *sampleBankReloc) {
    s32 numDrums;
    s32 numInstruments;
    s32 numSfx;
    Drum *drum;
    Instrument *instrument;
    SoundEffect *soundEffect;
    AudioPreloadReq *preload;
    AudioPreloadReq *topPreload;
    u8 *addr = NULL; //!bug: never initialized on the N64, so a sample on neither medium reuses the previous address
    s32 i;
    Sample *sample;
    s32 preloadInProgress;
    s32 nChunks;

    preloadInProgress = FALSE;
    if (gAudioContext.preloadSampleStackTop != 0) {
        preloadInProgress = TRUE;
    }

    gAudioContext.numUsedSamples = 0;
    numDrums = gAudioContext.soundFontList[fontId].numDrums;
    numInstruments = gAudioContext.soundFontList[fontId].numInstruments;
    numSfx = gAudioContext.soundFontList[fontId].numSfx;

    for (i = 0; i < numInstruments; i++) {
        instrument = AudioPlayback_GetInstrumentInner(fontId, i);
        if (instrument != NULL) {
            if (instrument->normalRangeLo != 0) {
                AudioLoad_AddUsedSample(&instrument->lowPitchTunedSample);
            }
            if (instrument->normalRangeHi != 0x7F) {
                AudioLoad_AddUsedSample(&instrument->highPitchTunedSample);
            }
            AudioLoad_AddUsedSample(&instrument->normalPitchTunedSample);
        }
    }

    for (i = 0; i < numDrums; i++) {
        drum = AudioPlayback_GetDrum(fontId, i);
        if (drum != NULL) {
            AudioLoad_AddUsedSample(&drum->tunedSample);
        }
    }

    for (i = 0; i < numSfx; i++) {
        soundEffect = AudioPlayback_GetSoundEffect(fontId, i);
        if (soundEffect != NULL) {
            AudioLoad_AddUsedSample(&soundEffect->tunedSample);
        }
    }

    if (gAudioContext.numUsedSamples == 0) {
        return;
    }

    for (i = 0; i < gAudioContext.numUsedSamples; i++) {
        if (gAudioContext.preloadSampleStackTop == 120) {
            break;
        }

        sample = gAudioContext.usedSamples[i];
        if (sample->medium == MEDIUM_RAM) {
            continue;
        }

        if (sample->medium == sampleBankReloc->medium1) {
            addr = AudioHeap_AllocSampleCache(sample->size, sampleBankReloc->sampleBankId1, sample->sampleAddr, sample->medium,
                                 async ? 0 : 1);
        } else if (sample->medium == sampleBankReloc->medium2) {
            addr = AudioHeap_AllocSampleCache(sample->size, sampleBankReloc->sampleBankId2, sample->sampleAddr, sample->medium,
                                 async ? 0 : 1);
        }
        if (addr == NULL) {
            continue;
        }

        if (!async) {
            if (sample->medium == MEDIUM_UNK) {
                AudioLoad_SyncDmaUnkMedium((uintptr_t)sample->sampleAddr, addr, sample->size,
                              gAudioContext.sampleBankTable->unkMediumParam);
            } else {
                AudioLoad_SyncDma((uintptr_t)sample->sampleAddr, addr, sample->size, sample->medium);
            }
            sample->sampleAddr = addr;
            sample->medium = MEDIUM_RAM;
        } else {
            preload = &gAudioContext.preloadSampleStack[gAudioContext.preloadSampleStackTop];
            preload->sample = sample;
            preload->ramAddr = addr;
            preload->encodedInfo = (gAudioContext.preloadSampleStackTop << 24) | 0xFFFFFF;
            preload->isFree = FALSE;
            preload->endAndMediumKey = (u32)(uintptr_t)sample->sampleAddr + sample->size + sample->medium;
            gAudioContext.preloadSampleStackTop++;
        }
    }
    gAudioContext.numUsedSamples = 0;

    if ((gAudioContext.preloadSampleStackTop != 0) && !preloadInProgress) {
        topPreload = &gAudioContext.preloadSampleStack[gAudioContext.preloadSampleStackTop - 1];
        sample = topPreload->sample;
        nChunks = (sample->size >> 12) + 1;
        AudioLoad_StartAsyncLoad((uintptr_t)sample->sampleAddr, topPreload->ramAddr, sample->size, sample->medium, nChunks,
                      &gAudioContext.preloadSampleQueue, topPreload->encodedInfo);
    }
}

// Same code as Majora's Mask AudioLoad_LoadPermanentSamples.
void AudioLoad_LoadPermanentSamples(void) {
    u32 fontId;
    AudioTable *sampleBankTable = AudioLoad_GetLoadTable(2);
    s32 i;

    for (i = 0; i < gAudioContext.permanentPool.count; i++) {
        SampleBankRelocInfo sampleBankReloc;

        if (gAudioContext.permanentEntries[i].tableType == 1) {
            fontId = AudioLoad_GetRealTableIndex(1, gAudioContext.permanentEntries[i].id);
            sampleBankReloc.sampleBankId1 = gAudioContext.soundFontList[fontId].sampleBankId1;
            sampleBankReloc.sampleBankId2 = gAudioContext.soundFontList[fontId].sampleBankId2;

            if (sampleBankReloc.sampleBankId1 != 0xFF) {
                sampleBankReloc.sampleBankId1 = AudioLoad_GetRealTableIndex(2, sampleBankReloc.sampleBankId1);
                sampleBankReloc.medium1 = sampleBankTable->entries[sampleBankReloc.sampleBankId1].medium;
            }

            if (sampleBankReloc.sampleBankId2 != 0xFF) {
                sampleBankReloc.sampleBankId2 = AudioLoad_GetRealTableIndex(2, sampleBankReloc.sampleBankId2);
                sampleBankReloc.medium2 = sampleBankTable->entries[sampleBankReloc.sampleBankId2].medium;
            }
            AudioLoad_PreloadSamplesForFont(fontId, FALSE, &sampleBankReloc);
        }
    }
}

// Same code as Majora's Mask AudioLoad_Unused3.
void AudioLoad_Unused3(void) {
}

void func_800179B4_padding(void) {
}
void func_800179B4_padding2(void) {
}

// File data before AudioLoad_ScriptLoad's static, in retail order (rom.yaml .data window 0x90670).
s32 (*D_8008FA70)(OSPiHandle *, OSIoMesg *, s32) = osEPiStartDma; // PORT: function pointer (s32 in the decomp)
void *D_8008FA74 = NULL;                                           // PORT: function pointer (s32 in the decomp)
s32 D_8008FA78 = 0;

// Same code as Majora's Mask AudioLoad_ScriptLoad.
void AudioLoad_ScriptLoad(s32 tableType, s32 id, s8 *isDone) {
    static u32 sLoadIndex = 0;

    D_800D1378[sLoadIndex] = isDone;
    AudioLoad_AsyncLoad(tableType, id, 0, sLoadIndex, &D_800D1320);
    sLoadIndex++;
    if (sLoadIndex == 16) {
        sLoadIndex = 0;
    }
}

// Same code as Majora's Mask AudioLoad_ProcessScriptLoads.
void AudioLoad_ProcessScriptLoads(void) {
    OSMesg msg;
    s8 *isDone;

    if (osRecvMesg(&D_800D1320, &msg, OS_MESG_NOBLOCK) != -1) {
        isDone = D_800D1378[(u32)(uintptr_t)msg >> 24];
        if (isDone != NULL) {
            *isDone = 0;
        }
    }
}

// Same code as Majora's Mask AudioLoad_InitScriptLoads.
void AudioLoad_InitScriptLoads(void) {
    osCreateMesgQueue(&D_800D1320, D_800D1338, 16);
}
