#include "global.h"
#include "enhancements/hue_choice.h" // PORT: hue choice / LZ shiny (an enhancement)
#include "72C30.h" // PORT: MinigameSession
#include "color_adjustment.h"
#include "fragment64.h"
#include "641E0.h"
#include "7A50.h"
#include "3280.h"
#include "3A00.h"


// The mon port arg2 plays mini-game arg1 with (MinigameSession.mons). PORT: typed (read the N64 pointer table).
u8 *func_87F0AB60(void *arg0, s32 arg1, s32 arg2) {
    u8 *result = NULL; // PORT: initialised (see below)

    if (arg1 >= 0 && arg1 < 12) {
        result = MG_SESSION_MON(arg0, arg2, arg1);
    }
    //!bug The original returns an uninitialized result for indices outside 0..11.
    return result;
}

extern s16 SpeciesTable_GetNicknameHueLimit(s32 arg0, s32 arg1);
extern ColorAdjustment Model_ComputeNicknameColorVariant(u8 *arg0);
extern s32 SpeciesTable_GetShinyModelVariant(s32 arg0);
extern ColorAdjustment SpeciesTable_GetShinyColorAdjustment(s32 arg0);


ColorAdjustment func_87F0ABA4(u8 *arg0, s32 mode) {
    u8 *entry;
    ColorAdjustment result;
    u32 step;

    result.raw = 0;
    entry = arg0 + 4;
    if (*(s8 *)arg0 == 0) {
        //!bug Modes outside 0..3 leave step uninitialized; it is still read below.
        switch (mode) {
        case 0:
            step = 0;
            break;
        case 1:
            step = 2;
            break;
        case 2:
            step = 1;
            break;
        case 3:
            step = 3;
            break;
        }
        // The original calls SpeciesTable_GetNicknameHueLimit(entry[0], 0) separately for each of its
        // two uses below instead of reusing the first result.
        result.unk_00 = (((SpeciesTable_GetNicknameHueLimit(*(u8 *)entry, 1) - SpeciesTable_GetNicknameHueLimit(*(u8 *)entry, 0)) / 3 * step) +
                         SpeciesTable_GetNicknameHueLimit(*(u8 *)entry, 0)) << 6;
    } else {
        result = Model_ComputeNicknameColorVariant(entry);
        if (Port_MonShiny((const u8 *)entry) != 0) { // PORT: LZ's shiny choice
            if (SpeciesTable_GetShinyModelVariant(*(u8 *)entry) == 2) {
                result = SpeciesTable_GetShinyColorAdjustment(*(u8 *)entry);
            }
        }
    }
    return result;
}

ColorAdjustment func_87F0ABA4(u8 *arg0, s32 mode);

void func_87F0ACDC(void *arg0, s32 arg1, void *arg2, s32 arg3) {
    u8 *entry;

    if (arg1 < 0 || arg1 >= 0x12) {
        entry = NULL;
    } else {
        entry = (u8 *)arg2 + arg3 * US_JP(0x6C0, 0x678) + arg1 * US_JP(0x5C, 0x58) + 0x30;
    }
    *(ColorAdjustment *)arg0 = func_87F0ABA4(entry, arg3); // PORT: entry passed as a pointer (was (s32))
}

u8 *func_87F0AB60(void *, s32, s32);
ColorAdjustment func_87F0ABA4(u8 *arg0, s32 mode);

ColorAdjustment func_87F0AD50(void *arg0, s32 arg1, s32 arg2) { // PORT: arg0 is the session (was s32)
    return func_87F0ABA4(func_87F0AB60(arg0, arg1, arg2), arg2);
}

s32 func_87F0AD98(void *arg0, s32 arg1, s32 arg2) { // PORT: the session (the Row view read the N64 pointer table)
    u8 *entry = MG_SESSION_MON(arg0, arg2, arg1);
    entry += 4;
    return Port_MonShiny((const u8 *)entry); // PORT: LZ's shiny choice
}
