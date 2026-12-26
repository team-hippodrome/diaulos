#include "global.h"
#include "2CA0.h"
extern void _bzero(void *, s32);

// PORT: the segment and fragment maps hold host pointers. On the N64 they are s32 pairs at D_800CC5B0 (16 segments)
// and D_800CC630 (240 fragments); the port keeps its own typed tables (game/include/memmap.h), and the code below is
// the decomp's with uintptr_t addresses, following Stadium 1's src/memmap.c, which this file matches.
struct MemoryMap gSegments[16];
struct MemoryMap gFragments[240];

/* Sets the base virtual address and byte size for RDP segment slot id (0..15). */
void Memmap_SetSegmentMap(u32 id, uintptr_t vaddr, size_t size) {
    // PORT: translated display lists depend on these maps. Menus set the same map again every frame: only a change
    // flushes them
    if (gSegments[id].vaddr != vaddr || gSegments[id].size != size) {
        Port_GfxFlushCache();
    }
    gSegments[id].vaddr = vaddr;
    gSegments[id].size = size;
}

/* Returns the base virtual address registered for RDP segment slot id (0..15). */
uintptr_t Memmap_GetSegmentBaseVaddr(u32 id) {
    return gSegments[id].vaddr;
}

/* Resolves a segmented address (0x0YZZZZZZ: nibble 7 must be 0, nibble 6 is segment id,
 * low 24 bits are byte offset) to its mapped RAM virtual address when that segment is set. */
uintptr_t Memmap_GetSegmentVaddr(uintptr_t mask) {
    if ((mask >> 0x1C) == 0) {
        u32 id = (mask & 0x0F000000) >> 0x18;
        u32 offset = mask & 0x00FFFFFF;
        if (gSegments[id].vaddr != 0) {
            mask = gSegments[id].vaddr + offset;
        }
    }
    return mask;
}

/* Converts a RAM virtual address addr inside segment slot id into its segmented bitmask
 * (id << 24 | offset), or returns 0 if addr falls outside the mapped range. */
u32 Memmap_GetSegmentVaddrMask(u32 i, uintptr_t addr) {
    struct MemoryMap* entry = &gSegments[i];
    size_t offset = addr - entry->vaddr;

    if (offset >= entry->size) {
        return 0;
    }
    return (i << 24) | offset;
}

/* Clears the base virtual address and byte size of RDP segment slot id. */
void Memmap_ClearSegmentMemmap(u32 id) {
    Port_GfxFlushCache(); // PORT: translated display lists depend on these maps
    gSegments[id].vaddr = 0;
    gSegments[id].size = 0;
}

/* Emits 16 gSPSegment commands onto *gdl_p binding each RDP segment 0..15 to the physical
 * address of gSegments[segment].base. */
void Memmap_SetSegments(Gfx **gdl_p) {
    Gfx *gdl;
    u32 segment;

    gdl = *gdl_p;
    for (segment = 0; segment < 16; segment++) {
        gSPSegment(gdl++, segment, gSegments[segment].vaddr); // PORT: the full host pointer, not a physical address
    }
    *gdl_p = gdl;
}

/* Registers fragment in gFragments[id], patches all R_MIPS_32/26/HI16/LO16 relocations in
 * place from its trailing MemmapRelocTable, zeroes the relocation table / BSS tail, and
 * flushes the data cache so the relocated fragment can be executed. */
void Memmap_RelocateFragment(u32 id, void *fragmentArg) {
    struct Fragment *fragment = fragmentArg;
    u32 is_lo_neg;
    u32 *lui_refs[32];
    u32 lui_vals[32];
    u32 *lui_inst_ref;
    u32 *reloc_data_p;
    u32 reloc_size;
    struct RelocTable *reloc_info;
    UNUSED u32 relocOffset;
    u32 reloc;
    u32 reloc_vaddr;
    u32 i;
    u32 *reg_val_p;
    UNUSED s32 pad;

    Memmap_NormalizeFragmentHeader(fragment); // PORT: the header words are big-endian until swapped once
    relocOffset = fragment->relocOffset;
    reloc_size = fragment->sizeInRam - fragment->relocOffset;
    reloc_info = (struct RelocTable *)((uintptr_t)fragment->relocOffset + (uintptr_t)fragment);

    osInvalICache(fragment, fragment->sizeInRam);
    osInvalDCache(fragment, fragment->sizeInRam);
    Memmap_SetFragmentMap(id, (uintptr_t)fragment, fragment->sizeInRam);
#ifdef PORT_STATIC_FRAGMENTS
    // PORT: fragment code is linked into the executable, so there is nothing to relocate. The image stays as loaded
    // (data blobs are read from it; their words still hold link-time addresses).
    return;
#endif

    for (i = 0; i < reloc_info->nRelocations; i++) {
        reloc = reloc_info->relocations[i];
        reloc_data_p = (u32 *)((reloc & 0xFFFFFF) + (uintptr_t)fragment);

        switch ((reloc & 0x7F000000) >> 24) {
            case R_MIPS_32:
                *reloc_data_p = Memmap_GetFragmentVaddr(*reloc_data_p);
                break;
            case R_MIPS_26:
                *reloc_data_p =
                    (((u32)(Memmap_GetFragmentVaddr(((*reloc_data_p * 4) & 0x0FFFFFFC) + 0x80000000) & 0x0FFFFFFF) >> 2) |
                     (*reloc_data_p & 0xFC000000));
                break;
            case R_MIPS_HI16:
                lui_refs[(*reloc_data_p >> 0x10) & 0x1F] = reloc_data_p;
                lui_vals[(*reloc_data_p >> 0x10) & 0x1F] = *reloc_data_p;
                break;
            case R_MIPS_LO16:
                lui_inst_ref = lui_refs[(*reloc_data_p >> 0x15) & 0x1F];
                reg_val_p = &lui_vals[(*reloc_data_p >> 0x15) & 0x1F];

                reloc_vaddr = Memmap_GetFragmentVaddr((*reg_val_p << 0x10) + (s16)*reloc_data_p);
                is_lo_neg = (reloc_vaddr & 0x8000) ? 1 : 0;
                *lui_inst_ref = (*lui_inst_ref & 0xFFFF0000) | ((reloc_vaddr >> 16) + is_lo_neg);
                *reloc_data_p = (*reloc_data_p & 0xFFFF0000) | (reloc_vaddr & 0xFFFF);
                break;
        }
    }
    if (reloc_size != 0) {
        bzero((void *)((uintptr_t)fragment->relocOffset + (uintptr_t)fragment), reloc_size);
    }
    osWritebackDCache(fragment, fragment->sizeInRam);
}

/* Sets the base virtual address and byte size for loaded fragment slot id (0..239). */
void Memmap_SetFragmentMap(u32 id, uintptr_t vaddr, size_t size) {
    if (id >= 240) { // PORT: guard the host table
        return;
    }
    Port_GfxFlushCache(); // PORT: translated display lists depend on these maps
    gFragments[id].vaddr = vaddr;
    gFragments[id].size = size;
    Port_XcheckFragmentMapped(id); // PORT: mini-game cross-check (src/port/xcheck.c)
}

/* Returns the base virtual address registered for loaded fragment slot id (0..239). */
uintptr_t Memmap_GetFragmentBaseVaddr(u32 id) {
    return gFragments[id].vaddr;
}

/* Resolves a nominal fragment address in [0x81000000, 0x90000000) (slot = ((addr >> 20) & 0xFF) - 0x10,
 * offset = addr & 0xFFFFF) to its relocated RAM virtual address when that slot is loaded. */
uintptr_t Memmap_GetFragmentVaddr(uintptr_t addr) {
    if ((addr >= 0x81000000U) && (addr < 0x90000000U)) {
        u32 id = ((addr & 0x0FF00000) >> 0x14) - 0x10;
        u32 offset = addr & 0xFFFFF;

        if (gFragments[id].vaddr != 0) {
            addr = gFragments[id].vaddr + offset;
        }
    }
    return addr;
}

/* Converts a RAM virtual address addr inside fragment slot id into its nominal fragment
 * address (0x80000000 | ((id + 0x10) << 20) | offset), or returns 0 if out of bounds. */
u32 Memmap_GetFragmentVaddrMask(u32 i, uintptr_t addr) {
    struct MemoryMap *entry = &gFragments[i];
    size_t offset = addr - entry->vaddr;

    if (offset >= entry->size) {
        return 0;
    }
    return (((i + 0x10) << 20) | 0x80000000) | offset;
}

/* Clears the base virtual address and byte size of fragment slot id. */
void Memmap_ClearFragmentMemmap(u32 id) {
    Port_GfxFlushCache(); // PORT: translated display lists depend on these maps
    gFragments[id].vaddr = 0;
    gFragments[id].size = 0;
}

/* Searches all 240 fragment slots in gFragments for one containing RAM address addr and
 * returns its nominal fragment address (0x80000000 | ((id + 0x10) << 20) | diff), or 0 if none matches. */
uintptr_t Memmap_GetLoadedFragmentVaddr(uintptr_t addr) {
    struct MemoryMap *frag_list;
    s32 i;

    for (i = 0, frag_list = gFragments; i < 0xF0; i++, frag_list++) {
        if (addr >= frag_list->vaddr) {
            size_t diff = addr - frag_list->vaddr;
            if (diff < frag_list->size) {
                return ((i + 0x10) << 0x14) | 0x80000000 | diff;
            }
        }
    }
    return 0;
}
