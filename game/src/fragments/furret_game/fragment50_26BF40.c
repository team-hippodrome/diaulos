#include "global.h"
#include "72C30.h" // PORT: MinigameSession (MG_SESSION_MON)
#include "fragment50.h"
#include "fragments/minigame_actor_framework/fragment48.h"
#include "fragments/minigame_physics_support/fragment65.h"
#include "fragment64_shared.h"


/* The first 24 bytes of the per-player model metadata. */

extern void ModelAnim_SetAnimation(u8 *, s32);
extern void ModelAnim_SetFrame(u8 *, s16);
extern void func_862055F0(MinigameModelSlot *, s32, s32);
extern s32 Audio_PlaySoundForPlayer(s32, u8, u8 *);
extern s32 ModelAnim_IsFinished(u8 *);
extern s32 ModelAnim_GetFrame(u8 *);
/* PORT: func_87F02684 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
extern s32 func_8620581C(s32, MinigameModelSlot *, MinigameModelSlot *);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
extern s32 ModelAnim_HasCrossedFrame(u8 *, s16);
extern void Audio_PlaySoundWithPan(u16, void *);
// PORT: func_87F025B8 is declared in port_types.h

void SceneModel_InitPlayerAttachment(MinigameModelSlot *source, s32 player_index) {
    MinigameModelSlot *flag_model = &FURRET_HOST->markers.slots[player_index];
    MinigamePlayerBadge *record = &FURRET_HOST->markers.badges[player_index];

    flag_model->flags &= ~0x10000000;
    record->anchor = &source->model;
    record->offset.x = 0.0f;
    record->offset.z = 0.0f;
    record->offset.y = 180.0f;
    flag_model->model.unk_030.x = 4.0f;
    flag_model->model.unk_030.y = 4.0f;
    flag_model->model.unk_030.z = 4.0f;
    record->color[0] = 255;
    record->color[1] = 255;
    record->color[2] = 255;
    record->color[3] = 150;
}

void func_862055E8(void) {
}


void func_862055F0(MinigameModelSlot *arg0, s32 arg1, s32 arg2) {
    f32 temp_fv0;
    u8 *global;
    u8 *choice;
    f32 *direction;

    global = (u8 *)D_8620E198;
    arg1 = *(u8 *)((u8 *)((u64 *)global + arg1 * 3) + 0x73BD2);
    choice = (u8 *)D_86208F28 + (arg2 << 6);
    direction = (f32 *)choice + arg1 * 3;

    arg0->model.unk_024.x = *(f32 *)choice - *(f32 *)(global + 0xCC) * ((5.0f * *(f32 *)(global + 0xD8)) * (direction[3] * 18.0f));
    global = (u8 *)D_8620E198;
    arg0->model.unk_024.z = *(f32 *)(choice + 8) - *(f32 *)(global + 0xCC) * ((5.0f * *(f32 *)(global + 0xD8)) * (direction[5] * 18.0f));
    arg0->model.unk_024.y = 30.0f;
    temp_fv0 = *(f32 *)((u8 *)D_8620E198 + 0xD8) * 0.4f;
    arg0->model.unk_030.z = temp_fv0;
    arg0->model.unk_030.y = temp_fv0;
    arg0->model.unk_030.x = temp_fv0;
    switch (arg1) {
    case 0:
        arg0->model.unk_01E.y = -0x6000;
        break;
    case 1:
        arg0->model.unk_01E.y = 0x6000;
        break;
    case 2:
        arg0->model.unk_01E.y = -0x2000;
        break;
    case 3:
        arg0->model.unk_01E.y = 0x2000;
        break;
    }
}

void func_86205724(s32 index) {}

void func_8620572C(s32 index, f32 *origin, f32 *direction) {}


void func_8620573C(f32 *arg0, f32 *arg1) {
    f32 first;
    f32 third;

    first = *(f32 *)((u8 *)D_8620E198 + 0x18) * arg1[0];
    arg0[0] += first + first;
    arg0[1] += *(f32 *)((u8 *)D_8620E198 + 0x18) * 4.25f;
    third = *(f32 *)((u8 *)D_8620E198 + 0x18) * arg1[2];
    arg0[2] += third + third;
}

void SceneMotion_RemoveInwardVelocity(MinigameModelSlot *object, f32 *normal) {
    f32 dot;

    dot = object->unk_10.z * normal[2] + (object->unk_10.y * normal[1] + normal[0] * object->unk_10.x);
    if (dot < 0.0f) {
        object->unk_10.x -= normal[0] * dot;
        object->unk_10.y -= normal[1] * dot;
        object->unk_10.z -= normal[2] * dot;
    }
}

/* mkdraft:func_8620581C begin */


// Pushes a scene motion node out of the nearest direction choice of its model and
// records the contact velocity; returns 0 when the node is out of range.


s32 func_8620581C(s32 arg0, MinigameModelSlot *arg1, MinigameModelSlot *arg2) {
    u8 *metadata;
    u8 *model;
    f32 delta[3];
    f32 dist;
    f32 limit;
    s32 hit;
    f32 dot;
    // FAKE: never read or written; the declaration only claims stack slot 0x30 so
    // `normal` lands at 0x2C.  Diff score 209 without it.
    SceneDirectionChoice *choice;
    f32 *normal;
    // FAKE: never read or written; the declaration only rounds the frame to 0x58.
    // Diff score 217 without it.
    s32 spare1;

    metadata = arg2->data;
    model = arg1->data;
    delta[0] = *(f32 *)(model + 0xC) - arg2->model.unk_024.x;
    delta[1] = *(f32 *)(model + 0x10) - arg2->model.unk_024.y;
    delta[2] = *(f32 *)(model + 0x14) - arg2->model.unk_024.z;
    hit = 0;
    dist = func_87D005E8(&delta[0], &delta[1], &delta[2]);
    limit = *(f32 *)(metadata + 0x34) * (*(f32 *)((u8 *)((u8 *)D_8620E198) + 0x64) * 0.75f * 100.0f) + 108.5f;
    if (dist < limit) {
        *(f32 *)(metadata + 0x18) += -delta[0] * (limit - dist);
        *(f32 *)(metadata + 0x1C) += -delta[1] * (limit - dist);
        *(f32 *)(metadata + 0x20) += -delta[2] * (limit - dist);
        // Contact only while the node's state counter at arg1+0x1C stays below
        // three times the global limit at D_8620E198+0x3C and the node has not
        // been touched this update (bit 0x1000000 of arg1+0xC).
        if (arg1->frames < *(s32 *)((u8 *)((u8 *)D_8620E198) + 0x3C) * 3 - 1 && !(arg1->flags & 0x1000000)) {
            // `hit` holds one plus the byte in the per-player table at
            // D_8620E198+0x73BD2 (0x18-byte stride).  The increment has to be
            // stored in `hit`: keeping the raw index and addressing
            // directions[index] (or `+ (index + 1) * 12` bytes) scores 250,
            // because IDO folds the +1 into the 0xC offset instead of emitting
            // the target's `addiu v1,v1,1` before the 12-byte row scaling.
            hit = *(u8 *)((u8 *)((u8 *)D_8620E198) + arg0 * 24 + 0x73BD2) + 1;
            // Entry `model+4` of the shared table, direction row `hit - 1`.
            normal = &D_86208F28[*(s32 *)(model + 4)].directions[hit - 1][0];
            func_8620573C((f32 *)(metadata + 0x24), normal);
            SceneMotion_RemoveInwardVelocity(arg2, normal);
            Audio_PlaySoundForPlayer(0xBF01, (u8)arg0, metadata + 0x38);
        } else {
            dot = arg2->unk_10.z * delta[2] + (arg2->unk_10.y * delta[1] + delta[0] * arg2->unk_10.x);
            *(f32 *)(metadata + 0x24) += -delta[0] * dot;
            *(f32 *)(metadata + 0x28) += -delta[1] * dot;
            *(f32 *)(metadata + 0x2C) += -delta[2] * dot;
        }
        hit = 1;
        arg1->flags |= 0x1000000;
    }
    return hit;
}
/* mkdraft:func_8620581C end */

void SceneMotion_ResolvePlayerContacts(void) {
    MinigameModelSlot *model;
    MinigameModelSlot *node;
    u8 *metadata;
    s32 player_index;

    model = FURRET_HOST->playerSlots;
    for (player_index = 0; player_index < 4; player_index++, model++) {
        if (model->flags & 0x20000000) {
            node = FURRET_HOST->ballPool.head;
            while (node != NULL) {
                metadata = node->data;
                *(f32 *)(metadata + 32) = 0.0f;
                *(f32 *)(metadata + 28) = 0.0f;
                *(f32 *)(metadata + 24) = 0.0f;
                func_8620581C(player_index, model, node);
                node->model.unk_024.x += *(f32 *)(metadata + 24);
                node->model.unk_024.y += *(f32 *)(metadata + 28);
                node->model.unk_024.z += *(f32 *)(metadata + 32);
                *(f32 *)(metadata + 24) = 0.0f;
                *(f32 *)(metadata + 28) = 0.0f;
                *(f32 *)(metadata + 32) = 0.0f;
                node = node->next;
            }
        }
    }
}

void SceneModel_StartPlayerAction(s32 player_index) {
    MinigameModelSlot *model;
    u8 *metadata;

    model = &FURRET_HOST->playerSlots[player_index];
    if (!(model->flags & 0x80000000)) {
        metadata = model->data;
        if (!(model->flags & 0x20000000)) {
            if (model->frames > 6 * *(s32 *)((u8 *)((u8 *)D_8620E198) + 60) + 3 * *(s32 *)((u8 *)((u8 *)D_8620E198) + 60)) {
                model->frames = 0;
                model->flags |= 0x20000000;
                ModelAnim_SetAnimation((u8 *)&model->model, 2);
                ModelAnim_SetFrame((u8 *)&model->model, 5);
                if (*(s32 *)(metadata + 8) != *(s32 *)(metadata + 4)) {
                    func_862055F0(model, player_index, *(s32 *)(metadata + 4));
                }
                Audio_PlaySoundForPlayer(48896, (u8)player_index, metadata + 24);
            }
        }
    }
}

void SceneModel_SelectPlayerDirection(s32 player_index, s32 choice_index) {
    MinigameModelSlot *model;
    u8 *metadata;

    model = &FURRET_HOST->playerSlots[player_index];
    metadata = model->data;
    if (!(model->flags & 0x80000000) && choice_index != *(s32 *)(metadata + 4)) {
        if (model->flags & 0x20000000) {
            if (!(model->flags & 0x40000000) && (model->model.unk_040.unk_08 >> 16) < 2 * *(s32 *)((u8 *)D_8620E198 + 60)) {
                *(s32 *)(metadata + 4) = choice_index;
                func_862055F0(model, player_index, choice_index);
                ModelAnim_SetAnimation((u8 *)&model->model, 2);
                ModelAnim_SetFrame((u8 *)&model->model, 5);
                model->flags |= 0x40000000;
            }
        } else {
            *(s32 *)(metadata + 8) = choice_index;
            if (model->model.unk_040.unk_00 != 5) {
                ModelAnim_SetAnimation((u8 *)&model->model, 5);
            }
        }
    }
}

void SceneModel_UpdateAnimationState(u8 *metadata) {
    s32 ticks;

    switch (((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00) {
    case 5:
        if (ModelAnim_IsFinished((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00)) {
            *(s32 *)(metadata + 4) = *(s32 *)(metadata + 8);
            func_862055F0((MinigameModelSlot *)D_87F119DC, *(s32 *)metadata, *(s32 *)(metadata + 8));
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 6);
        }
        break;
    case 0:
        if (ModelAnim_IsFinished((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00)) {
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 2);
        }
        break;
    case 2:
        if (ModelAnim_GetFrame((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00) == 4) {
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 1);
        }
        if (ModelAnim_IsFinished((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00)) {
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 1);
        }
        ticks = *(s32 *)((u8 *)D_8620E198 + 60);
        if (((MinigameModelSlot *)D_87F119DC)->frames > 3 * ticks + 6 * ticks) {
            ((MinigameModelSlot *)D_87F119DC)->flags &= 0x9EFFFFFF;
        }
        break;
    case 6:
        if (ModelAnim_IsFinished((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00)) {
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 1);
        }
        break;
    case 1:
        if (((MinigameModelSlot *)D_87F119DC)->flags & 0x80000000) {
            ((MinigameModelSlot *)D_87F119DC)->flags &= 0x7FFFFFFF;
        }
        break;
    }
}

void SceneModel_UpdateAlternateAnimation(u8 *metadata) {
    s32 player_index;
    s32 ticks;
    s32 counter;

    if (*(u32 *)((u8 *)D_8620E198 + ((ScenePlayerSelectionPrefix *)metadata)->player_index * 24 + 474044) & 0x80000000) {
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00 != 3) {
            ModelRenderer_ClearDisplayObject((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00);
            Model_InitDisplayObject(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0, -1, FURRET_HOST->playerResources[((ScenePlayerSelectionPrefix *)metadata)->player_index][1]);
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 3);
            ((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_04->unk_06 = 66;
            return;
        }
        if (ModelAnim_HasCrossedFrame(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 69) && (MG_SESSION_MON(FURRET_HOST->session, ((ScenePlayerSelectionPrefix *)metadata)->player_index, 3))[4] == 162) {
            counter = metadata[26];
            ticks = *(s32 *)((u8 *)D_8620E198 + 60);
            if ((s32)counter < ticks * 2) {
                if ((s32)counter % ticks == 0) {
                    Audio_PlaySoundWithPan(48901, metadata + 24);
                }
                metadata[26]++;
            }
        }
    } else if (ModelAnim_IsFinished((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00)) {
        player_index = ((ScenePlayerSelectionPrefix *)metadata)->player_index;
        if (*(u32 *)((u8 *)D_8620E198 + player_index * 24 + 474044) & 0x40000000) {
            if (((ScenePlayerSelectionPrefix *)metadata)->choice != 0) {
                SceneModel_SelectPlayerDirection(player_index, 0);
                SceneModel_UpdateAnimationState(metadata);
                return;
            }
            *(u32 *)((u8 *)D_8620E198 + player_index * 24 + 474044) |= 0x01000000;
            return;
        }
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00 != 4) {
            ModelRenderer_ClearDisplayObject((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00);
            Model_InitDisplayObject(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0, -1, FURRET_HOST->playerResources[((ScenePlayerSelectionPrefix *)metadata)->player_index][1]);
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 4);
            ((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_04->unk_06 = 116;
        }
    }
}

void SceneModel_UpdateAnimatedPosition(void) {
    u8 *metadata;
    f32 *rotation;
    MinigamePlayerBadge *attachment;
    s32 frame;

    metadata = ((MinigameModelSlot *)D_87F119DC)->data;
    func_87C03B60((u8 *)D_8620E198 + 474308, (f32 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_024.x, (f32 *)(metadata + 24));
    if (((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00 == 2) {
        frame = (((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_08 >> 16) - 4;
        frame = frame < 0 ? 0 : frame;
    } else {
        frame = 0;
    }
    rotation = D_862090C0 + frame * 3;
    *(f32 *)(metadata + 12) = rotation[0] + ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
    *(f32 *)(metadata + 16) = rotation[1] + ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y;
    *(f32 *)(metadata + 20) = rotation[2] + ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z;
    attachment = &FURRET_HOST->markers.badges[*(u32 *)metadata];
    attachment->offset.x = rotation[0];
    attachment->offset.y = rotation[1] + 180.0f;
    attachment->offset.z = rotation[2];
    if (*(s32 *)((u8 *)D_8620E198 + 232) == 5) {
        SceneModel_UpdateAlternateAnimation(metadata);
    } else {
        SceneModel_UpdateAnimationState(metadata);
    }
}


void func_86206304(void) {
    func_87F02684(&FURRET_HOST->playerPool);
}

void SceneModel_InitPlayers(void) {
    void (*callback)(void);
    MinigameModelSlot *model;
    u8 *work;
    s32 player_index;
    u8 facing;
    f32 scale;

    callback = SceneModel_UpdateAnimatedPosition;
    for (player_index = 0; player_index < 4; player_index++) {
        model = func_87F025B8(&FURRET_HOST->playerPool, callback);
        if (model != NULL) {
            work = (u8 *)&model->model;
            ModelRenderer_ClearDisplayObject(work);
            Model_InitDisplayObject(work, 0, -1, FURRET_HOST->playerResources[player_index][0]);
            ModelAnim_SetAnimation(work, 0);
            work = model->data;
            scale = *(f32 *)((u8 *)D_8620E198 + 216) * 0.31f;
            model->flags |= 0x80000000;
            model->model.unk_030.z = scale;
            model->model.unk_030.y = scale;
            model->model.unk_030.x = scale;
            work[26] = 0;
            facing = *(u8 *)((u8 *)D_8620E198 + ((ScenePlayerSelectionPrefix *)work)->player_index * 24 + 474066);
            switch (facing) {
            case 0:
                ((ScenePlayerSelectionPrefix *)work)->choice = 2;
                ((ScenePlayerSelectionPrefix *)work)->pending_choice = 2;
                break;
            case 1:
                ((ScenePlayerSelectionPrefix *)work)->choice = 4;
                ((ScenePlayerSelectionPrefix *)work)->pending_choice = 4;
                break;
            case 2:
                ((ScenePlayerSelectionPrefix *)work)->choice = 1;
                ((ScenePlayerSelectionPrefix *)work)->pending_choice = 1;
                break;
            case 3:
                ((ScenePlayerSelectionPrefix *)work)->choice = 3;
                ((ScenePlayerSelectionPrefix *)work)->pending_choice = 3;
                break;
            }
            func_862055F0(model, player_index, ((ScenePlayerSelectionPrefix *)work)->choice);
            ((ScenePlayerSelectionPrefix *)work)->position[0] = model->model.unk_024.x;
            ((ScenePlayerSelectionPrefix *)work)->position[1] = model->model.unk_024.y;
            ((ScenePlayerSelectionPrefix *)work)->position[2] = model->model.unk_024.z;
            SceneModel_InitPlayerAttachment(model, player_index);
        }
    }
}

#include "color_adjustment.h"
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: MainPool_AllocAligned is declared in main_pool.h
#include "3A00.h"
#include "3280.h"
#include "4CC20.h"
extern ColorAdjustment func_87F0AD50(void *, s32, s32);
extern void *ModelLibrary_BuildTintedModel(void *, s32, s32, ColorAdjustment);
extern void *ModelLibrary_BuildFirstTintedModel(void *, s32, ColorAdjustment);
// PORT: func_87F024F4 is declared in port_types.h

#define SCENE ((u8 *)D_8620E198)

void func_86206508(void) {
    void *pool;
    s32 i;
    s32 j;
    u8 *p;

    for (i = 0; i < 4; i++) {
        switch ((MG_SESSION_MON(FURRET_HOST->session, i, 3))[4]) {
            case 0xA2:
                ModelLibrary_Load(0x8E);
                pool = MainPool_AllocState(main_pool_get_available(), 0);
                for (j = 0; j < 2; j++) {
                    FURRET_HOST->playerResources[i][j] = ModelLibrary_BuildTintedModel(pool, 0x8E, j, func_87F0AD50(FURRET_HOST->session, 3, i));
                }
                MainPool_FinalizeAllocation(pool);
                break;
            case 0xCB:
                ModelLibrary_Load(0xDF);
                pool = MainPool_AllocState(main_pool_get_available(), 0);
                FURRET_HOST->playerResources[i][0] = ModelLibrary_BuildFirstTintedModel(pool, 0xDF, func_87F0AD50(FURRET_HOST->session, 3, i));
                FURRET_HOST->playerResources[i][1] = FURRET_HOST->playerResources[i][0];
                MainPool_FinalizeAllocation(pool);
                break;
            default:
                for (j = 0; j < 2; j++) {
                    FURRET_HOST->playerResources[i][j] = 0;
                }
                break;
        }
    }
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    p = MainPool_AllocAligned(pool, 0x70, 4);
    MainPool_FinalizeAllocation(pool);
    func_87F024F4(&FURRET_HOST->playerPool, FURRET_HOST->playerSlots, 4);
    for (j = 0; j < 4; j++) {
        ((s32 *)p)[j * 7] = j;
        FURRET_HOST->playerSlots[j].data = p + j * 0x1C;
    }
}

#undef SCENE
