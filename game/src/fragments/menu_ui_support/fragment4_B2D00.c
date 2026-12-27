#include "global.h"
#include "controller.h"
#include "fragment4.h"


// Named bits in the selection script's flag word at offset 16.

// PORT: the library's functions take host pointers and typed records (they used s32 addresses and N64 offsets).
void WidgetResources_Release(Fragment4ResourceView *arg0) {
    Fragment4TextRecordView *text;
    WidgetTextureRecord *texture;

    if (arg0->unk_28 != NULL) {
        texture = arg0->unk_28;
        while (texture->archive >= 0) {
            func_81802DC8((u8 *)texture);
            texture++;
        }
    }
    if (arg0->unk_24 != NULL) {
        text = arg0->unk_24;
        while (text->archive >= 0) {
            func_81802E34((u8 *)text);
            text++;
        }
    }
    if (arg0->unk_20 != NULL) {
        func_81803B18(arg0->unk_20);
    }
    if (arg0->unk_1C != NULL) {
        func_81802D98(arg0->unk_1C);
    }
}

extern void ResourceManager_LoadTextureFile(s32 arg0);
void func_818047E0(Fragment4DefinitionView *arg0) {
    WidgetVariant *variant;

    variant = arg0->variants;
    WidgetResources_Release(&arg0->resources);
    if (arg0->variants != NULL) {
        while (variant->id >= 0) {
            WidgetResources_Release(variant->resource);
            variant++;
        }
        ResourceManager_LoadTextureFile(0x1B);
        ResourceManager_LoadTextureFile(0x79);
    }
}

void func_81804858(Fragment4DefinitionView **arg0) {
    while (*arg0 != NULL) {
        func_818047E0(*arg0);
        arg0++;
    }
}

void WidgetDefinitions_Initialize(Fragment4DefinitionView **list, Fragment4StateView *state) {
    s32 i;
    u8 *resource;

    while (*list != NULL) {
        if ((*list)->initialize != NULL) {
            (*list)->initialize(*list, state);
        }
        for (i = 0; i < state->count; i++) {
            resource = func_818054D0(*list, (u8)i);
            if (((Fragment4ResourceView *)resource)->unk_20 != NULL) {
                WidgetSelection_ResetToDefault(((Fragment4ResourceView *)resource)->unk_20, state);
            }
        }
        list++;
    }
}

void WidgetState_Initialize(Fragment4StateView *state, s32 controller, s32 count, void *definitions, void *arg4) {
    state->unk_04 = arg4;
    state->unk_1C = state->unk_1F = 0;
    state->unk_1D = state->unk_1E = 0;
    state->unk_21 = 0;
    state->count = count;
    state->unk_28 = 1.0f;
    state->unk_2C = 1.0f;
    if (controller >= 0 && controller < 4) {
        state->controller = &D_800CE060[controller];
    } else {
        state->controller = NULL;
    }
    state->unk_14 = 0;
    state->unk_16 = 0;
    state->unk_18 = 0;
    state->unk_1A = 0;
    state->definitions = definitions;
    state->progress = 0.0f;
    WidgetDefinitions_Initialize(definitions, state);
}

void WidgetTree_OpenMessagePanel_fragment4(Fragment4StateView *arg0) {
    func_81804858(arg0->definitions);
}

s32 func_81804A20(Fragment4StateView *arg0) {
    return arg0->unk_1A == 0;
}

s32 WidgetState_AdvanceTransition(Fragment4StateView *state, s32 duration) {
    s32 done = 0;

    state->progress += func_818006B4() / duration;
    switch (state->unk_1A) {
    case 1:
    case 4:
        done = !state->unk_34;
        break;
    case 2:
    case 3:
        done = !state->unk_30;
        break;
    }
    if (done || state->progress >= 1.0f) {
        state->progress = 1.0f;
        return 1;
    }
    return 0;
}

f32 __sinf(f32 arg0, f32 arg1);
f32 func_81804AE8(f32 arg0) {
    if (arg0 <= 0.0f) {
        return 0.0f;
    }
    if (arg0 >= 1.0f) {
        return 1.0f;
    }
    return (__sinf((arg0 * D_81805F98) - D_81805F9C, arg0) * 0.5f) + 0.5f;
}
void func_81804AE8_padding(void) {}

s32 WidgetResources_UseTransitionWeight(void *arg0, void *arg1) {
    if (((Fragment4ResourceView *)arg0)->comparison_key >= 0 &&
        ((Fragment4ResourceView *)arg1)->comparison_key >= 0 &&
        ((Fragment4ResourceView *)arg0)->comparison_key == ((Fragment4ResourceView *)arg1)->comparison_key) {
        return 0;
    }
    if (((Fragment4ResourceView *)arg0)->comparison_key == -2 ||
        ((Fragment4ResourceView *)arg1)->comparison_key == -2) {
        return 0;
    }
    return 1;
}

extern void Audio_PlayCue(s32);
extern Fragment4TransitionFlags D_81805C50;
void WidgetState_RefreshTransitionStatus(void *arg0) {
    s16 screen[4];
    s32 changed = 0;
    s32 weighted = 0;
    f32 saved_weight;
    Fragment4StateView *state = arg0;
    Fragment4TransitionFlags flags;
    s16 start_rect[4];
    s16 end_rect[4];
    Fragment4DefinitionView **list;
    Fragment4ResourceView *resource;
    void *previous;
    s32 end_area;
    s32 start_area;
    s32 end_contained;
    s32 start_contained;

    saved_weight = state->unk_2C;
    list = state->definitions;
    flags = D_81805C50;
    func_81801A28((u8 *)screen, (u8 *)D_81805930, (u8 *)&D_81805F90);
    while (*list != NULL) {
        resource = (Fragment4ResourceView *)func_818054D0(*list, state->unk_1F);
        state->unk_2C = 0.0f;
        resource->bounds(*list, state, start_rect);
        state->unk_2C = 1.0f;
        resource->bounds(*list, state, end_rect);
        state->unk_2C = saved_weight;
        end_contained = func_81801BC0((u8 *)screen, (u8 *)end_rect);
        start_contained = func_81801BC0((u8 *)screen, (u8 *)start_rect);
        end_area = end_rect[3] * end_rect[2];
        start_area = start_rect[3] * start_rect[2];
        if (!changed) {
            changed = !func_81801E70((u8 *)start_rect, (u8 *)end_rect) && (end_area > 0 || start_area > 0);
        }
        if (!weighted) {
            previous = func_818054D0(*list, state->unk_1D);
            resource = (Fragment4ResourceView *)func_818054D0(*list, state->unk_1C);
            weighted = WidgetResources_UseTransitionWeight(previous, resource);
        }
        if (end_contained && end_area > 0 && func_81801C30((u8 *)start_rect, (u8 *)screen)) {
            if (start_rect[0] + start_rect[2] < screen[0]) {
                flags.enter_left = 1;
            } else if (screen[0] + screen[2] < start_rect[0]) {
                flags.enter_right = 1;
            } else {
                flags.enter_other = 1;
            }
        }
        if (start_contained && start_area > 0 && func_81801C30((u8 *)end_rect, (u8 *)screen)) {
            if (end_rect[0] + end_rect[2] < screen[0]) {
                flags.leave_left = 1;
            } else if (screen[0] + screen[2] < end_rect[0]) {
                flags.leave_right = 1;
            } else {
                flags.leave_other = 1;
            }
        }
        if (end_contained && start_contained && (start_area > 0 || end_area > 0)) {
            if ((f32)start_area * 1.2f < (f32)end_area) {
                flags.grow = 1;
            } else if ((f32)end_area * 1.2f < (f32)start_area) {
                flags.shrink = 1;
            }
        }
        list++;
    }
    if (flags.enter_left != 0) {
        Audio_PlayCue(165);
    }
    if (flags.enter_right != 0) {
        Audio_PlayCue(166);
    }
    if (flags.enter_other != 0) {
        Audio_PlayCue(169);
    }
    if (flags.leave_left != 0) {
        Audio_PlayCue(167);
    }
    if (flags.leave_right != 0) {
        Audio_PlayCue(168);
    }
    if (flags.leave_other != 0) {
        Audio_PlayCue(170);
    }
    if (flags.grow != 0) {
        Audio_PlayCue(172);
    }
    if (flags.shrink != 0) {
        Audio_PlayCue(171);
    }
    state->unk_2C = saved_weight;
    state->unk_34 = weighted;
    state->unk_30 = changed;
}

extern void func_81600954(void *);
extern void func_81600A34(void *, void *, s32, s32, s32, s32, s32);
void WidgetState_Update(Fragment4StateView *state) {
    s32 done = 0;
    s32 result;
    void *context;
    Fragment4DefinitionView **list;
    s16 rect[4];
    Fragment4DefinitionView **activation_list;
    Fragment4ResourceView *resource;
    Fragment4ResourceView *activation;
    s32 next;
    u8 previous_variant;

    state->unk_0C[0] = state->controller->stickX;
    state->unk_0C[1] = state->controller->stickY;
    state->unk_14 = state->controller->buttonsPressed;
    state->unk_16 = state->controller->buttonsRepeat;
    state->unk_18 = state->controller->buttonsHeld;
    switch (state->unk_1A) {
    case 0:
        if (state->unk_1C != state->unk_1D) {
            done = 1;
        }
        break;
    case 1:
        done = WidgetState_AdvanceTransition(state, 12);
        break;
    case 2:
        done = WidgetState_AdvanceTransition(state, 16);
        break;
    case 3:
        done = WidgetState_AdvanceTransition(state, 16);
        break;
    case 4:
        done = WidgetState_AdvanceTransition(state, 12);
        break;
    }
    if (done) {
        next = state->unk_1A + 1;
        if (next >= 5) {
            next = 0;
            state->unk_1C = state->unk_1D;
        }
        state->unk_1A = next;
        state->progress = 0.0f;
    }
    switch (state->unk_1A) {
    case 0:
        state->unk_28 = 1.0f;
        state->unk_2C = 0.0f;
        state->unk_1F = state->unk_1C;
        break;
    case 1:
        state->unk_28 = 1.0f - state->progress;
        state->unk_2C = 0;
        state->unk_1F = state->unk_1C;
        break;
    case 2:
        state->unk_28 = 0.0f;
        state->unk_2C = state->progress * 0.5f;
        state->unk_1F = state->unk_1C;
        break;
    case 3:
        state->unk_28 = 0.0f;
        state->unk_2C = state->progress * 0.5f + 0.5f;
        state->unk_1F = state->unk_1D;
        break;
    case 4:
        state->unk_28 = state->progress;
        state->unk_2C = 1.0f;
        state->unk_1F = state->unk_1D;
        break;
    }
    state->unk_2C = func_81804AE8(state->unk_2C);
    context = state->unk_04;
    list = state->definitions;
    if (context != NULL) {
        func_81600954(context);
    }
    while (*list != NULL) {
        result = 0;
        resource = (Fragment4ResourceView *)func_818054D0(*list, state->unk_1F);
        if (resource->update != NULL) {
            result = resource->update(*list, state);
        }
        resource->bounds(*list, state, rect);
        if (context != NULL) {
            func_81600A34(context, *list, result, rect[0], rect[1], rect[2], rect[3]);
        }
        list++;
    }
    previous_variant = state->unk_1D;
    if (state->unk_1E != previous_variant) {
        state->unk_21 = previous_variant;
        state->unk_1D = state->unk_1E;
        activation_list = state->definitions;
        while (*activation_list != NULL) {
            activation = (Fragment4ResourceView *)func_818054D0(*activation_list, state->unk_1E);
            if (activation->activate != NULL) {
                activation->activate(*activation_list, state);
            }
            activation_list++;
        }
        WidgetState_RefreshTransitionStatus(state);
    }
}

extern void Gfx_SetupOrthoProjection(void);
extern void func_81600B30(void *); // PORT: void * where the definition takes a pointer
extern s32 func_81600DA8(void *, void *);
void WidgetDefinitions_Draw(Fragment4StateView *state) {
    Fragment4ResourceView *resource;
    Fragment4DefinitionView **list;
    void *context;
    s16 rect[4];

    list = state->definitions;
    context = state->unk_04;
    func_81801420();
    if (list != NULL) {
        if (context != NULL) {
            func_81600B30(context);
        }
        Gfx_SetupOrthoProjection();
        while (*list != NULL) {
            resource = (Fragment4ResourceView *)func_818054D0(*list, state->unk_1F);
            if (resource->draw != NULL) {
                resource->bounds(*list, state, rect);
                if (func_81801C90((u8 *)rect) != 0) {
                    if (resource->unk_1C == NULL || rect[3] * rect[2] > 0) {
                        if (context == NULL || func_81600DA8(context, *list) != 0) {
                            func_818017A8();
                            resource->draw(*list, state, rect);
                        }
                    }
                }
            }
            list++;
        }
    }
}

void WidgetSelection_ResetFlaggedVariant(void *arg0, void *arg1) {
    Fragment4ResourceView *resource;
    WidgetSelectionScript *script;

    resource = (Fragment4ResourceView *)func_818054D0(arg0, ((Fragment4StateView *)arg1)->unk_1E);
    script = resource->unk_20;
    if (script != NULL && WIDGET_SELECTION_RESET(script->flags) != 0) {
        WidgetSelection_ResetToDefault(resource->unk_20, arg1);
    }
}

void func_81805474(void *arg0, void *arg1, void *arg2) {
    Fragment4StateView *state = arg1;
    Fragment4ResourceView *first;
    Fragment4ResourceView *second;

    first = (Fragment4ResourceView *)func_818054D0(arg0, state->unk_1C);
    second = (Fragment4ResourceView *)func_818054D0(arg0, state->unk_1D);
    func_81801CB8(arg2, (u8 *)&first->rect, (u8 *)&second->rect, state->unk_2C); // PORT: the weight is an f32
}

Fragment4ResourceView *func_818054D0(void *arg0, u8 arg1) {
    WidgetVariant *entry = ((Fragment4DefinitionView *)arg0)->variants;

    if (entry != NULL) {
        while (entry->id >= 0) {
            if (arg1 == entry->id) {
                return entry->resource;
            }
            entry++;
        }
    }
    return &((Fragment4DefinitionView *)arg0)->resources;
}

s32 func_81805524(void *arg0, void *arg1) {
    Fragment4ResourceView *entry;
    s32 result;

    entry = (Fragment4ResourceView *)func_818054D0(arg0, ((Fragment4StateView *)arg1)->unk_1F);
    result = 0;
    if (entry->unk_20 != NULL && entry->comparison_key != -2) {
        func_81804088(entry->unk_20, arg1);
        result = 1;
    }
    if (func_81804A20(arg1) == 0) {
        result = 1;
    }
    return result;
}

s32 func_81805594(void *arg0, void *arg1) { return 1; }

u8 StageContext_GetFadeMode(s32);

s32 func_818055A4(void *arg0, void *arg1) {
    s32 var_a0;

    var_a0 = func_81805524(arg0, arg1) != 0;
    if (var_a0 == 0) {
        var_a0 = StageContext_GetFadeMode(var_a0) != 0;
    }
    return var_a0;
}

f32 func_818055E0(void *arg0, void *arg1) {
    void *first;
    void *second;
    f32 result;

    first = func_818054D0(arg0, ((Fragment4StateView *)arg1)->unk_1C);
    second = func_818054D0(arg0, ((Fragment4StateView *)arg1)->unk_1D);
    if (WidgetResources_UseTransitionWeight(first, second) != 0) {
        result = ((Fragment4StateView *)arg1)->unk_28;
    } else {
        result = 1.0f;
    }
    return result;
}

void func_81805644(void *arg0, void *arg1, void *arg2) {
    WidgetResources_DrawRecords(arg0, arg1, arg2);
    WidgetResources_DrawSelection(arg0, arg1, arg2);
}

void WidgetResources_DrawSelection(void *arg0, void *arg1, void *arg2) {
    Fragment4ResourceView *resource;
    f32 weight;
    u32 mask;
    u8 value;

    resource = (Fragment4ResourceView *)func_818054D0((void *)arg0, ((Fragment4StateView *)arg1)->unk_1F);
    weight = func_818055E0((void *)arg0, (u8 *)arg1);
    if (resource->unk_20 != NULL) {
        func_818042E4(resource->unk_20, (void *)arg2, (void *)arg1, weight, resource->comparison_key != -2 && weight > 0.99f);
        if (resource->unk_20->nodes != NULL && weight > D_81805FD0) {
            mask = WidgetSelection_GetMask(resource->unk_20, (void *)arg1);
            value = *WidgetSelection_GetValuePointer(resource->unk_20, (void *)arg1);
            if (WIDGET_SELECTION_HIDE_MASKED(resource->unk_20->flags) == 0 ||
                (mask & (1U << (value - 1))) == 0) {
                WidgetSelection_DrawMarker(resource->unk_20, (void *)arg2, value, weight, resource->comparison_key != -2 && func_81804A20((u8 *)arg1) != 0);
            }
        }
    }
}

// PORT: WidgetFrame_DrawNineSlice is declared in fragment4.h
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);
extern void Font_SetEnvColor(s32, s32, s32, s32);
// PORT: WidgetText_DrawRecord is declared in fragment4.h
void WidgetResources_DrawRecords(void *arg0, void *arg1, void *arg2) {
    Fragment4ResourceView *resource;
    Fragment4TextRecordView *first;
    WidgetTextureRecord *second;
    f32 weight;

    resource = (Fragment4ResourceView *)func_818054D0((void *)arg0, ((Fragment4StateView *)arg1)->unk_1F);
    first = resource->unk_24;
    second = resource->unk_28;
    weight = func_818055E0((void *)arg0, (u8 *)arg1);
    if (resource->unk_1C != NULL) {
        WidgetFrame_DrawNineSlice(resource->unk_1C, ((s16 *)arg2)[0], ((s16 *)arg2)[1], ((s16 *)arg2)[2], ((s16 *)arg2)[3]);
        func_81801E3C((u8 *)arg2, (u8 *)&resource->unk_1C->clip);
    }
    if (first != NULL) {
        Font_ResetDrawState();
        Font_SetEnvColor(255, 255, 255, (s32)(255.0f * weight));
        while (first->archive >= 0) {
            WidgetText_DrawRecord(first, (u8 *)arg2, weight, 0);
            first++;
        }
        Font_EndDraw();
    }
    if (second != NULL) {
        while (second->archive >= 0) {
            WidgetTexture_DrawRecord(second, (u8 *)arg2, weight, 0);
            second++;
        }
    }
}
