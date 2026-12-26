#include "global.h"
#include "fragment27.h"

void fragment27_main(u32 *arg0, u32 arg1) {
    *arg0 |= arg1;
}

void func_81100030(u32 *arg0, u32 arg1) {
    *arg0 &= ~arg1;
}

void func_81100044(u32 *arg0, u32 arg1) {
    *arg0 ^= arg1;
}

s32 ParticleMath_HasBits(u32 *arg0, s32 arg1) { s32 result = 0; if (*arg0 & arg1) { result = 1; } return result; }

s32 ParticleMath_LacksBits(u32 *arg0, u32 arg1) { s32 result = 0; if (!(*arg0 & arg1)) { result = 1; } return result; }

s32 ParticleMath_RandomRange(s32 arg0) {
    u32 temp_a0 = guRandom() + D_80128C00;
    s32 var_v1;
    if (arg0 == 0) {
        var_v1 = 0;
    } else {
        var_v1 = (temp_a0 / 10) % arg0;
    }
    return var_v1;
}

s32 ParticleMath_RandomSigned(s32 arg0) {
    return ParticleMath_RandomRange(arg0 * 2) - arg0;
}

s32 func_81100120(s32 arg0, s32 arg1) {
    return ParticleMath_RandomRange(arg0) + arg1;
}

s32 func_81100144(s32 arg0, s32 arg1) {
    return ParticleMath_RandomSigned(arg0) + arg1;
}

s32 ParticleMath_RandomSignedOffsetBySign(s32 arg0, s32 arg1) {
    s32 temp_v0;
    s32 var_v1;
    temp_v0 = ParticleMath_RandomSigned(arg0);
    if (temp_v0 >= 0) {
        var_v1 = temp_v0 + arg1;
    } else {
        var_v1 = temp_v0 - arg1;
    }
    return var_v1;
}

// PORT: typed as its callers call it (fragment79: Vec3f *out, Vec3f v, Vec3s rot). Was (f32 *, three Frag27FloatBits,
// u16): on the N64 the floats come in a1-a3 and the u16 is `lhu 0x12(sp)`, the second half-word of the Vec3s copied to
// the stack, i.e. rot.y. On the host the mismatch read the angle from a stale register and indexed far past the
// sine tables (crash in Fire Spin).
Vec3f *ParticleMath_RotateVec3fY(Vec3f *out, Vec3f v, Vec3s rot) {
    s32 index = (u16)rot.y >> 4;
    f32 temp_fv0 = D_80087E50[index];
    f32 temp_fv1 = D_80088E50[index];
    out->x = v.x * temp_fv1 + v.z * temp_fv0;
    out->y = v.y;
    out->z = -v.x * temp_fv0 + v.z * temp_fv1;
    return out;
}

void ParticleMath_CopyVec3f(f32 *arg0, f32 *arg1) { arg0[0] = arg1[0]; arg0[1] = arg1[1]; arg0[2] = arg1[2]; }

void func_81100228(s16 *arg0, const s16 *arg1) {
    arg0[0] = arg1[0];
    arg0[1] = arg1[1];
    arg0[2] = arg1[2];
}
