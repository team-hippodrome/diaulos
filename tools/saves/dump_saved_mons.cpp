// Prints the Pokémon of save files as JSON, one line for each file (src/port/saved_mons.h). From the repository root:
//   clang++ -std=c++20 -O1 -Isrc/port tools/saves/dump_saved_mons.cpp src/port/saved_mons.cpp src/port/gb_jp_save.cpp \
//       src/port/gb_gen2_save.cpp src/port/gb_kr_names.cpp src/port/gb_mon_origin.cpp -o /tmp/dump_saved_mons
#include "saved_mons.h"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <fstream>
#include <iterator>

int main(int count, char** files) {
    int failed = 0;
    for (int i = 1; i < count; i++) {
        std::ifstream in(files[i], std::ios::binary);
        const std::vector<uint8_t> data{ std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>() };
        SavedMons::Save save;
        nlohmann::json out = { { "file", files[i] }, { "game", nullptr }, { "mons", nlohmann::json::array() } };
        if (SavedMons::Read(data, save)) {
            out["game"] = save.game->id;
            for (const auto& mon : save.mons)
                out["mons"].push_back({ { "box", mon.box }, { "slot", mon.slot }, { "number", mon.number }, { "form", mon.form }, { "species", mon.species }, { "level", mon.level }, { "nature", mon.nature }, { "ability", mon.ability }, { "item", mon.item }, { "item2", mon.item2 }, { "moves", mon.moves }, { "ppUps", mon.ppUps }, { "ivs", mon.ivs }, { "evs", mon.evs }, { "nickname", mon.nickname }, { "gender", std::string(mon.gender != 0, mon.gender) }, { "shiny", mon.shiny } });
        } else {
            failed++;
        }
        puts(out.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace).c_str());
    }
    return failed != 0;
}
