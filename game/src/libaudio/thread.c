#include "global.h"
#include "audio_functions.h"
#include "libaudio/os.h"

// The N64 sound driver's thread side (Majora's Mask names: src/audio/lib/thread.c): builds each frame's RSP task and
// runs the commands the game queues. Split from libaudio/load.c at AudioThread_Update, which starts 16-aligned right after
// libaudio/load.c's .data and .rodata end padding.

extern void *D_80122A20; // gAudioCustomUpdateFunction
extern void *D_80122A28; // gAudioCustomReverbFunction (MM)
extern void *D_80122A2C; // gAudioCustomSynthFunction (MM)
extern s32 D_8008FA78;   // gAudioContextInitialized
// PORT: D_800871D0 is the s32 blackout flag right after the audio microcode data (dp_intro.c Display_EnableBlackout);
// only its address is used here, as the data's end. Declared u64[] it was lifted as one byte-swapped 8-byte word that
// took D_800871D4's bytes, so the flag read non-zero and every blank screen between scenes was black instead of the
// scene's clear colour (white when the menus fade out to white).
extern s32 D_800871D0;

// File data between AudioLoad_ScriptLoad's and AudioThread_ProcessCmds's statics (rom.yaml .data window).
AudioTask *D_8008FA80 = NULL; // sWaitingAudioTask
s32 D_8008FA84 = 0;

// MM AudioThread_Update
AudioTask *AudioThread_Update(void) {
    u32 prevMask;
    AudioTask *task;

    task = AudioThread_UpdateImpl();
    prevMask = osSetIntMask(1U);
    func_80013A8C();
    osSetIntMask(prevMask);
    return task;
}

// Close to Majora's Mask AudioThread_UpdateImpl; Stadium 2 counts frame DMAs as unsigned, runs the GB channel slots
// (func_8000C6D8) after the script loads and gives the task a DRAM stack (D_8008FC90). Returns the RSP task to run
// this frame, or NULL; the task waiting for the last update of a multi-update frame is kept in D_8008FA80.
AudioTask *AudioThread_UpdateImpl(void) {
    u32 samplesRemainingInAi;
    s32 abiCmdCnt;
    s32 index;
    u32 dmaCount;
    s16 *curAiBuffer;
    OSTask_t *task;
    OSMesg msg;
    u32 validCount;
    u32 i;
    s32 j;

    gAudioContext.totalTaskCount++;
    if ((gAudioContext.totalTaskCount % gAudioContext.audioBufferParameters.specUnk4) != 0) {
        if (D_80122A20 != NULL) {
            ((void (*)(void))D_80122A20)();
        }

        if (gAudioContext.audioBufferParameters.specUnk4 ==
            ((gAudioContext.totalTaskCount % gAudioContext.audioBufferParameters.specUnk4) + 1)) {
            return D_8008FA80;
        } else {
            return NULL;
        }
    }

    osSendMesg(gAudioContext.taskStartQueueP, (OSMesg)(intptr_t)gAudioContext.totalTaskCount, OS_MESG_NOBLOCK);
    gAudioContext.rspTaskIndex ^= 1;
    gAudioContext.curAiBufferIndex++;
    gAudioContext.curAiBufferIndex %= 3;
    index = (gAudioContext.curAiBufferIndex - 2 + 3) % 3;
    samplesRemainingInAi = osAiGetLength() / 4;

    if (gAudioContext.resetTimer < 16) {
        if (gAudioContext.numSamplesPerFrame[index] != 0) {
            Audio_AiSetNextBuffer(gAudioContext.aiBuffers[index], gAudioContext.numSamplesPerFrame[index] * 4);
        }
    }

    if (D_80122A20 != NULL) {
        ((void (*)(void))D_80122A20)();
    }

    dmaCount = gAudioContext.curAudioFrameDmaCount;
    for (i = 0; i < (u32)gAudioContext.curAudioFrameDmaCount; i++) {
        if (osRecvMesg(&gAudioContext.curAudioFrameDmaQueue, NULL, OS_MESG_NOBLOCK) == 0) {
            dmaCount--;
        }
    }

    if (dmaCount != 0) {
        for (i = 0; i < dmaCount; i++) {
            osRecvMesg(&gAudioContext.curAudioFrameDmaQueue, NULL, OS_MESG_BLOCK);
        }
    }

    validCount = MQ_GET_COUNT(&gAudioContext.curAudioFrameDmaQueue);
    if (validCount != 0) {
        for (i = 0; i < validCount; i++) {
            osRecvMesg(&gAudioContext.curAudioFrameDmaQueue, NULL, OS_MESG_NOBLOCK);
        }
    }

    gAudioContext.curAudioFrameDmaCount = 0;
    AudioLoad_DecreaseSampleDmaTtls();
    AudioLoad_ProcessLoads(gAudioContext.resetStatus);
    AudioLoad_ProcessScriptLoads();
    func_8000C6D8();

    if (gAudioContext.resetStatus != 0) {
        if (AudioHeap_ResetStep() == 0) {
            if (gAudioContext.resetStatus == 0) {
                osSendMesg(gAudioContext.audioResetQueueP, (OSMesg)(uintptr_t)gAudioContext.specId, OS_MESG_NOBLOCK);
            }

            D_8008FA80 = NULL;
            return NULL;
        }
    }

    if (gAudioContext.resetTimer > 16) {
        return NULL;
    }
    if (gAudioContext.resetTimer != 0) {
        gAudioContext.resetTimer++;
    }

    gAudioContext.curTask = &gAudioContext.rspTask[gAudioContext.rspTaskIndex];
    gAudioContext.curAbiCmdBuf = gAudioContext.abiCmdBufs[gAudioContext.rspTaskIndex];

    index = gAudioContext.curAiBufferIndex;
    curAiBuffer = gAudioContext.aiBuffers[index];

    gAudioContext.numSamplesPerFrame[index] =
        (s16)((((gAudioContext.audioBufferParameters.samplesPerFrameTarget - samplesRemainingInAi) + 0x80) & ~0xF) +
              0x10);
    if (gAudioContext.numSamplesPerFrame[index] < gAudioContext.audioBufferParameters.minAiBufferLength) {
        gAudioContext.numSamplesPerFrame[index] = gAudioContext.audioBufferParameters.minAiBufferLength;
    }

    if (gAudioContext.numSamplesPerFrame[index] > gAudioContext.audioBufferParameters.maxAiBufferLength) {
        gAudioContext.numSamplesPerFrame[index] = gAudioContext.audioBufferParameters.maxAiBufferLength;
    }

    j = 0;
    if (gAudioContext.resetStatus == 0) {
        // The message packs the command ring's read and end positions.
        while (osRecvMesg(gAudioContext.threadCmdProcQueueP, &msg, OS_MESG_NOBLOCK) != -1) {
            AudioThread_ProcessCmds((u32)(uintptr_t)msg);
            j++;
        }
        if ((j == 0) && gAudioContext.threadCmdQueueFinished) {
            AudioThread_ScheduleProcessCmds();
        }
    }

    gAudioContext.curAbiCmdBuf =
        AudioSynth_Update(gAudioContext.curAbiCmdBuf, &abiCmdCnt, curAiBuffer, gAudioContext.numSamplesPerFrame[index]);

    gAudioContext.audioRandom = (gAudioContext.audioRandom + gAudioContext.totalTaskCount) * osGetCount();
    gAudioContext.audioRandom =
        gAudioContext.audioRandom + gAudioContext.aiBuffers[index][gAudioContext.totalTaskCount & 0xFF];

    index = gAudioContext.rspTaskIndex;
    gAudioContext.curTask->msgQueue = NULL;
    gAudioContext.curTask->unk_44 = NULL;

    task = &gAudioContext.curTask->task.t;
    task->type = M_AUDTASK;
    task->flags = 0;
    task->ucode_boot = (u64 *)D_80000460;
    task->ucode_boot_size = 0x1000;
    task->ucode_data_size = (size_t)((u8 *)&D_800871D0 - (u8 *)D_80086EF0) - 1;
    task->ucode = (u64 *)D_80000460;
    task->ucode_data = D_80086EF0;
    task->ucode_size = 0x1000;
    task->dram_stack = (u64 *)D_8008FC90;
    task->dram_stack_size = 0;
    task->output_buff = NULL;
    task->output_buff_size = NULL;
    task->data_ptr = (u64 *)gAudioContext.abiCmdBufs[index];
    task->data_size = abiCmdCnt * sizeof(Acmd);
    task->yield_data_ptr = NULL;
    task->yield_data_size = 0;

    if (gAudioContext.numAbiCmdsMax < abiCmdCnt) {
        gAudioContext.numAbiCmdsMax = abiCmdCnt;
    }

    if (gAudioContext.audioBufferParameters.specUnk4 == 1) {
        return gAudioContext.curTask;
    } else {
        D_8008FA80 = gAudioContext.curTask;
        return NULL;
    }
}

// MM AudioThread_ProcessGlobalCmd
void AudioThread_ProcessGlobalCmd(AudioCmd *cmd) {
    s32 i;
    Note *note;
    SequencePlayer *seqPlayer;
    SequenceChannel *sfxChannel;
    u32 freqIndex;
    s32 flags;

    seqPlayer = AUDIO_SEQ_PLAYER(cmd->arg0);
    switch (cmd->op) {
        case 0x81:
            AudioLoad_SyncLoadSeqParts(cmd->arg1, cmd->arg2, cmd->asInt, &gAudioContext.externalLoadQueue);
            break;
        case 0x82:
            AudioLoad_SyncInitSeqPlayer(cmd->arg0, cmd->arg1, cmd->arg2);
            AudioThread_SetFadeInTimer(cmd->arg0, cmd->asInt);
            break;
        case 0x85:
            AudioLoad_SyncInitSeqPlayerSkipTicks(cmd->arg0, cmd->arg1, cmd->asInt);
            AudioScript_SkipForwardSequence(seqPlayer);
            break;
        case 0x83:
            if (seqPlayer->enabled) {
                switch (cmd->asInt) {
                    case 0:
                        AudioScript_SequencePlayerDisableAsFinished(seqPlayer);
                        break;
                    default:
                        AudioThread_SetFadeOutTimer(cmd->arg0, cmd->asInt);
                        break;
                }
            }
            break;
        case 0xF0:
            gAudioContext.soundMode = cmd->asInt;
            break;
        case 0xF1:
            if (cmd->arg0 == 0xFF) {
                for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
                    AUDIO_SEQ_PLAYER(i)->muted = TRUE;
                    AUDIO_SEQ_PLAYER(i)->recalculateVolume = TRUE;
                }
            } else {
                seqPlayer->muted = TRUE;
                seqPlayer->recalculateVolume = TRUE;
            }
            break;
        case 0xF2:
            if (cmd->asInt == 1) {
                for (i = 0; i < gAudioContext.numNotes; i++) {
                    note = &gAudioContext.notes[i];
                    if (note->sampleState.bitField0.enabled && (note->playbackState.status == 0) &&
                        (note->playbackState.parentLayer->channel->muteFlags & 8)) {
                        note->sampleState.bitField0.finished = TRUE;
                    }
                }
            }
            if (cmd->arg0 == 0xFF) {
                for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
                    AUDIO_SEQ_PLAYER(i)->muted = FALSE;
                    AUDIO_SEQ_PLAYER(i)->recalculateVolume = TRUE;
                }
            } else {
                seqPlayer->muted = FALSE;
                seqPlayer->recalculateVolume = TRUE;
            }
            break;
        case 0xF3:
            AudioLoad_SyncLoadInstrument(cmd->arg0, cmd->arg1, cmd->arg2);
            break;
        case 0xF4:
            AudioLoad_AsyncLoadSampleBank(cmd->arg0, cmd->arg1, cmd->arg2, &gAudioContext.externalLoadQueue);
            break;
        case 0xF5:
            AudioLoad_AsyncLoadFont(cmd->arg0, cmd->arg1, cmd->arg2, &gAudioContext.externalLoadQueue);
            break;
        case 0xFC:
            AudioLoad_AsyncLoadSeq(cmd->arg0, cmd->arg1, cmd->arg2, &gAudioContext.externalLoadQueue);
            break;
        case 0xF6:
            AudioLoad_DiscardSeqFonts(cmd->arg1);
            break;
        case 0x90:
            gAudioContext.threadCmdChannelMask[cmd->arg0] = cmd->asUShort;
            break;
        case 0xF9:
            gAudioContext.resetStatus = 5;
            gAudioContext.specId = cmd->asInt;
            break;
        case 0xFA:
            // The sound effect player's channel takes three script inputs, or ports[4] = -1 to stop
            sfxChannel = gAudioContext.sfxSeqPlayer.channels[0];
            if (cmd->asInt == 0) {
                sfxChannel->seqScriptIO[4] = -1;
            } else {
                sfxChannel->seqScriptIO[2] = cmd->arg1;
                sfxChannel->seqScriptIO[1] = cmd->arg0;
                sfxChannel->seqScriptIO[0] = cmd->arg2;
            }
            break;
        case 0xFD:
            sfxChannel = gAudioContext.sfxSeqPlayer.channels[0];
            freqIndex = cmd->asInt + 0x80;
            sfxChannel->freqScale = D_8008EB94[freqIndex];
            sfxChannel->changes.s.freqScale = TRUE;
            freqIndex = cmd->arg2;
            sfxChannel->vibrato.vibratoDepthTarget = freqIndex * 4;
            sfxChannel->vibrato.vibratoDepthChangeDelay = 0x20;
            break;
        case 0xFB:
            D_80122A20 = cmd->asPtr;
            break;
        case 0xE4:
            if (cmd->arg2 == 0xFF) {
                D_80122A28 = cmd->asPtr;
            } else if (cmd->arg2 == 0xFE) {
                D_80122A2C = cmd->asPtr;
            } else {
                gAudioContext.customSeqFunctions[cmd->arg2] = (u32(*)(s8, SequenceChannel *))cmd->asPtr;
            }
            break;
        case 0xE0:
        case 0xE1:
        case 0xE2:
            AudioPlayback_SetFontInstrument(cmd->op - 0xE0, cmd->arg1, cmd->arg2, cmd->asPtr);
            break;
        case 0xFE:
            flags = cmd->asInt;
            if (flags == 1) {
                for (i = 0; i < gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
                    if (AUDIO_SEQ_PLAYER(i)->enabled) {
                        AudioScript_SequencePlayerDisableAsFinished(AUDIO_SEQ_PLAYER(i));
                    }
                }
            }
            AudioThread_CountAndReleaseNotes(flags);
            break;
        case 0xE3:
            AudioHeap_PopPersistentCache(cmd->asInt);
            break;
        case 0xE5:
            func_800149A8(cmd->arg0, cmd->arg1, cmd->arg2, cmd->asInt);
            break;
        case 0xE6:
            // PORT: data type 0 passes a ReverbSettings pointer, the others a number
            AudioHeap_SetReverbData(cmd->arg1, cmd->arg0, (cmd->arg0 == 0) ? (intptr_t)cmd->asPtr : (intptr_t)cmd->asInt, 0);
            break;
    }
}

// MM AudioThread_SetFadeOutTimer
void AudioThread_SetFadeOutTimer(s32 seqPlayerIndex, s32 fadeTimer) {
    SequencePlayer *seqPlayer = AUDIO_SEQ_PLAYER(seqPlayerIndex);

    if (fadeTimer == 0) {
        fadeTimer = 1;
    }
    seqPlayer->state = 2;
    seqPlayer->fadeTimer = fadeTimer;
    seqPlayer->fadeVelocity = -(seqPlayer->fadeVolume / (f32)fadeTimer);
}

// MM AudioThread_SetFadeInTimer
void AudioThread_SetFadeInTimer(s32 seqPlayerIndex, s32 fadeTimer) {
    SequencePlayer *seqPlayer;

    if (fadeTimer != 0) {
        seqPlayer = AUDIO_SEQ_PLAYER(seqPlayerIndex);
        seqPlayer->state = 1;
        seqPlayer->storedFadeTimer = fadeTimer;
        seqPlayer->fadeTimer = fadeTimer;
        seqPlayer->fadeVolume = 0.0f;
        seqPlayer->fadeVelocity = 0.0f;
    }
}

// MM AudioThread_InitMesgQueuesInternal
void AudioThread_InitMesgQueuesInternal(void) {
    gAudioContext.threadCmdWritePos = 0;
    gAudioContext.threadCmdReadPos = 0;
    gAudioContext.threadCmdQueueFinished = FALSE;
    gAudioContext.taskStartQueueP = &gAudioContext.taskStartQueue;
    gAudioContext.threadCmdProcQueueP = &gAudioContext.threadCmdProcQueue;
    gAudioContext.audioResetQueueP = &gAudioContext.audioResetQueue;
    osCreateMesgQueue(gAudioContext.taskStartQueueP, gAudioContext.taskStartMsgs, 1);
    osCreateMesgQueue(gAudioContext.threadCmdProcQueueP, gAudioContext.threadCmdProcMsgBuf, 4);
    osCreateMesgQueue(gAudioContext.audioResetQueueP, gAudioContext.audioResetMesgs, 1);
}

// MM AudioThread_QueueCmd: appends a command (op/args word, data) to the ring; a full ring drops it.
void AudioThread_QueueCmd(u32 opArgs, void **data) {
    AudioCmd *cmd = &gAudioContext.threadCmdBuf[gAudioContext.threadCmdWritePos & 0xFF];

    cmd->opArgs = opArgs;
    cmd->asPtr = *data;

    gAudioContext.threadCmdWritePos++;

    if (gAudioContext.threadCmdReadPos == gAudioContext.threadCmdWritePos) {
        gAudioContext.threadCmdWritePos--;
    }
}

// PORT: the typed queue functions below fill the data union through its own member instead of passing the address of
// a 32-bit value as void ** (which reads past it on a 64-bit host); a small value lands where the command reads it.
// MM AudioThread_QueueCmdF32
void AudioThread_QueueCmdF32(s32 opArgs, f32 data) {
    AudioCmd value = { 0 };

    value.asFloat = data;
    AudioThread_QueueCmd(opArgs, &value.asPtr);
}

// MM AudioThread_QueueCmdS32
void AudioThread_QueueCmdS32(s32 opArgs, s32 data) {
    AudioCmd value = { 0 };

    value.asInt = data;
    AudioThread_QueueCmd(opArgs, &value.asPtr);
}

// MM AudioThread_QueueCmdS8
void AudioThread_QueueCmdS8(s32 opArgs, s8 data) {
    AudioCmd value = { 0 };

    value.asSbyte = data;
    AudioThread_QueueCmd(opArgs, &value.asPtr);
}

// MM AudioThread_QueueCmdU16
void AudioThread_QueueCmdU16(s32 opArgs, s16 data) {
    AudioCmd value = { 0 };

    value.asUShort = data;
    AudioThread_QueueCmd(opArgs, &value.asPtr);
}

// PORT: commands whose data is a pointer (callbacks, tables). The game passed these through AudioThread_QueueCmdS32 as s32.
void AudioThread_QueueCmdPtr(u32 opArgs, void *data) {
    AudioThread_QueueCmd(opArgs, &data);
}

// MM AudioThread_ScheduleProcessCmds without the queue-size tracking.
s32 AudioThread_ScheduleProcessCmds(void) {
    s32 ret;

    if (!Port_AudioEnabled()) { // PORT: sound engine off (PORT_AUDIO=0): AudioThread_InitMesgQueuesInternal never made the queue; drop the commands
        gAudioContext.threadCmdReadPos = gAudioContext.threadCmdWritePos;
        return 0;
    }

    ret = osSendMesg(gAudioContext.threadCmdProcQueueP,
                     (OSMesg)(uintptr_t)(((gAudioContext.threadCmdReadPos & 0xFF) << 8) |
                                         (gAudioContext.threadCmdWritePos & 0xFF)),
                     OS_MESG_NOBLOCK);
    if (ret != -1) {
        gAudioContext.threadCmdReadPos = gAudioContext.threadCmdWritePos;
        ret = 0;
    } else {
        return -1;
    }
    return ret;
}

// MM AudioThread_ResetCmdQueue
void AudioThread_ResetCmdQueue(void) {
    gAudioContext.threadCmdReadPos = gAudioContext.threadCmdWritePos;
    gAudioContext.threadCmdQueueFinished = FALSE;
}

// Same code as Ocarina of Time Audio_ProcessCmd; Stadium 2 treats every op >= 0xE0 as global and keeps the sequence
// players as a pointer array.
void AudioThread_ProcessCmd(AudioCmd *cmd) {
    SequencePlayer *seqPlayer;
    u16 channelMask;
    s32 i;

    if ((cmd->op & 0xF0) >= 0xE0) {
        AudioThread_ProcessGlobalCmd(cmd);
        return;
    }

    if (cmd->arg0 < gAudioContext.audioBufferParameters.numSequencePlayers) {
        seqPlayer = AUDIO_SEQ_PLAYER(cmd->arg0);
        if (cmd->op & 0x80) {
            AudioThread_ProcessGlobalCmd(cmd);
            return;
        }
        if (cmd->op & 0x40) {
            AudioThread_ProcessSeqPlayerCmd(seqPlayer, cmd);
            return;
        }
        if (cmd->arg1 < 0x10) {
            AudioThread_ProcessChannelCmd(seqPlayer->channels[cmd->arg1], cmd);
            return;
        }
        if (cmd->arg1 == 0xFF) {
            channelMask = gAudioContext.threadCmdChannelMask[cmd->arg0];
            for (i = 0; i < 16; i++) {
                if (channelMask & 1) {
                    AudioThread_ProcessChannelCmd(seqPlayer->channels[i], cmd);
                }
                channelMask = channelMask >> 1;
            }
        }
    }
}

// Same code as Ocarina of Time Audio_ProcessCmds.
void AudioThread_ProcessCmds(u32 msg) {
    static u8 sCurCmdRdPos = 0;
    AudioCmd *cmd;
    u8 endPos;

    if (!gAudioContext.threadCmdQueueFinished) {
        sCurCmdRdPos = msg >> 8;
    }

    while (TRUE) {
        endPos = msg & 0xFF;
        if (sCurCmdRdPos == endPos) {
            gAudioContext.threadCmdQueueFinished = FALSE;
            break;
        }
        cmd = &gAudioContext.threadCmdBuf[sCurCmdRdPos++ & 0xFF];
        if (cmd->op == 0xF8) {
            gAudioContext.threadCmdQueueFinished = TRUE;
            break;
        }
        AudioThread_ProcessCmd(cmd);
        cmd->op = 0;
    }
}

// MM AudioThread_GetExternalLoadQueueMsg
u32 AudioThread_GetExternalLoadQueueMsg(s32 *retMsg) {
    OSMesg msg;

    if (osRecvMesg(&gAudioContext.externalLoadQueue, &msg, OS_MESG_NOBLOCK) == -1) {
        *retMsg = 0;
        return 0U;
    }
    *retMsg = (u32)(uintptr_t)msg & 0xFFFFFF;
    return (u32)(uintptr_t)msg >> 0x18;
}

// MM AudioThread_GetFontsForSequence. The decomp calls AudioLoad_GetFontsForSequence without arguments: the caller's a0/a1 pass
// through, and v0 (its result) is returned.
u8 *AudioThread_GetFontsForSequence(s32 seqId, u32 *outNumFonts) {
    return AudioLoad_GetFontsForSequence(seqId, outNumFonts);
}

// MM AudioThread_GetSampleBankIdsOfFont
void AudioThread_GetSampleBankIdsOfFont(s32 fontId, s32 *sampleBankId1, s32 *sampleBankId2) {
    *sampleBankId1 = gAudioContext.soundFontList[fontId].sampleBankId1;
    *sampleBankId2 = gAudioContext.soundFontList[fontId].sampleBankId2;
}

// MM func_80193C5C: 1 once the audio heap reset for the current spec finished, -1 for another spec, 0 while pending
s32 func_80018ACC(void) {
    OSMesg msg;

    if (osRecvMesg(gAudioContext.audioResetQueueP, &msg, OS_MESG_NOBLOCK) == -1) {
        return 0;
    }
    if ((s32)(intptr_t)msg != gAudioContext.specId) {
        return -1;
    }
    return 1;
}

// MM AudioThread_WaitForAudioResetQueueP
void AudioThread_WaitForAudioResetQueueP(void) {
    OSMesg msg;

    while (osRecvMesg(gAudioContext.audioResetQueueP, &msg, OS_MESG_NOBLOCK) != -1) {}
}

// MM AudioThread_ResetAudioHeap. The decomp has no final return: v0 is AudioThread_ScheduleProcessCmds's result.
s32 AudioThread_ResetAudioHeap(s32 specId) {
    s32 resetStatus;
    OSMesg msg;

    AudioThread_WaitForAudioResetQueueP();
    resetStatus = gAudioContext.resetStatus;
    if (resetStatus != 0) {
        AudioThread_ResetCmdQueue();
        if (specId == gAudioContext.specId) {
            return -2;
        }
        if (resetStatus >= 3) {
            gAudioContext.specId = specId;
            return -3;
        }
        osRecvMesg(gAudioContext.audioResetQueueP, &msg, OS_MESG_BLOCK);
    }
    AudioThread_WaitForAudioResetQueueP();
    AudioThread_QueueCmdS32(0xF9000000, specId);
    return AudioThread_ScheduleProcessCmds();
}

// MM AudioThread_PreNMIInternal.
// PORT: v0 is the caller's (flag clear) or AudioThread_ResetAudioHeap's; its only reader, Audio_PreNMI, forwards it to a caller
// that discards it.
void AudioThread_PreNMIInternal(void) {
    gAudioContext.resetTimer = 1;
    if (D_8008FA78 != 0) {
        AudioThread_ResetAudioHeap(0);
        gAudioContext.resetStatus = 0;
    }
}

// MM AudioThread_GetChannelIO
s8 AudioThread_GetChannelIO(s32 seqPlayerIndex, s32 channelIndex, s32 ioPort) {
    SequencePlayer *seqPlayer = AUDIO_SEQ_PLAYER(seqPlayerIndex);
    SequenceChannel *channel;

    if (seqPlayer->enabled) {
        channel = seqPlayer->channels[channelIndex];
        return channel->seqScriptIO[ioPort];
    }
    return -1;
}

// MM AudioThread_GetSeqPlayerIO
s8 AudioThread_GetSeqPlayerIO(s32 seqPlayerIndex, s32 ioPort) {
    return AUDIO_SEQ_PLAYER(seqPlayerIndex)->seqScriptIO[ioPort];
}

// MM AudioThread_InitExternalPool
void AudioThread_InitExternalPool(void *addr, s32 size) {
    AudioHeap_InitPool(&gAudioContext.externalPool, addr, size);
}

// MM AudioThread_ResetExternalPool
void AudioThread_ResetExternalPool(void) {
    gAudioContext.externalPool.startAddr = NULL;
}

// Same code as Majora's Mask AudioThread_ProcessSeqPlayerCmd.
void AudioThread_ProcessSeqPlayerCmd(SequencePlayer *seqPlayer, AudioCmd *cmd) {
    f32 fadeVolume;
    s32 fadeTimer;

    switch (cmd->op) {
        case 0x41:
            if (cmd->asFloat != seqPlayer->fadeVolumeScale) {
                seqPlayer->fadeVolumeScale = cmd->asFloat;
                seqPlayer->recalculateVolume = TRUE;
            }
            break;

        case 0x47:
            seqPlayer->tempo = cmd->asInt * 48;
            break;

        case 0x49:
            seqPlayer->tempoChange = cmd->asInt * 48;
            break;

        case 0x4E:
            seqPlayer->tempoChange = cmd->asInt;
            break;

        case 0x48:
            seqPlayer->transposition = cmd->asSbyte;
            break;

        case 0x46:
            seqPlayer->seqScriptIO[cmd->arg2] = cmd->asSbyte;
            break;

        case 0x4A:
            fadeVolume = (s32)cmd->arg1 / 127.0f;
            goto apply_fade;

        case 0x4B:
            fadeVolume = seqPlayer->fadeVolume * ((s32)cmd->arg1 / 100.0f);
        apply_fade:
            if (seqPlayer->state != 2) {
                seqPlayer->volume = seqPlayer->fadeVolume;
                if (cmd->asInt == 0) {
                    seqPlayer->fadeVolume = fadeVolume;
                } else {
                    fadeTimer = cmd->asInt;

                    seqPlayer->state = 0;
                    seqPlayer->fadeTimer = fadeTimer;
                    seqPlayer->fadeVelocity = (fadeVolume - seqPlayer->fadeVolume) / fadeTimer;
                }
            }
            break;

        case 0x4C:
            if (seqPlayer->state != 2) {
                if (cmd->asInt == 0) {
                    seqPlayer->fadeVolume = seqPlayer->volume;
                } else {
                    fadeTimer = cmd->asInt;

                    seqPlayer->state = 0;
                    seqPlayer->fadeTimer = fadeTimer;
                    seqPlayer->fadeVelocity = (seqPlayer->volume - seqPlayer->fadeVolume) / fadeTimer;
                }
            }
            break;

        case 0x4D:
            seqPlayer->bend = cmd->asFloat;
            if (seqPlayer->bend == 1.0f) {
                seqPlayer->applyBend = FALSE;
            } else {
                seqPlayer->applyBend = TRUE;
            }
            break;

        default:
            break;
    }
}

// Close to Majora's Mask AudioThread_ProcessChannelCmd; Stadium 2 has one extra opcode, 0x15, which sets the
// channel's transposition from the command's unsigned byte.
void AudioThread_ProcessChannelCmd(SequenceChannel *channel, AudioCmd *cmd) {
    u8 filterCutoff;

    switch (cmd->op) {
        case 0x1:
            if (channel->volumeScale != cmd->asFloat) {
                channel->volumeScale = cmd->asFloat;
                channel->changes.s.volume = TRUE;
            }
            break;

        case 0x2:
            if (channel->volume != cmd->asFloat) {
                channel->volume = cmd->asFloat;
                channel->changes.s.volume = TRUE;
            }
            break;

        case 0x3:
            if (channel->newPan != cmd->asSbyte) {
                channel->newPan = cmd->asSbyte;
                channel->changes.s.pan = TRUE;
            }
            break;

        case 0x7:
            // Compares newPan but sets panChannelWeight, as in the original
            if (channel->newPan != cmd->asSbyte) {
                channel->panChannelWeight = cmd->asSbyte;
                channel->changes.s.pan = TRUE;
            }
            break;

        case 0x4:
            if (channel->freqScale != cmd->asFloat) {
                channel->freqScale = cmd->asFloat;
                channel->changes.s.freqScale = TRUE;
            }
            break;

        case 0x5:
            if (channel->targetReverbVol != cmd->asSbyte) {
                channel->targetReverbVol = cmd->asSbyte;
            }
            break;

        case 0x11:
            if (channel->reverbIndex != cmd->asSbyte) {
                channel->reverbIndex = cmd->asSbyte;
            }
            break;

        case 0x12:
            channel->surroundEffectIndex = cmd->asSbyte;
            break;

        case 0x6:
            if (cmd->arg2 < 8) {
                channel->seqScriptIO[cmd->arg2] = cmd->asSbyte;
            }
            break;

        case 0x8:
            channel->muted = cmd->asSbyte;
            break;

        case 0x9:
            channel->muteFlags = cmd->asSbyte;
            break;

        case 0xA:
            channel->vibrato.vibratoDepthTarget = cmd->asUbyte * 8;
            channel->vibrato.vibratoDepthChangeDelay = 1;
            break;

        case 0xB:
            channel->vibrato.vibratoRateTarget = cmd->asUbyte * 32;
            channel->vibrato.vibratoRateChangeDelay = 1;
            break;

        case 0xC:
            channel->combFilterSize = cmd->asUbyte;
            break;

        case 0xD:
            channel->combFilterGain = cmd->asUShort;
            break;

        case 0xE:
            channel->stereoData.asByte = cmd->asUbyte;
            break;

        case 0xF:
            channel->startSamplePos = cmd->asInt;
            break;

        case 0x10:
            channel->sfxState = cmd->asPtr;
            break;

        case 0x13:
            filterCutoff = cmd->arg2;
            if (cmd->asPtr != NULL) {
                channel->filter = cmd->asPtr;
            }
            if (channel->filter != NULL) {
                AudioHeap_LoadFilter(channel->filter, filterCutoff >> 4, filterCutoff & 0xF);
            }
            break;

        case 0x14:
            channel->gain = cmd->asUbyte;
            break;

        case 0x15:
            channel->transposition = cmd->asUbyte;
            break;

        default:
            break;
    }
}

// MM AudioThread_Noop1Cmd (Stadium 2 uses op 0xFA to feed the sound effect channel's inputs)
void AudioThread_Noop1Cmd(s32 arg0, s32 arg1, s32 arg2) {
    AudioThread_QueueCmdS32(((arg0 & 0xFF) << 0x10) | 0xFA000000 | ((arg1 & 0xFF) << 8) | (arg2 & 0xFF), 1);
}

// MM AudioThread_Noop1CmdZeroed
void AudioThread_Noop1CmdZeroed(void) {
    AudioThread_QueueCmdS32(0xFA000000, 0);
}

// MM AudioThread_Noop2Cmd (Stadium 2: op 0xFD, the sound effect channel's pitch)
void AudioThread_Noop2Cmd(s32 arg0, s32 arg1) {
    AudioThread_QueueCmdS32((arg1 & 0xFF) | 0xFD000000, arg0);
}

// MM AudioThread_WaitForAudioTask
void AudioThread_WaitForAudioTask(void) {
    osRecvMesg(gAudioContext.taskStartQueueP, NULL, OS_MESG_NOBLOCK);
    osRecvMesg(gAudioContext.taskStartQueueP, NULL, OS_MESG_BLOCK);
}

// MM AudioThread_GetSamplePosFromStart
s32 AudioThread_GetSamplePosFromStart(s32 seqPlayerIndex, s32 channelIndex, s32 layerIndex) {
    s32 loopEnd;
    s32 samplePosInt;

    if (!AudioThread_GetSamplePos(seqPlayerIndex, channelIndex, layerIndex, &loopEnd, &samplePosInt)) {
        return 0;
    }
    return samplePosInt;
}

// MM AudioThread_GetSamplePosUntilEnd
s32 Port_AnnouncerVoice_SamplesLeft(void); // PORT: src/port/announcer_voice.h
s32 AudioThread_GetSamplePosUntilEnd(s32 seqPlayerIndex, s32 channelIndex, s32 layerIndex) {
    s32 loopEnd;
    s32 samplePosInt;

    // PORT: the announcer's channel, while a speech engine says the line
    if (seqPlayerIndex == 4 && channelIndex == 1 && Port_AnnouncerVoice_SamplesLeft() > 0) {
        return Port_AnnouncerVoice_SamplesLeft();
    }
    if (!AudioThread_GetSamplePos(seqPlayerIndex, channelIndex, layerIndex, &loopEnd, &samplePosInt)) {
        return 0;
    }
    return loopEnd - samplePosInt;
}

// PORT: how far the announcer's sequence player is faded down (a battle's exit), for a line a speech engine says
f32 Port_AnnouncerFade(void) {
    SequencePlayer *seqPlayer = AUDIO_SEQ_PLAYER(4);

    return seqPlayer != NULL && seqPlayer->enabled ? seqPlayer->fadeVolume : 0.0f;
}

// Same code as Majora's Mask AudioThread_GetSamplePos; Stadium 2 reaches the player through seqPlayerPtrs.
s32 AudioThread_GetSamplePos(s32 seqPlayerIndex, s32 channelIndex, s32 layerIndex, s32 *loopEnd, s32 *samplePosInt) {
    SequencePlayer *seqPlayer = AUDIO_SEQ_PLAYER(seqPlayerIndex);
    SequenceLayer *layer;
    Note *note;
    TunedSample *tunedSample;

    // PORT: with the sound engine off (PORT_AUDIO=0, Audio_ThreadMain) no layer plays a note
    if (!Port_AudioEnabled() || seqPlayer == NULL) {
        return FALSE;
    }
    if (seqPlayer->enabled && seqPlayer->channels[channelIndex]->enabled) {
        layer = seqPlayer->channels[channelIndex]->layers[layerIndex];
        if (layer == NULL) {
            return FALSE;
        }

        if (layer->enabled) {
            if (layer->note == NULL) {
                return FALSE;
            }

            if (!layer->bit3) {
                return FALSE;
            }

            note = layer->note;
            if (layer == note->playbackState.parentLayer) {
                if (note->sampleState.bitField1.isSyntheticWave == TRUE) {
                    return FALSE;
                }

                tunedSample = note->sampleState.tunedSample;
                if (tunedSample == NULL) {
                    return FALSE;
                }
                *loopEnd = tunedSample->sample->loop->header.loopEnd;
                *samplePosInt = note->synthesisState.samplePosInt;
                return TRUE;
            }
            return FALSE;
        }
    }
    return FALSE;
}

// PORT: was void; Audio_GetPlayingNoteCount (the title screen's timeout) reads v0, AudioThread_CountAndReleaseNotes's count of playing notes.
s32 AudioThread_GetEnabledNotesCount(void) {
    if (!Port_AudioEnabled()) {
        // PORT: with the sound engine off (PORT_AUDIO=0) no note ever plays and the title would time out at once (ares
        // leaves it when its music ends, ~frame 3830). Report the music as still playing.
        return 1;
    }
    return AudioThread_CountAndReleaseNotes(0);
}

// MM AudioThread_GetEnabledSampledNotesCount. The decomp has no return statement: v0 is AudioThread_CountAndReleaseNotes's count.
s32 AudioThread_GetEnabledSampledNotesCount(void) {
    return AudioThread_CountAndReleaseNotes(2);
}

// Same code as Majora's Mask AudioThread_CountAndReleaseNotes: counts the notes still playing and, for odd flags,
// releases them.
s32 AudioThread_CountAndReleaseNotes(s32 flags) {
    s32 count;
    NotePlaybackState *playbackState;
    NoteSampleState *sampleState;
    s32 i;
    Note *note;
    TunedSample *tunedSample;

    count = 0;
    for (i = 0; i < gAudioContext.numNotes; i++) {
        note = &gAudioContext.notes[i];
        playbackState = &note->playbackState;
        if (note->sampleState.bitField0.enabled) {
            sampleState = &note->sampleState;
            if (playbackState->adsr.action.s.status != 0) {
                if (flags >= 2) {
                    tunedSample = sampleState->tunedSample;
                    if (tunedSample == NULL || sampleState->bitField1.isSyntheticWave) {
                        continue;
                    }
                    if (tunedSample->sample->medium == 0) {
                        continue;
                    }
                }

                count++;
                if ((flags & 1) == 1) {
                    playbackState->adsr.fadeOutVel = gAudioContext.audioBufferParameters.updatesPerFrameInv;
                    playbackState->adsr.action.s.release = TRUE;
                }
            }
        }
    }
    return count;
}

// Same code as Ocarina of Time Audio_NextRandom.
u32 AudioThread_NextRandom(void) {
    static u32 sAudioRandom = 0x12345678;
    static u32 sAudioRandomPrev = 0x11111111;
    u32 count = osGetCount();

    sAudioRandom = (gAudioContext.totalTaskCount + sAudioRandom + count) * (gAudioContext.audioRandom + 0x1234567);
    sAudioRandom = (sAudioRandom & 1) + (sAudioRandom * 2) + sAudioRandomPrev;
    sAudioRandomPrev = count;
    return sAudioRandom;
}

// MM AudioThread_InitMesgQueues
void AudioThread_InitMesgQueues(void) {
    AudioThread_InitMesgQueuesInternal();
}
