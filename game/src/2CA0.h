#ifndef _2CA0_H_
#define _2CA0_H_

#include "global.h"

/* MIPS relocation types processed by Memmap_RelocateFragment. */
#define R_MIPS_32 2
#define R_MIPS_26 4
#define R_MIPS_HI16 5
#define R_MIPS_LO16 6

// PORT: struct MemoryMap (base virtual address and byte size of one RDP segment or loaded fragment slot) is in memmap.h, host-sized

/* Leading header of a dynamically loaded fragment binary ("FRAGMENT"). */
typedef struct MemmapFragment {
    /* 0x00 */ u32 inst[2];
    /* 0x08 */ char magic[8];
    /* 0x10 */ u32 headerSize;
    /* 0x14 */ u32 relocOffset;
    /* 0x18 */ u32 sizeInRom;
    /* 0x1C */ u32 sizeInRam;
    /* 0x20 */ char data[1];
} MemmapFragment; // size = 0x20

/* Relocation table appended at fragment + fragment->relocOffset before BSS zeroing. */
typedef struct MemmapRelocTable {
    /* 0x00 */ u32 nRelocations;
    /* 0x04 */ u32 relocations[1];
} MemmapRelocTable;

// PORT: gSegments (D_800CC5B0) and gFragments (D_800CC630) are declared in memmap.h

/* Function prototypes */
// PORT: Memmap_GetSegmentVaddr is declared in memmap.h
// PORT: Memmap_GetSegmentVaddrMask is declared in memmap.h
// PORT: Memmap_SetSegments is declared in memmap.h
// PORT: Memmap_RelocateFragment is declared in memmap.h
// PORT: Memmap_GetFragmentVaddrMask is declared in memmap.h
// PORT: Memmap_GetLoadedFragmentVaddr is declared in memmap.h
// PORT: Memmap_GetFragmentVaddr is declared in memmap.h

#endif // _2CA0_H_
