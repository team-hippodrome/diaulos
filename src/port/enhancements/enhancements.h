// The port's enhancements from hippodrome-utils (the team's shared library, the hippodrome-utils submodule; specs in
// hippodrome-utils/docs/specs), as Stadion has them (stadion src/port/enhancements). Each is a setting (port CVar
// gEnhancements.<Name>, on by default: Diaulos is an enhancement port) with a PORT_<NAME>=0/1 override for tests.
//
// enhancements.cpp keeps the settings and the side files; the game-side parts (battle_cards.c and the others in this
// folder) are compiled with the game code, since they read its structs, and the game calls them through the hooks in
// DiaulosPort.h ("Enhancements").
#ifndef DIAULOS_ENHANCEMENTS_H
#define DIAULOS_ENHANCEMENTS_H

#include <stdint.h>

#include <hippodrome/summary_card.h>
#include <hippodrome/trainer_memory.h>

#ifdef __cplusplus
extern "C" {
#endif

// PORT_ENH_LOG=1: what the enhancements do, on stderr (tests).
int Port_Enh_Log(void);

// Side summary bars and speed estimates (PARTY_SUMMARY_BARS, SPEED_STAT_ESTIMATE): gEnhancements.SummaryBars;
// PORT_SUMMARY_BARS=0/1 overrides it.
int Port_Enh_SummaryBarsEnabled(void);
void Port_Enh_SetSummaryBarsEnabled(int on);

// Order queueing (ORDER_QUEUEING): gEnhancements.OrderQueue (PORT_ORDER_QUEUE=0/1 overrides it).
int Port_Enh_OrderQueueEnabled(void);
void Port_Enh_SetOrderQueueEnabled(int on);

// Infinite continues glitch fix (game_specific/2/INFINITE_COUNTINUE_GLITCH_FIX): gEnhancements.ContinueGlitchFix
// (PORT_CONTINUE_GLITCH_FIX=0/1 overrides it). "Continue w/o suspending" uses up a continue as Continue does.
// gEnhancements.ContinueGlitchWarned: the launcher's warning was answered Yes once, so it is not shown again.
int Port_Enh_ContinueGlitchFixEnabled(void);
void Port_Enh_SetContinueGlitchFixEnabled(int on);

// Harder vs Rival (game_specific/2/HARDER_VS_RIVAL): gEnhancements.HarderRival, OFF by default
// (PORT_HARDER_RIVAL=0/1 overrides it). harder_rival.c gives the Rival six Pokémon.
int Port_Enh_HarderRivalEnabled(void);
void Port_Enh_SetHarderRivalEnabled(int on);
void Port_Enh_HarderRivalPatchTable(unsigned char* table, unsigned short mode, int round2);

// Seeded Challenge Cup (game_specific/2/SEEDED_CHALLENGE_CUP): gEnhancements.SeededChallengeCup, OFF by default
// (PORT_SEEDED_CUP=0/1 overrides it). seeded_cup.c rolls a division's teams from one seed; Z on the division screen
// opens the seed window (drawn by seed_entry.cpp from what seeded_cup.c publishes).
int Port_Enh_SeededCupEnabled(void);
void Port_Enh_SetSeededCupEnabled(int on);
#define PORT_SEED_ANIM 8
typedef struct PortEnhSeedView {
    int32_t open;   // 0: only the hint (or the window closing)
    float anim;     // 0..1: the window's size
    int32_t cursor; // the digit being edited
    uint32_t value;
    int32_t random; // no seed typed: the next division gets a random one
    int32_t last;   // ...and the value is the last division's seed (else 0)
} PortEnhSeedView;
void Port_Enh_PublishSeedEntry(const PortEnhSeedView* view);
int Port_Enh_LatestSeedEntry(PortEnhSeedView* out); // 0 when the window is not up
// The game's hooks (seeded_cup.c): fragment19's division screen (func_82303308, entry func_82303B94) and fragment81's
// team roll (func_84302148).
int Port_Enh_SeedCupDivisionInput(int challenge, unsigned short pressed, unsigned short repeat);
void Port_Enh_SeedCupDivisionChosen(int challenge);
void Port_Enh_SeedCupLeft(void);
uint32_t Port_Enh_SeedCupCount(uint32_t count, uint32_t round, int trainer);
void Port_Enh_SeedCupPublish(void);
void Port_Enh_SeedCupRolled(const unsigned char* team);

// Trainer memory (TRAINER_MEMORY): gEnhancements.TrainerMemory (PORT_TRAINER_MEMORY=0/1 overrides it). The memory is
// <save>.memory beside the save (read on first use), written when it changed. Battles keep it up to date even while
// the setting is off; the setting decides whether the screen and the cards use it.
int Port_Enh_TrainerMemoryEnabled(void);
void Port_Enh_SetTrainerMemoryEnabled(int on);
hu_tm* Port_Enh_Memory(void);
void Port_Enh_SaveMemory(void);
const char* Port_Enh_MemoryPath(void);

// What the summary bars show, published by the battle each frame its HUD is up (battle_cards.c, game thread) and
// drawn by summary_bars.cpp beside the game's picture (render thread). Strings are UTF-8.
#define PORT_ENH_TEXT 32
typedef struct PortEnhBattleView {
    hu_side sides[2]; // 0 = the left trainer (1P), 1 = the right one
    char names[2][HU_SIDE_MAX][PORT_ENH_TEXT];
    char moves[2][HU_SIDE_MAX][HU_CARD_MOVES][PORT_ENH_TEXT];
    uint8_t moveTypes[2][HU_SIDE_MAX][HU_CARD_MOVES]; // hu_type, for the move names' colours
    hu_speed_range speed[2][HU_SIDE_MAX];             // as shown: the active one's with its stage and paralysis
    char items[2][HU_SIDE_MAX][PORT_ENH_TEXT];        // the held item's name once known, "" otherwise
    int32_t viewer; // the side whose own Pokémon are known (0 against the COM), -1 if none
    uint8_t modelReady[2][HU_SIDE_MAX]; // the card's 3D model is drawn into its cell of the side's picture
    uint8_t species[2][HU_SIDE_MAX];    // (the dex number shown while there is no model)
    uint8_t orderSelect; // the battle order screen's: a 2D screen kept 4:3, so the bars go beside its 4:3 frame
} PortEnhBattleView;
// The cards' 3D models (card_models.c) are drawn into one off-screen picture per side, a row of
// PORT_ENH_CARD_CELL x PORT_ENH_CARD_CELL cells, one per card; summary_bars.cpp creates it on the render thread and
// shows each card's cell. The framebuffer's id (0 until it exists).
#define PORT_ENH_CARD_CELL 160
#define PORT_ENH_CARD_ATLAS_W (PORT_ENH_CARD_CELL * HU_SIDE_MAX)
#define PORT_ENH_FAINT_FRAMES 40
int Port_Enh_CardModelFramebuffer(int side);
// The battle's display list room for the card models (fragment79: added to its 0x20000 while the bars are on).
int Port_Enh_BattleDisplayListRoom(void);
void Port_Enh_PublishBattle(const PortEnhBattleView* view);
// The last view if one was published in the last quarter second (a battle is on screen); 0 otherwise.
int Port_Enh_LatestBattle(PortEnhBattleView* out);

// What the trainer memory screen shows, published by the "Choose from which entry?" dialog each frame
// (memory_screen.c, game thread) and drawn by memory_screen.cpp over the game's picture (render thread). UTF-8.
#define PORT_MEM_ROWS 8
typedef struct PortEnhMemoryMon {
    char name[PORT_ENH_TEXT];
    uint8_t species; // (its dex number shows when it has no icon)
    int32_t icon;    // its icon (Port_Enh_Portrait, PORT_ENH_ICON_ID), -1 none
    uint8_t level;   // 0: not shown
    uint8_t hasSpeed;
    hu_speed_range speed;
    char moves[HU_TM_MOVES][PORT_ENH_TEXT]; // "" for an empty slot; "-" for one not seen yet
    uint8_t moveTypes[HU_TM_MOVES];         // hu_type
} PortEnhMemoryMon;
typedef struct PortEnhMemoryView {
    int32_t open;     // 0: only the hint shows
    float size, fill; // the window's animation (hu_window_anim_size / _fill)
    int32_t rows, cursor;
    char rowNames[PORT_MEM_ROWS][PORT_ENH_TEXT]; // a trainer's name once reached
    uint8_t reached[PORT_MEM_ROWS];
    int32_t portrait;  // the highlighted trainer's picture (Port_Enh_Portrait), -1 none
    int32_t teamCount; // the highlighted trainer's Pokémon shown (0: its team is not known)
    PortEnhMemoryMon team[HU_TM_TEAM_MAX];
} PortEnhMemoryView;
// Trainer pictures and Pokémon icons for the memory screen, RGBA8 up to PORT_ENH_PORTRAIT_MAX square, kept for the
// whole run: a picture under the game's (picture file << 8 | index), an icon under PORT_ENH_ICON_ID(species).
#define PORT_ENH_PORTRAIT_MAX 64
#define PORT_ENH_ICON_ID(species) (0x1000000 | (species))
int Port_Enh_HasPortrait(int32_t id);
void Port_Enh_SetPortrait(int32_t id, const uint8_t* rgba, int32_t w, int32_t h);
const uint8_t* Port_Enh_Portrait(int32_t id, int32_t* w, int32_t* h); // NULL if none
void Port_Enh_PublishMemory(const PortEnhMemoryView* view);
int Port_Enh_LatestMemory(PortEnhMemoryView* out); // 0 when the dialog is not showing

// The port's own strings (translation/port.csv, Stadion's table; port_text.cpp): the English cell as UTF-8, the id
// itself when the table has none. Kept for the whole run. (Only English for now: no translations yet.)
const char* Port_PortString(const char* id);
// The game's text (the N64 font's encoding: ASCII, ♂ / ♀ and the accented letters) as UTF-8, cut to fit `size`.
int Port_TextToUtf8(const char* text, char* out, int size);

// Adds the summary bars' and the trainer memory screen's ImGui windows to the window's Gui once (main.cpp, before the game starts).
void Port_Enh_InstallOverlay(void* gui);

// Extra castle trainers (extra_trainers.c): a PROTOTYPE, active only with DIAULOS_TEST_EARL=1 (Bird Keeper Matt
// becomes EARL). Each hook answers only for the new numbers (table row, text file/entry, picture file).
void Port_ExtraTrainers_PatchTable(uint8_t* table, int32_t file);
const char* Port_ExtraTrainers_Text(int32_t file, int32_t entry);
int32_t Port_ExtraTrainers_TextCount(int32_t file);
uint8_t* Port_ExtraTrainers_Picture(uint8_t* destination, int32_t id, int32_t index, int32_t* handled);

// The save's path (os_devices.cpp), which the side files are named after.
const char* Port_FlashFilePath(void);

#ifdef __cplusplus
}

namespace Port {
// A port string (translation/port.csv) in the language of column `lang` (en, es, jp, pt, de, ko, fr, it), the English
// cell when that one is empty, the id when the table has no such row. Kept for the whole run.
const char* PortString(const char* id, const char* lang);
} // namespace Port
#endif

#endif
