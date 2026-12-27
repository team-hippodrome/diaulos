#include "mods.h" // PORT: Pokémon from outside the game
#include "global.h"
#include "enhancements/hue_choice.h" // PORT: hue choice / LZ shiny (an enhancement)
#include "geo.h"
#include "controller.h"
#include "43700.h"
#include "3FBE0.h"
#include "641E0.h"
extern void GfxImage_AttachDepthBuffer(u8 *, u8 *); // PORT: declaration kept from the port branch (merge)
extern void GfxImage_FillCurrent(); // PORT: declaration kept from the port branch (merge)
extern void GfxImage_SetRenderTarget(); // PORT: declaration kept from the port branch (merge)



// PORT: C-owned so it holds a host pointer (lifted, it was an s32): the model node the preview layout's callback
// reports
void *D_80126F40;

/* Geo layout callback in the model preview layout D_80094C64: on call 0 (`arg0` == 0) stores node `arg1` in D_80126F40, which ModelPreview_BuildScene
 * takes as the preview's model node right after process_geo_layout. Returns 0. Stadium 1 twin: PokeIcon_CapturePreviewGeoNode. */
s32 ModelPreview_CaptureGeoNode(s32 arg0, void *arg1) { // PORT: arg1 is the node (was s32)
    if (!arg0) {
        D_80126F40 = arg1;
    }
    return 0;
}

/* Clears selection record `arg0` (flags and value). Called by ModelPreview_Create. */
void ModelPreview_ClearSelection(PreviewSelectionRecord *arg0) {
    arg0->flags = 0;
    arg0->value = 0;
}

/* Stores selection `arg2` in record `arg0` and marks it pending (flag 2). With `arg1` set, `arg2` is a Pokemon record: the species comes from
 * func_80064728, flag 1 is set and Model_ComputeNicknameColorVariant writes its nickname hue to `arg4`. Otherwise `arg2` is a species id and `arg4` is 0.
 * The species is written to `arg3`. Called by ModelPreview_SetSelection. */
// arg2 is a party record when arg1 is set, else a species. PORT: intptr_t (was s32, which truncated the record).
void ModelPreview_StoreSelection(PreviewSelectionRecord *arg0, s32 arg1, intptr_t arg2, s32 *arg3, s32 *arg4) {
    if (arg1 != 0) {
        *arg3 = Pokemon_GetDisplaySpecies((u8 *)arg2);
        arg0->flags |= 1;
        *arg4 = Model_ComputeNicknameColorVariant((unk_func_8003F5AC_arg1 *)arg2).raw;
    } else {
        *arg3 = arg2;
        arg0->flags &= 0xFFFE;
        *arg4 = 0;
    }
    arg0->flags |= 2;
    arg0->value = arg2;
}

/* Clears the pending flag (2) of selection record `arg0` once ModelPreview_RefreshSelection has applied the selection to the preview model. */
void ModelPreview_ClearSelectionPending(PreviewSelectionRecord *arg0) {
    arg0->flags &= (u16)~2;
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
extern void *process_geo_layout();

/* Builds the preview's scene from geo layout D_80094C64 in its own pool and
 * sets the camera viewport and a 30 degree perspective. */
// PORT: returns the root node
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: GeoCamera_SetViewport is declared in 229E0.h
// PORT: GeoCamera_SetPerspective is declared in 229E0.h
void ModelPreview_BuildScene(u8 *arg0, s16 arg1, s16 arg2, s32 arg3, s32 arg4) {
    ModelPreviewState *state = (ModelPreviewState *)arg0; // PORT: typed (were raw offsets 0x18/0x1C)
    void *temp;
    temp = MainPool_AllocState(main_pool_get_available(), 0);
    state->layout = (void *)process_geo_layout(temp, &D_80094C64);
    state->model = D_80126F40;
    MainPool_FinalizeAllocation(temp);
    GeoCamera_SetViewport(((S1_GraphNode *)state->layout)->unk_0C, arg1, arg2, arg3, arg4); // PORT: the root's camera
    GeoCamera_SetPerspective(((S1_GraphNode *)state->layout)->unk_0C, 30.0f, 100.0f, 12800.0f);
}

// PORT: main_pool_alloc is declared in main_pool.h
// PORT: GfxImage_Allocate is declared in port_types.h
ModelPreviewState *ModelPreview_Create(void *resource, s32 width, s32 height) {
    ModelPreviewState *state;

    state = main_pool_alloc(sizeof(ModelPreviewState), 0);
    if (state != NULL) {
        state->flags = 0x106;
        state->clearColor = 1;
        state->callback = NULL;
        state->countdown = 0;
        state->rotationStep = 0;
        state->width = width;
        state->height = height;
        state->scale = 1.0f;
        state->resource = resource;
        state->layout = NULL;
        state->model = NULL;
        state->image = GfxImage_Allocate(0, 2, width, height, 0);
        state->depth = GfxImage_Allocate(0, 2, width, height, 1);
        GfxImage_AttachDepthBuffer(state->image, state->depth);
        ModelPreview_BuildScene((u8 *)state, 0, 0, width, height);
        ModelPreview_ClearSelection(&state->selection);
    }
    return state;
}

/* Sets preview `arg0`'s clearColor, the RGBA16 fill that ModelPreview_ClearImage writes with GfxImage_FillCurrent when no background callback is set.
 * Returns 0 if `arg0` is NULL, otherwise 1. */
s32 ModelPreview_SetClearColor(u8 *arg0, u16 arg1) { s32 result = 0; if (arg0 != NULL) { *(u16 *)(arg0 + 2) = arg1; result = 1; } return result; }

/* Sets preview `arg0`'s background callback, which ModelPreview_ClearImage calls (then clearing only the depth buffer) instead of filling the image
 * with clearColor. Returns 0 if `arg0` is NULL, otherwise 1. */
s32 ModelPreview_SetBackgroundCallback(u8 *arg0, void *arg1) { s32 result = 0; if (arg0 != NULL) { ((ModelPreviewState *)arg0)->callback = arg1; result = 1; } return result; } // PORT: typed (was an s32 at +8)

extern Vec3s D_800948DC;
extern f32 SpeciesModel_GetScale(s32);
extern s32 SpeciesModel_GetPosition(s32, Vec3f *);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
// Resolve the pending record/species selection into the preview display object.
void ModelPreview_RefreshSelection(void *state) {
    PreviewSelectionRecord *selection = &((ModelPreviewState *)state)->selection;
    u8 *record;
    s32 species;
    u16 variant;
    if (selection->flags & 1) {
        record = (u8 *)selection->value;
        species = Pokemon_GetDisplaySpecies(record);
        variant = *(u16 *)(record + 0x16);
    } else {
        species = selection->value;
        variant = 0;
    }
    ((ModelPreviewState *)state)->rotationStep = 256;
    ((ModelPreviewState *)state)->countdown = 0;
    ((ModelPreviewState *)state)->scale = SpeciesModel_GetScale(species);
    SpeciesModel_GetPosition(species, &((S1_unk_D_86002F58_004_000 *)((ModelPreviewState *)state)->model)->unk_024); // PORT: typed (was model + 0x24)
    ((S1_unk_D_86002F58_004_000 *)((ModelPreviewState *)state)->model)->unk_01E = D_800948DC; // PORT: typed (was model + 0x1E)
    ModelRenderer_ClearDisplayObject(((ModelPreviewState *)state)->model);
    Model_InitDisplayObject(((ModelPreviewState *)state)->model, 0, (s16)species, ((SceneProcessedModel *)((SceneLoadContext *)((ModelPreviewState *)state)->resource)->loadedModel)->geometry[0] /* PORT: typed via host SceneLoadContext/SceneProcessedModel (was N64 +0x38 -> +8) */);
    SceneObject_SetModelVariant(((ModelPreviewState *)state)->model, species, variant);
    ModelAnim_SetResourceAnimation((SceneLoadContext *)((ModelPreviewState *)state)->resource, ((ModelPreviewState *)state)->model, Port_ModIdleClip(species, 1)); // PORT: or a mod's idle clip (src/port/mods.h)
    ((ModelPreviewState *)state)->model[2] &= ~0x40;
    ((ModelPreviewState *)state)->model[2] |= 0x80;
    ModelPreview_ClearSelectionPending(selection);
}

// PORT: SceneLoader_RequestModelLoad is declared in port_types.h
// PORT: SceneLoader_WaitModelLoad is declared in port_types.h
s32 ModelPreview_SetSelection(u8 *root, s32 from_record, intptr_t value, s32 load) { // PORT: value is intptr_t
    s32 result = 0;
    s32 species;
    Func80041FA0State adjustment;
    PreviewSelectionRecord *selection;
    s32 variant;
    selection = &((ModelPreviewState *)root)->selection; // PORT: typed (was root + 0x28)
    if ((selection->flags & 2) == 0) {
        variant = 0;
        ModelPreview_StoreSelection(selection, from_record, value, &species, &adjustment.word);
        if (from_record != 0) {
            variant = Port_MonShiny((const u8 *)value); // PORT: LZ's shiny choice (was Pokemon_IsShinyDvs of its DVs)
        }
        if (load != 0) {
            result = SceneLoader_RequestModelLoad(((ModelPreviewState *)root)->resource, /* PORT: no s32 cast */ (u16)species, adjustment, variant);
        } else {
            result = 1;
        }
        if (((ModelPreviewState *)root)->flags & 0x100) {
            if (load != 0) {
                SceneLoader_WaitModelLoad(((ModelPreviewState *)root)->resource); // PORT: no s32 cast
            }
            ModelPreview_RefreshSelection(root);
        }
    }
    return result;
}

/* Shows the Pokemon in party record `arg1` (species, form and shiny DVs),
 * loading its model. */
void ModelPreview_SetPokemon(void* arg0, void* arg1) {
    ModelPreview_SetSelection(arg0, 1, (intptr_t)arg1, 1);
}

// Return the model-selection load status consumed by the preview browser.
//@src/fragments/32/fragment32_1B1330.c
s32 ModelPreview_SetSpecies(void *state, s32 species) {
    return ModelPreview_SetSelection(state, 0, species, 1);
}

/* Selects species `arg1` for preview `arg0` without requesting a model load (ModelPreview_SetSelection with from_record 0 and load 0);
 * the Pokedex uses it when the species' model is already loaded in the preview's resource. */
void ModelPreview_SelectSpeciesNoLoad(void* arg0, void* arg1) {
    ModelPreview_SetSelection(arg0, 0, (intptr_t)arg1, 0);
}

// Reuse a selection only when both preview states share the same resource.
s32 ModelPreview_TryCopySelection(ModelPreviewState *dest, ModelPreviewState *source) {
    s32 result = 0;
    if (dest->resource == source->resource) {
        dest->selection = source->selection;
        dest->resource = source->resource;
        result = 1;
        ModelPreview_RefreshSelection(dest);
    }
    return result;
}

/* Polls the preview's pending 3D model load (SceneLoader_PollModelLoad on its load context). Once the load has finished it applies the selection with
 * ModelPreview_RefreshSelection and returns the first word of the loaded model; otherwise returns 0.
 * The Pokedex and the debug model/icon screens poll it each frame. */
// PORT: SceneLoader_PollModelLoad is declared in port_types.h
s32 ModelPreview_PollModelLoad(u8 *arg0) {
    s32 result = 0;
    if (SceneLoader_PollModelLoad(((ModelPreviewState *)arg0)->resource) != 0) { // PORT: it takes one argument
        result = ((SceneProcessedModel *)((SceneLoadContext *)((ModelPreviewState *)arg0)->resource)->loadedModel)->species; // PORT: the loaded model's species (was a u16 read at N64 +0x38, the pointer's low half on the host)
        ModelPreview_RefreshSelection(arg0);
    }
    return result;
}

// Modes 1-3 edit position, 4 edits rotationY, 5 scale, and 6 animation frame.
void ModelPreview_ApplyEditControls(ModelPreviewState *state) {
    state->flags &= ~4;
    state->model[2] &= ~0x20;
    *(s16 *)(state->model + 0x1E) = 0;
    switch (D_80094C60) {
    case 1:
        if (D_80087200->buttonsHeld & 0x200) {
            *(f32 *)(state->model + 0x24) -= 1.0f;
        }
        if (D_80087200->buttonsHeld & 0x100) {
            *(f32 *)(state->model + 0x24) += 1.0f;
        }
        break;
    case 2:
        if (D_80087200->buttonsHeld & 0x200) {
            *(f32 *)(state->model + 0x28) -= 1.0f;
        }
        if (D_80087200->buttonsHeld & 0x100) {
            *(f32 *)(state->model + 0x28) += 1.0f;
        }
        break;
    case 3:
        if (D_80087200->buttonsHeld & 0x200) {
            *(f32 *)(state->model + 0x2C) -= 1.0f;
        }
        if (D_80087200->buttonsHeld & 0x100) {
            *(f32 *)(state->model + 0x2C) += 1.0f;
        }
        break;
    case 4:
        if (D_80087200->buttonsHeld & 0x200) {
            *(s16 *)(state->model + 0x20) -= 64;
        }
        if (D_80087200->buttonsHeld & 0x100) {
            *(s16 *)(state->model + 0x20) += 64;
        }
        break;
    case 5:
        if (D_80087200->buttonsHeld & 0x200) {
            state->scale -= 0.1f;
        }
        if (D_80087200->buttonsHeld & 0x100) {
            state->scale += 0.1f;
        }
        break;
    case 6: {
        u8 *model = state->model;
        s16 maximum = *(u16 *)(*(u8 **)(model + 0x44) + 0xA) - 1;
        s16 frame = *(s32 *)(model + 0x48) >> 16;
        s32 buttons = D_80087200->buttonsRepeat;
        if ((buttons & 0x200) && frame > 0) {
            frame--;
        }
        if ((buttons & 0x100) && frame < maximum) {
            frame++;
        }
        *(s32 *)(model + 0x48) = frame << 16;
        break;
    }
    }
}

/*
 * Reads buttonsHeld from D_80087200 and nudges arg1 (Vec3s) by 0x400 per held direction. arg0 == 0
 * selects buttons 0x800 (+x), 0x400 (-x), 0x200 (+y) and 0x100 (-y); any other arg0 selects 8, 4, 2
 * and 1 for the same four directions. Returns 1 if any of the four buttons was held, otherwise 0.
 * Called by ModelPreview_Update (same file).
 * pj64 (Dec 20 hunt on a382167): hit in scene "pokedex entry", called from ModelPreview_Update+0x44. */
s32 func_8004335C(s32 arg0, u8 *arg1) {
    s32 var_a0;
    s32 var_a1;
    s32 var_a2;
    s32 var_v0;
    s32 result;

    result = 0;
    if (arg0 == 0) {
        var_v0 = 0x800;
        var_a0 = 0x400;
        var_a1 = 0x200;
        var_a2 = 0x100;
    } else {
        var_v0 = 8;
        var_a0 = 4;
        var_a1 = 2;
        var_a2 = 1;
    }
    if ((D_80087200->buttonsHeld & var_v0) != 0) {
        result = 1;
        ((Vec3s *)arg1)->x = ((Vec3s *)arg1)->x + 0x400;
    }
    if ((D_80087200->buttonsHeld & var_a0) != 0) {
        result = 1;
        ((Vec3s *)arg1)->x = ((Vec3s *)arg1)->x - 0x400;
    }
    if ((D_80087200->buttonsHeld & var_a1) != 0) {
        result = 1;
        ((Vec3s *)arg1)->y = ((Vec3s *)arg1)->y + 0x400;
    }
    if ((D_80087200->buttonsHeld & var_a2) != 0) {
        result = 1;
        ((Vec3s *)arg1)->y = ((Vec3s *)arg1)->y - 0x400;
    }
    return result;
}

/*
 * Stub that ignores arg0 and returns 0. Called by ModelPreview_Update (same file).
 * pj64 (Dec 20 hunt on a382167): hit in scene "pokedex entry", called from ModelPreview_Update+0x58. */
s32 func_80043444(u8 *arg0) { return 0; }

// Advance rotationY while damping rotationX back to zero.
void ModelPreview_UpdateAutoRotation(u8 *state) {
    s16 step;
    s16 increment;
    s16 *rotation = &((S1_unk_D_86002F58_004_000 *)((ModelPreviewState *)state)->model)->unk_01E.x; // PORT: typed

    if (((ModelPreviewState *)state)->rotationStep < 256) {
        ((ModelPreviewState *)state)->rotationStep += 16;
    }
    rotation[1] += ((ModelPreviewState *)state)->rotationStep;
    increment = ((ModelPreviewState *)state)->rotationStep;
    step = (rotation[0] < 0 ? -rotation[0] : rotation[0]) / 12;
    if (step < 8) {
        step = 8;
    }
    if (step < increment) {
        increment = step;
    }
    rotation[0] = Math_StepToS(rotation[0], 0, increment);
}

extern s32 func_8004335C();
/* Per-frame update: applies the edit controls when enabled, handles stick
 * rotation (flag 2) and resumes auto rotation (flag 4) 120 frames after the
 * last input, then applies the preview scale to the model. */
// PORT: Vec3f_SetComponentsDuplicate is declared in 229E0.h
void ModelPreview_Update(u8 *arg0) { // PORT: arg0 is a ModelPreviewState (fields typed)
    s32 result;
    u16 flags;
    s16 countdown;
    f32 scale;

    result = 0;
    if (D_80094C60 != 0) {
        ModelPreview_ApplyEditControls((ModelPreviewState *)arg0);
    }
    flags = *(u16 *)(arg0 + 0);
    if (*(u16 *)(arg0 + 0) & 2) {
        result = func_8004335C((*(u16 *)(arg0 + 0) & 1) != 0, &((S1_unk_D_86002F58_004_000 *)((ModelPreviewState *)arg0)->model)->unk_01E);
        if (result == 0) {
            result = func_80043444((u8 *)&((S1_unk_D_86002F58_004_000 *)((ModelPreviewState *)arg0)->model)->unk_01E);
        }
    }
    if (result != 0) {
        ((ModelPreviewState *)arg0)->rotationStep = 0;
        ((ModelPreviewState *)arg0)->countdown = 0x78;
    } else if (*(u16 *)(arg0 + 0) & 4) {
        countdown = ((ModelPreviewState *)arg0)->countdown;
        if (countdown > 0) {
            ((ModelPreviewState *)arg0)->countdown = countdown - 1;
        } else {
            ModelPreview_UpdateAutoRotation(arg0);
        }
    }
    scale = ((ModelPreviewState *)arg0)->scale;
    Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)((ModelPreviewState *)arg0)->model)->unk_030, scale, scale, scale);
}

extern void GfxImage_ClearDepthRectangle();
/* Clears the preview image to its clear color, or draws the preview's
 * background callback and clears only the depth buffer. */
void ModelPreview_ClearImage(u8 *arg0) {
    void (*callback)();
    callback = ((ModelPreviewState *)arg0)->callback; // PORT: typed (was +8)
    if (callback == NULL) {
        GfxImage_FillCurrent(&D_800D0510, *(u16 *)(arg0 + 2));
    } else {
        callback(arg0);
        gDPPipeSync(D_800D0510++);
        gDPSetTexturePersp(D_800D0510++, G_TP_PERSP);
        GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, *(s16 *)(arg0 + 4), *(s16 *)(arg0 + 6));
    }
}

extern void ModelPreview_Update();
extern void ModelPreview_ClearImage();
extern void GeoRender_AdvanceFrameCounter();
extern void Geo_RenderRootNode();
/* Updates the preview, renders its scene into the preview image and returns
 * the image's pixels. */
u8 *ModelPreview_Render(u8 *arg0) { // PORT: returns the image's pixels (was s32); fields typed
    ModelPreview_Update(arg0);
    GfxImage_SetRenderTarget(&D_800D0510, ((ModelPreviewState *)arg0)->image);
    ModelPreview_ClearImage(arg0);
    GeoRender_AdvanceFrameCounter();
    Geo_RenderRootNode(((ModelPreviewState *)arg0)->layout);
    return ((GfxImage *)((ModelPreviewState *)arg0)->image)->img_p;
}

/*
 * Stores value in D_80094C60 when 0 <= value < 7; other values are ignored. No caller found in code or data statically.
 */
void func_800436CC(s32 value) { if (value >= 0 && value < 7) D_80094C60 = value; }


/*
 * Returns D_80094C60. No caller found in code or data statically.
 */
s32 func_800436E8(void) {
    return D_80094C60;
}
