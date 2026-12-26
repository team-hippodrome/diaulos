#include "global.h"
#include "fragment79.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 ParticleMath_HasBits(s32*, s32);



void func_84105CA0(u8 *arg0) {}

void func_84105CA8(void) {
}

void func_84105CB0(u8 *arg0) {}

void func_84105CB8(u8 *arg0) {}

void func_84105CC0(u8 *arg0) {}

void func_84105CC8(void) {}
void func_84105CC8_padding(void) {}
void func_84105CC8_padding2(void) {}
void func_84105CC8_padding3(void) {}

void func_84105CE8(void) {
}

void func_84105CF0(void) {
}

void func_84105CF8(u8 *arg0) {}

// PORT: main_pool_alloc is declared in main_pool.h
void func_84105D00(void) {
    D_84190150 = main_pool_alloc(64 * sizeof(BattleEffectSpawn), 0); // PORT: typed entries (was 0x300 bytes)
    _bzero(D_84190150, 64 * sizeof(BattleEffectSpawn));
    D_84190154 = 0;
}

BattleEffectSpawn *func_84105D40(void) {
    s32 i;
    s32 index;
    BattleEffectSpawn *ptr;
    index = D_84190154;
    ptr = &D_84190150[index]; // PORT: typed (was index * 0xC)
    for (i = 0; i < 0x40; i++) {
        if ((ptr->flags & 1) == 0) break;
        index++;
        if (index >= 0x40) {
            index = 0;
            ptr = D_84190150;
        } else ptr++;
    }
    if (i >= 0x40) ptr = NULL;
    else {
        D_84190154 = index + 1;
        if (D_84190154 >= 0x40) D_84190154 = 0;
    }
    return ptr;
}

BattleEffectSpawn *func_84105DD0(void) {
    BattleEffectSpawn *entry;

    entry = func_84105D40();
    if (entry != NULL) {
        entry->flags = 0;
        entry->delay = 0;
        entry->period = 0;
        entry->done = 0;
        entry->repeat = 1;
        entry->flags = 0; // FAKE: repeated clear before the flag is set
        entry->source = NULL;
        entry->portTint = 0;
        entry->flags |= 1;
    }
    return entry;
}

void func_84105E20(BattleEffectSpawn *arg0)
{
  arg0->repeat = 0;
  arg0->flags = 0;
  arg0->period = 0;
  arg0->delay = 0;
  arg0->done = ((s8) arg0->repeat) & 0xFF;
}

void func_84105E3C(void) {
    BattleEffectSpawn *ptr = D_84190150;
    s32 i = 0;
    while (i != 0x40) {
        if (ptr->flags & 1) {
            func_84105E20(ptr);
        }
        i++;
        ptr++;
    }
}

extern s32 ParticleMath_RandomRange(s32 arg0);
extern s32 ParticleMath_RandomSigned(s32 arg0);
s16 func_84105E9C(s16 sign, u16 range) {
    s32 limit;

    if (!range) {
        return 0;
    } else {
        limit = range;
        if (range == 0xFFFF) {
            limit = 0x10000;
        }
        if (sign == 0) {
            return ParticleMath_RandomRange(limit);
        } else {
            return ParticleMath_RandomSigned(limit);
        }
    }
}

extern Vec3f *ParticleMath_RotateVec3fY(Vec3f *, Vec3f, Vec3s);
void func_84105F10(Vec3f *pos, Vec3f velocity, f32 scale) {
    Vec3f rotated;

    ParticleMath_RotateVec3fY(&rotated, velocity, *(Vec3s *)&D_84190194->displayObject.unk_01E.x);
    pos->x += rotated.x * scale;
    pos->y += rotated.y * scale;
    pos->z += rotated.z * scale;
}


extern s32 ParticleMath_RandomRange(s32 arg0);
extern f32 D_80087E50[];
extern f32 D_80088E50[];

// Writes a three-component velocity to arg0. Modes 0 and 1 store
// func_84105E9C offsets drawn from range.x, range.y and range.z. Modes 2, 3 and
// 5 scale the unit direction of the Euler angles at arg4 + 0x6A/0x6C/0x6E by
// ParticleMath_RandomRange(range.x) + range.y; modes 2 and 3 rotate about all
// three axes (D_80087E50 holds sine, D_80088E50 cosine of angle >> 4), while
// mode 5 uses the x angle only.


void func_84105FC8(f32 *arg0, s16 arg1, ParticleEulerRange range, BattleParticle *arg4) {
    f32 temp;

    if (arg1 == 0) {
        arg0[0] = func_84105E9C(0, range.x);
        arg0[1] = func_84105E9C(0, range.y);
        arg0[2] = func_84105E9C(0, range.z);
        return;
    }
    if (arg1 == 1) {
        arg0[0] = func_84105E9C(1, range.x);
        arg0[1] = func_84105E9C(1, range.y);
        arg0[2] = func_84105E9C(1, range.z);
        return;
    }
    if (arg1 == 2) {
        temp = (f32)(u32)(ParticleMath_RandomRange(range.x) + range.y);
        arg0[0] = (D_80087E50[(u16)arg4->rotation.x >> 4] * D_80088E50[(u16)arg4->rotation.y >> 4] *
                       D_80087E50[(u16)arg4->rotation.z >> 4] +
                   D_80088E50[(u16)arg4->rotation.x >> 4] * D_80087E50[(u16)arg4->rotation.y >> 4]) * temp;
        arg0[1] = (-temp * D_80087E50[(u16)arg4->rotation.x >> 4]) * D_80088E50[(u16)arg4->rotation.z >> 4];
        arg0[2] = (D_80088E50[(u16)arg4->rotation.x >> 4] * D_80088E50[(u16)arg4->rotation.y >> 4] -
                   (D_80087E50[(u16)arg4->rotation.x >> 4] * D_80087E50[(u16)arg4->rotation.y >> 4]) * D_80087E50[(u16)arg4->rotation.z >> 4]) * temp;
        return;
    }
    if (arg1 == 3) {
        temp = (f32)(u32)(ParticleMath_RandomRange(range.x) + range.y);
        arg0[0] = (D_80087E50[(u16)arg4->rotation.x >> 4] * D_80088E50[(u16)arg4->rotation.y >> 4] *
                       D_80087E50[(u16)arg4->rotation.z >> 4] +
                   D_80088E50[(u16)arg4->rotation.x >> 4] * D_80087E50[(u16)arg4->rotation.y >> 4]) * temp;
        arg0[1] = (-temp * D_80087E50[(u16)arg4->rotation.x >> 4]) * D_80088E50[(u16)arg4->rotation.z >> 4];
        arg0[2] = (D_80088E50[(u16)arg4->rotation.x >> 4] * D_80088E50[(u16)arg4->rotation.y >> 4] -
                   (D_80087E50[(u16)arg4->rotation.x >> 4] * D_80087E50[(u16)arg4->rotation.y >> 4]) * D_80087E50[(u16)arg4->rotation.z >> 4]) * temp;
        return;
    }
    if (arg1 == 5) {
        temp = (f32)(u32)(ParticleMath_RandomRange(range.x) + range.y);
        arg0[0] = D_80087E50[(u16)arg4->rotation.x >> 4] * temp;
        arg0[1] = D_80088E50[(u16)arg4->rotation.x >> 4] * temp;
        arg0[2] = 0.0f;
    }
}


// Adds func_84105E9C offsets to rect's first three halfwords: mode 0 draws them
// with sign 0 (ParticleMath_RandomRange), mode 1 with sign 1
// (ParticleMath_RandomSigned), and mode 4 adds the offsets cached in
// D_84190158, redrawing them with sign 0 first when keep is 0.
void func_841063D8(s16 *rect, s16 mode, RectJitterRange range, s16 keep) {
    if (mode == 0) {
        rect[0] += func_84105E9C(0, range.x);
        rect[1] += func_84105E9C(0, range.y);
        rect[2] += func_84105E9C(0, range.width);
    } else if (mode == 1) {
        rect[0] += func_84105E9C(1, range.x);
        rect[1] += func_84105E9C(1, range.y);
        rect[2] += func_84105E9C(1, range.width);
    } else if (mode == 4) {
        if (keep == 0) {
            D_84190158[0] = func_84105E9C(0, range.x);
            D_84190158[1] = func_84105E9C(0, range.y);
            D_84190158[2] = func_84105E9C(0, range.width);
        }
        rect[0] += D_84190158[0];
        rect[1] += D_84190158[1];
        rect[2] += D_84190158[2];
    }
}

s16 func_84106540(BattleEffectSpawn *arg0, BattleEffectEmitter *arg1, u16 arg2, unsigned long arg3) {
    s16 result;

    switch (arg2) {
        case 1:
            result = 0;
            break;
        case 2:
            result = (arg1->count * arg0->done) + arg3;
            break;
        case 3:
            result = arg3;
            break;
        case 4:
            result = arg3;
            break;
        case 5:
            result = (arg1->count * arg0->done) + arg3;
            break;
        case 6:
            result = arg0->done;
            break;
        default:
            result = 0;
            break;
    }
    return result;
}

void func_841065E0(f32 *arg0, BattleEffectDrift *arg1, s16 *arg2, s16 arg3, f32 arg4) {
    BattleEffectDrift *p;

    p = arg1;
    if (p != NULL) {
        if (p->unk_00 == 1) {
            if (arg3 == 0) {
                *arg2 = func_84105E9C(1, p->unk_0C);
            }
        } else {
            *arg2 = func_84105E9C(1, p->unk_0C);
        }
        *arg0 += (f32)(p->unk_06 + *arg2) * arg4;
    }
}

void func_8410668C(BattleParticle *arg0) {
    BattleParticle *record;
    BattleParticle *found;
    s32 i;

    record = D_8418C950;
    found = NULL;
    i = 0;
    do {
        // FAKE: comma expression around the second 0x10 load; diff score 15 without it.
        if ((record->active != 0) && (record->descriptor != NULL) &&
            (ParticleMath_HasBits(&(0, (BattleEffectEmitter *)record->descriptor)->flags, 0x400000) != 0)) {
            if (func_84100054(record, 2) != 0) {
                if (func_84100054(arg0, 2) != 0) {
                    found = record;
                    break;
                }
            } else if (func_84100074(arg0, 2) != 0) {
                found = record;
                break;
            }
        }
        i++;
        record++;
    } while (i != 300);

    if (found != NULL) {
        arg0->origin.x += found->position.x;
        arg0->origin.y += found->position.y;
        arg0->origin.z += found->position.z;
    }
}

s32 ParticleMath_LacksBits();
extern void fragment27_main(u32 *, u32);


void func_8410679C(BattleParticle *arg0, BattleEffectSpawn *arg1, u32 arg2, f32 arg3)
{
  BattleEffectEmitter *root;
  BattleEffectShapeSet *shape;
  u16 index;
  u16 scale;
  Vec3f vel;
  Vec3f padA;
  s16 *c0;
  Vec3s *c1;
  Vec3s *c2;
  s16 *c3;
  root = arg1->source;
  shape = root->shape;
  if (shape == NULL)
  {
    return;
  }

  c0 = (s16 *)shape->scales;
  if (shape->scales != NULL)
  {
    index = shape->selectors & 0xF;
    scale = func_84106540(arg1, root, index, arg2);
    arg0->shapeIndex = scale;
 do { } while (0);
    c0 += ((u8) scale) * 4;
    arg0->unk_80 = c0[3];
    arg0->size = ((f32) c0[0]) * 0.001f;
  }

  c1 = shape->rotations;
  if (shape->rotations != NULL)
  {
    index = (shape->selectors >> 4) & 0xF;
    scale = func_84106540(arg1, root, index, arg2);
    if ((index == 4) || (index == 5))
    {
      arg0->rotation.x += c1->x * scale;
      arg0->rotation.y += c1->y * scale;
      arg0->rotation.z += c1->z * scale;
    }
    else
    {
      c1 += scale;
      arg0->rotation.x += c1->x;
      arg0->rotation.y += c1->y;
      arg0->rotation.z += c1->z;
    }
  }
  c2 = shape->offsets;
  if (shape->offsets != NULL)
  {
    if ((root->flags & 1) == 0)
    {
      index = (shape->selectors >> 8) & 0xF;
      c2 += func_84106540(arg1, root, index, arg2);
      if (func_84100074(arg0, 0x2000))
      {
        vel.x = c2->x;
        vel.y = c2->y;
        vel.z = c2->z;
        func_84105F10(&arg0->origin, vel, arg3);
      }
      else
      {
        arg0->origin.x += (f32) c2->x;
        arg0->origin.y += (f32) c2->y;
      }
    }
  }
  c3 = shape->alphas;
  if (shape->alphas != NULL)
  {
    index = (shape->selectors >> 12) & 0xF;
    c3 += func_84106540(arg1, root, index, arg2);
    arg0->primA = *c3;
    if (ParticleMath_LacksBits(&root->flags, 0x200) || ParticleMath_HasBits(&root->flags, 0x800))
    {
      fragment27_main(&arg0->flags, 0x10);
    }
  }
}

void func_84106AC4(BattleParticle *arg0, BattleEffectEmitter *arg1, s32 arg2, f32 arg3) {
    extern s16 D_84190160[2], D_84190164;
    Vec3f velocity;
    BattleEffectSpawnSet *spawn;
    s32 tmp;

    spawn = arg1->spawn;
    if (spawn == NULL) return;
    if (spawn->count != NULL) {
        BattleEffectCount *range = spawn->count;
        func_84100020(arg0, 0x800);
        if (range->mode == 1) arg0->unk_81 = range->value * arg2 + 1;
        else if (range->mode == 2) arg0->unk_81 = arg2 % range->value + 1;
        else if (range->mode == 3) arg0->unk_81 = ParticleMath_RandomRange(range->value);
        else arg0->unk_81 = range->value;
    }
    {
        BattleEffectPlacement *motion_cfg = spawn->placement;
        if (motion_cfg != NULL) {
            BattleEffectJitter *jitter = motion_cfg->jitter;
            if (jitter != NULL) {
                func_841063D8(&arg0->rotation.x, jitter->mode, jitter->range, arg2);
            }
            {
                BattleEffectEuler *euler = spawn->placement->euler;
                if (euler != NULL) {
                    func_84105FC8(&velocity.x, euler->mode, euler->range, arg0);
                    func_84105F10(&arg0->origin, velocity, arg3);
                }
            }
        }
    }
    if (spawn->size != NULL) {
        BattleEffectTrack *lifetime = *spawn->size;
        if (lifetime != NULL) {
            if (lifetime->unk_08 != 0) {
                tmp = lifetime->unk_08;
                arg0->sizeScale = lifetime->unk_0A + ParticleMath_RandomSigned(tmp);
            } else {
                arg0->sizeScale = 1000;
            }
        }
    }
    if (spawn->motion == NULL) return;
    if (spawn->motion->dynamics != NULL) {
        BattleEffectTrack *size_range;
        BattleEffectSpeed *scale = spawn->motion->dynamics->speed;
        if (scale != NULL) {
            if (scale->track != NULL) {
                size_range = scale->track;
                if (size_range->unk_08 != 0) {
                    tmp = size_range->unk_08;
                    arg0->speedScale = size_range->unk_0A + ParticleMath_RandomSigned(tmp);
                } else {
                    arg0->speedScale = 100;
                }
            } else {
                if (scale->ramp != NULL) {
                    BattleEffectRamp *ramp = scale->ramp;
                    tmp = ramp->unk_00;
                    if (tmp == 1) {
                        arg0->speed = ramp->unk_04 * 0.01f;
                        if (ramp->unk_0A != 0) {
                            tmp = ramp->unk_0A;
                            arg0->speed += 0.01f * (f32)(u32)ParticleMath_RandomRange(tmp);
                        }
                    } else if (tmp == 2) {
                        arg0->speed = ramp->unk_04 * 0.01f;
                        if (ramp->unk_0A != 0) {
                            arg0->speed += (0.01f * ramp->unk_0A) * arg2;
                        }
                    }
                }
            }
        }
    }
    {
        BattleEffectDrift *(*axes)[3];
        if (spawn->motion->drift != NULL) {
            axes = spawn->motion->drift;
            func_841065E0(&arg0->offset.x, (*axes)[0], &D_84190160[0], arg2, arg3);
            func_841065E0(&arg0->offset.y, (*axes)[1], &D_84190160[1], arg2, arg3);
            func_841065E0(&arg0->offset.z, (*axes)[2], &D_84190164, arg2, arg3);
        }
    }
    if (spawn->motion->dynamics != NULL) {
        if (spawn->motion->dynamics->rise != NULL) {
            tmp = spawn->motion->dynamics->rise->unk_02;
            if (tmp != 0) {
                arg0->heightPercent = spawn->motion->dynamics->rise->unk_03 + ParticleMath_RandomSigned(tmp);
            } else {
                arg0->heightPercent = 100;
            }
        }
    }
}

extern void fragment27_main(u32 *, u32);


void func_84106F34(BattleParticle *arg0, BattleEffectEmitter *arg1) {
    BattleEffectLook *look = arg1->look;

    if (look != NULL) {
        if (look->colors != NULL) {
            if (look->colors->prim != NULL) {
                arg0->primR = look->colors->prim[0];
                arg0->primG = look->colors->prim[1];
                arg0->primB = look->colors->prim[2];
                arg0->primA = look->colors->prim[3];
                fragment27_main(&arg0->flags, 4);
                if (ParticleMath_LacksBits(&arg1->flags, 0x200) || ParticleMath_HasBits((s32 *)&arg1->flags, 0x800)) {
                    fragment27_main(&arg0->flags, 0x10);
                }
            }
            if (look->colors->env != NULL) {
                arg0->envR = look->colors->env[0];
                arg0->envG = look->colors->env[1];
                arg0->envB = look->colors->env[2];
                arg0->envA = look->colors->env[3];
                fragment27_main(&arg0->flags, 0x28);
            }
        }
        if (look->fade == NULL) {
            return;
        }
        if (look->fade->fadeOut == NULL) {
            return;
        }
        // The N64 writes these four bytes from particle 0x87: alpha and the three bytes after it.
        arg0->primA = look->fade->fadeOut[0];
        arg0->unk_88 = look->fade->fadeOut[1];
        arg0->unk_89 = look->fade->fadeOut[2];
        arg0->unk_8A = look->fade->fadeOut[3];
        if (ParticleMath_LacksBits(&arg1->flags, 0x200) || ParticleMath_HasBits((s32 *)&arg1->flags, 0x800)) {
            fragment27_main(&arg0->flags, 0x10);
        }
        if (ParticleMath_HasBits((s32 *)&arg1->flags, 0x1000)) {
            arg0->envA = look->fade->fadeOut[0];
            arg0->unk_8F = look->fade->fadeOut[1];
            arg0->unk_90 = look->fade->fadeOut[2];
            arg0->unk_91 = look->fade->fadeOut[3];
            fragment27_main(&arg0->flags, 0x20);
        }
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


void func_84107170(BattleEffectSpawn *arg0, BattleParticle *arg1) {
    BattleEffectEmitter *temp_s1;

    temp_s1 = arg0->source;
    arg1->descriptor = temp_s1;
    arg1->mode = arg0->kind;
    arg1->moveId = arg0->moveId;
    arg1->portTint = arg0->portTint;
    arg1->owner = D_84190194; // PORT: a host pointer (was stored as 32 bits)
    if (temp_s1->flags & 0x10) {
        func_84100020(arg1, 1);
    }
    if (temp_s1->flags & 0x400) {
        func_84100020(arg1, 0x40);
    }
    if (temp_s1->flags & 8) {
        func_84100020(arg1, 0x200);
    }
    if (temp_s1->flags & 0x20000000) {
        func_84100020(arg1, 0x10000);
    }
    if (temp_s1->flags & 4) {
        func_84100020(arg1, 0x100);
    }
    if (temp_s1->flags & 0x100) {
        func_84100020(arg1, 0x400);
    }
    if (temp_s1->flags & 0x10000000) {
        func_84100020(arg1, 0x20000);
    }
    if (temp_s1->flags & 0x08000000) {
        func_84100020(arg1, 0x8000);
    }
    if (temp_s1->flags & 0x80000000) {
        func_84100020(arg1, 0x40000);
    }
    if (temp_s1->flags2 & 4) {
        func_84100020(arg1, 0x80000);
        D_841901A4 = 0;
    }
}

/* mkdraft:func_841072BC begin */
extern s32 ParticleMath_LacksBits(void *arg0, s32 arg1);
extern u8 func_8411E358(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern u8 func_8411E46C(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern u8 func_8411E580(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern u8 func_8411ED40(ActivePokemon *arg0, s32 arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern u32 func_8411EE54(ActivePokemon *arg0);
extern s32 func_8411EE5C(ActivePokemon *arg0);
extern s32 func_8411EE64(ActivePokemon *arg0);
extern s32 func_8411EE6C(ActivePokemon *arg0);


void func_841072BC(BattleEffectSpawn *root, s32 mode, s32 updateFlag) {
    BattleEffectEmitter *child;
    BattleParticle *node;
    Vec3f offset;
    Vec3f rotated;
    s32 index;
    f32 scale;

    child = root->source;
    if (child != NULL) {
        for (index = 0; index < child->count; index++) {
            node = func_84100328();
            if (node == NULL) {
                break;
            }
            func_84107170(root, node);
            node->side = mode;
            if (updateFlag) {
                func_84100020(node, 2);
            }
            node->rotation.y = D_84190194->displayObject.unk_01E.y;
            if (child->flags & 0x80) {
                scale = 1.0f;
            } else if (child->flags & 8) {
                scale = (f32)func_8411E358(D_84190194, (u16)root->moveId) * 0.01f;
            } else {
                scale = (f32)func_8411EE54(D_84190194) * 0.01f;
            }
            if (ParticleMath_LacksBits(&child->flags, 0x800020)) {
                if (ParticleMath_LacksBits(&child->flags, 8)) {
                    offset.x = (f32)(s8)func_8411EE5C(D_84190194);
                    offset.y = (f32)(s8)func_8411EE64(D_84190194);
                    offset.z = (f32)(s8)func_8411EE6C(D_84190194);
                } else {
                    offset.x = (f32)(s8)func_8411E46C(D_84190194, (u16)root->moveId);
                    offset.y = (f32)(s8)func_8411E580(D_84190194, (u16)root->moveId);
                    offset.z = (f32)(s8)func_8411ED40(D_84190194, (u16)root->moveId);
                }
                ParticleMath_RotateVec3fY(&rotated, offset,
                    *(Vec3s *)&D_84190194->displayObject.unk_01E.x);
                node->origin.x += rotated.x;
                node->origin.y += rotated.y;
                node->origin.z += rotated.z;
            }
            func_8410679C(node, root, index, scale);
            func_84106AC4(node, child, index, scale);
            node->scale = node->size * scale;
            func_84106F34(node, child);
            if (child->look != NULL) {
                if (root->kind == 0) {
                    if (child->look->modelId != 0) {
                        if (ParticleMath_HasBits(&child->flags, 1)) {
                            func_84104D28(root, node, 0xFF);
                        } else if (!func_84104D28(root, node, mode)) {
                            func_84100350(node);
                        }
                        if (func_84100054(node, 0x800)) {
                            node->model->unk_000.unk_01 &= ~1;
                            if (child->look->animId != 0) {
                                node->model->unk_000.unk_02 &= ~0x20;
                            }
                        }
                    }
                } else {
                    func_84100020(node, 0x1000);
                    if (ParticleMath_LacksBits(&child->flags, 0x800000)) {
                        func_84104A00(node);
                    } else {
                        func_8410668C(node);
                    }
                }
            }
        }
    }
}
/* mkdraft:func_841072BC end */

void func_841076B8(BattleEffectSpawn *root) {
    BattleEffectEmitter *child;
    BattleParticle *node;
    s32 index;

    child = root->source;
    if (child != NULL) {
        for (index = 0; index < child->count; index++) {
            node = func_84100328();
            if (node == NULL) {
                break;
            }
            func_84107170(root, node);
            func_84100020(node, 0x3000);
            func_8410679C(node, root, index, 1.0f);
            func_84106AC4(node, child, index, 1.0f);
            node->offset.x = 160.0f;
            node->scale = node->size;
            node->offset.y = 120.0f;
            node->position.x += node->origin.x + 160.0f;
            node->position.y += node->origin.y + 120.0f;
            func_84106F34(node, child);
        }
    }
}

s32 func_841077E8(BattleEffectSpawn *arg0) {
    BattleParticle *obj;

    if (arg0->source != NULL) {
        obj = func_84100328();
        if (obj == NULL) {
            return 0;
        }
        obj->mode = arg0->kind;
        obj->descriptor = arg0->source;
    }
    return 0;
}

extern void fragment27_main(u32 *, u32);
s32 func_84107838(BattleEffectSpawn *arg0) {
    BattleParticle *obj;

    if (arg0->source != NULL) {
        obj = func_84100328();
        if (obj == NULL) {
            return -1;
        }
        fragment27_main(&obj->flags, 8);
        fragment27_main(&obj->flags, 0x20);
        obj->descriptor = arg0->source;
        obj->mode = arg0->kind;
        func_84104F54(obj);
    }
    return 0;
}

s32 func_841078B8(BattleEffectSpawn *arg0) {
    BattleParticle *obj;

    if (arg0->source != NULL) {
        obj = func_84100328();
        if (obj == NULL) {
            return -1;
        }
        fragment27_main(&obj->flags, 0x7028);
        obj->descriptor = arg0->source;
        obj->mode = arg0->kind;
        obj->offset.x = 160.0f;
        obj->offset.y = 120.0f;
        obj->position.x = 160.0f;
        obj->position.y = 120.0f;
    }
    return 0;
}

s32 func_84107948(BattleEffectSpawn *arg0) {
    BattleParticle *obj;

    if (arg0->source != NULL) {
        obj = func_84100328();
        if (obj == NULL) {
            return 0;
        }
        obj->mode = arg0->kind;
        obj->descriptor = arg0->source;
    }
    return 0;
}

extern s32 func_8411E21C(ActivePokemon *arg0);
extern s32 func_8411E224(ActivePokemon *arg0);
extern u8 func_8411E244(ActivePokemon *arg0, s32 arg1);

// Queries an id for arg0 and dispatches it through func_841072BC. The record
// behind arg0 selects the query: bit 0 of record+8 gates the id lookups, bit 3
// of record+4 selects the second lookup path, and bit 25 of record+4 chooses
// between the two single-lookup paths. When bit 0 is clear, the ids live in the
// 0x10-byte elements at D_84190194+0xA8, counted by the byte at
// D_84190194+0xA7; ids 0xFF and 0x64 are skipped.


// Retail returns without a value on this path; clang requires one for an s32 function.
#ifdef CC_CHECK
#define RETURN_NO_VALUE return 0
#else
#define RETURN_NO_VALUE return
#endif
s32 func_84107998(BattleEffectSpawn *arg0) {
    BattleEffectEmitter *record;
    s32 id;
    s32 i;
    s16 count;

    record = arg0->source;
    if (ParticleMath_LacksBits(&record->flags2, 1)) {
        if (ParticleMath_LacksBits(&record->flags, 8)) {
            if (D_84190178 == 0) {
                id = func_8411E21C(D_84190194);
                if ((id ^ 0) != 0xFF) {
                    func_841072BC(arg0, id, 0);
                }
                id = func_8411E224(D_84190194);
                if ((id ^ 0) != 0xFF) {
                    func_841072BC(arg0, id, 1);
                }
            } else if (ParticleMath_LacksBits(&record->flags, 0x2000000)) {
                id = func_8411E21C(D_84190194);
                if ((id ^ 0) != 0xFF) {
                    func_841072BC(arg0, id, 0);
                }
            } else {
                id = func_8411E224(D_84190194);
                if ((id ^ 0) != 0xFF) {
                    func_841072BC(arg0, id, 1);
                }
            }
        } else {
            id = func_8411E244(D_84190194, (u16)arg0->moveId);
            if ((id ^ 0) != 0xFF) {
                func_841072BC(arg0, id, 0);
            }
        }
    } else {
        count = D_84190194->displayObject.anchorCount; // PORT: typed (was N64 offset 0xA7)
        if (count == 0) {
            RETURN_NO_VALUE;
        }
        i = 0;
        if (count > 0) {
            do {
                // PORT: typed (was 0xA8 + i * 0x10); anchors is declared [1], the entries after it lie in unk0B8 on both
                id = D_84190194->displayObject.anchors[i].unk_00;
                if ((id != 0xFF) && (id != 0x64)) {
                    func_841072BC(arg0, id, 0);
                }
                i++;
            } while ((s32) i != (s32) count);
        }
    }
    return 0;
}

void func_84107B68(void) {
    s32 i;
    BattleEffectSpawn *entry;

    entry = D_84190150;
    i = 0;
loop:
    if ((entry->flags & 1) != 0) {
        if (entry->delay != 0) {
            entry->delay--;
        }
        if (entry->delay == 0) {
            switch (entry->kind) {
            case 0: func_84107998(entry); break;
            case 1: func_84107998(entry); break;
            case 7: func_841076B8(entry); break;
            case 2: func_841077E8(entry); break;
            case 4: func_84107838(entry); break;
            case 5: func_84107948(entry); break;
            case 6: func_84107948(entry); break;
            case 8: func_841078B8(entry); break;
            }
            if (entry->repeat > 0) {
                //!bug: byte 7 is read as s8, so it never equals 255 and this branch never runs
                if (entry->repeat == 255) {
                    entry->delay = entry->period;
                } else {
                    entry->done += 1;
                    if (entry->repeat == entry->done) {
                        func_84105E20(entry);
                    } else {
                        entry->delay = entry->period;
                    }
                }
            }
        }
    }
    i++;
    entry++;
    if (i != 64) goto loop;
}
