#include "global.h"
#include "fragment25.h"
#include "3A00.h"
#include "4CC20.h"


/* C-owned .rodata slice [0x82104110, 0x82104130), the yaml subsegment
 * [0x15E150, .rodata, fragments/25/fragment25_15BBC0] at the end of the
 * fragment25 segment. This file provides the u16 table as the only named
 * const data; the remaining words are compiler literals that IDO emits in
 * function order -- func_82101B94's pi/2 (0x82104118) and the asm-processor
 * dummy constants at the GLOBAL_ASM pragma slots, patched with each
 * function's .late_rodata: func_82101D88's 2*pi lands at 0x8210411C
 * (D_8210411C), func_82101E70's 2*pi at 0x82104120 (D_82104120) and
 * func_82102190's 1.01 at 0x82104124 (D_82104124), matching the addresses
 * their instruction words load. IDO pads .rodata to 16-byte units, so the
 * whole slice is 0x20 bytes and the fragment25_data2 segment (still
 * asm-owned, starting at D_82104130) begins at 0x82104130. */
const u16 D_82104110[4] = {0, 1, 2, 0};

// The newest trail point.
Vec2f *func_82101B80(WhiteCitySparkle *arg0) { // PORT: typed (was arg0 + head * 8 + 4)
    return &arg0->trail[arg0->head];
}

/* mkdraft:func_82101B94 begin */
// PORT: MainPool_AllocAligned is declared in main_pool.h
extern f32 __sinf(f32);
extern f32 __cosf(f32);

WhiteCitySparkle *func_82101B94(void *arg0, WhiteCitySparkle *arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    s32 var_s0;
    f32 temp_fs0;

    if (arg0 != NULL) {
        arg1 = MainPool_AllocAligned(arg0, sizeof(WhiteCitySparkle), 4);
    }
    arg1->angle = arg3 + 1.570796371f;
    func_82102D34(&arg1->angle);
    arg1->turnRate = arg2;
    for (var_s0 = 0; var_s0 != 4; var_s0++) {
        temp_fs0 = arg3 - ((f32) (3 - var_s0) * arg4);
        arg1->trail[var_s0].x = (f32) ((__sinf(temp_fs0) * arg7) + arg5);
        arg1->trail[var_s0].y = (__cosf(temp_fs0) * arg7) + arg6;
    }
    arg1->head = 3;
    return arg1;
}
/* mkdraft:func_82101B94 end */

extern f32 __sinf(f32);
extern f32 __cosf(f32);

void func_82101CB4(WhiteCitySparkle *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    f32 temp_fs0;
    s32 var_s0;

    for (var_s0 = 0; var_s0 != 4; var_s0++) {
        temp_fs0 = arg5 - ((f32) (3 - var_s0) * arg4);
        arg0->trail[var_s0].x = (f32) ((__sinf(temp_fs0) * arg3) + arg1);
        arg0->trail[var_s0].y = (__cosf(temp_fs0) * arg3) + arg2;
    }
}
/* The anonymous 6.2831855f literal in the loop is load-bearing for .rodata:
 * as1 materializes it as the pool word D_8210411C (0x40C90FDB) at the front
 * of this function's .rodata slice, because this function precedes
 * func_82101E70 in the file. func_82101E70's own inline 6.2831855f supplies
 * the following word, so the C in this file reproduces the whole
 * [0x82104110, 0x82104120) slice without asm-processor .late_rodata dummies. */


// Places the sparkles around (arg1, arg2) at radius arg3, evenly spread.
void func_82101D88(WhiteCitySparkles *arg0, f32 arg1, f32 arg2, f32 arg3) {
    s32 var_s0;

    for (var_s0 = 0; var_s0 != 3; var_s0++) {
        func_82101CB4(&arg0->sparkles[var_s0], arg1, arg2, arg3, arg0->spacing, ((f32)var_s0 * 6.2831855f) / 3);
        arg0->order[var_s0] = &arg0->sparkles[var_s0];
    }
}

/* mkdraft:func_82101E70 begin */
WhiteCitySparkles *func_82101E70(void *arg0, WhiteCitySparkles *arg1, f32 arg2, f32 arg3, f32 arg4,
                                 f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9) {
    s32 var_s0;

    if (arg0 != NULL) {
        arg1 = MainPool_AllocAligned(arg0, sizeof(WhiteCitySparkles), 4);
    }
    arg1->unk_90 = arg3;
    arg1->spacing = arg2;
    arg1->unk_98 = arg5;
    arg1->unk_9C = arg6;
    for (var_s0 = 0; var_s0 != 3; var_s0++) {
        func_82101B94(NULL, &arg1->sparkles[var_s0], arg4, ((f32) var_s0 * 6.2831855f) / 3, arg2,
                      arg7, arg8, arg9);
        arg1->order[var_s0] = &arg1->sparkles[var_s0];
    }
    return arg1;
}
/* mkdraft:func_82101E70 end */

/* mkdraft:func_82101FB4 begin */
// PORT: func_82102D10 returns func_821028E0's f32 (the decomp's definition is void; the N64 caller read $fv0)
void func_82101FB4(WhiteCitySparkle *arg0, f32 *arg1, f32 arg2) {
    f32 temp_ft5; // FAKE: unused stack slot at 0x3C; diff score 102 without it.
    f32 sp38;
    s32 sp34;
    f32 sp2C[2];

    func_82102C54(sp2C, arg1, (f32 *)func_82101B80(arg0));
    if (func_82102C98(sp2C) > 0.0f) {
        // FAKE: the negation sits on the loaded value and the call result is added to it.
        // Written naturally as func_82102D10(sp2C) - arg0->angle the same sub.s is
        // emitted, but the pointer spill lands at 0x20(sp) instead of 0x24(sp).
        sp38 = -arg0->angle + func_82102D10(sp2C);
        func_82102D34(&sp38);
        sp38 *= arg0->turnRate;
        arg0->angle += sp38;
        func_82102D34(&arg0->angle);
    }
    if (arg0->head + 1 == 4) {
        sp34 = 0;
    } else {
        sp34 = arg0->head + 1;
    }
    // PORT: typed (the decomp formed the trail point's address as a u32 sum)
    func_82102B94(&arg0->trail[sp34].x, arg2, arg0->angle);
    func_82102BE8(&arg0->trail[sp34].x, (f32 *)func_82101B80(arg0));
    arg0->head = sp34;
}
/* mkdraft:func_82101FB4 end */

extern f32 D_82103DB0;

// Sorts the sparkles by distance to the target, nearest first.
void func_821020B0(WhiteCitySparkle **list, f32 *target) {
    s32 index;
    s32 other;
    f32 values[3];
    f32 limit;
    WhiteCitySparkle *ptr;
    for (index = 0; index != 3; index++) {
        values[index] = func_82102CE4(target, (f32 *)func_82101B80(list[index]));
    }
    limit = D_82103DB0;
    for (other = 0; other != 3; other++) {
        for (index = 2; index != 0; index--) {
            if (values[index - 1] > values[index] + limit) {
                f32 temporary = values[index - 1];
                ptr = list[index - 1];
                values[index - 1] = values[index];
                list[index - 1] = list[index];
                values[index] = temporary;
                list[index] = ptr;
            }
        }
    }
}

extern f32 D_82103DB4;

// Steers the sparkles towards (arg1, arg2) at radius arg3. Returns whether they have arrived.
s32 func_82102190(WhiteCitySparkles *arg0, f32 arg1, f32 arg2, f32 arg3) {
    f32 junk1;
    f32 target[2];
    f32 position[2];
    f32 scaled_step;
    f32 scale;
    f32 remaining;
    f32 junk4[2];
    f32 *speed_step;
    f32 target2[2];
    f32 anchor[2];
    f32 speed;
    f32 t;
    s32 done = 0;
    s32 i;
    WhiteCitySparkle *object;

    func_82102B80(position, arg1, arg2);
    func_82102C54(target, (f32 *)func_82101B80(arg0->order[0]), position);
    speed = func_82102D10(target);
    remaining = arg0->order[0]->angle - speed;
    func_82102D34(&remaining);
    speed += (remaining > 0) ? arg0->spacing : -arg0->spacing;
    junk1 = 1.00999999f; // FAKE: dead store; keeps the load of this float literal
    for (i = 0; i != 3; i++) { // PORT: indexes order[] (the decomp stepped a byte pointer by 4)
        object = arg0->order[i];
        func_82102B94(anchor, arg3, speed);
        func_82102BE8(anchor, position);
        func_82102C54(target2, (f32 *)func_82101B80(object), position);
        t = func_82102C78(target2) - arg3;
        if (arg0->unk_9C < t) {
            done = 1;
        }
        t = (t > 0) ? t : -t;
        scale = (arg0->unk_98 < t) ? 1.f : t / arg0->unk_98;
        scaled_step = (arg3 * arg0->spacing) *
                   ((arg0->unk_90 - 1.f) * scale + ((i == 0) ? 1.0f : junk1));
        func_82101FB4(object, anchor, scaled_step);
        speed_step = &D_82103DB4;
        speed += (remaining <= 0) ? (*speed_step) : (-*speed_step);
    }
    if (done) {
        func_821020B0(arg0->order, position);
    }
    return done == 0;
}

void func_821023F4(WhiteCitySparkles *arg0) {
    s32 var_s0;

    for (var_s0 = 0; var_s0 != 3; var_s0++) {
        func_82102444(&arg0->sparkles[var_s0], var_s0);
    }
}

f32 D_82103DB0 = 0.0f;
f32 D_82103DB4 = 2.094395161f;

extern u8 *D_82103DC8[3];
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
// Draws a sparkle's trail, oldest point first, the newest one white.
void func_82102444(WhiteCitySparkle *arg0, s32 arg1) {
    static s32 D_82103DB8 = 150;
    static s32 D_82103DBC = 250;
    static s32 D_82103DC0 = 100;
    static s32 D_82103DC4 = 150;
    s32 j;
    s32 i;
    u8 *p;
    s32 r;
    s32 a;

    if (D_82103DC8[0] == NULL) {
        for (i = 0; i < 3; i++) {
            D_82103DC8[i] = ResourceManager_GetTexture(0x46, D_82104110[i]);
        }
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    j = arg0->head;
    p = (u8 *)arg0 + j * 8; // &trail[j] - 4: p + 4 is the trail point
    for (i = 3; i >= 0; i--) {
        j++;
        p += 8;
        if (j >= 4) {
            j -= 4;
            p -= 0x20;
        }
        gDPPipeSync(D_800D0510++);
        if (i == 0) {
            gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
        } else {
            switch (arg1 % 3) {
            case 0:
                r = (s32)((f32)(D_82103DBC - D_82103DB8) * (f32)(4 - i) / 4 + (f32)D_82103DB8);
                a = (s32)((f32)(D_82103DC4 - D_82103DC0) * (f32)(4 - i) / 4 + (f32)D_82103DC0);
                gDPSetEnvColor(D_800D0510++, r, D_82103DB8, D_82103DB8, a);
                break;
            case 1:
                r = (s32)((f32)(D_82103DBC - D_82103DB8) * (f32)(4 - i) / 4 + (f32)D_82103DB8);
                a = (s32)((f32)(D_82103DC4 - D_82103DC0) * (f32)(4 - i) / 4 + (f32)D_82103DC0);
                gDPSetEnvColor(D_800D0510++, D_82103DB8, D_82103DB8, r, a);
                break;
            case 2:
                r = (s32)((f32)(D_82103DBC - D_82103DB8) * (f32)(4 - i) / 4 + (f32)D_82103DB8);
                a = (s32)((f32)(D_82103DC4 - D_82103DC0) * (f32)(4 - i) / 4 + (f32)D_82103DC0);
                gDPSetEnvColor(D_800D0510++, r & 0xFF, r & 0xFF, D_82103DB8, a);
                break;
            }
        }
        Texture_Draw((s32)*(f32 *)(p + 4), (s32)(*(f32 *)(p + 8) - (f32)(*(u16 *)(D_82103DC8[0] + 2) / 2)),
                      D_82103DC8[j % 3], 1, 0);
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
}

u8 *D_82103DC8[3] = { NULL, NULL, NULL };
u8 *D_82103DD4[3] = { NULL, NULL, NULL };
