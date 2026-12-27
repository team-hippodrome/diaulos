#include "global.h"
#include "fragment14.h"
#include "71E10.h"
#include "C180.h"
#include "controller.h"
#include "enhancements/enhancements.h" // PORT: better rental navigation (an enhancement)
#include "hippodrome/rental_nav.h" // PORT
#include "cheats.h" // PORT

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void Audio_PlayCue(u32);


// The record the owner's entry pointer at 0x940 leads to; bit 31 of its word at 0x40 is a flag.
// The owner's selected entry: a byte per slot at 0x900 and the record at 0x940.
// The owner the selection screen reports to (its pointer is at +0x4DA0).
// A party entry as func_81302EE4 receives it: the 0x58-byte Pokemon data plus one more word.
// One of the six 0xCE8-byte party slots at the start of the selection screen object.
// The selection screen object.

// The menu entries (message, sound, value, mode) the boxes below list.
Frag14Entry D_813122B0[2] = { { 66, 163, 1, 0 }, { 67, 3, -1, 0 } };
Frag14Entry D_813122C0[1] = { { 31, 2, 0, 0 } };
Frag14Entry D_813122C8[1] = { { 33, 147, 1, 0 } };
Frag14Entry D_813122D0[1] = { { 33, 2, 1, 0 } };
Frag14Entry D_813122D8[1] = { { 34, 2, 1, 0 } };
Frag14Entry D_813122E0[1] = { { 35, 2, 1, 3 } };
Frag14Entry D_813122E8[1] = { { 36, 2, 1, 0 } };
Frag14Entry D_813122F0[5] = { { 26, 147, 1, 0 }, { 27, 148, 3, 0 }, { 28, 149, 4, 0 }, { 29, 150, 5, 0 }, { 30, 151, 6, 0 } };
Frag14Entry D_81312318[4] = { { 26, 147, 2, 0 }, { 28, 149, 4, 0 }, { 29, 150, 5, 0 }, { 30, 151, 6, 0 } };
Frag14Entry D_81312338[4] = { { 26, 147, 1, 0 }, { 28, 149, 4, 0 }, { 29, 150, 5, 0 }, { 30, 151, 6, 0 } };
Frag14Entry D_81312358[4] = { { 26, 147, 1, 0 }, { 27, 148, 3, 0 }, { 28, 149, 4, 0 }, { 29, 150, 5, 0 } };
Frag14Entry D_81312378[3] = { { 26, 147, 2, 0 }, { 28, 149, 4, 0 }, { 29, 150, 5, 0 } };
Frag14Entry D_81312390[3] = { { 26, 147, 1, 0 }, { 28, 149, 4, 0 }, { 29, 150, 5, 0 } };


// PORT: the menu boxes func_81311C70 shows (fragment14 data, 0x24 bytes each on the N64), defined here so their
// entry pointers are host pointers. Values from the US ROM.
Frag14Record D_81311D60[1] = {
    { 0x00000000, 0, 320, 240, 0, 0, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 2, 15, D_813122B0 },
};
Frag14Record D_81311D84[1] = {
    { 0x00000000, 0, 320, 240, 0, 0, 16, 19, 16, 19, 16, 24, 32, -1, -1, 3, 1, 15, D_813122C0 },
};
Frag14Record D_81311DA8[2] = {
    { 0x00000000, 0, 320, 240, 0, 0, 16, 19, 16, 19, 16, 24, 32, -1, 1, 147, 1, 15, D_813122C8 },
    { 0x00000000, 0, 320, 240, 0, 0, 16, 19, 16, 19, 16, 24, 32, -1, 1, 2, 1, 15, D_813122D0 },
};
Frag14Record D_81311DF0[1] = {
    { 0x01000000, 0, 320, 240, 0, 0, 16, 19, 16, 19, 16, 24, 32, -1, 1, 2, 1, 15, D_813122D8 },
};
Frag14Record D_81311E14[2] = {
    { 0x01000000, 0, 320, 255, 0, -1, 16, 19, 16, 19, 16, 24, 32, -1, 1, 2, 1, 15, D_813122E0 },
    { 0x01000000, 0, 320, 240, 0, 0, 16, 19, 16, 19, 16, 24, 32, -1, 1, 2, 1, 15, D_813122E8 },
};
Frag14Record D_81311E5C[6] = {
    { 0x00000000, 0, 320, 255, 0, -1, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 5, 15, D_813122F0 },
    { 0x00000000, 0, 320, 255, 0, -1, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 4, 15, D_81312318 },
    { 0x00000000, 0, 320, 255, 0, -1, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 4, 15, D_81312338 },
    { 0x00000000, 0, 320, 255, 0, -1, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 4, 15, D_81312358 },
    { 0x00000000, 0, 320, 255, 0, -1, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 3, 15, D_81312378 },
    { 0x00000000, 0, 320, 255, 0, -1, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 3, 15, D_81312390 },
};
Frag14Record D_81311F40[1] = {
    { 0x01000000, 0, 320, 240, 0, 0, 16, 19, 16, 19, 16, 24, 32, -1, 1, 2, 1, 15, D_81312470 },
};
Frag14Record D_81311FA0[3] = {
    { 0x01000000, 0, 320, 366, 0, 0, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 3, 15, D_813125F0 },
    { 0x01000000, 0, 320, 200, 0, 0, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 3, 15, D_813125F0 },
    { 0x00000000, 1, 320, 240, 0, 0, 20, 23, 58, 23, 16, 24, 32, -1, 1, 2, 1, 15, D_81312608 },
};
Frag14Record D_8131200C[2] = {
    { 0x01000000, 0, 320, 240, 0, 0, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 2, 15, D_81312610 },
    { 0x01000000, 0, 320, 240, 0, 0, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 2, 15, D_81312610 },
};
Frag14Record D_81312054[2] = {
    { 0x00000000, 0, 320, 366, 0, 0, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 3, 15, D_81312620 },
    { 0x00000000, 0, 320, 200, 0, 0, 16, 19, 57, 19, 8, 20, 28, -1, -1, 3, 3, 15, D_81312620 },
};


s32 func_81302BB0(Fragment14PartyPanel *arg0) {
    return arg0->unk_4DBC >= 0;
}

// PORT: better rental navigation (gEnhancements.RentalNavigation, hippodrome-utils BETTER_RENTAL_NAVIGATION.md). While
// the rental list takes input (states 12 and 13) the panel's cursor can also be on a picked Pokemon (Z moves it): A in
// the list replaces it, B takes it out and LZ edits its held item. Retail keeps the cursor on the next empty slot.

// The "Any Pokémon in the party" cheat (cheats.h) is on for the player choosing this party.
s32 Fragment14_PortAnyParty(Fragment14PartyPanel *arg0) {
    return Port_CheatOnForPort(PORT_CHEAT_ANY_PARTY, arg0->base.controller);
}

// The slot under the cursor when it holds a Pokemon the list would replace, else -1.
s32 Fragment14_PortHoveredEntry(Fragment14PartyPanel *arg0) {
    s32 slot = func_8160A920(&arg0->base);

    if ((arg0->state != 0xC && arg0->state != 0xD) || arg0->base.entries[slot].species == 0 ||
        !Port_Enh_RentalNavigationEnabled()) {
        return -1;
    }
    return slot;
}

// Z: the next picked Pokemon, then the first empty slot, then around to the first one. 0: nowhere to go.
s32 Fragment14_PortHoverNext(Fragment14PartyPanel *arg0) {
    s32 next = hu_rn_hover_step(arg0->base.cursor, 1, func_8160A8DC(&arg0->base), 6, true);

    if (arg0->state != 0xD || next == arg0->base.cursor) {
        return 0;
    }
    arg0->base.previousCursor = arg0->base.cursor;
    arg0->base.cursorProgress = 0.0f;
    arg0->base.cursor = next;
    arg0->dirty = 1;
    return 1;
}

// LZ: the item grid for the Pokemon under the cursor, through states 18 and 10, which retail runs over the whole party.
// On the empty slot it is the last Pokemon picked. 0: nothing to edit.
s32 Fragment14_PortEditItem(Fragment14PartyPanel *arg0) {
    s32 cursor = func_8160A920(&arg0->base);
    s32 slot = cursor;

    if (arg0->base.entries[slot].species == 0) {
        slot = func_8160A8DC(&arg0->base) - 1;
    }
    if (arg0->state != 0xD || slot < 0 || !func_8130CE30(&arg0->owner->detail)) { // (no grid: the rules allow no items)
        return 0;
    }
    arg0->portItemEdit = 1;
    arg0->portItemReturn = cursor;
    arg0->savedOrder[slot] = arg0->base.entries[slot].item;
    func_8160A928(&arg0->base, slot);
    arg0->state = 0x12;
    arg0->dirty = 1;
    return 1;
}

// B: takes the hovered Pokemon out (on the empty slot, the last one, as retail) and closes the gap.
static void Fragment14_PortRemoveHovered(Fragment14PartyPanel *arg0) {
    s32 last = func_8160A8DC(&arg0->base) - 1;
    s32 slot = func_8160A920(&arg0->base);
    s32 i;

    if (slot > last) {
        slot = last;
    }
    hu_rn_remove_slot(arg0->base.entries, last + 1, sizeof(arg0->base.entries[0]), slot);
    for (i = slot; i < last; i++) {
        arg0->base.flash[i] = 1;
    }
    memset(&arg0->base.entries[last], 0, sizeof(arg0->base.entries[last]));
    arg0->base.flash[last] = 1;
    func_8160A928(&arg0->base, slot);
    arg0->dirty = 1;
}

s32 func_81302BC0(Fragment14PartyPanel *arg0) {
    s32 var_v1;

    var_v1 = arg0->base.entries[func_8160A920(&arg0->base)].species == 0;
    if (var_v1 != 0) {
        var_v1 = arg0->state == 0xD;
        if (var_v1 != 0) {
            var_v1 = func_81302BB0(arg0) == 0;
        }
    }
    return var_v1;
}

s32 func_81302C40(Fragment14PartyPanel *arg0) {
    return arg0->state == 0 && arg0->unk_4DC4 >= 3;
}

s32 func_81302C64(Fragment14PartyPanel *arg0) {
    switch (arg0->state) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 11:
        case 15:
        case 16:
            return 0;
        case 8:
        case 9:
        case 10:
        case 12:
        case 13:
        case 14:
        case 17:
        case 18:
            return 1;
    }
    return 1;
}

// Whether the cursor's corners move (func_8160B3E0's arg11).
s32 func_81302CA4(Fragment14PartyPanel *arg0) {
    if (Fragment14_PortHoveredEntry(arg0) >= 0) { // PORT: also on a picked Pokemon (Z)
        // PORT: 2: in step with the list's cursor or the item grid's (the card's ITEM entry, or LZ's grid closing)
        return Fragment14_PortListCursorShown(&arg0->owner->list) || Fragment14_PortGridShown(&arg0->owner->grid)
                   ? 2
                   : 1;
    }
    return arg0->state == 0x11;
}

extern f32 (*D_8160BD08)(f32);

// Writes the panel rect of screen object arg0 to arg1 as (x, y, width, height), the four
// arguments func_81600A34 takes after its redraw flag.
//@src/fragments/11/fragment11_D7BC0.c
// func_81302E58 samples the rect twice, at +0x4DA4 = 0 and 16, and blends them with
// D_8160BD08, the progress-to-ratio curve this file shares; the scale-1 result
// (85, 91, 473, 143) is entry 3 of D_81312924 in the sibling file.
//@src/fragments/14/fragment14_1077C0.c


f32 func_81302CB4(Fragment14PartyPanel *arg0, s16 *arg1) {
    f32 scale = 1.0f;
    // One read of +0x4DA8 shared by the two compares and the two branches below; retail
    // keeps it in a single register. Its declaration also gives `limit` the 0x18 slot:
    // without it the spill lands at 0x1c.
    f32 v;
    f32 value;
    f32 limit;

    arg1[2] = 473;
    arg1[3] = 143;
    if (arg0->state == 0xF) {
        // State 15 slides the panel off the right edge and back in from the left: x is 85
        // at v = 0 and v = 1, and passes through 640 (then -473) as v crosses 0.5.
        v = arg0->unk_4DA8;
        if (v > 0.5f) {
            value = (v - 0.5f) * 2.0f;
        } else {
            value = (v - 0.5f) * -2.0f;
        }
        limit = v > 0.5f ? -473.0f : 640.0f;
        value = D_8160BD08(value);
        arg1[0] = (s16)((85.0f - limit) * value + limit);
        arg1[1] = 91;
        return 1.0f;
    } else {
        // The other states blend y from -143 to 91 and leave x at 85. These four
        // declarations are local to the else block: moving them to the top of the
        // function widens the frame from 0x28 to 0x30.
        s16 offset;
        s16 x0;
        s16 delta;
        s16 y0;

        offset = 0;
        x0 = 85;
        delta = 234;
        y0 = -143;
        if (arg0->unk_4DB0 != 0 && arg0->base.entries[0].species != 0) {
            if (arg0->state == 0 || arg0->state == 3) {
                scale = D_8160BD08(arg0->unk_4DA4 / 16);
            }
        }
        arg1[0] = (s16)(offset * scale + x0);
        arg1[1] = (s16)(delta * scale + y0);
    }
    return scale;
}
void func_81302E58(Fragment14PartyPanel *arg0, s32 arg1) {
    s16 sp30[4];
    s16 sp28[4];
    f32 sp24;

    sp24 = arg0->unk_4DA4;
    arg0->unk_4DA4 = 0.0f;
    func_81302CB4(arg0, sp30);
    arg0->unk_4DA4 = 16.0f;
    func_81302CB4(arg0, sp28);
    if (arg1 != 0) {
        func_81609A90(sp30, sp28);
    } else {
        func_81609A90(sp28, sp30);
    }
    arg0->unk_4DA4 = sp24;
}

/* mkdraft:func_81302EE4 begin */
extern s8 *HAL_Strcpy(s8 *arg0, s8 *arg1);
extern u8 *Icon_LoadForPokemon(u8 *arg0, s32 arg1, u8 *arg2);


void func_81302EE4(Fragment14PartyPanel *arg0, struct Fragment14State *arg1, const char *arg2, s32 arg3,
                   unk_D_8009DF70_60 *arg4, u8 *arg5) {
    s32 i;

    arg0->owner = arg1;
    func_8160A994(&arg0->base);
    func_8160B8A8(&arg0->base, func_813002D0(arg1), arg5);
    HAL_Strcpy((s8 *)arg0->base.name, (s8 *)arg2);
    arg0->base.trainerId = arg3;
    if (arg4 != NULL) {
        // Each entry takes the 0x58-byte party record, the id word after it, and the icon Icon_LoadForPokemon draws.
        for (i = 0; i < 6; i++) {
            PartyPanelEntry *entry = &arg0->base.entries[i];

            if (arg4[i].unk_00.unk_00[0] != 0) {
                memcpy(entry, &arg4[i].unk_00, sizeof(arg4[i].unk_00));
                memcpy(entry->id, arg4[i].unk_58, sizeof(entry->id));
                Port_ModRentals_Show(entry->flags & MOD_RENTAL_FLAG); // PORT
                Icon_LoadForPokemon(entry->icon, 0, (u8 *)entry);
                Port_ModRentals_Show(0);
            } else {
                entry->species = 0;
            }
        }
    }
    arg0->unk_4DB0 = 0;
    arg0->unk_4DBC = -1;
    arg0->portItemEdit = 0; // PORT
    if (func_81302C40(arg0) != 0) {
        arg0->state = 1;
        arg0->unk_4DA4 = 0.0f;
    } else {
        arg0->state = 4;
        arg0->unk_4DA4 = 16.0f;
    }
}
/* mkdraft:func_81302EE4 end */

/* mkdraft:func_8130302C begin */


void func_8130302C(Fragment14PartyPanel *arg0, void *arg1) {
    s16 rect[4];
    s32 x;
    f32 scale;
    s32 y;
    s16 inner[4];

    if ((arg0->owner->data->unk_940->unk_40 >> 31) != 0) {
        func_8160A8DC(&arg0->base);
    }
    func_81302CB4(arg0, rect);
    scale = arg0->unk_4DA4 / 16;
    if (func_81600DA8(arg1, arg0) != 0) {
        func_8160B3E0(&arg0->base, rect[0], rect[1], arg0->unk_4DBC,
            arg0->owner->data->unk_900[arg0->owner->slot],
            arg0->owner->slot, scale, arg0->owner->imageId, 0,
            (arg0->owner->data->unk_940->unk_40 >> 31),
            func_81302C64(arg0), func_81302CA4(arg0), 0,
            func_81302BB0(arg0) ? arg0->owner->emptyIcon : 0);
    }
    if (func_81302BC0(arg0) && func_81600DA8(arg1, (u8 *)arg0 + 1)) {
        func_8160B5BC(&arg0->base, inner);
        func_8160955C(inner[0] + (inner[2] / 2 + rect[0]),
            inner[1] + (inner[3] / 2 + rect[1]), arg0->base.cursor);
    }
}
/* mkdraft:func_8130302C end */
void func_813031D8(Fragment14PartyPanel *arg0) {
    s32 index;
    s32 flag;

    index = func_8160A920(&arg0->base);
    flag = func_81302BB0(arg0);
    arg0->dirty |= func_8160B9A0(&arg0->base, index, flag);
}

void func_81303228(Fragment14PartyPanel *arg0) {}

void func_81303230(Fragment14PartyPanel *arg0) {
    arg0->unk_4DC4 += 1;
}

void func_81303240(Fragment14PartyPanel *arg0) {}
void func_81303248(Fragment14PartyPanel *arg0) {
    s32 value = func_8160A920(&arg0->base);
    if (func_8130A708(&arg0->owner->list)) {
        s32 valid = func_81302BB0(arg0);
        arg0->portItemEdit = 0; // PORT
        if (Fragment14_PortHoveredEntry(arg0) < 0) { // PORT: better rental navigation keeps the hovered Pokemon
            func_8160B9A0(&arg0->base, value, valid);
        }
        arg0->state = 0xD;
        arg0->dirty = 1;
    }
}

void func_813032B0(Fragment14PartyPanel *arg0) {
    func_81303248(arg0);
}

extern f32 func_816092FC(void);
void func_813032D0(Fragment14PartyPanel *arg0) {
    f32 delta;
    f32 temp_fv1;

    delta = func_816092FC();
    arg0->unk_4DA4 =
        arg0->unk_4DA4 + delta;
    temp_fv1 = arg0->unk_4DA4;
    if (temp_fv1 <= 0.0f) {
        arg0->unk_4DA4 = 0.0f;
        return;
    }
    if (temp_fv1 >= 16.0f) {
        arg0->unk_4DA4 = 16.0f;
        if (func_8160A9CC(&arg0->base) != 0) { // PORT: the draft dropped the argument
            arg0->state = 4;
            return;
        }
        arg0->state = 0xC;
    }
}

f32 func_816092FC(void);
f32 func_816092FC(void);
void func_81303364(Fragment14PartyPanel *arg0) {
    f32 temp_fv1;

    arg0->unk_4DA4 = (f32) (arg0->unk_4DA4 - func_816092FC());
    temp_fv1 = arg0->unk_4DA4;
    if (temp_fv1 <= 0.0f) {
        arg0->unk_4DA4 = 0.0f;
        arg0->state = 0;
        arg0->unk_4DC4 = 0;
        return;
    }
    if (temp_fv1 >= 16.0f) {
        arg0->unk_4DA4 = 16.0f;
    }
}

void func_813033DC(Fragment14PartyPanel *arg0) {
    struct { u32 prefix; u8 buffer[8]; } local;
    s32 result;
    func_8160A920(&arg0->base);
    result = func_8130F578(&arg0->owner->detail, (s32 *)local.buffer);
    if (result == 1) {
        func_8130A708(&arg0->owner->list);
        arg0->dirty = 1;
        arg0->state = 0xD;
    } else if ((s16)result == 2) {
        arg0->state = 0x11;
        arg0->unk_4DA4 = 16.0f;
    }
}

void func_8130345C(Fragment14PartyPanel *arg0) {
    s32 temp_v0;

    temp_v0 = func_81311C70(&arg0->owner->menu, D_81311D60, arg0->base.controller, -1);
    if (temp_v0 != -1) {
        if (temp_v0 == 1) {
            arg0->state = 0xF;
            arg0->unk_4DB8 = 0;
            arg0->unk_4DA8 = 0.0f;
        }
    } else {
        func_8130A570(&arg0->owner->list, arg0->unk_4DB4);
        arg0->state = 3;
        func_81302E58(arg0, 0);
    }
}
extern f32 func_816092FC(void);
void func_813034E8(Fragment14PartyPanel *arg0) {
    f32 delta;
    f32 temp_fv1;

    delta = func_816092FC();
    delta = delta / 16;
    arg0->unk_4DA8 = arg0->unk_4DA8 + delta;
    temp_fv1 = arg0->unk_4DA8;
    if (temp_fv1 >= 1.0f) {
        arg0->state = 0xC;
        return;
    }
    if ((temp_fv1 >= 0.5f) && (arg0->unk_4DB8 == 0)) {
        arg0->unk_4DBC = arg0->unk_4DBC + 1;
        func_8160A94C(&arg0->base);
        func_8160A928(&arg0->base, 0);
        arg0->unk_4DB8 = 1;
    }
}


Frag14Record *func_813035A0(Fragment14PartyPanel *arg0) {
    s32 idx;

    idx = 0;
    if ((s8)arg0->owner->data->unk_944 < 0) {
        idx = 2;
    }
    if (func_81302BB0(arg0) != 0) {
        idx = 1;
    }
    // Three boxes per set: the second set when bit 26 of the rules flags is clear.
    return &D_81311E5C[(((arg0->owner->data->unk_940->unk_40 << 5) >> 0x1F) == 0) * 3 + idx];
}
// arg1 is unused, but retail homes it, so the function takes it.
void func_81303648(Fragment14PartyPanel *arg0, void *arg1) {
    s32 count;

    switch (func_81311C70(&arg0->owner->menu, func_813035A0(arg0), arg0->base.controller, -1)) {
        case -1:
            count = func_8160A8DC(&arg0->base);
            if (count >= 6) {
                count -= 1;
            }
            func_8160A928(&arg0->base, count);
            arg0->state = 12;
            arg0->dirty = 1;
            break;
        case 1:
            func_8130A570(&arg0->owner->list, arg0->unk_4DB4);
            arg0->state = 3;
            func_81302E58(arg0, 0);
            return;
        case 2:
        case 3:
            arg0->state = 16;
            break;
        case 4:
            func_8160A928(&arg0->base, 0);
            arg0->state = 17;
            break;
        case 6:
            for (count = 0; count < 6; count++) {
                arg0->savedOrder[count] = arg0->base.entries[count].item;
                arg0->base.entries[count].item = 0;
            }
            func_8160A928(&arg0->base, 0);
            arg0->state = 18;
            arg0->dirty = 1;
            break;
        case 5:
            func_8160A94C(&arg0->base);
            func_8160A928(&arg0->base, 0);
            arg0->state = 12;
            arg0->dirty = 1;
            break;
    }
}

void func_813037F0(Fragment14PartyPanel *arg0) {
    s32 index;
    s32 flags[8];
    s16 position[4];
    s32 mode;

    index = func_8160A920(&arg0->base);
    func_813049AC(arg0, position);
    func_81304788(arg0, flags, index);
    func_81306C18((u8 *)&arg0->owner->grid, arg0->savedOrder[index], (unk_D_8130EB04 *)flags, 1);
    if (func_81302BB0(arg0) != 0) {
        mode = 152;
    } else {
        mode = 146;
    }
    func_8130EB04(&arg0->owner->detail, arg0->base.controller, &arg0->base.entries[index],
        3, (unk_D_8130EB04 *)flags, (unk_func_8130D45C *)position, (unk_func_8130D45C *)position, mode);
    arg0->state = 10;
}

// PORT: Fragment14_BeginGridClose is declared in fragment14.h
void func_813038D0(Fragment14PartyPanel *arg0) {
    s32 order;
    s32 index;

    order = func_81306B0C((u8 *)&arg0->owner->grid);
    index = func_8160A920(&arg0->base);
    if (order == -1) {
        return;
    }
    if (arg0->portItemEdit) { // PORT: LZ edits this one item (better rental navigation), then back to the list
        if (order >= 0) {
            arg0->base.entries[index].item = order;
        }
        Audio_PlayCue(order >= 0 ? 2 : 3);
        func_8130F5AC(&arg0->owner->detail);
        Fragment14_BeginGridClose((u8 *)&arg0->owner->grid);
        func_8160A928(&arg0->base, arg0->portItemReturn);
        arg0->state = 0xC;
        arg0->dirty = 1;
        return;
    }
    if (order >= 0) {
        arg0->base.entries[index].item = order;
        Audio_PlayCue(2);
        index++;
        if (index >= 6 || arg0->base.entries[index].species == 0) {
            arg0->state = 4;
            func_8130F5AC(&arg0->owner->detail);
            Fragment14_BeginGridClose((u8 *)&arg0->owner->grid);
            return;
        }
    } else {
        arg0->base.entries[index].item = 0;
        Audio_PlayCue(3);
        index--;
        if (index < 0) {
            arg0->state = 4;
            func_8130F5AC(&arg0->owner->detail);
            Fragment14_BeginGridClose((u8 *)&arg0->owner->grid);
            for (index = 0; index < 6; index++) {
                arg0->base.entries[index].item = arg0->savedOrder[index];
            }
            return;
        }
    }
    func_8160A928(&arg0->base, index);
    arg0->state = 18;
}
s32 func_81303A38(Fragment14PartyPanel *arg0) {
    void *entry;

    entry = arg0->owner->data->unk_940;
    if (entry == NULL || Fragment14_PortAnyParty(arg0)) { // PORT: the cheat: no level-sum limit
        return 0;
    }
    return arg0->owner->data->unk_940->levelSumLimit < func_8160A9F0(&arg0->base); // PORT: the draft dropped the argument
}

// PORT: D_800CE060 is declared in a header
void func_81303A88(Fragment14PartyPanel *arg0) {
    s32 last;
    ControllerState *input = &D_800CE060[arg0->base.controller];
    u16 held = input->buttonsRepeat;

    func_81311B98(&arg0->owner->menu, D_81311D84, -1, -1);
    if (arg0->base.previousCursor != arg0->base.cursor) {
        return;
    }
    if (input->buttonsRepeat & 0x8000) {
        if (arg0->base.entries[func_8160A920(&arg0->base)].species == 0) {
            return;
        }
        Audio_PlayCue(2);
        func_81311C18(&arg0->owner->menu);
        arg0->state = 9;
    } else if (held & 0x4000) {
        if (func_81303A38(arg0)) {
            last = func_8160A8DC(&arg0->base) - 1;
            if (last < 0) {
                last = 0;
            }
            arg0->base.cursor = last;
            Audio_PlayCue(3);
            arg0->state = 12;
            func_81311C18(&arg0->owner->menu);
        } else {
            Audio_PlayCue(3);
            arg0->state = 4;
            func_81311C18(&arg0->owner->menu);
        }
    } else {
        func_8160B6E4(&arg0->base);
    }
}

void func_81303BF4(Fragment14PartyPanel *arg0) {
    Frag14Record *table;
    table = &D_81311DA8[func_81302BB0(arg0)];
    if (func_81311C70(&arg0->owner->menu, (s32 *)table, arg0->base.controller, -1) != 0) {
        if ((func_81302BB0(arg0) != 0) && (func_81302290(arg0->owner) < 10)) {
            arg0->state = 0xB;
            return;
        }
        func_8130A570(&arg0->owner->list, 0);
        arg0->state = 3;
        func_81302E58(arg0, 0);
    }
}

void func_81303CA0(Fragment14PartyPanel *arg0) {
    func_81311C18(&arg0->owner->menu);
    if (arg0->owner->menu.status == 0 && func_813022F4(arg0->owner, &arg0->base) != 0) {
        arg0->state = 5;
        return;
    }
    arg0->state = 6;
}

void func_81303D04(Fragment14PartyPanel *arg0) {
    if (func_81311C70(&arg0->owner->menu, D_81311DF0, arg0->base.controller, -1) != 0) {
        func_81311C18(&arg0->owner->menu);
        arg0->state = 4;
    }
}

void func_81303D60(Fragment14PartyPanel *arg0) {
    s32 index;
    s32 flags[8];
    s16 position[4];
    s32 mode;

    func_813049AC(arg0, position);
    index = func_8160A920(&arg0->base);
    func_81304788(arg0, flags, index);
    if (func_81302BB0(arg0) != 0) {
        mode = 150;
    } else {
        mode = 146;
    }
    func_8130EB04(&arg0->owner->detail, arg0->base.controller, &arg0->base.entries[index],
        1, (unk_D_8130EB04 *)flags, (unk_func_8130D45C *)position, (unk_func_8130D45C *)position, mode);
    arg0->state = 14;
}

void func_81303E20(Fragment14PartyPanel *arg0) {
    s32 temp_v0_2;

    temp_v0_2 = func_81311C70(&arg0->owner->menu, D_81311E14, arg0->base.controller,
                              arg0->owner->data->unk_940->levelSumLimit);
    if (temp_v0_2 != 0) {
        if (temp_v0_2 == 0) {
            func_8160A928(&arg0->base, 5);
            arg0->state = 0xC;
            return;
        }
        func_8160A928(&arg0->base, 0);
        arg0->state = 0x11;
    }
}

void func_81303EA8(Fragment14PartyPanel *arg0) {
    func_81311C18(&arg0->owner->menu);
    if (func_81303A38(arg0) != 0) {
        arg0->state = 7;
        return;
    }
    arg0->state = 4;
}
void func_81303EF4(Fragment14PartyPanel *arg0, void *arg1) {
    s32 result = 0;
    s16 rect[4];
    s16 inner[4];

    switch (arg0->state) {
        case 11:
            func_8130345C(arg0);
            break;
        case 0:
            func_81303230(arg0);
            break;
        case 1:
            func_81303228(arg0);
            break;
        case 13:
            func_81303240(arg0);
            result = 1;
            break;
        case 12:
            func_813032B0(arg0);
            result = 1;
            break;
        case 2:
            func_813032D0(arg0);
            result = 1;
            break;
        case 3:
            func_81303364(arg0);
            result = 1;
            break;
        case 14:
            func_813033DC(arg0);
            break;
        case 4:
            func_81303648(arg0, arg1);
            break;
        case 17:
            func_81303A88(arg0);
            result = 1;
            break;
        case 5:
            func_81303BF4(arg0);
            break;
        case 6:
            func_81303D04(arg0);
            break;
        case 9:
            func_81303D60(arg0);
            break;
        case 18:
            func_813037F0(arg0);
            result = 1;
            break;
        case 10:
            func_813038D0(arg0);
            result = 1;
            break;
        case 7:
            func_81303E20(arg0);
            break;
        case 8:
            func_81303EA8(arg0);
            break;
        case 15:
            func_813034E8(arg0);
            result = 1;
            break;
        case 16:
            func_81303CA0(arg0);
            result = 1;
            break;
    }
    result |= func_8160B828(&arg0->base);
    result |= func_8160A50C(&arg0->base);
    if (func_81602AEC(arg0->base.color, (u8 *)func_81602D70(arg0->owner->slot))) {
        result = 1;
    }
    if (!result && arg0->dirty != 0) {
        arg0->dirty = 0;
        result = 1;
    }
    func_81302CB4(arg0, rect);
    func_81600A34(arg1, arg0, result, rect[0], rect[1], rect[2], rect[3]);
    if (func_81302BC0(arg0)) {
        func_8160B5BC(&arg0->base, inner);
        inner[0] += rect[0];
        inner[1] += rect[1];
        func_81600A34(arg1, (u8 *)arg0 + 1, 1, inner[0], inner[1], inner[2], inner[3]);
    }
}
s32 func_81304178(Fragment14PartyPanel *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 value;
    value = func_8160A8DC(&arg0->base);
    arg0->unk_4DB0 = arg2;
    arg0->unk_4DB4 = arg3;
    arg0->unk_4DBC = arg1;
    arg0->state = 2;
    arg0->unk_4DA4 = 0.0f;
    func_81302E58(arg0, 1);
    func_8160A928(&arg0->base, value < 5 ? value : 5);
    return 1;
}

s32 func_81304208(Fragment14PartyPanel *arg0) {
    if (arg0->state != 0xD) {
        return 0;
    }
    arg0->state = 3;
    func_81302E58(arg0, 0);
    return 1;
}

s32 func_81304248(Fragment14PartyPanel *arg0) {
    s32 var_s0;

    var_s0 = 0;
    if (arg0->state != 0xD) {
        return 0;
    }
    do {
        func_8160B9A0(&arg0->base, var_s0, func_81302BB0(arg0));
        var_s0 += 1;
    } while (var_s0 != 6);
    func_8130A5D0(&arg0->owner->list);
    func_8160A928(&arg0->base, 0);
    arg0->state = 0xCU;
    arg0->dirty = 1;
    return 1;
}
s32 func_813042E4(Fragment14PartyPanel *arg0) {

    func_8160A920(&arg0->base);
    if (arg0->state != 13) {
        return 0;
    }
    if (func_8160A8DC(&arg0->base) == 0) {
        return 0;
    }
    if ((arg0->owner->data->unk_940->unk_40 >> 31) == 0) {
        // PORT: better rental navigation: with enough Pokemon for a battle, Start goes on as a full party does
        if (!Port_Enh_RentalNavigationEnabled()) {
            return 0;
        }
        if (func_8160A8DC(&arg0->base) < 3) { // (every rule set without unk_40's top bit, Anything Goes's, brings three)
            return 0;
        }
        if (func_81303A38(arg0) != 0) {
            func_81311C18(&arg0->owner->menu);
            arg0->state = 7;
            return 1;
        }
    }
    func_81311C18(&arg0->owner->menu);
    arg0->state = 4;
    return 1;
}

/* mkdraft:func_8130437C begin */

s32 func_8130437C(Fragment14PartyPanel *arg0) {
    s32 sp24;

    sp24 = func_8160A920(&arg0->base);
    if (arg0->state == 0xD) {
        if (func_8160A8DC(&arg0->base) == 0) {
            arg0->state = 3;
            return -1;
        }
        if (Port_Enh_RentalNavigationEnabled()) { // PORT
            Fragment14_PortRemoveHovered(arg0);
            arg0->state = 0xC;
            return 1;
        }
        if (arg0->base.entries[sp24].species == 0) {
            func_8160A928(&arg0->base, sp24 - 1);
            func_813031D8(arg0);
            arg0->state = 0xC;
        } else {
            arg0->state = 0x11;
        }
        return 1;
    }
    return 0;
}
/* mkdraft:func_8130437C end */
s32 func_81304444(Fragment14PartyPanel *arg0, PartyPanelEntry *arg1, s32 arg2) {
    s32 sp24;
    s32 var_a2;
    s32 replacing = Fragment14_PortHoveredEntry(arg0) >= 0; // PORT: better rental navigation

    sp24 = func_8160A920(&arg0->base);
    if (arg0->state != 0xD) {
        return 0;
    }
    arg0->dirty = 1;
    func_8160B8E0(&arg0->base, arg1, sp24, 0);
    arg0->base.entries[sp24].item = (s8)arg2;
    if (replacing && func_8160A9CC(&arg0->base) != 0) {
        func_8160A928(&arg0->base, sp24); // PORT: a full party being edited stays in the list (Start goes on)
        arg0->state = 0xC;
    } else if (func_8160A9CC(&arg0->base) != 0) {
        func_81311C18(&arg0->owner->menu);
        if (func_81303A38(arg0) != 0) {
            arg0->state = 7;
        } else {
            arg0->state = 4;
        }
    } else {
        do {
            sp24 = (sp24 + 1) % 6;
        } while (arg0->base.entries[sp24].species != 0);
        func_8160A928(&arg0->base, sp24);
        arg0->state = 0xC;
    }
    return 1;
}

/* mkdraft:func_8130456C begin */


s32 func_8130456C(Fragment14PartyPanel *arg0, PartyPanelEntry *arg1) {
    s32 i;
    PartyPanelEntry *entry;
    s32 hovered = Fragment14_PortHoveredEntry(arg0); // PORT: the Pokemon a pick would replace only blocks itself

    if (arg1->species == 0) {
        return 0;
    }
    if (Fragment14_PortAnyParty(arg0)) { // PORT: the cheat: any species and level, and the same Pokemon again
        Port_ModRentals_Show(arg1->flags & MOD_RENTAL_FLAG);
        i = func_8007126C(NULL, arg1->species - 1, arg1->level);
        Port_ModRentals_Show(0);
        return i != 0 && !(arg0->owner->active == 4 && (arg1->flags & MOD_RENTAL_FLAG)); // (as below: not on a team to register)
    }
    Port_ModRentals_Show(arg1->flags & MOD_RENTAL_FLAG); // PORT
    i = func_8007126C(arg0->owner->data->unk_940, arg1->species - 1, arg1->level);
    Port_ModRentals_Show(0);
    if (i == 0) {
        return 0;
    }
    if (arg0->owner->active == 4 && (arg1->flags & MOD_RENTAL_FLAG)) {
        return 0; // PORT: a team to register: the save has no place for a cup's Pokémon (mod_rentals.h)
    }
    for (i = 0; i < 6; i++) {
        entry = &arg0->base.entries[i];
        if (entry->species != 0) {
            if (i == hovered || Rules_AllowsDuplicateSpecies(arg0->owner->data->unk_940) != 0) { // PORT: hovered
                if (PARTY_PANEL_ENTRY_ID(arg1) == PARTY_PANEL_ENTRY_ID(entry)) {
                    return 0;
                }
            } else if (arg1->species == entry->species &&
                       ((arg1->flags ^ entry->flags) & MOD_RENTAL_FLAG) == 0) { // PORT: a cup's has numbers of its own
                return 0;
            }
        }
    }
    return 1;
}
/* mkdraft:func_8130456C end */

s32 func_81304678(Fragment14PartyPanel *arg0, PartyPanelEntry *arg1) {
    s32 i;

    if (arg1->species == 0 || Fragment14_PortAnyParty(arg0)) { // PORT: the cheat: a picked Pokemon stays in the list
        return 0;
    }
    for (i = 0; i < 6; i++) {
        if (arg0->base.entries[i].species != 0 && PARTY_PANEL_ENTRY_ID(arg1) == PARTY_PANEL_ENTRY_ID(&arg0->base.entries[i])) {
            return 1;
        }
    }
    return 0;
}
extern void func_816019C0(s32 *arg0, s32 arg1, s32 arg2);// PORT: as defined in game/src/fragments/menu_widget_library/fragment11_D9520.c

void func_81304788(Fragment14PartyPanel *arg0, s32 *arg1, s32 arg2) {
    s32 i;
    PartyPanelEntry *record;

    func_81601A38(arg1, 0);
    if (Rules_AllowsDuplicateItems(arg0->owner->data->unk_940) != 0) {
        return;
    }
    if (arg2 >= 0 && arg2 < 6) {
        record = &arg0->base.entries[arg2];
        if (record->species != 0) {
            func_81601D24(arg1, (record->flags & MOD_RENTAL_FLAG) ? 0 : record->species); // PORT
        }
    }
    for (i = 0; i != 6; i++) {
        record = &arg0->base.entries[i];
        if (record->species != 0 && record->item != 0 && i != arg2) {
            func_816019C0(arg1, record->item, 1);
        }
    }
}

s32 func_81304884(Fragment14PartyPanel *arg0, s32 arg1) {
    s32 i;

    if (Rules_AllowsDuplicateItems(arg0->owner->data->unk_940) != 0) {
        return 0;
    }
    for (i = 0; i < 6; i++) {
        if (arg0->base.entries[i].species != 0 && arg0->base.entries[i].item == arg1) {
            return 1;
        }
    }
    return 0;
}
void func_813049AC(Fragment14PartyPanel *arg0, s16 *arg1) {
    s16 *output = arg1;
    s16 temp[4]; // PORT: func_81302CB4 writes a whole rectangle (retail declares two s16s)

    func_81302CB4(arg0, temp);
    func_8160B5BC(&arg0->base, output);
    output[0] += temp[0];
    output[1] += temp[1];
}


s32 func_81304A08(Fragment14PartyPanel *arg0, unk_D_8009DF70_58 *out) {
    s32 count;
    s32 i;

    if (func_81302C40(arg0) == 0) {
        return 0;
    }
    count = func_8160A8DC(&arg0->base);
    for (i = 0; i < count; i++) {
        memcpy(&out[i], &arg0->base.entries[i], sizeof(out[i]));
    }
    return count;
}

s32 func_81304AD0(Fragment14PartyPanel *arg0) {
    s32 i;

    if (func_81302C40(arg0) != 0) {
        for (i = 0; i < 6; i++) {
            if (arg0->base.entries[i].species > 0) {
                return 1;
            }
        }
        return -1;
    }
    return 0;
}
