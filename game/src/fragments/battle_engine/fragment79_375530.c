#include "global.h"
#include "fragment79.h"
#include "move_effects.h" // PORT: a mod's own move effects
#include "3280.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 ParticleMath_HasBits(s32*, s32);

/* Empty debug-message stub called on HMS effect display allocation or removal failure. */
void func_84105CA0(u8 *arg0) {}

/* Empty debug or lifecycle hook stub called at the end of BattleAnim_Initialize. */
void func_84105CA8(void) {
}

/* Uncalled empty debug stub taking a pointer argument. */
void func_84105CB0(u8 *arg0) {}

/* Uncalled empty debug stub taking a pointer argument. */
void func_84105CB8(u8 *arg0) {}

/* Uncalled empty debug stub taking a pointer argument. */
void func_84105CC0(u8 *arg0) {}

/* Uncalled empty void debug stub. */
void func_84105CC8(void) {}

/* Empty padding stub following func_84105CC8. */
void func_84105CC8_padding(void) {}

/* Empty padding stub following func_84105CC8_padding. */
void func_84105CC8_padding2(void) {}

/* Empty padding stub following func_84105CC8_padding2. */
void func_84105CC8_padding3(void) {}

/* Empty debug or profiling stub called at the end of BattleAnim_UpdateFrame. */
void func_84105CE8(void) {
}

/* Empty debug or profiling stub called on render pass 4 of BattleAnim_RenderPass. */
void func_84105CF0(void) {
}

/* Uncalled empty debug stub taking a pointer argument. */
void func_84105CF8(u8 *arg0) {}

// PORT: main_pool_alloc is declared in main_pool.h

/* Allocates and zeroes the 64-entry particle emitter pool sParticleEmitterPool and resets the allocation cursor sParticleEmitterPoolCursor. */
void ParticleEmitter_InitPool(void) {
    sParticleEmitterPool = main_pool_alloc(64 * sizeof(BattleEffectSpawn), 0); // PORT: typed entries (was 0x300 bytes)
    _bzero(sParticleEmitterPool, 64 * sizeof(BattleEffectSpawn));
    sParticleEmitterPoolCursor = 0;
}

/* Claims the next unused slot from the 64-entry particle emitter pool sParticleEmitterPool round-robin, or returns NULL if full. */
BattleEffectSpawn *ParticleEmitter_AllocSlot(void) {
    s32 i;
    s32 index;
    BattleEffectSpawn *ptr;
    index = sParticleEmitterPoolCursor;
    ptr = &sParticleEmitterPool[index]; // PORT: typed (was index * 0xC)
    for (i = 0; i < 0x40; i++) {
        if ((ptr->flags & 1) == 0) break;
        index++;
        if (index >= 0x40) {
            index = 0;
            ptr = sParticleEmitterPool;
        } else
            ptr++;
    }
    if (i >= 0x40) ptr = NULL;
    else {
        sParticleEmitterPoolCursor = index + 1;
        if (sParticleEmitterPoolCursor >= 0x40) sParticleEmitterPoolCursor = 0;
    }
    return ptr;
}

/* Allocates a particle emitter slot, resets its wave timers and descriptor pointer, sets repeat count 1, and marks it active. */
BattleEffectSpawn *ParticleEmitter_Create(void) {
    BattleEffectSpawn *entry;

    entry = ParticleEmitter_AllocSlot();
    if (entry != NULL) {
        entry->delay = 0;
        entry->period = 0;
        entry->done = 0;
        entry->repeat = 1;
        entry->flags = 0; // FAKE: repeated clear before the flag is set
        entry->source = NULL;
        entry->portEffect = Port_MoveEffects_Current(NULL); // PORT
        entry->portWait = 0;
        entry->portAnchorMode = 0xFF;
        entry->flags |= 1;
    }
    return entry;
}

/* Resets an active particle emitter slot's counters and clears its in-use flags so the slot can be reused. */
void ParticleEmitter_Free(BattleEffectSpawn *arg0)
{
    arg0->repeat = 0;
    arg0->flags = 0;
    arg0->period = 0;
    arg0->delay = 0;
    arg0->done = arg0->repeat & 0xFF;
}

/* Frees all active particle emitters across the 64-entry pool sParticleEmitterPool. */
void ParticleEmitter_ClearAll(void) {
    BattleEffectSpawn *ptr = sParticleEmitterPool;
    s32 i = 0;
    while (i != 0x40) {
        if (ptr->flags & 1) {
            ParticleEmitter_Free(ptr);
        }
        i++;
        ptr++;
    }
}

extern s32 ParticleMath_RandomRange(s32 arg0);
extern s32 ParticleMath_RandomSigned(s32 arg0);

/* Generates an unsigned (sign == 0) or signed (sign != 0) random s16 offset within range, promoting 0xFFFF to a full 0x10000 turn. */
s16 ParticleEmitter_RandomOffsetS16(s16 sign, u16 range) {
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

/* Rotates an offset vector by the current animation owner's rotationY, multiplies by scale, and adds it to pos. */
void ParticleEmitter_AddOwnerRotatedOffset(Vec3f *pos, Vec3f velocity, f32 scale) {
    Vec3f rotated;

    ParticleMath_RotateVec3fY(&rotated, velocity, sBattleAnimCurrentOwner->displayObject.unk_01E);
    pos->x += rotated.x * scale;
    pos->y += rotated.y * scale;
    pos->z += rotated.z * scale;
}

extern s32 ParticleMath_RandomRange(s32 arg0);
extern f32 D_80087E50[];
extern f32 D_80088E50[];

// Writes a three-component velocity to arg0. Modes 0 and 1 store
// ParticleEmitter_RandomOffsetS16 offsets drawn from range.x, range.y and range.z. Modes 2, 3 and
// 5 scale the unit direction of the Euler angles at arg4 + 0x6A/0x6C/0x6E by
// ParticleMath_RandomRange(range.x) + range.y; modes 2 and 3 rotate about all
// three axes (D_80087E50 holds sine, D_80088E50 cosine of angle >> 4), while
// mode 5 uses the x angle only.

/* Generates a 3D random spawn offset vector in Cartesian box (modes 0/1), 3D Euler radial (modes 2/3), or 2D circular (mode 5) coordinates. */
void ParticleEmitter_CalcRandomOffsetVec(f32 *arg0, s16 arg1, ParticleEulerRange range, BattleParticle *arg4) {
    f32 temp;

    if (arg1 == 0) {
        arg0[0] = ParticleEmitter_RandomOffsetS16(0, range.x);
        arg0[1] = ParticleEmitter_RandomOffsetS16(0, range.y);
        arg0[2] = ParticleEmitter_RandomOffsetS16(0, range.z);
        return;
    }
    if (arg1 == 1) {
        arg0[0] = ParticleEmitter_RandomOffsetS16(1, range.x);
        arg0[1] = ParticleEmitter_RandomOffsetS16(1, range.y);
        arg0[2] = ParticleEmitter_RandomOffsetS16(1, range.z);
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

// Adds ParticleEmitter_RandomOffsetS16 offsets to rect's first three halfwords: mode 0 draws them
// with sign 0 (ParticleMath_RandomRange), mode 1 with sign 1
// (ParticleMath_RandomSigned), and mode 4 adds the offsets cached in
// sParticleBurstRotationJitter, redrawing them with sign 0 first when keep is 0.
void ParticleEmitter_ApplyRotationJitter(s16 *rect, s16 mode, RectJitterRange range, s16 keep) {
    if (mode == 0) {
        rect[0] += ParticleEmitter_RandomOffsetS16(0, range.x);
        rect[1] += ParticleEmitter_RandomOffsetS16(0, range.y);
        rect[2] += ParticleEmitter_RandomOffsetS16(0, range.width);
    } else if (mode == 1) {
        rect[0] += ParticleEmitter_RandomOffsetS16(1, range.x);
        rect[1] += ParticleEmitter_RandomOffsetS16(1, range.y);
        rect[2] += ParticleEmitter_RandomOffsetS16(1, range.width);
    } else if (mode == 4) {
        if (keep == 0) {
            sParticleBurstRotationJitter[0] = ParticleEmitter_RandomOffsetS16(0, range.x);
            sParticleBurstRotationJitter[1] = ParticleEmitter_RandomOffsetS16(0, range.y);
            sParticleBurstRotationJitter[2] = ParticleEmitter_RandomOffsetS16(0, range.width);
        }
        rect[0] += sParticleBurstRotationJitter[0];
        rect[1] += sParticleBurstRotationJitter[1];
        rect[2] += sParticleBurstRotationJitter[2];
    }
}

/* Computes an element index into a per-particle spawn parameter table from indexing mode arg2 (1-6), emitter wave count, burst size, and particle index. */
s16 ParticleEmitter_ResolveTableIndex(BattleEffectSpawn *arg0, BattleEffectEmitter *arg1, u16 arg2, unsigned long arg3) {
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

/* Adds a base plus random signed offset along one axis scaled by arg4, optionally reusing one sample across all particles in a burst. */
void ParticleEmitter_ApplyAxisSpawnOffset(f32 *arg0, BattleEffectDrift *arg1, s16 *arg2, s16 arg3, f32 arg4)  {
    if (arg1 != NULL) {
        if (arg1->unk_00 == 1) {
            if (arg3 == 0) {
                *arg2 = ParticleEmitter_RandomOffsetS16(1, arg1->unk_0C);
            }
        } else {
            *arg2 = ParticleEmitter_RandomOffsetS16(1, arg1->unk_0C);
        }
        *arg0 += (f32)(arg1->unk_06 + *arg2) * arg4;
    }
}

/* Finds an active particle tagged with descriptor bit 0x400000 and matching flag bit 2, and adds its world position unk_20 to arg0->unk_2C. */
void ParticleEmitter_InheritTaggedPosition(BattleParticle *arg0) {
    BattleParticle *record;
    BattleParticle *found;
    s32 i;

    record = sParticlePool;
    found = NULL;
    i = 0;
    do {
        if ((record->active != 0) && (record->descriptor != NULL) &&
            (ParticleMath_HasBits(&(0, (BattleEffectEmitter *)record->descriptor)->flags, 0x400000) != 0)) {
            if (Particle_HasFlags(record, 2) != 0) {
                if (Particle_HasFlags(arg0, 2) != 0) {
                    found = record;
                    break;
                }
            } else if (Particle_LacksFlags(arg0, 2) != 0) {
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

/* Applies indexed initial scale/delay, rotation, owner-rotated offset, and alpha tables from descriptor unk_0C to a newly spawned particle. */
void ParticleEmitter_ApplyIndexedParams(BattleParticle *arg0, BattleEffectSpawn *arg1, u32 arg2, f32 arg3)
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
    scale = ParticleEmitter_ResolveTableIndex(arg1, root, index, arg2);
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
    scale = ParticleEmitter_ResolveTableIndex(arg1, root, index, arg2);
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
      c2 += ParticleEmitter_ResolveTableIndex(arg1, root, index, arg2);
      if (Particle_LacksFlags(arg0, 0x2000))
      {
        vel.x = c2->x;
        vel.y = c2->y;
        vel.z = c2->z;
        ParticleEmitter_AddOwnerRotatedOffset(&arg0->origin, vel, arg3);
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
    c3 += ParticleEmitter_ResolveTableIndex(arg1, root, index, arg2);
    arg0->primA = *c3;
    if (ParticleMath_LacksBits(&root->flags, 0x200) || ParticleMath_HasBits(&root->flags, 0x800))
    {
      fragment27_main(&arg0->flags, 0x10);
    }
  }
}

/* Initializes a spawned particle's start delay, rotation/position jitter, scale/speed random factors, axis offsets, and gravity variance from descriptor unk_10. */
void ParticleEmitter_ApplyMotionConfig(BattleParticle *arg0, BattleEffectEmitter *arg1, s32 arg2, f32 arg3) {
    extern s16 sParticleBurstAxisOffsetXY[2], sParticleBurstAxisOffsetZ;
    Vec3f velocity;
    BattleEffectSpawnSet *spawn;
    s32 tmp;

    spawn = arg1->spawn;
    if (spawn == NULL) return;
    if (spawn->count != NULL) {
        BattleEffectCount *range = spawn->count;
        Particle_SetFlags(arg0, 0x800);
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
                ParticleEmitter_ApplyRotationJitter(&arg0->rotation.x, jitter->mode, jitter->range, arg2);
            }
            {
                BattleEffectEuler *euler = spawn->placement->euler;
                if (euler != NULL) {
                    ParticleEmitter_CalcRandomOffsetVec(&velocity.x, euler->mode, euler->range, arg0);
                    ParticleEmitter_AddOwnerRotatedOffset(&arg0->origin, velocity, arg3);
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
            ParticleEmitter_ApplyAxisSpawnOffset(&arg0->offset.x, (*axes)[0], &sParticleBurstAxisOffsetXY[0], arg2, arg3);
            ParticleEmitter_ApplyAxisSpawnOffset(&arg0->offset.y, (*axes)[1], &sParticleBurstAxisOffsetXY[1], arg2, arg3);
            ParticleEmitter_ApplyAxisSpawnOffset(&arg0->offset.z, (*axes)[2], &sParticleBurstAxisOffsetZ, arg2, arg3);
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

/* Initializes a spawned particle's primary RGBA, environment RGBA, and fade-in alpha state from descriptor unk_14 and sets corresponding color flags. */
void ParticleEmitter_ApplyColorConfig(BattleParticle *arg0, BattleEffectEmitter *arg1) {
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

/* Binds descriptor, mode, move/event ID, and active owner to a spawned particle and translates descriptor option bits into particle runtime flags. */
void ParticleEmitter_CopyDescriptorFlags(BattleEffectSpawn *arg0, BattleParticle *arg1) {
    BattleEffectEmitter *temp_s1;

    temp_s1 = arg0->source;
    arg1->descriptor = temp_s1;
    arg1->mode = arg0->kind;
    arg1->moveId = arg0->moveId;
    arg1->portEffect = arg0->portEffect; // PORT
    arg1->owner = sBattleAnimCurrentOwner; // PORT: a host pointer (was stored as 32 bits)
    if (temp_s1->flags & 0x10) {
        Particle_SetFlags(arg1, 1);
    }
    if (temp_s1->flags & 0x400) {
        Particle_SetFlags(arg1, 0x40);
    }
    if (temp_s1->flags & 8) {
        Particle_SetFlags(arg1, 0x200);
    }
    if (temp_s1->flags & 0x20000000) {
        Particle_SetFlags(arg1, 0x10000);
    }
    if (temp_s1->flags & 4) {
        Particle_SetFlags(arg1, 0x100);
    }
    if (temp_s1->flags & 0x100) {
        Particle_SetFlags(arg1, 0x400);
    }
    if (temp_s1->flags & 0x10000000) {
        Particle_SetFlags(arg1, 0x20000);
    }
    if (temp_s1->flags & 0x08000000) {
        Particle_SetFlags(arg1, 0x8000);
    }
    if (temp_s1->flags & 0x80000000) {
        Particle_SetFlags(arg1, 0x40000);
    }
    if (temp_s1->flags2 & 4) {
        Particle_SetFlags(arg1, 0x80000);
        sForcedSwitchFadeTrigger = 0;
    }
}

/* mkdraft:ParticleEmitter_SpawnWorldBurst begin */
extern s32 ParticleMath_LacksBits(void *arg0, s32 arg1);

/* Spawns a burst of child->unk_03 3D particles at anchor ID mode, applying owner offsets/scale, configs, and creating display models or billboard markers. */
void ParticleEmitter_SpawnWorldBurst(BattleEffectSpawn *root, s32 mode, s32 updateFlag) {
    BattleEffectEmitter *child;
    BattleParticle *node;
    Vec3f offset;
    Vec3f rotated;
    s32 index;
    f32 scale;

    child = root->source;
    if (child != NULL) {
        for (index = 0; index < child->count; index++) {
            node = Particle_New();
            if (node == NULL) {
                break;
            }
            ParticleEmitter_CopyDescriptorFlags(root, node);
            node->side = mode;
            if (updateFlag) {
                Particle_SetFlags(node, 2);
            }
            node->rotation.y = sBattleAnimCurrentOwner->displayObject.unk_01E.y;
            if (child->flags & 0x80) {
                scale = 1.0f;
            } else if (child->flags & 8) {
                scale = (f32)BattleActor_GetSpecialCueScale(sBattleAnimCurrentOwner, (u16)root->moveId) * 0.01f;
            } else {
                scale = (f32)BattleActor_GetEffectScale(sBattleAnimCurrentOwner) * 0.01f;
            }
            if (ParticleMath_LacksBits(&child->flags, 0x800020)) {
                if (ParticleMath_LacksBits(&child->flags, 8)) {
                    offset.x = (f32)(s8)BattleActor_GetEffectOffsetX(sBattleAnimCurrentOwner);
                    offset.y = (f32)(s8)BattleActor_GetEffectOffsetY(sBattleAnimCurrentOwner);
                    offset.z = (f32)(s8)BattleActor_GetEffectOffsetZ(sBattleAnimCurrentOwner);
                } else {
                    offset.x = (f32)(s8)BattleActor_GetSpecialCueOffsetX(sBattleAnimCurrentOwner, (u16)root->moveId);
                    offset.y = (f32)(s8)BattleActor_GetSpecialCueOffsetY(sBattleAnimCurrentOwner, (u16)root->moveId);
                    offset.z = (f32)(s8)BattleActor_GetSpecialCueOffsetZ(sBattleAnimCurrentOwner, (u16)root->moveId);
                }
                ParticleMath_RotateVec3fY(&rotated, offset,
                    *(Vec3s *)&sBattleAnimCurrentOwner->displayObject.unk_01E.x);
                node->origin.x += rotated.x;
                node->origin.y += rotated.y;
                node->origin.z += rotated.z;
            }
            ParticleEmitter_ApplyIndexedParams(node, root, index, scale);
            ParticleEmitter_ApplyMotionConfig(node, child, index, scale);
            node->scale = node->size * scale;
            ParticleEmitter_ApplyColorConfig(node, child);
            if (child->look != NULL) {
                if (root->kind == 0) {
                    if (child->look->modelId != 0) {
                        if (ParticleMath_HasBits(&child->flags, 1)) {
                            BattleAnim_CreateParticleModel(root, node, 0xFF);
                        } else {
                            BattleAnim_CreateParticleModel(root, node, mode);
                        }
                        // PORT: no model left of the 32, which takes a mod that borrows from many moves: the N64 went on with
                        // the freed particle's
                        if (node->model == NULL) {
                            Particle_Free(node);
                            continue;
                        }
                        if (Particle_HasFlags(node, 0x800)) {
                            node->model->unk_000.unk_01 &= ~1;
                            if (child->look->animId != 0) {
                                node->model->unk_000.unk_02 &= ~0x20;
                            }
                        }
                    }
                } else {
                    Particle_SetFlags(node, 0x1000);
                    if (ParticleMath_LacksBits(&child->flags, 0x800000)) {
                        BattleAnim_UpdateParticleAnchor(node);
                    } else {
                        ParticleEmitter_InheritTaggedPosition(node);
                    }
                }
            }
        }
    }
}

/* Spawns a burst of child->unk_03 2D orthographic particles centered at screen coordinates (160, 120) with flags 0x3000. */
void ParticleEmitter_SpawnOrthoBurst(BattleEffectSpawn *arg0) {
    BattleEffectEmitter *child;
    BattleParticle *node;
    s32 index;

    child = arg0->source;
    if (child != NULL) {
        for (index = 0; index < child->count; index++) {
            node = Particle_New();
            if (node == NULL) {
                break;
            }
            ParticleEmitter_CopyDescriptorFlags(arg0, node);
            Particle_SetFlags(node, 0x3000);
            ParticleEmitter_ApplyIndexedParams(node, arg0, index, 1.0f);
            ParticleEmitter_ApplyMotionConfig(node, child, index, 1.0f);
            node->offset.x = 160.0f;
            node->scale = node->size;
            node->offset.y = 120.0f;
            node->position.x += node->origin.x + 160.0f;
            node->position.y += node->origin.y + 120.0f;
            ParticleEmitter_ApplyColorConfig(node, child);
        }
    }
}

/* Spawns a single mode-2 particle record that animates the stage backdrop RGBA blend color D_80128C5C. */
s32 ParticleEmitter_SpawnBackdropBlend(BattleEffectSpawn *arg0) {
    BattleParticle *obj;

    if (arg0->source != NULL) {
        obj = Particle_New();
        if (obj == NULL) {
            return 0;
        }
        obj->mode = arg0->kind;
        obj->portEffect = arg0->portEffect; // PORT
        obj->descriptor = arg0->source;
    }
    return 0;
}

extern void fragment27_main(u32 *, u32);

/* Spawns a single mode-4 particle with env-color flags and attaches the camera-ray overlay display model via BattleAnim_CreateCameraOverlayModel. */
s32 ParticleEmitter_SpawnCameraOverlay(BattleEffectSpawn *arg0) {
    BattleParticle *obj;

    if (arg0->source != NULL) {
        obj = Particle_New();
        if (obj == NULL) {
            return -1;
        }
        fragment27_main(&obj->flags, 8);
        fragment27_main(&obj->flags, 0x20);
        obj->descriptor = arg0->source;
        obj->mode = arg0->kind;
        obj->portEffect = arg0->portEffect; // PORT
        if (BattleAnim_CreateCameraOverlayModel(obj) == NULL) Particle_Free(obj); // PORT: no model left of the 32
    }
    return 0;
}

/* Spawns a single mode-8 orthographic particle at screen center (160, 120) with flags 0x7028 to draw the full-screen color quad sBattleAnimScreenQuadAsset. */
s32 ParticleEmitter_SpawnScreenColorQuad(BattleEffectSpawn *arg0) {
    BattleParticle *obj;

    if (arg0->source != NULL) {
        obj = Particle_New();
        if (obj == NULL) {
            return -1;
        }
        fragment27_main(&obj->flags, 0x7028);
        obj->descriptor = arg0->source;
        obj->mode = arg0->kind;
        obj->portEffect = arg0->portEffect; // PORT
        obj->offset.x = 160.0f;
        obj->offset.y = 120.0f;
        obj->position.x = 160.0f;
        obj->position.y = 120.0f;
    }
    return 0;
}

/* Spawns a single mode-5 or mode-6 particle that animates owner model fog/alpha or 3-layer stage lighting tints. */
s32 ParticleEmitter_SpawnTintEffect(BattleEffectSpawn *arg0) {
    BattleParticle *obj;

    if (arg0->source != NULL) {
        obj = Particle_New();
        if (obj == NULL) {
            return 0;
        }
        obj->mode = arg0->kind;
        obj->portEffect = arg0->portEffect; // PORT
        obj->descriptor = arg0->source;
    }
    return 0;
}

// Queries an id for arg0 and dispatches it through ParticleEmitter_SpawnWorldBurst. The record
// behind arg0 selects the query: bit 0 of record+8 gates the id lookups, bit 3
// of record+4 selects the second lookup path, and bit 25 of record+4 chooses
// between the two single-lookup paths. When bit 0 is clear, the ids live in the
// 0x10-byte elements at sBattleAnimCurrentOwner+0xA8, counted by the byte at
// sBattleAnimCurrentOwner+0xA7; ids 0xFF and 0x64 are skipped.

// Retail returns without a value on this path; clang requires one for an s32 function.
#ifdef CC_CHECK
#define RETURN_NO_VALUE return 0
#else
#define RETURN_NO_VALUE return
#endif

/* Resolves the target owner bone/anchor IDs from sBattleAnimCurrentOwner according to descriptor flags and spawns a world particle burst at each valid anchor. */
s32 ParticleEmitter_EmitAtOwnerAnchors(BattleEffectSpawn *arg0) {
    BattleEffectEmitter *record;
    s32 id;
    s32 i;
    s16 count;

    record = arg0->source;
    if (ParticleMath_LacksBits(&record->flags2, 1)) {
        if (ParticleMath_LacksBits(&record->flags, 8)) {
            if ((arg0->portEffect != 0 ? arg0->portAnchorMode : sBattleAnimSingleAnchorMode) == 0) { // PORT: a mod's effect keeps its script's
                id = BattleActor_GetMoveAnchorBoneId(sBattleAnimCurrentOwner);
                if ((id ^ 0) != 0xFF) {
                    ParticleEmitter_SpawnWorldBurst(arg0, id, 0);
                }
                id = BattleActor_GetAltMoveAnchorBoneId(sBattleAnimCurrentOwner);
                if ((id ^ 0) != 0xFF) {
                    ParticleEmitter_SpawnWorldBurst(arg0, id, 1);
                }
            } else if (ParticleMath_LacksBits(&record->flags, 0x2000000)) {
                id = BattleActor_GetMoveAnchorBoneId(sBattleAnimCurrentOwner);
                if ((id ^ 0) != 0xFF) {
                    ParticleEmitter_SpawnWorldBurst(arg0, id, 0);
                }
            } else {
                id = BattleActor_GetAltMoveAnchorBoneId(sBattleAnimCurrentOwner);
                if ((id ^ 0) != 0xFF) {
                    ParticleEmitter_SpawnWorldBurst(arg0, id, 1);
                }
            }
        } else {
            id = BattleActor_GetSpecialCueBoneId(sBattleAnimCurrentOwner, (u16)arg0->moveId);
            if ((id ^ 0) != 0xFF) {
                ParticleEmitter_SpawnWorldBurst(arg0, id, 0);
            }
        }
    } else {
        count = sBattleAnimCurrentOwner->displayObject.anchorCount; // PORT: typed (was N64 offset 0xA7)
        if (count == 0) {
            return; //! bug: returns without a value
        }
        i = 0;
        if (count > 0) {
            do {
                // PORT: typed (was 0xA8 + i * 0x10); anchors is declared [1], the entries after it lie in unk0B8 on both
                id = sBattleAnimCurrentOwner->displayObject.anchors[i].unk_00;
                if ((id != 0xFF) && (id != 0x64)) {
                    ParticleEmitter_SpawnWorldBurst(arg0, id, 0);
                }
                i++;
            } while ((s32) i != (s32) count);
        }
    }
    return 0;
}

/* Ticks all 64 active particle emitters in sParticleEmitterPool, firing mode 0-8 spawners when their countdown reaches 0 and freeing completed emitters. */
void ParticleEmitter_TickAll(void) {
    s32 i;
    BattleEffectSpawn *entry;

    entry = sParticleEmitterPool;
    i = 0;
loop:
    if ((entry->flags & 1) != 0 && entry->portWait > 0) { // PORT: a mod's effect that starts later
        entry->portWait--;
    } else if ((entry->flags & 1) != 0) {
        if (entry->delay != 0) {
            entry->delay--;
        }
        if (entry->delay == 0) {
            switch (entry->kind) {
            case 0: ParticleEmitter_EmitAtOwnerAnchors(entry); break;
            case 1: ParticleEmitter_EmitAtOwnerAnchors(entry); break;
            case 7: ParticleEmitter_SpawnOrthoBurst(entry); break;
            case 2: ParticleEmitter_SpawnBackdropBlend(entry); break;
            case 4: ParticleEmitter_SpawnCameraOverlay(entry); break;
            case 5: ParticleEmitter_SpawnTintEffect(entry); break;
            case 6: ParticleEmitter_SpawnTintEffect(entry); break;
            case 8: ParticleEmitter_SpawnScreenColorQuad(entry); break;
            }
            if (entry->repeat > 0) {
                //!bug: byte 7 is read as s8, so it never equals 255 and this branch never runs
                if (entry->repeat == 255) {
                    entry->delay = entry->period;
                } else {
                    entry->done += 1;
                    if (entry->repeat == entry->done) {
                        ParticleEmitter_Free(entry);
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
