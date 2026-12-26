#include "global.h"
#include "fragment64.h"
#include "44E70.h"
#include "4CC20.h"
#include "4EE50.h"
#include "dp_intro.h"
#include "3A00.h"
#include "3280.h"
#include "72C30.h" // PORT: MG_SESSION_MON
#include "fragment64_shared.h" // PORT: MG_SESSION_PLAYER
extern void _bzero(void *, s32);

void Fragment64_IncrementMatchingCounters(u8 *root, s32 slot) {
    s32 row;
    s32 kind;
    u8 *counter;
    u8 value;
    u8 *cursor;
    for (row = 0, cursor = root; row < 4; row++, cursor += 24) {
        if (MG_SESSION_PLAYER(root, row)->flags & MG_PLAYER_SELECTED) { // PORT: the flags byte (was the BE halfword >> 15)
            for (kind = 0; kind < 18; kind++) {
                if (D_87F113D0[kind] == MG_SESSION_MON(root, row, slot)[4]) {
                    counter = &((Fragment64CounterRow *)(root + 0x2194))[row].counts[kind];
                    break;
                }
            }
            value = *counter;
            if (value < 255) {
                *counter = value + 1;
            } else {
                *counter = 255;
            }
        }
    }
}

void func_87F09870(s32 *arg0) { _bzero(arg0, 0x1C); *arg0 = 0; }

extern void Audio_PlayDefaultSound(u16);
void func_87F0989C(void *arg0) {
    (*(s32 *)((u8 *)(arg0) + (0))) = 1;
    (*(s32 *)((u8 *)(arg0) + (0x18))) = 0;
    (*(s32 *)((u8 *)(arg0) + (0x14))) = -0x100;
    (*(f32 *)((u8 *)(arg0) + (4))) = 160.0f;
    (*(f32 *)((u8 *)(arg0) + (0xC))) = 0.0f;
    (*(f32 *)((u8 *)(arg0) + (0x10))) = 0.0f;
    (*(f32 *)((u8 *)(arg0) + (8))) = 240.0f;
    Audio_PlayDefaultSound(0xCF11);
}

void Fragment64_AdvancePanelAnimation(Fragment64MotionState *state) {
    s32 mode;
    s32 frame;
    s32 angle;
    f32 phase;
    mode = state->mode;
    if (mode == 0) return;
    switch (mode) {
    case 1:
        state->velocity -= 1.470000029f;
        state->y += state->velocity;
        if (state->y < 108.0f) {
            state->frame = 0;
            state->y = 108.0f;
            state->mode = 2;
            Audio_PlayDefaultSound(0xCF10);
            return;
        }
    case 5:
        return;
    case 2:
        frame = state->frame;
        phase = (((f32)frame * 180.0f) / 7.0f) * 182.0416718f;
        if (phase >= 0.0f) angle = (s32)(phase + 0.5f);
        else angle = (s32)(phase - 0.5f);
        state->width = (1.0f - D_80088E50[(u16)angle >> 4]) * 90.0f;
        state->frame++;
        state->x = 160.0f - state->width * 0.5f;
        if (state->frame >= 8) {
            state->frame = 0;
            state->mode = 3;
        }
        if (state->frame == 3) {
            Audio_PlayDefaultSound(0xCF17);
            return;
        }
        break;
    case 3:
        frame = state->frame;
        state->color.a = (u32)(((f32)frame * 255.0f) / 8);
        state->frame++;
        if (state->frame >= 9) {
            state->frame = 0;
            state->mode = 5;
        }
        break;
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
void Fragment64_DrawExpandingPanel(Fragment64MotionState *state) {
    F64TextureExtent *texture;
    if (state->mode != 0) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        texture = (F64TextureExtent *)ResourceManager_GetTexture(444, 0);
        Texture_LoadBlock((u8 *)texture);
        GfxRect_DrawTextured(
            ((state->x >= 20.0f) ? (s32)(((state->x - 20.0f)) + 0.5f) : (s32)(((state->x - 20.0f)) - 0.5f)),
            ((state->y >= 0.0f) ? (s32)((state->y) + 0.5f) : (s32)((state->y) - 0.5f)),
            (((state->width + 20.0f) >= 0.0f) ? (s32)(((state->width + 20.0f)) + 0.5f) : (s32)(((state->width + 20.0f)) - 0.5f)),
            texture->height,
            0, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(
            ((state->x >= 0.0f) ? (s32)((state->x) + 0.5f) : (s32)((state->x) - 0.5f)) + ((state->width >= 0.0f) ? (s32)((state->width) + 0.5f) : (s32)((state->width) - 0.5f)),
            ((state->y >= 0.0f) ? (s32)((state->y) + 0.5f) : (s32)((state->y) - 0.5f)),
            texture->width,
            texture->height,
            (texture->width - 1) << 5, 0, -1024, 1024, 0);
        gDPPipeSync(D_800D0510++);
        gDPSetCombineLERP(D_800D0510++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0,
                                      0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0);
        gDPSetPrimColor(D_800D0510++, 0, 0, state->color.r, state->color.g, state->color.b, state->color.a);
        Texture_Draw(70, 115, ResourceManager_GetTexture(445, 0), 0, 0);
        gSPDisplayList(D_800D0510++, D_80094F50);
    }
}

extern void *UiScript_Load(s32);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: UiScript_Build is declared in 4EE50.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void UiScript_LoadResources(u8 *, s32 *);

// The player panel shown before a game starts (state + 0x73C54 in furret, +0x724 in donphan ...): four UI scripts
// (archives 0x5D-0x60, one per panel size) and their node trees, and the input reader that confirms it.
// PORT: as host struct Fragment64PanelState (the archives and trees are pointers; the decomp kept them in s32).
void func_87F09EBC(Fragment64PanelState *state, u8 *session) {
    void *pool;
    s32 status;
    s32 i;

    func_87F0E390(&state->input, session);
    for (i = 0; i < 4; i++) {
        state->archives[i] = UiScript_Load(0x5D + i);
        if (state->archives[i] != 0) {
            pool = MainPool_AllocState(main_pool_get_available(), 0);
            state->trees[i] = (Fragment64ModelPosition *)UiScript_Build(pool, state->archives[i]);
            MainPool_FinalizeAllocation(pool);
        }
    }
    for (i = 0; i < 4; i++) {
        UiScript_LoadResources((u8 *)state->archives[i], &status);
        state->status |= status;
    }
    ResourceManager_LoadTextureFile(444);
    ResourceManager_LoadTextureFile(445);
    state->flags = 0;
    state->model = state->model_one;
    state->model->unk_0A = -0xF0;
    state->wait_frames = 0;
    state->elapsed_frames = 0;
    state->y = -240.0f;
    state->velocity = 0.0f;
}
extern void func_87F0A688(TreeNode_80050428 *, s32, s32);
extern void Audio_PlaySoundWithDuration(u16, u8);
extern void Audio_PlayMusic(s32);
void Fragment64_StartPlayerPanel(Fragment64PanelState *state, u8 *root, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    s32 count;
    u8 enabled;
    enabled = root[US_JP(0x2182, 0x201A)];
    if (!(state->flags & 1)) {
        s32 active[4];
        s32 ids[4];
        //!bug: Retail's fourth selection overwrites ids[0]; the four-player model does not read chosen.
        s32 chosen[3];
        s32 i, j;
        state->flags |= 1;
        active[0] = (arg3 != 0);
        active[1] = (arg4 != 0);
        active[2] = (arg5 != 0);
        active[3] = (arg6 != 0);
        ids[0] = (enabled & 1) ? 5 : 1;
        ids[1] = (enabled & 2) ? 6 : 2;
        ids[2] = (enabled & 4) ? 7 : 3;
        ids[3] = (enabled & 8) ? 8 : 4;
        count = (arg3 != 0) + (arg4 != 0) + (arg5 != 0) + (arg6 != 0);
        for (i = 0; i < count; i++) {
            chosen[i] = 0;
            for (j = 0; j < 4; j++) {
                if (active[j] != 0) {
                    active[j] = 0;
                    chosen[i] = ids[j];
                    break;
                }
            }
        }
        switch (count) {
        case 0:
        case 4:
            state->model = state->default_model;
            break;
        case 1:
            state->model = state->model_one;
            func_87F0A688((TreeNode_80050428 *)state->model, 0x504C5F31, chosen[0]);
            break;
        case 2:
            state->model = state->model_two;
            func_87F0A688((TreeNode_80050428 *)state->model, 0x504C5F31, chosen[0]);
            func_87F0A688((TreeNode_80050428 *)state->model, 0x504C5F32, chosen[1]);
            break;
        case 3:
            state->model = state->model_three;
            func_87F0A688((TreeNode_80050428 *)state->model, 0x504C5F31, chosen[0]);
            func_87F0A688((TreeNode_80050428 *)state->model, 0x504C5F32, chosen[1]);
            func_87F0A688((TreeNode_80050428 *)state->model, 0x504C5F33, chosen[2]);
            break;
        }
        state->model->unk_0A = -240;
        state->wait_frames = 0;
        state->elapsed_frames = 0;
        state->y = -240.0f;
        state->velocity = 0.0f;
        if (root[0x2180] == 1) {
            // PORT: the round's winners get the "selected" flag (bit 15 of the halfword at record + 0x14, a big-endian
            // bitfield on the N64): the flags byte on the host. The little-endian bitfield wrote bit 0 of the other
            // byte, so the game's winners were never marked and the Pokemon Quiz alone picked every round's winner.
            s32 winners[4] = { arg3, arg4, arg5, arg6 };
            s32 k;
            for (k = 0; k < 4; k++) {
                MinigamePlayerRecord *record = MG_SESSION_PLAYER(root, k);
                record->flags = (record->flags & ~MG_PLAYER_SELECTED) | (winners[k] != 0 ? MG_PLAYER_SELECTED : 0);
            }
        }
        if (state->model != state->default_model) {
            Audio_PlayMusic(55);
            Audio_PlaySoundWithDuration(0xCA0F, 36);
        } else {
            Audio_PlayMusic(56);
            Audio_PlaySoundWithDuration(0x1E09, 40);
        }
        if ((root[US_JP(0x2180, 0x2018)] == 1) && (count != 1)) {
            state->flags |= 4;
            func_87F09870((s32 *)&state->panel);
        }
    }
}

s32 Fragment64_UpdateBounceAndConfirm(Fragment64PanelState *state) {
    Fragment64MotionState *panel;
    s32 done;
    u16 buttons;

    done = 0;
    buttons = func_87F0E610(&state->input, Display_GetRefreshRate());
    if (state->flags & 1) {
        state->velocity += 58.80000305f / (f32)Display_GetRefreshRate();
        state->y += state->velocity;
        if (state->y > 0.0f) {
            state->y = 0.0f;

            state->velocity = state->velocity * -0.3000000119f;
            if (!(state->flags & 2) && (state->flags & 4)) {
                func_87F0989C(&state->panel);
            }
            state->flags |= 2;
        }
        panel = &state->panel;
        if (state->y >= 0.0f) {
            state->model->unk_0A = (s32)(state->y + 0.5f);
        } else {
            state->model->unk_0A = (s32)(state->y - 0.5f);
        }
        if (state->flags & 2) {
            state->elapsed_frames++;
            if (state->elapsed_frames == 120) Audio_PlayMusic(80);
            state->wait_frames++;
            if (state->wait_frames >= 61) {
                state->wait_frames = 60;
                if (buttons & 0x8000) {
                    done = 1;
                    state->flags = 0;
                }
                if (done == 1) {
                    Audio_PlayDefaultSound(0xCF02);
                    if (state->elapsed_frames < 120) Audio_PlayMusic(80);
                }
            }
        }
        Fragment64_AdvancePanelAnimation(panel);
    }
    return done;
}

extern void UiTree_Draw(u8 *arg0);// PORT: as defined in game/src/4F800.c
void func_87F0A5BC(Fragment64PanelState *state) {
    UiTree_Draw((u8 *)state->model);
    Fragment64_DrawExpandingPanel(&state->panel);
}
