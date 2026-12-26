#include "global.h"
#include "fragment63.h"
#include "audio_cue_dispatch.h"
#include "36300.h"
#include "3D630.h"
#include "3FBE0.h"
#include "3280.h"
#include "3A00.h"
#include "40600.h"
#include "4CC20.h"
#include "fragment64_shared.h"
#include "geo.h"

extern void func_87E10EA8(s32);
extern void func_87E10E64(s32);
extern void func_87E10F2C(s32);
void func_87E0AA00(MinigameCountPicker *arg0) {
    s32 *entry;
    s32 state;

    state = arg0->phase;
    entry = (s32 *)((u8 *)D_87E1A240 + (*arg0->value * 0xC));
    if ((state == 2) || (state == 3)) {
        func_87E10EA8(-1);
        func_87E10F2C(-1);
        return;
    }
    func_87E10E64(entry[0]);
    func_87E10EA8(entry[1]);
    func_87E10F2C(entry[2]);
}

extern void func_87F0B4AC(void *, void *, void *, void *);
void func_87E0AA8C(void) {
    MinigameModelSlot *slot = D_87F119DC;
    MinigamePickerMotion *motion = ((MinigameRenderData *)slot->model.unk_000.unk_14)->data; // PORT: typed (N64 0x38, 0xC)

    func_87F0B4AC(motion->motion, &slot->model.unk_024, &slot->model.unk_030, &slot->model.unk_01E);
    func_87E13558(D_87F119DC, -34.0f, 11.0f, 0.0f, 6);
}

extern void GeoRender_ApplyMaterialState(void);
void func_87E0AAE4(s32 arg0, s32 arg1) {
    MinigameRenderData *context;

    if (arg0 == 5) {
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        context = (MinigameRenderData *)D_8009491C->unk_000.unk_14; // PORT: typed
        gSPSegment(D_800D0510++, 0xF, context->image->img_p);
        gSPDisplayList(D_800D0510++, context->displayList);
        GeoRender_ApplyMaterialState();
    }
}

void func_87E0AB9C(void) {
    ResourceManager_LoadTextureFile(425);
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void func_87E0ABBC(MinigameCountPicker *arg0) {
    void *temp = MainPool_AllocState(main_pool_get_available(), 0); // PORT: a pool (was s32)
    arg0->geo = process_geo_layout(temp, D_87E1A200);
    MainPool_FinalizeAllocation(temp);
}

extern void func_87F024CC(void);
// PORT: main_pool_alloc is declared in main_pool.h

void func_87E0AC0C(MinigameCountPicker *arg0) {
    func_87F024CC();
    func_87F0ADE0(&arg0->panel, 1);
    arg0->motion = main_pool_alloc(sizeof(MinigamePickerMotion), 0); // PORT: host size (was 0x8C)
    arg0->motion->owner = arg0;
}

/* PORT: func_87F02684 is declared in port_types.h */
void func_87E0AC6C(MinigameCountPicker *arg0) {
    func_87F02684(&arg0->panel.pool);
}

/* mkdraft:func_87E0AC8C begin */
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void func_87E0168C(s32 arg0, u8 arg1, s32 arg2);
extern void func_87E13490(void);
extern void func_87E134C0(void);
extern s32 func_87F0AFD0(u8 *arg0, f32 *arg1, f32 *arg2, s16 *rotation);
extern void func_87F0B2F4(u8 *, s16 *, f32, f32, f32, s32, s32);

// Clears the state word at arg0 + 0x0, creates a render entry with
// func_87F0AEC0 (resource group 0x0F000000, 0xD0 by 0x56 extent, entry callback
// func_87E0AA8C), passes func_87E0B2CC and the 0x8C-byte pool at arg0 + 0x34 as
// that entry's data words, and initializes the entry's geo state at obj + 0x24
// with the position D_87E1A234 (0, 36.5, 0) and rotationY -0x4000.
// func_87F0B2F4 then starts an animation with the 0x14000 flag word.
// func_87E0168C and the three func_87E134xx calls run whether or not the entry
// allocation succeeded.

void func_87E0AC8C(MinigameCountPicker *arg0) {
    MinigameModelSlot *obj;
    MinigamePickerMotion *parent;

    arg0->phase = 0;
    parent = arg0->motion;
    obj = func_87F0AEC0(&arg0->panel, func_87E0AA8C, 0x0F000000, 0xD0, 0x56, func_87E0B2CC, parent);
    if (obj != NULL) {
        ModelRenderer_ClearDisplayObject(&obj->model);
        Model_InitDisplayObject(&obj->model, 0, -1, arg0->geo);
        obj->model.unk_024.x = D_87E1A234[0];
        obj->model.unk_024.y = D_87E1A234[1];
        obj->model.unk_01E.x = -0x4000;
        func_87F0AFD0(parent->motion, &obj->model.unk_024.x, &obj->model.unk_030.x, &obj->model.unk_01E.x);
        func_87F0B2F4(parent->motion, &obj->model.unk_01E.x, 0.0f, 0.0f, 0.0f, 0xF, 0x14000);
    }
    func_87E0168C(3, 0x8C, 0xE);
    func_87E134C0();
    func_87E13490();
    func_87E13480(0);
}
/* mkdraft:func_87E0AC8C end */

void func_87F061D0(void);
void func_87E0ADA8(MinigameCountPicker *arg0, s32 arg1, s32 *arg2, s32 arg3, s32 arg4) {
    arg0->phase = 0;
    arg0->hideArrows = arg1;
    arg0->value = arg2;
    arg0->max = arg3;
    arg0->min = arg4;
    arg0->frames = 0;
    arg0->scroll = (f32) (*arg2 << 5);
    func_87E0AB9C();
    func_87E0ABBC(arg0);
    func_87E0AC0C(arg0);
    func_87F061D0();
    func_87E11C38(*arg0->value);
}

// Returns 1 once no panel of the picker is moving.
s32 func_87E0AE28(MinigameCountPicker *arg0) {
    MinigameModelSlot *node;
    s32 result = 1;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        MinigamePickerMotion *motion = ((MinigameRenderData *)node->model.unk_000.unk_14)->data;
        if (*(s32 *)(motion->motion + 0x84) != 0) {
            result = 0;
        }
    }
    return result;
}

extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, s16 *, f32, f32, f32, s32, s32);
void func_87E0AE64(MinigameCountPicker *arg0) {
    MinigameModelSlot *node;
    u8 *state;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        state = ((MinigamePickerMotion *)((MinigameRenderData *)node->model.unk_000.unk_14)->data)->motion;
        func_87F0B1A4(state, &node->model.unk_024.x, node->model.unk_024.x, node->model.unk_024.y - -120.0f,
                      node->model.unk_024.z + 200.0f, 15, 0x2000);
        func_87F0B2F4(state, &node->model.unk_01E.x, 180.0f, 0.0f, 0.0f, 15, 0);
    }
}

// Walks the node list at arg0 + 0x28 and for each node submits its state
// (the object at node + 0x38's offset 0xC) to func_87F0B1A4 with the node's
// position floats at offsets 0x48..0x50 (the second offset shifted by
// -360.0f), then randomizes the node's rotation through func_87F0B2F4:
// three draws from the LCG at Math_NextLcg, each scaled from [0,1) over
// 4294967296.0f to -45..45 degrees for the first two and -180..180 degrees
// for the third. func_87E0AE64 above is the same loop with fixed angles.
void func_87E0AF44(MinigameCountPicker *arg0) {
    f32 var_ft4;
    f32 var_ft5;
    u32 temp_s2;
    u32 temp_s3;
    u32 temp_v0;
    u8 *temp_s1;
    MinigameModelSlot *var_s0;

    for (var_s0 = arg0->panel.pool.head; var_s0 != NULL; var_s0 = var_s0->next) {
        temp_s1 = ((MinigamePickerMotion *)((MinigameRenderData *)var_s0->model.unk_000.unk_14)->data)->motion;
        func_87F0B1A4(temp_s1, &var_s0->model.unk_024.x, var_s0->model.unk_024.x, var_s0->model.unk_024.y + -360.0f,
                      var_s0->model.unk_024.z, 0xF, 0x2000);
        temp_s2 = Math_NextLcg();
        temp_s3 = Math_NextLcg();
        temp_v0 = Math_NextLcg();
        var_ft5 = (f32)(u32)temp_s3;
        var_ft4 = (f32)(u32)temp_v0;
        func_87F0B2F4(temp_s1, &var_s0->model.unk_01E.x, ((Port_IdoU32ToF32(temp_s2) / 4294967296.0f) * 90.0f) - 45.0f,
                      ((var_ft5 / 4294967296.0f) * 90.0f) - 45.0f,
                      ((var_ft4 / 4294967296.0f) * 360.0f) - 180.0f, 0xF, 0);
    }
}

extern s32 Audio_PlayDefaultSound(s32);
/* PORT: func_87F0277C is declared in port_types.h */// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_324FB0.c

s32 func_87E0B0EC(MinigameCountPicker *arg0) {
    s32 result = 2;
    s32 first_value;
    u16 flags;
    u16 held;

    arg0->frames += 1;
    flags = func_87F0E610(func_87E016C8(), -1);
    held = func_87F0E630(func_87E016C8(), -1);
    switch (arg0->phase) {
    case 0:
        if (func_87E0AE28(arg0) != 0) {
            arg0->phase = 1;
        }
        break;
    case 1:
        first_value = *arg0->value;
        *arg0->value +=
            ((held & 0x800) > 0) - ((held & 0x400) > 0);
        if (*arg0->value < arg0->min) {
            *arg0->value = arg0->min;
        }
        if (arg0->max < *arg0->value) {
            *arg0->value = arg0->max;
        }
        if (first_value != *arg0->value) {
            Audio_PlayDefaultSound(0xCF03);
        }
        if (flags & 0x8000) {
            func_87E0AE64(arg0);
            arg0->phase = 2;
            func_87E134E8();
            Audio_PlayDefaultSound(0xCF02);
            func_87E0168C(3, 0x8C, 0xE);
        } else if (flags & 0x4000) {
            func_87E0AF44(arg0);
            arg0->phase = 3;
            Audio_PlayCue(3);
            func_87E0168C(3, 0x8C, 0xE);
        }
        func_87E11C38(*arg0->value);
        break;
    case 2:
        if (func_87E0AE28(arg0) != 0) {
            result = 1;
        }
        break;
    case 3:
        if (func_87E0AE28(arg0) != 0) {
            result = 0;
        }
        break;
    }
    func_87F0277C(&arg0->panel.pool);
    func_87E0AA00(arg0);
    return result;
}

/* mkdraft:func_87E0B2CC begin */
extern void GfxImage_FillRectangle(Gfx **, s32, s32, s32, s32, u16);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
extern void func_87F061F0(void);
extern void func_87F06240(s32, s32, f32, f32, s32);

void func_87E0B2CC(MinigameRenderData *arg0) {
    f32 temp_fs0;
    f32 fv0;
    s32 var_s0;
    s32 var_s0_2;
    s32 var_s0_3;
    s32 var_s1;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v1;
    MinigameCountPicker *temp_s2;

    temp_s2 = ((MinigamePickerMotion *)arg0->data)->owner;
    fv0 = (f32)((u32)temp_s2->frames % 360U) * 20.0f * D_87E1B690;
    if (fv0 >= 0.0f) {
        var_v0 = (s32)(fv0 + 0.5f);
    } else {
        var_v0 = (s32)(fv0 - 0.5f);
    }
    temp_fs0 = D_80087E50[(s32)(var_v0 & 0xFFFF) >> 4];
    GfxImage_FillRectangle(&D_800D0510, 0, 0, 208, 86, 0xFFFEU);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetTextureFilter(D_800D0510++, G_TF_POINT);
    gDPSetRenderMode(D_800D0510++, 0, 0x0F0A7008);
    gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF279);
    Texture_Draw(0, 0, ResourceManager_GetTexture(425, 0), 0, 0);
    var_v1 = *temp_s2->value;
    if (var_v1 < temp_s2->max) {
        if (temp_fs0 >= 0.0f) {
            var_s0 = (s32)(temp_fs0 + 0.5f);
        } else {
            var_s0 = (s32)(temp_fs0 - 0.5f);
        }
        Texture_Draw(96, var_s0 + 6, ResourceManager_GetTexture(425, 2), 0, 0);
        var_v1 = *temp_s2->value;
    }
    if (temp_s2->min < var_v1) {
        fv0 = -1.0f * temp_fs0;
        if (fv0 >= 0.0f) {
            var_s0_2 = (s32)(fv0 + 0.5f);
        } else {
            var_s0_2 = (s32)(fv0 - 0.5f);
        }
        Texture_Draw(96, var_s0_2 + 51, ResourceManager_GetTexture(425, 1), 0, 0);
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    fv0 = temp_s2->scroll;
    temp_s2->scroll += (((f32)(*temp_s2->value << 5)) - temp_s2->scroll) * 0.25f;
    if (temp_s2->hideArrows == 0) {
        func_87F061F0();
        gDPSetScissor(D_800D0510++, G_SC_NON_INTERLACE, 92, 15, 116, 49);
        gDPSetPrimColor(D_800D0510++, 0, 0, 255, 230, 240, 255);
        gDPSetEnvColor(D_800D0510++, 90, 0, 0, 255);
        var_s0_3 = 1;
        if ((temp_s2->max + 1) >= 2) {
            var_s1 = 0x20;
            do {
                fv0 = temp_s2->scroll;
                if (fv0 >= 0.0f) {
                    var_v0_2 = (s32)(fv0 + 0.5f);
                } else {
                    var_v0_2 = (s32)(fv0 - 0.5f);
                }
                func_87F06240(92, (var_v0_2 - var_s1) + 0x10, 1.0f, 1.0f, var_s0_3);
                var_s0_3 += 1;
                var_s1 += 0x20;
            } while (temp_s2->max >= var_s0_3);
        }
    }
}
/* mkdraft:func_87E0B2CC end */

void func_87E0B6D4(MinigameCountPicker *arg0) {
    func_87F0AF4C(&arg0->panel);
}
