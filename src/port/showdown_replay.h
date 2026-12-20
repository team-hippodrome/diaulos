#ifndef SHOWDOWN_REPLAY_H
#define SHOWDOWN_REPLAY_H
// Pokémon Showdown Gen 2 replays as Mobile Stadium battle records (showdown_replay.cpp)

#ifdef __cplusplus
#include <cstdint>
#include <string>
#include <vector>

namespace ShowdownReplay {

constexpr size_t kRecordSize = 1168; // one Battle Data team record (Fragment7TeamRecord)

struct Result {
    std::vector<uint8_t> record;       // the team record the game's Watch Battle plays back
    std::string steer;                 // the steering file (replay_steer.c)
    std::string summary;               // the teams, one line each
    std::vector<std::string> warnings; // what the record cannot show as the log does
    std::string p1, p2;                // the trainers
    int phases = 0;
    int turns = 0;
    uint32_t seed = 0;
};

// The seed of a replay: a checksum of the log, so each replay's record and steering find each other
uint32_t SeedOf(const std::string& log);
// The battle log of a replay page (.html) or of a raw log; empty when the text holds none
std::string ExtractLog(const std::string& text);
// Converts a log; false with error set when it cannot be watched (not Gen 2, an unknown Pokémon...)
bool Convert(const std::string& log, uint32_t seed, const std::vector<std::string>& hiddenPower, Result& out,
             std::string& error);

} // namespace ShowdownReplay
#endif

#ifdef __cplusplus
extern "C" {
#endif
// Mobile Stadium's N64 Game Pak Battle Data (Fragment7_LoadTeamBank): adds the dropped replays (newest first) to the
// free slots of records[capacity] (count records in use, 1168 bytes each) and returns the new count
int Port_ShowdownReplays_FillBank(unsigned char* records, int count, int capacity);
// Moves the bank's window of replays one record down (direction 1) or up (-1) when the folder holds more replays than
// its free slots; 1 when the records changed
int Port_ShowdownReplays_ScrollBank(unsigned char* records, int count, int capacity, int direction);
// Whether Port_ShowdownReplays_ScrollBank would move the window that way (the list's scroll arrows)
int Port_ShowdownReplays_CanScrollBank(const unsigned char* records, int count, int capacity, int direction);
// The steering file of the replay with this seed, or NULL
const char* Port_ShowdownReplays_Steer(unsigned seed);
// Registers the window's file drop handler
void Port_ShowdownReplays_Init(void);
#ifdef __cplusplus
}
#endif
#endif
