// The trainer memory screen (hippodrome-utils docs/specs/TRAINER_MEMORY.md), Stadion's memory_screen.c for Stadium 2:
// on the "Choose from which entry?" dialog (Registered POKéMON / Register POKéMON / Rental Only, fragment14's
// func_8131058C) of a cup or a Gym Leader Castle room, a C button opens a list of its trainers with what the player has
// learned about each: its name once reached, its team, the moves seen and the speed estimates. D-pad or C-Up / C-Down
// moves through the list; B, C-Left or C-Right closes it. The dialog keeps running under it, but sees no buttons while
// it is open. The rental list that follows opens it with C-Left (func_8130A044, BETTER_RENTAL_NAVIGATION.md).
//
// This file keeps the screen's state on the game thread and publishes what it shows each frame; memory_screen.cpp
// draws it with ImGui over the game's picture, so nothing of it is left in the game's frame buffer when it closes.
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "controller.h"
#include "main_pool.h"
#include "4420.h"
#include "6AA80.h"
#include "641E0.h"
#include "638E0.h"
#include "36220.h"
#include "47580.h"
#include "audio_cue_dispatch.h"

#include "enhancements/enhancements.h"
#include "enhancements/battle_cards.h"
#include "rules/port_rules.h"

#include <hippodrome/speed_estimate.h>
#include <hippodrome/trainer_memory.h>
#include <hippodrome/window_anim.h>

#define MS_BTN_A 0x8000
#define MS_BTN_B 0x4000
#define MS_BTN_DUP 0x0800
#define MS_BTN_DDOWN 0x0400
#define MS_BTN_CUP 0x0008
#define MS_BTN_CDOWN 0x0004
#define MS_BTN_CLEFT 0x0002
#define MS_BTN_CANY 0x000F

// Audio_PlayCue's sounds: 1 the cursor moving and 3 backing out (as the dialog plays them, func_8131058C), 2 the
// confirm the menus play on A (fragment10, fragment68). (5, the sound the dialog plays when it comes up, sounds like
// an error beep when the screen opens.)
#define SFX_SCROLL 1
#define SFX_OPEN 2
#define SFX_BACK 3

#define TEXT_SPECIES_NAMES 0 // Text_GetString table: entry species - 1
#define TEXT_MOVE_NAMES 6    // entry move - 1
#define SPECIES_MAX 251
#define MOVE_MAX 251
#define ITEM_MAX 255

// The trainer sets (BattleSetup_GetTrainerSetForRoom's numbers) are files of ROM archive 0xB: a count byte, then the trainers' 0x98-byte
// records from +4, in the order they are met (D_8009DF70 unk_12). A record's byte 3 is its text group: text table
// 0x4C + group holds its lines, the first of them its picture (as the castle's trainer list reads it, fragment21).
// Each set is read once.
#define TRAINER_SETS (72 + 10) // the archive's 72, then the castle Cup format's 5 cups x 2 rounds (glc_cups.c)
#define TRAINER_RECORD 0x98
#define TRAINER_TEXT_GROUP 3
#define TEXT_TRAINER_LINES 0x4C
typedef struct TrainerSet {
    s16 count; // 0 = not read yet, -1 none
    u8 textGroup[PORT_MEM_ROWS];
} TrainerSet;
static TrainerSet sSets[TRAINER_SETS];

static const TrainerSet* ReadSet(s32 set) {
    void* archive;
    u8* table;
    s32 i;
    if (set < 0 || set >= TRAINER_SETS) return NULL;
    if (sSets[set].count == 0) {
        sSets[set].count = -1;
        archive = BinArchive_Open((void*)(uintptr_t)RomTable_GetArchiveAddress(0xB), 0, 1, 0);
        if (archive != NULL) {
            // (Port_GlcCup_LoadTable builds the Cup format's tables, numbers 72-81, and reads every other one)
            table = Port_GlcCup_LoadTable(archive, set);
            if (table != NULL) {
                if (table[0] > 0 && table[0] <= PORT_MEM_ROWS) {
                    sSets[set].count = table[0];
                    for (i = 0; i < table[0]; i++) {
                        sSets[set].textGroup[i] = table[4 + i * TRAINER_RECORD + TRAINER_TEXT_GROUP];
                    }
                }
                main_pool_try_free(table);
            }
            main_pool_try_free(archive);
        }
    }
    return sSets[set].count > 0 ? &sSets[set] : NULL;
}

// The trainer's picture: its first line names it (picture file, index; Text_GetFaceTagArgs reads the pair), which
// ResourceManager_LoadTrainerImage loads from the pictures archive as an 8-byte header and RGBA16 pixels. Handed to the overlay as RGBA8
// under (file << 8 | index); -1 none.
#define PICTURE_HEADER 8
extern s32 func_8004C4B0(s32 table);
extern u8* ResourceManager_LoadTrainerImage(u8* destination, s32 id, s32 index);

// ResourceManager_LoadTrainerImage reads the pictures from the resource manager's slot 9 (ROM archive 0xF), which the screens that show
// them open (ResourceManager_Init flag 0x40); the entry dialog's manager doesn't have it: open it for the load. (The manager
// as 4CC20.c's ResourceManager has it.)
typedef struct PortEnhResourceManager {
    u16 flags;
    void* archives[10];
    intptr_t values[128];
} PortEnhResourceManager;
#define ROM_ARCHIVE_PICTURES 0xF
#define RM_SLOT_PICTURES 9
#define PICTURE_BYTES 0x2008

// The picture copied into `out` (PICTURE_BYTES); 0 if there is none.
static s32 LoadPicture(s32 file, s32 index, u8* out) {
    PortEnhResourceManager* rm = func_8004C4A4();
    void* own = NULL;
    u8* img;
    if (rm == NULL) return 0;
    if (rm->archives[RM_SLOT_PICTURES] == NULL) {
        own = BinArchive_Open((void*)(uintptr_t)RomTable_GetArchiveAddress(ROM_ARCHIVE_PICTURES), 0, 1, 0);
        if (own == NULL) return 0;
        rm->archives[RM_SLOT_PICTURES] = own;
    }
    img = ResourceManager_LoadTrainerImage(NULL, file, index);
    if (img != NULL) {
        memcpy(out, img, PICTURE_BYTES);
        main_pool_try_free(img);
    }
    if (own != NULL) {
        rm->archives[RM_SLOT_PICTURES] = NULL;
        main_pool_try_free(own);
    }
    return img != NULL;
}

// RGBA5551 (big-endian, as the ROM has it) as RGBA8; `swapped`: odd rows stored as LoadBlock leaves them (32-bit words
// swapped in 64-bit pairs, so pixel x of an odd row is at x ^ 2).
static void ToRgba8(const u8* src, s32 w, s32 h, s32 swapped, u8* out) {
    s32 x, y;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            const u8* p = src + (y * w + ((swapped && (y & 1)) ? (x ^ 2) : x)) * 2;
            const u16 px = (u16)((p[0] << 8) | p[1]);
            u8* o = &out[(y * w + x) * 4];
            o[0] = (u8)(((px >> 11) & 0x1F) * 255 / 31);
            o[1] = (u8)(((px >> 6) & 0x1F) * 255 / 31);
            o[2] = (u8)(((px >> 1) & 0x1F) * 255 / 31);
            o[3] = (px & 1) ? 0xFF : 0x00;
        }
    }
}

// The Pokémon icons (the party panels' and the order screen's, Icon_LoadImage): 40 x 40 RGBA5551 from ROM archives 4,
// 0x11 and 0x12 (normal, alternate, Unown's), the resource manager's slots 3 to 5. Opened for the load where the
// manager doesn't have them. Handed to the overlay under PORT_ENH_ICON_ID(species); -1 none.
#define ICON_W 40
#define ICON_BYTES (ICON_W * ICON_W * 2)
#define RM_SLOT_ICONS 3
static const s32 sIconArchives[3] = { 4, 0x11, 0x12 };
extern u8* Icon_LoadImage(u8* destination, s32 id, s32 alternate, s32 variant);

static s32 LoadIcon(u8 species) {
    static u8 icon[ICON_BYTES];
    static u8 rgba[ICON_W * ICON_W * 4];
    PortEnhResourceManager* rm = func_8004C4A4();
    void* own[3] = { NULL, NULL, NULL };
    const s32 id = PORT_ENH_ICON_ID(species);
    s32 i, ok = 1, loaded;
    if (species < 1 || species > SPECIES_MAX || rm == NULL) return -1;
    if (Port_Enh_HasPortrait(id)) return id;
    for (i = 0; i < 3; i++) {
        if (rm->archives[RM_SLOT_ICONS + i] == NULL) {
            own[i] = BinArchive_Open((void*)(uintptr_t)RomTable_GetArchiveAddress(sIconArchives[i]), 0, 1, 0);
            if (own[i] == NULL) ok = 0;
            rm->archives[RM_SLOT_ICONS + i] = own[i];
        }
    }
    loaded = ok && Icon_LoadImage(icon, species, 0, 0) != NULL;
    for (i = 2; i >= 0; i--) { // (freed in the reverse order: the pool's high end is a stack)
        if (own[i] != NULL) {
            rm->archives[RM_SLOT_ICONS + i] = NULL;
            main_pool_try_free(own[i]);
        }
    }
    if (!loaded) return -1;
    ToRgba8(icon, ICON_W, ICON_W, 0, rgba);
    Port_Enh_SetPortrait(id, rgba, ICON_W, ICON_W);
    return id;
}

static s32 LoadPortrait(u8 textGroup) {
    static u8 rgba[PORT_ENH_PORTRAIT_MAX * PORT_ENH_PORTRAIT_MAX * 4];
    s32 file = -1, index = -1, id, w, h;
    static u8 img[PICTURE_BYTES];
    u8* text;
    main_pool_push_state(0x746D7367); // 'tmsg', as the castle does: the table goes with the state
    if (func_8004C4B0(TEXT_TRAINER_LINES + textGroup)) {
        text = Text_GetString(TEXT_TRAINER_LINES + textGroup, 0);
        if (text != NULL) Text_GetFaceTagArgs(&file, &index, text);
    }
    main_pool_pop_state(0x746D7367);
    if (Port_Enh_Log()) fprintf(stderr, "[enh] trainer text group %u: picture %d / %d\n", textGroup, (int)file, (int)index);
    if (file < 0 || index < 0 || file > 0xFFFF || index > 0xFF) return -1;
    id = (file << 8) | index;
    if (Port_Enh_HasPortrait(id)) return id;
    if (!LoadPicture(file, index, img)) return -1;
    w = ((u16*)img)[0];
    h = ((u16*)img)[1];
    if (w <= 0 || h <= 0 || w > PORT_ENH_PORTRAIT_MAX || h > PORT_ENH_PORTRAIT_MAX || w * h * 2 > 0x2000) return -1;
    ToRgba8(img + PICTURE_HEADER, w, h, 1, rgba);
    if (Port_Enh_Log()) fprintf(stderr, "[enh] trainer picture 0x%x / %d: %dx%d\n", file, index, w, h);
    Port_Enh_SetPortrait(id, rgba, w, h);
    return id;
}

static s32 sEntered;
static OSTime sLastFrame;
static s32 sRows;
static hu_tm_key sKeys[PORT_MEM_ROWS];
static s32 sCursor;
static hu_window_anim sAnim;
static s32 sPortrait[PORT_MEM_ROWS]; // each met trainer's picture (LoadPortrait), -1 none

// The dialog comes up: its trainers (the same keys the battles keep, PortEnh_TmKey), the memory file read now
// rather than on opening.
static void Enter(void) {
    hu_tm_key key;
    const unk_D_8009DF70* ctx = D_8009DF70;
    const TrainerSet* set = NULL;
    const hu_tm* tm = Port_Enh_Memory();
    s32 i, k;
    sEntered = 1;
    sCursor = 0;
    sRows = 0;
    hu_window_anim_init(&sAnim, 8, 6);
    if (ctx != NULL && PortEnh_TmKey(&key, 0)) {
        set = ReadSet(BattleSetup_GetTrainerSetForRoom(ctx->unk_00, ctx->unk_02, ctx->unk_04 & 1));
        for (i = 0; set != NULL && i < set->count; i++) {
            const hu_tm_trainer* t;
            sKeys[i] = key;
            sKeys[i].trainer = (u8)i;
            (void)PortEnh_TmKey(&sKeys[i], i); // (the castle's Cup format keys each fight by its own gym, glc_cups.c)
            // the met trainers' pictures only (the spec: nothing of a trainer not met yet), loaded now, not on opening
            t = hu_tm_find(tm, sKeys[i]);
            sPortrait[i] = (t != NULL && (t->flags & HU_TM_REACHED)) ? LoadPortrait(set->textGroup[i]) : -1;
            for (k = 0; t != NULL && (t->flags & HU_TM_TEAM_KNOWN) && k < t->team_count; k++) {
                (void)LoadIcon(t->team[k].species);
            }
        }
        sRows = i;
    }
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] memory screen: mode 0x%x division %d round2 %d, %d trainers\n",
                ctx != NULL ? ctx->unk_00 : -1, ctx != NULL ? ctx->unk_02 : -1, ctx != NULL ? (ctx->unk_04 & 1) : -1,
                (int)sRows);
    }
}

static void Utf8(const void* game_text, char* out, s32 size) {
    Port_TextToUtf8((const char*)game_text, out, size);
}

static void Publish(s32 hint) {
    static PortEnhMemoryView v;
    const hu_tm* tm = Port_Enh_Memory();
    const hu_tm_trainer* t;
    s32 i, k;

    memset(&v, 0, sizeof v);
    v.open = hu_window_anim_visible(&sAnim);
    v.hint = hint;
    v.size = hu_window_anim_size(&sAnim);
    v.fill = hu_window_anim_fill(&sAnim);
    v.rows = sRows;
    v.cursor = sCursor;
    for (i = 0; i < sRows; i++) {
        char name[HU_TM_NAME_BYTES + 1];
        t = hu_tm_find(tm, sKeys[i]);
        v.reached[i] = (t != NULL && (t->flags & HU_TM_REACHED)) ? 1 : 0;
        if (v.reached[i]) {
            memcpy(name, t->name, HU_TM_NAME_BYTES);
            name[HU_TM_NAME_BYTES] = '\0';
            Utf8(name, v.rowNames[i], sizeof v.rowNames[i]);
        }
    }
    v.portrait = v.reached[sCursor] ? sPortrait[sCursor] : -1;
    t = hu_tm_find(tm, sKeys[sCursor]);
    v.teamCount = (t != NULL && (t->flags & HU_TM_TEAM_KNOWN)) ? t->team_count : 0;
    for (i = 0; i < v.teamCount; i++) {
        const hu_tm_mon* m = &t->team[i];
        PortEnhMemoryMon* out = &v.team[i];
        const u8 sp = m->species;
        const u8 base = (sp >= 1 && sp <= SPECIES_MAX) ? Pokemon_GetBaseStat(sp, 3) : 0;
        out->species = sp;
        out->icon = Port_Enh_HasPortrait(PORT_ENH_ICON_ID(sp)) ? PORT_ENH_ICON_ID(sp) : -1;
        if (sp >= 1 && sp <= SPECIES_MAX) {
            Utf8(Text_GetString(TEXT_SPECIES_NAMES, sp - 1), out->name, sizeof out->name);
        }
        out->level = m->level;
        // (the opponents' stat experience is not known: the whole range the settings hold it in)
        {
            u16 lo, hi;
            Port_Enh_StatExpOpponentRange(&lo, &hi); // Stat Exp difficulty: as the battle will hold them
            out->hasSpeed = hu_tm_mon_speed(m, base, lo, hi, &out->speed) ? 1 : 0;
        }
        // the held item, once a battle message named it (TRAINER_MEMORY.md; battle_cards.c records it)
        if (m->item >= 1 && m->item <= ITEM_MAX) {
            Utf8(Item_GetName((u8)m->item), out->item, sizeof out->item);
        }
        for (k = 0; k < HU_TM_MOVES; k++) {
            const u16 move = m->moves[k];
            out->moveTypes[k] = HU_TYPE_UNKNOWN;
            if (move >= 1 && move <= MOVE_MAX && (m->seen & (1 << k))) {
                Utf8(Text_GetString(TEXT_MOVE_NAMES, move - 1), out->moves[k], PORT_ENH_TEXT);
                out->moveTypes[k] = PortEnh_HuType(PortRule_MoveTypeOf(sp, (u8)move));
            } else if (move != 0) {
                strcpy(out->moves[k], "-"); // not seen yet (an empty slot of the known moveset shows nothing)
            }
        }
    }
    Port_Enh_PublishMemory(&v);
}

// The screen under it sees no buttons (and no stick-as-D-pad) this frame. Only the edges are cleared: the held
// buttons stay, so the game's next poll doesn't see them pressed again.
static void TakeButtons(ControllerState* c) {
    c->buttonsPressed = 0;
    c->buttonsRepeat = 0;
    c->buttonsReleased = 0;
}

// One frame with controller `pad`: the buttons in `openButtons` open the screen (0: it can't open this frame), `hint` is
// what the corner says while it is closed.
static s32 MemoryFrame(s32 pad, u16 openButtons, s32 hint) {
    ControllerState* c = (pad >= 0 && pad < 4) ? &D_800CE060[pad] : NULL;
    const OSTime now = osGetTime();
    u16 pressed, repeat;
    s32 took = 0;

    // a gap of more than a few frames: the dialog has come up again
    if (sEntered && now - sLastFrame > OS_USEC_TO_CYCLES(200000)) {
        hu_window_anim_reset(&sAnim);
        sEntered = 0;
    }
    sLastFrame = now;
    if (!Port_Enh_TrainerMemoryEnabled() || c == NULL) {
        sEntered = 0;
        return 0;
    }
    if (!sEntered) Enter();
    if (sRows == 0) return 0; // Free Battle, the Challenge Cup and the other modes without fixed trainers
    pressed = c->buttonsPressed;
    repeat = c->buttonsRepeat;
    if (!hu_window_anim_visible(&sAnim)) {
        if (pressed & openButtons) {
            Audio_PlayCue(SFX_OPEN);
            hu_window_anim_set(&sAnim, true);
            took = 1;
        }
    } else {
        if (hu_window_anim_is_open(&sAnim)) {
            if (pressed & (MS_BTN_B | (MS_BTN_CANY & ~(MS_BTN_CUP | MS_BTN_CDOWN)))) {
                Audio_PlayCue(SFX_BACK);
                hu_window_anim_set(&sAnim, false);
            } else if (repeat & (MS_BTN_DUP | MS_BTN_CUP)) {
                Audio_PlayCue(SFX_SCROLL);
                sCursor = (sCursor + sRows - 1) % sRows;
            } else if (repeat & (MS_BTN_DDOWN | MS_BTN_CDOWN)) {
                Audio_PlayCue(SFX_SCROLL);
                sCursor = (sCursor + 1) % sRows;
            }
        }
        took = 1; // (also while it opens and closes)
    }
    if (took) TakeButtons(c);
    hu_window_anim_tick(&sAnim);
    Publish(hint);
    return took;
}

s32 Port_EnhEntryDialogFrame(s32 pad) {
    return MemoryFrame(pad, MS_BTN_CANY, PORT_MEM_HINT_C);
}

s32 Port_EnhRentalListFrame(s32 pad, s32 input, s32 hint) {
    return MemoryFrame(pad, input ? MS_BTN_CLEFT : 0, hint ? PORT_MEM_HINT_CLEFT : PORT_MEM_HINT_NONE);
}
