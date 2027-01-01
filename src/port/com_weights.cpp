// The COM's weights for a custom cup's trainers (com_weights.h)
#include "com_weights.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstring>
#include <stdexcept>

using json = nlohmann::json;

namespace {

// The game's weights, from byte 4 of the record on, in the order of its AI editor (fragment76, debug_ai_editor)
constexpr const char* kGame[] = {
    "temperament", "probability", "switching", "moveChange", "attack", "defense", "special", "combo", // 0x04
    "sleep", "poison", "burn", "freeze", "paralysis", "flinch", "confusion", "leechSeed", "encore", "attract", "curse", // 0x0C
    "attackUp", "defenseUp", "speedUp", "specialAttackUp", "specialDefenseUp", "accuracyUp", "evasionUp", // 0x17
    "attackDown", "defenseDown", "speedDown", "specialAttackDown", "specialDefenseDown", "accuracyDown", "evasionDown", // 0x1E
    "lightScreen", "mist", "focusEnergy", "reflect", "disable", "sunnyDay", "rainDance", "sandstorm", "noEscape", // 0x25
    "batonPass", "metronome", "conversion", "conversion2", "lockOn", "spite", "statusCure", "thief", "sleepTalk", // 0x2E
    "protect", "spikes", "foresight", "perishSong", "safeguard", "futureSight", "hpRecovery", "mimic", "whirlwind", // 0x37
};
constexpr int kFirst = 4;
static_assert(std::size(kGame) == 0x40 - kFirst);

// Those for what the game has nothing like (kWeights in tools/showdown_rules/make_rules.mjs says which moves they are for)
constexpr const char* kAdded[] = {
    "stealthRock", "toxicSpikes", "stickyWeb", "hazardRemoval", "tailwind", "trickRoom", "auroraVeil", "hail", "terrain",
    "gravity", "wish", "aquaRing", "healingWish", "pivot", "taunt", "torment", "healBlock", "yawn", "knockOff", "trick",
    "abilityChange", "typeChange", "statSwap", "stockpile", "magnetRise", "otherNew",
};

// The record's flags by what they do. The game's are set for what a trainer does not do as often as for what it does
const struct {
    const char* name;
    uint32_t bit;
    bool normal; // the value when the bit is not set
} kChoices[] = { // (not 0x80 and 0x2000, by which the first and the last of its team always come: "ace" does that for any)
    { "typeMatchups", 0x1, true },       { "switchOut", 0x2, true },           { "predictSwitches", 0x4, true },
    { "randomEntry", 0x8, false },       { "randomLead", 0x10, false },        { "strongestLeads", 0x20, true },
    { "wideEntry", 0x40, false },        { "firstLeads", 0x100, false },
    { "randomAttack", 0x200, false },    { "firstMoveFirst", 0x400, false },   { "avoidSharedResistances", 0x800, true },
    { "leaveOutStrongest", 0x1000, false },    { "typeTriangle", 0x4000, false },
    { "readFoeMoves", 0x8000, false },   { "sureHits", 0x10000, true },
};

int WeightOf(const json& value, const std::string& what) {
    if (!value.is_number_integer() || value.get<int64_t>() < 0 || value.get<int64_t>() > 255)
        throw std::runtime_error(what + " must be a whole number from 0 to 255");
    return value.get<int>();
}

const json& Object(const json& at, const char* key, const std::string& who) {
    static const json none = json::object();
    if (!at.contains(key)) return none;
    if (!at[key].is_object()) throw std::runtime_error(who + "'s \"ai\" has something else than { } for \"" + key + "\"");
    return at[key];
}

// With its stages, as the simulator reckons the order of a turn in the main (items and abilities aside)
double SpeedOf(const json& mon) {
    const int stage = mon["boosts"].value("spe", 0);
    return mon["stats"].value("spe", 0) * std::max(2, 2 + stage) / (double)std::max(2, 2 - stage) * (mon.value("status", "") == "par" ? 0.5 : 1);
}

int Boosts(const json& mon, std::initializer_list<const char*> stats) {
    int sum = 0;
    for (const char* stat : stats) sum += mon["boosts"].value(stat, 0);
    return sum;
}

} // namespace

ComWeights::Settings::Settings() {
    record.fill(COM_NORMAL_WEIGHT);
    memset(record.data(), 0, kFirst);
    memset(record.data() + 0x40, 0, 4);
}

int ComWeights::Settings::Weight(const std::string& name) const {
    for (size_t i = 0; i < std::size(kGame); i++)
        if (name == kGame[i]) return record[kFirst + i];
    const auto found = added.find(name);
    return found != added.end() ? found->second : COM_NORMAL_WEIGHT;
}

ComWeights::Settings ComWeights::Read(const json& ai, const std::string& who) {
    Settings settings;
    if (!ai.is_object()) throw std::runtime_error(who + "'s \"ai\" has to be { }");
    for (auto& entry : ai.items())
        if (entry.key() != "weights" && entry.key() != "moves" && entry.key() != "choices")
            throw std::runtime_error(who + "'s \"ai\" has the key \"" + entry.key() + "\", which is not known");
    for (auto& entry : Object(ai, "weights", who).items()) {
        const std::string what = who + "'s weight \"" + entry.key() + "\"";
        const int weight = WeightOf(entry.value(), what);
        const auto own = std::find(std::begin(kGame), std::end(kGame), entry.key());
        if (own != std::end(kGame)) settings.record[kFirst + (own - kGame)] = (uint8_t)weight;
        else if (std::find(std::begin(kAdded), std::end(kAdded), entry.key()) != std::end(kAdded)) settings.added[entry.key()] = weight;
        else throw std::runtime_error(what + " is not known");
    }
    for (auto& entry : Object(ai, "moves", who).items()) {
        std::string id;
        for (unsigned char c : entry.key())
            if (isalnum(c)) id += (char)tolower(c);
        settings.moves[id] = WeightOf(entry.value(), who + "'s weight for the move " + entry.key());
    }
    uint32_t flags = 0;
    for (auto& entry : Object(ai, "choices", who).items()) {
        const auto choice = std::find_if(std::begin(kChoices), std::end(kChoices), [&](auto& c) { return entry.key() == c.name; });
        const std::string what = who + "'s choice \"" + entry.key() + "\"";
        if (choice == std::end(kChoices)) throw std::runtime_error(what + " is not known");
        if (!entry.value().is_boolean()) throw std::runtime_error(what + " must be true or false");
        if (entry.value().get<bool>() != choice->normal) flags |= choice->bit;
    }
    memcpy(settings.record.data(), &flags, sizeof flags);
    return settings;
}

int ComWeights::Use(const json& state, int side, int ownIndex, int foeIndex, const std::string& weight, const std::string& move) {
    const json &ourSide = state["sides"][side], &theirSide = state["sides"][1 - side], &field = state["field"];
    const json &own = ourSide["pokemon"][ownIndex], &foe = theirSide["pokemon"][foeIndex];
    const json &ours = ourSide["sideConditions"], &theirs = theirSide["sideConditions"];
    const auto is = [&](const char* name) { return weight == name; };
    const auto has = [](const json& mon, const char* id) { return mon["volatiles"].contains(id); };
    const auto layers = [](const json& conditions, const char* id) { return conditions.contains(id) ? conditions[id].value("layers", 1) : 0; };
    const auto reserves = [](const json& of, int active, bool fainted) {
        int count = 0;
        for (const json& mon : of["pokemon"]) count += mon["index"] != active && mon.value("fainted", false) == fainted;
        return count;
    };
    const std::string weather = field["weather"].is_object() ? field["weather"].value("id", "") : "";
    const bool snow = weather == "hail" || weather == "snow" || weather == "snowscape";
    const double share = own.value("maxhp", 1) > 0 ? own.value("hp", 0) / (double)own.value("maxhp", 1) : 0;
    const bool slower = SpeedOf(own) < SpeedOf(foe);
    constexpr int kNot = 0, kHalf = 2, kOnce = 4, kTwice = 8;

    // What lies on the foe's side is for those that come in
    if (is("stealthRock")) return !theirs.contains("stealthrock") && reserves(theirSide, foeIndex, false) ? kOnce : kNot;
    if (is("toxicSpikes")) return layers(theirs, "toxicspikes") < 2 && reserves(theirSide, foeIndex, false) ? kOnce : kNot;
    if (is("stickyWeb")) return !theirs.contains("stickyweb") && reserves(theirSide, foeIndex, false) ? kOnce : kNot;
    if (is("hazardRemoval")) {
        int count = 0;
        for (const char* id : { "spikes", "stealthrock", "toxicspikes", "stickyweb" }) count += ours.contains(id);
        return reserves(ourSide, ownIndex, false) ? count * kOnce : kNot;
    }
    if (is("tailwind")) return ours.contains("tailwind") ? kNot : slower ? kTwice : kOnce;
    if (is("trickRoom")) return slower != field["pseudoWeather"].contains("trickroom") ? kTwice : kNot;
    if (is("auroraVeil")) return snow && !ours.contains("auroraveil") ? kTwice : kNot;
    if (is("hail")) return snow ? kNot : kOnce;
    if (is("terrain")) return field["terrain"].is_object() && field["terrain"].value("id", "") == move ? kNot : kOnce;
    if (is("gravity")) return field["pseudoWeather"].contains(move) ? kNot : kOnce;
    if (is("wish")) {
        for (const json& slot : ourSide["slotConditions"])
            if (slot.contains("wish")) return kNot;
        return share <= 0.5 ? kTwice : kOnce;
    }
    if (is("aquaRing")) return has(own, move.c_str()) ? kNot : kOnce;
    if (is("healingWish")) {
        if (move == "revivalblessing") return reserves(ourSide, ownIndex, true) ? kTwice : kNot;
        return reserves(ourSide, ownIndex, false) && share <= 1 / 3.0 ? kTwice : kNot; // (the user faints)
    }
    if (is("pivot")) {
        if (move == "shedtail" && (share <= 0.5 || has(own, "substitute"))) return kNot;
        return reserves(ourSide, ownIndex, false) ? kOnce : kNot;
    }
    if (is("taunt")) return has(foe, move.c_str()) || (move == "imprison" && has(own, "imprison")) ? kNot : kOnce;
    if (is("torment") || is("healBlock")) return has(foe, is("torment") ? "torment" : "healblock") ? kNot : kOnce;
    if (is("yawn")) return has(foe, "yawn") || !foe.value("status", "").empty() || theirs.contains("safeguard") ? kNot : kOnce;
    if (is("knockOff")) {
        const std::string item = foe.value("item", "");
        const bool berry = item.size() > 5 && item.compare(item.size() - 5, 5, "berry") == 0;
        if (move == "embargo" && has(foe, "embargo")) return kNot;
        return item.empty() || (!berry && (move == "incinerate" || move == "bugbite" || move == "pluck")) ? kNot : kOnce;
    }
    if (is("trick")) return own.value("item", "") == foe.value("item", "") ? kNot : kOnce;
    if (is("abilityChange")) {
        const std::string mine = own.value("ability", ""), other = foe.value("ability", "");
        if (move == "worryseed") return other == "insomnia" ? kNot : kOnce;
        if (move == "simplebeam") return other == "simple" ? kNot : kOnce;
        if (move == "gastroacid" || move == "coreenforcer") return has(foe, "gastroacid") ? kNot : kOnce;
        return mine == other ? kNot : kOnce;
    }
    if (is("typeChange")) {
        const json &mine = own["types"], &other = foe["types"];
        const auto holds = [](const json& types, const char* type) { return std::find(types.begin(), types.end(), json(type)) != types.end(); };
        if (move == "soak") return other == json{ "Water" } ? kNot : kOnce;
        if (move == "magicpowder") return other == json{ "Psychic" } ? kNot : kOnce;
        if (move == "trickortreat") return holds(other, "Ghost") ? kNot : kOnce;
        if (move == "forestscurse") return holds(other, "Grass") ? kNot : kOnce;
        return mine == other ? kNot : kOnce;
    }
    if (is("statSwap")) {
        const auto stat = [](const json& mon, const char* name) { return mon["stats"].value(name, 0); };
        const auto gain = [&](bool good) { return good ? kOnce : kNot; };
        if (move == "powerswap") return gain(Boosts(foe, { "atk", "spa" }) > Boosts(own, { "atk", "spa" }));
        if (move == "guardswap") return gain(Boosts(foe, { "def", "spd" }) > Boosts(own, { "def", "spd" }));
        if (move == "powersplit") return gain(stat(foe, "atk") + stat(foe, "spa") > stat(own, "atk") + stat(own, "spa"));
        if (move == "guardsplit") return gain(stat(foe, "def") + stat(foe, "spd") > stat(own, "def") + stat(own, "spd"));
        if (move == "speedswap") return gain(stat(foe, "spe") > stat(own, "spe"));
        if (move == "powertrick") return gain(stat(own, "def") > stat(own, "atk"));
        const int theirsUp = Boosts(foe, { "atk", "def", "spa", "spd", "spe", "accuracy", "evasion" });
        if (move == "heartswap") return gain(theirsUp > Boosts(own, { "atk", "def", "spa", "spd", "spe", "accuracy", "evasion" }));
        return theirsUp > 2 ? kTwice : gain(theirsUp > 0); // those that take the foe's away
    }
    if (is("stockpile")) return has(own, "stockpile") && own["volatiles"]["stockpile"].value("layers", 1) >= 3 ? kNot : kOnce;
    if (is("magnetRise")) return has(move == "telekinesis" ? foe : own, move.c_str()) ? kNot : kOnce;
    if (is("otherNew")) return field["pseudoWeather"].contains(move) || has(own, move.c_str()) ? kNot : kHalf;
    // The game's own weights
    if (is("statusCure")) return own.value("status", "").empty() || (move == "psychoshift" && !foe.value("status", "").empty()) ? kNot : kOnce;
    if (is("safeguard")) return ours.contains(move) ? kNot : kOnce;
    if (is("thief")) return own.value("item", "").empty() && !own.value("lastItem", "").empty() ? kOnce : kNot; // Recycle
    if (is("hpRecovery")) return !has(own, "stockpile") || share > 0.75 ? kNot : share <= 0.5 ? kTwice : kOnce; // Swallow
    if (is("combo")) return has(own, move.c_str()) ? kNot : kOnce;
    if (is("leechSeed")) return has(foe, move.c_str()) ? kNot : kOnce; // Salt Cure
    if (is("spite")) return share <= 1 / 3.0 && slower ? kOnce : kNot; // Grudge
    return kNot;
}
