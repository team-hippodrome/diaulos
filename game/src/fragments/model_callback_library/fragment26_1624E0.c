#include "global.h"
#include "fragment26.h"


// PORT: the callback's node is the host graph node (was a flat N64 view {pad[4]; flag; pad[12]; range}): the flag is
// the previous sibling's render bit (bit 0 of unk_01, as Stadium 1's GraphNode.prevSibling->flags), the range the
// callback data (three big-endian u16 in ROM models). The model part's animation is S1_unk_D_86002F58_004_000.unk_040.
static AnimationFrameRange26 Port_PdlFrameRange(const void *data) {
    const u8 *p = data;
    AnimationFrameRange26 range = { 0xFFFF, 0, 0 };

    if (p != NULL) {
        range.animationId = (u16)((p[0] << 8) | p[1]);
        range.firstFrame = (u16)((p[2] << 8) | p[3]);
        range.lastFrame = (u16)((p[4] << 8) | p[5]);
    }
    return range;
}

/**
 * Geo callback. Sets the previous sibling's render bit while the current model part plays the animation and inclusive
 * frame range in the callback data, and clears it otherwise. Same body as Stadium 1's DisplayList_SetFlagInRange
 * (model_callback_library_2590C0.c there).
 */
void DisplayList_SetFlagInRange(s32 arg0, S1_GraphNode *arg1) {
    s32 temp_a2;
    s32 var_v1;
    AnimationFrameRange26 range;
    AnimationFrameRange26 *temp_v0 = &range;
    S1_unk_D_86002F58_004_000 *model = D_8009491C;

    if (arg0 == 2) {
        range = Port_PdlFrameRange(arg1->unk_14);
        var_v1 = 0;
        if (model->unk_040.unk_00 == temp_v0->animationId) {
            temp_a2 = ((s32) model->unk_040.unk_08 >> 16) & 0xFFFF;
            if ((temp_a2 >= (s32) temp_v0->firstFrame) && ((s32) temp_v0->lastFrame >= temp_a2)) {
                var_v1 = 1;
            }
        }
        if (var_v1 == 1) {
            arg1->unk_04->unk_01 |= 1;
            return;
        }
        arg1->unk_04->unk_01 &= 0xFFFE;
    }
}

/**
 * Geo callback. The inverse of DisplayList_SetFlagInRange: the previous sibling is drawn outside the range.
 */
void DisplayList_SetFlagOutOfRange(s32 arg0, S1_GraphNode *arg1) {
    s32 temp_a2;
    s32 var_v1;
    AnimationFrameRange26 range;
    AnimationFrameRange26 *temp_v0 = &range;
    S1_unk_D_86002F58_004_000 *model = D_8009491C;

    if (arg0 == 2) {
        range = Port_PdlFrameRange(arg1->unk_14);
        var_v1 = 1;
        if (model->unk_040.unk_00 == temp_v0->animationId) {
            temp_a2 = ((s32) model->unk_040.unk_08 >> 16) & 0xFFFF;
            if ((temp_a2 >= (s32) temp_v0->firstFrame) && ((s32) temp_v0->lastFrame >= temp_a2)) {
                var_v1 = 0;
            }
        }
        if (var_v1 == 1) {
            arg1->unk_04->unk_01 |= 1;
            return;
        }
        arg1->unk_04->unk_01 &= 0xFFFE;
    }
}

// PORT: the callback sits on a shadow-texture node (type 0x1A, S1_unk_D_86002F34_alt10: unk_1C texture index,
// unk_20 texture event track), as on Smeargle's tail (its paint colour): at init it moves the node's event track into
// the callback data and turns the event lookup off (-1); at each draw it picks the texture from that event track, using
// the model's variant (SceneObject_SetModelVariant, poolIndex) as the frame. The event track is model data: a header
// with the frame count at 0x0A and the N64 addresses of the {u16 keyCount, u16 baseIndex} index records at 0x0C and of
// the u8 values at 0x10, big-endian in ROM models (the decomp read it through a flat N64 view of the node).
static u16 Port_EventU16(const void *base, s32 offset) { // raw-ness from the table's own address
    const u8 *p = (const u8 *)base + offset;
    return Port_VIsRaw(base) ? Port_ReadBE16(p) : *(const u16 *)p;
}
static u32 Port_EventU32(const void *base, s32 offset) {
    const u8 *p = (const u8 *)base + offset;
    return Port_VIsRaw(base) ? Port_ReadBE32(p) : *(const u32 *)p;
}

extern s32 ModelAnim_ResolveEventIndex(s32 frame, EventIndex *indices, s32 track);
void func_81003D50(S1_unk_D_86002F34_alt10 *node, s32 frame, void *track) {
    const u8 *records = (const u8 *)Util_ConvertAddrToVirtAddr(Port_EventU32(track, 0x0C));
    const u8 *values = (const u8 *)Util_ConvertAddrToVirtAddr(Port_EventU32(track, 0x10));
    s32 slot = (s32)(intptr_t)node->unk_00.unk_14;
    EventIndex index;

    node->unk_20 = -1;
    index.keyCount = Port_EventU16(records, slot * 4);
    index.baseIndex = Port_EventU16(records, slot * 4 + 2);
    node->unk_1C = values[ModelAnim_ResolveEventIndex(frame, &index, 0)];
}

// PORT: D_80094920 is declared in 229E0.h
void func_81003DAC(s32 arg0, S1_unk_D_86002F34_alt10 *node) {
    s32 frame;
    void *track;

    switch (arg0) {
        case 0:
            node->unk_00.unk_14 = (void *)(intptr_t)node->unk_20; // PORT: the track index kept in the callback data
            break;
        case 2:
            if ((D_8009491C != NULL) && (D_80094920 != NULL)) {
                frame = (s8)((S1_unk_D_86002F58_004_000 *)D_8009491C)->poolIndex; // PORT: typed (was byte 0xA6)
                // PORT: the type 0xE node's getAnimationBank (was a call through N64 +0x2C); its first event track
                // is an N64 address in the model data
                track = (void *)Util_ConvertAddrToVirtAddr(
                    (uintptr_t)((void **)((SceneProcessedModel *)Port_ModelAnimationBank(D_80094920, 0))->eventTracks)[0]);
                if (frame < 0 || frame >= Port_EventU16(track, 0x0A)) {
                    frame = 0;
                }
                func_81003D50(node, frame, track);
            }
            break;
        default:
            break;
    }
}
