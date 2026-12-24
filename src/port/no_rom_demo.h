// The demo without a ROM (the launcher's "Animal demo"): the animal mods and the water arena that are in the repository
// (mods/), one attack called "attack", and an announcer spoken by the system's own voice.
//
// It runs instead of the game, not in it: the battle engine takes its text, menus, moves, cameras and sounds from the ROM.
// So this is a small scene of its own on the parts of the port that need no ROM: the mod loader (mods.h), the drawing of
// models and arenas (mod_model.h, arena.h) and the speech engine (announcer_voice.h).
#pragma once

#include "mod_model.h"

#include <memory>

namespace Fast {
class Fast3dWindow;
}

namespace Port {

// Runs the demo in the launcher's window until the player leaves it. false: the window was closed
bool RunNoRomDemo(const std::shared_ptr<Fast::Fast3dWindow>& window);

// One picture of the scene (no_rom_demo_scene.cpp)
struct DemoScene {
    float eye[3], at[3], fov; // degrees, from top to bottom
    unsigned frame;           // of the water, 30 a second
    struct Fighter {
        const Mods::Model* model;
        Mods::Moment from, to; // Mods::PoseBetween
        float blend;
        float place[3], turn; // degrees, from facing the camera's side (+z) toward +x
    } fighters[2];
};
void* DemoSceneList(const DemoScene& scene); // a display list, good until the next call

} // namespace Port
