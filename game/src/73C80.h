#ifndef _73C80_H_
#define _73C80_H_

#include "global.h"
#include "6AA80.h"

typedef struct RosterCopy730BC { s32 words[17]; } RosterCopy730BC;

typedef struct { u32 words[15]; } WholeCopyDestination60;

typedef struct {
    u8 unk_00[US_JP(11, 6)];
    u8 unk_0B;
    u8 unk_0C;
    u8 unk_0D[US_JP(23, 22)];
    u16 unk_24;
#ifndef VERSION_JP
    u8 unk_26[2];
#endif
    WholeCopyDestination60 entries[6];
    u8 unk_190[76];
} WholeCopyDestination476;

typedef struct {
    WholeCopyDestination476 sides[2];
    u8 unk_3B8[108];
    RosterCopy730BC config;
} WholeCopyDestination1128;



typedef char WholeCopyDestinationSizeCheck[sizeof(WholeCopyDestination1128)==1128?1:PORT_N64_LAYOUT_CHECK];

/* Function prototypes */
void func_80073080(u8 *arg0, u8 arg1, u8 arg2, u8 arg3, u8 arg4);
void func_800730BC(WholeCopyDestination1128 *arg0, unk_D_8009DF70_28 *arg1);
void func_80073208(u8 *arg0, u8 *arg1);
void func_80073394(u8 *arg0, u8 *arg1, u8 arg2, u8 arg3);

#endif // _73C80_H_
