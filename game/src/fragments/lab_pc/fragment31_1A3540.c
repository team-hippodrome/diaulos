#include "global.h"
#include "fragment31.h"
#include "3E40.h"
#include "fragments/lab_pc_support/fragment36.h"
#include "fragment30_globals.h"


extern void func_88004990(u8, s32);
extern void _bzero(void *, s32);

// PORT: host layout of the block behind D_88234990 (0x44 bytes on the N64: window pointer at 0, the name buffer at 4).
typedef struct LabPCNameEntry {
    u8 *window;
    s8 name[0x40];
} LabPCNameEntry;
#define NAME_ENTRY ((LabPCNameEntry *)D_88234990)

void func_882302C0(void) {
    func_88004990(NAME_ENTRY->window[0], 0);
    D_880068B8 = 1;
}

extern void func_8000612C();

void func_882302F8(void) {
    func_8000612C();
    D_880068B8 = 0;
}

extern void func_88001900(void);
extern void func_88211168(s32, s8 *);
// PORT: Util_Free is declared in port_types.h


void func_8823031C(void) {
    func_88001900();
    D_880068B4 = 1;
    D_882346F4 = 0;
    if (NAME_ENTRY->name[0] != 0) {
        func_88211168(1, NAME_ENTRY->name);
    }
    func_887009A0();
    Util_Free(D_88234990);
}
// PORT: Util_Malloc is declared in port_types.h


void func_88230384(void) {
    s32 result;
    s16 sp4A;
    s16 val2;

    D_88234990 = Util_Malloc(sizeof(LabPCNameEntry));
    _bzero(D_88234990, sizeof(LabPCNameEntry));
    func_88700364(2, (u8 *)NAME_ENTRY->name, func_882302C0);
    sp4A = func_887002F4();
    val2 = func_8870032C();
    result = func_88004804(0, 3, sp4A, val2, 0, 1, 0xDC, 0xDC, 0xB4,
                           func_88700CE4, func_88701240, func_882302F8, func_8823031C, 0, 0);
    NAME_ENTRY->window = (u8 *)&D_8800ED50[result];
    *(s16 *)(NAME_ENTRY->window + 0x10) = 0x181;
    *(s16 *)(NAME_ENTRY->window + 0x12) = 0x15C;
    D_880068B4 = 0;
    D_882346F4 = 1;
}
