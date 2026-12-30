// The player's own Pokémon for a custom cup (mod_cups.h, docs/POKEMON_SAVES.md): finds the save files, lists what is in
// them, and turns a Pokémon into one of the cup's: at its level, with what the cup's rules have of its moves, item and
// ability. The save files are only read.
#include "mod_cups.h"
#include "language_rom.h"
#include "save_file.h"
#include "saved_mons.h"
#include "showdown_battle.h"
#include "showdown_replay.h"
#include "showdown_rules.h"

#include <libultraship/libultraship.h>
#include <nlohmann/json.hpp>
#include <ship/window/FileDrop.h>
#include <ship/window/gui/Gui.h>
#include <fast/Fast3dWindow.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#include "Engine.h"

namespace fs = std::filesystem;
using json = nlohmann::json;

extern "C" { // game text
int32_t* Move_GetName(uint8_t move);
int32_t* Item_GetName(uint8_t item);
char* Pokemon_GetSpeciesName(uint8_t species);
}

namespace {

constexpr uintmax_t kLargestSave = 32 << 20;
constexpr size_t kLabel = 34, kLine = 52; // letters a line has room for
constexpr const char* kStats[6] = { "hp", "atk", "def", "spa", "spd", "spe" };
constexpr const char* kNatures[25] = { "Hardy", "Lonely", "Brave", "Adamant", "Naughty", "Bold", "Docile", "Relaxed", "Impish",
                                       "Lax", "Timid", "Hasty", "Serious", "Jolly", "Naive", "Modest", "Mild", "Quiet", "Bashful",
                                       "Rash", "Calm", "Gentle", "Sassy", "Careful", "Quirky" };

struct Candidate {
    std::string name, place, details, problem; // the game's text
    std::string text;                          // what ModCups::Bring takes; empty: it cannot come along
};

struct Listed {
    std::string game, file, data; // data: the simulator's for the game
    std::vector<SavedMons::Mon> mons;
    std::vector<Candidate> candidates; // made when the save is looked into
};

int gCup = -1;
std::vector<Listed> gSaves;
std::vector<std::pair<int, int>> gChosen; // save, Pokémon

std::string Id(const std::string& name) {
    std::string id;
    for (size_t i = 0; i < name.size(); i++) {
        if (name.compare(i, 2, "é") == 0) id += 'e'; // (Flabébé)
        else if (isalnum((unsigned char)name[i])) id += (char)tolower(name[i]);
    }
    return id;
}

fs::path Folder() {
    return fs::u8path(Ship::Context::GetPathRelativeToAppDirectory("pokemon_saves"));
}

bool ReadFile(const fs::path& path, std::vector<uint8_t>& data) {
    std::error_code error;
    if (!fs::is_regular_file(path, error)) return false;
    const auto size = fs::file_size(path, error);
    if (error || size == 0 || size > kLargestSave) return false;
    std::ifstream in(path, std::ios::binary);
    data.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return data.size() == size;
}

// The files a player gave: those in the data folder's pokemon_saves, however deep (many are all called "main"), and
// those of PORT_POKEMON_SAVES (files or folders, separated by ;). With what they are called in the list
std::vector<std::pair<fs::path, std::string>> Files() {
    std::vector<std::pair<fs::path, std::string>> files;
    const auto add = [&](const fs::path& root) {
        std::error_code error;
        if (fs::is_regular_file(root, error)) files.emplace_back(root, Port::PathUtf8(root.filename()));
        std::vector<fs::path> found;
        for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, error), end; !error && it != end; it.increment(error))
            if (std::error_code none; it->is_regular_file(none)) found.push_back(it->path());
        std::sort(found.begin(), found.end());
        for (const fs::path& file : found) files.emplace_back(file, Port::PathUtf8(file.lexically_relative(root)));
    };
    add(Folder());
    if (const char* more = getenv("PORT_POKEMON_SAVES"); more != nullptr) {
        std::stringstream list(more);
        for (std::string path; std::getline(list, path, ';');)
            if (!path.empty()) add(fs::u8path(path));
    }
    return files;
}

std::string Shortened(const std::string& label) { // its end, where a path tells most
    std::vector<size_t> letters;
    for (size_t i = 0; i < label.size(); i++)
        if ((label[i] & 0xC0) != 0x80) letters.push_back(i);
    return letters.size() <= kLabel ? label : "..." + label.substr(letters[letters.size() - (kLabel - 3)]);
}

bool Takes(const std::vector<std::string>* allowed, const SavedMons::Game& game) {
    return allowed == nullptr || std::any_of(allowed->begin(), allowed->end(), [&](const std::string& name) { return name == game.id || name == "gen" + std::to_string(game.generation); });
}

std::string Joined(const std::vector<std::string>& parts, const char* between) {
    std::string text;
    for (const std::string& part : parts)
        if (!part.empty()) text += (text.empty() ? "" : between) + part;
    return text;
}

// A form the rules do not have counts as the Pokémon's first form, but not one that is as good as another Pokémon
std::string SpeciesIn(const ShowdownRules::Rules& rules, const SavedMons::Mon& mon) {
    if (rules.species.count(Id(mon.species))) return Id(mon.species);
    for (const char* region : { "-Alola", "-Galar", "-Hisui", "-Paldea" })
        if (mon.species.find(region) != std::string::npos) return "";
    return rules.species.count(Id(mon.base)) ? Id(mon.base) : "";
}

// What the game calls it, or else its name in capitals
std::string Named(const std::string& own, const std::string& name) {
    if (!own.empty()) return own;
    std::string text = name;
    for (char& c : text) c = (char)toupper((unsigned char)c);
    return Port::GameText(text);
}

std::string MoveName(const std::string& name) {
    const int move = ShowdownReplay::FindMove(name);
    return Named(move != 0 ? reinterpret_cast<const char*>(Move_GetName((uint8_t)move)) : "", name);
}

// Two to a line
void AddPairs(std::vector<std::string>& lines, const std::vector<std::string>& names) {
    for (size_t i = 0; i < names.size(); i += 2) lines.push_back(Joined({ names[i], i + 1 < names.size() ? names[i + 1] : "" }, ", "));
}

std::string Numbered(const char* text, int first, int second) {
    char line[256];
    snprintf(line, sizeof line, Port_GameTextString(text), first, second);
    return line;
}

Candidate Convert(const ShowdownRules::Rules& rules, const SavedMons::Mon& mon, int cupLevel, const ModCups::Limits& limits, bool strict, const std::vector<std::string>& illegal) {
    Candidate out;
    const int number = ShowdownReplay::FindSpecies(Id(mon.species));
    const std::string called = Named(number != 0 ? Pokemon_GetSpeciesName((uint8_t)number) : "", mon.species);
    out.name = Port::GameName(mon.nickname);
    out.name = out.name.empty() ? called : out.name + "  (" + called + ")";
    char place[64];
    snprintf(place, sizeof place, Port_GameTextString("PORT_SAVES_BOX"), mon.box + 1);
    out.place = mon.box < 0 ? Port_GameTextString("PORT_SAVES_PARTY") : place;

    const std::string species = SpeciesIn(rules, mon);
    std::vector<std::string> moves, kept, left, refused;
    std::vector<int> ppUps;
    for (size_t i = 0; i < mon.moves.size() && i < 4; i++) {
        const bool known = rules.moves.count(Id(mon.moves[i])) != 0;
        (known ? kept : left).push_back(MoveName(mon.moves[i]));
        if (!known) continue;
        if (limits.moves && limits.moves->count(Id(mon.moves[i])) == 0) refused.push_back(kept.back());
        moves.push_back(Id(mon.moves[i]));
        ppUps.push_back(mon.ppUps[i]);
    }
    ppUps.resize(4);
    const std::string item = mon.item2 != 0 ? rules.ItemName(mon.item2) : rules.FindItem(Id(mon.item)) != 0 ? Id(mon.item) : "";
    const int ownItem = mon.item2 != 0 ? mon.item2 : ShowdownReplay::FindItem(Id(mon.item));
    const std::string itemName = Named(ownItem != 0 ? reinterpret_cast<const char*>(Item_GetName((uint8_t)ownItem)) : "", mon.item);
    std::string ability;
    if (const auto entry = rules.species.find(species); entry != rules.species.end())
        for (const std::string& name : entry->second.abilities)
            if (Id(name) == Id(mon.ability)) ability = name;
    const std::string nature = mon.nature >= 0 && mon.nature < 25 && rules.gen >= 3 ? kNatures[mon.nature] : "";

    if (item.empty() && !itemName.empty()) left.insert(left.begin(), itemName);
    // With level limits it battles at its own level, or at the nearest they allow if the cup adjusts it
    const bool ownLevel = limits.maxLevel != 0;
    const int level = ownLevel ? std::clamp(mon.level, limits.minLevel, limits.maxLevel) : cupLevel;
    const std::string adjusted = ownLevel && level != mon.level ? Numbered("PORT_SAVES_LEVEL", level, 0) : "";
    std::vector<std::string> lines = { Joined({ adjusted, ability, nature, item.empty() ? "" : itemName }, ", ") };
    AddPairs(lines, kept);
    if (!left.empty()) {
        lines.push_back(Port_GameTextString("PORT_SAVES_LEFT"));
        if (const size_t at = lines.back().find("%s"); at != std::string::npos) lines.back().replace(at, 2, Joined(left, ", "));
        if (lines.back().size() > kLine) lines.back() = lines.back().substr(0, kLine - 3) + "...";
    }
    out.details = Joined(lines, "\n");

    if (species.empty()) out.problem = Port_GameTextString("PORT_SAVES_NO_SPECIES");
    else if (limits.pokemon && limits.pokemon->count(species) == 0) out.problem = Port_GameTextString("PORT_SAVES_NOT_ALLOWED");
    else if (!adjusted.empty() && !limits.adjustLevels) out.problem = Numbered("PORT_SAVES_WRONG_LEVEL", limits.minLevel, limits.maxLevel);
    else if (moves.empty()) out.problem = Port_GameTextString("PORT_SAVES_NO_MOVES");
    else if (!refused.empty()) {
        std::vector<std::string> problem = { Port_GameTextString("PORT_SAVES_WRONG_MOVES") };
        AddPairs(problem, refused);
        out.problem = Joined(problem, "\n");
    } else if (!illegal.empty() && strict) {
        // Showdown's words, which are English. (One that ends with a colon goes on in the next)
        std::string said = illegal[0] + (illegal[0].back() == ':' && illegal.size() > 1 ? " " + illegal[1] : "");
        if (size_t end = 3 * kLine - 23; said.size() > end + 3) {
            while ((said[end] & 0xC0) == 0x80) end--; // (not in the middle of a letter)
            said = said.substr(0, end) + "...";
        }
        out.problem = std::string(Port_GameTextString("PORT_SAVES_NOT_LEGAL")) + "\n" + Port_GameTextWrapped(said.c_str(), kLine);
    } else if (!illegal.empty()) {
        std::vector<std::string> problem = { Port_GameTextString("PORT_SAVES_CANNOT_LEARN") }, names;
        for (const std::string& move : illegal) names.push_back(MoveName(move));
        AddPairs(problem, names);
        out.problem = Joined(problem, "\n");
    }
    if (!out.problem.empty()) return out;
    json ivs, evs;
    for (int i = 0; i < 6; i++) {
        ivs[kStats[i]] = std::clamp(mon.ivs[i], 0, 31);
        evs[kStats[i]] = std::clamp(mon.evs[i], 0, 255);
    }
    json text = { { "species", species }, { "moves", moves }, { "ppUps", ppUps }, { "level", level }, { "ivs", ivs }, { "evs", evs }, { "nickname", mon.nickname }, { "shiny", mon.shiny } };
    if (!item.empty()) text["item"] = item;
    if (!ability.empty()) text["ability"] = ability;
    if (!nature.empty()) text["nature"] = nature;
    if (mon.gender != 0) text["gender"] = std::string(1, mon.gender);
    out.text = text.dump(-1, ' ', false, json::error_handler_t::replace);
    return out;
}

// What is not legal about each Pokémon, checked as it is in the save, by the data of the save's game
std::vector<std::vector<std::string>> CheckLegality(const Listed& listed) {
    const ModCups::Legality legality = ModCups::LegalityOf(gCup);
    if (legality == ModCups::Legality::Off) return std::vector<std::vector<std::string>>(listed.mons.size());
    json sets = json::array();
    for (const SavedMons::Mon& mon : listed.mons) {
        json ivs, evs;
        for (int i = 0; i < 6; i++) {
            ivs[kStats[i]] = mon.ivs[i];
            evs[kStats[i]] = mon.evs[i];
        }
        sets.push_back({ { "mod", listed.data }, { "species", mon.species }, { "moves", mon.moves }, { "item", mon.item }, { "ability", mon.ability }, { "level", mon.level }, { "ivs", ivs }, { "evs", evs },
                         { "nature", mon.nature >= 0 && mon.nature < 25 ? kNatures[mon.nature] : "" }, { "gender", mon.gender != 0 ? std::string(1, mon.gender) : "" }, { "shiny", mon.shiny } });
    }
    auto problems = ShowdownCup::Check(sets.dump(-1, ' ', false, json::error_handler_t::replace), legality == ModCups::Legality::Strict);
    problems.resize(listed.mons.size());
    return problems;
}

// The simulator's data for a game: the generation's, but for the games whose Pokémon learn other moves
std::string DataOf(const SavedMons::Game& game) {
    static const std::map<std::string, std::string> kOwn = { { "lgpe", "gen7letsgo" }, { "bdsp", "gen8bdsp" }, { "pla", "gen8legends" }, { "za", "gen9legends" } };
    const auto own = kOwn.find(game.id);
    return own != kOwn.end() ? own->second : "gen" + std::to_string(game.generation);
}

Listed& LookInto(int save) {
    Listed& listed = gSaves.at(save);
    if (!listed.candidates.empty()) return listed;
    const std::string error = ModCups::WithRules(gCup, [&](const ShowdownRules::Rules& rules) {
        const auto illegal = CheckLegality(listed);
        const bool strict = ModCups::LegalityOf(gCup) == ModCups::Legality::Strict;
        for (size_t i = 0; i < listed.mons.size(); i++)
            listed.candidates.push_back(Convert(rules, listed.mons[i], ModCups::LevelOf(gCup), ModCups::LimitsOf(gCup), strict, illegal[i]));
    });
    if (!error.empty()) fprintf(stderr, "[cups] the save %s cannot be used: %s\n", listed.file.c_str(), error.c_str());
    listed.candidates.resize(listed.mons.size());
    if (!error.empty())
        for (Candidate& candidate : listed.candidates) candidate = { "", "", "", Port_GameTextWrapped(error.c_str(), kLine), "" };
    return listed;
}

void Notify(const std::string& message) {
    if (auto window = Port::GetWindow(); window != nullptr && window->GetGui() != nullptr) window->GetGui()->GetGameOverlay()->TextDrawNotification(10.0f, true, "%s", message.c_str());
}

// A save file dropped onto the window is copied into the folder
bool OnDrop(char* path) {
    std::vector<uint8_t> data;
    SavedMons::Save save;
    if (path == nullptr || !ReadFile(fs::u8path(path), data) || !SavedMons::Read(data, save) || save.mons.empty()) return false;
    const fs::path source = fs::u8path(path);
    std::error_code error;
    fs::create_directories(Folder(), error);
    for (int n = 1;; n++) { // (a folder of its own, as many saves go by the same name)
        const fs::path folder = Folder() / fs::u8path(std::string(save.game->id) + (n > 1 ? " " + std::to_string(n) : ""));
        std::vector<uint8_t> there;
        if (fs::exists(folder / source.filename(), error) && ReadFile(folder / source.filename(), there)) {
            if (there == data) break;
            continue;
        }
        fs::create_directories(folder, error);
        fs::copy_file(source, folder / source.filename(), fs::copy_options::overwrite_existing, error);
        break;
    }
    if (error) Notify("Could not copy the save into " + Port::PathUtf8(Folder()));
    else Notify(std::string(save.game->name) + ": " + std::to_string(save.mons.size()) + " Pokémon for custom cups");
    return true;
}

} // namespace

extern "C" {

int Port_CupSaves_Open(int cup) {
    Port_CupSaves_Close();
    gCup = cup;
    const auto* allowed = ModCups::SavesOf(cup);
    std::error_code error;
    fs::create_directories(Folder(), error); // so that it can be found
    if (allowed != nullptr && allowed->empty()) return 0;
    for (const auto& [path, label] : Files()) {
        std::vector<uint8_t> data;
        SavedMons::Save save;
        if (!ReadFile(path, data) || !SavedMons::Read(std::move(data), save) || save.mons.empty()) continue;
        if (!Takes(allowed, *save.game)) continue;
        gSaves.push_back({ Port::GameText(save.game->name), Port::GameText(Shortened(label)), DataOf(*save.game), std::move(save.mons), {} });
    }
    return (int)gSaves.size();
}

void Port_CupSaves_Close(void) {
    gCup = -1;
    gSaves.clear();
    gChosen.clear();
}

void Port_CupSaves_Save(int save, CupSaveInfo* info) {
    const Listed& listed = gSaves.at(save);
    *info = { listed.game.c_str(), listed.file.c_str(), (int)listed.mons.size(), (int)std::count_if(gChosen.begin(), gChosen.end(), [&](const auto& chosen) { return chosen.first == save; }) };
}

void Port_CupSaves_Mon(int save, int mon, CupSaveMonInfo* info) {
    const Listed& listed = LookInto(save);
    const Candidate& it = listed.candidates.at(mon);
    *info = { it.name.c_str(), it.place.c_str(), it.details.c_str(), it.problem.c_str(), listed.mons[mon].box, listed.mons[mon].level,
              std::count(gChosen.begin(), gChosen.end(), std::make_pair(save, mon)) != 0 };
}

int Port_CupSaves_Toggle(int save, int mon) {
    const std::pair<int, int> one = { save, mon };
    if (const auto it = std::find(gChosen.begin(), gChosen.end(), one); it != gChosen.end()) {
        gChosen.erase(it);
        return 1;
    }
    if (LookInto(save).candidates.at(mon).text.empty() || gChosen.size() >= CUP_SAVES_MOST) return 0;
    gChosen.push_back(one);
    return 1;
}

int Port_CupSaves_Chosen(void) {
    return (int)gChosen.size();
}

const char* Port_CupSaves_Help(void) {
    static std::string text;
    const ModCups::Limits& limits = ModCups::LimitsOf(gCup);
    text = Numbered("PORT_SAVES_HELP", CUP_SAVES_MOST, 0) + "\n";
    if (limits.maxLevel == 0) text += Numbered("PORT_SAVES_HELP_LEVEL", ModCups::LevelOf(gCup), 0);
    else text += Numbered(limits.adjustLevels ? "PORT_SAVES_HELP_ADJUST" : "PORT_SAVES_WRONG_LEVEL", limits.minLevel, limits.maxLevel);
    return text.c_str();
}

void Port_CupSaves_Bring(int cup) {
    std::vector<std::string> mons;
    for (const auto& [save, mon] : gChosen) mons.push_back(gSaves[save].candidates[mon].text);
    ModCups::Bring(cup, mons);
}

void Port_CupSaves_Init(void) {
    auto window = Port::GetWindow();
    auto drop = window != nullptr ? window->GetContext()->GetChildren().GetFirst<Ship::FileDrop>() : nullptr;
    if (drop != nullptr) drop->RegisterDropHandler(OnDrop);
}

} // extern "C"
