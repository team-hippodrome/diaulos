#ifndef POKESTADIUMGS_COLOR_ADJUSTMENT_H
#define POKESTADIUMGS_COLOR_ADJUSTMENT_H

#include <ultra64.h>

// Packed HSV adjustments consumed by the scene renderer's color functions.
//@src/229E0.c
// The tag and members match that renderer's existing declaration.
typedef union S1_arg1_func_80010CA8 {
    // PORT: the fields are the halves and bytes of the word raw (hue in the high half, then saturation, then
    // brightness), as on the big-endian N64. The species table's shiny tint (D_801270B0 unk_04) arrives as a word, so
    // on a little-endian host the members go in reverse order; in N64 order a shiny's hue landed in the brightness
    // byte (shiny models drew gray, shiny icons kept their normal colors).
    struct {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        s8 unk_03;
        s8 unk_02;
        s16 unk_00;
#else
        s16 unk_00;
        s8 unk_02;
        s8 unk_03;
#endif
    };
    u32 raw;
} ColorAdjustment;

#endif
