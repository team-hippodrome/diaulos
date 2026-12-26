#ifndef _3A00_H_
#define _3A00_H_

#include "global.h"

// PORT: MemoryBlock and MemPool3A00 are defined in main_pool.h

typedef unsigned int	S1_size_t;

/* Arbitrary-order heap pool allocated from main_pool; queue serializes alloc/free calls. */
typedef struct MemoryPool {
    /* 0x00 */ OSMesg msgs[1];
    /* 0x04 */ OSMesgQueue queue;
    /* 0x1C */ S1_size_t available;
    /* 0x20 */ struct S1_MemoryBlock *firstBlock;
    /* 0x24 */ struct S1_MemoryBlock freeList;
} MemoryPool; // size = 0x2C

/* Initialization view of MemoryPool: mem_pool_alloc only reads freeList.next (0x24), so
 * mem_pool_init places the initial free block directly at offset 0x28. */
typedef struct MemoryPoolInit {
    /* 0x00 */ OSMesg msgs[1];
    /* 0x04 */ OSMesgQueue queue;
    /* 0x1C */ u32 available;
    /* 0x20 */ MemoryBlock* firstBlock;
    /* 0x24 */ MemoryBlock* freeList;
    /* 0x28 */ MemoryBlock initialBlock;
} MemoryPoolInit; // size = 0x30

/* Function prototypes */
// PORT: mem_pool_try_init is declared in main_pool.h
// PORT: mem_pool_alloc is declared in main_pool.h
// PORT: mem_pool_free is declared in main_pool.h
// PORT: MainPool_ResetState is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: MainPool_AllocAligned is declared in main_pool.h
// PORT: mem_pool_init, MainPool_InitState and MainPool_ResetStateToOffset are declared in main_pool.h

#endif // _3A00_H_
