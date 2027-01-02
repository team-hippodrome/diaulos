#ifndef _4EE50_H_
#define _4EE50_H_

#include "global.h"

// The 2D UI layout system. A layout is a big-endian command stream stored in resource archive 6 (UiScript_Load);
// UiScript_Build (UiScript_Build) runs it and allocates a tree of UiNodes from a main-pool state. 4F800.c draws the
// tree (UiTree_Draw) and finds nodes by their four-character id (UiTree_FindNode), to which the screens attach
// callbacks (UiNode_SetCallback).
//
// PORT: the nodes are host structs. The N64 node held 32-bit pointers at 0x10..0x20 (a 0x24-byte header); here
// they are host pointers, so every field from 0x10 on moves. Code must reach nodes through these types, never through
// raw N64 offsets. The offsets below are the N64 ones, taken from the decomp's accesses (UiTree_InitNode..func_8004E610
// write every field; UiPanelNode_Draw, UiImageNode_* and UiTextNode_Draw read them).

typedef enum UiNodeType {
    /* 0 */ UI_NODE_GROUP,
    /* 1 */ UI_NODE_ROOT, // id 'ROOT'
    /* 2 */ UI_NODE_PANEL,
    /* 3 */ UI_NODE_IMAGE,
    /* 4 */ UI_NODE_TEXT
} UiNodeType;

// UiNode.status
#define UI_NODE_STATUS_ACTIVE (1 << 0)  // traversed: the callback runs and the node draws
#define UI_NODE_STATUS_VISIBLE (1 << 1) // the node's own graphic is drawn (children are traversed regardless)

typedef struct UiNode UiNode;
// Called with event 0 when attached (UiNode_SetCallback) and with event 1 before every draw.
typedef s32 (*UiNodeCallback)(s32 event, UiNode *node);

struct UiNode {
    /* 0x00 */ u8 type; // UiNodeType
    /* 0x01 */ u8 flags;
    /* 0x02 */ u16 status;
    /* 0x04 */ s32 id; // four characters, e.g. 'titl'
    /* 0x08 */ s16 x; // relative to the parent
    /* 0x0A */ s16 y;
    /* 0x0C */ s16 width;
    /* 0x0E */ s16 height;
    /* 0x10 */ UiNode *prev; // circular sibling list. PORT: the N64 code walks siblings through 0x14 (the decomp's
    /* 0x14 */ UiNode *next; // Node_8004ECD4.next); appending links a node before the first, so next is creation order
    /* 0x18 */ UiNode *children;
    /* 0x1C */ UiNodeCallback callback;
    /* 0x20 */ void *userData;
}; // size = 0x24 on the N64

// A filled box with a four-corner texture border (type 2, 0x48 bytes on the N64).
typedef struct UiPanelNode {
    /* 0x00 */ UiNode node;
    /* 0x24 */ s16 fillX;
    /* 0x26 */ s16 fillY;
    /* 0x28 */ s16 fillWidth;
    /* 0x2A */ s16 fillHeight;
    /* 0x2C */ u16 borderImages[4][2]; // archive and entry of the top-left, top-right, bottom-left, bottom-right corners
    /* 0x3C */ u8 fillColor[4];        // RGBA; alpha 0xFF selects a gradient to fillColor2 or a fill-mode rectangle
    /* 0x40 */ u8 fillColor2[4];
    /* 0x44 */ u8 borderColor[4];      // environment color of the border
} UiPanelNode;

// PORT: the image animation cursor and its key list (the decomp's own structs, pokestadiumgs src/4F800.h): the cursor
// holds a pointer, so it is reached through these fields rather than N64 offsets.
typedef struct unk_func_800505AC_entry {
    /* 0x00 */ s16 unk_00; // frames
    /* 0x02 */ s16 unk_02; // value
} unk_func_800505AC_entry;

typedef struct unk_func_800505AC {
    /* 0x00 */ u16 unk_00; // flags (bit 0: hold the last entry)
    /* 0x02 */ u16 unk_02; // entry count
    /* 0x04 */ unk_func_800505AC_entry *unk_04;
} unk_func_800505AC;

typedef struct unk_func_80050528 {
    /* 0x00 */ s16 unk_00; // frame counter
    /* 0x02 */ s16 unk_02; // entry index
    /* 0x04 */ u16 unk_04; // flags (bit 0: running)
    /* 0x06 */ u8 pad_06[2];
    /* 0x08 */ unk_func_800505AC *unk_08;
} unk_func_80050528;

// An image from an archive, drawn at its size or as a scaled grid of 16x16 tiles (type 3, 0x38 bytes on the N64).
typedef struct UiImageNode {
    /* 0x00 */ UiNode node;
    /* 0x24 */ u16 archive;
    /* 0x26 */ u16 entry;
    /* 0x28 */ u8 renderMode;   // low nibble: combiner (1 modulate by prim, 2 prim/env lerp); high nibble: render mode
    /* 0x29 */ u8 tiled;
    /* 0x2A */ u8 tilesWide;
    /* 0x2B */ u8 tilesHigh;
    /* 0x2C */ u8 primColor[4]; // RGBA
    /* 0x30 */ u8 envColor[4];
    /* 0x34 */ u8 *animation;   // animation cursor (UiImageNode_SetAnimationCursor), or NULL
} UiImageNode;

// A string from an archive (type 4, 0x34 bytes on the N64).
typedef struct UiTextNode {
    /* 0x00 */ UiNode node;
    /* 0x24 */ u16 font;
    /* 0x26 */ s8 spacing;
    /* 0x27 */ u8 align;     // low nibble: 0 centered, 1 right-aligned, else left-aligned
    /* 0x28 */ u8 color[4];  // RGBA
    /* 0x2C */ u8 color2[4]; // second color; two-cycle shading when it differs from color
    /* 0x30 */ u16 archive;
    /* 0x32 */ u16 entry;
    const char *portText; // PORT: a text of the port drawn instead of the archive's, or NULL
} UiTextNode;

// The RGBA colors of the nodes are byte arrays (R, G, B, A). The N64 code stores them as one 32-bit word 0xRRGGBBAA;
// on a little-endian host that word reverses the bytes, so set and read them through these.
static inline void UiColor_Set(u8 *color, u32 rgba) {
    color[0] = rgba >> 24;
    color[1] = rgba >> 16;
    color[2] = rgba >> 8;
    color[3] = rgba;
}
static inline u32 UiColor_Get(const u8 *color) {
    return ((u32)color[0] << 24) | ((u32)color[1] << 16) | ((u32)color[2] << 8) | color[3];
}

// Typed views of a node that the code knows the type of. PORT: the N64 code reached the subtype fields by offset;
// UiNode_ReportType logs a node whose type differs (a wrong guess in the port's typing), it never changes behavior.
void UiNode_ReportType(const UiNode *node, u8 expected, const char *file, int line);
static inline void *UiNode_As(void *node, u8 expected, const char *file, int line) {
    if (node != NULL && ((UiNode *)node)->type != expected) {
        UiNode_ReportType(node, expected, file, line);
    }
    return node;
}
#define UI_PANEL(n) ((UiPanelNode *)UiNode_As((n), UI_NODE_PANEL, __FILE__, __LINE__))
#define UI_IMAGE(n) ((UiImageNode *)UiNode_As((n), UI_NODE_IMAGE, __FILE__, __LINE__))
#define UI_TEXT(n) ((UiTextNode *)UiNode_As((n), UI_NODE_TEXT, __FILE__, __LINE__))

// One entry of the command table (D_80097150), indexed by a command's first halfword.
typedef struct UiScriptOp {
    void (*run)(void);
    s32 size; // bytes of the command, read by the validator (func_8004EB40)
} UiScriptOp;

// The commands are read in place from the big-endian layout. Offsets are into the command.
#define UI_CMD_U8(cmd, offset) (((u8 *)(cmd))[offset])
#define UI_CMD_U16(cmd, offset) ((u16)Port_ReadBE16((u8 *)(cmd) + (offset)))
#define UI_CMD_S16(cmd, offset) ((s16)Port_ReadBE16((u8 *)(cmd) + (offset)))
#define UI_CMD_S32(cmd, offset) ((s32)Port_ReadBE32((u8 *)(cmd) + (offset)))

extern UiScriptOp D_80097150[20];

typedef struct unk_func_8004E250 {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 unk_01;
    /* 0x02 */ u16 unk_02;
    /* 0x04 */ s32 unk_04;
    /* 0x08 */ s16 unk_08;
    /* 0x0A */ s16 unk_0A;
    /* 0x0C */ s16 unk_0C;
    /* 0x0E */ s16 unk_0E;
    /* 0x10 */ struct unk_func_8004E250 *unk_10;
    /* 0x14 */ struct unk_func_8004E250 *unk_14;
    /* 0x18 */ struct unk_func_8004E250 *unk_18;
    /* 0x1C */ s32 unk_1C;
    /* 0x20 */ void *unk_20;
} unk_func_8004E250; // size = 0x24

typedef struct unk_func_8004E438 {
    /* 0x00 */ unk_func_8004E250 unk_00;
    /* 0x24 */ s16 unk_24;
    /* 0x26 */ s16 unk_26;
    /* 0x28 */ s16 unk_28;
    /* 0x2A */ s16 unk_2A;
    /* 0x2C */ u16 unk_2C;
    /* 0x2E */ u16 unk_2E;
    /* 0x30 */ u16 unk_30;
    /* 0x32 */ u16 unk_32;
    /* 0x34 */ u16 unk_34;
    /* 0x36 */ u16 unk_36;
    /* 0x38 */ u16 unk_38;
    /* 0x3A */ u16 unk_3A;
    /* 0x3C */ s32 unk_3C;
    /* 0x40 */ s32 unk_40;
    /* 0x44 */ s32 unk_44;
} unk_func_8004E438; // size = 0x48

typedef struct unk_func_8004E52C {
    /* 0x00 */ unk_func_8004E250 unk_00;
    /* 0x24 */ u16 unk_24;
    /* 0x26 */ u16 unk_26;
    /* 0x28 */ u8 unk_28;
    /* 0x29 */ u8 unk_29;
    /* 0x2A */ u8 unk_2A;
    /* 0x2B */ u8 unk_2B;
    /* 0x2C */ s32 unk_2C;
    /* 0x30 */ s32 unk_30;
    /* 0x34 */ s32 unk_34;
} unk_func_8004E52C; // size = 0x38

typedef struct unk_func_8004E610 {
    /* 0x00 */ unk_func_8004E250 unk_00;
    /* 0x24 */ u16 unk_24;
    /* 0x26 */ s8 unk_26;
    /* 0x27 */ u8 unk_27;
    /* 0x28 */ s32 unk_28;
    /* 0x2C */ s32 unk_2C;
    /* 0x30 */ u16 unk_30;
    /* 0x32 */ u16 unk_32;
} unk_func_8004E610; // size = 0x34

typedef struct unk_D_80097154 {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ s32 unk_04;
} unk_D_80097154;

/* Function prototypes */
void UiTree_AppendChild(UiNode *parent, UiNode *child);
void UiNode_SetCallback(UiNode *node, UiNodeCallback callback, void *userData);
void UiScript_CmdOpenChildren(void);
void UiScript_CmdCloseChildren(void);
void UiScript_CmdRoot(void);
void UiScript_CmdGroup(void);
void UiScript_CmdPanel(void);
void UiScript_CmdImage(void);
void UiScript_CmdText(void);
s32 func_8004EB1C(s32 value);
u16 func_8004EB38(u16 *arg0);
s32 func_8004EB40(u16 *arg0);
UiNode *UiScript_Build(void *pool, void *script);


void UiScript_AttachNode(UiNode *node); // PORT: typed node (was s32)
s32 func_8004EB1C(s32 value);

#endif // _4EE50_H_
