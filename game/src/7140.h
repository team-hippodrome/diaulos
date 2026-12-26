#ifndef _7140_H_
#define _7140_H_

#include "global.h"


struct S1_UnkStruct80000E80 {
    char unk0;
    char filler4[0x18];
    s32 unk1C;
    u8* unk20;
    s32 unk24;
    s32 unk28;
};


typedef struct { u8 unk0; u8 filler[0x18]; s32 unk1C; s32 unk20; s32 unk24; s32 unk28; } Req;


/* Function prototypes */
OSPiHandle * Storage_GetSramHandle(void);
s32 Storage_ReadSram(void *arg0);
s32 Storage_WriteSram(void *arg0);
s32 Storage_ReadRom(void *arg0, s32 arg1);
s32 Storage_WriteRom(void *arg0);
s32 Storage_ReadFlashArray(u8 *arg0);
s32 Storage_StartFlashWriteBuffer(void *arg0);
void Storage_ThreadEntry(void *arg0);
void rsp_init(void);
// PORT: Dma_QueueRomRead is declared in port_types.h
// PORT: Storage_QueueRomWrite is declared in port_types.h
// PORT: Storage_QueueSramTransfer is declared in port_types.h
// PORT: Storage_QueueFlashTransfer is declared in port_types.h


void Dma_QueueRequestMessage(void *arg0, s32 arg1);

#endif // _7140_H_
