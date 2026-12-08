#include "global.h"
#include "fragment31.h"
#include "47580.h"
#include "641E0.h"
#include "audio_cue_dispatch.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "fragment30_globals.h"




// PORT: host layout of the block behind D_882348E0 (0x208 bytes on the N64: window pointer at 0, text at 4, result at 0x204).
typedef struct LabPCTextPrompt {
    u8 *window;
    char text[0x200];
    s32 result;
} LabPCTextPrompt;
#define PROMPT ((LabPCTextPrompt *)D_882348E0)

void func_8822AA20(void) {
    func_88001900();
    D_889041B4 = 1;
    D_880068B4 = 1;
}

// PORT: Util_Free is declared in port_types.h
void func_8822AA50(void) {
    if (PROMPT->result == 0) {
        func_88001900();
        D_889041B4 = 0;
    }
    Util_Free(D_882348E0);
}


void func_8822AA9C(void *arg0) { // PORT: a host pointer (the LabPCFieldSwapMotion request), was s32
    func_88004990(PROMPT->window[0], 0);
    if (arg0 != 0) {
        D_8800EF54 = arg0;
        func_800226C0(0x5D);
        func_800226C0(0x63);
        func_88232B50();
        D_889041B4 = 0;
        D_880068B4 = 0;
    } else {
        D_889041B4 = 2;
    }
    PROMPT->result = arg0 != 0; // PORT: arg0 is a pointer
}

// PORT: func_8004C874 is declared in port_types.h

extern void *func_8004C874(s32 arg0, s32 arg1); // PORT: as defined in src/4CC20.c
extern s32 func_80048E30(u8 *state, s32 x, s32 y, const char *text, s32 draw); // PORT: as defined in src/47580.c

void func_8822AB28(void) {
    gSPDisplayList(D_800D0510++, D_80094DE0);
    func_880008B0(178, 179, 204);
    func_800498C4();
    func_800496A4(4, 1);
    func_80048E30(D_8800687C, 178, 157, func_8004C874(37, 72), 1);
    func_80048E30(D_8800687C, 182, 189, PROMPT->text, 1);
    func_800499EC();
}
// PORT: Util_Malloc is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h

extern s32 func_8004C54C(s32 index, const void *value); // PORT: as defined in src/4CC20.c
extern void *func_8004C8A0(void *arg0, s32 arg1, s32 arg2, s32 arg3); // PORT: as defined in src/4CC20.c

void func_8822ABE8(u8 *arg0) {
    s32 result;

    D_882348E0 = Util_Malloc(sizeof(LabPCTextPrompt));
    result = func_88004804(0, 3, 0xA7, 0x92, 0, 1, 0xDC, 0xDC, 0xB4,
                           D_88000E4C, func_8822AB28, func_8822AA20, func_8822AA50, 2, 0);
    PROMPT->window = (u8 *)&D_8800ED50[result];
    *(s16 *)(PROMPT->window + 0x10) = 0xE5;
    *(s16 *)(PROMPT->window + 0x12) = 0x81;
    *(s32 *)(PROMPT->window + 0x2C) = 0;
    func_8004C54C(0x1A, arg0 + 0x34);
    func_8004C54C(0x1B, func_800635E0(arg0[1]));
    func_8004C8A0(PROMPT->text, 0x200, 0x25, 0x49);
    D_880068B4 = 0;
    D_88234746 = 3;
}
