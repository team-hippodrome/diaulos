#include "global.h"
#include "fragment30_globals.h"
void func_88002720(s16 *arg0, u16 arg1, F29TextMask *arg2); // PORT: as defined in fragment29_168330.c
#include "controller.h"
#include "fragment31.h"
#include "641E0.h"
#include "audio_cue_dispatch.h"
#include "4C2E0.h"
#include "fragment30_globals.h"


extern void Input_SetRepeatController(void *); // PORT: a pointer

void func_882211D0(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h
extern void func_88001900();

void func_882211F8(void) {
    func_88001900();
    D_880068B4 = D_88234820->unk_130;
    D_88234748 = D_88234820->menu.selected;
    Util_Free(D_88234820);
}

extern void func_88004990(u8, s32);
void func_8822123C(s32 arg0) {
    func_88004990(D_88234820->window->id, 0);
    D_880068B8 = 1;
    D_88234820->unk_130 = arg0;
}


extern u8 func_88903B00[];
extern void LabPC_OpenMessageDialog(s8 *title, s16 x, s16 y, s32 style, u8 red, u8 green, u8 blue, u8 delay,
                                    u8 kind, s32 *done, s32 *cancel, s32 *extra, void (*callback)(void));
// PORT: func_8004C54C is declared in port_types.h
extern s8 *Text_FormatString(void *, s32, s32, s32);
extern void func_8821B980(u16, s32);
extern s32 func_8821C0B0(void);
extern void func_882206A0(s32);
extern void func_88225BC0(u8 *);
extern void func_8822B43C(u8);
extern void func_8822BE00(s32);
// Input handler for the menu at D_88234820; nothing runs while D_889041B8 is set. A calls
// Audio_PlayCue(92), then dispatches on the selected entry (the u16 at D_88234820 + 0x2C) with
// the record at D_882345F4; entry 5 opens a LabPC message dialog when record byte 9 is
// nonzero. B calls Audio_PlayCue(72) and func_8822123C(1). Any other input goes to
// func_88002720 with the selection, the u16 at +0x10 and the buffer at +0x30.
void func_8822128C(void) {
    if (!D_889041B8) {
        if (D_80087200->buttonsPressed & A_BUTTON) {
            Audio_PlayCue(92);
            switch (D_88234820->menu.selected) {
                case 0:
                    func_8821C2F4();
                    if (D_882345F4[0x26] & 1) {
                        D_8823475C = 0xFD;
                    } else {
                        D_8823475C = D_882345F4[8];
                    }
                    func_8821B980(16, D_88234820->unk_128);
                    func_8821C0B0();
                    func_8822123C(1);
                    break;
                case 1:
                    func_8821C2F4();
                    D_8823475D = Pokemon_GetType1(D_882345F4[8]);
                    D_8823475E = Pokemon_GetType2(D_882345F4[8]);
                    func_8821B980(8, D_88234820->unk_12C);
                    func_8821C0B0();
                    func_8822123C(1);
                    break;
                case 2:
                    func_8822123C(0);
                    func_88228390();
                    break;
                case 3:
                    func_8822123C(0);
                    func_88225BC0(D_882345F4 + 8);
                    break;
                case 4:
                    func_8822123C(0);
                    func_882206A0(1);
                    break;
                case 5:
                    if (D_882345F4[9] != 0) {
                        func_8004C54C(24, Item_GetName(D_882345F4[9]));
                        LabPC_OpenMessageDialog(Text_FormatString(D_88234820->message, 128, 37, 102), 380, 287,
                                                4, 255, 170, 140, 2, 1, &D_88234820->window->window.updateEnabled, NULL,
                                                (s32 *)func_88903B00, D_88000E4C);
                    } else {
                        func_8822123C(0);
                        func_882206A0(2);
                    }
                    break;
                case 6:
                    func_8822123C(0);
                    func_8822BE00(D_882345F4[9]);
                    break;
                case 7:
                    func_8822123C(0);
                    func_8822ABE8(D_882345F4 + 8);
                    break;
                case 8:
                    func_8822123C(0);
                    func_8822B43C(D_882345F4[9]);
                    break;
            }
        } else if (D_80087200->buttonsPressed & B_BUTTON) {
            Audio_PlayCue(72);
            func_8822123C(1);
        } else {
            func_88002720(&D_88234820->menu.selected, D_88234820->menu.count, &D_88234820->menu.mask);
        }
    }
}

extern void LabPC_DrawSelectableTextList(void *, void *);
void func_8822157C(void) {
    LabPC_DrawSelectableTextList(D_88234820->window, &D_88234820->menu);
}

/* mkdraft:func_882215A8 begin */
// PORT: Util_Malloc is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
// PORT: func_88002AA8 is declared in fragment30_globals.h
extern s32 func_8821B7E4(u8 arg0);




void func_882215A8(volatile u8 arg0, s16 arg1) {
    s32 a3;
    u8 col;
    s32 i;
    F31TextMask state = *(F31TextMask *)D_88006020;
    D_88234820 = Util_Malloc(sizeof(*D_88234820)); // PORT: was 0x134
    if ((D_882345F4[0x26] & 1) != 0) {
        arg0 = 0xFD;
    }
    func_8004C54C(0x19, Species_GetName(arg0));
    if (D_882345F4[8] == 0xFC) {
        a3 = 0x19;
    } else {
        D_88234820->unk_128 = 1 - func_8821B7E4(arg0);
        if (D_88234820->unk_128 == 0) {
            a3 = 0x1A;
        } else {
            a3 = 0x19;
        }
    }
    D_88234820->strings[0] = Text_FormatString(D_88234820->name, 0x40, 0x25, a3);

    if (((D_882345F4[0x26] & 1) != 0) || (D_882345F4[8] == 0xFC)) {
        a3 = 0x1B;
    } else {
        col = Pokemon_GetType1(arg0);
        D_88234820->unk_12C = 1 - func_8821B81C(col, Pokemon_GetType2(arg0));
        if (D_88234820->unk_12C == 0) {
            a3 = 0x1C;
        } else {
            a3 = 0x1B;
        }
    }
    D_88234820->strings[1] = Text_GetString(0x25, a3);

    for (i = 2; i < 9; i++) {
        D_88234820->strings[i] = Text_GetString(0x25, i + 0x1B);
    }

    state.flags = D_88234820->flags;
    _bzero(state.flags, 9);
    if (D_882345F4[8] == 0xFC) {
        state.enabled = 1;
        state.flags[5] = 1;
        // FAKE: the read-back is the 1 just stored; copying it through col is what makes the
        // four stores share one materialized constant (1120 with a direct 1 in each store).
        col = state.flags[5];
        state.flags[4] = col;
        state.flags[1] = col;
        state.flags[0] = col;
        if (D_882345F4[9] == 0) {
            state.flags[7] = 1;
            state.flags[6] = state.flags[7];
        }
    } else if ((D_882345F4[9] == 0) || (D_882345F4[0x26] & 1)) {
        state.enabled = 1;
        state.flags[7] = 1;
        state.flags[6] = state.flags[7];
        if (D_882345F4[0x26] & 1) {
            state.flags[5] = 1;
            // FAKE: the inner assignment holds both stores in one register; two separate
            // statements abandon the match (465).
            a3 = (state.flags[4] = state.flags[5]);
            state.flags[1] = a3;
        }
    }
    if (Item_IsMail(D_882345F4[9]) == 0) {
        state.enabled = 1;
        state.flags[8] = 1;
    }
    func_88002AA8(&D_88234820->menu, 0, D_88234820->strings, 9, 8, 1, 6, 15, 16, 13, 16, 2, D_88234748,
                  &state);
    D_88234820->window = &D_8800ED50[func_88004804(&D_88234820->menu, 0, 0xA8, arg1, 0, 1, 0xDC, 0xDC, 0xB4,
                                                    &func_8822128C, &func_8822157C, &func_882211D0, &func_882211F8, 0,
                                                    0)];
    D_880068B4 = 0;
}
/* mkdraft:func_882215A8 end */
