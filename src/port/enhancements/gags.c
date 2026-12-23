// The gags (gags.h; hippodrome-utils docs/specs/GAGS.md): the game side of the joke "enhancements". Compiled with the
// game code, since Metronome Mode reads the battle engine's blocks, but kept in the port.
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "moves.h"
#include "variables.h"
#include "fragments/battle_engine/fragment79.h"

#include "DiaulosPort.h"
#include "enhancements/gags.h"
#include "showdown_battle.h"

// ---- Baldtres ----

#define SPECIES_MOLTRES 146

int32_t Port_Gags_HidesFlame(int32_t model_id) {
    return model_id == SPECIES_MOLTRES && Port_Enh_BaldtresEnabled();
}

// ---- Metronome Mode ----

int32_t Port_Gags_MetronomeMode(void) {
    if (!Port_Enh_MetronomeModeEnabled() || D_841951F0 == NULL) {
        return 0;
    }
    return D_8419A0A0[0] == 0 && D_841951F0[0x9C2] != 2 && !Port_MoveDebug_Active() &&
           !Port_ShowdownBattle_Active();
}

// ---- Missingno Rental ----

#define TYPE_NORMAL 0
#define TYPE_FLYING 2

// The rental table: a count, padding to 4, then 0x18-byte rows
#define RENTAL_ROWS 4
#define RENTAL_ROW_SIZE 0x18
#define RENTAL_SPECIES 1 // in a row; its level is at 0 and its Stat Exp. and DVs from 0xA
#define RENTAL_ITEM 2
#define RENTAL_MOVES 4
#define RENTAL_PP_UPS 8
#define RENTAL_MAX_ROWS 254 // what a row of the rental list holds (Fragment14RentalRow)

const char Port_Gags_MissingnoName[] = "MISSINGNO.";

// HP, Attack, Defense, Speed, Special Attack, Special Defense
static const u8 kBaseStats[6] = { 33, 136, 0, 29, 6, 6 };
static const u8 kMoves[4] = { WATER_GUN, SKY_ATTACK, PAY_DAY, BIND };

int32_t Port_Gags_IsMissingno(int32_t species) {
    return species == MISSINGNO_SPECIES && Port_Enh_MissingnoRentalEnabled();
}

uint8_t Port_Gags_MissingnoBaseStat(int32_t stat) {
    return (stat >= 0 && stat < 6) ? kBaseStats[stat] : 0;
}

uint8_t Port_Gags_MissingnoType(int32_t slot) {
    return slot == 0 ? TYPE_FLYING : TYPE_NORMAL;
}

int32_t Port_Gags_MissingnoKnows(int32_t move) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (kMoves[i] == move) {
            return 1;
        }
    }
    return 0;
}

uint8_t* Port_Gags_RentalTable(uint8_t* table) {
    static u8 extended[RENTAL_ROWS + RENTAL_MAX_ROWS * RENTAL_ROW_SIZE];
    s32 count;
    u8* row;

    if (table == NULL || !Port_Enh_MissingnoRentalEnabled()) {
        return table;
    }
    count = table[0];
    if (count < 1 || count >= RENTAL_MAX_ROWS) {
        return table;
    }
    memcpy(extended, table, RENTAL_ROWS + count * RENTAL_ROW_SIZE);
    extended[0] = count + 1;
    row = extended + RENTAL_ROWS + count * RENTAL_ROW_SIZE;
    // the level, happiness, Stat Exp. and DVs are the table's own: those of its first rental
    memcpy(row, extended + RENTAL_ROWS, RENTAL_ROW_SIZE);
    row[RENTAL_SPECIES] = MISSINGNO_SPECIES;
    row[RENTAL_ITEM] = 0;
    memcpy(row + RENTAL_MOVES, kMoves, sizeof(kMoves));
    row[RENTAL_PP_UPS] = 0;
    return extended;
}

extern u8 func_80073450(u8 species);  // game/src/74020.c
extern void* func_8004B7A4(s32 species); // game/src/4C2E0.c: a species' name

uint8_t Port_Gags_NameRank(uint8_t species) {
    s32 i, rank = 0;

    if (!Port_Gags_IsMissingno(species)) {
        return func_80073450(species);
    }
    for (i = 1; i < MISSINGNO_SPECIES; i++) {
        const char* name = func_8004B7A4(i);
        if (name != NULL && strcmp(name, Port_Gags_MissingnoName) < 0 && func_80073450(i) > rank) {
            rank = func_80073450(i);
        }
    }
    return rank;
}

// ---- the glitched textures ----

#define GLITCH_ADJUSTMENT 0x4E6F804Du // hue "No", saturation step -128 (never used by the game), brightness step 'M'

// Four shades, light to dark, as a Game Boy picture has
static const u8 kShades[4][3] = { { 255, 239, 255 }, { 247, 181, 140 }, { 132, 115, 156 }, { 25, 16, 16 } };

uint32_t Port_Gags_GlitchAdjustment(void) {
    return GLITCH_ADJUSTMENT;
}

int32_t Port_Gags_IsGlitch(uint32_t adjustment) {
    return adjustment == GLITCH_ADJUSTMENT;
}

// A fixed scramble, so the picture is the same every time
static u32 Hash(u32 v) {
    v = (v ^ 0x4D4E4F2E) * 0x9E3779B1u;
    v = (v ^ (v >> 15)) * 0x85EBCA6Bu;
    return v ^ (v >> 13);
}

// The shade (0 light .. 3 dark) of a texel of the original picture
static s32 ShadeAt(const u8* texel, s32 bytes) {
    s32 r, g, b, light;
    if (bytes == 2) {
        u16 v = (texel[0] << 8) | texel[1];
        r = ((v >> 11) & 31) << 3;
        g = ((v >> 6) & 31) << 3;
        b = ((v >> 1) & 31) << 3;
    } else {
        r = texel[0];
        g = texel[1];
        b = texel[2];
    }
    light = (r * 77 + g * 150 + b * 29) >> 8;
    return 3 - (light >> 6);
}

void Port_Gags_GlitchTexture(uint8_t* texels, int32_t width, int32_t height, int32_t bytes) {
    s32 size = width * height * bytes;
    s32 zoom = width * height >= 0x800 ? 2 : 1; // the model's big textures get their tiles at double size
    s32 tile = 8 * zoom;
    s32 columns = (width + tile - 1) / tile;
    s32 rows = (height + tile - 1) / tile;
    u8* original;
    s32 x, y;

    if (texels == NULL || size <= 0 || (original = malloc(size)) == NULL) {
        return;
    }
    memcpy(original, texels, size);
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            u8* out = texels + (y * width + x) * bytes;
            u32 h = Hash((y / tile) * columns + x / tile);
            s32 sx = x, sy = y, shade;

            if ((h & 7) < 4) { // a tile of garbage: two bit planes, each line drawn twice
                u32 line = Hash(h + y % tile / zoom / 2);
                s32 bit = x % tile / zoom;
                shade = ((line >> bit) & 1) | (((line >> (bit + 8)) & 1) << 1);
            } else {
                if ((h & 7) < 6) { // another tile of the picture
                    sx = (h >> 8) % columns * tile + x % tile;
                    sy = (h >> 16) % rows * tile + y % tile;
                    if (sx >= width) sx = x;
                    if (sy >= height) sy = y;
                }
                shade = ShadeAt(original + (sy * width + sx) * bytes, bytes);
            }
            if (bytes == 2) {
                u16 v = ((kShades[shade][0] >> 3) << 11) | ((kShades[shade][1] >> 3) << 6) |
                        ((kShades[shade][2] >> 3) << 1) | (out[1] & 1);
                out[0] = v >> 8;
                out[1] = v;
            } else {
                memcpy(out, kShades[shade], 3);
            }
        }
    }
    free(original);
}
