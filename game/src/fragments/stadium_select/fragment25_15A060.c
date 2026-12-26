#include "global.h"
#include "fragment25.h"
#include "controller.h"
#include "enhancements/enhancements.h" // PORT: the Gym Leader Castle's Cup format

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void Save_CommitTypedRecord(s32, s32);
void Save_SetGbTowerSettings(void*);
s32 Save_FlushDirtyBanks(void);
void Save_SetRoundProgress(void*, s32);
s32 Save_IsRivalUnlocked(s32);
s32 Save_GetGbTowerUnlockTier(void);



/* mkdraft:func_82100020 begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_LoadBlock(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);

// Both color arguments point at RGBA quads. The quad behind `env` becomes the texture
// environment color and the quad behind `prim` the primitive color; func_8260899C passes its
// `prim` quad to gDPSetEnvColor and its `env` quad to gDPSetPrimColor in the same order, so the
// pairing here is not a transcription error.
//@src/fragments/20/fragment20_12C460.c

// Draws the texture fetched by ResourceManager_GetTexture at (x + 8, y + 8) with extent width - 0x10 by
// height - 0x10, horizontally scaled so the texture's width covers that span. The texture's
// first u16 is its width; the vertical step stays 1024.


void func_82100020(s32 x, s32 y, s32 width, s32 height, u8 *prim, u8 *env) {
    u8 *tex;
    f32 step;
    f32 pad; // FAKE: occupies a float spill slot so `scale` is stored at 0x30 instead of 0x34;
             // diff score 8 without it.
    s32 w;
    s32 h;
    f32 scale;

    tex = (u8 *)ResourceManager_GetTexture(44, 0);
    if (tex == NULL) {
        return;
    }
    w = width - 0x10;
    h = height - 0x10;
    scale = (f32)w / (f32)(u32)*(u16 *)tex;
    if (scale > 0.0f && w > 0 && h > 0) {
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, ((Color_RGBA8 *)env)->r, ((Color_RGBA8 *)env)->g, ((Color_RGBA8 *)env)->b,
                       ((Color_RGBA8 *)env)->a);
        gDPSetPrimColor(D_800D0510++, 0, 0, ((Color_RGBA8 *)prim)->r, ((Color_RGBA8 *)prim)->g,
                        ((Color_RGBA8 *)prim)->b, ((Color_RGBA8 *)prim)->a);
        Texture_LoadBlock(tex);
        step = 1024.0f / scale;
        // FAKE: the unsigned 16U keeps IDO from reusing w and h across the call (diff score
        // 1434 without it).
        GfxRect_DrawTextured(x + 8, y + 8, width - 16U, height - 16U, 0, 0,
                             (s32)(((step > 0.0f) ? 0.5f : -0.5f) + step), 1024, 0);
    }
}
/* mkdraft:func_82100020 end */

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_LoadBlock(u8 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);

// Close to func_8260B8CC (fragment20); draws resource 75 instead of 81, returns early when
// ResourceManager_GetTexture finds no resource, and passes the resource to Texture_LoadBlock before drawing.
// The width is divided as it is loaded; the template's separate `tile_width /= 4` loads the
// height through a different register (diff score 5).
void func_82100214(s32 x, s32 y, s32 width, s32 height) {
    void *resource; // PORT: a pointer (was 32-bit)
    s32 tile_width;
    s32 tile_height;

    resource = ResourceManager_GetTexture(75, 0);
    if (resource != 0) {
        tile_width = ((u16 *)resource)[0] / 4;
        tile_height = ((u16 *)resource)[1];
        Texture_LoadBlock((u8 *)resource);
        GfxRect_DrawTextured(x, y, tile_width, tile_height, 0, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x + tile_width, y, width - tile_width * 2, tile_height,
                             tile_width << 5, 0, 0, 1024, 0);
        GfxRect_DrawTextured(x + width - tile_width, y, tile_width, tile_height,
                             tile_width << 5, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x, y + tile_height, tile_width, height - tile_height * 2,
                             (tile_width * 2) << 5, 0, 1024, 0, 0);
        GfxRect_DrawTextured(x, y + height - tile_height, tile_width, tile_height,
                             (tile_width * 2) << 5, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x + tile_width, y + height - tile_height,
                             width - tile_width * 2, tile_height,
                             (tile_width * 3) << 5, 0, 0, 1024, 0);
        GfxRect_DrawTextured(x + width - tile_width, y + height - tile_height,
                             tile_width, tile_height, (tile_width * 3) << 5, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x + width - tile_width, y + tile_height,
                             tile_width, height - tile_height * 2,
                             (tile_width * 3) << 5, 0, 1024, 0, 0);
    }
}

extern void func_82100020(s32, s32, s32, s32, u8 *, u8 *);

// The node's rectangle is passed as the x, y, width and height parameters of func_82100214; func_82100020 receives
// the same rectangle, shaded with `label`'s two colors (D_82103DE0's quad without one).
s32 func_82100514(s32 arg0, UiNode *arg1, UiTextNode *arg2) { // PORT: the nodes are typed (the decomp read s16 x..height at arg1[4..7] and the colors at arg2 + 0x28/0x2C)
    u8 *var_v1;
    u8 *var_v0;

    switch (arg0) {
        case 0: // FAKE: empty case; diff score 360 without it.
            break;
        case 1:
            gSPDisplayList(D_800D0510++, D_80094E78);
            gDPSetCombine(D_800D0510++, 0xFC30FE61, 0x55FEF77B);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            var_v1 = (arg2 != NULL) ? arg2->color : D_82103DE0;
            var_v0 = (arg2 != NULL) ? arg2->color2 : D_82103DE0;
            func_82100020(arg1->x, arg1->y, arg1->width, arg1->height, var_v1, var_v0);
            gSPDisplayList(D_800D0510++, D_80094E38);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            func_82100214(arg1->x, arg1->y, arg1->width, arg1->height);
            break;
    }
    return 0;
}

extern void Save_GetOptions(void *);
extern void Save_GetRoundProgress(void *, s32);
extern void Save_GetGbTowerSettings(void *);
// Loads the options from the save data.
void func_82100658(WhiteCityOptions *arg0) {
    s32 flag;
    Save_GetOptions(&arg0->unk_14[12]); // PORT: typed (was arg0 + 0x20)
    if ((arg0->unk_22 & 1) != 0) flag = 1;
    else flag = 0;
    Save_GetRoundProgress(&arg0->unk_02[6], flag); // arg0 + 8
    Save_GetGbTowerSettings((void *)arg0);
}

extern UiNode *UiTree_FindNode(UiNode *, s32);
// Shows (arg1 != 0) or hides the nodes listed in D_821040A4 (ending with '_END').
void func_821006AC(UiNode *arg0, s32 arg1) { // PORT: arg0 is the root (unused; was s32)
    s32 *p = D_821040A4;
    if (*p != 0x5F454E44) {
        do {
            UiNode *value = UiTree_FindNode(D_82104170.root, *p); // PORT: typed (was *(D_82104170 + 0x14))
            if (value != NULL) {
                if (arg1 != 0) value->status |= 1;
                else value->status &= ~1;
            }
            p++;
        } while (*p != 0x5F454E44);
    }
}

/* mkdraft:func_82100764 begin */
// PORT: Texture_Draw is declared in port_types.h

// Emits the E38 display list, an env colour and a prim colour that share the
// 255*arg0 alpha, runs Texture_Draw on resource 0x12E, then emits the F50
// list.  The two cursor locals alternate because the retail object keeps the
// four post-incremented packet cursors in v1/a2/v1/v1; handing `D_800D0510++`
// straight to each macro colours them v0/v1/v0/v0 (diff score 80).


s32 func_82100764(f32 arg0) {
    u8 alpha;
    Gfx *pkt0;
    Gfx *pkt1;

    if (!D_80094F50 && !D_80094F50) {  } // FAKE: dead guard on an array whose address is never null; diff score 80 without it.
    alpha = 255.0f * arg0;
    pkt0 = D_800D0510++;
    gSPDisplayList(pkt0, D_80094E38);
    pkt1 = D_800D0510++;
    gDPSetEnvColor(pkt1, 0, 255, 255, alpha);
    pkt0 = D_800D0510++;
    gDPSetPrimColor(pkt0, 0, 0, 255, 255, 255, alpha);
    Texture_Draw(0x191, 0x11D, ResourceManager_GetTexture(0x12E, 0), 0, 0);
    pkt1 = D_800D0510++;
    gSPDisplayList(pkt1, D_80094F50);
}
/* mkdraft:func_82100764 end */


s32 func_821008BC(WhiteCityState *state) {
    s32 pad;
    s32 value;
    u8 first;
    u8 second;
    func_82100658(&state->options);
    state->saved = state->options;
    if ((s32)((state->options.unk_22 & 1) != 0) != 0) state->unk_28 = 1;
    else state->unk_28 = 0;
    // PORT: in the castle's Cup format the Rival is there (and beaten) only once the 5th cup is cleared, whatever the
    // save's own castle progress brought (glc_cups.c)
    state->unk_2C = state->options.unk_13 != 0 && Port_GlcCup_CastleBeaten(state->unk_28, 1);
    if (!state->unk_2C && Save_IsRivalUnlocked(state->unk_28)) {
        state->unk_38 = 1;
        state->options.unk_13 = 1;
    }
    state->unk_30 = state->options.unk_12 != 0 && Port_GlcCup_CastleBeaten(state->unk_28, 1);
    state->unk_34 = state->unk_28 || (state->unk_2C && !state->unk_30) || state->unk_38;
    value = Save_GetGbTowerUnlockTier();
    first = value >= 3 ? 2 : value;
    second = value < 3 ? 0 : value - 2;
    if (state->options.unk_00 < first) {
        state->options.unk_00 = first;
        switch (state->options.unk_00) {
        case 1: state->unk_3C = 1; break;
        case 2: state->unk_3C = 2; break;
        }
    }
    if (state->options.unk_01 < second) state->options.unk_01 = second;
}

// Writes the options back to the save data when they changed.
void func_82100A40(WhiteCityState *arg0) {
    if (_bcmp(&arg0->options, &arg0->saved, sizeof(WhiteCityOptions)) != 0) {
        s32 flag = arg0->unk_28 ? 1 : 0;

        Save_SetRoundProgress(&arg0->options.unk_02[6], flag); // options + 8
        Save_SetGbTowerSettings((void *)&arg0->options);
        Save_CommitTypedRecord(20, 0);
        Save_FlushDirtyBanks();
        arg0->saved = arg0->options;
    }
}

// UiNode callbacks (UiNodeCallback). PORT: the nodes are typed: the decomp's raw offsets were N64 ones.
s32 func_82100AEC(s32 a, UiNode *p) {
    if (a == 1 && p->type == UI_NODE_TEXT) {
        ((UiTextNode *)p)->archive = 0x1c;
        ((UiTextNode *)p)->entry = D_82104170.menu->current->record->infoEntry;
    }
    return 0;
}

s32 func_82100B2C(s32 a, UiNode *p) {
    if (a == 1 && p->type == UI_NODE_TEXT) {
        ((UiTextNode *)p)->archive = 0x1c;
        ((UiTextNode *)p)->entry = D_82104170.menu->current->record->nameEntry;
    }
    return 0;
}

// PORT: Text_GetString is declared in port_types.h
extern s32 Font_MeasureTextExtent(s32 font, s32 flags, const char *format, ...);// PORT: as defined in game/src/47580.c
// The name window: fits its width to the name (userData holds the window's margin, set by func_82101094).
s32 func_82100B6C(s32 arg0, UiNode *arg1) {
    if (arg0 == 1) {
        if (arg1->type == UI_NODE_TEXT) {
            const char *value = Text_GetString(0x1C, D_82104170.menu->current->record->nameEntry);
            arg1->width = (s32)(intptr_t)arg1->userData +
                          Font_MeasureTextExtent(((UiTextNode *)arg1)->font, 0, value, arg1) + 0x1A;
        }
        return func_82100514(arg0, arg1, D_82104170.menu->current->label);
    }
    return 0;
}

s32 func_82100C14(s32 arg0, UiNode *arg1) {
    s32 result;
    if (arg0 == 1) result = func_82100514(arg0, arg1, D_82104170.info);
    else result = 0;
    return result;
}

// Moves the cursor (arg1 != 0) and steers the sparkles towards the current button.
void func_82100C50(WhiteCityState *arg0, s32 arg1) {
    s32 padding;
    f32 sp28;
    f32 sp24;
    if (arg1 != 0) func_821019AC(arg0->menu, D_80087200);
    sp24 = func_82101AB4(arg0->menu->current);
    sp28 = func_82101AFC(arg0->menu->current);
    func_82102190(arg0->sparkles, sp24, sp28, arg0->zoom * func_82101B44(arg0->menu->current));
}

s32 func_82100CD8(WhiteCityState *arg0) {
    if (arg0->phase == 0) {
        return 0;
    }
    if (arg0->unk_38 != 0) {
        return 0;
    }
    if (arg0->unk_3C != 0) {
        return 0;
    }
    return 1;
}

extern void Audio_PlayCue(s32);
void func_82100D20(WhiteCityState *arg0) {
    arg0->unk_3D += 1;
    if (arg0->unk_3D == 0x50) {
        arg0->unk_2C = 1;
        func_82101420(arg0);
        func_82101094(arg0, 6, 1);
        Audio_PlayCue(0x2E);
    }
    if (arg0->unk_3D >= 0xA1) {
        arg0->unk_3D = 0;
        arg0->unk_38 = 0;
        func_82100A40(arg0);
    }
}

/* mkdraft:func_82100D9C begin */
extern u8 StageContext_GetFadeMode();
extern s32 StageContext_SetClearColor(s32);
extern s32 StageFade_StartFromTransparent(s32);
extern s32 Audio_FadeOutMusic(s32);
extern s32 Audio_FadeOutAll(s32);
extern s32 Game_ReadInputs();


s32 func_82100D9C(WhiteCityState *arg0) {
    s32 sp24;
    f32 var_fv0;
    s32 temp_v0_2;
    s32 temp_v0;

    sp24 = arg0->phase;
    Game_ReadInputs();
    switch (sp24) {                                 /* irregular */
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            sp24 = 1;
        }
        break;
    case 1:
        func_82100C50(arg0, 1);
        if (func_82100CD8(arg0) != 0) {
            temp_v0 = D_80087200->buttonsPressed;
            if (temp_v0 & 0x8000) {
                sp24 = 2;
                Audio_PlayCue(0x3D);
                arg0->result = arg0->menu->current->record->result;
                if (arg0->result != 8) {
                    Audio_FadeOutMusic(0x10);
                }
                StageContext_SetClearColor(0xFFFF);
                StageFade_StartFromTransparent(8);
            } else if (temp_v0 & 0x4000) {
                sp24 = 2;
                Audio_PlayCue(3);
                arg0->result = 0;
                StageContext_SetClearColor(0xFFFF);
                StageFade_StartFromTransparent(8);
            }
        }
        break;
    case 2:
        func_82100C50(arg0, 0);
        if (arg0->result != 0) {
            var_fv0 = D_821040BC;
        } else {
            var_fv0 = D_821040C0;
        }
        arg0->zoom = (f32) (arg0->zoom * var_fv0);
        if (StageContext_GetFadeMode() == 1) {
            sp24 = 3;
            temp_v0_2 = arg0->result;
            if ((temp_v0_2 != 8) && (temp_v0_2 != 0)) {
                Audio_FadeOutAll(8);
            }
        }
        break;
    }
    if (func_82100CD8(arg0) != 0) {
        func_821006AC(arg0->root, 1);
    } else {
        if (arg0->unk_38 != 0) {
            func_82100D20(arg0);
        }
        func_821006AC(arg0->root, 0);
    }
    arg0->phase = sp24;
    return sp24;
}
/* mkdraft:func_82100D9C end */

/* mkdraft:func_82100F68 begin */
// PORT: Gfx_DrawScreenBackground is declared in 44E70.h (u8 *)
extern void Gfx_DrawScreenBackground(u8 *arg0);
extern void UiTree_Draw(UiNode *arg0); // PORT: as defined in game/src/4F800.c
extern void BgStage_DrawFrame(void);
extern void func_81801420(void);
extern s32 func_82100764(f32);
extern void func_821023F4(WhiteCitySparkles *); // PORT: typed (was s32)
extern void func_82101A30(WhiteCityMenu *);
extern void BgStage_AdvanceFrame(void);


void func_82100F68(WhiteCityState *arg0) {
    u8 temp_v0;

    BgStage_DrawFrame();
    Gfx_DrawScreenBackground(arg0->background);
    func_82101A30(arg0->menu);
    UiTree_Draw(arg0->root);
    func_81801420();
    if (arg0->unk_38 != 0) {
        temp_v0 = arg0->unk_3D;
        if (temp_v0 >= 0x51) {
            func_82100764((f32) (0xA0 - temp_v0) / 80.0f);
        } else {
            func_82100764((u32) temp_v0 / 80.0f);
        }
    }
    if (func_82100CD8(arg0) != 0) {
        func_821023F4(arg0->sparkles);
    }
    BgStage_AdvanceFrame();
}
/* mkdraft:func_82100F68 end */

void func_82101040(WhiteCityState *arg0) {
    if (arg0->phase != 3) {
        do {
            func_82100D9C(arg0);
            func_82100F68(arg0);
        } while (arg0->phase != 3);
    }
}

/* mkdraft:func_82101094 begin */
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: ResourceManager_Init is declared in port_types.h
// PORT: ResourceManager_LoadImage is declared in port_types.h
extern void *UiScript_Load(s32);
extern void UiScript_LoadResources(void *, s32 *);
extern s32 ResourceManager_LoadTextureFile(s32);
extern s32 func_8004C4B0(s32);
extern void Font_ClearItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Font_SetItemGroupAsset(s32 index, void *asset, void *callback, s32 arg3); // PORT: pointers (47580.h)
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: UiScript_Build is declared in 4EE50.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void func_82101D88(WhiteCitySparkles *, f32, f32, f32);

// Builds the map's screen: loads the archives, runs the layout (archive 6 entry 0x12, or 0x98 once unk_34 is set),
// picks the button list from D_82103D70 and hooks the callbacks to the named nodes. arg1 is the result whose button
// starts selected; arg2 places the sparkles on it.
void func_82101094(WhiteCityState *arg0, s32 arg1, s32 arg2) {
    void *state;
    WhiteCityButtonRecord *entry;
    UiNode *obj;
    UiNode *name;
    UiNode *n_wi;
    // FAKE: never assigned. IDO 7.1 gives every declared local a stack home, top-down from
    // -4 of the frame; the retail frame (0x58) with the state/entry spills at 0x50/0x54 and
    // the float temps at 0x28/0x2C needs eight declared locals. Without these three the same
    // body scores 114 in matching_notes/try_candidate.py.
    s32 padding0;
    s32 padding1;
    s32 padding2;

    main_pool_push_state(0x50535253);
    ResourceManager_Init(0x107);
    arg0->result = 0;
    arg0->zoom = 1.0f;
    arg0->background = ResourceManager_LoadImage(arg0->unk_34 != 0 ? 0x15 : 2);
    arg0->layout = UiScript_Load(arg0->unk_34 != 0 ? 0x98 : 0x12);
    UiScript_LoadResources(arg0->layout, 0);
    ResourceManager_LoadTextureFile(0x126);
    ResourceManager_LoadTextureFile(0x128);
    ResourceManager_LoadTextureFile(0x127);
    ResourceManager_LoadTextureFile(0x12C);
    ResourceManager_LoadTextureFile(0x12D);
    ResourceManager_LoadTextureFile(0x46);
    ResourceManager_LoadTextureFile(0x02);
    ResourceManager_LoadTextureFile(0x12F);
    ResourceManager_LoadTextureFile(0x130);
    ResourceManager_LoadTextureFile(0x2C);
    ResourceManager_LoadTextureFile(0x4B);
    ResourceManager_LoadTextureFile(0x11C);
    ResourceManager_LoadTextureFile(0x12E);
    ResourceManager_LoadTextureFile(0x130);
    func_8004C4B0(0x1C);
    Font_ClearItemGroups(D_82104210, 1);
    Font_SetItemGroups(D_82104210, 1);
    Font_SetItemGroupAsset(0, ResourceManager_GetTexture(0x11C, 0), 0, 0);
    state = MainPool_AllocState(main_pool_get_available(), 0);
    // PORT: D_82103D70 is a table of host pointers (the decomp indexed its 32-bit words by byte offset)
    entry = D_82103D70[arg0->unk_34 * 2 + arg0->unk_2C + arg0->unk_28 * 4];
    if (arg0->unk_34 == 0) {
        switch (arg0->options.unk_00) {
            case 1:
                entry[1].imageArchive = 0x126;
                entry[1].imageEntry = 0;
                entry[1].nameEntry = 0x16;
                break;
            case 2:
                entry[1].imageArchive = 0x128;
                entry[1].imageEntry = 0;
                entry[1].nameEntry = 0x17;
                break;
        }
    }
    arg0->root = UiScript_Build(state, arg0->layout);
    arg0->menu = func_82101728(state, arg1, entry, arg0->root, 0);
    obj = UiTree_FindNode(arg0->root, 0x736C6966); // 'slif'
    if (obj != NULL) {
        obj->callback = func_82100AEC; // PORT: typed (the N64 callback sat at 0x1C)
    }
    arg0->info = (UiTextNode *)UiTree_FindNode(arg0->root, 0x77695F63); // 'wi_c'
    name = UiTree_FindNode(arg0->root, 0x6E616D65); // 'name'
    if (name != NULL) {
        name->callback = func_82100B2C;
        name->userData = NULL;
        n_wi = UiTree_FindNode(arg0->root, 0x6E5F7769); // 'n_wi'
        if (n_wi != NULL) {
            n_wi->userData = (void *)(intptr_t)(n_wi->x - name->x); // the window's margin left of the name
        }
    }
    n_wi = UiTree_FindNode(arg0->root, 0x6E5F7769);
    if (n_wi != NULL) {
        n_wi->callback = func_82100B6C;
    }
    n_wi = UiTree_FindNode(arg0->root, 0x735F7769); // 's_wi'
    if (n_wi != NULL) {
        n_wi->callback = func_82100C14;
    }
    UiTree_FindNode(arg0->root, 0x5249564C); // 'RIVL'
    if (arg0->unk_34 == 0) {
        switch (arg0->options.unk_00) {
            case 1:
            case 2:
                obj = UiTree_FindNode(arg0->root, 0x47425F42); // 'GB_B'
                if (obj != NULL) {
                    obj->x = 0x13D;
                    obj->y = 0xEF;
                }
                break;
        }
    }
    MainPool_FinalizeAllocation(state);
    if (arg2 != 0) {
        func_82101D88(arg0->sparkles, func_82101AB4(arg0->menu->current), func_82101AFC(arg0->menu->current),
                      func_82101B44(arg0->menu->current));
    }
}
/* mkdraft:func_82101094 end */

extern void func_8004C398();
// PORT: main_pool_pop_state is declared in main_pool.h

void func_82101420(WhiteCityState *arg0) {
    func_8004C398();
    main_pool_pop_state(0x50535253);
}

/* mkdraft:func_8210144C begin */
extern u8 D_446E30[];
extern u8 D_447D00[];
extern u8 fragment67_ROM_START[];
extern u8 fragment68_ROM_START[];
extern u8 D_1000000[];
extern u8 *Asset_LoadToSegment(s32 id, u8 *rom_start, u8 *rom_end, s32 arg3);
// PORT: Fragment_LoadAndCall is declared in port_types.h
extern void Gfx_InitDisplayListBuffers(s32 arg0, s32 arg1);
extern s32 StageFade_StartFromOpaque(s32 duration);
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: StageContext_Activate is declared in port_types.h
extern void StageLoader_RunFrames(s32 frames);
extern u8 *Font_Init(s32 flags, s32 side);
extern s32 Save_EnsureBankLoaded(s32 arg0);
extern void GbPak_DisablePullShutdown(u8 arg0);
// PORT: main_pool_push_state is declared in main_pool.h
extern WhiteCitySparkles *func_82101E70(void *arg0, WhiteCitySparkles *arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9); // PORT: as defined in fragment25_15BBC0.c

// Clears the stage state and, when a stage fragment is pending (unk_3C is 1 or 2), loads and
// runs fragment 67's code. Then creates the stage object, loads the shared archives, sets up the
// display lists and buffer allocations, and fades in over 8 frames before the first update.


void func_8210144C(WhiteCityState *arg0, s32 arg1) {
    s32 var_s0;
    u8 *temp_v0;
    u8 temp_v1;

    _bzero(arg0, sizeof(WhiteCityState)); // PORT: the host size (was 0xA0)
    arg0->phase = 0;
    Save_EnsureBankLoaded(3);
    func_821008BC(arg0);
    temp_v1 = arg0->unk_3C;
    if ((temp_v1 == 1) || (temp_v1 == 2)) {
        main_pool_push_state(0x504C4742);
        Fragment_LoadAndCall(((u32) ((s32) &D_82900000 & 0x0FF00000) >> 0x14) - 0x10, fragment67_ROM_START,
                             fragment68_ROM_START, 4U, arg0->unk_3C - 1);
        main_pool_pop_state(0x504C4742);
        func_82100A40(arg0);
        arg0->unk_3C = 0U;
    }
    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->sparkles = func_82101E70(temp_v0, NULL, D_82103D98, D_82103D94, D_82103DA0, D_82103D9C,
                                   D_82103DA4, 100.0f, 100.0f, 100.0f);
    MainPool_FinalizeAllocation((struct S1_MemoryBlock *) temp_v0);
    var_s0 = 0;
    do {
        GbPak_DisablePullShutdown((u8) var_s0);
        var_s0 += 1;
    } while (var_s0 != 4);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    Gfx_InitDisplayListBuffers(0x10000, 0);
    Font_Init(8, 0);
    StageContext_Activate(StageContext_Allocate(1, 0, 2, 0, 2, 1));
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(8);
    func_82101094(arg0, arg1, 1);
    if (arg0->unk_38 != 0) {
        Audio_PlayCue(0x2D);
    }
}
/* mkdraft:func_8210144C end */

extern void StageContext_Deactivate(void);
extern void func_80047610(void);
extern void Gfx_FreeDisplayListBuffers(void);
void func_82101648(WhiteCityState *arg0) {
    func_82101420(arg0);
    StageContext_Deactivate();
    func_80047610();
    Gfx_FreeDisplayListBuffers();
    func_82100A40(&D_82104170);
}

WhiteCityState D_82104170; // PORT: C-owned with its host layout (was lifted as 0xA0 bytes)

// PORT: main_pool_push_state is declared in main_pool.h
extern u8 *D_82103DC8[3];
extern u8 *D_82103DD4[3];
s32 fragment25_main(s32 arg0, s32 arg1) {
    s32 i;

    // PORT: the N64 loader restores a fragment's .data on every load. The sparkle textures are cached in these
    // arrays (func_82102444) and point into the fragment's pool, which is released when it ends, so a second visit
    // drew from freed memory.
    for (i = 0; i < 3; i++) {
        D_82103DC8[i] = NULL;
        D_82103DD4[i] = NULL;
    }
    main_pool_push_state(0x50534C44);
    func_8210144C(&D_82104170, arg0);
    func_82101040(&D_82104170);
    func_82101648(&D_82104170);
    main_pool_pop_state(0x50534C44);
    return D_82104170.result; // D_82104174
}

// Counts the records of a button list.
s32 func_821016F0(WhiteCityButtonRecord *arg0) {
    WhiteCityButtonRecord *p = arg0;
    while (p->imageId != 0) {
        p++;
    }
    return p - arg0;
}

// PORT: MainPool_AllocAligned is declared in main_pool.h

// Builds the menu of the buttons in `arg2` (whose nodes are in the tree `arg3`): each button gets its image and label
// nodes and the buttons its four neighbor ids name. A record whose id is arg4 is left out. The button whose result
// is arg1 starts selected (the first one when arg1 is 0).
// PORT: rewritten on the host structs. The decomp walked 0x20-byte N64 entries by byte offsets and stored the
// record and neighbor pointers as 32-bit sums.
WhiteCityMenu *func_82101728(void *arg0, s32 arg1, WhiteCityButtonRecord *arg2, UiNode *arg3, s32 arg4) {
    WhiteCityButton *table;
    WhiteCityMenu *result;
    UiNode *found;
    s32 count;
    s32 i;
    s32 j;
    s32 k;

    count = func_821016F0(arg2);
    table = MainPool_AllocAligned(arg0, count * sizeof(WhiteCityButton), 4);
    // The N64 cleared count << 7 bytes, four times the allocation (into the pool's free space after it).
    _bzero(table, count * sizeof(WhiteCityButton));
    for (i = 0; i < count; i++) {
        WhiteCityButton *p = &table[i];
        WhiteCityButtonRecord *node = &arg2[i];

        if (arg4 == node->imageId) {
            found = NULL;
        } else {
            found = UiTree_FindNode(arg3, node->imageId);
        }
        if (found != NULL && found->type == UI_NODE_IMAGE) {
            p->image = (UiImageNode *)found;
            p->layoutImageEntry = p->image->entry;
            p->record = node;
            p->image->renderMode = 0x11;
        } else {
            p->image = NULL;
        }
        found = UiTree_FindNode(arg3, node->labelId);
        if (found != NULL && found->type == UI_NODE_TEXT) {
            p->label = (UiTextNode *)found;
        } else {
            p->label = NULL;
        }
    }
    for (i = 0; i < count; i++) {
        for (j = 0; j != 4; j++) {
            table[i].neighbors[j] = NULL;
            if (table[i].image != NULL) {
                for (k = 0; k != count; k++) {
                    if (arg4 != arg2[k].imageId && arg2[i].neighborIds[j] == arg2[k].imageId &&
                        table[k].image != NULL) {
                        table[i].neighbors[j] = &table[k];
                        break;
                    }
                }
            }
        }
    }
    result = MainPool_AllocAligned(arg0, sizeof(WhiteCityMenu), 4);
    result->buttons = table;
    result->count = count;
    result->current = table;
    if (arg1 != 0) {
        for (i = 0; i < count; i++) {
            WhiteCityButtonRecord *record = table[i].record;
            if (record == NULL) {
                continue;
            }
            if (arg4 != record->imageId && arg1 == record->result) {
                result->current = &table[i];
                break;
            }
        }
    }
    return result;
}

extern void Audio_PlayCue(s32);
// Moves the cursor to the neighbor of the first of D_82104104's buttons pressed.
WhiteCityButton *func_821019AC(WhiteCityMenu *arg0, ControllerState *arg1) {
    WhiteCityButton *result;
    WhiteCityButton *next;
    u16 buttons;
    s32 index;

    result = arg0->current;
    buttons = arg1->buttonsPressed;
    for (index = 0; index < 4; index++) {
        next = result->neighbors[index];
        if (next != NULL && (D_82104104[index] & buttons) != 0) {
            arg0->current = next;
            Audio_PlayCue(0x3C);
            result = arg0->current;
            break;
        }
    }
    return result;
}

// Shows each button's image with its map image (the record's), every frame.
void func_82101A30(WhiteCityMenu *arg0) {
    s32 i;

    for (i = 0; i < arg0->count; i++) {
        WhiteCityButton *button = &arg0->buttons[i];
        if (button->image != NULL) {
            button->image->node.status |= UI_NODE_STATUS_VISIBLE;
            button->image->archive = button->record->imageArchive;
            button->image->entry = button->record->imageEntry;
        }
    }
}

// The point on the button's image that the sparkles circle, and their radius.
f32 func_82101AB4(WhiteCityButton *arg0) {
    return ((f32)arg0->image->node.width * (arg0->record->targetX + 1.0f) * 0.5f) + (f32)arg0->image->node.x;
}

f32 func_82101AFC(WhiteCityButton *arg0) {
    return (f32)arg0->image->node.y + ((f32)arg0->image->node.height * (arg0->record->targetY + 1.0f) * 0.5f);
}

f32 func_82101B44(WhiteCityButton *arg0) {
    return sqrtf((f32)arg0->image->node.width * (f32)arg0->image->node.height) * 0.5f;
}
