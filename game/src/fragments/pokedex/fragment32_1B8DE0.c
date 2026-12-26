#include "global.h"
#include "fragment32.h"
#include "47580.h"
#include "4CC20.h"
#include "63CF0.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 Display_GetRefreshRate(void);



void func_880024FC(Fragment29Node *node, s8 *selection, u8 count, u16 period, u16 step, u16 alternate, s16 enabled, s8 repeat, s32 sound); // PORT: as in fragment29.h
void func_88002640(Fragment29Node *arg0); // PORT: as in fragment29.h
// Returns the entry at (base + offset) wrapped into the table length: list 0 uses base
// gPokedexTypeSel[0] with the 17-entry D_883087C0, list 1 uses gPokedexTypeSel[1] with the 18-entry D_883087D4.
s32 func_88307AD0(s32 list, s8 offset) {
    s8 result;
    s8 index;

    switch (list) {
        case 0:
            index = gPokedexTypeSel[0] + offset;
            while (index >= 17) {
                index -= 17;
            }
            while (index < 0) {
                index += 17;
            }
            result = D_883087C0[index];
            break;
        case 1:
            index = gPokedexTypeSel[1] + offset;
            while (index >= 18) {
                index -= 18;
            }
            while (index < 0) {
                index += 18;
            }
            result = D_883087D4[index];
            break;
    }
    //!bug result is uninitialized when list is neither 0 nor 1.
    return result;
}

extern s32 func_88307AD0(s32, s8);
// PORT: Text_GetString is declared in port_types.h
extern char *Type_GetName(u8);
u8 *func_88307BCC(s32 arg0, u8 arg1) {
    s32 value = func_88307AD0(arg0, arg1);
    s8 narrowed = value;
    void *result; // PORT: a pointer (was 32-bit)

    if (value == -1) {
        result = Text_GetString(0x28, 0x24);
    } else {
        result = Type_GetName(narrowed);
    }
    return result;
}

/* mkdraft:func_88307C2C begin */
extern float sqrtf(float value);

void func_88307C2C(void)
{
  float new_var;
  s32 sp30;
  f32 var_fv0;
  float new_var4;
  f32 var_fv0_2;
  f32 new_var2;
  int new_var3;
  sp30 = Display_GetRefreshRate();
  if ((1800.0f / ((f32) Display_GetRefreshRate())) > 0.0f)
  {
    var_fv0 = 0.5f;
  }
  else
  {
    var_fv0 = -0.5f;
  }
  new_var4 = 1800.0f / ((f32) sp30);
  func_880024FC(&D_88308ED0[0], &gPokedexTypeSel[0], 0x11, 0x8C, (s32) (var_fv0 + new_var4), 0xA, 0x300, 0xE, 0x4B);
  sp30 = Display_GetRefreshRate();
  if (new_var3 = (1800.0f / (new_var2 = (f32) Display_GetRefreshRate())) > 0.0f)
  {
    var_fv0_2 = 0.5f;
  }
  else
  {
    var_fv0_2 = -0.5f;
  }
  new_var = 1800.0f / ((f32) sp30);
  new_var = var_fv0_2 + new_var;
  func_880024FC(&D_88308ED0[1], &gPokedexTypeSel[1], 0x12, 0x8C, (s32) new_var, 0xA, 0x300, 0xE, 0x4B);
}
/* mkdraft:func_88307C2C end */


void func_88307DA4(void) {
    switch (D_88308EB1) {
    case 0:
    case 1:
        func_88002640(&D_88308ED0[D_88308EB1]); // PORT: element, not N64 byte stride
        break;
    }
}


extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
extern void Font_DrawAlignedText(s32 x, s32 y, s32 mode, const char *text);// PORT: as defined in game/src/47580.c
extern void func_88000510(u8 *, s8);
extern s32 func_88307AD0(s32, s8);
void func_88307DE8(void) {
    s32 i;
    s32 j;
    s32 count;
    s32 x;
    s32 y;
    Fragment29Node *node;
    u8 color[4];

    Gfx_SetScissorRect(&D_800D0510, 391, 0, 140, 480);
    for (i = 0, y = 96; i < 2; i++, y += 56) {
        node = &D_88308ED0[i];
        count = (node->phase == 0) ? 1 : 2;
        for (j = 0, x = 461; j != count; j++, x += 140) {
            func_88000510(color, func_88307AD0(i, j));
            Font_SetEnvColor(color[0], color[1], color[2], 255);
            Font_DrawAlignedText(x - node->phase, y, 1, func_88307BCC(i, j));
        }
    }
    Gfx_SetScissorRect(&D_800D0510, 0, 0, 640, 480);
}

s32 func_88307F28(void) {
    s32 first;
    s32 second;
    s32 result;

    if (D_88308ED0[0].mode == 0 && D_88308ED0[0].status == 0 && D_88308ED0[0].phase == 0) {
        first = 1;
    } else {
        first = 0;
    }
    result = first != 0;
    if (result) {
        if (D_88308ED0[1].mode == 0 && D_88308ED0[1].status == 0 && D_88308ED0[1].phase == 0) {
            second = 1;
        } else {
            second = 0;
        }
        result = second != 0;
    }
    return result;
}
