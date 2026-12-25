#include "global.h"
#include "enhancements/hue_choice.h" // PORT: hue choice / LZ shiny (an enhancement)
#include "fragment30_globals.h"
void func_88002720(s16 *arg0, u16 arg1, F29TextMask *arg2); // PORT: as defined in fragment29_168330.c
#include "fragment30_globals.h"
#include "controller.h"
#include "fragment37.h"

/* PORT: the 0x3C8-byte state at D_88804050 keeps its scalar fields at their N64 offsets (n64[]); the two window slot
 * pointers the N64 keeps at 0x1C and 0x20 go at the end. */
typedef struct Lab37State {
    u8 n64[0x3C8];
    LabWindowNode *windows[2]; // N64 0x1C and 0x20
    void *preview;             // N64 0x08: ModelPreview_Create
    u8 *previewPixels;         // N64 0x0C: ModelPreview_Render (the preview's rendered image)
    void (*close)(void);       // N64 0x54
    void *textures[18];        // N64 0x360..0x3A4: ResourceManager_GetTexture(0x14C, 0..17)
    void (*swap)(s8, s8, u16); // N64 0x58: called with the two picked slots (the byte at 0x5C follows it)
    F29TextMask mask;          // N64 0x3A8 (enabled) and 0x3AC (flags, pointing at the picked-slot flags at 0x3B0): func_88002720 reads it as a host F29TextMask
} Lab37State;
#define LAB37 ((Lab37State *)D_88804050)

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s8* HAL_Strcpy(s8*, s8*);
void Input_SetRepeatController(void *); // PORT: a pointer
s32 Font_MeasureTextExtent(s32, s32, const char*, ...);
// PORT: func_8004C54C is declared in port_types.h
s32 func_8004C594(s32, s32);
void* Text_FormatString(void*, s32, s32, s32);
s32 Pokemon_ExpForLevel(s32, u16);
s32* Item_GetName(u8);
s32 func_80064474(u8, u16);
void func_88000288(void*, s16, s16, s16, u8, u8, u8, u8);
void func_88005B60(s32, void*, void*, void*);



// PORT: main_pool_push_state is declared in main_pool.h
// PORT: Util_Malloc is declared in port_types.h
extern void ResourceManager_LoadTextureFile(s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void func_88004FF0(s32);
extern void func_8004C4B0(s32);
extern void *D_80128C64;
extern void *ModelPreview_Create(void *, s32, s32);
extern void ModelPreview_SetBackgroundCallback(void *, void *);
extern void func_88005714(void);
extern s32 Display_GetRefreshRate(void);
void func_88800020(void) {

    main_pool_push_state(0x504D494E);
    D_88804050 = Util_Malloc(sizeof(Lab37State)); // PORT: was 0x3C8
    ResourceManager_LoadTextureFile(0x14C);
    LAB37->textures[0] = ResourceManager_GetTexture(0x14C, 0); // PORT: host pointer (was the s32 at N64 0x360)
    LAB37->textures[1] = ResourceManager_GetTexture(0x14C, 1); // PORT: host pointer (was the s32 at N64 0x364)
    LAB37->textures[2] = ResourceManager_GetTexture(0x14C, 2); // PORT: host pointer (was the s32 at N64 0x368)
    LAB37->textures[3] = ResourceManager_GetTexture(0x14C, 3); // PORT: host pointer (was the s32 at N64 0x36C)
    LAB37->textures[4] = ResourceManager_GetTexture(0x14C, 4); // PORT: host pointer (was the s32 at N64 0x370)
    LAB37->textures[5] = ResourceManager_GetTexture(0x14C, 5); // PORT: host pointer (was the s32 at N64 0x374)
    LAB37->textures[6] = ResourceManager_GetTexture(0x14C, 6); // PORT: host pointer (was the s32 at N64 0x378)
    LAB37->textures[7] = ResourceManager_GetTexture(0x14C, 7); // PORT: host pointer (was the s32 at N64 0x37C)
    LAB37->textures[8] = ResourceManager_GetTexture(0x14C, 8); // PORT: host pointer (was the s32 at N64 0x380)
    LAB37->textures[9] = ResourceManager_GetTexture(0x14C, 9); // PORT: host pointer (was the s32 at N64 0x384)
    LAB37->textures[10] = ResourceManager_GetTexture(0x14C, 10); // PORT: host pointer (was the s32 at N64 0x388)
    LAB37->textures[11] = ResourceManager_GetTexture(0x14C, 11); // PORT: host pointer (was the s32 at N64 0x38C)
    LAB37->textures[12] = ResourceManager_GetTexture(0x14C, 12); // PORT: host pointer (was the s32 at N64 0x390)
    LAB37->textures[13] = ResourceManager_GetTexture(0x14C, 13); // PORT: host pointer (was the s32 at N64 0x394)
    LAB37->textures[14] = ResourceManager_GetTexture(0x14C, 14); // PORT: host pointer (was the s32 at N64 0x398)
    LAB37->textures[15] = ResourceManager_GetTexture(0x14C, 15); // PORT: host pointer (was the s32 at N64 0x39C)
    LAB37->textures[16] = ResourceManager_GetTexture(0x14C, 16); // PORT: host pointer (was the s32 at N64 0x3A0)
    LAB37->textures[17] = ResourceManager_GetTexture(0x14C, 17); // PORT: host pointer (was the s32 at N64 0x3A4)
    func_88004FF0(0x3A);
    func_8004C4B0(0x26);
    func_8004C4B0(0xE);
    func_8004C4B0(7);
    LAB37->preview = ModelPreview_Create(D_80128C64, 0x8A, 0x6E);
    *(u16 *)LAB37->preview &= 0xFFFD; // PORT: preview fields: host pointers (were N64 0x08 / 0x0C)
    ModelPreview_SetBackgroundCallback(LAB37->preview, func_88005714);
    D_88804050[0x51] = (s32)(16.0f * Display_GetRefreshRate() / 60.0f + ((Display_GetRefreshRate() * 16.0f / 60.0f > 0.0f) ? 0.5f : -0.5f));
    if (D_88804050[0x51] & 1) {
        D_88804050[0x51]++;
    }
}

// PORT: Util_Free is declared in port_types.h
// PORT: main_pool_pop_state is declared in main_pool.h
void func_888002DC(void) {
    Util_Free(D_88804050);
    main_pool_pop_state(0x504D494E);
}

s32 func_8880030C(void) {
    s32 result = 0;

    if (D_80087200->buttonsPressed & 1) {
        result = 1;
    } else if (D_80087200->buttonsPressed & 4) {
        result = 2;
    } else if (D_80087200->buttonsPressed & 2) {
        result = 3;
    }
    return result;
}

void func_88800354(void)
{
  unsigned int temp_a0;
  *((s32 *) (((u8 *) D_88804050) + 0)) = (s32) (*((s32 *) (((u8 *) D_88804050) + 4)));
  *((s8 *) (((u8 *) D_88804050) + 0x11)) = 2;
  *((s32 *) (((u8 *) D_88804050) + 0x14)) = 0;
  temp_a0 = *((s32 *) (((u8 *) D_88804050) + 0));
  if (temp_a0 == 1)
  {
    *((s8 *) (((u8 *) D_88804050) + 0x50)) = (s8) (((s32) (*((u8 *) (((u8 *) D_88804050) + 0x51)))) >> 1);
    return;
  }
  if (temp_a0 == 2)
  {
    Input_SetRepeatController(D_80087200);
  }
}

void func_888003CC(void) {
    *(s32 *)D_88804050 = 0;
    D_88804050[0x11] = 2;
}

/* mkdraft:func_888003EC begin */
extern s16 D_8800EF58;
extern void Audio_PlayCue(s32);
extern s32 func_8880030C(void);
extern void func_88004990(u8, u8);


void func_888003EC(void)
{
  u32 buttons;
  s32 item;
  u8 index;
  if ((*((s32 *) D_88804050)) == 1)
  {
    buttons = D_80087200->buttonsPressed;
    if (buttons & 0x4000)
    {
      Audio_PlayCue(*((s32 *) (D_88804050 + 0x358)));
      func_88004990(LAB37->windows[1]->id, 0);
      *((s32 *) (D_88804050 + 0x14)) = 1;
      D_88804050[0x50] = 0;
      *((s8 *) (D_88804050 + 0x26)) = -1;
    }
    else
      if (buttons & 0xF)
    {
      item = func_8880030C();
      index = item;
      if ((item == (*((s8 *) (D_88804050 + 0x26)))) || ((*((u8 *) ((D_880068B0 + item) + 2))) == 0))
      {
        Audio_PlayCue(*((s32 *) (D_88804050 + 0x35C)));
      }
      else
      {
        *((s8 *) (D_88804050 + 0x26)) = index;
        Audio_PlayCue(*((s32 *) (D_88804050 + 0x354)));
        D_88804050[0x50] = D_88804050[0x51] >> 1;
      }
    }
    D_88804050[0x50]++;
    if (D_88804050[0x50] < D_88804050[0x51])
    {
      return;
    }
    D_88804050[0x50] = 0;
  }
  else
    if ((*((s32 *) D_88804050)) == 2)
  {
    if (D_8800EF58 == 0)
    {
      buttons = D_80087200->buttonsPressed;
      if ((buttons & 0x1000) || ((buttons & 0x4000) && ((*((s8 *) (D_88804050 + 0x26))) == (-1))))
      {
        Audio_PlayCue(*((s32 *) (D_88804050 + 0x358)));
        func_88004990(LAB37->windows[1]->id, 0);
        *((s32 *) (D_88804050 + 0x14)) = 1;
        *((s8 *) (D_88804050 + 0x27)) = -1;
        *((s8 *) (D_88804050 + 0x26)) = *((s8 *) (D_88804050 + 0x27));
        return;
      }
      if ((buttons & 0x4000) && ((*((s8 *) (D_88804050 + 0x26))) != (-1)))
      {
        Audio_PlayCue(*((s32 *) (D_88804050 + 0x358)));
        *((s8 *) (D_88804050 + 0x11)) = 3;
        D_88804050[(*((s8 *) (D_88804050 + 0x26))) + 0x3B0] = 0;
        *((s8 *) (D_88804050 + 0x26)) = -1;
        return;
      }
      if (buttons & 0x8000)
      {
        if (D_880068B0[3] != 0)
        {
          if ((*((s8 *) (D_88804050 + 0x26))) == (-1))
          {
            unsigned int cursor;
            Audio_PlayCue(*((s32 *) (D_88804050 + 0x354)));
            *((s8 *) (D_88804050 + 0x11)) = 3;
            *((s8 *) (D_88804050 + 0x26)) = *((s16 *) (D_88804050 + 0x24));
            D_88804050[(*((s16 *) (D_88804050 + 0x24))) + 0x3B0] = 1;
            cursor = *((s16 *) (D_88804050 + 0x24));
            do
            {
              if (3 == (cursor ^ 0))
              {
                *((s16 *) (D_88804050 + 0x24)) = 0;
              }
              else
              {
                *((s16 *) (D_88804050 + 0x24)) = cursor + 1;
              }
              cursor = *((s16 *) (D_88804050 + 0x24));
            }
            while ((*((u8 *) ((D_88804050 + cursor) + 0x3B0))) != 0);
            return;
          }
          if ((*((s8 *) (D_88804050 + 0x27))) == (-1))
          {
            Audio_PlayCue(0x5D);
            Audio_PlayCue(0x63);
            *((s8 *) (D_88804050 + 0x11)) = 3;
            *((s8 *) (D_88804050 + 0x27)) = *((s16 *) (D_88804050 + 0x24));
 D_88804050[(*((s8 *) (D_88804050 + 0x26))) + 0x3B0] = 0; D_88804050[(*((s8 *) (D_88804050 + 0x27))) + 0x3B0] = 0;
            LAB37->swap(*((s8 *) (D_88804050 + 0x26)), *((s8 *) (D_88804050 + 0x27)), *((u16 *) (D_88804050 + 0x3B4)));
          }
        }
      }
      else
      {
        func_88002720((s16 *) (D_88804050 + 0x24), 4, &LAB37->mask);
      }
    }
  }
}
/* mkdraft:func_888003EC end */

/* mkdraft:func_88800714 begin */
struct Color88800DC0;
extern u8 *D_8800687C;
// PORT: D_88005FA0 is declared in fragment30_globals.h
extern s16 D_8800EF58;
extern struct Color88800DC0 *func_88000510(struct Color88800DC0 *, s8);
extern void func_880006E0(struct Color88800DC0 *);
extern void func_880006BC(void *);
// PORT: Text_GetString is declared in port_types.h
extern const char *Move_GetName(u8);
extern u8 Move_GetType(u8);
extern u8 Move_GetPower(u8);
extern u8 Move_GetAccuracy(u8);
extern char *Type_GetName(u8);
extern s32 Font_MeasureString(s32, s32, const char *); // PORT: returns a width (was declared s8 *), as in 47580.c
extern void Font_PrintfAligned(s32, s32, s32, const char *, ...);
extern void Font_ResetDrawState(void);
extern void Font_SetLineHeight(s32);
extern void Font_EndDraw(void);
extern void Font_SetActive(s32, s32);
extern s32 Font_DrawString(u8 *, s32, s32, const char *, s32);

// Draws the move summary panel: the move name (Text_GetString table 0x26), a 0..100
// value derived from Move_GetAccuracy(move) * 100 / 255, a color that func_88000510
// builds from Move_GetType(move) and func_880006E0 draws, and the effect string
// from Move_GetName(move). The move ID is read from the per-Pokemon move table
// (move IDs at +2, as in func_88800D34), indexed by the s8 at 0x26 of D_88804050
// for state 1 and by the s16 at 0x24 for state 2.


void func_88800714(void) {
    const char *sp44;
    u8 sp43;
    u8 sp40[3];
    u8 sp3F;
    u8 sp3E;

    sp44 = Text_GetString(0x26, 0x15);
    if (*(s32 *)D_88804050 == 1) {
        // FAKE: D_880068B0 is reached through `*(u8 **)&D_880068B0`, the pointer stored
        // at the symbol's address instead of the symbol's value. Both spellings name the
        // same pointer, but uopt only loads the table base before the index byte
        // (`lw t6,%lo(D_880068B0)`, then `lb t7,0x26(v1)`) with the address-of form;
        // diff score 430 without it (plain `D_880068B0` in both branches), 215 with it
        // in one branch only.
        sp43 = (*(s8 *)(D_88804050 + 0x26) + *(u8 **)&D_880068B0)[2];
    } else if (*(s32 *)D_88804050 == 2) {
        if (D_8800EF58 != 0) {
            return;
        }
        sp43 = (*(s16 *)(D_88804050 + 0x24) + *(u8 **)&D_880068B0)[2];
    }
    //!bug: only state 1 and state 2 assign sp43. Any other state falls through and the
    // test below reads the uninitialized stack slot (retail `lbu t5,0x43(sp)`).
    if (((s32)sp43 > 0) && ((s32)sp43 < 252)) {
        sp3E = Move_GetPower(sp43);
        Font_ResetDrawState();
        Font_SetLineHeight(0x14);
        func_880006BC(&D_88005FA0);
        Font_SetActive(4, 0);
        Font_DrawString(D_8800687C, 0x1BB, 0x103, sp44, 1);
        if ((sp3E == 0) || (sp3E == 1)) {
            Font_PrintfAligned(0x12F, 0x117, 0, "%s%s", Text_GetString(0x26, 0x16), Text_GetString(0x26, 0x18));
        } else {
            Font_PrintfAligned(0x12F, 0x117, 0, "%s%3d", Text_GetString(0x26, 0x16), (s32)sp3E);
        }
        Font_PrintfAligned(0x1AD, 0x117, 0, "%s%3d", Text_GetString(0x26, 0x17),
            (s32)(((f32)(Move_GetAccuracy(sp43) * 100) / 255.0f) +
                (((f32)(Move_GetAccuracy(sp43) * 100) / 255.0f) > 0.0f ? 0.5f : -0.5f)));
        Font_DrawString(D_8800687C, 0x12F, 0x12F, Text_GetString(7, (s32)sp43 - 1), 1);
        sp3F = Move_GetType(sp43);
        func_880006E0(func_88000510((struct Color88800DC0 *)&sp40, (s8)sp3F));
        // Message 0x1BB, plus the byte at 0x78 of D_8800687C twice: once through
        // Font_MeasureString and once directly.
        Font_DrawString(D_8800687C, (s32)(*(s8 *)(D_8800687C + 0x78) + Font_MeasureString(0, *(s8 *)(D_8800687C + 0x78), sp44)) + 0x1BB, 0x103, Type_GetName(sp3F), 1);
        Font_SetActive(8, 0);
        Font_DrawString(D_8800687C, 0x12F, 0xFF, Move_GetName(sp43), 1);
        Font_EndDraw();
    }
}
/* mkdraft:func_88800714 end */

extern void Audio_PlayCue(s32);
// PORT: D_8800ED50 is declared in fragment30_globals.h
extern void func_888003EC(void);
void func_88800A30(void) {
    s32 result;

    result = func_88004804(0, 3, 292, 244, 0, 1, D_88804050[0x34A], D_88804050[0x34B], D_88804050[0x34C],
                           func_888003EC, func_88800714, func_88800354, func_888003CC, 0, D_88804050[0x5C]);
    LAB37->windows[1] = &D_8800ED50[result];
    LAB37->windows[1]->window.targetWidth = 279;
    LAB37->windows[1]->window.targetHeight = 129;
    Audio_PlayCue(*(s32 *)(D_88804050 + 0x354));
}

extern s32 Display_GetRefreshRate(void);
extern void func_880002F4(u8 *, s16);
void func_88800B24(void) {
    ((s8 *)D_88804050)[0x27] = -1;
    ((s8 *)D_88804050)[0x26] = ((s8 *)D_88804050)[0x27];
    D_88804050[0x11] = 3;
    if (D_88804050[0x2A] != 0) {
        // Rounds frame-rate-scaled durations (Display_GetRefreshRate returns 50 or 60).
        func_880002F4(D_88804050 + 0x2C,
                      (s32)((5.0f * Display_GetRefreshRate() / 60.0f) + (((Display_GetRefreshRate() * 5.0f / 60.0f) > 0.0f) ? 0.5f : -0.5f)) +
                      (s32)((8.0f * Display_GetRefreshRate() / 60.0f) + (((Display_GetRefreshRate() * 8.0f / 60.0f) > 0.0f) ? 0.5f : -0.5f)) +
                      (s32)((30.0f * Display_GetRefreshRate() / 60.0f) + (((Display_GetRefreshRate() * 30.0f / 60.0f) > 0.0f) ? 0.5f : -0.5f)));
    }
}

extern u8 Move_GetMaxPp(u8, u8);
extern void func_88000FC4(s32, s32, s32, s32, s16, s16);
void func_88800D34(s8 slot) {
    // Byte arrays indexed by move slot: move IDs at +2, PP bytes at +0x18 (low 6 bits = current PP).
    if ((D_880068B0 + 2)[slot] != 252) {
        func_88000FC4(273, slot * 27 + 259, 1, 1, (D_880068B0 + 0x18)[slot] & 0x3F,
                      Move_GetMaxPp((D_880068B0 + 2)[slot], (D_880068B0 + 0x18)[slot]) & 0x3F);
    }
}

extern u8 *D_8800687C;
extern Color88800DC0 *func_88000510(Color88800DC0 *, s8);
extern void func_880006E0(Color88800DC0 *);
extern u8 Move_GetType(u8);
extern const char *Move_GetName(u8);
// PORT: Text_GetString is declared in port_types.h
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern s32 Font_DrawString(u8 *, s32, s32, const char *, s32);
void func_88800DC0(s8 index, u8 alpha) {
    u8 move;
    Color88800DC0 color;

    if (alpha == 0) {
        return;
    }
    move = (D_880068B0 + 2)[index];
    func_88000510(&color, move == 252 ? 0 : Move_GetType(move));
    if (alpha == 255) {
        func_880006E0(&color);
    } else {
        Font_SetEnvColor(color.red, color.green, color.blue, alpha);
    }
    Font_DrawString(D_8800687C, 0x87, index * 27 + 0x100, move == 252 ? Text_GetString(0x26, 0x2A) : Move_GetName(move), 1);
}

extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle);
extern s32 Texture_LoadBlock(u8 *arg0);
extern u8 Move_GetType(u8);
void func_88800EC8(s8 arg0) {
    u8 value;
    void *ptr;

    value = ((s8 *)D_880068B0)[arg0 + 2];
    if (value == 252) {
        D_88804050[0x29] = 19;
    } else {
        D_88804050[0x29] = Move_GetType(value);
    }

    if (((s8 *)D_88804050)[0x28] != ((s8 *)D_88804050)[0x29]) {
        switch (((s8 *)D_88804050)[0x29]) {
            case 7: ptr = LAB37->textures[0]; break;
            case 26: ptr = LAB37->textures[1]; break;
            case 23: ptr = LAB37->textures[2]; break;
            case 19: ptr = LAB37->textures[3]; break;
            case 27: ptr = LAB37->textures[4]; break;
            case 1: ptr = LAB37->textures[5]; break;
            case 20: ptr = LAB37->textures[6]; break;
            case 2: ptr = LAB37->textures[7]; break;
            case 8: ptr = LAB37->textures[8]; break;
            case 22: ptr = LAB37->textures[9]; break;
            case 4: ptr = LAB37->textures[10]; break;
            case 25: ptr = LAB37->textures[11]; break;
            case 0: ptr = LAB37->textures[12]; break;
            case 3: ptr = LAB37->textures[13]; break;
            case 24: ptr = LAB37->textures[14]; break;
            case 5: ptr = LAB37->textures[15]; break;
            case 9: ptr = LAB37->textures[16]; break;
            case 21: ptr = LAB37->textures[17]; break;
        }
        Texture_LoadBlock(ptr);
        ((s8 *)D_88804050)[0x28] = ((s8 *)D_88804050)[0x29];
    }

    GfxRect_DrawTextured(
        111,
        (s16)(arg0 * 27 + 256),
        *(s16 *)((u8 *)LAB37->textures[0] + 0),
        *(s16 *)((u8 *)LAB37->textures[0] + 2),
        0, 0, 1024, 1024, 0);
}

extern void Font_SetActive(s32, s32);
extern s32 Font_DrawString(u8 *, s32, s32, const char *, s32);
extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
extern u8 *D_8800687C;
void func_888010B0(void) {
    Font_SetActive(4, 1);
    Font_DrawString(D_8800687C, 0x170, 0x62, (const char *)(D_88804050 + 0x335), 1);
    Font_SetActive(8, 1);
    Font_DrawString(D_8800687C, 0x1D1, 0x5E, (const char *)Species_GetName(*D_880068B0), 1);
}

extern u8 func_8800335C(void);


void func_88801138(void) {
    s32 a3;
    s32 v0;
    s32 a1;
    s32 timer;
    u8 index;
    u16 buttons;
    s32 i;
    s32 state = 3;
    u8 *available;

    timer = D_88804050[0x10];
    if (timer != 0) {
        D_88804050[0x10] = timer - 1;
        if (D_88804050[0x10] != 0) return;
        LAB37->windows[0]->window.frameVisible = 0;
        timer = *(s32 *)D_88804050;
        if (timer == 3 || timer == 4) {
            *(s32 *)(D_88804050 + 0x14) = 0;
        }
        return;
    }
    buttons = D_88804050[0x11];
    if (buttons != 0) {
        a1 = *(s32 *)D_88804050;
        v0 = *(u32 *)D_88804050;
        if (a1 != 3 && v0 != 4) {
            D_88804050[0x11] = buttons - 1;
            return;
        }
        buttons = D_80087200->buttonsPressed;
        a3 = 1;
        if ((buttons & 0xC000) != 0) {
            v0 = 0;
            if ((buttons & 0x8000) != 0) {
                if (state == a1 && *(s32 *)(D_88804050 + 0x3B8) != 0) {
                    a3 = 0;
                } else if (*(s16 *)(D_88804050 + 0x24) == 0) {
                    D_88804058 = 1;
                    Audio_PlayCue(0x92);
                } else {
                    v0 = 1;
                }
            } else if ((buttons & 0x4000) != 0) {
                v0 = 1;
            }
        if (v0 != 0) {
            Audio_PlayCue(*(s32 *)(D_88804050 + 0x358));
        }
        if (a3 == 0) return;
        func_88004990(LAB37->windows[0]->id, 0);
        LAB37->windows[0]->window.frameVisible = 1;
        LAB37->close(); // PORT: host function pointer (was the s32 at N64 0x54)
        return;
        } else {
            if (*(s32 *)(D_88804050 + 0x3B8) != 0) return;
            v0 = *(s16 *)(D_88804050 + 0x24);
            switch (v0) {
            case 0:
                if ((buttons & 0x100) != 0) {
                    Audio_PlayCue(*(s32 *)(D_88804050 + 0x350));
                    *(s16 *)(D_88804050 + 0x24) = 1;
                }
                break;
            case 1:
                if ((buttons & 0x200) != 0) {
                    Audio_PlayCue(*(s32 *)(D_88804050 + 0x350));
                    *(s16 *)(D_88804050 + 0x24) = 0;
                }
                break;
            }
            return;
        }
    }
    if (func_8800335C() != 0) return;
    if (*(s32 *)D_88804050 != 0) return;
    buttons = D_80087200->buttonsPressed;
    if ((buttons & 0x4000) != 0) {
        Audio_PlayCue(*(s32 *)(D_88804050 + 0x358));
        func_88004990(LAB37->windows[0]->id, 0);
        LAB37->windows[0]->window.frameVisible = 1;
        LAB37->close(); // PORT: host function pointer (was the s32 at N64 0x54)
        return;
    }
    if ((D_880068B0[0x1E] & 1) != 0) return;
    if ((buttons & 0xF) != 0) {
        v0 = func_8880030C();
        index = v0;
        if (((u8 *)D_880068B0 + v0)[2] == 0) {
            Audio_PlayCue(*(s32 *)(D_88804050 + 0x35C));
            return;
        }
        func_88800A30();
        *(s32 *)(D_88804050 + 4) = 1;
        D_88804050[0x26] = index;
        return;
    }
    if ((buttons & 0x1000) != 0) {
        func_88800A30();
        *(s32 *)(D_88804050 + 4) = 2;
        ((s8 *)D_88804050)[0x27] = -1;
        ((s8 *)D_88804050)[0x26] = ((s8 *)D_88804050)[0x27];
        available = D_880068B0 + 2;
        for (i = 0; i < 4; i++, available++) {
            if (*available == 0) D_88804050[0x3B0 + i] = 1;
            else D_88804050[0x3B0 + i] = 0;
        }
    }
}
extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: D_80094F50 is declared in a header
// PORT: D_80094DE0 is declared in a header
// PORT: D_80094E00 is declared in a header
extern u8 *D_8800ECC4, *D_8800ECC8, *D_8800ECC0;
extern u8 *D_8800ECF8, *D_8800ECDC, *D_8800ECF0, *D_8800ECD8, *D_8800ECF4; // PORT: pointers
extern u8 *ModelPreview_Render(u8 *arg0);// PORT: as defined in game/src/43700.c
extern void BgStage_DrawFrame(void);
extern void func_88002C2C(u8, u8, u8);
extern void Gfx_SetScissorRect(Gfx **, s32, s32, s32, s32);
extern s32 Texture_GetWidth(u8 *);
extern void func_88002BA0(s32, s32, s32);
extern void TextureFont_Begin(s32, s32);
extern void TextureFont_SetSpacing(s32);
extern s32 func_88005CC0(s32, s8 *);
extern void Texture_LoadMultiBlock(u8 *, s32, s32);
extern void func_88002EC0(s32, s32, s32, s32, s32);
extern void func_88002CB8(s32, s32, s32, s32);
extern u8 Pokemon_GetPokerusState(s32);
extern s16 Envelope_Advance(u8 *);
extern void *Color_SetRGB(void *, u8, u8, u8);
// PORT: Texture_Draw is declared in port_types.h
extern void func_880008B0(s32, s32, s32);
extern u8 Pokemon_GetType1(u8);
extern u8 Pokemon_GetType2(u8);
extern void Font_DrawAlignedText(s32, s32, s32, const char *);
extern const char *Pokemon_GetStatusText(s32, s32);
extern void func_88000308(u8 *, s16);
extern s32 Pokemon_IsShinyDvs(s32);
extern s32 Item_IsMail(s32);
extern s32 Pokemon_GetEggHatchCategory(u8 *);
extern void func_88005F08(void);
extern void func_880015F4(s16 arg0, s16 arg1, u16 arg2, u16 arg3, s16 *arg4, s32 arg5, s32 arg6, s32 arg7);// PORT: as defined in game/src/fragments/pokemon_lab_support/fragment29_166060.c
extern void Ui_DrawSelectionCorners(s32, s32, s32, s32, s32, s32, s32, s32);
extern void Ui_DrawGoldCorners(s32, s32, s32, s32);
extern u8 func_8800335C(void);

#define DU8(o) (D_88804050[o])
#define DS32(o) (*(s32 *)(D_88804050 + (o)))
#define DS16(o) (*(s16 *)(D_88804050 + (o)))
#define DU16(o) (*(u16 *)(D_88804050 + (o)))
#define DPTR(o) ((char *)(D_88804050 + (o)))
#define BU8(o) (D_880068B0[o])
#define SCALE(a, b, k) ((s32)(1024.0f * (a) / (k) + (((b) * 1024.0f / (k) > 0.0f) ? 0.5f : -0.5f)))

void func_88801554(void) {
    s8 idx;
    s16 y;
    u8 alpha;
    s16 tmp;
    s32 v;
    Color88800DC0 col2;
    const char *str;

    str = Text_GetString(38, 43);
    LAB37->previewPixels = ModelPreview_Render(LAB37->preview);
    BgStage_DrawFrame();
    gSPDisplayList(D_800D0510++, D_80094E38);
    if (DU8(0x10) == 0) {
        Texture_LoadBlock(D_8800ECC4);
        func_88002C2C(DU8(0x34A), DU8(0x34B), DU8(0x34C));
        if (DS32(0x14) == 0) {
            Gfx_SetScissorRect(&D_800D0510, 66, 244, 262, 129);
        }
        GfxRect_DrawTextured(66, 244, 507, 129, 0, 0, SCALE((f32)Texture_GetWidth(D_8800ECC4), (f32)Texture_GetWidth(D_8800ECC4), 507.0f), 0, 0);
        if (DS32(0x14) == 0) {
            Gfx_SetScissorRect(&D_800D0510, 0, 0, 640, 480);
        }
        if (DU8(0x11) != 0) {
            GfxRect_DrawTextured(66, 407, 507, 32, 0, 0, SCALE((f32)Texture_GetWidth(D_8800ECC4), (f32)Texture_GetWidth(D_8800ECC4), 507.0f), 0, 0);
        }
        if (DS32(0x18) != 0) {
            GfxRect_DrawTextured(66, 90, 507, 26, 0, 0, SCALE((f32)Texture_GetWidth(D_8800ECC4), (f32)Texture_GetWidth(D_8800ECC4), 507.0f), 0, 0);
        }
    }
    func_88002BA0(0xFF, 0xFF, 0xFF);
    if (!(BU8(0x1E) & 1)) {
        TextureFont_Begin(239, 0);
        TextureFont_SetSpacing(1);
        idx = 0;
        do {
            if ((D_880068B0 + 2)[idx] == 0) {
                break;
            }
            if (func_88005CC0(2, &idx) == 0) {
                func_88800D34(idx);
            }
            idx++;
        } while (idx < 4);
    }
    Texture_LoadMultiBlock(D_8800ECC8, 0x100, 2);
    func_88002EC0(74, 244, 254, 126, 3);
    if (DS32(0x14) != 0) {
        func_88002EC0(336, 244, 229, 126, 3);
    }
    if (DU8(0x10) != 0) {
        func_88002EC0(74, 120, 144, 116, 3);
        func_88002EC0(226, 120, 198, 116, 3);
        func_88002EC0(432, 120, 133, 116, 3);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, ((Color88800DC0 *)DPTR(0x34A))->red, ((Color88800DC0 *)DPTR(0x34A))->green, ((Color88800DC0 *)DPTR(0x34A))->blue, 0xFF);
        Texture_LoadMultiBlock(D_8800ECC0, 0x80, 1);
        func_88002CB8(61, 79, 520, 327);
        func_88002CB8(61, 402, 520, 45);
    } else {
        switch (DS32(0)) {
            case 3:
            case 4:
                gDPPipeSync(D_800D0510++);
                gDPSetEnvColor(D_800D0510++, ((Color88800DC0 *)DPTR(0x34A))->red, ((Color88800DC0 *)DPTR(0x34A))->green, ((Color88800DC0 *)DPTR(0x34A))->blue, 0xFF);
                Texture_LoadMultiBlock(D_8800ECC0, 0x80, 1);
                func_88002CB8(61, 402, 520, 45);
                break;
        }
    }
    if (!(BU8(0x1E) & 1)) {
        v = Pokemon_GetPokerusState(BU8(0x20));
        if (v == 1 || v == 2) {
            gDPPipeSync(D_800D0510++);
            gDPSetCombine(D_800D0510++, 0x309661, 0x552EFF7F);
            gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0x78, 0x00, 0xFF);
            if (v == 1) {
                u8 e;
                u8 g;
                Color88800DC0 col3;
                e = Envelope_Advance(D_88804050 + 68);
                g = (s32)(120.0f * (u32)e / 255.0f + (((u32)e * 120.0f / 255.0f > 0.0f) ? 0.5f : -0.5f));
                Color_SetRGB(&col3, e, g, 0);
                gDPSetEnvColor(D_800D0510++, col3.red, col3.green, col3.blue, 0xFF);
            } else if (v == 2) {
                gDPSetEnvColor(D_800D0510++, 0, 0, 0, 0xFF);
            }
            Texture_Draw(400, 211, D_8800ECF8, 0, 0);
        }
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    gSPDisplayList(D_800D0510++, D_80094DE0);
    if (DS32(0x14) != 0) {
        func_880008B0(345, 293, 211);
        func_880008B0(345, 339, 211);
    }
    if (DU8(0x10) != 0) {
        func_880008B0(235, 175, 180);
        func_880008B0(235, 205, 180);
    }
    Font_ResetDrawState();
    if (DS32(0x14) != 0) {
        Font_SetActive(4, 1);
        Font_DrawString(D_8800687C, 345, 253, DPTR(0x1DD), 1);
        Font_DrawString(D_8800687C, 345, 273, DPTR(0x21D), 1);
        if (!(BU8(0x1E) & 1)) {
            Font_DrawString(D_8800687C, 345, 299, DPTR(0x25D), 1);
            if (BU8(0) != 252) {
                Font_DrawString(D_8800687C, 345, 319, DPTR(0x29D), 1);
            }
            Font_DrawString(D_8800687C, 345, 345, DPTR(0x2DD), 1);
        }
    }
    if (DU8(0x10) != 0 || DS32(0x18) != 0) {
        if (DU8(0x2A) == 0 || D_8800EF58 != 0) {
            Font_SetActive(16, 1);
            Font_DrawString(D_8800687C, 77, 90, (const char *)(D_880068B0 + 52), 1);
        }
        if (!(BU8(0x1E) & 1)) {
            Font_SetActive(8, 1);
            Font_DrawString(D_8800687C, DS16(0x346), 94, DPTR(0x31D), 1);
            Font_DrawString(D_8800687C, DS16(0x348), 94, DPTR(0x325), 1);
            if (!(DU8(0x2A) & 1) || D_8800EF58 != 0) {
                func_888010B0();
            }
        }
    }
    if (DU8(0x10) != 0) {
        if (!(BU8(0x1E) & 1)) {
            Font_SetActive(8, 1);
            func_880006BC(&D_88005FA0);
            if (BU8(0) == 252) {
                Font_DrawString(D_8800687C, 311, 127, Text_GetString(12, 9), 1);
                Font_PrintfAligned(281, 181, 0, "%s%s%s", str, Text_GetString(38, 7), str);
            } else {
                DU8(0x28) = Pokemon_GetType1(BU8(0));
                DU8(0x29) = Pokemon_GetType2(BU8(0));
                func_880006E0(func_88000510(&col2, (s8)DU8(0x28)));
                Font_DrawString(D_8800687C, 311, 127, (const char *)Type_GetName(DU8(0x28)), 1);
                if ((s8)DU8(0x28) != (s8)DU8(0x29)) {
                    func_880006E0(func_88000510(&col2, (s8)DU8(0x29)));
                    Font_DrawString(D_8800687C, 311, 151, (const char *)Type_GetName(DU8(0x29)), 1);
                }
                func_880006E0((struct Color88800DC0 *)&D_88005FA0);
                Font_PrintfAligned(281, 181, 0, "%d%s%d", *(u16 *)(D_880068B0 + 38), Text_GetString(38, 7), *(u16 *)(D_880068B0 + 40));
            }
            Font_SetActive(4, 1);
            Font_DrawString(D_8800687C, 235, 131, Text_GetString(38, 4), 1);
            if (BU8(0) != 252 && (s8)DU8(0x28) != (s8)DU8(0x29)) {
                Font_DrawString(D_8800687C, 235, 155, Text_GetString(38, 5), 1);
            }
            Font_DrawString(D_8800687C, 235, 185, Text_GetString(38, 6), 1);
            {
            const char *s0str;
            if (BU8(0) == 252) {
                s0str = Text_GetString(14, 0);
            } else {
                s0str = Pokemon_GetStatusText(*(u16 *)(D_880068B0 + 38), BU8(0x24));
            }
            if (Pokemon_GetPokerusState(BU8(0x20)) == 1) {
                s0str = Text_GetString(38, 20);
            }
            Font_PrintfAligned(235, 211, 0, "%s%s", Text_GetString(38, 8), s0str);
            }
            idx = 0;
            y = 130;
            do {
                Font_DrawString(D_8800687C, 441, y, Text_GetString(38, idx + 9), 1);
                if (BU8(0) == 252) {
                    Font_DrawAlignedText(555, y, 2, str);
                } else {
                    switch (idx) {
                        case 0:
                            tmp = *(u16 *)(D_880068B0 + 42);
                            break;
                        case 1:
                            tmp = *(u16 *)(D_880068B0 + 44);
                            break;
                        case 2:
                            tmp = *(u16 *)(D_880068B0 + 48);
                            break;
                        case 3:
                            tmp = *(u16 *)(D_880068B0 + 50);
                            break;
                        case 4:
                            tmp = *(u16 *)(D_880068B0 + 46);
                            break;
                    }
                    Font_PrintfAligned(555, y, 2, "%d", tmp);
                }
                y += 20;
                idx++;
            } while (idx < 5);
        }
        Font_DrawAlignedText(319, 376, 1, DPTR(0x15D));
    }
    Font_SetActive(8, 1);
    if (DU8(0x10) != 0 || DU8(0x11) != 0) {
        switch (DS32(0)) {
            case 0:
                if (!(BU8(0x1E) & 1)) {
                    Font_DrawString(D_8800687C, 188, 413, Text_GetString(38, 27), 1);
                    Font_DrawString(D_8800687C, 328, 413, Text_GetString(38, 28), 1);
                }
                break;
            case 1:
                Font_DrawString(D_8800687C, 188, 413, Text_GetString(38, 27), 1);
                Font_DrawString(D_8800687C, 328, 413, Text_GetString(38, 33), 1);
                break;
            case 2:
                if ((s8)DU8(0x26) == -1) {
                    Font_DrawAlignedText(320, 413, 1, Text_GetString(38, 29));
                } else if ((s8)DU8(0x27) == -1) {
                    Font_DrawAlignedText(320, 413, 1, Text_GetString(38, 30));
                }
                break;
            case 3:
            case 4:
                if (DS32(0x3B8) == 0 ||
                    (DS32(0) == 3 && D_88804054 != 0 && DU8(0x2A) == 0 && Item_IsMail(BU8(1)) != 0)) {
                    Font_DrawString(D_8800687C, DS16(0x3BC), 413, DPTR(0x5D), 1);
                }
                break;
        }
    }
    func_880006BC(&D_88005FA0);
    if (BU8(0x1E) & 1) {
        Font_SetLineHeight(27);
        Font_DrawAlignedText(201, 0x100, 1, Text_GetString(38, Pokemon_GetEggHatchCategory(D_880068B0) + 37));
    } else {
        idx = 0;
        do {
            if ((D_880068B0 + 2)[idx] == 0) {
                break;
            }
            if (func_88005CC0(2, &idx) == 0) {
                if ((D_880068B0 + 2)[idx] < 166 || D_8800EF58 != 0) {
                    func_88800DC0(idx, 0xFF);
                }
            }
            idx++;
        } while (idx < 4);
    }
    if (DU8(0x2A) != 0 && D_8800EF58 == 0) {
        func_88000308((u8 *)&col2, (s16)Envelope_Advance(D_88804050 + 44));
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0x509AA1, 0x3335FEFF);
        gDPSetPrimColor(D_800D0510++, 0, 0, col2.red, col2.green, col2.blue, 0xFF);
        if (BU8(0x1E) & 1) {
            func_880006E0((struct Color88800DC0 *)&D_88005FA0);
            Font_DrawString(D_8800687C, 465, 94, (const char *)Species_GetName(253), 1);
        } else {
            idx = 0;
            do {
                if ((D_880068B0 + 2)[idx] == 0) {
                    break;
                }
                if ((D_880068B0 + 2)[idx] >= 166) {
                    func_88800DC0(idx, 0xFF);
                }
                idx++;
            } while (idx < 4);
            if (DU8(0x2A) & 1) {
                func_880006E0((struct Color88800DC0 *)&D_88005FA0);
                func_888010B0();
            }
        }
        func_880006E0((struct Color88800DC0 *)&D_88005FA0);
        if (DS32(0) == 3 && DS32(0x3B8) != 0) {
            Font_DrawString(D_8800687C, DS16(0x3BC), 413, DPTR(0x5D), 1);
        }
        Font_SetActive(16, 1);
        Font_DrawString(D_8800687C, 77, 90, (const char *)(D_880068B0 + 52), 1);
    }
    Font_EndDraw();
    gSPDisplayList(D_800D0510++, D_80094E00);
    if (DU8(0x10) != 0 || DU8(0x11) != 0) {
        switch (DS32(0)) {
            case 0:
                if (!(BU8(0x1E) & 1)) {
                    Texture_Draw(160, 411, D_8800ECDC, 0, 0x200000);
                    Texture_Draw(300, 411, D_8800ECF0, 0, 0x200000);
                }
                break;
            case 1:
                Texture_Draw(160, 411, D_8800ECDC, 0, 0x200000);
                Texture_Draw(300, 411, D_8800ECD8, 0, 0x200000);
                break;
        }
    }
    func_880015F4(77, 123, 138, 110, (s16 *)LAB37->previewPixels, 0, 2, 0);
    if (!(BU8(0x1E) & 1)) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetAlphaCompare(D_800D0510++, G_AC_NONE);
        gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
        if (Port_MonShiny((const u8 *)D_880068B0) != 0) { // PORT: LZ's shiny choice
            alpha = Envelope_Advance(D_88804050 + 56);
            gDPSetEnvColor(D_800D0510++, alpha, alpha, 0, 0xFF);
            Texture_Draw(80, 217, D_8800ECF4, 0, 0);
        }
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
        y = 254;
        idx = 0;
        do {
            s32 flag = 0;
            if (idx == (s8)DU8(0x26) && DU8(0x50) >= (DU8(0x51) >> 1)) {
                gDPPipeSync(D_800D0510++);
                gDPSetEnvColor(D_800D0510++, 0x80, 0x80, 0x80, 0xFF);
                flag = 1;
            }
            Texture_Draw(83, y, *(u8 **)D_88803EF0[idx], 0, 0); // PORT: the entries point at u8 * globals (D_8800ECE0..); was an s32 read
            if (flag != 0) {
                gDPPipeSync(D_800D0510++);
                gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
            }
            y += 27;
            idx++;
        } while (idx < 4);
        ((s8 *)D_88804050)[40] = -1;
        idx = 0;
        do {
            if ((D_880068B0 + 2)[idx] == 0) {
                break;
            }
            if (func_88005CC0(2, &idx) == 0) {
                func_88800EC8(idx);
            }
            idx++;
        } while (idx < 4);
        func_88005F08();
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    switch (DS32(0)) {
        case 2:
            if (func_8800335C() == 0) {
                if ((s8)DU8(0x26) == -1 || (s8)DU8(0x27) == -1) {
                    if ((s8)DU8(0x26) != -1) {
                        Ui_DrawSelectionCorners(105, (s8)DU8(0x26) * 27 + 250, DU16(0x3B4) + 12, 32, 150, 150, 90, 0);
                    }
                    Ui_DrawGoldCorners(105, DS16(0x24) * 27 + 250, DU16(0x3B4) + 12, 32);
                }
            }
            break;
        case 3:
        case 4:
            if (DS32(0x3B8) == 0) {
                Ui_DrawGoldCorners(((s16 *)(D_88804050 + 958))[DS16(0x24)] - 6, 407,
                              ((u16 *)(D_88804050 + 962))[DS16(0x24)] + 12, 32);
            }
            break;
    }
}

extern void D_88000E4C(void);
extern s32 func_88002958(u8 **, u16, s32, s16);

void func_88802DCC(s32 mode, u8 *pokemon, void (*open)(void), void (*draw)(void), void (*close)(void), void *swap, u8 arg6, u8 arg7) {
    extern void func_88005048(void);
    extern void ModelPreview_SetPokemon(void *, void *);
    s32 i;
    s32 value;
    s32 message;
    const char *strings[4];
    u8 count;
    u8 origin;
    char suffix[8];
    const char *text;
    u8 kind;
    ModelPreview_SetPokemon(LAB37->preview, pokemon);
    if (mode == 3) {
        Color_SetRGB((Color88800DC0 *)(D_88804050 + 0x34A), 230, 255, 240);
        *(s32 *)(D_88804050 + 0x350) = 1;
        *(s32 *)(D_88804050 + 0x354) = 2;
        *(s32 *)(D_88804050 + 0x358) = 3;
        *(s32 *)(D_88804050 + 0x35C) = 5;
    } else {
        Color_SetRGB((Color88800DC0 *)(D_88804050 + 0x34A), 220, 220, 180);
        *(s32 *)(D_88804050 + 0x350) = 70;
        *(s32 *)(D_88804050 + 0x354) = 71;
        *(s32 *)(D_88804050 + 0x358) = 72;
        *(s32 *)(D_88804050 + 0x35C) = 73;
    }
    value = func_88004804(0, 3, 61, 79, 0, 1, D_88804050[0x34A], D_88804050[0x34B], D_88804050[0x34C], func_88801138, func_88801554, open, draw, arg6, arg7);
    LAB37->windows[0] = &D_8800ED50[value];
    LAB37->windows[0]->window.targetWidth = 520;
    LAB37->windows[0]->window.targetHeight = 368;
    LAB37->close = close;
    D_880068B0 = pokemon;
    *(s32 *)D_88804050 = mode;
    D_88804050[0x10] = 3;
    *(s32 *)(D_88804050 + 0x14) = 1;
    *(s32 *)(D_88804050 + 0x18) = 0;
    D_88804050[0x2A] = 0;
    for (i = 0; (u32)i < 4; i++) {
        if (pokemon[i + 2] >= 166) D_88804050[0x2A] |= 1 << (i + 1);
    }
    if (pokemon[0] <= 0 || pokemon[0] >= 152 || (pokemon[0x1E] & 1)) D_88804050[0x2A] |= 1;
    if (D_88804050[0x2A]) {
        *(s32 *)(D_88804050 + 0x18) = 1;
        func_88000288(D_88804050 + 0x2C, (s16)((s32)((5.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 5.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)) + (s32)((8.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 8.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)) + (s32)((30.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 30.0f / 60.0f > 0.0f) ? 0.5f : -0.5f))), 255, 0, (s32)((5.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 5.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)), (s32)((8.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 8.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)), (s32)((30.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 30.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)), (s32)((8.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 8.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)));
    }
    func_88000288(D_88804050 + 0x38, 0, 255, 100, 0, (s32)((10.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 10.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)), 0, (s32)((10.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 10.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)));
    func_88000288(D_88804050 + 0x44, 0, 255, 0, 0, (s32)((10.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 10.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)), 0, (s32)((10.0f * Display_GetRefreshRate() / 60.0f) + ((Display_GetRefreshRate() * 10.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)));
    func_88005048();
    D_88804050[0x50] = 0;
    ((s8 *)D_88804050)[0x27] = -1;
    ((s8 *)D_88804050)[0x26] = ((s8 *)D_88804050)[0x27];
    switch (mode) {
    case 3:
    case 4: {
        if (mode == 4) *(s16 *)(D_88804050 + 0x24) = 1;
        else *(s16 *)(D_88804050 + 0x24) = 0;
        D_88804050[0x11] = 1;
        if (mode == 3 && D_88804054 && (D_88804050[0x2A] || Item_IsMail(pokemon[1]))) {
            *(s32 *)(D_88804050 + 0x3B8) = 1;
            if (D_88804050[0x2A] & 1) message = 34;
            else if (D_88804050[0x2A]) message = 35;
            else message = 37;
            HAL_Strcpy((char *)D_88804050 + 0x5D, Text_GetString(38, message));
        } else {
            *(s32 *)(D_88804050 + 0x3B8) = 0;
            if (mode == 3) message = 31;
            else if (mode == 4) {
                if (pokemon[1]) {
                    message = 36;
                } else {
                    message = 32;
                }
            }
            sprintf((char *)D_88804050 + 0x5D, "%s   %s  %s", Text_GetString(38, message), Text_GetString(38, 25), Text_GetString(38, 26));
        }
        *(s16 *)(D_88804050 + 0x3BC) = 320 - ((s32)Font_MeasureString(8, 1, (s8 *)D_88804050 + 0x5D) >> 1);
        if (*(s32 *)(D_88804050 + 0x3B8) == 0) {
            for (i = 0; i < 2; i++) {
                *(s16 *)(D_88804050 + 0x3C2 + i * 2) = Font_MeasureString(8, 1, (s8 *)Text_GetString(38, i + 25));
            }
            *(s16 *)(D_88804050 + 0x3BE) = *(s16 *)(D_88804050 + 0x3BC) + Font_MeasureTextExtent(8, 1, "%s   ", Text_GetString(38, message));
            *(s16 *)(D_88804050 + 0x3C0) = *(s16 *)(D_88804050 + 0x3BC) + Font_MeasureTextExtent(8, 1, "%s   %s  ", Text_GetString(38, message), Text_GetString(38, 25));
        }
        D_88804058 = 0;
        break;
    }
    default: {
        *(s16 *)(D_88804050 + 0x24) = 0;
        D_88804050[0x11] = 0;
        LAB37->mask.enabled = 1; // PORT: host mask (was the s32 at N64 0x3A8 and the pointer at 0x3AC)
        LAB37->mask.flags = D_88804050 + 0x3B0;
        for (i = 0; i < 4; i++) {
            if (pokemon[i + 2] == 0) break;
            if (pokemon[i + 2] == 252) strings[i] = Text_GetString(38, 42);
            else strings[i] = Move_GetName(pokemon[i + 2]);
        }
        *(s16 *)(D_88804050 + 0x3B4) = func_88002958((u8 **)strings, i, 8, 1) + 24;
        LAB37->swap = swap; // PORT: host field (an 8-byte pointer at N64 0x58 ran into the byte at 0x5C)
        D_88804050[0x5C] = *(u8 *)&arg7 + 1;
    }
    }
    if (pokemon[0x21] == 0 && pokemon[0x22] == 0) D_88804050[0x15D] = 0;
    else {
        count = pokemon[0x21] & 0x3F;
        origin = pokemon[0x22] & 0x7F;
        func_8004C54C(81, Text_GetString(38, (pokemon[0x21] >> 6) + 46));
        value = origin;
        func_8004C54C(82, Text_GetString(38, (value < 96 ? value : 0) + 50));
        value = count;
        if (value) func_8004C594(2, value == 1 ? 5 : value);
        Text_FormatString(D_88804050 + 0x15D, 128, 38, value == 0 ? 44 : 45);
    }
    if (pokemon[0x1E] & 1) {
        sprintf((char *)D_88804050 + 0x1DD, "%s%s", Text_GetString(38, 14), Text_GetString(38, 19));
        sprintf((char *)D_88804050 + 0x21D, "%s%s", Text_GetString(38, 15), Text_GetString(38, 19));
    } else {
        message = pokemon[0x22];
        value = (u8)message;
        value &= 0x7F;
        if (value == 0 || value == 127) suffix[0] = 0;
        else HAL_Strcpy(suffix, Text_GetString(38, message >> 7));
        sprintf((char *)D_88804050 + 0x1DD, "%s%05d", Text_GetString(38, 14), *(u16 *)(pokemon + 6));
        sprintf((char *)D_88804050 + 0x21D, "%s%s%s", Text_GetString(38, 15), pokemon + 64, suffix);
        sprintf((char *)D_88804050 + 0x25D, "%s%d", Text_GetString(38, 16), *(s32 *)(pokemon + 8));
        if (pokemon[0] != 252) {
            if (pokemon[0x1D] == 100) {
                func_8004C594(6, 0);
                func_8004C594(7, 100);
            } else {
                func_8004C594(6, Pokemon_ExpForLevel(pokemon[0], (u16)(pokemon[0x1D] + 1)) - *(s32 *)(pokemon + 8));
                func_8004C594(7, pokemon[0x1D] + 1);
            }
            Text_FormatString(D_88804050 + 0x29D, 64, 38, 17);
        }
        sprintf((char *)D_88804050 + 0x2DD, "%s%s", Text_GetString(38, 18), Item_GetName(pokemon[1]));
    }
    if (!(pokemon[0x1E] & 1)) {
        *(s16 *)(D_88804050 + 0x346) = Font_MeasureString(16, 1, (s8 *)pokemon + 52) + 87;
        if (pokemon[0] == 252) {
            text = Text_GetString(38, 43);
            sprintf((char *)D_88804050 + 0x325, "%s%s", Text_GetString(38, 2), text);
            sprintf((char *)D_88804050 + 0x335, "%s%s", Text_GetString(38, 3), text);
            D_88804050[0x31D] = 0;
        } else {
            value = func_80064474(pokemon[0], *(u16 *)(pokemon + 22));
            kind = value;
            if (value == 0) D_88804050[0x31D] = 0;
            else HAL_Strcpy((char *)D_88804050 + 0x31D, Text_GetString(38, kind - 1));
            sprintf((char *)D_88804050 + 0x325, "%s%d", Text_GetString(38, 2), pokemon[0x1D]);
            sprintf((char *)D_88804050 + 0x335, "%s%d", Text_GetString(38, 3), pokemon[0]);
        }
        *(s16 *)(D_88804050 + 0x348) = *(s16 *)(D_88804050 + 0x346) + Font_MeasureString(8, 1, (s8 *)Text_GetString(38, 0)) + 10;
    }
    func_88005B60(0, D_88000E4C, D_88000E4C, D_88000E4C);
}
