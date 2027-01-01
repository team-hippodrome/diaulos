// Plays the sounds of a mod's Pokémon (mod_sounds.h). PORT_TRACE_MOD_SOUNDS=1 logs each one.
#include "mod_sounds.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>

#include "announcer_voice.h"
#include "sound_settings.h"

namespace Mods {

std::shared_ptr<const Sound> LoadSound(const std::string& path, std::string& error) {
    SDL_AudioSpec spec;
    Uint8 *data = nullptr, *mono = nullptr;
    Uint32 size = 0;
    int monoSize = 0;
    if (!SDL_LoadWAV(path.c_str(), &spec, &data, &size)) {
        error = path + " cannot be read as a .wav: " + SDL_GetError();
        return nullptr;
    }
    const double seconds = spec.freq > 0 && SDL_AUDIO_FRAMESIZE(spec) > 0 ? size / (double)SDL_AUDIO_FRAMESIZE(spec) / spec.freq : 0;
    const SDL_AudioSpec want = { SDL_AUDIO_S16, 1, kSoundRate };
    std::shared_ptr<Sound> sound;
    if (!(seconds > 0) || seconds > kLongestSound) {
        error = path + (seconds > 0 ? " is longer than " + std::to_string((int)kLongestSound) + " seconds" : " is empty");
    } else if (!SDL_ConvertAudioSamples(&spec, data, (int)size, &want, &mono, &monoSize)) {
        error = path + " cannot be used: " + SDL_GetError();
    } else {
        sound = std::make_shared<Sound>();
        sound->samples.assign((const int16_t*)mono, (const int16_t*)mono + monoSize / 2);
    }
    SDL_free(mono);
    SDL_free(data);
    return sound;
}

} // namespace Mods

namespace {

struct Voice {
    std::shared_ptr<const Mods::Sound> sound;
    float gain = 1;
    bool cry = false;
    double position = 0; // in its samples
};
constexpr size_t kVoices = 16;

std::mutex gLock;
std::vector<Voice> gVoices;
std::atomic<int> gActive{ 0 };

struct Shown { // what an actor was seen in last
    int species = 0, clip = -1, frame = -1;
};
// (the game's thread only)
Shown gShown[2];
Voice gQueued; // a cry that waits
int gWait = 0;

void Play(Voice voice) {
    std::lock_guard<std::mutex> lock(gLock);
    if (gVoices.size() >= kVoices) gVoices.erase(gVoices.begin());
    gVoices.push_back(std::move(voice));
    gActive = (int)gVoices.size();
}

template <class Which> void Stop(Which which) {
    std::lock_guard<std::mutex> lock(gLock);
    gVoices.erase(std::remove_if(gVoices.begin(), gVoices.end(), which), gVoices.end());
    gActive = (int)gVoices.size();
}

bool Trace() {
    static const bool on = getenv("PORT_TRACE_MOD_SOUNDS") != nullptr;
    return on;
}

// The sounds of a clip's frames after `from`, up to `to`
void PlayBetween(const Mods::Sounds& sounds, int side, int clip, int from, int to) {
    for (const Mods::ClipSound& s : sounds.clips) {
        if (s.clip != clip || s.frame <= from || s.frame > to) continue;
        if (Trace()) fprintf(stderr, "[mod-sounds] side %d, clip %d: the sound of frame %d, at frame %d\n", side, clip, s.frame, to);
        Play({ s.sound, s.volume });
    }
}

} // namespace

void Mods::StopSounds() {
    Stop([](const Voice&) { return true; });
    gShown[0] = gShown[1] = {};
    gQueued = {};
}

extern "C" {

int Port_ModSounds_Cry(int species, int fainting, int kind, int delay, int volume) {
    const Mods::Sounds* sounds = Mods::SoundsOf(species);
    if (sounds == nullptr || sounds->cry == nullptr) return 0;
    const auto& sound = fainting && sounds->faint != nullptr ? sounds->faint : sounds->cry;
    constexpr int kSendOut = 4, kShown = 2; // (both with the send-out's clip)
    if ((kind == kSendOut || kind == kShown) && sounds->sendOutFrame >= 0) delay = sounds->sendOutFrame;
    if (fainting && sounds->faintFrame >= 0) delay = sounds->faintFrame;
    const float gain = sounds->volume * std::clamp(volume, 0, 127) / 127.0f;
    if (Trace()) fprintf(stderr, "[mod-sounds] the cry of %d%s, in %d steps, volume %d\n", species, fainting ? " fainting" : "", delay, volume);
    Port_ModSounds_StopCry();
    gQueued = { sound, gain, true };
    gWait = delay;
    return 1;
}

void Port_ModSounds_Tick(void) {
    if (gQueued.sound == nullptr || gWait-- > 0) return;
    Play(std::move(gQueued));
    gQueued = {};
}

void Port_ModSounds_StopCry(void) {
    gQueued = {};
    Stop([](const Voice& v) { return v.cry; });
}

void Port_ModSounds_Start(int side, int species, int clip, int frame) {
    if (side < 0 || side > 1) return;
    gShown[side] = { species, clip, frame - 1 };
}

void Port_ModSounds_Step(int side, int species, int clip, int frame) {
    if (side < 0 || side > 1) return;
    Shown& last = gShown[side];
    const Mods::Sounds* sounds = Mods::SoundsOf(species);
    if (sounds != nullptr && !sounds->clips.empty()) {
        if (last.species != species || last.clip != clip) {
            PlayBetween(*sounds, side, clip, frame - 1, frame);
        } else if (frame >= last.frame) {
            PlayBetween(*sounds, side, clip, last.frame, frame);
        } else if (Mods::Loops(species, clip)) { // round again
            PlayBetween(*sounds, side, clip, last.frame, 0x7FFF);
            PlayBetween(*sounds, side, clip, -1, frame);
        }
    }
    last = { species, clip, frame };
}

int Port_ModSounds_Active(void) {
    return gActive.load() > 0;
}

void Port_ModSounds_Mix(int16_t* samples, uint32_t frames, int32_t rate) {
    if (rate <= 0) return;
    const double step = (double)Mods::kSoundRate / rate;
    const float part = Port_AnnouncerFade() * Port_SoundPartGainQ15(PORT_SOUND_VOICES) / 32768.0f; // (the cries' channel)
    std::lock_guard<std::mutex> lock(gLock);
    for (Voice& v : gVoices) {
        const std::vector<int16_t>& from = v.sound->samples;
        for (uint32_t i = 0; i < frames; i++, v.position += step) {
            const size_t at = (size_t)v.position;
            if (at >= from.size()) break;
            const float t = (float)(v.position - (double)at), next = at + 1 < from.size() ? from[at + 1] : 0;
            const int value = (int)std::lround((from[at] + (next - from[at]) * t) * v.gain * part);
            for (int side = 0; side < 2; side++) samples[i * 2 + side] = (int16_t)std::clamp(samples[i * 2 + side] + value, -32768, 32767);
        }
    }
    gVoices.erase(std::remove_if(gVoices.begin(), gVoices.end(), [](const Voice& v) { return v.position >= (double)v.sound->samples.size(); }), gVoices.end());
    gActive = (int)gVoices.size();
}

} // extern "C"
