// The sound driver's effects (Majora's Mask src/audio/lib/effects.c), Stadium 2's revision.
// PORT: typed with the host structures of game/include/audio_lib.h (the decomp used N64 offsets).
#include "global.h"
#include "audio_lib.h"
#include "audio_functions.h"
#include "../../src/port/DiaulosPort.h" // PORT: Port_SoundPartGainQ15
#include "mod_music.h" // PORT: Port_ModMusic_Gain

// Same code as Majora's Mask AudioScript_SequenceChannelProcessSound (six layers in Stadium 2).
void AudioScript_SequenceChannelProcessSound(SequenceChannel *channel, s32 recalculateVolume, s32 applyBend) {
    s32 i;
    f32 channelVolume;
    f32 chanFreqScale;

    if (channel->changes.s.volume || recalculateVolume) {
        channelVolume = channel->seqPlayer->appliedFadeVolume * (channel->volumeScale * channel->volume);
        if (channel->seqPlayer->muted && (channel->muteFlags & 0x20)) { // MUTE_FLAGS_SOFTEN
            channelVolume = channel->seqPlayer->muteVolumeScale * channelVolume;
        }
        channel->appliedVolume = channelVolume * channelVolume;
    }

    if (channel->changes.s.pan) {
        channel->pan = channel->newPan * channel->panChannelWeight;
    }

    chanFreqScale = channel->freqScale;
    if (applyBend) {
        chanFreqScale *= channel->seqPlayer->bend;
        channel->changes.s.freqScale = TRUE;
    }

    for (i = 0; i < 6; i++) {
        SequenceLayer *layer = channel->layers[i];

        if ((layer != NULL) && layer->enabled && (layer->note != NULL)) {
            // the channel's change bits (freqScale 0x80, volume 0x40, pan 0x20); a note's first update takes them all
            u8 changes = channel->changes.asByte;

            if (layer->notePropertiesNeedInit) {
                changes = D_8008FC20[0]; // 0xE0
                layer->notePropertiesNeedInit = FALSE;
            }
            if (changes & 0x80) { // changes.s.freqScale
                if (layer->unk_0A.s.bit_1 == 0) {
                    layer->noteFreqScale = layer->freqScale;
                } else {
                    layer->noteFreqScale = layer->freqScale * chanFreqScale;
                }
            }
            if ((changes & 0x40) || recalculateVolume) { // changes.s.volume
                if (layer->unk_0A.s.bit_0 == 0) {
                    layer->noteVelocity = layer->velocitySquare;
                } else {
                    layer->noteVelocity = channel->appliedVolume * layer->velocitySquare;
                }
            }
            if (changes & 0x20) { // changes.s.pan
                if (layer->unk_0A.s.bit_8 == 0) {
                    // Stadium 2's own code: the matching decomp stores the layer's pan, as a float, over
                    // noteVelocity (MM sets notePan = pan here)
                    layer->noteVelocity = (f32)(u32)layer->pan;
                } else {
                    layer->notePan = (layer->pan * (0x80 - channel->panChannelWeight) + channel->pan) >> 7;
                }
            }
        }
    }
    channel->changes.asByte = 0;
}

// PORT: the launcher's Music / Sound effects / Voices sliders (plethron stadion_bugfix_ref 137a), as a Q15 gain for
// a sequence player. What each player plays: 0 the songs (title, battle themes); 2 the songs and jingles
// Audio_PlayBattleSfx picks through player 2's IO port (the intro song); 1 the effects (sequence 0); 3 the Pokemon's
// voices synced to their animations (Audio_PlayVoiceCue, per-species cue banks); 4 the announcer and the cries
// (Audio_QueueDeferredSound; Audio_UpdateCommandQueue waits for player 4); 5 the enhancements' menu sounds.
// *changed: the gain differs from the one this player last used.
static s32 Port_SeqPlayerGainQ15(SequencePlayer *seqPlayer, s32 *changed) {
    static const u8 sPart[6] = { PORT_SOUND_MUSIC,  PORT_SOUND_EFFECTS, PORT_SOUND_MUSIC,
                                 PORT_SOUND_VOICES, PORT_SOUND_VOICES,  PORT_SOUND_EFFECTS };
    static s32 sLast[6] = { 32768, 32768, 32768, 32768, 32768, 32768 };
    s32 index = seqPlayer == &gAudioEnhancementSeqPlayer ? AUDIO_SEQ_PLAYER_ENHANCEMENTS
                                                         : seqPlayer - gAudioContext.seqPlayers;
    s32 gain;

    *changed = FALSE;
    if (index < 0 || index >= 6) {
        return 32768;
    }
    gain = Port_SoundPartGainQ15(sPart[index]);
    if (index == 0 && Port_ModMusic_Gain(seqPlayer->fadeVolume)) { // a mod's music file is heard instead
        gain = 0;
    }
    if (gain != sLast[index]) {
        sLast[index] = gain;
        *changed = TRUE;
    }
    return gain;
}

// Same code as Majora's Mask AudioScript_SequencePlayerProcessSound.
void AudioScript_SequencePlayerProcessSound(SequencePlayer *seqPlayer) {
    s32 i;
    s32 gain;
    s32 changed;

    if ((seqPlayer->fadeTimer != 0) && (seqPlayer->skipTicks == 0)) {
        seqPlayer->fadeVolume += seqPlayer->fadeVelocity;
        seqPlayer->recalculateVolume = TRUE;
        if (seqPlayer->fadeVolume > 1.0f) {
            seqPlayer->fadeVolume = 1.0f;
        }
        if (seqPlayer->fadeVolume < 0.0f) {
            seqPlayer->fadeVolume = 0.0f;
        }
        seqPlayer->fadeTimer--;
        if ((seqPlayer->fadeTimer == 0) && (seqPlayer->state == 2)) { // SEQPLAYER_STATE_FADE_OUT
            AudioScript_SequencePlayerDisable(seqPlayer);
            return;
        }
    }

    // PORT: the slider gain scales the fade volume, which AudioScript_SequenceChannelProcessSound squares (amplitude = slider^2, as
    // Master). At 100 % nothing changes. Moving a slider recomputes the channels' volumes.
    gain = Port_SeqPlayerGainQ15(seqPlayer, &changed);
    if (changed) {
        seqPlayer->recalculateVolume = TRUE;
    }
    if (seqPlayer->recalculateVolume) {
        seqPlayer->appliedFadeVolume = seqPlayer->fadeVolumeScale * seqPlayer->fadeVolume;
        if (gain < 32768) {
            seqPlayer->appliedFadeVolume *= gain / 32768.0f;
        }
    }

    for (i = 0; i < 16; i++) {
        if (seqPlayer->channels[i]->enabled == TRUE) {
            AudioScript_SequenceChannelProcessSound(seqPlayer->channels[i], seqPlayer->recalculateVolume, seqPlayer->applyBend);
        }
    }
    seqPlayer->recalculateVolume = FALSE;
}

// Same code as Majora's Mask AudioEffects_GetPortamentoFreqScale.
f32 AudioEffects_UpdatePortamento(Portamento *portamento) {
    u32 loResCur;
    f32 portamentoFreq;

    portamento->cur += portamento->speed;
    loResCur = (portamento->cur >> 8) & 0xFF;
    if (loResCur >= 127) {
        loResCur = 127;
        portamento->mode = 0;
    }
    portamentoFreq = 1.0f + portamento->extent * (D_8008E994[loResCur] - 1.0f);
    return portamentoFreq;
}

// Same code as Majora's Mask AudioEffects_GetVibratoPitchChange.
s16 AudioEffects_GetVibratoPitchChange(VibratoState *vib) {
    s32 index;

    vib->time += (s32)vib->rate;
    index = (vib->time >> 10) & 0x3F;
    return vib->curve[index];
}

// Same code as Majora's Mask AudioEffects_GetVibratoFreqScale.
f32 AudioEffects_UpdateVibrato(VibratoState *vib) {
    static f32 D_80130510 = 0.0f; // unused in MM too
    static s32 D_80130514 = 0;
    f32 pitchChange;
    f32 depth;
    VibratoSubStruct *subVib = vib->vibSubStruct;
    f32 result;

    (void)D_80130510;
    (void)D_80130514;
    if (vib->delay != 0) {
        vib->delay--;
        return 1.0f;
    }

    if (subVib != NULL) {
        if (vib->depthChangeTimer) {
            if (vib->depthChangeTimer == 1) {
                vib->depth = (s32)subVib->vibratoDepthTarget;
            } else {
                vib->depth += ((s32)subVib->vibratoDepthTarget - vib->depth) / (s32)vib->depthChangeTimer;
            }
            vib->depthChangeTimer--;
        } else if (subVib->vibratoDepthTarget != (s32)vib->depth) {
            if ((vib->depthChangeTimer = subVib->vibratoDepthChangeDelay) == 0) {
                vib->depth = (s32)subVib->vibratoDepthTarget;
            }
        }

        if (vib->rateChangeTimer) {
            if (vib->rateChangeTimer == 1) {
                vib->rate = (s32)subVib->vibratoRateTarget;
            } else {
                vib->rate += ((s32)subVib->vibratoRateTarget - vib->rate) / (s32)vib->rateChangeTimer;
            }
            vib->rateChangeTimer--;
        } else if (subVib->vibratoRateTarget != (s32)vib->rate) {
            if ((vib->rateChangeTimer = subVib->vibratoRateChangeDelay) == 0) {
                vib->rate = (s32)subVib->vibratoRateTarget;
            }
        }
    }

    if (vib->depth == 0.0f) {
        return 1.0f;
    }

    pitchChange = AudioEffects_GetVibratoPitchChange(vib);
    depth = vib->depth / 4096.0f;
    result = 65536.0f / (65536.0f + pitchChange * depth);
    return result;
}

// Same code as Majora's Mask AudioEffects_UpdatePortamentoAndVibrato.
void AudioEffects_UpdatePortamentoAndVibrato(Note *note) {
    if (note->playbackState.portamento.mode != 0) {
        note->playbackState.portamentoFreqScale = AudioEffects_UpdatePortamento(&note->playbackState.portamento);
    }
    if (note->playbackState.vibratoState.active) {
        note->playbackState.vibratoFreqScale = AudioEffects_UpdateVibrato(&note->playbackState.vibratoState);
    }
}

// Same code as Majora's Mask AudioEffects_InitVibrato.
void AudioEffects_InitVibrato(Note *note) {
    VibratoState *vib = &note->playbackState.vibratoState;
    VibratoSubStruct *subVib;

    vib->active = TRUE;
    vib->curve = D_8008E778;

    if (note->playbackState.parentLayer->unk_0A.s.useVibrato == 1) {
        vib->vibSubStruct = &note->playbackState.parentLayer->channel->vibrato;
    } else {
        vib->vibSubStruct = &note->playbackState.parentLayer->vibrato;
    }
    subVib = vib->vibSubStruct;

    if ((vib->depthChangeTimer = subVib->vibratoDepthChangeDelay) == 0) {
        vib->depth = (s32)subVib->vibratoDepthTarget;
    } else {
        vib->depth = (s32)subVib->vibratoDepthStart;
    }

    if ((vib->rateChangeTimer = subVib->vibratoRateChangeDelay) == 0) {
        vib->rate = (s32)subVib->vibratoRateTarget;
    } else {
        vib->rate = (s32)subVib->vibratoRateStart;
    }
    note->playbackState.vibratoFreqScale = 1.0f;
    vib->time = 0;
    vib->delay = subVib->vibratoDelay;
}

// Same code as Majora's Mask AudioEffects_InitPortamento.
void AudioEffects_InitPortamento(Note *note) {
    note->playbackState.portamentoFreqScale = 1.0f;
    note->playbackState.portamento = note->playbackState.parentLayer->portamento;
}

// Same code as Majora's Mask AudioEffects_InitAdsr, which also clears the velocity and fade-out rate.
void AudioEffects_InitAdsr(AdsrState *adsr, EnvelopePoint *envelope, s16 *volOut) {
    (void)volOut;
    adsr->action.asByte = 0;
    adsr->delay = 0;
    adsr->envelope = envelope;
    adsr->sustain = 0.0f;
    adsr->current = 0.0f;
    adsr->velocity = 0.0f;
    adsr->fadeOutVel = 0.0f;
}

// Same code as Majora's Mask AudioEffects_UpdateAdsr, with Stadium 2's -4 envelope command (a starting level: the
// "hang" flag is set and the point's value becomes startLevel).
f32 AudioEffects_UpdateAdsr(AdsrState *adsr) {
    u8 status = adsr->action.s.status;

    switch (status) {
        case 0: // ADSR_STATUS_DISABLED
            return 0.0f;

        case 1: // ADSR_STATUS_INITIAL
            if (adsr->action.s.hang) {
                adsr->action.s.status = 5; // ADSR_STATUS_HANG
                break;
            }
            // fallthrough
        case 2: // ADSR_STATUS_START_LOOP
            adsr->envelopeIndex = 0;
            adsr->action.s.status = 3; // ADSR_STATUS_LOOP
            // fallthrough
        retry:
        case 3: // ADSR_STATUS_LOOP
            adsr->delay = ADSR_ENV_DELAY(adsr->envelope, adsr->envelopeIndex);
            switch (adsr->delay) {
                case 0: // ADSR_DISABLE
                    adsr->action.s.status = 0;
                    break;
                case -1: // ADSR_HANG
                    adsr->action.s.status = 5;
                    break;
                case -2: // ADSR_GOTO
                    adsr->envelopeIndex = ADSR_ENV_ARG(adsr->envelope, adsr->envelopeIndex);
                    goto retry;
                case -3: // ADSR_RESTART
                    adsr->action.s.status = 1;
                    break;
                case -4:
                    adsr->startLevel = (f32)ADSR_ENV_ARG(adsr->envelope, adsr->envelopeIndex) / 32767.0f;
                    adsr->action.s.unused = 1;
                    adsr->envelopeIndex++;
                    goto retry;
                default:
                    adsr->delay = (f32)adsr->delay * gAudioContext.audioBufferParameters.updatesPerFrameScaled;
                    if (adsr->delay == 0) {
                        adsr->delay = 1;
                    }
                    adsr->target = (f32)ADSR_ENV_ARG(adsr->envelope, adsr->envelopeIndex) / 32767.0f;
                    adsr->target = adsr->target * adsr->target;
                    adsr->velocity = (adsr->target - adsr->current) / adsr->delay;
                    adsr->action.s.status = 4; // ADSR_STATUS_FADE
                    adsr->envelopeIndex++;
                    break;
            }
            if (adsr->action.s.status != 4) {
                break;
            }
            // fallthrough
        case 4: // ADSR_STATUS_FADE
            adsr->delay--;
            adsr->current += adsr->velocity;
            if (adsr->delay <= 0) {
                adsr->action.s.status = 3;
            }
            break;

        case 6: // ADSR_STATUS_DECAY
        case 7: // ADSR_STATUS_RELEASE
            adsr->current -= adsr->fadeOutVel;
            if ((adsr->sustain != 0.0f) && (status == 6)) {
                if (adsr->current < adsr->sustain) {
                    adsr->current = adsr->sustain;
                    adsr->delay = 128;
                    adsr->action.s.status = 8; // ADSR_STATUS_SUSTAIN
                }
            } else if (adsr->current < 0.00001f) {
                adsr->current = 0.0f;
                adsr->action.s.status = 0;
            }
            break;

        case 8: // ADSR_STATUS_SUSTAIN
            adsr->delay--;
            if (adsr->delay == 0) {
                adsr->action.s.status = 7;
            }
            break;
    }

    if (adsr->action.s.decay) {
        adsr->action.s.status = 6;
        adsr->action.s.decay = FALSE;
    }

    if (adsr->action.s.release) {
        adsr->action.s.status = 7;
        adsr->action.s.release = FALSE;
    }

    if (adsr->current < 0.0f) {
        return 0.0f;
    }
    if (adsr->current > 1.0f) {
        return 1.0f;
    }
    return adsr->current;
}
