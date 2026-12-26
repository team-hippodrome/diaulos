#ifndef AUDIO_LIB_H
#define AUDIO_LIB_H
// Stadium 2's sound driver: Nintendo's N64 sound driver (the SM64 / Ocarina of Time / Majora's Mask line), in the
// revision between OoT and MM that Stadium 2 ships. The driver's own structures, typed for the host (Diaulos).
//
// Names follow the Majora's Mask decomp (include/audio/*.h, include/z64audio.h) because it is the best documented
// revision; layouts are Stadium 2's own, read from its code (the decomp's raw offsets): each field carries its N64
// offset. Where Stadium 2 differs from MM the comment says so. On the host every pointer is 8 bytes, so the host
// offsets differ; nothing may reach these structures by N64 offset.
#include "global.h"

struct Note;
struct SequenceLayer;
struct SequenceChannel;
struct SequencePlayer;
struct Instrument;
struct TunedSample;

// ---- lists (MM include/audio/list.h) ----------------------------------------------------------------------------

typedef struct AudioListItem {
    /* 0x0 */ struct AudioListItem *prev;
    /* 0x4 */ struct AudioListItem *next;
    union {
        /* 0x8 */ void *value; // Note * or SequenceLayer *
        /* 0x8 */ s32 count;
    } u;
    /* 0xC */ struct NotePool *pool;
} AudioListItem; // size = 0x10

typedef struct NotePool {
    /* 0x00 */ AudioListItem disabled;
    /* 0x10 */ AudioListItem decaying;
    /* 0x20 */ AudioListItem releasing;
    /* 0x30 */ AudioListItem active;
} NotePool; // size = 0x40

// ---- envelopes and effects (MM include/audio/effects.h) ---------------------------------------------------------

typedef struct EnvelopePoint {
    /* 0x0 */ s16 delay; // > 0 a delay, else ADSR_DISABLE 0, ADSR_HANG -1, ADSR_GOTO -2, ADSR_RESTART -3
    /* 0x2 */ s16 arg;
} EnvelopePoint; // size = 0x4

// Envelopes stay as the ROM stores them (big-endian): sequence scripts point into their own data for one, and the
// fonts' envelopes are shared the same way. Read the points with these.
#define ADSR_ENV_DELAY(env, i) ((s16)Port_ReadBE16(&(env)[i].delay))
#define ADSR_ENV_ARG(env, i) ((s16)Port_ReadBE16(&(env)[i].arg))

typedef struct AdsrSettings {
    /* 0x0 */ u8 decayIndex;
    /* 0x1 */ u8 sustain;
    /* 0x4 */ EnvelopePoint *envelope;
} AdsrSettings; // size = 0x8

// The bit-field unions that the driver also reads or writes as a whole (asByte: constants, bytes from sequence
// scripts) list their fields in reverse on a little-endian host, so that each field sits on the same bit as on the
// N64 (whose compiler allocates bit-fields from the most significant bit).
typedef struct AdsrState {
    union {
        struct {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            u8 status : 4;
            u8 release : 1;
            u8 decay : 1;
            u8 hang : 1;
            u8 unused : 1;
#else
            /* 0x00 */ u8 unused : 1;
            /* 0x00 */ u8 hang : 1;
            /* 0x00 */ u8 decay : 1;
            /* 0x00 */ u8 release : 1;
            /* 0x00 */ u8 status : 4;
#endif
        } s;
        /* 0x00 */ u8 asByte;
    } action;
    /* 0x01 */ u8 envelopeIndex;
    /* 0x02 */ s16 delay;
    /* 0x04 */ f32 sustain;
    /* 0x08 */ f32 velocity;
    /* 0x0C */ f32 fadeOutVel;
    /* 0x10 */ f32 current;
    /* 0x14 */ f32 target;
    /* 0x18 */ f32 startLevel; // Stadium 2: set by the envelope command -4
    /* 0x1C */ EnvelopePoint *envelope;
} AdsrState; // size = 0x20

typedef struct VibratoSubStruct {
    /* 0x0 */ u16 vibratoRateStart;
    /* 0x2 */ u16 vibratoDepthStart;
    /* 0x4 */ u16 vibratoRateTarget;
    /* 0x6 */ u16 vibratoDepthTarget;
    /* 0x8 */ u16 vibratoRateChangeDelay;
    /* 0xA */ u16 vibratoDepthChangeDelay;
    /* 0xC */ u16 vibratoDelay;
} VibratoSubStruct; // size = 0xE

typedef struct VibratoState {
    /* 0x00 */ VibratoSubStruct *vibSubStruct;
    /* 0x04 */ u32 time;
    /* 0x08 */ s16 *curve;
    /* 0x0C */ f32 depth;
    /* 0x10 */ f32 rate;
    /* 0x14 */ u8 active;
    /* 0x16 */ u16 rateChangeTimer;
    /* 0x18 */ u16 depthChangeTimer;
    /* 0x1A */ u16 delay;
} VibratoState; // size = 0x1C

typedef struct Portamento {
    /* 0x0 */ u8 mode; // bit 0x80: special; the rest an index 0-5
    /* 0x2 */ u16 cur;
    /* 0x4 */ u16 speed;
    /* 0x8 */ f32 extent;
} Portamento; // size = 0xC

// ---- sound fonts (MM include/audio/soundfont.h) -----------------------------------------------------------------
// In the ROM these hold offsets (relocated in place on the N64); the host builds them as host structures when a font
// is loaded (see the font loader in libaudio/load.c). ADPCM books, loop predictor states and sample data stay big-endian: only
// the microcode replacement (src/port/audio_hle.cpp) reads them.

typedef struct AdpcmLoopHeader {
    /* 0x00 */ u32 start;
    /* 0x04 */ u32 loopEnd;
    /* 0x08 */ u32 count;
    /* 0x0C */ u32 sampleEnd;
} AdpcmLoopHeader; // size = 0x10

typedef struct AdpcmLoop {
    /* 0x00 */ AdpcmLoopHeader header;
    /* 0x10 */ s16 predictorState[16]; // only when count != 0; big-endian (read by the microcode)
} AdpcmLoop; // size = 0x30 (or 0x10)

typedef struct AdpcmBookHeader {
    /* 0x0 */ s32 order;
    /* 0x4 */ s32 numPredictors;
} AdpcmBookHeader; // size = 0x8

typedef struct AdpcmBook {
    /* 0x0 */ AdpcmBookHeader header;
    /* 0x8 */ s16 codeBook[1]; // big-endian (read by the microcode)
} AdpcmBook; // size >= 0x8

typedef enum SampleCodec {
    /* 0 */ CODEC_ADPCM,
    /* 1 */ CODEC_S8,
    /* 2 */ CODEC_S16_INMEMORY,
    /* 3 */ CODEC_SMALL_ADPCM,
    /* 4 */ CODEC_REVERB,
    /* 5 */ CODEC_S16,
    /* 6 */ CODEC_UNK6,
    /* 7 */ CODEC_UNK7
} SampleCodec;

typedef enum SampleMedium {
    /* 0 */ MEDIUM_RAM,
    /* 1 */ MEDIUM_UNK,
    /* 2 */ MEDIUM_CART,
    /* 3 */ MEDIUM_DISK_DRIVE,
    /* 5 */ MEDIUM_RAM_UNLOADED = 5
} SampleMedium;

typedef struct Sample {
    /* 0x0 */ u32 unk_0 : 1;
    /* 0x0 */ u32 codec : 3;
    /* 0x0 */ u32 medium : 2;
    /* 0x0 */ u32 unk_bit26 : 1;
    /* 0x0 */ u32 isRelocated : 1;
    /* 0x1 */ u32 size : 24;
    /* 0x4 */ u8 *sampleAddr; // a host pointer for MEDIUM_RAM; a ROM offset (cast) for the cartridge
    /* 0x8 */ AdpcmLoop *loop;
    /* 0xC */ AdpcmBook *book;
} Sample; // size = 0x10

typedef struct TunedSample {
    /* 0x0 */ Sample *sample;
    /* 0x4 */ f32 tuning;
} TunedSample; // size = 0x8

typedef struct Instrument {
    /* 0x00 */ u8 isRelocated;
    /* 0x01 */ u8 normalRangeLo;
    /* 0x02 */ u8 normalRangeHi;
    /* 0x03 */ u8 adsrDecayIndex;
    /* 0x04 */ EnvelopePoint *envelope;
    /* 0x08 */ TunedSample lowPitchTunedSample;
    /* 0x10 */ TunedSample normalPitchTunedSample;
    /* 0x18 */ TunedSample highPitchTunedSample;
} Instrument; // size = 0x20

typedef struct Drum {
    /* 0x0 */ u8 adsrDecayIndex;
    /* 0x1 */ u8 pan;
    /* 0x2 */ u8 isRelocated;
    /* 0x4 */ TunedSample tunedSample;
    /* 0xC */ EnvelopePoint *envelope;
} Drum; // size = 0x10

typedef struct SoundEffect {
    /* 0x0 */ TunedSample tunedSample;
} SoundEffect; // size = 0x8

typedef struct SoundFont {
    /* 0x00 */ u8 numInstruments;
    /* 0x01 */ u8 numDrums;
    /* 0x02 */ u8 sampleBankId1;
    /* 0x03 */ u8 sampleBankId2;
    /* 0x04 */ u16 numSfx;
    /* 0x08 */ Instrument **instruments;
    /* 0x0C */ Drum **drums;
    /* 0x10 */ SoundEffect *soundEffects;
} SoundFont; // size = 0x14

// ---- notes (MM include/audio/playback.h, OoT include/audio.h) ---------------------------------------------------

typedef union StereoData {
    struct {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        u8 strongReverbLeft : 1;
        u8 strongReverbRight : 1;
        u8 strongLeft : 1;
        u8 strongRight : 1;
        u8 type : 2;
        u8 unused : 2;
#else
        /* 0x0 */ u8 unused : 2;
        /* 0x0 */ u8 type : 2;
        /* 0x0 */ u8 strongRight : 1;
        /* 0x0 */ u8 strongLeft : 1;
        /* 0x0 */ u8 strongReverbRight : 1;
        /* 0x0 */ u8 strongReverbLeft : 1;
#endif
    } s;
    /* 0x0 */ u8 asByte;
} StereoData; // size = 0x1

// Stadium 2: MM's NoteAttributes without the comb filter (combFilterSize, combFilterGain, filterBuf)
typedef struct NoteAttributes {
    /* 0x00 */ u8 targetReverbVol;
    /* 0x01 */ u8 gain;
    /* 0x02 */ u8 pan;
    /* 0x03 */ u8 surroundEffectIndex;
    /* 0x04 */ StereoData stereoData;
    /* 0x08 */ f32 freqScale;
    /* 0x0C */ f32 velocity;
    /* 0x10 */ s16 *filter;
} NoteAttributes; // size = 0x14

// Stadium 2 (note + 0x30, OoT's place)
typedef struct NotePlaybackState {
    /* 0x00 */ u8 priority;
    /* 0x01 */ u8 waveId;
    /* 0x02 */ u8 harmonicIndex;
    /* 0x03 */ u8 fontId;
    /* 0x04 */ u8 status;
    /* 0x05 */ u8 stereoHeadsetEffects;
    /* 0x06 */ s16 adsrVolScaleUnused;
    /* 0x08 */ f32 portamentoFreqScale;
    /* 0x0C */ f32 vibratoFreqScale;
    /* 0x10 */ struct SequenceLayer *prevParentLayer;
    /* 0x14 */ struct SequenceLayer *parentLayer;
    /* 0x18 */ struct SequenceLayer *wantedParentLayer;
    /* 0x1C */ NoteAttributes attributes;
    /* 0x30 */ AdsrState adsr;
    /* 0x50 */ Portamento portamento;
    /* 0x5C */ VibratoState vibratoState;
    /* 0x78 */ u8 unk_78[0x4];
    /* 0x7C */ u8 unk_7C; // MM unk_80: copied to the synthesis state's unk_07 when a sample starts
    /* 0x80 */ u32 startSamplePos;
    /* 0x84 */ u8 unk_84[0x1C];
} NotePlaybackState; // size = 0xA0

typedef struct NoteSampleState {
    struct {
        /* 0x00 */ volatile u8 enabled : 1;
        /* 0x00 */ u8 needsInit : 1;
        /* 0x00 */ u8 finished : 1;
        /* 0x00 */ u8 unused : 1;
        /* 0x00 */ u8 strongRight : 1;
        /* 0x00 */ u8 strongLeft : 1;
        /* 0x00 */ u8 strongReverbRight : 1;
        /* 0x00 */ u8 strongReverbLeft : 1;
    } bitField0;
    struct {
        /* 0x01 */ u8 reverbIndex : 3;
        /* 0x01 */ u8 bookOffset : 2;
        /* 0x01 */ u8 isSyntheticWave : 1;
        /* 0x01 */ u8 hasTwoParts : 1;
        /* 0x01 */ u8 useHaasEffect : 1;
    } bitField1;
    /* 0x02 */ u8 gain;
    /* 0x03 */ u8 haasEffectLeftDelaySize;
    /* 0x04 */ u8 haasEffectRightDelaySize;
    /* 0x05 */ u8 targetReverbVol;
    /* 0x06 */ u8 harmonicIndexCurAndPrev;
    /* 0x07 */ u8 combFilterSize;
    /* 0x08 */ u16 targetVolLeft;
    /* 0x0A */ u16 targetVolRight;
    /* 0x0C */ u16 frequencyFixedPoint;
    /* 0x0E */ u16 combFilterGain;
    union {
        /* 0x10 */ TunedSample *tunedSample;
        /* 0x10 */ s16 *waveSampleAddr;
    };
    /* 0x14 */ s16 *filter;
    /* 0x18 */ u8 unk_18;
    /* 0x19 */ u8 surroundEffectIndex;
    /* 0x1A */ u8 unk_1A[0x6];
} NoteSampleState; // size = 0x20

// The note's buffers in the misc pool (480 bytes each, AudioPlayback_NoteInitAll); the RSP keeps its state there.
typedef struct NoteSynthesisBuffers {
    /* 0x000 */ s16 adpcmState[16];
    /* 0x020 */ s16 finalResampleState[16];
    /* 0x040 */ s16 filterState[32];
    /* 0x080 */ s16 unusedState[16];
    /* 0x0A0 */ s16 haasEffectDelayState[32];
    /* 0x0E0 */ s16 combFilterState[128]; // Stadium 2 keeps the surround effect state here (MM surroundEffectState)
} NoteSynthesisBuffers; // size = 0x1E0

// Stadium 2's layout (between OoT and MM)
typedef struct NoteSynthesisState {
    /* 0x00 */ u8 atLoopPoint : 1;
    /* 0x00 */ u8 stopLoop : 1;
    /* 0x01 */ u8 sampleDmaIndex;
    /* 0x02 */ u8 prevHaasEffectLeftDelaySize;
    /* 0x03 */ u8 prevHaasEffectRightDelaySize;
    /* 0x04 */ u8 curReverbVol;
    /* 0x05 */ u8 numParts;
    /* 0x06 */ u8 combFilterNeedsInit;
    /* 0x07 */ u8 unk_07;
    /* 0x08 */ u16 samplePosFrac;
    /* 0x0A */ u16 surroundEffectGain;
    /* 0x0C */ s32 samplePosInt;
    /* 0x10 */ NoteSynthesisBuffers *synthesisBuffers;
    /* 0x14 */ s16 curVolLeft;
    /* 0x16 */ s16 curVolRight;
    /* 0x18 */ u8 unk_18[0x8];
} NoteSynthesisState; // size = 0x20

typedef struct Note {
    /* 0x00 */ AudioListItem listItem;
    /* 0x10 */ NoteSynthesisState synthesisState;
    /* 0x30 */ NotePlaybackState playbackState;
    /* 0xD0 */ NoteSampleState sampleState;
    /* 0xF0 */ u8 unk_F0[0x10];
} Note; // size = 0x100

// "No layer" in a note's layer pointers (the N64 stores -1, NO_LAYER in the decomps)
#define NO_LAYER ((struct SequenceLayer *)(intptr_t)-1)

// ---- sequences (MM include/audio/seqplayer.h) -------------------------------------------------------------------

typedef struct SeqScriptState {
    /* 0x00 */ u8 *pc;
    /* 0x04 */ u8 *stack[4];
    /* 0x14 */ u8 remLoopIters[4];
    /* 0x18 */ u8 depth;
    /* 0x19 */ s8 value;
} SeqScriptState; // size = 0x1C

typedef struct SequencePlayer {
    /* 0x000 */ u8 enabled : 1;
    /* 0x000 */ u8 finished : 1;
    /* 0x000 */ u8 muted : 1;
    /* 0x000 */ u8 seqDmaInProgress : 1;
    /* 0x000 */ u8 fontDmaInProgress : 1;
    /* 0x000 */ u8 recalculateVolume : 1;
    /* 0x000 */ u8 stopScript : 1;
    /* 0x000 */ u8 applyBend : 1;
    /* 0x001 */ u8 state;
    /* 0x002 */ u8 noteAllocPolicy;
    /* 0x003 */ u8 muteFlags;
    /* 0x004 */ u8 seqId;
    /* 0x005 */ u8 defaultFont;
    /* 0x006 */ u8 unk_06[1];
    /* 0x007 */ s8 playerIndex;
    /* 0x008 */ u16 tempo;
    /* 0x00A */ u16 tempoAcc;
    /* 0x00C */ s16 tempoChange;
    /* 0x00E */ s16 transposition;
    /* 0x010 */ u16 delay;
    /* 0x012 */ u16 fadeTimer;
    /* 0x014 */ u16 storedFadeTimer;
    /* 0x016 */ u16 unk_16;
    /* 0x018 */ u8 *seqData;
    /* 0x01C */ f32 fadeVolume;
    /* 0x020 */ f32 fadeVelocity;
    /* 0x024 */ f32 volume;
    /* 0x028 */ f32 muteVolumeScale;
    /* 0x02C */ f32 fadeVolumeScale;
    /* 0x030 */ f32 appliedFadeVolume;
    /* 0x034 */ f32 bend;
    /* 0x038 */ struct SequenceChannel *channels[16];
    /* 0x078 */ SeqScriptState scriptState;
    /* 0x094 */ u8 *shortNoteVelocityTable;
    /* 0x098 */ u8 *shortNoteGateTimeTable;
    /* 0x09C */ NotePool notePool;
    /* 0x0DC */ s32 skipTicks;
    /* 0x0E0 */ u32 scriptCounter;
    /* 0x0E4 */ u8 unk_E4[0x74];
    /* 0x158 */ s8 seqScriptIO[8];
} SequencePlayer; // size = 0x160

// Stadium 2: MM's channel with two more bytes at 0x12 (vibrato at 0x14), six layers and 0x100 bytes in all
typedef struct SequenceChannel {
    /* 0x00 */ u8 enabled : 1;
    /* 0x00 */ u8 finished : 1;
    /* 0x00 */ u8 stopScript : 1;
    /* 0x00 */ u8 muted : 1;
    /* 0x00 */ u8 hasInstrument : 1;
    /* 0x00 */ u8 stereoHeadsetEffects : 1;
    /* 0x00 */ u8 largeNotes : 1;
    /* 0x00 */ u8 unused : 1;
    union {
        struct {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            u8 unused : 5;
            u8 pan : 1;
            u8 volume : 1;
            u8 freqScale : 1;
#else
            /* 0x01 */ u8 freqScale : 1;
            /* 0x01 */ u8 volume : 1;
            /* 0x01 */ u8 pan : 1;
            /* 0x01 */ u8 unused : 5;
#endif
        } s;
        /* 0x01 */ u8 asByte;
    } changes;
    /* 0x02 */ u8 noteAllocPolicy;
    /* 0x03 */ u8 muteFlags;
    /* 0x04 */ u8 targetReverbVol;
    /* 0x05 */ u8 notePriority;
    /* 0x06 */ u8 someOtherPriority;
    /* 0x07 */ u8 fontId;
    /* 0x08 */ u8 reverbIndex;
    /* 0x09 */ u8 bookOffset;
    /* 0x0A */ u8 newPan;
    /* 0x0B */ u8 panChannelWeight;
    /* 0x0C */ u8 gain;
    /* 0x0D */ u8 velocityRandomVariance;
    /* 0x0E */ u8 gateTimeRandomVariance;
    /* 0x0F */ u8 combFilterSize;
    /* 0x10 */ u8 surroundEffectIndex;
    /* 0x11 */ u8 channelIndex;
    /* 0x12 */ u8 unk_12[2];
    /* 0x14 */ VibratoSubStruct vibrato;
    /* 0x22 */ u16 delay;
    /* 0x24 */ u16 combFilterGain;
    /* 0x26 */ u16 unk_26; // MM unk_22: indexes data
    /* 0x28 */ s16 instOrWave;
    /* 0x2A */ s16 transposition;
    /* 0x2C */ f32 volumeScale;
    /* 0x30 */ f32 volume;
    /* 0x34 */ s32 pan;
    /* 0x38 */ f32 appliedVolume;
    /* 0x3C */ f32 freqScale;
    /* 0x40 */ u8 (*dynTable)[][2];
    /* 0x44 */ struct Note *noteUnused;
    /* 0x48 */ struct SequenceLayer *layerUnused;
    /* 0x4C */ struct Instrument *instrument;
    /* 0x50 */ SequencePlayer *seqPlayer;
    /* 0x54 */ struct SequenceLayer *layers[6];
    /* 0x6C */ SeqScriptState scriptState;
    /* 0x88 */ AdsrSettings adsr;
    /* 0x90 */ NotePool notePool;
    /* 0xD0 */ s8 seqScriptIO[8];
    /* 0xD8 */ u8 *sfxState;
    /* 0xDC */ s16 *filter;
    /* 0xE0 */ StereoData stereoData;
    /* 0xE4 */ s32 startSamplePos;
    /* 0xE8 */ s32 unk_E8;
    /* 0xEC */ u8 unk_EC[0x14];
} SequenceChannel; // size = 0x100

typedef struct SequenceLayer {
    /* 0x00 */ u8 enabled : 1;
    /* 0x00 */ u8 finished : 1;
    /* 0x00 */ u8 muted : 1;
    /* 0x00 */ u8 continuousNotes : 1;
    /* 0x00 */ u8 bit3 : 1;
    /* 0x00 */ u8 ignoreDrumPan : 1;
    /* 0x00 */ u8 bit1 : 1;
    /* 0x00 */ u8 notePropertiesNeedInit : 1;
    /* 0x01 */ StereoData stereoData;
    /* 0x02 */ u8 instOrWave;
    /* 0x03 */ u8 gateTime;
    /* 0x04 */ u8 semitone;
    /* 0x05 */ u8 portamentoTargetNote;
    /* 0x06 */ u8 pan;
    /* 0x07 */ u8 notePan;
    /* 0x08 */ u8 surroundEffectIndex;
    /* 0x09 */ u8 targetReverbVol;
    union {
        struct {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            u16 bit_F : 1;
            u16 bit_E : 1;
            u16 bit_D : 1;
            u16 bit_C : 1;
            u16 bit_B : 1;
            u16 bit_A : 1;
            u16 bit_9 : 1;
            u16 bit_8 : 1;
            u16 bit_7 : 1;
            u16 bit_6 : 1;
            u16 bit_5 : 1;
            u16 bit_4 : 1;
            u16 useVibrato : 1;
            u16 bit_2 : 1;
            u16 bit_1 : 1;
            u16 bit_0 : 1;
#else
            /* 0x0A */ u16 bit_0 : 1;
            /* 0x0A */ u16 bit_1 : 1;
            /* 0x0A */ u16 bit_2 : 1;
            /* 0x0A */ u16 useVibrato : 1;
            /* 0x0A */ u16 bit_4 : 1;
            /* 0x0A */ u16 bit_5 : 1;
            /* 0x0A */ u16 bit_6 : 1;
            /* 0x0A */ u16 bit_7 : 1;
            /* 0x0A */ u16 bit_8 : 1;
            /* 0x0A */ u16 bit_9 : 1;
            /* 0x0A */ u16 bit_A : 1;
            /* 0x0A */ u16 bit_B : 1;
            /* 0x0A */ u16 bit_C : 1;
            /* 0x0A */ u16 bit_D : 1;
            /* 0x0A */ u16 bit_E : 1;
            /* 0x0A */ u16 bit_F : 1;
#endif
        } s;
        /* 0x0A */ u16 asByte;
    } unk_0A;
    /* 0x0C */ VibratoSubStruct vibrato;
    /* 0x1A */ s16 delay;
    /* 0x1C */ s16 gateDelay;
    /* 0x1E */ s16 delay2;
    /* 0x20 */ u16 portamentoTime;
    /* 0x22 */ s16 transposition;
    /* 0x24 */ s16 shortNoteDefaultDelay;
    /* 0x26 */ s16 lastDelay;
    /* 0x28 */ AdsrSettings adsr;
    /* 0x30 */ Portamento portamento;
    /* 0x3C */ struct Note *note;
    /* 0x40 */ f32 freqScale;
    /* 0x44 */ f32 bend;
    /* 0x48 */ f32 velocitySquare2;
    /* 0x4C */ f32 velocitySquare;
    /* 0x50 */ f32 noteVelocity;
    /* 0x54 */ f32 noteFreqScale;
    /* 0x58 */ struct Instrument *instrument;
    /* 0x5C */ struct TunedSample *tunedSample;
    /* 0x60 */ SequenceChannel *channel;
    /* 0x64 */ SeqScriptState scriptState;
    /* 0x80 */ AudioListItem listItem;
} SequenceLayer; // size = 0x90

// ---- reverb (MM include/audio/reverb.h) -------------------------------------------------------------------------

typedef struct ReverbSettings {
    /* 0x00 */ u8 downsampleRate;
    /* 0x02 */ u16 delayNumSamples;
    /* 0x04 */ u16 decayRatio;
    /* 0x06 */ u16 subDelay;
    /* 0x08 */ u16 subVolume;
    /* 0x0A */ u16 volume;
    /* 0x0C */ u16 leakRtl;
    /* 0x0E */ u16 leakLtr;
    /* 0x10 */ s8 mixReverbIndex;
    /* 0x12 */ u16 mixReverbStrength;
    /* 0x14 */ s16 lowPassFilterCutoffLeft;
    /* 0x16 */ s16 lowPassFilterCutoffRight;
} ReverbSettings; // size = 0x18

typedef struct ReverbBufferEntry {
    /* 0x00 */ s16 numSamplesAfterDownsampling;
    /* 0x02 */ s16 numSamples;
    /* 0x04 */ s16 *toDownsampleLeft;
    /* 0x08 */ s16 *toDownsampleRight;
    /* 0x0C */ s32 startPos;
    /* 0x10 */ s16 size;
    /* 0x12 */ s16 wrappedSize;
    /* 0x14 */ u16 loadResamplePitch;
    /* 0x16 */ u16 saveResamplePitch;
    /* 0x18 */ u16 saveResampleNumSamples;
} ReverbBufferEntry; // size = 0x1C

typedef struct SynthesisReverb {
    /* 0x000 */ u8 resampleFlags;
    /* 0x001 */ u8 useReverb;
    /* 0x002 */ u8 framesToIgnore;
    /* 0x003 */ u8 curFrame;
    /* 0x004 */ u8 downsampleRate;
    /* 0x005 */ s8 mixReverbIndex;
    /* 0x006 */ u16 delayNumSamples;
    /* 0x008 */ s16 mixReverbStrength;
    /* 0x00A */ s16 volume;
    /* 0x00C */ u16 decayRatio;
    /* 0x00E */ u16 downsamplePitch;
    /* 0x010 */ s16 leakRtl;
    /* 0x012 */ s16 leakLtr;
    /* 0x014 */ u16 subDelay;
    /* 0x016 */ s16 subVolume;
    /* 0x018 */ u8 resampleEffectOn;
    /* 0x019 */ s8 resampleEffectExtraSamples;
    /* 0x01A */ u16 resampleEffectLoadUnk;
    /* 0x01C */ u16 resampleEffectSaveUnk;
    /* 0x01E */ u8 delayNumSamplesAfterDownsampling;
    /* 0x020 */ s32 nextReverbBufPos;
    /* 0x024 */ s32 delayNumSamplesUnk;
    /* 0x028 */ s16 *leftReverbBuf;
    /* 0x02C */ s16 *rightReverbBuf;
    /* 0x030 */ s16 *leftLoadResampleBuf;
    /* 0x034 */ s16 *rightLoadResampleBuf;
    /* 0x038 */ s16 *leftSaveResampleBuf;
    /* 0x03C */ s16 *rightSaveResampleBuf;
    /* 0x040 */ ReverbBufferEntry bufEntry[2][5];
    /* 0x158 */ ReverbBufferEntry subBufEntry[2][5];
    /* 0x270 */ s16 *filterLeft;
    /* 0x274 */ s16 *filterRight;
    /* 0x278 */ s16 *filterLeftInit;
    /* 0x27C */ s16 *filterRightInit;
    /* 0x280 */ s16 *filterLeftState;
    /* 0x284 */ s16 *filterRightState;
    /* 0x288 */ TunedSample tunedSample;
    /* 0x290 */ Sample sample;
    /* 0x2A0 */ AdpcmLoop loop;
} SynthesisReverb; // size = 0x2D0

// ---- heap (MM include/audio/heap.h) -----------------------------------------------------------------------------

typedef struct AudioAllocPool {
    /* 0x0 */ u8 *startAddr;
    /* 0x4 */ u8 *curAddr;
    /* 0x8 */ s32 size;
    /* 0xC */ s32 count;
} AudioAllocPool; // size = 0x10

typedef struct AudioCacheEntry {
    /* 0x0 */ u8 *addr;
    /* 0x4 */ u32 size;
    /* 0x8 */ s16 tableType;
    /* 0xA */ s16 id;
} AudioCacheEntry; // size = 0xC

typedef struct SampleCacheEntry {
    /* 0x00 */ s8 inUse;
    /* 0x01 */ s8 origMedium;
    /* 0x02 */ u8 sampleBankId;
    /* 0x03 */ u8 unk_03[0x5];
    /* 0x08 */ u8 *allocatedAddr;
    /* 0x0C */ void *sampleAddr;
    /* 0x10 */ u32 size;
} SampleCacheEntry; // size = 0x14

// Stadium 2: one entry (MM 128)
typedef struct AudioSampleCache {
    /* 0x00 */ AudioAllocPool pool;
    /* 0x10 */ SampleCacheEntry entries[1];
    /* 0x24 */ s32 numEntries;
} AudioSampleCache; // size = 0x28

typedef struct AudioPersistentCache {
    /* 0x00 */ u32 numEntries;
    /* 0x04 */ AudioAllocPool pool;
    /* 0x14 */ AudioCacheEntry entries[16];
} AudioPersistentCache; // size = 0xD4

typedef struct AudioTemporaryCache {
    /* 0x00 */ u32 nextSide;
    /* 0x04 */ AudioAllocPool pool;
    /* 0x14 */ AudioCacheEntry entries[2];
} AudioTemporaryCache; // size = 0x2C

typedef struct AudioCache {
    /* 0x000 */ AudioPersistentCache persistent;
    /* 0x0D4 */ AudioTemporaryCache temporary;
    /* 0x100 */ u8 unk_100[0x10];
} AudioCache; // size = 0x110

typedef struct AudioCachePoolSplit {
    /* 0x0 */ u32 persistentCommonPoolSize;
    /* 0x4 */ u32 temporaryCommonPoolSize;
} AudioCachePoolSplit; // size = 0x8

typedef struct AudioCommonPoolSplit {
    /* 0x0 */ u32 seqCacheSize;
    /* 0x4 */ u32 fontCacheSize;
    /* 0x8 */ u32 sampleBankCacheSize;
} AudioCommonPoolSplit; // size = 0xC

typedef struct AudioSessionPoolSplit {
    /* 0x0 */ u32 miscPoolSize;
    /* 0x4 */ u32 unkSizes[2];
    /* 0xC */ u32 cachePoolSize;
} AudioSessionPoolSplit; // size = 0x10

typedef struct AudioSpec {
    /* 0x00 */ u32 samplingFrequency;
    /* 0x04 */ u8 unk_04;
    /* 0x05 */ u8 numNotes;
    /* 0x06 */ u8 numSequencePlayers;
    /* 0x07 */ u8 unk_07;
    /* 0x08 */ u8 unk_08;
    /* 0x09 */ u8 numReverbs;
    /* 0x0C */ ReverbSettings *reverbSettings;
    /* 0x10 */ u16 sampleDmaBufSize1;
    /* 0x12 */ u16 sampleDmaBufSize2;
    /* 0x14 */ u16 unk_14;
    /* 0x18 */ u32 persistentSeqCacheSize;
    /* 0x1C */ u32 persistentFontCacheSize;
    /* 0x20 */ u32 persistentSampleBankCacheSize;
    /* 0x24 */ u32 temporarySeqCacheSize;
    /* 0x28 */ u32 temporaryFontCacheSize;
    /* 0x2C */ u32 temporarySampleBankCacheSize;
    /* 0x30 */ s32 persistentSampleCacheSize;
    /* 0x34 */ s32 temporarySampleCacheSize;
} AudioSpec; // size = 0x38

// ---- loading (MM include/audio/load.h) --------------------------------------------------------------------------

typedef struct AudioTableEntry {
    /* 0x00 */ u32 romAddr;
    /* 0x04 */ u32 size;
    /* 0x08 */ s8 medium;
    /* 0x09 */ s8 cachePolicy;
    /* 0x0A */ s16 shortData1;
    /* 0x0C */ s16 shortData2;
    /* 0x0E */ s16 shortData3;
} AudioTableEntry; // size = 0x10

typedef struct AudioTable {
    /* 0x00 */ s16 numEntries;
    /* 0x02 */ s16 unkMediumParam;
    /* 0x04 */ u32 romAddr;
    /* 0x08 */ u8 pad[0x8];
    /* 0x10 */ AudioTableEntry entries[1];
} AudioTable; // size >= 0x20

typedef struct AudioAsyncLoad {
    /* 0x00 */ s8 status;
    /* 0x01 */ s8 delay;
    /* 0x02 */ s8 medium;
    /* 0x04 */ u8 *ramAddr;
    /* 0x08 */ u32 curDevAddr;
    /* 0x0C */ u8 *curRamAddr;
    /* 0x10 */ u32 bytesRemaining;
    /* 0x14 */ u32 chunkSize;
    /* 0x18 */ s32 unkMediumParam;
    /* 0x1C */ u32 retMsg;
    /* 0x20 */ OSMesgQueue *retQueue;
    /* 0x24 */ OSMesgQueue msgQueue;
    /* 0x3C */ OSMesg msg;
    /* 0x40 */ OSIoMesg ioMesg;
} AudioAsyncLoad; // size = 0x58

typedef struct AudioSlowLoad {
    /* 0x00 */ u8 medium;
    /* 0x01 */ u8 seqOrFontId;
    /* 0x02 */ u16 instId;
    /* 0x04 */ s32 unkMediumParam;
    /* 0x08 */ u32 curDevAddr;
    /* 0x0C */ u8 *curRamAddr;
    /* 0x10 */ u8 *ramAddr;
    /* 0x14 */ s32 status;
    /* 0x18 */ s32 bytesRemaining;
    /* 0x1C */ s8 *isDone;
    /* 0x20 */ Sample sample;
    /* 0x30 */ OSMesgQueue msgQueue;
    /* 0x48 */ OSMesg msg;
    /* 0x4C */ OSIoMesg ioMesg;
} AudioSlowLoad; // size = 0x64

typedef struct SampleDma {
    /* 0x00 */ u8 *ramAddr;
    /* 0x04 */ u32 devAddr;
    /* 0x08 */ u16 sizeUnused;
    /* 0x0A */ u16 size;
    /* 0x0C */ u8 unused;
    /* 0x0D */ u8 reuseIndex;
    /* 0x0E */ u8 ttl;
} SampleDma; // size = 0x10

typedef struct AudioPreloadReq {
    /* 0x00 */ u32 endAndMediumKey;
    /* 0x04 */ Sample *sample;
    /* 0x08 */ u8 *ramAddr;
    /* 0x0C */ u32 encodedInfo;
    /* 0x10 */ s32 isFree;
} AudioPreloadReq; // size = 0x14

// Base addresses are host pointers (or ROM offsets for samples still in the cart), so they are pointer-sized
typedef struct SampleBankRelocInfo {
    s32 sampleBankId1;
    s32 sampleBankId2;
    uintptr_t baseAddr1;
    uintptr_t baseAddr2;
    u32 medium1;
    u32 medium2;
} SampleBankRelocInfo;

typedef struct AudioFrameDmaReq {
    u32 devAddr;
    u8 *ramAddr;
    u32 size;
    s32 medium;
} AudioFrameDmaReq;

typedef struct AudioHeapInitSizes {
    /* 0x0 */ s32 heapSize;
    /* 0x4 */ s32 initPoolSize;
    /* 0x8 */ s32 permanentPoolSize;
} AudioHeapInitSizes; // size = 0xC

#ifndef ALIGN16
#define ALIGN16(val) (((val) + 0xF) & ~0xF)
#endif
#ifndef ALIGN256
#define ALIGN256(val) (((val) + 0xFF) & ~0xFF)
#endif

// ---- thread (MM include/z64audio.h) -----------------------------------------------------------------------------

typedef struct AudioBufferParameters {
    /* 0x00 */ s16 specUnk4;
    /* 0x02 */ u16 samplingFrequency;
    /* 0x04 */ u16 aiSamplingFrequency;
    /* 0x06 */ s16 samplesPerFrameTarget;
    /* 0x08 */ s16 maxAiBufferLength;
    /* 0x0A */ s16 minAiBufferLength;
    /* 0x0C */ s16 updatesPerFrame;
    /* 0x0E */ s16 samplesPerUpdate;
    /* 0x10 */ s16 samplesPerUpdateMax;
    /* 0x12 */ s16 samplesPerUpdateMin;
    /* 0x14 */ s16 numSequencePlayers;
    /* 0x18 */ f32 resampleRate;
    /* 0x1C */ f32 updatesPerFrameInv;
    /* 0x20 */ f32 updatesPerFrameInvScaled;
    /* 0x24 */ f32 updatesPerFrameScaled;
} AudioBufferParameters; // size = 0x28

typedef struct AudioTask {
    /* 0x00 */ OSTask task;
    /* 0x40 */ OSMesgQueue *msgQueue;
    /* 0x44 */ void *unk_44;
    /* 0x48 */ u8 unk_48[0x8];
} AudioTask; // size = 0x50

// Audio thread commands (MM AudioCmd): opcode, three argument bytes, a data word
typedef struct AudioCmd {
    union {
        u32 opArgs;
        // The game builds opArgs as (op << 24) | (arg0 << 16) | (arg1 << 8) | arg2, so on a little-endian host the
        // bytes are stored in reverse order
        struct {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            u8 arg2;
            u8 arg1;
            u8 arg0;
            u8 op;
#else
            /* 0x0 */ u8 op;
            /* 0x1 */ u8 arg0;
            /* 0x2 */ u8 arg1;
            /* 0x3 */ u8 arg2;
#endif
        };
    };
    union {
        /* 0x4 */ void *asPtr;
        /* 0x4 */ f32 asFloat;
        /* 0x4 */ s32 asInt;
        /* 0x4 */ u16 asUShort;
        /* 0x4 */ s8 asSbyte;
        /* 0x4 */ u8 asUbyte;
        /* 0x4 */ u32 asUInt;
    };
} AudioCmd; // size = 0x8

// gAudioContext (D_8011BE90). Stadium 2's layout: MM's with three reverbs, 32 async loads, 32-entry external and
// preload message buffers, one-entry sample caches, load status tables of 100/100/140, 64 layers, and a sixth
// sequence player with its own channel (the driver's sound effect player) after the free lists.
typedef struct AudioContext {
    /* 0x0000 */ s8 unk_0000;
    /* 0x0001 */ s8 numSynthesisReverbs;
    /* 0x0002 */ u16 unk_2;
    /* 0x0004 */ u16 unk_4;
    /* 0x0006 */ u8 unk_0006[0xA];
    /* 0x0010 */ s16 *adpcmCodeBook;
    /* 0x0014 */ NoteSampleState *sampleStateList;
    /* 0x0018 */ SynthesisReverb synthesisReverbs[3];
    /* 0x0888 */ u8 unk_0888[0x30];
    /* 0x08B8 */ Sample *usedSamples[128];
    /* 0x0AB8 */ AudioPreloadReq preloadSampleStack[128];
    /* 0x14B8 */ s32 numUsedSamples;
    /* 0x14BC */ s32 preloadSampleStackTop;
    /* 0x14C0 */ AudioAsyncLoad asyncLoads[32];
    /* 0x1FC0 */ OSMesgQueue asyncLoadUnkMediumQueue;
    /* 0x1FD8 */ u8 unk_1FD8[0x40];
    /* 0x2018 */ u8 unk_2018[0x40];
    /* 0x2058 */ AudioAsyncLoad *curUnkMediumLoad;
    /* 0x205C */ u32 slowLoadPos;
    /* 0x2060 */ AudioSlowLoad slowLoads[2];
    /* 0x2128 */ OSPiHandle *cartHandle;
    /* 0x212C */ OSPiHandle *driveHandle;
    /* 0x2130 */ OSMesgQueue externalLoadQueue;
    /* 0x2148 */ OSMesg externalLoadMesgBuf[0x20];
    /* 0x21C8 */ OSMesgQueue preloadSampleQueue;
    /* 0x21E0 */ OSMesg preloadSampleMesgBuf[0x20];
    /* 0x2260 */ OSMesgQueue curAudioFrameDmaQueue;
    /* 0x2278 */ OSMesg curAudioFrameDmaMesgBuf[0x40];
    /* 0x2378 */ OSIoMesg curAudioFrameDmaIoMesgBuf[0x40];
    /* 0x2978 */ OSMesgQueue syncDmaQueue;
    /* 0x2990 */ OSMesg syncDmaMesg;
    /* 0x2994 */ OSIoMesg syncDmaIoMesg;
    /* 0x29AC */ SampleDma *sampleDmas;
    /* 0x29B0 */ u32 sampleDmaCount;
    /* 0x29B4 */ u32 sampleDmaListSize1;
    /* 0x29B8 */ s32 unused29B8;
    /* 0x29BC */ u8 sampleDmaReuseQueue1[0x100];
    /* 0x2ABC */ u8 sampleDmaReuseQueue2[0x100];
    /* 0x2BBC */ u8 sampleDmaReuseQueue1RdPos;
    /* 0x2BBD */ u8 sampleDmaReuseQueue2RdPos;
    /* 0x2BBE */ u8 sampleDmaReuseQueue1WrPos;
    /* 0x2BBF */ u8 sampleDmaReuseQueue2WrPos;
    /* 0x2BC0 */ AudioTable *sequenceTable;
    /* 0x2BC4 */ AudioTable *soundFontTable;
    /* 0x2BC8 */ AudioTable *sampleBankTable;
    /* 0x2BCC */ u8 unk_2BCC[0x4];
    /* 0x2BD0 */ u8 *sequenceFontTable;
    /* 0x2BD4 */ u16 numSequences;
    /* 0x2BD8 */ SoundFont *soundFontList;
    /* 0x2BDC */ AudioBufferParameters audioBufferParameters;
    /* 0x2C04 */ f32 unk_2C04;
    /* 0x2C08 */ s32 sampleDmaBufSize1;
    /* 0x2C0C */ s32 sampleDmaBufSize2;
    /* 0x2C10 */ u8 unk_2C10[0x10];
    /* 0x2C20 */ s32 sampleDmaBufSize;
    /* 0x2C24 */ s32 maxAudioCmds;
    /* 0x2C28 */ s32 numNotes;
    /* 0x2C2C */ s16 maxTempo;
    /* 0x2C2E */ s8 soundMode;
    /* 0x2C30 */ s32 totalTaskCount;
    /* 0x2C34 */ s32 curAudioFrameDmaCount;
    /* 0x2C38 */ s32 rspTaskIndex;
    /* 0x2C3C */ s32 curAiBufferIndex;
    /* 0x2C40 */ Acmd *abiCmdBufs[2];
    /* 0x2C48 */ Acmd *curAbiCmdBuf;
    /* 0x2C4C */ AudioTask *curTask;
    /* 0x2C50 */ AudioTask rspTask[2];
    /* 0x2CF0 */ f32 unk_2CF0;
    /* 0x2CF4 */ s32 refreshRate;
    /* 0x2CF8 */ s16 *aiBuffers[3];
    /* 0x2D04 */ s16 numSamplesPerFrame[3];
    /* 0x2D0C */ u32 audioRandom;
    /* 0x2D10 */ s32 audioErrorFlags;
    /* 0x2D14 */ volatile u32 resetTimer;
    /* 0x2D18 */ u32 (*customSeqFunctions[4])(s8 value, SequenceChannel *channel);
    /* 0x2D28 */ s8 unk_2D28;
    /* 0x2D2C */ s32 numAbiCmdsMax;
    /* 0x2D30 */ AudioAllocPool sessionPool;
    /* 0x2D40 */ AudioAllocPool externalPool;
    /* 0x2D50 */ AudioAllocPool initPool;
    /* 0x2D60 */ AudioAllocPool miscPool;
    /* 0x2D70 */ u8 unk_2D70[0x20];
    /* 0x2D90 */ AudioAllocPool cachePool;
    /* 0x2DA0 */ AudioAllocPool persistentCommonPool;
    /* 0x2DB0 */ AudioAllocPool temporaryCommonPool;
    /* 0x2DC0 */ AudioCache seqCache;
    /* 0x2ED0 */ AudioCache fontCache;
    /* 0x2FE0 */ AudioCache sampleBankCache;
    /* 0x30F0 */ AudioAllocPool permanentPool;
    /* 0x3100 */ AudioCacheEntry permanentEntries[32];
    /* 0x3280 */ AudioSampleCache persistentSampleCache;
    /* 0x32A8 */ AudioSampleCache temporarySampleCache;
    /* 0x32D0 */ AudioSessionPoolSplit sessionPoolSplit;
    /* 0x32E0 */ AudioCachePoolSplit cachePoolSplit;
    /* 0x32E8 */ AudioCommonPoolSplit persistentCommonPoolSplit;
    /* 0x32F4 */ AudioCommonPoolSplit temporaryCommonPoolSplit;
    /* 0x3300 */ u8 sampleFontLoadStatus[100];
    /* 0x3364 */ u8 fontLoadStatus[100];
    /* 0x33C8 */ u8 seqLoadStatus[140];
    /* 0x3454 */ volatile u8 resetStatus;
    /* 0x3455 */ u8 specId;
    /* 0x3458 */ s32 audioResetFadeOutFramesLeft;
    /* 0x345C */ f32 *adsrDecayTable;
    /* 0x3460 */ u8 *audioHeap;
    /* 0x3464 */ u32 audioHeapSize;
    /* 0x3468 */ Note *notes;
    /* 0x346C */ SequencePlayer seqPlayers[5];
    /* 0x3B4C */ SequenceLayer sequenceLayers[64];
    /* 0x5F4C */ SequenceChannel sequenceChannelNone;
    /* 0x604C */ SequencePlayer *seqPlayerPtrs[5];
    /* 0x6060 */ s32 sampleStateOffset;
    /* 0x6064 */ AudioListItem layerFreeList;
    /* 0x6074 */ NotePool noteFreeLists;
    /* 0x60B4 */ SequencePlayer sfxSeqPlayer;
    /* 0x6214 */ SequenceChannel sfxChannel;
    /* 0x6314 */ u8 threadCmdWritePos;
    /* 0x6315 */ u8 threadCmdReadPos;
    /* 0x6316 */ u8 threadCmdQueueFinished;
    /* 0x6318 */ u16 threadCmdChannelMask[6];
    /* 0x6324 */ OSMesgQueue *audioResetQueueP;
    /* 0x6328 */ OSMesgQueue *taskStartQueueP;
    /* 0x632C */ OSMesgQueue *threadCmdProcQueueP;
    /* 0x6330 */ OSMesgQueue taskStartQueue;
    /* 0x6348 */ OSMesgQueue threadCmdProcQueue;
    /* 0x6360 */ OSMesgQueue audioResetQueue;
    /* 0x6378 */ OSMesg taskStartMsgs[1];
    /* 0x637C */ OSMesg audioResetMesgs[1];
    /* 0x6380 */ OSMesg threadCmdProcMsgBuf[4];
    /* 0x6390 */ AudioCmd threadCmdBuf[0x100];
} AudioContext; // size = 0x6B90

extern AudioContext gAudioContext;

// PORT: the game's five sequence players (0 and 2 music, 1 effects, 3 voices, 4 announcer and cries) plus one the
// port's enhancements play their menu sounds on, so those sounds never reload player 1 while a move's sound sequence
// plays there (Audio_PlayEnhancementMenuSound). It lives outside gAudioContext, whose layout the data lifter maps from
// the N64's, so the driver reaches every player through AUDIO_SEQ_PLAYER(index), and numSequencePlayers counts it.
#define AUDIO_NUM_GAME_SEQ_PLAYERS 5
#define AUDIO_SEQ_PLAYER_ENHANCEMENTS 5
extern SequencePlayer gAudioEnhancementSeqPlayer;
#define AUDIO_SEQ_PLAYER(index)                                                         \
    ((index) == AUDIO_SEQ_PLAYER_ENHANCEMENTS ? &gAudioEnhancementSeqPlayer : &gAudioContext.seqPlayers[index])

#endif
