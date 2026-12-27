#include "global.h"
#include "controller.h"
#include "fragment33.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void GeoRender_AdvanceFrameCounter(void);
s32 BgStage_AdvanceFrame(void);
s32 Font_DrawString(u8*, s32, s32, const char*, s32);
// PORT: Texture_Draw is declared in port_types.h
s32 Texture_LoadBlock(u8*);
void BgStage_DrawFrame(void);
void Geo_RenderRootNode(u8*);
void GfxImage_ClearDepthRectangle(Gfx **displayList, s32 x, s32 y, s32 width, s32 height); // PORT: as defined in src/7A50.c
#include "43700.h"
#include "44E70.h"
#include "4C2E0.h"
#include "641E0.h"
#include "65820.h"
#include "78D0.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "fragments/pokedex_support/fragment35.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "269B0.h"
#include "36300.h"
#include "3E40.h"
#include "3280.h"
#include "3A00.h"
#include "40600.h"
#include "47580.h"
#include "4CC20.h"
#include "8470.h"
#include "fragment30_globals.h"



// PORT: arg1 is the model node (was s32); D_884017E4 is C-owned as a pointer (fragment33_port_globals.c)
s32 func_88400020(s32 arg0, void *arg1) {
    if (arg0 == 0) {
        D_884017E4 = arg1;
    }
    return 0;
}

s32 func_88400034(s32 arg0, u8 *arg1) {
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
        *(s16 *)(arg1 + 0) = *(s16 *)(arg1 + 0) + 0x400;
    }
    if ((D_80087200->buttonsHeld & var_a0) != 0) {
        result = 1;
        *(s16 *)(arg1 + 0) = *(s16 *)(arg1 + 0) - 0x400;
    }
    if ((D_80087200->buttonsHeld & var_a1) != 0) {
        result = 1;
        *(s16 *)(arg1 + 2) = *(s16 *)(arg1 + 2) + 0x400;
    }
    if ((D_80087200->buttonsHeld & var_a2) != 0) {
        result = 1;
        *(s16 *)(arg1 + 2) = *(s16 *)(arg1 + 2) - 0x400;
    }
    return result;
}

/* mkdraft:ModelPreview_UpdateAutoRotation_fragment33 begin */

void ModelPreview_UpdateAutoRotation_fragment33(void *state) {
    s16 step;
    s16 increment;
    s16 *rotation = (s16 *)&ZOOM_MODEL((unk_D_884017E0 *)state)->unk_01E;

    if (((unk_D_884017E0 *)state)->rotationStep < 256) {
        ((unk_D_884017E0 *)state)->rotationStep += 16;
    }
    rotation[1] += ((unk_D_884017E0 *)state)->rotationStep;
    increment = ((unk_D_884017E0 *)state)->rotationStep;
    step = (rotation[0] < 0 ? -rotation[0] : rotation[0]) / 12;
    if (step < 8) {
        step = 8;
    }
    if (step < increment) {
        increment = step;
    }
    rotation[0] = Math_StepToS(rotation[0], 0, increment);
}
/* mkdraft:ModelPreview_UpdateAutoRotation_fragment33 end */

// Preview state for fragment 33. Offsets 0x00-0x2F follow the ModelPreviewState layout that
// ModelPreview_Create initializes; func_88401364 performs the same initialization inline.
//@src/43700.c

extern unk_D_884017E0 *D_884017E0;
extern Vec3f357A8 *Vec3f_SetComponentsDuplicate(Vec3f357A8 *arg0, f32 x, f32 y, f32 z); // PORT: as defined in src/36300.c
void func_884001CC(u8 *arg0) {
    f32 scale;
    s16 countdown;
    s32 temp_result;
    s32 result;
    u16 flags;

    flags = *(u16 *)(arg0 + 0);
    result = 0;
    if (flags & 2) {
        temp_result = func_88400034((flags & 1) != 0, (u8 *)&ZOOM_MODEL((unk_D_884017E0 *)arg0)->unk_01E);
        result = temp_result;
        if (temp_result == 0) {
            result = 0;
        }
    }
    if (result != 0) {
        ((unk_D_884017E0 *)arg0)->rotationStep = 0;
        ((unk_D_884017E0 *)arg0)->countdown = D_884017E0->unk_48;
    } else if (*(u16 *)(arg0 + 0) & 4) {
        countdown = ((unk_D_884017E0 *)arg0)->countdown;
        if (countdown > 0) {
            ((unk_D_884017E0 *)arg0)->countdown = countdown - 1;
        } else {
            ModelPreview_UpdateAutoRotation_fragment33(arg0);
        }
    }
    scale = ((unk_D_884017E0 *)arg0)->scale;
    Vec3f_SetComponentsDuplicate((f32 *)&ZOOM_MODEL((unk_D_884017E0 *)arg0)->unk_030, scale, scale, scale);
}

// PORT: GfxRect_DrawTextured is declared in 44E70.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
void func_88400284(s32 arg0) {
    s16 var_s0;
    s16 var_s1;
    s32 var_s3;
    u8 *temp_v0;
    u8 *var_s2;

    temp_v0 = ResourceManager_GetTexture(0x3C, 0);
    var_s2 = Texture_GetData(temp_v0);
    var_s0 = 0;
    var_s1 = 0xD8;
    func_8800528C(arg0);
    var_s3 = 0;
    do {
        Gfx_LoadTextureBlock(var_s2, temp_v0[4], temp_v0[5], 0xA0, 0x18, 1, 0, 2, 2, 0, 0, 0, 0);
        GfxRect_DrawTextured(0, var_s0, 0xA0, 0x18, -0x10, -0x10, 0x400, 0x400, 0);
        GfxRect_DrawTextured(0xA0, var_s0, 0xA0, 0x18, 0x13F0, -0x10, -0x400, 0x400, 0);
        GfxRect_DrawTextured(0, var_s1, 0xA0, 0x18, -0x10, 0x2F0, 0x400, -0x400, 0);
        GfxRect_DrawTextured(0xA0, var_s1, 0xA0, 0x18, 0x13F0, 0x2F0, -0x400, -0x400, 0);
        var_s3 += 1;
        var_s2 += 0xF00;
        var_s0 += 0x18;
        var_s1 -= 0x18;
    } while (var_s3 != 5);
}

// PORT: GfxRect_DrawTextured is declared in 44E70.h

// Draws a frame around (x, y, width, height) from 8x8 texture tiles: the top edge, the left and
// right edges, the two bottom corners and the bottom edge, selecting each tile by its s
// coordinate (0, 256, 512, 768, 224, 736).
void func_8840045C(s16 x, s16 y, s16 width, s16 height) {
    GfxRect_DrawTextured(x + 8, y, width - 16, 8, 224, 0, 0, 0x400, 0);
    GfxRect_DrawTextured(x, y, 8, height - 8, 0, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured(x + width - 8, y, 8, height - 8, 0x100, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured(x, y + height - 8, 8, 8, 0x200, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured(x + width - 8, y + height - 8, 8, 8, 768, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured(x + 8, y + height - 8, width - 16, 8, 736, 0, 0, 0x400, 0);
}

extern s32 func_886000F0(s32);
void Font_ResetDrawState(void);
void Font_EndDraw(void);
void Font_SetActive(s32, s32);
void Font_DrawAlignedText(s32, s32, s32, const char *);
void func_88600170(s32, s32, s8);
void func_88400610(void) {
    s16 x;
    s16 y;
    u32 tick_left = 29;
    u32 tick_right = 31;
    u32 i;
    s32 species;
    s32 name_id;
    func_884001CC((u8 *)D_884017E0);
    BgStage_DrawFrame();
    func_88400284(0);
    gDPPipeSync(D_800D0510++);
    gDPSetTexturePersp(D_800D0510++, G_TP_PERSP);
    GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 320, 240);
    GeoRender_AdvanceFrameCounter();
    Geo_RenderRootNode(D_884017E0->layout);
    if (func_886000F0(D_884017E0->species) == 1) func_88400284(1);
    gSPDisplayList(D_800D0510++, D_80094DE0);
    gDPSetFillColor(D_800D0510++, 0x67FF67FF);
    gDPFillRectangle(D_800D0510++, US_JP(108, 97), 24, 262, 24);
    gDPFillRectangle(D_800D0510++, 30, 51, 30, 216);
    gDPFillRectangle(D_800D0510++, US_JP(108, 97), 22, US_JP(108, 97), 26);
    gDPFillRectangle(D_800D0510++, 262, 22, 262, 26);
    gDPFillRectangle(D_800D0510++, 28, 51, 32, 51);
    gDPFillRectangle(D_800D0510++, 28, 216, 32, 216);
    for (i = 0, x = US_JP(119, 108); i < US_JP(13, 14); i++, x += 11) {
        gDPFillRectangle(D_800D0510++, x, 23, x, 25);
    }
    for (i = 0, y = 62; i < 14; i++, y += 11) {
        gDPFillRectangle(D_800D0510++, tick_left, y, tick_right, y);
    }
    gSPDisplayList(D_800D0510++, D_80094DB8);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0, 0, 0, 170);
    gDPFillRectangle(D_800D0510++, 30, 24, US_JP(101, 90), 44);
    gDPFillRectangle(D_800D0510++, D_884017E0->unk_42, 196, D_884017E0->unk_42 + D_884017E0->unk_44, 216);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 0, 255, 255, 255);
    gDPSetCombineLERP(D_800D0510++, 0, 0, 0, ENVIRONMENT, TEXEL0, 0, ENVIRONMENT, 0, 0, 0, 0, ENVIRONMENT, TEXEL0, 0, ENVIRONMENT, 0);
    Texture_Draw(42, 195, ResourceManager_GetTexture(268, 0), 0, 0);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 0, 255, 0, 255);
    gDPSetCombineLERP(D_800D0510++, TEXEL0, 0, ENVIRONMENT, 0, TEXEL0, 0, ENVIRONMENT, 0, TEXEL0, 0, ENVIRONMENT, 0, TEXEL0, 0, ENVIRONMENT, 0);
    gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
    Texture_Draw(D_884017E0->unk_46, 201, ResourceManager_GetTexture(270, 0), 0, 0);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 255, 255, 150, 255);
    Texture_LoadBlock(ResourceManager_GetTexture(269, 0));
    func_8840045C(28, 22, US_JP(75, 64), 24);
    func_8840045C(D_884017E0->unk_3E, 194, D_884017E0->unk_40, 24);
    if (func_886000F0(D_884017E0->species) >= 2) {
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
        func_88600170(268, 44, D_884017E0->unk_34);
        if (D_884017E0->unk_35 != D_884017E0->unk_34)
            func_88600170(268, 66, D_884017E0->unk_35);
    }
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 220, 255, 230, 255);
    gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    Texture_Draw(268, 22, ResourceManager_GetTexture(270, 1), 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(1, 0);
    species = D_884017E0->species;
    if (species >= 254) name_id = 201; else name_id = species;
    Font_DrawAlignedText(US_JP(65, 60), 29, 1, Species_GetName(name_id));
    Font_DrawString(D_8800687C, D_884017E0->unk_3C, 201, D_884017E0->unk_38, 1);
    Font_EndDraw();
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gDPSetCombineMode(D_800D0510++, G_CC_SHADE, G_CC_SHADE);
    gDPSetRenderMode(D_800D0510++, 0x5F505240, 0);
    gDPFillRectangle(D_800D0510++, US_JP(108, 97), 23, 263, 26);
    gDPFillRectangle(D_800D0510++, US_JP(107, 96), 21, US_JP(110, 99), 28);
    gDPFillRectangle(D_800D0510++, 261, 21, 264, 28);
    gDPFillRectangle(D_800D0510++, 29, 51, 32, 217);
    gDPFillRectangle(D_800D0510++, 27, 50, 34, 53);
    gDPFillRectangle(D_800D0510++, 27, 215, 34, 218);
    gDPFillRectangle(D_800D0510++, 27, 21, US_JP(104, 93), 47);
    gDPFillRectangle(D_800D0510++, D_884017E0->unk_3E - 1, 193, D_884017E0->unk_3E + D_884017E0->unk_40 + 1, 219);
    BgStage_AdvanceFrame();
}
void func_88400F48(void) {
    s32 count;
    s32 i;

    count = (u32) (((f32)Display_GetRefreshRate() * D_884017D0) / 2) & 0xFFFF;
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(count);
    i = 0;
    if (count != 0) {
        do {
            Game_ReadInputs();
            func_88400610();
            i += 1;
        } while (i != count);
    }
}

/* mkdraft:func_8840104C begin */
// PORT: func_80026098 is declared by the port (merge)



// Species preview loop. Button input is ignored while the GB audio channel mask is nonzero
// and for three more frames after it becomes 0; then B (0x4000) queues sound 0x48 and exits,
// A (0x8000) queues the selected species' GB audio sequence, and Start (0x1000) restarts the
// idle rotation. Ids above 253 index the species tables as 201 (Unown), as in func_88401364.
//@src/43700.c


void func_8840104C(void) {
    u8 channels;
    s32 exitRequested;

    exitRequested = 0;
    D_884017E0->flags |= 4;
    D_884017E0->flags |= 2;
    ZOOM_MODEL(D_884017E0)->unk_040.unk_0C = 0x10000;
    do {
        // Nonzero while a GB audio channel is active; input is ignored until the sound ends.
        channels = GbAudio_GetActiveChannelMask(); // PORT: the mask func_80026098 leaves in $v0 (it is void here)
        Game_ReadInputs();
        if (D_884017E0->unk_31 != 0 && channels == 0) {
            D_884017E0->unk_30 = 3;
        }
        D_884017E0->unk_31 = channels;
        if (D_884017E0->unk_30 != 0) {
            D_884017E0->unk_30 = D_884017E0->unk_30 - 1;
        } else if (channels == 0 && (D_80087200->buttonsPressed & 0x4000)) {
            Audio_PlayCue(0x48);
            exitRequested = 1;
        } else if (channels == 0 && (D_80087200->buttonsPressed & 0x8000)) {
            s32 species = D_884017E0->species;
            Audio_PlayGbCry(species > 253 ? 201 : species);
        } else if (D_80087200->buttonsPressed & 0x1000) {
            if (channels == 0) {
                Audio_PlayCue(0x137);
            }
            D_884017E0->countdown = 0;
            D_884017E0->rotationStep = 256;
            ZOOM_MODEL(D_884017E0)->unk_01E = D_800948DC;
        }
        func_88400610();
    } while (exitRequested == 0);
}
/* mkdraft:func_8840104C end */

void func_88401200(void) {
    u16 count;
    s32 i;

    count = (u16)(((f32)Display_GetRefreshRate() * D_884017D4) / 2);
    *(u16 *)((u8 *)D_884017E0 + 0) = *(u16 *)((u8 *)D_884017E0 + 0) & 0xFFFB;
    *(u16 *)((u8 *)D_884017E0 + 0) = *(u16 *)((u8 *)D_884017E0 + 0) & 0xFFFD;
    ZOOM_MODEL(D_884017E0)->unk_040.unk_0C = 0;
    StageFade_StartFromTransparent(count);
    i = 0;
    if (count != 0) {
        do {
            Game_ReadInputs();
            func_88400610();
            i += 1;
        } while (i != count);
    }
    if (D_884017E0->countdown < 0x78) {
        D_884017E0->countdown = D_884017E0->countdown;
    } else {
        D_884017E0->countdown = 0x78;
    }
    func_88600020(D_884017E0);
}

extern void func_8004C4B0(s32);
// PORT: Util_Malloc is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
extern s32 Font_MeasureString(s32 font, s32 flags, const char *text);// PORT: as defined in game/src/47580.c
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void GeoCamera_SetViewport(S1_unk_D_86002F34_00C* arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4); // PORT: as defined in src/38A00.c
extern void GeoCamera_SetPerspective(S1_unk_D_86002F34_00C* arg0, f32 arg1, f32 arg2, f32 arg3); // PORT: as defined in src/38A00.c
// Allocates D_884017E0 for species `arg0`, fills its unk_34..unk_48 fields, and initializes its
// preview fields the way ModelPreview_Create does (320x240 viewport, 30/100/12800 perspective).
// It then selects the species with ModelPreview_SelectSpeciesNoLoad and copies the saved rotation, rotationStep
// and countdown back into the preview with func_88600074.
//@src/43700.c
//@src/fragments/35/fragment35_1CCC20.c
void func_88401364(s32 arg0) {
    S1_MemoryBlock *pool; // PORT: was s32
    unk_D_884017E0 *state;
    s32 temp_v0;
    u8 table_index;
    u16 species;

    func_8004C4B0(40);
    ResourceManager_LoadTextureFile(60);
    ResourceManager_LoadTextureFile(270);
    ResourceManager_LoadTextureFile(269);
    ResourceManager_LoadTextureFile(268);
    ResourceManager_LoadTextureFile(332);
    D_884017E0 = Util_Malloc(sizeof(unk_D_884017E0));
    D_884017E0->species = arg0;
    // Ids above 253 index the species tables as 201 (Unown). func_886000C8 treats ids other
    // than 201 as offsets from 252, the range used for Unown forms.
    //@src/fragments/35/fragment35_1CCC20.c
    species = arg0;
    if (species > 253) {
        species = 201;
    }
    table_index = species;
    D_884017E0->unk_34 = Pokemon_GetType1(table_index);
    D_884017E0->unk_35 = Pokemon_GetType2(table_index);
    D_884017E0->unk_38 = Text_GetString(40, 16);
    temp_v0 = Font_MeasureString(1, 0, D_884017E0->unk_38);
    D_884017E0->unk_3C = 283 - temp_v0;
    D_884017E0->unk_3E = D_884017E0->unk_3C - 23;
    D_884017E0->unk_40 = temp_v0 + 32;
    D_884017E0->unk_42 = D_884017E0->unk_3E + 2;
    D_884017E0->unk_44 = D_884017E0->unk_40 - 4;
    D_884017E0->unk_46 = D_884017E0->unk_3E + 9;
    D_884017E0->unk_48 = (u32)((Display_GetRefreshRate() * 12.0f) / 2);
    state = D_884017E0;
    state->flags = 0x106;
    state->clearColor = 1;
    state->width = 320;
    state->height = 240;
    state->callback = NULL;
    state->countdown = 0;
    state->rotationStep = 0;
    state->scale = 1.0f;
    state->resource = D_80128C64;
    state->layout = NULL;
    state->model = NULL;
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    state->layout = process_geo_layout(pool, &D_88401740);
    state->model = (u8 *)D_884017E4;
    MainPool_FinalizeAllocation(pool);
    GeoCamera_SetViewport(((S1_GraphNode *)state->layout)->unk_0C, 0, 0, state->width, state->height);
    GeoCamera_SetPerspective(((S1_GraphNode *)state->layout)->unk_0C, 30.0f, 100.0f, 12800.0f);
    state->selection.flags = 0;
    state->selection.value = 0;
    state->flags &= ~4;
    state->flags &= ~2;
    state->flags |= 1;
    ModelPreview_SelectSpeciesNoLoad(state, (void *)(intptr_t)D_884017E0->species); // PORT: species is the selection value
    func_88600074(state);
    ZOOM_MODEL(state)->unk_040.unk_0C = 0;
    D_884017E0->unk_30 = 0;
    D_884017E0->unk_31 = 0;
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
extern u8 *Font_Init(s32 flags, s32 side);// PORT: as defined in game/src/47580.c
// PORT: StageContext_Activate is declared in port_types.h
// PORT: Util_Free is declared in port_types.h

extern void func_80047610(void);
extern void func_8004C398(void);
s32 fragment33_main(s32 arg0, s32 arg1) {
    void *sp24; // PORT: a pointer (was 32-bit)

    main_pool_push_state(0x5A4F4F4D);
    Gfx_InitDisplayListBuffers(0x14000, 0);
    sp24 = StageContext_Allocate(0, 1, 3, 1, 2, 1);
    ResourceManager_Init(3);
    D_8800687C = Font_Init(1, 0);
    Font_DisableGlyphClipping();
    func_88401364(arg1);
    StageContext_Activate(sp24);
    func_88400F48();
    func_8840104C();
    func_88401200();
    StageContext_Deactivate();
    Util_Free(D_884017E0);
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x5A4F4F4D);
    return 0;
}
