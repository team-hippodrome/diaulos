#include "global.h"
#include "fragment12.h"
#include "73C80.h"
extern void Gfx_FillRectRgb(s16, s16, s16, s16, u32, u32, u32); // PORT: declaration kept from the port branch (merge)
extern void Font_EndDraw(void); // PORT: declaration kept from the port branch (merge)
#include "controller.h" // PORT: D_800CE060 is the host ControllerState[4] (was a local u8)
#include "cheats.h" // PORT
#include "rules/port_rules.h" // PORT: the battle rules (src/port/rules)
extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...); // PORT: declaration kept from the port branch (merge)
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...); // PORT: declaration kept from the port branch (merge)
extern void Font_SetActive(s32 a0, s32 a1); // PORT: declaration kept from the port branch (merge)
extern void Font_SetEnvColor(s32 a0, s32 a1, s32 a2, s32 a3); // PORT: declaration kept from the port branch (merge)
extern void Font_ResetDrawState(void); // PORT: declaration kept from the port branch (merge)

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s8* HAL_Strcpy(s8*, s8*);
void func_80023110(s32, s32, s32);
u8* Icon_LoadForPokemon(u8*, s32, u8*);






// This file's .rodata tables, in retail order (D_81407954 is an alias for D_81407950[0][1]).
const s32 D_81407950[2][3] = { { 0, 220, 497 }, { 480, 230, -17 } };
const s16 D_81407968[2][5][4][2] = { 339, 31, 339, 31, 43, 301, 43, 301, 339, 110, 339, 110, 82, 240, 82, 240, 339, 110, 339, 110, 130, 254, 130, 254, 339, 31, 339, 31, 43, 301, 43, 301, 339, 110, 339, 110, 82, 240, 82, 240, 82, 67, 339, 67, 43, 265, 300, 265, 82, 67, 339, 67, 43, 265, 300, 265, 125, 83, 382, 83, 86, 281, 343, 281, 82, 67, 339, 67, 43, 265, 300, 265, 82, 67, 339, 67, 43, 265, 300, 265 };
const s16 D_81407A08[5][2] = { 261, 121, 222, 103, 174, 89, 261, 121, 222, 103 };
const s16 D_81407A1C[4][2] = { 339, 31, 339, 31, 221, 339, 221, 339 };
const s16 D_81407A2C[4][2] = { 418, 31, 418, 31, 98, 371, 98, 371 };
const s16 D_81407A3C[2][4][2] = { { { 82, -193 }, { 640, 31 }, { -261, 229 }, { 300, 480 } }, { { 640, 31 }, { 640, 31 }, { -261, 229 }, { -261, 229 } } };
const s16 D_81407A5C[4][2] = { { 82, 31 }, { 339, 31 }, { 43, 229 }, { 300, 229 } };
// Label-draw format strings that func_814057CC passes to Font_Printf/Font_PrintfAligned. Its
// nonmatchings .s carried these bytes in its .rodata section; the definitions keep the
// object's .rodata byte-identical now that the function is C.
const char D_81407A6C[4] = "%d";
const char D_81407A70[4] = "%d";
const char D_81407A74[4] = "%d";
const char D_81407A78[4] = "%d";
const char D_81407A7C[4] = "%d";
const char D_81407A80[4] = "%d";
const char D_81407A84[4] = "%d";
const char D_81407A88[8] = "%s%d";

f32 MathUtil_Random_ZeroOne();

// PORT: C-owned: the screen state is a host struct (fragment12.h), larger than the N64's 0x18F60-byte bss block.
Fragment12State D_81407BB8;

s32 func_814028F0(void) {
    return (s32) ((MathUtil_Random_ZeroOne() * 15.0f) + 6.0f);
}

void func_81402930(void *arg0, f32 arg1, s32 arg2, s32 arg3) { s32 limit=0x80; s32 i=0; u8 *ptr=arg0; loop: i+=4; *(f32 *)(ptr+4)=arg1; *(f32 *)(ptr+8)=arg1; *(f32 *)(ptr+0xC)=arg1; ptr+=0x10; *(f32 *)(ptr-0x10)=arg1; if(i!=limit) goto loop; *(s16 *)((u8 *)arg0+0x208)=arg2; *(s32 *)((u8 *)arg0+0x20C)=0; *(u8 *)((u8 *)arg0+0x20B)=arg3; *(f32 *)((u8 *)arg0+0x200)=0.0f; *(f32 *)((u8 *)arg0+0x204)=0.0f; }

void func_81402978(void *arg0, f32 arg1, s32 arg2) {
    *(s16 *)((u8 *)arg0 + 8) = arg2;
    *(f32 *)arg0 = arg1;

    if (arg2 >= 0) {
        *(f32 *)((u8 *)arg0 + 4) = 400.0f;
    } else {
        *(f32 *)((u8 *)arg0 + 4) = 0.0f;
    }
}

void func_814029AC(void *arg0, f32 arg1) {
    f32 temp_fs0;
    s32 var_s0;
    u8 *var_s1;
    u8 *var_s2;

    *(s8 *)((u8 *)arg0 + 0xCB0) = 0;
    var_s0 = 0;
    var_s1 = arg0;
    var_s2 = (u8 *)arg0 + 0xC60;
    *(f32 *)((u8 *)arg0 + 0xCAC) = arg1;
    *(f32 *)((u8 *)arg0 + 0xCA8) = 0.0f;
    do {
        temp_fs0 = arg1 + 180.0f + (f32)var_s0;
        func_81402930(var_s1, temp_fs0, -1, 0);
        func_81402978(var_s2, temp_fs0, -1);
        var_s0 += 22;
        var_s1 += 528;
        var_s2 += 12;
    } while (var_s0 != 132);
}
// Rank active rows by one position sample; terminate the seven-entry output with NULL.
void Fragment12_RankActiveRows(Fragment12Row **output, Fragment12Row *rows, s32 sample_index) {
    s32 used_rows = 0;
    s32 rank;
    s32 row;
    s32 selected_row;
    f32 best_y;

    for (rank = 0; rank < 6; rank++) {
        best_y = 10000.0f;
        selected_row = -1;
        for (row = 0; row < 6; row++) {
            if ((used_rows & (1 << row)) == 0) {
                if (rows[row].unk_208 >= 0) {
                    if (rows[row].values[sample_index] < best_y) {
                        best_y = rows[row].values[sample_index];
                        selected_row = row;
                    }
                }
            }
        }
        if (selected_row >= 0) {
            output[rank] = &rows[selected_row];
            used_rows |= 1 << selected_row;
        } else {
            output[rank] = NULL;
        }
    }
    for (; rank < 7; rank++) {
        output[rank] = NULL;
    }
}

void func_81402CD8(void *arg0, f32 arg1) {
    arg1 *= 100.0f;
    if (*(f32 *)((u8 *)arg0 + 0xCA8) < arg1)
        *(f32 *)((u8 *)arg0 + 0xCA8) = arg1;
}

extern f32 func_8000B770(f32);
extern f32 sqrtf(f32);
void func_81402D08(void *arg0) {
    static f32 D_814078A0 = 0.029f;
    static f32 D_814078A4 = 0.42f;
    static f32 D_814078A8 = 0.95f;
    static f32 D_814078AC = 0.001f;
    f32 base;
    f32 mid;
    f32 corr;
    f32 d;
    f32 vA;
    f32 vB;
    f32 oA;
    f32 oB;
    s32 step;
    s32 steps;
    s32 s1;
    s32 ni;
    s32 flag;
    s32 i;
    Fragment12Row *list[7];
    Fragment12Rows *p = arg0;
    Fragment12Row *a;
    Fragment12Row *b;
    s32 pad[10]; // FAKE

    steps = (s32)(func_816092FC() * 6.0f);
    for (step = 0; step < steps; step++) {
        s1 = p->unk_CB0;
        flag = 0;
        Fragment12_RankActiveRows(list, (Fragment12Row *)p, s1);
        p->unk_CB0 = (p->unk_CB0 + 1) % 0x80;
        ni = p->unk_CB0;
        for (i = 0; i < 6; i++) {
            if (list[i] != 0) {
                list[i]->values[ni] = list[i]->unk_200 + list[i]->values[s1];
            }
        }
        if (list[0] != 0) {
            if (list[0]->values[ni] < p->unk_CAC) {
                list[0]->values[ni] = (p->unk_CAC - list[0]->values[ni]) * D_814078A4 + p->unk_CAC;
                if (list[0]->unk_200 < 0.0f) {
                    func_81402CD8(p, -list[0]->unk_200);
                    list[0]->unk_200 = list[0]->unk_200 * -D_814078A4;
                }
                flag = 1;
            }
            for (i = 0; i < 5; i++) {
                a = list[i];
                b = list[i + 1];
                if (i == 0) {
                    base = p->unk_CAC;
                } else {
                    base = list[i - 1]->values[ni] + 22.0f;
                }
                if (b == 0) {
                    break;
                }
                oA = a->unk_200;
                if (a->unk_200 == oA) {} // FAKE
                oB = b->unk_200;
                if (b->values[ni] - a->values[ni] < 22.0f) {
                    mid = (a->values[ni] + (b->values[ni] - 22.0f)) * 0.5f;
                    if (mid <= base) {
                        corr = (base - mid) + D_814078AC;
                    } else {
                        corr = 0.0f;
                    }
                    vA = a->unk_200;
                    vB = b->unk_200;
                    flag |= 3 << i;
                    a->values[ni] = mid + corr;
                    if (vB) {} // FAKE
                    if (corr > 0.0f) {
                        d = sqrtf(D_814078A0 + D_814078A0) * corr;
                        vA = vA - d;
                        if (oA == vA) {} // FAKE
                        vB = vB - d;
                    }
                    b->values[ni] = a->values[ni] + 22.0f + D_814078AC;
                    if (vB < vA) {
                        b->unk_200 = ((1.0f + D_814078A8) * vA + (D_814078A8 - 1.0f) * vB) / (D_814078A8 + D_814078A8);
                        if (oA == vA) {} // FAKE
                        a->unk_200 = ((D_814078A8 - 1.0f) * vA + (1.0f + D_814078A8) * vB) / (D_814078A8 + D_814078A8);
                    }
                }
                func_81402CD8(p, func_8000B770(oA - a->unk_200));
                func_81402CD8(p, func_8000B770(oB - b->unk_200));
            }
        }
        for (i = 0; i < 6; i++) {
            Fragment12Row *r = list[i];
            if (r != 0) {
                r->unk_200 -= D_814078A0;
            }
        }
    }
    for (step = 0; step < 6; step++) {
        if (D_814078A0) {} // FAKE
        p->slots[step].unk_04 -= (f32)steps;
        if (p->slots[step].unk_04 < 0.0f) {
            p->slots[step].unk_04 = 0.0f;
            p->slots[step].unk_08 = -1;
        }
    }
}

void func_81403244(Fragment12Rows *arg0, s32 arg1, s32 arg2) {
    f32 max;
    s32 i;

    max = arg0->unk_CAC + 180.0f;
    for (i = 0; i < 6; i++) {
        if (max < arg0->rows[i].values[arg0->unk_CB0]) {
            max = arg0->rows[i].values[arg0->unk_CB0];
        }
    }
    for (i = 0; i < 6; i++) {
        if (arg0->rows[i].unk_208 < 0) {
            func_81402930(&arg0->rows[i], max + 22.0f + 1.0f, arg1, arg2);
            return;
        }
    }
}

// Transfer active row positions into animation slots, then reset the rows.
void Fragment12_AssignActiveRowsToSlots(Fragment12Rows *state) {
    Fragment12Row *row;
    s32 row_index;
    s32 candidate_index;
    s32 threshold;
    s32 slot_index;

    for (row_index = 0; row_index < 6; row_index++) {
        row = &state->rows[row_index];
        if (row->unk_208 >= 0) {
            slot_index = 0;
            // Each improved slot value truncates the integral comparison threshold.
            threshold = 1000;
            for (candidate_index = 0; candidate_index < 6; candidate_index++) {
                if (state->slots[candidate_index].unk_04 < (f32)threshold) {
                    threshold = (s32)state->slots[candidate_index].unk_04;
                    slot_index = candidate_index;
                }
            }
            func_81402978(&state->slots[slot_index], row->values[state->unk_CB0], row->unk_208);
            func_81402930(row, 0.0f, -1, 0);
        }
    }
}

/* mkdraft:func_81403400 begin */
extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared by the port (merge)
// PORT: D_80094F50 is declared by the port (merge)


void func_81403400(void *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 i;
    s32 j;
    s32 row;
    s32 firstCol;
    s32 value;
    s32 idx;
    s32 sgn;
    s32 value2;
    s32 firstCol2;
    f32 scale;
    // FAKE: unused. Removing it keeps the frame at 0xB8 but moves the compiler
    // spill slots at 0x60 (idx * 4) and 0x70 (i) to 0x64 and 0x74.
    f32 cur;
    f32 old;
    f32 diff;
    // FAKE: unused. A two-word array raises the frame from 0xB0 to 0xB8 while the
    // spill slots stay at 0x60 (idx * 4) and 0x70 (i); a single s32 local places
    // them at 0x64 and 0x74.
    s32 pad2[2];

    gSPDisplayList(D_800D0510++, D_80094E38);

    for (row = 0; row != 4; row++) {
        firstCol = 0;
        for (i = 0; i != 6; i++) {
            sgn = arg3 ? 1 : -1;
            value = *(f32 *)((u8 *)arg0 + i * 12 + 0xC60) * sgn + arg2;
            scale = *(f32 *)((u8 *)arg0 + i * 12 + 0xC64) / 400.0f;
            if (*(s16 *)((u8 *)arg0 + i * 12 + 0xC68) == row) {
                if (!firstCol) {
                    firstCol = 1;
                    func_81401178(row);
                }
                func_814011B4(arg1, value, scale, 1.0f);
            }
        }
    }

    for (i = 0; i != 0x80; i++) {
        idx = (((Fragment12Rows *)arg0)->unk_CB0 + i + 1) % 0x80;
        if (idx == ((Fragment12Rows *)arg0)->unk_CB0) {
            scale = 1.0f;
        } else {
            scale = (f32)(i + 1) / 128 * 0.2f;
        }
        if ((0x80 - i) % 2 == 1) {
            for (row = 0; row != 4; row++) {
                firstCol2 = 0;
                for (j = 0; j != 0x210 * 6; j += 0x210) {
                    sgn = arg3 ? 1 : -1;
                    value2 = *(f32 *)((u8 *)arg0 + j + idx * 4) * sgn + arg2;
                    if (*(s16 *)((u8 *)arg0 + j + 0x208) == row) {
                        if (idx != ((Fragment12Rows *)arg0)->unk_CB0) {
                            old = *(f32 *)((u8 *)arg0 + j + ((Fragment12Rows *)arg0)->unk_CB0 * 4);
                            diff = (old < *(f32 *)((u8 *)arg0 + j + idx * 4)) ? (*(f32 *)((u8 *)arg0 + j + idx * 4) - old) : -(*(f32 *)((u8 *)arg0 + j + idx * 4) - old);
                            if (diff < 1.0f) {
                                continue;
                            }
                        }
                        if (!firstCol2) {
                            firstCol2 = 1;
                            func_81401178(row);
                        }
                        func_814011B4(arg1, value2, 1.0f, scale);
                    }
                }
            }
        }
    }

    gSPDisplayList(D_800D0510++, D_80094F50);
}
/* mkdraft:func_81403400 end */

// A bit per controller that drives one of the side's selections.
s32 func_81403710(Fragment12Side *arg0) {
    Fragment12Selection *entry;
    u8 result = 0;
    s32 bit;
    s32 i;
    for (i = 0; i < 2; i++) {
        entry = arg0->selections[i];
        if (entry) {
            bit = entry->controller;
            if (bit >= 0) {
                result |= 1 << bit;
            }
        }
    }
    return result;
}

// Return panel Y for its orientation, phase, and 16-step transition.
// Return panel Y for its orientation, phase, and 16-step transition.
s32 Fragment12_GetInterpolatedPanelY(Fragment12Side *state) {
    f32 fraction;
    s32 orientation;

    fraction = state->transition / 16;
    if (state->orientation != 0) {
        orientation = 1;
    } else {
        orientation = 0;
    }
    switch (state->phase) {
        case 0:
            return D_81407950[orientation][0];
        case 1:
        case 3:
            return (f32)(D_81407950[orientation][1] - D_81407950[orientation][0]) * fraction + (f32)D_81407950[orientation][0];
        default:
            return D_81407950[orientation][1]; // PORT: was D_81407954[orientation][0], an ELF-only alias
    }
}

void func_81403828(Fragment12Side *arg0, s16 *arg1) {
    s32 temp_v0;

    temp_v0 = Fragment12_GetInterpolatedPanelY(arg0);
    arg1[2] = 0x20;
    if (arg0->orientation != 0) {
        arg1[0] = 0x233;
        arg1[1] = temp_v0;
        arg1[3] = (s16) (0x1E0 - temp_v0);
        return;
    }
    arg1[0] = 0x2F;
    arg1[1] = 0;
    arg1[3] = temp_v0;
}

void func_81403894(Fragment12Side *arg0, s32 arg1) {
    arg0->orientation = arg1;
    arg0->phase = 0;
    arg0->selections[0] = NULL;
    arg0->selections[1] = NULL;
    arg0->count = 0;
    arg0->transition = 0.0f;
    func_814029AC(&arg0->rows, 22.0f);
}

void func_814038D4(Fragment12Side *arg0, Fragment12Selection *arg1) {
    s32 i;

    for (i = 0; i != 2; i++) {
        if (arg0->selections[i] == NULL) {
            arg0->selections[i] = arg1;
            arg0->count += arg1->count;
            return;
        }
    }
}

void func_81403918(Fragment12Side *arg0, s32 arg1, s32 arg2) {
    func_81403244(&arg0->rows, arg1, arg2);
}

// Clear the side's picks: the moving rows go back to the slots and both selections' orders are emptied.
void func_81403938(Fragment12Side *arg0) {
    s32 found = 0;
    s32 i;
    s32 j;

    for (i = 0; i < 6; i++) {
        if (arg0->rows.rows[i].unk_208 >= 0) {
            found = 1;
            break;
        }
    }
    Fragment12_AssignActiveRowsToSlots(&arg0->rows);
    for (i = 0; i < 2; i++) {
        if (arg0->selections[i] != NULL) {
            for (j = 0; j < 6; j++) {
                arg0->selections[i]->order[j] = -1;
            }
        }
    }
    if (found) {
        func_80023110(1, arg0->orientation, 0);
    }
}

void func_81403A18(Fragment12Side *arg0) {
    switch (arg0->phase) { /* irregular */
    case 0:
        arg0->transition = 0.0f;
        /* fallthrough */
    case 1:
    case 3:
        arg0->phase = 1;
        /* fallthrough */
    case 2:
        return;
    }
}

s32 func_81403A64(Fragment12Side *arg0) {
    arg0->transition = 0.0f;
    return 0;
}

s32 func_81403A74(Fragment12Side *arg0) {
    f32 delta;
    func_81402D08(&arg0->rows);
    delta = func_816092FC();
    arg0->transition += delta;
    if (arg0->transition >= 16.0f) {
        arg0->transition = 16.0f;
        arg0->phase = 2;
    }
    return 1;
}

s32 func_81403AE0(Fragment12Side *arg0) {
    func_81402D08(&arg0->rows);
    arg0->transition = 16.0f;
    return 1;
}

s32 func_81403B18(Fragment12Side *arg0) {
    func_81402D08(&arg0->rows);
    arg0->transition = arg0->transition - func_816092FC();
    if (arg0->transition <= 0.0f) {
        arg0->transition = 0.0f;
        arg0->phase = 0;
    }
    return 1;
}

void func_81403B7C(Fragment12Side *arg0, void *arg1)
{
    s16 out[4];
    s32 result;
    arg0->rows.unk_CA8 = 0.0f;
    switch (arg0->phase) {
        case 0: result = func_81403A64(arg0); break;
        case 3: result = func_81403B18(arg0); break;
        case 1: result = func_81403A74(arg0); break;
        case 2: result = func_81403AE0(arg0); break;
    }
    if (arg0->rows.unk_CA8 > 410.0f) {
        func_80023110(0, arg0->orientation, 0);
    } else if (arg0->rows.unk_CA8 > 150.0f) {
        func_80023110(0, arg0->orientation, 1);
    } else if (arg0->rows.unk_CA8 > 20.0f) {
        func_80023110(0, arg0->orientation, 2);
    }
    func_81403828(arg0, out);
    func_81600A34(arg1, arg0, result, out[0], out[1], out[2], out[3]);
}

extern void Gfx_SetScissorRect(Gfx **, s32, s32, s32, s32);
extern void func_81607408(void);
extern Gfx *D_800D0510;
void func_81403CD0(Fragment12Side *arg0, void *arg1) {
    u8 bits;
    s32 *value;
    s32 *second;
    s16 rect[4];
    s32 *first;
    Fragment12Selection *entry;
    if (func_81600DA8(arg1, arg0) != 0) {
        bits = func_81403710(arg0);
        entry = arg0->selections[0];
        //! @bug retail reads entry->player through NULL when the side has no first selection; it always has one.
        value = func_81602D70(entry->player);
        first = value;
        entry = arg0->selections[1];
        if (entry != NULL) {
            second = func_81602D70(entry->player);
        } else {
            second = value;
        }
        Gfx_SetScissorRect(&D_800D0510, 0, 0, 0x280, 0x1E0);
        func_81403828(arg0, rect);
        func_81607360(rect);
        if (arg0->orientation != 0) {
            Fragment12_DrawLowerAnimatedPanel(rect[0], rect[1], bits, (u8 *)first, (u8 *)second, arg0->count);
        } else {
            Fragment12_DrawUpperAnimatedPanel(rect[0], rect[3] + rect[1], bits, (u8 *)first, (u8 *)second, arg0->count);
        }
        func_81403400(&arg0->rows, rect[2] / 2 + rect[0], Fragment12_GetInterpolatedPanelY(arg0), arg0->orientation);
        func_81607408();
    }
}

void func_81403E2C(Fragment12Side *arg0) {
    switch (arg0->phase) { /* irregular */
    case 2:
        arg0->transition = 16.0f;
        /* fallthrough */
    case 1:
    case 3:
        arg0->phase = 3;
        /* fallthrough */
    case 0:
        return;
    }
}

void func_81403E7C(Fragment12ChoicePanel *arg0, s16 *arg1) {
    typedef struct { s16 width; s16 height; } Extent;
    s32 mode;
    f32 scale;
    f32 inv;
    f32 divisor = 16.0f;
    const s16 *p;
    Extent *q;

    mode = arg0->compact ? 1 : 0;
    scale = arg0->transition / divisor;
    p = D_81407968[mode][arg0->kind][arg0->layout];
    q = (Extent *)D_81407A08[arg0->kind];
    inv = 1.0f - scale;
    arg1[0] = p[0] + q->width * 0.5f * inv;
    arg1[1] = p[1] + q->height * 0.5f * inv;
    arg1[2] = q->width * scale;
    arg1[3] = q->height * scale;
}



ControllerState *func_81403FAC(Fragment12ChoicePanel *arg0) {
    s8 temp_v1;

    temp_v1 = arg0->controller;
    if (temp_v1 >= 0) {
        return &D_800CE060[temp_v1]; // PORT: host stride (was temp_v1 * 0x28)
    }
    return NULL;
}

void func_81403FDC(Fragment12ChoicePanel *arg0, s32 arg1, s32 arg2, s32 arg3) {
    arg0->controller = arg1;
    arg0->kind = -1;
    arg0->compact = arg3;
    arg0->layout = arg2;
    arg0->state = 0;
    arg0->transition = 0.0f;
    arg0->countdown = func_814028F0();
    arg0->value = 0;
    arg0->cursorPhase = 0.0f;
}

s32 func_81404030(Fragment12ChoicePanel *arg0) {
    arg0->transition = 0.0f;
    return 0;
}

extern void Audio_PlayCue(s32 arg0);
s32 func_81404040(Fragment12ChoicePanel *arg0) {
    arg0->transition += func_816092FC();
    if (16.0f <= arg0->transition) {
        switch (arg0->kind) {
        case 3:
        case 4:
            Audio_PlayCue(5);
            break;
        case 0:
        case 1:
        case 2:
            break;
        }
        arg0->state = 2;
        arg0->transition = 16.0f;
    }
    return 1;
}

/* mkdraft:func_814040D8 begin */
// Flags for this frame come from the u16 at +8 of func_81403FAC(arg0)'s record.
// When that call returns null, the countdown byte at 0x11 drops by
// func_816092FC() per frame and, at 0, is refilled by func_814028F0() (a random
// 6..21) while the flags become 0x8000. Bit 0x800 clears the 0x10 latch and bit
// 0x400 sets it, each calling Audio_PlayCue(1) only when the latch sits on the
// other side. 0x8000 and 0x4000 store 3 into the 0xC state, call Audio_PlayCue
// with a sub-state-dependent id (0xA1/0xA2 from the 0x10 latch for cases 0-2,
// else 2) and re-read the 0xE sub-state, which the return value compares to 2.


s32 func_814040D8(Fragment12ChoicePanel *arg0) {
    u16 var_a2 = 0;
    ControllerState *temp_v0;
    s32 var_v0;
    s8 var_v1;

    temp_v0 = func_81403FAC(arg0);
    if (temp_v0 != 0) {
        var_a2 = temp_v0->buttonsPressed;
    } else {
        arg0->countdown = (s8)(s32)((f32)(arg0->countdown) - func_816092FC());
        if (arg0->countdown <= 0) {
            arg0->countdown = func_814028F0();
            var_a2 = 0x8000;
        }
    }
    var_v1 = arg0->kind;
    arg0->transition = 16.0f;
    if (var_v1 == 0 || var_v1 == 1) {
        var_v0 = var_a2;
        if (var_a2 & 0x800) {
            if (arg0->cursor > 0) {
                Audio_PlayCue(1);
                arg0->cursor = 0;
                // FAKE: u8 lvalue for a signed field. With (s8 *) here the reload
                // is cloned into the 0x8000 arm too, so the compiler emits a
                // second lb of 0xE instead of the single shared lb after the
                // join: differ 280, versus 0 with this spelling. The byte holds
                // the small sub-state tested by the switches below, so the
                // zero-extending load yields the same value.
                var_v1 = arg0->kind;
            }
        } else if ((var_v0 & 0x400) && arg0->cursor <= 0) {
            Audio_PlayCue(1);
            arg0->cursor = 1;
            var_v1 = arg0->kind;
        }
        if (var_v0 & 0x8000) {
            switch (var_v1) {
            case 0:
            case 1:
            case 2:
                Audio_PlayCue(arg0->cursor == 0 ? 0xA1 : 0xA2);
                break;
            case 3:
            case 4:
                Audio_PlayCue(2);
                break;
            }
            arg0->state = 3;
            var_v1 = arg0->kind;
        } else if (var_v0 & 0x4000) {
            arg0->cursor = -2;
            switch (var_v1) {
            case 0:
            case 1:
                Audio_PlayCue(0xA2);
                arg0->cursor = 1;
                break;
            case 2:
                Audio_PlayCue(0xA2);
                break;
            case 3:
            case 4:
                Audio_PlayCue(2);
                break;
            }
            arg0->state = 3;
            var_v1 = arg0->kind;
            arg0->transition = 16.0f;
        }
    } else if (var_a2 & 0x4000) {
        Audio_PlayCue(0xA2);
        arg0->cursor = -2;
        arg0->state = 3;
        var_v1 = arg0->kind;
        arg0->transition = 16.0f;
    }
    return var_v1 != 2;
}
/* mkdraft:func_814040D8 end */

s32 func_81404334(Fragment12ChoicePanel *arg0) {
    arg0->transition = (f32) (arg0->transition - func_816092FC());
    if (arg0->transition <= 0.0f) {
        arg0->transition = 0.0f;
        arg0->state = 4;
    }
    return 1;
}

void func_8140438C(Fragment12ChoicePanel *arg0, void *arg1) {
    s32 result;
    s16 rect[4];

    result = 0;
    switch (arg0->state) {
    case 0:
    case 4:
        result = func_81404030(arg0);
        break;
    case 1:
        result = func_81404040(arg0);
        break;
    case 2:
        result = func_814040D8(arg0);
        break;
    case 3:
        result = func_81404334(arg0);
        break;
    }
    if (arg0->state != 0 && arg0->state != 4) {
        func_81403E7C(arg0, rect);
        func_81600A34(arg1, arg0, result, rect[0], rect[1], rect[2], rect[3]);
    }
}

// PORT: Fragment12_DrawCompactChoicePanel is declared in fragment12.h
// PORT: Fragment12_DrawChoicePanel is declared in fragment12.h
void func_81404470(Fragment12ChoicePanel *arg0, void *arg1) {
    s16 rect[4];

    if (func_81600DA8(arg1, arg0) != 0) {
        func_81403E7C(arg0, rect);
        switch (arg0->kind) {
        case 1:
            Fragment12_DrawCompactChoicePanel(rect[0], rect[1], rect[2], rect[3], 1.0f - arg0->transition / 16, 0,
                          arg0->cursor, &arg0->cursorPhase);
            break;
        case 0:
            Fragment12_DrawChoicePanel(rect[0], rect[1], rect[2], rect[3], 1.0f - arg0->transition / 16, 0,
                          arg0->cursor, &arg0->cursorPhase);
            break;
        case 2:
            Fragment12_DrawMessagePanel(rect[0], rect[1], rect[2], rect[3], 1.0f - arg0->transition / 16, 0);
            break;
        case 3:
            Fragment12_DrawValueMessagePanel(rect[0], rect[1], rect[2], rect[3], arg0->value, 1.0f - arg0->transition / 16, 0);
            break;
        case 4:
            Fragment12_DrawCompactValueMessagePanel(rect[0], rect[1], rect[2], rect[3], arg0->value, 1.0f - arg0->transition / 16, 0);
            break;
        }
    }
}

s32 func_8140463C(Fragment12ChoicePanel *arg0, s32 arg1, s32 arg2) {
    s32 index;

    if (arg1 != arg0->kind) {
        switch (arg0->state) {
        case 0:
        case 2:
        case 4:
            arg0->transition = 0.0f;
        case 3:
            arg0->state = 1;
        case 1:
            arg0->kind = arg1;
            arg0->cursor = 0;
            arg0->value = arg2;
            break;
        }
    } else if (arg0->state == 4) {
        index = arg0->cursor;
        arg0->kind = -1;
        arg0->cursor = -2;
        return index + 1;
    }
    return 0;
}

void func_814046C4(Fragment12ChoicePanel *arg0) {
    arg0->cursor = -2;
    switch (arg0->state) {
    case 1:
    case 2:
        arg0->state = 3;
        break;
    case 0:
    case 3:
    case 4:
        break;
    }
}

s32 func_81404700(Fragment12Selection *arg0) {
    s32 ret = arg0->showDetails != 0;

    if (ret) {
        return arg0->cursor >= 0;
    }
    //! @bug No return when showDetails is 0; callers get whatever is left in v0 (here 0).
    return 0; // PORT: the value retail leaves in v0
}

void func_81404724(Fragment12Selection *arg0, s16 *out) {
    f32 t;
    f32 inv;
    const s16 *pos;
    t = arg0->transition / 16;
    inv = 1.0f - t;
    pos = D_81407A1C[arg0->position];
    out[0] = pos[0] + (41.5f * inv);
    out[1] = pos[1] + (41.5f * inv);
    out[2] = 83.0f * t;
    out[3] = 83.0f * t;
}

void func_814047C0(Fragment12Selection *arg0, s16 *out)
{
  f32 t;
  f32 inv;
  const s16 *pos;
  t = arg0->transition / 16;
  inv = 1.0f - t;
  pos = D_81407A2C[arg0->position];
  out[0] = pos[0] + (63.5f * inv);
  out[1] = pos[1] + (25.5f * inv);
  out[2] = 127.0f * t;
  out[3] = 51.0f * t;
}

extern f32 (*D_8160BD08)(f32);
// Ease a 261-by-193 panel rectangle toward its target, with optional mode remapping.
//@src/fragments/11/fragment11_D7BC0.c
void Fragment12_GetInterpolatedPanelRect(Fragment12Selection *state, s16 *rect, s32 remap_mode) {
    s32 mode;
    f32 factor;

    mode = state->position;
    factor = D_8160BD08(state->transition / 16);
    if (remap_mode != 0) {
        switch (mode) {
        case 0: mode = 1; break;
        case 1: mode = 0; break;
        case 2: mode = 2; break;
        case 3: mode = 2; break;
        }
    }
    rect[0] = (s16)((f32)(D_81407A5C[mode][0] - D_81407A3C[state->showDetails][mode][0]) * factor +
        (f32)D_81407A3C[state->showDetails][mode][0]);
    rect[1] = (s16)((f32)(D_81407A5C[mode][1] - D_81407A3C[state->showDetails][mode][1]) * factor +
        (f32)D_81407A3C[state->showDetails][mode][1]);
    rect[2] = 261;
    rect[3] = 193;
}


ControllerState *func_814049CC(Fragment12Selection *arg0) {
    s8 temp_v1;

    temp_v1 = arg0->controller;
    if ((temp_v1 >= 0) && (arg0->unk_4D60 == 0)) {
        return &D_800CE060[temp_v1]; // PORT: host stride (was temp_v1 * 0x28)
    }
    return NULL;
}

void func_81404A08(Fragment12Selection *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, Fragment12SelectionEntry *arg5, Fragment12Side *arg6, s32 arg7, s32 arg8, s32 arg9, char *arg10, u8 *arg11, s32 arg12)
{
    s32 i;
    s32 count = 0;

    arg0->player = arg3;
    arg0->unk_4D60 = arg12;
    arg0->unk_1C = arg8;
    arg0->unk_20 = 0;
    arg0->controller = arg1;
    for (i = 0; i < 6; i++) {
        arg0->order[i] = -1;
    }
    arg0->side = arg6;
    for (i = 0; i != 6; i++) {
        arg0->entries[i] = arg5[i];
        if (*(u8 *)&arg0->entries[i] > 0) {
            Icon_LoadForPokemon(arg0->icons[i], 0, (u8 *)&arg0->entries[i]);
            count++;
        }
    }
    if (count < arg4) {
        arg4 = count;
    }
    if (arg9 <= 0) {
        arg0->timer = 600;
    } else {
        arg0->timer = arg9;
    }
    arg0->count = arg4;
    func_814038D4(arg6, arg0);
    arg0->position = arg2;
    arg0->showDetails = arg7;
    arg0->cursor = -1;
    arg0->state = 0;
    arg0->transition = 0.0f;
    arg0->countdown = func_814028F0();
    arg0->detailsHeld = 0;
    arg0->trainerImage = arg11;
    func_81403FDC(&arg0->panel, arg0->unk_4D60 ? -1 : arg1, arg2, arg7 == 0);
    HAL_Strcpy((s8 *)arg0->name, (s8 *)arg10);
}

void func_81404BEC(Fragment12Selection *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->transition = 0.0f;
    case 6:
        arg0->state = 1;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
        break;
    }
}

s32 func_81404C2C(Fragment12Selection *arg0) {
    arg0->transition = 0.0f;
    return 0;
}

s32 func_81404C3C(Fragment12Selection *arg0) {
    arg0->transition = (f32) (arg0->transition - func_816092FC());
    if (arg0->transition < 0.0f) {
        arg0->transition = 0.0f;
        arg0->state = 7;
    }
    return 0;
}

s32 func_81404C94(Fragment12Selection *arg0) {
    arg0->transition = 0.0f;
    return 0;
}

s32 func_81404CA4(Fragment12Selection *arg0)
{
  f32 new_var;
  new_var = func_816092FC();
  arg0->transition = (f32) ((arg0->transition) + new_var);
  if ((arg0->transition) >= 16.0f)
  {
    arg0->state = 2;
    arg0->transition = 16.0f;
  }
  return 0;
}

// The number of entries picked so far.
s32 func_81404D00(Fragment12Selection *arg0) {
    s32 i;

    for (i = 0; i < arg0->count; i++) {
        if (arg0->order[i] < 0) {
            return i;
        }
    }
    return arg0->count;
}

// The sum of the picked entries' levels.
s32 func_81404D44(Fragment12Selection *arg0)
{
    s32 sum = 0;
    s32 i;
    s32 index;

    for (i = 0; i < arg0->count; i++) {
        index = arg0->order[i];
        if (index < 0) {
            return sum;
        }
        sum += ((u8 *)&arg0->entries[index])[0x1D];
    }
    return sum;
}

// Whether entry arg1 is already picked.
s32 func_81404DA0(Fragment12Selection *arg0, s32 arg1)
{
    s32 i;

    for (i = 0; i < arg0->count; i++) {
        if (arg1 == arg0->order[i]) {
            return 1;
        }
    }
    return 0;
}

s32 func_81404DE4(u16 arg0) {
    switch (arg0 & 0xC00F) {
        case 0x4000: return 0;
        case 0x2: return 1;
        case 0x8: return 2;
        case 0x8000: return 3;
        case 0x4: return 4;
        case 0x1: return 5;
        default: return -1;
    }
}

void func_81404DE4_padding(void) {
}

// Handle button input or timed automatic entries and report selection/state changes.
s32 Fragment12_HandleSelectionInput(Fragment12Selection *state) {
    s32 changed;
    s32 previous_selection;
    s32 previous_mode;
    ControllerState *controller;

    changed = 0;
    previous_selection = state->cursor;
    previous_mode = state->detailsHeld;
    controller = func_814049CC(state);
    func_814046C4(&state->panel);
    state->panel.kind = -1;
    state->detailsHeld = 0;
    state->cursor = -1;
    if (controller != NULL) {
        s32 count;
        s32 pressed;
        s32 held;

        count = func_81404D00(state);
        pressed = func_81404DE4(controller->buttonsPressed);
        held = func_81404DE4(controller->buttonsHeld);
        if (controller->buttonsHeld & 0x10) {
            if (held >= 0) {
                if (*(u8 *)&state->entries[held] == 0) {
                    if (held == pressed) {
                        Audio_PlayCue(5);
                    }
                } else {
                    state->cursor = held;
                }
            } else {
                state->detailsHeld = 1;
            }
        } else if (controller->buttonsPressed & 0x20) {
            func_81403938(state->side);
        } else if (pressed >= 0) {
            if ((func_81404DA0(state, pressed) != 0) || (*(u8 *)&state->entries[pressed] == 0)) {
                Audio_PlayCue(5);
            } else {
                Audio_PlayCue(160);
                state->order[count] = pressed;
                func_81403918(state->side, state->player, pressed);
            }
        }
    } else {
        (state->countdown)--;
        if (state->countdown <= 0) {
            s32 destination_slot;
            s32 selected_entry;

            destination_slot = func_81404D00(state);
            selected_entry = destination_slot;
            state->countdown = func_814028F0();
            state->order[destination_slot] = selected_entry;
            func_81403918(state->side, state->player, selected_entry);
            Audio_PlayCue(2);
        }
    }
    if (func_81404D00(state) >= state->count) {
        state->state = 3;
        if ((controller != NULL) && (state->timer < func_81404D44(state)) &&
            !((BattleSetup_GetModeCode() & 0xFF00) != 0x100 && // PORT: the cheat: no level-sum limit but in Event Battle
              Port_CheatOnForPort(PORT_CHEAT_ANY_PARTY, state->controller))) {
            state->state = 4;
        }
        changed = 1;
    }
    if ((previous_selection != state->cursor) || (previous_mode != state->detailsHeld)) {
        changed = 1;
    }
    if ((state->cursor >= 0) && (previous_selection != state->cursor)) {
        Audio_PlayCue(8);
    }
    return changed;
}

s32 func_814050EC(Fragment12Selection *state) {
    s32 sp28;
    s32 sp24;
    ControllerState *temp_v0;
    s32 result;
    s32 mode;

    sp28 = func_81404D00(state);
    sp24 = state->detailsHeld;
    temp_v0 = func_814049CC(state);
    if (sp28 < state->count) {
        state->state = 2;
        func_814046C4(&state->panel);
        return 0;
    }
    if (state->showDetails != 0) {
        mode = 1;
    } else {
        mode = 0;
    }
    result = func_8140463C(&state->panel, mode, 0);
    state->cursor = -1;
    if ((temp_v0 != NULL) && ((temp_v0->buttonsHeld & 0x10) != 0)) {
        state->detailsHeld = 1;
    } else {
        state->detailsHeld = 0;
    }
    if (result < 0 || result == 2) {
        func_81403938(state->side);
        state->state = 2;
    } else if (result == 1) {
        state->state = 5;
    }
    mode = (state->showDetails == 0);
    if (mode == 0) {
        mode = (sp24 != state->detailsHeld);
    }
    return mode;
}


s32 func_81405208(Fragment12Selection *state) {
    s32 sp28;
    s32 sp24;
    ControllerState *temp_v0;
    s32 temp_v0_2;
    s32 var_v1;

    sp28 = func_81404D00(state);
    sp24 = state->detailsHeld;
    temp_v0 = func_814049CC(state);
    if (sp28 < state->count) {
        state->state = 2;
        func_814046C4(&state->panel);
        return 0;
    }
    if ((temp_v0 != NULL) && ((temp_v0->buttonsHeld & 0x10) != 0))
        state->detailsHeld = 1;
    else
        state->detailsHeld = 0;
    temp_v0_2 = func_8140463C(&state->panel, 2, 0);
    state->cursor = -1;
    if (temp_v0_2 < 0) {
        func_81403938(state->side);
        state->state = 2;
    } else if (temp_v0_2 > 0) {
        state->state = 6;
    }
    var_v1 = (state->showDetails == 0);
    if (var_v1 == 0)
        var_v1 = (sp24 != state->detailsHeld);
    return var_v1;
}

s32 func_814052F4(Fragment12Selection *state) {
    s32 sp28;
    s32 sp24;
    ControllerState *temp_v0;
    s32 temp_v0_2;
    s32 mode;

    sp28 = func_81404D00(state);
    sp24 = state->detailsHeld;
    temp_v0 = func_814049CC(state);
    if (sp28 < state->count) {
        state->state = 2;
        func_814046C4(&state->panel);
        return 0;
    }
    if ((temp_v0 != NULL) && ((temp_v0->buttonsHeld & 0x10) != 0)) {
        state->detailsHeld = 1;
    } else {
        state->detailsHeld = 0;
    }
    if (state->showDetails != 0) {
        mode = 4;
    } else {
        mode = 3;
    }
    temp_v0_2 = func_8140463C(&state->panel, mode, state->timer);
    state->cursor = -1;
    if (temp_v0_2 != 0) {
        func_81403938(state->side);
        state->state = 2;
    }
    mode = (state->showDetails == 0);
    if (mode == 0) {
        mode = (sp24 != state->detailsHeld);
    }
    return mode;
}

void func_814053E4(Fragment12Selection *arg0, void *arg1, s32 arg2) {
    s16 first[4];
    s16 second[4];

    if (arg0->showDetails == 0)
        return;
    func_81404724(arg0, first);
    func_814047C0(arg0, second);
    if (arg0->position < 2)
        func_81600A34(arg1, (u8 *)arg0 + 1, arg2, first[0], first[1], first[2], first[3]);
    func_81600A34(arg1, (u8 *)arg0 + 2, arg2, second[0], second[1], second[2], second[3]);
    if (arg0->position >= 2)
        func_81600A34(arg1, (u8 *)arg0 + 1, arg2, first[0], first[1], first[2], first[3]);
}


void func_814054CC(Fragment12Selection *arg0, void *arg1)
{
    switch (arg0->state)
    {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            func_8140438C(&arg0->panel, arg1);
            break;
        case 6:
        case 7:
            break;
    }
}

/* mkdraft:func_81405514 begin */


void func_81405514(Fragment12Selection *arg0, void *arg1) {
    s32 result;
    ControllerState *record;
    s16 first[4];
    s16 second[4];
    s16 third[4];

    if (arg0->unk_1C != 0 && arg0->controller >= 0 && arg0->unk_4D60 == 0) {
        record = &D_800CE060[arg0->controller];
        if ((record->buttonsPressed & 0x1000) != 0)
            arg0->unk_20 = 1;
    }
    switch (arg0->state) {
        case 0:
            result = func_81404C2C(arg0);
            break;
        case 6:
            result = func_81404C3C(arg0);
            break;
        case 1:
            result = func_81404CA4(arg0);
            break;
        case 2:
            result = Fragment12_HandleSelectionInput(arg0);
            break;
        case 3:
            result = func_814050EC(arg0);
            break;
        case 4:
            result = func_814052F4(arg0);
            break;
        case 5:
            result = func_81405208(arg0);
            break;
        case 7:
            result = func_81404C94(arg0);
            break;
    }
    if (func_81404700(arg0) != 0) {
        Fragment12_GetInterpolatedPanelRect(arg0, first, 0);
        Fragment12_GetInterpolatedPanelRect(arg0, second, 1);
        if (arg0->position >= 2)
            func_81600A34(arg1, (u8 *)arg0 + 1, 0, second[0], second[1], second[2], second[3]);
        func_81600A34(arg1, arg0, result, first[0], first[1], first[2], first[3]);
        if (arg0->position < 2)
            func_81600A34(arg1, (u8 *)arg0 + 1, 0, second[0], second[1], second[2], second[3]);
    } else {
        if (arg0->position >= 2 && arg0->showDetails != 0)
            func_814054CC(arg0, arg1);
        if (arg0->state != 0) {
            if (arg0->position >= 2)
                func_814053E4(arg0, arg1, result);
            Fragment12_GetInterpolatedPanelRect(arg0, third, 0);
            func_81600A34(arg1, arg0, result, third[0], third[1], third[2], third[3]);
            if (arg0->position < 2)
                func_814053E4(arg0, arg1, result);
        }
        if (arg0->position >= 2 && arg0->showDetails != 0)
            return;
        func_814054CC(arg0, arg1);
    }
}
/* mkdraft:func_81405514 end */

/* mkdraft:func_814057CC begin */
// PORT: Text_GetString is declared in port_types.h
extern void Icon_Draw(s32 arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4);
extern void *Move_GetName(u8 arg0);
extern u8 Move_GetType(u8 arg0);
extern char *Type_GetName(u8 arg0);
extern u8 Pokemon_GetType1(u8 arg0);
extern u8 Pokemon_GetType2(u8 arg0);

extern const char D_81407A6C[4];
extern const char D_81407A70[4];
extern const char D_81407A74[4];
extern const char D_81407A78[4];
extern const char D_81407A7C[4];
extern const char D_81407A80[4];
extern const char D_81407A84[4];
extern const char D_81407A88[8];

// The y-coordinate sums put the constant before the index (`arg1 + 0x6A + i * 0x14`):
// that add order emits `addu base,index`; with the index first, IDO commutes the
// operands to `addu index,base`.


void func_814057CC(s32 arg0, s32 arg1, u8 *arg2, u8 *arg3) {
    s32 i;

    Font_ResetDrawState();
    Font_SetActive(8, 1);
    Font_PrintfAligned(arg0 + 0xA, arg1 + 8, 0, (const char *)(arg2 + 0x34));
    Font_SetActive(4, 1);
    Font_Printf(arg0 + 0x89, arg1 + 8, Text_GetString(0xD, 3));
    Font_Printf(arg0 + 0x89, arg1 + 0x1B, Text_GetString(0xD, 4));
    Font_Printf(arg0 + 0x89, arg1 + 0x2E, Text_GetString(0xD, 6));
    Font_Printf(arg0 + 0x89, arg1 + 0x41, Text_GetString(0xD, 7));
    Font_Printf(arg0 + 0x89, arg1 + 0x54, Text_GetString(0xD, 5));
    Font_PrintfAligned(arg0 + 0xF7, arg1 + 8, 2, D_81407A6C, *(u16 *)(arg2 + 0x2A));
    Font_PrintfAligned(arg0 + 0xF7, arg1 + 0x1B, 2, D_81407A70, *(u16 *)(arg2 + 0x2C));
    Font_PrintfAligned(arg0 + 0xF7, arg1 + 0x2E, 2, D_81407A74, *(u16 *)(arg2 + 0x30));
    Font_PrintfAligned(arg0 + 0xF7, arg1 + 0x41, 2, D_81407A78, *(u16 *)(arg2 + 0x32));
    Font_PrintfAligned(arg0 + 0xF7, arg1 + 0x54, 2, D_81407A7C, *(u16 *)(arg2 + 0x2E));

    i = 0;
    for (; i < 4; i++) {
        if (arg2[i + 2] <= 0)
            break;
        func_81602DA4(PortRule_MoveTypeOf(arg2[0], arg2[i + 2])); // PORT: rule: Pixilate, was Move_GetType(arg2[i + 2])
        Font_Printf(arg0 + 0x6B, arg1 + 0x6A + i * 0x14, Move_GetName(arg2[i + 2]));
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        Font_PrintfAligned(arg0 + 0xF7, arg1 + 0x6A + i * 0x14, 2, D_81407A80, arg2[i + 0x18] & 0x3F);
    }
    Font_Printf(arg0 + 0xA, arg1 + 0x68, Text_GetString(0xD, 0x12));
    func_81602DA4(Pokemon_GetType1(arg2[0]));
    Font_Printf(arg0 + 0x14, arg1 + 0x7C, Type_GetName(Pokemon_GetType1(arg2[0])));
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    if (Pokemon_GetType1(arg2[0]) != Pokemon_GetType2(arg2[0])) {
        Font_Printf(arg0 + 0xA, arg1 + 0x90, Text_GetString(0xD, 0x13));
        func_81602DA4(Pokemon_GetType2(arg2[0]));
        Font_Printf(arg0 + 0x14, arg1 + 0xA4, Type_GetName(Pokemon_GetType2(arg2[0])));
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    }
    if (arg2[1] > 0) {
        Font_SetEnvColor(0xFF, 0xBE, 0, 0xFF);
        Font_Printf(arg0 + 0xA, arg1 + 0x54, Text_GetString(8, arg2[1] - 1));
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    }
    Font_Printf(arg0 + 0x34, arg1 + 0x34, Text_GetString(0xD, 2));
    Font_Printf(arg0 + 0x54, arg1 + 0x34, D_81407A84, *(u16 *)(arg2 + 0x28));
    Font_Printf(arg0 + 0x34, arg1 + 0x20, D_81407A88, Text_GetString(0xD, 0x15), arg2[0x1D]);
    func_81608890(arg0 + 0x6E, arg1 + 0xC, arg2);
    Font_EndDraw();
    gSPDisplayList(D_800D0510++, D_80094E38);
    for (i = 0; i != 4; i++) {
        if (arg2[i + 2] > 0)
            func_81603C84(arg0 + 0x55, arg1 + 0x68 + i * 0x14, PortRule_MoveTypeOf(arg2[0], arg2[i + 2])); // PORT: rule: Pixilate, was Move_GetType(arg2[i + 2])
    }
    Icon_Draw(arg0 + 0xA, arg1 + 0x1E, arg3, 0, 1);
    func_8160877C(arg0 + 0xA, arg1 + 0x43, arg2[1], 1, 1.0f);
    gSPDisplayList(D_800D0510++, D_80094F50);
}
/* mkdraft:func_814057CC end */

extern s32 func_80064474(u8, u16);

void func_81405CC4(Fragment12Selection *arg0, s32 arg1, s32 arg2) {
    s32 i;
    s32 j;
    s32 flagv;
    s32 flag;
    s32 s0;
    s32 v;
    u8 *r;
    s32 pad0;
    s32 pad1;
    s32 pad2;
    s32 pad3;

    flagv = arg0->detailsHeld;
    gSPDisplayList(D_800D0510++, D_80094E38);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            do { // FAKE
                if (*(u8 *)&arg0->entries[j * 3 + i] == 0) {
                    continue;
                }
                gDPLoadTextureBlock(D_800D0510++, arg0->icons[j * 3 + i], G_IM_FMT_RGBA, G_IM_SIZ_16b, 40, 40, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
                func_81602240((f32)(arg1 + 0x24 + i * 0x54), (f32)(arg2 + 6 + j * 0x5C), 44.0f, 44.0f, 0, 0, 0.90909094f, 0.90909094f);
            } while (0);
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            if (*(u8 *)&arg0->entries[j * 3 + i] != 0) {
                func_8160877C(arg1 + 7 + i * 0x54, arg2 + 0x48 + j * 0x5C, (r = (u8 *)&arg0->entries[j * 3 + i])[1], 1, 1.0f);
                func_814024B4(arg1 + 9 + i * 0x54, arg2 + 0x12 + j * 0x5C, j * 3 + i);
            }
        }
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(4, 1);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            s0 = flagv != 0 && func_81404DA0(arg0, j * 3 + i) != 0;
            if (*(u8 *)&arg0->entries[j * 3 + i] != 0) {
                r = (u8 *)&arg0->entries[j * 3 + i];
                if (s0 != 0) {
                    Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
                }
                Font_PrintfAligned(arg1 + 0x2D + i * 0x54, arg2 + 0x34 + j * 0x5C, 3, (const char *)(r + 0x34));
                if (s0 != 0) {
                    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
                }
                Font_Printf(arg1 + 0x19 + i * 0x54, arg2 + 0x48 + j * 0x5C, "%s%d", Text_GetString(0xD, 0x15), r[0x1D]);
                v = func_80064474(r[0], *(u16 *)(r + 0x16));
                switch (v) {
                case 0:
                    break;
                case 1:
                    Font_PrintfAligned(arg1 + 0x43 + i * 0x54, arg2 + 0x22 + j * 0x5C, 0, (const char *)Text_GetString(0xD, 0x1D));
                    break;
                case 2:
                    Font_PrintfAligned(arg1 + 0x43 + i * 0x54, arg2 + 0x22 + j * 0x5C, 0, (const char *)Text_GetString(0xD, 0x1E));
                    break;
                }
            }
            if (arg2) {
            } // FAKE
        }
    }
    Font_EndDraw();
    gSPDisplayList(D_800D0510++, D_80094D90);
    Gfx_FillRectRgb((s16)(arg1 + 0x56), (s16)(arg2 + 0xA), 1, 0xAA, 0, 0, 0);
    Gfx_FillRectRgb((s16)(arg1 + 0xAA), (s16)(arg2 + 0xA), 1, 0xAA, 0, 0, 0);
    Gfx_FillRectRgb((s16)(arg1 + 7), (s16)(arg2 + 0x5E), 0xF4, 1, 0, 0, 0);
    Gfx_FillRectRgb((s16)(arg1 + 0x57), (s16)(arg2 + 0xA), 1, 0xAA, 0xFF, 0xFF, 0xFF);
    Gfx_FillRectRgb((s16)(arg1 + 0xAB), (s16)(arg2 + 0xA), 1, 0xAA, 0xFF, 0xFF, 0xFF);
    Gfx_FillRectRgb((s16)(arg1 + 7), (s16)(arg2 + 0x5F), 0xF4, 1, 0xFF, 0xFF, 0xFF);
}

extern void Fragment11_DrawThickPanelFrame(s32, s32, s32, s32);
extern void func_81607B1C(s32, s32, s32, s32, f32, u8 *, u8 *);
// PORT: Texture_Draw is declared in port_types.h
// Draw the animated image and label panels in mode-dependent layer order.
void Fragment12_DrawImageAndLabelPanels(Fragment12Selection *state, void *manager) {
    if (state->showDetails != 0) {
        if ((state->position < 2) && (func_81600DA8(manager, (u8 *)state + 1) != 0)) {
            s16 image_before_label[4];
            func_81404724(state, image_before_label);
            Fragment11_DrawThickPanelFrame(image_before_label[0], image_before_label[1], image_before_label[2], image_before_label[3]);

            func_81607B1C(image_before_label[0] + 8, image_before_label[1] + 8, image_before_label[2] - 19, image_before_label[3] - 19, 1.0f - (state->transition / 16), D_814078B0, D_814078B0);
            func_816073A0(image_before_label);
            gSPDisplayList(D_800D0510++, ((u8 *)D_80094E38));
            Texture_Draw(image_before_label[0] + 8, image_before_label[1] + 8, state->trainerImage, 0, 0);
            gSPDisplayList(D_800D0510++, ((u8 *)D_80094F50));
            func_81607408();
        }
        if (func_81600DA8(manager, (u8 *)state + 2) != 0) {
            s16 label_rect[4];
            f32 alpha;
            alpha = 1.0f - (state->transition / 16);
            func_814047C0(state, label_rect);
            Fragment11_DrawThickPanelFrame(label_rect[0], label_rect[1], label_rect[2], label_rect[3]);
            func_81607B1C(label_rect[0] + 8, label_rect[1] + 8, label_rect[2] - 19, label_rect[3] - 19, alpha, D_814078B0, D_814078B0 + 3);
            if (alpha < 0.1f) {
                Font_ResetDrawState();
                Font_SetActive(8, 1);
                Font_PrintfAligned(label_rect[2] / 2 + label_rect[0], label_rect[1] + 14, 3, state->name);
                Font_EndDraw();
            }
        }
        if ((state->position >= 2) && (func_81600DA8(manager, (u8 *)state + 1) != 0)) {
            s16 image_after_label[4];
            func_81404724(state, image_after_label);
            Fragment11_DrawThickPanelFrame(image_after_label[0], image_after_label[1], image_after_label[2], image_after_label[3]);

            func_81607B1C(image_after_label[0] + 8, image_after_label[1] + 8, image_after_label[2] - 19, image_after_label[3] - 19, 1.0f - (state->transition / 16), D_814078B0, D_814078B0);
            func_816073A0(image_after_label);
            gSPDisplayList(D_800D0510++, ((u8 *)D_80094E38));
            Texture_Draw(image_after_label[0] + 8, image_after_label[1] + 8, state->trainerImage, 0, 0);
            gSPDisplayList(D_800D0510++, ((u8 *)D_80094F50));
            func_81607408();
        }
    }
}

extern void func_81604944(s32, s32, s32, s32, s32 *, s32 *);
extern void Gfx_SetScissorRect(Gfx **, s32, s32, s32, s32);
// Draw selection panels and their content in the current animation/layer order.
void Fragment12_DrawSelectionPanels(Fragment12Selection *state, void *manager) {
    s16 first[4];
    s16 second[4];
    s16 third[4];
    s16 fourth[4];

    if (func_81404700(state) != 0) {
        if (((state->position) >= 2) && (func_81600DA8(manager, (u8 *)state + 1) != 0)) {
            Fragment12_GetInterpolatedPanelRect(state, first, 1);
            func_81604944((s32) first[0], (s32) first[1], (s32) first[2], (s32) first[3], func_81602D70(state->player), (s32 *)D_814078B8);

            func_814057CC((s32) first[0], (s32) first[1], (u8 *)&state->entries[state->cursor], state->icons[state->cursor]);
        }
        if (func_81600DA8(manager, state) != 0) {
            Fragment12_GetInterpolatedPanelRect(state, second, 0);
            func_81604944((s32) second[0], (s32) second[1], (s32) second[2], (s32) second[3], func_81602D70(state->player), (s32 *)D_814078B8);
            func_81405CC4(state, (s32) second[0], (s32) second[1]);
        }
        if (((state->position) < 2) && (func_81600DA8(manager, (u8 *)state + 1) != 0)) {
            Fragment12_GetInterpolatedPanelRect(state, third, 1);
            func_81604944((s32) third[0], (s32) third[1], (s32) third[2], (s32) third[3], func_81602D70(state->player), (s32 *)D_814078B8);

            func_814057CC((s32) third[0], (s32) third[1], (u8 *)&state->entries[state->cursor], state->icons[state->cursor]);
        }
    } else {
        if (((state->position) >= 2) && ((state->showDetails) != 0)) {
            func_81404470(&state->panel, manager);
        }
        if ((state->position) >= 2) {
            Fragment12_DrawImageAndLabelPanels(state, manager);
        }
        if (func_81600DA8(manager, state) != 0) {
            Fragment12_GetInterpolatedPanelRect(state, fourth, 0);
            Gfx_SetScissorRect(&D_800D0510, 0, 0, 640, 480);
            func_81604944((s32) fourth[0], (s32) fourth[1], (s32) fourth[2], (s32) fourth[3], func_81602D70(state->player), (s32 *)D_814078B8);

            if ((state->cursor) >= 0) {
                func_814057CC((s32) fourth[0], (s32) fourth[1], (u8 *)&state->entries[state->cursor], state->icons[state->cursor]);
            } else {
                func_81405CC4(state, (s32) fourth[0], (s32) fourth[1]);
            }
        }
        if ((state->position) < 2) {
            Fragment12_DrawImageAndLabelPanels(state, manager);
        }
        if (((state->position) < 2) || ((state->showDetails) == 0)) {
            func_81404470(&state->panel, manager);
        }
    }
}

void func_81406A30(Fragment12Selection *arg0) {
    switch (arg0->state) {
        case 0:
        case 4:
        case 6:
            break;
        case 2:
        case 3:
        case 5:
            arg0->transition = 16.0f;
            /* fallthrough */
        case 1:
            arg0->state = 6;
            break;
    }
}

s32 func_81406A74(Fragment12Selection *arg0) {
    return arg0->state == 5 && arg0->panel.state == 2;
}

s32 func_81406A9C(Fragment12Selection *arg0) {
    return arg0->state == 7;
}

extern u8 *ResourceManager_LoadTrainerImage(u8 *, s32, s32);


// Set up the four side banks of the store at arg0 from the configuration at arg1.
// arg1->0x848 != 0 takes the per-side path, which walks the four entries of
// arg1->0x84C/0x84D and their 0x210-byte parameter blocks; otherwise one wide
// refill of eight 0x2008-byte blocks covers all sides.
//
// The wide-refill arm keeps a private cursor `cur`, which gives retail's
// register assignment dst=$s2 / cursor=$s0 / bound=$s1; the per-side arm
// walks arg1 through `row`=$s4. The empty tests marked FAKE below do not
// change the result; they change IDO's register allocation.


// Set up the screen from the team order block arg1 (D_8009DF70->unk_28).
// arg1->unk_848 != 0 takes the per-player path: up to four selections, each with its own 0x210-byte party; a team
// pair (even player with arg1->unk_84C[side + 1] < -1) gets a trainer image and picks 6. Otherwise both trainer images
// are loaded and selections 0 and 3 pick for the two sides.
// PORT: rewritten over Fragment12State; retail's register-allocation FAKEs are dropped.
void func_81406AAC(Fragment12State *arg0, unk_D_8009DF70_28 *arg1)
{
  s32 spare;
  s32 candidate;
  s32 index;
  s32 found;
  s32 sp94;
  s32 sp90;
  s32 side;
  s32 state;
  s32 slot;
  s32 wide;
  s32 arg2v;
  s32 i;

  sp94 = arg1->unk_888;
  sp90 = arg1->unk_890;
  spare = 0;
  arg0->activated = 0;
  for (candidate = 0; candidate < 4; candidate++)
  {
    found = 0;
    for (index = 0; index != 4; index++)
    {
      if (arg1->unk_84C[index] == candidate)
      {
        found = 1;
        break;
      }
    }

    if (!found)
    {
      spare = candidate;
      break;
    }
  }

  func_81403894(&arg0->sides[0], 0);
  func_81403894(&arg0->sides[1], 1);
  if (arg1->unk_848 != 0)
  {
    for (side = 0; side != 4; side++)
    {
      state = arg1->unk_84C[side];
      slot = (state >= 0) ? (state) : (spare);
      //! @bug reads unk_84C[4] (the first byte of unk_850) for side 3; only even sides use it.
      wide = ((side & 1) == 0) && (arg1->unk_84C[side + 1] < -1);
      if (wide)
      {
        ResourceManager_LoadTrainerImage(arg0->trainerImages[side / 2], arg1->unk_880[side / 2][0], arg1->unk_880[side / 2][1]);
      }
      if (state >= (-1))
      {
        arg2v = side;
        if (wide != 0)
        {
          arg2v = (side / 2) * 3;
        }
        func_81404A08(&arg0->selections[side], state, arg2v, slot, (wide) ? (6) : (3), arg1->unk_000[side],
                      &arg0->sides[side / 2], 0, sp94, arg1->unk_844->levelSumLimit, (char *) &arg1->unk_850[side], NULL,
                      sp90);
        arg0->active[side] = 1;
      }
      else
      {
        arg0->active[side] = 0;
      }
    }
  }
  else
  {
    for (i = 0; i != 2; i++)
    {
      ResourceManager_LoadTrainerImage(arg0->trainerImages[i], arg1->unk_880[i][0], arg1->unk_880[i][1]);
    }
    func_81404A08(&arg0->selections[0], arg1->unk_84C[0], 0, 0, (arg1->unk_844->unk_40 >> 31) ? (6) : (3), arg1->unk_000[0],
                  &arg0->sides[0], 1, sp94, arg1->unk_844->levelSumLimit, (char *) &arg1->unk_850[0], arg0->trainerImages[0],
                  sp90);
    arg0->active[0] = 1;
    func_81404A08(&arg0->selections[3], arg1->unk_84C[1], 3, 1, (arg1->unk_844->unk_40 >> 31) ? (6) : (3), arg1->unk_000[1],
                  &arg0->sides[1], 1, sp94, arg1->unk_844->levelSumLimit, (char *) &arg1->unk_850[1], arg0->trainerImages[1],
                  sp90);
    arg0->active[3] = 1;
    arg0->active[1] = 0;
    arg0->active[2] = 0;
  }
  arg0->finished = 0;
  arg0->setup = arg1;
}

extern void Audio_PlayCue(s32 arg0);
void func_81406EA8(Fragment12State *arg0) {
    s32 i;

    for (i = 0; i != 4; i++) {
        if (arg0->active[i] != 0)
            func_81404BEC(&arg0->selections[i]);
    }
    Audio_PlayCue(0xA5);
    func_81403A18(&arg0->sides[0]);
    func_81403A18(&arg0->sides[1]);
}

extern void Audio_FadeOutMusic(s32 arg0);
void func_81406F44(Fragment12State *arg0, void *arg1) {
    s32 i;
    s32 done = 1;

    if (arg0->finished != 0) {
        func_814071C4(arg0);
    }
    if (arg0->activated == 0) {
        for (i = 0; i < 4; i++) {
            if (arg0->active[i] != 0) {
                if (arg0->selections[i].unk_20 != 0) {
                    arg0->activated = 1;
                    break;
                }
            }
        }
        if (arg0->activated != 0) {
            for (i = 0; i != 4; i++) {
                if (arg0->active[i] != 0) {
                    func_81406A30(&arg0->selections[i]);
                }
            }
        }
    }
    for (i = 0; i != 4; i++) {
        if (arg0->active[i] != 0) {
            func_81405514(&arg0->selections[i], arg1);
            if (func_81406A74(&arg0->selections[i]) == 0) {
                done = 0;
            }
        }
    }
    if (done != 0 && arg0->finished == 0) {
        Audio_FadeOutMusic(0x10);
        arg0->finished = 1;
    }
    func_81403B7C(&arg0->sides[0], arg1);
    func_81403B7C(&arg0->sides[1], arg1);
}

void func_81407118(Fragment12State *arg0, void *arg1) {
    s32 i;

    for (i = 0; i != 4; i++) {
        if (arg0->active[i] != 0)
            Fragment12_DrawSelectionPanels(&arg0->selections[i], arg1);
    }
    func_81403CD0(&arg0->sides[0], arg1);
    func_81403CD0(&arg0->sides[1], arg1);
}

void func_814071C4(Fragment12State *arg0) {
    s32 i;

    for (i = 0; i != 4; i++) {
        if (arg0->active[i] != 0) {
            func_81406A30(&arg0->selections[i]);
        }
    }
    func_81403E2C(&arg0->sides[0]);
    func_81403E2C(&arg0->sides[1]);
}

s32 func_81407258(Fragment12State *arg0) {
    s32 i;
    s32 result;

    for (i = 0; i != 4; i++) {
        if (arg0->active[i] != 0) {
            if (func_81406A9C(&arg0->selections[i]) == 0)
                return 0;
        }
    }
    if (arg0->activated != 0)
        result = -1;
    else
        result = 1;
    return result;
}

extern void func_842033EC(void *, void *);
extern void func_80073080(u8 *, u8, u8, u8, u8);
extern void func_84203360(u8);

// Write the picks back into the battle (setup->unk_840): per side, the picked Pokemon first, then the rest.
void func_81407310(Fragment12State *arg0) {
    unk_D_8009DF70_28 *setup = arg0->setup;
    s32 i;
    BattleRules *r;
    u8 *o;
    u8 *out;
    Fragment12Selection *p;
    Fragment12Selection *q;
    Fragment12Selection *u;
    s32 j;
    s32 k;
    s32 m;
    s32 found;

    out = setup->unk_840->unk_000[0];
    r = setup->unk_844;
    if (setup->unk_890 == 0) {
        func_842033EC(setup->unk_840, r);
    }
    if (setup->unk_890 == 1 && setup->unk_88C != NULL) {
        for (i = 0; i != 2; i++) {
            u = arg0->sides[i].selections[0];
            for (k = 0; k < u->count; k++) {
                u->order[k] = ((u8 (*)[0x1DC])setup->unk_88C)[i][0x1D4 + k];
            }
        }
    }
    for (i = 0; i != 2; i++) {
        o = setup->unk_840->unk_000[i];
        o[8] = 0;
        o[2] = 0;
        o[0xA] = 0;
        for (j = 0; j < 2; j++) {
            p = arg0->sides[i].selections[j];
            if (p == NULL) {
                continue;
            }
            o[2]++;
            if (p->controller >= 0) {
                out[i * 0x4E0 + j + 4] = p->controller;
            } else {
                out[i * 0x4E0 + j + 4] = p->player;
            }
            if (j == 0) {
                if (setup->unk_890 == 0 && setup->unk_88C != NULL) {
                    func_80073080(setup->unk_88C, i, p->order[0], p->order[1], p->order[2]);
                }
                HAL_Strcpy((s8 *)(o + 0x48C), (s8 *)p->name);
            }
            if (p->player == arg0->sides[i].rows.rows[0].unk_208) {
                o[0xA] = o[8];
            }
            for (k = 0; k < p->count; k++) {
                if (p->order[k] >= 0 && *(u8 *)&p->entries[p->order[k]] != 0) {
                    ((Fragment12SelectionEntry *)(o + 0x18))[o[8]] = p->entries[p->order[k]];
                    o[8]++;
                }
            }
            if (j == 0) {
                o[3] = o[8];
            }
        }
        o[7] = o[9] = o[8];
        for (j = 0; j < 2; j++) {
            q = arg0->sides[i].selections[j];
            if (q == NULL) {
                continue;
            }
            for (k = 0; k != 6; k++) {
                found = 0;
                if (*(u8 *)&q->entries[k] == 0) {
                    continue;
                }
                for (m = 0; m < q->count; m++) {
                    if (k == q->order[m]) {
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    ((Fragment12SelectionEntry *)(o + 0x18))[o[7]] = q->entries[k];
                    o[7]++;
                }
            }
        }
        for (j = o[7]; j < 12; j++) {
            out[i * US_JP(0x4E0, 0x4B0) + j * US_JP(0x58, 0x54) + 0x18] = 0;
        }
        if (setup->unk_890 == 0) {
            func_84203360(i);
        }
    }
    if (setup->unk_890 == 0 && setup->unk_88C != NULL) {
        func_800730BC((WholeCopyDestination1128 *)setup->unk_88C, setup);
    }
}
