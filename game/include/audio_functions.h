#ifndef AUDIO_FUNCTIONS_H
#define AUDIO_FUNCTIONS_H
// Typed prototypes of Stadium 2's N64 sound driver (game/src libaudio/heap.c heap, libaudio/load.c load, libaudio/thread.c thread, libaudio/playback.c
// playback, libaudio/effects.c effects, libaudio/seqplayer.c sequence player, libaudio/synthesis.c synthesis), for the host structures of audio_lib.h.
// PORT: the decomp declared these per file with s32 for pointers; every caller includes this header instead.
// Names in comments are the Majora's Mask decomp's, the best documented revision of the driver.
#include "audio_lib.h"

// ---- data -------------------------------------------------------------------------------------------------------
extern NoteSampleState D_8008F1C4; // gZeroNoteSub (MM gZeroedSampleState)
extern NoteSampleState D_8008F1E4; // gDefaultNoteSub (MM gDefaultSampleState)
extern u32 (*D_80122A24)(s8 value, SequenceChannel *channel); // the custom sequence function being called

// ---- libaudio/heap.c: heap (MM heap.c) ----------------------------------------------------------------------------------
f32 AudioHeap_CalculateAdsrDecay(f32 scaleInv);                                  // CalculateAdsrDecay
void AudioHeap_InitAdsrDecayTable(void);                                         // InitAdsrDecayTable
void AudioHeap_ResetLoadStatus(void);                                         // ResetLoadStatus
void AudioHeap_DiscardFont(s32 fontId);                                   // DiscardFont
void AudioHeap_ReleaseNotesForFont(s32 fontId);                                   // ReleaseNotesForFont
void AudioHeap_DiscardSequence(s32 seqId);                                    // DiscardSequence
void *AudioHeap_WritebackAndUncache(void *addr, s32 size);                        // WritebackDCache
void *AudioHeap_AllocZeroedAttemptExternal(AudioAllocPool *pool, s32 size);              // AllocZeroedAttemptExternal
void *AudioHeap_AllocAttemptExternal(AudioAllocPool *pool, s32 size);              // AllocAttemptExternal
void *AudioHeap_AllocDmaMemory(AudioAllocPool *pool, s32 size);              // AllocDmaMemory
void *AudioHeap_AllocDmaMemoryZeroed(AudioAllocPool *pool, s32 size);              // AllocDmaMemoryZeroed
void *AudioHeap_AllocZeroed(AudioAllocPool *pool, s32 size);              // AllocZeroed
void *AudioHeap_TestAlloc(AudioAllocPool *pool, s32 size);              // TestAlloc
void *AudioHeap_Alloc(AudioAllocPool *pool, s32 size);                // Alloc
void AudioHeap_InitPool(AudioAllocPool *pool, void *addr, s32 size); // InitPool
void AudioHeap_InitPersistentCache(AudioPersistentCache *persistent);             // InitPersistentCache
void AudioHeap_InitTemporaryCache(AudioTemporaryCache *temporary);               // InitTemporaryCache
void AudioHeap_ResetPool(AudioAllocPool *pool);                         // ResetPool
void AudioHeap_PopPersistentCache(s32 tableType);                                // PopPersistentCache
void AudioHeap_InitMainPool(s32 initPoolSize);                             // InitMainPool
void AudioHeap_InitSessionPool(AudioSessionPoolSplit *split);                 // InitSessionPool
void AudioHeap_InitCachePool(AudioCachePoolSplit *split);                   // InitCachePool
void AudioHeap_InitPersistentPoolsAndCaches(AudioCommonPoolSplit *split);                  // InitPersistentPoolsAndCaches
void AudioHeap_InitTemporaryPoolsAndCaches(AudioCommonPoolSplit *split);                  // InitTemporaryPoolsAndCaches
void *AudioHeap_AllocCached(s32 tableType, s32 size, s32 cache, s32 id);  // AllocCached
void *AudioHeap_SearchCaches(s32 tableType, s32 cache, s32 id);            // SearchCaches
void *AudioHeap_SearchRegularCaches(s32 tableType, s32 cache, s32 id);            // SearchRegularCaches
void AudioHeap_CalcTwoPoleFilter(f32 p, f32 q, u16 *out);
void AudioHeap_ClearFilter(s16 *filter);                                  // ClearFilter
void AudioHeap_LoadLowPassFilter(s16 *filter, s32 cutoff);                      // LoadLowPassFilter
void AudioHeap_LoadHighPassFilter(s16 *filter, s32 cutoff);                      // LoadHighPassFilter
void AudioHeap_LoadFilter(s16 *filter, s32 lowPassCutoff, s32 highPassCutoff); // LoadFilter
void AudioHeap_UpdateReverb(SynthesisReverb *reverb);                      // UpdateReverb
void AudioHeap_UpdateReverbs(void);                                         // UpdateReverbs
void AudioHeap_ClearAiBuffers(void);                                         // ClearAiBuffers
s32 AudioHeap_ResetStep(void);                                          // ResetStep
void AudioHeap_ResetLoad(void);                                         // Init
void *AudioHeap_SearchPermanentCache(s32 tableType, s32 id);                       // SearchPermanentCache
void *AudioHeap_AllocPermanent(s32 tableType, s32 id, s32 size);             // AllocPermanent
void *AudioHeap_AllocSampleCache(s32 size, s32 sampleBankId, void *sampleAddr, s8 medium, s32 cache); // AllocSampleCache
void AudioHeap_InitSampleCaches(s32 persistent_size, s32 temporary_size);        // InitSampleCaches
SampleCacheEntry *AudioHeap_AllocTemporarySampleCacheEntry(s32 size);                        // AllocTemporarySampleCacheEntry
void AudioHeap_UnapplySampleCacheForFont(SampleCacheEntry *entry, s32 fontId);          // UnapplySampleCacheForFont
void AudioHeap_DiscardSampleCacheEntry(SampleCacheEntry *entry);                      // DiscardSampleCacheEntry
void AudioHeap_UnapplySampleCache(SampleCacheEntry *entry, Sample *sample);      // UnapplySampleCache
SampleCacheEntry *AudioHeap_AllocPersistentSampleCacheEntry(s32 size);                        // AllocPersistentSampleCacheEntry
void AudioHeap_DiscardSampleCacheForFont(SampleCacheEntry *entry, s32 sampleBankId1, s32 sampleBankId2, s32 fontId);
void AudioHeap_DiscardSampleCaches(void);                                         // DiscardSampleCaches
void AudioHeap_UnapplySampleBankCache(s32 sampleBankId);                             // DiscardSampleBank
void AudioHeap_ApplySampleBankCache(s32 sampleBankId);                             // ApplySampleBankCache
void AudioHeap_ApplySampleBankCacheInternal(s32 apply, s32 sampleBankId);                  // ApplySampleBankCacheInternal
void AudioHeap_DiscardSampleBanks(void);                                         // DiscardSampleBanks
void AudioHeap_SetReverbData(s32 reverbIndex, u32 dataType, intptr_t data, s32 isFirstInit); // SetReverbData
void AudioHeap_InitReverb(s32 reverbIndex, ReverbSettings *settings, s32 isFirstInit); // InitReverb

// ---- libaudio/load.c: load (MM load.c) ----------------------------------------------------------------------------------
s32 func_80013A40(u32 devAddr, u8 *ramAddr, u32 size, s32 medium); // (queue a per-frame DMA)
void func_80013A8C(void); // (issue the queued frame DMAs)
void AudioLoad_DecreaseSampleDmaTtls(void); // DecreaseSampleDmaTtls
void *AudioLoad_DmaSampleData(u32 devAddr, u32 size, s32 arg2, u8 *dmaIndexRef, s32 medium); // DmaSampleData
void AudioLoad_InitSampleDmaBuffers(s32 numNotes); // InitSampleDmaBuffers
s32 AudioLoad_IsFontLoadComplete(s32 fontId); // IsFontLoadComplete
s32 AudioLoad_IsSeqLoadComplete(s32 seqId); // IsSeqLoadComplete
s32 AudioLoad_IsSampleLoadComplete(s32 sampleBankId); // IsSampleLoadComplete
void AudioLoad_SetFontLoadStatus(s32 fontId, s32 loadStatus); // SetFontLoadStatus
void AudioLoad_SetSeqLoadStatus(s32 seqId, s32 loadStatus); // SetSeqLoadStatus
void AudioLoad_SetSampleFontLoadStatusAndApplyCaches(s32 sampleBankId, s32 loadStatus); // SetSampleFontLoadStatusAndApplyCaches
void AudioLoad_SetSampleFontLoadStatus(s32 sampleBankId, s32 loadStatus); // SetSampleFontLoadStatus
void AudioLoad_InitTable(AudioTable *table, u32 romAddr, u16 unkMediumParam); // InitTable
void *AudioLoad_SyncLoadSeqFonts(s32 seqId, u32 *outDefaultFontId); // SyncLoadSeqFonts
void AudioLoad_SyncLoadSeqParts(s32 seqId, s32 arg1, s32 arg2, OSMesgQueue *arg3); // SyncLoadSeqParts
s32 AudioLoad_SyncLoadSample(Sample *sample, s32 fontId); // SyncLoadSample
s32 AudioLoad_SyncLoadInstrument(s32 fontId, s32 instId, s32 drumId); // SyncLoadInstrument
void AudioLoad_AsyncLoad(s32 tableType, s32 id, s32 nChunks, s32 retData, OSMesgQueue *retQueue); // AsyncLoad
void AudioLoad_AsyncLoadSeq(s32 seqId, s32 arg1, s32 retData, OSMesgQueue *retQueue); // AsyncLoadSeq
void AudioLoad_AsyncLoadSampleBank(s32 sampleBankId, s32 arg1, s32 retData, OSMesgQueue *retQueue); // AsyncLoadSampleBank
void AudioLoad_AsyncLoadFont(s32 fontId, s32 arg1, s32 retData, OSMesgQueue *retQueue); // AsyncLoadFont
u8 *AudioLoad_GetFontsForSequence(s32 seqId, u32 *outNumFonts); // GetFontsForSequence
void AudioLoad_DiscardSeqFonts(s32 seqId); // DiscardSeqFonts
void AudioLoad_DiscardFont(s32 fontId); // DiscardFont
void func_800149A8(s32 tableType, s32 id, s32 type, s32 data); // (MM func_8018FA60)
s32 AudioLoad_SyncInitSeqPlayer(s32 playerIndex, s32 seqId, s32 arg2); // SyncInitSeqPlayer
s32 AudioLoad_SyncInitSeqPlayerSkipTicks(s32 playerIndex, s32 seqId, s32 skipTicks); // SyncInitSeqPlayerSkipTicks
s32 AudioLoad_SyncInitSeqPlayerInternal(s32 playerIndex, s32 seqId, s32 arg2); // SyncInitSeqPlayerInternal
u8 *AudioLoad_SyncLoadSeq(s32 seqId); // SyncLoadSeq
uintptr_t AudioLoad_GetSampleBank(u32 sampleBankId, u32 *outMedium); // GetSampleBank
uintptr_t AudioLoad_TrySyncLoadSampleBank(u32 sampleBankId, u32 *outMedium, s32 noLoad); // TrySyncLoadSampleBank
void *AudioLoad_SyncLoadFont(s32 fontId); // SyncLoadFont
void *AudioLoad_SyncLoad(s32 tableType, s32 id, s32 *didAllocate); // SyncLoad
u32 AudioLoad_GetRealTableIndex(s32 tableType, u32 id); // GetRealTableIndex
void *AudioLoad_SearchCaches(s32 tableType, s32 id); // SearchCaches
AudioTable *AudioLoad_GetLoadTable(s32 tableType); // GetLoadTable
void AudioLoad_RelocateFont(s32 fontId, u8 *fontData, SampleBankRelocInfo *sampleBankReloc); // RelocateFont
void AudioLoad_SyncDma(uintptr_t devAddr, u8 *ramAddr, u32 size, s32 medium); // SyncDma
void AudioLoad_SyncDmaUnkMedium(uintptr_t devAddr, u8 *ramAddr, u32 size, s32 unkMediumParam); // SyncDmaUnkMedium
s32 AudioLoad_Dma(OSIoMesg *mesg, u32 priority, s32 direction, uintptr_t devAddr, void *ramAddr, u32 size, OSMesgQueue *reqQueue, s32 medium, const char *dmaFuncType); // Dma
void AudioLoad_Unused1(void); // Unused1
void AudioLoad_SyncLoadSimple(s32 tableType, s32 id); // SyncLoadSimple
void *AudioLoad_AsyncLoadInner(s32 tableType, s32 id, s32 nChunks, s32 retData, OSMesgQueue *retQueue); // AsyncLoadInner
void AudioLoad_ProcessLoads(s32 resetStatus); // ProcessLoads
void AudioLoad_SetDmaHandler(s32 (*callback)(OSPiHandle *, OSIoMesg *, s32)); // SetDmaHandler
void AudioLoad_SetUnusedHandler(void *callback); // SetUnusedHandler
void AudioLoad_InitSoundFont(s32 fontId); // InitSoundFontMeta
void AudioLoad_Init(void *heap, s32 heapSize); // Init
void AudioLoad_InitSlowLoads(void); // InitSlowLoads
s32 AudioLoad_SlowLoadSample(s32 fontId, s32 instId, s8 *isDone); // SlowLoadSample
Sample *AudioLoad_GetFontSample(s32 fontId, s32 instId); // GetFontSample
void AudioLoad_FinishSlowLoad(AudioSlowLoad *slowLoad); // FinishSlowLoad
void AudioLoad_ProcessSlowLoads(s32 resetStatus); // ProcessSlowLoads
void AudioLoad_DmaSlowCopy(AudioSlowLoad *slowLoad, s32 size); // DmaSlowCopy
void AudioLoad_DmaSlowCopyUnkMedium(uintptr_t devAddr, u8 *ramAddr, s32 size, s32 arg3); // DmaSlowCopyUnkMedium
s32 AudioLoad_SlowLoadSeq(s32 seqId, u8 *ramAddr, s8 *isDone); // SlowLoadSeq
void AudioLoad_InitAsyncLoads(void); // InitAsyncLoads
AudioAsyncLoad *AudioLoad_StartAsyncLoadUnkMedium(s32 unkMediumParam, uintptr_t devAddr, void *ramAddr, s32 size, s32 medium, s32 nChunks, OSMesgQueue *retQueue, s32 retMsg); // StartAsyncLoadUnkMedium
AudioAsyncLoad *AudioLoad_StartAsyncLoad(uintptr_t devAddr, void *ramAddr, u32 size, s32 medium, s32 nChunks, OSMesgQueue *retQueue, s32 retMsg); // StartAsyncLoad
void AudioLoad_ProcessAsyncLoads(s32 resetStatus); // ProcessAsyncLoads
void AudioLoad_ProcessAsyncLoadUnkMedium(AudioAsyncLoad *asyncLoad, s32 resetStatus); // ProcessAsyncLoadUnkMedium
void AudioLoad_FinishAsyncLoad(AudioAsyncLoad *asyncLoad); // FinishAsyncLoad
void AudioLoad_ProcessAsyncLoad(AudioAsyncLoad *asyncLoad, s32 resetStatus); // ProcessAsyncLoad
void AudioLoad_AsyncDma(AudioAsyncLoad *asyncLoad, s32 size); // AsyncDma
void AudioLoad_AsyncDmaRamUnloaded(AudioAsyncLoad *asyncLoad, s32 size); // AsyncDmaRamUnloaded
void AudioLoad_AsyncDmaUnkMedium(uintptr_t devAddr, void *ramAddr, s32 size, s32 unkMediumParam); // AsyncDmaUnkMedium
void AudioLoad_RelocateFontAndPreloadSamples(s32 fontId, void *fontData, SampleBankRelocInfo *sampleBankReloc, s32 isAsync); // RelocateFontAndPreloadSamples
s32 AudioLoad_ProcessSamplePreloads(s32 resetStatus); // ProcessSamplePreloads
s32 AudioLoad_AddToSampleSet(Sample *sample, s32 numSamples, Sample **sampleSet); // AddToSampleSet
s32 AudioLoad_GetSamplesForFont(s32 fontId, Sample **sampleSet); // GetSamplesForFont
void AudioLoad_AddUsedSample(TunedSample *tunedSample); // AddUsedSample
void AudioLoad_PreloadSamplesForFont(s32 fontId, s32 async, SampleBankRelocInfo *sampleBankReloc); // PreloadSamplesForFont
void AudioLoad_LoadPermanentSamples(void); // LoadPermanentSamples
void AudioLoad_Unused3(void); // Unused3
void AudioLoad_ScriptLoad(s32 tableType, s32 id, s8 *isDone); // ScriptLoad
void AudioLoad_ProcessScriptLoads(void); // ProcessScriptLoads
void AudioLoad_InitScriptLoads(void); // InitScriptLoads
extern s32 (*D_8008FA70)(OSPiHandle *handle, OSIoMesg *mb, s32 direction); // sDmaHandler

// ---- libaudio/os.c: cache maintenance ---------------------------------------------------------------------------------
void Audio_InvalDCache(void *addr, s32 size);                         // InvalDCache
void Audio_WritebackDCache(void *addr, s32 size);                         // WritebackDCache

// ---- libaudio/synthesis.c: synthesis (MM synthesis.c) -------------------------------------------------------------------------
struct Sample;
void AudioSynth_AddReverbBufferEntry(s32 numSamples, s32 updateIndex, s32 reverbIndex); // AddReverbBufferEntry
void func_8000C614(s32 numStreams);                               // (stream channels) init
void func_8000C6D8(void);                                         // (stream channels) refill
s16 *func_8000C85C(Sample *sample, s32 count, s32 flags, s32 noteIndex); // (stream channels) read
void AudioSynth_SyncSampleStates(s32 updateIndex);                              // SyncSampleStates
Acmd *AudioSynth_Update(Acmd *cmdStart, s32 *numAbiCmds, s16 *aiBufStart, s32 numSamplesPerFrame); // Update
void AudioSynth_DisableSampleStates(s32 updateIndex, s32 noteIndex);               // DisableSampleStates
Acmd *AudioSynth_LoadMixedReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex); // LoadMixedReverbSamples
Acmd *AudioSynth_SaveMixedReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex); // SaveMixedReverbSamples
Acmd *AudioSynth_LeakReverb(Acmd *cmd, SynthesisReverb *reverb);          // LeakReverb
Acmd *AudioSynth_LoadDownsampledReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex);
Acmd *AudioSynth_SaveResampledReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex); // SaveResampledReverbSamples
Acmd *AudioSynth_LoadResampledReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex);
Acmd *AudioSynth_FilterReverb(Acmd *cmd, s32 size, SynthesisReverb *reverb); // FilterReverb
Acmd *AudioSynth_MixOtherReverbIndex(Acmd *cmd, SynthesisReverb *reverb, s32 updateIndex); // MixOtherReverbIndex
void AudioSynth_ClearBuffer(Acmd *cmd, s32 dmem, s32 size);                // ClearBuffer
void AudioSynth_SetBuffer(Acmd *cmd, s32 flags, s32 dmemIn, s32 dmemOut, s32 size); // SetBuffer
void AudioSynth_DMemMove(Acmd *cmd, s32 dmemIn, s32 dmemOut, s32 size); // DMemMove
void AudioSynth_InterL(Acmd *cmd, s32 dmemIn, s32 dmemOut, s32 numSamples); // InterL
void AudioSynth_EnvSetup1(Acmd *cmd, s32 reverbVol, s32 rampReverb, s32 rampLeft, s32 rampRight); // EnvSetup1
void AudioSynth_LoadBuffer(Acmd *cmd, s32 dmemDest, s32 size, void *addrSrc); // LoadBuffer
void AudioSynth_EnvSetup2(Acmd *cmd, s32 volLeft, s32 volRight);         // EnvSetup2
void AudioSynth_S8Dec(Acmd *cmd, s32 flags, s16 *state);             // S8Dec
void AudioSynth_HiLoGain(Acmd *cmd, s32 gain, s32 dmemIn, s32 dmemOut, s32 size); // HiLoGain
void AudioSynth_UnkCmd19(Acmd *cmd, s32 dmem1, s32 dmem2, s32 size, s32 arg4); // UnkCmd19
void AudioSynth_LoadFilterBuffer(Acmd *cmd, s32 flags, s32 buf, s16 *addr);     // LoadFilterBuffer
void AudioSynth_LoadFilterSize(Acmd *cmd, s32 size, s16 *addr);               // LoadFilterSize
Acmd *AudioSynth_LoadDefaultReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex);
Acmd *AudioSynth_LoadSubReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex);
Acmd *AudioSynth_SaveResampledReverbSamplesImpl(Acmd *cmd, u16 dmem, u16 size, uintptr_t startAddr); // SaveResampledReverbSamplesImpl
Acmd *AudioSynth_LoadReverbSamplesImpl(Acmd *cmd, u16 dmem, u16 startPos, s32 size, SynthesisReverb *reverb); // LoadReverbSamplesImpl
Acmd *AudioSynth_SaveReverbSamplesImpl(Acmd *cmd, u16 dmem, u16 startPos, s32 size, SynthesisReverb *reverb); // SaveReverbSamplesImpl
Acmd *AudioSynth_LoadSubReverbSamplesWithoutDownsample(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex);
Acmd *AudioSynth_LoadReverbSamples(Acmd *cmd, s32 numSamplesPerUpdate, SynthesisReverb *reverb, s16 updateIndex);
Acmd *AudioSynth_SaveReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex); // SaveReverbSamples
Acmd *AudioSynth_SaveSubReverbSamples(Acmd *cmd, SynthesisReverb *reverb, s16 updateIndex); // SaveSubReverbSamples
Acmd *AudioSynth_ProcessSamples(s16 *aiBuf, s32 numSamplesPerUpdate, Acmd *cmd, s32 updateIndex); // ProcessSamples
Acmd *AudioSynth_ProcessSample(u32 noteIndex, NoteSampleState *sampleState, NoteSynthesisState *synthState, s16 *aiBuf,
                    s32 numSamplesPerUpdate, Acmd *cmd, s32 updateIndex); // ProcessSample
Acmd *AudioSynth_ApplySurroundEffect(Acmd *cmd, NoteSampleState *sampleState, NoteSynthesisState *synthState, s32 numSamplesPerUpdate,
                    s32 haasDmem, s32 flags); // ApplySurroundEffect
Acmd *AudioSynth_FinalResample(Acmd *cmd, NoteSynthesisState *synthState, s32 size, u16 pitch, u16 inpDmem, s32 resampleFlags);
Acmd *AudioSynth_ProcessEnvelope(Acmd *cmd, NoteSampleState *sampleState, NoteSynthesisState *synthState, s32 numSamplesPerUpdate,
                    u16 dmemSrc, s32 haasEffectDelaySide, s32 flags); // ProcessEnvelope
Acmd *AudioSynth_ApplyHaasEffect(Acmd *cmd, NoteSampleState *sampleState, NoteSynthesisState *synthState, s32 size, s32 flags,
                    s32 haasEffectDelaySide); // ApplyHaasEffect

// ---- libaudio/thread.c: thread (MM thread.c) ------------------------------------------------------------------------------
AudioTask *AudioThread_Update(void);                                   // Update
AudioTask *AudioThread_UpdateImpl(void);                                   // UpdateImpl
void AudioThread_ProcessGlobalCmd(AudioCmd *cmd);                                // ProcessGlobalCmd
void AudioThread_SetFadeOutTimer(s32 seqPlayerIndex, s32 fadeTimer);            // SetFadeOutTimer
void AudioThread_SetFadeInTimer(s32 seqPlayerIndex, s32 fadeTimer);            // SetFadeInTimer
void AudioThread_InitMesgQueuesInternal(void);                                         // InitMesgQueuesInternal
void AudioThread_QueueCmd(u32 opArgs, void **data);                      // QueueCmd
void AudioThread_QueueCmdF32(s32 opArgs, f32 data);                         // QueueCmdF32
void AudioThread_QueueCmdS32(s32 opArgs, s32 data);                         // QueueCmdS32
void AudioThread_QueueCmdS8(s32 opArgs, s8 data);                          // QueueCmdS8
void AudioThread_QueueCmdU16(s32 opArgs, s16 data);                         // QueueCmdU16
void AudioThread_QueueCmdPtr(u32 opArgs, void *data);             // PORT: pointer data
s32 AudioThread_ScheduleProcessCmds(void);                                          // ScheduleProcessCmds
void AudioThread_ResetCmdQueue(void);                                         // ResetCmdQueue
void AudioThread_ProcessCmd(AudioCmd *cmd);                                // ProcessCmd
void AudioThread_ProcessCmds(u32 msg);                                      // ProcessCmds
u32 AudioThread_GetExternalLoadQueueMsg(s32 *retMsg);                                   // GetExternalLoadQueueMsg
u8 *AudioThread_GetFontsForSequence(s32 seqId, u32 *outNumFonts);                   // GetFontsForSequence
void AudioThread_GetSampleBankIdsOfFont(s32 fontId, s32 *sampleBankId1, s32 *sampleBankId2); // GetSampleBankIdsOfFont
s32 func_80018ACC(void);                                          // (MM func_80193C5C)
void AudioThread_WaitForAudioResetQueueP(void);                                         // WaitForAudioResetQueueP
s32 AudioThread_ResetAudioHeap(s32 specId);                                    // ResetAudioHeap
void AudioThread_PreNMIInternal(void);                                         // PreNMIInternal
s8 AudioThread_GetChannelIO(s32 seqPlayerIndex, s32 channelIndex, s32 ioPort); // GetChannelIO
s8 AudioThread_GetSeqPlayerIO(s32 seqPlayerIndex, s32 ioPort);                 // GetSeqPlayerIO
void AudioThread_InitExternalPool(void *addr, s32 size);                         // InitExternalPool
void AudioThread_ResetExternalPool(void);                                         // ResetExternalPool
void AudioThread_ProcessSeqPlayerCmd(SequencePlayer *seqPlayer, AudioCmd *cmd);     // ProcessSeqPlayerCmd
void AudioThread_ProcessChannelCmd(SequenceChannel *channel, AudioCmd *cmd);      // ProcessChannelCmd
void AudioThread_Noop1Cmd(s32 arg0, s32 arg1, s32 arg2);                 // Noop1Cmd (sound effect channel inputs)
void AudioThread_Noop1CmdZeroed(void);                                         // Noop1CmdZeroed
void AudioThread_Noop2Cmd(s32 arg0, s32 arg1);                           // Noop2Cmd (sound effect channel pitch)
void AudioThread_WaitForAudioTask(void);                                         // WaitForAudioTask
s32 AudioThread_GetSamplePosFromStart(s32 seqPlayerIndex, s32 channelIndex, s32 layerIndex); // GetSamplePosFromStart
s32 AudioThread_GetSamplePosUntilEnd(s32 seqPlayerIndex, s32 channelIndex, s32 layerIndex); // GetSamplePosUntilEnd
s32 AudioThread_GetSamplePos(s32 seqPlayerIndex, s32 channelIndex, s32 layerIndex, s32 *loopEnd, s32 *samplePosInt);
s32 AudioThread_GetEnabledNotesCount(void);                                          // GetEnabledNotesCount
s32 AudioThread_GetEnabledSampledNotesCount(void);                                          // GetEnabledSampledNotesCount
s32 AudioThread_CountAndReleaseNotes(s32 flags);                                     // CountAndReleaseNotes
u32 AudioThread_NextRandom(void);                                          // NextRandom
void AudioThread_InitMesgQueues(void);                                         // InitMesgQueues

// ---- libaudio/playback.c: playback (MM playback.c) --------------------------------------------------------------------------
void AudioPlayback_InitSampleState(Note *note, NoteAttributes *attrs);
void AudioPlayback_NoteSetResamplingRate(Note *note, f32 freqScale);
void AudioPlayback_NoteInit(Note *note);                                   // InitNoteSub / NoteInit
void AudioPlayback_NoteDisable(Note *note);                                   // NoteDisable
void AudioPlayback_ProcessNotes(void);                                         // ProcessNotes
TunedSample *AudioPlayback_GetInstrumentTunedSample(Instrument *instrument, s32 semitone); // GetInstrumentTunedSample
Instrument *AudioPlayback_GetInstrumentInner(s32 fontId, s32 instId);                // GetInstrumentInner
Drum *AudioPlayback_GetDrum(s32 fontId, s32 drumId);                      // GetDrum
SoundEffect *AudioPlayback_GetSoundEffect(s32 fontId, s32 sfxId);                // GetSoundEffect
s32 AudioPlayback_SetFontInstrument(s32 instrumentType, s32 fontId, s32 index, void *value); // SetFontInstrument
void AudioPlayback_SeqLayerDecayRelease(SequenceLayer *layer, s32 target);   // SeqLayerDecayRelease
void AudioPlayback_SeqLayerNoteDecay(SequenceLayer *layer);                         // SeqLayerNoteDecay
void AudioPlayback_SeqLayerNoteRelease(SequenceLayer *layer);                         // SeqLayerNoteRelease
void AudioList_InitNoteList(AudioListItem *list);                          // AudioList_InitEmpty
void AudioList_InitNoteLists(NotePool *pool);                               // InitNoteLists
void AudioList_InitNoteFreeList(void);                                // InitNoteFreeList
void AudioList_ClearNotePool(NotePool *pool);                         // NotePoolClear
void AudioList_FillNotePool(NotePool *pool, s32 count);      // NotePoolFill
void AudioList_PushFront(AudioListItem *list, AudioListItem *item);     // AudioList_PushFront
void AudioList_Remove(AudioListItem *item);                          // AudioList_Remove
Note *AudioList_FindNodeWithPrioLessThan(AudioListItem *list, s32 limit);              // FindNodeWithPrioLessThan
void AudioPlayback_NoteInitForLayer(Note *note, SequenceLayer *layer);             // NoteInitForLayer
void func_8001AFAC(Note *note, SequenceLayer *layer);             // NoteReleaseAndTakeOwnership
void AudioPlayback_NoteReleaseAndTakeOwnership(Note *note, SequenceLayer *layer); // NoteReleaseAndTakeOwnership (decaying)
Note *AudioPlayback_AllocNoteFromDisabled(NotePool *pool, SequenceLayer *layer);        // AllocNoteFromDisabled
Note *AudioPlayback_AllocNoteFromDecaying(NotePool *pool, SequenceLayer *layer);        // AllocNoteFromDecaying
Note *AudioPlayback_AllocNoteFromActive(NotePool *pool, SequenceLayer *layer);        // AllocNoteFromActive
Note *func_8001B1A8(NotePool *pool, SequenceLayer *layer);        // AllocNoteFromPool
Note *AudioPlayback_AllocNote(SequenceLayer *layer);         // AllocNote
void AudioPlayback_NoteInitAll(void);                                   // NoteInitAll

// ---- libaudio/effects.c: effects (MM effects.c) ----------------------------------------------------------------------------
void AudioScript_SequenceChannelProcessSound(SequenceChannel *channel, s32 recalculateVolume, s32 applyBend);
void AudioScript_SequencePlayerProcessSound(SequencePlayer *seqPlayer);             // SequencePlayerProcessSound
f32 AudioEffects_UpdatePortamento(Portamento *portamento);                        // UpdatePortamento
s16 AudioEffects_GetVibratoPitchChange(VibratoState *vib);                             // GetVibratoPitchChange
f32 AudioEffects_UpdateVibrato(VibratoState *vib);                       // UpdateVibrato
void AudioEffects_UpdatePortamentoAndVibrato(Note *note);                                   // UpdatePortamentoAndVibrato
void AudioEffects_InitVibrato(Note *note);                               // InitVibrato
void AudioEffects_InitPortamento(Note *note);                                   // InitPortamento
void AudioEffects_InitAdsr(AdsrState *adsr, EnvelopePoint *envelope, s16 *volOut); // InitAdsr
f32 AudioEffects_UpdateAdsr(AdsrState *adsr);                            // UpdateAdsr

// ---- libaudio/seqplayer.c: sequence player (MM seqplayer.c) ------------------------------------------------------------------
s32 AudioScript_GetScriptControlFlowArgument(u8 **arg0, u8 arg1);                            // GetScriptControlFlowArgument
s32 AudioScript_HandleScriptFlowControl(SequencePlayer *player, SeqScriptState *state, s32 cmd, s32 cmd_arg); // HandleScriptFlowControl
void AudioScript_InitSequenceChannel(SequenceChannel *channel);                     // InitSequenceChannel
s32 AudioScript_SeqChannelSetLayer(SequenceChannel *channel, s32 index); // SeqChannelSetLayer
void AudioScript_SeqLayerDisable(SequenceLayer *layer);                    // SeqLayerDisable
void AudioScript_SeqLayerFree(SequenceChannel *channel, s32 layerIndex);     // SeqLayerFree
void AudioScript_SequenceChannelDisable(SequenceChannel *channel);                     // SequenceChannelDisable
void AudioScript_SequencePlayerSetupChannels(SequencePlayer *seqPlayer, u16 channelBits);   // SequencePlayerSetupChannels
void AudioScript_SequencePlayerDisableChannels(SequencePlayer *seqPlayer, s32 channelBitsUnused); // SequencePlayerDisableChannels
void AudioScript_SequenceChannelEnable(SequencePlayer *seqPlayer, u8 channelIndex, u8 *script); // SequenceChannelEnable
void AudioScript_SequencePlayerDisableAsFinished(SequencePlayer *seqPlayer);                    // SequencePlayerDisableAsFinished
void AudioScript_SequencePlayerDisable(SequencePlayer *seqPlayer);            // SequencePlayerDisable
void AudioList_PushBack(AudioListItem *list, AudioListItem *item);     // AudioList_PushBack
void *AudioList_PopBack(AudioListItem *list);                         // AudioList_PopBack
void AudioScript_InitLayerFreelist(void);                                   // InitLayerFreelist
u8 AudioScript_ScriptReadU8(u8 **arg0);                                      // ScriptReadU8
s16 AudioScript_ScriptReadS16(u8 **arg0);                                     // ScriptReadS16
u16 AudioScript_ScriptReadCompressedU16(u8 **arg0);                                     // ScriptReadCompressedU16
void AudioScript_SeqLayerProcessScript(SequenceLayer *layer);               // SeqLayerProcessScript
void AudioScript_SeqLayerProcessScriptStep1(SequenceLayer *layer);                // SeqLayerProcessScriptStep1
s32 AudioScript_SeqLayerProcessScriptStep5(SequenceLayer *layer, s32 sameSound);           // Step5
s32 AudioScript_SeqLayerProcessScriptStep2(SequenceLayer *layer);                          // Step2
s32 AudioScript_SeqLayerProcessScriptStep4(SequenceLayer *layer, s32 cmd);                 // Step4
s32 AudioScript_SeqLayerProcessScriptStep3(SequenceLayer *layer, s32 cmd);                 // Step3
void AudioScript_SetChannelPriorities(SequenceChannel *channel, u8 priority);        // SetChannelPriorities
u8 AudioScript_GetInstrument(SequenceChannel *channel, u8 instId, Instrument **instOut, AdsrSettings *adsr);
void AudioScript_SetInstrument(SequenceChannel *channel, u8 instId); // SetInstrument
void AudioScript_SequenceChannelSetVolume(SequenceChannel *channel, u8 volume);          // SequenceChannelSetVolume
void AudioScript_SequenceChannelProcessScript(SequenceChannel *channel);                     // SequenceChannelProcessScript
void AudioScript_SequencePlayerProcessSequence(SequencePlayer *seqPlayer);                    // SequencePlayerProcessSequence
void AudioScript_ProcessSequences(s32 updateIndex);              // ProcessSequences
void AudioScript_SkipForwardSequence(SequencePlayer *seqPlayer);                    // SkipForwardSequence
void AudioScript_ResetSequencePlayer(SequencePlayer *seqPlayer);                    // ResetSequencePlayer
void AudioScript_InitSequencePlayerChannels(s32 playerIndex);             // InitSequencePlayerChannels
void AudioScript_InitSequencePlayer(SequencePlayer *seqPlayer);                    // InitSequencePlayer
void AudioScript_InitSequencePlayers(void);                                         // InitSequencePlayers

#endif
