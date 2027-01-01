#include <stdio.h>
#include "global.h"
#include "4EE50.h"
#include "3A00.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: Util_ConvertAddrToVirtAddr is declared in memmap.h
// PORT: MainPool_AllocAligned is declared in main_pool.h

// PORT: the builder's state (bss at 0x80128090..0x80128120) is defined here with host types: it holds pointers.
/* 0x80128090 */ void *D_80128090;     // main-pool state the nodes are allocated from
/* 0x80128094 */ UiNode *D_80128094;   // the first top-level node: the tree UiScript_Build returns
/* 0x80128098 */ u8 *D_80128098;       // the command being run; NULL ends the script
/* 0x8012809C */ s32 D_8012809C;       // nesting depth
/* 0x801280A0 */ UiNode *D_801280A0[32]; // last node made at each depth

void func_8004E7AC(void);

// PORT: the command table (was lifted .data, N64 function addresses), defined here. Commands 3..14 are unused.
UiScriptOp D_80097150[20] = {
    /* 0x00 */ { func_8004E7AC, 4 }, // end
    /* 0x01 */ { UiScript_CmdOpenChildren, 4 }, // begin children of the last node
    /* 0x02 */ { UiScript_CmdCloseChildren, 4 }, // end children
    { NULL, 0 }, { NULL, 0 }, { NULL, 0 }, { NULL, 0 }, { NULL, 0 }, { NULL, 0 },
    { NULL, 0 }, { NULL, 0 }, { NULL, 0 }, { NULL, 0 }, { NULL, 0 }, { NULL, 0 },
    /* 0x0F */ { UiScript_CmdRoot, 0x10 }, // root
    /* 0x10 */ { UiScript_CmdGroup, 0x10 }, // group
    /* 0x11 */ { UiScript_CmdPanel, 0x34 }, // panel
    /* 0x12 */ { UiScript_CmdImage, 0x18 }, // image
    /* 0x13 */ { UiScript_CmdText, 0x24 }, // text
};

// Appends child to parent's circular child list.
/* Appends UI node `arg1` to the end of parent `arg0`'s circular child list (first child at +0x18, next/prev at +0x10/+0x14). Does nothing if either is NULL. */
void UiTree_AppendChild(UiNode *parent, UiNode *child) {
    UiNode *first;
    UiNode *last;

    if ((parent != NULL) && (child != NULL)) {
        first = parent->children;
        if (first == NULL) {
            parent->children = child;
            child->next = child;
            child->prev = child;
            return;
        }
        last = first->prev; // PORT: as the decomp (unk_10 = prev, unk_14 = next): the child goes last
        child->next = first;
        child->prev = last;
        first->prev = child;
        last->next = child;
    }
}

// Initializes the common node header. The node starts active and visible, alone in its sibling list.
/* Initializes UI node `arg0`: type `arg1`, four-character id `arg2`, rectangle `arg3`-`arg6`, status bits 1 and 2 set, alone in its sibling list, no children or callback.
 * Called by the node makers for type 0 (group), 1 (root), 2 (panel), 3 (image) and 4 (text). */
void UiTree_InitNode(UiNode *node, u8 type, s32 id, s16 x, s16 y, s16 width, s16 height) {
    if (node != NULL) {
        node->type = type;
        node->flags = 0;
        node->status = 0;
        node->id = id;
        node->x = x;
        node->y = y;
        node->width = width;
        node->height = height;
        node->status |= UI_NODE_STATUS_ACTIVE;
        node->next = node;
        node->prev = node;
        node->children = NULL;
        node->callback = NULL;
        node->userData = NULL;
        node->status |= UI_NODE_STATUS_VISIBLE;
    }
}

// Attaches a callback to node and calls it with event 0.
void UiNode_SetCallback(UiNode *node, UiNodeCallback callback, void *userData) {
    if (callback != NULL) {
        callback = (UiNodeCallback)Util_ConvertAddrToVirtAddr((uintptr_t)callback);
    }

    if (node != NULL) {
        node->userData = userData;
        node->callback = callback;
        if (callback != NULL) {
            callback(0, node);
        }
    }
}

// The node makers allocate from pool when it is given, else initialize the node passed in.
/* Allocates a 0x24-byte UI node from pool `arg0` (or uses `arg1` when `arg0` is 0) and initializes it as the type-1 root with id 'ROOT'. Returns the node.
 * Called by UiScript_CmdRoot. */
UiNode *UiTree_MakeRootNode(void *pool, UiNode *node) {
    if (pool != NULL) {
        node = MainPool_AllocAligned(pool, sizeof(UiNode), 4);
    }
    if (node != NULL) {
        UiTree_InitNode(node, UI_NODE_ROOT, 0x524F4F54, 0, 0, 0, 0);
    }
    return node;
}

UiNode *func_8004E3C8(void *pool, UiNode *node, s32 id, s16 x, s16 y, s16 width, s16 height) {
    if (pool != NULL) {
        node = MainPool_AllocAligned(pool, sizeof(UiNode), 4);
    }
    if (node != NULL) {
        UiTree_InitNode(node, UI_NODE_GROUP, id, x, y, width, height);
    }
    return node;
}

// PORT: the three colors are passed as their big-endian RGBA bytes (were s32 words read from the command).
UiPanelNode *func_8004E438(void *pool, UiPanelNode *panel, s32 id, s16 x, s16 y, s16 width, s16 height, s16 fillX,
                           s16 fillY, s16 fillWidth, s16 fillHeight, u16 image0Archive, u16 image0Entry,
                           u16 image1Archive, u16 image1Entry, u16 image2Archive, u16 image2Entry, u16 image3Archive,
                           u16 image3Entry, const u8 *fillColor, const u8 *fillColor2, const u8 *borderColor) {
    if (pool != NULL) {
        panel = MainPool_AllocAligned(pool, sizeof(UiPanelNode), 4);
    }
    if (panel != NULL) {
        panel->fillX = fillX;
        panel->fillY = fillY;
        panel->fillWidth = fillWidth;
        panel->fillHeight = fillHeight;
        panel->borderImages[0][0] = image0Archive;
        panel->borderImages[0][1] = image0Entry;
        panel->borderImages[1][0] = image1Archive;
        panel->borderImages[1][1] = image1Entry;
        panel->borderImages[2][0] = image2Archive;
        panel->borderImages[2][1] = image2Entry;
        panel->borderImages[3][0] = image3Archive;
        panel->borderImages[3][1] = image3Entry;
        memcpy(panel->fillColor, fillColor, 4);
        memcpy(panel->fillColor2, fillColor2, 4);
        memcpy(panel->borderColor, borderColor, 4);
        UiTree_InitNode(&panel->node, UI_NODE_PANEL, id, x, y, width, height);
    }
    return panel;
}

UiImageNode *func_8004E52C(void *pool, UiImageNode *image, s32 id, s16 x, s16 y, s16 width, s16 height, u16 archive,
                           u16 entry, u8 flags, u8 tiled, u8 tilesWide, u8 tilesHigh) {
    if (pool != NULL) {
        image = MainPool_AllocAligned(pool, sizeof(UiImageNode), 4);
    }
    if (image != NULL) {
        image->archive = archive;
        image->entry = entry;
        image->renderMode = 1;
        image->tiled = tiled;
        image->tilesWide = tilesWide;
        image->tilesHigh = tilesHigh;
        // PORT: the N64 stored the words -1 and 0xFF: white, and opaque black
        image->primColor[0] = image->primColor[1] = image->primColor[2] = image->primColor[3] = 0xFF;
        image->envColor[0] = image->envColor[1] = image->envColor[2] = 0;
        image->envColor[3] = 0xFF;
        image->animation = NULL;
        UiTree_InitNode(&image->node, UI_NODE_IMAGE, id, x, y, width, height);
        if (flags & 1) {
            image->node.flags |= 2;
        }
        if (flags & 2) {
            image->node.flags |= 1;
        }
    }
    return image;
}

UiTextNode *func_8004E610(void *pool, UiTextNode *text, s32 id, s16 x, s16 y, s16 width, s16 height, u16 font,
                          const u8 *color, const u8 *color2, u8 align, u8 alignHigh, u16 archive, u16 entry) {
    if (pool != NULL) {
        text = MainPool_AllocAligned(pool, sizeof(UiTextNode), 4);
    }

    if (text != NULL) {
        text->portText = NULL; // PORT
        text->font = font;
        switch (font) {
        case 1:
            text->spacing = 10;
            break;
        case 2:
            text->spacing = 12;
            break;
        case 4:
            text->spacing = 16;
            break;
        case 8:
            text->spacing = 20;
            break;
        case 16:
            text->spacing = 24;
            break;
        case 32:
            text->spacing = 32;
            break;
        default:
            text->spacing = -2;
            break;
        }

        text->spacing += 2;
        {
            s16 shifted_high = alignHigh << 4;
            text->align = shifted_high | (align & 0xF);
        }
        memcpy(text->color, color, 4);
        memcpy(text->color2, color2, 4);
        text->archive = archive;
        text->entry = entry;
        UiTree_InitNode(&text->node, UI_NODE_TEXT, id, x, y, width, height);
    }

    return text;
}

// Links a new node after the last one at the current depth (or under the parent opened by command 1).
/* Records node `arg0` at the current UI script depth (D_801280A0[D_8012809C]); at depth 0 it becomes the result root D_80128094 if there is none yet, otherwise it is appended as a child of the node recorded one level up.
 * Called by every node-making command of UiScript_Build's command table. */
void UiScript_AttachNode(UiNode *node) {
    s32 index;
    UiNode **entry;

    if (node != NULL) {
        index = D_8012809C;
        entry = &D_801280A0[index];
        entry[0] = node;
        if (index == 0) {
            if (D_80128094 == NULL) {
                D_80128094 = node;
            }
        } else {
            UiTree_AppendChild(entry[-1], node);
        }
    }
}

// Command 0: end of the script.
void func_8004E7AC(void) {
    D_80128098 = NULL;
}

// Command 1: the nodes that follow are children of the last node made.
/* UI script command 1 (4 bytes): the nodes that follow become children of the last node made (pushes the depth).
 * Slot 1 of UiScript_Build's command table D_80097150. */
void UiScript_CmdOpenChildren(void) {
    s32 i = D_8012809C;
    UiNode **table = D_801280A0;
    table[i + 1] = table[i];
    D_8012809C = i + 1;
    D_80128098 += 4;
}

// Command 2: back to the parent's level.
/* UI script command 2 (4 bytes): returns to the parent's level (pops the depth).
 * Slot 2 of UiScript_Build's command table D_80097150. */
void UiScript_CmdCloseChildren(void) {
    D_8012809C -= 1;
    D_80128098 += 4;
}

// Command 0xF (0x10 bytes): the root node.
/* UI script command 0xF (0x10 bytes): makes the root node (id 'ROOT') with UiTree_MakeRootNode and attaches it.
 * Slot 0xF of UiScript_Build's command table D_80097150. */
void UiScript_CmdRoot(void) {
    UiScript_AttachNode(UiTree_MakeRootNode(D_80128090, NULL));
    D_80128098 += 0x10;
}

// The header of the node commands: halfword command, then id (4), x (8), y (A), width (C), height (E).
// PORT: every command field is read big-endian through UI_CMD_* (was a struct read in place).

// Command 0x10 (0x10 bytes): a group node.
/* UI script command 0x10 (0x10 bytes): makes a type-0 group node (func_8004E3C8) with the command's id and rectangle and attaches it.
 * Slot 0x10 of UiScript_Build's command table D_80097150. */
void UiScript_CmdGroup(void) {
    u8 *cmd = D_80128098;

    UiScript_AttachNode(func_8004E3C8(D_80128090, NULL, UI_CMD_S32(cmd, 0x04), UI_CMD_S16(cmd, 0x08), UI_CMD_S16(cmd, 0x0A),
                                UI_CMD_U16(cmd, 0x0C), UI_CMD_U16(cmd, 0x0E)));
    D_80128098 += 0x10;
}

// Command 0x11 (0x34 bytes): a panel. 0x10 fill rectangle (4 halfwords), 0x18 four corner images (archive and
// entry halfwords), 0x28 fill color, 0x2C second fill color, 0x30 border color (RGBA).
/* UI script command 0x11 (0x34 bytes): makes a panel node (func_8004E438, type 2) from the command's rectangle, four corner images and colors and attaches it. UiPanelNode_Draw (//@src/4F800.c) fills it and draws its border.
 * Slot 0x11 of UiScript_Build's command table D_80097150. */
void UiScript_CmdPanel(void) {
    u8 *cmd = D_80128098;
    UiPanelNode *result;

    result = func_8004E438(D_80128090, NULL, UI_CMD_S32(cmd, 0x04), UI_CMD_S16(cmd, 0x08), UI_CMD_S16(cmd, 0x0A),
                           UI_CMD_U16(cmd, 0x0C), UI_CMD_U16(cmd, 0x0E), UI_CMD_S16(cmd, 0x10), UI_CMD_S16(cmd, 0x12),
                           UI_CMD_S16(cmd, 0x14), UI_CMD_S16(cmd, 0x16), UI_CMD_U16(cmd, 0x18), UI_CMD_U16(cmd, 0x1A),
                           UI_CMD_U16(cmd, 0x1C), UI_CMD_U16(cmd, 0x1E), UI_CMD_U16(cmd, 0x20), UI_CMD_U16(cmd, 0x22),
                           UI_CMD_U16(cmd, 0x24), UI_CMD_U16(cmd, 0x26), cmd + 0x28, cmd + 0x2C, cmd + 0x30);
    UiScript_AttachNode(&result->node);
    D_80128098 += 0x34;
}

// Command 0x12 (0x18 bytes): an image. 0x10 archive, 0x12 entry, 0x14 flags, 0x15 tiled, 0x16/0x17 tile grid.
/* UI script command 0x12 (0x18 bytes): makes an image node (func_8004E52C, type 3) from the command's archive, entry, flags and tile grid and attaches it. UiImageNode_Draw (//@src/4F800.c) draws it unscaled or tiled.
 * Slot 0x12 of UiScript_Build's command table D_80097150. */
void UiScript_CmdImage(void) {
    u8 *cmd = D_80128098;
    UiImageNode *result;

    result = func_8004E52C(D_80128090, NULL, UI_CMD_S32(cmd, 0x04), UI_CMD_S16(cmd, 0x08), UI_CMD_S16(cmd, 0x0A),
                           UI_CMD_U16(cmd, 0x0C), UI_CMD_U16(cmd, 0x0E), UI_CMD_U16(cmd, 0x10), UI_CMD_U16(cmd, 0x12),
                           UI_CMD_U8(cmd, 0x14), UI_CMD_U8(cmd, 0x15), UI_CMD_U8(cmd, 0x16), UI_CMD_U8(cmd, 0x17));
    UiScript_AttachNode(&result->node);
    D_80128098 += 0x18;
}

// Command 0x13 (0x24 bytes): a text. 0x10 font size code, 0x14 color, 0x18 second color, 0x1C/0x1D alignment,
// 0x20 archive, 0x22 entry.
/* UI script command 0x13 (0x24 bytes): makes a text node (func_8004E610, type 4) with the font size from func_8004EB1C, the command's colors, alignment and text entry, and attaches it. UiTextNode_Draw (//@src/4F800.c) draws it.
 * Slot 0x13 of UiScript_Build's command table D_80097150. */
void UiScript_CmdText(void) {
    u8 *cmd = D_80128098;
    s32 font;
    UiTextNode *result;

    font = func_8004EB1C(UI_CMD_S32(cmd, 0x10));
    result = func_8004E610(D_80128090, NULL, UI_CMD_S32(cmd, 0x04), UI_CMD_S16(cmd, 0x08), UI_CMD_S16(cmd, 0x0A),
                           UI_CMD_U16(cmd, 0x0C), UI_CMD_U16(cmd, 0x0E), font, cmd + 0x14, cmd + 0x18,
                           UI_CMD_U8(cmd, 0x1C), UI_CMD_U8(cmd, 0x1D), UI_CMD_U16(cmd, 0x20), UI_CMD_U16(cmd, 0x22));
    UiScript_AttachNode(&result->node);
    D_80128098 += 0x24;
}

/*
 * Returns value unchanged when value <= 0; otherwise returns 1 << (value + 31). MIPS variable shifts use
 * only the low 5 bits of the count, so for value 1-32 this is 1 << (value - 1) (inferred from the ISA, not
 * checked against a trace).
 * Called by ResourceManager_LoadTextureFile (//@src/4CC20.c) and UiScript_CmdText (same file).
 */
// Size code to font: 1 << (value - 1) for value > 0.
// PORT: the decomp's 1 << (value + 31) relies on the MIPS shift using the count's low five bits
s32 func_8004EB1C(s32 value) {
    s32 result = value;
    if (value > 0) {
        result = 1 << ((value + 31) & 31);
    }
    return result;
}

/*
 * Returns the u16 at arg0.
 * Called by ResourceManager_LoadTextureFile (//@src/4CC20.c).
 */
// The command at arg0 (PORT: read big-endian).
u16 func_8004EB38(u16 *arg0) {
    return UI_CMD_U16(arg0, 0);
}

/*
 * Returns the size field (unk_00) of the table entry D_80097154[*arg0], which is the size of the command at arg0.
 * Called by ResourceManager_LoadTextureFile (//@src/4CC20.c).
 * PC port (glc_cup_cards.c) walks command lists by adding this size.
 */
s32 func_8004EB40(u16 *arg0) {
    u16 index = UI_CMD_U16(arg0, 0);
    return D_80097150[index].size;
}

/* Runs a UI layout command stream and builds its tree of UI nodes, returning
 * the root. */
// Runs the layout script, allocating its nodes from pool, and returns the tree.
// PORT: pool and script are pointers (were s32)
UiNode *UiScript_Build(void *pool, void *script) {
    u8 *current;
    u16 index;

    D_80128090 = pool;
    D_80128094 = NULL;
    D_80128098 = (u8 *)Util_ConvertAddrToVirtAddr((uintptr_t)script);
    D_8012809C = 0;
    D_801280A0[0] = NULL;
    current = D_80128098;
    if (current != NULL) {
        do {
            index = UI_CMD_U16(current, 0);
            D_80097150[index].run();
            current = D_80128098;
        } while (current != NULL);
    }
    return D_80128094;
}

// PORT: see UiNode_As (4EE50.h). Logs the first mismatches only.
void UiNode_ReportType(const UiNode *node, u8 expected, const char *file, int line) {
    static s32 sReported = 0;

    if (sReported < 64) {
        sReported++;
        fprintf(stderr, "[ui] %s:%d: node '%c%c%c%c' is type %d, the code reads it as type %d\n", file, line,
                (node->id >> 24) & 0xFF, (node->id >> 16) & 0xFF, (node->id >> 8) & 0xFF, node->id & 0xFF, node->type,
                expected);
    }
}
