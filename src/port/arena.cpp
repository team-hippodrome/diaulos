// Arena mods (arena.h, docs/ARENA_MODS.md): finds the arena in use and reads its arena.json.
// Every folder in <data>/mods and PORT_MODS (mods.h) with an arena.json is an arena. A custom cup names the one its battles
// are in (mod_cups.h); every other battle keeps the game's own stage. For trying one out, PORT_ARENA=<id> puts it in every
// battle, and PORT_ARENA=0 leaves all of them the game's own.
#include "arena.h"
#include "mod_cups.h"
#include "mod_model.h"
#include "mods.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace Mods {
namespace {

using Rgb = std::array<unsigned char, 3>;
using Place = std::array<float, 3>;

struct Settings {
    std::optional<Rgb> lights[3], backdrop;
    std::optional<Place> stand[2];
    struct Camera {
        Place eye, at;
        float fov;
    };
    std::optional<Camera> camera;
    std::vector<int> skippedIntros;
};
std::shared_ptr<const Arena> gArena;
Settings gSettings;

float Number(const json& value, const char* what, float low, float high) {
    const float v = value.get<float>();
    if (!(v >= low && v <= high)) throw std::runtime_error(std::string(what) + " is out of range");
    return v;
}

Rgb Colour(const json& value, const char* what) {
    if (!value.is_array() || value.size() != 3) throw std::runtime_error(std::string(what) + " is not three numbers");
    Rgb out;
    for (int k = 0; k < 3; k++) out[k] = (unsigned char)Number(value[k], what, 0, 255);
    return out;
}

Place Position(const json& value, const char* what) {
    if (!value.is_array() || value.size() != 3) throw std::runtime_error(std::string(what) + " is not three numbers");
    Place out;
    for (int k = 0; k < 3; k++) out[k] = Number(value[k], what, -6000, 6000);
    return out;
}

// The .glb has to be in the mod's own folder
std::string Inside(const fs::path& folder, const std::string& name) {
    const fs::path wanted = fs::u8path(name);
    if (wanted.empty() || wanted.is_absolute() || wanted.has_root_name()) throw std::runtime_error("\"" + name + "\" is not in the mod's folder");
    for (const fs::path& part : wanted)
        if (part == "..") throw std::runtime_error("\"" + name + "\" is not in the mod's folder");
    const std::u8string path = (folder / wanted).u8string();
    return std::string(path.begin(), path.end());
}

void Read(const fs::path& folder, const json& file, Arena& arena, Settings& settings) {
    if (file.value("format", 0) != 1) throw std::runtime_error("its format is not 1");
    const json& model = file.at("model");
    std::string error;
    arena.model = LoadGlb(Inside(folder, model.at("file")), error);
    if (arena.model == nullptr) throw std::runtime_error(error);
    arena.model->scale = Number(model.value("scale", json(1)), "the model's scale", 0.0001f, 1e6f);
    if (const json sky = file.value("sky", json()); sky.is_object()) {
        arena.sky = sky.at("node");
        if (arena.model->FindNode(arena.sky) < 0) throw std::runtime_error("the model has no node \"" + arena.sky + "\"");
    }
    if (const json water = file.value("water", json()); water.is_object()) {
        arena.water.on = true;
        arena.water.height = Number(water.value("height", json(0)), "the water's height", -1000, 1000);
        arena.water.reflection = Number(water.value("reflection", json(0.5)), "the water's reflection", 0, 1);
        arena.water.ripples = Number(water.value("ripples", json(0.2)), "the water's ripples", 0, 1);
        if (water.contains("color")) arena.water.colour = Colour(water["color"], "the water's color");
    }
    if (const json lights = file.value("lights", json()); lights.is_object()) {
        const char* const names[3] = { "key", "fill", "ambient" };
        for (int i = 0; i < 3; i++)
            if (lights.contains(names[i])) settings.lights[i] = Colour(lights[names[i]], names[i]);
    }
    if (file.contains("backdrop")) settings.backdrop = Colour(file["backdrop"], "the backdrop");
    if (const json positions = file.value("positions", json()); positions.is_object() && positions.contains("singles")) {
        settings.stand[0] = Position(positions["singles"].at("near").at(0), "a position");
        settings.stand[1] = Position(positions["singles"].at("far").at(0), "a position");
    }
    if (const json cameras = file.value("cameras", json()); cameras.is_object()) {
        if (cameras.contains("fixed")) {
            const json& c = cameras["fixed"];
            settings.camera = { Position(c.at("eye"), "the camera's eye"), Position(c.at("at"), "the camera's at"), Number(c.value("fov", json(45)), "the camera's fov", 5, 120) };
        }
        settings.skippedIntros = cameras.value("skipIntros", std::vector<int>());
    }
}

// Puts the folder's arena in use. False: it has none, or not the wanted one, or one with a mistake
bool UseFolder(const std::string& name, const char* wanted) {
    const fs::path folder = fs::u8path(name);
    const std::u8string path = (folder / "arena.json").u8string();
    std::string text;
    if (!ReadModFile(std::string(path.begin(), path.end()), text)) return false; // (another kind of mod)
    try {
        const json file = json::parse(text);
        const std::string id = file.at("id");
        if (wanted != nullptr && id != wanted) return false;
        auto arena = std::make_shared<Arena>();
        Settings settings;
        arena->id = id, arena->folder = name;
        Read(folder, file, *arena, settings);
        gArena = arena, gSettings = settings;
        fprintf(stderr, "[arena] %s\n", id.c_str());
        return true;
    } catch (const std::exception& e) {
        fprintf(stderr, "[arena] %s is left out: %s\n", name.c_str(), e.what());
        return false;
    }
}

} // namespace

std::shared_ptr<const Arena> CurrentArena() {
    return gArena;
}

} // namespace Mods

using namespace Mods;

extern "C" int Port_ArenaBegin(void) {
    gArena = nullptr;
    gSettings = {};
    const char* wanted = getenv("PORT_ARENA");
    if (wanted == nullptr) wanted = Port_ModCup_Arena();
    if (wanted == nullptr || std::string(wanted) == "0") return 0;
    for (const std::string& name : Folders()) {
        if (UseFolder(name, wanted)) return 1;
    }
    fprintf(stderr, "[arena] %s is not in use: the game's own stage\n", wanted);
    return 0;
}

bool Mods::UseArena(const std::string& folder) {
    return UseFolder(folder, nullptr);
}

extern "C" int Port_ArenaActive(void) {
    return gArena != nullptr;
}

extern "C" int Port_ArenaLight(int which, unsigned char rgb[3]) {
    if (gArena == nullptr || !gSettings.lights[which]) return 0;
    std::copy(gSettings.lights[which]->begin(), gSettings.lights[which]->end(), rgb);
    return 1;
}

extern "C" int Port_ArenaBackdrop(unsigned short* rgba16) {
    if (gArena == nullptr) return 0;
    const Rgb c = gSettings.backdrop.value_or(Rgb{ 0, 0, 0 });
    *rgba16 = (unsigned short)((c[0] >> 3) << 11 | (c[1] >> 3) << 6 | (c[2] >> 3) << 1 | 1);
    return 1;
}

extern "C" int Port_ArenaCamera(float at[3], float eye[3], float* fov) {
    if (gArena == nullptr || !gSettings.camera) return 0;
    std::copy(gSettings.camera->at.begin(), gSettings.camera->at.end(), at);
    std::copy(gSettings.camera->eye.begin(), gSettings.camera->eye.end(), eye);
    *fov = gSettings.camera->fov;
    return 1;
}

extern "C" int Port_ArenaStand(int side, float place[3]) {
    if (gArena == nullptr || !gSettings.stand[side]) return 0;
    // the game's own places are 150 from the middle, and farther for its longest Pokémon: that distance is kept
    const Place& stand = *gSettings.stand[side];
    place[0] += stand[0] - (side == 0 ? -150.0f : 150.0f);
    place[1] += stand[1];
    place[2] += stand[2];
    return 1;
}

extern "C" int Port_ArenaSkipsIntro(int track) {
    const auto& skipped = gSettings.skippedIntros;
    return gArena != nullptr && std::find(skipped.begin(), skipped.end(), track) != skipped.end();
}
