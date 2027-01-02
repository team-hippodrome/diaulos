#ifndef MOD_MUSIC_H
#define MOD_MUSIC_H
// Music a mod chooses: one of the game's songs by its number, or an .ogg file of its own. A file takes the place of a song of the
// game's: that song runs on, but is not heard, and the file follows its fades and ends with it. So everything that waits for the
// music, fades it or starts the next song works as it does without the mod.
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

// A "music" is 0: none, 1 to MOD_MUSIC_SONGS: the game's song, more: a file (ModMusic::File)
#define MOD_MUSIC_SONGS 97
void Port_ModMusic_Play(int music, int song); // from the start, at once. song: the one a file takes the place of; none: it plays
int Port_ModMusic_Battle(int song);           // (Audio_PlayMusic) a battle begins with this song: the one to start instead

// The game's music player (libaudio), on the audio thread
void Port_ModMusic_Started(int song);
void Port_ModMusic_Stopped(void);
int Port_ModMusic_Gain(float fade); // each update, its volume: 1 if a file is heard instead
int Port_ModMusic_Active(void);
void Port_ModMusic_Mix(int16_t* samples, uint32_t frames, int32_t rate); // adds it to a buffer of 16-bit stereo

#ifdef __cplusplus
}

#include <string>

namespace ModMusic {
// The music of an .ogg file (Vorbis). Throws std::runtime_error if it cannot be played
int File(const std::string& path);
} // namespace ModMusic
#endif
#endif
