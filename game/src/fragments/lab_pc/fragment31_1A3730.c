#include "global.h"
#include "fragment31.h"
#include "4CC20.h"
#include "fragment30_globals.h"
extern void _bzero(void *, s32);


// PORT: Text_GetString is declared in port_types.h

extern s32 func_882025B4(s32, u8);
extern void LabPC_OpenMessageDialog(s8 *title, s16 x, s16 y, s32 style, u8 red, u8 green, u8 blue, u8 delay,
                                    u8 kind, s32 *done, s32 *cancel, s32 *extra, void (*callback)(void));

extern s32 func_88903B00[];
// PORT: func_88002AA8 is declared in fragment30_globals.h
extern s32 *Item_GetName(u8 arg0);// PORT: as defined in game/src/641E0.c
// PORT: func_8004C54C is declared in port_types.h
extern s32 Item_IsMail(s32);
s32 func_882304B0(LabPCItemActionMenu *menu, u8 index) {
    u32 i;
    s16 selection;
    s32 ok;
    F31TextMask mask = *(F31TextMask *)D_88006020;

    selection = 0;
    menu->item = index;
    menu->unused = 0;
    mask.flags = menu->flags;
    _bzero(mask.flags, 3);
    for (i = 0; i < 3; i++) {
        menu->labels[i] = Text_GetString(0x23, i + 0x12);
        ok = func_882025B4(i + 2, index);
        if (ok != 0) {
            mask.enabled = 1;
            mask.flags[i] = 1;
            if (selection == i) {
                selection++;
            }
        }
    }
    if (selection == 3) {
        LabPC_OpenMessageDialog(Text_GetString(0x23, 0x10), 320, 240, 4, 255, 170, 140, 2, 0, &D_880068B4,
                                &D_880068B8, func_88903B00, D_88000E4C);
        return 0;
    }
    func_88002AA8(&menu->content.text, 0, menu->labels, 3, 8, 1, 6, 0, 0, 0, 0, 0, selection, &mask);
    func_8004C54C(0x19, Item_GetName(index));
    menu->content.heading[0] = Text_FormatString(menu->heading, 0x80, 0x23, Item_IsMail(index) ? 0x15 : 0x16);
    menu->content.align = 0;
    menu->content.font = 4;
    menu->content.spacingX = 1;
    menu->content.spacingY = 4;
    return 1;
}
