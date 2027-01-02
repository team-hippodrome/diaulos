// Custom cups (mod_cups.h, docs/CUP_MODS.md): reads the cup.json files of the mod folders and answers the game's questions
// about the cup being played. While one is played its rules hold (ShowdownCup in showdown_battle.h), so that a mod's Pokémon
// has the same number from the rental screen to the last battle.
#include "mod_cups.h"
#include "com_weights.h"
#include "cup_select.h"
#include "language_rom.h"
#include "mod_music.h"
#include "mod_rentals.h"
#include "mods.h"
#include "saved_mons.h"
#include "showdown_battle.h"
#include "showdown_replay.h"
#include "showdown_rules.h"

#include <SDL3/SDL.h>
#include <libultraship/libultraship.h>
#include <nlohmann/json.hpp>
#include <stb_image.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>

namespace fs = std::filesystem;
using json = nlohmann::json;

extern "C" {
void* main_pool_alloc(uint32_t size, int32_t side);
const char* Pokemon_GetSpeciesName(uint8_t species); // its name
uint8_t* ResourceManager_LoadTrainerImage(uint8_t* destination, int32_t id, int32_t index); // a trainer's picture
uint8_t Species_GetNameRank(uint8_t species); // its place in the A to Z order
uint8_t Move_GetMaxPp(uint8_t move, uint8_t pp); // the most it can have with the PP Ups in pp's upper bits
uint8_t Pokemon_GetBaseStat(uint8_t species, uint8_t stat);
}

namespace {

constexpr int kRentalRow = 0x18, kTrainerRow = 0x98, kMaxRentals = 254;
constexpr int kMaxLines = 5;
// Text files: trainer classes (two), names, and a file of lines for each trainer. The cup's are past the game's own entries
constexpr int kClasses = 41, kPanelClasses = 72, kNames = 42, kLines = 0x4C;
constexpr int kFirstEntry = 200, kFirstGroup = 0xE0, kLineCount = 40, kFaceLine = 39;
constexpr int kNormalAi = 1, kHappiness = 128;
constexpr int kPictures = 67, kOwnPicture = 100, kMaxOwnFaces = 128; // the game's trainer pictures; the cup's own files
// How many faces each of the game's has. In this order: upset, happy, normal. With two: upset, normal
constexpr char kFaces[] = "3333312233333113333131312321313333331233323112133133123333333311213";
static_assert(sizeof(kFaces) == kPictures + 1);
constexpr const char* kStats[6] = { "hp", "atk", "def", "spa", "spd", "spe" };

struct Mon {
    std::string species, item;
    std::vector<std::string> moves;
    int level = 0;
    ModCups::Extra extra;
    bool shiny = false; // (of one out of a save file)
    uint8_t row[kRentalRow] = {}; // the game's, with the numbers the cup gives them
};

struct Face {
    int picture = 0, index = 0; // the game's numbers, or kOwnPicture and one of Cup::faces
};

struct Line {
    std::string text;
    Face face;
};

struct Trainer {
    std::string klass, name;
    Face face;
    std::map<int, Line> lines; // by the game's place for them
    std::vector<Mon> team;
    ComWeights::Settings ai;
    int music = 0; // mod_music.h
};

struct Cup {
    fs::path folder;
    std::string id, version, name, description, rules, arena, problem;
    std::vector<std::string> mods, faces; // faces: the picture files its trainers use
    std::vector<Mon> rentals;
    std::vector<Trainer> trainers;
    int level = 50;
    bool anySave = true;
    std::vector<std::string> saves; // the games the player's own Pokémon can come from
    ModCups::Limits limits;         // and what they have to be
    ModCups::Legality legality = ModCups::Legality::Off;
    std::vector<std::string> bring; // theirs, as text (mod_cups.h, Bring)
    std::vector<Mon> own;           // the same while the cup is played
};

std::vector<Cup> gCups;
bool gLoaded = false;
std::string gMissing; // why no cup could be played when they were read
Cup* gPlaying = nullptr;
int gBattle = 0;
std::set<std::string> gCleared;
// The cups' new Pokémon that are among the game's rentals now (mod_rentals.h), and the numbers they go by
std::vector<Mon> gShared;
struct Numbers {
    std::map<int, std::string> species, moves;
};
Numbers gMenuNumbers;     // on the entry screen, where a record of theirs is marked: their own
Numbers gTeamNumbers;     // of those on the teams, from there on
bool gEntryScreen = false; // which of the two hold

std::string Id(const std::string& name) {
    std::string id;
    for (unsigned char c : name)
        if (isalnum(c)) id += (char)tolower(c);
    return id;
}

[[noreturn]] void Fail(const std::string& what) {
    throw std::runtime_error(what);
}

const json& Must(const json& at, const char* key, const std::string& where) {
    if (!at.is_object() || !at.contains(key)) Fail(where + " has no \"" + key + "\"");
    return at[key];
}

void Known(const json& at, const std::set<std::string>& keys, const std::string& where) {
    for (auto& entry : at.items())
        if (keys.count(entry.key()) == 0) Fail(where + " has the key \"" + entry.key() + "\", which is not known");
}

int InRange(const json& value, int low, int high, const std::string& what) {
    const int n = value.get<int>();
    if (n < low || n > high) Fail(what + " must be from " + std::to_string(low) + " to " + std::to_string(high));
    return n;
}

// Breaks a text at spaces into lines the game's panels hold
std::string Wrap(const std::string& text, size_t width) {
    std::string out;
    size_t line = 0;
    for (size_t at = 0; at < text.size();) {
        const size_t end = std::min(text.find_first_of(" \n", at), text.size());
        size_t letters = 0;
        for (size_t i = at; i < end; i++) letters += (text[i] & 0xC0) != 0x80;
        if (line > 0 && line + 1 + letters > width) {
            out += '\n';
            line = 0;
        } else if (line > 0) {
            out += ' ';
            line++;
        }
        out.append(text, at, end - at);
        line += letters;
        if (end < text.size() && text[end] == '\n') {
            out += '\n';
            line = 0;
        }
        at = end + 1;
    }
    return out;
}

// One number for every stat, or an object with some of them
template <class F> void Spread(const json& value, const std::vector<const char*>& names, int high, const std::string& what, F&& set) {
    if (value.is_number_integer()) {
        for (const char* name : names) set(name, InRange(value, 0, high, what));
        return;
    }
    for (auto& entry : value.items()) {
        if (std::find(names.begin(), names.end(), entry.key()) == names.end()) Fail(what + " cannot have \"" + entry.key() + "\"");
        set(entry.key(), InRange(entry.value(), 0, high, what));
    }
}

int StatOf(const std::string& name) {
    return (int)(std::find(std::begin(kStats), std::end(kStats), name) - std::begin(kStats));
}

enum class Whose { Rental, Trainer, Own };

Mon ReadMon(const json& entry, int level, const std::string& whose, Whose of) {
    static const std::set<std::string> kKeys = { "species", "moves", "item", "ability", "level", "ivs", "evs", "dvs", "statExp" };
    static const std::set<std::string> kOwnKeys = { "species", "moves", "item", "ability", "level", "ivs", "evs", "nature", "nickname", "gender", "shiny", "ppUps" };
    static const std::set<std::string> kTrainerKeys = { "species", "moves", "item", "ability", "level", "ivs", "evs", "dvs", "statExp", "ace", "bring" };
    const bool own = of == Whose::Own;
    Mon mon;
    mon.species = Id(Must(entry, "species", whose + "'s Pokémon"));
    const std::string where = whose + " (" + mon.species + ")";
    Known(entry, own ? kOwnKeys : of == Whose::Trainer ? kTrainerKeys : kKeys, where);
    for (const json& move : Must(entry, "moves", where)) mon.moves.push_back(Id(move));
    if (mon.moves.empty() || mon.moves.size() > 4) Fail(where + " has to have one to four moves");
    mon.item = Id(entry.value("item", ""));
    mon.level = entry.contains("level") ? InRange(entry["level"], 1, 100, where + "'s level") : level;
    mon.extra.ability = entry.value("ability", "");
    mon.extra.ivs.fill(31);
    mon.extra.evs.fill(0);
    if ((entry.contains("ivs") && entry.contains("dvs")) || (entry.contains("evs") && entry.contains("statExp")))
        Fail(where + " has both the new and the old kind of stat values");
    // (Gold and Silver have one value for both Specials)
    const auto both = [](std::array<int, 6>& to, const std::string& name, int n) {
        if (name == "spc") to[3] = to[4] = n;
        else to[StatOf(name)] = n;
    };
    if (entry.contains("ivs")) Spread(entry["ivs"], { "hp", "atk", "def", "spa", "spd", "spe" }, 31, where + "'s ivs", [&](const std::string& s, int n) { mon.extra.ivs[StatOf(s)] = n; });
    if (entry.contains("evs")) Spread(entry["evs"], { "hp", "atk", "def", "spa", "spd", "spe" }, 255, where + "'s evs", [&](const std::string& s, int n) { mon.extra.evs[StatOf(s)] = n; });
    if (entry.contains("dvs")) {
        Spread(entry["dvs"], { "atk", "def", "spe", "spc" }, 15, where + "'s dvs", [&](const std::string& s, int n) { both(mon.extra.ivs, s, n * 2 + 1); });
        const auto low = [&](int stat) { return mon.extra.ivs[stat] >> 1 & 1; };
        mon.extra.ivs[0] = (low(1) << 3 | low(2) << 2 | low(5) << 1 | low(3)) * 2 + 1;
    }
    if (entry.contains("statExp")) {
        Spread(entry["statExp"], { "hp", "atk", "def", "spe", "spc" }, 65535, where + "'s statExp", [&](const std::string& s, int n) {
            int root = 0;
            while (root < 255 && root * root < n) root++;
            both(mon.extra.evs, s, root);
        });
    }
    mon.extra.ace = entry.value("ace", false);
    if (entry.contains("bring")) mon.extra.bring = InRange(entry["bring"], 0, 255, where + "'s \"bring\"");
    if (own) {
        mon.extra.nature = entry.value("nature", "");
        mon.extra.nickname = Port::GameName(entry.value("nickname", ""));
        mon.extra.gender = entry.value("gender", " ")[0];
        mon.extra.ppUps = entry.value("ppUps", std::array<int, 4>{});
        mon.shiny = entry.value("shiny", false);
    }
    return mon;
}

// A file in the mod's folder, as a full path
std::string OwnFile(const fs::path& folder, const std::string& name) {
    const fs::path file = fs::u8path(name);
    if (name.empty() || file.is_absolute() || file.has_root_name() || std::find(file.begin(), file.end(), "..") != file.end()) Fail("the file \"" + name + "\" is not in the mod's folder");
    const auto path = (folder / file).u8string();
    return std::string(path.begin(), path.end());
}

// A picture file of the cup's
Face OwnFace(Cup& cup, const std::string& name) {
    const std::string full = OwnFile(cup.folder, name);
    const auto at = std::find(cup.faces.begin(), cup.faces.end(), full);
    const int index = (int)(at - cup.faces.begin());
    if (at == cup.faces.end()) cup.faces.push_back(full);
    if (cup.faces.size() > kMaxOwnFaces) Fail("a cup can have 128 pictures of its own at most");
    return { kOwnPicture, index };
}

// The face of a line: one the trainer's picture has, or a picture file
Face ReadFace(Cup& cup, const Trainer& trainer, const std::string& name) {
    const bool happy = name == "happy";
    if (!happy && name != "normal" && name != "upset") return OwnFace(cup, name);
    if (trainer.face.picture == kOwnPicture) return trainer.face; // (it has one)
    const int faces = kFaces[trainer.face.picture] - '0';
    return { trainer.face.picture, name == "upset" ? 0 : happy ? std::min(1, faces - 1) : faces - 1 };
}

void ReadLines(Cup& cup, const json& lines, Trainer& trainer) {
    static const std::map<std::string, std::array<int, 2>> kPlaces = { { "before", { 0, 3 } }, { "sendOut", { 3, 5 } }, { "win", { 25, 3 } }, { "lose", { 28, 3 } }, { "draw", { 31, 1 } }, { "gaveUp", { 32, 1 } } };
    for (auto& entry : lines.items()) {
        const auto place = kPlaces.find(entry.key());
        if (place == kPlaces.end()) Fail(trainer.name + "'s lines have the key \"" + entry.key() + "\", which is not known");
        const json texts = entry.value().is_array() ? entry.value() : json::array({ entry.value() });
        if (texts.empty() || (int)texts.size() > place->second[1]) Fail(trainer.name + " has too many or no lines for \"" + entry.key() + "\"");
        // the game picks one of its places by itself
        for (int i = 0; i < place->second[1]; i++) {
            const json& line = texts[i % texts.size()];
            const std::string whose = trainer.name + "'s line for \"" + entry.key() + "\"";
            if (line.is_object()) Known(line, { "text", "face" }, whose);
            const std::string text = line.is_object() ? Must(line, "text", whose) : line;
            if (text.find('<') != std::string::npos || text.find('#') != std::string::npos) Fail(trainer.name + "'s lines cannot have < or #");
            trainer.lines[place->second[0] + i] = { Port::GameText(Wrap(text, 34)), ReadFace(cup, trainer, line.is_object() ? line.value("face", "normal") : "normal") };
        }
    }
}

Trainer ReadTrainer(Cup& cup, const json& entry, int level, int index) {
    static const std::set<std::string> kKeys = { "class", "name", "picture", "music", "lines", "team", "ai" };
    Trainer trainer;
    trainer.name = Must(entry, "name", "trainer " + std::to_string(index + 1)).get<std::string>();
    Known(entry, kKeys, trainer.name);
    trainer.klass = Port::GameText(entry.value("class", ""));
    if (const json picture = entry.value("picture", json(20)); picture.is_string()) {
        trainer.face = OwnFace(cup, picture);
    } else {
        trainer.face.picture = InRange(picture, 0, kPictures - 1, trainer.name + "'s picture");
        trainer.face = ReadFace(cup, trainer, "normal");
    }
    ReadLines(cup, entry.value("lines", json::object()), trainer);
    for (const json& mon : Must(entry, "team", trainer.name)) trainer.team.push_back(ReadMon(mon, level, trainer.name, Whose::Trainer));
    if (trainer.team.size() < 3 || trainer.team.size() > 6) Fail(trainer.name + " has to have three to six Pokémon");
    if (std::count_if(trainer.team.begin(), trainer.team.end(), [](const Mon& mon) { return mon.extra.ace; }) > 3) Fail(trainer.name + " has more than three aces");
    if (entry.contains("music")) {
        const auto folder = cup.folder.u8string();
        trainer.music = ModCups::ReadMusic(entry["music"], std::string(folder.begin(), folder.end()), trainer.name);
    }
    if (entry.contains("ai")) trainer.ai = ComWeights::Read(entry["ai"], trainer.name);
    trainer.name = Port::GameText(trainer.name);
    return trainer;
}

ModCups::Limits ReadLimits(const json& file) {
    static const std::set<std::string> kKeys = { "pokemon", "moves", "minLevel", "maxLevel", "adjustLevels" };
    ModCups::Limits limits;
    Known(file, kKeys, "\"limits\"");
    const auto list = [&](const char* key, std::optional<std::set<std::string>>& to) {
        if (!file.contains(key)) return;
        to.emplace();
        for (const json& name : file[key]) to->insert(Id(name));
        if (to->empty()) Fail(std::string("\"limits\" has nothing in \"") + key + "\"");
    };
    list("pokemon", limits.pokemon);
    list("moves", limits.moves);
    if (file.contains("minLevel") || file.contains("maxLevel")) {
        limits.minLevel = InRange(file.value("minLevel", json(1)), 1, 100, "\"minLevel\"");
        limits.maxLevel = InRange(file.value("maxLevel", json(100)), 1, 100, "\"maxLevel\"");
        if (limits.minLevel > limits.maxLevel) Fail("\"minLevel\" is above \"maxLevel\"");
    }
    limits.adjustLevels = file.value("adjustLevels", false);
    return limits;
}

void ReadCup(Cup& cup) {
    static const std::set<std::string> kKeys = { "format", "type", "id", "name", "version", "description", "rules", "mods", "arena", "level", "rentals", "trainers", "saves", "limits", "enforceLegality" };
    std::ifstream in(cup.folder / "cup.json", std::ios::binary);
    if (!in) Fail("cup.json cannot be read");
    const json file = json::parse(in);
    if (file.value("format", 0) != 1) Fail("\"format\" is not 1");
    cup.id = Must(file, "id", "the cup");
    cup.name = Port::GameText(Must(file, "name", "the cup"));
    cup.version = file.value("version", "");
    cup.description = Port::GameText(Wrap(file.value("description", ""), 48));
    Known(file, kKeys, "the cup");
    cup.rules = Must(file, "rules", "the cup");
    if (cup.rules.empty() || cup.rules != Id(cup.rules)) Fail("\"rules\" has to be the name of a rules file");
    cup.mods = file.value("mods", std::vector<std::string>());
    cup.arena = file.value("arena", "");
    const int level = cup.level = InRange(file.value("level", json(50)), 1, 100, "the level");
    cup.anySave = !file.contains("saves");
    if (!cup.anySave) cup.saves = file["saves"].get<std::vector<std::string>>();
    for (const std::string& save : cup.saves) {
        const auto& games = SavedMons::Games();
        if (std::none_of(games.begin(), games.end(), [&](const auto& game) { return save == game.id || save == "gen" + std::to_string(game.generation); }))
            Fail("\"saves\" has \"" + save + "\", which is not a game or a generation");
    }
    static const std::map<std::string, ModCups::Legality> kLegality = { { "off", ModCups::Legality::Off }, { "on", ModCups::Legality::On }, { "strict", ModCups::Legality::Strict } };
    const auto legality = kLegality.find(file.value("enforceLegality", "off"));
    if (legality == kLegality.end()) Fail("\"enforceLegality\" has to be \"off\", \"on\" or \"strict\"");
    cup.legality = legality->second;
    if (file.contains("limits")) cup.limits = ReadLimits(file["limits"]);
    for (const json& mon : Must(file, "rentals", "the cup")) cup.rentals.push_back(ReadMon(mon, level, "a rental", Whose::Rental));
    if (cup.rentals.size() < 6 || cup.rentals.size() > kMaxRentals) Fail("a cup has to have 6 to 254 rentals");
    for (const json& trainer : Must(file, "trainers", "the cup")) cup.trainers.push_back(ReadTrainer(cup, trainer, level, (int)cup.trainers.size()));
    if (cup.trainers.empty() || cup.trainers.size() > MOD_CUP_MAX_TRAINERS) Fail("a cup has to have one to eight trainers");
}

// The rules file, beside the program, in the data folder, or in the source tree
std::string RulesFile(const std::string& name) {
    const fs::path file = name + ".json", data = fs::u8path(Ship::Context::GetAppDirectoryPath());
    std::vector<fs::path> places = { data / "showdown_rules", "tools/showdown_rules", "../tools/showdown_rules" };
    if (const char* base = SDL_GetBasePath(); base != nullptr)
        for (const char* place : { "showdown_rules", "tools/showdown_rules", "../tools/showdown_rules" }) places.push_back(fs::u8path(base) / place);
    std::error_code error;
    for (const fs::path& place : places) {
        if (!fs::exists(place / file, error)) continue;
        const auto text = (place / file).u8string();
        return std::string(text.begin(), text.end());
    }
    Fail("the rules file " + name + ".json is not there");
}

template <class F> void EachMon(Cup& cup, F&& visit) {
    for (Mon& mon : cup.own) visit(mon);
    for (Mon& mon : cup.rentals) visit(mon);
    for (Trainer& trainer : cup.trainers)
        for (Mon& mon : trainer.team) visit(mon);
}

void PutBE16(uint8_t* p, int v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

// The game's row for a Pokémon, which takes free numbers for what the game does not have
void FillRow(ShowdownRules::Rules& rules, Mon& mon) {
    uint8_t* row = mon.row;
    memset(row, 0, kRentalRow);
    row[0] = (uint8_t)mon.level;
    row[1] = (uint8_t)rules.FindSpecies(mon.species);
    if (row[1] == 0) Fail("it has more Pokémon than the game has numbers for");
    row[2] = (uint8_t)(mon.item.empty() ? 0 : rules.FindItem(mon.item));
    if (row[2] == 0 && !mon.item.empty()) Fail("the item " + mon.item + " is not one of the game's, or does not exist in " + rules.name);
    for (size_t i = 0; i < mon.moves.size(); i++) {
        row[4 + i] = (uint8_t)rules.FindMove(mon.moves[i]);
        if (rules.MoveId(row[4 + i]) != mon.moves[i]) Fail("it has more moves that are not the game's than there are numbers for");
    }
    row[9] = kHappiness;
    const auto &iv = mon.extra.ivs, &ev = mon.extra.evs;
    const int order[5] = { 0, 1, 2, 5, 3 }; // the game's: hp atk def spe special
    for (int i = 0; i < 5; i++) PutBE16(row + 0xA + i * 2, ev[order[i]] * ev[order[i]]);
    int atk = iv[1] / 2, def = iv[2] / 2, spe = iv[5] / 2, spc = iv[3] / 2;
    if (mon.extra.gender != 0) { // out of a save file: the game reads gender and color from the DVs. (The battle has the real IVs)
        const auto fits = [&](int dv) {
            const char gender = ShowdownReplay::Gender(row[1], dv);
            return (!mon.shiny || (dv & 2) != 0) && (gender == mon.extra.gender || (mon.extra.gender != 'M' && mon.extra.gender != 'F') || gender == 'N' || rules.speciesStandIns.count(row[1]) != 0);
        };
        if (mon.shiny) def = spe = spc = 10;
        for (int off = 0; off < 16; off++) {
            if (const int dv = atk - off; dv >= 0 && fits(dv)) { atk = dv; break; }
            if (const int dv = atk + off; dv < 16 && fits(dv)) { atk = dv; break; }
        }
        if (!mon.shiny && def == 10 && spe == 10 && spc == 10 && (atk & 2) != 0) spc++;
    }
    PutBE16(row + 0x14, atk << 12 | def << 8 | spe << 4 | spc);
}

// Loads the cup's rules and gives everything in it a number of the game's
void Hold(Cup& cup) {
    std::string error;
    ShowdownRules::Rules* rules = ShowdownCup::Hold(RulesFile(cup.rules), error);
    if (rules == nullptr) Fail(error);
    for (const std::string& mod : cup.mods)
        if (!Mods::Loaded(mod)) Fail("it needs the mod \"" + mod + "\"");
    EachMon(cup, [&](const Mon& mon) { // what the game has keeps its own number
        if (rules->species.count(mon.species) == 0) Fail(mon.species + " does not exist in " + rules->name + " or a loaded mod");
        rules->speciesUsed[ShowdownReplay::FindSpecies(mon.species)] = true;
        for (const std::string& move : mon.moves) {
            if (rules->moves.count(move) == 0) Fail("the move " + move + " does not exist in " + rules->name + " or a loaded mod");
            rules->movesUsed[ShowdownReplay::FindMove(move)] = true;
        }
    });
    for (const std::string& species : cup.limits.pokemon.value_or(std::set<std::string>()))
        if (rules->species.count(species) == 0) Fail(species + ", in \"limits\", does not exist in " + rules->name + " or a loaded mod");
    for (const std::string& move : cup.limits.moves.value_or(std::set<std::string>()))
        if (rules->moves.count(move) == 0) Fail("the move " + move + ", in \"limits\", does not exist in " + rules->name + " or a loaded mod");
    for (const Trainer& trainer : cup.trainers)
        for (const auto& weight : trainer.ai.moves)
            if (rules->moves.count(weight.first) == 0) Fail("the move " + weight.first + ", in a trainer's \"ai\", does not exist in " + rules->name + " or a loaded mod");
    EachMon(cup, [&](Mon& mon) { FillRow(*rules, mon); });
    EachMon(cup, [&](const Mon& mon) {
        const bool known = mon.extra.ability.empty() || std::any_of(rules->species.begin(), rules->species.end(), [&](const auto& entry) {
            const auto& abilities = entry.second.abilities;
            return std::any_of(abilities.begin(), abilities.end(), [&](const std::string& name) { return Id(name) == Id(mon.extra.ability); });
        });
        if (!known) Fail("the ability " + mon.extra.ability + " does not exist in " + rules->name);
    });
    ShowdownCup::Keep();
}

// Fails if one of the cup's own Pokémon is not as legal as it asks for
void CheckLegality(const Cup& cup) {
    if (cup.legality == ModCups::Legality::Off) return;
    std::vector<std::pair<std::string, const Mon*>> mons;
    for (const Mon& mon : cup.rentals) mons.emplace_back("the rental " + mon.species, &mon);
    for (size_t i = 0; i < cup.trainers.size(); i++)
        for (const Mon& mon : cup.trainers[i].team) mons.emplace_back("trainer " + std::to_string(i + 1) + "'s " + mon.species, &mon);
    json sets = json::array();
    for (const auto& [whose, mon] : mons) {
        json ivs, evs;
        for (int i = 0; i < 6; i++) {
            ivs[kStats[i]] = mon->extra.ivs[i];
            evs[kStats[i]] = mon->extra.evs[i];
        }
        sets.push_back({ { "species", mon->species }, { "moves", mon->moves }, { "item", mon->item }, { "ability", mon->extra.ability }, { "level", mon->level }, { "ivs", ivs }, { "evs", evs } });
    }
    const bool strict = cup.legality == ModCups::Legality::Strict;
    const auto problems = ShowdownCup::Check(sets.dump(), strict);
    std::string first;
    for (size_t i = 0; i < problems.size() && i < mons.size(); i++) {
        if (problems[i].empty()) continue;
        std::string what;
        for (const std::string& problem : problems[i]) what += (what.empty() ? "" : strict ? " " : ", ") + problem;
        what = mons[i].first + (strict ? " is not legal: " : " cannot learn ") + what;
        fprintf(stderr, "[cups] %s: %s\n", cup.id.c_str(), what.c_str()); // all of them, for the cup's maker
        if (first.empty()) first = what;
    }
    if (first.empty()) return;
    if (size_t end = 177; first.size() > end + 3) {
        while ((first[end] & 0xC0) == 0x80) end--; // (not in the middle of a letter)
        first = first.substr(0, end) + "...";
    }
    Fail(first);
}

fs::path ClearedFile() {
    return fs::u8path(Ship::Context::GetPathRelativeToAppDirectory("cups_cleared.json"));
}

void LoadAll() {
    if (gLoaded && (gMissing.empty() || !ShowdownCup::Missing().empty())) return; // (once more when the simulator has come)
    gLoaded = true;
    gCups.clear();
    std::ifstream in(ClearedFile(), std::ios::binary);
    if (const json cleared = json::parse(in, nullptr, false); cleared.is_array())
        for (const json& id : cleared)
            if (id.is_string()) gCleared.insert(id.get<std::string>());
    gMissing = ShowdownCup::Missing();
    std::vector<std::string> folders;
    for (const std::string& name : Mods::Folders()) {
        folders.push_back(name);
        const auto own = CupSelect::CupFolders(name);
        folders.insert(folders.end(), own.begin(), own.end());
    }
    for (const std::string& name : folders) {
        std::error_code error;
        const fs::path folder = fs::u8path(name);
        if (!fs::exists(folder / "cup.json", error)) continue;
        Cup cup;
        cup.folder = folder;
        const auto file = folder.filename().u8string();
        cup.name = std::string(file.begin(), file.end());
        try {
            ReadCup(cup);
            if (!gMissing.empty()) Fail(gMissing);
            Hold(cup);
            CheckLegality(cup);
            fprintf(stderr, "[cups] %s: %zu rentals, %zu trainers\n", cup.id.c_str(), cup.rentals.size(), cup.trainers.size());
        } catch (const std::exception& e) {
            fprintf(stderr, "[cups] %s cannot be played: %s\n", name.c_str(), e.what());
            cup.problem = Port::GameText(Wrap(e.what(), 48));
        }
        ShowdownCup::Release();
        gCups.push_back(std::move(cup));
    }
    CupSelect::Load(Mods::Folders(), [](const std::string& id, const std::string& folder) {
        int found = -1;
        for (size_t i = 0; i < gCups.size(); i++) {
            if (gCups[i].id != id) continue;
            if (gCups[i].folder.parent_path().parent_path() == fs::u8path(folder)) return (int)i;
            if (found < 0) found = (int)i;
        }
        return found;
    });
}

const Trainer* TrainerOf(int index) {
    return gPlaying != nullptr && index >= 0 && index < (int)gPlaying->trainers.size() ? &gPlaying->trainers[index] : nullptr;
}

// Gets the cups' new Pokémon, each with the first set a cup has for it, and their numbers for the entry screen
void Share() {
    LoadAll();
    std::string file; // (only one rules file can hold: that of the first cup with a new Pokémon)
    std::vector<Mon> mons;
    std::set<std::string> seen;
    for (const Cup& cup : gCups) {
        if (!cup.problem.empty() || (!file.empty() && cup.rules != file)) continue;
        for (const Mon& mon : cup.rentals) {
            if (ShowdownReplay::FindSpecies(mon.species) != 0 || !seen.insert(mon.species).second) continue;
            file = cup.rules;
            mons.push_back(mon);
        }
    }
    if (mons.empty()) return;
    std::string error;
    ShowdownRules::Rules* rules = ShowdownCup::Hold(RulesFile(file), error);
    if (rules == nullptr) Fail(error);
    for (const Mon& mon : mons)
        for (const std::string& move : mon.moves) rules->movesUsed[ShowdownReplay::FindMove(move)] = true;
    for (Mon& mon : mons) {
        int species = 1;
        while (species < 252 && !rules->CanStandIn(species)) species++;
        if (species == 252) Fail("the cups have more new Pokémon than there are numbers for");
        rules->StandInSpecies(species, mon.species);
        for (const std::string& move : mon.moves) {
            if (ShowdownReplay::FindMove(move) != 0 || std::any_of(rules->moveStandIns.begin(), rules->moveStandIns.end(), [&](const auto& entry) { return entry.second == move; })) continue;
            const auto free = std::find(rules->movesUsed.begin() + 1, rules->movesUsed.begin() + 252, false);
            if (free == rules->movesUsed.begin() + 252) Fail("the cups have more new moves than there are numbers for");
            rules->StandInMove((int)(free - rules->movesUsed.begin()), move, move);
        }
        FillRow(*rules, mon);
        gShared.push_back(mon);
    }
    gMenuNumbers = { rules->speciesStandIns, rules->moveStandIns };
    ShowdownCup::Keep();
    ShowdownCup::Share();
    std::stable_sort(gShared.begin(), gShared.end(), [](const Mon& a, const Mon& b) { return strcmp(Pokemon_GetSpeciesName(a.row[1]), Pokemon_GetSpeciesName(b.row[1])) < 0; });
    fprintf(stderr, "[cups] %zu new Pokémon among the rentals\n", gShared.size());
}

bool IsShared(const uint8_t* mon) {
    return mon[0] != 0 && (mon[0x1E] & MOD_RENTAL_FLAG) != 0;
}

// The marked Pokémon of the teams, from the numbers they have to others
void Renumber(uint8_t* mons, int count, int stride, const Numbers& from, const std::function<int(const std::string&)>& species, const std::function<int(const std::string&)>& move) {
    for (int i = 0; i < count; i++) {
        uint8_t* mon = mons + i * stride;
        if (!IsShared(mon)) continue;
        mon[0] = (uint8_t)species(from.species.at(mon[0]));
        for (int m = 0; m < 4; m++)
            if (const auto it = from.moves.find(mon[2 + m]); it != from.moves.end()) mon[2 + m] = (uint8_t)move(it->second);
    }
}

int NumberIn(const std::map<int, std::string>& numbers, const std::string& id) {
    for (const auto& entry : numbers)
        if (entry.second == id) return entry.first;
    Fail("no number for " + id);
}

int U16BE(const uint8_t* p) {
    return p[0] << 8 | p[1];
}

// Whether a party row (its numbers in host order) was made of the player's Pokémon
bool IsOwn(const Mon& mon, const uint8_t* row) {
    if (mon.row[1] != row[0] || memcmp(mon.row + 4, row + 2, 4) != 0 || mon.row[0] != row[0x1D]) return false;
    for (int i = 0; i < 6; i++) { // Stat Exp and DVs
        uint16_t value;
        memcpy(&value, row + 0xC + i * 2, 2);
        if (value != U16BE(mon.row + 0xA + i * 2)) return false;
    }
    return true;
}

std::vector<const Mon*> RentalsOf(const Cup& cup) { // the player's own first
    std::vector<const Mon*> mons;
    for (const auto* list : { &cup.own, &cup.rentals })
        for (const Mon& mon : *list)
            if ((int)mons.size() < kMaxRentals) mons.push_back(&mon);
    return mons;
}

uint8_t* Pixel(uint8_t* pixels, int x, int y) { // odd rows have their words swapped in pairs, as the ROM's
    return pixels + (y * 64 + ((y & 1) ? (x ^ 2) : x)) * 2;
}

} // namespace

const ModCups::Extra* ModCups::ExtraOf(int side, const uint8_t* row) {
    if (const auto shared = gTeamNumbers.species.find(row[0]); shared != gTeamNumbers.species.end())
        for (const Mon& mon : gShared)
            if (mon.species == shared->second) return &mon.extra;
    if (gPlaying == nullptr || gBattle >= (int)gPlaying->trainers.size()) return nullptr;
    if (side == 0) // the player's own, which can differ from a rental in no more than these
        for (const Mon& mon : gPlaying->own)
            if (IsOwn(mon, row)) return &mon.extra;
    const Extra* found = nullptr; // (a rental can have another item by now)
    for (const Mon& mon : side == 0 ? gPlaying->rentals : gPlaying->trainers[gBattle].team) {
        if (mon.row[1] != row[0] || memcmp(mon.row + 4, row + 2, 4) != 0 || mon.row[0] != row[0x1D]) continue;
        if (mon.row[2] == row[1]) return &mon.extra;
        if (found == nullptr) found = &mon.extra;
    }
    return found;
}

const ComWeights::Settings* ModCups::AiOf(int side) {
    const Trainer* trainer = side == 1 ? TrainerOf(gBattle) : nullptr;
    return trainer != nullptr ? &trainer->ai : nullptr;
}

void Port_ComWeights_Record(int side, unsigned char* record) {
    if (const ComWeights::Settings* settings = ModCups::AiOf(side)) memcpy(record, settings->record.data(), COM_RECORD_SIZE);
}

int Port_ComWeights_HasAi(int side) {
    return ModCups::AiOf(side) != nullptr;
}

int Port_ComWeights_IsAce(int side, const unsigned char* row) {
    const ModCups::Extra* extra = ModCups::AiOf(side) != nullptr ? ModCups::ExtraOf(side, row) : nullptr;
    return extra != nullptr && extra->ace;
}

int Port_ComWeights_Bring(int side, const unsigned char* row) {
    const ModCups::Extra* extra = ModCups::AiOf(side) != nullptr ? ModCups::ExtraOf(side, row) : nullptr;
    return extra != nullptr ? extra->bring : COM_NORMAL_WEIGHT;
}

void Port_ComWeights_LogEntry(int side, int place, const unsigned char* row, int score) {
    static const bool log = getenv("PORT_COM_SCORES") != nullptr;
    if (log) fprintf(stderr, "[com] side %d team %d %s: score %d bring %d%s\n", side, place + 1, Pokemon_GetSpeciesName(row[0]), score, Port_ComWeights_Bring(side, row), Port_ComWeights_IsAce(side, row) ? " ace" : "");
}

void Port_ComWeights_LogChosen(int side, const unsigned char* places) {
    static const bool log = getenv("PORT_COM_SCORES") != nullptr;
    if (log) fprintf(stderr, "[com] side %d brings %d %d %d\n", side, places[0] + 1, places[1] + 1, places[2] + 1);
}

int ModCups::ReadMusic(const json& music, const std::string& folder, const std::string& whose) {
    if (!music.is_string()) return InRange(music, 1, MOD_MUSIC_SONGS, whose + "'s music");
    return ModMusic::File(OwnFile(fs::u8path(folder), music));
}

int ModCups::LevelOf(int cup) {
    return gCups.at(cup).level;
}

const ModCups::Limits& ModCups::LimitsOf(int cup) {
    return gCups.at(cup).limits;
}

ModCups::Legality ModCups::LegalityOf(int cup) {
    return gCups.at(cup).legality;
}

const std::vector<std::string>* ModCups::SavesOf(int cup) {
    return gCups.at(cup).anySave ? nullptr : &gCups.at(cup).saves;
}

std::string ModCups::WithRules(int cup, const std::function<void(const ShowdownRules::Rules&)>& use) {
    std::string error;
    try {
        ShowdownRules::Rules* rules = ShowdownCup::Hold(RulesFile(gCups.at(cup).rules), error);
        if (rules != nullptr) use(*rules);
    } catch (const std::exception& e) {
        error = e.what();
    }
    ShowdownCup::Release();
    return error;
}

void ModCups::Bring(int cup, const std::vector<std::string>& mons) {
    gCups.at(cup).bring = mons;
}

extern "C" {

const char* Port_GameTextWrapped(const char* utf8, int width) {
    static std::string text;
    text = Port::GameText(Wrap(utf8, (size_t)width));
    return text.c_str();
}

int Port_ModCups_Count(void) {
    LoadAll();
    return (int)gCups.size();
}

void Port_ModCups_Info(int index, ModCupInfo* info) {
    const Cup& cup = gCups.at(index);
    *info = { cup.name.c_str(), cup.description.c_str(), cup.problem.c_str(), cup.rentals.empty() ? 0 : cup.rentals[0].level,
              (int)cup.trainers.size(), (int)cup.rentals.size(), gCleared.count(cup.id) != 0 };
}

int Port_ModCup_Begin(int index, int resume) {
    Cup& cup = gCups.at(index);
    if (!cup.problem.empty()) return 0;
    try {
        if (resume) {
            const json record = json::parse(ShowdownCup::Suspended(), nullptr, false);
            cup.bring = record.is_object() ? record.value("own", std::vector<std::string>()) : std::vector<std::string>();
        }
        cup.own.clear();
        for (const std::string& mon : cup.bring) cup.own.push_back(ReadMon(json::parse(mon), cup.level, "your Pokémon", Whose::Own));
        Hold(cup);
    } catch (const std::exception& e) {
        ShowdownCup::Release();
        if (!cup.own.empty()) { // (the cup itself is fine: it was read without them)
            fprintf(stderr, "[cups] the Pokémon from the saves cannot come along: %s\n", e.what());
            cup.own.clear();
            cup.bring.clear();
            return 0;
        }
        cup.problem = Port::GameText(Wrap(e.what(), 48));
        return 0;
    }
    gPlaying = &cup;
    gBattle = 0;
    return 1;
}

void Port_ModCup_End(void) {
    if (gPlaying != nullptr) {
        gPlaying->own.clear();
        gPlaying->bring.clear();
    }
    gPlaying = nullptr;
    ShowdownCup::Release();
}

int Port_ModCup_Active(void) {
    return gPlaying != nullptr;
}

const char* Port_ModCup_Arena(void) {
    return gPlaying != nullptr && !gPlaying->arena.empty() ? gPlaying->arena.c_str() : nullptr;
}

int Port_ModCup_Music(void) {
    const Trainer* trainer = TrainerOf(gBattle);
    return trainer != nullptr ? trainer->music : 0;
}

int Port_ModCup_Trainers(void) {
    return gPlaying != nullptr ? (int)gPlaying->trainers.size() : 0;
}

void Port_ModCup_SetBattle(int battle) {
    gBattle = battle;
}

void Port_ModCup_Cleared(void) {
    if (gPlaying == nullptr || !gCleared.insert(gPlaying->id).second) return;
    std::ofstream(ClearedFile(), std::ios::binary | std::ios::trunc) << json(gCleared).dump();
}

void Port_ModCup_Note(int battle, const uint8_t* standing, int size) {
    if (gPlaying == nullptr) return;
    ShowdownCup::SetRecord(json{ { "id", gPlaying->id }, { "version", gPlaying->version }, { "battle", battle }, { "own", gPlaying->bring }, { "standing", std::vector<uint8_t>(standing, standing + size) } }.dump());
}

int Port_ModCups_Suspended(void) {
    LoadAll();
    const json record = json::parse(ShowdownCup::Suspended(), nullptr, false);
    for (size_t i = 0; record.is_object() && i < gCups.size(); i++)
        if (gCups[i].problem.empty() && record.value("id", "") == gCups[i].id && record.value("version", "") == gCups[i].version) return (int)i;
    return -1;
}

int Port_ModCup_Standing(uint8_t* standing, int size) {
    const json record = json::parse(ShowdownCup::Suspended(), nullptr, false);
    if (!record.is_object() || !record.contains("standing")) return 0;
    const auto bytes = record["standing"].get<std::vector<uint8_t>>();
    if ((int)bytes.size() != size) return 0;
    std::copy(bytes.begin(), bytes.end(), standing);
    return 1;
}

uint8_t* Port_ModCup_Table(void) {
    const int count = Port_ModCup_Trainers();
    uint8_t* table = (uint8_t*)main_pool_alloc(4 + (count + 1) * kTrainerRow, 0);
    if (table == nullptr) return nullptr;
    memset(table, 0, 4 + count * kTrainerRow);
    memset(table + 4 + count * kTrainerRow, 0xFF, kTrainerRow);
    table[0] = (uint8_t)count;
    for (int i = 0; i < count; i++) {
        const Trainer& trainer = gPlaying->trainers[i];
        uint8_t* row = table + 4 + i * kTrainerRow;
        row[0] = row[1] = (uint8_t)(kFirstEntry + i + 1);
        row[2] = kNormalAi; // (the trainer's own takes its place: Port_ComWeights_Record)
        row[3] = (uint8_t)(kFirstGroup + i);
        row[4] = (uint8_t)trainer.team.size();
        for (size_t m = 0; m < trainer.team.size(); m++) memcpy(row + 8 + m * kRentalRow, trainer.team[m].row, kRentalRow);
    }
    return table;
}

uint8_t* Port_ModCup_RentalTable(uint8_t* own) {
    static uint8_t table[4 + kMaxRentals * kRentalRow];
    if (gPlaying == nullptr) return own;
    memset(table, 0, sizeof table);
    for (const Mon* mon : RentalsOf(*gPlaying)) memcpy(table + 4 + table[0]++ * kRentalRow, mon->row, kRentalRow);
    return table;
}

void Port_ModCup_FinishRental(uint8_t* mon, const uint8_t* row) {
    if (gPlaying == nullptr) return;
    for (const Mon& own : gPlaying->own) {
        if (memcmp(own.row, row, kRentalRow) != 0) continue;
        if (!own.extra.nickname.empty()) {
            memset(mon + 0x34, 0, 11);
            memcpy(mon + 0x34, own.extra.nickname.data(), std::min<size_t>(own.extra.nickname.size(), 10));
        }
        for (int i = 0; i < 4; i++)
            if (mon[2 + i] != 0) mon[0x18 + i] = Move_GetMaxPp(mon[2 + i], (uint8_t)(own.extra.ppUps[i] << 6));
        return;
    }
}

uint8_t Port_ModCup_NameRank(uint8_t species) {
    const std::string own = Pokemon_GetSpeciesName(species);
    int rank = 1;
    const auto isOwn = [](uint8_t species) { // the player's own come first
        return std::any_of(gPlaying->own.begin(), gPlaying->own.end(), [&](const Mon& mon) { return mon.row[1] == species; });
    };
    if (gPlaying != nullptr)
        for (const Mon* mon : RentalsOf(*gPlaying))
            rank += isOwn(mon->row[1]) != isOwn(species) ? isOwn(mon->row[1]) : Pokemon_GetSpeciesName(mon->row[1]) < own;
    return (uint8_t)std::min(rank, 255);
}

uint8_t* Port_ModRentals_Open(uint8_t* own, uint8_t* mons, int count, int stride) {
    static uint8_t table[4 + 256 * kRentalRow];
    if (own[0] == 0) {
        Port_ModRentals_End();
        return own;
    }
    try {
        if (gShared.empty()) {
            Share();
        } else if (!gEntryScreen) { // back on it, with the teams of the last battle
            const auto numberIn = [](const std::map<int, std::string>& numbers) { return [&](const std::string& id) { return NumberIn(numbers, id); }; };
            Renumber(mons, count, stride, gTeamNumbers, numberIn(gMenuNumbers.species), numberIn(gMenuNumbers.moves));
            ShowdownRules::Rules* rules = ShowdownCup::Renumber();
            for (const auto& entry : gMenuNumbers.species) rules->StandInSpecies(entry.first, entry.second);
            for (const auto& entry : gMenuNumbers.moves) rules->StandInMove(entry.first, entry.second, entry.second);
            ShowdownCup::Keep();
        }
    } catch (const std::exception& e) {
        fprintf(stderr, "[cups] no new rentals: %s\n", e.what());
        Port_ModRentals_End();
    }
    if (gShared.empty()) return own;
    gTeamNumbers = {};
    gEntryScreen = true;
    Port_ModRentals_Show(0);
    for (Mon& mon : gShared) mon.row[0] = own[4]; // the level the list has
    memset(table, 0, sizeof table);
    for (int i = 0; i < own[0]; i++)
        if (const uint8_t* row = own + 4 + i * kRentalRow; row[1] < 252) memcpy(table + 4 + table[0]++ * kRentalRow, row, kRentalRow);
    return table;
}

void Port_ModRentals_Close(uint8_t* mons, int count, int stride, const ModRentalsUse* trainers) {
    if (!gEntryScreen) return;
    ShowdownRules::Rules* rules = ShowdownCup::Renumber();
    const auto use = [&](bool all) { // the numbers that are taken
        for (int i = 0; i < 252; i++) {
            rules->speciesUsed[i] = trainers->species[i] != 0;
            rules->movesUsed[i] = all && trainers->moves[i] != 0;
        }
        for (int i = 0; i < count; i++) {
            const uint8_t* mon = mons + i * stride;
            if (mon[0] == 0) continue;
            if (!IsShared(mon) && mon[0] < 252) rules->speciesUsed[mon[0]] = true;
            for (int m = 0; m < 4; m++)
                if (mon[2 + m] < 252 && (!IsShared(mon) || gMenuNumbers.moves.count(mon[2 + m]) == 0)) rules->movesUsed[mon[2 + m]] = true;
        }
    };
    use(true);
    bool fits = true;
    const auto species = [&](const std::string& id) { return rules->FindSpecies(id); };
    const auto move = [&](const std::string& id) {
        const int number = rules->FindMove(id);
        fits = fits && rules->MoveId(number) == id;
        return number;
    };
    std::vector<uint8_t> trial(mons, mons + count * stride);
    Renumber(trial.data(), count, stride, gMenuNumbers, species, move);
    if (!fits) { // a trainer's move can share its number: each battle sorts its own out (showdown_battle.cpp, RenumberMoves)
        rules = ShowdownCup::Renumber();
        use(false);
        trial.assign(mons, mons + count * stride);
        Renumber(trial.data(), count, stride, gMenuNumbers, species, move);
    }
    memcpy(mons, trial.data(), trial.size());
    gTeamNumbers = { rules->speciesStandIns, rules->moveStandIns };
    gEntryScreen = false;
    ShowdownCup::Keep();
    ShowdownCup::Hide(false);
    for (const auto& entry : gTeamNumbers.species) fprintf(stderr, "[cups] %s has the number %d in these battles\n", entry.second.c_str(), entry.first);
}

void Port_ModRentals_End(void) {
    gEntryScreen = false;
    if (gShared.empty()) return;
    gShared.clear();
    gTeamNumbers = {};
    ShowdownCup::Release();
}

int Port_ModRentals_Count(void) {
    return (int)gShared.size();
}

uint8_t* Port_ModRentals_Row(int index) {
    return gShared.at(index).row;
}

void Port_ModRentals_Show(int shown) {
    if (gEntryScreen) ShowdownCup::Hide(!shown);
}

int Port_ModRentals_Number(const uint8_t* mon) {
    if (gEntryScreen && IsShared(mon))
        for (size_t i = 0; i < gShared.size(); i++)
            if (gShared[i].row[1] == mon[0]) return 252 + (int)i;
    return mon[0];
}

int Port_ModRentals_Is(int species) {
    return gEntryScreen ? !ShowdownCup::Hidden() && gMenuNumbers.species.count(species) != 0 : gTeamNumbers.species.count(species) != 0;
}

uint8_t Port_ModRentals_NameRank(uint8_t species) {
    Port_ModRentals_Show(1);
    const std::string own = Pokemon_GetSpeciesName(species);
    Port_ModRentals_Show(0);
    int rank = 0; // that of the name before its own; the list's sort keeps it after that one
    for (int other = 1; other < 252; other++)
        if (Pokemon_GetSpeciesName((uint8_t)other) < own) rank = std::max<int>(rank, Species_GetNameRank((uint8_t)other));
    return (uint8_t)rank;
}

const char* Port_ModCup_Name(void) {
    return gPlaying != nullptr ? gPlaying->name.c_str() : nullptr;
}

int Port_ModCup_Level(void) {
    int level = 1;
    if (gPlaying != nullptr)
        for (const Mon& mon : gPlaying->rentals) level = std::max(level, mon.level);
    return level;
}

int Port_ModCup_TextCount(int file) {
    return TrainerOf(file - kLines - kFirstGroup) != nullptr ? kLineCount : 0;
}

const char* Port_ModCup_Text(int file, int entry) {
    static std::string texts[MOD_CUP_MAX_TRAINERS][kLineCount]; // the callers keep the pointers
    if (gPlaying == nullptr) return nullptr;
    if (file == kClasses || file == kPanelClasses || file == kNames) {
        const Trainer* trainer = TrainerOf(entry - kFirstEntry);
        return trainer == nullptr ? nullptr : file == kNames ? trainer->name.c_str() : trainer->klass.c_str();
    }
    const int index = file - kLines - kFirstGroup;
    const Trainer* trainer = TrainerOf(index);
    if (trainer == nullptr || entry < 0 || entry >= kLineCount) return nullptr;
    std::string& text = texts[index][entry];
    const auto line = trainer->lines.find(entry);
    const Face& face = line != trainer->lines.end() ? line->second.face : trainer->face;
    text = "<FACE," + std::to_string(face.picture) + "," + std::to_string(face.index) + ">";
    if (line != trainer->lines.end()) text += line->second.text;
    else if (entry < 3 || (entry >= 25 && entry < 33)) text += "........."; // (a panel shows these always)
    else if (entry != kFaceLine) text.clear();
    return text.c_str();
}

int Port_ModCup_Silent(int group, int entry) {
    const Trainer* trainer = TrainerOf(group - kFirstGroup);
    return trainer != nullptr && trainer->lines.count(entry) == 0;
}

uint8_t* Port_ModCup_Picture(uint8_t* destination, int id, int index, int* handled) {
    constexpr int kFrame = 49, kInset = 3, kInside = 64 - 2 * kInset; // a picture of the game's gives its frame
    *handled = gPlaying != nullptr && id == kOwnPicture && index >= 0 && index < (int)gPlaying->faces.size();
    if (!*handled) return nullptr;
    const std::string& file = gPlaying->faces[index];
    destination = ResourceManager_LoadTrainerImage(destination, kFrame, 0);
    int w = 0, h = 0, channels = 0;
    std::ifstream in(fs::u8path(file), std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    stbi_uc* image = stbi_load_from_memory((const stbi_uc*)bytes.data(), (int)bytes.size(), &w, &h, &channels, 4);
    if (image == nullptr) fprintf(stderr, "[cups] %s is not a picture\n", file.c_str());
    for (int y = 0; image != nullptr && destination != nullptr && y < kInside; y++) {
        for (int x = 0; x < kInside; x++) { // the mean of what the pixel covers
            const int x0 = x * w / kInside, x1 = std::max(x0 + 1, (x + 1) * w / kInside), y0 = y * h / kInside, y1 = std::max(y0 + 1, (y + 1) * h / kInside);
            int sum[3] = { 0, 0, 0 };
            for (int sy = y0; sy < y1; sy++)
                for (int sx = x0; sx < x1; sx++)
                    for (int c = 0; c < 3; c++) sum[c] += image[(sy * w + sx) * 4 + c] * image[(sy * w + sx) * 4 + 3] / 255;
            const int n = (x1 - x0) * (y1 - y0) * 8;
            PutBE16(Pixel(destination + 8, x + kInset, y + kInset), sum[0] / n << 11 | sum[1] / n << 6 | sum[2] / n << 1 | 1);
        }
    }
    stbi_image_free(image);
    return destination;
}

} // extern "C"
