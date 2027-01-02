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

#include <hippodrome/statexp_difficulty.h>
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

// Continues in the Gym Leader Castle (hippodrome-utils docs/specs/CONTINUES_IN_GLC.md): 0 Off, 1 On (the default:
// no-faint castle wins earn continues, which a lost castle battle can use like a cup's), 2 Cup (On, and the castle
// is played as cups of eight; until that is in, Cup plays as On). gEnhancements.GlcContinues, PORT_GLC_CONTINUES.
int Port_Enh_GlcContinuesMode(void);
void Port_Enh_SetGlcContinuesMode(int mode);
// Kanto Cup difficulty of the Cup format: 0 Raw, 1 Balanced (the default; glc_kanto_balance.c rewrites the 4th Cup's
// rows: on-type teams in round 1, the Raw round 1 teams in round 2 but Blue's, Elite Four Stat Exp./DVs).
// gEnhancements.GlcKantoBalanced.
int Port_Enh_GlcKantoBalanced(void);
void Port_Enh_SetGlcKantoBalanced(int on);
void Port_GlcKanto_BalanceRow(void* archive, int32_t node, int32_t round2, uint8_t* row);

// Harder vs Rival (game_specific/2/HARDER_VS_RIVAL): gEnhancements.HarderRival, OFF by default
// (PORT_HARDER_RIVAL=0/1 overrides it). harder_rival.c gives the Rival six Pokémon.
int Port_Enh_HarderRivalEnabled(void);
void Port_Enh_SetHarderRivalEnabled(int on);
void Port_Enh_HarderRivalPatchTable(unsigned char* table, unsigned short mode, int round2);

// Focus Band / Future Sight fix (game_specific/2/FOCUS_BAND_FUTURE_SIGHT_FIX): gEnhancements.FocusBandFutureSightFix,
// ON by default (PORT_FOCUS_BAND_FUTURE_SIGHT_FIX=0/1 overrides it). Battle_ResolveFutureSight reloads the held-item
// cache so the Focus Band check reads the target's own item, as in Gold/Silver/Crystal.
int Port_Enh_FocusBandFutureSightFixEnabled(void);
void Port_Enh_SetFocusBandFutureSightFixEnabled(int on);

// Sleep Clause ignores Rest (SLEEP_CLAUSE_IGNORES_REST): gEnhancements.SleepClauseIgnoresRest, ON by
// default (PORT_SLEEP_CLAUSE_IGNORES_REST=0/1 overrides it). A Pokémon asleep from its own Rest no longer counts for
// the Sleep Clause, for the sleep moves and for the COM's move scoring, as in Showdown's Sleep Clause Mod.
// sleep_clause.c: the game's hooks (BattleEffect_ApplySleep, the Rest effect BattleEffect_ApplyRecoveryOrRest, BattlePlan_ScoreSleep and
// the battle start in fragment79_3A4250.c).
int Port_Enh_SleepClauseIgnoresRestEnabled(void);
void Port_Enh_SetSleepClauseIgnoresRestEnabled(int on);
void Port_SleepClause_BattleStart(void);
void Port_SleepClause_RestSleep(unsigned char side);
void Port_SleepClause_MoveSleep(unsigned char side);
int Port_SleepClause_Blocks(unsigned char side); // 1: the Sleep Clause makes a sleep move on `side` fail

// Mystery Gift roll fix (game_specific/2/MYSTERY_GIFT_ROLL_FIX): gEnhancements.MysteryGiftRollFix, ON by default
// (PORT_MYSTERY_GIFT_ROLL_FIX=0/1 overrides it). The gift rolls (fragment88) read the LCG's top byte instead of its
// low byte, whose period of 256 leaves only 256 outcomes per visit and makes the Tentacool Doll and the Pikachu Bed
// unobtainable (a retail bug). It also adds the Unown Doll (never rolled in retail) to the very rare decorations.
int Port_Enh_MysteryGiftRollFixEnabled(void);
void Port_Enh_SetMysteryGiftRollFixEnabled(int on);

// My Room console: gEnhancements.MyRoomConsoleJapanese, OFF by default (PORT_MY_ROOM_CONSOLE_JAPANESE=0/1 overrides it).
// On, and with a Japanese ROM: My Room draws the NES as the Famicom and the Super NES as the Super Famicom
// (japanese_decor.c), read when the room opens. The Game Boy save and game are not changed.
int Port_Enh_MyRoomConsoleJapanese(void);
void Port_Enh_SetMyRoomConsoleJapanese(int on);

// Mobile Stadium (the Japanese version's sixth main menu entry, in fragment 7): gEnhancements.MobileStadium, OFF by
// default (PORT_MOBILE_STADIUM=0/1 overrides it). On: the main menu's MOBILE STADIUM entry is enabled and runs it.
int Port_Enh_MobileStadiumEnabled(void);
void Port_Enh_SetMobileStadiumEnabled(int on);

// Delibird's Delivery's two cut presents (fragment60 func_86A004B4): gEnhancements.DelibirdGba and
// gEnhancements.DelibirdGameCube, both OFF by default (PORT_DELIBIRD_GBA=0/1 and PORT_DELIBIRD_GAMECUBE=0/1 override
// them). On: the Game Boy Advance falls in place of the Game Boy, the GameCube in place of the Nintendo 64, for the same
// points. Read when the mini-game starts; the save's own unlock bits are left alone.
int Port_Enh_DelibirdGbaEnabled(void);
void Port_Enh_SetDelibirdGbaEnabled(int on);
int Port_Enh_DelibirdGameCubeEnabled(void);
void Port_Enh_SetDelibirdGameCubeEnabled(int on);

// Team Rocket's battle music for the male Executive in the Gym Leader Castle (rocket_executive_music.c):
// gEnhancements.RocketExecutiveMusic, OFF by default (PORT_ROCKET_EXECUTIVE_MUSIC=0/1 overrides it).
int Port_Enh_RocketExecutiveMusicEnabled(void);
void Port_Enh_SetRocketExecutiveMusicEnabled(int on);
// The battle song for a music category and request: `song`, or Team Rocket's where the option changes it.
int32_t Port_RocketExecutive_Song(int32_t category, int32_t request, int32_t song);

// More Delibird presents (game_specific/2/MORE_DELIBIRD_DELIVERY_ITEMS): gEnhancements.MoreDelibirdPresents, OFF by default
// (PORT_MORE_DELIBIRD_PRESENTS=0/1 overrides it). Delibird's Delivery drops 14 presents by fragment60's sMoreItemTable; the
// two options above then change nothing. Read when the mini-game starts.
int Port_Enh_MoreDelibirdPresentsEnabled(void);
void Port_Enh_SetMoreDelibirdPresentsEnabled(int on);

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
// The game's hooks (seeded_cup.c): fragment19's division screen (CupSelect_HandleDivisionInput, entry CupSelect_Main) and fragment81's
// team roll (func_84302148).
int Port_Enh_SeedCupDivisionInput(int challenge, unsigned short pressed, unsigned short repeat);
void Port_Enh_SeedCupDivisionChosen(int challenge);
void Port_Enh_SeedCupLeft(void);
uint32_t Port_Enh_SeedCupCount(uint32_t count, uint32_t round, int trainer);
void Port_Enh_SeedCupPublish(void);
void Port_Enh_SeedCupRolled(const unsigned char* team);

// Analog to digital (ANALOG_TO_DIGITAL): gEnhancements.AnalogToDigital, ON by default (PORT_ANALOG_TO_DIGITAL=0/1
// overrides it). The stick also works as the D-pad wherever the game does not read the stick itself (DiaulosPort.h
// Port_StickDpadAxes).
int Port_Enh_AnalogToDigitalEnabled(void);
void Port_Enh_SetAnalogToDigitalEnabled(int on);

// Combo button (COMBO_BUTTON): gEnhancements.ComboMode (hu_combo_mode: 0 Off, the default, 1 Map, 2 Guard;
// PORT_COMBO_MODE overrides it) and the glyphs the battle's menus show while Map's combo is on,
// gEnhancements.ComboGlyphs (hu_glyph_style: 0 C-button, 1 Nintendo, 2 Xbox, the default, 3 PlayStation;
// PORT_COMBO_GLYPHS). The input side is in os_devices.cpp (osContGetReadData), the battle's in combo_button.c.
int Port_Enh_ComboMode(void);
void Port_Enh_SetComboMode(int mode);
int Port_Enh_ComboGlyphs(void);
void Port_Enh_SetComboGlyphs(int style);

// Better rental navigation (BETTER_RENTAL_NAVIGATION): gEnhancements.RentalNavigation, ON by default
// (PORT_RENTAL_NAVIGATION=0/1 overrides it). On the rental list (fragment14) Z moves the party panel's cursor, A
// replaces and B removes the Pokémon under it, LZ edits its held item, Start goes on once there are enough for a
// battle, C-Up / C-Down move by a page and C-Left opens the trainer memory.
int Port_Enh_RentalNavigationEnabled(void);
void Port_Enh_SetRentalNavigationEnabled(int on);

// Level adjustment (LEVEL_ADJUSTMENT): gEnhancements.LevelAdjustment, OFF by default (PORT_LEVEL_ADJUSTMENT=0/1
// overrides it). The team entry screen's list (fragment14) levels a cartridge's Pokémon to fit the rules, and shows a
// panel about the one under the cursor (level_adjustment.c). `rules` NULL: none (the "Any Pokémon" cheat).
int Port_Enh_LevelAdjustmentEnabled(void);
void Port_Enh_SetLevelAdjustmentEnabled(int on);
struct BattleRules;
int32_t Port_LevelAdjust_Lists(struct BattleRules* rules, const unsigned char* mon);
int32_t Port_LevelAdjust_Fit(struct BattleRules* rules, unsigned char* mon);
void Port_LevelAdjust_PanelUpdate(void* tree, struct BattleRules* rules, const unsigned char* mon, int32_t from);
void Port_LevelAdjust_PanelDraw(void* tree);

// Stat Exp difficulty (STATEXP_DIFFICULTY): a Minimum and a Maximum for rental Pokémon and for the opponents'
// (hu_se_side), each Vanilla (the default), a preset or Custom. CVars gEnhancements.StatExp.<Rental|Opponent>.<Min|Max>
// (the mode) and .<Min|Max>Custom (the Custom value). PORT_STATEXP=<rental min>,<rental max>,<opponent min>,<opponent
// max> overrides them for tests: each a mode number (0 Vanilla ... 5 Kaizo) or c<value> for Custom.
// statexp_difficulty.c applies them when a battle starts (not in Free Battle).
void Port_Enh_StatExpBounds(int side, hu_se_bounds* out);
void Port_Enh_SetStatExpBounds(int side, const hu_se_bounds* bounds);
void Port_Enh_StatExpBattleStart(unsigned char* const teams[2]); // Battle_InitState, before the leads' state is copied
// The stat exp range party row `row` of battle side `side` was held in this battle (0..65535 when none; returns 0).
int Port_Enh_StatExpRange(int side, int row, unsigned short* se_min, unsigned short* se_max);
// The range the next battle will hold the COM's Pokémon in (the Opponent bounds; 0..65535 when Vanilla or in Free
// Battle): for speed estimates shown before the battle (the order screen, the trainer memory screen).
void Port_Enh_StatExpOpponentRange(unsigned short* se_min, unsigned short* se_max);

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
    uint8_t moveTypes[2][HU_SIDE_MAX][HU_CARD_MOVES]; // hu_type, for the move names' colors
    hu_speed_range speed[2][HU_SIDE_MAX];             // as shown: the active one's with its stage and paralysis
    char items[2][HU_SIDE_MAX][PORT_ENH_TEXT];        // the held item's name once known, "" otherwise
    int32_t viewer; // the side whose own Pokémon are known (0 against the COM), -1 if none
    uint8_t modelReady[2][HU_SIDE_MAX]; // the card's 3D model is drawn into its cell of the side's picture
    uint8_t species[2][HU_SIDE_MAX];    // (the dex number shown while there is no model)
    uint8_t gender[2][HU_SIDE_MAX];     // the game's func_80064474: 0 genderless, 1 male, 2 female
    uint8_t orderSelect; // the battle order screen's: a 2D screen kept 4:3, so the bars go beside its 4:3 frame
} PortEnhBattleView;
// The cards' 3D models (card_models.c) are drawn into one off-screen picture per side, a row of
// PORT_ENH_CARD_CELL x PORT_ENH_CARD_CELL cells, one per card; summary_bars.cpp creates it on the render thread and
// shows each card's cell. The framebuffer's id (0 until it exists).
#define PORT_ENH_CARD_CELL 160
#define PORT_ENH_CARD_ATLAS_W (PORT_ENH_CARD_CELL * HU_SIDE_MAX)
#define PORT_ENH_FAINT_FRAMES 40
int Port_Enh_CardModelFramebuffer(int side);
int Port_Enh_CardsShown(void); // the window has room for the cards, as of its last picture
void Port_Enh_EnsureCardPictures(void); // (the render thread; what the summary bars window does when drawn)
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
    char item[PORT_ENH_TEXT];               // the held item's name once a battle message named it, "" otherwise
} PortEnhMemoryMon;
enum { PORT_MEM_HINT_NONE, PORT_MEM_HINT_C, PORT_MEM_HINT_CLEFT }; // which button opens it
typedef struct PortEnhMemoryView {
    int32_t open;     // 0: only the hint shows
    int32_t hint;     // PORT_MEM_HINT_*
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

// The castle's Cup format (glc_cups.c; Port_Enh_GlcContinuesMode() == 2): five cups of eight battles. Each hook
// answers only in the Cup format and only for castle numbers; otherwise it returns its "not mine" value.
int Port_Enh_GlcCupState(int round2);
void Port_Enh_SetGlcCupState(int round2, int state);
int32_t Port_GlcCup_Active(void);
int32_t Port_GlcCup_TableId(uint16_t code, int32_t gym, int32_t round2);  // -1: not a cup
void* Port_GlcCup_LoadTable(void* archive, int32_t file);                 // BinArchive_GetFile for the game's own
int32_t Port_GlcCup_EntryNode(int32_t node);
int32_t Port_GlcCup_SameCup(int32_t gymA, int32_t gymB); // two castle gyms of one cup (the map hovers a cup)
int32_t Port_GlcCup_Stage(int32_t stage, int32_t gym, int32_t battle);
int32_t Port_GlcCup_Music(int32_t gym, int32_t battle, int32_t* bank, int32_t* track);
// Around each castle battle (67F00.c); Port_GlcCup_WinLine: the announcer's line for the player's win in a Cup-format
// fight (Announcer_CommentOnBattleEnd, 290C0.c), else -1 (no cup fight)
void Port_GlcCup_BattleBegins(int32_t gym, int32_t battle);
void Port_GlcCup_BattleEnds(void);
int32_t Port_GlcCup_WinLine(void);
int32_t Port_GlcCup_Cleared(int32_t gym, int32_t round2);
void Port_GlcCup_MapBits(int32_t round2, uint16_t* johto, uint16_t* kanto, uint16_t* elite4, uint8_t* demo);
void Port_GlcCup_SetDemo(int32_t round2, uint8_t demo);
int32_t Port_GlcCup_EliteFourOpen(int32_t round2);    // Cup format: the 4th cup cleared
int32_t Port_GlcCup_RocketHoldsCastle(int32_t round2); // Cup format: the 3rd cup is the one being played
int32_t Port_GlcCup_HidesNode(int32_t menuKind, int32_t gym);       // Johto's Elite Four node, Kanto's Red node
int32_t Port_GlcCup_EliteFourIntroDue(int32_t round2, uint8_t demo); // Johto map: play scene 0x101 at once
int32_t Port_GlcCup_FinalClearBanner(void);                          // fragment1: the clear banner names no region
void Port_GlcCup_SetFinalClearBanner(int32_t on);
int32_t Port_GlcCup_CastleBeaten(int32_t round2, int32_t saveBeaten); // Red's clear, or the 5th cup in the Cup format
int32_t Port_GlcCup_Round2Open(void);                                // Round 2 open (the Round 1 Rival beaten)
int32_t Port_GlcCup_CupOfGym(int32_t gym); // -1: not in the Cup format or not a castle gym
// The cup a castle battle (the battle prep state's battle code and gym) belongs to, by name: 1ST JOHTO CUP ... ELITE 4
// CUP, as game text or as the picture the metal plates show. NULL: not in the Cup format, the gym's own name stands.
const char* Port_GlcCup_NameText(uint16_t code, int32_t gym);
void* Port_GlcCup_NamePicture(uint16_t code, int32_t gym);
int32_t Port_GlcCup_InCup(uint16_t code, int32_t gym); // whether it is a Cup format battle
int32_t Port_GlcCup_EntryGym(int32_t cup);
int32_t Port_GlcCup_NextEntryGym(int32_t gym); // after a Johto cup is cleared: the next Johto cup's first gym (else -1)
int32_t Port_GlcCup_FightSource(int32_t cup, int32_t index, int32_t* gym, int32_t* row, int32_t* count);
int32_t Port_GlcCup_Leaders(int32_t cup, int32_t* places);
int32_t Port_GlcCup_MemoryKey(int32_t gym, int32_t index, int32_t* division, int32_t* trainer);
int32_t Port_GlcCup_DimEntry(int32_t cursor); // the map entry whose time of day the cursor's node shows
// The castle map's cards in the Cup format (glc_cup_cards.c; fragment21 types, hence void* here).
void Port_GlcCupCards_LoadColors(void);
void Port_GlcCupCards_HoverMade(void);
void Port_GlcCupCards_SlideIn(void);
void Port_GlcCupCards_CursorMoved(void);
int32_t Port_GlcCupCards_MakeRows(void* slot);
int32_t Port_GlcCupCards_Unfold(void* context);
int32_t Port_GlcCupCards_Fold(void* context);

// Extra Gym Leader Castle trainers (glc_extra_trainers.c): CAL and EARL, for the Cup format of Continues in the Gym
// Leader Castle. Port_GlcExtra_WriteRow fills a 0x98-byte battle-prep row (round2: 0 or 1); Port_GlcExtra_Stage is
// the trainer's stage (BattleSetup_GetStageForRoom's numbering). The text and picture hooks answer only for EARL's new numbers.
// Test aid PORT_GLC_EXTRA_TRAINER=cal|earl: the trainer replaces Bird Keeper Matt (Violet Gym, first battle).
enum { GLC_EXTRA_CAL, GLC_EXTRA_EARL, GLC_EXTRA_COUNT };
void Port_GlcExtra_WriteRow(int32_t trainer, int32_t round2, uint8_t* row);
int32_t Port_GlcExtra_Stage(int32_t trainer);
// Before each castle / Battle Debug battle: CAL's fight (FREE BATTLE stage) gets his own announcer opening;
// Announcer_PlayBattleOpening takes it once (1 = play it)
void Port_GlcExtra_AnnouncerRules(int32_t stage);
int32_t Port_GlcExtra_TakeCalOpening(void);
void Port_GlcExtra_TestPatchTable(uint8_t* table, int32_t file);
int32_t Port_GlcExtra_TestStage(int32_t stage, int32_t gym, int32_t battle);
const char* Port_GlcExtra_Text(int32_t file, int32_t entry);
int32_t Port_GlcExtra_TextCount(int32_t file);
// Earl's battle remarks (fragment79 hooks; group = the side's text group, team block +0x49B).
int32_t Port_GlcExtra_IsEarl(int32_t group);
void Port_GlcExtra_NoteReturn(int32_t side, int32_t voluntary);
int32_t Port_GlcExtra_CommentAllowed(int32_t side, int32_t group, int32_t entry);
int32_t Port_GlcExtra_CommentCondition(int32_t group, int32_t code, int32_t param, int32_t moveType, int32_t type1,
                                       int32_t type2);
int32_t Port_GlcExtra_HitComment(int32_t attackerGroup, int32_t defenderGroup, int32_t move, int32_t type1,
                                 int32_t type2, int32_t immune, int32_t* attackerSpeaks);
uint8_t* Port_GlcExtra_Picture(uint8_t* destination, int32_t id, int32_t index, int32_t* handled);

// The save's path (os_devices.cpp), which the side files are named after.
const char* Port_FlashFilePath(void);

#ifdef __cplusplus
}

#include <string>

namespace Port {
// A port string (translation/port.csv) in the language of column `lang` (en, es, jp, pt, de, ko, fr, it), the English
// cell when that one is empty, the id when the table has no such row. Kept for the whole run.
const char* PortString(const char* id, const char* lang);
// The same, nullptr when the table has no such row or its cells are empty
const char* FindPortString(const char* id, const char* lang);
const char* KanaString(const char* id); // the jp cell in kana (translation/port_kana.csv)
std::string PortStringColumn(const char* lang); // every cell of a port.csv column (port_text.cpp)
} // namespace Port
#endif

#endif
