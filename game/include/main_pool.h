/* PORT: declarations for the main pool (game/src/3280.c) with host-pointer types. The decomp declares these in each
 * file, mostly with s32 for addresses; those local declarations were replaced by this header. */
#ifndef MAIN_POOL_H
#define MAIN_POOL_H

#include <stddef.h>
#include <stdint.h>

typedef struct PoolBlock3280 PoolBlock3280;
typedef void (*PoolFunc3280)(u8 *, intptr_t);
struct PoolBlock3280 {
    PoolBlock3280 *prev;
    PoolBlock3280 *next;
    PoolFunc3280 func;
    intptr_t arg; // PORT: an id (0x81000000 + slot) or a host address the function clears (was s32)
};
typedef struct PoolState3280 {
    size_t freeSpace;
    PoolBlock3280 *listHeadL;
    PoolBlock3280 *listHeadR;
    struct PoolState3280 *prev;
} PoolState3280;
typedef struct Pool3280 {
    OSMesg msgs[1];
    OSMesgQueue queue;
    size_t available;
    PoolBlock3280 *start;
    PoolBlock3280 *end;
    PoolBlock3280 *listHeadL;
    PoolBlock3280 *listHeadR;
    PoolState3280 *mainState;
} Pool3280;

void main_pool_init(void *start, void *end);
void *main_pool_alloc_from_pool(u32 size, s32 side);
s32 main_pool_free(void *addr, s32 runBlockFunc);
void *main_pool_alloc_with_func(u32 size, s32 side, intptr_t arg, void *func);
void *main_pool_alloc(u32 size, s32 side);
s32 main_pool_try_free(void *addr);
u8 *main_pool_realloc(void *addr, u32 size);
s32 main_pool_get_available(void);
s32 main_pool_push_state(s32 arg);
s32 main_pool_pop_state(s32 arg);
u8 *main_pool_search(uintptr_t addr, s32 *arg);
u8 *main_pool_set_func(void *block, intptr_t arg, void *func);
s32 MainPool_GetAllocationSize(void *block);
u8 *func_80002DF0(void);
size_t Port_PoolBlockSize(void *data);
void Port_GfxForgetRenderTargets(const void *addr, size_t size);

/* game/src/3A00.c: first-fit pools and bump states carved from the main pool */
/* Intrusive header prepended to every block managed by mem_pool_alloc / mem_pool_free. */
typedef struct MemoryBlock {
    struct MemoryBlock *next;
    u32 size;
} MemoryBlock;
typedef struct MemPool3A00 {
    OSMesg msgs[1];
    OSMesgQueue queue;
    u32 available;
    MemoryBlock *firstBlock;
    MemoryBlock freeList;
} MemPool3A00;
/* Laid out as Stadium 1's MainPoolState on the host (freeSpace, listHeadL, listHeadR, prev) */
typedef struct BumpState3A00 {
    s32 freeSpace;
    uintptr_t used;
    u8 *base;
    u8 *bump;
} BumpState3A00;
void *mem_pool_try_init(u32 size, s32 side);
void *mem_pool_init(void *pool_addr, s32 total_size);
void *mem_pool_alloc(void *pool, s32 size);
void mem_pool_free(void *pool, void *addr);
void *MainPool_AllocState(s32 size, s32 side); // PORT: as defined in src/3A00.c
void MainPool_FinalizeAllocation(void *arg0); // PORT: as defined in src/3A00.c
void *MainPool_InitState(void *buf, s32 total_size);
void *MainPool_AllocAligned(void *state, s32 size, s32 alignment);
void MainPool_ResetStateToOffset(void *state, s32 offset);
void MainPool_ResetState(void *state);

#endif // MAIN_POOL_H
