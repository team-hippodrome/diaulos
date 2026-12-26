// The heap of Stadium 2's N64 sound driver (MM src/audio/lib/heap.c).
// PORT: typed with the host structures of game/include/audio_lib.h; the decomp reached the context, pools and caches
// by N64 offset and kept addresses in s32. Allocations keep host pointers; the N64's uncached (K1) aliases are not
// used on the host.
#include "global.h"
#include "audio_lib.h"
#include "audio_functions.h"


extern AudioSpec gAudioSpecs[];
extern s32 sSampleBankCacheApply; // which way AudioHeap_ChangeStorage moves samples (0 to the cache, 1 back)

// Same code as Majora's Mask AudioHeap_CalculateAdsrDecay.
f32 AudioHeap_CalculateAdsrDecay(f32 scaleInv) {
    return 256.0f * gAudioContext.audioBufferParameters.updatesPerFrameInvScaled / scaleInv;
}

// Fills the 256-entry f32 ADSR decay table whose pointer is at D_8011BE90 + 0x345C.
/* Populates the 256-entry f32 ADSR decay curve at gAudioContext.adsrDecayTable.
 * Matches Majora's Mask AudioHeap_InitAdsrDecayTable. Index 0 is 0.0f; 251..255 use fractional divisors. */
void AudioHeap_InitAdsrDecayTable(void) {
    s32 i;

    gAudioContext.adsrDecayTable[255] = AudioHeap_CalculateAdsrDecay(0.25f);
    gAudioContext.adsrDecayTable[254] = AudioHeap_CalculateAdsrDecay(0.33f);
    gAudioContext.adsrDecayTable[253] = AudioHeap_CalculateAdsrDecay(0.5f);
    gAudioContext.adsrDecayTable[252] = AudioHeap_CalculateAdsrDecay(0.66f);
    gAudioContext.adsrDecayTable[251] = AudioHeap_CalculateAdsrDecay(0.75f);

    for (i = 128; i < 251; i++) {
        gAudioContext.adsrDecayTable[i] = AudioHeap_CalculateAdsrDecay(251 - i);
    }

    for (i = 16; i < 128; i++) {
        gAudioContext.adsrDecayTable[i] = AudioHeap_CalculateAdsrDecay(4 * (143 - i));
    }

    for (i = 1; i < 16; i++) {
        gAudioContext.adsrDecayTable[i] = AudioHeap_CalculateAdsrDecay(60 * (23 - i));
    }

    gAudioContext.adsrDecayTable[0] = 0.0f;
}

// Same code as Star Fox 64 AudioHeap_ResetLoadStatus (src/audio/audio_heap.c).
// Load-status arrays: fonts at +0x3364 (100), sample banks at +0x3300 (100),
// sequences at +0x33C8 (140); status 5 is permanent and is kept.
/* Clears non-permanent (status != 5) entries in fontLoadStatus[100], sampleBankLoadStatus[100],
 * and seqLoadStatus[140]. Matches Star Fox 64 AudioHeap_ResetLoadStatus. */
// Same code as Majora's Mask AudioHeap_ResetLoadStatus (status 5 is permanent and is kept).
void AudioHeap_ResetLoadStatus(void) {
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

/* Stops and frees every active note owned by font_id, marking its sequence layer disabled and finished.
 * Matches Majora's Mask AudioHeap_DiscardFont. */
void AudioHeap_DiscardFont(s32 fontId) {
    s32 i;

    for (i = 0; i < gAudioContext.numNotes; i++) {
        Note *note = &gAudioContext.notes[i];

        if (note->playbackState.fontId == fontId) {
            if ((note->playbackState.status == 0) && (note->playbackState.priority != 0)) {
                note->playbackState.parentLayer->enabled = FALSE;
                note->playbackState.parentLayer->finished = TRUE;
            }
            AudioPlayback_NoteDisable(note);
            AudioList_Remove(&note->listItem);
            AudioList_PushBack(&gAudioContext.noteFreeLists.disabled, &note->listItem);
        }
    }
}

/* Triggers an ADSR release on every active note owned by font_id using updatesPerFrameInv.
 * Matches Majora's Mask AudioHeap_ReleaseNotesForFont. */
void AudioHeap_ReleaseNotesForFont(s32 fontId) {
    s32 i;

    for (i = 0; i < gAudioContext.numNotes; i++) {
        Note *note = &gAudioContext.notes[i];
        NotePlaybackState *playback_state = &note->playbackState;

        if (playback_state->fontId == fontId) {
            if (playback_state->priority != 0) {
                playback_state->priority = 1;
                playback_state->adsr.fadeOutVel = gAudioContext.audioBufferParameters.updatesPerFrameInv;
                playback_state->adsr.action.s.release = TRUE;
            }
        }
    }
}

/* Disables every active sequence player currently playing seq_id via func_8001CA3C.
 * Matches Majora's Mask AudioHeap_DiscardSequence. */
void AudioHeap_DiscardSequence(s32 seqId) {
    s32 i;

    for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
        if (AUDIO_SEQ_PLAYER(i)->enabled && (AUDIO_SEQ_PLAYER(i)->seqId == seqId)) {
            AudioScript_SequencePlayerDisable(AUDIO_SEQ_PLAYER(i));
        }
    }
}

// Same code as Majora's Mask AudioHeap_WritebackDCache. PORT: the N64 returns the uncached (K1) alias,
// addr + 0x20000000; the host has no such alias and returns addr.
void *AudioHeap_WritebackAndUncache(void *addr, s32 size) {
    Audio_WritebackDCache(addr, size);
    return addr;
}

/* Allocates zero-initialized bytes from gAudioContext's external pool (0x8011EBD0) when configured,
 * falling back to the given pool. Matches Majora's Mask AudioHeap_AllocZeroedAttemptExternal. */
void *AudioHeap_AllocZeroedAttemptExternal(AudioAllocPool *pool, s32 size) {
    void *addr = NULL;

    if (gAudioContext.externalPool.startAddr != NULL) {
        addr = AudioHeap_AllocZeroed(&gAudioContext.externalPool, size);
    }
    if (addr == NULL) {
        addr = AudioHeap_AllocZeroed(pool, size);
    }
    return addr;
}

/* Allocates uninitialized bytes from the external pool (0x8011EBD0) when configured,
 * falling back to the given pool. Matches Majora's Mask AudioHeap_AllocAttemptExternal. */
void *AudioHeap_AllocAttemptExternal(AudioAllocPool *pool, s32 size) {
    void *addr = NULL;

    if (gAudioContext.externalPool.startAddr != NULL) {
        addr = AudioHeap_Alloc(&gAudioContext.externalPool, size);
    }
    if (addr == NULL) {
        addr = AudioHeap_Alloc(pool, size);
    }
    return addr;
}

/* Allocates from pool and returns the writeback-flushed KSEG1 uncached address (or 0 on failure).
 * Matches Majora's Mask AudioHeap_AllocDmaMemory. */
void *AudioHeap_AllocDmaMemory(AudioAllocPool *pool, s32 size) {
    void *addr = AudioHeap_Alloc(pool, size);

    if (addr != NULL) {
        addr = AudioHeap_WritebackAndUncache(addr, size);
    }
    return addr;
}

/* Allocates zeroed memory from pool and returns the writeback-flushed KSEG1 uncached address.
 * Matches Majora's Mask AudioHeap_AllocDmaMemoryZeroed. */
void *AudioHeap_AllocDmaMemoryZeroed(AudioAllocPool *pool, s32 size) {
    void *addr = AudioHeap_AllocZeroed(pool, size);

    if (addr != NULL) {
        addr = AudioHeap_WritebackAndUncache(addr, size);
    }
    return addr;
}

/* Allocates 16-byte-aligned memory from pool and clears every byte up to the new cursor to zero.
 * Matches Majora's Mask AudioHeap_AllocZeroed. */
void *AudioHeap_AllocZeroed(AudioAllocPool *pool, s32 size) {
    u8 *addr = AudioHeap_Alloc(pool, size);
    u8 *ptr;

    if (addr != NULL) {
        for (ptr = addr; ptr < pool->curAddr; ptr++) {
            *ptr = 0;
        }
    }
    return addr;
}

// Same code as Majora's Mask AudioHeap_TestAlloc: allocates, then gives the space back.
/* Probes whether pool can satisfy size bytes, rolling curAddr and numEntries back on success.
 * Unused in the US ROM. Matches Majora's Mask AudioHeap_TestAlloc. */
void *AudioHeap_TestAlloc(AudioAllocPool *pool, s32 size) {
    u8 *oldAddr = pool->curAddr;
    void *addr = AudioHeap_Alloc(pool, size);

    if (addr != NULL) {
        pool->curAddr = oldAddr;
        pool->count--;
    }
    return addr;
}

// Same code as Majora's Mask AudioHeap_Alloc (16-byte aligned bump allocation).
/* Performs a 16-byte-aligned bump allocation from an AudioAllocPool, returning 0 if full.
 * Shared by the entire N64 audio driver (notes, fonts, sequences, reverb, and GB APU). */
void *AudioHeap_Alloc(AudioAllocPool *pool, s32 size) {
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

/* Initializes an AudioAllocPool header aligned up to 16 bytes with size reduced by the alignment.
 * Matches Majora's Mask AudioHeap_InitPool. */
void AudioHeap_InitPool(AudioAllocPool *pool, void *addr, s32 size) {
    pool->curAddr = pool->startAddr = (u8 *)ALIGN16((uintptr_t)addr);
    pool->size = size - ((uintptr_t)addr & 0xF);
    pool->count = 0;
}

/* Resets a persistent audio cache's entry count and underlying pool cursor.
 * Matches Majora's Mask AudioHeap_InitPersistentCache. */
void AudioHeap_InitPersistentCache(AudioPersistentCache *persistent) {
    persistent->pool.count = 0;
    persistent->numEntries = 0;
    persistent->pool.curAddr = persistent->pool.startAddr;
}

/* Resets a two-sided temporary audio cache (slot 0 grows up from start, slot 1 down from end).
 * Matches Majora's Mask AudioHeap_InitTemporaryCache. */
void AudioHeap_InitTemporaryCache(AudioTemporaryCache *temporary) {
    temporary->pool.count = 0;
    temporary->nextSide = 0;
    temporary->pool.curAddr = temporary->pool.startAddr;
    temporary->entries[0].addr = temporary->pool.startAddr;
    temporary->entries[1].addr = temporary->pool.startAddr + temporary->pool.size;
    temporary->entries[0].id = -1;
    temporary->entries[1].id = -1;
}

/* Resets an AudioAllocPool's entry count and cursor back to startAddr.
 * Unused in the US ROM. Matches Majora's Mask AudioHeap_ResetPool. */
void AudioHeap_ResetPool(AudioAllocPool *pool) {
    pool->count = 0;
    pool->curAddr = pool->startAddr;
}

// Same code as Majora's Mask AudioHeap_PopPersistentCache.
/* Removes the most recently appended entry from the persistent cache (0 = seq, 1 = font, 2 = bank),
 * discarding its font notes or sample-bank cache mapping and clearing its load status. */
void AudioHeap_PopPersistentCache(s32 tableType) {
    AudioCache *loaded_cache;
    AudioAllocPool *persistentPool;
    AudioPersistentCache *persistent;
    void *entryAddr;
    u8 *loadStatus;

    switch (tableType) {
        case 0:
            loaded_cache = &gAudioContext.seqCache;
            loadStatus = gAudioContext.seqLoadStatus;
            break;

        case 1:
            loaded_cache = &gAudioContext.fontCache;
            loadStatus = gAudioContext.fontLoadStatus;
            break;

        case 2:
            loaded_cache = &gAudioContext.sampleBankCache;
            loadStatus = gAudioContext.sampleFontLoadStatus;
            break;
    }

    persistent = &loaded_cache->persistent;
    persistentPool = &persistent->pool;

    if (persistent->numEntries == 0) {
        return;
    }

    entryAddr = persistent->entries[persistent->numEntries - 1].addr;
    persistentPool->curAddr = entryAddr;
    persistentPool->count--;

    if (tableType == 2) {
        AudioHeap_UnapplySampleBankCache(persistent->entries[persistent->numEntries - 1].id);
    }
    if (tableType == 1) {
        AudioHeap_DiscardFont(persistent->entries[persistent->numEntries - 1].id);
    }

    loadStatus[persistent->entries[persistent->numEntries - 1].id] = 0;
    persistent->numEntries--;
}

// Same code as Majora's Mask AudioHeap_InitMainPool.
/* Splits the raw audio heap into initPool (0x8011EBE0) and sessionPool (0x8011EBC0) and clears
 * externalPool.startAddr. Called once during audio driver startup. //@src/libaudio/load.c */
void AudioHeap_InitMainPool(s32 initPoolSize) {
    AudioHeap_InitPool(&gAudioContext.initPool, gAudioContext.audioHeap, initPoolSize);
    AudioHeap_InitPool(&gAudioContext.sessionPool, gAudioContext.audioHeap + initPoolSize,
                        gAudioContext.audioHeapSize - initPoolSize);
    gAudioContext.externalPool.startAddr = NULL;
}

/* Carves miscPool (0x8011EBF0) and cachePool (0x8011EC20) out of sessionPool.
 * Matches Majora's Mask AudioHeap_InitSessionPool. */
void AudioHeap_InitSessionPool(AudioSessionPoolSplit *split) {
    gAudioContext.sessionPool.curAddr = gAudioContext.sessionPool.startAddr;
    AudioHeap_InitPool(&gAudioContext.miscPool, AudioHeap_Alloc(&gAudioContext.sessionPool, split->miscPoolSize),
                        split->miscPoolSize);
    AudioHeap_InitPool(&gAudioContext.cachePool, AudioHeap_Alloc(&gAudioContext.sessionPool, split->cachePoolSize),
                        split->cachePoolSize);
}

/* Carves persistentCommonPool (0x8011EC30) and temporaryCommonPool (0x8011EC40) out of cachePool.
 * Matches Majora's Mask AudioHeap_InitCachePool. */
void AudioHeap_InitCachePool(AudioCachePoolSplit *split) {
    gAudioContext.cachePool.curAddr = gAudioContext.cachePool.startAddr;
    AudioHeap_InitPool(&gAudioContext.persistentCommonPool,
                        AudioHeap_Alloc(&gAudioContext.cachePool, split->persistentCommonPoolSize),
                        split->persistentCommonPoolSize);
    AudioHeap_InitPool(&gAudioContext.temporaryCommonPool,
                        AudioHeap_Alloc(&gAudioContext.cachePool, split->temporaryCommonPoolSize),
                        split->temporaryCommonPoolSize);
}

/* Allocates and initializes the persistent sequence, font, and sample-bank cache pools.
 * Matches Majora's Mask AudioHeap_InitPersistentPoolsAndCaches. */
void AudioHeap_InitPersistentPoolsAndCaches(AudioCommonPoolSplit *split) {
    gAudioContext.persistentCommonPool.curAddr = gAudioContext.persistentCommonPool.startAddr;
    AudioHeap_InitPool(&gAudioContext.seqCache.persistent.pool,
                        AudioHeap_Alloc(&gAudioContext.persistentCommonPool, split->seqCacheSize), split->seqCacheSize);
    AudioHeap_InitPool(&gAudioContext.fontCache.persistent.pool,
                        AudioHeap_Alloc(&gAudioContext.persistentCommonPool, split->fontCacheSize),
                        split->fontCacheSize);
    AudioHeap_InitPool(&gAudioContext.sampleBankCache.persistent.pool,
                        AudioHeap_Alloc(&gAudioContext.persistentCommonPool, split->sampleBankCacheSize),
                        split->sampleBankCacheSize);
    AudioHeap_InitPersistentCache(&gAudioContext.seqCache.persistent);
    AudioHeap_InitPersistentCache(&gAudioContext.fontCache.persistent);
    AudioHeap_InitPersistentCache(&gAudioContext.sampleBankCache.persistent);
}

/* Allocates and initializes the temporary sequence, font, and sample-bank cache pools.
 * Matches Majora's Mask AudioHeap_InitTemporaryPoolsAndCaches. */
void AudioHeap_InitTemporaryPoolsAndCaches(AudioCommonPoolSplit *split) {
    gAudioContext.temporaryCommonPool.curAddr = gAudioContext.temporaryCommonPool.startAddr;
    AudioHeap_InitPool(&gAudioContext.seqCache.temporary.pool,
                        AudioHeap_Alloc(&gAudioContext.temporaryCommonPool, split->seqCacheSize), split->seqCacheSize);
    AudioHeap_InitPool(&gAudioContext.fontCache.temporary.pool,
                        AudioHeap_Alloc(&gAudioContext.temporaryCommonPool, split->fontCacheSize),
                        split->fontCacheSize);
    AudioHeap_InitPool(&gAudioContext.sampleBankCache.temporary.pool,
                        AudioHeap_Alloc(&gAudioContext.temporaryCommonPool, split->sampleBankCacheSize),
                        split->sampleBankCacheSize);
    AudioHeap_InitTemporaryCache(&gAudioContext.seqCache.temporary);
    AudioHeap_InitTemporaryCache(&gAudioContext.fontCache.temporary);
    AudioHeap_InitTemporaryCache(&gAudioContext.sampleBankCache.temporary);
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

// table_type: 0 = sequence, 1 = font, 2 = sample bank. cache: 0 = temporary,
// 1 = persistent, 2 = either. Load status values: 0 = not loaded, 1 = in progress,
// 2 = complete, 3 = discardable, 4 = maybe discardable.
// D_8011EAB8 is the note count (D_8011BE90 + 0x2C28), D_8011F2F8 the note array
// (D_8011BE90 + 0x3468), and D_8011EA80 the sequence player count.
/* Allocates space for a sequence (0), sound font (1), or sample bank (2) in temporary (0),
 * persistent (1), or either (2) cache, evicting inactive or opposite-side temporary entries as needed.
 * Matches Majora's Mask AudioHeap_AllocCached. */
// Same code as Majora's Mask AudioHeap_AllocCached. tableType: 0 sequence, 1 font, 2 sample bank. cache: 0
// temporary, 1 persistent, 2 either. Load status: 0 not loaded, 1 in progress, 2 complete, 3 discardable, 4 maybe
// discardable.
void *AudioHeap_AllocCached(s32 table_type, s32 size, s32 cache, s32 id) {
    AudioCache *loaded_cache;
    AudioTemporaryCache *temporary_cache;
    AudioAllocPool *temporary_pool;
    void *persistent_addr;
    void *temporary_addr;
    u8 load_status_entry0;
    u8 load_status_entry1;
    s32 i;
    u8 *load_status;
    s32 side;

    switch (table_type) {
        case 0:
            loaded_cache = &gAudioContext.seqCache;
            load_status = gAudioContext.seqLoadStatus;
            break;

        case 1:
            loaded_cache = &gAudioContext.fontCache;
            load_status = gAudioContext.fontLoadStatus;
            break;

        case 2:
            loaded_cache = &gAudioContext.sampleBankCache;
            load_status = gAudioContext.sampleFontLoadStatus;
            break;
    }

    if (cache == 0) {
        temporary_cache = &loaded_cache->temporary;
        temporary_pool = &temporary_cache->pool;

        if (temporary_pool->size < size) {
            return NULL;
        }

        load_status_entry0 = (temporary_cache->entries[0].id == -1) ? 0 : load_status[temporary_cache->entries[0].id];
        load_status_entry1 = (temporary_cache->entries[1].id == -1) ? 0 : load_status[temporary_cache->entries[1].id];

        if (table_type == 1) {
            if (load_status_entry0 == 4) {
                if (!AudioHeap_FontInUse(temporary_cache->entries[0].id)) {
                    AudioLoad_SetFontLoadStatus(temporary_cache->entries[0].id, 3);
                    load_status_entry0 = 3;
                }
            }

            if (load_status_entry1 == 4) {
                if (!AudioHeap_FontInUse(temporary_cache->entries[1].id)) {
                    AudioLoad_SetFontLoadStatus(temporary_cache->entries[1].id, 3);
                    load_status_entry1 = 3;
                }
            }
        }

        if (load_status_entry0 == 0) {
            temporary_cache->nextSide = 0;
        } else if (load_status_entry1 == 0) {
            temporary_cache->nextSide = 1;
        } else if ((load_status_entry0 == 3) && (load_status_entry1 == 3)) {
            // Use the opposite side from last time.
        } else if (load_status_entry0 == 3) {
            temporary_cache->nextSide = 0;
        } else if (load_status_entry1 == 3) {
            temporary_cache->nextSide = 1;
        } else {
            // Check if there is a side which isn't in active use, if so, evict that one.
            if (table_type == 0) {
                if (load_status_entry0 == 2) {
                    for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
                        if (AUDIO_SEQ_PLAYER(i)->enabled &&
                            (AUDIO_SEQ_PLAYER(i)->seqId == temporary_cache->entries[0].id)) {
                            break;
                        }
                    }

                    if (i == gAudioContext.audioBufferParameters.numSequencePlayers) {
                        temporary_cache->nextSide = 0;
                        goto done;
                    }
                }

                if (load_status_entry1 == 2) {
                    for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
                        if (AUDIO_SEQ_PLAYER(i)->enabled &&
                            (AUDIO_SEQ_PLAYER(i)->seqId == temporary_cache->entries[1].id)) {
                            break;
                        }
                    }

                    if (i == gAudioContext.audioBufferParameters.numSequencePlayers) {
                        temporary_cache->nextSide = 1;
                        goto done;
                    }
                }
            } else if (table_type == 1) {
                if (load_status_entry0 == 2) {
                    if (!AudioHeap_FontInUse(temporary_cache->entries[0].id)) {
                        temporary_cache->nextSide = 0;
                        goto done;
                    }
                }

                if (load_status_entry1 == 2) {
                    if (!AudioHeap_FontInUse(temporary_cache->entries[1].id)) {
                        temporary_cache->nextSide = 1;
                        goto done;
                    }
                }
            }

            // No such luck. Evict the side that wasn't chosen last time, except if it is being loaded into.
            if (temporary_cache->nextSide == 0) {
                if (load_status_entry0 == 1) {
                    if (load_status_entry1 == 1) {
                        return NULL; // Both sides are being loaded into.
                    }
                    temporary_cache->nextSide = 1;
                }
            } else {
                if (load_status_entry1 == 1) {
                    if (load_status_entry0 == 1) {
                        return NULL;
                    }
                    temporary_cache->nextSide = 0;
                }
            }
        }
    done:

        side = temporary_cache->nextSide;

        if (temporary_cache->entries[side].id != -1) {
            if (table_type == 2) {
                AudioHeap_UnapplySampleBankCache(temporary_cache->entries[side].id);
            }

            load_status[temporary_cache->entries[side].id] = 0;

            if (table_type == 1) {
                AudioHeap_DiscardFont(temporary_cache->entries[side].id);
            }
        }

        switch (side) {
            case 0:
                temporary_cache->entries[0].addr = temporary_pool->startAddr;
                temporary_cache->entries[0].id = id;
                temporary_cache->entries[0].size = size;
                temporary_pool->curAddr = temporary_pool->startAddr + size;

                if ((temporary_cache->entries[1].id != -1) &&
                    (temporary_cache->entries[1].addr < temporary_pool->curAddr)) {
                    if (table_type == 2) {
                        AudioHeap_UnapplySampleBankCache(temporary_cache->entries[1].id);
                    }

                    load_status[temporary_cache->entries[1].id] = 0;

                    switch (table_type) {
                        case 0:
                            AudioHeap_DiscardSequence(temporary_cache->entries[1].id);
                            break;

                        case 1:
                            AudioHeap_DiscardFont(temporary_cache->entries[1].id);
                            break;
                    }

                    temporary_cache->entries[1].id = -1;
                    temporary_cache->entries[1].addr = temporary_pool->startAddr + temporary_pool->size;
                }

                temporary_addr = temporary_cache->entries[0].addr;
                break;

            case 1:
                temporary_cache->entries[1].addr =
                    (u8 *)((uintptr_t)(temporary_pool->startAddr + temporary_pool->size - size) & ~(uintptr_t)0xF);
                temporary_cache->entries[1].id = id;
                temporary_cache->entries[1].size = size;
                if ((temporary_cache->entries[0].id != -1) &&
                    (temporary_cache->entries[1].addr < temporary_pool->curAddr)) {
                    if (table_type == 2) {
                        AudioHeap_UnapplySampleBankCache(temporary_cache->entries[0].id);
                    }

                    load_status[temporary_cache->entries[0].id] = 0;

                    switch (table_type) {
                        case 0:
                            AudioHeap_DiscardSequence(temporary_cache->entries[0].id);
                            break;

                        case 1:
                            AudioHeap_DiscardFont(temporary_cache->entries[0].id);
                            break;
                    }

                    temporary_cache->entries[0].id = -1;
                    temporary_pool->curAddr = temporary_pool->startAddr;
                }

                temporary_addr = temporary_cache->entries[1].addr;
                break;

            default:
                return NULL;
        }

        temporary_cache->nextSide ^= 1;
        return temporary_addr;
    }

    persistent_addr = AudioHeap_Alloc(&loaded_cache->persistent.pool, size);
    loaded_cache->persistent.entries[loaded_cache->persistent.numEntries].addr = persistent_addr;

    if (persistent_addr == NULL) {
        switch (cache) {
            case 2:
                return AudioHeap_AllocCached(table_type, size, 0, id);

            case 0:
            case 1:
                return NULL;
        }
    }

    loaded_cache->persistent.entries[loaded_cache->persistent.numEntries].id = id;
    loaded_cache->persistent.entries[loaded_cache->persistent.numEntries].size = size;

    return loaded_cache->persistent.entries[loaded_cache->persistent.numEntries++].addr;
}

// Same code as Majora's Mask AudioHeap_SearchCaches (cache 3: the permanent cache only).
/* Looks up an asset in the permanent cache first, then (unless cache == 3) in regular caches.
 * Matches Majora's Mask AudioHeap_SearchCaches. */
void *AudioHeap_SearchCaches(s32 tableType, s32 cache, s32 id) {
    void *addr = AudioHeap_SearchPermanentCache(tableType, id);

    if (addr != NULL) {
        return addr;
    }
    if (cache == 3) {
        return NULL;
    }
    return AudioHeap_SearchRegularCaches(tableType, cache, id);
}

/* Searches the temporary (0), persistent (1), or both (2) caches for (table_type, id).
 * Matches Majora's Mask AudioHeap_SearchRegularCaches. */
void *AudioHeap_SearchRegularCaches(s32 tableType, s32 cache, s32 id) {
    u32 i;
    AudioCache *loaded_cache;
    AudioTemporaryCache *temporary;
    AudioPersistentCache *persistent;

    switch (tableType) {
        case 0:
            loaded_cache = &gAudioContext.seqCache;
            break;

        case 1:
            loaded_cache = &gAudioContext.fontCache;
            break;

        case 2:
            loaded_cache = &gAudioContext.sampleBankCache;
            break;
    }

    temporary = &loaded_cache->temporary;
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

    persistent = &loaded_cache->persistent;
    for (i = 0; i < persistent->numEntries; i++) {
        if (persistent->entries[i].id == id) {
            return persistent->entries[i].addr;
        }
    }

    if (cache == 2) {
        return AudioHeap_SearchCaches(tableType, 0, id);
    }
    return NULL;
}

// Same code as Star Fox 64 func_8000CAF4 (src/audio/audio_heap.c).
// Unused here as well. The loop stores into out instead of tmp, so later
// iterations read uninitialized tmp entries.
/* Unused two-pole filter coefficient helper matching Star Fox 64 func_8000CAF4.
 * Contains an original store-target bug writing to out instead of tmp inside the recurrence loop. */
// Same code as Star Fox 64 func_8000CAF4 (unused). The loop stores into out instead of tmp, so later iterations
// read uninitialized tmp entries; the host zeroes tmp.
void AudioHeap_CalcTwoPoleFilter(f32 p, f32 q, u16 *out) {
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

// clang-format off
/* Zeroes an 8-tap (16-byte) s16 FIR filter buffer in two 4-tap stores.
 * Unused in the US ROM. Matches Majora's Mask AudioHeap_ClearFilter.
 * Kept on one line because IDO's scheduler swaps li a0,8 / move v0,zero when split across lines. */
void AudioHeap_ClearFilter(s16 *filter) {
    s32 i;

    for (i = 0; i < 8; i++) {
        filter[i] = 0;
    }
}

/* Copies an 8-tap s16 low-pass FIR kernel (index 0 is identity) from sLowPassFilterData.
 * Matches Majora's Mask AudioHeap_LoadLowPassFilter. */
// Same code as Majora's Mask AudioHeap_LoadLowPassFilter. PORT: sLowPassFilterData is lifted as the ROM's bytes
// (big-endian s16 coefficients).
void AudioHeap_LoadLowPassFilter(s16 *filter, s32 cutoff) {
    s32 i;

    for (i = 0; i < 8; i++) {
        filter[i] = (s16)Port_ReadBE16(&sLowPassFilterData[(cutoff * 8 + i) * 2]);
    }
}

// Same code as Majora's Mask AudioHeap_LoadHighPassFilter (sHighPassFilterData, big-endian like sLowPassFilterData).
/* Copies an 8-tap s16 high-pass FIR kernel (1-indexed) from sHighPassFilterData.
 * Matches Majora's Mask AudioHeap_LoadHighPassFilter. */
void AudioHeap_LoadHighPassFilter(s16 *filter, s32 cutoff) {
    s32 i;

    for (i = 0; i < 8; i++) {
        filter[i] = (s16)Port_ReadBE16(&sHighPassFilterData[((cutoff - 1) * 8 + i) * 2]);
    }
}

// Same code as Majora's Mask AudioHeap_LoadFilter (src/audio/lib/heap.c).
// sBandStopFilterData holds band-stop and sBandPassFilterData band-pass filter coefficients.
/* Loads an 8-tap FIR filter kernel (identity, low-pass, high-pass, band-stop, or band-pass).
 * Leaves filter untouched when both cutoffs are equal and nonzero. Matches MM AudioHeap_LoadFilter. */
// Same code as Majora's Mask AudioHeap_LoadFilter. sBandStopFilterData holds band-stop and sBandPassFilterData band-pass filter
// coefficients. The filter is left unset when both cutoffs are equal and nonzero.
void AudioHeap_LoadFilter(s16 *filter, s32 low_pass_cutoff, s32 high_pass_cutoff) {
    s32 i;
    s32 j;
    s32 k;
    s32 cut_off;

    if ((low_pass_cutoff == 0) && (high_pass_cutoff == 0)) {
        // Identity filter.
        AudioHeap_LoadLowPassFilter(filter, 0);
    } else if (high_pass_cutoff == 0) {
        AudioHeap_LoadLowPassFilter(filter, low_pass_cutoff);
    } else if (low_pass_cutoff == 0) {
        AudioHeap_LoadHighPassFilter(filter, high_pass_cutoff);
    } else {
        k = 0;
        j = 14;

        cut_off = low_pass_cutoff;
        if (low_pass_cutoff < high_pass_cutoff) {
            for (i = 1; i < cut_off; i++) {
                k += j;
                j--;
            }

            k += high_pass_cutoff - low_pass_cutoff - 1;
            for (i = 0; i < 8; i++) {
                // Reads coefficients at k + i rather than 8 * k + i.
                //!bug: reads sBandStopFilterData[k + i] instead of sBandStopFilterData[8 * k + i].
                filter[i] = sBandStopFilterData[k + i];
            }
        } else if (high_pass_cutoff < low_pass_cutoff) {
            cut_off = high_pass_cutoff;
            for (i = 1; i < cut_off; i++) {
                k += j;
                j--;
            }

            k += low_pass_cutoff - high_pass_cutoff - 1;
            for (i = 0; i < 8; i++) {
                //!bug: reads sBandPassFilterData[k + i] instead of sBandPassFilterData[8 * k + i].
                filter[i] = sBandPassFilterData[k + i];
            }
        }
    }
}

// Same code as Majora's Mask AudioHeap_UpdateReverb (empty).
/* Empty per-reverb update stub matching Majora's Mask AudioHeap_UpdateReverb. */
void AudioHeap_UpdateReverb(SynthesisReverb *reverb) {
}

/* Calls AudioHeap_UpdateReverb on each active SynthesisReverb (twice per frame when specUnk4 == 2).
 * Matches Majora's Mask AudioHeap_UpdateReverbs. */
void AudioHeap_UpdateReverbs(void) {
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
            AudioHeap_UpdateReverb(&gAudioContext.synthesisReverbs[i]);
        }
    }
}

// Same code as Majora's Mask AudioHeap_ClearAiBuffers (0x540 samples per buffer).
/* Zeroes all 1344 s16 samples of the current AI output buffer and resets its length to minAiBufferLength.
 * Matches Majora's Mask AudioHeap_ClearAiBuffers. */
void AudioHeap_ClearAiBuffers(void) {
    s32 curAiBufferIndex = gAudioContext.curAiBufferIndex;
    s32 i;

    gAudioContext.numSamplesPerFrame[curAiBufferIndex] = gAudioContext.audioBufferParameters.minAiBufferLength;

    for (i = 0; i < 0x540; i++) {
        gAudioContext.aiBuffers[curAiBufferIndex][i] = 0;
    }
}

// Close to Majora's Mask AudioHeap_ResetStep (src/audio/lib/heap.c); GS keeps
// sequence player pointers at D_8011BE90 + 0x604C instead of an inline array.
// Offsets from D_8011BE90: 0x2BDC specUnk4, 0x2BE4 numSamplesPerFrameMax,
// 0x2BF0 sequence player count, 0x2BF8 updatesPerFrameInv, 0x2C28 note count,
// 0x2CF8 AI buffer pointers, 0x2D04 samples per AI buffer, 0x3454 reset status
// (volatile, as in Majora's Mask AudioContext), 0x3458 fade-out frames left,
// 0x3468 note array.
/* Advances the 5-stage audio engine reset state machine (resetStatus 5 -> 0): disables sequence players,
 * releases active notes, waits out fade-out frames, clears AI buffers, discards caches, and calls
 * AudioHeap_ResetLoad. Returns TRUE while resetStatus >= 3 (still synthesizing fade-out). */
// Close to Majora's Mask AudioHeap_ResetStep; Stadium 2 reaches the sequence players through seqPlayerPtrs.
s32 AudioHeap_ResetStep(void) {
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
                AudioScript_SequencePlayerDisableAsFinished(AUDIO_SEQ_PLAYER(i));
            }
            gAudioContext.audioResetFadeOutFramesLeft = 2 / count;
            gAudioContext.resetStatus--;
            break;

        case 4:
            if (gAudioContext.audioResetFadeOutFramesLeft != 0) {
                gAudioContext.audioResetFadeOutFramesLeft--;
                AudioHeap_UpdateReverbs();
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
                AudioHeap_UpdateReverbs();
            } else {
                gAudioContext.audioResetFadeOutFramesLeft = 2 / count;
                gAudioContext.resetStatus--;
            }
            break;

        case 2:
            AudioHeap_ClearAiBuffers();
            if (gAudioContext.audioResetFadeOutFramesLeft != 0) {
                gAudioContext.audioResetFadeOutFramesLeft--;
            } else {
                gAudioContext.resetStatus--;
                AudioHeap_DiscardSampleCaches();
                AudioHeap_DiscardSampleBanks();
            }
            break;

        case 1:
            AudioHeap_ResetLoad();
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

/* Reconfigures the audio engine for gAudioSpecs[gAudioContext.specId]: sets AI sample rate, frame
 * timing, heap pool splits, note and ABI command buffers, ADSR decay table, reverbs, and sequence
 * players, then writes back the entire data cache. Matches Majora's Mask AudioHeap_ResetLoad. */
// Same code as Majora's Mask AudioHeap_Init.
// PORT: the notes, channels and sample states are host-sized (sizeof); the N64 allocates 0x100, 0x100 and 0x20 bytes.
// The pools hold the same byte counts as on the N64 plus the room the host's wider structures take (see
// AudioLoad_Init, which sizes the heap).
void AudioHeap_ResetLoad(void) {
    s32 i;
    s32 j;
    AudioSpec *spec;
    s32 persistent_size;
    s32 temporary_size;
    s32 cachePoolSize;
    s32 miscPoolSize;
    OSIntMask int_mask;

    spec = &gAudioSpecs[gAudioContext.specId];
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

    gAudioContext.maxTempo = (u16)(gAudioContext.audioBufferParameters.updatesPerFrame * 2880000.0f / sAudioTicksPerBeat /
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

    persistent_size = spec->persistentSeqCacheSize + spec->persistentFontCacheSize +
                     spec->persistentSampleBankCacheSize + 0x10;
    temporary_size = spec->temporarySeqCacheSize + spec->temporaryFontCacheSize + spec->temporarySampleBankCacheSize +
                    0x10;
    cachePoolSize = persistent_size + temporary_size;
    miscPoolSize = gAudioContext.sessionPool.size - cachePoolSize - 0x100;

    if (gAudioContext.externalPool.startAddr != NULL) {
        gAudioContext.externalPool.curAddr = gAudioContext.externalPool.startAddr;
    }

    gAudioContext.sessionPoolSplit.miscPoolSize = miscPoolSize;
    gAudioContext.sessionPoolSplit.cachePoolSize = cachePoolSize;
    AudioHeap_InitSessionPool(&gAudioContext.sessionPoolSplit);

    gAudioContext.cachePoolSplit.persistentCommonPoolSize = persistent_size;
    gAudioContext.cachePoolSplit.temporaryCommonPoolSize = temporary_size;
    AudioHeap_InitCachePool(&gAudioContext.cachePoolSplit);

    gAudioContext.persistentCommonPoolSplit.seqCacheSize = spec->persistentSeqCacheSize;
    gAudioContext.persistentCommonPoolSplit.fontCacheSize = spec->persistentFontCacheSize;
    gAudioContext.persistentCommonPoolSplit.sampleBankCacheSize = spec->persistentSampleBankCacheSize;
    AudioHeap_InitPersistentPoolsAndCaches(&gAudioContext.persistentCommonPoolSplit);

    gAudioContext.temporaryCommonPoolSplit.seqCacheSize = spec->temporarySeqCacheSize;
    gAudioContext.temporaryCommonPoolSplit.fontCacheSize = spec->temporaryFontCacheSize;
    gAudioContext.temporaryCommonPoolSplit.sampleBankCacheSize = spec->temporarySampleBankCacheSize;
    AudioHeap_InitTemporaryPoolsAndCaches(&gAudioContext.temporaryCommonPoolSplit);

    AudioHeap_ResetLoadStatus();

    gAudioContext.notes = AudioHeap_AllocZeroed(&gAudioContext.miscPool, gAudioContext.numNotes * sizeof(Note));
    AudioPlayback_NoteInitAll();
    AudioList_InitNoteFreeList();
    gAudioContext.sampleStateList =
        AudioHeap_AllocZeroed(&gAudioContext.miscPool, gAudioContext.audioBufferParameters.updatesPerFrame *
                                                   gAudioContext.numNotes * sizeof(NoteSampleState));

    for (i = 0; i < 2; i++) {
        gAudioContext.abiCmdBufs[i] = AudioHeap_AllocDmaMemoryZeroed(&gAudioContext.miscPool, gAudioContext.maxAudioCmds * sizeof(Acmd));
    }

    gAudioContext.adsrDecayTable = AudioHeap_Alloc(&gAudioContext.miscPool, 256 * sizeof(f32));
    AudioHeap_InitAdsrDecayTable();

    for (j = 0; j < 3; j++) {
        gAudioContext.synthesisReverbs[j].useReverb = 0;
    }

    gAudioContext.numSynthesisReverbs = spec->numReverbs;
    for (j = 0; j < gAudioContext.numSynthesisReverbs; j++) {
        AudioHeap_InitReverb(j, &spec->reverbSettings[j], 1);
    }

    AudioScript_InitSequencePlayers();

    for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
        AudioScript_InitSequencePlayerChannels(i);
        AudioScript_ResetSequencePlayer(AUDIO_SEQ_PLAYER(i));
    }

    AudioHeap_InitSampleCaches(spec->persistentSampleCacheSize, spec->temporarySampleCacheSize);
    func_8000C614(spec->unk_07 & 7);
    AudioLoad_InitSampleDmaBuffers(gAudioContext.numNotes);
    gAudioContext.preloadSampleStackTop = 0;
    AudioLoad_InitSlowLoads();
    AudioLoad_InitScriptLoads();
    AudioLoad_InitAsyncLoads();
    gAudioContext.unk_4 = 0x1000;
    AudioLoad_LoadPermanentSamples();

    int_mask = osSetIntMask(OS_IM_NONE);
    osWritebackDCacheAll();
    osSetIntMask(int_mask);
}

/* Linearly searches gAudioContext.permanentEntries for (table_type, id), returning its address or 0.
 * Matches Majora's Mask AudioHeap_SearchPermanentCache. */
void *AudioHeap_SearchPermanentCache(s32 tableType, s32 id) {
    s32 i;

    for (i = 0; i < gAudioContext.permanentPool.count; i++) {
        if ((gAudioContext.permanentEntries[i].tableType == tableType) &&
            (gAudioContext.permanentEntries[i].id == id)) {
            return gAudioContext.permanentEntries[i].addr;
        }
    }
    return NULL;
}

/* Allocates size bytes from permanentPool (0x8011EF80) and records metadata in permanentEntries.
 * Matches Majora's Mask AudioHeap_AllocPermanent. */
void *AudioHeap_AllocPermanent(s32 tableType, s32 id, s32 size) {
    void *addr;
    s32 index = gAudioContext.permanentPool.count;

    addr = AudioHeap_Alloc(&gAudioContext.permanentPool, size);
    gAudioContext.permanentEntries[index].addr = addr;
    if (addr == NULL) {
        return NULL;
    }
    gAudioContext.permanentEntries[index].tableType = tableType;
    gAudioContext.permanentEntries[index].id = id;
    gAudioContext.permanentEntries[index].size = size;
    return addr; // PORT: v0 still holds AudioHeap_Alloc's result; the decomp has no return
}

// Same code as Majora's Mask AudioHeap_AllocSampleCache.
/* Allocates a temporary (cache == 0) or persistent (cache != 0) sample-cache entry and fills its
 * bank ID, original sample address, and original medium. Matches MM AudioHeap_AllocSampleCache. */
void *AudioHeap_AllocSampleCache(s32 size, s32 sampleBankId, void *sampleAddr, s8 medium, s32 cache) {
    SampleCacheEntry *entry;

    if (cache == 0) {
        entry = AudioHeap_AllocTemporarySampleCacheEntry(size);
    } else {
        entry = AudioHeap_AllocPersistentSampleCacheEntry(size);
    }
    if (entry != NULL) {
        entry->sampleBankId = sampleBankId;
        entry->sampleAddr = sampleAddr;
        entry->origMedium = medium;
        return entry->allocatedAddr;
    }
    return NULL;
}

// Same code as Majora's Mask AudioHeap_InitSampleCaches (src/audio/lib/heap.c).
// Persistent sample cache: pool D_8011F110 (size at +0x3288), entry count at +0x32A4.
// Temporary sample cache: pool D_8011F138 (size at +0x32B0), entry count at +0x32CC.
/* Allocates and initializes the persistent and temporary sample caches from miscPool.
 * All 9 retail AudioSpec presets pass 0 for both sizes. Matches MM AudioHeap_InitSampleCaches. */
// Same code as Majora's Mask AudioHeap_InitSampleCaches.
void AudioHeap_InitSampleCaches(s32 persistent_size, s32 temporary_size) {
    void *addr;

    addr = AudioHeap_AllocAttemptExternal(&gAudioContext.miscPool, persistent_size);
    if (addr == NULL) {
        gAudioContext.persistentSampleCache.pool.size = 0;
    } else {
        AudioHeap_InitPool(&gAudioContext.persistentSampleCache.pool, addr, persistent_size);
    }

    addr = AudioHeap_AllocAttemptExternal(&gAudioContext.miscPool, temporary_size);
    if (addr == NULL) {
        gAudioContext.temporarySampleCache.pool.size = 0;
    } else {
        AudioHeap_InitPool(&gAudioContext.temporarySampleCache.pool, addr, temporary_size);
    }

    gAudioContext.persistentSampleCache.numEntries = 0;
    gAudioContext.temporarySampleCache.numEntries = 0;
}

// Close to Majora's Mask AudioHeap_AllocTemporarySampleCacheEntry (src/audio/lib/heap.c);
// GS's temporary sample cache (D_8011F138) holds one entry instead of 128.
/* Allocates an entry in the 1-slot temporary sample cache, wrapping the pool and evicting overlapping
 * preload requests and cache entries as needed. Matches MM AudioHeap_AllocTemporarySampleCacheEntry. */
// Close to Majora's Mask AudioHeap_AllocTemporarySampleCacheEntry; Stadium 2's temporary sample cache holds one
// entry instead of 128.
SampleCacheEntry *AudioHeap_AllocTemporarySampleCacheEntry(s32 size) {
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
    addr = AudioHeap_Alloc(&cache->pool, size);
    if (addr == NULL) {
        // Reset the heap and try again. Pointers into the heap are still held, so overlapping allocations are
        // discarded below.
        u8 *oldAddr = cache->pool.curAddr;

        cache->pool.curAddr = cache->pool.startAddr;
        addr = AudioHeap_Alloc(&cache->pool, size);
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
        AudioHeap_DiscardSampleCacheEntry(&cache->entries[i]);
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

// Instruments: range low/high at +1/+2, sample pointers at +8 (low), +0x10 (normal),
// +0x18 (high). Drums keep their sample at +4, sound effects at +0.
/* Reverts every instrument, drum, and sound effect sample in font_id that points at entry.
 * Matches Majora's Mask AudioHeap_UnapplySampleCacheForFont. */
void AudioHeap_UnapplySampleCacheForFont(SampleCacheEntry *entry, s32 font_id) {
    Drum *drum;
    Instrument *inst;
    SoundEffect *sound_effect;
    s32 inst_id;
    s32 drum_id;
    s32 sfx_id;

    for (inst_id = 0; inst_id < gAudioContext.soundFontList[font_id].numInstruments; inst_id++) {
        inst = AudioPlayback_GetInstrumentInner(font_id, inst_id);
        if (inst != NULL) {
            if (inst->normalRangeLo != 0) {
                AudioHeap_UnapplySampleCache(entry, inst->lowPitchTunedSample.sample);
            }
            if (inst->normalRangeHi != 0x7F) {
                AudioHeap_UnapplySampleCache(entry, inst->highPitchTunedSample.sample);
            }
            AudioHeap_UnapplySampleCache(entry, inst->normalPitchTunedSample.sample);
        }
    }

    for (drum_id = 0; drum_id < gAudioContext.soundFontList[font_id].numDrums; drum_id++) {
        drum = AudioPlayback_GetDrum(font_id, drum_id);
        if (drum != NULL) {
            AudioHeap_UnapplySampleCache(entry, drum->tunedSample.sample);
        }
    }

    for (sfx_id = 0; sfx_id < gAudioContext.soundFontList[font_id].numSfx; sfx_id++) {
        sound_effect = AudioPlayback_GetSoundEffect(font_id, sfx_id);
        if (sound_effect != NULL) {
            AudioHeap_UnapplySampleCache(entry, sound_effect->tunedSample.sample);
        }
    }
}

// entry + 2 holds the sample bank id; the font table pointer is at D_8011BE90 + 0x2BC4.
/* Scans all loaded fonts matching entry's sample bank ID and reverts cached sample pointers.
 * Matches Majora's Mask AudioHeap_DiscardSampleCacheEntry. */
// Same code as Majora's Mask AudioHeap_DiscardSampleCacheEntry (sample bank 0 and 0xFE match every font).
void AudioHeap_DiscardSampleCacheEntry(SampleCacheEntry *entry) {
    s32 num_fonts;
    s32 sampleBankId1;
    s32 sampleBankId2;
    s32 font_id;

    num_fonts = gAudioContext.soundFontTable->numEntries;
    for (font_id = 0; font_id < num_fonts; font_id++) {
        sampleBankId1 = gAudioContext.soundFontList[font_id].sampleBankId1;
        sampleBankId2 = gAudioContext.soundFontList[font_id].sampleBankId2;
        if (((sampleBankId1 != 0xFF) && (entry->sampleBankId == sampleBankId1)) ||
            ((sampleBankId2 != 0xFF) && (entry->sampleBankId == sampleBankId2)) || (entry->sampleBankId == 0) ||
            (entry->sampleBankId == 0xFE)) {
            if (AudioHeap_SearchCaches(1, 2, font_id) == NULL) {
                continue;
            }
            if (AudioLoad_IsFontLoadComplete(font_id)) {
                AudioHeap_UnapplySampleCacheForFont(entry, font_id);
            }
        }
    }
}

/* Restores a single sample's sampleAddr and medium bits if it matches entry->allocatedAddr.
 * Matches Majora's Mask AudioHeap_UnapplySampleCache. */
void AudioHeap_UnapplySampleCache(SampleCacheEntry *entry, Sample *sample) {
    if (sample != NULL) {
        if (sample->sampleAddr == entry->allocatedAddr) {
            sample->sampleAddr = entry->sampleAddr;
            sample->medium = entry->origMedium;
        }
    }
}

// Same code as Majora's Mask AudioHeap_AllocPersistentSampleCacheEntry (one entry).
/* Allocates an entry in the 1-slot persistent sample cache (D_8011F110).
 * Matches Majora's Mask AudioHeap_AllocPersistentSampleCacheEntry. */
SampleCacheEntry *AudioHeap_AllocPersistentSampleCacheEntry(s32 size) {
    AudioSampleCache *cache = &gAudioContext.persistentSampleCache;
    SampleCacheEntry *entry;
    void *addr;

    addr = AudioHeap_Alloc(&cache->pool, size);
    if (addr == NULL) {
        return NULL;
    }
    if (cache->numEntries == 1) { //!bug: pool allocation above is not rolled back when the single entry slot is full.
        return NULL;
    }
    entry = &cache->entries[cache->numEntries];
    entry->inUse = TRUE;
    entry->allocatedAddr = addr;
    entry->size = size;
    cache->numEntries++;
    return entry;
}

/* Calls AudioHeap_UnapplySampleCacheForFont when entry's bank ID matches either font bank or 0.
 * Matches Majora's Mask AudioHeap_DiscardSampleCacheForFont. */
void AudioHeap_DiscardSampleCacheForFont(SampleCacheEntry *entry, s32 sampleBankId1, s32 sampleBankId2, s32 fontId) {
    if ((entry->sampleBankId == sampleBankId1) || (entry->sampleBankId == sampleBankId2) ||
        (entry->sampleBankId == 0)) {
        AudioHeap_UnapplySampleCacheForFont(entry, fontId);
    }
}

// Sample cache entries are 0x14 bytes: persistent entries start at +0x3290
// (count at +0x32A4), temporary entries at +0x32B8 (count at +0x32CC).
/* Reverts all persistent and temporary sample-cache entries across every permanently loaded font.
 * Called during AudioHeap_ResetStep stage 2. Matches Majora's Mask AudioHeap_DiscardSampleCaches. */
void AudioHeap_DiscardSampleCaches(void) {
    s32 num_fonts;
    s32 sampleBankId1;
    s32 sampleBankId2;
    s32 font_id;
    s32 j;

    num_fonts = gAudioContext.soundFontTable->numEntries;
    for (font_id = 0; font_id < num_fonts; font_id++) {
        sampleBankId1 = gAudioContext.soundFontList[font_id].sampleBankId1;
        sampleBankId2 = gAudioContext.soundFontList[font_id].sampleBankId2;
        if ((sampleBankId1 == 0xFF) && (sampleBankId2 == 0xFF)) {
            continue;
        }
        if ((AudioHeap_SearchCaches(1, 3, font_id) == NULL) || !AudioLoad_IsFontLoadComplete(font_id)) {
            continue;
        }

        for (j = 0; j < gAudioContext.persistentSampleCache.numEntries; j++) {
            AudioHeap_DiscardSampleCacheForFont(&gAudioContext.persistentSampleCache.entries[j], sampleBankId1, sampleBankId2, font_id);
        }
        for (j = 0; j < gAudioContext.temporarySampleCache.numEntries; j++) {
            AudioHeap_DiscardSampleCacheForFont(&gAudioContext.temporarySampleCache.entries[j], sampleBankId1, sampleBankId2, font_id);
        }
    }
}

// An address range move applied to samples by AudioHeap_ChangeStorage (MM StorageChange). The addresses are ROM offsets or
// host pointers, so they are pointer-wide.
typedef struct AudioStorageChange {
    uintptr_t oldAddr;
    uintptr_t newAddr;
    u32 size;
    u8 newMedium;
} AudioStorageChange;

// Same code as Majora's Mask AudioHeap_ChangeStorage (src/audio/lib/heap.c).
// sSampleBankCacheApply selects the direction (set by AudioHeap_UnapplySampleBankCache and
// AudioHeap_ApplySampleBankCache).
/* Relocates a sample's sampleAddr and medium field between ROM and RAM according to
 * sSampleBankCacheApply (0 = revert to original medium, 1 = point into RAM cache). */
// Same code as Majora's Mask AudioHeap_ChangeStorage. sSampleBankCacheApply selects the direction.
void AudioHeap_ChangeStorage(AudioStorageChange *change, Sample *sample) {
    if ((sample != NULL) && ((sample->medium == change->newMedium) || (sSampleBankCacheApply != 1)) &&
        ((sample->medium == 0) || (sSampleBankCacheApply != 0))) {
        uintptr_t start_addr = change->oldAddr;
        uintptr_t end_addr = change->oldAddr + change->size;

        if (((uintptr_t)sample->sampleAddr >= start_addr) && ((uintptr_t)sample->sampleAddr < end_addr)) {
            sample->sampleAddr = (u8 *)((uintptr_t)sample->sampleAddr - start_addr + change->newAddr);
            if (sSampleBankCacheApply == 0) {
                sample->medium = change->newMedium;
            } else {
                sample->medium = 0;
            }
        }
    }
}

// Same code as Majora's Mask AudioHeap_DiscardSampleBank.
void AudioHeap_UnapplySampleBankCache(s32 sampleBankId) {
    sSampleBankCacheApply = 0;
    AudioHeap_ApplySampleBankCacheInternal(0, sampleBankId);
}

/* Redirects all loaded fonts referencing sample_bank_id to use its cached RAM copy.
 * Matches Majora's Mask AudioHeap_ApplySampleBankCache. */
void AudioHeap_ApplySampleBankCache(s32 sampleBankId) {
    sSampleBankCacheApply = 1;
    AudioHeap_ApplySampleBankCacheInternal(1, sampleBankId);
}

// The sample bank table pointer is at D_8011BE90 + 0x2BC8. For every loaded font that
// uses the bank, moves its sample addresses between the bank's ROM range and the
// cached copy (direction chosen by apply).
/* Walks every loaded font using sample_bank_id and shifts its sample pointers between ROM and cache.
 * Matches Majora's Mask AudioHeap_ApplySampleBankCacheInternal. */
// Same code as Majora's Mask AudioHeap_ApplySampleBankCacheInternal: for every loaded font that uses the bank, moves
// its sample addresses between the bank's ROM range and the cached copy (direction chosen by apply).
void AudioHeap_ApplySampleBankCacheInternal(s32 apply, s32 sample_bank_id) {
    AudioTable *sampleBankTable;
    AudioTableEntry *entry;
    s32 num_fonts;
    s32 inst_id;
    s32 drum_id;
    s32 sfx_id;
    AudioStorageChange change;
    s32 sampleBankId1;
    s32 sampleBankId2;
    s32 font_id;
    Drum *drum;
    Instrument *inst;
    SoundEffect *sound_effect;
    uintptr_t oldAddr;

    sampleBankTable = gAudioContext.sampleBankTable;
    num_fonts = gAudioContext.soundFontTable->numEntries;
    change.oldAddr = (uintptr_t)AudioHeap_SearchCaches(2, 2, sample_bank_id);
    if (change.oldAddr == 0) {
        return;
    }

    entry = &sampleBankTable->entries[sample_bank_id];
    change.size = entry->size;
    change.newMedium = entry->medium;
    change.newAddr = entry->romAddr;

    if (apply && (apply == 1)) {
        oldAddr = change.newAddr;
        change.newAddr = change.oldAddr;
        change.oldAddr = oldAddr;
    }

    for (font_id = 0; font_id < num_fonts; font_id++) {
        sampleBankId1 = gAudioContext.soundFontList[font_id].sampleBankId1;
        sampleBankId2 = gAudioContext.soundFontList[font_id].sampleBankId2;
        if ((sampleBankId1 != 0xFF) || (sampleBankId2 != 0xFF)) {
            if (!AudioLoad_IsFontLoadComplete(font_id) || (AudioHeap_SearchCaches(1, 2, font_id) == NULL)) {
                continue;
            }

            if ((sampleBankId1 != sample_bank_id) && (sampleBankId2 != sample_bank_id)) {
                continue;
            }

            for (inst_id = 0; inst_id < gAudioContext.soundFontList[font_id].numInstruments; inst_id++) {
                inst = AudioPlayback_GetInstrumentInner(font_id, inst_id);
                if (inst != NULL) {
                    if (inst->normalRangeLo != 0) {
                        AudioHeap_ChangeStorage(&change, inst->lowPitchTunedSample.sample);
                    }
                    if (inst->normalRangeHi != 0x7F) {
                        AudioHeap_ChangeStorage(&change, inst->highPitchTunedSample.sample);
                    }
                    AudioHeap_ChangeStorage(&change, inst->normalPitchTunedSample.sample);
                }
            }

            for (drum_id = 0; drum_id < gAudioContext.soundFontList[font_id].numDrums; drum_id++) {
                drum = AudioPlayback_GetDrum(font_id, drum_id);
                if (drum != NULL) {
                    AudioHeap_ChangeStorage(&change, drum->tunedSample.sample);
                }
            }

            for (sfx_id = 0; sfx_id < gAudioContext.soundFontList[font_id].numSfx; sfx_id++) {
                sound_effect = AudioPlayback_GetSoundEffect(font_id, sfx_id);
                if (sound_effect != NULL) {
                    AudioHeap_ChangeStorage(&change, sound_effect->tunedSample.sample);
                }
            }
        }
    }
}

// The sample-bank cache is at D_8011BE90 + 0x2FE0 (D_8011EE70): persistent entry
// count at +0 with 12-byte entries (s16 id at +0x1E); the temporary cache at +0xD4
// has entry ids at +0x1E and +0x2A.
/* Unapplies all temporary and persistent cached sample banks during AudioHeap_ResetStep stage 2.
 * Matches Majora's Mask AudioHeap_DiscardSampleBanks. */
void AudioHeap_DiscardSampleBanks(void) {
    AudioCache *cache = &gAudioContext.sampleBankCache;
    AudioPersistentCache *persistent = &cache->persistent;
    AudioTemporaryCache *temporary = &cache->temporary;
    u32 i;

    if (temporary->entries[0].id != -1) {
        AudioHeap_UnapplySampleBankCache(temporary->entries[0].id);
    }

    if (temporary->entries[1].id != -1) {
        AudioHeap_UnapplySampleBankCache(temporary->entries[1].id);
    }

    for (i = 0; i < persistent->numEntries; i++) {
        AudioHeap_UnapplySampleBankCache(persistent->entries[i].id);
    }
}

// Close to Majora's Mask AudioHeap_SetReverbData (src/audio/lib/heap.c); GS
// clamps and divides the delay in reverb->delayNumSamples itself and resets the
// buffer positions only when they lie past the new delay. Data types: 0 settings
// record, 1 delay, 2 decay ratio, 3 sub volume, 4 volume, 5 leak right to left,
// 6 leak left to right, 7/8 left/right low-pass filter cutoff, 9 resample
// effect extra samples.
/* Updates a single SynthesisReverb parameter (0=settings, 1=delay, 2=decay, 3=subVol, 4=vol,
 * 5=leakRtl, 6=leakLtr, 7=leftLPF, 8=rightLPF, 9=resampleExtra). Matches MM AudioHeap_SetReverbData. */
// Close to Majora's Mask AudioHeap_SetReverbData; Stadium 2 clamps and divides the delay in reverb->delayNumSamples
// itself and resets the buffer positions only when they lie past the new delay. Data types: 0 settings record (a
// pointer, hence intptr_t), 1 delay, 2 decay ratio, 3 sub volume, 4 volume, 5 leak right to left, 6 leak left to right,
// 7/8 left/right low-pass filter cutoff, 9 resample effect extra samples.
void AudioHeap_SetReverbData(s32 reverbIndex, u32 dataType, intptr_t data, s32 isFirstInit) {
    SynthesisReverb *reverb = &gAudioContext.synthesisReverbs[reverbIndex];

    switch (dataType) {
        case 0:
            AudioHeap_InitReverb(reverbIndex, (ReverbSettings *)data, FALSE);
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
                    reverb->leftLoadResampleBuf = AudioHeap_AllocZeroed(&gAudioContext.miscPool, 32);
                    reverb->rightLoadResampleBuf = AudioHeap_AllocZeroed(&gAudioContext.miscPool, 32);
                    reverb->leftSaveResampleBuf = AudioHeap_AllocZeroed(&gAudioContext.miscPool, 32);
                    reverb->rightSaveResampleBuf = AudioHeap_AllocZeroed(&gAudioContext.miscPool, 32);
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
                    reverb->filterLeftState = AudioHeap_AllocDmaMemoryZeroed(&gAudioContext.miscPool, 64);
                    reverb->filterLeftInit = AudioHeap_AllocDmaMemory(&gAudioContext.miscPool, 16);
                }

                reverb->filterLeft = reverb->filterLeftInit;
                if (reverb->filterLeft != NULL) {
                    AudioHeap_LoadLowPassFilter(reverb->filterLeft, data);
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
                    reverb->filterRightState = AudioHeap_AllocDmaMemoryZeroed(&gAudioContext.miscPool, 64);
                    reverb->filterRightInit = AudioHeap_AllocDmaMemory(&gAudioContext.miscPool, 16);
                }
                reverb->filterRight = reverb->filterRightInit;
                if (reverb->filterRight != NULL) {
                    AudioHeap_LoadLowPassFilter(reverb->filterRight, data);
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

// Same code as Majora's Mask AudioHeap_InitReverb (src/audio/lib/heap.c).
// D_8011EBF0 is the misc allocation pool (D_8011BE90 + 0x2D60).
/* Initializes or reconfigures gAudioContext.synthesisReverbs[reverb_index] from settings,
 * allocating stereo delay buffers and low-pass filters on first init. Matches MM AudioHeap_InitReverb. */
// Same code as Majora's Mask AudioHeap_InitReverb.
void AudioHeap_InitReverb(s32 reverbIndex, ReverbSettings *settings, s32 isFirstInit) {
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
    AudioHeap_SetReverbData(reverbIndex, 1, settings->delayNumSamples, isFirstInit);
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
        reverb->leftReverbBuf = AudioHeap_AllocZeroedAttemptExternal(&gAudioContext.miscPool, reverb->delayNumSamples * 2);
        reverb->rightReverbBuf = AudioHeap_AllocZeroedAttemptExternal(&gAudioContext.miscPool, reverb->delayNumSamples * 2);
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

    AudioHeap_SetReverbData(reverbIndex, 7, settings->lowPassFilterCutoffLeft, isFirstInit);
    AudioHeap_SetReverbData(reverbIndex, 8, settings->lowPassFilterCutoffRight, isFirstInit);
}
