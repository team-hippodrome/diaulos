// Reads a mod's effects.json (docs/MODS.md; move_effects.h). Hippikon's editor writes these files and shows them by the
// same rules (stable/src/move_show.cpp there).
#include "effect_film.h"
#include "mod_model.h"
#include "mods.h"
#include "move_effects.h"
#include "showdown_replay.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace MoveEffects {
namespace {

constexpr const char* kPhases[] = { "startup", "impact", "charge" };

std::vector<const Effect*> gNumbers; // (shows stay for as long as the program runs)

[[noreturn]] void Fail(const std::string& what) {
    throw std::runtime_error(what);
}

int Move(const json& name) {
    if (!name.is_string()) Fail("a move has to be a name, not " + name.dump());
    const int move = ShowdownReplay::FindMove(name);
    if (move < 1 || move > 251) Fail("the game has no move \"" + name.get<std::string>() + "\"");
    return move;
}

double Number(const json& at, const char* key, double otherwise, double least, double most) {
    if (!at.contains(key)) return otherwise;
    if (!at[key].is_number()) Fail(std::string("\"") + key + "\" is not a number");
    return std::clamp(at[key].get<double>(), least, most);
}

int Color(const std::string& text) {
    if (text.size() != 7 || text[0] != '#' || text.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos)
        Fail("\"" + text + "\" is not a color like #3C96FF");
    return std::stoi(text.substr(1), nullptr, 16);
}

class Reader {
  public:
    Reader(const std::string& folder, const std::string& move) : mFolder(folder), mMove(move) {}

    std::shared_ptr<const Show> Read(const json& entry) {
        if (!entry.is_object() || !entry.contains("animation") || !entry["animation"].is_object()) Fail("it has no \"animation\"");
        const json& animation = entry["animation"];
        auto show = std::make_shared<Show>();
        show->name = mMove;
        if (!animation.contains("from")) Fail("it has no \"from\", the move it starts from");
        show->from = Move(animation["from"]);
        show->motion = Borrowed(animation, "motion", show->from);
        for (int phase = 0; phase < PORT_EFFECTS_PHASES; phase++) {
            const json block = animation.value(kPhases[phase], json::object());
            if (!block.is_object()) Say(std::string("\"") + kPhases[phase] + "\" is not an object");
            show->sound[phase] = Borrowed(block, "sound", show->from);
            show->camera[phase] = Borrowed(block, "camera", phase == PORT_EFFECTS_CHARGE ? 0 : show->from);
            if (!block.is_object() || !block.contains("effects")) {
                auto whole = std::make_unique<Effect>();
                whole->plays = whole->phase = phase, whole->from = show->from;
                show->effects.push_back(std::move(whole));
                continue;
            }
            if (!block["effects"].is_array()) Say(std::string("the \"effects\" of \"") + kPhases[phase] + "\" are not a list");
            else for (size_t i = 0; i < block["effects"].size(); i++) Add(*show, phase, i, block["effects"][i]);
        }
        for (const auto& [effect, other] : mBeams) {
            const auto named = mNamed.find(other);
            if (named != mNamed.end()) effect->beamFrom = named->second;
            else Say("no effect has the id \"" + other + "\" that a beam should start at");
        }
        for (const auto& effect : show->effects) gNumbers.push_back(effect.get()), effect->number = (unsigned)gNumbers.size();
        return show;
    }

  private:
    const std::string mFolder, mMove;
    std::map<std::string, const Effect*> mNamed;
    std::vector<std::pair<Effect*, std::string>> mBeams;

    void Say(const std::string& what) const {
        fprintf(stderr, "[mods] %s/effects.json: %s: %s\n", mFolder.c_str(), mMove.c_str(), what.c_str());
    }

    int Borrowed(const json& at, const char* key, int otherwise) const {
        if (!at.is_object() || !at.contains(key)) return otherwise;
        try {
            return Move(at[key]);
        } catch (const std::exception& e) {
            Say(std::string("\"") + key + "\" is left out: " + e.what());
            return otherwise;
        }
    }

    void Add(Show& show, int phase, size_t index, const json& entry) {
        try {
            if (!entry.is_object()) Fail("it is not an object");
            auto effect = std::make_unique<Effect>();
            effect->plays = effect->phase = phase;
            effect->delay = (int)Number(entry, "delay", 0, 0, 1000);
            effect->scale = (float)Number(entry, "scale", 1, 0.01, 1000);
            if (entry.contains("model")) {
                Load(*effect, entry["model"]);
                if (entry.contains("place")) effect->anchor = Anchor(entry["place"]);
            }
            else Borrow(*effect, entry);
            const std::string id = entry.contains("id") ? entry["id"].get<std::string>() : "";
            std::string beam;
            if (entry.contains("at")) {
                effect->beamPart = entry["at"].at("part");
                beam = entry["at"].at("effect").get<std::string>();
            }
            if (!id.empty()) mNamed[id] = effect.get();
            if (!beam.empty()) mBeams.emplace_back(effect.get(), beam);
            show.effects.push_back(std::move(effect));
        } catch (const std::exception& e) {
            Say(std::string(kPhases[phase]) + " effect " + std::to_string(index + 1) + " is left out: " + e.what());
        }
    }

    void Borrow(Effect& effect, const json& entry) const {
        if (!entry.contains("from")) Fail("it has neither \"from\" nor \"model\"");
        effect.from = Move(entry["from"]);
        if (entry.contains("phase")) {
            const auto known = std::find(std::begin(kPhases), std::end(kPhases), entry["phase"].get<std::string>());
            if (known == std::end(kPhases)) Fail("there is no phase " + entry["phase"].dump());
            effect.phase = (int)(known - std::begin(kPhases));
        }
        if (entry.contains("layers")) {
            effect.layers = 0;
            for (const int layer : entry["layers"].get<std::vector<int>>())
                if (layer >= 1 && layer <= 32) effect.layers |= 1u << (layer - 1);
        }
        if (entry.contains("color")) effect.color = Color(entry["color"]);
        if (entry.contains("rotate")) {
            for (const auto& turn : entry["rotate"].items()) {
                const std::string& part = turn.key();
                if (part.empty() || part.size() > 3 || part.find_first_not_of("0123456789") != std::string::npos) Fail("the part \"" + part + "\" to rotate is not a number");
                effect.rotate[std::stoi(part)] = (int)(std::clamp(turn.value().get<double>(), -36000.0, 36000.0) * 65536 / 360);
            }
        }
    }

    // The names a mod's attachPoints have (mods.cpp), and the game's number for each
    static int Anchor(const std::string& place) {
        static const std::map<std::string, int> kPlaces = { { "rightHand", 1 }, { "leftHand", 2 }, { "feet", 3 }, { "mouth", 7 }, { "tail", 8 },
                                                            { "head", 9 }, { "body", 10 }, { "headTop", 11 }, { "center", 100 } };
        const auto known = kPlaces.find(place);
        if (known == kPlaces.end()) Fail("\"" + place + "\" is not an attach point");
        return known->second;
    }

    void Load(Effect& effect, const std::string& name) const {
        struct Own {
            std::shared_ptr<Mods::Film> film;
            std::shared_ptr<Mods::Model> model;
        };
        static std::map<std::string, Own> files; // (kept: the renderer knows textures by their address)
        const std::string path = Mods::FileIn(mFolder, name);
        auto& [film, model] = files[path];
        std::string error;
        if (film == nullptr && model == nullptr) film = Mods::LoadFilm(path, error);
        effect.film = film;
        if (film != nullptr) return;
        if (model == nullptr && error.empty()) model = Mods::LoadGlb(path, error);
        if (model == nullptr) Fail("\"" + name + "\": " + error);
        if (model->clips.empty()) { // it stands there for a second
            Mods::Clip still;
            still.frames = 30;
            for (int i = 0; i < still.frames; i++)
                for (const Mods::Node& node : model->nodes) still.samples.push_back(node.rest);
            model->clips.push_back(still);
        }
        effect.model = model;
    }
};

} // namespace

Shows Read(const std::string& folder) {
    Shows shows;
    std::error_code none;
    const fs::path path = fs::u8path(folder) / "effects.json";
    if (!fs::exists(path, none)) return shows;
    try {
        std::ifstream in(path, std::ios::binary);
        const json file = json::parse(in);
        if (!file.is_object() || file.value("format", 0) != 1) Fail("\"format\" is not 1");
        const json moves = file.value("moves", json::object());
        for (const auto& move : moves.items()) {
            try {
                shows[move.key()] = Reader(folder, move.key()).Read(move.value());
            } catch (const std::exception& e) {
                fprintf(stderr, "[mods] %s/effects.json: %s keeps the effect it has: %s\n", folder.c_str(), move.key().c_str(), e.what());
            }
        }
    } catch (const std::exception& e) {
        fprintf(stderr, "[mods] %s/effects.json is left out: %s\n", folder.c_str(), e.what());
    }
    return shows;
}

const Effect* Find(unsigned number) {
    return number >= 1 && number <= gNumbers.size() ? gNumbers[number - 1] : nullptr;
}

} // namespace MoveEffects
