// C versions of the functions the decomp keeps as handwritten assembly (game/src/libgsm/libgsm.s and the decomp's
// hand_asm/), translated instruction by instruction. 32-bit wrapping arithmetic and arithmetic shifts are spelled
// out where the MIPS code relies on them.
#include "global.h"
#include <math.h> // the decomp's game/include/math.h (Vec3f, MtxF), not the C library's
#include <stdio.h>

static u32 Be32(const u8* p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

static u16 Be16(const u8* p) {
    return (u16)((p[0] << 8) | p[1]);
}

// MIPS mult + mflo: the low 32 bits of the signed product
static s32 MulLo(s32 a, s32 b) {
    return (s32)(u32)((s64)a * (s64)b);
}

// sll/sllv/srav on 32-bit registers (shift amounts use the low 5 bits)
static s32 Sll(s32 v, s32 n) {
    return (s32)((u32)v << (n & 31));
}

static s32 Sra(s32 v, s32 n) {
    return v >> (n & 31);
}

// ---- hand_asm/C2C0/func_8000B6C0.s: Yay0 (PERS-SZP) decompression -------------------------------------------------
// src is the compressed block as loaded from the ROM (big-endian header: decompressed size at +4, link table offset at
// +8, byte table offset at +0xC; flag words from +0x10). Back references copy byte by byte (they may overlap).
void func_8000B6C0(void* srcArg, void* dstArg) {
    u8* src = srcArg;
    u8* dst = dstArg;
    u8* end = dst + Be32(src + 4);
    const u8* links = src + Be32(src + 8);
    const u8* bytes = src + Be32(src + 0xC);
    const u8* flags = src + 0x10;
    u32 bits = 0;
    s32 count = 0;

    do {
        if (count == 0) {
            bits = Be32(flags);
            flags += 4;
            count = 32;
        }
        if (bits & 0x80000000) {
            *dst++ = *bytes++;
        } else {
            u16 link = Be16(links);
            u8* from = dst - (link & 0xFFF) - 1;
            u32 n = link >> 12;

            links += 2;
            if (n == 0) {
                n = *bytes++ + 0x12;
            } else {
                n += 2;
            }
            while (n-- != 0) {
                *dst++ = *from++;
            }
        }
        bits <<= 1;
        count--;
    } while (dst != end);
}

// ---- hand_asm/20860/func_8001FC60.s: copies 32 bytes (8 words) from src to dst ---------------------------------------
void func_8001FC60(void* dst, const void* src) {
    u32* d = dst;
    const u32* s = src;
    s32 i;

    for (i = 0; i < 8; i++) {
        d[i] = s[i];
    }
}

// ---- game/src/libgsm/libgsm.s: a GSM 06.10 full-rate speech decoder (RPE-LTP) -------------------------------------------
// The state block (arg0 of Gsm_Long_term_synthesis_filtering / Gsm_Short_Term_Synthesis_Filter): s16 history[160] at 0 (the long-term predictor's past
// residual, 120 old + 40 new samples), s32 v[8] at 0x140 (short-term synthesis filter), s16 msr at 0x164
// (de-emphasis), s16 nrp at 0x166 (last valid lag), s16 LARpp[2][8] at 0x168 and the LARpp bank select at 0x188.

// Gsm_RPE_Decoding: RPE decoding of one sub-frame. x_max_cr (arg0) gives exponent and mantissa (for x_max_cr <= 7 from the
// table the code kept inline), the 13 pulses in xmc (arg2, s16[13]) are rescaled in place, and the 40-sample residual
// erp (arg3) is built: zeros with the pulses at grid position Mc (arg1) and every third sample after it.
static const s8 sRpeExpMant[8] = { (s8)0xC7, (s8)0xD7, (s8)0xE3, (s8)0xE7, (s8)0xF1, (s8)0xF3, (s8)0xF5, (s8)0xF7 };

void Gsm_RPE_Decoding(s16 x_max_cr, s16 mc, void* xmcArg, s16* erp) {
    s16* xmc = xmcArg;
    s32 exp;
    s32 mant;
    s32 scale;
    s32 shift;
    s32 round;
    s32 i;

    if (x_max_cr - 7 > 0) {
        exp = (x_max_cr - 8) >> 3;
        mant = x_max_cr & 7;
    } else {
        s32 b = sRpeExpMant[x_max_cr];

        exp = b >> 4;
        mant = b & 7;
    }
    scale = (mant << 11) + 0x47FF;
    shift = 6 - exp;
    round = Sll(1, shift - 1);
    for (i = 0; i < 13; i++) {
        s32 v = Sll(xmc[i], 13) - 0x7000;

        v = MulLo(v, scale);
        v = (v + 0x4000) >> 15;
        v = v + round;
        xmc[i] = (s16)Sra(v, shift);
    }
    for (i = 0; i < 40; i++) {
        erp[i] = 0;
    }
    for (i = 0; i < 13; i++) {
        erp[mc + i * 3] = xmc[i];
    }
}

// Gsm_Long_term_synthesis_filtering: long-term synthesis of one sub-frame. Lag nc (arg1, kept only when 40..120), gain index bc (arg2),
// residual erp (arg3, s16[40]); the history shifts by 40 and the new 40 samples are written at history[120].
static const u16 sLtpGain[4] = { 0x0CCD, 0x2CCD, 0x5333, 0x7FFF };

void Gsm_Long_term_synthesis_filtering(void* stateArg, s16 nc, s16 bc, s16* erp) {
    s16* drp = stateArg;
    s16 nr = *(s16*)((u8*)stateArg + 0x166);
    s32 gain;
    s32 i;

    if (nc - 40 >= 0 && nc - 40 - 80 <= 0) {
        nr = nc;
    }
    *(s16*)((u8*)stateArg + 0x166) = nr;
    gain = sLtpGain[bc];
    for (i = 0; i < 120; i++) {
        drp[i] = drp[i + 40];
    }
    for (i = 0; i < 40; i++) {
        s32 v = MulLo(drp[120 - nr + i], gain);

        v = (v + 0x4000) >> 15;
        drp[120 + i] = (s16)(v + erp[i]);
    }
}

// Gsm_Short_Term_Synthesis_Filter's LARp -> rp conversion (the code at 0x80021A6C), returning the 16-bit reflection coefficient
static s32 LarpToRp(s32 larp) {
    s32 negative = 0;
    s32 v;

    if (larp < 0) {
        larp = -larp;
        negative = 1;
    }
    if (larp - 0x2B33 < 0) {
        v = Sll(larp, 1);
    } else if (larp - 0x4E66 < 0) {
        v = larp + 0x2B33;
    } else {
        v = (larp >> 2) + 0x6600;
    }
    if (v - 0x7FFF > 0) {
        v = 0x7FFF;
    }
    if (negative) {
        v = -v;
    }
    return v & 0xFFFF;
}

// The LARp interpolation of the four parts of the frame (0x80021A2C, 0x80021A44, 0x80021A54, none)
static s32 InterpolateLarp(s32 part, s32 cur, s32 prev) {
    switch (part) {
        case 0:
            cur = cur >> 2;
            prev = prev >> 1;
            cur = cur + prev;
            prev = prev >> 1;
            return cur + prev;
        case 1:
            return (cur >> 1) + (prev >> 1);
        case 2:
            cur = cur >> 1;
            prev = prev >> 2;
            prev = prev + cur;
            cur = cur >> 1;
            return cur + prev;
        default:
            return cur;
    }
}

// Gsm_Short_Term_Synthesis_Filter: short-term synthesis filter and de-emphasis of a 160-sample frame: sr (arg1, s16[160]) through the
// 8-coefficient lattice into out (arg2, s16[160]), coefficients interpolated between the frame's LARpp sets.
void Gsm_Short_Term_Synthesis_Filter(void* stateArg, s16* srArg, s16* outArg) {
    u8* state = stateArg;
    const s16* sr = srArg;
    s16* out = outArg;
    s32 v[8];
    s32 msr = *(s16*)(state + 0x164);
    static const s32 kStart[4] = { 0, 13, 27, 40 };
    static const s32 kCount[4] = { 13, 14, 13, 120 };
    s32 part;
    s32 i;

    for (i = 0; i < 8; i++) {
        v[i] = *(s32*)(state + 0x140 + i * 4);
    }
    for (part = 0; part < 4; part++) {
        const s16* cur = (const s16*)(state + 0x168);
        const s16* prev = (const s16*)(state + 0x178);
        s32 rp[8];
        s32 k;

        if (*(s16*)(state + 0x188) != 0) {
            cur = (const s16*)(state + 0x178);
            prev = (const s16*)(state + 0x168);
        }
        for (i = 0; i < 8; i++) {
            rp[i] = (s16)LarpToRp(InterpolateLarp(part, cur[i], prev[i]));
        }
        for (k = kStart[part]; k < kStart[part] + kCount[part]; k++) {
            s32 s = sr[k];
            s32 t;

            for (i = 7; i >= 1; i--) {
                t = (MulLo(v[i], rp[i]) + 0x4000) >> 15;
                s = s - t;
                if (i != 7) {
                    v[i + 1] = ((MulLo(rp[i], s) + 0x4000) >> 15) + v[i];
                }
            }
            // i = 0 (the code's last step), then v[1] and v[0]
            t = (MulLo(v[0], rp[0]) + 0x4000) >> 15;
            s = s - t;
            v[1] = ((MulLo(rp[0], s) + 0x4000) >> 15) + v[0];
            v[0] = s;
            // de-emphasis: msr = s + msr * 28180 / 32768
            s = s + ((MulLo(0x6E14, msr) + 0x4000) >> 15);
            msr = s;
            {
                s32 d = Sll(s, 1);
                s32 r = ((d >> 15) + 1) >> 1;

                if (r != 0) {
                    d = r < 0 ? -0x8000 : 0x7FFF;
                }
                out[k] = (s16)(d & 0xFFF8);
            }
        }
    }
    for (i = 0; i < 8; i++) {
        *(s32*)(state + 0x140 + i * 4) = v[i];
    }
    *(s16*)(state + 0x164) = (s16)msr;
}

// ---- hand_asm/C2C0 (func_8000B770): fabsf ---------------------------------------------------------------------------
f32 func_8000B770(f32 x) {
    return __builtin_fabsf(x); // <math.h> here is the decomp's game/include/math.h
}

// Audio_PlayVoiceCue (254A0.c) and func_86106784 (fragment49_code.c), which the decomp kept as hand assembly, are in C
// now; decomp PR #2783 matched both.
