#ifndef _FRAGMENT39_H_
#define _FRAGMENT39_H_

#include "global.h"


#include "fragment30_globals.h" // BoxGroup, Box, BoxEntry58


/* Function prototypes */
u16 func_88A00248(void *pool, BoxGroup **groups, Box **boxes, BoxEntry58 **records, u8 n, u8 port);
void func_88A0057C(void);
u8 * func_88A00710(s32 arg0, s16 arg1);
u8 func_88A007BC(s32 arg0);
s32 func_88A0083C(u8 *arg0);
s32 *func_88A00938(u8 *arg0);


void func_88A00B44(u8 *arg0, u8 *arg1);
void func_88A00D0C(void *arg0);
s32 func_88A00FD4(u8 arg0);
s32 func_88A01018(u8 arg0);
void func_88A013E8(s32 arg0, s8 arg1);
void func_88A014C8(s32 arg0, u8 arg1, s8 arg2);
void func_88A015A0(s32 arg0);
void func_88A01990(void);

// PORT: D_88A01B80 is the byte table of TM/HM item ids (slot -> item) inside D_88A01B70, which the lifter keeps as host
// s32 words (byte-swapped per word). A byte index into it must be flipped (i ^ 3), or the pack's TM slots map to the
// wrong TM numbers (slot 0 read TM04, slot 3 TM01, ...).
#define TMHM_SLOT_ITEM(i) (((u8 *)D_88A01B80)[(i) ^ 3])

#endif // _FRAGMENT39_H_
