// The tech demo (mods/diaulos-tech-demo): the animal mods and the water arena that are in the repository (mods/), one
// attack called "attack", and an announcer spoken by the system's own voice. It needs no ROM.
//
// It is a program of its own, so that nobody takes it for the port (main.cpp). The battle engine takes its text, menus,
// moves, cameras and sounds from the ROM, so this is a small scene on the parts of the port that need none: the mod loader
// (mods.h), the drawing of models and arenas (mod_model.h, arena.h) and the speech engine (announcer_voice.h).
#pragma once

#include "mod_model.h"

#include <memory>
#include <vector>

struct ImFont;
namespace Fast {
class Fast3dWindow;
}

namespace Port {

// Every text the demo shows, in English (translation/launcher.csv): what the fonts need letters for
const std::vector<const char*>& DemoTexts();

// Runs until the player leaves. false: its files could not be read
bool RunDemo(const std::shared_ptr<Fast::Fast3dWindow>& window);

// The font to write `pixels` high with (main.cpp)
ImFont* DemoFont(float pixels);

// One picture of the scene (scene.cpp)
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
