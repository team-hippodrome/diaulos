#include "global.h"
#include "controller.h"
#include "fragment31.h"
#include "audio_cue_dispatch.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "fragment30_globals.h"


extern void Input_SetRepeatController(void *); // PORT: a pointer

void func_88229AE0(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h

void func_88229B08(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B4 = 1;
    Util_Free(D_882348C0);
}

extern s32 func_8821C0B0(void);

void func_88229B44(void) {
    LabPCTextList *menu;
    u32 buttons;

    buttons = D_80087200->buttonsPressed;
    menu = &D_882348C0->body.text;
    if (buttons & 0x4000) {
        Audio_PlayCue(72);
        func_88004990(D_882348C0->window->id, 0);
        D_880068B8 = 1;
    } else if (buttons & 0x8000) {
        func_8821C2F4();
        switch (menu->selected) {
        case 0:
        case 1:
        case 2:
            Audio_PlayCue(92);
            D_8823476C = menu->selected;
            func_8821B980(0x200, 1);
            break;
        case 3:
            Audio_PlayCue(311);
            func_8821B980(0x200, 0);
            break;
        }
        func_8821C0B0();
        func_8800225C(D_88006880, 0, 0);
        func_88004990(D_882348C0->window->id, 0);
        D_880068B8 = 1;
    } else {
        func_88002720(&menu->selected, menu->count, &menu->mask);
    }
}

extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c
void func_88229C88(void) {
    func_8821D930((u8 *)&D_882348C0->body);
}

// PORT: Util_Malloc is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
// PORT: func_88002AA8 is declared in fragment30_globals.h
extern s32 func_8821B924(u8);

// func_8821B924(i) is 1 when choice i equals the value held in D_88234758 (that choice is greyed out).
void func_88229CB0(void) {
    u32 i;
    s32 index;
    F29TextMask options;

    D_882348C0 = Util_Malloc(sizeof(*D_882348C0)); // PORT: was 0x68
    for (i = 0; i < 4U; i++) {
        D_882348C0->labels[i] = Text_GetString(0x25, i + 0x3B);
    }
    for (i = 0; i < 3; i++) {
        D_882348C0->disabled[i] = func_8821B924((u8)i) ? 1 : 0;
    }
    if (D_882348C0->disabled[0] + D_882348C0->disabled[1] + D_882348C0->disabled[2] == 0) {
        D_882348C0->disabled[3] = 1;
    } else {
        D_882348C0->disabled[3] = 0;
    }
    options.enabled = 1;
    options.flags = D_882348C0->disabled;
    func_88002AA8(&D_882348C0->body.text, 0, D_882348C0->labels, 4, 8, 1, 6, 0, 0, 0, 0, 0, 0, &options);
    D_882348C0->body.heading[0] = Text_GetString(0x25, 0x3A);
    D_882348C0->body.align = 0;
    D_882348C0->body.font = 4;
    D_882348C0->body.spacingX = 1;
    D_882348C0->body.spacingY = 4;
    index = func_88004804(&D_882348C0->body, 2, 0x4E, 0x93, 0, 1, 0xDC, 0xDC, 0xB4, func_88229B44, func_88229C88,
                          func_88229AE0, func_88229B08, 2, 0);
    D_882348C0->window = &D_8800ED50[index];
    D_880068B4 = 0;
}
