#ifndef SHOWDOWN_GIMMICKS_H
#define SHOWDOWN_GIMMICKS_H
// Mega Evolution, Ultra Burst, Z-Moves, Dynamax and Terastallization in a battle with other rules (showdown_battle.cpp): what a
// side can use now comes with the simulator's request, and goes back with the move's command.
#ifdef __cplusplus
extern "C" {
#endif
// What the Z button offers the side in the move menu, null: nothing. armed: whether the next move uses it
const char* Port_Gimmick_Label(int side, int* armed);
int Port_Gimmick_Press(int side);                      // Z: uses it, or not after all; 0: there is nothing to use
// The Z button for it, RGBA, PORT_GIMMICK_KEY pixels wide and high
#define PORT_GIMMICK_KEY 24
const unsigned char* Port_Gimmick_Key(void);
const char* Port_Gimmick_MoveName(int side, int slot); // what a move of the menu turns into, null: it stays
// Dynamax: the record of the battle screen that the actor shows has it grown; returns its size, which moves there
float Port_Gimmick_Grow(int side, int grown, int species, int* mostHp);
float Port_Gimmick_Size(int side);
int Port_Gimmick_IsGrown(int side); // in the battle's state, for the records
#ifdef __cplusplus
}

#include <nlohmann/json.hpp>
#include <functional>
#include <string>

namespace ShowdownGimmicks {
void Reset(); // a new battle, or none
// The side's request for its next command. Nothing is armed. name: a Max Move's or Z-Move's name on screen
void Ask(int side, const nlohmann::json& request, const std::function<std::string(const std::string&)>& name);
// What is added to "move N" (slot: N - 1). com: the COM decides; last: its last Pokémon; attack: the move does damage
std::string Command(int side, int slot);
void ComDecides(int side, int slot, bool attack, bool last, unsigned chance);
// It grows or is its own size again; its most HP
void SetGrown(int side, bool grown, int most);
} // namespace ShowdownGimmicks
#endif
#endif
