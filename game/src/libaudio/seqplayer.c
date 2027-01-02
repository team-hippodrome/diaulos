// The sequence player of Stadium 2's N64 sound driver (MM src/audio/lib/seqplayer.c).
// PORT: typed with the host structures of game/include/audio_lib.h; the decomp reached the players, channels and
// layers by N64 offset. Sequence data stays as the ROM stores it (big-endian): its 16-bit words are read byte by byte.
#include "global.h"
#include "audio_lib.h"
#include "audio_functions.h"
#include "mod_music.h" // PORT: Port_ModMusic_Stopped

// Same code as Majora's Mask AudioScript_GetScriptControlFlowArgument.
s32 AudioScript_GetScriptControlFlowArgument(u8 **arg0, u8 arg1) {
    u8 value;
    u8 bits;
    s32 result;

    // PORT: the argument table for commands 0xA0-0xFF is at 0x8008FC30 (D_8008FC20 + 0x10). The original reads it
    // as D_8008FB90[cmd], an address inside another lifted object; on the host that read lands outside the table.
    value = D_8008FC20[0x10 + arg1 - 0xA0];
    result = 0;
    bits = value & 3;
    if (bits == 1) {
        if (!(value & 0x80)) {
            result = AudioScript_ScriptReadU8(arg0) & 0xFFFF;
        } else {
            result = AudioScript_ScriptReadS16(arg0) & 0xFFFF;
        }
    }
    return result;
}

// Same code as Majora's Mask AudioScript_HandleScriptFlowControl (src/audio/lib/seqplayer.c),
// except that the delay opcodes are swapped: here 0xFD reads a delay and 0xFE delays one frame
// (jtbl_800A1FD0 entries 11 and 12).
s32 AudioScript_HandleScriptFlowControl(SequencePlayer *player, SeqScriptState *state, s32 cmd, s32 cmd_arg) {
    u32 depth;

    switch (cmd) {
        case 0xFF: // End script, or return from a call.
            if (state->depth == 0) {
                return -1;
            }
            state->pc = state->stack[--state->depth];
            break;

        case 0xFD: // Delay by a compressed u16 frame count.
            return AudioScript_ScriptReadCompressedU16(&state->pc);

        case 0xFE: // Delay one frame.
            return 1;

        case 0xFC: // Call.
            state->stack[depth = state->depth++] = state->pc;
            state->pc = player->seqData + (u16)cmd_arg;
            break;

        case 0xF8: // Loop start.
            state->remLoopIters[depth = state->depth] = cmd_arg;
            state->stack[state->depth++] = state->pc;
            break;

        case 0xF7: // Loop end.
            state->remLoopIters[state->depth - 1]--;
            if (state->remLoopIters[state->depth - 1] != 0) {
                state->pc = state->stack[state->depth - 1];
            } else {
                state->depth--;
            }
            break;

        case 0xF6: // Break out of a loop.
            state->depth--;
            break;

        case 0xF5: // Branch if value >= 0.
        case 0xF9: // Branch if value < 0.
        case 0xFA: // Branch if value == 0.
        case 0xFB: // Jump.
            if ((cmd == 0xFA) && (state->value != 0)) {
                break;
            }
            if ((cmd == 0xF9) && (state->value >= 0)) {
                break;
            }
            if ((cmd == 0xF5) && (state->value < 0)) {
                break;
            }
            state->pc = player->seqData + (u16)cmd_arg;
            break;

        case 0xF2: // Relative branch if value < 0.
        case 0xF3: // Relative branch if value == 0.
        case 0xF4: // Relative jump.
            if ((cmd == 0xF3) && (state->value != 0)) {
                break;
            }
            if ((cmd == 0xF2) && (state->value >= 0)) {
                break;
            }
            state->pc += (s8)(cmd_arg & 0xFF);
            break;
    }

    return 0;
}

// Same code as Majora's Mask AudioScript_InitSequenceChannel.
void AudioScript_InitSequenceChannel(SequenceChannel *channel) {
    s32 i;

    if (channel == &gAudioContext.sequenceChannelNone) {
        return;
    }

    channel->enabled = FALSE;
    channel->finished = FALSE;
    channel->stopScript = FALSE;
    channel->muted = FALSE;
    channel->hasInstrument = FALSE;
    channel->stereoHeadsetEffects = FALSE;
    channel->transposition = 0;
    channel->largeNotes = FALSE;
    channel->bookOffset = 0;
    channel->stereoData.asByte = 0;
    channel->changes.asByte = 0xFF;
    channel->scriptState.depth = 0;
    channel->newPan = 64;
    channel->panChannelWeight = 128;
    channel->surroundEffectIndex = 0xFF;
    channel->velocityRandomVariance = 0;
    channel->gateTimeRandomVariance = 0;
    channel->noteUnused = NULL;
    channel->reverbIndex = 0;
    channel->targetReverbVol = 0;
    channel->gain = 0;
    channel->notePriority = 3;
    channel->someOtherPriority = 1;
    channel->delay = 0;
    channel->adsr.envelope = (EnvelopePoint *)D_8008F1B4;
    channel->adsr.decayIndex = 240;
    channel->adsr.sustain = 0;
    channel->vibrato.vibratoRateTarget = 0x800;
    channel->vibrato.vibratoRateStart = 0x800;
    channel->vibrato.vibratoDepthTarget = 0;
    channel->vibrato.vibratoDepthStart = 0;
    channel->vibrato.vibratoRateChangeDelay = 0;
    channel->vibrato.vibratoDepthChangeDelay = 0;
    channel->vibrato.vibratoDelay = 0;
    channel->filter = NULL;
    channel->combFilterGain = 0;
    channel->combFilterSize = 0;
    channel->volume = 1.0f;
    channel->volumeScale = 1.0f;
    channel->freqScale = 1.0f;

    for (i = 0; i < 8; i++) {
        channel->seqScriptIO[i] = -1;
    }

    channel->unused = FALSE;
    AudioList_InitNoteLists(&channel->notePool);
    channel->startSamplePos = 0;
    channel->unk_E8 = 0;
    channel->sfxState = NULL;
}

// Same code as Majora's Mask AudioScript_SeqChannelSetLayer.
s32 AudioScript_SeqChannelSetLayer(SequenceChannel *channel, s32 index) {
    SequenceLayer *layer;

    if (channel->layers[index] == NULL) {
        layer = (SequenceLayer *)AudioList_PopBack(&gAudioContext.layerFreeList);
        channel->layers[index] = layer;
        if (layer == NULL) {
            channel->layers[index] = NULL;
            return -1;
        }
    } else {
        AudioPlayback_SeqLayerNoteDecay(channel->layers[index]);
    }

    layer = channel->layers[index];
    layer->channel = channel;
    layer->adsr = channel->adsr;
    layer->adsr.decayIndex = 0;
    layer->targetReverbVol = channel->targetReverbVol;
    layer->enabled = TRUE;
    layer->finished = FALSE;
    layer->muted = FALSE;
    layer->continuousNotes = FALSE;
    layer->bit3 = FALSE;
    layer->ignoreDrumPan = FALSE;
    layer->bit1 = FALSE;
    layer->notePropertiesNeedInit = FALSE;
    layer->stereoData.asByte = 0;
    layer->portamento.mode = 0;
    layer->scriptState.depth = 0;
    layer->gateTime = 0x80;
    layer->surroundEffectIndex = 0x80;
    layer->pan = 0x40;
    layer->transposition = 0;
    layer->delay = 0;
    layer->gateDelay = 0;
    layer->delay2 = 0;
    layer->note = NULL;
    layer->instrument = NULL;
    layer->instOrWave = 0xFF;
    layer->unk_0A.asByte = 0xFFFF;
    layer->vibrato.vibratoRateTarget = 0x800;
    layer->vibrato.vibratoRateStart = 0x800;
    layer->vibrato.vibratoDepthTarget = 0;
    layer->vibrato.vibratoDepthStart = 0;
    layer->vibrato.vibratoRateChangeDelay = 0;
    layer->vibrato.vibratoDepthChangeDelay = 0;
    layer->vibrato.vibratoDelay = 0;
    layer->freqScale = 1.0f;
    layer->bend = 1.0f;
    layer->velocitySquare2 = 0.0f;
    return 0;
}

// Same code as Majora's Mask AudioScript_SeqLayerDisable.
void AudioScript_SeqLayerDisable(SequenceLayer *layer) {
    if (layer != NULL) {
        if ((layer->channel != &gAudioContext.sequenceChannelNone) && layer->channel->seqPlayer->finished) {
            AudioPlayback_SeqLayerNoteRelease(layer);
        } else {
            AudioPlayback_SeqLayerNoteDecay(layer);
        }
        layer->enabled = FALSE;
        layer->finished = TRUE;
    }
}

// Same code as Majora's Mask AudioScript_SeqLayerFree.
void AudioScript_SeqLayerFree(SequenceChannel *channel, s32 layerIndex) {
    SequenceLayer *layer = channel->layers[layerIndex];

    if (layer != NULL) {
        AudioList_PushBack(&gAudioContext.layerFreeList, &layer->listItem);
        AudioScript_SeqLayerDisable(layer);
        channel->layers[layerIndex] = NULL;
    }
}

// Same code as Majora's Mask AudioScript_SequenceChannelDisable.
void AudioScript_SequenceChannelDisable(SequenceChannel *channel) {
    s32 i;

    channel->finished = TRUE;
    for (i = 0; i < 6; i++) {
        AudioScript_SeqLayerFree(channel, i);
    }
    AudioList_ClearNotePool(&channel->notePool);
    channel->enabled = FALSE;
}

// Same code as Majora's Mask AudioScript_SequencePlayerSetupChannels (no check for the empty channel).
void AudioScript_SequencePlayerSetupChannels(SequencePlayer *seqPlayer, u16 channelBits) {
    SequenceChannel *channel;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (channelBits & 1) {
            channel = seqPlayer->channels[i];
            channel->fontId = seqPlayer->defaultFont;
            channel->muteFlags = seqPlayer->muteFlags;
            channel->noteAllocPolicy = seqPlayer->noteAllocPolicy;
        }
        channelBits >>= 1;
    }
}

// Same code as Majora's Mask AudioScript_SequencePlayerDisableChannels (the channel mask is ignored).
void AudioScript_SequencePlayerDisableChannels(SequencePlayer *seqPlayer, s32 channelBitsUnused) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (seqPlayer->channels[i] != &gAudioContext.sequenceChannelNone) {
            AudioScript_SequenceChannelDisable(seqPlayer->channels[i]);
        }
    }
}

// Same code as Majora's Mask AudioScript_SequenceChannelEnable (no check for the empty channel).
void AudioScript_SequenceChannelEnable(SequencePlayer *seqPlayer, u8 channelIndex, u8 *script) {
    SequenceChannel *channel = seqPlayer->channels[channelIndex];
    s32 i;

    channel->scriptState.depth = 0;
    channel->scriptState.pc = script;
    channel->enabled = TRUE;
    channel->finished = FALSE;
    channel->delay = 0;
    for (i = 0; i < 6; i++) {
        if (channel->layers[i] != NULL) {
            AudioScript_SeqLayerFree(channel, i);
        }
    }
}

// Same code as Majora's Mask AudioScript_SequencePlayerDisableAsFinished.
void AudioScript_SequencePlayerDisableAsFinished(SequencePlayer *seqPlayer) {
    seqPlayer->finished = TRUE;
    AudioScript_SequencePlayerDisable(seqPlayer);
}

// Same code as Majora's Mask AudioScript_SequencePlayerDisable, without its external-pool reset.
void AudioScript_SequencePlayerDisable(SequencePlayer *seqPlayer) {
    s32 finished = seqPlayer->finished;

    AudioScript_SequencePlayerDisableChannels(seqPlayer, 0xFFFF);
    AudioList_ClearNotePool(&seqPlayer->notePool);
    if (!seqPlayer->enabled) {
        return;
    }

    seqPlayer->enabled = FALSE;
    seqPlayer->finished = TRUE;
    if (seqPlayer == &gAudioContext.seqPlayers[0]) {
        Port_ModMusic_Stopped(); // PORT: mod_music.h
    }

    if (AudioLoad_IsSeqLoadComplete(seqPlayer->seqId)) {
        AudioLoad_SetSeqLoadStatus(seqPlayer->seqId, 3);
    }

    if (AudioLoad_IsFontLoadComplete(seqPlayer->defaultFont)) {
        AudioLoad_SetFontLoadStatus(seqPlayer->defaultFont, 4);
        if (finished) {
            AudioHeap_ReleaseNotesForFont(seqPlayer->defaultFont);
        }
    }

    if (seqPlayer->defaultFont == gAudioContext.fontCache.temporary.entries[0].id) {
        gAudioContext.fontCache.temporary.nextSide = 1;
    } else if (seqPlayer->defaultFont == gAudioContext.fontCache.temporary.entries[1].id) {
        gAudioContext.fontCache.temporary.nextSide = 0;
    }
}

// Same code as Majora's Mask AudioList_PushBack.
void AudioList_PushBack(AudioListItem *list, AudioListItem *item) {
    if (item->prev == NULL) {
        list->prev->next = item;
        item->prev = list->prev;
        item->next = list;
        list->prev = item;
        list->u.count++;
        item->pool = list->pool;
    }
}

// Same code as Majora's Mask AudioList_PopBack: the item's value (a Note or SequenceLayer), or NULL.
void *AudioList_PopBack(AudioListItem *list) {
    AudioListItem *item = list->prev;

    if (item == list) {
        return NULL;
    }
    item->prev->next = list;
    list->prev = item->prev;
    item->prev = NULL;
    list->u.count--;
    return item->u.value;
}

// Same code as Majora's Mask AudioScript_InitLayerFreelist.
void AudioScript_InitLayerFreelist(void) {
    s32 i;

    gAudioContext.layerFreeList.prev = &gAudioContext.layerFreeList;
    gAudioContext.layerFreeList.next = &gAudioContext.layerFreeList;
    gAudioContext.layerFreeList.u.count = 0;
    gAudioContext.layerFreeList.pool = NULL;

    for (i = 0; i < 64; i++) {
        gAudioContext.sequenceLayers[i].listItem.u.value = &gAudioContext.sequenceLayers[i];
        gAudioContext.sequenceLayers[i].listItem.prev = NULL;
        AudioList_PushBack(&gAudioContext.layerFreeList, &gAudioContext.sequenceLayers[i].listItem);
    }
}

u8 AudioScript_ScriptReadU8(u8 **arg0) {
    u8 result = **arg0;
    (*arg0)++;
    return result;
}

s16 AudioScript_ScriptReadS16(u8 **arg0) {
    s16 value;

    value = (*(*arg0)) << 8;
    (*arg0)++;
    value = (*(*arg0)) | value;
    (*arg0)++;
    return value;
}

u16 AudioScript_ScriptReadCompressedU16(u8 **arg0) {
    u16 value = *(*arg0)++;

    if (value & 0x80) {
        value <<= 8;
        value &= 0x7F00;
        value = *(*arg0)++ | value;
    }
    return value;
}

// Same code as Majora's Mask AudioScript_SeqLayerProcessScript.
void AudioScript_SeqLayerProcessScript(SequenceLayer *layer) {
    s32 cmd;

    if (!layer->enabled) {
        return;
    }

    if (layer->delay > 1) {
        layer->delay--;
        if (!layer->muted && (layer->delay <= layer->gateDelay)) {
            AudioPlayback_SeqLayerNoteDecay(layer);
            layer->muted = TRUE;
        }
        return;
    }

    AudioScript_SeqLayerProcessScriptStep1(layer);

    do {
        cmd = AudioScript_SeqLayerProcessScriptStep2(layer);
        if (cmd == -1) {
            return;
        }
        cmd = AudioScript_SeqLayerProcessScriptStep3(layer, cmd);
    } while ((cmd == -1) && (layer->delay == 0));

    if (cmd != -1) {
        cmd = AudioScript_SeqLayerProcessScriptStep4(layer, cmd);
    }
    if (cmd != -1) {
        AudioScript_SeqLayerProcessScriptStep5(layer, cmd);
    }

    if (layer->muted == TRUE) {
        if ((layer->note != NULL) || layer->continuousNotes) {
            AudioPlayback_SeqLayerNoteDecay(layer);
        }
    }
}

// Same code as Majora's Mask AudioScript_SeqLayerProcessScriptStep1.
void AudioScript_SeqLayerProcessScriptStep1(SequenceLayer *layer) {
    s32 mode;

    if (!layer->continuousNotes) {
        AudioPlayback_SeqLayerNoteDecay(layer);
    } else if ((layer->note != NULL) && (layer->note->playbackState.wantedParentLayer == layer)) {
        AudioPlayback_SeqLayerNoteDecay(layer);
    }

    mode = layer->portamento.mode & ~0x80;
    if ((mode == 1) || (mode == 2)) {
        layer->portamento.mode = 0;
    }
    layer->notePropertiesNeedInit = TRUE;
}

// Same code as Ocarina of Time AudioSeq_SeqLayerProcessScriptStep5 (src/code/audio_seqplayer.c),
// without the synthetic-wave reinit.
s32 AudioScript_SeqLayerProcessScriptStep5(SequenceLayer *layer, s32 sameSound) {
    Note *note;

    if ((layer->continuousNotes == 1) && (layer->bit1 == 1)) {
        return 0;
    }

    if ((layer->continuousNotes == 1) && (layer->note != NULL) && layer->bit3 && (sameSound == 1U) &&
        (layer->note->playbackState.parentLayer == layer)) {
        // OoT reinitializes a synthetic wave here; GS has no such call.
    } else {
        if (sameSound == 0) {
            AudioPlayback_SeqLayerNoteDecay(layer);
        }
        layer->note = AudioPlayback_AllocNote(layer);
        if ((layer->note != NULL) && (layer->note->playbackState.parentLayer == layer)) {
            AudioEffects_InitVibrato(layer->note);
        }
    }

    if ((layer->note != NULL) && (layer->note->playbackState.parentLayer == layer)) {
        note = layer->note;
        AudioEffects_InitPortamento(note);
    }
    return 0;
}

// Same code as Majora's Mask AudioScript_SeqLayerProcessScriptStep2 (src/audio/lib/seqplayer.c).
s32 AudioScript_SeqLayerProcessScriptStep2(SequenceLayer *layer) {
    SequenceChannel *channel = layer->channel;
    SeqScriptState *state = &layer->scriptState;
    SequencePlayer *player = channel->seqPlayer;
    u8 cmd;
    u8 cmd_arg8;
    u16 cmd_arg16;
    u16 velocity;

    while (TRUE) {
        cmd = AudioScript_ScriptReadU8(&state->pc);

        // Note commands, handled by AudioScript_SeqLayerProcessScriptStep3 and later steps.
        if (cmd <= 0xC0) {
            return cmd;
        }

        // Control-flow commands.
        if (cmd >= 0xF2) {
            // AudioScript_GetScriptControlFlowArgument already masks its result to 16 bits.
            if (AudioScript_HandleScriptFlowControl(player, state, cmd, AudioScript_GetScriptControlFlowArgument(&state->pc, cmd)) == 0) {
                continue;
            }
            AudioScript_SeqLayerDisable(layer);
            return -1;
        }

        switch (cmd) {
            case 0xC1: // Set short-note velocity.
            case 0xCA: // Set pan.
                cmd_arg8 = *(state->pc++);
                if (cmd == 0xC1) {
                    layer->velocitySquare = (cmd_arg8 * cmd_arg8) / (127.0f * 127.0f);
                } else {
                    layer->pan = cmd_arg8;
                }
                break;

            case 0xC9: // Set short-note gate time.
            case 0xC2: // Set transposition in semitones.
                cmd_arg8 = *(state->pc++);
                if (cmd == 0xC9) {
                    layer->gateTime = cmd_arg8;
                } else {
                    layer->transposition = cmd_arg8;
                }
                break;

            case 0xC4: // Continuous notes on.
            case 0xC5: // Continuous notes off.
                if (cmd == 0xC4) {
                    layer->continuousNotes = TRUE;
                } else {
                    layer->continuousNotes = FALSE;
                }
                layer->bit1 = FALSE;
                AudioPlayback_SeqLayerNoteDecay(layer);
                break;

            case 0xC3: // Set short-note default delay.
                cmd_arg16 = AudioScript_ScriptReadCompressedU16(&state->pc);
                layer->shortNoteDefaultDelay = cmd_arg16;
                break;

            case 0xC6: // Set instrument.
                cmd = AudioScript_ScriptReadU8(&state->pc);
                if (cmd >= 0x7E) {
                    if (cmd == 0x7E) {
                        layer->instOrWave = 1;
                    } else if (cmd == 0x7F) {
                        layer->instOrWave = 0;
                    } else {
                        layer->instOrWave = cmd;
                        layer->instrument = NULL;
                    }

                    if (cmd == 0xFF) {
                        layer->adsr.decayIndex = 0;
                    }
                } else {
                    if ((layer->instOrWave =
                             AudioScript_GetInstrument(channel, cmd, &layer->instrument, &layer->adsr)) == 0) {
                        layer->instOrWave = 0xFF;
                    }
                }
                break;

            case 0xC7: // Enable portamento.
                layer->portamento.mode = AudioScript_ScriptReadU8(&state->pc);

                cmd = AudioScript_ScriptReadU8(&state->pc);
                cmd += channel->transposition;
                cmd += layer->transposition;
                cmd += player->transposition;

                if (cmd >= 0x80) {
                    cmd = 0;
                }

                layer->portamentoTargetNote = cmd;

                // Bit 7 of the portamento mode selects a u8 time instead of a compressed u16.
                if (layer->portamento.mode & 0x80) {
                    layer->portamentoTime = *(state->pc++);
                    break;
                }

                cmd_arg16 = AudioScript_ScriptReadCompressedU16(&state->pc);
                layer->portamentoTime = cmd_arg16;
                break;

            case 0xC8: // Disable portamento.
                layer->portamento.mode = 0;
                break;

            case 0xCB: // Set envelope, then fall through to set the release rate.
                cmd_arg16 = AudioScript_ScriptReadS16(&state->pc);
                layer->adsr.envelope = (EnvelopePoint *)(player->seqData + cmd_arg16);
                // fallthrough
            case 0xCF: // Set release rate.
                layer->adsr.decayIndex = AudioScript_ScriptReadU8(&state->pc);
                break;

            case 0xCC: // Ignore drum pan.
                layer->ignoreDrumPan = TRUE;
                break;

            case 0xCD: // Set stereo effects.
                layer->stereoData.asByte = AudioScript_ScriptReadU8(&state->pc);
                break;

            case 0xCE: // Bend pitch.
                cmd_arg8 = AudioScript_ScriptReadU8(&state->pc);
                layer->bend = D_8008EB94[(u8)(cmd_arg8 + 0x80)];
                break;

            case 0xF0:
                cmd_arg16 = AudioScript_ScriptReadS16(&state->pc);
                layer->unk_0A.asByte &= (cmd_arg16 ^ 0xFFFF);
                break;

            case 0xF1:
                layer->surroundEffectIndex = AudioScript_ScriptReadU8(&state->pc);
                break;

            default:
                switch (cmd & 0xF0) {
                    case 0xD0: // Set short-note velocity from the player's table.
                        velocity = player->shortNoteVelocityTable[cmd & 0xF];
                        layer->velocitySquare = (velocity * velocity) / (127.0f * 127.0f);
                        break;

                    case 0xE0: // Set short-note gate time from the player's table.
                        layer->gateTime = player->shortNoteGateTimeTable[cmd & 0xF];
                        break;
                }
                break;
        }
    }
}

// Same code as Majora's Mask AudioScript_SeqLayerProcessScriptStep4 (note setup for a sequence layer).
s32 AudioScript_SeqLayerProcessScriptStep4(SequenceLayer *layer, s32 cmd) {
    s32 sameTunedSample = 1;
    s32 instOrWave;
    s32 speed;
    f32 temp_f14;
    f32 temp_f2;
    Portamento *portamento;
    f32 freqScale;
    f32 freqScale2;
    TunedSample *tunedSample;
    Instrument *instrument;
    Drum *drum;
    SoundEffect *sfx;
    SequenceChannel *channel;
    SequencePlayer *seqPlayer;
    u8 semitone = cmd;
    u16 sfxId;
    s32 semitone2;
    s32 vel;
    f32 tuning;
    f32 time;
    s32 pad; // FAKE: frame size

    instOrWave = layer->instOrWave;
    channel = layer->channel;
    seqPlayer = channel->seqPlayer;

    if (instOrWave == 0xFF) {
        if (!channel->hasInstrument) {
            return -1;
        }
        instOrWave = channel->instOrWave;
    }

    switch (instOrWave) {
        case 0:
            semitone += layer->transposition;
            if (layer->unk_0A.s.bit_4) {
                semitone += channel->transposition;
            }
            layer->semitone = semitone;
            drum = AudioPlayback_GetDrum(channel->fontId, semitone);
            if (drum == NULL) {
                layer->muted = 1;
                layer->delay2 = layer->delay;
                return -1;
            }
            tunedSample = &drum->tunedSample;
            layer->adsr.envelope = drum->envelope;
            layer->adsr.decayIndex = drum->adsrDecayIndex;
            if (!layer->ignoreDrumPan) {
                layer->pan = drum->pan;
            }
            layer->tunedSample = tunedSample;
            layer->freqScale = tunedSample->tuning;
            break;

        case 1:
            layer->semitone = semitone;
            sfxId = (layer->transposition << 6) + semitone;
            sfx = AudioPlayback_GetSoundEffect(channel->fontId, sfxId);
            if (sfx == NULL) {
                layer->muted = 1;
                layer->delay2 = layer->delay + 1;
                return -1;
            }
            tunedSample = &sfx->tunedSample;
            layer->tunedSample = tunedSample;
            layer->freqScale = tunedSample->tuning;
            break;

        default:
            semitone += seqPlayer->transposition + layer->transposition;
            if (layer->unk_0A.s.bit_4) {
                semitone += channel->transposition;
            }
            semitone2 = semitone;
            layer->semitone = semitone;
            if (semitone >= 0x80 || channel->muted) {
                layer->muted = 1;
                if (channel->muted) {
                    channel->unk_12[0] = layer->semitone;
                }
                return -1;
            }
            if (layer->instOrWave == 0xFF) {
                instrument = channel->instrument;
            } else {
                instrument = layer->instrument;
            }

            if (layer->portamento.mode != 0) {
                portamento = &layer->portamento;
                vel = (semitone > layer->portamentoTargetNote) ? semitone : layer->portamentoTargetNote;

                if (instrument != NULL) {
                    tunedSample = AudioPlayback_GetInstrumentTunedSample(instrument, vel);
                    sameTunedSample = (layer->tunedSample == tunedSample);
                    layer->tunedSample = tunedSample;
                    tuning = tunedSample->tuning;
                } else {
                    layer->tunedSample = NULL;
                    tuning = 1.0f;
                    if (instOrWave >= 0xC0) {
                        layer->tunedSample = &gAudioContext.synthesisReverbs[instOrWave - 0xC0].tunedSample;
                    }
                }

                temp_f2 = D_8008EF94[semitone2] * tuning;
                temp_f14 = D_8008EF94[layer->portamentoTargetNote] * tuning;

                switch (portamento->mode & ~0x80) {
                    case 1:
                    case 3:
                    case 5:
                        freqScale2 = temp_f2;
                        freqScale = temp_f14;
                        break;
                    case 2:
                    case 4:
                        freqScale = temp_f2;
                        freqScale2 = temp_f14;
                        break;
                    default:
                        freqScale = temp_f2;
                        freqScale2 = temp_f2;
                        break;
                }

                portamento->extent = (freqScale2 / freqScale) - 1.0f;

                if (portamento->mode & 0x80) {
                    speed = seqPlayer->tempo * 0x8000 / gAudioContext.maxTempo;
                    if (layer->delay != 0) {
                        speed = speed * 0x100 / (layer->delay * layer->portamentoTime);
                    }
                } else {
                    speed = 0x20000 / (layer->portamentoTime * gAudioContext.audioBufferParameters.updatesPerFrame);
                }

                if (speed >= 0x7FFF) {
                    speed = 0x7FFF;
                } else if (speed < 1) {
                    speed = 1;
                }

                portamento->speed = speed;
                portamento->cur = 0;
                layer->freqScale = freqScale;
                if ((portamento->mode & ~0x80) == 5) {
                    layer->portamentoTargetNote = semitone;
                }
                break;
            }

            if (instrument != NULL) {
                tunedSample = AudioPlayback_GetInstrumentTunedSample(instrument, semitone2);
                sameTunedSample = (tunedSample == layer->tunedSample);
                layer->tunedSample = tunedSample;
                layer->freqScale = D_8008EF94[semitone2] * tunedSample->tuning;
            } else {
                layer->tunedSample = NULL;
                layer->freqScale = D_8008EF94[semitone2];
                if (instOrWave >= 0xC0) {
                    layer->tunedSample = &gAudioContext.synthesisReverbs[instOrWave - 0xC0].tunedSample;
                }
            }
            break;
    }

    layer->delay2 = layer->delay;
    layer->freqScale *= layer->bend;

    if (layer->delay == 0) {
        if (layer->tunedSample != NULL) {
            time = layer->tunedSample->sample->loop->header.loopEnd;
        } else {
            time = 0.0f;
        }
        time *= seqPlayer->tempo;
        time *= gAudioContext.unk_2C04;
        time /= layer->freqScale;
        do {} while (0); // FAKE: block boundary; keeps the 32766.0f load after the multiplies
        if (time > 0x7FFE) {
            time = 0x7FFE;
        }
        layer->gateDelay = 0;
        layer->delay = (u16)(s32)time + 1;
        if (layer->portamento.mode != 0) {
            if (portamento->mode & 0x80) {
                // semitone2 reused as the speed temp (a separate variable changes v0/v1)
                semitone2 = (seqPlayer->tempo << 15) / gAudioContext.maxTempo;
                semitone2 = (semitone2 << 8) / (layer->delay * layer->portamentoTime);
                if (semitone2 >= 0x7FFF) {
                    semitone2 = 0x7FFF;
                } else if (semitone2 < 1) {
                    semitone2 = 1;
                }
                portamento->speed = semitone2;
            }
        }
    }
    channel->unk_12[0] = layer->semitone;
    return sameTunedSample;
}


// Close to Majora's Mask AudioScript_SeqLayerProcessScriptStep3 (src/audio/lib/seqplayer.c);
// GS does not check the channel's muted flag before the skip-ticks check.
// gAudioContext.audioRandom is the audio random value (D_8011BE90 + 0x2D0C).
s32 AudioScript_SeqLayerProcessScriptStep3(SequenceLayer *layer, s32 cmd) {
    SeqScriptState *state = &layer->scriptState;
    u16 delay;
    s32 velocity;
    SequenceChannel *channel = layer->channel;
    SequencePlayer *seq_player = channel->seqPlayer;
    s32 int_delta;
    f32 float_delta;

    if (cmd == 0xC0) { // Layer delay.
        layer->delay = AudioScript_ScriptReadCompressedU16(&state->pc);
        layer->muted = TRUE;
        layer->bit1 = FALSE;
        return -1;
    }

    layer->muted = FALSE;

    if (channel->largeNotes == TRUE) {
        switch (cmd & 0xC0) {
            case 0x00: // Large note with delay, velocity and gate time.
                delay = AudioScript_ScriptReadCompressedU16(&state->pc);
                velocity = *(state->pc++);
                layer->gateTime = *(state->pc++);
                layer->lastDelay = delay;
                break;

            case 0x40: // Large note with delay and velocity.
                delay = AudioScript_ScriptReadCompressedU16(&state->pc);
                velocity = *(state->pc++);
                layer->gateTime = 0;
                layer->lastDelay = delay;
                break;

            case 0x80: // Large note with velocity and gate time.
                delay = layer->lastDelay;
                velocity = *(state->pc++);
                layer->gateTime = *(state->pc++);
                break;
        }

        if ((velocity > 0x7F) || (velocity < 0)) {
            velocity = 0x7F;
        }
        layer->velocitySquare = ((f32)velocity * (f32)velocity) / (127.0f * 127.0f);
        cmd -= (cmd & 0xC0);
    } else {
        switch (cmd & 0xC0) {
            case 0x00: // Small note with a delay.
                delay = AudioScript_ScriptReadCompressedU16(&state->pc);
                layer->lastDelay = delay;
                break;

            case 0x40: // Small note with the default delay.
                delay = layer->shortNoteDefaultDelay;
                break;

            case 0x80: // Small note with the previous delay.
                delay = layer->lastDelay;
                break;
        }
        cmd -= (cmd & 0xC0);
    }

    if (channel->velocityRandomVariance != 0) {
        float_delta = layer->velocitySquare * (gAudioContext.audioRandom % channel->velocityRandomVariance) / 100.0f;
        if ((gAudioContext.audioRandom & 0x8000) != 0) {
            float_delta = -float_delta;
        }

        layer->velocitySquare2 = layer->velocitySquare + float_delta;

        if (layer->velocitySquare2 < 0.0f) {
            layer->velocitySquare2 = 0.0f;
        } else if (layer->velocitySquare2 > 1.0f) {
            layer->velocitySquare2 = 1.0f;
        }
    } else {
        layer->velocitySquare2 = layer->velocitySquare;
    }

    layer->delay = delay;
    layer->gateDelay = (layer->gateTime * delay) >> 8;

    if (channel->gateTimeRandomVariance != 0) {
        //!bug the gate-time variance check scales by velocityRandomVariance, as in Majora's Mask
        int_delta = (layer->gateDelay * (gAudioContext.audioRandom % channel->velocityRandomVariance)) / 100;
        if ((gAudioContext.audioRandom & 0x4000) != 0) {
            int_delta = -int_delta;
        }

        layer->gateDelay += int_delta;
        if (layer->gateDelay < 0) {
            layer->gateDelay = 0;
        } else if (layer->gateDelay > layer->delay) {
            layer->gateDelay = layer->delay;
        }
    }

    // Mute flags 0x40 and 0x10 stop notes and layers.
    if (seq_player->muted && (channel->muteFlags & 0x50)) {
        layer->muted = TRUE;
        return -1;
    }

    if (seq_player->skipTicks != 0) {
        layer->muted = TRUE;
        return -1;
    }

    return cmd;
}


// Close to Majora's Mask AudioScript_SetChannelPriorities, with Stadium 2's clamps: a note priority below 2 becomes
// 2, and a zero second priority makes the note priority 1.
void AudioScript_SetChannelPriorities(SequenceChannel *channel, u8 priority) {
    if ((priority & 0xF) != 0) {
        channel->notePriority = priority & 0xF;
    }
    if ((priority >> 4) != 0) {
        channel->someOtherPriority = priority >> 4;
    }
    if (channel->notePriority < 2) {
        channel->notePriority = 2;
    }
    if (channel->someOtherPriority <= 0) {
        channel->notePriority = 1;
    }
}

// Same code as Majora's Mask AudioScript_GetInstrument.
u8 AudioScript_GetInstrument(SequenceChannel *channel, u8 instId, Instrument **instOut, AdsrSettings *adsr) {
    Instrument *inst = AudioPlayback_GetInstrumentInner(channel->fontId, instId);

    if (inst == NULL) {
        *instOut = NULL;
        return 0;
    }
    adsr->envelope = inst->envelope;
    adsr->decayIndex = inst->adsrDecayIndex;
    *instOut = inst;
    instId += 2;
    return instId;
}

// Same code as Majora's Mask AudioScript_SetInstrument. Instruments 0x7F (drums) and 0x7E (sound effects) store the
// small numbers 1 and 2 in the instrument pointer, as the N64 does; nothing dereferences them.
void AudioScript_SetInstrument(SequenceChannel *channel, u8 instId) {
    if (instId >= 0x80) {
        channel->instOrWave = instId;
        channel->instrument = NULL;
    } else if (instId == 0x7F) {
        channel->instOrWave = 0;
        channel->instrument = (Instrument *)1;
    } else if (instId == 0x7E) {
        channel->instOrWave = 1;
        channel->instrument = (Instrument *)2;
    } else if ((channel->instOrWave = AudioScript_GetInstrument(channel, instId, &channel->instrument,
                                                                      &channel->adsr)) == 0) {
        channel->hasInstrument = FALSE;
        return;
    }
    channel->hasInstrument = TRUE;
}

// Same code as Majora's Mask AudioScript_SequenceChannelSetVolume.
void AudioScript_SequenceChannelSetVolume(SequenceChannel *channel, u8 volume) {
    channel->volume = (s32)volume / 127.0f;
}

// Close to Majora's Mask AudioScript_SequenceChannelProcessScript (src/audio/lib/seqplayer.c);
// GS has no commands 0xA7 (shift value) and 0xA8 (random pointer), draws the random values of
// commands 0xB7 and 0xB8 from AudioThread_NextRandom (the generator Majora's Mask calls
// AudioThread_NextRandom) instead of the stored audio random value, and its
// layer commands accept layer indices 0-5. D_8011EA60 is the sequence font
// table, D_8008E794 and D_8008EB94 are the one-octave and two-semitone bend
// tables, and D_8011EBA8 holds five custom sequence functions, the one being
// called is stored in D_80122A24.
void AudioScript_SequenceChannelProcessScript(SequenceChannel *channel) {
    s32 i;
    u8 *data;
    SequencePlayer *seq_player;

    if (channel->stopScript) {
        goto exit_loop;
    }

    seq_player = channel->seqPlayer;
    if (seq_player->muted && (channel->muteFlags & 0x80)) {
        return;
    }

    if (channel->delay >= 2) {
        channel->delay--;
        goto exit_loop;
    }

    while (TRUE) {
        SeqScriptState *script_state = &channel->scriptState;
        s16 temp1;
        u16 cmd_arg_u16;
        s8 cmd_arg_s8;
        u8 cmd = AudioScript_ScriptReadU8(&script_state->pc);
        u8 low_bits;
        u8 high_bits;
        s32 delay;
        u32 cmd_args[3];
        u8 depth;
        u8 *seq_data = seq_player->seqData;

        // Commands 0xA0 - 0xFF
        if (cmd >= 0xA0) {
            // The argument table for commands 0xA0-0xFF starts at 0x8008FC30, D_8008FC20 + 0x10 (entry 0x81 for
            // command 0xA0: one s16 argument). The original reads it as D_8008FB90 + cmd, past the end of the lifted
            // object at 0x8008FB90.
            high_bits = D_8008FC20[0x10 + cmd - 0xA0];
            low_bits = high_bits & 3;

            // Read the command's arguments.
            for (i = 0; i < low_bits; i++, high_bits <<= 1) {
                if (!(high_bits & 0x80)) {
                    cmd_args[i] = AudioScript_ScriptReadU8(&script_state->pc);
                } else {
                    cmd_args[i] = AudioScript_ScriptReadS16(&script_state->pc);
                }
            }

            // Control-flow commands
            if (cmd >= 0xF2) {
                delay = AudioScript_HandleScriptFlowControl(seq_player, script_state, cmd, cmd_args[0]);

                if (delay != 0) {
                    if (delay == -1) {
                        AudioScript_SequenceChannelDisable(channel);
                    } else {
                        channel->delay = delay;
                    }
                    break;
                }
                continue;
            }

            switch (cmd) {
                case 0xEA: // Stop the script.
                    channel->stopScript = TRUE;
                    goto exit_loop;

                case 0xF1: // Reserve notes.
                    AudioList_ClearNotePool(&channel->notePool);
                    cmd = (u8)cmd_args[0];
                    AudioList_FillNotePool(&channel->notePool, cmd);
                    break;

                case 0xF0: // Release reserved notes.
                    AudioList_ClearNotePool(&channel->notePool);
                    break;

                case 0xC2: // Set the dynamic table.
                    cmd_arg_u16 = (u16)cmd_args[0];
                    channel->dynTable = (void *)&seq_player->seqData[cmd_arg_u16];
                    break;

                case 0xC5: // Set the dynamic table from the dynamic table.
                    if (script_state->value != -1) {
                        data = (*channel->dynTable)[script_state->value];
                        cmd_arg_u16 = (u16)((data[0] << 8) + data[1]);
                        script_state->pc = (void *)&seq_player->seqData[cmd_arg_u16];
                    }
                    break;

                case 0xEB: // Set sound font and instrument.
                    cmd = (u8)cmd_args[0];

                    if (seq_player->defaultFont != 0xFF) {
                        cmd_arg_u16 = Port_ReadBE16(&gAudioContext.sequenceFontTable[seq_player->seqId * 2]);
                        low_bits = gAudioContext.sequenceFontTable[cmd_arg_u16];
                        cmd = gAudioContext.sequenceFontTable[cmd_arg_u16 + low_bits - cmd];
                    }

                    if (AudioHeap_SearchCaches(1, 2, cmd)) {
                        channel->fontId = cmd;
                    }

                    cmd_args[0] = cmd_args[1];
                    // fallthrough
                case 0xC1: // Set instrument.
                    cmd = (u8)cmd_args[0];
                    AudioScript_SetInstrument(channel, cmd);
                    break;

                case 0xC3: // Large notes off.
                    channel->largeNotes = FALSE;
                    break;

                case 0xC4: // Large notes on.
                    channel->largeNotes = TRUE;
                    break;

                case 0xDF: // Set volume.
                    cmd = (u8)cmd_args[0];
                    AudioScript_SequenceChannelSetVolume(channel, cmd);
                    channel->changes.s.volume = TRUE;
                    break;

                case 0xE0: // Set volume scale.
                    cmd = (u8)cmd_args[0];
                    channel->volumeScale = (f32)(s32)cmd / 128.0f;
                    channel->changes.s.volume = TRUE;
                    break;

                case 0xDE: // Set frequency scale.
                    cmd_arg_u16 = (u16)cmd_args[0];
                    channel->freqScale = (f32)(s32)cmd_arg_u16 / 0x8000;
                    channel->changes.s.freqScale = TRUE;
                    break;

                case 0xD3: // Bend pitch by up to one octave.
                    cmd = (u8)cmd_args[0];
                    cmd += 0x80;
                    channel->freqScale = D_8008E794[cmd];
                    channel->changes.s.freqScale = TRUE;
                    break;

                case 0xEE: // Bend pitch by up to two semitones.
                    cmd = (u8)cmd_args[0];
                    cmd += 0x80;
                    channel->freqScale = D_8008EB94[cmd];
                    channel->changes.s.freqScale = TRUE;
                    break;

                case 0xDD: // Set pan.
                    cmd = (u8)cmd_args[0];
                    channel->newPan = cmd;
                    channel->changes.s.pan = TRUE;
                    break;

                case 0xDC: // Set pan weight.
                    cmd = (u8)cmd_args[0];
                    channel->panChannelWeight = cmd;
                    channel->changes.s.pan = TRUE;
                    break;

                case 0xDB: // Set transposition.
                    cmd_arg_s8 = (s8)cmd_args[0];
                    channel->transposition = cmd_arg_s8;
                    break;

                case 0xDA: // Set envelope.
                    cmd_arg_u16 = (u16)cmd_args[0];
                    channel->adsr.envelope = (EnvelopePoint *)&seq_player->seqData[cmd_arg_u16];
                    break;

                case 0xD9: // Set release rate.
                    cmd = (u8)cmd_args[0];
                    channel->adsr.decayIndex = cmd;
                    break;

                case 0xD8: // Set vibrato depth.
                    cmd = (u8)cmd_args[0];
                    channel->vibrato.vibratoDepthTarget = cmd * 8;
                    channel->vibrato.vibratoDepthStart = 0;
                    channel->vibrato.vibratoDepthChangeDelay = 0;
                    break;

                case 0xD7: // Set vibrato rate.
                    cmd = (u8)cmd_args[0];
                    channel->vibrato.vibratoRateChangeDelay = 0;
                    channel->vibrato.vibratoRateTarget = cmd * 32;
                    channel->vibrato.vibratoRateStart = cmd * 32;
                    break;

                case 0xE2: // Set a vibrato depth ramp.
                    cmd = (u8)cmd_args[0];
                    channel->vibrato.vibratoDepthStart = cmd * 8;
                    cmd = (u8)cmd_args[1];
                    channel->vibrato.vibratoDepthTarget = cmd * 8;
                    cmd = (u8)cmd_args[2];
                    channel->vibrato.vibratoDepthChangeDelay = cmd * 16;
                    break;

                case 0xE1: // Set a vibrato rate ramp.
                    cmd = (u8)cmd_args[0];
                    channel->vibrato.vibratoRateStart = cmd * 32;
                    cmd = (u8)cmd_args[1];
                    channel->vibrato.vibratoRateTarget = cmd * 32;
                    cmd = (u8)cmd_args[2];
                    channel->vibrato.vibratoRateChangeDelay = cmd * 16;
                    break;

                case 0xE3: // Set vibrato delay.
                    cmd = (u8)cmd_args[0];
                    channel->vibrato.vibratoDelay = cmd * 16;
                    break;

                case 0xD4: // Set reverb volume.
                    cmd = (u8)cmd_args[0];
                    channel->targetReverbVol = cmd;
                    break;

                case 0xC6: // Set sound font.
                    cmd = (u8)cmd_args[0];

                    if (seq_player->defaultFont != 0xFF) {
                        cmd_arg_u16 = Port_ReadBE16(&gAudioContext.sequenceFontTable[seq_player->seqId * 2]);
                        low_bits = gAudioContext.sequenceFontTable[cmd_arg_u16];
                        cmd = gAudioContext.sequenceFontTable[cmd_arg_u16 + low_bits - cmd];
                    }

                    if (AudioHeap_SearchCaches(1, 2, cmd)) {
                        channel->fontId = cmd;
                    }
                    break;

                case 0xC7: // Write into the sequence data.
                    cmd = (u8)cmd_args[0];
                    cmd_arg_u16 = (u16)cmd_args[1];
                    seq_data = &seq_player->seqData[cmd_arg_u16];
                    seq_data[0] = (u8)script_state->value + cmd;
                    break;

                case 0xC8: // Subtract from value.
                case 0xCC: // Set value.
                case 0xC9: // Bitwise AND with value.
                    cmd_arg_s8 = (s8)cmd_args[0];

                    if (cmd == 0xC8) {
                        script_state->value -= cmd_arg_s8;
                    } else if (cmd == 0xCC) {
                        script_state->value = cmd_arg_s8;
                    } else {
                        script_state->value &= cmd_arg_s8;
                    }
                    break;

                case 0xCD: // Disable a channel.
                    cmd = (u8)cmd_args[0];
                    AudioScript_SequenceChannelDisable(seq_player->channels[cmd]);
                    break;

                case 0xCA: // Set mute behavior.
                    cmd = (u8)cmd_args[0];
                    channel->muteFlags = cmd;
                    channel->changes.s.volume = TRUE;
                    break;

                case 0xCB: // Read the sequence data into value.
                    cmd_arg_u16 = (u16)cmd_args[0];
                    script_state->value = *(seq_player->seqData + (s32)(cmd_arg_u16 + script_state->value));
                    break;

                case 0xCE: // Set the pointer register.
                    cmd_arg_u16 = (u16)cmd_args[0];
                    channel->unk_26 = cmd_arg_u16;
                    break;

                case 0xCF: // Write the pointer register into the sequence data.
                    cmd_arg_u16 = (u16)cmd_args[0];
                    seq_data = &seq_player->seqData[cmd_arg_u16];
                    seq_data[0] = (channel->unk_26 >> 8) & 0xFF;
                    seq_data[1] = channel->unk_26 & 0xFF;
                    break;

                case 0xD0: // Stereo headset effects.
                    cmd = (u8)cmd_args[0];
                    if (cmd & 0x80) {
                        channel->stereoHeadsetEffects = TRUE;
                    } else {
                        channel->stereoHeadsetEffects = FALSE;
                    }
                    channel->stereoData.asByte = cmd & 0x7F;
                    break;

                case 0xD1: // Set note allocation policy.
                    cmd = (u8)cmd_args[0];
                    channel->noteAllocPolicy = cmd;
                    break;

                case 0xD2: // Set sustain.
                    cmd = (u8)cmd_args[0];
                    channel->adsr.sustain = cmd;
                    break;

                case 0xE5: // Set reverb index.
                    cmd = (u8)cmd_args[0];
                    channel->reverbIndex = cmd;
                    break;

                case 0xE4: // Call through the dynamic table.
                    if (script_state->value != -1) {
                        data = (*channel->dynTable)[script_state->value];
                        depth = script_state->depth;
                        //!bug no stack depth check
                        script_state->stack[depth] = script_state->pc;
                        script_state->depth++;
                        cmd_arg_u16 = (u16)((data[0] << 8) + data[1]);
                        script_state->pc = seq_player->seqData + cmd_arg_u16;
                    }
                    break;

                case 0xE6: // Set sample book offset.
                    cmd = (u8)cmd_args[0];
                    channel->bookOffset = cmd;
                    break;

                case 0xE7: // Load channel parameters from the sequence data.
                    cmd_arg_u16 = (u16)cmd_args[0];
                    data = &seq_player->seqData[cmd_arg_u16];
                    channel->muteFlags = *data++;
                    channel->noteAllocPolicy = *data++;
                    AudioScript_SetChannelPriorities(channel, *data++);
                    channel->transposition = (s8)*data++;
                    channel->newPan = *data++;
                    channel->panChannelWeight = *data++;
                    channel->targetReverbVol = *data++;
                    channel->reverbIndex = *data++;
                    //!bug the reverb change is not flagged
                    channel->changes.s.pan = TRUE;
                    break;

                case 0xE8: // Set channel parameters.
                    channel->muteFlags = cmd_args[0];
                    channel->noteAllocPolicy = cmd_args[1];
                    cmd = (u8)cmd_args[2];
                    AudioScript_SetChannelPriorities(channel, cmd);
                    channel->transposition = (s8)AudioScript_ScriptReadU8(&script_state->pc);
                    channel->newPan = AudioScript_ScriptReadU8(&script_state->pc);
                    channel->panChannelWeight = AudioScript_ScriptReadU8(&script_state->pc);
                    channel->targetReverbVol = AudioScript_ScriptReadU8(&script_state->pc);
                    channel->reverbIndex = AudioScript_ScriptReadU8(&script_state->pc);
                    //!bug the reverb change is not flagged
                    channel->changes.s.pan = TRUE;
                    break;

                case 0xEC: // Reset vibrato and other effects.
                    channel->vibrato.vibratoDepthTarget = 0;
                    channel->vibrato.vibratoDepthStart = 0;
                    channel->vibrato.vibratoDepthChangeDelay = 0;
                    channel->vibrato.vibratoRateTarget = 0;
                    channel->vibrato.vibratoRateStart = 0;
                    channel->vibrato.vibratoRateChangeDelay = 0;
                    channel->filter = NULL;
                    channel->gain = 0;
                    channel->adsr.sustain = 0;
                    channel->velocityRandomVariance = 0;
                    channel->gateTimeRandomVariance = 0;
                    channel->combFilterSize = 0;
                    channel->combFilterGain = 0;
                    channel->bookOffset = 0;
                    channel->startSamplePos = 0;
                    channel->unk_E8 = 0;
                    channel->freqScale = 1.0f;
                    break;

                case 0xE9: // Set note priority.
                    AudioScript_SetChannelPriorities(channel, (u8)cmd_args[0]);
                    break;

                case 0xED: // Set gain.
                    cmd = (u8)cmd_args[0];
                    channel->gain = cmd;
                    break;

                case 0xB0: // Set filter.
                    cmd_arg_u16 = (u16)cmd_args[0];
                    data = seq_player->seqData + cmd_arg_u16;
                    channel->filter = (s16 *)data;
                    break;

                case 0xB1: // Clear filter.
                    channel->filter = NULL;
                    break;

                case 0xB3: // Load filter coefficients.
                    cmd = cmd_args[0];

                    if (channel->filter != NULL) {
                        low_bits = (cmd >> 4) & 0xF; // Low-pass cutoff
                        cmd &= 0xF;                  // High-pass cutoff
                        AudioHeap_LoadFilter(channel->filter, low_bits, cmd);
                    }
                    break;

                case 0xB2: // Read a u16 from the sequence data into the pointer register.
                    cmd_arg_u16 = (u16)cmd_args[0];
                    channel->unk_26 = Port_ReadBE16(seq_player->seqData + (s32)(cmd_arg_u16 + script_state->value * 2));
                    break;

                case 0xB4: // Set the dynamic table from the pointer register.
                    channel->dynTable = (void *)&seq_player->seqData[channel->unk_26];
                    break;

                case 0xB5: // Read the dynamic table into the pointer register.
                    channel->unk_26 = Port_ReadBE16((*channel->dynTable)[script_state->value]);
                    break;

                case 0xB6: // Read the dynamic table into value.
                    script_state->value = (*channel->dynTable)[0][script_state->value];
                    break;

                case 0xB7: // Random pointer register.
                    channel->unk_26 = (cmd_args[0] == 0) ? (AudioThread_NextRandom() & 0xFFFF) : (AudioThread_NextRandom() % cmd_args[0]);
                    break;

                case 0xB8: // Random value.
                    script_state->value = (cmd_args[0] == 0) ? (AudioThread_NextRandom() & 0xFFFF) : (AudioThread_NextRandom() % cmd_args[0]);
                    break;

                case 0xB9: // Set velocity random variance.
                    channel->velocityRandomVariance = cmd_args[0];
                    break;

                case 0xBA: // Set gate time random variance.
                    channel->gateTimeRandomVariance = cmd_args[0];
                    break;

                case 0xBB: // Set comb filter.
                    channel->combFilterSize = cmd_args[0];
                    channel->combFilterGain = cmd_args[1];
                    break;

                case 0xBC: // Add to the pointer register.
                    channel->unk_26 += cmd_args[0];
                    break;

                case 0xBD: // Set sample start position.
                    channel->startSamplePos = cmd_args[0];
                    break;

                case 0xBE: // Call a custom sequence function.
                    if (cmd_args[0] < 4) { // PORT: was < 5; entry 4 is the word at unk_2D28 (zero), so only 0-3 can call
                        if (1) {} // karodo: also in Majora's Mask; diff score 1725 without it.
                        if (gAudioContext.customSeqFunctions[cmd_args[0]] != NULL) {
                            D_80122A24 = gAudioContext.customSeqFunctions[cmd_args[0]];
                            script_state->value = D_80122A24(script_state->value, channel);
                        }
                    }
                    break;

                case 0xA0: // Read from the sound effect state at an argument offset.
                case 0xA1: // Read from the sound effect state at the pointer register.
                case 0xA2: // Write to the sound effect state at an argument offset.
                case 0xA3: // Write to the sound effect state at the pointer register.
                    if ((cmd == 0xA0) || (cmd == 0xA2)) {
                        cmd_arg_u16 = (u16)cmd_args[0];
                    } else {
                        cmd_arg_u16 = channel->unk_26;
                    }

                    if (channel->sfxState != NULL) {
                        if ((cmd == 0xA0) || (cmd == 0xA1)) {
                            script_state->value = channel->sfxState[cmd_arg_u16];
                        } else {
                            channel->sfxState[cmd_arg_u16] = script_state->value;
                        }
                    }
                    break;

                case 0xA4: // Set surround effect index.
                    channel->surroundEffectIndex = cmd_args[0];
                    break;

                case 0xA5: // Add the channel index to value.
                    script_state->value += channel->channelIndex;
                    break;

                case 0xA6: // Write into the sequence data at an offset by the channel index.
                    cmd = (u8)cmd_args[0];
                    cmd_arg_u16 = (u16)cmd_args[1];
                    seq_data = seq_player->seqData + (s32)(cmd_arg_u16 + channel->channelIndex);
                    seq_data[0] = (u8)script_state->value + cmd;
                    break;
            }
            continue;
        }

        // Commands 0x70 - 0x9F
        if (cmd >= 0x70) {
            low_bits = cmd & 0x7;

            if (((cmd & 0xF8) != 0x70) && (low_bits >= 6)) {
                low_bits = 0;
            }

            switch (cmd & 0xF8) {
                case 0x80: // Test whether a layer is finished.
                    if (channel->layers[low_bits] != NULL) {
                        script_state->value = channel->layers[low_bits]->finished;
                    } else {
                        script_state->value = -1;
                    }
                    break;

                case 0x88: // Start a layer.
                    cmd_arg_u16 = AudioScript_ScriptReadS16(&script_state->pc);
                    if (!AudioScript_SeqChannelSetLayer(channel, low_bits)) {
                        channel->layers[low_bits]->scriptState.pc = &seq_player->seqData[cmd_arg_u16];
                    }
                    break;

                case 0x90: // Free a layer.
                    AudioScript_SeqLayerFree(channel, low_bits);
                    break;

                case 0x98: // Start a layer through the dynamic table.
                    if ((script_state->value != -1) &&
                        (AudioScript_SeqChannelSetLayer(channel, low_bits) != -1)) {
                        data = (*channel->dynTable)[script_state->value];
                        cmd_arg_u16 = (data[0] << 8) + data[1];
                        channel->layers[low_bits]->scriptState.pc = &seq_player->seqData[cmd_arg_u16];
                    }
                    break;

                case 0x70: // Write an IO value.
                    channel->seqScriptIO[low_bits] = script_state->value;
                    break;

                case 0x78: // Start a layer at a relative offset.
                    temp1 = AudioScript_ScriptReadS16(&script_state->pc);
                    if (!AudioScript_SeqChannelSetLayer(channel, low_bits)) {
                        channel->layers[low_bits]->scriptState.pc = &script_state->pc[temp1];
                    }
                    break;
            }
            continue;
        }

        // Commands 0x00 - 0x6F
        low_bits = cmd & 0xF;

        switch (cmd & 0xF0) {
            case 0x00: // Short delay.
                channel->delay = low_bits;
                if (low_bits == 0) {
                    break;
                }
                goto exit_loop;

            case 0x10: // Load a sample.
                if (low_bits < 8) {
                    channel->seqScriptIO[low_bits] = -1;
                    // karodo: the empty result check is also in Majora's Mask; diff score 1360 without both.
                    if (AudioLoad_SlowLoadSample(channel->fontId, script_state->value, &channel->seqScriptIO[low_bits]) == -1) {}
                } else {
                    low_bits -= 8;
                    channel->seqScriptIO[low_bits] = -1;
                    if (AudioLoad_SlowLoadSample(channel->fontId, channel->unk_26 + 0x100, &channel->seqScriptIO[low_bits]) ==
                        -1) {} // karodo
                }
                break;

            case 0x60: // Read an IO value.
                script_state->value = channel->seqScriptIO[low_bits];
                if (low_bits < 2) {
                    channel->seqScriptIO[low_bits] = -1;
                }
                break;

            case 0x50: // Subtract an IO value.
                script_state->value -= channel->seqScriptIO[low_bits];
                break;

            case 0x20: // Start a channel.
                cmd_arg_u16 = AudioScript_ScriptReadS16(&script_state->pc);
                AudioScript_SequenceChannelEnable(seq_player, low_bits, &seq_player->seqData[cmd_arg_u16]);
                break;

            case 0x30: // Write another channel's IO value.
                cmd = AudioScript_ScriptReadU8(&script_state->pc);
                seq_player->channels[low_bits]->seqScriptIO[cmd] = script_state->value;
                break;

            case 0x40: // Read another channel's IO value.
                cmd = AudioScript_ScriptReadU8(&script_state->pc);
                script_state->value = seq_player->channels[low_bits]->seqScriptIO[cmd];
                break;
        }
    }
exit_loop:

    for (i = 0; i < 6; i++) {
        if (channel->layers[i] != NULL) {
            AudioScript_SeqLayerProcessScript(channel->layers[i]);
        }
    }
}

// Close to Majora's Mask AudioScript_SequencePlayerProcessSequence (src/audio/lib/seqplayer.c);
// GS's start-sequence command (0xC4) with player 0xFF restarts the current
// player even while it fades out. D_8011BE90 + 0x2C2C is the maximum tempo; gAudioContext.audioRandom is the audio random value.
void AudioScript_SequencePlayerProcessSequence(SequencePlayer *seq_player) {
    u8 cmd;
    u8 cmd_low_bits;
    SeqScriptState *seq_script = &seq_player->scriptState;
    s16 temp_s;
    u16 temp;
    s32 i;
    s32 value;
    u8 *data1;
    u8 *data2;
    u8 *data3;
    u8 *data4;
    s32 tempo_change;
    s32 j;
    SequenceChannel *channel;
    u16 *new_var;
    s32 delay;

    if (!seq_player->enabled) {
        return;
    }

    if (!AudioLoad_IsSeqLoadComplete(seq_player->seqId) || !AudioLoad_IsFontLoadComplete(seq_player->defaultFont)) {
        // These calls have no effect.
        if (AudioLoad_IsSeqLoadComplete(seq_player->seqId)) {}
        if (AudioLoad_IsSeqLoadComplete(seq_player->defaultFont)) {}

        AudioScript_SequencePlayerDisable(seq_player);
        return;
    }

    AudioLoad_SetSeqLoadStatus(seq_player->seqId, 2);
    AudioLoad_SetFontLoadStatus(seq_player->defaultFont, 2);

    if (seq_player->muted && (seq_player->muteFlags & 0x80)) {
        return;
    }

    seq_player->scriptCounter++;

    tempo_change = seq_player->tempo + seq_player->tempoChange;
    if (tempo_change > gAudioContext.maxTempo) {
        tempo_change = gAudioContext.maxTempo;
    }

    seq_player->tempoAcc += tempo_change;

    if (seq_player->tempoAcc < gAudioContext.maxTempo) {
        return;
    }

    seq_player->tempoAcc -= (u16)gAudioContext.maxTempo;
    seq_player->unk_16++;

    if (seq_player->stopScript == TRUE) {
        return;
    }

    if (seq_player->delay > 1) {
        seq_player->delay--;
    } else {
        seq_player->recalculateVolume = TRUE;

        while (TRUE) {
            cmd = AudioScript_ScriptReadU8(&seq_script->pc);

            // 0xF2 and above are control-flow commands, including termination.
            if (cmd >= 0xF2) {
                delay = AudioScript_HandleScriptFlowControl(seq_player, seq_script, cmd,
                                      AudioScript_GetScriptControlFlowArgument(&seq_player->scriptState.pc, cmd));

                if (delay != 0) {
                    if (delay == -1) {
                        AudioScript_SequencePlayerDisable(seq_player);
                    } else {
                        seq_player->delay = delay;
                    }
                    break;
                }
                continue;
            }

            // Commands 0xC0 - 0xF1
            if (cmd >= 0xC0) {
                switch (cmd) {
                    case 0xF1: // Reserve notes.
                        AudioList_ClearNotePool(&seq_player->notePool);
                        cmd = AudioScript_ScriptReadU8(&seq_script->pc);
                        AudioList_FillNotePool(&seq_player->notePool, cmd);
                        break;

                    case 0xF0: // Release reserved notes.
                        AudioList_ClearNotePool(&seq_player->notePool);
                        break;

                    case 0xDF: // Set transposition.
                        seq_player->transposition = 0;
                        // fallthrough
                    case 0xDE: // Add to transposition.
                        seq_player->transposition += (s8)AudioScript_ScriptReadU8(&seq_script->pc);
                        break;

                    case 0xDD: // Set tempo in beats per minute.
                        seq_player->tempo = AudioScript_ScriptReadU8(&seq_script->pc) * 48;
                        if (seq_player->tempo > gAudioContext.maxTempo) {
                            seq_player->tempo = gAudioContext.maxTempo;
                        }

                        if ((s16)seq_player->tempo <= 0) {
                            seq_player->tempo = 1;
                        }
                        break;

                    case 0xDC: // Set tempo change.
                        seq_player->tempoChange = (s8)AudioScript_ScriptReadU8(&seq_script->pc) * 48;
                        break;

                    case 0xDA: // Set fade mode and time.
                        cmd = AudioScript_ScriptReadU8(&seq_script->pc);
                        temp = AudioScript_ScriptReadS16(&seq_script->pc);
                        switch (cmd) {
                            case 0:
                            case 1:
                                if (seq_player->state != 2) {
                                    seq_player->storedFadeTimer = temp;
                                    seq_player->state = cmd;
                                }
                                break;

                            case 2: // Fade out.
                                seq_player->fadeTimer = temp;
                                seq_player->state = cmd;
                                seq_player->fadeVelocity = (0.0f - seq_player->fadeVolume) / (s32)seq_player->fadeTimer;
                                break;
                        }
                        break;

                    case 0xDB: // Set volume.
                        value = AudioScript_ScriptReadU8(&seq_script->pc);
                        switch (seq_player->state) {
                            case 1: // Fade in.
                                seq_player->state = 0;
                                seq_player->fadeVolume = 0.0f;
                                // fallthrough
                            case 0:
                                seq_player->fadeTimer = seq_player->storedFadeTimer;
                                if (seq_player->storedFadeTimer != 0) {
                                    seq_player->fadeVelocity =
                                        ((value / 127.0f) - seq_player->fadeVolume) / (s32)seq_player->fadeTimer;
                                } else {
                                    seq_player->fadeVolume = value / 127.0f;
                                }
                                break;

                            case 2: // Fade out.
                                break;
                        }
                        break;

                    case 0xD9: // Set volume scale.
                        seq_player->fadeVolumeScale = (s8)AudioScript_ScriptReadU8(&seq_script->pc) / 127.0f;
                        break;

                    case 0xD7: // Initialize channels.
                        temp = AudioScript_ScriptReadS16(&seq_script->pc);
                        AudioScript_SequencePlayerSetupChannels(seq_player, temp);
                        break;

                    case 0xD6: // Disable channels (argument ignored).
                        AudioScript_ScriptReadS16(&seq_script->pc);
                        break;

                    case 0xD5: // Set mute volume scale.
                        seq_player->muteVolumeScale = (s8)AudioScript_ScriptReadU8(&seq_script->pc) / 127.0f;
                        break;

                    case 0xD4: // Mute.
                        seq_player->muted = TRUE;
                        break;

                    case 0xD3: // Set mute behavior.
                        seq_player->muteFlags = AudioScript_ScriptReadU8(&seq_script->pc);
                        break;

                    case 0xD1: // Set short-note gate time table.
                    case 0xD2: // Set short-note velocity table.
                        temp = AudioScript_ScriptReadS16(&seq_script->pc);
                        data3 = &seq_player->seqData[temp];
                        if (cmd == 0xD2) {
                            seq_player->shortNoteVelocityTable = data3;
                        } else {
                            seq_player->shortNoteGateTimeTable = data3;
                        }
                        break;

                    case 0xD0: // Set note allocation policy.
                        seq_player->noteAllocPolicy = AudioScript_ScriptReadU8(&seq_script->pc);
                        break;

                    case 0xCE: // Random value.
                        cmd = AudioScript_ScriptReadU8(&seq_script->pc);
                        if (cmd == 0) {
                            seq_script->value = (gAudioContext.audioRandom >> 2) & 0xFF;
                        } else {
                            seq_script->value = (gAudioContext.audioRandom >> 2) % cmd;
                        }
                        break;

                    case 0xCD: // Call through a table indexed by the script value.
                        temp = AudioScript_ScriptReadS16(&seq_script->pc);
                        if ((seq_script->value != -1) && (seq_script->depth != 3)) {
                            data1 = seq_player->seqData + (s32)(temp + (seq_script->value << 1));
                            seq_script->stack[seq_script->depth] = seq_script->pc;
                            seq_script->depth++;
                            temp = (data1[0] << 8) + data1[1];
                            seq_script->pc = &seq_player->seqData[temp];
                        }
                        break;

                    case 0xCC: // Set value.
                        seq_script->value = AudioScript_ScriptReadU8(&seq_script->pc);
                        break;

                    case 0xC9: // Bitwise AND with value.
                        seq_script->value &= AudioScript_ScriptReadU8(&seq_script->pc);
                        break;

                    case 0xC8: // Subtract from value.
                        seq_script->value -= AudioScript_ScriptReadU8(&seq_script->pc);
                        break;

                    case 0xC7: // Write into the sequence data.
                        cmd = AudioScript_ScriptReadU8(&seq_script->pc);
                        temp = AudioScript_ScriptReadS16(&seq_script->pc);
                        data2 = &seq_player->seqData[temp];
                        *data2 = (u8)seq_script->value + cmd;
                        break;

                    case 0xC2: // Jump through a table indexed by the script value.
                        temp = AudioScript_ScriptReadS16(&seq_script->pc);
                        if (seq_script->value != -1) {
                            data4 = seq_player->seqData + (s32)(temp + (seq_script->value << 1));

                            temp = (data4[0] << 8) + data4[1];
                            seq_script->pc = &seq_player->seqData[temp];
                        }
                        break;

                    case 0xC6: // Stop the script.
                        seq_player->stopScript = TRUE;
                        return;

                    case 0xC5: // Set the script counter.
                        seq_player->unk_16 = AudioScript_ScriptReadS16(&seq_script->pc);
                        break;

                    case 0xEF: // Arguments ignored.
                        AudioScript_ScriptReadS16(&seq_script->pc);
                        AudioScript_ScriptReadU8(&seq_script->pc);
                        break;

                    case 0xC4: // Start a sequence.
                        cmd = AudioScript_ScriptReadU8(&seq_script->pc);
                        if (cmd == 0xFF) {
                            cmd = seq_player->playerIndex;
                        }

                        cmd_low_bits = AudioScript_ScriptReadU8(&seq_script->pc);
                        AudioLoad_SyncInitSeqPlayer(cmd, cmd_low_bits, 0);
                        if (cmd == (u8)seq_player->playerIndex) {
                            return;
                        }
                        break;

                    case 0xC3: // Mute channels from a bit mask in the sequence data.
                        temp = AudioScript_ScriptReadS16(&seq_script->pc);
                        if (seq_script->value != -1) {
                            new_var = (u16 *)(seq_player->seqData + (s32)(temp + seq_script->value * 2));
                            temp = Port_ReadBE16(new_var);

                            for (i = 0; i < 16; i++) {
                                seq_player->channels[i]->muted = temp & 1;
                                temp = temp >> 1;
                            }
                        }
                        break;
                }
                continue;
            }

            // Commands 0x00 - 0xBF
            cmd_low_bits = cmd & 0x0F;

            switch (cmd & 0xF0) {
                case 0x00: // Test whether a channel is disabled.
                    seq_script->value = seq_player->channels[cmd_low_bits]->enabled ^ 1;
                    break;

                case 0x50: // Subtract an IO value.
                    seq_script->value -= seq_player->seqScriptIO[cmd_low_bits];
                    break;

                case 0x70: // Write an IO value.
                    seq_player->seqScriptIO[cmd_low_bits] = seq_script->value;
                    break;

                case 0x80: // Read an IO value.
                    seq_script->value = seq_player->seqScriptIO[cmd_low_bits];
                    if (cmd_low_bits < 2) {
                        seq_player->seqScriptIO[cmd_low_bits] = -1;
                    }
                    break;

                case 0x40: // Disable a channel.
                    AudioScript_SequenceChannelDisable(seq_player->channels[cmd_low_bits]);
                    break;

                case 0x90: // Start a channel.
                    temp = AudioScript_ScriptReadS16(&seq_script->pc);
                    AudioScript_SequenceChannelEnable(seq_player, cmd_low_bits, (void *)&seq_player->seqData[temp]);
                    break;

                case 0xA0: // Start a channel at a relative offset.
                    temp_s = AudioScript_ScriptReadS16(&seq_script->pc);
                    AudioScript_SequenceChannelEnable(seq_player, cmd_low_bits, (void *)&seq_script->pc[temp_s]);
                    break;

                case 0xB0: // Load a sequence.
                    cmd = AudioScript_ScriptReadU8(&seq_script->pc);
                    temp = AudioScript_ScriptReadS16(&seq_script->pc);
                    data2 = &seq_player->seqData[temp];
                    AudioLoad_SlowLoadSeq(cmd, data2, &seq_player->seqScriptIO[cmd_low_bits]);
                    break;

                case 0x60: // Asynchronous load.
                    cmd = AudioScript_ScriptReadU8(&seq_script->pc);
                    value = cmd;
                    temp = AudioScript_ScriptReadU8(&seq_script->pc);
                    AudioLoad_ScriptLoad(value, temp, &seq_player->seqScriptIO[cmd_low_bits]);
                    break;
            }
        }
    }

    for (j = 0; j < 16; j++) {
        channel = seq_player->channels[j];
        if (channel->enabled) {
            AudioScript_SequenceChannelProcessScript(channel);
        }
    }
}

// Same code as Majora's Mask AudioScript_ProcessSequences, with the sound effect player (sfxSeqPlayer) stepped after
// the five sequence players.
void AudioScript_ProcessSequences(s32 update_index) {
    SequencePlayer *seqPlayer;
    u32 i;

    gAudioContext.sampleStateOffset =
        gAudioContext.numNotes * (gAudioContext.audioBufferParameters.updatesPerFrame - update_index - 1);
    for (i = 0; i < (u32)gAudioContext.audioBufferParameters.numSequencePlayers; i++) {
        seqPlayer = AUDIO_SEQ_PLAYER(i);
        if (seqPlayer->enabled == TRUE) {
            AudioScript_SequencePlayerProcessSequence(seqPlayer);
            AudioScript_SequencePlayerProcessSound(seqPlayer);
        }
    }
    AudioScript_SequencePlayerProcessSequence(&gAudioContext.sfxSeqPlayer);
    AudioScript_SequencePlayerProcessSound(&gAudioContext.sfxSeqPlayer);
    AudioPlayback_ProcessNotes();
}

// Same code as Majora's Mask AudioScript_SkipForwardSequence.
void AudioScript_SkipForwardSequence(SequencePlayer *seqPlayer) {
    while (seqPlayer->skipTicks > 0) {
        AudioScript_SequencePlayerProcessSequence(seqPlayer);
        AudioScript_SequencePlayerProcessSound(seqPlayer);
        seqPlayer->skipTicks--;
    }
}

// Same code as Majora's Mask AudioScript_ResetSequencePlayer, without the external-pool and pan fields.
void AudioScript_ResetSequencePlayer(SequencePlayer *seqPlayer) {
    s32 i;

    AudioScript_SequencePlayerDisable(seqPlayer);
    seqPlayer->stopScript = FALSE;
    seqPlayer->delay = 0;
    seqPlayer->state = 1;
    seqPlayer->fadeTimer = 0;
    seqPlayer->storedFadeTimer = 0;
    seqPlayer->tempoAcc = 0;
    seqPlayer->tempo = 0x1680;
    seqPlayer->tempoChange = 0;
    seqPlayer->transposition = 0;
    seqPlayer->noteAllocPolicy = 0;
    seqPlayer->shortNoteVelocityTable = D_8008F194;
    seqPlayer->shortNoteGateTimeTable = D_8008F1A4;
    seqPlayer->scriptCounter = 0;
    seqPlayer->unk_16 = 0;
    seqPlayer->fadeVolume = 1.0f;
    seqPlayer->fadeVelocity = 0.0f;
    seqPlayer->volume = 0.0f;
    seqPlayer->muteVolumeScale = 0.5f;

    for (i = 0; i < 16; i++) {
        AudioScript_InitSequenceChannel(seqPlayer->channels[i]);
    }
}

// Same code as Majora's Mask AudioScript_InitSequencePlayerChannels. PORT: the channels are host-sized
// (sizeof(SequenceChannel)); the N64 allocates 0x100 bytes each.
void AudioScript_InitSequencePlayerChannels(s32 player_index) {
    SequenceChannel *channel;
    SequencePlayer *seqPlayer = AUDIO_SEQ_PLAYER(player_index);
    s32 i;
    s32 j;

    for (i = 0; i < 16; i++) {
        seqPlayer->channels[i] = AudioHeap_AllocZeroed(&gAudioContext.miscPool, sizeof(SequenceChannel));
        if (seqPlayer->channels[i] == NULL) {
            seqPlayer->channels[i] = &gAudioContext.sequenceChannelNone;
        } else {
            channel = seqPlayer->channels[i];
            channel->seqPlayer = seqPlayer;
            channel->enabled = FALSE;
            channel->channelIndex = i;
            for (j = 0; j < 6; j++) {
                channel->layers[j] = NULL;
            }
        }
        AudioScript_InitSequenceChannel(seqPlayer->channels[i]);
    }
}

// Same code as Majora's Mask AudioScript_InitSequencePlayer.
void AudioScript_InitSequencePlayer(SequencePlayer *seqPlayer) {
    s32 i;
    s32 j;

    for (i = 0; i < 16; i++) {
        seqPlayer->channels[i] = &gAudioContext.sequenceChannelNone;
    }

    seqPlayer->enabled = FALSE;
    seqPlayer->muted = FALSE;
    seqPlayer->fontDmaInProgress = FALSE;
    seqPlayer->seqDmaInProgress = FALSE;
    seqPlayer->applyBend = FALSE;

    for (j = 0; j < 8; j++) {
        seqPlayer->seqScriptIO[j] = -1;
    }

    seqPlayer->muteFlags = 0x60;
    seqPlayer->fadeVolumeScale = 1.0f;
    seqPlayer->bend = 1.0f;
    AudioList_InitNoteLists(&seqPlayer->notePool);
    AudioScript_ResetSequencePlayer(seqPlayer);
}

SequencePlayer gAudioEnhancementSeqPlayer; // PORT: audio_lib.h

// Initialize the sequence player pool: clear the 64 layers, initialize the five players (PORT: and the enhancements'),
// then the sound effect player (sfxSeqPlayer) with its one channel (sfxChannel), which runs the driver's built-in
// script D_8008F988.
void AudioScript_InitSequencePlayers(void) {
    SequencePlayer *player;
    SequenceChannel *channel;
    s32 i;
    s32 j;

    AudioScript_InitLayerFreelist();
    for (i = 0; i < 64; i++) {
        gAudioContext.sequenceLayers[i].channel = NULL;
        gAudioContext.sequenceLayers[i].enabled = FALSE;
    }
    for (i = 0; i < 5; i++) {
        gAudioContext.seqPlayerPtrs[i] = &gAudioContext.seqPlayers[i];
        AudioScript_InitSequencePlayer(&gAudioContext.seqPlayers[i]);
    }
    AudioScript_InitSequencePlayer(&gAudioEnhancementSeqPlayer); // PORT
    player = &gAudioContext.sfxSeqPlayer;
    AudioScript_InitSequencePlayer(player);
    channel = &gAudioContext.sfxChannel;
    channel->seqPlayer = player;
    channel->enabled = FALSE;
    for (j = 0; j < 6; j++) {
        channel->layers[j] = NULL;
    }
    AudioScript_InitSequenceChannel(channel);
    player->enabled = 1;
    player->finished = 0;
    player->channels[0] = channel;
    player->seqId = 0xFF;
    player->defaultFont = 0xFF;
    player->seqData = D_8008F988;
    player->scriptState.pc = D_8008F988;
    player->scriptState.depth = 0;
    player->delay = 0;
    player->skipTicks = 0;
}

// func_8001FBE0 (handwritten in the ROM, no caller in the code): not ported.
