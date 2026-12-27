#include "229E0.h"
#include "40600.h"
#include "port_endian.h"
#include <stdio.h>


/*
 * PORT: the geo layout processor, rewritten for the host after Stadium 1's (Stadion's game/src/geo_layout.c), whose
 * command set and layouts this one shares; Stadium 2 adds commands 0x27 to 0x2A, and 0x17 takes a flag.
 *
 * On the N64 the command pointer, the return stack and the node list are s32 words (D_80126520, D_80126458,
 * D_80126498). Here they hold host pointers, in typed statics. Layouts are read where they lie, in one of three forms
 * (gGeoPacked):
 *   1: big-endian ROM words with 32-bit link addresses: model blobs and byte-typed lifted data;
 *   2: lifted data typed as 32-bit words: the same words in host byte order;
 *   0: anything else, read as host words.
 * Pointers in a layout are 32-bit N64 addresses. Data pointers are resolved here with Util_ConvertAddrToVirtAddr; display lists are
 * kept as N64 addresses, which the display list translator resolves when it draws them.
 */
int Lift_IsRaw(const void *host);
int Lift_ScalarSize(const void *host);
int Lift_IsLifted(const void *host);
// PORT: Port_VIsRaw is declared in memmap.h

static S1_MainPoolState *sGeoPool;          // D_80126450
static S1_GraphNode *sGeoRootNode;          // D_80126454
static uintptr_t sGeoStack[16];             // D_80126458: return addresses and saved indices
static S1_GraphNode *sGeoNodeList[32];      // D_80126498
static s16 sGeoNodeIndex;                   // D_80126518
static s16 sGeoStackIndex;                  // D_8012651A
static s16 sGeoReturnIndex;                 // D_8012651E
static u8 *sGeoCmd;                         // D_80126520
static int sGeoForm;

static void GeoSetCmd(u8 *p) {
    sGeoCmd = p;
    if (p == NULL) {
        sGeoForm = 0;
    } else if (Port_VIsRaw(p) || Lift_IsRaw(p)) {
        sGeoForm = 1;
    } else if (Lift_ScalarSize(p) == 4) {
        sGeoForm = 2;
    } else {
        sGeoForm = Lift_IsLifted(p) ? 1 : 0;
    }
}

static u32 GeoWord(s32 offset) {
    u32 w = *(u32 *)&sGeoCmd[offset & ~3];
    return sGeoForm == 1 ? PORT_BE32(w) : w;
}

#define GL_U8(offset) ((u8)(GeoWord(offset) >> (24 - 8 * ((offset) & 3))))
#define GL_S16(offset) ((s16)(GeoWord(offset) >> (16 - 8 * ((offset) & 2))))
#define GL_U32(offset) GeoWord(offset)
#define GL_ADDR(offset) ((uintptr_t)GeoWord(offset))
// A null address stays NULL: the N64 passes these words through as they are, and Util_ConvertAddrToVirtAddr would turn 0 into
// KSEG0 0x80000000 (a model with no palette table but count1 = 1, shiny Charmander, then crashed recolouring it).
#define GL_DATA(offset) (GL_ADDR(offset) != 0 ? (void *)Util_ConvertAddrToVirtAddr(GL_ADDR(offset)) : NULL)
#define GL_GFX(offset) ((Gfx *)GL_ADDR(offset))
#define GL_VEC3S(offset) (&(S1_Vec3s){ GL_S16(offset), GL_S16((offset) + 2), GL_S16((offset) + 4) })

// The value of a pointer variable at N64 address addr (commands 0x27 and 0x2A jump through one).
static uintptr_t GeoReadPointerVar(uintptr_t addr) {
    u8 *p = (u8 *)Util_ConvertAddrToVirtAddr(addr);
    if (p == NULL) {
        return 0;
    }
    if (Port_VIsRaw(p) || Lift_IsRaw(p)) {
        return PORT_BE32(*(u32 *)p);
    }
    if (Lift_ScalarSize(p) == 4) {
        return *(u32 *)p;
    }
    return *(uintptr_t *)p;
}

// 0x00: branch and link, saving the node index and return index
void geo_layout_cmd_branch_and_link(void) {
    sGeoStack[sGeoStackIndex++] = (uintptr_t)(sGeoCmd + 8);
    sGeoStack[sGeoStackIndex++] = (sGeoNodeIndex << 16) + sGeoReturnIndex;
    sGeoReturnIndex = sGeoStackIndex;
    GeoSetCmd(GL_DATA(4));
}

// 0x2A: branch and link through a pointer variable
void geo_layout_cmd_2A(void) {
    uintptr_t target = GeoReadPointerVar(GL_ADDR(4));
    sGeoStack[sGeoStackIndex++] = (uintptr_t)(sGeoCmd + 8);
    sGeoStack[sGeoStackIndex++] = (sGeoNodeIndex << 16) + sGeoReturnIndex;
    sGeoReturnIndex = sGeoStackIndex;
    GeoSetCmd((u8 *)Util_ConvertAddrToVirtAddr(target));
}

// 0x01: end of a layout: return from the last branch and link
/* Geo layout command 0x01 (entry 1 of the command table D_80094BB4): ends a layout by unwinding to the frame of the
 * last branch and link, restoring the saved node index (D_80126518), frame base (D_8012651E) and return address. At the end
 * of the top-level layout the restored address is 0, which stops process_geo_layout. */
void geo_layout_cmd_end(void) {
    sGeoStackIndex = sGeoReturnIndex;
    sGeoStackIndex--;
    sGeoReturnIndex = sGeoStack[sGeoStackIndex] & 0xFFFF;
    sGeoNodeIndex = (u32)sGeoStack[sGeoStackIndex] >> 16;
    sGeoStackIndex--;
    GeoSetCmd((u8 *)sGeoStack[sGeoStackIndex]);
}

// 0x02: jump
void geo_layout_cmd_jump(void) {
    GeoSetCmd(GL_DATA(4));
}

// 0x03: branch
/* Geo layout command 0x03 (entry 3 of the command table D_80094BB4): pushes the address of the next command
 * (current + 8) and jumps to the segmented address in the command's second word; geo_layout_cmd_return (0x04) pops it.
 * Operation fully determined by the body. */
void geo_layout_cmd_branch(void) {
    sGeoStack[sGeoStackIndex++] = (uintptr_t)(sGeoCmd + 8);
    GeoSetCmd(GL_DATA(4));
}

// 0x27: branch through a pointer variable
void geo_layout_cmd_27(void) {
    uintptr_t target = GeoReadPointerVar(GL_ADDR(4));
    sGeoStack[sGeoStackIndex++] = (uintptr_t)(sGeoCmd + 8);
    GeoSetCmd((u8 *)Util_ConvertAddrToVirtAddr(target));
}

// 0x04: return
void geo_layout_cmd_return(void) {
    GeoSetCmd((u8 *)sGeoStack[--sGeoStackIndex]);
}

void geo_layout_cmd_open_node(void) {
    sGeoNodeList[sGeoNodeIndex + 1] = sGeoNodeList[sGeoNodeIndex];
    sGeoNodeIndex++;
    sGeoCmd += 4;
}

void geo_layout_cmd_close_node(void) {
    sGeoNodeIndex--;
    sGeoCmd += 4;
}

/* Adds a node created by a geo layout command to the current parent (or makes
 * it the root) and records it in the node list. Same as Stadium 1's
 * register_graph_node. */
void register_graph_node(void *arg0) {
    if (arg0 != NULL) {
        sGeoNodeList[sGeoNodeIndex] = arg0;
        if (sGeoNodeIndex == 0) {
            if (sGeoRootNode == NULL) {
                sGeoRootNode = arg0;
            }
        } else {
            GraphNode_AppendChild(sGeoNodeList[sGeoNodeIndex - 1], arg0);
        }
    }
}

void geo_layout_cmd_attach_node(void) {
    register_graph_node(GL_DATA(4));
    sGeoCmd += 8;
}

/* Geo layout command 0x08 (entry 8 of the command table D_80094BB4): sets the callback and callback data of the
 * current node (D_80126498[D_80126518]) with GeoNode_SetCallback, then advances 12 bytes. Operation fully determined by
 * the body. */
void geo_layout_cmd_set_callback(void) {
    S1_GraphNode *node = sGeoNodeList[sGeoNodeIndex];
    if (node != NULL) {
        // PORT: callbacks often take a small index here, which the N64 turns into 0x8000000n and the callback's
        // index arithmetic wraps back to n. Pass such words as they are: no data sits below N64 address 0x10000.
        GeoNode_SetCallback(node, (S1_func_D_86002F34_000_010)GL_ADDR(4),
                      GL_ADDR(8) < 0x10000 ? (void *)GL_ADDR(8) : GL_DATA(8));
    }
    sGeoCmd += 0xC;
}

/* Geo layout command: creates a container node. Same as Stadium 1's
 * geo_layout_cmd_create_container. */
void geo_layout_cmd_create_container(void) {
    register_graph_node(GeoNode_CreateContainer(sGeoPool, NULL));
    sGeoCmd += 4;
}

void geo_layout_cmd_create_reference(void) {
    register_graph_node(GeoNode_CreateWithReference(sGeoPool, NULL, GL_DATA(4)));
    sGeoCmd += 8;
}

/* Geo layout command: creates a camera node from the command's viewport, field
 * of view, look-at point, distance and angles. Same as Stadium 1's
 * geo_layout_cmd_create_camera. */
void geo_layout_cmd_create_camera(void) {
    S1_unk_D_86002F34_00C *node =
        GeoNode_CreateCamera(sGeoPool, NULL, (u16)GL_S16(4), (u16)GL_S16(6), GL_S16(8), GL_S16(0xA));
    if (node != NULL) {
        node->unk_24.fovy = (f32)(u16)GL_S16(2);
        Vec3f_FromVec3s(&node->unk_60.at, GL_VEC3S(0xC));
        Camera_ComputeEyeFromAngles(&node->unk_60.at, &node->unk_60.eye, (f32)GL_S16(0x16), (GL_S16(0x12) << 15) / 180,
                                    (GL_S16(0x14) << 15) / 180);
    }
    register_graph_node(node);
    sGeoCmd += 0x18;
}

void geo_layout_cmd_create_type3(void) {
    register_graph_node(GeoNode_CreateType3((S1_MemoryBlock *)sGeoPool, NULL, GL_S16(2)));
    sGeoCmd += 4;
}

void geo_layout_cmd_create_type4(void) {
    register_graph_node(GeoNode_CreateType4((S1_MemoryBlock *)sGeoPool, NULL, GL_S16(2)));
    sGeoCmd += 4;
}

void geo_layout_cmd_create_ortho(void) {
    register_graph_node(GeoNode_CreateOrtho(sGeoPool, 0, GL_S16(2)));
    sGeoCmd += 4;
}

void geo_layout_cmd_create_perspective(void) {
    register_graph_node(GeoNode_CreatePerspective(sGeoPool, 0, GL_S16(2)));
    sGeoCmd += 4;
}

void geo_layout_cmd_create_background(void) {
    register_graph_node(GeoNode_CreateBackground(sGeoPool, NULL, GL_U8(1), GL_U8(2), GL_U8(3)));
    sGeoCmd += 4;
}

void geo_layout_cmd_create_clear_depth(void) {
    register_graph_node(GeoNode_CreateClearDepth(sGeoPool, NULL));
    sGeoCmd += 4;
}

void geo_layout_cmd_noop(void) {
}

void geo_layout_cmd_create_fog(void) {
    register_graph_node(GeoNode_CreateFog(sGeoPool, NULL, GL_S16(4), GL_S16(6), GL_U8(1), GL_U8(2), GL_U8(3), 0xFF));
    sGeoCmd += 8;
}

void geo_layout_cmd_create_light(void) {
    register_graph_node(GeoNode_CreateLight(sGeoPool, NULL, (GL_S16(4) << 15) / 180, (GL_S16(6) << 15) / 180, GL_U8(8),
                                      GL_U8(9), GL_U8(0xA), GL_U8(0xB)));
    sGeoCmd += 0xC;
}

void geo_layout_cmd_28(void) {
    S1_GraphNode *node = sGeoNodeList[sGeoNodeIndex];
    if (node != NULL) {
        node->unk_02 |= 1;
    }
    sGeoCmd += 4;
}

void geo_layout_cmd_29(void) {
    register_graph_node(GeoNode_CreateUpdateLights(sGeoPool, NULL));
    sGeoCmd += 4;
}

void geo_layout_cmd_skip(void) {
    sGeoCmd += 0xC;
}

void geo_layout_cmd_create_ambient_light(void) {
    register_graph_node(GeoNode_CreateAmbientLight(sGeoPool, NULL, GL_U8(1), GL_U8(2), GL_U8(3)));
    sGeoCmd += 4;
}

// 0x17: model context: three counts and the tables they size.
void geo_layout_cmd_17(void) {
    register_graph_node(GeoNode_CreateModelContext(sGeoPool, NULL, GL_S16(2), GL_DATA(8), GL_S16(4), GL_DATA(0xC), GL_S16(6),
                                GL_DATA(0x10), GL_U8(1) & 1));
    sGeoCmd += 0x14;
}

void geo_layout_cmd_create_shadow(void) {
    register_graph_node(GeoNode_CreateShadow(sGeoPool, NULL, GL_U8(1), GL_S16(4), GL_S16(6), GL_S16(2)));
    sGeoCmd += 8;
}

void geo_layout_cmd_create_cull_distance(void) {
    register_graph_node(GeoNode_CreateCullDistance(sGeoPool, NULL, GL_S16(4), GL_S16(6)));
    sGeoCmd += 8;
}

void geo_layout_cmd_create_switch_case(void) {
    register_graph_node(GeoNode_CreateSwitchCase(sGeoPool, NULL, GL_U8(1), GL_S16(2)));
    sGeoCmd += 4;
}

void geo_layout_cmd_create_translate_rotate(void) {
    S1_Vec3s rotation;
    S1_Vec3f translation;

    Vec3f_FromVec3s(&translation, GL_VEC3S(0xA));
    Vec3s_SetComponents(&rotation, (GL_S16(4) << 15) / 180, (GL_S16(6) << 15) / 180, (GL_S16(8) << 15) / 180);
    register_graph_node(GeoNode_CreateTranslateRotate(sGeoPool, NULL, &translation, &rotation));
    sGeoCmd += 0x10;
}

void geo_layout_cmd_create_scale(void) {
    S1_Vec3f translation;

    translation.x = GL_U32(4) / 65536.0f;
    translation.y = GL_U32(8) / 65536.0f;
    translation.z = GL_U32(0xC) / 65536.0f;
    register_graph_node(GeoNode_CreateScale(sGeoPool, NULL, &translation));
    sGeoCmd += 0x10;
}

void geo_layout_cmd_create_animated_part(void) {
    S1_Vec3f translation;
    s16 flags = 1;

    translation.x = GL_U32(0x10) / 65536.0f;
    translation.y = GL_U32(0x14) / 65536.0f;
    translation.z = GL_U32(0x18) / 65536.0f;
    if (GL_U8(2) & 1) {
        flags = 0;
    }
    if (GL_U8(2) & 2) {
        flags |= 2;
    }
    register_graph_node(GeoNode_CreateAnimatedPart(sGeoPool, NULL, GL_U8(1), flags, GL_U8(3), GL_VEC3S(4), GL_VEC3S(0xA),
                                             &translation));
    sGeoCmd += 0x1C;
}

void geo_layout_cmd_create_display_list_part(void) {
    register_graph_node(GeoNode_CreateDisplayListPart(sGeoPool, NULL, GL_U8(1), GL_GFX(4), GL_S16(2)));
    sGeoCmd += 8;
}

void geo_layout_cmd_create_model_part(void) {
    S1_Vec3s rotation;
    S1_Vec3f position;
    S1_Vec3f scale;

    Vec3f_FromVec3s(&position, GL_VEC3S(0xA));
    scale.x = GL_S16(0x10) / 100.0f;
    scale.y = GL_S16(0x12) / 100.0f;
    scale.z = GL_S16(0x14) / 100.0f;
    Vec3s_SetComponents(&rotation, (GL_S16(4) << 15) / 180, (GL_S16(6) << 15) / 180, (GL_S16(8) << 15) / 180);
    register_graph_node(GeoNode_CreateModelPart(sGeoPool, NULL, GL_S16(2), &position, &rotation, &scale));
    sGeoCmd += 0x18;
}

void geo_layout_cmd_create_display_list_matrix(void) {
    S1_Vec3f position;
    S1_Vec3s rotation;

    Vec3f_FromVec3s(&position, GL_VEC3S(0xA));
    Vec3s_SetComponents(&rotation, (GL_S16(4) << 15) / 180, (GL_S16(6) << 15) / 180, (GL_S16(8) << 15) / 180);
    register_graph_node(
        GeoNode_CreateDisplayListMatrixFromTransform(sGeoPool, NULL, GL_U8(1), GL_GFX(0x10), &position, &rotation));
    sGeoCmd += 0x14;
}

void geo_layout_cmd_create_billboard(void) {
    S1_Vec3f position;

    Vec3f_FromVec3s(&position, GL_VEC3S(2));
    register_graph_node(GeoNode_CreateBillboard(sGeoPool, NULL, GL_U8(1), GL_GFX(0xC), &position, GL_U32(8) / 65536.0f));
    sGeoCmd += 0x10;
}

void geo_layout_cmd_create_display_list(void) {
    register_graph_node(GeoNode_CreateDisplayList(sGeoPool, NULL, GL_U8(1), GL_GFX(4)));
    sGeoCmd += 8;
}

void geo_layout_cmd_create_shadow_texture(void) {
    register_graph_node(GeoNode_CreateShadowTexture(sGeoPool, NULL, GL_U8(1), GL_S16(2), GL_GFX(4), GL_S16(8), GL_S16(0xA),
                                              GL_U8(0xC), GL_U8(0xD), GL_U8(0xE), GL_U8(0xF)));
    sGeoCmd += 0x10;
}

void geo_layout_cmd_create_anchor(void) {
    register_graph_node(GeoNode_CreateAnchor(sGeoPool, NULL, GL_S16(2)));
    sGeoCmd += 4;
}

void geo_layout_cmd_set_node_flag4(void) {
    S1_GraphNode *node = sGeoNodeList[sGeoNodeIndex];
    if (node != NULL) {
        node->unk_02 |= 4;
    }
    sGeoCmd += 4;
}

void geo_layout_cmd_create_group(void) {
    register_graph_node(GeoNode_CreateGroup(sGeoPool, NULL, GL_U8(1), GL_S16(4), GL_S16(6), GL_S16(8), GL_S16(0xA), GL_U8(2),
                                      (s8)GL_U8(3), (s32)GL_U32(0xC), GL_U8(0x10), GL_U8(0x11), GL_U8(0x12),
                                      GL_U8(0x13)));
    sGeoCmd += 0x14;
}

// PORT: D_80094BB4 in the decomp's data
static void (*sGeoLayoutJumpTable[])(void) = {
    geo_layout_cmd_branch_and_link,
    geo_layout_cmd_end,
    geo_layout_cmd_jump,
    geo_layout_cmd_branch,
    geo_layout_cmd_return,
    geo_layout_cmd_open_node,
    geo_layout_cmd_close_node,
    geo_layout_cmd_attach_node,
    geo_layout_cmd_set_callback,
    geo_layout_cmd_create_container,
    geo_layout_cmd_create_reference,
    geo_layout_cmd_create_camera,
    geo_layout_cmd_create_type3,
    geo_layout_cmd_create_type4,
    geo_layout_cmd_create_ortho,
    geo_layout_cmd_create_perspective,
    geo_layout_cmd_create_background,
    geo_layout_cmd_create_clear_depth,
    geo_layout_cmd_noop,
    geo_layout_cmd_create_fog,
    geo_layout_cmd_create_light,
    geo_layout_cmd_skip,
    geo_layout_cmd_create_ambient_light,
    geo_layout_cmd_17,
    geo_layout_cmd_create_shadow,
    geo_layout_cmd_create_cull_distance,
    geo_layout_cmd_create_switch_case,
    geo_layout_cmd_create_translate_rotate,
    geo_layout_cmd_create_scale,
    geo_layout_cmd_create_animated_part,
    geo_layout_cmd_create_display_list_part,
    geo_layout_cmd_create_model_part,
    geo_layout_cmd_create_display_list_matrix,
    geo_layout_cmd_create_billboard,
    geo_layout_cmd_create_display_list,
    geo_layout_cmd_create_shadow_texture,
    geo_layout_cmd_create_anchor,
    geo_layout_cmd_set_node_flag4,
    geo_layout_cmd_create_group,
    geo_layout_cmd_27,
    geo_layout_cmd_28,
    geo_layout_cmd_29,
    geo_layout_cmd_2A,
};

void *process_geo_layout(S1_MemoryBlock *pool, void *script) {
    sGeoRootNode = NULL;
    sGeoNodeIndex = 0;
    sGeoStackIndex = 2;
    sGeoReturnIndex = 2;
    GeoSetCmd((u8 *)Util_ConvertAddrToVirtAddr((uintptr_t)script));
    sGeoPool = (S1_MainPoolState *)pool;
    D_80094BB0 = NULL;
    sGeoNodeList[0] = NULL;
    sGeoStack[0] = 0;
    sGeoStack[1] = 0;
    while (sGeoCmd != NULL) {
        u8 op = GL_U8(0);
        if (op >= sizeof(sGeoLayoutJumpTable) / sizeof(sGeoLayoutJumpTable[0])) {
            fprintf(stderr, "[geo] bad command 0x%02x at %p\n", op, (void *)sGeoCmd);
            break;
        }
        sGeoLayoutJumpTable[op]();
    }
    return sGeoRootNode;
}

