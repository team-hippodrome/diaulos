#include "global.h"
#include "72540.h"
#include "3280.h"
#include "3A00.h"
extern void _bzero(void *, s32);


/* Allocates (from pool arg0 when arg1 is NULL) and zeroes a 0xAA8-byte model library load table: 227 12-byte entries
 * that func_80071984 fills per model library file it loads, plus the total bytes loaded at 0xAA4. Returns the table.
 * Operation fully determined by the body. */
// PORT: MainPool_AllocAligned is declared in main_pool.h
void *ModelLibrary_InitLoadTable(void *arg0, void *arg1) { // PORT: pointers (were s32); host size of the table
    if (arg1 == NULL) {
        arg1 = MainPool_AllocAligned(arg0, sizeof(unk_func_80071984), 4);
    }
    _bzero(arg1, sizeof(unk_func_80071984));
    return arg1;
}

// PORT: main_pool_get_available is declared in main_pool.h
extern void *ModelLibrary_Load(s32);
extern s32 ModelLibrary_GetFirstLayout(s32);
// PORT: MainPool_AllocState is declared in main_pool.h
extern void *ModelLibrary_BuildFirstModel(void *, s32);
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void func_80071984(void *arg0, s32 arg1) {
    void *state; // PORT: a pool state pointer (was s32)
    s32 before;
    s32 sp24;
    s32 delta;
    unk_func_80071984_entry *entry;

    before = main_pool_get_available();
    ModelLibrary_Load(arg1);
    entry = &((unk_func_80071984 *)arg0)->unk_000[arg1];
    entry->unk_04 = ModelLibrary_GetFirstLayout(arg1);
    state = MainPool_AllocState(main_pool_get_available(), 0);
    entry->unk_00 = ModelLibrary_BuildFirstModel(state, arg1);
    entry->unk_08 = before - sp24;
    MainPool_FinalizeAllocation(state);
    delta = before - main_pool_get_available();
    entry->unk_08 = delta;
    ((unk_func_80071984 *)arg0)->unk_AA4 += delta;
}

/*
 * Calls func_80071984(arg0, value) for each s16 in the list arg1, stopping at the first negative entry.
 * Called by func_82400704 (//@src/fragments/my_room/fragment13_EE5B0.c) and func_86004FDC
 * (//@src/fragments/hitmontop_game/fragment47_24AE60.c).
 */
void func_80071A40(void *arg0, s16 *arg1) {
    s16 *ptr;

    ptr = arg1;
    while (*ptr >= 0) {
        func_80071984(arg0, *ptr);
        ptr++;
    }
}

/*
 * For arg1 in 0-0xE2, returns the unk_04 field of entry arg1 in the table at arg0 when it is nonzero; otherwise returns 0.
 * Called by func_82400704 (//@src/fragments/my_room/fragment13_EE5B0.c).
 */
s32 func_80071AA0(void *arg0, s32 arg1)
{
  s32 temp_v1;
  int new_var2;
  s32 *new_var;
  if ((arg1 >= 0) && (arg1 < 0xE3))
  {
    new_var = &((unk_func_80071984 *)arg0)->unk_000[arg1].unk_04;
    temp_v1 = *new_var;
    new_var2 = temp_v1 != 0;
    if (new_var2)
    {
      return temp_v1;
    }
  }
  return 0;
}

/*
 * For arg1 in 0-0xE2, returns the unk_00 field of entry arg1 in the table at arg0 when it is nonzero; otherwise returns 0.
 * Callers: func_824001C0 (//@src/fragments/my_room/fragment13_EE0A0.c), func_824005D8 (//@src/fragments/my_room/fragment13_EE5B0.c),
 * func_86002470 (//@src/fragments/hitmontop_game/fragment47_2471D0.c), func_8600520C (//@src/fragments/hitmontop_game/fragment47_24AE60.c)
 * and one caller with no name in fragment47_24AE60.c.
 */
void *func_80071ADC(void *arg0, s32 arg1) {
    void *value;

    if ((arg1 >= 0) && (arg1 < 0xE3 + 4) /* PORT: 72540.h */) {
        value = ((unk_func_80071984 *)arg0)->unk_000[arg1].unk_00;
        if (value != NULL) {
            return value;
        }
    }
    return NULL;
}
