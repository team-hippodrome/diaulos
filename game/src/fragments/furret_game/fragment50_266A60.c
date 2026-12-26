#include "global.h"
#include "fragment64_shared.h"
#include "controller.h" // PORT: D_800CE060 (was a local u8[])
#include "geo.h" // PORT: the render globals
#include "fragment50.h"
#include "27590.h"
#include "7A50.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "fragments/minigame_actor_framework/fragment48.h"
#include "fragments/minigame_physics_support/fragment65.h"
#include "3FBE0.h"
#include "8470.h"
#include "4CC20.h"
#include "36300.h"
#include "3A00.h"
#include "3D630.h"
#include "39C70.h"
#include "3280.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8* Asset_LoadToSegment(s32, u8*, u8*, s32);
void Gfx_FreeDisplayListBuffers(void);
void Gfx_InitDisplayListBuffers(s32, s32);
u8 StageContext_GetFadeMode(void);
void Cont_ResetInputModes(void);
// PORT: StageContext_Activate is declared in port_types.h
void StageContext_Deactivate(void);
void StageLoader_RunFrames(s32);
void Audio_HandleEngineCommand(u16);
u8* Font_Init(s32, s32);
void func_80047610(void);
// PORT: ResourceManager_Init is declared in port_types.h
void func_8004C398(void);
// PORT: ResourceManager_LoadTextureFile is declared in 4CC20.h
void Game_ReadInputs(void);
void func_87F061D0(void);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
void SceneMotion_ResolvePlayerContacts(void);
// PORT: StageContext_Allocate is declared in port_types.h



// PORT: D_8620E198 is declared in a header
extern void *D_87F119DC;
void func_86200020(s32 arg0) {
    *(s32 *)((u8 *)D_8620E198 + 0x73CC0) = arg0;
    *(s32 *)((u8 *)D_8620E198 + 0xE8) = 7;
    *(s32 *)((u8 *)D_8620E198 + 0xEC) = 8;
    StageContext_SetClearColor(0xFFFF);
    StageFade_StartFromTransparent(0xA);
}
void func_86200020_padding(void) {}

/* mkdraft:func_86200080 begin */

void func_86200080(Vtx *vtx, FurretCollisionSet *set) {
    s32 node_index;
    s32 point_index;
    FurretTriangle *node;

    node = set->triangles;
    for (node_index = 0; node_index < set->count; node_index++, node++) {
        point_index = 0;
        while (point_index != 3) {
            Vec3f *point = &set->points[node->indices[point_index]];

            point_index++;
            vtx++;
            vtx[-1].v.ob[0] = (s16)point->x;
            vtx[-1].v.ob[1] = (s16)point->y;
            vtx[-1].v.ob[2] = (s16)point->z;
            vtx[-1].v.flag = 0;
            vtx[-1].v.tc[0] = (s16)(point->x * 32.0f);
            vtx[-1].v.tc[1] = (s16)(point->z * 32.0f);
            vtx[-1].v.cn[0] = (s8)(node->x * 127.0f);
            vtx[-1].v.cn[1] = (s8)(node->y * 127.0f);
            vtx[-1].v.cn[2] = (s8)(node->z * 127.0f);
            vtx[-1].v.cn[3] = 0xFF;
        }
    }
}
/* mkdraft:func_86200080 end */

// PORT: D_8620E198 is declared in a header
void func_862002A4(void) {
    s32 i;

    for (i = 0; i < D_8620DF90; i++) {
        func_86200080(FURRET_HOST->triangleVertices[i], &D_8620DF60[i]);
    }
}
/* mkdraft:func_86200344 begin */
extern Gfx *D_800D0510;
// PORT: D_8620E198 is declared in a header
extern void GeoRender_ApplyMaterialState(void);

void func_86200344(s32 arg0, s32 arg1) {
    s32 i;
    s32 j;
    s32 n;
    Vtx *vtx;

    for (i = 0; i < D_8620DF90; i++) {
        vtx = FURRET_HOST->triangleVertices[i];
        n = D_8620DF60[i].count;
        if (arg0 == 5) {
            gDPPipeSync(D_800D0510++);
            gSPSetGeometryMode(D_800D0510++, 0x400);
            gDPSetCombine(D_800D0510++, 0x5259FF, 0xFFFFFE38);
            gDPSetEnvColor(D_800D0510++, 0x78, 0xC8, 0x78, 0xFF);
            gSPTexture(D_800D0510++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
            for (j = 0; j < n * 3; j += 3) {
                gSPVertex(D_800D0510++, vtx, 4, 0);
                gSP1Triangle(D_800D0510++, 0, 1, 2, 0);
                vtx += 3;
            }
            GeoRender_ApplyMaterialState();
        }
    }
}
/* mkdraft:func_86200344 end */

// PORT: func_87F0277C is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
// PORT: D_8620E198 is declared in a header
void SceneMotion_CreateThreeModels(void) {
    s32 i;
    void *result;
    u8 *model;
    for (i = 0; i < 3; i++) {
        result = func_87F025B8(&FURRET_HOST->pool2, 0);
        if (result != 0) {
            model = (u8 *)&((MinigameModelSlot *)result)->model; // PORT: the slot's model (was N64 offset 0x24)
            ModelRenderer_ClearDisplayObject(model);
            Model_InitDisplayObject(model, 0, -1, FURRET_HOST->models155[i]);
        }
    }
}

extern void Vec3f_Normalize(f32 *);

void func_862005B4(Vec3f *points, FurretTriangle *triangle, s32 count) {
    f32 cross[3];
    s32 i;

    for (i = 0; i < count; i++, triangle++) {
        Vec3f_CrossProductFromPoints(cross, (f32 *)&points[triangle->indices[0]], (f32 *)&points[triangle->indices[1]],
                                     (f32 *)&points[triangle->indices[2]]);
        Vec3f_Normalize(cross);
        triangle->x = cross[0];
        triangle->y = cross[1];
        triangle->z = cross[2];
        triangle->w = -((triangle->x * points[triangle->indices[0]].x) + (triangle->y * points[triangle->indices[0]].y) +
                        (triangle->z * points[triangle->indices[0]].z));
    }
}

void func_862006C8(void) {
    s32 i;

    for (i = 0; i < D_8620DF90; i++) {
        func_862005B4(D_8620DF60[i].points, D_8620DF60[i].triangles, D_8620DF60[i].count);
    }
}

extern void GeoCamera_SetEyeAtUp(void *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, u16 arg7);// PORT: as defined in game/src/38A00.c
// PORT: D_8620E198 is declared in a header
s32 func_86200738(s32 arg0, S1_GraphNode *arg1) {
    GeoCamera_SetEyeAtUp(arg1, *(f32 *)FURRET_ADDR(0x70), *(f32 *)FURRET_ADDR(0x74), *(f32 *)FURRET_ADDR(0x78),
                  *(f32 *)FURRET_ADDR(0x7C), *(f32 *)FURRET_ADDR(0x80), *(f32 *)FURRET_ADDR(0x84), 0);
    return 1;
}
extern void Vec3f_CalculateDistanceAngles(void *, void *, s32 *, s16 *, s16 *); // PORT: void * where the definition takes a pointer
s32 func_86200794(s32 a, SceneDirectionalLight *p) {
    s16 pad;
    s32 x;
    s16 y;
    s16 z;

    if (a == 2) {
        Vec3f_CalculateDistanceAngles(
            &D_80094908->unk_60.at,
            &D_80094908->unk_60.eye,
            &x,
            &y,
            &z
        );
        p->pitch = y + DEG_TO_BINANG(45);
        p->yaw = z - DEG_TO_BINANG(45);
    }
    return 0;
}

extern void Vec3f_CalculateDistanceAngles(void *, void *, s32 *, s16 *, s16 *);
s32 func_862007FC(s32 arg0, SceneDirectionalLight *arg1) {
    s16 pad;
    s32 sp28;
    s16 sp26;
    s16 sp24;
    if (arg0 == 2) {
        Vec3f_CalculateDistanceAngles(&D_80094908->unk_60.at, &D_80094908->unk_60.eye, &sp28, &sp26, &sp24);
        arg1->pitch = (s16)(-DEG_TO_BINANG(45) - sp26);
        arg1->yaw = (s16)(sp24 + DEG_TO_BINANG(135));
    }
    return 0;
}
void func_862007FC_padding(void) {}

extern s32 Geometry_IsPointInTriangleXZ(f32, f32, f32, f32, f32, f32, f32, f32);

FurretTriangle *func_86200870(MinigameModelSlot *slot) {
    s32 index;
    s32 i;
    FurretCollisionSet *set;
    FurretTriangle *triangle;
    FurretTriangle *result;
    Vec3f *p0;
    Vec3f *p1;
    Vec3f *p2;
    f32 c0 = 0.70710677f;
    f32 c1 = -0.70710677f;
    f32 a;
    f32 b;

    result = NULL;
    index = 0;
    a = slot->model.unk_024.z * c1 + slot->model.unk_024.x * c0;
    b = slot->model.unk_024.z * c0 + -(slot->model.unk_024.x) * c1;
    if (a > 0.0f) {
        index = 1;
    }
    if (b > 0.0f) {
        index += 2;
    }
    set = &D_8620DF60[index];
    triangle = set->triangles;
    for (i = 0; i < set->count; i++) {
        p0 = &set->points[triangle->indices[0]];
        p1 = &set->points[triangle->indices[1]];
        p2 = &set->points[triangle->indices[2]];
        if (Geometry_IsPointInTriangleXZ(slot->model.unk_024.x, slot->model.unk_024.z, p0->x, p0->z, p1->x, p1->z, p2->x,
                                         p2->z)) {
            result = triangle;
            break;
        }
        triangle++;
    }
    return result;
}
extern f32 Geometry_ComputePlaneParameter(f32 *, f32 *, f32 *);
extern s32 Geometry_IsPointInTriangleXZ(f32, f32, f32, f32, f32, f32, f32, f32);
s32 SceneCollision_TestBoundedPlaneHit(MinigameModelSlot *node, f32 *plane, f32 limit, f32 *first, f32 *second, f32 *third) {
    s32 result;
    f32 distance;
    Vec3f direction;
    f32 hit_x, hit_z;
    result = 0;
    direction.x = -plane[0];
    direction.y = -plane[1];
    direction.z = -plane[2];
    distance = Geometry_ComputePlaneParameter(plane, (f32 *)&node->model.unk_024, (f32 *)&direction);
    if (distance >= 0.0f && distance <= limit) {
        hit_x = node->model.unk_024.x + direction.x * distance;
        hit_z = node->model.unk_024.z + direction.z * distance;
        if (Geometry_IsPointInTriangleXZ(hit_x, hit_z, first[0], first[2], second[0], second[2], third[0], third[2])) result = 1;
    }
    return result;
}
extern void Audio_PlaySoundWithPan(u32, void *);
// PORT: D_8620E198 is declared in a header
void func_86200AD4(MinigameModelSlot *arg0, FurretBall *arg1, Vec3f *arg2, Vec3f *arg3, f32 arg4) {
    f32 temp_fv0;
    f32 temp_fv1;

    arg0->model.unk_024.x = arg0->model.unk_024.x + arg3->x * arg4;
    arg0->model.unk_024.y = arg0->model.unk_024.y + arg3->y * arg4;
    arg0->model.unk_024.z = arg0->model.unk_024.z + arg3->z * arg4;
    temp_fv0 = arg3->x;
    temp_fv1 = *(f32 *)FURRET_ADDR(0xC) * -2.0f * (temp_fv0 * arg0->unk_10.x + arg3->y * arg0->unk_10.y + arg3->z * arg0->unk_10.z);
    arg2->x = arg2->x + temp_fv0 * temp_fv1;
    arg2->y = arg2->y + arg3->y * temp_fv1;
    arg2->z = arg2->z + arg3->z * temp_fv1;
    if (*(f32 *)FURRET_ADDR(0x64) * 0.75f * 100.0f * arg1->scale * 0.04f < arg4 && arg1->unk_48 > 55.0f) {
        Audio_PlaySoundWithPan(0xBF03U, arg1->screen);
    }
}
extern s32 Geometry_TestSphereContact(f32 *, f32, f32 *, f32 *, f32 *);
extern s32 Geometry_TestSegmentContact(f32 *, f32, f32 *, f32 *, f32 *, f32 *);
void func_86200C30(Vec3f *points, MinigameModelSlot *objv, FurretTriangle *triv, s32 *count, f32 *arg4) {
    FurretBall *ball = objv->data;
    f32 *node = (f32 *)ball;
    f32 p[3];
    f32 q[3];
    f32 d[3];
    f32 *of = (f32 *)&objv->model.unk_024; // the slot's position
    f32 *tf = (f32 *)triv;
    f32 t;
    f32 x;
    f32 *v0;
    f32 *v1;
    f32 *v2;
    f32 hit[3];
    f32 dep;
    f32 z;
    f32 pt[3];
    f32 n[3];

#define KA (100.0f * ((*(f32 *)FURRET_ADDR(0x64)) * 0.75f) * node[0x34 / 4])
#define KC (node[0x34 / 4] * ((*(f32 *)FURRET_ADDR(0x64)) * 0.75f * 100.0f))

    d[0] = of[0] - node[0];
    d[1] = of[1] - node[1];
    d[2] = of[2] - node[2];
    if (d[0] == 0.0f * d[0] && d[1] == 0.0f * d[1] && d[2] == 0.0f * d[2]) {
        d[0] = -tf[0];
        d[1] = -tf[1];
        d[2] = -tf[2];
    } else {
        Vec3f_Normalize(d);
    }
    p[0] = node[0] - KA * d[0];
    p[1] = node[1] - KA * d[1];
    p[2] = node[2] - KA * d[2];
    q[0] = of[0] + d[0] * KA - p[0];
    q[1] = of[1] + d[1] * KA - p[1];
    q[2] = of[2] + d[2] * KA - p[2];
    t = Geometry_ComputePlaneParameter(tf, p, q);
    v0 = (f32 *)&points[triv->indices[0]];
    v1 = (f32 *)&points[triv->indices[1]];
    v2 = (f32 *)&points[triv->indices[2]];
    x = p[0] + q[0] * t;
    z = p[2] + q[2] * t;
    if ((0.0f < t && t < 1.0f && Geometry_IsPointInTriangleXZ(x, z, v0[0], v0[2], v1[0], v1[2], v2[0], v2[2]))
        || SceneCollision_TestBoundedPlaneHit(objv, tf, KC, v0, v1, v2)) {
        pt[0] = of[0] - KA * tf[0];
        pt[1] = of[1] - KA * tf[1];
        pt[2] = of[2] - KA * tf[2];
        n[0] = tf[0];
        n[1] = tf[1];
        n[2] = tf[2];
        t = Geometry_ComputePlaneParameter(tf, pt, n);
        func_86200AD4(objv, ball, (Vec3f *)arg4, (Vec3f *)n, t);
        *count += 1;
    } else if (Geometry_TestSegmentContact(of, KC, v0, v1, hit, &dep)) {
        func_86200AD4(objv, ball, (Vec3f *)arg4, (Vec3f *)hit, dep);
        *count += 1;
    } else if (Geometry_TestSegmentContact(of, KC, v1, v2, hit, &dep)) {
        func_86200AD4(objv, ball, (Vec3f *)arg4, (Vec3f *)hit, dep);
        *count += 1;
    } else if (Geometry_TestSegmentContact(of, KC, v2, v0, hit, &dep)) {
        func_86200AD4(objv, ball, (Vec3f *)arg4, (Vec3f *)hit, dep);
        *count += 1;
    } else if (Geometry_TestSphereContact(of, KC, v0, hit, &dep)) {
        func_86200AD4(objv, ball, (Vec3f *)arg4, (Vec3f *)hit, dep);
        *count += 1;
    } else if (Geometry_TestSphereContact(of, KC, v1, hit, &dep)) {
        func_86200AD4(objv, ball, (Vec3f *)arg4, (Vec3f *)hit, dep);
        *count += 1;
    } else if (Geometry_TestSphereContact(of, KC, v2, hit, &dep)) {
        func_86200AD4(objv, ball, (Vec3f *)arg4, (Vec3f *)hit, dep);
        *count += 1;
    }
}
#undef KA
#undef KC

void func_862012F8(void) {
}

void func_86201300(MinigameModelSlot *arg0, FurretCollisionSet *arg1) {
    s32 i;
    f32 v[3];
    s32 count;
    FurretTriangle *p;

    count = 0;
    v[2] = 0.0f;
    v[1] = 0.0f;
    v[0] = 0.0f;
    p = arg1->triangles;
    i = 0;
    if (arg1->count > 0) {
        do {
            func_86200C30(arg1->points, arg0, p, &count, v);
            i += 1;
            p++;
        } while (i < arg1->count);
    }
    if (count > 0) {
        arg0->unk_10.x += v[0] / (f32)count;
        arg0->unk_10.y += v[1] / (f32)count;
        arg0->unk_10.z += v[2] / (f32)count;
    }
}
extern f32 Geometry_ComputePlaneParameter();
void func_86201418(FurretTriangle *arg0, MinigameModelSlot *arg1, Vec3f *arg2) {
    Vec3f direction;
    u8 pad[0x80];
    f32 distance;

    direction.x = 0.0f;
    direction.z = 0.0f;
    direction.y = -1.0f;
    distance = Geometry_ComputePlaneParameter((f32 *)arg0, (f32 *)arg2, (f32 *)&direction);
    arg1->model.unk_024.x = arg2->x;
    arg1->model.unk_024.y = arg2->y + direction.y * distance;
    arg1->model.unk_024.z = arg2->z;
}
extern void *D_87F119D8;
extern void *D_87F119DC;
// PORT: func_87F026E8 is declared in port_types.h
void func_8620148C(void) {
    func_87F026E8(D_87F119D8, D_87F119DC);
}

extern Gfx *D_800D0510;
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_862014B8(s32 arg0, s32 arg1) {
    if (arg0 == 5) {
        gDPPipeSync(D_800D0510++);
        gSPSegment(D_800D0510++, 0xF,
                   Texture_GetData((u8 *)ResourceManager_GetTexture(0x133, 0)));
        gDPSetEnvColor(D_800D0510++, 0, 0, 0, 0x80);
        gSPDisplayList(D_800D0510++, D_86209350);
        GeoRender_ApplyMaterialState();
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: D_8620E198 is declared in a header
MinigameModelSlot *func_8620157C(FurretBall *ball) {
    MinigameModelSlot *result;
    f32 scale;
    result = func_87F025B8(&FURRET_HOST->pool1, func_8620148C);
    if (result != NULL) {
        ModelRenderer_ClearDisplayObject((u8 *)&result->model);
        Model_InitDisplayObject((u8 *)&result->model, 0, -1, FURRET_HOST->shadowGeo);
        scale = ball->scale * (*(f32 *)FURRET_ADDR(0x64) * 0.75f);
        result->model.unk_030.z = scale;
        result->model.unk_030.y = scale;
        result->model.unk_030.x = scale;
    }
    return result;
}
// PORT: D_8620E198 is declared in a header
void func_86201620(void) {
    FurretBall *temp_s1;
    FurretTriangle *temp_v0;
    MinigameModelSlot *temp_v0_2;
    MinigameModelSlot *var_s0;
    var_s0 = FURRET_HOST->ballPool.head;
    if (var_s0 != NULL) {
        do {
            temp_s1 = var_s0->data;
            temp_v0 = func_86200870(var_s0);
            if (temp_v0 != NULL) {
                temp_v0_2 = func_8620157C(temp_s1);
                if (temp_v0_2 != NULL) {
                    func_86201418(temp_v0, temp_v0_2, &var_s0->model.unk_024);
                }
            }
            var_s0 = var_s0->next;
        } while (var_s0 != NULL);
    }
}
// Shuffles order[0..3] (initially 0, 1, 2, 3) with up to ten random swaps, then clears unk73BB8.
void func_8620169C(void) {
    s32 i;
    s32 count;
    s32 first;
    s32 second;
    u8 value;

    for (i = 0; i < 4; i++) {
        ((unk_func_8620169C *)D_8620E198)->order[i] = i;
    }
    count = Math_NextLcg() % 11;
    for (i = 0; i < count; i++) {
        Math_NextLcg(); // Draw discarded.
        first = Math_NextLcg() & 3;
        second = Math_NextLcg() & 3;
        value = ((unk_func_8620169C *)D_8620E198)->order[first];
        ((unk_func_8620169C *)D_8620E198)->order[first] = ((unk_func_8620169C *)D_8620E198)->order[second];
        ((unk_func_8620169C *)D_8620E198)->order[second] = value;
    }
    ((unk_func_8620169C *)D_8620E198)->unk73BB8 = 0;
}

extern void * D_87F119DC;
s32 SceneMotion_IsCrossXZNonnegative(f32 start_x, f32 start_z, f32 end_x, f32 end_z) {
    OrientedSideDelta start;
    OrientedSideDelta end;
    MinigameModelSlot *origin;
    s32 result;
    origin = D_87F119DC;
    result = 0;
    start.x = start_x - origin->model.unk_024.x;
    start.z = start_z - origin->model.unk_024.z;
    end.x = end_x - origin->model.unk_024.x;
    end.z = end_z - origin->model.unk_024.z;
    if (start.x * end.z >= end.x * start.z) result = 1;
    return result;
}
/* mkdraft:func_862017F8 begin */
// PORT: D_8620E198 is declared in a header
extern void *D_87F119DC;
extern s32 SceneMotion_IsCrossXZNonnegative(f32, f32, f32, f32);

void func_862017F8(FurretBall *arg0) {
    s32 index;
    s32 i;
    u8 *entry;

    index = -1;
    entry = NULL;
    if (*(s32 *)((u8 *)D_8620E198 + 0x73BAC) > 0) {
        if ((((MinigameModelSlot *)D_87F119DC)->flags << 3) < 0) return;
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x <= 0.0f &&
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z < 0.0f &&
            SceneMotion_IsCrossXZNonnegative(0.0f, -1200.0f, -1200.0f, 0.0f)) {
            index = 0;
        }
        if (0.0f < ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x &&
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z <= 0.0f &&
            SceneMotion_IsCrossXZNonnegative(1200.0f, 0.0f, 0.0f, -1200.0f)) {
            index = 1;
        }
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x < 0.0f &&
            0.0f <= ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z &&
            SceneMotion_IsCrossXZNonnegative(-1200.0f, 0.0f, 0.0f, 1200.0f)) {
            index = 2;
        }
        if (0.0f <= ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x &&
            0.0f < ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z &&
            SceneMotion_IsCrossXZNonnegative(0.0f, 1200.0f, 1200.0f, 0.0f)) {
            index = 3;
        }
        if (index != -1) {
            for (i = 0; i != 4; i++) {
                if (index == *(u8 *)((u8 *)D_8620E198 + i * 0x18 + 0x73BD2)) {
                    entry = (u8 *)D_8620E198 + i * 0x18 + 0x73BC0;
                    Audio_PlayObjectSound(0xBF02, (u8)i);
                }
            }
            ((MinigameModelSlot *)D_87F119DC)->flags |= 0x10000000;
            *(s32 *)entry += arg0->size;
        }
    }
}
/* mkdraft:func_862017F8 end */

extern void *D_87F119D8;
// PORT: func_87F026E8 is declared in port_types.h
#define G ((u8 *)D_8620E198)
void func_86201A58(void) {
    f32 len;
    f32 f;
    f32 k[3];
    f32 scale;
    MinigameModelSlot *slot;
    FurretBall *st;
    f32 a, b;

    slot = D_87F119DC;
    st = slot->data;
    a = len; b = len; // FAKE
    if (&k) {} // FAKE
    scale = st->scale * (*(f32 *)(G + 0x64) * 0.75f);
    slot->model.unk_030.z = scale;
    slot->model.unk_030.y = scale;
    slot->model.unk_030.x = scale;
    f = st->force.x;
    slot->unk_10.x += st->velDelta.x + f;
    slot->unk_10.y += st->velDelta.y + st->force.y;
    slot->unk_10.z += st->velDelta.z + st->force.z;
    slot->unk_10.x *= *(f32 *)(G + 0x30);
    slot->unk_10.y *= *(f32 *)(G + 0x30);
    slot->unk_10.z *= *(f32 *)(G + 0x30);
    len = sqrtf(slot->unk_10.z * slot->unk_10.z + (slot->unk_10.y * slot->unk_10.y + slot->unk_10.x * slot->unk_10.x));
    if (a != b) {} // FAKE
    switch (st->size) {
        case 1:
            f = 1.0f;
            break;
        case 2:
            f = 0.95f;
            break;
        case 3:
            f = 0.9f;
            break;
        case 5:
            f = 0.8f;
            break;
        default:
            f = 0;
            break;
    }
    if (slot->unk_10.y) {} if (slot->unk_10.z) {} // FAKE
    if (*(f32 *)(G + 0x24) < len) {
        scale = *(f32 *)(G + 0x24) / len * f;
        slot->unk_10.x *= scale;
        slot->unk_10.y *= scale;
        slot->unk_10.z *= scale;
    }
    st->unk_00.x = slot->model.unk_024.x;
    st->unk_00.y = slot->model.unk_024.y;
    st->unk_00.z = slot->model.unk_024.z;
    slot->model.unk_024.x += st->posDelta.x;
    slot->model.unk_024.y += st->posDelta.y;
    slot->model.unk_024.z += st->posDelta.z;
    slot->model.unk_024.x += slot->unk_10.x;
    slot->model.unk_024.y += slot->unk_10.y;
    slot->model.unk_024.z += slot->unk_10.z;
    func_87C03B60(G + 0x73CC4, &slot->model.unk_024, st->screen);
    st->velDelta.z = 0.0f;
    st->velDelta.x = 0.0f;
    st->velDelta.y = *(f32 *)(G + 0);
    st->posDelta.x = 0.0f;
    st->posDelta.y = 0.0f;
    st->posDelta.z = 0.0f;
    st->force.x = 0.0f;
    st->force.y = 0.0f;
    st->force.z = 0.0f;
    func_862017F8(st);
    if (slot->model.unk_024.y < -200.0f) {
        func_87F026E8(D_87F119D8, slot);
    }
    if (*(s32 *)(G + 0x73BAC) == 0 && !(slot->flags & 0x10000000)) {
        if (slot->model.materialAlpha >= 9) {
            slot->model.materialAlpha -= 8;
        } else {
            func_87F026E8(D_87F119D8, slot);
        }
    }
}
#undef G

extern Gfx *D_800D0510;
void func_86201DE4(s32 arg0, s32 arg1) {
    if (arg0 == 5) {
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        gSPDisplayList(D_800D0510++, D_86209270);
        GeoRender_ApplyMaterialState();
    }
}

/* mkdraft:func_86201E70 begin */
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: D_8620E198 is declared in a header

void func_86201E70(s32 arg0) {
    MinigameModelSlot *data;
    void *value;
    FurretBall *child;

    if (FURRET_HOST->ballPool.used < *(s32 *)FURRET_ADDR(0x48)) {
        data = func_87F025B8(&FURRET_HOST->ballPool, func_86201A58);
        if (data != NULL) {
            child = data->data;
            data->model.unk_000.unk_14 = (intptr_t)data; // PORT: intptr_t (a long is 32 bits on Windows) // the model's callback data is its slot
            switch (arg0) {
            case 1:
                value = FURRET_HOST->ballModels[0];
                child->scale = 1.0f;
                break;
            case 2:
                value = FURRET_HOST->ballModels[1];
                child->scale = 1.5f;
                break;
            case 3:
                value = FURRET_HOST->ballModels[2];
                child->scale = 2.0f;
                break;
            case 5:
                value = FURRET_HOST->ballModels[3];
                child->scale = 2.5f;
                break;
            default:
                value = FURRET_HOST->ballModels[0];
                child->scale = 1.0f;
                arg0 = 1;
                break;
            }
            switch (((unk_func_8620169C *)D_8620E198)->order[((unk_func_8620169C *)D_8620E198)->unk73BB8]) {
            case 0:
                data->model.unk_024.x = 950.0f;
                data->model.unk_024.z = 0.0f;
                data->model.unk_024.y = 700.0f;
                break;
            case 1:
                data->model.unk_024.x = -950.0f;
                data->model.unk_024.z = 0.0f;
                data->model.unk_024.y = 700.0f;
                break;
            case 2:
                data->model.unk_024.x = 0.0f;
                data->model.unk_024.y = 700.0f;
                data->model.unk_024.z = 950.0f;
                break;
            case 3:
                data->model.unk_024.x = 0.0f;
                data->model.unk_024.y = 700.0f;
                data->model.unk_024.z = -950.0f;
                break;
            }
            ((unk_func_8620169C *)D_8620E198)->unk73BB8++;
            if (((unk_func_8620169C *)D_8620E198)->unk73BB8 >= 4) {
                func_8620169C();
            }
            data->model.unk_030.x =
            data->model.unk_030.y =
            data->model.unk_030.z =
              child->scale * (*(f32 *)FURRET_ADDR(0x64) * 0.75f);
            child->unk_00 = data->model.unk_024;
            child->velDelta.x = 0.0f;
            child->velDelta.y = 0.0f;
            child->velDelta.z = 0.0f;
            child->posDelta.x = 0.0f;
            child->posDelta.y = 0.0f;
            child->posDelta.z = 0.0f;
            child->force.x = 0.0f;
            child->force.y = 0.0f;
            child->force.z = 0.0f;
            child->size = arg0;
            child->unk_48 = 0.0f;
            child->unk_3C = data->model.unk_024;
            ModelRenderer_ClearDisplayObject((u8 *)&data->model);
            Model_InitDisplayObject((u8 *)&data->model, 0, -1, value);
            data->model.unk_000.unk_02 |= 0x10;
        }
    }
}
/* mkdraft:func_86201E70 end */

void func_8620218C(MinigameModelSlot *arg0, MinigameModelSlot *arg1) {
    f32 pad;
    f32 dist;
    f32 r;
    FurretBall *a;
    FurretBall *b;
    Vec3f n;
    Vec3f p;
    f32 dx, dy, dz;
    f32 k;
    f32 s;

    dx = arg1->model.unk_024.x - arg0->model.unk_024.x;
    dy = arg1->model.unk_024.y - arg0->model.unk_024.y;
    dz = arg1->model.unk_024.z - arg0->model.unk_024.z;
    s = *(f32 *)FURRET_ADDR(0x64) * 0.75f * 100.0f;
    a = arg0->data;
    b = arg1->data;
    r = *(f32 *)FURRET_ADDR(0x64) * 0.75f * 100.0f * a->scale + s * b->scale;
    if ((dx > 0.0f ? dx : -dx) < r) {
        if ((dy > 0.0f ? dy : -dy) < r) {
            if ((dz > 0.0f ? dz : -dz) < r) {
                dist = sqrtf(dx * dx + dy * dy + dz * dz);
                if (dist < r) {
                    p.x = arg1->unk_10.x - arg0->unk_10.x;
                    p.y = arg1->unk_10.y - arg0->unk_10.y;
                    p.z = arg1->unk_10.z - arg0->unk_10.z;
                    if (dist == 0.0f) {
                        n.x = 2.0f * (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) - 1.0f;
                        n.y = 2.0f * (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) - 1.0f;
                        n.z = 2.0f * (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) - 1.0f;
                        if (n.x == 0.0f && n.y == 0.0f && n.z == 0.0f) {
                            n.x = 1.0f;
                        }
                    } else {
                        n.x = dx;
                        n.y = dy;
                        n.z = dz;
                    }
                    Vec3f_Normalize((f32 *)&n);
                    k = (p.x * n.x + p.y * n.y + p.z * n.z) * 0.1f;
                    a->velDelta.x += n.x * k;
                    a->velDelta.y += n.y * k;
                    a->velDelta.z += n.z * k;
                    b->velDelta.x -= n.x * k;
                    b->velDelta.y -= n.y * k;
                    b->velDelta.z -= n.z * k;
                    k = (r - dist) * 0.5f;
                    a->posDelta.x -= n.x * k;
                    a->posDelta.y -= n.y * k;
                    a->posDelta.z -= n.z * k;
                    b->posDelta.x += n.x * k;
                    b->posDelta.y += n.y * k;
                    b->posDelta.z += n.z * k;
                }
            }
        }
    }
}
// PORT: D_8620E198 is declared in a header
void func_86202574(void) {
    MinigameModelSlot *outer;
    MinigameModelSlot *inner;
    outer = FURRET_HOST->ballPool.head;
    while (outer != NULL) {
        inner = outer->next;
        while (inner != NULL) {
            if (outer != inner) {
                func_8620218C(outer, inner);
            }
            inner = inner->next;
        }
        outer = outer->next;
    }
}
// For each node in the list at FURRET_HOST->ballPool.head, picks one of the four 12-byte D_8620DF60
// entries from the signs of the node's floats at +0x48 and +0x50 rotated by 45 degrees
// (a quadrant test on what are likely the x and z coordinates).
void func_862025E0(void) {
    MinigameModelSlot *node = FURRET_HOST->ballPool.head;
    u32 index;
    f32 a;
    f32 b;

    if (node != NULL) {
        do {
            index = 0;
            a = node->model.unk_024.z * -0.70710677f + node->model.unk_024.x * 0.70710677f;
            b = node->model.unk_024.z * 0.70710677f + -node->model.unk_024.x * -0.70710677f;
            if (a > 0.0f) {
                index++;
            }
            if (b > 0.0f) {
                index += 2;
            }
            func_86201300(node, &D_8620DF60[index]);
            node = node->next;
        } while (node != NULL);
    }
}
// PORT: D_8620E198 is declared in a header

// Fills word +0xC of records that func_862028F0 marks with 0x20000000. That function
// stores 0x10000000 in the first word of a record when the record's bit is set in the byte
// at +0x2182 of the object at FURRET_HOST->session, and 0x20000000 otherwise; this function
// counts the four 24-byte records at D_8620E198 + 0x73BBC that carry 0x20000000, selects a
// 16-byte table from D_862090A8..D_862090B4 by the byte at +0x2181 of the same object,
// shuffles the table with 256 exchanges indexed by Math_NextLcg() % count, and then writes
// table[count++] to word +0xC of each counted record in slot order.
//!bug: the switch has no default. A selector outside 0..3 leaves src uninitialized, so the
// 16-byte copy below reads whatever that frame slot holds.

void func_862026C8(void) {
    s32 i;
    s32 count;
    u32 table[4];
    void * src;
    u8 *p;
    s32 a;
    s32 b;
    u32 t;
    u32 u;
    p = (u8 *)D_8620E198 + 0x73BBC;
    count = 0;
    i = 0;
    do {
        i++;
        if (*(u32 *)p & 0x20000000) {
            count++;
        }
        p += 24;
    } while (i < 4);

    switch (*(s8 *)(FURRET_HOST->session + 0x2181)) {
    case 0:
        src = D_862090A8;
        break;
    case 1:
        src = D_862090AC;
        break;
    case 2:
        src = D_862090B0;
        break;
    case 3:
        src = D_862090B4;
        break;
    }

    for (i = 0; i < 4; i++) {
        table[i] = Port_ReadBE32((u8 *)src + i * 4); // PORT: ROM table, big-endian words
    }

    if (count > 0) {
        for (i = 0; i != 0x100; i++) {
            a = Math_NextLcg() % count;
            b = Math_NextLcg() % count;
            t = table[a];
            table[a] = table[b];
            table[b] = t;
        }
    }

    p = (u8 *)D_8620E198 + 0x73BBC;
    count = 0;
    for (i = 0; i < 4; i++) {
        if (*(u32 *)p & 0x20000000) {
            *(u32 *)(p + 0xC) = table[count++];
        }
        p += 24;
    }
}

/* mkdraft:func_862028F0 begin */
// PORT: D_86208F28 is declared in a header

// Initializes the four 24-byte slots at D_8620E198 + 0x73BBC. The word at slot +0x0 is
// 0x10000000 when the slot's bit is set in the byte at +0x2182 of the object whose pointer
// sits at FURRET_HOST->session, and 0x20000000 otherwise; func_862026C8 counts the slots that
// carry the 0x20000000 bit. The signed halfword at slot +0x10 is copied from
// D_86208F28 + 0x3C, and the byte at slot +0x16 starts as the slot's own index; the first
// and last of those bytes are then exchanged, and when the byte at +0x60 is nonzero they
// are exchanged up to 40 more times in pairs picked by Math_NextLcg.

void func_862028F0(void) {
    s32 slot;
    s32 swap_count;
    s32 first_slot;
    s32 second_slot;
    u8 *first_record;
    u8 *second_record;
    u8 swap_value;

    for (slot = 0; slot < 4; slot++) {
        *((s32 *)(((u8 *)D_8620E198) + (slot * 24) + 0x73BBC)) = (((*(u8 *)((u8 *)(FURRET_HOST->session) + 0x2182))) & (1 << slot)) != 0 ? 0x10000000 : 0x20000000;
        *((s32 *)(((u8 *)D_8620E198) + (slot * 24) + 0x73BC0)) = 0;
        *((s32 *)(((u8 *)D_8620E198) + (slot * 24) + 0x73BC4)) = 0;
        *((s16 *)(((u8 *)D_8620E198) + (slot * 24) + 0x73BCC)) = (*((s16 *)(((u8 *)&D_86208F28) + 0x3C)));
        *((u8 *)(((u8 *)D_8620E198) + (slot * 24) + 0x73BCF)) = 0;
        *((s16 *)(((u8 *)D_8620E198) + (slot * 24) + 0x73BD0)) = 0;
        *((u8 *)(((u8 *)D_8620E198) + (slot * 24) + 0x73BD2)) = slot;
    }
    func_862026C8();
    *((u8 *)(((u8 *)D_8620E198) + 0x73BD2)) = 3;
    *((u8 *)(((u8 *)D_8620E198) + 0x73C1A)) = 0;
    if ((*((u8 *)(((u8 *)D_8620E198) + 0x60))) != 0) {
        swap_count = Math_NextLcg() % 41;
        for (slot = 0; slot < swap_count; slot++) {
            Math_NextLcg();
            first_slot = Math_NextLcg() & 3;
            second_slot = Math_NextLcg() & 3;
            first_record = ((u8 *)D_8620E198) + (first_slot * 24) + 0x73BBC;
            second_record = ((u8 *)D_8620E198) + (second_slot * 24) + 0x73BBC;
            swap_value = first_record[0x16];
            first_record[0x16] = second_record[0x16];
            second_record[0x16] = swap_value;
        }
    }
}
/* mkdraft:func_862028F0 end */

// PORT: func_87F026E8 is declared in port_types.h
extern void func_87F0C094(void *, f32, f32, f32, f32, s16, s16);
// PORT: D_8620E198 is declared in a header
// The 0x73BAC field is accessed through this padded struct rather than a raw
// (u8 *)D_8620E198 + 0x73BAC sum: that keeps the 0x70000 part of the offset in
// $at for each store instead of $s0 kept live across the calls (diff 215 without it).

// Feeds the stage geometry lists into the renderer (0x80 models from +0x188,
// 0x400 from +0xED9C, both stride 0x18C), then sets the scene's per-frame
// timing (refresh rate based) and the camera pivot. 2708.0f is the named
// rodata float D_8620E088; it must stay a literal here - a const global lands
// in .data and an extern has no definition left once this .s is dropped.

void func_86202AC4(void) {
    s32 i;

    Math_SeedLcg(Port_XcheckOsGetCount(5, "func_86202AC4", (u32)osGetTime())); // PORT: mini-game cross-check (xcheck.c)
    for (i = 0; i < 0x80; i++) {
        func_87F026E8(&FURRET_HOST->ballPool, &FURRET_HOST->ballSlots[i]);
    }
    for (i = 0; i < 0x400; i++) {
        func_87F026E8(&FURRET_HOST->pool1, &FURRET_HOST->pool1Slots[i]);
    }
    func_86206304();
    func_8620736C();
    SceneModels_CreatePairs();
    *(s32 *)((u8 *)D_8620E198 + 0x48) = 1;
    *(s32 *)((u8 *)D_8620E198 + 0x73BB0) = 0;
    func_8620169C();
    ((unk_func_86202AC4 *)D_8620E198)->unk73BAC = (Display_GetRefreshRate() >> 1) * 60;
    func_862028F0();
    func_87F0C094((u8 *)D_8620E198 + 0x70, 56.0f, 47.0f, 56.0f, 2708.0f, -0x23E1, 0x2000);
}

// PORT: D_8620E198 is declared in a header
// Initializes the scene parameters at the start of D_8620E198: clears bit 0x80 of the byte at
// 0xE4, then stores constants. Values divided by Display_GetRefreshRate (refresh rate, 50 PAL / 60
// NTSC; //@src/dp_intro.c) are per-second amounts converted to per-frame. The float at 0x30
// is 0.97 at 60 Hz and 0.963 otherwise.
// FAKE: the float fields set to zero are assigned integer 0; with 0.0f IDO keeps the zero in
// a saved float register and adds a stack frame; diff score 1562 without it.
void func_86202C14(void) {
    *(u8 *)((u8 *)D_8620E198 + 0xE4) &= ~0x80;
    *(f32 *)((u8 *)D_8620E198 + 0x0) = -120.0f / Display_GetRefreshRate();
    *(f32 *)((u8 *)D_8620E198 + 0x8) = 0.0f / Display_GetRefreshRate();
    *(f32 *)((u8 *)D_8620E198 + 0x4) = -6000.0f / Display_GetRefreshRate();
    *(f32 *)((u8 *)D_8620E198 + 0xC) = 0.6f;
    *(f32 *)((u8 *)D_8620E198 + 0x14) = 1.0f;
    *(f32 *)((u8 *)D_8620E198 + 0x10) = 0;
    *(f32 *)((u8 *)D_8620E198 + 0x18) = 660.0f / Display_GetRefreshRate();
    *(f32 *)((u8 *)D_8620E198 + 0x20) = 9999.99f;
    *(f32 *)((u8 *)D_8620E198 + 0x1C) = 0;
    *(s32 *)((u8 *)D_8620E198 + 0x48) = 1;
    *(s32 *)((u8 *)D_8620E198 + 0x50) = 128;
    *(s32 *)((u8 *)D_8620E198 + 0x4C) = 0;
    if (Display_GetRefreshRate() == 60) {
        *(f32 *)((u8 *)D_8620E198 + 0x30) = 0.97f;
    } else {
        *(f32 *)((u8 *)D_8620E198 + 0x30) = 0.963f;
    }
    *(f32 *)((u8 *)D_8620E198 + 0x38) = 1.0f;
    *(f32 *)((u8 *)D_8620E198 + 0x34) = 0;
    *(s32 *)((u8 *)D_8620E198 + 0x3C) = 3;
    *(s32 *)((u8 *)D_8620E198 + 0x44) = 10;
    *(s32 *)((u8 *)D_8620E198 + 0x40) = 1;
    *(f32 *)((u8 *)D_8620E198 + 0x24) = 2700.0f / Display_GetRefreshRate();
    *(f32 *)((u8 *)D_8620E198 + 0x2C) = 1000.0f;
    *(f32 *)((u8 *)D_8620E198 + 0x28) = 0;
    *(s32 *)((u8 *)D_8620E198 + 0x54) = 2;
    *(s32 *)((u8 *)D_8620E198 + 0x58) = 0;
    *(s32 *)((u8 *)D_8620E198 + 0x5C) = 3;
    *(u8 *)((u8 *)D_8620E198 + 0x60) = 0;
    *(u8 *)((u8 *)D_8620E198 + 0x61) = 0;
    *(u8 *)((u8 *)D_8620E198 + 0x62) = 1;
    *(f32 *)((u8 *)D_8620E198 + 0x64) = 0.8f;
    *(f32 *)((u8 *)D_8620E198 + 0x68) = 0.1f;
    *(f32 *)((u8 *)D_8620E198 + 0x6C) = 10.0f;
    *(f32 *)((u8 *)D_8620E198 + 0xCC) = 1.5f;
    *(f32 *)((u8 *)D_8620E198 + 0xD0) = 0;
    *(f32 *)((u8 *)D_8620E198 + 0xD4) = 3.0f;
    *(f32 *)((u8 *)D_8620E198 + 0xD8) = 1.0f;
    *(f32 *)((u8 *)D_8620E198 + 0xDC) = 0.1f;
    *(f32 *)((u8 *)D_8620E198 + 0xE0) = 10.0f;
}

extern void func_87F0C650(void *);

extern void func_87F0C694(void *, s32);

extern void func_87F01870(void *);

extern void func_87F01F34(void *);

extern void func_87F00030(void);

extern void func_87F0455C(void);


// PORT: main_pool_get_available is declared in main_pool.h

// PORT: MainPool_AllocState is declared in main_pool.h

extern void *process_geo_layout(void *,void *);


// PORT: MainPool_AllocAligned is declared in main_pool.h

// PORT: MainPool_FinalizeAllocation is declared in main_pool.h


extern void GeoNode_CreateContainer(void *,void *); // PORT: void * where the definition takes a pointer

extern void func_87F024CC(void);


// PORT: func_87F0252C is declared in port_types.h



extern s32 func_87F04314(s16 bank, s8 labelColumn, s8 labelRow, const char *label, s8 column, s8 row, s8 kind, s8 width,
                  s8 decimals, void *value, void *min, void *max);


extern void func_87F00688(void);

void func_86202E94(void) {
s32 i;
void *pool;
func_87F0C650(((u8 *)D_8620E198)+288);
if ((FURRET_HOST->session)[0x2180]==4) {
func_87F0C694(((u8 *)D_8620E198)+288,20);
}
func_87F01870(FURRET_HOST->session);
func_87F01F34(FURRET_HOST->session);
func_87F00030();
func_87F0455C();
func_86202C14();
ModelLibrary_Load(155);
ModelLibrary_Load(153);
func_87F0C094(((u8 *)D_8620E198)+112,56.0f,47.0f,56.0f,2708.0f,-9185,8192);
pool=MainPool_AllocState(main_pool_get_available(),0);
FURRET_HOST->stageGeo=process_geo_layout(pool,D_86208038);
FURRET_HOST->ballModels[0]=ModelLibrary_BuildModel(pool,153,0);
FURRET_HOST->ballModels[1]=ModelLibrary_BuildModel(pool,153,1);
FURRET_HOST->ballModels[2]=ModelLibrary_BuildModel(pool,153,2);
FURRET_HOST->ballModels[3]=ModelLibrary_BuildModel(pool,153,3);
FURRET_HOST->shadowGeo=process_geo_layout(pool,D_862093B8);
FURRET_HOST->models155[0]=ModelLibrary_BuildModel(pool,155,0);
FURRET_HOST->models155[1]=ModelLibrary_BuildModel(pool,155,1);
FURRET_HOST->models155[2]=ModelLibrary_BuildModel(pool,155,2);
for(i=0;i<4;i++) FURRET_HOST->triangleVertices[i]=MainPool_AllocAligned(pool,D_8620DF60[i].count*48,8);
MainPool_FinalizeAllocation(pool);
ModelRenderer_InitDisplayRoots();
GeoNode_CreateContainer(0,D_8620E180);
GeoNode_CreateContainer(0,D_8620E168);
GeoNode_CreateContainer(0,D_8620E150);
func_87F024CC();
func_87F02CB0(&FURRET_HOST->twinkles,128);
func_87F0252C(D_8620E180,&FURRET_HOST->ballPool,FURRET_HOST->ballSlots,128);
func_87F0252C(D_8620E168,&FURRET_HOST->pool1,FURRET_HOST->pool1Slots,1024);
for(i=0;i<128;++i) {
FURRET_HOST->ballSlots[i].data=FURRET_ADDR(0xC788+i*76);
}
func_87F0252C(D_8620E150,&FURRET_HOST->pool2,FURRET_HOST->pool2Slots,3);
func_86206508();
func_87F029B8(&FURRET_HOST->markers,(FURRET_HOST->session)[0x2182]);
func_87F0D48C(&FURRET_HOST->glow,FURRET_HOST->session,0);
func_862075BC();
func_862006C8();
func_862002A4();
SceneMotion_CreateThreeModels();
for(i=0;i!=4;i++) {
((unk_func_86202E94 *)D_8620E198)->unk_73CB8[i]=(((FURRET_HOST->session)[0x2182] & (1<<i)) ? 6 : 2)+i;
}
SceneAux_LoadResources();
func_86202AC4();
func_87F04314(0,0,0,"GRAVITY",12,0,10,1,3,(void *)(((u8 *)D_8620E198)+0),(void *)(((u8 *)D_8620E198)+4),(void *)(((u8 *)D_8620E198)+8));
func_87F04314(0,0,1,"SP DEC",12,1,10,1,5,(void *)(((u8 *)D_8620E198)+48),(void *)(((u8 *)D_8620E198)+52),(void *)(((u8 *)D_8620E198)+56));
func_87F04314(0,0,2,"F_BOUND",12,2,10,1,3,(void *)(((u8 *)D_8620E198)+12),(void *)(((u8 *)D_8620E198)+16),(void *)(((u8 *)D_8620E198)+20));
func_87F04314(0,0,3,"PHYSICS",12,3,6,1,3,(void *)(((u8 *)D_8620E198)+60),(void *)(((u8 *)D_8620E198)+64),(void *)(((u8 *)D_8620E198)+68));
func_87F04314(0,0,4,"SHOT_PW",12,4,10,4,5,(void *)(((u8 *)D_8620E198)+24),(void *)(((u8 *)D_8620E198)+28),(void *)(((u8 *)D_8620E198)+32));
func_87F04314(0,0,5,"SPD MX",12,5,10,3,3,(void *)(((u8 *)D_8620E198)+36),(void *)(((u8 *)D_8620E198)+40),(void *)(((u8 *)D_8620E198)+44));
func_87F04314(1,0,0,"EGGS",12,0,6,2,3,(void *)(((u8 *)D_8620E198)+72),(void *)(((u8 *)D_8620E198)+76),(void *)(((u8 *)D_8620E198)+80));
func_87F04314(1,0,1,"EGG SIZE",12,1,10,2,3,(void *)(((u8 *)D_8620E198)+100),(void *)(((u8 *)D_8620E198)+104),(void *)(((u8 *)D_8620E198)+108));
func_87F04314(1,16,0,"SO POS",28,0,10,2,3,(void *)(((u8 *)D_8620E198)+204),(void *)(((u8 *)D_8620E198)+208),(void *)(((u8 *)D_8620E198)+212));
func_87F04314(1,16,1,"SO SC",28,1,10,3,3,(void *)(((u8 *)D_8620E198)+216),(void *)(((u8 *)D_8620E198)+220),(void *)(((u8 *)D_8620E198)+224));
func_87F04314(2,0,0,"OPERATION",12,0,6,2,0,(void *)(((u8 *)D_8620E198)+84),(void *)(((u8 *)D_8620E198)+88),(void *)(((u8 *)D_8620E198)+92));
func_87F04314(2,0,1,"CAM LOK X",12,1,10,5,3,(void *)(((u8 *)D_8620E198)+124),&D_86208030,&D_86208034);
func_87F04314(2,0,2,"CAM LOK Y",12,2,10,5,3,(void *)(((u8 *)D_8620E198)+128),&D_86208030,&D_86208034);
func_87F04314(2,0,3,"CAM LOK Z",12,3,10,5,3,(void *)(((u8 *)D_8620E198)+132),&D_86208030,&D_86208034);
func_87F04314(2,0,4,"CAM DIST",12,4,10,5,3,(void *)(((u8 *)D_8620E198)+136),&D_86208030,&D_86208034);
func_87F04314(2,0,5,"CAM AG_X",14,5,4,5,0,(void *)(((u8 *)D_8620E198)+140),&D_87F0FB08,&D_87F0FB0C);
func_87F04314(2,0,6,"CAM AG_Y",14,6,4,5,0,(void *)(((u8 *)D_8620E198)+142),&D_87F0FB08,&D_87F0FB0C);
func_87F04314(2,0,7,"SHUFFLE  ",12,7,3,1,0,(void *)(((u8 *)D_8620E198)+96),(void *)(((u8 *)D_8620E198)+97),(void *)(((u8 *)D_8620E198)+98));
((unk_func_86202E94 *)D_8620E198)->unk_73CBC=0;
if ((FURRET_HOST->session)[0x2180]==4) {
func_8620736C();
func_86206304();
SceneModel_InitPlayers();
StageFade_StartFromOpaque(20);
*(s32 *)(((u8 *)D_8620E198)+232)=3;
func_87F00688();
}
}

// PORT: D_8620E198 is declared in a header

extern void Audio_FadeOutMusic(s32);

// Entry in the array at D+0x728BC; the flag word sits at +0xC and consecutive
// entries are 0x18C apart.

s32 func_8620392C(void) {
    s32 i;
    s32 highest;
    s32 count;
    u8 *record;

    // Four counter records at D+0x73BBC, 0x18 apart: flag word at +0x0, count at +0x4.
    highest = *(s32 *)((u8 *)D_8620E198 + 0x73BC0);
    record = (u8 *)D_8620E198 + 0x73BBC;
    for (i = 0; i < 4; i++, record += 0x18) {
        if (highest < *(s32 *)(record + 4)) {
            highest = *(s32 *)(record + 4);
        }
    }
    record = (u8 *)D_8620E198 + 0x73BBC;
    for (i = 0, count = 0; i < 4; i++, record += 0x18) {
        if (highest == *(s32 *)(record + 4)) {
            *(s32 *)record |= 0x40000000;
            count++;
        }
    }
    if (count == 4) {
        record = (u8 *)D_8620E198 + 0x73BBC;
        for (i = 0; i < 4; i++, record += 0x18) {
            *(s32 *)record &= ~0x40000000;
        }
    }
    Audio_FadeOutMusic(0x28);
    func_87F0C358((u8 *)D_8620E198 + 0x70, 0x3C, -282.8427124f, 0.0f, -282.8427124f,
                  1400.0f, -45.0f,
                  *(s16 *)((u8 *)D_8620E198 + 0x8E) * 0.005493247882f);
    // Set bit 0x10000000 in the flag word of the four player markers.
    for (i = 0; i < 4; i++) {
        FURRET_HOST->markers.slots[i].flags |= 0x10000000;
    }
    return 1;
}

// PORT: D_8620E198 is declared in a header
void func_86203B08(void) {
    MinigameModelSlot *p;
    f32 delta[3];
    f32 *origin;

    p = FURRET_HOST->ballPool.head;
    if (p != NULL) {
        do {
            origin = (f32 *)p->data; // the ball's previous position
            delta[0] = p->model.unk_024.x - origin[0];
            delta[1] = p->model.unk_024.y - origin[1];
            delta[2] = p->model.unk_024.z - origin[2];
            func_87D00354(&p->model.unk_060, delta);
            p->model.unk_060.xw = p->model.unk_024.x;
            p->model.unk_060.yw = p->model.unk_024.y;
            p->model.unk_060.zw = p->model.unk_024.z;
            p = p->next;
        } while (p != NULL);
    }
}
// PORT: D_8620E198 is declared in a header
void SceneMotion_CopyNodePositionsToModels(void) {
    MinigameModelSlot *node;
    FurretBall *ball;
    node = FURRET_HOST->ballPool.head;
    while (node != NULL) {
        ball = node->data;
        ball->unk_3C = node->model.unk_024;
        node = node->next;
    }
}
void func_86203BEC(void) {
    f32 temp_fa0;
    f32 temp_fa1;
    f32 temp_fv1;
    FurretBall *temp_v1;
    MinigameModelSlot *var_v0;

    var_v0 = FURRET_HOST->ballPool.head;
    if (var_v0 != NULL) {
        do {
            temp_v1 = var_v0->data;
            temp_fv1 = var_v0->model.unk_024.x - temp_v1->unk_3C.x;
            temp_fa0 = var_v0->model.unk_024.y - temp_v1->unk_3C.y;
            temp_fa1 = var_v0->model.unk_024.z - temp_v1->unk_3C.z;
            temp_v1->unk_48 = sqrtf((temp_fv1 * temp_fv1) + (temp_fa0 * temp_fa0) + (temp_fa1 * temp_fa1));
            var_v0 = var_v0->next;
        } while (var_v0 != NULL);
    }
}
// PORT: D_8620E198 is declared in a header
void SceneMotion_RunSubsteps(void) {
    s32 i;
    SceneMotion_CopyNodePositionsToModels();
    for (i = 0; i < *(s32 *)((u8 *)D_8620E198 + 60); i++) {
        func_87F0277C(&FURRET_HOST->playerPool);
        func_87F0277C(&FURRET_HOST->ballPool);
        func_87F0277C(&FURRET_HOST->pool1);
        func_87F0277C(&FURRET_HOST->pool2);
        if (*(s32 *)((u8 *)D_8620E198 + 474028) > 0) SceneMotion_ResolvePlayerContacts();
        func_86202574();
        func_862025E0();
        func_86203B08();
    }
    func_86203BEC();
}

extern f32 D_80087E50[];
extern f32 D_80088E50[];
// PORT: D_8620E198 is declared in a header
void func_86203D50(void) { if (*(s32 *)((u8 *)D_8620E198 + 0x90) == 0) { *(s16 *)((u8 *)D_8620E198 + 0x8E) += 0x2E; *(f32 *)((u8 *)D_8620E198 + 0x7C) = D_80087E50[(*(u16 *)((u8 *)D_8620E198 + 0x8E)) >> 4] * -400.0f; *(f32 *)((u8 *)D_8620E198 + 0x84) = D_80088E50[(*(u16 *)((u8 *)D_8620E198 + 0x8E)) >> 4] * -400.0f; func_87F0C000((f32 *)((u8 *)D_8620E198 + 0x70)); } }

// PORT: D_8620E198 is declared in a header
void SceneFlags_MarkWhenCountsMatch(void) {
    s32 offset;
    s32 first_count, second_count;
    u32 flags;
    second_count = 0;
    first_count = 0;
    for (offset = 0; offset < 4; offset++) {
        flags = *(u32 *)((u8 *)D_8620E198 + 474044 + offset * 24);
        if (flags & 0x40000000) first_count++;
        if (flags & 0x1000000) second_count++;
    }
    if (first_count == second_count) {
        for (offset = 0; offset < 4; offset++) {
            if (*(u32 *)((u8 *)D_8620E198 + 474044 + offset * 24) & 0x40000000) *(u32 *)((u8 *)D_8620E198 + 474044 + offset * 24) |= 0x80000000;
        }
    }
}

// PORT: D_8620E198 is declared in a header
void func_86203ED8(void) {
    if (Fragment64_UpdateBounceAndConfirm(&FURRET_HOST->panel) != 0) {
        if (*(u8 *)((u8 *)FURRET_HOST->session + 0x2180) == 1) {
            func_86200020(2);
        } else {
            *(s32 *)((u8 *)D_8620E198 + 0xE8) = 6;
        }
    }
    SceneFlags_MarkWhenCountsMatch();
    SceneMotion_RunSubsteps();
}

extern Gfx * D_800D0510;
void func_86203F50(s32 n, s32 x, s32 y, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2) {
    gDPSetPrimColor(D_800D0510++, 0, 0, r1, g1, b1, 0xFF);
    gDPSetEnvColor(D_800D0510++, r2, g2, b2, 0xFF);
    if (n < 10) {
        func_87F06240(x + 0x24, y + 2, 0.57f, 0.57f, n % 10);
        return;
    }
    func_87F06240(x + 0x1C, y + 2, 0.57f, 0.57f, n / 10);
    func_87F06240(x + 0x29, y + 2, 0.57f, 0.57f, n % 10);
}

extern void GfxRect_DrawTextured(s32, s32, s16, s16, s32, s32, s32, s32, s32);
extern void func_87F061F0(void);
extern Gfx D_80094E38[];
extern Gfx D_80094F50[];
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx * D_800D0510;
// PORT: D_8620E198 is declared in a header
void func_862040AC(void) {
    s32 amount;
    u16 *p;
    f32 scale;
    f32 xa, ya;
    f32 bx, by;
    s32 second, first;
    Gfx *g;
    if (*(u8 *)((u8 *)FURRET_HOST->session + 0x2180) != 4) {
    gSPDisplayList(D_800D0510++, D_80094E38);
        p = (u16 *)ResourceManager_GetTexture(0x1B2, *((u8 *)D_8620E198 + 0x73CB8));
        Texture_LoadBlock(p);
        scale = 0.8f;
        xa = (f32)p[0] * scale;
        if (xa > 0.0f) { bx = 0.5f; } else { bx = -0.5f; }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) { by = 0.5f; } else { by = -0.5f; }

        GfxRect_DrawTextured(0x1C, 0x10, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);
        p = (u16 *)ResourceManager_GetTexture(0x1B2, *((u8 *)D_8620E198 + 0x73CB9));
        Texture_LoadBlock(p);

        xa = (f32)p[0] * scale;
        if (xa > 0.0f) { bx = 0.5f; } else { bx = -0.5f; }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) { by = 0.5f; } else { by = -0.5f; }

        GfxRect_DrawTextured(0x61, 0x10, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);
        p = (u16 *)ResourceManager_GetTexture(0x1B2, *((u8 *)D_8620E198 + 0x73CBA));
        Texture_LoadBlock(p);

        xa = (f32)p[0] * scale;
        if (xa > 0.0f) { bx = 0.5f; } else { bx = -0.5f; }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) { by = 0.5f; } else { by = -0.5f; }

        GfxRect_DrawTextured(0xA6, 0x10, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);
        p = (u16 *)ResourceManager_GetTexture(0x1B2, *((u8 *)D_8620E198 + 0x73CBB));
        Texture_LoadBlock(p);

        xa = (f32)p[0] * scale;
        if (xa > 0.0f) { bx = 0.5f; } else { bx = -0.5f; }
        ya = (f32)p[1] * scale;
        if (ya > 0.0f) { by = 0.5f; } else { by = -0.5f; }

        GfxRect_DrawTextured(0xEB, 0x10, (s16)(s32)(bx + xa), (s16)(s32)(by + ya), 0, 0, 0x500, 0x500, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
    func_87F0D600(&FURRET_HOST->glow, 0, 0x1C, 0x10, scale, scale);
    func_87F0D600(&FURRET_HOST->glow, 1, 0x61, 0x10, scale, scale);
    func_87F0D600(&FURRET_HOST->glow, 2, 0xA6, 0x10, scale, scale);
    func_87F0D600(&FURRET_HOST->glow, 3, 0xEB, 0x10, scale, scale);
    func_87F061F0();
    func_86203F50(*(s32 *)((u8 *)D_8620E198 + 0x73BC0), 0x1C, 0x10, 0x0, 0x0, 0x9B, 0xAA, 0xF5, 0xFF);
    func_86203F50(*(s32 *)((u8 *)D_8620E198 + 0x73BD8), 0x61, 0x10, 0x0, 0x64, 0x0, 0xC8, 0xFF, 0x9B);
    func_86203F50(*(s32 *)((u8 *)D_8620E198 + 0x73BF0), 0xA6, 0x10, 0x78, 0x0, 0x0, 0xFF, 0xA0, 0xBE);
    func_86203F50(*(s32 *)((u8 *)D_8620E198 + 0x73C08), 0xEB, 0x10, 0xD2, 0x5A, 0x0, 0xFF, 0xFF, 0x8C);
    first = Display_GetRefreshRate();
    second = Display_GetRefreshRate();
    amount = (*(s32 *)((u8 *)D_8620E198 + 0x73BAC) + (first >> 1) - 1) / (second >> 1);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0xC8, 0xFF, 0x73, 0xFF);
    gDPSetEnvColor(D_800D0510++, 0, 0x46, 0, 0xFF);
    if (amount < 10) {
        func_87F06240(0xF4, 0xC0, 0.82f, 0.82f, amount % 10);
        return;
    }
    func_87F06240(0xEB, 0xC0, 0.82f, 0.82f, amount / 10);
    func_87F06240(0xFD, 0xC0, 0.82f, 0.82f, amount % 10);
    }
}

extern void GfxImage_ClearDepthRectangle(Gfx **, s32, s32, s32, s32);
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void func_87F022F0(void);
extern void func_87F01D44(void);
// Per-frame draw, the same sequence as Fragment51_DrawSceneFrame: clear the color and
// depth buffers, render the scene root, then the overlays selected by the state at 0xE8
// and the flag word at 0x73CBC.
//@src/fragments/51/fragment51_275E40.c
void func_862048B0(void) {
    BgStage_DrawFrame();
    GfxImage_FillCurrent(&D_800D0510, 0xA579);
    GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 320, 240);
    if (func_87F00930() == 0) {
        GeoRender_AdvanceFrameCounter();
    }
    Geo_RenderRootNode(FURRET_HOST->stageGeo);
    if (!(*(s32 *)((u8 *)D_8620E198 + 0x73CBC) & 1)) {
        func_862040AC();
    }
    if (*(s32 *)((u8 *)D_8620E198 + 0xE8) == 5) {
        func_87F0A5BC(&FURRET_HOST->panel);
    }
    if (*(s32 *)((u8 *)D_8620E198 + 0x73CBC) & 1) {
        func_87F07FE8(&FURRET_HOST->instructions);
    }
    if (*(s32 *)((u8 *)D_8620E198 + 0x73CBC) & 2) {
        func_87F022F0();
    }
    if (func_87F00930() == 1) {
        func_87F01D44();
    }
    func_87F0C88C((u8 *)D_8620E198 + 0x120);
    BgStage_AdvanceFrame();
}

extern void Audio_FadeOutMusic(s32);
extern void Audio_PlayDefaultSound(s32);
void func_86204A00(void) {
    s32 temp_v0;
    func_8620739C();
    temp_v0 = func_87F08208(&FURRET_HOST->instructions);
    switch (temp_v0) {
    case 1:
        StageContext_SetClearColor(0xFFFF);
        StageFade_StartFromTransparent(0x14);
        *(s32 *)((u8 *)D_8620E198 + 0xE8) = 2;
        Audio_FadeOutMusic(0x28);
        Audio_PlayDefaultSound(0xCF0B);
        break;
    case 2:
        func_86200020(0);
        Audio_PlayCue(3);
        break;
    }
}

/* mkdraft:func_86204A9C begin */
// PORT: D_8620E198 is declared in a header
extern void func_86201E70(s32);
extern void func_862070B0(void);
extern void Audio_RequestTempoRamp(s32);
extern void Audio_PlayDefaultSound(s32);

void func_86204A9C(void) {
    s32 value;
    s32 amount;
    s32 first;

    ((unk_func_86204A9C *)D_8620E198)->unk73BB0 = ((unk_func_86204A9C *)D_8620E198)->unk73BB0 + 1;
    if (((unk_func_86204A9C *)D_8620E198)->unk73BB0 >= 11) {
        ((unk_func_86204A9C *)D_8620E198)->unk73BB0 = 0;
        if (FURRET_HOST->ballPool.used < *(s32 *)((u8 *)D_8620E198 + 0x48) &&
            ((unk_func_86204A9C *)D_8620E198)->unk73BAC > 0) {
            value = *(s32 *)((u8 *)D_8620E198 + 0x48) * (Math_NextLcg() % 34);
            if (value >= 81) {
                func_86201E70(5);
            } else if (value >= 61) {
                func_86201E70(3);
            } else if (value >= 41) {
                func_86201E70(2);
            } else {
                func_86201E70(1);
            }
        }
    }
    if (*(s32 *)((u8 *)D_8620E198 + 0x54) != 3) {
        first = Display_GetRefreshRate();
        if ((s32)(*(u32 *)((u8 *)D_8620E198 + 0x48) * ((Display_GetRefreshRate() >> 1) * 60 / 3)) < (first >> 1) * 60 - ((unk_func_86204A9C *)D_8620E198)->unk73BAC) {
            *(u32 *)((u8 *)D_8620E198 + 0x48) = *(u32 *)((u8 *)D_8620E198 + 0x48) + 1;
        }
    }
    func_862070B0();
    SceneMotion_RunSubsteps();
    if (((unk_func_86204A9C *)D_8620E198)->unk73BAC > 0) {
        func_86201620();
    }
    ((unk_func_86204A9C *)D_8620E198)->unk73BAC = ((unk_func_86204A9C *)D_8620E198)->unk73BAC - 1;
    if (((unk_func_86204A9C *)D_8620E198)->unk73BAC < 0) {
        ((unk_func_86204A9C *)D_8620E198)->unk73BAC = 0;
        if (func_8620392C() != 0) {
            if (*(u8 *)((u8 *)FURRET_HOST->session + 0x2180) == 4) {
                func_87F0C930((u8 *)D_8620E198 + 0x120);
            } else {
                *(s32 *)((u8 *)D_8620E198 + 0xE8) = 5;
                ((unk_func_86204A9C *)D_8620E198)->unk73BA8 = 0;
                Fragment64_StartPlayerPanel(&FURRET_HOST->panel,
                                            FURRET_HOST->session,
                                            3,
                                            *(s32 *)((u8 *)D_8620E198 + 0x73BBC) & 0x40000000,
                                            *(s32 *)((u8 *)D_8620E198 + 0x73BD4) & 0x40000000,
                                            *(s32 *)((u8 *)D_8620E198 + 0x73BEC) & 0x40000000,
                                            *(s32 *)((u8 *)D_8620E198 + 0x73C04) & 0x40000000);
            }
        }
    }
    if (((unk_func_86204A9C *)D_8620E198)->unk73BAC < (Display_GetRefreshRate() >> 1) * 30) {
        Audio_RequestTempoRamp(11);
    }
    first = Display_GetRefreshRate();
    amount = (((unk_func_86204A9C *)D_8620E198)->unk73BAC + (first >> 1) - 1) / (Display_GetRefreshRate() >> 1);
    if (((unk_func_86204A9C *)D_8620E198)->unk73BAC % (Display_GetRefreshRate() >> 1) == 0 && amount < 4) {
        if (amount == 0) {
            Audio_PlayDefaultSound(0xCF06);
        } else {
            Audio_PlayDefaultSound(0xCF00);
        }
    }
}
/* mkdraft:func_86204A9C end */

extern void SceneModel_InitPlayers();
void func_86204EB8(void) {
    if (StageContext_GetFadeMode() == 1) {
        func_8620736C();
        func_86206304();
        SceneModel_InitPlayers();
        StageFade_StartFromOpaque(0x14);
        (*(s32 *)((u8 *)(D_8620E198) + (0xE8))) = 3;
        func_87F00688();
    }
    func_8620739C();
}

extern s32 func_87F01A40(void);
extern u32 func_87F006AC(void);
extern void Audio_PlayDefaultSound(s32);
extern void Audio_PlayMusic(s32);
void func_86204F20(void) {
    s32 state;

    if (StageContext_GetFadeMode() == 0) {
        state = func_87F01A40();
    } else {
        state = 2;
    }
    switch (state) {
    case 0:
    case 2:
        if (func_87F006AC() == 1) {
            Audio_PlayDefaultSound(0x2F00);
        }
        if (func_87F006AC() == 2) {
            *(s32 *)((u8 *)D_8620E198 + 0xE8) = 4;
            Audio_PlayDefaultSound(0x2F01);
            Audio_PlayMusic(0x2F);
            return;
        }
        return;
    case 3:
        func_86200020(0);
        return;
    case 4:
        func_86200020(1);
        break;
    }
}

extern void func_87C037C0(void *, void *);
extern s32 func_87F02104(void);
void func_86204FEC(void) {
    func_87C037C0((u8 *)D_8620E198 + 0x73CC4, ((S1_GraphNode *)FURRET_HOST->stageGeo)->unk_0C);
    func_87F0C3EC((u8 *)D_8620E198 + 0x70);
    if (func_87F00930() == 0) {
        func_87F006BC();
    }
    switch (*(s32 *)((u8 *)D_8620E198 + 0xE8)) {
        case 0:
            *(s32 *)((u8 *)D_8620E198 + 0x73CBC) = 1;
            if (StageContext_GetFadeMode() == 0) {
                *(s32 *)((u8 *)D_8620E198 + 0xE8) = 1;
            }
            break;
        case 1:
            func_86204A00();
            break;
        case 2:
            func_86204EB8();
            break;
        case 3:
            *(s32 *)((u8 *)D_8620E198 + 0x73CBC) = 0;
            func_86204F20();
            break;
        case 4:
            switch (func_87F01A40()) {
                case 0:
                case 2:
                    func_86204A9C();
                    break;
                case 3:
                    func_86200020(0);
                    break;
                case 4:
                    func_86200020(1);
                    break;
            }
            break;
        case 5:
            func_86203ED8();
            func_86203D50();
            break;
        case 6:
            func_86203D50();
            *(s32 *)((u8 *)D_8620E198 + 0x73CBC) = 2;
            switch (func_87F02104()) {
                case 1:
                    StageContext_SetClearColor(0);
                    *(s32 *)((u8 *)D_8620E198 + 0xE8) = 7;
                    *(s32 *)((u8 *)D_8620E198 + 0xEC) = 0;
                    StageFade_StartFromTransparent(10);
                    break;
                case 2:
                    func_86200020(0);
                    break;
                case 3:
                    func_86200020(1);
                    break;
            }
            break;
        case 7:
            if (StageContext_GetFadeMode() == 1) {
                *(s32 *)((u8 *)D_8620E198 + 0xE8) = *(s32 *)((u8 *)D_8620E198 + 0xEC);
                if (*(s32 *)((u8 *)D_8620E198 + 0xE8) == 0) {
                    func_86202AC4();
                    StageFade_StartFromOpaque(10);
                }
            }
            break;
    }
    func_87F0D5B8(&FURRET_HOST->glow);
    if (func_87F0C6F4((u8 *)D_8620E198 + 0x120) != 0) {
        *(s32 *)((u8 *)D_8620E198 + 0x73CC0) = 3;
        *(s32 *)((u8 *)D_8620E198 + 0xE8) = 8;
    }
}

extern void func_862048B0();
extern void func_86204FEC();
void func_862052A0(void) {
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(0xA);
    do {
        Game_ReadInputs();
        func_86204FEC();
        func_862048B0();
    } while ((*(s32 *)((u8 *)(D_8620E198) + (0xE8))) != 8);
}

extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];
// PORT: D_800CE100 is declared in a header
s32 func_86205308(uintptr_t arg0, uintptr_t arg1) {
    u8 *var_v0;
    u8 *ptr;
    u8 *end;

    main_pool_push_state(0x4D59524D); // 'MYRM'
    D_8620E198 = &D_8620E1A0;
    FURRET_HOST->session = (u8 *)arg1;
    if (*(u8 *)((u8 *)FURRET_HOST->session + 0x2180) == 4) {
        Audio_HandleEngineCommand(4095);
    }
    Gfx_InitDisplayListBuffers(0x20000, 0);
    var_v0 = StageContext_Allocate(0, 0, 2, 1, 2, 1);
    ResourceManager_Init(295);
    func_87F09EBC(&FURRET_HOST->panel, FURRET_HOST->session);
    ResourceManager_LoadTextureFile(307);
    ResourceManager_LoadTextureFile(260);
    ResourceManager_LoadTextureFile(434);
    func_87F06EAC(154, &FURRET_HOST->instructions, FURRET_HOST->session);
    Font_Init(*(s32 *)((u8 *)D_8620E198 + 0x73C24) | 0x28, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    // FAKE: both assignments must share one source line; split over two lines diff score 30
    ptr = (u8 *)D_800CE060, end = (u8 *)&D_800CE060[4]; // PORT: host ControllerState stride, stop at the array end (D_800CE100 is not adjacent on the host)
    do {
        Cont_EnableStickAsDpad((ControllerState *)ptr);
        ptr += sizeof(ControllerState);
    } while (ptr != end);
    func_87F061D0();
    func_86202E94();
    StageContext_Activate(var_v0);
    func_862052A0();
    StageContext_Deactivate();
    Cont_ResetInputModes();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x4D59524D); // 'MYRM'
    func_87F0F480(FURRET_HOST->session);
    Audio_HandleEngineCommand(4094);
    return *(s32 *)((u8 *)D_8620E198 + 0x73CC0);
}
