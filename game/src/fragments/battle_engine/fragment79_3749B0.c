#include "global.h"
#include "fragment79.h"


/* mkdraft:func_84105120 begin */
extern s32 D_84190188;
extern s32 D_841901A8;
// PORT: D_84190218 is declared in a header

// as1 orders the independent instructions of one block by the .loc line of the
// statement each came from, and statements on equal lines keep ugen order. ugen
// emits the `sw $zero, D_841901A8` store before the 0xFF `li`, so the li takes
// retail's position (after the byte pointer's address add, before that store)
// only when its line is later than the pointer's and no later than the store's.
// These directives pin those line numbers to this text instead of to the file
// position, so the schedule does not change when the function moves; the first
// anchors the body, the second is the line of the first 0xFF store.
//@{matching_notes/IDO_TRICKS.md}
#line 21

void func_84105120(void) {
    u8 *c = (u8 *)(&D_84190218);

    D_84190180 = 0;
    D_84190184 = 0;
    D_84190190 = 0;
    D_84190188 = 0;
    *(f32 *)((u8 *)(&D_84190078) + 0x0) = 1.0f;
    *(f32 *)((u8 *)(&D_84190078) + 0x4) = 1.0f;
    *(f32 *)((u8 *)(&D_84190078) + 0x8) = 1.0f;
    D_841901A8 = 0;
#line 26
    c[0] = 0xFF;
    c[1] = c[0]; // FAKE: nine literal 0xFF stores score diff 80
    c[2] = c[1];
    c[4] = c[2];
    c[5] = c[4];
    c[6] = c[5];
    c[8] = c[6];
    c[9] = c[8] & 0xFFFF;  // FAKE: diff 50 without the truncation
    c[10] = c[9] & 0xFFFF; // FAKE: diff 50 without the truncation
    func_8410358C();
    func_8410474C();
    func_84105D00();
    func_84100134();
    func_841091CC();
    func_84105CA8();
}
/* mkdraft:func_84105120 end */

extern s32 func_84108654(u16, u16);
extern s32 func_8410922C(s32, u16);
s32 func_841051D8(u16 arg0, u16 arg1) {
    if (arg0 < MOVE_ANIM_WORD_EFFECT) {
        return func_84108654(arg0, arg1);
    }
    if (arg0 & MOVE_ANIM_WORD_EFFECT_PERSIST) {
        D_841901AC = 1;
        return func_8410922C(arg0 - (MOVE_ANIM_WORD_EFFECT | MOVE_ANIM_WORD_EFFECT_PERSIST), arg1);
    }
    D_841901AC = 0;
    return func_8410922C(arg0 - MOVE_ANIM_WORD_EFFECT, arg1);
}

extern s32 func_841051D8(u16, u16);
void func_84105250(u16 *arg0, u16 arg1) {
    u16 value;
    value = *arg0;
    while (value != 0) {
        func_841051D8(value, arg1);
        arg0++;
        value = *arg0;
    }
}

/* mkdraft:func_841052AC begin */
extern s32 D_84190188;
extern s32 func_841051D8(u16, u16);
void func_84105250(u16 *, u16);

// Dispatches on D_84190188 for index D_84190180: reads a 16-bit table word and
// either plays the list at D_84162A30[word] (0x8000 set) or forwards the word to
// func_841051D8, then clears D_84190184. Case 0 reads D_84182A5C + index*8 and,
// when 0x4000 is set, re-indexes through D_84172A18; case 1 reads D_84182A5C +
// index*8 and uses it as an index into D_84172A1A; case 2 reads
// D_84182A5E + index*8. Case 1 leaves its index load unnamed, so uopt keeps it
// as a one-use expression temporary in a `t` register (t5 in the retail body);
// naming it in a local puts it in a global web register instead (score 130).


// PORT: an effect word's pair (0x4000 set: D_84182A18, else D_84172A18) and list (0x8000 set: D_84182A30); the
// decomp indexed D_84172A18 / D_84162A30 with the flag bit in the index.
static u16 *Port_EffectPair(s32 word) {
    return (word & 0x4000) ? D_84182A18[word - 0x4000] : D_84172A18[word];
}
static u16 *Port_EffectList(s32 word) {
    return D_84182A30[word - 0x8000];
}

void Port_MoveShow_Owner(f32 *place, int *yaw) {
    place[0] = D_84190194->displayObject.unk_024.x; place[1] = 0.0f; place[2] = D_84190194->displayObject.unk_024.z;
    *yaw = D_84190194->displayObject.unk_01E.y;
}
int Port_MoveShow_Scripts(int move, int phase, unsigned short *out) {
    s32 v = D_84182A5C[move].effects[phase == 1], n = 0;
    if (phase == 2 && !(v & 0x4000)) return 0;
    if (phase != 1 && (v & 0x4000)) v = Port_EffectPair(v)[phase == 2];
    if (v & 0x8000) { u16 *l = Port_EffectList(v); while (*l != 0) { out[n++] = *l; l++; } }
    else out[n++] = v;
    return n;
}
void func_841052AC(void) {
    s32 index;
    s32 flag;
    s32 value;

    if (D_84190184 == 0) return;
    {
        extern int Port_MoveShow_Plays(int, int); extern void Port_MoveShow_Play(int);
        if (Port_MoveShow_Plays(D_84190180, 0)) { Port_MoveShow_Play(D_84190188 == 2 ? 1 : D_84190188 == 1 ? 2 : 0); D_84190184 = 0; return; }
    }
    switch (D_84190188) {
    case 0:
        index = D_84190180;
        flag = D_84182A5C[index].effects[0];
        if (flag & 0x8000) {
            func_84105250(Port_EffectList(flag), index);
        } else if (flag & 0x4000) {
            value = Port_EffectPair(flag)[0];
            if (value & 0x8000) {
                func_84105250(Port_EffectList(value), index);
            } else {
                func_841051D8(value, index);
            }
        } else {
            func_841051D8(D_84182A5C[index].effects[0], index);
        }
        break;
    case 1:
        index = D_84190180;
        value = Port_EffectPair(D_84182A5C[index].effects[0])[1];
        if (value & 0x8000) {
            func_84105250(Port_EffectList(value), index);
        } else {
            func_841051D8(value, index);
        }
        break;
    case 2:
        index = D_84190180;
        value = D_84182A5C[index].effects[1];
        if (value & 0x8000) {
            func_84105250(Port_EffectList(value), index);
        } else {
            func_841051D8(value, index);
        }
        break;
    }
    D_84190184 = 0;
}
/* mkdraft:func_841052AC end */

/* mkdraft:func_8410545C begin */

void func_8410545C(void) {
    s32 idx;
    s32 value;

    if (D_84190190 != 0) {
        idx = D_8419018C;
        value = D_84182A5C[idx].effects[0]; // PORT: typed (were N64 strides)
        if (value & 0x8000) {
            func_84105250(Port_EffectList(value), idx);
        } else {
            func_841051D8(value, idx);
        }
        D_84190190 = 0;
    }
}
/* mkdraft:func_8410545C end */

void func_841054D4(void) {
    BattleParticle *actor = D_8418C950;
    s32 i;
    S1_unk_D_86002F58_004_000 *model;
    BattleEffectLook *look;
    u32 flags;
    s32 timer;

    for (i = 0; i < 300; i++, actor++) {
        if (actor->active == 0) {
            continue;
        }
        flags = actor->flags;
        if (flags & 0x800) {
            timer = actor->unk_81;
            if (timer != 0) {
                timer = --actor->unk_81;
            }
            if (timer == 0) {
                func_84100030(actor, 0x800);
                model = actor->model;
                if (model == NULL) {
                    continue;
                }
                if (actor->descriptor == NULL) {
                    continue;
                }
                look = ((BattleEffectEmitter *)actor->descriptor)->look; // PORT: typed (was descriptor + 0x14)
                if (look == NULL || look->modelId == 0) {
                    continue;
                }
                model->unk_000.unk_01 |= 1;
                if (look->animId != 0) {
                    actor->model->unk_000.unk_02 |= 0x20;
                }
            }
        } else if (!(flags & 0x80)) {
            actor->frame++;
        }
    }
}

extern void func_841092B8(void *);
void func_841055D8(S1_unk_D_86002F34_00C *arg0) { // PORT: a camera node (was u8 *)
    func_841054D4();
    func_84105B90(arg0);
    func_841052AC();
    func_8410545C();
    func_84107B68();
    func_841029DC();
    func_841092B8(arg0);
    // Observe the queues after their final update, without changing lifetime or
    // claiming that an actor callback finishing also drained its visual work.
    {
        extern int Port_XcheckVisualEnabled(void);
        extern void Port_XcheckVisualProbe(unsigned, unsigned, unsigned,
                                          unsigned, unsigned, unsigned);
        if (Port_XcheckVisualEnabled()) {
            unsigned updates = 0, draws = 0, particles = 0, spawns = 0;
            s32 i;
            for (i = 0; i < 8; i++) {
                if (D_841901C0[i] != NULL) updates |= 1u << i;
                if (D_841901E0[i] != NULL) draws |= 1u << i;
            }
            if (D_8418C950 != NULL) {
                for (i = 0; i < 300; i++) particles += D_8418C950[i].active != 0;
            }
            if (D_84190150 != NULL) {
                for (i = 0; i < 64; i++) spawns += (D_84190150[i].flags & 1) != 0;
            }
            Port_XcheckVisualProbe(updates, draws, D_84190170 != NULL,
                                  (D_84190184 != 0) | ((D_84190190 != 0) << 1),
                                  particles, spawns);
        }
    }
// PORT: D_80094908 is declared in a header
}

// PORT: Gfx_AllocDisplayList is declared in port_types.h
extern void func_84103394(void *);
extern void func_84103478(void *);
extern void func_8410933C(void *);
extern Gfx *D_800D0510;
extern unk_D_84190074 *D_84190074; // PORT: a pointer (was s32)


// PORT: the effects in the world, without the flat ones on the screen. Their matrices go into a buffer of their own, or
// the ordinary drawing after this would find its 364 places used up.
extern Mtx *gPortMirrorMatrix; // 39C70.c
static void Port_DrawMirroredEffects(S1_unk_D_86002F34_00C *scene) {
    unk_D_84190074 *matrices = D_84190074;
    s32 used = D_84190070;
    D_84190074 = Gfx_AllocDisplayList(0x5BE0);
    D_84190070 = 0;
    gSPPerspNormalize(D_800D0510++, scene->unk_24.perspNorm);
    gSPMatrix(D_800D0510++, PORT_PHYS(scene->unk_24.mtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
    gSPMatrix(D_800D0510++, PORT_PHYS(scene->unk_60.p_mtxf), G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
    gSPMatrix(D_800D0510++, gPortMirrorMatrix, G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
    gSPDisplayList(D_800D0510++, D_8416A1C0);
    func_84103394(scene);
    gSPDisplayList(D_800D0510++, D_8416A170);
    D_84190074 = matrices;
    D_84190070 = used;
}

void func_84105630(S1_unk_D_86002F34_00C *arg0, s32 arg1) { // PORT: a camera node (was u8 *)
    // Active scene transform state. Geo_NodePerspective reads the same
    // projection (0x24, 0x28) and camera (0x60) fields.
    //@src/340C0.c
    S1_unk_D_86002F34_00C *scene = D_80094908; // PORT: typed (was u8 *)

    switch (arg1) {
    case 0:
        D_84190074 = Gfx_AllocDisplayList(0x5BE0);
        D_84190070 = 0;
        break;
    case 1:
        break;
    case 2:
        break;
    case 3:
        if (gPortMirrorMatrix != NULL) { // PORT: the water of an arena mod mirrors the effects too (Port_DrawArena)
            Port_DrawMirroredEffects(scene);
            break;
        }
        func_8410933C(arg0);
        gSPPerspNormalize(D_800D0510++, scene->unk_24.perspNorm);
        gSPMatrix(D_800D0510++, PORT_PHYS(scene->unk_24.mtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
        gSPMatrix(D_800D0510++, PORT_PHYS(scene->unk_60.p_mtxf), G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
        gSPDisplayList(D_800D0510++, D_8416A1C0);
        func_84103394(scene);
        {
            extern Gfx *Port_MoveShow_Models(f32 *); static Mtx sScale; f32 scale; Gfx *list = Port_MoveShow_Models(&scale);
            if (list != NULL) {
                guScale(&sScale, scale, scale, scale);
                gSPMatrix(D_800D0510++, PORT_PHYS(&sScale), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
                gSPDisplayList(D_800D0510++, list);
            }
        }
        gSPDisplayList(D_800D0510++, D_8416A170);
        // Projection matrix occupies the last 0x60 bytes of the 0x5BE0-byte buffer.
        guOrtho((Mtx *)((u8 *)D_84190074 + 0x5B80), 0.0f, 320.0f, 0.0f, 240.0f, -2.0f, 2.0f, 1.0f);
        gSPMatrix(D_800D0510++, PORT_PHYS((u8 *)D_84190074 + 0x5B80), // PORT: was (s32 + 0x5B80) & 0x1FFFFFFF
                  G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
        func_84103478(arg0);
        gSPDisplayList(D_800D0510++, D_8416A170);
        break;
    case 4:
        func_84105CF0();
        break;
    }
}

extern void func_84105630(S1_unk_D_86002F34_00C *, s32);
s32 func_8410580C(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2) { // PORT: arg1 is a camera node (was u8 *)
    switch (arg0) {
    case 0:
        func_84105120();
        break;
    case 2:
        func_841055D8(arg1);
        break;
    case 5:
        func_84105630(arg1, arg2);
        break;
    }
    return 0;
}
