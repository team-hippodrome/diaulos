#include "global.h"
#include "fragment39.h"


#include "global.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 GbSave_GetRecordCapacity(s32);
s32 Save_GetRecordListCount(s32);
s32 GbSave_GetRecordListCount(s32, s32);
// PORT: mem_pool_alloc is declared in main_pool.h
#include "4C2E0.h"
#include "517E0.h"
#include "585D0.h"
#include "615D0.h"
#include "fragment30_globals.h"
extern void _bzero(void *, s32);



// Reads every box of the n groups from the saves into the records: fills each box's entries and the records' box
// pointers and indices, and returns the number of records read. PORT: typed (the decomp walked the arrays at N64 strides).
u16 func_88A00020(BoxGroup *groups, Box *boxes, BoxEntry58 *records, u8 n) {
    u32 i;
    u32 j;
    u32 k;
    BoxGroup *p;
    Box *q;
    BoxEntry58 *rec;
    BoxEntry58 **entries;
    u8 *mp;
    u16 count;
    u8 *handle;

    count = 0;
    _bzero(D_88A01C40, 0x1E);
    i = 0;
    p = groups;
    q = boxes;
    rec = records;
    for (; i < n; i++, p++) {
        for (j = 0; j < p->count; j++, q++) {
            handle = Deck_Open(p->type, p->port, j, 0);
            if (handle != NULL) {
                entries = q->entries;
                q->count = 0;
                do {
                    _bzero(rec->data, 0x58);
                    if (Deck_ReadEntries(rec->data, 1, handle) == 0) {
                        break;
                    }
                    k = 0;
                    if (rec->data[0x1F]) {
                        if (i != 2 || rec->data[0x1F] <= 0 || Save_GetRecordCapacity(0x17) < rec->data[0x1F] ||
                            D_88A01C40[rec->data[0x1F] - 1] != 0) {
                            rec->data[0x1F] = 0;
                        } else {
                            D_88A01C40[rec->data[0x1F] - 1] = 1;
                        }
                    }
                    mp = rec->data + 2;
                    for (; k != 4; k++, mp++) {
                        if (*mp == 0) {
                            break;
                        }
                        if (*mp == 0xA5 || *mp >= 0xFC) {
                            Species_GetName(rec->data[0]);
                            *mp = 0xFC;
                        }
                    }
                    rec->box = q;
                    rec->index = q->count;
                    q->count = q->count + 1;
                    *entries++ = rec;
                    count++;
                    rec++;
                } while (1);
                Deck_CloseAndInvalidate(handle);
            }
        }
    }
    return count;
}

// PORT: groups, boxes and records are typed (were Unk88A00248Rec/Slot/Entry walked at N64 sizes); pointer arrays are
// sized with sizeof.
u16 func_88A00248(void *pool, BoxGroup **arg1, Box **arg2, BoxEntry58 **arg3, u8 n, u8 arg5) {
    Box *q;
    u32 i;
    u8 sum;
    u16 total;
    u32 j;
    u32 k;
    BoxGroup *p;
    BoxEntry58 *r;
    Box **slot;
    u8 counts[3];
    s32 caps[3];

    for (i = 0; i < n; i++) {
        if (i == 2) {
            counts[i] = Save_GetRecordListCount(D_88A01B70[i]);
            caps[i] = Save_GetRecordCapacity(D_88A01B70[i]);
        } else {
            counts[i] = GbSave_GetRecordListCount(arg5, D_88A01B70[i]);
            caps[i] = GbSave_GetRecordCapacity(D_88A01B70[i]);
        }
    }

    *arg1 = mem_pool_alloc(pool, n * sizeof(BoxGroup));
    sum = 0;
    total = 0;
    for (i = 0, p = *arg1; i < n; i++, p++) {
        p->type = D_88A01B70[i];
        if (i == 2) {
            p->port = 0;
        } else {
            p->port = arg5;
        }
        p->index = i;
        p->count = counts[i];
        p->count2 = p->count;
        p->capacity = caps[i];
        p->boxes = mem_pool_alloc(pool, p->count * sizeof(Box *));
        sum += p->count;
        total += p->count * p->capacity;
    }

    q = mem_pool_alloc(pool, sum * sizeof(Box));
    *arg2 = q;
    p = *arg1;
    for (i = 0; i < n; i++, p++) {
        slot = p->boxes;
        for (j = 0; j < p->count; j++, slot++, q++) {
            *slot = q;
            q->group = p;
            q->index = j;
            if (i == 0) {
                q->isParty = 1;
            } else {
                q->isParty = 0;
            }
            q->changed = 0;
            q->capacity = caps[i];
            q->count = 0;
            q->unk_16 = 0;
            q->entries = mem_pool_alloc(pool, q->capacity * sizeof(BoxEntry58 *));
        }
    }

    *arg3 = mem_pool_alloc(pool, total * sizeof(BoxEntry58));
    for (k = 0, r = *arg3; k < total; k++, r++) {
        r->box = NULL;
        r->index = -1;
    }
    return func_88A00020(*arg1, *arg2, *arg3, n); // PORT: was void; func_882011E0 reads v0
}

/* mkdraft:func_88A0057C begin */



// Writes back every changed box. PORT: typed.
void func_88A0057C(void) {
    u32 i;
    BoxGroup *record;
    Box **table;
    BoxEntry58 **subtable;
    u8 *handle;
    u32 j;
    u32 k;

    for (i = 0, record = D_88A01C30; i != 3; i++) {
        table = record->boxes;
        for (j = 0; j < record->count; j++) {
            if (table[0]->changed != 0) {
                handle = Deck_Open(record->type, record->port, j, 1);
                if (handle != NULL) {
                    subtable = table[0]->entries;
                    for (k = 0; k < table[0]->count; k++) {
                        Deck_WriteEntries((*subtable)->data, 1, handle);
                        if ((record->type == 0x20 || record->type == 0x21) &&
                            (*subtable)->data[0] > 0 && (*subtable)->data[0] < 0xFC &&
                            !((*subtable)->data[0x1E] & 1)) {
                            GbSave_SetSeenOwnedBits(D_88006868, (*subtable)->data[0], *(u16 *)((*subtable)->data + 0x16), 3);
                        }
                        subtable++;
                    }
                    Deck_CloseAndInvalidate(handle);
                }
                table[0]->changed = 0;
            }
            table++;
        }
        record++;
    }
}
/* mkdraft:func_88A0057C end */
