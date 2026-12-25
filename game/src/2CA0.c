#include "global.h"
#include "2CA0.h"
extern void _bzero(void *, s32);

// PORT: the segment and fragment maps hold host pointers. On the N64 they are s32 pairs at D_800CC5B0 (16 segments)
// and D_800CC630 (240 fragments); the port keeps its own typed tables (game/include/memmap.h), and the code below is
// the decomp's with uintptr_t addresses, following Stadium 1's src/memmap.c, which this file matches.
struct MemoryMap gSegments[16];
struct MemoryMap gFragments[240];

void Memmap_SetSegmentMap(u32 id, uintptr_t vaddr, size_t size) {
    // PORT: translated display lists depend on these maps. Menus set the same map again every frame: only a change
    // flushes them
    if (gSegments[id].vaddr != vaddr || gSegments[id].size != size) {
        Port_GfxFlushCache();
    }
    gSegments[id].vaddr = vaddr;
    gSegments[id].size = size;
}

uintptr_t Memmap_GetSegmentBaseVaddr(u32 id) {
    return gSegments[id].vaddr;
}

uintptr_t Memmap_GetSegmentVaddr(uintptr_t mask) {
    if ((mask >> 0x1C) == 0) {
        u32 id = (mask & 0x0F000000) >> 0x18;
        u32 value = mask & 0x00FFFFFF;
        if (gSegments[id].vaddr != 0) {
            mask = gSegments[id].vaddr + value;
        }
    }
    return mask;
}

u32 Memmap_GetSegmentVaddrMask(u32 i, uintptr_t addr) {
    struct MemoryMap* entry = &gSegments[i];
    size_t offset = addr - entry->vaddr;

    if (offset >= entry->size) {
        return 0;
    }
    return (i << 24) | offset;
}

void Memmap_ClearSegmentMemmap(u32 id) {
    Port_GfxFlushCache(); // PORT: translated display lists depend on these maps
    gSegments[id].vaddr = 0;
    gSegments[id].size = 0;
}

void Memmap_SetSegments(Gfx **gdl_p) {
    Gfx *gdl;
    u32 segment;

    gdl = *gdl_p;
    for (segment = 0; segment < 16; segment++) {
        gSPSegment(gdl++, segment, gSegments[segment].vaddr); // PORT: the full host pointer, not a physical address
    }
    *gdl_p = gdl;
}

void Memmap_RelocateFragment(u32 id, void *fragmentArg) {
    struct Fragment *fragment = fragmentArg;
    u32 is_lo_neg;
    u32 *luiRefs[32];
    u32 luiVals[32];
    u32 *lui_inst_ref;
    u32 *reloc_data_p;
    u32 reloc_size;
    struct RelocTable *reloc_info;
    UNUSED u32 relocOffset;
    u32 reloc;
    u32 temp_v0_5;
    u32 i;
    u32 *regValP;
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
                luiRefs[(*reloc_data_p >> 0x10) & 0x1F] = reloc_data_p;
                luiVals[(*reloc_data_p >> 0x10) & 0x1F] = *reloc_data_p;
                break;
            case R_MIPS_LO16:
                lui_inst_ref = luiRefs[(*reloc_data_p >> 0x15) & 0x1F];
                regValP = &luiVals[(*reloc_data_p >> 0x15) & 0x1F];

                temp_v0_5 = Memmap_GetFragmentVaddr((*regValP << 0x10) + (s16)*reloc_data_p);
                is_lo_neg = (temp_v0_5 & 0x8000) ? 1 : 0;
                *lui_inst_ref = (*lui_inst_ref & 0xFFFF0000) | ((temp_v0_5 >> 16) + is_lo_neg);
                *reloc_data_p = (*reloc_data_p & 0xFFFF0000) | (temp_v0_5 & 0xFFFF);
                break;
        }
    }
    if (reloc_size != 0) {
        bzero((void *)((uintptr_t)fragment->relocOffset + (uintptr_t)fragment), reloc_size);
    }
    osWritebackDCache(fragment, fragment->sizeInRam);
}

void Memmap_SetFragmentMap(u32 id, uintptr_t vaddr, size_t size) {
    if (id >= 240) { // PORT: guard the host table
        return;
    }
    Port_GfxFlushCache(); // PORT: translated display lists depend on these maps
    gFragments[id].vaddr = vaddr;
    gFragments[id].size = size;
    Port_XcheckFragmentMapped(id); // PORT: mini-game cross-check (src/port/xcheck.c)
}

uintptr_t Memmap_GetFragmentBaseVaddr(u32 id) {
    return gFragments[id].vaddr;
}

uintptr_t Memmap_GetFragmentVaddr(uintptr_t addr) {
    if ((addr >= 0x81000000U) && (addr < 0x90000000U)) {
        u32 index = ((addr & 0x0FF00000) >> 0x14) - 0x10;
        u32 value = addr & 0xFFFFF;

        if (gFragments[index].vaddr != 0) {
            addr = gFragments[index].vaddr + value;
        }
    }
    return addr;
}

u32 Memmap_GetFragmentVaddrMask(u32 i, uintptr_t addr) {
    struct MemoryMap *entry = &gFragments[i];
    size_t offset = addr - entry->vaddr;

    if (offset >= entry->size) {
        return 0;
    }
    return (((i + 0x10) << 20) | 0x80000000) | offset;
}

void Memmap_ClearFragmentMemmap(u32 id) {
    Port_GfxFlushCache(); // PORT: translated display lists depend on these maps
    gFragments[id].vaddr = 0;
    gFragments[id].size = 0;
}

uintptr_t Memmap_GetLoadedFragmentVaddr(uintptr_t addr) {
    struct MemoryMap *fraglist;
    s32 i;

    for (i = 0, fraglist = gFragments; i < 0xF0; i++, fraglist++) {
        if (addr >= fraglist->vaddr) {
            size_t diff = addr - fraglist->vaddr;
            if (diff < fraglist->size) {
                return ((i + 0x10) << 0x14) | 0x80000000 | diff;
            }
        }
    }
    return 0;
}
