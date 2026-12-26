#include "229E0.h"
#include "3EA20.h"

// PORT (from Stadion's model_animation.c): animation data of models loaded from ROM is big-endian (32-bit addresses,
// 16-bit samples, bit-packed streams of 16-bit words); data defined in C is native. sRaw is set for the animation
// being evaluated and the accessors below swap when it is set. ROM data is a model blob or an animation file the
// loader registered (Port_VIsRaw).
static s32 sRaw;
#define ANIM_RAW(p) Port_VIsRaw((const void *)(p))
static inline u16 Anim_U16(const void *p) {
    return sRaw ? Port_ReadBE16((const u8 *)p) : *(const u16 *)p;
}
static inline s16 Anim_S16(const void *p) {
    return (s16)Anim_U16(p);
}
// a curve or event header (raw-ness decided from its own address)
static s16 Anim_HeaderS16(const void *d, s32 off) {
    return ANIM_RAW(d) ? (s16)Port_ReadBE16((const u8 *)d + off) : *(const s16 *)((const u8 *)d + off);
}
static u32 Anim_HeaderU32(const void *d, s32 off) {
    return ANIM_RAW(d) ? Port_ReadBE32((const u8 *)d + off) : *(const u32 *)((const u8 *)d + off);
}
#define HDR_FLAGS(d) Anim_HeaderS16(d, 0x00)
#define HDR_START(d) Anim_HeaderS16(d, 0x04)
#define HDR_LOOP(d) Anim_HeaderS16(d, 0x06)
#define HDR_COUNT(d) ((u16)Anim_HeaderS16(d, 0x08))
#define HDR_END(d) ((u16)Anim_HeaderS16(d, 0x0A))
// channel entry fields (u8 counts at 0..3, u16 at 4/6/8) and sample arrays
#define CH16(ch, off) Anim_U16((const u8 *)(ch) + (off))
#define ARR16(arr, i) Anim_S16(&((const s16 *)(arr))[i])

static s16 Anim_PackedBitsReadSigned(s16 *packed, s32 offset, s32 length) {
    if (!sRaw) {
        return PackedBits_ReadSigned(packed, offset, length);
    } else {
        // the same bit stream read from big-endian 16-bit words
        const u8 *w = (const u8 *)&packed[(offset * length) / 16];
        s32 v = (s32)Port_ReadBE32(w);
        v <<= ((offset * length) % 16);
        v >>= (32 - length);
        return (s16)v;
    }
}


f32 ModelAnim_EvaluateTranslationChannel(S1_unk_D_800ABCC0* arg0, s32 arg1) {
    f32 ret;
    s32 var_a2;
    S1_unk_D_800ABCC0_008* temp_v0 = &arg0->channels[arg1];
    sRaw = ANIM_RAW(arg0->curveData); // PORT

    if (temp_v0->translationKeyCount == 1) {
        ret = CH16(temp_v0, 0x04) / 1000.0f;
    } else {
        if (arg0->currentFrame < temp_v0->translationKeyCount) {
            var_a2 = CH16(temp_v0, 0x04) + arg0->currentFrame;
        } else {
            var_a2 = (CH16(temp_v0, 0x04) + temp_v0->translationKeyCount) - 1;
        }

        ret = ARR16(arg0->translationValues, var_a2) / 1000.0f;
    }

    return ret;
}

s16 ModelAnim_EvaluateRotationChannel(S1_unk_D_800ABCC0* arg0, s32 arg1) {
    s32 var_a1;
    s16 var_v1;
    S1_unk_D_800ABCC0_008* temp_v0 = &arg0->channels[arg1];
    sRaw = ANIM_RAW(arg0->curveData); // PORT

    if (temp_v0->rotationKeyCount == 1) {
        var_v1 = CH16(temp_v0, 0x06) * 0x10;
    } else {
        if (arg0->currentFrame < temp_v0->rotationKeyCount) {
            var_a1 = CH16(temp_v0, 0x06) + arg0->currentFrame;
        } else {
            var_a1 = (CH16(temp_v0, 0x06) + temp_v0->rotationKeyCount) - 1;
        }
        var_v1 = Anim_PackedBitsReadSigned(arg0->rotationValues, var_a1, 0xC) * 0x10;
    }
    return var_v1;
}

f32 ModelAnim_EvaluateScaleChannel(S1_unk_D_800ABCC0* arg0, s32 arg1) {
    f32 var_fv1;
    s16 var_a2;
    s32 var_a1;
    S1_unk_D_800ABCC0_008* temp_v0 = &arg0->channels[arg1];
    sRaw = ANIM_RAW(arg0->curveData); // PORT

    if (temp_v0->scaleKeyCount == 1) {
        if (arg0->flags & 4) {
            var_fv1 = (s16)CH16(temp_v0, 0x08);
        } else {
            var_a2 = CH16(temp_v0, 0x08) * 0x10;
            var_fv1 = var_a2 >> 4;
        }
    } else {
        if (arg0->currentFrame < temp_v0->scaleKeyCount) {
            var_a1 = CH16(temp_v0, 0x08) + arg0->currentFrame;
        } else {
            var_a1 = (CH16(temp_v0, 0x08) + temp_v0->scaleKeyCount) - 1;
        }

        if (arg0->flags & 4) {
            var_fv1 = Anim_PackedBitsReadSigned(arg0->scaleValues, var_a1, 0x10);
        } else {
            var_fv1 = Anim_PackedBitsReadSigned(arg0->scaleValues, var_a1, 0xC);
        }
    }

    return var_fv1;
}

// PORT: the keyframes are read through ARR16 (big-endian in ROM data), as in Stadion
// arg0: keyframes of 3 s16 each {frame, value, tangent}.
f32 ModelAnim_InterpolateKeyframe(S1_Vec3s* arg0v, s16 arg1, s16 arg2) {
    s16 *arg0 = (s16 *)arg0v;
    f32 y;
    s32 i;
    f32 x;
    f32 var_fv1;

    if (ARR16(arg0, 0) >= arg2) {
        var_fv1 = ARR16(arg0, 1);
    } else {
        if (arg2 >= ARR16(arg0, (arg1 - 1) * 3 + 0)) {
            var_fv1 = ARR16(arg0, (arg1 - 1) * 3 + 1);
        } else {
            for (i = 0; i < arg1 - 2; i++) {
                if (arg2 < ARR16(arg0, (i + 1) * 3 + 0)) {
                    break;
                }
            }

            x = (arg2 - ARR16(arg0, i * 3 + 0)) / 30.0f;
            y = 30.0f / (ARR16(arg0, (i + 1) * 3 + 0) - ARR16(arg0, i * 3 + 0));

            var_fv1 = (ARR16(arg0, i * 3 + 1) * (((2.0f * x * x * x * y * y * y) - 3.0f * x * x * y * y) + 1.0f))
                    + (ARR16(arg0, (i + 1) * 3 + 1) * ((-2.0f * x * x * x * y * y * y) + 3.0f * x * x * y * y))
                    + (ARR16(arg0, i * 3 + 2) * ((x * x * x * y * y - (2.0f * x * x * y)) + x))
                    + (ARR16(arg0, (i + 1) * 3 + 2) * (x * x * x * y * y - (x * x * y)));
        }
    }
    return var_fv1;
}

// arg0: keyframes of 4 s16 each {frame, value, in tangent, out tangent}.
f32 ModelAnim_InterpolateKeyframeTangent(S1_unk_func_80016B30_arg0* arg0v, s16 arg1, s16 arg2) {
    s16 *arg0 = (s16 *)arg0v;
    f32 y;
    s32 i;
    f32 x;
    f32 var_fv1;

    if (ARR16(arg0, 0) >= arg2) {
        var_fv1 = ARR16(arg0, 1);
    } else {
        if (arg2 >= ARR16(arg0, (arg1 - 1) * 4 + 0)) {
            var_fv1 = ARR16(arg0, (arg1 - 1) * 4 + 1);
        } else {
            for (i = 0; i < arg1 - 2; i++) {
                if (arg2 < ARR16(arg0, (i + 1) * 4 + 0)) {
                    break;
                }
            }

            x = (arg2 - ARR16(arg0, i * 4 + 0)) / 30.0f;
            y = 30.0f / (ARR16(arg0, (i + 1) * 4 + 0) - ARR16(arg0, i * 4 + 0));

            var_fv1 = (ARR16(arg0, i * 4 + 1) * (((2.0f * x * x * x * y * y * y) - 3.0f * x * x * y * y) + 1.0f))
                    + (ARR16(arg0, (i + 1) * 4 + 1) * ((-2.0f * x * x * x * y * y * y) + 3.0f * x * x * y * y))
                    + (ARR16(arg0, i * 4 + 3) * ((x * x * x * y * y - (2.0f * x * x * y)) + x))
                    + (ARR16(arg0, (i + 1) * 4 + 2) * (x * x * x * y * y - (x * x * y)));
        }
    }
    return var_fv1;
}

f32 ModelAnim_EvaluateTranslationCurve(S1_unk_D_800ABCC0* arg0, s32 arg1) {
    f32 var_fv1;
    S1_unk_D_800ABCC0_008* temp_v0 = &arg0->channels[arg1];
    sRaw = ANIM_RAW(arg0->curveData); // PORT
    s16* tmp;

    if (temp_v0->translationKeyCount < 2) {
        var_fv1 = (s16)CH16(temp_v0, 0x04) / 100.0f;
    } else {
        tmp = &arg0->translationValues[CH16(temp_v0, 0x04)];
        if (temp_v0->unk_03 & 4) {
            var_fv1 = ModelAnim_InterpolateKeyframeTangent(tmp, temp_v0->translationKeyCount, arg0->currentFrame) / 100.0f;
        } else {
            var_fv1 = ModelAnim_InterpolateKeyframe(tmp, temp_v0->translationKeyCount, arg0->currentFrame) / 100.0f;
        }
    }
    return var_fv1;
}

s16 ModelAnim_EvaluateRotationCurve(S1_unk_D_800ABCC0* arg0, s32 arg1) {
    f32 var_fv1;
    s16* temp_a0;
    S1_unk_D_800ABCC0_008* temp_v0 = &arg0->channels[arg1];
    sRaw = ANIM_RAW(arg0->curveData); // PORT

    if (temp_v0->rotationKeyCount < 2) {
        var_fv1 = (s16)CH16(temp_v0, 0x06) / 10.0f;
    } else {
        temp_a0 = &arg0->rotationValues[CH16(temp_v0, 0x06)];
        if (temp_v0->unk_03 & 2) {
            var_fv1 = ModelAnim_InterpolateKeyframeTangent(temp_a0, temp_v0->rotationKeyCount, arg0->currentFrame) / 10.0f;
        } else {
            var_fv1 = ModelAnim_InterpolateKeyframe(temp_a0, temp_v0->rotationKeyCount, arg0->currentFrame) / 10.0f;
        }
    }

    while (var_fv1 < 0.0f) {
        var_fv1 += 360.0f;
    }

    while (var_fv1 >= 360.0f) {
        var_fv1 -= 360.0f;
    }

    return (var_fv1 / 360.0f) * 65536.0f;
}

f32 ModelAnim_EvaluateScaleCurve(S1_unk_D_800ABCC0* arg0, s32 arg1) {
    s16* temp_a0;
    f32 var_fv0;
    f32 var_fv1;
    S1_unk_D_800ABCC0_008* temp_v0 = &arg0->channels[arg1];
    sRaw = ANIM_RAW(arg0->curveData); // PORT

    if (temp_v0->scaleKeyCount < 2) {
        var_fv1 = (s16)CH16(temp_v0, 0x08);
    } else {
        temp_a0 = &arg0->scaleValues[CH16(temp_v0, 0x08)];
        if (temp_v0->unk_03 & 1) {
            var_fv0 = ModelAnim_InterpolateKeyframeTangent(temp_a0, temp_v0->scaleKeyCount, arg0->currentFrame);
        } else {
            var_fv0 = ModelAnim_InterpolateKeyframe(temp_a0, temp_v0->scaleKeyCount, arg0->currentFrame);
        }
        var_fv1 = var_fv0;
    }
    return var_fv1;
}

// PORT: the whole frame is the high half of the 16.16 value: the decomp's union put it first, which is the low half on
// a little-endian host (Stadion's AnimFixedFrame fix); the header is read through HDR_* (big-endian in ROM data)
s32 ModelAnim_AdvanceCurveFrame(S1_unk_D_86002F58_004_000_040_raw* arg0, u16 arg1) {
    s32 raw;
    s16 whole;
    S1_unk_D_86002F58_004_000_040_004* temp_v0;

    temp_v0 = arg0->unk_04;
    raw = arg0->unk_08.raw;
    if (arg0->unk_12 != arg1) {
        raw += arg0->unk_0C;
        whole = (s16)(raw >> 16);
        if (arg0->unk_0C >= 0) {
            if (whole >= (s32)HDR_END(temp_v0)) {
                if (HDR_FLAGS(temp_v0) & 2) {
                    whole = HDR_END(temp_v0) - 1;
                } else {
                    whole = HDR_LOOP(temp_v0);
                }
            }
        } else {
            if (whole < HDR_LOOP(temp_v0)) {
                if (HDR_FLAGS(temp_v0) & 2) {
                    whole = HDR_LOOP(temp_v0);
                } else {
                    whole = HDR_END(temp_v0) - 1;
                }
            }
        }
        raw = (s32)(((u32)(u16)whole << 16) | (raw & 0xFFFF));
    }

    return raw;
}

 void ModelAnim_ResetCurveContext(void) { D_801263E0 = -1; }

/* Pushes an animation curve context for a model part, advancing its frame when
 * `arg2` is set. Same as Stadium 1's ModelAnim_BeginCurveContext. */
void ModelAnim_BeginCurveContext(S1_unk_D_86002F58_004_000_040_raw *arg0, u16 arg1, s32 arg2) {
    extern S1_unk_D_800ABCC0 D_801263B0[2];
    S1_unk_D_800ABCC0 *ctx;
    S1_unk_D_86002F58_004_000_040_004 *data;
    data = arg0->unk_04;
    ++D_801263E0;
    if (D_801263E0 < 2) {
        ctx = &D_801263B0[D_801263E0];
        if (arg0->unk_04 != 0) {
            if (arg2 != 0) {
                arg0->unk_08.raw = ModelAnim_AdvanceCurveFrame(arg0, arg1);
            }
            arg0->unk_12 = arg1;
            ctx->isActive = 1;
            ctx->flags = HDR_FLAGS(arg0->unk_04); // PORT: header fields through HDR_* / Anim_HeaderU32
            ctx->currentFrame = arg0->unk_08.raw >> 16;
            ctx->curveData = data;
            ctx->channels = (void *)Util_ConvertAddrToVirtAddr(Anim_HeaderU32(data, 0x0C));
            ctx->translationValues = (void *)Util_ConvertAddrToVirtAddr(Anim_HeaderU32(data, 0x10));
            ctx->rotationValues = (void *)Util_ConvertAddrToVirtAddr(Anim_HeaderU32(data, 0x14));
            ctx->scaleValues = (void *)Util_ConvertAddrToVirtAddr(Anim_HeaderU32(data, 0x18));
            if (ctx->currentFrame < 0) {
                ctx->currentFrame = 0;
            }
        } else {
            ctx->isActive = 0;
        }
    }
}

 void ModelAnim_EndCurveContext(void) { if (D_801263E0 >= 0) { D_801263E0--; } }

/* Evaluates the scale, rotation and translation of joint `arg3` from the
 * current curve context. Same as Stadium 1's ModelAnim_EvaluateJointTransform. */
void ModelAnim_EvaluateJointTransform(S1_Vec3f *arg0, S1_Vec3s *arg1, S1_Vec3f *arg2, s32 arg3) {
    if (D_801263E0 >= 0 && D_801263E0 < 2) {
        S1_unk_D_800ABCC0 *ctx = &D_801263B0[D_801263E0];
        if (ctx->isActive == 1 && arg3 >= 0 && arg3 + 2 < HDR_COUNT(ctx->curveData)) {
            if (ctx->flags & 8) {
                arg0->x = ModelAnim_EvaluateScaleCurve(ctx, arg3);
                arg0->y = ModelAnim_EvaluateScaleCurve(ctx, arg3 + 1);
                arg0->z = ModelAnim_EvaluateScaleCurve(ctx, arg3 + 2);
                arg1->x = ModelAnim_EvaluateRotationCurve(ctx, arg3);
                arg1->y = ModelAnim_EvaluateRotationCurve(ctx, arg3 + 1);
                arg1->z = ModelAnim_EvaluateRotationCurve(ctx, arg3 + 2);
                arg2->x = ModelAnim_EvaluateTranslationCurve(ctx, arg3);
                arg2->y = ModelAnim_EvaluateTranslationCurve(ctx, arg3 + 1);
                arg2->z = ModelAnim_EvaluateTranslationCurve(ctx, arg3 + 2);
            } else {
                arg0->x = ModelAnim_EvaluateScaleChannel(ctx, arg3);
                arg0->y = ModelAnim_EvaluateScaleChannel(ctx, arg3 + 1);
                arg0->z = ModelAnim_EvaluateScaleChannel(ctx, arg3 + 2);
                arg1->x = ModelAnim_EvaluateRotationChannel(ctx, arg3);
                arg1->y = ModelAnim_EvaluateRotationChannel(ctx, arg3 + 1);
                arg1->z = ModelAnim_EvaluateRotationChannel(ctx, arg3 + 2);
                arg2->x = ModelAnim_EvaluateTranslationChannel(ctx, arg3);
                arg2->y = ModelAnim_EvaluateTranslationChannel(ctx, arg3 + 1);
                arg2->z = ModelAnim_EvaluateTranslationChannel(ctx, arg3 + 2);
            }
        }
    }
}

// PORT: the model object's channels are typed (S1_unk_D_86002F58_004_000.unk_040 / unk_054; were raw N64 offsets)
void ModelAnim_ClearTransformChannel(u8 *arg0) { ((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_00 = -1; ((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_04 = NULL; }

// PORT: a bound curve's last frame (header +0xA, big-endian while the curve is still raw ROM data), for callers that
// read it at N64 offsets (fragment79's BattleAnim_BindModelAnimReversed / BattleAnim_SetModelAnimEndFrame)
u16 Port_ModelAnimEndFrame(const void *curve) {
    return HDR_END(curve);
}

// PORT: an animation curve's flags (its first halfword), raw or host data
s16 Port_ModelAnimFlags(const void *curve) {
    return HDR_FLAGS(curve);
}

s32 ModelAnim_BindTransformCurve(S1_unk_D_86002F58_004_000* arg0, s16 arg1, void* arg2, s32 arg3) {
    S1_unk_D_86002F58_004_000_040_004* temp_v0 = (void *)Util_ConvertAddrToVirtAddr((uintptr_t)arg2);
    S1_unk_D_86002F58_004_000_040* ptr = &arg0->unk_040;

    if ((temp_v0 != ptr->unk_04) || (arg1 != ptr->unk_00)) {
        ptr->unk_00 = arg1;
        ptr->unk_04 = temp_v0;
        ptr->unk_08 = (HDR_START(temp_v0) << 0x10) - arg3;
    }

    ptr->unk_0C = arg3;
    return ptr->unk_08 >> 0x10;
}

s32 ModelAnim_SetSpeed(u8 *arg0, s32 arg1) { ((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_0C = arg1; return ((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_08 >> 16; }

void ModelAnim_SetFrame(u8 *arg0, s16 value) { ((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_08 = ((s32)value << 16) - (s32)((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_0C; }

// PORT: these read the model object's transform channel through S1_unk_D_86002F58_004_000 (the decomp's ModelAnim,
// Func3EC34 and Func3EC54 views put the fields at their N64 offsets); the curve header through HDR_*
s32 ModelAnim_HasCrossedFrame(void *arg0v, s16 arg1) {
    S1_unk_D_86002F58_004_000_040 *ptr = &((S1_unk_D_86002F58_004_000 *)arg0v)->unk_040;
    s32 temp_v0 = ptr->unk_08 + (s32)ptr->unk_0C;
    s32 arg = arg1 << 16;
    s32 var_a2;
    s32 v = (s32)ptr->unk_0C;
    if (v >= 0) {
        var_a2 = ptr->unk_08 < arg;
        if (var_a2 != 0) var_a2 = temp_v0 >= arg;
    } else {
        var_a2 = arg < ptr->unk_08;
        if (var_a2 != 0) var_a2 = arg >= temp_v0;
    }
    return var_a2;
}

s32 ModelAnim_IsAnimationDone(void *arg0) { return ModelAnim_HasCrossedFrame(arg0, HDR_END(((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_04) - 1); }

s32 ModelAnim_IsFinished(void *arg0) { return ((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_08 >= ((HDR_END(((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_04) - 1) << 16); }

/* Returns the integer animation frame (position + speed) >> 16 of model arg0's transform animation, the frame the
 * next step reaches; the inverse of ModelAnim_SetFrame. Operation fully determined by the body. SceneModel_UpdateAnimationState
 * and the minigames (Furret, Delibird) compare it with frame numbers. */
s32 ModelAnim_GetFrame(void *arg0) { s32 value = ((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_08 + (s32)((S1_unk_D_86002F58_004_000 *)arg0)->unk_040.unk_0C; return (s16)(value >> 16); }

s32 ModelAnim_ResolveEventIndex(s32 arg0, EventIndex* arg1, s32 arg2) { EventIndex* temp_v0 = &arg1[arg2]; s32 ret; if (arg0 < temp_v0->keyCount) { ret = arg0 + temp_v0->baseIndex; } else { ret = (temp_v0->baseIndex + temp_v0->keyCount) - 1; } return ret; }

s16 ModelAnim_AdvanceEventFrame(S1_unk_D_86002F58_004_000_054* arg0, u16 arg1) {
    s16 var_v1;
    S1_unk_D_86002F58_004_000_054_004* temp_v0;

    var_v1 = arg0->unk_08;
    temp_v0 = arg0->unk_04;

    if (arg0->unk_0A != arg1) {
        var_v1 += 1;
        if (var_v1 >= (s32)HDR_END(temp_v0)) { // PORT: header fields through HDR_*
            if (HDR_FLAGS(temp_v0) & 2) {
                var_v1 = HDR_END(temp_v0) - 1;
            } else {
                var_v1 = HDR_LOOP(temp_v0);
            }
        }
    }
    return var_v1;
}

 void ModelAnim_ResetEventContext(void) { D_80126410 = -1; }

void ModelAnim_BeginEventContext(S1_unk_D_86002F58_004_000_054 *state, u16 renderFrame, s32 advance) {
    S1_unk_D_86002F58_004_000_054_004 *data;
    SceneEventContext *context;
    data = state->unk_04;
    D_80126410++;
    if (D_80126410 < 2) {
        context = &((SceneEventContext *)D_801263F0)[D_80126410];
        if (state->unk_04 != NULL) {
            if (advance != 0 && (*(u16 *)((u8 *)state + 2) & 1) == 0) { // the u16 after unk_00 (func_8003EF60's flag)
                state->unk_08 = ModelAnim_AdvanceEventFrame(state, renderFrame);
            }
            state->unk_0A = renderFrame;
            context->active = 1;
            context->frame = state->unk_08;
            context->data = data;
            context->indices = (void *)Util_ConvertAddrToVirtAddr(Anim_HeaderU32(data, 0x0C)); // PORT: big-endian in ROM data
            context->values = (void *)Util_ConvertAddrToVirtAddr(Anim_HeaderU32(data, 0x10));
            if (context->frame < 0) {
                context->frame = 0;
            }
        } else {
            context->active = 0;
        }
    }
}

 void ModelAnim_EndEventContext(void) { if (D_80126410 >= 0) { D_80126410--; } }

/* Writes the address of the current event track entry for track `arg2`: entry
 * index * 12 added to table `arg1`. Same as Stadium 1's
 * ModelAnim_GetEventAtFrame. */
// PORT: typed through SceneEventContext (was raw offsets from D_801263F0 with 32-bit pointers); the event data is
// read big-endian when it is ROM data
// PORT: arg0 receives a texture descriptor of the table arg1 (were s32), through Port_DescAt as in Stadion
void ModelAnim_GetEventAtFrame(void **arg0, void *arg1, s32 arg2) {
    SceneEventContext *record;
    EventIndex index;
    const EventIndex *indices;
    s32 i;
    if (D_80126410 < 0) { return; }
    if (D_80126410 >= 2) { return; }
    record = &((SceneEventContext *)D_801263F0)[D_80126410];
    if (record->active != 1) { return; }
    if (arg2 < 0) { return; }
    if (arg2 >= (s32)HDR_COUNT(record->data)) { return; }
    sRaw = ANIM_RAW(record->data);
    indices = record->indices;
    index.keyCount = Anim_U16(&indices[arg2].keyCount);
    index.baseIndex = Anim_U16(&indices[arg2].baseIndex);
    i = ModelAnim_ResolveEventIndex(record->frame, &index, 0);
    *arg0 = Port_DescAt(arg1, record->values[i], sizeof(SceneTextureData));
}

void ModelAnim_ClearEventTrack(u8 *arg0) { ((S1_unk_D_86002F58_004_000 *)arg0)->unk_054.unk_00 = -1; ((S1_unk_D_86002F58_004_000 *)arg0)->unk_054.unk_04 = NULL; } // PORT: typed

s16 ModelAnim_BindEventTrack(S1_unk_D_86002F58_004_000* arg0, s16 arg1, uintptr_t arg2) { // PORT: arg2 is an address (was s32)
    S1_unk_D_86002F58_004_000_054_004* temp_v0 = (S1_unk_D_86002F58_004_000_054_004 *)Util_ConvertAddrToVirtAddr(arg2);
    S1_unk_D_86002F58_004_000_054* ptr = &arg0->unk_054;

    if ((temp_v0 != ptr->unk_04) || (arg1 != ptr->unk_00)) {
        ptr->unk_00 = arg1;
        ptr->unk_04 = temp_v0;
        ptr->unk_08 = HDR_START(temp_v0) - 1;
    }

    return ptr->unk_08;
}

// PORT: the event channel is unk_054 (was raw N64 offsets 0x54..0x5C); 0x56 is the u16 after unk_00 (no field yet)
#define EVENT_FLAGS(arg0) (*(u16 *)((u8 *)&((S1_unk_D_86002F58_004_000 *)(arg0))->unk_054 + 2))
void ModelAnim_SetEventFrame(u8 *arg0, s16 value) { ((S1_unk_D_86002F58_004_000 *)arg0)->unk_054.unk_08 = value - 1; }

/*
 * Sets bit 0 of the byte at unk_054.unk_02 in a scene object (S1_unk_D_86002F58_004_000).
 * Called by battle_engine fragment79_381170.c (BattleAnim_PauseActorEventTrack) and by minigame fragments:
 * pichu_game, togepi_game, cleffa_game (several), and eevee_game (func_86B03628).
 */
void func_8003EF60(u8 *arg0) { EVENT_FLAGS(arg0) |= 1; }

/* Clears event track flag 1 (set by func_8003EF60), so
 * ModelAnim_BeginEventContext advances the track again. */
void ModelAnim_ResumeEventTrack(u8 *arg0) { EVENT_FLAGS(arg0) &= (u16)~1; }

s32 ModelAnim_IsEventFrame(u8 *arg0, s16 value) { return value == ((S1_unk_D_86002F58_004_000 *)arg0)->unk_054.unk_08 + 1; }

s32 ModelAnim_IsEventTrackNearEnd(u8 *arg0) { return HDR_END(((S1_unk_D_86002F58_004_000 *)arg0)->unk_054.unk_04) == ((S1_unk_D_86002F58_004_000 *)arg0)->unk_054.unk_08 + 2; }

s32 ModelAnim_IsEventTrackDone(u8 *arg0) { return HDR_END(((S1_unk_D_86002F58_004_000 *)arg0)->unk_054.unk_04) == ((S1_unk_D_86002F58_004_000 *)arg0)->unk_054.unk_08 + 1; }

