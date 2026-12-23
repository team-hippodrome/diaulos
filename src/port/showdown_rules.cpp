#include "showdown_rules.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>

#include "showdown_battle.h"
#include "showdown_replay.h"

using nlohmann::json;

namespace ShowdownRules {

bool Rules::HasMove(int move) const {
    return native || moves.count(ShowdownReplay::MoveId(move)) != 0;
}

std::string Rules::ItemName(int item) const {
    const std::string id = ShowdownReplay::ItemId(item);
    if (native) return id;
    auto it = items.find(id);
    return it != items.end() ? it->second : "";
}

int Rules::FindItem(const std::string& name) const {
    if (native) return ShowdownReplay::FindItem(name);
    for (auto& item : items)
        if (item.second == name) return ShowdownReplay::FindItem(item.first);
    return 0;
}

int TypeId(const std::string& name) {
    return name == "Fairy" ? SHOWDOWN_TYPE_FAIRY : ShowdownReplay::TypeId(name);
}

bool Load(const std::string& path, Rules& rules, std::string& error) {
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
    if (!in) {
        error = "the rules file " + path + " cannot be read";
        return false;
    }
    try {
        const json file = json::parse(in);
        rules = Rules{};
        rules.native = false;
        rules.name = file.at("name");
        rules.format = file.at("format");
        rules.gen = file.at("gen");
        for (auto& mon : file.at("species").items())
            rules.species[mon.key()] = { mon.value().at("types"), mon.value().value("abilities", std::vector<std::string>()) };
        rules.moves = file.at("moves").get<std::map<std::string, std::string>>();
        rules.items = file.at("items").get<std::map<std::string, std::string>>();
        for (auto& mon : rules.species) {
            auto& types = rules.speciesTypes.at(ShowdownReplay::FindSpecies(mon.first));
            types = { (uint8_t)TypeId(mon.second.types.front()), (uint8_t)TypeId(mon.second.types.back()) };
        }
        for (auto& move : rules.moves) rules.moveTypes.at(ShowdownReplay::FindMove(move.first)) = (uint8_t)TypeId(move.second);
        for (auto& attacker : file.at("typeChart").items())
            for (auto& defender : attacker.value().items())
                for (int value : { TypeId(attacker.key()), TypeId(defender.key()), (int)(defender.value().get<double>() * 10) })
                    rules.typeChart.push_back((uint8_t)value);
        rules.typeChart.push_back(0xFF);
    } catch (const json::exception& e) {
        error = "the rules file " + path + " is not usable: " + e.what();
        return false;
    }
    return true;
}

} // namespace ShowdownRules
