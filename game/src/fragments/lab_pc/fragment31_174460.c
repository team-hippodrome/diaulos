#include "global.h"
#include "fragment31.h"
#include "641E0.h"
#include "C180.h"
#include "fragment30_globals.h"
extern void _bzero(void *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void func_88203A58(u8*);



extern s16 func_88A00248(void *pool, BoxGroup **groups, Box **boxes, BoxEntry58 **records, u8 n, u8 port);
extern void _bcopy(void *, void *, s32);

// PORT: D_88A01C38 is declared in fragment30_globals.h

void func_882011E0(void *arg0) {
    u32 i;

    D_882345F0 = func_88A00248(arg0, &D_88A01C30, &D_88A01C34, &D_88A01C38, 3, D_88006868);
    _bcopy(D_88A01C40, D_882345F8, 30);
    _bzero(D_88234618, 6);
    for (i = 0; i < D_88A01C34[0].count; i++) {
        if (func_80063754(D_88A01C38[i].data[1]) != 0) {
            D_88234618[i] = 1;
        }
    }
}
s8 func_882012E4(void *arg0) {
    Box *box = ((BoxEntry58 *)arg0)->box; // PORT: named pointers (record->box, box->entries)
    BoxEntry58 **entry = box->entries;
    s32 index = 0;
    u32 count = box->count;
    s32 result = -1;
    if (count != 0) {
loop:
        if (*entry == arg0) {
            return index;
        }
        index++;
        entry++;
        if (index < count) {
            goto loop;
        }
    }
    return result;
}

s8 func_88201330(void *arg0) {
    BoxGroup *group = ((Box *)arg0)->group; // PORT: named pointers (box->group, group->boxes)
    Box **entry = group->boxes;
    s32 index = 0;
    u32 count = group->count2;
    s32 result = -1;
    if (count != 0) {
loop:
        if (*entry == arg0) {
            return index;
        }
        index++;
        entry++;
        if (index < count) {
            goto loop;
        }
    }
    return result;
}



void *func_8820137C(void *arg0) {
    u8 type = ((BoxEntry58 *)arg0)->box->group->index; // PORT: named pointers
    s8 index;

    switch (type) {
        case 0:
            index = func_882012E4(arg0);
            break;
        case 2:
            index = ((u8 *)arg0)[39] - 1;
            break;
        default:
            return D_88234664;
    }
    return (u8 *)D_88234630[type].entries + index * 118;
}


// 0x76-byte Lab PC storage entry


void func_88201420(void *arg0, s32 arg1) { // PORT: arg0 is a record pointer (was s32)
    u8 *state;
    s32 value;
    s32 i;
    u8 *list0;
    void **list;
    u8 *dest;

    state = (u8 *)((BoxEntry58 *)arg0)->box; // PORT: named pointer
    if (arg1 != 0 && func_80063754(*((u8 *)arg0 + 9)) != 0) {
        func_88203A58(func_8820137C((void *)arg0));
    }
    state[0x15] = state[0x15] - 1;
    *(s32 *)(state + 0xC) = 1;
    value = func_882012E4((void *)arg0);
    // The bound must go through a pointer local. Inlining list0[0] back into the
    // for condition makes IDO reuse one address register for the preheader and
    // the latch load (diff 235); through list0 it rematerialises the address in
    // the preheader like the retail object.
    list0 = (u8 *)D_88234630;
    if (((Box *)state)->group->index == 0) { // PORT: named pointer
        // Keep this if/else on one line: splitting it changes IDO's scheduling of
        // the copy loop (diff 295).
        if (value == -1) { dest = state[0x15] * 118 + (u8 *)D_88234630[0].entries; } else { i = value; dest = value * 118 + (u8 *)D_88234630[0].entries; for (; i < (list0[0] - 1); i++) { *(unk_88201420_rec *)dest = *((unk_88201420_rec *)dest + 1); dest += 118; } }
        _bzero(dest, 0x76);
        D_88234630[0].changed = 1; // PORT: was D_88234638
    }
    if (value != -1) {
        i = value;
        list = (void **)((Box *)state)->entries; // PORT: named pointer
        list += value;
        for (; i < state[0x15]; i++) {
            list[0] = list[1];
            ((s8 *)list[0])[4]--;
            list++;
        }
    }
}

void func_88201608(void *arg0) {
    func_88201420(arg0, 1);
}

s32 func_88204050();
extern void func_88203BE4(void *, void *, s8);
extern void *func_8820137C(void *);


void func_88201628(u8 *arg0, u8 *arg1)
{
    struct
    {
        u8 unk_00;  // FAKE: occupies 0x24; without it the 3-byte struct lands at 0x24-0x26 instead of 0x25-0x27 (diff score 9).
        s8 slot;  // battle slot number: written to arg1[0x27], returned by both arm calls, read signed at 0x25 for the final call.
        u8 types[2];  // [0] destination list type from arg1, [1] source list type from arg0; each is byte +8 of *(*arg).
    } ts;
    u8 *entry;
    ts.types[1] = ((BoxEntry58 *)arg0)->box->group->index; // PORT: named pointers
    ts.types[0] = ((BoxEntry58 *)arg1)->box->group->index;
    entry = func_8820137C(arg0);
    if (ts.types[0] == 2)
    {
        if (ts.types[1] == 2)
        {
            arg1[0x27] = arg0[0x27];
            arg0[0x27] = 0;
            return;
        }
        ts.slot = (s8)func_88204050();
        if ((!ts.types) && (!ts.types))  // FAKE: always false (an array decays to a non-null pointer); the reference fixes the epilogue temporaries to t8/t0/t9/t2/t1 (diff score 110 without it).
        {
        }
        arg1[0x27] = ts.slot + 1;
    }
    else
    {
        ts.slot = func_882012E4(arg1);
        arg1[0x27] = 0;
    } arg0[0x27] = 0;
    if (entry == D_88234664)
    {
        ((u8 *)entry)[0x75] = arg0[9];
    }
    func_88203BE4(entry, &D_88234630[ts.types[0]], ts.slot);
}

/* mkdraft:func_8820172C begin */
extern void func_88203BE4(void *, void *, s8);
extern void *func_8820137C(void *arg0);


void func_8820172C(u8 *arg0, u8 **arg1, s8 arg2) {
    struct {
        u8 unk_00[2]; // FAKE: unused stack slot; puts types at 0x1E/0x1F; diff score 12 without it.
        u8 types[2];  // [0] destination list type from *arg1; [1] source list type from **(void ***)arg0
    } ts;
    u8 *entry;
    s8 slot;

    ts.types[1] = ((BoxEntry58 *)arg0)->box->group->index; // PORT: named pointers
    ts.types[0] = ((Box *)arg1)->group->index; // PORT: the N64 read the group pointer at word 0 of the box; host boxes name it
    entry = func_8820137C(arg0);
    if (ts.types[0] == 2) {
        if (ts.types[1] == 2) {
            return;
        }
        slot = func_88204050();
        arg0[39] = slot + 1;
    } else {
        slot = arg2;
        arg0[39] = 0;
    }
    if (entry == D_88234664) {
        entry[0x75] = arg0[9];
    }
    func_88203BE4(entry, &D_88234630[ts.types[0]], slot);
}
/* mkdraft:func_8820172C end */


// 0x76-byte Lab PC storage entry; the shift loop copies whole entries and
// func_88203ED8 assigns the same-sized record into a storage list.
//@src/fragments/31/fragment31_1768F0.c

// 12-byte storage-list header (count, capacity, record pointer, dirty flag).
// List 0 is D_88234630; func_88200DCC walks all four lists through this layout.
//@src/fragments/31/fragment31_1736F0.c

// Moves slot arg0 to index arg2 of the list owned by slot arg1. When arg1 is a
// newly created slot, the D_88234630 list shifts its entries up by one from
// capacity-1, frees the vacated entry at arg2, and marks the list dirty. The
// tail loop then walks the list from arg2, carrying the displaced entry forward
// until the new count is reached.


void func_882017F8(u8 *arg0, u8 *arg1, s8 arg2) {
    unk_88201420_rec *p;
    void **list;
    void *cur;
    void *saved;
    s32 i;

    cur = arg0;
    // PORT: named pointers (record->box->group, box->group)
    if (((((BoxEntry58 *)arg0)->box->group->index == 2) && (((Box *)arg1)->group->index != 2)) ||
        ((((BoxEntry58 *)arg0)->box->group->index != 2) && (((Box *)arg1)->group->index == 2))) {
        if (((arg0[38] & 1) != 0) == 0) {
            arg0[36] = 70;
        }
    }
    if (((Box *)arg1)->group->index == 0) {
        i = ((LabPCStorageList *)D_88234630)->capacity - 1;
        p = (unk_88201420_rec *)((LabPCStorageList *)D_88234630)->entries + i;
        for (; i > arg2; i--) {
            *p = *(p - 1);
            p--;
        }
        _bzero(p, 0x76);
        ((LabPCStorageList *)D_88234630)->changed = 1;
    }
    if (func_80063754(arg0[9]) != 0) {
        func_8820172C(arg0, arg1, arg2);
    }
    arg1[0x15] = arg1[0x15] + 1;
    *(s32 *)(arg1 + 0xC) = 1;
    list = (void **)((Box *)arg1)->entries; // PORT: named pointer
    list += arg2;
    for (; arg2 < arg1[0x15]; arg2++, list++) {
        if (arg2 != arg1[0x15] - 1) {
            saved = *list;
        }
        *list = cur;
        if (arg2 != arg1[0x15] - 1) {
            cur = saved;
        }
        ((u8 *)*list)[4] = arg2;
    }
    func_88201420(arg0, 0);
    ((BoxEntry58 *)arg0)->box = (Box *)arg1; // PORT: named pointer
}

extern void * func_8820137C(void *arg0);
void func_88201A74(u8 *a, u8 *b) {
    u8 **listA;
    u8 **listB;
    u8 slotA;
    u8 slotB;
    void *first;

    listA = (u8 **)((BoxEntry58 *)a)->box; // PORT: named pointers (record->box->group->index)
    listB = (u8 **)((BoxEntry58 *)b)->box;
    slotA = ((Box *)listA)->group->index;
    slotB = ((Box *)listB)->group->index;

    if (func_80063754(a[9]) && func_80063754(b[9])) {
        first = func_8820137C(a);
        func_88200320(first, func_8820137C(b));
        D_88234630[slotB].changed = 1;
        D_88234630[slotA].changed = 1;
    } else if (func_80063754(a[9])) {
        func_88201628(a, b);
    } else if (func_80063754(b[9])) {
        func_88201628(b, a);
    }
}

/* mkdraft:func_88201B74 begin */


void func_88201B74(void *arg0, void *arg1) {
    u8 **listA;
    u8 **listB;
    u8 slotA;
    u8 slotB;

    listA = (u8 **)((BoxEntry58 *)arg0)->box; // PORT: named pointers (record->box->group->index)
    listB = (u8 **)((BoxEntry58 *)arg1)->box;
    slotA = ((Box *)listA)->group->index;
    slotB = ((Box *)listB)->group->index;

    if (func_80063754(((u8 *)arg0)[9]) && func_80063754(((u8 *)arg1)[9])) {
        if (slotA == 2 && slotB == 2) {
            return;
        }
        func_88200320(func_8820137C(arg0), func_8820137C(arg1));

        D_88234630[slotB].changed = 1; // PORT: was a (u32)slotB * 12 + 8 byte offset
        D_88234630[slotA].changed = 1; // PORT: was a (u32)slotA * 12 + 8 byte offset
        if ((slotA == 2 && slotB == 0) || (slotA == 0 && slotB == 2)) {
            func_882002F8((u8 *)arg0 + 0x27, (u8 *)arg1 + 0x27);
        }
    } else if (func_80063754(((u8 *)arg0)[9])) {
        func_8820172C(arg0, listB, (s8)(s32)func_882012E4(arg1));
    } else if (func_80063754(((u8 *)arg1)[9])) {
        func_8820172C(arg1, listA, (s8)(s32)func_882012E4(arg0));
    }
}
/* mkdraft:func_88201B74 end */

void func_88201CF4(u8 *arg0, u8 *arg1) {
    u8 *owner_a;
    u8 *owner_b;
    void **entry_a;
    void **entry_b;
    s8 index;
    void *owner;

    owner_a = (u8 *)((BoxEntry58 *)arg0)->box; // PORT: named pointers
    owner_b = (u8 *)((BoxEntry58 *)arg1)->box;
    if ((((Box *)owner_a)->group->index == 2 && ((Box *)owner_b)->group->index != 2) ||
        (((Box *)owner_a)->group->index != 2 && ((Box *)owner_b)->group->index == 2)) {
        if (((arg0[38] & 1) != 0) == 0) {
            arg0[36] = 70;
        }
        if (((arg1[38] & 1) != 0) == 0) {
            arg1[36] = 70;
        }
    }
    *(s32 *)(owner_a + 12) = *(s32 *)(owner_b + 12) = 1;
    func_88201B74(arg0, arg1);
    entry_a = (void **)(((Box *)owner_a)->entries + func_882012E4(arg0)); // PORT: named pointers, pointer-sized slots
    entry_b = (void **)(((Box *)owner_b)->entries + func_882012E4(arg1));
    index = *(s8 *)(arg0 + 4);
    arg0[4] = *(s8 *)(arg1 + 4);
    arg1[4] = index;
    owner = ((BoxEntry58 *)arg0)->box; // PORT: named pointers
    ((BoxEntry58 *)arg0)->box = ((BoxEntry58 *)arg1)->box;
    ((BoxEntry58 *)arg1)->box = owner;
    func_8820030C(entry_a, entry_b);
}

void func_88201E28(void *arg0, void *arg1) {
    void **var_v1;
    void **var_a3;
    u8 var_a0;
    void *var_t0;
    void *var_t1;

    *(s32 *)((u8 *)arg0 + 12) = *(s32 *)((u8 *)arg1 + 12) = 1;
    var_v1 = (void **)((Box *)arg0)->group->boxes; // PORT: named pointers
    var_v1 += func_88201330(arg0);
    var_a3 = (void **)((Box *)arg1)->group->boxes;
    var_a3 += func_88201330(arg1);
    var_a0 = ((u8 *)arg0)[4];
    ((u8 *)arg0)[4] = ((u8 *)arg1)[4];
    ((u8 *)arg1)[4] = var_a0;
    var_t0 = ((Box *)arg0)->group; // PORT: named pointers
    ((Box *)arg0)->group = ((Box *)arg1)->group;
    ((Box *)arg1)->group = var_t0;
    var_t1 = *var_v1;
    *var_v1 = *var_a3;
    *var_a3 = var_t1;
}

void *func_88201ED0(u8 arg0, u8 arg1) {
    void **entries = (void **)D_88A01C30[arg0].boxes; // PORT: named pointer (group->boxes)
    return entries[arg1];
}

s32 func_88201F0C(void) {
    BoxEntry58 **entry = D_88A01C34[0].entries; // PORT: typed party box (was a local struct with a 4-byte pointer slot)
    u32 i;

    if (D_88A01C34[0].count == 0) {
        return 1;
    }
    for (i = 0; i < D_88A01C34[0].count; i++, entry++) {
        if (!(((u8 *)*entry)[0x26] & 1) && *(u16 *)((u8 *)*entry + 0x2E) != 0) {
            return 0;
        }
    }
    return 1;
}


s32 func_88201F7C(void *arg0) {
    s32 result = 1;
    if (D_882345D4 == 0) {
        if (*(u16 *)((u8 *)arg0 + 6) != *(u16 *)&D_8800686A ||
            HAL_Strcmp(D_8800686D, (s8 *)((u8 *)arg0 + 0x40)) != 0) result = 0;
    }
    return result;
}
