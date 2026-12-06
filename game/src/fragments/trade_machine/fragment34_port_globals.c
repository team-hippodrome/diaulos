// PORT: fragment34 (trade machine) globals owned here at host size.
#include "global.h"
#include "fragment34.h"

Fragment34State *D_8850D6D0; // the lifter gave this 4-byte pointer slot 8 bytes shared with D_8850D6D4
unk_D_885229B0 D_885229B0[4]; // the four slot records at host size (the lifter gave one 0x194-byte record)
void *D_88523000;
void *D_88523004;
GfxImage *D_8852304C;

// PORT: cable animation records. The lifter sized each of these at 4 bytes (the first
// field it saw accessed), so the two 0x50-byte ball records (func_88509418) ran into the
// two 0x24-byte cable light records (func_885084EC) and the trade never left sequence
// state 10. C-owned at their N64 sizes.
u8 D_88523050[2 * 0x50];
u8 D_88523100[2 * 0x24];
unk_D_88523148 D_88523148;

// PORT: the two Game Pak sides' blocks of the trade machine, 0xA960 bytes each, side 1's at D_8850D6D8 + 0xA960. The
// code reaches both through offsets from D_8850D6D8 (side * 0xA960 + field); the map splits the blocks into several
// symbols (D_8850E361 at 0xC89, D_88518038 = side 1's first byte, D_88518040, D_88518CC1), which the lifter gave
// separate storage, so side 1 read and wrote past D_8850D6D8's 0xC88 bytes into whatever the host linker put next
// (the trade's 2P banner came out in 1P's colour). One block at the N64 layout (bytes only); the others alias it.
// (nocommon: Apple clang makes an uninitialised global a common symbol, which an assembler .set cannot point into)
__attribute__((aligned(16), nocommon)) u8 D_8850D6D8[2 * 0xA960];
// The names the map gives to places inside the block (fields of the two sides) are offsets into it. Mach-O prefixes
// the C names with an underscore, which asm text has to spell out.
#if defined(__APPLE__)
#define F34_SYM(name) "_" #name
#else
#define F34_SYM(name) #name
#endif
#define F34_BLOCK_NAME(name, off) ".globl " F34_SYM(name) "\n.set " F34_SYM(name) ", " F34_SYM(D_8850D6D8) " + " #off "\n"
__asm__(F34_BLOCK_NAME(D_8850D6D9, 0x1)       // side 0's byte at 0x1
        F34_BLOCK_NAME(D_8850D6E0, 0x8)       // side 0's CopyRecord88500020
        F34_BLOCK_NAME(D_8850E361, 0xC89)     // side 0's byte at 0xC89
        F34_BLOCK_NAME(D_8850E368, 0xC90)     // side 0's rows
        F34_BLOCK_NAME(D_88518038, 0xA960)    // side 1's block
        F34_BLOCK_NAME(D_88518040, 0xA968)    // side 1's CopyRecord88500020
        F34_BLOCK_NAME(D_88518CC1, 0xB5E9));  // side 1's byte at 0xC89
