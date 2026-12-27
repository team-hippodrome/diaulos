// The Japanese My Room decorations (japanese_decor.h).
#include "global.h"
#include "72540.h"
#include "585D0.h"
#include "fragments/my_room/fragment13.h"
#include "enhancements/enhancements.h"
#include "enhancements/japanese_decor.h"
#include "language_rom.h"
#include "DiaulosPort.h" // Port_FlashFilePath
#include "hippodrome/hue_choice.h"
#include <stdio.h>

#define PLACED_SHIFT 4 // the stored value: bits 0-3 owned, bits 4-7 in the room

static const JpDecor kDecor[JP_DECOR_COUNT] = {
    // in the order of language_rom.cpp's kJapaneseDecorations
    { 13, 18, "PORT_DECOR_PIPPI_POSTER" },
    { 14, 19, "PORT_DECOR_PURIN_POSTER" },
};

// After the posters there: the consoles of the My Room console setting
#define CONSOLE_COUNT 2
static const struct {
    u8 value;
    const char* name;
} kConsoles[CONSOLE_COUNT] = { { 21, "PORT_DECOR_FAMICOM" }, { 22, "PORT_DECOR_SUPER_FAMICOM" } };

static hu_hue_store* sStore; // a small id -> number store in a crash-safe file; nothing here is a hue
static char sPath[1024];
extern u8 func_8005D92C(s32); // 585D0.c: a Game Boy save's version (5 Gold, 6 Silver, 7 Crystal)

const JpDecor* Port_JpDecor_Get(int which) {
    return &kDecor[which];
}

const char* Port_JpDecor_Name(int which) {
    if (which < 0 || which >= JP_DECOR_COUNT + CONSOLE_COUNT) {
        return "";
    }
    return Port_GameTextString(which < JP_DECOR_COUNT ? kDecor[which].name : kConsoles[which - JP_DECOR_COUNT].name);
}

int Port_JpDecor_CanDrop(void) {
    return Port_Enh_MysteryGiftRollFixEnabled() && Port_JapaneseDecorationsFromRom();
}

static hu_hue_store* Store(void) {
    if (sStore == NULL) {
        hu_hue_io r;

        sStore = hu_hue_store_new();
        snprintf(sPath, sizeof sPath, "%s.jpdecor", Port_FlashFilePath());
        r = hu_hue_load(sStore, sPath);
        if (r == HU_HUE_CORRUPT || r == HU_HUE_IO_ERROR) {
            char bad[1040]; // kept, so the next write does not lose what was in it

            snprintf(bad, sizeof bad, "%s.bad", sPath);
            remove(bad);
            rename(sPath, bad);
            fprintf(stderr, "[decor] %s could not be read (%d), kept as %s\n", sPath, (int)r, bad);
        }
    }
    return sStore;
}

// A Game Boy save: its version and trainer ID
static hu_hue_id SaveId(int slot) {
    s32 metadata[4];
    u16 trainer;
    u8 head[5];

    GbSave_GetTrainerIdAndName(slot, metadata);
    trainer = *(u16*)metadata;
    head[0] = HU_GAME_STADIUM_2;
    head[1] = 'R';
    head[2] = func_8005D92C(slot);
    head[3] = (u8)(trainer >> 8);
    head[4] = (u8)trainer;
    return hu_hue_id_of(head, sizeof head);
}

static int Bits(int slot) {
    int16_t bits = 0;

    return hu_hue_get(Store(), SaveId(slot), &bits) ? bits : 0;
}

static void SetBits(int slot, int bits) {
    if (bits == Bits(slot)) {
        return;
    }
    hu_hue_set(Store(), SaveId(slot), (int16_t)bits);
    if (hu_hue_save(Store(), sPath) != HU_HUE_OK) {
        fprintf(stderr, "[decor] could not write %s\n", sPath);
    }
}

int Port_JpDecor_Owned(int slot, int which) {
    return (Bits(slot) >> which) & 1;
}

void Port_JpDecor_SetOwned(int slot, int which) {
    SetBits(slot, Bits(slot) | (1 << which));
}

// The Japanese decoration that `value` stands for, when this save has it and it can be drawn; else -1
static int WhichOf(int slot, int value) {
    int which;

    for (which = 0; which < JP_DECOR_COUNT; which++) {
        if (kDecor[which].value == value) {
            return Port_JapaneseDecorationsFromRom() && Port_JpDecor_Owned(slot, which) ? which : -1;
        }
    }
    return -1;
}

int Port_JpDecor_Placed(int slot, int value) {
    int which = WhichOf(slot, value);

    return which >= 0 && ((Bits(slot) >> (PLACED_SHIFT + which)) & 1);
}

void Port_JpDecor_SetPlaced(int slot, int value, int japanese) {
    int which = WhichOf(slot, value);
    int bit;

    if (which < 0) {
        return; // without the Japanese ROM the choice is kept for when it is back
    }
    bit = 1 << (PLACED_SHIFT + which);
    SetBits(slot, japanese ? Bits(slot) | bit : Bits(slot) & ~bit);
}

// The console of `value` (JP_DECOR_COUNT on) when the setting makes it a Japanese one; else -1
static int ConsoleOf(int value) {
    int i;

    for (i = 0; i < CONSOLE_COUNT; i++) {
        if (kConsoles[i].value == value) {
            return Port_JapaneseDecorationsFromRom() && Port_Enh_MyRoomConsoleJapanese() ? JP_DECOR_COUNT + i : -1;
        }
    }
    return -1;
}

static void MakeJapanese(struct Fragment13GroupItem* item, int which, void* models) {
    item->opaque[0] = 0; // N64 byte order: the model's resource id
    item->opaque[1] = (u8)(PORT_JP_DECOR_MODEL_FIRST + which);
    item->labelIndex = (s16)(JP_DECOR_ITEM + which);
    func_80071984(models, PORT_JP_DECOR_MODEL_FIRST + which);
}

void Port_JpDecor_EnterRoom(int slot, void* models) {
    static struct Fragment13GroupItem sItems[8][32]; // the furniture spots' items with the Japanese ones
    static struct Fragment13GroupItem* sRomItems[8];
    static u16 sRomCount[8];
    int group;
    int i;

    for (group = 0; group < 8; group++) {
        struct Fragment13GroupAnchor* spot = &D_82407370[group];
        int count = 0;
        int changed = 0;

        if (spot->items != sItems[group]) {
            sRomItems[group] = spot->items;
            sRomCount[group] = spot->count;
        }
        spot->items = sRomItems[group];
        spot->count = sRomCount[group];
        if (sRomCount[group] + JP_DECOR_COUNT > 32) {
            continue;
        }
        for (i = 0; i < sRomCount[group]; i++) {
            struct Fragment13GroupItem* item = &sItems[group][count++];
            int which;

            *item = sRomItems[group][i];
            which = WhichOf(slot, item->value);
            if (which >= 0) {
                sItems[group][count] = *item;
                MakeJapanese(&sItems[group][count++], which, models);
                changed = 1;
            } else if ((which = ConsoleOf(item->value)) >= 0) {
                MakeJapanese(item, which, models);
                changed = 1;
            }
        }
        if (changed) {
            spot->items = sItems[group];
            spot->count = (u16)count;
        }
    }
}
