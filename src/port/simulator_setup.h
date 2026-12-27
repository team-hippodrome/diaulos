#ifndef SIMULATOR_SETUP_H
#define SIMULATOR_SETUP_H
// Downloads and builds Pokémon Showdown's simulator for players who do not have it (docs/SHOWDOWN_BATTLES.md, "Setting it
// up"). Nothing is downloaded before the player says yes, in the panel of simulator_setup_game.c or in the launcher.
#ifdef __cplusplus
extern "C" {
#endif

enum { SIMULATOR_SETUP_IDLE, SIMULATOR_SETUP_RUNNING, SIMULATOR_SETUP_DONE, SIMULATOR_SETUP_FAILED };
enum { SIMULATOR_STEP_NODE, SIMULATOR_STEP_SOURCE, SIMULATOR_STEP_PACKAGES, SIMULATOR_STEP_BUILD, SIMULATOR_STEPS };

typedef struct SimulatorSetupStatus {
    int state;
    int step;         // while it runs
    int megabytes;    // of the step's download so far
    char error[160];  // when it failed: what went wrong, in English
} SimulatorSetupStatus;

// Whether a battle Showdown decides cannot be played here and the download would change that
int Port_SimulatorSetup_Needed(void);
int Port_SimulatorSetup_DownloadMegabytes(void);
int Port_SimulatorSetup_DiskMegabytes(void);
void Port_SimulatorSetup_Begin(void); // on a thread of its own; nothing if it is running
void Port_SimulatorSetup_Cancel(void);
void Port_SimulatorSetup_Status(SimulatorSetupStatus* status);

// simulator_setup_game.c: over a menu that is being shown, asks the player and shows the download until it is done or the
// player leaves it. 1: battles can be played now. Only when Needed.
int Port_SimulatorSetup_Ask(void);

#ifdef __cplusplus
}

#include <filesystem>
#include <string>

namespace SimulatorSetup {
std::filesystem::path Simulator(); // the downloaded one's folder; empty without one, or if it is another version's
std::string Node();                // the Node that came with it; empty likewise
int RunInConsole();                // diaulos --setup-simulator: the download without the game; the program's exit code
} // namespace SimulatorSetup
#endif
#endif
