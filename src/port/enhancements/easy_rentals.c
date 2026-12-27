// Easy rentals (easy_rentals.h): the moves written over the rental table's when the team entry screen opens (fragment14).
//
// Every set passes the game's own check of a move (Pokemon_IsMoveLegal) at the levels its rental comes in: 100, 50 and, for the
// Little Cup's, 5. Return and Hidden Power are left out, since the rentals' happiness and DVs make them weak.
#include <string.h>

#include "global.h"
#include "moves.h"

#include "enhancements/easy_rentals.h"
#include "enhancements/rental_table.h"

#define SPECIES_COUNT 252

static const u8 kMoves[SPECIES_COUNT][4] = {
    // clang-format off
    [1] = { RAZOR_LEAF, SLEEP_POWDER, BODY_SLAM, SYNTHESIS },                // Bulbasaur
    [2] = { RAZOR_LEAF, SLEEP_POWDER, BODY_SLAM, SYNTHESIS },                // Ivysaur
    [3] = { RAZOR_LEAF, SLEEP_POWDER, BODY_SLAM, SYNTHESIS },                // Venusaur
    [4] = { FLAMETHROWER, BODY_SLAM, ROCK_SLIDE, SWORDS_DANCE },             // Charmander
    [5] = { FLAMETHROWER, BODY_SLAM, ROCK_SLIDE, SWORDS_DANCE },             // Charmeleon
    [6] = { FLAMETHROWER, WING_ATTACK, EARTHQUAKE, SWORDS_DANCE },           // Charizard
    [7] = { SURF, ICE_BEAM, BODY_SLAM, DIG },                                // Squirtle
    [8] = { SURF, ICE_BEAM, BODY_SLAM, DIG },                                // Wartortle
    [9] = { SURF, ICE_BEAM, EARTHQUAKE, BODY_SLAM },                         // Blastoise
    [10] = { TACKLE, STRING_SHOT },                                          // Caterpie
    [11] = { TACKLE, STRING_SHOT, HARDEN },                                  // Metapod
    [12] = { PSYCHIC_M, GIGA_DRAIN, SLEEP_POWDER, STUN_SPORE },              // Butterfree
    [13] = { POISON_STING, STRING_SHOT },                                    // Weedle
    [14] = { POISON_STING, STRING_SHOT, HARDEN },                            // Kakuna
    [15] = { SLUDGE_BOMB, TWINEEDLE, SWORDS_DANCE, AGILITY },                // Beedrill
    [16] = { WING_ATTACK, DOUBLE_EDGE, STEEL_WING, QUICK_ATTACK },           // Pidgey
    [17] = { WING_ATTACK, DOUBLE_EDGE, STEEL_WING, QUICK_ATTACK },           // Pidgeotto
    [18] = { WING_ATTACK, DOUBLE_EDGE, STEEL_WING, QUICK_ATTACK },           // Pidgeot
    [19] = { BODY_SLAM, SUPER_FANG, SHADOW_BALL, DIG },                      // Rattata
    [20] = { BODY_SLAM, SUPER_FANG, SHADOW_BALL, DIG },                      // Raticate
    [21] = { DRILL_PECK, DOUBLE_EDGE, STEEL_WING, AGILITY },                 // Spearow
    [22] = { DRILL_PECK, DOUBLE_EDGE, STEEL_WING, AGILITY },                 // Fearow
    [23] = { SLUDGE_BOMB, EARTHQUAKE, ROCK_SLIDE, GLARE },                   // Ekans
    [24] = { SLUDGE_BOMB, EARTHQUAKE, ROCK_SLIDE, GLARE },                   // Arbok
    [25] = { THUNDERBOLT, SURF, BODY_SLAM, THUNDER_WAVE },                   // Pikachu
    [26] = { THUNDERBOLT, SURF, BODY_SLAM, THUNDER_WAVE },                   // Raichu
    [27] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, SWORDS_DANCE },              // Sandshrew
    [28] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, SWORDS_DANCE },              // Sandslash
    [29] = { BODY_SLAM, THUNDERBOLT, BLIZZARD, DOUBLE_KICK },                // Nidoran F
    [30] = { BODY_SLAM, THUNDERBOLT, ICE_BEAM, DOUBLE_KICK },                // Nidorina
    [31] = { EARTHQUAKE, ICE_BEAM, THUNDERBOLT, BODY_SLAM },                 // Nidoqueen
    [32] = { BODY_SLAM, THUNDERBOLT, BLIZZARD, DOUBLE_KICK },                // Nidoran M
    [33] = { BODY_SLAM, THUNDERBOLT, ICE_BEAM, DOUBLE_KICK },                // Nidorino
    [34] = { EARTHQUAKE, ICE_BEAM, THUNDERBOLT, FIRE_BLAST },                // Nidoking
    [35] = { BODY_SLAM, ICE_BEAM, THUNDERBOLT, MOONLIGHT },                  // Clefairy
    [36] = { BODY_SLAM, ICE_BEAM, THUNDERBOLT, MOONLIGHT },                  // Clefable
    [37] = { FLAMETHROWER, BODY_SLAM, DIG, HYPNOSIS },                       // Vulpix
    [38] = { FLAMETHROWER, BODY_SLAM, DIG, HYPNOSIS },                       // Ninetales
    [39] = { BODY_SLAM, ICE_BEAM, THUNDERBOLT, SING },                       // Jigglypuff
    [40] = { BODY_SLAM, ICE_BEAM, THUNDERBOLT, SING },                       // Wigglytuff
    [41] = { WING_ATTACK, GIGA_DRAIN, CONFUSE_RAY, TOXIC },                  // Zubat
    [42] = { WING_ATTACK, GIGA_DRAIN, CONFUSE_RAY, TOXIC },                  // Golbat
    [43] = { RAZOR_LEAF, SLUDGE_BOMB, SLEEP_POWDER, MOONLIGHT },             // Oddish
    [44] = { RAZOR_LEAF, SLUDGE_BOMB, SLEEP_POWDER, MOONLIGHT },             // Gloom
    [45] = { RAZOR_LEAF, SLUDGE_BOMB, SLEEP_POWDER, MOONLIGHT },             // Vileplume
    [46] = { BODY_SLAM, GIGA_DRAIN, SPORE, SWORDS_DANCE },                   // Paras
    [47] = { BODY_SLAM, GIGA_DRAIN, SPORE, SWORDS_DANCE },                   // Parasect
    [48] = { PSYCHIC_M, SLUDGE_BOMB, GIGA_DRAIN, SLEEP_POWDER },             // Venonat
    [49] = { PSYCHIC_M, SLUDGE_BOMB, GIGA_DRAIN, SLEEP_POWDER },             // Venomoth
    [50] = { EARTHQUAKE, ROCK_SLIDE, SLUDGE_BOMB, BODY_SLAM },               // Diglett
    [51] = { EARTHQUAKE, ROCK_SLIDE, SLUDGE_BOMB, BODY_SLAM },               // Dugtrio
    [52] = { BODY_SLAM, SHADOW_BALL, THUNDERBOLT, HYPNOSIS },                // Meowth
    [53] = { BODY_SLAM, SHADOW_BALL, THUNDERBOLT, HYPNOSIS },                // Persian
    [54] = { SURF, ICE_BEAM, CROSS_CHOP, HYPNOSIS },                         // Psyduck
    [55] = { SURF, ICE_BEAM, CROSS_CHOP, HYPNOSIS },                         // Golduck
    [56] = { CROSS_CHOP, ROCK_SLIDE, BODY_SLAM, THUNDERBOLT },               // Mankey
    [57] = { CROSS_CHOP, ROCK_SLIDE, BODY_SLAM, THUNDERBOLT },               // Primeape
    [58] = { FLAMETHROWER, BODY_SLAM, CRUNCH, DIG },                         // Growlithe
    [59] = { FLAMETHROWER, EXTREMESPEED, CRUNCH, DIG },                      // Arcanine
    [60] = { SURF, ICE_BEAM, BODY_SLAM, HYPNOSIS },                          // Poliwag
    [61] = { SURF, ICE_BEAM, EARTHQUAKE, HYPNOSIS },                         // Poliwhirl
    [62] = { SURF, ICE_BEAM, EARTHQUAKE, HYPNOSIS },                         // Poliwrath
    [63] = { PSYCHIC_M, THUNDERPUNCH, FIRE_PUNCH, THUNDER_WAVE },            // Abra
    [64] = { PSYCHIC_M, THUNDERPUNCH, FIRE_PUNCH, RECOVER },                 // Kadabra
    [65] = { PSYCHIC_M, THUNDERPUNCH, FIRE_PUNCH, RECOVER },                 // Alakazam
    [66] = { CROSS_CHOP, EARTHQUAKE, ROCK_SLIDE, BODY_SLAM },                // Machop
    [67] = { CROSS_CHOP, EARTHQUAKE, ROCK_SLIDE, BODY_SLAM },                // Machoke
    [68] = { CROSS_CHOP, EARTHQUAKE, ROCK_SLIDE, BODY_SLAM },                // Machamp
    [69] = { RAZOR_LEAF, SLUDGE_BOMB, SLEEP_POWDER, SYNTHESIS },             // Bellsprout
    [70] = { RAZOR_LEAF, SLUDGE_BOMB, SLEEP_POWDER, SYNTHESIS },             // Weepinbell
    [71] = { RAZOR_LEAF, SLUDGE_BOMB, SLEEP_POWDER, SYNTHESIS },             // Victreebel
    [72] = { SURF, ICE_BEAM, SLUDGE_BOMB, GIGA_DRAIN },                      // Tentacool
    [73] = { SURF, ICE_BEAM, SLUDGE_BOMB, GIGA_DRAIN },                      // Tentacruel
    [74] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, EXPLOSION },                 // Geodude
    [75] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, EXPLOSION },                 // Graveler
    [76] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, EXPLOSION },                 // Golem
    [77] = { FLAMETHROWER, BODY_SLAM, DOUBLE_KICK, HYPNOSIS },               // Ponyta
    [78] = { FLAMETHROWER, BODY_SLAM, DOUBLE_KICK, HYPNOSIS },               // Rapidash
    [79] = { SURF, PSYCHIC_M, AMNESIA, THUNDER_WAVE },                       // Slowpoke
    [80] = { SURF, PSYCHIC_M, AMNESIA, THUNDER_WAVE },                       // Slowbro
    [81] = { THUNDERBOLT, DOUBLE_EDGE, THUNDER_WAVE, REFLECT },              // Magnemite
    [82] = { THUNDERBOLT, TRI_ATTACK, THUNDER_WAVE, REFLECT },               // Magneton
    [83] = { BODY_SLAM, FLY, STEEL_WING, SWORDS_DANCE },                     // Farfetch'd
    [84] = { DRILL_PECK, BODY_SLAM, STEEL_WING, AGILITY },                   // Doduo
    [85] = { DRILL_PECK, BODY_SLAM, STEEL_WING, AGILITY },                   // Dodrio
    [86] = { SURF, ICE_BEAM, BODY_SLAM, TOXIC },                             // Seel
    [87] = { SURF, ICE_BEAM, BODY_SLAM, TOXIC },                             // Dewgong
    [88] = { SLUDGE_BOMB, FLAMETHROWER, THUNDERBOLT, EXPLOSION },            // Grimer
    [89] = { SLUDGE_BOMB, FLAMETHROWER, THUNDERBOLT, EXPLOSION },            // Muk
    [90] = { SURF, ICE_BEAM, DOUBLE_EDGE, EXPLOSION },                       // Shellder
    [91] = { SURF, ICE_BEAM, SPIKES, EXPLOSION },                            // Cloyster
    [92] = { THUNDERBOLT, PSYCHIC_M, GIGA_DRAIN, HYPNOSIS },                 // Gastly
    [93] = { THUNDERBOLT, PSYCHIC_M, GIGA_DRAIN, HYPNOSIS },                 // Haunter
    [94] = { THUNDERBOLT, PSYCHIC_M, ICE_PUNCH, HYPNOSIS },                  // Gengar
    [95] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, EXPLOSION },                 // Onix
    [96] = { PSYCHIC_M, FIRE_PUNCH, THUNDERPUNCH, HYPNOSIS },                // Drowzee
    [97] = { PSYCHIC_M, FIRE_PUNCH, THUNDERPUNCH, HYPNOSIS },                // Hypno
    [98] = { BODY_SLAM, CRABHAMMER, ICE_BEAM, SWORDS_DANCE },                // Krabby
    [99] = { BODY_SLAM, CRABHAMMER, ICE_BEAM, SWORDS_DANCE },                // Kingler
    [100] = { THUNDERBOLT, EXPLOSION, THUNDER_WAVE, LIGHT_SCREEN },          // Voltorb
    [101] = { THUNDERBOLT, EXPLOSION, THUNDER_WAVE, LIGHT_SCREEN },          // Electrode
    [102] = { PSYCHIC_M, GIGA_DRAIN, SLEEP_POWDER, EXPLOSION },              // Exeggcute
    [103] = { PSYCHIC_M, GIGA_DRAIN, SLEEP_POWDER, EXPLOSION },              // Exeggutor
    [104] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, SWORDS_DANCE },             // Cubone
    [105] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, SWORDS_DANCE },             // Marowak
    [106] = { HI_JUMP_KICK, BODY_SLAM, MACH_PUNCH, MEDITATE },               // Hitmonlee
    [107] = { HI_JUMP_KICK, BODY_SLAM, MACH_PUNCH, THUNDERPUNCH },           // Hitmonchan
    [108] = { BODY_SLAM, EARTHQUAKE, SHADOW_BALL, SWORDS_DANCE },            // Lickitung
    [109] = { SLUDGE_BOMB, FLAMETHROWER, THUNDERBOLT, EXPLOSION },           // Koffing
    [110] = { SLUDGE_BOMB, FLAMETHROWER, THUNDERBOLT, EXPLOSION },           // Weezing
    [111] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, CURSE },                    // Rhyhorn
    [112] = { EARTHQUAKE, ROCK_SLIDE, BODY_SLAM, CURSE },                    // Rhydon
    [113] = { ICE_BEAM, THUNDERBOLT, THUNDER_WAVE, SOFTBOILED },             // Chansey
    [114] = { GIGA_DRAIN, SLUDGE_BOMB, SLEEP_POWDER, GROWTH },               // Tangela
    [115] = { BODY_SLAM, EARTHQUAKE, ROCK_SLIDE, CURSE },                    // Kangaskhan
    [116] = { SURF, ICE_BEAM, DRAGONBREATH, AGILITY },                       // Horsea
    [117] = { SURF, ICE_BEAM, DRAGONBREATH, AGILITY },                       // Seadra
    [118] = { SURF, ICE_BEAM, DOUBLE_EDGE, AGILITY },                        // Goldeen
    [119] = { SURF, ICE_BEAM, DOUBLE_EDGE, AGILITY },                        // Seaking
    [120] = { SURF, ICE_BEAM, THUNDERBOLT, RECOVER },                        // Staryu
    [121] = { SURF, PSYCHIC_M, THUNDERBOLT, RECOVER },                       // Starmie
    [122] = { PSYCHIC_M, THUNDERBOLT, FIRE_PUNCH, HYPNOSIS },                // Mr. Mime
    [123] = { WING_ATTACK, DOUBLE_EDGE, STEEL_WING, SWORDS_DANCE },          // Scyther
    [124] = { ICE_BEAM, PSYCHIC_M, BODY_SLAM, LOVELY_KISS },                 // Jynx
    [125] = { THUNDERBOLT, ICE_PUNCH, PSYCHIC_M, CROSS_CHOP },               // Electabuzz
    [126] = { FLAMETHROWER, THUNDERPUNCH, PSYCHIC_M, CROSS_CHOP },           // Magmar
    [127] = { BODY_SLAM, SUBMISSION, TOXIC, SWORDS_DANCE },                  // Pinsir
    [128] = { BODY_SLAM, EARTHQUAKE, ICE_BEAM, THUNDERBOLT },                // Tauros
    [129] = { TACKLE, FLAIL, SPLASH },                                       // Magikarp
    [130] = { SURF, BODY_SLAM, THUNDERBOLT, ICE_BEAM },                      // Gyarados
    [131] = { SURF, ICE_BEAM, THUNDERBOLT, BODY_SLAM },                      // Lapras
    [132] = { TRANSFORM },                                                   // Ditto
    [133] = { BODY_SLAM, SHADOW_BALL, QUICK_ATTACK, CURSE },                 // Eevee
    [134] = { SURF, ICE_BEAM, BODY_SLAM, ACID_ARMOR },                       // Vaporeon
    [135] = { THUNDERBOLT, BODY_SLAM, SHADOW_BALL, THUNDER_WAVE },           // Jolteon
    [136] = { FLAMETHROWER, BODY_SLAM, SHADOW_BALL, QUICK_ATTACK },          // Flareon
    [137] = { TRI_ATTACK, ICE_BEAM, THUNDERBOLT, RECOVER },                  // Porygon
    [138] = { SURF, ICE_BEAM, ANCIENTPOWER, BODY_SLAM },                     // Omanyte
    [139] = { SURF, ICE_BEAM, ANCIENTPOWER, BODY_SLAM },                     // Omastar
    [140] = { SURF, ICE_BEAM, ANCIENTPOWER, GIGA_DRAIN },                    // Kabuto
    [141] = { SURF, ANCIENTPOWER, BODY_SLAM, SWORDS_DANCE },                 // Kabutops
    [142] = { WING_ATTACK, ANCIENTPOWER, EARTHQUAKE, FLAMETHROWER },         // Aerodactyl
    [143] = { BODY_SLAM, EARTHQUAKE, CURSE, REST },                          // Snorlax
    [144] = { ICE_BEAM, FLY, BUBBLEBEAM, REFLECT },                          // Articuno
    [145] = { THUNDERBOLT, DRILL_PECK, THUNDER_WAVE, REFLECT },              // Zapdos
    [146] = { FLAMETHROWER, FLY, STEEL_WING, REFLECT },                      // Moltres
    [147] = { BODY_SLAM, THUNDERBOLT, ICE_BEAM, THUNDER_WAVE },              // Dratini
    [148] = { BODY_SLAM, THUNDERBOLT, ICE_BEAM, THUNDER_WAVE },              // Dragonair
    [149] = { BODY_SLAM, THUNDERBOLT, ICE_BEAM, FLAMETHROWER },              // Dragonite
    [150] = { PSYCHIC_M, ICE_BEAM, THUNDERBOLT, RECOVER },                   // Mewtwo
    [151] = { PSYCHIC_M, EARTHQUAKE, THUNDERBOLT, SOFTBOILED },              // Mew
    [152] = { RAZOR_LEAF, BODY_SLAM, REFLECT, SYNTHESIS },                   // Chikorita
    [153] = { RAZOR_LEAF, BODY_SLAM, REFLECT, SYNTHESIS },                   // Bayleef
    [154] = { RAZOR_LEAF, EARTHQUAKE, BODY_SLAM, SYNTHESIS },                // Meganium
    [155] = { FLAMETHROWER, SUBMISSION, DIG, QUICK_ATTACK },                 // Cyndaquil
    [156] = { FLAMETHROWER, SUBMISSION, DIG, QUICK_ATTACK },                 // Quilava
    [157] = { FLAMETHROWER, THUNDERPUNCH, EARTHQUAKE, QUICK_ATTACK },        // Typhlosion
    [158] = { SURF, ICE_BEAM, ROCK_SLIDE, CRUNCH },                          // Totodile
    [159] = { SURF, ICE_BEAM, ROCK_SLIDE, CRUNCH },                          // Croconaw
    [160] = { SURF, ICE_BEAM, EARTHQUAKE, ROCK_SLIDE },                      // Feraligatr
    [161] = { DOUBLE_EDGE, SHADOW_BALL, DIG, QUICK_ATTACK },                 // Sentret
    [162] = { DOUBLE_EDGE, SHADOW_BALL, DIG, QUICK_ATTACK },                 // Furret
    [163] = { WING_ATTACK, STEEL_WING, FAINT_ATTACK, HYPNOSIS },             // Hoothoot
    [164] = { WING_ATTACK, STEEL_WING, FAINT_ATTACK, HYPNOSIS },             // Noctowl
    [165] = { DOUBLE_EDGE, ICE_PUNCH, GIGA_DRAIN, REFLECT },                 // Ledyba
    [166] = { DOUBLE_EDGE, ICE_PUNCH, GIGA_DRAIN, REFLECT },                 // Ledian
    [167] = { SLUDGE_BOMB, PSYCHIC_M, GIGA_DRAIN, DIG },                     // Spinarak
    [168] = { SLUDGE_BOMB, PSYCHIC_M, GIGA_DRAIN, DIG },                     // Ariados
    [169] = { WING_ATTACK, GIGA_DRAIN, CONFUSE_RAY, TOXIC },                 // Crobat
    [170] = { SURF, THUNDERBOLT, ICE_BEAM, CONFUSE_RAY },                    // Chinchou
    [171] = { SURF, THUNDERBOLT, ICE_BEAM, CONFUSE_RAY },                    // Lanturn
    [172] = { THUNDERBOLT, HEADBUTT, THUNDER_WAVE, SWEET_KISS },             // Pichu
    [173] = { HEADBUTT, PSYCHIC_M, FLAMETHROWER, SING },                     // Cleffa
    [174] = { HEADBUTT, PSYCHIC_M, FLAMETHROWER, SING },                     // Igglybuff
    [175] = { DOUBLE_EDGE, PSYCHIC_M, FLAMETHROWER, SWEET_KISS },            // Togepi
    [176] = { DOUBLE_EDGE, PSYCHIC_M, FLAMETHROWER, SWEET_KISS },            // Togetic
    [177] = { PSYCHIC_M, DRILL_PECK, GIGA_DRAIN, CONFUSE_RAY },              // Natu
    [178] = { PSYCHIC_M, DRILL_PECK, GIGA_DRAIN, CONFUSE_RAY },              // Xatu
    [179] = { THUNDERBOLT, BODY_SLAM, THUNDER_WAVE, REFLECT },               // Mareep
    [180] = { THUNDERBOLT, FIRE_PUNCH, BODY_SLAM, THUNDER_WAVE },            // Flaaffy
    [181] = { THUNDERBOLT, FIRE_PUNCH, BODY_SLAM, THUNDER_WAVE },            // Ampharos
    [182] = { RAZOR_LEAF, SLUDGE_BOMB, SLEEP_POWDER, MOONLIGHT },            // Bellossom
    [183] = { SURF, ICE_BEAM, DOUBLE_EDGE, TOXIC },                          // Marill
    [184] = { SURF, ICE_BEAM, DOUBLE_EDGE, TOXIC },                          // Azumarill
    [185] = { ROCK_SLIDE, EARTHQUAKE, CURSE, SELFDESTRUCT },                 // Sudowoodo
    [186] = { SURF, ICE_BEAM, EARTHQUAKE, HYPNOSIS },                        // Politoed
    [187] = { GIGA_DRAIN, HEADBUTT, SLEEP_POWDER, LEECH_SEED },              // Hoppip
    [188] = { GIGA_DRAIN, HEADBUTT, SLEEP_POWDER, LEECH_SEED },              // Skiploom
    [189] = { GIGA_DRAIN, HEADBUTT, SLEEP_POWDER, LEECH_SEED },              // Jumpluff
    [190] = { STRENGTH, SHADOW_BALL, THUNDERPUNCH, ICE_PUNCH },              // Aipom
    [191] = { GIGA_DRAIN, SLUDGE_BOMB, GROWTH, SYNTHESIS },                  // Sunkern
    [192] = { RAZOR_LEAF, SLUDGE_BOMB, GROWTH, SYNTHESIS },                  // Sunflora
    [193] = { WING_ATTACK, HEADBUTT, GIGA_DRAIN, TOXIC },                    // Yanma
    [194] = { EARTHQUAKE, SURF, ICE_BEAM, SLUDGE_BOMB },                     // Wooper
    [195] = { EARTHQUAKE, SURF, ICE_BEAM, SLUDGE_BOMB },                     // Quagsire
    [196] = { PSYCHIC_M, BITE, SHADOW_BALL, MORNING_SUN },                   // Espeon
    [197] = { FAINT_ATTACK, CONFUSE_RAY, TOXIC, MOONLIGHT },                 // Umbreon
    [198] = { DRILL_PECK, FAINT_ATTACK, STEEL_WING, HAZE },                  // Murkrow
    [199] = { SURF, PSYCHIC_M, ICE_BEAM, THUNDER_WAVE },                     // Slowking
    [200] = { SHADOW_BALL, THUNDERBOLT, PSYCHIC_M, CONFUSE_RAY },            // Misdreavus
    [201] = { HIDDEN_POWER },                                                // Unown
    [202] = { COUNTER, MIRROR_COAT, SAFEGUARD, DESTINY_BOND },               // Wobbuffet
    [203] = { PSYCHIC_M, EARTHQUAKE, THUNDERBOLT, CRUNCH },                  // Girafarig
    [204] = { DOUBLE_EDGE, SPIKES, TOXIC, EXPLOSION },                       // Pineco
    [205] = { DOUBLE_EDGE, SPIKES, TOXIC, EXPLOSION },                       // Forretress
    [206] = { HEADBUTT, ROCK_SLIDE, DIG, GLARE },                            // Dunsparce
    [207] = { EARTHQUAKE, WING_ATTACK, SLUDGE_BOMB, SCREECH },               // Gligar
    [208] = { EARTHQUAKE, ROCK_SLIDE, CURSE, EXPLOSION },                    // Steelix
    [209] = { STRENGTH, SHADOW_BALL, FIRE_PUNCH, CURSE },                    // Snubbull
    [210] = { STRENGTH, SHADOW_BALL, FIRE_PUNCH, CURSE },                    // Granbull
    [211] = { SURF, SLUDGE_BOMB, ICE_BEAM, SPIKES },                         // Qwilfish
    [212] = { STEEL_WING, DOUBLE_EDGE, SWORDS_DANCE, AGILITY },              // Scizor
    [213] = { TOXIC, WRAP, ENCORE, REST },                                   // Shuckle
    [214] = { MEGAHORN, EARTHQUAKE, REVERSAL, CURSE },                       // Heracross
    [215] = { SLASH, SHADOW_BALL, ICE_BEAM, BEAT_UP },                       // Sneasel
    [216] = { STRENGTH, EARTHQUAKE, FAINT_ATTACK, CURSE },                   // Teddiursa
    [217] = { STRENGTH, EARTHQUAKE, FAINT_ATTACK, CURSE },                   // Ursaring
    [218] = { FLAMETHROWER, ROCK_SLIDE, BODY_SLAM, AMNESIA },                // Slugma
    [219] = { FLAMETHROWER, ROCK_SLIDE, EARTHQUAKE, AMNESIA },               // Magcargo
    [220] = { EARTHQUAKE, ICE_BEAM, ROCK_SLIDE, BODY_SLAM },                 // Swinub
    [221] = { EARTHQUAKE, ICE_BEAM, ROCK_SLIDE, BODY_SLAM },                 // Piloswine
    [222] = { SURF, ROCK_SLIDE, ICE_BEAM, RECOVER },                         // Corsola
    [223] = { SURF, ICE_BEAM, FLAMETHROWER, PSYBEAM },                       // Remoraid
    [224] = { SURF, ICE_BEAM, FLAMETHROWER, PSYBEAM },                       // Octillery
    [225] = { ICE_BEAM, FLY, QUICK_ATTACK, TOXIC },                          // Delibird
    [226] = { SURF, ICE_BEAM, WING_ATTACK, CONFUSE_RAY },                    // Mantine
    [227] = { DRILL_PECK, STEEL_WING, CURSE, TOXIC },                        // Skarmory
    [228] = { FLAMETHROWER, CRUNCH, SLUDGE_BOMB, SHADOW_BALL },              // Houndour
    [229] = { FLAMETHROWER, CRUNCH, SOLARBEAM, SUNNY_DAY },                  // Houndoom
    [230] = { SURF, ICE_BEAM, DRAGONBREATH, AGILITY },                       // Kingdra
    [231] = { EARTHQUAKE, BODY_SLAM, ANCIENTPOWER, CURSE },                  // Phanpy
    [232] = { EARTHQUAKE, BODY_SLAM, ANCIENTPOWER, CURSE },                  // Donphan
    [233] = { TRI_ATTACK, ICE_BEAM, THUNDERBOLT, RECOVER },                  // Porygon2
    [234] = { HEADBUTT, EARTHQUAKE, PSYCHIC_M, HYPNOSIS },                   // Stantler
    [235] = { SPORE, SUPER_FANG, SEISMIC_TOSS, SOFTBOILED },                 // Smeargle
    [236] = { HI_JUMP_KICK, HEADBUTT, MACH_PUNCH, CURSE },                   // Tyrogue
    [237] = { HI_JUMP_KICK, HEADBUTT, DIG, MACH_PUNCH },                     // Hitmontop
    [238] = { ICE_BEAM, PSYCHIC_M, SHADOW_BALL, SING },                      // Smoochum
    [239] = { THUNDERBOLT, ICE_PUNCH, PSYCHIC_M, CROSS_CHOP },               // Elekid
    [240] = { FLAMETHROWER, THUNDERPUNCH, PSYCHIC_M, CROSS_CHOP },           // Magby
    [241] = { BODY_SLAM, EARTHQUAKE, CURSE, MILK_DRINK },                    // Miltank
    [242] = { ICE_BEAM, FLAMETHROWER, THUNDER_WAVE, SOFTBOILED },            // Blissey
    [243] = { THUNDERBOLT, CRUNCH, STRENGTH, DIG },                          // Raikou
    [244] = { FLAMETHROWER, SOLARBEAM, SUNNY_DAY, STRENGTH },                // Entei
    [245] = { SURF, ICE_BEAM, TOXIC, REST },                                 // Suicune
    [246] = { ROCK_SLIDE, EARTHQUAKE, CRUNCH, CURSE },                       // Larvitar
    [247] = { ROCK_SLIDE, EARTHQUAKE, CRUNCH, CURSE },                       // Pupitar
    [248] = { ROCK_SLIDE, EARTHQUAKE, CRUNCH, ICE_BEAM },                    // Tyranitar
    [249] = { AEROBLAST, EARTHQUAKE, ICE_BEAM, RECOVER },                    // Lugia
    [250] = { SACRED_FIRE, FLY, EARTHQUAKE, RECOVER },                       // Ho-Oh
    [251] = { PSYCHIC_M, GIGA_DRAIN, LEECH_SEED, RECOVER },                  // Celebi
    // clang-format on
};

// Those whose set above has a move they cannot know yet at level 50 (the Poke Cup's table, which the castle shares)
static const struct {
    u8 species;
    u8 moves[4];
} kLevel50Moves[] = {
    { 150, { PSYCHIC_M, ICE_BEAM, THUNDERBOLT, THUNDER_WAVE } }, // Mewtwo: no Recover
    { 196, { PSYCHIC_M, BITE, SHADOW_BALL, REFLECT } },          // Espeon: no Morning Sun
    { 197, { FAINT_ATTACK, CONFUSE_RAY, TOXIC, REST } },         // Umbreon: no Moonlight
    { 243, { THUNDERBOLT, BITE, STRENGTH, DIG } },               // Raikou: no Crunch
};

static const u8* MovesFor(s32 species, s32 level) {
    u32 i;
    if (level <= 50) {
        for (i = 0; i < sizeof(kLevel50Moves) / sizeof(kLevel50Moves[0]); i++) {
            if (kLevel50Moves[i].species == species) {
                return kLevel50Moves[i].moves;
            }
        }
    }
    return kMoves[species];
}

uint8_t* Port_EasyRentals_Table(uint8_t* table) {
    static u8 easy[RENTAL_TABLE_SIZE];
    s32 i;

    if (table == NULL || !Port_Enh_EasyRentalsEnabled() || table[0] > RENTAL_MAX_ROWS) {
        return table;
    }
    memcpy(easy, table, RENTAL_ROWS + table[0] * RENTAL_ROW_SIZE);
    for (i = 0; i < easy[0]; i++) {
        u8* row = easy + RENTAL_ROWS + i * RENTAL_ROW_SIZE;
        if (row[RENTAL_SPECIES] > 0 && row[RENTAL_SPECIES] < SPECIES_COUNT) {
            memcpy(row + RENTAL_MOVES, MovesFor(row[RENTAL_SPECIES], row[RENTAL_LEVEL]), 4);
        }
    }
    return easy;
}
