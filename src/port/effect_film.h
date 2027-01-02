#ifndef EFFECT_FILM_H
#define EFFECT_FILM_H
// An effect of another game that Hippikon played once and recorded: particles, which are pictures that face the camera, and
// sheets, which are small models whose place, color and picture move. A .glb without a scene holds it, in the extension
// HIPPIKON_film; stable/docs/STABLE.md of Hippikon describes that. In meters, 30 frames a second.
#include "mod_model.h"

#include <map>

namespace Mods {

struct Film {
    using Color = std::array<uint8_t, 4>;
    using Place = std::array<float, 3>;
    struct Grain { // a particle in one frame
        Place pos, along;            // along: the way it goes, and how far its trail reaches back
        std::array<float, 2> aside;  // from pos, to the right and up as the camera sees it
        float size, turn;            // half of its width; radians, as the camera sees it
        Color light, dark;           // where its picture is white, and where it is black
        uint8_t picture, look, tail; // tail: how much of it is left at the end of its trail
    };
    enum Look : uint8_t { kAdds = 1, kTrail = 2, kAlong = 4, kFlipS = 8, kFlipT = 16 };
    struct Point {
        Place pos;
        std::array<float, 2> uv;
        Color color;
    };
    struct Moment {
        Affine at;
        std::array<float, 4> uv; // what the points' are multiplied with, and what is added
        Color tint;              // (with no alpha it isn't seen)
        int picture;             // -1: none, it is white
    };
    struct Sheet {
        bool adds = false, doubleSided = false;
        std::array<bool, 2> clamp = { false, false }; // across and down: its picture ends at its border
        int first = 0;                                // the frame it is there from
        std::vector<Point> points;
        std::vector<uint32_t> triangles; // three each
        std::vector<Moment> moments;     // one a frame
    };
    std::vector<Image> pictures;
    std::vector<std::vector<Grain>> frames;
    std::vector<Sheet> sheets;
    int lead = 0;   // the frame in which the attack strikes or hits
    int length = 0; // in frames

    // Pictures for light that is added (effect_film.cpp), by picture and how bright black is in them
    mutable std::map<std::pair<size_t, int>, Image> glows;
};

// Null without an `error`: the file is an ordinary model (mod_glb.cpp)
std::shared_ptr<Film> LoadFilm(const std::string& path, std::string& error);

struct Screening {
    const Film* film;
    int frame;
    float place[3], yaw; // radians
    float scale;         // the game's units in a meter
};
// A list that draws them all; `view` is the camera's matrix, `before` a list to run first. Null: there is no memory, or nothing to see
void* DrawFilms(const std::vector<Screening>& films, const float view[4][4], void* before);

} // namespace Mods
#endif
