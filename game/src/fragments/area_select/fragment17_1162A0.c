#include "global.h"
#include "fragment17.h"
#include "port_endian.h" // PORT
#include "229E0.h" // PORT: S1_GraphNode
#include "enhancements/enhancements.h" // PORT
#include "mod_cups.h" // PORT
#include "language_rom.h" // PORT: Port_GameTextString

// PORT: for the Custom Cups text
extern void UiImageNode_DrawUnscaled(UiImageNode *node, s32 x, s32 y);
extern void func_800498C4(void);
extern void func_800496A4(s32, s32);
extern void func_8004972C(s32, s32, s32, s32);
extern void func_800497E4(s32, s32, s32, s32);
extern void func_800495BC(s32 arg0, s32 arg1, const char *arg2, ...);
extern void Font_EnableTwoCycleTexturing(void);
extern void Font_DisableTwoCycleTexturing(void);
extern void func_800499EC(void);
extern void* D_8220DA08; // PORT: declaration kept from the port branch (merge)


// Legacy D_8220EC40..D_8220EC4A views address this same loader-cleared state.
static F17FadeRenderState sFadeState;
// PORT: C-owned so it holds a host pointer (lifted, it was an s32): the geo layout root
void *D_82210578;
GfxImage *gFragment17PanelImages[3]; // PORT: see fragment17.h
// The constructor enumerates 100 rectangle names for each clipping buffer.

// func_8220AA54 initializes enabled in six consecutive 28-byte records.
// PORT: D_8220DEF4 is a view of the loaded image (fragment17.h)
// PORT: the transition record type (a second, shorter copy of it was here) is F17TransitionRecord in fragment17.h
// PORT: extern s16 D_822106CC, D_822106CE; (now fields of sTransitionRecord, fragment17.h)
extern void func_800226C0(s32);
// PORT: Vec3f_SetComponentsDuplicate is declared in 229E0.h
extern void func_800503A4(u8 *arg0);// PORT: as defined in game/src/4F800.c
/* mkdraft:Fragment17_InitFadeState begin */
// PORT: func_8004D690 is declared in port_types.h
extern u8 StageContext_GetFadeMode(void);

void Fragment17_InitFadeState(void) {
    s16 *alpha = &sFadeState.alpha;
    s16 *timer = &sFadeState.timer;
    _bzero((u8 *)&sFadeState, sizeof(sFadeState)); // PORT: was D_8220EC40 (lifted, an s32 resource word)
    sFadeState.resource = func_8004D690(7);
    sFadeState.countdown = -1;
    if (StageContext_GetFadeMode() == 0) {
        *alpha = 255;
        *timer = 5;
    } else {
        *alpha = 0;
        *timer = 0;
    }
}
/* mkdraft:Fragment17_InitFadeState end */

// Counts D_8220EC46 down by one per call and sets D_8220EC44, the env color alpha drawn by
// func_822069A4, to timer * 0xFF / 5. Returns that alpha; func_822085EC waits for 0.
s32 func_82206950(void) {
    s16 alpha;
    s16 *timer = &sFadeState.timer; // PORT: was D_8220EC46

    if (*timer > 0) {
        (*timer)--;
        alpha = (*timer * 0xFF) / 5;
    } else {
        alpha = 0;
    }
    sFadeState.alpha = alpha; // PORT: was D_8220EC44
    return alpha;
}

extern Gfx *D_800D0510;
void func_80046634(u8 *image); // PORT: as defined in game/src/44E70.c
void func_822069A4(void) {
    s16 *count_ptr = &sFadeState.alpha; // PORT: was D_8220EC44
    if (*count_ptr > 0) {
        gSPDisplayList(D_800D0510++, D_8220DBC8);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, *count_ptr);
        func_80046634(((Fragment17SlideState *)D_8220DA08)->unk_04); // PORT: was ((s32 *)D_8220DA08)[1] (truncated)
    }
}

/* mkdraft:func_82206A2C begin */
extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
extern void func_800468A0(u8 *arg0);
extern void func_81600F0C(void *, s32, s32, s32, s32);


void func_82206A2C(void) {
    // PORT: reads sFadeState by fields (was D_8220EC40 + N64 offsets, the resource word truncated)
    F17FadeRenderState *fade = &sFadeState;
    F17FadeClipBuffer *buffer = &fade->buffers[fade->active_buffer];
    s32 i;

    if (fade->countdown != 0) {
        func_800468A0(fade->resource);
    } else {
        for (i = 0; i < buffer->count; i++) {
            F17FadeClipRectangle *rect = &buffer->rectangles[i];
            Gfx_SetScissorRect(&D_800D0510, rect->x, rect->y, rect->width, rect->height);
            func_81600F0C(fade->resource, rect->x, rect->y, rect->width, rect->height);
        }
        Gfx_SetScissorRect(&D_800D0510, 0, 0, 640, 480);
    }
    if (fade->countdown > 0) {
        fade->countdown--;
    }
}
/* mkdraft:func_82206A2C end */

s32 func_82206B64(s32 arg0) {
    return (0x800 / arg0) & ~1;
}

// PORT: Gfx_AllocDisplayList is declared in port_types.h
extern void Gfx_SetVertexAttributes(Vtx *, s16, s16, s16, s16, s16, u8, u8, u8, u8);
extern void func_800459AC(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
void func_82206BA4(s32 x, s32 y, s32 width, s32 remaining_height, u8 *image,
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
        gSPDisplayList(D_800D0510++, D_8220DA20);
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
            func_800459AC((u8 *)strip_image, format, size, width, strip_height, swapped,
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

s32 func_82206EB8(s32 mode, void *node) {
    s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14 /* PORT: typed */;
    f32 amplitude;

    switch (mode) {
    case 0: {
        s16 *entry = (s16 *)((u8 *)D_8220DA6C + (index << 2));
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
        ((S1_unk_D_86002F58_004_000 *)node)->unk_01E.z = amplitude * D_80087E50[((u16)D_8220DA40) >> 4];
        break;
    }
    return 0;
}

// PORT: func_8004C990 is declared in port_types.h
extern u8 *func_8004CA60(u8 *);
extern void func_82206BA4(s32, s32, s32, s32, u8 *, s32, s32, s32, s32, s32);
extern void GeoRender_ApplyMaterialState(void);
extern Fragment17TextureRecord D_8220F290[];

s32 func_82206FBC(s32 mode, void *node)
{
  s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14; // PORT: typed (the geo command's parameter word)
  Fragment17TextureRecord *record = &D_8220F290[index];
  s32 offset = index * 4;
  s16 asset = ((s16 *) (((u8 *)D_8220DA5A) + offset))[0];
  Fragment17TextureHeader *texture;
  s16 y;
  switch (mode)
  {
    case 0:
      if (asset < 0)
    {
      record = &D_8220F290[index];
      record->texture = (Fragment17TextureHeader *) func_8004C990(0, 0);
      record->tile_height = 5;
      record->tile_count = 1;
    }
    else
    {
      record = &D_8220F290[index];
      record->texture = (Fragment17TextureHeader *) func_8004C990(1, asset);
      record->tile_height = func_82206B64(record->texture->width);
      record->tile_count = func_822047BC(record->texture->height, record->tile_height);
    }
      break;

    case 5:
      record = &D_8220F290[index];
      // FAKE: two empty blocks with no effect on the result; they change how IDO
      // schedules the record and texture loads that follow.
      if (1) { } if (1) { }
      texture = record->texture;
      switch (index)
    {
      case 3:

      case 4:
      {
        s16 amount = D_80087E50[((u16) D_8220DA40) >> 4] * 12.0f;
        if (amount >= 3)
        {
          amount = 2;
        }
        y = ((s16 *) (((u8 *)D_8220DA80) + offset))[1] + amount;
        break;
      }

      default:
        y = ((s16 *) (((u8 *)D_8220DA80) + offset))[1];
        break;

    }

      func_82206BA4(((s16 *) (((u8 *)D_8220DA80) + offset))[0], y, texture->width, texture->height, func_8004CA60((u8 *) texture), texture->format, texture->size, record->tile_height, record->tile_count, 1);
      GeoRender_ApplyMaterialState();
      break;

  }

  return 0;
}

s32 func_822071E8(s32 arg0, void *arg1)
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
      entry = (s16 *) (((u8 *) D_8220DAB8) + (temp_v1 << 2));
      Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)arg1)->unk_024, /* PORT: typed */ ((f32) entry[0]) - 320.0f, 240.0f - ((f32) entry[1]), -579.0f);
      break;
    }

    case 2:
      angle = D_8220DA94;
      ;
      ((S1_unk_D_86002F58_004_000 *)arg1)->unk_01E.z = (s16) (D_80087E50[((u16) D_8220DA94) >> 4] * 6144.0f);
      if (temp_v1 >= 2)
    {
      ((S1_unk_D_86002F58_004_000 *)arg1)->unk_01E.z = -(((S1_unk_D_86002F58_004_000 *)arg1)->unk_01E.z);
    }
      break;

  }

  return 0;
}

extern Fragment17TextureRecord D_8220F9D8[];
extern Fragment17TextureRecord D_8220FFA8[];

s32 func_822072D0(s32 mode, void *node) {
    s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14 /* PORT: typed */;
    s32 offset = index * 4;
    s32 asset = *(s16 *)((u8 *)D_8220DAAA + offset);
    Fragment17TextureRecord *record;
    Fragment17TextureHeader *texture;
    u8 *pixels;

    switch (mode) {
    case 0:
        record = &D_8220F9D8[index];
        record->texture = (Fragment17TextureHeader *)func_8004C990(1, asset);
        record->tile_height = func_82206B64(record->texture->width);
        record->tile_count = func_822047BC(record->texture->height, record->tile_height);
        break;
    case 5:
        record = &D_8220F9D8[index];
        texture = record->texture;
        pixels = func_8004CA60((u8 *)texture);
        func_82206BA4(((s16 *)((u8 *)D_8220DAC8 + offset))[0],
                     ((s16 *)((u8 *)D_8220DAC8 + offset))[1],
                     texture->width, texture->height, pixels, texture->format,
                     texture->size, record->tile_height, record->tile_count, 1);
        GeoRender_ApplyMaterialState();
        break;
    }
    return 0;
}


s32 func_82207414(s32 mode, void *node) {
    s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14 /* PORT: typed */;
    s16 offset;

    switch (mode) {
    case 0: {
        s16 *entry = (s16 *)((u8 *)D_8220DAFC + (index << 2));
        Vec3f_SetComponentsDuplicate((f32 *)&((S1_unk_D_86002F58_004_000 *)node)->unk_024.x,
            (f32)entry[0] - 320.0f, 240.0f - (f32)entry[1], -579.0f);
        break;
    }
    case 2:
        switch (index) {
        case 0:
        case 2:
            offset = ((D_80087E50[((u16)D_8220DAD8) >> 4] + 1.0) * 10.0) * 0.5;
            if (index >= 2) {
                offset = -offset;
            }
            ((S1_unk_D_86002F58_004_000 *)node)->unk_024.x =
                (*(s16 *)((u8 *)D_8220DAFC + index * 4) + offset) - 320.0f;
            break;
        case 1:
        case 3:
            ((S1_unk_D_86002F58_004_000 *)node)->unk_01E.z = D_80087E50[((u16)D_8220DAD8) >> 4] * 6144.0f;
            if (index >= 2) {
                ((S1_unk_D_86002F58_004_000 *)node)->unk_01E.z = -((S1_unk_D_86002F58_004_000 *)node)->unk_01E.z;
            }
            break;
        }
        break;
    }
    return 0;
}

s32 func_822075D0(s32 mode, void *node) {
    s32 index = (s32)(intptr_t)((S1_GraphNode *)node)->unk_14 /* PORT: typed */;
    s32 offset = index * 4;
    s32 asset = *(s16 *)((u8 *)D_8220DAEE + offset);
    Fragment17TextureRecord *record;
    Fragment17TextureHeader *texture;
    u8 *pixels;

    switch (mode) {
    case 0:
        record = &D_8220FFA8[index];
        record->texture = (Fragment17TextureHeader *)func_8004C990(1, asset);
        record->tile_height = func_82206B64(record->texture->width);
        record->tile_count = func_822047BC(record->texture->height, record->tile_height);
        break;
    case 5:
        record = &D_8220FFA8[index];
        texture = record->texture;
        pixels = func_8004CA60((u8 *)texture);
        func_82206BA4(((s16 *)((u8 *)D_8220DB0C + offset))[0],
                     ((s16 *)((u8 *)D_8220DB0C + offset))[1],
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
// PORT: func_8003F018 is declared in port_types.h
// PORT: func_80037E3C is declared in 229E0.h
extern void func_8003F114(u8 *, s16, s16, void *);

void func_82207714(s32 arg0) {
    struct S1_MemoryBlock *pool;
    Fragment17TextureRecord *record;
    Fragment17TextureRecord *entry;
    s32 index;

    pool = (struct S1_MemoryBlock *)MainPool_AllocState(main_pool_get_available(), 0);
    D_82210578 = process_geo_layout(pool, D_8220DB1C);
    for (index = 0; index < 5; index++) {
        entry = &D_8220F290[index];
        entry->layout = process_geo_layout(pool, D_8220DA44[index]);
    }
    for (index = 0; index < 4; index++) {
        entry = &D_8220F9D8[index];
        entry->layout = process_geo_layout(pool, D_8220DA98[index]);
    }
    for (index = 0; index < 4; index++) {
        entry = &D_8220FFA8[index];
        entry->layout = process_geo_layout(pool, D_8220DADC[index]);
    }
    MainPool_FinalizeAllocation(pool);
    for (index = 0; index < 5; index++) {
        record = &D_8220F290[index];
        func_8003F018(&record->model);
        func_80037E3C(&record->model, func_82206EB8, (void *)index);
        func_8003F114(&record->model, 0, -1, record->layout);
    }
    for (index = 0; index < 4; index++) {
        record = &D_8220F9D8[index];
        func_8003F018(&record->model);
        func_80037E3C(&record->model, func_822071E8, (void *)index);
        func_8003F114(&record->model, 0, -1, record->layout);
    }
    for (index = 0; index < 4; index++) {
        record = &D_8220FFA8[index];
        func_8003F018(&record->model);
        func_80037E3C(&record->model, func_82207414, (void *)index);
        func_8003F114(&record->model, 0, -1, record->layout);
    }
}


extern void func_8005487C(u8 *);
extern void func_82206854(s32, s32, s32);
extern s32 func_800562B8(s32);
extern void Fragment17_InitFadeState(void);
// PORT: func_800071A4 is declared in port_types.h
extern void *func_8005049C(void *, s32); // PORT: void * where the definition takes a pointer
extern void func_8005053C(void *arg0, u8 *arg1);// PORT: as defined in game/src/4F800.c
extern void func_80050578(void *, void *); // PORT: the second argument is a pointer (unk_func_800505AC *)
extern void func_8004C8C0(s32);
extern void ModelRenderer_InitDisplayRoots(void);
extern void func_82207714(s32);
extern void func_8220AA54(s32, s32);
extern void func_8220AD38(s32, void *);
extern void func_8220AD70(s32, void *);
extern void func_8220ADA8(s32, void *);
extern void func_8220BF68(void *); // PORT: a pointer (was s32)
extern s32 func_82205A14(s32, void *);
extern s32 func_82205A48(s32, void *);
extern s32 func_82205A8C(s32, void *);
extern s32 Fragment17_OptionColorCallback(s32, void *);
extern s32 func_82205C14(s32, void *);
extern s32 func_82205CE8(s32, void *);
extern s32 func_82205D78(s32, void *);
extern s32 func_82205E04(s32, void *);
extern s32 func_822061A8(s32, void *);
extern s32 func_82206304(s32, u8 *);
extern s32 func_822064DC(s32, void *);
extern s32 D_8220DA0C;
extern u8 D_8220EC28[];


// Defined in src/fragments/17/fragment17_113A60.c.

// PORT: the three UI trees built below; C-owned so each holds a host pointer (lifted, they were adjacent s32 words)
struct UiNode *D_8220DA14;
struct UiNode *D_8220DA18;
struct UiNode *D_8220DA1C;

// PORT: Custom Cups (src/port/mod_cup_game.c) has the round switch's place above OPTIONS, with the switch's arrow turned
// around for C-Left. The switch (its arrow 'c_r_' and text 'st_m') is above the Slowking doll's head
static UiImageNode sCustomCupsArrow;
static UiTextNode sCustomCupsText;

static void Fragment17_PlaceRoundSwitch(void) {
    UiImageNode *arrow = UI_IMAGE(func_8005049C(D_8220DA14, 0x635F725F));
    UiTextNode *text = UI_TEXT(func_8005049C(D_8220DA14, 0x73745F6D));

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
    func_800498C4();
    func_800496A4(text->font, 0);
    func_8004972C(text->color[0], text->color[1], text->color[2], text->color[3]);
    Font_EnableTwoCycleTexturing();
    func_800497E4(text->color2[0], text->color2[1], text->color2[2], text->color2[3]);
    func_800495BC(text->node.x, text->node.y, "%s", Port_GameTextString("PORT_CUPS_TITLE"));
    Font_DisableTwoCycleTexturing();
    func_800499EC();
}

void func_8220792C(void *arg0, s32 arg1) {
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

    temp_s0 = ((Fragment17SlideState *)arg0)->unk_20; // PORT: typed (was a raw +0x20)
    D_8220DA08 = arg0;
    func_8005487C(D_8220EC28);
    // PORT: the second argument is the scene's "show the MOBILE STADIUM plate" flag (D_8220EB90; the US build passes 0 and the plate
    // "comi" with its US text "MOBILE STADIUM" stays hidden, so the entry had a cursor but no visible name)
    func_82206854(arg1, Port_Enh_MobileStadiumEnabled(), 0);
    D_8220EC38 = 0;
    D_8220DA10 = func_800562B8(0);
    if ((*(u16 *)((u8 *)(D_8220EC28) + 2)) & 1) {
        (*(s16 *)((u8 *)(temp_s0) + 0)) = 1;
    } else {
        (*(s16 *)((u8 *)(temp_s0) + 0)) = 0;
    }
    D_8220DA0C = (s32) (*(s16 *)((u8 *)(temp_s0) + 0));
    (*(s16 *)((u8 *)(temp_s0) + 2)) = 0;
    (*(s16 *)((u8 *)(temp_s0) + 4)) = 0;
    (((Fragment17SlideState *)D_8220DA08)->unk_00) = -1;
    Fragment17_InitFadeState();
    var_s2_2 = (u8 *)&D_8220EB98, var_s2 = D_8220EBE0;
    do {
        temp_s0_2 = var_s2_2;
        gFragment17PanelImages[(temp_s0_2 - (u8 *)&D_8220EB98) / 0x18] = func_800071A4(0, 2, 0x20, 0x20, 1); // PORT: was the word at +4
        (*(f32 *)((u8 *)(temp_s0_2) + 0xC)) = 0.0f;
        (*(f32 *)((u8 *)(temp_s0_2) + 8)) = 0.0f;
        (*(f32 *)((u8 *)(temp_s0_2) + 0x14)) = 0.0f;
        (*(f32 *)((u8 *)(temp_s0_2) + 0x10)) = 0.0f;
        var_s2_2 += 0x18;
    } while (var_s2_2 < var_s2); // PORT: pointer compare (was u32)
    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    D_8220DA14 = func_8004EB58(temp_v0, (((Fragment17SlideState *)D_8220DA08)->unk_10));
    D_8220DA18 = func_8004EB58(temp_v0, (((Fragment17SlideState *)D_8220DA08)->unk_14));
    D_8220DA1C = func_8004EB58(temp_v0, (((Fragment17SlideState *)D_8220DA08)->unk_18));
    MainPool_FinalizeAllocation((struct S1_MemoryBlock *) temp_v0);
    for (var_s1 = 0; var_s1 < 3; var_s1++) {
        func_8004E308(func_8005049C(D_8220DA14, var_s1 + 0x47544530), func_82205F2C, var_s1);
    }
    func_8004E308(func_8005049C(D_8220DA14, 0x6572616E), func_82205A14, 0);
    func_8004E308(func_8005049C(D_8220DA14, 0x635F725F), func_82205A48, 0);
    func_8004E308(func_8005049C(D_8220DA14, 0x73745F6D), func_82205A8C, 0);
    Fragment17_PlaceRoundSwitch(); // PORT
    func_8004E308(func_8005049C(D_8220DA14, 0x66757369), func_82205E04, 3);
    func_8004E308(func_8005049C(D_8220DA14, 0x6F70746E), func_82205E04, 4);
    func_8004E308(func_8005049C(D_8220DA14, 0x636F6D69), func_82205E04, 5);
    func_8004E308(func_8005049C(D_8220DA14, 0x66755F6D), Fragment17_OptionColorCallback, 3);
    func_8004E308(func_8005049C(D_8220DA14, 0x6F705F6D), Fragment17_OptionColorCallback, 4);
    func_8004E308(func_8005049C(D_8220DA14, 0x636F5F6D), Fragment17_OptionColorCallback, 5);
    func_8004E308(func_8005049C(D_8220DA14, 0x63617274), (s32 (*)(s32, void *)) func_822067C4, 0);
    func_8004E308(func_8005049C(D_8220DA14, 0x6D6F5F6C), func_82206804, 0);
    func_8004E308(D_8220DA18, func_82205C14, 0);
    func_8004E308(func_8005049C(D_8220DA18, 0x4D57494E), func_82205CE8, 0);
    func_8004E308(func_8005049C(D_8220DA18, 0x4D534731), func_82205D78, 0);
    for (var_s1 = 0; var_s1 != 2; var_s1++) {
        func_8004E308(func_8005049C(D_8220DA1C, var_s1 + 0x736C6630), func_82206124, var_s1);
    }
    func_8004E308(func_8005049C(D_8220DA1C, 0x31703170), func_822061A8, 0);
    func_8004E308(func_8005049C(D_8220DA1C, 0x32703270), func_822061A8, 1);
    func_8004E308(func_8005049C(D_8220DA1C, 0x796F7761), func_82206304, 0);
    func_8004E308(func_8005049C(D_8220DA1C, 0x66757475), func_82206304, 1);
    func_8004E308(func_8005049C(D_8220DA1C, 0x7475796F), func_82206304, 2);
    node = func_8005049C(D_8220DA1C, 0x31705F6D);
    func_8004E308(node, func_82206400, 0);
    func_8005053C(node, (u8 *)&gFragment17ImageCursors[0]); // PORT: was D_822105A0
    func_80050578(node, &D_8220DB8C);
    node = func_8005049C(D_8220DA1C, 0x3270306D);
    func_8004E308(node, func_82206400, 1);
    func_8005053C(node, (u8 *)&gFragment17ImageCursors[1]); // PORT: was D_822105AC
    func_80050578(node, &D_8220DB8C);
    node = func_8005049C(D_8220DA1C, 0x3270316D);
    func_8004E308(node, func_82206400, 1);
    func_8005053C(node, (u8 *)&gFragment17ImageCursors[2]); // PORT: was D_822105B8
    func_80050578(node, &D_8220DB8C);
    node = func_8005049C(D_8220DA1C, 0x6D615F30);
    func_8004E308(node, func_822064DC, 0);
    func_8005053C(node, (u8 *)&gFragment17ImageCursors[3]); // PORT: was D_822105C4
    func_80050578(node, &D_8220DB8C);
    node = func_8005049C(D_8220DA1C, 0x6D615F31);
    func_8004E308(node, func_822064DC, 1);
    func_8005053C(node, (u8 *)&gFragment17ImageCursors[4]); // PORT: was D_822105D0
    func_80050578(node, &D_8220DB8C);
    node = func_8005049C(D_8220DA1C, 0x6D615F32);
    func_8004E308(node, func_822064DC, 2);
    func_8005053C(node, (u8 *)&gFragment17ImageCursors[5]); // PORT: was D_822105DC
    func_80050578(node, &D_8220DB8C);
    // PORT: fills sFadeState.buffers by fields (was D_8220EC28 + 0x18 .. D_8220F284 in lifted storage, which
    // func_82206A2C no longer reads). Buffer 0 takes the rectangles of the nodes "WP00".."WP99", buffer 1 "CH00".."CH99".
    {
        s32 b;
        for (b = 0; b < 2; b++) {
            F17FadeClipBuffer *buffer = &sFadeState.buffers[b];
            buffer->count = 0;
            for (var_s1 = 0; var_s1 != 0x64; var_s1++) {
                tag = (b == 0) ? 0x57503030 : 0x43483030;
                sprintf(sp5C, "%02d", var_s1);
                digits = (sp5C[0] << 8) | sp5C[1];
                tag = (tag & 0xFFFF0000) | (digits & 0xFFFF);
                node = func_8005049C(D_8220DA14, tag);
                if (node != 0) {
                    F17FadeClipRectangle *rect = &buffer->rectangles[buffer->count];
                    rect->x = ((UiNode *)node)->x;
                    rect->y = ((UiNode *)node)->y;
                    rect->width = ((UiNode *)node)->width;
                    rect->height = ((UiNode *)node)->height;
                    buffer->count++;
                }
            }
        }
    }
    func_8004C8C0(1);
    func_8004C8C0(0);
    func_8004C8C0(8);
    func_8004C8C0(9);
    func_8004C8C0(2);
    func_8004C8C0(3);
    func_8004C8C0(0xC5);
    func_8004C8C0(0xC6);
    func_8004C8C0(0x93);
    ModelRenderer_InitDisplayRoots();
    func_82207714(arg1);
    func_8220AA54(arg1, Port_Enh_MobileStadiumEnabled()); // PORT: the MOBILE STADIUM entry (cut from the US version)
    node = func_8005049C(D_8220DA14, 0x6B6E5F74);
    if (node != 0) {
        func_8220AD70(0, sp80);
        sp80[0] = (((UiNode *)node)->x) - sp80[0];
        sp80[1] = (((UiNode *)node)->y) - sp80[1];
        func_8220ADA8(0, sp80);
    }
    node = func_8005049C(D_8220DA14, 0x6B6E5F77);
    if (node != 0) {
        func_8220AD70(1, sp80);
        sp80[0] = (((UiNode *)node)->x) - sp80[0];
        sp80[1] = (((UiNode *)node)->y) - sp80[1];
        func_8220ADA8(1, sp80);
    }
    node = func_8005049C(D_8220DA14, 0x6B6E5F65);
    if (node != 0) {
        func_8220AD70(2, sp80);
        sp80[0] = (((UiNode *)node)->x) - sp80[0];
        sp80[1] = (((UiNode *)node)->y) - sp80[1];
        func_8220ADA8(2, sp80);
    }
    node = func_8005049C(D_8220DA14, 0x6D745F66);
    if (node != 0) {
        sp80[0] = (((UiNode *)node)->x);
        sp80[1] = (((UiNode *)node)->y);
        func_8220AD38(3, sp80);
        node = func_8005049C(D_8220DA14, 0x6B6E5F66);
        if (node != 0) {
            sp80[0] = (((UiNode *)node)->x) - sp80[0];
            sp80[1] = (((UiNode *)node)->y) - sp80[1];
            func_8220ADA8(3, sp80);
        }
    }
    node = func_8005049C(D_8220DA14, 0x6D745F6F);
    if (node != 0) {
        sp80[0] = (((UiNode *)node)->x);
        sp80[1] = (((UiNode *)node)->y);
        func_8220AD38(4, sp80);
        node = func_8005049C(D_8220DA14, 0x6B6E5F6F);
        if (node != 0) {
            sp80[0] = (((UiNode *)node)->x) - sp80[0];
            sp80[1] = (((UiNode *)node)->y) - sp80[1];
            func_8220ADA8(4, sp80);
        }
    }
    node = func_8005049C(D_8220DA14, 0x6D745F63);
    if (node != 0) {
        sp80[0] = (((UiNode *)node)->x);
        sp80[1] = (((UiNode *)node)->y);
        func_8220AD38(5, sp80);
        node = func_8005049C(D_8220DA14, 0x6B6E5F63);
        if (node != 0) {
            sp80[0] = (((UiNode *)node)->x) - sp80[0];
            sp80[1] = (((UiNode *)node)->y) - sp80[1];
            func_8220ADA8(5, sp80);
        }
    }
    func_822040A0(func_8005049C(D_8220DA18, 0x4D57494E));
    func_8220B770();
    func_8220B900();
    func_8220BF68((((Fragment17SlideState *)D_8220DA08)->unk_20) + 8);
}

/* mkdraft:func_822083C4 begin */
// PORT: func_8004C874 is declared in port_types.h
extern void func_800498C4(void);
extern void func_800496A4(s32, s32);
extern void func_8004972C(s32, s32, s32, s32);
extern void func_800497E4(s32, s32, s32, s32);
extern u8 func_80050518(u8);
extern void func_800495BC(s32 arg0, s32 arg1, const char *arg2, ...); // PORT: variadic as defined (Apple arm64 passes variadic arguments on the stack)
extern void func_800495F8(s32, s32, s32, const char *, ...);
extern void Font_EnableTwoCycleTexturing(void);
extern void Font_DisableTwoCycleTexturing(void);
extern void func_800499EC(void);

void func_822083C4(void) {
    // PORT: reads the "eran" text node (func_82205A14) by UiTextNode fields; at the N64 offsets the host node
    // gave a wrong archive/entry pair ("BULBASAUR" in place of "Please Select") and wrong colours.
    UiTextNode *obj = (UiTextNode *)D_8220EB88;
    const char *result;
    s32 same;

    result = func_8004C874(obj->archive, obj->entry);
    same = 0;
    func_800498C4();
    func_800496A4(obj->font, 0);
    func_8004972C(obj->color[0], obj->color[1], obj->color[2], obj->color[3]);
    if (UiColor_Get(obj->color2) != UiColor_Get(obj->color)) {
        same = 1;
        Font_EnableTwoCycleTexturing();
        func_800497E4(obj->color2[0], obj->color2[1], obj->color2[2], obj->color2[3]);
    }

    if (result) {
        switch (func_80050518(obj->align)) {
            case 2:
                func_800495BC(obj->node.x, obj->node.y, result);
                break;
            case 0:
                func_800495F8(obj->node.x, obj->node.y, 1, result);
                break;
            case 1:
                func_800495F8(obj->node.x, obj->node.y, 2, result);
                break;
        }
    }
    if (same) {
        Font_DisableTwoCycleTexturing();
    }
    func_800496A4(8, 0);
    func_8004972C(0, 0xFF, 0xFF, 0xFF);
    func_800499EC();
}
/* mkdraft:func_822083C4 end */

extern void func_80008648();
extern void BgStage_DrawFrame();
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void func_822069A4();
extern void func_82206A2C();
extern void func_822083C4();
extern void func_8220B478();
extern void func_8220B984();
extern void func_8220D560();
void func_82208518(void) {
    BgStage_DrawFrame();
    func_82206A2C();
    func_800503A4(D_8220DA14);
    Fragment17_DrawCustomCups(); // PORT
    Geo_RenderRootNode(D_82210578);
    func_822069A4();
    func_82204444();
    func_8220B984();
    func_8220B478();
    func_822083C4();
    func_800503A4((((Fragment17SlideState *)D_8220DA08)->unk_1C));
    func_8220D560();
    if (D_8220EB82 & 1) {
        D_8220DA40 += 0x200;
        D_8220DA94 += 0x400;
        D_8220DAD8 += 0x400;
    }
    func_80008648();
}

extern s32 func_8220ADE0(s32);

s32 func_822085EC(void) {
    s32 var_v0 = 0;

    // PORT: the scene record by symbol (was D_8220EB80 + 0x14, past the end of the host block it is lifted in)
    if (func_82206950() == 0) {
        var_v0 = 1;
        D_8220EB82 |= 1;
        func_8220AC38();
        if (D_8220EB94 != 0) {
            func_82204744();
        }
        if ((D_8220EB80[0] == -1) || (func_8220ADE0(D_8220EB80[0]) != 0)) {
            func_800226C0(52);
        }
    }
    return var_v0;
}

/* mkdraft:func_82208678 begin */
extern u8 func_800060E8(void);
extern void *D_80087200;

// Selection update for the two modes of this fragment's menu, dispatched on D_8220EC38.
// Mode 1 clamps the s16 cursor at node + 0x2, mode 2 the one at node + 0x4, where "node" is
// the object at D_8220DA08 + 0x20. Every test reads the input halfword at D_80087200 + 8
// afresh; the pointer itself is re-materialized after each func_800226C0 call. flags[] holds
// whether
// bit 0 and bit 1 of func_800060E8's low byte are set, i.e. whether cursor entry 0 or 1 may
// be confirmed. Confirming cursor 0 in mode 1 switches to mode 2 (D_8220EC38 = 2) with that
// mode's cursor set to 1; bit 0x4000 in mode 2 switches back to mode 1. Returns 1 when a
// confirmation was accepted (func_8220AC64 is then called for its switch side effects) and
// -1 when bit 0x4000 was seen in mode 1.


s32 func_82208678(void) {
    s32 old_cursor;
    s32 result = 0;
    s32 i;
    u8 *node;
    s32 flags[2];
    u8 mask;

    node = ((Fragment17SlideState *)D_8220DA08)->unk_20;
    mask = func_800060E8();
    for (i = 0; i < 2; i++) {
        flags[i] = (mask & (1 << i)) != 0;
    }
    switch (D_8220EC38) {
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
            func_800226C0(1);
        }
        if (*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) {
            if (flags[*(s16 *)(node + 2)] != 0) {
                if (*(s16 *)(node + 2) == 0) {
                    D_8220EC38 = 2;
                    *(s16 *)(node + 4) = 1;
                    func_800226C0(144);
                } else {
                    result = 1;
                }
            } else {
                func_800226C0(5);
            }
        } else if (*(u16 *)((u8 *)D_80087200 + 8) & 0x4000) {
            result = -1;
            func_800226C0(3);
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
            func_800226C0(1);
        }
        if (*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) {
            result = 1;
        } else if (*(u16 *)((u8 *)D_80087200 + 8) & 0x4000) {
            D_8220EC38 = 1;
            func_800226C0(3);
        }
        break;
    }
    if (result == 1) {
        func_8220AC64();
    }
    return result;
}
/* mkdraft:func_82208678 end */

s32 func_822088FC(void) { s32 result = 0; s32 value = func_8220D670(); if (value != -1) { result = 1; if (value == 0) { ((Fragment17SlideState *)D_8220DA08)->unk_24 = 0; } else { ((Fragment17SlideState *)D_8220DA08)->unk_24 = 1; } } return result; }

extern void func_8220B7A0(s32, s32, u8 *, u8 *);
void func_82208954(s32 arg0) {
    s16 coords[2];
    s32 pad[2];
    u8 *record;

    record = D_8220D8D0 + arg0 * 0x34;
    D_8220EB84 = 0;
    if ((s16)Port_ReadBE16(record + 4) /* PORT: BE */ != 0) {
        func_8220AD1C(coords);
        func_8220B7A0(coords[0], coords[1], record + 0x24, record + 0x27);
    }
}

s32 func_822089C0(void) { s32 result = 0; s32 limit; if (func_8220D67C()) limit = 15; else limit = 30; D_8220EB80[2] = D_8220EB80[2] + 1; if (D_8220EB80[2] >= limit) result = 1; return result; }

extern void func_800226C0(s32);
extern void func_82204430(s32);
extern s32 func_80054E10(u16 *arg0);// PORT: as defined in game/src/517E0.c
extern void func_80035424(s32);
extern void func_800225C4(s32);
extern void StageContext_SetClearColor(u16);
extern s32 StageFade_StartFromTransparent(s32);
extern void func_82208954(s32);
s32 func_82208A1C(s32 arg0) {
    s32 state = arg0;
    u8 *record; // PORT
    s32 v;
    s16 *countdown = &sFadeState.countdown;
    s16 *activeBuffer = &sFadeState.active_buffer;

    switch (state) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            state = 1;
        }
        break;
    case 1:
        if (func_822085EC() != 0) {
            state = 2;
            *countdown = 2;
        }
        break;
    case 2:
        guRandom();
        if (func_8220AE10() != 0 && D_8220DA10 != 0 && (*(u16 *)((u8 *)D_80087200 + 8) & 1)) {
            s16 *p = ((Fragment17SlideState *)D_8220DA08)->unk_20;
            *p ^= 1;
            func_800226C0(0x12);
        }
        if (func_8220AE10() != 0 && (*(u16 *)((u8 *)D_80087200 + 8) & 2)) { // PORT: C-Left: the custom cups
            Port_ModCups_Request();
            func_800226C0(2);
            *(s32 *)D_8220DA08 = -1;
            state = 8;
            StageContext_SetClearColor(1);
            StageFade_StartFromTransparent(5);
            func_80035424(0xF);
            break;
        }
        v = func_8220AD04();
        switch (v) {
        case 0:
            *(s32 *)D_8220DA08 = v;
            state = 3;
            D_8220EB84 = 0;
            func_82204430(3);
            D_8220EC38 = 1;
            break;
        case 1:
            *(s32 *)D_8220DA08 = v;
            if (func_80054E10(((Fragment17SlideState *)D_8220DA08)->unk_20 + 8) != 0) {
                state = 6;
                func_8220D630();
                ((Fragment17SlideState *)D_8220DA08)->unk_26 = 1;
            } else {
                state = 7;
                func_82208954(v);
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            *(s32 *)D_8220DA08 = v;
            state = 7;
            func_82208954(v);
            break;
        case -2:
            *(s32 *)D_8220DA08 = -1;
            state = 8;
            StageContext_SetClearColor(1);
            StageFade_StartFromTransparent(5);
            func_80035424(0xF);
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
        v = func_82208678();
        if (v != 0) {
            if (v == 1) {
                state = 4;
                D_8220EB84 = 0;
            } else if (v == -1) {
                state = 2;
                D_8220EB84 = 0;
                func_82204430(4);
                D_8220EC38 = 0;
                func_8220ACF4();
            }
        }
        break;
    case 4:
        v = func_8220AD04();
        if (v == 0) {
            state = 7;
            func_82208954(v);
        }
        if (state == 7) {
            *countdown = -1;
        }
        break;
    case 6:
        if (func_822088FC() != 0) {
            state = 7;
            D_8220EB84 = 0;
            *countdown = -1;
        }
        break;
    case 7:
        if (func_822089C0() != 0) {
            state = 8;
            StageContext_SetClearColor(0xFFFF);
            StageFade_StartFromTransparent(5);
            record = D_8220D8D0 + ((Fragment17SlideState *)D_8220DA08)->unk_00 * 52; // PORT: a pointer (was s32 arg0)
            if (((Fragment17SlideState *)D_8220DA08)->unk_24 != 0) {
                func_80035424(5);
            } else {
                switch ((s16)Port_ReadBE16(record)) { // PORT: D_8220D8D0 is big-endian bytes
                case 1:
                    func_80035424(5);
                    break;
                case 2:
                    func_800225C4(10);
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


extern u8 StageContext_GetFadeMode(void); extern void func_800086A4(s32); extern void StageFade_StartFromOpaque(s32); extern void func_80064D28(void); extern void func_8220B930(void); extern void func_8220C340(void); extern void func_82204148(void); extern s32 func_82208A1C(s32); extern void func_800548C4(void *); extern void func_80051D64(s32, s32); extern s32 D_8220DA0C; extern u8 D_8220EC28[];
void func_82208DCC(void) {
    s32 temp_v0;
    s16 temp_v0_2;
    s32 var_s0;
    s32 var_s1;
    s32 new_var;

    var_s0 = 1;
    new_var = StageContext_GetFadeMode();
    if (new_var != 0) {
        var_s0 = 0;
        func_800086A4(2);
        StageFade_StartFromOpaque(5);
    }
    var_s1 = 9;
    do {
        func_80064D28();
        func_8220B930();
        func_8220C340();
        func_82204148();
        func_82208518();
        temp_v0 = func_82208A1C(var_s0);
        var_s0 = temp_v0;
    } while (temp_v0 != var_s1);
    ;
    if (D_8220DA0C != (*(s16 *)((Fragment17SlideState *)D_8220DA08)->unk_20) /* PORT: typed (was a raw +0x20) */) {
        if ((*(s16 *)((Fragment17SlideState *)D_8220DA08)->unk_20) /* PORT: typed (was a raw +0x20) */ == 0) {
            *((u16 *) (D_8220EC28 + 2)) &= 0xFFFE;
        } else {
            *((u16 *) (D_8220EC28 + 2)) |= 1;
        }
        func_800548C4((void *) D_8220EC28);
    }
    func_80051D64(0x14, 0);
}

