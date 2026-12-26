#include "global.h"
#include "controller.h"
#include "fragment31.h"
#include "47580.h"
#include "4C2E0.h"
#include "fragments/lab_widget_tree/fragment38.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "fragment30_globals.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: Util_Malloc is declared in port_types.h
/* PORT: Text_GetString is declared in port_types.h */ // the declaration this file uses below



// PORT: the blocks behind D_882348F0 and D_88234900 as host structs (the N64 packed 4-byte pointers at +0/+4/+0x38, which
// truncated host pointers, and the text at +8 overlapped the 8-byte entry pointer).
typedef struct LabPCTipDialog {
    u8 *window;
    LabPCTextList list;
    u8 *line; // the list's single string
    char text[0x200];
} LabPCTipDialog;
#define TIP_DLG ((LabPCTipDialog *)D_882348F0)

typedef struct LabPCEntryDialog {
    u8 *window;
    u8 *entry;
    char title[0x40];
} LabPCEntryDialog;
#define ENTRY_DLG ((LabPCEntryDialog *)D_88234900)

void func_8822AD40(void) {
    D_880068B8 = 0;
}

extern void func_88220AD0(s32, s32);
void Input_SetRepeatController(s32 value);
// PORT: Util_Free is declared in port_types.h

void func_8822AD4C(void) {
    if (D_88234660 != 0) {
        func_88220AD0(US_JP(0x17C, 0x178), 0x11F);
    } else {
        Input_SetRepeatController(D_80087200);
        func_88001900();
        D_880068B4 = 1;
    }
    Util_Free(D_882348F0);
}

void func_8822ADB0(void) {
    if (D_80087200->buttonsPressed & 0xC000) {
        func_88004990(TIP_DLG->window[0], 0);
        D_880068B8 = 1;
    }
}

extern void func_889033A0(void *arg0);// PORT: as defined in game/src/fragments/lab_widget_tree/fragment38_1D8990.c
void func_8822AE04(void) {
    func_889033A0(&TIP_DLG->list);
}

// RGB text colors; the format strings push them as <COL1,PUSH,r,g,b,255>.
char *func_8822AE2C(char *arg0, u8 arg1, u8 arg2) {
    Color_RGB8 *color = &D_88233700[arg1];

    if (arg1 == 0) {
        sprintf(arg0, "<COL1,PUSH,%d,%d,%d,255>%s<COL1,POP>", color->r, color->g, color->b, Text_GetString(37, 9));
    } else {
        sprintf(arg0, "<COL1,PUSH,%d,%d,%d,255>%s %d<COL1,POP>", color->r, color->g, color->b, Text_GetString(37, arg1 + 9), arg2 + 1);
    }
    return arg0;
}






extern s32 func_8004C594(s32 index, s32 value);
// PORT: func_88002AA8 is declared in fragment30_globals.h
// PORT: func_8004C54C is declared in port_types.h
void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3);// PORT: as defined in game/src/4CC20.c


void func_8822AF00(const void *arg0) { // PORT: a pointer (was s32, truncated)
    s32 pad; // FAKE: unused local, only forces retail's frame (0x160) so result lands at 0x158
    s32 result;
    u8 buf1[0x80];
    u8 buf2[0x80];

    if (D_882347BC != 0) {
        D_882348F0 = Util_Malloc(sizeof(LabPCTipDialog));
        func_8004C54C(0x1A, arg0);
        switch (D_882347BC) {
        case 0x800:
            func_8004C54C(0x25, func_8822AE2C((char *)buf1, ((u8 *)D_8800EF54)[0], ((u8 *)D_8800EF54)[1]));
            func_8004C54C(0x28, func_8822AE2C((char *)buf2,
                                                      ((BoxEntry58 *)D_882345F4)->box->group->index,
                                                      ((BoxEntry58 *)D_882345F4)->box->index));
            result = 0x76;
            break;
        case 1:
            func_8004C594(2, ((u8 *)D_882345F4)[0x25] - 1);
            func_8004C594(3, ((u8 *)D_882345F4)[0x25]);
            result = 0x77;
            break;
        case 2:
            result = 0x78;
            break;
        case 4:
        case 8:
            result = 0x79;
            break;
        case 0x10:
            func_8004C54C(0x1B, Species_GetName(((u8 *)D_882345F4)[8]));
            func_8004C54C(0x1C, Species_GetName(D_8823475C));
            result = 0x7A;
            break;
        case 0x20:
            result = 0x7B;
            break;
        case 0x200:
            switch (D_8823476C) {
            case 0:
                result = 0x7C;
                break;
            case 1:
                result = ((u8 *)D_882345F4)[8] >= 0x98 ? 0x7D : 0x7E;
                break;
            case 2:
                result = 0x7F;
                break;
            }
            break;
        case 0x400:
            result = 0x80;
            break;
        default:
            result = 0x81;
            break;
        }
        TIP_DLG->line = Text_FormatString(TIP_DLG->text, 0x200, 0x25, result);
        func_88002AA8(&TIP_DLG->list, 0, &TIP_DLG->line, 1, 8, 1, 6, 0xF, 0x12, 0xD, 0x10, 0, 0, &D_88006020);
        TIP_DLG->window = (u8 *)&D_8800ED50[func_88004804(&TIP_DLG->list, 0, 0x17C, 0x11F, 4, 1, 0xFF, 0xAA, 0x8C, &func_8822ADB0, &func_8822AE04, &func_8822AD40, &func_8822AD4C, 0, 0)];
        D_880068B4 = 0;
        D_882347BC = 0;
    }
}

void func_8822B240(void) {
    D_880068B8 = 0;
}


void func_8822B24C(void) {
    func_88001900();
    D_880068B4 = 1;
    Util_Free(D_88234900);
}

void func_8822B284(void) {
    if (D_80087200->buttonsPressed & 0xC000) {
        func_88004990(ENTRY_DLG->window[0], 0);
        D_880068B8 = 1;
    }
}

/* mkdraft:func_8822B2D8 begin */

// FAKE: int return, not the callee's real void *. func_8822AE2C calls
// Text_GetString before any declaration, creating an implicit int() prototype in
// this file; a pointer-returning declaration here conflicts with it. Only the
// value is forwarded to Font_DrawString, so the return type does not affect
// codegen. Without this line the build fails on "conflicting types".
// PORT: Text_GetString is declared in port_types.h
extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw); // PORT: as defined in src/47580.c
extern void Font_SetLetterSpacing(s32);
extern void Font_DrawAlignedText(s32 x, s32 y, s32 mode, const char *text);// PORT: as defined in game/src/47580.c
extern void func_80047650(s32);

// Storage entry at D_88234900+4: byte 0x66 is the entry's name, halfword 0x72 its
// value. Header + first two rows are drawn unconditionally; the name value row,
// the count row and the textured panel only when the entry has a name.


void func_8822B2D8(void) {
    gSPDisplayList(D_800D0510++, D_80094DE0);
    func_880008B0(US_JP(210, 206), 257, 332);
    Font_ResetDrawState();
    Font_SetActive(4, 1);
    Font_DrawString(D_8800687C, 210, 235, ENTRY_DLG->title, 1);
    if (*(s8 *)(ENTRY_DLG->entry + 0x66) != 0) {
        Font_DrawString(D_8800687C, 280, 321,
                      (const char *)(ENTRY_DLG->entry + 0x66), 1);
        Font_DrawString(D_8800687C, 365, 321, (const char *)Text_GetString(13, 9), 1);
        Font_SetLetterSpacing(0);
        Font_PrintfAligned(400, 321, 0, D_882344F0,
                      *(u16 *)(ENTRY_DLG->entry + 0x72));
        Font_SetActive(8, 1);
        Font_SetLineHeight(26);
        Font_SetFlags(1);
        Font_DrawAlignedText(376, 267, 1, (const char *)ENTRY_DLG->entry);
        func_80047650(1);
    }
}
/* mkdraft:func_8822B2D8 end */

// PORT: func_8004C54C is declared in port_types.h
void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3);// PORT: as defined in game/src/4CC20.c
s32 *Item_GetName(u8 arg0);// PORT: as defined in game/src/641E0.c
void *func_8820137C(void *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_174460.c
void *func_8820137C(void *arg0); // PORT: as defined in src/fragments/lab_pc/fragment31_174460.c



void func_8822B43C(u8 arg0)
{
  D_88234900 = Util_Malloc(sizeof(LabPCEntryDialog));
  ENTRY_DLG->entry = func_8820137C(D_882345F4);
  func_8004C54C(0x18, Item_GetName(arg0));
  Text_FormatString(ENTRY_DLG->title, 0x40, 0x25, 0x75);
  ENTRY_DLG->window = (u8 *)&D_8800ED50[func_88004804(0, 3, 0xC7, 0xE0, 0, 1, 0xDC, 0xDC, 0xB4, &func_8822B284, &func_8822B2D8, &func_8822B240, &func_8822B24C, 2, 0)];
  *(s16 *)(ENTRY_DLG->window + 0x10) = 0x165;
  *(s16 *)(ENTRY_DLG->window + 0x12) = 0x81;
  D_880068B4 = 0;
}
