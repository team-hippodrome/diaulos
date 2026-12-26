#include "global.h"
#include "638E0.h"
#include "4CC20.h"
#include "rules/port_rules.h" // PORT: the battle rules (src/port/rules)


// PORT: Text_GetString is declared in port_types.h
s32 *Move_GetName(u8 arg0) {
    s32 *temp_v0;
    s32 *var_v1;

    temp_v0 = (s32 *)Text_GetString(6, arg0 - 1);
    if (temp_v0 != NULL) {
        var_v1 = temp_v0;
    } else {
        var_v1 = (s32 *)&D_800A5080;
    }
    return var_v1;
}

u8 Move_GetEffect(u8 arg0) { extern u8 D_8009782A[]; if (arg0 > 0 && arg0 < 0xFC) return PortRule_MoveNumber(D_8009782A[arg0 * 6], arg0, MOVE_EFFECT); /* PORT: rule: moves' numbers */ return 0; }

u8 Move_GetPower(u8 arg0) { extern u8 D_8009782B[]; if (arg0 > 0 && arg0 < 0xFC) return PortRule_MoveNumber(D_8009782B[arg0 * 6], arg0, MOVE_POWER); /* PORT: rule: moves' numbers */ return 0; }

u8 Move_GetType(u8 arg0) { extern u8 D_8009782C[]; if (arg0 > 0 && arg0 < 0xFC) return PortRule_MoveType(D_8009782C[arg0 * 6], arg0); /* PORT: rule: types of moves */ return 0xFF; }

u8 Move_GetAccuracy(u8 arg0) { extern u8 D_8009782D[]; if (arg0 > 0 && arg0 < 0xFC) return PortRule_MoveNumber(D_8009782D[arg0 * 6], arg0, MOVE_ACCURACY); /* PORT: rule: moves' numbers */ return 0; }

u8 Move_GetBasePp(u8 arg0) { extern u8 D_8009782E[]; if (arg0 > 0 && arg0 < 0xFC) return PortRule_MoveNumber(D_8009782E[arg0 * 6], arg0, MOVE_PP); /* PORT: rule: moves' numbers */ return 0; }

u8 func_80062E4C(u8 arg0) {
    s32 temp_a0;
    u8 temp_a1;
    s32 temp_lo;
    s32 var_v1;

    temp_a0 = arg0;
    if ((temp_a0 > 0) && (temp_a0 < 0xFC)) {
        temp_lo = (temp_a1 = Move_GetBasePp(temp_a0)) / 5; // PORT: rule: moves' numbers, was D_8009782E[temp_a0 * 6]
        if (temp_lo >= 8) {
            var_v1 = 7;
        } else {
            var_v1 = temp_lo;
        }
        return var_v1;
    }
    return 0;
}

u8 Move_GetMaxPp(u8 arg0, u8 arg1) {
    u8 base;
    u32 step;
    s32 flags;

    if (arg0 > 0 && arg0 < 0xFC) {
        base = Move_GetBasePp(arg0); // PORT: rule: moves' numbers, was D_8009782E[arg0 * 6]
        step = func_80062E4C(arg0);
        flags = arg1 & 0xC0;
        base += step * (flags >> 6);
        return base | flags;
    }
    return 0;
}

u8 Move_GetEffectChance(u8 arg0) { extern u8 D_8009782F[]; if (arg0 > 0 && arg0 < 0xFC) return PortRule_MoveNumber(D_8009782F[arg0 * 6], arg0, MOVE_CHANCE); /* PORT: rule: moves' numbers */ return 0; }

u8 func_80062F68(u8 arg0) { extern u8 D_80097E13[]; if (arg0 > 0 && arg0 < 0x3A) return D_80097E13[arg0]; return 0; }

s32 func_80062F98(u8 arg0) {
    s32 temp_a0;
    s32 temp_s1;
    s32 var_s0;

    temp_a0 = arg0;
    if (temp_a0 > 0) {
        var_s0 = 1;
        if (temp_a0 < 0xFC) {
            do {
                temp_s1 = var_s0 & 0xFF;
                if (temp_a0 == (s32) func_80062F68((u8) temp_s1)) {
                    return temp_s1;
                }
                var_s0 += 1;
            } while (var_s0 != 0x3A);
        }
    }
    return 0;
}

u8 func_80063014(u8 arg0) { extern u8 D_80097E4F[]; if (arg0 > 0 && arg0 < 0x38) return D_80097E4F[arg0]; return 0; }

s32 func_80063044(u8 arg0) {
    s32 temp_a0;
    s32 temp_s1;
    s32 var_s0;

    temp_a0 = arg0;
    if (temp_a0 > 0) {
        var_s0 = 1;
        if (temp_a0 < 0xA6) {
            do {
                temp_s1 = var_s0 & 0xFF;
                if (temp_a0 == (s32) func_80063014((u8) temp_s1)) {
                    return temp_s1;
                }
                var_s0 += 1;
            } while (var_s0 != 0x38);
        }
    }
    return 0;
}

extern u8 Move_GetType(u8);s32 func_800630C0(u8 arg0){return PortRule_MoveIsPhysical(Move_GetType(arg0)<0x14, arg0);} // PORT: rule: physical or special
