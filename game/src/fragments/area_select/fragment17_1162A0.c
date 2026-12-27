#include "global.h"
#include "fragment17.h"
#include "port_endian.h" // PORT
#include "229E0.h" // PORT: S1_GraphNode
#include "enhancements/enhancements.h" // PORT
#include "mod_cups.h" // PORT
#include "language_rom.h" // PORT: Port_GameTextString

// PORT: for the Custom Cups text
extern void UiImageNode_DrawUnscaled(UiImageNode *node, s32 x, s32 y);
extern void Font_ResetDrawState(void);
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_SetPrimColor(s32, s32, s32, s32);
extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...);
extern void Font_EnableTwoCycleTexturing(void);
extern void Font_DisableTwoCycleTexturing(void);
extern void Font_EndDraw(void);
extern void* sSceneContext; // PORT: declaration kept from the port branch (merge)


// Legacy sBackdropFadeStateAlias..D_8220EC4A views address this same loader-cleared state.
static AreaSelectFadeRenderState sBackdropFadeState;
// PORT: C-owned so it holds a host pointer (lifted, it was an s32): the geo layout root
void *sSceneRootGeoNode;
GfxImage *gFragment17PanelImages[3]; // PORT: see fragment17.h
// The constructor enumerates 100 rectangle names for each clipping buffer.

// AreaSelect_InitCursor initializes enabled in six consecutive 28-byte records.
// PORT: sAreaCursorEntries is a view of the loaded image (fragment17.h)
// PORT: the transition record type (a second, shorter copy of it was here) is F17TransitionRecord in fragment17.h
// PORT: extern s16 sCursorPosX, sCursorPosY; (now fields of sCursorState, fragment17.h)
extern void Audio_PlayCue(s32);
// PORT: Vec3f_SetComponentsDuplicate is declared in 229E0.h
extern void UiTree_Draw(u8 *arg0);// PORT: as defined in game/src/4F800.c
/* mkdraft:AreaSelect_InitFadeState begin */
// PORT: ResourceManager_LoadImage is declared in port_types.h
extern u8 StageContext_GetFadeMode(void);

/* Clears the 0x650-byte sBackdropFadeState, loads backdrop image 7, and starts a 5-frame cross-fade (alpha 255 -> 0) when arriving from Game Pak Check (fadeMode == 0). */
void AreaSelect_InitFadeState(void) {
    s16 *alpha = &sBackdropFadeState.alpha;
    s16 *timer = &sBackdropFadeState.timer;
    _bzero((u8 *)&sBackdropFadeState, sizeof(sBackdropFadeState)); // PORT: was sBackdropFadeStateAlias (lifted, an s32 resource word)
    sBackdropFadeState.resource = ResourceManager_LoadImage(7);
    sBackdropFadeState.countdown = -1;
    if (StageContext_GetFadeMode() == 0) {
        *alpha = 255;
        *timer = 5;
    } else {
        *alpha = 0;
        *timer = 0;
    }
}
/* mkdraft:AreaSelect_InitFadeState end */

// Counts sBackdropFadeTimer down by one per call and sets sBackdropFadeAlpha, the env color alpha drawn by
// AreaSelect_DrawBackdropFadeOverlay, to timer * 0xFF / 5. Returns that alpha; AreaSelect_UpdateFadeIn waits for 0.
/* Decrements the cross-fade timer and computes alpha = (timer * 255) / 5, returning the updated alpha. */
s32 AreaSelect_StepBackdropFade(void) {
    s16 alpha;
    s16 *timer = &sBackdropFadeState.timer; // PORT: was sBackdropFadeTimer

    if (*timer > 0) {
        (*timer)--;
        alpha = (*timer * 0xFF) / 5;
    } else {
        alpha = 0;
    }
    sBackdropFadeState.alpha = alpha; // PORT: was sBackdropFadeAlpha
    return alpha;
}

extern Gfx *D_800D0510;
void Gfx_DrawTiledBackground(u8 *image); /* While cross-fade alpha > 0, draws the darker previous backdrop (image 6) over the scene with env color #FFFFFF and alpha. */
// PORT: as defined in game/src/44E70.c
void AreaSelect_DrawBackdropFadeOverlay(void) {
    s16 *count_ptr = &sBackdropFadeState.alpha; // PORT: was sBackdropFadeAlpha
    if (*count_ptr > 0) {
        gSPDisplayList(D_800D0510++, sFadeOverlayGfx);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, *count_ptr);
        Gfx_DrawTiledBackground(((AreaSelectContext *)sSceneContext)->backdrop); // PORT: was ((s32 *)sSceneContext)[1] (truncated)
    }
}

/* mkdraft:AreaSelect_DrawBackdrop begin */
extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
extern void Gfx_DrawScreenBackground(u8 *arg0);
extern void func_81600F0C(void *, s32, s32, s32, s32);

/* Draws the full backdrop when countdown != 0; otherwise redraws only the scissor-clipped dirty rects in sBackdropFadeState.buffers[active_buffer] ('WP00..99' or 'CH00..99'). */
void AreaSelect_DrawBackdrop(void) {
    // PORT: reads sBackdropFadeState by fields (was sBackdropFadeStateAlias + N64 offsets, the resource word truncated)
    AreaSelectFadeRenderState *fade = &sBackdropFadeState;
    AreaSelectClipBuffer *buffer = &fade->buffers[fade->active_buffer];
    s32 i;

    if (fade->countdown != 0) {
        Gfx_DrawScreenBackground(fade->resource);
    } else {
        for (i = 0; i < buffer->count; i++) {
            AreaSelectClipRect *rect = &buffer->rectangles[i];
            Gfx_SetScissorRect(&D_800D0510, rect->x, rect->y, rect->width, rect->height);
            func_81600F0C(fade->resource, rect->x, rect->y, rect->width, rect->height);
        }
        Gfx_SetScissorRect(&D_800D0510, 0, 0, 640, 480);
    }
    if (fade->countdown > 0) {
        fade->countdown--;
    }
}
/* mkdraft:AreaSelect_DrawBackdrop end */

/* Returns (0x800 / width) & ~1, the max even row count per TMEM strip for mascot overlay textures. */
s32 AreaSelect_CalcTextureStripHeight(s32 arg0) {
    return (0x800 / arg0) & ~1;
}

// PORT: Gfx_AllocDisplayList is declared in port_types.h
extern void Gfx_SetVertexAttributes(Vtx *, s16, s16, s16, s16, s16, u8, u8, u8, u8);
extern void Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
/* Allocates strip_count * 4 white vertices, binds sStrippedQuadGfx, and renders a textured quad in horizontal TMEM strips using gSPVertex and gSP2Triangles. */
void AreaSelect_DrawStrippedTextureQuad(s32 x, s32 y, s32 width, s32 remaining_height, u8 *image,
                   s32 format, s32 size, s32 rows_per_strip, s32 strip_count, s32 swapped) {
    s32 index;
    s32 right_x;
    s16 bottom_y;
    Vtx *vertices;
    s32 strip_height;
    u32 offset;
    s32 bottom_edge;
    u8 *strip_image;

    vertices = (Vtx *)Gfx_AllocDisplayList(strip_count * 4 * sizeof(Vtx));
    if (vertices != NULL) {
        gSPDisplayList(D_800D0510++, sStrippedQuadGfx);
        right_x = x + width;
        for (index = 0; index < strip_count; index++) {
            if (remaining_height < rows_per_strip) {
                strip_height = remaining_height;
            } else {
                strip_height = rows_per_strip;
            }
            offset = index * (width * rows_per_strip);
            if (size == G_IM_SIZ_16b) {
                strip_image = offset * 2 + image;
            } else {
                strip_image = offset + image;
            }
            bottom_edge = y - strip_height;
            Gfx_SetVertexAttributes(vertices, (s16)x, (s16)y, 0, 0, 0, 255, 255, 255, 255);
            // The pixel address is complete; reuse offset for the strip's 10.5 T coordinate.
            offset = (s16)(strip_height << 5);
            bottom_y = bottom_edge;
            Gfx_SetVertexAttributes(vertices + 1, (s16)x, bottom_y, 0, 0, (s16)offset,
                                    255, 255, 255, 255);
            Gfx_SetVertexAttributes(vertices + 2, (s16)right_x, bottom_y, 0, (s16)(width << 5),
                                    (s16)offset, 255, 255, 255, 255);
            Gfx_SetVertexAttributes(vertices + 3, (s16)right_x, (s16)y, 0, (s16)(width << 5), 0,
                                    255, 255, 255, 255);
            Gfx_LoadTextureBlock((u8 *)strip_image, format, size, width, strip_height, swapped,
                          0, 2, 2, 0, 0, 0, 0);
            gSPVertex(D_800D0510++, vertices, 4, 0);
            gSP2Triangles(D_800D0510++, 0, 1, 2, 0, 0, 2, 3, 0);
            remaining_height -= rows_per_strip;
            y -= rows_per_strip;
            vertices += 4;
        }
    }
}

extern f32 D_80087E50[];

/* Geo transform callback for Slowking's 5 animated center-gate parts (head/arms/feet). Places parts at z = -579 and sets rotationZ via sin(sSlowkingAnimAngle) * 4096 (0,3,4) or 2048 (1,2). */
s32 AreaSelect_SlowkingPartGeoCb(s32 mode, void *node) {
    s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14 /* PORT: typed */;
    f32 amplitude;

    switch (mode) {
    case 0: {
        s16 *entry = (s16 *)((u8 *)sSlowkingPartPositions + (index << 2));
        Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)node)->unk_024.x,
            (f32)entry[0] - 320.0f, 240.0f - (f32)entry[1], -579.0f);
        break;
    }
    case 2:
        switch (index) {
        case 0:
        case 3:
        case 4:
            amplitude = 4096.0f;
            break;
        default:
            amplitude = 2048.0f;
            break;
        }
        ((S1_unk_D_86002F58_004_000 *)node)->unk_01E.z = amplitude * D_80087E50[((u16)sSlowkingAnimAngle) >> 4];
        break;
    }
    return 0;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *Texture_GetData(u8 *);
extern void AreaSelect_DrawStrippedTextureQuad(s32, s32, s32, s32, u8 *, s32, s32, s32, s32, s32);
extern void GeoRender_ApplyMaterialState(void);
extern AreaSelectTextureRecord sSlowkingPartRecords[];

/* Geo draw callback for Slowking's 5 animated parts (sSlowkingPartRecords). Loads archive-1 textures and draws each part with a small vertical bob min(sin*12, 2) on parts 3-4. */
s32 AreaSelect_SlowkingPartDrawCb(s32 mode, void *node)
{
  s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14; // PORT: typed (the geo command's parameter word)
  AreaSelectTextureRecord *record = &sSlowkingPartRecords[index];
  s32 offset = index * 4;
  s16 asset = ((s16 *) (((u8 *)sSlowkingPartTextureIds) + offset))[0];
  AreaSelectTextureHeader *texture;
  s16 y;
  switch (mode)
  {
    case 0:
      if (asset < 0)
    {
      record = &sSlowkingPartRecords[index];
      record->texture = (AreaSelectTextureHeader *) ResourceManager_GetTexture(0, 0);
      record->tile_height = 5;
      record->tile_count = 1;
    }
    else
    {
      record = &sSlowkingPartRecords[index];
      record->texture = (AreaSelectTextureHeader *) ResourceManager_GetTexture(1, asset);
      record->tile_height = AreaSelect_CalcTextureStripHeight(record->texture->width);
      record->tile_count = AreaSelect_DivCeil(record->texture->height, record->tile_height);
    }
      break;

    case 5:
      record = &sSlowkingPartRecords[index];
      // FAKE: two empty blocks with no effect on the result; they change how IDO
      // schedules the record and texture loads that follow.
      if (1) { } if (1) { }
      texture = record->texture;
      switch (index)
    {
      case 3:

      case 4:
      {
        s16 amount = D_80087E50[((u16) sSlowkingAnimAngle) >> 4] * 12.0f;
        if (amount >= 3)
        {
          amount = 2;
        }
        y = ((s16 *) (((u8 *)sSlowkingPartOffsets) + offset))[1] + amount;
        break;
      }

      default:
        y = ((s16 *) (((u8 *)sSlowkingPartOffsets) + offset))[1];
        break;

    }

      AreaSelect_DrawStrippedTextureQuad(((s16 *) (((u8 *)sSlowkingPartOffsets) + offset))[0], y, texture->width, texture->height, Texture_GetData((u8 *) texture), texture->format, texture->size, record->tile_height, record->tile_count, 1);
      GeoRender_ApplyMaterialState();
      break;

  }

  return 0;
}

/* Geo transform callback for Marill's 4 animated left-gate parts (arms & feet). Sets symmetric rotationZ = sin(sMarillAnimAngle) * 6144 (negated for indices 2-3). */
s32 AreaSelect_MarillPartGeoCb(s32 arg0, void *arg1)
{
  s32 temp_v1;
  u16 angle;
  s32 index;
  temp_v1 = (s32)(intptr_t)((S1_GraphNode *)arg1)->unk_14 /* PORT: typed */;
  switch (arg0)
  {
    case 0:
    {
      s16 *entry;
      entry = (s16 *) (((u8 *) sMarillPartPositions) + (temp_v1 << 2));
      Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)arg1)->unk_024, /* PORT: typed */ ((f32) entry[0]) - 320.0f, 240.0f - ((f32) entry[1]), -579.0f);
      break;
    }

    case 2:
      angle = sMarillAnimAngle;
      ;
      ((S1_unk_D_86002F58_004_000 *)arg1)->unk_01E.z = (s16) (D_80087E50[((u16) sMarillAnimAngle) >> 4] * 6144.0f);
      if (temp_v1 >= 2)
    {
      ((S1_unk_D_86002F58_004_000 *)arg1)->unk_01E.z = -(((S1_unk_D_86002F58_004_000 *)arg1)->unk_01E.z);
    }
      break;

  }

  return 0;
}

extern AreaSelectTextureRecord sMarillPartRecords[];
extern AreaSelectTextureRecord sSentretPartRecords[];

/* Geo draw callback for Marill's 4 animated parts (sMarillPartRecords). Loads archive-1 textures (2, 0, 3, 1) and renders via AreaSelect_DrawStrippedTextureQuad. */
s32 AreaSelect_MarillPartDrawCb(s32 mode, void *node) {
    s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14 /* PORT: typed */;
    s32 offset = index * 4;
    s32 asset = *(s16 *)((u8 *)sMarillPartTextureIds + offset);
    AreaSelectTextureRecord *record;
    AreaSelectTextureHeader *texture;
    u8 *pixels;

    switch (mode) {
    case 0:
        record = &sMarillPartRecords[index];
        record->texture = (AreaSelectTextureHeader *)ResourceManager_GetTexture(1, asset);
        record->tile_height = AreaSelect_CalcTextureStripHeight(record->texture->width);
        record->tile_count = AreaSelect_DivCeil(record->texture->height, record->tile_height);
        break;
    case 5:
        record = &sMarillPartRecords[index];
        texture = record->texture;
        pixels = Texture_GetData((u8 *)texture);
        AreaSelect_DrawStrippedTextureQuad(((s16 *)((u8 *)sMarillPartOffsets + offset))[0],
                     ((s16 *)((u8 *)sMarillPartOffsets + offset))[1],
                     texture->width, texture->height, pixels, texture->format,
                     texture->size, record->tile_height, record->tile_count, 1);
        GeoRender_ApplyMaterialState();
        break;
    }
    return 0;
}


/* Geo transform callback for Sentret's 4 animated right-gate parts. Slides parts 0,2 horizontally by (sin+1)*5 and rotates parts 1,3 by sin*6144 (mirrored for indices 2-3). */
s32 AreaSelect_SentretPartGeoCb(s32 mode, void *node) {
    s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14 /* PORT: typed */;
    s16 offset;

    switch (mode) {
    case 0: {
        s16 *entry = (s16 *)((u8 *)sSentretPartPositions + (index << 2));
        Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)node)->unk_024.x,
            (f32)entry[0] - 320.0f, 240.0f - (f32)entry[1], -579.0f);
        break;
    }
    case 2:
        switch (index) {
        case 0:
        case 2:
            offset = ((D_80087E50[((u16)sSentretAnimAngle) >> 4] + 1.0) * 10.0) * 0.5;
            if (index >= 2) {
                offset = -offset;
            }
            ((S1_unk_D_86002F58_004_000 *)node)->unk_024.x =
                (*(s16 *)((u8 *)sSentretPartPositions + index * 4) + offset) - 320.0f;
            break;
        case 1:
        case 3:
            ((S1_unk_D_86002F58_004_000 *)node)->unk_01E.z = D_80087E50[((u16)sSentretAnimAngle) >> 4] * 6144.0f;
            if (index >= 2) {
                ((S1_unk_D_86002F58_004_000 *)node)->unk_01E.z = -((S1_unk_D_86002F58_004_000 *)node)->unk_01E.z;
            }
            break;
        }
        break;
    }
    return 0;
}

/* Geo draw callback for Sentret's 4 animated parts (sSentretPartRecords). Loads archive-1 textures (10, 8, 11, 9) and renders via AreaSelect_DrawStrippedTextureQuad. */
s32 AreaSelect_SentretPartDrawCb(s32 mode, void *node) {
    s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14 /* PORT: typed */;
    s32 offset = index * 4;
    s32 asset = *(s16 *)((u8 *)sSentretPartTextureIds + offset);
    AreaSelectTextureRecord *record;
    AreaSelectTextureHeader *texture;
    u8 *pixels;

    switch (mode) {
    case 0:
        record = &sSentretPartRecords[index];
        record->texture = (AreaSelectTextureHeader *)ResourceManager_GetTexture(1, asset);
        record->tile_height = AreaSelect_CalcTextureStripHeight(record->texture->width);
        record->tile_count = AreaSelect_DivCeil(record->texture->height, record->tile_height);
        break;
    case 5:
        record = &sSentretPartRecords[index];
        texture = record->texture;
        pixels = Texture_GetData((u8 *)texture);
        AreaSelect_DrawStrippedTextureQuad(((s16 *)((u8 *)sSentretPartOffsets + offset))[0],
                     ((s16 *)((u8 *)sSentretPartOffsets + offset))[1],
                     texture->width, texture->height, pixels, texture->format,
                     texture->size, record->tile_height, record->tile_count, 1);
        GeoRender_ApplyMaterialState();
        break;
    }
    return 0;
}

struct S1_MemoryBlock;
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void *process_geo_layout(struct S1_MemoryBlock *, void *);
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
// PORT: GeoNode_SetCallback is declared in 229E0.h
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);

/* Processes the root geo layout and all 13 mascot part layouts (5 Slowking + 4 Marill + 4 Sentret) and attaches their transform callbacks. */
void AreaSelect_InitMascotSpriteGroups(s32 arg0) {
    struct S1_MemoryBlock *pool;
    AreaSelectTextureRecord *record;
    AreaSelectTextureRecord *entry;
    s32 index;

    pool = (struct S1_MemoryBlock *)MainPool_AllocState(main_pool_get_available(), 0);
    sSceneRootGeoNode = process_geo_layout(pool, sSceneRootGeoLayout);
    for (index = 0; index < 5; index++) {
        entry = &sSlowkingPartRecords[index];
        entry->layout = process_geo_layout(pool, sSlowkingPartLayouts[index]);
    }
    for (index = 0; index < 4; index++) {
        entry = &sMarillPartRecords[index];
        entry->layout = process_geo_layout(pool, sMarillPartLayouts[index]);
    }
    for (index = 0; index < 4; index++) {
        entry = &sSentretPartRecords[index];
        entry->layout = process_geo_layout(pool, sSentretPartLayouts[index]);
    }
    MainPool_FinalizeAllocation(pool);
    for (index = 0; index < 5; index++) {
        record = &sSlowkingPartRecords[index];
        ModelRenderer_AttachDisplayObject(&record->model);
        GeoNode_SetCallback(&record->model, AreaSelect_SlowkingPartGeoCb, (void *)index);
        Model_InitDisplayObject(&record->model, 0, -1, record->layout);
    }
    for (index = 0; index < 4; index++) {
        record = &sMarillPartRecords[index];
        ModelRenderer_AttachDisplayObject(&record->model);
        GeoNode_SetCallback(&record->model, AreaSelect_MarillPartGeoCb, (void *)index);
        Model_InitDisplayObject(&record->model, 0, -1, record->layout);
    }
    for (index = 0; index < 4; index++) {
        record = &sSentretPartRecords[index];
        ModelRenderer_AttachDisplayObject(&record->model);
        GeoNode_SetCallback(&record->model, AreaSelect_SentretPartGeoCb, (void *)index);
        Model_InitDisplayObject(&record->model, 0, -1, record->layout);
    }
}


extern void Save_GetOptions(u8 *);
extern void AreaSelect_InitSceneState(s32, s32, s32);
extern s32 Save_IsRivalBeaten(s32);
extern void AreaSelect_InitFadeState(void);
// PORT: GfxImage_Allocate is declared in port_types.h
extern void *UiTree_FindNode(void *, s32); // PORT: void * where the definition takes a pointer
extern void UiImageNode_SetAnimationCursor(void *arg0, u8 *arg1);// PORT: as defined in game/src/4F800.c
extern void UiImageNode_PlayAnimation(void *, void *); // PORT: the second argument is a pointer (unk_func_800505AC *)
extern void ResourceManager_LoadTextureFile(s32);
extern void ModelRenderer_InitDisplayRoots(void);
extern void AreaSelect_InitMascotSpriteGroups(s32);
extern void AreaSelect_InitCursor(s32, s32);
extern void AreaSelect_SetAreaCursorPosition(s32, void *);
extern void AreaSelect_GetAreaCursorPosition(s32, void *);
extern void AreaSelect_SetAreaCursorOffset(s32, void *);
extern void AreaSelect_InitSuspendPrompt(void *); // PORT: a pointer (was s32)
extern s32 AreaSelect_TitleTextNodeCb(s32, void *);
extern s32 AreaSelect_RoundToggleIconNodeCb(s32, void *);
extern s32 AreaSelect_RoundToggleTextNodeCb(s32, void *);
extern s32 AreaSelect_OptionTextColorCb(s32, void *);
extern s32 AreaSelect_MessageWindowSlideCb(s32, void *);
extern s32 AreaSelect_MessageWindowPanelCb(s32, void *);
extern s32 AreaSelect_MessageTextCb(s32, void *);
extern s32 AreaSelect_OptionPanelColorCb(s32, void *);
extern s32 AreaSelect_PlayerModeTextNodeCb(s32, void *);
extern s32 AreaSelect_DifficultyTextNodeCb(s32, u8 *);
extern s32 AreaSelect_DifficultyIconNodeCb(s32, void *);
extern s32 sInitialRound2Toggle;
extern u8 sOptionsSaveData[];


// Defined in src/fragments/17/fragment17_113A60.c.

// PORT: the three UI trees built below; C-owned so each holds a host pointer (lifted, they were adjacent s32 words)
struct UiNode *sAreaSelectMainUiTree;
struct UiNode *sMessageWindowUiTree;
struct UiNode *sSubMenuUiTree;

// PORT: Custom Cups (src/port/mod_cup_game.c) has the round switch's place above OPTIONS, with the switch's arrow turned
// around for C-Left. The switch (its arrow 'c_r_' and text 'st_m') is above the Slowking doll's head
static UiImageNode sCustomCupsArrow;
static UiTextNode sCustomCupsText;

static void Fragment17_PlaceRoundSwitch(void) {
    UiImageNode *arrow = UI_IMAGE(UiTree_FindNode(sAreaSelectMainUiTree, 0x635F725F));
    UiTextNode *text = UI_TEXT(UiTree_FindNode(sAreaSelectMainUiTree, 0x73745F6D));

    sCustomCupsArrow = *arrow;
    sCustomCupsArrow.node.flags |= 1; // mirrored
    sCustomCupsText = *text;
    arrow->node.x += 198;
    arrow->node.y -= 46;
    text->node.x += 198;
    text->node.y -= 46;
}

static void Fragment17_DrawCustomCups(void) {
    UiTextNode *text = &sCustomCupsText;

    UiImageNode_DrawUnscaled(&sCustomCupsArrow, sCustomCupsArrow.node.x, sCustomCupsArrow.node.y);
    Font_ResetDrawState();
    Font_SetActive(text->font, 0);
    Font_SetEnvColor(text->color[0], text->color[1], text->color[2], text->color[3]);
    Font_EnableTwoCycleTexturing();
    Font_SetPrimColor(text->color2[0], text->color2[1], text->color2[2], text->color2[3]);
    Font_Printf(text->node.x, text->node.y, "%s", Port_GameTextString("PORT_CUPS_TITLE"));
    Font_DisableTwoCycleTexturing();
    Font_EndDraw();
}

/* Initializes phase 1 (Mode Select): reads options save & Round 2 unlock flag, inits fade, allocates 3 offscreen 32x32 gate images, builds main/message/submenu UI trees, binds all 4CC callbacks, collects 'WP00..99' and 'CH00..99' dirty rects, preloads texture banks, and inits mascots, Ditto cursor (Mobile Stadium disabled in US), burst, landing ring, and suspend prompt. */
void AreaSelect_InitScene(void *arg0, s32 arg1) {
    s32 pad0;
    s32 pad1;
    s32 pad2;
    s32 pad3;
    s32 pad4;
    s16 sp80[2];
    u8 *temp_s0_2;
    u8 *var_s2;
    u8 *var_s2_2;
    UiNode *node; // PORT: a host pointer (was s32)
    u32 tag;
    s32 var_s1;
    u8 *temp_v0;
    void *temp_s0;
    s8 sp5C[4];
    u16 digits;

    temp_s0 = ((AreaSelectContext *)arg0)->outputCtx; // PORT: typed (was a raw +0x20)
    sSceneContext = arg0;
#ifdef VERSION_JP
    pad1 = 0;
#endif
    Save_GetOptions(sOptionsSaveData);
    // PORT: the second argument is the scene's "show the MOBILE STADIUM plate" flag (sMobileStadiumVisible; the US build passes 0 and the plate
    // "comi" with its US text "MOBILE STADIUM" stays hidden, so the entry had a cursor but no visible name)
    AreaSelect_InitSceneState(arg1, Port_Enh_MobileStadiumEnabled(), 0);
    sBattleNowMenuState = 0;
    sRound2Unlocked = Save_IsRivalBeaten(0);
    if ((*(u16 *)((u8 *)(sOptionsSaveData) + 2)) & 1) {
        (*(s16 *)((u8 *)(temp_s0) + 0)) = 1;
    } else {
        (*(s16 *)((u8 *)(temp_s0) + 0)) = 0;
    }
    sInitialRound2Toggle = (s32) (*(s16 *)((u8 *)(temp_s0) + 0));
    (*(s16 *)((u8 *)(temp_s0) + 2)) = 0;
    (*(s16 *)((u8 *)(temp_s0) + 4)) = 0;
    (((AreaSelectContext *)sSceneContext)->selectedArea) = -1;
    AreaSelect_InitFadeState();
    var_s2_2 = (u8 *)&sGatePanelStates, var_s2 = sGatePanelStatesEnd;
    do {
        temp_s0_2 = var_s2_2;
        gFragment17PanelImages[(temp_s0_2 - (u8 *)&sGatePanelStates) / 0x18] = GfxImage_Allocate(0, 2, 0x20, 0x20, 1); // PORT: was the word at +4
        (*(f32 *)((u8 *)(temp_s0_2) + 0xC)) = 0.0f;
        (*(f32 *)((u8 *)(temp_s0_2) + 8)) = 0.0f;
        (*(f32 *)((u8 *)(temp_s0_2) + 0x14)) = 0.0f;
        (*(f32 *)((u8 *)(temp_s0_2) + 0x10)) = 0.0f;
        var_s2_2 += 0x18;
    } while (var_s2_2 < var_s2); // PORT: pointer compare (was u32)
    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    sAreaSelectMainUiTree = UiScript_Build(temp_v0, (((AreaSelectContext *)sSceneContext)->mainUiLayout));
    sMessageWindowUiTree = UiScript_Build(temp_v0, (((AreaSelectContext *)sSceneContext)->messageUiLayout));
    sSubMenuUiTree = UiScript_Build(temp_v0, (((AreaSelectContext *)sSceneContext)->subMenuUiLayout));
    MainPool_FinalizeAllocation((struct S1_MemoryBlock *) temp_v0);
    for (var_s1 = 0; var_s1 < 3; var_s1++) {
        UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, var_s1 + 0x47544530), AreaSelect_GateNodeCb, var_s1);
    }
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x6572616E), AreaSelect_TitleTextNodeCb, 0);
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x635F725F), AreaSelect_RoundToggleIconNodeCb, 0);
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x73745F6D), AreaSelect_RoundToggleTextNodeCb, 0);
    Fragment17_PlaceRoundSwitch(); // PORT
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x66757369), AreaSelect_OptionPanelColorCb, 3);
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x6F70746E), AreaSelect_OptionPanelColorCb, 4);
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x636F6D69), AreaSelect_OptionPanelColorCb, 5);
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x66755F6D), AreaSelect_OptionTextColorCb, 3);
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x6F705F6D), AreaSelect_OptionTextColorCb, 4);
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x636F5F6D), AreaSelect_OptionTextColorCb, 5);
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x63617274), (s32 (*)(s32, void *)) AreaSelect_MobileIconNodeCb, 0);
    UiNode_SetCallback(UiTree_FindNode(sAreaSelectMainUiTree, 0x6D6F5F6C), AreaSelect_MobileFlashNodeCb, 0);
    UiNode_SetCallback(sMessageWindowUiTree, AreaSelect_MessageWindowSlideCb, 0);
    UiNode_SetCallback(UiTree_FindNode(sMessageWindowUiTree, 0x4D57494E), AreaSelect_MessageWindowPanelCb, 0);
    UiNode_SetCallback(UiTree_FindNode(sMessageWindowUiTree, 0x4D534731), AreaSelect_MessageTextCb, 0);
    for (var_s1 = 0; var_s1 != 2; var_s1++) {
        UiNode_SetCallback(UiTree_FindNode(sSubMenuUiTree, var_s1 + 0x736C6630), AreaSelect_SubmenuPageNodeCb, var_s1);
    }
    UiNode_SetCallback(UiTree_FindNode(sSubMenuUiTree, 0x31703170), AreaSelect_PlayerModeTextNodeCb, 0);
    UiNode_SetCallback(UiTree_FindNode(sSubMenuUiTree, 0x32703270), AreaSelect_PlayerModeTextNodeCb, 1);
    UiNode_SetCallback(UiTree_FindNode(sSubMenuUiTree, 0x796F7761), AreaSelect_DifficultyTextNodeCb, 0);
    UiNode_SetCallback(UiTree_FindNode(sSubMenuUiTree, 0x66757475), AreaSelect_DifficultyTextNodeCb, 1);
    UiNode_SetCallback(UiTree_FindNode(sSubMenuUiTree, 0x7475796F), AreaSelect_DifficultyTextNodeCb, 2);
    node = UiTree_FindNode(sSubMenuUiTree, 0x31705F6D);
    UiNode_SetCallback(node, AreaSelect_PlayerModeIconNodeCb, 0);
    UiImageNode_SetAnimationCursor(node, (u8 *)&gFragment17ImageCursors[0]); // PORT: was sSubMenuIconCursor0
    UiImageNode_PlayAnimation(node, &sSubMenuIconAnimDesc);
    node = UiTree_FindNode(sSubMenuUiTree, 0x3270306D);
    UiNode_SetCallback(node, AreaSelect_PlayerModeIconNodeCb, 1);
    UiImageNode_SetAnimationCursor(node, (u8 *)&gFragment17ImageCursors[1]); // PORT: was sSubMenuIconCursor1
    UiImageNode_PlayAnimation(node, &sSubMenuIconAnimDesc);
    node = UiTree_FindNode(sSubMenuUiTree, 0x3270316D);
    UiNode_SetCallback(node, AreaSelect_PlayerModeIconNodeCb, 1);
    UiImageNode_SetAnimationCursor(node, (u8 *)&gFragment17ImageCursors[2]); // PORT: was sSubMenuIconCursor2
    UiImageNode_PlayAnimation(node, &sSubMenuIconAnimDesc);
    node = UiTree_FindNode(sSubMenuUiTree, 0x6D615F30);
    UiNode_SetCallback(node, AreaSelect_DifficultyIconNodeCb, 0);
    UiImageNode_SetAnimationCursor(node, (u8 *)&gFragment17ImageCursors[3]); // PORT: was sSubMenuIconCursor3
    UiImageNode_PlayAnimation(node, &sSubMenuIconAnimDesc);
    node = UiTree_FindNode(sSubMenuUiTree, 0x6D615F31);
    UiNode_SetCallback(node, AreaSelect_DifficultyIconNodeCb, 1);
    UiImageNode_SetAnimationCursor(node, (u8 *)&gFragment17ImageCursors[4]); // PORT: was sSubMenuIconCursor4
    UiImageNode_PlayAnimation(node, &sSubMenuIconAnimDesc);
    node = UiTree_FindNode(sSubMenuUiTree, 0x6D615F32);
    UiNode_SetCallback(node, AreaSelect_DifficultyIconNodeCb, 2);
    UiImageNode_SetAnimationCursor(node, (u8 *)&gFragment17ImageCursors[5]); // PORT: was sSubMenuIconCursor5
    UiImageNode_PlayAnimation(node, &sSubMenuIconAnimDesc);
    // PORT: fills sBackdropFadeState.buffers by fields (was sOptionsSaveData + 0x18 .. sBackdropClipBuffersEnd in lifted storage, which
    // AreaSelect_DrawBackdrop no longer reads). Buffer 0 takes the rectangles of the nodes "WP00".."WP99", buffer 1 "CH00".."CH99".
    {
        s32 b;
        for (b = 0; b < 2; b++) {
            AreaSelectClipBuffer *buffer = &sBackdropFadeState.buffers[b];
            buffer->count = 0;
            for (var_s1 = 0; var_s1 != 0x64; var_s1++) {
                tag = (b == 0) ? 0x57503030 : 0x43483030;
                sprintf(sp5C, "%02d", var_s1);
                digits = (sp5C[0] << 8) | sp5C[1];
                tag = (tag & 0xFFFF0000) | (digits & 0xFFFF);
                node = UiTree_FindNode(sAreaSelectMainUiTree, tag);
                if (node != 0) {
                    AreaSelectClipRect *rect = &buffer->rectangles[buffer->count];
                    rect->x = ((UiNode *)node)->x;
                    rect->y = ((UiNode *)node)->y;
                    rect->width = ((UiNode *)node)->width;
                    rect->height = ((UiNode *)node)->height;
                    buffer->count++;
                }
            }
        }
    }
    ResourceManager_LoadTextureFile(1);
    ResourceManager_LoadTextureFile(0);
    ResourceManager_LoadTextureFile(8);
    ResourceManager_LoadTextureFile(9);
    ResourceManager_LoadTextureFile(2);
    ResourceManager_LoadTextureFile(3);
    ResourceManager_LoadTextureFile(0xC5);
    ResourceManager_LoadTextureFile(0xC6);
    ResourceManager_LoadTextureFile(0x93);
    ModelRenderer_InitDisplayRoots();
    AreaSelect_InitMascotSpriteGroups(arg1);
    AreaSelect_InitCursor(arg1, Port_Enh_MobileStadiumEnabled()); // PORT: the MOBILE STADIUM entry (cut from the US version)
    node = UiTree_FindNode(sAreaSelectMainUiTree, 0x6B6E5F74);
    if (node != 0) {
        AreaSelect_GetAreaCursorPosition(0, sp80);
        sp80[0] = (((UiNode *)node)->x) - sp80[0];
        sp80[1] = (((UiNode *)node)->y) - sp80[1];
        AreaSelect_SetAreaCursorOffset(0, sp80);
    }
    node = UiTree_FindNode(sAreaSelectMainUiTree, 0x6B6E5F77);
    if (node != 0) {
        AreaSelect_GetAreaCursorPosition(1, sp80);
        sp80[0] = (((UiNode *)node)->x) - sp80[0];
        sp80[1] = (((UiNode *)node)->y) - sp80[1];
        AreaSelect_SetAreaCursorOffset(1, sp80);
    }
    node = UiTree_FindNode(sAreaSelectMainUiTree, 0x6B6E5F65);
    if (node != 0) {
        AreaSelect_GetAreaCursorPosition(2, sp80);
        sp80[0] = (((UiNode *)node)->x) - sp80[0];
        sp80[1] = (((UiNode *)node)->y) - sp80[1];
        AreaSelect_SetAreaCursorOffset(2, sp80);
    }
    node = UiTree_FindNode(sAreaSelectMainUiTree, 0x6D745F66);
    if (node != 0) {
        sp80[0] = (((UiNode *)node)->x);
        sp80[1] = (((UiNode *)node)->y);
        AreaSelect_SetAreaCursorPosition(3, sp80);
        node = UiTree_FindNode(sAreaSelectMainUiTree, 0x6B6E5F66);
        if (node != 0) {
            sp80[0] = (((UiNode *)node)->x) - sp80[0];
            sp80[1] = (((UiNode *)node)->y) - sp80[1];
            AreaSelect_SetAreaCursorOffset(3, sp80);
        }
    }
    node = UiTree_FindNode(sAreaSelectMainUiTree, 0x6D745F6F);
    if (node != 0) {
        sp80[0] = (((UiNode *)node)->x);
        sp80[1] = (((UiNode *)node)->y);
        AreaSelect_SetAreaCursorPosition(4, sp80);
        node = UiTree_FindNode(sAreaSelectMainUiTree, 0x6B6E5F6F);
        if (node != 0) {
            sp80[0] = (((UiNode *)node)->x) - sp80[0];
            sp80[1] = (((UiNode *)node)->y) - sp80[1];
            AreaSelect_SetAreaCursorOffset(4, sp80);
        }
    }
    node = UiTree_FindNode(sAreaSelectMainUiTree, 0x6D745F63);
    if (node != 0) {
        sp80[0] = (((UiNode *)node)->x);
        sp80[1] = (((UiNode *)node)->y);
        AreaSelect_SetAreaCursorPosition(5, sp80);
        node = UiTree_FindNode(sAreaSelectMainUiTree, 0x6B6E5F63);
        if (node != 0) {
            sp80[0] = (((UiNode *)node)->x) - sp80[0];
            sp80[1] = (((UiNode *)node)->y) - sp80[1];
            AreaSelect_SetAreaCursorOffset(5, sp80);
        }
    }
    AreaSelect_InitMessageWindowAnim(UiTree_FindNode(sMessageWindowUiTree, 0x4D57494E));
    AreaSelect_InitConfirmBurst();
    AreaSelect_InitLandingEffectPool();
    AreaSelect_InitSuspendPrompt((((AreaSelectContext *)sSceneContext)->outputCtx) + 8);
}

/* mkdraft:AreaSelect_DrawPromptTextNode begin */
// PORT: Text_GetString is declared in port_types.h
extern void Font_ResetDrawState(void);
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_SetPrimColor(s32, s32, s32, s32);
extern u8 UiText_GetAlignment(u8);
extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...); // PORT: variadic as defined (Apple arm64 passes variadic arguments on the stack)
extern void Font_PrintfAligned(s32, s32, s32, const char *, ...);
extern void Font_EnableTwoCycleTexturing(void);
extern void Font_DisableTwoCycleTexturing(void);
extern void Font_EndDraw(void);

/* Manually draws the saved 'eran' ('Please Select') text node above the rest of the scene, supporting two-cycle gradient colors when primary != secondary. */
void AreaSelect_DrawPromptTextNode(void) {
    // PORT: reads the "eran" text node (AreaSelect_TitleTextNodeCb) by UiTextNode fields; at the N64 offsets the host node
    // gave a wrong archive/entry pair ("BULBASAUR" in place of "Please Select") and wrong colours.
    UiTextNode *obj = (UiTextNode *)sPromptTextNode;
    const char *result;
    s32 same;

    result = Text_GetString(obj->archive, obj->entry);
    same = 0;
    Font_ResetDrawState();
    Font_SetActive(obj->font, 0);
    Font_SetEnvColor(obj->color[0], obj->color[1], obj->color[2], obj->color[3]);
    if (UiColor_Get(obj->color2) != UiColor_Get(obj->color)) {
        same = 1;
        Font_EnableTwoCycleTexturing();
        Font_SetPrimColor(obj->color2[0], obj->color2[1], obj->color2[2], obj->color2[3]);
    }

    if (result) {
        switch (UiText_GetAlignment(obj->align)) {
            case 2:
                Font_Printf(obj->node.x, obj->node.y, result);
                break;
            case 0:
                Font_PrintfAligned(obj->node.x, obj->node.y, 1, result);
                break;
            case 1:
                Font_PrintfAligned(obj->node.x, obj->node.y, 2, result);
                break;
        }
    }
    if (same) {
        Font_DisableTwoCycleTexturing();
    }
    Font_SetActive(8, 0);
    Font_SetEnvColor(0, 0xFF, 0xFF, 0xFF);
    Font_EndDraw();
}
/* mkdraft:AreaSelect_DrawPromptTextNode end */

extern void BgStage_AdvanceFrame();
extern void BgStage_DrawFrame();
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void AreaSelect_DrawBackdropFadeOverlay();
extern void AreaSelect_DrawBackdrop();
extern void AreaSelect_DrawPromptTextNode();
extern void AreaSelect_DrawConfirmBurst();
extern void AreaSelect_DrawLandingEffects();
extern void AreaSelect_DrawSuspendPrompt();
/* Draws a complete Mode Select frame in layer order: backdrop, main UI, mascot geo root, cross-fade overlay, message/submenu UI, landing ring, 16-star confirm burst, 'Please Select' text, Maiko, and suspend prompt; advances mascot oscillation angles. */
void AreaSelect_DrawScene(void) {
    BgStage_DrawFrame();
    AreaSelect_DrawBackdrop();
    UiTree_Draw(sAreaSelectMainUiTree);
    Fragment17_DrawCustomCups(); // PORT
    Geo_RenderRootNode(sSceneRootGeoNode);
    AreaSelect_DrawBackdropFadeOverlay();
    AreaSelect_DrawMessageAndSubmenu();
    AreaSelect_DrawLandingEffects();
    AreaSelect_DrawConfirmBurst();
    AreaSelect_DrawPromptTextNode();
    UiTree_Draw((((AreaSelectContext *)sSceneContext)->maikoUiTree));
    AreaSelect_DrawSuspendPrompt();
    if (sSceneFlags & 1) {
        sSlowkingAnimAngle += 0x200;
        sMarillAnimAngle += 0x400;
        sSentretAnimAngle += 0x400;
    }
    BgStage_AdvanceFrame();
}

extern s32 AreaSelect_GetAreaGateFlag(s32);

/* Waits for the backdrop cross-fade to hit alpha 0, enables menu animations (flags |= 1), launches the Ditto cursor drop-in, triggers the Mobile Stadium flash if pending, and plays entry SFX 52. */
s32 AreaSelect_UpdateFadeIn(void) {
    s32 var_v0 = 0;

    // PORT: the scene record by symbol (was sSceneHeaderAlias + 0x14, past the end of the host block it is lifted in)
    if (AreaSelect_StepBackdropFade() == 0) {
        var_v0 = 1;
        sSceneFlags |= 1;
        AreaSelect_StartCursorDropIn();
        if (D_8220EB94 != 0) {
            AreaSelect_StartMobileFlash();
        }
        if ((sSceneHeaderAlias[0] == -1) || (AreaSelect_GetAreaGateFlag(sSceneHeaderAlias[0]) != 0)) {
            Audio_PlayCue(52);
        }
    }
    return var_v0;
}

/* mkdraft:AreaSelect_UpdateBattleNowSubMenu begin */
extern u8 func_800060E8(void);
extern void *D_80087200;

// Selection update for the two modes of this fragment's menu, dispatched on sBattleNowMenuState.
// Mode 1 clamps the s16 cursor at node + 0x2, mode 2 the one at node + 0x4, where "node" is
// the object at sSceneContext + 0x20. Every test reads the input halfword at D_80087200 + 8
// afresh; the pointer itself is re-materialized after each Audio_PlayCue call. flags[] holds
// whether
// bit 0 and bit 1 of func_800060E8's low byte are set, i.e. whether cursor entry 0 or 1 may
// be confirmed. Confirming cursor 0 in mode 1 switches to mode 2 (sBattleNowMenuState = 2) with that
// mode's cursor set to 1; bit 0x4000 in mode 2 switches back to mode 1. Returns 1 when a
// confirmation was accepted (AreaSelect_StartCursorConfirm is then called for its switch side effects) and
// -1 when bit 0x4000 was seen in mode 1.

/* Handles input for the Battle Now! submenu: state 1 picks 1P/2P (rejecting unplugged P2 with SFX 5), state 2 picks COM difficulty (Easy/Normal/Hard). Confirming starts the cursor dive via AreaSelect_StartCursorConfirm. */
s32 AreaSelect_UpdateBattleNowSubMenu(void) {
    s32 old_cursor;
    s32 result = 0;
    s32 i;
    u8 *node;
    s32 flags[2];
    u8 mask;

    node = ((AreaSelectContext *)sSceneContext)->outputCtx;
    mask = func_800060E8();
    for (i = 0; i < 2; i++) {
        flags[i] = (mask & (1 << i)) != 0;
    }
    switch (sBattleNowMenuState) {
    case 1:
        old_cursor = *(s16 *)(node + 2);
        if (*(u16 *)((u8 *)D_80087200 + 8) & 0x200) {
            *(s16 *)(node + 2) = *(s16 *)(node + 2) - 1;
            if (*(s16 *)(node + 2) < 0) {
                *(s16 *)(node + 2) = 0;
            }
        }
        if (*(u16 *)((u8 *)D_80087200 + 8) & 0x100) {
            *(s16 *)(node + 2) = *(s16 *)(node + 2) + 1;
            if (*(s16 *)(node + 2) >= 2) {
                *(s16 *)(node + 2) = 1;
            }
        }
        if (old_cursor != *(s16 *)(node + 2)) {
            Audio_PlayCue(1);
        }
        if (*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) {
            if (flags[*(s16 *)(node + 2)] != 0) {
                if (*(s16 *)(node + 2) == 0) {
                    sBattleNowMenuState = 2;
                    *(s16 *)(node + 4) = 1;
                    Audio_PlayCue(144);
                } else {
                    result = 1;
                }
            } else {
                Audio_PlayCue(5);
            }
        } else if (*(u16 *)((u8 *)D_80087200 + 8) & 0x4000) {
            result = -1;
            Audio_PlayCue(3);
        }
        break;
    case 2:
        old_cursor = *(s16 *)(node + 4);
        if (*(u16 *)((u8 *)D_80087200 + 8) & 0x200) {
            *(s16 *)(node + 4) = *(s16 *)(node + 4) - 1;
            if (*(s16 *)(node + 4) < 0) {
                *(s16 *)(node + 4) = 0;
            }
        }
        if (*(u16 *)((u8 *)D_80087200 + 8) & 0x100) {
            *(s16 *)(node + 4) = *(s16 *)(node + 4) + 1;
            if (*(s16 *)(node + 4) >= 3) {
                *(s16 *)(node + 4) = 2;
            }
        }
        if (old_cursor != *(s16 *)(node + 4)) {
            Audio_PlayCue(1);
        }
        if (*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) {
            result = 1;
        } else if (*(u16 *)((u8 *)D_80087200 + 8) & 0x4000) {
            sBattleNowMenuState = 1;
            Audio_PlayCue(3);
        }
        break;
    }
    if (result == 1) {
        AreaSelect_StartCursorConfirm();
    }
    return result;
}
/* mkdraft:AreaSelect_UpdateBattleNowSubMenu end */

/* Polls the suspend-battle prompt result; once != -1, stores (result != 0) into sAreaSelectContext.resumeSuspendFlag (+0x24) and returns 1. */
s32 AreaSelect_PollSuspendPromptResult(void) { s32 result = 0; s32 value = AreaSelect_GetSuspendPromptResult(); if (value != -1) { result = 1; if (value == 0) { ((AreaSelectContext *)sSceneContext)->resumeSuspendFlag = 0; } else { ((AreaSelectContext *)sSceneContext)->resumeSuspendFlag = 1; } } return result; }

extern void AreaSelect_StartConfirmBurst(s32, s32, u8 *, u8 *);
/* Resets the exit delay timer and spawns the 16-star radial burst at the Ditto cursor's position for gate entries (Battle Now! #FFFFFF/#FFFF00, White City #FFFFFF/#00FFFF, Event Battle #FFFFFF/#FF0000). */
void AreaSelect_TriggerConfirmBurst(s32 arg0) {
    s16 coords[2];
    s32 pad[2];
    u8 *record;

    record = sAreaConfigs + arg0 * 0x34;
    sSceneExitTimer = 0;
    if ((s16)Port_ReadBE16(record + 4) /* PORT: BE */ != 0) {
        AreaSelect_GetCursorPosition(coords);
        AreaSelect_StartConfirmBurst(coords[0], coords[1], record + 0x24, record + 0x27);
    }
}

/* Counts frames between the confirm burst and fade-out to white: 15 frames if the suspend prompt is active, else 30 frames. */
s32 AreaSelect_UpdateExitDelay(void) { s32 result = 0; s32 limit; if (AreaSelect_IsSuspendPromptActive()) limit = 15; else limit = 30; sSceneHeaderAlias[2] = sSceneHeaderAlias[2] + 1; if (sSceneHeaderAlias[2] >= limit) result = 1; return result; }

extern void Audio_PlayCue(s32);
extern void AreaSelect_SetMessageWindowAnimMode(s32);
extern s32 Save_SuspendHeaderIsValid(u16 *arg0);// PORT: as defined in game/src/517E0.c
extern void Audio_FadeOutAllForStage(s32);
extern void Audio_FadeOutMusic(s32);
extern void StageContext_SetClearColor(u16);
extern s32 StageFade_StartFromTransparent(s32);
extern void AreaSelect_TriggerConfirmBurst(s32);
/* Drives Mode Select states 0..9: fade-in, browse (including C-Right Round 2 toggle with SFX 0x12 when unlocked), Battle Now! submenu (3-4), suspend prompt (6), exit delay (7), fade-out to white/black (8), and exit (9). */
s32 AreaSelect_StepStateMachine(s32 arg0) {
    s32 state = arg0;
    u8 *record; // PORT
    s32 v;
    s16 *countdown = &sBackdropFadeState.countdown;
    s16 *activeBuffer = &sBackdropFadeState.active_buffer;

    switch (state) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            state = 1;
        }
        break;
    case 1:
        if (AreaSelect_UpdateFadeIn() != 0) {
            state = 2;
            *countdown = 2;
        }
        break;
    case 2:
        guRandom();
        if (AreaSelect_IsCursorIdle() != 0 && sRound2Unlocked != 0 && (*(u16 *)((u8 *)D_80087200 + 8) & 1)) {
            s16 *p = ((AreaSelectContext *)sSceneContext)->outputCtx;
            *p ^= 1;
            Audio_PlayCue(0x12);
        }
        if (AreaSelect_IsCursorIdle() != 0 && (*(u16 *)((u8 *)D_80087200 + 8) & 2)) { // PORT: C-Left: the custom cups
            Port_ModCups_Request();
            Audio_PlayCue(2);
            *(s32 *)sSceneContext = -1;
            state = 8;
            StageContext_SetClearColor(1);
            StageFade_StartFromTransparent(5);
            Audio_FadeOutAllForStage(0xF);
            break;
        }
        v = AreaSelect_GetCursorResult();
        switch (v) {
        case 0:
            *(s32 *)sSceneContext = v;
            state = 3;
            sSceneExitTimer = 0;
            AreaSelect_SetMessageWindowAnimMode(3);
            sBattleNowMenuState = 1;
            break;
        case 1:
            *(s32 *)sSceneContext = v;
            if (Save_SuspendHeaderIsValid(((AreaSelectContext *)sSceneContext)->outputCtx + 8) != 0) {
                state = 6;
                AreaSelect_OpenSuspendPrompt();
                ((AreaSelectContext *)sSceneContext)->unk_26 = 1;
            } else {
                state = 7;
                AreaSelect_TriggerConfirmBurst(v);
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            *(s32 *)sSceneContext = v;
            state = 7;
            AreaSelect_TriggerConfirmBurst(v);
            break;
        case -2:
            *(s32 *)sSceneContext = -1;
            state = 8;
            StageContext_SetClearColor(1);
            StageFade_StartFromTransparent(5);
            Audio_FadeOutAllForStage(0xF);
            break;
        }
        switch (state) {
        case 7:
            *countdown = -1;
            break;
        case 6:
            *countdown = 0x14;
            *activeBuffer = 1;
            break;
        }
        break;
    case 3:
        v = AreaSelect_UpdateBattleNowSubMenu();
        if (v != 0) {
            if (v == 1) {
                state = 4;
                sSceneExitTimer = 0;
            } else if (v == -1) {
                state = 2;
                sSceneExitTimer = 0;
                AreaSelect_SetMessageWindowAnimMode(4);
                sBattleNowMenuState = 0;
                AreaSelect_ClearCursorResult();
            }
        }
        break;
    case 4:
        v = AreaSelect_GetCursorResult();
        if (v == 0) {
            state = 7;
            AreaSelect_TriggerConfirmBurst(v);
        }
        if (state == 7) {
            *countdown = -1;
        }
        break;
    case 6:
        if (AreaSelect_PollSuspendPromptResult() != 0) {
            state = 7;
            sSceneExitTimer = 0;
            *countdown = -1;
        }
        break;
    case 7:
        if (AreaSelect_UpdateExitDelay() != 0) {
            state = 8;
            StageContext_SetClearColor(0xFFFF);
            StageFade_StartFromTransparent(5);
            record = sAreaConfigs + ((AreaSelectContext *)sSceneContext)->selectedArea * 52; // PORT: a pointer (was s32 arg0)
            if (((AreaSelectContext *)sSceneContext)->resumeSuspendFlag != 0) {
                Audio_FadeOutAllForStage(5);
            } else {
                switch ((s16)Port_ReadBE16(record)) { // PORT: sAreaConfigs is big-endian bytes
                case 1:
                    Audio_FadeOutAllForStage(5);
                    break;
                case 2:
                    Audio_FadeOutMusic(10);
                    break;
                }
            }
        }
        break;
    case 8:
        if (StageContext_GetFadeMode() == 1) {
            state = 9;
        }
        break;
    }
    return state;
}

extern u8 StageContext_GetFadeMode(void); extern void StageLoader_RunFrames(s32); extern void StageFade_StartFromOpaque(s32); extern void Game_ReadInputs(void); extern void AreaSelect_UpdateLandingEffects(void); extern void AreaSelect_UpdateSuspendPrompt(void); extern void AreaSelect_UpdateMessageWindowAnim(void); extern s32 AreaSelect_StepStateMachine(s32); extern void Save_SetOptions(void *); extern void Save_CommitTypedRecord(s32, s32); extern s32 sInitialRound2Toggle; extern u8 sOptionsSaveData[];
/* Runs the Mode Select main loop until state 9. On exit, persists any change to the Round 2 toggle bit back into the options save block (slot 0x14). */
void AreaSelect_RunMainLoop(void) {
    s32 temp_v0;
    s16 temp_v0_2;
    s32 var_s0;
    s32 var_s1;
    s32 new_var;

    var_s0 = 1;
    new_var = StageContext_GetFadeMode();
    if (new_var != 0) {
        var_s0 = 0;
        StageLoader_RunFrames(2);
        StageFade_StartFromOpaque(5);
    }
    var_s1 = 9;
    do {
        Game_ReadInputs();
        AreaSelect_UpdateLandingEffects();
        AreaSelect_UpdateSuspendPrompt();
        AreaSelect_UpdateMessageWindowAnim();
        AreaSelect_DrawScene();
        temp_v0 = AreaSelect_StepStateMachine(var_s0);
        var_s0 = temp_v0;
    } while (temp_v0 != var_s1);
    ;
    if (sInitialRound2Toggle != (*(s16 *)((AreaSelectContext *)sSceneContext)->outputCtx) /* PORT: typed (was a raw +0x20) */) {
        if ((*(s16 *)((AreaSelectContext *)sSceneContext)->outputCtx) /* PORT: typed (was a raw +0x20) */ == 0) {
            *((u16 *) (sOptionsSaveData + 2)) &= 0xFFFE;
        } else {
            *((u16 *) (sOptionsSaveData + 2)) |= 1;
        }
        Save_SetOptions((void *) sOptionsSaveData);
    }
    Save_CommitTypedRecord(0x14, 0);
}

