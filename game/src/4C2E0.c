#include "global.h"
#include "port_endian.h"
#include "enhancements/gsc_shiny.h" // PORT: GSC shiny colours (an enhancement)
#include "mods.h" // PORT: Pokémon from outside the game
#include "showdown_battle.h" // PORT: a rules file's Pokémon (src/port/showdown_rules.cpp)
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)
#include "4C2E0.h"
#include "4420.h"
#include "4CC20.h"
#include "36300.h"
#include "3280.h"
#include "port_endian.h"


// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
s32 func_800356CC(s32 arg0);
// PORT: func_8004C4A4 is declared in port_types.h
extern u8 *func_800042C0(u8 *, u8 *, s32, s32);

// The species model table D_801270B0: 0xFD rows of 16 bytes (s16 scale x100 at 0, u8 at 2 and 3, s32 at 4, two s16 at 8
// and 0xA, a packed u32 vector at 0xC). PORT: the ROM file is big-endian; swap each row's fields to host order once at
// load so the accessors below read and write native values.
static void Port_SwapSpeciesTable(void) {
    u8 *row = &D_801270B0;
    s32 i;

    for (i = 0; i < 0xFD0 / 16; i++, row += 16) {
        *(u16 *)(row + 0x0) = Port_ReadBE16(row + 0x0);
        *(u32 *)(row + 0x4) = Port_ReadBE32(row + 0x4);
        *(u16 *)(row + 0x8) = Port_ReadBE16(row + 0x8);
        *(u16 *)(row + 0xA) = Port_ReadBE16(row + 0xA);
        *(u32 *)(row + 0xC) = Port_ReadBE32(row + 0xC);
    }
}

s32 func_8004B6E0(void) {
    s32 pad_frame[2];
    s32 sp1C;
    u8 *sp18;
    s32 temp_v0;

    temp_v0 = func_800356CC(0xA);
    sp1C = temp_v0;
    sp18 = temp_v0 + 0xFD0;
    func_8004C4A4();
    main_pool_push_state(0x504D4442);
    _bcopy(func_800042C0((u8 *) sp1C, sp18, 0, 0), &D_801270B0, 0xFD0);
    Port_SwapSpeciesTable();
    main_pool_pop_state(0x504D4442);
    return 0;
}

s32 func_8004B754(s32 a) {
    s32 r = -1;
    a = Port_ModBasis(a); // PORT: a mod's Pokémon has its basis's row (src/port/mods.h)
    if (a > 0 && a <= 0xfd)
        r = a - 1;
    else if (a >= 0xfe && a <= 0x116)
        r = 0xc8;
    else if (a == 0x117)
        r = 0x18;
    return r;
}

// PORT: func_8004C874 is declared in port_types.h
void *func_8004B7A4(s32 arg0) {
    void *result = NULL;
    s32 value = func_8004B754(arg0);
    if (Port_ShowdownBattle_SpeciesName(arg0) != NULL) return (void *)Port_ShowdownBattle_SpeciesName(arg0); // PORT
    if (Port_Gags_IsMissingno(arg0)) { // PORT: the Missingno Rental (the game's own text is "?????")
        return (void *)Port_Gags_MissingnoName;
    }
    if (value >= 0) {
        result = func_8004C874(0, value);
    }
    return result;
}


extern Vec3f D_800948D0;
extern Vec3f *Vec3f_FromVec3s(Vec3f *, Vec3s *);
extern Vec3s *Vec3s_FromVec3f(Vec3s *, Vec3f *);
extern s32 func_8004B754(s32 a);
s32 func_8004B7E0(s32 arg0, Vec3f *arg1) {
    s32 result = 0;
    s32 value;
    u32 packed;
    Vec3s vec;
    f32 scale;
    s16 turn;
    if (Port_ModPortrait(arg0, &arg1->x, &scale, &turn)) return 1; // PORT: a mod's Pokémon (src/port/mods.h)
    value = func_8004B754(arg0);
    *arg1 = D_800948D0;
    if (value >= 0) {
        // PORT: D_801270B0 is swapped to host order at load (Port_SwapSpeciesTable), so its records read natively
        packed = ((unk_D_801270B0 *)&D_801270B0)[value].unk_0C;
        vec.x = (s16)(packed >> 16) >> 6;
        vec.y = (s16)(packed >> 6) >> 4;
        vec.z = (s16)(packed << 6) >> 6;
        Vec3f_FromVec3s(arg1, &vec);
        result = 1;
    }
    return result;
}

f32 func_8004B888(s32 arg0) {
    f32 result = 1.0f;
    s32 value = func_8004B754(arg0);
    Vec3f offset;
    s16 turn;
    if (Port_ModPortrait(arg0, &offset.x, &result, &turn)) return result; // PORT: a mod's Pokémon (src/port/mods.h)
    if (value >= 0) {
        result = (f32)((unk_D_801270B0 *)&D_801270B0)[value].unk_00 / 100;
    }
    return result;
}

s32 func_8004B8E4(s32 arg0) {
    s32 result = 0;
    s32 value = func_8004B754(arg0);
    if (value >= 0) {
        result = ((unk_D_801270B0 *)&D_801270B0)[value].unk_02;
    }
    return result;
}

s16 func_8004B920(s32 arg0, s32 arg1) {
    s16 result = 0;
    s32 value = func_8004B754(arg0);
    if (value >= 0) {
        switch (arg1) {
        case 0:
            result = ((unk_D_801270B0 *)&D_801270B0)[value].unk_08;
            break;
        case 1:
            result = ((unk_D_801270B0 *)&D_801270B0)[value].unk_0A;
            break;
        }
        }
    return result;
}

s32 func_8004B98C(s32 arg0) {
    s32 result = 0;
    s32 value = func_8004B754(arg0);
    if (arg0 == 252) return 0; // PORT: the Substitute's doll in place of a missing model is never shiny
    if (value >= 0) {
        result = ((unk_D_801270B0 *)&D_801270B0)[value].unk_04;
        if (result != -1) {
            result = 2;
        } else {
            result = 1;
        }
    }
    return result;
}

Result_8004B9E0 func_8004B9E0(s32 arg0) {
    struct {
        s32 unused;
        Result_8004B9E0 result;
    } local;
    s32 index = func_8004B754(arg0);

    local.result.value = 0;
    if (index >= 0) {
        local.result.value = ((unk_D_801270B0 *)&D_801270B0)[index].unk_04;
        // PORT: GSC shiny colours: the Gold/Silver/Crystal shiny palette instead of the whole-model hue turn
        local.result.value = (s32)Port_GscShinyAdjustment(index + 1, (u32)local.result.value);
    }
    return local.result;
}

s32 func_8004BA34(s32 arg0) {
    s16 result = 0;
    s32 value = func_8004B754(arg0);
    if (value >= 0) {
        result = ((unk_D_801270B0 *)&D_801270B0)[value].unk_03;
    }
    return result;
}

extern u8 D_447D00[];
u8 *func_8004BA70(s32 arg0) {
    u8 *result;

    result = 0;
    switch (arg0) {
    case 0:
        result = Asset_LoadToSegment(0, D_447D00, D_4488E0, 0);
        break;
    case 1:
        result = Asset_LoadToSegment(0, D_4488E0, D_4494C0, 0);
        break;
    }
    return result;
}

// The icon pose table (func_8004BA70) is ROM data: 12-byte big-endian rows of
// s16 scale (percent), s16 unk_02, u32 packed 10-bit rotation, u8 frame.
f32 func_8004BAE8(u8 *arg0, s32 arg1) {
    f32 result = 1.0f;
    s32 value = func_8004B754(arg1);
    Vec3f offset;
    s16 turn;
    if (Port_ModPortrait(arg1, &offset.x, &result, &turn)) return result; // PORT: a mod's Pokémon
    if ((arg0 != NULL) && (value >= 0)) {
        result = (f32)(s16)Port_ReadBE16(arg0 + value * 0xC) / 100;
    }
    return result;
}

s16 func_8004BB58(u8 *arg0, s32 arg1) {
    s16 result = 0;
    s32 value = func_8004B754(arg1);
    Vec3f offset;
    f32 scale;
    if (Port_ModPortrait(arg1, &offset.x, &scale, &result)) return result; // PORT: a mod's Pokémon
    if ((arg0 != NULL) && (value >= 0)) {
        result = (s16)Port_ReadBE16(arg0 + value * 0xC + 2);
    }
    return result;
}

s32 func_8004BBA8(u8 *arg0, s32 arg1, Vec3f *arg2) {
    s32 result = 0;
    s32 value;
    u32 packed;
    Vec3s vec;

    f32 scale;
    s16 turn;
    if (Port_ModPortrait(arg1, &arg2->x, &scale, &turn)) return 1; // PORT: a mod's Pokémon
    value = func_8004B754(arg1);
    *arg2 = D_800948D0;
    if ((arg0 != NULL) && (value >= 0)) {
        packed = Port_ReadBE32(arg0 + value * 12 + 4);
        vec.x = (s16)(packed >> 16) >> 6;
        vec.y = (s16)(packed >> 6) >> 4;
        vec.z = (s16)(packed << 6) >> 6;
        Vec3f_FromVec3s(arg2, &vec);
        result = 1;
    }
    return result;
}

s32 func_8004BC6C(u8 *arg0, s32 arg1) {
    s16 result = 0;
    s32 value = func_8004B754(arg1);
    if (Port_ModHasModel(arg1)) return 0; // PORT: a mod's Pokémon
    if ((arg0 != NULL) && (value >= 0)) {
        result = arg0[value * 0xC + 8];
    }
    return result;
}

void func_8004BCBC(s32 arg0, Vec3f *arg1) {
    s32 value = func_8004B754(arg0);
    struct { Vec3s vec; s16 pad[3]; } storage;
    if (value >= 0) {
        Vec3s_FromVec3f(&storage.vec, arg1);
        ((unk_D_801270B0 *)&D_801270B0)[value].unk_0C =
            ((((unsigned short)(storage.vec.x ^ 0)) << 22) |
             ((storage.vec.y & 0xFFF) << 10)) | (storage.vec.z & 0x3FF);
    }
}

void func_8004BD28(s32 arg0, f32 arg1) {
    s32 value = func_8004B754(arg0);
    if (value >= 0) {
        ((unk_D_801270B0 *)&D_801270B0)[value].unk_00 = (s16)(arg1 * 100.0f);
    }
}

void func_8004BD78(s32 a, s16 b) {
    s32 i = func_8004B754(a);
    if (i >= 0)
        ((unk_D_801270B0 *)&D_801270B0)[i].unk_03 = (u8)b;
}

void func_8004BDB0(s32 arg0, s32 arg1, s16 arg2) {
    s32 value = func_8004B754(arg0);
    if (value >= 0) {
        switch (arg1) {
        case 0:
            *(s16 *)((u8 *)D_801270B8 + (value << 4)) = arg2;
            break;
        case 1:
            *(s16 *)((u8 *)D_801270BA + (value << 4)) = arg2;
            break;
        }
    }
}

void func_8004BE18(s32 a, s32 b) {
    s32 i = func_8004B754(a);
    if (i >= 0)
        ((unk_D_801270B0 *)&D_801270B0)[i].unk_04 = b;
}

extern void Dma_CopyChunks(u8 *arg0, u8 *arg1, u8 *arg2);// PORT: as defined in game/src/4420.c
s32 func_800356CC(s32);

void func_8004BE50(void) {
    s32 temp_v0;

    temp_v0 = func_800356CC(0xA);
    Dma_CopyChunks(&D_801270B0, temp_v0, temp_v0 + 0xFD0);
    Port_SwapSpeciesTable();
}

// PORT: arg0 is a host pointer to the pose table (func_8004BA70), big-endian rows of 12 bytes (readers: func_8004BAE8,
// func_8004BB58, func_8004BBA8, func_8004BC6C); it was an s32 (truncated the pointer) written in host order
void func_8004BE84(u8 *arg0, s32 arg1, f32 arg2) {
    s32 value = func_8004B754(arg1);
    if ((arg0 != NULL) && (value >= 0)) {
        Port_WriteBE16(arg0 + value * 0xC, (u16)(s16)(arg2 * 100.0f));
    }
}

s32 func_8004B754(s32);
void func_8004BEEC(u8 *arg0, s32 arg1, s16 arg2) {
    s32 temp_v0;

    temp_v0 = func_8004B754(arg1);
    if ((arg0 != NULL) && (temp_v0 >= 0)) {
        Port_WriteBE16(arg0 + temp_v0 * 0xC + 2, (u16)arg2);
    }
}

void func_8004BF3C(u8 *arg0, s32 arg1, Vec3f *arg2) {
    s32 value = func_8004B754(arg1);
    struct { Vec3s vec; s16 pad[3]; } storage;
    if ((arg0 != NULL) && (value >= 0)) {
        u32 packed;
        Vec3s_FromVec3f(&storage.vec, arg2);
        packed = ((((unsigned short)(storage.vec.x ^ 0)) << 22) |
                  ((storage.vec.y & 0xFFF) << 10)) | (storage.vec.z & 0x3FF);
        Port_WriteBE16(arg0 + value * 0xC + 4, (u16)(packed >> 16));
        Port_WriteBE16(arg0 + value * 0xC + 6, (u16)packed);
    }
}

void func_8004BFC4(u8 *arg0, s32 arg1, s16 arg2) {
    s32 temp_v0;

    temp_v0 = func_8004B754(arg1);
    if ((arg0 != NULL) && (temp_v0 >= 0)) {
        arg0[temp_v0 * 0xC + 8] = (u8) arg2;
    }
}
