// Exercise the real ripple writer with a canary where the next global begins.
#include "global.h"
#include "fragments/battle_engine/fragment79.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Fragment79GridState *sRippleGrid16Ptr;
s16 sRippleGrid16FadeOutFlag;
float __sinf(float angle) { return sinf(angle); }

// Use the 4:3 grid coordinates from Engine.cpp without linking the window and aspect settings.
float Port_WidenEffectGridX(float x) { return x; }

u32 BattleAnim_GetImpactPhaseFlag(void) { return 0; }
void Math_NormalizeXYZ(f32 *x, f32 *y, f32 *z) {
    float length = sqrtf(*x * *x + *y * *y + *z * *z);
    if (length > 0) { *x /= length; *y /= length; *z /= length; }
}
void Vec3f_CrossProductComponents(float ax, float ay, float az, float bx, float by, float bz,
                                float *x, float *y, float *z) {
    *x = ay * bz - az * by; *y = az * bx - ax * bz; *z = ax * by - ay * bx;
}

int main(int argc, char **argv) {
    size_t capacity = argc > 1 ? strtoul(argv[1], NULL, 0) : 0;
    unsigned char *storage = calloc(1, capacity + sizeof(Fragment79GridState) + 64);
    if (!storage) return 2;
    sRippleGrid16Ptr = (Fragment79GridState *)storage;
    memset(storage + capacity, 0xA5, 64);
    RippleGrid16_Initialize(1800);
    for (int frame = 0; frame < 32; frame++) RippleGrid16_Update();
    int intact = 1;
    for (int i = 0; i < 64; i++) if (storage[capacity + i] != 0xA5) intact = 0;
    printf("scratch=%zu grid=%zu next-global=%s\n", capacity, sizeof(Fragment79GridState), intact ? "intact" : "overwritten");
    free(storage);
    return intact ? 0 : 1;
}
