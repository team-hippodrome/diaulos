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
};

struct Rules {
    bool native = true;                                   // Stadium 2's own: the game's engine plays the battle
    std::string name = "Stadium 2";
    std::string format = "gen2stadiumou@@@!Team Preview"; // the simulator's
    int gen = 2;
    // What exists under a file's rules, by the names the simulator has for it. Not filled in for Stadium 2's own
    std::map<std::string, Species> species;
    std::map<std::string, std::string> moves; // and their types
    std::map<std::string, std::string> items; // the game's item -> what it is called there
    // the same as the game keeps them
    std::array<uint8_t, 252> moveTypes{};
    std::array<std::array<uint8_t, 2>, 252> speciesTypes{};
    std::vector<uint8_t> typeChart; // attacker, defender, times 10; then 0xFF

    bool HasMove(int move) const;
    std::string ItemName(int item) const;            // empty: none, or it does not exist there
    int FindItem(const std::string& name) const;     // the game's item, 0 if it has none for it
};

// A type's number in the game, -1 if it is none. Fairy, which the game does not have, is SHOWDOWN_TYPE_FAIRY
int TypeId(const std::string& name);

bool Load(const std::string& path, Rules& rules, std::string& error);

} // namespace ShowdownRules
#endif
