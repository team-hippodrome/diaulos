#ifndef MOVE_EFFECTS_H
#define MOVE_EFFECTS_H
// A mod's own move effects (docs/MODS.md, "effects.json"): what a move borrows from the game's own, changed in color, size
// and time, and the models the mod brings. move_effects_file.cpp reads the file, move_effects.cpp plays it in a battle.
//
// The records a battle plays keep a move of the game's (the move itself, or Pound for one the game lacks): the announcer
// and the battle's own rules go by it. Where the battle engine looks up how a move looks and sounds, it asks here first.
#ifdef __cplusplus
extern "C" {
#endif

enum { PORT_EFFECTS_STARTUP, PORT_EFFECTS_IMPACT, PORT_EFFECTS_CHARGE, PORT_EFFECTS_PHASES };

void Port_MoveEffects_Reset(void);               // a battle begins
void Port_MoveEffects_RecordPresented(int slot); // its screen goes on to this record
// What the move on the screen has from another one; `move` itself if it has nothing of its own
int Port_MoveEffects_Motion(int move);            // its user's motion and the timing
const void* Port_MoveEffects_Record(int move, int species, const void* record); // the user's animation record for that motion
int Port_MoveEffects_Camera(int move, int phase); // 0 for a charge turn without one
int Port_MoveEffects_Sound(int move, unsigned* cue);
int Port_MoveEffects_Resources(int move, short* files); // the files it takes, with -1 behind the last; 0: the move's own
void Port_MoveEffects_Loaded(void* const* tables, const short* files); // they are in memory
int Port_MoveEffects_Play(int move, int phase);         // 0: the move's own effects are to be played
void Port_MoveEffects_Tick(void);
void Port_MoveEffects_Stop(void); // what is still to come, and the mod's own models

// The spawns of a script while an effect starts it. An effect goes by a number, which its particles keep
int Port_MoveEffects_WantsSpawn(void);
unsigned Port_MoveEffects_Current(int* delay); // 0: none
float Port_MoveEffects_Scale(unsigned effect);
void Port_MoveEffects_Paint(unsigned effect, unsigned char* rgb);
void Port_MoveEffects_PaintList(unsigned effect, void* from, int lit); // the commands from here to the end
void* Port_MoveEffects_Asset(unsigned effect, int id, void* otherwise);
// The model being drawn and its parts
void Port_MoveEffects_DrawingModel(unsigned effect);
void Port_MoveEffects_TurnPart(int part, short* rotation);
void Port_MoveEffects_PartAt(int part, const float* place);
// The tubes of a beam
void Port_MoveEffects_BeamsReset(void);
void Port_MoveEffects_BeamSpawned(int slot, unsigned char* prim, unsigned char* env, unsigned char* glow);
int Port_MoveEffects_BeamFrom(int slot, float* place);
// The mod's own models that are playing, as a display list; null: none. `view` is the camera's matrix
void* Port_MoveEffects_Models(const float view[4][4]);

#ifdef __cplusplus
}

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Mods {
struct Model;
struct Film;
}

namespace MoveEffects {

struct Effect {
    unsigned number = 0;             // what its particles keep
    int plays = PORT_EFFECTS_STARTUP; // when
    int delay = 0;                   // frames
    float scale = 1;
    std::shared_ptr<Mods::Model> model; // the mod's own
    std::shared_ptr<Mods::Film> film;   // or a recorded one (effect_film.h)
    int anchor = -1;                    // where it is, by the game's number for a place of a Pokémon; -1: where that stands
    // otherwise:
    int from = 0, phase = 0;         // a move of the game's and which of its phases
    unsigned layers = ~0u;           // a bit for each that is wanted
    int color = -1;                  // 0xRRGGBB; -1: as it is
    std::map<int, int> rotate;       // by part: 65536 to a turn
    const Effect* beamFrom = nullptr; // where a beam starts, by a part of its model; null: as the game says
    int beamPart = 0;
};

struct Show {
    std::string name; // for the log
    int from = 0, motion = 0;
    int camera[PORT_EFFECTS_PHASES] = {}, sound[PORT_EFFECTS_PHASES] = {}; // (camera: 0 in a charge turn that names none)
    std::vector<std::unique_ptr<Effect>> effects;
};
using Shows = std::map<std::string, std::shared_ptr<const Show>>; // by move

// Reads <folder>/effects.json. What is wrong in it is left out, with a line in the log: it never stops a battle
Shows Read(const std::string& folder);
const Effect* Find(unsigned number); // null: 0, or there is none

// The record shows `move` of the game's for `id`, the simulator's, and like this (null: as the game has it)
void Bind(int slot, int move, const std::string& id, std::shared_ptr<const Show> show);
// The game's animation for the turn a move charges in (0x16 to 0x19); 0: it has no such turn
int ChargeAnimation(const Show& show);

} // namespace MoveEffects
#endif
#endif
