#include "global.h"
#include "fragment17.h"
#include "44E70.h"
#include "6AA80.h"
#include "audio_cue_dispatch.h"
#include "4AC10.h"
#include "4CC20.h"
#include "controller.h"
extern void _bzero(s32 *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 func_8004C4B0(s32);



// PORT: C-owned "Suspended battle data will be deleted. Is this OK?" prompt (was the lifted sSuspendPrompt..D_82210C70).
// The decomp's file-static AreaSelectSuspendPromptHeader is sSuspendPromptFsmState..sSuspendPromptActivePanel (AreaSelect_InitSuspendPrompt stores to 0x82210C32..36), and the
// panels at sSuspendPanels are walked as &sSuspendPrompt + 0x14, past the end of the lifted block that held sSuspendPrompt. One
// typed owner keeps the N64 offsets the raw record accesses use. The N64 loader clears this bss on every fragment
// load; AreaSelect_InitSuspendPrompt (once per main-menu entry) clears it here.
static Fragment17SuspendPrompt sSuspendPromptRecord;


extern AreaSelectLandingEffectFrame sLandingEffectFrames[];
// PORT: ResourceManager_GetTexture is declared in port_types.h

// PORT: C-owned (was the lifted sLandingEffectPool..sLandingEffectPoolEnd): the slots hold texture pointers
static AreaSelectLandingEffectPool sSlotPool;

void AreaSelect_StepLandingEffectSlot(AreaSelectLandingEffectSlot *slot) {
    AreaSelectLandingEffectFrame *entry;

    slot->counter++;
    if (slot->counter < 21) {
        entry = &sLandingEffectFrames[slot->counter];
        slot->unk_04 = 155 - (slot->counter * 155) / 20;
        slot->resource = ResourceManager_GetTexture(159, entry->resource_id);
        slot->unk_10 = entry->unk_04;
        slot->unk_14 = entry->unk_08;
    } else {
        slot->state = 0;
    }
}


void AreaSelect_InitLandingEffectPool(void) {
    ResourceManager_LoadTextureFile(0x9F);
    _bzero(&sSlotPool, sizeof(sSlotPool)); // PORT: was 0xC4 bytes at sLandingEffectPool
}


void AreaSelect_UpdateLandingEffects(void) {
    AreaSelectLandingEffectSlot *slot = sSlotPool.slots; // PORT: typed (was a byte cursor over sLandingEffectPool + 4)

    do {
        if (slot->state != 0) {
            AreaSelect_StepLandingEffectSlot(slot);
        }
        slot++;
    } while (slot != &sSlotPool.slots[8]);
}

extern void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);

void AreaSelect_DrawLandingEffects(void) {
    f32 bias;
    f32 width;
    f32 height;
    f32 scale_x;
    f32 scale_y;
    s32 draw_width;
    u16 *texture;
    AreaSelectLandingEffectSlot *slot;

    gSPDisplayList(D_800D0510++, D_80094E38);
    for (slot = sSlotPool.slots; ; ) { // PORT: typed (was a byte cursor over sLandingEffectPool + 4)
        if (slot->state != 0) {
            texture = slot->resource;
            if (texture != 0 && slot->unk_04 > 0 &&
                slot->unk_10 > 0.0f && slot->unk_14 > 0.0f) {
                scale_x = slot->unk_10 * 2.0f;
                scale_y = slot->unk_14 * 2.0f;
                width = (f32)(u32)texture[0] * scale_x;
                height = (f32)(u32)texture[1] * scale_y;
                bias = width > 0.0f ? 0.5f : -0.5f;
                draw_width = (s32)(bias + width);
                bias = height > 0.0f ? 0.5f : -0.5f;
                Texture_LoadBlock((u8 *)texture);
                gDPPipeSync(D_800D0510++);
                gDPSetEnvColor(D_800D0510++, 255, 255, 255, slot->unk_04);
                GfxRect_DrawTextured((s16)(s32)((f32)slot->unk_0C - width / 2),
                              (s16)(s32)((f32)slot->unk_0E - height / 2),
                              draw_width, (s32)(bias + height), 0, 0,
                              (s32)(1024.0f / scale_x), (s32)(1024.0f / scale_y), 0);
            }
        }
        slot++;
        if (slot == &sSlotPool.slots[8]) {
            break;
        }
    }
}

s32 AreaSelect_AllocLandingEffectSlot(void) {
    AreaSelectLandingEffectPool *pool = &sSlotPool; // PORT: C-owned
    s32 result = -1;
    s32 index;

    for (index = 0; index < 8; index++) {
        if (pool->slots[index].state == 0) {
            result = index;
            break;
        }
    }
    return result;
}

s32 AreaSelect_SpawnLandingEffect(s32 arg0, s32 arg1) {
    s32 result;
    s32 temp_v0;
    result = 0;
    temp_v0 = AreaSelect_AllocLandingEffectSlot();
    if (temp_v0 != -1) {
        AreaSelectLandingEffectSlot *slot = &sSlotPool.slots[temp_v0]; // PORT: typed (was sLandingEffectPool + index * 0x18 + 4)

        slot->state = 1;
        slot->counter = 0;
        slot->unk_04 = 0;
        slot->resource = NULL;
        result = 1;
        slot->unk_0C = arg0;
        slot->unk_10 = 0.0f;
        slot->unk_14 = 0.0f;
        slot->unk_0E = arg1;
    }
    return result;
}


void AreaSelect_InitSuspendPanel(void *arg0, s32 mode) {
    AreaSelectSuspendPanel *panel = (AreaSelectSuspendPanel *)arg0;

    panel->mode = mode;
    panel->state = 0;
    panel->counter = 0;
    switch (mode) {
    case 0:
        panel->pair_06.x = 407;
        panel->pair_06.y = 321;
        panel->pair_0A.x = 0;
        panel->pair_0A.y = -480;
        panel->pair_12.x = 116;
        panel->pair_12.y = 75;
        break;
    case 1:
        panel->pair_06.x = 407;
        panel->pair_06.y = 134;
        panel->pair_0A.x = 640;
        panel->pair_0A.y = 0;
        panel->pair_12.x = 116;
        panel->pair_12.y = 173;
        break;
    }
    panel->startOffset = panel->pair_0A;
}

void AreaSelect_OpenSuspendPanel(s16 *arg0) {
    arg0[1] = 1;
    arg0[2] = 0;
    sSuspendPromptRecord.menu.selected_panel = arg0[0];
}


void AreaSelect_UpdateSuspendPanelSlideIn(void *arg0) {
    AreaSelectSuspendPanel *panel = (AreaSelectSuspendPanel *)arg0;
    s32 counter;
    s32 divisor;

    // FAKE: the comma expression loads sSuspendPanelSlideInFrames before the counter store,
    // as in AreaSelect_UpdateSuspendPanelSlideOut; diff score 60 without it.
    panel->counter = panel->counter + (counter = panel->counter, divisor = sSuspendPanelSlideInFrames, 1);
    if (panel->counter < divisor) {
        panel->pair_0A.x = panel->startOffset.x - (panel->startOffset.x * panel->counter) / divisor;
        panel->pair_0A.y = panel->startOffset.y - (panel->startOffset.y * panel->counter) / divisor;
        return;
    }
    panel->state = 2;
    panel->counter = 0;
    panel->pair_0A.x = 0;
    panel->pair_0A.y = 0;
}

void AreaSelect_CloseSuspendPanel(s16 *arg0) {
    arg0[1] = 3;
    arg0[2] = 0;
}

/* mkdraft:AreaSelect_UpdateSuspendPanelSlideOut begin */

void AreaSelect_UpdateSuspendPanelSlideOut(void *arg0) {
    AreaSelectSuspendPanel *panel = (AreaSelectSuspendPanel *)arg0;
    s32 counter;
    s32 divisor;

    panel->counter = panel->counter + (counter = panel->counter, divisor = sSuspendPanelSlideOutFrames, 1);
    if (panel->counter < divisor) {
        panel->pair_0A.x = (panel->startOffset.x * panel->counter) / divisor;
        panel->pair_0A.y = (panel->startOffset.y * panel->counter) / divisor;
        return;
    }
    panel->state = 0;
    panel->counter = 0;
    panel->pair_0A.x = panel->startOffset.x;
    panel->pair_0A.y = panel->startOffset.y;
}
/* mkdraft:AreaSelect_UpdateSuspendPanelSlideOut end */

// PORT: C-owned so it holds a host pointer (lifted, it was an s32)
void *sSuspendBattleData;

/* mkdraft:AreaSelect_InitSuspendPrompt begin */
s32 Save_SuspendHeaderIsValid(u16 *arg0); // PORT: as defined in src/517E0.c (the decomp omitted the argument)


void AreaSelect_InitSuspendPrompt(void *arg0) { // PORT: a pointer (was s32)
    u8 *panel;
    s32 index;

    _bzero((s32 *)&sSuspendPromptRecord, sizeof(sSuspendPromptRecord)); // PORT: the N64 fragment loader zeroes this bss
    // PORT: the only caller passes the slide state's unk_20 + 8, the same record AreaSelect_InitSuspendPrompt's other user checks with Save_SuspendHeaderIsValid
    if (Save_SuspendHeaderIsValid((u16 *)arg0) != 0) {
        sSuspendPromptRecord.menu.enabled = 1;
    } else {
        sSuspendPromptRecord.menu.enabled = 0;
    }
    sSuspendPromptRecord.menu.state = 0; // PORT: was sSuspendPromptState (the same N64 storage)
    sSuspendPromptRecord.menu.counter = 0;
    sSuspendPromptRecord.menu.selected_panel = -1;
    sSuspendPromptRecord.menu.result = -1;
    sSuspendBattleData = arg0;
    panel = (u8 *)sSuspendPromptRecord.panels; // PORT: C-owned
    for (index = 0; index != 2; index++) {
        AreaSelect_InitSuspendPanel(panel, index);
        panel += 22;
    }
    ResourceManager_LoadTextureFile(82);
    ResourceManager_LoadTextureFile(81);
    ResourceManager_LoadTextureFile(285);
    ResourceManager_LoadTextureFile(121);
    func_8004C4B0(18);
}
/* mkdraft:AreaSelect_InitSuspendPrompt end */

void AreaSelect_UpdateSuspendPromptOpen(void *arg0) {
    s16 temp_v0;
    temp_v0 = *(s16 *)((u8 *)arg0 + 0x16);
    switch (temp_v0) {
    case 0:
        AreaSelect_OpenSuspendPanel((s16 *)((u8 *)arg0 + 0x14));
        Audio_PlayCue(0xA9);
        break;
    case 2:
        *(s16 *)((u8 *)arg0 + 2) = 2;
        *(s16 *)((u8 *)arg0 + 4) = 0;
        break;
    }
}




void AreaSelect_UpdateSuspendPromptMenu(void *arg0) {
    AreaSelectSuspendPromptPrefix *menu = (AreaSelectSuspendPromptPrefix *)arg0;
    s32 previous_selection = menu->selection;

    if ((*(u16 *)((u8 *)D_80087200 + 8) & 0x800) != 0) {
        menu->selection--;
        if (menu->selection < 0) {
            menu->selection = 0;
        }
    }
    if ((*(u16 *)((u8 *)D_80087200 + 8) & 0x400) != 0) {
        menu->selection++;
        if (menu->selection >= 3) {
            menu->selection = 2;
        }
    }
    if (previous_selection != menu->selection) {
        Audio_PlayCue(1);
    }
    if ((*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) != 0) {
        switch (menu->selection) {
        case 0:
            menu->state = 4;
            menu->result = 1;
            Audio_PlayCue(147);
            break;
        case 1:
            menu->state = 4;
            menu->result = 0;
            Audio_PlayCue(163);
            break;
        case 2:
            menu->state = 3;
            menu->counter = 0;
            menu->secondary_selection = 1;
            Audio_PlayCue(16);
            break;
        }
    }
}

extern void Save_ResetAndCommitTypedRecord(s32, s32);

void AreaSelect_UpdateSuspendDeleteConfirm(void *arg0) {
    AreaSelectSuspendPromptPrefix *menu = (AreaSelectSuspendPromptPrefix *)arg0;
    s32 previous_selection = menu->secondary_selection;
    s32 return_to_menu = 0;

    switch (*(s16 *)((u8 *)arg0 + 44)) {
    case 0:
        AreaSelect_OpenSuspendPanel((s16 *)((u8 *)arg0 + 42));
        Audio_PlayCue(166);
        break;
    case 2:
        if ((*(u16 *)((u8 *)D_80087200 + 8) & 0x800) != 0) {
            menu->secondary_selection--;
            if (menu->secondary_selection < 0) {
                menu->secondary_selection = 0;
            }
        }
        if ((*(u16 *)((u8 *)D_80087200 + 8) & 0x400) != 0) {
            menu->secondary_selection++;
            if (menu->secondary_selection >= 2) {
                menu->secondary_selection = 1;
            }
        }
        if (previous_selection != menu->secondary_selection) {
            Audio_PlayCue(1);
        }
        if ((*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) != 0) {
            if (menu->secondary_selection == 0) {
                menu->state = 4;
                menu->result = 0;
                Save_ResetAndCommitTypedRecord(21, 0);
                Audio_PlayCue(67);
            } else {
                return_to_menu = 1;
            }
        } else if ((*(u16 *)((u8 *)D_80087200 + 8) & 0x4000) != 0) {
            return_to_menu = 1;
        }
        break;
    }
    if (return_to_menu) {
        menu->state = 2;
        menu->counter = 0;
        AreaSelect_CloseSuspendPanel((s16 *)((u8 *)arg0 + 42));
        Audio_PlayCue(3);
        Audio_PlayCue(168);
        menu->selected_panel = 0;
    }
}

void AreaSelect_UpdateSuspendPrompt(void) {
    u8 *record = (u8 *)&sSuspendPromptRecord;
    s32 index;

    if (sSuspendPromptRecord.menu.enabled == 0) {
        return;
    }
    switch (sSuspendPromptRecord.menu.state) {
    case 1:
        AreaSelect_UpdateSuspendPromptOpen(record);
        break;
    case 2:
        AreaSelect_UpdateSuspendPromptMenu(record);
        break;
    case 3:
        AreaSelect_UpdateSuspendDeleteConfirm(record);
        break;
    }
    for (index = 0; index != 2; index++) {
        record = (u8 *)&sSuspendPromptRecord + index * 0x16;
        switch (*(s16 *)(record + 0x16)) {
        case 1:
            AreaSelect_UpdateSuspendPanelSlideIn(record + 0x14);
            break;
        case 3:
            AreaSelect_UpdateSuspendPanelSlideOut(record + 0x14);
            break;
        }
    }
}

void AreaSelect_GetSuspendPanelColors(u8 *arg0, u8 *arg1, s16 *arg2) {
    if (*arg2 == 1) {
        arg0[0] = 0xDC;
        arg0[1] = 0x96;
        arg0[2] = 0x96;
    } else {
        arg0[0] = 0xFF;
        arg0[1] = 0xFF;
        arg0[2] = 0xFF;
    }
    arg1[0] = 0;
    arg1[1] = 0;
    arg1[2] = 0;
}


// Same code as fragment20's func_8260899C; GS reads the size from pair_06 instead of
// 0x24/0x26, always sets up the render mode and texture, and takes its colors from
// AreaSelect_GetSuspendPanelColors.
//@src/fragments/20/fragment20_12C460.c
void AreaSelect_DrawSuspendPanelBackground(AreaSelectSuspendPanel *panel) {
    u8 *texture;
    s32 unused[2];
    f32 step;
    f32 bias;
    s16 x;
    s16 y;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    } environment, primitive;
    s32 width;
    s32 height;
    f32 scale;

    texture = (u8 *)ResourceManager_GetTexture(82, 1);
    if (texture == NULL) {
        return;
    }

    width = panel->pair_06.x - 10;
    height = panel->pair_06.y - 10;
    scale = (f32)width / (f32)(u32)*(u16 *)texture;
    if (scale > 0.0f && width > 0 && height > 0) {
        gSPDisplayList(D_800D0510++, D_80094E78);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        Texture_LoadBlock(texture);
        AreaSelect_GetSuspendPanelColors((u8 *)&environment, (u8 *)&primitive, (s16 *)panel);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, environment.r, environment.g, environment.b, 255);
        step = 1024.0f / scale;
        gDPSetPrimColor(D_800D0510++, 0, 0, primitive.r, primitive.g, primitive.b, 255);

        x = panel->pair_0A.x + panel->pair_12.x;
        y = panel->pair_0A.y + panel->pair_12.y;
        bias = (step > 0.0f) ? 0.5f : -0.5f;
        GfxRect_DrawTextured(x + 5, y + 5, panel->pair_06.x - 10, panel->pair_06.y - 10, 0, 0, (s32)(bias + step), 1024, 0);
    }
}

// The panel parameter must be typed AreaSelectSuspendPanel * (declared earlier in
// fragment17_11B210.c): the struct-member forms panel->pair_06.x/.y and
// panel->pair_0A/.pair_12 make IDO emit `addu origin, loaded-field` (the retail
// operand order), while a `s16 *` parameter with *(s16 *)((u8 *)arg0 + n) forms
// makes it emit `addu loaded-field, origin` (6 wrong words, diff 60).


s32 AreaSelect_DrawSuspendPanelBorder(AreaSelectSuspendPanel *panel) {
    s16 originX, originY;
    s32 stripWidth;
    s32 textureHeight;
    u16 *texture;
    u8 environment[4];
    u8 primitive[4];

    texture = (u16 *)ResourceManager_GetTexture(0x51, 1);
    stripWidth = (s32)texture[0] / 4;
    textureHeight = texture[1];
    if (stripWidth == 0) {} // FAKE: empty test; without it the raw/truncated
                            // width and height values land in the wrong saved
                            // registers (diff 160).

    if (texture != NULL) {
        gSPDisplayList(D_800D0510++, D_80094E78);
        gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
        Texture_LoadBlock((u8 *)texture);

        originX = panel->pair_0A.x + panel->pair_12.x;
        originY = panel->pair_0A.y + panel->pair_12.y;

        AreaSelect_GetSuspendPanelColors(environment, primitive, (s16 *)panel);

        gDPPipeSync(D_800D0510++);
        gDPSetColor(D_800D0510++, G_SETENVCOLOR,
                    (_SHIFTL(environment[1], 16, 8) | _SHIFTL(environment[2], 8, 8) |
                     _SHIFTL(environment[0], 24, 8) | _SHIFTL(255, 0, 8)));
        gDPSetColor(D_800D0510++, G_SETPRIMCOLOR,
                    (_SHIFTL(primitive[1], 16, 8) | _SHIFTL(primitive[2], 8, 8) |
                     _SHIFTL(primitive[0], 24, 8) | _SHIFTL(255, 0, 8)));

        GfxRect_DrawTextured(originX, originY, (s16)stripWidth, (s16)textureHeight, 0, 0, 1024, 1024, 0);
        GfxRect_DrawTextured((s16)(originX + stripWidth), originY, (s16)(panel->pair_06.x - stripWidth * 2),
                             (s16)textureHeight, (s16)(stripWidth << 5), 0, 0, 1024, 0);
        GfxRect_DrawTextured((s16)(originX + panel->pair_06.x - stripWidth), originY, (s16)stripWidth,
                             (s16)textureHeight, (s16)(stripWidth << 5), 0, 1024, 1024, 0);
        GfxRect_DrawTextured(originX, (s16)(originY + textureHeight),
                             (s16)stripWidth, (s16)(panel->pair_06.y - textureHeight * 2),
                             (s16)((stripWidth * 2) << 5), 0, 1024, 0, 0);
        GfxRect_DrawTextured(originX, (s16)(originY + panel->pair_06.y - textureHeight),
                             (s16)stripWidth, (s16)textureHeight, (s16)((stripWidth * 2) << 5), 0, 1024, 1024, 0);
        GfxRect_DrawTextured((s16)(originX + stripWidth),
                             (s16)(originY + panel->pair_06.y - textureHeight),
                             (s16)(panel->pair_06.x - stripWidth * 2),
                             (s16)textureHeight, (s16)((stripWidth * 3) << 5), 0, 0, 1024, 0);
        GfxRect_DrawTextured((s16)(originX + panel->pair_06.x - stripWidth),
                             (s16)(originY + panel->pair_06.y - textureHeight), (s16)stripWidth,
                             (s16)textureHeight, (s16)((stripWidth * 3) << 5), 0, 1024, 1024, 0);
        GfxRect_DrawTextured((s16)(originX + panel->pair_06.x - stripWidth),
                             (s16)(originY + textureHeight), (s16)stripWidth,
                             (s16)(panel->pair_06.y - textureHeight * 2),
                             (s16)((stripWidth * 3) << 5), 0, 1024, 0, 0);
    }
}

void AreaSelect_DrawSuspendInnerFrame(s32 x, s32 y, s32 width, s32 height) {
    void *resource; // PORT: a pointer (was 32-bit)
    s32 tile_width;
    s32 tile_height;

    resource = ResourceManager_GetTexture(81, 0);
    tile_width = ((u16 *)resource)[0];
    tile_height = ((u16 *)resource)[1];
    tile_width /= 4;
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

void AreaSelect_DrawSuspendPanelInnerFrames(AreaSelectSuspendPanel *panel) {
    void *resource; // PORT: a pointer (was 32-bit)
    Vec2s position;
    struct {
        u8 r;
        u8 g;
        u8 b;
    } environment, primitive;

    resource = ResourceManager_GetTexture(81, 0);
    if (resource != 0) {
        position.x = panel->pair_0A.x + panel->pair_12.x;
        position.y = panel->pair_0A.y + panel->pair_12.y;
        gSPDisplayList(D_800D0510++, D_80094E78);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        Texture_LoadBlock((u8 *)resource);
        AreaSelect_GetSuspendPanelColors((u8 *)&environment, (u8 *)&primitive, (s16 *)panel);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, environment.r, environment.g, environment.b, 255);
        gDPSetPrimColor(D_800D0510++, 0, 0, primitive.r, primitive.g, primitive.b, 255);
        AreaSelect_DrawSuspendInnerFrame(position.x + 54, position.y + 36, 300, 97);
        AreaSelect_DrawSuspendInnerFrame(position.x + 54, position.y + 172, 300, 82);
    }
}

// PORT: Texture_Draw is declared in port_types.h
extern s32 func_8004C594(s32, s32);
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...);// PORT: as defined in game/src/47580.c
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_SetLineHeight(s32);
extern void Font_ResetDrawState(void);
extern s32 Font_EndDraw(void);
// PORT: Text_GetString is declared in port_types.h

s32 AreaSelect_DrawSuspendPromptContents(AreaSelectSuspendPanel *panel, s32 arg1) {
    s8 *text;
    Vec2s position;
    s32 i;
    u8 *data = sSuspendBattleData;
    s32 unused; // FAKE: keeps retail's frame slot
    s8 buf[0x80];

    if (panel) { } // FAKE
    position.x = panel->pair_0A.x + panel->pair_12.x;
    position.y = panel->pair_0A.y + panel->pair_12.y;
    gSPDisplayList(D_800D0510++, D_80094D90);
    Gfx_FillRectRgb(position.x + 0x3A, position.y + 0x28, 0x124, 0x59, 0, 0, 0);
    Gfx_FillRectRgb(position.x + 0x3A, position.y + 0xB0, 0x124, 0x4A, 0, 0, 0);
    AreaSelect_DrawSuspendPanelInnerFrames(panel);
    if (data[4] != 0) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        Texture_Draw(position.x + 0x43, position.y + 0x28, ResourceManager_GetTexture(0x11D, 0), 0, 0);
    }
    if (arg1 != 0) {
        Ui_DrawAnimatedTextureMarker(position.x + 0x3C, position.y + sSuspendPromptRecord.menu.selection * 0x16 + 0xB5);
    }
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    Font_SetLineHeight(0x18);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_PrintfAligned(position.x + 0x36, position.y + 0xA, 0, Text_GetString(0x17, 0x22));
    Font_PrintfAligned(position.x + 0x36, position.y + 0x92, 0, Text_GetString(0x17, 0x23));
    Font_PrintfAligned(position.x + panel->pair_06.x / 2, position.y + 0x105, 1, Text_GetString(0x17, 0x27));
    for (i = 0; i != 3; i++) {
        if (i == sSuspendPromptRecord.menu.selection) {
            Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        }
        Font_PrintfAligned(position.x + 0x66, position.y + 0xB4 + i * 0x16, 0, Text_GetString(0x17, sSuspendPromptOptionMsgIds[i]));
    }
    Font_SetEnvColor(0xD2, 0, 0, 0xFF);
    Font_PrintfAligned(position.x + 0x5C, position.y + 0x2A, 0, Text_GetString(0x12, BattleSetup_GetModeNameTextId(*(u16 *)data)));
    Font_PrintfAligned(position.x + 0x5C, position.y + 0x40, 0, Text_GetString(0x12, BattleSetup_GetRoomNameTextId(*(s16 *)(data + 2))));
    text = buf;
    BattleSetup_FormatSuspendLabel(text, 0x80, *(u16 *)data, *(s16 *)(data + 2), data[5], data[7]);
    Font_PrintfAligned(position.x + 0x5C, position.y + 0x56, 0, (const char *)text);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    if ((*(u16 *)data & 0xFF00) == 0) {
        func_8004C594(1, data[6]);
        Text_FormatString(text, 0x80, 0x17, 0x28);
        Font_PrintfAligned(position.x + 0x139, position.y + 0x6C, 2, (const char *)text);
    }
    return Font_EndDraw();
}

/* mkdraft:AreaSelect_DrawSuspendDeleteConfirmContents begin */
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...);// PORT: as defined in game/src/47580.c
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_SetLineHeight(s32);
extern void Font_ResetDrawState(void);
extern s32 Font_EndDraw(void);
// PORT: Text_GetString is declared in port_types.h



s32 AreaSelect_DrawSuspendDeleteConfirmContents(AreaSelectSuspendPanel *panel, s32 arg1) {
    s16 *D_82210C3C_ptr = &sSuspendPromptRecord.menu.secondary_selection;
    Vec2s position;
    s16 *var_s1;
    s32 var_s0;
    s32 var_s2;

    position.x = panel->pair_0A.x + panel->pair_12.x;
    position.y = panel->pair_0A.y + panel->pair_12.y;
    if (arg1 != 0) {
        Ui_DrawAnimatedTextureMarker(position.x + 0xC0, position.y + sSuspendPromptRecord.menu.secondary_selection * 0x1B + 0x4E);
    }
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    Font_SetLineHeight(0x18);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_PrintfAligned(position.x + panel->pair_06.x / 2, position.y + 0x11, 1,
                  Text_GetString(0x17, 0x1E));
    for (var_s1 = &sSuspendDeleteOptionMsgIds, var_s0 = 0, var_s2 = position.y + 0x4A;
         var_s0 != 2;
         var_s0++, var_s1++, var_s2 += 0x1B) {
        if (var_s0 == (*D_82210C3C_ptr)) {
            Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        }
        Font_PrintfAligned(position.x + 0xEA, var_s2, 0, Text_GetString(0x17, *var_s1));
    }
    return Font_EndDraw();
}
/* mkdraft:AreaSelect_DrawSuspendDeleteConfirmContents end */


void AreaSelect_DrawSuspendPrompt(void) {
    s32 i;
    s32 selected;
    s16 *state = &sSuspendPromptRecord.menu.enabled;
    s16 *mode = &sSuspendPromptRecord.menu.selected_panel;

    if (*state != 0) {
        for (i = 0; i < 2; i++) {
            if (*(s16 *)((u8 *)state + i * 0x16 + 0x16) != 0) {
                selected = (i == *mode);
                AreaSelect_DrawSuspendPanelBackground((AreaSelectSuspendPanel *)((u8 *)state + i * 0x16 + 0x14));
                AreaSelect_DrawSuspendPanelBorder((u8 *)state + i * 0x16 + 0x14);
                switch (i) {
                    case 0:
                        AreaSelect_DrawSuspendPromptContents((u8 *)state + i * 0x16 + 0x14, selected);
                        break;
                    case 1:
                        AreaSelect_DrawSuspendDeleteConfirmContents((u8 *)state + i * 0x16 + 0x14, selected);
                        break;
                }
            }
        }
    }
}

/* mkdraft:AreaSelect_OpenSuspendPrompt begin */


s32 AreaSelect_OpenSuspendPrompt(void) {
    if ((sSuspendPromptRecord.menu.enabled != 0) && (sSuspendPromptRecord.menu.state == 0)) {
        sSuspendPromptRecord.menu.state = 1; // PORT: was sSuspendPromptState (the same N64 storage)
        sSuspendPromptRecord.menu.counter = 0;
        sSuspendPromptRecord.menu.result = -1;
    }
    return 0;
}
/* mkdraft:AreaSelect_OpenSuspendPrompt end */

s32 AreaSelect_GetSuspendPromptResult(void) { s32 result = sSuspendPromptRecord.menu.result; return result; }

s32 AreaSelect_IsSuspendPromptActive(void) {
    s32 result = 0;
    if (sSuspendPromptRecord.menu.enabled != 0) {
        if (sSuspendPromptRecord.menu.state != 0) result = 1;
    }
    return result;
}

s32 AreaSelect_IsSuspendPromptInteractive(void) {
    s32 result = 0;
    if ((sSuspendPromptRecord.menu.enabled != 0) && ((sSuspendPromptRecord.menu.state == 2) || (sSuspendPromptRecord.menu.state == 3))) {
        result = 1;
    }
    return result;
}
