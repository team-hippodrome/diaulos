#include "global.h"
#include "interp_hooks.h"
#include "fragment79.h"
#include "move_effects.h" // PORT: a mod's own move effects
#include "DiaulosPort.h"
#include "229E0.h" // PORT: ModelFrame
#include "port_endian.h"
#include "fragments/model_callback_library/fragment26.h"
#include "3EA20.h"
#include "3E40.h"
#include "3280.h"
#include "geo.h"

extern void BattleAnim_RecordRetailTrailPhase(u32, u32);

s16 Port_ModelAnimFlags(const void *curve); // PORT: game/src/3EA20.c

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: Model_SetFogBlendColor is declared in port_types.h
void SceneObject_SetMaterialAlpha(u8*, u8);

/* Sets the specified bit flags in a particle record's unk_14 flag word. */
void Particle_SetFlags(BattleParticle *arg0, s32 arg1) {
    arg0->flags |= arg1;
}

/* Clears the specified bit flags in a particle record's unk_14 flag word. */
void Particle_ClearFlags(BattleParticle *arg0, u32 arg1) {
    arg0->flags &= ~arg1;
}

/* Toggles the specified bit flags in a particle record's unk_14 flag word. */
void Particle_ToggleFlags(BattleParticle *arg0, s32 arg1) {
    arg0->flags ^= arg1;
}

/* Returns 1 if any bit in arg1 is set in a particle record's unk_14 flag word, or 0 otherwise. */
s32 Particle_HasFlags(BattleParticle *arg0, s32 arg1) {
    s32 result = 0;
    if (arg0->flags & arg1) {
        result = 1;
    }
    return result;
}

/* Returns 1 if none of the bits in arg1 are set in a particle record's unk_14 flag word, or 0 otherwise. */
s32 Particle_LacksFlags(BattleParticle *arg0, s32 arg1) {
    s32 result = 0;
    if ((arg0->flags & arg1) == 0) {
        result = 1;
    }
    return result;
}

/* Marks a particle record inactive by clearing its unk_92 active byte so the update loop destroys it. */
void Particle_MarkInactive(BattleParticle *arg0) {
    arg0->alive = 0;
}

/* Returns 1 if a particle should be freed: inactive (unk_92 == 0), expired at frame 255 without persist bit 1, or below y == 0 with ground-kill bit 0x20000. */
s32 Particle_ShouldDestroy(BattleParticle *arg0) {
    s32 result;

    result = 0;
    if (arg0->alive == 0) {
        result = 1;
    }
    if (arg0->frame == 0xFF) {
        if (Particle_LacksFlags(arg0, 1) != 0) {
            result = 1;
        }
    }
    if ((Particle_HasFlags(arg0, 0x20000) != 0) && (arg0->position.y <= 0.0f)) {
        result = 1;
    }
    return result;
}

// PORT: main_pool_alloc is declared in main_pool.h

/* Allocates and zeroes the 300-entry battle particle pool sParticlePool and resets the round-robin allocation cursor sParticlePoolCursor. */
void Particle_InitPool(void) {
    sParticlePool = main_pool_alloc(300 * sizeof(BattleParticle), 0); // PORT: typed records (was 0xB6D0 bytes)
    _bzero(sParticlePool, 300 * sizeof(BattleParticle));
    sParticlePoolCursor = 0;
}

// Resets a 0x9C-byte record that Particle_Alloc has just claimed from the pool at sParticlePool:
// clears its fields, sets the bytes at 0x83-0x88 and 0x8B-0x8F to 0xFF and the floats at 0x18
// and 0x1C to 1.0f, and sets byte 0x92, which Particle_MarkInactive clears and Particle_ShouldDestroy tests.
void Particle_Reset(BattleParticle *arg0) {
    s32 value;

    arg0->portEffect = 0; // PORT
    arg0->rotation.z = 0;
    arg0->offset.z = 0.0f;
    // FAKE: the do-while (0) wrapper; diff score 505 without it.
    do {
        // FAKE: the first two statements share a line; diff score 390 without it.
        value = arg0->rotation.z; arg0->offset.y = arg0->offset.z;
        arg0->offset.x = arg0->offset.z;
        arg0->rotationStep.z = 0;
        arg0->rotation.y = value;
        arg0->rotation.x = value;
        value = arg0->rotationStep.z;
        arg0->alive = 1;
        arg0->unk_95 = 0;
        arg0->owner = NULL;
        arg0->model = NULL;
        arg0->next = NULL;
        arg0->prev = NULL;
        arg0->flags = 0;
        arg0->rise = 0;
        arg0->velocity = 0;
        arg0->frame = 0;
        arg0->unk_80 = 0;
    } while (0);
    arg0->unk_81 = 0;
    arg0->unk_82 = 0;
    arg0->unk_83 = 0xFF;
    arg0->primA = 0xFF;
    arg0->primB = 0xFF;
    arg0->primG = 0xFF;
    arg0->primR = 0xFF;
    arg0->envA = 0xFF;
    arg0->envB = 0xFF;
    arg0->envG = 0xFF;
    arg0->envR = 0xFF;
    arg0->unk_88 = 0xFF;
    arg0->unk_89 = 0;
    arg0->unk_8F = 0xFF;
    arg0->unk_90 = 0;
    arg0->position.z = 0.0f;
    arg0->position.y = 0.0f;
    arg0->position.x = 0.0f;
    arg0->origin.z = 0.0f;
    arg0->origin.y = 0.0f;
    arg0->origin.x = 0.0f;
    arg0->anchor.z = 0.0f;
    arg0->anchor.y = 0.0f;
    arg0->anchor.x = 0.0f;
    arg0->travel.z = 0.0f;
    arg0->travel.y = 0.0f;
    arg0->travel.x = 0.0f;
    arg0->speed = 0.0f;
    arg0->rotationStep.y = value;
    arg0->rotationStep.x = value;
    arg0->scale = 1.0f;
    arg0->size = 1.0f;
}

/* Claims the next unused slot from the 300-entry particle pool sParticlePool round-robin, marks it inUse, and resets its fields. */
BattleParticle *Particle_Alloc(void) {
    s32 var_v1;
    s32 var_v0;
    BattleParticle *var_a0_2;

    var_v0 = sParticlePoolCursor;
    var_v1 = 0;
    var_a0_2 = var_v0 + sParticlePool;
loop_1:
    if (var_a0_2->active != 0) {
        var_v0 += 1;
        var_v1 += 1;
        if (var_v0 >= 300) {
            var_v0 = 0;
            var_a0_2 = sParticlePool;
        } else {
            var_a0_2++;
        }
        if (var_v1 != 300) {
            goto loop_1;
        }
    }
    if (var_v1 == 300) {
        var_a0_2 = NULL;
    } else {
        var_a0_2->active = 1;
        Particle_Reset(var_a0_2);
        sParticlePoolCursor = var_v0 + 1;
        if (sParticlePoolCursor >= 300) {
            sParticlePoolCursor = 0;
        }
    }
    return var_a0_2;
}

/* Wrapper that allocates and resets a particle record from the battle particle pool. */
BattleParticle *Particle_New(void) {
    return Particle_Alloc();
}

/* Clears a particle record's unk_92 active flag so it stops ticking and is reclaimed on the next pool pass. */
void Particle_Deactivate(BattleParticle *arg0) {
    arg0->alive = 0;
}

/* Clears a particle's flags, deactivates it, unlinks its prev/next chain pointers, and releases its pool slot. */
void Particle_Free(BattleParticle *arg0) {
    BattleParticle *next;
    BattleParticle *prev;
    arg0->flags = 0;
    Particle_Deactivate(arg0);
    next = arg0->prev;
    if (next != NULL) {
        next->next = arg0->next;
    }
    prev = arg0->next;
    if (prev != NULL) {
        prev->prev = arg0->prev;
    }
    arg0->prev = NULL;
    arg0->next = NULL;
    arg0->active = 0;
}

/* mkdraft:Particle_ClearActiveForMoveEnd begin */

// PORT: sBattleStageLightTints is declared in a header

/* Resets stage light tints sBattleStageLightTints to white, optionally resets backdrop blend and both Pokemon fog/alpha (forced for Tail Whip, Leer, Kinesis, and Scary Face), and frees non-persistent particles. */
void Particle_ClearActiveForMoveEnd(s32 arg0) {
    s32 flag;
    s32 i;
    BattleParticle *record;
    ActivePokemon *handle1;
    ActivePokemon *handle2;

    record = sParticlePool;
    switch (sActiveSnapshotPtr->moveId) {
        case 0x27:
            arg0 = 1;
            break;
        case 0x2B:
            arg0 = 1;
            break;
        case 0x86:
            arg0 = 1;
            break;
        case 0xB8:
            arg0 = 1;
            break;
    }

    sBattleStageLightTints.tints[0].r = 0xFF;
    sBattleStageLightTints.tints[0].g = 0xFF;
    sBattleStageLightTints.tints[0].b = 0xFF;
    sBattleStageLightTints.tints[1].r = 0xFF;
    sBattleStageLightTints.tints[1].g = 0xFF;
    sBattleStageLightTints.tints[1].b = 0xFF;
    sBattleStageLightTints.r = 0xFF;
    sBattleStageLightTints.g = 0xFF;
    sBattleStageLightTints.b = 0xFF;

    if (arg0 == 1) {
        handle1 = BattleActor_GetBySideIndex(0);
        handle2 = BattleActor_GetBySideIndex(1);
        BattleStage_SetBackdropBlendColor(0xFF, 0xFF, 0xFF, 0);
        Model_SetFogBlendColor(handle1, 0xFF, 0xFF, 0xFF, 0);
        Model_SetFogBlendColor(handle2, 0xFF, 0xFF, 0xFF, 0);
        SceneObject_SetMaterialAlpha(handle1, 0xFF);
        SceneObject_SetMaterialAlpha(handle2, 0xFF);
    }

    for (i = 0; i < 300; i++, record++) {
        if (record->active != 0) {
            flag = 1;
            // else-if, not a second `if`: the then-branch jumps past the flag&0x10000 test.
            if ((record->flags & 1) && (arg0 == 0)) {
                flag = 0;
            } else if (record->flags & 0x10000) {
                flag = 0;
            }
            if (flag != 0) {
                if (record->model != NULL) {
                    BattleAnim_FreeEffectDisplayObject(record->model);
                }
                Particle_Free(record);
            }
        }
    }
}

/* Counts and returns the number of currently in-use BattleParticle records in the 300-entry pool sParticlePool. */
s32 Particle_CountActive(void) {
    s32 i;
    s32 var_v1 = 0;
    BattleParticle *ptr = sParticlePool;
    for (i = 0; i < 0x12C; i++, ptr++) {
        if (ptr->active != 0) {
            var_v1++;
        }
    }
    return var_v1;
}

/* Linearly interpolates an s16 value between keyframe endpoints (x0, y0) and (x1, y1) at sample time x. */
s16 Particle_LerpKeyframeS16(s16 x0, s16 x1, s16 y0, s16 y1, s16 x) {
    f32 fy0 = y0;
    f32 fx0 = x0;
    f32 fx = x;

    if (fx == fx0) {
        return y0;
    }
    return (y1 - fy0) / (x1 - fx0) * (fx - fx0) + fy0;
}

/* Finds the active keyframe interval index in a Func84100688Table for frame time arg1, wrapping modulo divisor when mode is 0. */
s16 Particle_FindKeyframeIndex(Func84100688Table *arg0, u32 arg1) {
    s32 i;

    if (arg0->mode == 0) {
        arg1 %= arg0->divisor;
    }
    for (i = 0; i < arg0->count - 1; i++) {
        if (arg1 >= (u32)arg0->values[i] && arg1 < (u32)arg0->values[i + 1]) {
            return (s16)i;
        }
    }
    return arg0->count - 1;
}

/* Samples an RGBA8 color keyframe track at frame time, linearly interpolating all four channels between adjacent keyframes. */
u8 *Particle_SampleColorTrack(u8 *out, BattleEffectColorTrack *anim, s32 time)  {
    s16 index;
    Func84100688Table *table;
    s16 *frames;

    index = Particle_FindKeyframeIndex(anim->table, time);
    table = anim->table;
    frames = table->values;
    if (index + 1 == table->count) {
        out[0] = anim->prim[index * 4 + 0];
        out[1] = anim->prim[index * 4 + 1];
        out[2] = anim->prim[index * 4 + 2];
        out[3] = anim->prim[index * 4 + 3];
    } else {
        // Retail's fifth interpolation argument shares the trail phase slot.
        BattleAnim_RecordRetailTrailPhase((s32)(s16)time, 0x841007D8);
        out[0] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->prim[index * 4 + 0], anim->prim[index * 4 + 4], time);
        out[1] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->prim[index * 4 + 1], anim->prim[index * 4 + 5], time);
        out[2] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->prim[index * 4 + 2], anim->prim[index * 4 + 6], time);
        out[3] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->prim[index * 4 + 3], anim->prim[index * 4 + 7], time);
    }
    return out;
}

/* Samples an RGBA8 primary/fog color keyframe track from anim->unk_04 at frame time using linear interpolation. */
u8 *Particle_SamplePrimColorTrack(u8 *out, BattleEffectColorTrack *anim, s32 time)  {
    s16 index;
    Func84100688Table *table;
    s16 *frames;

    // This retail call frame saves the caller's controller-global S5 here.
    BattleAnim_RecordRetailTrailPhase(0x80087200, 0x84100888);

    index = Particle_FindKeyframeIndex(anim->table, time);
    table = anim->table;
    frames = table->values;
    if (index + 1 == table->count) {
        out[0] = anim->prim[index * 4 + 0];
        out[1] = anim->prim[index * 4 + 1];
        out[2] = anim->prim[index * 4 + 2];
        out[3] = anim->prim[index * 4 + 3];
    } else {
        out[0] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->prim[index * 4 + 0], anim->prim[index * 4 + 4], time);
        out[1] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->prim[index * 4 + 1], anim->prim[index * 4 + 5], time);
        out[2] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->prim[index * 4 + 2], anim->prim[index * 4 + 6], time);
        out[3] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->prim[index * 4 + 3], anim->prim[index * 4 + 7], time);
    }
    return out;
}

/* Samples an RGBA8 environment color keyframe track from anim->unk_08 at frame time using linear interpolation. */
u8 *Particle_SampleEnvColorTrack(u8 *out, BattleEffectColorTrack *anim, s32 time) {
    s16 index;
    Func84100688Table *table;
    s16 *frames;

    index = Particle_FindKeyframeIndex(anim->table, time);
    table = anim->table;
    frames = table->values;
    if (index + 1 == table->count) {
        out[0] = anim->env[index * 4 + 0];
        out[1] = anim->env[index * 4 + 1];
        out[2] = anim->env[index * 4 + 2];
        out[3] = anim->env[index * 4 + 3];
    } else {
        out[0] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->env[index * 4 + 0], anim->env[index * 4 + 4], time);
        out[1] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->env[index * 4 + 1], anim->env[index * 4 + 5], time);
        out[2] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->env[index * 4 + 2], anim->env[index * 4 + 6], time);
        out[3] = Particle_LerpKeyframeS16(frames[index], frames[index + 1], anim->env[index * 4 + 3], anim->env[index * 4 + 7], time);
    }
    return out;
}

/* Advances a color-overlay particle (modes 2, 4, 8), writing sampled RGBA either to the stage backdrop blend color D_80128C5C (mode 2) or particle env color unk_8B-8E. */
void Particle_UpdateColorOverlay(BattleParticle *arg0) {
    u32 mode;
    u8 *result;
    u8 buffer[4];
    Anim84100B3C *anim_set;
    u32 count;
    u32 frame;
    Func84100688Table *table;

    count = arg0->frame;
    result = NULL;
    if (((BattleEffectColorCue *)arg0->descriptor)->colors != NULL) {
        anim_set = ((BattleEffectColorCue *)arg0->descriptor)->colors;
        table = anim_set->table;
        if (table != NULL) {
            mode = table->pad_00[0];
            frame = count % table->divisor;
            if (table->divisor == arg0->frame) {
                Particle_MarkInactive(arg0);
            } else if (anim_set->frames != NULL) {
                if (mode == 0) {
                    result = anim_set->frames + frame * 4;
                } else if (table->pad_00[0] == 1) {
                    // PORT: Anim84100B3C is the first two fields of a BattleEffectColorTrack (same layout)
                    result = Particle_SampleColorTrack(buffer, (BattleEffectColorTrack *)anim_set, frame);
                }
            }
        } else {
            result = anim_set->frames;
        }
        if (result != NULL) {
            u8 painted[4] = { result[0], result[1], result[2], result[3] }; // PORT: in a mod's color
            Port_MoveEffects_Paint(arg0->portEffect, painted);
            result = painted;
            if (arg0->mode == 2) {
                BattleStage_SetBackdropBlendColor(result[0], result[1], result[2], result[3]);
            } else {
                arg0->envR = result[0];
                arg0->envG = result[1];
                arg0->envB = result[2];
                arg0->envA = result[3];
            }
        }
    }
}

/* Advances a mode-5 tint particle by applying its primary color track to sBattleAnimCurrentOwner's fog blend color and its env alpha track to material alpha. */
void Particle_UpdateOwnerModelTint(BattleParticle *arg0) {
    u32 frame;
    BattleEffectTint *state;
    BattleEffectColorTrack *anim;
    Func84100688Table *table;
    u32 index;
    s32 mode;
    u8 primBuf[4];
    u8 *prim;
    u8 envBuf[4];
    u8 *env;
    u8 *primTrack;
    u8 *envTrack;

    frame = arg0->frame;
    state = arg0->descriptor;
    if (state->colors != NULL) {
        anim = state->colors;
        if (state->endFrame != 0 && frame == state->endFrame) {
            Particle_SetFlags(arg0, 0x280);
        }
        table = anim->table;
        if (frame == table->divisor) {
            Particle_MarkInactive(arg0);
            return;
        }
        index = frame % table->divisor;
        mode = table->pad_00[0];
        primTrack = anim->prim;
        if (primTrack != NULL) {
            if (mode == 0) {
                prim = primTrack + index * 4;
            } else if (table->pad_00[0] == 1) {
                prim = Particle_SamplePrimColorTrack(primBuf, anim, index);
            }
            {
                u8 painted[4] = { prim[0], prim[1], prim[2], prim[3] }; // PORT: in a mod's color
                Port_MoveEffects_Paint(arg0->portEffect, painted);
                Model_SetFogBlendColor(sBattleAnimCurrentOwner, painted[0], painted[1], painted[2], painted[3]);
            }
        }
        envTrack = anim->env;
        if (envTrack != NULL) {
            if (mode == 0) {
                env = envTrack + index * 4;
            } else if (anim->table->pad_00[0] == 1) {
                env = Particle_SampleEnvColorTrack(envBuf, anim, index);
            }
            SceneObject_SetMaterialAlpha((u8 *)sBattleAnimCurrentOwner, env[3]);
        }
    }
}

/* mkdraft:Particle_UpdateStageLightTints begin */
// PORT: sBattleStageLightTints is declared in a header

/* Advances a mode-6 stage lighting particle by sampling up to three RGB color tracks into sBattleStageLightTints for directional lights 0/1 and ambient light. */
void Particle_UpdateStageLightTints(BattleParticle *arg0) {
    u16 end_time;
    // Declared second so the retail stack slots line up: end_time 0x5C,
    // index 0x58, ended 0x54, time 0x50, type 0x4C, layer0 0x48, ...,
    // color2 0x28. Only end_time, index and type stay in registers.
    s32 index;
    s32 ended;
    u32 time;
    s32 type;
    Anim84100B3C *layer0;
    Anim84100B3C *layer1;
    Anim84100B3C *layer2;
    u8 buf0[4];
    u8 *color0;
    u8 buf1[4];
    u8 *color1;
    u8 buf2[4];
    u8 *color2;

    ended = 1;
    time = arg0->frame;
    layer0 = ((BattleEffectLayerCue *)arg0->descriptor)->layers[0];
    layer1 = ((BattleEffectLayerCue *)arg0->descriptor)->layers[1];
    layer2 = ((BattleEffectLayerCue *)arg0->descriptor)->layers[2];
    end_time = ((BattleEffectLayerCue *)arg0->descriptor)->endFrame;
    if (end_time != 0 && time == end_time) {
        Particle_SetFlags(arg0, 0x280);
    }

    // PORT: a layer is an Anim84100B3C, the first two fields of a BattleEffectColorTrack (same layout)
    if (layer0 != NULL) {
        type = layer0->table->pad_00[0];
        if (time > layer0->table->divisor - 1) {
            index = layer0->table->divisor - 1;
        } else {
            index = time % layer0->table->divisor;
            ended = 0;
        }
        if (layer0->frames != NULL) {
            if (type == 0) {
                color0 = layer0->frames + index * 4;
            } else if (layer0->table->pad_00[0] == 1) {
                color0 = Particle_SampleColorTrack(buf0, (BattleEffectColorTrack *)layer0, index);
            }
            sBattleStageLightTints.tints[0].r = color0[0];
            sBattleStageLightTints.tints[0].g = color0[1];
            sBattleStageLightTints.tints[0].b = color0[2];
            Port_MoveEffects_Paint(arg0->portEffect, &sBattleStageLightTints.tints[0].r); // PORT
        }
    }
    if (layer1 != NULL) {
        type = layer1->table->pad_00[0];
        if (time > layer1->table->divisor - 1) {
            index = layer1->table->divisor - 1;
        } else {
            index = time % layer1->table->divisor;
            ended = 0;
        }
        if (layer1->frames != NULL) {
            if (type == 0) {
                color1 = layer1->frames + index * 4;
            } else if (layer1->table->pad_00[0] == 1) {
                color1 = Particle_SampleColorTrack(buf1, (BattleEffectColorTrack *)layer1, index);
            }
            sBattleStageLightTints.tints[1].r = color1[0];
            sBattleStageLightTints.tints[1].g = color1[1];
            sBattleStageLightTints.tints[1].b = color1[2];
            Port_MoveEffects_Paint(arg0->portEffect, &sBattleStageLightTints.tints[1].r); // PORT
        }
    }
    if (layer2 != NULL) {
        type = layer2->table->pad_00[0];
        if (time > layer2->table->divisor - 1) {
            index = layer2->table->divisor - 1;
        } else {
            index = time % layer2->table->divisor;
            ended = 0;
        }
        if (layer2->frames != NULL) {
            if (type == 0) {
                color2 = layer2->frames + index * 4;
            } else if (layer2->table->pad_00[0] == 1) {
                color2 = Particle_SampleColorTrack(buf2, (BattleEffectColorTrack *)layer2, index);
            }
            sBattleStageLightTints.r = color2[0];
            sBattleStageLightTints.g = color2[1];
            sBattleStageLightTints.b = color2[2];
            Port_MoveEffects_Paint(arg0->portEffect, &sBattleStageLightTints.r); // PORT
        }
    }
    if (ended != 0) {
        Particle_MarkInactive(arg0);
    }
}

/* mkdraft:Particle_UpdateStageLightTints end */

/* Samples a scalar keyframe track into particle->unk_66 for computing radial offset vector unk_50. */
void Particle_UpdateRadialOffset(BattleEffectTrack *arg0, BattleParticle *arg1) {
    Func84100688Table *table;
    s16 index;
    s16 *frames;

    table = arg0->table;
    if (table == NULL) {
        arg1->velocity = arg0->values[0];
        return;
    }
    if (table->pad_00[0] == 0) {
        arg1->velocity = arg0->values[arg1->frame % table->divisor];
        return;
    }
    index = Particle_FindKeyframeIndex(table, arg1->frame);
    table = arg0->table;
    frames = table->values;
    if (index + 1 == table->divisor) {
        arg1->velocity = arg0->values[index];
        return;
    }
    arg1->velocity = Particle_LerpKeyframeS16(frames[index], frames[index + 1], arg0->values[index], arg0->values[index + 1], arg1->frame);
}

extern s32 ParticleMath_RandomRange(s32 arg0);

/* Updates a particle's forward speed scalar unk_5C from either a timed ramp/jitter descriptor or a scaled keyframe curve. */
void Particle_UpdateSpeed(BattleParticle *arg0, BattleEffectSpeed *arg1) {
    s16 index;
    Func84100688Table *table;
    s16 *frames;

    if (arg1 == NULL) {
        return;
    }
    if (arg1->ramp != NULL) {
        if (arg1->ramp->unk_00 == 0 && arg1->ramp->unk_02 == arg0->frame) {
            arg0->speed = arg1->ramp->unk_04 * 0.01f;
            if (arg1->ramp->unk_0A != 0) {
                s32 range = arg1->ramp->unk_0A;
                arg0->speed += 0.01f * (u32)ParticleMath_RandomRange(range);
            }
        }
        if (arg1->ramp->unk_02 < arg0->frame && arg1->ramp->unk_08 != 0) {
            f32 target = arg1->ramp->unk_06 * 0.01f;
            f32 step = arg1->ramp->unk_08 * 0.01f;
            if (arg0->speed < target) {
                arg0->speed += step;
                if (target < arg0->speed) {
                    arg0->speed = target;
                }
            } else {
                arg0->speed -= step;
                if (arg0->speed < target) {
                    arg0->speed = target;
                }
            }
        }
        return;
    }
    if (arg1->track != NULL) {
        index = Particle_FindKeyframeIndex(arg1->track->table, arg0->frame);
        table = arg1->track->table;
        frames = table->values;
        if (index + 1 == table->count) {
            arg0->speed = arg1->track->values[index] * 0.01f;
        } else {
            arg0->speed = Particle_LerpKeyframeS16(
                frames[index], frames[index + 1],
                arg1->track->values[index],
                arg1->track->values[index + 1],
                arg0->frame) * 0.01f;
        }
        arg0->speed *= (u16)arg0->speedScale * 0.01f;
    }
}

extern Vec3f *ParticleMath_RotateVec3fY(Vec3f *, Vec3f, Vec3s);
extern f32 D_80087E50[];
extern f32 D_80088E50[];

/* Projects particle speed unk_5C into a 3D velocity vector according to direction mode 0-8, applies optional owner scale, and adds or assigns it to unk_44. */
void Particle_ApplyDirectionalVelocity(BattleParticle *arg0, s16 arg1) {
    Vec3f velocity;
    Vec3f rotated;
    Vec3s angles;
    f32 scale;
    BattleEffectEmitter *obj;

    obj = arg0->descriptor;
    velocity.x = 0.0f;
    velocity.y = 0.0f;
    velocity.z = arg0->speed;
    rotated.x = 0.0f;
    rotated.y = 0.0f;
    rotated.z = 0.0f;
    angles.x = sBattleAnimCurrentOwner->displayObject.unk_01E.x;
    angles.y = sBattleAnimCurrentOwner->displayObject.unk_01E.y;
    angles.z = sBattleAnimCurrentOwner->displayObject.unk_01E.z;
    switch (arg1) {
    case 0:
        ParticleMath_RotateVec3fY(&rotated, velocity, angles);
        break;
    case 1:
        angles.y += 0x8000;
        ParticleMath_RotateVec3fY(&rotated, velocity, angles);
        break;
    case 2:
        angles.y += 0x4000;
        ParticleMath_RotateVec3fY(&rotated, velocity, angles);
        break;
    case 3:
        angles.y += 0xC000;
        ParticleMath_RotateVec3fY(&rotated, velocity, angles);
        break;
    case 4:
        rotated.y = velocity.z;
        break;
    case 5:
        rotated.y = -velocity.z;
        break;
    case 6:
        ParticleMath_RotateVec3fY(&rotated, velocity, arg0->rotation);
        break;
    case 7:
        rotated.x = (arg0->speed * D_80088E50[(s32)((u16)arg0->rotation.x) >> 4]) *
                   D_80087E50[(s32)((u16)arg0->rotation.y) >> 4];
        rotated.y = -arg0->speed * D_80087E50[(s32)((u16)arg0->rotation.x) >> 4];
        rotated.z = (arg0->speed * D_80088E50[(s32)((u16)arg0->rotation.x) >> 4]) *
                   D_80088E50[(s32)((u16)arg0->rotation.y) >> 4];
        break;
    case 8:
        rotated.x = (arg0->speed * D_80088E50[(s32)((u16)arg0->rotation.x) >> 4]) *
                   D_80087E50[(s32)((u16)arg0->rotation.y) >> 4];
        rotated.y = -arg0->speed * D_80087E50[(s32)((u16)arg0->rotation.x) >> 4];
        rotated.z = (arg0->speed * D_80088E50[(s32)((u16)arg0->rotation.x) >> 4]) *
                   D_80088E50[(s32)((u16)arg0->rotation.y) >> 4];
        break;
    }
    if (Particle_LacksFlags(arg0, 0x400) != 0) {
        if (obj->flags & 8) {
            scale = BattleActor_GetSpecialCueScale(arg0->owner, arg0->moveId);
        } else {
            scale = BattleActor_GetEffectScale(arg0->owner);
        }
        rotated.x *= scale * 0.01f;
        rotated.y *= scale * 0.01f;
        rotated.z *= scale * 0.01f;
    }
    if (arg1 == 8) {
        arg0->offset.x = rotated.x;
        arg0->offset.y = rotated.y;
        arg0->offset.z = rotated.z;
        return;
    }
    arg0->offset.x += rotated.x;
    arg0->offset.y += rotated.y;
    arg0->offset.z += rotated.z;
}

/* mkdraft:Particle_StepRotationAxis begin */
extern s32 ParticleMath_RandomSignedOffsetBySign(u32, s32);
extern s32 func_81100120(u32, s32);
extern s32 func_81100144(u32, s32);

/* Advances one s16 particle rotation axis by initializing its angular step at start frame (with optional random sign/range) and either approaching target or accumulating. */
void Particle_StepRotationAxis(s16 *arg0, void *arg1, u8 arg2, s16 *arg3) {
    typedef struct {
        u16 flags;
        s16 value;
        s16 minimum;
        s16 maximum;
        s16 step;
        s16 offset;
    } State;
    State *state = arg1;
    if (((s16 *)arg1)[2] == 0 || arg2 < ((s16 *)arg1)[2]) {
        if (arg2 == state->value) {
            if (state->step == 0) {
                *arg3 = state->offset;
            } else if ((state->flags & 0xFF00) == 0x200) {
                *arg3 = ParticleMath_RandomSignedOffsetBySign(state->step, state->offset);
            } else if ((state->flags & 0xFF00) == 0x100) {
                *arg3 = func_81100120(state->step, state->offset);
            } else {
                *arg3 = func_81100144(state->step, state->offset);
            }
        }
        if (arg2 >= state->value) {
            if (state->flags == 0) {
                if (state->maximum != *arg0) {
                    if (state->maximum < *arg0) {
                        *arg0 -= *arg3;
                        if (*arg0 < state->maximum) {
                            *arg0 = state->maximum;
                        }
                    } else {
                        *arg0 += *arg3;
                        if (state->maximum < *arg0) {
                            *arg0 = state->maximum;
                        }
                    }
                }
            } else {
                *arg0 += *arg3;
            }
        }
    }
}

/* Moves one f32 particle position component toward a target coordinate by a fixed step during the descriptor's active frame window. */
void Particle_StepTranslationAxis(f32 *arg0, BattleEffectDrift *arg1, u8 arg2) {
    f32 value;
    if (arg1->unk_04 != 0 && arg2 >= arg1->unk_04) {
        return;
    }
    if (arg2 < arg1->unk_02) {
        return;
    }
    value = (f32)arg1->unk_08;
    if (value == *arg0) {
        return;
    }
    if (value < *arg0) {
        *arg0 -= (f32)arg1->unk_0A;
        if (*arg0 < (f32)arg1->unk_08) {
            *arg0 = (f32)arg1->unk_08;
        }
    } else {
        *arg0 += (f32)arg1->unk_0A;
        if ((f32)arg1->unk_08 < *arg0) {
            *arg0 = (f32)arg1->unk_08;
        }
    }
}

extern s32 ParticleMath_LacksBits(void *arg0, s32 arg1);

/* Computes a particle's world scale unk_18 by multiplying its base size unk_1C by its owning Pokemon's move or species scale factor. */
void Particle_UpdateWorldScale(BattleParticle *arg0, BattleEffectEmitter *arg1) {
    f32 scale;

    scale = 1.0f;
    if (ParticleMath_LacksBits(&arg0->flags, 0x2000) && arg0->owner != NULL &&
        ParticleMath_LacksBits(&arg1->flags, 0x80) && ParticleMath_LacksBits(&arg1->flags, 0x40)) {
        if (arg1->flags & 8) {
            scale = BattleActor_GetSpecialCueScale(arg0->owner, arg0->moveId) * 0.01f;
        } else {
            scale = BattleActor_GetEffectScale(arg0->owner) * 0.01f;
        }
    }
    arg0->scale = arg0->size * scale;
}

/* mkdraft:Particle_SampleScaleTrack begin */

/* Samples a particle's scale keyframe curve into unk_1C, multiplies by random scale factor unk_62, and updates world scale unk_18. */
void Particle_SampleScaleTrack(BattleParticle *arg0, BattleEffectTrack *arg1, BattleEffectEmitter *arg2) {
    Func84100688Table *table;
    s16 index;
    s16 *frames;
    s32 phase;

    if (arg1 != NULL) {
        index = Particle_FindKeyframeIndex(arg1->table, arg0->frame);
        table = arg1->table;
        frames = table->values;
        if (table->mode == 0) {
            phase = arg0->frame % table->divisor;
        } else {
            phase = arg0->frame;
        }
        if (index + 1 == table->count) {
            arg0->size = (f32)arg1->values[index];
        } else {
            arg0->size = (f32)Particle_LerpKeyframeS16(frames[index], frames[index + 1], arg1->values[index], arg1->values[index + 1], phase);
        }
        arg0->size *= (f32)(u16)arg0->sizeScale * 0.001f * 0.001f;
        Particle_UpdateWorldScale(arg0, arg2);
    }
}

/* mkdraft:Particle_SampleScaleTrack end */

extern void fragment27_main(u32 *,u32);

extern s32 ParticleMath_HasBits(void *arg0, s32 arg1);

/* Runs per-frame simulation for a standard particle (modes 0, 1, 7): anchor/camera-ray tracking, size ramp, rotation/translation/radial/velocity/gravity motion, color tracks, and alpha fades. */
void Particle_UpdateStandard(BattleParticle *arg0) {
    f32 scale;
    BattleEffectEmitter *state;
    s32 target;
    s16 *size_track;
    f32 step,end;
    BattleEffectMotion *motion;
    BattleEffectDynamics *dynamics;
    BattleEffectSpin *(*rotation)[3];
    BattleEffectDrift *(*position)[3];
    BattleEffectTrack *velocity;
    Vec3f vector;
    u32 frame;
    u32 raw;
    BattleEffectColorTrack *colors;
    u32 mode;
    u8 prim_buf[4];
    u8 *prim;
    u8 env_buf[4];
    u8 *env;
    BattleEffectFade *fade_pair;
    s32 current;
    s32 changed;
    BattleEffectFadeIn *fade;
    s32 start;
    u8 *fade_out;
    state=arg0->descriptor;
    if(state!=NULL) {
        if(ParticleMath_HasBits((s32 *)&state->flags,0x20000)) BattleAnim_UpdateParticleAnchor(arg0);
        if(ParticleMath_HasBits((s32 *)&state->flags,1)) BattleAnim_GetPointAlongCameraRay(&arg0->anchor,(f32)state->look->rayDistance);
        if(state->shape && state->shape->scales) {
            size_track=state->shape->scales[arg0->shapeIndex];
            if(size_track && size_track[2]) {
                if(arg0->frame>=size_track[3]) {
                    step=size_track[2]*0.001f;
                    end=size_track[1]*0.001f;
                    if(arg0->size<end) {
                        arg0->size+=step;
                        if(end<arg0->size) arg0->size=end;
                    } else if(end<arg0->size) {
                        arg0->size-=step;
                        if(arg0->size<end) arg0->size=end;
                    }
                }
                Particle_UpdateWorldScale(arg0,state);
            }
        }
        if(state->spawn) {
            motion=state->spawn->motion;
            if(motion) {
                dynamics=motion->dynamics;
                rotation=motion->spin;
                position=motion->drift;
                velocity=motion->velocity;
                if(state->flags&8) scale=BattleActor_GetSpecialCueScale(arg0->owner,arg0->moveId)*0.01f;
                else scale=BattleActor_GetEffectScale(arg0->owner)*0.01f;
                if(rotation) {
                    if((*rotation)[0]) Particle_StepRotationAxis(&arg0->rotation.x,(*rotation)[0],arg0->frame,&arg0->rotationStep.x);
                    if((*rotation)[1]) Particle_StepRotationAxis(&arg0->rotation.y,(*rotation)[1],arg0->frame,&arg0->rotationStep.y);
                    if((*rotation)[2]) Particle_StepRotationAxis(&arg0->rotation.z,(*rotation)[2],arg0->frame,&arg0->rotationStep.z);
                }
                if(position) {
                    if((*position)[0]) Particle_StepTranslationAxis(&arg0->offset.x,(*position)[0],arg0->frame);
                    if((*position)[1]) Particle_StepTranslationAxis(&arg0->offset.y,(*position)[1],arg0->frame);
                    if((*position)[2]) Particle_StepTranslationAxis(&arg0->offset.z,(*position)[2],arg0->frame);
                }
                if(velocity) {
                    vector.x=vector.y=vector.z=0.0f;
                    Particle_UpdateRadialOffset(velocity,arg0);
                    vector.z=arg0->velocity*scale;
                    ParticleMath_RotateVec3fY(&arg0->travel,vector,*(Vec3s *)&arg0->rotation);
                }
                if(dynamics) {
                    if(dynamics->speed) {
                        Particle_UpdateSpeed(arg0,dynamics->speed);
                        Particle_ApplyDirectionalVelocity(arg0,dynamics->speed->direction);
                    }
                    if(dynamics->rise) {
                        if(dynamics->rise->unk_00==arg0->frame && dynamics->rise->unk_01==0) arg0->rise=dynamics->rise->unk_04;
                        if(arg0->frame>=dynamics->rise->unk_00) {
                            if(dynamics->rise->unk_01>0) {
                                arg0->rise+=dynamics->rise->unk_01;
                                if(arg0->rise>dynamics->rise->unk_04) arg0->rise=dynamics->rise->unk_04;
                            } else if(dynamics->rise->unk_01<0) {
                                arg0->rise+=dynamics->rise->unk_01;
                                if(arg0->rise<dynamics->rise->unk_04) arg0->rise=dynamics->rise->unk_04;
                            }
                            if(arg0->heightPercent==100) arg0->offset.y+=0.01f*(arg0->rise)*scale;
                            else arg0->offset.y+=((u32) arg0->heightPercent/100.0f)*0.01f*(arg0->rise)*scale;
                        }
                    }
                    if(dynamics->fall && arg0->frame>=dynamics->fall->unk_00) arg0->offset.y-=0.01f*(dynamics->fall->unk_02)*scale;
                }
            }
            if(state->spawn->size) Particle_SampleScaleTrack(arg0,*state->spawn->size,state);
        }
        if(ParticleMath_HasBits((s32 *)&state->flags,0x10000)) BattleAnim_GetCameraEyeRotationY((u8 *)&arg0->rotation.y);
        if(state->look) {
            if(ParticleMath_HasBits((s32 *)&state->flags,2)) {
                if(state->look->endFrame==arg0->frame) Particle_SetFlags(arg0,128);
            } else {
                if(state->look->endFrame && state->look->endFrame==arg0->frame) Particle_MarkInactive(arg0);
            }
            if(state->look->colors && state->look->colors->table) {
                colors=state->look->colors;
                mode=colors->table->pad_00[0];
                raw=arg0->frame;
                if(raw>=colors->table->divisor) raw=colors->table->divisor-1;
                frame=raw%colors->table->divisor;
                if(colors->prim) {
                    if(mode==0) prim=colors->prim+frame*4;
                    else if(colors->table->pad_00[0]==1) prim=Particle_SamplePrimColorTrack(prim_buf,colors,frame);
                    arg0->primR=prim[0];arg0->primG=prim[1];arg0->primB=prim[2];arg0->primA=prim[3];
                }
                if(colors->env) {
                    if(mode==0) env=colors->env+frame*4;
                    else if(colors->table->pad_00[0]==1) env=Particle_SampleEnvColorTrack(env_buf,colors,frame);
                    arg0->envR=env[0];arg0->envG=env[1];arg0->envB=env[2];arg0->envA=env[3];
                }
            }
            fade_pair=state->look->fade;
            if(fade_pair) {
                changed=0;
                if(fade_pair->fadeIn) {
                    fade=fade_pair->fadeIn;
                    start=0;
                    if(arg0->flags&0x80000) { if(sForcedSwitchFadeTrigger) start=1; }
                    else if(arg0->flags&1) {
                        if(BattleAnim_GetImpactPhaseFlag()) { arg0->unk_82++;if(arg0->unk_82>=fade->frame) start=1; }
                    } else if(arg0->frame>=fade->frame) start=1;
                    if(start) {
                        changed=1;
                        if(ParticleMath_LacksBits((s32 *)&state->flags,512) || ParticleMath_HasBits((s32 *)&state->flags,2048)) fragment27_main(&arg0->flags,16);
                        current=arg0->primA;target=fade->target;
                        if(current<target) { current+=fade->step;if(target<current) current=target; }
                        else if(target<current) { current-=fade->step;if(current<target) current=target; }
                        arg0->primA=current;
                        if(ParticleMath_HasBits((s32 *)&state->flags,0x40000000) && fade->target==arg0->primA) Particle_MarkInactive(arg0);
                        if(ParticleMath_HasBits((s32 *)&state->flags,4096)) { fragment27_main(&arg0->flags,32);arg0->envA=arg0->primA; }
                    }
                }
                if(state->look->fade->fadeOut && !changed) {
                    fade_out=state->look->fade->fadeOut;
                    if(arg0->frame>=fade_out[3]) {
                        if(ParticleMath_LacksBits((s32 *)&state->flags,512) || ParticleMath_HasBits((s32 *)&state->flags,2048)) fragment27_main(&arg0->flags,16);
                        current=arg0->primA;target=fade_out[1];
                        if(current<target) { current+=fade_out[2];if(target<current) current=target; }
                        else if(target<current) { current-=fade_out[2];if(current<target) current=target; }
                        arg0->primA=current;
                        if(ParticleMath_HasBits((s32 *)&state->flags,4096)) { fragment27_main(&arg0->flags,32);arg0->envA=arg0->primA; }
                    }
                }
            }
        }
    }
}

// PORT: sParticleSharedAnchors is declared in a header
// PORT: GeoRender_FindAnchorPosition is declared in 229E0.h

/* Writes anchor 1's world position from a particle's display object into the shared anchor array sParticleSharedAnchors when configured by its descriptor. */
void Particle_RecordAnchorPosition(S1_unk_D_86002F58_004_000 *arg0, BattleEffectEmitter *arg1) {
    BattleEffectSpawnSet *temp_v1;
    BattleEffectAnchor *temp_v0;

    if (arg1 != NULL) {
        temp_v1 = arg1->spawn;
        if (temp_v1 != NULL) {
            temp_v0 = temp_v1->anchor;
            if ((temp_v0 != NULL) && (temp_v0->kind == 0)) {
                GeoRender_FindAnchorPosition((u8 *)arg0, 1, (S1_Vec3f *)((u8 *)&sParticleSharedAnchors + temp_v0->index * 0xC) /* PORT: a pointer (was truncated to 32 bits) */);
            }
        }
    }
}

/* mkdraft:Particle_UpdateTransformAndModel begin */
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

// PORT: the move-effect sky backdrops drawn on the camera ray (see Particle_UpdateTransformAndModel)
static s32 Port_IsSkyBackdropModel(const BattleEffectLook *look) {
    if (look == NULL) {
        return 0;
    }
    switch (look->modelId) {
        case 327: // Synthesis
        case 329: // Morning Sun
        case 334: // Moonlight
        case 389: // Sunny Day
            return 1;
    }
    return 0;
}

/* mkdraft:Particle_UpdateTransformAndModel begin */
void Particle_UpdateTransformAndModel(BattleParticle *arg0) {
    BattleEffectEmitter *sp24;
    u8 temp_v0;

    sp24 = arg0->descriptor;
    temp_v0 = arg0->mode;
    switch (temp_v0) {                              /* irregular */
    case 0:
        Particle_UpdateStandard(arg0);
        break;
    case 1:
        Particle_UpdateStandard(arg0);
        break;
    case 7:
        Particle_UpdateStandard(arg0);
        break;
    }
    arg0->position.x = (f32) (arg0->anchor.x + arg0->origin.x + arg0->offset.x + arg0->travel.x);
    arg0->position.y = (f32) (arg0->anchor.y + arg0->origin.y + arg0->offset.y + arg0->travel.y);
    arg0->position.z = (f32) (arg0->anchor.z + arg0->origin.z + arg0->offset.z + arg0->travel.z);
    Particle_RecordAnchorPosition(arg0->model, sp24);
    if (arg0->model != NULL) {
        arg0->model->unk_024.x = (f32) arg0->position.x;
        arg0->model->unk_024.y = (f32) arg0->position.y;
        arg0->model->unk_024.z = (f32) arg0->position.z;
        arg0->model->unk_030.x = (f32) arg0->scale * Port_MoveEffects_Scale(arg0->portEffect); // PORT: a mod's effect has a size of its own
        arg0->model->unk_030.y = arg0->model->unk_030.x;
        arg0->model->unk_030.z = arg0->model->unk_030.x;
        // PORT: an effect placed along the camera's view ray (emitter flag 1: the full-screen glows of Leer, Scary Face,
        // Glare and Fly's dive, models 486, 469, 476 and 450) is sized for the 4:3 view and left the corners of a 16:9
        // picture bare; widen it across the view like the effect grids (unchanged at 4:3). Waterfall's falling-water
        // wall (model 316) is placed at the attacker and sized with it; with a small attacker and a moving camera (Mantine
        // in a gym) its sides showed in a 16:9 picture, so it is widened too, but along its x only: as drawn (rotation.y
        // +-0x4000) its x runs across the view and its z away from the camera (checked by scaling each alone), and
        // stretching z lowered its top edge into view (a strip of arena above the water late in the move, 16:9 only).
        // Its y is widened as well, so the wall is taller: sized with a small attacker (Chinchou, Qwilfish, Mew,
        // Flareon, Umbreon, Exeggcute, Nidorina) its top edge shows below the top of the picture, at 4:3 on the N64 too
        // (a strip of arena above the water). bike chose to cover it at 16:9 only, so 4:3 still matches ares.
        // The sky backdrops of Synthesis (model 327, a cloudy blue sky with a sun), Morning Sun (329, a dark dawn sky
        // with a rising sun), Moonlight (334, a starry night sky with a full moon) and Sunny Day (389, a clear blue sky with a sun) are
        // placed on the camera ray too, but they are built facing the camera along another axis: their y runs across
        // the view, x up it and z away from the camera (checked by scaling each alone). Widened like the glows, the
        // moon and suns came out as tall ovals and the sky itself was pushed out of view, leaving the arena behind
        // them. They already cover a 16:9 picture as they are, so they are left at their 4:3 size.
        if (sp24 != NULL && (sp24->flags & 1) && !Port_IsSkyBackdropModel(sp24->look)) {
            arg0->model->unk_030.x = Port_WidenEffectGridX(arg0->model->unk_030.x);
            arg0->model->unk_030.z = Port_WidenEffectGridX(arg0->model->unk_030.z);
        } else if (sp24 != NULL && sp24->look != NULL && sp24->look->modelId == 316) {
            arg0->model->unk_030.x = Port_WidenEffectGridX(arg0->model->unk_030.x);
            arg0->model->unk_030.y = Port_WidenEffectGridX(arg0->model->unk_030.y);
        }
        arg0->model->unk_01E.x = (s16) arg0->rotation.x;
        arg0->model->unk_01E.y = (s16) arg0->rotation.y;
        arg0->model->unk_01E.z = (s16) arg0->rotation.z;
        arg0->model->materialAlpha = (u8) arg0->primA;
    }
}

/* mkdraft:Particle_UpdateTransformAndModel end */

extern s32 ParticleMath_LacksBits(void *arg0, s32 arg1);
extern s32 ParticleMath_HasBits(void *arg0, s32 arg1);
extern s32 ModelAnim_IsFinished(void *arg0);

/* Marks a mode-0 model particle inactive once its non-looping display-object transform animation finishes forward or in reverse. */
void Particle_CheckModelAnimEnd(BattleParticle *arg0) {
    BattleEffectEmitter *state = arg0->descriptor;
    if (arg0->model == NULL) return;
    if (state == NULL) return;
    if (arg0->model->unk_040.unk_04 == NULL) return;
    if ((Port_ModelAnimFlags(arg0->model->unk_040.unk_04) & 2) == 0) return; // PORT: the curve's flags (raw BE data; was a native s16 read)
    if (ParticleMath_LacksBits(&state->flags, 0x2000) == 0) return;
    if (ParticleMath_HasBits(&state->flags, 0x4000) != 0) {
        if (arg0->model->unk_040.unk_08 == 0) Particle_MarkInactive(arg0);
    } else if (ModelAnim_IsFinished(arg0->model) != 0) Particle_MarkInactive(arg0);
}

// Updates each active record (nonzero byte 0x98) of the 300 156-byte records at
// sParticlePool according to its mode byte unk_7C.
void Particle_UpdatePool(void) {
    s32 i;
    BattleParticle *record = sParticlePool;

    for (i = 0; i < 300; i++, record++) {
        if (record->active == 0) {
            continue;
        }
        switch (record->mode) {
            case 0:
                Particle_UpdateTransformAndModel(record);
                Particle_CheckModelAnimEnd(record);
                break;
            case 1:
                if (Particle_LacksFlags(record, 0x800)) {
                    Particle_UpdateTransformAndModel(record);
                }
                break;
            case 7:
                if (Particle_LacksFlags(record, 0x800)) {
                    Particle_UpdateTransformAndModel(record);
                }
                break;
            case 2:
                Particle_UpdateColorOverlay(record);
                break;
            case 4:
                BattleAnim_GetPointAlongCameraRay(&record->model->unk_024, 50.0f);
                Particle_UpdateColorOverlay(record);
                break;
            case 8:
                Particle_UpdateColorOverlay(record);
                break;
            case 5:
                Particle_UpdateOwnerModelTint(record);
                break;
            case 6:
                Particle_UpdateStageLightTints(record);
                break;
            case 3:
                break;
        }
        if (Particle_ShouldDestroy(record)) {
            BattleAnim_ReleaseParticleDisplayObject(record);
            Particle_Free(record);
        }
    }
}

// Passes the record's position (0x20), rotation (0x6A) and scale (0x18) to the
// handler for type, all defined in fragment79_372DE0.
//@src/fragments/79/fragment79_372DE0.c
void Particle_PushDrawMatrix(BattleParticle *record, S1_unk_D_86002F34_00C *matrix, s32 type) {
    f32 scale = record->scale * Port_MoveEffects_Scale(record->portEffect); // PORT: was record->scale below
    // PORT: Smooth motion: every particle's matrix comes from the same call site, so name the particle (its slot,
    // what spawned it, the move) or the in-between pictures cannot pair a pool that grows or shrinks (the Poke Ball
    // send-out sparkles turned whole frames into scene cuts)
    Port_InterpSubject(record, record->descriptor, record->moveId);
    switch (type) {
        case 0:
            ParticleGfx_PushTransformMatrix(record->position, record->rotation, scale);
            break;
        case 1:
            ParticleGfx_PushBillboardMatrix(matrix, record->position, scale);
            break;
        case 2:
            ParticleGfx_PushTransformMatrixYScaled(record->position, record->rotation, scale);
            break;
        case 3:
            ParticleGfx_PushBillboardRotatedMatrixYScaled(matrix, record->position, scale, record->rotation.z);
            break;
        case 4:
            ParticleGfx_PushBillboardRotatedMatrix(matrix, record->position, scale, record->rotation.z);
            break;
        case 5:
            ParticleGfx_Push2DTransform(record->position.x, record->position.y, record->rotation.z, scale);
            break;
        case 6:
            ParticleGfx_Push2DTransformYScaled(record->position.x, record->position.y, record->rotation.z, scale);
            break;
    }
    Port_InterpSubject(NULL, NULL, 0);
}

extern Gfx *D_800D0510;

// Load the other player's color buffer as an RGBA16 texture.
//@src/fragments/79/fragment79_38D510.c
//@src/7A50.c
Gfx *Particle_LoadOpponentPortraitTex(Gfx *arg0, BattleParticle *arg1) {
    GfxImage *image;
    u32 width;
    u32 height;

    image = BattleActor_GetThumbnailImage(BattleActor_GetOpponent(arg1->owner)); // PORT: typed (was the third word of the record)
    width = image->width;
    height = image->height;
    gDPSetCombineMode(arg0++, G_CC_MODULATEI_PRIM, G_CC_PASS2);
    gDPLoadTextureTile(arg0++, image->img_p, G_IM_FMT_RGBA, G_IM_SIZ_16b,
                      width, height, 0, 0, width - 1, height - 1, 0,
                      G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                      G_TX_NOLOD, G_TX_NOLOD);
    gDPSetRenderMode(D_800D0510++, 0x0C184A50, 0);
    return arg0;
}

/* mkdraft:Particle_SetRenderMode begin */
extern Gfx *D_800D0510;

/* mkdraft:Particle_SetRenderMode begin */
void Particle_SetRenderMode(u16 arg0, BattleParticle *arg1) {
    u16 flags = arg0;

    switch (flags & 0x3F) {
    case 0x3F:
        D_800D0510 = Particle_LoadOpponentPortraitTex(D_800D0510, arg1);
        return;
    case 1:
        switch (((flags & 0x40) >> 6) + ((flags & 0x80) >> 6)) {
        case 0:
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            break;
        case 1:
            gDPSetRenderMode(D_800D0510++, 0x0C192048, 0);
            break;
        case 2:
            gDPSetRenderMode(D_800D0510++, 0x0C192230, 0);
            break;
        case 3:
            gDPSetRenderMode(D_800D0510++, 0x0C192078, 0);
            break;
        }
        return;
    case 6:
        switch (((flags & 0x40) >> 6) + ((flags & 0x80) >> 6)) {
        case 0:
            gDPSetRenderMode(D_800D0510++, 0x0C184240, 0);
            break;
        case 1:
            gDPSetRenderMode(D_800D0510++, 0x0C1841C8, 0);
            break;
        case 2:
            gDPSetRenderMode(D_800D0510++, 0x0C184A50, 0);
            break;
        case 3:
            gDPSetRenderMode(D_800D0510++, 0x0C1849D8, 0);
            break;
        }
        return;
    case 4:
        switch (((flags & 0x40) >> 6) + ((flags & 0x80) >> 6)) {
        case 0:
            gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
            break;
        case 1:
            gDPSetRenderMode(D_800D0510++, 0x0C193048, 0);
            break;
        case 2:
            gDPSetRenderMode(D_800D0510++, 0x0C193078, 0);
            break;
        case 3:
            gDPSetRenderMode(D_800D0510++, 0x0C193078, 0);
            break;
        }
        return;
    }
    gDPSetRenderMode(D_800D0510++, 0x0C184240, 0);
}

/* mkdraft:Particle_SetRenderMode end */

// PORT: Util_ConvertAddrToVirtAddr is declared in memmap.h
extern void func_8100348C(u8 *arg0, void *arg1);

// PORT: an effect model list in a loaded resource blob, kept big-endian with N64 links: {u16 type, u16 count, link
// to count 0x10-byte parts {link to the part's material layers, u16 at 6 the render mode, link to its display list}}.
static void *Port_EffectLink(const u8 *p) {
    u32 link = Port_ReadBE32(p);
    return link != 0 ? (void *)Util_ConvertAddrToVirtAddr(link) : NULL;
}

static void Port_DrawEffectPart(BattleParticle *record, u8 *part) {
    func_8100348C((u8 *)record, Port_EffectLink(part));
    Particle_SetRenderMode(Port_ReadBE16(part + 6), record);
    gSPDisplayList(D_800D0510++, Port_EffectLink(part + 8));
}

/* Pushes a particle's transform matrix and renders each display-list sub-part of its sBattleAnimAssetPointers asset with material callback func_8100348C and render mode. */
void Particle_DrawModel(BattleParticle *record, BattleEffectEmitter *arg1, void *matrix) { // PORT: matrix is the camera node (was s32)
    s16 *id;
    u8 *entry;
    u8 *model;
    u16 type;
    u16 count;
    s32 i;

    if (arg1 != NULL && arg1->look != NULL && *(id = &arg1->look->modelId) != 0) { // PORT: typed (was the word at +0x14)
        Gfx *start; // PORT
        entry = (u8 *)Util_ConvertAddrToVirtAddr((uintptr_t)Port_MoveEffects_Asset(record->portEffect, *id, sBattleAnimAssetPointers[*id])); // PORT: resource entries keep pseudo addresses
        model = Port_EffectLink(entry + 4); // PORT: big-endian blob data (see Port_EffectLink)
        type = Port_ReadBE16(entry);
        count = Port_ReadBE16(entry + 2);
        Particle_PushDrawMatrix(record, matrix, type);
        start = D_800D0510;
        for (i = 0; i < count; i++) {
            Port_DrawEffectPart(record, model); // PORT: draw callback, render mode and display list of the part
            model += 0x10;
        }
        Port_MoveEffects_PaintList(record->portEffect, start, 0); // PORT: in a mod's color
    }
}

/* Pushes a particle's 2D transform matrix and draws the fixed full-screen overlay quad asset sBattleAnimScreenQuadAsset. */
void Particle_DrawScreenOverlayQuad(BattleParticle *record, void *matrix) { // PORT: matrix is the camera node (was s32)
    u8 *entry;
    u8 *model;
    u16 type;

    entry = (u8 *)Util_ConvertAddrToVirtAddr((uintptr_t)sBattleAnimScreenQuadAsset); // PORT: resource entries keep pseudo addresses
    model = Port_EffectLink(entry + 4); // PORT: big-endian blob data (see Port_EffectLink)
    type = Port_ReadBE16(entry);
    Particle_PushDrawMatrix(record, matrix, type);
    Port_DrawEffectPart(record, model);
}

// PORT: D_80094910 is declared in 229E0.h (a ModelFrame *)
extern Mtx *gPortMirrorMatrix; // PORT: 39C70.c

/* Renders all visible 3D world particles whose render-layer assignment matches the active viewport layer D_80094910->unk_18. */
void Particle_RenderWorld(S1_unk_D_86002F34_00C *arg0) { // PORT: the camera node (was s32)
    s32 i;
    s32 result;
    BattleParticle *record;
    BattleEffectEmitter *child;

    record = sParticlePool;
    for (i = 0; i < 0x12C; i++, record++) {
        // PORT: what fills the view (placed on the camera's ray) has no mirror image in an arena mod's water
        if (gPortMirrorMatrix != NULL && record->descriptor != NULL && (((BattleEffectEmitter *)record->descriptor)->flags & 1)) continue;
        if (record->active != 0) {
            if (Particle_LacksFlags(record, 0x102800) != 0) {
                if (Particle_HasFlags(record, 0x1000) != 0) {
                    child = record->descriptor;
                    result = 0;
                    if ((child != NULL) && ((child->flags2 & 2) != 0)) {
                        result = 3;
                    }
                    if (result == ((ModelFrame *)D_80094910)->unk_18 /* PORT: typed (was N64 offset 0x18) */) {
                        Particle_DrawModel(record, child, arg0);
                    }
                }
            }
        }
    }
}

/* Renders all visible 2D orthographic particles, drawing normal assets via Particle_DrawModel or the full-screen quad via Particle_DrawScreenOverlayQuad when flag 0x4000 is set. */
void Particle_RenderOrtho(S1_unk_D_86002F34_00C *arg0) { // PORT: the camera node (was s32)
    s32 mask = 0x100800;
    s32 i;
    BattleParticle *record;

    record = sParticlePool;
    for (i = 0; i < 0x12C; i++, record++) {
        if ((record->active != 0) && (Particle_LacksFlags(record, mask) != 0) && (Particle_HasFlags(record, 0x1000) != 0) && (Particle_HasFlags(record, 0x2000) != 0)) {
            if (Particle_LacksFlags(record, 0x4000) != 0) {
                BattleEffectEmitter *child = record->descriptor;
                Particle_DrawModel(record, child, arg0);
            } else {
                Particle_DrawScreenOverlayQuad(record, arg0);
            }
        }
    }
}
