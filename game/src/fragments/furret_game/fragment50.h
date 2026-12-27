#ifndef _FRAGMENT50_H_
#define _FRAGMENT50_H_

#include "global.h"
#include "geo.h"
#include "fragment64_shared.h"
#include "fragments/minigame_shared_library/fragment64.h"

/* PORT: one triangle of the stage's collision (0x14 bytes): its plane (func_862005B4 computes x, y, z, w, and
 * func_86200080 draws the normal as the vertex colour) and the three indices into the set's points. */
typedef struct FurretTriangle {
    f32 x, y, z, w;
    u8 indices[3];
    u8 unk_13;
} FurretTriangle;

/* PORT: the stage's collision is four sets (D_8620DF60, 0xC bytes each on the N64): a quadrant of the floor. */
typedef struct FurretCollisionSet {
    Vec3f *points;
    FurretTriangle *triangles;
    s32 count;
} FurretCollisionSet;
extern FurretCollisionSet D_8620DF60[4];

/* PORT: a ball's record, MinigameModelSlot.data of FurretState.ballSlots (0x4C bytes on the N64, offsets given;
 * func_86201E70 fills it). */
typedef struct FurretBall {
    /* 0x00 */ Vec3f unk_00;      // the spawn position
    /* 0x0C */ Vec3f velDelta;    // collision impulses added to the slot's velocity (func_8620218C, func_86200AD4)
    /* 0x18 */ Vec3f posDelta;    // pushes added to the slot's position (func_8620218C)
    /* 0x24 */ Vec3f force;       // added to the velocity too (func_8620573C, player contacts)
    /* 0x30 */ s32 size;          // 1, 2, 3 or 5 (func_86201E70's argument)
    /* 0x34 */ f32 scale;         // 1.0, 1.5, 2.0 or 2.5
    /* 0x38 */ s8 screen[2];      // the ball's projected position (func_87C03B60)
    /* 0x3A */ u8 unk_3A[2];
    /* 0x3C */ Vec3f unk_3C;      // the spawn position again
    /* 0x48 */ f32 unk_48;        // 0 at spawn; func_86200AD4 reads it as the ball's speed
} FurretBall;

typedef struct {
    /* 0x00000 */ u8 pad0[0x73BB4];
    /* 0x73BB4 */ u8 order[4];
    /* 0x73BB8 */ u8 unk73BB8;
} unk_func_8620169C;

typedef struct OrientedSideDelta { f32 z, x; } OrientedSideDelta;

typedef struct {
    u8 pad0[0xC];
    f32 vel[3];
    f32 pos[3];
    u8 pad24[0x10];
    f32 radius;
} Body8620218C;

typedef struct {
    u8 pad0[0x73BAC];
    s32 unk73BAC;
} unk_func_86202AC4;

typedef struct unk_func_86202E94 {
    u8 unk_00000[0x72254];
    void *unk_72254[4];
    u8 unk_72264[0x73CB8-0x72264];
    u8 unk_73CB8[4];
    s32 unk_73CBC;
} unk_func_86202E94;

typedef struct {
    u8 pad[0xC];
    s32 flags;
    u8 pad2[0x17C];
} Entry18C;

typedef union F86203B08AlignedDelta {
    f32 v[3];
    f64 alignment;
} F86203B08AlignedDelta;

typedef struct {
    /* 0x00000 */ u8 pad0[0x73BA8];
    /* 0x73BA8 */ s32 unk73BA8;
    /* 0x73BAC */ s32 unk73BAC;
    /* 0x73BB0 */ s32 unk73BB0;
} unk_func_86204A9C;

typedef struct ScenePlayerSelectionPrefix {
    s32 player_index;
    s32 choice;
    s32 pending_choice;
    f32 position[3];
} ScenePlayerSelectionPrefix;

typedef struct SceneDirectionChoice {
    f32 origin[3];
    f32 directions[4][3];
    s16 buttons;
} SceneDirectionChoice;

typedef void *SceneModelResources[4][2];

typedef u8 AuxTextureIds[4];

typedef s32 (*AuxGraphCallback)(s32, struct S1_GraphNode *);

/* Function prototypes */
void func_86200020(s32 arg0);
void func_86200020_padding(void);
void func_862002A4(void);
void func_86200344(s32 arg0, s32 arg1);
void SceneMotion_CreateThreeModels(void);
void func_862006C8(void);
s32 func_86200738(s32 arg0, S1_GraphNode *arg1);
s32 func_86200794(s32 a, SceneDirectionalLight *p);
s32 func_862007FC(s32 arg0, SceneDirectionalLight *arg1);
void func_862007FC_padding(void);
FurretTriangle *func_86200870(MinigameModelSlot *slot);
s32 SceneCollision_TestBoundedPlaneHit(MinigameModelSlot *node, f32 *plane, f32 limit, f32 *first, f32 *second, f32 *third);
void func_86200AD4(MinigameModelSlot *arg0, FurretBall *arg1, Vec3f *arg2, Vec3f *arg3, f32 arg4);
void func_862012F8(void);
void func_86201300(MinigameModelSlot *arg0, FurretCollisionSet *arg1);
void func_8620148C(void);
void func_862014B8(s32 arg0, s32 arg1);
void func_86201620(void);
void func_8620169C(void);
void func_862017F8(FurretBall *arg0);
void func_86201A58(void);
void func_86201DE4(s32 arg0, s32 arg1);
void func_8620218C(MinigameModelSlot *a0, MinigameModelSlot *a1);
void func_86202574(void);
void func_862025E0(void);
void func_862026C8(void);
void func_862028F0(void);
void func_86202AC4(void);
void func_86202C14(void);
void func_86202E94(void);
s32 func_8620392C(void);
void func_86203B08(void);
void SceneMotion_CopyNodePositionsToModels(void);
void func_86203BEC(void);
void SceneMotion_RunSubsteps(void);
void func_86203D50(void);
void SceneFlags_MarkWhenCountsMatch(void);
void func_86203ED8(void);
void func_86203F50(s32 n, s32 x, s32 y, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2);
void func_862040AC(void);
void func_86204A00(void);
void func_86204A9C(void);
void func_86204EB8(void);
void func_86204F20(void);
void func_862052A0(void);
s32 func_86205308(uintptr_t arg0, uintptr_t arg1);
void SceneModel_InitPlayerAttachment(MinigameModelSlot *source, s32 player_index);
void func_862055E8(void);
void func_86205724(s32 index);
void func_8620572C(s32 index, f32 *origin, f32 *direction);
void func_8620573C(f32 *arg0, f32 *arg1);
void SceneMotion_RemoveInwardVelocity(MinigameModelSlot *object, f32 *normal);
void SceneMotion_ResolvePlayerContacts(void);
void SceneModel_StartPlayerAction(s32 player_index);
void SceneModel_SelectPlayerDirection(s32 player_index, s32 choice_index);
void SceneModel_UpdateAnimationState(u8 *metadata);
void SceneModel_UpdateAlternateAnimation(u8 *metadata);
void SceneModel_UpdateAnimatedPosition(void);
void func_86206304(void);
void SceneModel_InitPlayers(void);
void func_86206508(void);
void func_86206790(f32 *arg0, f32 *arg1, s32 *arg2, s32 *arg3);
s32 SceneMotion_ComputeNearbyDirection(f32 *origin, f32 *direction, MinigameModelSlot *object, f32 *output);
s16 SceneInput_SelectScoredDirection(s32 index, s32 rank, f32 threshold);
s16 SceneInput_AdvanceSelectionPhase(s32 index, s32 entry_delay, s32 rank, f32 threshold, s32 release_delay);
s16 SceneInput_UpdateCpuSelection(s32 index);
struct ControllerState;
s16 func_86206EF8(struct ControllerState *arg0, void *arg1);
void SceneModels_SelectAlternateAnimation(void);
void func_8620736C(void);
void func_8620739C(void);
void SceneModels_CreatePairs(void);
void func_862075BC(void);
void SceneAux_UpdatePosition(s32 event, S1_unk_D_86002F58_004_000 *node);
void SceneAux_RenderModel(s32 event, void *node);
void SceneAux_CreateModels(void);
void SceneAux_LoadResources(void);
void Geometry_ComputeLineProjection(f32 *point, f32 *start, f32 *end, f32 *distance, f32 *parameter, Vec3f *closest);
f32 Geometry_ComputePlaneParameter(f32 *plane, f32 *point, f32 *direction);


void func_86200080(Vtx *arg0, FurretCollisionSet *arg1);
void func_862005B4(Vec3f *arg0, FurretTriangle *arg1, s32 arg2);
void func_86200C30(Vec3f *points, MinigameModelSlot *objv, FurretTriangle *triv, s32 *count, f32 *arg4);
void func_86201418(FurretTriangle *arg0, MinigameModelSlot *arg1, Vec3f *arg2);
MinigameModelSlot *func_8620157C(FurretBall *arg0);
s32 SceneMotion_IsCrossXZNonnegative(f32 start_x, f32 start_z, f32 end_x, f32 end_z);
void func_86201E70(s32 arg0);
void func_862048B0(void);
void func_86204FEC(void);
void func_862055F0(MinigameModelSlot *arg0, s32 arg1, s32 arg2);
s32 func_8620581C(s32 arg0, MinigameModelSlot *arg1, MinigameModelSlot *arg2);
void func_862070B0(void);
s32 Geometry_IsPointInTriangleXZ(f32 point_x, f32 point_z, f32 first_x, f32 first_z, f32 second_x, f32 second_z, f32 third_x, f32 third_z);

/* PORT: the state block of Furret's Frolic (D_8620E198 = D_8620E1A0, the bss of the fragment; 0x73D44 bytes on the
 * N64, read there at fixed offsets). The N64 part keeps its offsets for scalars (the parameters at 0x00-0xE4, the
 * players' records at 0x73BA8..0x73C1B, the camera block at 0x70, the fade timer at 0x120, the projection at
 * 0x73CC4, the balls' records at 0xC788: all free of pointers). Everything that holds a pointer, or is a pool of
 * MinigameModelSlot (0x18C bytes on the N64, bigger on the host), lives in FurretHost after it, typed. The N64 bytes
 * where those sat are not used. */
typedef struct FurretHost {
    u8 *session;                            // N64 0xF4: the mini-game session (the fragment's second argument)
    void *stageGeo;                         // N64 0xF0: process_geo_layout(D_86208038)
    MinigamePlayerGlow glow;                // N64 0xF8: the players' highlight (func_87F0D48C)
    void *ballModels[4];                    // N64 0x12C: ModelLibrary_BuildModel(pool, 153, 0..3), one per ball size
    void *shadowGeo;                        // N64 0x13C: process_geo_layout(D_862093B8)
    void *models155[3];                     // N64 0x140: ModelLibrary_BuildModel(pool, 155, 0..2)
    SceneModelResources playerResources;    // N64 0x14C: per player, two model resources
    void *messagePanel;                     // N64 0x16C: ModelLibrary_BuildFirstModel(handle, 0xB7)
    F2684State ballPool;                    // N64 0x174: the balls (func_87F0252C)
    MinigameModelSlot ballSlots[128];       // N64 0x188
    F2684State pool1;                       // N64 0xED88: one-frame models placed by func_8620157C
    MinigameModelSlot pool1Slots[0x400];    // N64 0xED9C
    F2684State pool2;                       // N64 0x71D9C: the three models of SceneMotion_CreateThreeModels
    MinigameModelSlot pool2Slots[3];        // N64 0x71DB0
    Vtx *triangleVertices[4];              // N64 0x72254: the vertex lists func_862002A4 fills
    F2684State playerPool;                  // N64 0x72264: the four players' models
    MinigameModelSlot playerSlots[4];       // N64 0x72278
    MinigamePlayerBadgePool markers;                // N64 0x728A8: the player markers (func_87F029B8)
    F2684State pool3;                       // N64 0x728C8: SceneModels_CreatePairs' models
    MinigameModelSlot pool3Slots[8];        // N64 0x728DC
    F2684State auxPool;                     // N64 0x7353C: SceneAux_CreateModels' models
    MinigameModelSlot auxSlots[4];          // N64 0x73550
    void *auxGeo;                           // N64 0x170: process_geo_layout(D_862091F0)
    Gfx *auxShadowDL;                       // N64 0x73A00: func_87F08DF8(...)
    MinigameTwinklePool twinkles;           // N64 0x73B88
    MinigameInstructions instructions;      // N64 0x73C1C
    Fragment64PanelState panel;             // N64 0x73C54
} FurretHost;

#define FURRET_N64_SIZE 0x73D48
typedef struct FurretState {
    u8 n64[FURRET_N64_SIZE];
    FurretHost host;
} FurretState;
extern FurretState D_8620E1A0;
extern FurretState *D_8620E198;
/* PORT: graph containers (GeoNode_CreateContainer), host-sized (were u8[] at N64 size, overrun by the host node). */
extern S1_GraphNode D_8620E150[1];
extern S1_GraphNode D_8620E168[1];
extern S1_GraphNode D_8620E180[1];
#define FURRET_HOST (&D_8620E198->host)
#define FURRET_ADDR(off) ((u8 *)D_8620E198 + (off)) // a field of the N64 part

/* Five 0x40-byte direction choices; the byte at +0x3C of the base is read in
   fragment50_266A60.c. */
extern SceneDirectionChoice D_86208F28[5];

#endif // _FRAGMENT50_H_
