#include "global.h"
#include "fragment48.h"
#include "BF50.h"
#include "port_endian.h"
#include "memmap.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void ModelAnim_ClearEventTrack(u8*);
void ModelAnim_ClearTransformChannel(u8*);
void ModelAnim_SetEventFrame(u8*, s16);
void ModelAnim_SetFrame(u8*, s16);
s32 ModelAnim_SetSpeed(u8*, s32);

// PORT: the animation player (ActorAnimPlayer, fragment48.h) was a record read at N64 offsets with the node, the
// sequence and the table held as 32-bit words. A model's animation bank is the host SceneAnimationBank
// (Port_ModelAnimationBank): its track lists hold N64 addresses of big-endian track headers, resolved by
// Util_ConvertAddrToVirtAddr.

SceneAnimationBank *func_87C01730(S1_unk_D_86002F58_004_000 *node) {
    return (SceneAnimationBank *)Port_ModelAnimationBank(node->unk_000.unk_0C, 0);
}

s32 func_87C0177C(s16 *arg0) {
    s32 count;
    s16 *entry;
    s32 valid;

    if (arg0 == NULL) {
        return 0;
    }
    count = 1;
    valid = *arg0 >= 0;
    entry = arg0 + 1;
    while (valid) {
        valid = *entry >= 0;
        count++;
        entry++;
    }
    return count - 1;
}

// the transform track `index` of the node's model: its big-endian header (flags at 0, frame count at 0xA)
u8 *func_87C017D0(S1_unk_D_86002F58_004_000 *node, s32 index) {
    SceneAnimationBank *bank = func_87C01730(node);

    if (index < 0 || bank == NULL || index >= bank->transformCount) {
        return NULL;
    }
    return Util_ConvertAddrToVirtAddr((u32)(uintptr_t)bank->transformTracks[index]);
}

u8 *func_87C0182C(S1_unk_D_86002F58_004_000 *node, s32 index) {
    SceneAnimationBank *bank = func_87C01730(node);

    if (index < 0 || bank == NULL || index >= bank->eventCount) {
        return NULL;
    }
    return Util_ConvertAddrToVirtAddr((u32)(uintptr_t)bank->eventTracks[index]);
}

void func_87C01888(ActorAnimPlayer *arg0, S1_unk_D_86002F58_004_000 *node, const unk_func_87C01910 *table) {
    arg0->node = node;
    arg0->sequence = NULL;
    arg0->animation = -1;
    arg0->position = 0;
    arg0->finished = 0;
    arg0->held = 0;
    arg0->hasEvents = 0;
    arg0->table = table;
    arg0->frame = 0.0f;
    arg0->eventFrame = 0.0f;
    arg0->speed = 1.0f;
}

s32 Display_GetRefreshRate();
s32 func_80008970();

f32 func_87C018C8(void) {
    s32 sp1C;

    sp1C = func_80008970();
    return ((f32) sp1C * 60.0f) / (f32) Display_GetRefreshRate();
}

void func_87C01910(ActorAnimPlayer *arg0) {
    if (arg0->table != NULL && arg0->animation >= 0 && arg0->table[arg0->animation].unk_00 >= 0 &&
        MathUtil_Random_ZeroOne() <= arg0->table[arg0->animation].unk_08) {
        arg0->hasEvents = 1;
        arg0->eventFrame = 0.0f;
    } else {
        arg0->hasEvents = 0;
        arg0->eventFrame = 0.0f;
    }
}

void func_87C019B0(ActorAnimPlayer *arg0, s16 arg1) {
    arg0->animation = arg1;
    func_87C01910(arg0);
}

s32 func_87C019DC(ActorAnimPlayer *arg0) {
    const s16 *indices = arg0->sequence;

    if (indices == NULL) {
        return 0;
    }
    if (indices[arg0->position] == -2) {
        arg0->held = 1;
        return 0;
    }
    arg0->position += 1;
    if (indices[arg0->position] == -2) {
        arg0->held = 1;
        return 0;
    }
    if (indices[arg0->position] < -2) {
        arg0->position = -(indices[arg0->position] + 3);
    }
    func_87C019B0(arg0, indices[arg0->position]);
    return 1;
}

void func_87C01A90(ActorAnimPlayer *entry) {
    s32 value;
    s32 frames;
    f32 step;
    f32 limit;

    if (entry->animation < 0) {
        entry->held = 1;
        return;
    }
    if (entry->held == 0) {
        step = func_87C018C8();
        entry->frame += entry->speed * step * 0.5f;
    }
    if (entry->hasEvents != 0) {
        frames = func_87C02010(entry->node, entry->table[entry->animation].unk_00);
        if (entry->held == 0) {
            step = func_87C018C8();
            entry->eventFrame += entry->speed * step * 0.5f;
        }
        limit = entry->eventFrame;
        if ((f32)frames <= limit) {
            entry->eventFrame = limit - (f32)frames;
            func_87C01910(entry);
        }
    }
    entry->held = 0;
    value = func_87C01FE0(entry->node, entry->animation);
    if ((f32)value <= entry->frame) {
        entry->finished = 1;
        if (func_87C02040(entry->node, entry->animation) != 0) {
            if (entry->sequence != NULL) {
                if (func_87C019DC(entry) == 1) {
                    entry->frame -= (f32)value;
                    func_87C019B0(entry, entry->animation);
                }
            } else {
                entry->frame -= (f32)value;
                func_87C019B0(entry, entry->animation);
            }
        } else if (entry->sequence != NULL) {
            if (func_87C019DC(entry) == 0) {
                entry->frame = (f32)(func_87C01FE0(entry->node, entry->animation) - 1);
                entry->held = 1;
            }
        } else {
            entry->frame = (f32)(func_87C01FE0(entry->node, entry->animation) - 1);
            entry->held = 1;
        }
    }
}

extern void ModelAnim_SetAnimation(void *, s32);

void func_87C01CBC(ActorAnimPlayer *player) {
    s32 frame;
    s16 animation;
    const unk_func_87C01910 *track;

    animation = player->animation;
    if (animation >= 0) {
        ModelAnim_SetAnimation(player->node, animation);
        ModelAnim_SetSpeed((u8 *)player->node, 0);
        ModelAnim_SetFrame((u8 *)player->node, (s16)(s32)player->frame);
        if (player->hasEvents != 0) {
            frame = (s32)player->frame;
            // the table holds 12-byte entries; func_87C01910 also indexes it by the animation index
            track = &player->table[player->animation];
            if (track->unk_04 == 0) {
                frame = (s32)player->eventFrame;
            }
            ModelAnim_SetEventTrack(player->node, track->unk_00);
            ModelAnim_SetEventFrame((u8 *)player->node, (s16)frame);
            return;
        }
        ModelAnim_ClearEventTrack((u8 *)player->node);
        return;
    }
    ModelAnim_ClearTransformChannel((u8 *)player->node /* PORT: extra argument dropped: animation */);
    ModelAnim_ClearEventTrack((u8 *)player->node);
}

void func_87C01DB8(ActorAnimPlayer *arg0, s32 arg1, s32 arg2) {
    s32 original;

    original = arg1;
    if ((arg2 != 0) || (arg1 != arg0->animation)) {
        arg0->frame = 0.0f;
    }
    func_87C019B0(arg0, (s16)arg1);
    arg0->sequence = NULL;
    if (original < 0) {
        arg0->held = 1;
    } else {
        arg0->held = 0;
    }
    arg0->finished = 0;
}

s16 func_87C01E28(ActorAnimPlayer *arg0) {
    return arg0->animation;
}

void func_87C01E30(ActorAnimPlayer *arg0, const s16 *entry, s32 arg2) {
    if ((arg2 == 0) && (entry == arg0->sequence)) {
        return;
    }
    arg0->sequence = entry;
    if (entry != NULL) {
        arg0->position = 0;
        func_87C019B0(arg0, entry[arg0->position]);
        arg0->frame = 0.0f;
    } else {
        func_87C019B0(arg0, -1);
    }
}

void func_87C01E98(ActorAnimPlayer *arg0, f32 arg1, f32 arg2) {
    f32 temp_fv0;
    f32 temp_fv1;
    s32 temp_v0;
    s32 temp_v0_2;

    if (arg0->sequence != NULL) {
        temp_v0 = func_87C0177C((s16 *)arg0->sequence);
        arg0->position = (s16)(s32)((f32)temp_v0 * arg1);
        if (arg0->position >= temp_v0) {
            arg0->position = (s16)(temp_v0 - 1);
        }
        func_87C019B0(arg0, arg0->sequence[arg0->position]);
        temp_v0_2 = func_87C01FE0(arg0->node, arg0->animation);
        temp_fv0 = (f32)temp_v0_2;
        temp_fv1 = temp_fv0 * arg2;
        arg0->frame = temp_fv1;
        if (temp_fv0 <= temp_fv1) {
            arg0->frame = (f32)(temp_v0_2 - 1);
        }
    }
}

void func_87C01F6C(ActorAnimPlayer *arg0, f32 arg1) {
    arg0->speed = arg1;
}

f32 func_87C01F78(ActorAnimPlayer *arg0) {
    return arg0->speed;
}

s32 func_87C01F80(S1_unk_D_86002F58_004_000 *node) {
    SceneAnimationBank *bank = func_87C01730(node);
    return bank != NULL ? bank->transformCount : 0;
}

s32 func_87C01FB0(S1_unk_D_86002F58_004_000 *node) {
    SceneAnimationBank *bank = func_87C01730(node);
    return bank != NULL ? bank->eventCount : 0;
}

s32 func_87C01FE0(S1_unk_D_86002F58_004_000 *node, s32 index) {
    u8 *track = func_87C017D0(node, index);
    return track != NULL ? Port_ReadBE16(track + 0xA) : 0;
}

s32 func_87C02010(S1_unk_D_86002F58_004_000 *node, s32 index) {
    u8 *track = func_87C0182C(node, index);
    return track != NULL ? Port_ReadBE16(track + 0xA) : 0;
}

s32 func_87C02040(S1_unk_D_86002F58_004_000 *node, s32 index) {
    u8 *track = func_87C017D0(node, index);
    return track != NULL ? (Port_ReadBE16(track) & 1) : 0;
}
