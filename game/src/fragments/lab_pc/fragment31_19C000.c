#include "global.h"
#include "fragment31.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "controller.h"
#include "fragment30_globals.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: Util_Malloc is declared in port_types.h
void Audio_PlayCue(u32);
void func_88004990(u8, u8);



extern void Input_SetRepeatController(void *); // PORT: a pointer


void func_88228D80(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h

void func_88228DA8(void) {
    if (D_882348A0->confirmed != 0) {
        D_882348A0->onConfirm();
    } else {
        Input_SetRepeatController(D_80087200);
        func_88001900();
        D_880068B4 = 1;
    }
    Util_Free(D_882348A0);
}

void func_88228E14(void) {
    LabPCTextList *menu = &D_882348A0->body.text; // PORT: named fields (were N64 offsets)

    if (D_80087200->buttonsPressed & 0x4000) {
        Audio_PlayCue(72);
        func_88004990(D_882348A0->window->id, 0);
        D_880068B8 = 1;
        D_882348A0->confirmed = 0;
    } else if (D_80087200->buttonsPressed & 0x8000) {
        func_88004990(D_882348A0->window->id, 0);
        D_880068B8 = 1;
        D_882348A0->confirmed = 2 - menu->selected;
        if (menu->selected == 1) {
            Audio_PlayCue(302);
        } else {
            Audio_PlayCue(72);
        }
    } else {
        func_88002720(&menu->selected, menu->count, &menu->mask);
    }
}

extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c
void func_88228F08(void) {
    func_8821D930((u8 *)&D_882348A0->body);
}

// Same code as fragment31_19BCA0's func_88228BCC on a 0x68-byte state at D_882348A0;
// GS loads three menu strings (39, 4-6) instead of two, passes func_88002AA8 a
// {1, &D_88233900} pair instead of D_88006020, and keeps arg2 at 0x64.
//@src/fragments/31/fragment31_19BCA0.c
void func_88228F30(s16 arg0, s16 arg1, LabWindowCallback arg2) {
    u8 i;
    F29TextMask options;

    D_882348A0 = Util_Malloc(sizeof(LabPcConfirmDialog)); // PORT: was 0x68
    for (i = 0; i < 3; i++) {
        D_882348A0->choices[i] = Text_GetString(0x27, i + 4);
    }
    options.enabled = 1;
    options.flags = (u8 *)&D_88233900;
    func_88002AA8(&D_882348A0->body.text, 0, D_882348A0->choices, 3, 8, 1, 6, 0, 0, 0, 0, 0, 1, &options);
    D_882348A0->body.heading[0] = Text_GetString(0x27, 2);
    D_882348A0->body.align = 0;
    D_882348A0->body.font = 4;
    D_882348A0->body.spacingX = 1;
    D_882348A0->body.spacingY = 4;
    D_882348A0->window = &D_8800ED50[func_88004804(&D_882348A0->body, 2, arg0, arg1, 4, 1, 0xDC, 0xDC, 0xB4, func_88228E14,
                                                   func_88228F08, func_88228D80, func_88228DA8, 0, 0)];
    D_880068B4 = 0;
    D_882348A0->onConfirm = arg2;
}
