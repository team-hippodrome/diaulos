#ifndef _MACROS_H_
#define _MACROS_H_

#include "port_endian.h" // PORT: byte-order helpers for N64 (big-endian) data

#define true 1
#define false 0

// Avoid compiler warnings for unused variables
#ifdef __GNUC__
#define UNUSED __attribute__((unused))
#else
#define UNUSED
#endif

// Rounds up to a multiple of 16. ~0xF is a signed int, so it sign-extends: safe on 64-bit pointers (a ~0xFu mask
// would cut a uintptr_t to 32 bits).
#ifndef ALIGN16
#define ALIGN16(val) (((val) + 0xF) & ~0xF)
#endif


/* Selects a constant that differs between the US and JP ROMs. */
#ifdef VERSION_JP
#define US_JP(us, jp) (jp)
#else
#define US_JP(us, jp) (us)
#endif

#endif
