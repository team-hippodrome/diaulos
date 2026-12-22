#ifndef SHOWDOWN_RULES_H
#define SHOWDOWN_RULES_H
// The rules a battle decided by Showdown's simulator is fought with (showdown_battle.cpp): Stadium 2's own, or those of
// a rules file (PORT_SHOWDOWN_RULES; tools/showdown_rules/, written by make_rules.mjs there).
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ShowdownRules {

struct Species {
    std::vector<std::string> types, abilities;
    double weight = 0;          // kg
    std::vector<int> baseStats; // HP, Attack, Defense, Speed, Special Attack and Defense; empty: as in Stadium 2
};

// What of a move is not as in Stadium 2; -1: as there
struct Move {
    int power = -1, pp = -1;
    int accuracy = -1, chance = -1; // of 255, as the game has them
    int physical = -1;              // -1: its type decides
    bool powerByWeight = false;     // the target's
    std::vector<int> effects;       // the game's effect numbers; empty: its own
    std::vector<int> failsOn;       // types its status does nothing to
};

struct Rules {
    bool native = true;                                   // Stadium 2's own: the game's engine plays the battle
    std::string name = "Stadium 2";
    std::string format = "gen2stadiumou@@@!Team Preview"; // the simulator's
    int gen = 2;
    // What exists under a file's rules, by the names the simulator has for it. Not filled in for Stadium 2's own
    std::map<std::string, Species> species;
    std::map<std::string, Move> moves;
    std::map<std::string, std::string> items; // the game's item -> what it is called there
    // the same as the game keeps them
    std::array<uint8_t, 252> moveTypes{};
    std::array<const Move*, 252> moveData{}; // null: it does not exist there
    std::array<std::array<uint8_t, 2>, 252> speciesTypes{};
    std::vector<uint8_t> typeChart; // attacker, defender, times 10; then 0xFF

    Rules() = default;
    Rules(const Rules&) = delete; // (moveData points into moves)
    Rules& operator=(Rules&&) = default;

    bool HasMove(int move) const;
    int MaxPp(int move, int basePp, int ppUps) const; // basePp: the game's. Not more than its 6 bits hold
    int WeightPower(int species) const;               // of a move with powerByWeight
    std::string ItemName(int item) const;            // empty: none, or it does not exist there
    int FindItem(const std::string& name) const;     // the game's item, 0 if it has none for it
};

// A type's number in the game, -1 if it is none. Fairy, which the game does not have, is SHOWDOWN_TYPE_FAIRY
int TypeId(const std::string& name);

bool Load(const std::string& path, Rules& rules, std::string& error);

} // namespace ShowdownRules
#endif
