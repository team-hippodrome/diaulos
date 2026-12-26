#include "global.h"
#include "fragment79.h"

#include "moves.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8 func_8411E244(ActivePokemon *, s32);



void func_841086F0(arg0, arg1, arg2)
    s32 arg0;
    ActivePokemon *arg1;
    ActivePokemon *arg2;
{
    D_84190180 = arg0;
    D_84190184 = 1;
    D_84190194 = arg1;
    D_84190198 = arg1;
    D_8419019C = arg2;
    D_841901B8 = 0;
}

extern void func_841086F0();
extern u32 D_84190188;
// PORT: retail falls through to func_841086F0 with its own a0-a2 untouched; callers pass (move, user, target)
void func_84108728(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    func_841086F0(arg0, arg1, arg2);
    D_84190188 = 0;
}

extern void func_841086F0();
extern u32 D_84190188;

void func_8410874C(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    func_841086F0(arg0, arg1, arg2);
    D_84190194 = arg2;
    D_84190188 = 2;
    D_841901B8 = 1;
}
void func_8410878C(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    D_84190194 = arg2;
    D_84190188 = 2;
    D_841901B8 = 1;
}

void func_841089D8(s32 arg0);
void func_841087B8(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    if (((*(u8 *)((u8 *)(D_84193DD0) + (9))) & 7) == 1) {
        switch (arg0) {                             /* irregular */
        case 0x2D:
            func_8410874C(arg0, arg1, arg2);
            return;
        case 0x2F:
            func_8410874C(arg0, arg1, arg2);
            return;
        case 0x30:
            func_8410874C(arg0, arg1, arg2);
            return;
        case 0x5F:
            func_8410874C(arg0, arg1, arg2);
            return;
        case 0x67:
            func_8410874C(arg0, arg1, arg2);
            return;
        case 0xAD:
            func_8410874C(arg0, arg1, arg2);
            return;
        case 0x39:
            func_8410878C(arg0, arg1, arg2);
            return;
        case 0xC3:
            func_8410874C(arg0, arg1, arg2);
            return;
        default:
            func_841089D8(1);
            return;
        }
    } else {
        func_8410874C(arg0, arg1, arg2);
    }
}

extern u32 D_84190188;
extern u32 D_841901A8;
extern void func_841086F0();
// PORT: as func_84108728 (retail forwards its a0-a2 untouched)
void func_841088CC(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2) {
    func_841086F0(arg0, arg1, arg2);
    D_84190188 = 1;
    if (arg0 == 0x5B) {
        D_841901A8 = 1;
    }
}

void func_8410890C(s32 arg0, ActivePokemon *arg1) {
    D_8419018C = arg0;
    D_84190190 = 1;
    D_84190194 = arg1;
    if (arg0 == 0x12C) {
        D_841901A4 = 1;
    }
}

void func_84108940(void *arg0, s32 arg1) {
    u8 *p = (u8 *)&D_8418C958 + arg1 * 0xC;
    *(f32 *)((u8 *)arg0 + 0x0) = *(f32 *)(p + 0x0);
    *(f32 *)((u8 *)arg0 + 0x4) = *(f32 *)(p + 0x4);
    *(f32 *)((u8 *)arg0 + 0x8) = *(f32 *)(p + 0x8);
}

void func_84108974(s32 arg0) {
    s32 one = 1;
    if ((D_841901A8 != 0) && (arg0 == one) && (one == D_84190188) && (D_84190180 == DIG)) {
        func_8410890C(0x12D, D_84190194);
        D_841901A8 = 0;
    }
}

extern void func_841003AC(); extern void func_84109460(); extern void func_84108974(); void func_841089D8(s32 arg0){ func_84105E3C(); /* PORT: takes no argument */ func_841003AC(arg0); func_84109460(arg0); func_84108974(arg0); }

/* mkdraft:func_84108A10 begin */
extern float sqrtf(float value);

void func_84108A10(ActivePokemon *arg0)
{
  s32 var_s1;
  BattleParticle *var_s0;
  S1_unk_D_86002F58_004_000 *temp_v0;
  var_s0 = D_8418C950;
 var_s1 = 0; do { if (((var_s0->active != 0) && (func_84100054(var_s0, 0x10000) != 0)) && (arg0 == var_s0->owner)) { func_84100030(var_s0, 0x10080U); if (func_84100054(var_s0, 0x8000) != 0) { func_84100348(var_s0); if (1) { } if (1) { } if (1) { } if (1) { } if (1) { } if (1) { } temp_v0 = var_s0->model;
        if (temp_v0 != NULL)
        {
          temp_v0->unk_000.unk_01 = (u8) (temp_v0->unk_000.unk_01 & (~1));
        }
      }
    }
    var_s1 += 1;
    var_s0++;
  }
  while (var_s1 != 0x12C);
}
/* mkdraft:func_84108A10 end */

/* mkdraft:func_84108AF8 begin */
extern s32 func_8411E1F8(ActivePokemon *);


void func_84108AF8(ActivePokemon *arg0) {
    s32 index;
    BattleParticle *entry;
    BattleEffectLook *child;
    BattleEffectLook *object;
    u8 result;

    entry = D_8418C950;
    for (index = 0; index < 300; index++, entry++) {
        if ((entry->active != 0) && (func_84100054(entry, 0x10000) != 0) &&
            (entry->owner == arg0)) {
            result = 0;
            // Both locals read the descriptor's look (N64: entry+0x10, then +0x14).
            object = Port_ParticleLook(entry);
            child = Port_ParticleLook(entry);
            // D_84193DD0 + 16 is an array of 16-byte species records; element 0 is
            // the flag word tested here.
            if (((((u16 (*)[8])((D_84193DD0 + 16)))[func_8411E1F8(arg0)][0] & 7) != 0) &&
                (child != NULL)) {
                // Species 18 in the 7-mask case.
                if (child->modelId == 18) {
                    result = 1;
                }
            }
            if (((((u16 (*)[8])((D_84193DD0 + 16)))[func_8411E1F8(arg0)][0] == 0x20) &&
                 (object != NULL)) &&
                (object->modelId == 317)) {
                result = 1;
            }
            if (((((u16 (*)[8])((D_84193DD0 + 18)))[func_8411E1F8(arg0)][0] & 4) != 0) &&
                (object != NULL)) {
                // Species 211 in the 4-mask case.
                if (object->modelId == 211) {
                    result = 1;
                }
            }
            if (result == 0) {
                func_84100030(entry, 0x10080);
                if (func_84100054(entry, 0x8000) != 0) {
                    func_84100348(entry);
                    if (1) { } // karodo
                    if (entry->model != NULL) {
                        entry->model->unk_000.unk_01 &= ~1;
                    }
                }
            }
        }
    }
}
/* mkdraft:func_84108AF8 end */

/* mkdraft:func_84108CE8 begin */


void func_84108CE8(ActivePokemon *arg0) {
    BattleEffectLook *temp_v1;
    s32 var_s1;
    BattleParticle *var_s0;
    S1_unk_D_86002F58_004_000 *temp_v0_2;

    var_s0 = D_8418C950;
    for (var_s1 = 0; var_s1 != 0x12C; var_s0++) {
        if ((var_s0->active != 0) && (func_84100054(var_s0, 0x10000) != 0) && (arg0 == var_s0->owner) && ((temp_v1 = Port_ParticleLook(var_s0), (temp_v1 == NULL)) || (temp_v1->modelId != 0xD3))) {
            func_84100030(var_s0, 0x10080);
            if (func_84100054(var_s0, 0x8000) != 0) {
                func_84100348(var_s0);
                if (0) { } // karodo: empty block after the call; without it IDO colors the 0xC pointer v1 instead of v0
                temp_v0_2 = var_s0->model;
                if (temp_v0_2 != NULL) {
                    temp_v0_2->unk_000.unk_01 = (u8) (temp_v0_2->unk_000.unk_01 & ~1);
                }
            }
        }
        var_s1 += 1;
    }
}
/* mkdraft:func_84108CE8 end */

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


void func_84108E00(ActivePokemon *arg0, s32 arg1) {
    BattleEffectLook *look;
    s32 var_s1;
    BattleParticle *var_s0;

    var_s0 = D_8418C950;
    var_s1 = 0;
    do {
        if ((var_s0->active != 0) && (arg0 == var_s0->owner)) {
            look = Port_ParticleLook(var_s0);
            switch (arg1) {                         /* irregular */
            case 0:
                if ((look != NULL) && (look->modelId == 0xD3)) {
                    if (var_s0->model != NULL) {
                        var_s0->model->unk_000.unk_01 &= ~1;
                    }
                }
                break;
            case 1:
                if ((look != NULL) && (look->modelId == 0x13D)) {
                    if (var_s0->model != NULL) {
                        var_s0->model->unk_000.unk_01 &= ~1;
                    }
                }
                break;
            case 2:
                if ((look != NULL) && (look->modelId == 0x12)) {
                    func_84100020(var_s0, 0x100000);
                }
                break;
            }
        }
        var_s1 += 1;
        var_s0++;
    } while (var_s1 != 0x12C);
}
void func_84108F88(ActivePokemon *arg0, s32 arg1) {
    BattleParticle *record;
    BattleEffectLook *look;
    s32 found;
    s32 i;

    record = D_8418C950;
    found = 0;
    i = 0;
    do {
        if ((record->active != 0) && (record->owner == arg0)) {
            look = Port_ParticleLook(record);
            switch (arg1) {
                case 0:
                    if ((look != NULL) && (look->modelId == 211)) {
                        if (record->model != NULL) {
                            record->model->unk_000.unk_01 |= 1;
                            found = 1;
                        }
                    }
                    break;
                case 1:
                    if ((look != NULL) && (look->modelId == 317)) {
                        if (record->model != NULL) {
                            record->model->unk_000.unk_01 |= 1;
                            found = 1;
                        }
                    }
                    break;
                case 2:
                    if ((look != NULL) && (look->modelId == 18)) {
                        func_84100030(record, 0x100000);
                        found = 1;
                    }
                    break;
            }
        }
        i++;
        if (found) {
            return;
        }
        record++;
    } while (i != 300);
}

void func_84109118(s32 arg0) {
    BattleParticle *record;
    s32 i;
    s32 flag;

    record = D_8418C950;
    if (arg0 == 1) {
        func_84105E3C();
        func_8410890C(287, D_84190194);
        return;
    }
    flag = 0x40080;
    for (i = 0; i != 300; i++) {
        if (record->active != 0) {
            if (func_84100054(record, 0x40000) != 0) {
                func_84100030(record, flag);
            }
        }
        record++;
    }
}


void func_841091CC(void) {
    s32 index;

    D_841901B4 = 0;
    for (index = 0; index < 8; index++) {
        D_841901C0[index] = NULL;
        D_841901E0[index] = NULL;
    }
    D_841901AC = 0;
    D_841901B0 = 0;
}

/* mkdraft:func_8410922C begin */


void func_8410922C(s32 arg0) {
    D_84183700[arg0](arg0);
    if (*(s8 *)((u8 *)&D_841901B4 + 0) >= 8) {
        D_841901B4 = 0;
    }
    // FAKE: dead address comparison forces IDO to materialize the destination base with `la`
    // (lui+addiu+addu) while the source load stays folded (lui %hi + addu + lw %lo); without
    // this line the store folds too and the function is 34 instructions (score 955).
    if (&D_841901C0[*(s8 *)((u8 *)&D_841901B4 + 0)] == NULL) {
    }
    D_841901C0[*(s8 *)((u8 *)&D_841901B4 + 0)] = D_84183778[arg0];
    D_841901E0[*(s8 *)((u8 *)&D_841901B4 + 0)] = D_841837F0[arg0];
    *(s8 *)((u8 *)&D_841901B4 + 0) += 1;
}
/* mkdraft:func_8410922C end */

/* mkdraft:func_841092B8 begin */
void func_841092B8(void* arg0) {
    extern void Port_MoveShow_Tick(void);
    s32 i;

    Port_MoveShow_Tick();

    for (i = 0; i < 8; i++) {
        if ((D_841901C0[i] != NULL) && (D_841901C0[i]() != 0)) {
            D_841901C0[i] = NULL;
            D_841901E0[i] = NULL;
        }
    }
}
/* mkdraft:func_841092B8 end */

/* mkdraft:func_8410933C begin */
void func_8410933C(void* arg0) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (D_841901E0[i] != NULL) {
            D_841901E0[i]();
        }
    }
}
/* mkdraft:func_8410933C end */

void func_84109394(void) {
    s32 i;

    D_841901B4 = 0;
    for (i = 0; i < 8; i++) {
        D_841901C0[i] = NULL;
        D_841901E0[i] = NULL;
    }
}

void func_841093E8(void) {
    s32 var_v0;

    D_841901B4 = 0;
    for (var_v0 = 0; var_v0 < 8; var_v0++) {
        D_841901C0[var_v0] = NULL;
        D_841901E0[var_v0] = NULL;
    }
    D_841901AC = 0;
    D_841901B0 = 0;
    func_84156820();
}

void func_84109460(s32 arg0) {
    if (arg0 == 0) {
        if (D_841901AC == 0) {
            func_84109394();
        }
    } else {
        func_841093E8();
    }
}

extern S1_unk_D_86002F34_00C *D_84190090;
S1_unk_D_86002F34_00C *func_841094A4(void) { // PORT: a pointer (was u32)
    return D_84190090;
}

extern s32 func_8411EF5C(ActivePokemon *arg0);
s32 BattleAnim_GetSecondaryOwnerSpecies(void) {
    // PORT: the decomp sync's merge lost this body (func_8411EF5C is declared by the port)
    return func_8411EF5C(D_84190198);
}

void func_841094D4(u32 arg0) {
    D_841901B0 = arg0;
}

u32 func_841094E0(void) {
    return D_841901B0;
}

u32 func_841094EC(void) {
    return D_841901B8;
}

extern u32 func_8411EE54(ActivePokemon *arg0);
f32 func_841094F8(void) {
    f32 var_ft1;
    u32 temp_v0;

    temp_v0 = func_8411EE54((u8 *) D_84190194);
    var_ft1 = (f32) temp_v0;
    return var_ft1 * D_84188E20;
}

f32 func_84109544(void) {
    f32 var_ft1;
    u32 temp_v0;

    temp_v0 = func_8411EE54(D_84190198);
    var_ft1 = (f32) temp_v0;
    return var_ft1 * D_84188E24;
}

f32 func_84109590(void) {
    f32 var_ft1;
    u32 temp_v0;

    temp_v0 = func_8411EE54(D_8419019C);
    var_ft1 = (f32) temp_v0;
    return var_ft1 * D_84188E28;
}

extern u8 func_8411E358(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
f32 func_841095DC(void) {
    f32 var_ft1;
    u32 temp_v0;

    temp_v0 = func_8411E358(D_84190194, D_8419018C);
    var_ft1 = (f32) temp_v0;
    return var_ft1 * D_84188E2C;
}

extern Vec3f *ParticleMath_RotateVec3fY(Vec3f *, Vec3f, Vec3s);
extern s32 func_8411EE5C(ActivePokemon *arg0);
extern s32 func_8411EE64(ActivePokemon *arg0);
extern s32 func_8411EE6C(ActivePokemon *arg0);
void func_84109630(ActivePokemon *arg0, Vec3f *pos) {
    Vec3f offset;
    Vec3f rotated;

    offset.x = (s8)func_8411EE5C(arg0);
    offset.y = (s8)func_8411EE64(arg0);
    offset.z = (s8)func_8411EE6C(arg0);
    ParticleMath_RotateVec3fY(&rotated, offset, *(Vec3s *)&arg0->displayObject.unk_01E.x);
    pos->x += rotated.x;
    pos->y += rotated.y;
    pos->z += rotated.z;
}

extern S1_Vec3f *GeoRender_FindAnchorPosition(u8 *, s16, S1_Vec3f *); // PORT: as in 229E0.h
s32 func_8411E21C(ActivePokemon *arg0);
extern void func_8411DCCC(ActivePokemon *arg0, f32 *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
void func_8410971C(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    if (GeoRender_FindAnchorPosition((u8 *)D_84190194, func_8411E21C(D_84190194), (S1_Vec3f *)arg0) == 0) {
        func_8411DCCC(D_84190194, arg0);
    }
    func_84109630(D_84190194, arg0);
}

void func_84109780(void *position) {
    if (GeoRender_FindAnchorPosition((u8 *)D_84190198, func_8411E21C(D_84190198), (S1_Vec3f *)position) == 0) {
        func_8411DCCC(D_84190198, position);
    }
    func_84109630(D_84190198, position);
}

extern s32 func_8411E22C(ActivePokemon *);
s32 func_841097E4(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    if (GeoRender_FindAnchorPosition((u8 *)D_8419019C, func_8411E22C(D_8419019C), (S1_Vec3f *)arg0) == 0) {
        func_8411DCCC(D_8419019C, arg0);
    }
    func_84109630(D_8419019C, arg0);
}

void func_84109848(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    func_8411DCCC(D_84190194, arg0);
    func_84109630(D_84190194, arg0);
}

void func_84109884(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    func_8411DCCC(D_84190198, arg0);
    func_84109630(D_84190198, arg0);
}

void func_841098C0(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    func_8411DCCC(D_8419019C, arg0);
    func_84109630(D_8419019C, arg0);
}

/* mkdraft:func_841098FC begin */

extern f32 func_8411E1BC(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
extern s32 func_8411E1F8(ActivePokemon *);


void func_841098FC(Vec3f *arg0) {
    if (GeoRender_FindAnchorPosition((u8 *)D_8419019C, func_8411E22C(D_8419019C), (S1_Vec3f *)arg0) == 0) {
        arg0->x = D_8419019C->displayObject.unk_024.x;
        arg0->z = D_8419019C->displayObject.unk_024.z;
    }
    arg0->y = D_8419019C->displayObject.unk_024.y + func_8411E1BC(D_8419019C);
    func_84109630(D_8419019C, arg0);
    if (((u16 (*)[8])D_84193DD0)[func_8411E1F8(D_8419019C)][9] & 4) {
        arg0->z = 0.0f;
        if (arg0->y >= 30.0f) {
            arg0->y = 30.0f;
        }
    }
    if (arg0->y < 0.0f) {
        arg0->y = 0.0f;
    } else if (arg0->y > 200.0f) {
        arg0->y = 200.0f;
    }
}
/* mkdraft:func_841098FC end */

extern u8 func_8411E46C(ActivePokemon *, s32);
extern u8 func_8411E580(ActivePokemon *, s32);
extern u8 func_8411ED40(ActivePokemon *, s32);
void func_84109A18(ActivePokemon *arg0, Vec3f *pos) {
    Vec3f offset;
    Vec3f rotated;

    offset.x = (s8)func_8411E46C(arg0, D_8419018C);
    offset.y = (s8)func_8411E580(arg0, D_8419018C);
    offset.z = (s8)func_8411ED40(arg0, D_8419018C);
    ParticleMath_RotateVec3fY(&rotated, offset, arg0->displayObject.unk_01E);
    pos->x += rotated.x;
    pos->y += rotated.y;
    pos->z += rotated.z;
}

void func_84109B1C(Vec3f *arg0) /* PORT: a pointer (was s32) */ {
    if (GeoRender_FindAnchorPosition((u8 *)D_84190194, func_8411E244(D_84190194, D_8419018C), (S1_Vec3f *)arg0) == 0) {
        func_8411DCCC(D_84190194, arg0);
    }
    func_84109A18(D_84190194, arg0);
}


// OwnerLinkedFourStream_Start passes position by value and consumes a particle handle.
//@src/fragments/79/fragment79_3D4060.c
//!bug Retail stub falls through without defining its return value.
u8 *func_84109B88(Vec3f position, u8 kind) {
}

void func_84109B9C(u8 *arg0) {}

void func_84109BA4(u8 *particle, Vec3f position) {
}
