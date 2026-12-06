#include "global.h"
#include "controller.h"
#include "229E0.h"
#include "fragment31.h"
#include "47580.h"
#include "4AC10.h"
#include "4CC20.h"
#include "517E0.h"
#include "585D0.h"
#include "74020.h"
#include "audio_cue_dispatch.h"
#include "fragments/lab_common_support/fragment39.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "fragment30_globals.h"


void LabPC_SwapBytePairContents(LabPCBytePair *arg0, LabPCBytePair *arg1) {
    LabPCBytePair temp = *arg0;
    *arg0 = *arg1;
    *arg1 = temp;
}

// Sort the pointed-to pair contents; the pointer-array positions do not move.
void LabPC_SortBytePairContents(LabPCBytePair **entries, s32 count, s32 (*compare)(LabPCBytePair *, LabPCBytePair *)) {
    LabPCBytePair **limit;
    LabPCBytePair **current;
    LabPCBytePair **cursor;

    limit = entries + count;
    for (current = entries; current < limit; current++) {
        cursor = current;
        while ((cursor > entries) && (compare(cursor[-1], cursor[0]) > 0)) {
            LabPC_SwapBytePairContents(cursor[0], cursor[-1]);
            cursor--;
        }
    }
}

// Compare active first-byte ranks, then second bytes descending, then addresses.
// LabPC_ApplyBytePairSortOrder selects the rank callback at state offset 0xE4.
s32 LabPC_CompareRankedBytePairs(LabPCBytePair *left, LabPCBytePair *right) {
    s32 result;
    u8 first_rank;

    first_rank = (*(u8 (**)(u8))(((u8 *)D_88234940) + 0xE4))(left->first);
    result = first_rank - (*(u8 (**)(u8))(((u8 *)D_88234940) + 0xE4))(right->first);
    if (result != 0) {
        return result;
    }
    result = right->second - left->second;
    return (result != 0) ? result : ((left == right) ? 0 : ((left < right) ? -1 : 1));
}

// Search the primary 250-byte order; absence returns 0, as does a match at index 0.
u8 LabPC_FindPrimaryByteOrderIndex(u8 value) {
    s32 i;

    for (i = 0; i < 250; i++) {
        if (D_88233920[i] == value) {
            return i;
        }
    }
    return 0;
}

// Alternate order selected by LabPC_ApplyBytePairSortOrder; the same index/absence convention.
u8 LabPC_FindAlternateByteOrderIndex(u8 value) {
    s32 i;

    for (i = 0; i < 250; i++) {
        if (D_88233A1C[i] == value) {
            return i;
        }
    }
    return 0;
}

extern s32 func_88A008CC(u8 *);
// Sort the selected collections and restore the selected pair's list position.
void LabPC_ApplyBytePairSortOrder(u8 mode) {
    u32 j;
    s32 group;
    s32 groups = 1;
    s32 count;
    s32 wrote;
    LabPCBytePair *work[256];
    LabPCBytePair **cursor;
    s32 alternate;
    s32 changed;
    LabPCBytePair selected;
    u8 *first;

    changed = 0;
    selected = *(LabPCBytePair *)func_88A00710(*(s32 *)((u8 *)D_88234940 + 0xDC), *(s16 *)(((LabPCSortControl *)(D_88234940 + 0xDC))->selection + 8));
    wrote = 0;
    if (func_8800005C() == 0 && *(s32 *)(D_88234940 + 0xDC) == 0) {
        groups = 4;
    }
    for (group = 0; group != groups; group++) {
        if (groups == 4) {
            if (group == 2) continue;
            count = (D_88A01C64 + group)[1];
            first = D_88A01C64;
            first += 2 * (D_88A01C64 + group)[5];
            first += 9;
        } else {
            first = func_88A00710(*(s32 *)(D_88234940 + 0xDC), 0);
            count = func_88A007BC(*(s32 *)(D_88234940 + 0xDC));
        }
        if (count >= 2) {
            if (!wrote) {
                *(s32 *)(D_88A01C64 + 4 * *(s32 *)((u8 *)D_88234940 + 0xDC) + 0x104) = 1;
                alternate = func_88A008CC(first);
                wrote = 1;
            }
            if (mode == 0) {
                *(u8 (**)(u8))((u8 *)D_88234940 + 0xE4) = alternate ? LabPC_FindAlternateByteOrderIndex : LabPC_FindPrimaryByteOrderIndex;
            } else {
                *(u8 (**)(u8))((u8 *)D_88234940 + 0xE4) = alternate ? func_80073600 : func_800735A0;
            }
            for (j = 0, cursor = work; j < count; j++, cursor++) {
                *cursor = (LabPCBytePair *)first;
                first += 2;
            }
            LabPC_SortBytePairContents(work, count, LabPC_CompareRankedBytePairs);
            changed = 1;
        }
    }
    if (changed) {
        first = func_88A00710(*(s32 *)(D_88234940 + 0xDC), 0);
        count = func_88A007BC(*(s32 *)(D_88234940 + 0xDC));
        for (j = 0; j < count; j++, first += 2) {
            if (first[0] == selected.first && first[1] == selected.second) break;
        }
        *(s16 *)(((LabPCSortControl *)(D_88234940 + 0xDC))->selection + 10) = j - (*(s16 *)(((LabPCSortControl *)(D_88234940 + 0xDC))->selection + 8) - *(s16 *)(((LabPCSortControl *)(D_88234940 + 0xDC))->selection + 10));
        func_88001D0C(((LabPCSortControl *)(D_88234940 + 0xDC))->selection);
    }
}

extern void Input_SetRepeatController(void *); // PORT: a pointer

void func_8822D750(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h

void func_8822D778(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B4 = 1;
    Util_Free(D_88234940);
}

// B closes the dialog; A applies the selected sort order before closing it.
void LabPC_UpdateSortDialogInput(void) {
    u8 *view;
    u32 pressed;

    pressed = D_80087200->buttonsPressed;
    view = (u8 *)D_88234940 + 0x20;
    if (pressed & B_BUTTON) {
        func_800226C0(72);
        func_88004990((*(u8 **)D_88234940)[0], 0);
        D_880068B8 = 1;
    } else if (pressed & A_BUTTON) {
        func_800226C0(68);
        LabPC_ApplyBytePairSortOrder(view[0x29]);
        func_88004990((*(u8 **)D_88234940)[0], 0);
        D_880068B8 = 1;
    } else {
        func_88002720(view + 0x28, *(u16 *)(view + 0xC), view + 0x2C);
    }
}

extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c
void func_8822D874(void) {
    func_8821D930(((u8 *)D_88234940) + 4);
}

// PORT: Util_Malloc is declared in port_types.h
// PORT: func_8004C874 is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
// PORT: func_88002AA8 is declared in fragment30_globals.h


// Create the two-choice sort dialog and attach its input and lifecycle callbacks.
void LabPC_CreateSortDialog(s32 collection, void *selection, void *label_override) {
    s32 message;
    u32 slot;
    void *label;
    u32 i;

    D_88234940 = Util_Malloc(232);
    *(s32 *)(D_88234940 + 0xDC) = collection;
    *(void **)(D_88234940 + 0xE0) = selection;
    for (i = 0; i < 2; i++) {
        *(void **)(D_88234940 + 0x54 + i * 4) = func_8004C874(33, i + 28);
    }
    func_88002AA8((u8 *)D_88234940 + 0x20, 0, (u8 **)(D_88234940 + 0x54), 2, 8, 1, 6, 0, 0, 0, 0, 0, 0, D_88006020);
    switch (collection) {
    case 0:
        message = func_8800005C() ? 17 : 18;
        label = func_8004C874(33, message);
        break;
    case 1:
        label = label_override;
        break;
    case 2:
        label = func_8004C874(33, 20);
        break;
    case 3:
        label = func_8004C874(33, 21);
        break;
    }
    func_8004C54C(74, label);
    *(void **)(D_88234940 + 12) = func_8004C8A0((u8 *)D_88234940 + 0x5C, 128, 33, 27);
    *(s32 *)(D_88234940 + 8) = 0;
    *(s32 *)(D_88234940 + 16) = 4;
    *(s16 *)(D_88234940 + 20) = 1;
    *(s16 *)(D_88234940 + 22) = 4;
    slot = func_88004804(D_88234940 + 4, 2, 320, 240, 4, 1, 220, 220, 180,
        (s32 *)LabPC_UpdateSortDialogInput, (s32 *)func_8822D874, (s32 *)func_8822D750, (s32 *)func_8822D778, 0, 0);
    *(u8 **)D_88234940 = (u8 *)&D_8800ED50[slot];
    D_880068B4 = 0;
}


void func_8822DB00(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}


#define CHOICE ((LabPCListChoiceState *)D_88234950)

// Free both child-allocation lists, their backing buffers and the shared owner.
void LabPC_DestroyOwnedLists(void) {
    u32 i;

    Input_SetRepeatController(D_80087200);
    D_880068B4 = 1;
    for (i = 0; i < CHOICE->pair.lists[0].count; i++) {
        Util_Free(CHOICE->names1[i]);
    }
    for (i = 0; i < CHOICE->pair.lists[1].count; i++) {
        Util_Free(CHOICE->names2[i]);
    }
    Util_Free(CHOICE->pair.lists[0].mask.flags);
    Util_Free(CHOICE->pair.lists[1].mask.flags);
    Util_Free(CHOICE->names1);
    Util_Free(CHOICE->names2);
    Util_Free(D_88234950);
}

void func_8822DC34(void) {
    func_88004990(CHOICE->unk_04[0], 0);
    func_88004990(CHOICE->unk_08[0], 0);
    D_880068B8 = 1;
}

// Handle menu/list selection and tint the choice window for the active list.
void LabPC_UpdateListChoiceDialogInput(void) {
    LabListColumn *list = NULL;
    s32 mode;

    mode = CHOICE->unk_10;
    switch (mode) {
    case 1:
        list = &CHOICE->pair.lists[0];
        break;
    case 2:
        list = &CHOICE->pair.lists[1];
        break;
    }
    if (CHOICE->unk_0C) {
        if (D_80087200->buttonsPressed & B_BUTTON) {
            func_800226C0(72);
            func_8822DC34();
        } else if (D_80087200->buttonsPressed & A_BUTTON) {
            func_800226C0(71);
            if (CHOICE->unk_10 == 0) {
                func_88208010(CHOICE->unk_00, 0, 0);
                func_8822DC34();
            } else {
                CHOICE->unk_0C = 0;
            }
        } else {
            func_88002720(&CHOICE->unk_10, 3, &CHOICE->mask);
        }
    } else {
        if (D_80087200->buttonsPressed & B_BUTTON) {
            func_800226C0(72);
            CHOICE->unk_0C = 1;
        } else if (D_80087200->buttonsPressed & A_BUTTON) {
            func_800226C0(71);
            func_88208010(CHOICE->unk_00, (u8)CHOICE->unk_10, (u8)list->selection);
            func_8822DC34();
        } else if (mode == 1 || mode == 2) {
            func_88002720(&list->selection, list->count, &list->mask);
        }
    }
    mode = CHOICE->unk_10;
    if (mode != 1 && mode != 2) {
        CHOICE->unk_08[28] = 150;
        CHOICE->unk_08[29] = 150;
        CHOICE->unk_08[30] = 130;
    } else {
        CHOICE->unk_08[28] = 220;
        CHOICE->unk_08[29] = 220;
        CHOICE->unk_08[30] = 180;
    }
}

extern void func_88002820(s16, s16, s8, u8 **, u16, s16, F31TextMask *);
// Draw the menu and selected list, then mark the focused row.
void LabPC_DrawListChoiceDialog(void) {
    u32 i;
    s16 x;
    s16 y;
    s16 cursor_y;
    LabListColumn *list = NULL;
    Box *entry = NULL; // PORT: the group's boxes are host-sized Box records (was a 24-byte stride)
    s16 row;

    switch (CHOICE->unk_10) {
    case 1:
        entry = &D_88A01C34[D_88A01C30[0].count];
        list = &CHOICE->pair.lists[0];
        break;
    case 2:
        entry = &D_88A01C34[D_88A01C30[0].count + D_88A01C30[1].count];
        list = &CHOICE->pair.lists[1];
        break;
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    func_88002BA0(255, 255, 255);
    func_8004D334(239, 0);
    func_8004D40C(2);
    func_8004D5B8(CHOICE->unk_2E, *(s16 *)(CHOICE->unk_04 + 14) + 19,
        0, D_88234540, D_88A01C34[0].count, D_88A01C34[0].capacity);
    if (CHOICE->unk_10 == 1 || CHOICE->unk_10 == 2) {
        x = CHOICE->pair.width + *(s16 *)(CHOICE->unk_08 + 12) + 30;
        y = *(s16 *)(CHOICE->unk_08 + 14) + 12;
        for (i = 0; i < list->count; i++) {
            func_88000FC4(x, y, 1, 2, entry->count, entry->capacity);
            y += 20;
            entry++;
        }
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    func_800498C4();
    func_800496A4(4, 1);
    if (CHOICE->unk_10 == 1 || CHOICE->unk_10 == 2) {
        func_88002820(*(s16 *)(CHOICE->unk_08 + 12) + 24,
            *(s16 *)(CHOICE->unk_08 + 14) + 11, 0,
            list->strings, list->count, CHOICE->pair.spacingY, (F31TextMask *)&list->mask);
    }
    x = *(s16 *)(CHOICE->unk_04 + 12) + 15;
    y = *(s16 *)(CHOICE->unk_04 + 14) + 13;
    func_800496A4(8, 1);
    func_88002820(x, y, 0, CHOICE->labels, 3, 6, &CHOICE->mask);
    func_800499EC();
    cursor_y = y;
    func_880009A8(CHOICE->unk_0C, x, (cursor_y += 26 * CHOICE->unk_10),
        CHOICE->unk_2C, 20, 5, 5);
    if (CHOICE->unk_0C == 0) {
        row = (CHOICE->unk_10 == 1) ? CHOICE->pair.lists[0].selection : CHOICE->pair.lists[1].selection;
        func_8004B314(*(s16 *)(CHOICE->unk_08 + 12) + 19,
            20 * row + *(s16 *)(CHOICE->unk_08 + 14) + 6,
            CHOICE->pair.totalWidth + 10, 26);
    }
}


extern s32 func_80049290(s32, s32, const char *);
void func_8822E290(u8 arg0, LabPCBytePair *arg1, LabPCBytePair *arg2) {
    u32 i;
    u8 mode;
    LabListColumn *list;
    u8 *box;
    u8 rgb[3];
    s16 side_x;
    u16 label_width;
    s32 side;

    D_88234950 = Util_Malloc(sizeof(LabPCListChoiceState));
    CHOICE->unk_00 = arg0;
    CHOICE->unk_0C = 1;
    CHOICE->unk_10 = 0;
    _bzero(CHOICE->unk_1C, 3);
    CHOICE->mask.enabled = 0;
    CHOICE->mask.flags = CHOICE->unk_1C;
    if (arg1->first == 0 || arg2->first == 0) {
        CHOICE->mask.enabled = 1;
        CHOICE->unk_1C[0] = 1;
        CHOICE->unk_10 = 1;
        Color_SetRGB((Color_RGBA8 *)rgb, 220, 220, 180);
    } else Color_SetRGB((Color_RGBA8 *)rgb, 150, 150, 130);
    for (i = 0; i < 3; i++) {
        CHOICE->labels[i] = func_8004C874(32, i + 16);
    }
    label_width = func_80049290(8, 1, CHOICE->labels[0]);
    CHOICE->unk_2C = label_width + 34;
    for (i = 0; i < 2; i++) {
        CHOICE->unk_2C = func_80049290(8, 1, CHOICE->labels[i + 1]) < CHOICE->unk_2C ?
            CHOICE->unk_2C : func_80049290(8, 1, CHOICE->labels[i + 1]);
    }
    CHOICE->unk_04 = (u8 *)&D_8800ED50[func_88004804(0, 3, 0, 0, 0, 1, 220, 220, 180,
        (s32 *)LabPC_UpdateListChoiceDialogInput, (s32 *)LabPC_DrawListChoiceDialog, (s32 *)func_8822DB00, (s32 *)LabPC_DestroyOwnedLists, 0, 0)]; // PORT: was D_8800ED50 + slot * 76 (N64 byte stride)
    box = (CHOICE->unk_04 + 4);
    if (arg0 == 0) {
        *(s16 *)(box + 8) = 169;
        *(s16 *)(box + 10) = 104;
    } else {
        *(s16 *)(box + 8) = 468;
        *(s16 *)(box + 10) = 104;
    }
    *(u16 *)(box + 12) = CHOICE->unk_2C + 31;
    *(u16 *)(box + 14) = 101;
    func_88003480(1, *(u16 *)(box + 12), *(u16 *)(box + 14), (s16 *)(box + 8), (s16 *)(box + 10));
    CHOICE->unk_2E = *(s16 *)(box + 8) + label_width + 21;
    if (arg0 == 0) {
        side = 0;
        side_x = *(u16 *)(box + 12) + *(s16 *)(box + 8) + 4;
    } else {
        side = 2;
        side_x = *(s16 *)(box + 8) - 5;
    }
    CHOICE->pair.unk_00 = 0;
    CHOICE->pair.font = 4;
    CHOICE->pair.spacingX = 1;
    CHOICE->pair.spacingY = 4;
    for (mode = 1; mode < 3; mode++) {
        if (mode == 1) {
            list = &CHOICE->pair.lists[0];
            list->count = func_8005CB38(D_88006868, 33);
            CHOICE->names1 = Util_Malloc(list->count * sizeof(u8 *));
            for (i = 0; i < list->count; i++) {
                CHOICE->names1[i] = Util_Malloc(9);
                func_8005EE88(D_88006868, i, CHOICE->names1[i]);
            }
            list->strings = CHOICE->names1;
        } else if (mode == 2) {
            list = &CHOICE->pair.lists[1];
            list->count = func_800532C4(17);
            CHOICE->names2 = Util_Malloc(list->count * sizeof(u8 *));
            for (i = 0; i < list->count; i++) {
                CHOICE->names2[i] = Util_Malloc(18);
                func_80053524(i, CHOICE->names2[i]);
            }
            list->strings = CHOICE->names2;
        }
        list->selection = 0;
        list->mask.enabled = 0;
        list->mask.flags = Util_Malloc(list->count);
        for (i = 0; i < list->count; i++) {
            if ((mode == arg1->first && i == arg1->second) || (mode == arg2->first && i == arg2->second)) {
                list->mask.enabled = 1;
                list->mask.flags[i] = 1;
                if (i == list->selection) list->selection++;
            } else list->mask.flags[i] = 0;
        }
    }
    CHOICE->unk_08 = (u8 *)&D_8800ED50[func_88004804(&CHOICE->pair, 1, side_x, 104, side, 1, rgb[0], rgb[1], rgb[2],
        (s32 *)D_88000E4C, (s32 *)D_88000E4C, (s32 *)D_88000E4C, (s32 *)D_88000E4C, 0, 0)]; // PORT: was D_8800ED50 + slot * 76 (N64 byte stride)
    D_880068B4 = 0;
}
