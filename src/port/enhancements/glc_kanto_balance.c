// Kanto Cup difficulty, "Balanced" (hippodrome-utils docs/specs/CONTINUES_IN_GLC.md, "Kanto Cup Difficulty"): only
// in the castle's Cup format, only for the 4th Cup (the Kanto Gym Leaders). glc_cups.c builds the cup's battle-prep
// rows from the game's own and hands each Kanto row here.
// - Round 1: every leader but Blue fields only Pokémon of their speciality type. The off-type ones are replaced in
//   their slot by one from the leader's anime / manga / game appearances (the spec's table); the newcomer keeps the
//   slot's held item (item clause permitting), PP Ups, happiness and Attack DV.
// - Round 2: every leader but Blue fields their Raw round 1 team, newcomers left out (the row keeps its round 2 header:
//   class, name, COM AI profile, text group); Blue keeps his round 2 team.
// - Both rounds, all eight: Stat Exp. and DVs at Elite Four level, Lance's values (battle-prep tables 23 / 50):
//   round 1 30720 (33280 for the first Pokémon), DVs Def 5 Spe 4 Spc 5; round 2 46080, DVs Def 10 Spe 9 Spc 10.
//   The Attack DV stays each Pokémon's own (it sets gender and Hidden Power).
// Red (the 5th Cup) is untouched. Every newcomer's moveset passes the game's legality check (func_800643CC, checked
// with the Python copy of it), so no leader's name turns pink.
#include <stdio.h>
#include <string.h>

#include "global.h"

#include "enhancements/enhancements.h"

#define ROW_SIZE 0x98
#define ROW_HEADER 8
#define MON_SIZE 24
#define CASTLE_TABLE_R1(node) (12 + (node)) // func_8006A73C: gym 5 (node 1) -> 13 ... gym 24 (node 20) -> 32
#define NODE_SURGE 12
#define LEADER_BLUE 7
#define LEADER_COUNT 8

extern void* func_80004B4C(void* archive, s32 file_number);

enum {
    // Gold/Silver ids (text archive file 0 for species, file 6 for moves, file 8 for items: id = index + 1)
    SP_VENOMOTH = 49, SP_VILEPLUME = 45, SP_ARCANINE = 59, SP_KADABRA = 64,
    SP_VICTREEBEL = 71, SP_MUK = 89, SP_RHYDON = 112, SP_SEAKING = 119, SP_MAGMAR = 126, SP_LAPRAS = 131,
    SP_ESPEON = 196, SP_SUDOWOODO = 185, SP_PIKACHU = 25,
    MV_ICE_BEAM = 58, MV_THUNDERPUNCH = 9, MV_SWORDS_DANCE = 14, MV_STOMP = 23, MV_HORN_ATTACK = 30,
    MV_BODY_SLAM = 34, MV_BITE = 44, MV_SUPERSONIC = 48, MV_ACID = 51, MV_FLAMETHROWER = 53, MV_SURF = 57,
    MV_PSYBEAM = 60, MV_LOW_KICK = 67, MV_RAZOR_LEAF = 75, MV_STUN_SPORE = 78, MV_SLEEP_POWDER = 79,
    MV_PETAL_DANCE = 80, MV_THUNDERBOLT = 85, MV_THUNDER_WAVE = 86, MV_ROCK_THROW = 88, MV_EARTHQUAKE = 89,
    MV_TOXIC = 92, MV_PSYCHIC = 94, MV_AGILITY = 97, MV_QUICK_ATTACK = 98, MV_MIMIC = 102, MV_RECOVER = 105,
    MV_CONFUSE_RAY = 109, MV_REFLECT = 115, MV_SELFDESTRUCT = 120, MV_FIRE_BLAST = 126, MV_WATERFALL = 127,
    MV_SWIFT = 129, MV_ROCK_SLIDE = 157, MV_FIRE_PUNCH = 7, MV_SLUDGE_BOMB = 188, MV_ATTRACT = 213,
    MV_MOONLIGHT = 236, MV_RAIN_DANCE = 240, MV_SUNNY_DAY = 241, MV_CRUNCH = 242, MV_EXTREMESPEED = 245,
    IT_QUICK_CLAW = 73, IT_PRZ_CURE_BERRY = 78, IT_BITTER_BERRY = 83, IT_MINT_BERRY = 84, IT_MIRACLEBERRY = 109,
    IT_FOCUS_BAND = 119, IT_SCOPE_LENS = 140, IT_LIGHT_BALL = 163,
};

typedef struct Newcomer {
    s8 slot; // -1: end
    u8 species, item;
    u8 moves[4];
} Newcomer;

// Per leader (Surge, Sabrina, Misty, Erika, Janine, Brock, Blaine; Blue has none), round 1 only, in its rows' slot order.
// The replaced Pokémon and where each newcomer comes from are listed in the spec.
static const Newcomer kNewcomers[LEADER_COUNT - 1][3] = {
    { // Lt. Surge: Porygon -> Pikachu (Red/Blue); Light Ball, not Porygon's PRZCureBerry
      { 4, SP_PIKACHU, IT_LIGHT_BALL, { MV_THUNDERBOLT, MV_QUICK_ATTACK, MV_AGILITY, MV_THUNDER_WAVE } },
      { -1 } },
    { // Sabrina: Wigglytuff -> Kadabra (Red/Blue, anime), Furret -> Espeon (Gold/Silver)
      { 3, SP_KADABRA, IT_QUICK_CLAW, { MV_PSYCHIC, MV_THUNDERPUNCH, MV_RECOVER, MV_REFLECT } },
      { 4, SP_ESPEON, IT_MIRACLEBERRY, { MV_PSYCHIC, MV_BITE, MV_SWIFT, MV_QUICK_ATTACK } },
      { -1 } },
    { // Misty: Togetic -> Lapras (Gold/Silver), Sunflora -> Seaking (anime Goldeen)
      { 1, SP_LAPRAS, IT_PRZ_CURE_BERRY, { MV_SURF, MV_ICE_BEAM, MV_BODY_SLAM, MV_RAIN_DANCE } },
      { 3, SP_SEAKING, IT_SCOPE_LENS, { MV_WATERFALL, MV_HORN_ATTACK, MV_AGILITY, MV_RAIN_DANCE } },
      { -1 } },
    { // Erika: Chansey -> Victreebel (Red/Blue, Gold/Silver; Bitter Berry: Lucky Punch is Chansey's), Vaporeon ->
      // Vileplume (Red/Blue)
      { 3, SP_VICTREEBEL, IT_BITTER_BERRY, { MV_RAZOR_LEAF, MV_SLEEP_POWDER, MV_SLUDGE_BOMB, MV_SWORDS_DANCE } },
      { 5, SP_VILEPLUME, IT_SCOPE_LENS, { MV_PETAL_DANCE, MV_ACID, MV_STUN_SPORE, MV_MOONLIGHT } },
      { -1 } },
    { // Janine: Stantler -> Venomoth (Gold/Silver), Gligar -> Muk (Koga's in Red/Blue; her round 2 team)
      { 3, SP_VENOMOTH, IT_SCOPE_LENS, { MV_PSYBEAM, MV_SUPERSONIC, MV_TOXIC, MV_SLUDGE_BOMB } },
      { 4, SP_MUK, IT_PRZ_CURE_BERRY, { MV_SLUDGE_BOMB, MV_ATTRACT, MV_TOXIC, MV_FIRE_PUNCH } },
      { -1 } },
    { // Brock: Pinsir -> Rhydon (Gold/Silver Rhyhorn; his round 2 team), Forretress -> Sudowoodo (anime, DP)
      { 3, SP_RHYDON, IT_FOCUS_BAND, { MV_ROCK_SLIDE, MV_STOMP, MV_HORN_ATTACK, MV_EARTHQUAKE } },
      { 4, SP_SUDOWOODO, IT_MINT_BERRY, { MV_ROCK_THROW, MV_LOW_KICK, MV_MIMIC, MV_SELFDESTRUCT } },
      { -1 } },
    { // Blaine: Parasect -> Magmar (Gold/Silver, anime), Octillery -> Arcanine (Red/Blue)
      { 2, SP_MAGMAR, IT_QUICK_CLAW, { MV_FIRE_BLAST, MV_THUNDERPUNCH, MV_CONFUSE_RAY, MV_SUNNY_DAY } },
      { 4, SP_ARCANINE, IT_FOCUS_BAND, { MV_FLAMETHROWER, MV_CRUNCH, MV_EXTREMESPEED, MV_SUNNY_DAY } },
      { -1 } },
};

static void PutBE16(u8* p, u16 v) {
    p[0] = v >> 8;
    p[1] = v & 0xFF;
}

void Port_GlcKanto_BalanceRow(void* archive, s32 node, s32 round2, u8* row) {
    s32 leader = node - NODE_SURGE;
    s32 i, j, count;
    if (leader < 0 || leader >= LEADER_COUNT || row == NULL || !Port_Enh_GlcKantoBalanced()) {
        return;
    }
    if (leader != LEADER_BLUE) {
        if (round2) {
            // the round 1 team under the round 2 header
            const u8* r1 = func_80004B4C(archive, CASTLE_TABLE_R1(node)); // (the archive keeps it: not ours to free)
            if (r1 != NULL && r1[0] > 0) {
                memcpy(row + ROW_HEADER, r1 + 4 + ROW_HEADER, ROW_SIZE - ROW_HEADER);
                row[4] = r1[4 + 4];
            }
        }
        for (i = 0; !round2 && kNewcomers[leader][i].slot >= 0; i++) {
            const Newcomer* n = &kNewcomers[leader][i];
            u8* m = row + ROW_HEADER + n->slot * MON_SIZE;
            m[1] = n->species;
            m[2] = n->item;
            for (j = 0; j < 4; j++) {
                m[4 + j] = n->moves[j];
            }
        }
    }
    count = row[4] <= 6 ? row[4] : 6;
    for (i = 0; i < count; i++) {
        u8* m = row + ROW_HEADER + i * MON_SIZE;
        u16 statExp = round2 ? 46080 : (i == 0 ? 33280 : 30720);
        u16 dvs = (u16)((m[20] >> 4) << 12) | (round2 ? 0xA9A : 0x545);
        for (j = 0; j < 5; j++) {
            PutBE16(m + 10 + j * 2, statExp);
        }
        PutBE16(m + 20, dvs);
    }
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] glc kanto balanced: node %d round %d ai %d:", node, round2 + 1, row[2]);
        for (i = 0; i < count; i++) {
            const u8* m = row + ROW_HEADER + i * MON_SIZE;
            fprintf(stderr, " %d@%d[%d %d %d %d]sx%d dv%04X", m[1], m[2], m[4], m[5], m[6], m[7], (m[10] << 8) | m[11],
                    (m[20] << 8) | m[21]);
        }
        fprintf(stderr, "\n");
    }
}
