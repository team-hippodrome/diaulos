#include "showdown_rules.h"
#include "mods.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>

#include "rules/port_rules.h"
#include "showdown_battle.h"
#include "showdown_replay.h"

using nlohmann::json;

namespace ShowdownRules {

namespace {

constexpr int kPound = 1;

// Moves whose numbers the engine, its texts and the COM treat like any other's
constexpr uint8_t kPlainMoves[] = { 5,   15,  22,  25,  33,  55,  56,  65,  88,  127, 224, 3,   4,   7,   8,   9,   24,  27,
                                    29,  31,  34,  36,  38,  40,  41,  42,  51,  52,  53,  58,  59,  60,  61,  62,  66,  67,
                                    72,  84,  85,  93,  98,  124, 126, 129, 131, 141, 146, 154, 157, 158, 181, 183, 189, 190,
                                    192, 196, 198, 202, 209, 211, 223, 225, 231, 232, 233, 242, 246, 247 };
// Species that code or a name treats apart: Pikachu, Nidoran F and M, Ditto, Unown
constexpr int kSpecialSpecies[] = { 25, 29, 32, 132, 201 };

std::string Id(const std::string& name) {
    std::string id;
    for (unsigned char c : name)
        if (isalnum(c)) id += (char)tolower(c);
    return id.rfind("hiddenpower", 0) == 0 ? "hiddenpower" : id; // ("hiddenpowerice70")
}

std::string Upper(std::string text) {
    for (char& c : text) c = (char)toupper((unsigned char)c);
    return text;
}

int NumberOf(const std::map<int, std::string>& standIns, const std::string& id) {
    for (auto& entry : standIns)
        if (entry.second == id) return entry.first;
    return 0;
}

} // namespace

std::string Rules::SpeciesId(int number) const {
    const auto it = speciesStandIns.find(number);
    return it != speciesStandIns.end() ? it->second : ShowdownReplay::SpeciesId(number);
}

std::string Rules::MoveId(int move) const {
    const auto it = moveStandIns.find(move);
    return it != moveStandIns.end() ? it->second : ShowdownReplay::MoveId(move);
}

bool Rules::CanStandIn(int number) const {
    return !speciesUsed[number] && std::count(std::begin(kSpecialSpecies), std::end(kSpecialSpecies), number) == 0;
}

int Rules::FindSpecies(const std::string& name) {
    const std::string id = Id(name);
    if (const int number = NumberOf(speciesStandIns, id)) return number;
    const int own = ShowdownReplay::FindSpecies(name);
    if (own != 0 || native || species.count(id) == 0) return own;
    if (const int number = Mods::PreferredNumber(id); number != 0 && !speciesUsed[number]) {
        StandInSpecies(number, id);
        return number;
    }
    for (int number = 1; number < 252; number++) {
        if (!CanStandIn(number)) continue;
        StandInSpecies(number, id);
        return number;
    }
    return 0;
}

int Rules::FindMove(const std::string& name) {
    const std::string id = Id(name);
    if (const int number = NumberOf(moveStandIns, id)) return number;
    const int own = ShowdownReplay::FindMove(name);
    if (native || id.empty() || (own != 0 && moveStandIns.count(own) == 0)) return own;
    for (int number : kPlainMoves) { // (or a move called in the middle of the battle whose number is taken by now)
        if (movesUsed[number]) continue;
        StandInMove(number, id, name);
        return number;
    }
    for (auto& entry : moveStandIns) { // no number is left: a Max Move's or Z-Move's from before, which no Pokémon knows
        const int number = entry.first;
        if (moves.count(entry.second) != 0) continue;
        moveStandIns.erase(number);
        StandInMove(number, id, name);
        return number;
    }
    return kPound; // more than two teams can have
}

void Rules::StandInSpecies(int number, const std::string& id) {
    speciesStandIns[number] = id;
    speciesUsed.at(number) = true;
    Mods::Bind(number, id);
    Species& entry = species[id];
    if (entry.name.empty()) entry.name = Upper(id);
    entry.name.resize(std::min<size_t>(entry.name.size(), 10)); // the game has room for ten letters
    while (entry.name.size() > 1 && (entry.name.back() == '-' || entry.name.back() == ' ')) entry.name.pop_back();
    if (!entry.types.empty()) speciesTypes[number] = { (uint8_t)TypeId(entry.types.front()), (uint8_t)TypeId(entry.types.back()) };
}

void Rules::StandInMove(int number, const std::string& id, const std::string& name) {
    moveStandIns[number] = id;
    movesUsed.at(number) = true;
    const auto entry = moves.find(id);
    Move& move = entry != moves.end() ? entry->second : calledMoves[id];
    if (move.name.empty()) move.name = Upper(name);
    moveData[number] = &move;
    moveTypes[number] = move.type;
    Mods::BindMove(number, id);
}

void Rules::DropSpeciesStandIns() {
    for (auto& entry : speciesStandIns) {
        const auto own = species.find(ShowdownReplay::SpeciesId(entry.first));
        const bool known = own != species.end() && !own->second.types.empty();
        speciesTypes[entry.first] = {};
        if (known) speciesTypes[entry.first] = { (uint8_t)TypeId(own->second.types.front()), (uint8_t)TypeId(own->second.types.back()) };
    }
    speciesStandIns.clear();
}

void Rules::DropMoveStandIns() {
    for (auto& entry : moveStandIns) {
        const auto own = moves.find(ShowdownReplay::MoveId(entry.first));
        moveData[entry.first] = own != moves.end() ? &own->second : nullptr;
        moveTypes[entry.first] = own != moves.end() ? own->second.type : 0;
    }
    moveStandIns.clear();
}

int Rules::ShownMove(int move) {
    borrowedAnimation = 0;
    const auto it = moveStandIns.find(move);
    if (it == moveStandIns.end()) return move;
    const int own = ShowdownReplay::FindMove(it->second);
    borrowingMove = move;
    if (own != 0) return own;
    return borrowedAnimation = moveData[move] != nullptr && moveData[move]->looks != 0 ? moveData[move]->looks : kPound;
}

bool Rules::HasMove(int move) const {
    return native || moves.count(MoveId(move)) != 0;
}

int Rules::MaxPp(int move, int basePp, int ppUps) const {
    if (moveData[move] != nullptr && moveData[move]->pp >= 0) basePp = moveData[move]->pp;
    const int step = gen <= 2 ? std::min(basePp / 5, 7) : basePp / 5;
    return std::min(basePp + step * ppUps, 0x3F);
}

int Rules::WeightPower(int id) const {
    const auto mon = species.find(SpeciesId(id));
    const double weight = mon != species.end() ? mon->second.weight : 0;
    return weight >= 200 ? 120 : weight >= 100 ? 100 : weight >= 50 ? 80 : weight >= 25 ? 60 : weight >= 10 ? 40 : 20;
}

std::string Rules::ItemName(int item) const {
    if (const auto it = itemStandIns.find(item); it != itemStandIns.end()) return it->second;
    const std::string id = ShowdownReplay::ItemId(item);
    if (native) return id;
    auto it = items.find(id);
    return it != items.end() ? it->second : "";
}

bool Rules::HasItem(const std::string& name) const {
    if (native) return ShowdownReplay::FindItem(name) != 0;
    return gimmickItems.count(name) != 0 || std::any_of(items.begin(), items.end(), [&](const auto& item) { return item.second == name; });
}

int Rules::FindItem(const std::string& name) {
    if (native) return ShowdownReplay::FindItem(name);
    for (auto& item : items)
        if (item.second == name) return ShowdownReplay::FindItem(item.first);
    if (const int number = NumberOf(itemStandIns, name)) return number;
    if (gimmickItems.count(name) == 0) return 0;
    for (int number = 250; number > 0; number--) { // (an item that these rules do not have)
        if (!ItemName(number).empty()) continue;
        itemStandIns[number] = name;
        return number;
    }
    return 0;
}

int TypeId(const std::string& name) {
    return name == "Fairy" ? TYPE_FAIRY : ShowdownReplay::TypeId(name);
}

static Move ReadMove(const json& entry) {
    const auto of255 = [&](const char* key) { return entry.contains(key) ? entry[key].get<int>() * 255 / 100 : -1; };
    Move move;
    move.name = entry.value("name", "");
    move.description = entry.value("description", "");
    move.type = (uint8_t)TypeId(entry.at("type"));
    move.power = entry.value("power", -1);
    move.pp = entry.value("pp", -1);
    move.accuracy = of255("accuracy");
    move.chance = of255("chance");
    if (entry.contains("category")) move.physical = entry["category"] == "Physical";
    move.powerByWeight = entry.value("powerByWeight", false);
    move.effects = entry.value("effects", std::vector<int>());
    if (entry.contains("looks")) move.looks = ShowdownReplay::FindMove(entry["looks"]);
    move.weights = entry.value("weights", std::vector<std::string>());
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
            rules.species[mon.key()] = { mon.value().value("name", ""), mon.value().at("types"), mon.value().value("abilities", std::vector<std::string>()),
                                         mon.value().value("weight", 0.0), mon.value().value("baseStats", std::vector<int>()) };
        rules.items = file.at("items").get<std::map<std::string, std::string>>();
        rules.gimmickItems = file.value("gimmickItems", std::map<std::string, std::string>());
        const json gimmickMoves = file.value("gimmickMoves", json::object());
        for (auto& entry : gimmickMoves.items()) rules.calledMoves[entry.key()] = ReadMove(entry.value());
        for (auto& mon : rules.species) {
            const int id = ShowdownReplay::FindSpecies(mon.first); // (0: a stand-in gets them when it comes into a battle)
            if (id != 0) rules.speciesTypes[id] = { (uint8_t)TypeId(mon.second.types.front()), (uint8_t)TypeId(mon.second.types.back()) };
        }
        for (auto& entry : file.at("moves").items()) {
            const int id = ShowdownReplay::FindMove(entry.key());
            const Move& move = rules.moves[entry.key()] = ReadMove(entry.value());
            if (id == 0) continue;
            rules.moveTypes[id] = move.type;
            rules.moveData[id] = &move;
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
