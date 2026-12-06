#include "global.h"
#include "fragment31.h"
#include "44E70.h"
#include "47580.h"
#include "4AAD0.h"
#include "4CC20.h"
#include "C180.h"
#include "dp_intro.h"
#include "fragments/lab_widget_tree/fragment38.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "controller.h"
#include "fragment30_globals.h"
extern void _bzero(void *, s32);
extern void _bzero(void *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void func_800226C0(u32);
void func_8820C114(u8, s32);



void func_8822C2F0(void) {
    D_880068B8 = 0;
}

void func_8822C2FC(void) {
    D_880068B8 = 1;
}

extern s32 func_8821C0B0(void);
extern void func_8822AF00(void *);


void func_8822C30C(void) {
    s8 text[0x20];

    HAL_Strcpy(text, (s8 *)fragment38_main());
    func_88900494();
    if (func_8821C0B0() == 0) {
        func_8822AF00(text);
    } else {
        func_88001900();
        D_880068B4 = 1;
    }
}



extern u8 LabPC_OpenEvolutionView(s32, u8 *, s32, s32, void *, void *, void *, s32);

void func_8822C374(s32 arg0) {
    LabPC_InitEvolutionView();
    LabPC_OpenEvolutionView(arg0, D_882345F4 + 8, D_88006868, ((BoxEntry58 *)D_882345F4)->box->group->index == 2,
                            func_8822C2F0, func_8822C30C, func_8822C2FC,
                            (u16)(u32)((f32)func_80001FF0() * 0.5f / 2));
    D_880068B4 = 0;
}

// PORT: func_8004C874 is declared in port_types.h

// PORT: host layout of the block behind D_88234920 (0x50 bytes on the N64: window pointer at 0, the slot at 4, four string
// pointers at 8, the text menu at 0x18, the cursor at 0x40 inside it, the per-entry reject flags at 0x4C). Its pointers
// are 8 bytes here, so the N64 byte offsets overlapped each other.
typedef struct LabPCItemMenu {
    u8 *window;
    u8 slot;
    u8 *strings[4];
    LabPCTextList list;
    u8 flags[4];
} LabPCItemMenu;
#define ITEM_MENU ((LabPCItemMenu *)D_88234920)

void func_8822C4A0(void) {
    s32 sp1C;
    s32 var_a1;

    switch (ITEM_MENU->list.selected) {
    case 0:
        if (func_8800005C() != 0) {
            var_a1 = 0x16;
        } else {
            var_a1 = 0x17;
        }
        break;
    case 1:
        var_a1 = 0x18;
        break;
    case 2:
        var_a1 = 0x19;
        break;
    case 3:
        var_a1 = 0x1A;
        break;
    default:
        var_a1 = sp1C;
        break;
    }
    func_80049064(0x140, 0x183, 1, func_8004C874(0x21, var_a1));
}
extern void Input_SetRepeatController(void *);

void func_8822C53C(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
    D_88234714 = 1;
}

// PORT: Util_Free is declared in port_types.h

void func_8822C570(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B4 = 1;
    Util_Free(*(void **)(&D_88234920));
}

void func_8822C5AC(void) {
    func_88004990(ITEM_MENU->window[0], 0);
    D_880068B8 = 1;
    D_88234714 = 0;
}


// A plays sound 73 if unk_4C[cursor] is set, otherwise passes cursor to func_8820C114 and
// closes; B closes; any other input goes to func_88002720 to move the cursor.
void func_8822C5EC(void) {
    u32 pressed;

    pressed = *(u16 *)((u8 *)D_80087200 + 8);
    if (pressed & A_BUTTON) {
        if (ITEM_MENU->flags[ITEM_MENU->list.selected] != 0) {
            func_800226C0(73);
        } else {
            func_800226C0(71);
            func_8820C114(ITEM_MENU->slot, ITEM_MENU->list.selected);
            func_8822C5AC();
        }
    } else if (pressed & B_BUTTON) {
        func_800226C0(72);
        func_8822C5AC();
    } else {
        func_88002720(&ITEM_MENU->list.selected, ITEM_MENU->list.count, D_88006020);
    }
}

// PORT: LabPC_DrawSelectableTextList is declared in fragment38.h
void func_8822C6AC(void) {
    LabPC_DrawSelectableTextList(ITEM_MENU->window, &ITEM_MENU->list);
}

// PORT: Util_Malloc is declared in port_types.h
// PORT: func_88002AA8 is declared in fragment30_globals.h

void func_8822C6D8(u8 arg0, s32 *arg1, u8 *arg2) {
    s32 i;
    s32 x;
    s32 text_id;
    u8 slot;
    struct {
        s32 enabled;
        u8 *flags;
    } mask;

    D_88234920 = Util_Malloc(sizeof(LabPCItemMenu));
    _bzero(D_88234920, sizeof(LabPCItemMenu));
    if (func_8800005C() != 0) {
        text_id = 17;
    } else {
        text_id = 18;
    }
    ITEM_MENU->strings[0] = func_8004C874(33, text_id);
    ITEM_MENU->strings[1] = arg2;
    ITEM_MENU->strings[2] = func_8004C874(33, 20);
    ITEM_MENU->strings[3] = func_8004C874(33, 21);
    mask.enabled = 1;
    mask.flags = ITEM_MENU->flags;
    for (i = 0; i < 2; i++, arg1++) {
        ITEM_MENU->flags[*arg1] = 1;
    }
    func_88002AA8(&ITEM_MENU->list, 0, ITEM_MENU->strings, 4,
                  8, 1, 6, 15, 16, 13, 16, 0, 0, &mask);
    ITEM_MENU->slot = arg0;
    if (arg0 == 0) {
        x = 163;
    } else {
        x = 474;
    }
    slot = func_88004804(&ITEM_MENU->list, 0, (s16)x, 104, 1, 1,
                         220, 220, 180, (s32 *)func_8822C5EC, (s32 *)func_8822C6AC,
                         (s32 *)func_8822C53C, (s32 *)func_8822C570, 0, 0);
    ITEM_MENU->window = (u8 *)&D_8800ED50[slot];
    D_880068B4 = 0;
}


void func_8822C8E0(void) {
    Input_SetRepeatController(D_80087200);
}

void func_8822C904(void) {
    func_88001900();
    D_880068B4 = 1;
    Util_Free(D_88234930);
}

/* mkdraft:func_8822C93C begin */

extern void Input_SetRepeatController(void *);


void func_8822C93C(void)
{
  s16 temp_t1;
  s8 var_t2;
  s32 dpad;
  if ((D_88234718 == 1) && (!((*((u16 *) (((u8 *) D_80087200) + 6))) & 0xC00)))
  {
    *((s16 *) (((u8 *) D_88234930) + 0x10)) += 0x2000;
  }
  else
  {
    *((s16 *) (((u8 *) D_88234930) + 0x10)) = 0;
  }
  if ((*((u16 *) (((u8 *) D_80087200) + 8))) & 0x8000)
  {
    if (D_88234718 == 1)
    {
      D_88234718 = 2;
      (*((void (**)(void)) (((u8 *) D_88234930) + 0x14)))();
      *((s32 *) ((*((u8 **) ((u8 *) D_88234930))) + 0x2C)) = 0;
      D_880068B4 = 1;
      D_88234934 = *((s16 *) (((u8 *) D_88234930) + 4));
    }
  }
  else
    if ((*((u16 *) (((u8 *) D_80087200) + 8))) & 0x4000)
  {
    switch (D_88234718)
    {
      case 1:
        func_800226C0(0x48);
        func_88004990(*(*((u8 **) ((u8 *) D_88234930))), 0);
        D_88234718 = 0;
        return;

      case 2:
        D_88234718 = 1;
        return;

    }

  }
  else
    if (D_88234718 == 1)
  {
    if (((*((s16 *) (((u8 *) D_88234930) + 0xE))) == 1) && ((*((u16 *) (((u8 *) D_80087200) + 8))) & 0x200))
    {
      func_800226C0(0x46);
      *((s16 *) (((u8 *) D_88234930) + 0xE)) = 0;
      Input_SetRepeatController(D_80087200);
      return;
    }
    if (((*((s16 *) (((u8 *) D_88234930) + 0xE))) == 0) && ((*((u16 *) (((u8 *) D_80087200) + 8))) & 0x100))
    {
      func_800226C0(0x46);
      *((s16 *) (((u8 *) D_88234930) + 0xE)) = 1;
      Input_SetRepeatController(D_80087200);
      return;
    }
    if (!((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x300))
    {
      dpad = Input_GetRepeatedDPad();
      temp_t1 = *((s16 *) (((u8 *) D_88234930) + 4));
      if ((dpad == 0x400) || (dpad == 0x800))
      {
        switch (dpad)
        {
          case 0x800:
            var_t2 = 1;
            break;

          case 0x400:
            var_t2 = -1;
            break;

          default:
            var_t2 = var_t2;
            break;

        }
        if (((*((u8 *) (((u8 *) D_88234930) + 6))) == (*((s16 *) (((u8 *) D_88234930) + 4)))) && (dpad == 0x800))
        {
          *((s16 *) (((u8 *) D_88234930) + 4)) = 1;
        }
        else
          if (((*((s16 *) (((u8 *) D_88234930) + 4))) == 1) && (dpad == 0x400))
        {
          *((s16 *) (((u8 *) D_88234930) + 4)) = *((u8 *) (((u8 *) D_88234930) + 6));
        }
        else
        {
          if ((*((s16 *) (((u8 *) D_88234930) + 0xE))) == 0)
          {
            *((s16 *) (((u8 *) D_88234930) + 4)) = (s16) ((*((s16 *) (((u8 *) D_88234930) + 4))) + (var_t2 * 0xA));
          }
          else
            if ((*((s16 *) (((u8 *) D_88234930) + 0xE))) == 1)
          {
            *((s16 *) (((u8 *) D_88234930) + 4)) = (s16) ((*((s16 *) (((u8 *) D_88234930) + 4))) + var_t2);
          }
          if ((*((s16 *) (((u8 *) D_88234930) + 4))) <= 0)
          {
            *((s16 *) (((u8 *) D_88234930) + 4)) = 1;
          }
          else
            if ((*((u8 *) (((u8 *) D_88234930) + 6))) < (*((s16 *) (((u8 *) D_88234930) + 4))))
          {
            *((s16 *) (((u8 *) D_88234930) + 4)) = *((u8 *) (((u8 *) D_88234930) + 6));
          }
        }
        if (temp_t1 != (*((s16 *) (((u8 *) D_88234930) + 4))))
        {
          func_800226C0(0x46);
        }
      }
    }
  }
}
/* mkdraft:func_8822C93C end */


// PORT: func_8004C874 is declared in port_types.h
extern s32 func_80048E30(u8 *, s32, s32, const char *, s32);

void func_8822CC50(void) {
    s32 x;
    s32 i;
    s8 digits[3];
    s8 shade;
    s32 y;
    u16 height;
    s8 *digit;

    shade = (s8)(D_80087E50[(*(u16 *)((u8 *)D_88234930 + 0x10)) >> 4] * 2);
    y = *(s16 *)(*(u8 **)((u8 *)D_88234930 + 0) + 0xE);
    func_800498C4();
    func_800496A4(8, 1);
    func_80048E30(D_8800687C, D_88234930->unk_08, y + 19,
                  func_8004C874(33, 30), 1);
    func_88000EC0(digits, D_88234930->unk_04, 1);
    i = 2;
    digit = &digits[1];
    do {
        func_80049628(*(s16 *)((u8 *)D_88234930 + 0xA + i), y + 19, *digit + 48);
        digit -= 1;
        i -= 2;
    } while ((u32)digit >= (u32)digits);
    func_800499EC();
    { Gfx *_g = (Gfx *)(D_800D0510++); _g->words.w0 = 0xDE000000; _g->words.w1 = (u32)D_80094E38; }
    switch (D_88234718) {
    case 1:
        func_88002BA0(0xFF, 0xFF, 0);
    default:
        func_8004D1FC((u8 *)D_882345D0);
        x = ((s16 *)((u8 *)D_88234930 + 0xC))[0 - ((D_88234930->unk_0E))] + 1;
        GfxRect_DrawTextured(x, (y + 9) + shade, D_882345D0->unk_00,
                             *(s16 *)((u8 *)D_882345D0 + 2), 0, 0, 0x400, 0x400, 0);
        height = D_882345D0->unk_02;
        GfxRect_DrawTextured(x, (y - shade) + 40, D_882345D0->unk_00,
                             height, 0, (height - 1) << 5, 0x400, -0x400, 0);
    { Gfx *_g = (Gfx *)(D_800D0510++); _g->words.w0 = 0xDE000000; _g->words.w1 = (u32)D_80094F50; }
        break;
    case 2:
        break;
    }
}

extern s32 func_80049290(s32, s32, const char *);

u8 *func_8822CED0(u8 arg0, s16 arg1, u8 arg2, void (*arg3)(void)) {
    s32 i;
    s32 position;
    s32 width;
    s16 x;
    s16 y;
    s32 text_width;
    u8 digit_width;
    u8 label_width;
    u8 slot;

    digit_width = func_80049290(8, 1, "9");
    label_width = func_80049290(8, 1, func_8004C874(33, 30));
    D_88234930 = (s32)Util_Malloc(24);
    text_width = label_width;
    text_width += digit_width * 2;
    x = 255 - text_width;
    if (arg0 != 0) {
        x += 311;
    }
    width = text_width + 31;
    if (arg1 >= 261) {
        y = arg1 - 2;
        func_88003480(6, width, 61, &x, &y);
    } else {
        y = arg1 + 27;
    }
    D_88234930->unk_08 = x + 13;
    position = D_88234930->unk_08 + label_width + 1;
    for (i = 1; i >= 0; position += digit_width + 1, i--) {
        ((s16 *)((u8 *)D_88234930 + 10))[i] = position;
    }
    D_88234930->unk_0E = 1;
    D_88234930->unk_04 = arg2;
    *((u8 *)D_88234930 + 6) = arg2;
    D_88234930->unk_10 = 0;
    *(void (**)(void))((u8 *)D_88234930 + 20) = arg3;
    slot = func_88004804(0, 3, x, y, 0, 1, 220, 220, 180,
                         (s32 *)func_8822C93C, (s32 *)func_8822CC50,
                         (s32 *)func_8822C8E0, (s32 *)func_8822C904, 2, 0);
    *(u8 **)D_88234930 = (u8 *)&D_8800ED50[slot];
    *(s16 *)(*(u8 **)D_88234930 + 16) = width;
    *(s16 *)(*(u8 **)D_88234930 + 18) = 61;
    D_880068B4 = 0;
    D_88234718 = 1;
    return *(u8 **)D_88234930;
}
