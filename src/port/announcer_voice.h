// The announcer spoken by a speech engine: the lines of mods, and every line of the game if the player wants one voice.
//
// The game asks for a line by its sound id (0x3xxx sound font 5, 0x2xxx font 6; 28D40.c Audio_QueueDeferredSound). A line
// that has saved audio here is mixed into the game's sound output (audio_out.cpp) and the recording stays silent; any
// other line plays as in the original. An engine never speaks during a battle's line: a worker thread makes each line
// once, before it is needed, and keeps it as a .wav in the data folder's announcer/.
//
// Diaulos ships no voice. The engines use what the player has: the operating system's own voices, or a UTAU voicebank.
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

// The words for sound id `id` from now on. For a species: 0x3140 + number - 1; for a move: 0x3000 + number - 1.
void SetAnnouncerModLine(uint32_t id, AnnouncerModLine line);
void ClearAnnouncerModLines();
// The mod's text for `id` in `language`, "" for none (the subtitles).
std::string AnnouncerModText(uint32_t id, const std::string& language);

// Reads the settings (gAnnouncer.*) and starts making the lines that are missing. At start and on change.
void ApplyAnnouncerVoice();

enum AnnouncerEngine { kAnnouncerSystem = 0, kAnnouncerUtau = 1 };

// Speaks `text` into the .wav file `out`; "" when done, else why not. Runs on the worker thread.
std::string SpeakWithSystemVoice(const std::string& text, const std::string& language, const std::filesystem::path& out);
std::string SpeakWithUtauVoice(const std::string& text, const std::string& language, const std::filesystem::path& voicebank,
                               const std::filesystem::path& out);
// The languages ("en", "jp") a voicebank can say, none when the folder has no usable one
std::vector<std::string> UtauVoicebankLanguages(const std::filesystem::path& voicebank);

} // namespace Port
#endif
