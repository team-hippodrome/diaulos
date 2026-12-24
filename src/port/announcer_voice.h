// The announcer spoken by a speech engine: the lines of mods, and every line of the game if the player wants one voice.
//
// The game asks for a line by its sound id (0x3xxx sound font 5, 0x2xxx font 6; 28D40.c Audio_QueueDeferredSound). A line
// that has saved audio here is mixed into the game's sound output (audio_out.cpp) and the recording stays silent; any
// other line plays as in the original. An engine never speaks during a battle's line: a worker thread makes each line
// once, before it is needed, and keeps it as a .wav in the data folder's announcer/.
//
// Diaulos ships no voice. The engines use what the player has: the operating
// system's own voices, a folder of recordings, or ElevenLabs with the player's key and voice.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The game starts line `sound` at `volume` (0-127). 1: it is spoken here, and the recording must not play.
int Port_AnnouncerVoice_Play(int32_t sound, int32_t volume);
void Port_AnnouncerVoice_Stop(void);
// Samples left of the line being spoken, 0 for none: the game holds its next line until then (func_80019230).
int32_t Port_AnnouncerVoice_SamplesLeft(void);
// Whether a mod gives the line its own words, in place of what the game has under that id.
int Port_AnnouncerVoice_IsModLine(uint32_t id);
// Adds the line being spoken to a stereo buffer of the game's sound output.
int Port_AnnouncerVoice_Active(void);
void Port_AnnouncerVoice_Mix(int16_t* samples, uint32_t frames, int32_t rate);
// The announcer's sound channel's own fade (186C0.c), 0 to 1.
float Port_AnnouncerFade(void);

#ifdef __cplusplus
}

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace Port {

// A line of a mod (mod.json `announcer`), each part by language code ("en", "es", ...; English is the fallback).
struct AnnouncerModLine {
    std::map<std::string, std::string> text;            // what is said, and the subtitle
    std::map<std::string, std::string> say;             // the same spelled for a speech engine, if it needs help
    std::map<std::string, std::filesystem::path> sound; // a recording (.wav). Not used while every line is replaced
};

constexpr uint32_t AnnouncerMoveLine(int number) { return 0x3000 + number - 1; }      // "Pound it!"
constexpr uint32_t AnnouncerSpeciesLine(int number) { return 0x3140 + number - 1; }   // "Oh, it's Bulbasaur!"

// The words for sound id `id` from now on
void SetAnnouncerModLine(uint32_t id, AnnouncerModLine line);
void ClearAnnouncerModLines();
// The mod's text for `id` in `language`, "" for none (the subtitles).
std::string AnnouncerModText(uint32_t id, const std::string& language);

// Reads the settings (gAnnouncer.*) and starts making the lines that are missing. At start and on change.
void ApplyAnnouncerVoice();

enum AnnouncerEngine { kAnnouncerSystem = 0, kAnnouncerFiles = 1, kAnnouncerElevenLabs = 2 };

// The recordings in a folder by sound id: 3158.wav is the line 0x3158 (translation/port.csv, SUBTITLE_ANNOUNCER_3158)
std::map<uint32_t, std::filesystem::path> AnnouncerFiles(const std::filesystem::path& folder);

// The launcher's Listen: the chosen voice says one line. It is made on a thread of its own.
enum AnnouncerTry { kAnnouncerTryNone, kAnnouncerTryBusy, kAnnouncerTryDone, kAnnouncerTryFailed };
void TryAnnouncerVoice(const std::string& language);
AnnouncerTry AnnouncerTryState(std::string* error);

// Making lines ahead of time, from the launcher: the game's (`mods` is null) or those of mods, in the game's language. They
// go on being made after the game starts.
struct AnnouncerCount {
    int ready = 0, total = 0;
    int credits = 0; // what the lines that are not ready cost on ElevenLabs
    int allCredits[2] = {}; // what all of them cost: from their text, and from the recordings (0 when there are none)
};
struct AnnouncerProgress {
    bool running;
    int done, total;
    std::string error; // of the last line that could not be made
};
// The ROM file whose original recordings ElevenLabs can work from, for the lines of `language`; "" for none. It is read in the
// background, once.
enum AnnouncerRecordingsState { kRecordingsNone, kRecordingsLoading, kRecordingsReady };
void SetAnnouncerRecordings(const std::string& language, const std::string& rom);
AnnouncerRecordingsState AnnouncerRecordingsStateNow();
AnnouncerCount CountAnnouncerLines(const std::vector<AnnouncerModLine>* mods, const std::string& language);
void GenerateAnnouncerLines(const std::vector<AnnouncerModLine>* mods, const std::string& language);
void StopAnnouncerLines();
AnnouncerProgress AnnouncerLinesProgress();

// Speaks `text` into the .wav file `out`; "" when done, else why not. Runs on the worker thread.
std::string SpeakWithSystemVoice(const std::string& text, const std::string& language, const std::filesystem::path& out);
// `stop`: no other line would work either (a wrong key, nothing left of the plan, no connection)
std::string SpeakWithElevenLabs(const std::string& text, const std::string& voice, const std::filesystem::path& out, bool& stop);
// The same voice saying what `samples` (mono) say, the way they say it: ElevenLabs' voice changer
std::string ChangeVoiceWithElevenLabs(const std::vector<int16_t>& samples, int rate, const std::string& voice, const std::filesystem::path& out, bool& stop);
std::string ElevenLabsKey();
void SetElevenLabsKey(const std::string& key);

// Words that are no line of the game's (the tech demo, src/tech_demo): their samples (mono, at `rate`) once they are made. The
// first call has them made, in the background; `error` says why they cannot be.
bool SpokenWords(const std::string& text, const std::string& language, int rate, std::vector<int16_t>& out, std::string& error);

} // namespace Port
#endif
