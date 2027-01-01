#ifndef SHOWDOWN_PLAYER_H
#define SHOWDOWN_PLAYER_H
// Shows a Log of Showdown's simulator from its events alone (docs/SHOWDOWN_BATTLES.md, "Other rules"). The battles with
// Stadium 2's own rules let the game's engine play the turn; here none of the engine's rules run. Each event is written
// into the records the battle screen plays (sBattleSnapshotQueue), with the texts and animations the engine's own functions use,
// and into the engine's state, so that both sides of the comparison that follows were made separately.
#include <array>
#include <functional>
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <vector>

#include "showdown_rules.h"

namespace ShowdownPlayer {

struct Battle {
    ShowdownRules::Rules* rules;
    const std::array<std::vector<int>, 2>* rows; // the simulator's team index -> party row
    std::function<void(const std::string&)> gap; // an event there is nothing for
    std::function<void(const std::string&)> shown; // what each record of the battle screen says
};

// The leads' Log is played after the engine has sent both out: its own send-outs are left out
void Play(const Battle& battle, const nlohmann::json& log, bool leads);

// The types the simulator gives a Pokémon, in the battle state's two bytes
void SetTypes(int side, const std::vector<std::string>& types);

// The game's weather that stands for one of the simulator's: 1 rain, 2 sun, 3 sandstorm, 0 none
int WeatherId(const std::string& id);

} // namespace ShowdownPlayer
#endif
