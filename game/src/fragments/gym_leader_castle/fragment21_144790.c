#include "global.h"
#include "controller.h"
#include "fragment21.h"
#include <string.h>
#include "44E70.h"
#include "47580.h"
#include "4F800.h"
#include "audio_cue_dispatch.h"
#include "4CC20.h"
#include "8470.h"
#include "enhancements/enhancements.h" // PORT: the castle's Cup format
extern void _bzero(s16 *, s32);
extern void _bzero(s16 *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8 StageContext_GetFadeMode(void);
s32 StageFade_StartFromOpaque(s32);
void StageLoader_WaitForRetrace(void);
void StageLoader_EmitSegments(void);
void StageLoader_RunFrames(s32);
void Audio_FadeOutAllForStage(s32);
// PORT: ResourceManager_Init is declared in port_types.h
void func_8004C398(void);
s32 func_8004C4B0(s32);
void Game_ReadInputs(void);



// PORT: the window records (D_82508FF0..D_8250967B), C-owned. The N64 code also kept the header's first halfwords,
// the text pair at D_82509004 and the word at D_82509008 in file statics; they are the context's fields here.
Fragment21Context D_82508FF0;
Fragment21SelectionState *D_825087F0;

// PORT: ResourceManager_LoadImage is declared in port_types.h

void func_82504810(void) {
    D_825087F0->image = ResourceManager_LoadImage(0xD);
}

// PORT: Text_GetString is declared in port_types.h
void func_8250483C(void) {
    Fragment21SelectionState *temp_s4;
    s32 var_s0;

    temp_s4 = D_825087F0;
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    var_s0 = 0;
    do {
        if (var_s0 != temp_s4->cursor_index) {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
        }
        Font_Printf(((var_s0 / 11) * 0xA0) + 0x64, ((var_s0 % 11) * 0x14) + 0x64, Text_GetString(0x31, var_s0 + 0x10));
        var_s0++;
    } while (var_s0 != 0x14);
    Font_EndDraw();
}

extern void Gfx_DrawScreenBackground(u8 *);
// PORT: UiTree_Draw is declared in 4F800.h
void func_8250498C(void) {
    Fragment21SelectionState *sp1C;

    sp1C = D_825087F0;
    BgStage_DrawFrame();
    Gfx_DrawScreenBackground(sp1C->image);
    UiTree_Draw(sp1C->uiTree);
    func_8250483C();
    BgStage_AdvanceFrame();
}

s32 Fragment21_UpdateSelectionInput(void) {
    Fragment21SelectionState *context;
    s32 column;
    s32 row;
    u32 repeat;
    u32 pressed;
    s32 finished = 0;

    context = D_825087F0;
    column = context->cursor_index / 11;
    row = context->cursor_index % 11;

    repeat = D_80087200->buttonsRepeat;
    if (repeat & 0x200) {
        column--;
    }
    if (repeat & 0x100) {
        column++;
    }
    if (repeat & 0x800) {
        row--;
    }
    if (repeat & 0x400) {
        row++;
    }
    if (column < 0) {
        column = 0;
    }
    if (column >= 2) {
        column = 1;
    }
    if (row < 0) {
        row = 0;
    }
    if (row >= 11) {
        row = 10;
    }
    if (column == 1 && row >= 9) {
        row = 8;
    }
    context->cursor_index = column * 11 + row;
    pressed = D_80087200->buttonsPressed;
    if (pressed & 0x8000) {
        context->result_index = context->cursor_index;
        finished = 1;
    } else if (pressed & 0x4000) {
        context->result_index = -1;
        finished = 1;
    }
    return finished;
}

s32 func_82504B04(s32 arg0) {
    s32 var_s0;

    var_s0 = arg0;
    switch (arg0) {                                 /* irregular */
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            var_s0 = 1;
        }
        break;
    case 1:
        if (Fragment21_UpdateSelectionInput() != 0) {
            var_s0 = 3;
            StageFade_StartFromTransparent(5);
            Audio_FadeOutAllForStage(0xF);
        }
        break;
    case 3:
        if (StageContext_GetFadeMode() == 1) {
            var_s0 = 4;
        }
        break;
    }
    return var_s0;
}

s32 func_82504B04(s32);
s32 func_82504BA0(Fragment21SelectionState *arg0, s32 arg1) {
    s32 temp_v0;
    s32 var_s1;

    D_825087F0 = arg0;
    var_s1 = 0;
    ResourceManager_Init(0x107);
    func_8004C4B0(0x31);
    func_82504810();
    StageLoader_EmitSegments();
    if (StageContext_GetFadeMode() != 0) {
        StageLoader_RunFrames(2);
        StageFade_StartFromOpaque(5);
    }
    do {
        Game_ReadInputs();
        func_8250498C();
        temp_v0 = func_82504B04(var_s1);
        var_s1 = temp_v0;
    } while (temp_v0 != 4);
    StageLoader_WaitForRetrace();
    func_8004C398();
    return 5;
}

void func_82504C50(Fragment21PoolNode *arg0, s32 arg1) {
    if ((arg0 != NULL) && (arg0->phase == 0)) {
        arg0->phase = 1;
        arg0->timer = 0;
        if (arg1 == 1) {
            arg0->offset_x = 0;
            arg0->offset_y = 0x1E0;
        } else {
            if (D_82508FF0.header.flags & 2) {
                arg0->offset_x = -0x280;
            } else {
                arg0->offset_x = 0x280;
            }
            arg0->offset_y = 0;
        }
        arg0->transition_offset_x = arg0->offset_x;
        arg0->transition_offset_y = arg0->offset_y;
    }
}

void func_82504CC8(Fragment21PoolNode *arg0, s32 arg1) {
    if ((arg0 != NULL) && (arg0->phase == 2)) {
        arg0->phase = 3;
        arg0->target_width = arg1;
        arg0->start_width = arg0->width;
        arg0->timer = 0;
        if (arg0->start_width < arg0->target_width) {
            Audio_PlayCue(4);
            return;
        }
        if (arg0->target_width < arg0->start_width) {
            Audio_PlayCue(6);
        }
    }
}

void func_82504D40(Fragment21PoolNode *arg0, Vec2s *arg1) {
    if ((arg0 != NULL) && ((arg0->phase == 0) || (arg0->phase == 2))) {
        arg0->phase = 4;
        arg0->timer = 0;
        arg0->start_x = arg0->x;
        arg0->start_y = arg0->y;
        arg0->target_x = arg1->x;
        arg0->target_y = arg1->y;
    }
}
void func_82504D94(Fragment21PoolNode *arg0, s32 arg1) {
    if ((arg0 != NULL) && (arg0->phase == 2)) {
        arg0->phase = 5;
        arg0->timer = 0;
        switch (arg1) {                             /* irregular */
        case 1:
            arg0->transition_offset_x = 0;
            arg0->transition_offset_y = 0x1E0;
            return;
        case 2:
            if (D_82508FF0.header.flags & 2) {
                arg0->transition_offset_x = -0x280;
            } else {
                arg0->transition_offset_x = 0x280;
            }
            arg0->transition_offset_y = 0;
            return;
        default:
            if (D_82508FF0.header.flags & 2) {
                arg0->transition_offset_x = 0x280;
            } else {
                arg0->transition_offset_x = -0x280;
            }
            arg0->transition_offset_y = 0;
            break;
        }
    }
}

extern f32 (*D_8160BD18)(f32);
extern f32 (*D_8160BD1C)(f32);

#define F21_ROUND(v) ((v) + ((v) > 0.0f ? 0.5f : -0.5f))

// Slide in: offset goes from the start offset to 0.
void func_82504E38(void *arg0, Fragment21PoolNode *arg1) {
    f32 ratio;
    s32 max = D_82508800;
    f32 cos_ratio;

    arg1->timer += 1;
    if (arg1->timer < max) {
        ratio = (f32)arg1->timer / (f32)max;
        cos_ratio = D_8160BD18(ratio);
        arg1->offset_x = (s16)(s32)(((f32)arg1->transition_offset_x - (f32)arg1->transition_offset_x * cos_ratio) + (D_8160BD18(ratio) * (f32)arg1->transition_offset_x < (f32)arg1->transition_offset_x ? 0.5f : -0.5f));
        cos_ratio = D_8160BD1C(ratio);
        arg1->offset_y = (s16)(s32)(((f32)arg1->transition_offset_y - (f32)arg1->transition_offset_y * cos_ratio) + (D_8160BD1C(ratio) * (f32)arg1->transition_offset_y < (f32)arg1->transition_offset_y ? 0.5f : -0.5f));
        return;
    }
    arg1->phase = 2;
    arg1->timer = 0;
    arg1->offset_x = 0;
    arg1->offset_y = 0;
}

// Width change: start_width to target_width.
void func_82504FB4(void *arg0, Fragment21PoolNode *arg1) {
    f32 ratio;
    s32 max = D_82508804;
    f32 v;

    arg1->timer += 1;
    if (arg1->timer < max) {
        ratio = (f32)arg1->timer / (f32)max;
        v = (f32)arg1->start_width + (f32)(arg1->target_width - arg1->start_width) * D_8160BD18(ratio);
        arg1->width = (s16)(s32)F21_ROUND(v);
        return;
    }
    arg1->phase = 2;
    arg1->timer = 0;
    arg1->width = arg1->target_width;
    if (arg1->start_width < arg1->target_width) {
        Audio_PlayCue(0x110);
        return;
    }
    if (arg1->target_width < arg1->start_width) {
        Audio_PlayCue(0x113);
    }
}

// Move: start position to target position.
void func_825050EC(void *arg0, Fragment21PoolNode *arg1) {
    f32 ratio;
    s32 max = D_82508808;
    f32 v;

    arg1->timer += 1;
    if (arg1->timer < max) {
        ratio = (f32)arg1->timer / (f32)max;
        v = (f32)arg1->start_x + (f32)(arg1->target_x - arg1->start_x) * D_8160BD18(ratio);
        arg1->x = (s16)(s32)F21_ROUND(v);
        v = (f32)arg1->start_y + (f32)(arg1->target_y - arg1->start_y) * D_8160BD1C(ratio);
        arg1->y = (s16)(s32)F21_ROUND(v);
        return;
    }
    arg1->phase = 2;
    arg1->timer = 0;
    arg1->x = arg1->target_x;
    arg1->y = arg1->target_y;
}

// Slide out: offset goes from 0 to the transition offset.
void func_825052A0(void *arg0, Fragment21PoolNode *arg1) {
    f32 temp_fs0;
    s16 temp_v0;
    f32 v;
    s32 limit;

    limit = D_8250880C;
    arg1->timer = arg1->timer + 1;
    temp_v0 = arg1->timer;
    if (temp_v0 < limit) {
        temp_fs0 = (f32)temp_v0 / (f32)limit;
        v = (f32)arg1->transition_offset_x * D_8160BD18(temp_fs0);
        arg1->offset_x = (s16)(s32)F21_ROUND(v);
        v = (f32)arg1->transition_offset_y * D_8160BD1C(temp_fs0);
        arg1->offset_y = (s16)(s32)F21_ROUND(v);
    } else {
        arg1->phase = 0;
        arg1->timer = 0;
        arg1->offset_x = arg1->transition_offset_x;
        arg1->offset_y = arg1->transition_offset_y;
    }
}

// Colour, text and image change: color goes from start_color to target_color, then the pending values apply.
void func_82505420(Fragment21PoolNode *node)
{
  f32 ratio;
  f32 v;
  s32 limit;
  s32 c;
  limit = D_82508810;
  node->frame++;
  if (node->frame < limit)
  {
    ratio = node->frame / ((f32) limit);
    if (memcmp(node->target_color, node->color, 4) != 0)
    {
      for (c = 0; c < 3; c++)
      {
        v = (f32) node->start_color[c] + (f32) (node->target_color[c] - node->start_color[c]) * D_8160BD18(ratio);
        node->color[c] = (s32) F21_ROUND(v);
      }
      node->color[3] = 0xFF;
    }
    v = 255.0f - 255.0f * D_8160BD1C(ratio);
    node->opacity = (s16) ((s32) F21_ROUND(v));
  }
  else
  {
    memcpy(node->color, node->target_color, 4);
    node->unk_2A = node->unk_58;
    node->unk_2C = node->unk_5A;
    node->unk_2E = node->unk_5C;
    node->image = node->next_image;
    node->opacity = 0xFF;
    node->frame = -1;
  }
}

// Texture-header prefix; Texture_LoadBlock consumes the following format metadata.
//@src/4CC20.c
// PORT: ResourceManager_GetTexture is declared in port_types.h
void Fragment21_DrawTexturedBorder(s32 x, s32 y, s32 width, s32 height) {
    Fragment21TextureHeader *texture;
    s32 tile_width;
    s32 tile_height;

    texture = (Fragment21TextureHeader *)ResourceManager_GetTexture(75, 0);
    if (texture != NULL && height > 0) {
        tile_width = (s32)texture->width / 4;
        tile_height = texture->height;
        Texture_LoadBlock((u8 *)texture);
        GfxRect_DrawTextured(x, y, tile_width, tile_height, 0, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x + tile_width, y, width - tile_width * 2, tile_height, tile_width << 5, 0, 0, 1024, 0);
        GfxRect_DrawTextured(x + width - tile_width, y, tile_width, tile_height, tile_width << 5, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x, y + tile_height, tile_width, height - tile_height * 2, (tile_width * 2) << 5, 0, 1024, 0, 0);
        GfxRect_DrawTextured(x, y + height - tile_height, tile_width, tile_height, (tile_width * 2) << 5, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x + tile_width, y + height - tile_height, width - tile_width * 2, tile_height, tile_width * 96, 0, 0, 1024, 0);
        GfxRect_DrawTextured(x + width - tile_width, y + height - tile_height, tile_width, tile_height, tile_width * 96, 0, 1024, 1024, 0);
        GfxRect_DrawTextured(x + width - tile_width, y + tile_height, tile_width, height - tile_height * 2, tile_width * 96, 0, 1024, 0, 0);
    }
}


/* mkdraft:func_82505A64 begin */
#ifndef ROUND_MAX
#define ROUND_MAX(x) ((x) + ((x) > 0.0f ? 0.5f : -0.5f))
#endif


void func_82505A64(Fragment21PoolNode *arg0, s32 arg1, s32 arg2)
{
  s16 y;
  s16 x;
  f32 scale_x;
  f32 scale_y;
  Fragment21TextureHeader *texture;
  texture = (Fragment21TextureHeader *) ResourceManager_GetTexture(0x85, 0);
  scale_x = ((f32) arg1) / ((f32) ((u32) texture->width));
  scale_y = ((f32) arg2) / ((f32) ((u32) texture->height));
  x = arg0->x + arg0->offset_x;
  y = arg0->y + arg0->offset_y;
  if ((scale_x > 0.0f) && (scale_y > 0.0f))
  {
    s32 xs = x + 8;
    s32 ys = y + 8;
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetEnvColor(D_800D0510++, arg0->color[0], arg0->color[1], arg0->color[2], arg0->color[3]);
    Texture_LoadBlock((u8 *) texture);
    gSPScisTextureRectangle(D_800D0510++, xs << 2, ys << 2, (xs + arg1 - 1) << 2, (ys + arg2 - 1) << 2, 0, 0, 0, (s32) ROUND_MAX(1024.0f / scale_x), (s32) ROUND_MAX(1024.0f / scale_y));
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
    Fragment21_DrawTexturedBorder(x, y, arg0->width, arg0->height);
  }
}
/* mkdraft:func_82505A64 end */


// PORT: Texture_Draw is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
// Reading the offsets through a pointer local keeps D_8250900C an uncoloured
// symbol+offset access, so each field is loaded once per use site like retail.
void func_8250610C(Fragment21PoolNode *arg0) {
    F21TextOffsets *p;
    s16 y;
    s16 x;
    s32 pad2[1]; // FAKE
    s32 alpha;
    s32 tx;
    s32 rem;
    u8 buf[0x80];

    p = &D_82508FF0.textOffsets;
    x = arg0->offset_x + arg0->x;
    y = arg0->offset_y + arg0->y;
    alpha = arg0->opacity;
    if (arg0->image == arg0->next_image) {
        alpha = 0xFF;
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    if (alpha == 0xFF) {
        gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    }
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, alpha);
    Texture_Draw(x + D_82508FF0.imageOffset.x, y + D_82508FF0.imageOffset.y, arg0->image, 0, 0);
    rem = 0xFF - alpha;
    if (rem > 0) {
        gDPPipeSync(D_800D0510++);
        gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, rem);
        Texture_Draw(x + D_82508FF0.imageOffset.x, y + D_82508FF0.imageOffset.y, arg0->next_image, 0, 0);
    }
    if (arg0->unk_30 != -1) {
        func_8004C54C(0x23, Text_GetString(0x31, arg0->unk_30));
    }
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    alpha = arg0->opacity;
    if (arg0->unk_2C == arg0->unk_5A) {
        alpha = 0xFF;
    }
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, alpha);
    tx = x + p->x0 + (arg0->width - p->x0) / 2;
    Font_PrintfAligned(tx, y + p->y0, 1, Text_FormatString(buf, 0x80, arg0->unk_2A, arg0->unk_2C));
    rem = 0xFF - alpha;
    if (rem > 0) {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, rem);
        Font_PrintfAligned(tx, y + p->y0, 1, Text_FormatString(buf, 0x80, arg0->unk_58, arg0->unk_5A));
    }
    alpha = arg0->opacity;
    if (arg0->unk_2E == arg0->unk_5C) {
        alpha = 0xFF;
    }
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, alpha);
    tx = x + p->x1 + (arg0->width - p->x1) / 2;
    Font_PrintfAligned(tx, y + p->y1, 1, Text_GetString(0x2A, arg0->unk_2E));
    rem = 0xFF - alpha;
    if (rem > 0) {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, rem);
        Font_PrintfAligned(tx, y + p->y1, 1, Text_GetString(0x2A, arg0->unk_5C));
    }
    Font_EndDraw();
}

void func_825064A4(Fragment21PoolNode *arg0) {
    F21TextOffsets *p;
    s16 y;
    s16 x;
    s32 alpha;
    s32 tx;
    s32 rem;
    s32 i;
    u8 buf[0x80];
    s32 pad2[1]; // FAKE

    p = &D_82508FF0.textOffsets;
    x = arg0->offset_x + arg0->x;
    y = arg0->offset_y + arg0->y;
    alpha = arg0->opacity;
    if (arg0->image == arg0->next_image) {
        alpha = 0xFF;
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    if (alpha == 0xFF) {
        gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    }
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, alpha);
    for (i = 0; i < 4; i++) {
        Texture_Draw(D_82508FF0.image_positions[i][0] + x, D_82508FF0.image_positions[i][1] + y, arg0->images[i], 0, 0);
    }
    rem = 0xFF - alpha;
    if (rem > 0) {
        gDPPipeSync(D_800D0510++);
        gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, rem);
        Texture_Draw(x + D_82508FF0.imageOffset.x, y + D_82508FF0.imageOffset.y, arg0->next_image, 0, 0);
    }
    if (arg0->unk_30 != -1) {
        func_8004C54C(0x23, Text_GetString(0x31, arg0->unk_30));
    }
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    alpha = arg0->opacity;
    if (arg0->unk_2C == arg0->unk_5A) {
        alpha = 0xFF;
    }
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, alpha);
    tx = x + arg0->width / 2;
    Font_PrintfAligned(tx, y + D_82508FF0.textPos.y, 1, Text_FormatString(buf, 0x80, arg0->unk_2A, arg0->unk_2C));
    rem = 0xFF - alpha;
    if (rem > 0) {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, rem);
        tx = x + p->x0 + (arg0->width - p->x0) / 2;
        Font_PrintfAligned(tx, y + p->y0, 1, Text_FormatString(buf, 0x80, arg0->unk_58, arg0->unk_5A));
    }
    alpha = arg0->opacity;
    if (arg0->unk_2E == arg0->unk_5C) {
        alpha = 0xFF;
    }
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, alpha);
    rem = 0xFF - alpha;
    tx = x + p->x1 + (arg0->width - p->x1) / 2;
    if (rem > 0) {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, rem);
        Font_PrintfAligned(tx, y + p->y1, 1, Text_GetString(0x2A, arg0->unk_5C));
    }
    Font_EndDraw();
}

void func_8250684C(void) {
    ResourceManager_LoadTextureFile(0x4B);
    ResourceManager_LoadTextureFile(0x85);
    memset(&D_82508FF0, 0, sizeof(D_82508FF0));
    D_82508FF0.header.state = 0;
}

Fragment21PoolNode *Fragment21_FindFreeRecord(void) {
    Fragment21Context *pool;
    Fragment21PoolNode *node;
    Fragment21PoolNode *found = NULL;
    s32 i;

    pool = (Fragment21Context *)&D_82508FF0;
    for (i = 0; i < 16; i++) {
        node = &pool->nodes[i];
        if (node->kind == 0) {
            found = node;
            break;
        }
    }
    return found;
}

Fragment21PoolNode *Fragment21_FindRecord(s32 kind, s32 id) {
    Fragment21Context *pool;
    Fragment21PoolNode *node;
    Fragment21PoolNode *found = NULL;
    s32 i;

    pool = (Fragment21Context *)&D_82508FF0;
    for (i = 0; i < 16; i++) {
        node = &pool->nodes[i];
        if (node->kind == kind && node->id == id) {
            found = node;
            break;
        }
    }
    return found;
}

void Fragment21_SetRecordDefaults(Vec2s *arg0, s32 arg1, s32 arg2, s32 arg3,
                    Vec2s *arg4, Vec2s *arg5, Vec2s *arg6, s32 arg7, s32 arg8) {
    Fragment21Context *ctx = &D_82508FF0;
    Fragment21Header *header = &ctx->header;

    ctx->recordPos = *arg0;
    header->unk_0E = arg1;
    header->unk_10 = arg2;
    header->unk_12 = arg3;
    ctx->textOffsets.x0 = arg4->x;
    ctx->textOffsets.y0 = arg4->y;
    ctx->textOffsets.x1 = arg5->x;
    ctx->textOffsets.y1 = arg5->y;
    ctx->imageOffset = *arg6;
    if (arg7) {
        header->flags = header->flags | 1;
    } else {
        header->flags = header->flags & 0xFFFE;
    }
    if (arg8) {
        header->flags = header->flags | 2;
    } else {
        header->flags = header->flags & 0xFFFD;
    }
}

void func_825069F0(Vec2s *arg0, s32 arg1, s32 arg2, Vec2s *arg3, Vec2s *arg4, Vec2s *arg5, Vec2s *arg6, Vec2s *arg7) {
    Fragment21Context *ctx = &D_82508FF0;
    s32 i;
    Vec2s *corners[4];

    corners[0] = arg4;
    corners[1] = arg5;
    corners[2] = arg6;
    corners[3] = arg7;
    ctx->pos34 = *arg0;
    ctx->unk_30 = arg1;
    ctx->unk_32 = arg2;
    ctx->textPos = *arg3;
    for (i = 0; i < 4; i++) {
        ctx->image_positions[i][0] = corners[i]->x;
        ctx->image_positions[i][1] = corners[i]->y;
    }
}

void func_82506AA4(s16 *arg0, s32 arg1, s32 arg2) {
    D_82508FF0.scissor[0] = arg0[0];
    D_82508FF0.scissor[1] = arg0[1];
    D_82508FF0.scissor[2] = arg1;
    D_82508FF0.scissor[3] = arg2;
    D_82508FF0.header.flags |= 4;
}

// func_82505A64 draws the window in color; func_82505420 interpolates it from start_color to target_color.
void Fragment21_CreateType1Record(s32 arg0, u8 *arg1, s16 arg2, s16 arg3, void *arg4) {
    Fragment21PoolNode *node;

    node = Fragment21_FindFreeRecord();
    if (node != NULL) {
        memset(node, 0, sizeof(*node));

        node->kind = 1;
        node->id = arg0;
        node->variant = 0;
        node->phase = 0;
        node->unk_0A = node->id * 10 + 50;
        node->frame = -1;
        node->x = D_82508FF0.recordPos.x;
        node->y = D_82508FF0.recordPos.y;
        node->width = D_82508FF0.header.unk_0E;
        node->height = D_82508FF0.header.unk_10;
        node->opacity = 255;
        node->unk_2A = 49;
        node->unk_2C = arg2;
        node->unk_2E = arg3;
        node->unk_30 = arg2;
        node->image = arg4;
        node->images[3] = NULL;
        node->images[2] = NULL;
        node->images[1] = NULL;
        node->images[0] = NULL;
        memcpy(node->color, arg1, 4);
        memcpy(node->start_color, node->color, 4);
        memcpy(node->target_color, node->color, 4);
        D_82508FF0.header.primary_record_count = D_82508FF0.header.primary_record_count + 1;
    }
}

// One record per trainerData entry, its colour stepped from the primary record's.
void func_82506BEC(s32 arg0, s32 arg1, s16 arg2, s16 arg3, void *arg4) {
    Fragment21PoolNode *node;
    Fragment21PoolNode *source;
    f32 delta;
    f32 scaled;
    s32 c;
    f32 diff;

    node = Fragment21_FindFreeRecord();
    source = Fragment21_FindRecord(1, 0);
    if (node != NULL) {
        memset(node, 0, sizeof(*node));

        node->id = arg0;
        node->kind = 2;
        node->variant = 0;
        node->phase = 0;
        node->unk_0A = node->id + 1;
        node->frame = -1;
        node->x = D_82508FF0.recordPos.x;
        node->y = D_82508FF0.recordPos.y;
        node->width = D_82508FF0.header.unk_12;
        node->height = D_82508FF0.header.unk_10;
        node->opacity = 0xFF;
        node->unk_2A = 41;
        node->unk_2C = arg2;
        node->unk_2E = arg3;
        node->unk_30 = arg2;
        node->image = arg4;
        node->images[3] = NULL;
        node->images[2] = NULL;
        node->images[1] = NULL;
        node->images[0] = NULL;
        memcpy(node->color, source->color, 4);

        diff = (f32)(arg1 - arg0);
        delta = 25.0f * diff;

        for (c = 0; c < 3; c++) {
            scaled = (f32)node->color[c] + delta;
            if (scaled > 255.0f) {
                scaled = 255.0f;
            }
            node->color[c] = (s32)F21_ROUND(scaled);
        }

        memcpy(node->start_color, node->color, 4);
        memcpy(node->target_color, node->color, 4);
        D_82508FF0.header.secondary_record_count += 1;
    }
}

void Fragment21_CreateType1RecordWithValues(s32 arg0, u8 *arg1, s16 arg2, void *arg3, void *arg4, void *arg5, void *arg6) {
    Fragment21PoolNode *node;

    node = Fragment21_FindFreeRecord();
    if (node != NULL) {
        memset(node, 0, sizeof(*node));

        node->kind = 1;
        node->id = arg0;
        node->variant = 1;
        node->phase = 0;
        node->unk_0A = node->id * 10 + 50;
        node->frame = -1;
        node->x = D_82508FF0.pos34.x;
        node->y = D_82508FF0.pos34.y;
        node->width = D_82508FF0.unk_30;
        node->height = D_82508FF0.unk_32;
        node->opacity = 255;
        node->unk_2A = 49;
        node->unk_2C = arg2;
        node->unk_2E = -1;
        node->unk_30 = arg2;
        node->image = arg6;
        node->images[0] = arg3;
        node->images[1] = arg4;
        node->images[2] = arg5;
        node->images[3] = arg6;
        memcpy(node->color, arg1, 4);
        memcpy(node->start_color, node->color, 4);
        memcpy(node->target_color, node->color, 4);
        D_82508FF0.header.primary_record_count = D_82508FF0.header.primary_record_count + 1;
    }
}

void func_82506FB8(s32 arg0)
{
  Fragment21PoolNode *temp_v0;
  temp_v0 = Fragment21_FindRecord(2, arg0);
  if (temp_v0 != NULL)
  {
    memset(temp_v0, 0, sizeof(*temp_v0));
    D_82508FF0.header.secondary_record_count -= 1;
  }
}

void func_82507000(s16 *arg0) {
    Fragment21PoolNode *temp_v0;

    temp_v0 = Fragment21_FindRecord(1, 0);
    switch (temp_v0->phase) {                       /* irregular */
    case 0:
        func_82504C50(temp_v0, 0);
        func_82504C50(Fragment21_FindRecord(1, 1), 0);
        Port_GlcCupCards_SlideIn(); // PORT: the castle's Cup format: a Johto cup's other two leaders
        return;
    case 2:
        *arg0 = 2;
        return;
    }
}

// State 3 (func_82507B6C): resize the primary window, then move the records to their rows.
void Fragment21_UpdateLayoutTransition(Fragment21Context *context) {
    s16 target_value;
    s16 step;
    s32 row_index;
    Fragment21PoolNode *row_record;
    Fragment21PoolNode *primary;
    Vec2s position;
    Fragment21Header *h = &context->header;

    if (Port_GlcCupCards_Unfold(context)) { // PORT: the castle's Cup format lays its 8 cards out in two sets of 4
        return;
    }
    primary = Fragment21_FindRecord(1, 0);
    step = h->unk_02;
    target_value = h->unk_12;
    switch (step) {
    case 0:
        func_82504CC8(primary, target_value);
        Fragment21_RequestClose();
        h->unk_02 = 1;
        return;
    case 1:
        if (target_value == primary->width) {
            Fragment21_SetRecordColorTransition(0, primary->color, primary->unk_30, context->textArchive, context->textEntry, primary->unk_2E, primary->image);
            position.x = context->recordPos.x;
            if (h->flags & 1) {
                position.y = (h->unk_10 * h->secondary_record_count) + context->recordPos.y;
            } else {
                position.y = context->recordPos.y;
            }
            func_82504D40(primary, &position);
            row_index = 0;
            if (h->secondary_record_count > 0) {
                do {
                    row_record = Fragment21_FindRecord(2, row_index);
                    position.x = context->recordPos.x;
                    if (h->flags & 1) {
                        position.y = (h->unk_10 * row_index) + context->recordPos.y;
                    } else {
                        position.y = context->recordPos.y - ((h->secondary_record_count - row_index) * h->unk_10);
                    }
                    func_82504D40(row_record, &position);
                    row_index += 1;
                } while (row_index < h->secondary_record_count);
            }
            h->unk_02 = 2;
            return;
        }
        return;
    case 2:
        if (primary->phase == 2) {
            h->state = 4;
            h->unk_04 = 0;
            h->flags = (u16)(h->flags & 0xFFF7);
            if (h->secondary_record_count > 0) {
                Audio_PlayCue(273);
            }
        }
        break;
    }
}

// State 5 (func_82507BD0): collapse the rows back into the primary window.
void func_82507250(Fragment21Context *arg0) {
    s16 temp_a2;
    s32 temp_a1;
    s32 temp_s1;
    s32 var_s0;
    Fragment21PoolNode *temp_s0;
    Fragment21Header *h = &arg0->header;

    if (Port_GlcCupCards_Fold(arg0)) { // PORT: the castle's Cup format
        return;
    }
    temp_s0 = Fragment21_FindRecord(1, 0);
    temp_a1 = h->unk_0E;
    temp_s1 = h->secondary_record_count;
    switch (h->unk_02) {
    case 0:
        temp_a2 = temp_s0->unk_30;
        Fragment21_SetRecordColorTransition(0, temp_s0->color, temp_a2, 0x31, temp_a2, temp_s0->unk_2E, temp_s0->image);
        func_82504D40(temp_s0, &arg0->recordPos);
        func_82507B18();
        for (var_s0 = 0; var_s0 < temp_s1; var_s0++) {
            func_82504D40(Fragment21_FindRecord(2, var_s0), &arg0->recordPos);
        }
        h->unk_02 = 1;
        break;
    case 1:
        if (temp_s0->phase == 2) {
            func_82504CC8(temp_s0, temp_a1);
            for (var_s0 = 0; var_s0 < temp_s1; var_s0++) {
                func_82506FB8(var_s0);
            }
            h->unk_02 = 2;
            if (h->secondary_record_count > 0) {
                Audio_PlayCue(0x112);
            }
        }
        break;
    case 2:
        if (temp_s0->phase == 2) {
            h->state = 2;
            h->unk_04 = 0;
            h->flags &= 0xFFF7;
        }
        break;
    }
}

// State 6: slide every record out, the rows first.
void Fragment21_UpdateCloseTransition(Fragment21Context *context) {
    s16 primary_count;
    s16 secondary_count;
    s32 last_started_index;
    s32 record_count;
    s32 record_index;
    s32 primary_id;
    s32 rows_found;
    Fragment21PoolNode *records[16];
    Fragment21PoolNode *primary;
    s32 complete;
    s32 exit_mode;
    Fragment21Header *h = &context->header;

    primary_count = h->primary_record_count;
    secondary_count = h->secondary_record_count;
    record_count = 0;
    primary = Fragment21_FindRecord(1, 0);
    complete = 1;
    // PORT: the rows by id, skipping missing ids. The game's ids are 0 .. count - 1, but the castle's Cup format
    // (glc_cup_cards.c) ids its rows by place in the cup and leaves out the leaders' places, which move the leaders'
    // own cards: the 3rd cup's (Rocket's Executive at place 3) left a gap, and the NULL row crashed on choosing it.
    for (record_index = 0, rows_found = 0; rows_found < secondary_count && record_index < 16; record_index++) {
        Fragment21PoolNode *row = Fragment21_FindRecord(2, record_index);
        if (row != NULL) {
            records[record_count++] = row;
            rows_found++;
        }
    }
    for (record_index = 0; record_index < 1; record_index++) {
        records[record_count++] = primary;
    }
    last_started_index = h->unk_04 / D_82508814;
    h->unk_04++;
    if (record_count - 1 < last_started_index) {
        last_started_index = record_count - 1;
    }
    for (record_index = 0; record_index < record_count; record_index++) {
        exit_mode = 0;
        if (record_index <= last_started_index) {
            if (h->unk_08 == 1) {
                exit_mode = 2;
            }
            if (records[record_index] != primary) {
                func_82504D94(records[record_index], exit_mode);
            } else {
                func_82504D94(primary, exit_mode);
                for (primary_id = 1; primary_id < primary_count; primary_id++) {
                    func_82504D94(Fragment21_FindRecord(1, primary_id), exit_mode);
                }
            }
        }
    }
    for (record_index = 0; record_index < record_count; record_index++) {
        if (records[record_index]->phase != 0) {
            complete = 0;
            break;
        }
    }
    if (complete) {
        h->state = 0;
    }
}

void Fragment21_UpdateContextAndRecords(void) {
    s16 *state;
    Fragment21Context *context;
    Fragment21PoolNode *item;
    s16 mode;
    s32 i;

    state = &D_82508FF0.header.state;
    mode = *state;
    switch (mode) {
    case 1:
        func_82507000(state);
        break;
    case 3:
        Fragment21_UpdateLayoutTransition(&D_82508FF0);
        break;
    case 5:
        func_82507250(&D_82508FF0);
        break;
    case 6:
        Fragment21_UpdateCloseTransition(&D_82508FF0);
        break;
    }
    context = &D_82508FF0;
    for (i = 0; i < 16; i++) {
        item = &context->nodes[i];
        mode = context->nodes[i].phase;
        switch (mode) {
        case 1: func_82504E38(state, item); break;
        case 3: func_82504FB4(state, item); break;
        case 4: func_825050EC(state, item); break;
        case 5: func_825052A0(state, item); break;
        }
        if (item->frame >= 0) {
            func_82505420(item);
        }
    }
}

extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);



void func_8250771C(void)
{
  Fragment21Context *pool;
  Fragment21PoolNode *node;
  Fragment21PoolNode *best;
  Fragment21PoolNode *jnode;
  s32 selected[16];
  s32 draw;
  s32 count;
  s32 i;
  s32 j;
  s32 min;
  s32 temp;
  u16 *flagp;
  flagp = &D_82508FF0.header.flags;

  pool = &D_82508FF0;
  count = 0;
  draw = 0;
  for (i = 0; i < 16; i++)
  {
    if (pool->nodes[i].phase != 0)
    {
      selected[count] = i;
      count++;
    }
  }

  for (i = 0; i < (count - 1); i++)
  {
    min = i;
    for (j = i + 1; j < count; j++)
    {
      best = &pool->nodes[selected[min]];
      jnode = &pool->nodes[selected[j]];
      if (jnode->unk_0A < best->unk_0A)
      {
        min = j;
      }
    }

    temp = selected[min];
    selected[min] = selected[i];
    selected[i] = temp;
  }

  for (i = 0; i < count; i++)
  {
    node = &pool->nodes[selected[i]];
    if (node->phase != 0)
    {
      if (((*flagp & 4) && (*flagp & 8)) && (node->kind == 1))
      {
        if (node->id == 1)
        {
          draw = 1;
          Gfx_SetScissorRect(&D_800D0510, D_82508FF0.scissor[0], D_82508FF0.scissor[1], D_82508FF0.scissor[2], D_82508FF0.scissor[3]);
        }
      }
      if (node->variant == 1)
      {
        func_82505A64(node, node->width - 0xE, node->height - 0x4E);
        func_825064A4(node);
      }
      else
      {
        func_82505A64(node, node->width - 0xE, node->height - 0xE);
        func_8250610C(node);
      }
    }
  }

  if (draw != 0)
  {
    Gfx_SetScissorRect(&D_800D0510, 0, 0, 0x280, 0x1E0);
  }
}

void func_82507AF4(void)
{
  int new_var;
  new_var = 1;
  if (D_82508FF0.header.state == 0)
  {
    D_82508FF0.header.state = new_var;
  }
}

void func_82507B18(void) {
    u16 *flag;
    Fragment21PoolNode *temp_v0;

    flag = &D_82508FF0.header.flags;
    temp_v0 = Fragment21_FindRecord(1, 1);
    func_82504C50(temp_v0, 1);
    *flag = *flag | 8;
}


s32 func_82507B58(void) {
    return D_82508FF0.header.state == 2;
}

/* mkdraft:func_82507B6C begin */


void func_82507B6C(s16 arg0, s16 arg1) {
    Fragment21Header *fields = &D_82508FF0.header;
    if (D_82508FF0.header.state == 2) {
        fields->state = 3;
        fields->unk_02 = 0;
        fields->unk_04 = 0;
        D_82508FF0.textArchive = arg0;
        D_82508FF0.textEntry = arg1;
    }
}
/* mkdraft:func_82507B6C end */


s32 func_82507BBC(void) {
    return D_82508FF0.header.state == 4;
}


/* mkdraft:func_82507BD0 begin */
void func_82507BD0(void) {
    Fragment21Header *fields = &D_82508FF0.header;
    s16 *state = &D_82508FF0.header.state;
    if (*state != 4) {
        return;
    }
    fields->state = 5;
    fields->unk_02 = 0;
    fields->unk_04 = 0;
}
/* mkdraft:func_82507BD0 end */

/* mkdraft:func_82507BFC begin */


void func_82507BFC(void) {
    Fragment21Header *fields = &D_82508FF0.header;
    s32 new_state = 6;
    u16 mask = 0xFFF7;
    if (D_82508FF0.header.state == 2 || D_82508FF0.header.state == 4) {
        fields->state = new_state;
        fields->unk_04 = 0;
        fields->unk_08 = 0;
        fields->flags = fields->flags & mask;
    }
}
/* mkdraft:func_82507BFC end */

/* mkdraft:func_82507C48 begin */


void func_82507C48(void) {
    Fragment21Header *fields = &D_82508FF0.header;
    s32 new_state = 6;
    u16 mask = 0xFFF7;
    if (D_82508FF0.header.state == 2 || D_82508FF0.header.state == 4) {
        fields->state = new_state;
        fields->unk_04 = 0;
        fields->unk_08 = 1;
        fields->flags = fields->flags & mask;
    }
}
/* mkdraft:func_82507C48 end */

void Fragment21_RequestClose(void) {
    Fragment21Header *pool = (Fragment21Header *)&D_82508FF0;

    if (pool->state == 2 || pool->state == 3) {
        func_82504D94(Fragment21_FindRecord(1, 1), 1);
        pool->flags = pool->flags | 8;
    }
}


s32 func_82507CF4(void) {
    return D_82508FF0.header.state == 0;
}

s32 Fragment21_SetRecordColorTransition(s32 record_id, u8 *target_color, s16 arg2, s16 arg3, s16 arg4, s16 arg5, void *arg6) {
    s32 updated = 0;
    Fragment21PoolNode *record;

    record = Fragment21_FindRecord(1, record_id);
    if (record != NULL) {
        memcpy(record->start_color, record->color, 4);
        memcpy(record->target_color, target_color, 4);
        record->unk_30 = arg2;
        record->unk_58 = arg3;
        record->unk_5A = arg4;
        record->unk_5C = arg5;
        record->next_image = arg6;
        record->frame = 0;
        updated = 1;
    }
    return updated;
}
