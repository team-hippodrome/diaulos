#include "global.h"
#include <stdarg.h>
#include "47580.h"
#include "3280.h"
#include "44E70.h"
#include "7A50.h"
#include "C180.h"
#include "35D40.h"
#include "3E40.h"
#include "4420.h"
#include "4CC20.h"
#include "language_rom.h" // PORT: translated text in the Unicode glyphs
#include "text_glyphs.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: main_pool_try_free is declared in main_pool.h



static u8 sFontHeader[4]; // PORT: see Font_LoadAnkTables
// PORT: the six font records (12 bytes each on the N64, at offset 0 of the 0x80-byte font state D_80126F50) and the
// font archive pointer (at 0x48) hold host pointers, so they are kept here; the state block keeps its N64 byte layout
// for the fields from 0x48 on (the cached texture at 0x4C, the font stack at 0x74, flags at 0x7A..0x7E). There is
// one font state at a time.
static struct FontHeightRecord sFontRecords[6];
static void *sFontArchive;
// PORT: the item groups (a host struct FontItemGroup array) the N64 kept at 0x50 of the font state: a host pointer
// would overlap the colour stack at 0x54
static struct FontItemGroup *sFontItemGroups;
#define FONT_BITMAP_OFFSET ((u16)((sFontHeader[2] << 8) | sFontHeader[3])) // PORT: was D_80126F5A (big-endian u16)

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern u32 D_437670;
u32 Port_LangRomFont(s32 which, u32 usAddress); // PORT: language_rom.cpp

// PORT: the font header the decomp keeps at D_80126F58: mode, extra count and bitmap offset bytes, then three u32
// table pointers (D_80126F5C, D_80126F60, D_80126F64). The pointers are host pointers here, so they live apart.
static u8 *sFontTables[3];
#define D_80126F58 sFontHeader
#define D_80126F5C sFontTables[0]
#define D_80126F60 sFontTables[1]
#define D_80126F64 sFontTables[2]

u8 *Font_LoadAnkTables(void) {
    u8 *blob;
    s32 count;
    u32 offset;

    main_pool_push_state(0x414E4B50);
    D_80126F50 = NULL;
    D_80126F58[0] = 0xFF;
    // PORT: a language ROM's fonts (the Japanese ROM's kana; language_rom.h)
    blob = Asset_LoadCompressed((u8 *)(uintptr_t)Port_LangRomFont(0, (u32)(uintptr_t)&D_437670),
                         (u8 *)(uintptr_t)Port_LangRomFont(1, (u32)(uintptr_t)&D_437750), 0, 0);
    if (blob != NULL) {
        // the ROM header: u8 mode, u8 extraCount, u16 bitmap offset, then three big-endian table offsets
        _bcopy(blob, D_80126F58, 4);
        sFontTables[0] = sFontTables[1] = sFontTables[2] = NULL;
        if ((offset = PORT_BE32(((u32 *)blob)[1])) != 0) {
            _bcopy(blob + offset, D_80126F68, 0x60);
            D_80126F5C = D_80126F68;
        }
        if ((offset = PORT_BE32(((u32 *)blob)[2])) != 0) {
            count = 0x60;
            if (D_80126F58[1] < 0x21) {
                count = D_80126F58[1] + 0x60;
            }
            _bcopy(blob + offset, D_80126FC8, count);
            D_80126F60 = D_80126FC8;
        }
        if ((offset = PORT_BE32(((u32 *)blob)[3])) != 0) {
            _bcopy(blob + offset, D_80127048, 0x53);
            D_80126F64 = D_80127048;
        }
    }
    main_pool_pop_state(0x414E4B50);
    return D_80126F58;
}

s32 Font_StackSetFont(u8 *arg0, s32 arg1, s32 arg2) {
    s32 result;
    u8 value;
    result = 1;
    if (arg1 != 0) {
        if (arg1 != 1) {
            result = 0;
        } else {
            value = arg0[0x7B];
            if (value < 3) {
                arg0[0x7B] = value + 1;
            } else {
                result = 0;
            }
        }
    }
    if (result) {
        (arg0 + arg0[0x7B])[0x74] = arg2;
    }
    return result;
}

void Font_StackPopFont(u8 *arg0) {
    if (arg0[0x7B] > 0) {
        arg0[0x7B]--;
    }
}

s32 Font_SelectLoadedFont(u8 *state, s32 mode, s32 font) {
    s32 result;
    s32 index;
    result = 0;
    if (state != NULL) {
        index = Font_IdToSlot(font);
        if (sFontRecords[index].data != NULL) {
            result = Font_StackSetFont(state, mode, font);
            state[0x7A] &= ~2;
        }
    }
    return result;
}

// PORT: the opacity text is drawn at (Port_TextSetOpacity), for the port's enhancement windows that fade their text
// in and out with them. The colour stacks keep the colours the game set; only what reaches the RDP is scaled.
extern u8 *D_80126F50;
static u8 sPortTextOpacity = 255;

static u8 Port_TextAlpha(u8 a) {
    return (sPortTextOpacity == 255) ? a : (u8)((a * sPortTextOpacity) / 255);
}

void Port_TextSetOpacity(u8 opacity) {
    u8 *state = D_80126F50;
    u8 *color;

    if (opacity == sPortTextOpacity) {
        return;
    }
    sPortTextOpacity = opacity;
    if (state == NULL) {
        return;
    }
    // redraw the current colours at the new opacity
    color = state + 0x54 + (state[0x7C] << 2);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, color[0], color[1], color[2], Port_TextAlpha(color[3]));
    color = state + 0x64 + (state[0x7D] << 2);
    gDPSetPrimColor(D_800D0510++, 0, 0, color[0], color[1], color[2], Port_TextAlpha(color[3]));
}

s32 Font_StackSetEnvColor(u8 *arg0, s32 arg1, u8 *arg2) {
    s32 result;
    u8 value;
    result = 1;
    if (arg1 != 0) {
        if (arg1 != 1) {
            result = 0;
        } else {
            value = arg0[0x7C];
            if (value < 3) {
                arg0[0x7C] = value + 1;
            } else {
                result = 0;
            }
        }
    }
    if (result) {
        *(struct PackedWord *)((u8 *)arg0 + (arg0[0x7C] << 2) + 0x54) = *(struct PackedWord *)arg2;
    }
    return result;
}

void Font_PopEnvColor(u8 *arg0) {
    struct { u8 r, g, b, a; } color;
    if (arg0[0x7C] > 0) {
        arg0[0x7C]--;
        *(u32 *)&color = ((u32 *)(arg0 + 0x54))[arg0[0x7C]];
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, color.r, color.g, color.b, Port_TextAlpha(color.a));
    }
}

s32 Font_StateSetEnvColor(u8 *state, s32 mode, s32 r, s32 g, s32 b, s32 a) {
    s32 result;
    struct { u8 r, g, b, a; } color;
    result = 0;
    if (state != NULL) {
        color.r = r;
        color.g = g;
        color.b = b;
        color.a = a;
        if (*(u32 *)&color != ((u32 *)(state + 0x54))[state[0x7C]]) {
            result = Font_StackSetEnvColor(state, mode, (u8 *)&color);
            if (result != 0) {
                gDPPipeSync(D_800D0510++);
                gDPSetEnvColor(D_800D0510++, color.r, color.g, color.b, Port_TextAlpha(color.a));
            }
        }
    }
    return result;
}

s32 Font_StackSetPrimColor(u8 *arg0, s32 arg1, u8 *arg2) {
    s32 result;
    u8 value;
    result = 1;
    if (arg1 != 0) {
        if (arg1 != 1) {
            result = 0;
        } else {
            value = arg0[0x7D];
            if (value < 3) {
                arg0[0x7D] = value + 1;
            } else {
                result = 0;
            }
        }
    }
    if (result) {
        *(struct PackedWord *)((u8 *)arg0 + (arg0[0x7D] << 2) + 0x64) = *(struct PackedWord *)arg2;
    }
    return result;
}

void Font_PopPrimColor(u8 *arg0) {
    struct { u8 r, g, b, a; } color;
    if (arg0[0x7D] > 0) {
        arg0[0x7D]--;
        *(u32 *)&color = ((u32 *)(arg0 + 0x64))[arg0[0x7D]];
        gDPPipeSync(D_800D0510++);
        gDPSetPrimColor(D_800D0510++, 0, 0, color.r, color.g, color.b, Port_TextAlpha(color.a));
    }
}

s32 Font_StateSetPrimColor(u8 *state, s32 mode, s32 r, s32 g, s32 b, s32 a) {
    s32 result;
    struct { u8 r, g, b, a; } color;
    result = 0;
    if (state != NULL) {
        color.r = r;
        color.g = g;
        color.b = b;
        color.a = a;
        if (*(u32 *)&color != ((u32 *)(state + 0x64))[state[0x7D]]) {
            result = Font_StackSetPrimColor(state, mode, (u8 *)&color);
            if (result != 0) {
                gDPPipeSync(D_800D0510++);
                gDPSetPrimColor(D_800D0510++, 0, 0, color.r, color.g, color.b, Port_TextAlpha(color.a));
            }
        }
    }
    return result;
}

void Font_StateSetLineHeight(u8 *arg0, s32 arg1) {
    arg0[0x79] = (u8)arg1;
}

s32 Font_GetJisGlyphIndex(u16 arg0) {
    s32 result;
    s32 index;
    result = 0;
    // PORT: the US code draws some symbols as one Latin-1 byte (the battle HUD's gender mark, BattleUi_DrawNicknameWithGender: 0xA9 male,
    // 0xBE female; POKéMON's 0xE9). With a Japanese font (mode 0, a Japanese language ROM) they become their EUC-JP
    // characters (the masks below would turn them into ASCII).
    switch (arg0) {
        case 0xA9:
            arg0 = 0xA1E9; // ♂
            break;
        case 0xBE:
            arg0 = 0xA1EA; // ♀
            break;
        case 0xE9:
            arg0 = 'e';
            break;
    }
    arg0 &= 0x7F7F;
    arg0 &= 0xFFFF;
    if (arg0 >= 0x20 && arg0 < 0x80) { index = arg0 - 0x20; result = D_80126F5C[index]; }
    else if (arg0 >= 0x2120 && arg0 < 0x2180) { index = arg0 - 0x2120; result = D_80126F60[index]; }
    else if (arg0 >= 0x2330 && arg0 < 0x233A) result = arg0 - 0x2320;
    else if (arg0 >= 0x2341 && arg0 < 0x235B) result = arg0 - 0x2327;
    else if (arg0 >= 0x2361 && arg0 < 0x237B) result = arg0 - 0x22CC;
    else if (arg0 >= 0x2421 && arg0 < 0x2474) { index = arg0 - 0x2421; result = D_80126F64[index] + 0xAF; }
    else if (arg0 >= 0x2521 && arg0 < 0x2574) { index = arg0 - 0x2521; result = D_80126F64[index] + 0x45; }
    else if (arg0 == 0x2574) result = 0xFF;
    return result;
}

s32 Font_GetAnkGlyphIndex(u16 arg0) {
    s32 result;
    s32 code;
    arg0 &= 0xFF;
    result = 0;
    code = arg0;
    if (arg0 >= 0x20 && arg0 < 0x80) {
        result = (D_80126F5C - 0x20)[arg0];
        goto done;
    }
    if (code >= 0x90 && code < 0x100) {
        result = (D_80126F60 - 0x90)[code];
    }
done:
    return result;
}

s32 Font_GetGlyphIndex(u16 arg0) {
    s32 result;
    if (D_80126F58[0] == 0) {
        result = Font_GetJisGlyphIndex(arg0);
    } else {
        result = Font_GetAnkGlyphIndex(arg0);
    }
    return result;
}

s32 Font_IdToSlot(s32 arg0) {
    s32 result = 0;

    switch (arg0) {
        case 1:
            break;
        case 2:
            result = 1;
            break;
        case 4:
            result = 2;
            break;
        case 8:
            result = 3;
            break;
        case 16:
            result = 4;
            break;
        case 32:
            result = 5;
            break;
    }
    return result;
}
/* mkdraft:Font_SizeToId begin */
s32 Font_SizeToId(s32 arg0) {
    s32 result = 0;

    switch (arg0) {
        case 10:
            result = 1;
            break;
        case 12:
            result = 2;
            break;
        case 16:
            result = 4;
            break;
        case 20:
            result = 8;
            break;
        case 24:
            result = 16;
            break;
        case 32:
            result = 32;
            break;
    }
    return result;
}
/* mkdraft:Font_SizeToId end */

void *func_800471B4(void *dest, const void *src, s32 size) { return (u8 *)memcpy(dest, src, size) + size; }

s32 Font_GetGlyphAdvance(u8 *font, s32 unused, u16 glyph) {
    s32 index;
    s32 width;

    index = Font_GetGlyphIndex(glyph);
    /* The font record stores its byte-width table pointer at +4. */
    width = ((struct FontHeightRecord *)font)->data[index]; // PORT: the record's data pointer (was the word at +4)
    if (Game_GetLanguageMode() == 0 && (D_80094FB4 & 1)) {
        width = *(s16 *)(font + 2);
    }
    return width;
}

s32 Font_GetFontHeight(u8 *state, s32 font) {
    s32 index;
    struct FontHeightRecord *record;
    s32 result;
    result = 0;
    if (font == 0) {
        index = Font_IdToSlot(((struct FontHeightState *)state)->fontStack[state[0x7B]]);
    } else {
        index = Font_IdToSlot(font);
    }
    record = &sFontRecords[index];
    if (record->data != 0) {
        result = record->height;
    }
    return result;
}

s32 Font_GetHeight(s32 arg0) {
    return Font_GetFontHeight(D_80126F50, arg0);
}

s32 Text_CountLines(u8 *arg0) {
    s32 count;
    s32 value;
    u8 *next;

    count = 1;
    value = *arg0;
    next = arg0;
    next++;
    if (value != 0) {
        do {
            if (value == 10) {
                count++;
            }
            value = *next;
            next++;
        } while (value != 0);
    }
    return count;
}

s32 func_80047318(u8 *arg0)
{
  s32 var_v1;
  u8 new_var;
  u8 *var_a1;
  u8 temp_v0;
  var_v1 = 1;
  new_var = *arg0;
  var_a1 = arg0 + 1;
  if (new_var != 0)
  {
    do
    {
      temp_v0 = *var_a1;
      var_v1 += 1;
      var_a1 += 1;
    }
    while (temp_v0 != 0);
  }
  return var_v1;
}

void Font_OnStateFreed(u8 *arg0, intptr_t arg1) { // PORT: a pool function
    D_80126F50 = 0;
}

void Font_FreeSetAsset(u8 *arg0, intptr_t arg1) // PORT: a pool function
{
  s32 temp_v1;
  ;
  if (D_80126F50 != 0)
  {
    sFontRecords[arg1].data = NULL; // PORT: was the record's words at 4 and 8
    sFontRecords[arg1].unk08 = NULL;
  }
}

// PORT: Font_GetFontAsset is declared in 47580.h
// PORT: main_pool_set_func is declared in main_pool.h
void Font_LoadSet(s32 font, s32 width, s32 height) {
    s32 index;
    struct FontHeightRecord *record;
    u8 *data;

    index = Font_IdToSlot(font);
    record = &sFontRecords[index];
    if (record->data == NULL) {
        data = Font_GetFontAsset(sFontArchive, font); // PORT: was the word at 0x48
        record->unk00 = width;
        record->height = height;
        record->data = data;
        record->unk08 = data + FONT_BITMAP_OFFSET;
        main_pool_set_func(data, index, (void *)Font_FreeSetAsset);
        D_80126F50[0x7E] = font;
    }
}

void Font_LoadSizes(s32 arg0) {
    if (D_80126F50 != NULL) {
        if (arg0 & 0x20) {
            Font_LoadSet(0x20, 0x10, 0x10);
        }
        if (arg0 & 0x10) {
            Font_LoadSet(0x10, 0x18, 0x18);
        }
        if (arg0 & 8) {
            Font_LoadSet(8, 0x18, 0x14);
        }
        if (arg0 & 4) {
            Font_LoadSet(4, 0x10, 0x10);
        }
        if (arg0 & 2) {
            Font_LoadSet(2, 0x10, 0xC);
        }
        if (arg0 & 1) {
            Font_LoadSet(1, 0x10, 0xA);
        }
    }
}

extern u32 D_446E30;
// PORT: BinArchive_Open is declared in port_types.h
void *Font_OpenArchive(void) {
    return BinArchive_Open((void *)(uintptr_t)Port_LangRomFont(1, (u32)(uintptr_t)&D_437750),
                           (void *)(uintptr_t)Port_LangRomFont(2, (u32)(uintptr_t)&D_446E30), 1, 1); // PORT
}

// PORT: BinArchive_GetFile is declared in port_types.h
s32 Font_IdToSlot(s32);

u8 *Font_GetFontAsset(void *arg0, s32 arg1) { // PORT: arg0 is the archive
    return BinArchive_GetFile(arg0, Font_IdToSlot(arg1));
}

// PORT: main_pool_alloc_with_func is declared in main_pool.h
u8 *Font_Init(s32 flags, s32 side) {
    D_80126F50 = (u8 *)main_pool_alloc_with_func(0x80, side, 0x50524E54, (void *)Font_OnStateFreed);
    if (D_80126F50 != NULL) {
        _bzero(D_80126F50, 0x80);
        sFontItemGroups = NULL; // PORT: was in the zeroed block
        Font_EnableGlyphClipping();
        memset(sFontRecords, 0, sizeof(sFontRecords)); // PORT: the records were in the zeroed block
        sFontArchive = Font_OpenArchive(); // PORT: was stored at 0x48
        Font_LoadSizes(flags);
        D_80094FB4 = 0;
    }
    return D_80126F50;
}

extern u8 *D_80126F50; void func_80047610(void) { main_pool_try_free(D_80126F50); }

void Font_SetFlags(u16 arg0) { D_80094FB4 |= arg0; }

extern u16 D_80094FB4; void func_80047650(u16 arg0) { D_80094FB4 &= ~arg0; }


void Font_EnableGlyphClipping(void) {
    D_80126F50[0x7A] |= 4;
}

void Font_DisableGlyphClipping(void) { D_80126F50[0x7A] = (u8)(D_80126F50[0x7A] & ~4); }

void Font_ClearItemGroups(void *arg0, s32 arg1) { // PORT: arg0 is a struct FontItemGroup array (0x10-byte records on the N64)
    s32 index;

    for (index = 0; index < arg1; index++) {
        _bzero(&((struct FontItemGroup *)arg0)[index], sizeof(struct FontItemGroup));
    }
}

s32 Font_SetItemGroups(void *arg0, s32 arg1) { s32 result = 0; if (arg1 > 0 && arg1 < 0x100 && D_80126F50 != NULL) { sFontItemGroups = (struct FontItemGroup *)arg0; /* PORT: was 0x50 of the state */ D_80126F50[0x7F] = arg1; result = 1; } return result; }

// PORT: the decomp's current form (pokestadiumgs src/47580.c): typed groups, pointer arguments
s32 Font_SetItemGroupAsset(s32 arg0, void *arg1, void *arg2, s32 arg3) {
    struct FontItemGroup *groups;
    s32 var_v1;

    var_v1 = 0;
    if (D_80126F50 != NULL) {
        groups = sFontItemGroups;
        if (groups != NULL) {
            if (arg0 < (s32)D_80126F50[0x7F]) {
                groups[arg0].asset = (u16 *)arg1;
                groups[arg0].unk_08 = (void (*)(void *, void *))arg2;
                groups[arg0].unk_0C = arg3;
                var_v1 = 1;
            }
        }
    }
    return var_v1;
}

s32 Font_IsTagSeparator(s32 arg0) {
    s32 var_v1;

    var_v1 = 0;
    if ((arg0 == 9) || (arg0 == 0x20) || (arg0 == 0x2C) || (arg0 == 0x3E)) {
        var_v1 = 1;
    }
    return var_v1;
}

u8 *Font_NextTagToken(u8 *dest, u8 *input) {
    s32 character;
    u8 *output;
    u8 *cursor;
    s32 started;

    character = *input;
    output = dest;
    started = 0;
    cursor = input + 1;
    if (character != 0) {
        do {
            if (started == 0) {
                if (Font_IsTagSeparator(character) == 0) {
                    *output++ = character;
                    started = 1;
                }
            } else {
                if (Font_IsTagSeparator(character) != 0) {
                    break;
                }
                *output++ = character;
            }
        } while ((character = *cursor++) != 0);
    }
    *output = 0;
    return cursor;
}

s32 Text_LookupMarkupTag(const s8 * arg0) {
    s32 result = 25;
    if (HAL_Strcmp(arg0, "FONT") == 0) {
        result = 0;
    }
    else if (HAL_Strcmp(arg0, "COL1") == 0) {
        result = 1;
    }
    else if (HAL_Strcmp(arg0, "COL2") == 0) {
        result = 2;
    }
    else if (HAL_Strcmp(arg0, "TEX") == 0) {
        result = 3;
    }
    else if (HAL_Strcmp(arg0, "LINE") == 0) {
        result = 4;
    }
    else if (HAL_Strcmp(arg0, "FACE") == 0) {
        result = 5;
    }
    else if (HAL_Strcmp(arg0, "DIST") == 0) {
        result = 6;
    }
    else if (HAL_Strcmp(arg0, "WAZA") == 0) {
        result = 7;
    }
    else if (HAL_Strcmp(arg0, "KOKA") == 0) {
        result = 8;
    }
    else if (HAL_Strcmp(arg0, "NEMURI") == 0) {
        result = 9;
    }
    else if (HAL_Strcmp(arg0, "DOKU") == 0) {
        result = 10;
    }
    else if (HAL_Strcmp(arg0, "DOKUDOKU") == 0) {
        result = 11;
    }
    else if (HAL_Strcmp(arg0, "YAKEDO") == 0) {
        result = 12;
    }
    else if (HAL_Strcmp(arg0, "KOHRI") == 0) {
        result = 13;
    }
    else if (HAL_Strcmp(arg0, "MAHI") == 0) {
        result = 14;
    }
    else if (HAL_Strcmp(arg0, "HIRUMI") == 0) {
        result = 15;
    }
    else if (HAL_Strcmp(arg0, "SHIBARI") == 0) {
        result = 16;
    }
    else if (HAL_Strcmp(arg0, "KONRAN") == 0) {
        result = 17;
    }
    else if (HAL_Strcmp(arg0, "MEROMERO") == 0) {
        result = 18;
    }
    else if (HAL_Strcmp(arg0, "NOROI") == 0) {
        result = 19;
    }
    else if (HAL_Strcmp(arg0, "AKUMU") == 0) {
        result = 20;
    }
    else if (HAL_Strcmp(arg0, "YADORIGI") == 0) {
        result = 21;
    }
    else if (HAL_Strcmp(arg0, "HARE") == 0) {
        result = 22;
    }
    else if (HAL_Strcmp(arg0, "AME") == 0) {
        result = 23;
    }
    else if (HAL_Strcmp(arg0, "SUNA") == 0) {
        result = 24;
    }
    return result;
}



s32 Text_LookupMarkupOperation(const s8 *arg0) {
    s32 result = -1;
    if (HAL_Strcmp(arg0, "LOAD") == 0) {
        result = 0;
    } else if (HAL_Strcmp(arg0, "PUSH") == 0) {
        result = 1;
    } else if (HAL_Strcmp(arg0, "POP") == 0) {
        result = 10;
    }
    return result;
}

s32 Font_ParseTagInt(u8 *arg0) {
    u8 *p;
    u8 *start;
    s32 total;
    s32 place;

    total = 0;
    place = 1;
    p = arg0;
    start = arg0;
    while (*p != 0) {
        p++;
    }
    p--;
    while (start != p) {
        total += place * (*p - '0');
        place *= 10;
        p--;
    }
    if (*p == '-') {
        total = -total;
    } else {
        total += place * (*p - '0');
    }
    return total;
}

void Font_TagFont(u8 *arg0, u8 *arg1) {
    u8 buffer[32];
    s32 mode;
    s32 value;

    arg1 = Font_NextTagToken(buffer, arg1);
    if (arg0 != 0) {
        mode = Text_LookupMarkupOperation((const s8 *)buffer);
        switch (mode) {
        case 0:
        case 1:
            Font_NextTagToken(buffer, arg1);
            value = Font_SizeToId(Font_ParseTagInt(buffer));
            if (value != 0) {
                Font_SelectLoadedFont(arg0, mode, value);
            }
            break;
        case 10:
            Font_StackPopFont(arg0);
            break;
        }
    }
}


void Font_TagEnvColor(u8 *arg0, u8 *arg1) {
    u8 buffer[0x20];
    s32 type;
    u8 value3;
    u8 value2;
    u8 value1;

    arg1 = Font_NextTagToken(buffer, arg1);
    type = Text_LookupMarkupOperation(buffer);

    switch (type) {
        case 0:
        case 1:
            arg1 = Font_NextTagToken(buffer, arg1);
            value3 = Font_ParseTagInt(buffer);

            arg1 = Font_NextTagToken(buffer, arg1);
            value2 = Font_ParseTagInt(buffer);

            arg1 = Font_NextTagToken(buffer, arg1);
            value1 = Font_ParseTagInt(buffer);

            arg1 = Font_NextTagToken(buffer, arg1);
            Font_StateSetEnvColor(arg0, type, value3, value2, value1, Font_ParseTagInt(buffer) & 0xFF);
            break;

        case 10:
            Font_PopEnvColor(arg0);
            break;
    }
}

void Text_ApplyCol2Tag(u8 *arg0, u8 *arg1) {
    u8 buffer[0x20];
    s32 type;
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
    u32 current;
    u8 color[4];

    arg1 = Font_NextTagToken(buffer, arg1);
    type = Text_LookupMarkupOperation((s8 *)buffer);
    switch (type) {
        case 0:
        case 1:
            arg1 = Font_NextTagToken(buffer, arg1);
            red = Font_ParseTagInt(buffer);
            arg1 = Font_NextTagToken(buffer, arg1);
            green = Font_ParseTagInt(buffer);
            arg1 = Font_NextTagToken(buffer, arg1);
            blue = Font_ParseTagInt(buffer);
            arg1 = Font_NextTagToken(buffer, arg1);
            alpha = Font_ParseTagInt(buffer);
            if (Font_StateSetPrimColor(arg0, type, red, green, blue, alpha)) {
                current = ((u32 *)(arg0 + 0x54))[arg0[0x7C]];
                color[0] = red;
                color[1] = green;
                color[2] = blue;
                color[3] = alpha;
                if (arg0[0x7A] & 1) {
                    if (current == *(u32 *)color) {
                        Font_DisableTwoCycleTexturing();
                    }
                } else if (current != *(u32 *)color) {
                    Font_EnableTwoCycleTexturing();
                }
            }
            break;
        case 10:
            Font_PopPrimColor(arg0);
            break;
    }
}

// PORT: Util_Malloc is declared in port_types.h
extern s32 Texture_GetWidth(u16 *);
extern s32 Texture_GetHeight(u16 *);
void Text_ApplyTexTag(u8 *state, u8 *input, s32 *x, s32 y, s32 append) {
    u8 buffer[32];
    s32 index;
    struct FontItemGroup *group;
    u16 *asset;
    struct FontQueuedItem *node;
    struct FontQueuedItem **link;
    Font_NextTagToken(buffer, input);
    index = Font_ParseTagInt(buffer);
    if (state != NULL && x != NULL && sFontItemGroups != NULL /* PORT: was 0x50 of the state */ && index < state[0x7F]) {
        group = &sFontItemGroups[index];
        asset = group->asset;
        if (asset != NULL) {
            if (append != 0) {
                node = Util_Malloc(sizeof(*node));
                link = &group->head;
                while (*link != NULL) {
                    link = &(*link)->next;
                }
                _bzero(node, sizeof(*node));
                *link = node;
                node->x = *x;
                node->y = y - Texture_GetHeight(asset) / 2;
                node->flags |= 1;
                node->flags |= 2;
                node->next = NULL;
            }
            *x += Texture_GetWidth(asset) + (s8)state[0x78];
        }
    }
}

void Font_TagLineHeight(u8 *arg0, u8 *arg1) { u8 temp[0x20]; Font_NextTagToken(temp, arg1); Font_StateSetLineHeight(arg0, Font_ParseTagInt(temp)); }

s32 Font_StateSetLetterSpacing(u8 *arg0, s32 value) { if (Game_GetLanguageMode() != 0) value = 0; arg0[0x78] = value; return 1; }

s32 Font_TagLetterSpacing(u8 *arg0, u8 *arg1) { u8 temp[0x20]; Font_NextTagToken(temp, arg1); return Font_StateSetLetterSpacing(arg0, Font_ParseTagInt(temp)); }

void Text_ParseFaceTagArgs(u8 *text) {
    u8 buffer[0x20];

    text = Font_NextTagToken(buffer, text);
    if (buffer[0] != 0) {
        D_80094FA0 = Font_ParseTagInt(buffer);
    } else {
        D_80094FA0 = -1;
    }
    Font_NextTagToken(buffer, text);
    if (buffer[0] != 0) {
        D_80094FA4 = Font_ParseTagInt(buffer);
    } else {
        D_80094FA4 = -1;
    }
}

void Text_ParseBattleTriggerTagArgs(u8 *text) {
    u8 buffer[0x40];

    text = Font_NextTagToken(buffer, text);
    if (buffer[0] != 0) {
        D_80094FB0 = Font_ParseTagInt(buffer);
    } else {
        D_80094FB0 = 0;
    }
    Font_NextTagToken(buffer, text);
    if (buffer[0] != 0) {
        D_80094FAC = Font_ParseTagInt(buffer);
    } else {
        D_80094FAC = 0;
    }
}

void Text_ParseStatusTriggerTagArg(u8 *arg0) {
    u8 buffer[0x40];

    Font_NextTagToken(buffer, arg0);
    if (buffer[0] != 0) {
        D_80094FAC = Font_ParseTagInt(buffer);
    } else {
        D_80094FAC = 0;
    }
}

u8 *Text_ProcessMarkupTag(u8 *state, u8 *input, s32 *x, s32 y, s32 draw) {
    u8 token[32];
    u8 buffer[128];
    u8 *output;
    s32 finished;
    s32 character;

    output = buffer;
    finished = 0;
    while (finished == 0) {
        character = *input;
        switch (character) {
        case 0:
            finished = -1;
            break;
        case '>':
            finished = 1;
            break;
        }
        if (finished == 0) {
            *output++ = character;
            input++;
        }
    }
    *output = 0;
    output = Font_NextTagToken(token, buffer);
    if (draw != 0) {
        switch (Text_LookupMarkupTag((const s8 *)token)) {
        case 0:
            Font_TagFont(state, output);
            break;
        case 1:
            Font_TagEnvColor(state, output);
            break;
        case 2:
            Text_ApplyCol2Tag(state, output);
            break;
        case 3:
            Text_ApplyTexTag(state, output, x, y, draw);
            break;
        case 4:
            Font_TagLineHeight(state, output);
            break;
        case 6:
            Font_TagLetterSpacing(state, output);
            break;
        }
    } else {
        switch (Text_LookupMarkupTag((const s8 *)token)) {
        case 0:
            Font_TagFont(state, output);
            break;
        case 3:
            Text_ApplyTexTag(state, output, x, y, draw);
            break;
        case 5:
            Text_ParseFaceTagArgs(output);
            break;
        case 6:
            Font_TagLetterSpacing(state, output);
            break;
        case 7:
            D_80094FA8 = 8;
            Text_ParseBattleTriggerTagArgs(output);
            break;
        case 8:
            D_80094FA8 = 12;
            Text_ParseBattleTriggerTagArgs(output);
            break;
        case 9:
            D_80094FA8 = 6;
            D_80094FB0 = 1;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 10:
            D_80094FA8 = 6;
            D_80094FB0 = 2;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 11:
            D_80094FA8 = 6;
            D_80094FB0 = 3;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 12:
            D_80094FA8 = 6;
            D_80094FB0 = 4;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 13:
            D_80094FA8 = 6;
            D_80094FB0 = 5;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 14:
            D_80094FA8 = 6;
            D_80094FB0 = 6;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 15:
            D_80094FA8 = 6;
            D_80094FB0 = 7;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 16:
            D_80094FA8 = 6;
            D_80094FB0 = 8;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 17:
            D_80094FA8 = 6;
            D_80094FB0 = 9;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 18:
            D_80094FA8 = 6;
            D_80094FB0 = 10;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 19:
            D_80094FA8 = 6;
            D_80094FB0 = 11;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 20:
            D_80094FA8 = 6;
            D_80094FB0 = 12;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 21:
            D_80094FA8 = 6;
            D_80094FB0 = 13;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 22:
            D_80094FA8 = 6;
            D_80094FB0 = 14;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 23:
            D_80094FA8 = 6;
            D_80094FB0 = 15;
            Text_ParseStatusTriggerTagArg(output);
            break;
        case 24:
            D_80094FA8 = 6;
            D_80094FB0 = 16;
            Text_ParseStatusTriggerTagArg(output);
            break;
        }
    }
    if (finished == 1) {
        input++;
    }
    return input;
}

s32 Font_DrawGlyph(u8 *state, s32 x, s32 y, s32 character, s32 draw) {
    s32 index;
    struct FontHeightRecord *record;
    s32 width;
    s32 offset;
    s32 tile;

    index = Font_IdToSlot(((struct FontHeightState *)state)->fontStack[state[0x7B]]);
    record = &sFontRecords[index];
    width = Font_GetGlyphAdvance((u8 *)record, index, character);
    if (x < -0x27F || x >= 0x281) {
        draw = 0;
    } else if (y < -0x1DF || y >= 0x1E1) {
        draw = 0;
    }
    if (draw != 0) {
        offset = Font_GetGlyphIndex(character) * record->unk00 * record->height;
        if (state[0x7A] & 1) {
            if (!(state[0x7A] & 2)) {
                state[0x7A] |= 2;
                gDPLoadMultiBlock(
                    D_800D0510++,
                    record->unk08 + FONT_BITMAP_OFFSET * record->unk00 * record->height, // PORT
                    0x100,
                    1,
                    G_IM_FMT_I,
                    G_IM_SIZ_8b,
                    record->unk00,
                    record->height,
                    0,
                    G_TX_NOMIRROR | G_TX_CLAMP,
                    G_TX_NOMIRROR | G_TX_CLAMP,
                    G_TX_NOMASK,
                    G_TX_NOMASK,
                    G_TX_NOLOD,
                    G_TX_NOLOD
                );
            }
        }
        // PORT: the last loaded glyph, kept as the low 32 bits of its host address (an identity check only)
        if (*(u32 *)(state + 0x4C) != (u32)(uintptr_t)(record->unk08 + offset)) {
            *(u32 *)(state + 0x4C) = (u32)(uintptr_t)(record->unk08 + offset);
            gDPLoadTextureBlock(
                D_800D0510++,
                record->unk08 + offset,
                G_IM_FMT_IA,
                G_IM_SIZ_8b,
                record->unk00,
                record->height,
                0,
                G_TX_NOMIRROR | G_TX_CLAMP,
                G_TX_NOMIRROR | G_TX_CLAMP,
                G_TX_NOMASK,
                G_TX_NOMASK,
                G_TX_NOLOD,
                G_TX_NOLOD
            );
        }
        tile = (state[0x7A] & 1) == 0 ? 1 : 0;
        if (state[0x7A] & 4) {
            GfxRect_DrawTextured(x, y, record->unk00 - 1, record->height, tile << 5, 0, 0x400, 0x400, 0);
        } else {
            gSPPortTextureRectangle( // PORT: wide while gPortWide2DMargin is set (7A50.h)
                D_800D0510++,
                x << 2,
                y << 2,
                (x + tile + record->unk00 - 1) << 2,
                (y + record->height) << 2,
                G_TX_RENDERTILE,
                tile << 5,
                0,
                0x400,
                0x400
            );
        }
    }
    x += width + (s8)state[0x78];
    return x;
}

// PORT: the Portuguese, Japanese and Korean translations are drawn in the Unicode glyphs (src/port/text_glyphs.cpp:
// Unifont, or Plethron Pop) instead of the game font, which has neither Ã/Õ nor kana, kanji or Hangul. The code point
// for the character `character` Font_DrawString read (the cursor after it): a two-byte character past Latin-1
// (language_rom.h Port_TextWideCodepoint, in any language: the Options' language names) moves the cursor past its
// second byte. 0 keeps the game font: the bytes it has symbols at (0x91-0x9F, the Pokédollar 0xA5) and any text while
// the language is one the game font draws.
static u32 Port_TextCodepoint(s32 character, const u8 **cursor) {
    if (character >= 0x81 && character < 0x90 && **cursor >= 0x80) {
        u32 cp = Port_TextWideCodepoint((u8)character, **cursor);
        (*cursor)++;
        return (cp != 0) ? cp : '?';
    }
    if (!Port_TextGlyphsActive()) {
        return 0;
    }
    switch (character) {
        case 0xA9: // the font's male sign
            return 0x2642;
        case 0xBE: // and female sign
            return 0x2640;
        case 0xA1: // ¡
        case 0xAA: // ª
        case 0xBA: // º
        case 0xBF: // ¿
            return character;
    }
    if ((character >= 0x20 && character < 0x7F) || character >= 0xC0) {
        return character; // ASCII and the Latin-1 letters
    }
    return 0;
}

// PORT: Font_DrawGlyph for code point `cp` in the Unicode glyphs, as tall as the current font's cells; the pen moves by
// the glyph's own width (and the gap Font_DrawString takes off after every character is given back). A code point
// neither font has: the game font's own glyph for `character` (a byte of Latin-1), else '?'.
static s32 Port_TextDrawGlyph(u8 *state, s32 x, s32 y, u32 cp, s32 character, s32 draw) {
    s32 index = Font_IdToSlot(((struct FontHeightState *)state)->fontStack[state[0x7B]]);
    struct FontHeightRecord *record = &sFontRecords[index];
    s32 height = record->height;
    int texWidth, drawWidth, advance;
    const unsigned char *tex = Port_Font_Glyph(cp, height, &texWidth, &drawWidth, &advance);

    if (tex == NULL) {
        if (character >= 0 && character < 0x100) {
            return Font_DrawGlyph(state, x, y, character, draw);
        }
        tex = Port_Font_Glyph('?', height, &texWidth, &drawWidth, &advance);
        if (tex == NULL) {
            return Font_DrawGlyph(state, x, y, '?', draw);
        }
    }
    if (x < -0x27F || x >= 0x281 || y < -0x1DF || y >= 0x1E1) {
        draw = 0;
    }
    if (draw != 0 && cp != ' ') {
        if ((state[0x7A] & 1) && !(state[0x7A] & 2)) {
            // the two-cycle shading texture (glyph FONT_BITMAP_OFFSET of the font) at tile 1, as Font_DrawGlyph
            state[0x7A] |= 2;
            gDPLoadMultiBlock(D_800D0510++, record->unk08 + FONT_BITMAP_OFFSET * record->unk00 * record->height,
                              0x100, 1, G_IM_FMT_I, G_IM_SIZ_8b, record->unk00, record->height, 0,
                              G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                              G_TX_NOLOD, G_TX_NOLOD);
        }
        if (*(u32 *)(state + 0x4C) != (u32)(uintptr_t)tex) {
            *(u32 *)(state + 0x4C) = (u32)(uintptr_t)tex;
            gDPLoadTextureBlock(D_800D0510++, tex, G_IM_FMT_IA, G_IM_SIZ_8b, texWidth, height, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
        }
        if (state[0x7A] & 4) {
            GfxRect_DrawTextured(x, y, drawWidth, height, 0, 0, 0x400, 0x400, 0);
        } else {
            // PORT: wide while gPortWide2DMargin is set (7A50.h)
            gSPPortTextureRectangle(D_800D0510++, x << 2, y << 2, (x + drawWidth) << 2, (y + height) << 2,
                                G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
        }
    }
    if (D_80126F58[0] == 0) {
        // the Japanese ROM's text with kanji: a full-width character keeps the pen step of the game's own kana, so
        // that the text fits where the kana did; Font_DrawString then takes its mode's gap off
        return x + ((character > 0xFF) ? height : advance + ((index >= 2) ? 2 : 1)) + (s8)state[0x78];
    }
    return x + advance + (s8)state[0x78] + ((index > 0) ? 2 : 1);
}

s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw) {
    s32 maximum;
    s32 character;
    struct {
        s32 start;
        s32 baseline;
    } metrics;
    const u8 *cursor;

    maximum = 0;
    metrics.baseline = Font_GetHeight(((struct FontHeightState *)state)->fontStack[state[0x7B]]);
    metrics.baseline = y + metrics.baseline;
    x--;
    metrics.start = x;
    cursor = (const u8 *)text;
    while ((character = *cursor++) != 0) {
        switch (character) {
        case 10:
            x = metrics.start;
            y += (s8)state[0x79];
            metrics.baseline = Font_GetHeight(((struct FontHeightState *)state)->fontStack[state[0x7B]]);
            metrics.baseline = y + metrics.baseline;
            break;
        case 60:
            cursor = Text_ProcessMarkupTag(state, (u8 *)cursor, &x, metrics.baseline - Font_GetHeight(((struct FontHeightState *)state)->fontStack[state[0x7B]]) / 2, draw);
            break;
        default:
            if (D_80126F58[0] == 0 && character >= 0x80 && *cursor != 0) {
                character = (character << 8) | *cursor++;
            }
            {
                // PORT: translated text in the Unicode glyphs (Port_TextCodepoint)
                const s32 top = metrics.baseline - Font_GetHeight(((struct FontHeightState *)state)->fontStack[state[0x7B]]);
                const u8 *first = cursor;
                const u32 cp = (D_80126F58[0] != 0) ? Port_TextCodepoint(character, &cursor)
                                                    : Port_JapaneseTextCodepoint(character);
                if (cp != 0) {
                    x = Port_TextDrawGlyph(state, x, top, cp, (cursor == first) ? character : -1, draw);
                } else {
                    x = Font_DrawGlyph(state, x, top, character, draw);
                }
            }
            if (draw == 0 && *cursor == 0) {
                x -= (s8)state[0x78];
            }
            if (D_80126F58[0] == 0) {
                if (Font_IdToSlot(((struct FontHeightState *)state)->fontStack[state[0x7B]]) >= 2) {
                    x -= 2;
                } else {
                    x--;
                }
            } else {
                if (Font_IdToSlot(((struct FontHeightState *)state)->fontStack[state[0x7B]]) > 0) {
                    x -= 2;
                } else {
                    x--;
                }
            }
            break;
        }
        if (maximum < x - metrics.start) {
            maximum = x - metrics.start;
        }
    }
    return maximum;
}

extern s32 Font_MeasureString(s32, s32, const char *);
extern s32 Font_DrawString(u8 *, s32, s32, const char *, s32);
void Font_DrawAlignedText(s32 x, s32 y, s32 mode, const char *text) {
    u8 *state;
    text = Port_DebugTextTranslate(text); // PORT: the debug tools' Japanese strings, translated (language_rom.h)
    state = D_80126F50;
    Font_GetHeight(((struct FontHeightState *)state)->fontStack[state[0x7B]]);
    switch (mode) {
    case 1:
    case 3:
        x -= Font_MeasureString(((struct FontHeightState *)state)->fontStack[state[0x7B]], (s8)state[0x78], text) / 2;
        break;
    case 2:
    case 4:
        x -= Font_MeasureString(((struct FontHeightState *)state)->fontStack[state[0x7B]], (s8)state[0x78], text);
        break;
    }
    Font_DrawString(state, x, y, text, 1);
}

// PORT: Util_Malloc is declared in port_types.h
// PORT: Util_Free is declared in port_types.h
extern s32 Font_DrawString(u8 *, s32, s32, const char *, s32);
s32 Font_MeasureTextExtent(s32 font, s32 flags, const char *format, ...) {
    const s32 renderFlag = 0;
    struct {
        char text[513];
        s32 width;
    } work;
    u8 *state;
    s32 length;
    s32 index;
    struct FontHeightRecord *record;
    char *text;
    va_list args;

    work.width = 0;
    if (D_80126F58[0] != 0) {
        flags = 0;
    }
    state = Util_Malloc(0x80);
    if (state == NULL) {
        return 0;
    }
    *(struct FontHeightState *)state = *(struct FontHeightState *)D_80126F50;
    if (font == 0) {
        font = ((struct FontHeightState *)state)->fontStack[state[0x7B]];
    } else {
        Font_StackSetFont(state, 0, font);
    }
    state[0x78] = flags;
    index = Font_IdToSlot(font);
    record = &sFontRecords[index];
    if (record->data != NULL) {
        text = work.text;
        va_start(args, format);
        length = _Printf(func_800471B4, text, format, args);
        va_end(args);
        if (length > 0) {
            text[length] = 0;
            work.width = Font_DrawString(state, 0, 0, text, renderFlag);
        }
    }
    Util_Free(state);
    return work.width;
}

// PORT: Util_Malloc is declared in port_types.h
// PORT: Util_Free is declared in port_types.h
extern s32 Font_DrawString(u8 *, s32, s32, const char *, s32);
s32 Font_MeasureString(s32 font, s32 flags, const char *text) {
    u8 *state;
    s32 result;

    result = 0;
    if (D_80126F58[0] != 0) {
        flags = 0;
    }
    state = Util_Malloc(0x80);
    if (state == 0) {
        return 0;
    }
    *(struct FontHeightState *)state = *(struct FontHeightState *)D_80126F50;
    if (font == 0) {
        font = ((struct FontHeightState *)state)->fontStack[state[0x7B]];
    } else {
        Font_StackSetFont(state, 0, (s32)font);
    }
    state[0x78] = (u8)flags;
    if (sFontRecords[Font_IdToSlot((s32)font)].data != NULL) { // PORT
        result = Font_DrawString(state, 0, 0, text, 0);
    }
    Util_Free(state);
    return result;
}

// PORT: the width text[start..end) draws at in the current font and letter spacing
static s32 Port_TextSpanWidth(char *text, s32 start, s32 end) {
    const char saved = text[end];
    s32 width;

    text[end] = 0;
    width = Font_MeasureString(0, (s8)((struct FontHeightState *)D_80126F50)->attributes[0], text + start);
    text[end] = saved;
    return width;
}

// PORT: whether a line may end at the space text[index]: not before the punctuation French sets off with a space
static s32 Port_TextCanBreakAt(const char *text, s32 index) {
    switch (text[index + 1]) {
    case 0:
    case ' ':
    case 10:
    case '!':
    case '?':
    case ':':
    case ';':
        return 0;
    }
    return index > 0 && text[index - 1] != '>'; // nor right after a tag, which draws nothing
}

// PORT: the game has no line wrapping, and translated text can be wider than its box. Returns text itself when every
// line fits limit, else a copy in buffer whose too-wide lines are broken at spaces (what is left of a line runs on
// into the next one). Text that cannot be made to fit within maxLines lines is returned as it is.
const char *Port_TextWrap(const char *text, char *buffer, s32 capacity, s32 limit, s32 maxLines) {
    const s32 length = strlen(text);
    s32 start;
    s32 end;
    s32 index;
    s32 best;
    s32 inTag;
    s32 lines;
    // measuring a line runs its tags, which leave their values here
    const s32 saved0 = D_80094FA0;
    const s32 saved4 = D_80094FA4;
    const s32 saved8 = D_80094FA8;
    const s32 savedC = D_80094FAC;
    const s32 saved10 = D_80094FB0;

    if (length >= capacity) {
        return text;
    }
    _bcopy(text, buffer, length + 1);
    if (Port_TextSpanWidth(buffer, 0, length) > limit) {
        lines = 1;
        for (start = 0; start < length; start = end + 1, lines++) {
            if (lines > maxLines) {
                buffer = NULL;
                break;
            }
            for (end = start; end < length && buffer[end] != 10; end++) {
            }
            if (Port_TextSpanWidth(buffer, start, end) <= limit) {
                continue;
            }
            best = -1;
            inTag = 0;
            for (index = start; index < end; index++) {
                if (buffer[index] == '<') {
                    inTag = 1;
                } else if (buffer[index] == '>') {
                    inTag = 0;
                } else if (buffer[index] == ' ' && !inTag && Port_TextCanBreakAt(buffer, index)) {
                    if (Port_TextSpanWidth(buffer, start, index) > limit) {
                        break;
                    }
                    best = index;
                }
            }
            if (best < 0) {
                buffer = NULL;
                break;
            }
            if (end < length && buffer[end - 1] != '-') { // a word split over two lines stays split
                buffer[end] = ' ';
            }
            buffer[best] = 10;
            end = best;
        }
        if (buffer != NULL) {
            text = buffer;
        }
    }
    D_80094FA0 = saved0;
    D_80094FA4 = saved4;
    D_80094FA8 = saved8;
    D_80094FAC = savedC;
    D_80094FB0 = saved10;
    return text;
}

void Font_DrawFormattedV(s32 x, s32 y, s32 mode, const char *format, va_list args) {
    s8 formatted[512];
    char line[512];
    s32 length;
    const s32 renderFlag = 1;
    s32 offset;
    s32 output;
    s32 finished;
    s32 font;
    s32 width;
    s32 drawX;
    s32 drawY;
    struct FontHeightState *state;

    offset = 0;
    drawX = x;
    drawY = y;
    length = _Printf(func_800471B4, formatted, format, args);
    if (length > 0) {
        formatted[length] = 0;
        do {
            output = 0;
            if (mode == 3 || mode == 4) {
                while (1) {
                    finished = 0;
                    switch ((s8)formatted[offset]) {
                    case 0:
                    case 10:
                        finished = 1;
                        line[output] = 0;
                        output++;
                        offset++;
                        break;
                    default:
                        line[output] = (s8)formatted[offset];
                        output++;
                        offset++;
                        break;
                    }
                    state = (struct FontHeightState *)D_80126F50;
                    if (finished) {
                        break;
                    }
                }
            } else {
                _bcopy(formatted, line, length + 1);
                state = (struct FontHeightState *)D_80126F50;
            }
            switch (mode) {
            case 1:
            case 3:
                font = state->fontStack[state->attributes[3]];
                width = Font_MeasureTextExtent(font, (s8)state->attributes[0], line);
                drawX = x - width / 2;
                break;
            case 2:
            case 4:
                font = state->fontStack[state->attributes[3]];
                width = Font_MeasureTextExtent(font, (s8)state->attributes[0], line);
                drawX = x - width;
                break;
            }
            state = (struct FontHeightState *)D_80126F50;
            Font_DrawString((u8 *)state, drawX, drawY, line, renderFlag);
            drawY += (s8)D_80126F50[0x79];
        } while ((mode == 3 || mode == 4) && offset < length);
    }
}

void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...) {
    va_list args; // PORT: va_start (the decomp took the address after arg2, the N64 stack layout)
    if (arg2 != 0) {
        arg2 = Port_DebugTextTranslate(arg2); // PORT: the debug tools' Japanese strings, translated (language_rom.h)
        va_start(args, arg2);
        Font_DrawFormattedV(arg0, arg1, 0, arg2, args);
        va_end(args);
    }
}

void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...) {
    va_list args;
    if (format != 0) {
        const char *text = Port_DebugTextTranslate(format); // PORT: the debug tools' Japanese strings (language_rom.h)
        va_start(args, format);
        Font_DrawFormattedV(x, y, mode, text, args);
        va_end(args);
    }
}


void Font_DrawChar(s32 arg0, s32 arg1, s32 arg2) {
    Font_DrawGlyph(D_80126F50, arg0, arg1, arg2, 1);
}

s32 Font_SetLetterSpacing(s32 value) { s32 result=0; if (D_80126F50 != NULL) result=Font_StateSetLetterSpacing(D_80126F50,value); return result; }

extern s32 Font_SetLetterSpacing(s32);
void Font_SetActive(s32 a0, s32 a1) { Font_SelectFont(0, a0); Font_SetLetterSpacing(a1); }


void Font_SelectFont(s32 arg0, s32 arg1) {
    Font_SelectLoadedFont(D_80126F50, arg0, arg1);
}

extern u8 *D_80126F50; void func_80049708(void) { Font_StackPopFont(D_80126F50); }

extern void Font_SetEnvColorMode(s32,s32,s32,s32,s32); void Font_SetEnvColor(s32 a0,s32 a1,s32 a2,s32 a3){Font_SetEnvColorMode(0,a0,a1,a2,a3);}

void Font_SetEnvColorMode(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    Font_StateSetEnvColor(D_80126F50, arg0, arg1, arg2, arg3, arg4);
}

extern u8 *D_80126F50; void func_800497C0(void) { Font_PopEnvColor(D_80126F50); }

extern void Font_SetPrimColorMode(s32, s32, s32, s32, s32);
void Font_SetPrimColor(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    Font_SetPrimColorMode(0, arg0, arg1, arg2, arg3);
}

void Font_SetPrimColorMode(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    Font_StateSetPrimColor(D_80126F50, arg0, arg1, arg2, arg3, arg4);
}

extern u8 *D_80126F50; void func_80049878(void) { Font_PopPrimColor(D_80126F50); }

void Font_SetLineHeight(s32 arg0) {
    Font_StateSetLineHeight(D_80126F50, arg0);
}

void Font_ResetDrawState(void) {
    s32 color;
    s32 i;
    s32 offset;
    u8 flags;

    flags = D_80126F50[0x7A];
    D_80126F50[0x7A] = 0;
    if (flags & 4) {
        Font_EnableGlyphClipping();
    }
    D_80126F50[0x79] = 0x28;
    *(s32 *)(D_80126F50 + 0x4C) = 0;
    D_80126F50[0x7B] = 0;
    Font_StackSetFont(D_80126F50, 0, D_80126F50[0x7E]);
    D_80126F50[0x7C] = 0;
    color = -1;
    Font_StackSetEnvColor(D_80126F50, 0, (u8 *)&color);
    D_80126F50[0x7D] = 0;
    color = -1;
    Font_StackSetPrimColor(D_80126F50, 0, (u8 *)&color);
    if (sFontItemGroups != NULL) { // PORT: typed groups (were 0x10-byte records at 0x50 of the state)
        for (i = 0; i < D_80126F50[0x7F]; i++) {
            sFontItemGroups[i].head = NULL;
        }
    }
    gSPDisplayList(D_800D0510++, D_80094FB8);
}

// PORT: Util_Free is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
extern Gfx * D_800D0510;
extern u8 * D_80126F50;
void Font_EndDraw(void) { // PORT: typed groups and queued items (were N64 offsets)
    s32 i;
    struct FontItemGroup *group;
    struct FontQueuedItem **link;
    struct FontQueuedItem *node;

    if (sFontItemGroups != NULL) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        for (i = 0; i < D_80126F50[0x7F]; i++) {
            group = &sFontItemGroups[i];
            link = &group->head;
            while (*link != NULL) {
                node = *link;
                if (node->flags & 1) {
                    if (group->unk_08 != NULL) {
                        group->unk_08(group, node);
                    }
                    if (node->flags & 2) {
                        Texture_Draw(node->x, node->y, group->asset, 0, 0);
                    }
                }
                link = &(*link)->next;
                Util_Free(node);
            }
        }
    }
    gSPDisplayList(D_800D0510++, D_80095000);
}

extern u8 *D_80126F50; extern u8 D_80095018[];
void Font_EnableTwoCycleTexturing(void) {
    D_80126F50[0x7A] |= 1;
    D_80126F50[0x7A] &= 0xFFFD;
    gSPDisplayList(D_800D0510++, D_80095018);
}

extern u8 D_80095040[]; void Font_DisableTwoCycleTexturing(void) { D_80126F50[0x7A] &= 0xFFFC; gSPDisplayList(D_800D0510++, D_80095040); }

void Font_ResetPrimColorStack(void) {
    s32 color;

    D_80126F50[0x7D] = 0;
    color = -1;
    Font_StackSetPrimColor(D_80126F50, 0, (u8 *)&color);
    gSPDisplayList(D_800D0510++, D_80095068);
}

void Font_EndTexturedTextRendering(void) { gSPDisplayList(D_800D0510++, D_80095098); /* PORT: was a hand-built G_DL storing a (u32) host pointer */ }

void Text_GetFaceTagArgs(s32 *first, s32 *second, u8 *text) {
    u8 *cursor;
    s32 character;

    if (first != NULL) {
        *first = 0;
    }
    if (second != NULL) {
        *second = 0;
    }
    character = *text;
    cursor = text + 1;
    if (character != 0) {
        do {
            switch (character) {
            case '<':
                cursor = Text_ProcessMarkupTag(NULL, cursor, NULL, 0, 0);
                if (first != NULL && D_80094FA0 != -1) {
                    *first = D_80094FA0;
                    D_80094FA0 = -1;
                }
                if (second != NULL && D_80094FA4 != -1) {
                    *second = D_80094FA4;
                    D_80094FA4 = -1;
                }
                break;
            default:
                if (D_80126F58[0] == 0 && character >= 0x80 && *cursor != 0) {
                    cursor += 1;
                }
                break;
            }
        } while ((character = *cursor++) != 0);
    }
}

void Text_GetBattleTriggerTagArgs(u8 *first, u8 *second, u8 *third, u8 *text) {
    u8 *cursor;
    s32 character;

    *first = 0;
    *second = 0;
    *third = 0;
    D_80094FA8 = 0;
    D_80094FAC = 0;
    D_80094FB0 = 0;
    character = *text;
    cursor = text + 1;
    if (character != 0) {
        do {
            switch (character) {
            case '<':
                cursor = Text_ProcessMarkupTag(NULL, cursor, NULL, 0, 0);
                *first = D_80094FA8;
                *second = D_80094FAC;
                *third = D_80094FB0;
                break;
            default:
                if (D_80126F58[0] == 0 && character >= 0x80 && *cursor != 0) {
                    cursor++;
                }
                break;
            }
        } while ((character = *cursor++) != 0);
    }
}
