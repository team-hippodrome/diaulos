#include "global.h"
#include <stdio.h>
#include "fragment23.h"
#include "44E70.h"
#include "4F800.h"
#include "78D0.h"
#include "7A50.h"
#include "4CC20.h"
#include "8470.h"
#include "47580.h"
#include "3280.h"
#include "3A00.h"
#include "4EE50.h"
#include "4420.h"
#include "DiaulosPort.h" // PORT: Port_GbSaveDisturbed
#include "language_rom.h" // PORT: Port_GameTextString

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void UiTree_GetDrawOrigin(s16*);

// PORT: this object's .data and .bss that hold pointers, owned here at host size (0x82A01830..0x82A01A24 on the N64).
// The eye blink key lists ('EYES' image node animation, unk_func_800505AC: flags, entry count, entries); the same
// lists as the main menu's sMaikoBlinkKeys0..sMaikoBlinkAnim3.
static unk_func_800505AC_entry D_82A01830[4] = { { 0x3C, -1 }, { 2, 1 }, { 2, 2 }, { 2, 1 } };
static unk_func_800505AC D_82A01840 = { 1, 4, D_82A01830 };
static unk_func_800505AC_entry D_82A01848[6] = { { 0x28, -1 }, { 1, 1 }, { 1, 2 }, { 2, 1 }, { 2, 2 }, { 2, 1 } };
static unk_func_800505AC D_82A01860 = { 1, 6, D_82A01848 };
static unk_func_800505AC_entry D_82A01868[4] = { { 0x50, -1 }, { 2, 1 }, { 2, 2 }, { 2, 1 } };
static unk_func_800505AC D_82A01878 = { 1, 4, D_82A01868 };
static unk_func_800505AC_entry D_82A01880[4] = { { 0x78, -1 }, { 1, 1 }, { 1, 2 }, { 1, 1 } };
static unk_func_800505AC D_82A01890 = { 1, 4, D_82A01880 };
static unk_func_800505AC *sEyeAnimations[4] = { &D_82A01840, &D_82A01860, &D_82A01878, &D_82A01890 }; // D_82A01898

// The background render state (D_82A018B8, the same words as retail 0x82A018B8..0x82A018FF).
static Gfx sBackgroundDl[] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTexturePersp(G_TP_NONE),
    gsDPSetCombine(0x30FE61, 0x55FEF379),
    gsSPSetOtherMode(G_SETOTHERMODE_L, G_MDSFT_RENDERMODE, 29, 0x0F0A4000),
    gsDPSetPrimColor(0, 0, 0x87, 0x73, 0x64, 0xFF),
    gsDPSetEnvColor(0, 0, 0, 0xFF),
    gsSPGeometryMode(G_ZBUFFER | G_LIGHTING, 0),
    gsSPEndDisplayList(),
};

static Unk82A01990 sState;                    // D_82A01990..D_82A019C3
static Node_82A005D8 sControllerNodes[4];      // D_82A019C8: one per 'CNT1'..'CNT4' controller widget
static Fragment23PortStatus sPortStatus[4];   // D_82A01A08
static unk_func_80050528 sEyesCursor;         // D_82A01A18 (0xC bytes on the N64, 0x10 here)

#define NODE_INDEX(node) ((s32)(uintptr_t)(node)->userData)



/* mkdraft:func_82A00020 begin */

void func_82A00020(void)
{
    struct unk_D_82A019C8
    {
        s16 unk_00;
        s16 unk_02;
        s16 unk_04;
        s16 unk_06;
        s16 unk_08;
        s16 unk_0A;
        u8 unk_0C[4];
    };

    struct unk_D_82A019C8 *node;
    s32 index;
    s16 angle;
    s16 *pa;
    s32 count;
    u8 *p90;
    u32 *pb;

    pa = &D_82A018A8;
    p90 = (u8 *)&sState;
    pb = &D_82A018B0;

    for (node = (struct unk_D_82A019C8 *)sControllerNodes, angle = *pa, index = 0, count = 4; index != count; index++, node++)
    {
        s32 sin_index = ((u16)angle) >> 4;

        if (index != sState.sel)
        {
            node->unk_08 = 0;
            node->unk_00 += 0x400;
            node->unk_0A = (s16)(D_80087E50[((u16)node->unk_00) >> 4] * 10.0f);
        }
        else
        {
            node->unk_00 += 0x200;
            node->unk_08 = (s16)(D_80087E50[sin_index] * 10.0f);
            node->unk_0A = (s16)(D_80087E50[((u16)node->unk_00) >> 4] * 10.0f);
        }
    }

    (*pb)++;

    if (!(*pb % 60))
    {
        s16 rnd = (guRandom() % 513) + 512;

        angle = *pa, D_82A018AC = rnd;
    }

    angle += D_82A018AC;
    D_82A018A8 = angle;
}
/* mkdraft:func_82A00020 end */

extern s32 UiImageNode_IsAnimationOnLastFrame(UiImageNode *arg0); // PORT: as defined in src/4F800.c
// PORT: UiImageNode_PlayAnimation is declared by the port (merge)
s32 func_82A00178(s32 arg0, UiNode *arg1) {
    if ((arg0 != 0) && (arg0 == 1) && (UiImageNode_IsAnimationOnLastFrame((UiImageNode *)arg1) != 0)) {
        UiImageNode_PlayAnimation((UiImageNode *)arg1, sEyeAnimations[guRandom() & 3]);
    }
    return 0;
}

// PORT: Gfx_AllocDisplayList is declared in port_types.h
extern Mtx D_80094890;
extern GfxImage *GfxImage_GetCurrent(void); // PORT: returns the bound GfxImage (was s32)
// PORT: ResourceManager_GetTexture is declared in port_types.h

// Draws a textured band from (x0, y0) to (x1, y1) in an orthographic screen projection: a quad
// whose top edge spans x0 - 3 .. x0 + 4 at row y0 and bottom edge x1 - 3 .. x1 + 4 at row y1
// (texture s 0..224, t 2048..0), white vertices, decal RGBA combine and translucent surface
// mode, textured with the image ResourceManager_GetTexture(14, 1) returns. The projection setup and vertex
// order follow func_88100C80's gradient quad.
//@src/fragments/30/fragment30_16D4F0.c
// Old-style definition: func_82A005D8 passes y0 as an unconverted int (no sign extension of
// y + 8), and the callee reads the halfword back from its home slot.
void func_82A001DC(x0, y0, x1, y1)
    s32 x0;
    s16 y0;
    s32 x1;
    s16 y1;
{
    s32 temp; // FAKE: holds the screen dimensions pointer, then y0; diff score 28 without it (separate locals).
    GfxImage *image; // PORT: the screen dimensions pointer is a GfxImage pointer and does not fit temp
    Vtx *vertices;
    Mtx *matrix;
    void *viewport; // FAKE: Vp * reused for y1; diff score 8 without it (a separate y1 local). // PORT: a pointer (was 32-bit)

    image = GfxImage_GetCurrent();
    vertices = Gfx_AllocDisplayList(sizeof(Vtx) * 4);
    matrix = Gfx_AllocDisplayList(sizeof(Mtx) * 1);
    viewport = Gfx_AllocDisplayList(sizeof(Vp) * 1);

    Gfx_SetViewportDimensions((Vp *)viewport, image->width, image->height);

    gSPViewport(D_800D0510++, PORT_PHYS(viewport));

    guOrtho(matrix, 0.5f, image->width - 0.5f, image->height - 0.5f, 0.5f, -2.0f, 2.0f,
            1.0f);
    temp = y0;
    Gfx_SetVertexAttributes(&vertices[0], x0 - 3, temp, -1, 0, 2048, 0xFF, 0xFF, 0xFF, 0xFF);
    viewport = y1;
    Gfx_SetVertexAttributes(&vertices[1], x1 - 3, viewport, -1, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
    Gfx_SetVertexAttributes(&vertices[2], x0 + 4, temp, -1, 224, 2048, 0xFF, 0xFF, 0xFF, 0xFF);
    Gfx_SetVertexAttributes(&vertices[3], x1 + 4, viewport, -1, 224, 0, 0xFF, 0xFF, 0xFF, 0xFF);

    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gSPClearGeometryMode(D_800D0510++, G_ZBUFFER | G_LIGHTING);
    gDPSetCombineMode(D_800D0510++, G_CC_DECALRGBA, G_CC_DECALRGBA);
    gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gSPTexture(D_800D0510++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    gSPPerspNormalize(D_800D0510++, 0xFFFF);
    gSPMatrix(D_800D0510++, PORT_PHYS(matrix), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
    gSPMatrix(D_800D0510++, PORT_PHYS(&D_80094890), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    Texture_LoadBlock((u8 *)ResourceManager_GetTexture(14, 1));
    gSPVertex(D_800D0510++, PORT_PHYS(vertices), 4, 0);
    gSP2Triangles(D_800D0510++, 0, 2, 3, 0, 0, 3, 1, 0);
}

// One 0x10-byte record per D_82A01990 slot in sControllerNodes.

// Widget callback for slot arg1+0x20. Mode 0 saves the widget position into the slot's
// sControllerNodes record (angle = slot << 14). Mode 1 moves the widget to the record position plus
// its offset when the slot's D_82A01A0A byte is set, draws a band from it to the slot's
// D_82A01990 point, and for the selected slot (D_82A01990 word 0) centers the 0x74 image on
// it in D_82A01998/D_82A0199A; otherwise it clears flag 0x2 at arg1+2.
s32 func_82A005D8(s32 arg0, UiNode *arg1) {
    s32 slot = NODE_INDEX(arg1);
    Node_82A005D8 *node;
    u16 *widgetImage;
    u16 *cursorImage;
    s32 offset;

    node = &sControllerNodes[slot];
    switch (arg0) {
        case 0:
            node->angle = slot << 14;
            node->x = arg1->x;
            node->y = arg1->y;
            break;
        case 1:
            if (sPortStatus[slot].present != 0) {
                arg1->x = node->x + node->dx;
                arg1->y = node->y + node->dy;
                offset = (slot >= 2) ? 0x24 : 0x42;
                func_82A001DC(arg1->x + offset, arg1->y + 8, sState.points[slot].x, sState.points[slot].y);
                if (slot == sState.sel) {
                    widgetImage = (u16 *)ResourceManager_GetTexture(((UiImageNode *)arg1)->archive, ((UiImageNode *)arg1)->entry);
                    cursorImage = (u16 *)ResourceManager_GetTexture(0x74, 0);
                    sState.cursorX = arg1->x + widgetImage[0] / 2 - (cursorImage[0] * 2) / 2;
                    sState.cursorY = arg1->y + widgetImage[1] / 2 - cursorImage[1] / 2;
                }
            } else {
                arg1->status &= 0xFFFD;
            }
            break;
    }
    return 0;
}

s32 func_82A00784(s32 arg0, UiNode *arg1) { if (arg0 == 0) { arg1->status &= 0xFFFD; } return 0; }

s32 func_82A007A0(s32 arg0, UiNode *arg1) {
    s32 idx;
    Vec2s *point;

    idx = NODE_INDEX(arg1);
    if ((arg0 != 0) && (arg0 == 1)) {
        if (sPortStatus[idx].present != 0) {
            point = &sState.points[idx];
            UiTree_GetDrawOrigin(&point->x);
            point->x += arg1->x + 9;
            point->y += arg1->y + 14;
        } else {
            arg1->status &= ~2;
        }
    }
    return 0;
}

s32 func_82A0083C(s32 arg0, UiNode *arg1) {
    s32 index;
    index = NODE_INDEX(arg1);
    if ((arg0 != 0) && (arg0 == 1)) {
        if (sPortStatus[index].present != 0) {
            arg1->x = sControllerNodes[index].dx + sControllerNodes[index].x;
        } else {
            arg1->status &= 0xFFFD;
        }
    }
    return 0;
}

/* Saved text position for func_82A0089C at 0x82A01A24. linker_scripts/us/datamig_bss.ld
 * pins this object's .data there. It is defined in this file because IDO's
 * assembler gives the two stores one lui only for a symbol defined in the file.
 * FAKE: the one-element array, indexed by a variable, keeps IDO from loading the
 * address into a base register. */

static Vec2s sTextOrigin[1] = { 0 };
static char sPortMessage[0x200]; // PORT

// Widget callback. Mode 0 saves the position at +0x8 and stores
// Font_GetHeight(+0x24) + D_82A018B4 at +0x26. Mode 1 sets flag 2 while
// D_82A01994 is positive: it formats the text for +0x30 and D_82A01994 - 1, then
// restores x and offsets y by half of (+0x26 * text width - D_82A018B4).
// Otherwise it clears flag 2.
s32 func_82A0089C(s32 arg0, UiNode *arg1) {
    s32 i = 0; // FAKE: constant index written as a variable (see Vec2s)
    u32 width;
    s32 diff;
    u8 buffer[0x200];
    UiTextNode *text = (UiTextNode *)arg1;

    switch (arg0) {
        case 0:
            sTextOrigin[i].x = arg1->x;
            sTextOrigin[i].y = arg1->y;
            text->spacing = Font_GetHeight(text->font) + D_82A018B4;
            break;
        case 1:
            if (sState.count > 0) {
                arg1->status |= 2;
                text->entry = sState.count - 1;
                Text_FormatString(buffer, 0x200, text->archive, text->entry);
                // PORT: another program changed the Game Boy save while the game was running: the port's own message
                // (with the tags of the archive's messages: line height 26, letter spacing 1)
                if (Port_GbSaveDisturbed(sState.sel)) {
                    snprintf(sPortMessage, sizeof(sPortMessage), "<LINE,26><DIST,1>%s", Port_GameTextString("PORT_GB_SAVE_CHANGED"));
                    text->portText = sPortMessage;
                    width = Text_CountLines((u8 *)sPortMessage);
                } else {
                    width = Text_CountLines(buffer);
                }
                diff = text->spacing * width - D_82A018B4;
                arg1->x = sTextOrigin[i].x;
                arg1->y = sTextOrigin[i].y - diff / 2;
            } else {
                arg1->status &= ~2;
            }
            break;
    }
    return 0;
}

s32 func_82A009A0(s32 arg0) {
    s32 var_v1;

    var_v1 = US_JP(5, 2);
    switch (arg0) {
        case 1:
            var_v1 = US_JP(11, 5);
            break;
        case 2:
            var_v1 = US_JP(7, 3);
            break;
        case 3:
            var_v1 = US_JP(1, 0);
            break;
        case 4:
            var_v1 = US_JP(15, 7);
            break;
        case 5:
            var_v1 = US_JP(9, 4);
            break;
        case 6:
            var_v1 = US_JP(13, 6);
            break;
        case 7:
            var_v1 = US_JP(3, 1);
            break;
    }

    return var_v1;
}

#ifndef VERSION_JP
s32 func_82A00A04(s32 arg0, s32 arg1) {
    s32 var_v1;

    var_v1 = 4;
    switch (arg0) {
        case 1:
            var_v1 = 10;
            break;
        case 2:
            var_v1 = 6;
            break;
        case 3:
            var_v1 = 0;
            break;
        case 4:
            var_v1 = 14;
            break;
        case 5:
            var_v1 = 8;
            break;
        case 6:
            var_v1 = 12;
            break;
        case 7:
            var_v1 = 2;
            break;
    }

    if (arg1 != 0) {
        var_v1 = func_82A009A0(arg0);
    }

    return var_v1;
}
#endif

s32 func_82A00A90(Fragment23PortStatus *arg0) {
    s32 var_v1;

    var_v1 = 1;
    if ((arg0->cart == 0) && (arg0->pak != 2)) {
        var_v1 = 0;
    }
    return var_v1;
}

s32 func_82A00ABC(s32 arg0, UiNode *arg1) {
    s32 var_a1;
    s32 index;
    s16 dx;
    s16 dy;
    Node_82A005D8 *entry;

    index = NODE_INDEX(arg1);
#ifndef VERSION_JP
    if (index < 2) {
        var_a1 = 1;
    } else {
        var_a1 = 0;
    }
#endif
    switch (arg0) {
        case 0:
            ((UiImageNode *)arg1)->entry = func_82A00A04(sPortStatus[index].cart, var_a1);
            entry = &sControllerNodes[index];
            entry->unitPos.x = arg1->x;
            entry->unitPos.y = arg1->y;
            break;
        case 1:
            if (func_82A00A90(&sPortStatus[index]) != 0) {
                arg1->status |= 2;
                entry = &sControllerNodes[index];
                dx = entry->unitPos.x - entry->x;
                dy = entry->unitPos.y - entry->y;
                arg1->x = entry->dx + entry->x + dx;
                arg1->y = entry->dy + entry->y + dy;
            } else {
                arg1->status &= 0xFFFD;
            }
            break;
    }
    return 0;
}

u8 func_800060E8();
s8 func_8005D8CC(s32);
s8 func_8005D92C(s32);

void func_82A00BF4(void)
{
  s32 present;
  s32 i;

  present = func_800060E8() & 0xFF;
  for (i = 0; i != 4; i++)
  {
    sPortStatus[i].pak = func_8005D8CC(i);
    sPortStatus[i].cart = func_8005D92C(i);
    sPortStatus[i].present = (present & (1 << i)) != 0;
  }
}
extern void *UiScript_Load(s32);
extern void UiScript_LoadResources(u8* cursor, s32* errors);// PORT: as defined in game/src/4CC20.c
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: UiScript_Build is declared in 4EE50.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: UiNode_SetCallback is declared in 4EE50.h

// Loads the three scene models and binds their node callbacks. The setup state is a
// static of this function at 0x82A01990 (pinned in datamig_bss.ld); the other
// functions in this file reach the same words through D_82A01990..D_82A019C0.
// PORT: all of them use sState (a host struct; the lifted words were never written on the host).
void func_82A00C84(s32 arg0, s32 arg1) {
    s32 size;
    void *pool;
    void *node;
    s32 i;

    func_82A00BF4();
    sState.sel = arg0;
    sState.count = arg1;
    sState.cursorX = -1;
    sState.cursorY = -1;
    if ((sState.modelA = UiScript_Load(0x24)) != 0) {
        UiScript_LoadResources(sState.modelA, 0);
    }
    if ((sState.modelB = UiScript_Load(0xD)) != 0) {
        UiScript_LoadResources(sState.modelB, 0);
    }
    if ((sState.modelC = UiScript_Load(0x14)) != 0) {
        UiScript_LoadResources(sState.modelC, 0);
    }
    size = main_pool_get_available();
    pool = MainPool_AllocState(size, 0);
    sState.sceneA = UiScript_Build(pool, sState.modelA);
    sState.sceneB = UiScript_Build(pool, sState.modelB);
    sState.sceneC = UiScript_Build(pool, sState.modelC);
    MainPool_FinalizeAllocation(pool);
    UiNode_SetCallback(UiTree_FindNode(sState.sceneA, 0x4D534730), func_82A0089C, 0); // 'MSG0'
    node = UiTree_FindNode(sState.sceneB, 0x45594553); // 'EYES'
    UiNode_SetCallback(node, func_82A00178, 0);
    UiImageNode_SetAnimationCursor(node, (u8 *)&sEyesCursor);
    UiImageNode_PlayAnimation(node, sEyeAnimations[0]);
    for (i = 0; i < 4; i++) {
        UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x504C4731 + i), func_82A007A0, (void *)(uintptr_t)i); // 'PLG1'
        UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x434E5431 + i), func_82A005D8, (void *)(uintptr_t)i); // 'CNT1'
        UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x53445731 + i), func_82A0083C, (void *)(uintptr_t)i); // 'SDW1'
        UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x47425531 + i), func_82A00ABC, (void *)(uintptr_t)i); // 'GBU1'
    }
    UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x57494E30), func_82A00784, 0); // 'WIN0'
    UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x4D534730), func_82A00784, 0); // 'MSG0'
    UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x57494E31), func_82A00784, 0); // 'WIN1'
    UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x4D534731), func_82A00784, 0); // 'MSG1'
    UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x4142544E), func_82A00784, 0); // 'ABTN'
    for (i = 0; i < 4; i++) {
        UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x47424431 + i), func_82A00784, 0); // 'GBD1'
        UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x4E414D30 + i), func_82A00784, 0); // 'NAM0'
        UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x49443030 + i), func_82A00784, 0); // 'ID00'
        UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x45525230 + i), func_82A00784, 0); // 'ERR0'
        UiNode_SetCallback(UiTree_FindNode(sState.sceneC, 0x57415030 + i), func_82A00784, 0); // 'WAP0'
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
// PORT: GfxRect_DrawTextured is declared in 44E70.h

// Same code as fragment24's func_82B07C88 with resource 115 and display list
// D_82A018B8; GS sets no render mode or environment color.
//@src/fragments/24/fragment24_150C10.c
void func_82A01098(void) {
    s32 y;
    s32 row_y;
    u8 *texture;
    s32 offset;
    s32 row;

    texture = (u8 *)ResourceManager_GetTexture(115, 0);
    gSPDisplayList(D_800D0510++, sBackgroundDl);
    row = 0;
    row_y = 0;
    do {
        Gfx_LoadTextureBlock((*(u16 *)texture << 5) * row + Texture_GetData(texture), texture[4], texture[5],
                      *(u16 *)texture, 32, 1, 0, 0, 2, 7, 0, 0, 0);
        offset = 0;
        y = row_y;
        do {
            if (y < 480) {
                GfxRect_DrawTextured(0, y, 640, 32, 0, 0, 1024, 1024, 0);
            }
            offset += 128;
            y += 128;
        } while (offset != 512);
        row++;
        row_y += 32;
    } while (row != 4);
}
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: GfxRect_DrawTextured is declared in 44E70.h

// Draws the blinking cursor image 0x74 (mirrored in two halves) at (arg0, arg1); its primitive and environment colors
// cycle between D_82A01904 and D_82A0190C over 45 frames. arg2 advances the cycle.
// PORT: the decomp's u8 * color temporaries (IDO register fakes) are plain ints, and the PASTE macro wrapper that
// rewrote its callers' arguments is gone.
void func_82A011E4(s32 arg0, s16 arg1, s32 arg2) {
    u8 *resource;
    u8 *from;
    u8 *to;
    s32 elapsed;
    s32 time;
    s32 duration;
    s32 red;
    s32 green;
    s32 blue;
    s32 alpha;

    resource = (u8 *)ResourceManager_GetTexture(0x74, 0);
    if (resource != NULL) {
        if (arg2 != 0) {
            Texture_LoadBlock(resource);
            D_82A01900++;
        }
        elapsed = D_82A01900 % 45;
        if (elapsed < 30) {
            time = elapsed;
            duration = 30;
            from = D_82A01904;
            to = D_82A0190C;
        } else {
            time = elapsed - 30;
            duration = 15;
            from = D_82A0190C;
            to = D_82A01904;
        }
        elapsed = arg1;
        red = from[0] + ((to[0] - from[0]) * time) / duration;
        green = from[1] + ((to[1] - from[1]) * time) / duration;
        blue = from[2] + ((to[2] - from[2]) * time) / duration;
        gDPSetPrimColor(D_800D0510++, 0, 0, red, green, blue, 255);
        red = from[4] + ((to[4] - from[4]) * time) / duration;
        green = from[5] + ((to[5] - from[5]) * time) / duration;
        blue = from[6] + ((to[6] - from[6]) * time) / duration;
        alpha = from[7] + ((to[7] - from[7]) * time) / duration;
        gDPSetEnvColor(D_800D0510++, red, green, blue, alpha);
        GfxRect_DrawTextured(arg0, elapsed, *(s16 *)(resource + 0), *(s16 *)(resource + 2), 0, 0, 1024, 1024, 0);
        GfxRect_DrawTextured((s16)(*(u16 *)(resource + 0) + arg0), elapsed, *(u16 *)(resource + 0),
                             *(s16 *)(resource + 2), (*(u16 *)(resource + 0) - 1) << 5, 0, -1024, 1024, 0);
    }
}

void func_82A015C0(void) {
    BgStage_DrawFrame();
    func_82A01098();
    UiTree_Draw(sState.sceneC);
    UiTree_Draw(sState.sceneA);
    UiTree_Draw(sState.sceneB);
    gSPDisplayList(D_800D0510++, D_80094E38);
    func_82A011E4(sState.cursorX, sState.cursorY, 1);
    BgStage_AdvanceFrame();
}

s32 func_82A01654(s32 arg0) {
    s32 var_v1;
    s32 sp1C;
    var_v1 = arg0;
    switch (arg0) {
    case 0:
        sp1C = var_v1;
        if (StageContext_GetFadeMode() == 0) {
            var_v1 = 1;
        }
        break;
    case 1:
        break;
    case 2:
        sp1C = var_v1;
        if (StageContext_GetFadeMode() == 1) {
            var_v1 = 3;
        }
        break;
    }
    return var_v1;
}

s32 func_82A01654(s32);

void func_82A016C4(void) {
    s32 temp_v0;
    s32 var_s0;

    var_s0 = 0;
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(5);
    do {
        func_82A00020();
        func_82A015C0();
        temp_v0 = func_82A01654(var_s0);
        var_s0 = temp_v0;
    } while (temp_v0 != 3);
}

// PORT: StageContext_Allocate is declared in port_types.h
// PORT: StageContext_Activate is declared in port_types.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
extern u8 D_446E30;
// PORT: ResourceManager_Init is declared in port_types.h
extern u8 *Font_Init(s32 flags, s32 side);// PORT: as defined in game/src/47580.c
extern u8 D_1000000[];
extern u8 D_447D00[];
void func_80047610(void);
void func_8004C398(void);
void Gfx_FreeDisplayListBuffers(void);
s32 fragment23_main(uintptr_t arg0, uintptr_t arg1) {
    void *sp24; // PORT: a pointer (was 32-bit)

    main_pool_push_state(0x4641544C);
    Gfx_InitDisplayListBuffers(0x18000, 0);
    sp24 = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    ResourceManager_Init(0x103);
    ResourceManager_LoadTextureFile(0x73);
    ResourceManager_LoadTextureFile(0x74);
    ResourceManager_LoadTextureFile(0xE);
    Font_Init(0x1C, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, &D_446E30, D_447D00, 0);
    func_82A00C84((s32)arg0, (s32)arg1);
    StageContext_Activate(sp24);
    func_82A016C4();
    StageContext_Deactivate();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x4641544C);
    return 0;
}
