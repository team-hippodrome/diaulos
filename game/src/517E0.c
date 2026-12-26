#include "global.h"
#include "517E0.h"
#include "3280.h"
#include "4420.h"
#include "4CC20.h"
#include "35D60.h"
#include "26850.h"
#include "../../src/port/DiaulosPort.h" // PORT: Port_BeginFlashBankWrite
#include "enhancements/enhancements.h" // PORT: the Gym Leader Castle's Cup format (glc_cups.c)


// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void func_8004C594();
extern void Save_GetOptions();
extern void Announcer_SetEnabled();
extern s32 Save_EnsureBankLoaded(s32 arg0);
void Save_InitAtBoot(void) {
    s32 i;
    struct { u8 a; u8 b; u16 pad[7]; } local;
    u8 *ptr;
    main_pool_push_state(0x424B5550);
    ptr = D_801281F0;
    for (i = 0; i < 14; i++) {
        func_8004C594(2, i + 1);
        Text_FormatString(ptr, 0x20, 0x41, 1);
        ptr += 0x20;
    }
    Save_EnsureBankLoaded(3);
    Save_GetOptions(&local);
    Audio_SetSoundMode(func_80035160(local.a));
    if (local.b & 1) {
        Announcer_SetEnabled(1);
    } else {
        Announcer_SetEnabled(0);
    }
    main_pool_pop_state(0x424B5550);
}

// PORT: the four save banks (N64: 0xC-byte entries at D_801281C0: flags, then the primary and backup copies, which
// are host pointers here). A struct of host types, reached by index.
typedef struct SaveBank {
    s32 flags; // 1 loaded, 2 dirty
    u8 *primary;
    u8 *backup;
} SaveBank;
static SaveBank sSaveBanks[4];
struct Func80050CACEntry {
    s32 unk0;
    u8 *unk4; // PORT: was s32
    u8 *unk8; // PORT: was s32
};
u8 *Save_GetBankBuffer(s32 arg0, s32 arg1) { // PORT: returns the bank's copy (was s32)
    struct Func80050CACEntry *temp_v0;
    u8 *var_v1 = NULL;
    temp_v0 = (struct Func80050CACEntry *)((u8 *)&sSaveBanks[arg0]);
    if ((temp_v0->unk0 & 1) != 0) {
        if (arg1 == 0) {
            var_v1 = temp_v0->unk4;
        } else {
            var_v1 = temp_v0->unk8;
        }
    }
    return var_v1;
}

extern s32 D_800972B0[]; s32 func_80050CF8(s32 arg0){s32 result=0;if(arg0>=0&&arg0<4)result=D_800972B0[arg0];return result;}

s32 Save_GetRecordBank(s32 arg0, s32 arg1) {
    s32 result = -1;
    switch (arg0) {
    case 0x10: result = arg1 / 4; break;
    case 0x11: result = (arg1 > 0) ? 2 : 1; break;
    case 0x12: result = 3; break;
    case 0x13: result = 3; break;
    case 0x14: result = 3; break;
    case 0x15: result = 3; break;
    case 0x16: result = 1; break;
    case 0x17: result = 1; break;
    case 0x18: result = 3; break;
    case 0x19: result = 3; break;
    case 0x1A: result = 3; break;
    case 0x1B: result = 3; break;
    case 0x1C: result = 3; break;
    case 0x1D: result = 3; break;
    case 0x1E: result = 3; break;
    }
    return result;
}

s32 Save_GetRecordSize(s32 arg0) {
    s32 result = 0;
    switch (arg0) {
    case 0x10: result = 0x180; break;
    case 0x11: result = 0x4D8; break;
    case 0x12: result = 0x20C; break;
    case 0x13: result = 0x54; break;
    case 0x14: result = 0x60; break;
    case 0x15: result = 0x1A0; break;
    case 0x16: result = 0x936; break;
    case 0x17: result = 0x58A; break;
    case 0x18: result = 0x250; break;
    case 0x19: result = 0x1B10; break;
    case 0x1A: result = 0x490; break;
    case 0x1B: result = 0xBD0; break;
    case 0x1C: result = 0x3F0; break;
    case 0x1D: result = 0x648; break;
    case 0x1E: result = 0x50; break;
    }
    return result;
}

extern s32 Save_GetRecordBank(s32, s32);
u8 *Save_GetTeamRecord(s32 arg0, s32 arg1, s32 arg2) { // PORT: returns the record (was s32)
    s32 temp_v0;
    u8 *var_v1;
    temp_v0 = Save_GetRecordBank(0x10, arg1);
    if (arg0 != 0) {
        goto block_2;
    }
    var_v1 = sSaveBanks[temp_v0].primary + ((arg1 % 4) * 0xF00) + (arg2 * 0x180);
    goto block_3;
block_2:
    var_v1 = sSaveBanks[temp_v0].backup + ((arg1 % 4) * 0xF00) + (arg2 * 0x180);
block_3:
    return var_v1;
}

extern s32 Save_GetRecordBank(s32, s32);
u8 *func_80050F60(s32 arg0, s32 arg1) { // PORT: returns the record (was s32)
    s32 temp_v0;
    u8 *var_a0;
    u8 *var_a2;
    s32 var_v1;
    temp_v0 = Save_GetRecordBank(0x11, arg1);
    if (arg0 == 0) var_a2 = sSaveBanks[temp_v0].primary;
    else var_a2 = sSaveBanks[temp_v0].backup;
    if (arg1 > 0) {
        var_v1 = arg1 - 1;
    } else {
        var_v1 = arg1;
    }
    var_a0 = var_a2;
    if (temp_v0 == 2) var_a0 += var_v1 * 0x4D8;
    else var_a0 += var_v1 * 0x4D8 + 0x1E00;
    return var_a0;
}

extern s32 Save_GetRecordBank(s32, s32);
void *Save_GetItemStorageRecord(s32 arg0, s32 arg1) {
    s32 idx = Save_GetRecordBank(0x12, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + (arg1 * 0x20C) + 0x200);
    } else {
        result = (void *)(sSaveBanks[idx].backup + (arg1 * 0x20C) + 0x200);
    }
    return result;
}

extern s32 Save_GetRecordBank(s32, s32);

void *Save_GetAcademyRecord(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x13, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x618);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x618);
    }
    return result;
}


void *Save_GetProgressRecord(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x14, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x1a0);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x1a0);
    }
    return result;
}

u8 *Save_GetSuspendRecord(s32 arg0) { // PORT: returns the record (was s32)
    s32 idx = Save_GetRecordBank(0x15, -1);
    u8 *result;
    if (arg0 == 0) {
        result = sSaveBanks[idx].primary;
    } else {
        result = sSaveBanks[idx].backup;
    }
    return result;
}


void *Save_GetMailListRecord(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x16, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x22d8);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x22d8);
    }
    return result;
}


void *Save_GetMailSlotsRecord(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x17, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x2c0e);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x2c0e);
    }
    return result;
}


void *Save_GetCustomRulesRecord(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x18, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x66c);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x66c);
    }
    return result;
}


void *Save_GetRecordType19(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x19, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x8bc);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x8bc);
    }
    return result;
}


void *Save_GetRecordType1A(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x1a, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x23cc);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x23cc);
    }
    return result;
}


void *Save_GetRecordType1B(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x1b, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x285c);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x285c);
    }
    return result;
}


void *Save_GetGiftRecipientRecord(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x1c, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x342c);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x342c);
    }
    return result;
}


void *Save_GetGiftHistoryRecord(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x1d, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x381c);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x381c);
    }
    return result;
}


void *Save_GetGiftGivenFlagsRecord(s32 arg0) {
    s32 idx = Save_GetRecordBank(0x1e, -1);
    void *result;
    if (arg0 == 0) {
        result = (void *)(sSaveBanks[idx].primary + 0x3e64);
    } else {
        result = (void *)(sSaveBanks[idx].backup + 0x3e64);
    }
    return result;
}

u16 Save_Checksum(u8* arg0, s32 arg1) {
    u16 var_v1 = 0;

    while (arg1-- > 2) {
        var_v1 += *arg0++;
    }
    return var_v1;
}

void Save_WriteFooter(void *arg0, s32 arg1, s32 arg2) {
    u16 *entry;

    entry = (u16 *)((u8 *)arg0 + arg1);
    entry -= 3;
    if (arg2) {
        entry[0] = 0x5033; // "P3"
        entry[1] = 0x7630; // "v0"
        entry[2] = Save_Checksum(arg0, arg1);
    } else {
        entry[0] = 0x5858; // "XX"
        entry[1] = 0x5858; // "XX"
        entry[2] = Save_Checksum(arg0, arg1) ^ 0xFF;
    }
}

void Save_WriteRecord(void *arg0, void *arg1, s32 arg2, s32 arg3) {
    s32 *temp_v0;

    _bcopy(arg0, arg1, arg2);
    temp_v0 = (s32 *)((u8 *)&sSaveBanks[arg3]);
    *temp_v0 |= 2;
}

extern void Save_WriteFooter(void *, s32, s32);
void Save_CommitRecord(u8 *arg0, s32 arg1, s32 arg2) {
    s32 *temp_v0;

    if ((*arg0 & 2) != 0) {
        *arg0 &= 0xFFFD;
        Save_WriteFooter(arg0, arg1, 1);
        temp_v0 = (s32 *)((u8 *)&sSaveBanks[arg2]);
        *temp_v0 |= 2;
    }
}

void Save_InvalidateRecord(u8 *arg0, s32 arg1, s32 arg2) {
    s32 *temp_v0;

    if ((*arg0 & 2) != 0) {
        Save_WriteFooter(arg0, arg1, 0);
        temp_v0 = (s32 *)((u8 *)&sSaveBanks[arg2]);
        *temp_v0 |= 2;
    }
}

    u8 *unk4; // PORT: was s32
    u8 *unk8; // PORT: was s32
void Save_RestoreRecord(void *arg0, s32 arg1, s32 arg2) { // PORT: arg0 is the record (was s32)
    SaveBank *temp_v0 = &sSaveBanks[arg2]; // PORT: typed (the decomp's Func80051780Entry view has s32 copies)
    s32 v1 = (u8 *)arg0 - temp_v0->primary;
    _bcopy(temp_v0->backup + v1, arg0, arg1);
}

void Save_ClearRecord(u8 *arg0, s32 arg1, s32 arg2) {
    s32 *temp_v0;

    _bzero(arg0, arg1);
    *arg0 |= 2;
    temp_v0 = &sSaveBanks[arg2].flags; // PORT: typed
    *temp_v0 |= 2;
}

extern void Pokemon_UnpackSaveRecord(u8 *, u8 *);
extern void Pokemon_RecalcStats(void *);

void func_80051830(void *arg0, void *arg1) {
    Pokemon_UnpackSaveRecord((u8 *)arg0, (u8 *)arg1);
    Pokemon_RecalcStats(arg0);
    ((unk_func_80051830 *)arg0)->unk_26 = ((unk_func_80051830 *)arg0)->unk_28;
}

extern void Pokemon_PackSaveRecord(void *arg0, void *arg1); void func_80051864(void *a0, void *a1){Pokemon_PackSaveRecord(a1,a0);} // PORT: as defined in game/src/615D0.c

void func_80051890(u8 *arg0, u8 *arg1) {
    unk_func_80051890_arg0 *temp_a3 = (unk_func_80051890_arg0 *)arg0;
    unk_func_80051890_arg1 *src = (unk_func_80051890_arg1 *)arg1;
    _bzero(arg0, 0x44);
    temp_a3->unk_36 = src->unk_00;
    temp_a3->unk_37 = src->unk_01;
    temp_a3->unk_38 = src->unk_02;
    temp_a3->unk_3A = 0x17;
    temp_a3->unk_3C = -1;
    temp_a3->unk_3E = -1;
    // PORT: the native flags word, MSB first, as func_800519AC writes it out (byte bitfields filled the low byte, and a
    // custom rule set read from the save lost every flag: held items were taken away, fixed-damage moves did nothing)
    temp_a3->unk_40 = ((u32)(src->unk_04 & 1) << 31) | ((u32)(src->unk_05 & 1) << 30) | ((u32)(src->unk_06 & 1) << 29) |
                      ((u32)(src->unk_07 & 1) << 28) | ((u32)(src->unk_08 & 1) << 27) | ((u32)(src->unk_09 & 1) << 26);
    if (!(src->unk_08 & 1)) {
        // The editor always sets bit 27 (DeckEntry_InitDefaults_fragment82), so a set without it was saved by a port
        // build that stored no flags at all: give it the editor's defaults (held items allowed).
        temp_a3->unk_40 |= (1u << 27) | (1u << 26);
    }
    temp_a3->unk_34 = src->unk_0B;
    _bcopy(src->unk_14, temp_a3->unk_14, 0x20);
    _bcopy(src->unk_34, temp_a3->unk_00, 0x14);
}

void func_800519AC(u8 *arg0, u8 *arg1) {
    unk_func_80051890_arg1 *temp_a3 = (unk_func_80051890_arg1 *)arg1;
    unk_func_80051890_arg0 *src = (unk_func_80051890_arg0 *)arg0;
    _bzero(arg1, 0x48);
    temp_a3->unk_00 = src->unk_36;
    temp_a3->unk_01 = src->unk_37;
    temp_a3->unk_02 = src->unk_38;
    temp_a3->unk_04 = src->unk_40 >> 31;
    temp_a3->unk_05 = (src->unk_40 << 1) >> 31;
    temp_a3->unk_06 = (src->unk_40 << 2) >> 31;
    temp_a3->unk_07 = (src->unk_40 << 3) >> 31;
    temp_a3->unk_08 = (src->unk_40 << 4) >> 31;
    temp_a3->unk_09 = (src->unk_40 << 5) >> 31;
    temp_a3->unk_0B = src->unk_34;
    _bcopy(src->unk_14, temp_a3->unk_14, 0x20);
    _bcopy(src->unk_00, temp_a3->unk_34, 0x14);
}

s32 Save_IsTypedRecordFlagSet(u32 arg0, s32 arg1, s16 arg2) {
    u8 *entry = NULL;

    switch (arg0) {
        case 16: entry = Save_GetTeamRecord(0, D_800972C0, arg1); break;
        case 17: entry = func_80050F60(0, arg1); break;
        case 18: entry = (u8 *)Save_GetItemStorageRecord(0, arg1); break;
        case 19: entry = (u8 *)Save_GetAcademyRecord(0); break;
        case 20: entry = (u8 *)Save_GetProgressRecord(0); break;
        case 21: entry = Save_GetSuspendRecord(0); break;
        case 22: entry = (u8 *)Save_GetMailListRecord(0); break;
        case 23: entry = (u8 *)Save_GetMailSlotsRecord(0); break;
        case 24: entry = (u8 *)Save_GetCustomRulesRecord(0); break;
        case 25: entry = (u8 *)Save_GetRecordType19(0); break;
        case 26: entry = (u8 *)Save_GetRecordType1A(0); break;
        case 27: entry = (u8 *)Save_GetRecordType1B(0); break;
        case 28: entry = (u8 *)Save_GetGiftRecipientRecord(0); break;
        case 29: entry = (u8 *)Save_GetGiftHistoryRecord(0); break;
        case 30: entry = (u8 *)Save_GetGiftGivenFlagsRecord(0); break;
    }
    return (entry != NULL) ? ((*entry & arg2) != 0) : 0;
}

// Same code as Save_IsTypedRecordFlagSet, but GS sets the arg2 bits in the entry's first byte
// instead of testing them, and returns whether an entry was found.
s32 Save_SetTypedRecordFlags(u32 arg0, void *arg1, s16 arg2) {
    u8 *entry = NULL;
    s32 result;

    switch (arg0) {
        case 16: entry = Save_GetTeamRecord(0, D_800972C0, (s32)arg1); break;
        case 17: entry = func_80050F60(0, arg1); break;
        case 18: entry = (u8 *)Save_GetItemStorageRecord(0, (s32)arg1); break;
        case 19: entry = (u8 *)Save_GetAcademyRecord(0); break;
        case 20: entry = (u8 *)Save_GetProgressRecord(0); break;
        case 21: entry = Save_GetSuspendRecord(0); break;
        case 22: entry = (u8 *)Save_GetMailListRecord(0); break;
        case 23: entry = (u8 *)Save_GetMailSlotsRecord(0); break;
        case 24: entry = (u8 *)Save_GetCustomRulesRecord(0); break;
        case 25: entry = (u8 *)Save_GetRecordType19(0); break;
        case 26: entry = (u8 *)Save_GetRecordType1A(0); break;
        case 27: entry = (u8 *)Save_GetRecordType1B(0); break;
        case 28: entry = (u8 *)Save_GetGiftRecipientRecord(0); break;
        case 29: entry = (u8 *)Save_GetGiftHistoryRecord(0); break;
        case 30: entry = (u8 *)Save_GetGiftGivenFlagsRecord(0); break;
    }
    if (entry != NULL) {
        *entry |= arg2;
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

// Empty function at 0x80051D5C, inside the asm file of Save_SetTypedRecordFlags.
void func_80051D5C(void) {
}
void Save_CommitTypedRecord(s32 arg0, s32 arg1) {
    switch (arg0) {
        case 16:
            Save_CommitRecord(Save_GetTeamRecord(0, D_800972C0, arg1), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, D_800972C0));
            break;
        case 17:
            Save_CommitRecord(func_80050F60(0, arg1), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, arg1));
            break;
        case 18:
            Save_CommitRecord(Save_GetItemStorageRecord(0, arg1), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 19:
            Save_CommitRecord(Save_GetAcademyRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 20:
            Save_CommitRecord(Save_GetProgressRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 21:
            Save_CommitRecord(Save_GetSuspendRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 22:
            Save_CommitRecord(Save_GetMailListRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 23:
            Save_CommitRecord(Save_GetMailSlotsRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 24:
            Save_CommitRecord(Save_GetCustomRulesRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 25:
            Save_CommitRecord(Save_GetRecordType19(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 26:
            Save_CommitRecord(Save_GetRecordType1A(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 27:
            Save_CommitRecord(Save_GetRecordType1B(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 28:
            Save_CommitRecord(Save_GetGiftRecipientRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 29:
            Save_CommitRecord(Save_GetGiftHistoryRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 30:
            Save_CommitRecord(Save_GetGiftGivenFlagsRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
    }
}

void Save_InvalidateTypedRecord(s32 arg0, s32 arg1) {
    switch (arg0) {
        case 16:
            Save_InvalidateRecord(Save_GetTeamRecord(0, D_800972C0, arg1), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, D_800972C0));
            break;
        case 17:
            Save_InvalidateRecord(func_80050F60(0, arg1), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, arg1));
            break;
        case 18:
            Save_InvalidateRecord(Save_GetItemStorageRecord(0, arg1), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 19:
            Save_InvalidateRecord(Save_GetAcademyRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 20:
            Save_InvalidateRecord(Save_GetProgressRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 21:
            Save_InvalidateRecord(Save_GetSuspendRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 22:
            Save_InvalidateRecord(Save_GetMailListRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 23:
            Save_InvalidateRecord(Save_GetMailSlotsRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 24:
            Save_InvalidateRecord(Save_GetCustomRulesRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 25:
            Save_InvalidateRecord(Save_GetRecordType19(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 26:
            Save_InvalidateRecord(Save_GetRecordType1A(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 27:
            Save_InvalidateRecord(Save_GetRecordType1B(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 28:
            Save_InvalidateRecord(Save_GetGiftRecipientRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 29:
            Save_InvalidateRecord(Save_GetGiftHistoryRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 30:
            Save_InvalidateRecord(Save_GetGiftGivenFlagsRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
    }
}

void Save_RestoreTypedRecord(s32 arg0, s32 arg1) {
    switch (arg0) {
        case 16:
            Save_RestoreRecord(Save_GetTeamRecord(0, D_800972C0, arg1), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, D_800972C0));
            break;
        case 17:
            Save_RestoreRecord(func_80050F60(0, arg1), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, arg1));
            break;
        case 18:
            Save_RestoreRecord(Save_GetItemStorageRecord(0, arg1), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 19:
            Save_RestoreRecord(Save_GetAcademyRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 20:
            Save_RestoreRecord(Save_GetProgressRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 21:
            Save_RestoreRecord(Save_GetSuspendRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 22:
            Save_RestoreRecord(Save_GetMailListRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 23:
            Save_RestoreRecord(Save_GetMailSlotsRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 24:
            Save_RestoreRecord(Save_GetCustomRulesRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 25:
            Save_RestoreRecord(Save_GetRecordType19(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 26:
            Save_RestoreRecord(Save_GetRecordType1A(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 27:
            Save_RestoreRecord(Save_GetRecordType1B(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 28:
            Save_RestoreRecord(Save_GetGiftRecipientRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 29:
            Save_RestoreRecord(Save_GetGiftHistoryRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
        case 30:
            Save_RestoreRecord(Save_GetGiftGivenFlagsRecord(0), Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
            break;
    }
}

/* mkdraft:Save_ResetTypedRecord begin */
extern void GbText_EncodeString(u8 *arg0, u8 *arg1);
// PORT: Save_GetTeamRecord is defined above with host types
extern void *Save_GetProgressRecord(s32 arg0);
// PORT: Save_GetSuspendRecord is defined above with host types
extern s32 Save_GetRecordBank(s32 arg0, s32 arg1);


void Save_ResetTypedRecord(s32 arg0, s32 arg1) {
    u8 *p16;
    u8 *p17;
    u8 *p18;
    u8 *p19;
    u8 *p20;
    u8 *p21;
    u8 *p22;
    u8 *p23;
    u8 *p24;
    u8 *p25;
    u8 *p26;
    s32 i;
    u8 *p27;
    u8 *walk27;
    s32 j;
    u8 *p28;
    u8 *walk28;
    s32 k;
    u8 *p29;
    u8 *walk29;
    u8 *p30;

    switch (arg0) {
    case 16:
        p16 = Save_GetTeamRecord(0, D_800972C0, arg1);
        Save_ClearRecord(p16, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, D_800972C0));
        p16[4] = 0x50;
        return;
    case 17:
        p17 = func_80050F60(0, arg1);
        Save_ClearRecord(p17, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, arg1));
        p17[4] = 0x50;
        GbText_EncodeString(p17 + 0x10, (arg1 << 5) + D_801281F0);
        p17[0] |= 1;
        return;
    case 18:
        p18 = (u8 *)Save_GetItemStorageRecord(0, arg1);
        Save_ClearRecord(p18, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        p18[4] = 0x50;
        return;
    case 19:
        p19 = (u8 *)Save_GetAcademyRecord(0);
        Save_ClearRecord(p19, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        p19[0] |= 1;
        p19[0x48] = 0x19;
        p19[0x49] = 0xF;
        p19[0x4A] = 5;
        return;
    case 20:
        p20 = (u8 *)Save_GetProgressRecord(0);
        Save_ClearRecord(p20, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        p20[5] |= 1;
        Save_UnlockStage(0x1C);
        Save_UnlockStage(0x19);
        Save_UnlockStage(0x18);
        Save_UnlockStage(0x17);
        Save_UnlockStage(0x1A);
        Save_UnlockStage(0x1B);
        p20[0] |= 1;
        return;
    case 21:
        p21 = Save_GetSuspendRecord(0);
        Save_ClearRecord(p21, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        ((unk_func_800535D4 *)p21)->unk_02 = 0xFFFF;
        p21[0] |= 1;
        return;
    case 22:
        p22 = (u8 *)Save_GetMailListRecord(0);
        Save_ClearRecord(p22, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        p22[0] |= 1;
        return;
    case 23:
        p23 = (u8 *)Save_GetMailSlotsRecord(0);
        Save_ClearRecord(p23, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        p23[0] |= 1;
        return;
    case 24:
        p24 = (u8 *)Save_GetCustomRulesRecord(0);
        Save_ClearRecord(p24, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        p24[0] |= 1;
        return;
    case 25:
        p25 = (u8 *)Save_GetRecordType19(0);
        Save_ClearRecord(p25, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        p25[0] |= 1;
        /* fallthrough */
    case 26:
        p26 = (u8 *)Save_GetRecordType1A(0);
        Save_ClearRecord(p26, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        p26[0] |= 1;
        return;
    case 27:
        p27 = (u8 *)Save_GetRecordType1B(0);
        Save_ClearRecord(p27, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        i = 0;
        walk27 = p27;
        do {
            i += 4;
            walk27[0x17C] = 0x50;
            walk27[0x2F4] = 0x50;
            walk27[0x46C] = 0x50;
            walk27 += 0x5E0;
            walk27[-0x5DC] = 0x50;
        } while (i != 8);
        p27[0] |= 1;
        return;
    case 28:
        p28 = (u8 *)Save_GetGiftRecipientRecord(0);
        Save_ClearRecord(p28, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        j = 2;
        p28[0xA] = 0x50;
        p28[0x1E] = 0x50;
        walk28 = p28 + 0x28;
        while (1) {
            j += 4;
            walk28[0x1E] = 0x50;
            walk28[0x32] = 0x50;
            walk28[0x46] = 0x50;
            walk28 += 0x50;
            walk28[-0x46] = 0x50;
            if (j == 0x32) break;
        }
        p28[0] |= 1;
        return;
    case 29:
        p29 = (u8 *)Save_GetGiftHistoryRecord(0);
        Save_ClearRecord(p29, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        k = 0;
        walk29 = p29;
        while (1) {
            k += 4;
            walk29[0x16] = 0x50;
            walk29[0x26] = 0x50;
            walk29[0x36] = 0x50;
            walk29 += 0x40;
            walk29[-0x3A] = 0x50;
            if (k == 0x64) break;
        }

        p29[0] |= 1;
        return;
    case 30:
        p30 = (u8 *)Save_GetGiftGivenFlagsRecord(0);
        Save_ClearRecord(p30, Save_GetRecordSize(arg0), Save_GetRecordBank(arg0, -1));
        p30[0] |= 1;
        return;
    default:
        return;
    }
}
/* mkdraft:Save_ResetTypedRecord end */

extern void Save_CommitTypedRecord(s32,s32);
void Save_CommitBankRecords(s32 arg0) {
    s32 i;
    s32 saved;
    if ((*(s32 *)((u8 *)&sSaveBanks[arg0]) & 1) != 0) {
        saved = D_800972C0;
        switch (arg0) {
        case 0:
            for (D_800972C0 = 0; D_800972C0 < 4; D_800972C0++) {
                for (i = 0; i != 10; i++) Save_CommitTypedRecord(0x10, i);
            }
            break;
        case 1:
            for (D_800972C0 = 4; D_800972C0 < 6; D_800972C0++) {
                for (i = 0; i != 10; i++) Save_CommitTypedRecord(0x10, i);
            }
            for (i = 0; i != 1; i++) Save_CommitTypedRecord(0x11, i);
            Save_CommitTypedRecord(0x16, 0);
            Save_CommitTypedRecord(0x17, 0);
            break;
        case 2:
            for (i = 1; i != 14; i++) Save_CommitTypedRecord(0x11, i);
            break;
        case 3:
            Save_CommitTypedRecord(0x14, 0);
            Save_CommitTypedRecord(0x15, 0);
            Save_CommitTypedRecord(0x18, 0);
            Save_CommitTypedRecord(0x19, 0);
            Save_CommitTypedRecord(0x1A, 0);
            Save_CommitTypedRecord(0x1B, 0);
            Save_CommitTypedRecord(0x1C, 0);
            Save_CommitTypedRecord(0x1D, 0);
            Save_CommitTypedRecord(0x1E, 0);
            for (i = 0; i != 2; i++) Save_CommitTypedRecord(0x12, i);
            Save_CommitTypedRecord(0x13, 0);
            break;
        }
        D_800972C0 = saved;
    }
}

extern void Save_CommitBankRecords(s32);

void func_800530DC(void) {
    s32 var_s0;

    var_s0 = 0;
    do {
        Save_CommitBankRecords(var_s0);
        var_s0 += 1;
    } while (var_s0 != 4);
}

extern void Save_ResetTypedRecord(s32,s32); extern void Save_CommitTypedRecord(s32,s32); void Save_ResetAndCommitTypedRecord(s32 a0,s32 a1){Save_ResetTypedRecord(a0,a1);Save_CommitTypedRecord(a0,a1);}

extern void func_800555B4(s32);
extern void func_8005565C(s32);
void Save_ResetLoadedBanks(void) {
    u8 *record = (u8 *)&sSaveBanks[0]; // PORT: walks the banks
    s32 i = 0;
    do {
        if ((*(s32 *)record & 1) != 0) {
            switch (i) {
            case 0: func_800555B4(1); break;
            case 1: func_8005565C(1); break;
            case 2: func_8005577C(1); break;
            case 3: func_800557E4(1); break;
            }
        }
        i += 1;
        record += sizeof(SaveBank); // PORT: was 0xC
    } while (i != 4);
    { extern s32 D_800972C0; D_800972C0 = 0; }
}

s32 Save_GetRecordCapacity(s32 arg0) {
    s32 result = 0;
    switch (arg0) {
    case 0x10: result = 0x6; break;
    case 0x11: result = 0x14; break;
    case 0x13: result = 0x2D; break;
    case 0x12: result = 0xFA; break;
    case 0x16: result = 0x32; break;
    case 0x17: result = 0x1E; break;
    case 0x18: result = 0x8; break;
    case 0x19: result = 0x6; break;
    case 0x1A: result = 0x1; break;
    case 0x1B: result = 0x8; break;
    case 0x1C: result = 0x32; break;
    case 0x1D: result = 0x64; break;
    case 0x1E: result = 0x46; break;
    }
    return result;
}

s32 Save_GetRecordListCount(s32 arg0){s32 result=0;switch(arg0){case 0x10:result=1;break;case 0x11:result=0xE;break;}return result;}

s32 Save_GetRecordEntrySize(s32 arg0) {
    s32 result = 0;
    switch (arg0) {
    case 0x10: result = 0x58; break;
    case 0x11: result = 0x58; break;
    case 0x12: result = 0x2; break;
    case 0x13: result = 0x1; break;
    case 0x16: result = 0x76; break;
    case 0x17: result = 0x76; break;
    case 0x18: result = 0x44; break;
    case 0x19: result = 0x490; break;
    case 0x1A: result = 0x490; break;
    case 0x1B: result = 0x220; break;
    case 0x1C: result = 0x14; break;
    case 0x1D: result = 0x10; break;
    case 0x1E: result = 0x1; break;
    }
    return result;
}

s32 Deck_IsSaveEntryPresent(void *arg0, void *arg1) { return Save_IsTypedRecordFlagSet(arg0, arg1, 1); }

// PORT: Save_GetTeamRecord is defined above with host types
s32 Save_GetEntryTrainerId(s32 arg0, s32 arg1) {
    s32 result = -1;
    if (Deck_IsSaveEntryPresent((void *)arg0, (void *)arg1)) {
        switch (arg0) {
        case 0x10:
            result = ((u16 *)Save_GetTeamRecord(0, D_800972C0, arg1))[1];
            break;
        case 0x11:
            result = ((u16 *)func_80050F60(0, arg1))[1];
            break;
        case 0x12:
            result = ((u16 *)Save_GetItemStorageRecord(0, arg1))[1];
            break;
        default:
            break;
        }
    }
    return result;
}

extern s8 *GbText_DecodeString(s8 *, u8 *);
// PORT: Save_GetTeamRecord is defined above with host types
s32 Save_GetEntryTrainerName(s32 arg0, s32 arg1, u8 *arg2) {
    u32 result = 0;
    u8 *next;
    *arg2 = 0;
    if (Deck_IsSaveEntryPresent((void *)arg0, (void *)arg1)) {
        next = 0;
        switch (arg0) {
        case 0x10: next = Save_GetTeamRecord(0, D_800972C0, arg1) + 4; break;
        case 0x11: next = func_80050F60(0, arg1) + 4; break;
        case 0x12: next = (u8 *)Save_GetItemStorageRecord(0, arg1) + 4; break;
        }
        if (next != 0) result = (s32)GbText_DecodeString((s8 *)arg2, next);
    }
    return result;
}

extern u8 D_801281F0[]; u8 *func_800534FC(s32 arg0){u8 *result=NULL;if(arg0>=0&&arg0<0xE)result=D_801281F0+arg0*0x20;return result;}

s32 Save_GetBoxName(s32 arg0, u8 *arg1) {
    s32 result = 0;
    u8 *next; // PORT: a pointer (was s32)
    *arg1 = 0;
    if (Deck_IsSaveEntryPresent((void *)0x11, (void *)arg0) != 0) {
        next = func_80050F60(0, arg0);
        if (next != NULL) { // PORT: the N64 compared the record address against -0x10 before adding 0x10
            next += 0x10;
            result = (s32)(intptr_t)GbText_DecodeString((s8 *)arg1, next);
        }
    }
    return result;
}

extern void GbText_EncodeString(u8 *, u8 *);
extern s32 Save_SetTypedRecordFlags(u32, void *, s16);

// PORT: arg0 is the box index and arg1 the name (were void * and s32, which truncated the name pointer).
void Save_SetBoxName(s32 arg0, u8 *arg1) {
    u8 *v0;
    if (arg1 == NULL) {
        return;
    }
    v0 = func_80050F60(0, arg0); // PORT: the decomp passed a third (unused) argument
    GbText_EncodeString(v0 + 0x10, arg1);
    Save_SetTypedRecordFlags(0x11, (void *)(intptr_t)arg0, 2);
}

// PORT: Save_GetTeamRecord is defined above with host types
extern s32 Save_SetTypedRecordFlags(u32, void *, s16);
extern void GbText_EncodeString(u8 *, u8 *);
s32 Save_SetEntryTrainerInfo(s32 arg0, s32 arg1, void *arg2, u8 *arg3, u16 arg4) {
    u8 *p;
    switch (arg0) {
    case 16:
        p = Save_GetTeamRecord(0, D_800972C0, arg1);
        if (arg4 >= 0) *(u16 *)(p + 2) = arg4;
        if (arg3 != 0) GbText_EncodeString(p + 4, arg3);
        Save_SetTypedRecordFlags(arg0, (void *)arg1, 3);
        break;
    case 17:
        p = func_80050F60(0, arg1);
        if (arg4 >= 0) *(u16 *)(p + 2) = arg4;
        if (arg3 != 0) GbText_EncodeString(p + 4, arg3);
        Save_SetTypedRecordFlags(arg0, (void *)arg1, 3);
        break;
    case 18:
        p = (u8 *)Save_GetItemStorageRecord(0, arg1);
        if (arg4 >= 0) *(u16 *)(p + 2) = arg4;
        if (arg3 != 0) GbText_EncodeString(p + 4, arg3);
        Save_SetTypedRecordFlags(arg0, (void *)arg1, 3);
        break;
    }
    return 0;
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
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

u8 Save_GetRecordEntryCount(s32 arg0, s32 arg1) {
    u8 var_v1;

    var_v1 = 0;
    switch (arg0) {
    case 16:
        var_v1 = M2C_FIELD(Save_GetTeamRecord(0, D_800972C0, arg1), u8 *, 1);
        break;
    case 17:
        var_v1 = M2C_FIELD(func_80050F60(0, arg1), u8 *, 1);
        break;
    case 18:
        var_v1 = M2C_FIELD(Save_GetItemStorageRecord(0, arg1), u8 *, 1);
        break;
    case 19:
        var_v1 = 0x2D;
        break;
    case 22:
        var_v1 = M2C_FIELD(Save_GetMailListRecord(0), u8 *, 1);
        break;
    case 23:
        var_v1 = 0x1E;
        break;
    case 24:
        var_v1 = M2C_FIELD(Save_GetCustomRulesRecord(0), u8 *, 1);
        break;
    case 25:
        var_v1 = M2C_FIELD(Save_GetRecordType19(0), u8 *, 1);
        break;
    case 26:
        var_v1 = M2C_FIELD(Save_GetRecordType1A(0), u8 *, 1);
        break;
    case 27:
        var_v1 = M2C_FIELD(Save_GetRecordType1B(0), u8 *, 1);
        break;
    case 28:
        var_v1 = 0x32;
        break;
    case 29:
        var_v1 = 0x64;
        break;
    case 30:
        var_v1 = 0x46;
        break;
    }
    return var_v1;
}
void Save_SetRecordEntryCount(s32 arg0, s32 arg1, s32 arg2) {
    if (arg2 < Save_GetRecordCapacity(arg0)) {
        switch (arg0) {
            case 16:
                ((s8 *)Save_GetTeamRecord(0, D_800972C0, arg1))[1] = arg2;
                break;
            case 17:
                ((s8 *)func_80050F60(0, arg1))[1] = arg2;
                break;
            case 18:
                ((s8 *)Save_GetItemStorageRecord(0, arg1))[1] = arg2;
                break;
            case 22:
                ((s8 *)Save_GetMailListRecord(0))[1] = arg2;
                break;
            case 24:
                ((s8 *)Save_GetCustomRulesRecord(0))[1] = arg2;
                break;
            case 25:
                ((s8 *)Save_GetRecordType19(0))[1] = arg2;
                break;
            case 26:
                ((s8 *)Save_GetRecordType1A(0))[1] = arg2;
                break;
            case 27:
                ((s8 *)Save_GetRecordType1B(0))[1] = arg2;
                break;
        }
        Save_SetTypedRecordFlags(arg0, (u8 *)arg1, 2);
    }
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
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


void Save_IncrementRecordEntryCount(s32 arg0, s32 arg1) {
    s32 temp_s0;

    temp_s0 = Save_GetRecordEntryCount(arg0, arg1);
    if (temp_s0 < Save_GetRecordCapacity(arg0)) {
        switch (arg0) {
        case 16:
            M2C_FIELD(Save_GetTeamRecord(0, D_800972C0, arg1), s8 *, 1) = (s8) (temp_s0 + 1);
            break;
        case 17:
            M2C_FIELD(func_80050F60(0, arg1), s8 *, 1) = (s8) (temp_s0 + 1);
            break;
        case 18:
            M2C_FIELD(Save_GetItemStorageRecord(0, arg1), s8 *, 1) = (s8) (temp_s0 + 1);
            break;
        case 22:
            M2C_FIELD(Save_GetMailListRecord(0), s8 *, 1) = (s8) (temp_s0 + 1);
            break;
        case 24:
            M2C_FIELD(Save_GetCustomRulesRecord(0), s8 *, 1) = (s8) (temp_s0 + 1);
            break;
        case 25:
            M2C_FIELD(Save_GetRecordType19(0), s8 *, 1) = (s8) (temp_s0 + 1);
            break;
        case 26:
            M2C_FIELD(Save_GetRecordType1A(0), s8 *, 1) = (s8) (temp_s0 + 1);
            break;
        case 27:
            M2C_FIELD(Save_GetRecordType1B(0), s8 *, 1) = (s8) (temp_s0 + 1);
            break;
        }
        Save_SetTypedRecordFlags(arg0, (u8 *) arg1, 2);
    }
}
extern void GbMail_ImportRecord(u8 *dest, u8 *src);
// PORT: forwards both arguments (the decomp read it as void(void), so the port dropped them and
// GbMail_ImportRecord ran on garbage registers).
void func_80053A30(u8 *dest, u8 *src) {
    GbMail_ImportRecord(dest, src);
}

void func_80053A50(u8 *arg0, u8 *arg1) {
    u8 *destination;
    u8 *source;
    s32 offset;

    GbText_DecodeString((s8 *)arg0, arg1);
    destination = ((unk_func_80053A50 *)arg0)->unk_10;
    offset = 0;
    ((unk_func_80053A50 *)arg0)->unk_0C = ((unk_func_80053A50 *)arg1)->unk_0C;
    source = ((unk_func_80053A50 *)arg1)->unk_10;
    do {
        func_80051830(destination, source);
        offset += 0x3C;
        destination += 0x58;
        source += 0x3C;
    } while (offset != 0x168);
}

void func_80053AC8(u16 *a0,u16 *a1){a0[0]=a1[0];a0[1]=a1[1];a0[2]=a1[2];GbText_DecodeString((s8 *)(a0+4),(u8 *)(a1+4));}

void func_80053B04(u16 *a0,u16 *a1){a0[0]=a1[0];a0[1]=a1[1];GbText_DecodeString((s8 *)(a0+2),(u8 *)(a1+2));}

// PORT: Save_GetTeamRecord is defined above with host types

// One slot of the 0x20C-byte save record (Save_GetRecordSize(0x12)) that Save_GetItemStorageRecord
// returns: the slot array starts at record+0x10 and case 18 copies slot arg2 (stride 2)
// into arg3. Save_WriteRecordEntry writes a slot back with two separate `sb`, so the slot is a
// byte pair rather than a u16.


s32 Deck_ReadSaveEntry(s32 arg0, s32 arg1, s32 arg2, u8 *arg3)
{
  s32 result = 0;
  if (arg2 < Save_GetRecordEntryCount(arg0, arg1))
  {
    switch ((u32) arg0)
    {
      case 16:
        func_80051830(arg3, (((u8 *) Save_GetTeamRecord(0, D_800972C0, arg1)) + (arg2 * 0x3C)) + 0x10);
        break;

      case 17:
        func_80051830(arg3, (((u8 *) func_80050F60(0, arg1)) + (arg2 * 0x3C)) + 0x20);
        break;

      case 18:
        *(unk_func_80051028_Entry *) arg3 = *(unk_func_80051028_Entry *) (((u8 *) Save_GetItemStorageRecord(0, arg1)) + (arg2 * 2) + 0x10);
        break;

      case 19:
        *((u8 *) arg3) = *((((u8 *) Save_GetAcademyRecord(0)) + arg2) + 2);
        break;

      case 22:
        func_80053A30(arg3, (((u8 *) Save_GetMailListRecord(0)) + (arg2 * 0x2F)) + 2);
        break;

      case 23:
        func_80053A30(arg3, (((u8 *) Save_GetMailSlotsRecord(0)) + (arg2 * 0x2F)) + 2);
        break;

      case 24:
        func_80051890(arg3, (((u8 *) Save_GetCustomRulesRecord(0)) + (arg2 * 0x48)) + 4);
        break;

      case 25:
        _bcopy((((u8 *) Save_GetRecordType19(0)) + (arg2 * 0x480)) + 8, arg3, 0x480);
        break;

      case 26:
        _bcopy((((u8 *) Save_GetRecordType1A(0)) + (arg2 * 0x480)) + 8, arg3, 0x480);
        break;

      case 27:
        func_80053A50(arg3, (((u8 *) Save_GetRecordType1B(0)) + (arg2 * 0x178)) + 4);
        break;

      case 28:
        func_80053AC8(arg3, (u16 *) ((((u8 *) Save_GetGiftRecipientRecord(0)) + (arg2 * 0x14)) + 2));
        break;

      case 29:
        func_80053B04(arg3, (u16 *) ((((u8 *) Save_GetGiftHistoryRecord(0)) + (arg2 * 0x10)) + 2));
        break;

      case 30:
        *((u8 *) arg3) = *((((u8 *) Save_GetGiftGivenFlagsRecord(0)) + arg2) + 4);
        break;

    }

    result = 1;
  }
  return result;
}

extern void GbMail_ExportRecord(u8 *, u8 *); void func_80053DDC(u8 *a0, u8 *a1){GbMail_ExportRecord(a1,a0);} // PORT: pointers

void func_80053E08(u8 *arg0, u8 *arg1) {
    u8 *var_s2;
    s32 var_s1;
    u8 *var_s0;
    GbText_EncodeString(arg1, arg0);
    var_s0 = ((unk_func_80053A50 *)arg0)->unk_10;
    var_s1 = 0;
    var_s2 = ((unk_func_80053A50 *)arg1)->unk_10;
    ((unk_func_80053A50 *)arg1)->unk_0C = ((unk_func_80053A50 *)arg0)->unk_0C;
    do {
        func_80051864((void *)var_s0, (void *)var_s2);
        var_s1 += 0x3C;
        var_s0 += 0x58;
        var_s2 += 0x3C;
    } while (var_s1 != 0x168);
}

void func_80053E8C(u8 *arg0, u8 *arg1) {
    ((unk_func_80053E8C *)arg1)->unk_00 = ((unk_func_80053E8C *)arg0)->unk_00;
    ((unk_func_80053E8C *)arg1)->unk_02 = ((unk_func_80053E8C *)arg0)->unk_02;
    ((unk_func_80053E8C *)arg1)->unk_04 = ((unk_func_80053E8C *)arg0)->unk_04;
    GbText_EncodeString(((unk_func_80053E8C *)arg1)->unk_08, ((unk_func_80053E8C *)arg0)->unk_08);
}

void func_80053ECC(u8 *arg0, u8 *arg1) {
    ((unk_func_80053ECC *)arg1)->unk_00 = ((unk_func_80053ECC *)arg0)->unk_00;
    ((unk_func_80053ECC *)arg1)->unk_02 = ((unk_func_80053ECC *)arg0)->unk_02;
    GbText_EncodeString(((unk_func_80053ECC *)arg1)->unk_04, ((unk_func_80053ECC *)arg0)->unk_04);
}

/* mkdraft:Save_WriteRecordEntry begin */

// Copy arg3 into entry arg2 of the table selected by arg0 for owner arg1, when arg2 is
// below that table's count, or equal to it and below its capacity. Only tables 0x10-0x13
// and 0x16-0x1E have a case; 0x14 and 0x15 copy nothing.
s32 Save_WriteRecordEntry(s32 arg0, s32 arg1, s32 arg2, u8 *arg3) {
    s32 result = 0;
    s32 capacity = Save_GetRecordCapacity(arg0);
    s32 count = Save_GetRecordEntryCount(arg0, arg1);
    u8 *entry;

    if ((arg2 < count) || ((arg2 == count) && (arg2 < capacity))) {
        switch (arg0) {
        case 0x10:
            func_80051864((void *)arg3, (void *)(Save_GetTeamRecord(0, D_800972C0, arg1) + arg2 * 0x3C + 0x10));
            break;
        case 0x11:
            func_80051864((void *)arg3, (void *)(func_80050F60(0, arg1) + arg2 * 0x3C + 0x20));
            break;
        case 0x12:
            entry = (u8 *)Save_GetItemStorageRecord(0, arg1);
            // A two-byte struct copy; the single struct assignment makes one source
            // load per byte (lbu t4 / lbu t3), matching the retail register pair.
            *(struct pair *)&entry[arg2 * 2 + 0x10] = *(struct pair *)arg3;
            break;
        case 0x13:
            entry = (u8 *)Save_GetAcademyRecord(0);
            entry[arg2 + 2] = arg3[0];
            break;
        case 0x16:
            func_80053DDC(arg3, (u8 *)Save_GetMailListRecord(0) + arg2 * 0x2F + 2);
            break;
        case 0x17:
            func_80053DDC(arg3, (u8 *)Save_GetMailSlotsRecord(0) + arg2 * 0x2F + 2);
            break;
        case 0x18:
            func_800519AC(arg3, (u8 *)Save_GetCustomRulesRecord(0) + arg2 * 0x48 + 4);
            break;
        case 0x19:
            _bcopy(arg3, (u8 *)Save_GetRecordType19(0) + arg2 * 0x480 + 8, 0x480);
            break;
        case 0x1A:
            _bcopy(arg3, (u8 *)Save_GetRecordType1A(0) + arg2 * 0x480 + 8, 0x480);
            break;
        case 0x1B:
            func_80053E08(arg3, (u8 *)Save_GetRecordType1B(0) + arg2 * 0x178 + 4);
            break;
        case 0x1C:
            func_80053E8C(arg3, (u8 *)Save_GetGiftRecipientRecord(0) + arg2 * 0x14 + 2);
            break;
        case 0x1D:
            func_80053ECC(arg3, (u8 *)Save_GetGiftHistoryRecord(0) + arg2 * 0x10 + 2);
            break;
        case 0x1E:
            entry = (u8 *)Save_GetGiftGivenFlagsRecord(0);
            entry[arg2 + 4] = arg3[0];
            break;
        }
        if (arg2 == count) {
            Save_IncrementRecordEntryCount(arg0, arg1);
        } else {
            Save_SetTypedRecordFlags(arg0, (u8 *)arg1, 2);
        }
        result = 1;
    }
    return result;
}
/* mkdraft:Save_WriteRecordEntry end */

extern void *Save_GetProgressRecord(s32);

void Save_GetGbTowerSettings(Pair80054210 *arg0) {
    Pair80054210 *v0 = (Pair80054210 *)((u8 *)Save_GetProgressRecord(0) + 0x14);
    *arg0 = *v0;
}

void Save_SetGbTowerSettings(Pair80054210 *arg0) {
    Pair80054210 *temp_v0;
    if (_bcmp(arg0, (u8 *)Save_GetProgressRecord(0) + 0x14, sizeof(Pair80054210)) != 0) {
        temp_v0 = (Pair80054210 *)((u8 *)Save_GetProgressRecord(0) + 0x14);
        *temp_v0 = *arg0;
        Save_SetTypedRecordFlags(0x14, 0, 2);
    }
}

s32 Deck_ReadSaveEntry(s32 arg0, s32 arg1, s32 arg2, u8 *arg3);

u8 Save_GetAcademyEntry(s32 arg0) {
    u8 sp1F;

    sp1F = 0;
    Deck_ReadSaveEntry(0x13, 0, arg0, &sp1F);
    return sp1F;
}

extern s32 Save_WriteRecordEntry(s32, s32, s32, u8 *);

void func_800542E4(s32 arg0, u8 arg1) {
    u8 sp1F;

    sp1F = arg1;
    Save_WriteRecordEntry(0x13, 0, arg0, &sp1F);
}

u8 Save_GetAcademyItemFlags(void) {
    u8 result = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)]) & 1) != 0) {
        result = *((u8 *)Save_GetAcademyRecord(0) + 1);
    }
    return result;
}

extern s32 Save_SetTypedRecordFlags(u32, void *, s16);

s32 Save_SetAcademyItemFlags(u8 arg0) {
    s32 result = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)]) & 1) != 0) {
        if (arg0 != *((u8 *)Save_GetAcademyRecord(0) + 1)) {
            *((u8 *)Save_GetAcademyRecord(0) + 1) = arg0;
            Save_SetTypedRecordFlags(0x13, 0, 2);
            result = 1;
        }
    }
    return result;
}

u8 func_80054410(s32 arg0) {
    u8 result = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)]) & 1) != 0 && arg0 < 0x10) {
        result = *((u8 *)Save_GetAcademyRecord(0) + arg0 + 0x2F);
    }
    return result;
}

extern s32 Save_SetTypedRecordFlags(u32, void *, s16);

s32 func_80054488(s32 arg0, u8 arg1) {
    s32 result = 0;
    u8 *record;
    record = (u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)];
    if (arg0 < 0x10 && (*(s32 *)record & 1) != 0 &&
        arg1 != *(u8 *)((u8 *)Save_GetAcademyRecord(0) + arg0 + 0x2F)) {
        *(u8 *)((u8 *)Save_GetAcademyRecord(0) + arg0 + 0x2F) = arg1;
        Save_SetTypedRecordFlags(0x13, 0, 2);
        result = 1;
    }
    return result;
}

u8 Save_GetAcademySectionClearFlag(s32 arg0) {
    u8 result = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)]) & 1) != 0 && arg0 < 9) {
        result = *((u8 *)Save_GetAcademyRecord(0) + arg0 + 0x3F);
    }
    return result;
}

extern s32 Save_SetTypedRecordFlags(u32, void *, s16);

s32 Save_SetAcademySectionClearFlag(s32 arg0, u8 arg1) {
    s32 result = 0;
    u8 *record;
    record = (u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)];
    if (arg0 < 9 && (*(s32 *)record & 1) != 0 &&
        arg1 != *(u8 *)((u8 *)Save_GetAcademyRecord(0) + arg0 + 0x3F)) {
        *(u8 *)((u8 *)Save_GetAcademyRecord(0) + arg0 + 0x3F) = arg1;
        Save_SetTypedRecordFlags(0x13, 0, 2);
        result = 1;
    }
    return result;
}

u8 Save_GetQuizBestScore(s32 arg0) {
    u8 result = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)]) & 1) != 0 && arg0 < 3) {
        result = *((u8 *)Save_GetAcademyRecord(0) + arg0 + 0x48);
    }
    return result;
}

extern s32 Save_SetTypedRecordFlags(u32, void *, s16);

s32 Save_SetQuizBestScore(s32 arg0, u8 arg1) {
    s32 result = 0;
    u8 *record;
    record = (u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)];
    if (arg0 < 3 && (*(s32 *)record & 1) != 0 &&
        arg1 != *(u8 *)((u8 *)Save_GetAcademyRecord(0) + arg0 + 0x48)) {
        *(u8 *)((u8 *)Save_GetAcademyRecord(0) + arg0 + 0x48) = arg1;
        Save_SetTypedRecordFlags(0x13, 0, 2);
        result = 1;
    }
    return result;
}

u8 func_80054794(void) {
    u8 result = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)]) & 1) != 0) {
        result = *((u8 *)Save_GetAcademyRecord(0) + 0x4B);
    }
    return result;
}

extern s32 Save_SetTypedRecordFlags(u32, void *, s16);

u8 func_800547F4(u8 arg0) {
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x13, -1)]) & 1) != 0 &&
        arg0 != *((u8 *)Save_GetAcademyRecord(0) + 0x4B)) {
        *((u8 *)Save_GetAcademyRecord(0) + 0x4B) = arg0;
        Save_SetTypedRecordFlags(0x13, 0, 2);
    }
    return arg0;
}


void Save_GetOptions(Quad800548C4 *arg0) {
    Quad800548C4 *v0 = (Quad800548C4 *)((u8 *)Save_GetProgressRecord(0) + 0x4);
    *arg0 = *v0;
    // PORT: in the castle's Cup format Round 2 is open only once the Round 1 Rival is beaten after the 5th cup: until
    // then the round switch (bit 0 of record +6) reads Round 1 (glc_cups.c)
    if (Port_GlcCup_Active() && !Port_GlcCup_Round2Open()) {
        *(u16 *)((u8 *)arg0 + 2) &= ~1;
    }
}

extern void * Save_GetProgressRecord(s32 arg0);
extern s32 Save_SetTypedRecordFlags(u32, void *, s16);


void Save_SetOptions(Quad800548C4 *arg0) {
    Quad800548C4 *dst;
    if (_bcmp(arg0, (u8 *)Save_GetProgressRecord(0) + 4, 0x10) != 0) {
        dst = (Quad800548C4 *)((u8 *)Save_GetProgressRecord(0) + 4);
        *dst = *arg0;
        Save_SetTypedRecordFlags(0x14, 0, 2);
    }
}


void func_8005493C(Pair80054210 *arg0) {
    *arg0 = ((unk_func_80051138 *)Save_GetProgressRecord(0))->unk_4C;
}

void func_80054974(Pair80054210 *arg0) {
    unk_func_80051138 *temp_v0;
    if (_bcmp(arg0, &((unk_func_80051138 *)Save_GetProgressRecord(0))->unk_4C, sizeof(Pair80054210)) != 0) {
        temp_v0 = (unk_func_80051138 *)Save_GetProgressRecord(0);
        temp_v0->unk_4C = *arg0;
        Save_SetTypedRecordFlags(0x14, 0, 2);
    }
}


u8 Save_GetPrizePokemonFlag(s32 arg0) {
    u8 result = 0;
    unk_func_80051138 *v0;
    if (arg0 >= 0 && arg0 < 2) {
        v0 = (unk_func_80051138 *)Save_GetProgressRecord(0);
        result = v0->unk_54[arg0];
    }
    return result;
}

void Save_SetPrizePokemonFlag(s32 arg0, u8 arg1) {
    unk_func_80051138 *temp_v0;
    u8 current;
    if ((arg0 >= 0) && (arg0 < 2)) {
        temp_v0 = (unk_func_80051138 *)Save_GetProgressRecord(0);
        current = temp_v0->unk_54[arg0];
        if (current != arg1) {
            temp_v0 = (unk_func_80051138 *)Save_GetProgressRecord(0);
            temp_v0->unk_54[arg0] = arg1;
            Save_SetTypedRecordFlags(0x14, 0, 2);
        }
    }
}

s32 Save_IsStageUnlocked(s32 arg0) {
    s32 result = 0;
    unk_func_80051138 *temp_v0;
    u32 flags;

    temp_v0 = (unk_func_80051138 *)Save_GetProgressRecord(0);
    flags = temp_v0->unk_0C;
    if ((arg0 >= 0) && (arg0 < 0x20)) {
        result = (flags & (1 << arg0)) != 0;
    }
    return result;
}

extern void * Save_GetProgressRecord(s32 arg0);
extern s32 Save_SetTypedRecordFlags(u32, void *, s16);
void Save_UnlockStage(s32 arg0) {
    unk_func_80051138 *temp_v0;
    s32 flags;
    temp_v0 = (unk_func_80051138 *)Save_GetProgressRecord(0);
    flags = (s32)temp_v0->unk_0C;
    if ((arg0 >= 0) && (arg0 < 0x20)) {
        flags |= 1 << arg0;
        if (flags != (s32)((unk_func_80051138 *)Save_GetProgressRecord(0))->unk_0C) {
            temp_v0 = (unk_func_80051138 *)Save_GetProgressRecord(0);
            temp_v0->unk_0C = (u32)flags;
            Save_SetTypedRecordFlags(0x14, 0, 2);
        }
    }
}

extern s32 Save_GetRecordBank(s32 arg0, s32 arg1);
// PORT: Save_GetSuspendRecord is defined above with host types
extern void func_80051864(void *a0, void *a1);
void Save_WriteSuspendData(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *temp_v0;
    u8 *var_s0;
    u8 *var_s2;
    s32 var_s1;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x15, -1)]) & 1) != 0) {
        temp_v0 = Save_GetSuspendRecord(0);
        temp_v0[0] |= 2;
        *(Header54B7C *)(temp_v0 + 2) = *(Header54B7C *)arg0;
        *(u16 *)(temp_v0 + 0x22) = arg2;
        for (var_s1 = 0; var_s1 < arg2; var_s1++) {
            func_80051864((void *)(arg1 + var_s1 * 0x58), (void *)(temp_v0 + 0x24 + var_s1 * 0x3C));
        }
    }
}

/* mkdraft:Save_LoadSuspendRecord begin */
extern s32 Save_GetRecordBank(s32 arg0, s32 arg1);
// PORT: Save_GetSuspendRecord is defined above with host types


s32 Save_LoadSuspendRecord(u8 *arg0, u8 *arg1) {
    u8 *temp_v0;
    s32 var_s1;
    s16 result = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x15, -1)]) & 1) != 0) {
        temp_v0 = Save_GetSuspendRecord(0);
        *(Header54B7C *)arg0 = *(Header54B7C *)(temp_v0 + 2);
        result = *(s16 *)(temp_v0 + 0x22);
        if (arg1 != NULL) {
            for (var_s1 = 0; var_s1 < result; var_s1++) {
                func_80051830(arg1 + var_s1 * 0x58, temp_v0 + 0x24 + var_s1 * 0x3C);
            }
        }
    }
    return result;
}
/* mkdraft:Save_LoadSuspendRecord end */

s32 Save_SuspendHeaderIsValid(u16 *arg0)
{
  int new_var;
  Save_GetRecordBank(0x15, -1);
  new_var = (*arg0) != 0xFFFF;
  return new_var;
}

/* mkdraft:Save_FlushBank begin */
// PORT: Flash_TransferPages is declared in port_types.h


// PORT: the body of Save_FlushBank (below), which brackets it
static s32 Save_FlushBankPages(s32 arg0) {
    SaveBank *entry; // PORT: typed (the decomp's Func80051780Entry view has s32 copies)
    s32 result;
    s32 temp;
    s32 count;
    s32 offset;
    entry = &sSaveBanks[arg0];
    temp = (u32)D_800972B0[arg0] >> 7;
    result = 0;
    if ((entry->flags & 1) && (entry->flags & 2)) {
        result = 1;
        _bcopy((void *)entry->primary, (void *)entry->backup, (u32)D_800972B0[arg0]);
        count = 0;
        while (Flash_EraseSector(arg0) == -1) {
            count++;
            if (count == 4) {
                return -1;
            }
        }
        count = 0;
        offset = arg0 << 7;
        while (Flash_TransferPages(entry->primary, offset, temp, 1) == -1) {
            count++;
            if (count == 4) {
                return -1;
            }
        }
        count = 0;
        while (Flash_EraseSector(arg0 + 4) == -1) {
            count++;
            if (count == 4) {
                return -1;
            }
        }
        count = 0;
        offset += 0x200;
        while (Flash_TransferPages(entry->backup, offset, temp, 1) == -1) {
            count++;
            if (count == 4) {
                return -1;
            }
        }
        entry->flags &= ~2;
    }
    return result;
}

// Writes a dirty save bank to flash: erase + program the primary copy, then the backup copy.
s32 Save_FlushBank(s32 arg0) {
    s32 result;

    // PORT: every 128-byte page program rewrote the whole save file (with its backup snapshot), 255 file writes when
    // a blank save is set up; bracketed, a bank flush is one file write (stadion's flash bracket, case 106c).
    Port_BeginFlashBankWrite();
    result = Save_FlushBankPages(arg0);
    Port_EndFlashBankWrite();
    return result;
}
/* mkdraft:Save_FlushBank end */

extern s32 Save_FlushBank(s32);

s32 Save_FlushDirtyBanks(void) {
    s32 result = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (Save_FlushBank(i)) {
            result |= 1 << i;
        }
    }
    return result;
}

void Save_ResetBank(u8 *arg0, intptr_t arg) { // PORT: a pool function; the bank as a struct
    u32 arg1 = (u32)arg;

    if ((arg1 >= 0x424E4B30U) && (arg1 < 0x424E4B34U)) {
        SaveBank *bank = &sSaveBanks[arg1 - 0x424E4B30];

        bank->primary = NULL;
        bank->flags &= ~3;
        bank->backup = NULL;
    }
}

// PORT: main_pool_alloc_with_func is declared in main_pool.h
// PORT: Flash_TransferPages is declared in port_types.h
s32 Save_AllocateBank(s32 arg0) {
    s32 result = 0;
    s32 size;
    void *data;
    size = D_800972B0[arg0];
    if (((struct Func80050CACEntry *)((u8 *)&sSaveBanks[arg0]))->unk4 == 0) {
        data = main_pool_alloc_with_func(size * 2, 0, arg0 + 0x424E4B30, (void *)Save_ResetBank);
        if (data != 0) {
            _bzero(data, size * 2);
            sSaveBanks[arg0].primary = data; // PORT: host pointers (were s32)
            sSaveBanks[arg0].backup = (u8 *)data + size;
            Flash_TransferPages(data, arg0 << 7, (u32)size >> 7, 0);
            Flash_TransferPages(((struct Func80050CACEntry *)((u8 *)&sSaveBanks[arg0]))->unk8, (arg0 << 7) + 0x200, (u32)size >> 7, 0);
            result = 1;
        }
    }
    return result;
}

s32 Save_IsRecordFooterValid(u8 *arg0, s32 arg1) {
    struct Footer {
        u16 magic;
        u16 version;
        u16 checksum;
    } *footer;

    footer = (struct Footer *)(arg0 + arg1 - 6);
    if (footer->magic != 0x5033) {
        return 0;
    }
    if (footer->version != 0x7630) {
        return 0;
    }
    if (footer->checksum != Save_Checksum(arg0, arg1)) {
        return 0;
    }
    return 1;
}

// Reconciles the two copies of save record type arg0 (arg1 selects the entry for
// types 16-18): Save_IsRecordFooterValid checks each copy's footer, a copy with a valid
// footer is copied over one without, and the record is reset when neither is valid.
void Save_LoadWithRepair(s32 arg0, s32 arg1) {
    s32 slot;
    s32 size;
    u8 *backup;
    u8 *primary;

    slot = -1;
    primary = NULL;
    backup = NULL;
    switch (arg0) {
        case 16:
            size = 384;
            slot = D_800972C0;
            primary = Save_GetTeamRecord(0, D_800972C0, arg1);
            backup = Save_GetTeamRecord(1, D_800972C0, arg1);
            break;
        case 17:
            slot = arg1;
            size = 1240;
            primary = func_80050F60(0, arg1);
            backup = func_80050F60(1, arg1);
            break;
        case 18:
            size = 524;
            primary = Save_GetItemStorageRecord(0, arg1);
            backup = Save_GetItemStorageRecord(1, arg1);
            break;
        case 19:
            size = 84;
            primary = Save_GetAcademyRecord(0);
            backup = Save_GetAcademyRecord(1);
            break;
        case 22:
            size = 2358;
            primary = Save_GetMailListRecord(0);
            backup = Save_GetMailListRecord(1);
            break;
        case 23:
            size = 1418;
            primary = Save_GetMailSlotsRecord(0);
            backup = Save_GetMailSlotsRecord(1);
            break;
        case 20:
            size = 96;
            primary = Save_GetProgressRecord(0);
            backup = Save_GetProgressRecord(1);
            break;
        case 21:
            size = 416;
            primary = Save_GetSuspendRecord(0);
            backup = Save_GetSuspendRecord(1);
            break;
        case 24:
            size = 592;
            primary = Save_GetCustomRulesRecord(0);
            backup = Save_GetCustomRulesRecord(1);
            break;
        case 25:
            size = 6928;
            primary = Save_GetRecordType19(0);
            backup = Save_GetRecordType19(1);
            break;
        case 26:
            size = 1168;
            primary = Save_GetRecordType1A(0);
            backup = Save_GetRecordType1A(1);
            break;
        case 27:
            size = 3024;
            primary = Save_GetRecordType1B(0);
            backup = Save_GetRecordType1B(1);
            break;
        case 28:
            size = 1008;
            primary = Save_GetGiftRecipientRecord(0);
            backup = Save_GetGiftRecipientRecord(1);
            break;
        case 29:
            size = 1608;
            primary = Save_GetGiftHistoryRecord(0);
            backup = Save_GetGiftHistoryRecord(1);
            break;
        case 30:
            size = 80;
            primary = Save_GetGiftGivenFlagsRecord(0);
            backup = Save_GetGiftGivenFlagsRecord(1);
            break;
    }

    if ((primary != NULL) && (backup != NULL)) {
        s32 primary_valid = Save_IsRecordFooterValid(primary, size);
        s32 valid;

        valid = primary_valid;
        valid = (Save_IsRecordFooterValid(backup, size) * 2) | valid;
        switch (valid) {
            case 0:
                Save_ResetAndCommitTypedRecord(arg0, arg1);
                return;
            case 1:
                Save_WriteRecord(primary, backup, size, Save_GetRecordBank(arg0, slot));
                return;
            case 2:
                Save_WriteRecord(backup, primary, size, Save_GetRecordBank(arg0, slot));
                break;
        }
    }
}

extern void Save_ResetAndCommitTypedRecord(s32 a0,s32 a1);
extern void Save_LoadWithRepair(s32, s32);
void func_800555B4(s32 arg0) {
    s32 i;
    s32 saved;

    saved = D_800972C0;
    for (D_800972C0 = 0; D_800972C0 < 4; D_800972C0++) {
        for (i = 0; i <= 9; i++) {
            if (arg0 == 0) {
                Save_LoadWithRepair(0x10, i);
            } else {
                Save_ResetAndCommitTypedRecord(0x10, i);
            }
        }
    }
    D_800972C0 = saved;
}

extern void Save_ResetAndCommitTypedRecord(s32 a0,s32 a1);
extern void Save_LoadWithRepair(s32, s32);
void func_8005565C(s32 arg0) {
    extern void Save_LoadWithRepair(s32, s32);
    s32 j;
    s32 old;
    old = D_800972C0;
    for (D_800972C0 = 4; D_800972C0 < 6; D_800972C0++) {
        j = 0;
        do {
            if (arg0 == 0) {
                Save_LoadWithRepair(0x10, j);
            } else {
                Save_ResetAndCommitTypedRecord(0x10, j);
            }
            j++;
        } while (j != 10);
    }
    D_800972C0 = old;
    j = 0;
    do {
        if (arg0 == 0) {
            Save_LoadWithRepair(0x11, j);
        } else {
            Save_ResetAndCommitTypedRecord(0x11, j);
        }
        j++;
    } while (j != 1);
    if (arg0 == 0) {
        Save_LoadWithRepair(0x16, 0);
        Save_LoadWithRepair(0x17, 0);
    } else {
        Save_ResetAndCommitTypedRecord(0x16, 0);
        Save_ResetAndCommitTypedRecord(0x17, 0);
    }
}

extern void Save_LoadWithRepair(s32, s32);
void func_8005577C(s32 arg0) {
    s32 var_s0;

    var_s0 = 1;
    do {
        if (arg0 == 0) {
            Save_LoadWithRepair(0x11, var_s0);
        } else {
            Save_ResetAndCommitTypedRecord(0x11, var_s0);
        }
        var_s0 += 1;
    } while (var_s0 != 0xE);
}

void func_800557E4(s32 arg0) {
    s32 var_s0;

    if (arg0 == 0) {
        Save_LoadWithRepair(0x14, 0);
        Save_LoadWithRepair(0x15, 0);
        Save_LoadWithRepair(0x13, 0);
        Save_LoadWithRepair(0x18, 0);
        Save_LoadWithRepair(0x19, 0);
        Save_LoadWithRepair(0x1A, 0);
        Save_LoadWithRepair(0x1B, 0);
        Save_LoadWithRepair(0x1C, 0);
        Save_LoadWithRepair(0x1D, 0);
        Save_LoadWithRepair(0x1E, 0);
    } else {
        Save_ResetAndCommitTypedRecord(0x14, 0);
        Save_ResetAndCommitTypedRecord(0x15, 0);
        Save_ResetAndCommitTypedRecord(0x13, 0);
        Save_ResetAndCommitTypedRecord(0x18, 0);
        Save_ResetAndCommitTypedRecord(0x19, 0);
        Save_ResetAndCommitTypedRecord(0x1A, 0);
        Save_ResetAndCommitTypedRecord(0x1B, 0);
        Save_ResetAndCommitTypedRecord(0x1C, 0);
        Save_ResetAndCommitTypedRecord(0x1D, 0);
        Save_ResetAndCommitTypedRecord(0x1E, 0);
    }
    var_s0 = 0;
    do {
        if (arg0 == 0) {
            Save_LoadWithRepair(0x12, var_s0);
        } else {
            Save_ResetAndCommitTypedRecord(0x12, var_s0);
        }
        var_s0 += 1;
    } while (var_s0 != 2);
}

extern void func_800555B4(s32);
extern void func_8005565C(s32);
s32 Save_EnsureBankLoaded(s32 arg0) {
    s32 var_v1 = 0;
    s32 *temp_v0;
    if (arg0 >= 0 && arg0 < 4) {
        temp_v0 = (s32 *)((u8 *)&sSaveBanks[arg0]);
        if ((*temp_v0 & 1) == 0) {
            var_v1 = 0;
            if (Save_AllocateBank(arg0) != 0) {
                switch (arg0) {
                case 0: func_800555B4(0); break;
                case 1: func_8005565C(0); break;
                case 2: func_8005577C(0); break;
                case 3: func_800557E4(0); break;
                }
                *temp_v0 |= 1;
                var_v1 = 1;
            }
        } else {
            var_v1 = 1;
        }
    }
    return var_v1;
}

extern s32 Save_EnsureBankLoaded(s32);

void Save_LoadAllBanks(void) {
    s32 var_s0;

    var_s0 = 0;
    do {
        Save_EnsureBankLoaded(var_s0);
        var_s0 += 1;
    } while (var_s0 != 4);
}

s32 Save_SelectTeamGroup(s32 arg0) { extern s32 D_800972C0; s32 old = D_800972C0; if (arg0 >= 0 && arg0 < 6) D_800972C0 = arg0; return old; }

// PORT: Save_GetTeamRecord is defined above with host types
s32 Save_ReadTeam(void *arg0, s32 arg1) {
    typedef struct { s32 words[96]; } Copy80055A9C;
    s32 result = 0;
    if ((arg1 >= 0) && (arg1 < 10)) {
        *(Copy80055A9C *)arg0 = *(Copy80055A9C *)Save_GetTeamRecord(0, D_800972C0, arg1);
        result = 1;
    }
    return result;
}

// PORT: Save_GetTeamRecord is defined above with host types
extern s32 Save_SetTypedRecordFlags(u32, void *, s16);
s32 Save_WriteTeam(void *arg0, s32 arg1) {
    struct Payload80055B14 { s32 words[96]; };
    struct Payload80055B14 *temp_v0;
    s32 result = 0;
    if ((arg1 >= 0) && (arg1 < 10)) {
        temp_v0 = (struct Payload80055B14 *)Save_GetTeamRecord(0, D_800972C0, arg1);
        *temp_v0 = *(struct Payload80055B14 *)arg0;
        Save_SetTypedRecordFlags(0x10, (void *)arg1, 2);
        result = 1;
    }
    return result;
}

s32 Deck_FindFirstFreeTeamSlot(void) {
    s32 i;
    for (i = 0; i < 0xA; i++) {
        if (Deck_IsSaveEntryPresent((void *)0x10, (void *)i) == 0) {
            break;
        }
    }
    return i;
}

extern s32 Save_ReadTeam(void *, s32);
extern s32 Save_WriteTeam(void *, s32);
extern void Save_ResetAndCommitTypedRecord(s32 a0,s32 a1);
extern void Save_CommitTypedRecord(s32,s32);
void Deck_CompactRegisteredTeams(void) {
s32 i; s32 j; s32 scan; u8 buf[0x180];
for (scan = 9; scan >= 0; scan--) { if (Deck_IsSaveEntryPresent((void *)0x10, (void *)scan)) break; }
for (j = scan - 1; j >= 0; j--) {
if (!Deck_IsSaveEntryPresent((void *)0x10, (void *)j)) {
for (i = j; i < 9; i++) {

Save_ReadTeam(buf + 12, i + 1);
Save_WriteTeam(buf + 12, i);
Save_CommitTypedRecord(0x10, i);
}
Save_ResetAndCommitTypedRecord(0x10, 9);
}
}
}

s32 Deck_ReadSaveEntry(s32 arg0, s32 arg1, s32 arg2, u8 *arg3);
u8 func_80055CCC(s32 arg0) {
    u8 result;
    u8 padding[8];

    result = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x1E, -1)]) & 1) &&
        (arg0 >= 0) && (arg0 < 0x22)) {
        Deck_ReadSaveEntry(0x1E, 0, arg0, &result);
    }
    return result;
}

extern s32 Save_GetRecordBank(s32 arg0, s32 arg1);
s32 Deck_ReadSaveEntry(s32 arg0, s32 arg1, s32 arg2, u8 *arg3);
u8 func_80055D44(s32 arg0)
{
    u8 result;
    s32 check;
    s32 idx;
    result = 0;
    check = arg0 + 0x22;
    idx = Save_GetRecordBank(0x1E, -1);
    if ((*(s32 *)((u8 *)&sSaveBanks[idx]) & 1) && (arg0 + 0x22) >= 0x22 && (arg0 + 0x22) < 0x46) {
        Deck_ReadSaveEntry(0x1E, 0, check, &result);
    }
    return result;
}

s32 Deck_ReadSaveEntry(s32 arg0, s32 arg1, s32 arg2, u8 *arg3);
extern s32 Save_WriteRecordEntry(s32, s32, s32, u8 *);


void func_80055DC4(s32 arg0, u8 arg1) {
    Temp80055DC4 temp;
    if ((*(s32 *)((u8 *)&sSaveBanks[Save_GetRecordBank(0x1E, -1)]) & 1) != 0 &&
        arg0 >= 0 && arg0 < 0x22) {
        Deck_ReadSaveEntry(0x1E, 0, arg0, &temp.value);
        if (temp.value != arg1) {
            Save_WriteRecordEntry(0x1E, 0, arg0, &arg1);
        }
    }
}

extern s32 Save_GetRecordBank(s32 arg0, s32 arg1);
s32 Deck_ReadSaveEntry(s32 arg0, s32 arg1, s32 arg2, u8 *arg3);
extern s32 Save_WriteRecordEntry(s32, s32, s32, u8 *);
void func_80055E54(s32 arg0, u8 arg1)
{
    s32 check;
    s32 idx;
    u8 value;
    check = arg0 + 0x22;
    idx = Save_GetRecordBank(0x1E, -1);
    if (((*(s32 *)((u8 *)&sSaveBanks[idx]) & 1) != 0) && ((arg0 + 0x22) >= 0x22) && ((arg0 + 0x22) < 0x46)) {
        Deck_ReadSaveEntry(0x1E, 0, check, &value);
        if (value != arg1) {
            Save_WriteRecordEntry(0x1E, 0, check, &arg1);
        }
    }
}

extern void * Save_GetProgressRecord(s32 arg0);
void Save_GetRoundProgress(void *arg0, s32 arg1) {
    unk_func_80055EF0 *temp_v0;
    if (arg1 >= 0 && arg1 < 2) {
        temp_v0 = &((unk_func_80051138 *)Save_GetProgressRecord(0))->unk_1C[arg1];
        *(unk_func_80055EF0 *)arg0 = *temp_v0;
    }
}

extern void * Save_GetProgressRecord(s32 arg0);
extern s32 Save_SetTypedRecordFlags(u32, void *, s16);
void Save_SetRoundProgress(void *arg0, s32 arg1) {
    if (arg1 < 0 || arg1 >= 2) {
        return;
    }
    if (_bcmp(arg0, &((unk_func_80051138 *)Save_GetProgressRecord(0))->unk_1C[arg1], 0x18) == 0) {
        return;
    }
    ((unk_func_80051138 *)Save_GetProgressRecord(0))->unk_1C[arg1] = *(unk_func_80055EF0 *)arg0;
    Save_SetTypedRecordFlags(0x14, 0, 2);
}

s32 Save_GetCastleRoomClearBit(s32 arg0) { s32 result = 0; switch (arg0) { case 5: result = 1; break; case 6: result = 2; break; case 7: result = 4; break; case 8: result = 8; break; case 9: result = 0x10; break; case 10: result = 0x20; break; case 11: result = 0x40; break; case 12: result = 0x80; break; case 13: result = 0x100; break; case 14: result = 1; break; case 15: result = 2; break; case 16: result = 1; break; case 17: result = 2; break; case 18: result = 4; break; case 19: result = 8; break; case 20: result = 0x10; break; case 21: result = 0x20; break; case 22: result = 0x40; break; case 23: result = 0x80; break; case 24: result = 0x100; break; } return result; }

extern void Save_GetRoundProgress(void *, s32);
s32 Save_IsRivalUnlocked(s32 arg0) {
    // PORT: the N64 code copied the 0x18-byte record to 4 bytes below a 0x18-byte local array (its stack frame had room
    // there); on the host that wrote over the saved return address and the White City menu jumped to a truncated one.
    unk_func_80055EF0 rec;
    s32 result = 1;
    Save_GetRoundProgress(&rec, arg0 != 0 ? 1 : 0);
    if ((rec.unk_06 & 1) != 1) result = 0;
    if ((rec.unk_07 & 0xF) != 0xF) result = 0;
    if ((rec.unk_08 & 0xF) != 0xF) result = 0;
    if ((rec.unk_09 & 1) != 1) result = 0;
    // PORT: in the castle's Cup format the 5th cup stands for Red's clear (glc_cups.c)
    if (!Port_GlcCup_CastleBeaten(arg0 != 0, (rec.unk_02 & 0x100) != 0)) result = 0;
    return result;
}

s32 Save_AreAllCupsCleared(void *arg0) {
    s32 var_v1;

    var_v1 = 1;
    if (!(((unk_func_80055EF0 *)arg0)->unk_06 & 1)) {
        var_v1 = 0;
    }
    if (!(((unk_func_80055EF0 *)arg0)->unk_09 & 1)) {
        var_v1 = 0;
    }
    if ((((unk_func_80055EF0 *)arg0)->unk_07 & 0xF) != 0xF) {
        var_v1 = 0;
    }
    if ((((unk_func_80055EF0 *)arg0)->unk_08 & 0xF) != 0xF) {
        var_v1 = 0;
    }
    return var_v1;
}

extern s32 Save_GetRecordBank(s32 arg0, s32 arg1);
extern void Save_GetRoundProgress(void *arg0, s32 arg1);
s32 Save_GetGbTowerUnlockTier(void) {
    s32 result = 0;
    s32 index;
    s32 slot;
    s32 score;
    u8 record[0x18]; // PORT: the whole round record (was 0x14: Save_GetRoundProgress copies 0x18 bytes past it on the host)
    slot = Save_GetRecordBank(0x14, -1);
    index = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[slot]) & 1) != 0) {
        do {
            Save_GetRoundProgress(record, index);
            score = 0;
            if (Save_AreAllCupsCleared(record) != 0) score = 1;
            if (Port_GlcCup_CastleBeaten(index, (*(u16 *)(record + 2) & 0x100) != 0)) score++; // PORT: Cup format
            if (score > 0) {
                if (index == 0) result = score;
                else result = score + 2;
            }
            index++;
        } while (index != 2);
    }
    return result;
}

extern s32 Save_GetRecordBank(s32 arg0, s32 arg1);
extern void Save_GetRoundProgress(void *arg0, s32 arg1);
s32 Save_IsRivalBeaten(s32 arg0)
{
    s32 padding;
    s32 idx;
    s32 result;
    u8 data[0x18];

    idx = Save_GetRecordBank(0x14, -1);
    result = 0;
    if ((*(s32 *)((u8 *)&sSaveBanks[idx]) & 1) != 0) {
        Save_GetRoundProgress(data, arg0 ? 1 : 0);
        // PORT: in the castle's Cup format the Rival's win counts (Round 2, the title) only with the castle beaten in
        // cups too, since the Rival comes only then (glc_cups.c)
        if (data[0xA] != 0 && Port_GlcCup_CastleBeaten(arg0 != 0, 1)) {
            result = 1;
        }
    }
    return result;
}

extern s32 Save_IsRivalBeaten(s32);
s32 Save_GetRivalRoundsBeaten(void) { s32 var_v1 = 0; if (Save_IsRivalBeaten(0) != 0) { var_v1 = 1; } if (Save_IsRivalBeaten(1) != 0) { var_v1 = 2; } return var_v1; }
