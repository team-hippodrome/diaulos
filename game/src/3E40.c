#include "global.h"
#include "3E40.h"
#include "3280.h"
#include "4420.h"
#include "95C0.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 StageContext_IsHighResolution(void);



// PORT: Memmap_GetFragmentVaddr is declared in memmap.h
// PORT: Memmap_GetSegmentVaddr is declared in memmap.h
u32 func_8000339C(void);
/* PORT: Port_VResolve is declared in memmap.h */ // PORT: game/src/port_memmap.c
int Port_SlotIsDataBlob(u32 slot); // PORT: game/src/port_fragments.c
void *Lift_Resolve(u32 addr); /* Converts a physical, KSEG0/KSEG1 or fragment address to its virtual address;
 * 0 for an invalid one. Same as Stadium 1's Util_ConvertAddrToVirtAddr. */
// PORT: src/port/data_lift.c
// PORT: resolves an N64 address (physical, segmented, fragment or KSEG0) to a host pointer; uintptr_t (was u32). A
// host pointer, which is above 4 GB (Port_ReserveLowAddressSpace), is returned as it is.
uintptr_t Util_ConvertAddrToVirtAddr(uintptr_t arg0) {
    u32 sp18;
    uintptr_t var_v1;

    if (arg0 > 0xFFFFFFFFu) {
        return arg0;
    }
    // PORT: N64 addresses of data the port keeps elsewhere, in the order the display list translator resolves them
    // (src/port/gfx_translate.cpp): relocated data blobs, loaded data-only fragments, then lifted data and code.
    if (Port_VResolve(arg0) != NULL) {
        return (uintptr_t)Port_VResolve(arg0);
    }
    if (arg0 >= 0x81000000U && arg0 < 0x90000000U && Port_SlotIsDataBlob(((arg0 & 0x0FF00000) >> 20) - 0x10)) {
        return Memmap_GetFragmentVaddr(arg0);
    }
    if (arg0 >= 0x80000000U && (uintptr_t)Lift_Resolve((u32)arg0) > 0xFFFFFFFFu) {
        return (uintptr_t)Lift_Resolve((u32)arg0);
    }
    sp18 = 0;
    var_v1 = sp18;
    if (arg0 < func_8000339C()) {
        var_v1 = arg0 | 0x80000000;
    } else if (arg0 < 0x10000000U) {
        var_v1 = Memmap_GetSegmentVaddr(arg0);
    } else if ((arg0 >= 0x81000000U) && (arg0 < 0x90000000U)) {
        var_v1 = Memmap_GetFragmentVaddr(arg0);
    } else if ((arg0 >= 0x80000000U) && (arg0 < (u32)(func_8000339C() + 0x80000000))) {
        var_v1 = arg0;
    }
    return var_v1;
}


void Util_Memcpy(u32 *dst, const u32 *src, s32 wordCount) {
    while (wordCount-- > 0) {
        *dst++ = *src++;
    }
}

// PORT: main_pool_init is declared in main_pool.h
// PORT: mem_pool_try_init is declared in main_pool.h
extern u32 D_800871F0;
extern u32 D_800871F4;
extern unsigned char gPortHeap[96 * 1024 * 1024]; // PORT: src/port/stubs.c
void Util_InitMainPools(void) {
    s32 size = osGetMemSize();
    D_800871F0 = size - 0x400000;
    D_800871F4 = size;
    // PORT: the pool spans RDRAM from the end of .bss (D_80134470) to the end of memory on the N64; the host has no
    // fixed RDRAM, so it is carved out of a static arena (src/port/stubs.c), as in Stadion and Plethron
    main_pool_init(gPortHeap, gPortHeap + sizeof(gPortHeap));
    Dma_InitializeCompletionQueue();
    D_800CCDF0 = mem_pool_try_init(0x10000, 0);
}

extern u32 D_800871F4; u32 func_8000339C(void) { return D_800871F4; }

#ifndef VERSION_JP
extern u32 D_800871F0; u32 func_800033A8(void) { return D_800871F0; }
#endif


struct MemPool3A00;
// PORT: mem_pool_alloc is declared in main_pool.h
void *Util_Malloc(s32 arg0) {
    return mem_pool_alloc(D_800CCDF0, arg0);
}


// PORT: mem_pool_free is declared in main_pool.h
void Util_Free(void *arg0) { // PORT: an address (was s32)
    mem_pool_free(D_800CCDF0, arg0);
}

void Util_DrawRect(Gfx** dlist, s32 ulx, s32 lrx, u16 color) {
    s32 uly = 15;
    s32 lry = 17;
    Gfx* gfx = *dlist;

    if (StageContext_IsHighResolution() != 0) {
        ulx <<= 1;
        lrx <<= 1;
        uly <<= 1;
        lry <<= 1;
    }

    gDPPipeSync(gfx++);
    gDPSetFillColor(gfx++, color << 16 | color);
    gDPFillRectangle(gfx++, ulx, uly, lrx, lry);
    *dlist = gfx;
}

// PORT: Pool3280 is declared in main_pool.h

// PORT: func_80002DF0 is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h

/* Debug overlay: draws the main pool's layout (left and right allocations and
 * free space) as bars, one pixel per 32 KiB.
 * pj64 (Dec 20 hunt on a382167): verified rendering MEM(4M)/MEM(8M) bars by enabling profiler flags D_80087230 and D_80087234 in RAM. */
void MainPool_DrawUsageBar(Gfx **dlist) {
    Pool3280 *pool;
    s32 sp58;
    s32 sp54;

    pool = func_80002DF0();
    sp58 = main_pool_get_available() - D_800871F0;
    sp54 = main_pool_get_available();

    if (sp58 >= 0) {
        s32 pad;
        s32 start;
        s32 listHeadL;
        s32 listHeadR;
        s32 end;

        start = ((PORT_PHYS(pool->start)) >> 15) + 30;
        listHeadL = ((PORT_PHYS(pool->listHeadL)) >> 15) + 30;
        listHeadR = (((PORT_PHYS(pool->listHeadR)) - D_800871F0) >> 15) + 30;
        end = (((PORT_PHYS(pool->end)) - D_800871F0) >> 15) + 30;

        Util_DrawRect(dlist, 30, start, 0xFBCB);
        Util_DrawRect(dlist, start, listHeadL, 0xFFCB);
        Util_DrawRect(dlist, listHeadL, listHeadR, 0x2ABF);
        Util_DrawRect(dlist, listHeadR, end, 0xFFCB);
        HAL_Printf(30, 20, D_800A1800, sp58, sp58 / 1024);
    } else {
        s32 pad;
        s32 start;
        s32 listHeadL;
        s32 listHeadR;
        s32 end;

        start = ((PORT_PHYS(pool->start)) >> 15) + 30;
        listHeadL = ((PORT_PHYS(pool->listHeadL)) >> 15) + 30;
        listHeadR = (((PORT_PHYS(pool->listHeadR)) - D_800871F0) >> 15) + 30;
        end = (((PORT_PHYS(pool->end)) - D_800871F0) >> 15) + 30;

        Util_DrawRect(dlist, 30, start, 0xFBCB);
        Util_DrawRect(dlist, start, listHeadR, 0xFFCB);
        Util_DrawRect(dlist, listHeadR, listHeadL, 0xF94B);
        Util_DrawRect(dlist, listHeadL, end, 0xFFCB);
        HAL_Printf(30, 20, D_800A1818, -sp58, -sp58 / 1024);
    }

    if (D_800871F0 != 0) {
        if (sp54 >= 0) {
            HAL_Printf(30, 30, D_800A1830, sp54, sp54 / 1024);
        } else {
            HAL_Printf(30, 30, D_800A1848, -sp54, -sp54 / 1024);
        }
    }
}

void Util_Memclear(u64 *dest, u32 size) {
    while (size-- > 0) {
        *(dest++) = -1;
    }
}

s32 Util_CheckStubMemArea(u64 *ptr) {
    s32 ret = 0;
    while (*(ptr++) == 0x8040000080400000ULL) {
        ret++;
    }
    return ret * sizeof(*ptr);
}
