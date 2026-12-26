#include "global.h"
#include "7140.h"
extern void _bzero(void *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)




/* Returns the PI handle for cartridge SRAM at 0x08000000, setting it up on
 * first use. Same as Stadium 1's Storage_GetSramHandle. */
OSPiHandle *Storage_GetSramHandle(void) {
    static OSPiHandle sramHandle;

    void *baseAddr = OS_PHYSICAL_TO_K1(0x08000000);
    if (baseAddr != (void *)(u32)sramHandle.baseAddress) {
        sramHandle.type = DEVICE_TYPE_SRAM;
        sramHandle.baseAddress = (u32)baseAddr;
        sramHandle.latency = 5;
        sramHandle.pulse = 0xC;
        sramHandle.pageSize = 0xD;
        sramHandle.relDuration = 2;

        sramHandle.domain = PI_DOMAIN2;
        sramHandle.speed = 0;
        _bzero(&sramHandle.transferInfo, sizeof(sramHandle.transferInfo));
        osEPiLinkHandle(&sramHandle);
    }
    return &sramHandle;
}
s32 Storage_ReadSram(void *arg0) {
    OSIoMesg msg;
    OSPiHandle *handle;
    StorageRequest *p = arg0;
    handle = Storage_GetSramHandle();
    msg.hdr.pri = 0;
    msg.hdr.retQueue = &D_800D0474;
    msg.dramAddr = p->dramAddr;
    msg.devAddr = p->devAddr;
    msg.size = p->size;
    osInvalDCache(p->dramAddr, p->size);
    osEPiStartDma(handle, &msg, 0);
    osRecvMesg(&D_800D0474, &D_800D0440, OS_MESG_BLOCK);
    return 0;
}

/* Writes a request's buffer (vaddr, size) to SRAM address unk1C through the SRAM PI handle (Storage_GetSramHandle,
 * osEPiStartDma with OS_WRITE) and waits for the DMA. Storage request 0xF3 of Storage_ThreadEntry. Direction fixed by
 * OS_WRITE. */
s32 Storage_WriteSram(void *arg0) {
    OSIoMesg msg;
    OSPiHandle *handle;
    StorageRequest *p = arg0;
    handle = Storage_GetSramHandle();
    msg.hdr.pri = 0;
    msg.hdr.retQueue = &D_800D0474;
    msg.dramAddr = p->dramAddr;
    msg.devAddr = p->devAddr;
    msg.size = p->size;
    osWritebackDCache(p->dramAddr, p->size);
    osEPiStartDma(handle, &msg, 1);
    osRecvMesg(&D_800D0474, &D_800D0440, OS_MESG_BLOCK);
    return 0;
}

/* Reads a request's cartridge ROM range (unk1C, size) into its buffer through the ROM PI handle (osCartRomInit,
 * osEPiStartDma with OS_READ) and waits for the DMA. Storage request 0xF0 of Storage_ThreadEntry. Direction fixed by
 * OS_READ. */
s32 Storage_ReadRom(void *arg0, s32 arg1) {
    OSIoMesg msg;
    OSPiHandle *handle;
    StorageRequest *p = arg0;
    handle = osCartRomInit();
    msg.hdr.pri = 0;
    msg.hdr.retQueue = &D_800D0474;
    msg.dramAddr = p->dramAddr;
    msg.devAddr = p->devAddr;
    msg.size = p->size;
    osInvalDCache(p->dramAddr, p->size);
    osEPiStartDma(handle, &msg, 0);
    osRecvMesg(&D_800D0474, &D_800D0440, OS_MESG_BLOCK);
    return 0;
}

/* Writes a request's buffer to cartridge domain address unk1C through the ROM PI handle (osCartRomInit,
 * osEPiStartDma with OS_WRITE) and waits for the DMA. Storage request 0xF4 of Storage_ThreadEntry. Direction fixed by
 * OS_WRITE. */
s32 Storage_WriteRom(void *arg0) {
    OSIoMesg msg;
    OSPiHandle *handle;
    StorageRequest *p = arg0;
    handle = osCartRomInit();
    msg.hdr.pri = 0;
    msg.hdr.retQueue = &D_800D0474;
    msg.dramAddr = p->dramAddr;
    msg.devAddr = p->devAddr;
    msg.size = p->size;
    osWritebackDCache(p->dramAddr, p->size);
    osEPiStartDma(handle, &msg, 1);
    osRecvMesg(&D_800D0474, &D_800D0440, OS_MESG_BLOCK);
    return 0;
}

s32 Storage_ReadFlashArray(u8 *arg0) {
    OSIoMesg msg;
    osInvalDCache(((StorageRequest *)arg0)->dramAddr, 0x80);
    osFlashReadArray(&msg, 0, ((StorageRequest *)arg0)->devAddr, ((StorageRequest *)arg0)->dramAddr, 1, &D_800D0474);
    osRecvMesg(&D_800D0474, &D_800D0440, 1);
    return 0;
}

s32 Storage_StartFlashWriteBuffer(void *arg0) {
    OSIoMesg msg;
    StorageRequest *p = arg0;
    osFlashWriteBuffer(&msg, 0, p->dramAddr, &D_800D0474);
    osRecvMesg(&D_800D0474, &D_800D0440, OS_MESG_BLOCK);
    return 0;
}

/* Storage thread: initializes flash, then serves queued save requests forever.
 * Same as Stadium 1's Storage_ThreadEntry. */
void Storage_ThreadEntry(void *arg0) {
    StorageRequest *req;
    OSMesg result;

    osFlashInit();

    while (1) {
        osRecvMesg(&D_800D045C, (void *)&req, 1);

        switch (req->command) {
            case 0xF0:
                result = (OSMesg)Storage_ReadRom(req, 0);
                break;
            case 0xF2:
                result = (OSMesg)Storage_ReadSram(req);
                break;
            case 0xF3:
                result = (OSMesg)Storage_WriteSram(req);
                break;
            case 0xF4:
                result = (OSMesg)Storage_WriteRom(req);
                break;
            case 0xF5:
                result = (OSMesg)Storage_ReadFlashArray((u8 *)req);
                break;
            case 0xF6:
                result = (OSMesg)Storage_StartFlashWriteBuffer(req);
                break;
        }

        if (req->replyQueue != NULL) {
            osSendMesg(req->replyQueue, result, 0);
        }

        Util_Free(req);
    }
}
void rsp_init(void) {
    osCreateMesgQueue(&D_800D0474, &D_800D043C, 1);
    osCreateMesgQueue(&D_800D045C, &D_800D03FC, 0x10);
    osCreatePiManager(0x96, &D_800D0444, &D_800D033C, 0x20);
    osCreateThread(&D_800CE170, 0x14, Storage_ThreadEntry, NULL, &D_800D0320, 0x5A);
    osStartThread(&D_800CE170);
}

void Dma_QueueRequestMessage(void *arg0, s32 arg1) {
    if (arg1 == 1) {
        osJamMesg(&D_800D045C, arg0, OS_MESG_BLOCK);
        return;
    }
    osSendMesg(&D_800D045C, arg0, OS_MESG_BLOCK);
}

// PORT: the requests are host structs (port_types.h; the N64 allocates 0x2C bytes and stores the reply queue as a word)
s32 Dma_QueueRomRead(s32 arg0, void *arg1, uintptr_t arg2, s32 arg3, OSMesgQueue *arg4, s32 arg5) {
    StorageRequest *p = Util_Malloc(sizeof(StorageRequest));

    if (p != NULL) {
        p->command = 0xF0;
        p->devAddr = arg2;
        p->size = arg3;
        p->dramAddr = arg1;
        p->replyQueue = arg4;
        Dma_QueueRequestMessage(p, arg5);
    }
    return p == NULL;
}

s32 Storage_QueueRomWrite(void *arg0, uintptr_t arg1, s32 arg2, OSMesgQueue *arg3, s32 arg4) {
    StorageRequest *p = Util_Malloc(sizeof(StorageRequest));

    if (p != NULL) {
        p->command = 0xF4;
        p->devAddr = arg1;
        p->size = arg2;
        p->dramAddr = arg0;
        p->replyQueue = arg3;
        Dma_QueueRequestMessage(p, arg4);
    }
    return p == NULL;
}

s32 Storage_QueueSramTransfer(s32 arg0, void *arg1, uintptr_t arg2, s32 arg3, OSMesgQueue *arg4, s32 arg5) {
    StorageRequest *p = Util_Malloc(sizeof(StorageRequest));

    if (p != NULL) {
        if (arg0 == 0) {
            p->command = 0xF2;
        } else {
            p->command = 0xF3;
        }
        p->devAddr = arg2;
        p->size = arg3;
        p->dramAddr = arg1;
        p->replyQueue = arg4;
        Dma_QueueRequestMessage(p, arg5);
    }
    return p == NULL;
}

s32 Storage_QueueFlashTransfer(s32 arg0, void *arg1, s16 arg2, OSMesgQueue *arg3, s32 arg4) {
    StorageRequest *p = Util_Malloc(sizeof(StorageRequest));

    if (p != NULL) {
        if (arg0 == 0) {
            p->command = 0xF5;
        } else {
            p->command = 0xF6;
        }
        p->devAddr = arg2;
        p->size = 1;
        p->dramAddr = arg1;
        p->replyQueue = arg3;
        Dma_QueueRequestMessage(p, arg4);
    }
    return p == NULL;
}
