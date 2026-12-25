#include "global.h"
#include "enhancements/battle_cards.h" // PORT
#include "fragment14.h"
#include "47580.h"
#include "4CC20.h"
#include "585D0.h"
#include "audio_cue_dispatch.h"
#include "controller.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s8* HAL_Strcpy(s8*, s8*);


// The three command lists D_813120E0's records point at.
// PORT: typed as the menu entries they are (message, sound, value, mode).
Frag14Entry D_81312880[1] = { { 96, 2, -1, 0 } };
Frag14Entry D_81312888[1] = { { 57, 2, -1, 0 } };
Frag14Entry D_81312890[1] = { { 58, 2, -1, 0 } };

const s16 D_81312898[70] = {
    104, 193, -1, -1, 134, 265, -1, 1, 4, -1,
    228, 193, -1, -1, 258, 265, -1, 2, 5, 0,
    352, 193, -1, -1, 382, 265, -1, 3, 5, 1,
    476, 193, -1, -1, 506, 265, -1, -1, 6, 2,
    126, 322, 9, 53, 164, 385, 0, 5, -1, -1,
    276, 322, 9, 54, 314, 385, 1, 6, -1, 4,
    423, 320, 8, 55, 471, 385, 2, -1, -1, 5,
};

// Four s16[4] color sets func_8130F6A4 picks from (+0, +8, +0x10, +0x18).
const s16 D_81312924[16] = {
    85, 91, 473, 61, -473, 91, 473, 61, 640, 91, 473, 61, 85, 91, 473, 143,
};

// The empty name func_8130FA0C copies into a cleared slot; retail copies it as a one-byte
// record (address formed, then lbu/sb), not as a folded character load.
const unk_D_81312944 D_81312944 = { 0 };

const f32 D_81312948[4] = { -1.5707964f, 0.0f, 1.5707964f, 3.1415927f };


// The three menu descriptors func_81310800 passes to func_81311C70; each ends with one of the
// command lists above.

// PORT: a Frag14Record; the first word was the segment address 0x01000000, which is read as flags.
Frag14Record D_813120E0 = {
    0x01000000, 0, 320, 240, 0, 0, 0x10, 0x13, 0x10, 0x13, 0x10, 0x18, 0x20, (s8)0xFF, -1, 2, 1, 15, D_81312880,
};
// PORT: a Frag14Record; the first word was the segment address 0x01000000, which is read as flags.
Frag14Record D_81312104 = {
    0x01000000, 0, 320, 240, 0, 0, 0x10, 0x13, 0x10, 0x13, 0x10, 0x18, 0x20, (s8)0xFF, -1, 2, 1, 15, D_81312888,
};
// PORT: a Frag14Record; the first word was the segment address 0x01000000, which is read as flags.
Frag14Record D_81312128 = {
    0x01000000, 0, 320, 240, 0, 0, 0x10, 0x13, 0x10, 0x13, 0x10, 0x18, 0x20, (s8)0xFF, -1, 2, 1, 15, D_81312890,
};


/* mkdraft:func_8130F630 begin */
s32 func_8130F630(Fragment14SlotDialog *arg0) {
    return (arg0->unk_44 == 0 && arg0->unk_38 == 1) ||
           (arg0->unk_48 != -1 && arg0->unk_48 != 4 && arg0->unk_48 != 5 && arg0->unk_38 >= 4);
}
/* mkdraft:func_8130F630 end */

void func_8130F69C(void) {
}

/* mkdraft:func_8130F6A4 begin */
extern f32 (*D_8160BD08)(f32);
extern f32 (*D_8160BD1C)(f32);


f32 func_8130F6A4(Fragment14SlotDialog *arg0, s16 *arg1, u8 *arg2) {
    u8 *ptr = arg2 + 8;
    f32 temp = 0.0f;

    if (func_8130F630(arg0) != 0) {
        ptr = arg2 + 0x18;
        if (arg0->unk_30 >= 9.0f) {
            temp = D_8160BD1C((arg0->unk_30 - 9.0f) / 7.0f);
        }
    } else {
        temp = D_8160BD08(arg0->unk_30 / 16);
        if (arg0->unk_38 == 4) {
            ptr = arg2 + 0x10;
        }
    }
    func_8160945C(arg1, (s16 *)ptr, (s16 *)arg2, temp);
    return temp;
}
/* mkdraft:func_8130F6A4 end */

f32 func_8130F794(Fragment14SlotDialog *arg0, s16 *arg1) {
    return func_8130F6A4(arg0, arg1, (u8 *)D_81312924);
}

extern f32 (*D_8160BD04)(f32);
f32 func_8130F7B8(Fragment14SlotDialog *arg0, s16 *arg1) {
    f32 scale = D_8160BD04(arg0->unk_30 / 16);
    s16 *color = arg0->colorA;

    if (arg0->unk_38 == 4 || arg0->unk_38 == 5) {
        switch (arg0->unk_48) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 6:
                color = func_81609530(3);
                break;
            case 4:
                color = func_81609530(1);
                break;
            case 5:
                color = func_81609530(2);
                break;
            case -1:
                if (arg0->unk_3C != 0) {
                    color = func_81609530(2);
                } else {
                    color = arg0->colorB;
                }
                break;
        }
    }
    func_8160945C(arg1, color, func_81609530(0), scale);
    return scale;
}

void func_8130F8B4(Fragment14SlotDialog *arg0, s32 arg1) {
    s16 sp40[4];
    s16 sp38[4];
    s16 sp30[4];
    s16 sp28[4];
    f32 sp24;
    sp24 = arg0->unk_30;
    arg0->unk_30 = 0.0f;
    func_8130F794(arg0, sp40);
    func_8130F7B8(arg0, sp30);
    arg0->unk_30 = 16.0f;
    func_8130F794(arg0, sp40);
    func_8130F7B8(arg0, sp28);
    if (arg1 != 0) {
        func_81609A90(sp40, sp38);
        func_81609A90(sp30, sp28);
    } else {
        func_81609A90(sp38, sp40);
        func_81609A90(sp28, sp30);
    }
    arg0->unk_30 = sp24;
}

s32 func_8130F970(Fragment14SlotDialog *arg0, s32 arg1) {
    if ((arg1 < 4) && (arg0->unk_8C[arg1] == 2)) {
        return 0;
    }
    if ((arg0->unk_40 == 0) && (arg1 >= 4) && (arg1 < 6)) {
        return 0;
    }
    if ((arg0->unk_3C != 0) && (arg1 >= 4) && (arg1 < 6)) {
        return 0;
    }
    if ((arg1 == 6) && (arg0->unk_AC == 0)) {
        return 0;
    }
    return 1;
}

extern s32 func_81603404(s32 arg0, s32 arg1); // PORT: as defined in src/fragments/menu_widget_library/fragment11_D9DE0.c
extern void GbSave_GetTrainerIdAndName(s32, void *);
void func_8130FA0C(Fragment14SlotDialog *arg0) {
    u8 status;
    s32 i;
    struct {
        u16 id;
        char name[14]; // PORT: GbSave_GetTrainerIdAndName writes 16 bytes (was 12, which overran the host stack frame)
    } entry;

    for (i = 0; i < 4; i++) {
        status = func_81603404(i, 4);
        arg0->unk_8C[i] = status;
        switch (status) {
            case 0:
                GbSave_GetTrainerIdAndName(i, &entry);
                HAL_Strcpy((s8 *)arg0->names[i], (s8 *)entry.name);
                arg0->ids[i] = entry.id;
            case 6:
                arg0->unk_90[i] = func_81603368(i);
                break;
            case 2:
            case 3:
                arg0->names[i][0] = D_81312944.unk_0;
                arg0->ids[i] = 0xFFFF;
                arg0->unk_90[i] = 7;
                break;
        }
    }
}

void func_8130FB58(Fragment14SlotDialog *arg0) {
    s32 i;
    arg0->unk_A8 = 0;
    for (i = 0; i != 7; i++) {
        if (func_8130F970(arg0, i) != 0) {
            arg0->unk_A8 = 1;
        }
    }
}

void func_8130FBC0(Fragment14SlotDialog *arg0) {
    s32 temp_a1;
    s32 i;
    u8 *ptr;
    if ((arg0->unk_A8 != 0) &&
        ((temp_a1 = arg0->unk_48, temp_a1 < 0) ||
         (temp_a1 >= 7) ||
         (func_8130F970(arg0, temp_a1) == 0))) {
        arg0->unk_48 = 0;
        i = 0;
        ptr = arg0->unk_8C;
        while (i < 4) {
            if (ptr[0] == 0) {
                arg0->unk_48 = i;
                return;
            }
            i++;
            ptr++;
        }
        i = 0;
        while (i != 7) {
            if (func_8130F970(arg0, i) != 0) {
                arg0->unk_48 = i;
                return;
            }
            i++;
        }
    }
}

/* mkdraft:func_8130FC80 begin */

void func_8130FC80(Fragment14SlotDialog *arg0, s32 arg1, s32 arg2, u8 *arg3, u8 *arg4) {
    func_81311CFC(&arg0->menu); // PORT: the draft dropped the argument (the dialog's menu box)
    arg0->unk_38 = 0;
    arg0->unk_39 = 0;
    arg0->unk_30 = 0.0f;
    arg0->color = arg3;
    arg0->frameId = arg4;
    arg0->unk_3C = 0;
    arg0->unk_A0 = 0;
    arg0->unk_34 = 0.0f;
    arg0->unk_40 = arg1;
    arg0->unk_A8 = 1;
    arg0->unk_AC = arg2;
    func_8130FA0C(arg0);
    func_8130FB58(arg0);
    func_8130FBC0(arg0);
}
/* mkdraft:func_8130FC80 end */

// The two 8-byte records func_8130FD10 copies into its object at 0x20 and 0x28.
extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
void func_8130FD10(Fragment14SlotDialog *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, unk_D_8130FD10 *arg6,
                   unk_D_8130FD10 *arg7, s32 arg8, s32 arg9) {
    memcpy(arg0->colorA, arg6, sizeof(arg0->colorA));
    memcpy(arg0->colorB, arg7, sizeof(arg0->colorB));
    arg0->unk_39 = arg1;
    arg0->unk_A4 = arg3;
    arg0->unk_A5 = arg4;
    arg0->unk_44 = arg5;
    arg0->unk_3C = arg8;
    arg0->unk_A0 = arg9;
    func_8130FA0C(arg0);
    func_8130FB58(arg0);
    arg0->unk_48 = arg2;
    func_8130FBC0(arg0);
    if (arg5 != 0) {
        Audio_PlayCue(0xA5);
    }
    switch (arg0->unk_38) {
        case 0:
            arg0->unk_30 = 0.0f;
        case 1:
        case 4:
            arg0->unk_38 = 1;
            break;
        case 3:
            break;
    }
    func_8130F8B4(arg0, 1);
}

void func_8130FE28(Fragment14SlotDialog *arg0) {
    switch (arg0->unk_38) {
    case 0:
        arg0->unk_30 = 0.0f;
    case 1:
    case 3:
    case 4:
        arg0->unk_38 = 4;
        break;
    }
    func_8130F8B4(arg0, 0);
}

s32 func_8130FE8C(Fragment14SlotDialog *arg0) {
    arg0->unk_30 = 0.0f;
    return 0;
}

s32 func_8130FE9C(Fragment14SlotDialog *arg0) {
    arg0->unk_3A++;
    arg0->unk_30 = 0.0f;
    return 1;
}

void func_8130FEB8(void) {
}

extern f32 func_816092FC(void);
void func_8130FEC0(Fragment14SlotDialog *arg0, f32 arg1) {
    arg0->unk_30 += arg1;
    if (arg0->unk_30 >= 16.0f) {
        arg0->unk_30 = 16.0f;
        return;
    }
    if (arg0->unk_30 <= 0.0f) {
        arg0->unk_30 = 0.0f;
    }
}

s32 func_8130FF18(Fragment14SlotDialog *arg0) {
    func_8130FEC0(arg0, func_816092FC());
    if (arg0->unk_30 >= 16.0f) {
        arg0->unk_38 = 3;
    }
    return 1;
}

f32 func_8130FF70(f32 arg0) {
    while (M_PI_F < arg0) {
        arg0 -= TWO_PI_F;
    }
    while (arg0 <= -M_PI_F) {
        arg0 += TWO_PI_F;
    }
    return arg0;
}


f32 func_8130FFE0(f32 arg0, f32 arg1) {
    f32 temp[2];
    temp[0] = func_8130FF70(arg1);
    return func_8130FF70(temp[0] - func_8130FF70(arg0));
}

/* mkdraft:MathUtil_Atan2d_fragment14 begin */
f64 MathUtil_Atan2d_fragment14(f64 arg0, f64 arg1) {
    f64 ratio;
    f64 reduced;
    f64 fraction;
    s32 i;

    if ((arg1 == 0.0) && (arg0 == 0.0)) {
        return 0.0;
    }
    if (arg1 == 0.0) {
        if (arg0 > 0.0) {
            return (f64)HALF_PI_F;
        }
        return -(f64)HALF_PI_F;
    }
    ratio = arg0 / arg1;
    reduced = ((ratio > 0.0 ? ratio : -ratio) <= 1.0) ? ratio : 1.0 / ratio;
    fraction = 0.0;
    for (i = 14; i > 0; i--) {
        fraction = (i * i) * reduced * reduced / ((2 * i + 1) + fraction);
    }
    reduced = reduced / (1.0 + fraction);
    if (ratio > 1.0) {
        reduced = (f64)HALF_PI_F - reduced;
    }
    if (ratio < -1.0) {
        reduced = -(f64)HALF_PI_F - reduced;
    }
    if (arg1 > 0.0) {
        return reduced;
    }
    if (arg0 > 0.0) {
        return reduced + (f64)M_PI_F;
    }
    return reduced - (f64)M_PI_F;
}
/* mkdraft:MathUtil_Atan2d_fragment14 end */

s32 func_813102A4(Fragment14SlotDialog *arg0, s32 arg1, s32 arg2) {
    f32 diff_angle;
    s32 index;
    s32 s5;
    s32 i;
    f32 best_angle;
    f32 best_dist;
    f32 dx;
    f32 dy;
    Fragment14Angles angles;

    index = arg1;
    while (1) {
        s16 next = ((const s16 (*)[10])D_81312898)[index][arg2 + 6];
        if (next < 0) {
            break;
        }
        index = next;
        if (func_8130F970(arg0, (unsigned)next) != 0) {
            break;
        }
    }

    i = func_8130F970(arg0, index);
    s5 = arg1;
    if (i == 0) {
        index = arg1;
    }

    if (index == arg1) {
        best_angle = 100.0f;
        best_dist = 10000.0f;
        for (i = 0; i < 7; i++) {
            angles = *(Fragment14Angles *)D_81312948;
            if (i == arg1) {
                continue;
            }
            if (func_8130F970(arg0, i) == 0) {
                continue;
            }
            dx = (f32)(((const s16 (*)[10])D_81312898)[i][4] - ((const s16 (*)[10])D_81312898)[arg1][4]);
            dy = (f32)(((const s16 (*)[10])D_81312898)[i][5] - ((const s16 (*)[10])D_81312898)[arg1][5]);
            diff_angle = (func_8130FFE0(angles.angles[arg2], func_8130FF70((f32)MathUtil_Atan2d_fragment14(dy, dx))) > 0.0f) ?
                          func_8130FFE0(angles.angles[arg2], func_8130FF70((f32)MathUtil_Atan2d_fragment14(dy, dx))) :
                         -func_8130FFE0(angles.angles[arg2], func_8130FF70((f32)MathUtil_Atan2d_fragment14(dy, dx)));
            if (((diff_angle > best_angle) ? (diff_angle - best_angle) : -(diff_angle - best_angle)) < 0.0001f) {
                dx = sqrtf(dx * dx + dy * dy);
                if (dx < best_dist) {
                    best_dist = dx;
                    best_angle = diff_angle;
                    s5 = i;
                }
            } else {
                if (index) {
                }
                if (diff_angle < best_angle) {
                    best_angle = diff_angle;
                    s5 = i;
                    best_dist = sqrtf(dx * dx + dy * dy);
                }
            }
            if (i) {
            }
        }
        if (best_angle < 1.5707964f) {
            index = s5;
        }
        if (s5) {
        }
    }

    return index;
}

/* mkdraft:func_8131058C begin */
// PORT: D_800CE060 is declared in a header


s32 func_8131058C(Fragment14SlotDialog *arg0) {
    ControllerState *entry;
    s32 old;
    s32 index;
    s32 direction;

    entry = &D_800CE060[arg0->unk_39];
    arg0->unk_30 = 16.0f;
    Port_EnhEntryDialogFrame(arg0->unk_39); // PORT: the trainer memory screen (it takes the buttons while open)
    if (arg0->unk_A8 == 0) {
        Audio_PlayCue(5);
        arg0->unk_38 = 2;
        arg0->unk_48 = -1;
        return 1;
    }
    index = arg0->unk_48;
    if (index >= 0) {
        old = index;
        direction = -1;
        // buttonsRepeat D-pad bits; the direction value selects one of the four s16 neighbours
        // at D_81312898 + index * 0x14 + direction * 2 + 0xC inside func_813102A4.
        if (entry->buttonsRepeat & 0x800) {
            direction = 0;
        } else if (entry->buttonsRepeat & 0x100) {
            direction = 1;
        } else if (entry->buttonsRepeat & 0x400) {
            direction = 2;
        } else if (entry->buttonsRepeat & 0x200) {
            direction = 3;
        }
        if (direction >= 0) {
            // func_813102A4 returns the index reached from `index` along `direction` in
            // D_81312898, following the neighbour entries while func_8130F970 returns 0.
            index = func_813102A4(arg0, index, direction);
            arg0->unk_48 = index;
        }
        if (old != index) {
            Audio_PlayCue(1);
        }
    } else {
        arg0->unk_48 = 0;
        func_8130FBC0(arg0);
    }
    if (entry->buttonsPressed & 0x8000) {
        index = arg0->unk_48;
        if (index < 4) {
            // Written base first: `arg0[index + 0x8C]` makes IDO emit `addu $t9,$a1,$a3`.
            switch (arg0->unk_8C[index]) {
            case 0:
                Audio_PlayCue(0x8F);
                arg0->unk_38 = 4;
                func_8130F8B4(arg0, 0);
                break;
            case 3:
            case 6:
                arg0->unk_38 = 2;
                break;
            }
        } else {
            Audio_PlayCue(0x8F);
            arg0->unk_38 = 4;
            func_8130F8B4(arg0, 0);
        }
    } else if (entry->buttonsRepeat & 0x4000) {
        arg0->unk_38 = 4;
        func_8130F8B4(arg0, 0);
        arg0->unk_48 = -1;
        Audio_PlayCue(3);
    }
    return 1;
}
/* mkdraft:func_8131058C end */

s32 func_813107A0(Fragment14SlotDialog *arg0) {
    func_8130FEC0(arg0, -func_816092FC());
    if (arg0->unk_30 <= 0.0f) {
        arg0->unk_38 = 5;
        arg0->unk_3A = 0;
    }
    return 1;
}



// Calls func_81311C70 with table D_813120E0, or, when the any-selectable flag is set, D_81312128
// if unk_8C[unk_48] is 6 and D_81312104 otherwise. On a nonzero result, sets the
// phase byte to 3 (flag set) or 4 (flag clear).
// func_81310894 uses the result, but there is no return statement: it returns func_81311C70's
// value left in $v0.
s32 func_81310800(unk_func_81310800 *arg0) {
    s32 found;
    if (found = func_81311C70(arg0,
                      (arg0->unk_A8 != 0) ? ((arg0->unk_8C[arg0->unk_48] == 6) ? &D_81312128 : &D_81312104)
                                          : &D_813120E0,
                      arg0->unk_39, -1)) {
        arg0->unk_38 = (arg0->unk_A8 != 0) ? 3 : 4;
    }
    //!bug: no return statement
    return found; // PORT: v0 still holds func_81311C70's result
}
extern void func_81604944(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 *arg4, s32 *arg5); // PORT: as defined in src/fragments/menu_widget_library/fragment11_D9DE0.c
extern void func_81605D24(s32, s32, s32, s32, u8 *);
extern void func_8160615C(s32, s32, s32, f32);
extern void func_81605F94(s32, s32, s32, u8 *, f32);
// PORT: Text_GetString is declared in port_types.h
extern void Font_EndDraw(void);
void func_81310894(Fragment14SlotDialog *arg0, void *arg1) {
    s32 result = 0;
    u8 unusedColor[3] = { 0xFF, 0xFF, 0xFF }; // unused: retail copies the template and never reads it
    s16 rect[4];
    s16 unusedRect[4]; // unused: retail reserves its slot

    func_8130FA0C(arg0);
    func_8130FB58(arg0);
    switch (arg0->unk_38) {
        case 0:
            result = func_8130FE8C(arg0);
            break;
        case 1:
            result = func_8130FF18(arg0);
            break;
        case 3:
            result = func_8131058C(arg0);
            break;
        case 4:
            result = func_813107A0(arg0);
            break;
        case 5:
            result = func_8130FE9C(arg0);
            break;
        case 2:
            result = func_81310800(arg0);
            break;
    }
    if (func_81602AEC(arg0->color, (u8 *)func_81602D70(arg0->unk_A5))) {
        result = 1;
    }
    if (arg0->unk_38 != 0) {
        func_8130F794(arg0, rect);
        func_81600A34(arg1, (u8 *)arg0 + 1, result, rect[0], rect[1], rect[2], rect[3]);
        func_8130F7B8(arg0, rect);
        func_81600A34(arg1, (u8 *)arg0 + 2, 1, rect[0], rect[1], rect[2], rect[3]);
    }
    func_81311AAC(&arg0->menu, arg1);
}


void func_81310A14(Fragment14SlotDialog *arg0) {
    static u8 D_81312150[3] = { 0x00, 0x00, 0x00 };
    static u8 D_81312154[3] = { 0xFF, 0xFF, 0xFF };
    static u8 D_81312158[3] = { 0xFF, 0xBE, 0xDC };
    static u8 D_8131215C[4][3] = {
        { 0x8C, 0x8C, 0xFF }, { 0x3C, 0xD2, 0x5A }, { 0xFF, 0x64, 0x46 }, { 0xFF, 0xF0, 0x00 },
    };
    static u8 D_81312168[3] = { 0xFF, 0xA0, 0xFF };
    s16 rect[4];
    f32 scale;

    scale = func_8130F794(arg0, rect);
    func_81600F0C(arg0->frameId, rect[0], rect[1] - 17, rect[2], 17);
    if (arg0->unk_3C != 0) {
        func_81604944(rect[0], rect[1], rect[2], rect[3], D_81312158, D_81312150);
        func_81605D24(rect[0] - 6, rect[1] - 9, 289, 40, D_81312168);
        func_8160615C(rect[0], rect[1], arg0->unk_A0 + 1, 1.0f);
    } else {
        func_81604944(rect[0], rect[1], rect[2], rect[3], arg0->color, D_81312150);
        func_81605D24(rect[0] - 6, rect[1] - 9, 289, 40, D_8131215C[arg0->unk_A5]);
        func_81605F94(rect[0] - 1, rect[1] - 18, arg0->unk_A4, D_81312154, 1.0f);
    }
    Font_ResetDrawState();
    Font_SetActive(16, 1);
    Font_SetEnvColor(255, 255, 255, 255.0f * scale);
    Font_PrintfAligned(rect[0] + 235, rect[1] + 17, 1, Text_GetString(15, arg0->unk_3C ? 52 : 51));
    Font_EndDraw();
}


/* mkdraft:func_81310BF8 begin */
extern void Font_ResetDrawState(void);
extern void Font_SetLineHeight(s32);
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_PrintfAligned(s32, s32, s32, const char *, ...);
// PORT: Text_GetString is declared in port_types.h
extern void func_8004C594(s32, s32);
extern const s16 D_81312898[70];
#define R143 ((const s16 (*)[10])D_81312898)


void func_81310BF8(Fragment14SlotDialog *arg0) {
    s16 rect[4];
    f32 scale;
    f32 alpha;
    s16 a, b;
    s32 value;
    s32 x, y;
    u8 pad[0x08]; // FAKE: no source local; sizes the block above buffer[0x100] so
                  // rect/scale/alpha land at 0x180/0x17c/0x178 in a 0x188 frame.
                  // Without it the frame is 0x180 and they move to 0x178/0x174/0x170
                  // (diff 111).
    u8 buffer[0x100];
    s32 i;

    scale = func_8130F7B8(arg0, rect);
    if (scale > 0.9f) {
        alpha = (scale - 0.9f) * 10.0f;
    } else {
        alpha = 0.0f;
    }
    func_816048E0(rect[0], rect[1], rect[2], rect[3], 0.0f);
    func_816073A0(rect);
    for (i = 0; i < 7; i++) {
        if (func_8130F970(arg0, i) != 0) {
            a = R143[i][0];
            b = R143[i][1];
            value = (R143[i][2] >= 0) ? R143[i][2] : arg0->unk_90[i];
            func_81603598(a, b, value, i, alpha);
        }
    }
    Font_ResetDrawState();
    if (arg0->unk_38 == 5) {
        if (arg0->unk_48 < 4 && arg0->unk_48 >= 0) {
            Font_SetActive(16, 1);
            Font_PrintfAligned(0x140, 0x169, 1, Text_GetString(15, 0x5E));
        }
    }
    Font_SetLineHeight(0x18);
    Font_SetActive(8, 1);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, (s32)(255.0f * alpha));
    for (i = 0; i != 7; i++) {
        // Slot label coordinates; they shadow the cursor x/y used after the loop.
        s16 number = R143[i][3];
        s16 x = R143[i][4];
        s16 y = R143[i][5];
        if (func_8130F970(arg0, i) != 0) {
            if (number >= 0) {
                if (number == 0x37 && arg0->unk_3C != 0) {
                    number = 0x38;
                }
                Font_SetActive(8, 1);
                Font_PrintfAligned(x, y, 3, Text_GetString(15, number));
            } else if (i < 4) {
                if (arg0->unk_8C[i] == 0) {
                    Font_SetActive(8, 1);
                    Font_PrintfAligned(x, y, 1, arg0->names[i]);
                    Font_SetActive(4, 0);
                    Font_PrintfAligned(x, y + 0x18, 1, "%s %05d", Text_GetString(13, 9),
                                  arg0->ids[i]);
                } else if (arg0->unk_8C[i] == 6) {
                    Font_SetActive(8, 1);
                    Font_PrintfAligned(x, y, 1, Text_GetString(23, 0x40));
                    Font_SetActive(4, 0);
                    Font_PrintfAligned(x, y + 0x18, 1, "%s %s", Text_GetString(13, 9),
                                  Text_GetString(23, 0x41));
                }
            }
        }
    }
    if (func_8130F970(arg0, 4) != 0) {
        func_8004C594(4, arg0->unk_A0);
        Font_SetActive(4, 0);
        Font_PrintfAligned(0xDD, 0x16D, 2, Text_FormatString(buffer, 0x100, 15, 0x5C));
    }
    Font_EndDraw();
    if (scale > 0.98f && arg0->unk_A8 != 0) {
        if (arg0->unk_48 >= 0 && arg0->unk_48 < 7) {
            x = rect[0] + R143[arg0->unk_48][0];
            y = rect[1] + R143[arg0->unk_48][1];

            func_81608918(x - 0x4E, y - 0x87, &arg0->unk_34); // PORT: the draft passed x as a fourth argument the definition ignores
        }
    }
}
/* mkdraft:func_81310BF8 end */
void func_81311030(Fragment14SlotDialog *arg0, void *arg1) {
    if (func_81600DA8((void *)arg1, (u8 *)arg0 + 1) != 0) {
        func_81310A14(arg0);
    }
    if (func_81600DA8((void *)arg1, (u8 *)arg0 + 2) != 0) {
        func_81310BF8(arg0);
    }
    func_81311650(&arg0->menu, arg1);
}

// Returns -2 unless the phase byte at +0x38 is 5 (set by func_813107A0 once the
// value at +0x30 falls to 0) and the counter at +0x3A (incremented by func_8130FE9C)
// is at least 3. Otherwise returns the entry index at +0x48 when the any-selectable
// flag at +0xA8 (set by func_8130FB58) is nonzero, or -1.
s32 func_8131109C(Fragment14SlotDialog *arg0) {
    s32 result;
    s32 result_copy; // FAKE: copy of result restored in the else branch; diff score 1210 without it.

    result = -1;
    if (arg0->unk_38 == 5 && arg0->unk_3A >= 3) {
        result_copy = result;
        if (arg0->unk_A8 != 0) {
            result = arg0->unk_48;
        } else {
            result = result_copy;
        }
    } else {
        result = -2;
    }
    return result;
}
