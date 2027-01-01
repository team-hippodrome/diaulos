#include "global.h"
#include "72C30.h" // PORT: MinigameSession (MG_SESSION_MON)
#include "geo.h" // PORT: the render globals
#include "controller.h"
#include "fragment54.h"
#include "fragments/minigame_shared_library/fragment64.h"
#include "27590.h"
#include "78D0.h"
#include "7A50.h"
#include "audio_cue_dispatch.h"
#include "3EA20.h"
#include "4CC20.h"
#include "47580.h"
#include "36300.h"
#include "3FBE0.h"
#include "3280.h"
#include "4420.h"
#include "3D630.h"
#include "3A00.h"
#include "39C70.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: MainPool_AllocState is declared in main_pool.h
void StageLoader_RunFrames(s32);
void Game_ReadInputs(void);
// PORT: main_pool_get_available is declared in main_pool.h
void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);


// This file's .data, [0x866066F0, 0x86606EE0): D_866066F0, the D_866066F4 table
// (read by func_86600678 and func_86602828) and D_8660670C here, the tables
// from D_86606710 on just before func_866049D4, then func_866049D4's statics
// and func_86605ABC's static D_86606ED0.
s32 D_866066F0 = 0;
s32 D_866066F4[6] = { 1, 2, 3, 4, 1, 8 };
s32 D_8660670C = 0;

// This file's .bss, [0x86607410, 0x86609E40), pinned by
// linker_scripts/us/datamig_bss.ld. The fragment loader clears it after
// consuming the relocation metadata that the first part overlaps.
// Four player model records.
// [0x866079B0, 0x866098A0): no file-scope object of this file is known here yet.
static u8 sBss_866079B0[0x1EF0];
// Four 0x168-byte per-player position records.
static S1_unk_D_86002F58_004_000 D_866098A0[4];
// Unlabeled .bss gap, then func_86600298's two flags (one lui for both stores).
static u8 sBss_86609E40[0xCC0];
static s32 D_8660AB00[2];
// PORT: the six per-axis deltas and the six scaled steps of the move loop (func_8660xxxx, i < 6). They were the
// unsized f32 D_8660AB18[] / D_8660AB30[], so the lifted storage was 4 bytes each (map labels cut them to one N64
// float) and elements 4 and 5 (past the 16-byte alignment padding) overwrote the next lifted global.
static f32 D_8660AB18[6];
static f32 D_8660AB30[6];
// PORT: D_8660AAEC..D_8660AB00 (N64 0x8660AAEC, five words; D_8660AAF0 was the second) as one object: the decomp indexes it past [0]
s32 D_8660AAEC[5];


/* mkdraft:func_86600020 begin */
extern void GeoRender_ApplyMaterialState(void);
extern Gfx *D_800D0510;
// PORT: ResourceManager_GetTexture is declared in port_types.h


void func_86600020(s32 arg0, s32 arg1) {
    s32 pad[4]; // FAKE: unused; enlarges the frame from 0x20 to the retail 0x30 bytes; diff score 26 without it.
    Gfx *gfx;
    s32 counter;
    s32 *counter_ptr = &D_86607218; // FAKE: keeps IDO from CSE-ing the address into one register; diff score 940 without it.

    if (arg0 == 5) {
        counter = (*counter_ptr) + 1;
        gDPPipeSync(D_800D0510++);
        if (counter >= 7) {
            (*counter_ptr) = counter;
            counter = guRandom() % 7;
        }
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
        gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0, 0xFF);
        gDPSetCombine(D_800D0510++, 0x509BFF, 0x3FFDFE38);
        // Segment 0xF entry whose w1 is the 0xE1 sub-resource for counter; the
        // D_86607218 store sits between the two words, so the word writes are
        // written out instead of using gSPSegment (which would evaluate the
        // calls before w0).
        (*counter_ptr) = counter;
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(0xE1, counter))); /* PORT: was a hand-built segment word storing a (u32) host pointer */
        gSPDisplayList(D_800D0510++, D_86606600);
        GeoRender_ApplyMaterialState();
    }
}
/* mkdraft:func_86600020 end */

extern Gfx *D_800D0510;
extern s32 D_86606714;
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_86600160(s32 arg0, s32 arg1) {
    if (arg0 == 5) {
        gDPPipeSync(D_800D0510++);
        if (D_86606714 == 0) {
            D_8660731C = guRandom() % 7;
        }
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
        gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
        gDPSetCombine(D_800D0510++, 0x509BFF, 0x3FFDFE38);
        gSPSegment(D_800D0510++, 0xF,
                   Texture_GetData((u8 *)ResourceManager_GetTexture(0xE0, D_8660731C)));
        gSPDisplayList(D_800D0510++, D_86606560);
        GeoRender_ApplyMaterialState();
    }
}

extern s32 D_8660694C[][4];
extern s32 D_86606ACC[];
extern s32 D_86606ADC[];
extern void Audio_PlayDefaultSound(s32);
#define SG (*(St54Game *)&D_86606788)
#define AB00 D_8660AB00[0]
#define AB04 D_8660AB00[1]
#define AB08 D_8660AB08
#define AB0C D_8660AB0C
#define AB10 D_8660AB10

// The three function statics are promoted into registers by uopt (store-backs
// before calls), which only happens for function-scope statics.
void func_86600298(void) {
    static s32 D_8660AB08;
    static s32 D_8660AB0C;
    static s32 D_8660AB10;
    s32 idx;
    s32 step;
    s32 e;

    if (D_866066EC != 0) {
        do {
            AB08 = guRandom() % 1000;
            if (AB08 < 250) {
                AB0C = 1;
            } else if (AB08 < 500) {
                AB0C = 2;
            } else if (AB08 < 750) {
                AB0C = 3;
            } else if (AB08 < 1000) {
                AB0C = 4;
            }
        } while (AB0C == SG.x5C);
    } else {
        for (;;) {
            if (D_86606ACC[0] == 0) {
                AB08 = guRandom() % 24;
            }
            idx = D_86606ACC[0];
            AB0C = D_8660694C[AB08][idx];
            if (++D_86606ACC[0] >= 4) {
                D_86606ACC[0] = 0;
            }
            e = D_866067E4[0];
            if (AB0C != e) break;
        }
    }
    if (D_866066F0 == 1) {
        AB10 = 5;
        AB00 = 1;
        AB04 = 1;
    } else {
        AB04 = 0;
        AB00 = 0;
        step = 1;
        if (SG.x94 < 3) {
            step = 2;
        }
        if ((s32)(Math_NextLcg() % 101) < 50 - SG.x88 * 15) {
            AB10 = 5;
            SG.x88 += step;
        } else {
            AB10 = 6;
            SG.x88 -= step;
        }
        idx = SG.x60[0];
        if (idx != 0) {
            if (AB10 == idx) {
                SG.x98++;
            // PORT: retail reads D_8660694C[24][SG.x94], past the 24 rows: D_86606ACC, then D_86606ADC (x94 is 0..4)
            } else if (SG.x98 < (SG.x94 < 4 ? D_86606ACC[SG.x94] : D_86606ADC[SG.x94 - 4])) {
                AB10 = idx;
                SG.x98++;
            } else {
                SG.x98 = 0;
            }
        }
    }
    if ((e = SG.x5C) == 0) {
        while (TRUE) {
            SG.x5C = guRandom() % 4 + 1;
            e = SG.x5C;
            if (AB0C != e) break;
        }
        SG.x60[0] = AB10;
        SG.x40[e] = 2;
        Audio_PlayDefaultSound(0x2F03);
        e = SG.x5C;
    } else {
        D_8660AAEC[SG.xC] = 0;
        if (D_866066F0 == 0) {
            D_8660AB00[SG.x18 - 5] = 0;
            SG.x60[SG.xC] = 0;
            e = SG.x5C;
        }
    }
    SG.xC = e;
    SG.x18 = SG.x60[0];
    D_8660AAEC[SG.xC] = SG.x18;
    D_8660AB00[SG.x18 - 5] = 1;
    SG.x60[SG.xC] = SG.x18;
    SG.x5C = AB0C;
    SG.x60[0] = AB10;
}
// Rest of fragment54's .bss after func_86600298's statics (0x8660AB18-0x8660AB50).
static u8 sBss_8660AB18[0x38];

extern s32 D_866066F4[];
extern s32 D_86606710;
extern s32 D_8660670C;
#define G54 ((St54 *)&D_86606788)
#define REC (((Rec54 *)D_8660A990)[i])
void func_86600678(void) {
    s32 i;
    s32 pad[4]; // FAKE
    // PORT: retail never sets these before the loop. It loads them from stale stack (sp+0x48, sp+0x44) that never holds
    // 1 there (checked in ares), so each call starts with both clear; they then carry over from one player to the next.
    // Left unset, clang dropped both tests and the COMs always pressed a random lamp instead of the lit one.
    s32 flagB = 0;
    s32 flagA = 0;
    s32 r;
    s32 a0;
    s32 base;
    s32 v1;

    for (i = 0; i < 4; i++) {
        if (D_866066F4[i] == 0) {
            continue;
        }
        if (REC.x4 != 0) {
            continue;
        }
        REC.x4 = 1;
        r = guRandom();
        base = 0;
        switch (D_866066F4[i]) {
            case 1:
                switch (REC.x48) {
                    case 0: a0 = D_86606710; break;
                    case 1: a0 = D_86606710 - 10; break;
                    case 2: a0 = D_86606710 - 30; break;
                    case 3: a0 = D_86606710 - 40; break;
                    case 4: a0 = D_86606710 - 50; break;
                    default: a0 = 100; break;
                }
                a0 += G54->x90 << 3;
                base += (r % 399) / a0 + D_8660670C;
                v1 = G54->x0 + base;
                REC.x14 = v1;
                REC.x8 = G54->xC;
                if ((G54->x10 - REC.x40) < v1) {
                    flagB = 1;
                    if (((r % 399) < 10) && (G54->x90 < 7)) {
                        flagA = 1;
                    } else {
                        REC.x24 = 1;
                    }
                }
                break;
            case 2:
                switch (REC.x48) {
                    case 0: a0 = D_86606710; break;
                    case 1: a0 = D_86606710 - 20; break;
                    case 2: a0 = D_86606710 - 40; break;
                    case 3: a0 = D_86606710 - 70; break;
                    case 4: a0 = D_86606710 - 90; break;
                    default: a0 = 100; break;
                }
                a0 += G54->x90 * 10;
                base += (r % 399) / a0 + D_8660670C;
                v1 = G54->x0 + base;
                REC.x14 = v1;
                REC.x8 = G54->xC;
                if ((G54->x10 - REC.x40) < v1) {
                    flagB = 1;
                    if ((r % 399) < 30) {
                        flagA = 1;
                    } else {
                        REC.x24 = 1;
                    }
                }
                break;
            case 3:
                switch (REC.x48) {
                    case 0: a0 = D_86606710; break;
                    case 1: a0 = D_86606710 - 20; break;
                    case 2: a0 = D_86606710 - 30; break;
                    case 3: a0 = D_86606710 - 40; break;
                    case 4: a0 = D_86606710 - 50; break;
                    default: a0 = 70; break;
                }
                a0 += G54->x90 * 20;
                if (G54->x90 >= 8) {
                    base = -1;
                    a0 -= 150;
                }
                if (a0 <= 0) {
                    a0 = 10;
                }
                base += (r % 399) / a0 + D_8660670C;
                v1 = G54->x0 + base;
                REC.x14 = v1;
                REC.x8 = G54->xC;
                if ((G54->x10 - REC.x40) < v1) {
                    flagB = 1;
                    if (G54->x90 >= 7) {
                        if ((r % 399) < 50) {
                            flagA = 1;
                        } else {
                            REC.x24 = 1;
                        }
                    } else if ((r % 399) < 100) {
                        flagA = 1;
                    } else {
                        REC.x24 = 1;
                    }
                }
                break;
            case 4:
                switch (REC.x48) {
                    case 0: a0 = D_86606710; break;
                    case 1: a0 = D_86606710 - 10; break;
                    case 2: a0 = D_86606710 - 30; break;
                    case 3: a0 = D_86606710 - 40; break;
                    case 4: a0 = D_86606710 - 50; break;
                    default: a0 = 100; break;
                }
                a0 += G54->x90 * 25;
                base += (r % 399) / a0 + D_8660670C;
                v1 = G54->x0 + base;
                REC.x14 = v1;
                REC.x8 = G54->xC;
                if ((G54->x10 - REC.x40) < v1) {
                    flagB = 1;
                    if ((r % 399) < 120) {
                        flagA = 1;
                    }
                }
                break;
        }
        if (flagB == 1) {
            if (flagA == 1) {
                REC.x8 = (Math_NextLcg() & 3) + 1;
            } else {
                REC.x8 = G54->x5C;
            }
        }
    }
}


extern s32 D_866066F4[];
void func_86600C70(s32 arg0) {
    u8 *record;

    record = (u8 *)D_8660A990 + arg0 * 0x58;
    *(s32 *)(record + 0x18) = 1;
    *(s32 *)(record + 0x10) = -1;
    if (D_866066F4[arg0] != 0) {
        *(s32 *)(record + 4) = 0;
    }
}

/* mkdraft:func_86600CC4 begin */
extern void func_86600298();
extern s32 D_866066F4[];
extern s32 D_86606724;
extern s32 D_86606744;
extern s32 D_8660674C;
extern s32 D_86606ADC[]; // PORT: indexed by S54(0x94) (was a scalar)


void func_86600CC4(void)
{
  s32 i;
  s32 value;
  D_86606744 = 1;
  value = guRandom() % 30;
  value += 40;
  if ((value / 2) == 0)
  {
    D_86606798 = D_8660722C + value;
  }
  else
  {
    D_86606798 = D_8660722C - (value / 5);
  }
  if ((*((s32 *) (((u8 *) (&D_86606788)) + 0x14))) < 10)
  {
    // FAKE: the unused 0 operand orders the D_86606724 load after the 0x94 load and before
    // the addu, which is what the target does; without it the 0x10 load comes first and the
    // loop's temporaries change; diff score 85.
    D_8660674C = ((*((s32 *) (((u8 *) (&D_86606ADC)) + ((*((s32 *) (((u8 *) (&D_86606788)) + 0x94))) << 2)))) + (*((s32 *) (((u8 *) (&D_86606788)) + 0x10)))) - ((0, D_86606724));
  }
  else
  {
    D_8660674C = ((*((s32 *) (((u8 *) (&D_86606788)) + 0x10))) - D_86606724) - 5;
  }
  *((s32 *) (((u8 *) (&D_86606788)) + 0)) = 0;
  for (i = 0; i != 4; i++)
  {
    if (D_866066F4[i] == 0)
    {
      continue;
    }
      *((s32 *) ((((u8 *) (&D_8660A990)) + (i * 0x58)) + 4)) = 0;
      *((s32 *) ((((u8 *) (&D_8660A990)) + (i * 0x58)) + 0x14)) = 0;
  }


  func_86600298();
}
/* mkdraft:func_86600CC4 end */

/* mkdraft:func_86600E00 begin */
extern s32 D_86606720;
extern f32 D_8660673C;
extern f32 D_86606750;
// Convert the frame counter and refresh scale for each active player model.
void func_86600E00(void) {
    s32 player;

    D_8660673C = D_86606720;
    D_8660673C /= 60.0f;
    for (player = 0; player < 4; player++) {
        if (*(s32 *)(D_8660A990 + player * 0x58 + 0x50) == 201) {
            ((&D_86607410[player]))->unk_030.z = D_86606750;
            D_86607410[player].unk_030.y = D_86606750;
            D_86607410[player].unk_030.x = D_86606750;
        }
    }
}
/* mkdraft:func_86600E00 end */

extern s32 D_8660671C;
extern s32 D_86606720;
extern s32 D_86606724;
extern f32 D_8660673C;
extern void func_87F0CB58(void);


void func_86600EEC(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        *(s32 *)(D_8660A990 + i * 0x58 + 0x00) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x04) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x10) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x0C) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x24) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x18) = 1;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x28) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x14) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x08) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x2C) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x30) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x38) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x40) = guRandom() % D_86606724 - 5;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x44) = 0;
        *(s32 *)(&D_86606788 + 0x34 + i * 4) = 0;
        *(s32 *)(&D_86606788 + 0x44 + i * 4) = 0;
        *(s32 *)(&D_86606788 + 0x64 + i * 4) = 0;
        D_8660AAEC[1 + i] = 0;
        *(s32 *)(&D_86606788 + 0x78) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x3C) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x48) = Math_NextLcg() % 5;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x4C) = 0;
        *(s32 *)(D_8660A990 + i * 0x58 + 0x54) = 10;
    }
    *(s32 *)(&D_86606788 + 0x90) = Math_NextLcg() % 11;
    *(s32 *)(&D_86606788 + 0x0C) = 0;
    *(s32 *)(&D_86606788 + 0x8C) = 0;
    *(s32 *)(&D_86606788 + 0x9C) = 0x50;
    *(s32 *)(&D_86606788 + 0xA0) = 0;
    *(s32 *)(&D_86606788 + 0xA4) = 0;
    D_8660722C = D_8660671C * 30;
    switch (*(s32 *)(&D_86606788 + 0x94)) {
    case 1:
        D_8660722C = 0x3C;
        D_86606724 = 0x19;
        break;
    case 2:
        D_8660722C = 0x3C;
        D_86606724 = 0x19;
        break;
    case 3:
        D_8660722C = 0x50;
        D_86606724 = 0x28;
        break;
    case 4:
        D_8660722C = 0x78;
        D_86606724 = 0x3C;
        break;
    default:
        D_8660722C = 0x46;
        D_86606724 = 0x23;
        break;
    }
    D_8660673C = D_86606720;
    *(s32 *)(&D_86606788 + 0x14) = 0;
    *(s32 *)(&D_86606788 + 0x7C) = 0;
    *(s32 *)(&D_86606788 + 0x10) = 0;
    *(s32 *)(&D_86606788 + 0x00) = 0;
    D_8660673C = D_8660673C / 60.0f;
    *(s32 *)(&D_86606788 + 0x88) = 0;
    *(s32 *)(&D_86606788 + 0x54) = 0;
    *(s32 *)(&D_86606788 + 0x5C) = 0;
    *(s32 *)(&D_86606788 + 0x60) = 0;
    *(s32 *)(&D_86606788 + 0x74) = 0;
    *(s32 *)(&D_86606788 + 0x80) = 0x1B;
    *(s32 *)(&D_86606788 + 0x84) = 0;
    *(f32 *)(&D_86606788 + 0x58) = 0.0f;
    func_87F03B8C(&D_866072E8.pool);
    func_87F0CB58();
}

extern s32 D_86606728;
extern s32 D_86606AFC[];


void func_86601188(s32 arg0, s32 arg1) {
    // Stack filler: retail keeps the named locals at 0x30-0x4C and spills arg0
    // at 0x58; dropping these two slots moves every local and breaks the frame.
    volatile s32 pad[2];
    s32 type;
    s32 color;
    s32 zscale;
    s32 count;
    s32 scale;
    u32 rand2;
    u32 rand1;
    u32 rand0;

    if (arg1 == 1) {
        zscale = -260;
        type = 45;
        color = 0xC8;
        count = 2;
        scale = 12;
        if (D_866067FC < D_86606728) {
            type = 5;
            color = 0x69;
            count = 1;
            scale = 8;
        }
        if (arg0 >= 2) {
            color -= 18;
        }
        if (arg0 & 1) {
            type += 28;
        }
    }
    if (arg1 == 0) {
        scale = 3;
        count = 1;
        type = D_86606AFC[*(s32 *)(D_8660A998 + arg0 * 88) * 2 - 2];
        color = D_86606AFC[*(s32 *)(D_8660A998 + arg0 * 88) * 2 - 1];
        zscale = 100;
    }
    rand0 = Math_NextLcg();
    rand1 = Math_NextLcg();
    rand2 = Math_NextLcg();
    func_87F03884(&D_86607260, 0, (&D_86607410[arg0]), (f32)type, (f32)color, (f32)zscale,
                  (rand0 % 31) * 0x200,
                  (Port_IdoU32ToF32(rand1) / 4294967296.0f) * 1.5f * (f32)scale,
                  rand2 % (count + 1) + 1);
}

extern s32 D_86606730;
void func_86601398(s32 arg0) {
    u8 *record = D_8660A990 + arg0 * 0x58;
    *(s32 *)(record + 0xC) += 1;
    *(s32 *)(record + 0x10) = 1;
    *(s32 *)(record + 0x18) += 1;
    if (*(s32 *)(record + 0x18) >= 0x20) {
        *(s32 *)(record + 0x18) = 0x20;
        if (D_86606730 != 0) {
            *(s32 *)(record + 0xC) += 1;
        }
    }
}

/* mkdraft:func_86601408 begin */
extern s32 D_86606B1C;
extern s32 D_86606B20[];
extern f32 D_80088E50[];
extern f32 D_80087E50[];


void func_86601408(s32 arg0) {
    s32 table_index;
    u8 *player;
    s32 i;
    u16 angle;
    s32 raw_angle;
    u32 rand0;
    u32 rand1;
    // FAKE: `volatile` is what holds the frame at 0x98. The pointer is reloaded
    // from 0x78(sp) either way, but a plain local leaves the frame at 0xA0.
    S1_unk_D_86002F58_004_000 * volatile ptr;

    player = D_8660A990 + arg0 * 0x58;

    // Player-record field +0x50: 0xC9 forces the spawn scale to 8.
    if (*(s32 *)(player + 0x50) == 0xC9) {
        D_86606B1C = 8;
    }
    // The comma init is load-bearing: assigning ptr in its own statement makes
    // IDO place the hoisted float constants one slot later in the preheader.
    for (ptr = &D_86607410[arg0], i = 0; i != 2; i++) {
        raw_angle = (u16)Math_NextLcg();
        angle = raw_angle;
        // Player-record field +0x28 selects which quarter turn biases the
        // sampled angle: 1 and 3 turn it back (case 3 only above 0x4001),
        // 2 and 4 turn it forward (case 4 only outside 0x4000..0xC000).
        switch (*(s32 *)(player + 0x28)) {
        case 1:
            if ((u16)raw_angle >= 0x8001) { angle = (u16)raw_angle - 0x4000; }
            break;
        case 2:
            if ((u16)raw_angle < 0x8000) { angle = (u16)raw_angle + 0x4000; }
            break;
        case 3:
            if ((u16)raw_angle >= 0x4001 && (u16)raw_angle < 0xC000) { angle = (u16)raw_angle - 0x4000; }
            break;
        case 4:
            if ((u16)raw_angle < 0x4000 || (u16)raw_angle >= 0xC001) { angle = (u16)raw_angle + 0x4000; }
            break;
        }
        // Named so the D_86606B20 address takes $t0 and this index takes $t1;
        // inlining `angle >> 4` swaps the two.
        table_index = angle >> 4;
        rand0 = Math_NextLcg();
        rand1 = Math_NextLcg();

        // D_86606B20 holds one s32 x/y pair per facing mode, at field +0x28 * 8;
        // the -8 and -4 load offsets pick that pair's x and y.
        // PORT: from the idle pose (+0x28 == 0) retail reads the two words before the table: D_86606AFC[7], D_86606B1C
        func_87F03884(&D_86607260, 1, ptr,
            (f32)D_86606B1C * D_80088E50[table_index] + (f32)(*(s32 *)(player + 0x28) == 0 ? D_86606AFC[7] : *(s32 *)((u8 *)D_86606B20 + *(s32 *)(player + 0x28) * 2 * 4 - 8)),
            (f32)D_86606B1C * D_80087E50[table_index] + (f32)(*(s32 *)(player + 0x28) == 0 ? D_86606B1C : *(s32 *)((u8 *)D_86606B20 + *(s32 *)(player + 0x28) * 2 * 4 - 4)),
            -260.0f, angle - 0x3FFF,
            (Port_IdoU32ToF32(rand0) / 4294967296.0f) * 0.7f * 6.0f,
            (rand1 % 5) + 2);
    }
}
/* mkdraft:func_86601408 end */

extern s32 D_86606B40[][2];
void func_866016D0(s32 arg0) {
    volatile s32 pad[3];
    u32 rand1;
    u32 rand0;
    u32 rand2;
    s32 *coords;
    void *ptr;

    rand0 = Math_NextLcg();
    rand1 = Math_NextLcg();
    rand2 = Math_NextLcg();
    coords = D_86606B40[arg0];
    ptr = (&D_866079B0[arg0]);
    func_87F03884(&D_866072E8, 0, ptr, (f32)coords[0], (f32)coords[1], 0.0f, (rand0 % 31) * 0x200, (Port_IdoU32ToF32(rand1) / 4294967296.0f) * 0.5f * (f32)2, rand2 & 3);
}

/* mkdraft:func_866017E0 begin */
extern s32 D_866066F0;
extern s32 D_866066F4[];
extern void func_86600C70(s32);
extern void func_86601398(s32);
extern void func_86601408(s32);


void func_866017E0(s32 arg0) {
    u8 *record;

    record = D_8660A990 + arg0 * 0x58;
    if (*(s32 *)(record + 8) == 0) {
        return;
    }
    // The field and table reads below repeat on purpose: uopt common-expressions
    // each pair into one load, and keeping them out of named locals is what
    // leaves the frame at 0x30 rather than 0x38.
    if (D_8660AAEC[*(s32 *)(record + 8)] == 0) {
        if (*(s32 *)(record + 0x24) == 0) {
            func_86600C70(arg0);
        }
        if (*(s32 *)(record + 0x24) == 1) {
            func_86601398(arg0);
            *(s32 *)(record + 0x24) = 0;
        }
    } else {
        if ((D_866066F0 == 0) && (D_866066F4[arg0] == 0)) {
            if (D_8660AAEC[*(s32 *)(record + 8)] == *(s32 *)(record + 0x20)) {
                func_86601398(arg0);
            } else {
                func_86600C70(arg0);
            }
        } else {
            func_86601398(arg0);
            if (D_866066F4[arg0] != 0) {
                *(s32 *)(record + 4) = 0;
            }
        }
        func_86601408(arg0);
    }
}
/* mkdraft:func_866017E0 end */

extern s32 D_866066F0;
extern s32 D_86606B60;
extern s32 D_8660AB00[];
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
#ifdef CC_CHECK
/* No path returns a value. Preserve IDO's original return category below,
 * which affects allocation even though callers consume no defined result. */
void
#else
s32
#endif
func_86601910(s32 arg0, void *arg1) {
  if ((((arg0 == 0) || (arg0 != 2)) || (D_8660678C != 1)) || (D_866066F0 == 2)) {
    return;
  }
  D_86606B60 += 1;
  if (D_86606B60 < 6) {
    return;
  }
  ModelAnim_SetSpeed(arg1, 0x10000);
  ModelAnim_SetEventFrame(arg1, 0);
  if ((D_8660AB00[0] != 0) && (D_8660AB00[1] != 0)) {
    ModelAnim_SetEventTrack(arg1, 2);
  } else if (D_8660AB00[0] != 0) {
    ModelAnim_SetEventTrack(arg1, 0);
  } else if (D_8660AB00[1] != 0) {
    ModelAnim_SetEventTrack(arg1, 1);
  }
  D_86606B60 = 0;
}

extern s32 D_866066F4[];
extern s32 D_86606748;
extern s32 ModelAnim_SetAnimation(void *, s32);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h


void func_86601A04(S1_unk_D_86002F58_004_000 *arg0, s32 arg1) { // PORT: arg0 is a model
    s32 index;

    index = arg1;
    switch (*(s32 *)(D_8660A990 + index * 0x58 + 0x28)) {
    case -1:
        if (*(s32 *)(D_8660A990 + index * 0x58 + 0x38) == 1) {
            if (ModelAnim_IsFinished(arg0) == 1 || D_86606748 == 0) {
                ModelAnim_SetFrame((u8 *)arg0, 0);
                ModelAnim_SetAnimation((&D_86607410[index]), 10);
                ModelAnim_SetEventFrame((u8 *)arg0, 0);
                ModelAnim_SetEventTrack(arg0, 10);
                Audio_PlayObjectSound(0x2F08, (u8)index);
                *(s32 *)(D_8660A990 + index * 0x58 + 0x38) = 0;
            }
        } else if (ModelAnim_IsFinished(arg0) == 1) {
            *(s32 *)(D_8660A990 + index * 0x58 + 0x28) = 0;
            *(s32 *)(D_8660A990 + index * 0x58 + 4) = 0;
            ModelAnim_SetEventFrame((u8 *)arg0, 0);
            ModelAnim_SetEventTrack(arg0, 0);
            ModelAnim_SetAnimation((&D_86607410[index]), 0);
        }
        break;
    case 0:
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        if ((arg0->unk_040.unk_08 >> 16) == 12) {
            if ((*(s32 *)(D_8660A990 + index * 0x58 + 0x3C) >= 21 && D_866066F4[index] == 0) || *(s32 *)(D_8660A990 + index * 0x58 + 8) == 0) {
                if ((arg0->unk_040.unk_08 >> 16) == 13) { //!bug dead: the id was just tested for 12
                    *(s32 *)(D_8660A990 + index * 0x58 + 0x3C) = 0;
                    ModelAnim_SetEventFrame((u8 *)arg0, 13);
                    ModelAnim_SetFrame((u8 *)arg0, 13);
                }
            } else {
                ModelAnim_SetEventFrame((u8 *)arg0, 11);
                ModelAnim_SetFrame((u8 *)arg0, 11);
            }
        }
        if (ModelAnim_IsFinished(arg0) == 1) {
            *(s32 *)(D_8660A990 + index * 0x58 + 0x28) = 0;
            *(s32 *)(D_8660A990 + index * 0x58 + 0x10) = 0;
            ModelAnim_SetEventFrame((u8 *)arg0, 0);
            ModelAnim_SetEventTrack(arg0, 0);
            ModelAnim_SetAnimation((&D_86607410[index]), 0);
            ((&D_866098A0[index]))->unk_030.y = 0.0f;
            ((&D_866098A0[index]))->unk_030.x = 0.0f;
        }
        break;
    }
}

extern s32 D_866066F4[];
extern s32 D_866066F0;

// Per-frame record setup for the entity at arg1 (stride 0x58 in D_8660A990).
// The 16-bit word at arg0v+6 is split into a direction/mask half (0xF00 selects
// the stored value) and a low nibble tested bit by bit (8/4/1/2 -> 1..4 at
// record+8) while a state at record+0x1C is still zero. mode >= 2 goes through
// the low-nibble path, mode < 2 through the mask/0xC000 path. The tail compares
// record+0x14 against D_86606788. Returns 1 on any transition.


s32 func_86601C98(void *arg0v, s32 arg1) {
    s32 temp;
    s32 var_v1;
    u16 var_v0;
    s32 var_v0b;
    s32 x;
    s32 y;
    s16 b;
    s32 f;
    s32 mask;
    s32 mode;
    u16 g;

    if (arg1 == 0) {} // FAKE
    if (arg0v == 0) {} // FAKE
    var_v1 = 0;
    var_v0 = 0;
    f = *(u16 *)((u8 *)arg0v + 6);
    temp = f;
    if (f & 0xF00) {
        f &= 0xFFFF;
        var_v0 = f;
    } else {
        f = *(s16 *)((u8 *)arg0v + 2);
        if (f < 0) {
            x = -f;
        } else {
            x = f;
        }
        b = *(s16 *)((u8 *)arg0v + 4);
        if (b < 0) {
            y = -b;
        } else {
            y = b;
        }
        if (y < x) {
            if (f >= 0xB) {
                var_v0 = 0x100;
            }
            if (f < -0xA) {
                var_v0 = 0x200;
            }
        } else {
            if (b >= 0xB) {
                var_v0 = 0x800;
            }
            if (b < -0xA) {
                var_v0 = 0x400;
            }
        }
    }
    if (D_866066F4[arg1] == 0) {
        mode = D_866066F0;
        mask = temp & 0xC000;
        if (mode < 2) {
            if (mask != 0) {
                if (*(s32 *)(D_8660A990 + arg1 * 0x58 + 0x1C) == 0) {
                    var_v1 = 1;
                    *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 0;
                    *(s32 *)(D_8660A990 + arg1 * 0x58 + 0x3C) = 1;
                    if (mode == 0) {
                        g = *(u16 *)((u8 *)arg0v + 6);

                        if (g & 0x8000) {
                            *(s32 *)(D_8660A990 + arg1 * 0x58 + 0x20) = 5;
                        } else if (g & 0x4000) {
                            *(s32 *)(D_8660A990 + arg1 * 0x58 + 0x20) = 6;
                        }
                    }
                    if (mode == 0) {} // FAKE: keeps `mode` ($a2) live across the reload so `g` takes $a3; without it, score 35 (g -> $a2)
                    *(s32 *)(D_8660A990 + arg1 * 0x58 + 0x1C) = 1;
                    *(s32 *)(D_8660A990 + arg1 * 0x58 + 0x14) = *(s32 *)&D_86606788;
                    if (var_v0 & 0x800) {
                        *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 1;
                        goto done;
                    }
                    if (var_v0 & 0x400) {
                        *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 2;
                        goto done;
                    }
                    if (var_v0 & 0x100) {
                        *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 3;
                        goto done;
                    }
                    if (var_v0 & 0x200) {
                        *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 4;
                        goto done;
                    }
                    goto done;
                }
            }
            if (mask == 0) {
                *(s32 *)(D_8660A9AC + arg1 * 0x58) = 0;
            }
            goto done;
        }
        var_v0b = temp & 0xF;
        if (var_v0b != 0) {
            if (*(s32 *)(D_8660A990 + arg1 * 0x58 + 0x1C) == 0) {
                *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 0;
                *(s32 *)(D_8660A990 + arg1 * 0x58 + 0x1C) = 1;
                temp = *(u16 *)((u8 *)arg0v + 6);
                var_v1 = 1;
                var_v0b = 1;
                if (temp & 8) {
                    *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 1;
                    goto done;
                }
                if (temp & 4) {
                    *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 2;
                    goto done;
                }
                if (temp & 1) {
                    *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 3;
                    goto done;
                }
                if (temp & 2) {
                    *(s32 *)(D_8660A990 + arg1 * 0x58 + 8) = 4;
                    goto done;
                }
                goto done;
            }
        }
        if (var_v0b == 0) {
            *(s32 *)(D_8660A9AC + arg1 * 0x58) = 0;
        }
        goto done;
    }
    if (*(s32 *)((u8 *)&D_8660A9A4 + arg1 * 0x58) < *(s32 *)&D_86606788) {
        var_v1 = 1;
    }
done:
    return var_v1;
}

extern s32 D_86606B80[][4];
extern s32 D_86606BC0[][4];
extern f32 D_86606718;
extern s32 ModelAnim_SetAnimation(void *, s32);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
void func_86601F70(void *arg0, s32 arg1) {
    u8 *record;
    S1_unk_D_86002F58_004_000 *position;

    record = D_8660A990 + arg1 * 0x58;
    *(s32 *)(record + 0x4C) = 1;
    position = &D_866098A0[arg1];
    position->unk_024.x = (f32)D_86606B80[arg1][*(s32 *)(record + 8)];
    position->unk_024.y = (f32)D_86606BC0[arg1][*(s32 *)(record + 8)];
    position->unk_030.y = D_86606718;
    position->unk_030.x = D_86606718;
    switch (*(s32 *)(record + 8)) {
    case 1:
        if (*(s32 *)(record + 0x28) == 1) {
            break;
        }
        *(s32 *)(record + 0x28) = 1;
        ModelAnim_SetAnimation((&D_86607410[arg1]), 3);
        ModelAnim_SetEventFrame(arg0, 0);
        ModelAnim_SetEventTrack(arg0, 3);
        // PORT: D_86606B84 / D_86606BC4 were ELF-only aliases of [arg1][1] of these tables
        position->unk_024.x = (f32)D_86606B80[arg1][1];
        position->unk_024.y = (f32)D_86606BC0[arg1][1];
        Audio_PlayObjectSound((u16)(arg1 + 0x2F04), (u8)arg1);
        break;
    case 2:
        if (*(s32 *)(record + 0x28) == 2) {
            break;
        }
        *(s32 *)(record + 0x28) = 2;
        ModelAnim_SetAnimation((&D_86607410[arg1]), 4);
        ModelAnim_SetEventFrame(arg0, 0);
        ModelAnim_SetEventTrack(arg0, 4);
        Audio_PlayObjectSound((u16)(arg1 + 0x2F04), (u8)arg1);
        break;
    case 3:
        if (*(s32 *)(record + 0x28) == 3) {
            break;
        }
        *(s32 *)(record + 0x28) = 3;
        ModelAnim_SetAnimation((&D_86607410[arg1]), 1);
        ModelAnim_SetEventFrame(arg0, 0);
        ModelAnim_SetEventTrack(arg0, 1);
        Audio_PlayObjectSound((u16)(arg1 + 0x2F04), (u8)arg1);
        break;
    case 4:
        if (*(s32 *)(record + 0x28) == 4) {
            break;
        }
        *(s32 *)(record + 0x28) = 4;
        ModelAnim_SetAnimation((&D_86607410[arg1]), 2);
        ModelAnim_SetEventFrame(arg0, 0);
        ModelAnim_SetEventTrack(arg0, 2);
        Audio_PlayObjectSound((u16)(arg1 + 0x2F04), (u8)arg1);
        break;
    default:
        *(s32 *)(record + 0x4C) = 0;
        position->unk_030.y = 0.0f;
        position->unk_030.x = 0.0f;
        break;
    }
    if (*(s32 *)(record + 0x10) == -1) {
        *(s32 *)(record + 0x38) = 1;
        *(s32 *)(record + 0x4C) = 0;
        position->unk_030.y = 0.0f;
        position->unk_030.x = 0.0f;
        *(s32 *)(record + 0x28) = -1;
    }
}

/* mkdraft:func_86602260 begin */
extern s32 D_86606714;
extern void func_86601A04(S1_unk_D_86002F58_004_000 *, s32);
extern s32 func_86601C98(void *, s32);
extern void func_866017E0(s32);
extern void func_86601F70(void *, s32);


void func_86602260(s32 arg0, S1_unk_D_86002F58_004_000 *arg1) { // PORT: a model callback (arg1 was void *)
    s32 temp_s0;
    s32 temp_v0;
    S1_unk_D_86002F58_004_000 *temp_v0_2;
    u8 *temp_v1;

    temp_s0 = (s32)arg1->unk_000.unk_14;
    if ((arg0 != 0) && (arg0 == 2) && (D_8660678C == 1)) {
        if (D_86606714 == 1) {
            *(s32 *)(D_8660A9AC + (temp_s0 * 0x58)) = 1;
            return;
        }
        ModelAnim_SetSpeed((u8 *)arg1, 0x10000);
        temp_v1 = D_8660A990 + (temp_s0 * 0x58);
        arg0 = *(s32 *)(temp_v1 + 0x3C);
        if (arg0 > 0) {
            *(s32 *)(temp_v1 + 0x3C) = arg0 + 1;
        }
        func_86601A04(arg1, temp_s0);
        temp_v0 = *(s32 *)(temp_v1 + 0x28);
        *(s32 *)(temp_v1 + 0x10) = 0;
        if (temp_v0 != -1) {
            if ((temp_v0 != 1) && (temp_v0 != 2) && (temp_v0 != 3)) {
                if (temp_v0 == 4) {
                    goto block_14;
                }
            } else {
block_14:
                        Audio_PlayObjectSound(((temp_s0 << 8) | 0x200B) & 0xFFFF, (u8)temp_s0);
            }
            *(s32 *)(temp_v1 + 0x4C) = 0;
            if (func_86601C98((u8 *)&D_800CE060[temp_s0], temp_s0) == 1) {
                func_866017E0(temp_s0);
                func_86601F70(arg1, temp_s0);
                return;
            }
            temp_v0_2 = (&D_866098A0[temp_s0]);
            temp_v0_2->unk_030.y = 0.0f;
            temp_v0_2->unk_030.x = 0.0f;
        }
    }
}
/* mkdraft:func_86602260 end */

/* mkdraft:func_866023F4 begin */
extern s32 D_86606714;
extern s32 D_86606734;
extern s32 D_86606740;
extern s32 ModelAnim_SetAnimation(void *, s32);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h


void func_866023F4(s32 mode, S1_unk_D_86002F58_004_000 *arg1) { // PORT: a model callback (arg1 was void *)
    s32 idx;
    s32 *state;
    s32 i;

    idx = (s32)arg1->unk_000.unk_14;
    switch (mode) {
    case 0:
        ModelAnim_SetAnimation(arg1, 0);
        ModelAnim_SetFrame((u8 *)arg1, 8);
        break;
    case 2:
        if (D_8660AAEC[1 + idx] != 0 && D_8660678C == 1 && D_86606714 != 1) {
            ModelAnim_SetSpeed((u8 *)arg1, 0x10000);
            if (arg1->unk_040.unk_08 >> 16 >= 4) {
                // The four iterations are unrolled at -O2; retail's shared
                // `lui $at` per record comes from reaching both members through
                // D_866098A0 instead of their individual D_866098xxD4/D0 aliases.
                for (i = 0; i < 4; i++) {
                    ((&D_866098A0[i]))->unk_030.y = 0.0f;
                    ((&D_866098A0[i]))->unk_030.x = 0.0f;
                }
            }
            if (arg1->unk_040.unk_08 >> 16 >= 5) {
                D_8660A9DC = 0;
                D_8660AA34 = 0;
                D_8660AA8C = 0;
                D_8660AAE4 = 0;
            }
            state = (s32 *)((u8 *)&D_86606788 + idx * 4);
            switch (state[0x11]) {
            case 0:
                break;
            case 1:
                ModelAnim_SetFrame((u8 *)arg1, 5);
                ModelAnim_SetAnimation(arg1, 0);
                state[0xD]++;
                if (state[0xD] >= 4) {
                    state[0xD] = 0;
                    state[0x11] = 0;
                }
                break;
            case 2:
                ModelAnim_SetFrame((u8 *)arg1, 0);
                ModelAnim_SetAnimation(arg1, 0);
                state[0xD]++;
                if (state[0xD] >= 4) {
                    state[0xD] = 0;
                    state[0x11] = 3;
                }
                break;
            case 3:
                if (arg1->unk_040.unk_08 >> 16 >= D_86606740) {
                    ModelAnim_SetFrame((u8 *)arg1, (s16)D_86606740);
                }
                if (D_86606734 == 0) {
                    if (state[0x19] == 5) {
                        ModelAnim_SetEventTrack(arg1, 0);
                    } else {
                        ModelAnim_SetEventTrack(arg1, 1);
                    }
                    if (arg1->unk_054.unk_08 >= 5) {
                        ModelAnim_SetEventFrame((u8 *)arg1, 0);
                    }
                }
                break;
            }
        }
        break;
    }
}
/* mkdraft:func_866023F4 end */

extern void GeoCamera_SetEyeAtUp(void *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, u16 arg7);// PORT: as defined in game/src/38A00.c
s32 func_8660265C(s32 arg0, void *arg1) {
    // PORT: camera eye/at read from the f32 table (D_866067A4 = x, D_866067A8 = y z, at-x y z follow); the decomp
    // read them as s32 at N64 offsets from D_86606788, and arg1 was an s32 (truncated host pointer)
    GeoCamera_SetEyeAtUp(arg1, D_866067A4[0], D_866067A8[0], D_866067A8[1], D_866067A8[2], D_866067A8[3], D_866067A8[4], 0);
    return 0;
}

extern void Vec3f_CalculateDistanceAngles(void *, void *, s32 *, s16 *, s16 *); // PORT: void * where the definition takes a pointer
s32 func_866026B8(s32 arg0, SceneDirectionalLight *arg1) {
    s16 pad;
    s32 x;
    s16 y;
    s16 z;

    if (arg0 == 2) {
        Vec3f_CalculateDistanceAngles(&D_80094908->unk_60.at, &D_80094908->unk_60.eye, &x, &y, &z);
        arg1->pitch = y + DEG_TO_BINANG(45);
        arg1->yaw = z - DEG_TO_BINANG(45);
    }
    return 0;
}

extern void Vec3f_CalculateDistanceAngles(void *, void *, s32 *, s16 *, s16 *); // PORT: void * where the definition takes a pointer
s32 func_86602720(s32 arg0, SceneDirectionalLight *arg1) {
    s16 pad;
    s32 x;
    s16 y;
    s16 z;

    if (arg0 == 2) {
        Vec3f_CalculateDistanceAngles(&D_80094908->unk_60.at, &D_80094908->unk_60.eye, &x, &y, &z);
        arg1->pitch = -DEG_TO_BINANG(45) - y;
        arg1->yaw = z + DEG_TO_BINANG(135);
    }
    return 0;
}

extern s32 D_8660670C;
extern s32 D_86606710;
void func_8660278C(void) {
    switch (D_8660681C) {
    case 1:
        D_8660670C = 1;
        D_86606710 = 0x78;
        return;
    case 2:
        D_8660670C = 2;
        D_86606710 = 0x8C;
        return;
    case 3:
        D_8660670C = 4;
        D_86606710 = 0x78;
        return;
    case 4:
        D_8660670C = 6;
        D_86606710 = 0x8C;
        return;
    }
}


extern u32 D_86606C08[];
extern u32 D_86606D24[];
extern u32 D_86606754[];
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern s32 D_86606DD4[];
extern s32 D_86606DF4[];
extern s32 D_86606B64[];
extern s16 D_86606E14[];
extern f32 D_86606750;
extern f32 D_866068CC[];
extern s32 D_866066F4[];
extern void func_87F0C650(void *);
extern void func_87F0C694(void *, s32);
extern void *process_geo_layout(void *, void *);
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void *ModelLibrary_BuildFirstTintedModel(void *, s32, ColorAdjustment);
extern void PokeIcon_InitResourceArchives(void);
extern void GeoNode_CreateContainer(void *, void *); // PORT: void * where the definition takes a pointer
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
// PORT: ModelRenderer_AttachDisplayObjectTo is declared in port_types.h
extern void GeoNode_SetCallback(void *, void *, void *); // PORT: void * where the definition takes a pointer
#define F54(p, o) (*(f32 *)((u8 *)(p) + (o)))
#define S54(o) (*(s32 *)((u8 *)&D_86606788 + (o)))

void func_86602828(void) {
    s32 i;
    s32 j;
    s32 count;
    void *pool;
    u8 *rec;
    s32 *out;
    ColorAdjustment ret;

    if (*(u8 *)((u8 *)D_86607230 + 0x2180) == 4) {
        func_87F0C650(&D_86607310);
        func_87F0C694(&D_86607310, 0x14);
    }
    ModelLibrary_Load(0x38);
    ModelLibrary_Load(0x39);
    ModelLibrary_Load(0xBE);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    D_866073DC = process_geo_layout(pool, D_86606C08);
    D_866073E0 = process_geo_layout(pool, D_86606D24);
    D_86607400 = process_geo_layout(pool, D_86606754);
    D_86607404 = process_geo_layout(pool, D_86606660);
    D_866073F8 = ModelLibrary_BuildFirstModel(pool, 0x38);
    D_866073FC = ModelLibrary_BuildFirstModel(pool, 0x39);
    D_86607408 = ModelLibrary_BuildFirstModel(pool, 0xBE);
    MainPool_FinalizeAllocation(pool);
    for (i = 0; i < 4; i++) {
        *(s32 *)(D_8660A990 + i * 0x58 + 0x50) = *(u8 *)(MG_SESSION_MON(D_86607230, i, 5) + 4);
        if (*(s32 *)(D_8660A990 + i * 0x58 + 0x50) == 0x19) {
            *(s32 *)(D_8660A990 + i * 0x58 + 0x50) = 0xC9;
        } else {
            *(s32 *)(D_8660A990 + i * 0x58 + 0x50) = 0x6B;
        }
        ModelLibrary_Load(*(s32 *)(D_8660A990 + i * 0x58 + 0x50));
        pool = MainPool_AllocState(main_pool_get_available(), 0);
        ret = func_87F0AD50(D_86607230, 5, i);
        D_866073E8[i] = ModelLibrary_BuildFirstTintedModel(pool, *(s32 *)(D_8660A990 + i * 0x58 + 0x50), ret);
        MainPool_FinalizeAllocation(pool);
    }
    S54(0x94) = 0;
    for (i = 0; i < 4; i++) {
        if (*(u8 *)((u8 *)D_86607230 + 0x2182) & (1 << i)) {
            D_866066F4[i] = 0;
            *(s32 *)(D_8660A990 + i * 0x58 + 0x34) = i + 5;
        } else {
            D_866066F4[i] = 4 - *(s8 *)((u8 *)D_86607230 + 0x2181);
            *(s32 *)(D_8660A990 + i * 0x58 + 0x34) = i + 1;
            S54(0x94) = D_866066F4[i];
        }
    }
    if (*(u8 *)((u8 *)D_86607230 + 0x2180) == 4) {
        for (i = 0; i < 4; i++) {
            D_866066F4[i] = 4 - *(s8 *)((u8 *)D_86607230 + 0x2181);
        }
    }
    func_8660278C();
    ModelRenderer_InitDisplayRoots();
    func_87F01870((u8 *)D_86607230);
    func_87F0D48C(&D_86607238, (u8 *)D_86607230, 0);
    func_87F03700(&D_86607260, 0x63);
    func_87F034F0(D_87F15B70, &D_866072E8, 0x28);
    func_87F03700(&D_86607298, 0x28);
    func_87F09EBC(&D_86607358, (u8 *)D_86607230);
    func_86600EEC();
    PokeIcon_InitResourceArchives();
    count = 4;
    GeoNode_CreateContainer(0, D_866071B8);
    GeoNode_CreateContainer(0, D_866071D0);
    GeoNode_CreateContainer(0, D_866071A0);
    GeoNode_CreateContainer(0, D_866071E8);
    GeoNode_CreateContainer(0, D_86607200);
    ModelRenderer_AttachDisplayObjectTo((&D_866079B0[4]), D_866071A0);
    ((&D_866079B0[4]))->unk_030.x = 1.0f;
    ((&D_866079B0[4]))->unk_030.z = 1.0f;
    ((&D_866079B0[4]))->unk_030.y = 1.0f;
    ((&D_866079B0[4]))->unk_024.z = 0.0f;
    ((&D_866079B0[4]))->unk_024.x = 0.0f;
    ((&D_866079B0[4]))->unk_024.y = 0.0f;
    Model_InitDisplayObject((u8 *)(&D_866079B0[4]), 0, -1, D_866073F8);
    GeoNode_SetCallback((&D_866079B0[4]), func_86601910, 0);
    for (i = 0; i < count; i++) {
        ModelRenderer_AttachDisplayObjectTo((&D_866079B0[i]), D_87F15B70);
        Model_InitDisplayObject((u8 *)(&D_866079B0[i]), 0, -1, D_866073E8[i]);
        func_87F06430(&D_866079B0[i].unk_024.x, i);
        ((&D_866079B0[i]))->unk_030.z = 0.15f;
        ((&D_866079B0[i]))->unk_030.y = 0.15f;
        ((&D_866079B0[i]))->unk_030.x = 0.15f;
        ((&D_866079B0[i]))->unk_024.y = 55.0f;
        ModelAnim_SetAnimation((&D_866079B0[i]), 5);
        ModelAnim_SetFrame((u8 *)(&D_866079B0[i]), (s16)(guRandom() % 25));
        ModelAnim_SetEventFrame((u8 *)(&D_866079B0[i]), 0);
        ModelAnim_SetEventTrack((&D_866079B0[i]), 0);
        ModelAnim_SetSpeed((u8 *)(&D_866079B0[i]), 0x10000);
        ModelRenderer_AttachDisplayObject((&D_86607410[i]));
        ((&D_86607410[i]))->unk_030.x = 0.7f;
        ((&D_86607410[i]))->unk_030.z = 0.7f;
        ((&D_86607410[i]))->unk_030.y = 0.7f;
        ((&D_86607410[i]))->unk_024.z = -200.0f;
        if (*(s32 *)(D_8660A990 + i * 0x58 + 0x50) == 0xC9) {
            ((&D_86607410[i]))->unk_030.z = D_86606750;
            ((&D_86607410[i]))->unk_030.y = D_86606750;
            ((&D_86607410[i]))->unk_030.x = D_86606750;
        }
        ((&D_86607410[i]))->unk_024.x = D_86606DD4[i * 2];
        ((&D_86607410[i]))->unk_024.y = D_86606DD4[i * 2 + 1];
        ModelRenderer_AttachDisplayObjectTo((&D_8660A3E0[i]), D_866071B8);
        GeoNode_SetCallback((&D_86607410[i]), func_86602260, (void *)(intptr_t)i);
        ModelRenderer_AttachDisplayObject((&D_866098A0[i]));
        ((&D_866098A0[i]))->unk_030.z = 1.0f;
        ((&D_866098A0[i]))->unk_030.x = 0.0f;
        ((&D_866098A0[i]))->unk_030.y = 0.0f;
        ((&D_866098A0[i]))->unk_024.z = 150.0f;
        ((&D_866098A0[i]))->unk_024.x = D_86606B64[i * 2];
        ((&D_866098A0[i]))->unk_024.y = D_86606B64[i * 2 + 1];
        Model_InitDisplayObject((u8 *)(&D_866098A0[i]), 0, -1, D_86607400);
        ModelRenderer_AttachDisplayObjectTo((&D_86609E40[i]), D_86607200);
        ((&D_86609E40[i]))->unk_024.z = 150.0f;
        ((&D_86609E40[i]))->unk_030.z = 1.0f;
        ((&D_86609E40[i]))->unk_030.x = 12.0f;
        ((&D_86609E40[i]))->unk_030.y = 8.0f;
        ((&D_86609E40[i]))->unk_024.x = D_86606DF4[i * 2];
        ((&D_86609E40[i]))->unk_024.y = D_86606DF4[i * 2 + 1];
        ((&D_86609E40[i]))->unk_01E.z = D_86606E14[i];
        for (j = 0; j < 4; j++) {
            ModelRenderer_AttachDisplayObjectTo((&D_86608220[i][j]), D_866071E8);
            ((&D_86608220[i][j]))->unk_030.x = 1;
            ((&D_86608220[i][j]))->unk_030.y = 1;
            ((&D_86608220[i][j]))->unk_024.z = ((&D_866079B0[4]))->unk_024.z - 50.0f;
            ((&D_86608220[i][j]))->unk_030.z = 1.0f;
            switch (j) {
                case 0:
                    ((&D_86608220[i][j]))->unk_01E.x = -0x8000;
                    ((&D_86608220[i][j]))->unk_01E.y = -0x8000;
                    break;
                case 1:
                    break;
                case 2:
                    ((&D_86608220[i][j]))->unk_01E.z = 0x4000;
                    break;
                case 3:
                    ((&D_86608220[i][j]))->unk_01E.z = -0x4000;
                    break;
            }
            ((&D_86608220[i][j]))->unk_024.x = ((&D_866079B0[4]))->unk_024.x + D_866068CC[i * 8 + j * 2];
            ((&D_86608220[i][j]))->unk_024.y = ((&D_866079B0[4]))->unk_024.y + D_866068CC[i * 8 + j * 2 + 1];
            Model_InitDisplayObject((u8 *)(&D_86608220[i][j]), 0, -1, D_866073FC);
            GeoNode_SetCallback((&D_86608220[i][j]), func_866023F4, (void *)(intptr_t)j);
        }
    }
}


void func_86603100(void) {
}

/* mkdraft:func_86603108 begin */
extern void func_87F09040(void);
extern s32 D_866066F0;
extern s32 D_86606720;
extern s32 D_86606724;
extern s32 D_86606728;
extern s32 D_86606738;
extern s32 D_86606748;
extern f32 D_86606750;
extern s32 D_86606E20;


void func_86603108(void) {
    func_87F09040();
    Font_ResetDrawState();
    Font_SetActive(1, 0);
    Font_EnableTwoCycleTexturing();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
    D_86606E20 = D_86606E20 + 1;
    if (D_86606E20 >= 0x15) {
        D_86606E20 = 0;
    }
    // These string literals are this file's ordinary .rodata, 0x2A0800-0x2A0943;
    // IDO emits them in first-use order, so the call order fixes their addresses.
    Font_PrintfAligned(0x5A, 0x3C, 0, "R:もどる");
    Font_PrintfAligned(0x5A, 0x46, 0, "しゅうりょうスコア:");
    if ((D_86606E20 >= 0xA) || (D_86606790 != 1)) {
        Font_PrintfAligned(0xE6, 0x46, 0, "%d", D_86606720);
    }
    Font_PrintfAligned(0x5A, 0x50, 0, "にゅうりょくボタン:");
    if ((D_86606E20 >= 0xA) || (D_86606790 != 2)) {
        switch (D_866066F0) {
        case 0:
            Font_PrintfAligned(0xE6, 0x50, 0, "J+ABくべつ");
            break;
        case 1:
            Font_PrintfAligned(0xE6, 0x50, 0, "J+ABきょうつう");
            break;
        case 2:
            Font_PrintfAligned(0xE6, 0x50, 0, "Cボタン");
            break;
        }
    }
    Font_PrintfAligned(0x5A, 0x5A, 0, "ランダムタイプ:");
    if ((D_86606E20 >= 0xA) || (D_86606790 != 3)) {
        if (D_866066EC != 0) {
            Font_PrintfAligned(0xE6, 0x5A, 0, "せいせい");
        } else {
            Font_PrintfAligned(0xE6, 0x5A, 0, "パターン");
        }
    }
    Font_PrintfAligned(0x5A, 0x64, 0, "かさなりじかん:");
    if ((D_86606E20 >= 0xA) || (D_86606790 != 4)) {
        Font_PrintfAligned(0xE6, 0x64, 0, "%d", D_86606724);
    }
    Font_PrintfAligned(0x5A, 0x6E, 0, "デモまちじかん:");
    if ((D_86606E20 >= 0xA) || (D_86606790 != 5)) {
        Font_PrintfAligned(0xE6, 0x6E, 0, "%d", D_86606728);
    }
    Font_PrintfAligned(0x5A, 0x78, 0, "きりかえじかん:");
    if ((D_86606E20 >= 0xA) || (D_86606790 != 6)) {
        Font_PrintfAligned(0xE6, 0x78, 0, "%d", D_8660722C);
    }
    Font_PrintfAligned(0x5A, 0x82, 0, "ピカチュウスケール:");
    if ((D_86606E20 >= 0xA) || (D_86606790 != 7)) {
        Font_PrintfAligned(0xE6, 0x82, 0, "%0.2f", (f64) D_86606750);
    }
    Font_PrintfAligned(0x5A, 0x8C, 0, "ミスアニメーション:");
    if ((D_86606E20 >= 0xA) || (D_86606790 != 8)) {
        if (D_86606748 == 1) {
            Font_PrintfAligned(0xE6, 0x8C, 0, "ほかんあり");
        } else {
            Font_PrintfAligned(0xE6, 0x8C, 0, "ほかんなし");
        }
    }
    Font_PrintfAligned(0x5A, 0x96, 0, "いどうオブジェ:");
    if ((D_86606E20 >= 0xA) || (D_86606790 != 9)) {
        switch (D_86606738) {
        case 0:
            Font_PrintfAligned(0xE6, 0x96, 0, "なし");
            break;
        case 1:
            Font_PrintfAligned(0xE6, 0x96, 0, "カメラいち");
            break;
        case 2:
            Font_PrintfAligned(0xE6, 0x96, 0, "カメラちゅうしてん");
            break;
        }
    }
    func_86600E00();
    Font_DisableTwoCycleTexturing();
    Font_EndDraw();
}
/* mkdraft:func_86603108 end */

extern Gfx D_80094E38[];
extern Gfx D_80094F50[];
extern s32 D_86606E2C[];
extern s32 D_86606E3C[];
extern s32 D_86606E4C[][2];
extern s32 D_86606E6C[][2];
extern s32 D_86606E94[][2];
// PORT: Texture_DrawFlipped is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
// .bss block from 0x86607224, viewed as one record so the function shares its address.
#define F54REC(r, o) (*(s32 *)((u8 *)(r) + (o)))
void func_86603604(void) {
    extern f32 D_86606EB4;
    extern f32 D_86606EB8;
    extern f32 D_8660721C;
    extern f32 D_86607220;
    extern Frag54Bss7224 D_86607224;
    s32 i;
    s32 v;
    s32 ox;
    s32 alpha;
    s32 oy;
    f32 h;
    f32 inv0;
    f32 inv1;
    f32 scale;
    f32 scale2;
    f64 off;
    f32 jitter;
    f32 zero;
    f32 val;
    u8 *rec;
    u8 *tex;
    Gfx *g;
    Gfx *g2;
    Gfx *g3;
    s32 *p86606824 = &D_86606824;

    tex = (u8 *)&D_86606EB8;
    if (D_86606714 == 0) {
        v = (*p86606824);
        if ((v | 0) == 0x50) {
            D_8660721C = 0.00f;
            D_86607220 = 12.0f;
        }
        D_86607224.alpha = (0x50 - v) * 6;
        if (v >= 0x29) {
            alpha = 0x28;
            (*p86606824) = v - 1;
        } else {
            D_86607224.alpha = 0xFF;
            if (D_8660680C == 1) {
                v = (s32)((f32)v - D_86607220);
                (*p86606824) = v;
                if (v > 0) {
                    D_8660721C = D_8660721C + D_86606EB4;
                    if ((*(f32 *)tex) < D_86607220) {
                        D_86607220 = (f32)((f64)D_86607220 - (f64)(D_86607220 * (*(f32 *)tex)) / 1.5);
                    }
                } else {
                    (*p86606824) = 0;
                    ox = D_8660680C + v; ox = ox; // FAKE
                    v = 0;
                }
            }
            alpha = v;
        }
    } else {
        alpha = (*p86606824);
        if (alpha >= 0x29) {
            alpha = 0x28;
        }
    }
    scale2 = scale = (f32)((f64)alpha * 0.02 + 0.7);
    h = 1024.0f;
    off = (0.7 - (f64)scale) / 2; // FAKE
    off = (0.7 - (f64)scale) / 2; // FAKE
    for (i = 0; i < 4; i++) {
        if (*(u8 *)((u8 *)D_86607230 + 0x2180) != 4) {
            gSPDisplayList(D_800D0510++, D_80094E38); /* PORT: was a hand-built word storing a (u32) host pointer */
            g = D_800D0510++; g->words.w0 = (_SHIFTL(G_SETPRIMCOLOR, 24, 8) | _SHIFTL(0, 8, 8) | _SHIFTL(0, 0, 8)); g->words.w1 = (_SHIFTL(0xFF, 24, 8) | _SHIFTL(0xFF, 16, 8) | _SHIFTL(0xFF, 8, 8) | (D_86607224.alpha & 0xFF));
            g = D_800D0510++; g->words.w0 = _SHIFTL(G_SETCOMBINE, 24, 8) | _SHIFTL(0xFF97FF, 0, 24); g->words.w1 = (unsigned int)(0xFF2CFE7F);
            inv0 = 1024.0f / scale; \
            rec = D_8660A990 + i * 0x58; \
            tex = (u8 *)ResourceManager_GetTexture(0x1B2, D_866066C4[F54REC(rec, 0x34)]); \
            off = (0.7 - (f64)scale) / 2; \
            ox = (s32)(off * 36.0); \
            oy = (s32)(off * 28.0); \
            inv0 = 1024.0f / scale; \
            inv1 = h / scale2;
            v = (s32)((0.7 - (f64)(f32)((f64)alpha * 0.02 + 0.7)) / 2 * 36.0); oy = (s32)((0.7 - (f64)(f32)((f64)alpha * 0.02 + 0.7)) / 2 * 28.0); val = 1024.0f / scale2; // FAKE
            Texture_LoadBlock(tex);
            GfxRect_DrawTextured((s16)(D_86606E4C[i][0] + D_86606E94[i][0] * alpha + ox),
                                 (s16)(D_86606E4C[i][1] + D_86606E94[i][1] * alpha + oy),
                                 (s16)(s32)((*(u16 *)tex * scale2) + (((*(u16 *)tex * scale2) > 0.0f) ? 0.5f : -0.5f)), (s16)(s32)((*(u16 *)(tex + 2) * scale2) + (((*(u16 *)(tex + 2) * scale2) > 0.0f) ? 0.5f : -0.5f)), 0, 0,
                                 (s32)(inv1 + ((inv0 > 0.0f) ? 0.5f : -0.5f)),
                                 (s32)(inv1 + ((inv0 > 0.0f) ? 0.5f : -0.5f)), 0);
            gSPDisplayList(D_800D0510++, D_80094F50); /* PORT: was a hand-built word storing a (u32) host pointer */
            if (ox == 0) {} // FAKE
            if (alpha == 0) {} // FAKE
            func_87F0D600(&D_86607238, i, D_86606E4C[i][0] + D_86606E94[i][0] * alpha + ox,
                          D_86606E4C[i][1] + D_86606E94[i][1] * alpha + oy, scale, scale);
                          if (i == 0) {} // FAKE
            if (D_8660680C == 0) {} else {
                gSPDisplayList(D_800D0510++, D_80094E38); /* PORT: was a hand-built word storing a (u32) host pointer */
                tex = (u8 *)ResourceManager_GetTexture(0x19A, 0);
                Texture_Draw(D_86606E6C[i][0] + D_86606808, D_86606E6C[i][1], tex, 0, 0);
                GfxRect_DrawTextured((s16)(*(u16 *)tex + D_86606E6C[i][0] + D_86606808), (s16)D_86606E6C[i][1],
                                     (s16)(0x36 - D_86606808 * 2), *(s16 *)(tex + 2), (*(u16 *)tex - 1) << 5, 0,
                                     0, 0x400, 0);
                if (i == 0) {} // FAKE
                Texture_DrawFlipped(*(u16 *)tex + D_86606E6C[i][0] - D_86606808 + 0x36, D_86606E6C[i][1], tex, 0, 1, 0);
                if (D_86606808 >= 0) {
                    if (D_86606714 == 0) {
                        D_86606808--;
            if (ox == 0) {} // FAKE
                    }
                    v = *p86606824; v = v; // FAKE
                } else {
                    zero = 0;
                    jitter = zero;
                    if (F54REC(rec, 0x10) == 1) {
                        jitter = (f32)(Math_NextLcg() & 1);
                    }
                    if (D_86606714 == 0) {
                        D_86607224.scroll += 0x1000;
                        F54REC(rec, 0x54)++;
                    } else {
                        jitter = zero;
                    }
                    if ((D_8660678C != 1) && (F54REC(rec, 0x28) != 5)) {
                        F54REC(rec, 0x54) = 10;
                        jitter = zero;
                    }
                    if (F54REC(rec, 0x54) >= 0x15) {
                        F54REC(rec, 0x54) = 0;
                    }
                    val = F54REC(rec, 0xC); val /= D_8660673C;
                    if (F54REC(rec, 0x28) == 5) {
                        val = 61.0f;
                    }
                    if (val != zero) {
                        tex = (u8 *)ResourceManager_GetTexture(0x199, 0);
                        Texture_LoadBlock(tex);
                        inv0 = 256.0f / val;
                        GfxRect_DrawTextured((s16)(D_86606E6C[i][0] + 5), (s16)(D_86606E6C[i][1] + 3),
                                             (s16)(s32)(val + ((val > 0.0f) ? 0.5f : -0.5f)), *(s16 *)(tex + 2),
                                             0, 0, (s32)(inv0 + ((inv0 > 0.0f) ? 0.5f : -0.5f)), 0x400, 0);
                                             if (alpha == 0) {} // FAKE
                        tex = (u8 *)ResourceManager_GetTexture(0x199, 1);
                        Texture_LoadBlock(tex);
                        g2 = D_800D0510++; g2->words.w0 = (_SHIFTL(G_SETPRIMCOLOR, 24, 8) | _SHIFTL(0, 8, 8) | _SHIFTL(0, 0, 8)); g2->words.w1 = (_SHIFTL(0xFF, 24, 8) | _SHIFTL(0xFF, 16, 8) | _SHIFTL(0xFF, 8, 8) | _SHIFTL(((10 - F54REC(rec, 0x54)) < 0 ? -(10 - F54REC(rec, 0x54)) : (10 - F54REC(rec, 0x54))) * 20, 0, 8));
                        g3 = D_800D0510++; g3->words.w0 = _SHIFTL(G_SETCOMBINE, 24, 8) | _SHIFTL(0xFFFFFF, 0, 24); g3->words.w1 = (unsigned int)(0xFFFCF67B);
                        inv1 = jitter * 0 + val;
                        GfxRect_DrawTextured((s16)(D_86606E6C[i][0] + 5), (s16)(D_86606E6C[i][1] + 3),
                                             (s16)(s32)(inv1 + ((inv1 > 0.0f) ? 0.5f : -0.5f)), *(s16 *)(tex + 2),
                                             0, 0, (s32)(inv0 + ((inv0 > 0.0f) ? 0.5f : -0.5f)), 0x400, 0);
                    }
                }
                gSPDisplayList(D_800D0510++, D_80094F50); /* PORT: was a hand-built word storing a (u32) host pointer */
            }
        }
    }
    Font_ResetDrawState();
    Font_SetActive(1, 0);
    Font_EnableTwoCycleTexturing();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_SetPrimColor(0, 0, 0xFF, 0xFF);
    Font_SetActive(4, 0);
    if (D_86606730 != 0) {
        Font_SetActive(1, 0);
        Font_SetPrimColor(0xFF, 0, 0, 0xFF);
        for (i = 0; i < 4; i++) {
            Font_PrintfAligned(D_86606E2C[i] + 0x19, D_86606E3C[i] - 0x19, 1, "%d", F54REC(D_8660A990 + i * 0x58, 0x18));
        }
    }
    Font_DisableTwoCycleTexturing();
    Font_EndDraw();
}
#undef F54REC


extern void func_87F01D44();

void func_86604084(void) {
    if (func_87F00930() == 1) {
        func_87F01D44();
    }
}

extern void BgStage_DrawFrame(void);
extern s32 D_86606714;
// PORT: Geo_RenderRootNode is declared in 39C70.h
extern void func_87F0CB68(void);
extern void func_87F022F0(void);
extern void func_87F0CB24(void);
extern void BgStage_AdvanceFrame(void);
extern s32 D_86606728;
extern Gfx * D_800D0510;
void func_866040B8(void) {
    BgStage_DrawFrame();
    GfxImage_FillCurrent(&D_800D0510, 1);
    if (D_86606714 == 0) {
        GeoRender_AdvanceFrameCounter();
    }
    Geo_RenderRootNode(D_866073DC);
    if (*(u8 *)((u8 *)D_86607230 + 0x2180) != 4) {
        func_87F0CB68();
    }
    switch (*(s32 *)(&D_86606788 + 4)) {
    case 2:
    case 13:
        if (*(s32 *)(&D_86606788 + 0x78) == 1) {
            func_87F07FE8(&D_86607320);
        } else {
            func_86603604();
        }
        if (*(s32 *)(&D_86606788 + 0x78) == 2) {
            func_86603604();
            func_87F022F0();
        }
        if (*(s32 *)(&D_86606788 + 0x78) == 3) {
            if (*(s32 *)(&D_86606788 + 0x84) == 1) {
                func_86603604();
            }
            func_86604084();
        }
        break;
    case 0:
    case 4:
    case 11:
        if (*(u8 *)((u8 *)D_86607230 + 0x2180) != 4) {
            func_87F07FE8(&D_86607320);
        }
        break;
    case 9:
        func_86603604();
        func_86603108();
        break;
    case 1:
        *(s32 *)(&D_86606788 + 0x84) = 1;
    case 5:
    case 10:
        func_86603604();
        func_86604084();
        break;
    case 8:
        func_86603604();
        if (D_866067FC == D_86606728 + 0x50) {
            func_87F0CB24();
            if (*(u8 *)((u8 *)D_86607230 + 0x2180) == 4) {
                func_87F0C930(&D_86607310);
            } else {
                Fragment64_StartPlayerPanel(&D_86607358, (u8 *)D_86607230, 5, D_86607288[0], D_86607288[1], D_86607288[2], D_86607288[3]);
            }
        }
        if ((1 - D_8660682C) * D_86606728 + 0x50 < D_866067FC) {
            func_87F0A5BC(&D_86607358);
        }
        break;
    case 7:
        func_86603604();
        func_87F022F0();
        break;
    }
    if (*(u8 *)((u8 *)D_86607230 + 0x2180) == 4) {
        func_87F0C88C(&D_86607310);
    }
    Geo_RenderRootNode(D_866073E0);
    BgStage_AdvanceFrame();
}

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void StageContext_SetClearColor(s32);
extern s32 StageFade_StartFromTransparent(s32);
extern s32 ModelAnim_SetAnimation(void *, s32);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
void func_86604370(void) {
    s32 j;
    s32 i;
    for (i = 0; i < 4; i++) {
        S1_unk_D_86002F58_004_000 *anim = &D_866079B0[i];
        Model_InitDisplayObject((u8 *)anim, 0, -1, D_866073E8[i]);
        ModelAnim_SetAnimation(anim, 5);
        ModelAnim_SetFrame((u8 *)anim, (s16)(guRandom() % 25));
        ModelAnim_SetSpeed((u8 *)anim, 0x10000);
        ModelAnim_SetEventFrame((u8 *)anim, 0);
        ModelAnim_SetEventTrack(anim, 0);
        ModelRenderer_ClearDisplayObject(&D_86609E40[i]);
        ModelRenderer_ClearDisplayObject(&D_86607410[i]);
        ModelRenderer_ClearDisplayObject(&D_8660A3E0[i]);
        for (j = 0; j < 4; j++) {
            ModelAnim_ResumeEventTrack((u8 *)&D_86608220[i][j]);
        }
    }
    *(s32 *)(&D_86606788 + 0x78) = 2;
    *(s32 *)(&D_86606788 + 4) = 13;
    StageContext_SetClearColor(1);
    StageFade_StartFromTransparent(10);
    func_86600EEC();
}

extern u8 StageContext_GetFadeMode(void);
extern s32 D_8660672C;
extern f32 D_86606884[];
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
extern void func_866016D0(s32);
extern void StageFade_StartFromOpaque(s32);
void func_87F00688(void);


void func_866044F0(void) {
    s32 i;
    u8 *p;
    u8 *q;
    u8 *e;
    S1_unk_D_86002F58_004_000 *anim;
    S1_unk_D_86002F58_004_000 *obj;

    if (StageContext_GetFadeMode() == 1) {
        p = &D_86606788, q = (u8 *)(D_86606884 + D_8660672C * 6), e = (u8 *)&D_866067A0;
        do {
            *(f32 *)(p + 0x1C) = *(f32 *)q;
            p += 4;
            q += 4;
        } while (p < e);

        for (i = 0; i < 4; i++) {
            anim = &D_866079B0[i];
            obj = &D_86607410[i];
            ModelRenderer_ClearDisplayObject(anim);
            Model_InitDisplayObject((u8 *)obj, 0, -1, D_866073E8[i]);
            ModelAnim_SetEventFrame((u8 *)obj, 0);
            ModelAnim_SetEventTrack(obj, 0);
            ModelAnim_SetAnimation(obj, 0);
            ModelAnim_SetFrame((u8 *)obj, (s16)(guRandom() % 25));
            *(s32 *)(D_8660A990 + i * 0x58 + 0x28) = 0;
        }

        StageFade_StartFromOpaque(20);
        func_87F00688();
        D_8660678C = 10;
        return;
    }
    for (i = 0; i < 4; i++) {
        switch (*(s32 *)(D_8660A990 + i * 0x58 + 0x28)) {
        case 0:
            anim = &D_866079B0[i];
            if ((anim->unk_040.unk_08 >> 16) >= 4) {
                switch (i) {
                case 0:
                    *(s32 *)(D_8660A990 + i * 0x58 + 0x28) = 4;
                    ModelAnim_SetEventTrack(anim, 2);
                    ModelAnim_SetAnimation(anim, 2);
                    break;
                case 1:
                    *(s32 *)(D_8660A990 + i * 0x58 + 0x28) = 1;
                    ModelAnim_SetEventTrack(anim, 3);
                    ModelAnim_SetAnimation(anim, 3);
                    break;
                case 2:
                    *(s32 *)(D_8660A990 + i * 0x58 + 0x28) = 2;
                    ModelAnim_SetEventTrack(anim, 4);
                    ModelAnim_SetAnimation(anim, 4);
                    break;
                case 3:
                    *(s32 *)(D_8660A990 + i * 0x58 + 0x28) = 3;
                    ModelAnim_SetEventTrack(anim, 1);
                    ModelAnim_SetAnimation(anim, 1);
                    break;
                }
                ModelAnim_SetEventFrame((u8 *)anim, 0);
                ModelAnim_SetFrame((u8 *)anim, 0);
                ModelAnim_SetSpeed((u8 *)anim, 0x20000);
                Audio_PlayObjectSound((u16)(i + 0x2F04), (u8)i);
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            anim = &D_866079B0[i];
            Audio_PlayObjectSound((u16)(i << 8 | 0x200B), (u8)i);
            if ((anim->unk_040.unk_08 >> 16) >= 12) {
                ModelAnim_SetFrame((u8 *)anim, 0xB);
                ModelAnim_SetEventFrame((u8 *)anim, 0xB);
                func_866016D0(i);
            }
            break;
        }
    }
}

extern void StageContext_SetClearColor(s32);
extern s32 StageFade_StartFromTransparent(s32);
extern void Audio_FadeOutMusic(s32);
extern void Audio_PlayDefaultSound(s32);
void func_8660484C(void) {
    u8 state = func_87F08208(&D_86607320);
    switch (state ? state : state) {
    case 1:
        StageContext_SetClearColor(0xFFFF);
        StageFade_StartFromTransparent(0x14);
        *(s32 *)(&D_86606788 + 4) = 0xB;
        Audio_FadeOutMusic(0x28);
        Audio_PlayDefaultSound(0xCF0B);
        break;
    case 2:
        *(s32 *)(&D_86606788 + 4) = 2;
        *(s32 *)(&D_86606788 + 0x78) = 1;
        *(s32 *)(&D_86606788 + 0x8C) = 0;
        StageContext_SetClearColor(0xFFFF);
        StageFade_StartFromTransparent(0xA);
        Audio_PlayCue(3);
        break;
    }
}

extern void StageFade_StartFromOpaque(s32);
void func_87F00688(void);
u8 StageContext_GetFadeMode(void);
void func_866048EC(void) {
    if ((*(u8 *)((u8 *)(D_86607230) + (0x2180))) == 4) {
        StageFade_StartFromOpaque(0x14);
        func_87F00688();
        D_8660678C = 0xA;
        return;
    }
    if (StageContext_GetFadeMode() == 0) {
        D_8660678C = 4;
    }
}

extern s32 D_86606714;
extern void Audio_PlayDefaultSound(s32);
extern void Audio_PlayMusic(s32);
extern void func_87F0CA30(void);
s32 func_86604954(void) {
    if (D_86606714 == 1) {
        return 0;
    }
    if (func_87F006AC() == 1) {
        Audio_PlayDefaultSound(0x2F00);
    }
    if (func_87F006AC() == 2) {
        D_8660678C = 0xC;
        Audio_PlayDefaultSound(0x2F01);
        Audio_PlayMusic(0x15);
        func_87F0CA30();
    }
}

extern void Audio_PlayDefaultSound(s32);
extern void func_86601188(s32, s32);
#define S54(o) (*(s32 *)((u8 *)&D_86606788 + (o)))
#define R54(rec, o) (*(s32 *)((u8 *)(rec) + (o)))
#define M54(i) (&D_86607410[i])

// This file's .data from D_86606710 up to func_866049D4's statics
// (0x86606710 .. 0x86606EBF).
// PORT: D_80126420 is declared in geo.h
extern u8 D_1000000[];
s32 D_86606710 = 0x0;
s32 D_86606714 = 0x0;
f32 D_86606718 = 6.0f;
s32 D_8660671C = 0x3;
s32 D_86606720 = 0x50;
s32 D_86606724 = 0x1E;
s32 D_86606728 = 0x32;
s32 D_8660672C = 0x1;
s32 D_86606730 = 0x0;
s32 D_86606734 = 0x0;
s32 D_86606738 = 0x0;
f32 D_8660673C = 2.0f;
s32 D_86606740 = 0x4;
s32 D_86606744 = 0x1;
s32 D_86606748 = 0x0;
s32 D_8660674C = -0x64;
f32 D_86606750 = 0.600000024f;
u32 D_86606754[13] = { 0x17000000, 0x00000000, 0x00000000, 0x00000000, PORT_N64_DATA(0x86606520) /* D_86606520 */, 0x05000000, 0x22090000, 0x00000000, 0x08000000, PORT_N64_FUNC(0x86600160) /* func_86600160 */, 0x00000000, 0x06000000, 0x01000000 };
// PORT: the fragment's state block 0x86606788..0x86606830 as one object: the decomp defined each word as its own
// global but reads it by N64 offset from D_86606788 (S54, G54, ...), which only works on the host when they are adjacent.
Pichu54Game gPichu54Game = {
    .unk_08 = 1,
    .unk_18 = 5,
    .eye = { 0.0f },
    .view = { 50.0f, 2210.0f, 0.0f, 50.0f },
    .unk_78 = { 0, 0x1B },
    .unk_84 = 2,
    .unk_9C = 0x50,
};
f32 D_86606830[21] = { 750.0f, 300.0f, 900.0f, 60.0f, 60.0f, 50.0f, 2.0f, 0.0f, 50.0f, 2210.0f, 0.0f, 50.0f, 0.0f, 2.0f, 0.0f, 50.0f, 2210.0f, 0.0f, 50.0f, 0.0f, 2.0f };
f32 D_86606884[18] = { 0.0f, 50.0f, 2210.0f, 0.0f, 50.0f, 0.0f, 750.0f, 300.0f, 900.0f, 60.0f, 60.0f, 50.0f, 0.0f, 50.0f, 500.0f, 0.0f, 50.0f, 0.0f }; // PORT: big-endian float bytes in the decomp
f32 D_866068CC[32] = { -325.0f, 450.0f, -325.0f, 50.0f, -50.0f, 250.0f, -600.0f, 250.0f, 325.0f, 450.0f, 325.0f, 50.0f, 600.0f, 250.0f, 50.0f, 250.0f, -325.0f, -50.0f, -325.0f, -450.0f, -50.0f, -250.0f, -600.0f, -250.0f, 325.0f, -50.0f, 325.0f, -450.0f, 600.0f, -250.0f, 50.0f, -250.0f }; // PORT: big-endian float bytes in the decomp
s32 D_8660694C[24][4] = { 0x1, 0x2, 0x3, 0x4, 0x1, 0x2, 0x4, 0x3, 0x1, 0x3, 0x2, 0x4, 0x1, 0x3, 0x4, 0x2, 0x1, 0x4, 0x2, 0x3, 0x1, 0x4, 0x3, 0x2, 0x2, 0x1, 0x3, 0x4, 0x2, 0x1, 0x4, 0x3, 0x2, 0x3, 0x1, 0x4, 0x2, 0x3, 0x4, 0x1, 0x2, 0x4, 0x1, 0x3, 0x2, 0x4, 0x3, 0x1, 0x3, 0x1, 0x2, 0x4, 0x3, 0x1, 0x4, 0x2, 0x3, 0x2, 0x1, 0x4, 0x3, 0x2, 0x4, 0x1, 0x3, 0x4, 0x1, 0x2, 0x3, 0x4, 0x2, 0x1, 0x4, 0x1, 0x2, 0x3, 0x4, 0x1, 0x3, 0x2, 0x4, 0x2, 0x1, 0x3, 0x4, 0x2, 0x3, 0x1, 0x4, 0x3, 0x1, 0x2, 0x4, 0x3, 0x2, 0x1 };
s32 D_86606ACC[4] = { 0x0, 0x0, 0x0, 0x0 };
// PORT: one table (the decomp had the first word as D_86606ADC and the rest as unused padding, which clang dropped):
// how much later the first lamp's successor is announced, by COM level (S54(0x94), 1..4)
s32 D_86606ADC[8] = { 0x1, 0xC, 0xF, 0x14, 0x19, 0x0, 0x0, 0x64 };
s32 D_86606AFC[8] = { 20, 231, 20, 80, 174, 159, -125, 150 }; // PORT: big-endian words in the decomp
s32 D_86606B1C = 0x5;
s32 D_86606B20[8] = { 0x0, 0xDC, 0x0, -0x14, 0x82, 0x82, -0x82, 0x82 };
s32 D_86606B40[4][2] = { { -0x14, 0x14 }, { 0x0, 0x3C }, { 0x5, -0xA }, { 0x19, 0x14 } };
s32 D_86606B60 = 0x0;
// PORT: the reads past the end of these three tables hit the next one on the N64; the words they reach are repeated here
s32 D_86606B64[8] = { -0x154, 0xCC, 0x195, 0xCC, -0x154, -0x155, 0x195, -0x155 }; // [7] is D_86606B80[0][0]
s32 D_86606B80[5][4] = { { -0x155, -0x118, -0x118, -0x8C }, { -0x1A4, 0x140, 0x140, 0x1C2 }, { 0xAA, -0x118, -0x118, -0x8C }, { -0x1A4, 0x140, 0x140, 0x1C2 }, { 0xAA } }; // [3][4] is D_86606BC0[0][0]
s32 D_86606BC0[5][4] = { { 0xAA, 0x112, 0x86, 0xCC }, { 0xCC, 0x112, 0x86, 0xCC }, { 0xCC, -0xBA, -0x146, -0x100 }, { -0x100, -0xBA, -0x146, -0x100 }, { -0x100 } }; // [3][4] is 0x86606C00
u32 D_86606C08[71] = { 0x0C00FFFF, 0x05000000, 0x0B00001E, 0x00000000, 0x014000F0, 0x0000000F, 0x00000000, 0x000003E8, 0x08000000, PORT_N64_FUNC(0x8660265C) /* func_8660265C */, 0x00000000, 0x05000000, 0x0D000000, 0x05000000, 0x14000000, 0x002D0019, 0xFFFFFF28, 0x08000000, PORT_N64_FUNC(0x866026B8) /* func_866026B8 */, 0x00000000, 0x14000000, 0x002D0019, 0x80808028, 0x08000000, PORT_N64_FUNC(0x86602720) /* func_86602720 */, 0x00000000, 0x16646464, 0x05000000, 0x1F00FFFF, 0x00000000, 0x00000000, 0xFFFF0000, 0x00640064, 0x00640000, 0x06000000, 0x0F000001, 0x05000000, 0x0A000000, PORT_N64_DATA(0x866071A0) /* D_866071A0 */, 0x06000000, 0x0F000000, 0x05000000, 0x0A000000, PORT_N64_DATA(0x866071B8) /* D_866071B8 */, 0x06000000, 0x0F000003, 0x05000000, 0x0A000000, PORT_N64_DATA(0x80126420) /* D_80126420 */, 0x06000000, 0x0F000000, 0x05000000, 0x0A000000, PORT_N64_DATA(0x866071D0) /* D_866071D0 */, 0x06000000, 0x0F000000, 0x05000000, 0x03000000, PORT_N64_DATA(0x87F0F620) /* D_87F0F620 */, 0x06000000, 0x0F000001, 0x05000000, 0x0A000000, PORT_N64_DATA(0x866071E8) /* D_866071E8 */, 0x06000000, 0x06000000, 0x06000000, 0x03000000, PORT_N64_DATA(0x87F0F530) /* D_87F0F530 */, 0x06000000, 0x01000000 };
u32 D_86606D24[44] = { 0x0C00FFFF, 0x05000000, 0x0B00001E, 0x00000000, 0x014000F0, 0x0000000F, 0x00000000, 0x000003E8, 0x08000000, PORT_N64_FUNC(0x8660265C) /* func_8660265C */, 0x00000000, 0x05000000, 0x0D000000, 0x05000000, 0x14000000, 0x002D0019, 0xFFFFFF28, 0x08000000, PORT_N64_FUNC(0x866026B8) /* func_866026B8 */, 0x00000000, 0x14000000, 0x002D0019, 0x80808028, 0x08000000, PORT_N64_FUNC(0x86602720) /* func_86602720 */, 0x00000000, 0x16646464, 0x05000000, 0x1F00FFFF, 0x00000000, 0x00000000, 0xFFFF0000, 0x00640064, 0x00640000, 0x06000000, 0x0F000000, 0x05000000, 0x0A000000, PORT_N64_DATA(0x86607200) /* D_86607200 */, 0x06000000, 0x06000000, 0x06000000, 0x06000000, 0x01000000 };
s32 D_86606DD4[8] = { -0x159, 0x64, 0x159, 0x64, -0x159, -0x186, 0x159, -0x186 };
s32 D_86606DF4[8] = { -0x1FE, 0x226, 0x1FE, 0x226, -0x1FE, 0x46, 0x1FE, 0x46 };
s16 D_86606E14[6] = { 7168, 27648, 7168, 27648, 0, 0 };
s32 D_86606E20 = 0x0;
static s32 sPad_86606E24[2] = { 0x0, 0x0 };
s32 D_86606E2C[4] = { 0x5C, 0xE7, 0x5C, 0xE7 };
s32 D_86606E3C[4] = { 0x73, 0x73, 0xDA, 0xDA };
s32 D_86606E4C[4][2] = { { 0x29, 0x27 }, { 0xFF, 0x27 }, { 0x29, 0x8F }, { 0xFF, 0x8F } };
s32 D_86606E6C[5][2] = { { 0x28, 0x13 }, { 0xD2, 0x13 }, { 0x28, 0x7B }, { 0xD2, 0x7B }, { 0x2, 0x28 } };
s32 D_86606E94[4][2] = { { 0x1, 0x1 }, { -0x1, 0x1 }, { 0x1, 0x1 }, { -0x1, 0x1 } };
f32 D_86606EB4 = 0.449999988f;
f32 D_86606EB8 = 0.5f;
static f32 sPad_86606EBC = 0.0f;

void func_866049D4(void) {
    s32 i;
    s32 j;
    s32 r;
    S1_unk_D_86002F58_004_000 *m;
    S1_unk_D_86002F58_004_000 *q;
    u8 *rec;
    s32 v;
    s32 x1, x2, x3;
    static s32 D_86606EC0 = -0x55;
    static s32 D_86606EC4 = 0x8C;
    static s16 D_86606EC8 = -0x100;
    static f32 D_86606ECC = 0.33f;

    i = 0;
    do {
        m = M54(i);
        if ((ModelAnim_IsFinished(m) == 1) && (S54(0x74) < D_86606728)) {
            ModelAnim_SetEventFrame((u8 *)m, 0);
            ModelAnim_SetAnimation(m, 0);
            ModelAnim_SetEventTrack(m, 0);
            ModelAnim_SetFrame((u8 *)m, 0);
        }
        if ((R54(D_8660A990 + i * 0x58, 0x28) == 6) || (R54(D_8660A990 + i * 0x58, 0x28) == 8)) {
            if (((&D_8660A3E0[i])->materialAlpha + 10) < 0xFF) {
                (&D_8660A3E0[i])->materialAlpha = (&D_8660A3E0[i])->materialAlpha + 10;
            } else {
                (&D_8660A3E0[i])->materialAlpha = 0xFF;
            }
            ((&D_8660A3E0[i]))->unk_024.z = (M54(i))->anchors[0].position.z;
            ((&D_8660A3E0[i]))->unk_024.x = (M54(i))->anchors[0].position.x + (f32)D_86606EC0;
            ((&D_8660A3E0[i]))->unk_024.y = (M54(i))->anchors[0].position.y + (f32)D_86606EC4;
            ((&D_8660A3E0[i]))->unk_030.x = D_86606ECC;
            ((&D_8660A3E0[i]))->unk_030.y = D_86606ECC;
            ((&D_8660A3E0[i]))->unk_030.z = D_86606ECC;
            ((&D_8660A3E0[i]))->unk_01E.x = D_86606EC8;
            if (i >= 2) {
                ((&D_8660A3E0[i]))->unk_01E.x = D_86606EC8 + 0x200;
            }
        }
        i++;
    } while (i < 4);
    if (S54(0xA4) == 0) {
        if (S54(0x74) == D_86606728) {
            Audio_PlayDefaultSound(0x2F0C);
            Audio_PlayDefaultSound(0x2F0D);
        }
        x1 = S54(0x74);
        if (x1 == D_86606728 + 0x14) {
            Audio_PlayDefaultSound(0x2F0E);
        }
        x2 = S54(0x74);
        if (x2 == D_86606728 + 0x28) {
            Audio_PlayDefaultSound(0x2F0F);
        }
        x3 = S54(0x74);
        if (x3 == D_86606728 + 0x3C) {
            Audio_PlayDefaultSound(0x2F10);
        }
    }
    S54(0x74)++;
    if (S54(0x74) == 10) {
        i = 0;
        do {
            for (j = 0; j < 4; j++) {
                ModelAnim_SetFrame((u8 *)&D_86608220[i][j], 0);
                ModelAnim_SetSpeed((u8 *)&D_86608220[i][j], 0);
                D_86608220[i][j].unk_054.unk_08 = 6;
                func_8003EF60((u8 *)&D_86608220[i][j]);
            }
            i++;
        } while (i != 4);
    }
    rec = D_8660A990;
    for (i = 0; i < 4; i++, rec += 0x58) {
        v = R54(rec, 0x28);
        switch (v) {
        case 5:
                if (!(S54(0x74) < (1 - S54(0xA4)) * D_86606728 + 0x50)) {
                    if (R54(rec, 0x2C) != 0) {
                        m = M54(i);
                        ModelAnim_SetAnimation(m, 5);
                        ModelAnim_SetEventFrame((u8 *)m, 0);
                        ModelAnim_SetEventTrack(m, 5);
                        ModelAnim_SetEventFrame((u8 *)m, 0);
                        if (R54(rec, 0x50) == 0x6B) {
                            Audio_PlayObjectSound(0x2F11, (u8)i);
                        }
                        R54(rec, 0x2C) = 0;
                    }
                }
            break;
        case 7:
                func_86601188(i, 1);
                if (!(S54(0x74) < D_86606728)) {
                    if (R54(rec, 0x2C) == 0) {
                        if (!(S54(0x74) > D_86606728 + 0x50)) {
                            m = M54(i);
                            if (!(S54(0x74) & 1)) {
                                ModelAnim_SetFrame((u8 *)m, 0);
                                m->unk_054.unk_08 = -1;
                            } else {
                                ModelAnim_SetFrame((u8 *)m, 1);
                                m->unk_054.unk_08 = 0;
                            }
                            if (((x1 = S54(0x74)) == D_86606728 + 0x14) || ((x2 = S54(0x74)) == D_86606728 + 0x28) ||
                                ((x3 = S54(0x74)) == D_86606728 + 0x3C)) {
                                R54(rec, 0x2C) = 1;
                            }
                        } else {
                            R54(rec, 0x28) = 6;
                            R54(rec, 0x2C) = 1;
                        }
                    } else {
                        m = M54(i);
                        q = (&D_86609E40[i]);
                        if (S54(0x74) < D_86606728 + 0x14) {
                            if ((i == 0) || (i == 3)) {
                                Audio_PlayObjectSound(0x2F09, (u8)i);
                            } else {
                                Audio_PlayObjectSound(0x2F0A, (u8)i);
                            }
                        }
                        R54(rec, 0x2C) = 0;
                        ModelAnim_SetSpeed((u8 *)m, 0);
                        R54(rec, 0x30)++;
                        if (R54(rec, 0x30) > 8) {
                            R54(rec, 0x30) = 6;
                        }
                        ModelAnim_SetAnimation(m, R54(rec, 0x30));
                        ModelAnim_SetEventTrack(m, R54(rec, 0x30));
                        Model_InitDisplayObject((u8 *)q, 0, -1, D_86607404);
                    }
                }
            break;
        case 6:
                m = M54(i);
                if (R54(rec, 0x2C) == 0) {
                    if ((m->unk_040.unk_08 >> 16) == 0x2B) {
                        r = Math_NextLcg() % 24;
                        ModelAnim_SetAnimation(m, 0xB);
                        ModelAnim_SetEventFrame((u8 *)m, (s16)r);
                        ModelAnim_SetFrame((u8 *)m, (s16)r);
                        ModelAnim_SetEventTrack(m, 0xB);
                        R54(rec, 0x28) = 8;
                    }
                } else {
                    q = (&D_86609E40[i]);
                    ModelAnim_SetAnimation(m, 9);
                    ModelAnim_SetEventFrame((u8 *)m, 0);
                    ModelAnim_SetEventTrack(m, 9);
                    ModelRenderer_ClearDisplayObject(q);
                    R54(rec, 0x2C) = 0;
                    Model_InitDisplayObject((u8 *)(&D_8660A3E0[i]), 0, -1, D_86607408);
                    ModelAnim_SetAnimation((&D_8660A3E0[i]), 0);
                    (&D_8660A3E0[i])->materialAlpha = 0;
                    break;
                }
            break;
        case 8:
                m = M54(i);
                if ((m->unk_040.unk_08 >> 16) == 0x18) {
                    r = Math_NextLcg() % 19;
                    ModelAnim_SetEventFrame((u8 *)m, (s16)r);
                    ModelAnim_SetFrame((u8 *)m, (s16)r);
                }
            break;
        }
    }
    S54(0)++;
}


extern s32 D_86606738;
extern s32 D_86606720;
extern s32 D_86606724;
extern f32 D_86606750;
extern s32 D_86606748;
extern s32 D_866066F0;
extern s32 D_86606728;
void func_86605098(void) {
    if (D_86606738 == 0) {
        if (D_80087200->buttonsPressed & 0x400) {
            *(s32 *)(&D_86606788 + 8) += 1;
            if (*(s32 *)(&D_86606788 + 8) > 10) {
                *(s32 *)(&D_86606788 + 8) = 10;
            }
            if (*(s32 *)(&D_86606788 + 8) == 9 && (D_80087200->buttonsHeld & 0x8000)) {
                D_86606738 = 1;
            }
        } else if (D_80087200->buttonsPressed & 0x800) {
            *(s32 *)(&D_86606788 + 8) -= 1;
            if (*(s32 *)(&D_86606788 + 8) < 1) {
                *(s32 *)(&D_86606788 + 8) = 1;
            }
        } else if ((D_80087200->buttonsPressed & 0x100) || (D_80087200->buttonsHeld & 1)) {
            switch (*(s32 *)(&D_86606788 + 8)) {
            case 1:
                D_86606720++;
                break;
            case 2:
                D_866066F0++;
                if (D_866066F0 > 2) {
                    D_866066F0 = 2;
                }
                break;
            case 3:
                D_866066EC = 1 - D_866066EC;
                break;
            case 4:
                D_86606724++;
                if (D_86606724 > D_8660722C) {
                    D_86606724 = D_8660722C;
                }
                break;
            case 5:
                D_86606728++;
                break;
            case 6:
                D_8660722C += 10;
                break;
            case 7:
                D_86606750 += 0.01;
                break;
            case 8:
                D_86606748 = 0;
                break;
            }
        } else if ((D_80087200->buttonsPressed & 0x200) || (D_80087200->buttonsHeld & 2)) {
            switch (*(s32 *)(&D_86606788 + 8)) {
            case 1:
                D_86606720--;
                if (D_86606720 < 5) {
                    D_86606720 = 5;
                }
                break;
            case 2:
                D_866066F0--;
                if (D_866066F0 < 0) {
                    D_866066F0 = 0;
                }
                break;
            case 3:
                D_866066EC = 1 - D_866066EC;
                break;
            case 4:
                D_86606724--;
                if (D_86606724 < 0) {
                    D_86606724 = 0;
                }
                break;
            case 5:
                D_86606728--;
                if (D_86606728 < 0) {
                    D_86606728 = 0;
                }
                break;
            case 6:
                D_8660722C -= 10;
                if (D_8660722C < 40) {
                    D_8660722C = 40;
                }
                break;
            case 7:
                D_86606750 -= 0.01;
                if (D_86606750 <= 0.1) {
                    D_86606750 = 0.1f;
                }
                break;
            case 8:
                D_86606748 = 1;
                break;
            }
        }
    } else if (*(s32 *)(&D_86606788 + 8) == 9 && D_86606738 > 0) {
        if (D_80087200->buttonsPressed & 0x8000) {
            D_86606738++;
            if (D_86606738 >= 3) {
                D_86606738 = 0;
            }
        }
        if (D_80087200->buttonsHeld & 0x800) {
            if (D_86606738 == 1) {
                *(f32 *)(&D_86606788 + 0x20) += 10.0f;
            } else {
                *(f32 *)(&D_86606788 + 0x2C) += 10.0f;
            }
        } else if (D_80087200->buttonsHeld & 0x400) {
            if (D_86606738 == 1) {
                *(f32 *)(&D_86606788 + 0x20) -= 10.0f;
            } else {
                *(f32 *)(&D_86606788 + 0x2C) -= 10.0f;
            }
        } else if (D_80087200->buttonsHeld & 0x100) {
            if (D_86606738 == 1) {
                *(f32 *)(&D_86606788 + 0x1C) += 10.0f;
            } else {
                *(f32 *)(&D_86606788 + 0x28) += 10.0f;
            }
        } else if (D_80087200->buttonsHeld & 0x200) {
            if (D_86606738 == 1) {
                *(f32 *)(&D_86606788 + 0x1C) -= 10.0f;
            } else {
                *(f32 *)(&D_86606788 + 0x28) -= 10.0f;
            }
        } else if (D_80087200->buttonsHeld & 8) {
            if (D_86606738 == 1) {
                *(f32 *)(&D_86606788 + 0x24) += 50.0f;
            } else {
                *(f32 *)(&D_86606788 + 0x30) += 50.0f;
            }
        } else if (D_80087200->buttonsHeld & 4) {
            if (D_86606738 == 1) {
                *(f32 *)(&D_86606788 + 0x24) -= 50.0f;
            } else {
                *(f32 *)(&D_86606788 + 0x30) -= 50.0f;
            }
        }
    }
}

void func_866055C8(void) {
    s32 value;
    D_8660A980[0] = D_8660679C / 1800;
    value = D_8660679C - D_8660A980[0] * 1800;
    D_8660A980[1] = value / 30;
    value -= D_8660A980[1] * 30;
    D_8660A980[2] = Math_NextLcg() % 3 + value * 100 / 30;
}

extern s32 D_86606714;
extern s32 D_86606720;
extern s32 D_86606724;
extern s32 D_86606744;
extern s32 D_8660674C;
extern void func_87F0CA58(void);
extern void Audio_PlayDefaultSound(s32);
extern void func_86600CC4(void);
s32 func_866056B8(void) {
    s32 i;
    s32 j;
    s32 *flag;
    s32 count;

    count = 0;
    if (D_86606714 == 1) {
        return 0;
    }
    *(s32 *)(&D_86606788 + 0x14) += 1;
    *(s32 *)(&D_86606788 + 0x0) += 1;
    for (i = 0; i < 4; i++) {
        flag = &D_86607288[i];
        *flag = 0;
        if (*(s32 *)(D_8660A990 + i * 0x58 + 0xC) >= D_86606720) {
            count++;
            func_866055C8();
            func_87F0CA58();
            ((&D_866098A0[i]))->unk_030.y = 0.0f;
            ((&D_866098A0[i]))->unk_030.x = 0.0f;
            *(s32 *)(&D_86606788 + 0x74) = 0;
            *(s32 *)(&D_86606788 + 0x4) = 8;
            *flag = 1;
            *(s32 *)(D_8660A990 + i * 0x58 + 0x2C) = 1;
            *(s32 *)(D_8660A990 + i * 0x58 + 0x28) = 5;
            for (j = 0; j < 4; j++) {
                *(s32 *)(D_8660A990 + j * 0x58 + 0x54) = 0;
                if (*(s32 *)(D_8660A990 + j * 0x58 + 0x28) != 5) {
                    *(s32 *)(D_8660A990 + j * 0x58 + 0x30) = 8;
                    if (D_86606720 < *(s32 *)(D_8660A990 + j * 0x58 + 0xC) + 10) {
                        *(s32 *)(D_8660A990 + j * 0x58 + 0x30) = 6;
                    } else if (D_86606720 < *(s32 *)(D_8660A990 + j * 0x58 + 0xC) + 40) {
                        *(s32 *)(D_8660A990 + j * 0x58 + 0x30) = 7;
                    }
                    *(s32 *)(D_8660A990 + j * 0x58 + 0x30) = 6;
                    *(s32 *)(D_8660A990 + j * 0x58 + 0x28) = 7;
                    *(s32 *)(D_8660A990 + j * 0x58 + 0x2C) = 1;
                    ((&D_866098A0[j]))->unk_030.y = 0.0f;
                    ((&D_866098A0[j]))->unk_030.x = 0.0f;
                }
            }
        }
        if (count) {}
        if (count == 4) {
            *(u32 *)(&D_86606788 + 0xA4) = 1;
            for (i = 0; i < 4; i++) {
                *(u32 *)(D_8660A990 + i * 0x58 + 0x28) = 5;
            }
        }
    }
    if (D_8660674C == *(s32 *)(&D_86606788 + 0x0)) {
        // PORT: the three stores ran past the records. i is 4 here, so the first one lands on 0x8660AB30 (D_8660AB30[0],
        // only used by the intro's camera): only its draw matters. D_8660A990 + 0x15C is D_8660AAEC, the lit lamps, a
        // separate object on the host: the next lamp lights up early there (button x60, 5 or 6). D_8660AAEC[5..6] is
        // D_8660AB00, the lit A/B buttons.
        guRandom();
        D_8660AAEC[*(s32 *)(&D_86606788 + 0x5C)] = *(s32 *)(&D_86606788 + 0x60);
        D_8660AB00[*(s32 *)(&D_86606788 + 0x60) - 5] = 2;
        *(s32 *)(&D_86606788 + 0x40 + *(s32 *)(&D_86606788 + 0x5C) * 4) = 2;
        *(s32 *)(&D_86606788 + 0x60 + *(s32 *)(&D_86606788 + 0x5C) * 4) = *(s32 *)(&D_86606788 + 0x60);
        Audio_PlayDefaultSound(0x2F03);
    }
    if (*(s32 *)(&D_86606788 + 0x0) + 8 == *(s32 *)(&D_86606788 + 0x10)) {
        D_86606744 = 0;
        *(s32 *)(&D_86606788 + 0x40 + *(s32 *)(&D_86606788 + 0xC) * 4) = 1;
    }
    if (*(s32 *)(&D_86606788 + 0x10) < *(s32 *)(&D_86606788 + 0x0)) {
        func_86600CC4();
    }
    func_86600678();
}


// D_86606788 record fields: 0x04 state, 0x1C f32[6] current values, 0x54 target row, 0x58 base step.
#define ABC_S32(off) (*(s32 *)(&D_86606788 + (off)))
#define ABC_F32(off) (*(f32 *)(&D_86606788 + (off)))
// D_86606830 viewed as rows of seven f32: six targets, then a step factor.
#define ABC_ROW ((f32 (*)[7])D_86606830)

void func_86605ABC(void) {
    static s32 D_86606ED0[4] = { 1 }; // only [0] is used; the rest pads the .data block
    s32 count = 0;
    s32 i;
    f32 scale;
    f32 cur;

    if (D_86606714 == 1) {
        return;
    }
    if (D_8660672C == 0) {
        i = 0;
        // FAKE: dead reads that order uopt's register coloring of the first loop.
        if (ABC_S32(0x54)) {} if (D_8660AB18[i]) {} if (*(f32 *)((u8 *)ABC_ROW[ABC_S32(0x54)] + i * 4)) {}
        if (ABC_S32(0x4) == 12) {
            ABC_S32(0x4) = 1;
            if (count) {} } return; } if (&D_86606788) {} if (D_86606830) {} // FAKE (one line for as1 order)
    if (D_8660AB18) {} // FAKE
    if ((D_86606ED0[0] | 0) == 1) { // FAKE: `| 0` puts the constant first in the bne
        for (i = 0; i < 6; i++) {
            scale = ABC_F32(0x58) + ABC_ROW[ABC_S32(0x54)][6] * (f32)D_8660672C;
            D_8660AB30[i] = (*(f32 *)((u8 *)ABC_ROW[ABC_S32(0x54)] + i * 4) - ABC_F32(0x1C + i * 4)) / 100.0f;
            // FAKE: `+ x * 0.0f` (folded away) makes scale the first mul.s operand.
            D_8660AB18[i] = D_8660AB30[i] * (scale + D_8660AB30[i] * 0.0f);
        }
        D_86606ED0[0] = 0;
    }
    for (i = 0; i < 6; i++) {
        if (D_8660AB18[i] == 0.0f) {
            count++;
        } else if (D_8660AB18[i] >= 0.0f) {
            cur = D_8660AB18[i] + ABC_F32(0x1C + i * 4);
            if (ABC_ROW[ABC_S32(0x54)][i] <= cur) {
                ABC_F32(0x1C + i * 4) = ABC_ROW[ABC_S32(0x54)][i];
                count++;
            } else {
                ABC_F32(0x1C + i * 4) = cur;
            }
        } else {
            cur = D_8660AB18[i] + ABC_F32(0x1C + i * 4);
            if (cur <= ABC_ROW[ABC_S32(0x54)][i]) {
                ABC_F32(0x1C + i * 4) = ABC_ROW[ABC_S32(0x54)][i];
                count++;
            } else {
                ABC_F32(0x1C + i * 4) = cur;
            }
        }
    }
    if (count >= 6) {
        D_86606ED0[0] = 1;
        if (ABC_S32(0x54) >= 3) {
            ABC_S32(0x84) = 1;
            if (ABC_S32(0x4) == 12) {
                ABC_S32(0x4) = 1;
            }
        } else {
            ABC_S32(0x54)++;
        }
    }
}

#undef ABC_S32
#undef ABC_F32
#undef ABC_ROW

void func_86605D5C(void) {
 s16 value = 0x17;
if (D_8660A9B8 == 8) { D_8660746C = value; } if (D_8660AA10 == 8) { D_866075D4 = value; } if (D_8660AA68 == 8) { D_8660773C = value; } if (D_8660AAC0 == 8) { D_866078A4 = value; }
}

extern s32 func_87F01A40(void);
extern void StageContext_SetClearColor(s32);
extern s32 StageFade_StartFromTransparent(s32);
extern s32 D_86606714;
void func_86605DCC(void) {
    s32 i;

    D_86606714 = 1;
    switch (func_87F01A40()) {
    case 0:
    case 2:
        D_86606714 = 0;
        break;
    case 3:
        *(s32 *)(&D_86606788 + 0x8C) = 0;
        *(s32 *)(&D_86606788 + 4) = 2;
        *(s32 *)(&D_86606788 + 0x78) = 3;
        StageContext_SetClearColor(0xFFFF);
        StageFade_StartFromTransparent(10);
        break;
    case 4:
        *(s32 *)(&D_86606788 + 0x8C) = 1;
        *(s32 *)(&D_86606788 + 4) = 2;
        *(s32 *)(&D_86606788 + 0x78) = 3;
        StageContext_SetClearColor(0xFFFF);
        StageFade_StartFromTransparent(10);
        break;
    }
    if (D_86606714 == 1) {
        for (i = 0; i < 4; i++) {
            if (*(s32 *)(D_8660A990 + i * 0x58 + 0x4C) == 1) {
                ((&D_866098A0[i]))->unk_030.y = 8.0f;
                ((&D_866098A0[i]))->unk_030.x = 8.0f;
            }
        }
    }
}

extern u8 StageContext_GetFadeMode(void);
extern void func_87F02328(void);
extern s32 func_87F02104(void);
extern void func_87F0C9D0(s32);
extern s32 D_86606728;
extern void StageContext_SetClearColor(s32);
extern void StageFade_StartFromOpaque(s32);
extern s32 StageFade_StartFromTransparent(s32);
s32 func_86605F04(s32 arg0) {
    if (*(u8 *)((u8 *)D_86607230 + 0x2180) == 4 && func_87F0C6F4(&D_86607310) != 0) {
        *(s32 *)(&D_86606788 + 4) = 3;
        *(s32 *)(&D_86606788 + 0x8C) = 3;
    }
    if (func_87F00930() == 0 && *(s32 *)(&D_86606788 + 4) != 9) {
        func_87F006BC();
    }
    switch (*(s32 *)(&D_86606788 + 4)) {
    case 0:
        func_866048EC();
        break;
    case 4:
        func_8660484C();
        break;
    case 5:
    case 10:
    case 12:
        func_86605DCC();
        func_86604954();
        func_86605ABC();
        break;
    case 11:
        func_866044F0();
        break;
    case 8:
        func_866049D4();
        if (D_86606728 + 0x50 < *(s32 *)(&D_86606788 + 0x74) && Fragment64_UpdateBounceAndConfirm(&D_86607358) != 0) {
            if (*(u8 *)((u8 *)D_86607230 + 0x2180) == 1) {
                *(s32 *)(&D_86606788 + 0x8C) = 2;
                *(s32 *)(&D_86606788 + 4) = 2;
                *(s32 *)(&D_86606788 + 0x78) = 0;
                StageContext_SetClearColor(0xFFFF);
                StageFade_StartFromTransparent(10);
            } else {
                func_87F02328();
                *(s32 *)(&D_86606788 + 4) = 7;
            }
        }
        break;
    case 1:
        func_86605DCC();
        func_866056B8();
        break;
    case 9:
        func_86605098();
        break;
    case 7:
        func_86605D5C();
        switch (func_87F02104()) {
        case 1:
            StageContext_SetClearColor(1);
            *(s32 *)(&D_86606788 + 4) = 13;
            *(s32 *)(&D_86606788 + 0x78) = 2;
            StageFade_StartFromTransparent(10);
            break;
        case 2:
            *(s32 *)(&D_86606788 + 0x8C) = 0;
            *(s32 *)(&D_86606788 + 4) = 2;
            *(s32 *)(&D_86606788 + 0x78) = 2;
            StageContext_SetClearColor(0xFFFF);
            StageFade_StartFromTransparent(10);
            break;
        case 3:
            *(s32 *)(&D_86606788 + 0x8C) = 1;
            *(s32 *)(&D_86606788 + 4) = 2;
            *(s32 *)(&D_86606788 + 0x78) = 2;
            StageContext_SetClearColor(0xFFFF);
            StageFade_StartFromTransparent(10);
            break;
        }
        break;
    case 13:
        func_86605D5C();
        if (StageContext_GetFadeMode() == 1) {
            func_86604370();
            *(s32 *)(&D_86606788 + 4) = 14;
            StageFade_StartFromOpaque(10);
        }
        break;
    case 14:
        func_86605D5C();
        *(s32 *)(&D_86606788 + 4) = 0;
        break;
    case 2:
        func_86605D5C();
        if (StageContext_GetFadeMode() == 1) {
            *(s32 *)(&D_86606788 + 4) = 3;
        }
        break;
    }
    func_87F0D5B8(&D_86607238);
    func_87F0C9D0(func_87F00930());
    return *(s32 *)(&D_86606788 + 4);
}

/* mkdraft:func_866061E0 begin */
extern s32 D_8660672C;
extern f32 D_86606884[];
extern s32 ModelAnim_SetAnimation(void *, s32);


void func_866061E0(void) {
    u8 *src;
    u8 *dst;
    u8 *node;
    s32 i;

    StageLoader_RunFrames(2);
    if ((*(u8 *)((u8 *)D_86607230 + 0x2180)) == 4) {
        dst = (u8 *)&D_866067A0 - 0x18;
        src = (u8 *)(D_86606884 + D_8660672C * 6);
        do {
            *(f32 *)(dst + 0x1C) = *(f32 *)src;
            src += 4;
            dst += 4;
        } while (dst < (u8 *)&D_866067A0);
        /* Retail materializes the loop-end address D_8660AAF0 before the four
         * pointer bases, in reverse assignment order. IDO treats source-line
         * boundaries as scheduling barriers here, so the initializations stay
         * on the loop's line. */
        node = D_8660A990;
        for (i = 0; i < 4; i++) {
            ModelRenderer_ClearDisplayObject(&D_866079B0[i]);
            Model_InitDisplayObject((u8 *)&D_86607410[i], 0, -1, D_866073E8[i]);
            ModelAnim_SetEventFrame((u8 *)&D_86607410[i], 0);
            ModelAnim_SetEventTrack(&D_86607410[i], 0);
            ModelAnim_SetAnimation(&D_86607410[i], 0);
            ModelAnim_SetFrame((u8 *)&D_86607410[i], (s16)(guRandom() % 25));
            node += 0x58;
            *(s32 *)(node - 0x30) = 0;
        }
    }
    StageFade_StartFromOpaque(10);
    do {
        Game_ReadInputs();
        func_866040B8();
        *(s32 *)((u8 *)&D_86606788 + 4) = func_86605F04(*(s32 *)((u8 *)&D_86606788 + 4));
    } while (*(s32 *)((u8 *)&D_86606788 + 4) != 3);
}
/* mkdraft:func_866061E0 end */

// PORT: StageContext_Allocate is declared in port_types.h
// PORT: StageContext_Activate is declared in port_types.h
extern void StageContext_Deactivate();
extern void func_86602828();
extern void func_866061E0();
extern void func_87F00030();
extern void func_87F01F34(void *);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
extern u8 D_446E30;
extern void Audio_HandleEngineCommand(u16);
// PORT: ResourceManager_Init is declared in port_types.h
extern u8 *Font_Init(s32 flags, s32 side);// PORT: as defined in game/src/47580.c
extern u8 D_1000000[];
extern u8 D_447D00[];
void func_87F0C980(void);
void func_80047610(void);
void func_8004C398(void);
void Gfx_FreeDisplayListBuffers(void);
// PORT: StageContext_Allocate is declared in port_types.h
void func_87F0C980(void);
void func_80047610(void);
void func_8004C398(void);
void Gfx_FreeDisplayListBuffers(void);
s32 fragment54_main(s32 arg0, void *arg1) {
    void *sp24; // PORT: a pointer (was 32-bit)

    D_86607230 = arg1;
    if ((*(u8 *)((u8 *)(D_86607230) + (0x2180))) == 4) {
        Audio_HandleEngineCommand(0xFFF);
    }
    main_pool_push_state(0x4D523032);
    Gfx_InitDisplayListBuffers(0x20000, 0);
    sp24 = StageContext_Allocate(0, 1, 3, 1, 2, 1);
    ResourceManager_Init(0x123);
    func_87F06EAC(0x6A, &D_86607320, D_86607230);
    ResourceManager_LoadTextureFile(0xE0);
    ResourceManager_LoadTextureFile(0xE1);
    ResourceManager_LoadTextureFile(0x1B2);
    ResourceManager_LoadTextureFile(0x19A);
    ResourceManager_LoadTextureFile(0x199);
    Font_Init(D_86607328 | 5 | D_86607378, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, &D_446E30, D_447D00, 0);
    func_87F00030();
    func_87F0C980();
    func_87F01F34(D_86607230);
    func_86602828();
    StageContext_Activate(sp24);
    func_866061E0();
    StageContext_Deactivate();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x4D523032);
    func_87F0F480((State_87F0F480 *)D_86607230);
    Audio_HandleEngineCommand(0xFFE);
    return D_86606814;
}
