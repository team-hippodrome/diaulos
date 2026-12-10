// Extra castle trainers: PROTOTYPE (a feasibility test for the "Gym Leader Castle as a cup" idea, not an enhancement
// yet). With DIAULOS_TEST_EARL=1 in the environment, Bird Keeper Matt (Gym Leader Castle, Violet Gym, battle-prep
// table 13 row 0) becomes EARL: a new name, a new text group (dialogue with <FACE> tags) and a new trainer picture
// built at run time from the ROM's own Academy art of Earl, plus a placeholder team.
//
// Everything that makes a castle trainer comes from data the game already looks up by number:
// - the row (battle-prep table, ROM archive 0xB; 0x98 bytes: class + 1, name + 1, -, text group, count, -, -, -,
//   six packed Pokémon of 24 bytes, see harder_rival.c), read by fragment21 (the castle list) and fragment20
//   (battle prep);
// - the name: text file 42 entry name - 1; the class: text file 41 entry class - 1;
// - the dialogue: text file 0x4C + group (40 lines; line 0's <FACE,file,expr> tag picks the picture);
// - the picture: trainer picture archive (ROM archive 0xF) file, expression (func_8004E0F0).
// So a new trainer needs: a row, a name entry past file 42's end, a text group past the archive's end (0x4C + 0xFF =
// 331, the archive has 331 files) and a picture file past archive 0xF's end (67 files). The hooks below answer for
// those numbers and leave every real one alone.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "main_pool.h"
#include "36220.h"

#include "enhancements/enhancements.h"

#define ROW_SIZE 0x98
#define MON_SIZE 24
#define PICTURE_BYTES 0x2008
#define PICTURE_HEADER 8
#define PICTURE_W 64

#define EXTRA_TABLE 13      // Violet Gym: row 0 Bird Keeper Matt, row 1 Falkner
#define EXTRA_ROW 0
#define EXTRA_GROUP 0xFF    // text file 0x4C + 0xFF = 331, one past the text archive's last file
#define EXTRA_NAME 200      // text file 42 entry 199 (the file has 106)
#define EXTRA_CLASS 17      // text file 41 entry 16: TEACHER
#define EXTRA_PICTURE 67    // trainer picture archive: one past its 67 files
#define TEXT_TRAINER_LINES 0x4C
#define TRAINER_LINE_COUNT 40

// Earl's art: texture archive (ROM archive 1) file 156, image 2 (180 x 107 RGBA5551, Earl from the waist up, as the
// Academy's lesson screens show him). The square around his head and shoulders is scaled into the picture's inside.
#define EARL_TEXTURE_FILE 156
#define EARL_TEXTURE_IMAGE 2
#define EARL_CROP_X 52
#define EARL_CROP_Y 0
#define EARL_CROP_SIZE 90
// The frame: every trainer picture carries the same 3-pixel grey frame; it is taken from Red's (file 49, which has
// one expression) and only the inside (58 x 58 at 3, 3) is replaced.
#define FRAME_PICTURE 49
#define FRAME_INSET 3
#define INSIDE (PICTURE_W - 2 * FRAME_INSET)

extern void* BinArchive_Open(void* romStart, void* romEnd, s32 mode, s32 noCache);
extern void* func_80004B4C(void* archive, s32 file_number);
extern u8* func_8004E0F0(u8* destination, s32 id, s32 index);

static s32 sEnabled = -1;

static s32 Enabled(void) {
    if (sEnabled < 0) {
        const char* v = getenv("DIAULOS_TEST_EARL");
        sEnabled = v != NULL && v[0] != '\0' && v[0] != '0';
    }
    return sEnabled;
}

// ---- the row ----

enum {
    SP_PIKACHU = 25, SP_PSYDUCK = 54, SP_SLOWPOKE = 79, SP_DODRIO = 85, SP_CLEFAIRY = 35, SP_SNORLAX = 143,
    MV_POUND = 1, MV_DOUBLESLAP = 3, MV_THUNDERSHOCK = 84, MV_THUNDER_WAVE = 86, MV_QUICK_ATTACK = 98,
    MV_SCRATCH = 10, MV_WATER_GUN = 55, MV_CONFUSION = 93, MV_DISABLE = 50, MV_HEADBUTT = 29, MV_GROWL = 45,
    MV_PECK = 64, MV_FURY_ATTACK = 31, MV_DRILL_PECK = 65, MV_TRI_ATTACK = 161, MV_SING = 47, MV_MINIMIZE = 107,
    MV_METRONOME = 118, MV_BODY_SLAM = 34, MV_REST = 156, MV_AMNESIA = 133,
};

typedef struct ExtraMon {
    u8 species;
    u8 moves[4];
} ExtraMon;

// Placeholder team (Julius: placeholder teams are fine for the test): six Pokémon at level 50 with plain moves.
static const ExtraMon kEarlTeam[6] = {
    { SP_PIKACHU, { MV_THUNDERSHOCK, MV_THUNDER_WAVE, MV_QUICK_ATTACK, MV_DOUBLESLAP } },
    { SP_PSYDUCK, { MV_WATER_GUN, MV_CONFUSION, MV_DISABLE, MV_SCRATCH } },
    { SP_SLOWPOKE, { MV_WATER_GUN, MV_CONFUSION, MV_HEADBUTT, MV_GROWL } },
    { SP_DODRIO, { MV_DRILL_PECK, MV_TRI_ATTACK, MV_FURY_ATTACK, MV_PECK } },
    { SP_CLEFAIRY, { MV_SING, MV_MINIMIZE, MV_METRONOME, MV_POUND } },
    { SP_SNORLAX, { MV_BODY_SLAM, MV_REST, MV_AMNESIA, MV_HEADBUTT } },
};

static void PutBE16(u8* p, u16 v) {
    p[0] = v >> 8;
    p[1] = v & 0xFF;
}

// fragment21 (castle list) and fragment20 (battle prep) after they load battle-prep table `file`.
void Port_ExtraTrainers_PatchTable(u8* table, s32 file) {
    u8* row;
    s32 i, j;
    if (!Enabled() || table == NULL || file != EXTRA_TABLE || table[0] <= EXTRA_ROW) {
        return;
    }
    row = table + 4 + EXTRA_ROW * ROW_SIZE;
    if (row[3] == EXTRA_GROUP) {
        return; // (a cached copy, already patched)
    }
    row[0] = EXTRA_CLASS;
    row[1] = EXTRA_NAME;
    // row[2] (unknown, per trainer) is kept
    row[3] = EXTRA_GROUP;
    row[4] = 6;
    for (i = 0; i < 6; i++) {
        u8* m = row + 8 + i * MON_SIZE;
        memset(m, 0, MON_SIZE);
        m[0] = 50;
        m[1] = kEarlTeam[i].species;
        for (j = 0; j < 4; j++) {
            m[4 + j] = kEarlTeam[i].moves[j];
        }
        m[9] = 0x80; // happiness, as the castle's own rows
        for (j = 0; j < 5; j++) {
            PutBE16(m + 10 + j * 2, 20000);
        }
        PutBE16(m + 20, 0x8888);
    }
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] extra trainers: table %d row %d is now EARL\n", file, EXTRA_ROW);
    }
}

// ---- text ----

// Earl's lines: a trainer's text file has 40 entries in fixed roles (Bird Keeper Matt's, file 77, as the model):
// 0-2 greetings, 3-7 sending a Pokémon out (#26 = its name), 8-10 calling it back, 11-20 reactions in battle, 21-25
// remarks, 26-32 after the match, 33-38 the six Pokémon's nicknames, 39 the face tag alone. Earl never battles in
// the game, so these are new placeholder lines; the face tag names the new picture file.
#define EARL_FACE "<FACE,67,0>"
static const char* const kEarlLines[TRAINER_LINE_COUNT] = {
    EARL_FACE "Greetings! I'm EARL! Today's lesson is a\nbattle! Let's get started!",
    EARL_FACE "Class is in session! Show me what you've\nlearned!",
    EARL_FACE "Ho ho! A practical exam! I love these!",
    EARL_FACE "Your turn to teach, #26!",
    EARL_FACE "Show them the basics, #26!",
    EARL_FACE "Go, #26!",
    EARL_FACE "Now, #26! Remember your lessons!",
    EARL_FACE "Front and center, #26!",
    EARL_FACE "Back to your seat, #26!",
    EARL_FACE "#26, come back!",
    EARL_FACE "That's enough for now! Return, #26!",
    EARL_FACE "Well done, #26! Top marks!",
    EARL_FACE "Oh, my! That was not in the lesson plan!",
    EARL_FACE "Hmm. A lesson for me, too.",
    EARL_FACE "Ho ho! Type matchups, #26! Just as I taught!",
    EARL_FACE "A critical hit?! Oh, dear!",
    EARL_FACE "Oh, my. How disappointing!",
    EARL_FACE "Good one, #26!",
    EARL_FACE "Uh-oh... That won't do!",
    EARL_FACE "Ho ho ho!",
    EARL_FACE "What?! Why?!",
    EARL_FACE "Remember: type matchups are the basics!",
    EARL_FACE "Status conditions can turn a battle around!",
    EARL_FACE "Always think about your next move!",
    EARL_FACE "Clever, #26!",
    EARL_FACE "Splendid! You have studied well!",
    EARL_FACE "Perhaps you should come back to the ACADEMY.",
    EARL_FACE "Your POK\xE9MON have learned a great deal!",
    EARL_FACE "Class dismissed!",
    EARL_FACE "FALKNER is a lot tougher than I am.",
    EARL_FACE "Ho ho! The student surpasses the teacher!",
    EARL_FACE "A fine match! Shall we have another lesson?",
    EARL_FACE "Oh, dear. I expected a better battle.",
    "PIKACHU", "PSYDUCK", "SLOWPOKE", "DODRIO", "CLEFAIRY", "SNORLAX",
    EARL_FACE,
};

// The string for text file `file`, entry `entry`, if it is one of ours; NULL otherwise.
const char* Port_ExtraTrainers_Text(s32 file, s32 entry) {
    if (!Enabled()) {
        return NULL;
    }
    if (file == 42 && entry == EXTRA_NAME - 1) {
        return "EARL";
    }
    if (file == TEXT_TRAINER_LINES + EXTRA_GROUP && entry >= 0 && entry < TRAINER_LINE_COUNT) {
        return kEarlLines[entry];
    }
    return NULL;
}

// The number of strings in text file `file` if it is one of ours; 0 otherwise.
s32 Port_ExtraTrainers_TextCount(s32 file) {
    return Enabled() && file == TEXT_TRAINER_LINES + EXTRA_GROUP ? TRAINER_LINE_COUNT : 0;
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

    frame = func_8004E0F0(NULL, FRAME_PICTURE, 0);
    if (frame == NULL) {
        return 0;
    }
    memcpy(sPicture, frame, PICTURE_BYTES);
    main_pool_try_free(frame);

    archive = BinArchive_Open((void*)(uintptr_t)func_800356CC(1), 0, 1, 0);
    if (archive == NULL) {
        return 0;
    }
    file = func_80004B4C(archive, EARL_TEXTURE_FILE);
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
        fprintf(stderr, "[enh] extra trainers: EARL picture built from texture %d/%d (%dx%d)\n", EARL_TEXTURE_FILE,
                EARL_TEXTURE_IMAGE, w, h);
    }
    return 1;
}

// func_8004E0F0: picture `id`, expression `index` if it is one of ours (copied to `destination`, or a new pool block
// when NULL; *handled set); untouched otherwise.
u8* Port_ExtraTrainers_Picture(u8* destination, s32 id, s32 index, s32* handled) {
    *handled = 0;
    if (!Enabled() || id != EXTRA_PICTURE) {
        return NULL;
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
