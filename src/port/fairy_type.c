// The Fairy type on the screen, for the battle rules that have it (rules/types.c). The games have no picture of it. Their
// labels in battle are 32x9 pictures of texture file 0x24 (FIRE and the others: white letters with a black edge, drawn
// on the type's colour); the one here is made in their manner.
#include "global.h"
#include "fragments/battle_engine/fragment79.h"

#include "fairy_type.h"

#define LABEL_WIDTH 32
#define LABEL_HEIGHT 9
#define LABEL_FILE 0x24
#define LABEL_FIRE 6

const u8 Port_FairyColor[3] = { 255, 145, 215 };

static const char* const kLetters[7] = {
    "OOOO      O         ",
    "O                   ",
    "O    OOO  O O O O  O",
    "OOO     O O OO  O  O",
    "O     OOO O O    OOO",
    "O    O  O O O      O",
    "O     OOO O O   OOO ",
};

static s32 Letter(s32 x, s32 y) {
    x -= 5;
    y -= 1;
    return y >= 0 && y < 7 && x >= 0 && x < 20 && kLetters[y][x] == 'O';
}

static u8 Texel(s32 x, s32 y) {
    s32 dx, dy;

    if (Letter(x, y)) return 0xF; // white
    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            if (Letter(x + dx, y + dy)) return 1; // black
        }
    }
    return 0; // nothing
}

void Port_Fairy_SetColor(u8 alpha) {
    BattleUi_SetPrimColor(Port_FairyColor[0], Port_FairyColor[1], Port_FairyColor[2], alpha);
}

void Port_Fairy_DrawLabel(s16 x, s16 y) {
    static u64 sLabel[1 + LABEL_WIDTH * LABEL_HEIGHT / 16]; // the game's texture: 8 bytes of header, then IA4
    u8* texels = (u8*)&sLabel[1];

    if (sLabel[0] == 0) {
        const void* fire = ResourceManager_GetTexture(LABEL_FILE, LABEL_FIRE);
        s32 i, j;

        if (fire == NULL) return;
        for (j = 0; j < LABEL_HEIGHT; j++) {
            for (i = 0; i < LABEL_WIDTH; i += 2) {
                s32 at = i / 2;

                if (j & 1) at ^= 4; // every other line's words are swapped for the N64's texture memory
                texels[j * (LABEL_WIDTH / 2) + at] = (u8)(Texel(i, j) << 4 | Texel(i + 1, j));
            }
        }
        memcpy(&sLabel[0], fire, 8);
    }
    Port_Fairy_SetColor(0xFF);
    Texture_Draw(x, y, sLabel, 0, 0);
}

// The menus' pictures of the types, in texture file 0x14C, are 20x20 (16 bits a pixel): one or two letters on a button
// in the type's colour. Fairy's is the grey one of Normal in Fairy's colour, with other letters.
#define ICON_FILE 0x14C
#define ICON_NORMAL 12
#define ICON_SIZE 20
#define GREY_BUTTON 19 // of 31: the button, the letters and their shadow in Normal's
#define GREY_LETTER 31
#define GREY_SHADOW 15

static const char* const kIconLetters[10] = {
    "OOOOOO       ",
    "OOOOOO       ",
    "OO           ",
    "OO     OOOO  ",
    "OOOOO     OO ",
    "OOOOO  OOOOO ",
    "OO    OO  OO ",
    "OO    OO  OO ",
    "OO    OO  OO ",
    "OO     OOOOO ",
};

static s32 IconLetter(s32 x, s32 y) {
    x -= 4;
    y -= 4;
    return y >= 0 && y < 10 && x >= 0 && x < 13 && kIconLetters[y][x] == 'O';
}

// one of the three colours, of 31: Fairy's at the button's grey, black at 0 and white at the letters'
static s32 Tinted(s32 grey, s32 i) {
    s32 full = Port_FairyColor[i] >> 3;

    if (grey <= GREY_BUTTON) return full * grey / GREY_BUTTON;
    return full + (31 - full) * (grey - GREY_BUTTON) / (GREY_LETTER - GREY_BUTTON);
}

void* Port_Fairy_Icon(void) {
    static u64 sIcon[1 + ICON_SIZE * ICON_SIZE / 4]; // as above: a header, then the pixels
    u8* to = (u8*)&sIcon[1];
    s32 x, y;

    if (sIcon[0] == 0) {
        const u8* normal = ResourceManager_GetTexture(ICON_FILE, ICON_NORMAL);

        if (normal == NULL) return NULL;
        for (y = 0; y < ICON_SIZE; y++) {
            for (x = 0; x < ICON_SIZE; x++) {
                s32 at = (y * ICON_SIZE + x) * 2 ^ (y & 1 ? 4 : 0);
                u16 pixel = (u16)(normal[8 + at] << 8 | normal[8 + at + 1]);
                s32 grey = pixel >> 6 & 31;

                if (x != 0 && y != 0 && x != ICON_SIZE - 1 && y != ICON_SIZE - 1) { // the black edge stays
                    if (x >= 4 && x < 17 && y >= 3 && y < 16) {
                        grey = IconLetter(x, y) ? GREY_LETTER : IconLetter(x - 1, y - 1) ? GREY_SHADOW : GREY_BUTTON;
                    }
                    pixel = (u16)(Tinted(grey, 0) << 11 | Tinted(grey, 1) << 6 | Tinted(grey, 2) << 1 | (pixel & 1));
                }
                to[at] = (u8)(pixel >> 8);
                to[at + 1] = (u8)pixel;
            }
        }
        memcpy(&sIcon[0], normal, 8);
    }
    return sIcon;
}
