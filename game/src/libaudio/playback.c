// The sound driver's note playback (Majora's Mask src/audio/lib/playback.c), Stadium 2's revision.
// PORT: typed with the host structures of game/include/audio_lib.h; the decomp reached the notes, layers and channels
// by their N64 offsets (note + 0x30 playback state, + 0xD0 sample state, layer + 0x60 channel, ...).
#include "global.h"
#include "audio_lib.h"
#include "audio_functions.h"

// Same code as Majora's Mask AudioPlayback_InitSampleState, but Stadium 2 takes the note and its attributes (there
// is no separate sample state list here), has no comb filter and always takes the given gain.
void AudioPlayback_InitSampleState(Note *note, NoteAttributes *attrs) {
    s32 volume;
    NoteSampleState *sampleState;
    f32 volRight, volLeft;
    s32 strongRight;
    s32 strongLeft;
    s32 smallPanIndex;
    f32 velocity;
    u8 pan;
    u8 targetReverbVol;
    StereoData stereoData;
    s32 stereoHeadsetEffects = note->playbackState.stereoHeadsetEffects;

    AudioPlayback_NoteSetResamplingRate(note, attrs->freqScale);
    velocity = attrs->velocity;
    pan = attrs->pan;
    targetReverbVol = attrs->targetReverbVol;
    stereoData = attrs->stereoData;
    pan &= 0x7F;
    sampleState = &note->sampleState;
    sampleState->bitField0.strongRight = FALSE;
    sampleState->bitField0.strongLeft = FALSE;
    sampleState->bitField0.strongReverbRight = stereoData.s.strongReverbRight;
    sampleState->bitField0.strongReverbLeft = stereoData.s.strongReverbLeft;
    if (stereoHeadsetEffects && (gAudioContext.soundMode == 1)) { // headset
        smallPanIndex = pan >> 1;
        if (smallPanIndex >= 64) {
            smallPanIndex = 63;
        }
        sampleState->haasEffectRightDelaySize = D_8008F204[smallPanIndex];
        sampleState->haasEffectLeftDelaySize = D_8008F204[63 - smallPanIndex];
        sampleState->bitField1.useHaasEffect = TRUE;
        volLeft = D_8008F308[pan];
        volRight = D_8008F308[127 - pan];
        switch (stereoData.s.type) {
            case 0:
                break;
            case 1:
            case 2:
            case 3:
                sampleState->bitField0.strongRight = stereoData.s.strongRight;
                sampleState->bitField0.strongLeft = stereoData.s.strongLeft;
                break;
        }
    } else if (stereoHeadsetEffects && (gAudioContext.soundMode == 0)) { // stereo
        sampleState->haasEffectLeftDelaySize = 0;
        sampleState->haasEffectRightDelaySize = 0;
        sampleState->bitField1.useHaasEffect = FALSE;
        volLeft = D_8008F508[pan];
        volRight = D_8008F508[127 - pan];
        strongRight = FALSE;
        strongLeft = FALSE;
        if (pan < 0x20) {
            strongLeft = TRUE;
        } else if (pan > 0x60) {
            strongRight = TRUE;
        }
        sampleState->bitField0.strongRight = strongRight;
        sampleState->bitField0.strongLeft = strongLeft;
        switch (stereoData.s.type) {
            case 0:
                break;
            case 1:
                sampleState->bitField0.strongRight = stereoData.s.strongRight;
                sampleState->bitField0.strongLeft = stereoData.s.strongLeft;
                break;
            case 2:
                sampleState->bitField0.strongRight = stereoData.s.strongRight | strongRight;
                sampleState->bitField0.strongLeft = stereoData.s.strongLeft | strongLeft;
                break;
            case 3:
                sampleState->bitField0.strongRight = stereoData.s.strongRight ^ strongRight;
                sampleState->bitField0.strongLeft = stereoData.s.strongLeft ^ strongLeft;
                break;
        }
    } else if (gAudioContext.soundMode == 3) { // mono
        sampleState->bitField0.strongReverbRight = FALSE;
        sampleState->bitField0.strongReverbLeft = FALSE;
        volLeft = 0.707f;
        volRight = 0.707f;
    } else {
        sampleState->bitField0.strongRight = stereoData.s.strongRight;
        sampleState->bitField0.strongLeft = stereoData.s.strongLeft;
        volLeft = D_8008F708[pan];
        volRight = D_8008F708[127 - pan];
    }
    if (velocity < 0.0f) {
        velocity = 0.0f;
    }
    if (velocity > 1.0f) {
        velocity = 1.0f;
    }
    volume = (s32)(velocity * volLeft * 4095.999f);
    sampleState->targetVolLeft = volume;
    volume = (s32)(velocity * volRight * 4095.999f);
    sampleState->targetVolRight = volume;
    sampleState->gain = attrs->gain;
    sampleState->filter = attrs->filter;
    sampleState->targetReverbVol = targetReverbVol;
    sampleState->surroundEffectIndex = attrs->surroundEffectIndex;
}

// Same code as Majora's Mask AudioPlayback_SetFreqScale.
void AudioPlayback_NoteSetResamplingRate(Note *note, f32 freqScale) {
    NoteSampleState *sampleState = &note->sampleState;
    f32 freqRatio;

    if (freqScale < 2.0f) {
        sampleState->bitField1.hasTwoParts = FALSE;
        if (1.99998f < freqScale) {
            freqRatio = 1.99998f;
        } else {
            freqRatio = freqScale;
        }
    } else {
        sampleState->bitField1.hasTwoParts = TRUE;
        if (3.99996f < freqScale) {
            freqRatio = 1.99998f;
        } else {
            freqRatio = freqScale * 0.5f;
        }
    }
    sampleState->frequencyFixedPoint = (s32)(freqRatio * 32768.0f);
}

// Same code as Majora's Mask AudioPlayback_NoteInit.
void AudioPlayback_NoteInit(Note *note) {
    SequenceLayer *layer = note->playbackState.parentLayer;

    if (layer->adsr.decayIndex == 0) {
        AudioEffects_InitAdsr(&note->playbackState.adsr, layer->channel->adsr.envelope,
                      &note->playbackState.adsrVolScaleUnused);
    } else {
        AudioEffects_InitAdsr(&note->playbackState.adsr, layer->adsr.envelope, &note->playbackState.adsrVolScaleUnused);
    }
    note->playbackState.status = 0;
    note->playbackState.adsr.action.s.status = 1; // ADSR_STATUS_INITIAL
    note->sampleState = D_8008F1E4;
}

// Same code as Majora's Mask AudioPlayback_NoteDisable.
void AudioPlayback_NoteDisable(Note *note) {
    if (note->sampleState.bitField0.needsInit == TRUE) {
        note->sampleState.bitField0.needsInit = FALSE;
    }
    note->playbackState.priority = 0;
    note->sampleState.bitField0.enabled = FALSE;
    note->playbackState.status = 0;
    note->sampleState.bitField0.finished = FALSE;
    note->playbackState.parentLayer = NO_LAYER;
    note->playbackState.prevParentLayer = NO_LAYER;
    note->playbackState.adsr.action.s.status = 0; // ADSR_STATUS_DISABLED
    note->playbackState.adsr.current = 0.0f;
}

// Close to Majora's Mask AudioPlayback_ProcessNotes. Stadium 2 has no separate sample state list
// (AudioPlayback_InitSampleState takes the note), no comb filter, and always takes the channel's gain.
void AudioPlayback_ProcessNotes(void) {
    s32 playbackStatus;
    NoteAttributes *attrs;
    NoteSampleState *sampleState;
    Note *note;
    NotePlaybackState *playbackState;
    NoteAttributes subAttrs;
    u8 bookOffset;
    f32 adsrVolumeScale;
    u32 i;

    for (i = 0; i < (u32)gAudioContext.numNotes; i++) {
        note = &gAudioContext.notes[i];
        playbackState = &note->playbackState;
        if (playbackState->parentLayer != NO_LAYER) {
            // PORT: the N64 also skips a parent layer below 0x7FFFFFFF here (not a KSEG0 address); host pointers
            // have no such range, and the parent layer is only ever a layer or NO_LAYER
            if (playbackState->parentLayer == NULL) {
                continue;
            }

            if ((note != playbackState->parentLayer->note) && (playbackState->status == 0)) {
                playbackState->adsr.action.s.release = TRUE;
                playbackState->adsr.fadeOutVel = gAudioContext.audioBufferParameters.updatesPerFrameInv;
                playbackState->priority = 1;
                playbackState->status = 2;
                goto out;
            } else if (!playbackState->parentLayer->enabled && (playbackState->status == 0) &&
                       (playbackState->priority >= 1)) {
                // do nothing
            } else if (playbackState->parentLayer->channel->seqPlayer == NULL) {
                AudioScript_SequenceChannelDisable(playbackState->parentLayer->channel);
                playbackState->priority = 1;
                playbackState->status = 1;
                continue;
            } else if (playbackState->parentLayer->channel->seqPlayer->muted &&
                       (playbackState->parentLayer->channel->muteFlags & 0x40)) { // MUTE_FLAGS_STOP_NOTES
                // do nothing
            } else {
                goto out;
            }

            AudioPlayback_SeqLayerNoteRelease(playbackState->parentLayer);
            AudioList_Remove(&note->listItem);
            AudioList_PushFront(&note->listItem.pool->decaying, &note->listItem);
            playbackState->priority = 1;
            playbackState->status = 2;
        } else if ((playbackState->status == 0) && (playbackState->priority >= 1)) {
            continue;
        }

    out:
        if (playbackState->priority != 0) {
            sampleState = &note->sampleState;
            if ((playbackState->status >= 1) || sampleState->bitField0.finished) {
                if ((playbackState->adsr.action.s.status == 0) || sampleState->bitField0.finished) {
                    if (playbackState->wantedParentLayer != NO_LAYER) {
                        AudioPlayback_NoteDisable(note);
                        if (playbackState->wantedParentLayer->channel != NULL) {
                            AudioPlayback_NoteInitForLayer(note, playbackState->wantedParentLayer);
                            AudioEffects_InitVibrato(note);
                            AudioEffects_InitPortamento(note);
                            AudioList_Remove(&note->listItem);
                            AudioList_PushBack(&note->listItem.pool->active, &note->listItem);
                            playbackState->wantedParentLayer = NO_LAYER;
                        } else {
                            AudioPlayback_NoteDisable(note);
                            AudioList_Remove(&note->listItem);
                            AudioList_PushBack(&note->listItem.pool->disabled, &note->listItem);
                            playbackState->wantedParentLayer = NO_LAYER;
                            goto skip;
                        }
                    } else {
                        if (playbackState->parentLayer != NO_LAYER) {
                            playbackState->parentLayer->bit1 = TRUE;
                        }
                        AudioPlayback_NoteDisable(note);
                        AudioList_Remove(&note->listItem);
                        AudioList_PushBack(&note->listItem.pool->disabled, &note->listItem);
                        continue;
                    }
                }
            } else if (playbackState->adsr.action.s.status == 0) {
                if (playbackState->parentLayer != NO_LAYER) {
                    playbackState->parentLayer->bit1 = TRUE;
                }
                AudioPlayback_NoteDisable(note);
                AudioList_Remove(&note->listItem);
                AudioList_PushBack(&note->listItem.pool->disabled, &note->listItem);
                continue;
            }

            adsrVolumeScale = AudioEffects_UpdateAdsr(&playbackState->adsr);
            AudioEffects_UpdatePortamentoAndVibrato(note);
            playbackStatus = playbackState->status;
            attrs = &playbackState->attributes;
            if ((playbackStatus == 1) || (playbackStatus == 2)) {
                subAttrs.freqScale = attrs->freqScale;
                subAttrs.velocity = attrs->velocity;
                subAttrs.pan = attrs->pan;
                subAttrs.targetReverbVol = attrs->targetReverbVol;
                subAttrs.stereoData = attrs->stereoData;
                subAttrs.gain = attrs->gain;
                subAttrs.filter = attrs->filter;
                subAttrs.surroundEffectIndex = attrs->surroundEffectIndex;
                bookOffset = sampleState->bitField1.bookOffset;
            } else {
                SequenceLayer *layer = playbackState->parentLayer;
                SequenceChannel *channel = layer->channel;

                subAttrs.freqScale = layer->noteFreqScale;
                subAttrs.velocity = layer->noteVelocity;
                subAttrs.pan = layer->notePan;

                if (layer->surroundEffectIndex == 0x80) {
                    subAttrs.surroundEffectIndex = channel->surroundEffectIndex;
                } else {
                    subAttrs.surroundEffectIndex = layer->surroundEffectIndex;
                }

                if (layer->stereoData.s.type == 0) {
                    subAttrs.stereoData = channel->stereoData;
                } else {
                    subAttrs.stereoData = layer->stereoData;
                }

                if (layer->unk_0A.s.bit_2 == 1) {
                    subAttrs.targetReverbVol = channel->targetReverbVol;
                } else {
                    subAttrs.targetReverbVol = layer->targetReverbVol;
                }

                subAttrs.gain = channel->gain;
                subAttrs.filter = channel->filter;
                bookOffset = channel->bookOffset & 7;

                if (channel->seqPlayer->muted && (channel->muteFlags & 8)) { // MUTE_FLAGS_3
                    subAttrs.freqScale = 0.0f;
                    subAttrs.velocity = 0.0f;
                }
            }

            subAttrs.freqScale *= playbackState->vibratoFreqScale * playbackState->portamentoFreqScale;
            subAttrs.freqScale *= gAudioContext.audioBufferParameters.resampleRate;
            subAttrs.velocity *= adsrVolumeScale;
            AudioPlayback_InitSampleState(note, &subAttrs);
            sampleState->bitField1.bookOffset = bookOffset;
        skip:;
        }
    }
}

// Same code as Majora's Mask AudioPlayback_GetInstrumentTunedSample.
TunedSample *AudioPlayback_GetInstrumentTunedSample(Instrument *instrument, s32 semitone) {
    TunedSample *tunedSample;

    if (semitone < instrument->normalRangeLo) {
        tunedSample = &instrument->lowPitchTunedSample;
    } else if (semitone <= instrument->normalRangeHi) {
        tunedSample = &instrument->normalPitchTunedSample;
    } else {
        tunedSample = &instrument->highPitchTunedSample;
    }
    return tunedSample;
}

// Same code as Majora's Mask AudioPlayback_GetInstrumentInner.
Instrument *AudioPlayback_GetInstrumentInner(s32 fontId, s32 instId) {
    Instrument *instrument;

    if (fontId == 0xFF) {
        return NULL;
    }
    if (!AudioLoad_IsFontLoadComplete(fontId)) {
        gAudioContext.audioErrorFlags = fontId + 0x10000000;
        return NULL;
    }
    if (instId >= gAudioContext.soundFontList[fontId].numInstruments) {
        gAudioContext.audioErrorFlags = ((fontId << 8) + instId) + 0x03000000;
        return NULL;
    }
    instrument = gAudioContext.soundFontList[fontId].instruments[instId];
    if (instrument == NULL) {
        gAudioContext.audioErrorFlags = ((fontId << 8) + instId) + 0x01000000;
        return instrument;
    }
    return instrument;
}

// Same code as Majora's Mask AudioPlayback_GetDrum.
Drum *AudioPlayback_GetDrum(s32 fontId, s32 drumId) {
    Drum *drum;

    if (fontId == 0xFF) {
        return NULL;
    }
    if (!AudioLoad_IsFontLoadComplete(fontId)) {
        gAudioContext.audioErrorFlags = fontId + 0x10000000;
        return NULL;
    }
    if (drumId >= gAudioContext.soundFontList[fontId].numDrums) {
        gAudioContext.audioErrorFlags = ((fontId << 8) + drumId) + 0x04000000;
        return NULL;
    }
    // PORT: the N64 returns NULL for a drum list below 0x80000000 (not relocated); host pointers have no such range
    if (gAudioContext.soundFontList[fontId].drums == NULL) {
        return NULL;
    }
    drum = gAudioContext.soundFontList[fontId].drums[drumId];
    if (drum == NULL) {
        gAudioContext.audioErrorFlags = ((fontId << 8) + drumId) + 0x05000000;
    }
    return drum;
}

// Same code as Majora's Mask AudioPlayback_GetSoundEffect.
SoundEffect *AudioPlayback_GetSoundEffect(s32 fontId, s32 sfxId) {
    SoundEffect *soundEffect;

    if (fontId == 0xFF) {
        return NULL;
    }
    if (!AudioLoad_IsFontLoadComplete(fontId)) {
        gAudioContext.audioErrorFlags = fontId + 0x10000000;
        return NULL;
    }
    if (sfxId >= gAudioContext.soundFontList[fontId].numSfx) {
        gAudioContext.audioErrorFlags = ((fontId << 8) + sfxId) + 0x04000000;
        return NULL;
    }
    // PORT: as in AudioPlayback_GetDrum, the N64's range check of the list becomes a NULL check
    if (gAudioContext.soundFontList[fontId].soundEffects == NULL) {
        return NULL;
    }
    soundEffect = &gAudioContext.soundFontList[fontId].soundEffects[sfxId];
    if (soundEffect == NULL) {
        gAudioContext.audioErrorFlags = ((fontId << 8) + sfxId) + 0x05000000;
    }
    if (soundEffect->tunedSample.sample == NULL) {
        return NULL;
    }
    return soundEffect;
}

// Same code as Majora's Mask AudioPlayback_SetFontInstrument (thread commands 0xE0-0xE2).
s32 AudioPlayback_SetFontInstrument(s32 instrumentType, s32 fontId, s32 index, void *value) {
    if (fontId == 0xFF) {
        return -1;
    }
    if (!AudioLoad_IsFontLoadComplete(fontId)) {
        return -2;
    }
    switch (instrumentType) {
        case 0: // drum
            if (index >= gAudioContext.soundFontList[fontId].numDrums) {
                return -3;
            }
            gAudioContext.soundFontList[fontId].drums[index] = value;
            break;
        case 1: // sound effect
            if (index >= gAudioContext.soundFontList[fontId].numSfx) {
                return -3;
            }
            gAudioContext.soundFontList[fontId].soundEffects[index] = *(SoundEffect *)value;
            break;
        default: // instrument
            if (index >= gAudioContext.soundFontList[fontId].numInstruments) {
                return -3;
            }
            gAudioContext.soundFontList[fontId].instruments[index] = value;
            break;
    }
    return 0;
}

// Same code as Majora's Mask AudioPlayback_SeqLayerDecayRelease without the comb filter. target: 6 = decay
// (ADSR_STATUS_DECAY), 7 = release.
void AudioPlayback_SeqLayerDecayRelease(SequenceLayer *layer, s32 target) {
    Note *note;
    NoteAttributes *attrs;
    SequenceChannel *channel;
    s32 i;

    if (layer == NO_LAYER) {
        return;
    }
    layer->bit3 = FALSE;
    if (layer->note == NULL) {
        return;
    }
    note = layer->note;
    attrs = &note->playbackState.attributes;

    if (note->playbackState.wantedParentLayer == layer) {
        note->playbackState.wantedParentLayer = NO_LAYER;
    }

    if (note->playbackState.parentLayer != layer) {
        if ((note->playbackState.parentLayer == NO_LAYER) && (note->playbackState.wantedParentLayer == NO_LAYER) &&
            (note->playbackState.prevParentLayer == layer) && (target != 6)) {
            note->playbackState.adsr.fadeOutVel = gAudioContext.audioBufferParameters.updatesPerFrameInv;
            note->playbackState.adsr.action.s.release = TRUE;
        }
        return;
    }

    if (note->playbackState.adsr.action.s.status != 6) {
        attrs->freqScale = layer->noteFreqScale;
        attrs->velocity = layer->noteVelocity;
        attrs->pan = layer->notePan;
        if (layer->channel != NULL) {
            channel = layer->channel;
            if (layer->unk_0A.s.bit_2 == 1) {
                attrs->targetReverbVol = channel->targetReverbVol;
            } else {
                attrs->targetReverbVol = layer->targetReverbVol;
            }
            if (layer->surroundEffectIndex == 0x80) {
                attrs->surroundEffectIndex = channel->surroundEffectIndex;
            } else {
                attrs->surroundEffectIndex = layer->surroundEffectIndex;
            }
            attrs->gain = channel->gain;
            attrs->filter = channel->filter;
            if (channel->seqPlayer->muted && (channel->muteFlags & 8)) { // MUTE_FLAGS_3
                note->sampleState.bitField0.finished = TRUE;
            }
            if (layer->stereoData.asByte == 0) {
                attrs->stereoData = channel->stereoData;
            } else {
                attrs->stereoData = layer->stereoData;
            }
            note->playbackState.priority = channel->someOtherPriority;
        } else {
            attrs->stereoData = layer->stereoData;
            note->playbackState.priority = 1;
        }

        note->playbackState.prevParentLayer = note->playbackState.parentLayer;
        note->playbackState.parentLayer = NO_LAYER;
        if (target == 7) {
            note->playbackState.adsr.fadeOutVel = gAudioContext.audioBufferParameters.updatesPerFrameInv;
            note->playbackState.adsr.action.s.release = TRUE;
            note->playbackState.status = 2;
        } else {
            note->playbackState.status = 1;
            note->playbackState.adsr.action.s.decay = TRUE;
            if (layer->adsr.decayIndex == 0) {
                note->playbackState.adsr.fadeOutVel = gAudioContext.adsrDecayTable[layer->channel->adsr.decayIndex];
            } else {
                note->playbackState.adsr.fadeOutVel = gAudioContext.adsrDecayTable[layer->adsr.decayIndex];
            }
            note->playbackState.adsr.sustain =
                note->playbackState.adsr.current * (f32)(s32)layer->channel->adsr.sustain * 0.00390625f;
        }
    }

    if (target == 6) {
        AudioList_Remove(&note->listItem);
        AudioList_PushFront(&note->listItem.pool->decaying, &note->listItem);
    }
    (void)i;
}

// AudioPlayback_SeqLayerNoteDecay
void AudioPlayback_SeqLayerNoteDecay(SequenceLayer *layer) {
    AudioPlayback_SeqLayerDecayRelease(layer, 6);
}

// AudioPlayback_SeqLayerNoteRelease
void AudioPlayback_SeqLayerNoteRelease(SequenceLayer *layer) {
    AudioPlayback_SeqLayerDecayRelease(layer, 7);
}

// AudioList_InitNoteList
void AudioList_InitNoteList(AudioListItem *list) {
    list->prev = list;
    list->next = list;
    list->u.count = 0;
}

// AudioList_InitNoteLists
void AudioList_InitNoteLists(NotePool *pool) {
    AudioList_InitNoteList(&pool->disabled);
    AudioList_InitNoteList(&pool->decaying);
    AudioList_InitNoteList(&pool->releasing);
    AudioList_InitNoteList(&pool->active);
    pool->disabled.pool = pool;
    pool->decaying.pool = pool;
    pool->releasing.pool = pool;
    pool->active.pool = pool;
}

// AudioList_InitNoteFreeList
void AudioList_InitNoteFreeList(void) {
    s32 i;

    AudioList_InitNoteLists(&gAudioContext.noteFreeLists);
    for (i = 0; i < gAudioContext.numNotes; i++) {
        gAudioContext.notes[i].listItem.u.value = &gAudioContext.notes[i];
        gAudioContext.notes[i].listItem.prev = NULL;
        AudioList_PushBack(&gAudioContext.noteFreeLists.disabled, &gAudioContext.notes[i].listItem);
    }
}

// AudioList_ClearNotePool: returns all four lists' notes to the shared free lists.
void AudioList_ClearNotePool(NotePool *pool) {
    s32 i;
    AudioListItem *source;
    AudioListItem *cur;
    AudioListItem *dest;

    for (i = 0; i < 4; i++) {
        switch (i) {
            case 0:
                source = &pool->disabled;
                dest = &gAudioContext.noteFreeLists.disabled;
                break;
            case 1:
                source = &pool->decaying;
                dest = &gAudioContext.noteFreeLists.decaying;
                break;
            case 2:
                source = &pool->releasing;
                dest = &gAudioContext.noteFreeLists.releasing;
                break;
            case 3:
                source = &pool->active;
                dest = &gAudioContext.noteFreeLists.active;
                break;
        }
        for (;;) {
            cur = source->next;
            if ((cur == source) || (cur == NULL)) {
                break;
            }
            AudioList_Remove(cur);
            AudioList_PushBack(dest, cur);
        }
    }
}

// AudioList_FillNotePool: returns the pool's notes, then takes up to count notes from the free lists.
void AudioList_FillNotePool(NotePool *pool, s32 count) {
    s32 i;
    s32 j;
    Note *note;
    AudioListItem *source;
    AudioListItem *dest;

    AudioList_ClearNotePool(pool);
    for (i = 0, j = 0; j < count; i++) {
        if (i == 4) {
            return;
        }
        switch (i) {
            case 0:
                source = &gAudioContext.noteFreeLists.disabled;
                dest = &pool->disabled;
                break;
            case 1:
                source = &gAudioContext.noteFreeLists.decaying;
                dest = &pool->decaying;
                break;
            case 2:
                source = &gAudioContext.noteFreeLists.releasing;
                dest = &pool->releasing;
                break;
            case 3:
                source = &gAudioContext.noteFreeLists.active;
                dest = &pool->active;
                break;
        }
        while (j < count) {
            note = AudioList_PopBack(source);
            if (note == NULL) {
                break;
            }
            AudioList_PushBack(dest, &note->listItem);
            j++;
        }
    }
}

// AudioList_PushFront
void AudioList_PushFront(AudioListItem *list, AudioListItem *item) {
    // add 'item' to the front of 'list'
    if (item->prev == NULL) {
        item->prev = list;
        item->next = list->next;
        list->next->prev = item;
        list->next = item;
        list->u.count++;
        item->pool = list->pool;
    }
}

// AudioList_Remove
void AudioList_Remove(AudioListItem *item) {
    // remove 'item' from the list it's in, if any
    if (item->prev != NULL) {
        item->prev->next = item->next;
        item->next->prev = item->prev;
        item->prev = NULL;
    }
}

// AudioPlayback_FindNodeWithPrioLessThan
Note *AudioList_FindNodeWithPrioLessThan(AudioListItem *list, s32 limit) {
    AudioListItem *cur = list->next;
    AudioListItem *best;

    if (cur == list) {
        return NULL;
    }
    for (best = cur; cur != list; cur = cur->next) {
        if (((Note *)best->u.value)->playbackState.priority >= ((Note *)cur->u.value)->playbackState.priority) {
            best = cur;
        }
    }
    if (best == NULL) {
        return NULL;
    }
    if (limit <= ((Note *)best->u.value)->playbackState.priority) {
        return NULL;
    }
    return best->u.value;
}

// Same code as Majora's Mask AudioPlayback_NoteInitForLayer, but Stadium 2 sets the synthetic-wave flag for
// instruments 0x80-0xBF without building a synthetic wave.
void AudioPlayback_NoteInitForLayer(Note *note, SequenceLayer *layer) {
    s16 instId;
    SequenceChannel *channel = layer->channel;
    NotePlaybackState *playbackState = &note->playbackState;
    NoteSampleState *sampleState = &note->sampleState;

    playbackState->prevParentLayer = NO_LAYER;
    playbackState->parentLayer = layer;
    playbackState->priority = channel->notePriority;
    layer->notePropertiesNeedInit = TRUE;
    layer->bit3 = TRUE;
    layer->note = note;
    channel->noteUnused = note;
    channel->layerUnused = layer;
    layer->noteVelocity = 0.0f;
    AudioPlayback_NoteInit(note);
    instId = layer->instOrWave;

    if (instId == 0xFF) {
        instId = channel->instOrWave;
    }
    sampleState->tunedSample = layer->tunedSample;

    if ((instId >= 0x80) && (instId < 0xC0)) {
        sampleState->bitField1.isSyntheticWave = TRUE;
    } else {
        sampleState->bitField1.isSyntheticWave = FALSE;
    }

    if (channel->startSamplePos == 1) {
        playbackState->startSamplePos = sampleState->tunedSample->sample->loop->header.start;
    } else {
        playbackState->startSamplePos = channel->startSamplePos;
        if (playbackState->startSamplePos >= sampleState->tunedSample->sample->loop->header.loopEnd) {
            playbackState->startSamplePos = 0;
        }
    }

    playbackState->fontId = channel->fontId;
    playbackState->stereoHeadsetEffects = channel->stereoHeadsetEffects;
    sampleState->bitField1.reverbIndex = channel->reverbIndex & 3;
}

// AudioPlayback_NoteReleaseAndTakeOwnership
void func_8001AFAC(Note *note, SequenceLayer *layer) {
    AudioPlayback_SeqLayerNoteRelease(note->playbackState.parentLayer);
    note->playbackState.wantedParentLayer = layer;
}

// AudioPlayback_NoteReleaseAndTakeOwnership's second half (MM inlines it as AudioPlayback_NoteReleaseAndTakeOwnership
// for a note already decaying)
void AudioPlayback_NoteReleaseAndTakeOwnership(Note *note, SequenceLayer *layer) {
    note->playbackState.wantedParentLayer = layer;
    note->playbackState.priority = layer->channel->notePriority;
    note->playbackState.adsr.fadeOutVel = gAudioContext.audioBufferParameters.updatesPerFrameInv;
    note->playbackState.adsr.action.s.release = TRUE;
}

// AudioPlayback_AllocNoteFromDisabled
Note *AudioPlayback_AllocNoteFromDisabled(NotePool *pool, SequenceLayer *layer) {
    Note *note = AudioList_PopBack(&pool->disabled);

    if (note != NULL) {
        AudioPlayback_NoteInitForLayer(note, layer);
        AudioList_PushFront(&pool->active, &note->listItem);
    }
    return note;
}

// AudioPlayback_AllocNoteFromDecaying
Note *AudioPlayback_AllocNoteFromDecaying(NotePool *pool, SequenceLayer *layer) {
    Note *note = AudioList_FindNodeWithPrioLessThan(&pool->decaying, layer->channel->notePriority);

    if (note != NULL) {
        AudioPlayback_NoteReleaseAndTakeOwnership(note, layer);
        AudioList_PushBack(&pool->releasing, &note->listItem);
    }
    return note;
}

// AudioPlayback_AllocNoteFromActive
Note *AudioPlayback_AllocNoteFromActive(NotePool *pool, SequenceLayer *layer) {
    Note *rNote;
    Note *aNote;
    s32 rPriority;
    s32 aPriority;

    rPriority = aPriority = 0x10;
    rNote = AudioList_FindNodeWithPrioLessThan(&pool->releasing, layer->channel->notePriority);
    if (rNote != NULL) {
        rPriority = rNote->playbackState.priority;
    }
    aNote = AudioList_FindNodeWithPrioLessThan(&pool->active, layer->channel->notePriority);
    if (aNote != NULL) {
        aPriority = aNote->playbackState.priority;
    }
    if ((rNote == NULL) && (aNote == NULL)) {
        return NULL;
    }
    if (aPriority < rPriority) {
        AudioList_Remove(&aNote->listItem);
        func_8001AFAC(aNote, layer);
        AudioList_PushBack(&pool->releasing, &aNote->listItem);
        aNote->playbackState.priority = layer->channel->notePriority;
        return aNote;
    }
    rNote->playbackState.wantedParentLayer = layer;
    rNote->playbackState.priority = layer->channel->notePriority;
    return rNote;
}

// Stadium 2: takes a note from the active list only
Note *func_8001B1A8(NotePool *pool, SequenceLayer *layer) {
    Note *note = AudioList_FindNodeWithPrioLessThan(&pool->active, layer->channel->notePriority);

    if (note != NULL) {
        func_8001AFAC(note, layer);
        AudioList_PushBack(&pool->releasing, &note->listItem);
        note->playbackState.priority = layer->channel->notePriority;
    }
    return note;
}

// Same code as Majora's Mask AudioPlayback_AllocNote (note allocation policies 1, 2, 4, 8).
Note *AudioPlayback_AllocNote(SequenceLayer *layer) {
    Note *note;
    u32 policy = layer->channel->noteAllocPolicy;
    NotePool *chanPool = &layer->channel->notePool;
    NotePool *seqPool = &layer->channel->seqPlayer->notePool;

    if ((policy & 1) && ((note = layer->note) != NULL) && (note->playbackState.prevParentLayer == layer) &&
        (note->playbackState.wantedParentLayer == NO_LAYER)) {
        AudioPlayback_NoteReleaseAndTakeOwnership(note, layer);
        AudioList_Remove(&note->listItem);
        AudioList_PushBack(&note->listItem.pool->releasing, &note->listItem);
        return note;
    }

    if (policy & 2) {
        if (((note = AudioPlayback_AllocNoteFromDisabled(chanPool, layer)) != NULL) || ((note = AudioPlayback_AllocNoteFromDecaying(chanPool, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromActive(chanPool, layer)) != NULL) || ((note = func_8001B1A8(chanPool, layer)) != NULL)) {
            return note;
        }
    } else if (policy & 4) {
        if (((note = AudioPlayback_AllocNoteFromDisabled(chanPool, layer)) != NULL) || ((note = AudioPlayback_AllocNoteFromDisabled(seqPool, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromDecaying(chanPool, layer)) != NULL) || ((note = AudioPlayback_AllocNoteFromDecaying(seqPool, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromActive(chanPool, layer)) != NULL) || ((note = AudioPlayback_AllocNoteFromActive(seqPool, layer)) != NULL) ||
            ((note = func_8001B1A8(chanPool, layer)) != NULL) || ((note = func_8001B1A8(seqPool, layer)) != NULL)) {
            return note;
        }
    } else if (policy & 8) {
        if (((note = AudioPlayback_AllocNoteFromDisabled(&gAudioContext.noteFreeLists, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromDecaying(&gAudioContext.noteFreeLists, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromActive(&gAudioContext.noteFreeLists, layer)) != NULL) ||
            ((note = func_8001B1A8(&gAudioContext.noteFreeLists, layer)) != NULL)) {
            return note;
        }
    } else {
        if (((note = AudioPlayback_AllocNoteFromDisabled(chanPool, layer)) != NULL) || ((note = AudioPlayback_AllocNoteFromDisabled(seqPool, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromDisabled(&gAudioContext.noteFreeLists, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromDecaying(chanPool, layer)) != NULL) || ((note = AudioPlayback_AllocNoteFromDecaying(seqPool, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromDecaying(&gAudioContext.noteFreeLists, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromActive(chanPool, layer)) != NULL) || ((note = AudioPlayback_AllocNoteFromActive(seqPool, layer)) != NULL) ||
            ((note = AudioPlayback_AllocNoteFromActive(&gAudioContext.noteFreeLists, layer)) != NULL) ||
            ((note = func_8001B1A8(chanPool, layer)) != NULL) || ((note = func_8001B1A8(seqPool, layer)) != NULL) ||
            ((note = func_8001B1A8(&gAudioContext.noteFreeLists, layer)) != NULL)) {
            return note;
        }
    }

    layer->bit3 = TRUE;
    return NULL;
}

// Same code as Majora's Mask AudioPlayback_NoteInitAll: every note gets its 480-byte synthesis buffers.
void AudioPlayback_NoteInitAll(void) {
    Note *note;
    s32 i;

    for (i = 0; i < gAudioContext.numNotes; i++) {
        note = &gAudioContext.notes[i];
        note->sampleState = D_8008F1C4;
        note->playbackState.priority = 0;
        note->playbackState.status = 0;
        note->playbackState.parentLayer = NO_LAYER;
        note->playbackState.wantedParentLayer = NO_LAYER;
        note->playbackState.prevParentLayer = NO_LAYER;
        note->playbackState.waveId = 0;
        note->playbackState.attributes.velocity = 0.0f;
        note->playbackState.adsrVolScaleUnused = 0;
        note->playbackState.adsr.action.asByte = 0;
        note->playbackState.vibratoState.active = 0;
        note->playbackState.portamento.cur = 0;
        note->playbackState.portamento.speed = 0;
        note->playbackState.stereoHeadsetEffects = 0;
        note->playbackState.startSamplePos = 0;
        note->synthesisState.synthesisBuffers = AudioHeap_AllocDmaMemory(&gAudioContext.miscPool, sizeof(NoteSynthesisBuffers));
    }
}
