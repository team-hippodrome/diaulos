#include "global.h"
#include "controller.h"
#include "fragment31.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: Util_Free is declared in port_types.h
// PORT: Util_Malloc is declared in port_types.h
void Font_SetFlags(u16);
void func_80047650(u16);
s32 func_8004C594(s32, s32);
void *func_8820137C(void *arg0); // PORT: as defined in src/fragments/lab_pc/fragment31_174460.c
s32 func_88A0083C(u8*);
extern void Gfx_SetScissorRect(Gfx **,s16,s16,s16,s16);
#include "3A00.h"
#include "47580.h"
#include "4CC20.h"
#include "517E0.h"
#include "641E0.h"
#include "74020.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "fragments/lab_widget_tree/fragment38.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "36300.h"
#include "fragment30_globals.h"
extern void _bzero(void *, s32);
extern void func_80006F70(Gfx **,s16,s16,s16,s16);
extern void *func_88A00938(void *);
extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw); // PORT: as defined in src/47580.c
extern void func_882027F0(void *,s16,s16,s16,s32,s32,s32);
extern u8 func_88203FB4(void);







extern void func_88002820(s16 x, s16 y, s8 style, u8 **text, u16 count, s16 spacing, F29TextMask *mask); // PORT: as defined in src/fragments/pokemon_lab_support/fragment29_168330.c


void func_8821D930(u8 *arg0) {
    LabHeadedText *data = (LabHeadedText *)arg0; // PORT: host-typed kind-2 content (heading pointer was read as u32)
    LabPCTextList *entry = &data->text;

    gSPDisplayList(D_800D0510++, D_80094DE0);
    func_880008B0(data->ruleX, data->ruleY, data->ruleWidth);
    Font_ResetDrawState();
    Font_SetLineHeight(0x14);
    Font_SetActive(data->font, data->spacingX);
    Font_PrintfAligned(data->x, data->y, data->align, (const char *)data->heading[0]);
    Font_SetActive(entry->font, entry->spacing_x);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    func_88002820(entry->x, entry->y, (s8)entry->align, entry->strings, entry->count, entry->spacing_y, &entry->mask);
    Font_EndDraw();
    func_880009A8(entry->active == 1, entry->x, 26 * entry->selected + entry->y, entry->width, 0x14, 6, 6);
}

u8 *func_8821DA70(s32 arg0) {
    switch (arg0) {
        case 0:
        case 1:
        case 2:
            return func_88216D54(arg0);
        case 3:
        case 4:
        case 5:
            return func_88213A3C(arg0);
    }
    // PORT: v0 unreachable: func_882206A0's callers pass 0..5.
}

extern s32 GbSave_GetRecordCapacity(s32);
// PORT: mem_pool_alloc is declared in main_pool.h


void func_8821DAC0(void *pool, StorageListView *arg1, StorageListView *arg2) { // PORT: typed (were u8 **)
    s16 count;
    StorageListView *p;
    s32 i;

    count = GbSave_GetRecordCapacity(0x22) + Save_GetRecordCapacity(0x12) * 2 + 0x72;
    arg1->entries = mem_pool_alloc(pool, count * sizeof(u8 *)); // PORT: host pointer slots (were 4 bytes)
    arg2->entries = mem_pool_alloc(pool, count * sizeof(u8 *));
    p = arg1;
    for (i = 0; i < 2; i++) {
        // PORT: the scroll record at N64 +8 (was p + 2 on a u8 **, +16 on the host)
        func_88001C6C(&p->scroll, 1, 7, 0xD2, 23, 12,
                      (s32)(540.0f / Display_GetRefreshRate() + ((540.0f / Display_GetRefreshRate() > 0.0f) ? 0.5f : -0.5f)),
                      32, 32, 0xF0C, 70);
        p = arg2;
    }
}

extern s32 GbSave_GetRecordCapacity(s32);
// PORT: mem_pool_alloc is declared in main_pool.h
void func_8821DC48(void *pool, u8 *arg1, u8 *arg2, u8 *arg3) {
    s16 count;
    u8 *entries[3];
    s32 i;

    count = GbSave_GetRecordCapacity(0x22) + Save_GetRecordCapacity(0x12) * 2 + 0x72;
    entries[0] = arg1;
    entries[1] = arg2;
    entries[2] = arg3;
    for (i = 0; i < 3; i++) {
        if (i == 0) {
            *(void **)entries[i] = mem_pool_alloc(pool, count * sizeof(u8 *)); // PORT: host pointer slots (were 4 bytes)
        } else {
            *(void **)entries[i] = mem_pool_alloc(pool, D_882345F0 * sizeof(u8 *));
        }
        func_88001C6C(entries[i] + 8, 1, 7, 0xC7, 23, 12,
                      (s32)(540.0f / Display_GetRefreshRate() + ((540.0f / Display_GetRefreshRate() > 0.0f) ? 0.5f : -0.5f)),
                      32, 32, 0xF0C, 70);
    }
}

// PORT: host layout of the block behind D_882347F0 (the Lab PC item screens that func_882206A0 opens, 0x4A8 bytes on
// the N64). Offsets in comments are the N64's. The window, list and scroll pointers, the embedded choice dialog and move
// pane and the key function are host-sized, so the fields after 0x08 sit at other host offsets.
typedef struct LabPCUseItem {
    /* 0x00 */ s32 mode;                        // func_882206A0's argument: 0..5
    /* 0x04 */ s32 phase;                       // 1 browsing, 2 chosen, 3/4 move or item pane, 5..7 asking
    /* 0x08 */ LabWindowNode *window;           // the list window
    /* 0x0C */ StorageListView *list;           // entries and scroll record of the list shown
    /* 0x10 */ StorageListScrollRecord *scroll; // &list->scroll
    /* 0x14 */ LabPCChoiceDialog choice;        // the two-choice dialog (window at 0x14, text list at 0x18, result at 0x54)
    /* 0x58 */ LabPCControllerMovePane pane;    // the move pane (window at 0x58, state at 0x68)
    /* 0x6C */ s16 x, y, left, top, width, row_height;
    /* 0x78 */ u32 color1;
    /* 0x7C */ s16 x2, y2, width2, height2;
    /* 0x84 */ u32 color2;
    /* 0x88 */ s16 x3, y3, width3, height3;
    /* 0x90 */ u32 color3;
    /* 0x94 */ s16 text_x, text_y, text_x2, text_x3;
    /* 0x9C */ u8 states[0x400];                // per list entry: 1 disabled, 2 marked
    /* 0x49C */ s32 confirmed;
    /* 0x4A0 */ u8 delay;
    /* 0x4A4 */ u8 (*sortKey)(u8);              // maps a species to its sort key (func_8821FFB4)
    /*       */ s16 count;                      // N64: the word at +4 of the list (the entries found by func_88220050)
} LabPCUseItem;
#define USE_ITEM ((LabPCUseItem *)D_882347F0)
#define USE_WINDOW(node) ((LabWindowNode *)(node))

void func_8821DE04(void) {
    if (USE_ITEM->mode == 0) {
        func_8821E0BC();
        return;
    }
    USE_ITEM->phase = 1;
    USE_ITEM->window->window.updateEnabled = 1;
}


// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h

// Menu update for the LabPC screen holding the record at D_882345F4. Each test asks
// func_88202158 for one action mask; a hit either stores a new mode (3 or 4) for
// func_8821EB00 or opens a LabPC message dialog anchored at the s16 pair at D_882347F0 + 0x6C
// and + 0x6E, whose two text buffers sit at +0x2C and +0x30 of the entry at D_882347F0 + 8.
// No matching action falls through to func_8821E73C(5).


void func_8821DE58(void) {
    u8 buffer[0x80];

    if (((*(u8 *)((u8 *)D_882345F4 + 0xA)) != 0) && ((*(u8 *)((u8 *)D_882345F4 + 0xB)) != 0) &&
        ((*(u8 *)((u8 *)D_882345F4 + 0xC)) != 0) && ((*(u8 *)((u8 *)D_882345F4 + 0xD)) != 0) &&
        (func_88202158(D_88234620, 2) != 0)) {
        USE_ITEM->phase = 3;
        func_8821EB00();
        return;
    }
    if (func_88202158(D_88234620, 0x200) != 0) {
        USE_ITEM->phase = 4;
        func_8821EB00();
        return;
    }
    if ((*(u8 *)((u8 *)D_882345F4 + 9) == 0x70) && (func_88202158(D_88234620, 0xFC00) != 0)) {
        LabPC_OpenMessageDialog(
            Text_GetString(0x25, 0x63), (s16)(USE_ITEM->x + 0xAB),
            (s16)(USE_ITEM->y + 0xA3), 4, 0xFF, 0xAA, 0x8C, 2, 2,
            &USE_ITEM->window->window.updateEnabled,
            &USE_ITEM->window->window.drawEnabled, (s32 *)D_88000E4C, func_8821DE04);
        return;
    }
    if (((*(u8 *)((u8 *)D_882345F4 + 0x26) & 2) != 0) && (func_88202158(D_88234620, 0x1000) != 0)) {
        func_8004C54C(0x1A, ((u8 *)D_882345F4 + 0x3C));
        LabPC_OpenMessageDialog(
            Text_FormatString(buffer, 0x80, 0x25, 0x65), (s16)(USE_ITEM->x + 0xAB),
            (s16)(USE_ITEM->y + 0xA3), 4, 0xFF, 0xAA, 0x8C, 2, 2,
            &USE_ITEM->window->window.updateEnabled,
            &USE_ITEM->window->window.drawEnabled, (s32 *)D_88000E4C, func_8821DE04);
        return;
    }
    func_8821E73C(5);
}


void func_8821E0BC(void) {
    LabPCUseItem *state = USE_ITEM;

    D_88234620 = state->list->entries[state->scroll->position];
    if (state->mode == 0) {
        state->window->window.updateEnabled = 0;
        state->phase = 2;
        state->delay = 2;
    } else {
        func_8821DE58();
    }
}

extern void func_88216EFC(void *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_189760.c
extern void func_88216EFC(void *arg0); // PORT: as defined in src/fragments/lab_pc/fragment31_189760.c


void func_8821E13C(s32 arg0) {
    D_880068B4 = 0;
    D_889041B8 = 2;
    if (arg0 == 0) {
        func_88216EFC(0);
    }
}

void func_8821E174(s32 arg0) {
    D_889041B4 = 0;
    USE_ITEM->window->window.updateEnabled = 1;
    USE_ITEM->window->window.drawEnabled = 1;
    USE_ITEM->window->window.frameVisible = 1;
    if (arg0 != 0) {
        func_8821DE58();
        return;
    }
    USE_ITEM->phase = 1;
    func_88001900();
}

void func_8821E1E4(void) {
    func_88004990(USE_ITEM->window->id, 0);
    D_880068B8 = 1;
}

/* mkdraft:func_8821E21C begin */
// PORT: func_8004C54C is declared in port_types.h




void func_8821E21C(u8 arg0, s32 arg1) {
    s8 sp150[0x80];
    u8 sp50[0x100];

    func_8004C54C(0x1E, LabPC_FormatColoredMoveName(sp150, arg0));
    switch (arg1) {
    case 0:
        LabPC_OpenMessageDialog(Text_FormatString(sp50, 0x100, 0x25, 0x61), 0x24D, 0x118, 2, 0xFFU, 0xAAU, 0x8CU, 2U, 2U, &USE_WINDOW(USE_ITEM->pane.window)->window.updateEnabled, &USE_ITEM->window->window.drawEnabled, (s32 *) D_88000E4C, D_88000E4C);
        return;
    case 1:
        func_8004C54C(0x1D, D_882345F4 + 0x3C);
        LabPC_OpenMessageDialog(Text_FormatString(sp50, 0x100, 0x25, 0x62), US_JP(0x17C, 0x178), 0x11F, 4, 0xDBU, 0xDCU, 0xB4U, 2U, 0U, &D_880068B4,&D_880068B8, (s32 *) func_88903B00, D_88000E4C);
        return;
    case 2:
        LabPC_OpenMessageDialog(Text_FormatString(sp50, 0x100, 0x25, 0x64), 0x1F6, 0xA1, 2, 0xFFU, 0xAAU, 0x8CU, 0U, 2U, NULL, &USE_ITEM->window->window.drawEnabled, (s32 *) D_88000E4C, D_88000E4C);
        return;
    case 3:
        LabPC_OpenMessageDialog(Text_FormatString(sp50, 0x100, 0x25, 0x64), 0x1FC, 0x1AC, 8, 0xFFU, 0xAAU, 0x8CU, 0U, 2U, NULL, &USE_ITEM->window->window.drawEnabled, (s32 *) D_88000E4C, D_88000E4C);
        return;
    }
}
/* mkdraft:func_8821E21C end */

extern void Input_SetRepeatController(void *);
void func_8821E490(void) {
    Input_SetRepeatController(D_80087200);
}

/* mkdraft:func_8821E4B4 begin */

extern void func_882033B0(void *, void *);


void func_8821E4B4(void)
{
  s32 temp_v0;
  if (USE_ITEM->choice.result)
  {
    temp_v0 = USE_ITEM->phase;
    switch (temp_v0)
    {
      case 5:
        func_8821DE04();
        return;

      case 6:
        USE_ITEM->phase = 3;
        USE_WINDOW(USE_ITEM->pane.window)->window.updateEnabled = 1;
        return;

      case 7:
        USE_ITEM->phase = 4;
        USE_WINDOW(USE_ITEM->pane.window)->window.updateEnabled = 1;
 do { } while (0);  // FAKE: temp-pool perturbation; without this empty statement IDO hoists
                        // the D_88234620/2 compare constants late and the score is 340.
        return;

      default:
        return;

    }

  }
  else
  {
    temp_v0 = USE_ITEM->phase;
    if ((temp_v0 != 5) && (temp_v0 != 6))
    {
      if (temp_v0 == 7)
      {
        func_882033B0(D_882345F4, D_88234620);
        func_8821E21C(((u8 *) D_882345F4)[(s8) D_889041A0 + 0xA], 1);
      }
    }
    else
      if (func_88202158(D_88234620, 2) != 0)
    {
      LabPC_StartMoveFieldAnimation();
    }
    else
      if (func_88202158(D_88234620, 0xFC00) != 0)
    {
      D_8823474F = 3;
    }
    else
    {
      LabPC_StartStatChangeAnimation();
    }
  }
}
/* mkdraft:func_8821E4B4 end */

void func_8821E5F8(void) {
    LabPCTextList *temp_v0;
    u16 temp_a0;
    s16 temp_v1;
    s32 temp_v0_2;

    temp_a0 = D_80087200->buttonsPressed;
    temp_v0 = &USE_ITEM->choice.layout;
    if (!temp_v0) {
    }
    if (temp_a0 & 0x8000) {
        func_88004990(*USE_ITEM->choice.window, 0);
        temp_v1 = temp_v0->selected;
        if (temp_v1 == 0) {
            Audio_PlayCue(0x5F);
            func_8821E1E4();
            temp_v0_2 = USE_ITEM->phase;
            if ((temp_v0_2 == 6) || (temp_v0_2 == 7)) {
                func_88004990(*USE_ITEM->pane.window, 0);
            }
        } else if (temp_v1 == 1) {
            Audio_PlayCue(0x48);
            USE_ITEM->choice.result = 1;
        }
    } else {
        if (temp_a0 & 0x4000) {
            Audio_PlayCue(0x48);
            func_88004990(*USE_ITEM->choice.window, 0);
            USE_ITEM->choice.result = 1;
            return;
        }
        func_88002720(&temp_v0->selected, temp_v0->count, &temp_v0->mask);
    }
}

// PORT: LabPC_DrawSelectableTextList is declared in fragment38.h
void func_8821E710(void) {
    LabPC_DrawSelectableTextList(USE_ITEM->choice.window, &USE_ITEM->choice.layout);
}

/* mkdraft:func_8821E73C begin */
extern void LabPC_InitTwoChoiceDialog(void *);




s32 func_8821E73C(s32 arg0) {
    s32 result;
    s16 y;
    u8 button;

    USE_ITEM->phase = arg0;
    LabPC_InitTwoChoiceDialog(&USE_ITEM->choice);
    if (arg0 == 5) {
        y = 0x83;
    } else {
        y = 0x162;
    }
    result = func_88004804(
        &USE_ITEM->choice.layout,
        0,
        0x24D,
        y,
        2,
        1,
        0xDC,
        0xDC,
        0xB4,
        func_8821E5F8,
        func_8821E710,
        func_8821E490,
        func_8821E4B4,
        0,
        3
    );
    USE_ITEM->choice.window = (u8 *)&D_8800ED50[result];
    USE_ITEM->window->window.updateEnabled = 0;
    if (arg0 == 5 || arg0 == 6) {
        button = func_88201FE0(D_88234620);
        if (((BoxEntry58 *)D_882345F4)->box->group->index != 2) goto done; // PORT: named pointers
        if (!func_880007B0((u8 *)D_882345F4 + 8)) goto done;
        if (button < 0xA6) goto done;
        func_8821E21C(button, arg0 == 5 ? 2 : 3);
    }
done:
    ;
}
/* mkdraft:func_8821E73C end */

void func_8821E8C8(void) {
    Input_SetRepeatController(D_80087200);
}

void func_8821E8EC(void) {
    s32 state_mode;

    if ((USE_ITEM->pane.state != 0) &&
        ((state_mode = USE_ITEM->phase, (state_mode == 3) || (state_mode == 4)))) {
        if (USE_ITEM->mode == 0) {
            func_8821E0BC();
            return;
        }
        USE_ITEM->phase = 1;
        USE_ITEM->window->window.updateEnabled = 1;
    }
}


void func_8821E964(void) {
    LabPCControllerMovePane *record = &USE_ITEM->pane;
    u8 *pokemon = record->pokemon;

    if (D_80087200->buttonsPressed & A_BUTTON) {
        USE_WINDOW(record->window)->window.updateEnabled = 0;
        D_889041A0 = record->selected;
        if (USE_ITEM->phase == 3) {
            Audio_PlayCue(71);
            func_8821E73C(6);
        } else if (USE_ITEM->phase == 4) {
            if (((record->selected + pokemon)[0x18] & 0xC0) >> 6 == 3 ||
                (record->selected + pokemon)[2] == 166) {
                Audio_PlayCue(73);
                func_8821E21C((record->selected + pokemon)[2], 0);
            } else if ((record->selected + pokemon)[2] == 252) {
                Audio_PlayCue(73);
                USE_WINDOW(record->window)->window.updateEnabled = 1;
            } else {
                Audio_PlayCue(71);
                func_8821E73C(7);
            }
        }
    } else if (D_80087200->buttonsPressed & B_BUTTON) {
        Audio_PlayCue(72);
        func_88004990(*record->window, 0);
        record->state = 1;
    } else {
        func_88002720(&record->selected, record->count, D_88006020);
    }
}



// PORT: LabPC_DrawMoveDetails is declared in fragment38.h
void func_8821EAD8(void) {
    LabPC_DrawMoveDetails(&USE_ITEM->pane);
}



extern void func_889035A0(void *, void *, s16, s16);
void func_8821EB00(void) {
    s32 result;

    func_889035A0(&USE_ITEM->pane,
                  (void *)((u8 *)(D_882345F4) + 8), 0x3D, 9);
    result = func_88004804(0, 3, 0x190, 0xA1, 0, 1, 0xDC, 0xDC, 0xB4,
                           func_8821E964, func_8821EAD8,
                           func_8821E8C8, func_8821E8EC, 0, 1);
    USE_ITEM->pane.window = (u8 *)&D_8800ED50[result];
    USE_WINDOW(USE_ITEM->pane.window)->window.targetWidth = 0xBE; // N64 +0x10, +0x12 of the node
    USE_WINDOW(USE_ITEM->pane.window)->window.targetHeight = 0xC5;
    USE_ITEM->window->window.updateEnabled = 0;
}

void func_8821EC10(void) {
    func_88001900();
    D_880068B8 = 0;
}

/* mkdraft:func_8821EC34 begin */
extern s32 func_88230B64();

// Dispatches on the record list's mode (D_882347F0->unk_0), then frees the list.
// The trailing mode check (5, 6, 7) only runs when no mode handled above matched.


void func_8821EC34(void) {
    s32 result = 0;
    s32 state;

    state = USE_ITEM->mode;
    if (state == 3 && USE_ITEM->confirmed != 0) {
        result = 1;
    } else if (state == 5 && USE_ITEM->confirmed != 0) {
        func_882142DC();
        func_88001900();
        D_880068B4 = 1;
    } else if (state == 4 && USE_ITEM->confirmed != 0) {
        if (((u8 *)D_882345F4)[9] != 0) {
            func_88230B64();
        } else {
            func_88214330();
        }
    } else if (state == 2 && USE_ITEM->confirmed != 0) {
        if (Item_IsMail(*(u8 *)D_88234620) != 0) {
            func_88220E08(0);
        } else {
            func_88221034(0x17C, 0x11F,
                          ((u8 *)D_882345F4) + 0x3C,
                          Item_GetName(*(u8 *)D_88234620));
            func_88202FA0((void *)D_882345F4, D_88234620);
        }
    } else {
        Input_SetRepeatController(D_80087200);
        func_88001900();
        if (USE_ITEM->phase != 5 &&
            USE_ITEM->phase != 6 &&
            USE_ITEM->phase != 7) {
            D_880068B4 = 1;
        }
        D_882346F4 = 0;
    }
    Util_Free(D_882347F0);
    if (result != 0) {
        func_882206A0(4);
    }
}
/* mkdraft:func_8821EC34 end */

/* mkdraft:func_8821EE00 begin */
extern void func_880020CC(void *);


// `pressed` is set in both branches of the guard: IDO 7.1 then leaves the
// redundant `b` plus `addiu v0,1` after the test, matching the target.
//
// FAKE: `selected` is a second name for the same selection pointer and carries
// no state of its own. It only changes IDO's register choice for that pointer;
// reading through `selection` alone gives the same instructions with the
// pointer in $a1 and its loaded unk_00 in $a0, which scores 65.


void func_8821EE00(void) {
    s32 pressed;
    LabPCUseItem *state;
    StorageListScrollRecord *selection;
    StorageListScrollRecord *selected;

    if (*(u8 *)&D_889041B8 != 0) {
        return;
    }
    state = USE_ITEM;
    selection = state->scroll;
    selected = selection;
    if (selected->unk_00 == 0 && selected->unk_04 == 0 && selected->residual == 0) {
        pressed = 1;
    } else {
        pressed = 0;
    }
    if (pressed && (D_80087200->buttonsPressed & B_BUTTON)) {
        Audio_PlayCue(0x48);
        func_8821E1E4();
        return;
    }
    if (selected->unk_00 == 0 && selected->unk_04 == 0 && selected->residual == 0) {
        pressed = 1;
    } else {
        pressed = 0;
    }
    if (pressed && (D_80087200->buttonsPressed & A_BUTTON)) {
        if (state->count == 0 ||
            state->states[selected->position] == 1) {
            Audio_PlayCue(0x49);
            return;
        }
        if (state->mode == 4 &&
            state->list->entries[selected->position][9] == 0) {
            func_88214394();
        } else {
            Audio_PlayCue(0x47);
        }
        if (state->phase == 1) {
            func_8821E0BC();
            return;
        }
        func_8821E1E4();
        state->confirmed = 1;
        switch (state->mode) {
            case 0:
            case 1:
            case 2:
            case 3:
                D_88234620 = state->list->entries[state->scroll->position];
                break;
            case 4:
            case 5:
                D_882345F4 = state->list->entries[state->scroll->position];
                break;
        }
    } else {
        func_880020CC(selected); // PORT: the scroll record is the argument (a0 on the N64); the call had no argument and read a garbage register
    }
}
/* mkdraft:func_8821EE00 end */

void func_8821F01C(void) {

    u32 i;
    u32 count;
    u8 **entry;
    void *text;
    s32 text_id;
    register u8 type;
    void *title;
    u8 buffer[256];
    s16 left = USE_ITEM->left;
    s16 top = USE_ITEM->top;
    s16 pad1;
    s16 height = USE_ITEM->y - USE_ITEM->top + 246;
    u8 color[4];
    s16 x, y;
    s32 highlight;
    s16 row_top, row_bottom;

    s32 upper;
    gSPDisplayList(D_800D0510++,D_80094DE0);
    func_880008B0(USE_ITEM->x+11,USE_ITEM->y+37,317);
    x=USE_ITEM->x+18;
    y=USE_ITEM->y+263;
    gDPPipeSync(D_800D0510++); gDPSetFillColor(D_800D0510++, 0x6B5B6B5B);
    gDPFillRectangle(D_800D0510++,x,y,x+302,y+43);
    count = USE_ITEM->scroll->residual == 0 ? 7 : 8;
    y = USE_ITEM->top-USE_ITEM->scroll->residual;
    for(i=0;i<count;i++,y+=23) {
        row_top=y; row_bottom=y+USE_ITEM->row_height-1;
        if(i==0) { if(y<top) row_top=top; }
        else if(i==7) { if(row_bottom>top+height-1) row_bottom=top+height-1; }
        gDPPipeSync(D_800D0510++);
        if (USE_ITEM->count==0 || i>=USE_ITEM->scroll->count) {
            gDPSetFillColor(D_800D0510++,0x39CF39CF);
            gDPFillRectangle(D_800D0510++,USE_ITEM->left,row_top,USE_ITEM->left+302,row_bottom);
        } else {
            highlight=0;
            if (i==USE_ITEM->scroll->position-USE_ITEM->scroll->start) {
                switch(USE_ITEM->phase) { case 2: case 3: case 4: case 5: case 6: case 7: highlight=1; break; }
            }
            gDPSetFillColor(D_800D0510++,highlight ? 0x2AFF2AFF : USE_ITEM->color1);
            gDPFillRectangle(D_800D0510++,USE_ITEM->left,row_top,USE_ITEM->left+USE_ITEM->width-1,row_bottom);
            gDPPipeSync(D_800D0510++); gDPSetFillColor(D_800D0510++, highlight ? 0x332D332D : USE_ITEM->color2);
            gDPFillRectangle(D_800D0510++,USE_ITEM->x2,row_top,USE_ITEM->x2+USE_ITEM->width2-1,row_bottom);
            highlight=USE_ITEM->mode;
            if(highlight==4 || highlight==5) {
                gDPPipeSync(D_800D0510++); gDPSetFillColor(D_800D0510++, USE_ITEM->color3);
                gDPFillRectangle(D_800D0510++,USE_ITEM->x3,row_top,USE_ITEM->x3+USE_ITEM->width3-1,row_bottom);
            }
        }
        row_bottom++;
        if(row_bottom<=top+height-1) {
            gDPPipeSync(D_800D0510++); gDPSetFillColor(D_800D0510++, 0x7D3F7D3F);
            gDPFillRectangle(D_800D0510++,USE_ITEM->left,row_bottom,USE_ITEM->left+302,row_bottom);
        }
    }
    gSPDisplayList(D_800D0510++,D_80094E38);
    func_88002BA0(255,255,255);
    Texture_LoadBlock(D_8800ECFC);
    Texture_LoadMultiBlock(D_8800ED04,32,1);
    Texture_LoadMultiBlock(D_8800ECC8,256,2);
    func_88002EC0(USE_ITEM->x+15,USE_ITEM->y+66,309,244,3);
    func_88002EC0(USE_ITEM->x+18,USE_ITEM->y+69,303,17,2);
    func_88002EC0(USE_ITEM->x+18,USE_ITEM->y+246,303,17,2);
    upper=(USE_ITEM->scroll->start==0 && USE_ITEM->scroll->residual==0)?0:1;
    highlight=(USE_ITEM->scroll->count-USE_ITEM->scroll->visible==USE_ITEM->scroll->start)?0:1;
    func_88000C2C(upper,USE_ITEM->x+143,USE_ITEM->y+73,USE_ITEM->x+161,USE_ITEM->y+73,highlight,USE_ITEM->x+161,USE_ITEM->y+250,USE_ITEM->x+181,USE_ITEM->y+250);
    Font_ResetDrawState(); Font_SetLineHeight(20); func_880006BC(&D_88005FA0);
    if(count>=USE_ITEM->count) count=USE_ITEM->count;
    Font_SetActive(8,1);
    x=USE_ITEM->x+15;
    y=USE_ITEM->y+11;
    switch(USE_ITEM->mode) {
    case 0: case 1:
        switch(USE_ITEM->phase) {case 1: text_id=90;break;case 2:text_id=91;break;case 3:text_id=93;break;case 4:text_id=92;break;case 5:case 6:case 7:text_id=94;break;}
        title=Text_GetString(37,text_id); break;
    case 2: title=Text_GetString(37,96);break;
    case 3: title=Text_GetString(35,26);break;
    case 4: title=Text_GetString(35,30);break;
    case 5: title=Text_GetString(35,28);break;
    }
    Font_DrawString(D_8800687C,x,y,title,1);
    Font_SetActive(4,1);
    x=USE_ITEM->x+168;
    y=USE_ITEM->y+46;
    switch(USE_ITEM->mode) {
    case 0: title=Text_GetString(37,89);break;
    case 1:case 2:
        if(USE_ITEM->mode==1)text_id=88;else text_id=95;
        func_8004C54C(25,D_882345F4+60);
        title=Text_FormatString(buffer,256,37,text_id);break;
    case 3:title=Text_GetString(35,27);break;
    case 4:title=Text_GetString(35,31);break;
    case 5:title=Text_GetString(35,29);break;
    }
    Font_DrawAlignedText(x,y,1,title);
    x=USE_ITEM->x+26;
    y=USE_ITEM->y+267;
    switch(USE_ITEM->mode) {
    case 0:case 1:case 2:case 3:
        if(USE_ITEM->count)func_882027F0(USE_ITEM->list->entries[USE_ITEM->scroll->position],y,USE_ITEM->y+287,x,USE_ITEM->x+146,USE_ITEM->x+221,USE_ITEM->x+161);
        break;
    case 5:
        if(USE_ITEM->count) {Font_SetFlags(1);title=func_8820137C(USE_ITEM->list->entries[USE_ITEM->scroll->position]);Font_DrawAlignedText(USE_ITEM->x+171,y,1,title);func_80047650(1);}break;
    case 4:
        func_8004C594(4,func_88203FB4());
        title=Text_FormatString(buffer,256,35,35);
        Font_DrawString(D_8800687C,x,y,title,1);break;
    }
    Gfx_SetScissorRect(&D_800D0510,left,top,303,height);
    switch(USE_ITEM->mode) {
    case 0:case 1:case 2:case 3:
        entry=USE_ITEM->scroll->start+USE_ITEM->list->entries;
        y=USE_ITEM->text_y-USE_ITEM->scroll->residual;
        for(i=0;i<count;i++,y+=23,entry++) {
            highlight=USE_ITEM->states[USE_ITEM->scroll->start+i];
            switch(highlight) {
            case 0:func_880006E0(&D_88005FA0);break;
            case 1:func_880006E0(Color_SetRGB(color,150,150,150));break;
            case 2:func_880006E0(Color_SetRGB(color,255,200,50));break;
            }
            Font_SetActive(4,2);
            text=func_88A00938(*entry);Font_DrawString(D_8800687C,USE_ITEM->text_x,y,text,1);
            Font_SetActive(4,1);
            if((USE_ITEM->mode!=0 && USE_ITEM->mode!=1) || !func_88202158(*entry,1)) {
                text=Text_GetString(31,21);Font_PrintfAligned(USE_ITEM->text_x2,y,0,"%s%02d",text,(*entry)[1]);
            }
            switch(func_88A0083C(*entry)) {
            case 0:if(func_8800005C())text_id=22;else text_id=23;break;
            case 1:text_id=24;break;case 2:text_id=25;break;case 3:text_id=26;break;
            }
            text=Text_GetString(31,text_id);Font_DrawString(D_8800687C,USE_ITEM->text_x3,y,text,1);
        }break;
    case 4:case 5:
        entry=USE_ITEM->scroll->start+USE_ITEM->list->entries;
        y=USE_ITEM->text_y-USE_ITEM->scroll->residual;
        for(i=0;i<count;i++,y+=23,entry++) {
            Font_SetActive(4,2);Font_DrawString(D_8800687C,USE_ITEM->text_x,y,*entry+60,1);
            Font_SetActive(4,1);
            type=((BoxEntry58 *)*entry)->box->group->index; // PORT: named pointers
            func_880006E0(&D_88233700[type]);
            if(type==0) {text=Text_GetString(35,type+32);Font_DrawString(D_8800687C,USE_ITEM->text_x2,y,text,1);}
            else {text=Text_GetString(35,type+32);Font_PrintfAligned(USE_ITEM->text_x2,y,0,"%s %d",text,((BoxEntry58 *)*entry)->box->index+1);}
            func_880006E0(&D_88005FA0);
            text=(void *)Item_GetName((*entry)[9]);Font_DrawString(D_8800687C,USE_ITEM->text_x3,y,text,1);
        }break;
    }
    Gfx_SetScissorRect(&D_800D0510,0,0,640,480);
    Font_EndDraw();
    func_880009A8(USE_ITEM->window->window.updateEnabled,left,USE_ITEM->scroll->scroll,303,USE_ITEM->row_height,3,3);
    if(USE_ITEM->delay!=0) {
        USE_ITEM->delay = USE_ITEM->delay - 1;
        if(USE_ITEM->delay==0) {
            USE_ITEM->window->window.drawEnabled=0; USE_ITEM->window->window.frameVisible=0;
            D_880068B4=1;D_880068B8=1;D_889041B4=3;func_88216EFC(1);
        }
    }
}

// Comparator over byte keys: orders by the values unk_4A4 maps them to, then by address.
s32 func_8821FFB4(u8 *arg0, u8 *arg1) {
    s32 difference;

    difference = USE_ITEM->sortKey(*arg0) - USE_ITEM->sortKey(*arg1);
    return (difference != 0) ? difference : (arg0 == arg1) ? 0 : (arg0 < arg1) ? -1 : 1;
}

/* mkdraft:func_88220050 begin */
extern u8 *func_88A00710(s32, s32);
extern u8 func_88A007BC(s32);


void func_88220050(s32 arg0, StorageListView *list) {
    u32 pass;
    s32 pad[4];
    volatile u16 sp42;
    s16 temp_a1;
    s32 ret;
    u8 **dst;
    s32 ok;
    u32 i;
    u8 *entry;
    u32 count;

    USE_ITEM->count = 0;
    dst = list->entries;
    pass = 0;
    ok = sp42;
    do {
        if (func_8800005C() != 0) {
            switch (arg0) {
            case 0:
            case 1:
                if (pass == 2) {
                    goto next;
                }
                break;
            case 2:
                if (pass != 2) {
                    goto next;
                }
                break;
            }
        } else if (pass == 3) {
            goto next;
        }
        entry = func_88A00710(pass, 0);
        i = 0;
        count = func_88A007BC(pass);
        if (count != 0) {
            do {
                switch (arg0) {
                case 0:
                case 1:
                    ret = func_88202158(entry, 0xFFFA);
                    ok = ret & 0xFFFF;
                    break;
                case 2:
                    ret = func_88202158(entry, 4);
                    ok = ret & 0xFFFF;
                    break;
                case 3:
                    ret = Item_IsMail((s32) *entry);
                    ok = ret & 0xFFFF;
                    break;
                }
                i += 1;
                if (ok != 0) {
                    *dst++ = entry;
                    USE_ITEM->count = (s16) (USE_ITEM->count + 1);
                }
                entry += 2;
            } while (i < count);
        }
next:
        pass += 1;
    } while (pass != 4);
    sp42 = ok;
    if ((func_8800005C() != 0) && ((arg0 == 0) || (arg0 == 1))) {
        USE_ITEM->sortKey = Item_GetAlternateRank;
    } else {
        USE_ITEM->sortKey = Item_GetNameRank;
    }
    temp_a1 = USE_ITEM->count;
    if (temp_a1 >= 2) {
        func_88004B60((void **)list->entries, temp_a1, (s32 (*)(void *, void *))func_8821FFB4);
    }
}
/* mkdraft:func_88220050 end */

extern u8 func_88203FB4(void);
s32 func_88220248(u8 *arg0) {
    s32 result = 0;

    if ((arg0[0x26] & 1) == 0 &&
        arg0[8] != 0xFC &&
        ((func_8800005C() == 0 &&
          ((BoxEntry58 *)arg0)->box->group->index == 0) || // PORT: named pointers
         (((BoxEntry58 *)arg0)->box->group->index == 2 &&
          (Item_IsMail(arg0[9]) != 0 || func_88203FB4() != 0)))) {
        result = 1;
    }
    return result;
}

s32 func_882202E8(u8 species, u8 item) {
    s32 result = 0;

    switch (species) {
    case 163:
        if (item == 0x19) {
            result = 1;
        }
        break;
    case 30:
        if (item == 0x71) {
            result = 1;
        }
        break;
    case 105:
        if (item == 0x53) {
            result = 1;
        }
        break;
    case 35:
        if (item == 0x84) {
            result = 1;
        }
        break;
    case 118:
        if (item == 0x68 || item == 0x69) {
            result = 1;
        }
        break;
    case 91:
    case 94:
    case 106:
        break;
    default:
        if (Item_GetEffect(species) != 0) {
            result = 1;
        }
        break;
    }
    return result;
}

// PORT: D_88A01C38 is declared in fragment30_globals.h
void func_88220400(s32 mode, StorageListView *list) {
    BoxEntry58 *entry; // PORT: typed (the stride is sizeof, not 0x60)
    u8 **dst;
    u32 i;
    u16 ok;

    USE_ITEM->count = 0;
    dst = list->entries;
    entry = D_88A01C38;
    for (i = 0; i < D_882345F0; i++, entry++) {
        switch (mode) {
            case 4:
                ok = func_88220248((u8 *)entry);
                break;
            case 5:
                ok = Item_IsMail(((u8 *)entry)[9]);
                break;
        }
        if (ok) {
            *dst++ = (u8 *)entry;
            USE_ITEM->count++;
        }
    }
}

extern s32 func_88202FD4(void *, void *);

void func_882204F8(s32 mode, StorageListView *list) {
    s32 kind = mode;
    u32 i;
    u8 **entry;
    u8 *flags;
    s32 ok;

    switch (mode) {
    case 0:
    case 1:
    case 2:
    case 3:
        func_88220050(kind, list);
        break;
    case 4:
    case 5:
        func_88220400(kind, list);
        break;
    }
    _bzero(USE_ITEM->states, USE_ITEM->count);
    if (kind == 1 || kind == 2) {
        flags = USE_ITEM->states;
        for (i = 0, entry = list->entries; i < USE_ITEM->count; i++, entry++, flags++) {
            if (mode == 1) {
                ok = func_88202FD4((void *)D_882345F4, *entry) == 0;
            } else {
                ok = Item_IsMail(**entry) && func_88220248((u8 *)D_882345F4) == 0;
            }
            if (ok) {
                *flags = 1;
            } else if (mode == 2 && func_882202E8(**entry, ((u8 *)D_882345F4)[8]) != 0) {
                *flags = 2;
            }
        }
    }
}

/* mkdraft:func_882206A0 begin */


void func_882206A0(s32 arg0) {
    s32 result;

    D_882347F0 = Util_Malloc(sizeof(LabPCUseItem));
    _bzero(D_882347F0, sizeof(LabPCUseItem));
    if ((arg0 != 0) && (arg0 != 1)) {
        USE_ITEM->phase = 0;
    } else {
        USE_ITEM->phase = 1;
    }
    switch (arg0) {
    case 0:
    case 1:
    case 2:
        USE_ITEM->x = 0xFD;
        USE_ITEM->y = 0x7C;
        USE_ITEM->left = 0x10F;
        USE_ITEM->top = 0xD2;
        USE_ITEM->width = 0xC4;
        USE_ITEM->row_height = 0x16;
        USE_ITEM->color1 = 0x9A909A9;
        USE_ITEM->x2 = 0x1D3;
        USE_ITEM->y2 = 0xD2;
        USE_ITEM->width2 = 0x6B;
        USE_ITEM->height2 = 0x16;
        USE_ITEM->color2 = 0xDF00DF;
        USE_ITEM->text_x = 0x117;
        USE_ITEM->text_y = 0xD5;
        USE_ITEM->text_x2 = 0x19D;
        USE_ITEM->text_x3 = 0x1DB;
        break;
    case 3:
        USE_ITEM->x = 0x97;
        USE_ITEM->y = 0x71;
        USE_ITEM->left = 0xA9;
        USE_ITEM->top = 0xC7;
        USE_ITEM->width = 0xC4;
        USE_ITEM->row_height = 0x16;
        USE_ITEM->color1 = 0x9A909A9;
        USE_ITEM->x2 = 0x16D;
        USE_ITEM->y2 = 0xC7;
        USE_ITEM->width2 = 0x6B;
        USE_ITEM->height2 = 0x16;
        USE_ITEM->color2 = 0xDF00DF;
        USE_ITEM->text_x = 0xB1;
        USE_ITEM->text_y = 0xCA;
        USE_ITEM->text_x2 = 0x137;
        USE_ITEM->text_x3 = 0x175;
        break;
    case 4:
    case 5:
        USE_ITEM->x = 0x97;
        USE_ITEM->y = 0x71;
        USE_ITEM->left = 0xA9;
        USE_ITEM->top = 0xC7;
        USE_ITEM->width = 0x5C;
        USE_ITEM->row_height = 0x16;
        USE_ITEM->color1 = 0x9A909A9;
        USE_ITEM->x2 = 0x105;
        USE_ITEM->y2 = 0xC7;
        USE_ITEM->width2 = 0x4D;
        USE_ITEM->height2 = 0x16;
        USE_ITEM->color2 = 0xDF00DF;
        USE_ITEM->x3 = 0x152;
        USE_ITEM->y3 = 0xC7;
        USE_ITEM->width3 = 0x86;
        USE_ITEM->height3 = 0x16;
        USE_ITEM->color3 = 0x9A909A9;
        USE_ITEM->text_x = 0xB1;
        USE_ITEM->text_y = 0xCA;
        USE_ITEM->text_x2 = 0x10D;
        USE_ITEM->text_x3 = 0x159;
        break;
    }
    USE_ITEM->list = (StorageListView *)func_8821DA70(arg0);
    USE_ITEM->scroll = &USE_ITEM->list->scroll;
    func_882204F8(arg0, USE_ITEM->list);
    func_88001C24(USE_ITEM->scroll, USE_ITEM->count, 7);
    func_88001D0C(USE_ITEM->scroll);
    result = func_88004804(0, 3, USE_ITEM->x,
                           USE_ITEM->y, 0, 1, 0xDC, 0xDC, 0xB4,
                           func_8821EE00, func_8821F01C,
                           func_8821EC10, func_8821EC34, 2, 0);
    USE_ITEM->window = &D_8800ED50[result];
    USE_ITEM->window->window.targetWidth = 0x156; // N64 +0x10, +0x12 of the node
    USE_ITEM->window->window.targetHeight = 0x146;
    USE_ITEM->mode = arg0;
    USE_ITEM->confirmed = 0;
    USE_ITEM->delay = 0;
    D_880068B4 = 0;
}
/* mkdraft:func_882206A0 end */
