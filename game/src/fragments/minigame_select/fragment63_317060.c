#include "global.h"
#include "enhancements/hue_choice.h" // PORT: hue choice / LZ shiny (an enhancement)
#include "fragment64_shared.h"
#include "geo.h"
#include "color_adjustment.h"
#include "fragment63.h"
#include "641E0.h"
#include "4CC20.h"
#include "3EA20.h"
#include "36300.h"
#include "3A00.h"
#include "3D630.h"
#include "3280.h"
#include "39C70.h"
extern SceneLoadContext *PokeIcon_AllocLoadContext(u32 flags); // PORT: as defined in src/41B60.c

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 ModelAnim_HasCrossedFrame(void*, s16);
s32 ModelAnim_SetSpeed(u8 *arg0, s32 arg1); // PORT: as defined in src/3EA20.c



// The winners' podium (MinigamePodium, main menu N64 +0x644): the winning player's Pokémon on a ball, confetti,
// streamers and the effects that circle it.
// PORT: typed with host structs (were N64 offsets); the N64 offsets are given in fragment63.h.
extern void GeoCamera_SetEyeAtUp(void *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, u16 arg7);// PORT: as defined in game/src/38A00.c
extern u8 *Texture_GetData(u8 *);
extern void GeoRender_ApplyMaterialState(void);
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern ColorAdjustment Model_ComputeNicknameColorVariant(u8 *);
extern s32 ModelAnim_SetAnimation(S1_unk_D_86002F58_004_000 *object, s32 animation); // PORT: as defined in src/3FBE0.c
extern void func_87F0C358(void *, s32, f32, f32, f32, f32, f32, f32);
extern void func_87F0C3EC(void *);
extern void func_87F0C094(void *, f32, f32, f32, f32, s32, s32);
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern void *GeoNode_CreateContainer(void *, void *); // PORT: void * where the definition takes a pointer
extern void PokeIcon_InitResourceArchives(void);
extern Gfx *func_87F08E3C(void *arg0, s32 arg1);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
extern void func_87F0ACDC(void *, s32, void *, s32);
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c

#define SLOT ((MinigameModelSlot *)D_87F119DC)
#define RECORD(slot) ((MinigamePodiumRecord *)(slot)->model.unk_000.unk_14) // (N64 slot 0x38)
#define CAMERA ((f32 *)D_87E1EC10) // the podium camera (unk_func_87F0C358)

// PORT: the camera's first three words are floats passed in integer registers (read as words by the decomp)
s32 func_87E136F0(s32 arg0, void *arg1) {
    GeoCamera_SetEyeAtUp(arg1, CAMERA[0], CAMERA[1], CAMERA[2], CAMERA[3], CAMERA[4], CAMERA[5], 0);
    return 1;
}

void func_87E1374C(void) {
    MinigamePodiumRecord *record = RECORD(SLOT);

    switch (record->state) {
    case 1:
        SLOT->unk_10.z -= 2.5f;
        SLOT->model.unk_024.z += SLOT->unk_10.z;
        if (SLOT->model.unk_024.z < 0.0f) {
            SLOT->model.unk_024.z = 0.0f;
            SLOT->unk_10.z *= -0.2f;
            return;
        }
        break;
    case 0:
        return;
    case 2:
        SLOT->unk_10.y += 5.5f;
        SLOT->model.unk_024.y += SLOT->unk_10.y;
        if (SLOT->model.unk_024.y > 360.0f) {
            SLOT->model.unk_000.unk_01 &= 0xFFFE;
            record->state = 0;
        }
        break;
    }
}

void func_87E13848(s32 arg0, s32 arg1) {
    MinigamePodiumRecord *record;

    if (arg0 == 5) {
        record = (MinigamePodiumRecord *)D_8009491C->unk_000.unk_14; // PORT: typed
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(0x166, 0)));
        gSPDisplayList(D_800D0510++, record->data);
        GeoRender_ApplyMaterialState();
    }
}

// Fades a slot's model with the podium's state (alpha at model 0x1D, fog color at model 0xA0).
void func_87E13924(MinigameModelSlot *arg0, MinigamePodium *arg1) {
    f32 v;

    switch (arg1->state) {
    case 0:
    case 5:
        arg0->model.materialAlpha = 0;
        arg0->model.unk_0A0.rgba = 0xFF;
        break;
    case 1:
        v = arg1->progress - 0.3f;
        if (v < 0.0f) {
            v = 0.0f;
        }
        arg0->model.materialAlpha = 255.0f * v * 1.4285715f;
        arg0->model.unk_0A0.rgba = 0;
        arg0->model.unk_0A0.a = (1.0f - arg1->progress) * 255.0f;
        break;
    case 2:
        arg0->model.materialAlpha = arg1->progress * 255.0f;
        arg0->model.unk_0A0.rgba = 0;
        break;
    case 3:
    case 4:
        v = (1.0f - arg1->progress * 2.5f) * 255.0f;
        if (v < 0.0f) {
            v = 0.0f;
        }
        arg0->model.materialAlpha = (v >= 0.0f) ? (s32)(v + 0.5f) : (s32)(v - 0.5f);
        arg0->model.unk_0A0.rgba = 0;
        arg0->model.unk_0A0.a = arg1->progress * 255.0f;
        break;
    }
}

MinigameModelSlot *func_87E13C94(MinigamePodium *arg0) {
    MinigameModelSlot *obj;

    obj = func_87F025B8(&arg0->confetti, func_87E1374C);
    if (obj != NULL) {
        ModelRenderer_ClearDisplayObject(&obj->model);
        Model_InitDisplayObject(&obj->model, 0, -1, arg0->confettiGeo);
        obj->model.unk_000.unk_01 &= 0xFFFE;
        RECORD(obj)->state = 0;
        RECORD(obj)->data = arg0->displayList;
    }
    return obj;
}

void func_87E13D18(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;

    if (arg0 == 5) {
        context = D_8009491C;
        gDPPipeSync(D_800D0510++);
        gSPClearGeometryMode(D_800D0510++, 0x400);
        gDPSetCombine(D_800D0510++, 0x42FFFF, -0x5C8);
        gDPSetEnvColor(D_800D0510++, context->unk_03C.r, context->unk_03C.g, context->unk_03C.b, context->materialAlpha);
        gSPDisplayList(D_800D0510++, ((MinigamePodiumRecord *)context->unk_000.unk_14)->data); // PORT: typed
        GeoRender_ApplyMaterialState();
    }
}

void func_87E13E04(void) {
    if (!(SLOT->flags & 0x10000000)) {
        func_87E13924(SLOT, SLOT->data);
    }
    SLOT->model.unk_01E.x += Math_NextLcg() & 0xFFF;
    SLOT->model.unk_01E.y += Math_NextLcg() & 0xFFF;
    SLOT->model.unk_024.x += SLOT->unk_10.x + SLOT->unk_10.z * D_80087E50[(u16)(((SLOT->frames % 360U) * 0x2FF)) >> 4];
    SLOT->model.unk_024.y += SLOT->unk_10.y;
    if (SLOT->model.unk_024.y < -200.0f) {
        SLOT->model.unk_024.y = 200.0f;
    }
    if (SLOT->model.unk_024.x > 200.0f) {
        SLOT->model.unk_024.x += -400.0f;
    }
    if (SLOT->model.unk_024.x < -200.0f) {
        SLOT->model.unk_024.x += 400.0f;
    }
}

// Throws 32 streamers in random colors (D_87E1ADA8) from above the screen.
void func_87E13F84(MinigamePodium *arg0, s32 arg1) {
    s32 i;
    MinigameModelSlot *item;
    f32 r;

    for (i = 0; i < 0x20; i++) {
        item = func_87F025B8(&arg0->confetti, func_87E13E04);
        if (item != NULL) {
            ModelRenderer_ClearDisplayObject(&item->model);
            Model_InitDisplayObject(&item->model, 0, -1, arg0->streamerGeo);
            item->flags |= arg1;
            item->frames = Math_NextLcg() & 0xFFFF;
            item->model.unk_03C.rgba = D_87E1ADA8[i % 6];
            item->model.unk_024.x = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f * 320.0f - 160.0f;
            item->model.unk_024.y = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f * 240.0f + 200.0f;
            r = Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f * 0.05f + 0.15f;
            item->model.unk_030.z = r;
            item->model.unk_030.y = r;
            item->model.unk_030.x = r;
            item->unk_10.x = (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f - 0.5f) * 2.0f;
            item->unk_10.z = (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f - 0.5f) * 5.0f;
            item->unk_10.y = -1.0f - Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f;
            item->data = arg0;
            RECORD(item)->state = 0;
            RECORD(item)->data = arg0->colors;
        }
    }
}

// Circles the effects around the podium.
void func_87E1425C(MinigamePodium *arg0) {
    MinigameModelSlot *record;
    f32 amp;
    f32 step;
    f32 phase;
    f32 angle;
    s32 rounded;
    s32 i;

    if (arg0->ringCount > 0) {
        switch ((u32)arg0->state) {
        case 0:
        case 1:
        case 2:
            amp = arg0->progress * 50.0f;
            break;
        case 3:
        case 4:
        case 5:
            amp = (1.0f - arg0->progress) * 50.0f;
            break;
        }
        step = 360.0f / (f32)arg0->ringCount;
        record = arg0->effects.pool.items;
        for (i = 0; i < arg0->ringCount; i++, record++) {
            phase = arg0->ringAngle + step * (f32)i;
            angle = phase * 182.04167f;
            if (angle >= 0.0f) {
                rounded = (s32)(angle + 0.5f);
            } else {
                rounded = (s32)(angle - 0.5f);
            }
            record->model.unk_024.x = D_80087E50[(u16)rounded >> 4] * amp * 2.5f;
            record->model.unk_024.z = D_80088E50[(u16)rounded >> 4] * amp * 2.5f;
            record->model.unk_024.y = 55.0f;
        }
        arg0->ringAngle += 2.0f;
        if (arg0->ringAngle > 360) {
            arg0->ringAngle -= 360.0f;
        }
    }
}

void func_87E14458(void) {
    func_87E13924(SLOT, SLOT->data);
}

void func_87E14480(SceneLoadContext *resource, MinigamePodiumMon *slot, u8 *model, s32 arg3, s32 arg4) {
    u8 *mon = slot->mon + 4;
    u16 species;

    if (mon == NULL) {
        return;
    }
    if (*(s8 *)slot->mon == 0) {
        func_80041FA0(resource, Pokemon_GetDisplaySpecies(mon), (Func80041FA0State){ .word = slot->adjustment.raw }); // PORT: the same word
    } else {
        species = Pokemon_GetDisplaySpecies(mon);
        SceneLoader_RequestModelLoad(resource, species, (Func80041FA0State){ .word = Model_ComputeNicknameColorVariant(mon).raw }, Port_MonShiny((const u8 *)mon)); // PORT: the same word; LZ's shiny choice
    }
    SceneLoader_WaitModelLoad(resource);
    Model_InitDisplayObject(model, 0, 0, PokeIcon_GetLoadedGeometry(resource)); // PORT: was loadedModel->geometry[0] at N64 offsets
    ModelAnim_SetResourceAnimation(resource, model, arg3);
    ModelAnim_SetEventTrack(model, arg4);
    model[0x1D] = 0;
}

// Steps to the next present party record whose species has a pose in D_87E1ADC0; returns whether it changed and
// gives the pose's two animations (the "grew" pair when the record grew this round).
s32 func_87E14578(MinigamePodiumPokemon *arg0, s32 *arg1, s32 *arg2) {
    MinigamePodium *base;
    MinigamePodiumMon *entry;
    s32 old;
    s32 index;
    s32 i;

    arg0->pose = NULL;
    base = arg0->owner;
    old = arg0->index;
    do {
        arg0->index += 1;
        index = arg0->index;
        if (index >= 0x12) {
            arg0->index = 0;
            index = 0;
        }
        entry = &base->mons[index];
        for (i = 0; i < 0x12; i++) {
            if (entry->mon != NULL) {
                if (entry->flags & 0x40) { // PORT: the flag byte (was bit 30 of the word)
                    if (D_87E1ADC0[i][0] == *(u8 *)(entry->mon + 4)) {
                        arg0->pose = D_87E1ADC0[i];
                        break;
                    }
                }
            } else {
                arg0->pose = NULL;
                break;
            }
        }
    // PORT: stop after one lap (`old` was unused: without this the loop never ends when no party record is present,
    // e.g. a podium for a player with no Game Boy party, and the fallback below was dead code)
    } while (arg0->pose == NULL && arg0->index != old);
    if (arg0->pose == NULL) {
        arg0->pose = D_87E1ADC0[0];
        *arg1 = D_87E1ADC0[0][1];
        *arg2 = D_87E1ADC0[0][2];
    } else if (base->mons[arg0->index].flags & 0x80) { // PORT: the flag byte (was bit 31 of the word)
        *arg1 = arg0->pose[4];
        *arg2 = arg0->pose[5];
    } else {
        *arg1 = arg0->pose[1];
        *arg2 = arg0->pose[2];
    }
    return old != arg0->index;
}

// PORT: a pose row is 13 words lifted as words: the scale (word 7) and the position (words 10-12) are float bits,
// the rotation is three s16 packed big-endian into words 8 and 9
static f32 Podium_PoseFloat(u32 *pose, s32 word) {
    union { u32 w; f32 f; } u;
    u.w = pose[word];
    return u.f;
}

s32 func_87E146DC(MinigameModelSlot *arg0, MinigamePodiumPokemon *arg1, s32 arg2) {
    s32 result = 0;
    s32 out0;
    s32 out1;
    f32 scale;

    if (func_87E14578(arg1, &out0, &out1) != 0 || arg2 != 0) {
        ModelRenderer_ClearDisplayObject(&arg0->model);
        func_87E14480(arg1->resource, &arg1->owner->mons[arg1->index], (u8 *)&arg0->model, out0, out1);
        scale = Podium_PoseFloat(arg1->pose, 7);
        arg0->model.unk_030.x = arg0->model.unk_030.y = arg0->model.unk_030.z = scale;
        arg0->model.unk_01E.x = (s16)(arg1->pose[8] >> 16);
        arg0->model.unk_01E.y = (s16)arg1->pose[8];
        arg0->model.unk_01E.z = (s16)(arg1->pose[9] >> 16);
        arg0->model.unk_024.x = Podium_PoseFloat(arg1->pose, 10);
        arg0->model.unk_024.y = Podium_PoseFloat(arg1->pose, 11);
        arg0->model.unk_024.z = Podium_PoseFloat(arg1->pose, 12);
        func_87F0C358(D_87E1EC10, 0xAA, CAMERA[3], CAMERA[4], CAMERA[5], D_87E1B168[arg1->index],
                      ((Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 20.0f) * -1.0f - 5.0f,
                      ((Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 60.0f) - 30.0f);
        result = 1;
    }
    return result;
}

void func_87E14898(MinigamePodiumPokemon *arg0) {
    s32 anim;
    u32 *entry;
    u8 *model = (u8 *)&SLOT->model;

    if (ModelAnim_IsFinished(model) != 0) {
        if (arg0->owner->mons[arg0->index].flags & 0x80) { // PORT: the flag byte (was bit 31 of the word)
            entry = arg0->pose;
            anim = entry[1];
            if (anim == SLOT->model.unk_040.unk_00) {
                ModelAnim_SetResourceAnimation(arg0->resource, model, entry[4]);
                ModelAnim_SetEventTrack(model, -1);
                ModelAnim_SetEventTrack(model, arg0->pose[5]);
                return;
            }
            ModelAnim_SetResourceAnimation(arg0->resource, model, anim);
            return;
        }
        ModelAnim_SetFrame(model, 0);
    }
}

void func_87E14984(MinigamePodiumPokemon *arg0) {
    s32 sp1C;
    s32 sp18;
    u32 *pose = arg0->pose;
    u8 *model = (u8 *)&SLOT->model;

    if (pose[1] == SLOT->model.unk_040.unk_00) { // (N64 slot 0x64)
        sp1C = pose[3];
        sp18 = pose[2];
    } else {
        sp1C = pose[6];
        sp18 = pose[5];
    }
    if (ModelAnim_IsEventTrackDone(model) != 0) {
        if (sp1C != 0) {
            if ((Math_NextLcg() % 31U) < 2U) {
                ModelAnim_SetEventTrack(model, -1);
                ModelAnim_SetEventTrack(model, sp18);
            }
        } else {
            ModelAnim_SetEventTrack(model, -1);
            ModelAnim_SetEventTrack(model, sp18);
        }
    }
}

void func_87E14A60(void) {
    MinigamePodiumPokemon *ptr = SLOT->data;
    MinigameModelSlot *sub;

    if (ptr->owner->state == 0) {
        if (!(SLOT->flags & 0x10000000)) {
            func_87E146DC(SLOT, ptr, 1);
            sub = ptr->owner->shadow;
            if (sub != NULL) {
                // the shadow's first anchor (N64 slot 0xD0)
                SLOT->model.unk_024.x += sub->model.anchors[0].position.x;
                SLOT->model.unk_024.y += sub->model.anchors[0].position.y;
                SLOT->model.unk_024.z += sub->model.anchors[0].position.z;
            }
            SLOT->flags |= 0x10000000;
        }
    } else {
        SLOT->flags &= ~0x10000000;
    }
    func_87E13924(SLOT, ptr->owner);
    if (SLOT->model.materialAlpha == 0) {
        SLOT->model.unk_000.unk_01 &= 0xFFFE;
    } else {
        SLOT->model.unk_000.unk_01 |= 1;
    }
    func_87E14898(ptr);
    func_87E14984(ptr);
}

void func_87E14BA8(void) {
    MinigamePodium *podium = *(MinigamePodium **)SLOT->data; // the extras' data is a pointer to the podium
    u8 *model = (u8 *)&SLOT->model;
    f32 value;

    switch (podium->state) {
    case 1:
    case 2:
        if (SLOT->flags & 0x10000000) {
            ModelAnim_SetSpeed(model, 0x10000);
            ModelAnim_SetFrame(model, 0);
            SLOT->flags &= ~0x10000000;
        }
        if (ModelAnim_HasCrossedFrame(model, 30)) {
            ModelAnim_SetSpeed(model, 0);
        }
        break;
    case 3:
        ModelAnim_SetSpeed(model, 0x10000);
        if (ModelAnim_IsFinished(model)) {
            ModelAnim_SetAnimation(&SLOT->model, -1);
            ModelAnim_SetAnimation(&SLOT->model, 0);
            ModelAnim_SetSpeed(model, 0);
            SLOT->flags |= 0x10000000;
        }
        break;
    case 4:
        ModelAnim_SetSpeed(model, 0x30000);
        if (ModelAnim_IsFinished(model)) {
            SLOT->model.unk_030.z = 0.0f;
            value = SLOT->model.unk_030.z;
            SLOT->model.unk_030.y = value;
            SLOT->model.unk_030.x = value;
        }
        break;
    }
}

void func_87E14D24(void) {
    s32 rounded;
    f32 ratio;
    f32 scaled;

    func_87E13924(SLOT, *(MinigamePodium **)SLOT->data);
    SLOT->model.materialAlpha = 0xFF;
    ratio = SLOT->model.unk_0A0.a / 255.0f;
    scaled = (1.0f - ratio) * 220.0f;
    if (scaled >= 0.0f) {
        rounded = scaled + 0.5f;
    } else {
        rounded = scaled - 0.5f;
    }
    SLOT->model.unk_0A0.a = 220 - rounded;
}

void func_87E14E08(MinigamePodium *arg0) {
    s32 duration;
    s32 next;

    arg0->timer++;
    switch (arg0->state) {
    case 0:
        duration = 15;
        next = 1;
        break;
    case 1:
        duration = 20;
        next = 2;
        break;
    case 2:
        duration = 150;
        next = 3;
        break;
    case 3:
        duration = 30;
        next = 0;
        break;
    case 4:
        duration = 10;
        next = 5;
        break;
    case 5:
        duration = 1;
        next = 5;
        break;
    }
    if (arg0->state == 4) {
        if (duration < arg0->timer) {
            arg0->timer = duration;
            arg0->state = next;
        }
    } else {
        if (arg0->state == 2 && arg0->nextState != -1) {
            arg0->timer = 0;
            arg0->state = arg0->nextState;
            arg0->nextState = -1;
        }
        if (duration < arg0->timer) {
            arg0->timer = 0;
            if (arg0->nextState != -1) {
                arg0->state = arg0->nextState;
                arg0->nextState = -1;
            } else {
                arg0->state = next;
            }
        }
    }
    switch (arg0->state) {
    case 2:
        arg0->progress = 1.0f;
        break;
    case 0:
    case 5:
        arg0->progress = 0.0f;
        break;
    default:
        arg0->progress = (f32)arg0->timer / duration;
        break;
    }
}

void func_87E14F98(MinigamePodium *arg0) {
    func_87E14E08(arg0);
    func_87F0277C(&arg0->confetti);
    func_87F0277C(&arg0->pokemon);
    func_87F0277C(&arg0->extras);
    func_87E1425C(arg0);
    func_87E120F8(&arg0->effects);
    func_87F0C3EC(D_87E1EC10);
}

void func_87E14FF4(MinigamePodium *arg0, u8 *session) {
    MinigamePodiumRecord *records;
    MinigamePodiumPokemon *pokemon;
    MinigamePodium **owners;
    MinigameModelSlot *a;
    MinigameModelSlot *b;
    MinigameModelSlot *c;
    s32 i;
    void *pool;

    arg0->session = session;
    arg0->timer = 0;
    arg0->state = 0;
    arg0->nextState = -1;
    arg0->shadow = NULL;
    arg0->progress = 0.0f;
    func_87F0C094(D_87E1EC10, 0.0f, 45.0f, 0.0f, 900.0f, -0x11C7, 0);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->geoRoot = process_geo_layout(pool, D_87E1B1B0);
    MainPool_FinalizeAllocation(pool);
    GeoNode_CreateContainer(0, &D_87E1EBE0);
    GeoNode_CreateContainer(0, &D_87E1EBF8);
    for (i = 0; i < 0x12; i++) {
        arg0->mons[i].mon = NULL;
        arg0->mons[i].flags &= 0x7F;
    }
    PokeIcon_InitResourceArchives();
    ModelLibrary_Load(0xDC);
    ModelLibrary_Load(0xDD);
    func_87E11E48(&D_87E1EBE0, &arg0->effects, 9);
    arg0->ringCount = 0;
    arg0->ringAngle = 0.0f;
    ResourceManager_LoadTextureFile(0x166);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    a = MainPool_AllocAligned(pool, 0x21 * sizeof(MinigameModelSlot), 4); // PORT: host sizes
    b = MainPool_AllocAligned(pool, 1 * sizeof(MinigameModelSlot), 4);
    c = MainPool_AllocAligned(pool, 2 * sizeof(MinigameModelSlot), 4);
    arg0->confettiGeo = process_geo_layout(pool, D_87E1ACE0);
    arg0->streamerGeo = process_geo_layout(pool, D_87E1AD14);
    arg0->ballGeo = ModelLibrary_BuildFirstModel(pool, 0xDC); // PORT: pool and result are pointers
    arg0->shadowGeo = ModelLibrary_BuildFirstModel(pool, 0xDD);
    records = MainPool_AllocAligned(pool, 0x21 * sizeof(MinigamePodiumRecord), 4);
    pokemon = MainPool_AllocAligned(pool, 1 * sizeof(MinigamePodiumPokemon), 4);
    owners = MainPool_AllocAligned(pool, 2 * sizeof(MinigamePodium *), 4);
    MainPool_FinalizeAllocation(pool);
    arg0->displayList = func_87F08E3C(ResourceManager_GetTexture(0x166, 0), 0x0F000000);
    arg0->colors = D_87E1AD88;
    func_87F0252C(&D_87E1EBF8, &arg0->confetti, a, 0x21);
    func_87F0252C(&D_87E1EBE0, &arg0->pokemon, b, 1);
    func_87F0252C(&D_87E1EBE0, &arg0->extras, c, 2);
    for (i = 0; i < 0x21; i++) {
        a[i].model.unk_000.unk_14 = (intptr_t)&records[i];
    }
    for (i = 0; i < 1; i++) {
        b[i].data = &pokemon[i];
        pokemon[i].resource = PokeIcon_AllocLoadContext(5);
        pokemon[i].owner = arg0;
        pokemon[i].index = 0;
    }
    for (i = 0; i < 2; i++) {
        c[i].data = &owners[i];
        owners[i] = arg0;
    }
}

void func_87E15324(MinigamePodium *arg0) {}

void func_87E1532C(MinigamePodium *arg0) {}

// The ball's shadow and the ball.
void func_87E15334(MinigamePodium *arg0) {
    MinigameModelSlot *child;
    f32 scale;

    child = func_87F025B8(&arg0->extras, func_87E14D24);
    if (child != NULL) {
        ModelRenderer_ClearDisplayObject(&child->model);
        Model_InitDisplayObject(&child->model, 0, -1, arg0->shadowGeo);
        scale = 0.15f;
        child->model.unk_030.x = scale;
        child->model.unk_030.y = scale;
        child->model.unk_030.z = scale;
        child->model.unk_0A0.rgba = 0xFF; // (N64 slot 0xC4)
        arg0->shadow = child;
    }
    child = func_87F025B8(&arg0->extras, func_87E14BA8);
    if (child != NULL) {
        ModelRenderer_ClearDisplayObject(&child->model);
        Model_InitDisplayObject(&child->model, 0, -1, arg0->ballGeo);
        ModelAnim_SetAnimation(&child->model, 0);
        scale = 0.32f;
        child->model.unk_030.z = scale;
        child->model.unk_030.y = scale;
        child->model.unk_030.x = scale;
        child->model.unk_024.z = 5.0f; // (N64 slot 0x50)
        child->model.materialAlpha = 0xC8;
    }
}

void func_87E15430(MinigamePodium *arg0) {
    MinigameModelSlot *result;

    result = func_87F025B8(&arg0->pokemon, func_87E14A60);
    if (result != NULL) {
        func_87E146DC(result, result->data, 1);
        result->model.materialAlpha = 0;
    }
}

void func_87E15478(MinigamePodium *arg0) {
    MinigameModelSlot *var_v0;

    if ((var_v0 = func_87E13C94(arg0)) != NULL) {
        RECORD(var_v0)->state = 1;
        var_v0->model.unk_000.unk_01 |= 1;
        var_v0->unk_10.x = 0.0f;
        var_v0->unk_10.y = 0.0f;
        var_v0->model.unk_024.x = 0.f;
        var_v0->unk_10.z = 0.0f;
        var_v0->model.unk_024.y = 30.0f;
        var_v0->model.unk_024.z = 500.0f;
    }
}

void func_87E154E4(MinigamePodium *arg0) {
    func_87E13F84(arg0, 0x10000000);
}

void func_87E15504(MinigamePodium *arg0, s32 arg1) {
    MinigameModelSlot *context = arg0->confetti.head;
    s32 i;
    MinigameModelSlot *entry;

    RECORD(context)->state = 2;
    context->unk_10.x = 0.0f;
    context->unk_10.y = 0.0f;
    context->model.unk_000.unk_01 |= 1;
    context->unk_10.z = 0.0f;
    arg0->ringCount = arg1;
    arg0->ringAngle = 0.0f;
    for (i = 0; i < arg0->ringCount; i++) {
        entry = func_87E12070(&arg0->effects, func_87E14458, i);
        if (entry != NULL) {
            entry->data = arg0;
            entry->model.materialAlpha = 0;
        }
    }
    func_87E15334(arg0);
    func_87E15430(arg0);
    func_87E13F84(arg0, 0);
    arg0->timer = 0;
    arg0->state = 0;
}

void func_87E155DC(MinigamePodium *arg0) {
    arg0->nextState = 4;
}

// Records party member arg2 of player arg1 (mon, a session record) and whether it grew and is present.
void func_87E155E8(MinigamePodium *arg0, s32 arg1, s32 arg2, u8 *mon, s32 grew, s32 present) {
    arg0->mons[arg2].mon = mon;
    func_87F0ACDC(&arg0->mons[arg2].adjustment, arg2, arg0->session, arg1);
    // PORT: the flag byte (were bitfields over the big-endian word)
    arg0->mons[arg2].flags = (arg0->mons[arg2].flags & 0x3F) | (grew ? 0x80 : 0) | (present ? 0x40 : 0);
}

void WidgetTree_OpenMessagePanel_fragment63(MinigamePodium *arg0) {
    Geo_RenderRootNode(arg0->geoRoot);
}

s32 func_87E15698(MinigamePodium *arg0) {
    return arg0->state;
}
