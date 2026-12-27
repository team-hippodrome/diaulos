// Team Rocket's battle music for the male Rocket Executive (Enhancements > Aesthetics, off by default).
//
// The Gym Leader Castle's Rocket stage is four battles, music category 10 (the Johto castle) requests 14-17
// (func_80067930, 67F00.c). The first three play Team Rocket's song (61). The fourth, the male Executive, stands where a
// gym's leader does and gets the Johto Gym Leaders' song (2) from the game's table (D_800900B0, 229E0.c). Only the song
// is changed: the category and request also pick the announcer's lines, which stay the Executive's own. The Cup format
// and the debug menu's Battle Debug use the same request for him, so they follow the option too.
#include "enhancements/enhancements.h"

#define MUSIC_JOHTO_CASTLE 10
#define REQUEST_ROCKET_EXECUTIVE_MALE 17
#define SONG_TEAM_ROCKET_BATTLE 61

int32_t Port_RocketExecutive_Song(int32_t category, int32_t request, int32_t song) {
    if (category == MUSIC_JOHTO_CASTLE && request == REQUEST_ROCKET_EXECUTIVE_MALE &&
        Port_Enh_RocketExecutiveMusicEnabled()) {
        return SONG_TEAM_ROCKET_BATTLE;
    }
    return song;
}
