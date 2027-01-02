#include "229E0.h"
#include "39C70.h"
#include "interp_hooks.h"
#include "mods.h" // PORT: Pokémon from outside the game
#include "move_effects.h" // PORT: a mod's own move effects
extern u32 Port_EffectOfModel(const void *node); // PORT: fragment79_373F70.c
extern f32 Port_BattleActorSize(const void *node); // PORT: fragment79_381170.c


// PORT: the transform pool is defined here (229E0.h) and typed (the decomp reaches top, flags[0] and stack[0] at N64
// offsets 0x10A0, 0x1080 and 0x1000); arg0 is a fixed-point matrix (was s32)
SceneTransformPool D_80124F68;

// PORT: the animated parts' fixed-point matrices (D_80124D68, N64 words), pointers here, so defined in C
Mtx *D_80124D68[128];
// PORT: D_8009499C keeps the shadow pass's scaled matrix on the N64; it starts a block of other variables (the data
// lifter's N64 layout), so the pointer is kept here
static Mtx *sPortShadowScaledMatrix;
// PORT: set while an arena mod's water draws the scene a second time (Port_DrawArena, fragment79_379450.c): the matrix that
// flips it at the water's height. It goes into the projection, so the lights still fall on the Pokemon from where they do
Mtx *gPortMirrorMatrix;

/* Resets the transform stack to one identity matrix and sets its fixed-point
 * copy, allocating one from the display list when `fixed` is NULL. Stadium 1
 * geo_render.c has the same function. */
void GeoRender_InitMatrixStack(Mtx *arg0) {
    D_80124F68.top = 0;
    D_80124F68.flags[0] = 0;
    MtxF_Identity((f32 *)&D_80124F68.matrices[0]);
    if (arg0 == NULL) {
        D_80124F68.stack[0] = Gfx_AllocDisplayList(0x40);
    } else {
        D_80124F68.stack[0] = arg0;
    }
    MtxF_ToFixed(D_80124F68.stack[0], &D_80124F68.matrices[0]);
}

void GeoRender_CommitMatrix(Mtx *fixed) {
    D_80124F68.flags[D_80124F68.top] = 0;
    if (fixed == NULL) {
        D_80124F68.stack[D_80124F68.top] = (Mtx *)Gfx_AllocDisplayList(0x40);
    } else {
        D_80124F68.stack[D_80124F68.top] = fixed;
    }
    MtxF_ToFixed(D_80124F68.stack[D_80124F68.top], &D_80124F68.matrices[D_80124F68.top]);
}

Mtx *GeoRender_SetMatrix(MtxF *matrix, Mtx *fixed) {
    MtxF_Copy((u32 *)(&D_80124F68.matrices[D_80124F68.top]), (u32 *)matrix);
    D_80124F68.flags[D_80124F68.top] = 0;
    if (fixed == NULL) {
        D_80124F68.stack[D_80124F68.top] = (Mtx *)Gfx_AllocDisplayList(0x40);
    } else {
        D_80124F68.stack[D_80124F68.top] = fixed;
    }
    MtxF_ToFixed(D_80124F68.stack[D_80124F68.top], &D_80124F68.matrices[D_80124F68.top]);
    return D_80124F68.stack[D_80124F68.top];
}

void GeoRender_PushMultipliedMatrix(MtxF *matrix, Mtx *fixed) {
    D_80124F68.top++;
    MtxF_Multiply(&D_80124F68.matrices[D_80124F68.top], matrix, &D_80124F68.matrices[D_80124F68.top - 1]);
    D_80124F68.flags[D_80124F68.top] = 0;
    if (fixed == NULL) {
        D_80124F68.stack[D_80124F68.top] = (Mtx *)Gfx_AllocDisplayList(0x40);
    } else {
        D_80124F68.stack[D_80124F68.top] = fixed;
    }
    MtxF_ToFixed(D_80124F68.stack[D_80124F68.top], &D_80124F68.matrices[D_80124F68.top]);
}

Mtx *GeoRender_PushScaledMatrix(S1_Vec3f *scale, Mtx *fixed) {
    D_80124F68.top++;
    MtxF_ScaleRows(&D_80124F68.matrices[D_80124F68.top], &D_80124F68.matrices[D_80124F68.top - 1], scale);
    D_80124F68.flags[D_80124F68.top] = 0;
    if (fixed == NULL) {
        D_80124F68.stack[D_80124F68.top] = (Mtx *)Gfx_AllocDisplayList(0x40);
    } else {
        D_80124F68.stack[D_80124F68.top] = fixed;
    }
    MtxF_ToFixed(D_80124F68.stack[D_80124F68.top], &D_80124F68.matrices[D_80124F68.top]);
    return D_80124F68.stack[D_80124F68.top];
}

/* Returns the matrix `offset` entries below the top of the transform stack, or
 * NULL for a positive offset. Stadium 1 geo_render.c has the same function. */
void *GeoRender_GetRelativeMatrix(s32 arg0) {
    void *var_v1;

    var_v1 = NULL;
    if (arg0 <= 0) {
        var_v1 = &D_80124F68.matrices[D_80124F68.top + arg0]; // PORT: typed (was raw offsets)
    }
    return var_v1;
}

void *GeoRender_GetMatrix(s32 arg0) {
    void *var_v1;

    var_v1 = NULL;
    if ((arg0 >= 0) && (arg0 < 0x20)) {
        var_v1 = &D_80124F68.matrices[arg0]; // PORT: typed (was a byte offset)
    }
    return var_v1;
}

void GeoRender_ResetTransformStack(void) {
    struct Vec3Words {
        s32 x;
        s32 y;
        s32 z;
    };
    struct State {
        struct Vec3Words value;
        u8 pad[0x174];
        s32 flag;
    };

    ((struct State *)&D_80126010)->flag = 0;
    ((struct State *)&D_80126010)->value = *(struct Vec3Words *)&D_800948E4;
}

/* Pushes the top of the scale stack multiplied by `scale` component-wise.
 * Stadium 1 geo_render.c has the same function. */
void GeoRender_PushScale(S1_Vec3f *arg0) {
    S1_Vec3f *vec = (S1_Vec3f *)&D_80126010;
    s32 *counter = (s32 *)((u8 *)&D_80126010 + 0x180);
    vec[*counter + 1].x = vec[*counter].x * arg0->x;
    vec[*counter + 1].y = vec[*counter].y * arg0->y;
    vec[*counter + 1].z = vec[*counter].z * arg0->z;
    (*counter)++;
}

Vtx *GeoOverlay_BuildFadeQuad(S1_unk_D_86002F34_00C_0CC *overlay, S1_unk_D_86002F34_00C_040 *projection) {
    u8 alpha;
    Vtx *vertices;

    vertices = Gfx_AllocDisplayList(4 * sizeof(Vtx));
    if (vertices != NULL) {
        switch (overlay->unk_00) {
        case 1:
            alpha = 255;
            break;
        case 2:
            alpha = 255 - (overlay->unk_0A * 255) / overlay->unk_08;
            break;
        case 3:
            alpha = (overlay->unk_0A * 255) / overlay->unk_08;
            break;
        }
        Gfx_SetVertexAttributes(&vertices[0], (s16)projection->l, (s16)projection->t, -1, 0, 0, overlay->color.r, overlay->color.g, overlay->color.b, alpha);
        Gfx_SetVertexAttributes(&vertices[1], (s16)projection->l, (s16)projection->b, -1, 0, 0, overlay->color.r, overlay->color.g, overlay->color.b, alpha);
        Gfx_SetVertexAttributes(&vertices[2], (s16)projection->r, (s16)projection->b, -1, 0, 0, overlay->color.r, overlay->color.g, overlay->color.b, alpha);
        Gfx_SetVertexAttributes(&vertices[3], (s16)projection->r, (s16)projection->t, -1, 0, 0, overlay->color.r, overlay->color.g, overlay->color.b, alpha);
    }
    return vertices;
}

void GeoOverlay_DrawFadeQuad(S1_unk_D_86002F34_00C_0CC* arg0, S1_unk_D_86002F34_00C_040* arg1) {
    Vtx* temp_v0 = GeoOverlay_BuildFadeQuad(arg0, arg1);

    if (temp_v0 != NULL) {
        gDPSetCombineMode(D_800D0510++, G_CC_SHADE, G_CC_SHADE);
        gDPSetRenderMode(D_800D0510++, G_RM_AA_XLU_SURF, G_RM_AA_XLU_SURF2);

        gSPVertex(D_800D0510++, PORT_PHYS(temp_v0), 4, 0);
        gSP2Triangles(D_800D0510++, 0, 1, 2, 0, 0, 2, 3, 0);
    }

    if (arg0->unk_00 != 1) {
        arg0->unk_0A++;
        if (arg0->unk_0A == arg0->unk_08) {
            if (arg0->unk_00 == 2) {
                arg0->unk_00 = 0;
            } else {
                arg0->unk_00 = 1;
            }
        }
    }
}


/* Writes one overlay vertex: rotates (x, y) by the overlay's angle, offsets it by
 * the center, and sets the texture coordinates and alpha. Stadium 1 has the same
 * helper (func_80012870) for its camera overlay. */
void GeoOverlay_SetRotatedVertex(Vtx* arg0, S1_unk_D_86002F34_00C_0CC* arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7) {
    f32 temp_fa0;
    f32 temp_fv1;
    u16 idx = arg1->unk_18;
    f32 a4;
    f32 a5;
    s16 tmp1;
    s16 tmp2;
    s16 x;
    s16 y;

    a4 = arg4;
    temp_fv1 = COSS(idx);
    temp_fa0 = SINS(idx);
    a5 = arg5;

    tmp1 = ((a4 * temp_fv1) - (temp_fa0 * a5));
    tmp2 = ((temp_fv1 * a5) + (a4 * temp_fa0));

    // FAKE: the write-backs to arg2/arg3 are dead, but they stop IDO from sinking
    // x and y into the call. That keeps their instructions on these earlier
    // lines, and as1's scheduler breaks the remaining tie by line number, which
    // gives the retail order of `sra a2` and the alpha store (same as Pokemon
    // Stadium's func_80012870).
    x = tmp1 + arg2;
    arg2 = x;
    y = tmp2 + arg3;
    arg3 = y;

    Gfx_SetVertexAttributes(arg0, x, y, -1, arg6 * 32, arg7 * 32, arg1->color.r, arg1->color.g, arg1->color.b, 0xFF);
}

/* Allocates and fills the eight vertices of a rotating overlay: the textured
 * quad, sized by interpolating between the start and end extents, then a large
 * backing quad. Advances the overlay's angle by its speed. Same as Stadium 1's
 * GeoOverlay_BuildRotatingQuad. */
Vtx *GeoOverlay_BuildRotatingQuad(S1_unk_D_86002F34_00C_0CC *arg0) {
    Vtx *out = (Vtx *)Gfx_AllocDisplayList(0x80); Vtx *p; s16 x,y,z,nz;
    if (out) {
        x=arg0->unk_10+((arg0->unk_14-arg0->unk_10)*arg0->unk_0A)/arg0->unk_08; y=arg0->unk_12+((arg0->unk_16-arg0->unk_12)*arg0->unk_0A)/arg0->unk_08; z=arg0->unk_0C+((arg0->unk_0E-arg0->unk_0C)*arg0->unk_0A)/arg0->unk_08; nz=-z; p=out;
        if(arg0->unk_00==2){GeoOverlay_SetRotatedVertex(p++,arg0,x,y,nz,nz,-31,63);GeoOverlay_SetRotatedVertex(p++,arg0,x,y,z,nz,31,63);GeoOverlay_SetRotatedVertex(p++,arg0,x,y,z,z,31,0);GeoOverlay_SetRotatedVertex(p++,arg0,x,y,nz,z,-31,0);}else{GeoOverlay_SetRotatedVertex(p++,arg0,x,y,nz,nz,0,63);GeoOverlay_SetRotatedVertex(p++,arg0,x,y,z,nz,63,63);GeoOverlay_SetRotatedVertex(p++,arg0,x,y,z,z,63,0);GeoOverlay_SetRotatedVertex(p++,arg0,x,y,nz,z,0,0);}
        GeoOverlay_SetRotatedVertex(p++,arg0,x,y,-2000,-2000,0,0);GeoOverlay_SetRotatedVertex(p++,arg0,x,y,2000,-2000,0,0);GeoOverlay_SetRotatedVertex(p++,arg0,x,y,2000,2000,0,0);GeoOverlay_SetRotatedVertex(p,arg0,x,y,-2000,2000,0,0);
    } arg0->unk_18+=arg0->unk_1A; return out;
}

void GeoOverlay_DrawRotatingQuad(S1_unk_D_86002F34_00C_0CC* arg0, UNUSED S1_unk_D_86002F34_00C_040* arg1) {
    Vtx* temp_v0 = GeoOverlay_BuildRotatingQuad(arg0);

    if (temp_v0 != 0) {
        gDPSetCombineMode(D_800D0510++, G_CC_SHADE, G_CC_SHADE);
        gDPSetRenderMode(D_800D0510++, G_RM_AA_OPA_SURF, G_RM_AA_OPA_SURF2);

        gSPVertex(D_800D0510++, PORT_PHYS(temp_v0), 8, 0);
        gSP2Triangles(D_800D0510++, 0, 4, 1, 0, 1, 4, 5, 0);
        gSP2Triangles(D_800D0510++, 1, 5, 2, 0, 2, 5, 6, 0);
        gSP2Triangles(D_800D0510++, 2, 6, 7, 0, 2, 7, 3, 0);
        gSP2Triangles(D_800D0510++, 3, 4, 0, 0, 3, 7, 4, 0);

        gDPPipeSync(D_800D0510++);

        gDPSetCombineMode(D_800D0510++, G_CC_MODULATEIDECALA, G_CC_MODULATEIDECALA);
        gDPSetRenderMode(D_800D0510++, G_RM_AA_XLU_SURF, G_RM_AA_XLU_SURF2);
        gDPSetTextureFilter(D_800D0510++, G_TF_BILERP);

        if (arg0->unk_02 == 0) {
            gDPLoadTextureBlock(D_800D0510++, arg0->texture, G_IM_FMT_IA, G_IM_SIZ_8b, 64, 64, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, 6, 6, G_TX_NOLOD, G_TX_NOLOD);
        } else {
            gDPLoadTextureBlock(D_800D0510++, arg0->texture, G_IM_FMT_IA, G_IM_SIZ_8b, 32, 64, 0,
                                G_TX_MIRROR | G_TX_WRAP, G_TX_MIRROR | G_TX_WRAP, 5, 6, G_TX_NOLOD, G_TX_NOLOD);
        }

        gSPTexture(D_800D0510++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);

        gSPVertex(D_800D0510++, PORT_PHYS(temp_v0), 4, 0);
        gSP2Triangles(D_800D0510++, 0, 1, 2, 0, 0, 2, 3, 0);

        gSPTexture(D_800D0510++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF);
        gDPSetTextureFilter(D_800D0510++, G_TF_BILERP);
    }

    arg0->unk_0A++;
    if (arg0->unk_0A == arg0->unk_08) {
        if (arg0->unk_00 == 4) {
            arg0->unk_00 = 0;
        } else {
            arg0->unk_00 = 1;
        }
    }
}

void GeoOverlay_Draw(S1_unk_D_86002F34_00C_0CC* arg0, S1_unk_D_86002F34_00C_040* arg1) {
    if (arg0->unk_00 != 0) {
        gDPPipeSync(D_800D0510++);

        gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
        gSPClearGeometryMode(D_800D0510++, G_ZBUFFER | G_LIGHTING);
        gSPPerspNormalize(D_800D0510++, 0xFFFF);
        gSPMatrix(D_800D0510++, PORT_PHYS(arg1->mtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
        gSPMatrix(D_800D0510++, PORT_PHYS(&D_80094890), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

        if ((arg0->unk_00 == 1) || (arg0->unk_00 == 2) || (arg0->unk_00 == 3)) {
            GeoOverlay_DrawFadeQuad(arg0, arg1);
        } else {
            GeoOverlay_DrawRotatingQuad(arg0, arg1);
        }

        gDPPipeSync(D_800D0510++);
        gDPSetCycleType(D_800D0510++, G_CYC_2CYCLE);
    }
}

void Geo_ProcessNodeChildren(void *root) {
    S1_GraphNode *first;
    S1_GraphNode *child;
    first = (S1_GraphNode *)((S1_GraphNode *)root)->unk_0C;
    child = first;
    if (first != NULL) {
        do {
            if (child->unk_01 & 1) {
                D_80124D60 = 0;
                if (child->unk_10 != NULL) {
                    D_80124D60 = child->unk_10(2, child);
                }
                // PORT: Smooth motion tells the matrices of this node (and its children) apart across frames
                Port_InterpNode(child);
                ((void (*)(S1_GraphNode *))D_80094924[child->unk_00])(child);
                Port_InterpNode(root);
            }
            child = child->unk_08;
        } while (child != first);
    }
}

/* Prepare pass over the children of `root` (run when the active model context has flag 1): calls each
 * enabled child's callback with 6, then Geo_PrepareScale for scale nodes (0x13), Geo_PrepareAnimatedPart
 * for animated parts (0x14) and recurses for every other node type. */
void Geo_PrepareChildren(void *root) { // PORT: a node pointer (was s32)
    S1_GraphNode *first = (S1_GraphNode *)((S1_GraphNode *)root)->unk_0C;
    S1_GraphNode *node = first;
    if (first != NULL) {
        do {
            if (node->unk_01 & 1) {
                D_80124D60 = 0;
                if (node->unk_10 != NULL) {
                    D_80124D60 = node->unk_10(6, node);
                }
                switch (node->unk_00) {
                default:
                    Geo_PrepareChildren(node);
                    break;
                case 0x13:
                    Geo_PrepareScale(node);
                    break;
                case 0x14:
                    Geo_PrepareAnimatedPart(node);
                    break;
                }
            }
            node = node->unk_08;
        } while (node != first);
    }
}

// PORT: typed through S1_unk_D_86002F34_alt2 (were N64 offsets), as Stadion's Geo_NodeReference
void Geo_NodeReference(void *arg0) {
    S1_GraphNode *child = ((S1_unk_D_86002F34_alt2 *)arg0)->unk_18;
    if (child != NULL && (child->unk_01 & 1) != 0) {
        D_80124D60 = 0;
        if (child->unk_10 != NULL) {
            D_80124D60 = child->unk_10(2, child);
        }
        ((void (*)(void *))((void **)D_80094924)[child->unk_00])(child);
    }
    Geo_ProcessNodeChildren(arg0);
}

/* Camera node: sets the viewport and scissor, then builds the ortho,
 * perspective and look-at matrices from the node's settings. Same as Stadium 1's
 * Geo_NodeCamera. */
void Geo_NodeCamera(S1_GraphNode *arg0) {
    UNUSED MtxF pad_mtx;
    S1_unk_D_86002F34_00C *arg = (S1_unk_D_86002F34_00C *)arg0;
    S1_unk_D_86002F34_00C_040 *temp_s2 = &arg->unk_40;
    S1_unk_D_86002F34_00C_060 *temp_s1 = &arg->unk_60;
    S1_unk_D_86002F34_00C_024 *sp48 = &arg->unk_24;
    S1_unk_D_86002F34_00C_018 *temp_s0 = &arg->unk_18;
    Port_XcheckCamera(3, &sp48->fovy, &temp_s1->eye.x, &temp_s1->at.x);

    temp_s0->vp = Gfx_AllocDisplayList(sizeof(Vp) * 1);
    temp_s2->mtx = Gfx_AllocDisplayList(sizeof(Mtx) * 1);
    sp48->mtx = Gfx_AllocDisplayList(sizeof(MtxF) * 1);
    temp_s1->p_mtxf = Gfx_AllocDisplayList(sizeof(MtxF) * 1);
    temp_s1->lookat = Gfx_AllocDisplayList(sizeof(LookAt) * 1);

    temp_s0->vp->vp.vtrans[0] = (temp_s0->x * 4) + (temp_s0->width * 2);
    temp_s0->vp->vp.vtrans[1] = (temp_s0->y * 4) + (temp_s0->height * 2);
    temp_s0->vp->vp.vtrans[2] = 0x1FF;

    temp_s0->vp->vp.vscale[0] = temp_s0->width * 2;
    temp_s0->vp->vp.vscale[1] = temp_s0->height * 2;
    temp_s0->vp->vp.vscale[2] = 0x1FF;

    gSPViewport(D_800D0510++, PORT_PHYS(temp_s0->vp));
    gDPSetScissorFrac(D_800D0510++, G_SC_NON_INTERLACE, temp_s0->x * 4.0f, temp_s0->y * 4.0f,
                      (temp_s0->x + temp_s0->width) * 4.0f, (temp_s0->y + temp_s0->height) * 4.0f);

    guOrtho(temp_s2->mtx, temp_s2->l, temp_s2->r, temp_s2->b, temp_s2->t, temp_s2->n, temp_s2->f, temp_s2->scale);
    guPerspective(sp48->mtx, &sp48->perspNorm, sp48->fovy, sp48->aspect, sp48->near, sp48->far, sp48->scale);
    guLookAtReflectF(&temp_s1->mtxf, temp_s1->lookat, temp_s1->eye.x, temp_s1->eye.y, temp_s1->eye.z, temp_s1->at.x,
                     temp_s1->at.y, temp_s1->at.z, temp_s1->up.x, temp_s1->up.y, temp_s1->up.z);
    MtxF_ToFixed(temp_s1->p_mtxf, &temp_s1->mtxf);

    D_80094908 = arg;
    if ((arg->unk_CC.unk_00 != 1) && (arg->unk_00.unk_0C != NULL)) {
        Geo_ProcessNodeChildren(&arg->unk_00);
    }
    GeoOverlay_Draw(&arg->unk_CC, temp_s2);
    Gfx_ApplyScissorRect(&D_800D0510);
    D_80094908 = NULL;
}

void Geo_NodeType3Pass(void *arg0) { // PORT: a node pointer (was s32)
    D_8009490C = arg0;
    Geo_ProcessNodeChildren(arg0);
    D_8009490C = NULL;
}

void Geo_NodeModelRoot(void *root) {
    ModelFrame *node = (ModelFrame *)root;
    if (((S1_GraphNode *)root)->unk_0C != NULL) {
        node->unknown1D = 0;
        node->unknown20 = -1;
        node->lights = (Lights7 *)Gfx_AllocDisplayList(sizeof(Lights7));
        node->lightCount = 0;
        node->activeLights = 0;
        node->extraGeometryMode = 0;
        node->lights->a.l.col[0] = 0;
        node->lights->a.l.col[1] = 0;
        node->lights->a.l.col[2] = 0;
        // Geo_NodeAmbientLight conditionally enables the unnamed 0x00400000 bit.
        gSPClearGeometryMode(D_800D0510++, G_ZBUFFER | G_SHADE | G_CULL_BOTH | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD | G_SHADING_SMOOTH | 0x00400000);
        gSPSetGeometryMode(D_800D0510++, G_SHADE | G_CULL_BACK | G_SHADING_SMOOTH);
        gSPTexture(D_800D0510++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
        gDPSetCycleType(D_800D0510++, G_CYC_2CYCLE);
        ModelAnim_ResetCurveContext();
        ModelAnim_ResetEventContext();
        GeoRender_InitMatrixStack(0);
        GeoRender_ResetTransformStack();
        gSPMatrix(D_800D0510++, PORT_PHYS(D_80124F68.stack[D_80124F68.top]), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        D_80094910 = node;
        Geo_ProcessNodeChildren(root);
        D_80094910 = NULL;
    }
    node->unk_1A = D_80094904;
}

void Geo_NodeModelPartRoot(void *root) {
    void *node;
    node = root;
    if (D_80094914 == NULL && ((S1_GraphNode *)node)->unk_0C != NULL) {
        D_80094914 = (S1_unk_D_86002F34_00C *)node;
        GeoRender_InitMaterialState(((S1_GraphNode *)node)->unk_02 & 7, D_80094900);
        Geo_ProcessNodeChildren(root);
        GeoRender_FlushMaterialSlots();
        D_80094914 = NULL;
    }
}

void Geo_NodeOrtho(void *root) {
    if (D_80094914 == NULL && ((S1_GraphNode *)root)->unk_0C != NULL) {
        gSPPerspNormalize(D_800D0510++, 0xFFFF);
        gSPMatrix(D_800D0510++, PORT_PHYS(((S1_unk_D_86002F34_00C *)D_80094908)->unk_40.mtx),
                  G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
        Geo_NodeModelPartRoot(root);
    }
}

void Geo_NodePerspective(void *root) {
    extern void Port_XcheckMatrices(const u32*, const u32*);
    if (D_80094908 != NULL) {
        S1_unk_D_86002F34_00C *camera = D_80094908;
        Port_XcheckMatrices((const u32*)camera->unk_24.mtx, (const u32*)camera->unk_60.p_mtxf);
    }
    if (D_80094914 == NULL && ((S1_GraphNode *)root)->unk_0C != NULL) {
        gSPLookAt(D_800D0510++, PORT_PHYS((((S1_unk_D_86002F34_00C *)D_80094908)->unk_60.lookat)));
        gSPPerspNormalize(D_800D0510++, ((S1_unk_D_86002F34_00C *)D_80094908)->unk_24.perspNorm);
        gSPMatrix(D_800D0510++, PORT_PHYS(((S1_unk_D_86002F34_00C *)D_80094908)->unk_24.mtx),
                  G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
        gSPMatrix(D_800D0510++, PORT_PHYS(((S1_unk_D_86002F34_00C *)D_80094908)->unk_60.p_mtxf),
                  G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
        if (gPortMirrorMatrix != NULL) { // PORT: an arena mod's water
            gSPMatrix(D_800D0510++, gPortMirrorMatrix, G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
        }
        Geo_NodeModelPartRoot(root);
    }
}

// PORT: typed through the camera's viewport and S1_unk_D_86002F34_alt16 (were N64 offsets 0x18 into each node, which
// land inside the host S1_GraphNode)
void Geo_NodeBackground(u8 *arg0) {
    S1_unk_D_86002F34_00C_018 *viewport = &((S1_unk_D_86002F34_00C *)D_80094908)->unk_18;
    GfxImage_FillRectangle(&D_800D0510, viewport->x, viewport->y, viewport->width, viewport->height,
                           ((S1_unk_D_86002F34_alt16 *)arg0)->unk_18);
    gDPPipeSync(D_800D0510++);
    gSPSetOtherMode(D_800D0510++, G_SETOTHERMODE_H, 20, 2, 0x100000);
}

void Geo_NodeClearDepth(s32 arg0) {
    S1_unk_D_86002F34_00C_018 *state = &((S1_unk_D_86002F34_00C *)D_80094908)->unk_18; // PORT: typed (was N64 offsets 0x18 + 4..10)
    GfxImage_ClearDepthRectangle(&D_800D0510, state->x, state->y, state->width, state->height);
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_2CYCLE);
}

/*
 * Empty function. No caller found in code or data statically.
 */
void func_8003AC84(s32 arg0) {}

void Geo_NodeFog(S1_GraphNode *root) {
    S1_unk_D_86002F34_alt3 *node = (S1_unk_D_86002F34_alt3 *)root;
    D_80094910->unknown1D = 1;
    D_80094910->unknown20 = node->unk_1C;
    gSPFogPosition(D_800D0510++, node->unk_18, node->unk_1A);
    gSPSetGeometryMode(D_800D0510++, G_FOG);
    gDPSetColor(D_800D0510++, G_SETFOGCOLOR, node->unk_1C);
}

// PORT: writes a light's colour bytes as the N64's word stores laid them out (r, g, b, a over col[] + pad1, and again
// over colc[] + pad2)
static void Geo_StoreLightColor(Light *light, Color_RGBA8_u32 color) {
    light->l.col[0] = light->l.colc[0] = color.r;
    light->l.col[1] = light->l.colc[1] = color.g;
    light->l.col[2] = light->l.colc[2] = color.b;
    light->l.pad1 = light->l.pad2 = color.a;
}

void Geo_NodeLight(S1_GraphNode *root) {
    SceneDirectionalLight *node = (SceneDirectionalLight *)root;
    SceneLightRecord *light;
    s32 index;
    if (D_80094910->lightCount >= 7) {
        return;
    }
    light = (SceneLightRecord *)&D_80094910->lights->l[D_80094910->lightCount];
    if (node->overrideDirection == 0) {
        light->directional.l.pad1 = 0;
        // PORT: the N64 stored .rgba (0xRRGGBBAA) as a word over col[] + pad1 (and colc[] + pad2); stored by byte here,
        // since the word would land byte-reversed on a little-endian host
        Geo_StoreLightColor(&light->directional, node->color);
        light->directional.l.dir[0] = (120.0f * D_80088E50[((u16)node->pitch >> 4)]) * D_80087E50[((u16)node->yaw >> 4)];
        light->directional.l.dir[1] = 120.0f * D_80087E50[((u16)node->pitch >> 4)];
        light->directional.l.dir[2] = (120.0f * D_80088E50[((u16)node->pitch >> 4)]) * D_80088E50[((u16)node->yaw >> 4)];
    } else {
        Geo_StoreLightColor(&light->directional, node->color); // PORT: by byte (was point.color/colorCopy = .rgba)
        light->point.position.x = node->direction.x;
        light->point.position.y = node->direction.y;
        light->point.position.z = node->direction.z;
        light->directional.l.pad1 = node->red;
        light->directional.l.pad2 = node->green;
        light->point.quadratic = node->blue;
        D_80094910->extraGeometryMode++;
    }
    D_80094910->lightCount++;
    if (node->node.unk_02 & 1) {
        gMoveWd(D_800D0510++, G_MW_NUMLIGHT, 0, D_80094910->lightCount * 0x18);
        for (index = D_80094910->activeLights; index < D_80094910->lightCount; index++) {
            gSPLight(D_800D0510++, &D_80094910->lights->l[index], index + 1);
        }
        gSPLight(D_800D0510++, D_80094910->lights, index + 1);
    }
}

/*
 * Empty function. No caller found in code or data statically.
 */
void func_8003B03C(s32 arg0) {}

void Geo_NodeAmbientLight(void *root) {
    // PORT: the ambient light node's colour is three bytes (GeoNode_CreateAmbientLight); read by name, not through a
    // Color_RGBA8_u32 (whose named bytes follow the number's order on the host)
    S1_unk_D_86002F34_alt19 *node = root;
    s32 i;
    Lights7 *lights;
    lights = D_80094910->lights;
    if (node->r == 0xFF && node->g == 0xFF && node->b == 0xFF) {
        lights->a.l.colc[0] = lights->a.l.col[0];
        lights->a.l.colc[1] = lights->a.l.col[1];
        lights->a.l.colc[2] = lights->a.l.col[2];
    } else {
        lights->a.l.colc[0] = lights->a.l.col[0] = node->r;
        lights->a.l.colc[1] = lights->a.l.col[1] = node->g;
        lights->a.l.colc[2] = lights->a.l.col[2] = node->b;
    }
    D_80094910->activeLights = D_80094910->lightCount;
    gSPSetGeometryMode(D_800D0510++, G_LIGHTING);
    if (D_80094910->extraGeometryMode > 0) {
        gSPSetGeometryMode(D_800D0510++, 0x00400000);
    }
    gMoveWd(D_800D0510++, G_MW_NUMLIGHT, 0, D_80094910->lightCount * 0x18);
    for (i = 0; i < D_80094910->lightCount; i++) {
        gSPLight(D_800D0510++, &D_80094910->lights->l[i], i + 1);
    }
    gSPLight(D_800D0510++, D_80094910->lights, i + 1);
}

void Geo_NodeUpdateLights(S1_GraphNode *root) {
    s32 index;
    if (D_80094910->activeLights != D_80094910->lightCount) {
        D_80094910->lightCount = D_80094910->activeLights;
        gMoveWd(D_800D0510++, G_MW_NUMLIGHT, 0, D_80094910->lightCount * 0x18);
        for (index = 0; index < D_80094910->lightCount; index++) {
            gSPLight(D_800D0510++, &D_80094910->lights->l[index], index + 1);
        }
        gSPLight(D_800D0510++, D_80094910->lights, index + 1);
    }
}

/* mkdraft:Geo_NodeModelContext begin */
extern void GeoRender_CommitMatrix(Mtx *);
extern void GeoRender_SubmitMaterial(s16, Mtx *);
extern void Geo_PrepareChildren(void *);


/* Model context node (type 0xE). When the current model has flag 2 it first draws the drop shadow
 * display list D_1000D90 at the model's ground position. Then it makes this node the active context
 * (D_80094920), whose texture and material tables Geo_NodeShadowTexture reads, clears the 128-entry
 * material cache D_80124D68 and prepares (flag 1) or processes the children. */
void Geo_NodeModelContext(u8 *arg0) {
    s32 pad[2];
    MtxF *matrix;
    Vec3f position;
    Vec3s rotation;
    s32 index;

    matrix = &D_80124F68.matrices[D_80124F68.top];
    if (((u8 *)D_8009491C)[2] & 2) {
        Vec3f_SetComponentsDuplicate(&position, matrix->mf[3][0], 0.0f, matrix->mf[3][2]);
        Vec3s_SetComponents(&rotation, 0, ((S1_unk_D_86002F58_004_000 *)D_8009491C)->unk_01E.y, 0); // PORT: typed (was N64 offset 0x20)
        MtxF_SetRotationTranslationF(D_80124F68.matrices[D_80124F68.top + 1].mf, &position, &rotation);
        D_80124F68.top++;
        GeoRender_CommitMatrix(NULL);
        GeoRender_SubmitMaterial(0, D_80124F68.stack[D_80124F68.top]);
        GeoRender_SubmitDisplayList((Gfx *)D_1000D90, 1);
        D_80124F68.top--;
    }
    // FAKE: alias write of D_80094920 (the word after D_8009491C); the named form
    // folds the address into $s0 and costs an instruction. See Geo_NodeModelContext.report.md.
    D_80094920 = arg0; // PORT: named (the decomp writes it through D_8009491C, its neighbour on the N64)
    for (index = 0; index < 128; index++) D_80124D68[index] = NULL;
    if (((GeoShadowContextNode *)arg0)->flag & 1) { // PORT: typed (was N64 offset 0x28)
        Geo_PrepareChildren(arg0);
    }
    Geo_ProcessNodeChildren(arg0);
    D_80094920 = NULL;
}
/* mkdraft:Geo_NodeModelContext end */

void Geo_NodeCullDistance(S1_GraphNode *root) {
    S1_unk_D_86002F34_alt3 *range = (S1_unk_D_86002F34_alt3 *)root;
    MtxF *view = &((S1_unk_D_86002F34_00C *)D_80094908)->unk_60.mtxf;
    f32 x = D_80124F68.matrices[D_80124F68.top].mf[3][0];
    f32 y = D_80124F68.matrices[D_80124F68.top].mf[3][1];
    f32 z = D_80124F68.matrices[D_80124F68.top].mf[3][2];
    s16 depth = ((x * view->mf[0][2]) + (y * view->mf[1][2]) + (z * view->mf[2][2])) + view->mf[3][2];
    if ((depth >= range->unk_18) && (depth < range->unk_1A)) {
        Geo_ProcessNodeChildren(root);
    }
}

void Geo_NodeSwitchCase(S1_GraphNode *root) {
    S1_unk_D_86002F34_alt3 *selection = (S1_unk_D_86002F34_alt3 *)root;
    s32 index;
    S1_GraphNode *child = (S1_GraphNode *)selection->unk_00.unk_0C;
    if (child != NULL) {
        for (index = 0; index < selection->unk_1A; index++) {
            child = child->unk_08;
        }
    }
    if (child->unk_01 & 1) {
        Port_InterpNode(child); // PORT: Smooth motion (as in Geo_ProcessNodeChildren)
        ((void (*)(S1_GraphNode *))D_80094924[child->unk_00])(child);
        Port_InterpNode(root);
    }
}

/* Pushes a rotation and translation matrix, processes the children, then pops
 * it. Same as Stadium 1's Geo_NodeTranslateRotate. */
void Geo_NodeTranslateRotate(u8 *arg0) {
    struct {
        u8 unused[8];
        f32 matrix[4][4];
    } scratch;

    // PORT: typed through S1_unk_D_86002F34_alt5 (node type 0x12; were N64 offsets 0x18 and 0x24, past the host node)
    MtxF_SetRotationTranslationF(scratch.matrix, (Vec3f *)&((S1_unk_D_86002F34_alt5 *)arg0)->unk_18,
                                 (Vec3s *)&((S1_unk_D_86002F34_alt5 *)arg0)->unk_24);
    GeoRender_PushMultipliedMatrix((MtxF *)scratch.matrix, NULL);
    Geo_ProcessNodeChildren(arg0);
    D_80124F68.top -= 1; // PORT: typed (was N64 offset 0x10A0)
}

/* Scale node (type 0x13): pushes GeoRender_PushScaledMatrix(&arg0->unk_18), which multiplies matrix rows
 * 0-2 by the scale vector and leaves the translation row as it is, then processes the children. While a
 * model context with flag 1 is active (D_80094920) it reuses the matrix Geo_PrepareScale cached.
 * Its geo layout command reads three 16.16 fixed-point factors (geo_layout_cmd_create_scale). */
void Geo_NodeScale(u8 *arg0) {
    s32 status = 0;
    if (D_80094920 != NULL && (((GeoShadowContextNode *)D_80094920)->flag & 1) /* PORT: typed */ != 0) {
        status = 1;
    }
    if (status != 0) {
        // PORT: typed through S1_unk_D_86002F34_alt22 (node type 0x13, a scale; was N64 offset 0x18, past the host node)
        GeoRender_PushScaledMatrix(&((S1_unk_D_86002F34_alt22 *)arg0)->unk_18, sPortShadowScaledMatrix);
    } else {
        sPortShadowScaledMatrix = GeoRender_PushScaledMatrix(&((S1_unk_D_86002F34_alt22 *)arg0)->unk_18, NULL); // PORT: was D_8009499C
    }
    Geo_ProcessNodeChildren(arg0);
    D_80124F68.top--; // PORT: typed (was N64 offset 0x10A0)
}

/* Prepare pass of Geo_NodeScale (node type 0x13): pushes the scaled matrix, caches it in D_8009499C for
 * the draw pass and prepares the children. */
void Geo_PrepareScale(void *arg0) { // PORT: a node pointer (was s32)
    // PORT: typed through S1_unk_D_86002F34_alt22 (was N64 offset 0x18); the pointer was D_8009499C
    sPortShadowScaledMatrix = GeoRender_PushScaledMatrix(&((S1_unk_D_86002F34_alt22 *)arg0)->unk_18, NULL);
    Geo_PrepareChildren(arg0);
    D_80124F68.top = D_80124F68.top - 1; // PORT: typed (was N64 offset 0x10A0)
}

void Geo_NodeAnimatedPart(void *root) { // PORT: a node pointer (was s32)
    S1_Vec3s rotation;
    S1_Vec3f position;
    S1_Vec3f scaling;
    MtxF matrix;
    S1_unk_D_86002F34_alt6 *node = (S1_unk_D_86002F34_alt6 *)root;
    s32 pushed;
    s32 reuse;
    pushed = 0;
    reuse = 0;
    if (D_80094920 != NULL && (((GeoShadowContextNode *)D_80094920)->flag & 1) /* PORT: typed */ != 0) {
        reuse = 1;
    }
    rotation = node->unk_1E;
    scaling = node->unk_24;
    Vec3f_FromVec3s((Vec3f *)&position, (Vec3s *)&node->unk_18);
    ModelAnim_EvaluateJointTransform(&position, &rotation, &scaling, node->unk_32 * 3);
    Port_MoveEffects_TurnPart(node->unk_30, &rotation.x); // PORT: a mod's effect may turn a part
    if (node->unk_31 & 2) {
        MtxF_BuildTransform(&matrix, &position, &rotation, &scaling, &((S1_unk_D_86002F34_00C *)D_80094908)->unk_60.mtxf, &D_80124F68.matrices[D_80124F68.top]);
        D_80124F68.top++;
        if (reuse != 0) {
            GeoRender_SetMatrix(&matrix, D_80124D68[node->unk_30]);
        } else {
            GeoRender_SetMatrix(&matrix, NULL);
        }
    } else if (node->unk_31 & 1) {
        MtxF_SetRotationScaleTranslation(&matrix, &position, &rotation, &scaling);
        if (reuse != 0) {
            GeoRender_PushMultipliedMatrix(&matrix, D_80124D68[node->unk_30]);
        } else {
            GeoRender_PushMultipliedMatrix(&matrix, NULL);
        }
    } else {
        MtxF_SetRotationAndScaledTranslation(&matrix, &position, &rotation, &((SceneScaleStack *)&D_80126010)->vectors[((SceneScaleStack *)&D_80126010)->top]);
        D_80124F68.top++;
        GeoRender_PushScale(&scaling);
        if (D_80124F68.flags[D_80124F68.top - 1] == 1) {
            MtxF_Multiply(&D_80124F68.matrices[D_80124F68.top + 32], &matrix, &D_80124F68.matrices[D_80124F68.top + 31]);
        } else {
            MtxF_Multiply(&D_80124F68.matrices[D_80124F68.top + 32], &matrix, &D_80124F68.matrices[D_80124F68.top - 1]);
        }
        MtxF_ScaleRows(&D_80124F68.matrices[D_80124F68.top], &D_80124F68.matrices[D_80124F68.top + 32], &((SceneScaleStack *)&D_80126010)->vectors[((SceneScaleStack *)&D_80126010)->top]);
        if (reuse != 0) {
            GeoRender_CommitMatrix(D_80124D68[node->unk_30]);
        } else {
            GeoRender_CommitMatrix(NULL);
        }
        D_80124F68.flags[D_80124F68.top] = 1;
        pushed = 1;
    }
    if (reuse == 0) {
        D_80124D68[node->unk_30] = D_80124F68.stack[D_80124F68.top]; // PORT: a pointer (was s32)
    }
    Port_MoveEffects_PartAt(node->unk_30, D_80124F68.matrices[D_80124F68.top].mf[3]); // PORT: and start a beam there
    Geo_ProcessNodeChildren(root);
    D_80124F68.top--;
    if (pushed != 0) {
        ((SceneScaleStack *)&D_80126010)->top--;
    }
}

void Geo_PrepareAnimatedPart(void *root) { // PORT: a node pointer (was s32)
    S1_Vec3s rotation;
    S1_Vec3f position;
    S1_Vec3f scaling;
    MtxF matrix;
    S1_unk_D_86002F34_alt6 *node = (S1_unk_D_86002F34_alt6 *)root;
    s32 pushed;
    pushed = 0;
    rotation = node->unk_1E;
    scaling = node->unk_24;
    Vec3f_FromVec3s((Vec3f *)&position, (Vec3s *)&node->unk_18);
    ModelAnim_EvaluateJointTransform(&position, &rotation, &scaling, node->unk_32 * 3);
    if (node->unk_31 & 2) {
        MtxF_BuildTransform(&matrix, &position, &rotation, &scaling, &((S1_unk_D_86002F34_00C *)D_80094908)->unk_60.mtxf, &D_80124F68.matrices[D_80124F68.top]);
        D_80124F68.top++;
        GeoRender_SetMatrix(&matrix, NULL);
    } else if (node->unk_31 & 1) {
        MtxF_SetRotationScaleTranslation(&matrix, &position, &rotation, &scaling);
        GeoRender_PushMultipliedMatrix(&matrix, NULL);
    } else {
        MtxF_SetRotationAndScaledTranslation(&matrix, &position, &rotation, &((SceneScaleStack *)&D_80126010)->vectors[((SceneScaleStack *)&D_80126010)->top]);
        D_80124F68.top++;
        GeoRender_PushScale(&scaling);
        if (D_80124F68.flags[D_80124F68.top - 1] == 1) {
            MtxF_Multiply(&D_80124F68.matrices[D_80124F68.top + 32], &matrix, &D_80124F68.matrices[D_80124F68.top + 31]);
        } else {
            MtxF_Multiply(&D_80124F68.matrices[D_80124F68.top + 32], &matrix, &D_80124F68.matrices[D_80124F68.top - 1]);
        }
        MtxF_ScaleRows(&D_80124F68.matrices[D_80124F68.top], &D_80124F68.matrices[D_80124F68.top + 32], &((SceneScaleStack *)&D_80126010)->vectors[((SceneScaleStack *)&D_80126010)->top]);
        GeoRender_CommitMatrix(NULL);
        D_80124F68.flags[D_80124F68.top] = 1;
        pushed = 1;
    }
    D_80124D68[node->unk_30] = D_80124F68.stack[D_80124F68.top]; // PORT: a pointer (was s32)
    Geo_PrepareChildren(root);
    D_80124F68.top--;
    if (pushed != 0) {
        ((SceneScaleStack *)&D_80126010)->top--;
    }
}

/* Draws the node's display list with the material of its parent model part,
 * then processes the children. Same as Stadium 1's Geo_NodeDisplayListPart. */
// PORT: typed through S1_unk_D_86002F34_alt7 (were N64 offsets), as Stadion's Geo_NodeDisplayListPart
void Geo_NodeDisplayListPart(void *arg0) {
    S1_unk_D_86002F34_alt7 *node = arg0;
    if (node->unk_18 != NULL) {
        GeoRender_SubmitMaterial(node->unk_00.unk_03, D_80124D68[node->unk_1C]);
        GeoRender_SubmitDisplayList(node->unk_18, (node->unk_00.unk_02 & 4) != 0);
    }
    Geo_ProcessNodeChildren(arg0);
}

// PORT: a mod's model (src/port/mods.h) in place of its basis's. The basis's parts are still walked, with their drawing
// off: they give the shadow, and the list of places effects ask for, which then move to the mod's bones.
static s32 sPortModShadow = 0; // while they are: whether the shadow is drawn (Geo_NodeShadow)
S1_Vec3f *GeoRender_FindAnchorPosition(u8 *object, s16 id, S1_Vec3f *out);
static void Port_DrawModModel(S1_unk_D_86002F58_004_000 *node) {
    MtxF *matrix = &D_80124F68.matrices[D_80124F68.top];
    s32 drawing = D_800949A0;
    s32 i, k, id;
    f32 place[3];
    if (drawing != 0 && !(D_801261A4 & 2) && D_801261B0.level > 0) {
        S1_Vec3f scale;
        Gfx *list = Port_ModDraw(&scale.x);
        if (list != NULL) {
            scale.y = scale.z = scale.x;
            GeoRender_PushScaledMatrix(&scale, NULL);
            GeoRender_SubmitMaterial(1, D_80124F68.stack[D_80124F68.top]);
            gSPDisplayList(D_800D0510++, list);
            GeoRender_SetRenderMode(); // (its see-through meshes have another)
            GeoRender_ApplyMaterialState();
            ((SceneMaterialState *)D_801263A8)->unknown20 = NULL;
            D_80124F68.top--;
        }
    }
    sPortModShadow = drawing;
    D_800949A0 = 0;
    Geo_ProcessNodeChildren((S1_GraphNode *)node);
    D_800949A0 = drawing;
    sPortModShadow = 0;
    for (i = 0; Port_ModAnchor(i, &id, place); i++) {
        S1_Vec3f *anchor = GeoRender_FindAnchorPosition((u8 *)node, id, NULL);
        if (anchor == NULL) continue;
        for (k = 0; k < 3; k++) {
            (&anchor->x)[k] = place[0] * matrix->mf[0][k] + place[1] * matrix->mf[1][k] + place[2] * matrix->mf[2][k] + matrix->mf[3][k];
        }
    }
}

void Geo_NodeModelPart(void *root) {
    MtxF matrix;
    S1_Color_RGBA8_u32 reset_color;
    S1_unk_D_86002F58_004_000 *node = (S1_unk_D_86002F58_004_000 *)root;
    Port_XcheckModel(node->modelId, node->unk_000.unk_02, node->unk_040.unk_08,
                     &node->unk_01E.x, &node->unk_024.x, &node->unk_030.x);
    if (node->animType == ((ModelFrame *)D_80094910)->unk_18 /* PORT: typed (was N64 offset 0x18) */ || node->animType == 10) {
        node->anchorCount = 0;
        ModelAnim_BeginCurveContext((S1_unk_D_86002F58_004_000_040_raw *)&node->unk_040, D_80094904, (node->unk_000.unk_02 & 0x20) != 0);
        ModelAnim_BeginEventContext(&node->unk_054, D_80094904, (node->unk_000.unk_02 & 0x20) != 0);
        if (node->unk_000.unk_02 & 0x10) {
            MtxF_Multiply(&matrix, &node->unk_060, &D_80124F68.matrices[D_80124F68.top]);
        } else if (node->unk_000.unk_02 & 8) {
            MtxF_BuildBillboard(&matrix, &((S1_unk_D_86002F34_00C *)D_80094908)->unk_60.mtxf, &D_80124F68.matrices[D_80124F68.top], &node->unk_024, 1.0f); // PORT: pointers (were s32)
        } else if (node->unk_000.unk_02 & 0x80) {
            MtxF_SetRotationAndTransformTranslation(matrix.mf, (Vec3f *)&node->unk_024, (Vec3s *)&node->unk_01E);
            MtxF_Multiply(&matrix, &matrix, &D_80124F68.matrices[D_80124F68.top]);
        } else {
            MtxF_SetRotationTranslationF(matrix.mf, (Vec3f *)&node->unk_024, (Vec3s *)&node->unk_01E);
            MtxF_Multiply(&matrix, &matrix, &D_80124F68.matrices[D_80124F68.top]);
        }
        { // PORT: was &node->unk_030; a Pokémon that Dynamaxed is bigger
            f32 size = Port_BattleActorSize(node);
            Vec3f scale = { node->unk_030.x * size, node->unk_030.y * size, node->unk_030.z * size };
            MtxF_ScaleRows(&D_80124F68.matrices[D_80124F68.top + 1], &matrix, &scale);
        }
        if (!(node->unk_000.unk_02 & 4)) {
            D_80124F68.top++;
            GeoRender_CommitMatrix(NULL);
            D_8009491C = node;
            GeoRender_SetMaterialParams(node->unk_0A0, node->materialAlpha, node->textureMode);
            if (Port_ModPose(node, node->modelId, node->unk_040.unk_00, node->unk_040.unk_08 >> 16)) { // PORT
                Port_DrawModModel(node);
            } else {
                u32 effect = Port_EffectOfModel(node); // PORT: a mod's own effect is turned and painted
                Gfx *start = D_800D0510;
                if (node->modelId >= 0) {
                    ModelRenderer_AdvanceFrame(node);
                }
                Port_MoveEffects_DrawingModel(effect);
                Geo_ProcessNodeChildren(root);
                Port_MoveEffects_DrawingModel(0);
                Port_MoveEffects_PaintList(effect, start, 1);
                if (node->modelId >= 0) {
                    func_80070860(node);
                }
            }
            reset_color.rgba = 0xFFFFFF00;
            GeoRender_SetMaterialParams(reset_color, 0xFF, 0);
            D_8009491C = NULL;
        }
        ModelAnim_EndCurveContext();
        ModelAnim_EndEventContext();
        D_80124F68.top--;
    }
}

/* Pushes the node's matrix, draws its display list (after the node callback with
 * event 5), processes the children and pops the matrix. Same as Stadium 1's
 * Geo_NodeDisplayListMatrix. */
// PORT: typed through S1_unk_D_86002F34_alt8 (were N64 offsets), as Stadion's Geo_NodeDisplayListMatrix
void Geo_NodeDisplayListMatrix(void *arg0) {
    S1_unk_D_86002F34_alt8 *node = arg0;
    GeoRender_PushMultipliedMatrix(&node->unk_1C, NULL);
    if (node->unk_18 != NULL || node->unk_00.unk_10 != NULL) {
        GeoRender_SubmitMaterial(node->unk_00.unk_03, D_80124F68.stack[D_80124F68.top]);
        if (node->unk_00.unk_10 != NULL) {
            node->unk_00.unk_10(5, &node->unk_00);
        }
        GeoRender_SubmitDisplayList(node->unk_18, (node->unk_00.unk_02 & 4) != 0);
    }
    Geo_ProcessNodeChildren(arg0);
    D_80124F68.top--; // PORT: was D_80126008
}

/* Billboard node (type 0x18): MtxF_BuildBillboard builds a matrix whose 3x3 part comes from the
 * camera view matrix (D_80094908->unk_60), so the model always faces the camera, scaled by arg0->unk_28.
 * Draws the node's display list and processes the children. Built by GeoNode_CreateBillboard. */
// PORT: typed through S1_unk_D_86002F34_alt9 (were N64 offsets), as Stadion's Geo_NodeScale
void Geo_NodeBillboard(void *arg0) {
    MtxF sp30;
    S1_unk_D_86002F34_alt9 *node = arg0;
    MtxF_BuildBillboard(&sp30, &((S1_unk_D_86002F34_00C *)D_80094908)->unk_60.mtxf, &D_80124F68.matrices[D_80124F68.top], &node->unk_1C, node->unk_28);
    D_80124F68.top++;
    GeoRender_SetMatrix(&sp30, NULL);
    if (node->unk_18 != NULL || node->unk_00.unk_10 != NULL) {
        GeoRender_SubmitMaterial(node->unk_00.unk_03, D_80124F68.stack[D_80124F68.top]);
        if (node->unk_00.unk_10 != NULL) {
            node->unk_00.unk_10(5, &node->unk_00);
        }
        GeoRender_SubmitDisplayList(node->unk_18, (node->unk_00.unk_02 & 4) != 0);
    }
    Geo_ProcessNodeChildren(arg0);
    D_80124F68.top--;
}

// PORT: typed through S1_unk_D_86002F34_alt9 (were N64 offsets), as Stadion's Geo_NodeDisplayList
void Geo_NodeDisplayList(void *arg0) {
    S1_unk_D_86002F34_alt9 *node = arg0;
    if (node->unk_18 != NULL || node->unk_00.unk_10 != NULL) {
        GeoRender_SubmitMaterial(node->unk_00.unk_03, D_80124F68.stack[D_80124F68.top]);
        if (node->unk_00.unk_10 != NULL) {
            node->unk_00.unk_10(5, &node->unk_00);
        }
        GeoRender_SubmitDisplayList(node->unk_18, (node->unk_00.unk_02 & 4) != 0);
    }
    Geo_ProcessNodeChildren(arg0);
}

// PORT: as Stadion's Geo_NodeShadowTexture: the texture descriptors are pointers (were s32), taken from the shadow
// context node's tables through Port_DescAt (12-byte big-endian records in ROM model data)
void Geo_NodeShadowTexture(void *root) {
    Color_RGBA8_u32 color;
    S1_unk_D_86002F34_alt10 *node = (S1_unk_D_86002F34_alt10 *)root;
    GeoShadowContextNode *context = (GeoShadowContextNode *)D_80094920;
    void *texture;
    void *material;
    Gfx *display_list;
    texture = NULL;
    material = NULL;
    display_list = node->unk_18;
    if (node->unk_22 == 1) {
        color.rgba = 0xFFFFFFFF;
    } else {
        color.rgba = node->unk_24.rgba;
    }
    if (node->unk_1C >= 0 && context != NULL) {
        texture = Port_DescAt(context->table0, node->unk_1C, sizeof(SceneTextureData));
    }
    if (node->unk_1E >= 0 && context != NULL) {
        material = Port_DescAt(context->table1, node->unk_1E, sizeof(SceneTextureData));
    }
    if (D_8009491C != NULL) {
        color.r = (color.r * ((S1_unk_D_86002F58_004_000 *)D_8009491C)->unk_03C.r) / 255;
        color.g = (color.g * ((S1_unk_D_86002F58_004_000 *)D_8009491C)->unk_03C.g) / 255;
        color.b = (color.b * ((S1_unk_D_86002F58_004_000 *)D_8009491C)->unk_03C.b) / 255;
    }
    ModelAnim_GetEventAtFrame(&texture, context != NULL ? context->table0 : NULL, node->unk_20);
    GeoRender_SetMaterialTexture(node->unk_22, color, texture, material, display_list);
    Geo_ProcessNodeChildren(root);
}

/* Records the translation of the current matrix as anchor `id` of the model
 * being drawn, up to 12 anchors. Same as Stadium 1's
 * GeoRender_RecordAnchorPosition. */
void GeoRender_RecordAnchorPosition(s32 id) {
    MtxF *matrix;
    SceneAnchorPosition *anchor;
    if (((SceneDisplayObjectAnchors *)D_8009491C) != NULL) {
        if (((SceneDisplayObjectAnchors *)D_8009491C)->anchorCount < 12) {
            anchor = &((SceneDisplayObjectAnchors *)D_8009491C)->anchors[
                ((SceneDisplayObjectAnchors *)D_8009491C)->anchorCount++];
            matrix = &D_80124F68.matrices[
                D_80124F68.top];
            anchor->id = id;
            anchor->position.x = matrix->mf[3][0];
            anchor->position.y = matrix->mf[3][1];
            anchor->position.z = matrix->mf[3][2];
        }
    }
}

void Geo_NodeAnchor(void *arg0) {
    GeoRender_RecordAnchorPosition(((S1_unk_D_86002F34_alt3 *)arg0)->unk_18); // PORT: typed (was N64 offset 0x18)
    Geo_ProcessNodeChildren(arg0);
}

 void Geo_NodeGroup(void *arg0) { Geo_ProcessNodeChildren(arg0); }

static void Port_NodeShadow(S1_unk_D_86002F34_alt12 *node);
void Geo_NodeShadow(S1_unk_D_86002F34_alt12 *node) { // PORT: a mod's Pokémon has its basis's shadow
    s32 drawing = D_800949A0;
    if (sPortModShadow != 0) D_800949A0 = sPortModShadow;
    if (gPortMirrorMatrix != NULL) D_800949A0 = 0; // (water mirrors no shadow; the walk still notes the anchor)
    Port_NodeShadow(node);
    D_800949A0 = drawing;
}

static void Port_NodeShadow(S1_unk_D_86002F34_alt12 *node) {
    Vec3f position;
    Vec3f up;
    S1_Vec3f scale;
    f32 height_scale;
    MtxF basis;
    MtxF *current;
    Gfx *commands;

    current = &D_80124F68.matrices[D_80124F68.top];
    commands = Gfx_AllocDisplayList(2 * sizeof(Gfx));
    if (GeoRender_FindAnchorPosition(D_8009491C, 100, NULL) == NULL) {
        GeoRender_RecordAnchorPosition(100);
    }
    Vec3f_SetComponentsDuplicate(&position, current->mf[3][0], current->mf[3][1] + node->unk_1E, current->mf[3][2]);
    position.y = 0.0f;
    if (((S1_unk_D_86002F58_004_000 *)D_8009491C)->unk_000.unk_02 & 0x40) {
        Vec3f_SetComponentsDuplicate(&up, 0.0f, 1.0f, 0.0f);
        MtxF_GetAxisScales(&current->mf[0][0], &scale.x);
        height_scale = 1.0f - ((current->mf[3][1] - position.y) / 1000.0f);
        if (height_scale < 0.5f) {
            height_scale = 0.5f;
        }
        if (height_scale > 1.0f) {
            height_scale = 1.0f;
        }
        scale.x *= (node->unk_1A / 100.0f) * height_scale;
        scale.z *= (node->unk_1C / 100.0f) * height_scale;
        MtxF_SetOrthonormalBasis(basis.mf, &up, &position, ((S1_unk_D_86002F58_004_000 *)D_8009491C)->unk_01E.y);
        MtxF_ScaleRows(&D_80124F68.matrices[D_80124F68.top + 1], &basis, &scale);
        D_80124F68.top++;
        GeoRender_CommitMatrix(NULL);
        if (node->unk_18 == 0) {
            gSPBranchList(&commands[1], Util_ConvertAddrToVirtAddr((uintptr_t)D_1000C80));
        } else {
            gSPBranchList(&commands[1], Util_ConvertAddrToVirtAddr((uintptr_t)D_1000D08));
        }
        gDPSetEnvColor(&commands[0], 0, 0, 0, (s32)(120.0f * height_scale));
        if (((S1_unk_D_86002F58_004_000 *)D_8009491C)->unk_000.unk_02 & 2) {
            GeoRender_SubmitMaterial(7, D_80124F68.stack[D_80124F68.top]);
        } else {
            GeoRender_SubmitMaterial(6, D_80124F68.stack[D_80124F68.top]);
        }
        gDPSetFogColor(D_800D0510++, 255, 255, 255, 0);
        gDPSetPrimColor(D_800D0510++, 0, ((S1_unk_D_86002F58_004_000 *)D_8009491C)->materialAlpha, 255, 255, 255, 255);
        GeoRender_SubmitDisplayList(commands, 1); // PORT: the list itself (PORT_PHYS made it a 32-bit word)
        Geo_ProcessNodeChildren(node);
        D_80124F68.top--;
    }
}

void Geo_RenderRootNode(u8 *node) {
    if (node[1] & 1) {
        gDPPipeSync(D_800D0510++);
        gDPSetTextureLOD(D_800D0510++, G_TL_TILE);
        gDPSetTextureLUT(D_800D0510++, G_TT_NONE);
        gDPSetTextureDetail(D_800D0510++, G_TD_CLAMP);
        gDPSetTexturePersp(D_800D0510++, G_TP_PERSP);
        gDPSetTextureFilter(D_800D0510++, G_TF_BILERP);
        gDPSetTextureConvert(D_800D0510++, G_TC_FILT);
        gDPSetCombineKey(D_800D0510++, G_CK_NONE);
        gDPSetAlphaCompare(D_800D0510++, G_AC_NONE);
        gDPSetColorDither(D_800D0510++, G_CD_MAGICSQ);
        gDPSetAlphaDither(D_800D0510++, G_AD_PATTERN);
        FrameCounter_Update();
        D_8009490C = node; // PORT: a pointer (was s32)
        Geo_ProcessNodeChildren(node);
        D_8009490C = NULL;
    }
    D_80094900 = 0;
}

void Geo_ProcessCallbacks(S1_GraphNode *root, s32 event) {
    S1_GraphNode *node = root;
    S1_GraphNode **slot;
    do {
        if (node->unk_10 != NULL) {
            node->unk_10(event, node);
        }
        if (node->unk_0C != NULL) {
            switch (node->unk_00) {
            default:
                slot = NULL;
                break;
            case 2:
                slot = (S1_GraphNode **)&D_80094908;
                break;
            case 4:
                slot = (S1_GraphNode **)&D_80094910;
                break;
            case 6:
                slot = (S1_GraphNode **)&D_80094918;
                break;
            case 22:
                slot = (S1_GraphNode **)&D_8009491C;
                break;
            }
            if (slot != NULL) {
                *slot = node;
            }
            Geo_ProcessCallbacks((S1_GraphNode *)node->unk_0C, event);
            if (slot != NULL) {
                *slot = NULL;
            }
        }
        node = node->unk_08;
    } while (node != root);
}

/*
 * Stores value in the global D_80094900.
 * Called by PokeIcon_RenderSlot (//@src/44300.c).
 */
void func_8003C964(s32 value) { D_80094900 = value; }

void GeoRender_AdvanceFrameCounter(void) { D_80094904++; }

s32 GeoRender_IsModelFrameCurrent(void) { s32 var_v1 = 1; if (D_80094910 != NULL) { var_v1 = D_80094910->unk_1A == D_80094904; } return var_v1; }

// PORT: typed through SceneDisplayObjectAnchors, as GeoRender_RecordAnchorPosition records them (were N64 offsets 0xA7, 0xA8 and 0xAC)
S1_Vec3f *GeoRender_FindAnchorPosition(u8 *object, s16 id, S1_Vec3f *out) {
    SceneDisplayObjectAnchors *anchors = (SceneDisplayObjectAnchors *)object;
    s32 i;
    for (i = 0; i < anchors->anchorCount; i++) {
        if (id == anchors->anchors[i].id) {
            if (out != NULL) {
                *out = anchors->anchors[i].position;
            }
            return &anchors->anchors[i].position;
        }
    }
    return NULL;
}

