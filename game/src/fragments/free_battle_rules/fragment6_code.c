#include "global.h"
#include "fragment6.h"

// PORT: the state and the context, defined in C (see fragment6.h)
Fragment6State D_831039B0;
void *D_83103CA4;

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void* func_81600E28(void*, s32, s32);



// The 0x28-byte table at 0x831038E0. The bytes from +0x1F on are the
// sub-table the file used to reference through its own blob label
// D_831038FF; IDO aligns each .rodata object to 4 bytes, so the two
// retail labels were one array and the reads are D_831038E0[0x1F + i].
const u8 D_831038E0[0x28] = {
0x1C, 0x19, 0x18, 0x17, 0x1A, 0x1B, 0x00, 0x01, 0x02, 0x03, 0x05, 0x04,
0x08, 0x06, 0x07, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x12, 0x10,
0x11, 0x13, 0x14, 0x15, 0x16, 0x1D, 0x00, 0x00, 0x05, 0x0C, 0x07, 0x00,
0x01, 0x00, 0x00, 0x00,
};

// Pointed to by D_83102AE0 in .data; no code reads it.
const u8 D_83103908[0x1C] = {
0xFF, 0xFF, 0x32, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x05, 0x03,
0x01, 0x03, 0x05, 0x03, 0x01, 0x03, 0x05, 0x03, 0x01, 0x03, 0x05, 0x03,
0x01, 0x03, 0x00, 0x00,
};

// Pointed to by D_83103208 and D_83103228 in .data; no code reads it.
const u8 D_83103924[0x74] = {
0xFF, 0xC8, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x05, 0x03,
0x01, 0x03, 0x05, 0x03, 0x01, 0x03, 0x05, 0x03, 0x01, 0x03, 0x05, 0x03,
0x01, 0x03, 0x00, 0x00, 0x73, 0x69, 0x7A, 0x65, 0x6F, 0x66, 0x28, 0x50,
0x69, 0x63, 0x6B, 0x46, 0x6F, 0x6C, 0x64, 0x65, 0x72, 0x29, 0x20, 0x3D,
0x20, 0x25, 0x64, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x73, 0x69, 0x7A, 0x65,
0x6F, 0x66, 0x28, 0x50, 0x69, 0x63, 0x6B, 0x52, 0x65, 0x67, 0x4D, 0x65,
0x6E, 0x75, 0x29, 0x20, 0x3D, 0x20, 0x25, 0x64, 0x0A, 0x00, 0x00, 0x00,
0x73, 0x69, 0x7A, 0x65, 0x6F, 0x66, 0x28, 0x50, 0x69, 0x63, 0x6B, 0x43,
0x61, 0x72, 0x74, 0x53, 0x65, 0x6C, 0x65, 0x63, 0x74, 0x6F, 0x72, 0x29,
0x20, 0x3D, 0x20, 0x25, 0x64, 0x0A, 0x00, 0x00,
};

extern s32 MathUtil_Random16(void);
s32 func_83100020(void) {
    u16 second;
    u16 first;

    first = MathUtil_Random16();
    second = MathUtil_Random16();
    return (((MathUtil_Random16() % 0xC) * (second % 0xC) * (first % 0xC)) + 8) & 0xFFFF;
}

extern s32 Save_IsStageUnlocked(s32);
void func_831000FC(void *arg0) {
    Fragment6State *state = arg0; // PORT: typed
    s32 i;
    s32 count;

    count = 0;
    for (i = 0; i != 0x1E; i++) {
        if ((i < 3) || (Save_IsStageUnlocked(D_831038E0[i]) != 0)) {
            state->available[count] = i;
            count++;
        }
    }
    state->availableCount = count;
    while (count < 0x1E) {
        count++;
        state->available[count - 1] = -1;
    }
}

/* mkdraft:func_831001A8 begin */

#ifndef M2C_FIELD /* mkdraft: m2c --valid-syntax helpers */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif


// PORT: the masks' 1 << (n + 31) shifts are written (n + 31) & 0x1F: MIPS shifts by the count's low five bits, and
// in C a count of 32 or more is undefined (clang folded the draw side's tests to 0, so masked entries drew as enabled).
void func_831001A8(Fragment6State *arg0) {
    s32 var_a1;
    s32 var_a1_3;
    s32 var_a1_2;
    s32 var_v0;
    s32 var_v1;
    s32 temp_v0;
    u8 temp_v1;

    var_v0 = arg0->header.unk_1D;
    temp_v0 = arg0->header.unk_1D;

    arg0->unk_58 = -1;
    var_a1 = arg0->availableCount - arg0->config.unk_07;
    if (var_a1 + 2 >= 2) {
        arg0->unk_58 &= 0xFFFFFFFE; // FAKE: an all-ones mask; written as ~1 the region scores 1435
    }
    var_a1_3 = arg0->availableCount - arg0->config.unk_07;
    if (var_a1_3 > 0) {
        arg0->unk_58 &= 0xFFFFFFFD; // FAKE: an all-ones mask; written as ~2 the region scores 1435
    }
    var_v1 = 3;
    do { // FAKE: loop around body, but without an explicit head
        var_a1_2 = arg0->availableCount - arg0->config.unk_07; // FAKE: redundant reach-around load
        if (var_v1 < var_a1_2 + 2) {
            arg0->unk_58 &= ~(1 << ((var_v1 + 31) & 0x1F));
    }
        var_a1_2 = arg0->availableCount - arg0->config.unk_07;
        if (var_a1_2 >= var_v1) {
            arg0->unk_58 &= ~(1 << var_v1); // FAKE: same mask pair on back-to-back lines
        }
        var_a1_2 = arg0->availableCount - arg0->config.unk_07;
        if (var_v1 < var_a1_2) {
            arg0->unk_58 &= ~(1 << (var_v1 + 1));
        }
        var_a1_2 = arg0->availableCount - arg0->config.unk_07;
        if (var_v1 < var_a1_2 - 1) {
            arg0->unk_58 &= ~(1 << (var_v1 + 2));
        }
        var_v1 += 4;
    } while (var_v1 != 11);

    if ((s32)arg0->header.unk_1F >= 2) {
        arg0->unk_54 = ~(1 << ((arg0->config.unk_05 + 0x1F) & 0x1F));
    } else {
        arg0->unk_54 = 0;
    }
    if ((s32) arg0->header.unk_1F >= 3) {
        arg0->unk_50 = (s32) ~(1 << ((arg0->config.unk_06 + 0x1F) & 0x1F));
    } else {
        arg0->unk_50 = 0;
    }
    if ((D_80087200 == NULL) || (D_80087200->status == NULL) || (D_80087200->status->err_no != 0)) {
        arg0->unk_54 = (s32) (arg0->unk_54 | 0xF);
        arg0->unk_50 = (s32) arg0->unk_50; // FAKE: self-assign; without it the differ scores 730
    }
    if ((D_80087204 == NULL) || (D_80087204->status == NULL) || (D_80087204->status->err_no != 0)) {
        arg0->unk_54 = (s32) (arg0->unk_54 | 2);
        arg0->unk_50 = (s32) (arg0->unk_50 | 0x32);
    }
    if ((D_80087208 == NULL) || (D_80087208->status == NULL) || (D_80087208->status->err_no != 0)) {
        arg0->unk_54 = (s32) (arg0->unk_54 | 4);
        arg0->unk_50 = (s32) (arg0->unk_50 | 0x54);
    }
    if ((D_8008720C == NULL) || (D_8008720C->status == NULL) || (D_8008720C->status->err_no != 0)) {
        arg0->unk_54 = (s32) (arg0->unk_54 | 8);
        arg0->unk_50 = (s32) (arg0->unk_50 | 0x68);
    }
    if ((s32) temp_v0 > 0) {
        temp_v1 = arg0->config.unk_05;
        switch (temp_v1) {                          /* irregular */
        case 1:
            arg0->unk_50 = (s32) arg0->unk_50; // FAKE: self-assign; without it the differ scores 625
            break;
        case 2:
            arg0->unk_50 = (s32) (arg0->unk_50 | 0x32);
            break;
        case 3:
            arg0->unk_50 = (s32) (arg0->unk_50 | 0x54);
            break;
        case 4:
            arg0->unk_50 = (s32) (arg0->unk_50 | 0x68);
            break;
        }
    }
    arg0->unk_48 = 0;
    if ((s32) temp_v0 < 2) {
        if ((((s32) arg0->config.unk_05 >= 2) && !(~arg0->unk_50 & 0x70)) || ((arg0->config.unk_05 == 1) && !(~arg0->unk_50 & 0xF))) {
            arg0->unk_48 = -2;
        }
    } else if ((s32) temp_v0 >= 5) {
        arg0->unk_48 = (s32) ~(1 << ((arg0->config.mode + 0x1F) & 0x1F));
    } else if (((s32) arg0->config.unk_06 >= 5) ^ ((s32) arg0->config.unk_05 >= 2)) {
        arg0->unk_48 = -2;
    }
    arg0->unk_4C = -2;
    for (var_v0 = 1; var_v0 < (s32) arg0->savedCount; var_v0++) {
        arg0->unk_4C &= ~(1 << var_v0);
    }
}
/* mkdraft:func_831001A8 end */

extern u8 *Deck_Open(s32, s32, s32, s32);
extern s8 Deck_ReadEntries(void *, s32, u8 *);
extern void Deck_Close(u8 *);
extern void Audio_PlayCue(s32);
void func_83100584(void *arg0) {
    Fragment6State *state = arg0; // PORT: typed
    u8 *sp18;
    u8 *temp_v0;

    temp_v0 = Deck_Open(0x18, 0, 0, 0);
    if (temp_v0 != NULL) {
        sp18 = temp_v0;
        state->savedCount = Deck_ReadEntries(state->saved, 8, temp_v0);
        Deck_Close(sp18);
        return;
    }
    state->savedCount = 0;
}

extern void Audio_PlayCue(s32);
void func_831005F0(Fragment6State *arg0, void *arg1) {
    arg0->rules = *(BattleRules *)arg1; // PORT: typed
    arg0->unk_64 = 1;
    Audio_PlayCue(0xD2);
}

/* The two "(0, x)" comma expressions are operand-order controls: without
 * them two addu operands come out swapped. */

// PORT: BattleRules_GetPreset is declared in port_types.h


// Fills in the setup record from the screen's choices (arg1: cancelled) and closes the screen.
// PORT: rewritten over FreeBattleSetup (the record's flags are an N64 bitfield word: FreeBattleSetup_Set*).
void func_8310065C(void *arg0, s32 arg1) {
    Fragment6State *base = arg0;
    FreeBattleSetup *h = base->setup;
    s32 flag;

    FreeBattleSetup_SetCancelled(h, arg1);
    flag = base->config.unk_05 >= 2;
    if (!flag) {
        flag = base->config.unk_06 >= 5;
    }
    FreeBattleSetup_SetBF08(h, flag);
    h->unk_54 = 0;
    if (base->config.unk_05 == 1) {
        h->unk_55 = -2;
    } else {
        h->unk_55 = base->config.unk_05 - 1;
    }
    if (base->config.unk_06 == 1) {
        h->unk_56 = -1;
        h->unk_57 = -2;
    } else if (base->config.unk_06 < 5) {
        h->unk_56 = base->config.unk_06 - 1;
        h->unk_57 = -2;
    } else if (base->config.unk_06 == 5) {
        h->unk_56 = 1;
        h->unk_57 = 2;
    } else if (base->config.unk_06 == 6) {
        h->unk_56 = 1;
        h->unk_57 = 3;
    } else if (base->config.unk_06 == 7) {
        h->unk_56 = 2;
        h->unk_57 = 3;
    }
    switch (base->config.mode) {
        case 1:
            h->rules = *BattleRules_GetPreset(5);
            break;
        case 2:
            h->rules = *BattleRules_GetPreset(0xC);
            break;
        case 3:
            h->rules = *BattleRules_GetPreset(7);
            break;
        case 4:
            h->rules = *BattleRules_GetPreset(0);
            break;
        case 5:
            h->rules = *BattleRules_GetPreset(base->config.unk_01);
            break;
        case 6:
            h->rules = base->saved[base->config.unk_03 - 1];
            break;
    }
    FreeBattleSetup_SetBF05(h, 3 - base->config.unk_00);
    // PORT: the N64 reads the byte at state + 0xAA + unk_04 + unk_07, two before available[] (0xAC), not one
    FreeBattleSetup_SetBF00(h, D_831038E0[base->available[base->config.unk_07 + base->config.unk_04 - 2]]);
    h->config = base->config;
    if (base->header.unk_1E == 8) {
        h->config.screen = 7;
    } else {
        h->config.screen = base->header.unk_1E;
    }
    base->unk_2F0 = 1;
}

extern void func_81600F0C(void *, s32, s32, s32, s32);
void func_83100A98(void *arg0, Fragment6State *arg1, void *arg2) {
    func_81600F0C(arg1->unk_5C, 0, 0, 0x280, 0x1E0);
    WidgetResources_DrawRecords(arg0, arg1, arg2);
}

extern void func_81700D44(s32);
extern void func_8170024C(void);
s32 func_83100AE8(void *arg0, Fragment6State *arg1) {
    if (arg1->header.unk_1D == 0) {
        func_81700D44(0);
        func_81700D44(1);
    }
    func_8170024C();
    return 1;
}

extern s32 func_81600DA8(void *, void *);
extern void func_81700908(void);
void func_83100B2C(void *arg0, Fragment6State *arg1, void *arg2) {
    if (func_81600DA8(arg1->header.unk_04, &D_83102290) == 0) {
        func_81600F0C(arg1->unk_5C, 0, 0, 0x280, 0x46);
    }
    func_81700908();
}

s32 func_83100B8C(void *arg0, Fragment6State *arg1) {
    struct { s32 unused; s32 value; f64 tail; } result;
    s32 value;

    func_818054D0(arg0, arg1->header.unk_1F);
    result.value = 0;
    arg1->unk_60 -= 1;
    value = arg1->unk_60;
    if (value == 0) {
        arg1->unk_60 = func_83100020();
        value = arg1->unk_60;
    }
    if (value < 8) {
        result.value = 1;
    }
    return result.value;
}

void func_83100BF8(void *arg0, Fragment6State *arg1, void *arg2) {
    s32 temp_v0;
    f32 sp18;

    sp18 = func_818055E0(arg0, arg1);
    WidgetResources_DrawRecords(arg0, arg1, arg2);
    temp_v0 = (arg1->unk_60 - 1) / 2;
    switch (temp_v0) {
    case 1:
    case 3:
        WidgetTexture_DrawRecord(D_831022F8, arg2, sp18, 0);
        break;
    case 2:
        WidgetTexture_DrawRecord(D_83102318, arg2, sp18, 0);
        break;
    }
}

s32 func_83100CA4(void *arg0, Fragment6State *arg1) {
    struct { s32 unused; s32 value; f64 tail; } result;
    s32 value;

    func_818054D0(arg0, arg1->header.unk_1F);
    result.value = 0;
    arg1->unk_62 -= 1;
    value = arg1->unk_62;
    if (value == 0) {
        arg1->unk_62 = func_83100020();
        value = arg1->unk_62;
    }
    if (value < 8) {
        result.value = 1;
    }
    return result.value;
}

void func_83100D10(void *arg0, Fragment6State *arg1, void *arg2) {
    s32 temp_v0;
    f32 sp18;

    sp18 = func_818055E0(arg0, arg1);
    WidgetResources_DrawRecords(arg0, arg1, arg2);
    temp_v0 = (arg1->unk_62 - 1) / 2;
    switch (temp_v0) {
    case 1:
    case 3:
        WidgetTexture_DrawRecord(D_831023E8, arg2, sp18, 0);
        break;
    case 2:
        WidgetTexture_DrawRecord(D_83102408, arg2, sp18, 0);
        break;
    }
}

s32 Fragment6_HandleAvailableListScroll(void *definition, Fragment6State *state) {
    s32 selection;
    s32 scroll;
    s32 handled;

    func_818054D0(definition, state->header.unk_1F);
    handled = 0;
    if (func_81804A20(state)) {
        selection = state->config.unk_04;
        if (selection < 2 && (state->header.unk_16 & 0x800) && (scroll = state->config.unk_07) > 0) {
            state->config.unk_07 = scroll - 1;
            Audio_PlayCue(1);
            handled = 1;
        } else if (selection >= 10 && (state->header.unk_16 & 0x400)) {
            scroll = state->config.unk_07;
            if (scroll + 10 <= state->availableCount) {
                state->config.unk_07 = scroll + 1;
                Audio_PlayCue(1);
                handled = 1;
            }
        }
    }
    if (!handled) {
        handled = func_81805524(definition, state);
    }
    return handled;
}

void func_83100E98(Fragment6State *arg0, s32 arg1)
{
  s32 result = arg1 - 4;
  s32 limit = arg0->availableCount - 9;
  if (limit < result)
  {
    result = limit;
  }
  if (limit = result < 0)
  {
    result = 0;
  }
  arg0->config.unk_07 = result;
  arg0->config.unk_04 = ((arg1 - result) & 0xFFu) + 1;
}

extern s32 MathUtil_Random16(void);
extern void Audio_PlayCue(s32);
s32 func_83100ED4(void *arg0, Fragment6State *arg1) {
    s16 temp_v0;

    func_818054D0(arg0, arg1->header.unk_1F);
    if (func_81804A20(arg1) != 0) {
        arg1->unk_66 = arg1->unk_66 - 1;
        temp_v0 = arg1->unk_66;
        if ((temp_v0 >= 0xB) && ((temp_v0 & 1) == 0)) {
            func_83100E98(arg1, (MathUtil_Random16() % (s32)arg1->availableCount) + 1);
            Audio_PlayCue(1);
        } else if (temp_v0 <= 0) {
            func_8310065C(arg1, 0);
            Audio_PlayCue(0x8D);
        }
    }
    return 1;
}

// PORT: BattleRules_GetPreset is declared in port_types.h
s32 func_83100FA4(void *arg0, Fragment6State *arg1) {
    u8 temp_v0;
    s32 result[2];

    func_818054D0(arg0, arg1->header.unk_1F);
    if ((func_81804A20(arg1) != 0) && ((arg1->header.unk_14 & 0x10) != 0) &&
        (temp_v0 = arg1->config.mode, temp_v0 < 6)) {
        result[0] = 1;
        func_831005F0(arg1, BattleRules_GetPreset(D_831038E0[0x1F + temp_v0]));
    } else {
        result[0] = func_81805524(arg0, arg1);
    }
    return result[0];
}

extern void Audio_PlayCue(s32);
void func_8310103C(Fragment6State *arg0, s32 arg1) {
    if (arg1 == -1) {
        arg0->header.unk_1E = 0;
        func_8310065C(arg0, 1);
        Audio_PlayCue(3);
        return;
    }
    if (arg1 > 0) {
        arg0->header.unk_1E = 2;
        Audio_PlayCue(2);
    }
}

void func_83101090(Fragment6State *arg0, s32 arg1) {
    if (arg1 == -1) {
        arg0->header.unk_1E = 1;
        Audio_PlayCue(3);
        return;
    }
    if (arg1 == 1) {
        arg0->header.unk_1E = 3;
        Audio_PlayCue(2);
        return;
    }
    if (arg1 >= 2) {
        arg0->header.unk_1E = 4;
        Audio_PlayCue(2);
    }
}

extern void Audio_PlayCue(s32);
void func_83101104(Fragment6State *arg0, s32 arg1) {
    if (arg1 == -1) {
        arg0->header.unk_1E = 2;
        Audio_PlayCue(3);
        return;
    }
    if (arg1 == 6) {
        arg0->header.unk_1E = 6;
        Audio_PlayCue(0x8C);
        return;
    }
    if (arg1 == 5) {
        arg0->header.unk_1E = 5;
        Audio_PlayCue(0x8C);
        return;
    }
    if ((arg1 < 5) && (arg1 > 0)) {
        arg0->header.unk_1E = 7;
        Audio_PlayCue(0x8C);
    }
}

extern void Audio_PlayCue(s32);
void func_831011A0(Fragment6State *arg0, s32 arg1) {
    s32 temp_v0;

    if (arg1 == -1) {
        arg0->header.unk_1E = 4;
        Audio_PlayCue(3);
        return;
    }
    if (arg1 > 0) {
        temp_v0 = arg0->config.unk_07 + arg0->config.unk_04;
        if (temp_v0 < 2) {
            arg0->header.unk_1E = 8;
            arg0->unk_66 = 0x1E;
            D_8009F864 = temp_v0 - 1;
            Audio_PlayCue(2);
            return;
        }
        D_8009F864 = temp_v0 - 1;
        func_8310065C(arg0, 0);
        Audio_PlayCue(0x8D);
    }
}

void Fragment6_DrawSelectionControls(void *definition, Fragment6State *state, u8 *origin) {
    Fragment4TextRecordView records[3]; // PORT: a copy of D_83103168 (was Fragment6TextList)
    Fragment4ResourceView *resource;
    f32 weight;
    s32 variant;

    memcpy(records, D_83103168, sizeof(records));
    resource = func_818054D0(definition, state->header.unk_1F);
    weight = func_818055E0(definition, state);
    WidgetResources_DrawRecords(definition, state, origin);
    if (resource->unk_20 != &D_83102B4C) {
        func_818042E4(&D_83102B4C, origin, state, weight, 0);
    } else {
        records[0].blend = 1;
    }
    if (resource->unk_20 != &D_83102B64) {
        func_818042E4(&D_83102B64, origin, state, weight, 0);
    } else {
        records[0].blend = 1;
    }
    if (resource->unk_20 != &D_83102F64) {
        func_818042E4(&D_83102F64, origin, state, weight, 0);
    } else {
        records[1].blend = 1;
    }
    WidgetText_DrawRecordListWithSetup((u8 *)records, origin, weight, 0);
    variant = 2;
    if (state->header.unk_1F == 4 && state->config.mode < 6) {
        variant = 0;
    }
    WidgetText_DrawRecordWithSetup(D_831031C8, origin, weight, variant);
    WidgetTexture_DrawRecord((u8 *)D_831031E8, origin, weight, variant);
    WidgetResources_DrawSelection(definition, state, origin);
}

extern Gfx *D_800D0510;
extern Gfx D_80094DB8[];
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_Printf(s32, s32, const char *, ...);
extern void Gfx_FillRectRgba(s16, s16, s16, s16, u8, u8, u8, u8);
// PORT: Text_GetString is declared in port_types.h
void Fragment6_DrawAvailableEntryList(void *definition, Fragment6State *state, s16 *origin) {
    s32 selected;
    s32 i;
    s32 label;
    f32 weight;
    s32 slot;
    s32 row_y;
    s32 scroll;

    func_818054D0(definition, state->header.unk_1F);
    weight = func_818055E0(definition, state);
    selected = -1;
    if (func_81804A20(state)) {
        selected = state->config.unk_04 - 1;
    }
    WidgetResources_DrawRecords(definition, state, origin);
    gSPDisplayList(D_800D0510++, D_80094DB8);
    Gfx_FillRectRgba((s16)(origin[0] + 54), (s16)(origin[1] + 54), 253, 286, 0, 0, 0, (u8)(100.0f * weight));
    Font_ResetDrawState();
    Font_SetActive(8, 1);
    Font_SetEnvColor(255, 255, 255, (s32)(255.0f * weight));
    for (i = 0; i < 10; i++) {
        scroll = state->config.unk_07;
        label = 31;
        if (scroll + i > 0) {
            slot = state->available[i + scroll - 1];
            if (slot < 0) {
                continue;
            }
            if (slot >= 0) {
                label = slot + 32;
            } else {
                label = 62;
            }
        }
        row_y = i * 26;
        if (i == selected) {
            Font_SetEnvColor(255, 255, 0, (s32)(255.0f * weight));
        } else if (label == 62) {
            Font_SetEnvColor(128, 128, 128, (s32)(255.0f * weight));
        } else {
            Font_SetEnvColor(255, 255, 255, (s32)(255.0f * weight));
        }
        Font_Printf(origin[0] + 111, origin[1] + row_y + 70, Text_GetString(44, label));
    }
    Font_EndDraw();
    scroll = state->config.unk_07;
    if (scroll > 0) {
        WidgetTexture_DrawRecord(D_83103208, origin, weight, 0);
    }
    scroll = state->config.unk_07;
    if (scroll + 10 <= state->availableCount) {
        WidgetTexture_DrawRecord(D_83103228, origin, weight, 0);
    }
    WidgetResources_DrawSelection(definition, state, origin);
}

extern void Audio_PlayCue(s32);
void func_83101714(Fragment6State *arg0, s32 arg1) {
    if (arg1 == -1) {
        arg0->header.unk_1E = 2;
        Audio_PlayCue(3);
        return;
    }
    if (arg1 > 0) {
        arg0->header.unk_1E = 4;
        Audio_PlayCue(0x90);
    }
}

extern void Audio_PlayCue(s32);
s32 func_83101764(void *arg0, Fragment6State *arg1) {
    u8 temp_v0;

    func_818054D0(arg0, arg1->header.unk_1F);
    if ((func_81804A20(arg1) != 0) && ((arg1->header.unk_14 & 0x10) != 0)) {
        temp_v0 = arg1->config.unk_03;
        if (arg1->savedCount >= temp_v0) {
            func_831005F0(arg1, &arg1->saved[temp_v0 - 1]);
        } else {
            Audio_PlayCue(5);
        }
    } else {
        func_81805524(arg0, arg1);
    }
    return 1;
}

void Fragment6_DrawSavedEntryList(void *definition, u8 *state, s16 *origin) {
    Fragment6State *list = (Fragment6State *)state; // PORT: typed
    s32 has_entries;
    s32 i;
    f32 weight;

    has_entries = list->savedCount > 0;
    weight = func_818055E0(definition, state);
    WidgetResources_DrawRecords(definition, state, origin);
    WidgetTexture_DrawRecord(D_831034C4, (u8 *)origin, weight, has_entries ? 0 : 2);
    WidgetText_DrawRecordWithSetup(D_83103504, origin, weight, has_entries ? 0 : 2);
    Font_ResetDrawState();
    Font_SetActive(8, 1);
    Font_SetEnvColor(255, 255, 255, (s32)(255.0f * weight));
    for (i = 0; i < list->savedCount; i++) {
        if (i + 1 == list->config.unk_03) {
            Font_SetEnvColor(255, 255, 0, (s32)(255.0f * weight));
        }
        Font_Printf(origin[0] + 59, origin[1] + i * 26 + 39, list->saved[i].name);
        if (i + 1 == list->config.unk_03) {
            Font_SetEnvColor(255, 255, 255, (s32)(255.0f * weight));
        }
    }
    Font_EndDraw();
    gSPDisplayList(D_800D0510++, D_80094DB8);
    for (i = 1; i != 8; i++) {
        Gfx_FillRectRgba((s16)(origin[0] + 49), (s16)(origin[1] + i * 26 + 35), 172, 1, 70, 120, 70, (u8)(255.0f * weight));
    }
    Gfx_FillRectRgba((s16)(origin[0] + 15), (s16)(origin[1] + 35), 206, 1, 70, 120, 70, (u8)(255.0f * weight));
    WidgetResources_DrawSelection(definition, state, origin);
}

void func_83101B04(void *arg0, Fragment6State *arg1, void *arg2) {
    Fragment4ResourceView *first;
    Fragment4ResourceView *second;

    first = func_818054D0(arg0, arg1->header.unk_1C);
    second = func_818054D0(arg0, arg1->header.unk_1D);
    func_81801CB8(arg2, (u8 *)&first->rect, (u8 *)&second->rect, arg1->header.unk_2C); // PORT: the weight is an f32
}

void func_83101B60(Fragment6State *arg0, s32 arg1) {
    if (arg1 == -1) {
        arg0->header.unk_1E = 4;
        Audio_PlayCue(3);
        return;
    }
    if (arg1 > 0) {
        if (arg0->savedCount >= arg1) {
            arg0->header.unk_1E = 7;
            Audio_PlayCue(0x90);
            return;
        }
        Audio_PlayCue(5);
    }
}

extern void Audio_PlayCue(s32);
void func_83101BD4(Fragment6State *arg0, s32 arg1) {
    if (arg1 == -1) {
        arg0->header.unk_1E = 4;
        Audio_PlayCue(3);
        return;
    }
    if (arg1 > 0) {
        arg0->header.unk_1E = 7;
        Audio_PlayCue(0x8D);
    }
}

void func_83101C24(void *arg0, Fragment6State *arg1, void *arg2) {
    Fragment4ResourceView *first;
    Fragment4ResourceView *second;

    first = func_818054D0(arg0, arg1->header.unk_1C);
    second = func_818054D0(arg0, arg1->header.unk_1D);
    func_81801CB8(arg2, (u8 *)&first->rect, (u8 *)&second->rect, arg1->header.unk_2C); // PORT: the weight is an f32
}

void Fragment6_InitializeSelectionState(void *arg0, void *memory, FreeBattleSetup *setup) { // PORT: typed
    Fragment6State *state = arg0;

    _bzero(state, sizeof(Fragment6State));
    state->setup = setup;
    WidgetState_Initialize(&state->header, state->setup->controller, 9, D_831038A0, memory);
    if (state->setup->config.screen > 0) {
        state->config = state->setup->config;
        state->header.unk_1E = state->header.unk_1C = state->header.unk_1D = state->header.unk_1F = state->setup->config.screen;
    } else {
        state->header.unk_1E = 1;
    }
    state->unk_60 = func_83100020();
    state->unk_62 = func_83100020();
    func_83100584(state);
    func_831000FC(state);
    func_831001A8(state);
    func_83100E98((u8 *)state, (u8)D_8009F864);
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: ResourceManager_Init is declared in port_types.h
// PORT: ResourceManager_LoadImage is declared in port_types.h
extern void ResourceManager_LoadTextureFile(s32);
extern void func_8004C594(s32, s32);
extern void func_817000A4(void);
extern s32 func_81700974(s32, s32, s32, s32, const char *, u8 *, u8 *, s32); // PORT: as defined in fragment18 (arg4 is the text)
extern void func_81700C70(s32);
extern void func_81700C0C(s32);
void func_83101D74(Fragment6State *arg0) {
    void *temp_v0;
    void *temp_v1; // PORT: a pointer (was 32-bit)

    main_pool_push_state(0x46425352);
    ResourceManager_Init(7);
    temp_v0 = ResourceManager_LoadImage(0x16);
    arg0->unk_5C = temp_v0;
    ResourceManager_LoadTextureFile(0x32);
    ResourceManager_LoadTextureFile(0x76);
    WidgetTree_OpenMessagePanel_fragment4(arg0);
    func_8004C594(1, arg0->config.unk_04 + arg0->config.unk_07 - 1);
    func_8004C594(2, arg0->availableCount);
    func_817000A4();
    temp_v1 = Text_GetString(0x2C, 0x3F);
    func_81700974(0, 0, 0x30, 0x10, temp_v1, D_831038C7, D_831038D0, 0);
    temp_v1 = Text_GetString(0x2C, 0x40);
    func_81700974(1, 0x280, 0x30, 8, temp_v1, D_831038C7, D_831038D0, 0);
    if (arg0->header.unk_1F != 0) {
        func_81700C70(0);
        func_81700C70(1);
    } else {
        func_81700C0C(0);
        func_81700C0C(1);
    }
}

extern void BgStage_DrawFrame(void);
extern void BgStage_AdvanceFrame(void);
extern void StageLoader_WaitForRetrace(void);
extern void func_8004C398();
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: Fragment_LoadAndCall is declared in port_types.h
extern void StageLoader_EmitSegments(void);
extern u8 fragment83_ROM_START[];
extern u8 fragment84_ROM_START[];
extern u8 D_82C00000[];
void func_83101EB0(void) {
    BgStage_DrawFrame();
    func_818017A8();
    WidgetDefinitions_Draw(&D_831039B0.header);
    BgStage_AdvanceFrame();
    StageLoader_WaitForRetrace();
    func_8004C398();
    main_pool_pop_state(0x46425352);
    Fragment_LoadAndCall((((u32)&D_82C00000 & 0x0FF00000) >> 20) - 0x10, fragment83_ROM_START, fragment84_ROM_START, 0x200, (uintptr_t)&D_831039B0.rules);
    func_83101D74(&D_831039B0);
    StageLoader_EmitSegments();
    D_831039B0.unk_64 = 0;
}

extern void Game_ReadInputs(void);
s32 func_83101F5C(s32 arg0) {
    s32 var_s1;
    s32 var_v1;

    var_s1 = 0;
    Game_ReadInputs();
    if ((D_831039B0.header.unk_1C == D_831039B0.header.unk_1D) && (D_831039B0.header.unk_1E == D_831039B0.header.unk_1D)) {
        var_s1 = D_831039B0.unk_2F0;
    }
    func_831001A8(&D_831039B0);
    if (var_s1 == 0) {
        WidgetState_Update(&D_831039B0.header);
    } else {
        var_s1 = func_81801388(5, 1);
    }
    func_831001A8(&D_831039B0);
    if (var_s1 != 0) {
        var_v1 = 1;
    } else {
        var_v1 = arg0;
    }
    return var_v1;
}

extern void BgStage_DrawFrame(void);
extern void func_8004C594(s32, s32);
extern void BgStage_AdvanceFrame(void);
void func_83101FFC(s32 arg0) {
    BgStage_DrawFrame();
    func_818017A8();
    func_8004C594(1, D_831039B0.config.unk_04 + D_831039B0.config.unk_07 - 1);
    func_8004C594(2, D_831039B0.availableCount);
    WidgetDefinitions_Draw(&D_831039B0.header);
    BgStage_AdvanceFrame();
    if (D_831039B0.unk_64 > 0) {
        func_83101EB0();
    }
}

void func_83102080(s32 arg0, s32 arg1) {
    s32 temp_v0;
    s32 var_s0;

    var_s0 = 0;
    do {
        temp_v0 = func_83101F5C(var_s0);
        var_s0 = temp_v0;
        func_83101FFC(temp_v0);
    } while (var_s0 != 1);
}

extern void Asset_LoadToSegment(s32, u8 *, u8 *, s32);
extern void Save_EnsureBankLoaded(s32);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void Gfx_InitDisplayListBuffers(s32, s32);
// PORT: StageContext_Allocate is declared in port_types.h
extern void Font_Init(s32, s32);
// PORT: StageContext_Activate is declared in port_types.h
extern void StageLoader_RunFrames(s32);
extern void StageFade_StartFromOpaque(s32);
extern void Audio_RequestIfChanged(s32);
extern u8 D_1000000;
extern u8 D_446E30;
extern u8 D_447D00[];
void func_831020D0(s32 arg0, uintptr_t arg1) { // PORT: arg1 is the setup record (was s32)
    void *sp24; // PORT: a pointer (was 32-bit)
    u8 *sp20;

    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, &D_446E30, D_447D00, 0);
    Save_EnsureBankLoaded(3);
    sp20 = MainPool_AllocState(main_pool_get_available(), 0);
    D_83103CA4 = func_81600E28(sp20, 1, 0xA);
    MainPool_FinalizeAllocation(sp20);
    Gfx_InitDisplayListBuffers(0x10000, 0);
    sp24 = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    Font_Init(0x1C, 0);
    Fragment6_InitializeSelectionState(&D_831039B0, D_83103CA4, (FreeBattleSetup *)arg1);
    func_83101D74(&D_831039B0);
    StageContext_Activate(sp24);
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(5);
    func_81801794();
    Audio_RequestIfChanged(0x40);
}

extern void Gfx_FreeDisplayListBuffers();
extern void StageContext_Deactivate();
extern void func_80047610();
extern void func_8004C398();

void func_831021E8(s32 arg0, s32 arg1) {
    StageContext_Deactivate();
    func_8004C398();
    func_80047610();
    Gfx_FreeDisplayListBuffers();
}

// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
s32 fragment6_main(uintptr_t arg0, uintptr_t arg1) { // PORT: pointer-wide (S1_FragmentEntry)
    main_pool_push_state(0x4642534C);
    func_831020D0(arg0, arg1);
    func_83102080(arg0, arg1);
    func_831021E8(arg0, arg1);
    main_pool_pop_state(0x4642534C);
    return 0;
}
