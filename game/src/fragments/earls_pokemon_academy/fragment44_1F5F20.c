#include "global.h"
#include "fragment44.h"
#include "47580.h"

void func_8AF07CB0(UiNode *arg0, s32 arg1, s32 arg2) {
    UiColor_Set(UI_TEXT(arg0)->color, arg1);
    UiColor_Set(UI_TEXT(arg0)->color2, arg2);
}

void func_8AF07CBC(void) {
    func_8AF07CB0(D_8AF2C980, 0xC3A05AFF, 0xE1C38CFF);
    func_8AF07CB0(D_8AF2C984, 0xC3A05AFF, 0xE1C38CFF);
    func_8AF07CB0(D_8AF2C988, 0xC3A05AFF, 0xE1C38CFF);
    func_8AF07CB0(D_8AF2C98C, 0xC3A05AFF, 0xE1C38CFF);
    func_8AF07CB0(D_8AF2C990, 0xC3A05AFF, 0xE1C38CFF);
    func_8AF07CB0(D_8AF2C994, 0xC3A05AFF, 0xE1C38CFF);
    switch (D_8AF2C960) {
    case 1:
        UI_TEXT(D_8AF2C9C8)->entry = 7;
        func_8AF07CB0(D_8AF2C980, 0xFFFF00FF, 0xFFFF00FF);
        break;
    case 2:
        UI_TEXT(D_8AF2C9C8)->entry = 8;
        func_8AF07CB0(D_8AF2C988, 0xFFFF00FF, 0xFFFF00FF);
        break;
    case 3:
        UI_TEXT(D_8AF2C9C8)->entry = 9;
        func_8AF07CB0(D_8AF2C994, 0xFFFF00FF, 0xFFFF00FF);
        break;
    case 0:
        UI_TEXT(D_8AF2C9C8)->entry = 10;
        func_8AF07CB0(D_8AF2C984, 0xFFFF00FF, 0xFFFF00FF);
        break;
    case 4:
        UI_TEXT(D_8AF2C9C8)->entry = 11;
        func_8AF07CB0(D_8AF2C98C, 0xFFFF00FF, 0xFFFF00FF);
        break;
    case 5:
        UI_TEXT(D_8AF2C9C8)->entry = 12;
        func_8AF07CB0(D_8AF2C990, 0xFFFF00FF, 0xFFFF00FF);
        break;
    }
}

void func_8AF07EBC(void) {
    D_8AF2C964->status &= ~1;
    D_8AF2C968->status &= ~1;
    D_8AF2C96C->status &= ~1;
    D_8AF2C970->status &= ~1;
    D_8AF2C974->status &= ~1;
    D_8AF2C978->status &= ~1;
    switch (D_8AF2C960) {
    case 0:
        D_8AF2C964->status |= 1;
        break;
    case 1:
        D_8AF2C968->status |= 1;
        break;
    case 2:
        D_8AF2C96C->status |= 1;
        break;
    case 3:
        D_8AF2C970->status |= 1;
        break;
    case 4:
        D_8AF2C974->status |= 1;
        break;
    case 5:
        D_8AF2C978->status |= 1;
        break;
    }
}

void func_8AF07FF0(void) {
    D_8AF2C960 = 1;
}

/* mkdraft:func_8AF08000 begin */

/* PORT: func_8AF00504 is declared in fragment44.h */// PORT: as defined in game/src/fragments/earls_pokemon_academy/fragment44_1EE290.c
// PORT: func_8AF003A8 is declared in fragment44.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: UiNode_SetCallback is declared in 4EE50.h */ // PORT: void * where the definition takes a pointer
// PORT: func_8AC04744 is declared in fragment43.h
/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC02C80 is declared in fragment43.h

void func_8AF08000(void) {
    UiNode *page;

    func_8AF00504(0x20);
    func_8AF00504(0x4C);
    func_8AF00504(0x35);
    page = func_8AF003A8(0x4C);
    D_8AF2C9C8 = func_8AC06D8C(page, 0x736C6966);
    UI_TEXT(D_8AF2C9C8)->archive = 0x3B;
    UI_TEXT(D_8AF2C9C8)->entry = 7;
    func_8AC04744(&D_8AF2C9D0, page, 0x73686133, 0x736C6966);
    UiNode_SetCallback(func_8AC06D8C(page, 0x6579655F), &func_8AC00270, 0);
    page = func_8AF003A8(0x20);
    D_8AF2C964 = func_8AC06D8C(page, 0x74655F31);
    D_8AF2C968 = func_8AC06D8C(page, 0x74655F32);
    D_8AF2C96C = func_8AC06D8C(page, 0x74655F33);
    D_8AF2C970 = func_8AC06D8C(page, 0x74655F34);
    D_8AF2C974 = func_8AC06D8C(page, 0x74655F35);
    D_8AF2C978 = func_8AC06D8C(page, 0x74655F36);
    UiNode_SetCallback(D_8AF2C964, (s32 *)&func_8AF013D8, NULL);
    UiNode_SetCallback(D_8AF2C968, (s32 *)&func_8AF013D8, NULL);
    UiNode_SetCallback(D_8AF2C96C, (s32 *)&func_8AF013D8, NULL);
    UiNode_SetCallback(D_8AF2C970, (s32 *)&func_8AF013D8, NULL);
    UiNode_SetCallback(D_8AF2C974, (s32 *)&func_8AF013D8, NULL);
    UiNode_SetCallback(D_8AF2C978, (s32 *)&func_8AF013D8, NULL);
    D_8AF2C980 = func_8AC06D8C(page, 0x706F5F66);
    D_8AF2C984 = func_8AC06D8C(page, 0x69745F66);
    D_8AF2C988 = func_8AC06D8C(page, 0x77615F66);
    D_8AF2C98C = func_8AC06D8C(page, 0x74615F66);
    D_8AF2C990 = func_8AC06D8C(page, 0x736F5F66);
    D_8AF2C994 = func_8AC06D8C(page, 0x61695F66);
    D_8AF2C97C = func_8AC06D8C(page, 0x626F6F6B);
    func_8AC05E40(page, 0x6974656D, &D_8AF2C690);
    func_8AC05E40(page, 0x706F6B65, &D_8AF2C708);
    func_8AC05E40(page, 0x77617A61, &D_8AF2C780);
    func_8AC05E40(page, 0x61697368, &D_8AF2C7F8);
    func_8AC05E40(page, 0x74616D61, &D_8AF2C870);
    func_8AC05E40(page, 0x736F7361, &D_8AF2C8E8);
    page = func_8AF003A8(0x35);
    func_8AC02C80(page, 0x74697431, 0x74697432, &D_8AF2C998);
    D_8AF2C9C4 = func_8AC06D8C(page, 0x7469746C);
    UI_TEXT(D_8AF2C9C4)->archive = 0x36;
    UI_TEXT(D_8AF2C9C4)->entry = 0x10;
    func_8AF07EBC();
    D_8AF2C97C->status &= ~(1 << 1);
    D_8AF2C9CC = 0;
    D_8AF2BDDC = 1;
}
/* mkdraft:func_8AF08000 end */

void func_8AF08390(void) {
    static F43_49A8State *sObjs[7] = { &D_8AF2C690, &D_8AF2C708, &D_8AF2C780, &D_8AF2C7F8, &D_8AF2C870, &D_8AF2C8E8, NULL };
    static u16 sPhase = 0;
    s32 i;
    F43_49A8State *obj;
    s32 t;

    for (i = 0; i < 6; i++) {
        obj = sObjs[i];
        obj->colR = obj->colG = obj->colB = obj->colA = 0xFF; // one word store of -1 on the N64
        t = sPhase;
        if (i != D_8AF2C960) {
            obj->scaleX = 0.8f;
            obj->scaleY = D_80087E50[(u16)(t & 0xFFFF) >> 4] * 0.08f + 0.8f;
        } else {
            obj->scaleX = 1.0f;
            obj->scaleY = D_80087E50[(u16)((u16)t + 0x4000) >> 4] * 0.1f + 1.0f;
        }
    }
    sPhase += 0x1000;
}

s32 func_8AF00130(s32);
s32 func_8AF180F4();


s16 func_8AF084BC(s16 arg0)
{
  u16 temp_v0;
  u16 new_var;
  temp_v0 = *((u16 *) (((u8 *) D_8AF263C0) + 8));
  if (temp_v0 & 0x100)
  {
    D_8AF2C960 = 3;
    D_8AF2C960 = 1;
  }
  else
  {
    new_var = temp_v0;
    if (new_var & 0x400)
    {
      D_8AF2C960 = 3;
    }
    else
      if (new_var & 0x8000)
    {
      func_8AF00130(0xBF);
      arg0 = 0x13;
      func_8AF180F4();
    }
  }
  return arg0;
}
#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

s32 func_8AF00130(s32);                     /* extern */
M2C_UNK func_8AF08C90();                            /* extern */


s16 func_8AF08538(s16 arg0) {
    u16 temp_v0;

    temp_v0 = M2C_FIELD(D_8AF263C0, u16 *, 8);
    if (temp_v0 & 0x400) {
        D_8AF2C960 = 5;
    } else if (temp_v0 & 0x200) {
        D_8AF2C960 = 0;
    } else if (temp_v0 & 0x100) {
        D_8AF2C960 = 2;
    } else if (temp_v0 & 0x8000) {
        func_8AF00130(0xBF);
        arg0 = 8;
        func_8AF08C90();
    }
    return arg0;
}
s32 func_8AF10CD4();

s16 func_8AF085C8(s16 arg0)
{
  u16 temp_v0;
  temp_v0 = *((u16 *) (((u8 *) D_8AF263C0) + 8));
 if (0) { }
  if (temp_v0 & 0x200)
  {
    D_8AF2C960 = 1;
  }
  else
    if (temp_v0 & 0x400)
  {
    D_8AF2C960 = 4;
  }
  else
    if (temp_v0 & 0x8000)
  {
    func_8AF00130(0xBF);
    arg0 = 0xD;
    func_8AF10CD4();
  }
  return arg0;
}
#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

s32 func_8AF00130(s32);


s32 func_8AF08644(s16 arg0) {
    if (M2C_FIELD(D_8AF263C0, u16 *, 8) & 0x800) {
        D_8AF2C960 = 0;
    } else if (M2C_FIELD(D_8AF263C0, u16 *, 8) & 0x100) {
        D_8AF2C960 = 5;
    } else if (M2C_FIELD(D_8AF263C0, u16 *, 8) & 0x8000) {
        func_8AF00130(0xBF);
        func_8AF15EF0();
        arg0 = 0x10;
    }
    return arg0;
}
#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

s32 func_8AF00130(s32);                     /* extern */
M2C_UNK func_8AF1B5D4();                            /* extern */


s16 func_8AF086C4(s16 arg0) {
    u16 temp_v0;

    temp_v0 = M2C_FIELD(D_8AF263C0, u16 *, 8);
    if (temp_v0 & 0x800) {
        D_8AF2C960 = 1;
    } else if (temp_v0 & 0x200) {
        D_8AF2C960 = 3;
    } else if (temp_v0 & 0x100) {
        D_8AF2C960 = 4;
    } else if (temp_v0 & 0x8000) {
        func_8AF00130(0xBF);
        arg0 = 0x15;
        func_8AF1B5D4();
    }
    return arg0;
}
s32 func_8AF1C804();

s16 func_8AF08758(s16 arg0)
{
  unsigned int temp_v0;
  temp_v0 = *((u16 *) (((u8 *) D_8AF263C0) + 8));
  if (temp_v0 & 0x800)
  {
    D_8AF2C960 = 2;
  }
  else
    if (temp_v0 & 0x200)
  {
    D_8AF2C960 = 5;
  }
  else
    if (temp_v0 & 0x8000)
  {
    func_8AF00130(0xBF);
    arg0 = 0x17;
    func_8AF1C804();
  }
  return arg0;
}
/* mkdraft:func_8AF087D4 begin */
// PORT: func_8AC007FC is declared in fragment43.h

s16 func_8AF087D4(void) {
    s16 ret;
    s16 d1; // FAKE: d1..d5 are unused pads that walk the frame to 0x28 and put ret at 0x26(sp), state at 0x1a(sp); diff score 62 without them.
    s16 d2; // FAKE: see d1.
    s16 d3; // FAKE: see d1.
    s16 d4; // FAKE: see d1.
    s16 d5; // FAKE: see d1.
    s16 state;

    ret = 7;
    if (D_8AF2C9CC < 4) {
        D_8AF2C9CC++;
    } else {
        func_8AC007FC();
    }
    if (*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) {
        func_8AF00130(3);
        ret = 1;
    } else {
        state = D_8AF2C960;
        switch (D_8AF2C960) {
        case 0:
            ret = func_8AF084BC(7); break;
        case 1:
            ret = func_8AF08538(7); break;
        case 2:
            ret = func_8AF085C8(7); break;
        case 3:
            ret = func_8AF08644(7); break;
        case 5:
            ret = func_8AF086C4(7); break;
        case 4:
            ret = func_8AF08758(7); break;
        }
        if (state != D_8AF2C960) {
            func_8AF00130(1);
        }
    }
    func_8AF07EBC();
    func_8AF08390();
    func_8AF07CBC();
    return ret;
}
/* mkdraft:func_8AF087D4 end */

void func_8AF0894C(void) {
    Font_ResetDrawState();
    Font_EndDraw();
}
