#pragma once
// Reads the Pokémon out of a save file of any of the main games, from Red to Legends: Z-A (docs/POKEMON_SAVES.md).
// Files are only ever read. The formats are told apart by what is in them, not by the file's name.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace SavedMons {

struct Mon {
    int box = -1, slot = 0; // box -1: the party
    int number = 0, form = 0; // National Dex
    std::string species, base; // the simulator's names, of the form and of the Pokémon's first form
    int level = 0;
    int nature = -1;     // -1: the game has none
    std::string ability; // empty: the game has none
    std::string item;    // empty also if the item is unknown
    int item2 = 0;       // the number of a Generation 2 item, in place of its name
    std::vector<std::string> moves;
    std::array<int, 4> ppUps{};
    std::array<int, 6> ivs{}, evs{}; // hp atk def spa spd spe. DVs are made IVs (2 n + 1), Stat Exp EVs (its root)
    std::string nickname; // UTF-8; empty: it is called by its species' name
    char gender = 0;      // 'M', 'F', 'N'; 0: the Attack DV tells
    bool shiny = false;
};

struct Game {
    const char *id, *name;
    int generation;
};
const std::vector<Game>& Games();

struct Save {
    const Game* game = nullptr;
    std::vector<Mon> mons; // the party, then the boxes. Eggs and damaged entries are left out
};

// Whether data is a save this knows. Never throws; a file that is not one gives false
bool Read(std::vector<uint8_t> data, Save& save);

} // namespace SavedMons
