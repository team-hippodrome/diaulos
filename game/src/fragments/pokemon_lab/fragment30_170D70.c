#include "global.h"
#include "controller.h"
#include "fragment30.h"
#include "47580.h"
#include "4C2E0.h"
#include "4CC20.h"
#include "517E0.h"
#include "615D0.h"
#include "638E0.h"
#include "C180.h"
#include "audio_cue_dispatch.h"
#include "fragments/lab_common_support/fragment39.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "36300.h"
#include "3E40.h"
#include "fragment30_globals.h"



// A cursor list: func_88002720 moves cursor with the D-pad within [0, count). func_88103BB8 frees
// count pointers from the arrays at unk_D_88104EA0.unk_38 (lists[0]) and unk_3C (lists[1]).
//@src/fragments/29/fragment29_168330.c

/* The GB Tower transfer screen (func_88104730; Util_Malloc(0x170) on the N64). N64 offsets noted.
 * PORT: host layout: the window and string pointers the N64 keeps in 4-byte words are host pointers, and
 * the Pokemon records (BoxEntry58) are host-sized, so everything after them moved. */
typedef struct {
    /* 0x000 */ LabWindowNode *windows[2];  // the menu and the two-column list windows (func_88004804 slots)
    /* 0x008 */ LabListPair pair;            // kind-1 window content: lists[0] (N64 0x0C) and lists[1] (N64 0x1C)
    /* 0x038 */ u8 **names[2];               // the name pointer tables behind pair.lists[i].strings
    /* 0x040 */ s32 unk_40;
    /* 0x044 */ s16 unk_44; // 0-2; func_88103DC8 passes it to func_88002720 with count 3
    /* 0x048 */ F29TextMask menuMask;        // flags points at `flags`
    /* 0x050 */ u8 flags[3];
    /* 0x054 */ u8 *labels[3];               // Text_GetString(0x1E, 0x16 + i)
    /* 0x060 */ u16 labelWidth;
    /* 0x062 */ u8 buffer[0x40];
    /* 0x0A2 */ u8 selected;
    /* 0x0A3 */ u8 unk_A3;
    /* 0x0A4 */ BoxEntry58 entries[2]; // PORT: host-sized records (box pointer at the end)
    s32 unk_164;
    s32 unk_168;
    u8 unk_16C;
    s8 unk_16D;
    s8 unk_16E;
    s8 unk_16F; // copied to D_8800EF40 every frame by func_88103DC8
} unk_D_88104EA0;

extern unk_D_88104EA0 *D_88104EA0;

/* mkdraft:func_881038A0 begin */
extern u8 D_88104E80[];
// PORT: Text_GetString is declared in port_types.h


void func_881038A0(void) {
    u8 *mon;
    s32 i;

    // The file's own `extern unk_D_88104EA0 *D_88104EA0` sits below this function, so the
    // state pointer is loaded through the byte array that precedes it: 0x88104EA0 is the
    // word at D_88104E80 + 0x20. IDO folds the addend into the %lo relocation, giving the
    // same lui/lw pair the target has.
    mon = D_88104EA0->entries[D_88104EA0->selected].data; // PORT: was the N64 word at D_88104E80 + 0x20, + selected * 0x60 + 0xAC
    _bzero(mon, 0x58);
    if (D_88104EA0->unk_A3 == 0x53) {
        mon[2] = D_88104E50;
        mon[3] = D_88104E51;
        mon[4] = D_88104E52;
        mon[5] = D_88104E53;
        mon[1] = 0xAE;
    } else {
        mon[2] = D_88104E54;
        mon[3] = D_88104E55;
        mon[4] = D_88104E56;
        mon[5] = D_88104E57;
        mon[1] = 0x96;
    }
    for (i = 0; i < 4; i++) {
        // FAKE: the mask emits no instruction (the destination is a byte), but its temporary
        // advances the function's temp-register counter by one, which is what the target's
        // tail needs (li t3,0x7d0 ... lbu t6,0x1d ... li t7,0x7f); without it every tail
        // temporary shifts down one register (diff score 90).
        mon[i + 0x18] = Move_GetBasePp(mon[i + 2]) & 0xFF;
    }
    Math_SeedLcg(guRandom() + osGetCount());
    *(u16 *)(mon + 0x16) = Math_NextLcg();
    mon[0] = D_88104EA0->unk_A3;
    *(u16 *)(mon + 6) = 0x7D0;
    mon[0x1D] = 5;
    mon[0x1C] = 0x46;
    *(u32 *)(mon + 8) = Pokemon_ExpForLevel(mon[0], mon[0x1D]);
    mon[0x21] = mon[0x1D];
    mon[0x22] = 0x7F;
    HAL_Strcpy((s8 *)(mon + 0x34), Species_GetName(mon[0]));
    HAL_Strcpy((s8 *)(mon + 0x40), Text_GetString(0x1E, 0x1A));
    GbText_EncodeString(mon + 0x4C, mon + 0x40);
    Pokemon_RecalcStats(mon);
    Pokemon_HealFully(mon);
}
/* mkdraft:func_881038A0 end */

/* mkdraft:func_88103A64 begin */
// Transfer Pak check for the GB Tower screen. While the session flag unk_168 is set it reruns the
// Save_CommitBankRecords/Save_FlushBank setup for entry 3, or for entries 1 and 2 when unk_44 selects the
// second list; otherwise it reads the pak status of port D_88006868, requires the pak to stay
// inserted and calls GbTower_StartPortSession when the status is nonzero. Returns the status (1 when the
// unk_44 == 2 path runs); a zero result clears unk_168 so the screen returns to the pak prompt.

extern s32 GbSave_CommitAll(s32);
extern void GbSave_RequirePakPresent(s32);
extern void GbTower_StartPortSession(s32);
extern s32 Save_FlushBank(s32);


s32 func_88103A64(void) {
    s32 result;
    u32 i;

    result = 1;
    if (D_88104EA0->unk_168 != 0) {
        func_881038A0();
        func_88A0057C();
        Save_SetPrizePokemonFlag(D_88104EA0->selected, 0);
        Save_CommitBankRecords(3);
        Save_FlushBank(3);
    }
    if (D_88104EA0->unk_44 == 2) {
        if (D_88104EA0->unk_168 != 0) {
            for (i = 0; i < 2; i++) {
                Save_CommitBankRecords(i + 1);
                Save_FlushBank(i + 1);
            }
        }
    } else {
        result = GbSave_CommitAll(D_88006868);
        if (D_88104EA0->unk_168 == 0) {
            GbSave_RequirePakPresent(D_88006868);
        }
        if (result != 0) {
            GbTower_StartPortSession(D_88006868);
        }
    }
    if (result != 0) {
        func_881000B8();
    } else {
        D_88104EA0->unk_168 = 0;
    }
    return result;
}
/* mkdraft:func_88103A64 end */

extern void Input_SetRepeatController(void *);
void func_88103B90(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h
void func_88103BB8(void) {
    unk_D_88104EA0 *state = D_88104EA0;
    u32 i;

    for (i = 0; i < state->pair.lists[0].count; i++) {
        Util_Free(state->names[0][i]);
    }
    for (i = 0; i < state->pair.lists[1].count; i++) {
        Util_Free(state->names[1][i]);
    }
    Util_Free(state->pair.lists[0].mask.flags);
    Util_Free(state->pair.lists[1].mask.flags);
    Util_Free(state->names[0]);
    Util_Free(state->names[1]);
    Util_Free(state);
}


void func_88103CAC(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B4 = 1;
    func_88103BB8();
}

void func_88103CE0(void) {
    func_88004990(D_88104EA0->windows[0]->id, 0);
    func_88004990(D_88104EA0->windows[1]->id, 0);
    D_880068B8 = 1;
}

void func_88103D30(Box *arg0) {
    BoxEntry58 **entry;
    unk_D_88104EA0 *state;

    entry = &arg0->entries[arg0->count];
    Audio_PlayCue(333);
    ((unk_D_88104EA0 *)D_88104EA0)->unk_164 = 1;
    state = D_88104EA0;
    *entry = &state->entries[state->selected];
    (*entry)->box = arg0;
    (*entry)->index = arg0->count;
    arg0->count++;
    arg0->changed = 1;
}




extern s32 GbTower_PollPortState(s32);
// Per-frame update. unk_16C counts up to 2 and then runs the GbTower_PollPortState checks on port
// D_88006868 that set the result byte unk_16F; with unk_16C 0 it handles input: after
// func_88103D30 set unk_164, A, B or a D-pad button (0xCF00) clears it; otherwise B and A
// act on the list chosen by unk_44 and the D-pad moves a cursor through func_88002720.
// unk_16F is copied to D_8800EF40, and D_88006868 to D_8800EF41 unless unk_16F is -1.
void func_88103DC8(void) {
    s32 pad; // FAKE: unused stack slot at sp+0x24; diff score 26 without it.
    LabListColumn *list;
    Box *target;
    s32 row;
    s32 pressed;

    if (D_88104EA0->unk_16C != 0) {
        if (D_88104EA0->unk_16C == 2) {
            if (D_88104EA0->unk_16D == 1) {
                switch (GbTower_PollPortState(D_88006868)) {
                    case 1:
                        D_88104EA0->unk_16F = 1;
                        break;
                    case 3:
                        D_88104EA0->unk_16F = 3;
                        break;
                    case 2:
                        D_88104EA0->unk_16D = 2;
                        D_88104EA0->unk_16E = 3;
                        D_88104EA0->unk_16F = 0;
                        break;
                }
            }
            if (D_88104EA0->unk_16D == 2) {
                D_88104EA0->unk_16E--;
                if (D_88104EA0->unk_16E == 1) {
                    Audio_PlayCue(330);
                } else if (D_88104EA0->unk_16E <= 0) {
                    D_88104EA0->unk_16D = 0;
                    D_88104EA0->unk_16E = 0;
                }
            }
            if (D_88104EA0->unk_16D == 0) {
                if (func_88103A64() != 0) {
                    Audio_PlayCue(17);
                    func_88103CE0();
                    D_88104EA0->unk_16F = -1;
                } else {
                    D_88104EA0->unk_16D = 1;
                    Audio_PlayCue(5);
                    D_88104EA0->unk_16F = 2;
                    switch (GbTower_PollPortState(D_88006868)) {
                        case 1:
                            D_88104EA0->unk_16F = 1;
                            break;
                        case 3:
                            D_88104EA0->unk_16F = 3;
                            break;
                    }
                }
            }
        } else {
            D_88104EA0->unk_16C++;
        }
    } else {
        if (D_88104EA0->unk_164 != 0) {
            if (D_80087200->buttonsPressed & 0xCF00) {
                Audio_PlayCue(330);
                D_88104EA0->unk_164 = 0;
                D_88104EA0->unk_16C = 1;
            }
        } else {
            row = D_88104EA0->unk_44;
            switch (row) {
                case 1:
                    list = &D_88104EA0->pair.lists[0];
                    target = &D_88A01C34[D_88A01C30[0].count + list->selection];
                    break;
                case 2:
                    list = &D_88104EA0->pair.lists[1];
                    target = &D_88A01C34[D_88A01C30[1].count + D_88A01C30[0].count + list->selection];
                    break;
            }
            if (D_88104EA0->unk_40 != 0) {
                pressed = D_80087200->buttonsPressed;
                if (pressed & B_BUTTON) {
                    Audio_PlayCue(3);
                    func_88103CE0();
                } else if (pressed & A_BUTTON) {
                    // FAKE: rereads unk_44 instead of testing row; diff score 1265 with row.
                    if (D_88104EA0->unk_44 == 0) {
                        func_88103D30(D_88A01C34);
                    } else {
                        Audio_PlayCue(2);
                        D_88104EA0->unk_40 = 0;
                    }
                } else {
                    func_88002720(&D_88104EA0->unk_44, 3, &D_88104EA0->menuMask);
                }
            } else {
                pressed = D_80087200->buttonsPressed;
                if (pressed & B_BUTTON) {
                    Audio_PlayCue(3);
                    D_88104EA0->unk_40 = 1;
                } else if (pressed & A_BUTTON) {
                    func_88103D30(target);
                } else if (row == 1 || row == 2) {
                    func_88002720(&list->selection, list->count, &list->mask);
                }
            }
        }
    }
    D_8800EF40 = D_88104EA0->unk_16F;
    if (D_88104EA0->unk_16F != -1) {
        D_8800EF41 = D_88006868;
    }
}

/* mkdraft:func_88104214 begin */
extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw);
extern s32 Font_MeasureString(s32 font, s32 flags, const char *text);
// PORT: Text_GetString is declared in port_types.h
extern void func_88002820(s16 x, s16 y, s8 style, u8 **text, u16 count, s16 spacing, F29TextMask *mask); // PORT: as defined in src/fragments/pokemon_lab_support/fragment29_168330.c
// PORT: func_8004C54C is declared in port_types.h
extern void func_88002820(s16 x, s16 y, s8 style, u8 **text, u16 count, s16 spacing, F29TextMask *mask); // PORT: as defined in src/fragments/pokemon_lab_support/fragment29_168330.c



void func_88104214(void)
{
    u32 i;
    s32 x;
    s32 y;
    s16 row;
    LabListColumn *list;
    u8 *entry;
    s32 var;
    u8 pad[4]; // FAKE: unused stack slot; without it the frame is 0x160, sp48 sits at sp+0x44, and the diff score is 95.
    u8 sp48[0x100];

    if (D_88104EA0->unk_16C != 0) {
        Font_ResetDrawState();
        Font_SetActive(8, 1);
        Font_DrawAlignedText(0xA9, 0xC1, 1, Text_GetString(0x1E, 0x1B));
        Font_EndDraw();
        return;
    }
    switch (D_88104EA0->unk_44) {
    case 1:
        list = &D_88104EA0->pair.lists[0];
        entry = (u8 *)&D_88A01C34[D_88A01C30[0].count];
        break;
    case 2:
        list = &D_88104EA0->pair.lists[1];
        entry = (u8 *)&D_88A01C34[D_88A01C30[1].count + D_88A01C30[0].count];
        break;
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    func_88002BA0(0xFF, 0xFF, 0xFF);
    TextureFont_Begin(0xEF, 0);
    if (D_88104EA0->unk_164 == 0 && func_8800005C() == 0) {
        TextureFont_SetSpacing(2);
        TextureFont_Printf(Font_MeasureString(8, 1, (const char *)D_88104EA0->labels[0]) + 0x50,
            0xC9, 0, (const char *)D_88104E70, D_88A01C34[0].count, D_88A01C34[0].capacity);
    }
    switch (D_88104EA0->unk_44) {
    case 1:
    case 2:
        x = D_88104EA0->pair.width + 0x139;
        y = 0x83;
        for (i = 0; i < list->count; i++) {
            func_88000FC4(x, y, 1, 2, ((Box *)entry)->count, ((Box *)entry)->capacity);
            y += 0x14;
            entry += sizeof(Box); // PORT: was 0x18
        }
        break;
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(4, 1);
    switch (D_88104EA0->unk_44) {
    case 1:
    case 2:
        func_88002820(0x133, 0x82, 0, list->strings, list->count,
            D_88104EA0->pair.spacingY, &list->mask);
        break;
    }
    Font_SetActive(8, 1);
    if (D_88104EA0->unk_164 != 0) {
        var = Text_CountLines(Text_GetString(0x1E, 0x19));
        var = var * 0x1A - 6;
        Font_SetLineHeight(0x1A);
        func_8004C54C(0x19, Species_GetName(D_88104EA0->unk_A3));
        func_8004C54C(0x4B, D_88104EA0->labels[D_88104EA0->unk_44]);
        Font_DrawAlignedText(0xA9, 0xCB - (var >> 1), 1, Text_FormatString(sp48, 0x100, 0x1E, 0x19));
    } else {
        Font_SetLineHeight(0x1A);
        Font_DrawString(D_8800687C, 0x4A, 0x81, D_88104EA0->buffer, 1);
        if (func_8800005C() != 0) {
            Font_DrawString(D_8800687C, 0x4A, 0xF7, D_88104EA0->labels[2], 1);
        } else {
            func_88002820(0x4A, 0xC3, 0, D_88104EA0->labels, 3, 6, &D_88104EA0->menuMask);
        }
    }
    Font_EndDraw();
    if (D_88104EA0->unk_164 == 0) {
        func_880009A8(D_88104EA0->unk_40, 0x4A,
            D_88104EA0->unk_44 * 0x1A + 0xC3,
            D_88104EA0->labelWidth, 0x14, 5, 5);
    }
    if (D_88104EA0->unk_40 == 0) {
        row = (D_88104EA0->unk_44 == 1) ? D_88104EA0->pair.lists[0].selection : D_88104EA0->pair.lists[1].selection;
        func_880009A8(D_88104EA0->unk_164 == 0, 0x133, row * 0x14 + 0x82,
            D_88104EA0->pair.totalWidth, 0x10, 7, 5);
    }
}
/* mkdraft:func_88104214 end */


// PORT: Util_Malloc is declared in port_types.h
extern s32 GbSave_GetRecordListCount(s32, s32);
extern void *GbSave_GetBoxName(s32 arg0, s32 arg1, void *arg2);// PORT: as defined in game/src/585D0.c
// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h



s32 func_88104730(u8 arg0) {
    u32 i;
    u32 j;
    u32 off;
    LabListColumn *list;
    u8 *entry;
    unk_D_88104EA0 *state;

    D_88104EA0 = Util_Malloc(sizeof(unk_D_88104EA0)); // PORT: was 0x170 (the N64 size)
    state = D_88104EA0;
    if (arg0 == 0x53) {
        state->selected = 0;
    } else {
        state->selected = 1;
    }
    state->unk_A3 = arg0;
    state->pair.unk_00 = 0;
    state->pair.font = 4;
    state->pair.spacingX = 1;
    state->pair.spacingY = 4;
    entry = (u8 *)&D_88A01C34[D_88A01C30[0].count];
    for (i = 0; i < 2; i++) {
        j = 0;
        list = &state->pair.lists[i];
        if (i == 0) {
            list->count = GbSave_GetRecordListCount(D_88006868, 0x21);
        } else {
            list->count = Save_GetRecordListCount(0x11);
        }
        state->names[i] = Util_Malloc(list->count * sizeof(u8 *)); // PORT: was count * 4
        for (j = 0; j < list->count; j++) {
            if (i == 0) {
                state->names[i][j] = Util_Malloc(9);
                GbSave_GetBoxName(D_88006868, j, state->names[i][j]);
            } else {
                state->names[i][j] = Util_Malloc(0x12);
                Save_GetBoxName(j, state->names[i][j]);
            }
        }
        list->strings = state->names[i];
        list->selection = 0;
        list->mask.enabled = 0;
        list->mask.flags = Util_Malloc(list->count);
        for (j = 0; j < list->count; j++) {
            if (((Box *)entry)->capacity == ((Box *)entry)->count) {
                list->mask.enabled = 1;
                list->mask.flags[j] = 1;
                if (j == list->selection) {
                    list->selection = list->selection + 1;
                }
            } else {
                list->mask.flags[j] = 0;
            }
            entry += sizeof(Box); // PORT: was 0x18
        }
    }
    state->unk_40 = 1;
    state->unk_44 = 0;
    _bzero(state->flags, 3);
    state->menuMask.enabled = 0;
    state->menuMask.flags = state->flags;
    if (func_8800005C() != 0 || D_88A01C34[0].capacity == D_88A01C34[0].count) {
        state->menuMask.enabled = 1;
        state->flags[0] = 1;
        state->unk_44 = 1;
    }
    if (func_8800005C() != 0 || state->pair.lists[0].count == state->pair.lists[0].selection) {
        state->menuMask.enabled = 1;
        state->flags[1] = 1;
        if (state->unk_44 == 1) {
            state->unk_44 = 2;
        }
    }
    if (state->pair.lists[1].count == state->pair.lists[1].selection) {
        state->menuMask.enabled = 1;
        state->flags[2] = 1;
        if (state->unk_44 == 2) {
            func_88103BB8();
            return 0;
        }
    }
    off = func_88004804(NULL, 3, 0x35, 0x70, 0, 3, 0xFF, 0xFF, 0xFF, func_88103DC8, func_88104214, func_88103B90, func_88103CAC, 0, 0);
    state->windows[0] = &D_8800ED50[off];
    state->windows[0]->window.targetWidth = 0xE9; // PORT: was the N64 words at window + 0x10 / 0x12
    state->windows[0]->window.targetHeight = 0xB6;
    state->windows[1] = &D_8800ED50[func_88004804(&state->pair, 1, 0x11E, 0x70, 0, 3, 0xFF, 0xFF, 0xFF, D_88000E4C, D_88000E4C, D_88000E4C, D_88000E4C, 0, 0)];
    D_880068B4 = 0;
    func_8004C54C(0x19, Species_GetName(arg0));
    Text_FormatString(state->buffer, 0x40, 0x1E, 0x15);
    for (j = 0; j < 3; j++) {
        state->labels[j] = Text_GetString(0x1E, j + 0x16);
    }
    if (func_8800005C() != 0) {
        state->labelWidth = Font_MeasureString(8, 1, (const char *)state->labels[2]);
    } else {
        state->labelWidth = Font_MeasureString(8, 1, (const char *)state->labels[0]) + 0x22;
        for (j = 1; j < 3; j++) {
            s32 width = Font_MeasureString(8, 1, (const char *)state->labels[j]);
            state->labelWidth = (width < state->labelWidth) ? state->labelWidth : width;
        }
    }
    state->unk_164 = 0;
    state->unk_168 = 1;
    state->unk_16C = 0;
    state->unk_16D = 0;
    state->unk_16E = 0;
    state->unk_16F = -1;
    return 1;
}
