#include "global.h"
#include "controller.h"
#include "fragment31.h"
#include "4CC20.h"
#include "641E0.h"
#include "audio_cue_dispatch.h"
#include "fragments/lab_widget_tree/fragment38.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "fragment30_globals.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: Util_Malloc is declared in port_types.h
s32 func_882304B0(LabPCItemActionMenu *, u8);



extern void Input_SetRepeatController(void *); // PORT: a pointer

void func_882306E0(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

void func_88001900(void);
// PORT: Util_Free is declared in port_types.h

void Util_Free(void *arg0); // PORT: as defined in src/3E40.c
void func_88230708(void) {
    if (D_882349A0->cancelled != 0) {
        func_88001900();
    } else {
        func_88213BE4(0x12, 0);
    }
    D_880068B4 = 1;
    D_882346F4 = 0;
    Util_Free(D_882349A0);
}

// PORT: func_8004C54C is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
extern void func_88A017B4(u8, s32);
void func_88230770(void) {
    LabPCTextList *list;
    s32 pressed;

    pressed = D_80087200->buttonsPressed;
    list = &D_882349A0->menu.content.text;
    if (pressed & B_BUTTON) {
        Audio_PlayCue(72);
        D_882349A0->cancelled = 1;
        func_88004990(D_882349A0->window->id, 0);
        D_880068B8 = 1;
        return;
    }
    if (pressed & A_BUTTON) {
        Audio_PlayCue(93);
        func_88A017B4(D_882349A0->menu.item, list->selected);
        if (Item_IsMail(D_882349A0->menu.item) != 0) {
            func_8004C54C(26, Text_GetString(35, list->selected + 18));
        }
        func_88004990(D_882349A0->window->id, 0);
        D_880068B8 = 1;
        return;
    }
    func_88002720(&list->selected, list->count, &list->mask);
}


extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c
void func_88230878(void) {
    func_8821D930((u8 *)&D_882349A0->menu);
}


void func_882308A0(u8 arg0) {
    
    s32 idx;

    D_882349A0 = Util_Malloc(sizeof(*D_882349A0));
    if (func_882304B0(&D_882349A0->menu, arg0) == 0) {
        Util_Free(D_882349A0);
        return;
    }
    idx = func_88004804(
        &D_882349A0->menu,
        2,
        320,
        240,
        4,
        1,
        220,
        220,
        180,
        func_88230770,
        func_88230878,
        func_882306E0,
        func_88230708,
        0,
        0
    );
    D_882349A0->window = &D_8800ED50[idx];
    D_882349A0->cancelled = 0;
    D_880068B4 = 0;
    D_882346F4 = 1;
}


void func_882309B0(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

void func_88001900(void);
// PORT: Util_Free is declared in port_types.h
void func_882309D8(void) {
    if (D_882349B0->cancelled != 0) {
        func_88001900();
        D_880068B4 = 1;
    } else {
        func_88214330();
    }
    D_882346F4 = 0;
    Util_Free(D_882349B0);
}

void func_88230A38(void) {
    func_88004990(D_882349B0->windows[0]->id, 0);
    func_88004990(D_882349B0->windows[1]->id, 0);
    D_880068B8 = 1;
}

extern void func_882026A4(u8 *arg0, s32 arg1);// PORT: as defined in game/src/fragments/lab_pc/fragment31_175260.c
extern void func_882026A4(u8 *arg0, s32 arg1); // PORT: as defined in src/fragments/lab_pc/fragment31_175260.c

void func_88230A88(void) {
    LabPCTextList *menu = &D_882349B0->menu.content.text;
    u32 buttons = D_80087200->buttonsPressed;

    if (buttons & 0x4000) {
        Audio_PlayCue(0x48);
        D_882349B0->cancelled = 1;
        func_88230A38();
    } else if (buttons & 0x8000) {
        func_88214394();
        func_882026A4(D_882345F4, menu->selected + 2);
        func_88230A38();
    } else {
        func_88002720(&menu->selected, menu->count, &menu->mask);
    }
}

extern void func_889033A0(void *arg0);// PORT: as defined in game/src/fragments/lab_widget_tree/fragment38_1D8990.c
void func_88230B2C(void) { func_889033A0(&D_882349B0->question); func_8821D930((u8 *)&D_882349B0->menu); }

// PORT: func_88002AA8 is declared in fragment30_globals.h

// PORT: Util_Free is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h


void func_88230B64(void) {
    s16 x;

    D_882349B0 = Util_Malloc(sizeof(*D_882349B0)); // PORT: was 0x224
    D_882349B0->cancelled = 0;
    if (func_882304B0(&D_882349B0->menu, ((u8 *)D_882345F4)[9]) == 0) {
        Util_Free(D_882349B0);
        return;
    }
    func_8004C54C(24, Item_GetName(*D_88234620));
    D_882349B0->strings[0] = Text_FormatString(D_882349B0->text, 256, 35, 23);
    func_88002AA8(&D_882349B0->question, 0, D_882349B0->strings, 1, 8, 1, 6, 15, 18, 13, 16, 0, 0,
                  D_88006020);
    func_880048D4(&D_882349B0->question, 0, 112, 208, 0, 1, 220, 220, 180, func_88230A88, func_88230B2C,
                  func_882309B0, func_882309D8, 0, 0, 4);
    D_882349B0->windows[0] = &D_8800ED50[4]; // PORT: was D_8800EE80
    x = D_882349B0->windows[0]->window.targetX + D_882349B0->windows[0]->window.targetWidth + 5;
    func_880048D4(&D_882349B0->menu, 2, x,
                  208, 0, 1, 220, 220, 180, D_88000E4C, D_88000E4C, D_88000E4C, D_88000E4C, 0, 0, 5);
    D_882349B0->windows[1] = &D_8800ED50[5]; // PORT: was D_8800EECC
    D_880068B4 = 0;
}

// Viewed as s16 words: [4] and [5] are the count and limit fields of the F29Callbacks
// transition state that func_88005B60 initializes.
//@src/fragments/29/fragment29_16BBA0.c

// Writes half the transition length to *half and maps the remaining count onto a
// rounded alpha ramp, 255 at the start through 0 at the midpoint to -255 at the end.
void func_88230D80(s16 *half, s16 *alpha) {
    f32 value;
    f32 rounding;

    *half = D_8800EF50.limit >> 1;
    value = 255.0f * (D_8800EF50.count - *half) / *half;
    if (value > 0.0f) {
        rounding = 0.5f;
    } else {
        rounding = -0.5f;
    }
    *alpha = rounding + value;
    if (*alpha >= 256) {
        *alpha = 255;
    } else if (*alpha < -255) {
        *alpha = -255;
    }
}

void func_88230E38(void) {
    s16 half;
    s16 alpha;
    s32 level;

    func_88230D80(&half, &alpha);
    if (half >= D_8800EF58) {
        alpha = -alpha;
    }
    level = (255 - alpha) >> 1;
    gSPDisplayList(D_800D0510++, D_88233B20);
    gDPSetPrimColor(D_800D0510++, 0, level, 0, 0, 0, 255);
}
