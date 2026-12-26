#include "global.h"
extern Gfx D_80097218[];
#include "4F800.h"
#include "44E70.h"
#include "4AC10.h"
#include "4CC20.h"
#include "56F90.h"
#include "585D0.h"
#include "615D0.h"
#include "65820.h"
#include "dp_intro.h"
#include "8470.h"
#include "3280.h"
#include "3E40.h"
#include "47580.h"
#include "57C0.h"
extern void _bzero(void *, s32);
#include "4EE50.h"

// PORT: the draw state (lifted .data and bss on the N64) is defined here with host types.
/* 0x800971F0 */ UiNode *D_800971F0;      // the tree being drawn (UiTree_Draw)
/* 0x800971F4 */ UiPanelNode *D_800971F4; // the panel whose children are being drawn
/* 0x800971F8 */ UiImageNode *D_800971F8; // the image whose children are being drawn
/* 0x800971FC */ UiTextNode *D_800971FC;  // the text whose children are being drawn
/* 0x80128120 */ s32 D_80128120;          // depth of the offset stack
/* 0x80128128 */ u8 D_80128128[0x88];     // offset stack: (s16 x, s16 y) per depth


void UiNode_PushDrawOrigin(s32 arg0, s32 arg1) {
    s32 index;
    Pair4EC00G *entry;
    unk_func_8004EC00 *entry2;
    index = D_80128120;
    if (index < 0x1F) {
        entry = (Pair4EC00G *)(D_80128128 + index * 4);
        entry[1] = entry[0];
        D_80128120 = index + 1;
        index = D_80128120;
    }
    entry2 = (unk_func_8004EC00 *)(D_80128128 + index * 4);
    entry2->unk_00 = arg0;
    entry2->unk_02 = arg1;
}

void func_8004EC5C(void) { if (D_80128120 > 0) { D_80128120--; } }

// Returns 1 if (x, y) lies within x = -640..640 and y = -479..480, else 0.
// Callers (UiPanelNode_Draw, UiImageNode_DrawUnscaled, UiTextNode_Draw) branch past their following code when it returns 0.
s32 Ui_IsOnScreen(s16 x, s16 y) {
    s32 in_bounds = 1;

    if ((x < -640) || (x > 640)) {
        in_bounds = 0;
    } else if ((y < -479) || (y > 480)) {
        in_bounds = 0;
    }
    return in_bounds;
}

void UiNode_PushDrawOrigin(s32 arg0, s32 arg1);
// PORT: UiNode_DrawChildren is declared in 4F800.h
void func_8004EC5C(void);
// PORT: func_8004EE04 is declared in 4F800.h
void UiImageNode_Draw(UiNode *arg0, s32 arg1, s32 arg2);
void UiPanelNode_Draw(UiNode *node, s32 x, s32 y);
void UiTextNode_Draw(UiNode *node, s32 x, s32 y);
// PORT: the node drawers by UiNodeType (was lifted .data, N64 function addresses), defined here
typedef void (*UiNodeDrawFunc)(UiNode *node, s32 x, s32 y);
UiNodeDrawFunc D_80097200[6] = {
    UiNode_DrawChildren, func_8004EE04, UiPanelNode_Draw, UiImageNode_Draw, UiTextNode_Draw, NULL,
};

// Draws the children of arg0 at (arg1, arg2) plus each child's offset.
void UiNode_DrawChildren(UiNode *arg0, s32 arg1, s32 arg2) {
    UiNode *head;
    UiNode *node;
    UiNodeCallback callback;
    Pair4EC00G pair;
    s16 *coords;
    head = arg0->children;
    node = head;
    coords = (s16 *)pair.bytes;
    if (head != NULL) {
        do {
            UiNode_PushDrawOrigin(arg1, arg2);
            if (node->status & UI_NODE_STATUS_ACTIVE) {
                callback = node->callback;
                if (callback != NULL) {
                    callback(1, node);
                }
                pair = *(Pair4EC00G *)(D_80128128 + D_80128120 * 4);
                coords[0] += node->x;
                coords[1] += node->y;
                D_80097200[node->type](node, coords[0], coords[1]);
            }
            func_8004EC5C();
            node = node->next;
        } while (node != head);
    }
}

void func_8004EE04(UiNode *arg0, s32 arg1, s32 arg2) {
    arg1 += arg0->x;
    arg2 += arg0->y;
    UiNode_DrawChildren(arg0, arg1, arg2);
}

void Color_CopyRGB(u8 *arg0, const u8 *arg1) {
    arg0[0] = arg1[0];
    arg0[1] = arg1[1];
    arg0[2] = arg1[2];
}

void Color_PackRGBA5551(u16 *arg0, u8 *arg1)
{
  u8 r = arg1[0];
  u8 g = arg1[1];
  u8 b = arg1[2];
  g = (g >> 3) & 0x1F;
  b = (b >> 3) & 0x1F;
  r = r >> 3;
  *arg0 = (((r << 11) | (g << 6)) | (b << 1)) | 1;
}

void func_8004EE94(void) {
}

// Same layout as TextureRenderHeader in 4CC20.c: texture data begins after this eight-byte header.
//@src/4CC20.c

extern void Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);

// Draws the border of the width x height box at (x, y) from four corner textures. Each corner is drawn
// at its own size; the edges between corners are drawn with dsdx or dtdy 0, which repeats the
// corner texture's first column or row across the edge. The interior is not drawn.
// Draws nothing unless all four textures are non-NULL.
void Ui_DrawCornerTextureBorder(s32 x, s32 y, s32 width, s32 height, TextureRenderHeader *topLeft, TextureRenderHeader *topRight,
                   TextureRenderHeader *bottomLeft, TextureRenderHeader *bottomRight) {
    s32 right;
    s32 bottom;
    s16 first_corner_width;
    s16 first_corner_height;
    u8 *image;

    if ((topLeft != NULL) && (topRight != NULL) && (bottomLeft != NULL) && (bottomRight != NULL)) {
        image = Texture_GetData(topLeft);
        Gfx_LoadTextureBlock((u8 *)image, topLeft->format, topLeft->size, topLeft->width, topLeft->height, 1, 0, 2,
                      2, 0, 0, 0, 0);
        first_corner_width = topLeft->width;
        first_corner_height = topLeft->height;
        GfxRect_DrawTextured(x, y, first_corner_width, first_corner_height, 0, 0, 0x400, 0x400, 0);

        // Top edge, then the top-right corner.
        Gfx_LoadTextureBlock((u8 *)Texture_GetData(topRight), topRight->format, topRight->size, topRight->width, topRight->height, 1,
                      0, 2, 2, 0, 0, 0, 0);
        GfxRect_DrawTextured(topLeft->width + x, y, width - topLeft->width - topRight->width, topRight->height, 0, 0,
                             0, 0x400, 0);
        right = x + width;
        GfxRect_DrawTextured(right - topRight->width, y, topRight->width, topRight->height, 0, 0, 0x400, 0x400, 0);

        // Left edge, then the bottom-left corner.
        Gfx_LoadTextureBlock((u8 *)Texture_GetData(bottomLeft), bottomLeft->format, bottomLeft->size, bottomLeft->width,
                      bottomLeft->height, 1, 0, 2, 2, 0, 0, 0, 0);
        GfxRect_DrawTextured(x, topLeft->height + y, bottomLeft->width, height - topLeft->height - bottomLeft->height,
                             0, 0, 0x400, 0, 0);
        bottom = y + height;
        GfxRect_DrawTextured(x, bottom - bottomLeft->height, bottomLeft->width, bottomLeft->height, 0, 0, 0x400, 0x400,
                             0);

        // Bottom edge, right edge, then the bottom-right corner.
        Gfx_LoadTextureBlock((u8 *)Texture_GetData(bottomRight), bottomRight->format, bottomRight->size, bottomRight->width,
                      bottomRight->height, 1, 0, 2, 2, 0, 0, 0, 0);
        GfxRect_DrawTextured(bottomLeft->width + x, bottom - bottomLeft->height,
                             width - bottomLeft->width - bottomRight->width, bottomRight->height, 0, 0, 0, 0x400, 0);
        GfxRect_DrawTextured(right - bottomRight->width, topRight->height + y, bottomRight->width,
                             height - topRight->height - bottomRight->height, 0, 0, 0x400, 0, 0);
        GfxRect_DrawTextured(right - bottomRight->width, bottom - bottomRight->height, bottomRight->width,
                             bottomRight->height, 0, 0, 0x400, 0x400, 0);
    }
}


// Draws eight border pieces from one corner texture, mirrored across the box.
// The top row reverses T; the right column reverses S; edge interiors repeat one texel.
//@src/44E70.c
void Ui_DrawMirroredTextureBorder(s32 x, s32 y, s32 width, s32 height, TextureRenderHeader *texture) {
    s32 texture_s;
    s32 corner_width;
    s32 right;
    s32 vertical;

    if (texture != NULL) {
        Gfx_LoadTextureBlock((u8 *)Texture_GetData(texture), texture->format, texture->size,
                      texture->width, texture->height, 1, 0, 2, 2, 0, 0, 0, 0);
        vertical = (texture->height - 1) << 5;
        GfxRect_DrawTextured(x, y, texture->width, texture->height,
                             0, vertical, 1024, -1024, 0);
        corner_width = texture->width;
        texture_s = texture->width;
        texture_s = (texture_s - 1) << 5;
        vertical = (texture->height - 1) << 5;
        GfxRect_DrawTextured(corner_width + x, y, width - corner_width * 2, texture->height,
                             texture_s, vertical, 0, -1024, 0);
        corner_width = texture->width;
        texture_s = texture->width;
        right = x + width;
        texture_s = (texture_s - 1) << 5;
        vertical = (texture->height - 1) << 5;
        GfxRect_DrawTextured(right - corner_width, y, corner_width, texture->height,
                             texture_s, vertical, -1024, -1024, 0);
        // Left edge, followed by the bottom-left corner.
        GfxRect_DrawTextured(x, y + texture->height, texture->width, height - texture->height * 2,
                             0, 0, 1024, 0, 0);
        // Reuse the top-row texture coordinate for the bottom screen edge.
        vertical = y + height;
        GfxRect_DrawTextured(x, vertical - texture->height, texture->width, texture->height,
                             0, 0, 1024, 1024, 0);
        corner_width = texture->width;
        texture_s = texture->width;
        texture_s = (texture_s - 1) << 5;
        GfxRect_DrawTextured(corner_width + x, vertical - texture->height,
                             width - corner_width * 2, texture->height,
                             texture_s, 0, 0, 1024, 0);
        corner_width = texture->width;
        texture_s = texture->width;
        texture_s = (texture_s - 1) << 5;
        GfxRect_DrawTextured(right - corner_width, y + texture->height,
                             corner_width, height - texture->height * 2,
                             texture_s, 0, -1024, 0, 0);
        corner_width = texture->width;
        texture_s = texture->width;
        texture_s = (texture_s - 1) << 5;
        GfxRect_DrawTextured(right - corner_width, vertical - texture->height,
                             corner_width, texture->height,
                             texture_s, 0, -1024, 1024, 0);
    }
}

// PORT: StageContext_GetCurrent is declared in port_types.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
// Fills the panel interior, draws its texture border, then traverses child nodes.
void UiPanelNode_Draw(UiNode *base, s32 x, s32 y) {
    UiPanelNode *panel = (UiPanelNode *)base;
    s32 fill_value;
    u16 *key_fields;
    s32 same_keys;
    s32 fill_mode;
    s16 fill_y;
    s16 fill_x;
    UiPanelImageKey top_left;
    UiPanelImageKey top_right;
    UiPanelImageKey bottom_left;
    UiPanelImageKey bottom_right;
    u8 first_rgb[3];
    u8 second_rgb[3];
    u16 packed_fill;
    UiPanelTint tint;

    StageContext_GetCurrent();
    key_fields = (u16 *)&top_left;
    key_fields[0] = panel->borderImages[0][0];
    key_fields[1] = panel->borderImages[0][1];
    key_fields = (u16 *)&top_right;
    key_fields[0] = panel->borderImages[1][0];
    key_fields[1] = panel->borderImages[1][1];
    key_fields = (u16 *)&bottom_left;
    key_fields[0] = panel->borderImages[2][0];
    key_fields[1] = panel->borderImages[2][1];
    key_fields = (u16 *)&bottom_right;
    key_fields[0] = panel->borderImages[3][0];
    key_fields[1] = panel->borderImages[3][1];
    same_keys = 0;
    if (top_left.packed == top_right.packed && top_left.packed == bottom_left.packed &&
        top_left.packed == bottom_right.packed) {
        same_keys = 1;
    }
    if (panel->fillColor[3] != 0xFF) {
        fill_mode = 0;
    } else {
        panel->fillColor2[3] = 0xFF;
        if (memcmp(panel->fillColor2, panel->fillColor, 4) != 0) {
            fill_mode = 1;
        } else {
            fill_mode = 2;
        }
    }
    fill_x = panel->fillX + x;
    fill_y = panel->fillY + y;
    if (panel->node.status & UI_NODE_STATUS_VISIBLE) {
        if (Ui_IsOnScreen((s16)x, (s16)y) != 0 && panel->fillWidth > 0 && panel->fillHeight > 0) {
            switch (fill_mode) {
            case 0:
                gSPDisplayList(D_800D0510++, D_80094DB8);
                Gfx_FillRectRgba(fill_x, fill_y, panel->fillWidth, panel->fillHeight,
                                 panel->fillColor[0], panel->fillColor[1], panel->fillColor[2], panel->fillColor[3]);
                memcpy(tint.rgba, panel->borderColor, 4);
                break;
            case 1:
                Color_CopyRGB(first_rgb, panel->fillColor);
                Color_CopyRGB(second_rgb, panel->fillColor2);
                Ui_DrawGradientQuad(fill_x, fill_y, panel->fillWidth, panel->fillHeight, first_rgb, second_rgb);
                tint.packed = 0xFFFFFFFF;
                break;
            case 2:
                Color_PackRGBA5551(&packed_fill, panel->fillColor);
                gSPDisplayList(D_800D0510++, D_80094DE0);
                {
                    Gfx *color_packet = D_800D0510++;
                    color_packet->words.w0 = _SHIFTL(G_SETFILLCOLOR, 24, 8);
                    fill_value = packed_fill;
                    color_packet->words.w1 = ((u32)fill_value << 16) | fill_value;
                }
                // PORT: the packet keeps 10 bits of each coordinate, so a panel whose fill starts above or left of
                // the screen (How to play's picture frames as its pages slide) wraps its upper-left corner past the
                // lower-right one. The RDP draws no rows or columns then; the renderer drew the band between the
                // two, a white rectangle the height of the page. Leave it out as the RDP does.
                if (((fill_y + panel->fillHeight - 1) & 0x3FF) >= (fill_y & 0x3FF) &&
                    ((fill_x + panel->fillWidth - 1) & 0x3FF) >= (fill_x & 0x3FF)) {
                    Gfx *fill_packet = D_800D0510++;
                    // The RDP rectangle ends at the inclusive lower-right pixel.
                    fill_packet->words.w0 =
                        _SHIFTL(fill_y + panel->fillHeight - 1, 2, 10) |
                        (_SHIFTL(fill_x - (1 - panel->fillWidth), 14, 10) | _SHIFTL(G_FILLRECT, 24, 8)),
                    fill_packet->words.w1 = _SHIFTL(fill_x, 14, 10) | _SHIFTL(fill_y, 2, 10);
                }
                memcpy(tint.rgba, panel->borderColor, 4);
                break;
            }
            gSPDisplayList(D_800D0510++, D_80097218);
            gDPSetEnvColor(D_800D0510++, tint.channels.r, tint.channels.g, tint.channels.b, tint.channels.a);
            if (!same_keys) {
                Ui_DrawCornerTextureBorder(x, y, panel->node.width, panel->node.height,
                              (TextureRenderHeader *)ResourceManager_GetTexture(panel->borderImages[0][0], panel->borderImages[0][1]),
                              (TextureRenderHeader *)ResourceManager_GetTexture(panel->borderImages[1][0], panel->borderImages[1][1]),
                              (TextureRenderHeader *)ResourceManager_GetTexture(panel->borderImages[2][0], panel->borderImages[2][1]),
                              (TextureRenderHeader *)ResourceManager_GetTexture(panel->borderImages[3][0], panel->borderImages[3][1]));
            } else {
                Ui_DrawMirroredTextureBorder(x, y, panel->node.width, panel->node.height,
                              (TextureRenderHeader *)ResourceManager_GetTexture(panel->borderImages[2][0], panel->borderImages[2][1]));
            }
        }
    }
    D_800971F4 = panel;
    UiNode_DrawChildren(&panel->node, x, y);
    D_800971F4 = NULL;
}

// Selects the image combiner and render mode, then loads primary and environment colors.
void UiImageNode_SetRenderState(UiImageNode *node) {
    s32 enabled;
    Color_RGBA8 *primary;
    Color_RGBA8 *environment;

    primary = (Color_RGBA8 *)node->primColor;
    environment = (Color_RGBA8 *)node->envColor;
    enabled = 1;
    switch (node->renderMode & 0xF) {
    case 1:
        gSPDisplayList(D_800D0510++, D_80097250);
        gDPSetCombineMode(D_800D0510++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
        break;
    case 2:
        gSPDisplayList(D_800D0510++, D_80097250);
        gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
        break;
    default:
        enabled = 0;
        break;
    }
    if (enabled) {
        switch (node->renderMode & 0xF0) {
        default:
            gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
            break;
        case 0x10:
            gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
            break;
        case 0x20:
            gDPSetRenderMode(D_800D0510++, G_RM_TEX_EDGE, G_RM_TEX_EDGE2);
            break;
        }
        gDPSetPrimColor(D_800D0510++, 0, 0, primary->r, primary->g, primary->b, primary->a);
        gDPSetEnvColor(D_800D0510++, environment->r, environment->g, environment->b, environment->a);
    }
}

// PORT: Texture_DrawFlipped is declared in port_types.h
// Resolves the animated image entry, clips it, and draws at its native dimensions.
// Palette lookup is enabled only for CI images and restored before the default display list.
//@src/4CC20.c
void UiImageNode_DrawUnscaled(UiImageNode *node, s32 x, s32 y) {
    u16 flags;
    void *image_address; // PORT: a pointer (was 32-bit)
    s32 entry;
    Gfx *setup_packet;
    Gfx *restore_packet;
    Gfx *footer_packet;
    s32 animated_entry;
    u8 *animation;

    image_address = 0;
    entry = node->entry;
    flags = 0;
    if ((animation = node->animation) != NULL) {
        animated_entry = UiAnimationCursor_Step(animation);
        if (animated_entry >= 0) {
            entry = animated_entry;
        } else if (animated_entry == -1) {
            entry = -1;
        }
    }
    if (entry >= 0) {
        image_address = ResourceManager_GetTexture(node->archive, entry);
    }
    if (node->node.flags & 1) {
        flags = 1;
    }
    if (node->node.flags & 2) {
        flags |= 2;
    }
    if (node->node.flags & 4) {
        flags |= 0x100;
    }
    if (image_address != 0 && Ui_IsOnScreen((s16)x, (s16)y) != 0) {
        UiImageNode_SetRenderState(node);
        if (((u8 *)image_address)[4] == G_IM_FMT_CI) {
            setup_packet = D_800D0510++;
            gDPSetTextureLUT(setup_packet, G_TT_RGBA16);
        }
        Texture_DrawFlipped(x, y, image_address, 0, flags, 0);
        if (((u8 *)image_address)[4] == G_IM_FMT_CI) {
            restore_packet = D_800D0510++;
            gDPSetTextureLUT(restore_packet, G_TT_NONE);
        }
        footer_packet = D_800D0510++;
        gSPDisplayList(footer_packet, D_80094F50);
    }
}

// PORT: ResourceManager_GetCachedTiledImage is declared in 4CC20.h
// Scales a row-major grid of 16-by-16 RGBA16 tiles to the node dimensions.
// Each tile occupies 512 bytes in the image returned by the current resource pack.
//@src/4CC20.c
void UiImageNode_DrawTiled(UiImageNode *node, s32 x, s32 y) {
    s32 row;
    s32 column;
    s32 draw_x;
    f32 scale;
    f32 rounding;
    f32 vertical_scale;
    u8 *image_address; // PORT: a pointer (was s32)
    s32 tile_width;
    s32 tile_height;
    s32 dsdx;
    f32 unrounded;

    tile_width = node->tilesWide * 16;
    tile_height = node->tilesHigh * 16;
    if (tile_width > 0 && tile_height > 0) {
        scale = (f32)node->node.width / tile_width;
        vertical_scale = (f32)node->node.height / tile_height;
        image_address = ResourceManager_GetCachedTiledImage(node->entry);
        rounding = (16.0f * scale) > 0.0f ? 0.5f : -0.5f;
        unrounded = (16.0f * scale);
        tile_width = (s32)(rounding + unrounded);
        rounding = (16.0f * vertical_scale) > 0.0f ? 0.5f : -0.5f;
        unrounded = (16.0f * vertical_scale);
        tile_height = (s32)(rounding + unrounded);
        rounding = (1024.0f / scale) > 0.0f ? 0.5f : -0.5f;
        unrounded = 1024.0f / scale;
        dsdx = (s32)(rounding + unrounded);
        // Carry the inverse vertical texture step through the drawing loop.
        scale = 1024.0f / vertical_scale;
        rounding = scale > 0.0f ? 0.5f : -0.5f;
        gSPDisplayList(D_800D0510++, D_80097278);
        for (row = 0; row < node->tilesHigh; row++) {
            column = 0;
            if (node->tilesWide > 0) {
                draw_x = x;
                do {
                    gDPLoadTextureBlock(D_800D0510++, image_address + (node->tilesWide * row + column) * 512,
                                        G_IM_FMT_RGBA, G_IM_SIZ_16b, 16, 16, 0,
                                        G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
                    GfxRect_DrawTextured((s16)draw_x, (s16)(tile_height * row + y),
                                         (s16)tile_width, (s16)tile_height, 0, 0, (s16)dsdx,
                                         (s16)(s32)(rounding + scale), 0);
                    draw_x += tile_width;
                    column++;
                } while (column < node->tilesWide);
            }
        }
    }
}

void UiImageNode_Draw(UiNode *base, s32 arg1, s32 arg2) {
    UiImageNode *arg0 = (UiImageNode *)base;

    if (arg0->node.status & UI_NODE_STATUS_VISIBLE) {
        if (arg0->tiled == 0) {
            UiImageNode_DrawUnscaled(arg0, arg1, arg2);
        } else {
            UiImageNode_DrawTiled(arg0, arg1, arg2);
        }
    }
    D_800971F8 = arg0;
    UiNode_DrawChildren(&arg0->node, arg1, arg2);
    D_800971F8 = NULL;
}

// Loads and aligns resource text, applies font spacing and optional two-color rendering,
// then traverses child nodes through UiNode_DrawChildren.
//@src/47580.c
//@src/4CC20.c
void UiTextNode_Draw(UiNode *base, s32 x, s32 y) {
    UiTextNode *node = (UiTextNode *)base;
    u16 *archive_key;
    u8 *secondary_color;
    u8 *primary_color;
    char buffer[512];
    u16 font_id;
    s32 two_colors;
    s32 draw_x;
    s32 alignment;
    const char *text;
    s32 text_width;

    archive_key = &node->archive;
    two_colors = 0;
    draw_x = x;
    if (node->node.status & UI_NODE_STATUS_VISIBLE) {
        text = Text_FormatString(buffer, 512, archive_key[0], node->entry);
        font_id = node->font;
        if (font_id != 0 && text != NULL) {
            text_width = Font_MeasureTextExtent(font_id, 0, text);
            alignment = UiText_GetAlignment(node->align);
            switch (alignment) {
                case 0:
                    draw_x = x - text_width / 2;
                    break;
                case 1:
                    draw_x = x - text_width;
                    break;
            }
            if (Ui_IsOnScreen((s16)draw_x, (s16)y) != 0) {
                Font_ResetDrawState();
                secondary_color = node->color2;
                Font_SetActive(node->font, 0);
                Font_SetLineHeight(node->spacing);
                primary_color = node->color;
                Font_SetEnvColor(primary_color[0], primary_color[1], primary_color[2], primary_color[3]);
                if (memcmp(secondary_color, node->color, 4) != 0) {
                    two_colors = 1;
                    Font_EnableTwoCycleTexturing();
                    Font_SetPrimColor(secondary_color[0], secondary_color[1],
                                      secondary_color[2], secondary_color[3]);
                }
                Font_Printf(draw_x, y, text);
                if (two_colors) {
                    Font_DisableTwoCycleTexturing();
                }
                Font_EndDraw();
            }
        }
    }
    D_800971FC = node;
    UiNode_DrawChildren(&node->node, x, y);
    D_800971FC = NULL;
}

// Draws the tree arg0 if it is active.
void UiTree_Draw(UiNode *arg0) {
    if (arg0 != NULL && (arg0->status & UI_NODE_STATUS_ACTIVE)) {
        D_80128120 = 0;
        *(s16 *)(D_80128128 + 0) = 0;
        *(s16 *)(D_80128128 + 2) = 0;
        D_800971F0 = arg0;
        if (arg0->callback != NULL) {
            arg0->callback(1, arg0);
        }
        func_8004EE04(arg0, 0, 0);
        D_800971F0 = NULL;
    }
}

// Finds the node with id arg1 in the tree arg0, depth first.
UiNode *func_80050428(UiNode *arg0, s32 arg1) {
    UiNode *first;
    UiNode *node;
    UiNode *result;
    result = NULL;
    first = arg0->children;
    if (arg1 == arg0->id) {
        result = arg0;
    } else {
        node = first;
        if (first != NULL) {
            do {
                result = func_80050428(node, arg1);
                if (result != NULL) break;
                node = node->next;
            } while (node != first);
        }
    }
    return result;
}

UiNode *UiTree_FindNode(UiNode *arg0, s32 arg1) {
    return func_80050428(arg0, arg1);
}

// PORT: v0 is the caller's; fragment44 reads it only as `r * 0` / an empty `if` (matching fakes).
void UiTree_GetDrawOrigin(s16 *arg0) {
    if (D_800971F0 != NULL) {
        arg0[0] = *(s16 *)(D_80128128 + D_80128120 * 4);
        arg0[1] = *(s16 *)(D_80128128 + D_80128120 * 4 + 2);
        return;
    }
    arg0[0] = 0;
    arg0[1] = 0;
}

u8 UiText_GetAlignment(u8 arg0) {
    return arg0 & 0xF;
}

// PORT: the cursor functions reach unk_func_80050528 / unk_func_800505AC through their fields (were N64 offsets and
// a 32-bit animation address), as the decomp's current src/4F800.c does.
void func_80050528(u8 *arg0) {
    ((unk_func_80050528 *)arg0)->unk_00 = 0;
    ((unk_func_80050528 *)arg0)->unk_04 = 1;
    ((unk_func_80050528 *)arg0)->unk_08 = NULL;
}

void UiImageNode_SetAnimationCursor(UiImageNode *arg0, u8 *arg1) {
    if (arg0 != NULL) {
        func_80050528(arg1);
        arg0->animation = arg1;
    }
}

void UiImageNode_PlayAnimation(UiImageNode *arg0, void *arg1) {
    if (arg0 != NULL) {
        unk_func_80050528 *value = (unk_func_80050528 *)arg0->animation;
        if (value != NULL) {
            value->unk_00 = -1;
            value->unk_02 = 0;
            value->unk_08 = (unk_func_800505AC *)arg1;
        }
    }
}

// Advances the entry index at duration boundaries and returns the next frame counter.
// The header stores flags, an entry count, and the address of four-byte entries.
// UiAnimationCursor_Step stores the returned counter and reads the selected entry value.
s32 UiAnimationCursor_NextFrame(u8 *cursor) {
    unk_func_80050528 *c = (unk_func_80050528 *)cursor;
    unk_func_800505AC *animation_data;
    unk_func_800505AC_entry *entry;
    s16 next_frame;

    next_frame = c->unk_00 + 1;
    animation_data = c->unk_08;
    entry = &animation_data->unk_04[c->unk_02];
    if (next_frame >= entry->unk_00) {
        if (animation_data->unk_00 & 1) {
            c->unk_02 = c->unk_02 + 1;
            next_frame = 0;
            if (c->unk_02 >= c->unk_08->unk_02) {
                c->unk_02--;
                next_frame = c->unk_00;
            }
        } else {
            c->unk_02 = c->unk_02 + 1;
            next_frame = 0;
            if (c->unk_02 >= animation_data->unk_02) {
                c->unk_02 = 0;
            }
        }
    }
    return next_frame;
}

// Updates an enabled cursor and returns its entry value, or -2 when no animation is active.
s32 UiAnimationCursor_Step(u8 *cursor) {
    unk_func_80050528 *c = (unk_func_80050528 *)cursor;
    s32 result = -2;

    if (c->unk_04 & 1) {
        if (c->unk_08 != NULL) {
            c->unk_00 = UiAnimationCursor_NextFrame(cursor);
            result = c->unk_08->unk_04[c->unk_02].unk_02;
        }
    }
    return result;
}

s32 UiImageNode_IsAnimationOnLastFrame(UiImageNode *arg0) {
    s32 result = 0;
    unk_func_80050528 *value;
    unk_func_800505AC *sub;
    value = (unk_func_80050528 *)arg0->animation;
    if (value != NULL) {
        sub = value->unk_08;
        if (sub != NULL) {
            if (value->unk_02 + 1 == sub->unk_02) {
                if (sub->unk_04[value->unk_02].unk_00 == value->unk_00 + 1) result = 1;
            }
        }
    }
    return result;
}

// PORT: Util_ConvertAddrToVirtAddr is declared in memmap.h
extern void Sched_InitClientQueue();
extern void Sched_AddClient();
// PORT: C-owned host pointers (were extern s32 D_801281B0 / D_801281B4)
GbEmuClient *gGbEmuClient;
GbAudioClient *gGbAudioClient;

void GbTower_AudioThread(s32 arg0) {
    CallbackThread_80050700 callback = (CallbackThread_80050700)Util_ConvertAddrToVirtAddr(D_815097B0);
    __osSetFpcCsr(0x01000C01);
    Sched_InitClientQueue(gGbAudioClient, 0, 1);
    Sched_AddClient(gGbAudioClient);
loop:
    Sched_WaitClientQueue(gGbAudioClient);
    if (gSched.shutdownCounter >= 0x15) {
        goto loop;
    }
    callback(gGbAudioClient);
    goto loop;
}

void GbTower_EmuThread(s32 arg0) {
    CallbackThread_800507B8 callback1 = (CallbackThread_800507B8)Util_ConvertAddrToVirtAddr(D_81509440);
    CallbackThread_800507B8 callback2 = (CallbackThread_800507B8)Util_ConvertAddrToVirtAddr(D_81509674);
    __osSetFpcCsr(0x01000C01);
    Sched_InitClientQueue(gGbEmuClient, 0, 1);
    Sched_AddClient(gGbEmuClient);
    callback1(gGbEmuClient);
    osStartThread(&gGbAudioClient->thread);
loop:
    Sched_WaitClientQueue(gGbEmuClient);
    if (gSched.shutdownCounter >= 0x15) {
        goto loop;
    }
    callback2(gGbEmuClient);
    goto loop;
}

// PORT: main_pool_alloc is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h

// PORT: ResourceManager_Init is declared in port_types.h
extern u8 *Icon_LoadForPokemon(u8 *, s32, u8 *);
extern void func_8004C398(void);
// Builds six 40-by-40 RGBA16 party-icon slots for the GB Tower state at +0x2204.
// Deck_ReadEntries supplies the party records; Icon_LoadForPokemon renders each icon.
//@src/615D0.c
//@src/4CC20.c
u8 *GbTower_LoadPartyIcons(void) {
    u8 *result;
    u8 *allocated;
    s32 port;
    u8 party[6][88];
    u8 *handle;
    s32 count;
    s32 i;
    u8 *cursor;

    allocated = (u8 *)main_pool_alloc(19200, 0);
    result = NULL;
    if (allocated != NULL) {
        port = GbSave_GetActivePort();
        _bzero(allocated, 19200);
        if (port != -1) {
            main_pool_push_state(0x6769636E);
            if (GbSave_LoadMainSaveBuffer(port) != 0) {
                handle = Deck_Open(32, port, 0, 0);
                count = Deck_ReadEntries(party[0], 6, handle);
                Deck_Close(handle);
                ResourceManager_Init(8);
                cursor = allocated;
                for (i = 0; i < count; i++) {
                    Icon_LoadForPokemon(cursor, 0, party[i]);
                    cursor += 3200;
                }
                func_8004C398();
                result = allocated;
            }
            main_pool_pop_state(0x6769636E);
        }
    }
    return result;
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_alloc is declared in main_pool.h
extern void Fragment_Load(s32, void *, void *);
extern void *Font_OpenArchive(void);// PORT: as defined in game/src/47580.c
// PORT: Font_GetFontAsset is declared in 47580.h

// Same code as Pokemon Stadium's GbTower_Start (src/gb_tower_audio.c): allocates the
// emulator state (D_801281B0) and audio thread (D_801281B4), loads the fragment at
// 0x81500000, and starts both threads. GS takes both fonts from the archive returned
// by Font_OpenArchive, stores GbTower_LoadPartyIcons's result at 0x2204, and keeps the poll mask
// in D_801281B8.
void GbTower_Start(void *arg0) {
    void *archive;

    main_pool_push_state(0x4742454D);
    gGbEmuClient = main_pool_alloc(sizeof(GbEmuClient), 0);
    gGbAudioClient = main_pool_alloc(sizeof(GbAudioClient), 0);
    Fragment_Load((((u32)D_81500000 & 0x0FF00000) >> 20) - 0x10, D_15877A0, D_15B9B60);
    archive = Font_OpenArchive();
    gGbEmuClient->font1 = (u8 *)Font_GetFontAsset(archive, 1);
    gGbEmuClient->font2 = (u8 *)Font_GetFontAsset(archive, 2);
    gGbEmuClient->partyIcons = (u16 (*)[6][0x640])GbTower_LoadPartyIcons();
    memcpy(&gGbEmuClient->buttonBindings, arg0, GB_EMU_CLIENT_LAUNCH_SIZE);
    osCreateMesgQueue(&gGbEmuClient->queue, &gGbEmuClient->exitMesg, 1);
    osCreateThread(&gGbAudioClient->thread, 10, GbTower_AudioThread, NULL,
                   gGbAudioClient->stack + sizeof(gGbAudioClient->stack), 17);
    osCreateThread(&gGbEmuClient->thread, 8, GbTower_EmuThread, NULL,
                   gGbEmuClient->stack + sizeof(gGbEmuClient->stack), 15);
    D_801281B8 = GbTower_SetPollMask(0);
    osStartThread(&gGbEmuClient->thread);
}


void *GbTower_RecvExitMesg(void) {
    void *sp1C;

    osRecvMesg(&gGbEmuClient->queue, &sp1C, 1);
    return sp1C;
}

extern void Sched_RemoveClient();
// PORT: main_pool_pop_state is declared in main_pool.h
void GbTower_Stop(void *arg0) {
    memcpy(arg0, &gGbEmuClient->buttonBindings, GB_EMU_CLIENT_LAUNCH_SIZE);
    GbTower_SetPollMask(D_801281B8);
    osViBlack(1);
    Display_ApplyPendingVideoMode();
    Sched_RemoveClient(gGbEmuClient);
    Sched_RemoveClient(gGbAudioClient);
    osDestroyThread(&gGbEmuClient->thread);
    osDestroyThread(&gGbAudioClient->thread);
    main_pool_pop_state(0x4742454D);
}
