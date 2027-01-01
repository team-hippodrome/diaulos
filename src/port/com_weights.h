#ifndef COM_WEIGHTS_H
#define COM_WEIGHTS_H
// How a custom cup's trainer thinks ("ai" in cup.json, docs/CUP_MODS.md): the record of weights and choices that Stadium 2's
// COM has for every trainer (the debug menu's AI editor changes it), weights for what newer moves do, and weights for
// single moves. 128 is the normal weight of everything.
#ifdef __cplusplus
extern "C" {
#endif
#define COM_RECORD_SIZE 0x44
#define COM_NORMAL_WEIGHT 128
// The side's record as the game read it from the ROM, its flags in the host's order: a cup's trainer has one of its own
void Port_ComWeights_Record(int side, unsigned char* record);
// What a newer move is good for now beyond the game's own effects: its weight, more or less of it by the situation, 0 when
// it would do nothing. own, foe: the places in the two parties of the Pokémon that use it and face it
int Port_ComWeights_NewEffects(int side, int own, int foe, int move);
// The trainer's weight for one move
int Port_ComWeights_Move(int side, int move);
// How it picks the three it brings (fragment80). row: a Pokémon's record in the side's team. Whether the side is a cup's
// trainer, whether the Pokémon always comes ("ace"), and how gladly it is brought ("bring")
int Port_ComWeights_HasAi(int side);
int Port_ComWeights_IsAce(int side, const unsigned char* row);
int Port_ComWeights_Bring(int side, const unsigned char* row);
void Port_ComWeights_LogEntry(int side, int place, const unsigned char* row, int score);
void Port_ComWeights_LogChosen(int side, const unsigned char* places);
// PORT_COM_SCORES=1: the score of each thing the COM could do, on stderr. place: of the Pokémon in the party
void Port_ComWeights_Log(int side, int place, int move, int damage, int effects, int switching, int other, int total, int useless);
#ifdef __cplusplus
}

#include <nlohmann/json_fwd.hpp>

#include <array>
#include <cstdint>
#include <map>
#include <string>

namespace ComWeights {
struct Settings {
    Settings();
    std::array<uint8_t, COM_RECORD_SIZE> record; // the game's, its flags in the host's order
    std::map<std::string, int> added, moves;     // by name; by the simulator's id. Not there: the normal weight
    int Weight(const std::string& name) const;
};
// "ai" of a trainer. Throws std::runtime_error when it cannot be used
Settings Read(const nlohmann::json& ai, const std::string& who);
// Whether a move with one of the weights in a rules file ("weights") would do something now, in quarters of its weight. state:
// the simulator's. own, foe: places in the teams as they were sent
int Use(const nlohmann::json& state, int side, int own, int foe, const std::string& weight, const std::string& move);
} // namespace ComWeights
#endif
#endif
