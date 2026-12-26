#include "229E0.h"
#include "269B0.h"


#include "global.h"
#include "audio_functions.h"

// The instrument the GB sound player plays through (font instrument slot set by command 0xE2000700): one custom-source
// sample (codec 4, rendered by Audio_RenderNextBuffer) looping forever, under a flat envelope.
extern Instrument D_800D1910;
extern Sample D_800D1930;
extern AdpcmLoop D_800D1940;
extern EnvelopePoint D_800D1980[2];

/* Fills the instrument D_800D1910 that func_80025E7C installs as instrument 0 of sound font 7 (command 0xE2000700):
 * sample D_800D1930 (codec 4, 0x200 bytes, loop D_800D1940 to 0x10000) at tuning 0.5 with envelope D_800D1980 (32000
 * after 1 tick, then hold). Sound font 7 is used only by sequence 3, which Audio_InitializeBufferMemory starts on sequence
 * player 3 to play the output of the Game Boy-style cry synthesizer (//@src/340C0.c, GbAudio_RenderBuffer, 32000 Hz),
 * which the Pokedex, quiz and Academy use for Pokemon cries (Audio_PlayGbCry). Seen in the Pokemon Lab (hits.tsv). */
void Audio_BuildGbStreamInstrument(void) {
    // PORT: envelopes are read big-endian (ADSR_ENV_DELAY), as in the fonts
    D_800D1980[0].delay = (s16)PORT_BE16(1);
    D_800D1980[0].arg = (s16)PORT_BE16(32000);
    D_800D1980[1].arg = (s16)PORT_BE16(0);
    D_800D1980[1].delay = (s16)PORT_BE16(-1);
    D_800D1910.isRelocated = 1;
    D_800D1910.normalRangeLo = 0;
    D_800D1910.normalRangeHi = 127;
    D_800D1910.adsrDecayIndex = 240;
    D_800D1910.envelope = D_800D1980;
    D_800D1910.normalPitchTunedSample.sample = &D_800D1930;
    D_800D1940.header.loopEnd = 0x10000;
    D_800D1930.codec = CODEC_REVERB;
    D_800D1930.medium = MEDIUM_RAM;
    D_800D1930.unk_bit26 = 1;
    D_800D1910.normalPitchTunedSample.tuning = 0.5f;
    D_800D1930.isRelocated = 1;
    D_800D1940.header.start = 0;
    D_800D1940.header.count = 1;
    D_800D1930.size = 0x200;
    D_800D1930.sampleAddr = NULL;
    D_800D1930.loop = &D_800D1940;
    D_800D1930.book = NULL;
}

void func_80025E7C(void) {
    Audio_BuildGbStreamInstrument();
    AudioThread_QueueCmdPtr(0xE2000700U, &D_800D1910); // PORT: pointer data
}

// The custom sample source (D_80122A28) of codec-4 samples: the next buffer of GB sound, NULL to skip this update or
// (void *)-1 to end the note. PORT: returns the pointer (was s32).
void *Audio_RenderNextBuffer(Sample *sample, s32 samples, s8 initialize, s32 noteIndex) {
    s32 result;
    s16 *buffer;
    if ((s8)D_80090B8C == 0) { return NULL; }
    buffer = D_800D1990[D_80090AC0];
    if (initialize == 1) {
        GbAudio_InitSynth(32000, D_800D198C);
    }
    result = GbAudio_RenderBuffer(buffer, samples);
    D_80090AC0++;
    D_80090AC0 %= 3;
    if ((s8)D_80090B8C == 0) { return NULL; }
    if (result == -1) { return (void *)(intptr_t)-1; }
    return buffer;
}

void Audio_InitializeBufferMemory(void *buffer) {
    uintptr_t aligned = ((uintptr_t)buffer + 0xF) & ~(uintptr_t)0xF; // PORT: was u32, which cut the host pointer
    u32 mask;
    if (!Port_AudioEnabled()) {
        // PORT: the sound engine is gated off, so the audio task never opened the cartridge handle (Rom_InitDevice)
        // that the ROM reads below use; leave D_80090B8C clear and the GB sound player idle (the Quiz calls this).
        return;
    }
    D_800D198C = (void *)aligned;
    D_800D1990[0] = (s16 *)((u8 *)D_800D198C + 0x2380);
    D_800D1990[1] = (s16 *)((u8 *)D_800D1990[0] + 0x2000);
    D_800D1990[2] = (s16 *)((u8 *)D_800D1990[1] + 0x2000);
    GbAudio_InitSynth(32000, D_800D198C);
    AudioThread_QueueCmdS32(0x82030300, 0);
    AudioThread_ScheduleProcessCmds();
    func_80025E7C();
    AudioThread_QueueCmdS8(0x06030000, 0);
    func_80034DD0();
    mask = osSetIntMask(1);
    D_80090B8C = 1;
    osSetIntMask(mask);
}

 void func_8002602C(void) { s32 mask; AudioThread_QueueCmdS32(0x83030000, 0); mask = osSetIntMask(1); D_80090B8C = 0; osSetIntMask(mask); }

/* If arg0 is nonzero and below 0xFC, plays the cry of species arg0 with the Game Boy-style cry synthesizer in //@src/340C0.c
 * (GbAudio_PlayPokemonCry with arg0 - 1 as both arguments). Otherwise does nothing. Audio_PlayCry plays the sampled battle cries instead.
 * Called by Pokedex and minigame fragments: func_88300B48 (//@src/fragments/pokedex/fragment32_1B1330.c),
 * func_88305CA8 (//@src/fragments/pokedex/fragment32_1B6E40.c), func_8840104C
 * (//@src/fragments/pokedex_model_viewer/fragment33_code.c), func_88900F54
 * (//@src/fragments/lab_widget_tree/fragment38_1D5610.c), func_8AB016E4
 * (//@src/fragments/pokemon_quiz/fragment45_2251A0.c) and func_8AF03878
 * (//@src/fragments/earls_pokemon_academy/fragment44_1F1850.c).
 * pj64 (Dec 20 hunt on a382167): hit when a Pokedex entry played its cry, called from func_88305CA8+0x194. */
void Audio_PlayGbCry(u32 arg0) {
    s32 temp_a1;

    if (arg0 != 0) {
        temp_a1 = arg0 - 1;
        if (arg0 < 0xFCU) {
            GbAudio_PlayPokemonCry(temp_a1 & 0xFFFF, temp_a1);
        }
    }
}

 u8 func_80026098(void) { return GbAudio_GetActiveChannelMask(); } // PORT: was void; callers read v0

