// Extra Gym Leader Castle trainers: CAL and EARL, for the "Cup" format of Continues in the Gym Leader Castle
// (hippodrome-utils docs/specs/CONTINUES_IN_GLC.md). The 5th cup is Cal (Free Battle stage), the Elite Four, Lance,
// Red and Earl (Classroom stage). This file only provides the two trainers; the cup format places them.
//
// Everything that makes a castle trainer is data the game already looks up by number:
// - the row (battle-prep table, ROM archive 0xB; 0x98 bytes: class + 1, name + 1, COM AI profile, text group,
//   count, -, -, -, six packed Pokémon of 24 bytes, see harder_rival.c), read by fragment21 (the castle list) and
//   fragment20 (battle prep);
// - the name: text file 42 entry name - 1; the class: text file 41 entry class - 1, and text file 72 entry class - 1
//   for the trainer panels of battle prep (the before/after-match screens; the same list with SWIMMER's gender marks);
// - the dialogue: text file 0x4C + group (40 lines; line 0's <FACE,file,expr> tag picks the picture);
// - the picture: trainer picture archive (ROM archive 0xF) file, expression (ResourceManager_LoadTrainerImage).
//
// CAL is the game's own: POKéMON TRAINER CAL with his Free Battle lines (text group 0, file 76, picture 20), as the
// Free Battle rows of battle-prep tables 5/6 have him. Only his teams are new.
// EARL is new: a name past file 42's end (entry 199; the file has 106), a text group past the text archive's end
// (0x4C + 0xFF = 331; the archive has 331 files) and a picture past archive 0xF's end (67; it has 67 files). The hooks
// below answer for those numbers only and leave every real one alone. His lines (bike's) and the battle moments
// they need are under "text" below.
//
// Teams (the spec): CAL's are Battle Now! Pokémon, all female; EARL's are Gen 2 OU sets. Every Pokémon is level 50
// like the castle's. Stat Exp. and DVs are comparable to the Elite Four and Lance (battle-prep tables 22/23, round 2
// 49/50): Stat Exp. 33280 in round 1 (the E4 and Lance aces), 46080 in round 2 (Lance); CAL's DVs are the E4's kind
// (round 1 Atk 7 Def 5 Spe 5 Spc 5, round 2 Atk 7 Def 10 Spe 9 Spc 10) with Atk low enough to make each Pokémon
// female (50% species: Atk <= 7; 87.5% male species Cyndaquil and Chikorita: Atk <= 1). EARL's sets give IVs the
// Showdown way (IV = 2 x DV, unlisted = 31): unlisted DVs are 15, and the listed ones give the sets' Hidden Power
// types (type = 4 x (Atk & 3) + (Def & 3): Atk 13 Def 13 = Bug, Atk 14 Def 13 = Water, Atk 11 Def 13 = Ice).
// EARL's round 1 is softer (bike, Dec 21): his DVs sit halfway between Red's round 1 (Atk 8 Def 6 Spe 5 Spc 6, castle
// ROM row 0x1710ED4) and 15, rounded to Atk 11 Def 10 Spe 10 Spc 11 (Spc 10 would make every Pokémon shiny). Sets
// with Hidden Power take the nearest DVs that keep its type. Stat Exp. stays 33280, which is already Red's round 1.
//
// Test aid: PORT_GLC_EXTRA_TRAINER=cal or =earl puts the trainer in place of Bird Keeper Matt, the Violet Gym's first
// battle (round 1 table 13 / round 2 table 40, row 0), on the trainer's own stage (route glc_extra_trainers.route).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "main_pool.h"
#include "36220.h"

#include "enhancements/enhancements.h"
#include "language_rom.h" // Port_GameTextString
#include "mod_cups.h"

#define ROW_SIZE 0x98
#define MON_SIZE 24
#define PICTURE_BYTES 0x2008
#define PICTURE_HEADER 8
#define PICTURE_W 64
#define TEXT_TRAINER_LINES 0x4C
#define TEXT_CLASSES 41       // trainer classes (castle list, Battle Debug picker, ...)
#define TEXT_PANEL_CLASSES 72 // trainer classes on battle prep's panels (fragment20 func_826053A4/func_82605908: above the
                              // trainer's name); entry 199 is an empty string in the ROM, so Earl's panel had no title
#define TRAINER_LINE_COUNT 40

#define CLASS_POKEMON_TRAINER 42 // text file 41 entry 41: POKéMON TRAINER (CAL's class in tables 5/6)
#define CLASS_HEADMASTER 200     // text file 41 entry 199 (new): HEADMASTER, PORT_EARL_CLASS (the game's TEACHER is
                                 // feminine in some languages: MAESTRA on the Spanish ROM)
#define NAME_CAL 17              // text file 42 entry 16: CAL (as tables 5/6)
#define NAME_EARL 200            // text file 42 entry 199 (new)
#define GROUP_CAL 0              // text file 0x4C: CAL's Free Battle lines, picture 20
#define GROUP_EARL 0xFF          // text file 0x4C + 0xFF = 331 (new)
#define EARL_PICTURE 67          // trainer picture archive: one past its 67 files (new)
// Row byte 2 = the trainer's COM AI profile: battle prep copies the row's first 4 bytes to the battle record (+0x498,
// BattleSetup_SetSideComHeader) and fragment79 loads profile n's 0x44 bytes from ROM D_15833A0 + (n - 1) * 0x44 (BattleCom_LoadTrainerProfile):
// a flags word, then weights the move-choice scoring multiplies in (BattlePlan_* in fragment79_3BFC40.c; 128 =
// neutral, e.g. +12 sleep, +16 paralysis, +22 Curse, +46 Baton Pass). Ids past the game's own read whatever follows
// the table. CAL keeps his own Battle Now!/Free Battle profile (2, the one of his rows in tables 5/6 whose weights are
// all neutral). EARL uses Red's round 2 profile (175) in both rounds: every move weight neutral. Red's round 1
// profile (29) weighs every status and set-up effect down to 90, which would fight Earl's Spore / Spikes / Baton Pass
// sets; the Elite Four's carry their gimmicks (Karen: paralysis, rampage, item theft; Koga: offsets 29 and 45).
#define AI_CAL_R1 2
#define AI_CAL_R2 2
#define AI_EARL_R1 175
#define AI_EARL_R2 175

// Stages (BattleSetup_GetStageForRoom's numbering, which D_831038E0 maps to the Free Battle stage list): 28 FREE BATTLE, 27 CLASSROOM.
#define STAGE_FREE_BATTLE 28
#define STAGE_CLASSROOM 27

// Earl's art: texture archive (ROM archive 1) file 156, image 2 (180 x 107 RGBA5551, Earl from the waist up, as the
// Academy's lesson screens show him). The square around his head and shoulders is scaled into the picture's inside.
#define EARL_TEXTURE_FILE 156
#define EARL_TEXTURE_IMAGE 2
#define EARL_CROP_X 52
#define EARL_CROP_Y 0
#define EARL_CROP_SIZE 90
// The frame: every trainer picture carries the same 3-pixel gray frame; it is taken from Red's (file 49, which has
// one expression) and only the inside (58 x 58 at 3, 3) is replaced.
#define FRAME_PICTURE 49
#define FRAME_INSET 3
#define INSIDE (PICTURE_W - 2 * FRAME_INSET)

extern void* BinArchive_Open(void* romStart, void* romEnd, s32 mode, s32 noCache);
extern void* BinArchive_GetFile(void* archive, s32 file_number);
extern u8* ResourceManager_LoadTrainerImage(u8* destination, s32 id, s32 index);

// ---- the teams ----

// Species = National Dex number; items = text file 8 entry + 1; moves = Gen 2 move id (text file 6 entry + 1).
enum {
    SP_ZAPDOS = 145, SP_SNORLAX = 143, SP_CLOYSTER = 91, SP_EXEGGUTOR = 103, SP_STEELIX = 208, SP_VAPOREON = 134,
    SP_SMEARGLE = 235, SP_SCIZOR = 212, SP_MAROWAK = 105, SP_JOLTEON = 135, SP_MACHAMP = 68,
    SP_MAREEP = 179, SP_CYNDAQUIL = 155, SP_CHIKORITA = 152, SP_LARVITAR = 246, SP_TEDDIURSA = 216,
    SP_REMORAID = 223, SP_AMPHAROS = 181, SP_DONPHAN = 232, SP_MILTANK = 241, SP_SKARMORY = 227, SP_HOUNDOOM = 229,
    SP_OCTILLERY = 224,
};
enum {
    IT_BRIGHT_POWDER = 3, IT_QUICK_CLAW = 73, IT_SOFT_SAND = 76, IT_PRZ_CURE_BERRY = 78, IT_BURNT_BERRY = 79,
    IT_ICE_BERRY = 80, IT_KINGS_ROCK = 82, IT_BITTER_BERRY = 83, IT_MINT_BERRY = 84, IT_MYSTIC_WATER = 95,
    IT_BLACKGLASSES = 102, IT_PINK_BOW = 104, IT_MAGNET = 108, IT_MIRACLEBERRY = 109, IT_THICK_CLUB = 118,
    IT_BERRY_JUICE = 139, IT_METAL_COAT = 143, IT_LEFTOVERS = 146, IT_GOLD_BERRY = 174,
};
enum {
    MV_FIRE_PUNCH = 7, MV_SWORDS_DANCE = 14, MV_CUT = 15, MV_FLY = 19, MV_STOMP = 23, MV_SAND_ATTACK = 28,
    MV_TACKLE = 33, MV_DOUBLE_EDGE = 38, MV_LEER = 43, MV_BITE = 44, MV_ROAR = 46, MV_FLAMETHROWER = 53, MV_SURF = 57,
    MV_ICE_BEAM = 58, MV_PSYBEAM = 60, MV_BUBBLEBEAM = 61, MV_AURORA_BEAM = 62, MV_HYPER_BEAM = 63, MV_GROWTH = 74,
    MV_SLEEP_POWDER = 79, MV_THUNDER = 87, MV_EARTHQUAKE = 89, MV_TOXIC = 92, MV_PSYCHIC = 94, MV_MEDITATE = 96,
    MV_AGILITY = 97, MV_SMOKESCREEN = 108, MV_DEFENSE_CURL = 111, MV_REFLECT = 115, MV_SMOG = 123,
    MV_FIRE_BLAST = 126, MV_SWIFT = 129, MV_SPORE = 147, MV_FLASH = 148, MV_EXPLOSION = 153, MV_REST = 156,
    MV_ROCK_SLIDE = 157, MV_SLASH = 163, MV_THIEF = 168, MV_FLAME_WHEEL = 172, MV_CURSE = 174, MV_FLAIL = 175,
    MV_COTTON_SPORE = 178, MV_PROTECT = 182, MV_BELLY_DRUM = 187, MV_MUD_SLAP = 189, MV_OCTAZOOKA = 190,
    MV_SPIKES = 191, MV_SANDSTORM = 201, MV_GIGA_DRAIN = 202, MV_ROLLOUT = 205, MV_STEEL_WING = 211,
    MV_SLEEP_TALK = 214, MV_BATON_PASS = 226, MV_RAPID_SPIN = 229, MV_IRON_TAIL = 231, MV_HIDDEN_POWER = 237,
    MV_CROSS_CHOP = 238, MV_RAIN_DANCE = 240,
};

typedef struct ExtraMon {
    u8 species;
    u8 item;
    u8 moves[4];
    u16 dvs; // Atk Def Spe Spc nibbles, as the row stores them
} ExtraMon;

typedef struct ExtraTrainer {
    u8 klass, name, group;
    u8 ai[2];       // round 1, round 2
    u16 statExp[2]; // round 1, round 2
    ExtraMon team[2][6];
} ExtraTrainer;

#define DV(atk, def, spe, spc) (u16)(((atk) << 12) | ((def) << 8) | ((spe) << 4) | (spc))
#define CAL_R1 DV(7, 5, 5, 5)
#define CAL_R1_LOW_ATK DV(1, 5, 5, 5) // 87.5% male species: Atk <= 1 is female
#define CAL_R2 DV(7, 10, 9, 10)
#define MAX_DV DV(15, 15, 15, 15)
#define EARL_R1 DV(11, 10, 10, 11)
#define EARL_R1_HP_BUG DV(13, 9, 10, 11)

static const ExtraTrainer kTrainers[GLC_EXTRA_COUNT] = {
    [GLC_EXTRA_CAL] = {
        CLASS_POKEMON_TRAINER, NAME_CAL, GROUP_CAL, { AI_CAL_R1, AI_CAL_R2 }, { 33280, 46080 },
        { {
              { SP_MAREEP, IT_PRZ_CURE_BERRY, { MV_THUNDER, MV_IRON_TAIL, MV_SWIFT, MV_FLASH }, CAL_R1 },
              { SP_CYNDAQUIL, IT_MINT_BERRY, { MV_FLAME_WHEEL, MV_CUT, MV_ROLLOUT, MV_SMOKESCREEN }, CAL_R1_LOW_ATK },
              { SP_CHIKORITA, IT_ICE_BERRY, { MV_GIGA_DRAIN, MV_TACKLE, MV_MUD_SLAP, MV_REFLECT }, CAL_R1_LOW_ATK },
              { SP_LARVITAR, IT_BERRY_JUICE, { MV_EARTHQUAKE, MV_BITE, MV_SANDSTORM, MV_LEER }, CAL_R1 },
              { SP_TEDDIURSA, IT_BITTER_BERRY, { MV_SLASH, MV_ROLLOUT, MV_DEFENSE_CURL, MV_LEER }, CAL_R1 },
              { SP_REMORAID, IT_BURNT_BERRY, { MV_BUBBLEBEAM, MV_PSYBEAM, MV_THIEF, MV_DEFENSE_CURL }, CAL_R1 },
          },
          {
              { SP_AMPHAROS, IT_MAGNET, { MV_THUNDER, MV_IRON_TAIL, MV_COTTON_SPORE, MV_RAIN_DANCE }, CAL_R2 },
              { SP_DONPHAN, IT_SOFT_SAND, { MV_EARTHQUAKE, MV_RAPID_SPIN, MV_FLAIL, MV_CURSE }, CAL_R2 },
              { SP_MILTANK, IT_PINK_BOW, { MV_STOMP, MV_FIRE_PUNCH, MV_ROLLOUT, MV_DEFENSE_CURL }, CAL_R2 },
              { SP_SKARMORY, IT_METAL_COAT, { MV_STEEL_WING, MV_FLY, MV_SWIFT, MV_SAND_ATTACK }, CAL_R2 },
              { SP_HOUNDOOM, IT_BLACKGLASSES, { MV_FLAMETHROWER, MV_BITE, MV_SMOG, MV_ROAR }, CAL_R2 },
              { SP_OCTILLERY, IT_MYSTIC_WATER, { MV_OCTAZOOKA, MV_AURORA_BEAM, MV_PSYBEAM, MV_HYPER_BEAM }, CAL_R2 },
          } },
    },
    [GLC_EXTRA_EARL] = {
        CLASS_HEADMASTER, NAME_EARL, GROUP_EARL, { AI_EARL_R1, AI_EARL_R2 }, { 33280, 46080 },
        { {
              { SP_SMEARGLE, IT_QUICK_CLAW, { MV_SPORE, MV_AGILITY, MV_BATON_PASS, MV_SPIKES }, EARL_R1 },
              { SP_SCIZOR, IT_PRZ_CURE_BERRY, { MV_HIDDEN_POWER, MV_AGILITY, MV_BATON_PASS, MV_SWORDS_DANCE }, EARL_R1_HP_BUG },
              { SP_SNORLAX, IT_LEFTOVERS, { MV_DOUBLE_EDGE, MV_EARTHQUAKE, MV_BELLY_DRUM, MV_PROTECT }, EARL_R1 },
              { SP_MAROWAK, IT_THICK_CLUB, { MV_EARTHQUAKE, MV_ROCK_SLIDE, MV_FIRE_BLAST, MV_HIDDEN_POWER }, EARL_R1_HP_BUG },
              // Hidden Power Water: Atk 10 Def 9
              { SP_JOLTEON, IT_GOLD_BERRY, { MV_AGILITY, MV_THUNDER, MV_HIDDEN_POWER, MV_BATON_PASS }, DV(10, 9, 10, 11) },
              { SP_MACHAMP, IT_MIRACLEBERRY, { MV_CROSS_CHOP, MV_ROCK_SLIDE, MV_MEDITATE, MV_HIDDEN_POWER }, EARL_R1_HP_BUG },
          },
          {
              // IVs 22 Atk / 26 Def: Hidden Power Ice
              { SP_ZAPDOS, IT_KINGS_ROCK, { MV_THUNDER, MV_HIDDEN_POWER, MV_SLEEP_TALK, MV_REST }, DV(11, 13, 15, 15) },
              { SP_SNORLAX, IT_LEFTOVERS, { MV_DOUBLE_EDGE, MV_EARTHQUAKE, MV_CURSE, MV_REST }, MAX_DV },
              { SP_CLOYSTER, IT_MIRACLEBERRY, { MV_SURF, MV_ICE_BEAM, MV_TOXIC, MV_EXPLOSION }, MAX_DV },
              { SP_EXEGGUTOR, IT_BRIGHT_POWDER, { MV_SLEEP_POWDER, MV_PSYCHIC, MV_GIGA_DRAIN, MV_EXPLOSION }, MAX_DV },
              { SP_STEELIX, IT_GOLD_BERRY, { MV_EARTHQUAKE, MV_CURSE, MV_ROAR, MV_EXPLOSION }, MAX_DV },
              // IVs 2 Atk
              { SP_VAPOREON, IT_MYSTIC_WATER, { MV_SURF, MV_GROWTH, MV_SLEEP_TALK, MV_REST }, DV(1, 15, 15, 15) },
          } },
    },
};

static void PutBE16(u8* p, u16 v) {
    p[0] = v >> 8;
    p[1] = v & 0xFF;
}

void Port_GlcExtra_WriteRow(s32 trainer, s32 round2, u8* row) {
    const ExtraTrainer* t;
    s32 i, j;
    if (trainer < 0 || trainer >= GLC_EXTRA_COUNT || row == NULL) {
        return;
    }
    t = &kTrainers[trainer];
    round2 = round2 != 0;
    memset(row, 0, ROW_SIZE);
    row[0] = t->klass;
    row[1] = t->name;
    row[2] = t->ai[round2];
    row[3] = t->group;
    row[4] = 6;
    for (i = 0; i < 6; i++) {
        const ExtraMon* src = &t->team[round2][i];
        u8* m = row + 8 + i * MON_SIZE;
        m[0] = 50;
        m[1] = src->species;
        m[2] = src->item;
        for (j = 0; j < 4; j++) {
            m[4 + j] = src->moves[j];
        }
        m[9] = 128; // happiness, as the castle's rows
        for (j = 0; j < 5; j++) {
            PutBE16(m + 10 + j * 2, t->statExp[round2]);
        }
        PutBE16(m + 20, src->dvs);
    }
}

s32 Port_GlcExtra_Stage(s32 trainer) {
    return trainer == GLC_EXTRA_CAL ? STAGE_FREE_BATTLE : STAGE_CLASSROOM;
}

// The announcer's opening lines (Announcer_PlayBattleOpening, 290C0.c) follow the battle's music category (D_80090B94, set by
// Audio_SetModeBlocking(8, category, request)): CAL's FREE BATTLE music (category 17, custom rules) opens with "This
// free battle is about to get under way" (sound 0x310C) and "...rules that have been created by the competitors"
// (0x3114), as if the castle's rules could be edited. bike (Dec 12) picked "A battle involving the hopeful gems of
// tomorrow has just started" (0x3115, the opening of category 16) then the PRIME CUP's rules line (0x3113) for him.
// Set for each castle / Battle Debug battle; Announcer_PlayBattleOpening takes it once.
static s32 sCalOpening;

void Port_GlcExtra_AnnouncerRules(s32 stage) {
    sCalOpening = stage == STAGE_FREE_BATTLE;
}

s32 Port_GlcExtra_TakeCalOpening(void) {
    s32 cal = sCalOpening;
    sCalOpening = 0;
    return cal;
}

// ---- test aid ----

static s32 sTest = -2;

static s32 TestTrainer(void) {
    if (sTest == -2) {
        const char* v = getenv("PORT_GLC_EXTRA_TRAINER");
        sTest = -1;
        if (v != NULL && strcmp(v, "cal") == 0) {
            sTest = GLC_EXTRA_CAL;
        } else if (v != NULL && strcmp(v, "earl") == 0) {
            sTest = GLC_EXTRA_EARL;
        }
    }
    return sTest;
}

#define TEST_TABLE_R1 13 // Violet Gym: row 0 Bird Keeper Matt, row 1 Falkner
#define TEST_TABLE_R2 40
#define CASTLE_GYM_VIOLET 5

void Port_GlcExtra_TestPatchTable(u8* table, s32 file) {
    s32 trainer = TestTrainer();
    if (trainer < 0 || table == NULL || (file != TEST_TABLE_R1 && file != TEST_TABLE_R2) || table[0] == 0) {
        return;
    }
    Port_GlcExtra_WriteRow(trainer, file == TEST_TABLE_R2, table + 4);
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] glc extra trainers: test: table %d row 0 is now %s\n", file,
                trainer == GLC_EXTRA_CAL ? "CAL" : "EARL");
    }
}

s32 Port_GlcExtra_TestStage(s32 stage, s32 gym, s32 battle) {
    s32 trainer = TestTrainer();
    if (trainer < 0 || gym != CASTLE_GYM_VIOLET || battle != 0) {
        return stage;
    }
    return Port_GlcExtra_Stage(trainer);
}

// ---- text ----

// A trainer's text file has 40 entries in fixed roles (found in fragment20 / fragment79):
// - 0-2 the greeting before the battle (one of the three at random, D_82615348); 39 the face tag alone (the trainers
//   already beaten in the room);
// - 3 the first send-out (Battle_QueueSwitchInHpMessage at the battle's start), 4-7 later send-outs by the foe's HP
//   left (>= 70%, >= 40%, >= 10%, less); #26 = the Pokémon;
// - 8-11 calling a Pokémon back by the share of the foe's HP it took (none, < 30%, < 70%, more), 20 calling back a
//   fainted one, 19 the foe's last Pokémon fainting (Battle_QueueHpLossFeedback);
// - 12-18 the engine's default reactions (BattleDialogue_RegisterDefaultEntries: comment code 1 its Pokémon knocked out from full HP, 2 it
//   knocked one out, 3 it landed a critical hit (A critical hit! is message 41), 4 it took one, 5 its Pokémon got a
//   status / 6 it inflicted one (param = the status: 1 sleep, 2-3 poison, 4 burn, 5 freeze, 6 paralysis, 7 flinch,
//   9 confusion, ...), 7 trapping damage);
// - 21-24 the trainer's own remarks, each led by a trigger tag (<WAZA,move,mode> = code 8, the move used; <MAHI,mode>
//   etc. = code 6 with a status; mode 1 always, 2 once, 3 the first time then 1 in 2, 4 1 in 2), collected by
//   BattleDialogue_CollectEntriesForSide;
// - 25-27 after the match when the trainer won, 28-30 when the player won (one of three at random), 31 a draw, 32 the
//   player gave up; 33-38 the six Pokémon's nicknames (empty = the species name).
//
// EARL's lines are bike's (Dec 12). Some of his moments are not the game's slots: his engine hooks
// (fragment79, Port_GlcExtra_*Comment*) give them free entries of his own file:
// - 3: by the save's Academy progress (record 0x13: Save_GetAcademySectionClearFlag(class) = the class's medal: 0 TRAINER, 2 ELITE FOUR);
// - 4-7: only right after he called a Pokémon back himself (or BATON PASS), not after a faint;
// - 14 / 15 his critical hits landed / taken (codes 3 / 4); 16 a status from a move of the Pokémon's own type
//   (code 5, checked in Port_GlcExtra_CommentCondition); 21 EXPLOSION, 22 BATON PASS (code 8);
// - 23 his EXPLOSION into a ROCK, GHOST or STEEL type; 24 a move his Pokémon is immune to;
// - 32 (the player gave up): one of two lines, alternating by battle.
// Entries without a line ("") make no remark at all (Port_GlcExtra_CommentAllowed).
#define EARL_FACE "<FACE,67,0>"
#define EARL_SILENT EARL_FACE "........."
#define EARL_LINE_TEMPO_LOST 23
#define EARL_LINE_IMMUNE 24

extern u8 Save_GetAcademySectionClearFlag(s32 academyClass); // 517E0.c: the class's medal (save record 0x13 + 0x3F + class)

// The lines are in translation/port.csv (PORT_EARL_*), in every language: Port_GameTextString gives the current text
// language's. Tags the game reads (<WAZA,...>) stay here, ahead of the line.
static const char* const sEarlLineIds[33] = {
    [0] = "PORT_EARL_GREETING",
    [1] = "PORT_EARL_GREETING_RESEARCH",
    [2] = "PORT_EARL_GREETING",
    // [3] by the Academy progress (EarlFirstSendOut)
    [4] = "PORT_EARL_SEND_OUT",
    [5] = "PORT_EARL_SEND_OUT",
    [6] = "PORT_EARL_SEND_OUT",
    [7] = "PORT_EARL_SEND_OUT",
    [8] = "PORT_EARL_CALL_BACK",
    [9] = "PORT_EARL_CALL_BACK",
    [10] = "PORT_EARL_CALL_BACK",
    [11] = "PORT_EARL_CALL_BACK",
    [14] = "PORT_EARL_CRIT_LANDED",
    [15] = "PORT_EARL_CRIT_TAKEN",
    [16] = "PORT_EARL_LESSON",
    [21] = "PORT_EARL_TEMPO_GAINED",
    [22] = "PORT_EARL_SCHOOL_BOARD",
    [EARL_LINE_TEMPO_LOST] = "PORT_EARL_TEMPO_LOST",
    [EARL_LINE_IMMUNE] = "PORT_EARL_TYPE_CHART",
    [25] = "PORT_EARL_WON_THEORY",
    [26] = "PORT_EARL_WON_SEE_ME",
    [27] = "PORT_EARL_WON_SLOPPY",
    [28] = "PORT_EARL_LOST_EARNED",
    [29] = "PORT_EARL_LOST_FLYING_COLORS",
    [30] = "PORT_EARL_LOST_TEACH",
    [20] = "PORT_EARL_FAINTED",
    [31] = "PORT_EARL_DRAW",
    // [32] the player gave up: one of two (EarlForfeit)
};

// The game's tag before a line (the move that triggers it, code 8), "" for none
static const char* EarlLineTag(s32 entry) {
    switch (entry) {
    case 21:
        return "<WAZA,153,1>"; // EXPLOSION, every time
    case 22:
        return "<WAZA,226,3>"; // BATON PASS: the first time, then half the time
    default:
        return "";
    }
}

static const char* EarlFirstSendOut(void) {
    if (Save_GetAcademySectionClearFlag(2)) {
        return "PORT_EARL_FIRST_STAR_STUDENT";
    }
    if (Save_GetAcademySectionClearFlag(0)) {
        return "PORT_EARL_FIRST_DROPOUT";
    }
    return "PORT_EARL_FIRST_STREET_SMARTS";
}

// Battles started against Earl (his first send-out line is fetched once per battle): picks the forfeit line, so the
// battle-prep screen's measuring and drawing of entry 32 read the same one.
static u32 sEarlBattles;

static const char* EarlForfeit(void) {
    return (sEarlBattles & 1) ? "PORT_EARL_FORFEIT" : "PORT_EARL_FORFEIT_LUCK";
}

// The id of the entry's line, NULL when Earl has none
static const char* EarlLineId(s32 entry) {
    if (entry == 3) {
        return EarlFirstSendOut();
    }
    if (entry == 32) {
        return EarlForfeit();
    }
    if (entry < 0 || entry >= 33) {
        return NULL;
    }
    return sEarlLineIds[entry];
}

// The line itself (without the face tag), "" when Earl has none.
static const char* EarlLine(s32 entry) {
    const char* id = EarlLineId(entry);
    return id != NULL ? Port_GameTextString(id) : "";
}

static char sEarlText[33][320]; // one per entry: callers keep the pointer (battle prep draws it later)

const char* Port_GlcExtra_Text(s32 file, s32 entry) {
    const char* cup = Port_ModCup_Text(file, entry); // a custom cup's trainers
    if (cup != NULL) {
        return cup;
    }
    if ((file == TEXT_CLASSES || file == TEXT_PANEL_CLASSES) && entry == CLASS_HEADMASTER - 1) {
        return Port_GameTextString("PORT_EARL_CLASS");
    }
    if (file == 42 && entry == NAME_EARL - 1) {
        return "EARL";
    }
    if (file == TEXT_TRAINER_LINES + GROUP_EARL && entry >= 0 && entry < TRAINER_LINE_COUNT) {
        if (entry < 33) {
            const char* line = EarlLine(entry);
            if (line[0] == '\0') {
                // Before and after the match a panel always shows: keep Red's silence there.
                return EARL_SILENT;
            }
            snprintf(sEarlText[entry], sizeof(sEarlText[entry]), EARL_FACE "%s%s", EarlLineTag(entry), line);
            return sEarlText[entry];
        }
        return entry < 39 ? "" : EARL_FACE;
    }
    return NULL;
}

s32 Port_GlcExtra_TextCount(s32 file) {
    return file == TEXT_TRAINER_LINES + GROUP_EARL ? TRAINER_LINE_COUNT : Port_ModCup_TextCount(file);
}

// ---- Earl's battle remarks (hooks in fragment79) ----

static u8 sCalledBack[2]; // the side's last Pokémon left the field by its trainer's choice

s32 Port_GlcExtra_IsEarl(s32 group) {
    return group == GROUP_EARL;
}

void Port_GlcExtra_NoteReturn(s32 side, s32 voluntary) {
    if (side >= 0 && side < 2) {
        sCalledBack[side] = voluntary != 0;
    }
}

s32 Port_GlcExtra_CommentAllowed(s32 side, s32 group, s32 entry) {
    s32 calledBack;
    if (Port_ModCup_Silent(group, entry)) {
        return 0;
    }
    if (group != GROUP_EARL || side < 0 || side >= 2) {
        return 1;
    }
    calledBack = sCalledBack[side];
    if (entry == 3) {
        sEarlBattles++;
    }
    if (entry >= 3 && entry <= 7) {
        sCalledBack[side] = 0; // a send-out uses up the call-back
        if (entry >= 4 && !calledBack) {
            return 0;
        }
    }
    return EarlLine(entry)[0] != '\0';
}

s32 Port_GlcExtra_CommentCondition(s32 group, s32 code, s32 param, s32 moveType, s32 type1, s32 type2) {
    if (group != GROUP_EARL || code != 5) {
        return 1;
    }
    // Statused by a move of its own type (Body Slam paralyzing Snorlax: Gen 1 did not allow it).
    return param >= 1 && param <= 6 && moveType != 0xFF && (moveType == type1 || moveType == type2);
}

#define MOVE_EXPLOSION 153
#define TYPE_ROCK 5
#define TYPE_GHOST 8
#define TYPE_STEEL 9

s32 Port_GlcExtra_HitComment(s32 attackerGroup, s32 defenderGroup, s32 move, s32 type1, s32 type2, s32 immune,
                             s32* attackerSpeaks) {
    if (attackerGroup == GROUP_EARL && move == MOVE_EXPLOSION &&
        (type1 == TYPE_ROCK || type1 == TYPE_GHOST || type1 == TYPE_STEEL || type2 == TYPE_ROCK ||
         type2 == TYPE_GHOST || type2 == TYPE_STEEL)) {
        *attackerSpeaks = 1;
        return EARL_LINE_TEMPO_LOST;
    }
    if (immune && defenderGroup == GROUP_EARL) {
        *attackerSpeaks = 0;
        return EARL_LINE_IMMUNE;
    }
    return -1;
}

// ---- the picture ----

static u8 sPicture[PICTURE_BYTES];
static s32 sPictureState; // 0 not built, 1 built, -1 failed

// Pixel (x, y) of a 64-wide RGBA5551 picture/texture as the ROM stores it: odd rows have their 32-bit words swapped
// in 64-bit pairs (LoadBlock order), so pixel x of an odd row sits at x ^ 2.
static u8* Pixel(u8* pixels, s32 w, s32 x, s32 y) {
    return pixels + ((y * w) + ((y & 1) ? (x ^ 2) : x)) * 2;
}

static s32 BuildPicture(void) {
    void* archive;
    u8* file;
    u8* frame;
    u8* src;
    u8* inside;
    s32 count, off, w, h, x, y;

    frame = ResourceManager_LoadTrainerImage(NULL, FRAME_PICTURE, 0);
    if (frame == NULL) {
        return 0;
    }
    memcpy(sPicture, frame, PICTURE_BYTES);
    main_pool_try_free(frame);

    archive = BinArchive_Open((void*)(uintptr_t)RomTable_GetArchiveAddress(1), 0, 1, 0);
    if (archive == NULL) {
        return 0;
    }
    file = BinArchive_GetFile(archive, EARL_TEXTURE_FILE);
    if (file == NULL) {
        main_pool_try_free(archive);
        return 0;
    }
    count = (file[0] << 24) | (file[1] << 16) | (file[2] << 8) | file[3];
    if (count <= EARL_TEXTURE_IMAGE) {
        main_pool_try_free(file);
        main_pool_try_free(archive);
        return 0;
    }
    src = file + 4 + EARL_TEXTURE_IMAGE * 4;
    off = ((src[1] << 16) | (src[2] << 8) | src[3]) & 0xFFFFF;
    w = (file[off - 8] << 8) | file[off - 7];
    h = (file[off - 6] << 8) | file[off - 5];
    src = file + off;
    inside = sPicture + PICTURE_HEADER;
    // box filter: each inside pixel averages the source pixels it covers; transparent source pixels show black
    for (y = 0; y < INSIDE; y++) {
        for (x = 0; x < INSIDE; x++) {
            s32 x0 = EARL_CROP_X + x * EARL_CROP_SIZE / INSIDE, x1 = EARL_CROP_X + (x + 1) * EARL_CROP_SIZE / INSIDE;
            s32 y0 = EARL_CROP_Y + y * EARL_CROP_SIZE / INSIDE, y1 = EARL_CROP_Y + (y + 1) * EARL_CROP_SIZE / INSIDE;
            s32 r = 0, g = 0, b = 0, n = 0, sx, sy;
            u16 v;
            u8* out;
            for (sy = y0; sy < y1 && sy < h; sy++) {
                for (sx = x0; sx < x1 && sx < w; sx++) {
                    u8* p = Pixel(src, w, sx, sy);
                    u16 c = (p[0] << 8) | p[1];
                    if (c & 1) {
                        r += (c >> 11) & 0x1F;
                        g += (c >> 6) & 0x1F;
                        b += (c >> 1) & 0x1F;
                    }
                    n++;
                }
            }
            if (n == 0) {
                n = 1;
            }
            v = (u16)(((r / n) << 11) | ((g / n) << 6) | ((b / n) << 1) | 1);
            out = Pixel(inside, PICTURE_W, x + FRAME_INSET, y + FRAME_INSET);
            out[0] = v >> 8;
            out[1] = v & 0xFF;
        }
    }
    main_pool_try_free(file);
    main_pool_try_free(archive);
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] glc extra trainers: EARL picture built from texture %d/%d (%dx%d)\n", EARL_TEXTURE_FILE,
                EARL_TEXTURE_IMAGE, w, h);
    }
    return 1;
}

// ResourceManager_LoadTrainerImage: picture `id`, expression `index` if it is one of ours (copied to `destination`, or a new pool block
// when NULL; *handled set); untouched otherwise.
u8* Port_GlcExtra_Picture(u8* destination, s32 id, s32 index, s32* handled) {
    *handled = 0;
    if (id != EARL_PICTURE) {
        return Port_ModCup_Picture(destination, id, index, handled);
    }
    *handled = 1;
    (void)index; // one expression for now
    if (sPictureState == 0) {
        sPictureState = BuildPicture() ? 1 : -1;
    }
    if (sPictureState < 0) {
        return NULL;
    }
    if (destination == NULL) {
        destination = main_pool_alloc(PICTURE_BYTES, 0);
    }
    if (destination != NULL) {
        memcpy(destination, sPicture, PICTURE_BYTES);
    }
    return destination;
}
