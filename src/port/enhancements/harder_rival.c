// Harder vs Rival (hippodrome-utils docs/specs/game_specific/2/HARDER_VS_RIVAL.md). Compiled with the game code. The
// Rival brings Mewtwo, Ho-Oh and Lugia (one row of the battle-prep table, archive 0xB, with three of its six slots
// used); with the option on (gEnhancements.HarderRival, off by default) the row gets the spec's three more Pokémon
// for the round, so the Rival has a full team of six. The table is a fresh copy for each battle prep
// (func_82600020 loads it with BinArchive_GetFile), so it is patched in place.
//
// Packed party records (24 bytes, read by Pokemon_FromPresetRecord): level, species, held item, -, four moves, PP Ups, happiness,
// five big-endian stat exp words (HP, Attack, Defense, Speed, Special) and the big-endian DVs (Attack, Defense, Speed,
// Special nibbles). The Rival's own Pokémon set the "comparable" values: round 1 Ho-Oh and Lugia have 50000 stat exp
// (65535 Speed), DVs 6/7/7/7; round 2 all three have 65535 stat exp and 15/15/15/15 DVs.
#include <stdio.h>
#include <string.h>

#include "global.h"

#include "enhancements/enhancements.h"

enum {
    // Gold/Silver ids (text archive file 0 for species, file 6 for moves, file 8 for items: id = index + 1)
    SP_GENGAR = 94, SP_MAGNETON = 82, SP_SNORLAX = 143, SP_MEW = 151, SP_TYRANITAR = 248, SP_CELEBI = 251,
    MV_SWORDS_DANCE = 14, MV_BODY_SLAM = 34, MV_SUBMISSION = 66, MV_THUNDERBOLT = 85, MV_THUNDER_WAVE = 86,
    MV_EARTHQUAKE = 89, MV_TOXIC = 92, MV_PSYCHIC = 94, MV_AGILITY = 97, MV_EXPLOSION = 153, MV_REST = 156,
    MV_ROCK_SLIDE = 157, MV_CURSE = 174, MV_GIGA_DRAIN = 202, MV_SLEEP_TALK = 214, MV_SAFEGUARD = 219,
    MV_HIDDEN_POWER = 237, MV_CRUNCH = 242, MV_ANCIENTPOWER = 246, MV_SHADOW_BALL = 247,
    IT_BLACKGLASSES = 102, IT_MAGNET = 108, IT_MIRACLE_SEED = 117, IT_SCOPE_LENS = 140, IT_BERSERK_GENE = 152,
    IT_POLKADOT_BOW = 170,
};

typedef struct RivalMon {
    u8 species, item;
    u8 moves[4];
    u16 dvs; // 0: the round's own
} RivalMon;

// Hidden Power's type comes from the Attack and Defense DVs (4 * (Atk & 3) + (Def & 3)): Magneton's Ice (13) needs
// Atk & 3 = 3 and Def & 3 = 1 (the spec's 26 Defense IV is DV 13); Tyranitar's Bug (5) needs both & 3 = 1 (the spec's
// 26 Attack and Defense IVs are DV 13), so 13/13/15/15: HP DV 15 and Hidden Power at its full 70 power.
static const RivalMon kRound1[3] = {
    { SP_GENGAR, IT_BERSERK_GENE, { MV_EXPLOSION, MV_SUBMISSION, MV_SHADOW_BALL, MV_TOXIC }, 0 },
    { SP_CELEBI, IT_MIRACLE_SEED, { MV_GIGA_DRAIN, MV_PSYCHIC, MV_ANCIENTPOWER, MV_SAFEGUARD }, 0 },
    { SP_MAGNETON, IT_MAGNET, { MV_THUNDERBOLT, MV_THUNDER_WAVE, MV_HIDDEN_POWER, MV_AGILITY }, 0x7D77 },
};
static const RivalMon kRound2[3] = {
    { SP_MEW, IT_SCOPE_LENS, { MV_SWORDS_DANCE, MV_SUBMISSION, MV_EARTHQUAKE, MV_EXPLOSION }, 0 },
    { SP_SNORLAX, IT_POLKADOT_BOW, { MV_SLEEP_TALK, MV_REST, MV_CURSE, MV_BODY_SLAM }, 0 },
    { SP_TYRANITAR, IT_BLACKGLASSES, { MV_HIDDEN_POWER, MV_EARTHQUAKE, MV_CRUNCH, MV_ROCK_SLIDE }, 0xDDFF },
};

#define ROW_SIZE 152
#define ROW_COUNT_OFFSET 4
#define ROW_MONS_OFFSET 8
#define MON_SIZE 24

static void PutBE16(u8* p, u16 v) {
    p[0] = v >> 8;
    p[1] = v & 0xFF;
}

static void Pack(u8* out, const RivalMon* m, s32 round2) {
    static const u16 kStatExp1[5] = { 50000, 50000, 50000, 65535, 50000 }; // Ho-Oh and Lugia, round 1
    s32 i;

    memset(out, 0, MON_SIZE);
    out[0] = 100;
    out[1] = m->species;
    out[2] = m->item;
    for (i = 0; i < 4; i++) {
        out[4 + i] = m->moves[i];
    }
    out[8] = round2 ? 0xFF : 0xFC; // PP Ups (Ho-Oh / Lugia: 0xCC, 0xFC; round 2: 0xFC, 0xFF)
    out[9] = 0x80;                 // (Ho-Oh and Lugia's)
    for (i = 0; i < 5; i++) {
        PutBE16(out + 10 + i * 2, round2 ? 65535 : kStatExp1[i]);
    }
    PutBE16(out + 20, m->dvs != 0 ? m->dvs : round2 ? 0xFFFF : 0x6777);
}

// fragment20 func_82600020, once the battle-prep table is loaded: `mode` is the battle setup's mode word (0x600 vs
// Rival), `round2` its round flag (setup byte 15).
void Port_Enh_HarderRivalPatchTable(u8* table, u16 mode, s32 round2) {
    const RivalMon* add = round2 ? kRound2 : kRound1;
    u8* row;
    s32 count;
    s32 i;

    if (table == NULL || (mode & 0xFF00) != 0x600 || !Port_Enh_HarderRivalEnabled() || table[0] < 1) {
        return;
    }
    row = table + 4; // the Rival's row (index 0)
    count = row[ROW_COUNT_OFFSET];
    if (count != 3) { // not the stock three: leave it
        if (Port_Enh_Log()) {
            fprintf(stderr, "[enh] harder rival: row has %d Pokémon, left alone\n", count);
        }
        return;
    }
    for (i = 0; i < 3; i++) {
        Pack(row + ROW_MONS_OFFSET + (count + i) * MON_SIZE, &add[i], round2);
    }
    row[ROW_COUNT_OFFSET] = 6;
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] harder rival: round %d, added species %d %d %d\n", round2 ? 2 : 1, add[0].species,
                add[1].species, add[2].species);
    }
}
