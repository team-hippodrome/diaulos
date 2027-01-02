// Battles decided by Pokémon Showdown's simulator (docs/SHOWDOWN_BATTLES.md).
//
// The simulator is the stateful fork (bike-noonwood/pokemon-showdown-stateful, sim/STATEFUL-LOG.md), run as a program
// of its own (`node pokemon-showdown simulate-battle`) and spoken to over its standard input and output. Each time it
// waits for the players it sends a Log: the whole battle state before and after, and the events in between. The game's
// engine asks for commands at the same moments (BattleThread_RequestTurnChoices), so one Log is what the engine plays between two asks:
//   Chosen   both sides' commands go to the simulator; its next Log becomes the steering (replay_steer.c, live) that
//            makes the engine's rolls and damage come out as the events say. The end of the turn is played from the
//            events directly (showdown_residual.c).
//   Settle   before the next ask, what the engine ended up with is compared with the Log's endState. Everything the
//            game shows has to be the same; counters the player cannot see (turns of sleep left, a Substitute's HP) are
//            taken over from the simulator.
// A difference is a gap: something the simulator did that the game could not show. How much such a gap matters cannot
// be told, so the program stops there (Gap). The suspend record, written at every turn's start, lets Battle Debug go
// on from that turn: it holds the teams and every command, which the simulator plays again from the same seed.
//
// Files, in the data folder's showdown/: suspend.json, mismatches.log (every comparison that differed), last.log (what
// was sent and every Log).
// Switches: PORT_SHOWDOWN_BATTLES=1, PORT_SHOWDOWN_DIR (the simulator's folder), PORT_SHOWDOWN_NODE (Node's program),
// PORT_SHOWDOWN_SEED=a,b,c,d. For tests: PORT_SHOWDOWN_ON_GAP=continue (note the gap, take the simulator's state and
// go on), PORT_SHOWDOWN_AUTO=1 (the COM plays 1P too), PORT_SHOWDOWN_FUZZ=<seed> (random moves, 5 PP each, and items
// for every Pokémon), PORT_SHOWDOWN_GAP_AT=<turn> (a gap in that turn, to test the crash and the resuming).
// PORT_SHOWDOWN_RULES=<file> fights with other rules (showdown_rules.cpp). The game's engine then plays nothing:
// showdown_player.cpp shows each Log from its events. With it, PORT_SHOWDOWN_FUZZ picks Pokémon and abilities too, and
// PORT_SHOWDOWN_FUZZ_TYPES=Steel,Fairy only ones of these types; PORT_SHOWDOWN_TEAMS=<file> sets both teams.
// PORT_SHOWDOWN_SCRIPT=<file> plays a battle written down before (tools/showdown_rules/sweep.mjs): its rules, teams and every
// command. What is picked in the game does not count, and the program ends with the battle.
#include "announcer_voice.h"
#include "language_rom.h"
#include "showdown_gimmicks.h"
#include "showdown_battle.h"
#include "showdown_legality.h"

#include <SDL3/SDL.h>
#include <nlohmann/json.hpp>
#include <ship/core/Context.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "replay_steer.h"
#include "rules/port_rules.h"
#include "simulator_setup.h"
#include "showdown_player.h"
#include "showdown_replay.h"
#include "com_weights.h"
#include "mod_cups.h"
#include "mods.h"
#include "showdown_rules.h"

using nlohmann::json;
namespace fs = std::filesystem;
namespace Names = ShowdownReplay;

extern "C" {
uint8_t Move_GetPower(uint8_t move);
extern uint8_t* sBattleTeams[2]; // teams: 0x18 header, 12 party rows of 0x58, then the battle state
extern uint8_t* sBattleActivePartyMons[2]; // active party rows
extern uint8_t* sBattleActiveMons[2]; // battle states
extern void* sBattleContext;       // the battle block
int Port_BattleDebug_Active(void);
int Port_MoveDebug_Active(void);
int Port_TextToUtf8(const char* text, char* out, int size);
void BattleHud_InitSideDisplayState(uint8_t side, uint8_t* row); // the HUD's copy of a party row
void Pokemon_RecalcStats(uint8_t* row);               // a party row's stats from its species, level, DVs and Stat Exp
char* Pokemon_GetSpeciesName(uint8_t species);
uint8_t Move_GetBasePp(uint8_t move); // its PP
void BattleCom_InitAllTrackedMemory(void);            // what a COM believes of the other side, anew
void BattleStats_RecalculateAllModified(uint8_t* state, uint8_t status); // a battle state's stats with their stages and what status does
uint8_t Move_GetMaxPp(uint8_t move, uint8_t pp); // the most it can have with the PP Ups in pp's upper bits
extern int32_t sBattleThreadStopRequested;           // the battle is over
extern uint16_t sBattleCurrentDamage;
void BattleDialogue_ClearArmedEvents(uint8_t side);
uint8_t Battle_GetTurnChoicePromptMode(uint8_t side); // readies a side for a command: 1 it picks, 12 its move is set
void BattleThread_RequestTurnChoices(uint8_t first, uint8_t second, uint8_t midTurn); // asks for the commands
void BattleSnapshot_BuildCurrentHeader(uint8_t side, uint8_t animation);
void BattleSnapshot_AdvanceWriteSlot(void);
void BattleSnapshot_FlushAndWait(void); // plays what is written
void Battle_SignalBattleEnd(uint8_t winner);
}

namespace {

constexpr const char* kPlayer[2] = { "1P", "2P" };
constexpr const char* kSide[2] = { "p1", "p2" };
constexpr int kTeamBytes = 0x4E0;
constexpr int kReadTimeoutMs = 20000;

template <class T> T Get(const uint8_t* p, int at) {
    T v;
    memcpy(&v, p + at, sizeof v);
    return v;
}
template <class T> void Put(uint8_t* p, int at, T v) {
    memcpy(p + at, &v, sizeof v);
}
uint16_t U16(const uint8_t* p, int at) {
    return Get<uint16_t>(p, at);
}
uint8_t* RowOf(int side, int row) {
    return sBattleTeams[side] + 0x18 + row * 0x58;
}
uint8_t* Battle() {
    return static_cast<uint8_t*>(sBattleContext);
}

std::string Utf8(const fs::path& path) {
    const auto text = path.u8string(); // (char8_t in C++20)
    return std::string(text.begin(), text.end());
}

fs::path Folder() {
    static const fs::path path = [] {
        fs::path p = fs::u8path(Ship::Context::GetPathRelativeToAppDirectory("showdown"));
        std::error_code error;
        fs::create_directories(p, error);
        return p;
    }();
    return path;
}

bool EnvOn(const char* name) {
    const char* v = getenv(name);
    return v != nullptr && *v != 0 && strcmp(v, "0") != 0;
}

// ---- the simulator's process ----

class Simulator {
  public:
    ~Simulator() { Stop(); }

    bool Start(std::string& error) {
        const fs::path dir = FindFolder();
        if (dir.empty()) {
            error = "the simulator is not there or not built. The game offers to download it in Custom Cups and Battle Debug; "
                    "docs/SHOWDOWN_BATTLES.md has the other ways";
            return false;
        }
        const std::string node = NodeProgram(), script = Utf8(dir / "pokemon-showdown");
        const std::string mods = Mods::SimulatorScript(Utf8(Folder()));
        std::vector<const char*> args = { node.c_str() };
        if (!mods.empty()) args.insert(args.end(), { "--require", mods.c_str() });
        args.insert(args.end(), { script.c_str(), "simulate-battle", "--skip-build", nullptr });
        SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args.data());
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_APP);
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_INHERITED);
        mProcess = SDL_CreateProcessWithProperties(props);
        SDL_DestroyProperties(props);
        if (mProcess == nullptr) {
            error = std::string("Node could not be started (") + SDL_GetError() +
                    "): install Node 22 or newer, or name its program in PORT_SHOWDOWN_NODE";
            return false;
        }
        mBuffer.clear();
        mTrace.open(Folder() / "last.log", std::ios::binary | std::ios::trunc);
        return true;
    }

    void Stop() {
        if (mProcess == nullptr) return;
        SDL_KillProcess(mProcess, true);
        SDL_WaitProcess(mProcess, true, nullptr);
        SDL_DestroyProcess(mProcess);
        mProcess = nullptr;
        mTrace.close();
    }

    void Send(const std::string& line) {
        const std::string text = line + "\n";
        SDL_IOStream* in = SDL_GetProcessInput(mProcess);
        size_t at = 0;
        const Uint64 until = SDL_GetTicks() + kReadTimeoutMs;
        while (in != nullptr && at < text.size() && SDL_GetTicks() < until) {
            const size_t n = SDL_WriteIO(in, text.data() + at, text.size() - at);
            at += n;
            if (n == 0 && SDL_GetIOStatus(in) != SDL_IO_STATUS_NOT_READY) break;
            if (n == 0) SDL_Delay(1);
        }
        if (in != nullptr) SDL_FlushIO(in);
        mTrace << text << std::flush;
    }

    // The next Log. False with error set: a command it refused (refused is set too), or the simulator is gone
    bool ReadLog(json& log, bool& refused, std::string& error) {
        std::string line, type;
        refused = false;
        while (ReadLine(line, error)) {
            if (type.empty()) {
                type = line;
            } else if (line.empty()) {
                type.clear();
            } else if (type == "log") {
                mTrace << line << "\n" << std::flush;
                log = json::parse(line, nullptr, false);
                if (log.is_object()) return true;
                error = "the simulator sent a Log that is not JSON";
                return false;
            } else if (line.rfind("|error|", 0) == 0) {
                mTrace << line << "\n" << std::flush;
                error = line.substr(7);
                refused = true;
                return false;
            }
        }
        return false;
    }

    static std::string NodeProgram() {
        const char* node = getenv("PORT_SHOWDOWN_NODE");
        if (node != nullptr && *node) return node;
        const std::string downloaded = SimulatorSetup::Node();
        return downloaded.empty() ? "node" : downloaded;
    }

    // Its major version; 0: there is no Node
    static int NodeVersion() {
        const std::string node = NodeProgram();
        const char* const args[] = { node.c_str(), "--version", nullptr };
        SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void*)args);
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
        SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true); // (no console window on Windows)
        SDL_Process* process = SDL_CreateProcessWithProperties(props);
        SDL_DestroyProperties(props);
        if (process == nullptr) return 0;
        char* said = (char*)SDL_ReadProcess(process, nullptr, nullptr); // "v24.24.0"
        const int version = said != nullptr && said[0] == 'v' ? atoi(said + 1) : 0;
        SDL_free(said);
        SDL_DestroyProcess(process);
        return version;
    }

    static fs::path FindFolder() {
        std::vector<fs::path> places;
        if (const char* dir = getenv("PORT_SHOWDOWN_DIR"); dir != nullptr && *dir) {
            places.push_back(fs::u8path(dir));
        } else {
            const fs::path data = fs::u8path(Ship::Context::GetAppDirectoryPath());
            const char* base = SDL_GetBasePath();
            places = { data / "pokemon-showdown-stateful", "pokemon-showdown-stateful",
                       fs::path("..") / "pokemon-showdown-stateful" };
            if (base != nullptr) {
                places.push_back(fs::u8path(base) / "pokemon-showdown-stateful");
                places.push_back(fs::u8path(base) / ".." / "pokemon-showdown-stateful");
            }
        }
        if (const fs::path downloaded = SimulatorSetup::Simulator(); !downloaded.empty()) places.push_back(downloaded);
        std::error_code error;
        for (const auto& p : places) {
            if (fs::exists(p / "pokemon-showdown", error) && fs::exists(p / "dist" / "sim", error)) return p;
        }
        return {};
    }

  private:
    bool ReadLine(std::string& line, std::string& error) {
        const Uint64 until = SDL_GetTicks() + kReadTimeoutMs;
        SDL_IOStream* out = mProcess != nullptr ? SDL_GetProcessOutput(mProcess) : nullptr;
        for (;;) {
            const size_t end = mBuffer.find('\n');
            if (end != std::string::npos) {
                line = mBuffer.substr(0, end);
                mBuffer.erase(0, end + 1);
                if (!line.empty() && line.back() == '\r') line.pop_back();
                return true;
            }
            char chunk[16384];
            const size_t n = out != nullptr ? SDL_ReadIO(out, chunk, sizeof chunk) : 0;
            if (n > 0) {
                mBuffer.append(chunk, n);
                continue;
            }
            if (out == nullptr || SDL_GetIOStatus(out) != SDL_IO_STATUS_NOT_READY) {
                error = "the simulator stopped (its own message is on the console)";
                return false;
            }
            if (SDL_GetTicks() > until) {
                error = "the simulator did not answer";
                return false;
            }
            SDL_Delay(1);
        }
    }

    SDL_Process* mProcess = nullptr;
    std::string mBuffer;
    std::ofstream mTrace;
};

// ---- the battle ----

ShowdownRules::Rules sRules; // what the battle is fought with

// A custom cup's rules are there from its rental screen to its last battle, and what it borrows numbers for keeps them
struct Held {
    std::string rulesFile; // empty: no cup
    bool shared = false; // ShowdownCup::Share
    std::map<int, std::string> species, moves, items;
    decltype(ShowdownRules::Rules::speciesUsed) speciesUsed{}, movesUsed{};
    json record; // the cup's part of the suspend record
};
Held sHeld;
ShowdownRules::Rules sAside; // the shared rules, while a battle is the game's own
bool sSetAside = false;
bool sHidden = false; // ShowdownCup::Hide

struct Session {
    bool active = false;
    bool leadsRead = false; // the first Log is in
    bool settledOnce = false;
    bool over = false;
    bool resuming = false; // the engine starts from the simulator's state, not from a fresh battle
    Simulator sim;
    std::vector<std::string> sent; // everything sent so far: the battle, to be played again
    json log;                      // the Log being played
    std::array<std::vector<int>, 2> rows;               // the simulator's team index -> party row
    std::vector<ShowdownResidual> residual;
    std::array<std::vector<int>, 2> hpValues; // every HP the Log's events give each side
    std::array<std::array<std::string, 6>, 2> abilities; // by party row
    std::array<std::array<std::string, 6>, 2> teraTypes; // the same; empty: its first type
    ShowdownBattleSetup setup{};
    std::string startBlock; // the battle block's teams as they were at the start (hex)
    std::string rulesFile;
    std::ofstream shown; // every line the battle screen says, for reading after a test
    json suspend; // the record on disk
    int gaps = 0, notes = 0;
    struct Struggle {
        uint8_t* row = nullptr; // the party row that has to, or may not use some moves
        uint8_t pp[4];
        int barred = 0; // a bit for each of those
    };
    std::array<Struggle, 2> struggles;
};
Session s;
bool sToggled = false;
json sResume; // a suspend record about to be resumed
json sScript; // PORT_SHOWDOWN_SCRIPT: { "rules", "1P", "2P" (as LoadTeams reads them), "start": [lines], "steps": [[lines]] }
size_t sScriptStep = 0;

int Step() {
    return s.log.is_object() ? s.log.value("step", -1) : -1;
}
int Turn() {
    return s.log.is_object() ? s.log.value("turn", 0) : 0;
}

void WriteNote(const std::string& text) {
    static std::ofstream out(Folder() / "mismatches.log", std::ios::binary | std::ios::app);
    out << text << "\n" << std::flush;
    fprintf(stderr, "[showdown] %s\n", text.c_str());
}

void SaveSuspend() {
    const fs::path path = Folder() / "suspend.json", temp = Folder() / "suspend.json.tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        out << s.suspend.dump(1);
        if (!out) return;
    }
    std::error_code error;
    fs::rename(temp, path, error);
}

void RemoveSuspend() {
    if (sHeld.shared) return; // (these battles leave no record: one that is there is another battle's)
    std::error_code error;
    fs::remove(Folder() / "suspend.json", error);
}

std::string Hex(const uint8_t* p, size_t n) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    for (size_t i = 0; i < n; i++) {
        out += digits[p[i] >> 4];
        out += digits[p[i] & 15];
    }
    return out;
}

[[noreturn]] void Crash(const std::string& what, bool canResume) {
    std::string message = "This battle is decided by Pokemon Showdown, and Showdown did something the game cannot show:\n\n" +
                          what + "\n\n";
    if (canResume) {
        message += "The battle was saved at the start of turn " + std::to_string(s.suspend.value("turn", 0)) +
                   (sHeld.rulesFile.empty() ? ". Battle Debug can resume it (Start on its list).\n\n" : ". The Custom Cups menu can resume it (Start).\n\n");
    }
    message += "Details: " + Utf8(Folder() / "mismatches.log");
    fprintf(stderr, "[showdown] CRASH: %s\n", message.c_str());
    s.sim.Stop();
#ifndef __APPLE__ // (there only the main thread may open a window)
    const char* driver = SDL_GetCurrentVideoDriver();
    if (!EnvOn("PORT_SHOWDOWN_NO_DIALOG") && driver != nullptr && strcmp(driver, "dummy") != 0) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Diaulos", message.c_str(), nullptr);
    }
#endif
    fflush(stderr);
    abort();
}

void Gap(const std::string& what) {
    s.gaps++;
    WriteNote("GAP step " + std::to_string(Step()) + " turn " + std::to_string(Turn()) + ": " + what);
    if (const char* v = getenv("PORT_SHOWDOWN_ON_GAP"); v != nullptr && strcmp(v, "continue") == 0) return;
    const bool saved = s.suspend.is_object() && s.suspend.contains("sent");
    if (saved) {
        s.suspend["reason"] = what;
        s.suspend["failedLog"] = s.log;
        SaveSuspend();
    }
    Crash(what, saved);
}

// ---- teams ----

std::string AbilityOf(int side, int row) {
    return s.abilities[side][row].empty() ? "No Ability" : s.abilities[side][row];
}

void SetSpecies(uint8_t* row, int species) {
    row[0] = (uint8_t)species;
    memset(row + 0x34, 0, 11);
    strncpy(reinterpret_cast<char*>(row + 0x34), sRules.speciesStandIns.count(species) ? sRules.species[sRules.SpeciesId(species)].name.c_str() : Pokemon_GetSpeciesName(species), 10);
    Pokemon_RecalcStats(row);
    Put(row, 0x26, U16(row, 0x28));
}

void SetMove(uint8_t* row, int slot, int move) {
    row[2 + slot] = (uint8_t)move;
    row[0x18 + slot] = move != 0 ? Move_GetBasePp((uint8_t)move) : 0;
}

// Test aid (PORT_SHOWDOWN_TEAMS=<file>): { "1P": [ { "species", "moves", "item", "ability" }, ... ], "2P": [ ... ] } in
// the simulator's names, over the first Pokémon of the teams brought
void LoadTeams(const char* path) {
    try {
        std::ifstream in(fs::u8path(path), std::ios::binary);
        const json file = json::parse(in);
        for (int side = 0; side < 2; side++) { // what the game has keeps its own number
            for (const json& mon : file.value(kPlayer[side], json::array())) {
                sRules.speciesUsed[Names::FindSpecies(mon.at("species"))] = true;
                for (const json& move : mon.at("moves")) sRules.movesUsed[Names::FindMove(move)] = true;
            }
        }
        for (int side = 0; side < 2; side++) {
            uint8_t* team = sBattleTeams[side];
            int i = 0;
            for (const json& mon : file.value(kPlayer[side], json::array())) {
                if (i == 6) break;
                uint8_t* row = RowOf(side, i);
                if (i >= team[8]) memcpy(row, RowOf(side, 0), 0x58);
                const int species = sRules.FindSpecies(mon.at("species"));
                if (species == 0) Crash(mon["species"].get<std::string>() + " does not exist in " + sRules.name, false);
                SetSpecies(row, species);
                for (int m = 0; m < 4; m++)
                    SetMove(row, m, m < (int)mon.at("moves").size() ? sRules.FindMove(mon["moves"][m]) : 0);
                row[1] = (uint8_t)sRules.FindItem(mon.value("item", ""));
                if (mon.contains("level")) {
                    row[0x1D] = (uint8_t)mon["level"].get<int>();
                    Pokemon_RecalcStats(row);
                }
                s.teraTypes[side][i] = mon.value("teraType", "");
                s.abilities[side][i++] = mon.value("ability", "");
            }
            if (i > 0) team[7] = team[8] = (uint8_t)i;
        }
    } catch (const json::exception& e) {
        Crash(std::string("the teams file is not usable: ") + e.what(), false);
    }
}

// Shared rules: whether one of the stand-ins is on a team
bool StandInPlays() {
    for (int side = 0; side < 2; side++)
        for (int i = 0; i < sBattleTeams[side][8]; i++)
            if (sHeld.species.count(RowOf(side, i)[0])) return true;
    return false;
}

// Shared rules: a Pokémon of the game's (from a Game Pak, say) may know the move whose number a stand-in's move took in the
// menus. In the battle that one gets a number nobody's move has
void RenumberMoves() {
    std::vector<std::pair<uint8_t*, std::string>> standIns;
    sRules.movesUsed = {};
    for (int side = 0; side < 2; side++) {
        for (int i = 0; i < 12; i++) {
            uint8_t* row = RowOf(side, i);
            const bool own = sHeld.species.count(row[0]) == 0;
            for (int m = 0; m < 4; m++) {
                uint8_t* move = row + 2 + m;
                if (!own && sRules.moveStandIns.count(*move)) standIns.emplace_back(move, sRules.MoveId(*move));
                else if (*move < 252) sRules.movesUsed[*move] = true;
            }
        }
    }
    sRules.DropMoveStandIns();
    for (auto& [move, id] : standIns) *move = (uint8_t)sRules.FindMove(id);
}

// What the menus hold comes back after a battle, without what it added
void RestoreHeld() {
    ShowdownGimmicks::Reset();
    if (sSetAside) {
        sRules = std::move(sAside);
        sAside = {};
        sSetAside = false;
    }
    Mods::Unbind();
    sRules.DropMoveStandIns();
    sRules.itemStandIns = sHeld.items;
    sRules.speciesStandIns = sHeld.species;
    sRules.speciesUsed = sHeld.speciesUsed;
    sRules.movesUsed = sHeld.movesUsed;
    for (auto& entry : sHeld.species) sRules.StandInSpecies(entry.first, entry.second);
    for (auto& entry : sHeld.moves) sRules.StandInMove(entry.first, entry.second, entry.second);
}

// A cup's nicknames anew: a character past the game's own font has another number in each run (Port::GameName)
void NameAgain() {
    if (sHeld.rulesFile.empty()) return;
    for (int i = 0; i < sBattleTeams[0][8]; i++) {
        uint8_t* row = RowOf(0, i);
        const auto* extra = ModCups::ExtraOf(0, row);
        if (extra == nullptr || extra->nickname.empty()) continue;
        memset(row + 0x34, 0, 11);
        memcpy(row + 0x34, extra->nickname.data(), std::min<size_t>(extra->nickname.size(), 10));
    }
}

// A rules file's battle: what the teams have that does not exist there is left out, and abilities are given
void ApplyRules() {
    const auto isFull = [](const uint8_t* row, int m) {
        const uint8_t pp = row[0x18 + m];
        return (pp & 0x3F) >= (Move_GetMaxPp(row[2 + m], pp) & 0x3F);
    };
    std::array<std::array<std::array<bool, 4>, 12>, 2> full{}; // (by the player's battle rules, which the menus had)
    for (int side = 0; side < 2; side++)
        for (int i = 0; i < sBattleTeams[side][8]; i++)
            for (int m = 0; m < 4; m++) full[side][i][m] = isFull(RowOf(side, i), m);
    Port_Rules_KeepOwn(1);
    for (int side = 0; side < 2; side++) {
        for (int i = 0; i < sBattleTeams[side][8]; i++) {
            uint8_t* row = RowOf(side, i);
            const auto mon = sRules.species.find(sRules.SpeciesId(row[0]));
            if (mon == sRules.species.end())
                Crash(sRules.SpeciesId(row[0]) + " does not exist in " + sRules.name, false);
            int kept = 0;
            for (int m = 0; m < 4; m++) {
                if (row[2 + m] == 0 || !sRules.HasMove(row[2 + m])) continue;
                row[2 + kept] = row[2 + m];
                // full stays full; the simulator would keep fewer PP than its rules give
                const uint8_t pp = row[0x18 + m];
                const int move = row[2 + m], most = sRules.MaxPp(move, Move_GetBasePp((uint8_t)move), pp >> 6);
                row[0x18 + kept++] = (uint8_t)((full[side][i][m] ? most : std::min(pp & 0x3F, most)) | (pp & 0xC0));
            }
            for (; kept < 4; kept++) row[2 + kept] = row[0x18 + kept] = 0;
            if (sRules.ItemName(row[1]).empty()) row[1] = 0;
            if (const auto* extra = sHeld.rulesFile.empty() ? nullptr : ModCups::ExtraOf(side, row)) s.abilities[side][i] = extra->ability;
            if (s.abilities[side][i].empty() && !mon->second.abilities.empty()) s.abilities[side][i] = mon->second.abilities[0];
        }
    }
}

std::string NameOf(int side, const uint8_t* row, const std::vector<std::string>& used) {
    char text[64] = "";
    Port_TextToUtf8(reinterpret_cast<const char*>(row + 0x34), text, sizeof text);
    std::string name;
    for (const char* p = text; *p; p++)
        if (*p != '|' && *p != ',' && *p != '\n') name += *p;
    if (name.empty()) name = sRules.SpeciesId(row[0]);
    // the simulator finds an event's Pokémon in the team by its name, so each name is used once in a team
    std::string unique = name;
    for (int n = 2; std::find(used.begin(), used.end(), unique) != used.end(); n++) unique = name + " " + std::to_string(n);
    return unique;
}

json TeamOf(int side) {
    const uint8_t* team = sBattleTeams[side];
    const int brought = team[8], lead = team[10];
    json out = json::array();

    // Showdown sends the first Pokémon out
    s.rows[side].clear();
    std::vector<std::string> names;
    s.rows[side].push_back(lead);
    for (int row = 0; row < brought; row++)
        if (row != lead) s.rows[side].push_back(row);
    for (int rowIndex : s.rows[side]) {
        const uint8_t* row = RowOf(side, rowIndex);
        // Stat Exp and DVs: hp atk def spe spc, and the DVs of attack, defense, speed and special (4 bits each)
        const int dvs = U16(row, 0x16);
        const int atk = dvs >> 12, def = dvs >> 8 & 15, spe = dvs >> 4 & 15, spc = dvs & 15;
        const int hp = (atk & 1) << 3 | (def & 1) << 2 | (spe & 1) << 1 | (spc & 1);
        auto ev = [&](int stat) { // the game adds floor(ceil(sqrt(Stat Exp)) / 4), Showdown floor(EV / 4)
            const int exp = U16(row, 0xC + stat * 2);
            int root = 0;
            while (root < 255 && root * root < exp) root++;
            return root;
        };
        std::string nature, gender = sRules.speciesStandIns.count(row[0]) ? "" : std::string(1, Names::Gender(row[0], atk));
        json evs = { { "hp", ev(0) }, { "atk", ev(1) }, { "def", ev(2) }, { "spa", ev(4) }, { "spd", ev(4) }, { "spe", ev(3) } };
        json ivs = { { "hp", hp * 2 }, { "atk", atk * 2 }, { "def", def * 2 }, { "spa", spc * 2 }, { "spd", spc * 2 }, { "spe", spe * 2 } };
        if (const auto* extra = sHeld.rulesFile.empty() ? nullptr : ModCups::ExtraOf(side, row)) {
            static const char* const kStats[6] = { "hp", "atk", "def", "spa", "spd", "spe" };
            for (int k = 0; k < 6; k++) {
                evs[kStats[k]] = extra->evs[k];
                ivs[kStats[k]] = extra->ivs[k];
            }
            if (sRules.gen >= 3) nature = extra->nature;
            if (extra->gender == 'M' || extra->gender == 'F' || extra->gender == 'N') gender = extra->gender;
        }
        json moves = json::array(), pp = json::array(), ppUps = json::array();
        for (int m = 0; m < 4; m++) {
            if (row[2 + m] == 0) continue;
            moves.push_back(sRules.MoveId(row[2 + m]));
            pp.push_back(row[0x18 + m] & 0x3F);
            ppUps.push_back(row[0x18 + m] >> 6);
        }
        const std::string name = NameOf(side, row, names);
        names.push_back(name);
        const bool shiny = def == 10 && spe == 10 && spc == 10 && (atk & 2) != 0;
        out.push_back({ { "name", name },
                        { "species", sRules.SpeciesId(row[0]) },
                        { "item", sRules.ItemName(row[1]) },
                        { "ability", AbilityOf(side, rowIndex) },
                        { "moves", moves },
                        { "pp", pp },
                        { "ppUps", ppUps },
                        { "nature", nature },
                        { "gender", gender },
                        { "level", row[0x1D] },
                        { "shiny", shiny },
                        { "happiness", row[0x1C] },
                        { "evs", evs },
                        { "ivs", ivs } });
        if (rowIndex < 6 && !s.teraTypes[side][rowIndex].empty()) out.back()["teraType"] = s.teraTypes[side][rowIndex];
    }
    return out;
}

// Test aid (PORT_SHOWDOWN_SCRIPT)
void LoadScript(const char* path) {
    std::ifstream in(fs::u8path(path), std::ios::binary);
    sScript = json::parse(in, nullptr, false);
    sScriptStep = 0;
    if (!sScript.is_object() || !sScript.contains("steps")) Crash(std::string("the script is not usable: ") + path, false);
}

// Test aid: moves and items at random, to meet more of what the simulator can do than the game's trainers show
void Fuzz(uint32_t seed) {
    auto next = [&seed](int n) {
        seed = seed * 1664525u + 1013904223u;
        return (int)((seed >> 16) % n);
    };
    // (under a rules file also Pokémon and abilities; PORT_SHOWDOWN_FUZZ_TYPES=Steel,Fairy: only of these types)
    std::vector<int> species;
    const char* types = getenv("PORT_SHOWDOWN_FUZZ_TYPES");
    for (auto& mon : sRules.species)
        for (auto& type : mon.second.types)
            if (Names::FindSpecies(mon.first) != 0 && (types == nullptr || strstr(types, type.c_str()) != nullptr)) {
                species.push_back(sRules.FindSpecies(mon.first));
                break;
            }
    for (int side = 0; side < 2; side++) {
        for (int i = 0; i < sBattleTeams[side][8]; i++) {
            uint8_t* row = RowOf(side, i);
            if (!species.empty()) {
                SetSpecies(row, species[next((int)species.size())]);
                const auto& abilities = sRules.species[sRules.SpeciesId(row[0])].abilities;
                s.abilities[side][i] = abilities.empty() ? "" : abilities[next((int)abilities.size())];
            }
            for (int m = 0; m < 4; m++) {
                int move;
                do {
                    move = 1 + next(251);
                } while (move == 165 || !sRules.HasMove(move) || memchr(row + 2, move, m) != nullptr); // (165: Struggle)
                row[2 + m] = (uint8_t)move;
                row[0x18 + m] = move == 166 ? 1 : 5; // (166: Sketch)
            }
            do {
                row[1] = (uint8_t)next(256);
            } while (row[1] != 0 && sRules.ItemName(row[1]).empty() && !(sRules.items.empty() && !sRules.native));
        }
    }
}

void Send(const std::string& line) {
    s.sent.push_back(line);
    s.sim.Send(line);
}

// ---- events -> steering ----

int SideOf(const json& mon) {
    return mon.is_object() && mon.value("side", "") == "p2" ? 1 : 0;
}
std::string Text(const json& event, const char* key) {
    auto it = event.find(key);
    return it != event.end() && it->is_string() ? it->get<std::string>() : "";
}
std::string Tag(const json& event, const char* key) {
    return event.contains("kwargs") ? Text(event["kwargs"], key) : "";
}
bool HasTag(const json& event, const char* key) {
    return event.contains("kwargs") && event["kwargs"].contains(key);
}
// "move: Attract", "item: Berry" -> "attract", "berry"
std::string Effect(const std::string& text) {
    std::string t = text;
    for (const char* prefix : { "move: ", "item: ", "ability: " })
        if (t.rfind(prefix, 0) == 0) t = t.substr(strlen(prefix));
    std::string id;
    for (unsigned char c : t)
        if (isalnum(c)) id += (char)tolower(c);
    return id;
}

struct Action {
    std::string move;                       // its own move this step
    std::vector<std::pair<std::string, std::string>> fields;
    std::string hits;
    bool any = false;
    void Set(const char* key, const std::string& value) {
        any = true;
        for (auto& f : fields)
            if (f.first == key) {
                f.second = value;
                return;
            }
        fields.emplace_back(key, value);
    }
    void Set(const char* key, int value) { Set(key, std::to_string(value)); }
    void SetDefault(const char* key, int value) {
        for (auto& f : fields)
            if (f.first == key) return;
        Set(key, value);
    }
    void Hit(const std::string& outcome) {
        any = true;
        hits += (hits.empty() ? "" : ",") + outcome;
    }
};

// An event of the end of the turn, into s.residual; false if the engine's own code plays it (Future Sight, a faint)
bool Residual(const json& e, const std::string& type, int side) {
    const std::string from = Effect(Tag(e, "from"));
    const int hp = e.contains("hpStatus") && e["hpStatus"].is_object() ? e["hpStatus"].value("hp", 0) : 0;
    auto add = [&](int kind, int value = 0) {
        s.residual.push_back(ShowdownResidual{ kind, side, value });
        return true;
    };
    if (type == "-weather") {
        if (HasTag(e, "upkeep")) return add(SHOWDOWN_RESIDUAL_WEATHER);
        return Effect(Text(e, "weather")) == "none" && add(SHOWDOWN_RESIDUAL_WEATHER_END);
    }
    if (type == "-damage") {
        if (from == "sandstorm") return add(SHOWDOWN_RESIDUAL_SANDSTORM, hp);
        return HasTag(e, "partiallytrapped") && add(SHOWDOWN_RESIDUAL_WRAP, hp);
    }
    if (type == "-heal") {
        if (from == "leftovers") return add(SHOWDOWN_RESIDUAL_LEFTOVERS, hp);
        return (from == "berry" || from == "goldberry" || from == "berryjuice") && add(SHOWDOWN_RESIDUAL_HP_BERRY, hp);
    }
    if (type == "-start") {
        const std::string what = Effect(Text(e, "effect"));
        return what.rfind("perish", 0) == 0 && what.size() == 7 && !HasTag(e, "silent") &&
               add(SHOWDOWN_RESIDUAL_PERISH, what[6] - '0');
    }
    if (type == "-end") {
        if (HasTag(e, "partiallytrapped")) return !HasTag(e, "silent") && from.empty() && add(SHOWDOWN_RESIDUAL_WRAP_END);
        const std::string what = Effect(Text(e, "effect"));
        return (what == "encore" && add(SHOWDOWN_RESIDUAL_ENCORE_END)) ||
               (what == "disable" && add(SHOWDOWN_RESIDUAL_DISABLE_END));
    }
    if (type == "-activate") {
        return Effect(Text(e, "effect")) == "mysteryberry" && add(SHOWDOWN_RESIDUAL_PP_BERRY);
    }
    if (type == "-curestatus") {
        return Text(e, "status") == "frz" && add(SHOWDOWN_RESIDUAL_THAW);
    }
    if (type == "-sideend" && from.empty()) {
        const std::string what = Effect(Text(e, "condition"));
        side = SideOf(e["side"]);
        return (what == "safeguard" && add(SHOWDOWN_RESIDUAL_SAFEGUARD_END)) ||
               (what == "lightscreen" && add(SHOWDOWN_RESIDUAL_LIGHT_SCREEN_END)) ||
               (what == "reflect" && add(SHOWDOWN_RESIDUAL_REFLECT_END));
    }
    return false;
}

// Events that change nothing here: the game says the same by its own rules, or they frame the Log. An event that is
// neither listed nor handled in Steer is a gap.
bool Expected(const std::string& type) {
    static const char* const kKnown[] = {
        "", "player", "teamsize", "gametype", "gen", "tier", "rule", "rated", "start", "clearpoke", "poke", "residual", "upkeep", "turn",
        "win", "tie", "switch", "faint", "-supereffective", "-resisted", "-immune", "-fail", "-notarget", "-heal", "-damage",
        "-sethp", "-status", "-curestatus", "-cureteam", "-boost", "-unboost", "-setboost", "-clearallboost", "-copyboost",
        "-weather", "-sidestart", "-sideend", "-start", "-end", "-item", "-enditem", "-transform", "-activate", "-message",
        "-prepare", "-mustrecharge", "-nothing", "-singlemove", "-singleturn", "-ohko", "-clearpositiveboost", "-anim", "-block"
    };
    return std::find(std::begin(kKnown), std::end(kKnown), type) != std::end(kKnown);
}

void Steer() {
    std::array<Action, 2> actions;
    int actor = -1, first = -1, firstSwitch = -1, lastMover = -1;
    bool futureSight = false, turnEnds = false, turnOver = false;

    s.residual.clear();
    for (auto& values : s.hpValues) values.clear();
    auto act = [&](int side) {
        actor = side;
        if (first < 0) first = side;
        actions[side].any = true;
    };
    for (const json& e : s.log["events"]) {
        const std::string type = Text(e, "type");
        const json& mon = e.contains("pokemon") ? e["pokemon"] : e.contains("source") ? e["source"] : json();
        const bool hasMon = mon.is_object();
        const int side = SideOf(mon), other = 1 - side;
        const std::string from = Effect(Tag(e, "from"));

        if (hasMon && e.contains("hpStatus") && e["hpStatus"].is_object())
            s.hpValues[side].push_back(e["hpStatus"].value("hp", 0));
        // berries are eaten at once there, at the end of the turn in the game
        const bool berry = from == "berry" || from == "goldberry" || from == "berryjuice" ||
                           (type == "-activate" && Effect(Text(e, "effect")) == "mysteryberry");
        if (type == "residual") turnEnds = true;
        if (type == "upkeep") turnOver = true;
        if (!turnOver && type == "-enditem" && HasTag(e, "eat"))
            s.residual.push_back(ShowdownResidual{ SHOWDOWN_RESIDUAL_STATUS_BERRY, side, 0 });
        if (turnOver && type == "-enditem" && (Effect(Text(e, "item")) == "bitterberry" || Effect(Text(e, "item")) == "miracleberry"))
            s.residual.push_back(ShowdownResidual{ SHOWDOWN_RESIDUAL_CONFUSION_BERRY, side, 0 });
        if (turnOver || ((turnEnds || berry) && Residual(e, type, side))) continue;
        if (type == "move") {
            const std::string move = Text(e, "move");
            Action& a = actions[side];
            if (from == "sleeptalk" || from == "metronome") {
                a.Set("call", sRules.FindMove(move));
            } else if (from != "mirrormove") {
                act(side);
            }
            a.move = move;
            lastMover = side;
        } else if (type == "cant") {
            const std::string reason = Effect(Text(e, "reason"));
            act(side);
            if (reason == "slp") actions[side].Set("sleep", "s");
            else if (reason == "par") actions[side].Set("para", 1);
            else if (reason == "flinch") actions[other].Set("eff", 1);
            else if (reason == "attract") actions[side].Set("love", 1);
        } else if (type == "-miss") {
            // (the user's; -end names Future Sight's target)
            actions[side].Set(futureSight ? "fshit" : "hit", 0);
            futureSight = false;
        } else if (type == "-crit") {
            if (actor >= 0) actions[actor].Set("crit", 1);
        } else if (type == "-hitcount") {
            const json& number = e["number"];
            const int hits = number.is_string() ? atoi(number.get<std::string>().c_str()) : 0;
            if (actor >= 0) actions[actor].Set("hits", Effect(actions[actor].move) == "triplekick" ? hits : std::max(hits, 2));
        } else if (type == "drag") {
            if (actor >= 0) actions[actor].Set("drag", s.rows[side][mon.value("index", 0)]);
        } else if (type == "switch") {
            if (firstSwitch < 0) firstSwitch = side;
        } else if (type == "-damage" && e.contains("hpStatus") && e["hpStatus"].is_object()) {
            const int hp = e["hpStatus"].value("hp", 0);
            if (from == "recoil") {
                actions[side].Set("recoil", 1);
            } else if (futureSight) {
                actions[other].Hit(std::to_string(hp));
                futureSight = false;
            } else if (from == "confusion") {
                actions[side].Set("confhit", 1);
                actions[side].Set("confhp", hp);
            } else if (from.empty() && actor >= 0 && side != actor) {
                actions[actor].Hit(std::to_string(hp));
            }
        } else if (type == "-status") {
            const std::string status = Text(e, "status");
            if (actor >= 0 && side != actor) {
                actions[actor].Set("eff", 1);
                if (Effect(actions[actor].move) == "triattack")
                    actions[actor].Set("tri", status == "par" ? 1 : status == "frz" ? 2 : 3);
            }
        } else if (type == "-curestatus") {
            if (Text(e, "status") == "slp" && from.empty() && HasTag(e, "msg") && lastMover != side) {
                act(side);
                actions[side].Set("sleep", "w");
            }
        } else if (type == "-copyboost") {
            actions[side].Set("psych", 1);
        } else if (type == "-boost" && from == "rage") {
            actions[other].Set("rage", 1);
        } else if (type == "-boost" || type == "-unboost") {
            if (actor >= 0 && from.empty() && Names::IsDamagingMoveWithEffect(actions[actor].move) &&
                (side != actor) == (type == "-unboost")) {
                actions[actor].Set("eff", 1);
            }
        } else if (type == "-heal") {
            if (actor >= 0 && side != actor && Effect(actions[actor].move) == "present") actions[actor].Set("pres", 1);
        } else if (type == "-item") {
            if (from == "thief" && hasMon) actions[side].Set("eff", 1);
        } else if (type == "-start") {
            const std::string what = Effect(Text(e, "effect"));
            if (what == "confusion" && !HasTag(e, "silent") && actor >= 0 && side != actor) actions[actor].Set("eff", 1);
            if (what == "encore" && actor >= 0 && side != actor) { // the event does not say which move
                const json& target = s.log["endState"]["sides"][side]["pokemon"][mon.value("index", 0)]["volatiles"];
                if (target.contains("encore")) actions[actor].Set("encore", sRules.FindMove(target["encore"].value("move", "")));
            }
            if (what == "typechange" && actor >= 0 && Effect(actions[actor].move).rfind("conversion", 0) == 0 && e.contains("args"))
                actions[actor].Set("conv2", ShowdownRules::TypeId(e["args"][0].get<std::string>()));
        } else if (type == "-end") {
            const std::string what = Effect(Text(e, "effect"));
            if (what == "confusion" && !HasTag(e, "silent")) {
                act(side);
                actions[side].Set("conf", "w");
            } else if (what == "substitute" && actor >= 0 && side != actor) {
                actions[actor].Hit("b");
            } else if (what == "futuresight" || what == "doomdesire") {
                futureSight = true;
                actions[other].Set("fshit", 1);
            }
        } else if (type == "-activate") {
            const std::string what = Effect(Text(e, "effect"));
            if (what == "confusion") {
                act(side);
                actions[side].Set("conf", "s");
                actions[side].SetDefault("confhit", 0);
            } else if (what == "attract") {
                act(side);
                actions[side].SetDefault("love", 0);
            } else if (what == "substitute" && actor >= 0 && side != actor && (HasTag(e, "damage") || e.contains("args"))) {
                actions[actor].Hit("k");
            } else if ((what == "endure" || what == "focusband") && actor >= 0) {
                actions[actor].Set("band", 1);
            } else if (what == "magnitude" && e.contains("args")) {
                actions[side].Set("mag", atoi(e["args"][0].get<std::string>().c_str()));
            } else if (what == "spite" && actor >= 0 && e.contains("args")) {
                actions[actor].Set("spite", atoi(e["args"].back().get<std::string>().c_str()) - 2);
            }
        } else if (type == "-singleturn") {
            const std::string what = Effect(Text(e, "move"));
            if (what == "protect" || what == "endure" || what == "detect") actions[side].Set("prot", 1);
        } else if (type == "-fail") {
            const std::string what = Effect(actions[side].move), used = actor >= 0 ? Effect(actions[actor].move) : "";
            if (side != actor && (used == "counter" || used == "mirrorcoat")) actions[actor].Set("fail", 1);
            if (side != actor && used == "present") actions[actor].Set("pres", 1); // (it heals, but the HP are full)
            if (side == actor && (what == "protect" || what == "endure" || what == "detect")) actions[side].Set("prot", 0);
        } else if (type == "-fieldactivate" &&
                   (Effect(Text(e, "condition")) == "payday" || Effect(Text(e, "condition")) == "perishsong")) {
            // the move's own message
        } else if (!Expected(type)) {
            Gap("an event the game has nothing for: " + e.dump());
        }
    }
    std::string text;
    if (first >= 0 || firstSwitch >= 0) text += "O 0 " + std::to_string(firstSwitch >= 0 ? firstSwitch : first) + "\n";
    for (int side = 0; side < 2; side++) {
        Action& a = actions[side];
        if (!a.any) continue;
        for (auto& def : { std::pair<const char*, int>{ "para", 0 }, { "hit", 1 }, { "crit", 0 }, { "eff", 0 }, { "band", 0 } })
            a.SetDefault(def.first, def.second);
        if (Effect(a.move) == "present") a.SetDefault("pres", 0);
        text += "A 0 " + std::to_string(side);
        for (auto& f : a.fields) text += " " + f.first + "=" + f.second;
        if (!a.hits.empty()) text += " hpq=" + a.hits;
        text += " # turn " + std::to_string(Turn()) + " " + (a.move.empty() ? "-" : a.move) + "\n";
    }
    Port_ReplaySteer_Live(text.c_str());
}

// ---- states ----

struct Flag {
    const char* id; // the simulator's volatile
    const char* what;
    int at, bit;    // in the battle state
};
// the conditions the game shows as they come and go (pret/pokecrystal's SubStatus1-5 at 0xD-0x11)
const Flag kFlags[] = {
    { "confusion", "confusion", 0xF, 0x80 },     { "substitute", "a Substitute", 0x10, 0x10 },
    { "leechseed", "Leech Seed", 0x10, 0x80 },   { "focusenergy", "Focus Energy", 0x10, 0x04 },
    { "mist", "Mist", 0x10, 0x02 },              { "foresight", "Foresight", 0xD, 0x08 },
    { "curse", "a curse", 0xD, 0x02 },           { "nightmare", "a nightmare", 0xD, 0x01 },
    { "perishsong", "Perish Song", 0xD, 0x10 },  { "attract", "love", 0xD, 0x80 },
    { "encore", "Encore", 0x11, 0x10 },          { "mustrecharge", "having to recharge", 0x10, 0x20 },
};
// conditions without a sign of their own on the screen: taken over
const Flag kHiddenFlags[] = {
    { "destinybond", "Destiny Bond", 0x11, 0x40 },
    { "rage", "Rage", 0x10, 0x40 },
};
const char* const kStages[7] = { "atk", "def", "spe", "spa", "spd", "accuracy", "evasion" }; // 0x1E-0x24

std::string StatusOf(const uint8_t* row, const uint8_t* state) {
    const int status = row[0x24];
    if (U16(row, 0x26) == 0) return "fnt";
    if (status & 7) return "slp";
    if (status & 0x08) return state != nullptr && (state[0x11] & 1) ? "tox" : "psn";
    if (status & 0x10) return "brn";
    if (status & 0x20) return "frz";
    if (status & 0x40) return "par";
    return "";
}

int Weather(const json& state) {
    const json& weather = state["field"]["weather"];
    const std::string id = weather.is_object() ? weather.value("id", "") : "";
    return ShowdownPlayer::WeatherId(id);
}

int Number(const json& object, const char* key, int none) {
    auto it = object.find(key);
    return it != object.end() && it->is_number() ? it->get<int>() : none;
}

// Walks every value both sides have. compare: notes differences (shown: what the player can see) into differs;
// otherwise the game takes the simulator's.
class Sync {
  public:
    // over: the battle has ended, only who is left with how much HP still counts
    Sync(const json& state, bool write, bool over = false) : mState(state), mWrite(write), mOver(over) {}
    std::vector<std::string> shown, hidden;
    bool unlocked = false; // a side is no longer locked into its move

    void Run() {
        for (int side = 0; side < 2; side++) Side(side);
        if (mOver) return;
        uint8_t* battle = Battle();
        const int weather = Weather(mState);
        Value(battle[0x9C4], weather, "the weather", true);
        if (weather != 0) Value(battle[0x9C5], Number(mState["field"]["weather"], "duration", battle[0x9C5]), "the weather's turns", false);
    }

  private:
    const json& mState;
    const bool mWrite, mOver;

    void Differ(const std::string& what, const std::string& game, const std::string& api, bool isShown) {
        (isShown ? shown : hidden).push_back(what + ": game " + game + ", Showdown " + api);
    }
    template <class T> void Value(T& game, int api, const std::string& what, bool isShown) {
        if ((int)game == api) return;
        Differ(what, std::to_string((int)game), std::to_string(api), isShown);
        if (mWrite) game = (T)api;
    }
    void Value16(uint8_t* p, int at, int api, const std::string& what, bool isShown) {
        uint16_t v = U16(p, at);
        Value(v, api, what, isShown);
        if (mWrite) Put(p, at, v);
    }
    void Bit(uint8_t& game, int bit, bool api, const std::string& what, bool isShown = true) {
        if (((game & bit) != 0) == api) return;
        Differ(what, api ? "no" : "yes", api ? "yes" : "no", isShown);
        if (mWrite) game = (uint8_t)(api ? game | bit : game & ~bit);
    }

    void Side(int side) {
        const json& data = mState["sides"][side];
        uint8_t* team = sBattleTeams[side];
        const json& active = data["active"][0];
        const int activeRow = active.is_number() ? s.rows[side][active.get<int>()] : team[10];
        if (activeRow != team[10]) {
            Differ(std::string(kPlayer[side]) + "'s active Pokemon", std::to_string(team[10]), std::to_string(activeRow), true);
            if (mWrite) {
                team[10] = (uint8_t)activeRow;
                sBattleActivePartyMons[side] = RowOf(side, activeRow);
            }
        }
        for (const json& mon : data["pokemon"]) Mon(side, mon, activeRow);
        if (mOver) return;
        // (Gen 1's screens and mist go with the Pokémon, Gen 7's Mist is on the side)
        json conditions = data["sideConditions"];
        if (active.is_number() && !sRules.native) conditions.update(data["pokemon"][active.get<int>()]["volatiles"]);
        const std::string who = kPlayer[side];
        Bit(team[0xB], 0x01, conditions.contains("spikes"), who + "'s side has Spikes");
        static const struct {
            const char* id;
            int bit, counter;
        } kScreens[] = { { "safeguard", 0x04, 0xC }, { "lightscreen", 0x08, 0xD }, { "reflect", 0x10, 0xE } };
        for (auto& screen : kScreens) {
            const bool up = conditions.contains(screen.id);
            Bit(team[0xB], screen.bit, up, who + "'s side has " + screen.id);
            if (up) Value(team[screen.counter], Number(conditions[screen.id], "duration", team[screen.counter]), who + "'s " + screen.id + " turns", false);
        }
    }

    void Mon(int side, const json& mon, int activeRow) {
        const int row = s.rows[side][mon["index"].get<int>()];
        uint8_t* data = RowOf(side, row);
        uint8_t* state = row == activeRow ? sBattleActiveMons[side] : nullptr;
        const std::string who = std::string(kPlayer[side]) + "'s " + mon.value("name", "");

        const bool native = sRules.native; // (the events of other rules do not tell stats and PP: taken over)
        Value16(data, 0x28, mon["maxhp"].get<int>(), who + "'s maximum HP", true);
        if (!mon.value("transformed", false)) {
            static const char* const kStats[5] = { "atk", "def", "spe", "spa", "spd" };
            for (int k = 0; k < 5; k++)
                Value16(data, 0x2A + k * 2, mon["stats"][kStats[k]].get<int>(), who + "'s " + kStats[k] + " stat", native);
        }
        const std::string game = StatusOf(data, state);
        std::string api = mon.value("status", "");
        if (api == "tox" && state == nullptr) api = "psn"; // (since Gen 3 it stays a bad poison there; the game keeps that for the active one only)
        if (mon["hp"] == 0) api = "fnt"; // (U-turn: the simulator asks for the next Pokémon before it says so)
        Value16(data, 0x26, mon["hp"].get<int>(), who + "'s HP", true);
        if (game != api) Differ(who + "'s status", game.empty() ? "none" : game, api.empty() ? "none" : api, true);
        if (api == "fnt" || mOver) return; // the game leaves everything else of a fainted Pokémon as it was
        if (mWrite) WriteStatus(mon, data, state, api);
        else if (api == "slp" && game == "slp" && (data[0x24] & 7) != Number(mon["statusState"], "time", data[0x24] & 7))
            Differ(who + "'s turns of sleep", std::to_string(data[0x24] & 7), std::to_string(Number(mon["statusState"], "time", 0)), false);
        if (const std::string item = mon.value("item", ""); item != sRules.ItemName(data[1])) {
            Differ(who + "'s item", sRules.ItemName(data[1]).empty() ? "none" : sRules.ItemName(data[1]), item.empty() ? "none" : item, true);
            if (mWrite) data[1] = (uint8_t)sRules.FindItem(item);
        }
        Moves(mon, data, state, who);
        if (state != nullptr) Active(side, mon, state, who);
    }

    void WriteStatus(const json& mon, uint8_t* data, uint8_t* state, const std::string& api) {
        const int time = api == "slp" ? std::clamp(Number(mon["statusState"], "time", 1), 1, 7) : 0;
        data[0x24] = (uint8_t)(api == "slp" ? time : api == "psn" || api == "tox" ? 8 : api == "brn" ? 0x10 : api == "frz" ? 0x20 : api == "par" ? 0x40 : 0);
        if (state == nullptr) return;
        state[0x11] = (uint8_t)(api == "tox" ? state[0x11] | 1 : state[0x11] & ~1);
        const json& volatiles = mon["volatiles"];
        if (volatiles.contains("residualdmg")) state[0x14] = (uint8_t)Number(volatiles["residualdmg"], "counter", state[0x14]);
    }

    // PP: the events of other rules do not tell them, they are just taken over
    void Pp(uint8_t& game, int left, const std::string& what) {
        if (sRules.native) Value(game, left | (game & 0xC0), what, true);
        else if (mWrite) game = (uint8_t)(std::min(left, 0x3F) | (game & 0xC0)); // (64 with PP Ups since Gen 3)
    }

    void Moves(const json& mon, uint8_t* data, uint8_t* state, const std::string& who) {
        int slot = 0;
        for (const json& move : mon["moves"]) {
            if (slot >= 4) break;
            const int m = slot++;
            const int left = move["pp"].get<int>();
            const std::string what = who + "'s PP of " + move.value("move", "");
            const bool copied = move.value("virtual", false); // by Mimic or Transform: only the battle state has it
            if (copied) {
                if (state == nullptr) continue;
                Value(state[5 + m], sRules.FindMove(move.value("id", "")), who + "'s move " + std::to_string(m + 1), sRules.native);
                Pp(state[9 + m], left, what);
                continue;
            }
            Pp(data[0x18 + m], left, what);
            if (state != nullptr) {
                if (mWrite) state[5 + m] = data[2 + m];
                Pp(state[9 + m], left, what + " (battle)");
            }
        }
    }

    // The game frees a wrapped Pokémon when the other one faints; the simulator does at the next end of turn
    bool Trapped(const json& volatiles) const {
        if (!volatiles.contains("partiallytrapped")) return false;
        const json& source = volatiles["partiallytrapped"]["source"];
        if (!source.is_object()) return true;
        const json& side = mState["sides"][SideOf(source)];
        const int index = source["index"].get<int>();
        return side["active"][0] == index && side["pokemon"][index]["hp"].get<int>() > 0;
    }

    void Active(int side, const json& mon, uint8_t* state, const std::string& who) {
        json volatiles = mon["volatiles"];
        if (mState["sides"][side]["sideConditions"].contains("mist")) volatiles["mist"] = json::object();
        for (int k = 0; k < 7; k++)
            Value(state[0x1E + k], 7 + mon["boosts"][kStages[k]].get<int>(), who + "'s " + kStages[k] + " stage", true);
        const int type1 = ShowdownRules::TypeId(mon["types"][0].get<std::string>());
        const int type2 = ShowdownRules::TypeId(mon["types"][mon["types"].size() > 1].get<std::string>()); // (Forest's Curse adds a third)
        if (type1 >= 0) Value(state[1], type1, who + "'s first type", true);
        if (type2 >= 0) Value(state[2], type2, who + "'s second type", true);
        // (a form that only battles have keeps the number of the Pokémon that changed)
        if (const int species = sRules.FindSpecies(mon.value("species", "")); species != 0) Value(state[0], species, who + "'s species", true);
        // A rampage that a faint interrupts: the game confuses its user at once, the simulator at the end of the turn
        const bool rampageEnds = volatiles.contains("lockedmove") && !volatiles.contains("confusion") &&
                                 Number(volatiles["lockedmove"], "duration", 0) == 1 && (state[0xF] & 0x82) == 0x80;
        // A charged move that a faint kept from coming: the game keeps the charge for the next turn, the simulator does
        // not. (Up in the air or underground the Pokémon would have to come back: a gap.)
        if ((state[0xF] & 0x10) && !volatiles.contains("twoturnmove")) {
            if (state[0xF] & 0x60) shown.push_back(who + " is out of reach: game yes, Showdown no");
            else hidden.push_back(who + " has a move charged: game yes, Showdown no");
            if (mWrite) state[0xF] &= ~0x70;
            unlocked = true;
        }
        for (const Flag& f : kFlags)
            if (!(rampageEnds && f.bit == 0x80 && f.at == 0xF)) Bit(state[f.at], f.bit, volatiles.contains(f.id), who + " has " + f.what);
        for (const Flag& f : kHiddenFlags) Bit(state[f.at], f.bit, volatiles.contains(f.id), who + " has " + f.what, false);
        // (the game has Lock-On on the target and Mean Look on the user, the simulator the other way round)
        if (sRules.native) Bit(sBattleActiveMons[1 - side][0x11], 0x80, volatiles.contains("trapped"), who + " has no way to escape", false);
        Bit(sBattleActiveMons[1 - side][0x11], 0x20, volatiles.contains("lockon"), who + " has taken aim", false);
        // (under other rules the request says who may switch: AskPhases)
        const bool trapped = sRules.native && Trapped(volatiles), disabled = volatiles.contains("disable");
        if (trapped != (state[0x1B] > 0)) Differ(who + " is wrapped", trapped ? "no" : "yes", trapped ? "yes" : "no", true);
        if (disabled != ((state[0x15] & 0xF) > 0)) Differ(who + " has a disabled move", disabled ? "no" : "yes", disabled ? "yes" : "no", true);
        // counters the player cannot see
        auto count = [&](const char* id, const char* key, int at, const char* what) {
            if (volatiles.contains(id)) Value(state[at], Number(volatiles[id], key, state[at]), who + "'s " + what, false);
        };
        count("confusion", "time", 0x13, "turns of confusion");
        count("encore", "duration", 0x16, "turns of Encore");
        count("perishsong", "duration", 0x17, "Perish count");
        if (trapped) count("partiallytrapped", "duration", 0x1B, "turns wrapped");
        if (volatiles.contains("lockedmove") && (state[0xF] & 2)) count("lockedmove", "duration", 0x12, "rampage turns");
        if (volatiles.contains("substitute"))
            Value16(state, 0x46, Number(volatiles["substitute"], "hp", U16(state, 0x46)), who + "'s Substitute HP", false);
        if (!mWrite) return;
        if (!sRules.native) { // the stats the COM reckons with, their stages and status in them
            static const char* const kStats[5] = { "atk", "def", "spe", "spa", "spd" };
            for (int k = 0; k < 5; k++) Put(state, 0x32 + k * 2, (uint16_t)mon["stats"][kStats[k]].get<int>());
            BattleStats_RecalculateAllModified(state, sBattleActivePartyMons[side][0x24]);
        }
        if (trapped) { // (a resumed battle has no move there yet)
            const json& wrap = volatiles["partiallytrapped"];
            const int move = sRules.FindMove(wrap.value("sourceEffect", ""));
            if (move != 0) state[0x1C] = (uint8_t)move;
        } else {
            state[0x1B] = 0;
        }
        if (volatiles.contains("encore")) {
            const int move = sRules.FindMove(volatiles["encore"].value("move", ""));
            if (move != 0) state[0x27] = (uint8_t)move;
        }
        if (!disabled) {
            state[0x15] = state[0x25] = 0;
        } else if ((state[0x15] & 0xF) == 0) {
            const int move = sRules.FindMove(volatiles["disable"].value("move", ""));
            for (int m = 0; m < 4; m++)
                if (state[5 + m] == move) state[0x15] = (uint8_t)((m + 1) << 4 | std::clamp(Number(volatiles["disable"], "duration", 1), 1, 15));
            state[0x25] = (uint8_t)move;
        }
        if (disabled) state[0x15] = (uint8_t)((state[0x15] & 0xF0) | 8); // it ends when the simulator says so
    }
};

bool WriteState(const json& state) {
    Sync write(state, true);
    write.Run();
    for (int side = 0; side < 2; side++) BattleHud_InitSideDisplayState((uint8_t)side, sBattleActivePartyMons[side]);
    return write.unlocked;
}

// The game starts a resumed battle with fresh battle states and takes from the simulator what Sync covers. Not covered:
// moves that take several turns, Future Sight, Transform and the Substitute's doll. In those turns the record stays at
// the last turn without them.
bool Resumable() {
    for (const json& side : s.log["endState"]["sides"]) {
        for (const json& slot : side.value("slotConditions", json::array()))
            if (!slot.empty()) return false;
        const json& active = side["pokemon"][side["active"][0].get<int>()];
        if (active.value("transformed", false)) return false;
        for (const char* id : { "lockedmove", "twoturnmove", "rollout", "bide", "mustrecharge", "substitute", "dynamax" })
            if (active["volatiles"].contains(id)) return false;
    }
    return true;
}

const json& RequestOf(int side) {
    static const json none;
    const json& requests = s.log["requests"];
    return requests.is_object() && requests.contains(kSide[side]) ? requests[kSide[side]] : none;
}

// A bit for each move that the side's Pokémon may not use now
int BarredMoves(int side) {
    const json& request = RequestOf(side);
    if (!request.is_object() || !request.contains("active")) return 0;
    const json& active = request["active"][0];
    const json& moves = active["moves"];
    const bool maxed = active.contains("maxMoves") && active["maxMoves"].is_object() && !active.value("canDynamax", false);
    if (moves.size() == 1) return 0; // (locked into it, or Struggle: CommandOf)
    const json& foe = s.log["endState"]["sides"][1 - side];
    const bool imprisoned = !maxed && foe["pokemon"][foe["active"][0].get<int>()]["volatiles"].contains("imprison");
    const uint8_t* own = sBattleActiveMons[side] + 5;
    const uint8_t* theirs = sBattleActiveMons[1 - side] + 5;
    int barred = 0;
    for (int m = 0; m < 4 && own[m] != 0; m++) {
        if (m < (int)moves.size() && (maxed ? active["maxMoves"]["maxMoves"][m] : moves[m]).value("disabled", false)) barred |= 1 << m;
        if (imprisoned && std::find(theirs, theirs + 4, own[m]) != theirs + 4) barred |= 1 << m;
    }
    return barred;
}

// Only a disabled move has PP left: the simulator has the Pokémon Struggle (or go on with Bide), but the game's COM would
// look for a move forever. So the game sees no PP until the commands are in and played.
// Under other rules Taunt, a Choice item and much else forbid single moves. The simulator's request names them, but for
// what Imprison does; those have no PP either, and the screen says that they are disabled (Port_ShowdownBattle_MoveBarred)
void HideDisabledPp() {
    for (int side = 0; side < 2; side++) {
        s.struggles[side].row = nullptr;
        s.struggles[side].barred = sRules.native ? 0 : BarredMoves(side);
        uint8_t* state = sBattleActiveMons[side];
        uint8_t* pp = state + 9;
        bool usable = false;
        for (int m = 0; m < 4; m++) usable |= (pp[m] & 0x3F) != 0 && state[5 + m] != state[0x25] && !(s.struggles[side].barred >> m & 1);
        if (usable && s.struggles[side].barred == 0) continue;
        s.struggles[side].row = sBattleActivePartyMons[side];
        memcpy(s.struggles[side].pp, pp, 4);
        for (int m = 0; m < 4; m++)
            if (!usable || (s.struggles[side].barred >> m & 1)) pp[m] &= 0xC0;
    }
}

void ShowDisabledPp() {
    for (int side = 0; side < 2; side++)
        if (s.struggles[side].row != nullptr && s.struggles[side].row == sBattleActivePartyMons[side])
            memcpy(sBattleActiveMons[side] + 9, s.struggles[side].pp, 4);
    s.struggles = {};
}

std::string Join(const std::vector<std::string>& parts) {
    std::string out;
    for (const auto& p : parts) out += (out.empty() ? "" : "; ") + p;
    return out;
}

void Compare(const char* when, bool over = false) {
    Sync compare(s.log["endState"], false, over);
    char unplayed[256];
    compare.Run();
    if (!compare.hidden.empty()) {
        s.notes += (int)compare.hidden.size();
        WriteNote("taken over, step " + std::to_string(Step()) + " turn " + std::to_string(Turn()) + ": " + Join(compare.hidden));
    }
    if (sRules.native && Port_ReplaySteer_Unplayed(unplayed, sizeof unplayed) > 0) compare.shown.push_back(std::string("never played: ") + unplayed);
    if (!compare.shown.empty()) Gap(std::string(when) + ": " + Join(compare.shown));
}

json StandIns(const std::map<int, std::string>& numbers) {
    json out = json::object();
    for (auto& entry : numbers) out[std::to_string(entry.first)] = entry.second;
    return out;
}

// ---- commands ----

// The Mega Evolution, Z-Move and so on that goes with the move: the player's choice in the menu, or the COM's here
std::string Gimmick(int side, int pick) {
    const uint8_t* team = sBattleTeams[side];
    if (team[0x49A] != 0 || EnvOn("PORT_SHOWDOWN_AUTO")) {
        const uint8_t move = sBattleActiveMons[side][5 + pick];
        int left = 0;
        for (int i = 0; i < team[8]; i++) left += U16(RowOf(side, i), 0x26) > 0;
        ShowdownGimmicks::ComDecides(side, pick, Port_ShowdownBattle_MoveData(SHOWDOWN_MOVE_POWER, move, Move_GetPower(move)) > 0, left == 1,
                                     (unsigned)(Turn() * 7 + side * 3 + U16(sBattleActivePartyMons[side], 0x26)));
    }
    return ShowdownGimmicks::Command(side, pick);
}

// The command the simulator takes for what the side picked; empty: it does not ask this side
std::string CommandOf(int side) {
    const json& request = RequestOf(side);
    const uint8_t* team = sBattleTeams[side];
    const int pick = team[0];
    if (!request.is_object() || request.value("wait", false)) return "";
    if (pick >= 4 && pick < 0x10) {
        const auto& rows = s.rows[side];
        const size_t index = std::find(rows.begin(), rows.end(), pick - 4) - rows.begin();
        int at = 0;
        for (const json& mon : request["side"]["pokemon"]) {
            at++;
            if (index < rows.size() && mon.value("teamIndex", -1) == (int)index)
                return "switch " + std::to_string(at);
        }
        Gap(std::string(kPlayer[side]) + " switches to party row " + std::to_string(pick - 4) + ", which Showdown does not list");
        return "default";
    }
    if (request.contains("forceSwitch")) {
        Gap(std::string("Showdown asks ") + kPlayer[side] + " for a replacement, the game does not");
        return "default";
    }
    const json& moves = request["active"][0]["moves"];
    if (moves.size() == 1) return "move 1"; // locked into a move, or only Struggle is left
    if (pick >= 4) { // the game has it locked
        Gap(std::string("the game has ") + kPlayer[side] + " locked into its move, Showdown lets it choose");
        return "default";
    }
    if ((sBattleActiveMons[side][9 + pick] & 0x3F) == 0 && !(sBattleActiveMons[side][0x11] & 0x10)) {
        Gap(std::string(kPlayer[side]) + "'s move is out of PP in the game, not in Showdown");
        return "default";
    }
    const uint8_t* state = sBattleActiveMons[side];
    // (under Encore the game plays the move it was used on, whichever is picked: BattleMove_ResolveSelectedMoves)
    const std::string id = sRules.MoveId(state[0x11] & 0x10 ? state[0x27] : state[5 + pick]);
    int at = 0;
    for (const json& move : moves) {
        at++;
        // ("hiddenpower" is "hiddenpowerice70" there)
        if (move.value("id", "") == id || (id == "hiddenpower" && move.value("id", "").rfind(id, 0) == 0))
            return "move " + std::to_string(at) + Gimmick(side, pick);
    }
    Gap(std::string(kPlayer[side]) + " picks " + id + ", which Showdown does not offer");
    return "default";
}

bool NextLog() {
    std::string error;
    for (int tries = 0; tries < 4; tries++) {
        bool refused = false;
        if (s.sim.ReadLog(s.log, refused, error)) return true;
        if (!refused) break;
        Gap("Showdown refuses a command the game allows: " + error);
        for (int side = 0; side < 2; side++) Send(std::string(">") + kSide[side] + " default"); // (continuing)
    }
    s.gaps++;
    WriteNote("GAP step " + std::to_string(Step()) + " turn " + std::to_string(Turn()) + ": " + error);
    Crash(error, s.suspend.is_object() && s.suspend.contains("sent"));
}

// Plays the commands sent before again. The simulator answers each pair with a Log; the last one is the state now.
void Replay(const std::vector<std::string>& lines, int step) {
    for (const auto& line : lines) Send(line);
    do {
        NextLog();
    } while (Step() < step);
}

} // namespace

extern "C" {

int Port_ShowdownBattle_Enabled(void) {
#ifdef __ANDROID__
    return 0; // (no Node there)
#else
    static const bool env = EnvOn("PORT_SHOWDOWN_BATTLES");
    return env != sToggled;
#endif
}

void Port_ShowdownBattle_Toggle(void) {
    sToggled = !sToggled;
}

int Port_ShowdownBattle_Active(void) {
    return s.active;
}

int Port_ShowdownBattle_Decides(void) {
    return s.active || (!sHeld.rulesFile.empty() && !sHeld.shared) ||
           (Port_BattleDebug_Active() && !Port_MoveDebug_Active() && (Port_ShowdownBattle_Enabled() || sResume.is_object()));
}

void Port_ShowdownBattle_SetSetup(const ShowdownBattleSetup* setup) {
    s.setup = *setup;
}

int Port_ShowdownBattle_HasSuspended(void) {
    std::error_code error;
    return fs::exists(Folder() / "suspend.json", error) && ShowdownCup::Suspended().empty();
}

int Port_ShowdownBattle_Resume(ShowdownBattleSetup* setup, unsigned char* block, int size) {
    std::ifstream in(Folder() / "suspend.json", std::ios::binary);
    json record = json::parse(in, nullptr, false);
    try {
        if (!record.is_object() || record.at("version").get<int>() != 1 || record.contains("cup") != !sHeld.rulesFile.empty()) return 0;
        const json& from = record.at("setup");
        const std::string hex = record.at("block").get<std::string>();
        if ((int)hex.size() != size * 2) return 0;
        *setup = ShowdownBattleSetup{ from.at("code"), from.at("gym"), from.at("row"), from.at("extra"), from.at("round2"), from.at("stage") };
        for (int i = 0; i < size; i++) block[i] = (unsigned char)strtoul(hex.substr(i * 2, 2).c_str(), nullptr, 16);
        record.at("sent").get<std::vector<std::string>>();
        record.at("step").get<int>();
    } catch (const json::exception&) {
        return 0;
    }
    sResume = record;
    return 1;
}

void Port_ShowdownBattle_LoadRows(void) {
    ShowdownGimmicks::Reset();
    s.sim.Stop();
    s.active = false;
    Port_ReplaySteer_Live(nullptr);
    if ((Port_BattleDebug_Active() || !sHeld.rulesFile.empty()) && !Port_MoveDebug_Active() && EnvOn("PORT_SHOWDOWN_AUTO")) {
        memcpy(sBattleTeams[0] + 0x49A, sBattleTeams[1] + 0x49A, 0x40); // the COM's level and profile
    }
    if (sHeld.shared && (Battle()[0x9C2] == 2 || !StandInPlays())) { // the game's own: no number is borrowed in it
        sAside = std::move(sRules);
        sSetAside = true;
        sRules = {};
        Mods::Unbind();
        return;
    }
    const bool cup = !sHeld.rulesFile.empty();
    if ((!Port_BattleDebug_Active() && !cup) || Port_MoveDebug_Active() || Battle()[0x9C2] == 2 ||
        (!Port_ShowdownBattle_Enabled() && !cup && !sResume.is_object())) {
        sResume = json();
        return;
    }
    // (a new session, but for the battle that was set)
    s.settledOnce = s.over = s.leadsRead = false;
    s.abilities = s.teraTypes = {};
    s.sent.clear();
    s.log = json();
    s.residual.clear();
    s.suspend = json();
    s.gaps = s.notes = 0;
    s.struggles = {};
    ShowdownGimmicks::Reset();
    s.resuming = sResume.is_object();
    s.shown = std::ofstream(Folder() / "shown.log", std::ios::binary | std::ios::trunc);
    const char* rulesFile = getenv("PORT_SHOWDOWN_RULES");
    const char* teams = getenv("PORT_SHOWDOWN_TEAMS");
    std::string scriptRules;
    if (const char* script = getenv("PORT_SHOWDOWN_SCRIPT"); !cup && !s.resuming && script != nullptr && *script) {
        LoadScript(script);
        scriptRules = sScript.at("rules");
        rulesFile = scriptRules.c_str();
        teams = script;
    }
    s.rulesFile = cup ? sHeld.rulesFile : s.resuming ? sResume.value("rules", "") : rulesFile != nullptr ? rulesFile : "";
    if (!cup) {
        sRules = {};
        if (std::string problem; !s.rulesFile.empty() && !ShowdownRules::Load(s.rulesFile, sRules, problem)) Crash(problem, false);
        Mods::Apply(sRules);
    }
    if (const char* fuzz = getenv("PORT_SHOWDOWN_FUZZ"); !cup && fuzz != nullptr && *fuzz && !s.resuming) {
        Fuzz((uint32_t)strtoul(fuzz, nullptr, 0));
    }
    if (!s.resuming) {
        for (int side = 0; side < 2 && !cup; side++) {
            for (int i = 0; i < 12; i++) {
                const uint8_t* row = RowOf(side, i);
                if (row[0] < 252) sRules.speciesUsed[row[0]] = true;
                for (int m = 0; m < 4; m++)
                    if (row[2 + m] < 252) sRules.movesUsed[row[2 + m]] = true;
            }
        }
        if (!cup && teams != nullptr && *teams) LoadTeams(teams);
        if (sScript.is_object()) sBattleTeams[0][10] = sBattleTeams[1][10] = 0; // (it sends the first ones out)
        for (int side = 0; side < 2; side++)
            for (int i = 0; i < sBattleTeams[side][8]; i++)
                if (sRules.SpeciesId(RowOf(side, i)[0]).empty()) // the rental Missingno. (enhancements/gags.h)
                    Crash("the simulator does not have " + std::string(Pokemon_GetSpeciesName(RowOf(side, i)[0])), false);
        if (sHeld.shared) RenumberMoves();
        if (!sRules.native) ApplyRules();
    }
    if (s.resuming) {
        const json standIns = sResume.value("standIns", json::object());
        const json species = standIns.value("species", json::object()), moves = standIns.value("moves", json::object()), items = standIns.value("items", json::object());
        for (auto& entry : items.items()) sRules.itemStandIns[atoi(entry.key().c_str())] = entry.value();
        for (auto& entry : species.items()) sRules.StandInSpecies(atoi(entry.key().c_str()), entry.value());
        for (auto& entry : moves.items()) sRules.StandInMove(atoi(entry.key().c_str()), entry.value(), entry.value());
    }
    NameAgain();
    s.startBlock = s.resuming ? sResume["block"].get<std::string>() : Hex(Battle(), 2 * kTeamBytes);
    std::string error;
    if (!s.sim.Start(error)) Crash(error, false);
    s.active = true;
    Port_Rules_KeepOwn(1); // (a battle with a mod's rental: the player's battle rules held until here)
    if (!s.resuming) return;
    TeamOf(0); // the rows and names, as when the battle began
    TeamOf(1);
    Replay(sResume["sent"].get<std::vector<std::string>>(), sResume["step"].get<int>());
    WriteNote("---- resumed at turn " + std::to_string(sResume["turn"].get<int>()));
    sResume = json();
    // the rows the battle state is made from; the rest follows in the first Settle
    const json& state = s.log["endState"];
    for (int side = 0; side < 2; side++) {
        uint8_t* team = sBattleTeams[side];
        team[10] = (uint8_t)s.rows[side][state["sides"][side]["active"][0].get<int>()];
        sBattleActivePartyMons[side] = RowOf(side, team[10]);
        for (const json& mon : state["sides"][side]["pokemon"]) {
            uint8_t* row = RowOf(side, s.rows[side][mon["index"].get<int>()]);
            Put(row, 0x26, (uint16_t)mon["hp"].get<int>());
            if (!sRules.native) Put(row, 0x28, (uint16_t)mon["maxhp"].get<int>()); // (as those rules reckon it)
        }
    }
}

void Port_ShowdownBattle_Start(unsigned seed) {
    if (!s.active || s.resuming) return;
    char numbers[64];
    const char* chosen = getenv("PORT_SHOWDOWN_SEED");
    snprintf(numbers, sizeof numbers, "%u,%u,%u,%u", seed & 0xFFFF, seed >> 16, (seed * 2654435761u) >> 16, seed % 65521u);
    const std::string start = json{ { "formatid", sRules.format }, { "seed", chosen != nullptr && *chosen ? chosen : numbers } }.dump();
    WriteNote("---- a new battle: " + start);
    const json teams[2] = { TeamOf(0), TeamOf(1) };
    if (sScript.is_object()) {
        for (const json& line : sScript["start"]) Send(line);
    } else {
        Send(">start " + start);
    }
    for (int side = 0; side < 2 && !sScript.is_object(); side++) {
        Send(std::string(">player ") + kSide[side] + " " + json{ { "name", kPlayer[side] }, { "team", teams[side] } }.dump(-1, ' ', false, json::error_handler_t::replace));
    }
    if (sRules.native) return;
    // the stats those rules give, before the Pokémon are seen
    NextLog();
    s.leadsRead = true;
    for (int side = 0; side < 2; side++) {
        for (const json& mon : s.log["endState"]["sides"][side]["pokemon"]) {
            static const char* const kStats[5] = { "atk", "def", "spe", "spa", "spd" };
            uint8_t* row = RowOf(side, s.rows[side][mon["index"].get<int>()]);
            Put(row, 0x26, (uint16_t)mon["maxhp"].get<int>());
            Put(row, 0x28, (uint16_t)mon["maxhp"].get<int>());
            for (int k = 0; k < 5; k++) Put(row, 0x2A + k * 2, (uint16_t)mon["stats"][kStats[k]].get<int>());
        }
        BattleHud_InitSideDisplayState((uint8_t)side, sBattleActivePartyMons[side]);
        for (const json& mon : s.log["endState"]["sides"][side]["pokemon"])
            if (mon["index"] == 0) ShowdownPlayer::SetTypes(side, mon["types"].get<std::vector<std::string>>());
    }
    BattleCom_InitAllTrackedMemory(); // what the COM believes of the other side, made from the stats before
}

int Port_ShowdownBattle_Settle(void) {
    if (!s.active) return 0;
    if (!s.settledOnce && !s.resuming) {
        if (!s.leadsRead) NextLog(); // the leads
        const json& request = RequestOf(0);
        if (!request.is_object() || !request["side"]["pokemon"][0].contains("teamIndex")) {
            Crash("the simulator is too old: update pokemon-showdown-stateful and build it again (node build)", false);
        }
    }
    ShowDisabledPp();
    if (!s.resuming) Compare("after the step");
    if (s.resuming) { // the moves used last, for Mirror Move, Spite and the like
        for (const json& e : s.log["events"]) {
            if (Text(e, "type") == "switch") sBattleActiveMons[SideOf(e["pokemon"])][0x26] = 0;
            if (Text(e, "type") != "move") continue;
            uint8_t* state = sBattleActiveMons[SideOf(e["pokemon"])];
            state[0x26] = state[0x27] = (uint8_t)sRules.FindMove(Text(e, "move"));
        }
    }
    s.settledOnce = true;
    s.resuming = false;
    const int unlocked = WriteState(s.log["endState"]);
    Port_ReplaySteer_Live(nullptr);
    if (Text(s.log, "requestState").empty()) {
        Gap("the battle is over in Showdown, the game goes on");
        s.active = false;
        return 0;
    }
    HideDisabledPp();
    for (int side = 0; side < 2 && !sRules.native; side++) {
        ShowdownGimmicks::Ask(side, RequestOf(side), [](const std::string& id) {
            const auto move = sRules.calledMoves.find(id);
            return move != sRules.calledMoves.end() ? move->second.name : std::string();
        });
    }
    if (Text(s.log, "requestState") == "move" && !sHeld.shared && Resumable()) { // a turn begins: a battle can be resumed from here
        s.suspend = { { "version", 1 },
                      { "rules", s.rulesFile },
                      { "standIns", { { "species", StandIns(sRules.speciesStandIns) }, { "moves", StandIns(sRules.moveStandIns) },
                                       { "items", StandIns(sRules.itemStandIns) } } },
                      { "setup", { { "code", s.setup.code }, { "gym", s.setup.gym }, { "row", s.setup.row }, { "extra", s.setup.extra }, { "round2", s.setup.round2 }, { "stage", s.setup.stage } } },
                      { "block", s.startBlock },
                      { "sent", s.sent },
                      { "step", Step() },
                      { "turn", s.log["endState"].value("turn", 0) } };
        if (!sHeld.rulesFile.empty()) s.suspend["cup"] = sHeld.record;
        SaveSuspend();
    }
    return unlocked;
}

void Port_ShowdownBattle_Chosen(void) {
    if (!s.active) return;
    std::array<std::string, 2> commands;
    ShowDisabledPp();
    if (sScript.is_object()) {
        if (sScriptStep >= sScript["steps"].size()) Crash("the script is over, the battle is not", false);
        for (const json& line : sScript["steps"][sScriptStep++]) Send(line);
    }
    for (int side = 0; side < 2 && !sScript.is_object(); side++) commands[side] = CommandOf(side);
    for (int side = 0; side < 2; side++)
        if (!commands[side].empty()) Send(std::string(">") + kSide[side] + " " + commands[side]);
    NextLog();
    if (sRules.native) Steer(); // (else Port_ShowdownBattle_Run plays it)
    if (const char* turn = getenv("PORT_SHOWDOWN_GAP_AT"); turn != nullptr && *turn && Turn() == atoi(turn)) {
        Gap("a gap asked for by PORT_SHOWDOWN_GAP_AT");
    }
}

// What BattleThread_RequestTurnChoices asks a side for: 1 a command, 5 a replacement, 12 nothing (it waits, or its move is set)
static uint8_t AskPhase(int side) {
    const json& request = RequestOf(side);
    if (!request.is_object() || request.value("wait", false)) return 12;
    if (request.contains("forceSwitch")) return request["forceSwitch"][0].get<bool>() ? 5 : 12;
    const json& active = request["active"][0];
    const bool trapped = active.value("trapped", false) || active.value("maybeTrapped", false);
    uint8_t& flags = sBattleActiveMons[1 - side][0x11]; // (the game has it on the other Pokémon)
    flags = (uint8_t)(trapped ? flags | 0x80 : flags & ~0x80);
    return active.value("trapped", false) && active["moves"].size() == 1 && active["moves"][0].value("id", "") != "struggle" ? 12 : 1;
}

int Port_ShowdownBattle_PlaysEvents(void) {
    return s.active && !sRules.native;
}

// Whether the rules' numbers go before the game's: in such a battle, and in a custom cup's menus. Shared rules hold in the
// menus only for what goes by a borrowed number, and on the entry screen only where that is shown
static bool RulesHold() {
    return (s.active || (!sHeld.rulesFile.empty() && !sHeld.shared)) && !sRules.native;
}
static bool RulesHoldForMove(int move) {
    return RulesHold() || (sHeld.shared && !sHidden && sRules.moveStandIns.count(move) != 0);
}
static bool RulesHoldForSpecies(int species) {
    return RulesHold() || (sHeld.shared && !sHidden && sRules.speciesStandIns.count(species) != 0);
}

int Port_ShowdownBattle_MoveType(int move, int own) {
    return RulesHoldForMove(move) && sRules.HasMove(move) ? sRules.moveTypes[move] : own;
}

// The rules' entry for a move while they are fought with, else null
static const ShowdownRules::Move* RuleOf(int move) {
    return RulesHoldForMove(move) && move > 0 && move < 252 ? sRules.moveData[move] : nullptr;
}

int Port_ShowdownBattle_MoveData(int what, int move, int own) {
    const ShowdownRules::Move* rule = RuleOf(move);
    if (rule == nullptr) return own;
    int value = -1;
    switch (what) {
        case SHOWDOWN_MOVE_EFFECT: value = rule->effects.empty() ? -1 : rule->effects[0]; break;
        case SHOWDOWN_MOVE_POWER: value = rule->powerByWeight ? 1 : rule->power; break; // (1: the game's "it depends")
        case SHOWDOWN_MOVE_ACCURACY: value = rule->accuracy; break;
        case SHOWDOWN_MOVE_PP: value = rule->pp; break;
        case SHOWDOWN_MOVE_CHANCE: value = rule->chance; break;
    }
    return value >= 0 ? value : own;
}

int Port_ShowdownBattle_MaxPp(int move, int ppUps, int own) {
    return RuleOf(move) != nullptr ? sRules.MaxPp(move, Move_GetBasePp((uint8_t)move), ppUps) : own;
}

int Port_ShowdownBattle_IsPhysical(int move, int own) {
    const ShowdownRules::Move* rule = RuleOf(move);
    return rule != nullptr && rule->physical >= 0 ? rule->physical : own;
}

int Port_ShowdownBattle_SecondEffect(int move) {
    const ShowdownRules::Move* rule = RuleOf(move);
    return rule != nullptr && rule->effects.size() > 1 ? rule->effects[1] : -1;
}

int Port_ComWeights_NewEffects(int side, int own, int foe, int move) {
    const ShowdownRules::Move* rule = RuleOf(move);
    if (rule == nullptr || rule->weights.empty() || !s.active || !s.log.contains("endState")) return 0;
    const auto place = [&](int of, int row) { return (int)(std::find(s.rows[of].begin(), s.rows[of].end(), row) - s.rows[of].begin()); };
    const int ownPlace = place(side, own), foePlace = place(1 - side, foe);
    if (ownPlace == (int)s.rows[side].size() || foePlace == (int)s.rows[1 - side].size()) return 0;
    const ComWeights::Settings* settings = ModCups::AiOf(side);
    int sum = 0;
    for (const std::string& weight : rule->weights)
        sum += (settings != nullptr ? settings->Weight(weight) : COM_NORMAL_WEIGHT) *
               ComWeights::Use(s.log["endState"], side, ownPlace, foePlace, weight, sRules.MoveId(move)) / 4;
    return sum;
}

void Port_ComWeights_Log(int side, int place, int move, int damage, int effects, int switching, int other, int total, int useless) {
    static const bool on = getenv("PORT_COM_SCORES") != nullptr;
    if (!on) return;
    const char* name = Port_ShowdownBattle_MoveName(move);
    fprintf(stderr, "[com] turn %d %s Pokemon %d %-16s damage %9d effects %9d switch %9d other %9d total %9d%s\n", s.active ? Turn() : 0, kPlayer[side], place + 1,
            name != nullptr ? name : sRules.MoveId(move).c_str(), damage, effects, switching, other, total, useless ? " (does nothing)" : "");
}

int Port_ComWeights_Move(int side, int move) {
    const ComWeights::Settings* settings = ModCups::AiOf(side);
    if (settings == nullptr || move == 0) return COM_NORMAL_WEIGHT;
    const auto found = settings->moves.find(sRules.MoveId(move));
    return found != settings->moves.end() ? found->second : COM_NORMAL_WEIGHT;
}

int Port_ShowdownBattle_FailsOn(int move, int type1, int type2) {
    const ShowdownRules::Move* rule = RuleOf(move);
    return rule != nullptr && std::any_of(rule->failsOn.begin(), rule->failsOn.end(), [&](int type) { return type == type1 || type == type2; });
}

int Port_ShowdownBattle_PowerAgainst(int move, int species, int own) {
    const ShowdownRules::Move* rule = RuleOf(move);
    return rule != nullptr && rule->powerByWeight ? sRules.WeightPower(species) : own;
}

int Port_ShowdownBattle_SelfdestructHalves(void) {
    return !Port_ShowdownBattle_PlaysEvents() || sRules.gen <= 4;
}

int Port_ShowdownBattle_HiddenPowerType(int own) {
    // (TeamOf doubles the DVs to IVs: all even, which is Fighting from Gen 3 on)
    // (a cup's Pokémon have IVs of their own, with the type they have in the game as a rule)
    return (sHeld.rulesFile.empty() || sHeld.shared) && Port_ShowdownBattle_PlaysEvents() && sRules.gen >= 3 ? ShowdownRules::TypeId("Fighting") : own;
}

int Port_ShowdownBattle_SpeciesType(int species, int second, int own) {
    return RulesHoldForSpecies(species) && species < 252 ? sRules.speciesTypes[species][second] : own;
}

const char* Port_ShowdownBattle_SpeciesName(int species) {
    return !sHidden && sRules.speciesStandIns.count(species) ? sRules.species[sRules.SpeciesId(species)].name.c_str() : nullptr;
}

const char* Port_ShowdownBattle_MoveName(int move) {
    return !sHidden && sRules.moveStandIns.count(move) ? sRules.moveData[move]->name.c_str() : nullptr;
}

const char* Port_ShowdownBattle_MoveDescription(int move) {
    static std::string text;
    if (sHidden || sRules.moveStandIns.count(move) == 0) return nullptr;
    text = Port::GameText(sRules.moveData[move]->description);
    return text.c_str();
}

const char* Port_ShowdownBattle_ItemName(int item) {
    if (sHidden) return nullptr;
    const auto standIn = sRules.itemStandIns.find(item);
    return standIn != sRules.itemStandIns.end() ? sRules.gimmickItems[standIn->second].c_str() : nullptr;
}

int Port_ShowdownBattle_MoveBarred(int side, int slot) {
    return s.active && (s.struggles[side & 1].barred >> slot & 1);
}

int Port_ShowdownBattle_ShownPp(int side, int slot, int pp) {
    const auto& held = s.struggles[side & 1];
    return s.active && held.row != nullptr && held.row == sBattleActivePartyMons[side & 1] ? held.pp[slot] : pp;
}

int Port_ShowdownBattle_NoModel(int species) {
    return !sHidden && sRules.speciesStandIns.count(species) != 0 && !Port_ModHasModel(species);
}

// A mod's line, or none, where the game's would name what lent its number or its animation
int Port_ShowdownBattle_SendOutLine(int species) {
    const uint32_t line = Port::AnnouncerSpeciesLine(species);
    return sRules.speciesStandIns.count(species) == 0 || Port_AnnouncerVoice_IsModLine(line) ? line : 0;
}

int Port_ShowdownBattle_MoveLine(int shown) {
    if (!Port_ShowdownBattle_PlaysEvents() || sRules.borrowedAnimation != shown) return Port::AnnouncerMoveLine(shown);
    const uint32_t line = Port::AnnouncerMoveLine(sRules.borrowingMove);
    return Port_AnnouncerVoice_IsModLine(line) ? line : 0;
}

int Port_ShowdownBattle_HasModLine(int shown) {
    return Port_ShowdownBattle_PlaysEvents() && sRules.borrowedAnimation == shown && Port_ShowdownBattle_MoveLine(shown) != 0;
}

int Port_ShowdownBattle_BaseStat(int species, int stat) {
    if (!RulesHoldForSpecies(species)) return -1;
    const auto mon = sRules.species.find(sRules.SpeciesId(species));
    return mon != sRules.species.end() && stat < (int)mon->second.baseStats.size() ? mon->second.baseStats[stat] : -1;
}

const unsigned char* Port_ShowdownBattle_TypeChart(const unsigned char* own) {
    return RulesHold() ? sRules.typeChart.data() : own;
}

void Port_ShowdownBattle_Run(void) {
    const ShowdownPlayer::Battle battle{ &sRules, &s.rows, [](const std::string& what) { Gap(what); },
                                          [](const std::string& text) { s.shown << "turn " << Turn() << ": " << text << "\n" << std::flush; } };
    if (!s.resuming) ShowdownPlayer::Play(battle, s.log, true);
    while (s.active && sBattleThreadStopRequested == 0) {
        const json& state = s.log["endState"];
        if (state.value("ended", false)) {
            const std::string winner = state.value("winner", "");
            Battle_SignalBattleEnd(winner == kPlayer[0] ? 0 : winner == kPlayer[1] ? 1 : 2); // (does not come back)
            return;
        }
        // as BattleThread_MainLoop readies a turn
        const bool turn = Text(s.log, "requestState") == "move";
        for (int side = 0; side < 2; side++) {
            if (turn) sBattleActiveMons[side][0x28] = 0;
            sBattleTeams[side][0x10] = 0;
            if (turn) BattleDialogue_ClearArmedEvents((uint8_t)side);
            Battle_GetTurnChoicePromptMode((uint8_t)side);
        }
        sBattleCurrentDamage = 0;
        const uint8_t phases[2] = { AskPhase(0), AskPhase(1) };
        bool batonPass = false;
        for (int side = 0; side < 2; side++) batonPass |= phases[side] == 5 && U16(sBattleActivePartyMons[side], 0x26) > 0;
        BattleThread_RequestTurnChoices(phases[0], phases[1], batonPass);
        if (turn) {
            BattleSnapshot_BuildCurrentHeader(0, 0x5A);
            BattleSnapshot_AdvanceWriteSlot();
        }
        ShowdownPlayer::Play(battle, s.log, false);
    }
}

int Port_ShowdownBattle_RoundHp(int side, int hp) {
    if (!s.active) return 0;
    const auto& values = s.hpValues[side];
    auto has = [&](int v) { return std::find(values.begin(), values.end(), v) != values.end(); };
    return has(hp) ? 0 : has(hp + 1) ? 1 : has(hp - 1) ? -1 : 0;
}

int Port_ShowdownBattle_ResidualEvents(ShowdownResidual* out, int max) {
    const int count = std::min((int)s.residual.size(), max);
    std::copy_n(s.residual.begin(), count, out);
    s.residual.clear();
    return count;
}

void Port_ShowdownBattle_Won(int winner) {
    if (!s.active || s.over) return;
    s.over = true;
    ShowDisabledPp();
    const json& state = s.log["endState"];
    if (!state.value("ended", false)) {
        Compare("at the end", true);
        Gap("the battle is over in the game, Showdown goes on");
    } else {
        const std::string name = state.value("winner", "");
        const int api = name == kPlayer[0] ? 0 : name == kPlayer[1] ? 1 : 2;
        Compare("at the end", true);
        if (api != winner)
            Gap(std::string("the winner: game ") + (winner < 2 ? kPlayer[winner] : "nobody") + ", Showdown " + (api < 2 ? kPlayer[api] : "nobody"));
    }
    WriteNote("---- the battle ended: " + std::string(winner < 2 ? kPlayer[winner] : "nobody") + " won, " + std::to_string(Step() + 1) +
              " steps, " + std::to_string(s.gaps) + " gaps, " + std::to_string(s.notes) + " hidden counters taken over");
    RemoveSuspend();
    if (sScript.is_object()) {
        s.sim.Stop();
        _Exit(0);
    }
}

void Port_ShowdownBattle_End(void) {
    if (sHeld.shared && !s.active) RestoreHeld();
    if (!s.active) return;
    if (!s.over) { // the player ran
        WriteNote("---- the battle was left");
        RemoveSuspend();
    }
    Port_ReplaySteer_Live(nullptr);
    s.active = false;
    s.sim.Stop();
    if (sHeld.shared) RestoreHeld();
}

void Port_ShowdownBattle_AfterResults(void) {
    RestoreHeld(); // (nothing is held outside a cup)
}

void Port_ShowdownBattle_Gap(const char* what) {
    Gap(what);
}

} // extern "C"

namespace ShowdownCup {

std::string Missing() {
#ifdef __ANDROID__
    return "Custom cups need Pokemon Showdown's simulator, which does not run on Android yet";
#else
    static std::string missing;
    static bool checked = false;
    if (checked && (missing.empty() || SimulatorSetup::Simulator().empty())) return missing; // (or it was downloaded since)
    checked = true;
    missing = [] {
        if (Simulator::FindFolder().empty()) return "Pokemon Showdown's simulator is not there or not built (docs/SHOWDOWN_BATTLES.md)";
        const int version = Simulator::NodeVersion();
        return version == 0 ? "Node could not be started: install Node 22 or newer" : version < 22 ? "Node is too old: install Node 22 or newer" : "";
    }();
    return missing;
#endif
}

ShowdownRules::Rules* Hold(const std::string& rulesFile, std::string& error) {
    Release();
    if (!ShowdownRules::Load(rulesFile, sRules, error)) {
        Release();
        return nullptr;
    }
    Mods::Apply(sRules);
    sHeld.rulesFile = rulesFile;
    return &sRules;
}

std::vector<std::vector<std::string>> Check(const std::string& sets, bool strict) {
    const std::string mods = Mods::SimulatorScript(Utf8(Folder())), check = Utf8(Folder() / "legality.js");
    const std::string node = Simulator::NodeProgram(), script = Utf8(Simulator::FindFolder() / "pokemon-showdown");
    {
        std::ofstream out(fs::u8path(check), std::ios::binary | std::ios::trunc);
        out << "'use strict';\nconst asked = { format: " << json(sRules.format).dump() << ", strict: " << (strict ? "true" : "false") << ", sets: " << sets << " };\n" << kLegalityScript;
        if (!out.flush()) throw std::runtime_error(check + " cannot be written");
    }
    std::vector<const char*> args = { node.c_str() };
    if (!mods.empty()) args.insert(args.end(), { "--require", mods.c_str() });
    args.insert(args.end(), { "--require", check.c_str(), script.c_str(), nullptr });
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args.data());
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_INHERITED);
    SDL_Process* process = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    if (process == nullptr) throw std::runtime_error("Node could not be started to check which Pokémon are legal");
    size_t size = 0;
    char* said = (char*)SDL_ReadProcess(process, &size, nullptr);
    const json answer = said != nullptr ? json::parse(said, said + size, nullptr, false) : json();
    SDL_free(said);
    SDL_DestroyProcess(process);
    if (!answer.is_array()) throw std::runtime_error("the simulator could not check which Pokémon are legal");
    return answer.get<std::vector<std::vector<std::string>>>();
}

void Keep() {
    sHeld.species = sRules.speciesStandIns;
    sHeld.moves = sRules.moveStandIns;
    sHeld.items = sRules.itemStandIns;
    sHeld.speciesUsed = sRules.speciesUsed;
    sHeld.movesUsed = sRules.movesUsed;
}

void Share() {
    sHeld.shared = true;
}

ShowdownRules::Rules* Renumber() {
    Mods::Unbind();
    sRules.DropSpeciesStandIns();
    sRules.DropMoveStandIns();
    sRules.speciesUsed = {};
    sRules.movesUsed = {};
    return &sRules;
}

void Hide(bool hidden) {
    sHidden = hidden;
    Mods::Hide(hidden);
}

bool Hidden() {
    return sHidden;
}

void Release() {
    Hide(false);
    sHeld = {};
    sAside = {};
    sSetAside = false;
    sRules = {};
    Mods::Apply(sRules);
}

void SetRecord(const std::string& text) {
    sHeld.record = json::parse(text, nullptr, false);
}

std::string Suspended() {
    std::ifstream in(Folder() / "suspend.json", std::ios::binary);
    const json record = json::parse(in, nullptr, false);
    return record.is_object() && record.contains("cup") ? record["cup"].dump() : "";
}

} // namespace ShowdownCup
