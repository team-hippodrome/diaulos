// Mods (mods.h, docs/MODS.md): reads the mod.json files and gives their Pokémon and moves to the battle's rules
// (showdown_rules.cpp) and to the simulator, and answers the game's questions about their models.
// PORT_MODS=<folder>[;<folder>...] loads mods from other places than <data>/mods. PORT_MOD_STANCE=<name> picks a stance
// for every Pokémon that has one by that name.
#include "mods.h"
#include "move_effects.h"
#include "announcer_voice.h"
#include "mod_model.h"
#include "mod_sounds.h"
#include "showdown_replay.h"
#include "showdown_rules.h"

#include <libultraship/libultraship.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>

namespace fs = std::filesystem;
using json = nlohmann::json;

extern "C" { // the game's own numbers for a move (638E0.c)
unsigned char Move_GetEffect(unsigned char move); // effect
unsigned char Move_GetPower(unsigned char move); // power
unsigned char Move_GetType(unsigned char move); // type
unsigned char Move_GetAccuracy(unsigned char move); // accuracy, of 255
unsigned char Move_GetBasePp(unsigned char move); // PP
unsigned char Move_GetEffectChance(unsigned char move); // chance of its second effect, of 255
}

namespace Mods {
namespace {

constexpr int kMoves = 251, kRecords = 280, kRecordSize = 0x14;

// What an animation curve of the game's begins with (S1_unk_D_86002F58_004_000_040_004): no channels, so the parts keep
// their places, and only the frames count
struct Curve {
    int16_t flags; // 2: stays at its last frame
    int16_t pad = 0, start = 0, loop = 0;
    uint16_t channels = 0, end;
    uint32_t data[4] = { 0, 0, 0, 0 };
};

struct Animation {
    int clip = -1;
    int impact = -1; // the frame a move lands in
    int thud = -1;   // the frame a fainting Pokémon hits the ground in
    int cry = -1;    // the frame its cry starts in (sendOut, faint)
};

struct Mon {
    std::string id;
    int basis = 0;
    ShowdownRules::Species rules;
    json simulator;
    std::optional<Port::AnnouncerModLine> sendOut; // what the announcer says
    std::shared_ptr<Model> model;
    std::vector<Curve> curves;
    std::map<std::string, Animation> animations;
    Sounds sounds;
    std::map<int, Animation> moveAnimations; // for the game's moves, by number
    std::map<std::string, Animation> laterMoveAnimations; // for moves it lacks and the mod's own, by the simulator's id
    float cameraDistance = 1, portraitScale = 1, portraitShift[3] = { 0, 0, 0 }, portraitTurn = 35;
};

struct Mod {
    std::string id, name, rules, folder;
    std::vector<Mon> species;
    std::map<std::string, json> moves;
    std::map<std::string, Port::AnnouncerModLine> moveLines; // what the announcer says, by move
    MoveEffects::Shows effects;                              // (effects.json)
};

std::vector<Mod> gMods;
bool gLoaded = false;
std::map<int, const Mon*> gBound; // the number each has in this battle
bool gHidden = false;
ShowdownRules::Rules* gRules = nullptr;

std::string Id(const std::string& name) {
    std::string id;
    for (unsigned char c : name)
        if (isalnum(c)) id += (char)tolower(c);
    return id;
}

std::string Utf8(const fs::path& path) {
    const auto text = path.u8string();
    return std::string(text.begin(), text.end());
}

[[noreturn]] void Fail(const std::string& what) {
    throw std::runtime_error(what);
}

const json& Must(const json& at, const char* key, const std::string& where) {
    if (!at.is_object() || !at.contains(key)) Fail(where + " has no \"" + key + "\"");
    return at[key];
}

// A file a mod names has to be in its own folder
std::string Inside(const fs::path& folder, const std::string& name) {
    const fs::path path = fs::u8path(name);
    if (path.empty() || path.is_absolute() || path.has_root_name() || std::find(path.begin(), path.end(), "..") != path.end())
        Fail("the file \"" + name + "\" is not in the mod's folder");
    return Utf8(folder / path);
}

// { "text": { "en": ... }, "say": { ... }, "sound": { "en": "file.wav" } }
Port::AnnouncerModLine ReadLine(const fs::path& folder, const json& entry, const std::string& where) {
    static const std::set<std::string> kLanguages = { "en", "es", "jp", "pt", "de", "ko", "fr", "it" };
    if (!entry.is_object()) Fail(where + " is not an object");
    Port::AnnouncerModLine line;
    for (auto& part : entry.items()) {
        if (part.key() != "text" && part.key() != "say" && part.key() != "sound") Fail(where + " has the key \"" + part.key() + "\", which is not known");
        for (auto& by : part.value().items()) {
            if (kLanguages.count(by.key()) == 0) Fail(where + " has the language \"" + by.key() + "\", which is not known");
            const std::string value = by.value();
            if (part.key() == "sound") line.sound[by.key()] = fs::u8path(Inside(folder, value));
            else (part.key() == "say" ? line.say : line.text)[by.key()] = value;
        }
    }
    if (line.text.count("en") == 0) Fail(where + " has no English text");
    return line;
}

int ClipOf(const Model& model, const std::string& name) {
    const int clip = model.FindClip(name);
    if (clip < 0) Fail("the model has no clip \"" + name + "\"");
    return clip;
}

Animation ReadAnimation(const Model& model, const json& entry) {
    Animation a;
    a.clip = ClipOf(model, entry.at("clip"));
    a.impact = entry.value("impactFrame", -1);
    a.thud = entry.value("thudFrame", -1);
    a.cry = entry.value("cryFrame", -1);
    const int frames = model.clips[a.clip].frames;
    if (a.impact >= std::min(frames, 255) || a.thud >= std::min(frames, 255) || a.cry >= frames) Fail("the clip \"" + model.clips[a.clip].name + "\" ends before its impact, thud or cry frame");
    return a;
}

// Without `mod` (the tech demo, src/tech_demo): the animations of single moves are left out, whose places are the game's
void ReadModel(const fs::path& folder, const Mod* mod, const json& entry, Mon& mon) {
    static std::map<std::string, std::shared_ptr<Model>> files; // (kept: the renderer knows textures by their address)
    const json& file = Must(entry, "model", mon.id);
    const std::string path = Inside(folder, Must(file, "file", mon.id + "'s model"));
    std::string error;
    mon.model = LoadGlb(path, error);
    if (mon.model == nullptr) Fail(error);
    if (mon.model->clips.empty()) Fail(path + " has no animation clips");
    files[path + "#" + mon.id] = mon.model;
    Model& model = *mon.model;

    json animations = Must(entry, "animations", mon.id);
    json moveAnimations = entry.value("moveAnimations", json::object());
    model.scale = file.value("scale", 1.0f);
    model.hover = file.value("hover", 0.0f);
    const char* wanted = getenv("PORT_MOD_STANCE");
    const json stances = entry.value("stances", json::object());
    const std::string stance = wanted != nullptr && stances.contains(wanted) ? wanted : entry.value("stance", "");
    float cameraDistance = entry.value("cameraDistance", 1.0f);
    json portrait = entry.value("portrait", json::object());
    if (!stance.empty()) {
        if (!stances.contains(stance)) Fail(mon.id + " has no stance \"" + stance + "\"");
        const json& change = stances[stance];
        animations.update(change.value("animations", json::object()));
        moveAnimations.update(change.value("moveAnimations", json::object()));
        model.hover = change.value("hover", model.hover);
        cameraDistance = change.value("cameraDistance", cameraDistance);
        portrait.update(change.value("portrait", json::object()));
    }
    if (!(model.scale > 0 && model.scale < 10000) || !(std::fabs(model.hover) < 1000)) Fail(mon.id + "'s model has a scale or hover out of range");
    for (const char* needed : { "idle", "hit", "faint", "physical" }) Must(animations, needed, mon.id + "'s animations");
    for (auto& a : animations.items()) mon.animations[a.key()] = ReadAnimation(model, a.value());
    for (auto& a : moveAnimations.items()) {
        if (mod == nullptr) break;
        const Animation animation = ReadAnimation(model, a.value());
        const int number = ShowdownReplay::FindMove(a.key());
        if (number >= 1 && number <= kMoves) mon.moveAnimations[number] = animation;
        else mon.laterMoveAnimations[Id(a.key())] = animation; // (Apply says if nobody knows it)
    }
    for (const char* looped : { "idle", "sleep" })
        if (mon.animations.count(looped)) model.loops[mon.animations[looped].clip] = true;
    for (size_t i = 0; i < model.clips.size(); i++) {
        Curve curve{};
        curve.flags = model.loops[i] ? 0 : 2;
        curve.end = (uint16_t)model.clips[i].frames;
        mon.curves.push_back(curve);
    }

    for (const json& effect : entry.value("modelEffects", json::array())) {
        const std::string type = effect.at("type");
        if (type != "showDuring" && type != "hideDuring") {
            fprintf(stderr, "[mods] %s: the model effect \"%s\" is not drawn yet\n", mon.id.c_str(), type.c_str());
            continue;
        }
        const int clip = ClipOf(model, effect.at("clip"));
        const auto frames = effect.value("frames", std::array<int, 2>{ 0, 0x7FFF });
        bool found = false;
        for (Mesh& mesh : model.meshes) {
            if (mesh.name != effect.at("mesh").get<std::string>()) continue;
            (type == "showDuring" ? mesh.shown : mesh.hidden).push_back({ clip, frames });
            found = true;
        }
        if (!found) Fail("the model has no mesh \"" + effect["mesh"].get<std::string>() + "\"");
    }

    // the places the game asks a model for: effects start or land there
    static const std::map<std::string, std::vector<int>> kPlaces = { { "rightHand", { 1 } }, { "leftHand", { 2 } }, { "feet", { 3, 4, 5, 6 } }, { "mouth", { 7 } },
                                                                    { "tail", { 8 } }, { "head", { 9 } }, { "body", { 10 } }, { "headTop", { 11 } }, { "center", { 100 } } };
    static const std::map<std::string, std::string> kInstead = { { "rightHand", "mouth" }, { "leftHand", "mouth" }, { "feet", "center" }, { "mouth", "head" }, { "tail", "center" },
                                                                 { "body", "center" }, { "headTop", "head" } };
    const json points = Must(entry, "attachPoints", mon.id);
    for (auto& place : kPlaces) {
        std::string name = place.first;
        while (!points.contains(name)) {
            if (kInstead.count(name) == 0) Fail(mon.id + "'s attachPoints have no \"" + name + "\"");
            name = kInstead.at(name);
        }
        const std::vector<std::string> bones = points[name].is_array() ? points[name].get<std::vector<std::string>>() : std::vector<std::string>{ points[name] };
        for (size_t i = 0; i < place.second.size() && !bones.empty(); i++) {
            const int node = model.FindNode(bones[i % bones.size()]);
            if (node < 0) Fail("the model has no bone \"" + bones[i % bones.size()] + "\"");
            model.anchors.push_back({ place.second[i], node });
        }
    }
    for (auto& name : points.items())
        if (kPlaces.count(name.key()) == 0) Fail("\"" + name.key() + "\" is not an attach point");

    mon.cameraDistance = cameraDistance;
    if (!(mon.cameraDistance >= 0.2f && mon.cameraDistance <= 2.5f)) Fail(mon.id + "'s cameraDistance is not from 0.2 to 2.5");
    mon.portraitScale = std::clamp(portrait.value("zoom", 1.0f), 0.1f, 10.0f);
    mon.portraitTurn = std::clamp(portrait.value("turn", mon.portraitTurn), -179.0f, 179.0f);
    const auto shift = portrait.value("shift", std::array<float, 3>{ 0, 0, 0 });
    std::copy(shift.begin(), shift.end(), mon.portraitShift);
}

float Volume(const json& entry, const std::string& where) {
    const float volume = entry.value("volume", 1.0f);
    if (!(volume >= 0 && volume <= 4)) Fail(where + " has a volume that is not from 0 to 4");
    return volume;
}

// "cry" and "sounds". A recording that is missing or broken is only left out: the Pokémon is playable without it
void ReadSounds(const fs::path& folder, const json& entry, Mon& mon) {
    std::map<std::string, std::shared_ptr<const Sound>> files;
    const auto load = [&](const json& name) {
        const std::string path = Inside(folder, name);
        const auto known = files.find(path);
        if (known != files.end()) return known->second;
        std::string error;
        const std::shared_ptr<const Sound> sound = LoadSound(path, error);
        if (sound == nullptr) fprintf(stderr, "[mods] %s: a sound is left out: %s\n", mon.id.c_str(), error.c_str());
        return files[path] = sound;
    };
    if (entry.contains("cry")) {
        const json& cry = entry["cry"];
        static const std::set<std::string> kKeys = { "file", "faint", "volume" };
        for (auto& key : cry.items())
            if (kKeys.count(key.key()) == 0) Fail(mon.id + "'s cry has the key \"" + key.key() + "\", which is not known");
        mon.sounds.cry = load(Must(cry, "file", mon.id + "'s cry"));
        if (cry.contains("faint")) mon.sounds.faint = load(cry["faint"]);
        mon.sounds.volume = Volume(cry, mon.id + "'s cry");
    }
    const auto sendOut = mon.animations.find("sendOut");
    if (sendOut != mon.animations.end()) mon.sounds.sendOutFrame = sendOut->second.cry;
    mon.sounds.faintFrame = mon.animations.at("faint").cry;
    for (const json& sound : entry.value("sounds", json::array())) {
        const std::string where = mon.id + "'s sound";
        ClipSound s;
        const std::string clip = Must(sound, "clip", where);
        s.clip = ClipOf(*mon.model, clip);
        s.frame = sound.value("frame", 0);
        if (s.frame < 0 || s.frame >= mon.model->clips[s.clip].frames) Fail("the clip \"" + clip + "\" has no frame " + std::to_string(s.frame) + " for a sound");
        s.volume = Volume(sound, where);
        s.sound = load(Must(sound, "file", where));
        if (s.sound != nullptr) mon.sounds.clips.push_back(s);
    }
}

Mon ReadSpecies(const fs::path& folder, const Mod& mod, const std::string& id, const json& entry) {
    Mon mon;
    mon.id = id;
    const std::string name = Must(entry, "name", id);
    if (Id(name) != id) Fail("the species \"" + id + "\" has another name: \"" + name + "\"");
    if (ShowdownReplay::FindSpecies(name) != 0) Fail("\"" + name + "\" is a Pokémon of the game's");
    const std::string basis = Must(entry, "basis", id);
    mon.basis = ShowdownReplay::FindSpecies(basis);
    if (mon.basis == 0) Fail(id + "'s basis \"" + basis + "\" is not a Pokémon of the game's");
    mon.rules.name = name;
    mon.rules.types = Must(entry, "types", id).get<std::vector<std::string>>();
    if (mon.rules.types.empty() || mon.rules.types.size() > 2) Fail(id + " has to have one or two types");
    for (const std::string& type : mon.rules.types)
        if (ShowdownRules::TypeId(type) < 0) Fail("\"" + type + "\" is not a type");
    mon.rules.abilities = Must(entry, "abilities", id).get<std::vector<std::string>>();
    mon.rules.weight = Must(entry, "weight", id);
    const json& stats = Must(entry, "baseStats", id);
    json table;
    for (const char* stat : { "hp", "atk", "def", "spa", "spd", "spe" }) {
        table[stat] = stats.is_array() ? stats.at(table.size()).get<int>() : Must(stats, stat, id + "'s baseStats").get<int>();
        if (table[stat] < 1 || table[stat] > 255) Fail(id + "'s base stats have to be from 1 to 255");
    }
    mon.rules.baseStats = { table["hp"], table["atk"], table["def"], table["spe"], table["spa"], table["spd"] };
    json abilities;
    for (size_t i = 0; i < mon.rules.abilities.size() && i < 3; i++) abilities[i == 2 ? "H" : std::to_string(i)] = mon.rules.abilities[i];
    mon.simulator = { { "name", name }, { "types", mon.rules.types }, { "baseStats", table }, { "abilities", abilities }, { "weightkg", mon.rules.weight }, { "learnset", entry.value("learnset", json::array()) } };
    if (entry.contains("announcer")) {
        const json& announcer = entry["announcer"];
        mon.sendOut = ReadLine(folder, Must(announcer, "sendOut", id + "'s announcer"), id + "'s sendOut line");
        if (announcer.size() != 1) Fail(id + "'s announcer has more than \"sendOut\"");
    }
    ReadModel(folder, &mod, entry, mon);
    ReadSounds(folder, entry, mon);
    return mon;
}

// The move panels have room for three lines of 27 letters. They break the text at its spaces themselves
void CheckDescription(const json& value, const std::string& id) {
    constexpr size_t kLetters = 27, kLines = 3;
    if (!value.is_string()) Fail("the description of the move \"" + id + "\" is not a text");
    const std::string text = value;
    if (text.find_first_of("<\\\n") != std::string::npos) Fail("the description of the move \"" + id + "\" cannot have <, \\ or line breaks");
    size_t lines = 1, line = 0;
    for (size_t at = 0; at < text.size();) {
        const size_t end = std::min(text.find(' ', at), text.size());
        const size_t letters = std::count_if(text.begin() + at, text.begin() + end, [](char c) { return (c & 0xC0) != 0x80; });
        if (line > 0 && line + 1 + letters > kLetters) {
            lines++;
            line = 0;
        }
        line += (line > 0) + letters;
        if (line > kLetters || lines > kLines) Fail("the description of the move \"" + id + "\" does not fit in three lines of 27 letters");
        at = end + 1;
    }
}

Mod ReadMod(const fs::path& folder) {
    std::ifstream in(folder / "mod.json", std::ios::binary);
    if (!in) Fail("there is no mod.json");
    const json file = json::parse(in);
    if (file.value("format", 0) != 1) Fail("\"format\" is not 1");
    Mod mod;
    mod.id = file.value("id", "");
    mod.name = file.value("name", Utf8(folder.filename()));
    mod.folder = Utf8(folder);
    mod.rules = Must(file, "rules", "the mod");
    const json moves = file.value("moves", json::object()), species = file.value("species", json::object());
    static const std::set<std::string> kKeys = { "base", "name", "type", "category", "power", "accuracy", "pp", "effectsFrom", "secondary", "announcer", "description", "animation" };
    for (auto& move : moves.items()) {
        const std::string name = Must(move.value(), "name", move.key());
        if (Id(name) != move.key()) Fail("the move \"" + move.key() + "\" has another name: \"" + name + "\"");
        if (ShowdownReplay::FindMove(name) != 0) Fail("\"" + name + "\" is a move of the game's");
        Must(move.value(), "base", move.key());
        for (auto& key : move.value().items())
            if (kKeys.count(key.key()) == 0) Fail("the move \"" + move.key() + "\" has the key \"" + key.key() + "\", which is not known");
        if (move.value().contains("animation")) fprintf(stderr, "[mods] %s: the \"animation\" of %s belongs in effects.json, and is not read here\n", mod.name.c_str(), move.key().c_str());
        if (move.value().contains("description")) CheckDescription(move.value()["description"], move.key());
        mod.moves[move.key()] = move.value();
        if (move.value().contains("announcer")) {
            mod.moveLines[move.key()] = ReadLine(folder, move.value()["announcer"], move.key() + "'s announcer line");
        }
    }
    for (auto& mon : species.items()) mod.species.push_back(ReadSpecies(folder, mod, mon.key(), mon.value()));
    mod.effects = MoveEffects::Read(mod.folder);
    return mod;
}

void LoadAll() {
    if (gLoaded) return;
    gLoaded = true;
    for (const std::string& name : Folders()) {
        const fs::path folder = fs::u8path(name);
        std::error_code error;
        if (!fs::exists(folder / "mod.json", error)) continue; // (another kind of mod)
        try {
            gMods.push_back(ReadMod(folder));
            fprintf(stderr, "[mods] %s: %zu Pokémon, %zu moves\n", gMods.back().name.c_str(), gMods.back().species.size(), gMods.back().moves.size());
        } catch (const std::exception& e) {
            fprintf(stderr, "[mods] %s is left out: %s\n", name.c_str(), e.what());
        }
    }
}

const Mon* MonOf(int number) {
    if (gHidden || gBound.empty()) return nullptr;
    const auto it = gBound.find(number);
    return it != gBound.end() ? it->second : nullptr;
}

const Mon* Find(const std::string& id) {
    for (const Mod& mod : gMods) {
        if (gRules == nullptr || mod.rules != "gen" + std::to_string(gRules->gen)) continue;
        for (const Mon& mon : mod.species)
            if (mon.id == id) return &mon;
    }
    return nullptr;
}

// A mod's move for the screen and the menus: its base's numbers and its own changes. The simulator has the last word
ShowdownRules::Move RulesOf(const std::string& id, const json& entry, const ShowdownRules::Rules& rules) {
    const std::string base = Id(entry.at("base"));
    const auto known = rules.moves.find(base);
    if (known == rules.moves.end()) Fail("the move \"" + id + "\" has a base that does not exist: \"" + base + "\"");
    ShowdownRules::Move move = known->second;
    if (const uint8_t n = (uint8_t)ShowdownReplay::FindMove(base); n != 0) { // what the rules leave to the game
        if (move.power < 0) move.power = Move_GetPower(n);
        if (move.accuracy < 0) move.accuracy = Move_GetAccuracy(n);
        if (move.pp < 0) move.pp = Move_GetBasePp(n);
        if (move.chance < 0) move.chance = Move_GetEffectChance(n);
        if (move.effects.empty()) move.effects = { Move_GetEffect(n) };
    }
    move.name = entry.at("name");
    move.description = entry.value("description", move.description); // (else Showdown's, of its base)
    if (entry.contains("type")) {
        const int type = ShowdownRules::TypeId(entry["type"]);
        if (type < 0) Fail("the move \"" + id + "\" has no such type");
        move.type = (uint8_t)type;
    }
    if (entry.contains("category")) move.physical = entry["category"] == "Physical";
    move.power = entry.value("power", move.power);
    move.pp = entry.value("pp", move.pp);
    if (entry.contains("accuracy")) move.accuracy = entry["accuracy"].is_boolean() ? 255 : entry["accuracy"].get<int>() * 255 / 100;
    return move;
}

// Adds mods to the simulator's data for one set of rules. Runs in Node ahead of the simulator, with `mods` and `format`
// set in front of it. The moves are put together from the simulator's own
const char* const kScript = R"JS(
const path = require('path');
const { Dex, toID } = require(path.join(path.dirname(process.argv[1]), 'dist', 'sim', 'dex.js'));
const dex = Dex.forFormat(format);
const data = dex.data;
// what a move is, as against what it does
const PLAIN = new Set(['num', 'name', 'type', 'basePower', 'accuracy', 'pp', 'category', 'target', 'flags', 'desc', 'shortDesc',
	'contestType', 'zMove', 'maxMove', 'isNonstandard', 'gen', 'inherit', 'isZ', 'isMax', 'noPPBoosts', 'realMove']);

// a copy whose code and data name the new move where they named the old one
function renamed(value, from, to) {
	if (typeof value === 'function') {
		const text = value.toString();
		const changed = text.replace(new RegExp(`(['"\`])${from}\\1`, 'g'), `'${to}'`);
		if (changed === text) return value;
		try {
			return (0, eval)(`(${changed})`);
		} catch {
			return Object.values((0, eval)(`({${changed}})`))[0]; // a method
		}
	}
	if (Array.isArray(value)) return value.map(v => renamed(v, from, to));
	if (value && typeof value === 'object') {
		return Object.fromEntries(Object.entries(value).map(([k, v]) => [k, renamed(v, from, to)]));
	}
	return value === from ? to : value;
}

function stop(why) {
	console.error(`[mods] ${why}`);
	process.exit(1);
}

for (const mod of mods) {
	for (const [id, entry] of Object.entries(mod.moves)) {
		const baseId = toID(entry.base);
		if (!data.Moves[baseId]) stop(`${id}: the base ${entry.base} is not a move`);
		const move = renamed({ ...data.Moves[baseId] }, baseId, id);
		const source = {};
		for (const other of entry.effectsFrom || []) {
			const otherId = toID(other);
			if (!data.Moves[otherId]) stop(`${id}: ${other} is not a move`);
			for (const [key, value] of Object.entries(renamed({ ...data.Moves[otherId] }, otherId, id))) {
				if (PLAIN.has(key) || value === null || value === undefined || value === 0 || value === false) continue;
				if (move[key]) {
					stop(`${id}: ${source[key] || entry.base} and ${other} both say what "${key}" is, so their effects cannot be joined`);
				}
				move[key] = value;
				source[key] = other;
			}
		}
		for (const [from, to] of [['type', 'type'], ['category', 'category'], ['power', 'basePower'], ['accuracy', 'accuracy'], ['pp', 'pp']]) {
			if (entry[from] !== undefined) move[to] = entry[from];
		}
		if (entry.secondary) {
			delete move.secondary;
			move.secondaries = entry.secondary.map(({ effect, chance, boosts, self }) => {
				const out = { chance };
				if (boosts) out.boosts = boosts;
				if (self) out.self = self;
				if (effect) out[['brn', 'par', 'psn', 'tox', 'slp', 'frz'].includes(effect) ? 'status' : 'volatileStatus'] = effect;
				return out;
			});
		}
		move.name = entry.name;
		move.num = 0;
		move.gen = dex.gen;
		delete move.isNonstandard;
		data.Moves[id] = move;
	}
	for (const [id, { learnset, ...species }] of Object.entries(mod.species)) {
		data.Pokedex[id] = { num: 0, gen: dex.gen, heightm: 1, color: 'Brown', eggGroups: ['Field'], ...species };
		data.FormatsData[id] = {};
		data.Learnsets[id] = { learnset: Object.fromEntries(learnset.map(move => [toID(move), [`${dex.gen}L1`]])) };
	}
}
)JS";

} // namespace

const Model* ModelOf(int species) {
    const Mon* mon = MonOf(species);
    return mon != nullptr ? mon->model.get() : nullptr;
}

const Sounds* SoundsOf(int species) {
    const Mon* mon = MonOf(species);
    return mon != nullptr ? &mon->sounds : nullptr;
}

bool Loops(int species, int clip) {
    const Model* model = ModelOf(species);
    return model != nullptr && clip >= 0 && clip < (int)model->loops.size() && model->loops[clip];
}

void Apply(ShowdownRules::Rules& rules) {
    Unbind();
    gRules = nullptr;
    if (rules.native) return;
    LoadAll();
    gRules = &rules;
    const std::string name = "gen" + std::to_string(rules.gen);
    for (Mod& mod : gMods) {
        if (mod.rules != name) continue;
        for (auto it = mod.moves.begin(); it != mod.moves.end();) {
            try {
                rules.moves[it->first] = RulesOf(it->first, it->second, rules);
                ++it;
            } catch (const std::exception& e) {
                fprintf(stderr, "[mods] %s: %s\n", mod.name.c_str(), e.what());
                it = mod.moves.erase(it);
            }
        }
        for (const Mon& mon : mod.species) {
            rules.species[mon.id] = mon.rules;
            static std::set<std::string> said;
            for (const auto& own : mon.laterMoveAnimations)
                if (rules.moves.count(own.first) == 0 && rules.calledMoves.count(own.first) == 0 && said.insert(mod.id + "/" + mon.id + "/" + own.first).second)
                    fprintf(stderr, "[mods] %s: %s has an animation for the move \"%s\", which does not exist in %s\n", mod.name.c_str(), mon.id.c_str(), own.first.c_str(), name.c_str());
        }
    }
}

bool Loaded(const std::string& id) {
    LoadAll();
    return std::any_of(gMods.begin(), gMods.end(), [&](const Mod& mod) { return mod.id == id; });
}

std::string SimulatorScript(const std::string& folder) {
    if (gRules == nullptr) return "";
    json mods = json::array();
    for (const Mod& mod : gMods) {
        if (mod.rules != "gen" + std::to_string(gRules->gen)) continue;
        json species = json::object();
        for (const Mon& mon : mod.species) species[mon.id] = mon.simulator;
        mods.push_back({ { "species", species }, { "moves", mod.moves } });
    }
    if (mods.empty()) return "";
    const std::string path = Utf8(fs::u8path(folder) / "mods.js");
    std::ofstream out(fs::u8path(path), std::ios::binary | std::ios::trunc);
    out << "'use strict';\nconst format = " << json(gRules->format).dump() << ";\nconst mods = " << mods.dump() << ";\n" << kScript;
    return out.good() ? path : "";
}

std::vector<ShowPokemon> ListForShow(const std::string& folder) {
    std::vector<ShowPokemon> list;
    std::string text;
    if (!ReadModFile(Utf8(fs::u8path(folder) / "mod.json"), text)) return list; // (another kind of mod)
    try {
        const json file = json::parse(text), species = file.value("species", json::object());
        if (file.value("format", 0) != 1) Fail("\"format\" is not 1");
        for (auto& entry : species.items()) list.push_back({ entry.key(), Must(entry.value(), "name", entry.key()), folder });
    } catch (const std::exception& e) {
        fprintf(stderr, "[mods] %s is left out: %s\n", folder.c_str(), e.what());
        list.clear();
    }
    return list;
}

bool LoadForShow(ShowPokemon& pokemon) {
    const fs::path folder = fs::u8path(pokemon.folder);
    try {
        std::string text;
        if (!ReadModFile(Utf8(folder / "mod.json"), text)) Fail("there is no mod.json");
        const json file = json::parse(text);
        Mon mon;
        mon.id = pokemon.id;
        ReadModel(folder, nullptr, file.at("species").at(pokemon.id), mon);
        const auto part = [&](const char* name, const char* otherwise) {
            const auto it = mon.animations.find(name);
            return it != mon.animations.end() ? it->second : mon.animations.at(otherwise);
        };
        pokemon.idle = part("idle", "idle").clip;
        pokemon.hit = part("hit", "hit").clip;
        pokemon.arrive = part("sendOut", "idle").clip;
        const Animation attack = part("physical", "physical");
        pokemon.attack = attack.clip;
        pokemon.impact = attack.impact >= 0 ? attack.impact : mon.model->clips[attack.clip].frames / 2;
        pokemon.model = mon.model;
        return true;
    } catch (const std::exception& e) {
        fprintf(stderr, "[mods] %s cannot be shown: %s\n", pokemon.id.c_str(), e.what());
        return false;
    }
}

const std::vector<std::string>& Folders() {
    static const std::vector<std::string> found = [] {
        std::vector<std::string> folders;
        std::error_code error;
        for (auto& entry : fs::directory_iterator(fs::u8path(Ship::Context::GetPathRelativeToAppDirectory("mods")), error))
            if (entry.is_directory(error)) folders.push_back(Utf8(entry.path()));
        std::sort(folders.begin(), folders.end());
        if (const char* more = getenv("PORT_MODS"); more != nullptr) {
            const std::string list = more;
            for (size_t at = 0; at <= list.size();) {
                const size_t end = std::min(list.find(';', at), list.size());
                if (end > at) folders.push_back(list.substr(at, end - at));
                at = end + 1;
            }
        }
        return folders;
    }();
    return found;
}

std::vector<Port::AnnouncerModLine> AnnouncerLines() {
    std::vector<Port::AnnouncerModLine> lines;
    for (const std::string& name : Folders()) {
        const fs::path folder = fs::u8path(name);
        std::string text;
        if (!ReadModFile(Utf8(folder / "mod.json"), text)) continue;
        try {
            const json file = json::parse(text);
            const json species = file.value("species", json::object()), moves = file.value("moves", json::object());
            for (auto& mon : species.items())
                if (mon.value().contains("announcer")) lines.push_back(ReadLine(folder, mon.value()["announcer"].at("sendOut"), mon.key()));
            for (auto& move : moves.items())
                if (move.value().contains("announcer")) lines.push_back(ReadLine(folder, move.value()["announcer"], move.key()));
        } catch (const std::exception&) {
            // (a mistake in a mod is reported when a battle loads it)
        }
    }
    return lines;
}

std::shared_ptr<const MoveEffects::Show> EffectsOf(const std::string& move, const std::string& user) {
    std::shared_ptr<const MoveEffects::Show> found;
    const bool known = ShowdownReplay::FindMove(move) != 0;
    for (const Mod& mod : gMods) {
        if (gRules == nullptr || mod.rules != "gen" + std::to_string(gRules->gen)) continue;
        const auto show = mod.effects.find(move);
        if (show == mod.effects.end()) continue;
        if (std::any_of(mod.species.begin(), mod.species.end(), [&](const Mon& mon) { return mon.id == user; })) return show->second;
        if (!known && found == nullptr) found = show->second;
    }
    return found;
}

std::string FileIn(const std::string& folder, const std::string& name) {
    return Inside(fs::u8path(folder), name);
}

void BindMove(int number, const std::string& id) {
    for (const Mod& mod : gMods) {
        const auto line = mod.moveLines.find(id);
        if (gRules == nullptr || mod.rules != "gen" + std::to_string(gRules->gen) || line == mod.moveLines.end()) continue;
        Port::SetAnnouncerModLine(Port::AnnouncerMoveLine(number), line->second);
    }
}

int PreferredNumber(const std::string& id) {
    const Mon* mon = Find(id);
    return mon != nullptr ? mon->basis : 0;
}

void Bind(int number, const std::string& id) {
    const Mon* mon = Find(id);
    if (mon == nullptr) return;
    gBound[number] = mon;
    if (mon->sendOut) Port::SetAnnouncerModLine(Port::AnnouncerSpeciesLine(number), *mon->sendOut);
}

void Hide(bool hidden) {
    gHidden = hidden;
}

void Unbind() {
    StopSounds();
    gBound.clear();
    Port::ClearAnnouncerModLines();
}

} // namespace Mods

using namespace Mods;

extern "C" int Port_ModBasis(int species) {
    const Mon* mon = MonOf(species);
    return mon != nullptr ? mon->basis : species;
}

extern "C" int Port_ModHasModel(int species) {
    return MonOf(species) != nullptr;
}

extern "C" int Port_ModIdleClip(int species, int otherwise) {
    const Mon* mon = MonOf(species);
    return mon != nullptr ? mon->animations.at("idle").clip : otherwise;
}

extern "C" void* Port_ModCurve(int species, int clip) {
    const Mon* mon = MonOf(species);
    if (mon == nullptr) return nullptr;
    return (void*)&mon->curves[std::clamp(clip, 0, (int)mon->curves.size() - 1)];
}

static float MiddleOf(const Mon& mon) {
    float low[3], high[3];
    Bounds(*mon.model, mon.animations.at("idle").clip, 0, low, high);
    return (low[1] + high[1]) / 2;
}

static const Animation& Named(const Mon& mon, const char* name, const Animation& instead) {
    const auto it = mon.animations.find(name);
    return it != mon.animations.end() ? it->second : instead;
}

// The one for a move that has none of its own
static const Animation& AnimationFor(const Mon& mon, int power, bool isPhysical) {
    const Animation& physical = Named(mon, "physical", mon.animations.at("idle"));
    const Animation& special = Named(mon, "special", physical);
    return power == 0 ? Named(mon, "status", special) : isPhysical ? physical : special;
}

static void SetImpact(unsigned char* record, const Animation& animation, int end, int impact) { // `end`, `impact`: the basis's
    if (animation.impact < 0) return;
    if (end != 0) record[10] = (unsigned char)std::clamp(end + animation.impact - impact, animation.impact, 255);
    record[11] = (unsigned char)animation.impact;
}

static std::map<int, std::array<std::array<unsigned char, 2>, kMoves>> gBasisTimes; // by species: end and impact of its basis's moves

extern "C" void Port_ModRecords(int species, unsigned char* records) {
    const Mon* mon = MonOf(species);
    if (mon == nullptr) return;
    const Animation &idle = mon->animations.at("idle"), &sleep = Named(*mon, "sleep", idle), &hit = Named(*mon, "hit", idle), &faint = Named(*mon, "faint", idle),
                    &sendOut = Named(*mon, "sendOut", idle), &physical = Named(*mon, "physical", idle), &special = Named(*mon, "special", physical);
    const float middle = MiddleOf(*mon);
    for (int row = 0; row < kRecords; row++) {
        unsigned char* r = records + row * kRecordSize;
        const Animation* a = &idle;
        if (row < kMoves) {
            const uint8_t move = (uint8_t)(row + 1);
            const auto own = mon->moveAnimations.find(move);
            const int kind = gRules != nullptr && gRules->moveData[move] != nullptr ? gRules->moveData[move]->physical : -1;
            a = own != mon->moveAnimations.end() ? &own->second : &AnimationFor(*mon, Move_GetPower(move), kind >= 0 ? kind != 0 : Move_GetType(move) < 20);
            gBasisTimes[species][row] = { r[10], r[11] };
        } else if (row == 252) {
            a = &sendOut;
        } else if (row == 253 || row == 263) {
            a = &faint;
        } else if (row == 254 || row == 269) {
            a = &hit;
        } else if (row == 256 || row == 259) {
            a = &physical;
        } else if (row == 258) {
            a = &special;
        } else if (row == 261) {
            a = &sleep;
        } else if (r[0] == 0xFF) {
            continue;
        }
        r[0] = (unsigned char)a->clip;
        r[1] = 0xFF; // no track of blinking eyes and the like
        r[6] = 0;    // from its first frame
        if (row == 253 || row == 263) // the camera goes down with it, but not into the ground, if its basis falls from higher up
            for (int k : { 13, 17 }) r[k] = (unsigned char)(signed char)std::max<int>((signed char)r[k], -(int)middle);
        for (int k : { 15, 19 }) r[k] = (unsigned char)std::clamp(r[k] * mon->cameraDistance, 0.0f, 255.0f);
        SetImpact(r, *a, r[10], r[11]);
        if (row == 252 && r[10] != 0) r[10] = (unsigned char)std::min<int>(r[10], mon->model->clips[a->clip].frames);
        if (row == 253 && a->thud >= 0) r[10] = (unsigned char)a->thud;
    }
}

namespace Mods {
bool LaterMoveRecord(int species, const std::string& move, int shown, unsigned char* record) {
    const Mon* mon = MonOf(species);
    if (mon == nullptr || gRules == nullptr || shown < 1 || shown > kMoves || ShowdownReplay::FindMove(move) != 0) return false;
    const auto times = gBasisTimes.find(species);
    if (times == gBasisTimes.end()) return false;
    const Animation* a = nullptr;
    const auto own = mon->laterMoveAnimations.find(move);
    if (own != mon->laterMoveAnimations.end()) a = &own->second;
    for (const Mod& mod : gMods) { // a mod's move without one has its base's
        const auto entry = mod.moves.find(move);
        if (a != nullptr || entry == mod.moves.end() || mod.rules != "gen" + std::to_string(gRules->gen)) continue;
        const std::string base = Id(entry->second.at("base"));
        const auto game = mon->moveAnimations.find(ShowdownReplay::FindMove(base));
        const auto later = mon->laterMoveAnimations.find(base);
        if (game != mon->moveAnimations.end()) a = &game->second;
        else if (later != mon->laterMoveAnimations.end()) a = &later->second;
    }
    if (a == nullptr) {
        constexpr int kPound = 1; // what stands in for a move that looks like no other
        if (shown != kPound && mon->moveAnimations.count(shown)) return false; // it looks like this one
        auto rules = gRules->moves.find(move);
        if (rules == gRules->moves.end() && (rules = gRules->calledMoves.find(move)) == gRules->calledMoves.end()) return false;
        a = &AnimationFor(*mon, rules->second.power, rules->second.physical >= 0 ? rules->second.physical != 0 : rules->second.type < 20);
    }
    const auto& [end, impact] = times->second[shown - 1];
    record[0] = (unsigned char)a->clip;
    record[10] = end;
    record[11] = impact;
    SetImpact(record, *a, end, impact);
    return true;
}
} // namespace Mods

extern "C" void Port_ModView(int species, float* scales, float* closeUp) {
    const Mon* mon = MonOf(species);
    if (mon == nullptr) return;
    const float middle = MiddleOf(*mon);
    closeUp[1] += middle - scales[5];
    scales[5] = middle;
    scales[1] *= mon->cameraDistance;
    closeUp[3] *= mon->cameraDistance;
}

// The head and what is around it, about as much as the game shows of its own
struct Framing {
    float size = 1, middle[3] = { 0, 0, 0 };
};
static const Framing& FramingOf(const Mon& mon) {
    static std::map<const Mon*, Framing> known;
    auto it = known.find(&mon);
    if (it != known.end()) return it->second;
    const Model& model = *mon.model;
    const int clip = mon.animations.at("idle").clip;
    float low[3], high[3];
    Bounds(model, clip, 0, low, high);
    std::array<float, 3> head{}, center{};
    for (auto& [anchor, node] : model.anchors) {
        if (anchor == 9) head = NodePlace(model, clip, 0, node);
        if (anchor == 100) center = NodePlace(model, clip, 0, node);
    }
    Framing f;
    f.size = std::max({ high[1] - low[1], (high[0] - low[0]) * 0.8f, (high[2] - low[2]) * 0.6f, 1.0f }) / mon.portraitScale;
    for (int k = 0; k < 3; k++) f.middle[k] = head[k] * 0.9f + center[k] * 0.1f + mon.portraitShift[k] * model.scale;
    return known.emplace(&mon, f).first->second;
}

extern "C" int Port_ModPortrait(int species, float* offset, float* scale, short* turn) {
    const Mon* mon = MonOf(species);
    if (mon == nullptr) return 0;
    const Framing& f = FramingOf(*mon);
    *scale = 460.0f / f.size;
    for (int k = 0; k < 3; k++) offset[k] = -*scale * f.middle[k] + (k == 1 ? 100.0f : 0); // (the picture's middle is above the model's place)
    *turn = (short)std::lround(mon->portraitTurn * (65536.0f / 360.0f));
    return 1;
}

extern "C" int Port_ModBattlePortrait(int species, int side, float* middle, float* distance, short* turn) {
    const Mon* mon = MonOf(species);
    if (mon == nullptr) return 0;
    const Framing& f = FramingOf(*mon);
    std::copy(f.middle, f.middle + 3, middle);
    *distance = f.size * 3.2f;
    *turn = (short)std::lround((side == 0 ? -mon->portraitTurn : mon->portraitTurn) * (65536.0f / 360.0f));
    return 1;
}
