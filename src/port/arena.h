#ifndef ARENA_H
#define ARENA_H
// Arena mods (docs/ARENA_MODS.md): a battle stage from outside the game. A mod folder with an arena.json is one; arena.cpp reads
// it, arena_draw.cpp makes its display lists, and the battle's stage code (fragment79_379450.c) draws them in place of the
// stage's own. Data only: what a mod can do beyond showing its model (the sky, the water) is a named setting here.
#ifdef __cplusplus
extern "C" {
#endif

// A battle starts: reads the arena in use again (so that an edited mod shows in the next battle). 0: the game's own stage
int Port_ArenaBegin(void);
int Port_ArenaActive(void);

enum { PORT_ARENA_SOLID, PORT_ARENA_SEE_THROUGH };
void* Port_ArenaList(int part); // display list; null: the arena has no such part
// The parts of the sky a camera sees (fovy in degrees), or its mirror image shows; drawn around the camera. null: no sky
void* Port_ArenaSkyList(const float eye[3], const float at[3], const float up[3], float fovy, float aspect, int mirrored);
int Port_ArenaWater(float* height); // 0: no water
void* Port_ArenaWaterList(const float eye[3], unsigned int frame);

// What the game keeps in tables by stage number; each returns 0 when the arena leaves it to the game
int Port_ArenaLight(int which, unsigned char rgb[3]); // 0 key, 1 fill, 2 ambient
int Port_ArenaBackdrop(unsigned short* rgba16);
int Port_ArenaCamera(float at[3], float eye[3], float* fov); // the fixed camera
int Port_ArenaStand(int side, float place[3]); // moves a Pokémon from the game's place for it (side 0: 1P's, on the left)
int Port_ArenaSkipsIntro(int track);

#ifdef __cplusplus
}

#include <array>
#include <memory>
#include <string>

namespace Mods {
struct Model;

struct Arena {
    std::string id, folder;
    std::shared_ptr<Model> model;
    std::string sky; // the node whose meshes are the sky; empty: none
    struct {
        bool on = false;
        float height = 0, reflection = 0.5f, ripples = 0.2f;
        std::array<unsigned char, 3> colour = { 20, 70, 95 };
    } water;
};
std::shared_ptr<const Arena> CurrentArena(); // null: none
bool UseArena(const std::string& folder); // outside a battle (the tech demo, src/tech_demo); the next battle picks its own again
} // namespace Mods
#endif
#endif
