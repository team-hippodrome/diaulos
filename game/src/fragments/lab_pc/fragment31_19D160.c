#include "global.h"
#include "controller.h"
#include "fragment31.h"
#include "47580.h"
#include "4AC10.h"
#include "4CC20.h"
#include "audio_cue_dispatch.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "fragment30_globals.h"
extern void _bzero(void *, s32);


extern void Input_SetRepeatController(void *); // PORT: a pointer

void func_88229EE0(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h


void func_88229F08(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B4 = 1;
    Util_Free(D_882348D0);
}

void func_88229F44(void) {
    func_88004990(D_882348D0->window->id, 0);
    func_88004990(D_882348D0->listWindow->id, 0);
    func_88004990(D_882348D0->footerWindow->id, 0);
    D_880068B8 = 1;
}

extern void func_8821C0B0(void);
extern u8 D_88234758[];
#define CACHE D_882347C4
#define FLAGS ((u8 *)D_88234758)


s32 func_88229FB0(void) {
    LabPCTextList *state;
    LabPcCupGroupMenu *menu = D_882348D0;

    state = &menu->body.text;
    if (D_80087200->buttonsPressed & 0x4000) {
        Audio_PlayCue(0x48);
        if (menu->inList != 0) {
            menu->inList = 0;
            state->active = 1;
        } else {
            func_88229F44();
        }
    } else if (D_80087200->buttonsPressed & 0x8000) {
        if (menu->inList == 0 && state->selected == 3) {
            if (CACHE->count == 0 ||
                (CACHE->count == 1 && (*(u16 *)D_88234758 & 0x20) &&
                 *(s32 *)(FLAGS + 0x18) == 3)) {
                Audio_PlayCue(0x49);
            } else {
                Audio_PlayCue(0x47);
                menu->inList = 1;
                state->active = 2;
            }
        } else {
            func_8821C2F4();
            if (state->selected == 4) {
                Audio_PlayCue(0x137);
                func_8821B980(0x20, 0);
            } else {
                Audio_PlayCue(0x5C);
                if (state->selected == 3) {
                    *(s32 *)(FLAGS + 0x18) = menu->listSelected + 3;
                    *(u8 *)(FLAGS + 0x1C) = CACHE->custom[menu->listSelected].minLevel;
                    *(u8 *)(FLAGS + 0x1D) = CACHE->custom[menu->listSelected].maxLevel;
                } else {
                    *(s32 *)(FLAGS + 0x18) = state->selected;
                    *(u8 *)(FLAGS + 0x1C) = CACHE->builtin[state->selected]->minLevel;
                    *(u8 *)(FLAGS + 0x1D) = CACHE->builtin[state->selected]->maxLevel;
                }
                func_8821B980(0x20, 1);
            }
            func_8821C0B0();
            func_8800225C(D_88006880, 0, 0);
            func_88229F44();
        }
    } else {
        if (menu->inList != 0) {
            func_88002720(&menu->listSelected, CACHE->count, &menu->listMask);
        } else {
            func_88002720(&state->selected, state->count, &state->mask);
        }
    }
    if (state->selected == 3) {
        menu->listWindow->window.red = 0xDC;
        menu->listWindow->window.green = 0xDC;
        menu->listWindow->window.blue = 0xB4;
    } else {
        menu->listWindow->window.red = 0x96;
        menu->listWindow->window.green = 0x96;
        menu->listWindow->window.blue = 0x82;
    }
}

/* mkdraft:func_8822A2B4 begin */
extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw); // PORT: as defined in src/47580.c
// PORT: Text_GetString is declared in port_types.h
extern void func_88002820(s16 x, s16 y, s8 style, u8 **text, u16 count, s16 spacing, F29TextMask *mask); // PORT: as defined in src/fragments/pokemon_lab_support/fragment29_168330.c
extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c
extern void func_88002820(s16 x, s16 y, s8 style, u8 **text, u16 count, s16 spacing, F29TextMask *mask); // PORT: as defined in src/fragments/pokemon_lab_support/fragment29_168330.c
extern void func_8821D930(u8 *arg0); // PORT: as defined in src/fragments/lab_pc/fragment31_190BB0.c

// EntryCache186690 *: byte 0xC is the count of entries Deck_ReadEntries filled.
//@{src/fragments/31/fragment31_189760.c}
// Three 3-byte rows of RGB text colors indexed by the draw loop below.

// D_882348D0 is the 0xB0-byte block that func_8822A534 allocates.


void func_8822A2B4(void) {
    u32 row;
    s16 x;
    s16 y;
    LabPcCupGroupMenu *menu = D_882348D0;

    Font_ResetDrawState();
    Font_SetActive(4, 1);
    // Choice 3 (custom rules) shows the custom-set list in the side window.
    if (menu->body.text.selected == 3) {
        x = menu->listWindow->window.targetX + 0x13;
        if (D_882347C4->count == 0) {
            Font_SetLineHeight(0x14);
            Font_DrawString(D_8800687C, x, US_JP(0x90, 0x88), Text_GetString(0x25, 0x57), 1);
        } else {
            func_88002820(x, 0x90, 0, menu->names, D_882347C4->count, 4, &menu->listMask);
        }
    }
    Font_DrawString(D_8800687C, US_JP(0xB2, 0xAA), 0x142, Text_GetString(0x25, 0x56), 1);
    Font_SetActive(8, 1);
    // Rows 1 and 2 tint the label text; row 0 keeps the color left by the previous screen.
    for (row = 0, y = 0x15A; row < 3U; row++, y += 0x1A) {
        switch (row) {
        case 1:
            Font_SetEnvColor(D_8823370C[0], D_8823370C[1], D_8823370C[2], 0xFF);
            break;
        case 2:
            Font_SetEnvColor(D_8823370C[3], D_8823370C[4], D_8823370C[5], 0xFF);
            break;
        }
        Font_DrawString(D_8800687C, US_JP(0xB6, 0xAE), y, Text_GetString(0x25, row + 0x50), 1);
    }
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    for (row = 0, y = 0x15A; row != 3; y += 0x1A, row++) {
        Font_DrawString(D_8800687C, US_JP(0x100, 0xF8), y, Text_GetString(0x25, row + 0x53), 1);
    }
    func_8821D930((u8 *)&menu->body);
    if (menu->inList != 0) {
        // x is only set above when choice 3 is selected, which inList implies
        Ui_DrawGoldCorners(x - 6, menu->listSelected * 0x14 + 0x8A, menu->listWindow->window.targetWidth - 0x1D, 0x1C);
    }
}
/* mkdraft:func_8822A2B4 end */


extern u8 D_88234758[];
// PORT: Util_Malloc is declared in port_types.h
extern s32 Font_MeasureString(s32 font, s32 flags, const char *text);// PORT: as defined in game/src/47580.c
extern s32 func_88002958(u8 **strings, u16 count, s32 font, s16 style); // PORT: as defined in fragment29_168330.c
// PORT: func_88002AA8 is declared in fragment30_globals.h


void func_8822A534(void) {
    u32 i;
    F31TextMask state;
    LabPcCupGroupMenu *menu;
    u16 width;

    D_882348D0 = menu = Util_Malloc(sizeof(*D_882348D0)); // PORT: was 0xB0
    for (i = 0; i < 5; i++) {
        menu->labels[i] = Text_GetString(0x25, i + 0x4B);
    }
    for (i = 0; i < D_882347C4->count; i++) {
        menu->names[i] = (u8 *)D_882347C4->custom[i].name;
    }

    state.enabled = 0;
    state.flags = menu->flags;
    _bzero(state.flags, 5);
    menu->listMask.enabled = 0;
    menu->listMask.flags = menu->listFlags;
    _bzero(menu->listFlags, 8);
    menu->listSelected = 0;

    // The filter in effect is greyed out: choice 4 (no filter), a built-in set, or a custom set.
    if ((*(u16 *)D_88234758 & 0x20) == 0) {
        state.enabled = 1;
        menu->flags[4] = 1;
    } else {
        for (i = 0; i < 3; i++) {
            if (i == *(s32 *)((u8 *)D_88234758 + 0x18)) {
                state.enabled = 1;
                menu->flags[i] = 1;
            }
        }
        for (i = 0; i < D_882347C4->count; i++) {
            if (i + 3 == *(s32 *)((u8 *)D_88234758 + 0x18)) {
                menu->listMask.enabled = 1;
                menu->listFlags[i] = 1;
                if (i == menu->listSelected) {
                    menu->listSelected += 1;
                }
            }
        }
    }

    func_88002AA8(&menu->body.text, 0, menu->labels, 5, 8, 1, 6, 0, 0, 0, 0, 0, 0, &state);
    menu->body.heading[0] = Text_GetString(0x25, 0x4A);
    menu->body.align = 0;
    menu->body.font = 4;
    menu->body.spacingX = 1;
    menu->body.spacingY = 4;

    menu->window = &D_8800ED50[func_88004804(&menu->body, 2, 0xA7, 0x7C, 0, 1, 0xDC, 0xDC, 0xB4,
                                             (LabWindowCallback)func_88229FB0, func_8822A2B4, func_88229EE0,
                                             func_88229F08, 2, 0)];

    menu->listWindow = &D_8800ED50[func_88004804(NULL, 3, (s16)(menu->window->window.targetWidth + 0xAB), 0x7C, 0, 1,
                                                 0x96, 0x96, 0x82, D_88000E4C, D_88000E4C, D_88000E4C, D_88000E4C, 2, 0)];
    menu->listWindow->window.targetHeight = menu->window->window.targetHeight;

    if (D_882347C4->count == 0) {
        width = Font_MeasureString(4, 1, Text_GetString(0x25, 0x57));
    } else {
        width = func_88002958(menu->names, D_882347C4->count, 4, 1);
    }
    menu->listWindow->window.targetWidth = width;
    menu->listWindow->window.targetWidth =
        (menu->listWindow->window.targetWidth >= 62 ? menu->listWindow->window.targetWidth : 61) + 41;

    menu->footerWindow = &D_8800ED50[func_88004804(NULL, 3, 0xA7, 311, 0, 1, 0xDC, 0xDC, 0xB4, D_88000E4C, D_88000E4C,
                                                   D_88000E4C, D_88000E4C, 2, 0)];
    menu->footerWindow->window.targetWidth = 311;
    menu->footerWindow->window.targetHeight = 123;
    D_880068B4 = 0;
    menu->inList = 0;
}
