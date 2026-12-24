#include "global.h"
#include "controller.h"
#include "fragment14.h"
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)
#include "mod_cups.h" // PORT
#include "47580.h"
#include "4AC10.h"
#include "4CC20.h"
#include "641E0.h"
#include "74020.h"
#include "audio_cue_dispatch.h"
#include "controller.h"

// Opens the rental list from the rectangle arg3.
s32 func_8130A460(Fragment14RentalList *arg0, s32 arg1, s32 arg2, s16 *arg3) {
    arg0->state = 5;
    arg0->scale = 0.0f;
    arg0->unk_137B8 = 0.0f;
    arg0->unk_137BC = (f32)(u32)arg0->deck;
    arg0->x = 0.0f;
    arg0->y = 0.0f;
    arg0->unk_137C4 = 0.0f;
    arg0->unk_137CC = 0.0f;
    arg0->unk_137DC = 0;
    arg0->unk_137E0 = 0;
    memcpy(arg0->color, arg3, sizeof(arg0->color));
    arg0->unk_137EC = arg1;
    arg0->unk_137F0 = arg2;
    func_81307C94(arg0);
    func_8130707C(arg0, 1);
    return 1;
}

// Closes the rental list (from state 4).
s32 func_8130A570(Fragment14RentalList *arg0, s32 arg1) {
    if (arg0->state != 4) {
        return 0;
    }
    arg0->unk_137F0 = arg1;
    arg0->nextState = 6;
    func_8130707C(arg0, 0);
    return 1;
}

void func_8130A5D0(Fragment14RentalList *arg0) {
    arg0->dirty = 1;
}

// Moves the cursor forward to the first Pokemon that can still be rented (at most 12 steps).
void func_8130A5E4(Fragment14RentalList *arg0) {
    s32 count;

    for (count = 0; count != 12; count++) {
        Fragment14RentalPage *page = func_81307204(arg0->page, arg0->row);

        if (func_8130456C(&arg0->owner->party, &page->entries[arg0->column]) != 0) {
            break;
        }
        arg0->column += 1;
        if (arg0->column == 4) {
            arg0->column = 0;
            arg0->row = (arg0->row + 1) % 3;
        }
    }
}

// Back to input after a pick (from state 4).
s32 func_8130A708(Fragment14RentalList *arg0) {
    if (arg0->state == 4) {
        // PORT: the retail call passes no argument; arg0 is still in a0 there.
        // PORT: with the panel's cursor on a picked Pokemon, or after LZ's item edit, the list's cursor stays where it was
        if (Fragment14_PortHoveredEntry(&arg0->owner->party) < 0 && !arg0->owner->party.portItemEdit) {
            func_8130A5E4(arg0);
        }
        arg0->nextState = 3;
        return 1;
    }
    return 0;
}

s32 func_8130A760(Fragment14RentalList *arg0) {
    return arg0->state == 2;
}

// Sorts sort order arg1 of a row by callback(species): a bubble sort that permutes items[arg1].
// PORT: 16-bit entries and a longer buffer (MOD_RENTAL_ROWS)
void func_8130A778(Fragment14RentalRow *arg0, s32 arg1, u8 (*callback)(u16)) {
    u8 buffer[MOD_RENTAL_ROWS];
    s32 i;
    s32 j;
    u16 value;
    u8 tmp;

    for (i = 0; i < arg0->count; i++) {
        buffer[i] = callback(arg0->items[0][i]);
    }
    for (i = 0; i < arg0->count; i++) {
        for (j = arg0->count - 1; j > 0; j--) {
            if (buffer[j] < buffer[j - 1]) {
                tmp = buffer[j];
                value = arg0->items[arg1][j];
                buffer[j] = buffer[j - 1];
                arg0->items[arg1][j] = arg0->items[arg1][j - 1];
                buffer[j - 1] = tmp;
                arg0->items[arg1][j - 1] = value;
            }
        }
    }
}

u8 func_8130A880(u8 arg0) {
    return arg0;
}

extern u8 func_800637C0(u8);
// PORT: the cups' Pokémon (mod_rentals.h) come last in both Pokédex orders
static u8 Fragment14_PortDexRank(u16 species) {
    return (species & MOD_RENTAL_SPECIES) ? 0xFF : func_8130A880(species);
}
static u8 Fragment14_PortJohtoRank(u16 species) {
    return (species & MOD_RENTAL_SPECIES) ? 0xFF : func_800637C0(species);
}
static u8 Fragment14_PortNameRank(u16 species) {
    if (Port_ModCup_Active()) {
        return Port_ModCup_NameRank(species);
    }
    return (species & MOD_RENTAL_SPECIES) ? Port_ModRentals_NameRank(species) : Port_Gags_NameRank(species);
}

void func_8130A88C(Fragment14RentalRow *arg0) {
    // PORT: were func_8130A880, func_800637C0 and func_80073450: with mods' Pokémon and the Missingno Rental
    func_8130A778(arg0, 2, Fragment14_PortDexRank);
    func_8130A778(arg0, 3, Fragment14_PortJohtoRank);
    func_8130A778(arg0, 4, Fragment14_PortNameRank);
}

// The box view: three party panels in a ring (func_8130AF94), the current one and its index; func_8130B06C and
// func_8130B0E0 step the ring forward and back. owner->data->unk_944 is the selected box.

void func_8130A8E0(Fragment14BoxView *arg0, s32 arg1) {
    s16 sp30[4];
    s16 sp28[4];
    f32 sp24;

    sp24 = arg0->unk_E8F0;
    arg0->unk_E8F0 = 0.0f;
    func_8130B3B8(arg0, sp30);
    arg0->unk_E8F0 = 16.0f;
    func_8130B3B8(arg0, sp28);
    if (arg1 != 0) {
        func_81609A90(sp30, sp28);
    } else {
        func_81609A90(sp28, sp30);
    }
    arg0->unk_E8F0 = sp24;
}

extern f32 (*D_8160BD1C)(f32);
f32 func_8130A98C(Fragment14BoxView *arg0) {
    return D_8160BD1C(arg0->unk_E8FC / 16);
}

s32 func_8130A9C8(Fragment14BoxView *arg0) {
    return arg0->state == 7;
}

// Command lists that this file's .data records point at.
Frag14Entry D_813125F0[3] = { { 79, 163, 2, 0 }, { 80, 163, 4, 0 }, { 81, 3, -1, 0 } };
Frag14Entry D_81312608[1] = { { 78, 2, 3, 0 } };
Frag14Entry D_81312610[2] = { { 68, 163, 1, 0 }, { 69, 3, -1, 0 } };
Frag14Entry D_81312620[3] = { { 82, 147, 3, 0 }, { 83, 3, -1, 0 }, { 84, 163, 4, 0 } };
// func_8130B220's initial rectangle (x, y, width, height). PORT: the N64 bytes 00 35 00 46 02 19 01 80 as s16s.
const s16 D_81312638[4] = { 0x35, 0x46, 0x219, 0x180 };
// func_8130C570's title colors: blended from the last three bytes to the first three.
const u8 D_81312640[8] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00 };

s32 func_8130A9DC(Fragment14BoxView *arg0) {
    switch (arg0->state) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 11:
        return 1;
    default:
        // PORT: retail's case 9 returns whatever $v0 held; 0 here.
        return 0;
    }
}

s32 func_8130AA18(Fragment14BoxView *arg0) {
    switch (arg0->state) {
    case 2:
    case 3:
    case 5:
    case 7:
        return 1;
    default:
        // PORT: retail's case 9 returns whatever $v0 held; 0 here.
        return 0;
    }
}

// Whether box arg1 is not the selected one, or the view is busy.
s32 func_8130AA54(Fragment14BoxView *arg0, s32 arg1) {
    return (arg1 != arg0->unk_E914 + arg0->unk_E915) || (arg0->unk_E913 != 0) || (arg0->unk_E90C != 0) ||
           (arg0->state < 12);
}

extern f32 (*D_8160BD04)(f32);
f32 func_8130AAA8(Fragment14BoxView *arg0, f32 arg1, f32 arg2) {
    f32 t;
    f32 target;
    f32 base;

    if (arg0->state == 9 && (f32)(arg0->unk_E915 + arg0->unk_E914) < arg1) {
        arg2 -= D_8160BD04(arg0->unk_E904 / 16);
    }
    if (func_8130AA54(arg0, (s32)arg1)) {
        t = func_8130A98C(arg0);
        target = (arg1 - arg0->unk_E915 - arg0->unk_E914) * 166.0f + 101.0f;
    } else {
        t = 1.0f - arg0->unk_E8F0 / 16;
        if (arg0->unk_E908) {
            target = -143.0f;
        } else {
            target = 91.0f;
        }
    }
    base = 166.0f * arg2 + 128.0f;
    return (target - base) * t + base;
}

extern f32 (*D_8160BD08)(f32);

// Draws one box's panel at row arg2.
void func_8130AC40(Fragment14BoxView *arg0, PartyPanel *arg1, s32 arg2, f32 arg3) {
    s16 rect[4];
    f32 scale;
    f32 t;
    s32 x;
    s32 y;
    s32 selected;
    s32 flag1;
    s32 flag2;
    s16 *clip;

    scale = func_8130B4E8(arg0, rect);
    t = scale;
    x = 95;
    y = func_8130AAA8(arg0, (f32)arg2, arg3);
    selected = arg2 == arg0->unk_E915 + arg0->unk_E914;
    flag1 = selected && func_8130A9C8(arg0);
    flag2 = flag1 && func_8130AA18(arg0);
    clip = func_8130AA54(arg0, arg2) ? rect : NULL;
    if (rect[3] + rect[1] >= y - 20 && rect[1] <= y + 166) {
        if (arg0->state == 9 && selected) {
            t = 1.0f - D_8160BD08(arg0->unk_E904 / 16);
        }
        if (clip) {
            x = (rect[2] + rect[0] - x) * (1.0f - t) + x;
        }
        if ((!selected || (arg0->state != 10 && arg0->state != 9)) && arg1->entries[0].species == 0) {
            func_8160B54C(x, y, clip);
        } else {
            func_8160B3E0(arg1, x, y, arg2, -1, 0, scale, NULL, clip, 0, flag1, flag2, !func_8130AA54(arg0, arg2),
                          arg0->owner->emptyIcon);
        }
    }
}

// Loads box arg2 into a panel, or empties it past the last box.
void func_8130AEF4(Fragment14BoxView *arg0, PartyPanel *arg1, s32 arg2) {
    s32 limit;

    limit = func_81302290(arg0->owner);
    func_8160B8A8(arg1, func_813002D0(arg0->owner), NULL);
    if (arg2 >= 0 && arg2 < limit) {
        func_8160A438(arg1, (s8)arg0->owner->data->unk_944, arg2);
    } else {
        func_8160A994(arg1);
    }
    func_8160A6AC(arg1);
}

void func_8130AF94(Fragment14BoxView *arg0) {
    s32 i;

    for (i = 0; i < 3; i++) {
        func_8130AEF4(arg0, &arg0->panels[i], arg0->first + i);
        arg0->panels[i].prev = &arg0->panels[(i <= 0) ? 2 : i - 1];
        arg0->panels[i].next = &arg0->panels[(i + 1 >= 3) ? 0 : i + 1];
    }
    arg0->current = &arg0->panels[0];
}

void func_8130B06C(Fragment14BoxView *arg0) {
    if (arg0->first < 8) {
        arg0->first++;
        arg0->current = arg0->current->next;
        func_8130AEF4(arg0, func_8160A33C(arg0->current, 2), arg0->first + 2);
    }
}

void func_8130B0E0(Fragment14BoxView *arg0) {
    if (arg0->first > 0) {
        arg0->first--;
        arg0->current = arg0->current->prev;
        func_8130AEF4(arg0, arg0->current, arg0->first);
    }
}

// Brings the ring to the scroll position: steps one panel at a time, or reloads all three after a jump.
void func_8130B12C(Fragment14BoxView *arg0) {
    s32 value = (s32)arg0->unk_E8F8;
    s32 state = arg0->first;
    s32 difference;
    s32 amount;

    if (value != state) {
        difference = value - state;
        amount = (difference > 0) ? difference : -difference;
        if (amount >= 3) {
            func_8130AF94(arg0);
            return;
        }
        while (arg0->first < value) {
            func_8130B06C(arg0);
        }
        while (value < arg0->first) {
            func_8130B0E0(arg0);
        }
    }
}

// The panel of the selected box.
PartyPanel *func_8130B1F4(Fragment14BoxView *arg0) {
    return func_8160A33C(arg0->current, arg0->unk_E914);
}

void func_8130B220(Fragment14BoxView *arg0, struct Fragment14State *arg1, s32 arg2, s32 arg3) {
    s32 count = arg3 - 1;
    s32 enabled = 1;

    if (count < 0) {
        count = 0;
        enabled = 0;
    }
    memset(arg0, 0, sizeof(*arg0));
    arg0->state = 0;
    arg0->owner = arg1;
    arg0->first = count;
    arg0->controller = arg2;
    func_8130AF94(arg0);
    arg0->unk_E8F0 = 0.0f;
    arg0->unk_E915 = count;
    arg0->unk_E8F8 = count;
    arg0->unk_E914 = enabled;
    arg0->unk_E8F4 = enabled;
    arg0->unk_E8FC = 0.0f;
    memcpy(arg0->color, D_81312638, sizeof(arg0->color));
    arg0->unk_E908 = 0;
    arg0->unk_E913 = 0;
    arg0->unk_E90C = 0;
}

void func_8130B320(Fragment14BoxView *arg0, s16 *arg1, s32 arg2, s32 arg3) {
    arg0->unk_E913 = (u8)arg2;
    arg0->unk_E908 = arg3;

    switch (arg0->state) {
    case 0:
    case 13:
        arg0->unk_E8F0 = 0.0f;
        /* fall through */
    case 12:
        arg0->state = 1;
        break;
    default:
        break;
    }
    memcpy(arg0->color, arg1, sizeof(arg0->color));
    func_8130A8E0(arg0, 1);
}

f32 func_8130B3B8(Fragment14BoxView *arg0, s16 *arg1) {
    f32 scale;
    s16 *colorA;
    s16 *colorB;

    scale = D_8160BD08(arg0->unk_E8F0 / 16);
    colorA = arg0->color;
    colorB = func_81609530(1);
    if (arg0->unk_E8FC > 0.0f) {
        scale = func_8130A98C(arg0);
        colorA = func_81609530(1);
        colorB = func_81609530(6);
        func_8160945C(arg1, colorA, colorB, scale);
        return 1.0f;
    }
    if ((arg0->state == 12 || arg0->state == 13) && arg0->unk_E913 == 0 && arg0->unk_E90C != 1) {
        colorA = func_81609530(arg0->unk_E908 ? 10 : 3);
    }
    func_8160945C(arg1, colorA, colorB, scale);
    return scale;
}

f32 func_8130B4E8(Fragment14BoxView *arg0, s16 *rect) {
    f32 scale = func_8130B3B8(arg0, rect);
    f32 dx = 19.0f * scale;
    f32 t;
    f32 dy;

    if (arg0->unk_E8FC > 0.0f) {
        t = 1.0f - func_8130A98C(arg0);
    } else {
        t = scale;
    }
    dy = t * 30.0f;
    rect[0] += 8.0f + dx;
    rect[1] += 8.0f + dy;
    rect[2] -= 19 + dx;
    rect[3] -= 19 + dy;
    return scale;
}

// Opens the detail window on the Pokemon under the box cursor (unless it is already shown, when arg1 is set).
s32 func_8130B620(Fragment14BoxView *arg0, s32 arg1) {
    PartyPanel *panel;
    s16 pos[4];
    PartyPanelEntry *item;

    panel = func_8130B1F4(arg0);
    item = &panel->entries[panel->cursor];
    if (arg1 != 0 && item == arg0->owner->detail.data) {
        return 0;
    }
    func_8160B5BC(panel, pos);
    pos[0] += 0x5F;
    pos[1] += func_8130AAA8(arg0, (f32)(arg0->unk_E914 + arg0->first), 0.0f);
    func_8130EB04(&arg0->owner->detail, arg0->controller, item, 2, NULL, (unk_func_8130D45C *)pos,
                  (unk_func_8130D45C *)pos, 0x98);
    return 1;
}

s32 func_8130B74C(Fragment14BoxView *arg0) {
    arg0->unk_E8F0 = 0.0f;
    arg0->unk_E8FC = 0.0f;
    return 1;
}

s32 func_8130B770(Fragment14BoxView *arg0) {
    arg0->unk_E8F0 += func_816092FC();
    arg0->unk_E8FC = 0.0f;
    if (arg0->unk_E8F0 >= 16.0f) {
        arg0->unk_E8F0 = 16.0f;
        arg0->state = 2;
    }
    return 1;
}

s32 func_8130B7F8(Fragment14BoxView *arg0) {
    arg0->unk_E8F0 = 16.0f;
    arg0->unk_E8FC += func_816092FC();
    if (arg0->unk_E8FC >= 16.0f) {
        arg0->unk_E8FC = 16.0f;
        arg0->state = 7;
        func_8130B620(arg0, 0);
    }
    return 1;
}

s32 func_8130B88C(Fragment14BoxView *arg0) {
    arg0->unk_E8F0 = 16.0f;
    arg0->unk_E8FC = arg0->unk_E8FC - func_816092FC();
    if (arg0->unk_E8FC <= 0.0f) {
        arg0->unk_E8FC = 0.0f;
        arg0->state = 2;
    }
    func_8130F5AC(&arg0->owner->detail);
    return 1;
}

extern void func_800226C0(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
void func_8130B91C(Fragment14BoxView *arg0) {
    u8 value = arg0->unk_E915;

    if ((s32)value > 0) {
        arg0->unk_E915 = value - 1;
        arg0->state = 5;
        func_800226C0(1);
    }
}

void func_8130B95C(Fragment14BoxView *arg0) {
    u8 value = arg0->unk_E915;

    if ((s32)value < 8) {
        arg0->unk_E915 = value + 1;
        arg0->state = 5;
        func_800226C0(1);
    }
}

void func_8130B9A0(Fragment14BoxView *arg0) {
    u8 value = arg0->unk_E914;

    if ((s32)value > 0) {
        arg0->unk_E914 = value - 1;
        arg0->state = 3;
        func_800226C0(1);
        return;
    }
    func_8130B91C(arg0);
}

void func_8130B9F4(Fragment14BoxView *arg0) {
    u8 value = arg0->unk_E914;

    if ((s32)value <= 0) {
        arg0->unk_E914 = value + 1;
        arg0->state = 3;
        func_800226C0(1);
        return;
    }
    func_8130B95C(arg0);
}

// A on a box.
void func_8130BA48(Fragment14BoxView *arg0) {
    PartyPanel *panel = func_8130B1F4(arg0);

    if (panel->entries[0].species == 0) {
        func_800226C0(5);
        return;
    }
    func_800226C0(0x90);
    switch (arg0->unk_E913) {
    case 0:
    case 1:
        arg0->state = 4;
        break;
    case 2:
        arg0->state = 6;
        break;
    }
}

// State 2: input.
s32 func_8130BADC(Fragment14BoxView *arg0) {
    ControllerState *controller = &D_800CE060[arg0->controller];
    u16 flags;

    arg0->unk_E8F0 = 16.0f;
    arg0->unk_E8FC = 0.0f;
    arg0->unk_E8F8 = (f32)arg0->unk_E915;
    arg0->unk_E8F4 = (f32)arg0->unk_E914;
    flags = controller->buttonsRepeat;
    if (flags & 0x8000) {
        func_8130BA48(arg0);
    } else if (flags & 0x800) {
        func_8130B9A0(arg0);
    } else if (flags & 0x400) {
        func_8130B9F4(arg0);
    } else if (flags & 8) {
        func_8130B91C(arg0);
    } else if (flags & 4) {
        func_8130B95C(arg0);
    } else if (flags & 0x4000) {
        func_800226C0(3);
        arg0->unk_E90C = 1;
        arg0->state = 12;
    }
    return 1;
}

// State 7: the panel's own cursor; B closes the detail window.
s32 func_8130BC44(Fragment14BoxView *arg0) {
    ControllerState *controller = &D_800CE060[arg0->controller];
    PartyPanel *panel;

    panel = func_8130B1F4(arg0);
    arg0->unk_E8F0 = 16.0f;
    arg0->unk_E8FC = 16.0f;
    if (func_8160B6E4(panel) == 0 && (controller->buttonsRepeat & 0x8000) == 0 &&
        (controller->buttonsRepeat & 0x4000) != 0 && arg0->owner->detail.state < 5) {
        func_800226C0(3);
        arg0->state = 8;
        return 1;
    }
    func_8160B828(panel);
    func_8130B620(arg0, 1);
    return 1;
}

s32 func_8130BD2C(Fragment14BoxView *arg0) {
    arg0->unk_E8FC = 0.0f;
    arg0->unk_E8F0 -= func_816092FC();
    if (arg0->unk_E8F0 <= 0.0f) {
        arg0->unk_E8F0 = 0.0f;
        arg0->state = 13;
    }
    func_8130F5AC(&arg0->owner->detail);
    return 1;
}

// State 10: release the box's Pokemon one by one, then delete the box.
s32 func_8130BDB8(Fragment14BoxView *arg0) {
    PartyPanel *panel = func_8130B1F4(arg0);
    s32 done;
    s32 i;
    s32 j;
    s32 count;

    arg0->unk_E900 += func_816092FC();
    done = TRUE;
    if (arg0->unk_E900 >= 120.0f) {
        arg0->unk_E900 = 120.0f;
        for (j = 0; j < 6; j++) {
            if (panel->flash[j] != 0) {
                done = FALSE;
                break;
            }
        }
        if (done) {
            arg0->unk_E904 = 0.0f;
            arg0->state = 9;
            func_800226C0(0xA8);
            func_8160A780(arg0->owner->data->unk_944, arg0->first + arg0->unk_E914);
        }
    } else {
        count = arg0->unk_E900 * 9.0f / 120.0f;
        if (count >= 7) {
            count = 6;
        }
        for (i = 0; i < count; i++) {
            func_8160B9A0(panel, 5 - i, 1);
        }
    }
    return TRUE;
}

s32 func_8130BF1C(Fragment14BoxView *arg0) {
    arg0->unk_E904 += func_816092FC();
    if (arg0->unk_E904 >= 16.0f) {
        arg0->unk_E904 = 16.0f;
        func_8130AF94(arg0);
        if (func_81302290(arg0->owner) > 0) {
            arg0->state = 11;
            func_800226C0(0x11);
        } else {
            arg0->state = 2;
        }
    }
    return 1;
}

s32 func_8130BFCC(Fragment14BoxView *arg0) {
    arg0->unk_E8FC = 0.0f;
    arg0->unk_E8F0 = 0.0f;
    return 0;
}

// State 3: the cursor slides to the selected row.
s32 func_8130BFF0(Fragment14BoxView *arg0) {
    f32 delta = func_816092FC();
    f32 step;

    arg0->unk_E8FC = 0.0f;
    step = delta / 4;
    if (arg0->unk_E8F4 + step < (f32)arg0->unk_E914) {
        arg0->unk_E8F4 = arg0->unk_E8F4 + step;
    } else if ((f32)arg0->unk_E914 < arg0->unk_E8F4 - step) {
        arg0->unk_E8F4 = arg0->unk_E8F4 - step;
    } else {
        arg0->unk_E8F4 = (f32)arg0->unk_E914;
        arg0->state = 2;
    }
    return 1;
}

s32 func_8130C0BC(Fragment14BoxView *arg0) {
    s32 result = func_81311C70(&arg0->owner->menu, &D_8131200C[arg0->unk_E914], arg0->controller, -1);

    if (result != -1) {
        if (result == 1) {
            arg0->state = 2;
        }
    } else {
        arg0->state = 12;
        func_8130A8E0(arg0, 0);
    }
    return 1;
}

// State 4: the box's command menu.
s32 func_8130C14C(Fragment14BoxView *arg0) {
    PartyPanel *panel;
    Frag14Record *entry;
    s32 result;

    panel = func_8130B1F4(arg0);
    if (arg0->unk_E913 == 0) {
        entry = &D_81312054[arg0->unk_E914];
    } else {
        entry = &D_81311FA0[arg0->unk_E914];
    }
    result = func_81311C70(&arg0->owner->menu, entry, arg0->controller, -1);
    switch (result) {
    case 2:
        arg0->unk_E900 = 0.0f;
        arg0->state = 10;
        break;
    case 3:
        if (func_8160A8DC(panel) > 0) {
            arg0->state = 12;
            arg0->unk_E90C = 0;
            func_8130A8E0(arg0, 0);
        }
        break;
    case 4:
        arg0->state = 6;
        break;
    case -1:
        arg0->state = 2;
        break;
    }
    return 1;
}

// State 5: the rows slide to the scroll position.
s32 func_8130C270(Fragment14BoxView *arg0) {
    f32 delta = func_816092FC();
    f32 step = delta / 8;

    if (arg0->unk_E8F8 + step < (f32)arg0->unk_E915) {
        arg0->unk_E8F8 = arg0->unk_E8F8 + step;
    } else if ((f32)arg0->unk_E915 < arg0->unk_E8F8 - step) {
        arg0->unk_E8F8 = arg0->unk_E8F8 - step;
    } else {
        arg0->unk_E8F8 = (f32)arg0->unk_E915;
        arg0->state = 2;
    }
    func_8130B12C(arg0);
    return 1;
}

// Runs the state and registers the frame (widget arg0) and the rows (widget arg0 + 1).
void func_8130C334(Fragment14BoxView *arg0, void *arg1) {
    s16 rect1[4];
    s16 rect2[4];
    s32 i;
    s32 active;

    active = 0;
    switch (arg0->state) {
    case 0:
        active = func_8130B74C(arg0);
        break;
    case 1:
        active = func_8130B770(arg0);
        break;
    case 2:
        active = func_8130BADC(arg0);
        break;
    case 3:
        active = func_8130BFF0(arg0);
        break;
    case 4:
        active = func_8130C14C(arg0);
        break;
    case 11:
        active = func_8130C0BC(arg0);
        break;
    case 5:
        active = func_8130C270(arg0);
        break;
    case 12:
        active = func_8130BD2C(arg0);
        break;
    case 6:
        active = func_8130B7F8(arg0);
        break;
    case 8:
        active = func_8130B88C(arg0);
        break;
    case 7:
        active = func_8130BC44(arg0);
        break;
    case 10:
        active = func_8130BDB8(arg0);
        break;
    case 9:
        active = func_8130BF1C(arg0);
        break;
    case 13:
        active = func_8130BFCC(arg0);
        break;
    }
    if (func_81602AEC(arg0->owner->color, (u8 *)func_81602D70(arg0->controller)) != 0) {
        active = 1;
    }
    for (i = 0; i < 3; i++) {
        func_8160A50C(&arg0->panels[i]);
    }
    func_8130B3B8(arg0, rect1);
    func_81600A34(arg1, arg0, arg0->state == 5 || arg0->state == 2 || arg0->state == 3, rect1[0], rect1[1], rect1[2],
                  rect1[3]);
    func_8130B4E8(arg0, rect2);
    func_81600A34(arg1, (u8 *)arg0 + 1, active, rect2[0], rect2[1], rect2[2], rect2[3]);
}

extern f32 __sinf(f32);
// PORT: func_8004C54C is declared in port_types.h
// PORT: func_8004C874 is declared in port_types.h
extern void *func_8004C8A0(void *arg0, s32 arg1, s32 arg2, s32 arg3);
extern void func_81607408(void);

// Draws the box view's frame, title and scroll bar. arg0 is the frame rectangle (x, y, width, height).
void func_8130C570(s16 *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4, BattleRules *arg5) {
    u8 buf[0x80];
    u16 unk56;
    u8 color[4];
    f32 phase;
    f32 var_fs0;

    unk56 = 0x55;
    if (arg2 > 0.0f) {
        var_fs0 = (1.0f - arg2) * 30.0f;
    } else {
        var_fs0 = 30.0f * arg1;
    }
    phase = (__sinf(((f32)D_813120A4 * 6.2831855f) / (f32)D_813120A0) * 0.5f) + 0.5f;
    D_813120A4 = (s32)(func_816092FC() + (f32)D_813120A4);
    color[0] = (u8)(((f32)(D_81312640[0] - D_81312640[3]) * phase) + (f32)D_81312640[3]);
    color[1] = (u8)(((f32)(D_81312640[1] - D_81312640[4]) * phase) + (f32)D_81312640[4]);
    color[2] = (u8)(((f32)(D_81312640[2] - D_81312640[5]) * phase) + (f32)D_81312640[5]);
    switch (arg4) {
    case 0:
        unk56 = 0x56;
        break;
    case 1:
        unk56 = 0x4C;
        break;
    case 2:
        break;
    }
    func_816048E0(arg0[0], arg0[1], arg0[2], arg0[3], 0.0f);
    if (arg1 > 0.99f) {
        // PORT: retail also passes 1, 1 (scroll arrows); Fragment11_DrawScrollBar never reads them.
        Fragment11_DrawScrollBar(arg0[0] + 7, (s32)((f32)(arg0[1] + 7) + var_fs0), (s32)(19.0f * arg1),
                      (s32)(((f32)arg0[3] - var_fs0) - 17.0f), arg3);
    } else {
        Fragment11_DrawScrollBarTrack(arg0[0] + 7, (s32)((f32)(arg0[1] + 7) + var_fs0), (s32)(19.0f * arg1),
                      (s32)(((f32)arg0[3] - var_fs0) - 17.0f));
    }
    func_816073A0(arg0);
    func_816054FC(arg0[0] + 7, arg0[1] + 7, arg0[2] - 0x11, (s32)var_fs0);
    if (var_fs0 > 3.0f) {
        func_8004C54C(0x14, func_8004C874(0xF, arg5->unk_3E));
        func_800498C4();
        func_800496A4(4, 1);
        func_800495F8((arg0[2] + arg0[0]) - 0x18, (s32)(((f32)(arg0[1] + 0xE) - 30.0f) + var_fs0), 2,
                      func_8004C8A0(buf, 0x80, 0xF, 0x4D));
        func_8004972C(color[0], color[1], color[2], (s32)(255.0f * arg1));
        func_800495BC(arg0[0] + 0x14, (s32)(((f32)(arg0[1] + 0xE) - 30.0f) + var_fs0), func_8004C874(0xF, unk56));
        func_800499EC();
    }
    func_81607408();
}

extern void func_81608044(s32 arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4, s32 *arg5); // PORT: as defined in src/fragments/menu_widget_library/fragment11_D9DE0.c
extern void func_8004B314(s32, s32, s32, s32);
extern void func_8004B2CC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4, u8 arg5, u8 arg6, s32 arg7); // PORT: as defined in src/4AC10.c
void func_8130CB5C(Fragment14BoxView *arg0, void *arg1) {
    PartyPanel *selected;
    PartyPanel *panel;
    f32 scale;
    s16 rect[4];
    s32 i;
    s32 flag;
    s16 rect2[4];
    s32 y;
    s16 rect3[4];

    flag = 0;
    selected = func_8130B1F4(arg0);
    if (func_81600DA8(arg1, arg0) != 0) {
        scale = func_8130B3B8(arg0, rect);
        func_8130C570(rect, scale, func_8130A98C(arg0), arg0->unk_E8F8 / 8, arg0->unk_E913,
                      arg0->owner->data->unk_940);
        flag = 1;
    }
    if (func_81600DA8(arg1, (u8 *)arg0 + 1) != 0) {
        if (flag == 0) {
            func_8130B4E8(arg0, rect2);
            func_81608044(rect2[0], rect2[1], rect2[2], rect2[3], 0.0f, D_813120A8);
        }
        for (i = 0; i < 3; i++) {
            panel = func_8160A33C(arg0->current, i);
            if (arg0->state != 7 || panel == selected) {
                func_8130AC40(arg0, panel, arg0->first + i,
                              ((f32)(s32)arg0->unk_E8F8 - arg0->unk_E8F8) + (f32)i);
            }
        }
        if (func_8130A9DC(arg0) != 0) {
            y = func_8130AAA8(arg0, arg0->unk_E8F4 + arg0->unk_E8F8,
                              arg0->unk_E8F4 + ((f32)(s32)arg0->unk_E8F8 - arg0->unk_E8F8));
            func_8130B4E8(arg0, rect3);
            func_81607360(rect3);
            if (func_8130AA18(arg0) != 0) {
                func_8004B314(0x5F, y, 0x1D6, 0x92);
            } else {
                func_8004B2CC(0x5F, y, 0x1D6, 0x92, 0x96, 0x96, 0x5A, 0);
            }
            func_81607408();
        }
    }
}

// The box view's result once closed: -1 cancelled, otherwise the chosen box + 1.
s32 func_8130CDD4(Fragment14BoxView *arg0) {
    if (arg0->state != 13) {
        return 0;
    }
    if (arg0->unk_E90C != 0) {
        return -1;
    }
    return arg0->unk_E914 + arg0->first + 1;
}
