#include "showdown_rules.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>

#include "showdown_battle.h"
#include "showdown_replay.h"

using nlohmann::json;

namespace ShowdownRules {

bool Rules::HasMove(int move) const {
    return native || moves.count(ShowdownReplay::MoveId(move)) != 0;
}

int Rules::MaxPp(int move, int basePp, int ppUps) const {
    if (moveData[move] != nullptr && moveData[move]->pp >= 0) basePp = moveData[move]->pp;
    const int step = gen <= 2 ? std::min(basePp / 5, 7) : basePp / 5;
    return std::min(basePp + step * ppUps, 0x3F);
}

int Rules::WeightPower(int id) const {
    const auto mon = species.find(ShowdownReplay::SpeciesId(id));
    const double weight = mon != species.end() ? mon->second.weight : 0;
    return weight >= 200 ? 120 : weight >= 100 ? 100 : weight >= 50 ? 80 : weight >= 25 ? 60 : weight >= 10 ? 40 : 20;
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

static Move ReadMove(const json& entry) {
    const auto of255 = [&](const char* key) { return entry.contains(key) ? entry[key].get<int>() * 255 / 100 : -1; };
    Move move;
    move.power = entry.value("power", -1);
    move.pp = entry.value("pp", -1);
    move.accuracy = of255("accuracy");
    move.chance = of255("chance");
    if (entry.contains("category")) move.physical = entry["category"] == "Physical";
    move.powerByWeight = entry.value("powerByWeight", false);
    move.effects = entry.value("effects", std::vector<int>());
    for (const json& type : entry.value("failsOn", json::array())) move.failsOn.push_back(TypeId(type));
    return move;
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
            rules.species[mon.key()] = { mon.value().at("types"), mon.value().value("abilities", std::vector<std::string>()),
                                         mon.value().value("weight", 0.0), mon.value().value("baseStats", std::vector<int>()) };
        rules.items = file.at("items").get<std::map<std::string, std::string>>();
        for (auto& mon : rules.species) {
            auto& types = rules.speciesTypes.at(ShowdownReplay::FindSpecies(mon.first));
            types = { (uint8_t)TypeId(mon.second.types.front()), (uint8_t)TypeId(mon.second.types.back()) };
        }
        for (auto& entry : file.at("moves").items()) {
            const int id = ShowdownReplay::FindMove(entry.key());
            rules.moveTypes.at(id) = (uint8_t)TypeId(entry.value().at("type"));
            rules.moveData.at(id) = &(rules.moves[entry.key()] = ReadMove(entry.value()));
        }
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
