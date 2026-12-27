#ifndef _FRAGMENT27_H_
#define _FRAGMENT27_H_

#include "global.h"


typedef union { u32 bits; f32 value; } Frag27FloatBits;


/* Function prototypes */
void fragment27_main(u32 *arg0, u32 arg1);
void func_81100030(u32 *arg0, u32 arg1);
void func_81100044(u32 *arg0, u32 arg1);
s32 ParticleMath_HasBits(u32 *arg0, s32 arg1);
s32 ParticleMath_LacksBits(u32 *arg0, u32 arg1);
s32 ParticleMath_RandomRange(s32 arg0);
s32 ParticleMath_RandomSigned(s32 arg0);
s32 func_81100120(s32 arg0, s32 arg1);
s32 func_81100144(s32 arg0, s32 arg1);
s32 ParticleMath_RandomSignedOffsetBySign(s32 arg0, s32 arg1);
Vec3f *ParticleMath_RotateVec3fY(Vec3f *out, Vec3f v, Vec3s rot); // PORT: typed as fragment79 calls it
void ParticleMath_CopyVec3f(f32 *arg0, f32 *arg1);
void func_81100228(s16 *arg0, const s16 *arg1);

#endif // _FRAGMENT27_H_
