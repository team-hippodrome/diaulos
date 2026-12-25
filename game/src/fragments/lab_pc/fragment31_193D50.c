#include "global.h"
#include "controller.h"
#include "fragment31.h"
#include "4CC20.h"
#include "641E0.h"
#include "C180.h"
#include "fragments/lab_pc_support/fragment36.h"
#include "fragments/lab_widget_tree/fragment38.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "35D40.h"
#include "3E40.h"
#include "fragment30_globals.h"
extern void _bzero(void *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: func_8004C54C is declared in port_types.h
// PORT: func_88002AA8 is declared in fragment30_globals.h



extern u8 func_88203FB4(void);
extern s32 func_8004C594(s32, s32);
// PORT: LabPC_OpenMessageDialog is declared in fragment38.h


void func_88220AD0(s16 arg0, s16 arg1) {
    u8 var_v0[512];

    func_8004C594(4, func_88203FB4());
    LabPC_OpenMessageDialog(Text_FormatString(var_v0, 512, 31, 19), arg0, arg1, 4,
                 220, 220, 180, 2, 0, &D_880068B4, &D_880068B8,
                 func_88903B00, D_88000E4C);
    D_88234660 = 0;
}

// PORT: the N64 kept the window pointer in the first word of the 128-byte block at D_88234800, in front of the
// text buffer at +4. A host pointer is 8 bytes and its upper half was overwritten by the first typed character
// (then the done callback dereferenced garbage), so it lives in its own variable.
static u8 *sKeyboardWindow;

void func_88220B80(void) {
    func_88004990(*sKeyboardWindow, 0);
    D_880068B8 = 1;
}

extern void func_8000612C(void);
void func_88220BB8(void) {
    func_8000612C();
    D_880068B8 = 0;
}



extern void GbText_EncodeString(void *arg0, void *arg1);
extern void GbMail_SetNationalityForLanguage(void *arg0);
// PORT: Util_Free is declared in port_types.h


void func_88220BDC(void) {
    void *src; // PORT: was s32, which truncated the host pointer
    s16 width;
    s16 height;
    s32 *sprite;
    u8 **entry_list;

    switch (*(s32 *)((u8 *)D_88234800 + 0x7C)) {
    case 0:
        width = 380;
        height = 287;
        break;
    case 1:
        width = 320;
        height = 240;
        break;
    }

    sprite = Item_GetName(*(u8 *)D_88234620);
    func_88221034(width, height, (u8 *)D_882345F4 + 0x3C, sprite);

    HAL_Strcpy((s8 *)((u8 *)D_88234800 + 0x6A), D_8800686D);

    *(u16 *)((u8 *)D_88234800 + 0x76) = *(u16 *)&D_8800686A;
    *(u8 *)((u8 *)D_88234800 + 0x78) = *((u8 *)D_882345F4 + 8);
    *(u8 *)((u8 *)D_88234800 + 0x79) = *(u8 *)D_88234620;

    GbText_EncodeString((u8 *)D_88234800 + 0x48, (u8 *)D_88234800 + 4);

    if (Game_GetLanguageMode() != 0) {
        GbMail_SetNationalityForLanguage((u8 *)D_88234800 + 4);
    }

    func_88202FA0((void *)D_882345F4, D_88234620);

    switch (((BoxEntry58 *)D_882345F4)->box->group->index) {
    case 0:
        *((u8 *)D_882345F4 + 0x27) = 0;
        src = (u8 *)D_88234630[0].entries + *(s8 *)((u8 *)D_882345F4 + 4) * 0x76;
        D_88234630[0].changed = 1;
        break;
    case 2:
        *((u8 *)D_882345F4 + 0x27) = func_88204050() + 1;
        D_88A01C3F[*((u8 *)D_882345F4 + 0x27)] = 1;
        D_88234660 = 1;
        src = (u8 *)D_88234630[2].entries + *((u8 *)D_882345F4 + 0x27) * 0x76 - 0x76;
        D_88234630[2].changed = 1;
        break;
    }

    _bcopy((u8 *)D_88234800 + 4, src, 0x76);
    func_887009A0();
    Util_Free(D_88234800);
}

// PORT: Util_Malloc is declared in port_types.h

void func_88220E08(s32 arg0) {
    s32 index;
    s16 x;
    s16 y;

    D_88234800 = Util_Malloc(128);
    *(s32 *)((u8 *)D_88234800 + 124) = arg0;
    _bzero((u8 *)D_88234800 + 4, 118);
    func_88700364(arg0, (u8 *)D_88234800 + 4, func_88220B80);
    x = func_887002F4();
    y = func_8870032C();
    index = func_88004804(0, 3, x, y, 0, 1, 220, 220, 180,
        (s32 *)func_88700CE4, (s32 *)func_88701240,
        (s32 *)func_88220BB8, (s32 *)func_88220BDC, 0, 0);
    sKeyboardWindow = (u8 *)&D_8800ED50[index];
    *(s16 *)(sKeyboardWindow + 16) = 385;
    *(s16 *)(sKeyboardWindow + 18) = 348;
    D_880068B4 = 0;
}

void func_88220F40(void) {
    D_880068B8 = 0;
}

extern void func_88220AD0(s16, s16);
void Input_SetRepeatController(s32 value);
void func_88001900(void);
// PORT: Util_Free is declared in port_types.h

void Util_Free(void *arg0); // PORT: as defined in src/3E40.c
void func_88220F4C(void) {
    if (D_88234660 != 0) {
        func_88220AD0((D_88234810->unk_23C), (D_88234810->unk_23E));
    } else {
        Input_SetRepeatController(D_80087200);
        func_88001900();
        D_880068B4 = 1;
    }
    Util_Free(D_88234810);
}

void func_88220FB8(void) {
    if (D_80087200->buttonsPressed & 0xC000) {
        func_88004990(D_88234810->window->id, 0);
        D_880068B8 = 1;
    }
}

extern void func_889033A0(void *arg0);// PORT: as defined in game/src/fragments/lab_widget_tree/fragment38_1D8990.c
void func_8822100C(void) {
    func_889033A0(&D_88234810->text);
}



void func_88221034(s16 arg0, s16 arg1, const void *arg2, const void *arg3) {
    D_88234810 = Util_Malloc(sizeof(*D_88234810)); // PORT: was 576
    D_88234810->unk_23C = arg0;
    D_88234810->unk_23E = arg1;
    func_8004C54C(23, arg2);
    func_8004C54C(24, arg3);
    D_88234810->line[0] = Text_FormatString(D_88234810->buf, 512, 31, 20);
    func_88002AA8(&D_88234810->text, 0, D_88234810->line, 1, 8, 1, 6, 15, 18, 13, 16, 0, 0, D_88006020);
    D_88234810->window = &D_8800ED50[func_88004804(&D_88234810->text, 0, arg0, arg1, 4, 1, 219, 220, 180, &func_88220FB8,
                                                   &func_8822100C, &func_88220F40, &func_88220F4C, 0, 0)];
    D_880068B4 = 0;
}
