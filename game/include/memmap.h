/* PORT: declarations for the memory maps (game/src/2CA0.c), as Stadium 1's src/memmap.h, with host-pointer types.
 * On the N64 the maps hold 32-bit addresses (s32 pairs at D_800CC5B0 and D_800CC630); here they hold host pointers. */
#ifndef MEMMAP_H
#define MEMMAP_H

#include <stddef.h>
#include <stdint.h>

/* MIPS relocation types */
#define R_MIPS_32 2
#define R_MIPS_26 4
#define R_MIPS_HI16 5
#define R_MIPS_LO16 6

struct RelocTable {
    /* 0x00 */ u32 nRelocations;
    /* 0x04 */ u32 relocations[1]; // variable size
};

typedef struct Fragment {
    /* 0x00 */ u32 inst[2];     // "j 0x8xx00020; nop"
    /* 0x08 */ char magic[8];   // "FRAGMENT"
    /* 0x10 */ u32 headerSize;  // typically 0x20
    /* 0x14 */ u32 relocOffset;
    /* 0x18 */ u32 sizeInRom;
    /* 0x1C */ u32 sizeInRam;
    /* 0x20 */ char data[1]; // variable size
} Fragment; // size = 0x20

struct MemoryMap {
    uintptr_t vaddr;
    size_t size;
};
extern struct MemoryMap gSegments[16];
extern struct MemoryMap gFragments[240];

void Memmap_SetSegmentMap(u32 id, uintptr_t vaddr, size_t size);
uintptr_t Memmap_GetSegmentBaseVaddr(u32 id);
uintptr_t Memmap_GetSegmentVaddr(uintptr_t mask);
u32 Memmap_GetSegmentVaddrMask(u32 i, uintptr_t addr);
void Memmap_ClearSegmentMemmap(u32 id);
void Memmap_SetSegments(Gfx** gfxDl);
void Memmap_RelocateFragment(u32 id, void* fragment);
void Memmap_NormalizeFragmentHeader(struct Fragment* f);
void Memmap_SetFragmentMap(u32 id, uintptr_t vaddr, size_t size);
uintptr_t Memmap_GetFragmentBaseVaddr(u32 id);
uintptr_t Memmap_GetFragmentVaddr(uintptr_t addr);
u32 Memmap_GetFragmentVaddrMask(u32 i, uintptr_t addr);
void Memmap_ClearFragmentMemmap(u32 id);
uintptr_t Memmap_GetLoadedFragmentVaddr(uintptr_t addr);

/* game/src/3E40.c: an N64 address (physical, segmented, fragment or KSEG0) as a host pointer */
uintptr_t Util_ConvertAddrToVirtAddr(uintptr_t arg0);

/* Data blobs (models and the like) in a pseudo 32-bit address space (game/src/port_memmap.c, from Stadion) */
u32 Port_RelocateDataBlob(struct Fragment* f);
void Port_VFree(void* host);
void Port_VForgetRange(const void* start, size_t size);
u32 Port_VAlloc(void* host, u32 size, u32 link);
void* Port_VResolve(uintptr_t addr);
int Port_VIsRaw(const void* p);
void* Port_ResolveCode(uintptr_t addr); // game/src/port_fragments.c
u32 Port_VLinkOf(uintptr_t addr);
u32 Port_VAddrOfLink(void* host, u32 linkAddr);
uintptr_t Port_CallBlobEntry(void* frag, s32 a0, s32 a1);
void Port_GfxFlushCache(void);

#endif // MEMMAP_H
