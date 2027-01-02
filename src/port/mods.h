#ifndef MODS_H
#define MODS_H
// Mods (docs/MODS.md): Pokémon and moves from outside the game, in battles Showdown's simulator decides under a rules file.
// A mod is a folder with a mod.json and the files it names, and holds data only. mods.cpp reads them and gives them to the
// rules and the simulator, mod_model.cpp draws their models.
//
// A mod's Pokémon goes by a number of the game's that the battle has no other use for (a stand-in, showdown_rules.h). Its
// "basis" is a Pokémon of the game: where the game looks up something the mod does not give (camera distances, shadow, cry,
// timing), it gets the basis's.
#ifdef __cplusplus
extern "C" {
#endif

int Port_ModBasis(int species); // the basis's number for a mod's Pokémon, else species itself
int Port_ModHasModel(int species);
int Port_ModIdleClip(int species, int otherwise); // where a menu shows a clip of a fixed number
// Clip `clip` of a mod's Pokémon, as an animation curve without channels: the game counts its frames and leaves the
// basis's parts at rest. Null: not a mod's
void* Port_ModCurve(int species, int clip);
// The basis's animation records (280 of 0x14 bytes), changed to the mod's clips and timing
void Port_ModRecords(int species, unsigned char* records);
// The basis's camera distances and places (words 1 to 8 of its 0x30 record; its 0x20 record), moved to the mod's own middle
void Port_ModView(int species, float* scales, float* closeUp);
// The pose for the object's clip and frame; Port_ModDraw and Port_ModAnchor go by it. 0: not a mod's
int Port_ModPose(const void* object, int species, int clip, int frame);
void* Port_ModDraw(float* scale); // the display list, which can change the render mode, and what its matrix has to be scaled by
int Port_ModAnchor(int index, int* id, float* position); // in the model's space; 0: no more
// How the summary cards and menus frame the Pokémon. 0: as the game says
int Port_ModPortrait(int species, float* offset, float* scale, short* turn);
int Port_ModBattlePortrait(int species, int side, float* middle, float* distance, short* turn); // the small one beside its HP

#ifdef __cplusplus
}

#include <memory>
#include <string>
#include <vector>

namespace ShowdownRules {
struct Rules;
}

namespace Port {
struct AnnouncerModLine;
}

namespace MoveEffects {
struct Show;
}

namespace Mods {
// The mods found (<data>/mods/*/mod.json, and the folders in PORT_MODS), added to a battle's rules
void Apply(ShowdownRules::Rules& rules);
bool Loaded(const std::string& id); // whether the mod with this id is there and usable
// The script that adds them to the simulator (node --require); empty: no mods
std::string SimulatorScript(const std::string& folder);
// A number for a mod's Pokémon to go by, best first: 0 if any will do
int PreferredNumber(const std::string& id);
void Bind(int number, const std::string& id); // the battle gave it this number
void Unbind();
void Hide(bool hidden); // while hidden, every number is the game's Pokémon

// The mod folders: every folder in <data>/mods, then those in PORT_MODS (separated by ;). Which kind of mod one is shows by
// the file in it: mod.json is read here
const std::vector<std::string>& Folders();

// A mod's Pokémon for the tech demo (src/tech_demo): its model and a few clips, and nothing that comes from the game
struct Model;
struct ShowPokemon {
    std::string id, name, folder;
    std::shared_ptr<Model> model; // from LoadForShow on
    int idle = 0, arrive = 0, attack = 0, hit = 0; // clips
    int impact = 0;                                // the frame of `attack` it lands in
};
std::vector<ShowPokemon> ListForShow(const std::string& folder);
bool LoadForShow(ShowPokemon& pokemon);

// How `user`, by its id, shows a move (effects.json); null: as the game does. A mod changes a move the game has for its own
// Pokémon only
std::shared_ptr<const MoveEffects::Show> EffectsOf(const std::string& move, const std::string& user);
// The record of 0x14 bytes `species` moves by in `move` (the simulator's id), for which it shows the game's move `shown`:
// changed to its own animation for that move, or to the one for moves of that kind. false: it is right as it is
bool LaterMoveRecord(int species, const std::string& move, int shown, unsigned char* record);
// A file that a mod names, which has to be in its own folder (throws)
std::string FileIn(const std::string& folder, const std::string& name);

// The battle gives a move the number of one it does not use: what a mod's move has the announcer say goes under it too
void BindMove(int number, const std::string& id);
// Every announcer line of every mod, read without its models (the launcher makes them ahead of time)
std::vector<Port::AnnouncerModLine> AnnouncerLines();
} // namespace Mods
#endif
#endif
