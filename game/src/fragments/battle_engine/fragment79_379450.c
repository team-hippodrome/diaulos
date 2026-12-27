#include "global.h"
#include "fragment79.h"
#include "40600.h"
#include "geo.h"
#include "DiaulosPort.h"
#include "arena.h" // PORT: arena mods

extern unk_D_841833E0 sBattleStageBaseLights[];

// PORT: the stage's row of sBattleStageBaseLights, or an arena mod's colours (src/port/arena.h) where it gives any
static unk_D_841833E0 Port_StageLights(void) {
    unk_D_841833E0 row = sBattleStageBaseLights[sBattleStageIndex];
    u8 ambient[3];
    Port_ArenaLight(0, &row.unk_00[0].r);
    Port_ArenaLight(1, &row.unk_00[1].r);
    if (Port_ArenaLight(2, ambient)) {
        row.r = ambient[0];
        row.g = ambient[1];
        row.b = ambient[2];
    }
    return row;
}
// PORT: D_80094908 is declared in a header

// Same code as func_82905830 in fragment67_3422F0.c, on this file's tables: copies the
// first color (bytes 0-2) of the 12-byte sBattleStageBaseLights row sBattleStageIndex into node bytes
// 0x18-0x1A, scaled by the first tint in sBattleStageLightTints unless that tint is white, and
// offsets the angles from Vec3f_CalculateDistanceAngles into node halfwords 0x1C/0x1E.
//@src/fragments/67/fragment67_3422F0.c
s32 BattleStage_PrimaryLightCallback(s32 arg0, SceneDirectionalLight *arg1) {
    s16 pad0, pad1, pad2; // FAKE: unused locals that set the frame size; diff score 27 without them.
    f32 sp30; // PORT: the distance Vec3f_CalculateDistanceAngles stores (was s16, which the f32 store overran)
    s16 sp2E;
    s16 sp2C;

    if (arg0 == 0) {
        ((SceneDirectionalLight *)arg1)->color.r = Port_StageLights().unk_00[0].r;
        ((SceneDirectionalLight *)arg1)->color.g = Port_StageLights().unk_00[0].g;
        ((SceneDirectionalLight *)arg1)->color.b = Port_StageLights().unk_00[0].b;
    }
    if (arg0 == 2) {
        // FAKE: the white test reads the tint through pointer arithmetic on tints; diff score 20 without it.
        if ((sBattleStageLightTints.tints->r & sBattleStageLightTints.tints->g & sBattleStageLightTints.tints->b) == 0xFF) {
            ((SceneDirectionalLight *)arg1)->color.r = Port_StageLights().unk_00[0].r;
            ((SceneDirectionalLight *)arg1)->color.g = Port_StageLights().unk_00[0].g;
            ((SceneDirectionalLight *)arg1)->color.b = Port_StageLights().unk_00[0].b;
        } else {
            ((SceneDirectionalLight *)arg1)->color.r = (sBattleStageLightTints.tints[0].r * Port_StageLights().unk_00[0].r) / 255;
            ((SceneDirectionalLight *)arg1)->color.g = (sBattleStageLightTints.tints[0].g * Port_StageLights().unk_00[0].g) / 255;
            ((SceneDirectionalLight *)arg1)->color.b = (sBattleStageLightTints.tints[0].b * Port_StageLights().unk_00[0].b) / 255;
        }
        Vec3f_CalculateDistanceAngles(&((S1_unk_D_86002F34_00C *)((void *)D_80094908))->unk_60.at, &((S1_unk_D_86002F34_00C *)((void *)D_80094908))->unk_60.eye, /* PORT: typed (N64 +0xB4 / +0xA8) */ &sp30, &sp2E, &sp2C);
        ((SceneDirectionalLight *)arg1)->pitch = sp2E + 0x2000;
        ((SceneDirectionalLight *)arg1)->yaw = sp2C - 0x2000;
    }
    return 0;
}

// Same code as BattleStage_PrimaryLightCallback for the second color (row bytes 4-6) and the second tint;
// the halfword at 0x1C is -0x2000 minus the angle and the one at 0x1E adds 24576.
s32 BattleStage_SecondaryLightCallback(s32 arg0, SceneDirectionalLight *arg1) {
    s16 pad0, pad1, pad2; // FAKE: unused locals that set the frame size; diff score 27 without them.
    f32 sp30; // PORT: the distance Vec3f_CalculateDistanceAngles stores (was s16, which the f32 store overran)
    s16 sp2E;
    s16 sp2C;

    if (arg0 == 0) {
        ((SceneDirectionalLight *)arg1)->color.r = Port_StageLights().unk_00[1].r;
        ((SceneDirectionalLight *)arg1)->color.g = Port_StageLights().unk_00[1].g;
        ((SceneDirectionalLight *)arg1)->color.b = Port_StageLights().unk_00[1].b;
    }
    if (arg0 == 2) {
        // FAKE: the white test reads the tint through pointer arithmetic on tints; diff score 20 without it.
        if (((sBattleStageLightTints.tints + 1)->r & (sBattleStageLightTints.tints + 1)->g & (sBattleStageLightTints.tints + 1)->b) == 0xFF) {
            ((SceneDirectionalLight *)arg1)->color.r = Port_StageLights().unk_00[1].r;
            ((SceneDirectionalLight *)arg1)->color.g = Port_StageLights().unk_00[1].g;
            ((SceneDirectionalLight *)arg1)->color.b = Port_StageLights().unk_00[1].b;
        } else {
            ((SceneDirectionalLight *)arg1)->color.r = (sBattleStageLightTints.tints[1].r * Port_StageLights().unk_00[1].r) / 255;
            ((SceneDirectionalLight *)arg1)->color.g = (sBattleStageLightTints.tints[1].g * Port_StageLights().unk_00[1].g) / 255;
            ((SceneDirectionalLight *)arg1)->color.b = (sBattleStageLightTints.tints[1].b * Port_StageLights().unk_00[1].b) / 255;
        }
        Vec3f_CalculateDistanceAngles(&((S1_unk_D_86002F34_00C *)((void *)D_80094908))->unk_60.at, &((S1_unk_D_86002F34_00C *)((void *)D_80094908))->unk_60.eye, /* PORT: typed (N64 +0xB4 / +0xA8) */ &sp30, &sp2E, &sp2C);
        ((SceneDirectionalLight *)arg1)->pitch = -0x2000 - sp2E;
        ((SceneDirectionalLight *)arg1)->yaw = sp2C + 24576;
    }
    return 0;
}

// Geo layout callback (command 0x08 in sBattleMainGeoLayout) on the stage's ambient light node: copies the ambient color (bytes
// 8-10) of table entry sBattleStageIndex (set by BattleStage_InitMainSceneGraph) into the node's color, scaled by sBattleStageLightTints's color unless
// that is white.
// PORT: the node is the ambient light (S1_unk_D_86002F34_alt19, three color bytes; was written through
// SceneDirectionalLight, whose Color_RGBA8_u32 names its bytes in reverse on a little-endian host: red landed past
// the color and green/blue swapped, so the ambient kept the geo layout's red. Ecruteak Gym's 0x37 grey ambient became
// 0x64/0x37/0x37 and tinted every Pokemon pink).
s32 BattleStage_AmbientLightCallback(s32 arg0, unk_func_8410A074 *node) {
    S1_unk_D_86002F34_alt19 *ambient = (S1_unk_D_86002F34_alt19 *)node;

    if (arg0 == 0) {
        node->color.r = Port_StageLights().r;
        node->color.g = Port_StageLights().g;
        node->color.b = Port_StageLights().b;
    }
    if (arg0 == 2) {
        if ((sBattleStageLightTints.r & sBattleStageLightTints.g & sBattleStageLightTints.b) == 0xFF) {
            node->color.r = Port_StageLights().r;
            node->color.g = Port_StageLights().g;
            node->color.b = Port_StageLights().b;
        } else {
            node->color.r = (Port_StageLights().r * sBattleStageLightTints.r) / 255;
            node->color.g = (Port_StageLights().g * sBattleStageLightTints.g) / 255;
            node->color.b = (Port_StageLights().b * sBattleStageLightTints.b) / 255;
        }
    }
    return 0;
}

// ---- PORT: an arena mod in place of the stage (src/port/arena.h) ----

extern Mtx *gPortMirrorMatrix;       // 39C70.c
void MtxF_ToFixed(void *destination, MtxF *source);

static Mtx *Port_ArenaMatrix(f32 scaleY, f32 x, f32 y, f32 z) {
    Mtx *fixed = Gfx_AllocDisplayList(sizeof(Mtx));
    MtxF m;
    bzero(&m, sizeof(m));
    m.mf[0][0] = m.mf[2][2] = m.mf[3][3] = 1.0f;
    m.mf[1][1] = scaleY;
    m.mf[3][0] = x;
    m.mf[3][1] = y;
    m.mf[3][2] = z;
    MtxF_ToFixed(fixed, &m);
    return fixed;
}

static void Port_ArenaProjection(S1_unk_D_86002F34_00C *camera) {
    gSPPerspNormalize(D_800D0510++, camera->unk_24.perspNorm);
    gSPMatrix(D_800D0510++, PORT_PHYS(camera->unk_24.mtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
    gSPMatrix(D_800D0510++, PORT_PHYS(camera->unk_60.p_mtxf), G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
    if (gPortMirrorMatrix != NULL) {
        gSPMatrix(D_800D0510++, gPortMirrorMatrix, G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
    }
}

// The sky is as far as the picture goes, so it stays around the eye (seen from eyeY)
static void Port_ArenaMeshes(S1_unk_D_86002F34_00C *camera, f32 eyeY, s32 skyOnly) {
    void *sky = Port_ArenaSkyList(&camera->unk_60.eye.x, &camera->unk_60.at.x, &camera->unk_60.up.x, camera->unk_24.fovy, camera->unk_24.aspect, gPortMirrorMatrix != NULL);
    void *solid = skyOnly ? NULL : Port_ArenaList(PORT_ARENA_SOLID);
    Port_ArenaProjection(camera);
    if (sky != NULL) {
        gSPMatrix(D_800D0510++, Port_ArenaMatrix(1.0f, camera->unk_60.eye.x, eyeY, camera->unk_60.eye.z), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPDisplayList(D_800D0510++, sky);
    }
    gSPMatrix(D_800D0510++, Port_ArenaMatrix(1.0f, 0.0f, 0.0f, 0.0f), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    if (solid != NULL) {
        gSPDisplayList(D_800D0510++, solid);
    }
}

// Called at the stage's place in the scene, before the Pokemon and the effects: the nodes after `node`. With water, those
// are drawn here once already, upside down below its surface.
static void Port_DrawArena(S1_GraphNode *node) {
    S1_unk_D_86002F34_00C *camera = D_80094908;
    S1_GraphNode *first = (S1_GraphNode *)D_80094910->node.unk_0C;
    S1_GraphNode *next;
    f32 height;
    void *list;
    s32 water = Port_ArenaWater(&height);
    s32 above = water && camera->unk_60.eye.y > height; // from below there is no surface, only the sky's mirror image

    Port_InterpNode(node);
    if (water) {
        Port_InterpPass(1);
        gPortMirrorMatrix = Port_ArenaMatrix(-1.0f, 0.0f, 2.0f * height, 0.0f);
        gSPSetExtraGeometryMode(D_800D0510++, G_EX_INVERT_CULLING);
        Port_ArenaMeshes(camera, 2.0f * height - camera->unk_60.eye.y, !above);
        for (next = node->unk_08; above && next != first; next = next->unk_08) {
            if (!(next->unk_01 & 1)) continue;
            if (next->unk_10 != NULL) next->unk_10(2, next);
            Port_InterpNode(next);
            ((void (*)(S1_GraphNode *))D_80094924[next->unk_00])(next); // its draw handler
        }
        gSPClearExtraGeometryMode(D_800D0510++, G_EX_INVERT_CULLING);
        gPortMirrorMatrix = NULL;
        Port_InterpPass(0);
        Port_InterpNode(node);
    }
    Port_ArenaMeshes(camera, camera->unk_60.eye.y, FALSE);
    if (above) {
        list = Port_ArenaWaterList(&camera->unk_60.eye.x, D_80094904);
        // (a little below the height it mirrors at, or the Pokemon's shadows would be level with it and flicker)
        gSPMatrix(D_800D0510++, Port_ArenaMatrix(1.0f, 0.0f, height - 1.0f, 0.0f), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPDisplayList(D_800D0510++, list);
        gSPMatrix(D_800D0510++, Port_ArenaMatrix(1.0f, 0.0f, 0.0f, 0.0f), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    }
    list = Port_ArenaList(PORT_ARENA_SEE_THROUGH);
    if (list != NULL) {
        gSPDisplayList(D_800D0510++, list);
    }
}

/* No-op geo layout callback returning 0 before stage geometry traversal. */
// PORT: an arena mod is drawn here: it is the callback of the node just before the stage's
s32 BattleStage_GeoNoopCallback(s32 arg0, S1_GraphNode *arg1) {
    if (arg0 == 2 && Port_ArenaActive() && gPortMirrorMatrix == NULL) { // PORT
        Port_DrawArena(arg1);
    }
    return 0;
}

/* Geo layout callback for the secondary split-screen camera that sets the active render layer D_80094910->unk_18 to 3 on event 2. */
s32 BattleStage_BeginSecondaryPassCallback(s32 arg0, s32 arg1) {
    ModelFrame *ptr = D_80094910; // PORT: typed (was u8 *)
    if (arg0 == 2) {
        ptr->unk_18 = 3;
    }
    return 0;
}

/* Geo layout callback for the secondary split-screen camera that restores the active render layer D_80094910->unk_18 to 0 on event 2. */
s32 BattleStage_EndSecondaryPassCallback(s32 arg0, s32 arg1) {
    ModelFrame *ptr = D_80094910; // PORT: typed (was u8 *)
    if (arg0 == 2) {
        ptr->unk_18 = 0;
    }
    return 0;
}

/* Alpha-blends an RGBA5551 backdrop fill color toward D_80128C5C by D_80128C5C.a and repacks it with alpha bit 1. */
s32 BattleStage_BlendBackdropColor16(u16 arg0) {
    u8 alpha;
    s32 r;
    s32 g;
    s32 b;
    r = (arg0 >> 11) & 0x1F;
    g = (arg0 >> 6) & 0x1F;
    b = (arg0 >> 1) & 0x1F;
    alpha = D_80128C5C.a;
    if (alpha) {
        r = (((((r * 8) + (r >> 2)) * (0xFF - alpha)) + (D_80128C5C.r * alpha)) / 255) >> 3;
        g = (((((g * 8) + (g >> 2)) * (0xFF - alpha)) + (D_80128C5C.g * alpha)) / 255) >> 3;
        b = (((((b * 8) + (b >> 2)) * (0xFF - alpha)) + (D_80128C5C.b * alpha)) / 255) >> 3;
    }
    return ((((r << 11) | (g << 6)) | (b << 1)) | 1) & 0xFFFF;
}

extern void GfxImage_ClearDepthRectangle(u8 *, s32, s32, s32, s32);
extern void GfxImage_FillCurrent(u8 *, s32);

/* Clears the battle viewport according to stage backdrop descriptor sBattleStageBackdrop: clears depth (0), fills black (-1 or >= 0x10000), or fills blended RGBA5551 color. */
void BattleStage_DrawBackdrop(void) {
    s32 value = sBattleStageBackdrop;
    if (value == 0) {
        GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 0x140, 0xF0);
    } else if (value == -1) {
        GfxImage_FillCurrent(&D_800D0510, 1);
    } else if ((u32)value < 0x10000) {
        s32 converted = BattleStage_BlendBackdropColor16(value);
        GfxImage_FillCurrent(&D_800D0510, converted & 0xFFFF);
    } else {
        GfxImage_FillCurrent(&D_800D0510, 1);
    }
}

/* Sets the uniform stage geometry scale D_80128C54[1] (D_80128C58) applied by stage model callback func_81003768. */
void BattleStage_SetStageScale(f32 arg0) {
    D_80128C54[1] = arg0;
}

/* Sets the RGBA stage fog/backdrop blend color D_80128C5C (at D_80128C54 + 8) used for backdrop tinting and stage model fog blending. */
void BattleStage_SetBackdropBlendColor(u8 arg0, u8 arg1, u8 arg2, u8 arg3) { volatile u8 *state; state = (volatile u8 *)D_80128C54; state += 8; state[0] = arg0; state[1] = arg1; state[2] = arg2; state[3] = arg3; }

extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c

// PORT: arg2 is the stage file loaded from archive 0x10, whose entry is MIPS code (called as arg2(n, 0) on the N64):
// Port_CallBlobEntry interprets it. arg1 is the pool state (were s32).
/* Stores the stage index, resets backdrop blend color and stage scale, queries stage geometry and backdrop from callback arg2, and builds the primary scene graph sBattleMainSceneGraphRoot. */
void BattleStage_InitMainSceneGraph(s32 arg0, S1_MemoryBlock *arg1, void *arg2) {
    sBattleStageIndex = arg0;
    BattleStage_SetBackdropBlendColor(0xFF, 0xFF, 0xFF, 0);
    BattleStage_SetStageScale(1.0f);
    sBattleStageGeoLayoutPtr = (void *)Port_CallBlobEntry(arg2, 0, 0); // PORT: pointer-sized
    if (Port_ArenaBegin()) { // PORT: an arena mod: no nodes in the stage's place (0x04: return)
        static u32 sNoStage[] = { 0x04000000 };
        sBattleStageGeoLayoutPtr = sNoStage;
    }
    sBattleMainSceneGraphRoot = process_geo_layout(arg1, sBattleMainGeoLayout);
    sBattleStageBackdrop = (s32)Port_CallBlobEntry(arg2, 1, 0);
    { // PORT: an arena mod's backdrop
        u16 backdrop;
        if (Port_ArenaBackdrop(&backdrop)) sBattleStageBackdrop = backdrop;
    }
}

/* Builds the secondary split-screen battle scene graph sBattleSplitSceneGraphRoot from geo layout sBattleSplitGeoLayout. */
void BattleStage_InitSecondarySceneGraph(s32 arg0, S1_MemoryBlock *arg1, void *arg2) { // PORT: arg1 is the pool state, arg2 the stage file (were s32)
    sBattleSplitSceneGraphRoot = process_geo_layout(arg1, sBattleSplitGeoLayout);
}
