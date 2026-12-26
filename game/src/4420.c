#include "global.h"
#include "4420.h"
#include "229E0.h" // PORT: the pool state and fragment header structs (4420.h only declares them)

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 Jpeg_DecodeMcus(void*, s16*, u32, u8, void*);
// PORT: MainPool_AllocAligned is declared in main_pool.h
// PORT: MainPool_ResetStateToOffset is declared in main_pool.h
// PORT: Memmap_ClearFragmentMemmap is declared in memmap.h
// PORT: Memmap_GetFragmentBaseVaddr is declared in memmap.h
// PORT: Memmap_RelocateFragment is declared in memmap.h
void Sched_SubmitTask(void*, s32);
// PORT: Util_Free is declared in port_types.h
// PORT: Util_Malloc is declared in port_types.h
s32 Display_IsFrameReady(void);
s32 Sched_WaitForTaskMessage(u8*);
void JpegUtils_ProcessQuantizationTable(u8*, void*, u8);
s32 JpegUtils_ProcessHuffmanTable(u8*, void*, u8*, u16*, u8);
// PORT: main_pool_alloc is declared in main_pool.h
// PORT: main_pool_realloc is declared in main_pool.h
// PORT: main_pool_try_free is declared in main_pool.h



u16 Jpeg_ReadBigEndianU16(const u8 *arg0) {
    return (u16)((arg0[0] << 8) | arg0[1]);
}

/* Scans a JPEG stream for its DQT, DHT, SOF0 and SOS segments and stores pointers to them in arg0,
 * noting restart markers (0xD0-0xD7). Then reads the image size and chroma subsampling mode from SOF0. */
void Jpeg_ParseStreamMarkers(S1_JpegMarkerState4420 *arg0, u8 *arg1) {
    s32 temp_v0_2;
    s32 var_s2;
    s32 var_v0;
    u8 temp_t6;
    s32 temp_v0;

    var_s2 = 1;
    arg0->hasRestartMarkers = 0;
    while (var_s2 != 0) {
        if (*arg1++ == 0xFF) {
            temp_v0 = *arg1++;
            switch (temp_v0) {
                case 0:
                    break;
                case 0xD9:
                    var_s2 = 0;
                    break;
                case 0xDB:
                    arg0->quantization_table = arg1 + 2;
                    arg1 += Jpeg_ReadBigEndianU16(arg1);
                    break;
                case 0xC4:
                    arg0->huffman_table = arg1 + 2;
                    arg1 += Jpeg_ReadBigEndianU16(arg1);
                    break;
                case 0xC0:
                    arg0->start_of_frame = arg1 + 2;
                    arg1 += Jpeg_ReadBigEndianU16(arg1);
                    break;
                case 0xDA:
                    arg1 += Jpeg_ReadBigEndianU16(arg1);
                    arg0->start_of_scan = arg1;
                    break;
                case 0xD8:
                    break;
                default:
                    if ((temp_v0 >= 0xD0) && (temp_v0 <= 0xD7)) {
                        arg0->hasRestartMarkers = 1;
                    } else {
                        arg1 += Jpeg_ReadBigEndianU16(arg1);
                    }
                    break;
            }
        }
    }
    if (arg0->start_of_frame[7] == 0x21) {
        arg0->chromaSubsamplingMode = 0;
    } else {
        arg0->chromaSubsamplingMode = 2;
    }
    arg0->width = (arg0->start_of_frame[3] << 8) | arg0->start_of_frame[4];
    arg0->height = (arg0->start_of_frame[1] << 8) | arg0->start_of_frame[2];
}


/* Fills the RSP task for the JPEG decoding microcode with arg1 as its 0x20-byte data block
 * and creates the task's completion message queue. */
void Jpeg_InitializeDspTask(S1_UnkStruct80001380 *arg0, void *arg1) {
    arg0->task.t.type = 4;
    arg0->task.t.flags = 0;
    arg0->task.t.ucode_boot = (u64 *)D_800851A0;
    arg0->task.t.ucode_boot_size = (u32)(D_800851A0 + 0xD0) - (u32)D_800851A0;
    arg0->task.t.ucode = (u64 *)D_80085270;
    arg0->task.t.ucode_size = 0x1000;
    arg0->task.t.ucode_data = (u64 *)D_800A7E20;
    arg0->task.t.ucode_data_size = 0x800;
    arg0->task.t.dram_stack = NULL;
    arg0->task.t.dram_stack_size = 0;
    arg0->task.t.output_buff = NULL;
    arg0->task.t.output_buff_size = NULL;
    arg0->task.t.data_ptr = arg1;
    arg0->task.t.data_size = 0x20;
    arg0->task.t.yield_data_ptr = (u64 *)D_800CCE00;
    arg0->task.t.yield_data_size = 0x200;

    osCreateMesgQueue(&arg0->queue, &arg0->mesg, 1);
}
typedef struct S1_unk_func_80003680_sp90 S1_unk_func_80003680_sp90;
typedef struct S1_unk_func_80003680_sp300 S1_unk_func_80003680_sp300;
struct S1_unk_func_80003680_sp300 {
    /* 0x00 */ u8 chromaSubsamplingMode; // Jpeg_ParseStreamMarkers: 0/2 from the 2nd component's id byte; feeds Jpeg_BuildDspInput/Output
    /* 0x01 */ u8 hasRestartMarkers; // Jpeg_ParseStreamMarkers: set when a JPEG_MARKER_RESTARTn is seen
    /* 0x02 */ char unk02[0x2];
    /* 0x04 */ s16 width;
    /* 0x06 */ s16 height;
    /* 0x08 */ u8* quantization_table;
    /* 0x0C */ u8* huffman_table;
    /* 0x10 */ u8* start_of_frame;
    /* 0x14 */ u8* start_of_scan;
};
// PORT: the words are uintptr_t (were s32): the task data the port's JPEG task reads (src/port/jpeg_task.cpp,
// JpegTaskData), with host addresses, as in Stadion
struct S1_unk_func_80003680_sp90 {
    /* 0x00 */ uintptr_t unk_00; // Jpeg_BuildDspOutput: always 0; the macroblock address while decoding
    /* 0x04 */ uintptr_t unk_04; // Jpeg_BuildDspOutput: always 1
    /* 0x08 */ uintptr_t chromaSubsamplingMode; // mirrors S1_unk_func_80003680_sp300's chromaSubsamplingMode
    /* 0x0C */ uintptr_t outputBufferA; // (u32)&arg1[0], segment-masked
    /* 0x10 */ uintptr_t outputBufferB; // (u32)&arg1[1], segment-masked
    /* 0x14 */ uintptr_t outputBufferC; // Jpeg_BuildDspOutput: also (u32)&arg1[1] - same value as outputBufferB
};
void Jpeg_BuildDspOutput(S1_unk_func_80003680_sp90* arg0, u8(arg1)[2][0x80], S1_unk_func_80003680_sp300* arg2) {
    arg0->unk_00 = 0;
    arg0->chromaSubsamplingMode = arg2->chromaSubsamplingMode;
    arg0->unk_04 = 1;
    arg0->outputBufferA = PORT_PHYS(&arg1[0]);
    arg0->outputBufferB = PORT_PHYS(&arg1[1]);
    arg0->outputBufferC = PORT_PHYS(&arg1[1]);
}

typedef struct S1_unk_func_80003680_sp60 S1_unk_func_80003680_sp60;
struct S1_unk_func_80003680_sp60 {
      s32 readOffset;
      u8 bitCount;
      u8 lastByteWasFF;
      s32 bitAccumulator;
      s16 lumaDcPred;
      s16 chromaDcPred1;
      s16 chromaDcPred2;
};
// PORT: the input buffer is a pointer (was s32), so this view matches C890.h's JpegMcuConfig on the host
struct S1_unk_func_80003680_sp27 {
      u8 *unk_00;
      u8 chromaSubsamplingMode;
      u8 subsamplingVariant;
      S1_JpegHuffmanTable* dcLumaTable;
      S1_JpegHuffmanTable* acLumaTable;
      S1_JpegHuffmanTable* dcChromaTable;
      S1_JpegHuffmanTable* acChromaTable;
      s8 unk_18;
};
struct S1_JpegHuffmanTable {
      u8 codeOffs[16];
      u16 codesA[16];
      u16 codesB[16];
      u8* symbols;
};

/* Fills the JPEG decoder input `arg0` from parsed markers `arg2` (scan data start, chroma subsampling mode, restart-marker flag) and the four Huffman
 * tables `arg1` (DC/AC luma at 0/2, DC/AC chroma at 1/3). Called by Jpeg_DecodeImage. Stadium 1 twin: Jpeg_BuildDspInput. */
// PORT: typed (were N64 offsets and 32-bit pointers), as Stadion's Jpeg_BuildDspInput: the four tables are elements
// 0, 2, 1 and 3 (the N64's +0, +0xA8, +0x54, +0xFC)
void Jpeg_BuildDspInput(u8 *arg0v, u8 *arg1v, u8 *arg2v) {
    S1_unk_func_80003680_sp27 *arg0 = (S1_unk_func_80003680_sp27 *)arg0v;
    S1_JpegHuffmanTable *arg1 = (S1_JpegHuffmanTable *)arg1v;
    S1_unk_func_80003680_sp300 *arg2 = (S1_unk_func_80003680_sp300 *)arg2v;
    arg0->unk_00 = arg2->start_of_scan;
    arg0->chromaSubsamplingMode = arg2->chromaSubsamplingMode;
    arg0->subsamplingVariant = 2;
    arg0->dcLumaTable = &arg1[0];
    arg0->acLumaTable = &arg1[2];
    arg0->dcChromaTable = &arg1[1];
    arg0->acChromaTable = &arg1[3];
    arg0->unk_18 = arg2->hasRestartMarkers;
}

s32 Jpeg_DecodeImage(u8 *addr, s32 arg1, u8 *arg2) // PORT: addr is the output buffer (was u32)
{
  S1_UnkStruct80001380 sp318;
  S1_unk_func_80003680_sp300 sp300;
  u8 sp200[2][0x80];
  S1_JpegHuffmanTable spB0[4];
  u16 *temp_s0;
  u8 *temp_s3;
  S1_unk_func_80003680_sp90 sp90;
  S1_unk_func_80003680_sp27 sp74;
  S1_unk_func_80003680_sp60 sp60;
  u32 var_s1;
  s32 i;
  s32 j;
  u8 var_s4 = 0;
  s32 var_s2 = 0;
  temp_s3 = Util_Malloc(0x110);
  temp_s0 = Util_Malloc(0x210);
  Jpeg_ParseStreamMarkers(&sp300, arg2);
  JpegUtils_ProcessQuantizationTable(sp300.quantization_table, sp200, 2);
  JpegUtils_ProcessHuffmanTable(sp300.huffman_table, spB0, temp_s3, temp_s0, 4);
  Util_Free(temp_s0);
  Util_Free(temp_s3);
  Jpeg_BuildDspInput(&sp74, &spB0, &sp300);
  Jpeg_BuildDspOutput(&sp90, &sp200, &sp300);
  Jpeg_InitializeDspTask(&sp318, &sp90);
  while (Display_IsFrameReady() == 0)
  {
  }

  for (i = 0; i < sp300.height; i += 16)
  {
    for (j = 0; j < sp300.width; j += 16)
    {
      if (arg1 < ((var_s2 ^ 0) + 0x300))
      {
        return 0;
      }
      if (Jpeg_DecodeMcus(&sp74, (s16 *)addr, 1, var_s4 & 0xFF, &sp60) != 0)
      {
        return 0;
      }
      sp90.unk_00 = (uintptr_t)addr; // PORT: the host address (was masked to a physical one)
      Sched_SubmitTask(&sp318, 1);
      var_s4 = 1;
      Sched_WaitForTaskMessage(&sp318);
      addr += 0x200;
      if (1)
      {
      }
      var_s2 += 0x200;
    }

  }

  return var_s2;
}

void Dma_InitializeCompletionQueue(void) { extern OSMesgQueue D_800CD000; extern OSMesg D_800CD018[]; osCreateMesgQueue(&D_800CD000, D_800CD018, 1); }

void Yay0_DecompressAndRelocate(u8* in_header, u8* memory) {
    UNUSED s32 pad2;
    S1_PERSSZP* header = in_header;
    u32* sp2C = (u32*)header + 6;
    UNUSED s32 pad;
    s32 sp24 = header->decompressed_size2 - header->decompressed_size1;
    u32 var_v0;

    osInvalICache(memory, header->decompressed_size2);
    osInvalDCache(memory, header->decompressed_size2);

// Yay0 decompression, hand-written assembly (hand_asm/C2C0/func_8000B6C0.s); host version in src/port/game_asm.c
void func_8000B6C0(void* src, void* dst);

    func_8000B6C0(in_header + header->header_size, memory);

    for (var_v0 = 0; var_v0 < header->relocationCount; var_v0++) {
        *(u32*)(memory + sp2C[1]) = sp2C[0];
        sp2C += 2;
    }

    if (sp24 != 0) {
        _bzero(memory + header->decompressed_size1, sp24);
    }

    osWritebackDCache(memory, header->decompressed_size2);
}

// PORT: Storage_QueueSramTransfer is declared in port_types.h
void Dma_ReadChunks(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 var_s0;
    for (; arg2 > 0; arg2 -= var_s0) {
        if (arg2 >= 0x1000) var_s0 = 0x1000; else var_s0 = arg2;
        Storage_QueueSramTransfer(arg3, arg0, arg1, var_s0, &D_800CD000, 0);
        osRecvMesg(&D_800CD000, NULL, 1);
        arg0 += var_s0;
        arg1 += var_s0;
    }
}

/* Transfers `arg2` 0x80-byte flash pages between RAM `arg0` and flash page `arg1`, one Storage_QueueFlashTransfer request per page.
 * `arg3` 0 reads (osFlashReadArray); 1 fills the flash buffer and programs each page with osFlashWriteArray, returning -1 when programming fails.
 * Returns 0 on success. Used by the save bank load and flush in //@src/517E0.c. Stadium 1 twin: Flash_ProgramPages. */
// PORT: Storage_QueueFlashTransfer is declared in port_types.h
s32 Flash_TransferPages(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) { // PORT: arg0 is the buffer (was s32)
    OSMesg message;
    while (arg2 > 0) {
        Storage_QueueFlashTransfer(arg3, arg0, (s16)arg1, &D_800CD000, 0);
        osRecvMesg(&D_800CD000, &message, 1);
        if (arg3 == 1 && osFlashWriteArray(arg1) != 0) {
            return -1;
        }
        arg2--;
        arg0 += 0x80;
        arg1++;
    }
    return 0;
}

/* Erases 16 KiB flash sector arg0: osFlashSectorErase takes a page number and a sector is 128 pages of 128 bytes,
 * so arg0 << 7 is the sector's first page. Returns the libultra result (-1 on failure).
 * Called by Save_FlushBank (//@src/517E0.c, two loops that retry while the result is -1). */
s32 Flash_EraseSector(s32 arg0) { return osFlashSectorErase(arg0 << 7); }

/* Copies the ROM range [arg1, arg2) to RAM at arg0 in 0x1000-byte Dma_QueueRomRead requests on device
 * arg3, waiting for each one to complete. */
// PORT: Dma_QueueRomRead is declared in port_types.h
void Dma_ReadRomChunks(u8 *arg0, u8 *arg1, u8 *arg2, s32 arg3) {
    s32 remaining = arg2 - arg1;
    s32 chunk;
    while (remaining > 0) {
        chunk = remaining >= 0x1000 ? 0x1000 : remaining;
        Dma_QueueRomRead(arg3, arg0, arg1, chunk, &D_800CD000, 0);
        osRecvMesg(&D_800CD000, NULL, 1);
        remaining -= chunk;
        arg0 += chunk;
        arg1 += chunk;
    }
}

// PORT: Storage_QueueRomWrite is declared in port_types.h
void Dma_CopyChunks(u8 *arg0, u8 *arg1, u8 *arg2) {
    s32 remaining = arg2 - arg1;
    s32 chunk;
    while (remaining > 0) {
        chunk = remaining >= 0x1000 ? 0x1000 : remaining;
        Storage_QueueRomWrite(arg0, arg1, chunk, &D_800CD000, 0);
        osRecvMesg(&D_800CD000, NULL, 1);
        remaining -= chunk;
        arg0 += chunk;
        arg1 += chunk;
    }
}

/*
 * Returns the outputSize field of the PRESJPEG header at arg0 plus 0x100.
 * Called by Jpeg_LoadDecodedImage (same file).
 */
s32 func_800040C4(u8 *arg0) {
    return ((PresJpegHeader *)arg0)->outputSize + 0x100;
}

// Header of a "PRESJPEG" file, identified by Asset_LoadCompressed and Asset_LoadCompressedToPool.

// Decodes the JPEG data of `file` into a new buffer and returns it, or 0 on failure.
// With pool == NULL the buffer comes from main_pool_alloc on `side` (0 = low end,
// 1 = high end of the main pool, //@src/3280.c) and a low-end buffer is shrunk to the
// decoded size with main_pool_realloc. Otherwise the buffer is carved from the
// sub-pool state `pool` with MainPool_AllocAligned, and the pool's used offset (+4) is
// reset to just past the decoded bytes, or to its previous value on failure.
// `src` is freed in every case. Sub-pool functions:
//@src/3A00.c
u8 *Jpeg_LoadDecodedImage(void *pool, void *src, PresJpegHeader *file, s32 side) { // PORT: returns the buffer (was s32)
    u8 *buffer;
    s32 previous_offset;
    s32 decoded_size;

    previous_offset = 0;
    if (pool == NULL) {
        buffer = main_pool_alloc(func_800040C4((u8 *)file), side);
    } else {
        previous_offset = *(s32 *)((u8 *)pool + 4);
        buffer = MainPool_AllocAligned(pool, file->outputSize + 0x100, 0x10);
    }
    if (buffer != NULL) {
        decoded_size = Jpeg_DecodeImage(buffer, func_800040C4((u8 *)file), (u8 *)file + file->dataOffset);
        if (decoded_size == 0) {
            if (pool == NULL) {
                main_pool_try_free(buffer);
                buffer = NULL;
            } else {
                MainPool_ResetStateToOffset(pool, previous_offset);
                buffer = NULL;
            }
        } else if (pool == NULL) {
            if (side == 0) {
                main_pool_realloc(buffer, decoded_size);
            }
        } else {
            MainPool_ResetStateToOffset(pool, previous_offset + decoded_size);
        }
    }
    main_pool_try_free(src);
    return buffer;
}

/* Decompresses the PERS-SZP (Yay0) file at arg2 into a new buffer from main_pool_alloc on side arg3,
 * or from sub-pool arg0 when it is nonzero, then frees the compressed copy arg1. Returns the buffer. */
u8 *Yay0_LoadDecompressedAsset(void *arg0, u8 *arg1, u8 *arg2, s32 arg3) { // PORT: arg0 is a sub-pool state (was s32)
    u8 *result;
    if (arg0 == NULL) {
        result = main_pool_alloc(*(s32 *)(arg2 + 0x10), arg3);
    } else {
        result = MainPool_AllocAligned(arg0, *(s32 *)(arg2 + 0x10), 0x10);
    }
    if (result != NULL) {
        Yay0_DecompressAndRelocate(arg2, result);
    }
    main_pool_try_free(arg1);
    return result;
}

/* Allocates arg4 bytes (main pool side arg5, or sub-pool arg0 when nonzero) and DMAs the ROM range
 * [arg1, arg2) into it. Returns the buffer, or NULL if the allocation failed. */
u8 *Asset_CopyUncompressed(void *arg0, u8 *arg1, u8 *arg2, s32 arg3, s32 arg4, s32 arg5) { // PORT: arg0 was s32
    u8 *result;
    if (arg0 == NULL) {
        result = main_pool_alloc(arg4, arg5);
    } else {
        result = MainPool_AllocAligned(arg0, arg4, 0x10);
    }
    if (result != NULL) {
        Dma_ReadRomChunks(result, arg1, arg2, arg3);
    }
    return result;
}

/* Loads the ROM range [arg0, arg1) into main pool memory. Reads its 0x18-byte header first, then
 * decompresses a PERS-SZP file, decodes a PRESJPEG file, or copies anything else unchanged. */
u8 *Asset_LoadCompressed(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3) {
    u8 *header;
    u8 *data;
    u8 *result = NULL; // PORT: was left unset when an allocation failed
    s32 mode;
    if (arg2 == 0) {
        mode = 1;
    } else {
        mode = 0;
    }
    header = main_pool_alloc(0x18, mode);
    if (header != NULL) {
        Dma_ReadRomChunks(header, arg0, arg0 + 0x18, arg3);
        if (PORT_BE32(*(u32 *)header) == 0x50455253 && PORT_BE32(*(u32 *)(header + 4)) == 0x2D535A50) { // PORT: BE
            data = main_pool_alloc(((arg1 - arg0) + 0xF) & ~0xF, mode);
            if (data != NULL) {
                Dma_ReadRomChunks(data, arg0, arg1, arg3);
                Port_FixPersHeader(data); // PORT
                result = Yay0_LoadDecompressedAsset(0, data, data, arg2);
            }
        } else if (PORT_BE32(*(u32 *)header) == 0x50524553 && PORT_BE32(*(u32 *)(header + 4)) == 0x4A504547) { // PORT
            data = main_pool_alloc(((arg1 - arg0) + 0xF) & ~0xF, mode);
            if (data != NULL) {
                Dma_ReadRomChunks(data, arg0, arg1, arg3);
                Port_FixPresJpegHeader(data); // PORT
                result = Jpeg_LoadDecodedImage(0, data, data, arg2);
            }
        } else {
            result = Asset_CopyUncompressed(0, arg0, arg1, arg3, ((arg1 - arg0) + 0xF) & ~0xF, arg2);
        }
        main_pool_try_free(header);
    }
    return result;
}

/* Sub-pool version of Asset_LoadCompressed: loads the ROM range [arg1, arg2) into sub-pool arg0,
 * decompressing PERS-SZP files and decoding PRESJPEG files.
 * Unreachable in US: only reachable when func_80004A40 receives a non-NULL sub-pool via func_80004B78 -> func_8004DE3C -> unreferenced func_87C03370. */
u8 *Asset_LoadCompressedToPool(void *arg0, u8 *arg1, u8 *arg2) { // PORT: arg0 is a sub-pool state (was s32)
    u8 *header;
    u8 *data;
    u8 *result;
    result = NULL;
    header = main_pool_alloc(0x18, 1);
    if (header != NULL) {
        Dma_ReadRomChunks(header, arg1, arg1 + 0x18, 0);
        if (PORT_BE32(*(u32 *)header) == 0x50455253 && PORT_BE32(*(u32 *)(header + 4)) == 0x2D535A50) { // PORT: BE
            data = main_pool_alloc(((arg2 - arg1) + 0xF) & ~0xF, 1);
            if (data != NULL) {
                Dma_ReadRomChunks(data, arg1, arg2, 0);
                Port_FixPersHeader(data); // PORT
                result = Yay0_LoadDecompressedAsset(arg0, data, data, -1);
            }
        } else if (PORT_BE32(*(u32 *)header) == 0x50524553 && PORT_BE32(*(u32 *)(header + 4)) == 0x4A504547) { // PORT
            data = main_pool_alloc(((arg2 - arg1) + 0xF) & ~0xF, 1);
            if (data != NULL) {
                Dma_ReadRomChunks(data, arg1, arg2, 0);
                Port_FixPresJpegHeader(data); // PORT
                result = Jpeg_LoadDecodedImage(arg0, data, data, -1);
            }
        } else {
            result = Asset_CopyUncompressed(arg0, arg1, arg2, 0, ((arg2 - arg1) + 0xF) & ~0xF, -1);
        }
        main_pool_try_free(header);
    }
    return result;
}

/* Main pool free callback for blocks tagged 0x82000000 | segment id: clears that segment's
 * memory map entry if it still points at the freed block. */
// PORT: Memmap_GetSegmentBaseVaddr is declared in memmap.h
// PORT: Memmap_ClearSegmentMemmap is declared in memmap.h
void Memmap_ClearSegmentOnBlockFree(void *base_addr, intptr_t addr) { // PORT: the pool block's arg (was u32)
    u32 sp1C;
    uintptr_t temp_a0; // PORT: a host pointer (was s32)
    if ((addr & 0xFF000000) == 0x82000000) {
        sp1C = addr & 0xFFFFFF;
        temp_a0 = Memmap_GetSegmentBaseVaddr(sp1C);
        if (temp_a0 == (uintptr_t)base_addr) {
            Memmap_ClearSegmentMemmap(sp1C);
        }
    }
}

// PORT: Memmap_ClearSegmentOnBlockFree is declared in 4420.h
u8 *Asset_LoadToSegment(s32 id, u8 *rom_start, u8 *rom_end, s32 arg3) {
    u8 *vaddr = Asset_LoadCompressed(rom_start, rom_end, arg3, 0);
    if (vaddr != NULL && id > 0) {
        Memmap_SetSegmentMap(id, (uintptr_t)vaddr, MainPool_GetAllocationSize(vaddr));
        main_pool_set_func(vaddr, id + 0x82000000, (void *)Memmap_ClearSegmentOnBlockFree);
    }
    return vaddr;
}

/* Main pool free callback for blocks tagged 0x81000000 | fragment id: clears that fragment's
 * memory map entry if it still points at the freed block. */
void Fragment_FreeCallback(void *base_addr, intptr_t addr) { // PORT: base_addr is a host pointer (was u32)
    u32 sp1C;

    if ((addr & 0xFF000000) == 0x81000000) {
        sp1C = addr & 0xFFFFFF;
        if (Memmap_GetFragmentBaseVaddr(sp1C) == (uintptr_t)base_addr) {
            Memmap_ClearFragmentMemmap(sp1C);
        }
    }
}

s32 Port_FragmentSlotOf(void *image, s32 fallback);
// PORT: an archive's relocatable file (a battle stage, ...) has no C counterpart and stays a big-endian image. While
// func_80004A40 loads one, it is registered as a data blob and its pointer words are rewritten to its pseudo base, as
// model blobs are (41B60.c), so its entry code (Port_CallBlobEntry) and the data it returns resolve through
// Util_ConvertAddrToVirtAddr. This must run before the relocation table past sizeInRam is released.
static int sPortArchiveBlob;
// Only a fresh load gets here (a cached file returns earlier), so the image always holds link addresses: relocate it
// even when a blob is still registered at this host address. The pool hands a released blob's memory out again
// without telling the port, so that entry is stale; skipping it left the new file's pointers at 0x8FF0xxxx, which
// then resolved into another loaded blob (Gym Leader Castle crash at Falkner's battle).
static void Port_RegisterArchiveBlob(void *image) {
    if (sPortArchiveBlob) {
        Port_RelocateDataBlob((struct Fragment *)image);
    }
}

/* Tags the loaded fragment arg1 with fragment id arg0 (and Fragment_FreeCallback), grows or shrinks
 * its main pool block to the fragment's sizeInRam, and relocates it. */
void Fragment_Register(s32 arg0, u8 *arg1) {
    UNUSED s32 pad;
    s32 allocationSize;
    u32 sizeInRam;
    Memmap_NormalizeFragmentHeader((struct Fragment *)arg1); // PORT: the header words are big-endian
    arg0 = Port_FragmentSlotOf(arg1, arg0); // PORT: the slot from the image (callers compute it from host addresses)
    allocationSize = MainPool_GetAllocationSize(arg1);
    main_pool_set_func(arg1, arg0 + 0x81000000, (void *)Fragment_FreeCallback);
    sizeInRam = ((struct Fragment *)arg1)->sizeInRam; // PORT: was *(u32 *)(arg1 + 0x1C)
    if ((u32)allocationSize < sizeInRam) {
        main_pool_realloc(arg1, sizeInRam);
        Memmap_RelocateFragment(arg0, arg1);
        Port_RegisterArchiveBlob(arg1); // PORT
        return;
    }
    Memmap_RelocateFragment(arg0, arg1);
    Port_RegisterArchiveBlob(arg1); // PORT
    main_pool_realloc(arg1, ((struct Fragment *)arg1)->sizeInRam);
}

/* Relocates fragment arg2 with id arg1 inside sub-pool arg0, then sets the pool's used size to
 * end just past the fragment's sizeInRam.
 * Unreachable in US: only reachable when func_80004A40 receives a non-NULL sub-pool via func_80004B78 -> func_8004DE3C -> unreferenced func_87C03370. */
void Fragment_RelocateAndCommit(S1_MainPoolState* arg0, u32 arg1, S1_Fragment* arg2) {
    Memmap_NormalizeFragmentHeader((struct Fragment *)arg2); // PORT: the header words are big-endian
    arg1 = Port_FragmentSlotOf(arg2, arg1); // PORT
    Memmap_RelocateFragment(arg1, arg2);
    Port_RegisterArchiveBlob(arg2); // PORT
    MainPool_ResetStateToOffset((u8 *)arg0, ((uintptr_t)arg2 + arg2->sizeInRam) - (uintptr_t)arg0->listHeadR);
}

#define RELOCATIONS_SIZE 1
void *Port_FragmentEntry(uintptr_t romStart);
void Port_FragmentLoaded(u32 slot, uintptr_t romStart);
void Port_FragmentRemember(uintptr_t romStart, void *block);
S1_ret_func_80004454 Fragment_Load(s32 arg0, u8* romStart, u8* romEnd) {
    void* addr = Asset_LoadCompressed(romStart, romEnd, 0, 0);

    if (addr != NULL) {
        Fragment_Register(arg0, (S1_Fragment*)addr);
#ifdef PORT_STATIC_FRAGMENTS
        // PORT: fragment code is statically linked (game/src/port_fragments.c): return the C entry, not the image
        Port_FragmentLoaded(Port_FragmentSlotOf(addr, arg0), (uintptr_t)romStart);
        Port_FragmentRemember((uintptr_t)romStart, addr);
        return (S1_ret_func_80004454)Port_FragmentEntry((uintptr_t)romStart);
#endif
    }
    return addr;
}

// PORT: S1_BinArchive is in 4420.h (41B60.c reads archives too)
// PORT: archive headers and file tables are big-endian words; the first holds two u16 (flags, fragment id)
static void BinArchive_SwapHeader(S1_BinArchive *a) {
    u8 *b = (u8 *)a;
    u16 flags = (u16)((b[0] << 8) | b[1]);
    u16 id = (u16)((b[2] << 8) | b[3]);

    a->flags = flags;
    a->fragmentModuleId = id;
    Port_SwapWords((u32 *)a + 1, 3);
}

static void BinArchive_SwapTable(S1_BinArchive *a) {
    Port_SwapWords((u32 *)a + 4, a->num_files * 4);
}

// PORT: for archives the scene loader reads itself (41B60.c's SceneLoader_LoadAnimation)
void BinArchive_SwapHeaderAndTable(S1_BinArchive *a) {
    BinArchive_SwapHeader(a);
    BinArchive_SwapTable(a);
}

// PORT: a file table entry keeps the loaded copy of its file in a 32-bit word: host pointers go through handles
#define PORT_HANDLE_MAX 0x10000
static void *sPortHandlePtrs[PORT_HANDLE_MAX];
static u32 sPortHandleCount = 1;

u32 Port_PtrToHandle(void *p) {
    u32 i;

    if (p == NULL) {
        return 0;
    }
    for (i = sPortHandleCount - 1; i >= 1; i--) {
        if (sPortHandlePtrs[i] == p) {
            return i;
        }
    }
    if (sPortHandleCount >= PORT_HANDLE_MAX) {
        return 0;
    }
    sPortHandlePtrs[sPortHandleCount] = p;
    return sPortHandleCount++;
}

void *Port_HandleToPtr(u32 h) {
    return (h != 0 && h < sPortHandleCount) ? sPortHandlePtrs[h] : NULL;
}

void Port_FixPersHeader(void *h) {
    Port_SwapWords((u32 *)h + 2, 4);
}

void Port_FixPresJpegHeader(void *h) {
    Port_SwapWords((u32 *)h + 2, 2);
}

void *BinArchive_Open(void *romStartArg, void *romEndArg, s32 arg2, s32 arg3) { // PORT: types as in port_types.h
    u8 *romStart = romStartArg;
    u8 *romEnd = romEndArg;
    S1_BinArchive* ret = NULL;
    u32 sp28;
    u32 sp28_2;
    u16* newaddr;

    switch (arg2) {
        case 0:
            newaddr = Asset_LoadCompressed(romStart, romEnd, 0, 0);
            ret = newaddr;
            if (newaddr != NULL) {
                BinArchive_SwapHeader(ret); // PORT
                BinArchive_SwapTable(ret); // PORT
                newaddr[0] |= 1;
            }
            break;

        case 1:
            newaddr = Asset_LoadCompressed(romStart, romStart + 0x20, 0, 0);
            ret = newaddr;
            if (newaddr != NULL) {
                BinArchive_SwapHeader(ret); // PORT
                sp28 = (ret->num_files * 0x10) + 0x10;
                main_pool_try_free(ret);
                newaddr = Asset_LoadCompressed(romStart, romStart + sp28, 0, 0);
                ret = newaddr;
                if (newaddr != NULL) {
                    BinArchive_SwapHeader(ret); // PORT
                    BinArchive_SwapTable(ret); // PORT
                    *newaddr |= 2;
                    if (arg3 == 1) {
                        *newaddr |= 4;
                    }
                }
            }
            break;

        case 2:
            newaddr = Asset_LoadCompressed(romStart, romStart + 0x20, 1, 0);
            ret = newaddr;
            if (newaddr != NULL) {
                BinArchive_SwapHeader(ret); // PORT
                sp28_2 = (ret->num_files * 0x10) + 0x10;
                main_pool_try_free(ret);
                newaddr = Asset_LoadCompressed(romStart, romStart + sp28_2, 1, 0);
                ret = newaddr;
                if (newaddr != NULL) { // PORT
                    BinArchive_SwapHeader(ret);
                    BinArchive_SwapTable(ret);
                }
                if ((newaddr != NULL) && (arg3 == 1)) {
                    *newaddr |= 4;
                }
            }
            break;
    }

    if (ret != NULL) {
        ret->romStart = (u32)(uintptr_t)romStart; // PORT: a ROM offset, which fits
    }

    return ret;
}

/* Frees BinArchive `arg0` from the main pool with main_pool_try_free (the argument register is passed through unchanged; the C prototype omits it).
 * ResourceManager_LoadBootText frees the text archive with it after caching two files. Stadium 1 twin: BinArchive_Free. */
// PORT: the decomp writes these wrappers without parameters; they pass a0..a2 through
void BinArchive_Free(void *archive) {
    main_pool_try_free(archive);
}

struct S1_BinArchive;
struct S1_BinArchiveFile4420;
/* Loads and decompresses file `arg2` of archive `arg1` from ROM (archive romStart + file offset, file size) into the main pool (`arg0` NULL,
 * Asset_LoadCompressed) or sub-pool `arg0` (Asset_LoadCompressedToPool). Returns the loaded data. Stadium 1 twin: BinArchive_LoadFileFromRom. */
// PORT: Asset_LoadCompressedToPool is declared in 4420.h
u8 *BinArchive_LoadFileFromRom(S1_MainPoolState *arg0, struct S1_BinArchive *arg1, struct S1_BinArchiveFile4420 *arg2) {
    UNUSED s32 pad;
    u8 *start;
    u8 *end;
    u8 *result;
    start = (u8 *)(uintptr_t)(*(u32 *)arg2 + *(u32 *)((u8 *)arg1 + 4)); // PORT: ROM offsets
    end = start + *(u32 *)((u8 *)arg2 + 4);
    if (arg0 == NULL) {
        result = Asset_LoadCompressed(start, end, 0, 0);
    } else {
        result = Asset_LoadCompressedToPool(arg0, start, end);
    }
    return result;
}

extern u8 *BinArchive_LoadFileFromRom(S1_MainPoolState *, S1_BinArchive *, S1_BinArchiveFile4420 *);
u8 *func_80004A40(poolState, archive, file_number)
S1_MainPoolState *poolState;
S1_BinArchive *archive;
s32 file_number;
{
    u8 *result;
    UNUSED s32 pad;
    S1_BinArchiveFile4420 *file;
    result = NULL;
    file = (S1_BinArchiveFile4420 *)((u8 *)archive + 0x10 + (file_number * 0x10));
    if ((u32)file_number < archive->num_files) {
        if (archive->flags & 1) {
            result = (u8 *)archive + file->offset;
        } else if (!(archive->flags & 4) && file->cachedPtr != 0) {
            result = Port_HandleToPtr(file->cachedPtr); // PORT: a handle (Port_PtrToHandle)
        } else {
            result = BinArchive_LoadFileFromRom(poolState, archive, file);
            if (result != NULL) {
                if (PORT_BE32(*(u32 *)(result + 8)) == 0x46524147 && PORT_BE32(*(u32 *)(result + 0xC)) == 0x4D454E54) {
                    sPortArchiveBlob = 1; // PORT: see Port_RegisterArchiveBlob
                    if (poolState == NULL) {
                        Fragment_Register(archive->fragmentModuleId, result);
                    } else {
                        Fragment_RelocateAndCommit(poolState, archive->fragmentModuleId, (S1_Fragment *)result);
                    }
                    sPortArchiveBlob = 0;
                }
                file->cachedPtr = Port_PtrToHandle(result); // PORT: was (u32)result
            }
        }
    }
    return result;
}

/* Returns file arg1 of BinArchive arg0, loading it into the main pool if it is not cached
 * (func_80004A40 with no sub-pool). */
void *BinArchive_GetFile(void *arg0, s32 arg1) { // PORT: arg0 is the archive (was s32)
    return func_80004A40(NULL, (S1_BinArchive *)arg0, arg1);
}

/*
 * Calls func_80004A40 with no arguments (the callee takes two; the mismatch is in the original code).
 * Called by ResourceManager_LoadTextureFile (//@src/4CC20.c).
 * Unreachable in US: only called by func_8004DE3C (//@src/4CC20.c), whose only caller func_87C03370 has no callers.
 */
void *func_80004B78(void *poolState, void *archive, s32 file_number) {
    return func_80004A40(poolState, archive, file_number);
}

// PORT: BinFile is defined in 4420.h; cachedPtr holds a handle (Port_PtrToHandle)
void *BinArchive_GetCachedFile(void *archiveArg, s32 file_number) { // PORT: returns the pointer (was s32)
    BinArchive *archive = archiveArg;
    void *result = NULL;
    if ((u32)file_number < archive->num_files) result = Port_HandleToPtr(archive->files[file_number].cachedPtr);
    return result;
}
