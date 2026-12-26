#include "global.h"
#include "fragment79.h"
#include "enhancements/order_queue.h" // PORT: order queueing hooks
#include "fairy_type.h" // PORT: the Fairy type of some battle rules
#include "DiaulosPort.h"
#include "47580.h"
#include "4CC20.h"
#include "641E0.h"
#include "44E70.h"
#include "615D0.h"
#include "C180.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 func_800061EC(void);
u8* Font_Init(s32, s32);



// PORT: Text_GetString is declared in port_types.h

// The 48 name slots at sMoveDescriptionCache (the table ends at sDemoMarqueeWrapWidth); BattleUi_GetCachedMoveDescription searches them by tag.

// Returns if a slot already has tag arg0; otherwise claims the first empty slot (tag 0) and copies
// the string Text_GetString(7, arg0 - 1) into its name.
void BattleUi_CacheMoveDescription(u8 arg0) {
    s32 i;

    for (i = 0; i < 48; i++) {
        if (arg0 == sMoveDescriptionCache[i].tag) {
            return;
        }
        if (sMoveDescriptionCache[i].tag == 0) {
            sMoveDescriptionCache[i].tag = arg0;
            sprintf(sMoveDescriptionCache[i].name, (char *)Text_GetString(7, arg0 - 1));
            return;
        }
    }
}


u8 *BattleUi_GetCachedMoveDescription(u8 arg0) // PORT: returns the name pointer (was s32)
{
  u8 *new_var2;
  u8 *end;
  s32 key;
  u8 *cursor;
  u32 new_var;
  // FAKE: the unused `end`, the empty statement, new_var standing in for the
  // constant offset 0x7A, and the one-line loop head are permuter output.
  ;
 key = arg0; new_var = 0x7A; cursor = (u8 *)sMoveDescriptionCache; loop_1: if (key == cursor[0]) { new_var2 = cursor + 1; return new_var2; }
  if (key == cursor[new_var])
  {
    return cursor + 0x7B;
  }
  if (key == cursor[0xF4])
  {
    return cursor + 0xF5;
  }
  if (key == cursor[0x16E])
  {
    // FAKE: arithmetic nop on key.
    key--;
    key++;
    return cursor + 0x16F;
  }
  cursor += 0x1E8;
  if (((u8 *) (&sDemoMarqueeWrapWidth)) != cursor)
  {
    goto loop_1;
  }
  return (u8 *)&D_8418B1C0;
}

extern void BattleUi_CacheMoveDescription(u8);
void BattleUi_PreloadTeamMoveDescriptions(void)
{
  typedef struct
  {
    u8 prefix[0x1A];
    u8 values[4];
    u8 suffix[0x3A];
  } Record;
  s32 j;
  s32 i;
  do { u8 **p; u8 value; p = sBattleTeams; do { for (i = 0; i < (*p)[8]; i++) { for (j = 0; j < 4; j++) { value = ((Record *) (*p))[i].values[j]; if (value == 0) { break; } BattleUi_CacheMoveDescription(value); } } p++; } while (p != sBattleTeams + 2); } while (0); // PORT: the two side pointers (was until the address sBattleActivePartyMons)
}

// PORT: the opacity the HUD's icons and digits are drawn at while an order queueing window fades (BattleHud_DrawOrderQueue)
static u8 sPortHudContentOpacity = 255;

void BattleUi_SetPrimColor(u8 r, u8 g, u8 b, u8 a) {
    if (sPortHudContentOpacity != 255) {
        a = (u8)((a * sPortHudContentOpacity) / 255); // PORT
    }
    gDPSetPrimColor(D_800D0510++, 0, 0, r, g, b, a);
}

void BattleUi_SetFillColor(u16 arg0, u16 arg1, u16 arg2, u16 arg3) {
    gDPPipeSync(D_800D0510++);
    gDPSetFillColor(D_800D0510++, (((((arg0 << 8) & 0xF800) | ((arg1 << 3) & 0x7C0) | ((arg2 >> 2) & 0x3E) | (arg3 & 1)) << 16) |
        (((arg0 << 8) & 0xF800) | ((arg1 << 3) & 0x7C0) | ((arg2 >> 2) & 0x3E) | (arg3 & 1))));
}

void BattleUi_SetEnvColor(u8 arg0, u8 arg1, u8 arg2, u8 arg3) {
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, arg0, arg1, arg2, arg3);
}

void BattleUi_LoadHudTextures(u8 arg0) {
    ResourceManager_LoadTextureFile(0x157);
    if (arg0 != 0) {
        ResourceManager_LoadTextureFile(0x139);
    } else {
        ResourceManager_LoadTextureFile(0x24);
        ResourceManager_LoadTextureFile(0x1E);
        ResourceManager_LoadTextureFile(0x23);
        ResourceManager_LoadTextureFile(0x20);
        ResourceManager_LoadTextureFile(0x21);
        ResourceManager_LoadTextureFile(0x1F);
        ResourceManager_LoadTextureFile(0x22);
        ResourceManager_LoadTextureFile(0x7A);
    }
}

extern s32 func_8004C4B0(s32);
extern s32 func_8004C504(s32);
extern void BattleUi_PreloadTeamMoveDescriptions(void);
void BattleUi_LoadHudTextBanks(u8 arg0) {
    func_8004C4B0(7);
    BattleUi_PreloadTeamMoveDescriptions();
    func_8004C504(7);
    func_8004C4B0(0xE);
    func_8004C4B0(0x10);
    func_8004C4B0(6);
    func_8004C4B0(8);
    func_8004C4B0(0xC);
    func_8004C4B0(sBattleTeams[0][0x49B] + 0x4C); // PORT: side 0's team byte (was sBattleTeams[0x49B], the N64 pointer variable indexed as bytes)
    func_8004C4B0(D_841951FC[0x49B] + 0x4C);
    if (arg0 != 0) {
        func_8004C4B0(0x16);
    }
}

s32 BattleUi_RoundFloatToInt(f32 arg0) {
    s32 temp_v0;
    s32 temp_v1;
    temp_v0 = (s32)arg0;
    if ((f64)(arg0 - (f32)temp_v0) >= 0.5) {
        temp_v1 = temp_v0 + 1;
    } else {
        temp_v1 = temp_v0;
    }
    return temp_v1;
}

s32 BattleUi_FloatToTexStep(f32 arg0) { s32 low = ((s32)arg0) & 0x1F; return ((low << 10) + (s32)((arg0 - (f32)low + D_8418B1CC) * 1024.0f)) & 0xFFFF; }

void func_8413E8DC(void) {
}

extern s32 BattleUi_FloatToTexStep(f32);
// FAKE: the 4th parameter is u16 in retail. Declaring it here as unsigned int keeps this
// function's call site byte-identical (the u16 argument zero-extends into the register the
// same way) without introducing a u16 prototype, which would change the later
// Gfx_LoadTextureBlock callers in this TU from lw to lhu.
extern s32 Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32); // PORT: the image is a pointer (was s32)


void BattleUi_DrawScaledTextureStrips(s32 arg0, s16 arg1, u16 arg2, u16 arg3, u16 arg4, u16 arg5, u8 *arg6, s32 arg7,
                   s32 arg8, s32 arg9) {
    s32 y;
    s32 tmem_size;
    s32 height;
    s32 texture_step;
    s32 remaining;
    s32 count;
    s32 i;
    s32 step_rows;
    s32 step;
    s32 w;
    u8 *start;
    s32 h;
    s32 width;
    f32 ratio;
    f32 row_ratio;
    s32 d0;

    // Bytes of texture memory per load; 4-bit textures (step 0) fit twice the texels.
    tmem_size = 0x1000;
    if (arg6 != NULL && arg2 != 0 && arg3 != 0) {
        width = arg2;
        w = BattleUi_FloatToTexStep((f32)arg4 / arg2);
        h = BattleUi_FloatToTexStep((f32)arg5 / arg3);
        y = arg1;
        //!bug: no default case; texture_step is left uninitialized when arg8 > 3.
        ratio = (f32)arg3 / arg5;
        switch (arg8) {
        case 0:
            texture_step = 0;
            break;
        case 1:
            texture_step = 1;
            break;
        case 2:
            texture_step = 2;
            break;
        case 3:
            texture_step = 4;
            break;
        }
        i = 0;
        if (texture_step != 0) {
            step = tmem_size / texture_step;
        } else {
            step = tmem_size * 2;
        }
        row_ratio = 0.0f;
        step_rows = (step / arg4) & ~1;
        for (; i < arg5; i += step_rows) {
            remaining = arg5 - i;
            count = remaining < step_rows ? remaining : step_rows;
            if (texture_step != 0) {
                start = &arg6[arg4 * i * texture_step];
            } else {
                start = &arg6[arg4 * i / 2];
            }
            height = count * ratio;
            row_ratio += count * ratio - height;
            if (row_ratio >= 1.0) {
                height++;
                row_ratio -= 1.0;
            }
            d0 = arg0;
            if (y + height > 0 && y < 0x140) {
                Gfx_LoadTextureBlock(start, arg7, arg8, arg4, count, arg9, 0, 2, 2, 0, 0, 0, 0);
                GfxRect_DrawTextured(d0, y, width, height, -16, -16, w, h, 0);
            }
            y = y + height;
        }
    }
}

extern s32 Texture_GetWidth(u16 *);
extern s32 Texture_GetHeight(u16 *);
void BattleUi_DrawScaledTextureStrips(s32 arg0, s16 arg1, u16 arg2, u16 arg3, u16 arg4, u16 arg5, u8 *arg6, s32 arg7, s32 arg8, s32 arg9);
void BattleUi_DrawScaledTexture(s16 arg0, s16 arg1, u16 arg2, u16 arg3, void *arg4) {
    s32 sp44;
    s32 sp40;
    s32 sp3C;
    s32 sp24 = 1;
    u8 *sp34;

    sp44 = Texture_GetWidth((u16 *)arg4);
    sp40 = Texture_GetHeight((u16 *)arg4);
    sp34 = Texture_GetData((u8 *)arg4);
    sp3C = Texture_GetFormat((u8 *)arg4);
    BattleUi_DrawScaledTextureStrips(arg0, arg1, arg2, arg3, sp44, sp40, sp34, sp3C, Texture_GetSize((u8 *)arg4), sp24);
}

/* mkdraft:BattleUi_DrawTrainerPortrait begin */
extern u8 *ResourceManager_LoadTrainerImage(u8 *, s32, s32);

void BattleUi_DrawTrainerPortrait(s16 arg0, s16 arg1, u16 arg2, u16 arg3) {
    u8 *res;
    u8 unk82;
    u8 unk83;

    res = BattleSnapshot_GetActiveDialogue();
    unk82 = res[0x82];
    unk83 = res[0x83];
    if (unk82 != D_84186180 || unk83 != D_84186184) {
        if (ResourceManager_LoadTrainerImage(sTrainerPortraitTexBuf, unk82, unk83) == 0) {
            return;
        }
        D_84186180 = unk82;
        D_84186184 = unk83;
    }
    BattleUi_DrawScaledTexture(arg0, arg1, arg2, arg3, sTrainerPortraitTexBuf);
}
/* mkdraft:BattleUi_DrawTrainerPortrait end */

// PORT: ResourceManager_GetTexture is declared in port_types.h
void BattleUi_LoadBorderTexture(void) {
    void *value = ResourceManager_GetTexture(0x21, 3);
    Texture_LoadBlock(value);
}

void BattleUi_DrawTexturedBorder(s16 x, s16 y, u16 width, u16 height) {
    s16 left_height;
    s16 right_edge;
    s32 right;
    left_height = height - 2;
    GfxRect_DrawTextured((s16)(x - 2), (s16)(y - 2), 4, left_height, 0, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured((s16)(x - 1), (s16)(y + height - 4), 4, 4, 0x100, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured((s16)(x + 3), (s16)(y + height - 4), (s16)(width - 7), 4, 0x160, 0, 0, 0x400, 0);
    right = x + width;
    right_edge = right - 4;
    GfxRect_DrawTextured(right_edge, (s16)(y + height - 4), 4, 4, 0x180, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured(right_edge, (s16)(y + 2), 4, (s16)(height - 6), 0x180, 0, 0x400, 0, 0);
    GfxRect_DrawTextured((s16)(right - 5), (s16)(y - 2), 4, 4, 0x80, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured((s16)(x + 2), (s16)(y - 2), (s16)(width - 7), 4, 0x80, 0, 0, 0x400, 0);
}

void BattleUi_LoadPanelBgTexture(void) {
    void *value = ResourceManager_GetTexture(0x1F, 0);
    Texture_LoadBlock(value);
}

extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
void BattleUi_DrawPanelBackground(s16 arg0, s16 arg1, u16 arg2, u16 arg3) {
    s32 temp_v0;
    s32 temp_a2;
    s32 temp_a3;
    temp_a2 = arg2;
    temp_a3 = arg3;
    if ((temp_a2 >= 7) && (temp_a3 >= 7)) {
        temp_v0 = temp_a2 - 6;
        GfxRect_DrawTextured((s16)(arg0 + 2), (s16)(arg1 + 2), (s16)temp_v0, (s16)(temp_a3 - 6), 0, 0, (0x10000 / temp_v0) & 0xFFFF, 0, 0);
    }
}

extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
void BattleUi_DrawStaticNoiseFill(s16 arg0, s16 arg1, u16 arg2, u16 arg3) {
    s32 temp_v0;
    s32 temp_a2;
    s32 temp_a3;
    temp_a2 = arg2;
    temp_a3 = arg3;
    if ((temp_a2 >= 7) && (temp_a3 >= 7)) {
        temp_v0 = temp_a2 - 6;
        GfxRect_DrawTextured((s16)(arg0 + 2), (s16)(arg1 + 2), (s16)temp_v0, (s16)(temp_a3 - 6), 0, 0, (0x10000 / temp_v0) & 0xFFFF, 0, 0);
    }
}

void BattleUi_LoadCommandButtonTexture(void) {
    void *value = ResourceManager_GetTexture(0x21, 0);
    Texture_LoadBlock(value);
}

extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);
void BattleUi_DrawCommandButton(s16 arg0, s16 arg1) {
    GfxRect_DrawTextured(arg0, arg1, 0x40, 0xE, 0, 0, 0x400, 0x400, 0);
}

void BattleUi_LoadMoveButtonTexture(void) {
    void *value = ResourceManager_GetTexture(0x21, 1);
    Texture_LoadBlock(value);
}

void BattleUi_DrawMoveButton(s16 arg0, s16 arg1) {
    GfxRect_DrawTextured(arg0, arg1, 0x5E, 0x11, 0, 0, 0x400, 0x400, 0);
}

void BattleUi_LoadDigitSheetTexture(void) {
    void *value = ResourceManager_GetTexture(0x20, 7);
    Texture_LoadBlock(value);
}

void BattleUi_DrawDigitGlyph(s16 arg0, s16 arg1, u8 arg2) {
    s32 temp_t7;
    temp_t7 = (arg2 & 0xFF) << 8;
    GfxRect_DrawTextured((s32)arg0, (s32)arg1, 8, 9, temp_t7, 0, 0x400, 0x400, 0);
}

void BattleUi_DrawNumberLeftAligned(s16 arg0, s16 arg1, s16 arg2, u16 arg3) {
    s32 i;
    u8 buf[10];

    i = 0;
    do {
        buf[i++] = arg3 % 10;
        arg3 /= 10;
        arg2--;
    } while ((arg3 > 0) || (arg2 > 0));
    for (i -= 1; i >= 0; i--, arg0 += 6) {
        BattleUi_DrawDigitGlyph(arg0, arg1, buf[i]);
    }
}

extern void BattleUi_DrawDigitGlyph(s16 arg0, s16 arg1, u8 arg2);
void BattleUi_DrawNumberRightAligned(s16 arg0, s16 arg1, s16 arg2, u16 arg3) {
    do {
        arg0 -= 6;
        BattleUi_DrawDigitGlyph(arg0, arg1, arg3 % 10);
        arg3 /= 10;
        arg2--;
    } while ((arg3 > 0) || (arg2 > 0));
}

/* mkdraft:BattleUi_DrawArchiveTexture begin */
// PORT: Texture_Draw is declared in port_types.h

void BattleUi_DrawArchiveTexture(s16 arg0, s16 arg1, u16 arg2, u16 arg3) {
    void *value = ResourceManager_GetTexture((s32)arg2, (s32)arg3); // PORT: a texture pointer (was s32)
    Texture_Draw((s32)arg0, (s32)arg1, value, 0, 0);
}
/* mkdraft:BattleUi_DrawArchiveTexture end */

extern void BattleUi_DrawArchiveTexture(s16,s16,u16,u16);
void BattleUi_DrawStatusBadge(s16 arg0, s16 arg1, s32 arg2) {
    BattleUi_DrawArchiveTexture(arg0, arg1, 0x23, sStatusBadgeTexIndices[arg2]);
}

extern void BattleUi_DrawArchiveTexture(s16,s16,u16,u16);
extern s32 Type_IdToChartIndex(s32);
void BattleUi_DrawTypeBadge(s16 arg0, s16 arg1, s32 arg2) {
    s32 temp_v0;
    s32 saved_index;
    u8 *temp_v0_2;
    if ((arg2 & 0xFF) == TYPE_FAIRY) { // PORT: only under battle rules that have it (src/port/fairy_type.c)
        Port_Fairy_DrawLabel(arg0, arg1);
        return;
    }
    temp_v0 = Type_IdToChartIndex(arg2 & 0xFF);
    if (temp_v0 != 0x12) {
        saved_index = temp_v0;
        temp_v0_2 = sBattleUiTypeRgbTable + saved_index * 3;
        BattleUi_SetPrimColor(temp_v0_2[0], temp_v0_2[1], temp_v0_2[2], 0xFF);
        BattleUi_DrawArchiveTexture((s32)arg0, (s32)arg1, 0x24, sTypeBadgeTexIndices[saved_index]);
    }
}

extern void BattleUi_DrawArchiveTexture(s16, s16, u16, u16);
void BattleUi_DrawControllerButtonIcon(s16 arg0, s16 arg1, u16 arg3) {
    BattleUi_DrawArchiveTexture(arg0, arg1, 0x1E, (u16)(s32)arg3);
}

void BattleUi_DrawHoldRHintIcon(s16 arg0, s16 arg1) {
    BattleUi_DrawArchiveTexture(arg0, arg1, 0x20, 2);
}

void BattleUi_DrawMoveHintIcon(s16 arg0, s16 arg1) {
    BattleUi_DrawArchiveTexture(arg0, arg1, 0x20, 3);
}

void BattleUi_DrawRosterHintIcon(s16 arg0, s16 arg1) {
    BattleUi_DrawArchiveTexture(arg0, arg1, 0x20, 4);
}

void BattleUi_DrawTimerLabelIcon(s16 arg0, s16 arg1) {
    BattleUi_DrawArchiveTexture(arg0, arg1, 0x20, 9);
}

void BattleUi_DrawTimerColonIcon(s16 arg0, s16 arg1) {
    BattleUi_DrawArchiveTexture(arg0, arg1, 0x20, 1);
}

void BattleUi_LoadHpBarTexture(void) {
    void *value = ResourceManager_GetTexture(0x20, 5);
    Texture_LoadBlock(value);
}

void BattleUi_DrawHpBarMeter(s16 arg0, s16 arg1, u16 arg2, u16 arg3) {
    GfxRect_DrawTextured((s32)arg0, (s32)arg1, (s32)(s16)(arg3 + 1), 6, 0, 0, 0x400, 0x400, 0);
    BattleUi_SetPrimColor(sHpBarEmptyTrackRgb[0], sHpBarEmptyTrackRgb[1], sHpBarEmptyTrackRgb[2], 0xFF);
    if (arg2 != arg3) {
        GfxRect_DrawTextured((s32)(s16)(arg0 + arg3 + 1), (s32)arg1, (s32)(s16)(arg2 - arg3), 6, 0x20, 0, 0, 0x400, 0);
    }
    GfxRect_DrawTextured((s32)(s16)(arg0 + arg2 + 1), (s32)arg1, 1, 6, 0, 0, 0, 0x400, 0);
    BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
}

void BattleUi_SetHpBarPrimColor(u16 arg0, u16 arg1) {
    s32 temp_v0;

    temp_v0 = HpBar_GetColorClass(arg0, arg1);
    switch (temp_v0) {
    case 0:
        BattleUi_SetPrimColor(sHpBarHighRgb[0], sHpBarHighRgb[1], sHpBarHighRgb[2], 0xFF);
        return;
    case 1:
        BattleUi_SetPrimColor(D_84186F80[0], D_84186F80[1], D_84186F80[2], 0xFF);
        return;
    case 2:
        BattleUi_SetPrimColor(D_84186F84[0], D_84186F84[1], D_84186F84[2], 0xFF);
        return;
    }
}

void BattleUi_LoadHpLabelTexture(void) {
    void *value = ResourceManager_GetTexture(0x20, 6);
    Texture_LoadBlock(value);
}

void BattleUi_DrawHpLabel(s16 arg0, s16 arg1) {
    GfxRect_DrawTextured(arg0, arg1, 0x10, 7, 0, 0, 0x400, 0x400, 0);
}

void BattleUi_LoadHandCursorTexture(void) {
    void *value = ResourceManager_GetTexture(0x7A, 0);
    Texture_LoadBlock(value);
}

void BattleUi_DrawHandCursor(s16 arg0, s16 arg1) {
    GfxRect_DrawTextured(arg0, arg1, 0x18, 0xE, 0, 0, 0x400, 0x400, 0);
}

// PORT: Texture_Draw is declared in port_types.h
void BattleUi_DrawHealthyPokeBallIcon(s16 arg0, s16 arg1) {
    void *value = ResourceManager_GetTexture(0x22, 0);
    Texture_Draw(arg0, arg1, value, 0, 0);
}

void BattleUi_DrawFaintedPokeBallIcon(s16 arg0, s16 arg1) {
    void *value = ResourceManager_GetTexture(0x22, 1);
    Texture_Draw(arg0, arg1, value, 0, 0);
}
extern void Gfx_DrawTextureRgba16(s16, s16, s16, s16, u8 *, s16, s32);

void BattleUi_DrawMonPortraitThumb(s16 arg0, s16 arg1, u8 arg2) {
    void *v0;

    v0 = arg2 ? sSide1ThumbnailImage : sSide0ThumbnailImage;
    Gfx_DrawTextureRgba16(arg0, arg1, 0x20, 0x20, *(u8 **)((u8 *)v0 + 8), *(u16 *)((u8 *)v0 + 4), 0);
}

extern s32 Font_MeasureTextExtent(s32 font, s32 flags, const char *format, ...);// PORT: as defined in game/src/47580.c
// PORT: Text_GetString is declared in port_types.h
void BattleUi_ComputeQuitOptionLayout(void)
{
    s32 pad;
    s32 total;
    s32 first;
    s32 second;
    s32 x;

    total = sQuitCursorWidth;
    total += sQuitOptionGapX;
    first = Font_MeasureTextExtent(2, -2, Text_GetString(0x10, 5));
    total += first;
    second = Font_MeasureTextExtent(2, -2, Text_GetString(0x10, 6));
    total += second;
    x = sDialogPanelWidth / 2 - total / 2;
    sQuitOptionOffsetsX[0] = x;
    x = x + first + sQuitOptionGapX;
    x += sQuitCursorWidth;
    sQuitOptionOffsetsX[1] = x;
}

u8 BattleUi_ResolvePartySlotIndex(u8 arg0, u8 arg1, u8 arg2) {
    u8 *entry;
    s32 slot;
    u8 result;

    slot = arg2;
    entry = sBattleTeams[arg0];
    if (slot >= entry[8]) {
        return 0xFF;
    }
    if (entry[2] == 2) {
        if (arg1 == 0) {
            if (slot >= entry[3]) {
                return 0xFF;
            }
            result = arg2;
        } else {
            if (slot >= entry[8] - entry[3]) {
                return 0xFF;
            }
            result = entry[3] + slot;
        }
    } else {
        result = arg2;
    }
    return result;
}

// PORT: the battle's screen wipes (the iris, the side and top/bottom shutters) blacken the screen around a box with
// fill rectangles that end at the N64 screen's edges (0..320). In a widescreen picture they are drawn stretched over
// the whole picture (gDPPortWideRectsBegin): the box's sides are mapped from the 4:3 frame into that stretched space,
// rounded outward onto the box's own black edge, so the black reaches the picture's edges and still meets the wipe's
// soft edge. sRingFullWidth: the box spans the whole width (the top/bottom shutter), so it does in the wider picture too.
static s32 sRingFullWidth = 0;

static s32 BattleWipe_WideX(s32 x, s32 roundUp) {
    const f32 margin = Port_WideMarginN64Exact();
    const f32 wide = (x + margin) * 320.0f / (320.0f + 2.0f * margin);
    s32 result = (s32)wide;
    if (roundUp && (f32)result < wide) {
        result++;
    }
    return result;
}

void BattleUi_DrawWipeMaskBorder(void *arg0) {
    struct { s16 pad[5]; s16 x; s16 y; s16 dx; s16 dy; } *s = arg0;
    s32 left = s->x;
    s32 right = s->x + s->dx;
    const s32 wide = Port_WideMarginN64Exact() > 0.0f;
    gSPDisplayList(D_800D0510++, D_80094DE0);
    BattleUi_SetFillColor(0, 0, 0, 1);
    if (wide) { // PORT: the box in the stretched picture (see sRingFullWidth)
        gDPPortWideRectsBegin(D_800D0510++);
        if (sRingFullWidth && left <= 0 && right >= 0x140) {
            left = 0;
            right = 0x140;
        } else {
            left = BattleWipe_WideX(left, 1);
            right = BattleWipe_WideX(right, 0);
        }
    }
    if (left > 0) {
        if (s->y > 0) gDPScisFillRectangle(D_800D0510++, 0, 0, left, s->y);
        if (s->y + s->dy < 0xF0) gDPScisFillRectangle(D_800D0510++, 0, s->y + s->dy, left, 0xF0);
        gDPScisFillRectangle(D_800D0510++, 0, s->y, left, s->y + s->dy);
    }
    if (right < 0x140) {
        if (s->y > 0) gDPScisFillRectangle(D_800D0510++, right, 0, 0x140, s->y);
        if (s->y + s->dy < 0xF0) gDPScisFillRectangle(D_800D0510++, right, s->y + s->dy, 0x140, 0xF0);
        gDPScisFillRectangle(D_800D0510++, right, s->y, 0x140, s->y + s->dy);
    }
    if (s->y > 0) gDPScisFillRectangle(D_800D0510++, left, 0, right, s->y);
    if (s->y + s->dy < 0xF0) gDPScisFillRectangle(D_800D0510++, left, s->y + s->dy, right, 0xF0);
    if (wide) {
        gDPPortWideRectsEnd(D_800D0510++);
    }
}

extern void BattleUi_DrawScaledTexture(s16, s16, u16, u16, void *);
void BattleUi_DrawIrisWipe(void *arg0) {
    gSPDisplayList(D_800D0510++, sBattleHudXluModulateDL);
    BattleUi_SetPrimColor(
        ((unk_3ADCA0 *)arg0)->unk_22,
        ((unk_3ADCA0 *)arg0)->unk_23,
        ((unk_3ADCA0 *)arg0)->unk_24,
        ((unk_3ADCA0 *)arg0)->unk_25);
    gDPPortNoCut(D_800D0510++); // PORT: the iris runs on past the 4:3 frame's sides (BattleUi_DrawWipeMaskBorder)
    BattleUi_DrawScaledTexture(
        ((unk_3ADCA0 *)arg0)->unk_0A,
        ((unk_3ADCA0 *)arg0)->unk_0C,
        ((unk_3ADCA0 *)arg0)->unk_0E,
        ((unk_3ADCA0 *)arg0)->unk_10,
        ResourceManager_GetTexture(0x157, 0));
    gDPPortAnchorEnd(D_800D0510++);
    BattleUi_DrawWipeMaskBorder(arg0);
}

// Draws texture (0x157, 1) as two 64-pixel-wide rectangles at the left and right
// edges of the box at arg0 + 0xA (x, y, width, height); the right one starts at
// s = 0x800.
void BattleUi_DrawHorizontalCurtainWipe(void *arg0) {
    u8 *asset;
    s32 width;
    s32 height;
    s32 format;
    s32 size;
    u8 *texture;

    asset = ResourceManager_GetTexture(0x157, 1);
    width = Texture_GetWidth((u16 *)asset);
    height = Texture_GetHeight((u16 *)asset);
    texture = Texture_GetData(asset);
    format = Texture_GetFormat(asset);
    size = Texture_GetSize(asset);
    gSPDisplayList(D_800D0510++, sBattleHudXluModulateDL);
    BattleUi_SetPrimColor(((unk_3ADCA0 *)arg0)->unk_22, ((unk_3ADCA0 *)arg0)->unk_23,
                                        ((unk_3ADCA0 *)arg0)->unk_24, ((unk_3ADCA0 *)arg0)->unk_25);
    Gfx_LoadTextureBlock(texture, format, size, width, height, 1, 0, 1, 1, 6, 6, 0, 0);
    gDPPortNoCut(D_800D0510++); // PORT: the shutter's soft edges run on past the 4:3 frame's sides (BattleUi_DrawWipeMaskBorder)
    GfxRect_DrawTextured(((unk_3ADCA0 *)arg0)->unk_0A, ((unk_3ADCA0 *)arg0)->unk_0C, 64,
                         (s16)((unk_3ADCA0 *)arg0)->unk_10, 0, 0, 0x400, 0, 0);
    GfxRect_DrawTextured((s16)(((unk_3ADCA0 *)arg0)->unk_0A + (s16)((unk_3ADCA0 *)arg0)->unk_0E - 64),
                         ((unk_3ADCA0 *)arg0)->unk_0C, 64, (s16)((unk_3ADCA0 *)arg0)->unk_10, 0x800, 0, 0x400, 0, 0);
    gDPPortAnchorEnd(D_800D0510++);
    BattleUi_DrawWipeMaskBorder(arg0);
}

/* mkdraft:BattleUi_DrawVerticalCurtainWipe begin */
// Screen-space box drawn by BattleUi_DrawWipeMaskBorder and its callers: x at 0x0A, y at 0x0C,
// width at 0x0E, height at 0x10.

// Emits two texture rectangles of texture (0x157, 1) for the box at arg0 + 0x0A.
// Both span xl = 0 to xh = width - 1: the first covers rows y to y + 0x3F with
// s = 0, the second rows y + height - 0x40 to y + height with s = 0x800. Box
// coordinates are 10.2 fixed point, hence the << 2 on each one.

void BattleUi_DrawVerticalCurtainWipe(void *arg0) {
    u8 *asset;
    s32 width;
    s32 height;
    s32 format;
    s32 size;
    u8 *texture;

    asset = ResourceManager_GetTexture(0x157, 1);
    width = Texture_GetWidth((u16 *)asset);
    height = Texture_GetHeight((u16 *)asset);
    texture = Texture_GetData(asset);
    format = Texture_GetFormat(asset);
    size = Texture_GetSize(asset);
    gSPDisplayList(D_800D0510++, sBattleHudXluModulateDL);
    BattleUi_SetPrimColor(((unk_3ADCA0 *)arg0)->unk_22, ((unk_3ADCA0 *)arg0)->unk_23,
                                        ((unk_3ADCA0 *)arg0)->unk_24, ((unk_3ADCA0 *)arg0)->unk_25);
    Gfx_LoadTextureBlock(texture, format, size, width, height, 1, 0, 1, 1, 6, 6, 0, 0);
    // PORT: the shutter's soft edges are the same in every column: stretched over a widescreen picture (BattleUi_DrawWipeMaskBorder)
    gDPPortWideRectsBegin(D_800D0510++);
    gSPTextureRectangleFlip(D_800D0510++, 0, ((unk_func_84140474 *)arg0)->y << 2,
                            (((unk_func_84140474 *)arg0)->width - 1) << 2,
                            (((unk_func_84140474 *)arg0)->y + 0x3F) << 2, 0, 0, 0, 0x400, 0);
    gSPTextureRectangleFlip(D_800D0510++, 0,
                            (((unk_func_84140474 *)arg0)->y + ((unk_func_84140474 *)arg0)->height - 0x40) << 2,
                            (((unk_func_84140474 *)arg0)->width - 1) << 2,
                            (((unk_func_84140474 *)arg0)->y + ((unk_func_84140474 *)arg0)->height) << 2, 0, 0x800, 0,
                            0x400, 0);
    gDPPortWideRectsEnd(D_800D0510++);
    sRingFullWidth = 1;
    BattleUi_DrawWipeMaskBorder(arg0);
    sRingFullWidth = 0;
}
/* mkdraft:BattleUi_DrawVerticalCurtainWipe end */

void BattleUi_DrawScreenWipeWidget(void *arg0) {
    s32 temp_v0;

    if (!((*(u8 *)((u8 *)(arg0) + (8))) & 1) && ((*(u8 *)((u8 *)(arg0) + (0))) == 0x17)) {
        temp_v0 = (*(s32 *)((u8 *)(arg0) + (4)));
        switch (temp_v0) {                          /* irregular */
        case 0:
            BattleUi_DrawIrisWipe(arg0);
            return;
        case 1:
            BattleUi_DrawHorizontalCurtainWipe(arg0);
            return;
        case 2:
            BattleUi_DrawVerticalCurtainWipe(arg0);
            break;
        }
    }
}

void BattleUi_DrawEndBannerReveal(void *arg0) {
    extern Gfx sEndBannerSilhouetteDL[];
    s32 stage;
    u8 *asset;
    s32 width;
    s32 height;
    u32 format;
    s32 size;
    u8 *texture;
    asset = ResourceManager_GetTexture(305,0);
    width = Texture_GetWidth((u16 *)asset);
    height = Texture_GetHeight((u16 *)asset);
    texture = Texture_GetData(asset);
    format = Texture_GetFormat(asset);
    size = Texture_GetSize(asset);
    gSPDisplayList(D_800D0510++,sBattleHudXluModulateDL);
    stage = ((unk_3ADCA0 *)arg0)->unk_09;
    if (stage >= 8) {
        u8 step;
        u8 rows;
        step = 20 - ((unk_3ADCA0 *)arg0)->unk_09;
        if (((unk_3ADCA0 *)arg0)->unk_09 < 21) {
            BattleUi_SetPrimColor(255,245,195,255);
            rows = step * 2;
            BattleUi_DrawScaledTextureStrips(((unk_3ADCA0 *)arg0)->unk_0A,((unk_3ADCA0 *)arg0)->unk_0C,width,rows,width,rows,texture,format,size,1);
            texture += width * rows;
            gSPDisplayList(D_800D0510++,sEndBannerSilhouetteDL);
            BattleUi_SetPrimColor(255,0,0,200);
            BattleUi_DrawScaledTextureStrips(((unk_3ADCA0 *)arg0)->unk_0A,(s16)(((unk_3ADCA0 *)arg0)->unk_0C+rows-1),width,1,width,3,texture,format,size,1);
            BattleUi_SetPrimColor(255,128,128,255);
            BattleUi_DrawScaledTextureStrips(((unk_3ADCA0 *)arg0)->unk_0A,(s16)(((unk_3ADCA0 *)arg0)->unk_0C+rows),width,1,width,1,texture,format,size,1);
        }
    } else {
        BattleUi_SetPrimColor(255,235,195,255);
        BattleUi_DrawScaledTexture(((unk_3ADCA0 *)arg0)->unk_0A,((unk_3ADCA0 *)arg0)->unk_0C,width,height,asset);
        if (((unk_3ADCA0 *)arg0)->unk_09 < 8 && ((unk_3ADCA0 *)arg0)->unk_09 >= 3) {
            u8 pulse;
            u8 spread;
            u8 dy;
            pulse = 8 - ((unk_3ADCA0 *)arg0)->unk_09;
            gSPDisplayList(D_800D0510++,sEndBannerSilhouetteDL);
            BattleUi_SetPrimColor(255,255,255,(u8)(((unk_3ADCA0 *)arg0)->unk_09 * 51 - 102));
            spread = (pulse * 2) * pulse;
            dy = pulse * 2;
            BattleUi_DrawScaledTexture((s16)(((unk_3ADCA0 *)arg0)->unk_0A-spread),(s16)(((unk_3ADCA0 *)arg0)->unk_0C+dy),(u16)(width+spread*2),(u16)(height-dy*2),asset);
            gSPDisplayList(D_800D0510++,sBattleHudXluModulateDL);
        }
        if (((unk_3ADCA0 *)arg0)->unk_09 < 6 && ((unk_3ADCA0 *)arg0)->unk_09 > 0) {
            u8 pulse;
            u8 half;
            s16 spread;
            pulse = 6 - ((unk_3ADCA0 *)arg0)->unk_09;
            BattleUi_SetPrimColor(255,235,195,(u8)(((unk_3ADCA0 *)arg0)->unk_09*36));
            spread = (u8)((pulse * 4) * pulse);
            format = spread;
            size = format;
            half = spread / 2;
            BattleUi_DrawScaledTexture((s16)(((unk_3ADCA0 *)arg0)->unk_0A-format),(s16)(((unk_3ADCA0 *)arg0)->unk_0C-half),(u16)(width+size*2),(u16)(height+half*2),asset);
        }
        if (((unk_3ADCA0 *)arg0)->unk_09 == 1) {
            ((unk_3ADCA0 *)arg0)->unk_09 = 61;
            ((unk_3ADCA0 *)arg0)->unk_04 = 2;
        }
    }
}

extern void BattleUi_DrawArchiveTexture(s16,s16,u16,u16);
void BattleUi_DrawEndBannerLoop(void *arg0) {
    u8 sp27;
    s32 temp_v0;

    temp_v0 = ((unk_3ADCA0 *)arg0)->unk_09;
    if (temp_v0 >= 31) {
        sp27 = 0x177 - temp_v0 * 4;
    } else if (temp_v0 >= 16) {
        sp27 = 0xFF;
    } else {
        sp27 = temp_v0 * 4 + 0xC3;
        if (temp_v0 == 1) {
            ((unk_3ADCA0 *)arg0)->unk_09 = 0x2E;
        }
    }
    gSPDisplayList(D_800D0510++, sBattleHudXluModulateDL);
    BattleUi_SetPrimColor(0xFF, 0xEB, 0xC3, 0xFF);
    BattleUi_DrawArchiveTexture(((unk_3ADCA0 *)arg0)->unk_0A, ((unk_3ADCA0 *)arg0)->unk_0C, 0x131, 0);
    gSPDisplayList(D_800D0510++, sEndBannerGlowLerpDL);
    BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, sp27);
    BattleUi_SetEnvColor(0xFF, 0xC8, 0, 0xFF);
    BattleUi_DrawArchiveTexture(((unk_3ADCA0 *)arg0)->unk_0A, ((unk_3ADCA0 *)arg0)->unk_0C, 0x131, 1);
}

extern void BattleUi_DrawEndBannerReveal();
void BattleUi_DrawEndBannerWidget(void *arg0) {
    s32 temp_v0;

    if (!((*(u8 *)((u8 *)(arg0) + (8))) & 1) && ((*(u8 *)((u8 *)(arg0) + (0))) == 0x18)) {
        temp_v0 = (*(s32 *)((u8 *)(arg0) + (4)));
        switch (temp_v0) {                          /* irregular */
        case 1:
            BattleUi_DrawEndBannerReveal(arg0);
            return;
        case 2:
            BattleUi_DrawEndBannerLoop(arg0);
            break;
        }
    }
}

extern void BattleUi_DrawMonPortraitThumb(s16, s16, u8);
void BattleUi_DrawPortraitWidget(void *arg0) {
    u8 temp_v0;
    u8 temp_a2;

    temp_v0 = ((unk_3ADCA0 *)arg0)->unk_08;
    temp_a2 = ((unk_3ADCA0 *)arg0)->unk_01;
    if (!(temp_v0 & 1) && !(temp_v0 & 0x10) && (((unk_3ADCA0 *)arg0)->unk_00 == 2)) {
        BattleUi_DrawMonPortraitThumb(
            (s16)(((unk_3ADCA0 *)arg0)->unk_0A + 2),
            (s16)(((unk_3ADCA0 *)arg0)->unk_0C + 2),
            temp_a2);
    }
}

/* mkdraft:BattleUi_DrawPokeBallRowWidget begin */
void BattleUi_SetPrimColor(u8 r, u8 g, u8 b, u8 a);


void BattleUi_DrawPokeBallRowWidget(u8 *arg0) {
    u8 idx;
    u8 count;
    s32 i;
    s32 offset;
    s16 dx;
    u8 *party;
    u8 **slot;
    u16 x;

    idx = arg0[1];
    if (((arg0[8] & 1) == 0) && (arg0[0] == 3)) {
        if (idx != 0) {
            slot = &sBattleTeams[idx];
            party = *slot;
            count = party[8];
            dx = (6 - count) * sPokeBallIconSpacingX;
        } else {
            slot = &sBattleTeams[idx];
            party = *slot;
            count = party[8];
            dx = 0;
        }
        x = (u16)(*(s16 *)(arg0 + 0xA) + dx);
        i = 0;
        offset = 0;
        if ((count = party[8]) > 0) {
            do {
                /* FAKE: the u32 add keeps the record address a runtime word sum, so the
                 * addu that indexes the record is followed by the target's addiu; typed
                 * pointer arithmetic folds record + 0x18 into the 0x3E HP and 0x24 status
                 * displacements and drops the addiu. Pipeline score 285 (12 rows) without
                 * it. */
                u8 *record = party + offset;
                record = record + 0x18; // PORT: no (u32) pointer cast
                if (*(u16 *)(record + 0x26) == 0) {
                    BattleUi_DrawFaintedPokeBallIcon((s16)x, *(s16 *)(arg0 + 0xC));
                } else if (record[0x24] == 0) {
                    BattleUi_DrawHealthyPokeBallIcon((s16)x, *(s16 *)(arg0 + 0xC));
                } else {
                    BattleUi_SetPrimColor(D_84186F8C[0], D_84186F8C[1], D_84186F8C[2], 0xFF);
                    BattleUi_DrawHealthyPokeBallIcon((s16)x, *(s16 *)(arg0 + 0xC));
                    BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
                }
                party = *slot;
                i++;
                offset += 0x58;
                x = (u16)(x + sPokeBallIconSpacingX) & 0xFFFF;
                /* FAKE: the 16-bit mask leaves the zero-extended party-byte count unchanged.
                 * It is load-bearing for register colors: masked, the late count is its own
                 * web that IDO colors t0 while the preheader count stays in v0, matching the
                 * target; unmasked, both counts color v0. Pipeline score 10 (2 rows)
                 * without it. */
            } while (i < ((count = party[8]) & 0xFFFF));
        }
    }
}
/* mkdraft:BattleUi_DrawPokeBallRowWidget end */

extern void BattleUi_DrawStaticNoiseFill(s16, s16, u16, u16);
void BattleUi_DrawFaintedStaticWidget(void *arg0) {
    u8 temp_v0;
    u8 temp_v0_2;

    temp_v0 = (*(u8 *)((u8 *)(arg0) + (8)));
    if (!(temp_v0 & 1) && (temp_v0 & 0x10) && ((temp_v0_2 = (*(u8 *)((u8 *)(arg0) + (0))), (temp_v0_2 == 1)) || (temp_v0_2 == 2))) {
        BattleUi_SetPrimColor((*(u8 *)((u8 *)(arg0) + (0x22))), (*(u8 *)((u8 *)(arg0) + (0x23))), (*(u8 *)((u8 *)(arg0) + (0x24))), 0xA8U);
        BattleUi_DrawStaticNoiseFill((*(s16 *)((u8 *)(arg0) + (0xA))), (*(s16 *)((u8 *)(arg0) + (0xC))), (*(u16 *)((u8 *)(arg0) + (0xE))), (*(u16 *)((u8 *)(arg0) + (0x10))));
    }
}

void BattleUi_DrawPanelBgWidget(void *arg0) {
    u8 flags = ((unk_3ADCA0 *)arg0)->unk_08;
    if (!(flags & 1) && !(flags & 0x10)) {
        switch (((unk_3ADCA0 *)arg0)->unk_00) {
        case 0:
        case 1:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 19:
        case 20:
        case 21:
        case 22:
        case 28:
            BattleUi_SetPrimColor(((unk_3ADCA0 *)arg0)->unk_22, ((unk_3ADCA0 *)arg0)->unk_23, ((unk_3ADCA0 *)arg0)->unk_24, ((unk_3ADCA0 *)arg0)->unk_25);
            BattleUi_DrawPanelBackground(((unk_3ADCA0 *)arg0)->unk_0A, ((unk_3ADCA0 *)arg0)->unk_0C, ((unk_3ADCA0 *)arg0)->unk_0E, ((unk_3ADCA0 *)arg0)->unk_10);
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 18:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
            break;
        }
    }
}

void BattleUi_DrawBorderWidget(void *arg0) {
    u8 *p = (u8 *)arg0;
    if (!(p[8] & 1)) {
        switch (p[0]) {
        case 0:
        case 1:
        case 2:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 19:
        case 20:
        case 21:
        case 22:
        case 28:
            BattleUi_SetPrimColor(p[0x22], p[0x23], p[0x24], p[0x25]);
            BattleUi_DrawTexturedBorder(((unk_3ADCA0 *)p)->unk_0A, ((unk_3ADCA0 *)p)->unk_0C, ((unk_3ADCA0 *)p)->unk_0E, ((unk_3ADCA0 *)p)->unk_10);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 18:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        default:
            break;
        }
    }
}

void BattleUi_DrawCommandButtonWidget(void *arg0) {
    u8 *p = arg0;
    if ((p[8] & 1) == 0) {
        switch (p[0]) {
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            BattleUi_SetPrimColor(p[0x22], p[0x23], p[0x24], p[0x25]);
            BattleUi_DrawCommandButton(((unk_3ADCA0 *)p)->unk_0A, ((unk_3ADCA0 *)p)->unk_0C);
            break;
        }
    }
}

/* mkdraft:BattleUi_DrawSmallRosterButtons begin */

// Sets the shared primary color, then draws the layers at
// (arg0[0x12] + D_84186D00, arg0[0x14] + D_84186CF4). The first coordinate is
// stepped by 0x43 for each further layer that BattleUi_ResolvePartySlotIndex reports present.


void BattleUi_DrawSmallRosterButtons(u8 *arg0) {
    u8 index;
    u16 offset = 0;

    index = arg0[1];
    if (!(arg0[8] & 2)) {
        if (BattleUi_ResolvePartySlotIndex(index, arg0[2], 0) != 0xFF) {
            BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
            BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)arg0)->unk_12 + D_84186D00), (s16)(((unk_3ADCA0 *)arg0)->unk_14 + D_84186CF4), 3);
            if (BattleUi_ResolvePartySlotIndex(index, arg0[2], 1) != 0xFF) {
                offset += 0x43;
                BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)arg0)->unk_12 + D_84186D00 + offset), (s16)(((unk_3ADCA0 *)arg0)->unk_14 + D_84186CF4), 5);
                if (BattleUi_ResolvePartySlotIndex(index, arg0[2], 2) != 0xFF) {
                    offset += 0x43;
                    BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)arg0)->unk_12 + D_84186D00 + offset), (s16)(((unk_3ADCA0 *)arg0)->unk_14 + D_84186CF4), 4);
                }
            }
        }
    }
}
/* mkdraft:BattleUi_DrawSmallRosterButtons end */


extern void BattleUi_SetPrimColor(u8,u8,u8,u8);


void BattleUi_DrawFullRosterButtons(void *arg0) {
    u8 index;
    u16 offset = 0;

    index = ((u8 *)arg0)[1];
    if (((u8 *)arg0)[8] & 2) {
        return;
    }
    if (sBattleTeams[index][8] < 1) {
        return;
    }
    BattleUi_SetPrimColor(D_84186F6C[0], D_84186F6C[1], D_84186F6C[2], 0xFF);
    BattleUi_DrawControllerButtonIcon((s16)(*(s16 *)((u8 *)arg0 + 0x12) + D_84186D00), (s16)(*(s16 *)((u8 *)arg0 + 0x14) + D_84186CF4), 1);
    if (sBattleTeams[index][8] < 2) {
        return;
    }
    offset += 0x43;
    BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
    BattleUi_DrawControllerButtonIcon((s16)(*(s16 *)((u8 *)arg0 + 0x12) + D_84186D00 + offset), (s16)(*(s16 *)((u8 *)arg0 + 0x14) + D_84186CF4), 3);
    if (sBattleTeams[index][8] < 3) {
        return;
    }
    offset += 0x43;
    BattleUi_DrawControllerButtonIcon((s16)(*(s16 *)((u8 *)arg0 + 0x12) + D_84186D00 + offset), (s16)(*(s16 *)((u8 *)arg0 + 0x14) + D_84186CF4), 5);
    if (sBattleTeams[index][8] < 4) {
        return;
    }
    offset = 0;
    BattleUi_SetPrimColor(sAButtonHighlightRgb[0], sAButtonHighlightRgb[1], sAButtonHighlightRgb[2], 0xFF);
    BattleUi_DrawControllerButtonIcon((s16)(*(s16 *)((u8 *)arg0 + 0x12) + D_84186D00), (s16)(*(s16 *)((u8 *)arg0 + 0x14) + D_84186CF4 + 0x2E), 0);
    if (sBattleTeams[index][8] < 5) {
        return;
    }
    offset += 0x43;
    BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
    BattleUi_DrawControllerButtonIcon((s16)(*(s16 *)((u8 *)arg0 + 0x12) + D_84186D00 + offset), (s16)(*(s16 *)((u8 *)arg0 + 0x14) + D_84186CF4 + 0x2E), 2);
    if (sBattleTeams[index][8] < 6) {
        return;
    }
    offset += 0x43;
    BattleUi_DrawControllerButtonIcon((s16)(*(s16 *)((u8 *)arg0 + 0x12) + D_84186D00 + offset), (s16)(*(s16 *)((u8 *)arg0 + 0x14) + D_84186CF4 + 0x2E), 4);
}

/* mkdraft:BattleUi_DrawMonDetailButtonIcon begin */
extern void BattleUi_SetPrimColor(u8 r, u8 g, u8 b, u8 a);


void BattleUi_DrawMonDetailButtonIcon(u8 *arg0) {
    u32 sprite;
    UNUSED u8 pad0; // FAKE: byte stack home only; without pad0+pad1 the color byte spills to 0x23 instead of 0x21 (diff score 20)
    UNUSED u8 pad1; // FAKE: see pad0
    u8 color;
    u8 slot;
    u8 *state;

    slot = arg0[1];
    if (!(arg0[8] & 2)) {
        state = sBattleTeams[slot];
        if ((state[2] == 1) && (state[8] >= 4)) {
            switch (*(u32 *)(arg0 + 4)) {
            case 0:
                BattleUi_SetPrimColor(D_84186F6C[0], D_84186F6C[1], D_84186F6C[2], 0xFF);
                color = 1;
                break;
            case 1:
                BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
                color = 3;
                break;
            case 2:
                BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
                color = 5;
                break;
            case 3:
                BattleUi_SetPrimColor(sAButtonHighlightRgb[0], sAButtonHighlightRgb[1], sAButtonHighlightRgb[2], 0xFF);
                color = 0;
                break;
            case 4:
                BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
                color = 2;
                break;
            case 5:
                BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
                color = 4;
                break;
            }
        } else {
            if (arg0[2] == 0) {
                sprite = *(u32 *)(arg0 + 4);
            } else {
                sprite = *(u32 *)(arg0 + 4) - state[3];
            }
            BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
            switch (sprite) {
            case 0:
                color = 3;
                break;
            case 1:
                color = 5;
                break;
            case 2:
                color = 4;
                break;
            }
        }
        BattleUi_DrawControllerButtonIcon((s16) (*(s16 *)(arg0 + 0xA) + D_84186D4C), (s16) (*(s16 *)(arg0 + 0xC) + D_84186D50), color);
    }
}
/* mkdraft:BattleUi_DrawMonDetailButtonIcon end */

extern s16 D_84186CC4;
extern void BattleUi_SetPrimColor(u8 r, u8 g, u8 b, u8 a);


void BattleUi_DrawButtonIconsWidget(void *arg0) {
    u8 *p = arg0;
    u32 flags = p[8];
    if (flags & 1) {
        return;
    }
    switch (p[0]) {
    case 4:
        BattleUi_SetPrimColor(p[0x22], p[0x23], p[0x24], p[0x25]);
        BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + D_84186C10), (s16)(((unk_3ADCA0 *)p)->unk_0C + D_84186C14), 0);
        return;
    case 5:
        BattleUi_SetPrimColor(p[0x22], p[0x23], p[0x24], p[0x25]);
        BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + D_84186C10), (s16)(((unk_3ADCA0 *)p)->unk_0C + D_84186C14), 1);
        return;
    case 6:
        BattleUi_SetPrimColor(p[0x22], p[0x23], p[0x24], p[0x25]);
        BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + D_84186C10), (s16)(((unk_3ADCA0 *)p)->unk_0C + D_84186C14), 8);
        return;
    case 7:
        BattleUi_SetPrimColor(p[0x22], p[0x23], p[0x24], p[0x25]);
        BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + D_84186C18), (s16)(((unk_3ADCA0 *)p)->unk_0C + D_84186C1C), 6);
        return;
    case 8:
        BattleUi_SetPrimColor(p[0x22], p[0x23], p[0x24], p[0x25]);
        BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + D_84186C18), (s16)(((unk_3ADCA0 *)p)->unk_0C + D_84186C1C), 7);
        return;
    case 9:
        BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
        BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + *(s16 *)&D_84186C54), (s16)(((unk_3ADCA0 *)p)->unk_0C + *(s16 *)&D_84186C5C), 5);
        BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + *(s16 *)&D_84186C56), (s16)(((unk_3ADCA0 *)p)->unk_0C + *(s16 *)&D_84186C5E), 4);
        BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + *(s16 *)&D_84186C58), (s16)(((unk_3ADCA0 *)p)->unk_0C + *(s16 *)&D_84186C60), 2);
        BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + *(s16 *)&D_84186C5A), (s16)(((unk_3ADCA0 *)p)->unk_0C + *(s16 *)&D_84186C62), 3);
        return;
    case 10:
        if (!(flags & 2)) {
            BattleUi_SetPrimColor(sCButtonIconRgb[0], sCButtonIconRgb[1], sCButtonIconRgb[2], 0xFF);
            switch (((unk_3ADCA0 *)p)->unk_04) {
            case 0:
                BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + D_84186CC8), (s16)(((unk_3ADCA0 *)p)->unk_0C + D_84186CC4), 5);
                return;
            case 1:
                BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + D_84186CC8), (s16)(((unk_3ADCA0 *)p)->unk_0C + D_84186CC4), 4);
                return;
            case 2:
                BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + D_84186CC8), (s16)(((unk_3ADCA0 *)p)->unk_0C + D_84186CC4), 2);
                return;
            case 3:
                BattleUi_DrawControllerButtonIcon((s16)(((unk_3ADCA0 *)p)->unk_0A + D_84186CC8), (s16)(((unk_3ADCA0 *)p)->unk_0C + D_84186CC4), 3);
                return;
            }
        }
        return;
    case 11:
        BattleUi_DrawSmallRosterButtons(p);
        return;
    case 12:
        BattleUi_DrawFullRosterButtons(p);
        return;
    case 13:
        BattleUi_DrawMonDetailButtonIcon(p);
        return;
    }
}

extern u8 Move_GetType(u8 arg0); // PORT: as defined in src/638E0.c
extern void BattleUi_SetPrimColor(u8 r, u8 g, u8 b, u8 a);
extern s32 Type_IdToChartIndex(s32);
void BattleUi_DrawMoveButtonsWidget(u8 *arg0)
{
  s32 color;
  s32 i;
  u8 index;
  int move;
  u8 *rgb;
  color = 0;
  index = arg0[1];
  if (!(arg0[8] & 1))
  {
    if (arg0[0] == 9)
    {
      for (i = 0; i < 4; i++)
      {
        move = sBattleActiveMons[index][i + 5];
        if ((move != 0) && (color != 0x12))
        {
          color = Type_IdToChartIndex((u8) Move_GetType((u8) move));
        }
        else
        {
          color = 0x12;
        }
        rgb = &sBattleUiTypeRgbTable[color * 3];
        BattleUi_SetPrimColor(rgb[0], rgb[1], rgb[2], arg0[0x25]);
        if (move != 0 && Move_GetType((u8) move) == TYPE_FAIRY) // PORT: as above; it has no colour in the table
        {
          Port_Fairy_SetColor(arg0[0x25]);
          color = 0;
        }
        BattleUi_DrawMoveButton((*((s16 *) (arg0 + 0xA))) + (*((s16 *) ((arg0 + (i * 4)) + 0x12))), (*((s16 *) (arg0 + 0xC))) + (*((s16 *) ((arg0 + (i * 4)) + 0x14))));
      }
    }
  }
}

/* mkdraft:BattleUi_DrawMonDetailTypeBadges begin */
extern s16 D_84186D84;
extern void BattleUi_DrawTypeBadge(s16, s16, s32);
extern u8 Move_GetType(u8 arg0); // PORT: as defined in src/638E0.c

// Layout of the Candidate84141D1CParty/Candidate84141D1CPokemon typedefs declared later in
// this file for BattlePanel_DrawPartyLevelHpColumns; that block is not in scope
// here.


void BattleUi_DrawMonDetailTypeBadges(u8 *state)
{
    Candidate84141D1CPokemon *pokemon;
    u8 move;
    u8 type[2];
    s32 i;
    u16 row_offset;
    u8 side;

    row_offset = 0;
    side = state[1];
    pokemon = &((Candidate84141D1CParty *)((u8 **)&sBattleTeams)[side])->mons[((unk_3ADCA0 *)state)->unk_04];
    if (((unk_3ADCA0 *)state)->unk_04 == ((Candidate84141D1CParty *)((u8 **)&sBattleTeams)[side])->active_slot)
    {
        type[0] = sBattleActiveMons[side][1];
        type[1] = sBattleActiveMons[side][2];
    }
    else
    {
        type[0] = Pokemon_GetType1(pokemon->unk_00[0]);
        type[1] = Pokemon_GetType2(pokemon->unk_00[0]);
    }
    BattleUi_DrawTypeBadge(((unk_3ADCA0 *)state)->unk_0A + sMonDetailTypeBadgeOffsetX[0], ((unk_3ADCA0 *)state)->unk_0C + D_84186D7C, type[0]);
    if (type[0] != type[1])
    {
        BattleUi_DrawTypeBadge(((unk_3ADCA0 *)state)->unk_0A + sMonDetailTypeBadgeOffsetX[1], ((unk_3ADCA0 *)state)->unk_0C + D_84186D7C, type[1]);
    }
    for (i = 0; i != 4; i++)
    {
        if (((unk_3ADCA0 *)state)->unk_04 == ((Candidate84141D1CParty *)((u8 **)&sBattleTeams)[side])->active_slot)
        {
            move = sBattleActiveMons[side][i + 5];
        }
        else
        {
            move = pokemon->moves[i];
        }
        if (move == 0) break;
        BattleUi_DrawTypeBadge(((unk_3ADCA0 *)state)->unk_0A + D_84186D80, ((unk_3ADCA0 *)state)->unk_0C + D_84186D84 + row_offset, Move_GetType(move));
        row_offset = row_offset + 23;
    }
}
/* mkdraft:BattleUi_DrawMonDetailTypeBadges end */

/* mkdraft:BattleUi_DrawTypeBadgesWidget begin */
extern void BattleUi_DrawMonDetailTypeBadges(u8 *);
extern u8 Move_GetType(u8 arg0); // PORT: as defined in src/638E0.c


void BattleUi_DrawTypeBadgesWidget(u8 *arg0)
{
    u8 index;
    s32 i;
    s32 move;

    index = arg0[1];
    if ((arg0[8] & 1) == 0 && (arg0[8] & 2) == 0)
    {
        switch (arg0[0])
        {
            case 9:
                for (i = 0; i < 4; i++)
                {
                    if (sBattleActiveMons[index][i + 5] == 0)
                    {
                        break;
                    }
                    move = sBattleActiveMons[index][i + 5];
                    BattleUi_DrawTypeBadge(((unk_3ADCA0 *)arg0)->unk_0A + D_84186C44[i],
                                  ((unk_3ADCA0 *)arg0)->unk_0C + D_84186C4C[i],
                                  Move_GetType(move));
                }
                break;

            case 10:
                move = (((unk_3ADCA0 *)arg0)->unk_04 + sBattleActiveMons[index])[5];
                BattleUi_DrawTypeBadge(((unk_3ADCA0 *)arg0)->unk_0A + D_84186C9C,
                              ((unk_3ADCA0 *)arg0)->unk_0C + D_84186CA0,
                              Move_GetType(move));
                break;

            case 13:
                BattleUi_DrawMonDetailTypeBadges(arg0);
                break;
        }
    }
}
/* mkdraft:BattleUi_DrawTypeBadgesWidget end */

extern s16 D_84186D54;
void BattleUi_DrawHpLabelWidget(void *arg0) {
    u8 temp_v0;
    u8 temp_v0_2;

    temp_v0 = (*(u8 *)((u8 *)(arg0) + (8)));
    if (!(temp_v0 & 1) && !(temp_v0 & 2) && !(temp_v0 & 0x10)) {
        temp_v0_2 = (*(u8 *)((u8 *)(arg0) + (0)));
        switch (temp_v0_2) {                        /* irregular */
        case 1:
            BattleUi_DrawHpLabel((s16) ((*(s16 *)((u8 *)(arg0) + (0xA))) + D_84186BCC), (s16) ((*(s16 *)((u8 *)(arg0) + (0xC))) + D_84186BD0));
            return;
        case 13:
            BattleUi_DrawHpLabel((s16) ((*(s16 *)((u8 *)(arg0) + (0xA))) + D_84186D54), (s16) ((*(s16 *)((u8 *)(arg0) + (0xC))) + D_84186D58));
            break;
        }
    }
}

extern void BattleUi_DrawHpBarMeter(s16, s16, u16, u16);
extern u8 BattleUi_ResolvePartySlotIndex(u8, u8, u8);
void BattleUi_DrawHpBarWidget(u8 *arg0) {
    u8 side;
    u16 xoff = 0;
    u16 s0;
    u16 a0;
    s32 yoff = 0;
    s32 i;
    Sub58 *m;

    if ((arg0[8] & 1) || (arg0[8] & 2) || (arg0[8] & 0x10)) {
        return;
    }
    side = arg0[1];
    switch (arg0[0]) {
    case 1:
        if (*(u16 *)((sSideDisplayStates + side * 0x18) + 8) > 0) {
            a0 = (*(f32 *)((sSideDisplayStates + side * 0x18) + 4) > 1.0) ? (s32)(u16)*(f32 *)((sSideDisplayStates + side * 0x18) + 4) : (*(f32 *)((sSideDisplayStates + side * 0x18) + 4) > 0.0) ? 1 : 0;
            s0 = (u16)((*(f32 *)((sSideDisplayStates + side * 0x18) + 4) * sHpBarMaxWidth) / *(u16 *)((sSideDisplayStates + side * 0x18) + 8));
            if (s0 == 0 && *(f32 *)((sSideDisplayStates + side * 0x18) + 4) != 0.0) {
                s0++;
            }
            BattleUi_SetHpBarPrimColor(a0, *(u16 *)((sSideDisplayStates + side * 0x18) + 8));
            BattleUi_DrawHpBarMeter(((unk_3ADCA0 *)arg0)->unk_0A + D_84186BD4, ((unk_3ADCA0 *)arg0)->unk_0C + D_84186BD0, sHpBarMaxWidth, s0);
        }
        break;
    case 0xB:
        yoff = 0x58;

        for (i = 0; i < 3; i++) {
            a0 = BattleUi_ResolvePartySlotIndex(side, arg0[2], i);
            if (a0 == 0xFF) {
                return;
            }
            m = (Sub58 *)(((u8 **)&sBattleTeams)[side] + (u32)a0 * yoff + 0x18);
            if (m->hp > 0) {
                u16 cur = Port_OrderQueuePartyHp(arg0, a0, m->cur); // PORT: order queue window shows the HUD's HP
                s0 = (cur * sHpBarMaxWidth) / m->hp;
                if (s0 == 0 && cur != 0) {
                    s0++;
                }
                BattleUi_SetHpBarPrimColor(cur, m->hp);
                BattleUi_DrawHpBarMeter(((unk_3ADCA0 *)arg0)->unk_12 + D_84186CF0 + xoff, ((unk_3ADCA0 *)arg0)->unk_14 + D_84186CF4, sHpBarMaxWidth, s0);
            }
            xoff += 0x43;
        }
        break;
    case 0xC:
        for (i = 0; i < ((u8 **)&sBattleTeams)[side][8]; i++) {
            m = (Sub58 *)((u8 *)(((Mon58 **)&sBattleTeams)[side] + i) + 0x18);
            if (m->hp > 0) {
                u16 cur = Port_OrderQueuePartyHp(arg0, i, m->cur); // PORT: order queue window shows the HUD's HP
                s0 = (cur * sHpBarMaxWidth) / m->hp;
                if (s0 == 0 && cur != 0) {
                    s0++;
                }
                BattleUi_SetHpBarPrimColor(cur, m->hp);
                BattleUi_DrawHpBarMeter(((unk_3ADCA0 *)arg0)->unk_12 + D_84186CF0 + xoff, ((unk_3ADCA0 *)arg0)->unk_14 + D_84186CF4 + (yoff << 0), sHpBarMaxWidth, s0);
            }
            xoff += 0x43;
            if (i == 2) {
                xoff = 0;
                yoff = 0x2E;
            }
        }
        break;
    case 0xD:
        yoff = 0x58;

        m = (Sub58 *)(((unk_3ADCA0 *)arg0)->unk_04 * yoff + ((u8 **)&sBattleTeams)[side] + 0x18);
        if (m->hp > 0) {
            s0 = (m->cur * sHpBarMaxWidth) / m->hp;
            if (s0 == 0 && m->cur != 0) {
                s0++;
            }
            BattleUi_SetHpBarPrimColor(m->cur, m->hp);
            BattleUi_DrawHpBarMeter(((unk_3ADCA0 *)arg0)->unk_0A + D_84186D5C, ((unk_3ADCA0 *)arg0)->unk_0C + D_84186D58, sHpBarMaxWidth, s0);
        }
        break;
    }
}


/* mkdraft:BattleUi_DrawStatusBadgeWidget begin */
// The two-entry party pointer table. The fragment-wide declaration above types
// the symbol as one pointer, so the table entries are read through a cast.
extern u8 sSideDisplayStates[];
extern s16 D_84186CFC;
extern s16 D_84186D64;
extern s32 func_80064650(u16, u8);
extern u8 BattleUi_ResolvePartySlotIndex(u8, u8, u8);
extern void BattleUi_DrawStatusBadge(s16, s16, s32);

// One 24-byte battle-snapshot display record per side. name (0x0) and value
// (0x4) agree with struct BattleSnapshotDisplayState in the fragment 79
// snapshot file; that file stores a u16 status at 0xA, whereas this function
// passes the status byte at 0xB to func_80064650.
//@{src/fragments/79/fragment79_3A4030.c}

// Party member (0x58 bytes), reached from offset 0x18 of the party record.
// status (0x24) and hp (0x26) are the two arguments func_80064650 turns into
// an icon; the hp/status offsets match Candidate84141D1CPokemon further down this file.

// Party record: member count at 0x8, members from 0x18, as in the
// Candidate84141D1CParty view declared further down this file.

// Draw the battle-snapshot readouts for one side: the stat change (case 1), the
// three resolved party-list slots (case 11), the party grid (case 12) and a
// single changed party member (case 13). state[8] gates all four cases; state[0]
// selects the case and state[1] the side.


void BattleUi_DrawStatusBadgeWidget(u8 *state) {
    // Declaration order matters for the match: IDO assigns stack slots by live
    // range, so reordering these declarations changes where the case-12 index
    // spills (0x44 in the retail frame, 0x40 for most other orders).
    u8 side;
    u16 column_offset;
    u16 row_offset;
    u8 value;
    s32 i;
    PartyMon *pokemon;

    column_offset = 0;
    row_offset = 0;
    if (!(state[8] & 1) && !(state[8] & 2) && !(state[8] & 0x10)) {
        side = state[1];
        switch (state[0]) {
        case 1:
            BattleUi_DrawStatusBadge(((unk_3ADCA0 *)state)->unk_0A + D_84186BD8,
                          ((unk_3ADCA0 *)state)->unk_0C + D_84186BDC,
                          func_80064650((u16)((BattleSnapshotDisplay *)sSideDisplayStates)[side].value,
                                        (u8)((BattleSnapshotDisplay *)sSideDisplayStates)[side].status));
            break;
        case 11:
            // At most three slots are listed; 0xFF ends the list early.
            for (i = 0; i != 3; i++) {
                value = BattleUi_ResolvePartySlotIndex(side, state[2], i);
                if (value == 0xFF) break;
                pokemon = &((Party *)((u8 **)&sBattleTeams)[side])->mons[(s32)value];
                // PORT: order queue window shows the HUD's HP and status for the Pokémon out
                BattleUi_DrawStatusBadge(((unk_3ADCA0 *)state)->unk_12 + D_84186CF8 + column_offset,
                              ((unk_3ADCA0 *)state)->unk_14 + D_84186CFC,
                              func_80064650(Port_OrderQueuePartyHp(state, value, pokemon->hp),
                                            Port_OrderQueuePartyStatus(state, value, pokemon->status)));
                column_offset += 67;
            }
            break;
        case 12:
            // Three slots per row; the fourth member wraps to the next row.
            for (i = 0; i < ((Party *)((u8 **)&sBattleTeams)[side])->count; i++) {
                pokemon = &((Party *)((u8 **)&sBattleTeams)[side])->mons[i];
                // PORT: order queue window shows the HUD's HP and status for the Pokémon out
                BattleUi_DrawStatusBadge(((unk_3ADCA0 *)state)->unk_12 + D_84186CF8 + column_offset,
                              ((unk_3ADCA0 *)state)->unk_14 + D_84186CFC + row_offset,
                              func_80064650(Port_OrderQueuePartyHp(state, i, pokemon->hp),
                                            Port_OrderQueuePartyStatus(state, i, pokemon->status)));
                column_offset += 67;
                if (i == 2) {
                    column_offset = 0;
                    row_offset = 46;
                }
            }
            break;
        case 13:
            pokemon = &((Party *)((u8 **)&sBattleTeams)[side])->mons[((unk_3ADCA0 *)state)->unk_04];
            BattleUi_DrawStatusBadge(((unk_3ADCA0 *)state)->unk_0A + D_84186D60,
                          ((unk_3ADCA0 *)state)->unk_0C + D_84186D64,
                          func_80064650(pokemon->hp, pokemon->status));
            break;
        default:
            break;
        }
    }
}
/* mkdraft:BattleUi_DrawStatusBadgeWidget end */

extern s16 D_84186CC0, D_84186CC4;
extern s16 D_84186EB4, D_84186EB8, D_84186EBC, D_84186EC0;
extern void BattleUi_SetPrimColor(u8 r, u8 g, u8 b, u8 a);
extern void BattleUi_DrawArchiveTexture(s16,s16,u16,u16);
void BattleUi_DrawAuxIconsWidget(void *arg0)
{
    Candidate84142B78Record *p = arg0;
    if (!(p->flags & 1)) {
        switch (p->kind) {
        case 10:
            if (!(p->flags & 2)) {
                BattleUi_DrawArchiveTexture((s16)(p->x + D_84186CC0), (s16)(p->y + D_84186CC4), 32, 8);
                BattleUi_DrawArchiveTexture((s16)(p->x + D_84186CC0), (s16)(p->y + D_84186CC4 + 11), 32, 0);
            }
            break;
        case 19:
            BattleUi_SetPrimColor(p->r, p->g, p->b, p->a);
            BattleUi_DrawHoldRHintIcon(p->x1 + p->x, p->y1 + p->y);
            BattleUi_DrawMoveHintIcon(p->x2 + p->x, p->y2 + p->y);
            break;
        case 20:
            BattleUi_SetPrimColor(p->r, p->g, p->b, p->a);
            BattleUi_DrawHoldRHintIcon(p->x1 + p->x, p->y1 + p->y);
            BattleUi_DrawRosterHintIcon(p->x2 + p->x, p->y2 + p->y);
            break;
        case 21:
            BattleUi_SetPrimColor(p->r, p->g, p->b, p->a);
            BattleUi_DrawTimerLabelIcon(p->x + D_84186EB4, p->y + D_84186EB8);
            BattleUi_DrawTimerColonIcon(p->x + D_84186EBC, p->y + D_84186EC0);
            break;
        }
    }
}

// The quit prompt's pointing hand (panel kind 14): drawn beside NO or YES, the choice in the panel's s32 at +4.
void BattleUi_DrawQuitCursorWidget(void *arg0) {
    u8 *base = (u8 *)arg0;
    u8 index = ((unk_3ADCA0 *)base)->unk_04; // PORT: the N64 read byte 7, the low byte of the big-endian s32 at +4
    u8 *entry = base;
    entry += index << 2;
    if ((base[8] & 1) == 0 && (base[8] & 2) == 0 && base[0] == 14) {
        BattleUi_DrawHandCursor(*(s16 *)(base + 10) + *(s16 *)(entry + 18), *(s16 *)(base + 12) + *(s16 *)(entry + 20));
    }
}

void BattleUi_DrawReplayBadgeWidget(void *arg0) {
    if (!((*(u8 *)((u8 *)(arg0) + (8))) & 1) && ((*(u8 *)((u8 *)(arg0) + (0))) == 0x19)) {
        BattleUi_SetPrimColor((*(u8 *)((u8 *)(arg0) + (0x22))), (*(u8 *)((u8 *)(arg0) + (0x23))), (*(u8 *)((u8 *)(arg0) + (0x24))), (*(u8 *)((u8 *)(arg0) + (0x25))));
        BattleUi_DrawArchiveTexture((s32) (*(s16 *)((u8 *)(arg0) + (0xA))), (s32) (*(s16 *)((u8 *)(arg0) + (0xC))), 0x21, 2);
    }
}

void BattleUi_DrawDemoLogoWidget(void *arg0) {
    if ((*(u8 *)((u8 *)(arg0) + (0))) == 0x1A) {
        BattleUi_SetPrimColor((*(u8 *)((u8 *)(arg0) + (0x22))), (*(u8 *)((u8 *)(arg0) + (0x23))), (*(u8 *)((u8 *)(arg0) + (0x24))), (*(u8 *)((u8 *)(arg0) + (0x25))));
        BattleUi_DrawArchiveTexture((s32) (*(s16 *)((u8 *)(arg0) + (0xA))), (s32) (*(s16 *)((u8 *)(arg0) + (0xC))), 0x139, 0);
    }
}

extern u8 *BattleHud_GetSideDisplayState(u8);
extern void BattleUi_DrawNumberLeftAligned(s16, s16, s16, u16);
void BattleUi_DrawActiveHpBoxNumbers(u8 *arg0) {
    s32 var_s0;
    u8 *sp20;

    sp20 = BattleHud_GetSideDisplayState(((unk_3ADCA0 *)arg0)->unk_01);
    var_s0 = ((unk_3ADCA0 *)arg0)->unk_0C + D_84186BDC;
    BattleUi_DrawDigitGlyph(((unk_3ADCA0 *)arg0)->unk_0A + D_84186BCC, var_s0, 11);
    BattleUi_DrawNumberLeftAligned(((unk_3ADCA0 *)arg0)->unk_0A + D_84186BCC + 6, var_s0, 0, *(u8 *)(sp20 + 0xE));
    var_s0 = ((unk_3ADCA0 *)arg0)->unk_0C + D_84186BEC;
    BattleUi_DrawNumberRightAligned(((unk_3ADCA0 *)arg0)->unk_0A + D_84186BE0, var_s0, 0, *(f32 *)(sp20 + 4));
    BattleUi_DrawDigitGlyph(((unk_3ADCA0 *)arg0)->unk_0A + D_84186BE4, var_s0, 10);
    BattleUi_DrawNumberLeftAligned(((unk_3ADCA0 *)arg0)->unk_0A + D_84186BE8, var_s0, 0, *(u16 *)(sp20 + 8));
}

extern u8 Move_GetMaxPp(u8, u8);
extern void BattleUi_SetPrimColor(u8 r, u8 g, u8 b, u8 a);
extern void BattleUi_DrawDigitGlyph(s16 arg0, s16 arg1, u8 arg2);
extern void BattleUi_DrawNumberLeftAligned(s16, s16, s16, u16);
extern void BattleUi_DrawNumberRightAligned(s16 arg0, s16 arg1, s16 arg2, u16 arg3);
void BattleUi_DrawMoveMenuPpNumbers(u8 *arg0) {
    u8 **table;
    u8 index;
    s32 i;
    u8 color;
    u16 y;
    s16 sy;
    s16 *x1;
    s16 *x2;
    s16 *x3;
    index = arg0[1];
    table = &sBattleActiveMons[index];
    i = 0; do {
        color = (*table)[i + 5];
        if (color == 0) break;
        y = ((unk_3ADCA0 *)arg0)->unk_0C + D_84186C4C[i];
        x1 = &D_84186C64[i];
        x2 = &D_84186C6C[i];
        x3 = &D_84186C74[i];
        BattleUi_SetPrimColor(sMovePpNumberRgb[0], sMovePpNumberRgb[1], sMovePpNumberRgb[2], 0xFF);
        sy = y;
        BattleUi_DrawNumberRightAligned((s16)(((unk_3ADCA0 *)arg0)->unk_0A + *x1), sy, 0, (*table)[i + 9] & 0x3F);
        BattleUi_DrawDigitGlyph((s16)(((unk_3ADCA0 *)arg0)->unk_0A + *x2), sy, 0xA);
        BattleUi_DrawNumberLeftAligned((s16)(((unk_3ADCA0 *)arg0)->unk_0A + *x3), sy, 0, Move_GetMaxPp(color, (*table)[i + 9]) & 0x3F);
        BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
        i++;
    } while (i != 4);
}

/* mkdraft:BattleUi_DrawMoveDetailNumbers begin */
extern u8 Move_GetPower(u8);
extern u8 Move_GetAccuracy(u8);
extern u8 Move_GetMaxPp(u8, u8);
extern void BattleUi_SetPrimColor(u8, u8, u8, u8);
extern void BattleUi_DrawDigitGlyph(s16, s16, u8);
extern void BattleUi_DrawNumberLeftAligned(s16, s16, s16, u16);
extern void BattleUi_DrawNumberRightAligned(s16, s16, s16, u16);
extern s32 BattleUi_RoundFloatToInt(f32);


void BattleUi_DrawMoveDetailNumbers(u8 *arg0) {
u8 move; u8 pp; u16 x; u16 y; u16 power; u8 index;
    index = ((Unk8414327C *)arg0)->index;
    move = sBattleActiveMons[index][((Unk8414327C *)arg0)->unk4 + 5];
    pp = sBattleActiveMons[index][((Unk8414327C *)arg0)->unk4 + 9];

    y = ((Unk8414327C *)arg0)->unkC + D_84186CA0;
    BattleUi_SetPrimColor(sMovePpNumberRgb[0], sMovePpNumberRgb[1], sMovePpNumberRgb[2], 0xFF);
    BattleUi_DrawNumberRightAligned(((Unk8414327C *)arg0)->unkA + D_84186CA4, y, 0, pp & 0x3F);
    BattleUi_DrawDigitGlyph(((Unk8414327C *)arg0)->unkA + D_84186CA8, y, 10);
    BattleUi_DrawNumberLeftAligned(((Unk8414327C *)arg0)->unkA + D_84186CAC, y, 0, Move_GetMaxPp(move, pp) & 0x3F);
    BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
    x = ((Unk8414327C *)arg0)->unkA + D_84186CB0;
    power = Move_GetPower(move);
    if (power < 2) {
        BattleUi_DrawDigitGlyph(x - 18, ((Unk8414327C *)arg0)->unkC + D_84186CB4, 12);
        BattleUi_DrawDigitGlyph(x - 12, ((Unk8414327C *)arg0)->unkC + D_84186CB4, 12);
        BattleUi_DrawDigitGlyph(x - 6, ((Unk8414327C *)arg0)->unkC + D_84186CB4, 12);
    } else {
        BattleUi_DrawNumberRightAligned(x, ((Unk8414327C *)arg0)->unkC + D_84186CB4, 0, power);
    }
    BattleUi_DrawNumberRightAligned((s16)x, y, 0, BattleUi_RoundFloatToInt((f32)Move_GetAccuracy(move) * 100.0f / 255.0f));
}
/* mkdraft:BattleUi_DrawMoveDetailNumbers end */

extern u8 BattleUi_ResolvePartySlotIndex(u8,u8,u8);
extern void BattleUi_DrawDigitGlyph(s16,s16,u8);
extern void BattleUi_DrawNumberLeftAligned(s16, s16, s16, u16);
extern void BattleUi_DrawNumberRightAligned(s16,s16,s16,u16);
extern s16 D_84186CFC,D_84186D04,D_84186D08,D_84186D0C,D_84186D10,D_84186D14;
void BattlePanel_DrawPartyLevelHpColumns(u8 *state) {
    s32 column;
    u16 column_offset;
    u8 side;
    s32 slot;
    Candidate84141D1CPokemon *pokemon;
    u16 y;
    column_offset = 0;
    side = state[1];
    for (column = 0; column != 3; column++) {
        slot = BattleUi_ResolvePartySlotIndex(side, state[2], column);
        if (slot == 255) break;
        pokemon = (Candidate84141D1CPokemon *)(((u8 **)&sBattleTeams)[side] + slot * 88 + 24);
        y = ((unk_3ADCA0 *)state)->unk_14 + D_84186CFC;
        BattleUi_DrawDigitGlyph(((unk_3ADCA0 *)state)->unk_12 + D_84186D04 + column_offset, y, 11);
        BattleUi_DrawNumberLeftAligned(((unk_3ADCA0 *)state)->unk_12 + D_84186D04 + column_offset + 6, y, 0, pokemon->level);
        y = ((unk_3ADCA0 *)state)->unk_14 + D_84186D14;
        BattleUi_DrawNumberRightAligned(((unk_3ADCA0 *)state)->unk_12 + D_84186D08 + column_offset, y, 0,
                      Port_OrderQueuePartyHp(state, slot, pokemon->hp)); // PORT: order queue: the HUD's HP
        BattleUi_DrawDigitGlyph(((unk_3ADCA0 *)state)->unk_12 + D_84186D0C + column_offset, y, 10);
        BattleUi_DrawNumberLeftAligned(((unk_3ADCA0 *)state)->unk_12 + D_84186D10 + column_offset, y, 0, pokemon->max_hp);
        column_offset = column_offset + 67;
    }
}

extern s16 D_84186CFC,D_84186D04,D_84186D08,D_84186D0C,D_84186D10,D_84186D14;
extern void BattleUi_DrawDigitGlyph(s16,s16,u8);
extern void BattleUi_DrawNumberLeftAligned(s16, s16, s16, u16);
extern void BattleUi_DrawNumberRightAligned(s16,s16,s16,u16);
void BattlePanel_DrawPartyLevelHpGrid(u8 *state)
{
  u8 side;
  u16 x;
  u16 row;
  s32 party_slot;
  Candidate84141D1CPokemon *pokemon;
  side = state[1];
  x = 0;
  row = 0;
  for (party_slot = 0; party_slot < ((Candidate84141D1CParty **) sBattleTeams)[side]->count; party_slot++)
  {
    u16 y;
    pokemon = &((Candidate84141D1CParty **) sBattleTeams)[side]->mons[party_slot];
    y = ((*((s16 *) (state + 20))) + D_84186CFC) + row;
    BattleUi_DrawDigitGlyph(((*((s16 *) (state + 18))) + D_84186D04) + x, y, 11);
    BattleUi_DrawNumberLeftAligned((((*((s16 *) (state + 18))) + D_84186D04) + x) + 6, y, 0, pokemon->level);
    y = ((*((s16 *) (state + 20))) + D_84186D14) + row;
    BattleUi_DrawNumberRightAligned(((*((s16 *) (state + 18))) + D_84186D08) + x, y, 0,
                  Port_OrderQueuePartyHp(state, party_slot, pokemon->hp)); // PORT: order queue: the HUD's HP
    BattleUi_DrawDigitGlyph(((*((s16 *) (state + 18))) + D_84186D0C) + x, y, 10);
    BattleUi_DrawNumberLeftAligned(((*((s16 *) (state + 18))) + D_84186D10) + x, y, 0, pokemon->max_hp);
    x += 67;
    if (party_slot == 2)
    {
      x = 0;
      row = 46;
    }
  }

}

extern s16 D_84186D54,D_84186D64,D_84186D68,D_84186D6C,D_84186D70,D_84186D74,D_84186D84,D_84186D88,D_84186D8C,D_84186D90;
extern void BattleUi_DrawDigitGlyph(s16,s16,u8);
extern void BattleUi_DrawNumberLeftAligned(s16, s16, s16, u16);
extern void BattleUi_DrawNumberRightAligned(s16,s16,s16,u16);
extern void BattleUi_SetPrimColor(u8,u8,u8,u8);
extern u8 Move_GetMaxPp(u8,u8);
void BattlePanel_DrawSelectedLevelHpAndPp(u8 *state) {
    u8 side;
    u16 y;
    s32 move_slot;
    u16 row_offset;
    u8 move_id;
    u8 move_pp;
    Candidate84141D1CPokemon *pokemon;
    side = state[1];
    pokemon = &((Candidate84141D1CParty *)((u8 **)&sBattleTeams)[side])->mons[((unk_3ADCA0 *)state)->unk_04];
    y = ((unk_3ADCA0 *)state)->unk_0C + D_84186D64;
    row_offset = 0;
    BattleUi_DrawDigitGlyph(((unk_3ADCA0 *)state)->unk_0A + D_84186D54, y, 11);
    BattleUi_DrawNumberLeftAligned(((unk_3ADCA0 *)state)->unk_0A + D_84186D54 + 6, y, 0, pokemon->level);
    y = ((unk_3ADCA0 *)state)->unk_0C + D_84186D74;
    BattleUi_DrawNumberRightAligned(((unk_3ADCA0 *)state)->unk_0A + D_84186D68, y, 0, pokemon->hp);
    BattleUi_DrawDigitGlyph(((unk_3ADCA0 *)state)->unk_0A + D_84186D6C, y, 10);
    BattleUi_DrawNumberLeftAligned(((unk_3ADCA0 *)state)->unk_0A + D_84186D70, y, 0, pokemon->max_hp);
    BattleUi_SetPrimColor(sMovePpNumberRgb[0],sMovePpNumberRgb[1],sMovePpNumberRgb[2],255);
    for (move_slot = 0; move_slot != 4; move_slot++) {
        if (((unk_3ADCA0 *)state)->unk_04 == (((u8 **)&sBattleTeams)[side])[10]) {
            move_id = sBattleActiveMons[side][move_slot + 5];
            move_pp = sBattleActiveMons[side][move_slot + 9];
        } else {
            move_id = pokemon->moves[move_slot];
            move_pp = pokemon->pps[move_slot];
        }
        if (move_id == 0) break;
        y = ((unk_3ADCA0 *)state)->unk_0C + D_84186D84 + row_offset;
        BattleUi_DrawNumberRightAligned(((unk_3ADCA0 *)state)->unk_0A + D_84186D88, y, 0, move_pp & 63);
        BattleUi_DrawDigitGlyph(((unk_3ADCA0 *)state)->unk_0A + D_84186D8C, y, 10);
        BattleUi_DrawNumberLeftAligned(((unk_3ADCA0 *)state)->unk_0A + D_84186D90, y, 0, Move_GetMaxPp(move_id,move_pp) & 63);
        row_offset = row_offset + 23;
    }
    BattleUi_SetPrimColor(255,255,255,255);
}

extern void BattleUi_DrawNumberLeftAligned(s16, s16, s16, u16);
void BattleUi_DrawMatchTimerNumbers(void *arg0) {
    u16 sp26;

    sp26 = (u16)((u32)*(u32 *)((u8 *)arg0 + 4) / 100U);
    BattleUi_SetPrimColor(0xFFU, 0xFFU, 0xFFU, ((unk_3ADCA0 *)arg0)->unk_25);
    BattleUi_DrawNumberLeftAligned(
        (s16)(((unk_3ADCA0 *)arg0)->unk_0A + D_84186EC4),
        (s16)(((unk_3ADCA0 *)arg0)->unk_0C + D_84186ECC),
        2,
        (u16)((s32)sp26 / 60) & 0xFFFF);
    BattleUi_DrawNumberLeftAligned(
        (s16)(((unk_3ADCA0 *)arg0)->unk_0A + D_84186EC8),
        (s16)(((unk_3ADCA0 *)arg0)->unk_0C + D_84186ECC),
        2,
        (u16)((s32)sp26 % 60) & 0xFFFF);
    BattleUi_SetPrimColor(0xFFU, 0xFFU, 0xFFU, 0xFFU);
}

extern void BattleUi_DrawNumberLeftAligned(s16, s16, s16, u16);
void BattleUi_DrawTurnTimerNumbers(void *arg0) {
    u16 sp1E;

    sp1E = (u16) ((u32) (*(u32 *)((u8 *)(arg0) + (4))) / 100U);
    BattleUi_SetPrimColor(0xFFU, 0xFFU, 0xFFU, (*(u8 *)((u8 *)(arg0) + (0x25))));
    BattleUi_DrawNumberLeftAligned((s16) ((*(s16 *)((u8 *)(arg0) + (0xA))) + sTurnTimerDigitsOffsetX), (s16) ((*(s16 *)((u8 *)(arg0) + (0xC))) + D_84186EA0), 2, sp1E);
    BattleUi_SetPrimColor(0xFFU, 0xFFU, 0xFFU, 0xFFU);
}

extern void BattlePanel_DrawPartyLevelHpGrid(u8 *);

void BattleUi_DrawNumbersWidget(u8 *arg0) {
    if (arg0[8] & 1) {
        return;
    }
    if (arg0[8] & 2) {
        return;
    }
    if (arg0[8] & 0x10) {
        return;
    }
    switch (arg0[0]) {
        case 1:
            BattleUi_DrawActiveHpBoxNumbers(arg0);
            break;
        case 9:
            BattleUi_DrawMoveMenuPpNumbers(arg0);
            break;
        case 10:
            BattleUi_DrawMoveDetailNumbers(arg0);
            break;
        case 11:
            BattlePanel_DrawPartyLevelHpColumns(arg0);
            break;
        case 12:
            BattlePanel_DrawPartyLevelHpGrid(arg0);
            break;
        case 13:
            BattlePanel_DrawSelectedLevelHpAndPp(arg0);
            break;
        case 21:
            BattleUi_DrawMatchTimerNumbers(arg0);
            break;
        case 22:
            BattleUi_DrawTurnTimerNumbers(arg0);
            break;
    }
}

extern s32 func_80064474(u8, u16);
extern s32 Port_LangRomJapaneseFont(void); // PORT: language_rom.cpp
extern void Font_DrawChar(s32, s32, s32);
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...);
void BattleUi_DrawNicknameWithGender(u16 arg0, u16 arg1, s32 arg2, u16 arg3, u8 *arg4) { // PORT: arg4 is the name (was s32)
    u8 color;
    char buf[12];

    color = func_80064474((u8)arg2, arg3); // PORT: was *((u8 *)&arg2 + 3), the BE low byte
    if (arg4 != 0) {
        _bcopy(arg4, buf, 12);
        // PORT: with the Japanese ROM's text (language_rom.h) the mark follows the name, as in the Japanese game: the
        // US spot is where the Japanese status word (ふつう) is drawn
        if (Port_LangRomJapaneseFont() && color != 0) {
            Font_PrintfAligned(arg0, arg1, 1, "%.12s%s", buf, (color == 1) ? "\xA1\xE9" : "\xA1\xEA");
            return;
        }
        Font_PrintfAligned(arg0, arg1, 1, buf);
        if (color != 0) {
            Font_DrawChar(arg0 + 21, arg1 + 10, (color == 1) ? 169 : (color == 2) ? 190 : 0);
        }
    }
}

extern char *Text_CopySpeciesName(char *, s32);
extern s32 HAL_Strcmp(const s8 *, const s8 *);
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...); // PORT: as defined in src/47580.c
extern s32 func_80064474(u8, u16);
void BattleUi_DrawNameLabel(u16 x, u16 y, u8 kind, u16 id, char *name) {
    u8 color;
    char buf[12];
    color = func_80064474(kind, id);
    if (name != NULL) {
        if (kind == 29 || kind == 32) {
            if (HAL_Strcmp((s8 *)name, (s8 *)Text_CopySpeciesName((char *)buf, kind)) == 0) {
                Font_PrintfAligned(x, y, 1, name);
                return;
            }
        }
        Font_PrintfAligned(x, y, 1, D_8418B1C4, name, color == 1 ? 169 : color == 2 ? 190 : 0);
    }
}

extern u8 *BattleHud_GetSideDisplayState(u8);
void BattleUi_DrawTrainerNameText(void *arg0) {
    u8 sp1F[4];
    u8 temp_a0;
    u8 *temp_v0;

    temp_a0 = ((unk_3ADCA0 *)arg0)->unk_01;
    sp1F[3] = temp_a0;
    temp_v0 = BattleHud_GetSideDisplayState(temp_a0);
    if (temp_v0[0x10] != 0) {
        Font_SetEnvColor(sIllegalMovesetTextRgb[0], sIllegalMovesetTextRgb[1], sIllegalMovesetTextRgb[2], 0xFF);
    } else {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    }
    Font_PrintfAligned(
        ((unk_3ADCA0 *)arg0)->unk_0A + D_84186BBC,
        ((unk_3ADCA0 *)arg0)->unk_0C + D_84186BC0,
        1,
        ((u8 **)&sBattleTeams)[sp1F[3]] + 0x48C);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
}

extern void BattleUi_DrawNicknameWithGender(u16 arg0, u16 arg1, s32 arg2, u16 arg3, u8 *arg4);
void BattleUi_DrawActiveMonNameText(void *arg0) {
    u8 *temp_v0;

    temp_v0 = BattleHud_GetSideDisplayState((*(u8 *)((u8 *)(arg0) + (1))));
    BattleUi_DrawNicknameWithGender(((*(s16 *)((u8 *)(arg0) + (0xA))) + D_84186BBC) & 0xFFFF, ((*(s16 *)((u8 *)(arg0) + (0xC))) + D_84186BC0) & 0xFFFF, (*(u8 *)((u8 *)(temp_v0) + (0xF))), (*(u16 *)((u8 *)(temp_v0) + (0xC))), Port_HandleToPtr(*(u32 *)temp_v0)); // PORT: the name is a handle (BattleSnapshot_SetSideChange stores it)
}

extern s32 *Move_GetName(u8 arg0);// PORT: as defined in game/src/638E0.c
extern u8 *BattleHud_GetSideDisplayState(u8);


void BattleUi_DrawMoveMenuNamesText(u8 *arg0) {
    s32 i;
    u8 index;
    u8 move_id;
    u8 bit_byte;
    u8 bit_offset;
    u8 *slot;

    index = ((unk_3ADCA0 *)arg0)->unk_01;
    slot = BattleHud_GetSideDisplayState(index);
    for (i = 0; i != 4; i++) {
        move_id = sBattleActiveMons[index][i + 5];
        if (move_id == 0) {
            break;
        }
        bit_byte = (u8)((s32)(*(u8 *)(((u8 **)&sBattleTeams)[index] + 0xA)) / 2);
        bit_offset = (u8)(((s32)(*(u8 *)(((u8 **)&sBattleTeams)[index] + 0xA)) % 2) * 4);
        if ((*(u8 *)((slot + 0x11) + bit_byte)) & (1 << (bit_offset + i))) {
            Font_SetEnvColor(sIllegalMovesetTextRgb[0], sIllegalMovesetTextRgb[1], sIllegalMovesetTextRgb[2], 0xFF);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        }
        Font_PrintfAligned(((unk_3ADCA0 *)arg0)->unk_0A + D_84186C7C[i], ((unk_3ADCA0 *)arg0)->unk_0C + D_84186C84[i], 1, Move_GetName(move_id));
    }
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
}

extern s32 *Move_GetName(u8 arg0);// PORT: as defined in game/src/638E0.c
extern u8 *BattleUi_GetCachedMoveDescription(u8 arg0);
extern void Font_SetActive(s32, s32);
extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw);// PORT: as defined in game/src/47580.c
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_SetLineHeight(s32);
void BattleUi_DrawMoveDetailText(void *arg0)
{
    u8 id;
    u8 *text; // PORT: a pointer (was s32)
    u8 index;

    index = ((u8 *)arg0)[1];
    id = (*(s32 *)((u8 *)arg0 + 4) + sBattleActiveMons[index])[5];
    Font_DrawString(sBattleHudFontHandle, *(s16 *)((u8 *)arg0 + 0xA) + D_84186CB8, *(s16 *)((u8 *)arg0 + 0xC) + D_84186CBC, Move_GetName(id), 1);
    Font_SetActive(1, 0);
    // PORT: the 2026-12-03 decomp-sync merge (1bbee97) turned this call into a local prototype, so text
    // was never set and the move-info panel drew from a stale register (crash on Windows).
    text = BattleUi_GetCachedMoveDescription(id);
    Font_SetLineHeight(D_84186CD0);
    Font_SetEnvColor(20, 20, 20, 255);
    Font_DrawString(sBattleHudFontHandle, *(s16 *)((u8 *)arg0 + 0xA) + D_84186CC8 + 1, *(s16 *)((u8 *)arg0 + 0xC) + D_84186CCC + 1, text, 1);
    Font_SetEnvColor(255, 255, 255, 255);
    Font_DrawString(sBattleHudFontHandle, *(s16 *)((u8 *)arg0 + 0xA) + D_84186CC8, *(s16 *)((u8 *)arg0 + 0xC) + D_84186CCC, text, 1);
    Font_SetActive(2, -1);
}

extern u8 BattleUi_ResolvePartySlotIndex(u8 arg0, u8 arg1, u8 arg2);
extern void BattleUi_DrawNicknameWithGender(u16 arg0, u16 arg1, s32 arg2, u16 arg3, u8 *arg4);
void BattleUi_DrawNameRow(void *row) {
    s32 i;
    u16 x;
    u8 kind;
    s32 slot;
    u8 *entry;
    x = 0;
    kind = ((u8 *)row)[1];
    for (i = 0; i < 3; i++) {
        slot = BattleUi_ResolvePartySlotIndex(kind, ((u8 *)row)[2], i);
        if (slot == 0xFF) break;
        entry = ((u8 **)&sBattleTeams)[kind] + slot * 88;
        BattleUi_DrawNicknameWithGender(*(s16 *)((u8 *)row + 18) + D_84186D18 + x, *(s16 *)((u8 *)row + 20) + D_84186D1C, entry[24], *(u16 *)(entry + 46), entry + 76);
        x += 67;
    }
}

/* mkdraft:BattleUi_DrawFullRosterNamesText begin */
extern void BattleUi_DrawNicknameWithGender(u16 arg0, u16 arg1, s32 arg2, u16 arg3, u8 *arg4);

#ifndef M2C_FIELD
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#endif


void BattleUi_DrawFullRosterNamesText(void *arg0) {
    s32 var_s2;
    u16 var_s3;
    s32 var_s4;
    u8 *var_v1;
    u8 **var_t0;

    var_s3 = 0;
    var_s4 = 0;
    // karodo: empty if on the arg0 byte re-walks uopt's GPR pool -- the extra dead
    // value web (lbu arg0+1) is colored ahead of the table-base computation, so the
    // entry webs land on v0/t6/t7 and the loop-body webs shift one slot (ring
    // rotation). 135 -> 0, no code emitted (condition CSEs into the real load).
    if (M2C_FIELD(arg0, u8 *, 1) == 0) {
    }
    var_t0 = &sBattleTeams[M2C_FIELD(arg0, u8 *, 1)];
    var_v1 = *var_t0;
    for (var_s2 = 0; var_s2 < (s32) var_v1[8]; var_s2++) {
        BattleUi_DrawNicknameWithGender((M2C_FIELD(arg0, s16 *, 0x12) + D_84186D18 + var_s3) & 0xFFFF, (M2C_FIELD(arg0, s16 *, 0x14) + D_84186D1C + var_s4) & 0xFFFF, (s32) M2C_FIELD(var_v1, u8 *, var_s2 * 0x58 + 0x18), M2C_FIELD(var_v1, u16 *, var_s2 * 0x58 + 0x2E), (u8 *)(var_v1 + var_s2 * 0x58 + 0x4C));
        var_s3 = (var_s3 + 0x43) & 0xFFFF;
        if (var_s2 == 2) {
            var_s3 = 0;
            var_s4 = 0x2E;
        }
        var_v1 = *var_t0;
    }
}
/* mkdraft:BattleUi_DrawFullRosterNamesText end */

/* mkdraft:BattleUi_DrawMonDetailText begin */
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...); // PORT: as defined in src/47580.c
extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw);// PORT: as defined in game/src/47580.c
extern s32 *Move_GetName(u8 arg0);// PORT: as defined in game/src/638E0.c
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern s32 *Item_GetName(u8);
extern char *Pokemon_GetSpeciesName(u8);

// Draws the selected party Pokemon panel: the text blob at pokemon+0x34, one
// row per move slot, then the name label and image at +1,+1 in dark gray and
// again at the origin in white. Move ids come from sBattleActiveMons when the selected
// slot is the active battler, and from the party record otherwise.


void BattleUi_DrawMonDetailText(u8 *state) {
    u8 side;
    u16 row;
    s32 i;
    u8 move;
    u8 name;
    s32 *image;
    Candidate84141D1CPokemon *pokemon;

    side = state[1];
    pokemon = &((Candidate84141D1CParty *)((u8 **)&sBattleTeams)[side])->mons[((unk_3ADCA0 *)state)->unk_04];
    row = 0;
    Font_PrintfAligned(((unk_3ADCA0 *)state)->unk_0A + D_84186D98, ((unk_3ADCA0 *)state)->unk_0C + D_84186D9C, 1, (void *)((char *)pokemon + 0x34));
    for (i = 0; i != 4; i++) {
        if (((unk_3ADCA0 *)state)->unk_04 == ((u8 **)&sBattleTeams)[side][0xA]) {
            move = sBattleActiveMons[side][i + 5];
        } else {
            move = pokemon->moves[i];
        }
        Font_DrawString(sBattleHudFontHandle, ((unk_3ADCA0 *)state)->unk_0A + D_84186DA8, ((unk_3ADCA0 *)state)->unk_0C + D_84186DAC + row, Move_GetName(move), 1);
        row = row + 23;
    }
    Font_SetActive(1, 0);
    if (((unk_3ADCA0 *)state)->unk_04 == ((u8 **)&sBattleTeams)[side][0xA]) {
        name = sBattleActiveMons[side][0];
    } else {
        name = pokemon->unk_00[0];
    }
    image = Item_GetName(pokemon->unk_00[1]);
    Font_SetEnvColor(20, 20, 20, 255);
    BattleUi_DrawNameLabel((((unk_3ADCA0 *)state)->unk_0A + D_84186DA0 + 1) & 0xFFFF,
                           (((unk_3ADCA0 *)state)->unk_0C + D_84186DA4 + 1) & 0xFFFF,
                           pokemon->unk_00[0], *(u16 *)((u8 *)pokemon + 0x16), (char *)Pokemon_GetSpeciesName(name));
    Font_PrintfAligned(((unk_3ADCA0 *)state)->unk_0A + D_84186DB0 + 1, ((unk_3ADCA0 *)state)->unk_0C + D_84186DB4 + 1, 1, (void *)image);
    Font_SetEnvColor(255, 255, 255, 255);
    BattleUi_DrawNameLabel((((unk_3ADCA0 *)state)->unk_0A + D_84186DA0) & 0xFFFF,
                           (((unk_3ADCA0 *)state)->unk_0C + D_84186DA4) & 0xFFFF,
                           pokemon->unk_00[0], *(u16 *)((u8 *)pokemon + 0x16), (char *)Pokemon_GetSpeciesName(name));
    Font_PrintfAligned(((unk_3ADCA0 *)state)->unk_0A + D_84186DB0, ((unk_3ADCA0 *)state)->unk_0C + D_84186DB4, 1, (void *)image);
    Font_SetActive(2, -1);
}
/* mkdraft:BattleUi_DrawMonDetailText end */

extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw);// PORT: as defined in game/src/47580.c
// PORT: Text_GetString is declared in port_types.h
void BattleUi_DrawQuitDialogText(struct R { u8 pad[10]; s16 x; s16 y; } *arg0) {
    void *image; // PORT: a pointer (was 32-bit)
    image = Text_GetString(0x10, 7);
    Font_PrintfAligned(arg0->x + D_84186DF0, arg0->y + D_84186DF4, 1, (void *)image);
    image = Text_GetString(0x10, 5);
    Font_DrawString(sBattleHudFontHandle, arg0->x + sQuitOptionOffsetsX[0], arg0->y + D_84186DF8, image, 1);
    image = Text_GetString(0x10, 6);
    Font_DrawString(sBattleHudFontHandle, (s32)sQuitYesOptionOffsetX + arg0->x, arg0->y + D_84186DF8, image, 1);
}

// PORT: func_8004C54C is declared in port_types.h
extern void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3);// PORT: as defined in game/src/4CC20.c
void BattleUi_DrawChoiceErrorText(void *arg0) {
    u8 index;
    u8 sp20[0x28];

    index = ((unk_3ADCA0 *)arg0)->unk_01;
    func_8004C54C(0x1A, sBattleActivePartyMons[index] + 0x34);
    Text_FormatString(
        sp20 + 4,
        0x28,
        0x10,
        sChoiceErrorTextIds[*(u32 *)((u8 *)arg0 + 4)]);
    Font_PrintfAligned(
        ((unk_3ADCA0 *)arg0)->unk_0A + D_84186DF0,
        ((unk_3ADCA0 *)arg0)->unk_0C + D_84186DFC,
        1,
        sp20 + 4);
}

/* mkdraft:BattleUi_DrawBattleText begin */
extern s16 D_84186E10, D_84186E14;


// PORT: the message box holds three lines of 248 units (the width Message Debug accepts); translated messages can be
// wider and are wrapped as they are drawn (Port_TextWrap), so the queue and its timing stay the game's own.
#define BATTLE_MESSAGE_WIDTH 248
#define BATTLE_MESSAGE_LINES 3

void BattleUi_DrawBattleText(void *arg0) {
    char wrapped[0x80]; // PORT
    const char *text; // PORT
    s32 spare; // PORT: the box's lines that no message needs yet
    u8 *pool;
    u32 acc;
    s32 cnt;
    s32 i;
    s32 ret;

    i = 0;
    acc = 0;
    cnt = 0;
    pool = BattleSnapshot_GetActiveTextBlock();
    Font_SetLineHeight(sMessageBoxLineHeight);
    spare = BATTLE_MESSAGE_LINES;
    for (ret = 0; ret < *(u8 *)(pool + 0x182); ret++) {
        spare -= Text_CountLines(((u8 (*)[0x80])pool)[ret]);
    }
    for (; i < *(u8 *)(pool + 0x182); acc += ret, i++) {
        ret = Text_CountLines(((u8 (*)[0x80])pool)[i]);
        // PORT: wrapped into the lines the other messages leave
        text = Port_TextWrap((const char *)((u8 (*)[0x80])pool)[i], wrapped, sizeof(wrapped), BATTLE_MESSAGE_WIDTH,
                             ret + spare);
        spare += ret;
        ret = Text_CountLines((u8 *)text);
        spare -= ret;
        cnt += ret;
        if (cnt < 4) {
            Font_Printf(((unk_3ADCA0 *)arg0)->unk_0A + D_84186E10,
                          ((unk_3ADCA0 *)arg0)->unk_0C + D_84186E14 + acc * sMessageBoxLineHeight,
                          text);
        }
    }
}
/* mkdraft:BattleUi_DrawBattleText end */

extern s16 D_84186E10, D_84186E14;
void BattleUi_DrawTrainerDialogueText(void *arg0) {
    struct S { s32 *resource; s32 pad; } local;
    char wrapped[0x80]; // PORT

    local.resource = BattleSnapshot_GetActiveDialogue();
    Font_SetLineHeight(sMessageBoxLineHeight);
    Font_Printf(*(s16 *)((u8 *)arg0 + 0xA) + D_84186E10,
                  *(s16 *)((u8 *)arg0 + 0xC) + D_84186E14,
                  Port_TextWrap((const char *)local.resource, wrapped, sizeof(wrapped), BATTLE_MESSAGE_WIDTH,
                                BATTLE_MESSAGE_LINES)); // PORT: was local.resource
}

// PORT: Text_GetString is declared in port_types.h
extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...);
void BattleUi_DrawDemoNoControllerMarquee(void *arg0) { void *resource = Text_GetString(0x16, 0); /* PORT: a pointer (was s32) */ *(s16 *)((u8 *)arg0 + 0xA) = *(s16 *)((u8 *)arg0 + 0xA) - 1; if (*(s16 *)((u8 *)arg0 + 0xA) < -(s32)sDemoMarqueeWrapWidth) { *(s16 *)((u8 *)arg0 + 0xA) = 0; } Font_Printf(*(s16 *)((u8 *)arg0 + 0xA), *(s16 *)((u8 *)arg0 + 0xC), (s32 *)resource); Font_Printf(*(s16 *)((u8 *)arg0 + 0xA) + sDemoMarqueeWrapWidth, *(s16 *)((u8 *)arg0 + 0xC), (s32 *)resource); }

/* mkdraft:BattleUi_DrawTextWidget begin */
extern void BattleUi_DrawMoveMenuNamesText();
extern void BattleUi_DrawFullRosterNamesText();
extern void BattleUi_DrawMonDetailText();


void BattleUi_DrawTextWidget(void *arg0) {
    u8 flags;

    flags = ((unk_3ADCA0 *)arg0)->unk_08;
    if ((flags & 1) == 0 && (flags & 2) == 0 && (flags & 0x10) == 0) {
        switch (((unk_3ADCA0 *)arg0)->unk_00) {
        case 0:
            BattleUi_DrawTrainerNameText(arg0);
            break;
        case 1:
            BattleUi_DrawActiveMonNameText(arg0);
            break;
        case 4:
            Font_Printf(((unk_3ADCA0 *)arg0)->unk_0A + D_84186C20,
                          ((unk_3ADCA0 *)arg0)->unk_0C + D_84186C28,
                          Text_GetString(0x10, 0));
            break;
        case 5:
            Font_Printf(((unk_3ADCA0 *)arg0)->unk_0A + D_84186C20,
                          ((unk_3ADCA0 *)arg0)->unk_0C + D_84186C28,
                          Text_GetString(0x10, 4));
            break;
        case 6:
            Font_Printf(((unk_3ADCA0 *)arg0)->unk_0A + D_84186C20,
                          ((unk_3ADCA0 *)arg0)->unk_0C + D_84186C28,
                          Text_GetString(0x10, 3));
            break;
        case 7:
            Font_Printf(((unk_3ADCA0 *)arg0)->unk_0A + D_84186C24,
                          ((unk_3ADCA0 *)arg0)->unk_0C + D_84186C28,
                          Text_GetString(0x10, 1));
            break;
        case 8:
            Font_Printf(((unk_3ADCA0 *)arg0)->unk_0A + D_84186C24,
                          ((unk_3ADCA0 *)arg0)->unk_0C + D_84186C28,
                          Text_GetString(0x10, 2));
            break;
        case 9:
            BattleUi_DrawMoveMenuNamesText(arg0);
            break;
        case 10:
            BattleUi_DrawMoveDetailText(arg0);
            break;
        case 11:
            BattleUi_DrawNameRow(arg0);
            break;
        case 12:
            BattleUi_DrawFullRosterNamesText(arg0);
            break;
        case 13:
            BattleUi_DrawMonDetailText(arg0);
            break;
        case 14:
            BattleUi_DrawQuitDialogText(arg0);
            break;
        case 15:
            BattleUi_DrawChoiceErrorText(arg0);
            break;
        case 16:
            BattleUi_DrawBattleText(arg0);
            break;
        case 17:
            BattleUi_DrawTrainerDialogueText(arg0);
            break;
        case 27:
            BattleUi_DrawDemoNoControllerMarquee(arg0);
            break;
        }
    }
}
/* mkdraft:BattleUi_DrawTextWidget end */

extern s16 D_84186D20, D_84186D24, D_84186D28;
void BattlePanel_DrawVerticalBorders(u8 *state) {
    u16 x;
    u16 y;
    x = ((unk_3ADCA0 *)state)->unk_12 + D_84186D20;
    y = ((unk_3ADCA0 *)state)->unk_14 + D_84186D24;
    BattleUi_SetFillColor(0, 0, 0, 1);
    gDPFillRectangle(D_800D0510++, x, y, x, y + D_84186D28 - 1);
    gDPFillRectangle(D_800D0510++, x + 67, y, x + 67, y + D_84186D28 - 1);
    BattleUi_SetFillColor(state[34], state[35], state[36], 1);
    x++;
    gDPFillRectangle(D_800D0510++, x, y, x, y + D_84186D28 - 1);
    gDPFillRectangle(D_800D0510++, x + 67, y, x + 67, y + D_84186D28 - 1);
}

extern s16 D_84186D20, D_84186D24, D_84186D2C, D_84186D30, D_84186D34, D_84186D38;
void BattlePanel_DrawColumnAndRowBorders(u8 *state) {
    u16 x;
    u16 horizontal_x;
    u16 y;
    u16 horizontal_y;

    x = ((unk_3ADCA0 *)state)->unk_12 + D_84186D20;
    y = ((unk_3ADCA0 *)state)->unk_14 + D_84186D24;
    horizontal_x = ((unk_3ADCA0 *)state)->unk_12 + D_84186D30;
    horizontal_y = ((unk_3ADCA0 *)state)->unk_14 + D_84186D34;
    BattleUi_SetFillColor(0, 0, 0, 1);
    gDPFillRectangle(D_800D0510++, x, y, x, y + D_84186D2C - 1);
    gDPFillRectangle(D_800D0510++, x + 67, y, x + 67, y + D_84186D2C - 1);
    gDPFillRectangle(D_800D0510++, horizontal_x, horizontal_y, horizontal_x + D_84186D38 - 1, horizontal_y);
    BattleUi_SetFillColor(state[34], state[35], state[36], 1);
    x++;
    horizontal_y++;
    gDPFillRectangle(D_800D0510++, x, y, x, y + D_84186D2C - 1);
    gDPFillRectangle(D_800D0510++, x + 67, y, x + 67, y + D_84186D2C - 1);
    gDPFillRectangle(D_800D0510++, horizontal_x, horizontal_y, horizontal_x + D_84186D38 - 1, horizontal_y);
}

extern s16 D_84186DB8, D_84186DBC, D_84186DC0, D_84186DC4, D_84186DC8, D_84186DCC, D_84186DD0, D_84186DD4;
void BattlePanel_DrawGridBorders(u8 *state) {
    enum { VERTICAL_Y, FIRST_ROW_Y, SECOND_ROW_Y, THIRD_ROW_Y, VERTICAL_X, HORIZONTAL_X };
    u16 coordinates[6];
    coordinates[VERTICAL_X] = ((unk_3ADCA0 *)state)->unk_0A + D_84186DB8;
    coordinates[VERTICAL_Y] = ((unk_3ADCA0 *)state)->unk_0C + D_84186DBC;
    coordinates[HORIZONTAL_X] = ((unk_3ADCA0 *)state)->unk_0A + D_84186DC4;
    coordinates[FIRST_ROW_Y] = ((unk_3ADCA0 *)state)->unk_0C + D_84186DC8;
    coordinates[SECOND_ROW_Y] = ((unk_3ADCA0 *)state)->unk_0C + D_84186DCC;
    coordinates[THIRD_ROW_Y] = ((unk_3ADCA0 *)state)->unk_0C + D_84186DD0;
    BattleUi_SetFillColor(0, 0, 0, 1);
    gDPFillRectangle(D_800D0510++, coordinates[VERTICAL_X], coordinates[VERTICAL_Y],
                     coordinates[VERTICAL_X], coordinates[VERTICAL_Y] + D_84186DC0 - 1);
    gDPFillRectangle(D_800D0510++, coordinates[HORIZONTAL_X], coordinates[FIRST_ROW_Y],
                     coordinates[HORIZONTAL_X] + D_84186DD4 - 1, coordinates[FIRST_ROW_Y]);
    gDPFillRectangle(D_800D0510++, coordinates[HORIZONTAL_X], coordinates[SECOND_ROW_Y],
                     coordinates[HORIZONTAL_X] + D_84186DD4 - 1, coordinates[SECOND_ROW_Y]);
    gDPFillRectangle(D_800D0510++, coordinates[HORIZONTAL_X], coordinates[THIRD_ROW_Y],
                     coordinates[HORIZONTAL_X] + D_84186DD4 - 1, coordinates[THIRD_ROW_Y]);
    BattleUi_SetFillColor(state[34], state[35], state[36], 1);
    coordinates[VERTICAL_X]++;
    coordinates[FIRST_ROW_Y]++;
    coordinates[SECOND_ROW_Y]++;
    coordinates[THIRD_ROW_Y]++;
    gDPFillRectangle(D_800D0510++, coordinates[VERTICAL_X], coordinates[VERTICAL_Y],
                     coordinates[VERTICAL_X], coordinates[VERTICAL_Y] + D_84186DC0 - 1);
    gDPFillRectangle(D_800D0510++, coordinates[HORIZONTAL_X], coordinates[FIRST_ROW_Y],
                     coordinates[HORIZONTAL_X] + D_84186DD4 - 1, coordinates[FIRST_ROW_Y]);
    gDPFillRectangle(D_800D0510++, coordinates[HORIZONTAL_X], coordinates[SECOND_ROW_Y],
                     coordinates[HORIZONTAL_X] + D_84186DD4 - 1, coordinates[SECOND_ROW_Y]);
    gDPFillRectangle(D_800D0510++, coordinates[HORIZONTAL_X], coordinates[THIRD_ROW_Y],
                     coordinates[HORIZONTAL_X] + D_84186DD4 - 1, coordinates[THIRD_ROW_Y]);
}

void BattleUi_DrawPanelDividersWidget(void *arg0) {
    u8 temp_v0;
    u8 temp_v0_2;

    temp_v0 = (*(u8 *)((u8 *)(arg0) + (8)));
    if (!(temp_v0 & 1) && !(temp_v0 & 2)) {
        temp_v0_2 = (*(u8 *)((u8 *)(arg0) + (0)));
        switch (temp_v0_2) {                        /* irregular */
        case 11:
            BattlePanel_DrawVerticalBorders((u8 *)arg0);
            return;
        case 12:
            BattlePanel_DrawColumnAndRowBorders((u8 *)arg0);
            return;
        case 13:
            BattlePanel_DrawGridBorders((u8 *)arg0);
            break;
        }
    }
}

extern void BattleUi_DrawTrainerPortrait(s16, s16, u16, u16);
void BattleUi_DrawTrainerPortraitWidget(void *arg0) {
    if (!((*(u8 *)((u8 *)(arg0) + (8))) & 1) && ((*(u8 *)((u8 *)(arg0) + (0))) == 0x12)) {
        BattleUi_SetPrimColor((*(u8 *)((u8 *)(arg0) + (0x22))), (*(u8 *)((u8 *)(arg0) + (0x23))), (*(u8 *)((u8 *)(arg0) + (0x24))), (*(u8 *)((u8 *)(arg0) + (0x25))));
        BattleUi_DrawTrainerPortrait((*(s16 *)((u8 *)(arg0) + (0xA))), (*(s16 *)((u8 *)(arg0) + (0xC))), (*(u16 *)((u8 *)(arg0) + (0xE))), (*(u16 *)((u8 *)(arg0) + (0x10))));
    }
}

// An outline of four raw fill rectangles around an HP panel (left and top 1-2 pixels, right and bottom 2-4 pixels out),
// after BattleUi_SetFillColor(0, 0, 0, 0). The cycle type is still 1-cycle with the TEX0 * PRIM combiner of the HP digits, so the
// RDP does not fill: it samples the loaded texture at s = t = 0, a transparent texel, and the outline shows nothing
// (checked against ares). Fast3D used to stretch the last texture rectangle's texture over it (chrome bars around the
// panels); libultraship's GfxDpFillRectangle now samples s = t = 0 as the RDP does.
void BattleUi_DrawWindowFrameClearRects(arg0) void *arg0; {
    Gfx *temp_v1;
    Gfx *temp_v2;
    Gfx *temp_v3;
    struct { s16 pad0[5]; s16 x; s16 y; s16 w; s16 h; } *state;
    state = arg0;
    temp_v1 = D_800D0510++;
    temp_v1->words.w0 = ((((state->x + state->w) & 0x3FF) << 14) | 0xF6000000) | ((state->y & 0x3FF) << 2);
    temp_v1->words.w1 = (((state->x - 2) & 0x3FF) << 14) | (((state->y - 1) & 0x3FF) << 2);
    temp_v2 = D_800D0510++;
    temp_v2->words.w0 = ((((state->x) & 0x3FF) << 14) | 0xF6000000) | (((state->y + state->h) & 0x3FF) << 2);
    temp_v2->words.w1 = (((state->x - 2) & 0x3FF) << 14) | (((state->y - 1) & 0x3FF) << 2);
    temp_v3 = D_800D0510++;
    temp_v3->words.w0 = ((((state->x + state->w) & 0x3FF) << 14) | 0xF6000000) | (((state->y + state->h + 4) & 0x3FF) << 2);
    temp_v3->words.w1 = (((state->x - 2) & 0x3FF) << 14) | (((state->y + state->h + 2) & 0x3FF) << 2);
    temp_v1 = D_800D0510++;
    temp_v1->words.w0 = ((((state->x + state->w + 4) & 0x3FF) << 14) | 0xF6000000) | (((state->y + state->h + 4) & 0x3FF) << 2);
    temp_v1->words.w1 = (((state->x + state->w) & 0x3FF) << 14) | (((state->y - 1) & 0x3FF) << 2);
}

void BattleUi_DrawButtonEdgeClearRects(arg0) void *arg0; { struct { s16 pad[5]; s16 x; s16 y; } *state=arg0; gDPFillRectangle(D_800D0510++,state->x-1,state->y-1,state->x+0x40,state->y); gDPFillRectangle(D_800D0510++,state->x-1,state->y+0xE,state->x+0x40,state->y+0x10); }

void BattleUi_DrawMoveMenuClearRect(arg0) void *arg0; { Gfx *temp_v1; struct { s16 pad0[5]; s16 x; s16 y; } *state; state = arg0; temp_v1 = D_800D0510++; temp_v1->words.w0 = ((((state->x + 0xDC) & 0x3FF) << 14) | 0xF6000000) | (((state->y + 0x3C) & 0x3FF) << 2); temp_v1->words.w1 = (((state->x - 0x14) & 0x3FF) << 14) | (((state->y - 0xA) & 0x3FF) << 2); }

void func_84145B24(void) {
}

void BattleUi_DrawWidgetClearRects(void *arg0) {
    if (((u8 *)arg0)[8] & 1) return;
    switch (((u8 *)arg0)[0]) {
    case 0:
    case 1:
    case 2:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        BattleUi_DrawWindowFrameClearRects(arg0); // PORT: pass the panel (retail left it in a0)
        break;
    case 9:
        BattleUi_DrawMoveMenuClearRect(arg0); // PORT: pass the panel (retail left it in a0)
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        BattleUi_DrawButtonEdgeClearRects(arg0); // PORT: pass the panel (retail left it in a0)
        break;
    }
}

// PORT: in a widescreen picture each side's HUD sits at its screen edge and slides in from there instead of out of the
// middle of the picture (gDPPortAnchorLeft/Right in DiaulosPort.h): every panel of a side (side in byte 1) moves with
// it: name plate, status box, portrait frame, Poké Ball row, command bar (kinds 0-8), the move list (9), the switch
// menu (12), the quit prompt (14), their "MOVE"/"STATUS" hints (19, 20) and the side's other panels. The message box
// (kinds 16, 17), the trainer portrait beside it (18) and the wipes (23-27) stay where they are. The battle clock
// ("TIME", kind 21) is one panel for both sides, marked side 0, but it sits above 2P's portrait, so it goes right.
// Emits a marker only when the anchor changes; BattleHud_AnchorEnd closes it. Nothing is emitted at 4:3.
static s32 sHudAnchor = 0;

static void BattleHud_AnchorFor(u8 *panel) {
    s32 anchor = 0;
    if (Port_WideMarginN64Exact() <= 0.0f) {
        return;
    }
    if (!(panel[8] & 1) && panel[0] != 16 && panel[0] != 17 && panel[0] != 18 && !(panel[0] >= 23 && panel[0] <= 27)) {
        anchor = panel[1] == 0 && panel[0] != 21 ? -1 : 1;
    }
    if (anchor == sHudAnchor) {
        return;
    }
    if (anchor < 0) {
        gDPPortAnchorLeft(D_800D0510++);
    } else if (anchor > 0) {
        gDPPortAnchorRight(D_800D0510++);
    } else {
        gDPPortAnchorEnd(D_800D0510++);
    }
    sHudAnchor = anchor;
}

static void BattleHud_AnchorEnd(void) {
    if (sHudAnchor != 0) {
        gDPPortAnchorEnd(D_800D0510++);
        sHudAnchor = 0;
    }
}

/* mkdraft:BattleHud_Render begin */

// PORT: order queueing (src/port/enhancements/order_queue.c) draws its window with copies of the side's own command
// panels: each pass of BattleHud_Render draws them after the game's 52 panels, with the same anchors.
static void BattleHud_DrawOrderQueue(void (*pass)()) {
    s32 count, i;
    u8 *panels = Port_OrderQueuePanels(&count);
    for (i = 0; i < count; i++) {
        u8 opacity = Port_OrderQueueTextOpacity(panels + i * 0x28);
        BattleHud_AnchorFor(panels + i * 0x28);
        if (pass == (void (*)())BattleUi_DrawTextWidget) {
            Port_TextSetOpacity(opacity); // the text fades with its window
        } else if (panels[i * 0x28] >= 9 && (pass == (void (*)())BattleUi_DrawButtonIconsWidget || pass == (void (*)())BattleUi_DrawTypeBadgesWidget ||
                                             pass == (void (*)())BattleUi_DrawNumbersWidget || pass == (void (*)())BattleUi_DrawHpLabelWidget ||
                                             pass == (void (*)())BattleUi_DrawStatusBadgeWidget || pass == (void (*)())BattleUi_DrawPanelDividersWidget)) {
            // and so do the lists' contents: buttons, types, PP, HP bars, icons (not their frames; the button bar's
            // contents already fade with its panel colour)
            sPortHudContentOpacity = opacity;
            BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF); // for what draws with the colour it finds
        }
        pass(panels + i * 0x28);
        if (sPortHudContentOpacity != 255) {
            sPortHudContentOpacity = 255;
            BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
        }
        if (pass == (void (*)())BattleUi_DrawButtonIconsWidget) {
            Port_OrderQueueDrawIcon(panels + i * 0x28);
        } else if (pass == (void (*)())BattleUi_DrawTextWidget) {
            Port_OrderQueueDrawText(panels + i * 0x28);
            Port_TextSetOpacity(255);
        }
    }
    BattleHud_AnchorEnd();
}

extern void BattleUi_DrawTypeBadgesWidget(u8 *arg0);
extern void BattleUi_DrawAuxIconsWidget(void *);


void BattleHud_Render(u8 arg0) {
    u8 *p;

    BattleUi_DrawScreenWipeWidget(sScreenWipeWidget);
    if (arg0) {
        gSPDisplayList(D_800D0510++, D_84186A60);
        BattleUi_DrawDemoLogoWidget(sDemoLogoWidget);
        Font_ResetDrawState();
        Font_SetActive(2, -1);
        BattleUi_DrawTextWidget(sDemoMarqueeWidget);
        Font_EndDraw();
        return;
    }
    gSPDisplayList(D_800D0510++, sBattleHudOpaDecalDL);
    BattleHud_AnchorFor(sSide0PortraitWidget); // PORT: the portraits sit with their side's HUD (BattleHud_AnchorFor)
    BattleUi_DrawPortraitWidget(sSide0PortraitWidget);
    BattleHud_AnchorFor(sSide1PortraitWidget);
    BattleUi_DrawPortraitWidget(sSide1PortraitWidget);
    BattleHud_AnchorEnd();
    gSPDisplayList(D_800D0510++, sBattleHudFaintedNoiseDL);
    // Each loop below walks the same 52 entries: the 0x28-byte records from
    // sBattleHudWidgets up to sBattleHudOpaDecalDL (0x820 bytes), passing one record at a time to
    // the loop's list-writing function.
    //
    // FAKE: the limits are spelled through 15 different symbols that all fold to
    // 0x841869A8, the address of sBattleHudOpaDecalDL, rather than naming sBattleHudOpaDecalDL directly.
    // Given one shared spelling, uopt hoists the limit into $s1 once for the whole
    // function and compares against that register; the retail routine instead rebuilds
    // it in a scratch register after every call inside every loop, which this compiler
    // emits only when the 16 limits are 16 distinct adcons. Both spellings link to the
    // same word. Diff score 136 without these spellings.
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawFaintedStaticWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawFaintedStaticWidget); // PORT: order queueing's window panels
    gSPDisplayList(D_800D0510++, sBattleHudXluModulateDL);
    BattleUi_LoadPanelBgTexture();
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawPanelBgWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawPanelBgWidget); // PORT: order queueing's window panels
    BattleUi_LoadBorderTexture();
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawBorderWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawBorderWidget); // PORT: order queueing's window panels
    BattleUi_LoadCommandButtonTexture();
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawCommandButtonWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawCommandButtonWidget); // PORT: order queueing's window panels
    BattleUi_LoadMoveButtonTexture();
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawMoveButtonsWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawMoveButtonsWidget); // PORT: order queueing's window panels
    BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawTypeBadgesWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawTypeBadgesWidget); // PORT: order queueing's window panels
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawButtonIconsWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawButtonIconsWidget); // PORT: order queueing's window panels
    BattleUi_LoadHpBarTexture();
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawHpBarWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawHpBarWidget); // PORT: order queueing's window panels
    BattleUi_LoadHpLabelTexture();
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawHpLabelWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawHpLabelWidget); // PORT: order queueing's window panels
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawStatusBadgeWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawStatusBadgeWidget); // PORT: order queueing's window panels
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawAuxIconsWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawAuxIconsWidget); // PORT: order queueing's window panels
    BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
    BattleUi_LoadHandCursorTexture();
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawQuitCursorWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawQuitCursorWidget); // PORT: order queueing's window panels
    BattleUi_DrawReplayBadgeWidget(sReplayBadgeWidget);
    BattleUi_LoadDigitSheetTexture();
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawNumbersWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawNumbersWidget); // PORT: order queueing's window panels
    BattleUi_SetFillColor(0, 0, 0, 0);
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawWidgetClearRects(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawWidgetClearRects); // PORT: order queueing's window panels
    gSPDisplayList(D_800D0510++, D_80094DE0);
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawPanelDividersWidget(p);
        p += 0x28;
    } while (p < (u8 *)(sBattleHudWidgets + 52)); // PORT: the end of the panel table (the decomp spelled it from neighbouring N64 symbols)
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawPanelDividersWidget); // PORT: order queueing's window panels
    gSPDisplayList(D_800D0510++, D_84186A60);
    BattleHud_AnchorFor(sSide0PokeBallRowWidget); // PORT: the Poke Ball rows sit with their side's HUD (BattleHud_AnchorFor)
    BattleUi_DrawPokeBallRowWidget(sSide0PokeBallRowWidget);
    BattleHud_AnchorFor(sSide1PokeBallRowWidget);
    BattleUi_DrawPokeBallRowWidget(sSide1PokeBallRowWidget);
    BattleHud_AnchorEnd();
    BattleUi_DrawTrainerPortraitWidget(sTrainerPortraitWidget);
    Font_ResetDrawState();
    Font_SetActive(2, -1);
    p = (u8 *)sBattleHudWidgets;
    do {
        BattleHud_AnchorFor(p); // PORT: widescreen edge anchor
        BattleUi_DrawTextWidget(p);
        p += 0x28;
    } while (p != sBattleHudOpaDecalDL);
    BattleHud_AnchorEnd();
    BattleHud_DrawOrderQueue(BattleUi_DrawTextWidget); // PORT: order queueing's window panels
    Font_EndDraw();
}
/* mkdraft:BattleHud_Render end */

void BattleHud_RenderEndOverlay(void) {
    BattleUi_DrawScreenWipeWidget(sScreenWipeWidget);
    gSPDisplayList(D_800D0510++, sBattleHudXluModulateDL);
    BattleUi_DrawReplayBadgeWidget(sReplayBadgeWidget);
    BattleUi_DrawEndBannerWidget(sEndBannerWidget);
}

/* mkdraft:BattleUi_GetWidget begin */


u8 *BattleUi_GetWidget(u8 arg0, u8 arg1, u8 arg2) {
    u8 *result = NULL;
    // Count of 0x28-byte records within a slot.
    u32 index;

    // Selects a table from the shared blob at sBattleHudWidgets: area arg0, slot arg1,
    // and for case 11 a record selected by arg2. Cases 0 and 1 stride by 0xC8
    // and 0x78 bytes, the other blob cases by 0x28 bytes; cases 16-29 return
    // fixed tables outside the blob. Unlisted areas return NULL.
    switch (arg0) {
    case 0:
        // FAKE: splitting the 0xC8-byte stride into 5 * 0x28 reproduces the
        // retail two-step multiply chain; arg1 * 0xC8 alone scores 1640.
        index = arg1 * 5;
        result = &((u8 *)sBattleHudWidgets)[index * 0x28];
        break;
    case 1:
        // FAKE: as case 0; 0x78 = 3 * 0x28.
        index = arg1 * 3;
        result = &((u8 *)sBattleHudWidgets)[(index * 0x28) + 0x28];
        break;
    case 2: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x50]; break;
    case 3: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0xF0]; break;
    case 4: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x140]; break;
    case 5: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x190]; break;
    case 6: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x1E0]; break;
    case 7: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x230]; break;
    case 8: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x280]; break;
    case 9: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x2D0]; break;
    case 10: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x320]; break;
    case 11:
        // FAKE: as case 0; arg2's 0x50-byte stride is 2 * 0x28.
        index = arg2 * 2;
        result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + (index * 0x28) + 0x370];
        break;
    case 12: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x410]; break;
    case 13: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x460]; break;
    case 14: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x4B0]; break;
    case 15: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x500]; break;
    case 16: result = sBattleTextBoxWidget; break;
    case 17: result = D_84186700; break;
    case 18: result = sTrainerPortraitWidget; break;
    case 19: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x5C8]; break;
    case 20: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x618]; break;
    case 21: result = D_841867F0; break;
    case 22: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x690]; break;
    case 23: result = sScreenWipeWidget; break;
    case 24: result = sEndBannerWidget; break;
    case 25: result = sReplayBadgeWidget; break;
    case 27: result = sDemoMarqueeWidget; break;
    case 29: result = D_84186930; break;
    case 28: result = &((u8 *)sBattleHudWidgets)[(arg1 * 0x28) + 0x7D0]; break;
    }
    return result;
}
/* mkdraft:BattleUi_GetWidget end */

void BattleUi_InitNameplateLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sSideBoxBaseX[index];
    *(u16 *)(arg0 + 0xC) = sNameplateBaseY[index];
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186BB4;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186BB8;
}

void BattleUi_InitHpBoxLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sSideBoxBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186BC4[index];
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186BB4;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186BC8;
}

void BattleUi_InitPortraitLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sPortraitBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186BA4[index];
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186BA8;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186BA8;
}

void BattleUi_InitPokeBallRowLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sPokeBallRowBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186BF8[index];
}

void BattleUi_InitCommandButtonLayout(u8 *arg0, u8 arg1) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = *(u16 *)((u8 *)sCommandButtonBaseX + (arg1 << 2) + (index << 1));
    *(u16 *)(arg0 + 0xC) = *(u16 *)((u8 *)sCommandButtonBaseY + (index << 1));
}

void BattleUi_InitMoveMenuLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sMoveMenuBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186C30[index];
    *(u16 *)(arg0 + 0x12) = sMoveMenuPillOffsetX;
    *(u16 *)(arg0 + 0x14) = D_84186C3C;
    ((unk_3ADCA0 *)arg0)->unk_16 = D_84186C36;
    ((unk_3ADCA0 *)arg0)->unk_18 = D_84186C3E;
    ((unk_3ADCA0 *)arg0)->unk_1A = D_84186C38;
    ((unk_3ADCA0 *)arg0)->unk_1C = D_84186C40;
    ((unk_3ADCA0 *)arg0)->unk_1E = D_84186C3A;
    ((unk_3ADCA0 *)arg0)->unk_20 = D_84186C42;
}

void BattleUi_InitMoveDetailLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sMoveDetailBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186C90[index];
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186C94;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186C98;
}

void BattleUi_InitSmallRosterLayout(u8 *arg0) {
    u8 index = arg0[1];
    u8 subindex = arg0[2];
    *(u16 *)(arg0 + 0xA) = sRosterPanelBaseX[index];
    if (index == 1 && subindex == 0 && ((u8 **)&sBattleTeams)[index][2] == 1) {
        *(u16 *)(arg0 + 0xC) = D_84186CDE;
    } else {
        *(u16 *)(arg0 + 0xC) = D_84186CD8[index * 2 + subindex];
    }
    ((unk_3ADCA0 *)arg0)->unk_12 = ((unk_3ADCA0 *)arg0)->unk_0A;
    ((unk_3ADCA0 *)arg0)->unk_14 = ((unk_3ADCA0 *)arg0)->unk_0C;
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186CE4;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186CE8;
}

void BattleUi_InitFullRosterLayout(void *arg0) {
    s32 index;
    s32 offset;

    index = ((unk_3ADCA0 *)arg0)->unk_01;
    offset = index << 1;
    *(u16 *)((u8 *)arg0 + 0xA) = *(u16 *)((u8 *)sRosterPanelBaseX + offset);
    *(u16 *)((u8 *)arg0 + 0xC) = *(u16 *)((u8 *)D_84186CE0 + offset);
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186CE4;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186CEC;
    ((unk_3ADCA0 *)arg0)->unk_12 = ((unk_3ADCA0 *)arg0)->unk_0A;
    ((unk_3ADCA0 *)arg0)->unk_14 = ((unk_3ADCA0 *)arg0)->unk_0C;
}

void BattleUi_InitMonDetailLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sMonDetailBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186D40[index];
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186D44;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186D48;
}

void BattleUi_InitDialogLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sDialogPanelBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186DDC[index];
    ((unk_3ADCA0 *)arg0)->unk_0E = sDialogPanelWidth;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186DE4;
    *(u16 *)(arg0 + 0x12) = sQuitOptionOffsetsX[0] - sQuitCursorWidth;
    *(u16 *)(arg0 + 0x14) = D_84186DF8;
    ((unk_3ADCA0 *)arg0)->unk_16 = sQuitOptionOffsetsX[1] - sQuitCursorWidth;
    ((unk_3ADCA0 *)arg0)->unk_18 = D_84186DF8;
}

void BattleUi_InitMessageBoxLayout(u8 *arg0) {
    *(u16 *)(arg0 + 0xA) = sMessageBoxBaseX;
    *(u16 *)(arg0 + 0xC) = D_84186E04;
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186E08;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186E0C;
}

void BattleUi_InitMoveHintLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sMoveHintBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186E30[index];
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186E34;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186E38;
    *(u16 *)(arg0 + 0x12) = D_84186E3C;
    *(u16 *)(arg0 + 0x14) = D_84186E40[index];
    ((unk_3ADCA0 *)arg0)->unk_16 = D_84186E44;
    ((unk_3ADCA0 *)arg0)->unk_18 = D_84186E48[index];
}

void BattleUi_InitRosterHintLayout(u8 *arg0) {
    u8 temp_v0;
    u8 **temp_v1;
    s32 temp_a1;
    s32 temp_a1_2;

    temp_v0 = arg0[1];
    temp_v1 = &((u8 **)&sBattleTeams)[temp_v0];
    temp_a1 = temp_v0 * 2;
    if ((*temp_v1)[2] == 1) {
        temp_a1_2 = temp_v0 * 2;
        *(u16 *)(arg0 + 0xA) = *(u16 *)((u8 *)sRosterHint1v1BaseX + temp_a1_2);
        if ((*temp_v1)[8] < 4) {
            *(u16 *)(arg0 + 0xC) = *(u16 *)((u8 *)D_84186E50 + temp_a1_2);
        } else {
            *(u16 *)(arg0 + 0xC) = *(u16 *)((u8 *)D_84186E54 + temp_a1_2);
        }
        ((unk_3ADCA0 *)arg0)->unk_0E = D_84186E60;
        ((unk_3ADCA0 *)arg0)->unk_10 = D_84186E38;
        ((unk_3ADCA0 *)arg0)->unk_12 = D_84186E6C;
        ((unk_3ADCA0 *)arg0)->unk_14 = *(s16 *)((u8 *)D_84186E70 + temp_a1_2);
        *(s16 *)(arg0 + 0x16) = D_84186E74;
        *(s16 *)(arg0 + 0x18) = *(s16 *)((u8 *)D_84186E78 + temp_a1_2);
        return;
    }
    *(u16 *)(arg0 + 0xA) = *(u16 *)((u8 *)sRosterHintCoopBaseX + temp_a1);
    *(u16 *)(arg0 + 0xC) = *(u16 *)((u8 *)D_84186E5C + temp_a1);
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186E64;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186E68;
    ((unk_3ADCA0 *)arg0)->unk_12 = D_84186E7C;
    ((unk_3ADCA0 *)arg0)->unk_14 = D_84186E80;
    *(s16 *)(arg0 + 0x16) = D_84186E84;
    *(s16 *)(arg0 + 0x18) = D_84186E88;
}

void BattleUi_InitTurnTimerLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sTurnTimerBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186E90[index];
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186E94;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186E98;
}

void BattleUi_InitMatchTimerLayout(u8 *arg0) {
    *(u16 *)(arg0 + 0xA) = sMatchTimerBaseX;
    *(u16 *)(arg0 + 0xC) = D_84186EA8;
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186EAC;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186EB0;
}

void BattleUi_InitTrainerPortraitLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sTrainerPortraitBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186E20;
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186E24;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186E28;
}

void BattleUi_InitAuxBackdropLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sAuxBackdropBaseX[index];
    *(u16 *)(arg0 + 0xC) = D_84186EF4[index];
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186EF8;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186EFC;
}

extern u16 sReplayBadgeBaseX, D_84186EDC;

void BattleUi_InitReplayBadgeLayout(u8 *arg0) {
    *(u16 *)(arg0 + 0xA) = sReplayBadgeBaseX;
    *(u16 *)(arg0 + 0xC) = D_84186EDC;
}

extern u16 sDemoLogoBaseX, D_84186EE4;

void BattleUi_InitDemoLogoLayout(u8 *arg0) {
    *(u16 *)(arg0 + 0xA) = sDemoLogoBaseX;
    *(u16 *)(arg0 + 0xC) = D_84186EE4;
}

extern u16 sDemoMarqueeBaseX, D_84186EEC;

void BattleUi_InitDemoMarqueeLayout(u8 *arg0) {
    *(u16 *)(arg0 + 0xA) = sDemoMarqueeBaseX;
    *(u16 *)(arg0 + 0xC) = D_84186EEC;
}

void BattleUi_InitWidgetLayout(u8 *arg0, s32 arg1) {
    switch (arg0[0]) {
    case 0: BattleUi_InitNameplateLayout(arg0); break;
    case 1: BattleUi_InitHpBoxLayout(arg0); break;
    case 2: BattleUi_InitPortraitLayout(arg0); break;
    case 3: BattleUi_InitPokeBallRowLayout(arg0); break;
    case 4: BattleUi_InitCommandButtonLayout(arg0, 0); break;
    case 5: BattleUi_InitCommandButtonLayout(arg0, 1); break;
    case 6: BattleUi_InitCommandButtonLayout(arg0, 2); break;
    case 7: BattleUi_InitCommandButtonLayout(arg0, arg0[1]); break;
    case 8: BattleUi_InitCommandButtonLayout(arg0, arg0[1] ? 2 : (arg1 ? 0 : 1)); break;
    case 9: BattleUi_InitMoveMenuLayout(arg0); break;
    case 10: BattleUi_InitMoveDetailLayout(arg0); break;
    case 11: BattleUi_InitSmallRosterLayout(arg0); break;
    case 12: BattleUi_InitFullRosterLayout(arg0); break;
    case 13: BattleUi_InitMonDetailLayout(arg0); break;
    case 14:
    case 15:
        BattleUi_InitDialogLayout(arg0);
        break;
    case 16:
    case 17:
        BattleUi_InitMessageBoxLayout(arg0);
        break;
    case 19: BattleUi_InitMoveHintLayout(arg0); break;
    case 20: BattleUi_InitRosterHintLayout(arg0); break;
    case 21: BattleUi_InitMatchTimerLayout(arg0); break;
    case 22: BattleUi_InitTurnTimerLayout(arg0); break;
    case 18: BattleUi_InitTrainerPortraitLayout(arg0); break;
    case 28: BattleUi_InitAuxBackdropLayout(arg0); break;
    case 25: BattleUi_InitReplayBadgeLayout(arg0); break;
    case 26: BattleUi_InitDemoLogoLayout(arg0); break;
    case 27: BattleUi_InitDemoMarqueeLayout(arg0); break;
    }
}

void BattleUi_InitBattleHpBoxLayout(u8 *arg0) {
    u8 index = arg0[1];
    *(u16 *)(arg0 + 0xA) = sSideBoxBaseX[index];
    *(u16 *)(arg0 + 0xC) = sNameplateBaseY[0];
    ((unk_3ADCA0 *)arg0)->unk_0E = D_84186BB4;
    ((unk_3ADCA0 *)arg0)->unk_10 = D_84186BC8;
}

void BattleUi_InitBattlePhaseLayout(u8 *arg0) {
    switch (arg0[0]) {
        case 1:
            BattleUi_InitBattleHpBoxLayout(arg0);
            break;
        case 0x10:
        case 0x11:
            BattleUi_InitMessageBoxLayout(arg0);
            break;
        case 0x12:
            return;
        default:
            return;
    }
}

void BattleUi_SetWidgetColor(u8 *arg0, u8 *arg1) {
    arg0[0x22] = arg1[0];
    arg0[0x23] = arg1[1];
    arg0[0x24] = arg1[2];
    arg0[0x25] = 0xFF;
}

extern u8 BattleHud_GetSideControllerPort(u8, u8);
void BattleUi_UpdateElementColor(u8 *element, s32 palette_index) {
    switch (element[0]) {
    case 0:
        BattleUi_SetWidgetColor(element, sNameplatePortRgbTable + BattleHud_GetSideControllerPort(element[1], element[2]) * 3);
        break;
    case 1:
    case 2:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 28:
        BattleUi_SetWidgetColor(element, sPanelPortRgbTable + BattleHud_GetSideControllerPort(element[1], element[2]) * 3);
        break;
    case 16:
    case 17:
        BattleUi_SetWidgetColor(element, sPanelPortRgbTable + element[2] * 3);
        break;
    case 4:
        BattleUi_SetWidgetColor(element, sAButtonHighlightRgb);
        break;
    case 5:
        BattleUi_SetWidgetColor(element, D_84186F6C);
        break;
    case 6:
        BattleUi_SetWidgetColor(element, D_84186F78);
        break;
    case 7:
    case 8:
        BattleUi_SetWidgetColor(element, D_84186F74);
        break;
    case 18:
    case 19:
    case 20:
    case 21:
    case 25:
    case 26:
        BattleUi_SetWidgetColor(element, sBattleUiWhiteRgb);
        break;
    case 22:
        BattleUi_SetWidgetColor(element, sTurnTimerStateRgbTable + palette_index * 3);
        break;
    }
}

void BattleUi_StartWidgetAnim(u8 *arg0, s32 arg1, u8 arg2) {
    switch (arg0[0]) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 18: case 19:
            arg0[9] = sHudSlideFadeAnimFrames + arg1 - arg0[9];
            break;
        case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 20:
            arg0[9] = sHudPanelOpenAnimFrames + arg1 - arg0[9] + 1;
            if (arg2 == 10) {
                if (sHudPanelOpenAnimFrames < arg0[9]) {
                    arg0[9] = sHudPanelOpenAnimFrames;
                }
            } else if (sHudPanelCloseAnimFrames < arg0[9]) {
                arg0[9] = sHudPanelCloseAnimFrames;
            }
            break;
        case 23:
            arg0[9] = sScreenWipeAnimFrames + arg1;
            break;
        case 24:
            arg0[9] = 32;
            break;
        default:
            arg0[9] = sHudSlideFadeAnimFrames + arg1;
            break;
    }
    arg0[3] = arg2;
}


void BattleUi_OffsetWidgetOffscreen(u8 *arg0, u8 arg1) {
    s32 var0;
    s32 var1;

    var0 = (arg1 == 0xF) ? 1 : -1;
    var1 = (arg0[1] != 0) ? 1 : -1;
    switch (arg0[0]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 16:
    case 17:
    case 18:
        ((unk_3ADCA0 *)arg0)->unk_0A += sHudHorizontalSlideDist * var0 * var1;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        ((unk_3ADCA0 *)arg0)->unk_0C += sHudVerticalSlideDist * var0 * var1;
        break;
    }
}

extern void BattleUi_UpdateElementColor(u8 * , s32);
extern void BattleUi_StartWidgetAnim(u8 * , s32, u8);
extern void BattleUi_OffsetWidgetOffscreen(u8 * , u8);
void BattleUi_ApplyWidgetCommand(u8 * arg0, u8 arg1, u32 arg2) {
  if (arg0 == NULL) return;
  switch (arg1) {
  case 1:
    BattleUi_InitWidgetLayout(arg0, arg2);
    break;
  case 2:
    BattleUi_InitBattlePhaseLayout(arg0);
    break;
  case 3:
    BattleUi_UpdateElementColor(arg0, arg2);
    break;
  case 4:
    arg0[8] |= arg2;
    break;
  case 5:
    arg0[8] &= ~arg2;
    break;
  case 6:
    arg0[1] = arg2;
    break;
  case 7:
    ((unk_3ADCA0 *)arg0)->unk_04 = arg2;
    break;
  case 8:
    arg0[2] = arg2;
    break;
  case 9:
    arg0[9] = 0;
    arg0[3] = 0;
    break;
  case 10:
  case 13:
    BattleUi_StartWidgetAnim(arg0, arg2, arg1);
    arg0[8] &= 0xFFF7;
    break;
  case 11:
  case 12:
    BattleUi_StartWidgetAnim(arg0, arg2, arg1);
    arg0[8] |= 8;
    break;
  case 14:
    BattleUi_OffsetWidgetOffscreen(arg0, arg1);
    break;
  case 15:
    BattleUi_OffsetWidgetOffscreen(arg0, arg1);
    break;
  case 16:
    arg0[3] = arg1;
    if (arg2 >= 8) arg0[9] = 7;
    else arg0[9] = arg2;
    break;
  case 17:
    arg0[3] = arg1;
    arg0[9] = sHpBoxFlashAnimFrames;
    break;
  default:
    break;
  }
}

extern u8 *BattleUi_GetWidget(u8, u8, u8);
extern void BattleUi_ApplyWidgetCommand(u8 *, u8, u32);
void BattleHud_SendWidgetCommand(u8 arg0, u8 arg1, u8 arg2, u8 arg3, s32 arg4) {
    BattleUi_ApplyWidgetCommand(BattleUi_GetWidget(arg0, arg1, arg2), arg3, arg4);
}

void BattleUi_StepWidgetAlpha(u8 *arg0, u8 arg1, s16 arg2) {
    if (arg2 > 0) {
        arg0[0x25] = ((arg1 - arg0[9]) * 0xFF + 0xFF) / arg1;
        if (arg2 == arg0[9]) arg0[8] &= ~2;
    } else if (arg2 < 0) {
        arg0[0x25] = (arg0[9] * 0xFF) / arg1;
        if (-arg2 == arg0[9]) arg0[8] |= 2;
    } else arg0[8] &= ~2;
}

extern void BattleUi_StepWidgetAlpha(u8 *arg0, u8 arg1, s16 arg2);
void BattleUi_StepHorizontalSlide(u8 *arg0, s16 arg1, s16 arg2, u8 arg3, s16 arg4)
{
    s32 direction;
    s32 sign;
    s32 value;

    value = arg0[1];
    direction = value ? -1 : 1;
    if (arg1 > 0) {
        sign = 1;
    } else {
        sign = -1;
    }
    value = arg3;
    if (value >= arg0[9]) {
        arg0[8] &= ~1;
        if (arg2 < 0) {
            ((unk_3ADCA0 *)arg0)->unk_0A += sign * direction * sHorizSlideEaseStepsBase1[arg0[9]];
        } else if (arg2 > 0) {
            ((unk_3ADCA0 *)arg0)->unk_0A += sign * direction * sHorizSlideEaseSteps[value + arg0[9] * -1];
        } else {
            ((unk_3ADCA0 *)arg0)->unk_0A += arg1 * direction / value;
        }
        BattleUi_StepWidgetAlpha(arg0, arg3, arg4);
    }
}

/* mkdraft:BattleUi_StepVerticalSlide begin */

void BattleUi_StepVerticalSlide(u8 *arg0, s16 arg1, s16 arg2, u8 arg3, s16 arg4)
{
    s32 direction;
    s32 sign;
    s32 value;

    value = arg0[1];
    direction = value ? -1 : 1;
    if (arg1 > 0) {
        sign = 1;
    } else {
        sign = -1;
    }
    value = arg3;
    if (value >= arg0[9]) {
        arg0[8] &= ~1;
        if (arg2 < 0) {
            ((unk_3ADCA0 *)arg0)->unk_0C += sign * direction * sVertSlideEaseStepsBase1[arg0[9]];
        } else if (arg2 > 0) {
            ((unk_3ADCA0 *)arg0)->unk_0C += sign * direction * sVertSlideEaseSteps[value + arg0[9] * -1];
        } else {
            ((unk_3ADCA0 *)arg0)->unk_0C += arg1 * direction / value;
        }
        BattleUi_StepWidgetAlpha(arg0, arg3, arg4);
    }
}
/* mkdraft:BattleUi_StepVerticalSlide end */

void BattleUi_StepMoveMenuSpread(void *arg0, s16 arg1, u8 arg2, s16 arg3) {
    u8 index;
    if (arg2 < ((u8 *)arg0)[9]) return;
    index = (arg1 > 0) ? (arg2 - ((u8 *)arg0)[9]) : (((u8 *)arg0)[9] - 1);
    ((unk_3ADCA0 *)arg0)->unk_12 = sMoveMenuPillOffsetX + sMoveMenuSpreadEaseX[index];
    *(s16 *)((u8 *)arg0 + 0x18) = ((s16 *)&D_84186C3C)[1] + sMoveMenuSpreadEaseY[index];
    *(s16 *)((u8 *)arg0 + 0x1A) = ((s16 *)&sMoveMenuPillOffsetX)[2] - sMoveMenuSpreadEaseX[index];
    *(s16 *)((u8 *)arg0 + 0x20) = ((s16 *)&D_84186C3C)[3] - sMoveMenuSpreadEaseY[index];
    ((u8 *)arg0)[8] &= 0xFFFE;
    BattleUi_StepWidgetAlpha(arg0, arg2, arg3);
}

/* mkdraft:BattleUi_StepPanelZoom begin */
extern void BattleUi_InitWidgetLayout(u8 *, s32);
extern void BattleUi_StepWidgetAlpha(u8 *, u8, s16);


void BattleUi_StepPanelZoom(u8 *arg0, s16 arg1, u8 arg2, u8 arg3, s32 arg4) {
    if (arg3 >= arg0[9]) {
        s16 divisor = 30;
        s16 x_step;
        s16 y_step;
        u8 step_count;

        BattleUi_InitWidgetLayout(arg0, 0);
        x_step = *(s16 *)(arg0 + 14) / divisor;
        y_step = *(s16 *)(arg0 + 16) / divisor;
        if (arg2 < arg0[9]) {
            if (arg1 > 0) {
                step_count = arg0[9] - arg2;
            } else {
                step_count = arg3 - arg0[9] + 1;
            }
            ((unk_3ADCA0 *)arg0)->unk_0A += x_step * step_count;
            ((unk_3ADCA0 *)arg0)->unk_0C += y_step * step_count;
            *(s16 *)(arg0 + 14) -= x_step * step_count * 2;
            *(s16 *)(arg0 + 16) -= y_step * step_count * 2;
        }
        arg0[8] &= ~1;
        BattleUi_StepWidgetAlpha(arg0, arg3, arg4);
    }
}
/* mkdraft:BattleUi_StepPanelZoom end */

// Sets the rectangle of the record at arg0 (x, y, width, height as s16 at 0xA, 0xC, 0xE and
// 0x10) from the width and height that Texture_GetWidth and Texture_GetHeight read from entry 0 of
// resource 343 (ResourceManager_GetTexture), shifted by a step taken from byte 9 (counted from 1 when
// arg1 > 0, back from sScreenWipeAnimFrames otherwise). The shift count is step + 30, which sllv takes
// modulo 32, so a step of 2 or more scales by 2^(step - 2). The width is multiplied by arg2
// (BattleUi_StepWipeClose and BattleUi_StepWipeOpen pass 1.33f) and the rectangle is centered on the 320x240
// screen.
void BattleUi_StepIrisWipe(void *arg0, s16 arg1, f32 arg2) {
    u8 step;
    u16 *image;
    u16 width;
    s32 height;
    s32 scaledWidth;

    if (arg1 > 0) {
        step = ((u8 *)arg0)[9] - 1;
    } else {
        step = sScreenWipeAnimFrames - ((u8 *)arg0)[9];
    }
    image = ResourceManager_GetTexture(343, 0);
    width = Texture_GetWidth(image);
    height = Texture_GetHeight(image);
    if (step > 0) {
        scaledWidth = width << (step + 30);
    } else {
        scaledWidth = 0;
    }
    *(s16 *)((u8 *)arg0 + 0xE) = (f32)scaledWidth * arg2;
    if (step > 0) {
        *(s16 *)((u8 *)arg0 + 0x10) = (u16)height << (step + 30);
    } else {
        *(s16 *)((u8 *)arg0 + 0x10) = 0;
    }
    ((u8 *)arg0)[0x25] = 0xFF;
    ((u8 *)arg0)[0x22] = 0;
    ((u8 *)arg0)[0x23] = 0;
    ((u8 *)arg0)[0x24] = 0;
    ((u8 *)arg0)[8] &= ~3;
    ((unk_3ADCA0 *)arg0)->unk_0A = (320 - *(s16 *)((u8 *)arg0 + 0xE)) / 2;
    ((unk_3ADCA0 *)arg0)->unk_0C = (240 - *(s16 *)((u8 *)arg0 + 0x10)) / 2;
}

void BattleUi_StepHorizontalWipe(void *arg0, s16 arg1) {
    s32 var_v0;

    if (arg1 > 0) {
        var_v0 = sScreenWipeAnimFrames - ((unk_3ADCA0 *)arg0)->unk_09;
    } else {
        var_v0 = ((unk_3ADCA0 *)arg0)->unk_09 - 1;
    }
    ((unk_3ADCA0 *)arg0)->unk_0A = (s16) ((var_v0 * 0xC5) / 6 - 0x25);
    ((unk_3ADCA0 *)arg0)->unk_0C = 0;
    *(s16 *)((u8 *)arg0 + 0xE) = (s16) (0x140 - (((unk_3ADCA0 *)arg0)->unk_0A << 1));
    *(s16 *)((u8 *)arg0 + 0x10) = 0xF0;
    ((unk_3ADCA0 *)arg0)->unk_22 = 0;
    ((unk_3ADCA0 *)arg0)->unk_23 = 0;
    ((unk_3ADCA0 *)arg0)->unk_24 = 0;
    ((unk_3ADCA0 *)arg0)->unk_25 = 0xFF;
    ((unk_3ADCA0 *)arg0)->unk_08 = ((unk_3ADCA0 *)arg0)->unk_08 & 0xFFFC;
}

void BattleUi_StepVerticalWipe(void *arg0, s16 arg1) {
    s32 var_v0;

    if (arg1 > 0) {
        var_v0 = sScreenWipeAnimFrames - ((unk_3ADCA0 *)arg0)->unk_09;
    } else {
        var_v0 = ((unk_3ADCA0 *)arg0)->unk_09 - 1;
    }
    ((unk_3ADCA0 *)arg0)->unk_0C = (s16) ((var_v0 * 0xB8) / 6 - 0x1E);
    ((unk_3ADCA0 *)arg0)->unk_0A = 0;
    *(s16 *)((u8 *)arg0 + 0xE) = 0x140;
    *(s16 *)((u8 *)arg0 + 0x10) = (s16) (0xF0 - (((unk_3ADCA0 *)arg0)->unk_0C << 1));
    ((unk_3ADCA0 *)arg0)->unk_22 = 0;
    ((unk_3ADCA0 *)arg0)->unk_23 = 0;
    ((unk_3ADCA0 *)arg0)->unk_24 = 0;
    ((unk_3ADCA0 *)arg0)->unk_25 = 0xFF;
    ((unk_3ADCA0 *)arg0)->unk_08 = ((unk_3ADCA0 *)arg0)->unk_08 & 0xFFFC;
}

extern void BattleUi_StepIrisWipe(void *, s16, f32);
extern void BattleUi_StepHorizontalWipe(void *, s16);
extern void BattleUi_StepVerticalWipe(void *, s16);
void BattleUi_StepWipeClose(void *arg0) {
    s32 temp_v0;

    if (sScreenWipeAnimFrames >= ((unk_3ADCA0 *)arg0)->unk_09) {
        temp_v0 = ((unk_3ADCA0 *)arg0)->unk_04;
        switch (temp_v0) {
        case 0:
            BattleUi_StepIrisWipe(arg0, 1, 1.33f);
            return;
        case 1:
            BattleUi_StepHorizontalWipe(arg0, 1);
            return;
        case 2:
            BattleUi_StepVerticalWipe(arg0, 1);
            break;
        }
    }
}

extern void BattleUi_StepIrisWipe(void *, s16, f32);
extern void BattleUi_StepHorizontalWipe(void *, s16);
extern void BattleUi_StepVerticalWipe(void *, s16);
void BattleUi_StepWipeOpen(void *arg0) {
    s32 temp_v0;

    if (sScreenWipeAnimFrames >= ((unk_3ADCA0 *)arg0)->unk_09) {
        temp_v0 = ((unk_3ADCA0 *)arg0)->unk_04;
        switch (temp_v0) {
        case 0:
            BattleUi_StepIrisWipe(arg0, -1, 1.33f);
            return;
        case 1:
            BattleUi_StepHorizontalWipe(arg0, -1);
            return;
        case 2:
            BattleUi_StepVerticalWipe(arg0, -1);
            break;
        }
    }
}

/* mkdraft:BattleUi_StepEndBannerReveal begin */

// Sets the element's x and y (0xA and 0xC) from sEndBannerBaseX and D_84186ED4, fills the four s16
// values at 0x12, 0x16, 0x1A and 0x1E, then clears bit 0 of the flags byte at 8. BattleUi_StepShowAnimation
// calls this for state 24.
//
// The four values come from the s16 table at sEndBannerRevealRamp, which the function copies onto the
// stack first. The lookup value is the step byte at offset 9 plus 0 (first pass) or 6 (second
// pass): 22..31 and 19..28 select entry value - 22 and value - 19, values at or above 32 and 29
// select entry 10, and values below 22 and 19 select entry 0. The copy holds ten entries (entry
// 0 is 0, entries 1..9 rise from 0x3C to 0x13D), and the fields are written in the order 0x1E,
// 0x1A, 0x16, 0x12: the loop's offset starts at 12 and drops by 8 while the index rises by 6,
// so the second pass writes the lower pair.
//!bug: the clamp value 10 is one s16 past the ten copied entries, so those writes read the
// stack word above the copy instead of entry 10 of sEndBannerRevealRamp (which is 0 in the retail data).


void BattleUi_StepEndBannerReveal(u8 *arg0) {
    union SavedTable {
        s32 words[5];
        s16 entries[10];
    };
    s32 offset;
    s32 index;
    union SavedTable saved_table = *(union SavedTable *)&sEndBannerRevealRamp;
    s32 value;
    s32 entry;

    *(u16 *)(arg0 + 0xA) = sEndBannerBaseX;
    *(u16 *)(arg0 + 0xC) = D_84186ED4;
    for (offset = 12, index = 0; index != 12; index += 6, offset -= 8) {
        value = arg0[9] + index;
        if (value >= 32) {
            entry = 10;
        } else if (value >= 22) {
            entry = value - 22;
        } else {
            entry = 0;
        }
        *(s16 *)(arg0 + offset + 0x12) = saved_table.entries[entry];
        value = arg0[9] + index;
        if (value >= 29) {
            entry = 10;
        } else if (value >= 19) {
            entry = value - 19;
        } else {
            entry = 0;
        }
        *(s16 *)(arg0 + offset + 0xE) = saved_table.entries[entry];
    }

    arg0[8] &= ~1;
}
/* mkdraft:BattleUi_StepEndBannerReveal end */

/* mkdraft:BattleUi_StepShowAnimation begin */
extern void BattleUi_StepPanelZoom(u8 *, s16, u8, u8, s32);


void BattleUi_StepShowAnimation(u8 *arg0) {
    switch (arg0[0]) {
    case 0:
    case 1:
    case 2:
    case 3:
        BattleUi_StepHorizontalSlide(arg0, sHudHorizontalSlideDist, -1, sHudSlideFadeAnimFrames, 0);
        break;
    case 18:
        BattleUi_StepHorizontalSlide(arg0, sHudHorizontalSlideDist, 0, sHudSlideFadeAnimFrames, 1);
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        BattleUi_StepVerticalSlide(arg0, sHudVerticalSlideDist, 0, sHudSlideFadeAnimFrames, 1);
        break;
    case 9:
        BattleUi_StepMoveMenuSpread(arg0, 1, sHudSlideFadeAnimFrames, (s16)sHudSlideFadeAnimFrames);
        break;
    case 10:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        BattleUi_StepPanelZoom(arg0, 1, sHudPanelOpenAnimFrames - sHudPanelCloseAnimFrames, sHudPanelOpenAnimFrames, sHudPanelOpenAnimFrames - sHudPanelCloseAnimFrames);
        break;
    case 11:
    case 12:
        BattleUi_StepPanelZoom(arg0, 1, sHudPanelOpenAnimFrames - sHudPanelCloseAnimFrames, sHudPanelOpenAnimFrames, sHudPanelOpenAnimFrames);
        break;
    case 19:
        arg0[8] &= ~1;
        BattleUi_StepWidgetAlpha(arg0, sHudSlideFadeAnimFrames, 1);
        break;
    case 21:
    case 22:
        arg0[8] &= ~1;
        BattleUi_StepWidgetAlpha(arg0, sHudSlideFadeAnimFrames, (s16)sHudSlideFadeAnimFrames);
        break;
    case 20:
        arg0[8] &= ~1;
        BattleUi_StepWidgetAlpha(arg0, sHudPanelOpenAnimFrames, 1);
        break;
    case 23:
        BattleUi_StepWipeClose(arg0);
        break;
    case 24:
        BattleUi_StepEndBannerReveal(arg0);
        break;
    }
}
/* mkdraft:BattleUi_StepShowAnimation end */

extern void BattleUi_StepPanelZoom(u8 *, s16, u8, u8, s32);

void BattleUi_StepHideAnimation(u8 *arg0) {
    switch (arg0[0]) {
    case 0:
    case 1:
    case 2:
    case 3:
        BattleUi_StepHorizontalSlide(arg0, -sHudHorizontalSlideDist, 1, sHudSlideFadeAnimFrames, 0);
        break;
    case 18:
        BattleUi_StepHorizontalSlide(arg0, -sHudHorizontalSlideDist, 0, sHudSlideFadeAnimFrames, -1);
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        BattleUi_StepVerticalSlide(arg0, -sHudVerticalSlideDist, 0, sHudSlideFadeAnimFrames, -sHudSlideFadeAnimFrames);
        break;
    case 9:
        BattleUi_StepMoveMenuSpread(arg0, -1, sHudSlideFadeAnimFrames, -sHudSlideFadeAnimFrames);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        BattleUi_StepPanelZoom(arg0, -1, 0, sHudPanelCloseAnimFrames, -sHudPanelCloseAnimFrames);
        break;
    case 19:
        arg0[8] &= ~1;
        BattleUi_StepWidgetAlpha(arg0, sHudSlideFadeAnimFrames, -sHudSlideFadeAnimFrames);
        break;
    case 21:
    case 22:
        arg0[8] &= ~1;
        BattleUi_StepWidgetAlpha(arg0, sHudSlideFadeAnimFrames, -1);
        break;
    case 20:
        arg0[8] &= ~1;
        BattleUi_StepWidgetAlpha(arg0, sHudPanelCloseAnimFrames, -sHudPanelCloseAnimFrames);
        break;
    case 23:
        BattleUi_StepWipeOpen(arg0);
        break;
    }
}

extern void BattleUi_StepVerticalSlide(u8 *, s16, s16, u8, s16);

void BattleUi_StepSubMenuOutAnimation(u8 *arg0) {
    switch (arg0[0]) {
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        BattleUi_StepVerticalSlide(arg0, sHudVerticalSlideDist, 0, sHudSlideFadeAnimFrames, -sHudSlideFadeAnimFrames);
        break;
    }
}

extern void BattleUi_StepVerticalSlide(u8 *, s16, s16, u8, s16);

void BattleUi_StepSubMenuInAnimation(void *arg0) {
    switch (*(u8 *)arg0) {
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        BattleUi_StepVerticalSlide(arg0, -(s16)sHudVerticalSlideDist, 0, sHudSlideFadeAnimFrames, 1);
    }
}

void BattleUi_StepHpBoxShake(u8 *arg0) {
    u8 value = arg0[9];
    if (arg0[0] == 1) {
        BattleUi_InitBattlePhaseLayout(arg0);
        if (value >= 2) {
            ((unk_3ADCA0 *)arg0)->unk_0A += value * (((value & 1) << 1) - 1);
        }
    }
}

void BattleUi_StepHpBoxFlash(u8 *arg0) {
    s32 temp_v1;

    temp_v1 = BattleHud_GetSideControllerPort((*(u8 *)((u8 *)(arg0) + (1))), (*(u8 *)((u8 *)(arg0) + (2)))) & 0xFF;
    if ((*(u8 *)((u8 *)(arg0) + (0))) == 1) {
        if (((s32) (*(u8 *)((u8 *)(arg0) + (9))) / 4) & 1) {
            BattleUi_SetWidgetColor(arg0, sBattleUiWhiteRgb);
            return;
        }
        BattleUi_SetWidgetColor(arg0, (temp_v1 * 3) + sPanelPortRgbTable);
    }
}

extern void BattleSelection_SetSideUiReady(u8, s32);
void BattleUi_UpdateWidget(void *arg0) {
    u8 *state = arg0;

    if (state[9] == 0) {
        return;
    }
    switch (state[3]) {
        case 10:
            BattleUi_StepShowAnimation(state);
            break;
        case 11:
            BattleUi_StepHideAnimation(state);
            break;
        case 12:
            BattleUi_StepSubMenuOutAnimation(state);
            break;
        case 13:
            BattleUi_StepSubMenuInAnimation(state);
            break;
        case 16:
            BattleUi_StepHpBoxShake(state);
            break;
        case 17:
            BattleUi_StepHpBoxFlash(state);
            break;
    }
    if (state[8] & 4) {
        BattleSelection_SetSideUiReady(state[1], 0);
    }
    if (--state[9] == 0) {
        state[3] = 0;
        if (state[8] & 8) {
            state[8] |= 1;
            state[8] &= ~8;
        }
    }
}

extern void BattleSelection_SetSideUiReady(u8 arg0, s32 arg1);
void BattleHud_UpdateAllWidgets(void) {
    u8 *p;
    u8 *end;
    u8 *next;
    BattleSelection_SetSideUiReady(0, 1);
    BattleSelection_SetSideUiReady(1, 1);
    p = (u8 *)sBattleHudWidgets; end = sBattleHudOpaDecalDL;
    do { BattleUi_UpdateWidget(p); next = p + 0x28; p = next; } while (p != end);
}

void BattleHud_Init(u8 arg0) {
    s32 offset;

    sBattleHudFontHandle = Font_Init(3, 0);
    BattleUi_LoadHudTextBanks(arg0);
    BattleUi_LoadHudTextures(arg0);
    BattleUi_ComputeQuitOptionLayout();
    // For each of the 52 0x28-byte entries at sBattleHudWidgets: BattleUi_InitWidgetLayout,
    // BattleUi_UpdateElementColor, then set bits 0 and 1 of byte 8.
    offset = 0;
    do {
        BattleUi_InitWidgetLayout(&((u8 *)sBattleHudWidgets)[offset], 0);
        BattleUi_UpdateElementColor(&((u8 *)sBattleHudWidgets)[offset], 0);
        offset += 0x28;
        ((u8 *)sBattleHudWidgets)[offset - 0x20] |= 1;
        ((u8 *)sBattleHudWidgets)[offset - 0x20] |= 2;
    } while (offset != 52 * 0x28); // sBattleHudOpaDecalDL ends the array
    if (arg0 != 0 && func_800061EC() == 0) {
        sDemoMarqueeWrapWidth = Font_MeasureTextExtent(2, -1, Text_GetString(22, 0)) + 80;
        ((u8 *)sBattleHudWidgets)[0x788] &= ~1;
        ((u8 *)sBattleHudWidgets)[0x788] &= ~2;
    }
}

void BattleHud_SwapToEndBannerTextures(void) {
    func_8004C948(0x7A);
    func_8004C948(0x22);
    func_8004C948(0x1F);
    func_8004C948(0x21);
    func_8004C948(0x20);
    func_8004C948(0x23);
    func_8004C948(0x1E);
    func_8004C948(0x24);
    ResourceManager_LoadTextureFile(0x131);
}

u8 BattleHud_GetDetailPartnerSlot(u8 arg0) {
    return sMonDetailPartnerSlots[arg0 * 40];
}

extern u8 *BattleUi_GetWidget(u8, u8, u8);
s32 BattleHud_GetWidgetValue(u8 arg0, u8 arg1, u8 arg2) {
    return *(s32 *)(BattleUi_GetWidget(arg0, arg1, arg2) + 4);
}

s32 BattleHud_TestWidgetFlags(u8 arg0, u8 arg1, u8 arg2, u8 arg3) {
    u8 *value;
    value = BattleUi_GetWidget(arg0, arg1, arg2);
    return (value[8] & arg3) != 0;
}

s32 func_84148510(u8 *arg0) {
    return 0;
}
