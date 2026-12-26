#include "global.h"
#include "enhancements/hue_choice.h" // PORT: hue choice / LZ shiny (an enhancement)
#include "44300.h"
#include "3FBE0.h"
#include "4C2E0.h"
#include "port_endian.h" // PORT: Port_Swap16
#include "229E0.h" // S1_GraphNode, the camera and model nodes, SceneLoadContext
extern void GfxImage_AttachDepthBuffer(u8 *, u8 *); // PORT: declaration kept from the port branch (merge)
extern s32 Pokemon_IsShinyDvs(s32); // PORT: declaration kept from the port branch (merge)


// Geo callback in the icon scene's layout (D_80094CF8): remembers the model node.
// PORT: the node is a host pointer (retail kept it in an s32).
u8 *D_80094CF0;
s32 func_80043700(s32 arg0, void *arg1) { if (!arg0) { D_80094CF0 = arg1; } return 0; }

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void PokeIcon_InitRenderScene(PokeIconList44300 *arg0, s32 arg1, s32 arg2) {
    void *camera;
    void *state;
    state = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->geoRoot = process_geo_layout(state, &D_80094CF8);
    arg0->model = D_80094CF0;
    MainPool_FinalizeAllocation(state);
    camera = ((S1_GraphNode *)arg0->geoRoot)->unk_0C;
    GeoCamera_SetViewport(camera, 0, 0, arg1, arg2);
    GeoCamera_SetPerspective(camera, 30.0f, 100.0f, 12800.0f);
}

// Render slot of a PokeIcon_CreateRenderList list (PokeIconSlot44300); PokeIcon_SetSlotBackdropCallback sets its callback.

// Render list made by PokeIcon_CreateRenderList; PokeIcon_InitRenderScene sets the geo layout at 0x14 and
// D_80094CF0 at 0x18.

// PORT: main_pool_alloc is declared in main_pool.h
// PORT: GfxImage_Allocate is declared in port_types.h

// Same code as Pokemon Stadium's PokeIcon_CreateRenderList (src/poke_icon.c): allocates
// arg1 slots, each with an arg2 x arg3 16-bit color image cleared to 0 and sharing the
// depth image, then sets up the scene with PokeIcon_InitRenderScene. GS clears the fields that
// Pokemon Stadium fills with -1 and gSpeciesDisplayTable, and also clears slot words
// 0x1C and 0x20.
PokeIconList44300 *PokeIcon_CreateRenderList(struct SceneLoadContext *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 i;
    PokeIconList44300 *list = main_pool_alloc(sizeof(PokeIconList44300), 0);

    if (list != NULL) {
        list->flags = 0;
        list->count = arg1;
        list->current = 0;
        list->delay = 0;
        list->loadContext = arg0;
        list->slots = main_pool_alloc(arg1 * sizeof(PokeIconSlot44300), 0);
        list->depth = NULL;
        list->geoRoot = NULL;
        list->model = NULL;

        if (arg0 != NULL) {
            list->depth = GfxImage_Allocate(0, 2, arg2, arg3, 1);
        }

        for (i = 0; i < arg1; i++) {
            list->slots[i].flags = 0;
            list->slots[i].fillColor = 0;
            list->slots[i].unk_1C = 0;
            list->slots[i].image = GfxImage_Allocate(0, 2, arg2, arg3, 0);
            list->slots[i].callback = NULL;
            _bzero(list->slots[i].image->img_p, arg2 * arg3 * 2);
            if (list->depth != NULL) {
                GfxImage_AttachDepthBuffer((u8 *)list->slots[i].image, (u8 *)list->depth);
            }
        }

        PokeIcon_InitRenderScene(list, arg2, arg3);
    }
    return list;
}
extern u16 Pokemon_GetDisplaySpecies();

// Points slot arg1 at a species (arg2 == 0) or a party record (arg2 != 0, arg3 is
// the record) and marks it for rendering.
s32 PokeIcon_SetSlotSubject(PokeIconList44300 *arg0, s32 arg1, s32 arg2, intptr_t arg3) {
    s32 species;
    PokeIconSlot44300 *slot;
    s32 var_v1 = 0;
    if ((arg0 != NULL) && (arg1 < arg0->count)) {
        if (arg0->slots != NULL) {
            slot = &arg0->slots[arg1];
            slot->flags = 0;
            if (arg2 != 0) {
                species = Pokemon_GetDisplaySpecies((void *)arg3);
                slot->flags |= 2;
            } else {
                species = arg3;
            }
            slot->unk_02 = 0;
            slot->flags |= 1;
            slot->frame = SpeciesModel_GetFrame(species);
            SpeciesModel_GetPosition(species, &slot->rotation);
            slot->scale = SpeciesModel_GetScale(species);
            var_v1 = 1;
            slot->unk_1C = arg3;
        }
    }
    return var_v1;
}

void PokeIcon_SetSlotSpecies(PokeIconList44300 *arg0, s32 arg1, s32 arg2) {
    PokeIcon_SetSlotSubject(arg0, arg1, 0, arg2);
}

void PokeIcon_SetSlotPokemon(PokeIconList44300 *arg0, s32 arg1, void *arg2) {
    PokeIcon_SetSlotSubject(arg0, arg1, 1, (intptr_t)arg2);
}

s32 PokeIcon_SetSlotRotationY(PokeIconList44300 *arg0, s32 arg1, s16 arg2) {
    s32 var_v1 = 0;
    if ((arg0 != NULL) && (arg1 < arg0->count) && (arg0->slots != NULL)) {
        arg0->slots[arg1].unk_02 = arg2;
        var_v1 = 1;
    }
    return var_v1;
}

s32 PokeIcon_SetSlotAnimFrame(PokeIconList44300 *arg0, s32 arg1, s16 arg2) {
    s32 var_v1 = 0;
    if ((arg0 != NULL) && (arg1 < arg0->count) && (arg0->slots != NULL)) {
        arg0->slots[arg1].frame = arg2;
        var_v1 = 1;
    }
    return var_v1;
}

s32 PokeIcon_SetSlotPosition(PokeIconList44300 *arg0, s32 arg1, void *arg2) {
    s32 result = 0;

    if (arg0 != NULL && arg1 < arg0->count) {
        if (arg0->slots != NULL && arg2 != NULL) {
            arg0->slots[arg1].rotation = *(Vec3f *)arg2;
            result = 1;
        }
    }
    return result;
}

s32 PokeIcon_SetSlotScale(PokeIconList44300 *arg0, s32 arg1, f32 arg2) {
    s32 var_v1 = 0;
    if ((arg0 != NULL) && (arg1 < arg0->count) && (arg0->slots != NULL)) {
        arg0->slots[arg1].scale = arg2;
        var_v1 = 1;
    }
    return var_v1;
}

s32 PokeIcon_SetSlotFillColor(PokeIconList44300 *arg0, s32 arg1, u16 arg2) {
    s32 var_v1 = 0;
    if ((arg0 != NULL) && (arg1 < arg0->count) && (arg0->slots != NULL)) {
        arg0->slots[arg1].fillColor = arg2;
        var_v1 = 1;
    }
    return var_v1;
}

s32 PokeIcon_SetSlotBackdropCallback(PokeIconList44300 *arg0, s32 arg1, PokeIconSlotCallback44300 arg2) {
    s32 var_v1 = 0;
    if ((arg0 != NULL) && (arg1 < arg0->count)) {
        if (arg0->slots != NULL) {
            arg0->slots[arg1].callback = arg2;
            var_v1 = 1;
        }
    }
    return var_v1;
}

/* mkdraft:PokeIcon_RenderSlot begin */
extern s8 D_80094CF4;
extern Gfx *D_800D0510;
extern u16 Pokemon_GetDisplaySpecies();
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void GfxImage_SetRenderTarget(Gfx **displayList, GfxImage *image);// PORT: as defined in game/src/7A50.c
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data); // PORT: as defined in src/3FBE0.c
extern void GeoRender_AdvanceFrameCounter(void);
extern void func_8003C964(s32);
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void GfxImage_FillCurrent(Gfx **, u16);
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
extern s32 SceneObject_SetModelVariant(u8 *object, s32 kind, u16 value); // PORT: as defined in src/3FBE0.c
extern void ModelAnim_SetFrame(u8 *arg0, s16 value); // PORT: as defined in src/3EA20.c

// Three-component vector copied into the model's 0x24 field.

// Textures the icon slots into a shared color/depth pair, choosing one of two
// render paths per slot.


void PokeIcon_RenderSlot(PokeIconList44300 *arg0, s32 arg1) {
    S1_unk_D_86002F34_00C *camera;
    S1_unk_D_86002F58_004_000 *model;
    PokeIconSlot44300 *slot;
    void *model0;
    s32 species;
    u8 *record;
    u16 variant;

    camera = ((S1_GraphNode *)arg0->geoRoot)->unk_0C;
    slot = &arg0->slots[arg1];
    model0 = ((SceneProcessedModel *)((SceneLoadContext *)arg0->loadContext)->loadedModel)->geometry[0];
    if (slot->flags & 2) {
        record = (u8 *)slot->unk_1C;
        species = Pokemon_GetDisplaySpecies(record);
        variant = *(u16 *)(record + 0x16);
    } else {
        species = slot->unk_1C;
        variant = 0;
    }
    model = (S1_unk_D_86002F58_004_000 *)arg0->model;
    *(Vec3f *)&model->unk_024 = slot->rotation;
    Vec3f_SetComponentsDuplicate(&model->unk_030, slot->scale, slot->scale, slot->scale);
    model->unk_01E.y = slot->unk_02;
    ModelRenderer_ClearDisplayObject((void *)arg0->model);
    // The high halfword of species is the second s16 the model setup reads; the
    // byte-cast form keeps the load as the retail lh rather than a shift.
    Model_InitDisplayObject(arg0->model, 0, (s16)species, model0);
    SceneObject_SetModelVariant(arg0->model, species, variant);
    if (D_80094CF4 != -1) {
        model->poolIndex = D_80094CF4;
        D_80094CF4 = -1;
    }
    ModelAnim_SetResourceAnimation((void *)arg0->loadContext, (void *)arg0->model, 1);
    ModelAnim_SetFrame(arg0->model, (u8)slot->frame);
    model->unk_000.unk_02 &= ~0x40;
    model->unk_000.unk_02 |= 0x80;
    Camera_ComputeEyeFromAngles(&camera->unk_60.at, &camera->unk_60.eye, 1250.0f, 0x71C, -0xE39);
    GfxImage_SetRenderTarget(&D_800D0510, arg0->slots[arg1].image);
    GeoRender_AdvanceFrameCounter();
    func_8003C964(3);
    Geo_RenderRootNode(arg0->geoRoot);
    if (slot->callback == NULL) {
        GfxImage_FillCurrent(&D_800D0510, slot->fillColor);
    } else {
        // The callback's value is discarded. Declaration-only change: `s32`
        // instead of `void` keeps that return in $v0 across the two packet
        // writes, which is the retail allocation. With `void` the differ scores
        // 420 plain / 385 with FD_RELOC=1.
        // FAKE: the return type does not describe the callee; it exists to hold
        // $v0 live. Score without this cast: 420 plain, 385 relocated.
        slot->callback(slot);
        gDPPipeSync(D_800D0510++);
        gDPSetTexturePersp(D_800D0510++, G_TP_PERSP);
        GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, slot->image->width, slot->image->height);
    }
    func_8003C964(1);
    Geo_RenderRootNode(arg0->geoRoot);
}
/* mkdraft:PokeIcon_RenderSlot end */


extern u16 Color_AdjustRGB5551(u16, ColorAdjustment); // PORT: as in 229E0.h; the packed adjustment word is passed as a ColorAdjustment
// PORT: Pokemon_GetDisplaySpecies is declared in 641E0.h
// PORT: SceneLoader_PollModelLoad is declared in port_types.h
// PORT: SceneLoader_WaitModelLoad is declared in port_types.h
// PORT: SceneLoader_RequestModelLoad is declared in port_types.h


s32 PokeIcon_UpdateListLoads(PokeIconList44300 *arg0, s32 arg1) {
    s32 result = -1;

    if (arg0->delay > 0) {
        arg0->delay--;
        if (arg0->delay == 0) {
            PokeIconSlot44300 *slot = &arg0->slots[arg0->current];
            Func80041FA0State adjustment;

            result = arg0->current;
            slot->flags &= ~1;
            arg0->current++;
            if (arg0->current >= arg0->count) {
                arg0->current = 0;
            }
            if (arg0->flags & 2) {
                if (slot->flags & 2) {
                    adjustment.word = Model_ComputeNicknameColorVariant((unk_func_8003F5AC_arg1 *)slot->unk_1C).raw;
                } else {
                    adjustment.word = 0;
                }
                if (adjustment.word != 0) {
                    GfxImage *image = slot->image;
                    s32 total = image->height * image->width;
                    s32 i = 0;
                    u16 *pixels = (u16 *)image->img_p;

                    for (i = 0; i < total; i++, pixels++) {
                        // PORT: the image holds big-endian RGBA5551 (the render target's readback)
                        *pixels = Port_Swap16(Color_AdjustRGB5551(Port_Swap16(*pixels), (ColorAdjustment){ .raw = adjustment.word }));
                    }
                    // PORT: the CPU has recoloured the picture the GPU drew, so the RDRAM pixels are the picture now:
                    // drop the render target (its transparent corners keep its stamp valid), as Plethron's
                    // PokeIcon_AdjustImageColors does
                    Port_GfxForgetRenderTargets(image->img_p, total * 2);
                }
            }
        }
    } else if (arg0->flags & 1) {
        if ((arg1 != 0) ? SceneLoader_WaitModelLoad(arg0->loadContext)
                        : SceneLoader_PollModelLoad(arg0->loadContext)) {
            arg0->flags &= ~1;
            PokeIcon_RenderSlot(arg0, arg0->current);
            arg0->delay = D_80094D80;
        }
    } else {
        s32 i;
        PokeIconSlot44300 *slot;

        for (i = 0; i < arg0->count; i++) {
            slot = &arg0->slots[i];
            if (slot->flags & 1) {
                s32 species;
                Func80041FA0State adjustment2;
                s32 variant = 0;
                u16 monId;

                arg0->flags |= 1;
                if (slot->flags & 2) {
                    u8 *mon = (u8 *)slot->unk_1C;

                    species = Pokemon_GetDisplaySpecies(mon);
                    if (arg0->flags & 2) {
                        adjustment2.word = 0;
                    } else if (arg0->flags & 4) {
                        adjustment2.word = 0;
                    } else {
                        adjustment2.word = Model_ComputeNicknameColorVariant((unk_func_8003F5AC_arg1 *)mon).raw;
                    }
                    monId = *(u16 *)(mon + 0x16);
                    variant = Port_ShinyOf(mon, Pokemon_IsShinyDvs(monId)); // PORT: LZ's shiny choice
                } else {
                    species = slot->unk_1C;
                    adjustment2.word = 0;
                }
                if (arg0->flags & 0x100) {
                    variant = 1;
                }
                SceneLoader_RequestModelLoad(arg0->loadContext, (u16)species, adjustment2, variant);
                arg0->current = i;
                break;
            }
        }
    }
    return result;
}

// The pixels of icon arg1's image.
u8 *PokeIcon_GetImage(PokeIconList44300 *arg0, s32 arg1) {
    u8 *result = NULL;
    if (arg1 < arg0->count) {
        result = arg0->slots[arg1].image->img_p;
    }
    return result;
}

s32 PokeIcon_IsListIdle(PokeIconList44300 *arg0) {
    s32 var_v1 = 1;
    s32 var_v0;

    for (var_v0 = 0; var_v0 < arg0->count; var_v0++) {
        if (arg0->slots[var_v0].flags & 1) {
            var_v1 = 0;
            break;
        }
    }
    return var_v1;
}

// Poses icon arg1 from row arg3 of the pose table arg2 (PokeIcon_LoadPoseTable).
s32 PokeIcon_SetSlotPose(PokeIconList44300 *arg0, s32 arg1, u8 *arg2, s32 arg3) {
    s32 var_v1;
    Vec3f sp28;
    var_v1 = 0;
    if ((arg0 != NULL) && (arg2 != NULL)) {
        PokeIcon_SetSlotRotationY(arg0, arg1, IconPose_GetRotationY(arg2, arg3));
        PokeIcon_SetSlotAnimFrame(arg0, arg1, (s16)IconPose_GetFrame(arg2, arg3));
        PokeIcon_SetSlotScale(arg0, arg1, IconPose_GetScale(arg2, arg3));
        IconPose_GetPosition(arg2, arg3, &sp28);
        PokeIcon_SetSlotPosition(arg0, arg1, &sp28);
        var_v1 = 1;
    }
    return var_v1;
}

extern s8 D_80094CF4; void func_80044250(s8 value) { D_80094CF4 = value; }
