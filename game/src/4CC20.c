#include "global.h"
#include "enhancements/hue_choice.h" // PORT: hue choice / LZ shiny (an enhancement)
#include "language_rom.h" // PORT
#include "localized_textures.h" // PORT: the Mobile Stadium banners per language
#include "color_adjustment.h"
#include <stdarg.h>
#include "4CC20.h"
#include "4420.h" // BinArchive
#include "3FBE0.h"
#include "port_endian.h" // PORT: Port_Swap16
#include "enhancements/enhancements.h" // PORT: extra Gym Leader Castle trainers
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)
#include "mods.h" // PORT

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u16 Color_AdjustRGB5551(); // parameters of a type this file does not declare



// PORT: BinArchive_Open is declared in port_types.h
// PORT: BinArchive_Free is declared in port_types.h
// PORT: BinArchive_GetFile is declared in port_types.h
s32 RomTable_GetArchiveAddress(s32);

// PORT: the resource manager the decomp reaches through raw offsets into the 0x22C-byte block at D_80097120, as a
// struct with host pointers. On the N64: flags at 0, the archive pointers at 4..0x28 and the values at 0x2C + i * 4
// (1..9 numbers for #nn in text, 0xA..0x7F string pointers). The text loaded at boot (file 0x41 and file 0 of the
// message archive, D_80097124 and D_80097128) is kept here too.
typedef struct ResourceManager {
    /* 0x00 */ u16 flags;
    /* 0x04 */ void *archives[10]; // by flag: 1, 2, 4, 8 (three), 0x100, 0x10, 0x20, 0x40
    /* 0x2C */ intptr_t values[128];
} ResourceManager;
enum {
    RM_TEXTURES = 0, // +0x04, ROM archive 1
    RM_TEXT = 1,     // +0x08, ROM archive 2
    RM_IMAGES = 2,   // +0x0C, ROM archive 8
    RM_ICONS = 3,    // +0x10, 0x14, 0x18: ROM archives 4, 0x11, 0x12 (normal, alternate, special icons)
    RM_ICONS_ALT = 4,
    RM_ICONS_SPECIAL = 5,
};
static ResourceManager *sResourceManager; // PORT: was D_80097120 (s32)
static void *sBootText41;                 // PORT: was D_80097124 (s32)
static void *sBootText0;                  // PORT: was D_80097128 (s32)
#define D_80097120 sResourceManager

// PORT: the archive's file table entry (see 4420.c); its cachedPtr word holds a handle (Port_PtrToHandle)
typedef struct ResourceFile {
    u32 offset;
    u32 size;
    u32 cached;
    u32 pad;
} ResourceFile;
#define RM_FILE(archive, i) ((ResourceFile *)((u8 *)(archive) + 0x10) + (i))
#define RM_NUM_FILES(archive) (((u32 *)(archive))[3])

/* Opens ROM archive 2 (text) at boot and keeps its files 0x41 and 0 resident in D_80097124 and
 * D_80097128, so every later resource manager can reuse them as cached files. */
void ResourceManager_LoadBootText(void) {
    void *archive;

    archive = BinArchive_Open((void *)(uintptr_t)RomTable_GetArchiveAddress(2), 0, 2, 1);
    sBootText41 = BinArchive_GetFile(archive, 0x41);
    sBootText0 = BinArchive_GetFile(archive, 0);
    BinArchive_Free(archive);
}

// PORT: the text language changed (the Options' Language row, src/port/language_rom.cpp). The rebuilt text archive
// keeps every file's offset and size whatever the language, so the text files already loaded (the boot text and the
// resource manager's cached files) are read again in place and the next string the game looks up is in the new one.
void Port_TextArchiveReload(void) {
    void *archive;
    void *data;
    u32 i;

    Port_TextFileReload(0x41, sBootText41);
    Port_TextFileReload(0, sBootText0);
    archive = D_80097120 != NULL ? D_80097120->archives[RM_TEXT] : NULL;
    if (archive != NULL) {
        for (i = 0; i < RM_NUM_FILES(archive); i++) {
            data = Port_HandleToPtr(RM_FILE(archive, i)->cached);
            if (data != NULL && data != sBootText41 && data != sBootText0) {
                Port_TextFileReload(i, data);
            }
        }
    }
}

/* Main-pool free callback of the texture archive state: clears D_80097120 when the pool frees that block.
 * ResourceManager_Init registers it with main_pool_set_func; it is not called directly. */
void func_8004C088(u8 *block, intptr_t arg) {
    D_80097120 = NULL;
}

// PORT: main_pool_alloc is declared in main_pool.h
// PORT: main_pool_set_func is declared in main_pool.h
extern void Fragment_Load(s32, void *, void *);
extern u8 D_81000000[];
extern TextureSelectionState D_80128080;
extern u8 fragment26_ROM_START[];
extern u8 fragment27_ROM_START[];

static void *ResourceManager_Open(s32 romArchive, s32 noCache) {
    return BinArchive_Open((void *)(uintptr_t)RomTable_GetArchiveAddress(romArchive), 0, 1, noCache);
}

/* Allocates the 0x22C-byte resource manager at D_80097120 (if none exists) and opens the ROM archives
 * selected by flags: 1 textures (archive 1), 2 text (archive 2, boot text files cached), 4 images
 * (archive 8), 8 icons (archives 4, 0x11, 0x12), 0x100 UI layout scripts (archive 3), 0x10 archive 0xD,
 * 0x20 model library (archive 0xC), 0x40 trainer images (archive 0xF). */
void *ResourceManager_Init(u16 flags) { // PORT: returns the manager (was s32)
    ResourceManager *state;
    s32 i;

    state = D_80097120;
    if (state == NULL) {
        if ((state = main_pool_alloc(sizeof(ResourceManager), 0)) != NULL) {
            main_pool_set_func(state, 0, (void *)func_8004C088);
            if ((state->flags = flags) & 1) {
                state->archives[0] = ResourceManager_Open(1, 0);
            } else {
                state->archives[0] = NULL;
            }
            if (state->flags & 2) {
                state->archives[1] = ResourceManager_Open(2, 0);
                // the boot text goes in the text archive's cache: files 0x41 and 0
                RM_FILE(state->archives[1], 0x41)->cached = Port_PtrToHandle(sBootText41);
                RM_FILE(state->archives[1], 0)->cached = Port_PtrToHandle(sBootText0);
            } else {
                state->archives[1] = NULL;
            }
            for (i = 0; i < 128; i++) {
                state->values[i] = 0;
            }
            if (state->flags & 4) {
                state->archives[2] = ResourceManager_Open(8, 0);
            } else {
                state->archives[2] = NULL;
            }
            if (state->flags & 8) {
                state->archives[3] = ResourceManager_Open(4, 0);
                state->archives[4] = ResourceManager_Open(0x11, 0);
                state->archives[5] = ResourceManager_Open(0x12, 0);
            } else {
                state->archives[3] = NULL;
                state->archives[4] = NULL;
                state->archives[5] = NULL;
            }
            if (state->flags & 0x100) {
                state->archives[6] = ResourceManager_Open(3, 0);
            } else {
                state->archives[6] = NULL;
            }
            if (state->flags & 0x10) {
                state->archives[7] = ResourceManager_Open(0xD, 0);
            } else {
                state->archives[7] = NULL;
            }
            if (state->flags & 0x20) {
                state->archives[8] = ResourceManager_Open(0xC, 1);
                Fragment_Load((((0x81000000u & 0x0FF00000) >> 20) - 0x10), &fragment26_ROM_START, // PORT: D_81000000's slot
                              &fragment27_ROM_START);
            } else {
                state->archives[8] = NULL;
            }
            if (state->flags & 0x40) {
                state->archives[9] = ResourceManager_Open(0xF, 0);
            } else {
                state->archives[9] = NULL;
            }
            D_80097120 = state;
            D_80128080.index = -1;
            D_80128080.spacing = 0;
            D_80128080.texture = NULL;
        }
    }
    return state;
}

void func_8004C398(void) {
    D_80097120 = NULL;
}

// the pool function of a cached file: forgets it in the file table when the pool frees it
void func_8004C3A4(u8 *unused, intptr_t arg1) {
    *(u32 *)arg1 = 0;
}

/* Returns the cached copy of file arg1 of archive arg0 (the pointer at 0x08 of its 0x10-byte entry, archive + 0x18 +
 * arg1 * 0x10), or 0 when arg1 is past the file count at 0x0C or the file is not loaded. That slot is the one
 * ResourceManager_LoadFile registers with main_pool_set_func and func_8004C3A4 zeroes when the pool frees the file.
 * Called by ResourceManager_LoadFile, ResourceManager_FreeFile, Text_LookupString, ResourceManager_GetTexture and
 * func_8004DE84. */
void *BinArchive_GetLoadedFile(void *arg0, s32 arg1) { // PORT: host pointers (was s32)
    void *result = NULL;

    if (arg0 != NULL && arg1 >= 0) {
        if ((u32)arg1 < RM_NUM_FILES(arg0)) {
            result = Port_HandleToPtr(RM_FILE(arg0, arg1)->cached);
        }
    }
    return result;
}

/* Returns file `arg1` of archive `arg0`: the cached copy when one exists and `arg2` is nonzero, else a new BinArchive_GetFile load whose pool free callback (func_8004C3A4) clears the cache slot at `arg0` + 0x18 + `arg1` * 0x10.
 * Used by the resource manager's per-archive loaders (texture, image, UI script and model library archives). */
void *ResourceManager_LoadFile(void *arg0, s32 arg1, s32 arg2) {
    void *result;

    result = BinArchive_GetLoadedFile(arg0, arg1);
    if (result == NULL || arg2 == 0) {
        result = BinArchive_GetFile(arg0, arg1);
        if (result != NULL) {
            main_pool_set_func(result, (intptr_t)&RM_FILE(arg0, arg1)->cached, (void *)func_8004C3A4);
        }
    }
    return result;
}

/* Frees the cached copy of file `arg1` of archive `arg0` with main_pool_try_free. Returns 1 if one was cached, else 0. */
// PORT: main_pool_try_free is declared in main_pool.h
s32 ResourceManager_FreeFile(void *arg0, s32 arg1) {
    s32 result = 0;
    void *value;

    value = BinArchive_GetLoadedFile(arg0, arg1);
    if (value != NULL) {
        main_pool_try_free(value);
        result = 1;
    }
    return result;
}

void *func_8004C4A4(void) {
    return D_80097120;
}

s32 func_8004C4B0(s32 value) {
    s32 result = 0;
    ResourceManager *ptr = D_80097120;

    if (ptr != NULL && ptr->archives[RM_TEXT] != NULL && ResourceManager_LoadFile(ptr->archives[RM_TEXT], value, 1) != NULL) {
        result = 1;
    }
    if (Port_GlcExtra_TextCount(value) != 0) { // PORT: a text file of the extra castle trainers (glc_extra_trainers.c)
        result = 1;
    }
    return result;
}

s32 func_8004C504(s32 value) {
    s32 result = 0;
    ResourceManager *ptr = D_80097120;

    if (ptr != NULL && ptr->archives[RM_TEXT] != NULL) {
        result = ResourceManager_FreeFile(ptr->archives[RM_TEXT], value);
    }
    if (Port_GlcExtra_TextCount(value) != 0) { // PORT: extra Gym Leader Castle trainers (glc_extra_trainers.c)
        result = Port_GlcExtra_TextCount(value);
    }
    return result;
}

// sets string #index (0xA..0x7F) for text substitution
s32 func_8004C54C(s32 index, const void *value) { // PORT: value is a string pointer (was s32)
    s32 result = 0;
    ResourceManager *ptr = D_80097120;

    if (ptr != NULL && ptr->archives[RM_TEXT] != NULL && index >= 0xA && index < 0x80) {
        ptr->values[index] = (intptr_t)value;
        result = 1;
    }
    return result;
}

// sets number #index (1..9) for text substitution
s32 func_8004C594(s32 index, s32 value) {
    s32 result = 0;
    ResourceManager *ptr = D_80097120;

    if (ptr != NULL && ptr->archives[RM_TEXT] != NULL && index > 0 && index < 10 && value >= 0) {
        ptr->values[index] = value;
        result = 1;
    }
    return result;
}

/* Copies string `input` into `output` (at most `capacity` - 1 chars, always terminated), expanding "#NN" codes: 1-9 print resource manager variable +0x2C[NN] with "%d" (set by func_8004C594), 10-127 insert the string it points to (set by func_8004C54C).
 * Called by Text_LookupString when it is given a destination buffer. */
void Text_ExpandVariables(s8* output, s32 capacity, s8* input) {
    s8* number;
    s8* start;
    s8* cursor;
    s32 character;
    s32 code;
    s8 formatted[12];
    character = *input;
    start = output;
    cursor = input + 1;
    if (character != 0) {
        do {
            if (character == '#') {
                code = cursor[0] - '0';
                code = cursor[1] + code * 10 - '0';
                cursor += 2;
                if (code > 0 && (number = formatted, code < 10)) {
                    sprintf((char*)formatted, D_800A4520, (s32)D_80097120->values[code]);
                    if (*number != 0) {
                        do {
                            if (output - start < capacity - 1) {
                                *output++ = *number;
                            }
                            number++;
                        } while (*number != 0);
                    }
                } else if (code >= 10 && code < 128) {
                    s8* replacement = (s8*)D_80097120->values[code];
                    if (replacement != NULL) {
                        s8* scan;
                        s32 value = *replacement;
                        do {
                            scan = replacement;
                            if (value == 0) {
                                break;
                            }
                            do {
                                if (output - start < capacity - 1) {
                                    *output++ = value;
                                }
                                value = scan[1];
                                scan++;
                            } while (value != 0);
                        } while (0);
                    }
                }
            } else if (output - start < capacity - 1) {
                *output++ = character;
            }
            character = *cursor++;
        } while (character != 0);
    }
    *output = 0;
}

// A text file: a big-endian count, then that many big-endian offsets of the strings from the file start
/* Returns entry `entryId` of text file `archiveId` (files 0x41 and 0 from the boot cache, others from the resource manager's text archive). With `destination` set, expands it there with Text_ExpandVariables and returns `destination`. Returns NULL for a missing file or entry.
 * Backs Text_GetString and Text_FormatString. */
void* Text_LookupString(void* destination, s32 capacity, s32 archiveId, s32 entryId) {
    void* result = NULL;
    u8 *table;
    u8* text;
    const char* extra = Port_GlcExtra_Text(archiveId, entryId); // PORT: extra Gym Leader Castle trainers (glc_extra_trainers.c)
    if (extra != NULL) {
        if (destination == NULL) {
            return (void*)extra;
        }
        Text_ExpandVariables(destination, capacity, (s8*)extra);
        return destination;
    }
    if (archiveId >= 0) {
        table = NULL;
        switch (archiveId) {
        case 0x41:
            table = sBootText41;
            break;
        case 0:
            table = sBootText0;
            break;
        default:
            if (D_80097120 != NULL) {
                table = BinArchive_GetLoadedFile(D_80097120->archives[RM_TEXT], archiveId);
            }
            break;
        }
        if (table != NULL && entryId >= 0 && (u32)entryId < PORT_BE32(*(u32 *)table)) { // PORT: BE
            text = table + PORT_BE32(*(u32 *)(table + entryId * 4 + 4));
            if (destination == NULL) {
                result = text;
            } else {
                result = destination;
                Text_ExpandVariables(destination, capacity, (s8*)text);
            }
        }
    }
    return result;
}

/* Returns string arg1 of text table arg0 of the text archive. */
void *Text_GetString(s32 arg0, s32 arg1) {
    const char *debugText = Port_DebugMenuTextOverride(arg0, arg1); // PORT: the debug menu's romaji, translated
    if (debugText != NULL) {
        return (void *)debugText;
    }
    return Text_LookupString(NULL, 0, arg0, arg1);
}

/* Copies string arg3 of text table arg2 into buffer arg0 (arg1 bytes), substituting the
 * resource manager's #n numbers and strings. */
void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3) {
    return Text_LookupString(arg0, arg1, arg2, arg3);
}

// Loads texture file arg0 and masks its entry offsets to 20 bits (the top bits hold flags)
s32 ResourceManager_LoadTextureFile(u16 arg0) { // PORT: the decomp's CC_CHECK form (retail's K&R definition reads all of a0)
    s32 result = 0;
    u32 i;
    u32 *value;

    if (D_80097120 != NULL) {
        // PORT: swap only a fresh load. The retail loop is idempotent (it only masks), but the header swap below is
        // not: a second call on a cached file would swap the headers back to big-endian.
        void *cached = BinArchive_GetLoadedFile(D_80097120->archives[RM_TEXTURES], arg0);

        value = ResourceManager_LoadFile(D_80097120->archives[RM_TEXTURES], arg0, 1);
        if (value != NULL) {
            u32 count = (value == cached) ? 0 : PORT_BE32(value[0]); // PORT: the file is big-endian

            for (i = 1; i <= count; i++) {
                u8 *header;

                value[i] = PORT_BE32(PORT_BE32(value[i]) & 0xFFFFF);
                // PORT: the texture header's u16 width, height and +6 are big-endian; swapped here, once per load
                // (ResourceManager_GetTexture returns the file + offset - 8 for entry i - 1)
                header = (u8 *)value + PORT_BE32(value[i]) - 8;
                ((u16 *)header)[0] = PORT_BE16(((u16 *)header)[0]);
                ((u16 *)header)[1] = PORT_BE16(((u16 *)header)[1]);
                ((u16 *)header)[3] = PORT_BE16(((u16 *)header)[3]);
            }
            result = 1;
            Port_LocalizedTextures_Apply(arg0, (u8 *)value); // PORT: a picture with katakana on it, in the text's language
        }
    }
    return result;
}

/* Frees cached file arg0 of the texture archive (D_80097120 offset 0x04) through ResourceManager_FreeFile; returns 1 when it was
 * loaded. Called by BattleUi_PreloadTeamMoveDescriptions in the battle engine (//@src/fragments/battle_engine/fragment79_3ADCA0.c) and
 * func_883051E4 in the Pokedex (//@src/fragments/pokedex/fragment32_1B1330.c). */
s32 func_8004C948(s32 arg0) {
    s32 var_v1 = 0;

    if (D_80097120 != NULL) {
        void *temp_a0 = D_80097120->archives[RM_TEXTURES];

        if (temp_a0 != NULL) {
            var_v1 = ResourceManager_FreeFile(temp_a0, arg0);
        }
    }
    return var_v1;
}

// Texture arg1 of texture file arg0: the entry offsets count from 8 bytes before their own word
void *ResourceManager_GetTexture(s32 arg0, s32 arg1) { // PORT: returns the texture (was s32)
    u8 *var_v1 = NULL;
    u8 *temp_v0;

    if (D_80097120 != NULL) {
        temp_v0 = BinArchive_GetLoadedFile(D_80097120->archives[RM_TEXTURES], arg0);
        if (temp_v0 != NULL && arg1 >= 0 && (u32)arg1 < PORT_BE32(*(u32 *)temp_v0)) {
            var_v1 = temp_v0 + PORT_BE32(*(u32 *)(temp_v0 + arg1 * 4 + 4)) - 8;
        }
    }
    return Port_LocalizedTextures_Title(arg0, arg1, var_v1); // PORT: a battle title in the translation's language
}

// PORT: list picture `index` of a Japanese My Room decoration (japanese_decor.c): the Japanese ROM's texture files 0xE7
// (set 0) and 0xE9 (set 1), loaded with the models. As ResourceManager_LoadTextureFile and ResourceManager_GetTexture; NULL without a Japanese ROM
void *Port_JapaneseDecor_Picture(s32 set, s32 index) {
    BinArchive *archive = D_80097120 != NULL ? D_80097120->archives[8] : NULL;
    s32 file = PORT_JP_DECOR_PICTURES + set;
    u32 *value;

    if (archive == NULL || !Port_JapaneseDecorationsFromRom()) {
        return NULL;
    }
    value = BinArchive_GetLoadedFile(archive, file);
    if (value == NULL) {
        u32 i;

        value = ResourceManager_LoadFile(archive, file, 1);
        if (value == NULL) {
            return NULL;
        }
        for (i = 1; i <= PORT_BE32(value[0]); i++) {
            u16 *header;

            value[i] = PORT_BE32(PORT_BE32(value[i]) & 0xFFFFF);
            header = (u16 *)((u8 *)value + PORT_BE32(value[i]) - 8);
            header[0] = PORT_BE16(header[0]);
            header[1] = PORT_BE16(header[1]);
            header[3] = PORT_BE16(header[3]);
        }
    }
    if (index < 0 || (u32)index >= PORT_BE32(value[0])) {
        return NULL;
    }
    return (u8 *)value + PORT_BE32(value[index + 1]) - 8;
}

/* Returns the width of a TextureRenderHeader texture, or 0 for NULL. */
s32 Texture_GetWidth(u16 *arg0) { u16 value = 0; if (arg0 != NULL) { value = *arg0; } return value; }

/* Returns the height of a TextureRenderHeader texture, or 0 for NULL. */
s32 Texture_GetHeight(u16 *arg0) { u16 value = 0; if (arg0 != NULL) { value = arg0[1]; } return value; }

/* Returns the G_IM_FMT format of a TextureRenderHeader texture, or -1 for NULL. */
s32 Texture_GetFormat(u8 *arg0) { s32 value = -1; if (arg0 != NULL) { value = arg0[4]; } return value; }

/* Returns the G_IM_SIZ texel size of a TextureRenderHeader texture, or -1 for NULL. */
s32 Texture_GetSize(u8 *arg0) { s32 value = -1; if (arg0 != NULL) { value = arg0[5]; } return value; }

/* Returns the texel data after a texture's 8-byte TextureRenderHeader, or NULL. */
u8 *Texture_GetData(u8 *arg0) { u8 *value = NULL; if (arg0 != NULL) { value = arg0 + 8; } return value; }

/* Returns the byte size of the pixel data of texture arg0: width * height at 4, 8, 16 or 32 bits per texel for size
 * field 0-3 (G_IM_SIZ_4b..G_IM_SIZ_32b); 0 for NULL or another size. Only caller: Texture_GetPalette.
 * pj64 (Dec 20 hunt on a382167): hit rendering the Eager Eevee pause overlay, called from Texture_GetPalette+0x2C. */
s32 Texture_GetPixelDataSize(u8 *arg0) {
    s32 result = 0;
    if (arg0 != NULL) {
        switch (arg0[5]) {
        case 0: result = (*(u16 *)(arg0 + 2) * *(u16 *)(arg0 + 0)) / 2; break;
        case 1: result = *(u16 *)(arg0 + 2) * *(u16 *)(arg0 + 0); break;
        case 2: result = (*(u16 *)(arg0 + 2) * *(u16 *)(arg0 + 0)) * 2; break;
        case 3: result = (*(u16 *)(arg0 + 2) * *(u16 *)(arg0 + 0)) * 4; break;
        default: break;
        }
    }
    return result;
  }

extern s32 Texture_GetPixelDataSize(u8 *);
/* Returns the palette of texture arg0, which sits 8 bytes after the end of its pixel data
 * (Texture_GetData + Texture_GetPixelDataSize + 8), or NULL when the format byte 4 is not 2 (G_IM_FMT_CI, the only
 * format that has a palette). Called by Texture_DrawChunked. */
u8 *Texture_GetPalette(u8 *arg0) {
    u8 *result;
    u8 *base;
    s32 offset;
    result = NULL;
    if (arg0 != NULL && arg0[4] == 2) {
        base = Texture_GetData(arg0);
        offset = Texture_GetPixelDataSize(arg0);
        result = base + offset + 8;
    }
    return result;
}

extern Gfx *D_800D0510;
extern void Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
// Texture data begins after this eight-byte header; CI palettes follow the pixels.

/* Draws texture arg4 at (arg0, arg1) as texture rectangles of as many rows as fit in TMEM,
 * loading the CI palette when needed. arg6 holds flip flags (2 flips T). */
s32 Texture_DrawChunked(s32 arg0, s32 arg1, s32 arg2, s32 arg3, TextureRenderHeader *arg4, s32 arg5, s32 arg6, s32 arg7) {
    s32 result;
    u8 *data;
    u8 *palette;
    s32 texture_size;
    s32 bytes_per_texel;
    s32 max_texels;
    s32 rows_per_chunk;
    s32 current_y;
    s32 x_origin;
    s32 draw_y;
    s32 s_start;
    s32 dsdx;
    s32 t_start;
    s32 dtdy;
    s32 remaining_width;
    s32 remaining_height;
    s32 chunk_height;
    s32 remaining_rows;
    u8 *chunk;
    result = 0;
    if (arg4 != NULL) {
        data = Texture_GetData((u8 *)arg4);
        palette = Texture_GetPalette((u8 *)arg4);
        s_start = 0;
        dsdx = dtdy = 1024;
        remaining_width = arg4->width - arg2;
        remaining_height = arg4->height - arg3;
        texture_size = arg4->size;
        switch (texture_size) {
        case 0: bytes_per_texel = 0; break;
        case 1: bytes_per_texel = 1; break;
        case 2: bytes_per_texel = 2; break;
        case 3: bytes_per_texel = 4; break;
        }
        if (bytes_per_texel != 0) {
            max_texels = 4096 / bytes_per_texel;
        } else {
            max_texels = 8192;
        }
        if (palette != NULL) {
            max_texels /= 2;
            if (arg4->size == 0) {
                gDPLoadTLUT_pal16(D_800D0510++, 0, palette);
            } else {
                gDPLoadTLUT_pal256(D_800D0510++, palette);
            }
        }
        rows_per_chunk = max_texels / arg4->width;
        rows_per_chunk &= ~1;
        x_origin = arg0;
        switch (arg5) {
        case 1: x_origin = arg0 - arg4->width / 2; break;
        case 2: x_origin = arg0 - arg4->width; break;
        }
        if (remaining_width < 0) {
            remaining_width = arg4->width;
        }
        if (remaining_height < 0) {
            remaining_height = arg4->height;
        }
        if ((u16)arg6 & 1) {
            s_start = (arg4->width - 1) << 5;
            dsdx = -1024;
        }
        if ((u16)arg6 & 2) {
            dtdy = -1024;
        }
        for (current_y = 0; current_y < remaining_height; current_y += rows_per_chunk) {
            remaining_rows = remaining_height - current_y;
            chunk_height = remaining_rows < rows_per_chunk ? remaining_rows : rows_per_chunk;
            if (bytes_per_texel != 0) {
                chunk = data + arg4->width * current_y * bytes_per_texel;
            } else {
                chunk = data + arg4->width * current_y / 2;
            }
            if (!((u16)arg6 & 2)) {
                t_start = 0;
                draw_y = arg1 + current_y;
            } else {
                t_start = (chunk_height - 1) << 5;
                draw_y = remaining_rows - chunk_height + arg1 - 1;
            }
            Gfx_LoadTextureBlock(chunk, arg4->format, arg4->size, arg4->width, chunk_height, 1, 0, 2, 2, 0, 0, 0, 0);
            GfxRect_DrawTextured((s16)x_origin, (s16)draw_y, (s16)remaining_width, (s16)chunk_height,
                         (s16)s_start, (s16)t_start, (s16)dsdx, (s16)dtdy, arg7);
            if ((u16)arg6 & 0x100) {
                //!bug Horizontal flips can make the mirrored s shift count negative.
                s32 mirror_s = (arg4->width - 1) << (5 - s_start);
                GfxRect_DrawTextured((s16)(arg4->width + x_origin), (s16)draw_y, (s16)arg4->width, (s16)chunk_height,
                             mirror_s, (s16)t_start, -dsdx, (s16)dtdy, arg7);
            }
        }
        result = 1;
    }
    return result;
}

extern s32 Texture_DrawChunked(s32, s32, s32, s32, TextureRenderHeader *, s32, s32, s32);
/* Draws texture arg2 at (arg0, arg1) with flip flags arg4 through Texture_DrawChunked. */
s32 Texture_DrawFlipped(s32 arg0, s32 arg1, void *arg2, s32 arg3, s32 arg4, s32 arg5) { // PORT: arg2 is the texture
    return Texture_DrawChunked(arg0, arg1, 0, 0, arg2, arg3, (s32) (u16) arg4, arg5);
}

/* Draws texture a2 at (a0, a1) unflipped through Texture_DrawChunked. */
s32 Texture_Draw(s32 a0, s32 a1, void *a2, s32 a3, s32 a4) { // PORT: a2 is the texture
    return Texture_DrawFlipped(a0, a1, a2, a3, 0, a4);
}

/* Draws texture arg4 at (arg0, arg1) from texel offset (arg2, arg3) with alignment arg5 and no flip, through
 * Texture_DrawChunked. Called by func_8260CF84 and func_8260D440 in battle prep (//@src/fragments/battle_prep/fragment20_12C460.c). */
void func_8004D1C4(s32 a0, s32 a1, s32 a2, s32 a3, void *a4, s32 a5, s32 a6) { // PORT: a4 is the texture
    Texture_DrawChunked(a0, a1, a2, a3, a4, a5, 0, a6);
}

/* Loads a TextureRenderHeader texture into TMEM tile 0 with clamp addressing. Returns 0 for NULL. */
s32 Texture_LoadBlock(u8 *arg0) {
    s32 sp4C;

    sp4C = 0;
    if (arg0 != NULL) {
        sp4C = 1;
        Gfx_LoadTextureBlock(Texture_GetData(arg0), (*(u8 *)((u8 *)(arg0) + (4))), (*(u8 *)((u8 *)(arg0) + (5))), (*(u16 *)((u8 *)(arg0) + (0))), (s32) (*(u16 *)((u8 *)(arg0) + (2))), 1, 0, 2, 2, 0, 0, 0, 0);
    }
    return sp4C;
}

extern void Gfx_LoadMultiBlock(u8 *, s32, s32, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
/* Loads TextureRenderHeader texture `arg0` into TMEM address `arg1` for render tile `arg2` with Gfx_LoadMultiBlock (clamped, no mask). Returns 0 for NULL, else 1. */
s32 Texture_LoadMultiBlock(u8 *arg0, s32 arg1, s32 arg2) {
    s32 sp54;
    sp54 = 0;
    if (arg0 != NULL) {
        sp54 = 1;
        Gfx_LoadMultiBlock(Texture_GetData(arg0), arg1, arg2,
                      *(u8 *)(arg0 + 4), (s32)*(u8 *)(arg0 + 5),
                      (s32)*(u16 *)(arg0 + 0), (s32)*(u16 *)(arg0 + 2),
                      1, 0, 2, 2, 0, 0, 0, 0);
    }
    return sp54;
}

/* Returns the strip-font index of texture file arg0 entry arg1: 0 for archive file 0xEF entry 0, -1 for anything else.
 * Called by TextureFont_Begin.
 * pj64 (Dec 20 hunt on a382167): hit in scene "lab pc list", called from TextureFont_Begin+0x40. */
s32 func_8004D314(s32 arg0, s32 arg1) { s32 result = -1; if (arg0 == 0xEF && arg1 == 0) result = 0; return result; }

/* Selects texture arg1 of texture file arg0 as the image font for TextureFont_Printf and loads it
 * into TMEM. Only file 0xEF entry 0 has glyph widths (D_8009712C). Returns 1 on success. */
s32 TextureFont_Begin(s32 archive, s32 entry) {
    s32 result;
    result = 0;
    D_80128080.texture = (u8*)ResourceManager_GetTexture(archive, entry);
    if (D_80128080.texture != NULL && D_80097120->archives[RM_TEXTURES] != NULL) {
        D_80128080.index = func_8004D314(archive, entry);
        if (D_80128080.index >= 0) {
            result = 1;
            Gfx_LoadTextureBlock(Texture_GetData(D_80128080.texture),
                           D_80128080.texture[4], D_80128080.texture[5], *(u16*)D_80128080.texture,
                           (s32)*(u16*)(D_80128080.texture + 2), 1, 0, 2, 2, 0, 0, 0, 0);
        }
    }
    return result;
}

extern s16 D_80128082;

/* Sets the letter spacing of the image font. */
void TextureFont_SetSpacing(s32 arg0) {
    D_80128082 = (s16)arg0;
}

void *func_8004D418(void *dest, const void *src, s32 size) { return (u8 *)memcpy(dest, src, size) + size; }

extern s8 *D_80097140[];
/* Returns the glyph index of character arg1 in strip font arg0 (its position in the font's character string
 * D_80097140[arg0]), or -1. Called by TextureFont_DrawString.
 * pj64 (Dec 20 hunt on a382167): hit in scene "lab pc list", called from TextureFont_DrawString+0x50. */
s32 func_8004D43C(s32 arg0, s32 arg1)
{
  s8 *base = D_80097140[arg0];
  s32 result = -1;
  s8 *p = base;
  if ((*p) != 0)
  {
    do
    {
      if (arg1 == (*p))
      {
        result = p - base;
      }
      p++;
    }
    while ((*p) != 0);
  }
  return result;
}

extern s16 D_8009712C[];
/* Draws `text` at (`x`, `y`) with the image font selected by TextureFont_Begin: each character found by func_8004D43C is a fixed-width cell (D_8009712C[font]) of the font texture, followed by the font spacing.
 * Called by TextureFont_Printf. */
void TextureFont_DrawString(s32 x, s32 y, u8* text) {
    s32 width = D_8009712C[D_80128080.index];
    u32 character = *text;
    u8* cursor = text + 1;
    s32 glyph;
    u32 nextCharacter;
    if (character != 0) {
        do {
            glyph = func_8004D43C(D_80128080.index, character);
            if (glyph >= 0) {
                GfxRect_DrawTextured((s16)x, (s16)y, (s16)width,
                              *(s16*)(D_80128080.texture + 2),
                              (width * glyph) << 5, 0, 0x400, 0x400, 0);
            }
            nextCharacter = *cursor;
            x += width;
            if (nextCharacter != 0) {
                x += D_80128080.spacing;
            }
            character = nextCharacter;
            cursor++;
        } while (character != 0);
    }
}

/* Returns the width in pixels of string arg2 drawn in strip font arg0 with arg1 pixels between glyphs.
 * Called by the formatted text draw after TextureFont_DrawString to center (alignment 1) or right-align (2) the text.
 * pj64 (Dec 20 hunt on a382167): hit in scene "lab pc list sort", called from TextureFont_Printf+0xA8. */
s32 func_8004D570(s32 arg0, s32 arg1, u8 *arg2) {
    s32 result = 0;
    s32 width = D_8009712C[arg0];
    u8 value = *arg2;
    u8 *cursor = arg2 + 1;
    while (value != 0) {
        value = *cursor++;
        result += width + arg1;
    }
    if (result != 0) {
        result -= arg1;
    }
    return result;
}

extern void TextureFont_DrawString(s32, s32, u8*);
/* Draws printf-style text with the image font selected by TextureFont_Begin;
 * alignment 1 centers it on x, 2 right-aligns it. */
void TextureFont_Printf(s32 x, s32 y, s32 alignment, const char* format, ...) {
    char text[256];
    va_list args;
    s32 length;
    if (D_80128080.index >= 0) {
        va_start(args, format);
        length = _Printf(func_8004D418, text, format, args);
        va_end(args);
        if (length > 0) {
            text[length] = 0;
            switch (alignment) {
            case 1:
                x -= func_8004D570(D_80128080.index, D_80128080.spacing, (u8*)text) / 2;
                break;
            case 2:
                x -= func_8004D570(D_80128080.index, D_80128080.spacing, (u8*)text);
                break;
            }
            TextureFont_DrawString(x, y, (u8*)text);
        }
    }
}

/* Loads (and caches) file arg0 of the image archive (ROM archive 8), or returns 0. */
// PORT: ResourceManager_LoadFile is declared in port_types.h
void *ResourceManager_LoadImage(s32 value) { void *result = NULL; ResourceManager *ptr = D_80097120; if (ptr != NULL && ptr->archives[RM_IMAGES] != NULL) result = ResourceManager_LoadFile(ptr->archives[RM_IMAGES], value, 1); return result; } // PORT: host pointers

/* Frees cached file `value` of the image archive (resource manager +0x0C, ROM archive 8) through ResourceManager_FreeFile; counterpart of ResourceManager_LoadImage. Returns 1 if it was cached. No caller found statically. */
// PORT: ResourceManager_FreeFile is declared in port_types.h
s32 ResourceManager_FreeImage(s32 value) { s32 result = 0; ResourceManager *ptr = D_80097120; if (ptr != NULL && ptr->archives[RM_IMAGES] != NULL) result = ResourceManager_FreeFile(ptr->archives[RM_IMAGES], value); return result; } // PORT

extern void Dma_ReadRomChunks(u8*, u8*, u8*, s32);
/* Reads the 40x40 RGBA16 menu icon of display species `id` (1-0x117) from ROM archive 4 into `destination`, or from archive 0x11 when `alternate` is set (shiny icons); Smeargle (0xEB) takes entry `variant` of archive 0x12. Returns `destination`, or NULL for an invalid id or missing archive.
 * The copy is a ROM-to-RAM DMA (Dma_ReadRomChunks). Called by Icon_LoadForPokemon, whose icons Icon_Draw draws at 40x40. */
u8* Icon_LoadImage(u8* destination, s32 id, s32 alternate, s32 variant) {
    u8* result = NULL;
    u8* normalArchive = D_80097120->archives[RM_ICONS]; // PORT: typed (were raw offsets)
    u8* alternateArchive = D_80097120->archives[RM_ICONS_ALT];
    u8* specialArchive = D_80097120->archives[RM_ICONS_SPECIAL];
    u8* entry;
    u8* start;
    u8* end;
    id = Port_ModBasis(id); // PORT: a mod's Pokémon has its basis's icon (src/port/mods.h)
    if (normalArchive != NULL && alternateArchive != NULL && specialArchive != NULL) {
        if (id > 0 && id < 0x118) {
            if (id == 0xEB) {
                entry = specialArchive + (u32)variant * 0x10;
                start = (u8*)(uintptr_t)(*(u32*)(specialArchive + 4) + *(u32*)(entry + 0x10)); // PORT: ROM offsets
                end = *(u32*)(entry + 0x14) + start;
            } else if (alternate != 0) {
                entry = alternateArchive + (u32)id * 0x10;
                start = (u8*)(uintptr_t)(*(u32*)(alternateArchive + 4) + *(u32*)entry); // PORT: ROM offsets
                end = *(u32*)(entry + 4) + start;
            } else {
                entry = normalArchive + (u32)id * 0x10;
                start = (u8*)(uintptr_t)(*(u32*)(normalArchive + 4) + *(u32*)entry); // PORT: ROM offsets
                end = *(u32*)(entry + 4) + start;
            }
            Dma_ReadRomChunks(destination, start, end, 0);
            result = destination;
        }
    }
    return result;
}

typedef ColorAdjustment S1_arg1_func_80010CA8;
void PokeIcon_AdjustImageColors(u16* arg0, s32 a1, S1_arg1_func_80010CA8 arg2) {
    s32 cond;
    s32 arg1 = a1;

    if (!arg0) {}

    arg1 *= 2;
    osInvalDCache(arg0, arg1);

    cond = arg1 >= 2;
    arg1 -= 2;
    // clang-format off
    while (cond != 0) {
        *arg0 = Port_Swap16(Color_AdjustRGB5551(Port_Swap16(*arg0), arg2)); // PORT: the icon holds big-endian RGBA5551 (ROM bytes)
        cond = arg1 >= 2;        arg1 -= 2;
        arg0++;
    }
    // clang-format on
}

typedef union ResourceIconTint {
    S1_arg1_func_80010CA8 tint;
    Result_8004B9E0 result;
} ResourceIconTint;
extern u16 Pokemon_GetDisplaySpecies(u8*);
extern s32 func_8003F954(u16);
extern s32 Pokemon_IsShinyDvs(s32);
extern s32 SpeciesTable_GetShinyModelVariant(s32);
extern Result_8004B9E0 SpeciesTable_GetShinyColorAdjustment(s32);
typedef struct ResourceIconWork {
    s32 mode;
    ResourceIconTint color;
    s32 variant;
} ResourceIconWork;
/* Loads the menu icon of Pokemon mon (or of species id when mon is NULL) into destination,
 * applying its color tint and Unown form, and the alternate icon set when Pokemon_IsShinyDvs says so. */
u8* Icon_LoadForPokemon(u8* destination, s32 id, u8* mon) {
    u8* result = NULL;
    ResourceIconWork* selected;
    ResourceIconWork work;
    u8* record;
    work.variant = 0;
    if (D_80097120 != 0) {
        if (mon == NULL) {
            result = Icon_LoadImage(destination, id, 0, 0);
        } else {
            work.color.tint = Model_ComputeNicknameColorVariant((unk_func_8003F5AC_arg1 *)mon);
            work.mode = 0;
            id = Pokemon_GetDisplaySpecies(mon);
            if (id == 0xEB) {
                work.variant = func_8003F954(*(u16*)(mon + 0x16));
            }
            if (Port_MonShiny(mon) != 0) { // PORT: LZ's shiny choice (was Pokemon_IsShinyDvs of its DVs)
                work.mode = SpeciesTable_GetShinyModelVariant(id);
                switch (work.mode) {
                case 1:
                    work.color.tint.raw = 0;
                    break;
                case 2:
                    work.color.result = SpeciesTable_GetShinyColorAdjustment(id);
                    break;
                }
            }
            selected = &work;
            record = mon;
            result = Icon_LoadImage(destination, Pokemon_GetDisplaySpecies(record), selected->mode == 1, selected->variant);
            if (result != NULL && selected->color.tint.raw != 0) {
                if (Port_Gags_IsGlitch(selected->color.tint.raw)) { // PORT: the Missingno Rental (a 40x40 RGBA5551 icon)
                    Port_Gags_GlitchTexture(destination, 0x28, 0x28, 2);
                } else {
                    PokeIcon_AdjustImageColors((u16*)destination, 0x640, selected->color.tint);
                }
            }
        }
    }
    return result;
}

extern void Gfx_DrawTextureRgba16(s16, s16, s16, s16, u8 *, s16, s32);
/* Draws a 40x40 RGBA16 icon at (arg0, arg1); arg3 = 1 centers it on arg0, 2 right-aligns it. */
void Icon_Draw(s32 arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4) {
    s32 var_v0;

    var_v0 = arg0;
    if (arg2 != NULL) {
        switch (arg3) {
        case 1:
            var_v0 = arg0 - 0x14;
            break;
        case 2:
            var_v0 = arg0 - 0x28;
            break;
        }
        Gfx_DrawTextureRgba16((s16)var_v0, (s16)arg1, 0x28, 0x28, arg2, 0x28, arg4);
    }
}

#include "4EE50.h"
// PORT: the validators read the UI script command big-endian (UI_CMD_*)
extern s32 ResourceManager_LoadTextureFile(u16); extern void *func_8004DD1C(s32);
// Checks that the four border images of a panel command (0x11) are loaded.
s32 func_8004DA18(void *arg0) {
    s32 var_s0;

    var_s0 = 1;
    if (ResourceManager_LoadTextureFile(UI_CMD_U16(arg0, 0x18)) == 0) {
        var_s0 = 0;
    }
    if (ResourceManager_LoadTextureFile(UI_CMD_U16(arg0, 0x1C)) == 0) {
        var_s0 = 0;
    }
    if (ResourceManager_LoadTextureFile(UI_CMD_U16(arg0, 0x20)) == 0) {
        var_s0 = 0;
    }
    if (ResourceManager_LoadTextureFile(UI_CMD_U16(arg0, 0x24)) == 0) {
        var_s0 = 0;
    }
    return var_s0;
}

// Checks the image of an image command (0x12).
s32 func_8004DA8C(u8 *arg0) {
    s32 result = 1;
    if (arg0[0x15] == 0) {
        if (ResourceManager_LoadTextureFile(UI_CMD_U16(arg0, 0x10)) == 0) result = 0;
    } else if (func_8004DD1C(UI_CMD_U16(arg0, 0x12)) == NULL) {
        result = 0;
    }
    return result;
}

extern s32 func_8004EB1C(s32);

/* Checks the resources of a layout command 0x13: ORs the flags func_8004EB1C reports for its 0x10 field into *arg1 and
 * returns 0 when func_8004C4B0 fails for its 0x20 field. Called by func_8004DB5C. */
s32 func_8004DAF0(void *arg0, s32 *arg1) {
    struct {
        s32 unused;
        s32 value;
    } result;
    s32 flags;

    result.value = 1;
    flags = func_8004EB1C(UI_CMD_S32(arg0, 0x10));
    if (func_8004C4B0(UI_CMD_U16(arg0, 0x20)) == 0) {
        result.value = 0;
    }
    if (arg1 != NULL) {
        *arg1 |= flags;
    }
    return result.value;
}

extern u16 func_8004EB38(u16*);
extern s32 func_8004EB40(u16*);
/* Walks the layout command list at arg0 and returns 1 only if every panel (0x11), image (0x12) and 0x13 command has its
 * resources loaded; the 0x13 commands' flags are combined into *arg1. Called by UiScript_LoadResources. */
s32 func_8004DB5C(u8* cursor, s32* errors) {
    s32 result = 1;
    u8* scan = cursor;
    u16 kind;
    if (errors != NULL) {
        *errors = 0;
    }
    kind = func_8004EB38((u16*)cursor);
    if (kind != 0) {
        do {
            switch (kind) {
            case 0x11:
                if (func_8004DA18(scan) == 0 && result != 0) {
                    result = 0;
                }
                break;
            case 0x12:
                if (func_8004DA8C(scan) == 0 && result != 0) {
                    result = 0;
                }
                break;
            case 0x13:
                if (func_8004DAF0(scan, errors) == 0 && result != 0) {
                    result = 0;
                }
                break;
            }
            scan += func_8004EB40((u16*)scan);
            kind = func_8004EB38((u16*)scan);
        } while (kind != 0);
    }
    return result;
}

/* Loads (and caches) file arg0 of the UI layout script archive (resource manager +0x1C, ROM archive 3). */
// PORT: the resource manager's archives typed (were raw offsets 0x1C, 0x20 and 0x24, archives 6..8), and the files
// returned as pointers (were s32)
void *UiScript_Load(s32 arg0) {
    void *var_v1 = NULL;
    if (D_80097120 != NULL && D_80097120->archives[6] != NULL) {
        var_v1 = ResourceManager_LoadFile(D_80097120->archives[6], arg0, 1);
    }
    return var_v1;
}

// PORT: the resource manager's archive by index (fragments read the N64 manager's archive pointers at +4 + index * 4)
void *ResourceManager_GetArchive(s32 index) {
    return D_80097120 != NULL ? D_80097120->archives[index] : NULL;
}

/* Frees cached file arg0 of the archive at D_80097120 offset 0x1C. No caller found in code or data. */
s32 func_8004DCB4(s32 arg0) {
    s32 var_v1 = 0;
    if (D_80097120 != NULL && D_80097120->archives[6] != NULL) {
        var_v1 = ResourceManager_FreeFile(D_80097120->archives[6], arg0);
    }
    return var_v1;
}

/* Walks UI layout script `cursor` and loads every texture, tiled image and text bank its commands use
 * (func_8004DB5C). When `font_sizes` is not NULL, ORs the font sizes the script needs into it; callers pass
 * that mask to Font_Init. CupSelect_InitScreen and the Gym Leader Castle pass NULL to only load. */
void UiScript_LoadResources(u8* cursor, s32* font_sizes) {
    func_8004DB5C(cursor, font_sizes);
}

/* Loads (or returns the cached) file arg0 of the archive at D_80097120 offset 0x20. Called by func_8004DA8C for image
 * commands that use that archive.
 * pj64 (Dec 20 hunt on a382167): hit in scene "academy lib controls", called from func_8004DA8C+0x3C. */
void *func_8004DD1C(s32 arg0) {
    void *var_v1 = NULL;
    if (D_80097120 != NULL && D_80097120->archives[7] != NULL) {
        var_v1 = ResourceManager_LoadFile(D_80097120->archives[7], arg0, 1);
        Port_LocalizedTextures_ApplyPhoto(arg0, (u8 *)var_v1); // PORT: How to play's photos the US ROM left blank
    }
    return var_v1;
}

/* Frees cached file arg0 of the archive at D_80097120 offset 0x20. No caller found in code or data. */
s32 func_8004DD64(s32 arg0) {
    s32 var_v1 = 0;
    if (D_80097120 != NULL && D_80097120->archives[7] != NULL) {
        var_v1 = ResourceManager_FreeFile(D_80097120->archives[7], arg0);
    }
    return var_v1;
}

/* Returns cached file `arg0` of ROM archive 0xD (resource manager +0x20) without loading it, or 0.
 * UiImageNode_DrawTiled (//@src/4F800.c) draws it as a grid of 16x16 RGBA16 tiles; func_8004DD1C loads these files for tiled image commands of UI layout scripts. */
void *ResourceManager_GetCachedTiledImage(s32 arg0) {
    void *var_v1 = NULL;
    if (D_80097120 != NULL && D_80097120->archives[7] != NULL) {
        var_v1 = BinArchive_GetLoadedFile(D_80097120->archives[7], arg0);
    }
    return var_v1;
}

/* Loads file arg0 of the model library archive (resource manager +0x24, ROM archive 0xC) without
 * caching it. */
void *ModelLibrary_Load(s32 arg0) {
    void *var_v1 = NULL;
    if (D_80097120 != NULL && D_80097120->archives[8] != NULL) {
        var_v1 = ResourceManager_LoadFile(D_80097120->archives[8], arg0, 0);
    }
    return var_v1;
}

/* Calls func_80004B78 with arg0, the archive at D_80097120 offset 0x24 and arg1; returns 0 without that archive.
 * Called by func_87C03370 (//@src/fragments/minigame_actor_framework/fragment48_258D80.c).
 * Unreachable in US: only caller func_87C03370 (//@src/fragments/minigame_actor_framework/fragment48_258D80.c) has no callers. */
// PORT: func_80004B78 is declared in port_types.h
void *func_8004DE3C(void *arg0, s32 arg1) { // PORT: arg0 is a pool state (was s32)
    void *var_v1 = NULL;
    if (D_80097120 != NULL && D_80097120->archives[8] != NULL) {
        var_v1 = func_80004B78(arg0, D_80097120->archives[8], arg1);
    }
    return var_v1;
}

// PORT: archive 8 (D_80097120->archives[8]) holds the model library: each file is a relocatable blob whose entry is a
// small MIPS function. Called with (0, 0) it returns a descriptor { u8 pad[3]; u8 count; u32 ?; u32 table } in the
// blob's big-endian data, and table[index] is the N64 (pseudo) address of the model's geo layout. The blob's code
// cannot run here, so Port_CallBlobEntry interprets it (as for the stage files, fragment79_379450.c). The decomp then
// stored the processed node over table[index]; that cache is dropped (the host would have to store a pointer in a
// 32-bit word), so every call builds the model again.
typedef struct ModelLibraryDescriptor {
    u8 pad[8];
    u32 table; // N64 address of the layout address table
} ModelLibraryDescriptor;

extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern void Port_BuildModelAnimationBank(S1_MemoryBlock *pool, void *blob); // PORT: 41B60.c
static const ModelLibraryDescriptor *ModelLibrary_Descriptor(void *blob) {
    return (const ModelLibraryDescriptor *)Util_ConvertAddrToVirtAddr(Port_CallBlobEntry(blob, 0, 0));
}

// the blob of archive-8 file `id`, or NULL
static void *ModelLibrary_Blob(s32 id) {
    if (D_80097120 != NULL && D_80097120->archives[8] != NULL) {
        return BinArchive_GetLoadedFile(D_80097120->archives[8], id);
    }
    return NULL;
}

// The N64 address of the geo layout `index` of the model blob (0 if the blob is not loaded).
static uintptr_t ModelLibrary_Layout(void *blob, s32 index) {
    const ModelLibraryDescriptor *descriptor;
    const u32 *table;

    if (blob == NULL) {
        return 0;
    }
    descriptor = ModelLibrary_Descriptor(blob);
    if (descriptor == NULL) {
        return 0;
    }
    table = (const u32 *)Util_ConvertAddrToVirtAddr(PORT_BE32(descriptor->table));
    return table != NULL ? PORT_BE32(table[index]) : 0;
}

/* Calls the loaded file arg0 of the archive at D_80097120 offset 0x24 as a function and returns entry arg1 of the
 * table it returns. Called by the two accessors after it in this file. */
// The N64 address of the geo layout `index` of model `id` (0 if the blob is not loaded).
uintptr_t func_8004DE84(s32 arg0, s32 arg1) {
    return ModelLibrary_Layout(ModelLibrary_Blob(arg0), arg1);
}

/* Returns entry 0 of the layout table of model library file `arg0` (func_8004DE84 calls the loaded file to get its descriptor). Before the model is built this entry is the geo layout that ModelLibrary_BuildModel passes to process_geo_layout; ModelLibrary_BuildModel then stores the built node in the same slot when the index is below the descriptor's count byte.
 * Declared void here; the value stays in v0. Called by func_80071984 (//@src/72540.c) and the Scyther mini-game. */
s32 ModelLibrary_GetFirstLayout(s32 arg0) { // PORT: was void; callers read v0
    return (s32)func_8004DE84(arg0, 0);
}

/* Builds geo layout index of model library file id in pool and caches the node in the file's
 * layout table. */
// Builds model `id`'s layout `index` in `pool`; the node's getAnimationBank slot holds the blob (Port_SceneAnimationBank).
u8* ModelLibrary_BuildModel(void *pool, s32 id, s32 index) {
    u8* result = NULL;
    void *blob = ModelLibrary_Blob(id); // PORT: loaded once, the node and its animation bank must name the same copy
    uintptr_t entry = ModelLibrary_Layout(blob, index);

    if (entry != 0) {
        result = process_geo_layout(pool, (void *)entry);
        if (result != NULL) {
            Port_BuildModelAnimationBank(pool, blob); // PORT: the host bank getAnimationBank(0) returns for the blob
            Model_SetAnimationBlob(result, blob);
        }
    }
    return result;
}

/* Builds layout 0 of model library file arg1 in pool arg0 through ModelLibrary_BuildModel and returns
 * the built node. Untinted counterpart of ModelLibrary_BuildFirstTintedModel. Called by func_80071984
 * (src/72540.c) and most mini-game fragments. */
void *ModelLibrary_BuildFirstModel(void *arg0, s32 arg1) { // PORT: pool and result are pointers (were s32)
    return ModelLibrary_BuildModel(arg0, arg1, 0);
}

typedef ColorAdjustment Func8004DFECArg;
extern void *ModelLibrary_BuildTintedModel(void *arg0, s32 arg1, s32 arg2, Func8004DFECArg arg3);
/* Builds layout 0 of model library file `arg1` in pool `arg0` with color adjustment `arg2` through ModelLibrary_BuildTintedModel.
 * Used by the mini-game scene setups for per-player tinted models. */
void *ModelLibrary_BuildFirstTintedModel(void *arg0, s32 arg1, Func8004DFECArg arg2) {
    return ModelLibrary_BuildTintedModel(arg0, arg1, 0, arg2);
}

extern void Model_AdjustTextureColors(u8*, Func8004DFECArg);
/* Builds geo layout index of model library file id in pool, applies color adjustment tint to its
 * textures and caches the node in the file's layout table. */
void* ModelLibrary_BuildTintedModel(void *pool, s32 id, s32 index, Func8004DFECArg tint) {
    u8* result = ModelLibrary_BuildModel(pool, id, index); // PORT: the same build, then the tint

    if (result != NULL && tint.raw != 0) {
        Model_AdjustTextureColors(result, tint);
    }
    return result;
}

// Loads texture `index` of file `id` of the trainer image archive (archives[9], N64 +0x28) from ROM into
// destination (0x2008 bytes, allocated when NULL): the file starts with a big-endian count and offsets that,
// like ResourceManager_GetTexture's, count from 8 bytes before their own word.
// PORT: host pointers (the decomp truncated them to u32), and the loaded texture's header is byte-swapped the
// way ResourceManager_LoadTextureFile swaps the texture archive's.
u8* ResourceManager_LoadTrainerImage(u8* destination, s32 id, s32 index) {
    s32 allocated = 0;
    s32 loaded = 0;
    BinArchive *archive;
    uintptr_t chunk;
    u32 *header;
    {
        s32 handled; // PORT: a picture of the extra castle trainers (glc_extra_trainers.c)
        u8* extra = Port_GlcExtra_Picture(destination, id, index, &handled);
        if (handled) {
            return extra;
        }
    }
    if (D_80097120 != NULL) {
        archive = D_80097120->archives[9];
        if (archive != NULL) {
            if (destination == NULL) {
                destination = main_pool_alloc(0x2008, 0);
                allocated = 1;
            }
            if (destination != NULL && id >= 0 && (u32)id < archive->num_files) {
                chunk = archive->files[id].offset + archive->romStart;
                header = main_pool_alloc(0x10, 1);
                if (header != NULL) {
                    Dma_ReadRomChunks((u8*)header, (u8*)chunk, (u8*)(chunk + 0x10), 0);
                    if (index >= 0 && index < (s32)PORT_BE32(header[0])) {
                        uintptr_t start = PORT_BE32(header[index + 1]) + chunk - 8;
                        Dma_ReadRomChunks(destination, (u8*)start, (u8*)(start + 0x2008), 0);
                        ((u16 *)destination)[0] = PORT_BE16(((u16 *)destination)[0]);
                        ((u16 *)destination)[1] = PORT_BE16(((u16 *)destination)[1]);
                        ((u16 *)destination)[3] = PORT_BE16(((u16 *)destination)[3]);
                        loaded = 1;
                    }
                    main_pool_try_free(header);
                }
            }
            if (loaded == 0) {
                if (allocated != 0) {
                    main_pool_try_free(destination);
                }
                destination = NULL;
            }
        }
    }
    return destination;
}
