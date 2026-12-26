#include "global.h"
#include "controller.h"
#include "fragment31.h"
#include "4CC20.h"
#include "fragments/lab_widget_tree/fragment38.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"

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
