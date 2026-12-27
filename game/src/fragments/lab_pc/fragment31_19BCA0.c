#include "global.h"
#include "controller.h"
#include "fragment31.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "fragment30_globals.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: Util_Malloc is declared in port_types.h
void Audio_PlayCue(u32);
void func_88004990(u8, u8);



extern void Input_SetRepeatController(void *); // PORT: a pointer

void func_88228A20(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h

void func_88228A48(void) {
    if (D_88234890->confirmed != 0) {
        D_88234890->onConfirm();
    } else {
        Input_SetRepeatController(D_80087200);
        func_88001900();
        D_880068B4 = 1;
    }
    Util_Free(D_88234890);
}

void func_88228AB4(void) {
    LabPCTextList *menu = &D_88234890->body.text; // PORT: named fields (were N64 offsets)
    u32 flags;

    flags = D_80087200->buttonsPressed;
    if (flags & 0x4000) {
        Audio_PlayCue(72);
        func_88004990(D_88234890->window->id, 0);
        D_880068B8 = 1;
        D_88234890->confirmed = 0;
        return;
    }
    if (flags & 0x8000) {
        func_88004990(D_88234890->window->id, 0);
        D_880068B8 = 1;
        D_88234890->confirmed = 1 - menu->selected;
        if (menu->selected == 0) {
            Audio_PlayCue(302);
        } else {
            Audio_PlayCue(72);
        }
    } else {
        func_88002720(&menu->selected, menu->count, &menu->mask);
    }
}

extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c
void func_88228BA4(void) {
    func_8821D930((u8 *)&D_88234890->body);
}

void func_88228BCC(s16 arg0, s16 arg1, LabWindowCallback arg2) {
    D_88234890 = Util_Malloc(sizeof(LabPcConfirmDialog)); // PORT: was 0x64
    D_88234890->choices[0] = Text_GetString(0x27, 7);
    D_88234890->choices[1] = Text_GetString(0x27, 8);
    func_88002AA8(&D_88234890->body.text, 0, D_88234890->choices, 2, 8, 1, 6, 0, 0, 0, 0, 0, 0, &D_88006020);
    D_88234890->body.heading[0] = Text_GetString(0x27, 0);
    D_88234890->body.align = 0;
    D_88234890->body.font = 4;
    D_88234890->body.spacingX = 1;
    D_88234890->body.spacingY = 4;
    D_88234890->window = &D_8800ED50[func_88004804(&D_88234890->body, 2, arg0, arg1, 4, 1, 0xDC, 0xDC, 0xB4, func_88228AB4,
                                                   func_88228BA4, func_88228A20, func_88228A48, 0, 0)];
    D_880068B4 = 0;
    D_88234890->onConfirm = arg2;
}
