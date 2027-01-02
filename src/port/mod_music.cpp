// Plays the music of mods (mod_music.h). PORT_TRACE_MOD_MUSIC=1 logs what starts and stops.
#include "mod_music.h"

#include <SDL3/SDL.h>
#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <vector>

#include "sound_settings.h"

// (game/src/229E0.c)
extern "C" void Audio_PlayMusicImmediate(uint32_t song);
extern "C" void Audio_FadeOutMusic(int32_t frames);
extern "C" float Audio_GetBgmVolume(int32_t song);
extern "C" int Port_ModCup_Music(void); // mod_cups.h

namespace {

constexpr float kLevel = 0.4f; // brings a recording of usual loudness (-18 to -14 LUFS) near the game's songs
constexpr int kBuffersUntilQuiet = 4; // without an update of the music player, which is paused then

// A file being played
struct Player {
    std::string name, bytes;
    stb_vorbis* vorbis = nullptr;
    SDL_AudioStream* stream = nullptr; // brings it to the game's rate
    int rate = 0, outRate = 0;

    explicit Player(const std::string& path) : name(path) {
        std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        int error = 0;
        vorbis = stb_vorbis_open_memory((const unsigned char*)bytes.data(), (int)bytes.size(), &error, nullptr);
        if (vorbis == nullptr) throw std::runtime_error("the music \"" + std::filesystem::u8path(path).filename().string() + "\" is not there or not an .ogg file with Vorbis sound");
        rate = (int)stb_vorbis_get_info(vorbis).sample_rate;
    }
    ~Player() {
        if (stream != nullptr) SDL_DestroyAudioStream(stream);
        stb_vorbis_close(vorbis);
    }
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    // The next frames, from the start again after the end
    void Read(int16_t* out, int frames, int want) {
        if (stream == nullptr || want != outRate) {
            if (stream != nullptr) SDL_DestroyAudioStream(stream);
            const SDL_AudioSpec from = { SDL_AUDIO_S16, 2, rate }, to = { SDL_AUDIO_S16, 2, want };
            stream = SDL_CreateAudioStream(&from, &to);
            outRate = want;
        }
        const int bytesWanted = frames * 4;
        bool again = false;
        while (stream != nullptr && SDL_GetAudioStreamAvailable(stream) < bytesWanted) {
            int16_t chunk[2048 * 2];
            const int got = stb_vorbis_get_samples_short_interleaved(vorbis, 2, chunk, 2048 * 2);
            if (got > 0) {
                SDL_PutAudioStreamData(stream, chunk, got * 4);
                again = false;
            } else if (again) { // (nothing at the start either)
                break;
            } else {
                stb_vorbis_seek_start(vorbis);
                again = true;
            }
        }
        const int read = stream != nullptr ? SDL_GetAudioStreamData(stream, out, bytesWanted) : 0;
        std::fill((uint8_t*)out + std::max(read, 0), (uint8_t*)out + bytesWanted, (uint8_t)0);
    }
};

std::vector<std::string> gFiles; // the game's thread only

std::mutex gLock;
std::unique_ptr<Player> gNext; // waits for the song whose place it takes
int gNextSong = 0;
std::unique_ptr<Player> gPlayer;
float gSongVolume = 1; // the game's, for the song whose place it has: its fades go from that to 0
float gGain = 0, gLastGain = 0; // now, and at the end of the last buffer
int gSinceUpdate = 0;
std::atomic<bool> gActive{ false };

bool Trace() {
    static const bool on = getenv("PORT_TRACE_MOD_MUSIC") != nullptr;
    return on;
}

// The file plays once the game's song `song` starts
void TakePlaceOf(int song, const std::string& path) {
    std::unique_ptr<Player> player;
    try {
        player = std::make_unique<Player>(path);
    } catch (const std::exception& e) { // (it was there when the mod was read)
        fprintf(stderr, "[mod-music] %s\n", e.what());
    }
    std::lock_guard<std::mutex> lock(gLock);
    gNext = std::move(player);
    gNextSong = song;
}

} // namespace

int ModMusic::File(const std::string& path) {
    const auto at = std::find(gFiles.begin(), gFiles.end(), path);
    if (at == gFiles.end()) {
        Player test(path);
        gFiles.push_back(path);
        return MOD_MUSIC_SONGS + (int)gFiles.size();
    }
    return MOD_MUSIC_SONGS + 1 + (int)(at - gFiles.begin());
}

extern "C" {

void Port_ModMusic_Play(int music, int song) {
    Audio_FadeOutMusic(0);
    if (music > MOD_MUSIC_SONGS) {
        TakePlaceOf(song, gFiles.at(music - MOD_MUSIC_SONGS - 1));
    } else if (music > 0) {
        song = music;
    }
    Audio_PlayMusicImmediate(song);
}

int Port_ModMusic_Battle(int song) {
    const int music = Port_ModCup_Music();
    if (music > MOD_MUSIC_SONGS) TakePlaceOf(song, gFiles.at(music - MOD_MUSIC_SONGS - 1));
    return music > 0 && music <= MOD_MUSIC_SONGS ? music : song;
}

void Port_ModMusic_Started(int song) {
    std::lock_guard<std::mutex> lock(gLock);
    gPlayer = song == gNextSong ? std::move(gNext) : nullptr;
    gNext = nullptr;
    if (const float volume = Audio_GetBgmVolume(song); volume > 0) gSongVolume = volume;
    gGain = gLastGain = 0;
    gSinceUpdate = 0;
    gActive = gPlayer != nullptr;
    if (Trace()) fprintf(stderr, "[mod-music] song %d%s%s\n", song, gPlayer != nullptr ? ", in its place " : "", gPlayer != nullptr ? gPlayer->name.c_str() : "");
}

void Port_ModMusic_Stopped(void) {
    std::lock_guard<std::mutex> lock(gLock);
    if (Trace() && gPlayer != nullptr) fprintf(stderr, "[mod-music] stopped\n");
    gPlayer = nullptr;
    gActive = false;
}

int Port_ModMusic_Gain(float fade) {
    if (!gActive) return 0;
    std::lock_guard<std::mutex> lock(gLock);
    const float gain = std::min(fade / gSongVolume, 1.0f) * Port_SoundPartGainQ15(PORT_SOUND_MUSIC) / 32768.0f;
    gGain = gain * gain * kLevel; // (the songs' channels square it too)
    gSinceUpdate = 0;
    return 1;
}

int Port_ModMusic_Active(void) {
    return gActive;
}

void Port_ModMusic_Mix(int16_t* samples, uint32_t frames, int32_t rate) {
    if (rate <= 0 || frames == 0) return;
    std::lock_guard<std::mutex> lock(gLock);
    if (gPlayer == nullptr || ++gSinceUpdate > kBuffersUntilQuiet) return;
    static std::vector<int16_t> own;
    own.resize((size_t)frames * 2);
    gPlayer->Read(own.data(), (int)frames, rate);
    const float step = (gGain - gLastGain) / (float)frames;
    for (uint32_t i = 0; i < frames * 2; i++) {
        const float value = (float)samples[i] + (float)own[i] * (gLastGain + step * (float)(i / 2 + 1));
        samples[i] = (int16_t)std::clamp(value, -32768.0f, 32767.0f);
    }
    gLastGain = gGain;
}

} // extern "C"
