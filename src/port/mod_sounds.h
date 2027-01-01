#ifndef MOD_SOUNDS_H
#define MOD_SOUNDS_H
// The sounds of a mod's Pokémon (docs/MODS.md): its cry, and sounds that go with frames of its clips. They are mixed into what
// the game gives the audio device, like the announcer's lines (announcer_voice.h), and never change the game's own sound.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The game has a Pokémon cry: 1 if a mod's recording of it is played instead. `kind`: Audio_PlayCry's; `delay`: steps of the
// game (30 a second in a battle) until it starts; `volume`: 127 for the loudest
int Port_ModSounds_Cry(int species, int fainting, int kind, int delay, int volume);
void Port_ModSounds_Tick(void); // once for each of these steps
void Audio_StopQueuedCry(void); // (game/src/28D40.c)
void Port_ModSounds_StopCry(void);
// An actor's clip starts at a frame (again, perhaps)
void Port_ModSounds_Start(int side, int species, int clip, int frame);
// Once for each step of an actor: plays what belongs to the frames since the last one
void Port_ModSounds_Step(int side, int species, int clip, int frame);

int Port_ModSounds_Active(void);
void Port_ModSounds_Mix(int16_t* samples, uint32_t frames, int32_t rate);

#ifdef __cplusplus
}

#include <memory>
#include <string>
#include <vector>

namespace Mods {

struct Sound {
    std::vector<int16_t> samples; // mono, kSoundRate a second
};
constexpr int kSoundRate = 32000;
constexpr double kLongestSound = 20; // seconds

// Reads a .wav. Null: it cannot be used, with why in `error`
std::shared_ptr<const Sound> LoadSound(const std::string& path, std::string& error);

struct ClipSound {
    int clip = 0, frame = 0;
    float volume = 1;
    std::shared_ptr<const Sound> sound;
};

struct Sounds {
    std::shared_ptr<const Sound> cry, faint; // null: the basis's
    float volume = 1;                        // of both
    int sendOutFrame = -1, faintFrame = -1;  // of the clip, when the cry starts. -1: when the basis's does
    std::vector<ClipSound> clips;
};
const Sounds* SoundsOf(int species); // null: not a mod's Pokémon (mods.cpp)
bool Loops(int species, int clip);
void StopSounds();

} // namespace Mods
#endif
#endif
