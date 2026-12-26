#ifndef _FRAGMENT79_H_
#define _FRAGMENT79_H_

#include "global.h"
#include "geo.h"
#include "color_adjustment.h"
#include "geo_camera.h" // PORT: the geo camera / graph node types
#include "port_endian.h"
#include <string.h>

struct SceneLoadContext;

// The battle scene's Pokémon (sBattleActors[2], sSide0BattleActor = 1P's, sSide1BattleActor = 2P's; main_pool_alloc(0x7F8) each on
// the N64): Stadium 2's version of Stadium 1's ActivePokemon (Stadion battle_engine.h), whose names it takes for the
// shared parts. Stadium 2's battle state lives in the GB-style engine (sBattleActiveMons / sBattleTeams / sBattleActivePartyMons), so
// there is no ActivePokemonState, thumbnail or caption here. Offsets in comments are N64 ones
// (tools/n64_layout.py ActivePokemon game/src/fragments/battle_engine/fragment79.h).
typedef struct PokemonAfterimage {
    /* 0x000 */ S1_unk_D_86002F58_004_000 displayObject;
    /* 0x168 */ char unk168[0x1];
    /* 0x169 */ u8 minimized;
    /* 0x16A */ s16 unk_16A;
    /* 0x16C */ s16 unk_16C;
    /* 0x16E */ char unk16E[0x2];
} PokemonAfterimage; // N64 size = 0x170

struct ActivePokemon;
typedef void (*ActivePokemonCallback)(struct ActivePokemon *);
// sActorCallbackSetTable: 36 sets of the 7 per-frame steps an ActivePokemon runs (BattleAnim_SetActorCallbackSet copies one into callbacks)
typedef struct ActivePokemonCallbackSet {
    /* 0x00 */ ActivePokemonCallback steps[7];
} ActivePokemonCallbackSet; // N64 size = 0x1C

typedef struct ActivePokemon {
    /* 0x000 */ S1_unk_D_86002F58_004_000 displayObject;
    /* 0x168 */ char unk168[0x16C];
    /* 0x2D4 */ u8 *animationRecords;
    /* 0x2D8 */ PokemonAfterimage afterimages[2];
    /* 0x5B8 */ char unk5B8[0x4];
    /* 0x5BC */ Func80041FA0State unk_5BC;
    /* 0x5C0 */ struct SceneLoadContext *unk_5C0;
    /* 0x5C4 */ char unk5C4[0x4];
    /* 0x5C8 */ ActivePokemonCallback callbacks[7];
    /* 0x5E4 */ Vec3f unk_5E4;
    /* 0x5F0 */ Vec3f unk_5F0;
    /* 0x5FC */ s16 unk_5FC;
    /* 0x5FE */ s16 unk_5FE;
    /* 0x600 */ s16 unk_600;
    /* 0x602 */ s16 unk_602;
    /* 0x604 */ s16 unk_604;
    /* 0x606 */ s16 unk_606;
    /* 0x608 */ f32 launchSpeed;
    /* 0x60C */ f32 unk_60C;
    /* 0x610 */ f32 swayDamping;
    /* 0x614 */ char unk614[0x2];
    /* 0x616 */ s8 unk_616;
    /* 0x617 */ s8 unk_617;
    /* 0x618 */ u8 unk_618; // the move being shown
    /* 0x619 */ s8 unk_619;
    /* 0x61A */ u8 unk_61A;
    /* 0x61B */ u8 unk_61B;
    /* 0x61C */ u8 unk_61C;
    /* 0x61D */ u8 unk_61D;
    /* 0x61E */ char unk61E[0x1];
    /* 0x61F */ u8 unk_61F;
    /* 0x620 */ u8 unk_620;
    /* 0x621 */ char unk621[0x2];
    /* 0x623 */ s8 unk_623;
    /* 0x624 */ s8 unk_624;
    /* 0x625 */ char unk625[0x3];
    /* 0x628 */ s16 unk_628;
    /* 0x62A */ s16 unk_62A;
    /* 0x62C */ s16 unk_62C;
    /* 0x62E */ char unk62E[0x6];
    /* 0x634 */ f32 unk_634;
    /* 0x638 */ f32 unk_638;
    /* 0x63C */ f32 unk_63C;
    /* 0x640 */ f32 unk_640;
    /* 0x644 */ f32 unk_644;
    /* 0x648 */ f32 unk_648;
    /* 0x64C */ f32 unk_64C;
    /* 0x650 */ f32 unk_650;
    /* 0x654 */ f32 unk_654;
    /* 0x658 */ s16 unk_658;
    /* 0x65A */ char unk65A[0x2];
    /* 0x65C */ u16 unk_65C;
    /* 0x65E */ char unk65E[0x3];
    /* 0x661 */ u8 unk_661;
    /* 0x662 */ char unk662[0x2];
    /* 0x664 */ u8 *unk_664; // BattleAnim_SetActorMetricsDataPtr
    /* 0x668 */ u8 *unk_668; // BattleAnim_SetActorAuxDataPtr
    /* 0x66C */ u8 *unk_66C;
    /* 0x670 */ u8 *teamRoster;
    /* 0x674 */ u8 *unk_674;
    /* 0x678 */ u8 *unk_678; // BattleAnim_SetActorCameraDataPtr
    /* 0x67C */ u8 *unk_67C;
    /* 0x680 */ S1_unk_D_86002F58_004_000 pokeBall;
    /* 0x7E8 */ s16 unk_7E8;
    /* 0x7EA */ s16 unk_7EA;
    /* 0x7EC */ u16 unk_7EC;
    /* 0x7EE */ char unk7EE[0x6];
    /* 0x7F4 */ u16 unk_7F4;
    /* 0x7F6 */ s8 unk_7F6;
    /* 0x7F7 */ char unk7F7[0x1];
} ActivePokemon; // N64 size = 0x7F8

extern ActivePokemon *sBattleActors[2]; // allocated by BattleAnim_AllocateSideObjects
extern ActivePokemon *sSide0BattleActor;    // = sBattleActors[0], 1P's
extern ActivePokemon *sSide1BattleActor;    // = sBattleActors[1], 2P's
extern ActivePokemon *sBattleAnimCurrentOwner;    // the effect's owner (BattleAnim_QueueEventAnim / BattleAnim_QueueMoveImpact)
extern ActivePokemon *sBattleAnimSecondaryOwner;    // the shown move's user (BattleAnim_QueueMoveBase)
extern ActivePokemon *sBattleAnimTertiaryOwner;    // the shown move's target
extern ActivePokemonCallback sActorCallbackNoop;      // a step that does nothing (a finished step is set to it)
extern ActivePokemonCallbackSet sActorCallbackSetTable[36];

// PORT: the battle effect system. The effect scripts (sBattleAnimScriptTable, read by BattleAnimScript_Run) are raw N64 words; their
// commands point at descriptor trees, which the port lifts as the types below (PORT_LIFT_AS: the lifter converts each
// tree once, byte order swapped and links widened to host pointers). A script command turns a descriptor into a spawn
// entry (BattleEffectSpawn, pool sParticleEmitterPool), which emits particles (BattleParticle, pool sParticlePool). The descriptor
// kinds by spawn kind: 0, 1 and 7 BattleEffectEmitter; 2, 4 and 8 BattleEffectColorCue; 5 BattleEffectTint; 6
// BattleEffectLayerCue. No Stadium 1 counterpart (its particles are a different system), so the names are the port's,
// from what the code does with each field. N64 offsets are given for every field.

typedef struct {
    u16 x;
    u16 y;
    u16 z;
} ParticleEulerRange;

typedef struct {
    u16 x;
    u16 y;
    u16 width;
} RectJitterRange;

// A keyframe table (Particle_FindKeyframeIndex): which key interval a frame falls in.
typedef struct {
    /* 0x00 */ u8 pad_00[1]; // 0: step through the samples; 1: interpolate (Particle_SampleColorTrack)
    /* 0x01 */ u8 mode;      // 0: the frame wraps at divisor (Particle_FindKeyframeIndex)
    /* 0x02 */ u8 divisor;   // frames in the cycle
    /* 0x03 */ u8 count;     // keyframes
    /* 0x04 */ s16 *values;  // keyframe times
    /* 0x08 */ s16 unk_08;   // the size scale's random range, for a size track's table (ParticleEmitter_ApplyMotionConfig)
    /* 0x0A */ s16 unk_0A;   // the size scale's base
} Func84100688Table; // N64 size 0xC (the last two fields are read only through size tracks)

// A keyframed s16 value: the table and one sample per keyframe (Particle_UpdateRadialOffset, Particle_SampleScaleTrack, Particle_UpdateSpeed).
typedef struct BattleEffectTrack {
    /* 0x00 */ Func84100688Table *table;
    /* 0x04 */ s16 *values;
    /* 0x08 */ s16 unk_08; // random range (ParticleEmitter_ApplyMotionConfig, the speed ramp's track)
    /* 0x0A */ s16 unk_0A; // base
} BattleEffectTrack; // N64 size 0xC

// A keyframed colour: RGBA samples, four bytes per keyframe (Particle_SampleColorTrack / Particle_SamplePrimColorTrack / Particle_SampleEnvColorTrack).
typedef struct {
    /* 0x00 */ Func84100688Table *table;
    /* 0x04 */ u8 *frames;
} Anim84100B3C; // N64 size 0x8
typedef struct BattleEffectColorTrack {
    /* 0x00 */ Func84100688Table *table;
    /* 0x04 */ u8 *prim; // RGBA per keyframe
    /* 0x08 */ u8 *env;  // RGBA per keyframe
} BattleEffectColorTrack; // N64 size 0xC

// Emitter, + 0x0C: the particle's model scale, rotation, offset and alpha, each picked per particle by a selector
// nibble of `selectors` (ParticleEmitter_ApplyIndexedParams, ParticleEmitter_ResolveTableIndex).
typedef struct BattleEffectShapeSet {
    /* 0x00 */ u16 selectors;
    /* 0x04 */ s16 (*scales)[4]; // {size x1000, end size, step, start frame} (Particle_UpdateStandard)
    /* 0x08 */ Vec3s *rotations;
    /* 0x0C */ Vec3s *offsets;
    /* 0x10 */ s16 *alphas;
} BattleEffectShapeSet; // N64 size 0x14

typedef struct BattleEffectCount {
    /* 0x00 */ s16 mode; // 1: value * index + 1, 2: index % value + 1, 3: random, else value (ParticleEmitter_ApplyMotionConfig)
    /* 0x02 */ s16 value;
} BattleEffectCount; // N64 size 0x4
typedef struct BattleEffectJitter {
    /* 0x00 */ s16 mode;
    /* 0x02 */ RectJitterRange range;
} BattleEffectJitter; // N64 size 0x8
typedef struct BattleEffectEuler {
    /* 0x00 */ s16 mode;
    /* 0x02 */ ParticleEulerRange range;
} BattleEffectEuler; // N64 size 0x8
typedef struct BattleEffectPlacement {
    /* 0x00 */ s32 unk_00; // not read
    /* 0x04 */ BattleEffectJitter *jitter; // added to the rotation (ParticleEmitter_ApplyRotationJitter)
    /* 0x08 */ BattleEffectEuler *euler;   // a start offset along random angles (ParticleEmitter_CalcRandomOffsetVec)
} BattleEffectPlacement; // N64 size 0xC
// A speed that ramps toward a target (Particle_UpdateSpeed): all values in hundredths.
typedef struct BattleEffectRamp {
    /* 0x00 */ s16 unk_00; // 0: set at frame unk_02
    /* 0x02 */ s16 unk_02; // start frame
    /* 0x04 */ s16 unk_04; // base
    /* 0x06 */ s16 unk_06; // target
    /* 0x08 */ s16 unk_08; // step toward the target
    /* 0x0A */ s16 unk_0A; // random range added to the base
} BattleEffectRamp; // N64 size 0xC
typedef struct BattleEffectSpeed {
    /* 0x00 */ s16 direction; // Particle_ApplyDirectionalVelocity's direction
    /* 0x04 */ BattleEffectRamp *ramp;
    /* 0x08 */ BattleEffectTrack *track;
} BattleEffectSpeed; // N64 size 0xC
typedef struct BattleEffectRise {
    /* 0x00 */ u8 unk_00; // start frame
    /* 0x01 */ s8 unk_01; // change per frame (0: set at the start frame)
    /* 0x02 */ u8 unk_02; // random range of the height percentage (particle 0x97)
    /* 0x03 */ u8 unk_03; // base of the height percentage
    /* 0x04 */ s16 unk_04; // limit
} BattleEffectRise; // N64 size 0x6
typedef struct BattleEffectFall {
    /* 0x00 */ s16 unk_00; // start frame
    /* 0x02 */ s16 unk_02; // fall per frame, hundredths
} BattleEffectFall; // N64 size 0x4
typedef struct BattleEffectDynamics {
    /* 0x00 */ BattleEffectSpeed *speed;
    /* 0x04 */ BattleEffectRise *rise;
    /* 0x08 */ BattleEffectFall *fall;
} BattleEffectDynamics; // N64 size 0xC
// One rotation axis (Particle_StepRotationAxis).
typedef struct BattleEffectSpin {
    /* 0x00 */ u16 flags;
    /* 0x02 */ s16 value;   // start frame
    /* 0x04 */ s16 minimum; // end frame (0: none)
    /* 0x06 */ s16 maximum; // target angle
    /* 0x08 */ s16 step;    // random range of the step
    /* 0x0A */ s16 offset;  // step
} BattleEffectSpin; // N64 size 0xC
// One offset axis (Particle_StepTranslationAxis, ParticleEmitter_ApplyAxisSpawnOffset).
typedef struct BattleEffectDrift {
    /* 0x00 */ s16 unk_00; // 1: the random part is drawn for the first particle only
    /* 0x02 */ s16 unk_02; // start frame
    /* 0x04 */ s16 unk_04; // end frame (0: none)
    /* 0x06 */ s16 unk_06; // start offset
    /* 0x08 */ s16 unk_08; // target
    /* 0x0A */ s16 unk_0A; // step
    /* 0x0C */ u16 unk_0C; // random range of the start offset
} BattleEffectDrift; // N64 size 0xE
typedef struct BattleEffectMotion {
    /* 0x00 */ BattleEffectDynamics *dynamics;
    /* 0x04 */ BattleEffectSpin *(*spin)[3];
    /* 0x08 */ BattleEffectDrift *(*drift)[3];
    /* 0x0C */ BattleEffectTrack *velocity;
} BattleEffectMotion; // N64 size 0x10
typedef struct BattleEffectAnchor {
    /* 0x00 */ s16 kind; // 0: GeoRender_FindAnchorPosition into sParticleSharedAnchors[index]; 1: read sParticleSharedAnchors[index]
    /* 0x02 */ s16 index;
} BattleEffectAnchor; // N64 size 0x4
// Emitter, + 0x10.
typedef struct BattleEffectSpawnSet {
    /* 0x00 */ BattleEffectCount *count;
    /* 0x04 */ BattleEffectPlacement *placement;
    /* 0x08 */ BattleEffectTrack **size; // points at the size track's pointer (Particle_SampleScaleTrack, ParticleEmitter_ApplyMotionConfig)
    /* 0x0C */ BattleEffectMotion *motion;
    /* 0x10 */ BattleEffectAnchor *anchor;
} BattleEffectSpawnSet; // N64 size 0x14
typedef struct BattleEffectFadeIn {
    /* 0x00 */ u8 target;
    /* 0x01 */ u8 step;
    /* 0x02 */ s16 frame;
} BattleEffectFadeIn; // N64 size 0x4
typedef struct BattleEffectFade {
    /* 0x00 */ u8 *fadeOut; // {start alpha, target, step, frame}; ParticleEmitter_ApplyColorConfig copies it to particle 0x87
    /* 0x04 */ BattleEffectFadeIn *fadeIn;
} BattleEffectFade; // N64 size 0x8
// Emitter, + 0x14.
typedef struct BattleEffectLook {
    /* 0x00 */ s16 modelId; // sBattleAnimAssetPointers index (0: no model)
    /* 0x02 */ s16 animId;  // sBattleAnimAssetPointers index of a transform animation
    /* 0x04 */ s16 endFrame;
    /* 0x06 */ s16 rayDistance; // BattleAnim_GetPointAlongCameraRay
    /* 0x08 */ BattleEffectColorTrack *colors;
    /* 0x0C */ BattleEffectFade *fade;
} BattleEffectLook; // N64 size 0x10
// Spawn kinds 0, 1 and 7: a burst of particles.
typedef struct BattleEffectEmitter {
    /* 0x00 */ u8 delay;  // frames before the first burst (spawn entry 0x04)
    /* 0x01 */ u8 period; // frames between bursts (0x05)
    /* 0x02 */ u8 repeat; // bursts (0x07)
    /* 0x03 */ u8 count;  // particles per burst
    /* 0x04 */ u32 flags;
    /* 0x08 */ u32 flags2;
    /* 0x0C */ BattleEffectShapeSet *shape;
    /* 0x10 */ BattleEffectSpawnSet *spawn;
    /* 0x14 */ BattleEffectLook *look;
} BattleEffectEmitter; // N64 size 0x18
// Spawn kinds 2, 4 and 8: one colour sequence (Particle_UpdateColorOverlay).
typedef struct BattleEffectColorCue {
    /* 0x00 */ u32 delay;
    /* 0x04 */ Anim84100B3C *colors;
} BattleEffectColorCue; // N64 size 0x8
// Spawn kind 5: the effect owner's tint (Particle_UpdateOwnerModelTint).
typedef struct BattleEffectTint {
    /* 0x00 */ u16 delay;
    /* 0x02 */ u16 endFrame;
    /* 0x04 */ BattleEffectColorTrack *colors;
} BattleEffectTint; // N64 size 0x8
// Spawn kind 6: three colour layers (Particle_UpdateStageLightTints).
typedef struct BattleEffectLayerCue {
    /* 0x00 */ u16 delay;
    /* 0x02 */ u16 endFrame;
    /* 0x04 */ Anim84100B3C *layers[3];
} BattleEffectLayerCue; // N64 size 0x10
PORT_LIFT_TYPE(BattleEffectEmitter);
PORT_LIFT_TYPE(BattleEffectColorCue);
PORT_LIFT_TYPE(BattleEffectTint);
PORT_LIFT_TYPE(BattleEffectLayerCue);

// PORT: the look of a particle's emitter, NULL for the other spawn kinds: their descriptors are shorter, and the N64
// read whatever followed them (fragment79_377F80.c's model-id checks).
static inline BattleEffectLook *Port_ParticleLook(BattleParticle *p) {
    if (p->descriptor == NULL || !(p->mode == 0 || p->mode == 1 || p->mode == 7)) {
        return NULL;
    }
    return ((BattleEffectEmitter *)p->descriptor)->look;
}

// A pending spawn (ParticleEmitter_Create; 64 in sParticleEmitterPool), ticked by ParticleEmitter_TickAll.
typedef struct BattleEffectSpawn {
    /* 0x00 */ void *source; // the descriptor (see above)
    /* 0x04 */ u8 delay;
    /* 0x05 */ u8 period;
    /* 0x06 */ s8 done;   // bursts so far
    /* 0x07 */ s8 repeat; // bursts (0: endless)
    /* 0x08 */ u8 flags;  // 1: in use
    /* 0x09 */ u8 kind;
    /* 0x0A */ s16 moveId;
} BattleEffectSpawn; // N64 size 0xC
extern BattleEffectSpawn *sParticleEmitterPool;
extern BattleEffectSpawn *sBattleAnimScriptEmitter; // the spawn the script command being run made

// BattleParticle (a particle, 300 in sParticlePool) is in structs.h: fragment26 draws them too.
extern BattleParticle *sParticlePool;
extern s32 sParticlePoolCursor;
extern u8 *sBattleAnimScriptCursor; // PORT: the script command being run, in the raw script (was s32)

typedef struct unk_D_84190074 {
    /* 0x0000 */ MtxF unk_0000[0x16D];
} unk_D_84190074;


typedef struct { void (*callback)(void); s32 size; } ScriptCommand;

typedef struct unk_D_841833E0 {
    /* 0x00 */ u8 unk_00[8];
    /* 0x08 */ u8 r;
    /* 0x09 */ u8 g;
    /* 0x0A */ u8 b;
    /* 0x0B */ u8 unk_0B;
} unk_D_841833E0; // size = 0xC

typedef struct unk_D_84190218 {
    /* 0x00 */ Color_RGBA8 tints[2];
    /* 0x08 */ u8 r;
    /* 0x09 */ u8 g;
    /* 0x0A */ u8 b;
} unk_D_84190218;


// One of a camera controller's seven per-frame steps: update(camera, context), context being the side's actor
typedef void (*BattleCameraStep)(S1_unk_D_86002F34_00C *camera, ActivePokemon *context);
typedef struct BattleCameraStage {
    /* 0x00 */ ActivePokemon *context;
    /* 0x04 */ BattleCameraStep update;
} BattleCameraStage; // N64 size = 0x8

// sCameraStageSetTable: 32 sets of seven steps (BattleAnim_SetMainCameraStageSet / BattleAnim_SetSubCameraStageSet copy one into a controller)
typedef struct BattleCameraStepSet {
    /* 0x00 */ BattleCameraStep steps[7];
} BattleCameraStepSet; // N64 size = 0x1C

// sMainCamController / sSubCamController: each side's camera controller (main_pool_alloc(0xA4) in BattleCam_AllocControllers);
// sActiveCamController is the one being updated (BattleCam_GetController finds it by camera). Offsets in comments are N64 ones.
typedef struct BattleCameraController {
    /* 0x00 */ S1_unk_D_86002F34_00C *camera; // PORT: a geo camera node (was u8 *); BattleCam_AllocControllers's arg0 / arg1
    /* 0x04 */ BattleCameraStage stages[7]; // run by BattleAnim_RunCameraStageCallbacks
    /* 0x3C */ s16 unk_3C;
    /* 0x3E */ s16 unk_3E;
    /* 0x40 */ f32 unk_40;
    /* 0x44 */ f32 unk_44;
    /* 0x48 */ f32 unk_48;
    /* 0x4C */ f32 unk_4C;
    /* 0x50 */ f32 unk_50;
    /* 0x54 */ f32 unk_54;
    /* 0x58 */ f32 unk_58;
    /* 0x5C */ f32 unk_5C;
    /* 0x60 */ f32 unk_60;
    /* 0x64 */ f32 unk_64;
    /* 0x68 */ f32 unk_68;
    /* 0x6C */ f32 unk_6C;
    /* 0x70 */ f32 unk_70;
    /* 0x74 */ f32 unk_74;
    /* 0x78 */ f32 unk_78;
    /* 0x7C */ f32 unk_7C;
    /* 0x80 */ f32 unk_80;
    /* 0x84 */ f32 unk_84;
    /* 0x88 */ f32 unk_88;
    /* 0x8C */ f32 unk_8C;
    /* 0x90 */ s16 unk_90;
    /* 0x92 */ s16 unk_92;
    /* 0x94 */ s16 unk_94;
    /* 0x96 */ s16 unk_96;
    /* 0x98 */ s16 unk_98;
    /* 0x9A */ s16 unk_9A;
    /* 0x9C */ s16 unk_9C;
    /* 0x9E */ s16 unk_9E;
    /* 0xA0 */ s16 unk_A0;
    /* 0xA2 */ s16 unk_A2;
} BattleCameraController; // N64 size = 0xA4

extern BattleCameraController *sMainCamController; // 1P's
extern BattleCameraController *sSubCamController; // 2P's
extern BattleCameraController *sActiveCamController; // the one being updated

// The battle HUD panels: 52 records of 0x28 bytes at sBattleHudWidgets, walked by BattleHud_Render's draw passes (each
// pass draws the records whose kind it handles). PORT: typed so the lifter converts them to host byte order
// (they were raw big-endian bytes read as s16 / s32 fields at N64 offsets). No pointers: host offsets are N64 ones.
typedef struct BattlePanel {
    /* 0x00 */ u8 kind;
    /* 0x01 */ u8 unk_01;
    /* 0x02 */ u8 unk_02;
    /* 0x03 */ u8 unk_03;
    /* 0x04 */ s32 value;
    /* 0x08 */ u8 flags; // bit 0: hidden
    /* 0x09 */ u8 unk_09;
    /* 0x0A */ s16 x;
    /* 0x0C */ s16 y;
    /* 0x0E */ s16 width;
    /* 0x10 */ s16 height;
    /* 0x12 */ s16 unk_12;
    /* 0x14 */ s16 unk_14;
    /* 0x16 */ s16 unk_16;
    /* 0x18 */ s16 unk_18;
    /* 0x1A */ s16 unk_1A;
    /* 0x1C */ s16 unk_1C;
    /* 0x1E */ s16 unk_1E;
    /* 0x20 */ s16 unk_20;
    /* 0x22 */ u8 r;
    /* 0x23 */ u8 g;
    /* 0x24 */ u8 b;
    /* 0x25 */ u8 a;
    /* 0x26 */ u8 unk_26[2];
} BattlePanel; // N64 size 0x28
extern BattlePanel sBattleHudWidgets[52];

// The battle camera presets: 0x1C-byte records at sBattleCameraPresets, picked by index (40 records; 37 and 38 are the
// wide 80-degree shots, record 39 the species preset BattleAnim_LoadSpeciesCameraPreset DMAs from ROM).
// PORT: ROM-format data, kept big-endian (record 39 arrives by raw DMA); read a record with Port_CameraPreset
// (the decomp read the fields at their N64 offsets).
typedef struct BattleCameraPreset {
    /* 0x00 */ s16 pitch;
    /* 0x02 */ s16 yaw;
    /* 0x04 */ f32 distance; // scales the species' camera distance
    /* 0x08 */ s16 orbitPitch; // controller unk_3C (BattleCam_LoadOrbitPreset)
    /* 0x0A */ s16 orbitYaw; // controller unk_3E
    /* 0x0C */ f32 orbitDistance; // controller unk_40
    /* 0x10 */ f32 fovy;
    /* 0x14 */ f32 unk_14; // controller unk_4C
    /* 0x18 */ f32 unk_18; // controller unk_48
} BattleCameraPreset; // N64 size 0x1C (was unk_D_841844D0; the table starts 5 records earlier, at sArenaOverviewCamPresets)
extern u8 sBattleCameraPresets[];
static inline BattleCameraPreset Port_CameraPreset(s32 index) {
    const u8 *p = sBattleCameraPresets + index * 0x1C;
    BattleCameraPreset preset;
    u32 w;
    preset.pitch = (s16)Port_ReadBE16(p + 0x00);
    preset.yaw = (s16)Port_ReadBE16(p + 0x02);
    w = Port_ReadBE32(p + 0x04); memcpy(&preset.distance, &w, 4);
    preset.orbitPitch = (s16)Port_ReadBE16(p + 0x08);
    preset.orbitYaw = (s16)Port_ReadBE16(p + 0x0A);
    w = Port_ReadBE32(p + 0x0C); memcpy(&preset.orbitDistance, &w, 4);
    w = Port_ReadBE32(p + 0x10); memcpy(&preset.fovy, &w, 4);
    w = Port_ReadBE32(p + 0x14); memcpy(&preset.unk_14, &w, 4);
    w = Port_ReadBE32(p + 0x18); memcpy(&preset.unk_18, &w, 4);
    return preset;
}
// The scripted camera shots at sArenaFixedCameras: 0xE-byte records of s16 at.xyz, eye.xyz, fovy (BE ROM data).
// PORT: read with Port_CameraShot (the decomp read sArenaFixedCameras / D_84185264 at N64 offsets).
static inline s16 Port_CameraShot(s32 index, s32 field) {
    extern u8 sArenaFixedCameras;
    return (s16)Port_ReadBE16(&sArenaFixedCameras + index * 0xE + field * 2);
}
extern BattleCameraStep sCameraStageNoop;        // a step that does nothing (a finished step is set to it)
extern BattleCameraStepSet sCameraStageSetTable[32];

// Battle scene objects set up by BattleScene_Init (PORT: were s32/u32 globals)
extern GfxImage *sSide0ThumbnailImage, *sSide1ThumbnailImage;          // 32x32 images (GfxImage_Allocate), one per side
// PORT: the battle's geo cameras, typed (were u8 arrays at their N64 size, which the host camera outgrows):
// sMainBattleCamera / sSubBattleCamera the two side views, sSide0ThumbnailCamera / sSide1ThumbnailCamera the 32x32 portrait views.
// sMainBattleCameraFlags / sSubBattleCameraFlags (their flag byte) and sMainBattleCameraEye / sMainBattleCameraAt (sMainBattleCamera's eye / at) are fields.
extern S1_unk_D_86002F34_00C sMainBattleCamera, sSubBattleCamera, sSide0ThumbnailCamera, sSide1ThumbnailCamera;
// PORT: one declaration for the camera math (the files declared these locally with u8 * / s32 arguments;
// an s32 distance converted the float, where on the N64 the bits passed through a GPR unchanged)
void Camera_ComputeEyeFromAngles(S1_Vec3f *from, S1_Vec3f *to, f32 dist, s16 pitch, s16 yaw); // PORT: as defined in src/36300.c
void Vec3f_CalculateDistanceAngles(Vec3f *arg0, Vec3f *arg1, f32 *arg2, s16 *arg3, s16 *arg4);

// A model rendered into a portrait view: a display object followed by the camera it is drawn with
// (main_pool_alloc(0x19C) in BattleThumbnail_AllocateContexts; the camera is the word at N64 offset 0x168).
typedef struct BattlePortraitModel {
    /* 0x000 */ S1_unk_D_86002F58_004_000 model;
    /* 0x168 */ S1_unk_D_86002F34_00C *camera;
    /* 0x16C */ u8 unk_16C[0x30];
} BattlePortraitModel; // N64 size 0x19C
extern BattlePortraitModel *sThumbnailStates[2];
extern BattlePortraitModel *sSide0ThumbnailState, *sSide1ThumbnailState;

// sEffectDisplayPool: the 32 dynamic effect shapes (BattleAnim_AllocEffectDisplayObject claims one by its inUse word, N64 stride 0x16C).
typedef struct BattleEffectShape {
    /* 0x000 */ S1_unk_D_86002F58_004_000 shape;
    /* 0x168 */ s32 inUse;
} BattleEffectShape; // N64 size 0x16C
extern BattleEffectShape sEffectDisplayPool[32];
extern f32 sParticleCachedAnchorPos[3]; // a position read by func_84104B5C (follows sEffectDisplayPool on the N64)
extern S1_GraphNode sEffectDisplayRootNode; // the effect shapes' container node
// PORT: the battle's per-side pointers, declared once (the files declared them locally as void * / u8 * / s32,
// and reached the other side's pointer at a 4-byte stride from the second one; on the host each is an array of
// two 8-byte pointers and those reads index [1 - side]). Set in Battle_InitState: sBattleContext the battle block,
// sBattleTeams each side's team, sBattleActivePartyMons its active party row, sBattleActiveMons its battle state (team + 1080).
extern u8 *sBattleContext;
extern u8 *sBattleTeams[2], *sBattleActivePartyMons[2], *sBattleActiveMons[2];
#define D_841951FC (sBattleTeams[1]) // PORT: the decomp's name for sBattleTeams[1]
#define sBattleActivePartyMon1 (sBattleActivePartyMons[1]) // PORT: the decomp's name for sBattleActivePartyMons[1]
#define sBattleActiveMon1 (sBattleActiveMons[1]) // PORT: the decomp's name for sBattleActiveMons[1]
// PORT: the background-load request's id list and its output table of loaded resource tables (16 entries on
// the N64; the table holds host pointers, so it is typed to get its own host-sized storage).
extern s16 sBattleAnimResourceList[16];
extern void *sBattleAnimResourceTablePtrs[16];
extern SceneBackgroundRequest sMoveResourceRequest;
// PORT: the move-effect tables, typed so the lifter converts them (were u8 arrays read at N64 strides, and
// D_84182A60 a two-pointer row whose second word is sMoveAnimRecords's next effect pair). sMoveAnimRecords has one record
// per animation: two effect words and the resource-id list (0x83-terminated bytes, BattleAnim_BuildResourceListForMove). An effect
// word with 0x8000 set names a list (sMoveAnimWordLists), with 0x4000 set a pair in sMoveAnimIndirectWords, else a pair in
// D_84172A18; the decomp reached the first two through D_84162A30 / D_84172A18 at the flag's offset
// (sMoveAnimIndirectWords and sMoveAnimWordLists have no label in the decomp: the port names them, see gen_lift.py).
typedef struct BattleMoveEffect {
    /* 0x00 */ u16 effects[2];
    /* 0x04 */ u8 *resources;
} BattleMoveEffect; // N64 size 8
extern BattleMoveEffect sMoveAnimRecords[304]; // PORT: 0x84182A5C-0x841833E0
extern u16 D_84172A18[6][2];
extern u16 sMoveAnimIndirectWords[6][2];
extern u16 *sMoveAnimWordLists[11]; // PORT: typed (was u8[]); sMoveResourceRequestFlags, its flags byte, is .flags
extern void *sSide0ThumbnailRoot, *sSide1ThumbnailRoot;              // geo layouts (process_geo_layout of sSide0ThumbnailGeoLayout / sSide1ThumbnailGeoLayout)
extern struct SceneLoadContext *sSubstituteModelContext;       // the special model (0xFC) context
extern struct SceneLoadContext *sMoveVfxLoadContext;
extern u8 *sSpeciesCueArchive;                             // BinArchive_Open(RomTable_GetArchiveAddress(0))

// Per-effect callbacks: BattleAnim_StartProceduralEffect(n) runs sProceduralEffectStartTable[n](n) and queues sProceduralEffectUpdateTable[n] (polled until it returns
// nonzero, BattleAnim_UpdateEffectCallbacks) and sProceduralEffectDrawTable[n] (run every frame, BattleAnim_DrawEffectCallbacks) in the next of 8 slots.
// PORT: function pointer tables (were s32), so the lifter maps them to host functions.
typedef void (*BattleEffectStart)(s32 id);
typedef s32 (*BattleEffectPoll)(void);
typedef void (*BattleEffectStep)(void);
extern BattleEffectStart sProceduralEffectStartTable[];
extern BattleEffectPoll sProceduralEffectUpdateTable[];
extern BattleEffectStep sProceduralEffectDrawTable[];
extern BattleEffectPoll sEffectUpdateCallbacks[8];
extern BattleEffectStep sEffectDrawCallbacks[8];

typedef struct {
    s16 unk_00;
    s16 unk_02;
    f32 unk_04;
    s16 unk_08;
    s16 unk_0A;
    f32 unk_0C;
} unk_func_84113658;

typedef struct {
    s32 unk00;
    s16 unk04;
    s16 unk06;
    s16 unk08;
    s16 unk0A;
} UnkStruct8411F340;

typedef struct unk_D_84193DD0_entry {
    /* 0x00 */ u16 unk_00;
    /* 0x02 */ u16 unk_02;
    /* 0x04 */ u8 unk_04[12];
} unk_D_84193DD0_entry; // size = 0x10

typedef struct ActorOscillationStep {
    s16 unk_00;
    s16 unk_02;
    s16 unk_04;
} ActorOscillationStep;

typedef struct AfterimageRotation { s16 v[3]; } AfterimageRotation;

typedef struct {
    f32 v[4];
} BA_Vec4;

typedef struct StatStageMultiplier {
    u8 numerator;
    u8 denominator;
} StatStageMultiplier;

typedef struct { u32 words[16]; unsigned int :4; unsigned int fixed_damage:1; unsigned int :27; } SpecialDamageBits;

struct BattleHeaderDisplayView {
    u8 unk_00[44];
    u16 unk_2C;
    u8 unk_2E[34];
    ColorAdjustment color;
};

struct BattleHeaderPartyView {
    u8 unk_00[36];
    u8 status;
    u8 unk_25;
    u16 hp;
};

struct BattleHeaderSide {
    u16 unk_00, hp, status, flags, dvs, unk_0A;
    ColorAdjustment color;
};

struct BattleHeaderView {
    u8 unk_00, unk_01, enabled, unk_03;
    u16 command;
    u8 unk_06[6];
    struct BattleHeaderSide sides[2];
};

typedef struct {
    u32 data[160];
} unk_D_84195280;

typedef struct { u32 mask; u32 other; u8 count; u8 entries[13][4]; } BattleTextRecord;

struct Change { s16 kindValue; u16 value, maximum, status, dvs, timer; f32 delta; u32 name /* PORT: a Port_PtrToHandle handle, as BattleSnapshotSideChange (was u8 *, which moved the later fields) */; u8 species, level, kind, pad; };

    struct Snapshot { u8 prefix[44]; struct Change changes[2]; };

struct BattleSnapshotDisplayState {
    u32 name; // PORT: a Port_PtrToHandle handle of the nickname (the N64 kept the pointer)
    f32 value;
    u16 maximum, status, dvs;
    u8 level, species;
    u8 tail[8];
};

struct BattleSnapshotSideChange {
    s16 start;
    u16 value, maximum, status, dvs, timer;
    f32 delta;
    u32 name; // PORT: a Port_PtrToHandle handle (see BattleSnapshotDisplayState)
    u8 species, level, kind, pad;
};

struct BattleSnapshotStatusChange {
    s16 start;
    u16 timer, value;
};

struct BattleSnapshotState {
    u8 kind, flags;
    u16 enabled, command, duration;
    u8 prefix[36];
    struct BattleSnapshotSideChange changes[2];
    struct BattleSnapshotStatusChange statuses[2];
    u8 remainder[536];
};

// Per-side command selection state, sSideSelectionStates[2]. N64 size 0x18; the host copy is wider because of
// the two input pointers, so never index it with the N64 24-byte stride.
struct unk_D_84195248 {
    /* 0x00 */ u8 *inputs[2];  // controller records from D_800CE060
    /* 0x08 */ u8 unk08;
    /* 0x09 */ u8 selected;    // which of inputs[] drives the menu
    /* 0x0A */ u8 input0;      // D_800CE060 index of inputs[0]
    /* 0x0B */ u8 input1;
    /* 0x0C */ u8 active;
    /* 0x0D */ u8 phase;
    /* 0x0E */ u8 kind;
    /* 0x0F */ u8 delay;       // CPU think countdown (was unk0F)
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 cpuCommand;  // CPU pick: low nibble delay, high nibble command
    /* 0x13 */ u8 cpuChoice;   // CPU pick: low nibble delay, high nibble move/party slot
    /* 0x14 */ u8 unk14[4];
}; // size = 0x18 on N64
extern struct unk_D_84195248 sSideSelectionStates[2]; // PORT: D_84195251..56 are N64 aliases into it

struct BattleSnapshotPartyMember {
    u8 bytes[88];
};

struct BattleSnapshotParty {
    u8 prefix[24];
    struct BattleSnapshotPartyMember members[6];
};

typedef struct { u32 words[0xA0]; } Copy84137BD4;

struct unk_D_8419A008 {
    s32 unk00, unk04;
    u32 elapsed;
    s16 fraction, unk0E, unk10;
    u8 flags;
};

typedef struct unk_D_8419C0C0 {
    /* 0x00 */ u8 tag;
    /* 0x01 */ char name[0x79];
} unk_D_8419C0C0; // size = 0x7A

// PORT: the 48 battle name slots (they end at sDemoMarqueeWrapWidth). Declared unsized so the compiler takes no object size
// from it: as `extern u8` a fortified build (gcc's default _FORTIFY_SOURCE) aborted the sprintf into a slot name.
// It is a lifted alias inside sTrainerPortraitTexBuf, so no size (a sized array would also let clang assume 16-byte alignment).
extern unk_D_8419C0C0 sMoveDescriptionCache[];

typedef struct unk_func_84140474 {
    /* 0x00 */ s16 unk_00[5];
    /* 0x0A */ s16 x;
    /* 0x0C */ s16 y;
    /* 0x0E */ s16 width;
    /* 0x10 */ s16 height;
} unk_func_84140474;

typedef struct {
    u8 unk_00[2];
    u8 moves[4];
    u8 unk_06[2];
    u32 experience;
    u8 unk_0C[12];
    u8 pps[4];
    u8 unk_1C;
    u8 level;
    u8 unk_1E[8];
    u16 hp;
    u16 max_hp;
    u8 unk_2A[46];
} Candidate84141D1CPokemon;

typedef struct {
    u8 unk_00[8];
    u8 count;
    u8 unk_09;
    u8 active_slot;
    u8 unk_0B[13];
    Candidate84141D1CPokemon mons[6];
} Candidate84141D1CParty;

typedef struct { u8 pad0[0x26]; u16 cur; u16 hp; } Sub58;

typedef struct { u8 pad0[0x18]; Sub58 s; u8 pad[0x58 - 0x18 - 0x2A]; } Mon58;

typedef struct {
    u32 name;
    f32 value;
    u16 maximum;
    u16 status; // PORT: the whole u16 (was u8 unk_0A + u8 status, its big-endian low byte: always 0 on the host)
    u16 dvs;
    u8 level;
    u8 species;
    u8 unk_10[8];
} BattleSnapshotDisplay;

typedef struct {
    u8 unk_00[0x24];
    u8 status;
    u8 unk_25;
    u16 hp;
    u8 unk_28[0x30];
} PartyMon;

typedef struct {
    u8 unk_00[8];
    u8 count;
    u8 unk_09[15];
    PartyMon mons[6];
} Party;

typedef struct {
    u8 kind;
    u8 pad01[7];
    u8 flags;
    u8 pad09;
    s16 x;
    s16 y;
    u8 pad0E[4];
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    u8 pad1A[8];
    u8 r, g, b, a;
} Candidate84142B78Record;

typedef struct Unk8414327C {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 index;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
} Unk8414327C;

// PORT: Calc_841487A8 and F84148D54_Ctx were local views of Fragment79DamageContext (below).


typedef struct { u8 b[0xCC]; } F84148D54_Rec;

// Damage-calculation record filled by BattleCom_InitDamageContext and finalized by BattleCom_EstimateMoveDamage. N64 size 0x20;
// the host copy is wider because of the four pointers, so never address it with N64 offsets.
typedef struct Fragment79DamageContext {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 unk_01;   // move id
    /* 0x02 */ u8 effect;
    /* 0x03 */ u8 power;
    /* 0x04 */ u8 type;
    /* 0x05 */ u8 level;
    /* 0x06 */ u8 unk_06;
    /* 0x07 */ u8 unk_07;
    /* 0x08 */ u16 attack;
    /* 0x0A */ u16 defense;
    /* 0x0C */ s32 damage;
    /* 0x10 */ u8 *attacker;  // attacker side record + 8 (battle mon)
    /* 0x14 */ u8 *defender;  // defender side record + 8
    /* 0x18 */ u8 *unk_18;    // attacker side record (sComSimBattleState entry)
    /* 0x1C */ u8 *unk_1C;    // defender side record
} Fragment79DamageContext; // size = 0x20 on N64

// Accuracy record filled by BattleCom_InitAccuracyContext and finalized by BattleCom_EvaluateMoveAccuracy (N64 size 0xC).
typedef struct Fragment79AccuracyContext {
    /* 0x00 */ u8 move;
    /* 0x01 */ u8 effect;
    /* 0x02 */ u8 accuracy;
    /* 0x03 */ u8 weather;
    /* 0x04 */ u8 *attacker; // attacker side record + 8
    /* 0x08 */ u8 *defender; // defender side record + 8
} Fragment79AccuracyContext; // size = 0xC on N64

typedef struct unk_D_841951F0_9D4 {
    u8 unk_00[0x40];
    u32 unk_40_31 : 4;
    u32 unk_40_27 : 1; // Gates effect 41 in BattleCom_ComputeEffectDamage.
} unk_D_841951F0_9D4;

typedef struct {
    u8 flags;
    u8 unk1;
    u8 b2[2];
    u8 c4[2];
    u8 c6[2];
    u8 unk8[2];
    u16 hA[2];
    u16 hE[2];
    u16 h12[2];
    u16 h16[2];
    u16 h1A[2];
    u16 h1E[2];
    u16 h22[2];
    u8 unk26[6];
    s32 w2C[2];
    s32 w34[2];
} A59CSub;

typedef struct {
    u8 unk0[0x3E];
    u16 hp;
    u16 hq;
    u8 unk42[0x16];
} A59CMon;

typedef struct {
    u8 b0;
    u8 flags;
    u8 idx[2];
    A59CSub sub;
} A59CEnt;

typedef struct {
    u8 flags;
    u8 count;
    u16 u2;
    u16 u4;
    u16 u6;
    u16 u8_;
    u8 padA[6];
    s32 w10;
    s32 w14;
    s32 w18;
    s32 w1C;
    s32 w20;
    s32 w24;
    A59CEnt ent[2];
} A59CRec;

typedef struct { u8 unk00[0x58]; } TeamRecord;

typedef struct unk_func_84154B0C {
    /* 0x00 */ u8 unk_00[0x42];
    /* 0x42 */ u16 unk_42;
    /* 0x44 */ u8 unk_44[0x88];
} unk_func_84154B0C; // size = 0xCC

typedef struct {
    u8 unk_00;
    u8 selected_side;
    u8 moves[2];
    u8 unk_04[6];
    u16 amount_0A[2];
    u16 amount_0E[2];
    u16 amount_12[2];
    u16 amount_16[2];
    u16 amount_1A[2];
    u8 unk_1E[4];
    u16 amount_22[2];
    u16 amount_26[2];
    u8 unk_2A[0x34 - 0x2A];
    u32 scale_34[2];
} Fragment79EffectView;



typedef struct unk_func_8414CB10 {
    /* 0x00 */ u8 *mon;
    /* 0x04 */ u8 unk_04[12];
} unk_func_8414CB10; // size = 0x10

typedef struct {
    /* 0x00 */ u8 flags;
    /* 0x01 */ u8 unk01;
    /* 0x02 */ u8 moves[2];
    /* 0x04 */ u8 unk04[2];
    /* 0x06 */ u8 unk06[2];
    /* 0x08 */ u8 unk08[2];
    /* 0x0A */ u16 unk0A[2];
    /* 0x0E */ u16 unk0E[2];
    /* 0x12 */ u16 unk12[2];
    /* 0x16 */ u16 unk16[2];
    /* 0x1A */ u16 unk1A[2];
    /* 0x1E */ u16 unk1E[2];
    /* 0x22 */ u16 unk22[2];
    /* 0x26 */ u8 unk26[6];
    /* 0x2C */ s32 unk2C[2];
    /* 0x34 */ s32 unk34[2];
} Frag79Eval;

typedef struct {
    /* 0x00 */ u8 unk00;
    /* 0x01 */ u8 unk01;
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ Frag79Eval eval;
} Frag79Entry; // size 0x40

typedef struct unk_func_8414FB24 {
    /* 0x00 */ u8 unk_00[0x2E];
    /* 0x2E */ u8 unk_2E[2];
} unk_func_8414FB24;

typedef struct {
    u8 flags;
    u8 unk_01[7];
    u8 selected[2];
    u8 unk_0A[42];
    u32 score[2];
} BattlePlanScoreHeader;

typedef struct {
    u8 unk_00[13];
    u8 stages[7];
} BattlePlanStageRecord;

typedef struct B0Ent841524B4 {
    /* 0x00 */ u8 unk_00[0x24];
    /* 0x24 */ u8 active;
    /* 0x25 */ u8 unk_25;
    /* 0x26 */ u16 hp;
    /* 0x28 */ u8 unk_28[0x30];
} B0Ent841524B4; // size = 0x58

typedef struct B0Side841524B4 {
    /* 0x00 */ u8 unk_00[8];
    /* 0x08 */ u8 count;
    /* 0x09 */ u8 unk_09[0xF];
    /* 0x18 */ B0Ent841524B4 ents[1];
} B0Side841524B4;

struct unk_D_8419E780 {
    u8 unk_00[0x15];
    u8 unk_15;
    u8 unk_16[0xCC - 0x16];
};

typedef struct F79Flags { u8 a, b, c, d; } F79Flags;

typedef struct {
    u8 flags;
    u8 moves[4];
    u8 unk_05[6];
    u8 unk_0B;
    u8 unk_0C[2];
    u16 attack, defense, speed, special_attack, special_defense;
} MoveStatRecord;

typedef struct {
    u8 flags, phase, unk_02, moves[4], unk_07;
    u16 attack, defense, speed, special_attack, special_defense;
    MoveStatRecord records[12];
} MoveStatSide;

typedef struct {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0C;
    s16 value;
    u8 unknown_12[2];
} Fragment79TerrainPointView;

typedef struct {
    /* 0x00 */ f32 posX;
    /* 0x04 */ f32 rotation;
    /* 0x08 */ f32 RentalSlotAnimData_PosePhase;
    /* 0x0C */ f32 unk_0C;
    /* 0x10 */ s16 unk_10;
} WaterHeightNode;

typedef struct {
    /* 0x0000 */ f32 waveScale;
    /* 0x0004 */ s16 counter;
    /* 0x0006 */ u8 unk_06[0x2];
    /* 0x0008 */ s16 limit;
    /* 0x000A */ u8 unk_0A[0x1006];
    /* 0x1010 */ WaterHeightNode nodes[16][16];
} WaterHeightMap;

typedef struct Strip400Node_79 {
    f32 unk_00;
    f32 unk_04;
    f32 unk_08;
    f32 unk_0C;
} Strip400Node_79;

typedef struct Strip400State_79 {
    s16 unk_00;
    s16 unk_02;
    s16 unk_04;
    s16 unk_06;
    f32 unk_08;
    f32 unk_0C;
    f32 unk_10;
    f32 unk_14;
    f32 unk_18;
    f32 unk_1C;
    f32 unk_20;
    f32 unk_24;
    s16 unk_28;
    s16 unk_2A;
    Vtx *vertices;
    Color_RGB8 color;
    Color_RGB8 environment_color;
    u8 unknown_36[2];
    Strip400Node_79 nodes[400];
} Strip400State_79;

typedef struct {
    f32 ordinal;
    u8 alpha;
    u8 unknown_05[3];
    f32 scale;
    f32 angle;
    Vec3f position;
    Vec3f velocity;
    u8 unknown_28[0x20];
} Fragment79RadialNode;

typedef struct {
    s16 active;
    s16 resource;
    s16 age;
    s16 duration;
    s16 type;
    union {
        struct { u8 r, g, b, a, er, eg, eb; };
        struct { Color_RGBA8 color; Color_RGB8 environment_color; };
    };
    u8 unknown_11[3];
    f32 field_14;
    f32 field_18;
    Vtx *vertices;
    u8 unknown_20[0x18];
    s32 field_38[3];
    u8 unknown_44[4];
    Fragment79RadialNode nodes[20];
} Fragment79RadialState;

typedef Fragment79RadialState Fragment79RadialRenderState;

typedef struct {
    f32 x, y, z;
    f32 nx, ny, nz;
    s16 s, t;
} Fragment79GridNode;

typedef struct {
    s16 age, duration, alpha;
    u8 unknown_06[2];
    f32 amplitude;
    Vtx *vertices;
    Mtx *matrix;
    Fragment79GridNode nodes[16][16];
} Fragment79GridState;

typedef struct {
    f32 x, y, z;
    f32 nx, ny, nz;
    s16 s, t;
    f32 phase;
} Trail40VariantNode;

typedef struct {
    s16 age, duration, alpha;
    u8 unk_06[2];
    f32 amplitude;
    Vtx *vertices;
    Mtx *matrix;
    Trail40VariantNode nodes[16][16];
} Fragment79PhaseGridState;

typedef struct {
    s16 age, duration, alpha;
    u8 unk_06[2];
    f32 amplitude;
    Vtx *vertices;
    Mtx *matrix;
    Fragment79GridNode nodes[16][16];
} Fragment79FlatGridState;

typedef struct {
    u8 alpha;
    f32 scale;
    f32 angle;
    Vec3f position;
    Vec3f velocity;
    f32 previous_scale;
    f32 previous_angle;
    Vec3f previous_position;
    Vec3f previous_velocity;
} FourStreamTrailNode;

typedef struct {
    s16 active;
    s16 age;
    s16 lifetime;
    s16 direction;
    u8 color[3];
    f32 scale;
    f32 scale_limit;
    f32 angle_step;
    Vtx *vertices;
    Vec3f anchor;
    u8 unk28[12];
    FourStreamTrailNode samples[15];
} FourStreamTrail;

typedef struct {
    s16 active;
    s16 age;
    s16 lifetime;
    s16 direction;
    u8 color[3];
    f32 scale_limit;
    f32 angle_step;
    f32 marker_rotation_z;
    Vtx *vertices;
    Vec3f anchor;
    u8 unk28[12];
    u8 *particle;
    FourStreamTrailNode samples[15];
} OwnerLinkedFourStream;

typedef struct {
    s16 active, age, lifetime, direction;
    u8 color[3];
    f32 scale_limit;
    f32 angle_step;
    Vtx *vertices;
    u8 *particle;
    FourStreamTrailNode samples[15];
    f32 marker_scale;
} OwnerAnchoredFourStream;

typedef struct {
    u8 alpha;
    f32 scale;
    f32 angle;
    f32 unk0C;
    Vec3f position;
    Vec3f velocity;
    Vec3f acceleration;
    f32 previous_scale;
    Vec3f previous_position;
    Vec3f previous_velocity;
} Trail50EffectNode;

typedef struct {
    s16 active, age, unk004, unk006, unk008;
    u8 color[3];
    f32 unk010, unk014, unk018;
    u8 unk01C[4];
    Vtx *vertices;
    Vec3f unk024;
    u8 unk030[16];
    Trail50EffectNode samples[10];
} Trail50Effect;

typedef struct {
    u8 pad[0x88];
    Vtx *vertices;
} Func84169214State;

typedef struct {
    s16 unk_00, unk_02, unk_04, unk_06;
    f32 unk_08;
    Vec3f unk_0C;
} AuxiliaryEffectNode;

typedef struct {
    s16 unk_000;
    u8 unk002[2];
    AuxiliaryEffectNode unk_004[20];
} AuxiliaryEffect;

/* Function prototypes */
void Particle_SetFlags(BattleParticle *arg0, s32 arg1);
void Particle_ClearFlags(BattleParticle *arg0, u32 arg1);
void Particle_ToggleFlags(BattleParticle *arg0, s32 arg1);
s32 Particle_HasFlags(BattleParticle *arg0, s32 arg1);
s32 Particle_LacksFlags(BattleParticle *arg0, s32 arg1);
void Particle_MarkInactive(BattleParticle *arg0);
s32 Particle_ShouldDestroy(BattleParticle *arg0);
void Particle_InitPool(void);
void Particle_Reset(BattleParticle *arg0);
BattleParticle *Particle_Alloc(void);
BattleParticle *Particle_New(void);
void Particle_Deactivate(BattleParticle *arg0);
void Particle_Free(BattleParticle *arg0);
void Particle_ClearActiveForMoveEnd(s32 arg0);
s32 Particle_CountActive(void);
s16 Particle_FindKeyframeIndex(Func84100688Table *arg0, u32 arg1);
u8 *Particle_SampleColorTrack(u8 *out, BattleEffectColorTrack *anim, s32 time);
u8 *Particle_SamplePrimColorTrack(u8 *out, BattleEffectColorTrack *anim, s32 time);
u8 *Particle_SampleEnvColorTrack(u8 *out, BattleEffectColorTrack *anim, s32 time);
void Particle_UpdateColorOverlay(BattleParticle *arg0);
void Particle_UpdateOwnerModelTint(BattleParticle *arg0);
void Particle_UpdateStageLightTints(BattleParticle *arg0);
void Particle_UpdateRadialOffset(BattleEffectTrack *arg0, BattleParticle *arg1);
void Particle_UpdateSpeed(BattleParticle *arg0, BattleEffectSpeed *arg1);
void Particle_ApplyDirectionalVelocity(BattleParticle *arg0, s16 arg1);
void Particle_StepRotationAxis(s16 *arg0, void *arg1, u8 arg2, s16 *arg3);
void Particle_StepTranslationAxis(f32 *arg0, BattleEffectDrift *arg1, u8 arg2);
void Particle_UpdateWorldScale(BattleParticle *arg0, BattleEffectEmitter *arg1);
void Particle_SampleScaleTrack(BattleParticle *arg0, BattleEffectTrack *arg1, BattleEffectEmitter *arg2);
void Particle_UpdateStandard(BattleParticle *arg0);
void Particle_RecordAnchorPosition(S1_unk_D_86002F58_004_000 *arg0, BattleEffectEmitter *arg1);
void Particle_UpdateTransformAndModel(BattleParticle *arg0);
void Particle_CheckModelAnimEnd(BattleParticle *arg0);
void Particle_UpdatePool(void);
void Particle_PushDrawMatrix(BattleParticle *record, void *matrix, s32 type);
Gfx *Particle_LoadOpponentPortraitTex(Gfx *arg0, BattleParticle *arg1);
void Particle_SetRenderMode(u16 arg0, BattleParticle *arg1);
void Particle_DrawModel(BattleParticle *record, BattleEffectEmitter *arg1, void *matrix);
void Particle_DrawScreenOverlayQuad(BattleParticle *record, void *matrix);
void BattleAnim_RegisterAssetTable(S1_arg1_func_80019420* arg0);
void BattleAnim_ResetAssetTable(void);
void BattleAnim_RequestMoveResourcesAlt(SceneBackgroundRequest *arg0, s16 arg1);
void ParticleGfx_PushMatrix(MtxF* arg0);
void BattleAnim_AttachEffectDisplayObject(u8 *arg0);
void BattleAnim_InitEffectDisplayPool(void);
BattleParticle *BattleAnim_GetEffectDisplayParticle(S1_unk_D_86002F58_004_000 *arg0);
u8 * BattleAnim_AllocEffectDisplayObject(void);
void BattleAnim_ReleaseParticleDisplayObject(BattleParticle *arg0);
void BattleAnim_FreeEffectDisplayObject(u8 *arg0);
void BattleAnim_SetModelAnimFrame(u8 *arg0, s16 arg1);
void BattleAnim_BindModelAnim(u8 *arg0, s16 arg1);
void BattleAnim_BindModelAnimReversed(u8 *arg0, s16 arg1);
void BattleAnim_SetModelAnimEndFrame(u8* arg0);
s32 BattleAnim_IsModelAnimComplete(u8 *arg0);
void BattleAnim_UpdateParticleAnchor(BattleParticle *arg0);
S1_unk_D_86002F58_004_000 *BattleAnim_CreateParticleModel(BattleEffectSpawn *arg0, BattleParticle *arg1, s32 arg2);
S1_unk_D_86002F58_004_000 *BattleAnim_CreateCameraOverlayModel(BattleParticle *arg0);
intptr_t BattleAnim_GetDisplayObjectParticle(u8 *arg0);
void BattleAnim_OwnerPortraitGeoCallback(s32 arg0, S1_GraphNode *arg1);
void BattleAnim_Initialize(void);
void BattleAnim_ProcessPrimaryQueue(void);
void BattleAnim_ProcessSecondaryQueue(void);
void Particle_TickFrameCounters(void);
void BattleAnim_UpdateFrame(S1_unk_D_86002F34_00C *arg0);
Vec3f * ParticleMath_NormalizedDirection(Vec3f *arg0, Vec3f arg1, Vec3f arg2);
void BattleAnim_GetCameraEyeAngles(u8 *arg0, u8 *arg1);
void BattleAnim_GetCameraEyeRotationY(u8 *arg0);
void BattleAnim_GetCameraLookAngles(u8 *arg0, u8 *arg1);
void BattleAnim_GetCameraLookRotationY(u8 *arg0);
void BattleAnim_GetCachedEyeAngles(u8 *arg0, u8 *arg1);
void BattleAnim_GetCachedEyeRotationY(u8 *arg0);
void BattleAnim_GetCachedLookAngles(u8 *arg0, u8 *arg1);
void BattleAnim_GetCachedLookRotationY(u8 *arg0);
void BattleAnim_UpdateCamera(S1_unk_D_86002F34_00C *arg0);
void func_84105CA0(u8 *arg0);
void func_84105CA8(void);
void func_84105CB0(u8 *arg0);
void func_84105CB8(u8 *arg0);
void func_84105CC0(u8 *arg0);
void func_84105CC8(void);
void func_84105CC8_padding(void);
void func_84105CC8_padding2(void);
void func_84105CC8_padding3(void);
void func_84105CE8(void);
void func_84105CF0(void);
void func_84105CF8(u8 *arg0);
void ParticleEmitter_InitPool(void);
BattleEffectSpawn *ParticleEmitter_AllocSlot(void);
BattleEffectSpawn *ParticleEmitter_Create(void);
void ParticleEmitter_Free(BattleEffectSpawn *arg0);
void ParticleEmitter_ClearAll(void);
s16 ParticleEmitter_RandomOffsetS16(s16 sign, u16 range);
void ParticleEmitter_AddOwnerRotatedOffset(Vec3f *pos, Vec3f velocity, f32 scale);
void ParticleEmitter_CalcRandomOffsetVec(f32 *arg0, s16 arg1, ParticleEulerRange range, BattleParticle *arg4);
void ParticleEmitter_ApplyRotationJitter(s16 *rect, s16 mode, RectJitterRange range, s16 keep);
s16 ParticleEmitter_ResolveTableIndex(BattleEffectSpawn *arg0, BattleEffectEmitter *arg1, u16 arg2, unsigned long arg3);
void ParticleEmitter_ApplyAxisSpawnOffset(f32 *arg0, BattleEffectDrift *arg1, s16 *arg2, s16 arg3, f32 arg4);
void ParticleEmitter_InheritTaggedPosition(BattleParticle *arg0);
void ParticleEmitter_ApplyIndexedParams(BattleParticle *arg0, BattleEffectSpawn *arg1, u32 arg2, f32 arg3);
void ParticleEmitter_ApplyMotionConfig(BattleParticle *arg0, BattleEffectEmitter *arg1, s32 arg2, f32 arg3);
void ParticleEmitter_ApplyColorConfig(BattleParticle *arg0, BattleEffectEmitter *arg1);
void ParticleEmitter_CopyDescriptorFlags(BattleEffectSpawn *arg0, BattleParticle *arg1);
void ParticleEmitter_SpawnWorldBurst(BattleEffectSpawn *root, s32 mode, s32 updateFlag);
void ParticleEmitter_SpawnOrthoBurst(BattleEffectSpawn *root);
s32 ParticleEmitter_SpawnBackdropBlend(BattleEffectSpawn *arg0);
s32 ParticleEmitter_SpawnCameraOverlay(BattleEffectSpawn *arg0);
s32 ParticleEmitter_SpawnScreenColorQuad(BattleEffectSpawn *arg0);
s32 ParticleEmitter_SpawnTintEffect(BattleEffectSpawn *arg0);
s32 ParticleEmitter_EmitAtOwnerAnchors(BattleEffectSpawn *arg0);
void ParticleEmitter_TickAll(void);
void BattleAnimScript_CmdEnd(void);
void BattleAnimScript_CmdClearAnchorMode(void);
void BattleAnimScript_CmdNop(void);
void BattleAnimScript_CmdEndBlock(void);
void BattleAnimScript_CmdCallFunc(void);
void BattleAnimScript_CmdSwitchBranch(void);
void BattleAnimScript_CmdBranchCase(void);
void BattleAnimScript_CmdBreakBranch(void);
void BattleAnimScript_CmdSpawnModel(void);
void BattleAnimScript_CmdSpawnBillboard(void);
void BattleAnimScript_CmdSpawnOrtho(void);
void BattleAnimScript_CmdSpawnBackdropBlend(void);
void BattleAnimScript_CmdSpawnCameraOverlay(void);
void BattleAnimScript_CmdSpawnScreenQuad(void);
void BattleAnimScript_CmdSpawnModelTint(void);
void BattleAnimScript_CmdSpawnStageLightTint(void);
void BattleAnimScript_SelectShinyBranch(void);
void BattleAnimScript_CmdSelectVariant(void);
void BattleAnimScript_CmdSetSingleAnchorMode(void);
void BattleAnim_SetImpactPhaseOnly(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
void BattleAnim_TriggerDigMoundEvent(s32 arg0);
void BattleAnim_PruneOwnerPersistentEffects(ActivePokemon *arg0);
void BattleAnim_ReleaseOwnerEffectsExceptDig(ActivePokemon *arg0);
void BattleAnim_InitEffectCallbackSlots(void);
void BattleAnim_CleanupEffectCallbacks(s32 arg0);
S1_unk_D_86002F34_00C *BattleAnim_GetCameraContext(void); // PORT: the particle camera (was u32)
s32 BattleAnim_GetSecondaryOwnerSpecies(void);
void BattleAnim_SetEffectStateFlag(u32 arg0);
u32 BattleAnim_GetEffectStateFlag(void);
u32 BattleAnim_GetImpactPhaseFlag(void);
f32 BattleAnim_GetCurrentOwnerScale(void);
f32 BattleAnim_GetSecondaryOwnerScale(void);
f32 BattleAnim_GetTertiaryOwnerScale(void);
f32 BattleAnim_GetCurrentOwnerEventScale(void);
void BattleAnim_AddOwnerMoveAnchorOffset(ActivePokemon *arg0, Vec3f *pos);
void BattleAnim_GetSecondaryOwnerAnchorPos(void *position);
s32 BattleAnim_GetTertiaryOwnerHitAnchorPos(Vec3f *arg0);
void BattleAnim_AddOwnerEventAnchorOffset(ActivePokemon *arg0, Vec3f *pos);
void func_84109B9C(u8 *arg0);
s32 BattleStage_PrimaryLightCallback(s32 arg0, SceneDirectionalLight *arg1);
s32 BattleStage_SecondaryLightCallback(s32 arg0, SceneDirectionalLight *arg1);
s32 BattleStage_AmbientLightCallback(s32 arg0, u8 *node);
s32 BattleStage_GeoNoopCallback(u8 *arg0, s32 arg1);
s32 BattleStage_BeginSecondaryPassCallback(s32 arg0, s32 arg1);
s32 BattleStage_EndSecondaryPassCallback(s32 arg0, s32 arg1);
void BattleStage_DrawBackdrop(void);
void func_8410A600(void);
void BattleScene_UpdateDebugStepFrame(void);
s32 BattleScene_GeoEffectRenderCallback(s32 arg0, u8 *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_379E90.c
void func_8410A9D4_tail_void(void);
s32 func_8410AE34(s32 arg0, s32 arg1);
void BattleCam_EnableHorizontalSplit(void);
void BattleCam_EnableVerticalSplit(void);
void BattleCam_RefreshSplitViewports(void);
void BattleCam_ActivateSecondaryCamera(void);
void BattleCam_ActivatePrimaryCamera(void);
void BattleCam_AllocControllers(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1);
void BattleCam_ResetCameraPlanes(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1);
BattleCameraController *BattleCam_GetController(S1_unk_D_86002F34_00C *arg0);
void BattleCam_SetAnchorFromActorBone(ActivePokemon *arg0);
void BattleCam_ApproachWideOrbitEye(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, u8 *arg3);
void BattleCam_ApproachPresetOrbitEye(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, u8 *arg3);
void BattleCam_InitSendOutTrack(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2);
void BattleCam_ApproachElevatedOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, u8 *arg3);
void BattleCam_ApplyLiveAnchorPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2);
void BattleAnim_UpdateCameraHeightTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_RaiseEyeToTargetHeight(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_TrackActorWithDeadzone(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleAnim_AdjustCameraDistanceMild(BattleCameraController *arg0, f32 distance, s16 angle_x, s16 angle_y, u8 *origin, u8 *target);
void BattleAnim_AdjustCameraDistanceLowerBands(BattleCameraController *arg0, f32 distance, s16 angle_x, s16 angle_y, u8 *origin, u8 *target);
void BattleAnim_AdjustCameraDistanceStrong(BattleCameraController *arg0, f32 distance, s16 angle_x, s16 angle_y, u8 *origin, u8 *target);
void BattleAnim_AdjustCameraDistance(BattleCameraController *arg0, f32 distance, s16 pitch, s16 angle, u8 *from, u8 *to);
void BattleCam_UpdateOrbitAroundTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateOrbitUnlessCommand17(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_SetSpeciesCloseUpShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateArenaOverviewOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateOverShoulderPan(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitTurnStartFocus(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateTurnStartFocus(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_CaptureEyeToTargetAngles(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_PanTargetToNegativePi(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_CaptureAndOffsetRotationY(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_PanTargetToQuarterTurn(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_InitHorizontalSplitView(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_SetSplitSideEyePreset(S1_unk_D_86002F34_00C *arg0, f32 arg1);
void BattleAnim_ModelDispatch_162(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleAnim_ModelDispatch_163(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_InitBattleEndWideShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateBattleEndZoomOut(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_SetFixedArenaWideShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitLowArenaOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateLowArenaOrbit(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_InitHighArenaOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateHighArenaOrbit(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_InitEllipticArenaOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateEllipticArenaOrbit(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_SetArenaFixedCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitRecallHold(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitSingleActorPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitFaintPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitOverShoulderShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitBothActorsPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitLiveAnchorPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitFlyAscentHold(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitDigEmergeHold(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_InitRawOffsetPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateStandardTracking(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateFaintTracking(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateRecallTracking(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateRevealOrbit(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleCam_UpdateSurfTracking(u8 *arg0, ActivePokemon *arg1);
void BattleCam_InitVerticalSplitPreset(u8 *arg0, u8 *arg1);
void BattleCam_InitSplitSidePreset(u8 *arg0, ActivePokemon *arg1);
void BattleAnim_UpdateCameraFromInput(u8 *arg0, u8 *arg1);
void BattleCam_UpdateHitReaction(u8 *arg0, ActivePokemon *arg1);
void BattleCam_SyncTargetToEffect(S1_unk_D_86002F34_00C *arg0, s32 arg1);
void BattleCam_InitResetPositionPreset(u8 *arg0, ActivePokemon *arg1);
void BattleCam_UpdateHeightFollow(u8 *arg0, u8 *arg1);
void BattleCam_InitDigBurrowPreset(u8 *arg0, ActivePokemon *arg1);
void BattleAnim_UpdateBurrowCamera(u8 *arg0, ActivePokemon *arg1);
void BattleAnim_UpdateDigEmergeCamera(u8 *arg0, void *arg1);
void BattleAnim_InitArenaPresetCamera(u8 *arg0, void *arg1);
void func_8411123C(u8 *arg0, s32 arg1);
void BattleAnim_SetSubCameraStageSet(ActivePokemon *arg0, s32 arg1);
void BattleAnim_UpdateAudioProjections(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1);
void BattleAnim_RunCameraStageCallbacks(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1);
void BattleAnim_AllocateSideObjects(void);
void BattleAnim_FinishActorAction(ActivePokemon *arg0);
void BattleAnim_ClearActiveEffects(void);
void func_84111C1C_padding(void);
void BattleAnim_ClearEffectsAndFadeSfx(void);
void BattleAnim_ClearTransientEffects(void);
void BattleAnim_SetActorFrameWithVoice(ActivePokemon *arg0, s32 arg1);
void BattleAnim_SetActorEventFrame(ActivePokemon *arg0, s32 arg1);
void BattleAnim_ClearFinishedEventTrack(ActivePokemon *arg0);
s32 BattleAnim_IsEventTrackComplete(ActivePokemon *arg0);
void BattleAnim_PlaySleepingHitAnim(ActivePokemon *arg0);
void func_841120A4(ActivePokemon *arg0);
void BattleAnim_PlayRecordAlignedFrame(ActivePokemon *arg0, s32 arg1, s32 arg2);
void BattleAnim_ResumeActorAnimation(ActivePokemon *arg0);
void BattleAnim_StartSleepAnimation(ActivePokemon *arg0);
void BattleAnim_ApplySleepPose(ActivePokemon *arg0);
s32 BattleAnim_LoopFullSleepAnim(ActivePokemon *arg0);
void BattleAnim_ApplyFreezePose(ActivePokemon *arg0);
void func_8411259C(void);
void BattleAnim_RunObjectCallbacks(ActivePokemon *arg0);
void BattleAnim_ResetOpponentToIdle(ActivePokemon *arg0);
void BattleAnim_CopySpeciesMetrics(ActivePokemon *arg0);
void BattleAnim_LoadModelResource(ActivePokemon *arg0);
void BattleAnim_LoadInitialCueTable(ActivePokemon *arg0);
void BattleAnim_InitActorAfterimages(ActivePokemon *arg0);
void BattleAnim_AttachActorModel(ActivePokemon *arg0, S1_unk_D_86002F58_004_000 *arg1, s16 arg2);
void BattleAnim_InitActorDisplayModel(ActivePokemon *arg0, s16 arg1, void *arg2);
void BattleAnim_RefreshActorAfterimages(ActivePokemon *arg0);
void BattleAnim_ReloadModelCueTable(ActivePokemon *arg0);
void BattleAnim_LoadSpecialModel(ActivePokemon *arg0);
void BattleAnim_SyncBothSubstituteModels(void);
void BattleAnim_RestoreFromSubstitute(ActivePokemon *arg0);
void BattleAnim_RebuildSpeciesModel(ActivePokemon *arg0);
void BattleAnim_RequestSpeciesModelLoad(u8 *arg0, u16 arg1, Func80041FA0State arg2, s32 arg3);
void BattleAnim_LoadSpeciesTableRecords(ActivePokemon *arg0);
s32 BattleAnim_PollResourceListLoad(ActivePokemon *arg0);
s32 BattleAnim_TryCommitLoadedResources(ActivePokemon *arg0);
void BattleAnim_RequestBaseResourceList(s32 arg0);
void BattleAnim_RequestMoveResourceList(ActivePokemon *arg0);
void BattleAnim_RequestHitResourceList(ActivePokemon *arg0);
void BattleAnim_LoadSpeciesCameraPreset(ActivePokemon *arg0);
void BattleAnim_ClearStaleStatusEffects(ActivePokemon *arg0);
void func_841137F0(ActivePokemon *arg0);
void BattleAnim_LoopIdleAnimation(ActivePokemon *arg0);
void BattleAnim_LoopFlyingIdleAnimation(ActivePokemon *arg0);
void BattleAnim_HoldDiglettBurrowPose(ActivePokemon *arg0);
s32 BattleAnim_ApplyStatusOrStatePose(ActivePokemon *arg0);
void BattleAnim_EnterIdleState(ActivePokemon *arg0);
void BattleAnim_EnterMinimizedIdleState(ActivePokemon *arg0);
void BattleAnim_UpdateIdleLoop(ActivePokemon *arg0);
void BattleAnim_ResetActorToIdlePose(ActivePokemon *arg0);
void BattleAnim_RequestWeatherVfxResources(ActivePokemon *arg0);
void BattleAnim_ConfigureGuardedCategoryCamera(ActivePokemon *arg0);
void BattleAnim_TriggerMoveEffectAndSfx(ActivePokemon *arg0);
void BattleAnim_PlayMoveSfxOnly(ActivePokemon *arg0);
void BattleAnim_ConfigureMoveTransform(ActivePokemon *arg0);
void BattleAnim_StartMoveResourceLoad(ActivePokemon *arg0);
void BattleAnim_BeginMoveExecution(ActivePokemon *a);
void BattleAnim_UpdateMoveTimeline(ActivePokemon *arg0);
void BattleAnim_UpdateMoveExecution(ActivePokemon *arg0);
void BattleAnim_StartFlyCharge(ActivePokemon *arg0);
void BattleAnim_ConfigureFlyAscentRecord(ActivePokemon *arg0);
void BattleAnim_BeginFlyAscent(ActivePokemon *arg0);
void BattleAnim_UpdateFlyCharge(ActivePokemon *arg0);
void BattleAnim_StartDigCharge(ActivePokemon *arg0);
void BattleAnim_ConfigureDigBurrowRecord(ActivePokemon *arg0);
void BattleAnim_UpdateDigSinkDepth(ActivePokemon *arg0);
void BattleAnim_BeginDigBurrow(ActivePokemon *arg0);
void BattleAnim_UpdateBurrowTransition(ActivePokemon *arg0);
void BattleAnim_StartDigEmerge(ActivePokemon *arg0);
void BattleAnim_ConfigureDigEmergeRecord(ActivePokemon *arg0);
void BattleAnim_UpdateDigEmergeFinish(ActivePokemon *arg0);
void BattleAnim_BeginDigEmerge(ActivePokemon *arg0);
void BattleAnim_UpdateDigEmerge(ActivePokemon *arg0);
void BattleAnim_StartChargeMove(ActivePokemon *arg0);
void BattleAnim_ConfigureChargeMoveRecord(ActivePokemon *arg0);
void BattleAnim_BeginChargeMove(ActivePokemon *arg0);
void BattleAnim_UpdateChargeMove(ActivePokemon *arg0);
void BattleAnim_ConfigureBeatUpRecord(ActivePokemon *arg0);
void BattleAnim_StartBeatUpAllyLoad(ActivePokemon *arg0);
void BattleAnim_SwapBeatUpAllyModel(ActivePokemon *arg0);
void BattleAnim_BeginBeatUpAllyAnim(ActivePokemon *arg0);
void BattleAnim_UpdateBeatUpAllyAttack(ActivePokemon *arg0);
void BattleAnim_UpdateBeatUpSequence(ActivePokemon *arg0);
void BattleAnim_ConfigureConfusionHitRecord(ActivePokemon *arg0);
void BattleAnim_StartConfusionSelfHit(ActivePokemon *arg0);
void BattleAnim_BeginConfusionSelfHit(ActivePokemon *arg0);
void BattleAnim_UpdateConfusionHitFinish(ActivePokemon *arg0);
void BattleAnim_ConfigureAnimationCamera(ActivePokemon *arg0);
void BattleAnim_ComputeHitReactionDuration(ActivePokemon *arg0);
void BattleAnim_BeginMoveAnimation(ActivePokemon *arg0);
void BattleAnim_InitializeCategoryAction(ActivePokemon *arg0);
void BattleAnim_ShortenDurationOnKo(ActivePokemon *arg0);
void BattleAnim_CheckHitReactionEnd(ActivePokemon *arg0);
void BattleAnim_TriggerCriticalHitVfx(ActivePokemon *arg0);
void BattleAnim_UpdateMoveFramesAndCamera(ActivePokemon *arg0);
void BattleAnim_ApplyHitCameraShake(ActivePokemon *arg0);
void BattleAnim_PlayTargetHitCue(ActivePokemon *arg0);
void BattleAnim_PlayTargetHitAnimOnly(ActivePokemon *arg0);
void BattleAnim_TriggerLockOnHitCamera(ActivePokemon *arg0);
void BattleAnim_DispatchActionFeedback(ActivePokemon *arg0);
s32 BattleAnim_ShouldTriggerHitEffect(ActivePokemon *arg0);
void BattleAnim_UpdateUndergroundHitReaction(ActivePokemon *arg0);
void BattleAnim_UpdateFlyingHitReaction(ActivePokemon *arg0);
void BattleAnim_UpdateTimedMoveEvents(ActivePokemon *arg0);
void BattleAnim_UpdateFreezeHitReaction(ActivePokemon *arg0);
void BattleAnim_UpdateFreezeAfterSubBreak(ActivePokemon *a);
void BattleAnim_UpdateFrozenTargetHit(ActivePokemon *arg0);
void BattleAnim_UpdateThawOnHit(ActivePokemon *arg0);
void BattleAnim_UpdateSleepInflictHit(ActivePokemon *arg0);
void BattleAnim_UpdateMissedMoveTarget(ActivePokemon *arg0);
void BattleAnim_UpdateMissedMoveFrozenTarget(ActivePokemon *arg0);
void BattleAnim_UpdateMissedMoveSleepingTarget(ActivePokemon *arg0);
void BattleAnim_DispatchAnimationStart(ActivePokemon *arg0);
void BattleAnim_InitResidualEffectRow(ActivePokemon *arg0);
void BattleAnim_DispatchCategoryRecord(ActivePokemon *arg0);
void BattleAnim_RefreshCategoryCamera(ActivePokemon *arg0);
void BattleAnim_UpdateCategoryActionTimeline(ActivePokemon *arg0);
void BattleAnim_InitWeatherOrParalysisRow(ActivePokemon *arg0);
void BattleAnim_DispatchDelayedCategory(ActivePokemon *arg0);
void BattleAnim_WaitWeatherOrParalysisLoad(ActivePokemon *arg0);
void BattleAnim_UpdateWeatherOrParalysis(ActivePokemon *arg0);
void BattleAnim_InitWakeUpSequence(ActivePokemon *arg0);
void BattleAnim_UpdateModelEventSequence(ActivePokemon *arg0);
void BattleAnim_InitStatusCheckRow(ActivePokemon *arg0);
void BattleAnim_InitializeCategorySequence(ActivePokemon *arg0);
void BattleAnim_UpdateStatusCheckSequence(ActivePokemon *arg0);
void BattleAnim_InitConfusionCheckRow(ActivePokemon *arg0);
void BattleAnim_SetupConfusionCheckCamera(ActivePokemon *arg0);
void BattleAnim_UpdateConfusionCheck(ActivePokemon *arg0);
void BattleAnim_ClampFaintFinalFrame(ActivePokemon *arg0);
void BattleAnim_InitFaintTimingAndCamera(ActivePokemon *arg0);
void BattleAnim_InitFaintRow(ActivePokemon *arg0);
void BattleAnim_LoadFaintEffectResources(ActivePokemon *arg0);
void BattleAnim_StartFaintAnimation(ActivePokemon *arg0);
void BattleAnim_UpdateFaintSequence(ActivePokemon *arg0);
void BattleAnim_InitFaintedRecallRow(ActivePokemon *arg0);
void BattleAnim_UpdateFaintedRecall(ActivePokemon *arg0);
void BattleAnim_ResetPackedModelState(ActivePokemon *arg0);
void BattleAnim_PollModelReload(ActivePokemon *arg0);
void BattleAnim_FinishModelReload(ActivePokemon *arg0);
void BattleAnim_InitBeatUpModelRestore(ActivePokemon *arg0);
void BattleAnim_PollBeatUpModelRestore(ActivePokemon *arg0);
void BattleAnim_FinishBeatUpModelRestore(ActivePokemon *arg0);
void BattleAnim_InitSwitchOutRecallRow(ActivePokemon *arg0);
void BattleAnim_StartSwitchOutRecall(ActivePokemon *arg0);
void BattleAnim_FinishSwitchOutRecall(ActivePokemon *arg0);
void BattleAnim_UpdateModelSwapRoar(ActivePokemon *arg0);
void BattleAnim_RequestTransformModelLoad(ActivePokemon *arg0);
void BattleAnim_PollTransformModelLoad(ActivePokemon *arg0);
void BattleAnim_LoadTransformMoveParams(ActivePokemon *arg0);
void BattleAnim_InitTransformMoveRow(ActivePokemon *arg0);
void BattleAnim_StartTransformMove(ActivePokemon *arg0);
void BattleAnim_UpdateTransformCast(ActivePokemon *arg0);
void BattleAnim_UpdateTransformSequence(ActivePokemon *arg0);
void BattleAnim_StartSubstituteCreate(ActivePokemon *arg0);
void BattleAnim_UpdateSubstituteCreate(ActivePokemon *arg0);
void BattleAnim_InitSubstituteBreakRow(ActivePokemon *arg0);
void BattleAnim_StartSubstituteBreak(ActivePokemon *arg0);
void BattleAnim_UpdateSubstituteBreak(ActivePokemon *arg0);
void BattleAnim_SyncForcedSwitchSpecies(ActivePokemon *arg0);
void BattleAnim_InitForcedSwitchInRow(ActivePokemon *arg0);
void BattleAnim_PollForcedSwitchInLoad(ActivePokemon *arg0);
void BattleAnim_UpdateForcedSwitchIn(ActivePokemon *arg0);
void BattleAnim_SyncSendOutSpecies(ActivePokemon *arg0);
void BattleAnim_InitializePackedModelState(ActivePokemon *arg0);
void BattleAnim_PollSendOutModelLoad(ActivePokemon *arg0);
void BattleAnim_UpdateCategoryCameraSequence(ActivePokemon *arg0);
void BattleAnim_InitIntroSendOutRow(ActivePokemon *arg0);
void BattleAnim_StartIntroFirstMonReveal(ActivePokemon *arg0);
void BattleAnim_UpdateSideTrackViewportTransition(ActivePokemon *arg0);
void BattleAnim_InitIntroDualBallRow(ActivePokemon *arg0);
void BattleAnim_StartIntroDualBallThrow(ActivePokemon *arg0);
void BattleAnim_UpdateIntroDualBallThrow(ActivePokemon *arg0);
void BattleAnim_InitTrack5SendOutRow(ActivePokemon *arg0);
void BattleAnim_StartTrack5FirstMonReveal(ActivePokemon *arg0);
void BattleAnim_UpdateSideViewportTransition(ActivePokemon *arg0);
void BattleAnim_InitTrack5IntroBallRow(ActivePokemon *arg0);
void BattleAnim_WaitTrack5IntroBallLoad(ActivePokemon *arg0);
void BattleAnim_UpdateTimedEffectSequence(ActivePokemon *arg0);
void BattleAnim_Dispatch_204(ActivePokemon *arg0);
void BattleAnim_Dispatch_205(ActivePokemon *arg0);
void BattleAnim_Dispatch_211(ActivePokemon *arg0);
void BattleAnim_UpdateVictoryCamera(ActivePokemon *arg0);
void BattleAnim_InitIdleRoarRow(ActivePokemon *arg0);
void BattleAnim_UpdateIdleRoar(ActivePokemon *arg0);
void BattleAnim_InitDebugAnimPlaybackRow(ActivePokemon *arg0);
void BattleAnim_UpdateDebugAnimPlayback(ActivePokemon *arg0);
void BattleAnim_SelectIntroCameraTrack(void);
void BattleAnim_InitializeActorFromSide(ActivePokemon *arg0);
void BattleAnim_InitializeBattleActors(void);
void BattleAnim_UpdateActorsNormal(void);
void BattleAnim_UpdateBothSideCallbacks(void);
void BattleThumbnail_AllocateContexts(void);
void func_8411F688(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1);
void func_8411F710(void);
void func_8411F718(void);
s32 BattleAnim_DispatchDebugDraw(void);
s32 BattleDispatch_GetSideByActor(ActivePokemon *arg0);
s32 BattleDispatch_IsSideFlying(s32 arg0);
s32 BattleDispatch_IsSideUnderground(s32 arg0);
s32 BattleDispatch_IsSideFrozen(s32 arg0);
s32 BattleDispatch_IsSideSleeping(s32 arg0);
s32 BattleDispatch_IsSideFainted(s32 arg0);
void BattleDispatch_StartIdleCameraShot(s32 arg0, s32 arg1);
void BattleDispatch_StartArenaOverview(s32 arg0, s32 arg1);
void BattleDispatch_StartTurnFocus(s32 arg0, s32 arg1);
void BattleDispatch_StartDigEmerge(s32 arg0, s32 arg1);
void func_8411FB2C_padding(void);
void BattleDispatch_StartConfusionHit(s32 arg0, s32 arg1);
void BattleDispatch_StartStatusFocus(s32 arg0, s32 arg1);
void BattleDispatch_StartHitReaction(s32 arg0, s32 arg1);
void BattleDispatch_StartFaintSequence(s32 arg0, s32 arg1);
void BattleDispatch_StartWakeUpSequence(s32 arg0, s32 arg1);
void BattleDispatch_StartModelRestore(s32 arg0, s32 arg1);
void BattleDispatch_StartModelReload(s32 arg0, s32 arg1);
void BattleDispatch_StartDualSendOut(s32 arg0, s32 arg1);
void BattleDispatch_StartSwitchIn(s32 arg0, s32 arg1);
void BattleDispatch_StartForcedSwitchIn(s32 arg0, s32 arg1);
void BattleDispatch_StartRecallSwitchOut(s32 arg0, s32 arg1);
void BattleDispatch_StartConfusionAnim(s32 arg0, s32 arg1);
void BattleDispatch_StartResidualEffect(s32 arg0, s32 arg1);
void BattleDispatch_StartSubstituteMove(s32 arg0, s32 arg1);
void BattleDispatch_StartTransformMove(s32 arg0, s32 arg1);
void BattleDispatch_StartSubstituteBreak(s32 arg0, s32 arg1);
void BattleDispatch_StartWeatherOrParalysis(s32 arg0, s32 arg1);
s32 BattleSnapshot_ConsumeTrigger(void);
void BattleSnapshot_SetCommand(u8 arg0, u16 arg1, u8 arg2);
void BattleSnapshot_TickDuration(void);
void BattleDispatch_ProcessSnapshotCommand(void);
f32 * BattleAnim_Vec3fCopy(f32 *arg0, f32 *arg1);
s16 * BattleAnim_Vec3sCopy(s16 *arg0, s16 *arg1);
void BattleAnim_ResetActorAndCameraUp(ActivePokemon *arg0);
void BattleAnim_InitActorFromActionFlags(ActivePokemon *arg0);
void BattleAnim_PrepareArenaActorsForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleAnim_ShowActorAfterimages(ActivePokemon *arg0);
void BattleAnim_InitFlyAscentMotion(ActivePokemon *arg0);
void BattleAnim_UpdateFlyAscentMotion(ActivePokemon *arg0);
void BattleAnim_InitSubmissionSpin(ActivePokemon *arg0);
void BattleAnim_UpdateStagedTurn(ActivePokemon *arg0);
void BattleAnim_InitRapidSpinMotion(ActivePokemon *arg0);
void BattleAnim_UpdateRapidSpinMotion(ActivePokemon *arg0);
void BattleAnim_InitFaceAwayTurn(ActivePokemon *arg0);
void BattleAnim_UpdateFaceAwayTurn(ActivePokemon *arg0);
void BattleAnim_InitDigSpinMotion(ActivePokemon *arg0);
void BattleAnim_UpdateDigSpinMotion(ActivePokemon *arg0);
void BattleAnim_InitAgilityOscillation(ActivePokemon *arg0);
void BattleAnim_UpdateWideOscillation(ActivePokemon *arg0);
void BattleAnim_InitSeismicTossFlip(ActivePokemon *arg0);
void BattleAnim_UpdateSeismicTossFlip(ActivePokemon *arg0);
void BattleAnim_InitDoubleTeamClones(ActivePokemon *arg0);
void BattleAnim_UpdateDoubleTeamClones(ActivePokemon *arg0);
void BattleAnim_InitFaintAttackClones(ActivePokemon *arg0);
void BattleAnim_UpdateFaintAttackClones(ActivePokemon *arg0);
void func_84122990(ActivePokemon *arg0);
void BattleAnim_UpdateMinimizeShrink(ActivePokemon *arg0);
void BattleAnim_InitSurfTerrainRide(ActivePokemon *arg0);
void BattleAnim_UpdateTerrainPose(ActivePokemon *arg0);
void BattleAnim_InitMeditateStretch(ActivePokemon *arg0);
void BattleAnim_UpdateMeditateStretch(ActivePokemon *arg0);
void BattleAnim_InitBellyDrumBounce(ActivePokemon *arg0);
void BattleAnim_InitWaterfallClimb(ActivePokemon *arg0);
void BattleAnim_UpdateWaterfallClimb(ActivePokemon *arg0);
void BattleAnim_InitSignedRotatedMotion(ActivePokemon *arg0);
void BattleAnim_UpdateSignedRotatedMotion(ActivePokemon *arg0);
void BattleAnim_InitRotatedMotion(ActivePokemon *arg0);
void BattleAnim_UpdateRotatedMotion(ActivePokemon *arg0);
void BattleAnim_InitAuxiliaryGravityMotion(ActivePokemon *arg0);
void BattleAnim_UpdateAuxiliaryGravityMotion(ActivePokemon *arg0);
void BattleAnim_InitSquishHitReaction(ActivePokemon *arg0);
void BattleAnim_UpdateSquishHitReaction(ActivePokemon *arg0);
void func_84123914(ActivePokemon *arg0);
void BattleAnim_UpdateWithdrawShrink(ActivePokemon *arg0);
void func_841239E0(ActivePokemon *arg0);
void BattleAnim_InitRolloutHitReaction(ActivePokemon *arg0);
void BattleAnim_UpdateRolloutHitReaction(ActivePokemon *arg0);
void BattleAnim_InitParalysisShiver(ActivePokemon *arg0);
void BattleAnim_UpdateTimedOscillation(ActivePokemon *arg0);
void BattleAnim_InitDestinyBondStretch(ActivePokemon *arg0);
void BattleAnim_UpdateDestinyBondStretch(ActivePokemon *arg0);
void BattleAnim_InitMovementByType(ActivePokemon *arg0, s32 arg1);
void BattleAnim_UpdateMovementByType(ActivePokemon *arg0, s32 arg1);
void func_841242C0(void);
void func_841242C8(ActivePokemon *arg0);
void func_841242D0(ActivePokemon *arg0);
void BattleDebug_DispatchActorMode(void);
void Battle_ApplyAccuracyEvasionStages(u8 *accuracy, u8 accuracy_stage, u8 evasion_stage);
u8 BattleDamage_ComputeFlailReversalPower(u16 numerator, u16 denominator);
void BattleSnapshot_BuildUserActionFailHeader(u8 arg0);
void BattleSnapshot_BuildDestinyBondKoHeader(u8 arg0);
void BattleSnapshot_AppendEffectivenessMessage(u8 arg0);
void BattleSnapshot_AppendEndureOrBandMessage(u8 arg0);
void BattleSnapshot_AppendSubstituteHitMessage(u8 arg0);
void BattleSnapshot_QueueSubstituteBreak(u8 arg0);
void BattleSnapshot_UpdateCurrentHitResult(void);
void BattleSnapshot_BuildTurnStartHeader(u8 arg0);
void BattleSnapshot_BuildSwitchOutHeader(u8 arg0);
void BattleSnapshot_BuildSwitchInHeader(u8 arg0, s32 arg1, s32 arg2);
void Battle_SeedRandomByteBuffer(u32 seed);
u8 BattleRng_NextByte(void);
u8 BattleRng_GetBufferByte(u8 arg0);
u8 BattleRng_GetBufferIndex(void);
s32 BattleItem_IsConsumableHeldItem(u8 arg0);
u8 BattleUtil_SwapByteNibbles(u8 arg0);
s32 BattleDamage_ShouldUseModifiedStats(u8 arg0);
void BattleCommand_RestartForCalledMove(void);
void BattleCommand_SeekBackwardToOpcode(u8 arg0);
void BattleCommand_TerminateStream(void);
void BattleStats_ApplyInverseStageMultiplier(u8 *arg0, u16 arg1, u8 arg2);
void BattleStats_RecalculateSingleStat(u8 arg0, u8 arg1);
void BattleItem_TryCureConfusion(u8 arg0);
s32 BattleStats_IsBlockedByMist(u8 arg0);
s32 BattleStats_CanApplyTargetStageChange(u8 arg0, u8 arg1);
void BattleStats_ApplyGuardedStageChange(u8 side, u8 stat, u8 amount, u8 lower);
void BattleStats_ApplyUnguardedStageChange(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
s32 BattleParty_CountAliveInRange(u8 arg0, u8 arg1, u8 arg2);
s32 BattleParty_CountActiveTrainerAlive(u8 arg0); // PORT: returns v0 (BattleParty_CountAliveInRange)
s32 BattleTurn_IsActingFirst(void);
s32 BattleMon_FindMoveSlotOneBased(u8 arg0, u8 arg1);
s32 BattleMove_IsSleepTalkEffectExcluded(u8 move);
void BattleMove_ClearMultiTurnState(u8 arg0);
s32 BattleMove_IsLockedInMultiTurn(u8 arg0);
void BattleTurn_AbortMoveExecution(void);
void BattleDamage_PrepareConfusionSelfHit(void);
void BattleMove_PrepareActiveMoveStream(void);
void BattleTurn_ApplyConfusionSelfDamage(void);
void BattleMon_ClearBothInfatuation(void);
void BattleSnapshot_QueueMoveNoEffect(u8 arg0, u8 arg1, u8 arg2);
void BattleSnapshot_QueueMoveMissed(u8 arg0, u8 arg1, u8 arg2);
void BattleMove_ResolveSelectedMoves(void);
s32 BattleDamage_CalcHiddenPowerPower(u16 dvs);
s32 BattleDamage_CalcHiddenPowerType(u16 arg0);
s32 BattleParty_HasAliveMonWithStatus(u8 arg0, u16 arg1);
s32 BattleDialogue_CanComSpeak(u8 a);
void BattleTurn_CheckMoveStatus(void);
void BattleMove_AnnounceUse(void);
void BattleMove_DeductActiveMovePp(void);
void BattleDamage_RollCriticalHit(void);
void BattleDamage_PrepareAttackDefense(void);
void BattleDamage_ApplyTypeAndWeather(void);
void BattleMove_MarkMissed(void);
s32 BattleMove_IsBlockedBySemiInvulnerable(void);
s32 BattleMove_IsThunderInRain(void);
void BattleMove_ApplyAccuracyModifiers(void);
void BattleMove_CheckHitAccuracy(void);
void BattleEffect_HandleMoveFailure(void);
void BattleEffect_AccumulateBideDamage(void);
void BattleDamage_ApplyDamageToTarget(void);
void BattleDamage_ResetCritFlag(void);
void BattleEffect_CheckTargetFaintAndDestinyBond(void);
void BattleEffect_BuildTargetRage(void);
void BattleEffect_ApplySecondaryPoison(void);
void BattleEffect_ApplySleep(void);
void BattleEffect_ApplyHpDrain(void);
void BattleEffect_ApplyDreamEaterDrain(void);
void BattleEffect_ApplySecondaryBurn(void);
void BattleEffect_ApplySecondaryFreeze(void);
void BattleEffect_ApplySecondaryParalyze(void);
void BattleEffect_ApplyBoomSelfKo(void);
void BattleEffect_ApplyMirrorMove(void);
void func_84129B60_padding1(void);
s32 BattleEffect_HasValidConversionMove(void);
void BattleEffect_ApplyConversion(void);
void BattleEffect_ApplyHaze(void);
void BattleEffect_UpdateOrUnleashBide(void);
void BattleEffect_StartBide(void);
s32 BattleEffect_CanForceSwitchOut(u8 arg0);
void BattleEffect_ForceSwitchOut(void);
void BattleEffect_AdvanceMultiHitLoop(void);
void BattleEffect_ApplyFlinch(void);
void BattleEffect_ApplyOneHitKo(void);
void BattleEffect_ApplyRecoilDamage(void);
void BattleEffect_ApplyMist(void);
void BattleEffect_ApplyFocusEnergy(void);
void BattleEffect_ApplyConfusion(void);
void BattleEffect_ApplySecondaryConfusion(void);
void BattleEffect_ApplyRecoveryOrRest(void);
void BattleEffect_ApplyTransform(void);
void BattleEffect_ApplyScreen(void);
void BattleEffect_ApplyPoisonOrToxic(void);
void BattleEffect_ApplyParalyze(void);
void BattleEffect_ApplySubstitute(void);
s32 BattleEffect_CanMimicTargetMove(void);
void BattleEffect_ApplyMimic(void);
s32 BattleEffect_IsMetronomeMoveExcluded(u8 arg0);
void BattleEffect_ApplyMetronome(void);
void BattleEffect_ApplyLeechSeed(void);
void BattleEffect_ApplySplash(void);
void BattleEffect_ApplyDisable(void);
void BattleEffect_ApplyTwoTurnCharge(void);
void BattleCommand_CheckChargeTurn(void);
void BattleCommand_ApplyTrapTarget(void);
void BattleCommand_StartRampage(void);
void BattleCommand_CheckRampage(void);
void BattleDamage_ApplySpecialFormula(void);
void BattleCommand_Counter(void);
void BattleEffect_ApplyEncore(void);
void BattleEffect_ApplyPainSplit(void);
void BattleCommand_CheckSnoreSleep(void);
s32 BattleEffect_IsConversion2TypeValid(u8 arg0, u8 arg1);
void BattleCommand_Conversion2(void);
void BattleCommand_LockOn(void);
void BattleCommand_Sketch(void);
void BattleCommand_DefrostOpponent(void);
s32 BattleMove_HasSleepTalkChoice(void);
s32 BattleMove_IsSleepTalkSlotEligible(u8 slot);
void BattleCommand_SleepTalk(void);
void BattleCommand_DestinyBond(void);
void BattleCommand_Spite(void);
void BattleCommand_FalseSwipe(void);
void BattleEffect_ClearPartyStatus(void);
void BattleCommand_ApplyHeldFlinch(void);
void BattleCommand_ScaleTripleKickDamage(void);
void BattleCommand_IncrementKickCounter(void);
void BattleCommand_Thief(void);
void BattleCommand_ApplyMeanLook(void);
void BattleCommand_Nightmare(void);
void BattleCommand_NoOp074(void);
void BattleCommand_Curse(void);
s32 BattleEffect_RollProtectChance(void);
void BattleCommand_Protect(void);
void BattleCommand_Spikes(void);
void BattleCommand_Foresight(void);
void BattleCommand_PerishSong(void);
void BattleCommand_StartSandstorm(void);
void BattleCommand_Endure(void);
void BattleCommand_CheckRollout(void);
void BattleCommand_RolloutPower(void);
void BattleCommand_NoOp084(void);
void BattleAnim_Table_84186004_000(void);
s32 BattleEffect_CanApplyAttract(void);
void BattleCommand_Attract(void);
void BattleCommand_ReturnPower(void);
void BattleEffect_ApplyPresent(void);
void BattleDamage_AccumulateBaseDamage(void);
void BattleCommand_FrustrationPower(void);
void BattleCommand_Safeguard(void);
void BattleCommand_CheckSafeguard(void);
void BattleCommand_MagnitudePower(void);
void BattleCommand_BatonPass(void);
void BattleCommand_PursuitDouble(void);
void BattleCommand_ClearHazards(void);
void BattleEffect_HealByWeather(void);
void BattleCommand_MorningSun(void);
void BattleCommand_Synthesis(void);
void BattleCommand_Moonlight(void);
void BattleCommand_HiddenPower(void);
void BattleCommand_StartRain(void);
void BattleCommand_StartSun(void);
void BattleCommand_EmitStatUpMessage(void);
void BattleCommand_EmitStatDownMessage(void);
void BattleCommand_ReportStatUpFailure(void);
void BattleCommand_ReportStatDownFailure(void);
void BattleCommand_RollEffectChance(void);
void BattleCommand_SwapAttackerDefender(void);
void BattleCommand_ApplyGuaranteedFlinch(void);
void BattleCommand_BellyDrum(void);
void BattleCommand_PsychUp(void);
void BattleCommand_DoubleFlyingDamage(void);
void BattleCommand_DoubleUndergroundDamage(void);
void BattleCommand_MirrorCoat(void);
void BattleCommand_CheckFutureSight(void);
void BattleCommand_FutureSight(void);
void BattleCommand_DoubleMinimizeDamage(void);
void BattleCommand_SkipSunCharge(void);
void BattleCommand_ThunderAccuracy(void);
void BattleCommand_Teleport(void);
void BattleCommand_BeatUp(void);
void BattleCommand_ScaleRageDamage(void);
void BattleCommand_CheckFixedDmgImmunity(void);
void BattleCommand_AllStatsUp(void);
void BattleCommand_EmitBideImpact(void);
void BattleCommand_BeatUpFailText(void);
void BattleCommand_ZeroDamageOnMiss(void);
void BattleCommand_ApplyTriAttackStatus(void);
void BattleCommand_SyncFirstHitEff(void);
void BattleCommand_SetDefenseCurlFlag(void);
void BattleCommand_EmitMoveUseAnim(void);
void BattleCommand_EmitTripleKickAnim(void);
void BattleCommand_EmitMultiHitImpact(void);
void BattleCommand_EmitTrappingImpact(void);
void BattleCommand_EmitSelfStatUpAnim(void);
void BattleCommand_EmitSecondaryStatDown(void);
void BattleCommand_RunSequence(void);
void Battle_ProcessBerserkGene(void);
s32 Battle_ApplyResidualStatusDamage(u8 side);
s32 Battle_CompareMovePriority(void);
s32 Battle_CompareSpeedOrder(void);
s32 Battle_SelectTurnOrder(void);
void Battle_CheckActiveFaints(void);
void Battle_ResolveFutureSight(void);
void Battle_StepWeatherEffects(void);
void Battle_ApplyTrappingDamage(void);
void Battle_StepPerishSongCounters(void);
void Battle_ProcessLeftoversHealing(void);
void Battle_ProcessPpRestoringHeldItems(void);
void Battle_RollFreezeThaw(void);
void Battle_StepSafeguardTimers(void);
void Battle_StepScreenTimers(void);
void func_841330B4(void);
void Battle_ProcessLowHpHeldItems(void);
void Battle_StepEncoreTimers(void);
s32 Battle_TriggerPursuitOnSwitch(u8 arg0);
void Battle_ProcessEndOfTurnEffects(void);
void Battle_ApplyForcedSwitchIn(u8 arg0, u8 arg1);
void Battle_ExecuteManualSwitch(u8 arg0);
s32 Battle_CanSelectTurnAction(u8 arg0);
u8 Battle_GetTurnChoicePromptMode(u8 arg0);
void Battle_ResetTeamTurnState(u8 arg0);
void Battle_InitPartnerSplitFlags(void);
void Battle_InitializeBattleState(void);
void Battle_ExecuteTurnActions(void);
void BattleThread_MainLoop(void *arg0);
void BattleThread_Create(void);
void BattleThread_Start(void);
void BattleThread_Destroy(void);
s32 BattleThread_WaitSyncMessage(void);
void BattleThread_SendSyncMessage(OSMesg arg0);
s32 Battle_RoundFloatHalfUp(f32 arg0);
s32 BattleSnapshot_StepDelayTimer(u16 arg0, s16 *arg1, u16 *arg2);
s32 BattleSnapshot_GetCurrentCommand(void);
void BattleSnapshot_BuildPrevHeader(u8 arg0, u8 arg1);
void BattleSnapshot_SetBookmarkedHitResult(u8 arg0, u8 arg1);
void BattleSnapshot_OrPrevAnimFlags(u8 arg0);
void BattleSnapshot_OrBookmarkedAnimFlags(u8 arg0, u8 arg1);
void BattleSnapshot_SetSideFlags(u8 *arg0, u8 arg1, u8 arg2);
void BattleSnapshot_ClearSideFlags(u8 *arg0, u8 arg1, u8 arg2);
void BattleSnapshot_SetPrevAnimParams(u8 arg0, u8 arg1);
void BattleSnapshot_SetBookmarkedAnimParams(u8 arg0, u8 arg1, u8 arg2);
void BattleSnapshot_SetPrevPartyMember(u8 arg0, u8 arg1);
void BattleSnapshot_SetPrevSideAppearance(u8 arg0);
void func_841352DC_padding1(void);
void func_841352DC_padding2(void);
void BattleHud_SlideOutSidePanels(u8 arg0);
s32 BattleSnapshot_AreSideChangesDone(void);
s32 BattleSnapshot_IsDialogueWaitDone(void);
void BattleSnapshot_CheckSwitchInReset(u8 *arg0);
void Battle_StartExitFadeOut(u8 arg0);
void BattleSnapshot_TryDequeueNext(void);
void BattleSnapshot_UpdatePump(void);
void BattleSnapshot_AppendBookmarkedText(u8 arg0, u16 arg1);
void BattleSnapshot_SetCurrentDialogue(u8 arg0, s16 arg1, u16 arg2, u16 arg3);
void BattleSnapshot_SetPrevDialogue(u8 arg0, s16 arg1, u16 arg2, u16 arg3);
s32 BattleDialogue_CompareEntries(u8 *arg0, u8 *arg1);
s32 BattleDialogue_MatchSubParam(u8 arg0, u8 arg1, u8 arg2);
u8 * BattleDialogue_SelectEntry(u8 arg0, u8 arg1, u8 arg2);
s32 BattleDialogue_RollFrequency(u8 *arg0);
s32 BattleSnapshot_TryQueueBookmarkedDialogue(u8 arg0, u8 arg1, s16 arg2, u16 arg3, u8 arg4, u8 arg5);
s32 BattleDialogue_HasEventRule(u8 arg0, u8 arg1);
void BattleDialogue_ClearArmedEvents(u8 arg0);
void BattleDialogue_RegisterDefaultEntries(u8 arg0);
void BattleDialogue_InitAllSides(void);
void BattleSnapshot_SetBookmarkedTextMeta(u8 arg0, u8 arg1, s16 arg2);
void BattleSnapshot_SetBookmarkedSideStatus(u8 arg0, u8 arg1, s32 arg2, u16 arg3);
void BattleSnapshot_AdvanceWriteSlot(void);
void BattleSnapshot_ClearBookmarks(void);
void BattleSnapshot_AdvanceSideChanges(void);
void func_84137404(u8 arg0, u16 arg1);
void BattleAnnouncer_FlushTextBlock(void *arg0);
void BattleHud_ShowTrainerDialogue(void *arg0);
void BattleHud_HideTrainerDialogue(void);
void BattleHud_ShowBattleText(void *arg0);
s32 BattleHud_HideBattleText(void);
void BattleSnapshot_UpdateDisplay(void);
void BattleSnapshot_ApplySideChanges(u8 *arg0);
void BattleSnapshot_FlushAllImmediate(void);
void BattleSnapshot_ClearFrameFlags(void);
void BattleHud_RestoreBattleHpBox(u8 arg0);
void BattleSnapshot_FlushAndWait(void);
void BattleHud_ShowSelectionMenu(u8 arg0);
void BattleHud_SlideOutBattleHpBox(u8 arg0);
void BattleReplay_RecordChoice(u8 arg0, u8 arg1);
void func_84138658(void);
s32 BattleSelection_IsAllowedPartnerSlot(u8 arg0, u8 arg1);
void BattleSelection_CloseMoveInspect(u8 arg0);
void BattleSelection_ShowDualRosterOverlay(u8 arg0);
void BattleSelection_ShowPartyMonDetail(u8 arg0, u8 arg1, s8 arg2, u8 arg3);
void BattleSelection_ShowCoopMonDetail(u8 arg0, u8 arg1, u8 arg2);
void BattleSelection_CloseRosterInspect(u8 arg0, volatile u8 arg1);
void BattleSelection_CloseDualRosterInspect(u8 arg0);
void BattleSelection_HandleRosterInput(s32 arg0);
void BattleSelection_HandleConfirmedInput(u8 arg0);
void BattleSelection_UpdateHumanInput(s32 arg0);
void BattleSelection_UpdateComDriver(s32 arg0);
void BattleSelection_AutoResolveTimeout(u8 arg0);
void BattleSelection_UpdateReplayDriver(u8 arg0);
void BattleSelection_UpdateAllSides(void);
void Battle_JudgeTimeUpWinner(void);
void Battle_RenderBlankFallback(void);
void Battle_UpdatePhase(void);
u8 * BattleSnapshot_GetActiveTextBlock(void);
u8 * BattleSnapshot_GetActiveDialogue(void);
void Battle_MainLoop(void);
void Battle_InitActiveMonFromParty(u8 *arg0, u8 *arg1);
void BattleSelection_InitSideStates(void);
void BattleSnapshot_InitializeBuffer(void);
u8 Battle_Entry(s32 arg0, u8 *arg1);
void BattleUi_SetFillColor(u16 arg0, u16 arg1, u16 arg2, u16 arg3);
void BattleUi_SetEnvColor(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
void BattleUi_LoadHudTextures(u8 arg0);
void BattleUi_LoadHudTextBanks(u8 arg0);
void func_8413E8DC(void);
void BattleUi_LoadBorderTexture(void);
void BattleUi_DrawTexturedBorder(s16 x, s16 y, u16 width, u16 height);
void BattleUi_LoadPanelBgTexture(void);
void BattleUi_DrawPanelBackground(s16 arg0, s16 arg1, u16 arg2, u16 arg3);
void BattleUi_LoadCommandButtonTexture(void);
void BattleUi_DrawCommandButton(s16 arg0, s16 arg1);
void BattleUi_LoadMoveButtonTexture(void);
void BattleUi_DrawMoveButton(s16 arg0, s16 arg1);
void BattleUi_LoadDigitSheetTexture(void);
void BattleUi_DrawControllerButtonIcon(s16 arg0, s16 arg1, u16 arg3);
void BattleUi_DrawHoldRHintIcon(s16 arg0, s16 arg1);
void BattleUi_DrawMoveHintIcon(s16 arg0, s16 arg1);
void BattleUi_DrawRosterHintIcon(s16 arg0, s16 arg1);
void BattleUi_DrawTimerLabelIcon(s16 arg0, s16 arg1);
void BattleUi_DrawTimerColonIcon(s16 arg0, s16 arg1);
void BattleUi_LoadHpBarTexture(void);
void BattleUi_SetHpBarPrimColor(u16 arg0, u16 arg1);
void BattleUi_LoadHpLabelTexture(void);
void BattleUi_DrawHpLabel(s16 arg0, s16 arg1);
void BattleUi_LoadHandCursorTexture(void);
void BattleUi_DrawHandCursor(s16 arg0, s16 arg1);
void BattleUi_DrawHealthyPokeBallIcon(s16 arg0, s16 arg1);
void BattleUi_DrawFaintedPokeBallIcon(s16 arg0, s16 arg1);
void BattleUi_DrawWipeMaskBorder(void *arg0);
void BattleUi_DrawIrisWipe(void *arg0);
void BattleUi_DrawHorizontalCurtainWipe(void *arg0);
void BattleUi_DrawVerticalCurtainWipe(void *arg0);
void BattleUi_DrawScreenWipeWidget(void *arg0);
void BattleUi_DrawEndBannerLoop(void *arg0);
void BattleUi_DrawEndBannerWidget(void *arg0);
void BattleUi_DrawPortraitWidget(void *arg0);
void BattleUi_DrawPokeBallRowWidget(u8 *arg0);
void BattleUi_DrawFaintedStaticWidget(void *arg0);
void BattleUi_DrawPanelBgWidget(void *arg0);
void BattleUi_DrawBorderWidget(void *arg0);
void BattleUi_DrawCommandButtonWidget(void *arg0);
void BattleUi_DrawSmallRosterButtons(u8 *arg0);
void BattleUi_DrawFullRosterButtons(void *arg0);
void BattleUi_DrawMonDetailButtonIcon(u8 *arg0);
void BattleUi_DrawButtonIconsWidget(void *arg0);
void BattleUi_DrawHpLabelWidget(void *arg0);
void BattleUi_DrawHpBarWidget(u8 *arg0);
void BattleUi_DrawStatusBadgeWidget(u8 *state);
void BattleUi_DrawQuitCursorWidget(void *arg0);
void BattleUi_DrawReplayBadgeWidget(void *arg0);
void BattleUi_DrawDemoLogoWidget(void *arg0);
void BattleUi_DrawActiveHpBoxNumbers(u8 *arg0);
void BattleUi_DrawMoveMenuPpNumbers(u8 *arg0);
void BattleUi_DrawMoveDetailNumbers(u8 *arg0);
void BattlePanel_DrawPartyLevelHpColumns(u8 *state);
void BattlePanel_DrawSelectedLevelHpAndPp(u8 *state);
void BattleUi_DrawMatchTimerNumbers(void *arg0);
void BattleUi_DrawTurnTimerNumbers(void *arg0);
void BattleUi_DrawNumbersWidget(u8 *arg0);
void BattleUi_DrawNameLabel(u16 x, u16 y, u8 kind, u16 id, char *name);
void BattleUi_DrawTrainerNameText(void *arg0);
void BattleUi_DrawActiveMonNameText(void *arg0);
void BattleUi_DrawNameRow(void *row);
void BattleUi_DrawChoiceErrorText(void *arg0);
void BattleUi_DrawBattleText(void *arg0);
void BattleUi_DrawTrainerDialogueText(void *arg0);
void BattleUi_DrawDemoNoControllerMarquee(void *arg0);
void BattleUi_DrawTextWidget(void *arg0);
void BattlePanel_DrawVerticalBorders(u8 *state);
void BattlePanel_DrawColumnAndRowBorders(u8 *state);
void BattlePanel_DrawGridBorders(u8 *state);
void BattleUi_DrawPanelDividersWidget(void *arg0);
void BattleUi_DrawTrainerPortraitWidget(void *arg0);
void func_84145B24(void);
void BattleUi_DrawWidgetClearRects(void *arg0);
void BattleUi_InitNameplateLayout(u8 *arg0);
void BattleUi_InitHpBoxLayout(u8 *arg0);
void BattleUi_InitPortraitLayout(u8 *arg0);
void BattleUi_InitPokeBallRowLayout(u8 *arg0);
void BattleUi_InitCommandButtonLayout(u8 *arg0, u8 arg1);
void BattleUi_InitMoveMenuLayout(u8 *arg0);
void BattleUi_InitMoveDetailLayout(u8 *arg0);
void BattleUi_InitSmallRosterLayout(u8 *arg0);
void BattleUi_InitFullRosterLayout(void *arg0);
void BattleUi_InitMonDetailLayout(u8 *arg0);
void BattleUi_InitDialogLayout(u8 *arg0);
void BattleUi_InitMessageBoxLayout(u8 *arg0);
void BattleUi_InitMoveHintLayout(u8 *arg0);
void BattleUi_InitRosterHintLayout(u8 *arg0);
void BattleUi_InitTurnTimerLayout(u8 *arg0);
void BattleUi_InitMatchTimerLayout(u8 *arg0);
void BattleUi_InitTrainerPortraitLayout(u8 *arg0);
void BattleUi_InitAuxBackdropLayout(u8 *arg0);
void BattleUi_InitReplayBadgeLayout(u8 *arg0);
void BattleUi_InitDemoLogoLayout(u8 *arg0);
void BattleUi_InitDemoMarqueeLayout(u8 *arg0);
void BattleUi_InitBattleHpBoxLayout(u8 *arg0);
void BattleUi_InitBattlePhaseLayout(u8 *arg0);
void BattleUi_SetWidgetColor(u8 *arg0, u8 *arg1);
void BattleUi_StepMoveMenuSpread(void *arg0, s16 arg1, u8 arg2, s16 arg3);
void BattleUi_StepWipeClose(void *arg0);
void BattleUi_StepWipeOpen(void *arg0);
void BattleUi_StepEndBannerReveal(u8 *arg0);
void BattleUi_StepShowAnimation(u8 *arg0);
void BattleUi_StepHideAnimation(u8 *arg0);
void BattleUi_StepSubMenuOutAnimation(u8 *arg0);
void BattleUi_StepSubMenuInAnimation(void *arg0);
void BattleUi_StepHpBoxShake(u8 *arg0);
void BattleUi_StepHpBoxFlash(u8 *arg0);
void BattleUi_UpdateWidget(void *arg0);
void BattleHud_SwapToEndBannerTextures(void);
void BattleCom_ExecuteTurnPipeline(void);
void BattleCom_InitBattleState(void);
s32 BattleCom_ShouldAvoidCounterMove(u8 arg0, u8 arg1);
void BattleCom_EvalThreatMoveCandidate(u8 *arg0);
void BattleCom_ScanLegalThreatMoves(u8 *arg0);
void BattleCom_ScanActiveThreatMoves(u8 *arg0);
void BattleCom_ScanKnownThreatMoves(u8 *arg0);
u8 BattleCom_GetForcedLockedMove(u8 arg0);
u8 * BattleCom_GetPredictedSwitchPair(void);
u8 BattleCom_GetPredictedSwitchSlot(void);
void BattleCom_RollTurnRandomByte(void);
u8 BattleCom_GetTurnRandomByte(void);
void BattleCom_LoadDamageCalcStats(Fragment79DamageContext *arg0);
void MoveDamage_ComputeBase_fragment79(Fragment79DamageContext *arg0);
void BattleCom_ApplyStabWeatherAndType(Fragment79DamageContext *arg0);
void BattleCom_ApplyFixedMoveImmunity(Fragment79DamageContext *arg0);
void BattleCom_ResolveDynamicMovePower(Fragment79DamageContext *arg0);
void BattleCom_ComputeEffectDamage(Fragment79DamageContext *arg0);
void BattleCom_ApplyDamageTypeModifiers(Fragment79DamageContext *arg0);
void BattleCom_ApplyPostDamageEffects(Fragment79DamageContext *arg0);
void BattleCom_ApplyAverageDamageRoll(Fragment79DamageContext *arg0);
void BattleCom_EstimateMoveDamage(Fragment79DamageContext *arg0);
void BattleCom_InitDamageContext(Fragment79DamageContext *arg0, u8 arg1, u8 arg2);
u8 BattleCom_CheckAutoMissCondition(u8 *arg0);
s32 BattleCom_CheckLockOnAutoHit(u8 *arg0);
void func_84149EC8_padding(void);
u8 BattleCom_ApplyThunderWeatherAcc(u8 *arg0);
void BattleCom_ApplyAccuracyStages(u8 *arg0);
void BattleCom_ComputeEffectiveAccuracy(u8 *arg0);
void BattleCom_CalcOhkoMoveAccuracy(u8 *arg0);
void BattleCom_EvaluateMoveAccuracy(u8 *arg0);
u8 BattleCom_GetOffenseScoreWeight(void);
u8 BattleCom_GetDefenseScoreWeight(void);
u8 BattleCom_GetMajorStatusWeight(void);
u8 BattleCom_GetFlinchScoreWeight(void);
u8 func_8414A294(void);
u8 BattleCom_GetVolatileStatusWeight(void);
u8 BattleCom_GetUtilityEffectWeight(void);
u8 BattleCom_GetWeatherScoreWeight(void);
u8 BattleCom_GetMoveComboWeight(void);
u8 BattleCom_GetDelayedMoveWeight(void);
void BattleCom_LoadTrainerProfile(u8 arg0, volatile u8 arg1);
void BattleCom_LoadBothTrainerProfiles(void);
void BattleCom_ApplyAllEffectAdjustments(void);
s32 BattleCom_CalcStatusStayBias(u8 side);
s32 BattleCom_CalcPerishSongStayBias(u8 side);
s32 BattleCom_CalcEvasionStayBonus(u8 arg0);
void BattleCom_ScoreSwitchAndStayBiases(void);
void BattleCom_FinalizeCandidateScores(void);
void BattleCom_EvaluateAllCandidates(void);
void BattleCom_ClearCandidatePlans(void);
u8 BattleCom_PickRandomActiveMove(void);
void BattleCom_CommitBestCommand(void);
s32 BattleCom_GetMovePriorityTier(u8 arg0);
s32 BattleCom_DoesComActFirst(u8 *arg0);
u8 * BattleCom_AllocPlanBranch(u8 *record);
void BattleCom_PlanStandardDamage(u8 *arg0, u8 arg1, u8 arg2);
void BattleEffects_PlanCalculatedRecovery(void *state, u8 side, u8 move);
void BattleCom_PlanBoomSelfKo(void *arg0, u8 arg1, u8 arg2);
void BattleCom_PlanMultiHitDamage(u8 *arg0, u8 arg1, u8 arg2);
void BattleCom_PlanTripleKickDamage(void *state, u8 side, u8 move);
void BattleCom_PlanFractionRecovery(u8 *arg0, u8 arg1, u8 arg2);
void BattleEffects_PlanSharedHP(void *state, u8 side);
void BattleCom_PlanCrashRecoilDamage(u8 *arg0, u8 arg1, u8 arg2);
void BattleCom_PlanRecoilMoveDamage(u8 *arg0, u8 arg1, u8 arg2);
void BattleCom_PlanBeatUpDamage(void *state, u8 side, u8 move);
s32 BattleCom_IsChargingIntoDestinyBond(u8 arg0, u8 arg1);
void BattleEffects_CopyOpposingMove(void *state);
void BattleCom_PenalizeTwoTurnCharge(void *state);
void BattleCom_PenalizeHyperBeamRecharge(void *state);
void BattleCom_AdjustFlyDigTurnDamage(void *state);
void BattleEffects_SetOpposingAmountFromHP(void *state);
void BattleCom_PredictCounterRetaliation(u8 *arg0, u8 arg1, s32 arg2);
void BattleEffects_ClearInsufficientAmount(void *state);
void BattleEffects_DoubleConditionalScale(void *state);
void BattleCom_ZeroAccAgainstProtect(u8 *arg0);
void BattleEffects_DoubleScaleForIncomingAmount(void *state);
void BattleEffects_HalveAmountsForStatus(void *state);
void BattleCom_EvalSideTurnStep(u8 *arg0, u8 arg1);
void BattleCom_SimulateStayBranches(u8 *arg0);
void BattleCom_SimulateStayCandidate(u8 *arg0);
void BattleCom_SimulateSwitchCandidate(u8 *arg0);
void func_8414F260(void);
void BattleCom_PenalizeEffectIfOppKos(void *arg0);
void BattleCom_PenalizeEffectIfComKos(void *arg0);
void BattleCom_DeprioritizeNonKoMove(void *arg0);
void BattleCom_PenalizeEffectOnEitherKo(void *arg0);
void BattleCom_AdjustBurnMoveVsFrozen(void *arg0);
void BattleCom_AdjustEvasionBoostPlan(u8 *arg0);
void BattleCom_AdjustAccuracyDropPlan(void *arg0);
void BattleCom_ScoreSleepTalkAverage(void *arg0);
void BattleCom_AdjustPerishSongPlan(u8 *arg0);
void BattleCom_AdjustEndurePlan(u8 *arg0);
void BattleCom_AdjustAttractPlan(void *arg0);
void BattleCom_AdjustHazePlan(void *arg0);
void BattleCom_AdjustCandidateByEffect(u8 *arg0);
void BattlePlan_UpdateMoveAccuracy(u8 *plan, u8 side);
void BattlePlan_ScoreSleep(void *plan, u8 side, u8 chance);
void BattlePlan_ScorePoison(u8 *plan, u8 side, u8 move, u8 chance);
void BattlePlan_ScoreBurn(void *plan, u8 side, u8 move, u8 chance);
void BattlePlan_ScoreFreeze(void *plan, u8 side, u8 move, u8 chance);
void BattlePlan_ScoreParalysis(void *plan, u8 side, u8 move, u8 chance);
void BattlePlan_ScoreHaze(u8 *plan, u8 side);
void BattlePlan_AddRampageBonus(u8 *plan, u8 side);
void BattleCom_ScorePhazeMove(void *arg0, u8 arg1);
s32 BattleCom_HasValidConversionMove(u8 *arg0);
u8 BattlePlan_CountResistingMoveSlots(u8 side, u8 target_type);
void BattlePlan_AddConversionBonus(u8 *plan, u8 side);
void BattlePlan_AddFlinchBonus(u8 *plan, u8 side, u8 chance);
void BattleCom_ScoreRecoveryBonus(void *arg0, u8 arg1, u8 arg2);
void BattleCom_ScoreLightScreen(void *arg0, u8 arg1);
void BattleCom_ScoreTriAttack(void *arg0, u8 arg1, u8 arg2);
void BattleCom_ScorePartialTrap(void *arg0, u8 arg1);
void BattleCom_ScoreMist(void *arg0, u8 arg1);
void BattleCom_ScoreFocusEnergy(void *arg0, u8 arg1);
void BattleCom_ScoreTransform(void *arg0, u8 arg1);
void BattleCom_ScoreReflect(void *arg0, u8 arg1);
void BattleCom_ScoreSubstitute(void *arg0, u8 arg1);
void BattlePlan_AddMimicBonus(u8 *plan, u8 side);
void BattleCom_ScoreMetronome(void *arg0, u8 arg1);
void BattlePlan_AddLeechSeedBonus(u8 *plan, u8 side);
void BattleCom_ScoreDisable(void *arg0, u8 arg1);
void BattleCom_ScoreEncore(void *arg0, u8 arg1);
void BattleCom_ScoreConversion2(void *arg0, u8 arg1);
void BattleCom_ScoreLockOn(void *arg0, u8 arg1);
void BattleCom_ScoreDestinyBond(void *arg0, u8 arg1);
void BattleCom_ScoreSpite(void *arg0, u8 arg1);
void BattlePlan_AddHealBellBonus(u8 *plan, u8 side);
void BattlePlan_AddStealableItemBonus(u8 *plan, u8 side);
void BattleCom_ScoreSleepTalk(void *arg0, u8 arg1);
void BattleCom_ScoreNightmare(void *arg0, u8 arg1);
void BattlePlan_ScoreCurse(u8 *plan, u8 side);
void BattleCom_ScoreSpikes(void *arg0, u8 arg1);
s32 BattlePlan_HasOnlyNormalOrFightingMoves(u8 *state);
u8 BattlePlan_CountHitObstacles(u8 side);
void BattlePlan_AddHitObstacleBonus(u8 *plan, u8 side);
void BattlePlan_AddPerishSongBonus(u8 *plan, u8 side);
void BattlePlan_AddSandstormBonus(u8 *plan, u8 side);
void BattlePlan_ScoreEndure(u8 *plan, u8 side);
void BattleCom_ScoreSwagger(void *arg0, u8 arg1, u8 arg2);
void BattleCom_ScoreAttract(void *arg0, u8 arg1);
void BattleCom_ScoreSafeguard(void *arg0, u8 arg1);
void BattlePlan_AddBatonPassBonus(u8 *plan, u8 side);
u8 BattleCom_CountRapidSpinHazards(u8 arg0);
void BattlePlan_AddConditionCountBonus(u8 *state, u8 side);
void BattlePlan_AddRainDanceBonus(u8 *plan, u8 side);
void BattlePlan_AddSunnyDayBonus(u8 *plan, u8 side);
s32 BattlePlan_HasUnfavorableStages(u8 *plan, u8 side);
void BattlePlan_AddPsychUpBonus(u8 *plan, u8 side);
void BattleCom_CopySimSideHeader(u8 arg0);
void BattleCom_ClearSimStateAndStack(void);
u8 * BattleCom_GetSimBattleState(void);
u8 BattleCom_GetSimWeather(void);
void BattleCom_LoadSimPartyMonDirect(u8 *arg0, u8 arg1, u8 arg2);
void BattleState_PushSnapshot(void);
void BattleCom_RefreshAllTrackedStats(void);
void BattleMoveState_RecordMoveAgainstSlot(u8 side, u8 selected, u8 opposing, u8 move);
void BattleMoveState_ApplySelectedMoveEffects(u8 side, u8 move);
u8 BattleCom_GetRecordedMatchupMove(u8 arg0, u8 arg1, u8 arg2);
void BattleMoveState_RefreshSelectedMoves(u8 side);
void BattleMoveState_CopyPartyStatToRecord(u8 side, u8 slot, u8 stat);
void BattleCom_InitAllTrackedMemory(void);
u8 * BattleCom_GetSideTrackedMemory(u8 arg0);
void func_8415680C(void);
void func_84156814(void);
void BattleAnim_ResetAuxAndTrailEffects(void);
void func_84156820_padding(void);
void func_84156820_padding2(void);
s32 BattleAnim_DefaultStartEffect_CompleteImmediately(void);
s32 BattleAnim_DefaultEndEffect_CompleteImmediately(void);
void func_84156870(void);
void func_84156870_padding(void);
void BattleAnim_EffectTertiaryOwnerBonePosUnused(Vec3f *arg0);
void BattleAnim_EffectTertiaryOwnerBonePosition(Vec3f *arg0);
void BattleAnim_EffectSecondaryOwnerBonePosition(Vec3f *arg0);
f32 BattleAnim_EffectTertiaryOwnerModelScale(void);
f32 BattleAnim_EffectSecondaryOwnerModelScale(void);
f32 BattleAnim_EffectPrimaryOwnerModelScale(void);
void BattleAnim_EffectPrimaryOwnerAnchorPosition(Vec3f *arg0);
void BattleAnim_EffectPrimaryOwnerBonePosition(Vec3f *arg0);
f32 BattleAnim_EffectPrimaryOwnerAnimScale(void);
void BattleAnim_EffectPrimaryOwnerAnimAnchorPos(Vec3f *arg0);
void BattleAnim_CalcVectorAtToDm(f32* arg0, f32* arg1, f32* arg2, f32* arg3, f32* arg4, f32* arg5);
void BattleAnim_CalcVectorAtToDm2(f32* arg0, f32* arg1, f32* arg2, f32* arg3, f32* arg4, f32* arg5);
void BattleAnim_ResetSharedEffectMatrix(void);
void BattleAnim_StartEffect34TerrainGrid_Init(void);
s32 BattleAnim_StartEffect34TerrainGrid_Update(void);
void BattleAnim_StartEffect34TerrainGrid_Draw(void);
void func_84156CB4(void);
s32 BattleAnim_SurfCompleteImmediately(void);
void func_84156CC4(void);
void BattleAnim_StartEffect19Radial20_EmitVariantD(void);
void BattleAnim_StartEffect19Radial20_Init(void);
s32 BattleAnim_StartEffect19Radial20_Update(void);
void BattleAnim_StartEffect19Radial20_Draw(void);
void BattleAnim_EndEffectLassoStrip400_Init(void);
s32 BattleAnim_EndEffectLassoStrip400_Update(void);
void BattleAnim_EndEffectLassoStrip400_Draw(void);
void BattleAnim_TrapResidualStrip400_Init(void);
s32 BattleAnim_TrapResidualStrip400_Update(void);
void BattleAnim_TrapResidualStrip400_Draw(void);
void BattleAnim_StartEffect7TexturedRibbonSheet_Emit(void);
void BattleAnim_StartEffect7TexturedRibbonSheet_Init(void);
s32 BattleAnim_StartEffect7TexturedRibbonSheet_Update(void);
void BattleAnim_StartEffect7TexturedRibbonSheet_Draw(void);
void BattleAnim_StartEffect33Radial20_Emit(void);
void BattleAnim_StartEffect33Radial20_Init(void);
s32 BattleAnim_StartEffect33Radial20_Update(void);
void BattleAnim_StartEffect33Radial20_Draw(void);
void BattleAnim_EndEffect32Radial20_Init(void);
s32 BattleAnim_EndEffect32Radial20_Update(void);
void BattleAnim_EndEffect32Radial20_Draw(void);
void BattleAnim_EndEffect33Radial20_Init(void);
s32 BattleAnim_EndEffect33Radial20_Update(void);
void BattleAnim_EndEffect33Radial20_Draw(void);
void BattleAnim_StartEffect98Radial20_EmitVariantD(void);
void BattleAnim_StartEffect98Radial20_Init(void);
s32 BattleAnim_StartEffect98Radial20_Update(void);
void BattleAnim_StartEffect98Radial20_Draw(void);
void BattleAnim_StartEffect11Trail50Alt_Init(void);
s32 BattleAnim_StartEffect11Trail50Alt_Update(void);
void BattleAnim_StartEffect11Trail50Alt_Draw(void);
void BattleAnim_StartEffect57Trail50_Init(void);
s32 BattleAnim_StartEffect57Trail50_Update(void);
void BattleAnim_StartEffect57Trail50_Draw(void);
void BattleAnim_StartEffect42Trail40_Init(void);
s32 BattleAnim_StartEffect42Trail40_Update(void);
void BattleAnim_StartEffect42Trail40_Draw(void);
void BattleAnim_StartEffect43Trail40Variant_Init(void);
s32 BattleAnim_StartEffect43Trail40Variant_Update(void);
void BattleAnim_StartEffect43Trail40Variant_Draw(void);
void BattleAnim_StartEffect44Trail40GridAlt_Init(void);
s32 BattleAnim_StartEffect44Trail40GridAlt_Update(void);
void BattleAnim_StartEffect44Trail40GridAlt_Draw(void);
void BattleAnim_StartEffect45FourStreamTrail_Init(void);
s32 BattleAnim_StartEffect45FourStreamTrail_Update(void);
void BattleAnim_StartEffect45FourStreamTrail_Draw(void);
void BattleAnim_StartEffect62OwnerLinkedFourStream_Init(void);
s32 BattleAnim_StartEffect62OwnerLinkedFourStream_Upda(void);
void BattleAnim_StartEffect62OwnerLinkedFourStream_Draw(void);
void BattleAnim_StartEffect67OwnerAnchoredFourStream_In(void);
s32 BattleAnim_StartEffect67OwnerAnchoredFourStream_Up(void);
void BattleAnim_StartEffect67OwnerAnchoredFourStream_Dr(void);
void BattleAnim_StartEffect78Radial20_EmitVariantA(void);
void BattleAnim_StartEffect78Radial20_Init(void);
s32 BattleAnim_StartEffect78Radial20_Update(void);
void BattleAnim_StartEffect78Radial20_Draw(void);
void BattleAnim_StartEffect26DoubleTextureTrail_Emit(void);
void BattleAnim_StartEffect26DoubleTextureTrail_Init(void);
s32 BattleAnim_StartEffect26DoubleTextureTrail_Update(void);
void BattleAnim_StartEffect26DoubleTextureTrail_Draw(void);
void BattleAnim_StartEffect47SixSlotTrail_Emit(void);
void BattleAnim_StartEffect47SixSlotTrail_Init(void);
s32 BattleAnim_StartEffect47SixSlotTrail_Update(void);
void BattleAnim_StartEffect47SixSlotTrail_Draw(void);
void BattleAnim_StartEffect4DoubleTextureTrail_Emit(void);
void BattleAnim_StartEffect4DoubleTextureTrail_Init(void);
s32 BattleAnim_StartEffect4DoubleTextureTrail_Update(void);
void BattleAnim_StartEffect4DoubleTextureTrail_Draw(void);
void BattleAnim_StartEffect77DoubleTextureTrail_Emit(void);
void BattleAnim_StartEffect77DoubleTextureTrail_Init(void);
s32 BattleAnim_StartEffect77DoubleTextureTrail_Update(void);
void BattleAnim_StartEffect77DoubleTextureTrail_Draw(void);
void BattleAnim_StartEffect70DoubleTextureTrail_Emit(void);
void BattleAnim_StartEffect70DoubleTextureTrail_Init(void);
s32 BattleAnim_StartEffect70DoubleTextureTrail_Update(void);
void BattleAnim_StartEffect70DoubleTextureTrail_Draw(void);
void BattleAnim_StartEffect39CombinedTrail_EmitDoubleTe(void);
void BattleAnim_StartEffect39CombinedTrail_EmitSixSlot(void);
void BattleAnim_StartEffect39CombinedTrail_Init(void);
s32 BattleAnim_StartEffect39CombinedTrail_Update(void);
void BattleAnim_StartEffect39CombinedTrail_Draw(void);
void BattleAnim_BuildTerrainCameraBounds(void *output);
s32 BattleAnim_UpdateTerrainGridWaves(void);
void BattleAnim_SetTerrainGridPointValue(u8 value);
s32 BattleAnim_UpdateTerrainGrid(void);
Gfx * BattleAnim_DrawTerrainGrid(Gfx *gfx);
void Strip400_Initialize(f32 x, f32 y, f32 z, f32 scale, u8 r, u8 g, u8 b, u8 er, u8 eg, u8 eb);
f32 Strip400_GetTailFadeRatio(void);
s32 Strip400_Update(s32 alternate_anchor);
Gfx * Strip400_Draw(Gfx *display_list);
void Radial20_ResetPool(void);
void Radial20_StartStraight(f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz, s16 type, u8 r, u8 g, u8 b, u8 alpha, f32 field_18, f32 scale, f32 field_14, s16 duration);
void Radial20_RotateVertexOffset(f32 arg0, f32 *arg1, f32 *arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6);
void Radial20_UpdateNodes(Fragment79RadialState *state);
s32 Radial20_IsComplete(void);
Gfx * Radial20_Draw(Gfx *display_list);
void RippleGrid16_Initialize(s16 duration);
void RippleGrid16_RecomputeNormal(s32 row, s32 column);
void RippleGrid16_FillVertex(Fragment79GridNode* node, Vtx* vertex);
s32 RippleGrid16_Update(void);
void RippleGrid16_BuildViewMatrix(void);
Gfx* RippleGrid16_Draw(Gfx* display_list);
void PhaseGrid16_Initialize(s16 duration);
void PhaseGrid16_FillVertex(Trail40VariantNode* node, Vtx* vertex);
s32 PhaseGrid16_Update(void);
void PhaseGrid16_BuildViewMatrix(void);
Gfx* PhaseGrid16_Draw(Gfx* display_list);
void FlatGrid16_Initialize(s16 duration);
void FlatGrid16_FillVertex(Fragment79GridNode* node, Vtx* vertex);
s32 FlatGrid16_Update(void);
void FlatGrid16_BuildViewMatrix(void);
Gfx* FlatGrid16_Draw(Gfx* display_list);
void TexturedRibbonSheet_Init(void);
void TexturedRibbonSheet_Update(f32 arg0, f32 *arg1, f32 arg2);
s32 TexturedRibbonSheet_IsComplete(void);
Gfx* TexturedRibbonSheet_Draw(Gfx* display_list);
void FourStreamTrail_Init(void);
void FourStreamTrail_Update(f32 arg0, f32 *arg1, f32 arg2, f32 arg3);
void FourStreamTrail_UpdateNodeChain(FourStreamTrail *arg0);
s32 FourStreamTrail_IsComplete(void);
Gfx* FourStreamTrail_Draw(Gfx* arg0);
void OwnerLinkedFourStream_Init(void);
void OwnerLinkedFourStream_Update(f32 arg0, f32 *arg1, f32 arg2);
void OwnerLinkedFourStream_UpdateNodeChain(OwnerLinkedFourStream *arg0);
s32 OwnerLinkedFourStream_IsComplete(void);
void OwnerAnchoredFourStream_Init(void);
void OwnerAnchoredFourStream_Update(f32 arg0, f32 *arg1, f32 arg2);
void OwnerAnchoredFourStream_UpdateNodeChain(u8 *data);
s32 OwnerAnchoredFourStream_IsComplete(void);
void TrailEffectPool_Init(void);
void TrailEffectPool_RotateVertexOffset(f32 arg0, f32 *arg1, f32 arg2);
void TrailEffectPool_AdvanceNodes(Trail50Effect *arg0);
s32 TrailEffectPool_IsComplete(void);
void DoubleTextureTrail_InitPool(void);
void DoubleTextureTrail_RotateVertexOffset(f32 arg0, f32 *arg1, f32 arg2);
s32 DoubleTextureTrail_UpdateAll(void);
Gfx* DoubleTextureTrail_DrawAll(Gfx* gfx);
void BattleAnim_SixSlotTrail_ResetPool(void);
void BattleAnim_SixSlotTrail_ComputeRotatedOffset(f32 arg0, f32* arg1, f32* arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6);
s32 BattleAnim_SixSlotTrail_UpdateAll(void);
Gfx * BattleAnim_SixSlotTrail_DrawSegments(Gfx *arg0, Func84169214State *arg1);
void AuxiliaryEffect_Init(void);
s16 AuxiliaryEffect_Alloc(void);
void AuxiliaryEffect_Update(s16 arg0);
Gfx* AuxiliaryEffect_DrawOne(Gfx* gfx, AuxiliaryEffectNode* node, Mtx* billboard_matrix);
void func_8416A140(void);
void func_8416A140_padding(void);
void * func_8416A150(void *arg0);
void func_8416A160(void);


s16 Particle_LerpKeyframeS16(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
void Particle_SetRenderMode(u16 arg0, BattleParticle *arg1);
extern void Particle_DrawModel(BattleParticle *record, BattleEffectEmitter *arg1, void *matrix); // PORT: as defined in src/fragments/battle_engine/fragment79_36F8B0.c
extern void Particle_DrawScreenOverlayQuad(BattleParticle *record, void *matrix); // PORT: as defined in src/fragments/battle_engine/fragment79_36F8B0.c
void BattleAnim_BuildResourceListForMove(s16 arg0);
// PORT: BattleAnim_RequestMoveResources is declared by the port (merge)
void ParticleGfx_Build2DTransformMatrix(MtxF* arg0, s16 arg1, s16 arg2, s16 arg3, f32 arg4);
void ParticleGfx_Build2DTransformMatrixYScaled(MtxF* arg0, s16 arg1, s16 arg2, s16 arg3, f32 arg4);
void ParticleGfx_Push2DTransform(s16 arg0, s16 arg1, s16 arg2, f32 arg3);
void ParticleGfx_Push2DTransformYScaled(s16 arg0, s16 arg1, s16 arg2, f32 arg3);
void ParticleGfx_BuildTransformMatrix(MtxF* arg0, Vec3f arg1, Vec3s arg2, f32 arg3);
void ParticleGfx_BuildTransformMatrixYScaled(MtxF* arg0, Vec3f arg1, Vec3s arg2, f32 arg3);
void ParticleGfx_BuildTransformMatrixXYScaled(MtxF* arg0, Vec3f arg1, Vec3s arg2, f32 arg3, f32 arg4);
void ParticleGfx_BuildBillboardMatrix(MtxF* arg0, MtxF* arg1, Vec3f arg2, f32 arg3);
void ParticleGfx_BuildBillboardMatrixYScaled(MtxF* arg0, MtxF* arg1, Vec3f arg2, f32 arg3);
void ParticleGfx_BuildBillboardRotatedMatrix(MtxF* arg0, MtxF* arg1, Vec3f arg2, f32 arg3, s16 arg4);
void ParticleGfx_BuildBillboardRotatedMatrixYScaled(MtxF* arg0, MtxF* arg1, Vec3f arg2, f32 arg3, s16 arg4);
void ParticleGfx_PushTransformMatrix(Vec3f arg0, Vec3s arg1, f32 arg2);
void ParticleGfx_PushTransformMatrixYScaled(Vec3f arg0, Vec3s arg1, f32 arg2);
void BattleAnim_InitModel(u8 *arg0, s16 arg1);
Gfx * BattleAnim_LoadOwnerPortraitTexture(Gfx *gfx, s32 frame);
s32 BattleAnim_DispatchAnimWord(u16 arg0, u16 arg1);
extern void Particle_RenderOrtho(void *); // PORT: the port's declaration (merge)
extern s32 BattleAnim_DispatchPresentation(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c
void BattleAnim_GetPointAlongCameraRay(u8 *arg0, f32 arg1);
void ParticleEmitter_Free(BattleEffectSpawn *arg0);
void ParticleEmitter_SpawnWorldBurst(BattleEffectSpawn *root, s32 mode, s32 updateFlag);
// PORT: BattleAnim_QueueMoveImpact is declared by the port (merge)
// PORT: BattleAnim_QueueMoveImpactChecked is declared by the port (merge)
// PORT: BattleAnim_QueueEventAnim is declared by the port (merge)
void BattleAnim_StopWeatherEffect(s32 arg0);
void BattleAnim_ClearEffectCallbackSlots(void);
void BattleAnim_ResetAllProceduralEffects(void);
void BattleAnim_GetCurrentOwnerCenterPos(Vec3f *arg0);
void BattleAnim_GetSecondaryOwnerCenterPos(Vec3f *arg0);
void BattleAnim_GetTertiaryOwnerTargetPos(Vec3f *arg0);
void BattleAnim_GetCurrentOwnerEventAnchorPos(Vec3f *arg0);
u8 * func_84109B88(Vec3f position, u8 kind);
void func_84109BA4(u8 *particle, Vec3f position);
s32 BattleStage_BlendBackdropColor16(u16 arg0);
void BattleStage_SetStageScale(f32 arg0);
void BattleStage_SetBackdropBlendColor(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
// PORT: BattleCam_SetViewportRect is declared by the port (merge)
extern void BattleCam_ApplyViewportAndView(S1_unk_D_86002F34_00C *arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
void BattleCam_RestoreFullscreenViewport(void);
extern void BattleCam_LoadActorBaseMetrics(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleCam_ApplyRawOffsetPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
void BattleCam_SetShakeAmplitude(f32 arg0);
extern void BattleCam_LoadOrbitPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
void BattleCam_RotateVec3fXZ(f32 *arg0, f32 *arg1, s16 arg2);
// PORT: BattleCam_ComputeActorTargetPoint is declared by the port (merge)
// PORT: BattleCam_StepSendOutTrack is declared by the port (merge)
// PORT: BattleCam_ApproachSwitchInOrbit is declared by the port (merge)
void BattleCam_ApplyPresetWithFaintHeight(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleCam_ApplyPresetDirect(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleCam_HoldCurrentEye(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleCam_TrackActorTarget(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
void BattleCam_UpdateOrbitAroundAnchor(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleCam_UpdateOrbitFromSideFacing(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleCam_InitArenaOverviewPreset(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleCam_SetupOverShoulderShot(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_37A6E0.c
extern void BattleAnim_UpdateCameraWave(u8 *arg0, ActivePokemon *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_380210.c
void BattleAnim_ResetMainCameraStages(void);
void BattleAnim_ResetSubCameraStages(void);
extern void BattleAnim_SetMainCameraStageSet(ActivePokemon *arg0, s32 arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
// PORT: BattleAnim_SelectCameraPreset is declared by the port (merge)
extern s32 BattleAnim_UsesFullSleepAnim(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
// PORT: BattleAnim_ShouldSkipEventTrack is declared by the port (merge)
extern void BattleAnim_SetActorAnimation(ActivePokemon *arg0, s32 arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
void BattleAnim_PauseActorEventTrack(ActivePokemon *arg0);
// PORT: BattleAnim_PlayActorCueRecord is declared by the port (merge)
// PORT: BattleAnim_SetAnimationAndFrame is declared by the port (merge)
extern void BattleAnim_PlayActorCueAtFrame(ActivePokemon *arg0, s32 arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
extern void BattleAnim_SignalPrimaryEventFlag(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
// PORT: BattleAnim_SignalSecondaryEventFlag is declared by the port (merge)
extern void BattleAnim_ResetActorCallbacks(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
// PORT: BattleAnim_RefreshSpeciesModel is declared by the port (merge)
// PORT: BattleAnim_SyncActiveSubstituteModel is declared by the port (merge)
extern void BattleAnim_SetActorCameraDataPtr(ActivePokemon *arg0, u8 *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
extern void BattleAnim_SetActorMetricsDataPtr(ActivePokemon *arg0, u8 *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
extern void BattleAnim_SetActorAuxDataPtr(ActivePokemon *arg0, u8 *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
// PORT: BattleAnim_IsResourceLoadBusy is declared by the port (merge)
void BattleAnim_RequestResourceListById(s32 arg0);
extern void BattleAnim_ApplyAnimationRecord(ActivePokemon *arg0, s32 index); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
extern void BattleAnim_UpdateTimedFinishPhase(ActivePokemon *object); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
extern void BattleAnim_UpdateAscentPhase(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
extern void BattleAnim_UpdateFlyHoldPhase(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
void BattleAnim_UpdateDiglettBurrowFinish(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
// PORT: BattleAnim_UpdateChargeTimeline is declared by the port (merge)
extern void BattleAnim_SetHitReactionDuration(ActivePokemon *arg0, s16 arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
void BattleAnim_SignalHitCompletionTiming(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
extern void BattleAnim_UpdateIntroRevealCamera(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
void BattleAnim_UpdateIntroOrbitCamera(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_380A00.c
// PORT: BattleAnim_StepActorCallbacks is declared by the port (merge)
s32 BattleScene_U16ArrayContains(u16 arg0, s32 *arg1, s32 arg2);
// PORT: BattleActor_GetOffsetBoneAnchor is declared by the port (merge)
// PORT: BattleActor_GetDefaultFacingAngle is declared by the port (merge)
// PORT: BattleActor_GetBySideIndex is declared by the port (merge)
// PORT: BattleActor_GetModelHeight is declared by the port (merge)
// PORT: BattleActor_GetHeightAboveBase is declared by the port (merge)
f32 BattleActor_GetCameraBaseDistance(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
// PORT: BattleActor_GetMoveAnchorBoneId is declared by the port (merge)
// PORT: BattleActor_GetAltMoveAnchorBoneId is declared by the port (merge)
// PORT: BattleActor_GetHitAnchorBoneId is declared by the port (merge)
// PORT: BattleActor_GetEffectOffsetX is declared by the port (merge)
// PORT: BattleActor_GetEffectOffsetY is declared by the port (merge)
// PORT: BattleActor_GetEffectOffsetZ is declared by the port (merge)
extern void BattleActor_HideAndPauseStatusVfx(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
void BattleActor_ShowModel(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
// PORT: BattleActor_ClearAnimType is declared by the port (merge)
// PORT: BattleActor_SetSplitAnimType is declared by the port (merge)
extern void BattleActor_ShowSelfHideOpponent(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
// PORT: BattleActor_GetSpecies is declared by the port (merge)
extern GfxImage *BattleActor_GetThumbnailImage(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
f32 BattleActor_GetGroundClearanceY(u8 *arg0);
// PORT: BattleActor_GetDefaultStagePosition is declared by the port (merge)
extern void BattleThumbnail_InitActorModel(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_38EBD0.c
extern void BattleThumbnail_UpdateCameraAngles(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_38EBD0.c
// PORT: BattleThumbnail_RefreshActor is declared by the port (merge)
extern void BattleThumbnail_SetupBothSides(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_38EBD0.c
ActivePokemon *BattleDispatch_GetActorBySide(s32 arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38EFE0.c
s32 BattleAnim_StepToS16(s16* arg0, s16 arg1, s16 arg2);
void BattleAnim_Vec3fSetPolarXZ(void *arg0, f32 arg1, s16 arg2);
// PORT: BattleAnim_InitSwayOffset is declared by the port (merge)
// PORT: BattleAnim_UpdateSwayPhysics is declared by the port (merge)
extern void BattleAnim_PrepareSoloActorForCamera(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1); // PORT: as defined in src/fragments/battle_engine/fragment79_38FB60.c
// PORT: BattleAnim_HideActorAndShowOpponent is declared by the port (merge)
extern void BattleAnim_UpdateAfterimageTrails(ActivePokemon *arg0, s16 step); // PORT: as defined in src/fragments/battle_engine/fragment79_38FB60.c
extern s32 BattleAnim_StepRotationYAndCheckTarget(ActivePokemon *arg0, s16 arg1, s16 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_38FB60.c
void BattleDamage_ApplyWeatherModifier(s32 *arg0, u8 arg1, u8 arg2);
void BattleSnapshot_BuildTargetHitHeader(u8 arg0, u8 arg1);
void BattleSnapshot_BuildTargetMissHeader(u8 arg0, u8 arg1);
void BattleSnapshot_AppendCritOrOhkoMessage(u8 arg0);
void BattleSnapshot_BuildStatChangeHeader(u8 arg0);
void BattleText_BindActiveMonNames(u8 arg0);
s32 BattleUtil_IsByteInTerminatedList(u8 arg0, u8 *arg1);
s32 BattleMove_IsSpecialCategory(u8 arg0);
void Battle_LoadMoveCommandStream(u8 move_id);
void BattleCommand_SeekForwardToOpcode(u8 arg0);
void BattleStats_ApplyStageMultiplier(u8 *arg0, u16 arg1, u8 arg2);
void BattleStats_RecalculateAllModified(u8 *arg0, u8 arg1);
void BattleStats_RecalculateSideStats(u8 arg0);
s32 BattleItem_TryCureMajorStatus(u8 arg0);
s32 BattleStats_CanModifyStage(u8 arg0, u8 arg1, u8 arg2);
s32 BattleParty_CountAliveMons(u8 arg0);
s32 BattleParty_CountPartnerTrainerAlive(u8 arg0);
s32 BattleParty_HasSwitchableMon(u8 arg0);
s32 BattleParty_CountActiveSideAlive(u8 arg0);
s32 BattleMon_HasType(u8 arg0, u8 arg1);
s32 BattleMove_IsMultiTurnOrBideEffect(u8 arg0);
s32 BattleMon_CalcClampedHpFractionLoss(u8 arg0, u8 arg1);
s32 BattleMon_CalcClampedHpFractionHeal(u8 arg0, u8 arg1);
u16 BattleMon_DeductHp(u8 arg0, u16 arg1);
u16 BattleMon_RestoreHp(u8 arg0, u16 arg1);
void BattleStats_ResetSideStages(u8 arg0);
void BattleMon_ClearVolatileState(u8 arg0);
void BattleSnapshot_QueueTargetMoveFailed(u8 arg0);
void BattleSnapshot_QueueUserMoveFailed(u8 arg0);
void BattleSnapshot_QueueMoveFailedOrProtected(u8 arg0);
void BattleText_BindStatName(u8 arg0);
s32 BattleContext_RecordFaintOrder(u8 arg0, u8 arg1);
void BattleDamage_CacheEffectiveness(void);
s32 BattleEffect_IsValidConversionMoveSlot(u8 arg0);
s32 BattleEffect_IsInvalidForceSwitchSlot(u8 arg0,u8 arg1);
void BattleCommand_EmitStandardImpact(void);
void Battle_RunSideCommandSequence(u8 arg0);
void Battle_InitializeActivePokemon(u8 arg0, u8 arg1);
void Battle_SwitchToSelectedPokemon(u8 arg0);
void Battle_ApplySpikesDamage(u8 arg0);
u8 BattleMove_GetCurrentPriority(u8 side);
void Battle_QueueHpLossFeedback(u8 side);
void Battle_QueueSwitchInHpMessage(u8 arg0, s32 arg1, s32 arg2);
void Battle_ClearForcedSwitchMoveState(u8 arg0);
void Battle_RefreshSideAfterSwitch(u8 side);
void Battle_ApplySwitchInState(u8 arg0);
void Battle_ResolveOpponentFaint(u8 side);
s32 Battle_ResolveSideAfterCommands(u8 side);
void BattleSnapshot_BuildHeader(u8 *data, u8 arg1, u8 command);
void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
void BattleSnapshot_BuildBookmarkedHeader(u8 arg0, u8 arg1, u8 arg2);
void BattleSnapshot_SetCurrentMoveId(u8 arg0);
void BattleSnapshot_OrCurrentAnimFlags(u8 arg0);
void BattleSnapshot_SetCurrentHitResult(s32 arg0);
void BattleSnapshot_SetCurrentSideFlags(u8 arg0, u8 arg1);
void BattleSnapshot_ClearCurrentSideFlags(u8 arg0, u8 arg1);
void BattleSnapshot_SetPartyMember(u8 *snapshot, u8 side, u8 index);
void BattleSnapshot_SetSideAppearance(void *arg0, u8 arg1);
void BattleSnapshot_SetCurrentPartyMember(u8 arg0, u8 arg1);
void BattleSnapshot_QueueIdleCamera(void);
void BattleSnapshot_DequeueNext(void);
void BattleSnapshot_AppendText(u8 *snapshot, u16 text_id);
void BattleSnapshot_AppendCurrentText(u16 arg0);
void BattleSnapshot_AppendPrevText(u16 arg0);
void BattleSnapshot_SetTrainerDialogue(void *arg0, u8 arg1, s16 arg2, u16 arg3, u16 arg4);
s32 BattleSnapshot_TryQueueDialogue(void *arg0, u8 arg1, s16 arg2, u16 arg3, s32 arg4, s32 arg5);
s32 BattleSnapshot_TryQueueCurrentDialogue(u8 arg0, s16 arg1, u16 arg2, u8 arg3, u8 arg4);
s32 BattleSnapshot_TryQueuePrevDialogue(u8 arg0, s16 arg1, u16 arg2, u8 arg3, u8 arg4);
void BattleDialogue_ArmEvent(u8 arg0, u8 arg1);
void BattleDialogue_AddEntry(u8 arg0, u8 arg1, u8 arg2, u8 arg3, s32 arg4);
void BattleDialogue_CollectEntriesForSide(u8 side);
void BattleSnapshot_SetTextMetadata(u8 *arg0, u8 arg1, s16 arg2);
void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1);
void BattleSnapshot_SetPrevTextMeta(u8 arg0, s16 arg1);
void BattleSnapshot_SetSideChange(void *arg0, u8 arg1, s16 arg2, s16 arg3, u8 arg4);
void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
void BattleSnapshot_SetPrevSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
void BattleSnapshot_SetSideStatus(void *arg0, u8 arg1, s16 arg2, u16 arg3);
void BattleSnapshot_SetCurrentSideStatus(u8 arg0, s16 arg1, u16 arg2);
void BattleSnapshot_SetPrevSideStatus(u8 arg0, u16 arg1, u16 arg2);
void BattleSnapshot_BookmarkWriteSlot(u8 arg0);
void func_841383B4(u8 arg0, u8 arg1, u8 arg2);
void BattleHud_InitSideDisplayState(u8 arg0, u8 *arg1);
s32 BattleReplay_ReadChoice(u8 arg0);
s32 Battle_HasMoveWithPp(u8 arg0);
s32 Battle_HasUsableMove(u8 arg0);
void BattleSelection_ShowChoiceError(u8 arg0, u8 arg1);
void BattleSelection_DismissChoiceError(u8 arg0);
void BattleSelection_ConfirmChoice(u8 side, u8 selection);
void BattleSelection_ConfirmStruggle(u8 arg0);
void BattleSelection_ConfirmFirstUsableMove(u8 arg0);
void BattleSelection_CancelConfirmedChoice(u8 arg0);
void BattleSelection_HandleMoveChoice(u8 arg0, u8 arg1);
void BattleSelection_HandlePartyChoice(u8 arg0, u8 arg1);
void BattleSelection_ConfirmFirstHealthyMon(u8 arg0);
void BattleSelection_EnterSubMenu(u8 arg0, u8 arg1);
void BattleSelection_ReturnToMainMenu(u8 arg0, u8 arg1);
void BattleSelection_OpenQuitDialog(u8 arg0);
void BattleSelection_CloseQuitDialog(u8 arg0);
void BattleSelection_HandleMainMenuInput(s32 arg0);
void BattleSelection_ShowMoveOverlay(u8 arg0);
void BattleSelection_ShowMoveDetail(u8 arg0, u8 arg1);
void BattleSelection_HandleMoveInput(u8 arg0);
void BattleSelection_ShowRosterOverlay(u8 side, u8 partition, u8 element);
void BattleSelection_HandleSmallRosterInput(u8 side);
void BattleSelection_HandleLargeRosterInput(u8 side);
void BattleSelection_HandleCoopRosterInput(u8 arg0);
void BattleSelection_HandleQuitDialogInput(u8 arg0);
void BattleSelection_HandleErrorInput(u8 arg0);
void BattleSelection_UpdateDemoDriver(u8 arg0);
void Battle_StartEndSequence(u8 arg0, u16 arg1);
u8 BattleHud_GetSideControllerPort(u8 arg0, u8 arg1);
u8 * BattleHud_GetSideDisplayState(u8 arg0);
void BattleSelection_SetSideUiReady(u8 arg0, s32 arg1);
void Battle_SignalBattleEnd(u8 arg0);
void BattleParty_InitializeFallbackTeam(u8 arg0);
void Battle_LoadPlayerDeck(u8 arg0);
void BattleUi_CacheMoveDescription(u8 arg0);
u8 *BattleUi_GetCachedMoveDescription(u8 arg0);
void BattleUi_PreloadTeamMoveDescriptions(void);
void BattleUi_SetPrimColor(u8 r, u8 g, u8 b, u8 a);
s32 BattleUi_RoundFloatToInt(f32 arg0);
s32 BattleUi_FloatToTexStep(f32 arg0);
void BattleUi_DrawScaledTexture(s16 arg0, s16 arg1, u16 arg2, u16 arg3, void *arg4);
void BattleUi_DrawTrainerPortrait(s16 arg0, s16 arg1, u16 arg2, u16 arg3);
void BattleUi_DrawStaticNoiseFill(s16 arg0, s16 arg1, u16 arg2, u16 arg3);
void BattleUi_DrawDigitGlyph(s16 arg0, s16 arg1, u8 arg2);
void BattleUi_DrawNumberLeftAligned(s16 arg0, s16 arg1, s16 arg2, u16 arg3);
void BattleUi_DrawNumberRightAligned(s16 arg0, s16 arg1, s16 arg2, u16 arg3);
void BattleUi_DrawArchiveTexture(s16 arg0, s16 arg1, u16 arg2, u16 arg3);
void BattleUi_DrawStatusBadge(s16 arg0, s16 arg1, s32 arg2);
void BattleUi_DrawTypeBadge(s16 arg0, s16 arg1, s32 arg2);
void BattleUi_DrawHpBarMeter(s16 arg0, s16 arg1, u16 arg2, u16 arg3);
void BattleUi_DrawMonPortraitThumb(s16 arg0, s16 arg1, u8 arg2);
u8 BattleUi_ResolvePartySlotIndex(u8 arg0, u8 arg1, u8 arg2);
void BattleUi_DrawEndBannerReveal(void *arg0);
void BattleUi_DrawMonDetailTypeBadges(u8 *state);
void BattleUi_DrawTypeBadgesWidget(u8 *arg0);
void BattleUi_DrawAuxIconsWidget(void *arg0);
void BattlePanel_DrawPartyLevelHpGrid(u8 *state);
void BattleUi_DrawNicknameWithGender(u16 arg0, u16 arg1, s32 arg2, u16 arg3, u8 *arg4);
void BattleUi_DrawMoveMenuNamesText(u8 *arg0);
void BattleUi_DrawFullRosterNamesText(void *arg0);
void BattleUi_DrawMonDetailText(u8 *state);
u8 * BattleUi_GetWidget(u8 arg0, u8 arg1, u8 arg2);
void BattleUi_InitWidgetLayout(u8 *arg0, s32 arg1);
void BattleUi_UpdateElementColor(u8 *element, s32 palette_index);
void BattleUi_StartWidgetAnim(u8 *arg0, s32 arg1, u8 arg2);
void BattleUi_OffsetWidgetOffscreen(u8 *arg0, u8 arg1);
void BattleUi_ApplyWidgetCommand(u8 * arg0, u8 arg1, u32 arg2);
void BattleHud_SendWidgetCommand(u8 arg0, u8 arg1, u8 arg2, u8 arg3, s32 arg4);
void BattleUi_StepWidgetAlpha(u8 *arg0, u8 arg1, s16 arg2);
void BattleUi_StepVerticalSlide(u8 *arg0, s16 arg1, s16 arg2, u8 arg3, s16 arg4);
void BattleUi_StepPanelZoom(u8 *arg0, s16 arg1, u8 arg2, u8 arg3, s32 arg4);
void BattleUi_StepIrisWipe(void *arg0, s16 arg1, f32 arg2);
void BattleUi_StepHorizontalWipe(void *arg0, s16 arg1);
void BattleUi_StepVerticalWipe(void *arg0, s16 arg1);
u8 BattleHud_GetDetailPartnerSlot(u8 arg0);
s32 BattleHud_GetWidgetValue(u8 arg0, u8 arg1, u8 arg2);
s32 BattleHud_TestWidgetFlags(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
u16 BattleCom_CalcClampedHpFraction(u16 arg0, u16 arg1, u8 arg2);
u16 BattleCom_CalcClampedHealAmount(u16 arg0, u16 arg1, u8 arg2);
void BattleCom_CalcScaledRatioByte(u8 *arg0, u16 arg1, u16 arg2);
void BattleCom_DecideSideTurn(u8 arg0);
void BattleCom_EvalOpponentSwitchTarget(u8 arg0);
void BattleCom_PredictOpponentSwitch(u8 arg0);
void BattleCom_InitDamageContext(Fragment79DamageContext *arg0, u8 arg1, u8 arg2);
u8 BattleCom_GetStatStageWeight(u8 arg0);
void BattleCom_ResetStayPlanRecord(u8 *arg0, u8 arg1, u8 arg2);
void BattleCom_ResetSwitchPlanRecord(u8 *arg0, u8 arg1, u8 arg2, u8 arg3);
void BattleCom_AggregatePlanBranches(u8 *recp, u8 side);
void BattleCom_SimulateAllCandidates(void);
s32 BattleCom_IsMoveAllowedOnLastMon(u8 arg0, u8 arg1);
s32 BattleCom_IsActiveMoveSelectable(u8 side, u8 slot);
s32 BattleCom_IsSwitchCandidateSelectable(u8 arg0, u8 arg1, u8 arg2);
void BattleCom_MarkValidCandidates(void);
s32 BattleCom_HasCandidateFlag(u8 arg0, u8 arg1);
u8 * BattleCom_GetCandidatePlan(u8 arg0);
void BattleCom_InitPlanBranchHeader(u8 *arg0, u8 arg1);
void BattleCom_ApplyTurnOrderKoEffects(Frag79Entry *arg0, u8 arg1);
void BattleEffects_AddMoveTypeResponse(Fragment79EffectView *view, u8 side);
void BattleCom_EvalCounterMirrorCoat(u8 *arg0, u8 arg1);
void BattleCom_ApplyComTurnInteractions(u8 *arg0);
void BattleCom_ApplyOppFlyDigImmunity(u8 *arg0);
void BattleEffects_ApplyOpposingByteWeight(u8 *state);
void BattleCom_ApplyOppTurnInteractions(u8 *arg0);
void BattleCom_CancelBonusIfOppHasEffect(u8 *arg0, u8 arg1);
void BattleCom_CancelBonusIfCanDealDmg(u8 *arg0, s32 arg1);
void BattlePlan_ApplyPursuitMultiplier(u8 *state, u8 side);
void BattlePlan_ScoreStatIncrease(u8 *plan, u8 side, u8 move, u8 chance, u8 stage, u8 gain);
void BattlePlan_ScoreStatReduction(u8 *plan, u8 side, u8 move, u8 chance, u8 stage, u8 drop);
s32 BattleCom_IsValidConversionSlot(u8 *arg0, u8 arg1);
void BattleCom_ScoreConfusion(void *arg0, u8 arg1, u8 arg2);
void BattleCom_ScoreProtect(void *arg0, u8 arg1);
void BattleCom_SimSwitchSideActiveMon(u8 arg0, u8 arg1);
void BattleCom_InitSimStateForSide(u8 arg0);
u8 BattleCom_GetDecidingSide(void);
u8 * BattleCom_GetSimSideState(u8 arg0);
u8 * BattleCom_GetSimActiveMon(u8 arg0);
s32 BattleCom_TeamHasAliveStatusMask(u8 arg0, u16 arg1);
void BattleCom_LoadSimOwnActiveMon(u8 *arg0, u8 arg1);
void BattleCom_LoadSimOppActiveMon(u8 *arg0, u8 arg1, u8 arg2);
void BattleCom_CacheOwnPartySlot(u8 *arg0, u8 arg1, u8 arg2);
void BattleCom_CacheOppPartySlot(u8 *arg0, u8 arg1, u8 arg2);
s32 BattleCom_SimMonHasType(u8 *arg0, u8 arg1);
s32 BattleRecord_HasPoweredMoveOfType(u8 *record, u8 type);
s32 BattleRecord_HasMove(u8 *record, u8 move);
s32 BattleCom_SimMonHasMoveEffect(u8 *arg0, u8 arg1);
void BattleCom_PopSimSnapshot(void);
void BattleMoveState_RefreshSelectedStats(u8 side);
void BattleMoveState_CopySelectedMoves(u8 side);
void BattleMoveState_UpdateMoveSlot(u8 side, u8 slot);
u8 BattleMoveState_FindStrongestMove(u8 side, u8 category);
void BattleCom_InitTrackedMonRecord(u8 arg0, u8 arg1);
void BattleCom_InitSideTrackedMemory(u8 arg0);
void BattleCom_ClearMonTrackedFlag(u8 arg0, u8 arg1, u8 arg2);
void BattleCom_SetSideTrackedFlag(u8 arg0, u8 arg1);
s32 BattleCom_HasSideTrackedFlag(u8 arg0, u8 arg1);
void BattleCom_ClearSideTrackedFlag(u8 arg0, u8 arg1);
void BattleAnim_EffectSecondaryOwnerAnchorPosition(f32 *position);
f32 BattleAnim_SampleTerrainHeightAndSlope(f32 x, f32 z, f32 *slope);
void BattleAnim_InitializeTerrainGrid(s32 orientation, s16 warmup, s32 duration);
void PhaseGrid16_AddRipple(s16 origin_column, s16 origin_row);
void PhaseGrid16_RecomputeNormal(s32 row, s32 column);
void FlatGrid16_RecomputeNormal(s32 row, s32 column);
Gfx* Gfx_DrawThickLine(Gfx* arg0, Vec3f* arg1, Vec3f* arg2, Vec3f* arg3, f32 arg4, u8 arg5, u8 arg6, u8 arg7, u8 arg8);
void FourStreamTrail_Start(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, u8 arg6, u8 arg7, u8 arg8, u8 arg9, f32 argA, f32 argB, f32 argC, s16 argD);
void OwnerLinkedFourStream_Start(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, u8 arg6, u8 arg7, u8 arg8, u8 arg9, f32 arg10, f32 arg11, f32 arg12, s16 arg13);
void OwnerAnchoredFourStream_Start(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, u8 arg6, u8 arg7, u8 arg8, u8 arg9, f32 argA, f32 argB, f32 argC, s16 argD);
void TrailEffectPool_Start(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, u8 arg6, u8 arg7, u8 arg8, u8 arg9, f32 argA, f32 argB, f32 argC, s16 argD);
void AuxiliaryEffect_Spawn(s16 arg0, f32 arg1, f32 arg2, f32 arg3, s16 arg4, f32 arg5);
Gfx* AuxiliaryEffect_Draw(s16 slot, Gfx* gfx);


extern s32 sBattleAnimScriptBranchIndex;
extern ScriptCommand sBattleAnimScriptCmdTable[];
extern u8 sCamLockedFacingTransforms;
extern u16 sCamPresetPoolStandard[6];
extern BattleCameraStep sCameraStageNoop; // PORT: the port's declaration (merge)
extern u8 *sRadial20PoolBasePtr;
extern u8 sBattleDebugPaused;
extern u8 sBattleDebugStepFrame;
extern S1_unk_D_86002F34_00C sMainBattleCamera, sSubBattleCamera, sSide0ThumbnailCamera, sSide1ThumbnailCamera; // PORT: the port's declaration (merge)
extern struct SceneLoadContext *sSubstituteModelContext; // PORT: the port's declaration (merge)
extern S1_unk_D_86002F34_00C sMainBattleCamera, sSubBattleCamera, sSide0ThumbnailCamera, sSide1ThumbnailCamera; // PORT: the port's declaration (merge)
extern BattleCameraController *sMainCamController; // PORT: the port's declaration (merge)
extern BattleCameraController *sActiveCamController; // PORT: the port's declaration (merge)
extern s32 sActiveCamStageIndex;
extern u8 sHitKoShortenedFlag;
extern u8 sIdleWeatherSpawned;
extern u8 sMoveResourceRequestFlags;
extern u8 sBattleAttackerSide;
extern u8 sBattleDefenderSide;
extern s8 sBattleCurrentMoveType;
extern s8 sBattleCurrentMovePower;
extern u8 sBattleCurrentMoveEffect;
extern u8 sBattleMoveFailed;
extern u8 sBattleDisplayCritResult;
extern u8 sBattleDisplayEffectiveness;
extern u8 sSideDisplayStates[];
extern u8 sBattleSnapshotQueue[];
extern u8 sActiveSnapshotFlags;
extern u8 sIdleCameraStep;
extern struct unk_D_8419A008 D_8419A008[];

/* Accessed through sBattleAnimCurrentOwner in fragment battle_engine; fields are the offsets those accesses use. */
typedef struct unk_D_84190194 {
    /* 0x00 */ char unk_00[0x1E];
    /* 0x1E */ s16 unk_1E;
    /* 0x20 */ s16 unk_20;
    /* 0x22 */ s16 unk_22;
    /* 0x24 */ char unk_24[0x83];
    /* 0xA7 */ u8 unk_A7;
} unk_D_84190194;
extern ActivePokemon *sBattleAnimCurrentOwner; // PORT: the port's declaration (merge)

/* Accessed through sSurfTerrainGridPtr in fragment battle_engine; fields are the offsets those accesses use. */
typedef struct unk_D_84187330 {
    /* 0x00 */ char unk_00[0x4];
    /* 0x04 */ s16 unk_04;
    /* 0x06 */ s16 unk_06;
    /* 0x08 */ s16 unk_08;
    /* 0x0A */ char unk_0A[0x2];
    /* 0x0C */ void *unk_0C;
} unk_D_84187330;
extern u8 *sSurfTerrainGridPtr; // PORT: untyped (was unk_D_84187330 *): the block is allocated and read at N64 offsets

extern u8 *sActiveSnapshotPtr;
extern u8 *sBattleActiveMons[];
extern u8 *sBattleActivePartyMons[];
extern u8 *sBattleAnimAssetPointers[520]; // PORT: sized: the words from 0x8418CA20 up to sBattleAnimResourceList (BattleAnim_ResetAssetTable clears them all); ids
                             // are s16 and move animation tables register ids past 255 (Fire Punch: 434). Unsized, the lift
                             // clips it at sBattleAnimFlatGridTexture; at [256] id 434 overwrote sEffectDisplayPool[3]'s graph links.
extern BattleCameraController *sSubCamController; // PORT: the port's declaration (merge)
/* Trail pool zeroed with 0x5C90 bytes in fragment79_3C60B0.c. */
extern Trail50Effect sBattleVfxSharedArena[];
/* Pointer table indexed as words in fragment79_3BFC40.c/393CA0.c. */
// PORT: D_841951FC is a macro in the port headers
/* 32x32 GfxImage handles from GfxImage_Allocate (depth buffers attached in
   fragment79_379E90.c). */
extern GfxImage *sSide0ThumbnailImage, *sSide1ThumbnailImage; // PORT: the port's declaration (merge)
extern GfxImage *sSide0ThumbnailImage, *sSide1ThumbnailImage; // PORT: the port's declaration (merge)
extern unk_D_84190218 sBattleStageLightTints;
/* Anchor-position table with 0xC-byte entries (three f32 offsets), read as
   ((f32 (*)[3])sParticleSharedAnchors)[idx] in fragment79_373F70.c. */
extern u8 sParticleSharedAnchors[];
/* Accessed through sBattleContext in fragment battle_engine; fields are the offsets those accesses use. */
typedef struct unk_D_841951F0 {
    /* 0x00 */ char unk_00[0x2];
    /* 0x02 */ u8 unk_02;
    /* 0x03 */ char unk_03[0x9BD];
    /* 0x9C0 */ u8 unk_9C0;
    /* 0x9C1 */ u8 unk_9C1;
    /* 0x9C2 */ u8 unk_9C2;
    /* 0x9C3 */ u8 unk_9C3;
    /* 0x9C4 */ u8 unk_9C4;
    /* 0x9C5 */ u8 weatherTurns;
    /* 0x9C6 */ u8 unk_9C6;
    /* 0x9C7 */ u8 isIntroTurn;
    /* 0x9C8 */ u8 unk_9C8;
    /* 0x9C9 */ char unk_9C9[0xB];
    /* 0x9D4 */ void *unk_9D4;
    /* 0x9D8 */ void *unk_9D8;
} unk_D_841951F0;
extern u8 *sBattleContext; // PORT: untyped (was unk_D_841951F0 *): the block is allocated and read at N64 offsets

/* Accessed through sSide0BattleActor in fragment battle_engine; fields are the offsets those accesses use. */
typedef struct unk_D_84191208 {
    /* 0x00 */ char unk_00[0x5BC];
    /* 0x5BC */ s32 unk_5BC;
    /* 0x5C0 */ s32 unk_5C0;
    /* 0x5C4 */ char unk_5C4[0xA8];
    /* 0x66C */ s32 unk_66C;
    /* 0x670 */ s32 unk_670;
    /* 0x674 */ s32 unk_674;
    /* 0x678 */ char unk_678[0x170];
    /* 0x7E8 */ s16 unk_7E8;
    /* 0x7EA */ char unk_7EA[0x2];
    /* 0x7EC */ u16 unk_7EC;
} unk_D_84191208;
extern ActivePokemon *sSide0BattleActor; // PORT: the port's declaration (merge)

/* Accessed through sSide1BattleActor in fragment battle_engine; fields are the offsets those accesses use. */
typedef struct unk_D_8419120C {
    /* 0x00 */ char unk_00[0x1];
    /* 0x01 */ u8 unk_01;
    /* 0x02 */ char unk_02[0x1B];
    /* 0x1D */ u8 unk_1D;
    /* 0x1E */ char unk_1E[0x5A2];
    /* 0x5C0 */ s32 unk_5C0;
    /* 0x5C4 */ char unk_5C4[0x94];
    /* 0x658 */ s16 unk_658;
    /* 0x65A */ char unk_65A[0x12];
    /* 0x66C */ s32 unk_66C;
    /* 0x670 */ s32 unk_670;
    /* 0x674 */ s32 unk_674;
    /* 0x678 */ char unk_678[0x174];
    /* 0x7EC */ u16 unk_7EC;
} unk_D_8419120C;
extern ActivePokemon *sSide1BattleActor; // PORT: the port's declaration (merge)


/* Decomp additions (sync): types and declarations the port header did not have yet. */
typedef struct Func8410056CParticleS8 {
    u8 pad[0x98];
    s8 active;
    u8 tail[3];
} Func8410056CParticleS8;
typedef struct unk_func_841027B4 {
    /* 0x00 */ u8 unk_00[0x18];
    /* 0x18 */ f32 unk_18;
    /* 0x1C */ f32 unk_1C;
    /* 0x20 */ Vec3f unk_20;
    /* 0x2C */ Vec3f unk_2C;
    /* 0x38 */ Vec3f unk_38;
    /* 0x44 */ Vec3f unk_44;
    /* 0x50 */ Vec3f unk_50;
} unk_func_841027B4;
typedef struct unk_func_841204BC {
    /* 0x000 */ u8 unk_000[0x20];
    /* 0x020 */ s16 rotationY;
    /* 0x024 */ Vec3f unk_024;
    /* 0x030 */ u8 unk_030[0x5C0];
    /* 0x5F0 */ Vec3f unk_5F0;
    /* 0x5FC */ u8 unk_5FC[0xC];
    /* 0x608 */ f32 launchSpeed;
    /* 0x60C */ f32 unk_60C;
    /* 0x610 */ f32 swayDamping;
} unk_func_841204BC;
typedef struct {
    u8 unk_00[12];
    s32 amount;
    const u8 *mon;
    const u8 *opponent;
    const u8 *side_record;
    const u8 *other_record;
} Fragment79DamageCalculation;
typedef struct {
    u8 unknown_00[44];
    f32 fovy;
    u8 unknown_30[120];
    Vec3f eye, at;
} Fragment79GridCamera;
typedef struct {
    u8 unk_00[44];
    f32 fovy;
    u8 unk_30[120];
    Vec3f eye, at;
} Fragment79PhaseGridCamera;
typedef struct unk_D_841911E0 {
    /* 0x00 */ S1_unk_D_86002F34_00C *unk_00;
    /* 0x04 */ BattleCameraStage unk_04[7];
    /* 0x3C */ s16 unk_3C;
    /* 0x3E */ s16 unk_3E;
    /* 0x40 */ f32 unk_40;
    /* 0x44 */ f32 unk_44;
    /* 0x48 */ f32 unk_48;
    /* 0x4C */ f32 unk_4C;
    /* 0x50 */ f32 unk_50;
    /* 0x54 */ f32 unk_54;
    /* 0x58 */ f32 unk_58;
    /* 0x5C */ f32 unk_5C;
    /* 0x60 */ f32 unk_60;
    /* 0x64 */ f32 unk_64;
    /* 0x68 */ f32 unk_68;
    /* 0x6C */ f32 unk_6C;
    /* 0x70 */ f32 unk_70;
    /* 0x74 */ f32 unk_74;
    /* 0x78 */ f32 unk_78;
    /* 0x7C */ f32 unk_7C;
    /* 0x80 */ f32 unk_80;
    /* 0x84 */ f32 unk_84;
    /* 0x88 */ f32 unk_88;
    /* 0x8C */ f32 unk_8C;
    /* 0x90 */ s16 unk_90;
    /* 0x92 */ s16 unk_92;
    /* 0x94 */ s16 unk_94;
    /* 0x96 */ s16 unk_96;
    /* 0x98 */ s16 unk_98;
    /* 0x9A */ s16 unk_9A;
    /* 0x9C */ s16 unk_9C;
    /* 0x9E */ s16 unk_9E;
    /* 0xA0 */ s16 unk_A0;
    /* 0xA2 */ s16 unk_A2;
} unk_D_841911E0; // size = 0xA4
typedef struct unk_D_84191200_2D8 {
    /* 0x000 */ S1_unk_D_86002F58_004_000 unk_000;
    /* 0x168 */ u8 unk_168;
    /* 0x169 */ u8 unk_169;
    /* 0x16A */ s16 unk_16A;
    /* 0x16C */ s16 unk_16C;
    /* 0x16E */ u8 unk_16E[2];
} unk_D_84191200_2D8; // size = 0x170
/* Unified side-actor object (sBattleActors[0..1], sSide0BattleActor, sSide1BattleActor; size = 0x7F8). */
typedef struct unk_D_84191200 {
    /* 0x000 */ S1_unk_D_86002F58_004_000 unk_000;
    /* 0x168 */ S1_unk_D_86002F58_004_000 unk_168;
    /* 0x2D0 */ u8 unk_2D0[0x4];
    /* 0x2D4 */ u8 *unk_2D4;
    /* 0x2D8 */ unk_D_84191200_2D8 unk_2D8[2];
    /* 0x5B8 */ u8 unk_5B8[0x4];
    /* 0x5BC */ s32 unk_5BC;
    /* 0x5C0 */ s32 unk_5C0;
    /* 0x5C4 */ u8 unk_5C4[0x20];
    /* 0x5E4 */ Vec3f unk_5E4;
    /* 0x5F0 */ Vec3f unk_5F0;
    /* 0x5FC */ s16 unk_5FC;
    /* 0x5FE */ s16 unk_5FE;
    /* 0x600 */ s16 unk_600;
    /* 0x602 */ s16 unk_602;
    /* 0x604 */ s16 unk_604;
    /* 0x606 */ s16 unk_606;
    /* 0x608 */ f32 unk_608;
    /* 0x60C */ f32 unk_60C;
    /* 0x610 */ u8 unk_610[0x6];
    /* 0x616 */ s8 unk_616;
    /* 0x617 */ s8 unk_617;
    /* 0x618 */ u8 unk_618;
    /* 0x619 */ s8 unk_619;
    /* 0x61A */ u8 unk_61A;
    /* 0x61B */ u8 unk_61B;
    /* 0x61C */ u8 unk_61C;
    /* 0x61D */ u8 unk_61D;
    /* 0x61E */ u8 unk_61E;
    /* 0x61F */ u8 unk_61F;
    /* 0x620 */ u8 unk_620;
    /* 0x621 */ u8 unk_621;
    /* 0x622 */ u8 unk_622;
    /* 0x623 */ s8 unk_623;
    /* 0x624 */ s8 unk_624;
    /* 0x625 */ u8 unk_625;
    /* 0x626 */ u8 unk_626;
    /* 0x627 */ u8 unk_627;
    /* 0x628 */ s16 unk_628;
    /* 0x62A */ s16 unk_62A;
    /* 0x62C */ s16 unk_62C;
    /* 0x62E */ u8 unk_62E[0x6];
    /* 0x634 */ f32 unk_634;
    /* 0x638 */ f32 unk_638;
    /* 0x63C */ f32 unk_63C;
    /* 0x640 */ f32 unk_640;
    /* 0x644 */ f32 unk_644;
    /* 0x648 */ f32 unk_648;
    /* 0x64C */ f32 unk_64C;
    /* 0x650 */ f32 unk_650;
    /* 0x654 */ f32 unk_654;
    /* 0x658 */ s16 unk_658;
    /* 0x65A */ u8 unk_65A[0x2];
    /* 0x65C */ u16 unk_65C;
    /* 0x65E */ u8 unk_65E[0x3];
    /* 0x661 */ u8 unk_661;
    /* 0x662 */ u8 unk_662[0x2];
    /* 0x664 */ s32 unk_664;
    /* 0x668 */ s32 unk_668;
    /* 0x66C */ s32 unk_66C;
    /* 0x670 */ s32 unk_670;
    /* 0x674 */ s32 unk_674;
    /* 0x678 */ u8 *unk_678;
    /* 0x67C */ u8 *unk_67C;
    /* 0x680 */ u8 unk_680[0x1E];
    /* 0x69E */ s16 unk_69E;
    /* 0x6A0 */ s16 unk_6A0;
    /* 0x6A2 */ s16 unk_6A2;
    /* 0x6A4 */ f32 unk_6A4;
    /* 0x6A8 */ f32 unk_6A8;
    /* 0x6AC */ f32 unk_6AC;
    /* 0x6B0 */ u8 unk_6B0[0x138];
    /* 0x7E8 */ s16 unk_7E8;
    /* 0x7EA */ s16 unk_7EA;
    /* 0x7EC */ u16 unk_7EC;
    /* 0x7EE */ u8 unk_7EE[0x6];
    /* 0x7F4 */ u16 unk_7F4;
    /* 0x7F6 */ s8 unk_7F6;
    /* 0x7F7 */ u8 unk_7F7;
} unk_D_84191200; // size = 0x7F8
/* Party / battle slot record (sBattleActivePartyMons[side]; size = 0x58). */
typedef struct unk_D_84195200 {
    /* 0x00 */ u8 unk_00[0x8];
    /* 0x08 */ s32 unk_08;
    /* 0x0A */ /* note: 0x0A overlaps 0x08 if s32; keep 0x08 as u16[2] or check */
    /* 0x0C */ u16 unk_0C;
    /* 0x0E */ u16 unk_0E;
    /* 0x10 */ u16 unk_10;
    /* 0x12 */ u16 unk_12;
    /* 0x14 */ u16 unk_14;
    /* 0x16 */ u16 unk_16;
    /* 0x18 */ u16 unk_18;
    /* 0x1A */ u16 unk_1A;
    /* 0x1C */ u16 unk_1C;
    /* 0x1E */ u16 unk_1E;
    /* 0x20 */ u8 unk_20[0x4];
    /* 0x24 */ u8 unk_24;
    /* 0x25 */ u8 unk_25;
    /* 0x26 */ u16 unk_26;
    /* 0x28 */ u16 unk_28;
    /* 0x2A */ u16 unk_2A;
    /* 0x2C */ u16 unk_2C;
    /* 0x2E */ u16 unk_2E;
    /* 0x30 */ u16 unk_30;
    /* 0x32 */ u16 unk_32;
    /* 0x34 */ u16 unk_34;
    /* 0x36 */ u16 unk_36;
    /* 0x38 */ u16 unk_38;
    /* 0x3A */ u16 unk_3A;
    /* 0x3C */ u16 unk_3C;
    /* 0x3E */ u16 unk_3E;
    /* 0x40 */ u16 unk_40;
    /* 0x42 */ u16 unk_42;
    /* 0x44 */ u16 unk_44;
    /* 0x46 */ u16 unk_46;
    /* 0x48 */ u16 unk_48;
    /* 0x4A */ u16 unk_4A;
    /* 0x4C */ u32 unk_4C;
    /* 0x50 */ ColorAdjustment unk_50;
    /* 0x54 */ u8 unk_54[4];
} unk_D_84195200; // size = 0x58
/* Active side battle state record (sBattleActiveMons[side]; size = 0x58). */
typedef struct unk_D_84195208 {
    /* 0x00 */ u8 unk_00[0xF];
    /* 0x0F */ u8 unk_0F;
    /* 0x10 */ u8 unk_10;
    /* 0x11 */ u8 unk_11;
    /* 0x12 */ u8 unk_12;
    /* 0x13 */ u8 unk_13[0x8];
    /* 0x1B */ u8 unk_1B;
    /* 0x1C */ u8 unk_1C;
    /* 0x1D */ u8 unk_1D[0xF];
    /* 0x2C */ u16 unk_2C;
    /* 0x2E */ u16 unk_2E;
    /* 0x30 */ u16 unk_30;
    /* 0x32 */ u16 unk_32;
    /* 0x34 */ u16 unk_34;
    /* 0x36 */ u16 unk_36;
    /* 0x38 */ u16 unk_38;
    /* 0x3A */ u16 unk_3A;
    /* 0x3C */ u16 unk_3C;
    /* 0x3E */ u16 unk_3E;
    /* 0x40 */ u16 unk_40;
    /* 0x42 */ u16 unk_42;
    /* 0x44 */ u16 unk_44;
    /* 0x46 */ u16 unk_46;
    /* 0x48 */ u16 unk_48;
    /* 0x4A */ u16 unk_4A;
    /* 0x4C */ s32 unk_4C;
    /* 0x50 */ ColorAdjustment unk_50;
    /* 0x54 */ u8 unk_54[4];
} unk_D_84195208; // size = 0x58
/* Widget/state struct used across fragment79_3ADCA0.c (size = 0x30). */
typedef struct unk_3ADCA0 {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 unk_01;
    /* 0x02 */ u8 unk_02[2];
    /* 0x04 */ s32 unk_04;
    /* 0x08 */ u8 unk_08;
    /* 0x09 */ u8 unk_09;
    /* 0x0A */ s16 unk_0A;
    /* 0x0C */ s16 unk_0C;
    /* 0x0E */ u16 unk_0E;
    /* 0x10 */ u16 unk_10;
    /* 0x12 */ s16 unk_12;
    /* 0x14 */ s16 unk_14;
    /* 0x16 */ u16 unk_16;
    /* 0x18 */ u16 unk_18;
    /* 0x1A */ u16 unk_1A;
    /* 0x1C */ u16 unk_1C;
    /* 0x1E */ u16 unk_1E;
    /* 0x20 */ u16 unk_20;
    /* 0x22 */ u8 unk_22;
    /* 0x23 */ u8 unk_23;
    /* 0x24 */ u8 unk_24;
    /* 0x25 */ u8 unk_25;
    /* 0x26 */ u8 unk_26[0x2];
} unk_3ADCA0; // size = 0x28
/* Battle effect/particle node used across fragment79_36F8B0.c and fragment79_375530.c (size = 0xA0). */
typedef struct unk_36F8B0 {
    /* 0x00 */ u8 *unk_00;
    /* 0x04 */ u8 *unk_04;
    /* 0x08 */ u8 *unk_08;
    /* 0x0C */ u8 *unk_0C;
    /* 0x10 */ u8 *unk_10;
    /* 0x14 */ u32 unk_14;
    /* 0x18 */ f32 unk_18;
    /* 0x1C */ f32 unk_1C;
    /* 0x20 */ Vec3f unk_20;
    /* 0x2C */ f32 unk_2C;
    /* 0x30 */ f32 unk_30;
    /* 0x34 */ f32 unk_34;
    /* 0x38 */ f32 unk_38;
    /* 0x3C */ f32 unk_3C;
    /* 0x40 */ f32 unk_40;
    /* 0x44 */ f32 unk_44;
    /* 0x48 */ f32 unk_48;
    /* 0x4C */ f32 unk_4C;
    /* 0x50 */ f32 unk_50;
    /* 0x54 */ f32 unk_54;
    /* 0x58 */ f32 unk_58;
    /* 0x5C */ f32 unk_5C;
    /* 0x60 */ s16 unk_60;
    /* 0x62 */ s16 unk_62;
    /* 0x64 */ s16 unk_64;
    /* 0x66 */ s16 unk_66;
    /* 0x68 */ u16 unk_68;
    /* 0x6A */ Vec3s unk_6A;
    /* 0x70 */ s16 unk_70;
    /* 0x72 */ s16 unk_72;
    /* 0x74 */ s16 unk_74;
    /* 0x76 */ u8 unk_76[0x22];
    /* 0x98 */ s8 unk_98;
    /* 0x99 */ u8 unk_99[0x7];
} unk_36F8B0; // size = 0xA0


/* Decomp additions (sync): types and declarations the port header did not have yet. */
typedef struct { u8 pad_00[0xA8]; f32 eye[3]; } unk_func_84168B00;
#define PARTICLE_COUNT 300
#define MOVE_ANIM_WORD_EFFECT_PERSIST 0x1000
#define MOVE_ANIM_WORD_EFFECT 0x2000
#define MOVE_ANIM_WORD_INDIRECT 0x4000
#define MOVE_ANIM_WORD_LIST 0x8000
#define MOVE_ANIM_RESOURCE_LIST_END 131
typedef struct MoveAnimRecord {
    /* 0x00 */ u16 animWord;      // read by BattleAnim_ProcessPrimaryQueue modes 0 and 1 and by BattleAnim_ProcessSecondaryQueue
    /* 0x02 */ u16 mode2Word;     // read by BattleAnim_ProcessPrimaryQueue mode 2
    /* 0x04 */ u8 *resources;     // resource IDs ended by MOVE_ANIM_RESOURCE_LIST_END
} MoveAnimRecord; // size = 0x8
#define MOVE_ANIM_RECORD_COUNT 304
typedef struct MoveAnimIndirectWords {
    /* 0x00 */ u16 mode0Word; // used by BattleAnim_ProcessPrimaryQueue mode 0
    /* 0x02 */ u16 mode1Word; // used by BattleAnim_ProcessPrimaryQueue mode 1
} MoveAnimIndirectWords; // size = 0x4
#define MOVE_ANIM_EFFECT_COUNT 30
#define MOVE_ANIM_EFFECT_SLOT_COUNT 8

#endif // _FRAGMENT79_H_
