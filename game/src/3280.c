#include "global.h"
#include "3280.h"


// PORT: the main pool with host pointers (declarations in game/include/main_pool.h). On the N64 the pool lives in
// D_800CCDB0 (available at D_800CCDCC, mainState at D_800CCDE0) and a block header is 16 bytes; here the header holds
// host pointers, so every 0x10 offset is sizeof(PoolBlock3280), and the pool is a host struct (after Plethron's
// game/src/memory_main.c, which is the same code in Stadium 1).
static Pool3280 sMainPool3280;
#define POOL3280 sMainPool3280
#define POOL_ALIGN16(v) (((v) + 0xF) & ~(uintptr_t)0xF)
#define POOL_HDR sizeof(PoolBlock3280)

void main_pool_init(void *arg0, void *arg1) {
    POOL3280.start = (PoolBlock3280 *)(POOL_ALIGN16((uintptr_t)arg0) + POOL_HDR);
    POOL3280.end = (PoolBlock3280 *)(POOL_ALIGN16((uintptr_t)arg1 - 0xF) - POOL_HDR);
    POOL3280.available = (uintptr_t)POOL3280.end - (uintptr_t)POOL3280.start;
    POOL3280.mainState = NULL;
    POOL3280.listHeadL = (PoolBlock3280 *)((u8 *)POOL3280.start - POOL_HDR);
    POOL3280.listHeadL->prev = NULL;
    POOL3280.listHeadL->next = NULL;
    POOL3280.listHeadL->func = NULL;
    POOL3280.listHeadL->arg = 0;
    POOL3280.listHeadR = POOL3280.end;
    POOL3280.listHeadR->prev = NULL;
    POOL3280.listHeadR->next = NULL;
    POOL3280.listHeadL->func = NULL;
    POOL3280.listHeadL->arg = 0;
    osCreateMesgQueue(&POOL3280.queue, POOL3280.msgs, 1);
    osSendMesg(&POOL3280.queue, NULL, 0);
}

void *main_pool_alloc_from_pool(u32 arg0, s32 arg1) {
    PoolBlock3280 *newListHead;
    size_t size;
    u8 *result;

    size = POOL_ALIGN16(arg0) + POOL_HDR;
    result = NULL;
    if ((size != 0) && (size <= POOL3280.available)) {
        if (arg1 == 0) {
            POOL3280.available -= size;
            newListHead = (PoolBlock3280 *)((u8 *)POOL3280.listHeadL + size);
            POOL3280.listHeadL->next = newListHead;
            newListHead->prev = POOL3280.listHeadL;
            newListHead->next = NULL;
            newListHead->func = NULL;
            newListHead->arg = 0;
            result = (u8 *)POOL3280.listHeadL + POOL_HDR;
            POOL3280.listHeadL = newListHead;
        } else if (arg1 == 1) {
            POOL3280.available -= size;
            newListHead = (PoolBlock3280 *)((u8 *)POOL3280.listHeadR - size);
            POOL3280.listHeadR->prev = newListHead;
            newListHead->next = POOL3280.listHeadR;
            newListHead->prev = NULL;
            newListHead->func = NULL;
            newListHead->arg = 0;
            POOL3280.listHeadR = newListHead;
            result = (u8 *)newListHead + POOL_HDR;
        }
    }
    if (result != NULL) { // PORT: a reused block is no longer a GPU render target (Stadion's memory_main.c)
        Port_GfxForgetRenderTargets(result, size);
    }
    return result;
}

/* Frees the main pool block at `arg0` and every block allocated after it on
 * the same side, calling their free callbacks when `arg1` is set. Same as
 * Stadium 1's main_pool_free. */
s32 main_pool_free(void *arg0, s32 arg1) {
    PoolBlock3280 *target;
    PoolBlock3280 *block;
    // Callbacks may change the live heads; retain the requested header endpoint.
    target = (PoolBlock3280 *)((u8 *)arg0 - POOL_HDR);
    if (target < POOL3280.listHeadL) {
        do {
            POOL3280.listHeadL = POOL3280.listHeadL->prev;
            if (arg1 != 0 && POOL3280.listHeadL->func != NULL) {
                POOL3280.listHeadL->func((u8 *)POOL3280.listHeadL + POOL_HDR, POOL3280.listHeadL->arg);
            }
            POOL3280.available += (uintptr_t)POOL3280.listHeadL->next - (uintptr_t)POOL3280.listHeadL;
            POOL3280.listHeadL->next = NULL;
        } while (target != POOL3280.listHeadL);
    } else {
        block = POOL3280.listHeadR;
        if (target >= block) {
            while (target >= block) {
                if (arg1 != 0) {
                    if (block->func != NULL) {
                        block->func((u8 *)block + POOL_HDR, block->arg);
                    }
                    block = POOL3280.listHeadR;
                }
                POOL3280.listHeadR = block->next;
                POOL3280.available += (uintptr_t)POOL3280.listHeadR - (uintptr_t)POOL3280.listHeadR->prev;
                POOL3280.listHeadR->prev = NULL;
                block = POOL3280.listHeadR;
            }
        }
    }
// PORT: main_pool_get_available is declared in main_pool.h
}

void *main_pool_alloc_with_func(u32 arg0, s32 arg1, intptr_t arg2, void *arg3) { // PORT: arg2 was s32
    void *result;

    osRecvMesg(&POOL3280.queue, NULL, 1);
    result = main_pool_alloc_from_pool(arg0, arg1);
    if (result != NULL) {
        Port_VForgetRange(result, arg0); // PORT: a reused block is no longer a data blob (port_memmap.c)
        main_pool_set_func(result, arg2, arg3);
    }
    osSendMesg(&POOL3280.queue, NULL, 0);
    return result;
}

void *main_pool_alloc(u32 arg0, s32 arg1) {
    void *result;

    osRecvMesg(&POOL3280.queue, NULL, 1);
    result = main_pool_alloc_from_pool(arg0, arg1);
    if (result != NULL) {
        Port_VForgetRange(result, arg0); // PORT: a reused block is no longer a data blob (port_memmap.c). Not in
                                         // main_pool_alloc_from_pool: main_pool_realloc goes through it in place.
    }
    osSendMesg(&POOL3280.queue, NULL, 0);
    return result;
}

s32 main_pool_try_free(void *arg0) {
    if (arg0 != NULL) {
        osRecvMesg(&POOL3280.queue, NULL, 1);
        main_pool_free(arg0, 1);
        osSendMesg(&POOL3280.queue, NULL, 0);
    }
// PORT: main_pool_get_available is declared in main_pool.h
}

u8 *main_pool_realloc(void *arg0, u32 arg1) {
    PoolBlock3280 *prior = (PoolBlock3280 *)((u8 *)arg0 - POOL_HDR);
    u8 *newaddr = NULL;

    // PORT: a bump state outside the pool (the summary cards' model buffers are host allocations, card_models.c;
    // MainPool_FinalizeAllocation reallocs every loaded model's state) has no block header in front: reading one there
    // goes past the host allocation (a fault on Windows). Only a block of the pool can be the last one.
    if ((u8 *)arg0 < (u8 *)POOL3280.start || (u8 *)arg0 >= (u8 *)POOL3280.end) {
        return NULL;
    }
    osRecvMesg(&POOL3280.queue, NULL, 1);
    if (prior->next == POOL3280.listHeadL) {
        size_t diff = (uintptr_t)prior->next - (uintptr_t)arg0;
        arg1 = (arg1 + 0xF) & ~0xF;
        if ((diff >= arg1) || (POOL3280.available >= (arg1 - diff))) {
            intptr_t savedArg = prior->arg; // PORT: was s32
            PoolFunc3280 savedFunc = prior->func;
            main_pool_free(arg0, 0);
            newaddr = main_pool_alloc_from_pool(arg1, 0);
            main_pool_set_func(newaddr, savedArg, (void *)savedFunc);
        }
    }
    osSendMesg(&POOL3280.queue, 0, 0);
    return newaddr;
}

s32 main_pool_get_available(void) {
    // PORT: D_800CCDCC is POOL3280.available on the N64; the header is larger on the host
    s32 value = (s32)(POOL3280.available - POOL_HDR);

    if (value < 0) {
        value = 0;
    }
    return value;
}

s32 main_pool_push_state(s32 arg0) {
    PoolState3280 *state;
    PoolBlock3280 *listHeadL;
    PoolBlock3280 *listHeadR;
    size_t available;

    osRecvMesg(&POOL3280.queue, NULL, 1);
    available = POOL3280.available;
    listHeadL = POOL3280.listHeadL;
    listHeadR = POOL3280.listHeadR;
    state = main_pool_alloc_from_pool(sizeof(PoolState3280), 0);
    if (state != NULL) {
        ((PoolBlock3280 *)((u8 *)state - POOL_HDR))->arg = arg0;
        state->prev = POOL3280.mainState;
        state->freeSpace = available;
        state->listHeadL = listHeadL;
        state->listHeadR = listHeadR;
        POOL3280.mainState = state; // PORT: D_800CCDE0
    }
    osSendMesg(&POOL3280.queue, NULL, 0);
    return main_pool_get_available(); // PORT: the MIPS ends with this call (v0); the decomp dropped it
}

/* Restore through the requested checkpoint tag; zero pops one checkpoint. */
s32 main_pool_pop_state(s32 arg0) {
    PoolState3280 *state;
    PoolBlock3280 *list_head_l;
    PoolBlock3280 *list_head_r;
    PoolBlock3280 *block;

    osRecvMesg(&POOL3280.queue, NULL, 1);
    do {
        state = POOL3280.mainState;
        list_head_l = state->listHeadL;
        list_head_r = state->listHeadR;
        POOL3280.available = state->freeSpace;
        POOL3280.mainState = state->prev;
        if (arg0 == 0) {
            break;
        }
        /* Inspect the allocation header's tag. */
        if (arg0 == ((PoolBlock3280 *)((u8 *)state - POOL_HDR))->arg) {
            break;
        }
    } while (POOL3280.mainState != NULL);
    block = POOL3280.listHeadR;
    while (block < list_head_r) {
        if (block->func != NULL) {
            block->func((u8 *)block + POOL_HDR, block->arg);
        }
        block = block->next;
    }
    block = POOL3280.listHeadL->prev;
    while (block != NULL && block >= list_head_l) { // PORT: NULL ends the list (the N64 compared it as 0 < any address)
        if (block->func != NULL) {
            block->func((u8 *)block + POOL_HDR, block->arg);
        }
        block = block->prev;
    }
    POOL3280.listHeadL = list_head_l;
    POOL3280.listHeadR = list_head_r;
    osSendMesg(&POOL3280.queue, NULL, 0);
    return main_pool_get_available(); // PORT: the MIPS ends with this call (v0); the decomp dropped it
}

u8 *main_pool_search(uintptr_t arg0, s32 *arg1) {
    PoolBlock3280 *node;
    PoolBlock3280 *otherNode;

    node = POOL3280.listHeadL->prev;
    while (node != NULL) {
        s32 isAddrLater = (arg0 >= (uintptr_t)((u8 *)node + POOL_HDR));
        otherNode = node->next;
        if (isAddrLater && (arg0 < (uintptr_t)otherNode)) {
            if (arg1 != NULL) {
                *arg1 = (s32)node->arg;
            }
            return (u8 *)node + POOL_HDR;
        }
        node = node->prev;
    }
    node = POOL3280.listHeadR;
    otherNode = node->next;
    while (otherNode != NULL) {
        s32 isAddrLater = (arg0 >= (uintptr_t)((u8 *)node + POOL_HDR));
        if (isAddrLater && (arg0 < (uintptr_t)otherNode)) {
            if (arg1 != NULL) {
                *arg1 = (s32)node->arg;
            }
            return (u8 *)node + POOL_HDR;
        }
        otherNode = (node = otherNode)->next;
    }
    return NULL;
}

u8 *main_pool_set_func(void *arg0, intptr_t arg1, void *arg2) { // PORT: arg1 was s32
    PoolBlock3280 *node = (PoolBlock3280 *)((u8 *)arg0 - POOL_HDR);

    node->func = (PoolFunc3280)arg2;
    node->arg = arg1;
    return (u8 *)node;
}

// The bytes from the block to the next block's header (on the N64: the next pointer at -0xC minus the block)
s32 MainPool_GetAllocationSize(void *arg0) {
    PoolBlock3280 *node = (PoolBlock3280 *)((u8 *)arg0 - POOL_HDR);

    return (s32)((uintptr_t)node->next - (uintptr_t)arg0);
}

u8 *func_80002DF0(void) {
    return (u8 *)&POOL3280; // PORT: D_800CCDB0
}

// PORT: segment maps record "distance to the end of the pool" as their size, which spans unrelated later
// allocations. The block header knows where this block really ends (the next header sits right after its data).
size_t Port_PoolBlockSize(void *data) {
    PoolBlock3280 *node = (PoolBlock3280 *)((u8 *)data - POOL_HDR);

    if ((uintptr_t)data < (uintptr_t)POOL3280.start || (uintptr_t)data >= (uintptr_t)POOL3280.end) {
        return 0;
    }
    if (node->next != NULL && (uintptr_t)node->next > (uintptr_t)data) {
        return (uintptr_t)node->next - (uintptr_t)data;
    }
    return 0; // newest block: size unknown
}
