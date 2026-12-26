#include "global.h"
#include "3A00.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)



// PORT: the memory pools carved from the main pool, with host pointers (declarations in game/include/main_pool.h,
// after Plethron's game/src/memory.c and main_pool.c, which are the same code in Stadium 1). On the N64 their headers
// are views with 32-bit pointers (a pool's first free block overlaps its free list's size word at 0x28; a bump state's
// fields are words at 0x0..0xC); here each has a host struct and the data starts after it.

void *mem_pool_try_init(u32 arg0, s32 arg1) {
    void *block;
    void *result = NULL; // PORT: the N64 returns an uninitialized register when the allocation fails

    arg0 = (arg0 + 3) & ~3;
    block = main_pool_alloc(arg0, arg1);
    if (block != NULL) {
        result = mem_pool_init(block, arg0);
    }
    return result;
}

void *mem_pool_init(void *arg0, s32 arg1) {
    MemPool3A00 *pool = arg0;
    MemoryBlock *first = (MemoryBlock *)(pool + 1); // port_lint: ok n64_offset (the block after the header; the size above uses sizeof(MemPool3A00) too)
    s32 size = (arg1 & ~3) - (s32)sizeof(MemPool3A00);

    pool->available = size;
    pool->firstBlock = first;
    pool->freeList.next = first;
    pool->freeList.size = 0;
    first->next = NULL;
    first->size = size;
    osCreateMesgQueue(&pool->queue, pool->msgs, 1);
    osSendMesg(&pool->queue, NULL, 0);
    return pool;
}

void *mem_pool_alloc(void *pool, s32 size) {
    MemPool3A00 *node = pool;
    MemoryBlock *free_block;
    void *addr;

    osRecvMesg(&node->queue, NULL, 1);

    addr = NULL;
    size = ((size + 3) & ~3) + sizeof(MemoryBlock);
    free_block = &node->freeList;

    while (free_block->next != NULL) {
        if (free_block->next->size >= (u32)size) {
            addr = (u8 *)free_block->next + sizeof(MemoryBlock);
            if (free_block->next->size - size <= sizeof(MemoryBlock)) {
                free_block->next = free_block->next->next;
            } else {
                MemoryBlock *new_block = (MemoryBlock *)((u8 *)free_block->next + size);
                new_block->size = free_block->next->size - size;
                new_block->next = free_block->next->next;
                free_block->next->size = size;
                free_block->next = new_block;
            }
            break;
        }
        free_block = free_block->next;
    }
    osSendMesg(&node->queue, 0, 0);
    if (addr != NULL) { // PORT: a reused block is no longer a GPU render target (as main_pool_alloc_from_pool)
        Port_GfxForgetRenderTargets(addr, size);
        Port_VForgetRange(addr, size); // PORT: nor a data blob (port_memmap.c)
    }
    return addr;
}

void mem_pool_free(void *poolArg, void *addr) {
    MemPool3A00 *pool = poolArg;
    MemoryBlock *block;
    MemoryBlock *freeList;

    if (addr != NULL) {
        osRecvMesg(&pool->queue, NULL, 1);
        block = (MemoryBlock *)((u8 *)addr - sizeof(MemoryBlock));
        freeList = pool->freeList.next;
        if (pool->freeList.next == NULL) {
            pool->freeList.next = block;
            block->next = NULL;
        } else if (block < pool->freeList.next) {
            if ((uintptr_t)pool->freeList.next == ((uintptr_t)block + block->size)) {
                block->size += freeList->size;
                block->next = freeList->next;
                pool->freeList.next = block;
            } else {
                block->next = pool->freeList.next;
                pool->freeList.next = block;
            }
        } else {
            while (freeList->next != NULL) {
                if (freeList < block && block < freeList->next) {
                    break;
                }
                freeList = freeList->next;
            }
            if (((uintptr_t)freeList + freeList->size) == (uintptr_t)block) {
                freeList->size += block->size;
                block = freeList;
            } else {
                block->next = freeList->next;
                freeList->next = block;
            }
            if (block->next != NULL && (uintptr_t)block->next == ((uintptr_t)block + block->size)) {
                block->size = block->size + block->next->size;
                block->next = block->next->next;
            }
        }
        osSendMesg(&pool->queue, NULL, 0);
    }
}

// Bump states: freeSpace is the room, used the bytes handed out, base the data start and bump the next free byte
void *MainPool_AllocState(s32 arg0, s32 arg1) {
    void *block;
    void *result = NULL;

    arg0 = (arg0 + 3) & ~3;
    block = main_pool_alloc(arg0, arg1);
    if (block != NULL) {
        result = MainPool_InitState(block, arg0);
    }
    return result;
}

#define ALIGN16(val) (((val) + 0xFu) & ~0xFu)
void MainPool_FinalizeAllocation(void *arg0) {
    BumpState3A00 *state = arg0;
    s32 size = ALIGN16((u32)state->used + sizeof(BumpState3A00));

    main_pool_realloc(state, size);
    state->freeSpace = size - (s32)sizeof(BumpState3A00);
}

void *MainPool_InitState(void *arg0, s32 arg1) {
    BumpState3A00 *state = arg0;
    u8 *ptr = (u8 *)(state + 1); // port_lint: ok n64_offset (the memory after the header; the size below uses sizeof(BumpState3A00) too)

    state->used = 0;
    state->freeSpace = (arg1 & ~3) - (s32)sizeof(BumpState3A00);
    state->base = ptr;
    state->bump = ptr;
    return state;
}

void *MainPool_AllocAligned(void *arg0, s32 arg1, s32 arg2) {
    BumpState3A00 *state = arg0;
    uintptr_t prev = (uintptr_t)state->bump;
    uintptr_t aligned;
    s32 used;
    void *ret = NULL;

    if (arg2 > 0) {
        aligned = (prev + arg2 - 1) & ~(uintptr_t)(arg2 - 1);
    } else {
        aligned = prev;
    }
    used = (s32)(aligned - prev) + arg1;
    if (used > 0) {
        uintptr_t newUsed = state->used + used;
        if ((uintptr_t)(s64)state->freeSpace >= newUsed) {
            ret = (void *)aligned;
            state->bump += used;
            state->used = newUsed;
        }
    }
    return ret;
}

void MainPool_ResetStateToOffset(void *arg0, s32 arg1) {
    BumpState3A00 *state = arg0;

    if (state->freeSpace >= arg1) {
        state->used = arg1;
        state->bump = state->base + arg1;
    }
}

void MainPool_ResetState(void *arg0) {
    BumpState3A00 *state = arg0;
    u8 *ptr = (u8 *)(state + 1); // port_lint: ok n64_offset (the memory after the header)

    Port_VForgetRange(ptr, (size_t)state->used); // PORT: the blobs loaded into this state are released

    state->used = 0;
    state->base = ptr;
    state->bump = ptr;
}
