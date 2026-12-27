// The illegal-move check behind a pink trainer name, with two corrections to the game's tables.
//
// The battle engine marks a trainer's name pink when any of their Pokémon knows a move it cannot learn (fragment79
// Battle_ScanIllegalPartyMoves, which asked Pokemon_IsMoveLegal). That check misses two kinds of legal moves:
// - Gen II PCNY event moves. The game's tables (learnsets with the R/B/Y, Yellow, G/S, Crystal and egg-move flags, the
//   TM/HM bits, Smeargle's Sketch list) predate the Pokémon Center New York distributions (2001-2003), so a Growth
//   Vaporeon (Growth Eevee) or a Lovely Kiss Snorlax is legal on the cartridge but turns the name pink. A move is
//   accepted if the Pokémon or anything it evolves from was distributed with it.
// - Smeargle's Baton Pass. Pokemon_IsSmeargleMoveAllowed lists it as un-Sketchable, but Sketch copies a Baton Pass
//   that fails because its user has nothing to switch to.
// Only the pink-name check uses this: random teams, demo battles and the move previews still ask Pokemon_IsMoveLegal, so
// their move picks (and the RNG draws behind them) stay the game's.
//
// PCNY source: Bulbapedia, "List of PCNY event Pokémon distributions in Generation II" (one row per special move;
// Shiny-only distributions add no move). Species = National Dex number, move = Gen 2 move id (text file 6 entry + 1).
#include "global.h"
#include "showdown_battle.h"
#include "enhancements/gags.h"

extern u8 Pokemon_GetPreEvolution(u8 species); // pre-evolution (0: none)
extern s32 Pokemon_IsMoveLegal(s32 species, s32 move, s32 level);

#define SPECIES_SMEARGLE 235
#define MOVE_BATON_PASS 226

typedef struct PcnyMove {
    u8 species;
    u8 move;
} PcnyMove;

static const PcnyMove kPcnyMoves[] = {
    {   1, 246 }, // Bulbasaur: AncientPower
    {   4, 242 }, // Charmander: Crunch
    {   7, 192 }, // Squirtle: Zap Cannon
    {  21,  49 }, // Spearow: SonicBoom
    {  29, 142 }, // Nidoran♀: Lovely Kiss
    {  29, 236 }, // Nidoran♀: Moonlight
    {  29, 186 }, // Nidoran♀: Sweet Kiss
    {  32, 142 }, // Nidoran♂: Lovely Kiss
    {  32, 234 }, // Nidoran♂: Morning Sun
    {  32, 186 }, // Nidoran♂: Sweet Kiss
    {  41, 175 }, // Zubat: Flail
    {  43,  73 }, // Oddish: Leech Seed
    {  46, 235 }, // Paras: Synthesis
    {  54,  80 }, // Psyduck: Petal Dance
    {  54, 161 }, // Psyduck: Tri Attack
    {  60,  74 }, // Poliwag: Growth
    {  60, 142 }, // Poliwag: Lovely Kiss
    {  60, 186 }, // Poliwag: Sweet Kiss
    {  63, 193 }, // Abra: Foresight
    {  66, 206 }, // Machop: False Swipe
    {  66,  37 }, // Machop: Thrash
    {  69, 142 }, // Bellsprout: Lovely Kiss
    {  69, 186 }, // Bellsprout: Sweet Kiss
    {  72, 109 }, // Tentacool: Confuse Ray
    {  74, 229 }, // Geodude: Rapid Spin
    {  77,  67 }, // Ponyta: Low Kick
    {  81,  97 }, // Magnemite: Agility
    {  83, 210 }, // Farfetch'd: Fury Cutter
    {  84,  67 }, // Doduo: Low Kick
    {  86, 175 }, // Seel: Flail
    {  95, 159 }, // Onix: Sharpen
    {  96, 133 }, // Drowzee: Amnesia
    {  98, 232 }, // Krabby: Metal Claw
    { 100,  97 }, // Voltorb: Agility
    { 102, 230 }, // Exeggcute: Sweet Scent
    { 104,  31 }, // Cubone: Fury Attack
    { 108,   3 }, // Lickitung: DoubleSlap
    { 113, 230 }, // Chansey: Sweet Scent
    { 114, 235 }, // Tangela: Synthesis
    { 115, 185 }, // Kangaskhan: Faint Attack
    { 116, 114 }, // Horsea: Haze
    { 118,  14 }, // Goldeen: Swords Dance
    { 120, 239 }, // Staryu: Twister
    { 122, 170 }, // Mr. Mime: Mind Reader
    { 123,  49 }, // Scyther: SonicBoom
    { 127,  88 }, // Pinsir: Rock Throw
    { 128,  98 }, // Tauros: Quick Attack
    { 129, 145 }, // Magikarp: Bubble
    { 129, 179 }, // Magikarp: Reversal
    { 131,  44 }, // Lapras: Bite
    { 131, 248 }, // Lapras: Future Sight
    { 133,  74 }, // Eevee: Growth
    { 137, 112 }, // Porygon: Barrier
    { 138,  88 }, // Omanyte: Rock Throw
    { 140,  88 }, // Kabuto: Rock Throw
    { 142,  88 }, // Aerodactyl: Rock Throw
    { 143, 142 }, // Snorlax: Lovely Kiss
    { 143, 150 }, // Snorlax: Splash
    { 143, 186 }, // Snorlax: Sweet Kiss
    { 147,  56 }, // Dratini: Hydro Pump
    { 152,  80 }, // Chikorita: Petal Dance
    { 155,  38 }, // Cyndaquil: Double-Edge
    { 158,  66 }, // Totodile: Submission
    { 161, 146 }, // Sentret: Dizzy Punch
    { 163, 101 }, // Hoothoot: Night Shade
    { 165, 112 }, // Ledyba: Barrier
    { 167,  74 }, // Spinarak: Growth
    { 170, 113 }, // Chinchou: Light Screen
    { 172, 146 }, // Pichu: Dizzy Punch
    { 172,  80 }, // Pichu: Petal Dance
    { 172, 184 }, // Pichu: Scary Face
    { 172,  47 }, // Pichu: Sing
    { 173,  80 }, // Cleffa: Petal Dance
    { 173, 184 }, // Cleffa: Scary Face
    { 173, 129 }, // Cleffa: Swift
    { 174, 102 }, // Igglybuff: Mimic
    { 174,  80 }, // Igglybuff: Petal Dance
    { 174, 184 }, // Igglybuff: Scary Face
    { 177, 219 }, // Natu: Safeguard
    { 183, 146 }, // Marill: Dizzy Punch
    { 183,  56 }, // Marill: Hydro Pump
    { 183, 184 }, // Marill: Scary Face
    { 185, 164 }, // Sudowoodo: Substitute
    { 187,  97 }, // Hoppip: Agility
    { 190, 102 }, // Aipom: Mimic
    { 191, 150 }, // Sunkern: Splash
    { 193, 211 }, // Yanma: Steel Wing
    { 193, 186 }, // Yanma: Sweet Kiss
    { 194, 187 }, // Wooper: Belly Drum
    { 194, 184 }, // Wooper: Scary Face
    { 198, 251 }, // Murkrow: Beat Up
    { 200,  95 }, // Misdreavus: Hypnosis
    { 202, 102 }, // Wobbuffet: Mimic
    { 204, 164 }, // Pineco: Substitute
    { 206,  31 }, // Dunsparce: Fury Attack
    { 206,  32 }, // Dunsparce: Horn Drill
    { 209, 142 }, // Snubbull: Lovely Kiss
    { 211,  38 }, // Qwilfish: Double-Edge
    { 214,  69 }, // Heracross: Seismic Toss
    { 215, 236 }, // Sneasel: Moonlight
    { 216, 230 }, // Teddiursa: Sweet Scent
    { 220,  18 }, // Swinub: Whirlwind
    { 223, 133 }, // Remoraid: Amnesia
    { 223,  54 }, // Remoraid: Mist
    { 225,   6 }, // Delibird: Pay Day
    { 225, 191 }, // Delibird: Spikes
    { 226,  16 }, // Mantine: Gust
    { 227, 210 }, // Skarmory: Fury Cutter
    { 231,  71 }, // Phanpy: Absorb
    { 234, 219 }, // Stantler: Safeguard
    { 236,  99 }, // Tyrogue: Rage
    { 238, 118 }, // Smoochum: Metronome
    { 238,  80 }, // Smoochum: Petal Dance
    { 239, 146 }, // Elekid: Dizzy Punch
    { 239, 228 }, // Elekid: Pursuit
    { 240, 185 }, // Magby: Faint Attack
    { 241,  25 }, // Miltank: Mega Kick
    { 246,  99 }, // Larvitar: Rage
};

static s32 PcnyEventMove(u8 species, u8 move) {
    s32 depth;
    u32 i;
    for (depth = 0; depth < 3 && species != 0; depth++) {
        for (i = 0; i < sizeof(kPcnyMoves) / sizeof(kPcnyMoves[0]); i++) {
            if (kPcnyMoves[i].species == species && kPcnyMoves[i].move == move) {
                return 1;
            }
        }
        species = Pokemon_GetPreEvolution(species);
    }
    return 0;
}

s32 Port_MoveIsLegal(s32 species, s32 move, s32 level) {
    if (Port_ShowdownBattle_PlaysEvents()) { // under a rules file the Gen 2 learnsets say nothing
        return TRUE;
    }
    species &= 0xFF;
    move &= 0xFF;
    if (Port_Gags_IsMissingno(species)) { // the Missingno Rental
        return Port_Gags_MissingnoKnows(move);
    }
    if (Pokemon_IsMoveLegal(species, move, level) != 0) {
        return 1;
    }
    if (species == SPECIES_SMEARGLE && move == MOVE_BATON_PASS) {
        return 1;
    }
    return PcnyEventMove(species, move);
}
