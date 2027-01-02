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
    std::string name; // for one the game does not have: what the screen calls it
    std::vector<std::string> types, abilities;
    double weight = 0;          // kg
    std::vector<int> baseStats; // HP, Attack, Defense, Speed, Special Attack and Defense; empty: as in Stadium 2
};

// What of a move is not as in Stadium 2; -1: as there
struct Move {
    std::string name; // as Species::name
    uint8_t type = 0;
    int power = -1, pp = -1;
    int accuracy = -1, chance = -1; // of 255, as the game has them
    int physical = -1;              // -1: its type decides
    bool powerByWeight = false;     // the target's
    std::vector<int> effects;       // the game's effect numbers; empty: its own
    std::vector<std::string> weights; // what else the COM weighs about it (com_weights.h)
    int looks = 0;                  // the game's move whose animation it has; 0: its own, or Pound's
    std::vector<int> failsOn;       // types its status does nothing to
    std::string description;        // what the move panels say about one the game does not have; of its own, for a mod's move based on it
};

struct Rules {
    bool native = true;                                   // Stadium 2's own: the game's engine plays the battle
    std::string name = "Stadium 2";
    std::string format = "gen2stadiumou@@@!Team Preview"; // the simulator's
    int gen = 2;
    // What exists under a file's rules, by the names the simulator has for it. Not filled in for Stadium 2's own
    std::map<std::string, Species> species;
    std::map<std::string, Move> moves;
    std::map<std::string, Move> calledMoves; // that are not among them: one called another
    std::map<std::string, std::string> items; // the game's item -> what it is called there
    std::map<std::string, std::string> gimmickItems; // Mega Stones and the like: the simulator's id -> its name on screen
    // the same as the game keeps them
    std::array<uint8_t, 252> moveTypes{};
    std::array<const Move*, 252> moveData{}; // null: it does not exist there
    std::array<std::array<uint8_t, 2>, 252> speciesTypes{};
    std::vector<uint8_t> typeChart; // attacker, defender, times 10; then 0xFF

    // What the game does not have goes by the number of something else that is not in the battle (a stand-in): the engine
    // keeps species and moves in a byte. Its name and data come from the rules, its model and animation are the fallbacks
    std::map<int, std::string> speciesStandIns, moveStandIns, itemStandIns; // number -> the simulator's id
    std::array<bool, 252> speciesUsed{}, movesUsed{};         // numbers that are not free for it

    Rules() = default;
    Rules(const Rules&) = delete; // (moveData points into moves)
    Rules& operator=(Rules&&) = default;

    // The simulator's ids and the game's numbers, as ShowdownReplay has them, with the stand-ins. FindMove makes one for
    // any move, FindSpecies for a species in the rules (else 0)
    std::string SpeciesId(int species) const;
    std::string MoveId(int move) const;
    int FindSpecies(const std::string& name);
    int FindMove(const std::string& name);
    bool CanStandIn(int species) const;
    void StandInSpecies(int number, const std::string& id);
    void StandInMove(int number, const std::string& id, const std::string& name);
    void DropSpeciesStandIns(); // their numbers mean the game's Pokémon again
    void DropMoveStandIns(); // their numbers mean the game's moves again
    int ShownMove(int move); // whose animation a move plays: its own, or Pound's if the game has none for it
    int borrowedAnimation = 0; // the last move's, if it was not its own
    int borrowingMove = 0;     // and that move's number

    bool HasMove(int move) const;
    int MaxPp(int move, int basePp, int ppUps) const; // basePp: the game's. Not more than its 6 bits hold
    int WeightPower(int species) const;               // of a move with powerByWeight
    std::string ItemName(int item) const;            // empty: none, or it does not exist there
    bool HasItem(const std::string& name) const;
    int FindItem(const std::string& name);           // the game's item, a stand-in for a gimmick's, else 0
};

// A type's number in the game, -1 if it is none. Fairy, which the game does not have, is TYPE_FAIRY (rules/port_rules.h)
int TypeId(const std::string& name);

bool Load(const std::string& path, Rules& rules, std::string& error);

} // namespace ShowdownRules
#endif
