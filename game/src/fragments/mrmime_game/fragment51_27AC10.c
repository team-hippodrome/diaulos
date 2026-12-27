#include "global.h"
#include "fragment51.h"
#include "fragments/minigame_actor_framework/fragment48.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void func_86305C48(void*, void*, f32);



/* PORT: the per-player collision scratch is unk_func_86305B44 (host sized, typed pointers); the player slot is
 * entry, its record node (Fragment51PlayerRecord), the ball slot ball. */
void func_86304DF0(f32 *arg0, f32 *arg1, f32 *arg2, MinigameModelSlot *arg3, Fragment51PlayerRecord *arg4) {
    f32 var_fv1;
    f32 frac;
    f32 scale;
    s32 temp_v0;
    s32 temp_lo;
    s32 var_a0;

    if (arg3->flags & 0x40000000) {
        temp_v0 = arg3->frames;
        if (temp_v0 < 0xB) {
            temp_lo = temp_v0 / 3;
            var_a0 = temp_lo + 1;
            if (temp_lo == 0xA) {
                var_a0 = 0;
            }
            frac = (f32)(temp_v0 % 3) / 3.0f;
            var_fv1 = (D_86307464[temp_lo] * (1.0f - frac)) + (D_86307464[var_a0] * frac);
        } else {
            var_fv1 = D_86307464[0];
        }
    } else {
        var_fv1 = D_86307464[0];
    }
    scale = 0.15f;
    arg0[0] = (arg4->spawn_x * var_fv1 * scale) + arg3->model.unk_024.x;
    arg0[1] = (arg4->spawn_y * var_fv1 * scale) + arg3->model.unk_024.y;

    arg1[0] = arg0[0] - (arg4->axis_x * 60.0f);
    arg1[1] = arg0[1] - (arg4->axis_y * 60.0f);
    arg1[2] = (arg4->axis_x * 60.0f) + arg0[0];
    arg1[3] = (arg4->axis_y * 60.0f) + arg0[1];
    arg1[4] = arg4->companion_x - (arg4->axis_x * 60.0f);
    arg1[5] = arg4->companion_y - (arg4->axis_y * 60.0f);
    arg1[6] = (arg4->axis_x * 60.0f) + arg4->companion_x;
    arg1[7] = (arg4->axis_y * 60.0f) + arg4->companion_y;

    arg2[0] = arg0[0] - arg4->companion_x;
    arg2[1] = arg0[1] - arg4->companion_y;
}

void func_8630500C(unk_func_86305B44 *a) {
    // PORT: the length is an f32 (the decomp's (s32) read of it converted the bits as an integer)
    func_86305C48(a->ball, a->anchor, a->length);
}

extern void Audio_PlaySoundWithPan(u16, void *);
void func_86305038(unk_func_86305B44 *arg0, u8 *arg1) {
    f32 x;
    s8 position[2];
    u16 sound;
    f32 y;
    f32 length;

    x = *(f32 *)(arg1 + 16);
    y = *(f32 *)(arg1 + 20);
    length = sqrtf(x * x + y * y);
    sound = 28419;
    if (0.0569999963f < length) {
        sound = 28426;
    } else if (arg0->entry->flags & 0x40000000) {
        sound = 28423;
    } else if (0.03f < length) {
        sound = 28425;
    } else if (0.012f < length) {
        sound = 28424;
    }
    func_87C03B60(((u8 *)D_863075D8) + 36700, &arg0->ball->model.unk_024, position);
    Audio_PlaySoundWithPan(sound, position);
    if (sound == 28426 || sound == 28423) {
        Audio_PlaySoundWithPan(28428, position);
    }
}

extern f32 func_87D0059C(f32 *, f32 *);
void func_86305144(unk_func_86305B44 *arg0, s32 arg1) {
    f32 y;
    f32 x;
    f32 dy;
    f32 dx;
    f32 speed;
    f32 t;
    u8 *sub;
    f32 ax;
    f32 bx;
    MinigameModelSlot *ball = arg0->ball;
    MinigameModelSlot *entry = arg0->entry;
    Fragment51PlayerRecord *node = arg0->node;

    sub = ball->data;
    t = arg0->alpha * 1.3f - 0.15f;
    ax = arg0->segStart[0];
    bx = arg0->segEnd[0];
    x = (f32)ax + bx * t; // cast makes ugen load ax first, like retail
    y = arg0->segEnd[1] * t + arg0->segStart[1];
    t = sqrtf(ball->unk_10.y * ball->unk_10.y + ball->unk_10.x * ball->unk_10.x);
    speed = t;
    if (arg1 != 0) {
        dx = x - ((ax + bx * 0.5f) + (ax + bx * 0.5f) - entry->model.unk_024.x);
        dy = y - ((arg0->segStart[1] + arg0->segEnd[1] * 0.5f) + (arg0->segStart[1] + arg0->segEnd[1] * 0.5f) - entry->model.unk_024.y);
    } else {
        if (x == 0) {} // FAKE
        dx = x - entry->model.unk_024.x;
        dy = y - entry->model.unk_024.y;
    }
    func_87D0059C(&dx, &dy);
    speed += 1.0f; if (*(f32 *)MM_ADDR(0x8F34) < speed) { // one line: as1 schedules the 1.0f mtc1 like retail
        speed = *(f32 *)MM_ADDR(0x8F34);
    }
    ball->unk_10.x = dx * speed;
    ball->unk_10.y = dy * speed;
    *(f32 *)(sub + 0x10) = node->spawn_x + (node->position_x - entry->model.unk_024.x);
    *(f32 *)(sub + 0x14) = node->spawn_y + (node->position_y - entry->model.unk_024.y);
    *(f32 *)(sub + 0x10) = *(f32 *)(sub + 0x10) / 8.14587f * 0.06f;
    *(f32 *)(sub + 0x14) = *(f32 *)(sub + 0x14) / 8.14587f * 0.06f;
    if ((entry->flags << 1) < 0 && entry->frames >= 3 && entry->frames < 0x18) {
        *(f32 *)(sub + 0x18) = 2.0f;
        ball->flags |= 0x02000000;
        ball->flags &= ~0x01000000;
        ball->frames = 0;
    } else {
        *(f32 *)(sub + 0x18) *= 0.5f;
        ball->flags &= ~0x02000000;
        ball->flags &= ~0x01000000;
    }
    func_863007B8(node);
    if (arg1 == 0) {
        sub[0x21] = arg0->index;
    }
    if (*(s32 *)D_863075D8 == 4) {
        func_86305038(arg0, sub);
    }
}

extern void func_86305144(unk_func_86305B44 *, s32);
extern s32 func_86304CA8(MinigameModelSlot *, Vec2f *, Vec2f *, Vec2f *, Vec2f *, f32 *, f32 *);

s32 func_86305448(unk_func_86305B44 *arg0) {
    s32 result;
    Vec2f anchor;
    f32 va;
    f32 vb;
    f32 vc;
    f32 vd;
    f32 *prev = arg0->ball->data;
    s32 flag;

    result = 1;
    va = F51A(arg0, 0x20) - prev[0];
    vb = F51A(arg0, 0x24) - prev[1];
    vc = F51A(arg0, 0x28) - prev[0];
    vd = F51A(arg0, 0x2C) - prev[1];

    if (va * vd >= vc * vb) {
        anchor.x = arg0->node->spawn_x;
        anchor.y = arg0->node->spawn_y;
        flag = 0;
    } else {
        anchor.x = -arg0->node->spawn_x;
        anchor.y = -arg0->node->spawn_y;
        flag = 1;
    }
    if (func_86304CA8(arg0->ball, (Vec2f *)(prev + 2), (Vec2f *)&F51A(arg0, 0x20), (Vec2f *)&F51A(arg0, 0x40),
                      &anchor, &arg0->alpha, &arg0->length) != 0) {
        arg0->anchor[0] = anchor.x;
        arg0->anchor[1] = anchor.y;
        arg0->segStart = &F51A(arg0, 0x20);
        arg0->segEnd = &F51A(arg0, 0x40);
        func_8630500C(arg0);
        func_86305144(arg0, flag);
        result = 0;
    }
    return result;
}

s32 func_8630557C(unk_func_86305B44 *arg0, MinigameModelSlot *arg1, f32 *arg2, f32 arg3, f32 arg4, s32 *arg5) {
    s32 result = 0;

    arg0->anchor[0] = arg1->model.unk_024.x - arg2[0];
    arg0->anchor[1] = arg1->model.unk_024.y - arg2[1];
    arg0->length = sqrtf(arg0->anchor[1] * arg0->anchor[1] + arg0->anchor[0] * arg0->anchor[0]);
    if (arg0->length < 21.0f) {
        if (0.0f == arg0->length) {
            arg0->anchor[0] = arg3;
            arg0->anchor[1] = arg4;
        }
        arg0->length = 21.0f - arg0->length;
        func_87D0059C(&arg0->anchor[0], &arg0->anchor[1]);
        if (arg0->anchor[1] * arg0->node->spawn_y + arg0->node->spawn_x * arg0->anchor[0] < 0.0f) {
            *arg5 = 1;
        } else {
            *arg5 = 0;
        }
        result = 1;
    }
    return result;
}

s32 func_86305694(unk_func_86305B44 *arg0) {
    s32 result;
    s32 dot_negative;
    f32 *start;
    f32 *probe;

    probe = &F51A(arg0, 0x20);
    start = probe;
    result = 1;
    if (func_8630557C(arg0, arg0->ball, probe, -F51A(arg0, 0x40), -F51A(arg0, 0x44), &dot_negative) != 0) {
        arg0->alpha = 0.0f;
        arg0->segStart = start;
        arg0->segEnd = &F51A(arg0, 0x40);
        func_8630500C(arg0);
        func_86305144(arg0, dot_negative);
        result = 0;
    } else if (func_8630557C(arg0, arg0->ball, &F51A(arg0, 0x28), F51A(arg0, 0x40), F51A(arg0, 0x44), &dot_negative) != 0) {
        arg0->alpha = 1.0f;
        arg0->segStart = start;
        arg0->segEnd = &F51A(arg0, 0x40);
        func_8630500C(arg0);
        func_86305144(arg0, dot_negative);
        result = 0;
    }
    return result;
}

void func_86305790(void) {}
void func_86305790_padding(void) {}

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


M2C_UNK func_87D00648(u8 *, u8 *, u8 *);      /* extern */

void func_863057A0(u8 *arg0, u8 *arg1, u8 *arg2, u8 *arg3, f32 arg4, f32 arg5) {
    M2C_FIELD(arg0, f32 *, 0) = (f32) (M2C_FIELD(arg3, f32 *, 0) - M2C_FIELD(arg2, f32 *, 0));
    M2C_FIELD(arg0, f32 *, 4) = (f32) (M2C_FIELD(arg3, f32 *, 4) - M2C_FIELD(arg2, f32 *, 4));
    if ((M2C_FIELD(arg0, f32 *, 0) != 0.0f) || (M2C_FIELD(arg0, f32 *, 4) != 0.0f)) {
        func_87D00648(arg1, arg2, arg3);
        func_87D0059C((f32 *)arg1, (f32 *)(arg1 + 4));
        return;
    }
    M2C_FIELD(arg1, f32 *, 0) = arg4;
    M2C_FIELD(arg1, f32 *, 4) = arg5;
}
extern f32 func_87D0059C(f32 *, f32 *);
extern s32 func_87D00670(f32 *, f32 *, f32 *, f32 *, void *, f32 *);


void func_86305840(unk_func_86305B44 *arg0) {
    Vec2f vector;
    Vec2f point;
    Vec2f direction;
    f32 lateral;
    f32 progress;
    f32 offset;
    f32 radius;
    MinigameModelSlot *ball = arg0->ball;

    point.x = F51A(arg0, 0x18);
    point.y = F51A(arg0, 0x1C);
    direction.x = -arg0->node->spawn_x;
    direction.y = -arg0->node->spawn_y;
    vector.x = F51A(arg0, 0x40);
    vector.y = F51A(arg0, 0x44);
    func_87D0059C(&vector.x, &vector.y);
    if (func_87D00670(&F51A(arg0, 0x10), &vector.x, &lateral, &point.x,
                      &direction, &progress) != 0 &&
        progress > 21.0f && progress < 85.0f &&
        lateral > -22.0f && lateral < 22.0f) {
        radius = sqrtf(ball->unk_10.y * ball->unk_10.y + ball->unk_10.x * ball->unk_10.x);
        if (lateral > 0.0f) {
            offset = lateral - 22.0f;
        } else {
            offset = lateral - (-22.0f);
        }
        ball->model.unk_024.x = ball->model.unk_024.x + vector.x * offset;
        ball->model.unk_024.y = ball->model.unk_024.y + vector.y * offset;
        vector.x += direction.x * 2.0f;
        vector.y += direction.y * 2.0f;
        func_87D0059C(&vector.x, &vector.y);
        ball->unk_10.x = vector.x * radius;
        ball->unk_10.y = vector.y * radius;
    }
}

void func_86305A04(unk_func_86305B44 *arg0) {
    func_86304DF0(&F51A(arg0, 0x18), &F51A(arg0, 0x20), &F51A(arg0, 0x68), arg0->entry, arg0->node);
    F51A(arg0, 0x40) = F51A(arg0, 0x28) - F51A(arg0, 0x20);
    F51A(arg0, 0x44) = F51A(arg0, 0x2C) - F51A(arg0, 0x24);
    func_863057A0((u8 *)&F51A(arg0, 0x50), (u8 *)&F51A(arg0, 0x60), (u8 *)&F51A(arg0, 0x30), (u8 *)&F51A(arg0, 0x20),
                  -F51A(arg0, 0x40), -F51A(arg0, 0x44));
    func_863057A0((u8 *)&F51A(arg0, 0x48), (u8 *)&F51A(arg0, 0x58), (u8 *)&F51A(arg0, 0x28), (u8 *)&F51A(arg0, 0x38),
                  F51A(arg0, 0x40), F51A(arg0, 0x44));
    arg0->dot = arg0->node->spawn_y * F51A(arg0, 0x6C) + F51A(arg0, 0x68) * arg0->node->spawn_x;
    arg0->ball = MM_HOST->poolDB4.head;
    while (arg0->ball != NULL) {
        F51A(arg0, 0x10) = arg0->ball->model.unk_024.x;
        F51A(arg0, 0x14) = arg0->ball->model.unk_024.y;
        if (func_86305448(arg0)) {
            func_86305694(arg0);
        }
        func_86305840(arg0);
        arg0->ball = arg0->ball->next;
    }
    arg0->node->companion_x = F51A(arg0, 0x18);
    arg0->node->companion_y = F51A(arg0, 0x1C);
}

extern void func_86305A04(unk_func_86305B44 *);

void func_86305B44(void) {
    unk_func_86305B44 state;

    memset(&state, 0, sizeof(state));
    state.entry = MM_HOST->playerSlots;
    state.index = 0;
    do {
        state.node = state.entry->data;
        if (state.node->companion != NULL) {
            func_86305A04(&state);
        }
        state.index++;
        state.entry++;
    } while (state.index < 4);
}
