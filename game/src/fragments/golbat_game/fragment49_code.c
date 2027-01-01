#include "global.h"
#include "DiaulosPort.h" // PORT: Port_StickClaim (analog to digital)
#include "fragment64_shared.h"
#include "controller.h" // PORT: D_800CE060 (was a local u8[])
#include "geo.h" // PORT: the render globals
#include "fragment49.h"
#include "44E70.h"
#include "78D0.h"
#include "7A50.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "fragments/minigame_physics_support/fragment65.h"
#include "38A00.h"
#include "39C70.h"
#include "3D630.h"
#include "3EA20.h"
#include "40600.h"
#include "41B60.h"
#include "6670.h"
#include "3FBE0.h"
#include "4CC20.h"
#include "36300.h"
#include "8470.h"
#include "3280.h"
#include "3A00.h"
#include "BF50.h"
#include "47580.h"
#include "4420.h"

#include <string.h>
#include <math.h>
extern f32 __sinf(f32);
extern f32 __cosf(f32);
extern void *Vec3f_Normalize(void *);
static Golbat49Game sGolbat49; // PORT: the state block, host-sized
Golbat49Game *D_8610AD20 = &sGolbat49;

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void StageLoader_RunFrames(s32);
void Game_ReadInputs(void);



void func_86100020(s8 *arg0, u8 arg1, f32 arg2, f32 arg3, f32 arg4) {
    s32 value;

    if (arg4 == arg3) {
        value = 0;
    } else {
        value = (s32)(((arg2 - arg3) / (arg4 - arg3)) * (f32)arg1) - (arg1 >> 1) - 1;
    }
    if (value >= 0x80) {
        value = 0x7F;
    }
    if (value < -0x80) {
        value = -0x80;
    }
    *arg0 = value;
}

extern void Audio_PlaySoundForPlayer(u16, u8, void *); // PORT: the N64 passed the data pointer in a2 to func_800277C4, which the host build reads as a third argument
void func_861000B8(MinigameModelSlot *arg0, u16 arg1) {
    s8 data[4];

    func_86100020(data, 0x7F, arg0->model.unk_024.x, -364.4109191894531f, 321.53903f);
    data[1] = 0;
    Audio_PlaySoundForPlayer(arg1, (u8)arg0->dataIndex, data);
}
void func_861000B8_padding(void) {}

void func_86100120(void) {
    typedef struct {
        u8 pad[0x8F24];
        f32 timer;
        s32 entries[42];
        s32 current;
        s32 index;
    } Context86100120;
    s32 index;

    D_8610AD20->timer = 0.0f;
    D_8610AD20->index += 1;
    if (D_8610AD20->index >= 0x2B) {
        D_8610AD20->index = 0;
    }
    index = D_8610AD20->index;
    D_8610AD20->current = D_8610AD20->events[index];
}

void func_861001A0(void) {
    typedef struct {
        u8 pad[0x8F24];
        f32 timer;
        s32 entries[42];
        s32 current;
        s32 index;
    } Context861001A0;
    GolbatEvent **tbl = D_8610A7A0; // PORT: a table of script pointers, host-sized; typed GolbatEvent so the lift reads 0x8610A250 as the script, not the end of D_8610A1F0
    s32 t;
    s32 c0;
    s32 c1;
    s32 c3;
    s32 c2;
    s32 c5;
    s32 c4;
    s32 c6;
    s32 i;
    s32 j;
    u16 b;
    s32 v;

    c0 = c1 = c3 = c2 = c5 = c4 = c6 = 0;
    for (i = 0; i < 7; i++) {
        for (j = 0; j < 64; j++) {
            if (tbl == 0) {} // FAKE
            t = (Math_NextLcg() % 6) + (i * 6);
            b = Math_NextLcg();
            b = t;
        }
        if (tbl) {} // FAKE
        if (tbl) {} // FAKE
    }

    for (i = 0; i < 42; i++) {
        if ((f32)(b == 0)) {} // FAKE
        if (i < 4) {
            if (i % 2) {
                v = c0++;
            } else {
                v = c1 + 6;
                c1++;
            }
        } else if (i < 8) {
            if (i % 2) {
                v = c2++ + 0x12;
            } else {
                v = c3 + 0xC;
                c3++;
            }
        } else if (i < 12) {
            if (i % 2) {
                v = c4++ + 0x1E;
            } else {
                v = c5 + 0x18;
                c5++;
            }
        } else {
            v = c6++ + 0x24;
        }
        D_8610AD20->events[i] = tbl[v];
    }

    goto end; // FAKE: the jump to the next statement keeps the retail register allocation.
end:
    D_8610AD20->index = 42;
    if (c6 == 0) {} // FAKE
    func_86100120();
}

void func_861003A4(void) {
    func_86105C30(-((f32)D_8610AD20->current->param / 255.0f) * 444.18225f + 213.68527f);
}


void func_86100418(void) {
    GolbatEvent *entry;
    f32 position;
    f32 angle;
    f32 t;
    D_8610AD20->timer -= D_8610AD20->f9774;
    if (D_8610AD20->timer > 1000.0f) {
        func_86100120();
    }
    entry = D_8610AD20->current;
    while (entry->kind != 4) {
        t = (f32)entry->time / 255.0f * 1000.0f;
        if (t < D_8610AD20->timer) {
            switch (entry->kind) {
            case 0:
                func_861003A4();
                break;
            case 1:
                if (D_8610AD20->s97E4 != 0) {
                    func_861003A4();
                }
                break;
            case 2:
                if (D_8610AD20->s97E4 != 0 && D_8610AD20->s97E4 != 1) {
                    func_861003A4();
                }
                break;
            case 3:
                position = 464.84979248046875f;
                angle = -((f32)entry->param / 255.0f) * 213.68527221679688f * 2.0f + 213.68527221679688f;
                func_86107098(0x10000000, 0, position, angle, 0.0f, 0.0f, 0.0f, 0.0f);
                break;
            }
            entry = D_8610AD20->current;
            D_8610AD20->current = entry + 1;
            entry = D_8610AD20->current;
        } else {
            break;
        }
    }
}
extern void Audio_FadeOutMusic(s32);
extern void Audio_PlayDefaultSound(s32);
/* PORT: func_87F0277C is declared in port_types.h */// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_324FB0.c
void func_8610068C(void) {
    s32 temp_v0;

    func_87F0277C(&D_8610AD20->pool0);
    temp_v0 = func_87F08208(&D_8610AD20->instructions);
    switch (temp_v0) {
    case 1:
        StageContext_SetClearColor(0xFFFF);
        StageFade_StartFromTransparent(0x14);
        D_8610AD20->state = 2;
        Audio_FadeOutMusic(0x28);
        Audio_PlayDefaultSound(0xCF0B);
        return;
    case 2:
        func_861094BC(0);
        Audio_PlayCue(3);
        return;
    }
}

extern void func_87F00688(void);
/* PORT: func_87F0277C is declared in port_types.h */// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_324FB0.c

void func_86100728(void) {
    if (StageContext_GetFadeMode() == 1) {
        func_86105008();
        func_86104CAC();
        StageFade_StartFromOpaque(0x14);
        D_8610AD20->state = 3;
        func_87F00688();
    }
    func_87F0277C(&D_8610AD20->pool0);
}

/* mkdraft:func_86100790 begin */
/* PORT: func_87F0277C is declared in port_types.h */// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_324FB0.c

void func_86100790(void) {
    if (StageContext_GetFadeMode() == 0) {
        (void)(D_8610AD20 ? 1 : 2); // FAKE: dead statement; without it score 100 (branch gone)
        (void)(D_8610AD20 ? 3 : 4); // FAKE: dead statement; without it score 100
    }
    func_87F0277C(&D_8610AD20->pool1);
    func_87F0277C(&D_8610AD20->pool4);
}
/* mkdraft:func_86100790 end */

void func_861007D8(void) {
    Golbat49Game *g = D_8610AD20;
    if (g->session->unk_2180 == 4) {
        func_87F0C930(&g->fade);
        return;
    }
    g->s97DC = 1;
    Fragment64_StartPlayerPanel(&g->panel, (u8 *)g->session, 0,
                  g->slots1[0].flags & 0x100000,
                  g->slots1[1].flags & 0x100000,
                  g->slots1[2].flags & 0x100000,
                  g->slots1[3].flags & 0x100000);
}

void func_86100874(void) {
    s32 count = 0;
    s32 i;
    s32 flags;
    MinigameModelSlot *base = D_8610AD20->slots1;
    // FAKE: is_null and the empty if (is_null) {} below keep an extra register live; diff score 45 without them.
    s32 is_null = !base;

    // Four slots; func_861007D8 reads the same flag words.
    for (i = 0; i < 4; i++, base++) {
        flags = base->flags;
        if (flags & 0x200000) {
            count++;
            if (is_null) {} // FAKE: see is_null.
        }
    }
    if (D_8610AD20->s97DC == 0 && count > 0) {
        func_861007D8();
    }
}

void func_861008E8(void) {
    s32 value;
    // FAKE: these unused words preserve the original stack frame size.
    s32 unused0;
    s32 unused1;

    s32 i;
    s32 highest;
    s32 count;
    GolbatEntry *record;
    MinigameModelSlot *node;

    count = 0;
    record = D_8610AD20->entries;
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            highest = record->score;
        }
        value = record->score;
        if (highest < value) {
            highest = value;
        }
        record++;
    }
    node = D_8610AD20->slots1;
    record = D_8610AD20->entries;
    i = 0;
    do {
        func_86100E20(node, 0x400000);
        if (highest == record->score) {
            count++;
            node->flags |= 0x100000;
        } else {
            node->flags |= 0x800000;
        }
        i++;
        record++;
        node++;
    } while (i != 4);
    if (count == 4) {
        D_8610AD20->slots1[0].flags = D_8610AD20->slots1[0].flags & 0xFFEFFFFF;
        D_8610AD20->slots1[1].flags = D_8610AD20->slots1[1].flags & 0xFFEFFFFF;
        D_8610AD20->slots1[2].flags = D_8610AD20->slots1[2].flags & 0xFFEFFFFF;
        D_8610AD20->slots1[3].flags = D_8610AD20->slots1[3].flags & 0xFFEFFFFF;
        func_861007D8();
    }
}

void func_86100A58(void) {
    func_86109394();
    if (Fragment64_UpdateBounceAndConfirm((void *)(&D_8610AD20->panel)) != NULL) {
        if (D_8610AD20->session->unk_2180 == 1) {
            func_861094BC(2);
        } else {
            D_8610AD20->state = 6;
        }
    }
}
void func_86100A58_padding(void) {}

extern void Vec3f_CalculateDistanceAngles(void *, void *, s32 *, s16 *, s16 *); // PORT: void * where the definition takes a pointer
s32 func_86100ACC(s32 a, SceneDirectionalLight *p) {
    s16 pad;
    s32 x;
    s16 y;
    s16 z;
    if (a == 2) {
        Vec3f_CalculateDistanceAngles(
            &D_80094908->unk_60.at,
            &D_80094908->unk_60.eye,
            &x, &y, &z
        );
        p->pitch = y + DEG_TO_BINANG(45);
        p->yaw = z - DEG_TO_BINANG(45);
    }
    return 0;
}

extern void Vec3f_CalculateDistanceAngles(void *, void *, s32 *, s16 *, s16 *);

s32 func_86100B34(s32 arg0, SceneDirectionalLight *arg1) {
    s16 pad;
    s32 sp28;
    s16 sp26;
    s16 sp24;
    if (arg0 == 2) {
        Vec3f_CalculateDistanceAngles(&D_80094908->unk_60.at, &D_80094908->unk_60.eye, &sp28, &sp26, &sp24);
        arg1->pitch = (s16)(-DEG_TO_BINANG(45) - sp26);
        arg1->yaw = (s16)(sp24 + DEG_TO_BINANG(135));
    }
    return 0;
}

extern Gfx *D_800D0510;
s32 func_86100BA0(s32 arg0, void *arg1) {
    if (arg0 == 2) {
        gDPSetScissor(D_800D0510++, 0, 0, 10, 320, 230);
    }
    return 1;
}

void func_86100BE0(MinigameModelSlot *arg0) {
    f32 temp_fv1;
    f32 var_fv0;
    S1_unk_D_86002F58_004_000 *temp_v0 = &arg0->model;
    if (D_8610AD20->state == 4) {
        var_fv0 = -209.00037f;
    } else {
        var_fv0 = -192.92343f;
    }
    if (temp_v0->unk_024.y < var_fv0) {
        temp_v0->unk_024.y = var_fv0;
        temp_fv1 = arg0->unk_10.y;
        if (temp_fv1 < 0.0f) {
            arg0->unk_10.y = temp_fv1 * -0.5f;
        }
    }
    if (199.3542f < temp_v0->unk_024.y) {
        temp_v0->unk_024.y = 199.3542f;
        arg0->unk_10.y = arg0->unk_10.y * (f32)0;
    }
    temp_fv1 = -364.41092f;
    var_fv0 = temp_v0->unk_024.x;
    if (var_fv0 < temp_fv1) {
        temp_v0->unk_024.x = temp_fv1;
        arg0->unk_10.x *= 0.5f;
    }
    var_fv0 = temp_v0->unk_024.x;
    temp_fv1 = 321.53903f;
    if (temp_fv1 < var_fv0) {
        temp_v0->unk_024.x = temp_fv1;
        arg0->unk_10.x *= 0.5f;
    }
}

void func_86100CFC(MinigameModelSlot *arg0) {
    f32 temp_fv1;
    f32 var_fv0;
    S1_unk_D_86002F58_004_000 *temp_v0;

    temp_v0 = &arg0->model;
    if (D_8610AD20->state == 4) {
        var_fv0 = -209.00037f;
    } else {
        var_fv0 = -192.92343f;
    }
    if (temp_v0->unk_024.y < var_fv0) {
        temp_v0->unk_024.y = var_fv0;
        temp_fv1 = arg0->unk_10.y;
        if (temp_fv1 < 0.0f) {
            arg0->unk_10.y = temp_fv1 * -0.5f;
        }
    }
    if (199.3542f < temp_v0->unk_024.y) {
        temp_v0->unk_024.y = 199.3542f;
        arg0->unk_10.y = arg0->unk_10.y * (f32)0;
    }
}

void func_86100DA8(MinigameModelSlot *arg0) {
    if (arg0->unk_10.x < -15.0f) {
        arg0->unk_10.x = -15.0f;
    }
    if (arg0->unk_10.x > 15.0f) {
        arg0->unk_10.x = 15.0f;
    }
    if (arg0->unk_10.y < -15.0f) {
        arg0->unk_10.y = -15.0f;
    }
    if (arg0->unk_10.y > 15.0f) {
        arg0->unk_10.y = 15.0f;
    }
}

extern void ModelAnim_SetAnimation(void *, s32);
void func_86100E20(MinigameModelSlot *arg0, s32 arg1) { if ((arg1 & 0x80000000) != 0) { if ((arg0->flags<<1)>=0) { arg0->flags|=arg1; arg0->frames=0; } } else if ((arg1 & 0x40000000) != 0) { arg0->flags&=0x7EFFFFFF; arg0->flags|=arg1; arg0->frames=0; } else if ((arg1 & 0x00400000) != 0) { arg0->frames=0; arg0->flags|=arg1; ModelAnim_SetAnimation((u8 *)&arg0->model,5); ModelAnim_SetFrame((u8 *)&arg0->model,(s16)(Math_NextLcg()%12)); } else if ((arg1 & 0x01000000) != 0) { arg0->model.unk_0A0.rgba=0xFF0000AF; arg0->flags|=arg1; arg0->frames=0; } else { arg0->frames=0; arg0->flags|=arg1; } }

void func_86100F1C(MinigameModelSlot *arg0, GolbatEntry *arg1, s32 arg2) {
    f32 x;
    f32 y;

    if (arg1->score > 0) {
        x = (((Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 685.94995f + -364.41092f) * 0.7f) - arg0->model.unk_024.x;
        y = (((Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 408.35455f + -209.00037f) * 0.7f) - arg0->model.unk_024.y;
        func_86101558(&x, &y);
        func_86107098(arg2 | 0x20000000, arg0, arg0->model.unk_024.x, arg0->model.unk_024.y, arg0->model.unk_024.z, x * 15.0f - D_8610AD20->f9774, y * 15.0f, 0.0f);
        arg1->score--;
        func_861000B8(arg0, 0xF05);
    }
}

void func_8610109C(MinigameModelSlot *arg0, MinigameModelSlot *arg1) {
    Vec3f delta;
    f32 dist;
    Vec3f normal;
    Vec3f vel;
    f32 dot;
    Vec3f aa;
    Vec3f bb;
    s32 flagA;
    f32 scale;
    f32 factorA;
    f32 factorB;
    f32 limit;
    scale = D_8610AD20->f9768 * 0.04f;
    limit = ((scale * 700.0f) * 1.75f) * 0.5f;
    limit *= ((arg0->model.unk_030.x / scale) + (arg1->model.unk_030.x / scale));
    Vec3f_Subtract(&delta, (Vec3f *)&arg0->model.unk_024, (Vec3f *)&arg1->model.unk_024);
    dist = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    if (!(dist < limit)) return;
    if (dist != 0.0f) {
        normal.x = delta.x / dist;
        normal.y = delta.y / dist;
        normal.z = delta.z / dist;
    } else {
        normal.x = 1.0f;
        normal.y = 0.0f;
        normal.z = 0.0f;
    }
    Vec3f_Subtract(&vel, (Vec3f *)&arg0->unk_10, (Vec3f *)&arg1->unk_10);
    dot = vel.x * normal.x + vel.y * normal.y + vel.z * normal.z;
    if (D_8610AD20->state == 4) goto special;
    factorA = 0.6f;
    factorB = 0.6f;
    goto done_special;
special:
        aa = arg0->unk_10;
        func_87D005E8((f32 *)&aa, &aa.y, &aa.z);
        bb = arg1->unk_10;
        scale = func_87D005E8((f32 *)&bb, &bb.y, &bb.z);
        factorA = 0.8f;
        factorB = 0.8f;
        flagA = arg0->flags & 0x20000;
        if (flagA != 0) {
            if ((arg1->flags & 0x20000) == 0) {
            factorA = 0.5f;
            func_861000B8(arg1, 0xF01);
            func_86100F1C(arg1, &D_8610AD20->entries[arg1->dataIndex], 0x1000000);
            func_86100E20(arg1, 0x1000000);
            }
        } else if ((arg1->flags & 0x20000) != 0) {
            if (flagA == 0) {
            factorB = 0.5f;
            func_861000B8(arg0, 0xF01);
            func_86100F1C(arg0, &D_8610AD20->entries[arg0->dataIndex], 0x1000000);
            func_86100E20(arg0, 0x1000000);
            }
        }
done_special:
    arg0->model.unk_024.x += ((limit - dist) * normal.x) * 0.5f;
    arg0->model.unk_024.y += ((limit - dist) * normal.y) * 0.5f;
    arg0->model.unk_024.z += ((limit - dist) * normal.z) * 0.5f;
    arg1->model.unk_024.x -= ((limit - dist) * normal.x) * 0.5f;
    arg1->model.unk_024.y -= ((limit - dist) * normal.y) * 0.5f;
    arg1->model.unk_024.z -= ((limit - dist) * normal.z) * 0.5f;
    func_86100BE0(arg1);
    arg0->unk_10.x += ((normal.x * dot) * -(1.0f + D_8610AD20->f979C)) * factorA;
    arg0->unk_10.y += ((normal.y * dot) * -(1.0f + D_8610AD20->f979C)) * factorA;
    arg0->unk_10.z += ((normal.z * dot) * -(1.0f + D_8610AD20->f979C)) * factorA;
    arg1->unk_10.x += ((normal.x * dot) * (1.0f + D_8610AD20->f979C)) * factorB;
    arg1->unk_10.y += ((normal.y * dot) * (1.0f + D_8610AD20->f979C)) * factorB;
    arg1->unk_10.z += ((normal.z * dot) * (1.0f + D_8610AD20->f979C)) * factorB;
}

void func_86101558(f32 *arg0, f32 *arg1) {
    f32 temp_fa0;
    f32 temp_fv0;
    f32 temp_fv1;
    temp_fv1 = *arg1;
    temp_fa0 = *arg0;
    temp_fv0 = sqrtf((temp_fv1 * temp_fv1) + (temp_fa0 * temp_fa0));
    if (temp_fv0 != 0.0f) {
        *arg0 = temp_fa0 / temp_fv0;
        *arg1 /= temp_fv0;
    }
}
void func_86101558_padding(void) {}

f32 func_861015AC(f32 arg0, f32 arg1) {
    f32 temp_fa0;
    f32 temp_fa1;
    f32 temp_ft4;
    f32 var_fv1;
    MinigameModelSlot *var_v0;

    var_v0 = D_8610AD20->pool3.head;
    var_fv1 = 0.0f;
    if (var_v0 != NULL) {
        do {
            temp_fa0 = arg0 - var_v0->model.unk_024.x;
            temp_fa1 = arg1 - var_v0->model.unk_024.y;
            temp_ft4 = (((700.0f * (0.04f * (D_8610AD20->f9768))) + 30.0f) * 3.0f) - sqrtf((temp_fa0 * temp_fa0) + (temp_fa1 * temp_fa1));
            if (temp_ft4 > 0.0f) {
                var_fv1 += temp_ft4;
            }
            var_v0 = var_v0->next;
        } while (var_v0 != NULL);
    }
    return var_fv1;
}

void func_8610167C(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 *arg6, f32 *arg7) {
    f32 extra0;
    f32 extra1;
    f32 temp_ft5;
    f32 temp_ft1;
    f32 temp_fv1;
    f32 temp_ft4;
    f32 x;
    f32 y;
    f32 temp_fv0;

    temp_ft5 = arg0 - arg4;
    temp_ft1 = arg1 - arg5;
    temp_fv1 = (arg2 - arg4) - temp_ft5;
    temp_ft4 = (arg3 - arg5) - temp_ft1;
    temp_fv0 = (temp_fv1 * temp_fv1) + (temp_ft4 * temp_ft4);
    *arg7 = (temp_fv0 != 0.0f) ? -(((temp_ft5 * temp_fv1) + (temp_ft1 * temp_ft4)) / temp_fv0) : 0.0f;
    x = (*arg7 * temp_fv1) + temp_ft5;
    y = (*arg7 * temp_ft4) + temp_ft1;
    *arg6 = sqrtf((x * x) + (y * y));
}

extern void * D_87F119DC;
f32 func_86101758(f32 arg0, f32 arg1) {
    f32 result;
    f32 distance;
    f32 t;
    MinigameModelSlot *ptr;

    result = 0.0f;
    ptr = D_8610AD20->pool2.head;
    if (ptr != NULL) {
        do {
            // func_8610167C: distance from (arg0, arg1) to the line through both points, and the projection parameter t.
            func_8610167C(((MinigameModelSlot *)D_87F119DC)->model.unk_024.x, ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y, ptr->model.unk_024.x,
                          ptr->model.unk_024.y, arg0, arg1, &distance, &t);
            if (t > 0.0f && t < 1.0f &&
                distance < ((D_8610AD20->f9768 * 0.04f * 700.0f + 19.2f) * 0.65f * 1.7f)) {
                result += 70.0f;
            }
            ptr = ptr->next;
        } while (ptr != NULL);
    }
    return result;
}

extern void * D_87F119DC;
s32 func_861018D8(f32 arg0, f32 arg1) { f32 *coord; f32 y; f32 dx; f32 dy; s32 result = 1; coord = &arg1; if (arg0 < -364.41092f) { result = 0; } else { y = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x; if (arg0 < y) { dx = y - arg0; dy = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y - *coord; if ((arg0 - -364.41092f) * 2.0f < sqrtf(dx * dx + dy * dy)) result = 0; } } return result; }

extern void * D_87F119DC;
extern float sqrtf(float);

MinigameModelSlot *func_86101964(f32 arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    MinigameModelSlot *node;
    MinigameModelSlot *result;
    f32 best;
    f32 score;
    f32 a4;
    f32 a5;
    f32 base;

    best = 3.4028235e38f;
    result = NULL;
    // arg4/arg5 copy before base: the three preheader loads take $f26/$f28/$f30 in
    // statement order, matching the target's $f26=arg4, $f28=arg5, $f30=base.
    a4 = arg4;
    a5 = arg5;
    base = 464.8498f;
    node = D_8610AD20->pool3.head;
    // FAKE: the empty if demotes arg1's uopt web past the loop's constant/address/
    // result webs, so the four s-registers come out $s4=arg1, $s1=1, $s2=cam, $s3=result.
    if (arg1 == 0) { }
    while (node != NULL) {
        if (node->model.unk_024.x < arg0 + 30.0f) {
            if ((func_861018D8(node->model.unk_024.x, node->model.unk_024.y) == 1) || (arg1 == 0)) {
                // Base term written first: IDO then emits the base-difference multiplies
                // ahead of the sqrt term but keeps the sqrt product as add.s's first
                // operand, as in the target.
                score = ((base - node->model.unk_024.x) * 0.2f * arg3) + (sqrtf((((MinigameModelSlot *)D_87F119DC)->model.unk_024.y - node->model.unk_024.y) * (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y - node->model.unk_024.y) + (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x - node->model.unk_024.x) * (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x - node->model.unk_024.x)) * arg2);
                score -= func_861015AC(node->model.unk_024.x, node->model.unk_024.y) * a4;
                score += func_86101758(node->model.unk_024.x, node->model.unk_024.y) * a5;
                if (score < best) {
                    best = score;
                    result = node;
                }
            }
        }
        node = node->next;
    }
    return result;
}

extern void * D_87F119DC;
f32 func_86101AEC(MinigameModelSlot *arg0, f32 *arg1, f32 *arg2) {
    s32 pad[2];
    f32 distance = 0.0f;
        f32 scale;
    
    if (arg0 != NULL) {
        *arg1 = (arg0->model.unk_024.x + D_8610AD20->f9774 * 4.0f) - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
        *arg2 = arg0->model.unk_024.y - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y;
        distance = sqrtf(*arg1 * *arg1 + *arg2 * *arg2);
        func_86101558(arg1, arg2);
    } else {
        *arg1 = 0.0f;
        *arg2 = 0.0f;
    }
    scale = 0.3f;
    *arg1 *= scale;
    *arg2 *= scale;
    return distance;
}

/* mkdraft:func_86101BD8 begin */
extern void *D_87F119DC;

// Every node of the D_8610AD20 + 0xD38 list is pulled toward the D_87F119DC actor
// when its x/y distance stays under the actor's limit radius
// (700 * 0.04 * scale + 19.2) * 0.65 * 1.7, where scale is the f32 at
// ((u8 *)&D_8610AD20->f9768). func_86101558 turns the delta into a unit direction and the
// remaining distance inside the radius becomes the step added to *arg0/*arg1.
// FAKE: the two pre-call comparisons wrap the 700.0f factor in a `(0, ...)` comma.
// Without the comma IDO moves both literal factors to the right of the multiply
// chain and assigns them the other way round (0.04f in $f24, 700.0f in $f26,
// `mul.s (scale, 0.04f)` then `(product, 700.0f)`); with it the chain keeps
// `mul.s (0.04f, scale)` then `(700.0f, product)` and 0.04f holds $f26, which is
// what retail does. Score without the two commas is 440 (8 differing lines); the
// same comma idiom matches func_86105204 earlier in this file.
// The two conditions are spelled identically so the pre-call limit is computed
// once and reused by the second test ($fv1 in retail); the emitted chain follows
// the later occurrence, so a comma in the second comparison alone also scores 0
// while one in the first comparison alone scores 440.

void func_86101BD8(f32 *arg0, f32 *arg1) {
    f32 distance;
    f32 limit;
    Vec3f delta;
    MinigameModelSlot *node;

    node = D_8610AD20->pool2.head;
    *arg1 = 0.0f;
    *arg0 = 0.0f;
    if (node != NULL) {
        do {
            delta.x = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x - node->model.unk_024.x;
            delta.y = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y - node->model.unk_024.y;
            delta.z = 0.0f;
            if ((delta.x > 0.0f ? delta.x : -delta.x) < (((0.04f * D_8610AD20->f9768) * (0, 700.0f)) + 19.2f) * 0.65f * 1.7f) {
                if ((delta.y > 0.0f ? delta.y : -delta.y) < (((0.04f * D_8610AD20->f9768) * (0, 700.0f)) + 19.2f) * 0.65f * 1.7f) {
                    distance = sqrtf((delta.x * delta.x) + (delta.y * delta.y));
                    func_86101558(&delta.x, &delta.y);
                    limit = ((D_8610AD20->f9768 * 0.04f * 700.0f) + 19.2f) * 0.65f * 1.7f;
                    if (distance < limit) {
                        *arg0 += delta.x * (limit - distance);
                        *arg1 += delta.y * (limit - distance);
                    }
                }
            }
            node = node->next;
        } while (node != NULL);
    }
}
/* mkdraft:func_86101BD8 end */

extern void * D_87F119DC;
void func_86101E04(f32 arg0, f32 arg1, s32 arg2) {
    f32 value;
    f32 limit;

    value = (arg0 > 0.0f) ? arg0 : -arg0;
    limit = 64.0f;
    limit *= D_8610AD20->f9790;
    if (limit < value) {
        arg0 = ((arg0 > 0.0f) ? 1.0f : -1.0f) * limit;
    }
    ((MinigameModelSlot *)D_87F119DC)->unk_10.x += arg0;
    if (arg2 != 0) {
        value = (arg1 > 0.0f) ? arg1 : -arg1;
        limit = D_8610AD20->f9784;
        if (limit < value) {
            arg1 = ((arg1 > 0.0f) ? 1.0f : -1.0f) * limit;
        }
        ((MinigameModelSlot *)D_87F119DC)->unk_10.y += arg1;
        return;
    }
    if (arg1 > 0.0f) {
        limit = D_8610AD20->f9784;
        value = ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
        if (value < limit) {
            ((MinigameModelSlot *)D_87F119DC)->unk_10.y = value + limit;
        }
    }
}

extern void *D_87F119DC;
// Gets x/y deltas from func_86101BD8 and, if either is nonzero, adds them to the f32s at
// D_87F119DC + 0x10/0x14. x is limited to +/-64 times the f32 at ((u8 *)&D_8610AD20->f9790), as in
// func_86101E04. With clamp_y set, y is limited to [-0.25, 2] times the f32 at
// ((u8 *)&D_8610AD20->f9784); otherwise a positive y adds that f32 once. Returns 1 if the deltas
// were applied. The x clamp is repeated in both branches; hoisting it above the branch does
// not match.
s32 func_86101F60(f32 *x_delta, f32 *y_delta, s32 clamp_y) {
    s32 moved;
    f32 value;
    f32 limit;

    moved = 0;
    func_86101BD8(x_delta, y_delta);
    if ((*x_delta != 0.0f) || (*y_delta != 0.0f)) {
        if (clamp_y != 0) {
            value = (*x_delta > 0.0f) ? *x_delta : -*x_delta;
            limit = 64.0f;
            limit *= D_8610AD20->f9790;
            if (limit < value) {
                *x_delta = ((*x_delta > 0.0f) ? 1.0f : -1.0f) * limit;
            }
            ((MinigameModelSlot *)D_87F119DC)->unk_10.x += *x_delta;
            if (2.0f * D_8610AD20->f9784 < *y_delta) {
                *y_delta = 2.0f * D_8610AD20->f9784;
            }
            if (*y_delta < -D_8610AD20->f9784 * 0.25f) {
                *y_delta = -D_8610AD20->f9784 * 0.25f;
            }
            ((MinigameModelSlot *)D_87F119DC)->unk_10.y += *y_delta;
        } else {
            value = (*x_delta > 0.0f) ? *x_delta : -*x_delta;
            limit = 64.0f;
            limit *= D_8610AD20->f9790;
            if (limit < value) {
                *x_delta = ((*x_delta > 0.0f) ? 1.0f : -1.0f) * limit;
            }
            ((MinigameModelSlot *)D_87F119DC)->unk_10.x += *x_delta;
            if (*y_delta > 0.0f) {
                ((MinigameModelSlot *)D_87F119DC)->unk_10.y += D_8610AD20->f9784;
            }
        }
        moved = 1;
    }
    return moved;
}

void func_861021A8(f32 *arg0, f32 *arg1) {
    f32 min_t;
    f32 dist;
    f32 t;
    MinigameModelSlot *node;
    f32 x_end;
    f32 y_end;

    min_t = 1.0f;
    node = D_8610AD20->pool2.head;
    x_end = ((MinigameModelSlot *)D_87F119DC)->unk_10.x * 20.0f + ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
    y_end = ((MinigameModelSlot *)D_87F119DC)->unk_10.y * 20.0f + ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y;
    while (node != NULL) {
        func_8610167C(
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x,
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y,
            x_end,
            y_end,
            node->model.unk_024.x,
            node->model.unk_024.y,
            &dist,
            &t
        );
        if (dist < ((D_8610AD20->f9768 * 0.04f) * 700.0f + 19.2f) * 0.65f * 1.7f) {
            if (t > 0.0f && t < 1.0f && dist < ((D_8610AD20->f9768 * 0.04f) * 700.0f + 19.2f) * 0.65f * 1.7f && t < min_t) {
                min_t = t;
            }
        }
        node = node->next;
    }
    *arg0 = (((x_end - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) * min_t) / 20.0f) - ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
    *arg1 = (((y_end - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) * min_t) / 20.0f) - ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
}
extern void * D_87F119DC;
void func_861023D4(void) {
    if (((((MinigameModelSlot *)D_87F119DC)->unk_10.x > 0.0f) ? ((MinigameModelSlot *)D_87F119DC)->unk_10.x : -((MinigameModelSlot *)D_87F119DC)->unk_10.x) > 15.0f) {
        ((MinigameModelSlot *)D_87F119DC)->unk_10.x = ((((MinigameModelSlot *)D_87F119DC)->unk_10.x > 0.0f) ? 1.0f : -1.0f) * 15.0f;
    }
    if (((MinigameModelSlot *)D_87F119DC)->unk_10.y > 15.0f) {
        ((MinigameModelSlot *)D_87F119DC)->unk_10.y -= D_8610AD20->f9784;
    }
    if (((MinigameModelSlot *)D_87F119DC)->unk_10.y < -15.0f) {
        ((MinigameModelSlot *)D_87F119DC)->unk_10.y += D_8610AD20->f9784;
    }
}

s32 func_86101F60(f32 *, f32 *, s32);
extern void * D_87F119DC;
void func_861024C8(GolbatEntry *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4) {
    arg0->dirX += arg1;
    arg0->dirY += arg2;
    func_86101558(&arg0->dirX, &arg0->dirY);
    if (func_86101F60(&arg1, &arg2, arg4) == 1) {
        func_86101558(&arg1, &arg2);
        arg0->dirX += arg1 * 1.5f;
        arg0->dirY += arg2 * 1.5f;
        func_86101558(&arg0->dirX, &arg0->dirY);
        return;
    }
    if (arg3 > 0.0f) {
        func_861021A8(&arg1, &arg2);
        arg1 += ((arg0->dirX * arg3) / 5.0f) - ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
        arg2 += ((arg0->dirY * arg3) / 5.0f) - ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
        func_86101E04(arg1, arg2, arg4);
        func_861023D4();
        return;
    }
    func_86102C08(arg0, 1);
}

GolbatEntry *func_86102630(GolbatEntry *arg0) {
    GolbatEntry *p = D_8610AD20->entries;
    GolbatEntry *result = NULL;
    s32 best = 0;
    s32 i;

    for (i = 0; i < 4; i++, p++) {
        if (arg0 != p && p->score > best && (p->object->flags & 0x10000000)) {
            best = p->score;
            result = p;
        }
    }
    return result;
}

void func_86102720(GolbatEntry *arg0, void (*arg1)(GolbatEntry *), f32 arg2) {
    GolbatEntry *handle;
    f32 velX;
    f32 velY;

    handle = func_86102630(arg0);
    if (handle != NULL) {
        f32 dy;
        f32 dx;
        velY = 0.0f;
        velX = 0.0f;
        if (func_86101F60(&velX, &velY, 0) == 0) {
            dx = handle->object->model.unk_024.x - arg0->object->model.unk_024.x;
            dy = handle->object->model.unk_024.y - arg0->object->model.unk_024.y;
            func_86101558(&dx, &dy);
            velX += (handle->object->model.unk_024.x +
                     dx * (700.0f * (0.04f * D_8610AD20->f9768)) * arg2) -
                    arg0->object->model.unk_024.x;
            velY += (handle->object->model.unk_024.y +
                     dy * (700.0f * (0.04f * D_8610AD20->f9768)) * arg2) -
                    arg0->object->model.unk_024.y;
            velX = (64.0f * D_8610AD20->f9790) * (velX > 0.0f ? 1.0f : -1.0f);
            ((MinigameModelSlot *)D_87F119DC)->unk_10.x += velX;
            if (velY > 0.0f) {
                ((MinigameModelSlot *)D_87F119DC)->unk_10.y += D_8610AD20->f9784;
            }
            func_861023D4();
        }
    } else {
        arg1(arg0);
    }
}

void func_86102908(GolbatEntry *arg0, void (*arg1)(GolbatEntry *)) {
    GolbatEntry *entry;
    f32 stepX;
    f32 stepY;
    f32 x;
    f32 y;
    MinigameModelSlot *object;

    entry = func_86102630(arg0);
    if (entry != NULL) {
        object = arg0->object;
        x = entry->object->model.unk_024.x - object->model.unk_024.x;
        y = entry->object->model.unk_024.y - object->model.unk_024.y;
        // 0.04f stays a literal: IDO emits its constant-pool word at this
        // function's position in .rodata (0x8610AB30), replacing the .late_rodata
        // word of the original asm file. A named constant is emitted as file-scope
        // data instead (a named f32 also adds a .data copy) and shifts .rodata.
        // FAKE: the comma expression evaluates the 0 and discards it, making
        // IDO emit 700.0f as the second mul.s operand; plain 700.0f scores 80.
        if (((x > 0.0f) ? x : -x) > ((0.04f * D_8610AD20->f9768) * (0, 700.0f)) * 3.0f ||
            ((y > 0.0f) ? y : -y) > ((0.04f * D_8610AD20->f9768) * (0, 700.0f)) * 3.0f) {
            stepX = 0.0f;
            stepY = 0.0f;
            if (func_86101F60(&stepX, &stepY, 0) == 0) {
                stepX = stepX + x;
                stepY = stepY + y;
                if (64.0f * D_8610AD20->f9790 < ((stepX > 0.0f) ? stepX : -stepX)) {
                    stepX = (64.0f * D_8610AD20->f9790) * ((stepX > 0.0f) ? 1.0f : -1.0f);
                }
                ((MinigameModelSlot *)D_87F119DC)->unk_10.x += stepX;
                if (stepY > 0.0f) {
                    ((MinigameModelSlot *)D_87F119DC)->unk_10.y += D_8610AD20->f9784;
                }
                func_861023D4();
            }
        } else {
            arg1(arg0);
        }
    } else {
        arg1(arg0);
    }
}

extern void *D_87F119DC;
void func_86102B30(GolbatEntry *arg0, f32 *arg1, f32 *arg2) {
    *arg1 = arg0->x - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
    *arg2 = arg0->y - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y;
}

void func_86102B64(GolbatEntry *arg0, f32 *arg1, f32 *arg2) {
    f32 temp_fv0;
    f32 temp_fv0_2;

    temp_fv0 = (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x);
    if (temp_fv0 < -158.62593f) {
        *arg1 = -158.62593f - temp_fv0;
    } else {
        *arg1 = arg0->x - temp_fv0;
    }
    temp_fv0_2 = (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y);
    if (temp_fv0_2 < -127.32945f) {
        *arg2 = -127.32945f - temp_fv0_2;
        return;
    }
    if (117.68329f < temp_fv0_2) {
        *arg2 = 117.68329f - temp_fv0_2;
        return;
    }
    *arg2 = arg0->y - temp_fv0_2;
}

/* mkdraft:func_86102C08 begin */
extern void *D_87F119DC;
extern void func_86104B2C();

// Moves the actor by one frame. With arg1 set, the controller delta from func_86101F60 is
// used and func_86102B64 (clamped delta toward the target position at +0x18/+0x1C) only when
// the controller reports no movement; with arg1 clear the clamped delta is always used. The
// delta is applied by func_86101E04 and clamped by func_861023D4. When the target sits within
// 700 * 0.04 * D_8610AD20[0x9768] of the camera position (+0x48/+0x4C) on both axes,
// func_86104B2C picks a new random target and the function returns 1, else 0.

s32 func_86102C08(GolbatEntry *arg0, s32 arg1) {
    f32 x_delta;
    f32 y_delta;
    s32 moved;
    f32 limit;
    f32 temp_fv0;
    f32 temp_fv1;
    f32 temp_fv1_2;
    f32 dx;
    f32 dy;

    moved = 0;
    y_delta = 0.0f;
    x_delta = 0.0f;
    if (arg1 != 0) {
        if (func_86101F60(&x_delta, &y_delta, 0) == 0) {
            func_86102B64(arg0, &x_delta, &y_delta);
        }
    } else {
        func_86102B64(arg0, &x_delta, &y_delta);
    }
    temp_fv0 = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
    temp_fv1 = arg0->x;
    dx = (temp_fv0 < temp_fv1) ? temp_fv1 - temp_fv0 : -(temp_fv1 - temp_fv0);
    // FAKE: the comma expression schedules the 0.04f rodata load before the
    // ((u8 *)&D_8610AD20->f9768) address chain and keeps 700.0f an immediate; diff score 295
    // without it. The same expression appears in func_86105204 in this file.
    limit = (0.04f * D_8610AD20->f9768) * (0, 700.0f);
    if (dx < limit) {
        temp_fv0 = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y;
        temp_fv1_2 = arg0->y;
        dy = (temp_fv0 < temp_fv1_2) ? temp_fv1_2 - temp_fv0 : -(temp_fv1_2 - temp_fv0);
        if (dy < limit) {
            func_86104B2C(arg0);
            moved = 1;
        }
    }
    func_86101E04(x_delta, y_delta, 0);
    func_861023D4();
    return moved;
}
/* mkdraft:func_86102C08 end */

void func_86102D50(GolbatEntry *arg0) {
    f32 x;
    f32 y;
    f32 coefficient;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    s32 enabled;
    MinigameModelSlot *result;
    s32 mode;
    f32 z;
    s32 flags;

    flags = arg0->flags;
    if (flags & 0x100) {
        coefficient = 464.8498f;
    } else if (flags & 0x200) {
        coefficient = 393.1944f;
    } else {
        coefficient = 321.53903f;
    }
    if (flags & 0x800) {
        enabled = 0;
    } else {
        enabled = 1;
    }
    if (flags & 0x10) {
        a = 1.0f;
        b = 0.0f;
        c = 1.0f;
        d = 1.0f;
    } else if (flags & 0x40) {
        a = 1.0f;
        b = 1.0f;
        c = 2.0f;
        d = 1.0f;
    } else if (flags & 0x80) {
        a = 1.0f;
        b = 1.0f;
        c = 1.0f;
        d = 2.0f;
    } else {
        a = 1.0f;
        b = 1.0f;
        c = 1.0f;
        d = 1.0f;
    }
    if (flags & 8) {
        mode = 1;
    } else {
        mode = 0;
    }
    result = func_86101964(coefficient, enabled, a, b, c, d);
    z = func_86101AEC(result, &x, &y);
    func_861024C8(arg0, x, y, z, mode);
}

extern void * D_87F119DC;
s32 func_86102E8C(GolbatEntry *arg0) {
    u16 result = 0;
    f32 before_x = ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
    f32 before_y = ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
    s32 flags = arg0->flags;
    if (flags & 4) { func_86102720(arg0, func_86102D50, 12.0f); }
    else if (flags & 0x2000) { func_86102720(arg0, func_86102D50, 7.0f); }
    else if (flags & 2) { func_86102908(arg0, func_86102D50); }
    else if (flags & 0x1000) { func_86102C08(arg0, 0); }
    else if (flags & 1) { func_86102C08(arg0, 1); }
    else { func_86102D50(arg0); }
    if (((MinigameModelSlot *)D_87F119DC)->unk_10.x < before_x) { result = 0x200; }
    else if (before_x < ((MinigameModelSlot *)D_87F119DC)->unk_10.x) { result = 0x100; }
    if (before_y <= ((MinigameModelSlot *)D_87F119DC)->unk_10.y) {
        if (arg0->state26 & 0x8000) ((MinigameModelSlot *)D_87F119DC)->unk_10.y = before_y;
        else result |= 0x8000;
    }
    return result;
}

void func_86102FF0(void) {
    f32 speed;
    f32 y;
    f32 ratio;

    ModelAnim_SetSpeed(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0x10000);
    if (((MinigameModelSlot *)D_87F119DC)->flags & 0x01000000) {
        ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 4);
        if (ModelAnim_IsFinished((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00)) {
            ((MinigameModelSlot *)D_87F119DC)->flags &= 0xFEFFFFFF;
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 1);
        }
    } else if (((MinigameModelSlot *)D_87F119DC)->flags & 0x80000000) {
        speed = 1.0f;
        if (((MinigameModelSlot *)D_87F119DC)->frames >= 9) {
            ((MinigameModelSlot *)D_87F119DC)->flags &= 0x7FFFFFFF;
        }
        if ((((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_08 >> 16) == 0) {
            func_861000B8(D_87F119DC, 3843);
        }
        y = ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
        if (y > 0.0f) {
            ratio = y / 15.0f;
            speed += 2.0f * ratio;
        }
        ModelAnim_SetSpeed(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), (s32)(speed * 65535.0f));
    } else if (((MinigameModelSlot *)D_87F119DC)->flags & 0x40000000) {
        ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 5);
    } else {
        ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 2);
        if ((((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_08 >> 16) == 0) {
            func_861000B8(D_87F119DC, 3843);
        }
    }
}

void func_86103194(void) {
    GolbatEntry *var_s0;
    s32 var_s1;

    var_s0 = D_8610AD20->entries;
    for (var_s1 = 0; var_s1 != 4; var_s1 += 1) {
        if (var_s0->object != D_87F119DC) {
            func_8610109C(D_87F119DC, var_s0->object);
        }
        var_s0++;
    }
}

extern void * D_87F119DC;
s32 func_8610320C(void) {
    s32 padding;
    s32 pressed;
    f32 movement;
    u16 result;
    u16 buttons;
    ControllerState *controller;

    controller = &D_800CE060[((MinigameModelSlot *)D_87F119DC)->dataIndex];
    result = 0;
    Port_StickClaim(PORT_STICK_XY); // PORT: the stick is read here (analog to digital leaves it alone)
    buttons = controller->buttonsHeld;
    if (buttons & 0x300) {
        movement = (f32)(((buttons & 0x100) > 0) - ((buttons & 0x200) > 0)) * 64.0f;
    } else {
        movement = controller->stickXNorm;
        if (movement > 64.0f) {
            movement = 64.0f;
        }
        if (movement < -64.0f) {
            movement = -64.0f;
        }
    }
    ((MinigameModelSlot *)D_87F119DC)->unk_10.x += movement * D_8610AD20->f9790;
    switch (D_8610AD20->s9780) {
    case 1:
        pressed = controller->buttonsHeld & 0x8000;
        break;
    case 0:
        pressed = controller->buttonsPressed & 0x8000;
        break;
    }
    if (pressed != 0) {
        result = 0x8000;
        ((MinigameModelSlot *)D_87F119DC)->unk_10.y += D_8610AD20->f9784;
    }
    if (movement > 0.0f) {
        result |= 0x100;
    } else if (movement < 0.0f) {
        result |= 0x200;
    }
    return result;
}

extern f32 D_80087E50[];
extern f32 D_80088E50[];
extern void * D_87F119DC;
void func_86103384(void)
{
    u16 angle;
    f32 factor;
    MinigameModelSlot *new_var;
    angle = Math_NextLcg() & 0xFFFF;
    factor = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f;
    factor = (factor + factor) + 0.5f;
    new_var = D_87F119DC;
    if (new_var->frames % 3 == 0) {
        func_87F03884((&D_8610AD20->follow), 1, &new_var->model,
            (factor * (700.0f * (0.04f * D_8610AD20->f9768))) * D_80088E50[angle >> 4],
            (factor * (700.0f * (0.04f * D_8610AD20->f9768))) * D_80087E50[angle >> 4],
            100.0f, angle - 0x3FFF, factor * 0.3f, 8);
    }
}

void func_861034A8(MinigameModelSlot *arg0, s32 arg1) {
    f32 scale;

    arg0->unk_10.x = (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 100.0f;
    arg0->unk_10.y = (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 100.0f;
    arg0->unk_10.z = 0.0f;

    switch (arg1) {
    case 0:
        arg0->model.unk_024.x = 0.0f;
        arg0->model.unk_024.y = 99.6771f;
        break;
    case 1:
        arg0->model.unk_024.x = 160.76952f;
        arg0->model.unk_024.y = 0.0f;
        break;
    case 2:
        arg0->model.unk_024.x = 0.0f;
        arg0->model.unk_024.y = -104.50018f;
        break;
    case 3:
        arg0->model.unk_024.x = -182.20546f;
        arg0->model.unk_024.y = 0.0f;
        break;
    }

    scale = 0.04f;
    arg0->model.unk_024.z = 1200.0f;
    arg0->model.unk_030.x = (D_8610AD20->f9768) * scale;
    arg0->model.unk_030.z = (D_8610AD20->f9768) * scale;
    arg0->model.unk_030.y = (D_8610AD20->f9768) * scale;
    arg0->model.unk_01E.y = 0x3FFF;
}

void func_8610362C(void) {
    s32 ret;
    u16 v;
    S1_unk_D_86002F58_004_000 *obj;
    GolbatEntry *entry;
    f32 angle;
    f32 delta;
    f32 scaled;
    f32 scale;

    entry = &D_8610AD20->entries[((MinigameModelSlot *)D_87F119DC)->dataIndex];
    obj = &((MinigameModelSlot *)D_87F119DC)->model;
    scale = 0.97f;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.x *= scale;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.y *= scale;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.y += D_8610AD20->f97CC;
    if (D_8610AD20->session->unk_2180 != 4 && (((MinigameModelSlot *)D_87F119DC)->flags << 3) < 0) {
        v = ret = func_8610320C();
    } else {
        v = ret = func_86102E8C(&D_8610AD20->entries[((MinigameModelSlot *)D_87F119DC)->dataIndex]);
    }
    if ((s32)v) {} // FAKE: moves the cvt(v) spill temp to retail's stack slot (28(sp)).
    if (ret & 0x8000) {
        func_86100E20(D_87F119DC, 0x80000000);
    }
    if (((MinigameModelSlot *)D_87F119DC)->flags & 0x40000000) {
        if (((MinigameModelSlot *)D_87F119DC)->frames >= 0x1A) {
            ((MinigameModelSlot *)D_87F119DC)->flags &= ~0x40000000;
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = -0xA1;
        } else {
            obj->unk_01E.y = 0x3FFF;
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.r = 0xFF;
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.g = 0xFF;
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.b = 0xFF;
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a -= 0x2F;
            func_86103384();
        }
    } else {
        angle = (f32)obj->unk_01E.y * 0.005493248f;
        delta = 0.0f;
        if (angle < 0.0f) {
            angle += 360.0f;
        }
        if ((v & 0x100) != 0) {
            entry->facing = 0;
        } else if ((v & 0x200) != 0) {
            entry->facing = 1;
        } else {
            f32 x = ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
            if (((x > 0.0f) ? x : -x) < 1.0f) {
                entry->facing = 0;
            }
        }
        if (entry->facing == 0) {
            delta = (0.0f <= angle && angle <= 280.0f) ? (90.0f - angle) : (450.0f - angle);
        } else if (entry->facing == 1) {
            delta = (100.0f <= angle || 360.0f <= angle) ? (270.0f - angle) : (-90.0f - angle);
        }
        angle += delta * 0.15f;
        scaled = angle * 182.04167f;
        if (scaled >= 0.0f) {
            obj->unk_01E.y = (s16)(scaled + 0.5f);
        } else {
            obj->unk_01E.y = (s16)(scaled - 0.5f);
        }
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a >= 8) {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a -= 7;
        } else {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a = 0;
        }
        scaled = sqrtf(((MinigameModelSlot *)D_87F119DC)->unk_10.z * ((MinigameModelSlot *)D_87F119DC)->unk_10.z + (((MinigameModelSlot *)D_87F119DC)->unk_10.y * ((MinigameModelSlot *)D_87F119DC)->unk_10.y + ((MinigameModelSlot *)D_87F119DC)->unk_10.x * ((MinigameModelSlot *)D_87F119DC)->unk_10.x));
        if (sqrtf(450.0f) * 0.7f < scaled) {
            ((MinigameModelSlot *)D_87F119DC)->flags |= 0x20000;
            switch (((MinigameModelSlot *)D_87F119DC)->dataIndex) {
            case 0:
                ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = 0xC8C8FFD2;
                break;
            case 1:
                ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = 0x96DC96BE;
                break;
            case 2:
                ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = 0xFF9696BE;
                break;
            case 3:
                ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = 0xFFFF64BE;
                break;
            }
        } else {
            if (((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a > 0x40) {
                ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a -= 0x40;
            }
            ((MinigameModelSlot *)D_87F119DC)->flags &= ~0x20000;
        }
    }
    obj->unk_024.x += ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
    obj->unk_024.y += ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
    obj->unk_024.z += ((MinigameModelSlot *)D_87F119DC)->unk_10.z;
    func_86103194();
    func_86100DA8(D_87F119DC);
    func_86100BE0(D_87F119DC);
    func_86102FF0();
    entry->state26 = (s32)v;
}

extern void * D_87F119DC;
void func_86103B74(void) {
    S1_unk_D_86002F58_004_000 *temp_v1 = &((MinigameModelSlot *)D_87F119DC)->model;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.y += D_8610AD20->f97CC;
    func_86100DA8(D_87F119DC);
    { f32 scale = 0.97f;
      temp_v1->unk_024.x += ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
      temp_v1->unk_024.y += ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
      temp_v1->unk_024.z += ((MinigameModelSlot *)D_87F119DC)->unk_10.z;
      ((MinigameModelSlot *)D_87F119DC)->unk_10.x *= scale;
      ((MinigameModelSlot *)D_87F119DC)->unk_10.y *= scale;
      ((MinigameModelSlot *)D_87F119DC)->unk_10.z *= scale;
    }
}

void func_86103C48(void) {
    extern void ModelAnim_SetAnimation(void *, s32);
    f32 random;
    S1_unk_D_86002F58_004_000 *model;
    GolbatEntry *node;
    s32 duration;
    MinigamePlayerBadge *badge;
    MinigameModelSlot *badgeSlot;
    f32 x_delta;
    f32 y_delta;

    model = &((MinigameModelSlot *)D_87F119DC)->model;
    node = &D_8610AD20->entries[((MinigameModelSlot *)D_87F119DC)->dataIndex];
    ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.a = 0;
    func_86103B74();
    if (((MinigameModelSlot *)D_87F119DC)->flags & 0x400000) {
        f32 scale;
        badge = &D_8610AD20->badges.badges[((MinigameModelSlot *)D_87F119DC)->dataIndex];
        badge->offset.y += (700.0f * (0.04f * D_8610AD20->f9768)) * 0.015f;
        duration = (((MinigameModelSlot *)D_87F119DC)->flags & 0x100000) ? 30 : 15;
        if (((MinigameModelSlot *)D_87F119DC)->frames < 3 || ((MinigameModelSlot *)D_87F119DC)->unk_10.x > 0.0) {
            ((MinigameModelSlot *)D_87F119DC)->unk_10.x -= 64.0f * (0.025f + (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 0.05f);
        }
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y < -104.5001831f) {
            ((MinigameModelSlot *)D_87F119DC)->unk_10.y += (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 9.0f;
        } else {
            random = -D_8610AD20->f97CC;
            if (((MinigameModelSlot *)D_87F119DC)->unk_10.y < random) ((MinigameModelSlot *)D_87F119DC)->unk_10.y = random;
        }
        random = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += ((random + random - 1.0f) * (700.0f * (0.04f * D_8610AD20->f9768))) * 0.1f;
        random = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y += ((random + random - 1.0f) * (700.0f * (0.04f * D_8610AD20->f9768))) * 0.1f;
        func_86100DA8(D_87F119DC);
        scale = 0.04f;
        scale *= D_8610AD20->f9768;
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_030.x < scale * 1.25f) {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x += scale * 0.1f;
            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z = ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x;
            badge = &D_8610AD20->badges.badges[((MinigameModelSlot *)D_87F119DC)->dataIndex];
            badge->offset.x = 0.0f;
            scale = 0.04f;
            scale *= D_8610AD20->f9768;
            badge->offset.y = ((((MinigameModelSlot *)D_87F119DC)->model.unk_030.x / scale) * (700.0f * scale)) * 1.9f;
            badge->offset.z = 0.0f;
        }
        if (duration < ((MinigameModelSlot *)D_87F119DC)->frames) {
            ((MinigameModelSlot *)D_87F119DC)->flags &= ~0x400000;
            if (((MinigameModelSlot *)D_87F119DC)->flags & 0x100000) {
                ModelAnim_SetAnimation(model, 6);
                ModelAnim_SetFrame((u8 *)model, Math_NextLcg() % 26);
            }
        }
        model->unk_01E.y = 16383;
    } else if ((((MinigameModelSlot *)D_87F119DC)->flags & 0x100000) && !(((MinigameModelSlot *)D_87F119DC)->flags & 0x800000)) {
        func_86102B30(node, &x_delta, &y_delta);
        x_delta *= 0.025f;
        y_delta *= 0.025f;
        if ((((((MinigameModelSlot *)D_87F119DC)->model.unk_024.x < node->x) ? (node->x - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) : -(node->x - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x)) < ((0.04f * D_8610AD20->f9768) * (0, 700.0f)) * 4.0f)
         && (((((MinigameModelSlot *)D_87F119DC)->model.unk_024.y < node->y) ? (node->y - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) : -(node->y - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y)) < ((0.04f * D_8610AD20->f9768) * (0, 700.0f)) * 4.0f)) {
            func_86104BEC(node);
        }
        if (64.0f * D_8610AD20->f9790 < ((x_delta > 0.0f) ? x_delta : -x_delta)) x_delta = (64.0f * D_8610AD20->f9790) * ((x_delta > 0.0f) ? 1.0f : -1.0f);
        ((MinigameModelSlot *)D_87F119DC)->unk_10.x += x_delta;
        if (9.0f < ((y_delta > 0.0f) ? y_delta : -y_delta)) y_delta = ((y_delta > 0.0f) ? 1.0f : -1.0f) * 9.0f;
        ((MinigameModelSlot *)D_87F119DC)->unk_10.y += y_delta;
        ((MinigameModelSlot *)D_87F119DC)->unk_10.y -= D_8610AD20->f97CC;
    } else {
        badgeSlot = &D_8610AD20->badges.slots[((MinigameModelSlot *)D_87F119DC)->dataIndex];
        badgeSlot->flags |= 0x10000000;
        ModelAnim_SetSpeed((u8 *)model, 65536);
        random = D_8610AD20->f97CC;
        ((MinigameModelSlot *)D_87F119DC)->unk_10.y += random + random;
        if (((MinigameModelSlot *)D_87F119DC)->flags & 0x200000) {
            if (-192.9234314f < model->unk_024.y) model->unk_024.y = -192.9234314f;
            ((MinigameModelSlot *)D_87F119DC)->unk_10.x *= 0.7f;
        } else if (model->unk_024.y < -192.9234314f) {
            model->unk_024.y = -192.9234314f;
            if (!(((MinigameModelSlot *)D_87F119DC)->flags & 0x200000)) {
                ((MinigameModelSlot *)D_87F119DC)->flags |= 0x200000;
                model->unk_01E.y = (s16)(Math_NextLcg() & 0xFFFF);
            }
            ModelAnim_SetAnimation(model, 9);
            ((s16 *)model->unk_040.unk_04)[3] = 49;
        } else {
            ModelAnim_SetAnimation(model, 8);
            if (ModelAnim_IsFinished(model)) ModelAnim_SetFrame((u8 *)model, 14);
        }
        func_86100874();
    }
    func_86103194();
    if (((MinigameModelSlot *)D_87F119DC)->flags & 0x500000) func_86100BE0(D_87F119DC);
    else func_86100CFC(D_87F119DC);
}
/* mkdraft:func_861044EC begin */
extern void * D_87F119DC;

s32 func_861044EC(GolbatEntry *arg0) {
    f32 x_delta;
    f32 y_delta;
    s32 result;
    f32 delta;
    f32 limit;
    f32 angle;
    f32 scaled;

    result = 0;
    delta = (arg0->x > ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) ? (arg0->x - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) : -(arg0->x - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x);
    // FAKE: `(0, 700.0f)` is the comma operator: it evaluates to 700.0f and emits nothing, but
    // it forces IDO to compute the 0.04f*D[0x9768] product first and pass it to mul.s as the
    // multiplier (without it: differ 565 / 184).
    limit = (0.04f * D_8610AD20->f9768) * (0, 700.0f);
    if ((delta < limit)
        && (((arg0->y > ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) ? (arg0->y - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) : -(arg0->y - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y)) < limit)
        && (((((MinigameModelSlot *)D_87F119DC)->unk_10.z > 0.0f) ? ((MinigameModelSlot *)D_87F119DC)->unk_10.z : -((MinigameModelSlot *)D_87F119DC)->unk_10.z) < (limit * 0.25f))) {
        ((MinigameModelSlot *)D_87F119DC)->unk_10.z = 0.0f;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z = 0.0f;
        func_86102B30(arg0, &x_delta, &y_delta);
        func_86101E04(x_delta, y_delta, 0);
        func_861023D4();
        func_86103B74();
        angle = (f32)((MinigameModelSlot *)D_87F119DC)->model.unk_01E.y * 0.005493248f;
        if (((angle > 90.0f) ? (angle - 90.0f) : -(angle - 90.0f)) < 5.0f) {
            result = 1;
            ((MinigameModelSlot *)D_87F119DC)->model.unk_01E.y = 0x3FFF;
        } else {
            delta = ((angle >= 0.0f) && (angle <= 280.0f)) ? (90.0f - angle) : (450.0f - angle);
            angle += delta * 0.075f;
            scaled = angle * 182.04167f;
            if (scaled >= 0.0f) {
                ((MinigameModelSlot *)D_87F119DC)->model.unk_01E.y = (s16)(scaled + 0.5f);
            } else {
                ((MinigameModelSlot *)D_87F119DC)->model.unk_01E.y = (s16)(scaled - 0.5f);
            }
        }
    } else {
        func_86102B30(arg0, &x_delta, &y_delta);
        ((MinigameModelSlot *)D_87F119DC)->model.unk_01E.y = MathUtil_Atan2s(((MinigameModelSlot *)D_87F119DC)->unk_10.z, ((MinigameModelSlot *)D_87F119DC)->unk_10.x);
        func_86101E04(x_delta, y_delta, 0);
        func_861023D4();
        ((MinigameModelSlot *)D_87F119DC)->unk_10.z = (arg0->z - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z) * 0.05f;
        func_86103B74();
    }
    func_86102FF0();
    return result;
}
/* mkdraft:func_861044EC end */

void func_861047CC(MinigameModelSlot *arg0) {
    MinigamePlayerBadge *a;
    MinigameModelSlot *b;
    MinigamePlayerBadge *c;
    MinigameModelSlot *d;
    MinigamePlayerBadge *modelEntry;

    d = &D_8610AD20->badges.slots[arg0->dataIndex];
    d->flags &= 0xEFFFFFFF;
    modelEntry = &D_8610AD20->badges.badges[arg0->dataIndex];
    modelEntry->anchor = &arg0->model;
    a = &D_8610AD20->badges.badges[arg0->dataIndex];
    a->offset.x = 0.0f;
    a->offset.y = D_8610AD20->f9768 * 0.04f * 700.0f * 1.9f;
    a->offset.z = 0.0f;
    b = &D_8610AD20->badges.slots[arg0->dataIndex];
    b->model.unk_030.x = 1.75f;
    b->model.unk_030.y = 1.75f;
    b->model.unk_030.z = 1.75f;
    c = &D_8610AD20->badges.badges[arg0->dataIndex];
    c->color[0] = 0xFF;
    c->color[1] = 0xFF;
    c->color[2] = 0xFF;
    c->color[3] = 0xC8;
}

extern void func_86104B2C();
void func_861048FC(GolbatEntry *p) {
    MinigameModelSlot *sp1C;
    sp1C = p->object;
    func_86104B2C(p);
    sp1C->unk_10.z = 0;
    sp1C->unk_10.y = 0;
    sp1C->flags |= 0x02000000;
    sp1C->unk_10.x = 0;
    sp1C->model.unk_024.z = 0;
}

void func_86104948(void) {
    s32 var_s1;
    GolbatEntry *var_s0;
    var_s0 = D_8610AD20->entries;
    for (var_s1 = 0; var_s1 != 4; var_s1 += 1) {
        if (!(var_s0->object->flags & 0x02000000)) {
            func_861048FC(var_s0);
        }
        var_s0++;
    }
}


void func_861049C0(void) {
    GolbatEntry *sp1C;

    if (!(((MinigameModelSlot *)D_87F119DC)->flags & 0x02000000)) {
        sp1C = &D_8610AD20->entries[((MinigameModelSlot *)D_87F119DC)->dataIndex];
        if (func_861044EC(sp1C) != 0) {
            func_861048FC(sp1C);
        }
    }
}

void func_861049C0_padding(void) {}

void func_86104A3C(void) {
    switch (D_8610AD20->state) {
    case 3:
        func_861049C0();
        func_86102FF0();
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x =
            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y =
            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z = D_8610AD20->f9768 * 0.04f;
        break;
    case 4:
        func_8610362C();
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x =
            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y =
            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z = D_8610AD20->f9768 * 0.04f;
        break;
    case 5:
    case 6:
    case 7:
        func_86103C48();
        break;
    }
}

void func_86104B2C(GolbatEntry *arg0) {
    arg0->x = (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 480.164978f + -158.6259308f;
    arg0->y = (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 245.0127411f + -127.3294525f;
    arg0->z = 0.0f;
}

void func_86104BEC(GolbatEntry *arg0) {
    arg0->x = (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 685.9499512f + -364.4109192f;
    arg0->y = (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 122.5063705f + -63.66472626f;
    arg0->z = 0.0f;
}

void func_86104CAC(void) {
    GolbatEntry *entry;
    MinigameModelSlot *record;
    S1_unk_D_86002F58_004_000 *model;
    s32 i;
    for (i = 0; i != 4; i++) {
        record = func_87F025B8(&D_8610AD20->pool1, func_86104A3C);
        if (record != NULL) {
            entry = &D_8610AD20->entries[i];
            record->dataIndex = i;
            func_861034A8(record, i);
            model = &record->model;
            ModelRenderer_ClearDisplayObject(model);
            Model_InitDisplayObject((u8 *)model, 0, -1, D_8610AD20->model6CC[i]);
            ModelAnim_SetAnimation(model, 2);
            ModelAnim_SetFrame((u8 *)model, (s16)(Math_NextLcg() % 10));
            entry->object = record;
            if ((D_8610AD20->session->unk_2182 & (1 << i)) != 0) {
                record->flags |= 0x10000000;
            } else {
                entry->object->flags |= 0x20000000;
                entry->flags = 4096;
            }
            entry->object->flags |= 0x10000;
            entry->score = 0;
            entry->unk_28 = 0;
            entry->dirX = (Math_NextLcg() % 201) / 100.0f - 1.0f;
            entry->dirY = (Math_NextLcg() % 201) / 100.0f - 1.0f;
            entry->dirZ = 0.0f;
            if (entry->dirX == 0.0f && entry->dirY == 0.0f && entry->dirZ == 0.0f) {
                entry->dirX = 1.0f;
                entry->dirY = 0.0f;
            } else {
                Vec3f_Normalize(&entry->dirX);
            }
            entry->x = -160.769516f - (D_8610AD20->f9768 * 0.04f * 700.0f * 4) * (i % 2);
            entry->z = 0.0f;
            entry->y = 199.3542023f - (i + 1) * 81.6709137f;
            entry->facing = 0;
            func_861047CC(entry->object);
            func_86109EAC(&D_8610AD20->glowPool, i, record);
        }
    }
}

void func_86105008(void) {
    s32 var_s1;
    for (var_s1 = 0; var_s1 != 4; var_s1 += 1) {
        func_87F026E8(&D_8610AD20->pool0, &D_8610AD20->slots0[var_s1]);
    }
}

void func_86105070(MinigameModelSlot *arg0, GolbatEntry *arg1) {
    f32 random;
    random = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f;
    arg1->x = random + random - 1.0f;
    random = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f;
    arg1->y = random + random - 1.0f;
    random = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f;
    arg1->z = random + 2.0f;
    func_87D005E8(&arg1->x, &arg1->y, &arg1->z);
    arg1->x *= 500.0f;
    arg1->y *= 500.0f;
    arg1->z *= 1000.0f;
}

void func_8610519C(void) {
    (((MinigameModelSlot *)D_87F119DC)->unk_10.x) = (f32) D_80087E50[(s32) (((((MinigameModelSlot *)D_87F119DC)->frames) * 0xFF) & 0xFFFF) >> 4];
    (((MinigameModelSlot *)D_87F119DC)->model.unk_01E.y) = MathUtil_Atan2s((((MinigameModelSlot *)D_87F119DC)->unk_10.z), (((MinigameModelSlot *)D_87F119DC)->unk_10.x));
}

extern void Audio_PlaySoundForPlayer(u16, u8, void *); // PORT: the N64 passed the data pointer in a2 to func_800277C4, which the host build reads as a third argument
extern void *D_87F119DC;
void func_86105204(void) {
    GolbatEntry *target;
    Vec3f delta;
    s8 data[2];
    f32 limit;
    f32 dz;

    target = ((MinigameModelSlot *)D_87F119DC)->data;
    delta.x = target->x - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
    delta.z = target->z - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z;
    // func_86101558 normalizes the x/z direction toward the target position.
    func_86101558(&delta.x, &delta.z);
    delta.z *= 6.0f;
    if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y < target->y) {
        delta.y = 5.0f;
    } else {
        delta.y = 0.0f;
    }
    // Steer the actor's velocity (+0x10): the y bias of -1.0f sinks it when the
    // target is not above, and the position (+0x48) follows the new velocity.
    ((MinigameModelSlot *)D_87F119DC)->unk_10.x += delta.x;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.y += delta.y - 1.0f;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.z += delta.z;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_01E.y = MathUtil_Atan2s(((MinigameModelSlot *)D_87F119DC)->unk_10.z, ((MinigameModelSlot *)D_87F119DC)->unk_10.x);
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y += ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z += ((MinigameModelSlot *)D_87F119DC)->unk_10.z;
    dz = (target->x > ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) ? (target->x - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) : -(target->x - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x);
    // FAKE: the comma expression schedules the 0.04f load before the address
    // chain of ((u8 *)&D_8610AD20->f9768); diff score 290 without it.
    limit = (0.04f * D_8610AD20->f9768) * (0, 700.0f) * 10.0f;
    if (dz < limit) {
        if (((target->y > ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) ? (target->y - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) : -(target->y - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y)) < limit) {
            dz = (target->z > ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z) ? (target->z - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z) : -(target->z - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z);
            if (dz < limit) {
                func_86105070(D_87F119DC, target);
            }
        }
    }
    if ((((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_08 >> 16) == 0) {
        data[1] = 0;
        data[0] = 0;
        // The second argument is the record's index in the ((u8 *)&D_8610AD20->entries) array.
        Audio_PlaySoundForPlayer(0xF03, (s32)(target - D_8610AD20->entries) & 0xFF, data);
    }
}

void func_861054B0(void) {
    s32 temp_v0;
    temp_v0 = D_8610AD20->state;
    switch (temp_v0) {
    case 1:
        func_8610519C();
        return;
    case 2:
        func_86105204();
        return;
    }
}

// PORT: func_87F025B8 is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void ModelAnim_SetAnimation(void *, s32);

void func_86105508(void) {
    GolbatEntry *entry;
    MinigameModelSlot *record;
    s32 var_s2;
    s32 var_v1;

    for (var_s2 = 0; var_s2 < 4; var_s2++) {
        record = func_87F025B8(&D_8610AD20->pool0, func_861054B0);
        if (record != NULL) {
            // The record of the entry array this slot belongs to.
            entry = &D_8610AD20->entries[var_s2];
            // The +0x6CC table holds this record's model id.
            ModelRenderer_ClearDisplayObject(&record->model);
            Model_InitDisplayObject((u8 *)&record->model, 0, -1, D_8610AD20->model6CC[var_s2]);
            ModelAnim_SetAnimation(&record->model, 2);
            ModelAnim_SetFrame((u8 *)&record->model, (s16)(Math_NextLcg() % 10));
            func_87F06430(&record->model.unk_024.x, var_s2);
            record->model.unk_030.z = 0.025f;
            record->model.unk_030.y = 0.025f;
            record->model.unk_030.x = 0.025f;
            var_v1 = Math_NextLcg() % 257;
            record->frames = var_v1;
            record->unk_10.x = (f32)D_80087E50[(s32)((var_v1 * 0xFF) & 0xFFFF) >> 4];
            record->unk_10.z = 1.0f;
            record->model.unk_01E.y = MathUtil_Atan2s(record->unk_10.z, record->unk_10.x);
            record->data = entry;
            func_86105070(record, entry);
        }
    }
}

void func_861056C0(GolbatEntry *arg0, MinigameModelSlot *arg1) {
    s32 i;
    f32 diff[3];
    f32 dist;
    MinigameModelSlot *s2;
    s32 s1;

    s2 = arg0->object;
    if ((s2->flags << 1) < 0) {
        return;
    }

    Vec3f_Subtract((Vec3f *)diff, (Vec3f *)&s2->model.unk_024, (Vec3f *)&arg1->model.unk_024);
    dist = sqrtf(diff[2] * diff[2] + (diff[1] * diff[1] + diff[0] * diff[0]));
    if (!(dist < (((D_8610AD20->f9768 * 0.04f) * 700.0f + 19.2f) * 0.65f))) {
        return;
    }

    arg1->flags |= 0x10000000;
    arg1->frames = 0;
    func_87F03884(&D_8610AD20->follow, 0, &arg1->model, 7.0f, -17.0f, 0.0f, 0, 3.7f, 15);

    if (dist != 0.0f) {
        diff[0] /= dist;
        diff[1] /= dist;
        diff[2] /= dist;
    } else {
        diff[1] = -1.0f;
    }

    s2->unk_10.x += diff[0] * D_8610AD20->f97A8;
    s2->unk_10.y += diff[1] * D_8610AD20->f97A8;
    s2->unk_10.z += diff[2] * D_8610AD20->f97A8;

    s1 = D_8610AD20->f97C0 * (f32)(arg0->score + 1);
    if (s1 == 0) {
        s1 = 1;
    }

    for (i = 0; i < s1; i++) {
        func_86100F1C(s2, arg0, 0);
    }

    func_86100E20(s2, 0x40000000);
    func_861000B8(s2, 0xF02);
}

void func_86105928(MinigameModelSlot *arg0) {
    f32 zero;
    f32 value;
    zero = 0.0f;
    value = 0.6400000453f;
    arg0->unk_10.x = zero;
    arg0->unk_10.y = zero;
    arg0->unk_10.z = zero;
    arg0->model.unk_030.z = value;
    arg0->model.unk_030.y = value;
    arg0->model.unk_030.x = value;
}

void func_86105950(void) {
    GolbatDrift *record;
    GolbatEntry *pool;
    s32 i;

    pool = D_8610AD20->entries;
    record = ((MinigameModelSlot *)D_87F119DC)->data;
    record->counter += 1;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += D_8610AD20->f9774;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y = record->y + (__sinf((f32)record->counter * 0.2094395012f) * 10.0f);
    for (i = 0; i < 4; i++) {
        func_861056C0(pool, D_87F119DC);
        pool++;
    }
    if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x < -464.8497925f) {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
    if (((MinigameModelSlot *)D_87F119DC)->flags & 0x10000000) {
        if (((MinigameModelSlot *)D_87F119DC)->frames >= 16) {
            ((MinigameModelSlot *)D_87F119DC)->flags &= 0xEFFFFFFF;
        }
        if ((((MinigameModelSlot *)D_87F119DC)->frames % 3) != 0) {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = 159;
        } else {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = -97;
        }
    } else {
        ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = -256;
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx * D_800D0510;
void func_86105AD8(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameModelSlot *temp_v0;
    s32 *countPtr;
    s32 divisor;
    s32 idx;

    if (arg0 == 5) {
        context = D_8009491C;
        temp_v0 = (MinigameModelSlot *)context->unk_000.unk_14;
        countPtr = temp_v0->data;
        if (temp_v0->flags & 0x10000000) {
            divisor = 1;
        } else {
            divisor = 3;
        }
        idx = (*countPtr % (divisor * 8)) / divisor;
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(0x45, D_8610A0D0[idx])));
        gSPDisplayList(D_800D0510++, D_8610A970);
        GeoRender_ApplyMaterialState();
    }
}

// PORT: func_87F025B8 is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
void func_86105C30(f32 arg0) {
    MinigameModelSlot *obj;
    GolbatDrift *data;

    obj = func_87F025B8(&D_8610AD20->pool2, (void *)func_86105950);
    if (obj != NULL) {
        data = obj->data;
        obj->model.unk_000.unk_14 = (intptr_t)obj;
        func_86105928(obj);
        obj->model.unk_024.x = 464.8497925f;
        obj->model.unk_024.y = arg0;
        obj->model.unk_024.z = 0.0f;
        data->counter = 0;
        data->y = arg0;
        ModelRenderer_ClearDisplayObject(&obj->model);
        Model_InitDisplayObject((u8 *)&obj->model, 0, -1, D_8610AD20->geo6C4);
    }
}

void func_86105CD8(void) {
    struct StageContext {
        u8 pad0[0x708];
        s32 flag708;
        u8 gap708[0x188];
        s32 flag894;
        u8 gap894[0x188];
        s32 flagA20;
        u8 gapA20[0x188];
        s32 flagBAC;
        u8 gapBAC[0x8368];
        s32 unk8F18;
        u8 gap8F18[0x858];
        f32 unk9774;
        u8 gap9774[0x3C];
        s32 unk97B4;
        u8 gap97B4[0x21];
        u8 unk97D9;
    };
    // One of four 0x18C-byte entries starting at D_8610AD20->slots1; the field at +0xC
    // is the flag word cleared below.
    struct Rec {
        u8 pad[0xC];
        s32 flag;
        u8 rest[0x17C];
    };
    s32 *state;
    f32 limit;
    f32 pos;
    // FAKE: unused word keeps the five-slot frame (0x30) and period at 0x1C.
    s32 unused0;
    s32 period;
    s32 i;
    struct Rec *rec;
    limit = 864.0f;
    state = ((MinigameModelSlot *)D_87F119DC)->data;
    if (*state == *(u8 *)((u8 *)&D_8610A10C + 2)) {
        pos = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
        if (pos < limit * 0.95f) {
            D_8610AD20->u97D9 &= 0x7F;
            pos = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
        }
        if (pos < 10.0f) {
            D_8610AD20->f9774 = 0.0f;
        }
        if (D_8610AD20->f9774 != 0.0f) {
            period = (s32)((10.0f - ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) /
                           (D_8610AD20->f9774 * 0.5f)) * 2;
            if (Display_GetRefreshRate() == period || period == Display_GetRefreshRate() * 2 ||
                period == Display_GetRefreshRate() * 3) {
                Audio_PlayDefaultSound(0xCF00);
            }
            // FAKE: the dead D_8610AD20 * 0 operand steers IDO's coloring of the
            // address web; `period == 0` scores 135 instead of 0.
            if (period == 0) {
                Audio_PlayDefaultSound(0xCF06);
            }
        }
    }
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x +=
        D_8610AD20->f9774 * 0.5f;
    pos = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
    if (pos < -limit) {
        // FAKE: the leading (0, pos) comma expression steers IDO's temp coloring;
        // plain `pos + (limit + limit)` scores 10 instead of 0.
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x = (0, pos) + (limit + limit);
        if (D_8610AD20->f97B4 < 0) {
            if (D_8610AD20->unk_8F18 == 0) {
                *state = *(u8 *)((u8 *)&D_8610A10C + 1);
                D_8610AD20->unk_8F18 = 1;
            } else {
                *state = *(u8 *)((u8 *)&D_8610A10C + 2);
                func_861072AC(limit * 1.35f);
                for (i = 0; i < 4; i++) {
                    D_8610AD20->slots1[i].flags &= 0xFFFEFFFF;
                }
            }
        }
    }
}
/* mkdraft:func_86105CD8 end */

extern Gfx *D_800D0510;
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_86105F68(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    s32 *temp_v0;
    if (arg0 == 5) {
        context = D_8009491C;
        temp_v0 = (s32 *)context->unk_000.unk_14;
        gDPPipeSync(D_800D0510++);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(0xDD, *temp_v0)));
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        gSPDisplayList(D_800D0510++, D_8610AD20->displayList6E0);
        GeoRender_ApplyMaterialState();
    }
}

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
void func_86106044(f32 arg0) {
    MinigameModelSlot *obj;
    s32 *data;

    obj = func_87F025B8(&D_8610AD20->pool4, (void *)func_86105CD8);
    if (obj != NULL) {
        data = obj->data;
        obj->model.unk_000.unk_14 = (intptr_t)data;
        obj->model.unk_024.x = arg0;
        obj->model.unk_024.z = -100.0f;
        obj->model.unk_024.y = 0.0f;
        obj->model.unk_030.x = 3.375f;
        obj->model.unk_030.y = 3.375f;
        obj->model.unk_030.z = 3.375f;
        ModelRenderer_ClearDisplayObject(&obj->model);
        Model_InitDisplayObject((u8 *)&obj->model, 0, -1, D_8610AD20->geo6C8);
        *data = D_8610A10C;
    }
}

s32 func_861060F8(MinigameModelSlot *arg0, MinigameModelSlot *arg1) {
    f32 temp_fa0;
    f32 temp_fv0;
    f32 temp_fv0_2;
    f32 temp_fv1;
    f32 temp_fv1_2;
    f32 temp_fa1;
    f32 var_fa0;
    f32 var_fa1;

    temp_fv0 = arg1->model.unk_024.x;
    temp_fv1 = arg0->model.unk_024.x;
    var_fa0 = (temp_fv0 < temp_fv1) ? (temp_fv1 - temp_fv0) : -(temp_fv1 - temp_fv0);
    temp_fv0_2 = ((0.04f * D_8610AD20->f9768) * (0, 700.0f)) + 30.0f;
    return ((var_fa0 < temp_fv0_2) && (
        temp_fv1_2 = arg1->model.unk_024.y,
        temp_fa1 = arg0->model.unk_024.y,
        var_fa1 = (temp_fv1_2 < temp_fa1) ? (temp_fa1 - temp_fv1_2) : -(temp_fa1 - temp_fv1_2),
        var_fa1 < temp_fv0_2)) ? 1 : 0;
}
void func_861061B0(s32 arg0) {
    /* Typed views of D_8610AD20 and D_87F119DC. Member access is load-bearing
     * for codegen: the offset load becomes the second operand of the target's
     * add.s, while the file's usual *(f32 *) pointer casts put it first. */
    typedef struct {
        u8 pad[0x9768];
        f32 scale;
        u8 unk_976C[8];
        f32 unk_9774;
    } Context861061B0;
    typedef struct {
        u8 pad[0x48];
        f32 x;
        f32 y;
        f32 z;
    } Object861061B0;
    u32 rand0;
    u32 rand1;
    u32 rand2;
    u32 rand3;
    MinigameModelSlot *obj;
    MinigameTwinkle *state;
    MinigameTwinkle *color;
    MinigameTwinkle *color2;
    s32 i;

    for (i = 0; i != 5; i++) {
        rand0 = Math_NextLcg();
        rand1 = Math_NextLcg();
        rand2 = Math_NextLcg();
        rand3 = Math_NextLcg();
        obj = func_87F0328C(&D_8610AD20->twinkle, // PORT: TODO the context blob still has N64 layout
                            0,
                            ((2.0f * (Port_IdoU32ToF32(rand0) / 4294967296.0f)) - 1.0f) * (700.0f * (0.04f * D_8610AD20->f9768)) + ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x,
                            ((2.0f * (Port_IdoU32ToF32(rand1) / 4294967296.0f)) - 1.0f) * (700.0f * (0.04f * D_8610AD20->f9768)) + ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y,
                            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z,
                            (Port_IdoU32ToF32(rand2) / 4294967296.0f) + 1.0f,
                            (rand3 & 0xF) + 0xA);
        if (obj != NULL) {
            state = obj->data;
            obj->unk_10.x = ((2.0f * (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f)) - 1.0f) * 3.0f + D_8610AD20->f9774;
            obj->unk_10.y = (2.0f * (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f)) * 7.5f + 1.0f;
            obj->unk_10.z = 0.0f;
            state->damping = 1.0f;
            color = obj->data;
            color->velocity[0] = 0.0f;
            color->velocity[1] = -0.98f;
            color->velocity[2] = 0.0f;
            switch (arg0) {
            case 0:
                color2 = obj->data;
                color2->environment[0] = 0xC8;
                color2->environment[1] = 0xC8;
                color2->environment[2] = 0xFF;
                color2->environment[3] = 0xFF;
                color2->primitive[0] = 0;
                color2->primitive[1] = 0;
                color2->primitive[2] = 0xFF;
                color2->primitive[3] = 0xFF;
                break;
            case 1:
                color2 = obj->data;
                color2->environment[0] = 0xC8;
                color2->environment[1] = 0xFF;
                color2->environment[2] = 0xC8;
                color2->environment[3] = 0xFF;
                color2->primitive[0] = 0;
                color2->primitive[1] = 0xFF;
                color2->primitive[2] = 0;
                color2->primitive[3] = 0xFF;
                break;
            case 2:
                color2 = obj->data;
                color2->environment[0] = 0xFF;
                color2->environment[1] = 0xC8;
                color2->environment[2] = 0xC8;
                color2->environment[3] = 0xFF;
                color2->primitive[0] = 0xFF;
                color2->primitive[1] = 0;
                color2->primitive[2] = 0;
                color2->primitive[3] = 0xFF;
                break;
            case 3:
                color2 = obj->data;
                color2->environment[0] = 0xFF;
                color2->environment[1] = 0xFF;
                color2->environment[2] = 0xC8;
                color2->environment[3] = 0xFF;
                color2->primitive[0] = 0xFF;
                color2->primitive[1] = 0xFF;
                color2->primitive[2] = 0;
                color2->primitive[3] = 0xFF;
                break;
            }
        }
    }
}

s32 func_86106504(void *arg0)
{
  s32 next; // FAKE: unused local preserves the original stack frame.
  s32 i;
  s32 result;
  MinigameModelSlot *other;
  GolbatEntry *entry;
  entry = D_8610AD20->entries;
  result = 0;
 i = 0; do {
    other = entry->object;
    if (((!(other->flags & 0x200000)) && ((((u8 *)other != (u8 *)((MinigameModelSlot *)D_87F119DC)->data) && (!((*((u32 *) &((MinigameModelSlot *)D_87F119DC)->flags)) & 0x1000000))) || ((*((s32 *) &((MinigameModelSlot *)D_87F119DC)->frames)) >= 0x10))) && func_861060F8(D_87F119DC, other))
    {
      if (D_8610AD20->state == 4)
      {
        if ((++entry->score) >= 100)
        {
          entry->score = 99;
        }
        func_861000B8(entry->object, 0xF04);
      }
      result = 1;
      func_861061B0(entry->object->dataIndex);
      break;
    }
    i++;
    entry++;
  }
  while (i != 4);
  return result;
}

void func_86106630(MinigameModelSlot *arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    if ((arg0->flags |= (u32)arg1) & 0x80000000u) {
        arg0->model.unk_030.y = 0.0f;
        arg0->model.unk_030.x = 0.0f;
    }
    arg0->unk_10.x = arg5;
    arg0->unk_10.y = arg6;
    arg0->unk_10.z = arg7;
    arg0->model.unk_024.x = arg2;
    arg0->model.unk_024.y = arg3;
    arg0->model.unk_024.z = arg4;
}

void func_86106688(void) {
    f32 var_fv0;

    var_fv0 = (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y);
    if (D_8610AC74 < var_fv0) {
        (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) = (f32) D_8610AC74;
        (((MinigameModelSlot *)D_87F119DC)->unk_10.y) = (f32) ((((MinigameModelSlot *)D_87F119DC)->unk_10.y) * -1.0f);
        var_fv0 = (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y);
    }
    if (var_fv0 < D_8610AC78) {
        (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y) = (f32) D_8610AC78;
        (((MinigameModelSlot *)D_87F119DC)->unk_10.y) = (f32) ((((MinigameModelSlot *)D_87F119DC)->unk_10.y) * -1.0f);
    }
}

void func_86106710(void) {
    f32 scale = D_8610AC7C;

    ((MinigameModelSlot *)D_87F119DC)->unk_10.x *= scale;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.y *= scale;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += ((MinigameModelSlot *)D_87F119DC)->unk_10.x + D_8610AD20->f9774;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y += ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
}

// Steers the D_87F119DC actor toward the player slot it latched on to (its data word) and, once it touches it, bumps
// that player's entry counter and sends the actor off in a random direction; every third frame of its first 60 it
// sheds a white twinkle. Returns func_86106504's result (its target search).
// From the decomp's C (pokestadiumgs PR #2783 matched the hand_asm file), host-typed. PORT: the actor and the player
// slot are MinigameModelSlots (decomp unk_48 = model.unk_024, unk_20 = data), the player record is
// D_8610AD20->entries[] (N64 D_8610AD20 + 0x8DE0 + i * 0x2C) and the twinkle pool D_8610AD20->twinkle (N64 + 0x8FF8).
s32 func_86106784(void) {
    MinigameModelSlot *self = (MinigameModelSlot *)D_87F119DC;
    s32 result;
    MinigameModelSlot *other;
    GolbatEntry *entry;
    f32 dir_x;
    f32 dir_y;
    MinigameModelSlot *obj;
    MinigameTwinkle *color;
    s32 limit = 60;
    s32 interval = 3;
    u32 rand3;
    u32 rand2;
    u32 rand1;
    u32 rand0;

    other = (MinigameModelSlot *)self->data;
    result = func_86106504(D_87F119DC);
    if ((other != NULL) && (other->flags & 0x100000)) {
        entry = &D_8610AD20->entries[other->dataIndex];
        if (self->flags & 0x2000000) {
            self->model.unk_024.x = other->model.unk_024.x + self->unk_10.x;
            self->model.unk_024.y = other->model.unk_024.y + self->unk_10.y;
        } else {
            dir_x = ((self->model.unk_024.x < other->model.unk_024.x) ? 1.0f : -1.0f) * 0.5f;
            dir_y = ((self->model.unk_024.y < other->model.unk_024.y) ? 1.0f : -1.0f) * 0.5f;
            self->unk_10.x += dir_x;
            self->unk_10.y += dir_y;
            func_86106710();
            if (func_861060F8(self, other)) {
                self->flags |= 0x2000000;
                self->unk_10.x = self->model.unk_024.x - other->model.unk_024.x;
                self->unk_10.y = self->model.unk_024.y - other->model.unk_024.y;
                entry->unk_28 += 1;
            }
            if (entry->unk_28 > 0) {
                func_861061B0(other->dataIndex);
                self->flags |= 0x40000000;
                self->frames = 0;
                self->unk_10.x = self->unk_10.y = 0.0f;
                self->flags &= 0x7FFFFFFF;
                self->unk_10.x = ((2.0f * ((f32)Math_NextLcg() / 4294967296.0f)) - 1.0f) * 30.0f;
                self->unk_10.y = ((2.0f * ((f32)Math_NextLcg() / 4294967296.0f)) - 1.0f) * 30.0f;
                self->frames = 0;
                self->data = NULL;
            }
        }
    } else {
        func_86106710();
        self->model.unk_024.x += -4.0f;
    }
    func_86106688();
    if ((self->frames < limit) && ((self->frames % interval) == 0)) {
        rand0 = Math_NextLcg();
        rand1 = Math_NextLcg();
        rand2 = Math_NextLcg();
        rand3 = Math_NextLcg();
        obj = func_87F0328C(&D_8610AD20->twinkle, 1,
                            ((2.0 * ((f32)rand0 / 4294967296.0f)) - 1.0) * 30.0 + self->model.unk_024.x,
                            ((2.0 * ((f32)rand1 / 4294967296.0f)) - 1.0) * 30.0 + self->model.unk_024.y,
                            ((2.0 * ((f32)rand2 / 4294967296.0f)) - 1.0) * 30.0 + self->model.unk_024.z,
                            1.5f, (rand3 & 0xF) + 0xF);
        if (obj != NULL) {
            color = obj->data;
            color->environment[0] = 0xFF;
            color->environment[1] = 0xFF;
            color->environment[2] = 0xFF;
            color->environment[3] = 0xFF;
            color->primitive[0] = 0xFF;
            color->primitive[1] = 0xFF;
            color->primitive[3] = 0xFF;
            color->primitive[2] = 0;
        }
    }
    return result;
}

// Retail passes func_86106504's return through in v0 (jal, result not consumed;
// epilogue restores ra and returns without touching v0), so the wrapper is
// s32. The local keeps IDO from turning `return f();` into a tail-call j.
s32 func_86106C28(void) {
    s32 ret;
    func_86106688();
    ret = func_86106504(D_87F119DC);
    return ret;
}

/* mkdraft:func_86106C54 begin */
extern s32 func_86106784(void);
// Per-frame update of the D_87F119DC actor while it plays a scale-wobble
// sequence: the counter at +0x1C fixes the angle, the sin/cos pair writes the
// wobble to the x/y scale fields (+0x54/+0x58) and the flags word +0xC selects
// the stage. Field roles (position +0x48/+0x4C/+0x50, velocity
// +0x10/+0x14/+0x18, scale +0x54/+0x58/+0x5C) are as documented for the same
// node in fragment 52.
//@{src/fragments/52/fragment52_27E4E0.c}

void func_86106C54(void) {
    // Flags word +0xC; its four high bits select the stage.
    s32 flags;
    // Nonzero when the stage's sub-sequence call engaged a target.
    s32 ret;
    // Set when the sequence ends and the actor has to be handed back through
    // func_87F026E8: the 0x40000000 stage ran for six frames, or the actor fell
    // below -464.8497925f.
    s32 flag;
    f32 angle;

    flag = 0;
    // 0.174532935f is 10 degrees in radians: the wobble advances 10 degrees per
    // counter step.
    angle = (f32) ((MinigameModelSlot *)D_87F119DC)->frames * 0.174532935f;
    ret = 0;
    // Wobble between 0.8 and 1.2 times the scale, the two axes 90 degrees apart.
    ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x = __sinf(angle) * 0.200000003f + 1.0f;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = __cosf(angle) * 0.200000003f + 1.0f;
    flags = ((MinigameModelSlot *)D_87F119DC)->flags;
    if (flags & 0x40000000) {
        // Grow the wobble by 1.399999976f every frame for six frames, then end
        // the sequence.
        if (((MinigameModelSlot *)D_87F119DC)->frames >= 6) {
            flag = 1;
        } else {
            // One load of 1.399999976f feeds both axes.
            f32 scale = 1.399999976f;

            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x *= scale;
            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y *= scale;
        }
    } else if (flags & 0x20000000) {
        // func_86106710 decays the wobble; func_86106C28 clamps the +0x4C
        // field (func_86106688) and returns func_86106504's result.
        func_86106710();
        ret = func_86106C28();
    } else if (flags & 0x10000000) {
        func_86106710();
        ret = func_86106504(D_87F119DC);
    } else if (flags & 0x80000000) {
        // func_86106784 ends by returning func_86106504's result for its own
        // target search.
        ret = func_86106784();
        if (((MinigameModelSlot *)D_87F119DC)->frames < 15) {
            // Ramp from half size at counter 0 to full size at 15; one factor
            // feeds both axes.
            f32 scale = (f32) ((MinigameModelSlot *)D_87F119DC)->frames * 0.5f / 15.0f + 0.5f;

            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x *= scale;
            ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y *= scale;
        }
    }
    if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x < -464.8497925f) {
        flag = 1;
    }
    if (ret != 0) {
        // A target was engaged: enter the growth stage and drop the counter
        // and the x/y velocity.
        ((MinigameModelSlot *)D_87F119DC)->flags |= 0x40000000;
        ((MinigameModelSlot *)D_87F119DC)->frames = 0;
        ((MinigameModelSlot *)D_87F119DC)->unk_10.y = 0.0f;
        ((MinigameModelSlot *)D_87F119DC)->unk_10.x = ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
    }
    if (flag != 0) {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}
/* mkdraft:func_86106C54 end */

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx * D_800D0510;
void func_86106E7C(s32 arg0, s32 arg1) {
    MinigameModelSlot *temp_a1;
    MinigameModelSlot *temp_a2;
    s32 temp;
    u8 alpha;

    if (arg0 != 5) {
        return;
    }
    temp_a1 = (MinigameModelSlot *)D_8009491C->unk_000.unk_14;
    temp_a2 = temp_a1->data;
    gDPPipeSync(D_800D0510++);
    if ((temp_a1->flags << 1) < 0) {
        alpha = (u8)((1.0f - ((f32)temp_a1->frames / 6.0f)) * 255.0f);
    } else {
        alpha = 0xFF;
    }
    if (temp_a2 == NULL) {
        temp = 0;
    } else {
        switch (temp_a2->dataIndex) {
        case 0:
            temp = 1;
            break;
        case 1:
            temp = 2;
            break;
        case 2:
            temp = 3;
            break;
        case 3:
            temp = 4;
            break;
        }
    }
    gDPSetEnvColor(D_800D0510++, 255, 255, 255, alpha);
    gSPSegment(D_800D0510++, 0xF, Texture_GetData(ResourceManager_GetTexture(0xDE, temp)));
    gSPDisplayList(D_800D0510++, D_8610A890);
    GeoRender_ApplyMaterialState();
}

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
void func_86107098(s32 arg0, void *arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    MinigameModelSlot *obj;

    obj = func_87F025B8(&D_8610AD20->pool3, (void *)func_86106C54);
    if (obj != NULL) {
        obj->model.unk_000.unk_14 = (intptr_t)obj;
        func_86106630(obj, arg0, arg2, arg3, arg4, arg5, arg6, arg7);
        ModelRenderer_ClearDisplayObject(&obj->model);
        Model_InitDisplayObject((u8 *)&obj->model, 0, -1, D_8610AD20->geo6C0);
        obj->data = arg1;
    }
}

extern f32 D_80088E50[];
extern f32 D_80087E50[];
extern void * D_87F119DC;
void func_86107150(void *arg0) {
    u32 rand = Math_NextLcg();
    u32 rem = rand % 0xA000;
    s16 angle = (s16)(rem - 0x1FFF);
    Vec3f *base = &((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position;
    if (D_8610AD20->state == 5) {
        u32 idx = (u16)angle >> 4;
        func_86107098((s32)0x80000000, arg0, base->x, base->y,
                      base->z, D_80088E50[idx] * 10.0f, D_80087E50[idx] * 10.0f, 0.0f);
    }
}

extern void * D_87F119DC;
void func_86107208(void) {
    MinigameModelSlot *obj;
    s32 state;
    s32 cond;

    obj = D_87F119DC;
    obj->model.unk_024.x += D_8610AD20->f9774 * 0.5f;
    state = obj->model.unk_040.unk_08 >> 16;
    cond = 0;
    if ((state == 8) || (state == 0x2F)) {
        if (D_8610AD20->f9774 == 0.0f) {
            cond = 1;
        }
    }
    if (cond != 0) {
        func_86107150(NULL);
    }
}

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void ModelAnim_SetAnimation(void *, s32);
// PORT: func_87F025B8 is declared in port_types.h
void func_861072AC(f32 arg0) {
    MinigameModelSlot *obj;
    f32 scale;
    S1_unk_D_86002F58_004_000 *node;

    obj = func_87F025B8(&D_8610AD20->pool5, (void *)func_86107208);
    if (obj != NULL) {
        node = &obj->model;
        ModelRenderer_ClearDisplayObject(node);
        Model_InitDisplayObject((u8 *)node, 0, -1, D_8610AD20->widget6DC);
        scale = (ModelAnim_SetAnimation(node, 0), 0.2f);
        node->unk_030.z = scale;
        node->unk_030.y = scale;
        node->unk_030.x = scale;
        node->unk_024.x = arg0;
        node->unk_024.y = -242.92343f;
        node->unk_024.z = -100.0f;
        node->unk_01E.y = -0xFFF;
    }
}

/* mkdraft:func_86107360 begin */

void func_86107360(void) {
    D_8610AD20->s97D8 = 0;
    D_8610AD20->f9768 = 1.0f;
    D_8610AD20->f976C = (f32) 0.1f;
    D_8610AD20->f9770 = 10.0f;
    D_8610AD20->f9774 = -8.0f;
    D_8610AD20->f9778 = -50.0f;
    D_8610AD20->f977C = 50.0f;
    D_8610AD20->s9780 = 0;
    D_8610AD20->s9781 = 0;
    D_8610AD20->s9782 = 1;
    D_8610AD20->f9784 = 9.0f;
    D_8610AD20->f9788 = 0.0f;
    D_8610AD20->f978C = (f32) (D_8610AD20->f9784 * 100.0f);
    D_8610AD20->f9790 = (f32) 0.023f;
    D_8610AD20->f9794 = 0.0f;
    D_8610AD20->f9798 = 1.0f;
    D_8610AD20->f97A8 = 20.5f;
    D_8610AD20->f97AC = 0.0f;
    D_8610AD20->f97B0 = 99.0f;
    D_8610AD20->f979C = (f32) 0.6f;
    D_8610AD20->f97A0 = 0.0f;
    D_8610AD20->f97A4 = 99.0f;
    D_8610AD20->f97B4 = 0x4B0;
    D_8610AD20->f97B8 = 0;
    D_8610AD20->f97BC = 0x1A5E0;
    D_8610AD20->f97CC = (f32) (-0.58f);
    D_8610AD20->f97D0 = -99.0f;
    D_8610AD20->f97D4 = 99.0f;
    D_8610AD20->f97C0 = 0.5f;
    D_8610AD20->f97C4 = 0.0f;
    D_8610AD20->f97C8 = 1.0f;

}
/* mkdraft:func_86107360 end */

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

extern s32 func_87F04314(s16 bank, s8 labelColumn, s8 labelRow, const char *label, s8 column, s8 row, s8 kind, s8 width,
                  s8 decimals, void *value, void *min, void *max); // PORT: as defined (the value pointers were s32)

void func_861075DC(void) {
    func_87F0455C();
    func_87F04314(0, 0, 0, "SCROLL SPD", 0xC, 0, 0xA, 3, 3, (&D_8610AD20->f9774), (&D_8610AD20->f9778), (&D_8610AD20->f977C));
    func_87F04314(0, 0, 1, "FLAP TYPE ", 0xC, 1, 3, 1, 0, (&D_8610AD20->s9780), (&D_8610AD20->s9781), (&D_8610AD20->s9782));
    func_87F04314(0, 0, 2, "FLAP SPD  ", 0xC, 2, 0xA, 3, 3, (&D_8610AD20->f9784), (&D_8610AD20->f9788), (&D_8610AD20->f978C));
    func_87F04314(0, 0, 3, "SPD X     ", 0xC, 3, 0xA, 1, 5, (&D_8610AD20->f9790), (&D_8610AD20->f9794), (&D_8610AD20->f9798));
    func_87F04314(0, 0, 4, "ENEMY  BND", 0xC, 4, 0xA, 2, 3, (&D_8610AD20->f97A8), (&D_8610AD20->f97AC), (&D_8610AD20->f97B0));
    func_87F04314(0, 0, 5, "PLAYER BND", 0xC, 5, 0xA, 2, 3, (&D_8610AD20->f979C), (&D_8610AD20->f97A0), (&D_8610AD20->f97A4));
    func_87F04314(0, 0, 6, "GRAVITY   ", 0xC, 6, 0xA, 4, 5, (&D_8610AD20->f97CC), (&D_8610AD20->f97D0), (&D_8610AD20->f97D4));
    func_87F04314(0, 0, 7, "DROP RATE ", 0xC, 7, 0xA, 1, 5, (&D_8610AD20->f97C0), (&D_8610AD20->f97C4), (&D_8610AD20->f97C8));
    func_87F04314(0, 0, 8, "TIME", 0xC, 8, 6, 7, 0, (&D_8610AD20->f97B4), (&D_8610AD20->f97B8), (&D_8610AD20->f97BC));
    func_87F04314(0, 0, 9, "GOLBAT SC", 0xC, 9, 0xA, 3, 3, (&D_8610AD20->f9768), (&D_8610AD20->f976C), (&D_8610AD20->f9770));
}
void func_86107A10(void) {}
void func_86107A10_padding(void) {}


// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: ModelLibrary_Load is declared in 4CC20.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern void func_87F0C650(void *);
extern void func_87F0C694(void *, s32);
extern Gfx *func_87F08E3C(void *, s32);
extern void *ModelLibrary_BuildFirstTintedModel(void *, s32, ColorAdjustment);
extern Func80041FA0State D_8610A1E4;
// PORT: func_80041FA0 is declared in port_types.h
extern void GeoNode_CreateContainer(void *, void *); // PORT: void * where the definition takes a pointer
extern void PokeIcon_InitResourceArchives(void);
extern void *PokeIcon_AllocLoadContext(s32); // PORT: void * where the definition takes a pointer
// PORT: SceneLoader_WaitModelLoad is declared in port_types.h
extern void func_87F024CC(void);
// PORT: func_87F0252C is declared in port_types.h
// PORT: func_87F024F4 is declared in port_types.h
// PORT: D_80126420 is declared in geo.h
extern void func_87F02CB0(MinigameTwinklePool *, s32);
extern void func_87F03BB0(struct MinigameFxPool *, s32);
extern void func_87F01870(void *);
extern void func_87F00030(void);
extern void fragment64_main(s32);
extern void func_87F00688(void);
extern void Audio_FadeOutMusic(s32);

void func_86107A20(void) {
    void *pool;
    s32 i;

    func_87F0C650(&D_8610AD20->fade);
    if (D_8610AD20->session->unk_2180 == 4) {
        func_87F0C694((&D_8610AD20->fade), 0x14);
    }
    D_8610AD20->state = 0;
    D_8610AD20->displayList6E0 =
        func_87F08E3C((void *)ResourceManager_GetTexture(0xDD, D_8610A10C), 0x0F000000);
    ModelLibrary_Load(0x6E);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    D_8610AD20->geo = process_geo_layout(pool, D_8610A114);
    D_8610AD20->geo6C0 = process_geo_layout(pool, D_8610A8F8);
    D_8610AD20->geo6C4 = process_geo_layout(pool, D_8610A9D8);
    D_8610AD20->geo6C8 = process_geo_layout(pool, D_8610A0D8);
    D_8610AD20->widget6DC = ModelLibrary_BuildFirstModel(pool, 0x6E);
    MainPool_FinalizeAllocation(pool);
    for (i = 0; i < 4; i++) {
        ModelLibrary_Load(0x35);
        pool = MainPool_AllocState(main_pool_get_available(), 0);
        D_8610AD20->model6CC[i] =
            ModelLibrary_BuildFirstTintedModel(pool, 0x35, func_87F0AD50(D_8610AD20->session, 0, i));
        MainPool_FinalizeAllocation(pool);
    }
    ModelRenderer_InitDisplayRoots();
    GeoNode_CreateContainer(0, &D_8610ACF0);
    GeoNode_CreateContainer(0, &D_8610AD08);
    func_861075DC();
    func_86107360();
    PokeIcon_InitResourceArchives();
    for (i = 0; i * 4 < 4; i++) {
        D_8610AD20->pokeIcon = PokeIcon_AllocLoadContext(1);
    }
    func_80041FA0(D_8610AD20->pokeIcon, 0x7C, D_8610A1E4);
    SceneLoader_WaitModelLoad(D_8610AD20->pokeIcon);
    func_87F024CC();
    func_87F0252C(D_87F15B70, (&D_8610AD20->pool0), D_8610AD20->slots0, 4);
    func_87F024F4((&D_8610AD20->pool1), D_8610AD20->slots1, 4);
    func_86109F78(&D_8610AD20->glowPool, D_80126420);
    func_87F0252C(&D_8610AD08, (&D_8610AD20->pool2), D_8610AD20->slots2, 0x10);
    for (i = 0; i < 16; i++) {
        D_8610AD20->slots2[i].data = &D_8610AD20->data2[i];
    }
    func_87F0252C(&D_8610AD08, (&D_8610AD20->pool3), D_8610AD20->slots3, 0x40);
    func_87F0252C(&D_8610ACF0, (&D_8610AD20->pool4), D_8610AD20->slots4, 2);
    for (i = 0; i * 0x18C < 0x318; i++) {
        D_8610AD20->slots4[i].data = &D_8610AD20->data4[i];
    }
    func_87F024F4((&D_8610AD20->pool5), D_8610AD20->slots5, 1);
    func_87F029B8((&D_8610AD20->badges),
                  D_8610AD20->session->unk_2182);
    func_87F0D48C(&D_8610AD20->glow, (u8 *)D_8610AD20->session, D_87F119C0);
    func_87F02CB0((MinigameTwinklePool *)(&D_8610AD20->twinkle), 0x80); // PORT: TODO blob layout
    func_87F034F0(&D_8610ACF0, (&D_8610AD20->follow), 0x20);
    func_87F03BB0((struct MinigameFxPool *)(&D_8610AD20->fx), 0x40) /* PORT: the pool is embedded in the raw state block at N64 offset 0x903C; the host pool is larger than the 0x20 bytes left there (golbat's state blob still needs typing) */;
    func_87F01870(D_8610AD20->session);
    func_87F00030();
    fragment64_main(0x19);
    for (i = 0; i < 4; i++) {
        D_8610AD20->palette[i] =
            (D_8610AD20->session->unk_2182 & (1 << i) ? 6 : 2) + i;
    }
    D_8610AD20->s97E0 = 0;
    func_8610880C();
    if (D_8610AD20->session->unk_2180 == 4) {
        func_86105008();
        func_86104CAC();
        D_8610AD20->state = 3;
        func_87F00688();
        Audio_FadeOutMusic(0x28);
    }
}

extern Gfx * D_800D0510;
void func_86107EBC(s32 arg0, s32 arg1, s32 arg2, char arg3, u8 arg4, u8 arg5, u8 arg6, u8 arg7, u8 arg8)
{
  {
    Gfx *_g = (Gfx *) (D_800D0510++);
    _g->words.w0 = (((((unsigned int) 0xfa) & ((0x01 << 8) - 1)) << 24) | ((unsigned int) ((((unsigned int) 0) & ((0x01 << 8) - 1)) << 8))) | ((unsigned int) ((((unsigned int) 0) & ((0x01 << 8) - 1)) << 0));
    _g->words.w1 = ((((unsigned int) ((((unsigned int) arg3) & ((0x01 << 8) - 1)) << 24)) | ((unsigned int) ((((unsigned int) arg4) & ((0x01 << 8) - 1)) << 16))) | ((unsigned int) ((((unsigned int) arg5) & ((0x01 << 8) - 1)) << 8))) | ((unsigned int) ((((unsigned int) 255) & ((0x01 << 8) - 1)) << 0));
  }
  ;
  {
    Gfx *_g = (Gfx *) (D_800D0510++);
    _g->words.w0 = (unsigned int) ((((unsigned int) 0xfb) & ((0x01 << 8) - 1)) << 24);
    _g->words.w1 = (unsigned int) (((((unsigned int) ((((unsigned int) arg6) & ((0x01 << 8) - 1)) << 24)) | ((unsigned int) ((((unsigned int) arg7) & ((0x01 << 8) - 1)) << 16))) | ((unsigned int) ((((unsigned int) arg8) & ((0x01 << 8) - 1)) << 8))) | ((unsigned int) ((((unsigned int) 255) & ((0x01 << 8) - 1)) << 0)));
  }
  ;
  if (arg0 < 10) {
    func_87F06240(arg1 + 0x24, arg2 + 2, 0.57f, 0.57f, arg0 % 10);
    return;
  }
  ;
  func_87F06240(arg1 + 0x1C, arg2 + 2, 0.57f, 0.57f, arg0 / 10);
  func_87F06240(arg1 + 0x29, arg2 + 2, 0.57f, 0.57f, arg0 % 10);
}

extern void func_87F061F0(void);
extern Gfx D_80094E38[];
extern Gfx D_80094F50[];
// Close to fragment50's func_862040AC; reads the four archive-434 texture indices as
// s32 words at 0x96F4 and ends after the four func_86107EBC calls, without the
// trailing two-digit func_87F06240 counter.
//@src/fragments/50/fragment50_266A60.c
void func_86108018(void) {
    u16 *p;
    f32 scale;
    f32 xa, ya;
    f32 bx, by;
    if (D_8610AD20->session->unk_2180 != 4) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        p = (u16 *)ResourceManager_GetTexture(434, D_8610AD20->palette[0]);
        Texture_LoadBlock((u8 *)p);
        scale = 0.8f;
        xa = (f32)p[0] * scale;
        if (xa > 0.0f) { bx = 0.5f; } else { bx = -0.5f; }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) { by = 0.5f; } else { by = -0.5f; }

        GfxRect_DrawTextured(28, 16, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);
        p = (u16 *)ResourceManager_GetTexture(434, D_8610AD20->palette[1]);
        Texture_LoadBlock((u8 *)p);

        xa = (f32)p[0] * scale;
        if (xa > 0.0f) { bx = 0.5f; } else { bx = -0.5f; }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) { by = 0.5f; } else { by = -0.5f; }

        GfxRect_DrawTextured(97, 16, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);
        p = (u16 *)ResourceManager_GetTexture(434, D_8610AD20->palette[2]);
        Texture_LoadBlock((u8 *)p);

        xa = (f32)p[0] * scale;
        if (xa > 0.0f) { bx = 0.5f; } else { bx = -0.5f; }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) { by = 0.5f; } else { by = -0.5f; }

        GfxRect_DrawTextured(166, 16, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);
        p = (u16 *)ResourceManager_GetTexture(434, D_8610AD20->palette[3]);
        Texture_LoadBlock((u8 *)p);

        xa = (f32)p[0] * scale;
        if (xa > 0.0f) { bx = 0.5f; } else { bx = -0.5f; }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) { by = 0.5f; } else { by = -0.5f; }

        GfxRect_DrawTextured(235, 16, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);
        gSPDisplayList(D_800D0510++, D_80094F50);
        func_87F0D600((&D_8610AD20->glow), 0, 28, 16, scale, scale);
        func_87F0D600((&D_8610AD20->glow), 1, 97, 16, scale, scale);
        func_87F0D600((&D_8610AD20->glow), 2, 166, 16, scale, scale);
        func_87F0D600((&D_8610AD20->glow), 3, 235, 16, scale, scale);
        func_87F061F0();
        func_86107EBC(D_8610AD20->entries[0].score, 28, 16, 0x00, 0x00, 0x9B, 0xAA, 0xF5, 0xFF);
        func_86107EBC(D_8610AD20->entries[1].score, 97, 16, 0x00, 0x64, 0x00, 0xC8, 0xFF, 0x9B);
        func_86107EBC(D_8610AD20->entries[2].score, 166, 16, 0x78, 0x00, 0x00, 0xFF, 0xA0, 0xBE);
        func_86107EBC(D_8610AD20->entries[3].score, 235, 16, 0xD2, 0x5A, 0x00, 0xFF, 0xFF, 0x8C);
    }
}

extern Gfx *D_800D0510;
extern void GfxImage_ClearDepthRectangle(void *, s32, s32, s32, s32);
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void func_87F022F0(void);
extern void func_87F01D44(void);
void func_861086AC(void) {
    s32 flags;
    BgStage_DrawFrame();
    GfxImage_FillCurrent(&D_800D0510, 1);
    GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 0x140, 0xF0);
    if (func_87F00930() == 0) {
        GeoRender_AdvanceFrameCounter();
    }
    Geo_RenderRootNode(D_8610AD20->geo);
    if (D_8610AD20->state == 5) {
        func_86108018();
        if (D_8610AD20->s97DC != 0) {
            func_87F0A5BC(&D_8610AD20->panel);
        }
        flags = D_8610AD20->s97E0;
    } else {
        flags = D_8610AD20->s97E0;
        if (!(flags & 1)) {
            func_86108018();
            flags = D_8610AD20->s97E0;
        }
    }
    if (flags & 1) {
        func_87F07FE8(&D_8610AD20->instructions);
        flags = D_8610AD20->s97E0;
    }
    if (flags & 2) {
        func_87F022F0();
    }
    func_87F01D44();
    func_87F0C88C(&D_8610AD20->fade);
    BgStage_AdvanceFrame();
}

/* PORT: func_87F026E8 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
extern void func_86109F58();
extern void func_87F01F34(void *);
extern void func_87F034CC(F2684State *);

void func_8610880C(void) {
    s32 var_s1;

    for (var_s1 = 0; var_s1 < 4; var_s1++) {
        func_87F026E8(&D_8610AD20->pool1, &D_8610AD20->slots1[var_s1]);
    }
    for (var_s1 = 0; var_s1 < 16; var_s1++) {
        func_87F026E8(&D_8610AD20->pool2, &D_8610AD20->slots2[var_s1]);
    }
    for (var_s1 = 0; var_s1 < 0x40; var_s1++) {
        func_87F026E8(&D_8610AD20->pool3, &D_8610AD20->slots3[var_s1]);
    }
    for (var_s1 = 0; var_s1 < 2; var_s1++) {
        func_87F026E8(&D_8610AD20->pool4, &D_8610AD20->slots4[var_s1]);
    }
    for (var_s1 = 0; var_s1 - 1 < 0; var_s1++) {
        func_87F026E8(&D_8610AD20->pool5, &D_8610AD20->slots5[var_s1]);
    }
    func_87F034CC((F2684State *)(&D_8610AD20->twinkle));
    func_86109F58(&D_8610AD20->glowPool);
    D_8610AD20->badges.slots[0].flags |= 0x10000000;
    D_8610AD20->badges.slots[1].flags |= 0x10000000;
    D_8610AD20->badges.slots[2].flags |= 0x10000000;
    D_8610AD20->badges.slots[3].flags |= 0x10000000;
    func_86106044(-100.0f);
    func_86106044(764.0f);
    D_8610AD20->unk_8F18 = 0;
    D_8610AD20->f9774 = -8.0f;
    *(u8 *)(&D_8610AD20->u97D9) = (*(u8 *)(&D_8610AD20->u97D9) & 0xFF) | 0x80;
    D_8610AD20->f97B4 = 0x4B0;
    D_8610AD20->s97DC = 0;
    func_87F01F34(D_8610AD20->session);
    func_861001A0();
    func_86105508();
}

s32 func_86108A50(GolbatEntry **arg0) {
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < 4; i++) {
        arg0[i] = NULL;
    }
    for (i = 0; i < 4; i++) {
        GolbatEntry *entry = &D_8610AD20->entries[i];
        if (entry->object->flags & 0x20000000) {
            *arg0++ = entry;
            count++;
        }
    }
    return count;
}

void func_86108B14(GolbatEntry **arg0, GolbatEntry **arg1) {
    GolbatEntry *temp_v0;

    temp_v0 = *arg0;
    *arg0 = *arg1;
    *arg1 = temp_v0;
}

void func_86108B28(GolbatEntry **arg0, s32 arg1) {
    s32 pass;
    s32 i;

    for (pass = 1; pass < arg1; pass++) {
        for (i = 0; i < arg1 - pass; i++) {
            if (arg0[i]->score < arg0[i + 1]->score) {
                func_86108B14(&arg0[i], &arg0[i + 1]);
            }
        }
    }
}

void func_86108BE0(GolbatEntry **arg0, u32 arg1)
{
  s32 temp_s4;
  s32 var_s0;
  u32 temp_s1;
  temp_s4 = arg1 * 3;
  var_s0 = 0;
  if (temp_s4 > 0)
  {
    do
    {
      temp_s1 = Math_NextLcg() % arg1;
      func_86108B14(&arg0[temp_s1], &arg0[Math_NextLcg() % arg1]);
      var_s0 += 1;
    }
    while (var_s0 != (arg1 * 3));
  }
}

// Same code as func_86108EE4 with the flags table D_8610A0A0; GS marks records from
// rank 5, and when the active record's value at 4 is at least 9 and above three times
// the first record's rank, it sets flag 2 (clearing 4) on the last record.
void func_86108C90(void) {
    s32 count;
    s32 i;
    GolbatEntry *slots[4];
    GolbatEntry *active;

    count = func_86108A50(slots);
    func_86108BE0(slots, count);
    func_86108B28(slots, count);
    for (i = 0; i < count; i++) {
        slots[i]->flags = D_8610A0A0[i];
        if (slots[i]->score >= 5) {
            slots[i]->flags |= 0x1000;
            slots[i]->flags &= ~0x2006;
        }
    }
    active = func_86102630(NULL);
    if (active != NULL && count >= 2 && active->score >= 9 && slots[0]->score * 3 < active->score) {
        slots[count - 1]->flags |= 2;
        slots[count - 1]->flags &= ~4;
    }
}
void func_86108EE4(void) {
    s32 count;
    s32 i;
    GolbatEntry *slots[4];
    GolbatEntry *active;

    count = func_86108A50(slots);
    func_86108BE0(slots, count);
    func_86108B28(slots, count);
    for (i = 0; i < count; i++) {
        slots[i]->flags = D_8610A0B0[i];
        if (slots[i]->score >= 9) {
            slots[i]->flags |= 0x1000;
            slots[i]->flags &= ~0x2006;
        }
    }
    active = func_86102630(NULL);
    if (active != NULL && count >= 2 && active->score >= 6 && slots[0]->score < active->score) {
        if (slots[0]->score * 2 < active->score) {
            slots[count - 1]->flags |= 4;
            slots[count - 1]->flags &= ~2;
        } else {
            slots[count - 1]->flags |= 2;
            slots[count - 1]->flags &= ~4;
        }
    }
}

void func_8610916C(void) {
    s32 count;
    s32 i;
    GolbatEntry *entries[4];
    GolbatEntry *selected;

    count = func_86108A50(entries);
    func_86108BE0(entries, count);
    func_86108B28(entries, count);
    for (i = 0; i < count; i++) {
        entries[i]->flags = D_8610A0C0[i];
    }
    selected = func_86102630(NULL);
    if ((selected != NULL) && (count >= 2) && (selected->score >= 4) && (entries[0]->score < selected->score)) {
        if ((f32)entries[0]->score * 2.33f < (f32)selected->score) {
            entries[count - 1]->flags |= 4;
            entries[count - 1]->flags &= ~2;
        } else {
            entries[count - 1]->flags |= 2;
            entries[count - 1]->flags &= ~4;
        }
    }
}

void func_86109318(void) {
    s8 mode;

    mode = *(s8 *)(&D_8610AD20->s97E4);
    if (mode == 0) {
        return;
    }
    switch (mode) {
    case 1:
        func_86108C90();
        break;
    case 2:
        func_86108EE4();
        break;
    case 3:
        func_8610916C();
        break;
    }
}

/* PORT: func_87F0277C is declared in port_types.h */// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_324FB0.c
void func_86109394(void) {
    func_87F0277C(&D_8610AD20->pool1);
    func_87F0277C(&D_8610AD20->pool2);
    func_87F0277C(&D_8610AD20->pool3);
    func_87F0277C(&D_8610AD20->pool4);
    func_87F0277C(&D_8610AD20->pool5);
}

extern void Audio_FadeOutMusic(s32);
void func_86109404(void) {
    func_86109318();
    if (((u32)(*(u8 *)(&D_8610AD20->u97D9)) >> 7) != 0) {
        func_86100418();
    }
    func_86109394();
    D_8610AD20->f97B4 = D_8610AD20->f97B4 - 1;
    if (D_8610AD20->f9774 == 0.0f) {
        D_8610AD20->state = 5;
        D_8610AD20->unk_8F20 = 0;
        Audio_FadeOutMusic(0x28);
        func_861008E8();
    }
}

void func_861094BC(s32 arg0) {
    (D_8610AD20->s97E8) = arg0;
    (D_8610AD20->state) = 7;
    (D_8610AD20->nextState) = 8;
    StageContext_SetClearColor(0xFFFF);
    StageFade_StartFromTransparent(0xA);
}

extern s32 func_87F01A40(void);
extern void Audio_PlayMusic(s32);
extern void Audio_PlayDefaultSound(s32);
void func_86109510(void) {
    s32 state;
    if (StageContext_GetFadeMode() == 0) { state = func_87F01A40(); } else { state = 2; }
    switch (state) {
    case 0:
    case 2: {
        func_86100790();
        if (func_87F006AC() == 1) { Audio_PlayDefaultSound(0xF06); }
        if (func_87F006AC() == 2) {
            D_8610AD20->state = 4;
            Audio_PlayDefaultSound(0xF07); Audio_PlayMusic(0xD); func_86104948();
        }
        break;
    }
    case 3: { func_861094BC(0); break; }
    case 4: { func_861094BC(1); break; }
    }
}

extern s32 func_87F02104(void);
void func_861095EC(void) {
    if (func_87F00930() == 0) {
        func_87F006BC();
    }
    switch (D_8610AD20->state) {
        case 0:
            D_8610AD20->s97E0 = 1;
            if (StageContext_GetFadeMode() == 0) {
                D_8610AD20->state = 1;
            }
            break;
        case 1:
            func_8610068C();
            break;
        case 2:
            func_86100728();
            break;
        case 3:
            D_8610AD20->s97E0 = 0;
            func_86109510();
            break;
        case 4:
            switch (func_87F01A40()) {
                case 0:
                case 2:
                    func_86109404();
                    break;
                case 3:
                    func_861094BC(0);
                    break;
                case 4:
                    func_861094BC(1);
                    break;
            }
            break;
        case 5:
            func_86100A58();
            break;
        case 6:
            D_8610AD20->s97E0 = 2;
            func_86109394();
            switch (func_87F02104()) {
                case 1:
                    StageContext_SetClearColor(0);
                    D_8610AD20->state = 7;
                    D_8610AD20->nextState = 0;
                    StageFade_StartFromTransparent(10);
                    break;
                case 2:
                    func_861094BC(0);
                    break;
                case 3:
                    func_861094BC(1);
                    break;
            }
            break;
        case 7:
            if (D_8610AD20->nextState == 0) {
                func_86109394();
            }
            if (StageContext_GetFadeMode() == 1) {
                D_8610AD20->state = D_8610AD20->nextState;
                if (D_8610AD20->state == 0) {
                    func_8610880C();
                    StageFade_StartFromOpaque(10);
                }
            }
            break;
    }
    func_87F0D5B8(&D_8610AD20->glow);
    if (func_87F0C6F4(&D_8610AD20->fade) != 0) {
        D_8610AD20->s97E8 = 3;
        D_8610AD20->state = 8;
    }
}

void func_86109864(void) {
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(0xA);
    do {
        Game_ReadInputs();
        func_861095EC();
        func_861086AC();
    } while ((D_8610AD20->state) != 8);
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void Audio_HandleEngineCommand(u16);
// PORT: D_800CE100 is declared in a header
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
extern void func_87F061D0(void);
extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];
// PORT: StageContext_Activate is declared in port_types.h
extern void func_80047610(void);
extern void func_8004C398(void);
s32 fragment49_main(s32 arg0, void *arg1) {
    u8 *ptr;
    u8 *end;
    void *stage; // PORT: a pointer (was 32-bit)

    main_pool_push_state(0x4D59524D);
    memset(&sGolbat49, 0, sizeof(sGolbat49)); // PORT: a fresh block each run
    D_8610AD20 = &sGolbat49;
    D_8610AD20->session = (MinigameSession *)arg1;

    if (D_8610AD20->session->unk_2182 == 15) {
        *(s8 *)(&D_8610AD20->s97E4) = 1;
    } else {
        *(s8 *)(&D_8610AD20->s97E4) = D_8610AD20->session->unk_2181;
    }

    if (D_8610AD20->session->unk_2180 == 4) {
        Audio_HandleEngineCommand(0xFFF);
    }

    ptr = (u8 *)D_800CE060, end = (u8 *)&D_800CE060[4]; // PORT: host ControllerState stride, stop at the array end (D_800CE100 is not adjacent on the host)
    do {
        Cont_EnableStickAsDpad((ControllerState *)ptr);
        ptr += sizeof(ControllerState);
    } while (ptr != end);

    Gfx_InitDisplayListBuffers(0x20000, 0);
    stage = StageContext_Allocate(0, 0, 2, 1, 2, 1);
    ResourceManager_Init(0x123);
    func_87F09EBC(&D_8610AD20->panel, (u8 *)D_8610AD20->session);
    func_87F06EAC(0x61, (&D_8610AD20->instructions), D_8610AD20->session);
    ResourceManager_LoadTextureFile(0x45);
    ResourceManager_LoadTextureFile(0xDD);
    ResourceManager_LoadTextureFile(0xDE);
    func_87F061D0();
    Font_Init(D_8610AD20->panel.status | (D_8610AD20->instructions.status | 0x28), 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_86107A20();
    StageContext_Activate(stage);
    func_86109864();
    StageContext_Deactivate();
    Cont_ResetInputModes();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x4D59524D);
    func_87F0F480((State_87F0F480 *)D_8610AD20->session);
    Audio_HandleEngineCommand(0xFFE);
    return D_8610AD20->s97E8;
}

void func_86109AE0(s32 arg0, S1_unk_D_86002F58_004_000 *arg1) {
    s32 pad; // FAKE: retail frame is 0x28
    GolbatGlowRecord *p;
    u8 *a;
    MinigameModelSlot *q;
    f32 ang;
    f32 sinv;
    s32 idx;
    f32 dist;

    if (arg0 == 2) {
        p = (GolbatGlowRecord *)arg1->unk_000.unk_14;
        a = D_8610A224 + p->index * 8;
        if (func_87F00930() == 0) {
            p->counter += 1;
        }
        ang = (f32)(p->counter % 0x168) * 15.0f * 182.04167f;
        if (ang >= 0.0f) {
            idx = (s32)(ang + 0.5f);
        } else {
            idx = (s32)(ang - 0.5f);
        }
        sinv = D_80087E50[(idx & 0xFFFF) >> 4];
        if ((p->owner->flags & 0x10000) != 0) {
            a[3] = (u8)(25.0f * sinv + 125.0f);
        } else {
            if (a[3] >= 2) {
                a[3] = a[3] - 1;
            } else {
                a[3] = 0;
                arg1->unk_000.unk_01 = arg1->unk_000.unk_01 & 0xFE;
            }
        }
        q = p->owner;
        dist = sqrtf(q->unk_10.y * q->unk_10.y + q->unk_10.x * q->unk_10.x) / sqrtf(450.0f);
        arg1->unk_024 = q->model.anchors[0].position;
        arg1->unk_024.z = arg1->unk_024.z - 20.0f;
        arg1->unk_030.x = arg1->unk_030.y = arg1->unk_030.z = (0.1f * sinv + 2.25f) + (2.25f * dist * 0.5f);
    }
}

extern Gfx *D_800D0510;
void func_86109D64(s32 arg0, s32 arg1) {
    GolbatGlowRecord *record;
    Func86109D64Color *color;
    if (arg0 == 5) {
        record = (GolbatGlowRecord *)D_8009491C->unk_000.unk_14;
        color = (Func86109D64Color *)(D_8610A224 + (record->index << 3));
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0x30E7FF, 0x5FFE9E38);
        gDPSetPrimColor(D_800D0510++, 0, 0, color->prim_r, color->prim_g, color->prim_b, color->prim_a);
        gDPSetEnvColor(D_800D0510++, color->env_r, color->env_g, color->env_b, color->env_a);
        gSPSegment(D_800D0510++, 0xF, record->texture);
        gSPDisplayList(D_800D0510++, record->model);
        GeoRender_ApplyMaterialState();
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void GeoNode_SetCallback(void *, void *, void *); // PORT: called undeclared by the decomp (IDO declares it implicitly)
void func_86109EAC(GolbatGlowPool *arg0, s32 arg1, MinigameModelSlot *arg2) {
    MinigameModelSlot *result;
    GolbatGlowRecord *entry;

    result = func_87F025B8(&arg0->pool, NULL);
    if (result == NULL) return;
    entry = &arg0->records[arg1];
    entry->index = arg1;
    entry->owner = arg2;
    GeoNode_SetCallback(&result->model, func_86109AE0, entry);
    ModelRenderer_ClearDisplayObject(&result->model);
    Model_InitDisplayObject((u8 *)&result->model, 0, -1, arg0->geo);
    result->model.unk_030.x = 2.25f;
    result->model.unk_030.y = 2.25f;
    result->model.unk_030.z = 2.25f;
}

// PORT: func_87F02684 is declared in port_types.h
void func_86109F58(struct F2684State *arg0) { // PORT: arg0 passes through in $a0 (the decomp dropped it)
    func_87F02684(arg0);
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern Gfx *func_87F08DF8(void *, f32, f32, s32);
// PORT: func_87F0252C is declared in port_types.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_86109F78(GolbatGlowPool *arg0, void *arg1) {
    void *pool;
    void *obj;
    void *model;
    s32 i;

    ResourceManager_LoadTextureFile(0x157);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->geo = process_geo_layout(pool, D_8610A1F0);
    MainPool_FinalizeAllocation(pool);
    obj = ResourceManager_GetTexture(0x157, 0);
    model = func_87F08DF8(obj, 0.0f, 0.0f, 0x0F000000);
    func_87F0252C(arg1, &arg0->pool, arg0->slots, 4);
    for (i = 0; i < 4; i++) {
        arg0->records[i].model = model;
        arg0->records[i].texture = Texture_GetData(ResourceManager_GetTexture(0x157, 0));
        arg0->records[i].index = i;
        arg0->records[i].counter = Math_NextLcg() % 0x169;
    }
}
