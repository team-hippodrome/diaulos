// Continues in the Gym Leader Castle, "Cup" format (hippodrome-utils docs/specs/CONTINUES_IN_GLC.md): the castle is
// played as five cups of eight battles in a row, like the Stadium cups. The cups (the spec's listings):
//   1st: Matt, Chaz, Min & Lyn, Lois, Rita, Falkner, Bugsy, Whitney            (Violet, Azalea, Goldenrod)
//   2nd: Holly, Ty, Nick, Vince, Gloria, Morty, Chuck, Jasmine                  (Ecruteak, Cianwood, Olivine)
//   3rd: Grunt, Grunt, Executive, Executive, Alvin, Carol, Pryce, Clair         (Rocket, Mahogany, Blackthorn)
//   4th: Brock, Misty, Lt. Surge, Erika, Sabrina, Janine, Blaine, Blue          (the Kanto map)
//   5th: CAL, Will, Koga, Bruno, Karen, Lance, Red, EARL                        (Elite Four, Lance, Red)
// Each battle keeps its trainer's own stage and music; CAL fights on the FREE BATTLE stage with Free Battle's music,
// EARL on the CLASSROOM with the Academy's (glc_extra_trainers.c).
//
// How the castle is bent into cups:
// - Each map node (castle driver 67F00.c numbering: 1-9 the Johto gyms Violet..Blackthorn, 10 Elite Four, 11 Lance,
//   12-19 the Kanto leaders Surge, Sabrina, Misty, Erika, Janine, Brock, Blaine, Blue, 20 Red; castle gym id = node
//   + 4) belongs to one cup. The battle-prep table the game asks for a castle gym (BattleSetup_GetTrainerSetForRoom) becomes the cup's
//   own table, built here from the game's rows: archive 0xB file 72 + 2 x cup + round (the archive has 72 files).
//   So the map shows the cup's eight trainers on every node of the cup, and the castle driver plays the cup's eight
//   battles in a row, with the cups' continues (Port_Enh_GlcContinuesMode, 67F00.c).
// - The driver always enters a cup through its first node (Port_GlcCup_EntryNode), sets each battle's stage and
//   music from the battle's own trainer, and on the last win records the cup here (Port_GlcCup_Cleared) instead of
//   the save's castle bits (fragment20 func_826036DC is skipped in the Cup format).
// - The map reads its progress (which nodes show, which cutscenes still play) from a view of the cup progress
//   (Port_GlcCup_MapBits), never from or into the real save: 1st cup cleared shows the 2nd cup's nodes, and so on.
//   This is intentional design (bike, Dec 11): Cup progress and the castle progress that Off and On use (the save)
//   are kept apart, so gyms unlocked in one never unlock in the other.
//   The Rocket takeover plays when the 3rd cup's nodes appear, the Kanto map opens after the 3rd cup (with the
//   Johto clear scene), and after the Kanto cup the player stays in the castle, where the Elite Four's intro plays on
//   the Johto map. The 5th cup stands for Red's clear wherever the game asks for it (the Rival, the round's clear
//   marks, Round 2: Port_GlcCup_CastleBeaten), so the Rival and Round 2 follow the cup progress, not the save.
// - The 3rd, 4th and 5th cups end like a Stadium cup: the victory parade of the player's six Pokémon (67F00.c state 14,
//   fragment67's champion scene) on the last battle's stage, then the castle's CLEAR! banner in place of the trophy.
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "main_pool.h"

#include "enhancements/enhancements.h"
#include "DiaulosPort.h"
#include "language_rom.h"       // Port_GameTextString
#include "mod_cups.h"
#include "localized_textures.h" // Port_LocalizedTextures_CastleCupTitle

#define ROW_SIZE 0x98
#define CUP_FIGHTS 8
#define CUP_COUNT 5
#define KANTO_CUP 3
#define CUP_FIRST_TABLE 72 // archive 0xB has 72 files
#define CASTLE_FIRST_GYM 5
#define CASTLE_LAST_GYM 24
#define CASTLE_TABLE_R1(node) (12 + (node)) // BattleSetup_GetTrainerSetForRoom: gym 5 (node 1) -> 13 ... gym 24 (node 20) -> 32
#define CASTLE_TABLE_R2_OFFSET 27           // round 2: gym 5 -> 40 ... gym 24 -> 59

#define EXTRA_CAL (-1 - GLC_EXTRA_CAL)
#define EXTRA_EARL (-1 - GLC_EXTRA_EARL)

extern void* BinArchive_GetFile(void* archive, s32 file_number);
extern s32 BattleSetup_GetStageForRoom(u16 code, s32 kind, s32 level);
extern void func_80067930(s32 node, s32* bank, s32* track);

typedef struct CupFight {
    s8 node; // castle map node, or EXTRA_*
    s8 row;  // row in the node's table
} CupFight;

enum {
    N_VIOLET = 1, N_AZALEA, N_GOLDENROD, N_ECRUTEAK, N_CIANWOOD, N_OLIVINE, N_ROCKET, N_MAHOGANY, N_BLACKTHORN,
    N_ELITE_FOUR, N_LANCE, N_SURGE, N_SABRINA, N_MISTY, N_ERIKA, N_JANINE, N_BROCK, N_BLAINE, N_BLUE, N_RED,
};

static const CupFight kCups[CUP_COUNT][CUP_FIGHTS] = {
    { { N_VIOLET, 0 }, { N_AZALEA, 0 }, { N_AZALEA, 1 }, { N_GOLDENROD, 0 }, { N_GOLDENROD, 1 }, { N_VIOLET, 1 },
      { N_AZALEA, 2 }, { N_GOLDENROD, 2 } },
    { { N_ECRUTEAK, 0 }, { N_ECRUTEAK, 1 }, { N_CIANWOOD, 0 }, { N_BLACKTHORN, 1 }, { N_BLACKTHORN, 0 },
      { N_ECRUTEAK, 2 }, { N_CIANWOOD, 1 }, { N_OLIVINE, 0 } },
    { { N_ROCKET, 0 }, { N_ROCKET, 1 }, { N_ROCKET, 2 }, { N_ROCKET, 3 }, { N_MAHOGANY, 0 }, { N_MAHOGANY, 1 },
      { N_MAHOGANY, 2 }, { N_BLACKTHORN, 2 } },
    { { N_BROCK, 0 }, { N_MISTY, 0 }, { N_SURGE, 0 }, { N_ERIKA, 0 }, { N_SABRINA, 0 }, { N_JANINE, 0 },
      { N_BLAINE, 0 }, { N_BLUE, 0 } },
    { { EXTRA_CAL, 0 }, { N_ELITE_FOUR, 0 }, { N_ELITE_FOUR, 1 }, { N_ELITE_FOUR, 2 }, { N_ELITE_FOUR, 3 },
      { N_LANCE, 0 }, { N_RED, 0 }, { EXTRA_EARL, 0 } },
};

// The node the driver enters each cup through (its gym id decides the map it returns to: Johto, Elite Four, Kanto).
static const s8 kEntryNode[CUP_COUNT] = { N_VIOLET, N_ECRUTEAK, N_ROCKET, N_BROCK, N_ELITE_FOUR };

// Battle music of the extra trainers' stages: Free Battle's (69650.c) and the Academy's (66DF0.c).
#define MUSIC_FREE_BATTLE_BANK 17
#define MUSIC_FREE_BATTLE_TRACK 0xA
#define MUSIC_ACADEMY_BANK 18
#define MUSIC_ACADEMY_TRACK 0

s32 Port_GlcCup_Active(void) {
    // (the debug menu's Battle Debug plays the castle's own trainers: debug_battle.c)
    return Port_Enh_GlcContinuesMode() == 2 && !Port_BattleDebug_Active();
}

// Each node's cup, by the gym leader it holds (Blackthorn's first two trainers fight in the 2nd cup, but the node is
// Clair's: the 3rd). Index = node (0 unused).
static const s8 kNodeCup[21] = {
    -1, 0, 0, 0, 1, 1, 1, 2, 2, 2, // Violet, Azalea, Goldenrod | Ecruteak, Cianwood, Olivine | Rocket, Mahogany, Blackthorn
    4, 4,                           // Elite Four, Lance
    3, 3, 3, 3, 3, 3, 3, 3,         // Surge, Sabrina, Misty, Erika, Janine, Brock, Blaine, Blue
    4,                              // Red
};

// Each cup fight's row count in its own node's table (LoadTable): the game steps a list card's color by its row.
static u8 sSourceCount[CUP_COUNT][CUP_FIGHTS];

// The gym leaders of the Johto cups (their places in the cup), shown together as the cup's cards on the map. Rocket's
// male Executive (row 3 of the Rocket table, checked on the castle list) heads the 3rd cup.
static const s8 kLeaders[3][3] = { { 5, 6, 7 }, { 5, 6, 7 }, { 3, 6, 7 } };

static s32 CupOfNode(s32 node) {
    return node >= 1 && node <= 20 ? kNodeCup[node] : -1;
}

static s32 CupOfGym(s32 gym) {
    return gym >= CASTLE_FIRST_GYM && gym <= CASTLE_LAST_GYM ? CupOfNode(gym - 4) : -1;
}

s32 Port_GlcCup_TableId(u16 code, s32 gym, s32 round2) {
    s32 cup;
    if ((code & 0xFF00) != 0x300 || !Port_GlcCup_Active()) {
        return -1;
    }
    cup = CupOfGym(gym);
    return cup < 0 ? -1 : CUP_FIRST_TABLE + cup * 2 + (round2 != 0);
}

void* Port_GlcCup_LoadTable(void* archive, s32 file) {
    s32 cup, round2, i;
    u8* table;
    if (file < CUP_FIRST_TABLE || file >= CUP_FIRST_TABLE + CUP_COUNT * 2) {
        return BinArchive_GetFile(archive, file);
    }
    cup = (file - CUP_FIRST_TABLE) / 2;
    round2 = (file - CUP_FIRST_TABLE) & 1;
    // a count byte (+ 3 pad), the rows, then a 0xFF row like the game's tables
    table = main_pool_alloc(4 + (CUP_FIGHTS + 1) * ROW_SIZE, 0);
    if (table == NULL) {
        return NULL;
    }
    memset(table, 0, 4);
    memset(table + 4 + CUP_FIGHTS * ROW_SIZE, 0xFF, ROW_SIZE);
    table[0] = CUP_FIGHTS;
    for (i = 0; i < CUP_FIGHTS; i++) {
        const CupFight* f = &kCups[cup][i];
        u8* row = table + 4 + i * ROW_SIZE;
        if (f->node < 0) {
            Port_GlcExtra_WriteRow(-1 - f->node, round2, row);
        } else {
            s32 src = CASTLE_TABLE_R1(f->node) + (round2 ? CASTLE_TABLE_R2_OFFSET : 0);
            u8* srcTable = BinArchive_GetFile(archive, src); // (the archive keeps it: not ours to free)
            sSourceCount[cup][i] = srcTable != NULL ? srcTable[0] : 0;
            if (srcTable == NULL || f->row >= srcTable[0]) {
                memset(row, 0, ROW_SIZE);
            } else {
                memcpy(row, srcTable + 4 + f->row * ROW_SIZE, ROW_SIZE);
                if (cup == KANTO_CUP) {
                    Port_GlcKanto_BalanceRow(archive, f->node, round2, row); // (Raw: leaves it alone)
                }
            }
        }
    }
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] glc cup: table %d = cup %d round %d\n", file, cup + 1, round2 + 1);
    }
    return table;
}

s32 Port_GlcCup_EntryNode(s32 node) {
    s32 cup = Port_GlcCup_Active() ? CupOfNode(node) : -1;
    return cup < 0 ? node : kEntryNode[cup];
}

static const CupFight* FightAt(s32 gym, s32 battle) {
    s32 cup = Port_GlcCup_Active() ? CupOfGym(gym) : -1;
    if (cup < 0 || battle < 0 || battle >= CUP_FIGHTS) {
        return NULL;
    }
    return &kCups[cup][battle];
}

s32 Port_GlcCup_Stage(s32 stage, s32 gym, s32 battle) {
    const CupFight* f = FightAt(gym, battle);
    if (f == NULL) {
        return stage;
    }
    if (f->node < 0) {
        return Port_GlcExtra_Stage(-1 - f->node);
    }
    return BattleSetup_GetStageForRoom(0x300, f->node + 4, f->row);
}

s32 Port_GlcCup_Music(s32 gym, s32 battle, s32* bank, s32* track) {
    const CupFight* f = FightAt(gym, battle);
    s32 b = 0, t = 0;
    if (f == NULL) {
        return 0;
    }
    if (f->node == EXTRA_CAL) {
        *bank = MUSIC_FREE_BATTLE_BANK;
        *track = MUSIC_FREE_BATTLE_TRACK;
    } else if (f->node == EXTRA_EARL) {
        *bank = MUSIC_ACADEMY_BANK;
        *track = MUSIC_ACADEMY_TRACK;
    } else {
        // as the driver does for a gym: its bank, its first track + the battle (or battle + 1 where it has none)
        func_80067930(f->node, &b, &t);
        *bank = b;
        *track = t != -1 ? t + f->row : f->row + 1;
    }
    return 1;
}

// The announcer's line when the player wins a battle (Announcer_CommentOnBattleEnd, 290C0.c) follows the battle's music: Lance's
// castle music gets "Congratulations! You've conquered the Gym Leader Castle!" (0x20A9), Red's "Congratulations! You
// prevailed in the Kanto battles!" (0x20AA), every Kanto leader's and each Johto gym leader's "That's it! Stage
// cleared!" (0x20A8), where a gym is a stage. In the Cup format a stage is a cup, and these leaders, Lance and Red are
// mid-cup fights, so bike (Dec 21, Dec 23) moved the lines to the cups' last fights: "Stage cleared" to the Johto
// cups' ends (Whitney, Jasmine, Clair), the Kanto battles' line to Blue (the Kanto cup's end) and the castle's to EARL
// (the 5th cup's end, the castle beaten). Every other fight gets the standard "And there goes the battle!" (0x20A6).
#define ANNOUNCER_BATTLE_OVER 0x20A6
#define ANNOUNCER_STAGE_CLEARED 0x20A8
#define ANNOUNCER_CASTLE_CLEARED 0x20A9
#define ANNOUNCER_KANTO_CLEARED 0x20AA

static const CupFight* sBattleFight; // the cup fight being played (the castle driver, 67F00.c), or NULL

void Port_GlcCup_BattleBegins(s32 gym, s32 battle) {
    sBattleFight = FightAt(gym, battle);
}

void Port_GlcCup_BattleEnds(void) {
    sBattleFight = NULL;
}

s32 Port_GlcCup_WinLine(void) {
    s32 place;
    if (sBattleFight == NULL) {
        return -1;
    }
    if (sBattleFight->node == N_BLUE) {
        return ANNOUNCER_KANTO_CLEARED;
    }
    if (sBattleFight->node == EXTRA_EARL) {
        return ANNOUNCER_CASTLE_CLEARED;
    }
    place = (s32)(sBattleFight - &kCups[0][0]); // cup * CUP_FIGHTS + battle
    if (place < KANTO_CUP * CUP_FIGHTS && place % CUP_FIGHTS == CUP_FIGHTS - 1) { // a Johto cup's last fight
        return ANNOUNCER_STAGE_CLEARED;
    }
    return ANNOUNCER_BATTLE_OVER;
}

static s32 CupsCleared(s32 round2);

// The cutscenes (demo bits) that can have played with n cups cleared: the Rocket takeover (bit 0) plays during the 3rd
// cup, the Kanto intro (bit 2) when the Kanto map opens after it, the Elite Four's intro (bit 1) after the 4th; bit 3
// (the Kanto clear, which the Cup format never plays) is always kept.
static u8 DemoSeenBy(s32 n) {
    return 0x8 | (n >= 3 ? 0x1 : 0) | (n >= 4 ? 0x4 : 0) | (n >= 5 ? 0x2 : 0);
}

// The cups are cleared in order: winning the next cup marks it and drops any later cup's bit and any later scene's
// "seen" bit (nothing later can have happened yet, so such bits are left over from elsewhere, and would open the later
// cups' maps and skip their scenes); winning an earlier cup again changes nothing.
s32 Port_GlcCup_Cleared(s32 gym, s32 round2) {
    s32 cup = Port_GlcCup_Active() ? CupOfGym(gym) : -1;
    if (cup >= 0 && cup == CupsCleared(round2)) {
        s32 demo = (Port_Enh_GlcCupState(round2) >> 8) & DemoSeenBy(cup + 1);
        Port_Enh_SetGlcCupState(round2, (demo << 8) | ((2 << cup) - 1));
        if (Port_Enh_Log()) {
            fprintf(stderr, "[enh] glc cup: cup %d cleared (round %d)\n", cup + 1, round2 + 1);
        }
    }
    return cup;
}

// The clear scene (fragment1) after a cup: the 5th cup has beaten the whole castle, so its banner names no region.
static s32 sFinalClear;
s32 Port_GlcCup_FinalClearBanner(void) {
    return sFinalClear;
}
void Port_GlcCup_SetFinalClearBanner(s32 on) {
    sFinalClear = on;
}

// The whole castle beaten, as the save's round record says it (Red's clear, Kanto +2 bit 8): in the Cup format, the
// 5th cup cleared instead. With the four Stadium cups it brings the Rival (Save_IsRivalUnlocked), it counts for the round's
// clear marks (Save_GetGbTowerUnlockTier), and the Rival's win opens Round 2 (Save_IsRivalBeaten). The Cup format never writes it into
// the save, whose castle progress stays the Off / On formats' own.
s32 Port_GlcCup_CastleBeaten(s32 round2, s32 saveBeaten) {
    if (!Port_GlcCup_Active()) {
        return saveBeaten;
    }
    return CupsCleared(round2) >= CUP_COUNT;
}

// Round 2 opens with the Round 1 Rival's win (Save_IsRivalBeaten, which in the Cup format also asks for the 5th cup).
extern s32 Save_IsRivalBeaten(s32 round2);
s32 Port_GlcCup_Round2Open(void) {
    return Save_IsRivalBeaten(0);
}

static s32 CupsCleared(s32 round2) {
    s32 state = Port_Enh_GlcCupState(round2), n = 0;
    while (n < CUP_COUNT && (state & (1 << n))) {
        n++;
    }
    return n;
}

// The castle map's progress, as the save's round record would hold it, for the cups cleared so far:
// johto (+0): Johto map slot i shows if bit i - 1 is set; bit 8 opens the Elite Four's slot.
// kanto (+2): Red's slot shows once bits 0-7 are set. elite4 (+4): bit 1 (Lance) opens the way to Kanto.
// demo (+0xC): the cutscenes already seen (bit 0 Rocket takeover, 1 Elite Four intro, 2 Kanto intro, 3 Kanto clear).
// The Cup format never shows the Elite Four's node on the Johto map nor Red's on the Kanto map (C-Up goes to the Elite
// Four, and Red is fought in their cup: Port_GlcCup_HidesNode), and never plays the Kanto clear scene, which sends the
// player to Red.
void Port_GlcCup_MapBits(s32 round2, u16* johto, u16* kanto, u16* elite4, u8* demo) {
    s32 n = CupsCleared(round2);
    *johto = n == 0 ? 0x3 : n == 1 ? 0x1F : 0xFF;
    *kanto = n >= 4 ? 0xFF : 0;
    *elite4 = n >= 5 ? 0x3 : n >= 3 ? 0x2 : 0;
    *demo = (u8)(Port_Enh_GlcCupState(round2) >> 8) | 0x8;
}

// The map nodes the Cup format hides (fragment21 func_82502404): the Elite Four's on the Johto map (14) and Red's on
// the Kanto map (24).
s32 Port_GlcCup_HidesNode(s32 menuKind, s32 gym) {
    return Port_GlcCup_Active() && ((menuKind == 1 && gym == 0xE) || (menuKind == 3 && gym == 0x18));
}

// The Elite Four's intro (the Johto map's scene 0x101, which the game plays when the cursor reaches their node) plays
// as soon as the Johto map opens after the Kanto cup, since that node stays hidden.
s32 Port_GlcCup_EliteFourIntroDue(s32 round2, u8 demo) {
    return Port_GlcCup_EliteFourOpen(round2) && !(demo & 0x2);
}

// The Johto map plays Team Rocket's takeover music while the Rocket holds the castle: in the game, from the takeover
// scene until the Rocket's node is cleared (johto bit 6). In the Cup format the map's bits show whole cups, so bit 6 is
// already set once the 3rd cup (Rocket Executive, Carol, Pryce, Clair) appears: the takeover lasts while that cup is
// the one being played (two cups cleared).
// The Elite Four's map is open once the Kanto cup (the 4th) is cleared.
s32 Port_GlcCup_EliteFourOpen(s32 round2) {
    return Port_GlcCup_Active() && CupsCleared(round2) >= 4;
}

s32 Port_GlcCup_RocketHoldsCastle(s32 round2) {
    return Port_GlcCup_Active() && CupsCleared(round2) == 2;
}

void Port_GlcCup_SetDemo(s32 round2, u8 demo) {
    s32 state = Port_Enh_GlcCupState(round2);
    Port_Enh_SetGlcCupState(round2, (state & 0xFF) | (demo << 8));
}

s32 Port_GlcCup_SameCup(s32 gymA, s32 gymB) {
    s32 cup;
    if (!Port_GlcCup_Active()) {
        return 0;
    }
    cup = CupOfGym(gymA);
    return cup >= 0 && cup == CupOfGym(gymB);
}

s32 Port_GlcCup_CupOfGym(s32 gym) {
    return Port_GlcCup_Active() ? CupOfGym(gym) : -1;
}

static s32 CupOfBattle(u16 code, s32 gym) {
    return (code & 0xFF00) == 0x300 ? Port_GlcCup_CupOfGym(gym) : -1;
}
s32 Port_GlcCup_InCup(u16 code, s32 gym) {
    return CupOfBattle(code, gym) >= 0;
}
const char* Port_GlcCup_NameText(u16 code, s32 gym) {
    static const char* const kNames[] = { "PORT_CASTLE_CUP_1", "PORT_CASTLE_CUP_2", "PORT_CASTLE_CUP_3",
                                          "PORT_CASTLE_CUP_4", "PORT_CASTLE_CUP_5" };
    s32 cup = CupOfBattle(code, gym);
    return cup >= 0 ? Port_GameTextString(kNames[cup]) : code == MOD_CUP_MODE ? Port_ModCup_Name() : NULL;
}
void* Port_GlcCup_NamePicture(u16 code, s32 gym) {
    s32 cup = CupOfBattle(code, gym);
    return cup >= 0 ? Port_LocalizedTextures_CastleCupTitle(cup) : NULL;
}

s32 Port_GlcCup_EntryGym(s32 cup) {
    return cup >= 0 && cup < CUP_COUNT ? kEntryNode[cup] + 4 : -1;
}

// The gym the Johto map's cursor goes to after the cup holding this gym is cleared (the driver reports the cleared cup's
// gym, 67F00.c): the next cup's first node, as the game moves the cursor to the node a gym win opens. Only the 1st and
// 2nd cups lead to another Johto cup (the 3rd ends Johto); -1 otherwise.
s32 Port_GlcCup_NextEntryGym(s32 gym) {
    s32 cup = gym != -1 ? Port_GlcCup_CupOfGym(gym) : -1;
    return cup == 0 || cup == 1 ? Port_GlcCup_EntryGym(cup + 1) : -1;
}

// Where a cup's fight comes from: its castle gym, its row there and that table's row count (1); an extra trainer
// (glc_extra_trainers.c) has none (0, *gym = -1 - the trainer).
s32 Port_GlcCup_FightSource(s32 cup, s32 index, s32* gym, s32* row, s32* count) {
    const CupFight* f;
    if (cup < 0 || cup >= CUP_COUNT || index < 0 || index >= CUP_FIGHTS) {
        return -1;
    }
    f = &kCups[cup][index];
    *row = f->node < 0 ? 0 : f->row;
    *count = f->node < 0 ? 1 : sSourceCount[cup][index];
    *gym = f->node < 0 ? f->node : f->node + 4;
    return f->node >= 0;
}

// The Johto cups' three gym leaders (places in the cup); 0 for the other cups.
s32 Port_GlcCup_Leaders(s32 cup, s32* places) {
    s32 i;
    if (cup < 0 || cup >= 3) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        places[i] = kLeaders[cup][i];
    }
    return 3;
}

// Trainer memory keeps a castle trainer under its own gym and row, whichever format met it, so what the player
// learned carries over between the Cup format and the castle's own. The extra trainers get rooms of their own past
// the castle's (25 Cal, 26 Earl).
s32 Port_GlcCup_MemoryKey(s32 gym, s32 index, s32* division, s32* trainer) {
    s32 cup = Port_GlcCup_CupOfGym(gym), g, row, count;
    if (cup < 0 || Port_GlcCup_FightSource(cup, index, &g, &row, &count) < 0) {
        return 0;
    }
    *division = g >= 0 ? g : CASTLE_LAST_GYM + 1 + (-1 - g);
    *trainer = row;
    return 1;
}
