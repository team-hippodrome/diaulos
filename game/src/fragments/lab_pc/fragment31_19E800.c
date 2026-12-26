#include "global.h"
#include "fragment30_globals.h"
void func_88002720(s16 *arg0, u16 arg1, F29TextMask *arg2); // PORT: as defined in fragment29_168330.c
#include "fragment31.h"
#include "3E40.h"
#include "controller.h"
#include "fragment30_globals.h"


// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void LabPC_OpenMessageDialog(s8*, s16, s16, s32, u8, u8, u8, u8, u8, s32*, s32*, s32*, void*);
void* Text_FormatString(void*, s32, s32, s32);



#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

M2C_UNK Audio_PlayCue(M2C_UNK);                     /* extern */
void func_88004990(u8, u8);                 /* extern */
void func_882026A4(u8 *arg0, s32 arg1);                    /* extern */ // PORT: as defined in game/src/fragments/lab_pc/fragment31_175260.c

// PORT: the 0x198-byte N64 block is read through its host layout (fragment31.h); the window, heading and label pointers
// were 4-byte words at N64 offsets, so the heading and labels were truncated and the window sizing crashed.
#define AD ((LabPCActionDialog *)D_88234910)

void func_8822B580(s32 arg0) {
    Audio_PlayCue(0x47);
    func_882026A4(D_882345F4, arg0);
    AD->chosen = 1;
    AD->action = arg0;
    if (AD->confirmed != 0) {
        func_88004990(AD->window->id, 8);
    } else {
        func_88004990(AD->window->id, 0);
    }
    D_880068B8 = 1;
}
extern void Input_SetRepeatController(void *); // PORT: a pointer


void func_8822B614(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

void func_8822B63C(void) {
    if (AD->confirmed == 0) {
        Input_SetRepeatController(D_80087200);
        AD->window->window.updateEnabled = 1; // (N64: the word at window + 0x2C)
        AD->content.text.active = 1;
        D_889041B8 = 2;
    }
}

void func_8822B6A4(void) {
    u32 buttons;
    LabPCTextList *menu;

    buttons = D_80087200->buttonsPressed;
    menu = &AD->confirm.text;
    if (buttons & 0x8000) {
        if (menu->selected == 0) {
            AD->confirmed = 1;
            switch (AD->content.text.selected) {
            case 2:
                func_8822B580(2);
                break;
            case 3:
                func_8822B580(3);
                break;
            case 1:
            case 4:
                func_8822B580(4);
                break;
            }
        } else {
            Audio_PlayCue(72);
            D_880068B8 = 1;
        }
        func_88004990(AD->confirmWindow->id, 0);
    } else if (buttons & 0x4000) {
        Audio_PlayCue(72);
        func_88004990(AD->confirmWindow->id, 0);
        D_880068B8 = 1;
    } else {
        func_88002720(&menu->selected, menu->count, &menu->mask);
    }
}

extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c
void func_8822B7E4(void) {
    func_8821D930((u8 *)&AD->confirm);
}


void func_8822B80C(void) {
    s32 index;

    index = func_88004804(&AD->confirm, 2, 380, 287, 4, 1, 220, 220, 180, func_8822B6A4, func_8822B7E4,
                          func_8822B614, func_8822B63C, 0, 1);
    AD->confirmWindow = &D_8800ED50[index];
    AD->window->window.updateEnabled = 0;
    AD->content.text.active = 2;
    D_880068B8 = 1;
}

s32 func_8821C0B0();
extern void func_8822AF00(void *);


void func_8822B8FC(void) {
    if (func_8821C0B0() == 0) {
        func_8822AF00(D_882345F4 + 0x3C);
    }
}


extern u8 func_88903B00[];
void func_8822B930(s32 arg0) {
    u8 buffer[128];
    LabPC_OpenMessageDialog(Text_FormatString(buffer, 128, 37, arg0),
        US_JP(380, 376), 287, 4, 219, 220, 180, 2, 0, &D_880068B4, &D_880068B8,
        func_88903B00, func_8822B8FC);
}


void func_8822B9C4(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

extern s32 *Item_GetName(u8);
// PORT: func_8004C54C is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
extern void func_88001900(void);
// PORT: Util_Free is declared in port_types.h

void func_8822B9EC(void) {
    if (AD->chosen != 0) {
        func_8004C54C(24, Item_GetName(AD->species));
        if (AD->action == 4) {
            if (AD->confirmed != 0) {
                func_8822B930(116);
            } else {
                func_8822B930(108);
            }
        } else {
            if (AD->action == 3) {
                func_8004C54C(25, AD->name);
            } else {
                func_8004C54C(25, Text_GetString(37, AD->action + 103));
            }
            if (AD->confirmed != 0) {
                func_8822B930(115);
            } else {
                func_8822B930(114);
            }
        }
    } else {
        func_88001900();
        D_880068B4 = 1;
    }
    Util_Free(D_88234910);
}

/* mkdraft:func_8822BAF8 begin */
extern s32 Item_IsMail(s32 arg0);
extern s32 func_8800005C(void);


void func_8822BAF8(void) {
    LabPCTextList *base;
    base = &AD->content.text;
    if (((u8 *)&D_889041B8)[0] == 0) {
        if (D_80087200->buttonsPressed & 0x4000) {
            Audio_PlayCue(0x48);
            func_88004990(AD->window->id, 0);
            D_880068B8 = 1;
        } else if (D_80087200->buttonsPressed & 0x8000) {
            // func_8800005C is s32 func_8800005C(void) (@src/fragments/29/fragment29_166060.c).
            if (func_8800005C() != 0) {
                switch (base->selected) {
                case 0:
                    func_8822B580(1);
                    break;
                case 1:
                    Audio_PlayCue(0x47);
                    func_8822B80C();
                    break;
                }
            } else if (Item_IsMail(AD->species) != 0) {
                switch (base->selected) {
                case 0:
                case 1:
                    func_8822B580(base->selected);
                    break;
                case 2:
                case 3:
                case 4:
                    Audio_PlayCue(0x47);
                    func_8822B80C();
                    break;
                }
            } else {
                func_8822B580(base->selected + 2);
            }
        } else {
            func_88002720(&base->selected, base->count, &base->mask);
        }
    }
}
/* mkdraft:func_8822BAF8 end */

/* mkdraft:func_8822BC58 begin */
extern void func_88002BA0(u8, u8, u8);
extern s32 TextureFont_Begin(s32, s32);
extern void TextureFont_SetSpacing(s32);
extern s32 func_8800005C(void);
extern s32 Font_MeasureString(s32, s32, const char *);
extern s32 Item_IsMail(s32);
extern void TextureFont_Printf(s32, s32, s32, const char *, ...);
extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c

// Storage list header, laid out like fragment31_1A5E10's LabPCStorageList. The
// two D_88234630 counters this function prints are at list 1 and list 3.
//@src/fragments/31/fragment31_1A5E10.c

// Draws the box and prints a storage list's count/capacity six pixels past its
// label's measured width: list 1 on names[0]'s row, list 3 on names[1]'s row.
// menu+0/menu+2 is the box origin and menu+8 points at the two label strings.
// When func_8800005C selects a fragment29 mode, only list 3's counts are
// printed, on names[0]'s row; otherwise a Pokemon in Item_IsMail's set
// (species 0x9E or 0xB5-0xBD) also gets list 1's counts above it. The second
// row's offset is the s16 at menu+0x16 plus 26.


void func_8822BC58(void) {
    LabPCTextList *menu = &AD->content.text;

    gSPDisplayList(D_800D0510++, D_80094E38);
    func_88002BA0(255, 255, 255);
    TextureFont_Begin(239, 0);
    TextureFont_SetSpacing(1);
    if (func_8800005C() != 0) {
        TextureFont_Printf(menu->x + Font_MeasureString(8, 1, (const char *)menu->strings[0]) + 6,
                     menu->y + 6, 0, "%d/%d",
                     ((LabPCStorageList *)D_88234630)[3].count,
                     ((LabPCStorageList *)D_88234630)[3].capacity);
    } else if (Item_IsMail(AD->species) != 0) {
        TextureFont_Printf(menu->x + Font_MeasureString(8, 1, (const char *)menu->strings[0]) + 6,
                     menu->y + 6, 0, "%d/%d",
                     ((LabPCStorageList *)D_88234630)[1].count,
                     ((LabPCStorageList *)D_88234630)[1].capacity);
        TextureFont_Printf(menu->x + Font_MeasureString(8, 1, (const char *)menu->strings[1]) + 6, // PORT: was a 4-byte stride
                     menu->spacing_y + menu->y + 26, 0, "%d/%d",
                     ((LabPCStorageList *)D_88234630)[3].count,
                     ((LabPCStorageList *)D_88234630)[3].capacity);
    }
    func_8821D930((u8 *)&AD->content);
}
/* mkdraft:func_8822BC58 end */


extern s32 func_882025B4(u32, u8);



extern u8 D_88233910[], D_88233914[], D_8823391C[];



// PORT: Util_Malloc is declared in port_types.h



// PORT: func_88002AA8 is declared in fragment30_globals.h

void func_8822BE00(u8 arg0) {
    F31RowSet rows;
    s32 limit;
    F29TextMask mask;
    u8 i;
    s16 sel;

    mask = D_88006020[0];
    sel = 0;
    D_88234910 = Util_Malloc(sizeof(LabPCActionDialog)); // PORT: was 0x198 (the N64 size)
    AD->species = arg0;
    AD->confirmed = 0;
    AD->chosen = 0;
    mask.flags = AD->flags;
    _bzero(mask.flags, 5);
    if (func_8800005C() != 0) {
        if (Item_IsMail(arg0) != 0) {
            rows.count = 2;
            rows.codes = D_88233910;
        } else {
            rows.count = 1;
            if (func_882025B4(4, arg0) != 0) {
                sel = 1;
            }
        }
    } else if (Item_IsMail(arg0) != 0) {
        rows.count = 5;
        rows.codes = D_88233914;
    } else {
        rows.count = 3;
        rows.codes = D_8823391C;
    }
    limit = rows.count;
    if (limit != 1) {
        for (i = 0; i < limit; i++) {
            if (*rows.codes == 3) {
                func_8004C54C(0x15, D_8800686D);
                AD->labels[i] = Text_FormatString(AD->name, 0x40, 0x25, 0x6A);
            } else {
                AD->labels[i] = Text_GetString(0x25, *rows.codes + 0x67);
            }
            if (func_882025B4(*rows.codes, arg0) != 0) {
                mask.enabled = 1;
                mask.flags[i] = 1;
                if (sel == i) {
                    sel++;
                }
            }
            rows.codes++;
        }
    }
    if (sel == limit) {
        LabPC_OpenMessageDialog((s8 *)Text_GetString(0x25, 0x6E), 0x17C, 0x11F, 4, 0xFF, 0xAA, 0x8C, 2, 0,
                                &D_880068B4, &D_880068B8, (s32 *)func_88903B00, (void (*)(void))D_88000E4C); // PORT: was (s32 *)D_880068B4, the flag's value as an address
        Util_Free(D_88234910);
        return;
    }
    if (limit == 1) {
        func_882026A4(D_882345F4, 4);
        func_8004C54C(0x18, Item_GetName(arg0));
        func_8822B930(0x6C);
        Util_Free(D_88234910);
        return;
    }
    func_88002AA8(&AD->content.text, 0, AD->labels, rows.count, 8, 1, 6, 0, 0, 0, 0, 0, sel, &mask);
    func_8004C54C(0x18, Item_GetName(arg0));
    AD->content.heading[0] = Text_FormatString(AD->heading, 0x80, 0x25, 0x6D);
    AD->content.align = 0;
    AD->content.font = 4;
    AD->content.spacingX = 1;
    AD->content.spacingY = 4;
    if (Item_IsMail(arg0) != 0) {
        for (i = 0; i < 2; i++) {
            AD->confirmLabels[i] = Text_GetString(0x25, i + 0x70);
        }
        func_88002AA8(&AD->confirm.text, 0, AD->confirmLabels, 2, 8, 1, 6, 0, 0, 0, 0, 0, 0, D_88006020);
        AD->confirm.heading[0] = Text_GetString(0x25, 0x6F);
        AD->confirm.align = 0;
        AD->confirm.font = 4;
        AD->confirm.spacingX = 1;
        AD->confirm.spacingY = 4;
    }
    // PORT: the slot index was also scaled by 0x4C (the N64 slot size) on top of the typed array's own stride
    AD->window = &D_8800ED50[func_88004804(&AD->content, 2, 0xA8, 0x93, 0, 1, 0xDC, 0xDC, 0xB4, func_8822BAF8, func_8822BC58,
                                           func_8822B9C4, func_8822B9EC, 2, 0)];
    D_880068B4 = 0; // PORT: was *(s32 *)D_880068B4, a store through the flag's value
}
