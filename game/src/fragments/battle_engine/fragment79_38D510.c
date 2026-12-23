#include "global.h"
#include "fragment79.h"
#include "arena.h" // PORT: arena mods
#include "data_lift.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void* Vec3s_SetComponents(void*, s16, s16, s16);



s32 func_8411DC80(u16 arg0, s32 *arg1, s32 arg2) {
    // These halfword lists have mixed decomp declarations (bytes or s32 words).
    // Read lifted constant tables from their original byte order, including an
    // odd final halfword; native s32 storage reverses each pair on little-endian hosts.
    u32 address = Lift_N64Addr(arg1);
    const u8 *raw = address ? Lift_ImageData(address, arg2) : NULL;
    const u8 *host = (const u8 *)arg1;
    arg2 >>= 1;
    while (arg2--) {
        u16 value;
        if (raw != NULL) {
            value = Port_ReadBE16(raw);
            raw += 2;
        } else {
            memcpy(&value, host, sizeof(value));
        }
        if (arg0 == value) {
            return 1;
        }
        host += 2;
    }
    return 0;
}

extern u8 *D_84193DD0;
extern s32 func_8411E1F8(ActivePokemon *);
void func_8411DCCC(ActivePokemon *arg0, f32 *arg1) {
    s32 index;
    arg1[0] = arg0->displayObject.unk_024.x;
    arg1[2] = arg0->displayObject.unk_024.z;
    index = func_8411E1F8(arg0);
    if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 2) != 0) {
        arg1[1] = arg0->unk_638 + 200.0f;
    } else {
        index = func_8411E1F8(arg0);
        if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 4) != 0) {
            arg1[1] = 0.0f;
        } else {
            arg1[1] = arg0->unk_638;
        }
    }
}

extern s32 GeoRender_FindAnchorPosition();
extern void Vec3f_SetComponentsDuplicate(void *, f32, f32, f32);

// Old-style (K&R) definition: in the retail build func_8411E084 calls
// func_8411DD8C() with no arguments (the retail object does not set a0/a1
// there; //!bug), so the declaration below and this definition cannot be
// prototypes with parameters.


void func_8411DD8C(arg0, arg1)
ActivePokemon *arg0; // PORT: typed (was void *)
void *arg1;
{
    s32 sp24;

    sp24 = D_84183AB0;
    if (arg0->displayObject.modelId == 0x5F) {
        Vec3f_SetComponentsDuplicate(arg1, D_841911E0->unk_50, D_841911E0->unk_54, D_841911E0->unk_58);
        return;
    }
    if (arg0->displayObject.modelId == 0x33) {
        GeoRender_FindAnchorPosition(arg0, 9, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0x49) {
        GeoRender_FindAnchorPosition(arg0, 7, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0x57) {
        GeoRender_FindAnchorPosition(arg0, 7, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0x91) {
        GeoRender_FindAnchorPosition(arg0, 7, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xB8) {
        GeoRender_FindAnchorPosition(arg0, 9, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xD9) {
        GeoRender_FindAnchorPosition(arg0, 9, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xDA) {
        GeoRender_FindAnchorPosition(arg0, 2, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xE8) {
        GeoRender_FindAnchorPosition(arg0, 8, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xE9) {
        GeoRender_FindAnchorPosition(arg0, 4, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xE2) {
        GeoRender_FindAnchorPosition(arg0, 1, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xF5) {
        GeoRender_FindAnchorPosition(arg0, 9, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xB2) {
        GeoRender_FindAnchorPosition(arg0, 0xA, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xE9) {
        GeoRender_FindAnchorPosition(arg0, 4, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xF7) {
        GeoRender_FindAnchorPosition(arg0, 3, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xF9) {
        GeoRender_FindAnchorPosition(arg0, 9, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xFA) {
        GeoRender_FindAnchorPosition(arg0, 9, arg1);
        return;
    }
    if (arg0->displayObject.modelId == 0xD0) {
        GeoRender_FindAnchorPosition(arg0, 3, arg1);
        return;
    }
    if (func_8411DC80(arg0->displayObject.modelId, &sp24, 4) != 0) {
        GeoRender_FindAnchorPosition(arg0, 9, arg1);
        return;
    }
    if (GeoRender_FindAnchorPosition(arg0, 0x64, arg1) == 0) {
        GeoRender_FindAnchorPosition(arg0, 9, arg1);
        return;
    }
    GeoRender_FindAnchorPosition(arg0, 0x64, arg1);
}

#ifdef CC_CHECK
extern void func_8411DD8C(void *, void *);
#else
extern void func_8411DD8C();
#endif
#ifdef CC_CHECK
void func_8411E084(void *arg0, void *arg1) {
    func_8411DD8C(arg0, arg1);
}
#else
// PORT: retail falls through to func_8411DD8C with its own a0 / a1 untouched, so it takes and forwards them
void func_8411E084(ActivePokemon *arg0, f32 *arg1) {
    func_8411DD8C(arg0, arg1);
}
#endif

extern f32 D_80087E50[];
extern f32 D_80088E50[];
void func_8411E0A4(ActivePokemon *arg0, void *arg1, BattleCameraController *arg2) { // PORT: typed context (was void *)
#ifndef CC_CHECK
    extern void func_8411DD8C();
#endif
    func_8411DD8C(arg0, arg1);
    *(f32 *)((u8 *)arg1 + 4) += arg2->unk_7C;
    *(f32 *)((u8 *)arg1 + 0) += arg2->unk_78 * D_80087E50[(u16)arg0->displayObject.unk_01E.y >> 4];
    *(f32 *)((u8 *)arg1 + 8) += arg2->unk_78 * D_80088E50[(u16)arg0->displayObject.unk_01E.y >> 4];
}

s32 func_8411E140(ActivePokemon *arg0) {
    if (arg0 == D_84191208) return 0x4000;
    return -0x4000;
}

ActivePokemon *func_8411E164(ActivePokemon *arg0) {
    if (arg0 == D_84191208) return D_8419120C;
    return D_84191208;
}

ActivePokemon *func_8411E188(s8 arg0) {
    if (arg0 == 0) return D_84191208;
    return D_8419120C;
}

f32 func_8411E1B4(ActivePokemon *arg0) {
    return arg0->unk_648;
}

f32 func_8411E1BC(ActivePokemon *arg0) {
    return arg0->unk_648 - arg0->unk_650;
}

f32 func_8411E1CC(ActivePokemon *arg0) {
    return arg0->unk_64C;
}

s32 func_8411E1D4(ActivePokemon *arg0) {
    if (arg0 == D_84191208) return 1;
    return -1;
}

s32 func_8411E1F8(ActivePokemon *arg0) {
    if (arg0 == D_84191208) return 0;
    return 1;
}

s32 func_8411E21C(ActivePokemon *arg0) {
    return arg0->unk_61C;
}

s32 func_8411E224(ActivePokemon *arg0) {
    return arg0->unk_61D;
}

s32 func_8411E22C(ActivePokemon *arg0) {
    return *(u8 *)(arg0->animationRecords + 0x13DA);
}

s32 func_8411E238(ActivePokemon *arg0) {
    return *(u8 *)(arg0->animationRecords + 0x13DB);
}

u8 func_8411E244(ActivePokemon *arg0, s32 arg1) {
    switch (arg1) {
    case 276:
    case 277:
    case 278:
    case 279:
        return (arg0->unk_67C)[0x45];
    case 280:
        return (arg0->unk_67C)[0x40];
    case 274:
    case 290:
    case 292:
    case 298:
    case 299:
        return (arg0->unk_67C)[0x4A];
    case 252:
    case 253:
    case 272:
    case 273:
        return (arg0->unk_67C)[4];
    case 254:
        return (arg0->unk_67C)[9];
    case 271:
    case 296:
        return (arg0->unk_67C)[0xE];
    case 255:
        return (arg0->animationRecords)[0x13DA];
    case 281:
        return (arg0->animationRecords)[0x13C7];
    case 282:
    case 283:
    case 294:
        return (arg0->animationRecords)[0x13C6];
    case 256:
        return (arg0->unk_67C)[0x13];
    case 257:
    case 258:
    case 259:
        return (arg0->unk_67C)[0x18];
    case 260:
        return (arg0->unk_67C)[0x1D];
    case 261:
        return (arg0->unk_67C)[0x22];
    case 264:
        return (arg0->unk_67C)[0x27];
    case 265:
    case 266:
        return (arg0->unk_67C)[0x2C];
    case 267:
        return (arg0->unk_67C)[0x31];
    case 268:
        return (arg0->unk_67C)[0x36];
    case 269:
    case 270:
    case 295:
        return (arg0->unk_67C)[0x3B];
    case 291:
        return (arg0->unk_67C)[0x4F];
    default:
        return 0;
    }
}

u8 func_8411E358(ActivePokemon *arg0, s32 arg1) {
    switch (arg1) {
    case 276:
    case 277:
    case 278:
    case 279:
        return (arg0->unk_67C)[0x44];
    case 280:
        return (arg0->unk_67C)[0x3F];
    case 274:
    case 290:
    case 292:
    case 298:
    case 299:
        return (arg0->unk_67C)[0x49];
    case 252:
    case 253:
    case 272:
    case 273:
        return (arg0->unk_67C)[3];
    case 254:
        return (arg0->unk_67C)[8];
    case 271:
    case 296:
        return (arg0->unk_67C)[0xD];
    case 255:
        return (arg0->animationRecords)[0x67B];
    case 281:
        return (arg0->animationRecords)[0x13D7];
    case 282:
    case 283:
    case 294:
        return (arg0->animationRecords)[0x13D3];
    case 256:
        return (arg0->unk_67C)[0x12];
    case 257:
    case 258:
    case 259:
        return (arg0->unk_67C)[0x17];
    case 260:
        return (arg0->unk_67C)[0x1C];
    case 261:
        return (arg0->unk_67C)[0x21];
    case 264:
        return (arg0->unk_67C)[0x26];
    case 265:
    case 266:
        return (arg0->unk_67C)[0x2B];
    case 267:
        return (arg0->unk_67C)[0x30];
    case 268:
        return (arg0->unk_67C)[0x35];
    case 269:
    case 270:
    case 295:
        return (arg0->unk_67C)[0x3A];
    case 291:
        return (arg0->unk_67C)[0x4E];
    default:
        return 0;
    }
}

u8 func_8411E46C(ActivePokemon *arg0, s32 arg1) {
    switch (arg1) {
    case 276:
    case 277:
    case 278:
    case 279:
        return (arg0->unk_67C)[0x41];
    case 280:
        return (arg0->unk_67C)[0x3C];
    case 274:
    case 290:
    case 292:
    case 298:
    case 299:
        return (arg0->unk_67C)[0x46];
    case 252:
    case 253:
    case 272:
    case 273:
        return (arg0->unk_67C)[0];
    case 254:
        return (arg0->unk_67C)[5];
    case 271:
    case 296:
        return (arg0->unk_67C)[0xA];
    case 255:
        return (arg0->animationRecords)[0x678];
    case 281:
        return (arg0->animationRecords)[0x13D4];
    case 282:
    case 283:
    case 294:
        return (arg0->animationRecords)[0x13D0];
    case 256:
        return (arg0->unk_67C)[0xF];
    case 257:
    case 258:
    case 259:
        return (arg0->unk_67C)[0x14];
    case 260:
        return (arg0->unk_67C)[0x19];
    case 261:
        return (arg0->unk_67C)[0x1E];
    case 264:
        return (arg0->unk_67C)[0x23];
    case 265:
    case 266:
        return (arg0->unk_67C)[0x28];
    case 267:
        return (arg0->unk_67C)[0x2D];
    case 268:
        return (arg0->unk_67C)[0x32];
    case 269:
    case 270:
    case 295:
        return (arg0->unk_67C)[0x37];
    case 291:
        return (arg0->unk_67C)[0x4B];
    default:
        return 0;
    }
}

// 0x10-byte records at D_84193DD0. Record 0 is read directly at offsets 4 and 6 in
// fragment79_37A6E0.c; record (side + 1), where func_8411E1F8 returns side 0 or 1, holds
// per-side halfwords that other functions read at index * 16 + 0x10, 0x12 and 0x14.
//@src/fragments/79/fragment79_37A6E0.c
typedef struct unk_D_84193DD0 {
    /* 0x00 */ u8 unk_00[2];
    /* 0x02 */ u16 unk_02; // flags; mask 2 enables the arg0 + 0x1A comparisons in func_8411E580
    /* 0x04 */ u8 unk_04[12];
} unk_D_84193DD0; // size = 0x10

u8 func_8411E580(ActivePokemon *arg0, s32 arg1) {
    switch (arg1) {
    case 276:
    case 277:
    case 278:
    case 279:
        return (arg0->unk_67C)[0x42];
    case 280:
        return (arg0->unk_67C)[0x3D];
    case 274:
    case 290:
    case 292:
    case 298:
    case 299:
        return (arg0->unk_67C)[0x47];
    case 252:
    case 253:
    case 272:
    case 273:
        return (arg0->unk_67C)[1];
    case 254:
        return (arg0->unk_67C)[6];
    case 271:
    case 296:
        if (((unk_D_84193DD0 *)D_84193DD0)[func_8411E1F8(arg0) + 1].unk_02 & 2) {
            if (arg0->displayObject.modelId == 163) {
                return (u32)(arg0->unk_67C)[0xB] + 35.0f;
            } else if (arg0->displayObject.modelId == 84) {
                return (u32)(arg0->unk_67C)[0xB] + 45.0f;
            } else if (arg0->displayObject.modelId == 85) {
                return (u32)(arg0->unk_67C)[0xB] + 40.0f;
            } else {
                return (arg0->unk_67C)[0xB];
            }
        }
        return (arg0->unk_67C)[0xB];
    case 255:
        return (arg0->animationRecords)[0x679];
    case 281:
        return (arg0->animationRecords)[0x13D5];
    case 282:
    case 283:
    case 294:
        return (arg0->animationRecords)[0x13D1];
    case 256:
        return (arg0->unk_67C)[0x10];
    case 257:
    case 258:
    case 259:
        return (arg0->unk_67C)[0x15];
    case 260:
        if (((unk_D_84193DD0 *)D_84193DD0)[func_8411E1F8(arg0) + 1].unk_02 & 2) {
            if (arg0->displayObject.modelId == 163) {
                return (u32)(arg0->unk_67C)[0x1A] + 30.0f;
            } else if (arg0->displayObject.modelId == 84) {
                return (u32)(arg0->unk_67C)[0x1A] + 45.0f;
            } else if (arg0->displayObject.modelId == 85) {
                return (u32)(arg0->unk_67C)[0x1A] + 40.0f;
            } else {
                return (arg0->unk_67C)[0x1A];
            }
        }
        return (arg0->unk_67C)[0x1A];
    case 261:
        return (arg0->unk_67C)[0x1F];
    case 264:
        return (arg0->unk_67C)[0x24];
    case 265:
    case 266:
        return (arg0->unk_67C)[0x29];
    case 267:
        return (arg0->unk_67C)[0x2E];
    case 268:
        return (arg0->unk_67C)[0x33];
    case 269:
    case 270:
    case 295:
        if (((unk_D_84193DD0 *)D_84193DD0)[func_8411E1F8(arg0) + 1].unk_02 & 2) {
            if (arg0->displayObject.modelId == 163) {
                return (u32)(arg0->unk_67C)[0x38] + 35.0f;
            } else {
                return (arg0->unk_67C)[0xB];
            }
        }
        return (arg0->unk_67C)[0x38];
    case 291:
        return (arg0->unk_67C)[0x4C];
    default:
        return 0;
    }
}


u8 func_8411ED40(ActivePokemon *arg0, s32 arg1) {
    switch (arg1) {
    case 276:
    case 277:
    case 278:
    case 279:
        return (arg0->unk_67C)[0x43];
    case 280:
        return (arg0->unk_67C)[0x3E];
    case 274:
    case 290:
    case 292:
    case 298:
    case 299:
        return (arg0->unk_67C)[0x48];
    case 252:
    case 253:
    case 272:
    case 273:
        return (arg0->unk_67C)[2];
    case 271:
    case 296:
        return (arg0->unk_67C)[0xC];
    case 254:
        return (arg0->unk_67C)[7];
    case 255:
        return (arg0->animationRecords)[0x67A];
    case 281:
        return (arg0->animationRecords)[0x13D6];
    case 282:
    case 283:
    case 294:
        return (arg0->animationRecords)[0x13D2];
    case 256:
        return (arg0->unk_67C)[0x11];
    case 257:
    case 258:
    case 259:
        return (arg0->unk_67C)[0x16];
    case 260:
        return (arg0->unk_67C)[0x1B];
    case 261:
        return (arg0->unk_67C)[0x20];
    case 264:
        return (arg0->unk_67C)[0x25];
    case 265:
    case 266:
        return (arg0->unk_67C)[0x2A];
    case 267:
        return (arg0->unk_67C)[0x2F];
    case 268:
        return (arg0->unk_67C)[0x34];
    case 269:
    case 270:
    case 295:
        return (arg0->unk_67C)[0x39];
    case 291:
        return (arg0->unk_67C)[0x4D];
    default:
        return 0;
    }
}

s32 func_8411EE54(ActivePokemon *arg0) {
    return arg0->unk_661;
}

s32 func_8411EE5C(ActivePokemon *arg0) {
    return (u8)arg0->unk_628; // PORT: the low byte of the halfword (was the byte at 0x629)
}

s32 func_8411EE64(ActivePokemon *arg0) {
    return (u8)arg0->unk_62A; // PORT: the low byte of the halfword (was the byte at 0x62B)
}

s32 func_8411EE6C(ActivePokemon *arg0) {
    return (u8)arg0->unk_62C; // PORT: the low byte of the halfword (was the byte at 0x62D)
}

extern void func_84108E00(ActivePokemon *, s32);
void func_8411EE74(ActivePokemon *arg0) {
    s32 index;
    arg0->displayObject.unk_000.unk_01 &= 0xFFFE;
    index = func_8411E1F8(arg0);
    if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x10) & 7) != 0) {
        func_84108E00(arg0, 2);
    }
    index = func_8411E1F8(arg0);
    if (*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x10) == 0x20) {
        func_84108E00(arg0, 1);
    }
}

void func_8411EF08(ActivePokemon *arg0) {
    arg0->displayObject.unk_000.unk_01 |= 1;
}

void func_8411EF18(ActivePokemon *arg0) {
    arg0->displayObject.animType = 0;
}

void func_8411EF20(ActivePokemon *arg0) {
    arg0->displayObject.animType = 3;
}

// PORT: func_8411EF08 is declared by the port (merge)
extern ActivePokemon *func_8411E164(ActivePokemon *);
extern void func_8411EE74(ActivePokemon *);
void func_8411EF2C(ActivePokemon *arg0) {
    func_8411EF08((u8 *)arg0);
    func_8411EE74((u8 *)func_8411E164(arg0));
}

s32 func_8411EF5C(ActivePokemon *arg0) {
    return arg0->displayObject.modelId;
}

GfxImage *func_8411EF64(ActivePokemon *arg0) {
    if (arg0 == D_84191208) return D_84190414;
    return D_84190418;
}

#ifdef CC_CHECK
extern void func_8411E084(void *, void *);
#else
extern void func_8411E084(ActivePokemon *, f32 *);
#endif
// PORT: func_8411E1CC is declared by the port (merge)
f32 func_8411EF90(u8 *arg0) {
    f32 position[3]; // PORT: retail passed values - 1, so values[0] was the position's y
    f32 values[2];
    f32 temp_fv1;
    f32 var_fa0;
    func_8411E084((ActivePokemon *)arg0, position);
    values[0] = position[1];
    values[1] = position[2];
    temp_fv1 = func_8411E1CC(arg0) * 0.5f;
    var_fa0 = values[0] - temp_fv1;
    if (values[0] < temp_fv1) {
        var_fa0 = 0.0f;
    }
    return var_fa0;
}

void func_8411EFE4(ActivePokemon *arg0) {
    if (arg0 == D_84191208) {
        Vec3s_SetComponents((s16 *)&arg0->displayObject.unk_01E.x, 0, 0x4000, 0);
        arg0->displayObject.unk_024.y = arg0->unk_650;
        if (arg0->displayObject.modelId == 0xD0) {
            arg0->displayObject.unk_024.x = -325.0f;
        } else if (arg0->displayObject.modelId == 0x5F) {
            arg0->displayObject.unk_024.x = -225.0f;
        } else if (arg0->displayObject.modelId == 0x82) {
            arg0->displayObject.unk_024.x = -200.0f;
        } else if (arg0->displayObject.modelId == 0xF9) {
            arg0->displayObject.unk_024.x = -200.0f;
        } else if (arg0->displayObject.modelId == 0xFA) {
            arg0->displayObject.unk_024.x = -185.0f;
        } else if (arg0->displayObject.modelId == 3) {
            arg0->displayObject.unk_024.x = -185.0f;
        } else {
            arg0->displayObject.unk_024.x = -150.0f;
        }
        arg0->displayObject.unk_024.z = 0.0f;
    } else {
        Vec3s_SetComponents((s16 *)&arg0->displayObject.unk_01E.x, 0, -0x4000, 0);
        arg0->displayObject.unk_024.y = arg0->unk_650;
        if (arg0->displayObject.modelId == 0xD0) {
            arg0->displayObject.unk_024.x = 325.0f;
        } else if (arg0->displayObject.modelId == 0x5F) {
            arg0->displayObject.unk_024.x = 225.0f;
        } else if (arg0->displayObject.modelId == 0x82) {
            arg0->displayObject.unk_024.x = 200.0f;
        } else if (arg0->displayObject.modelId == 0xF9) {
            arg0->displayObject.unk_024.x = 200.0f;
        } else if (arg0->displayObject.modelId == 0xFA) {
            arg0->displayObject.unk_024.x = 185.0f;
        } else if (arg0->displayObject.modelId == 3) {
            arg0->displayObject.unk_024.x = 185.0f;
        } else {
            arg0->displayObject.unk_024.x = 150.0f;
        }
        arg0->displayObject.unk_024.z = 0.0f;
    }
    Port_ArenaStand(arg0 != D_84191208, &arg0->displayObject.unk_024.x); // PORT: an arena mod's place
}

/* mkdraft:func_8411F1AC begin */

// Writes an x offset to arg1[0] (negated when arg0 is D_84191208) chosen by the
// s16 at arg0+0x1A. Read as National Dex numbers, the special-cased values are
// 208 Steelix, 95 Onix, 130 Gyarados, 249 Lugia, 250 Ho-Oh and 3 Venusaur
// (inferred from the numbering; the field has no confirmed name).
void func_8411F1AC(ActivePokemon *arg0, f32 *arg1)
{
    s16 val;

    if (arg0 == (u8 *)D_84191208) {
        arg1[1] = arg0->unk_650;
        val = arg0->displayObject.modelId;

        if (val == 208) {
            arg1[0] = -325.0f;
        } else if (val == 95) {
            arg1[0] = -225.0f;
        } else if (val == 130) {
            arg1[0] = -200.0f;
        } else if (val == 249) {
            arg1[0] = -200.0f;
        } else if (val == 250) {
            arg1[0] = -185.0f;
        } else if (val == 3) {
            arg1[0] = -185.0f;
        } else {
            arg1[0] = -150.0f;
        }
        arg1[2] = 0.0f;
    } else {
        arg1[1] = arg0->unk_650;
        val = arg0->displayObject.modelId;

        if (val == 208) {
            arg1[0] = 325.0f;
        } else if (val == 95) {
            arg1[0] = 225.0f;
        } else if (val == 130) {
            arg1[0] = 200.0f;
        } else if (val == 249) {
            arg1[0] = 200.0f;
        } else if (val == 250) {
            arg1[0] = 185.0f;
        } else if (val == 3) {
            arg1[0] = 185.0f;
        } else {
            arg1[0] = 150.0f;
        }
        arg1[2] = 0.0f;
    }
    Port_ArenaStand(arg0 != D_84191208, arg1); // PORT: an arena mod's place
}
/* mkdraft:func_8411F1AC end */
