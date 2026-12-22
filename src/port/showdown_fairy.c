// The Fairy type in the battle's menus, for battles under rules that have it (showdown_rules.cpp). The game's type
// labels are 32x9 pictures of its texture file 0x24 (FIRE and the others: white letters with a black edge on the type's
// colour); this one is made here in their manner.
#include "global.h"
#include "fragments/battle_engine/fragment79.h"

#include "showdown_battle.h"

#define LABEL_WIDTH 32
#define LABEL_HEIGHT 9
#define LABEL_FILE 0x24
#define LABEL_FIRE 6

static const char* const kLetters[7] = {
    "OOOO      O         ",
    "O                   ",
    "O    OOO  O O O O  O",
    "OOO     O O OO  O  O",
    "O     OOO O O    OOO",
    "O    O  O O O      O",
    "O     OOO O O   OOO ",
};
static const u8 kColor[3] = { 240, 150, 190 };

static s32 Letter(s32 x, s32 y) {
    x -= 5;
    y -= 1;
    return y >= 0 && y < 7 && x >= 0 && x < 20 && kLetters[y][x] == 'O';
}

static u8 Texel(s32 x, s32 y) {
    s32 dx, dy;
    if (Letter(x, y)) {
        return 0xF; // white
    }
    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            if (Letter(x + dx, y + dy)) {
                return 1; // black
            }
        }
    }
    return 0; // nothing
}

void Port_ShowdownBattle_FairyColor(u8 alpha) {
    ParticleGfx_SetPrimColor_fragment79(kColor[0], kColor[1], kColor[2], alpha);
}

void Port_ShowdownBattle_DrawFairyLabel(s16 x, s16 y) {
    static u64 sLabel[1 + LABEL_WIDTH * LABEL_HEIGHT / 16]; // the game's texture: 8 bytes of header, then IA4
    u8* texels = (u8*)&sLabel[1];
    if (sLabel[0] == 0) {
        const void* fire = func_8004C990(LABEL_FILE, LABEL_FIRE);
        s32 i, j;
        if (fire == NULL) {
            return;
        }
        for (j = 0; j < LABEL_HEIGHT; j++) {
            for (i = 0; i < LABEL_WIDTH; i += 2) {
                s32 at = i / 2;
                if (j & 1) { // the game's textures have every other line's words swapped for the N64's texture memory
                    at ^= 4;
                }
                texels[j * (LABEL_WIDTH / 2) + at] = (u8)(Texel(i, j) << 4 | Texel(i + 1, j));
            }
        }
        memcpy(&sLabel[0], fire, 8);
    }
    Port_ShowdownBattle_FairyColor(0xFF);
    func_8004D19C(x, y, sLabel, 0, 0);
}
