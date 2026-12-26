#include "global.h"
#include "enhancements/enhancements.h"
#include "585D0.h"
#include "3280.h"
#include "C180.h"
#include "4C2E0.h"
#include "517E0.h"
#include "65820.h"
#include "4CC20.h"
#include "641E0.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void GbMail_ImportRecord(u8*, u8*);
s32 GbPak_DetectRam(s32, u8*);
s32 GbPak_InitializePorts(void);
u8 GbTower_SetPollMask(u8);
s8* HAL_Strcpy(s8*, s8*);
s32 Species_FromInternalIndex(s32);


extern s32 GbTower_CheckPakRemoved(s32, u8);


// GbSave_CacheTrainerInfo refreshes this identity and clears the two bytes at 0x5E.
// GbSave_GetTrainerIdAndName copies the ID, decoded name area and cleared pair as 16 bytes.
GbSavePortView gGbSavePorts[4];
// PORT: prototypes (port_compat.h declares these K&R), so that a pointer passed in an s32 shows up
void _bcopy(const void *, void *, int);
void _bzero(void *, int);
// PORT: D_80128730 (s32[4] on the N64): per-port buffer pointers (selectors 38/39), C-owned with host pointers
u8 *gGbSaveDldBuffers[4];
#define GB_SAVE(port) (gGbSavePorts[port].save_data)
#define GB_MAIL(port) (gGbSavePorts[port].unk_68)


u16 GbSave_ReadU16LE(const u8* arg0) {
    return (u16)((arg0[1] << 8) | arg0[0]);
}

void GbSave_WriteU16LittleEndian(u8 *arg0, u16 arg1)
{
  u16 new_var;
  arg0[0] = arg1 & 0xFFFF;
  arg0[1] = (new_var = arg1 >> 8);
}

void func_800579FC(void) {}
void func_800579FC_padding(void) {}
void func_800579FC_padding2(void) {}
void func_800579FC_padding3(void) {}

extern u8 D_80128574[];
s32 GbSave_IsGoldSilver(s32 arg0) {
    u8 value = gGbSavePorts[arg0].version;
    if ((value == 5) || (value == 6)) {
        return 1;
    }
    return 0;
}

extern u8 D_80128574[]; s32 func_80057A5C(s32 index) { return gGbSavePorts[index].version == 7; }

u8 func_8005D92C(s32);
s32 GbSave_IsGen1Cartridge(s32 arg0) {
    s32 v0 = func_8005D92C(arg0);
    if (v0 == 1 || v0 == 2 || v0 == 3 || v0 == 4) {
        return 1;
    }
    return 0;
}

extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
s32 GbPak_VerifyWrite(s32 port, u8 *data, s32 addr, u32 size) {
    u32 chunk;
    u8 *buf;

    while (size != 0) {
        chunk = (size < 0x400) ? size : 0x400;
        buf = D_80128750;
        if (GbPak_ReadCommand(port, D_80128750, addr, (chunk + 0x1F) & 0xFFE0) != 0) {
            if (!port) {} // FAKE
            return 0;
        }
        size -= chunk;
        addr += chunk;
        while (chunk-- > 0) {
            if (*data++ != *buf++) {
                return 0;
            }
        }
    }
    return 1;
}

s32 GbPak_WriteCommand(s32 arg0, u8 *arg1, s32 arg2, s32 arg3);// PORT: as defined in game/src/56F90.c
s32 GbPak_VerifyWrite(s32, u8 *, s32, u32);
s32 GbPak_WriteVerified(s32 arg0, u8 *arg1, s32 arg2, s32 arg3) {
    s32 var_s0;

    var_s0 = 0;
loop_1:
    if ((GbPak_WriteCommand(arg0, arg1, arg2, arg3) == 0) && (GbPak_VerifyWrite(arg0, arg1, arg2, arg3) != 0)) {
        return 1;
    }
    var_s0 += 1;
    if (var_s0 == 4) {
        return 0;
    }
    goto loop_1;
}

s32 GbSave_IsNameTerminated(s8 *arg0) {
    s32 i = 0;
    if (*arg0++ == 0x50) return 1;
    i += 1;
    if (*arg0++ == 0x50) return 1;
    i += 1;
    if (*arg0++ == 0x50) return 1;
    i = 3;
    while (i != 0xB) {
        i += 4;
        if (*arg0++ == 0x50) return 1;
        if (*arg0++ == 0x50) return 1;
        if (*arg0++ == 0x50) return 1;
        if (*arg0++ == 0x50) return 1;
    }
    return 0;
}

// Save-buffer handle passed by value to the format validators.

s32 GbSave_IsGen1ChecksumValid(s32 arg0, Arg1_80057F58 arg1) {
    s32 result = 0;
    u32 sum = 0;
    u8 *start;
    u8 *last;
    u8 *p;
    u8 *e;

    start = arg1.p + 0x18;
    last = arg1.p + 0xFA3;
    p = start;
    e = last;
    if (GbSave_IsNameTerminated((s8 *)start) != 0) {
        if (p <= e) {
            do {
                sum += *p++;
            } while (p <= e);
        }
        result = (sum & 0xFF) == 0xFF;
    }
    return result;
}

s32 GbSave_IsGsChecksumValid(s32 arg0, Arg1_80057F58 arg1) {
    s32 result = 0;
    u32 sum = 0;
    u8 *start;
    u8 *last;
    u8 *p;
    u8 *e;

    start = arg1.p + 9;
    last = arg1.p + 0xD68;
    p = start;
    e = last;
    if (GbSave_IsNameTerminated((s8 *)(arg1.p + 0xB)) != 0) {
        if (p <= e) {
            do {
                sum += *p++;
            } while (p <= e);
        }
        result = (u16)(sum & 0xFFFF) == GbSave_ReadU16LE(arg1.p + 0xD69);
    }
    return result;
}

s32 GbSave_IsCrystalChecksumValid(s32 arg0, Arg1_80057F58 arg1) {
    s32 result = 0;
    u32 sum = 0;
    u8 *start;
    u8 *last;
    u8 *p;
    u8 *e;

    start = arg1.p + 9;
    last = arg1.p + 0xB82;
    p = start;
    e = last;
    if (GbSave_IsNameTerminated((s8 *)(arg1.p + 0xB)) != 0) {
        if (p <= e) {
            do {
                sum += *p++;
            } while (p <= e);
        }
        result = (u16)(sum & 0xFFFF) == GbSave_ReadU16LE(arg1.p + 0xD0D);
    }
    return result;
}

extern s32 GbSave_IsGen1ChecksumValid(s32, Arg1_80057F58);
extern s32 GbSave_IsGsChecksumValid(s32, Arg1_80057F58);
extern s32 GbSave_IsCrystalChecksumValid(s32, Arg1_80057F58);
s32 GbSave_VerifyMainSaveChecksum(s32 arg0, Arg1_80057F58 arg1) {
    s32 result = 0;
    switch (func_8005D92C(arg0)) {
    case 1:
    case 2:
    case 3:
    case 4:
        result = GbSave_IsGen1ChecksumValid(arg0, arg1);
        break;
    case 5:
    case 6:
        result = GbSave_IsGsChecksumValid(arg0, arg1);
        break;
    case 7:
        result = GbSave_IsCrystalChecksumValid(arg0, arg1);
        break;
    }
    return result;
}

void GbSave_ComputeChecksum(u8 *start, u8 *end) {
    s32 sum = 0;

    while (start < end) {
        sum += *start++;
    }
    *end = 0xFF - (sum & 0xFF);
}

void GbSave_ComputeChecksumRange(u8 *arg0, u8 *arg1, u8 *arg2) {
    s32 sum;
    sum = 0;
    if (arg0 <= arg1) {
        do {
            sum += *arg0++;
        } while (arg0 <= arg1);
    }
    GbSave_WriteU16LittleEndian(arg2, sum);
}

extern s32 GbPak_ReadId(u8, OSGbpakId *, u8 *);
s32 GbSave_IdentifyFormat(s32 arg0) {
    OSGbpakId id;
    u8 status;
    s32 result = 0;
    if (GbPak_ReadId(arg0 & 0xFF, &id, &status) == 0 && id.company_code == 0x3031 && id.country_code != 0) {
        id.game_title[7] = 0;
        if (HAL_Strcmp(id.game_title, (const s8 *)"POKEMON") == 0) {
            if (HAL_Strcmp(id.game_title + 8, (const s8 *)"RED") == 0) result = 1;
            else if (HAL_Strcmp(id.game_title + 8, (const s8 *)"GREEN") == 0) result = 2;
            else if (HAL_Strcmp(id.game_title + 8, (const s8 *)"BLUE") == 0) result = 3;
            else {
                id.game_title[9] = 0;
                if (HAL_Strcmp(id.game_title + 8, (const s8 *)"Y") == 0) result = 4;
                else if (HAL_Strcmp(id.game_title + 8, (const s8 *)"G") == 0) result = 5;
                else if (HAL_Strcmp(id.game_title + 8, (const s8 *)"S") == 0) result = 6;
            }
        } else if (HAL_Strcmp(id.game_title, (const s8 *)"PM_CRYS") == 0) result = 7;
    }
    return result;
}

extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
s32 GbSave_ReadGen1MainSave(s32 index) {
    GbSavePortView *rec;
    s32 result;
    Arg1_80057F58 data;
    s32 i;

    rec = &gGbSavePorts[index];
    data.p = rec->save_data;
    result = 0;
    if (GbPak_ReadCommand(index, data.p, 0x2580, 0xFC0) == 0) {
        for (i = 0; i < 3; i++) {
            result = GbSave_VerifyMainSaveChecksum(index, data);
            if (result != 0) {
                if (rec->flags & 0x80000000) {
                    rec->unk_06 = data.p[0xFA3];
                    rec->flags &= 0x7FFFFFFF;
                } else {
                    result = data.p[0xFA3] == rec->unk_06;
                }
                return result;
            }
        }
    }
    return result;
}

extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
s32 GbSave_ReadGoldSilverMainSave(s32 port) {
    s32 result = 0;
    s32 attempt;
    Arg1_80057F58 data;
    u8 backup_primary[0xBA0];
    u8 backup_secondary[0x1C0];
    u8 backup_metadata[0x60];
    data.p = gGbSavePorts[port].save_data;
    for (attempt = 0; attempt != 3; attempt++) {
        if (GbPak_ReadCommand(port, data.p, 0x2000, 0xD80) == 0) {
            result = GbSave_VerifyMainSaveChecksum(port, data);
            if (result != 0) {
                if (gGbSavePorts[port].flags & 0x80000000) {
                    gGbSavePorts[port].unk_06 = GbSave_ReadU16LE(data.p + 0xD69);
                    gGbSavePorts[port].flags &= 0x7FFFFFFF;
                } else {
                    result = gGbSavePorts[port].unk_06 == GbSave_ReadU16LE(data.p + 0xD69);
                }
                return result;
            }
            if (GbPak_ReadCommand(port, backup_primary, 0xC60, 0xBA0) == 0 &&
                GbPak_ReadCommand(port, backup_secondary, 0x3D80, 0x1C0) == 0 &&
                GbPak_ReadCommand(port, backup_metadata, 0x7E20, 0x60) == 0) {
                _bcopy(backup_primary + 0xB, data.p + 0x3D9, 0x47D);
                *(GbSaveBackupBlock4DF *)(data.p + 0x88A) = *(GbSaveBackupBlock4DF *)(backup_primary + 0x488);
                _bcopy(backup_primary + 0x967, data.p + 9, 0x226);
                _bcopy(backup_secondary + 0x16, data.p + 0x22F, 0x1AA);
                *(GbSaveBackupHeader8 *)data.p = *(GbSaveBackupHeader8 *)(backup_metadata + 0x10);
                data.p[8] = backup_metadata[0x18];
                *(GbSaveBackupBlock34 *)(data.p + 0x856) = *(GbSaveBackupBlock34 *)(backup_metadata + 0x19);
                _bcopy(backup_metadata + 0x4D, data.p + 0xD69, 2);
                data.p[0xD6B] = backup_metadata[0x4F];
                result = GbSave_VerifyMainSaveChecksum(port, data);
                if (result != 0) {
                    if (gGbSavePorts[port].flags & 0x80000000) {
                        gGbSavePorts[port].unk_06 = GbSave_ReadU16LE(data.p + 0xD69);
                        gGbSavePorts[port].flags &= 0x7FFFFFFF;
                    } else {
                        result = gGbSavePorts[port].unk_06 == GbSave_ReadU16LE(data.p + 0xD69);
                    }
                    return result;
                }
            }
        }
    }
    return result;
}

extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
s32 GbSave_ReadCrystalMainSave(s32 port) {
    s32 result = 0;
    s32 i;
    Arg1_80057F58 data;
    data.p = gGbSavePorts[port].save_data;
    for (i = 0; i != 3; i++) {
        if (GbPak_ReadCommand(port, data.p, 0x2000, 0xD20) == 0) {
            result = GbSave_VerifyMainSaveChecksum(port, data);
            if (result != 0) {
                if (gGbSavePorts[port].flags & 0x80000000) {
                    gGbSavePorts[port].unk_06 = GbSave_ReadU16LE(data.p + 0xD0D);
                    gGbSavePorts[port].flags &= 0x7FFFFFFF;
                } else {
                    result = gGbSavePorts[port].unk_06 == GbSave_ReadU16LE(data.p + 0xD0D);
                }
                return result;
            }
            if (GbPak_ReadCommand(port, data.p, 0x1200, 0xD20) == 0) {
                result = GbSave_VerifyMainSaveChecksum(port, data);
                if (result != 0) {
                    if (gGbSavePorts[port].flags & 0x80000000) {
                        gGbSavePorts[port].unk_06 = GbSave_ReadU16LE(data.p + 0xD0D);
                        gGbSavePorts[port].flags &= 0x7FFFFFFF;
                    } else {
                        result = gGbSavePorts[port].unk_06 == GbSave_ReadU16LE(data.p + 0xD0D);
                    }
                    return result;
                }
            }
        }
    }
    return result;
}

s32 GbSave_ReadMainSave(s32 arg0)
{
    s32 result = 0;
    switch (func_8005D92C(arg0)) {
    case 1:
    case 2:
    case 3:
    case 4:
        result = GbSave_ReadGen1MainSave(arg0);
        break;
    case 5:
    case 6:
        result = GbSave_ReadGoldSilverMainSave(arg0);
        break;
    case 7:
        result = GbSave_ReadCrystalMainSave(arg0);
        if (result != 0) {
            GbSave_RepairCrystalEggTrainerNames(arg0);
        }
        break;
    }
    return result;
}

s32 GbSave_GetDecorationEventFlag(u8 arg0) {
    return (arg0 < 0x29) ? ((arg0 + 0x2A4) & 0xFFFF) : ((arg0 + 0x2A7) & 0xFFFF);
}

extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
extern void GbSave_SetEventFlag(s32 arg0, u16 arg1);
s32 GbSave_ReadGiftDataAndSyncFlags(s32 index) {
    s32 result;
    u8 *buffer = GB_MAIL(index);
    s32 i;

    result = GbPak_ReadCommand(index, buffer, 0x600, 0x640) == 0;
    if (result) {
        for (i = 1; i != 43; i++) {
            if (GbSave_TestGiftDecorationFlag(index, (u8)i)) {
                GbSave_SetEventFlag(index, GbSave_GetDecorationEventFlag((u8)i));
            }
        }
    }
    return result;
}

s32 GbSave_WriteGen1SaveBlock(s32 index) {
    struct SaveBuffer { u8 *p; } data;

    data.p = gGbSavePorts[index].save_data;
    GbSave_ComputeChecksum(data.p + 0x18, data.p + 0xFA3);
    gGbSavePorts[index].unk_06 = data.p[0xFA3];
    return GbPak_WriteVerified(index, data.p, 0x2580, 0xFC0);
}

extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
s32 GbSave_WriteGoldSilverMainSave(s32 port) {
    Arg1_80057F58 data;
    u8 backup_primary[0xBA0];
    u8 backup_secondary[0x1C0];
    u8 backup_metadata[0x60] = { 0 }; // PORT: bytes 0x50-0x5F are never filled but still written to cart RAM 0xBE70-0xBE7F (unused SRAM): zero, as on ares, not host stack
    data.p = gGbSavePorts[port].save_data;
    GbSave_ComputeChecksumRange(data.p + 9, data.p + 0xD68, data.p + 0xD69);
    gGbSavePorts[port].unk_06 = GbSave_ReadU16LE(data.p + 0xD69);
    if (GbPak_WriteVerified(port, data.p, 0x2000, 0xD80) != 0) {
        if (GbPak_ReadCommand(port, backup_primary, 0xC60, 0x20) != 0) return 0;
        if (GbPak_ReadCommand(port, backup_primary + 0xB80, 0x17E0, 0x20) != 0) return 0;
        _bcopy(data.p + 0x3D9, backup_primary + 0xB, 0x47D);
        *(GbSaveBackupBlock4DF *)(backup_primary + 0x488) = *(GbSaveBackupBlock4DF *)(data.p + 0x88A);
        _bcopy(data.p + 9, backup_primary + 0x967, 0x226);
        if (GbPak_ReadCommand(port, backup_secondary, 0x3D80, 0x20) != 0) return 0;
        _bcopy(data.p + 0x22F, backup_secondary + 0x16, 0x1AA);
        if (GbPak_ReadCommand(port, backup_metadata, 0x7E20, 0x20) != 0) return 0;
        *(GbSaveBackupHeader8 *)(backup_metadata + 0x10) = *(GbSaveBackupHeader8 *)data.p;
        backup_metadata[0x18] = data.p[8];
        *(GbSaveBackupBlock34 *)(backup_metadata + 0x19) = *(GbSaveBackupBlock34 *)(data.p + 0x856);
        _bcopy(data.p + 0xD69, backup_metadata + 0x4D, 2);
        backup_metadata[0x4F] = data.p[0xD6B];
        if (GbPak_WriteVerified(port, backup_primary, 0xC60, 0xBA0) != 0 &&
            GbPak_WriteVerified(port, backup_secondary, 0x3D80, 0x1C0) != 0 &&
            GbPak_WriteVerified(port, backup_metadata, 0x7E20, 0x60) != 0) return 1;
    }
    return 0;
}

s32 GbSave_WriteCrystalMainSave(s32 index) {
    struct SaveBuffer { u8 *p; } data;

    data.p = gGbSavePorts[index].save_data;
    GbSave_ComputeChecksumRange(data.p + 9, data.p + 0xB82, data.p + 0xD0D);
    gGbSavePorts[index].unk_06 = GbSave_ReadU16LE(data.p + 0xD0D);
    if (GbPak_WriteVerified(index, data.p, 0x2000, 0xD20) != 0 &&
        GbPak_WriteVerified(index, data.p, 0x1200, 0xD20) != 0) {
        return 1;
    }
    return 0;
}

s32 GbSave_WriteMainSave(s32 arg0)
{
    s32 result = 0;
    switch (func_8005D92C(arg0)) {
    case 1:
    case 2:
    case 3:
    case 4:
        result = GbSave_WriteGen1SaveBlock(arg0);
        break;
    case 5:
    case 6:
        result = GbSave_WriteGoldSilverMainSave(arg0);
        break;
    case 7:
        result = GbSave_WriteCrystalMainSave(arg0);
        break;
    }
    return result;
}

s32 GbSave_WriteMailAndGiftBlock(s32 arg0) {
    return GbPak_WriteVerified(arg0, GB_MAIL(arg0), 0x600, 0x640);
}
void func_80058D98_padding(void) {}
void func_80058D98_padding2(void) {}

s32 GbSave_InvalidateGen1Checksum(s32 arg0)
{
    struct Local { u8 *p; } data; // FAKE: the struct copy keeps the pointer in a stack slot that each use reloads
    volatile s64 padding; // FAKE: pads the frame; never accessed

    data.p = gGbSavePorts[arg0].save_data;
    GbSave_ComputeChecksum(data.p + 0x18, data.p + 0xFA3);
    data.p[0xFA3] ^= 0xFF;
    return GbPak_WriteVerified(arg0, (data.p + 0xFA0), 0x3520, 0x20);
}

s32 GbSave_InvalidateGoldSilverChecksum(s32 arg0) {
    struct Local { u8 *p; } data; // FAKE: the struct copy keeps the pointer in a stack slot that each use reloads
    s32 result;
    volatile s64 padding; // FAKE: grows the frame from 0x28 to 0x30 bytes; never accessed

    data.p = gGbSavePorts[arg0].save_data;
    GbSave_ComputeChecksumRange(data.p + 9, data.p + 0xD68, data.p + 0xD69);
    *(u16 *)(data.p + 0xD69) ^= 0xFFFF;
    result = GbPak_WriteVerified(arg0, (data.p + 0xD00), 0x2D00, 0x20);
    result &= GbPak_WriteVerified(arg0, (data.p + 0xD00), 0x7F00, 0x20);
    return result;
}

s32 GbSave_InvalidateCrystalChecksum(s32 arg0) {
    struct Local { u8 *p; } data; // FAKE: the struct copy keeps the pointer in a stack slot that each use reloads
    s32 result;
    volatile s64 padding; // FAKE: pads the frame; never accessed

    data.p = gGbSavePorts[arg0].save_data;
    GbSave_ComputeChecksumRange(data.p + 9, data.p + 0xB82, data.p + 0xD0D);
    *(u16 *)(data.p + 0xD0D) ^= 0xFFFF;
    result = GbPak_WriteVerified(arg0, (data.p + 0xD00), 0x2D00, 0x20);
    result &= GbPak_WriteVerified(arg0, (data.p + 0xD00), 0x7F00, 0x20);
    return result;
}

s32 GbSave_InvalidateMainSaveChecksum(s32 arg0) {
    s32 result = 0;
    switch (func_8005D92C(arg0)) {
    case 1:
    case 2:
    case 3:
    case 4:
        result = GbSave_InvalidateGen1Checksum(arg0);
        break;
    case 5:
    case 6:
        result = GbSave_InvalidateGoldSilverChecksum(arg0);
        break;
    case 7:
        result = GbSave_InvalidateCrystalChecksum(arg0);
        break;
    }
    return result;
}

extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
extern s32 GbSave_WriteGen1BoxBank(s32, s32);
s32 GbSave_ReadGen1BoxBank(s32 arg0, s32 arg1) {
    u8 *base = gGbSavePorts[arg0].unk_64;
    s32 size = (arg1 == 0) ? 0x4000 : 0x6000;
    return GbPak_ReadCommand(arg0, base + arg1 * 0x1A60, size, 0x1A60) == 0;
}

s32 GbSave_ReadGen1BoxBanks(s32 arg0) {
    if (GbSave_ReadGen1BoxBank(arg0, 0) != 0) {
        return GbSave_ReadGen1BoxBank(arg0, 1);
    }
    return 0;
}

extern s32 GbSave_ReadRtcTime(u8, u16 *, u8 *, u8 *, u8 *, u8);
extern s32 GbPak_ReadCommand();
s32 GbSave_ReadGen2BoxBanks(s32 arg0) {
    return GbPak_ReadCommand(arg0, gGbSavePorts[arg0].unk_64, 0x4000, 0x3E40) == 0;
}

s32 GbSave_ReadBoxBanks(s32 arg0) {
    s32 result;
    result = 0x0;
    switch ((u16)func_8005D92C(arg0)) {
    case 1:
    case 2:
    case 3:
    case 4:
        result = GbSave_ReadGen1BoxBanks(arg0);
        break;
    case 5:
    case 6:
    case 7:
        result = GbSave_ReadGen2BoxBanks(arg0);
        break;
    }
    return result;
}

s32 GbSave_WriteGen1BoxBank(s32 arg0, s32 arg1) {
    u8 *base = gGbSavePorts[arg0].unk_64;
    s32 size = (arg1 == 0) ? 0x4000 : 0x6000;
    return GbPak_WriteVerified(arg0, base + arg1 * 0x1A60, size, 0x1A60);
}

s32 GbSave_WriteGen1BoxBanks(s32 arg0) {
    if (GbSave_WriteGen1BoxBank(arg0, 0) != 0) {
        return GbSave_WriteGen1BoxBank(arg0, 1);
    }
    return 0;
}

s32 GbSave_WriteGen2BoxBanks(s32 arg0) {
    return GbPak_WriteVerified(arg0, gGbSavePorts[arg0].unk_64, 0x4000, 0x3E40); // PORT: v0; the decomp has no return
}

s32 GbSave_WriteBoxBanks(s32 arg0) {
    s32 result;
    result = 0x0;
    switch ((u16)func_8005D92C(arg0)) {
    case 1:
    case 2:
    case 3:
    case 4:
        result = GbSave_WriteGen1BoxBanks(arg0);
        break;
    case 5:
    case 6:
    case 7:
        result = GbSave_WriteGen2BoxBanks(arg0);
        break;
    }
    return result;
}

extern s32 GbSave_CacheTrainerInfo(s32);
extern s32 GbSave_GetRecordCount(s32, s32, s32);
extern s32 GbSave_WriteMailAndGiftBlock(s32);
extern s32 GbPak_ValidateAndRefresh(s32, u8 *, u8 *);
extern s32 GbTower_CheckPakRemoved(s32, u8);
extern s32 GbSave_WriteMainSave(s32 arg0);
s32 GbSave_WriteRequestedBuffers(s32 port, u8 flags) {
    u8 status;
    s32 result = 1;
    s32 touched = 0;
    if (GbPak_ValidateAndRefresh(port, &status, gGbSavePorts[port].ramPattern) == 0) {
        Game_ShutdownAndLoadFragment(port, 2);
    }
    if ((flags & 2) && (gGbSavePorts[port].flags & 2)) {
        result &= GbSave_WriteMailAndGiftBlock(port);
        touched = 1;
    }
    if ((flags & 1) && (gGbSavePorts[port].flags & 1)) {
        result &= GbSave_WriteMainSave(port), touched = 1;
        if (result != 0) {
            GbSave_CacheTrainerInfo(port);
            gGbSavePorts[port].unk_48 = GbSave_GetRecordCount(32, port, 0);
        }
    }
    if ((flags & 4) && (gGbSavePorts[port].flags & 4)) {
        result &= GbSave_WriteBoxBanks(port), touched = 1;
    }
    result &= GbTower_CheckPakRemoved(port, status);
    return result & touched;
}

s32 GbSave_CommitBoxes(s32 arg0) { // PORT: was void; callers read v0
    return GbSave_WriteRequestedBuffers(arg0, 4);
}

void GbSave_ClearGen1Boxes(s32 arg0)
{
    s32 i;
    struct Buffer { u8 *data; } buffer;

    buffer.data = gGbSavePorts[arg0].unk_64;
    HAL_Memset(buffer.data, 0xFF, 0x34C0);
    for (i = 0; i < 6; i++) {
        buffer.data[i * 0x462] = 0;
        buffer.data[i * 0x462 + 0x1A60] = 0;
    }
}

void GbSave_ClearGen2Boxes(s32 arg0)
{
    s32 i;
    Batch59578Buffer buffer;

    buffer.data = gGbSavePorts[arg0].unk_64;
    HAL_Memset(buffer.data, 0xFF, 0x3E40);
    for (i = 0; i < 7; i++) {
        buffer.data[i * 0x450] = 0;
        buffer.data[i * 0x450 + 0x2000] = 0;
    }
}

extern void GbSave_ClearGen1Boxes(s32 arg0);
extern void GbSave_ClearGen2Boxes(s32 arg0);
void GbSave_ClearBoxBuffers(s32 arg0) {
    switch (func_8005D92C(arg0)) {
        case 1: case 2: case 3: case 4:
            GbSave_ClearGen1Boxes(arg0);
            break;
        case 5: case 6: case 7:
            GbSave_ClearGen2Boxes(arg0);
            break;
    }
}

void GbSave_OnBufferFreed(s32 arg0, u32 arg1) {
    GbSavePortView *record;
    s32 index;
    if (arg1 >= 0x44415430U && arg1 < 0x44415434U) {
        index = arg1 - 0x44415430U;
        record = &gGbSavePorts[index];
        record->flags &= 0xDFFFFFFE;
        record->save_data = 0;
        return;
    }
    if (arg1 >= 0x424F5830U && arg1 < 0x424F5834U) {
        index = arg1 - 0x424F5830U;
        record = &gGbSavePorts[index];
        record->flags &= 0xBFFFFFFB;
        record->unk_64 = 0;
        return;
    }
    if (arg1 >= 0x44543230U && arg1 < 0x44543234U) {
        index = arg1 - 0x44543230U;
        record = &gGbSavePorts[index];
        record->flags &= 0xDFFFFFFD;
        record->unk_68 = 0;
        return;
    }
    if (arg1 >= 0x50545030U && arg1 < 0x50545034U) {
        index = arg1 - 0x50545030U;
        record = &gGbSavePorts[index];
        record->flags &= 0xDFFFFFF7;
        record->unk_6C = 0;
        return;
    }
    if (arg1 >= 0x444C4430U && arg1 < 0x444C4434U) {
        index = arg1 - 0x444C4430U;
        record = &gGbSavePorts[index];
        record->flags &= 0xDFFFFFEF;
        gGbSaveDldBuffers[index] = NULL;
    }
}


void GbSave_ClassifySaveLocation(s32 arg0) {
    s32 i;
    s32 a;
    s32 b;
    Arg1_80057F58 data = { gGbSavePorts[arg0].save_data };

    gGbSavePorts[arg0].flags &= ~0x100;
    switch (func_8005D92C(arg0)) {
    case 1:
    case 2:
    case 3:
    case 4:
        b = data.p[0x8A];
        for (i = 0; i < 12; i++) {
            if (b == D_800972E0[i]) {
                gGbSavePorts[arg0].flags |= 0x100;
                break;
            }
        }
        break;
    case 5:
    case 6:
        b = data.p[0x869];
        a = data.p[0x868];
        if (a == D_8009734C[0] && b == D_8009734C[1]) {
            gGbSavePorts[arg0].flags |= 0x10000;
        } else if (a == D_80097350[0] && b == D_80097350[1]) {
            gGbSavePorts[arg0].flags |= 0x20100;
        } else {
            for (i = 0; i < 23; i++) {
                if (a == D_800972EC[i][0] && b == D_800972EC[i][1]) {
                    gGbSavePorts[arg0].flags |= 0x100;
                    break;
                }
            }
        }
        break;
    case 7:
        b = data.p[0x844];
        a = data.p[0x843];
        if (a == D_8009734C[0] && b == D_8009734C[1]) {
            gGbSavePorts[arg0].flags |= 0x10000;
        } else if (a == D_80097350[0] && b == D_80097350[1]) {
            gGbSavePorts[arg0].flags |= 0x20100;
        } else {
            for (i = 0; i < 24; i++) {
                if (a == D_8009731C[i][0] && b == D_8009731C[i][1]) {
                    gGbSavePorts[arg0].flags |= 0x100;
                    break;
                }
            }
        }
        break;
    }
}

extern u8 D_80128570[]; s32 func_80059AE0(s32 index) { return (gGbSavePorts[index].flags & 0x10000) != 0; }

extern s32 GbSave_ReadMainSave(s32 arg0);
extern u8 func_8005D92C(s32 index);
// PORT: main_pool_alloc_with_func is declared in main_pool.h
// PORT: main_pool_try_free is declared in main_pool.h
s8 GbSave_LoadMainSave(s32 port) {
    s32 result = 0;
    if (gGbSavePorts[port].flags & 1) {
        return 0;
    }
    switch ((u32)func_8005D92C(port)) {
    case 1:
    case 2:
    case 3:
    case 4:
        gGbSavePorts[port].save_data = (u8 *)main_pool_alloc_with_func(4032, 0, port + 0x44415430, GbSave_OnBufferFreed);
        break;
    case 5:
    case 6:
        gGbSavePorts[port].save_data = (u8 *)main_pool_alloc_with_func(3456, 0, port + 0x44415430, GbSave_OnBufferFreed);
        break;
    case 7:
        gGbSavePorts[port].save_data = (u8 *)main_pool_alloc_with_func(3360, 0, port + 0x44415430, GbSave_OnBufferFreed);
        break;
    }
    if (gGbSavePorts[port].save_data != 0) {
        gGbSavePorts[port].flags |= 1;
        result = GbSave_ReadMainSave(port);
        if (result == 0) {
            main_pool_try_free(gGbSavePorts[port].save_data);
        }
    }
    if (result != 0) {
        switch ((u32)func_8005D92C(port)) {
        case 5:
        case 6:
            if ((GB_SAVE(port))[8] == 99 && (GB_SAVE(port))[3435] == 127) {
                break;
            }
            return 5;
        case 7:
            if ((GB_SAVE(port))[8] == 99 && (GB_SAVE(port))[3343] == 127) {
                break;
            }
            return 5;
        }
        return 0;
    }
    return 3;
}

// PORT: main_pool_alloc_with_func is declared in main_pool.h
// PORT: main_pool_try_free is declared in main_pool.h
extern s32 GbSave_ReadGiftDataAndSyncFlags(s32);
s32 GbSave_LoadMailAndGiftData(s32 arg0) {
    s32 result = 0;
    if ((gGbSavePorts[arg0].flags & 2) != 0) return 1;
    gGbSavePorts[arg0].unk_68 = (u8 *)main_pool_alloc_with_func(0x640, 0, arg0 + 0x44543230, GbSave_OnBufferFreed);
    if (gGbSavePorts[arg0].unk_68 != 0) {
        gGbSavePorts[arg0].flags |= 2;
        result = GbSave_ReadGiftDataAndSyncFlags(arg0);
        if (result == 0) main_pool_try_free(gGbSavePorts[arg0].unk_68);
    }
    return result;
}
void func_80059D00_padding(void) {}
void func_80059D00_padding2(void) {}

extern s32 GbSave_IsGen1Cartridge(s32 arg0);
// PORT: main_pool_alloc_with_func is declared in main_pool.h
// PORT: main_pool_try_free is declared in main_pool.h
s32 GbSave_LoadBoxData(s32 arg0)
{
    u8 pad[8];
    s32 result;
    s32 flags;
    GbSavePortView *p;

    p = &gGbSavePorts[arg0];
    flags = p->flags;
    result = 0;
    if (!(flags & 1)) {
        return 0;
    }
    if (flags & 4) {
        return 1;
    }
    if (GbSave_IsGen1Cartridge(arg0) != 0) {
        p->unk_64 = main_pool_alloc_with_func(0x34C0, 0, arg0 + 0x424F5830, GbSave_OnBufferFreed);
    } else {
        p->unk_64 = main_pool_alloc_with_func(0x3E40, 0, arg0 + 0x424F5830, GbSave_OnBufferFreed);
    }
    if (p->unk_64 != 0) {
        p->flags |= 4;
        if (GbSave_GetCurrentBoxNumber(arg0) > 0) {
            result = GbSave_ReadBoxBanks(arg0);
            if (result == 0) {
                main_pool_try_free(p->unk_64);
            }
        } else {
            GbSave_SetGen1HasChangedBoxes(arg0);
            GbSave_ClearBoxBuffers(arg0);
            result = 1;
        }
    }
    return result;
}

// PORT: Mobile Stadium's Crystal buffers (the JP build's flag 8 and 0x10 loads, absent from the US build). The JP code
// reads the cart's Mobile data (battery RAM bank 7 at 0x0000 / 0x1000) in the JP record layout; a US cartridge has no
// such RAM (its bank 7 is bank 3, the boxes), and this build's records differ (88-byte Pokemon, 1168-byte teams), so the
// buffers hold the records in this build's layout and live in a file next to the cart's save, <save>.mobile
// (Port_GbMobileLoad / Port_GbMobileStore, transfer_pak.cpp), which every record write updates. The cart's own save is
// never touched. Layout of the Dld buffer: [0] team count, [1] rule count, rules (68 bytes) from +0x10, teams (1168
// bytes) from +0x180; the Ptp buffer holds the one 544-byte profile (Fragment7ProfileRecord), its count is
// D_80128744. A cart without a file starts empty and fragment7_cart.c fills it from the cart's own party.
#define GBSAVE_DLD_SIZE 0x1000
#define GBSAVE_DLD_RULES 0x10
#define GBSAVE_DLD_TEAMS 0x180
#define GBSAVE_PTP_SIZE 0x220
// Fragment 7's banks for a Game Boy source hold at most 5 rules, 3 teams and 1 profile (the capacities of
// Fragment7_InitializeRuleBank / TeamBank / ProfileBank with expanded == 0: fragment7_C4C10.c), so these slots fit the
// 0x1000-byte buffer (rules end at 0x10 + 5 * 68 = 0x15C, teams at 0x180 + 3 * 1168 = 0xF30). The accessors refuse any
// other slot instead of trusting the caller.
#define GBSAVE_DLD_RULE_SLOTS 5
#define GBSAVE_DLD_TEAM_SLOTS 3
extern int Port_GbMobileLoad(int channel, u8 *dld, u32 dldSize, u8 *ptp, u32 ptpSize, u8 *profileCount);
extern void Port_GbMobileStore(int channel, const u8 *dld, u32 dldSize, const u8 *ptp, u32 ptpSize, u8 profileCount);
// 1: the cart's file has been read or written, 0: a new cart whose buffers fragment7_cart.c still has to fill
static u8 sMobileFileKnown[4];

// Writes the buffers to the cart's file (what is not in memory is kept as the file has it).
static void GbSave_MobileFlush(s32 port) {
    static u8 dld[GBSAVE_DLD_SIZE];
    static u8 ptp[GBSAVE_PTP_SIZE];
    u8 count = 0;

    if (!Port_Enh_MobileStadiumEnabled() || port < 0 || port > 3) {
        return;
    }
    memset(dld, 0, sizeof(dld));
    memset(ptp, 0, sizeof(ptp));
    Port_GbMobileLoad(port, dld, GBSAVE_DLD_SIZE, ptp, GBSAVE_PTP_SIZE, &count);
    if (gGbSaveDldBuffers[port] != NULL) {
        memcpy(dld, gGbSaveDldBuffers[port], GBSAVE_DLD_SIZE);
    }
    if (gGbSavePorts[port].unk_6C != NULL) {
        memcpy(ptp, gGbSavePorts[port].unk_6C, GBSAVE_PTP_SIZE);
        count = D_80128744[port];
    }
    Port_GbMobileStore(port, dld, GBSAVE_DLD_SIZE, ptp, GBSAVE_PTP_SIZE, count);
    sMobileFileKnown[port] = 1;
}

// 1 when the cart's buffers are loaded and still have to be filled from the cart (fragment7_cart.c)
s32 GbSave_MobileNeedsSeed(s32 port) {
    return port >= 0 && port < 4 && !sMobileFileKnown[port] && gGbSaveDldBuffers[port] != NULL &&
           gGbSavePorts[port].unk_6C != NULL;
}

// Reads the cart's file into the buffers that are in memory; 0 when the cart has none
static s32 GbSave_MobileRestore(s32 port) {
    static u8 dld[GBSAVE_DLD_SIZE];
    static u8 ptp[GBSAVE_PTP_SIZE];
    u8 count = 0;

    sMobileFileKnown[port] = 0;
    if (Port_GbMobileLoad(port, dld, GBSAVE_DLD_SIZE, ptp, GBSAVE_PTP_SIZE, &count) == 0) {
        return 0;
    }
    if (gGbSaveDldBuffers[port] != NULL) {
        memcpy(gGbSaveDldBuffers[port], dld, GBSAVE_DLD_SIZE);
    }
    if (gGbSavePorts[port].unk_6C != NULL) {
        memcpy(gGbSavePorts[port].unk_6C, ptp, GBSAVE_PTP_SIZE);
        D_80128744[port] = count;
    }
    sMobileFileKnown[port] = 1;
    return 1;
}

static s32 GbSave_LoadPtpBuffer(s32 port) {
    GbSavePortView *record = &gGbSavePorts[port];

    if (record->flags & 8) {
        return 1;
    }
    record->unk_6C = main_pool_alloc_with_func(GBSAVE_PTP_SIZE, 0, port + 0x50545030, GbSave_OnBufferFreed);
    if (record->unk_6C == NULL) {
        return 0;
    }
    record->flags |= 8;
    _bzero(record->unk_6C, GBSAVE_PTP_SIZE);
    D_80128744[port] = 0;
    GbSave_MobileRestore(port);
    return 1;
}

static s32 GbSave_LoadDldBuffer(s32 port) {
    GbSavePortView *record = &gGbSavePorts[port];

    if (record->flags & 0x10) {
        return 1;
    }
    gGbSaveDldBuffers[port] = main_pool_alloc_with_func(GBSAVE_DLD_SIZE, 0, port + 0x444C4430, GbSave_OnBufferFreed);
    if (gGbSaveDldBuffers[port] == NULL) {
        return 0;
    }
    record->flags |= 0x10;
    _bzero(gGbSaveDldBuffers[port], GBSAVE_DLD_SIZE);
    D_80128740[port] = 1;
    GbSave_MobileRestore(port);
    return 1;
}

extern s8 GbSave_LoadMainSave(s32);
extern s32 GbPak_ValidateAndRefresh(s32, u8 *, u8 *);
extern s32 GbTower_CheckPakRemoved(s32, u8);
extern s32 GbSave_IsGen1Cartridge(s32 arg0);
extern s32 GbSave_LoadBoxData(s32 arg0);
s32 GbSave_LoadRequestedBuffers(s32 port, u8 flags) {
    u8 status;
    s32 result = 0;
    if ((D_80128748 & (1 << port)) && gGbSavePorts[port].state == 0) {
        result = GbPak_ValidateAndRefresh(port, &status, gGbSavePorts[port].ramPattern);
        if (result == 0) {
            Game_ShutdownAndLoadFragment(port, 2);
        }
        if (flags & 1) {
            result &= !GbSave_LoadMainSave(port);
        }
        if (flags & 4) {
            result &= GbSave_LoadBoxData(port);
        }
        if (GbSave_IsGen1Cartridge(port) == 0 && (flags & 2)) {
            result &= GbSave_LoadMailAndGiftData(port);
        }
        if (Port_Enh_MobileStadiumEnabled() && GbSave_IsGen1Cartridge(port) == 0 && func_80057A5C(port) != 0) {
            if (flags & 8) {
                result &= GbSave_LoadPtpBuffer(port);
            }
            if (flags & 0x10) {
                result &= GbSave_LoadDldBuffer(port);
            }
        }
        if (GbTower_CheckPakRemoved(port, status) == 0) {
            Game_ShutdownAndLoadFragment(port, 2);
        }
    }
    return result;
}

s32 GbSave_LoadMainSaveBuffer(s32 arg0) {
    return GbSave_LoadRequestedBuffers(arg0, 1);
}

void GbSave_LoadMailAndGiftBlock(s32 arg0) {
    GbSave_LoadRequestedBuffers(arg0, 2);
}

void GbSave_LoadMainSaveAndBoxes(s32 arg0) {
    GbSave_LoadRequestedBuffers(arg0, 5);
}

void GbSave_LoadRequestedBuffersFlag08(s32 arg0) {
    GbSave_LoadRequestedBuffers(arg0, 8);
}

void GbSave_LoadRequestedBuffersFlag10(s32 arg0) {
    GbSave_LoadRequestedBuffers(arg0, 16);
}

s32 GbSave_LoadMainSaveAndBoxSpecies(s32 arg0) {
    s32 result = GbSave_LoadRequestedBuffers(arg0, 5);
    if (result != 0) {
        GbSave_BuildSpeciesBitmap(arg0);
    }
    return result;
}

s32 GbSave_LoadAllAndBoxSpecies(s32 arg0) {
    s32 result = GbSave_LoadRequestedBuffers(arg0, 7);
    if (result != 0) {
        GbSave_BuildSpeciesBitmap(arg0);
    }
    return result;
}

s32 GbSave_LoadAllBuffers(s32 arg0) {
    s32 result = GbSave_LoadRequestedBuffers(arg0, 0xFF);
    if (result != 0) {
        GbSave_BuildSpeciesBitmap(arg0);
    }
    return result;
}

extern void GbSave_ResetPortCache(u8);
void GbSave_ResetPortCache(u8 port) {
    GbSavePortView *record;
    s64 *identity;

    record = &gGbSavePorts[port];
    identity = (s64 *)&record->trainer_id; // +0x50: trainer_id, trainer_name, reserved_5E
    record->flags = 0x80000000;
    record->save_data = NULL;
    record->unk_64 = NULL;
    record->unk_68 = NULL;
    record->unk_6C = NULL;
    record->state = 1;
    record->version = 0;
    record->unk_48 = 0;
    identity[0] = 0;
    identity[1] = 0;
    gGbSaveDldBuffers[port] = NULL;
    D_80128740[port] = 0;
    D_80128744[port] = 0;
    _bzero(record->unk_49, 7);
}

extern s32 GbPak_IsCartOff(s32);
extern s32 GbPak_IsCartOn(s32);
extern s32 GbPak_InitializeCartridge(s32);
extern s32 GbTower_VerifyPakStillInserted(s32, u8 *);
extern s32 GbSave_IdentifyFormat(s32 arg0);
s32 GbTower_PollPortState(s32 arg0) {
    s32 result = 0;
    u8 *status = D_80097374 + arg0;
    switch (*status) {
    case 0:
        GbTower_CheckPakRemoved(arg0, 0);
        *status += 1;
    case 1:
        if (GbPak_IsCartOff(arg0) != 0) {
            *status += 1;
        }
        break;
    case 2:
        if (GbPak_IsCartOn(arg0) != 0) {
            *status += 1;
        }
        result = 1;
        break;
    case 3:
        if (GbPak_InitializeCartridge(arg0) != 0) {
            result = 3;
            if (GbSave_IdentifyFormat(arg0) == gGbSavePorts[arg0].version) {
                if (GbTower_VerifyPakStillInserted(arg0, gGbSavePorts[arg0].ramPattern) != 0) {
                    result = 2;
                }
            }
        }
        *status = 0;
        break;
    }
    return result;
}

extern s32 GbPak_InitializeCartridge(s32);
extern s32 GbSave_IdentifyFormat(s32);
extern s32 GbTower_VerifyPakStillInserted(s32, u8 *);
extern s32 GbTower_CheckPakRemoved(s32, u8);
extern void GbPak_ClearPortState(u8);
extern void GbSave_ResetPortCache(u8);
s32 GbTower_ValidatePortCartridge(s32 port) {
    s32 format;
    s32 result = 0;
    if ((1 << port) & D_80128748) {
        if (GbPak_InitializeCartridge(port) != 0) {
            format = GbSave_IdentifyFormat(port);
            if (format == gGbSavePorts[port].version) {
                if (GbTower_VerifyPakStillInserted(port, gGbSavePorts[port].ramPattern) != 0) {
                    result = 1;
                }
            }
        }
        if (GbTower_CheckPakRemoved(port, 0) == 0) {
            Game_ShutdownAndLoadFragment(port, 2);
        }
    }
    if (result == 0) {
        D_80128748 &= ~(1 << port);
        D_8012874D &= ~(1 << port);
        GbPak_ClearPortState((u8)port);
        GbSave_ResetPortCache((u8)port);
    }
    return result;
}

/* mkdraft:GbSave_CollectGen1FeatureFlags begin */
extern s32 GbSave_GetRecordCount(s32, s32, s32);
// Record GS feature flags for one Transfer Pak port from its cached save data:
// 0x200 when save_data[0x477] has bit 0x20, 0x400 when save_data[0x51D] has
// bit 1, and 0x4000 when item 69 appears in either two-byte item list. The list
// lengths come from GbSave_GetRecordCount commands 43 and 34; the lists start at
// save_data + 0x4A and save_data + 0x267.
//
// The port state base (gGbSavePorts[port]) is written inline rather than
// held in a local: IDO folds the repeated expression into one common
// subexpression and spills it once for the whole body.


void GbSave_CollectGen1FeatureFlags(s32 port) {
    s32 item_index;
    s32 item_count;
    u8 item;
    u8 *save_data;

    save_data = GB_SAVE(port);
    gGbSavePorts[port].unk_48 = GbSave_GetRecordCount(32, port, 0);
    if (*(s8 *)(save_data + 0x477) & 0x20) {
        gGbSavePorts[port].flags |= 0x200;
    }
    if (*(s8 *)(save_data + 0x51D) & 1) {
        gGbSavePorts[port].flags |= 0x400;
    }
    item_count = GbSave_GetRecordCount(43, port, 0);
    for (item_index = 0; item_index < item_count; item_index++) {
        item = save_data[item_index * 2 + 0x4A];
        if (item == 69) {
            gGbSavePorts[port].flags |= 0x4000;
        }
    }
    item_count = GbSave_GetRecordCount(34, port, 0);
    for (item_index = 0; item_index < item_count; item_index++) {
        item = save_data[item_index * 2 + 0x267];
        if (item == 69) {
            gGbSavePorts[port].flags |= 0x4000;
        }
    }
}
/* mkdraft:GbSave_CollectGen1FeatureFlags end */

// Unreferenced `jr ra; nop` pair at 0x8005A5BC, immediately after GbSave_CollectGen1FeatureFlags and
// before GbSave_FlagEventMailItem.
//@asm/us/nonmatchings/585D0/GbSave_CollectGen1FeatureFlags.s
void func_8005A468_padding(void) {}

u8 GbSave_FlagEventMailItem(u8 arg0, u8 *arg1) {
    arg0 = arg0 & 0xFF;
    switch (arg0) {
    case 0xBB:
        *arg1 |= 1;
        break;
    case 0xBD:
        *arg1 |= 2;
        break;
    }
    return *arg1;
}

extern s32 GbSave_GetRecordCount(s32, s32, s32);
extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
extern s32 GbSave_TestEventFlag(s32, u16);
extern void Save_CommitTypedRecord(s32, s32);
extern u8 GbSave_FlagEventMailItem(u8, u8 *);
void GbSave_CollectGsFeatureFlags(s32 port) {
    u8 *save_data;
    GbSavePortView *port_state;
    s32 item_count;
    u8 flags;
    u8 item;
    u8 progress;
    s32 item_index;
    u8 *item_cursor;
    u8 *payload;
    u8 command_block[32];
    port_state = &gGbSavePorts[port];
    save_data = port_state->save_data;
    payload = save_data + 9;
    port_state->unk_48 = GbSave_GetRecordCount(32, port, 0);
    if (GbPak_ReadCommand(port, command_block, 0xBE0, 32) == 0 && command_block[5] != 255) {
        port_state->flags |= 0x1000;
        if (command_block[4] != 0) {
            port_state->flags |= 0x2000;
        }
    }
    if (GbSave_TestEventFlag(port, 68) != 0) {
        port_state->flags |= 0x800;
    }
    if (GbSave_TestEventFlag(port, 31) != 0) {
        port_state->flags |= 0x100000;
    }
    progress = payload[976];
    if (progress & 1) {
        port_state->flags |= 0x200;
    }
    progress = payload[976];
    if (progress & 2) {
        port_state->flags |= 0x200000;
    }
    progress = payload[976];
    if (progress & 64) {
        port_state->flags |= 0x80000;
    }
    flags = Save_GetAcademyItemFlags();
    item_count = GbSave_GetRecordCount(44, port, 0);
    item_index = 0;
    if (item_count > 0) {
        item_cursor = payload;
        do {
            item = item_cursor[item_index + 1089];
            if (item == 54) {
                port_state->flags |= 0x4000;
            }
            item_index++;
        } while (item_index < item_count);
    }
    item_count = GbSave_GetRecordCount(32, port, 0);
    item_index = 0;
    if (item_count > 0) {
        item_cursor = save_data + 2186;
        do {
            GbSave_FlagEventMailItem(((u8 (*)[48])(item_cursor + 8))[item_index][1], &flags);
            item_index++;
        } while (item_index < item_count);
    }
    item_count = GbSave_GetRecordCount(43, port, 0);
    item_index = 0;
    if (item_count > 0) {
        item_cursor = payload;
        do {
            GbSave_FlagEventMailItem(((u8 (*)[2])(item_cursor + 1047))[item_index][0], &flags);
            item_index++;
        } while (item_index < item_count);
    }
    item_count = GbSave_GetRecordCount(34, port, 0);
    item_index = 0;
    if (item_count > 0) {
        item_cursor = payload;
        do {
            item = ((u8 (*)[2])(item_cursor + 1142))[item_index][0];
            if (item == 54) {
                port_state->flags |= 0x4000;
            }
            GbSave_FlagEventMailItem(item, &flags);
            item_index++;
        } while (item_index < item_count);
    }
    if (flags != Save_GetAcademyItemFlags()) {
        Save_SetAcademyItemFlags(flags);
        Save_CommitTypedRecord(19, 0);
    }
}

void func_8005A8E4(void) {
}

u8 GbSave_AddCrystalKeyItemFlag(u8 arg0, u8 *arg1) {
    arg0 = arg0 & 0xFF;
    if (arg0 != 0x46) {
        if (arg0 == 0x74) {
            *arg1 |= 4;
        }
    } else {
        *arg1 |= 8;
    }
    return *arg1;
}

extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
void GbSave_ReadAuxiliaryStatus(u8 port) {
    u8 block[32];
    if (GbPak_ReadCommand(port, block, 0x8000, sizeof(block)) == 0) {
        _bcopy(block, gGbSavePorts[port].unk_49, 7);
    }
}

extern void Save_GetOptions(void *);
void GbSave_CollectCrystalFeatureFlags(s32 port) {
    s32 item_count;
    u8 *item_cursor;
    u8 *payload;
    /* The item byte survives the first callback; the other byte holds feature flags. */
    u16 item_and_features;
    u8 progress_flags;
    u8 current_item;
    u8 *save_data;
    GbSavePortView *port_state;
    s32 item_index;
    u8 command_block[32];
    struct { u16 unknown_00; u16 flags; u32 unknown_04[3]; } persistent_status;
    port_state = &gGbSavePorts[port];
    save_data = port_state->save_data;
    payload = save_data + 9;
    port_state->unk_48 = GbSave_GetRecordCount(32, port, 0);
    if (GbPak_ReadCommand(port, command_block, 0xBE0, 32) == 0 && command_block[5] != 255) {
        port_state->flags |= 0x1000;
        if (command_block[4] != 0) {
            port_state->flags |= 0x2000;
        }
    }
    if (GbSave_TestEventFlag(port, 68) != 0) {
        port_state->flags |= 0x800;
    }
    if (GbSave_TestEventFlag(port, 31) != 0) {
        port_state->flags |= 0x100000;
    }
    progress_flags = payload[977];
    if (progress_flags & 1) {
        port_state->flags |= 0x200;
    }
    progress_flags = payload[977];
    if (progress_flags & 2) {
        port_state->flags |= 0x200000;
    }
    progress_flags = payload[977];
    if (progress_flags & 64) {
        port_state->flags |= 0x80000;
    }
    ((u8 *)&item_and_features)[1] = Save_GetAcademyItemFlags();
    item_count = GbSave_GetRecordCount(44, port, 0);
    item_index = 0;
    if (item_count > 0) {
        item_cursor = payload;
        do {
            current_item = item_cursor[item_index + 1090];
            if (current_item == 54) {
                port_state->flags |= 0x4000;
            }
            GbSave_AddCrystalKeyItemFlag(current_item, &((u8 *)&item_and_features)[1]);
            item_index++;
        } while (item_index < item_count);
    }
    item_count = GbSave_GetRecordCount(32, port, 0);
    item_index = 0;
    if (item_count > 0) {
        item_cursor = save_data + 2149;
        do {
            GbSave_FlagEventMailItem(((u8 (*)[48])(item_cursor + 8))[item_index][1], &((u8 *)&item_and_features)[1]);
            item_index++;
        } while (item_index < item_count);
    }
    item_count = GbSave_GetRecordCount(43, port, 0);
    item_index = 0;
    if (item_count > 0) {
        item_cursor = payload;
        do {
            GbSave_FlagEventMailItem(((u8 (*)[2])(item_cursor + 1048))[item_index][0], &((u8 *)&item_and_features)[1]);
            item_index++;
        } while (item_index < item_count);
    }
    item_count = GbSave_GetRecordCount(34, port, 0);
    item_index = 0;
    if (item_count > 0) {
        item_cursor = payload;
        do {
            current_item = ((u8 (*)[2])(item_cursor + 1143))[item_index][0];
            if (current_item == 54) {
                port_state->flags |= 0x4000;
            }
            ((u8 *)&item_and_features)[0] = current_item;
            GbSave_AddCrystalKeyItemFlag(current_item, &((u8 *)&item_and_features)[1]);
            GbSave_FlagEventMailItem(((u8 *)&item_and_features)[0], &((u8 *)&item_and_features)[1]);
            item_index++;
        } while (item_index < item_count);
    }
    Save_GetOptions(&persistent_status);
    if ((persistent_status.flags & 0x100) == 0) {
        persistent_status.flags |= 0x100;
        Save_SetOptions(&persistent_status);
        Save_CommitTypedRecord(20, 0);
    }
    if (GbSave_TestEventFlag(port, 0x340) != 0) {
        ((u8 *)&item_and_features)[1] |= 0x10;
    }
    GbSave_ReadAuxiliaryStatus((u8)port);
    if (((u8 *)&item_and_features)[1] != Save_GetAcademyItemFlags()) {
        Save_SetAcademyItemFlags(((u8 *)&item_and_features)[1]);
        Save_CommitTypedRecord(19, 0);
    }
}

extern void GbSave_CollectGen1FeatureFlags(s32);
extern void GbSave_CollectGsFeatureFlags(s32);
extern void GbSave_CollectCrystalFeatureFlags(s32);
void GbSave_CollectFeatureFlags(s32 arg0) {
    switch (func_8005D92C(arg0)) {
        case 1: case 2: case 3: case 4:
            GbSave_CollectGen1FeatureFlags(arg0);
            break;
        case 5: case 6:
            GbSave_CollectGsFeatureFlags(arg0);
            break;
        case 7:
            GbSave_CollectCrystalFeatureFlags(arg0);
            break;
    }
}

extern s8 GbSave_LoadMainSave(s32);
extern s32 GbSave_CacheTrainerInfo(s32);
extern void GbSave_ClassifySaveLocation(s32);
extern void GbSave_CollectFeatureFlags(s32);
void GbSave_LoadPortSave(s32 arg0) {
    GbSavePortView *record = &gGbSavePorts[arg0];
    s8 result;
    record->flags &= 0xFF0000FF;
    result = GbSave_LoadMainSave(arg0);
    record->state = result;
    if ((result & 0xFF) == 0) {
        GbSave_CacheTrainerInfo(arg0);
        GbSave_ClassifySaveLocation(arg0);
        GbSave_CollectFeatureFlags(arg0);
    }
}

extern void Save_EnsureBankLoaded(s32);
extern s32 GbPak_ReadIdAndDetectRam(s32, u8 *, void *);
extern void Save_FlushBank(s32);
void GbTower_StartPortSession(s32 arg0) {
    u8 flag;
    if (D_80128748 & (1 << arg0)) {
        Save_EnsureBankLoaded(3);
        if (GbPak_ReadIdAndDetectRam(arg0, &flag, gGbSavePorts[arg0].ramPattern) == 0) {
            Game_ShutdownAndLoadFragment(arg0, 2);
        }
        gGbSavePorts[arg0].flags |= 0x80000000;
        GbSave_LoadPortSave(arg0);
        if (GbTower_CheckPakRemoved(arg0, flag) == 0) {
            Game_ShutdownAndLoadFragment(arg0, 2);
        }
        Save_FlushBank(3);
    }
}

s32 GbSave_ScanAllPorts(void) {
    s32 i;
    s32 j;
    s32 temp_v0 = GbPak_InitializePorts();

    D_8012874C = temp_v0 & 0xFF;
    D_8012874D = (temp_v0 >> 16) & 0xFF;
    D_80128748 = 0;

    Save_EnsureBankLoaded(3);

    for (i = 0; i < 4; i++) {
        GbSavePortView *entry = &gGbSavePorts[i];
        GbSave_ResetPortCache((u8)i);
        if (D_8012874D & (1 << i)) {
            entry->state = 2;
            entry->version = GbSave_IdentifyFormat(i);
            if (entry->version) {
                D_80128748 |= 1 << i;
                if (GbPak_DetectRam(i, entry->ramPattern) == 0) {
                    Game_ShutdownAndLoadFragment(i, 2);
                }
                GbSave_LoadPortSave(i);
            }
            GbTower_CheckPakRemoved(i, 0);
        }
    }

    Save_FlushBank(3);

    if (D_8012874C != 0) {
        GbTower_SetPollMask((u8)D_80128748); // PORT: the N64 read byte 3 of this word (big endian: the low byte, the ports whose cartridge was identified); on a little-endian host byte 3 is the high byte, always 0, so removal polling never ran
    }

    return D_80128748;
}

extern u16 GbData_ReadU16BE(const u8 *);
extern s32 GbSave_IsGen1Cartridge(s32 arg0);
extern void GbData_WriteU16BE(u8* arg0, s32 arg1);
void GbSave_SetGen1HasChangedBoxes(s32 arg0) {
    u8 *record; // PORT: a pointer (was 32-bit)
    u16 value;
    if (GbSave_IsGen1Cartridge(arg0) != 0) {
        record = GB_SAVE(arg0);
        value = GbData_ReadU16BE((u8 *)(record + 0x2CC));
        if ((value & 0x8000) == 0) {
            GbData_WriteU16BE((u8 *)(record + 0x2CC), value | 0x8000);
        }
    }
}

s32 GbSave_CommitMainSave(s32 arg0) { // PORT: was void; callers read v0
    return GbSave_WriteRequestedBuffers(arg0, 1);
}

s32 GbSave_IsGen1Cartridge(s32);
s32 GbSave_CommitMailAndGiftBlock(s32 arg0) {
    if (GbSave_IsGen1Cartridge(arg0) != 0) {
        return 1;
    }
    return GbSave_WriteRequestedBuffers(arg0, 2);
}

s32 GbSave_IsGen1Cartridge(s32);
s32 GbSave_CommitBufferFlag8(s32 arg0) {
    if (GbSave_IsGen1Cartridge(arg0) != 0) {
        return 1;
    }
    return GbSave_WriteRequestedBuffers(arg0, 8);
}

s32 GbSave_IsGen1Cartridge(s32);
s32 GbSave_CommitBufferFlag16(s32 arg0) {
    if (GbSave_IsGen1Cartridge(arg0) != 0) {
        return 1;
    }
    return GbSave_WriteRequestedBuffers(arg0, 16);
}

s32 GbSave_CommitAll(s32 arg0) { // PORT: was void; callers read v0
    return GbSave_WriteRequestedBuffers(arg0, 0xFF);
}

extern s32 GbPak_ValidateAndRefresh(s32, u8 *, u8 *);
void GbSave_RequirePakValid(s32 arg0) {
    if (GbPak_ValidateAndRefresh(arg0, 0, gGbSavePorts[arg0].ramPattern) == 0) {
        Game_ShutdownAndLoadFragment(arg0, 2);
    }
}

void GbSave_RequirePakPresent(s32 arg0) {
    if (GbTower_CheckPakRemoved(arg0, 0) == 0)
        Game_ShutdownAndLoadFragment(arg0, 2);
}

u8 *GbSave_GetGen1BoxBuffer(s32 arg0, s32 arg1) { // PORT: returns the box's buffer (was s32)
    u8 *result = NULL;
    u32 state = (u32)GbSave_GetCurrentBoxNumber(arg0);
    GbSavePortView *record = &gGbSavePorts[arg0];
    u8 *base = record->save_data;
    u8 *field = record->unk_64;
    s32 product = arg1 * 0x462;
    if ((s32)state > 0) {
        if ((u32)(arg1 + 1) == state) result = base + 0xB40;
        else if (arg1 < 6) result = field + product;
        else result = field + product + 0x14;
    }
    return result;
}

u8 *GbSave_GetGen2BoxBuffer(s32 index, s32 box) {
    u8 *result = 0;
    s32 state = GbSave_GetCurrentBoxNumber(index);
    u8 *base = gGbSavePorts[index].unk_64;
    s32 offset = box * 0x450;
    if (state > 0) {
        if (box >= 7) {
            result = base + offset + 0x1D0;
        } else {
            result = base + offset;
        }
    }
    return result;
}

extern s32 GbText_IsValid(void *);
extern void GbText_DecodeTrainerName10(void *, void *);
void GbSave_ImportName(u8 *arg0, const u8 *arg1, const u8 *arg2)
{
    u8 buffer[11];

    _bcopy(arg1, buffer, 11);
    buffer[10] = 0x50;
    if (GbText_IsValid(buffer) != 0) {
        GbText_DecodeTrainerName10((void *)arg0, buffer);
    } else {
        HAL_Strcpy((s8 *)arg0, (s8 *)arg2);
    }
}

extern void GbMon_UnpackGen1Party(u8 *, u8 *);
extern void Pokemon_SanitizeImported(void *, s32, s32);
extern void GbSave_ImportName(u8 *arg0, const u8 *arg1, const u8 *arg2);
void GbSave_ReadGen1PartyPokemon(u8 *out, s32 port, s32 slot) {
    u8 *save;
    u8 *party;
    u8 *row;
    save = GB_SAVE(port);
    party = save + 2476;
    GbMon_UnpackGen1Party(out, save + 2484 + slot * 44);
    Pokemon_SanitizeImported(out, port, 1);
    row = ((GbSaveBoxName *)party)[slot];
    bcopy(row + 272, out + 76, 11);
    row = Species_GetName(out[0]);
    GbSave_ImportName(out + 52, (((GbSaveBoxName *)party)[slot]) + 338, row);
    GbSave_ImportName(out + 64, (((GbSaveBoxName *)party)[slot]) + 272, gGbSavePorts[port].trainer_name);
    out[30] = 0;
    if (out[0] == 25 && gGbSavePorts[port].version == 4 && *(u16 *)(out + 6) == gGbSavePorts[port].trainer_id &&
        HAL_Strcmp((const s8 *)(out + 64), (const s8 *)gGbSavePorts[port].trainer_name) == 0) {
        out[30] |= 2;
    }
}

extern void GbMon_UnpackGen2Party(u8 *, u8 *);
void GbSave_ReadGsPartyPokemon(u8 *out, s32 port, s32 slot) {
    u8 *save;
    u8 *party;
    u8 *row;
    save = GB_SAVE(port);
    party = save + 2186;
    GbMon_UnpackGen2Party(out, save + 2194 + slot * 48);
    Pokemon_SanitizeImported(out, port, 1);
    row = ((GbSaveBoxName *)party)[slot];
    bcopy(row + 296, out + 76, 11);
    row = Species_GetName(out[0]);
    GbSave_ImportName(out + 52, (((GbSaveBoxName *)party)[slot]) + 362, row);
    GbSave_ImportName(out + 64, (((GbSaveBoxName *)party)[slot]) + 296, gGbSavePorts[port].trainer_name);
    out[30] = 0;
    if (*(party + slot + 1) == 0xFD) {
        out[30] |= 1;
    } else {
        out[30] &= ~1;
    }
}

void GbSave_ReadCrystalPartyPokemon(u8 *out, s32 port, s32 slot) {
    u8 *save;
    u8 *party;
    u8 *row;
    save = GB_SAVE(port);
    party = save + 2149;
    GbMon_UnpackGen2Party(out, save + 2157 + slot * 48);
    Pokemon_SanitizeImported(out, port, 1);
    row = ((GbSaveBoxName *)party)[slot];
    bcopy(row + 296, out + 76, 11);
    row = Species_GetName(out[0]);
    GbSave_ImportName(out + 52, (((GbSaveBoxName *)party)[slot]) + 362, row);
    GbSave_ImportName(out + 64, (((GbSaveBoxName *)party)[slot]) + 296, gGbSavePorts[port].trainer_name);
    out[30] = 0;
    if (*(party + slot + 1) == 0xFD) {
        out[30] |= 1;
    } else {
        out[30] &= ~1;
    }
}

extern void GbSave_ReadGen1PartyPokemon(u8 *, s32, s32);
extern void GbSave_ReadGsPartyPokemon(u8 *, s32, s32);
extern void GbSave_ReadCrystalPartyPokemon(u8 *, s32, s32);
void GbSave_ReadPartyPokemon(u8 *arg0, s32 arg1, s32 arg2) {
    switch (func_8005D92C(arg1)) {
        case 1: case 2: case 3: case 4:
            GbSave_ReadGen1PartyPokemon(arg0, arg1, arg2);
            return;
        case 5: case 6:
            GbSave_ReadGsPartyPokemon(arg0, arg1, arg2);
            return;
        case 7:
            GbSave_ReadCrystalPartyPokemon(arg0, arg1, arg2);
            return;
    }
}

extern void GbMon_PackGen1Party(u8 *, u8 *);
extern u8 *GbText_EncodeTrainerName(u8 *, s8 *);
void GbSave_WriteGen1PartyPokemon(u8 *mon, s32 port, s32 slot) {
    u8 *base = GB_SAVE(port);
    GbSaveGen1PartyView *party;

    party = (GbSaveGen1PartyView *)(base + 2476);
    GbMon_PackGen1Party(party->pokemon[slot], mon);
    bcopy(mon + 76, party->trainer_names[slot], 11);
    GbText_EncodeTrainerName(party->nicknames[slot], (s8 *)(mon + 52));
    party->species[slot] = party->pokemon[slot][0];
}

extern void GbData_WriteGen2PartyMon(u8 *, u8 *);
extern u8 *GbText_EncodeName(void *, void *);
void GbSave_WriteGsPartyPokemon(u8 *arg0, s32 arg1, s32 arg2) {
    u8 *base; // PORT: pointers (were 32-bit)
    u8 *record;
    base = GB_SAVE(arg1);
    record = base + 0x88A;
    GbData_WriteGen2PartyMon((u8 *)base + arg2 * 48 + 0x892, arg0);
    _bcopy(arg0 + 0x4C, (u8 *)record + arg2 * 11 + 0x128, 11);
    GbText_EncodeName((u8 *)record + arg2 * 11 + 0x16A, arg0 + 0x34);
    if ((arg0[0x1E] & 1) != 0) *(u8 *)(record + arg2 + 1) = 0xFD;
    else *(u8 *)(record + arg2 + 1) = arg0[0];
}

extern u8 *GbText_EncodeName(void *, void *);
extern void GbData_WriteGen2PartyMon(u8 *arg0, u8 *arg1);
void GbSave_WriteCrystalPartyPokemon(u8 *arg0, s32 arg1, s32 arg2) {
    u8 *base; // PORT: pointers (were 32-bit)
    u8 *record;
    base = GB_SAVE(arg1);
    record = base + 0x865;
    GbData_WriteGen2PartyMon((u8 *)base + arg2 * 0x30 + 0x86D, arg0);
    _bcopy(arg0 + 0x4C, (u8 *)record + arg2 * 0xB + 0x128, 0xB);
    GbText_EncodeName((u8 *)record + arg2 * 0xB + 0x16A, arg0 + 0x34);
    if ((arg0[0x1E] & 1) != 0) *(u8 *)(record + arg2 + 1) = 0xFD;
    else *(u8 *)(record + arg2 + 1) = arg0[0];
}

extern u8 func_8005D92C(s32 index);

void GbSave_WritePartyPokemon(u8 *arg0, s32 arg1, s32 arg2) {
    switch (func_8005D92C(arg1)) {
        case 1:
        case 2:
        case 3:
        case 4:
            GbSave_WriteGen1PartyPokemon(arg0, arg1, arg2);
            break;
        case 5:
        case 6:
            GbSave_WriteGsPartyPokemon(arg0, arg1, arg2);
            break;
        case 7:
            GbSave_WriteCrystalPartyPokemon(arg0, arg1, arg2);
            break;
    }
}

extern void GbMon_UnpackGen1Box(u8 *, u8 *);
extern void Pokemon_SanitizeImported(void *, s32, s32);
extern void GbSave_ImportName(u8 *arg0, const u8 *arg1, const u8 *arg2);
void GbSave_ReadGen1BoxPokemon(u8 *mon, s32 port, s32 box, s32 slot) {
    GbSaveGen1BoxView *base = (GbSaveGen1BoxView *)GbSave_GetGen1BoxBuffer(port, box);

    if (base != 0) {
        GbMon_UnpackGen1Box(mon, base->pokemon[slot]);
        Pokemon_SanitizeImported(mon, port, 2);
        bcopy(base->trainer_names[slot], mon + 76, 11);
        GbSave_ImportName(mon + 52, base->nicknames[slot], (u8 *)Species_GetName(mon[0]));
        GbSave_ImportName(mon + 64, base->trainer_names[slot], gGbSavePorts[port].trainer_name);
        mon[30] = 0;
        if (mon[0] == 25 && gGbSavePorts[port].version == 4 &&
            *(u16 *)(mon + 6) == gGbSavePorts[port].trainer_id &&
            HAL_Strcmp((s8 *)(mon + 64), (s8 *)(gGbSavePorts[port].trainer_name)) == 0) {
            mon[30] |= 2;
        }
    }
}

extern void GbMon_UnpackGen2Box(u8 *, u8 *);
extern void Pokemon_SanitizeImported(void *, s32, s32);
extern u8 * GbSave_GetGen2BoxBuffer(s32 index, s32 box);
extern void GbSave_ImportName(u8 *arg0, const u8 *arg1, const u8 *arg2);
void GbSave_ReadGen2BoxPokemon(u8 *mon, s32 port, s32 box, s32 slot) {
    GbSaveGen2BoxView *base = (GbSaveGen2BoxView *)GbSave_GetGen2BoxBuffer(port, box);

    if (base != 0) {
        GbMon_UnpackGen2Box(mon, base->pokemon[slot]);
        Pokemon_SanitizeImported(mon, port, 0);
        bcopy(base->trainer_names[slot], mon + 76, 11);
        GbSave_ImportName(mon + 52, base->nicknames[slot], (u8 *)Species_GetName(mon[0]));
        GbSave_ImportName(mon + 64, base->trainer_names[slot], gGbSavePorts[port].trainer_name);
        mon[30] = 0;
        if (base->species[slot] == 0xFD) {
            mon[30] |= 1;
        } else {
            mon[30] &= ~1;
        }
    }
}

s32 GbSave_IsGen1Cartridge(s32);
extern void GbSave_ReadGen1BoxPokemon(u8 *, s32, s32, s32);
extern void GbSave_ReadGen2BoxPokemon(u8 *, s32, s32, s32);
void GbSave_ReadBoxPokemon(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (GbSave_IsGen1Cartridge(arg1) != 0) {
        GbSave_ReadGen1BoxPokemon(arg0, arg1, arg2, arg3);
        return;
    }
    GbSave_ReadGen2BoxPokemon(arg0, arg1, arg2, arg3);
}

extern u8 * GbText_EncodeName(void *, void *);
extern void GbMon_PackGen1Box(u8 *, u8 *);
void GbSave_WriteGen1BoxPokemon(u8 *mon, s32 port, s32 box, s32 slot) {
    GbSaveGen1BoxView *base = (GbSaveGen1BoxView *)GbSave_GetGen1BoxBuffer(port, box);

    if (base != 0) {
        GbMon_PackGen1Box(base->pokemon[slot], mon);
        bcopy(mon + 76, base->trainer_names[slot], 11);
        GbText_EncodeName(base->nicknames[slot], mon + 52);
        base->species[slot] = base->pokemon[slot][0];
    }
}

extern void GbMon_PackGen1Box(u8 *, u8 *);
extern void GbMon_PackGen2Box(u8 *, u8 *);
extern u8 * GbSave_GetGen2BoxBuffer(s32 index, s32 box);
extern u8 * GbText_EncodeName(void *, void *);
void GbSave_WriteGen2BoxPokemon(u8 *mon, s32 port, s32 box, s32 slot) {
    GbSaveGen2BoxView *base;

    base = (GbSaveGen2BoxView *)GbSave_GetGen2BoxBuffer(port, box);
    if (base != 0) {
        GbMon_PackGen2Box(base->pokemon[slot], mon);
        GbText_EncodeName(base->nicknames[slot], mon + 52);
        bcopy(mon + 76, base->trainer_names[slot], 11);
        if (mon[30] & 1) {
            base->species[slot] = 0xFD;
        } else {
            base->species[slot] = mon[0];
        }
    }
}

s32 GbSave_IsGen1Cartridge(s32);
extern void GbSave_WriteGen1BoxPokemon(u8 *, s32, s32, s32);
extern void GbSave_WriteGen2BoxPokemon(u8 *, s32, s32, s32);
void GbSave_WriteBoxPokemon(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (GbSave_IsGen1Cartridge(arg1) != 0) {
        GbSave_WriteGen1BoxPokemon(arg0, arg1, arg2, arg3);
        return;
    }
    GbSave_WriteGen2BoxPokemon(arg0, arg1, arg2, arg3);
}

extern s32 GbSave_GetRecordCapacity(s32);
s32 GbSave_GetGen1BoxCount(s32 index, s32 box) {
    u8 *data;
    s32 limit;
    s32 count;

    data = GbSave_GetGen1BoxBuffer(index, box);
    if (data != 0) {
        limit = GbSave_GetRecordCapacity(33);
        count = data[0];
        if (count <= limit) {
            return count;
        }
    }
    return 0;
}

u8 *GbSave_GetGen2BoxBuffer(s32, s32);

u8 GbSave_GetGen2BoxCount(s32 index, s32 box) {
    u8 *temp_v0;
    u8 var_v1;

    temp_v0 = GbSave_GetGen2BoxBuffer(index, box);
    if (temp_v0 != NULL) {
        var_v1 = *temp_v0;
    } else {
        var_v1 = 0;
    }
    return var_v1;
}

extern s32 GbSave_IsGen1Cartridge(s32 arg0);
s32 GbSave_GetBoxCount(s32 index, s32 box) {
    if (GbSave_IsGen1Cartridge(index) != 0) {
        return GbSave_GetGen1BoxCount(index, box);
    }
    return GbSave_GetGen2BoxCount(index, box);
}

typedef struct S1_GbSaveBoxEntry S1_GbSaveBoxEntry;
struct S1_GbSaveBoxEntry {
      u8 count;
      u8 speciesIndices[1];
      char unk002[0x12];
};
void GbSave_SetGen1BoxCount(s32 arg0, s32 arg1, s32 arg2) {
    S1_GbSaveBoxEntry* temp_v0 = (S1_GbSaveBoxEntry *)GbSave_GetGen1BoxBuffer(arg0, arg1);

    if (temp_v0 != NULL) {
        temp_v0->count = arg2;
        temp_v0->speciesIndices[arg2] = 0xFF;
    }
}

void GbSave_SetGen2BoxCount(s32 arg0, s32 arg1, s32 arg2) {
    S1_GbSaveBoxEntry* temp_v0 = (S1_GbSaveBoxEntry *)GbSave_GetGen2BoxBuffer(arg0, arg1);

    if (temp_v0 != NULL) {
        temp_v0->count = arg2;
        temp_v0->speciesIndices[arg2] = 0xFF;
    }
}

void GbSave_SetBoxCount(s32 arg0, s32 arg1, s32 arg2) {
    if (GbSave_IsGen1Cartridge(arg0) != 0) {
        GbSave_SetGen1BoxCount(arg0, arg1, arg2);
        return;
    }
    GbSave_SetGen2BoxCount(arg0, arg1, arg2);
}

extern s32 GbSave_GetRecordCount(s32, s32, s32);
void GbSave_GetGen1ItemPair(u8 *arg0, s32 arg1, s32 arg2) {
    typedef struct {u8 first; u8 second;} Pair;
    u8 *base = GB_SAVE(arg1);
    if (arg2 >= 0) {
        if (GbSave_GetRecordCount(0x22, arg1, 0) >= arg2) {
            *(Pair *)arg0 = ((Pair *)(base + 0x267))[arg2];
        }
    }
}

extern s32 GbSave_GetRecordCount(s32 arg0, s32 arg1, s32 arg2);
void GbSave_GetGsItemPair(u8 *arg0, s32 arg1, s32 arg2) {
    u8 *base = GB_SAVE(arg1);
    base += 9;
    if (arg2 >= 0) {
        if (GbSave_GetRecordCount(0x22, arg1, 0) >= arg2) {
            typedef struct {u8 a; u8 b;} Pair; *(Pair *)arg0 = ((Pair *)(base + 0x476))[arg2];
        }
    }
}

extern s32 GbSave_GetRecordCount(s32 arg0, s32 arg1, s32 arg2);
void GbSave_GetCrystalItemPair(u8 *arg0, s32 arg1, s32 arg2) {
    u8 *base = GB_SAVE(arg1);
    base += 9;
    if (arg2 >= 0) {
        if (GbSave_GetRecordCount(0x22, arg1, 0) >= arg2) {
            typedef struct {u8 a; u8 b;} Pair; *(Pair *)arg0 = ((Pair *)(base + 0x477))[arg2];
        }
    }
}

extern u8 func_8005D92C(s32 index);
// PORT: GbSave_GetGen1ItemPair is declared in 585D0.h
// PORT: GbSave_GetGsItemPair is declared in 585D0.h
// PORT: GbSave_GetCrystalItemPair is declared in 585D0.h
void GbSave_ReadPcItemEntry(u8 *arg0, s32 arg1, s32 arg2) {
    switch (func_8005D92C(arg1)) {
    case 1:
    case 2:
    case 3:
    case 4:
        GbSave_GetGen1ItemPair(arg0, arg1, arg2);
        break;
    case 5:
    case 6:
        GbSave_GetGsItemPair(arg0, arg1, arg2);
        break;
    case 7:
        GbSave_GetCrystalItemPair(arg0, arg1, arg2);
        break;
    }
}

void GbSave_SetGen1ItemPair(u8 *source, s32 port, s32 entry) {
    typedef struct { u8 first; u8 second; } Pair;
    u8 *base = GB_SAVE(port);
    if ((entry >= 0) && (entry < 50)) {
        ((Pair *)(base + 0x267))[entry] = *(Pair *)source;
    }
}

void GbSave_SetGsItemPair(u8 *arg0, s32 arg1, s32 arg2)
{
    typedef struct { u8 first; u8 second; } Pair;
    u8 *temp_v0; // PORT: a pointer (was 32-bit)
    temp_v0 = GB_SAVE(arg1) + 9;
    if ((arg2 >= 0) && (arg2 < 50)) {
        ((Pair *)(temp_v0 + 0x476))[arg2] = *(Pair *)arg0;
    }
}

void GbSave_SetCrystalItemPair(u8 *arg0, s32 arg1, s32 arg2)
{
    typedef struct { u8 first; u8 second; } Pair;
    u8 *temp_v0; // PORT: a pointer (was 32-bit)
    temp_v0 = GB_SAVE(arg1) + 9;
    if ((arg2 >= 0) && (arg2 < 50)) {
        ((Pair *)(temp_v0 + 0x477))[arg2] = *(Pair *)arg0;
    }
}

// PORT: GbSave_SetGen1ItemPair is declared in 585D0.h
// PORT: GbSave_SetGsItemPair is declared in 585D0.h
// PORT: GbSave_SetCrystalItemPair is declared in 585D0.h
void GbSave_SetItemPair(u8 *arg0, s32 arg1, s32 arg2) {
    switch (func_8005D92C(arg1)) {
        case 1:
        case 2:
        case 3:
        case 4:
            GbSave_SetGen1ItemPair(arg0, arg1, arg2);
            break;
        case 5:
        case 6:
            GbSave_SetGsItemPair(arg0, arg1, arg2);
            break;
        case 7:
            GbSave_SetCrystalItemPair(arg0, arg1, arg2);
            break;
    }
}

extern s32 GbSave_GetRecordCapacity(s32 selector);
// Clamp item/key-item/ball pocket counts and item/ball quantities.
void GbSave_ClampInventoryPacket(u8 *data) {
    s32 i;

    {
        s32 limit;

        limit = GbSave_GetRecordCapacity(43);
        if (limit < data[57]) {
            data[57] = limit;
        }
    }
    for (i = 0; i < data[57]; i++) {
        if (data[59 + i * 2] >= 100) {
            data[59 + i * 2] = 99;
        }
    }
    i = 0;
    {
        s32 limit;

        limit = GbSave_GetRecordCapacity(44);
        if (limit < data[99]) {
            data[99] = limit;
        }
    }
    {
        s32 limit;

        limit = GbSave_GetRecordCapacity(45);
        if (limit < data[126]) {
            data[126] = limit;
        }
    }
    {
        u8 *entry = data;

        for (; i < data[126]; i++, entry += 2) {
            if (entry[128] >= 100) {
                entry[128] = 99;
            }
        }
    }
}

void GbSave_ReadGen1Inventory(u8 *arg0, s32 arg1) {
    u8 *v0 = GB_SAVE(arg1);
    _bzero(arg0, 0x98);
    _bcopy(v0 + 0x49, arg0 + 0x39, 0x2A);
}

void GbSave_ReadGsInventory(u8 *arg0, s32 arg1) {
    u8 *v0 = GB_SAVE(arg1);
    _bcopy(v0 + 0x3E6, arg0, 0x98);
}

void GbSave_ReadCrystalInventory(u8 *arg0, s32 arg1) {
    u8 *v0 = GB_SAVE(arg1);
    _bcopy(v0 + 0x3E7, arg0, 0x98);
}

void GbSave_ReadInventoryPacket(u8 *arg0, s32 arg1) {
    switch (func_8005D92C(arg1)) {
        case 1:
        case 2:
        case 3:
        case 4:
            GbSave_ReadGen1Inventory(arg0, arg1);
            break;
        case 5:
        case 6:
            GbSave_ReadGsInventory(arg0, arg1);
            break;
        case 7:
            GbSave_ReadCrystalInventory(arg0, arg1);
            break;
    }
    GbSave_ClampInventoryPacket(arg0);
}

void GbSave_WriteGen1Inventory(u8 *arg0, s32 arg1) {
    u8 *v0 = GB_SAVE(arg1);
    _bcopy(arg0 + 0x39, v0 + 0x49, 0x2A);
}

void GbSave_WriteGsInventory(u8 *arg0, s32 arg1) {
    u8 *v0 = GB_SAVE(arg1);
    _bcopy(arg0, v0 + 0x3E6, 0x98);
}

void GbSave_WriteCrystalInventory(u8 *arg0, s32 arg1) {
    u8 *v0 = GB_SAVE(arg1);
    _bcopy(arg0, v0 + 0x3E7, 0x98);
}

extern u8 func_8005D92C(s32 index);

void GbSave_WriteInventoryPacket(u8 *arg0, s32 arg1) {
    u8 temp_v0;
    GbSave_ClampInventoryPacket(arg0);
    temp_v0 = func_8005D92C(arg1);
    switch (temp_v0) {
    case 1:
    case 2:
    case 3:
    case 4:
        GbSave_WriteGen1Inventory(arg0, arg1);
        return;
    case 5:
    case 6:
        GbSave_WriteGsInventory(arg0, arg1);
        return;
    case 7:
        GbSave_WriteCrystalInventory(arg0, arg1);
        return;
    }
}

void GbSave_ReadMailboxMail(u8 *dest, s32 port, s32 entry) {
    GbSaveBoxName name;
    u8 *mail = GB_MAIL(port);


    bcopy((((u8 (*)[47])mail)[entry]) + 1069, name, 8);
    name[7] = 0x50;
    if (GbText_IsValid(name) == 0) {
        GbText_EncodeName(name, gGbSavePorts[port].trainer_name);
        bcopy(name, (((u8 (*)[47])mail)[entry]) + 1069, 11);
    }
    GbMail_ImportRecord(dest, (((u8 (*)[47])mail)[entry]) + 1036);
}

extern void GbMail_ExportRecord(u8 *, u8 *);
void GbSave_WriteMailboxMail(u8 *arg0, s32 arg1, s32 arg2) {
    s32 offset = arg2 * 47;
    u8 *v0 = GB_MAIL(arg1);
    GbMail_ExportRecord(v0 + offset + 0x40C, arg0);
}

void GbSave_ReadPartyMail(u8 *dest, s32 port, s32 entry) {
    GbSaveBoxName name;
    u8 *mail = GB_MAIL(port);


    bcopy((((u8 (*)[47])mail)[entry]) + 315, name, 8);
    name[7] = 0x50;
    if (GbText_IsValid(name) == 0) {
        GbText_EncodeName(name, gGbSavePorts[port].trainer_name);
        bcopy(name, (((u8 (*)[47])mail)[entry]) + 315, 11);
    }
    GbMail_ImportRecord(dest, (((u8 (*)[47])mail)[entry]) + 282);
}

void GbSave_WritePartyMail(u8 *arg0, s32 arg1, s32 arg2) {
    s32 offset = arg2 * 47;
    u8 *v0 = GB_MAIL(arg1);
    GbMail_ExportRecord(v0 + offset + 0x11A, arg0);
}

s32 GbSave_IsRecordTypeAvailable(u8 port, u8 selector) {
    switch (selector) {
    case 33:
        if ((gGbSavePorts[port].flags & 4) == 0) {
            return 0;
        }
    case 32:
    case 34:
    case 35:
    case 42:
    case 43:
    case 44:
    case 45:
        if (gGbSavePorts[port].flags & 1) {
            break;
        }
        return 0;
    case 36:
    case 37:
        if (gGbSavePorts[port].flags & 2) {
            break;
        }
        return 0;
    case 38:
    case 39:
        if (gGbSavePorts[port].flags & 0x10) {
            break;
        }
        return 0;
    case 40:
        if (gGbSavePorts[port].flags & 8) {
            break;
        }
        return 0;
    }
    return 1;
}

s32 GbSave_GetRecordCapacity(s32 selector) {
    s32 result = 0;
    switch (selector) {
    case 32:
        result = 6;
        break;
    case 33:
        result = 20;
        break;
    case 34:
        result = 50;
        break;
    case 35:
        result = 1;
        break;
    case 36:
        result = 10;
        break;
    case 37:
        result = 6;
        break;
    case 38:
        result = 5;
        break;
    case 39:
        result = 3;
        break;
    case 40:
        result = 1;
        break;
    case 42:
        result = 57;
        break;
    case 43:
        result = 20;
        break;
    case 44:
        result = 25;
        break;
    case 45:
        result = 12;
        break;
    }
    return result;
}

s32 GbSave_GetRecordListCount(s32 arg0, s32 arg1) {
    s32 result = 0;
    switch ((s32)arg1) {
    case 0x21:
        if (GbSave_IsGen1Cartridge(arg0) != 0) {
            result = 0xC;
        } else {
            result = 0xE;
        }
        break;
    case 0x20:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
        result = 1;
        break;
    }
    return result;
}

s32 GbSave_GetRecordSize(s32 selector) {
    s32 result = 0;
    switch (selector) {
    case 32:
        result = 88;
        break;
    case 33:
        result = 88;
        break;
    case 34:
        result = 2;
        break;
    case 35:
        result = 152;
        break;
    case 36:
        result = 118;
        break;
    case 37:
        result = 118;
        break;
    case 38:
        result = 68;
        break;
    case 39:
        result = 1168;
        break;
    case 40:
        result = 544; // PORT: Fragment7ProfileRecord (the US ROM's 437 is a leftover)
        break;
    }
    return result;
}

extern s32 GbSave_GetBoxCount(s32, s32);
extern s32 GbSave_GetRecordCapacity(s32);
s32 GbSave_GetGen1RecordCount(s32 arg0, s32 arg1, s32 arg2) {
    s32 result = 0;
    u8 *record = GB_SAVE(arg1);
    s32 ret;

    switch (arg0) {
    case 0x20:
        result = *(u8 *)(record + 0x9AC);
        break;
    case 0x21:
        result = GbSave_GetBoxCount(arg1, arg2);
        break;
    case 0x22:
        result = *(u8 *)(record + 0x266);
        break;
    case 0x23:
        result = 1;
        break;
    case 0x2B:
        result = *(u8 *)(record + 0x49);
        break;
    }

    if (result < GbSave_GetRecordCapacity(arg0)) {
        ret = result;
    } else {
        ret = GbSave_GetRecordCapacity(arg0);
    }
    return ret;
}

extern s32 GbSave_GetBoxCount(s32 index, s32 box);
extern s32 GbSave_GetRecordCapacity(s32 selector);
s32 GbSave_GetGsRecordCount(s32 selector, s32 port, s32 box) {
    s32 result = 0;
    GbSavePortView *record = &gGbSavePorts[port];
    u8 *data = record->save_data;
    u8 *mail = record->unk_68;
    s32 ret;

    switch (selector) {
    case 32:
        result = data[2186];
        break;
    case 33:
        result = GbSave_GetBoxCount(port, box);
        break;
    case 34:
        result = data[1150];
        break;
    case 35:
        result = 1;
        break;
    case 36:
        result = mail[1035];
        if (result >= 11) {
            result = 0;
        }
        break;
    case 37:
        result = 6;
        break;
    case 42:
        result = 57;
        break;
    case 43:
        result = data[1055];
        break;
    case 44:
        result = data[1097];
        break;
    case 45:
        result = data[1124];
        break;
    }
    if (result < GbSave_GetRecordCapacity(selector)) {
        ret = result;
    } else {
        ret = GbSave_GetRecordCapacity(selector);
    }
    return ret;
}

extern s32 GbSave_GetBoxCount(s32 index, s32 box);
extern s32 GbSave_GetRecordCapacity(s32 selector);
s32 GbSave_GetCrystalRecordCount(s32 selector, s32 port, s32 box) {
    s32 result = 0;
    GbSavePortView *record = &gGbSavePorts[port];
    u8 *data = record->save_data;
    u8 *mail = record->unk_68;
    s32 ret;

    switch (selector) {
    case 32:
        result = data[2149];
        break;
    case 33:
        result = GbSave_GetBoxCount(port, box);
        break;
    case 34:
        result = data[1151];
        break;
    case 35:
        result = 1;
        break;
    case 36:
        result = mail[1035];
        if (result >= 11) {
            result = 0;
        }
        break;
    case 37:
        result = 6;
        break;
    case 38:
        result = gGbSaveDldBuffers[port][1];
        break;
    case 39:
        result = gGbSaveDldBuffers[port][0];
        break;
    case 40:
        result = D_80128744[port];
        break;
    case 42:
        result = 57;
        break;
    case 43:
        result = data[1056];
        break;
    case 44:
        result = data[1098];
        break;
    case 45:
        result = data[1125];
        break;
    }
    if (result < GbSave_GetRecordCapacity(selector)) {
        ret = result;
    } else {
        ret = GbSave_GetRecordCapacity(selector);
    }
    return ret;
}

extern s32 GbSave_IsRecordTypeAvailable(u8, u8);
extern u8 func_8005D92C(s32 index);
extern s32 GbSave_GetGen1RecordCount(s32, s32, s32);
extern s32 GbSave_GetGsRecordCount(s32, s32, s32);
extern s32 GbSave_GetCrystalRecordCount(s32, s32, s32);
s32 GbSave_GetRecordCount(s32 arg0, s32 arg1, s32 arg2) {
    s32 result = 0;
    if (GbSave_IsRecordTypeAvailable(arg1, arg0) == 0) {
        return 0;
    }
    switch (func_8005D92C(arg1)) {
        case 1: case 2: case 3: case 4:
            result = GbSave_GetGen1RecordCount(arg0, arg1, arg2);
            break;
        case 5: case 6:
            result = GbSave_GetGsRecordCount(arg0, arg1, arg2);
            break;
        case 7:
            result = GbSave_GetCrystalRecordCount(arg0, arg1, arg2);
            break;
    }
    return result;
}

extern s32 GbSave_GetRecordCount(s32, s32, s32);
void GbSave_TruncateGen1RecordCount(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    u8 *record = GB_SAVE(arg1);
    if (arg3 < GbSave_GetRecordCount(arg0, arg1, arg2)) {
        switch (arg0) {
        case 0x20:
            *(u8 *)(record + 0x9AC) = arg3;
            *(u8 *)(record + arg3 + 0x9AD) = 0xFF;
            break;
        case 0x21:
            GbSave_SetBoxCount(arg1, arg2, arg3);
            break;
        case 0x22:
            *(u8 *)(record + 0x266) = arg3;
            *(u8 *)(record + arg3 * 2 + 0x267) = 0xFF;
            break;
        case 0x23:
            break;
        }
    }
}

extern s32 GbSave_GetRecordCount(s32, s32, s32);
void GbSave_TruncateGsRecordCount(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    u8 *base = gGbSavePorts[arg1].save_data;
    u8 *data = gGbSavePorts[arg1].unk_68;
    if (arg3 < GbSave_GetRecordCount(arg0, arg1, arg2)) {
        switch (arg0) {
        case 0x20:
            *(u8 *)(base + 0x88A) = arg3;
            *(u8 *)(base + arg3 + 0x88B) = 0xFF;
            break;
        case 0x21:
            GbSave_SetBoxCount(arg1, arg2, arg3);
            break;
        case 0x22:
            *(u8 *)(base + 0x47E) = arg3;
            *(u8 *)(base + arg3 * 2 + 0x47F) = 0xFF;
            *(u8 *)(base + arg3 * 2 + 0x480) = 1;
            break;
        case 0x24:
            *(u8 *)(data + 0x40B) = arg3;
            break;
        }
    }
}

extern s32 GbSave_GetRecordCount(s32 arg0, s32 arg1, s32 arg2);
void GbSave_TruncateCrystalRecordCount(s32 selector, s32 port, s32 box, s32 count) {
    u8 *data = gGbSavePorts[port].save_data;
    u8 *mail = gGbSavePorts[port].unk_68;

    if (count < GbSave_GetRecordCount(selector, port, box)) {
        switch (selector) {
        case 32:
            data[2149] = count;
            data[2150 + count] = 0xFF;
            break;
        case 33:
            GbSave_SetBoxCount(port, box, count);
            break;
        case 34:
            data[1151] = count;
            data[1152 + count * 2] = 0xFF;
            data[1153 + count * 2] = 1;
            break;
        case 35:
        case 37:
            break;
        case 36:
            mail[1035] = count;
            break;
        case 38:
            gGbSaveDldBuffers[port][1] = count;
            break;
        case 39:
            gGbSaveDldBuffers[port][0] = count;
            break;
        case 40:
            D_80128744[port] = count;
            break;
        }
        if (selector >= 38 && selector <= 40) {
            GbSave_MobileFlush(port);
        }
    }
}

extern u8 func_8005D92C(s32 index);

extern void GbSave_TruncateGen1RecordCount(s32, s32, s32, s32);
extern void GbSave_TruncateGsRecordCount(s32, s32, s32, s32);
extern void GbSave_TruncateCrystalRecordCount(s32, s32, s32, s32);
void GbSave_TruncateRecordCount(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    switch (func_8005D92C(arg1)) {
    case 1:
    case 2:
    case 3:
    case 4:
        GbSave_TruncateGen1RecordCount(arg0, arg1, arg2, arg3);
        break;
    case 5:
    case 6:
        GbSave_TruncateGsRecordCount(arg0, arg1, arg2, arg3);
        break;
    case 7:
        GbSave_TruncateCrystalRecordCount(arg0, arg1, arg2, arg3);
        break;
    }
}

extern s32 GbSave_GetRecordCapacity(s32);
extern s32 GbSave_GetGen1RecordCount(s32 arg0, s32 arg1, s32 arg2);
void GbSave_IncrementGen1RecordCount(s32 arg0, s32 arg1, s32 arg2)
{
    u8 *data;
    s32 count;

    data = GB_SAVE(arg1);
    count = GbSave_GetGen1RecordCount(arg0, arg1, arg2);
    if (count < GbSave_GetRecordCapacity(arg0)) {
        count++;
        switch (arg0) {
            case 0x20:
                data[0x9AC] = count;
                data[count + 0x9AD] = 0xFF;
                break;
            case 0x21:
                GbSave_SetBoxCount(arg1, arg2, count);
                break;
            case 0x22:
                data[0x266] = count;
                data[count * 2 + 0x267] = 0xFF;
                break;
            case 0x23:
                break;
        }
    }
}

extern s32 GbSave_GetRecordCapacity(s32);
extern s32 GbSave_GetGsRecordCount(s32, s32, s32);
void GbSave_IncrementGsRecordCount(s32 arg0, s32 arg1, s32 arg2) {
    u8 *base = gGbSavePorts[arg1].save_data;
    u8 *data = gGbSavePorts[arg1].unk_68;
    s32 result = GbSave_GetGsRecordCount(arg0, arg1, arg2);
    if (result < GbSave_GetRecordCapacity(arg0)) {
        result++;
        switch (arg0) {
        case 0x20:
            *(u8 *)(base + 0x88A) = result;
            *(u8 *)(base + result + 0x88B) = 0xFF;
            break;
        case 0x21:
            GbSave_SetBoxCount(arg1, arg2, result);
            break;
        case 0x22:
            *(u8 *)(base + 0x47E) = result;
            *(u8 *)(base + result * 2 + 0x47F) = 0xFF;
            break;
        case 0x24:
            *(u8 *)(data + 0x40B) = result;
            break;
        }
    }
}

extern s32 GbSave_GetCrystalRecordCount(s32 selector, s32 port, s32 box);
extern s32 GbSave_GetRecordCapacity(s32 selector);
void GbSave_IncrementCrystalRecordCount(s32 selector, s32 port, s32 box) {
    u8 *data = gGbSavePorts[port].save_data;
    u8 *mail = gGbSavePorts[port].unk_68;
    s32 count;

    count = GbSave_GetCrystalRecordCount(selector, port, box);
    if (count < GbSave_GetRecordCapacity(selector)) {
        count++;
        switch (selector) {
        case 32:
            data[2149] = count;
            data[2150 + count] = 0xFF;
            break;
        case 33:
            GbSave_SetBoxCount(port, box, count);
            break;
        case 34:
            data[1151] = count;
            data[1152 + count * 2] = 0xFF;
            break;
        case 35:
        case 37:
            break;
        case 36:
            mail[1035] = count;
            break;
        case 38:
            gGbSaveDldBuffers[port][1] = count;
            break;
        case 39:
            gGbSaveDldBuffers[port][0] = count;
            break;
        case 40:
            D_80128744[port] = count;
            break;
        }
        if (selector >= 38 && selector <= 40) {
            GbSave_MobileFlush(port);
        }
    }
}

extern u8 func_8005D92C(s32 index);

extern void GbSave_IncrementGen1RecordCount(s32, s32, s32);
extern void GbSave_IncrementGsRecordCount(s32, s32, s32);
extern void GbSave_IncrementCrystalRecordCount(s32, s32, s32);
void GbSave_IncrementRecordCount(s32 arg0, s32 arg1, s32 arg2) {
    s32 state = func_8005D92C(arg1);
    switch (state) {
    case 1:
    case 2:
    case 3:
    case 4:
        GbSave_IncrementGen1RecordCount(arg0, arg1, arg2);
        break;
    case 5:
    case 6:
        GbSave_IncrementGsRecordCount(arg0, arg1, arg2);
        break;
    case 7:
            GbSave_IncrementCrystalRecordCount(arg0, arg1, arg2);
        break;
    }
}

extern void GbSave_ReadMailboxMail(u8 *, s32, s32);
extern void GbSave_ReadPartyMail(u8 *, s32, s32);
extern s32 GbSave_GetRecordCount(s32 arg0, s32 arg1, s32 arg2);
s32 GbSave_ReadRecord(s32 selector, s32 port, s32 box, s32 slot, u8 *output) {
    s32 result = 0;

    if (slot < GbSave_GetRecordCount(selector, port, box)) {
        switch (selector) {
        case 32:
            GbSave_ReadPartyPokemon(output, port, slot);
            break;
        case 33:
            GbSave_ReadBoxPokemon(output, port, box, slot);
            break;
        case 34:
            GbSave_ReadPcItemEntry(output, port, slot);
            break;
        case 35:
            GbSave_ReadInventoryPacket(output, port);
            break;
        case 36:
            GbSave_ReadMailboxMail(output, port, slot);
            break;
        case 37:
            GbSave_ReadPartyMail(output, port, slot);
            break;
        case 38:
            if (slot >= 0 && slot < GBSAVE_DLD_RULE_SLOTS) {
                memcpy(output, gGbSaveDldBuffers[port] + GBSAVE_DLD_RULES + slot * 68, 68);
            }
            break;
        case 39:
            if (slot >= 0 && slot < GBSAVE_DLD_TEAM_SLOTS) {
                memcpy(output, gGbSaveDldBuffers[port] + GBSAVE_DLD_TEAMS + slot * 1168, 1168);
            }
            break;
        case 40:
            memcpy(output, gGbSavePorts[port].unk_6C, GBSAVE_PTP_SIZE);
            break;
        }
        result = 1;
    }
    return result;
}

extern s32 GbSave_GetRecordCapacity(s32 selector);
extern s32 GbSave_GetRecordCount(s32 arg0, s32 arg1, s32 arg2);
s32 GbSave_WriteRecord(s32 selector, s32 port, s32 box, s32 slot, u8 *input) {
    s32 result = 0;
    s32 capacity;
    s32 count;

    capacity = GbSave_GetRecordCapacity(selector);
    count = GbSave_GetRecordCount(selector, port, box);
    if (slot < count || (slot == count && slot < capacity)) {
        switch (selector) {
        case 32:
            GbSave_WritePartyPokemon(input, port, slot);
            break;
        case 33:
            GbSave_WriteBoxPokemon(input, port, box, slot);
            break;
        case 34:
            GbSave_SetItemPair(input, port, slot);
            break;
        case 35:
            GbSave_WriteInventoryPacket(input, port);
            break;
        case 36:
            GbSave_WriteMailboxMail(input, port, slot);
            break;
        case 37:
            GbSave_WritePartyMail(input, port, slot);
            break;
        case 38:
            if (slot >= 0 && slot < GBSAVE_DLD_RULE_SLOTS) {
                memcpy(gGbSaveDldBuffers[port] + GBSAVE_DLD_RULES + slot * 68, input, 68);
            }
            break;
        case 39:
            if (slot >= 0 && slot < GBSAVE_DLD_TEAM_SLOTS) {
                memcpy(gGbSaveDldBuffers[port] + GBSAVE_DLD_TEAMS + slot * 1168, input, 1168);
            }
            break;
        case 40:
            memcpy(gGbSavePorts[port].unk_6C, input, GBSAVE_PTP_SIZE);
            break;
        }
        if (slot == count) {
            GbSave_IncrementRecordCount(selector, port, box);
        }
        if (selector >= 38 && selector <= 40) {
            GbSave_MobileFlush(port);
        }
        result = 1;
    }
    return result;
}


s32 GbSave_GetPresentPortMask(void) {
    return D_80128748;
}

extern u8 D_80128575[]; u8 func_8005D8CC(s32 index) { return gGbSavePorts[index].state; }

s32 GbSave_GetPortAvailability(s32 arg0) {
    s32 mask = 1 << arg0;
    if (!(D_8012874C & mask)) {
        return 1;
    }
    if (!(D_8012874D & mask)) {
        return 2;
    }
    return 0;
}

extern u8 D_80128574[]; u8 func_8005D92C(s32 index) { return gGbSavePorts[index].version; }

// PORT: the number of 0x58-byte team entries on the cartridge (type 32 records). The N64 read the byte at
// D_80128570 + 0x48 + index * 0x70; gGbSavePorts is C-owned, so D_801285B8 was never written and this always returned 0.
u8 func_8005D948(s32 index) { return gGbSavePorts[index].unk_48; }

extern s32 GbSave_GetTrainerId(s32 arg0);
s32 GbSave_CacheTrainerInfo(s32 arg0) {
    if ((gGbSavePorts[arg0].flags & 1) == 0) {
        return 0;
    }
    gGbSavePorts[arg0].trainer_id = GbSave_GetTrainerId(arg0);
    GbSave_GetPlayerName(arg0, gGbSavePorts[arg0].trainer_name);
    _bzero(gGbSavePorts[arg0].reserved_5E, 2);
    return 1;
}

// PORT: the 16 bytes at +0x50 (trainer_id, trainer_name, reserved_5E), which are contiguous in the host layout too
void GbSave_GetTrainerIdAndName(s32 arg0, void *arg1) { _bcopy(&gGbSavePorts[arg0].trainer_id, arg1, 16); }

s32 GbSave_GetTrainerId(s32 arg0)
{
    s32 kind;
    if ((gGbSavePorts[arg0].flags & 1) == 0)
    {
        return -1;
    }
    switch (kind = func_8005D92C(arg0))
    {
        case 1:
        case 2:
        case 3:
        case 4:
            return GbData_ReadU16BE(GB_SAVE(arg0) + 0x85);
        case 5:
        case 6:
            return GbData_ReadU16BE(GB_SAVE(arg0) + 9);
        case 7:
            return GbData_ReadU16BE(GB_SAVE(arg0) + 9);
    }
    return kind; // PORT: v0 still holds func_8005D92C's result
}

extern u8 func_8005D92C(s32 index);
extern void GbData_WriteU16BE(u8 *arg0, s32 arg1);

void GbSave_SetTrainerId(s32 arg0, u16 arg1) {
    if ((gGbSavePorts[arg0].flags & 1) != 0) {
        switch (func_8005D92C(arg0)) {
            case 1: case 2: case 3: case 4:
                GbData_WriteU16BE(GB_SAVE(arg0) + 0x85, arg1);
                break;
            case 5: case 6:
                GbData_WriteU16BE(GB_SAVE(arg0) + 0x9, arg1);
                break;
            case 7:
                GbData_WriteU16BE(GB_SAVE(arg0) + 0x9, arg1);
                break;
        }
    }
}

extern u8 func_8005D92C(s32 index);
extern u16 GbData_ReadU16BE(const u8* arg0);

s32 GbSave_GetCurrentBoxNumber(s32 arg0) { s32 result = -1; if ((gGbSavePorts[arg0].flags & 1) != 0) { switch (func_8005D92C(arg0)) { case 1: case 2: case 3: case 4: result = GbData_ReadU16BE(GB_SAVE(arg0) + 0x2CC) >> 8; if ((result & 0x80) != 0) result = (result & 0x7F) + 1; else result = 0; break; case 5: case 6: result = (GB_SAVE(arg0))[0x724] + 1; break; case 7: result = (GB_SAVE(arg0))[0x700] + 1; break; } } return result; }

extern u8 func_8005D92C(s32 index);
extern s8 *GbText_DecodeName(void *arg0, void *arg1);
s8 *GbSave_GetPlayerName(s32 arg0, void *arg1) { // PORT: returns the name buffer (v0) and takes it as a pointer (was s32)
    if ((gGbSavePorts[arg0].flags & 1) == 0) {
        return NULL;
    }
    switch (func_8005D92C(arg0)) {
        // PORT: return GbText_DecodeName's v0 (the buffer), as the MIPS does
        case 1: case 2: case 3: case 4:
            return GbText_DecodeName(arg1, GB_SAVE(arg0) + 0x18);
        case 5: case 6:
            return GbText_DecodeName(arg1, GB_SAVE(arg0) + 0xB);
        case 7:
            return GbText_DecodeName(arg1, GB_SAVE(arg0) + 0xB);
        default:
            return NULL;
    }
}

extern u8 func_8005D92C(s32 index);
extern u8 *GbText_EncodeName(void *, void *);

#ifdef CC_CHECK
#define RETURN_NO_VALUE return 0
#else
#define RETURN_NO_VALUE return
#endif
s32 GbSave_SetPlayerName(s32 arg0, void *arg1) {
    if ((gGbSavePorts[arg0].flags & 1) == 0) {
        return 0;
    }
    switch (func_8005D92C(arg0)) {
        case 1: case 2: case 3: case 4:
            GbText_EncodeName(GB_SAVE(arg0) + 0x18, arg1);
            RETURN_NO_VALUE;
        case 5: case 6:
            GbText_EncodeName(GB_SAVE(arg0) + 0xB, arg1);
            RETURN_NO_VALUE;
        case 7:
            GbText_EncodeName(GB_SAVE(arg0) + 0xB, arg1);
            RETURN_NO_VALUE;
    }
    return 0;
}
#undef RETURN_NO_VALUE

extern u8 D_80128570[]; s32 func_8005DDD4(s32 index) { return (gGbSavePorts[index].flags & 0x100) != 0; }

extern u8 D_80128570[]; s32 func_8005DDF8(s32 index) { return (gGbSavePorts[index].flags & 0x200) != 0; }

extern u8 D_80128570[]; s32 func_8005DE1C(s32 index) { return (gGbSavePorts[index].flags & 0x200000) != 0; }

extern u8 D_80128570[]; s32 func_8005DE44(s32 index) { return (gGbSavePorts[index].flags & 0x400) != 0; }

extern u8 D_80128570[]; s32 func_8005DE68(s32 index) { return (gGbSavePorts[index].flags & 0x1000) != 0; }

extern u8 D_80128570[]; s32 func_8005DE8C(s32 index) { return !((gGbSavePorts[index].flags & 0x2000) != 0); }

extern u8 D_80128570[]; s32 func_8005DEB4(s32 index) { return (gGbSavePorts[index].flags & 0x800) != 0; }

extern u8 D_80128570[]; s32 func_8005DED8(s32 index) { return (gGbSavePorts[index].flags & 0x4000) != 0; }

extern u8 D_80128570[]; s32 func_8005DEFC(s32 index) { return (gGbSavePorts[index].flags & 0x8000) != 0; }

extern u8 D_80128570[]; s32 func_8005DF20(s32 index) { return (gGbSavePorts[index].flags & 0x40000) != 0; }

extern u8 D_80128570[]; s32 func_8005DF48(s32 index) { return (gGbSavePorts[index].flags & 0x80000) != 0; }

extern u8 D_80128570[]; s32 func_8005DF70(s32 index) { return (gGbSavePorts[index].flags & 0x100000) != 0; }

u8 GbSave_GetMysteryGiftItem(s32 i) {
    GbSavePortView *p = &gGbSavePorts[i];
    u8 r = 0;
    if (p->flags & 2)
        r = *(u8 *)(p->unk_68 + 0x5e4);
    return r;
}

extern void GbSave_SetEventFlag(s32, u16);
extern void GbSave_ClearEventFlag(s32, u16);
void GbSave_SetMysteryGiftItem(s32 arg0, u8 arg1)
{
  GbSavePortView *rec = &gGbSavePorts[arg0];
  if (rec->flags & 2)
  {
    *((u8 *) ((rec->unk_68) + 0x5E4)) = arg1;
    if (arg1 == 0)
    {
      GbSave_SetEventFlag(arg0, 0x711);
    }
    else
    {
      GbSave_ClearEventFlag(arg0, 0x711);
    }
  }
}

u8 GbSave_GetMysteryGiftPartnerCount(s32 arg0) {
    GbSavePortView *entry = &gGbSavePorts[arg0];
    if (entry->flags & 2) {
        return *(u8 *)(entry->unk_68 + 0x5E5);
    }
    return 0;
}

void GbSave_SetMysteryGiftPartnerCount(s32 arg0, u8 arg1) { GbSavePortView *entry = &gGbSavePorts[arg0]; if ((entry->flags & 2) != 0) *(u8 *)(entry->unk_68 + 0x5E5) = arg1; }

extern void GbData_WriteU16BE(u8* arg0, s32 arg1);
void GbSave_SetMysteryGiftPartnerId(s32 arg0, u8 arg1, u16 arg2) {
    GbSavePortView *entry = &gGbSavePorts[arg0];
    u8 index = arg1;
    u16 value = arg2;
    if ((entry->flags & 2) != 0 && index < 5) {
        GbData_WriteU16BE(entry->unk_68 + index * 2 + 0x5E6, value);
    }
}

extern u16 GbData_ReadU16BE(const u8 *);
s32 GbSave_IsGiftTrainerUnrecorded(s32 index, u16 value) {
    GbSavePortView *record = &gGbSavePorts[index];
    u8 count;
    s32 result = 0;
    s32 i;

    if ((record->flags & 2) != 0) {
        count = record->unk_68[0x5E5];
        if (count != 0xFF) {
            result = 1;
            for (i = 0; i < count; i++) {
                if (value == GbData_ReadU16BE(record->unk_68 + i * 2 + 0x5E6)) {
                    result = 0;
                    break;
                }
            }
        }
    }
    return result;
}

void GbSave_SetTrainerHouseEntry(u8 arg0, void *arg1) {
    typedef struct { u8 bytes[0x32]; } Copy32;
    GbSavePortView *entry;

    entry = &gGbSavePorts[arg0];
    entry->unk_68[0x5FD] = 1;
    *(Copy32 *)(entry->unk_68 + 0x5FE) = *(Copy32 *)arg1;
}

void GbSave_GetMysteryGiftTimer(u8 arg0, void *arg1) {
    s32 idx = arg0;
    _bcopy(GB_MAIL(idx) + 0x5FA, arg1, 3);
}

void GbSave_SetMysteryGiftTimer(u8 arg0, void *arg1) {
    _bcopy(arg1, GB_MAIL(arg0) + 0x5FA, 3);
}

s32 func_8005E304(s32 arg0, void *arg1) {
    s32 temp_v1;
    GbSavePortView *temp_v0;

    temp_v0 = &gGbSavePorts[arg0];
    temp_v1 = (temp_v0->flags & 1) != 0;
    if (temp_v1 != 0) {
        (*(u8 *)((u8 *)(arg1) + (0))) = (u8) temp_v0->version;
        (*(s8 *)((u8 *)(arg1) + (1))) = (s8) temp_v0->unk_06;
        (*(u16 *)((u8 *)(arg1) + (2))) = (u16) temp_v0->trainer_id;
    }
    return temp_v1;
}

// PORT: the bitmap and the species list are pointers (were s32)
void GbSave_MarkSpeciesInBitmap(u8 *arg0, s32 arg1, u8 *arg2, s32 arg3)
{
    s32 index;

    while (arg1-- > 0) {
        index = (arg3 ? *arg2 : Species_FromInternalIndex(*arg2)) - 1;
        if (index < (arg3 ? 251 : 151)) {
            arg0[index / 8] |= 1 << (index % 8);
        }
        arg2++;
    }
}

void GbSave_BuildGen1SpeciesBitmap(s32 port) {
    u8 *save;
    u8 *boxes;
    u8 *bitmap;
    s32 offset;
    u8 *second_bank;
    boxes = gGbSavePorts[port].unk_64;
    save = GB_SAVE(port);
    second_bank = gGbSavePorts[port].unk_64 + 6752;
    bitmap = gGbSavePorts[port].unk_08;
    _bzero(bitmap, 32);
    GbSave_MarkSpeciesInBitmap(bitmap, save[2476], save + 2477, 0);
    GbSave_MarkSpeciesInBitmap(bitmap, save[2880], save + 2881, 0);
    for (offset = 0; offset != 6732; offset += 1122) {
        GbSave_MarkSpeciesInBitmap(bitmap, boxes[offset], boxes + offset + 1, 0);
        GbSave_MarkSpeciesInBitmap(bitmap, second_bank[offset], second_bank + offset + 1, 0);
    }
}

void GbSave_AddGen2BoxSpeciesToBitmap(u8 arg0, u8 *arg1) {
    u8 *base;
    s32 offset;
    u8 *saved_arg1;
    s32 limit;
    u8 *address1;
    u8 *address2;

    base = gGbSavePorts[arg0].unk_64;
    offset = 0;
    saved_arg1 = arg1;
    limit = 0x1E30;
    address1 = base + 1;
    address2 = base + 0x2001;
    do {
        GbSave_MarkSpeciesInBitmap(saved_arg1, *(u8 *)(base + offset), address1, 1);
        GbSave_MarkSpeciesInBitmap(saved_arg1, *(u8 *)(base + offset + 0x2000), address2, 1);
        offset += 0x450;
        address1 += 0x450;
        address2 += 0x450;
    } while (offset != limit);
}

void GbSave_BuildGsSpeciesBitmap(s32 arg0) {
    u8 *sp1C;
    u8 *sp20;

    sp20 = gGbSavePorts[arg0].save_data;
    sp1C = gGbSavePorts[arg0].unk_08;
    _bzero(sp1C, 0x20);
    GbSave_MarkSpeciesInBitmap(sp1C, *(u8 *)(sp20 + 0x88A), sp20 + 0x88B, 1);
    GbSave_AddGen2BoxSpeciesToBitmap((u8)arg0, sp1C);
}

void GbSave_BuildCrystalSpeciesBitmap(s32 arg0) {
    u8 *sp1C;
    u8 *sp20;

    sp20 = gGbSavePorts[arg0].save_data;
    sp1C = gGbSavePorts[arg0].unk_08;
    _bzero(sp1C, 0x20);
    GbSave_MarkSpeciesInBitmap(sp1C, *(u8 *)(sp20 + 0x865), sp20 + 0x866, 1);
    GbSave_AddGen2BoxSpeciesToBitmap((u8)arg0, sp1C);
}

extern u8 func_8005D92C(s32 index);
void GbSave_BuildSpeciesBitmap(s32 arg0) {
    switch (func_8005D92C(arg0)) {
        case 1: case 2: case 3: case 4:
            GbSave_BuildGen1SpeciesBitmap(arg0);
            break;
        case 5: case 6:
            GbSave_BuildGsSpeciesBitmap(arg0);
            break;
        case 7:
            GbSave_BuildCrystalSpeciesBitmap(arg0);
            break;
    }
}

// Counts how many of three bit arrays have bit (arg1 - 1) set: two inside the buffer at
// gGbSavePorts[arg0].save_data, chosen by the func_8005D92C result, and one in the
// gGbSavePorts[arg0] record at +8. Bits past limit count as 0.
s32 GbSave_GetSpeciesProgressLevel(s32 arg0, s32 arg1) {
    u8 *first;
    u8 *second;
    s32 index;
    u8 limit;

    switch (func_8005D92C(arg0)) {
        case 1:
        case 2:
        case 3:
        case 4:
            first = (u8 *)(GB_SAVE(arg0) + 0x23);
            second = (u8 *)(GB_SAVE(arg0) + 0x36);
            limit = 151;
            break;
        case 5:
        case 6:
            first = (u8 *)(GB_SAVE(arg0) + 0xA4C);
            second = (u8 *)(GB_SAVE(arg0) + 0xA6C);
            limit = 251;
            break;
        case 7:
            first = (u8 *)(GB_SAVE(arg0) + 0xA27);
            second = (u8 *)(GB_SAVE(arg0) + 0xA47);
            limit = 251;
            break;
    }

    if (arg1 > 0 && limit >= arg1) {
        index = (arg1 - 1) / 8;
        return ((first[index] >> ((arg1 - 1) % 8)) & 1) + ((second[index] >> ((arg1 - 1) % 8)) & 1) +
               ((gGbSavePorts[arg0].unk_08[index] >> ((arg1 - 1) % 8)) & 1);
    }
    return 0;
}

void GbSave_SetSeenOwnedBits(s32 port, s32 species, u16 dvs, s32 discovery_state) {
    u8 *owned;
    u8 *seen;
    s32 species_mask;
    u8 *unown_forms;
    u8 *first_unown_form;
    u8 unown_form;
    s32 form_index;
    u8 species_limit;
    s32 byte_index;
    s32 form_result;
    /* The local holds the port index first, then its native descriptor address. */
    s32 port_record;
    port_record = port;
    switch (func_8005D92C(port_record)) {
        case 1:
        case 2:
        case 3:
        case 4:
            owned = GB_SAVE(port_record) + 35;
            seen = GB_SAVE(port_record) + 54;
            species_limit = 151;
            break;
        case 5:
        case 6:
            owned = GB_SAVE(port_record) + 2636;
            seen = GB_SAVE(port_record) + 2668;
            unown_forms = GB_SAVE(port_record) + 2700;
            first_unown_form = GB_SAVE(port_record) + 2727;
            species_limit = 251;
            break;
        case 7:
            owned = GB_SAVE(port_record) + 2599;
            seen = GB_SAVE(port_record) + 2631;
            unown_forms = GB_SAVE(port_record) + 2663;
            first_unown_form = GB_SAVE(port_record) + 2690;
            species_limit = 251;
            break;
    }
    if (species > 0 && species_limit >= species) {
        byte_index = (species - 1) / 8;
        if (discovery_state > 0) {
            seen[byte_index] |= (species_mask = 1 << ((species - 1) % 8));
        } else {
            seen[byte_index] &= ~(species_mask = 1 << ((species - 1) % 8));
        }
        if (discovery_state >= 2) {
            owned[byte_index] |= species_mask;
        } else {
            owned[byte_index] &= ~species_mask;
        }
        if (discovery_state >= 3) {
            gGbSavePorts[port_record].unk_08[byte_index] |= species_mask;
        } else {
            gGbSavePorts[port_record].unk_08[byte_index] &= ~species_mask;
        }
        if ((species - 1) == 200) {
            form_result = Unown_GetLetter((u16)dvs);
            unown_form = (u8)form_result;
            if (*first_unown_form == 0) {
                *first_unown_form = form_result;
            }
            for (form_index = 0; form_index < 26; form_index++) {
                if (unown_forms[form_index] == unown_form) {
                    break;
                }
                if (unown_forms[form_index] == 0) {
                    unown_forms[form_index] = unown_form;
                    break;
                }
            }
        }
    }
}

// Count set species flags in the first count bits of a saved bitmap.
s32 GbSave_CountBitmapBits(u8 *data, u8 count) {
    s32 result = 0;
    s32 i;
    for (i = 0; i < count; i++) {
        result += (data[i / 8] >> (i % 8)) & 1;
    }
    return result;
}

extern u8 func_8005D92C(s32 index);

// Forward the saved bitmap count consumed by func_88308080.
//@src/fragments/32/fragment32_1B9390.c
s32 GbSave_CountSeenSpecies(s32 arg0) {
    void *address; // PORT: a pointer (was 32-bit)
    u8 value;

    switch (func_8005D92C(arg0)) {
    case 1:
    case 2:
    case 3:
    case 4:
        address = GB_SAVE(arg0) + 0x36;
        value = 0x97;
        break;
    case 5:
    case 6:
        address = GB_SAVE(arg0) + 0xA6C;
        value = 0xFB;
        break;
    case 7:
        address = GB_SAVE(arg0) + 0xA47;
        value = 0xFB;
        break;
    }
    return GbSave_CountBitmapBits((void *)address, value);
}

extern u8 func_8005D92C(s32 index);

// Forward the saved bitmap count consumed by func_88308080.
//@src/fragments/32/fragment32_1B9390.c
s32 GbSave_CountOwnedSpecies(s32 arg0) {
    void *address; // PORT: a pointer (was 32-bit)
    u8 value;

    switch (func_8005D92C(arg0)) {
    case 1:
    case 2:
    case 3:
    case 4:
        address = GB_SAVE(arg0) + 0x23;
        value = 0x97;
        break;
    case 5:
    case 6:
        address = GB_SAVE(arg0) + 0xA4C;
        value = 0xFB;
        break;
    case 7:
        address = GB_SAVE(arg0) + 0xA27;
        value = 0xFB;
        break;
    }
    return GbSave_CountBitmapBits((void *)address, value);
}


// Forward the saved bitmap count consumed by func_88308080.
//@src/fragments/32/fragment32_1B9390.c
s32 GbSave_CountSpeciesInPartyAndBoxes(s32 arg0) {
    return GbSave_CountBitmapBits(gGbSavePorts[arg0].unk_08, 0xFB);
}

extern void func_8004C594(s32, s32);
extern void GbText_DecodeName8(void *, void *);
void *GbSave_GetBoxName(s32 arg0, s32 arg1, void *arg2) {
    if ((gGbSavePorts[arg0].flags & 1) == 0) {
        return 0;
    }
    switch (func_8005D92C(arg0)) {
        case 1:
        case 2:
        case 3:
        case 4:
            func_8004C594(2, arg1 + 1);
            Text_FormatString(arg2, 0x12, 0x41, 0);
            break;
        case 5:
        case 6:
            GbText_DecodeName8(arg2, GB_SAVE(arg0) + arg1 * 9 + 0x727);
            break;
        case 7:
            GbText_DecodeName8(arg2, GB_SAVE(arg0) + arg1 * 9 + 0x703);
            break;
    }
    return arg2;
}

extern void GbText_EncodeBoxName(void *, void *);
extern u8 func_8005D92C(s32 index);
s32 GbSave_WriteGen2BoxName(s32 port, s32 box, void *text) {
    s32 result = 0;

    if ((gGbSavePorts[port].flags & 1) == 0) {
        return 0;
    }
    switch ((u32)func_8005D92C(port)) {
    case 5:
    case 6:
        GbText_EncodeBoxName(gGbSavePorts[port].save_data + box * 9 + 1831, text);
        result = 1;
        break;
    case 7:
        GbText_EncodeBoxName(gGbSavePorts[port].save_data + box * 9 + 1795, text);
        result = 1;
        break;
    }
    return result;
}

extern void GbSave_ResetPortCache(u8);
void GbSave_ClearPortPakState(u8 port) {
    u32 mask = ~(1 << port);

    D_8012874C &= mask;
    D_8012874D &= mask;
    D_80128748 &= mask;
    GbSave_ResetPortCache(port);
}

extern void GbSave_ResetPortCache(u8);
void GbSave_ClearPortCartridgeState(u8 port) {
    u32 mask = ~(1 << port);

    D_8012874D &= mask;
    D_80128748 &= mask;
    GbSave_ResetPortCache(port);
}

extern void GbSave_ResetPortCache(u8 port);
void GbSave_ResetPortState(u8 port) {
    D_80128748 &= ~(1U << port);
    GbSave_ResetPortCache(port);
    if ((D_8012874D & (1U << port)) == 0) {
        return;
    }
    gGbSavePorts[port].state = 2;
}

extern s32 GbPak_ReadClock(u8, u16 *, u8 *, u8 *, u8 *);
extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
extern s32 GbSave_IsGen1Cartridge(s32 arg0);
s32 GbSave_ReadRtcTime(u8 port, u16 *days, u8 *hours, u8 *minutes, u8 *seconds, u8 add_saved_time) {
    u8 days_delta;
    u8 hours_delta;
    u8 minutes_delta;
    u8 seconds_delta;
    u8 block[32];
    s32 result = 1;
    s32 read_status;
    if (D_80128748 & (1 << port)) {
        if (gGbSavePorts[port].state == 0 && GbSave_IsGen1Cartridge(port) == 0) {
            GbSave_RequirePakValid(port);
            read_status = GbPak_ReadClock(port, days, hours, minutes, seconds);
            if (read_status == 0) {
                if (*days & 0xC000) {
                    result = 2;
                } else {
                    if (add_saved_time != 0) {
                        if (gGbSavePorts[port].flags & 1) {
                            days_delta = GB_SAVE(port)[68];
                            hours_delta = GB_SAVE(port)[69];
                            minutes_delta = GB_SAVE(port)[70];
                            seconds_delta = GB_SAVE(port)[71];
                        } else {
                            if (GbPak_ReadCommand(port, block, 0x2020, sizeof(block)) != 0) {
                                Game_ShutdownAndLoadFragment(port, 2);
                            }
                            days_delta = block[11];
                            hours_delta = block[12];
                            minutes_delta = block[13];
                            seconds_delta = block[14];
                        }
                        *seconds += seconds_delta;
                        if (*seconds >= 60) {
                            *seconds -= 60, minutes_delta++;
                        }
                        *minutes += minutes_delta;
                        if (*minutes >= 60) {
                            *minutes -= 60, hours_delta++;
                        }
                        *hours += hours_delta;
                        if (*hours >= 24) {
                            *hours -= 24, days_delta++;
                        }
                        *days += days_delta;
                    }
                    result = 0;
                }
            }
            GbSave_RequirePakPresent(port);
        }
    }
    return result;
}

s32 GbSave_ReadRtcTimeWithSavedOffset(u8 port, u16 *days, u8 *hours, u8 *minutes, u8 *seconds) {
    return GbSave_ReadRtcTime(port, days, hours, minutes, seconds, 1);
}

void GbSave_ReadClock(s32 arg0, u16 *arg1, u8 *arg2, u8 *arg3, u8 *arg4) { // PORT: pointers (were s32)
    GbSave_ReadRtcTime(arg0 & 0xFF, arg1, arg2, arg3, arg4, 0);
}

extern s32 GbPak_WriteClock(u8, u16, u8, u8, u8);
extern s32 GbPak_ReadCommand(s32, u8 *, s32, s32);
extern s32 GbSave_IsGen1Cartridge(s32 arg0);
s32 GbSave_WriteRtcTime(u8 port, u16 days, u8 hours, u8 minutes, u8 seconds, u8 subtract_saved_time) {
    u8 days_delta;
    u8 hours_delta;
    u8 minutes_delta;
    u8 seconds_delta;
    s16 adjusted_days;
    s16 adjusted_hours;
    s16 adjusted_minutes;
    s16 adjusted_seconds;
    u8 block[32];
    s32 result = 1;
    GbSavePortView *record;
    if (D_80128748 & (1 << port)) {
        record = &gGbSavePorts[port];
        if (record->state == 0 && GbSave_IsGen1Cartridge(port) == 0) {
            GbSave_RequirePakValid(port);
            if (subtract_saved_time != 0) {
                if (record->flags & 1) {
                    days_delta = GB_SAVE(port)[68];
                    hours_delta = GB_SAVE(port)[69];
                    minutes_delta = GB_SAVE(port)[70];
                    seconds_delta = GB_SAVE(port)[71];
                } else {
                    if (GbPak_ReadCommand(port, block, 0x2020, sizeof(block)) != 0) {
                        Game_ShutdownAndLoadFragment(port, 2);
                    }
                    days_delta = block[11];
                    hours_delta = block[12];
                    minutes_delta = block[13];
                    seconds_delta = block[14];
                }
                adjusted_minutes = adjusted_hours = adjusted_days = 0;
                if ((adjusted_seconds = seconds - seconds_delta) < 0) {
                    adjusted_seconds += 60;
                    adjusted_minutes = -1;
                }
                adjusted_minutes = adjusted_minutes + minutes - minutes_delta;
                if (adjusted_minutes < 0) {
                    adjusted_minutes += 60;
                    adjusted_hours = -1;
                }
                adjusted_hours = adjusted_hours + hours - hours_delta;
                if (adjusted_hours < 0) {
                    adjusted_hours += 24;
                    adjusted_days = -1;
                }
                adjusted_days = adjusted_days + days - days_delta;
                if (adjusted_days < 0) {
                    return 1;
                }
            } else {
                adjusted_seconds = seconds;
                adjusted_minutes = minutes;
                adjusted_hours = hours;
                adjusted_days = days;
            }
            if (GbPak_WriteClock(port, (u16)adjusted_days, (u8)adjusted_hours, (u8)adjusted_minutes, (u8)adjusted_seconds) == 0) { result = 0; }
            GbSave_RequirePakPresent(port);
        }
    }
    return result;
}

extern s32 GbSave_WriteRtcTime(u8, u16, u8, u8, u8, u8);
s32 GbSave_SetRelativeRtcTime(u8 port, u16 days, u8 hours, u8 minutes, u8 seconds) {
    return GbSave_WriteRtcTime(port, days, hours, minutes, seconds, 1);
}

extern s32 GbSave_WriteRtcTime(u8, u16, u8, u8, u8, u8);
void GbSave_WriteClock(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4) {
    GbSave_WriteRtcTime(arg0 & 0xFF, arg1 & 0xFFFF, arg2 & 0xFF, arg3 & 0xFF, (s32) arg4, 0);
}

s32 GbSave_AccessGiftDecorationFlag(s32 arg0, u8 arg1, u8 arg2)
{
    GbSavePortView *record;
    u8 *ptr;
    s32 result;

    record = &gGbSavePorts[arg0];
    result = 0;
    if (!(record->flags & 2)) {
        return 0;
    }
    if (arg1 < 0x50) {
        ptr = record->unk_68 + (u8)(arg1 / 8) + 0x5F0;
        switch (arg2) {
        case 0:
            return (*ptr & (1 << (u8)(arg1 % 8))) != 0;
        case 1:
            *ptr |= 1 << (u8)(arg1 % 8);
            break;
        case 2:
            *ptr &= ~(1 << (u8)(arg1 % 8));
            break;
        }
        result = 1;
    }
    return result;
}

extern s32 GbSave_AccessGiftDecorationFlag(s32, u8, u8);
extern s32 GbSave_AccessEventFlag(s32, u16, u8);
s32 GbSave_TestGiftDecorationFlag(s32 arg0, u8 arg1) {
    return GbSave_AccessGiftDecorationFlag(arg0, arg1, 0);
}

void GbSave_MarkGiftDecorationReceived(s32 arg0, u8 arg1) {
    GbSave_AccessGiftDecorationFlag(arg0, arg1, 1);
}

void GbSave_ClearGiftDecorationFlag(s32 arg0, u8 arg1) {
    GbSave_AccessGiftDecorationFlag(arg0, arg1, 2);
}

// Modes 0, 1, and 2 read, set, and clear a saved event flag.
s32 GbSave_AccessEventFlag(s32 index, u16 flag, u8 mode) {
    s32 flag_index;
    u8 *base;

    if ((gGbSavePorts[index].flags & 1) == 0) {
        return 0;
    }
    switch ((u32)func_8005D92C(index)) {
    case 5:
    case 6:
        base = GB_SAVE(index) + 0x61F;
        break;
    case 7:
        base = GB_SAVE(index) + 0x600;
        break;
    }
    flag_index = flag;
    if (flag_index < 0x800) {
        switch (mode) {
        case 0:
            return (base[(u8)(flag_index / 8)] & (1 << (u8)(flag_index % 8))) != 0;
        case 1:
            base[(u8)(flag_index / 8)] |= 1 << (u8)(flag_index % 8);
            break;
        case 2:
            base[(u8)(flag_index / 8)] &= ~(1 << (u8)(flag_index % 8));
            break;
        }
    }
    return 1;
}

s32 GbSave_TestEventFlag(s32 arg0, u16 arg1) {
    return GbSave_AccessEventFlag(arg0, arg1, 0);
}

void GbSave_SetEventFlag(s32 arg0, u16 arg1) {
    GbSave_AccessEventFlag(arg0, arg1, 1);
}


void GbSave_ClearEventFlag(s32 arg0, u16 arg1) {
    GbSave_AccessEventFlag(arg0, arg1, 2);
}

u8 *GbSave_GetRoomDecorations(s32 index) {
    u8 *result;

    if ((gGbSavePorts[index].flags & 1) == 0) {
        return 0;
    }
    switch ((u32)func_8005D92C(index)) {
    case 5:
    case 6:
        result = GB_SAVE(index) + 0x7C1;
        break;
    case 7:
        result = GB_SAVE(index) + 0x79D;
        break;
    }
    return result;
}

u8 GbSave_GetSavedMapX(s32 index) {
    if ((gGbSavePorts[index].flags & 1) == 0) {
        return 0;
    }
    u32 kind;
    switch (kind = (u32)func_8005D92C(index)) {
    case 5:
    case 6:
        return (GB_SAVE(index))[0x86B];
    case 7:
        return (GB_SAVE(index))[0x846];
    }
    return (u8)kind; // PORT: v0 still holds func_8005D92C's result
}

u8 GbSave_GetSavedMapY(s32 index) {
    if ((gGbSavePorts[index].flags & 1) == 0) {
        return 0;
    }
    u32 kind;
    switch (kind = (u32)func_8005D92C(index)) {
    case 5:
    case 6:
        return (GB_SAVE(index))[0x86A];
    case 7:
        return (GB_SAVE(index))[0x845];
    }
    return (u8)kind; // PORT: v0 still holds func_8005D92C's result
}

extern u8 func_8005D92C(s32 index);
void GbSave_SetPlayerPosition(s32 arg0, u8 arg1, u8 arg2) {
    if ((gGbSavePorts[arg0].flags & 1) != 0) {
        switch (func_8005D92C(arg0)) {
        case 5:
        case 6:
            *(u8 *)(gGbSavePorts[arg0].save_data + 0x86B) = arg1;
            *(u8 *)(gGbSavePorts[arg0].save_data + 0x86A) = arg2;
            break;
        case 7:
            *(u8 *)(gGbSavePorts[arg0].save_data + 0x846) = arg1;
            *(u8 *)(gGbSavePorts[arg0].save_data + 0x845) = arg2;
            break;
        }
    }
}

void GbSave_SetRoomMapBlock(s32 index, u8 entry, u8 value) {
    if ((gGbSavePorts[index].flags & 1) != 0) {
        switch ((u32)func_8005D92C(index)) {
        case 5:
        case 6:
            (GB_SAVE(index))[entry + 0x86C] = value;
            break;
        case 7:
            (GB_SAVE(index))[entry + 0x847] = value;
            break;
        }
    }
}

u8 *GbSave_GetRoomSpriteIds(s32 index) {
    if ((gGbSavePorts[index].flags & 1) == 0) {
        return 0;
    }
    u32 kind;
    switch (kind = (u32)func_8005D92C(index)) {
    case 5:
    case 6:
        return GB_SAVE(index) + 0x3BD;
    case 7:
        return GB_SAVE(index) + 0x3BC;
    }
    return (u8 *)(uintptr_t)kind; // PORT: v0 still holds func_8005D92C's result
}

void GbSave_SetMapObjectState(s32 index, u8 entry, u8 value) {
    if ((gGbSavePorts[index].flags & 1) != 0) {
        switch ((u32)func_8005D92C(index)) {
        case 5:
        case 6:
            (GB_SAVE(index))[entry + 0x3AD] = value;
            break;
        case 7:
            (GB_SAVE(index))[entry + 0x3AC] = value;
            break;
        }
    }
}

u8 *GbSave_GetMapActor(s32 index, u8 entry) {
    if ((gGbSavePorts[index].flags & 1) == 0) {
        return 0;
    }
    u32 kind;
    switch (kind = (u32)func_8005D92C(index)) {
    case 5:
    case 6:
        return GB_SAVE(index) + entry * 40 + 0x65;
    case 7:
        return GB_SAVE(index) + entry * 40 + 0x64;
    }
    return (u8 *)(uintptr_t)kind; // PORT: v0 still holds func_8005D92C's result
}

u8 *GbSave_GetMapObject(s32 index, u8 entry) {
    if ((gGbSavePorts[index].flags & 1) == 0) {
        return 0;
    }
    u32 kind;
    switch (kind = (u32)func_8005D92C(index)) {
    case 5:
    case 6:
        return GB_SAVE(index) + entry * 16 + 0x2AD;
    case 7:
        return GB_SAVE(index) + entry * 16 + 0x2AC;
    }
    return (u8 *)(uintptr_t)kind; // PORT: v0 still holds func_8005D92C's result
}

u8 GbSave_GetRoomDecoration(s32 index, u8 category) {
    u8 *decorations;

    if ((gGbSavePorts[index].flags & 1) == 0) {
        return 0;
    }
    decorations = GbSave_GetRoomDecorations(index);
    switch (category) {
    case 0:
        return decorations[0];
    case 1:
        return decorations[1];
    case 2:
        return decorations[2];
    case 3:
        return GbSave_TestEventFlag(index, 716) ? decorations[3] : 0;
    case 4:
        return GbSave_TestEventFlag(index, 1857) ? 0 : decorations[4];
    case 5:
        return GbSave_TestEventFlag(index, 1858) ? 0 : decorations[5];
    case 6:
        return GbSave_TestEventFlag(index, 1859) ? 0 : decorations[6];
    case 7:
        return GbSave_TestEventFlag(index, 1860) ? 0 : decorations[7];
    }
    return 0;
}

extern u8 func_8005D92C(s32 index);
s32 GbSave_GetFirstUnownSeen(s32 arg0) {
    s32 kind;
    if ((gGbSavePorts[arg0].flags & 1) == 0) {
        return 0;
    }
    switch (kind = func_8005D92C(arg0)) {
        case 1: case 2: case 3: case 4:
            return 0;
        case 5: case 6:
            return (GB_SAVE(arg0))[0xAA7];
        case 7:
            return (GB_SAVE(arg0))[0xA82];
    }
    return kind; // PORT: v0 still holds func_8005D92C's result
}

extern u8 func_8005D92C(s32 index);
s32 GbSave_GetUnownDexEntry(s32 index, u8 entry) {
    GbSavePortView *record = &gGbSavePorts[index];
    if ((record->flags & 1) != 0) {
        if (entry < 26) {
            switch ((u32)func_8005D92C(index)) {
            case 5:
            case 6:
                return (record->save_data + 0xA8C)[entry];
            case 7:
                return (record->save_data + 0xA67)[entry];
            }
        }
    }
    return 0;
}

extern s32 GbPak_ValidateAndRefresh(s32, u8 *, u8 *);
extern s32 GbTower_CheckPakRemoved(s32, u8);
s32 GbSave_FormatCarrierCartridge(s32 port) {
    u8 status;
    s32 ret;
    u8 buf[0x4A0]; // PORT: 0x490 on the N64, which writes 0x4A0 bytes of it (reads past the end)

    ret = 0;
    _bzero(buf, sizeof(buf));
    if (gGbSavePorts[port].version != 0 && (D_80128748 & (1 << port))) {
        if (GbPak_ValidateAndRefresh(port, &status, gGbSavePorts[port].ramPattern) == 0) {
            Game_ShutdownAndLoadFragment(port, 2);
        }
        if (GbPak_WriteVerified(port, D_80097354, 0x20, 0x20) != 0 &&
            GbPak_WriteVerified(port, buf, 0x1000, 0x4A0) != 0) {
            ret = 1;
            gGbSavePorts[port].version = 13;
        }
        if (GbTower_CheckPakRemoved(port, status) == 0) {
            Game_ShutdownAndLoadFragment(port, 2);
        }
    }
    return ret;
}

s32 func_80060348(s32 arg0, s32 arg1) {
    return 0;
}

s32 func_80060358(s32 arg0, s32 arg1) {
    return 0;
}

extern u8 func_8005D92C(s32 index);
extern u16 GbData_ReadU16BE(const u8 *arg0);
s32 GbSave_GetCoins(s32 arg0) {
    u16 result = 0;
    u16 value;
    if ((gGbSavePorts[arg0].flags & 1) == 0) {
        return 0;
    }
    switch (func_8005D92C(arg0)) {
        case 1: case 2: case 3: case 4:
            value = GbData_ReadU16BE(GB_SAVE(arg0) + 0x2D0);
            result = ((value & 0xF000) >> 12) % 10 * 1000 + ((value & 0xF00) >> 8) % 10 * 100 + ((value & 0xF0) >> 4) % 10 * 10 + (value & 0xF) % 10;
            break;
        case 5: case 6:
            result = GbData_ReadU16BE(GB_SAVE(arg0) + 0x3E2);
            break;
        case 7:
            result = GbData_ReadU16BE(GB_SAVE(arg0) + 0x3E3);
            break;
    }
    return result;
}

extern u8 func_8005D92C(s32 index);
extern void GbData_WriteU16BE(u8 *arg0, s32 arg1);
s32 GbSave_SetCoins(s32 arg0, u16 arg1) {
    s32 packed;
    if ((gGbSavePorts[arg0].flags & 1) == 0) {
        return 0;
    }
    if (arg1 >= 10000) {
        arg1 = 9999;
    }
    switch (func_8005D92C(arg0)) {
        case 1: case 2: case 3: case 4:
            packed = (arg1 / 1000) << 12;
            arg1 %= 1000;
            packed |= (arg1 / 100) << 8;
            arg1 %= 100;
            packed |= (arg1 / 10) << 4;
            arg1 %= 10;
            packed |= arg1;
            GbData_WriteU16BE(GB_SAVE(arg0) + 0x2D0, packed & 0xFFFF);
            break;
        case 5: case 6:
            GbData_WriteU16BE(GB_SAVE(arg0) + 0x3E2, arg1);
            break;
        case 7:
            GbData_WriteU16BE(GB_SAVE(arg0) + 0x3E3, arg1);
            break;
    }
    return 1;
}

u8 *GbSave_GetEmptyText(u8 *arg0) {
    return (u8 *)"";
}

s32 func_800606E8(s32 arg0) {
    return 0;
}

u8 func_800606F4(s32 arg0) {
    u8 var_v1;
    GbSavePortView *temp_v0;

    temp_v0 = &gGbSavePorts[arg0];
    var_v1 = 0;
    if (temp_v0->version == 7) {
        var_v1 = temp_v0->unk_49[0];
    }
    return var_v1;
}

extern void GbMon_UnpackGen2Party(u8 *, u8 *);
extern void Pokemon_SanitizeImported(void *, s32, s32);
// PORT: Text_GetString is declared in port_types.h
extern s8 *GbText_DecodeName(void *, void *);
extern s32 GbSave_GetRecordCount(s32, s32, s32);
extern u8 func_8005D92C(s32 index);
extern u8 * GbText_EncodeName(void *, void *);
s32 GbSave_RepairCrystalEggTrainerNames(s32 port) {
    u8 changed = 0;
    u8 key_count;
    u8 party_count;
    s32 key_index;
    s32 party_index;
    s8 decoded_name[11];
    u8 *save;
    u8 *cursor;
    u8 *trainer_name;
    if (func_8005D92C(port) != 7) {
        return 0;
    }
    if ((gGbSavePorts[port].flags & 1) == 0) {
        return 0;
    }
    save = GB_SAVE(port);
    key_count = GbSave_GetRecordCount(44, port, 0);
    party_count = party_index = GbSave_GetRecordCount(32, port, 0);
    cursor = save + 9;
    for (key_index = 0; key_index < key_count; key_index++) {
        if (cursor[1090 + key_index] == 129) {
            cursor = save + 2149;
            if ((u8)party_index > 0) {
                party_index = 0;
                do {
                    if (cursor[party_index + 1] == 0xFD) {
                        trainer_name = ((GbSaveBoxName *)cursor)[party_index] + 296;
                        GbText_DecodeName(decoded_name, trainer_name);
                        if (HAL_Strcmp(decoded_name, Text_GetString(65, 4)) == 0) {
                            HAL_Memset(trainer_name, 0x50, 11);
                            changed = 1;
                            GbText_EncodeName(trainer_name, Text_GetString(65, 3));
                        }
                    }
                    party_index++;
                } while (party_index != party_count);
            }
            break;
        }
    }
    cursor = save + 9;
    if ((u32)changed != 0) {
        cursor[1089]--;
        for (; key_index < key_count; key_index++) {
            *(cursor + key_index + 1090) = *(cursor + key_index + 1091);
        }
    }
    return changed;
}

extern u8 func_8005D92C(s32 index);
s32 GbSave_GetGen2HeaderFlag80(s32 index) {
    s32 result = 0;
    switch ((u32)func_8005D92C(index)) {
    case 5:
    case 6:
        result = ((GB_SAVE(index))[0x50] & 0x80) != 0;
        break;
    case 7:
        result = ((GB_SAVE(index))[0x50] & 0x80) != 0;
        break;
    }
    return result;
}
