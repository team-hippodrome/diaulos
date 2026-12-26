#include "global.h"
#include "615D0.h"
#include "4CC20.h"
#include "517E0.h"
#include "585D0.h"
#include "638E0.h"
#include "641E0.h"
#include "C180.h"
#include "35D40.h"
#include "4C2E0.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 Save_SetEntryTrainerInfo(s32, s32, void*, u8*, u16);



void GbText_SelectDefaultCharTable(void) {
    s32 mode;
    mode = Game_GetLanguageMode();
    switch (mode) {
    case 1:
        D_80097680 = D_80097380;
        break;
    case 2:
    case 3:
        D_80097680 = D_80097480;
        break;
    case 4:
    case 5:
        D_80097680 = D_80097580;
        break;
    }
}

u16 GbData_ReadU16BE(const u8* arg0) {
    return (u16)((arg0[0] << 8) | arg0[1]);
}

u32 GbData_ReadU24BE(const u8 *arg0) { return ((u32)arg0[0] << 16) | ((u32)arg0[1] << 8) | arg0[2]; }

void GbData_WriteU16BE(u8* arg0, s32 arg1) { arg0[0] = (arg1 >> 8) & 0xFF; arg0[1] = arg1 & 0xFF; }

void GbData_WriteU24BE(u8 *arg0, s32 arg1) {
    arg0[0] = (arg1 >> 16) & 0xFF;
    arg0[1] = (arg1 >> 8) & 0xFF;
    arg0[2] = arg1 & 0xFF;
}

u8 GbText_DecodeChar(u8 arg0) { extern u8 *D_80097680; return D_80097680[arg0]; }

u8 GbText_DecodeCharForMode(u8 value, s32 mode) {
    u8 *table;
    table = D_80097680;
    switch (mode) {
    case 1:
        table = D_80097380;
        break;
    case 2:
    case 3:
        table = D_80097480;
        break;
    case 4:
    case 5:
        table = D_80097580;
        break;
    }
    return table[value];
}

s32 GbText_EncodeChar(u8 arg0) {
    // PORT: an int index. The N64 one is a u8 that wraps forever when arg0 is not in the table (a letter the table
    // lacks, such as an accent from translated text with the English table); now it ends with 0, the not-found value.
    s32 i;
    for (i = 0; i < 0x100; i++) {
        if (arg0 == D_80097680[i]) {
            return i;
        }
    }
    return 0;
}

s32 GbText_EncodeCharForMode(u8 value, s32 mode) {
    u8 *table;
    //!bug: the byte index wraps forever if value is absent from the table.
    s32 i; // PORT: an int index, so an absent value ends with 0 (see GbText_EncodeChar)
    table = D_80097680;
    switch (mode) {
    case 1:
        table = D_80097380;
        break;
    case 2:
    case 3:
        table = D_80097480;
        break;
    case 4:
    case 5:
        table = D_80097580;
        break;
    }
    for (i = 0; i < 0x100; i++) {
        if (value == table[i]) {
            return i;
        }
    }
    return 0;
}

s8 *GbText_DecodeString(s8 *arg0, u8 *arg1) {
    s8 *result;
    result = arg0;
    while (*arg1 != 0x50) {
        *arg0++ = D_80097680[*arg1++];
    }
    *arg0 = 0;
    return result;
}

s8 *func_80060C50(s8 *arg0, u8 *arg1) {
    s8 *result;
    result = arg0;
    while (*arg1 != 0x50) {
        *arg0 = D_80097680[*arg1];
        arg0++;
        arg1++;
    }
    *arg0 = 0;
    return result;
}

s8 *GbText_Decode(s8 *arg0, u8 *arg1, s32 arg2) {
    s8 *result;
    result = arg0;
    while (*arg1 != 0x50) {
        *arg0++ = GbText_DecodeCharForMode(*arg1++, arg2);
    }
    *arg0 = 0;
    return result;
}

// PORT: Text_GetString is declared in port_types.h
s8 *GbText_DecodeTrainerName(s8 *arg0, u8 *arg1) {
    if (arg1[0] == 0x5D) {
        HAL_Strcpy(arg0, (s8 *)Text_GetString(0x41, 2));
        return arg0;
    } else {
        return GbText_DecodeString(arg0, arg1);
    }
}

u8 *GbText_EncodeString(u8 *arg0, s8 *arg1) {
    u8 *result;
    result = arg0;
    while (*arg1 != 0) {
        *arg0++ = GbText_EncodeChar(*arg1++);
    }
    *arg0 = 0x50;
    return result;
}

u8 *GbText_EncodeTrainerName(u8 *arg0, s8 *arg1) {
    u8 *result;

    if (HAL_Strcmp(arg1, (s8 *)Text_GetString(0x41, 2)) == 0) {
        result = arg0;
        *arg0++ = 0x5D;
        *arg0 = 0x50;
        return result;
    } else {
        return GbText_EncodeName(arg0, arg1);
    }
}

extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
extern void Pokemon_ValidateSpeciesForGbPort(void *, u8);
extern void Pokemon_ValidateMovesForGbPort(void *, u8);
extern void Pokemon_FixLevelAndStats(void *, s32);
s8 *GbText_DecodeName(void *arg0, void *arg1) { // PORT: was void; GbSave_GetPlayerName returns its v0
    u8 sp1C[11];
    _bcopy(arg1, sp1C, 0xA);
    sp1C[0xA] = 0x50;
    return GbText_DecodeString(arg0, sp1C);
}

void GbText_DecodeTrainerName10(void *arg0, void *arg1) {
    u8 sp1C[11];
    _bcopy(arg1, sp1C, 0xA);
    sp1C[0xA] = 0x50;
    GbText_DecodeTrainerName(arg0, sp1C);
}

extern char * func_80060F68(char *arg0, char *arg1);
u8 *GbText_EncodeName(void *arg0, void *arg1) {
    char sp1C[11];
    return GbText_EncodeString(arg0, (s8 *)func_80060F68(sp1C, arg1));
}

void GbText_DecodeName8(void *arg0, void *arg1) {
    u8 sp1C[9];
    _bcopy(arg1, sp1C, 8);
    sp1C[8] = 0x50;
    GbText_DecodeString(arg0, sp1C);
}

extern char * func_80060F68(char *arg0, char *arg1);
void GbText_EncodeBoxName(void *arg0, void *arg1) {
    char sp1C[19];
    GbText_EncodeString(arg0, func_80060F68(sp1C, arg1));
}

extern s8 *HAL_Strcpy(s8 *, s8 *); char *func_80060F68(char *arg0, char *arg1) { return (char *)HAL_Strcpy((s8 *)arg0, (s8 *)arg1); }

s32 GbData_GetDefaultFriendship(void) { return 0x46; }

s32 GbData_GetDefaultPokerus(void) { return 0; }

u8 GbData_ConvertCatchRateToItem(u8 arg0) {
    u8 *entry;
    entry = D_80097684;
    if (arg0 == 0) {
        return 0;
    }
    while (entry[0] != 0) {
        if (arg0 == entry[0]) {
            return entry[1];
        }
        entry += 2;
    }
    return arg0;
}

extern s32 Species_FromInternalIndex(s32);
void GbMon_UnpackGen1Box(u8 *arg0, u8 *arg1) {
    s32 i;
    u8 *src;
    u8 *dst;
    u8 value;
    ((unk_func_80060FF8 *)arg0)->unk_00 = Species_FromInternalIndex(arg1[0]);
    ((unk_func_80060FF8 *)arg0)->unk_01 = GbData_ConvertCatchRateToItem(arg1[7]);
    ((unk_func_80060FF8 *)arg0)->unk_26 = GbData_ReadU16BE(arg1 + 1);
    ((unk_func_80060FF8 *)arg0)->unk_24 = arg1[4];
    ((unk_func_80060FF8 *)arg0)->unk_06 = GbData_ReadU16BE(arg1 + 0xC);
    ((unk_func_80060FF8 *)arg0)->unk_08 = GbData_ReadU24BE(arg1 + 0xE);
    ((unk_func_80060FF8 *)arg0)->unk_0C = GbData_ReadU16BE(arg1 + 0x11);
    ((unk_func_80060FF8 *)arg0)->unk_0E = GbData_ReadU16BE(arg1 + 0x13);
    ((unk_func_80060FF8 *)arg0)->unk_10 = GbData_ReadU16BE(arg1 + 0x15);
    ((unk_func_80060FF8 *)arg0)->unk_12 = GbData_ReadU16BE(arg1 + 0x17);
    ((unk_func_80060FF8 *)arg0)->unk_14 = GbData_ReadU16BE(arg1 + 0x19);
    ((unk_func_80060FF8 *)arg0)->unk_16 = GbData_ReadU16BE(arg1 + 0x1B);
    for (i = 0; i < 4; i++) {
        if (arg1[i + 8] == 0) {
            break;
        }
        ((unk_func_80060FF8 *)arg0)->unk_02[i] = arg1[i + 8];
        ((unk_func_80060FF8 *)arg0)->unk_18[i] = arg1[i + 0x1D];
    }
    for (; i < 4; i++) {
        ((unk_func_80060FF8 *)arg0)->unk_02[i] = 0;
        ((unk_func_80060FF8 *)arg0)->unk_18[i] = 0;
    }
    ((unk_func_80060FF8 *)arg0)->unk_1C = GbData_GetDefaultFriendship();
    ((unk_func_80060FF8 *)arg0)->unk_20 = GbData_GetDefaultPokerus();
    ((unk_func_80060FF8 *)arg0)->unk_21 = 0;
    ((unk_func_80060FF8 *)arg0)->unk_22 = 0;
}

extern s32 GbData_ValidateSpeciesId(s32);
void GbMon_UnpackGen2Box(u8 *arg0, u8 *arg1) {
    s32 i;
    u8 *src;
    u8 *dst;
    u8 value;
    ((unk_func_80060FF8 *)arg0)->unk_00 = GbData_ValidateSpeciesId(arg1[0]);
    ((unk_func_80060FF8 *)arg0)->unk_01 = arg1[1];
    ((unk_func_80060FF8 *)arg0)->unk_24 = 0;
    ((unk_func_80060FF8 *)arg0)->unk_06 = GbData_ReadU16BE(arg1 + 6);
    ((unk_func_80060FF8 *)arg0)->unk_08 = GbData_ReadU24BE(arg1 + 8);
    ((unk_func_80060FF8 *)arg0)->unk_0C = GbData_ReadU16BE(arg1 + 0xB);
    ((unk_func_80060FF8 *)arg0)->unk_0E = GbData_ReadU16BE(arg1 + 0xD);
    ((unk_func_80060FF8 *)arg0)->unk_10 = GbData_ReadU16BE(arg1 + 0xF);
    ((unk_func_80060FF8 *)arg0)->unk_12 = GbData_ReadU16BE(arg1 + 0x11);
    ((unk_func_80060FF8 *)arg0)->unk_14 = GbData_ReadU16BE(arg1 + 0x13);
    ((unk_func_80060FF8 *)arg0)->unk_16 = GbData_ReadU16BE(arg1 + 0x15);
    for (i = 0; i < 4; i++) {
        if (arg1[i + 2] == 0) {
            break;
        }
        ((unk_func_80060FF8 *)arg0)->unk_02[i] = arg1[i + 2];
        ((unk_func_80060FF8 *)arg0)->unk_18[i] = arg1[i + 0x17];
    }
    for (; i < 4; i++) {
        ((unk_func_80060FF8 *)arg0)->unk_02[i] = 0;
        ((unk_func_80060FF8 *)arg0)->unk_18[i] = 0;
    }
    ((unk_func_80060FF8 *)arg0)->unk_1C = arg1[0x1B];
    ((unk_func_80060FF8 *)arg0)->unk_1D = arg1[0x1F];
    ((unk_func_80060FF8 *)arg0)->unk_20 = arg1[0x1C];
    ((unk_func_80060FF8 *)arg0)->unk_21 = arg1[0x1D];
    ((unk_func_80060FF8 *)arg0)->unk_22 = arg1[0x1E];
}

void Pokemon_UnpackSaveRecord(u8 *arg0, u8 *arg1) {
    _bcopy(arg1, arg0, 0x24);
    _bcopy(arg1 + 0x30, arg0 + 0x4C, 0xB);
    GbText_DecodeTrainerName10(arg0 + 0x34, arg1 + 0x24);
    GbText_DecodeTrainerName10(arg0 + 0x40, arg1 + 0x30);
    arg0[0x24] = 0;
}

extern u32 Pokemon_CalculateStat(s32, s32, u16, u16, u16);
void GbMon_UnpackGen1Party(u8 *arg0, u8 *arg1) {
    GbMon_UnpackGen1Box(arg0, arg1);
    ((unk_func_80060FF8 *)arg0)->unk_1D = arg1[0x21];
    ((unk_func_80060FF8 *)arg0)->unk_28 = GbData_ReadU16BE(arg1 + 0x22);
    ((unk_func_80060FF8 *)arg0)->unk_26 = GbData_ReadU16BE(arg1 + 1);
    ((unk_func_80060FF8 *)arg0)->unk_2A = GbData_ReadU16BE(arg1 + 0x24);
    ((unk_func_80060FF8 *)arg0)->unk_2C = GbData_ReadU16BE(arg1 + 0x26);
    ((unk_func_80060FF8 *)arg0)->unk_2E = GbData_ReadU16BE(arg1 + 0x28);
    ((unk_func_80060FF8 *)arg0)->unk_30 = Pokemon_CalculateStat(4, ((unk_func_80060FF8 *)arg0)->unk_00, ((unk_func_80060FF8 *)arg0)->unk_14, ((unk_func_80060FF8 *)arg0)->unk_1D, ((unk_func_80060FF8 *)arg0)->unk_16);
    ((unk_func_80060FF8 *)arg0)->unk_32 = Pokemon_CalculateStat(5, ((unk_func_80060FF8 *)arg0)->unk_00, ((unk_func_80060FF8 *)arg0)->unk_14, ((unk_func_80060FF8 *)arg0)->unk_1D, ((unk_func_80060FF8 *)arg0)->unk_16);
}

void GbMon_UnpackGen2Party(u8 *arg0, u8 *arg1) {
    GbMon_UnpackGen2Box(arg0, arg1);
    ((unk_func_80060FF8 *)arg0)->unk_24 = arg1[0x20];
    ((unk_func_80060FF8 *)arg0)->unk_28 = GbData_ReadU16BE(arg1 + 0x24);
    ((unk_func_80060FF8 *)arg0)->unk_26 = GbData_ReadU16BE(arg1 + 0x22);
    ((unk_func_80060FF8 *)arg0)->unk_2A = GbData_ReadU16BE(arg1 + 0x26);
    ((unk_func_80060FF8 *)arg0)->unk_2C = GbData_ReadU16BE(arg1 + 0x28);
    ((unk_func_80060FF8 *)arg0)->unk_2E = GbData_ReadU16BE(arg1 + 0x2A);
    ((unk_func_80060FF8 *)arg0)->unk_30 = GbData_ReadU16BE(arg1 + 0x2C);
    ((unk_func_80060FF8 *)arg0)->unk_32 = GbData_ReadU16BE(arg1 + 0x2E);
}

extern s32 Species_ToInternalIndex(s32);
void GbMon_PackGen1Box(u8 *arg0, u8 *arg1) {
    arg0[0] = Species_ToInternalIndex(((unk_func_80060FF8 *)arg1)->unk_00);
    GbData_WriteU16BE(arg0 + 1, ((unk_func_80060FF8 *)arg1)->unk_26);
    arg0[3] = ((unk_func_80060FF8 *)arg1)->unk_1D;
    arg0[4] = ((unk_func_80060FF8 *)arg1)->unk_24;
    arg0[5] = Pokemon_GetType1(((unk_func_80060FF8 *)arg1)->unk_00);
    arg0[6] = Pokemon_GetType2(((unk_func_80060FF8 *)arg1)->unk_00);
    arg0[7] = ((unk_func_80060FF8 *)arg1)->unk_01;
    GbData_WriteU16BE(arg0 + 0xC, ((unk_func_80060FF8 *)arg1)->unk_06);
    GbData_WriteU24BE(arg0 + 0xE, ((unk_func_80060FF8 *)arg1)->unk_08);
    GbData_WriteU16BE(arg0 + 0x11, ((unk_func_80060FF8 *)arg1)->unk_0C);
    GbData_WriteU16BE(arg0 + 0x13, ((unk_func_80060FF8 *)arg1)->unk_0E);
    GbData_WriteU16BE(arg0 + 0x15, ((unk_func_80060FF8 *)arg1)->unk_10);
    GbData_WriteU16BE(arg0 + 0x17, ((unk_func_80060FF8 *)arg1)->unk_12);
    GbData_WriteU16BE(arg0 + 0x19, ((unk_func_80060FF8 *)arg1)->unk_14);
    GbData_WriteU16BE(arg0 + 0x1B, ((unk_func_80060FF8 *)arg1)->unk_16);
    memcpy(arg0 + 8, ((unk_func_80060FF8 *)arg1)->unk_02, 4);
    memcpy(arg0 + 0x1D, ((unk_func_80060FF8 *)arg1)->unk_18, 4);
}

void GbMon_PackGen2Box(u8 *arg0, u8 *arg1) {
    arg0[0] = ((unk_func_80060FF8 *)arg1)->unk_00;
    arg0[1] = ((unk_func_80060FF8 *)arg1)->unk_01;
    GbData_WriteU16BE(arg0 + 6, ((unk_func_80060FF8 *)arg1)->unk_06);
    GbData_WriteU24BE(arg0 + 8, ((unk_func_80060FF8 *)arg1)->unk_08);
    GbData_WriteU16BE(arg0 + 0xB, ((unk_func_80060FF8 *)arg1)->unk_0C);
    GbData_WriteU16BE(arg0 + 0xD, ((unk_func_80060FF8 *)arg1)->unk_0E);
    GbData_WriteU16BE(arg0 + 0xF, ((unk_func_80060FF8 *)arg1)->unk_10);
    GbData_WriteU16BE(arg0 + 0x11, ((unk_func_80060FF8 *)arg1)->unk_12);
    GbData_WriteU16BE(arg0 + 0x13, ((unk_func_80060FF8 *)arg1)->unk_14);
    GbData_WriteU16BE(arg0 + 0x15, ((unk_func_80060FF8 *)arg1)->unk_16);
    arg0[0x1B] = ((unk_func_80060FF8 *)arg1)->unk_1C;
    arg0[0x1C] = ((unk_func_80060FF8 *)arg1)->unk_20;
    arg0[0x1D] = ((unk_func_80060FF8 *)arg1)->unk_21;
    arg0[0x1E] = ((unk_func_80060FF8 *)arg1)->unk_22;
    arg0[0x1F] = ((unk_func_80060FF8 *)arg1)->unk_1D;
    memcpy(arg0 + 2, ((unk_func_80060FF8 *)arg1)->unk_02, 4);
    memcpy(arg0 + 0x17, ((unk_func_80060FF8 *)arg1)->unk_18, 4);
}

void Pokemon_PackSaveRecord(void *arg0, void *arg1) {
    _bcopy(arg1, arg0, 0x24);
    _bcopy((u8 *)arg1 + 0x4C, (u8 *)arg0 + 0x30, 0xB);
    GbText_EncodeName((u8 *)arg0 + 0x24, (u8 *)arg1 + 0x34);
}

void GbMon_PackGen1Party(u8 *arg0, u8 *arg1) {
    GbMon_PackGen1Box(arg0, arg1);
    arg0[0x21] = ((unk_func_80060FF8 *)arg1)->unk_1D;
    GbData_WriteU16BE(arg0 + 0x22, ((unk_func_80060FF8 *)arg1)->unk_28);
    GbData_WriteU16BE(arg0 + 0x24, ((unk_func_80060FF8 *)arg1)->unk_2A);
    GbData_WriteU16BE(arg0 + 0x26, ((unk_func_80060FF8 *)arg1)->unk_2C);
    GbData_WriteU16BE(arg0 + 0x28, ((unk_func_80060FF8 *)arg1)->unk_2E);
    GbData_WriteU16BE(arg0 + 0x2A, Pokemon_CalculateStat(6, ((unk_func_80060FF8 *)arg1)->unk_00, ((unk_func_80060FF8 *)arg1)->unk_14, ((unk_func_80060FF8 *)arg1)->unk_1D, ((unk_func_80060FF8 *)arg1)->unk_16));
}

void GbData_WriteGen2PartyMon(u8 *arg0, u8 *arg1) {
    GbMon_PackGen2Box(arg0, arg1);
    arg0[0x20] = ((unk_func_80060FF8 *)arg1)->unk_24;
    if (((unk_func_80060FF8 *)arg1)->unk_1E & 1) {
        ((unk_func_80060FF8 *)arg1)->unk_26 = 0;
    }
    GbData_WriteU16BE(arg0 + 0x22, ((unk_func_80060FF8 *)arg1)->unk_26);
    GbData_WriteU16BE(arg0 + 0x24, ((unk_func_80060FF8 *)arg1)->unk_28);
    GbData_WriteU16BE(arg0 + 0x26, ((unk_func_80060FF8 *)arg1)->unk_2A);
    GbData_WriteU16BE(arg0 + 0x28, ((unk_func_80060FF8 *)arg1)->unk_2C);
    GbData_WriteU16BE(arg0 + 0x2A, ((unk_func_80060FF8 *)arg1)->unk_2E);
    GbData_WriteU16BE(arg0 + 0x2C, ((unk_func_80060FF8 *)arg1)->unk_30);
    GbData_WriteU16BE(arg0 + 0x2E, ((unk_func_80060FF8 *)arg1)->unk_32);
}

u16 StatExpSqrt(u16 arg0) { u16 i; for (i = 1; i < 255; i++) { if ((i * i) >= arg0) break; } return i; }

u16 Pokemon_GetDVForStat(s32 stat, u16 dvs) {
    //!bug: stat values outside 0..6 leave result uninitialized.
    u16 result;
    switch (stat) {
    case 0:
        result = ((dvs & 0x1000) >> 9) | ((dvs & 0x100) >> 6) | ((dvs & 0x10) >> 3) | (dvs & 1);
        break;
    case 1:
        result = (dvs >> 12) & 0xF;
        break;
    case 2:
        result = (dvs >> 8) & 0xF;
        break;
    case 3:
        result = (dvs >> 4) & 0xF;
        break;
    case 4:
    case 5:
    case 6:
        result = dvs & 0xF;
        break;
    }
    return result;
}

extern u8 Pokemon_GetBaseStat(u8, u8);
u32 Pokemon_CalculateStat(s32 stat, s32 species, u16 stat_exp, u16 level, u16 dvs) {
    u16 result;
    u16 base;
    u16 dv;
    s32 effort;
    base = Pokemon_GetBaseStat((u8)species, (u8)stat);
    dv = Pokemon_GetDVForStat(stat, dvs);
    effort = StatExpSqrt(stat_exp);
    if (stat == 0) {
        result = (((effort / 4) + (base + dv) * 2) * level) / 100;
        result += level + 10;
    } else {
        result = ((((effort / 4) + (base + dv) * 2) * level) / 100) + 5;
    }
    if (result >= 1000) {
        result = 999;
    }
    return result;
}

u16 Pokemon_ClampCurrentStat(s32 stat, s32 species, u16 stat_exp, u16 level, u16 dvs, u16 current) {
    struct {
        u16 minimum;
        s32 maximum;
    } limits;

    Pokemon_GetBaseStat((u8)species, (u8)stat);
    Pokemon_GetDVForStat(stat, dvs);
    limits.minimum = Pokemon_CalculateStat(stat, species, 0, level, dvs);
    limits.maximum = Pokemon_CalculateStat(stat, species, stat_exp, level, dvs);
    if (limits.maximum < current) {
        current = limits.maximum;
    }
    if (current < limits.minimum) {
        current = limits.minimum;
    }
    return current;
}

extern u16 Pokemon_LevelFromExp(s32, s32);
void Pokemon_RecalcStats(u8 *arg0) {
    ((unk_func_80060FF8 *)arg0)->unk_1D = Pokemon_LevelFromExp(((unk_func_80060FF8 *)arg0)->unk_00, (s32)((unk_func_80060FF8 *)arg0)->unk_08);
    ((unk_func_80060FF8 *)arg0)->unk_28 = Pokemon_CalculateStat(0, (s32)((unk_func_80060FF8 *)arg0)->unk_00, (s32)((unk_func_80060FF8 *)arg0)->unk_0C, ((unk_func_80060FF8 *)arg0)->unk_1D, (s32)((unk_func_80060FF8 *)arg0)->unk_16);
    ((unk_func_80060FF8 *)arg0)->unk_2A = Pokemon_CalculateStat(1, (s32)((unk_func_80060FF8 *)arg0)->unk_00, (s32)((unk_func_80060FF8 *)arg0)->unk_0E, (s32)((unk_func_80060FF8 *)arg0)->unk_1D, (s32)((unk_func_80060FF8 *)arg0)->unk_16);
    ((unk_func_80060FF8 *)arg0)->unk_2C = Pokemon_CalculateStat(2, (s32)((unk_func_80060FF8 *)arg0)->unk_00, (s32)((unk_func_80060FF8 *)arg0)->unk_10, (s32)((unk_func_80060FF8 *)arg0)->unk_1D, (s32)((unk_func_80060FF8 *)arg0)->unk_16);
    ((unk_func_80060FF8 *)arg0)->unk_2E = Pokemon_CalculateStat(3, (s32)((unk_func_80060FF8 *)arg0)->unk_00, (s32)((unk_func_80060FF8 *)arg0)->unk_12, (s32)((unk_func_80060FF8 *)arg0)->unk_1D, (s32)((unk_func_80060FF8 *)arg0)->unk_16);
    ((unk_func_80060FF8 *)arg0)->unk_30 = Pokemon_CalculateStat(4, (s32)((unk_func_80060FF8 *)arg0)->unk_00, (s32)((unk_func_80060FF8 *)arg0)->unk_14, (s32)((unk_func_80060FF8 *)arg0)->unk_1D, (s32)((unk_func_80060FF8 *)arg0)->unk_16);
    ((unk_func_80060FF8 *)arg0)->unk_32 = Pokemon_CalculateStat(5, (s32)((unk_func_80060FF8 *)arg0)->unk_00, (s32)((unk_func_80060FF8 *)arg0)->unk_14, (s32)((unk_func_80060FF8 *)arg0)->unk_1D, (s32)((unk_func_80060FF8 *)arg0)->unk_16);
}

u16 Pokemon_StatExpForTarget(s32 stat, s32 species, u16 target, u16 level, u16 dvs) {
    s32 i;
    s32 value;
    for (i = 1; i < 0xFFFF; i += 2) {
        value = Pokemon_CalculateStat(stat, species, (u16)(i + 2), level, dvs);
        if (target < value) {
            break;
        }
    }
    return i;
}

s32 Pokemon_ExpForLevel(s32 arg0, u16 arg1) {
    s32 sp1C;
    u8 temp_v0;
    temp_v0 = Pokemon_GetGrowthRate(arg0 & 0xFF);
    switch (temp_v0) {
    case 0: sp1C = arg1 * arg1 * arg1; break;
    case 1: sp1C = (((s32)(arg1 * arg1 * arg1 * 3) / 4) + (arg1 * 0xA * arg1)) - 0x1E; break;
    case 2: sp1C = (((s32)(arg1 * arg1 * arg1 * 3) / 4) + (arg1 * 0x14 * arg1)) - 0x46; break;
    case 3: sp1C = ((((s32)(arg1 * arg1 * arg1 * 6) / 5) - (arg1 * 0xF * arg1)) + (arg1 * 0x64)) - 0x8C; break;
    case 4: sp1C = (s32)(arg1 * arg1 * arg1 * 4) / 5; break;
    case 5: sp1C = (s32)(arg1 * arg1 * arg1 * 5) / 4; break;
    }
    return sp1C;
}

u32 Pokemon_LevelFromExpWithHint(s32 species, u32 experience, u8 level) {
    u8 lower = 2;
    u8 upper = 101;
    u32 current_exp;
    u32 next_exp;
    if (level < 2) {
        level = 2;
    }
    if (level > 100) {
        level = 100;
    }
    while (1) {
        current_exp = Pokemon_ExpForLevel(species, level);
        next_exp = Pokemon_ExpForLevel(species, level + 1);
        if (experience < current_exp) {
            upper = level;
            level = (level + lower) / 2;
            if (level < 3) {
                level = 2;
                break;
            }
        } else if (next_exp < experience) {
            lower = level;
            level = (upper + level) / 2;
            if (level >= 100) {
                level = 100;
                break;
            }
        } else {
            if (experience == next_exp) {
                level++;
                if (level > 100) {
                    level = 100;
                }
            }
            break;
        }
    }
    return level;
}

u16 Pokemon_LevelFromExp(s32 species, s32 experience) {
    s32 i;
    for (i = 2; i < 100; i++) {
        if ((u32)experience < (u32)Pokemon_ExpForLevel(species, (u16)(i + 1))) {
            break;
        }
    }
    return i;
}

void Pokemon_HealFully(u8 *arg0) {
    s32 i;
    u8 *p;

    ((unk_func_80060FF8 *)arg0)->unk_26 = ((unk_func_80060FF8 *)arg0)->unk_28;
    ((unk_func_80060FF8 *)arg0)->unk_24 = 0;
    p = arg0;
    i = 0;
    do {
        if (p[2] != 0) {
            p[0x18] = Move_GetMaxPp(p[2], p[0x18]);
        }
        i++;
        p++;
    } while (i != 4);
}

extern s32 _bcmp(const void *, const void *, s32); s32 GbSave_PlayerIdentityMatches(const void *a, const void *b) { return _bcmp(a, b, 0xD) == 0; }

extern u8 D_800976A0[]; u8 func_80061FD0(s32 index) { return D_800976A0[index]; }

s32 Species_ToInternalIndex(s32 index) { if (index <= 0 || index >= 0x98) return 0; return D_800976D7[index]; }

s32 Species_FromInternalIndex(s32 index) { if (index <= 0 || index >= 0xBF) return 0xFC; return D_8009776F[index]; }

s32 GbData_ValidateSpeciesId(s32 value) { if (value > 0 && value < 0xFC) return value; return 0xFC; }

void Deck_InitializeSaveBackend(u8 *arg0) {
    S1_DeckHandle *s0;
    s0 = (S1_DeckHandle *)arg0;
    if (s0->mode == 1) {
        s0->dirty = s0->dirty | 1;
        Save_SetRecordEntryCount(s0->deckType, s0->slot, 0);
    }
    s0->count = Save_GetRecordEntrySize(s0->deckType);
    s0->capacity = Save_GetRecordCapacity(s0->deckType);
    s0->recordSize = Save_GetRecordEntryCount(s0->deckType, s0->slot);
    if (s0->mode == 2) {
        s0->cursor = s0->recordSize;
    } else {
        s0->cursor = 0;
    }
}

extern s32 GbSave_GetRecordSize(s32);
extern s32 GbSave_GetRecordCapacity(s32);
extern s32 GbSave_GetRecordCount(s32, s32, s32);
void Deck_InitializeBoxBackend(u8 *arg0) {
    u8 *s0;
    s0 = arg0;
    if (s0[0] == 1) {
        GbSave_TruncateRecordCount(s0[1], s0[2], s0[3], 0);
    }
    if (s0[0] != 0) {
        s0[4] = s0[4] | 1;
    }
    *(u16 *)(s0 + 8) = GbSave_GetRecordSize(s0[1]);
    *(u16 *)(s0 + 6) = GbSave_GetRecordCapacity(s0[1]);
    s0[5] = GbSave_GetRecordCount(s0[1], s0[2], s0[3]);
    if (s0[0] == 2) {
        *(u16 *)(s0 + 0xA) = s0[5];
    } else {
        *(u16 *)(s0 + 0xA) = 0;
    }
}

// PORT: Util_Malloc is declared in port_types.h
u8 *Deck_Open(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 temp_v1;
    u8 *temp_v0;
    u8 *var_s0;
    var_s0 = NULL;
    if ((arg1 >= 0) && (arg1 < 4)) {
        temp_v0 = Util_Malloc(0xC);
        var_s0 = temp_v0;
        if (temp_v0 != NULL) {
            temp_v0[0] = arg3;
            temp_v0[1] = arg0;
            temp_v0[2] = arg1;
            temp_v0[3] = arg2;
            temp_v1 = arg0 & 0xF0;
            temp_v0[4] = 0;
            switch (temp_v1) {
            case 16:
                Deck_InitializeSaveBackend(var_s0);
                break;
            case 32:
                Deck_InitializeBoxBackend(var_s0);
                break;
            }
        }
    }
    return var_s0;
}

S1_DeckHandle* Deck_OpenAndSetName(s32 arg0, s32 arg1, s32 arg2, s32 arg3, char* arg4, u16 arg5) {
    S1_DeckHandle* sp24;
    S1_DeckHandle* temp_v0;
    S1_DeckHandle* var_v1;

    sp24 = Deck_Open(arg0, arg1, arg2, 1);
    if ((sp24 != NULL) && (arg0 & 0xF0)) {
        Save_SetEntryTrainerInfo(arg0, arg2, arg3, arg4, arg5);
    }
    return sp24;
}

extern void Save_InvalidateTypedRecord(s32, s32); extern void Util_Free(void *);
s32 Deck_CloseAndInvalidate(u8 *arg0) { s32 result = 0; if ((arg0[1] & 0x10) && (arg0[4] & 1)) { Save_InvalidateTypedRecord(arg0[1], arg0[3]); result = 1; } Util_Free(arg0); return result; }

extern s32 Save_CommitTypedRecord(s32, s32);
// PORT: Util_Free is declared in port_types.h
s32 Deck_Close(u8 *arg0) { s32 result = 0; if ((arg0[1] & 0x10) && (arg0[4] & 1)) { Save_CommitTypedRecord(arg0[1], arg0[3]); result = 1; } Util_Free(arg0); return result; }

s32 Deck_SetCursor(u8 *arg0, s32 arg1) { s32 result = 0; if (((S1_DeckHandle *)arg0)->recordSize >= arg1) { ((S1_DeckHandle *)arg0)->cursor = arg1; result = 1; } return result; }

extern s32 Deck_ReadSaveEntry(s32, s32, s32, u8 *);
// PORT: GbSave_ReadRecord is declared in 585D0.h
s32 Deck_ReadEntries(u8 *buffer, s32 remaining, u8 *handle) {
    s32 cursor;
    s32 success;
    s32 transferred = 0;
    while (remaining-- > 0 && ((cursor = *(s16 *)(handle + 10)) < handle[5])) {
        success = 0;
        switch (handle[1] & 0xF0) {
        case 0x10:
            success = Deck_ReadSaveEntry(handle[1], handle[3], cursor, buffer);
            break;
        case 0x20:
            success = GbSave_ReadRecord(handle[1], handle[2], handle[3], cursor, buffer);
            break;
        }
        if (success == 0) {
            break;
        }
        (*(s16 *)(handle + 10))++;
        transferred++;
        buffer += *(s16 *)(handle + 8);
    }
    return transferred;
}

extern s32 Save_WriteRecordEntry(s32, s32, s32, u8 *);
// PORT: GbSave_WriteRecord is declared in 585D0.h
extern s32 GbSave_GetRecordCount(s32, s32, s32);
s32 Deck_WriteEntries(u8 *buffer, s32 remaining, u8 *handle) {
    s32 cursor;
    s32 success;
    s32 transferred = 0;
    while (remaining-- > 0 && ((cursor = *(s16 *)(handle + 10)) < *(s16 *)(handle + 6))) {
        success = 0;
        switch (handle[1] & 0xF0) {
        case 0x10:
            success = Save_WriteRecordEntry(handle[1], handle[3], cursor, buffer);
            handle[5] = Save_GetRecordEntryCount(handle[1], handle[3]);
            break;
        case 0x20:
            success = GbSave_WriteRecord(handle[1], handle[2], handle[3], cursor, buffer);
            handle[5] = GbSave_GetRecordCount(handle[1], handle[2], handle[3]);
            break;
        }
        if (success == 0) {
            break;
        }
        (*(s16 *)(handle + 10))++;
        transferred++;
        buffer += *(s16 *)(handle + 8);
        handle[4] |= 1;
    }
    return transferred;
}

// Copies species arg1's name into arg0. PORT: arg0 and the result are pointers (were s32).
char *Text_CopySpeciesName(char *arg0, s32 arg1) {
    extern char *func_80060F68(char *, char *);
    func_80060F68(arg0, Species_GetName(arg1));
    return arg0;
}

extern s32 GbText_IsValid(void *);
// PORT: Text_GetString is declared in port_types.h
void GbMail_ImportRecord(u8 *dest, u8 *src) {
    s32 language = 1;
    _bcopy(src, dest + 0x44, 33);
    dest[0x65] = 0x50;
    _bcopy(src + 0x29, dest + 0x42, 2);
    if (src[0x29] == 0x84) {
        switch (src[0x2A]) {
        case 0x85:
            language = 2;
            break;
        case 0x86:
            language = 3;
            break;
        case 0x88:
            language = 4;
            break;
        case 0x92:
            language = 5;
            break;
        }
    }
    if (GbText_IsValid(dest + 0x44)) {
        GbText_Decode((s8 *)dest, dest + 0x44, language);
    } else {
        HAL_Strcpy((s8 *)dest, (s8 *)Text_GetString(0x41, 5));
    }
    GbText_DecodeName(dest + 0x66, src + 0x21);
    ((unk_func_8006276C_arg1 *)dest)->unk_72 = GbData_ReadU16BE(src + 0x2B);
    ((unk_func_8006276C_arg1 *)dest)->unk_74 = ((unk_func_8006276C_arg0 *)src)->unk_2D;
    if (((unk_func_8006276C_arg1 *)dest)->unk_74 == 0 || ((unk_func_8006276C_arg1 *)dest)->unk_74 >= 252) {
        ((unk_func_8006276C_arg1 *)dest)->unk_74 = 132;
    }
    ((unk_func_8006276C_arg1 *)dest)->unk_75 = ((unk_func_8006276C_arg0 *)src)->unk_2E;
    if (!Item_IsMail(((unk_func_8006276C_arg1 *)dest)->unk_75)) {
        ((unk_func_8006276C_arg1 *)dest)->unk_75 = 186;
    }
}

void GbMail_ExportRecord(u8 *arg0, u8 *arg1) { // PORT: pointers (were s32)
    s32 pad_frame[2];
    s32 sp24;

    GbText_EncodeName(&sp24, ((unk_func_8006276C_arg1 *)arg1)->unk_66);
    _bcopy(((unk_func_8006276C_arg1 *)arg1)->unk_44, (void *) arg0, 0x21);
    _bcopy(&sp24, ((unk_func_8006276C_arg0 *)arg0)->unk_21, 8);
    _bcopy(((unk_func_8006276C_arg1 *)arg1)->unk_42, &((unk_func_8006276C_arg0 *)arg0)->unk_29, 2);
    GbData_WriteU16BE(((unk_func_8006276C_arg0 *)arg0)->unk_2B, (s32) ((unk_func_8006276C_arg1 *)arg1)->unk_72);
    ((unk_func_8006276C_arg0 *)arg0)->unk_2D = ((unk_func_8006276C_arg1 *)arg1)->unk_74;
    ((unk_func_8006276C_arg0 *)arg0)->unk_2E = ((unk_func_8006276C_arg1 *)arg1)->unk_75;
}

void func_800627F0(s32 arg0, s32 arg1) {}

void func_800627FC(s32 arg0, s32 arg1) {}

extern s32 GbSave_IsGen1Cartridge(s32);
void Pokemon_ValidateSpeciesForGbPort(void *record, u8 port) {
    u8 *mon = record;
    s32 limit;
    s32 species;
    s32 i;
    if (GbSave_IsGen1Cartridge(port)) {
        limit = 151;
    } else {
        limit = 251;
    }
    species = mon[0];
    if (species <= 0 || limit < species) {
        mon[0] = 132;
        for (i = 0; i < 4; i++) {
            mon[2 + i] = 0;
            mon[0x18 + i] = 0;
        }
    }
}

extern u8 *Pokemon_GetLearnset(u8);
extern u8 Move_GetBasePp(u8);
void Pokemon_ValidateMovesForGbPort(void *record, u8 port) {
    u8 *mon = record;
    u8 *p;
    s32 i;
    s32 limit;
    u8 old_pp;
    u8 max_pp;
    if (GbSave_IsGen1Cartridge(port)) {
        limit = 165;
    } else {
        limit = 251;
    }
    i = 0;
    p = mon;
    for (; i < 4; i++, p++) {
        if (p[2] == 0 || limit < p[2]) {
            break;
        }
        old_pp = p[0x18];
        max_pp = Move_GetMaxPp(p[2], old_pp);
        if ((max_pp & 0x3F) < (old_pp & 0x3F)) {
            p[0x18] = max_pp;
        }
    }
    for (; i < 4; i++, p++) {
        p[2] = 0;
    }
    if (mon[2] == 0) {
        mon[2] = ((u8 *)Pokemon_GetLearnset(mon[0]))[1];
        mon[0x18] = Move_GetBasePp(mon[2]);
    }
}

void Pokemon_FixLevelAndStats(void *record, s32 mode) {
    unk_func_80060FF8 *mon = record;
    u8 level;
    s32 value;
    u8 species;
    u16 dvs;
    level = mon->unk_1D;
    mon->unk_1D = Pokemon_LevelFromExpWithHint(mon->unk_00, mon->unk_08, level);
    value = mon->unk_1D;
    if (value != level) {
        mon->unk_08 = Pokemon_ExpForLevel(mon->unk_00, value);
        value = mon->unk_1D;
        level = value;
    }
    if (mon->unk_01 == 0xFF) {
        mon->unk_01 = 0;
    }
    species = mon->unk_00;
    value = species;
    dvs = mon->unk_16;
    if (mode != 1) {
        mon->unk_28 = Pokemon_CalculateStat(0, species, mon->unk_0C, level, dvs);
        mon->unk_2A = Pokemon_CalculateStat(1, value, mon->unk_0E, level, dvs);
        mon->unk_2C = Pokemon_CalculateStat(2, value, mon->unk_10, level, dvs);
        mon->unk_2E = Pokemon_CalculateStat(3, value, mon->unk_12, level, dvs);
        mon->unk_30 = Pokemon_CalculateStat(4, value, mon->unk_14, level, dvs);
        mon->unk_32 = Pokemon_CalculateStat(5, value, mon->unk_14, level, dvs);
        if (!(mon->unk_1E & 1) && mode != 2) {
            mon->unk_26 = mon->unk_28;
        }
    } else {
        mon->unk_28 = Pokemon_ClampCurrentStat(0, species, mon->unk_0C, level, dvs, mon->unk_28);
        mon->unk_2A = Pokemon_ClampCurrentStat(1, value, mon->unk_0E, level, dvs, mon->unk_2A);
        mon->unk_2C = Pokemon_ClampCurrentStat(2, value, mon->unk_10, level, dvs, mon->unk_2C);
        mon->unk_2E = Pokemon_ClampCurrentStat(3, value, mon->unk_12, level, dvs, mon->unk_2E);
        mon->unk_30 = Pokemon_ClampCurrentStat(4, value, mon->unk_14, level, dvs, mon->unk_30);
        mon->unk_32 = Pokemon_ClampCurrentStat(5, value, mon->unk_14, level, dvs, mon->unk_32);
        if (mon->unk_28 < mon->unk_26) {
            mon->unk_26 = mon->unk_28;
        }
    }
}

extern void Pokemon_FixLevelAndStats(void *, s32);
void Pokemon_SanitizeImported(void *arg0, s32 arg1, s32 arg2) {
    Pokemon_ValidateSpeciesForGbPort(arg0, arg1);
    Pokemon_ValidateMovesForGbPort(arg0, arg1);
    Pokemon_FixLevelAndStats(arg0, arg2);
}

s32 func_80062C18(s32 arg0) { return 1; }

s32 GbText_IsValid(void *arg0) { return 1; }

void GbMail_SetNationalityForLanguage(u8 *arg0) {
    s32 temp_v0 = Game_GetLanguageMode();

    switch (temp_v0) {
    case 1:
        arg0[0x42] = 0x84;
        arg0[0x43] = 0x84;
        break;
    case 2:
        arg0[0x42] = 0x84;
        arg0[0x43] = 0x85;
        break;
    case 3:
        arg0[0x42] = 0x84;
        arg0[0x43] = 0x86;
        break;
    case 4:
        arg0[0x42] = 0x84;
        arg0[0x43] = 0x88;
        break;
    case 5:
        arg0[0x42] = 0x84;
        arg0[0x43] = 0x92;
        break;
    }
}
