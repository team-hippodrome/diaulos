// The heap of Stadium 2's N64 sound driver (MM src/audio/lib/heap.c).
// PORT: typed with the host structures of game/include/audio_lib.h; the decomp reached the context, pools and caches
// by N64 offset and kept addresses in s32. Allocations keep host pointers; the N64's uncached (K1) aliases are not
// used on the host.
#include "global.h"
#include "audio_lib.h"
#include "audio_functions.h"


extern AudioSpec D_80094658[];
extern s32 D_800D12F0; // which way func_80012DF0 moves samples (0 to the cache, 1 back)

// Same code as Majora's Mask AudioHeap_CalculateAdsrDecay.
f32 func_8000FFB0(f32 scaleInv) {
    return 256.0f * gAudioContext.audioBufferParameters.updatesPerFrameInvScaled / scaleInv;
}

// Same code as Majora's Mask AudioHeap_InitAdsrDecayTable.
void func_8000FFCC(void) {
    s32 i;

    gAudioContext.adsrDecayTable[255] = func_8000FFB0(0.25f);
    gAudioContext.adsrDecayTable[254] = func_8000FFB0(0.33f);
    gAudioContext.adsrDecayTable[253] = func_8000FFB0(0.5f);
    gAudioContext.adsrDecayTable[252] = func_8000FFB0(0.66f);
    gAudioContext.adsrDecayTable[251] = func_8000FFB0(0.75f);

    for (i = 128; i < 251; i++) {
        gAudioContext.adsrDecayTable[i] = func_8000FFB0(251 - i);
    }

    for (i = 16; i < 128; i++) {
        gAudioContext.adsrDecayTable[i] = func_8000FFB0(4 * (143 - i));
    }

    for (i = 1; i < 16; i++) {
        gAudioContext.adsrDecayTable[i] = func_8000FFB0(60 * (23 - i));
    }

    gAudioContext.adsrDecayTable[0] = 0.0f;
}

// Same code as Majora's Mask AudioHeap_ResetLoadStatus (status 5 is permanent and is kept).
void func_80010110(void) {
    s32 i;

    for (i = 0; i < 100; i++) {
        if (gAudioContext.fontLoadStatus[i] != 5) {
            gAudioContext.fontLoadStatus[i] = 0;
        }
    }

    for (i = 0; i < 100; i++) {
        if (gAudioContext.sampleFontLoadStatus[i] != 5) {
            gAudioContext.sampleFontLoadStatus[i] = 0;
        }
    }

    for (i = 0; i < 140; i++) {
        if (gAudioContext.seqLoadStatus[i] != 5) {
            gAudioContext.seqLoadStatus[i] = 0;
        }
    }
}

// Same code as Majora's Mask AudioHeap_DiscardFont.
void func_800101D8(s32 fontId) {
    s32 i;

    for (i = 0; i < gAudioContext.numNotes; i++) {
        Note *note = &gAudioContext.notes[i];

        if (note->playbackState.fontId == fontId) {
            if ((note->playbackState.status == 0) && (note->playbackState.priority != 0)) {
                note->playbackState.parentLayer->enabled = FALSE;
                note->playbackState.parentLayer->finished = TRUE;
            }
            func_80019D80(note);
            func_8001ADB4(&note->listItem);
            func_8001CB1C(&gAudioContext.noteFreeLists.disabled, &note->listItem);
        }
    }
}

// Same code as Majora's Mask AudioHeap_ReleaseNotesForFont.
void func_800102BC(s32 fontId) {
    s32 i;

    for (i = 0; i < gAudioContext.numNotes; i++) {
        Note *note = &gAudioContext.notes[i];
        NotePlaybackState *playbackState = &note->playbackState;

        if (playbackState->fontId == fontId) {
            if (playbackState->priority != 0) {
                playbackState->priority = 1;
                playbackState->adsr.fadeOutVel = gAudioContext.audioBufferParameters.updatesPerFrameInv;
                playbackState->adsr.action.s.release = TRUE;
            }
        }
    }
}

// Same code as Majora's Mask AudioHeap_DiscardSequence.
void func_80010334(s32 seqId) {
    s32 i;

    for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
        if (AUDIO_SEQ_PLAYER(i)->enabled && (AUDIO_SEQ_PLAYER(i)->seqId == seqId)) {
            AudioSequence_Disable(AUDIO_SEQ_PLAYER(i));
        }
    }
}

// Same code as Majora's Mask AudioHeap_WritebackDCache. PORT: the N64 returns the uncached (K1) alias,
// addr + 0x20000000; the host has no such alias and returns addr.
void *func_800103C8(void *addr, s32 size) {
    func_80019580(addr, size);
    return addr;
}

// Same code as Majora's Mask AudioHeap_AllocZeroedAttemptExternal.
void *func_800103F0(AudioAllocPool *pool, s32 size) {
    void *addr = NULL;

    if (gAudioContext.externalPool.startAddr != NULL) {
        addr = func_80010510(&gAudioContext.externalPool, size);
    }
    if (addr == NULL) {
        addr = func_80010510(pool, size);
    }
    return addr;
}

// Same code as Majora's Mask AudioHeap_AllocAttemptExternal.
void *func_80010448(AudioAllocPool *pool, s32 size) {
    void *addr = NULL;

    if (gAudioContext.externalPool.startAddr != NULL) {
        addr = GbApu_Alloc(&gAudioContext.externalPool, size);
    }
    if (addr == NULL) {
        addr = GbApu_Alloc(pool, size);
    }
    return addr;
}

// Same code as Majora's Mask AudioHeap_AllocDmaMemory.
void *func_800104A0(AudioAllocPool *pool, s32 size) {
    void *addr = GbApu_Alloc(pool, size);

    if (addr != NULL) {
        addr = func_800103C8(addr, size);
    }
    return addr;
}

// Same code as Majora's Mask AudioHeap_AllocDmaMemoryZeroed.
void *func_800104D8(AudioAllocPool *pool, s32 size) {
    void *addr = func_80010510(pool, size);

    if (addr != NULL) {
        addr = func_800103C8(addr, size);
    }
    return addr;
}

// Same code as Majora's Mask AudioHeap_AllocZeroed.
void *func_80010510(AudioAllocPool *pool, s32 size) {
    u8 *addr = GbApu_Alloc(pool, size);
    u8 *ptr;

    if (addr != NULL) {
        for (ptr = addr; ptr < pool->curAddr; ptr++) {
            *ptr = 0;
        }
    }
    return addr;
}

// Same code as Majora's Mask AudioHeap_TestAlloc: allocates, then gives the space back.
void *func_8001056C(AudioAllocPool *pool, s32 size) {
    u8 *oldAddr = pool->curAddr;
    void *addr = GbApu_Alloc(pool, size);

    if (addr != NULL) {
        pool->curAddr = oldAddr;
        pool->count--;
    }
    return addr;
}

// Same code as Majora's Mask AudioHeap_Alloc (16-byte aligned bump allocation).
void *GbApu_Alloc(AudioAllocPool *pool, s32 size) {
    u32 aligned = ALIGN16(size);
    u8 *addr = pool->curAddr;

    if (pool->startAddr + pool->size >= pool->curAddr + aligned) {
        pool->curAddr += aligned;
    } else {
        return NULL;
    }
    pool->count++;
    return addr;
}

// Same code as Majora's Mask AudioHeap_InitPool.
void GbApu_InitAllocator(AudioAllocPool *pool, void *addr, s32 size) {
    pool->curAddr = pool->startAddr = (u8 *)ALIGN16((uintptr_t)addr);
    pool->size = size - ((uintptr_t)addr & 0xF);
    pool->count = 0;
}

// Same code as Majora's Mask AudioHeap_InitPersistentCache.
void func_80010638(AudioPersistentCache *persistent) {
    persistent->pool.count = 0;
    persistent->numEntries = 0;
    persistent->pool.curAddr = persistent->pool.startAddr;
}

// Same code as Majora's Mask AudioHeap_InitTemporaryCache.
void func_8001064C(AudioTemporaryCache *temporary) {
    temporary->pool.count = 0;
    temporary->nextSide = 0;
    temporary->pool.curAddr = temporary->pool.startAddr;
    temporary->entries[0].addr = temporary->pool.startAddr;
    temporary->entries[1].addr = temporary->pool.startAddr + temporary->pool.size;
    temporary->entries[0].id = -1;
    temporary->entries[1].id = -1;
}

// Same code as Majora's Mask AudioHeap_ResetPool.
void func_8001067C(AudioAllocPool *pool) {
    pool->count = 0;
    pool->curAddr = pool->startAddr;
}

// Same code as Majora's Mask AudioHeap_PopPersistentCache.
void func_8001068C(s32 tableType) {
    AudioCache *loadedCache;
    AudioAllocPool *persistentPool;
    AudioPersistentCache *persistent;
    void *entryAddr;
    u8 *loadStatus;

    switch (tableType) {
        case 0:
            loadedCache = &gAudioContext.seqCache;
            loadStatus = gAudioContext.seqLoadStatus;
            break;

        case 1:
            loadedCache = &gAudioContext.fontCache;
            loadStatus = gAudioContext.fontLoadStatus;
            break;

        case 2:
            loadedCache = &gAudioContext.sampleBankCache;
            loadStatus = gAudioContext.sampleFontLoadStatus;
            break;
    }

    persistent = &loadedCache->persistent;
    persistentPool = &persistent->pool;

    if (persistent->numEntries == 0) {
        return;
    }

    entryAddr = persistent->entries[persistent->numEntries - 1].addr;
    persistentPool->curAddr = entryAddr;
    persistentPool->count--;

    if (tableType == 2) {
        func_80012EAC(persistent->entries[persistent->numEntries - 1].id);
    }
    if (tableType == 1) {
        func_800101D8(persistent->entries[persistent->numEntries - 1].id);
    }

    loadStatus[persistent->entries[persistent->numEntries - 1].id] = 0;
    persistent->numEntries--;
}

// Same code as Majora's Mask AudioHeap_InitMainPool.
void func_800107CC(s32 initPoolSize) {
    GbApu_InitAllocator(&gAudioContext.initPool, gAudioContext.audioHeap, initPoolSize);
    GbApu_InitAllocator(&gAudioContext.sessionPool, gAudioContext.audioHeap + initPoolSize,
                        gAudioContext.audioHeapSize - initPoolSize);
    gAudioContext.externalPool.startAddr = NULL;
}

// Same code as Majora's Mask AudioHeap_InitSessionPool.
void func_8001082C(AudioSessionPoolSplit *split) {
    gAudioContext.sessionPool.curAddr = gAudioContext.sessionPool.startAddr;
    GbApu_InitAllocator(&gAudioContext.miscPool, GbApu_Alloc(&gAudioContext.sessionPool, split->miscPoolSize),
                        split->miscPoolSize);
    GbApu_InitAllocator(&gAudioContext.cachePool, GbApu_Alloc(&gAudioContext.sessionPool, split->cachePoolSize),
                        split->cachePoolSize);
}

// Same code as Majora's Mask AudioHeap_InitCachePool.
void func_800108B0(AudioCachePoolSplit *split) {
    gAudioContext.cachePool.curAddr = gAudioContext.cachePool.startAddr;
    GbApu_InitAllocator(&gAudioContext.persistentCommonPool,
                        GbApu_Alloc(&gAudioContext.cachePool, split->persistentCommonPoolSize),
                        split->persistentCommonPoolSize);
    GbApu_InitAllocator(&gAudioContext.temporaryCommonPool,
                        GbApu_Alloc(&gAudioContext.cachePool, split->temporaryCommonPoolSize),
                        split->temporaryCommonPoolSize);
}

// Same code as Majora's Mask AudioHeap_InitPersistentPoolsAndCaches.
void func_80010934(AudioCommonPoolSplit *split) {
    gAudioContext.persistentCommonPool.curAddr = gAudioContext.persistentCommonPool.startAddr;
    GbApu_InitAllocator(&gAudioContext.seqCache.persistent.pool,
                        GbApu_Alloc(&gAudioContext.persistentCommonPool, split->seqCacheSize), split->seqCacheSize);
    GbApu_InitAllocator(&gAudioContext.fontCache.persistent.pool,
                        GbApu_Alloc(&gAudioContext.persistentCommonPool, split->fontCacheSize),
                        split->fontCacheSize);
    GbApu_InitAllocator(&gAudioContext.sampleBankCache.persistent.pool,
                        GbApu_Alloc(&gAudioContext.persistentCommonPool, split->sampleBankCacheSize),
                        split->sampleBankCacheSize);
    func_80010638(&gAudioContext.seqCache.persistent);
    func_80010638(&gAudioContext.fontCache.persistent);
    func_80010638(&gAudioContext.sampleBankCache.persistent);
}

// Same code as Majora's Mask AudioHeap_InitTemporaryPoolsAndCaches.
void func_800109F8(AudioCommonPoolSplit *split) {
    gAudioContext.temporaryCommonPool.curAddr = gAudioContext.temporaryCommonPool.startAddr;
    GbApu_InitAllocator(&gAudioContext.seqCache.temporary.pool,
                        GbApu_Alloc(&gAudioContext.temporaryCommonPool, split->seqCacheSize), split->seqCacheSize);
    GbApu_InitAllocator(&gAudioContext.fontCache.temporary.pool,
                        GbApu_Alloc(&gAudioContext.temporaryCommonPool, split->fontCacheSize),
                        split->fontCacheSize);
    GbApu_InitAllocator(&gAudioContext.sampleBankCache.temporary.pool,
                        GbApu_Alloc(&gAudioContext.temporaryCommonPool, split->sampleBankCacheSize),
                        split->sampleBankCacheSize);
    func_8001064C(&gAudioContext.seqCache.temporary);
    func_8001064C(&gAudioContext.fontCache.temporary);
    func_8001064C(&gAudioContext.sampleBankCache.temporary);
}

// Whether a note of font fontId is playing (the loops of MM AudioHeap_AllocCached).
static s32 AudioHeap_FontInUse(s32 fontId) {
    s32 i;

    for (i = 0; i < gAudioContext.numNotes; i++) {
        if ((gAudioContext.notes[i].playbackState.fontId == fontId) &&
            gAudioContext.notes[i].sampleState.bitField0.enabled) {
            return TRUE;
        }
    }
    return FALSE;
}

// Same code as Majora's Mask AudioHeap_AllocCached. tableType: 0 sequence, 1 font, 2 sample bank. cache: 0
// temporary, 1 persistent, 2 either. Load status: 0 not loaded, 1 in progress, 2 complete, 3 discardable, 4 maybe
// discardable.
void *func_80010ABC(s32 tableType, s32 size, s32 cache, s32 id) {
    AudioCache *loadedCache;
    AudioTemporaryCache *temporaryCache;
    AudioAllocPool *temporaryPool;
    void *persistentAddr;
    void *temporaryAddr;
    u8 loadStatusEntry0;
    u8 loadStatusEntry1;
    s32 i;
    u8 *loadStatus;
    s32 side;

    switch (tableType) {
        case 0:
            loadedCache = &gAudioContext.seqCache;
            loadStatus = gAudioContext.seqLoadStatus;
            break;

        case 1:
            loadedCache = &gAudioContext.fontCache;
            loadStatus = gAudioContext.fontLoadStatus;
            break;

        case 2:
            loadedCache = &gAudioContext.sampleBankCache;
            loadStatus = gAudioContext.sampleFontLoadStatus;
            break;
    }

    if (cache == 0) {
        temporaryCache = &loadedCache->temporary;
        temporaryPool = &temporaryCache->pool;

        if (temporaryPool->size < size) {
            return NULL;
        }

        loadStatusEntry0 = (temporaryCache->entries[0].id == -1) ? 0 : loadStatus[temporaryCache->entries[0].id];
        loadStatusEntry1 = (temporaryCache->entries[1].id == -1) ? 0 : loadStatus[temporaryCache->entries[1].id];

        if (tableType == 1) {
            if (loadStatusEntry0 == 4) {
                if (!AudioHeap_FontInUse(temporaryCache->entries[0].id)) {
                    func_800142F8(temporaryCache->entries[0].id, 3);
                    loadStatusEntry0 = 3;
                }
            }

            if (loadStatusEntry1 == 4) {
                if (!AudioHeap_FontInUse(temporaryCache->entries[1].id)) {
                    func_800142F8(temporaryCache->entries[1].id, 3);
                    loadStatusEntry1 = 3;
                }
            }
        }

        if (loadStatusEntry0 == 0) {
            temporaryCache->nextSide = 0;
        } else if (loadStatusEntry1 == 0) {
            temporaryCache->nextSide = 1;
        } else if ((loadStatusEntry0 == 3) && (loadStatusEntry1 == 3)) {
            // Use the opposite side from last time.
        } else if (loadStatusEntry0 == 3) {
            temporaryCache->nextSide = 0;
        } else if (loadStatusEntry1 == 3) {
            temporaryCache->nextSide = 1;
        } else {
            // Check if there is a side which isn't in active use, if so, evict that one.
            if (tableType == 0) {
                if (loadStatusEntry0 == 2) {
                    for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
                        if (AUDIO_SEQ_PLAYER(i)->enabled &&
                            (AUDIO_SEQ_PLAYER(i)->seqId == temporaryCache->entries[0].id)) {
                            break;
                        }
                    }

                    if (i == gAudioContext.audioBufferParameters.numSequencePlayers) {
                        temporaryCache->nextSide = 0;
                        goto done;
                    }
                }

                if (loadStatusEntry1 == 2) {
                    for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
                        if (AUDIO_SEQ_PLAYER(i)->enabled &&
                            (AUDIO_SEQ_PLAYER(i)->seqId == temporaryCache->entries[1].id)) {
                            break;
                        }
                    }

                    if (i == gAudioContext.audioBufferParameters.numSequencePlayers) {
                        temporaryCache->nextSide = 1;
                        goto done;
                    }
                }
            } else if (tableType == 1) {
                if (loadStatusEntry0 == 2) {
                    if (!AudioHeap_FontInUse(temporaryCache->entries[0].id)) {
                        temporaryCache->nextSide = 0;
                        goto done;
                    }
                }

                if (loadStatusEntry1 == 2) {
                    if (!AudioHeap_FontInUse(temporaryCache->entries[1].id)) {
                        temporaryCache->nextSide = 1;
                        goto done;
                    }
                }
            }

            // No such luck. Evict the side that wasn't chosen last time, except if it is being loaded into.
            if (temporaryCache->nextSide == 0) {
                if (loadStatusEntry0 == 1) {
                    if (loadStatusEntry1 == 1) {
                        return NULL; // Both sides are being loaded into.
                    }
                    temporaryCache->nextSide = 1;
                }
            } else {
                if (loadStatusEntry1 == 1) {
                    if (loadStatusEntry0 == 1) {
                        return NULL;
                    }
                    temporaryCache->nextSide = 0;
                }
            }
        }
    done:

        side = temporaryCache->nextSide;

        if (temporaryCache->entries[side].id != -1) {
            if (tableType == 2) {
                func_80012EAC(temporaryCache->entries[side].id);
            }

            loadStatus[temporaryCache->entries[side].id] = 0;

            if (tableType == 1) {
                func_800101D8(temporaryCache->entries[side].id);
            }
        }

        switch (side) {
            case 0:
                temporaryCache->entries[0].addr = temporaryPool->startAddr;
                temporaryCache->entries[0].id = id;
                temporaryCache->entries[0].size = size;
                temporaryPool->curAddr = temporaryPool->startAddr + size;

                if ((temporaryCache->entries[1].id != -1) &&
                    (temporaryCache->entries[1].addr < temporaryPool->curAddr)) {
                    if (tableType == 2) {
                        func_80012EAC(temporaryCache->entries[1].id);
                    }

                    loadStatus[temporaryCache->entries[1].id] = 0;

                    switch (tableType) {
                        case 0:
                            func_80010334(temporaryCache->entries[1].id);
                            break;

                        case 1:
                            func_800101D8(temporaryCache->entries[1].id);
                            break;
                    }

                    temporaryCache->entries[1].id = -1;
                    temporaryCache->entries[1].addr = temporaryPool->startAddr + temporaryPool->size;
                }

                temporaryAddr = temporaryCache->entries[0].addr;
                break;

            case 1:
                temporaryCache->entries[1].addr =
                    (u8 *)((uintptr_t)(temporaryPool->startAddr + temporaryPool->size - size) & ~(uintptr_t)0xF);
                temporaryCache->entries[1].id = id;
                temporaryCache->entries[1].size = size;
                if ((temporaryCache->entries[0].id != -1) &&
                    (temporaryCache->entries[1].addr < temporaryPool->curAddr)) {
                    if (tableType == 2) {
                        func_80012EAC(temporaryCache->entries[0].id);
                    }

                    loadStatus[temporaryCache->entries[0].id] = 0;

                    switch (tableType) {
                        case 0:
                            func_80010334(temporaryCache->entries[0].id);
                            break;

                        case 1:
                            func_800101D8(temporaryCache->entries[0].id);
                            break;
                    }

                    temporaryCache->entries[0].id = -1;
                    temporaryPool->curAddr = temporaryPool->startAddr;
                }

                temporaryAddr = temporaryCache->entries[1].addr;
                break;

            default:
                return NULL;
        }

        temporaryCache->nextSide ^= 1;
        return temporaryAddr;
    }

    persistentAddr = GbApu_Alloc(&loadedCache->persistent.pool, size);
    loadedCache->persistent.entries[loadedCache->persistent.numEntries].addr = persistentAddr;

    if (persistentAddr == NULL) {
        switch (cache) {
            case 2:
                return func_80010ABC(tableType, size, 0, id);

            case 0:
            case 1:
                return NULL;
        }
    }

    loadedCache->persistent.entries[loadedCache->persistent.numEntries].id = id;
    loadedCache->persistent.entries[loadedCache->persistent.numEntries].size = size;

    return loadedCache->persistent.entries[loadedCache->persistent.numEntries++].addr;
}

// Same code as Majora's Mask AudioHeap_SearchCaches (cache 3: the permanent cache only).
void *func_80011250(s32 tableType, s32 cache, s32 id) {
    void *addr = func_8001244C(tableType, id);

    if (addr != NULL) {
        return addr;
    }
    if (cache == 3) {
        return NULL;
    }
    return func_800112A8(tableType, cache, id);
}

// Same code as Majora's Mask AudioHeap_SearchRegularCaches.
void *func_800112A8(s32 tableType, s32 cache, s32 id) {
    u32 i;
    AudioCache *loadedCache;
    AudioTemporaryCache *temporary;
    AudioPersistentCache *persistent;

    switch (tableType) {
        case 0:
            loadedCache = &gAudioContext.seqCache;
            break;

        case 1:
            loadedCache = &gAudioContext.fontCache;
            break;

        case 2:
            loadedCache = &gAudioContext.sampleBankCache;
            break;
    }

    temporary = &loadedCache->temporary;
    if (cache == 0) {
        if (temporary->entries[0].id == id) {
            temporary->nextSide = 1;
            return temporary->entries[0].addr;
        } else if (temporary->entries[1].id == id) {
            temporary->nextSide = 0;
            return temporary->entries[1].addr;
        } else {
            return NULL;
        }
    }

    persistent = &loadedCache->persistent;
    for (i = 0; i < persistent->numEntries; i++) {
        if (persistent->entries[i].id == id) {
            return persistent->entries[i].addr;
        }
    }

    if (cache == 2) {
        return func_80011250(tableType, 0, id);
    }
    return NULL;
}

// Same code as Star Fox 64 func_8000CAF4 (unused). The loop stores into out instead of tmp, so later iterations
// read uninitialized tmp entries; the host zeroes tmp.
void func_800113B4(f32 p, f32 q, u16 *out) {
    s32 i;
    f32 tmp[16] = { 0 };

    tmp[0] = (f32)(q * 262159.0f);
    tmp[8] = (f32)(p * 262159.0f);
    tmp[1] = (f32)((q * p) * 262159.0f);
    tmp[9] = (f32)(((p * p) + q) * 262159.0f);

    for (i = 2; i < 8; i++) {
        out[i] = q * tmp[i - 2] + p * tmp[i - 1];
        out[8 + i] = q * tmp[6 + i] + p * tmp[7 + i];
    }

    for (i = 0; i < 16; i++) {
        out[i] = tmp[i];
    }
}

// Same code as Majora's Mask AudioHeap_ClearFilter.
void func_80011788(s16 *filter) {
    s32 i;

    for (i = 0; i < 8; i++) {
        filter[i] = 0;
    }
}

// Same code as Majora's Mask AudioHeap_LoadLowPassFilter. PORT: D_8008D660 is lifted as the ROM's bytes
// (big-endian s16 coefficients).
void func_800117B8(s16 *filter, s32 cutoff) {
    s32 i;

    for (i = 0; i < 8; i++) {
        filter[i] = (s16)Port_ReadBE16(&D_8008D660[(cutoff * 8 + i) * 2]);
    }
}

// Same code as Majora's Mask AudioHeap_LoadHighPassFilter (D_8008D760, big-endian like D_8008D660).
void func_8001180C(s16 *filter, s32 cutoff) {
    s32 i;

    for (i = 0; i < 8; i++) {
        filter[i] = (s16)Port_ReadBE16(&D_8008D760[((cutoff - 1) * 8 + i) * 2]);
    }
}

// Same code as Majora's Mask AudioHeap_LoadFilter. D_8008D850 holds band-stop and D_8008DEE0 band-pass filter
// coefficients. The filter is left unset when both cutoffs are equal and nonzero.
void func_80011864(s16 *filter, s32 lowPassCutoff, s32 highPassCutoff) {
    s32 i;
    s32 j;
    s32 k;
    s32 cutOff;

    if ((lowPassCutoff == 0) && (highPassCutoff == 0)) {
        // Identity filter.
        func_800117B8(filter, 0);
    } else if (highPassCutoff == 0) {
        func_800117B8(filter, lowPassCutoff);
    } else if (lowPassCutoff == 0) {
        func_8001180C(filter, highPassCutoff);
    } else {
        k = 0;
        j = 14;

        cutOff = lowPassCutoff;
        if (lowPassCutoff < highPassCutoff) {
            for (i = 1; i < cutOff; i++) {
                k += j;
                j--;
            }

            k += highPassCutoff - lowPassCutoff - 1;
            for (i = 0; i < 8; i++) {
                // Reads coefficients at k + i rather than 8 * k + i.
                filter[i] = D_8008D850[k + i];
            }
        } else if (highPassCutoff < lowPassCutoff) {
            cutOff = highPassCutoff;
            for (i = 1; i < cutOff; i++) {
                k += j;
                j--;
            }

            k += lowPassCutoff - highPassCutoff - 1;
            for (i = 0; i < 8; i++) {
                filter[i] = D_8008DEE0[k + i];
            }
        }
    }
}

// Same code as Majora's Mask AudioHeap_UpdateReverb (empty).
void func_80011A40(SynthesisReverb *reverb) {
}

// Same code as Majora's Mask AudioHeap_UpdateReverbs.
void func_80011A48(void) {
    s32 count;
    s32 i;
    s32 j;

    if (gAudioContext.audioBufferParameters.specUnk4 == 2) {
        count = 2;
    } else {
        count = 1;
    }

    for (i = 0; i < gAudioContext.numSynthesisReverbs; i++) {
        for (j = 0; j < count; j++) {
            func_80011A40(&gAudioContext.synthesisReverbs[i]);
        }
    }
}

// Same code as Majora's Mask AudioHeap_ClearAiBuffers (0x540 samples per buffer).
void func_80011B0C(void) {
    s32 curAiBufferIndex = gAudioContext.curAiBufferIndex;
    s32 i;

    gAudioContext.numSamplesPerFrame[curAiBufferIndex] = gAudioContext.audioBufferParameters.minAiBufferLength;

    for (i = 0; i < 0x540; i++) {
        gAudioContext.aiBuffers[curAiBufferIndex][i] = 0;
    }
}

// Close to Majora's Mask AudioHeap_ResetStep; Stadium 2 reaches the sequence players through seqPlayerPtrs.
s32 func_80011B78(void) {
    s32 i;
    s32 j;
    s32 count;

    if (gAudioContext.audioBufferParameters.specUnk4 == 2) {
        count = 2;
    } else {
        count = 1;
    }

    switch (gAudioContext.resetStatus) {
        case 5:
            for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
                func_8001CA14(AUDIO_SEQ_PLAYER(i));
            }
            gAudioContext.audioResetFadeOutFramesLeft = 2 / count;
            gAudioContext.resetStatus--;
            break;

        case 4:
            if (gAudioContext.audioResetFadeOutFramesLeft != 0) {
                gAudioContext.audioResetFadeOutFramesLeft--;
                func_80011A48();
            } else {
                for (i = 0; i < gAudioContext.numNotes; i++) {
                    if (gAudioContext.notes[i].sampleState.bitField0.enabled &&
                        (gAudioContext.notes[i].playbackState.adsr.action.s.status != 0)) {
                        gAudioContext.notes[i].playbackState.adsr.fadeOutVel =
                            gAudioContext.audioBufferParameters.updatesPerFrameInv;
                        gAudioContext.notes[i].playbackState.adsr.action.s.release = TRUE;
                    }
                }
                gAudioContext.audioResetFadeOutFramesLeft = 8 / count;
                gAudioContext.resetStatus--;
            }
            break;

        case 3:
            if (gAudioContext.audioResetFadeOutFramesLeft != 0) {
                gAudioContext.audioResetFadeOutFramesLeft--;
                func_80011A48();
            } else {
                gAudioContext.audioResetFadeOutFramesLeft = 2 / count;
                gAudioContext.resetStatus--;
            }
            break;

        case 2:
            func_80011B0C();
            if (gAudioContext.audioResetFadeOutFramesLeft != 0) {
                gAudioContext.audioResetFadeOutFramesLeft--;
            } else {
                gAudioContext.resetStatus--;
                func_80012CA0();
                func_80013174();
            }
            break;

        case 1:
            func_80011E7C();
            gAudioContext.resetStatus = 0;
            for (i = 0; i < 3; i++) {
                gAudioContext.numSamplesPerFrame[i] = gAudioContext.audioBufferParameters.maxAiBufferLength;
                for (j = 0; j < 0x540; j++) {
                    gAudioContext.aiBuffers[i][j] = 0;
                }
            }
            break;
    }

    if (gAudioContext.resetStatus < 3) {
        return FALSE;
    }

    return TRUE;
}

// Same code as Majora's Mask AudioHeap_Init.
// PORT: the notes, channels and sample states are host-sized (sizeof); the N64 allocates 0x100, 0x100 and 0x20 bytes.
// The pools hold the same byte counts as on the N64 plus the room the host's wider structures take (see
// func_80015AB8, which sizes the heap).
void func_80011E7C(void) {
    s32 i;
    s32 j;
    AudioSpec *spec;
    s32 persistentSize;
    s32 temporarySize;
    s32 cachePoolSize;
    s32 miscPoolSize;
    OSIntMask intMask;

    spec = &D_80094658[gAudioContext.specId];
    gAudioContext.sampleDmaCount = 0;

    gAudioContext.audioBufferParameters.samplingFrequency = spec->samplingFrequency;
    gAudioContext.audioBufferParameters.aiSamplingFrequency =
        osAiSetFrequency(gAudioContext.audioBufferParameters.samplingFrequency);

    gAudioContext.audioBufferParameters.samplesPerFrameTarget =
        ((gAudioContext.audioBufferParameters.samplingFrequency / gAudioContext.refreshRate) + 0xF) & 0xFFF0;
    gAudioContext.audioBufferParameters.minAiBufferLength =
        gAudioContext.audioBufferParameters.samplesPerFrameTarget - 0x10;
    gAudioContext.audioBufferParameters.maxAiBufferLength =
        gAudioContext.audioBufferParameters.samplesPerFrameTarget + 0x10;
    gAudioContext.audioBufferParameters.updatesPerFrame =
        ((gAudioContext.audioBufferParameters.samplesPerFrameTarget + 0x10) / 0xD0) + 1;
    gAudioContext.audioBufferParameters.samplesPerUpdate = (gAudioContext.audioBufferParameters.samplesPerFrameTarget /
                                                            gAudioContext.audioBufferParameters.updatesPerFrame) &
                                                           ~7;
    gAudioContext.audioBufferParameters.samplesPerUpdateMax = gAudioContext.audioBufferParameters.samplesPerUpdate + 8;
    gAudioContext.audioBufferParameters.samplesPerUpdateMin = gAudioContext.audioBufferParameters.samplesPerUpdate - 8;

    gAudioContext.audioBufferParameters.resampleRate =
        32000.0f / (s32)gAudioContext.audioBufferParameters.samplingFrequency;
    gAudioContext.audioBufferParameters.updatesPerFrameInvScaled =
        (1.0f / 256.0f) / gAudioContext.audioBufferParameters.updatesPerFrame;
    gAudioContext.audioBufferParameters.updatesPerFrameScaled =
        gAudioContext.audioBufferParameters.updatesPerFrame / 4.0f;
    gAudioContext.audioBufferParameters.updatesPerFrameInv = 1.0f / gAudioContext.audioBufferParameters.updatesPerFrame;

    gAudioContext.sampleDmaBufSize1 = spec->sampleDmaBufSize1;
    gAudioContext.sampleDmaBufSize2 = spec->sampleDmaBufSize2;

    gAudioContext.numNotes = spec->numNotes;
    gAudioContext.audioBufferParameters.numSequencePlayers = spec->numSequencePlayers;
    if (gAudioContext.audioBufferParameters.numSequencePlayers > AUDIO_NUM_GAME_SEQ_PLAYERS) {
        gAudioContext.audioBufferParameters.numSequencePlayers = AUDIO_NUM_GAME_SEQ_PLAYERS;
    }
    // PORT: every spec has the full five; the enhancements' player comes after them (audio_lib.h).
    if (gAudioContext.audioBufferParameters.numSequencePlayers == AUDIO_NUM_GAME_SEQ_PLAYERS) {
        gAudioContext.audioBufferParameters.numSequencePlayers = (AUDIO_NUM_GAME_SEQ_PLAYERS + 1);
    }

    gAudioContext.numAbiCmdsMax = 8;
    gAudioContext.unk_2 = spec->unk_14;

    gAudioContext.maxTempo = (u16)(gAudioContext.audioBufferParameters.updatesPerFrame * 2880000.0f / D_800A42A2 /
                                   gAudioContext.unk_2CF0);

    gAudioContext.unk_2C04 = gAudioContext.refreshRate;
    gAudioContext.unk_2C04 *= gAudioContext.audioBufferParameters.updatesPerFrame;
    gAudioContext.unk_2C04 /= (u32)gAudioContext.audioBufferParameters.aiSamplingFrequency;
    gAudioContext.unk_2C04 /= gAudioContext.maxTempo;

    gAudioContext.audioBufferParameters.specUnk4 = spec->unk_04;
    gAudioContext.audioBufferParameters.samplesPerFrameTarget *= gAudioContext.audioBufferParameters.specUnk4;
    gAudioContext.audioBufferParameters.maxAiBufferLength *= gAudioContext.audioBufferParameters.specUnk4;
    gAudioContext.audioBufferParameters.minAiBufferLength *= gAudioContext.audioBufferParameters.specUnk4;
    gAudioContext.audioBufferParameters.updatesPerFrame *= gAudioContext.audioBufferParameters.specUnk4;

    if (gAudioContext.audioBufferParameters.specUnk4 >= 2) {
        gAudioContext.audioBufferParameters.maxAiBufferLength -= 0x10;
    }

    gAudioContext.maxAudioCmds =
        gAudioContext.numNotes * 20 * gAudioContext.audioBufferParameters.updatesPerFrame + spec->numReverbs * 30 + 0x190;

    persistentSize = spec->persistentSeqCacheSize + spec->persistentFontCacheSize +
                     spec->persistentSampleBankCacheSize + 0x10;
    temporarySize = spec->temporarySeqCacheSize + spec->temporaryFontCacheSize + spec->temporarySampleBankCacheSize +
                    0x10;
    cachePoolSize = persistentSize + temporarySize;
    miscPoolSize = gAudioContext.sessionPool.size - cachePoolSize - 0x100;

    if (gAudioContext.externalPool.startAddr != NULL) {
        gAudioContext.externalPool.curAddr = gAudioContext.externalPool.startAddr;
    }

    gAudioContext.sessionPoolSplit.miscPoolSize = miscPoolSize;
    gAudioContext.sessionPoolSplit.cachePoolSize = cachePoolSize;
    func_8001082C(&gAudioContext.sessionPoolSplit);

    gAudioContext.cachePoolSplit.persistentCommonPoolSize = persistentSize;
    gAudioContext.cachePoolSplit.temporaryCommonPoolSize = temporarySize;
    func_800108B0(&gAudioContext.cachePoolSplit);

    gAudioContext.persistentCommonPoolSplit.seqCacheSize = spec->persistentSeqCacheSize;
    gAudioContext.persistentCommonPoolSplit.fontCacheSize = spec->persistentFontCacheSize;
    gAudioContext.persistentCommonPoolSplit.sampleBankCacheSize = spec->persistentSampleBankCacheSize;
    func_80010934(&gAudioContext.persistentCommonPoolSplit);

    gAudioContext.temporaryCommonPoolSplit.seqCacheSize = spec->temporarySeqCacheSize;
    gAudioContext.temporaryCommonPoolSplit.fontCacheSize = spec->temporaryFontCacheSize;
    gAudioContext.temporaryCommonPoolSplit.sampleBankCacheSize = spec->temporarySampleBankCacheSize;
    func_800109F8(&gAudioContext.temporaryCommonPoolSplit);

    func_80010110();

    gAudioContext.notes = func_80010510(&gAudioContext.miscPool, gAudioContext.numNotes * sizeof(Note));
    AudioVoicePool_Init();
    ResourcePool_InitLists();
    gAudioContext.sampleStateList =
        func_80010510(&gAudioContext.miscPool, gAudioContext.audioBufferParameters.updatesPerFrame *
                                                   gAudioContext.numNotes * sizeof(NoteSampleState));

    for (i = 0; i < 2; i++) {
        gAudioContext.abiCmdBufs[i] = func_800104D8(&gAudioContext.miscPool, gAudioContext.maxAudioCmds * sizeof(Acmd));
    }

    gAudioContext.adsrDecayTable = GbApu_Alloc(&gAudioContext.miscPool, 256 * sizeof(f32));
    func_8000FFCC();

    for (j = 0; j < 3; j++) {
        gAudioContext.synthesisReverbs[j].useReverb = 0;
    }

    gAudioContext.numSynthesisReverbs = spec->numReverbs;
    for (j = 0; j < gAudioContext.numSynthesisReverbs; j++) {
        func_800137AC(j, &spec->reverbSettings[j], 1);
    }

    func_8001FA80();

    for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
        AudioSequence_AllocateChannels(i);
        func_8001F7F0(AUDIO_SEQ_PLAYER(i));
    }

    func_80012598(spec->persistentSampleCacheSize, spec->temporarySampleCacheSize);
    func_8000C614(spec->unk_07 & 7);
    func_80013EF8(gAudioContext.numNotes);
    gAudioContext.preloadSampleStackTop = 0;
    func_80015E58();
    func_80017A90();
    GbApu_ResetSlotFlags();
    gAudioContext.unk_4 = 0x1000;
    func_80017874();

    intMask = osSetIntMask(OS_IM_NONE);
    osWritebackDCacheAll();
    osSetIntMask(intMask);
}

// Same code as Majora's Mask AudioHeap_SearchPermanentCache.
void *func_8001244C(s32 tableType, s32 id) {
    s32 i;

    for (i = 0; i < gAudioContext.permanentPool.count; i++) {
        if ((gAudioContext.permanentEntries[i].tableType == tableType) &&
            (gAudioContext.permanentEntries[i].id == id)) {
            return gAudioContext.permanentEntries[i].addr;
        }
    }
    return NULL;
}

// Same code as Majora's Mask AudioHeap_AllocPermanent.
void *func_800124A4(s32 tableType, s32 id, s32 size) {
    void *addr;
    s32 index = gAudioContext.permanentPool.count;

    addr = GbApu_Alloc(&gAudioContext.permanentPool, size);
    gAudioContext.permanentEntries[index].addr = addr;
    if (addr == NULL) {
        return NULL;
    }
    gAudioContext.permanentEntries[index].tableType = tableType;
    gAudioContext.permanentEntries[index].id = id;
    gAudioContext.permanentEntries[index].size = size;
    return addr; // PORT: v0 still holds GbApu_Alloc's result; the decomp has no return
}

// Same code as Majora's Mask AudioHeap_AllocSampleCache.
void *func_80012528(s32 size, s32 sampleBankId, void *sampleAddr, s8 medium, s32 cache) {
    SampleCacheEntry *entry;

    if (cache == 0) {
        entry = func_80012630(size);
    } else {
        entry = func_80012BC4(size);
    }
    if (entry != NULL) {
        entry->sampleBankId = sampleBankId;
        entry->sampleAddr = sampleAddr;
        entry->origMedium = medium;
        return entry->allocatedAddr;
    }
    return NULL;
}

// Same code as Majora's Mask AudioHeap_InitSampleCaches.
void func_80012598(s32 persistentSize, s32 temporarySize) {
    void *addr;

    addr = func_80010448(&gAudioContext.miscPool, persistentSize);
    if (addr == NULL) {
        gAudioContext.persistentSampleCache.pool.size = 0;
    } else {
        GbApu_InitAllocator(&gAudioContext.persistentSampleCache.pool, addr, persistentSize);
    }

    addr = func_80010448(&gAudioContext.miscPool, temporarySize);
    if (addr == NULL) {
        gAudioContext.temporarySampleCache.pool.size = 0;
    } else {
        GbApu_InitAllocator(&gAudioContext.temporarySampleCache.pool, addr, temporarySize);
    }

    gAudioContext.persistentSampleCache.numEntries = 0;
    gAudioContext.temporarySampleCache.numEntries = 0;
}

// Close to Majora's Mask AudioHeap_AllocTemporarySampleCacheEntry; Stadium 2's temporary sample cache holds one
// entry instead of 128.
SampleCacheEntry *func_80012630(s32 size) {
    void *addr;
    u8 *allocAfter;
    u8 *allocBefore;
    s32 index;
    s32 i;
    SampleCacheEntry *entry;
    AudioPreloadReq *preload;
    AudioSampleCache *cache;
    u8 *startAddr;
    u8 *endAddr;

    cache = &gAudioContext.temporarySampleCache;
    allocBefore = cache->pool.curAddr;
    addr = GbApu_Alloc(&cache->pool, size);
    if (addr == NULL) {
        // Reset the heap and try again. Pointers into the heap are still held, so overlapping allocations are
        // discarded below.
        u8 *oldAddr = cache->pool.curAddr;

        cache->pool.curAddr = cache->pool.startAddr;
        addr = GbApu_Alloc(&cache->pool, size);
        if (addr == NULL) {
            cache->pool.curAddr = oldAddr;
            return NULL;
        }
        allocBefore = cache->pool.startAddr;
    }

    allocAfter = cache->pool.curAddr;

    index = -1;
    for (i = 0; i < gAudioContext.preloadSampleStackTop; i++) {
        preload = &gAudioContext.preloadSampleStack[i];
        if (preload->isFree == FALSE) {
            startAddr = preload->ramAddr;
            endAddr = preload->ramAddr + preload->sample->size - 1;

            if ((endAddr < allocBefore) && (startAddr < allocBefore)) {
                continue;
            }
            if ((endAddr >= allocAfter) && (startAddr >= allocAfter)) {
                continue;
            }

            // Overlap, skip this preload.
            preload->isFree = TRUE;
        }
    }

    for (i = 0; i < cache->numEntries; i++) {
        if (!cache->entries[i].inUse) {
            continue;
        }

        startAddr = cache->entries[i].allocatedAddr;
        endAddr = startAddr + cache->entries[i].size - 1;

        if ((endAddr < allocBefore) && (startAddr < allocBefore)) {
            continue;
        }
        if ((endAddr >= allocAfter) && (startAddr >= allocAfter)) {
            continue;
        }

        // Overlap, discard the existing entry.
        func_80012A90(&cache->entries[i]);
        cache->entries[i].inUse = FALSE;
        if (index == -1) {
            index = i;
        }
    }

    if (index == -1) {
        for (i = 0; i < cache->numEntries; i++) {
            if (!cache->entries[i].inUse) {
                break;
            }
        }

        index = i;
        if (index == cache->numEntries) {
            if (cache->numEntries == 1) {
                return NULL;
            }
            cache->numEntries++;
        }
    }

    entry = &cache->entries[index];
    entry->inUse = TRUE;
    entry->allocatedAddr = addr;
    entry->size = size;

    return entry;
}

// Same code as Majora's Mask AudioHeap_UnapplySampleCacheForFont.
void func_8001291C(SampleCacheEntry *entry, s32 fontId) {
    Drum *drum;
    Instrument *inst;
    SoundEffect *soundEffect;
    s32 instId;
    s32 drumId;
    s32 sfxId;

    for (instId = 0; instId < gAudioContext.soundFontList[fontId].numInstruments; instId++) {
        inst = func_8001A308(fontId, instId);
        if (inst != NULL) {
            if (inst->normalRangeLo != 0) {
                func_80012B80(entry, inst->lowPitchTunedSample.sample);
            }
            if (inst->normalRangeHi != 0x7F) {
                func_80012B80(entry, inst->highPitchTunedSample.sample);
            }
            func_80012B80(entry, inst->normalPitchTunedSample.sample);
        }
    }

    for (drumId = 0; drumId < gAudioContext.soundFontList[fontId].numDrums; drumId++) {
        drum = func_8001A3DC(fontId, drumId);
        if (drum != NULL) {
            func_80012B80(entry, drum->tunedSample.sample);
        }
    }

    for (sfxId = 0; sfxId < gAudioContext.soundFontList[fontId].numSfx; sfxId++) {
        soundEffect = func_8001A4C0(fontId, sfxId);
        if (soundEffect != NULL) {
            func_80012B80(entry, soundEffect->tunedSample.sample);
        }
    }
}

// Same code as Majora's Mask AudioHeap_DiscardSampleCacheEntry (sample bank 0 and 0xFE match every font).
void func_80012A90(SampleCacheEntry *entry) {
    s32 numFonts;
    s32 sampleBankId1;
    s32 sampleBankId2;
    s32 fontId;

    numFonts = gAudioContext.soundFontTable->numEntries;
    for (fontId = 0; fontId < numFonts; fontId++) {
        sampleBankId1 = gAudioContext.soundFontList[fontId].sampleBankId1;
        sampleBankId2 = gAudioContext.soundFontList[fontId].sampleBankId2;
        if (((sampleBankId1 != 0xFF) && (entry->sampleBankId == sampleBankId1)) ||
            ((sampleBankId2 != 0xFF) && (entry->sampleBankId == sampleBankId2)) || (entry->sampleBankId == 0) ||
            (entry->sampleBankId == 0xFE)) {
            if (func_80011250(1, 2, fontId) == NULL) {
                continue;
            }
            if (func_80014190(fontId)) {
                func_8001291C(entry, fontId);
            }
        }
    }
}

// Same code as Majora's Mask AudioHeap_UnapplySampleCache.
void func_80012B80(SampleCacheEntry *entry, Sample *sample) {
    if (sample != NULL) {
        if (sample->sampleAddr == entry->allocatedAddr) {
            sample->sampleAddr = entry->sampleAddr;
            sample->medium = entry->origMedium;
        }
    }
}

// Same code as Majora's Mask AudioHeap_AllocPersistentSampleCacheEntry (one entry).
SampleCacheEntry *func_80012BC4(s32 size) {
    AudioSampleCache *cache = &gAudioContext.persistentSampleCache;
    SampleCacheEntry *entry;
    void *addr;

    addr = GbApu_Alloc(&cache->pool, size);
    if (addr == NULL) {
        return NULL;
    }
    if (cache->numEntries == 1) {
        return NULL;
    }
    entry = &cache->entries[cache->numEntries];
    entry->inUse = TRUE;
    entry->allocatedAddr = addr;
    entry->size = size;
    cache->numEntries++;
    return entry;
}

// Same code as Majora's Mask AudioHeap_DiscardSampleCacheForFont.
void func_80012C64(SampleCacheEntry *entry, s32 sampleBankId1, s32 sampleBankId2, s32 fontId) {
    if ((entry->sampleBankId == sampleBankId1) || (entry->sampleBankId == sampleBankId2) ||
        (entry->sampleBankId == 0)) {
        func_8001291C(entry, fontId);
    }
}

// Same code as Majora's Mask AudioHeap_DiscardSampleCaches.
void func_80012CA0(void) {
    s32 numFonts;
    s32 sampleBankId1;
    s32 sampleBankId2;
    s32 fontId;
    s32 j;

    numFonts = gAudioContext.soundFontTable->numEntries;
    for (fontId = 0; fontId < numFonts; fontId++) {
        sampleBankId1 = gAudioContext.soundFontList[fontId].sampleBankId1;
        sampleBankId2 = gAudioContext.soundFontList[fontId].sampleBankId2;
        if ((sampleBankId1 == 0xFF) && (sampleBankId2 == 0xFF)) {
            continue;
        }
        if ((func_80011250(1, 3, fontId) == NULL) || !func_80014190(fontId)) {
            continue;
        }

        for (j = 0; j < gAudioContext.persistentSampleCache.numEntries; j++) {
            func_80012C64(&gAudioContext.persistentSampleCache.entries[j], sampleBankId1, sampleBankId2, fontId);
        }
        for (j = 0; j < gAudioContext.temporarySampleCache.numEntries; j++) {
            func_80012C64(&gAudioContext.temporarySampleCache.entries[j], sampleBankId1, sampleBankId2, fontId);
        }
    }
}

// An address range move applied to samples by func_80012DF0 (MM StorageChange). The addresses are ROM offsets or
// host pointers, so they are pointer-wide.
typedef struct AudioStorageChange {
    uintptr_t oldAddr;
    uintptr_t newAddr;
    u32 size;
    u8 newMedium;
} AudioStorageChange;

// Same code as Majora's Mask AudioHeap_ChangeStorage. D_800D12F0 selects the direction.
void func_80012DF0(AudioStorageChange *change, Sample *sample) {
    if ((sample != NULL) && ((sample->medium == change->newMedium) || (D_800D12F0 != 1)) &&
        ((sample->medium == 0) || (D_800D12F0 != 0))) {
        uintptr_t startAddr = change->oldAddr;
        uintptr_t endAddr = change->oldAddr + change->size;

        if (((uintptr_t)sample->sampleAddr >= startAddr) && ((uintptr_t)sample->sampleAddr < endAddr)) {
            sample->sampleAddr = (u8 *)((uintptr_t)sample->sampleAddr - startAddr + change->newAddr);
            if (D_800D12F0 == 0) {
                sample->medium = change->newMedium;
            } else {
                sample->medium = 0;
            }
        }
    }
}

// Same code as Majora's Mask AudioHeap_DiscardSampleBank.
void func_80012EAC(s32 sampleBankId) {
    D_800D12F0 = 0;
    func_80012F08(0, sampleBankId);
}

// Same code as Majora's Mask AudioHeap_ApplySampleBankCache.
void func_80012ED8(s32 sampleBankId) {
    D_800D12F0 = 1;
    func_80012F08(1, sampleBankId);
}

// Same code as Majora's Mask AudioHeap_ApplySampleBankCacheInternal: for every loaded font that uses the bank, moves
// its sample addresses between the bank's ROM range and the cached copy (direction chosen by apply).
void func_80012F08(s32 apply, s32 sampleBankId) {
    AudioTable *sampleBankTable;
    AudioTableEntry *entry;
    s32 numFonts;
    s32 instId;
    s32 drumId;
    s32 sfxId;
    AudioStorageChange change;
    s32 sampleBankId1;
    s32 sampleBankId2;
    s32 fontId;
    Drum *drum;
    Instrument *inst;
    SoundEffect *soundEffect;
    uintptr_t oldAddr;

    sampleBankTable = gAudioContext.sampleBankTable;
    numFonts = gAudioContext.soundFontTable->numEntries;
    change.oldAddr = (uintptr_t)func_80011250(2, 2, sampleBankId);
    if (change.oldAddr == 0) {
        return;
    }

    entry = &sampleBankTable->entries[sampleBankId];
    change.size = entry->size;
    change.newMedium = entry->medium;
    change.newAddr = entry->romAddr;

    if (apply && (apply == 1)) {
        oldAddr = change.newAddr;
        change.newAddr = change.oldAddr;
        change.oldAddr = oldAddr;
    }

    for (fontId = 0; fontId < numFonts; fontId++) {
        sampleBankId1 = gAudioContext.soundFontList[fontId].sampleBankId1;
        sampleBankId2 = gAudioContext.soundFontList[fontId].sampleBankId2;
        if ((sampleBankId1 != 0xFF) || (sampleBankId2 != 0xFF)) {
            if (!func_80014190(fontId) || (func_80011250(1, 2, fontId) == NULL)) {
                continue;
            }

            if ((sampleBankId1 != sampleBankId) && (sampleBankId2 != sampleBankId)) {
                continue;
            }

            for (instId = 0; instId < gAudioContext.soundFontList[fontId].numInstruments; instId++) {
                inst = func_8001A308(fontId, instId);
                if (inst != NULL) {
                    if (inst->normalRangeLo != 0) {
                        func_80012DF0(&change, inst->lowPitchTunedSample.sample);
                    }
                    if (inst->normalRangeHi != 0x7F) {
                        func_80012DF0(&change, inst->highPitchTunedSample.sample);
                    }
                    func_80012DF0(&change, inst->normalPitchTunedSample.sample);
                }
            }

            for (drumId = 0; drumId < gAudioContext.soundFontList[fontId].numDrums; drumId++) {
                drum = func_8001A3DC(fontId, drumId);
                if (drum != NULL) {
                    func_80012DF0(&change, drum->tunedSample.sample);
                }
            }

            for (sfxId = 0; sfxId < gAudioContext.soundFontList[fontId].numSfx; sfxId++) {
                soundEffect = func_8001A4C0(fontId, sfxId);
                if (soundEffect != NULL) {
                    func_80012DF0(&change, soundEffect->tunedSample.sample);
                }
            }
        }
    }
}

// Same code as Majora's Mask AudioHeap_DiscardSampleBanks.
void func_80013174(void) {
    AudioCache *cache = &gAudioContext.sampleBankCache;
    AudioPersistentCache *persistent = &cache->persistent;
    AudioTemporaryCache *temporary = &cache->temporary;
    u32 i;

    if (temporary->entries[0].id != -1) {
        func_80012EAC(temporary->entries[0].id);
    }

    if (temporary->entries[1].id != -1) {
        func_80012EAC(temporary->entries[1].id);
    }

    for (i = 0; i < persistent->numEntries; i++) {
        func_80012EAC(persistent->entries[i].id);
    }
}

// Close to Majora's Mask AudioHeap_SetReverbData; Stadium 2 clamps and divides the delay in reverb->delayNumSamples
// itself and resets the buffer positions only when they lie past the new delay. Data types: 0 settings record (a
// pointer, hence intptr_t), 1 delay, 2 decay ratio, 3 sub volume, 4 volume, 5 leak right to left, 6 leak left to right,
// 7/8 left/right low-pass filter cutoff, 9 resample effect extra samples.
void func_80013210(s32 reverbIndex, u32 dataType, intptr_t data, s32 isFirstInit) {
    SynthesisReverb *reverb = &gAudioContext.synthesisReverbs[reverbIndex];

    switch (dataType) {
        case 0:
            func_800137AC(reverbIndex, (ReverbSettings *)data, FALSE);
            break;

        case 1:
            if (data < 4) {
                data = 4;
            }

            reverb->delayNumSamples = data * 64;
            if (reverb->delayNumSamples < 256) {
                reverb->delayNumSamples = 256;
            }

            reverb->delayNumSamples /= reverb->downsampleRate;

            if (!isFirstInit) {
                if (reverb->delayNumSamplesAfterDownsampling < (s32)(data / reverb->downsampleRate)) {
                    break;
                }
                if ((reverb->nextReverbBufPos > reverb->delayNumSamples) ||
                    (reverb->delayNumSamplesUnk > reverb->delayNumSamples)) {
                    reverb->nextReverbBufPos = 0;
                    reverb->delayNumSamplesUnk = 0;
                }
            }

            if ((reverb->downsampleRate != 1) || reverb->resampleEffectOn) {
                reverb->downsamplePitch = 0x8000 / reverb->downsampleRate;
                if (reverb->leftLoadResampleBuf == NULL) {
                    reverb->leftLoadResampleBuf = func_80010510(&gAudioContext.miscPool, 32);
                    reverb->rightLoadResampleBuf = func_80010510(&gAudioContext.miscPool, 32);
                    reverb->leftSaveResampleBuf = func_80010510(&gAudioContext.miscPool, 32);
                    reverb->rightSaveResampleBuf = func_80010510(&gAudioContext.miscPool, 32);
                    if (reverb->rightSaveResampleBuf == NULL) {
                        reverb->downsampleRate = 1;
                    }
                }
            }
            break;

        case 2:
            reverb->decayRatio = data;
            break;

        case 3:
            reverb->subVolume = data;
            break;

        case 4:
            reverb->volume = data;
            break;

        case 5:
            reverb->leakRtl = data;
            break;

        case 6:
            reverb->leakLtr = data;
            break;

        case 7:
            if (data != 0) {
                if (isFirstInit || (reverb->filterLeftInit == NULL)) {
                    reverb->filterLeftState = func_800104D8(&gAudioContext.miscPool, 64);
                    reverb->filterLeftInit = func_800104A0(&gAudioContext.miscPool, 16);
                }

                reverb->filterLeft = reverb->filterLeftInit;
                if (reverb->filterLeft != NULL) {
                    func_800117B8(reverb->filterLeft, data);
                }
            } else {
                reverb->filterLeft = NULL;

                if (isFirstInit) {
                    reverb->filterLeftInit = NULL;
                }
            }
            break;

        case 8:
            if (data != 0) {
                if (isFirstInit || (reverb->filterRightInit == NULL)) {
                    reverb->filterRightState = func_800104D8(&gAudioContext.miscPool, 64);
                    reverb->filterRightInit = func_800104A0(&gAudioContext.miscPool, 16);
                }
                reverb->filterRight = reverb->filterRightInit;
                if (reverb->filterRight != NULL) {
                    func_800117B8(reverb->filterRight, data);
                }
            } else {
                reverb->filterRight = NULL;
                if (isFirstInit) {
                    reverb->filterRightInit = NULL;
                }
            }
            break;

        case 9:
            reverb->resampleEffectExtraSamples = data;
            if (data == 0) {
                reverb->resampleEffectOn = FALSE;
            } else {
                reverb->resampleEffectOn = TRUE;
            }
            break;

        default:
            break;
    }
}

// Same code as Majora's Mask AudioHeap_InitReverb.
void func_800137AC(s32 reverbIndex, ReverbSettings *settings, s32 isFirstInit) {
    SynthesisReverb *reverb = &gAudioContext.synthesisReverbs[reverbIndex];

    if (isFirstInit) {
        reverb->delayNumSamplesAfterDownsampling = settings->delayNumSamples / settings->downsampleRate;
        reverb->leftLoadResampleBuf = NULL;
    } else if (reverb->delayNumSamplesAfterDownsampling < (settings->delayNumSamples / settings->downsampleRate)) {
        return;
    }

    reverb->downsampleRate = settings->downsampleRate;
    reverb->resampleEffectOn = FALSE;
    reverb->resampleEffectExtraSamples = 0;
    reverb->resampleEffectLoadUnk = 0;
    reverb->resampleEffectSaveUnk = 0;
    func_80013210(reverbIndex, 1, settings->delayNumSamples, isFirstInit);
    reverb->decayRatio = settings->decayRatio;
    reverb->volume = settings->volume;
    reverb->subDelay = settings->subDelay * 64;
    reverb->subVolume = settings->subVolume;
    reverb->leakRtl = settings->leakRtl;
    reverb->leakLtr = settings->leakLtr;
    reverb->mixReverbIndex = settings->mixReverbIndex;
    reverb->mixReverbStrength = settings->mixReverbStrength;
    reverb->useReverb = 8; // used as a boolean

    if (isFirstInit) {
        reverb->leftReverbBuf = func_800103F0(&gAudioContext.miscPool, reverb->delayNumSamples * 2);
        reverb->rightReverbBuf = func_800103F0(&gAudioContext.miscPool, reverb->delayNumSamples * 2);
        reverb->resampleFlags = 1;
        reverb->nextReverbBufPos = 0;
        reverb->delayNumSamplesUnk = 0;
        reverb->curFrame = 0;
        reverb->framesToIgnore = 2;
    }

    reverb->tunedSample.sample = &reverb->sample;
    reverb->sample.loop = &reverb->loop;
    reverb->tunedSample.tuning = 1.0f;
    reverb->sample.codec = CODEC_REVERB;
    reverb->sample.medium = MEDIUM_RAM;
    reverb->sample.size = reverb->delayNumSamples * 2;
    reverb->sample.sampleAddr = (u8 *)reverb->leftReverbBuf;
    reverb->loop.header.start = 0;
    reverb->loop.header.count = 1;
    reverb->loop.header.loopEnd = reverb->delayNumSamples;

    func_80013210(reverbIndex, 7, settings->lowPassFilterCutoffLeft, isFirstInit);
    func_80013210(reverbIndex, 8, settings->lowPassFilterCutoffRight, isFirstInit);
}
