#ifndef _FRAGMENT26_H_
#define _FRAGMENT26_H_

#include "global.h"
#include <stddef.h>
#include "229E0.h" // PORT: the host graph node and model-part types

/*
 * PORT: material data. The event-5 geo callbacks (func_8100338C and its siblings) and the battle engine's effect models
 * (func_8100348C) describe a node's combiner, colors, texture animation and geometry mode with a tree of records in the
 * model data: DispatchLayers26 -> DispatchLayer26 -> {ParticleTextureBase26, DispatchAnimation26, DispatchColor26,
 * DispatchGeometry26}, the animation -> {ParticleTileSettings26, DispatchTrack26, ParticleTextureSequence26}. In ROM
 * models the records are big-endian with 32-bit N64 addresses; Port_PdlDecodeLayers (fragment26_15EA30.c) reads them
 * into these types, with host pointers, before the decomp code walks them. The Particle*26 types are the decomp's
 * other views of the same records (a color track is read as ParticleColorTrack26, ParticleSplineFive26, ...).
 */

typedef struct { u8 pad_00[4]; s16 count; u8 pad_06[2]; s16 *values; } Func810006C4Table;

typedef struct {
    u8 pad[8];
    s16 *times;
    u8 *values;
} ParticleFiveChannelTrack26;

typedef struct {
    u8 pad[8];
    s16 *times;
    u8 padC[4];
    u8 *colors;
} ParticleColorTrack26;

typedef struct {
    u8 pad[4];
    s16 count;
    u8 pad6[2];
    s16 *times;
    u8 *values;
} ParticleSplineFive26;

typedef struct {
    u8 pad[4];
    s16 count;
    u8 pad6[2];
    s16 *times;
    u8 padC[4];
    u8 *values;
} ParticleSplineColors26;

typedef struct {
    u8 format;
    u8 size;
    u8 cms;
    u8 cmt;
    u8 masks;
    u8 maskt;
    u8 shifts;
    u8 shiftt;
    s16 width;
    s16 height;
} ParticleTextureTile26;

typedef struct {
    u32 count;
    void **textures;
} ParticleTextureSequence26;

typedef struct {
    s16 values[6];
} ParticleTileSettings26;

typedef struct {
    s16 unused;
    s16 mode;
    ParticleTileSettings26 *tile;
    void *unused8; // the color track (DispatchAnimation26.track)
    ParticleTextureSequence26 *sequence;
} ParticleTextureAnimation26;

typedef struct {
    void *texture; // an N64 address (the display list translator resolves it)
    u32 unused4;   // nonzero: the texture uses an RGBA16 TLUT
    ParticleTextureTile26 *tile; // PORT: the tile settings (was u32 format, cast to a pointer by func_8100124C)
} ParticleTextureBase26;

typedef struct {
    ParticleTextureBase26 *base;
    ParticleTextureAnimation26 *animation;
} ParticleTextureSettings26;

typedef struct {
    u8 colorA0;
    u8 colorB0;
    u8 colorC0;
    u8 colorD0;
    u8 alphaA0;
    u8 alphaB0;
    u8 alphaC0;
    u8 alphaD0;
    u8 colorA1;
    u8 colorB1;
    u8 colorC1;
    u8 colorD1;
    u8 alphaA1;
    u8 alphaB1;
    u8 alphaC1;
    u8 alphaD1;
} ParticleCombineFields26;

typedef struct { s16 first; s16 second; } Func810023ACRangeA;

// PORT: the particle's frame counter (N64 byte 0x7F); was a flat view {pad[0x7F]; value}
typedef BattleParticle Func810023ACInputA;

typedef struct { u8 r; u8 g; u8 b; u8 a; u8 lod; } DispatchPrim26;

typedef struct { ParticleCombineFields26 *combine; DispatchPrim26 *prim; Color_RGBA8 *env; } DispatchColor26;

typedef struct { s16 type; s16 count; s16 keys; s16 pad; s16 *times; DispatchPrim26 *prim; Color_RGBA8 *env; } DispatchTrack26;

typedef struct { s16 selector; s16 mode; void *tile; DispatchTrack26 *track; void *sequence; } DispatchAnimation26;

typedef struct { u32 geometry; u16 s; u16 t; } DispatchGeometry26;

typedef struct { ParticleTextureBase26 *base; DispatchAnimation26 *animation; DispatchColor26 *color; DispatchGeometry26 *geometry; } DispatchLayer26;

typedef struct { DispatchLayer26 *primary; DispatchLayer26 *secondary; } DispatchLayers26;

// PORT: the decomp's views of a color track and a layer must fall on the host DispatchTrack26/DispatchLayer26 fields
_Static_assert(offsetof(Func810006C4Table, count) == offsetof(DispatchTrack26, keys), "");
_Static_assert(offsetof(Func810006C4Table, values) == offsetof(DispatchTrack26, times), "");
_Static_assert(offsetof(ParticleFiveChannelTrack26, values) == offsetof(DispatchTrack26, prim), "");
_Static_assert(offsetof(ParticleColorTrack26, colors) == offsetof(DispatchTrack26, env), "");
_Static_assert(offsetof(ParticleSplineFive26, values) == offsetof(DispatchTrack26, prim), "");
_Static_assert(offsetof(ParticleSplineColors26, values) == offsetof(DispatchTrack26, env), "");
_Static_assert(offsetof(ParticleTextureAnimation26, tile) == offsetof(DispatchAnimation26, tile), "");
_Static_assert(offsetof(ParticleTextureAnimation26, sequence) == offsetof(DispatchAnimation26, sequence), "");
_Static_assert(offsetof(ParticleTextureSettings26, animation) == offsetof(DispatchLayer26, animation), "");

DispatchLayers26 *Port_PdlDecodeLayers(const void *data);
DispatchTrack26 *Port_PdlDecodeTrack(const void *data);

// PORT: the particle a part draws for (fragment79's BattleParticle, prim colour at N64 0x84, env at 0x8B); was a flat
// view with the N64 offsets, which miss the fields on the host, where the particle's leading pointers are wider
typedef BattleParticle DispatchObject26;

typedef union { s16 packed; struct { s8 red, green, blue; u8 alpha; } color; } ParticleVertexTail26;

typedef struct { s16 xyz[3]; u16 flag; s16 uv[2]; ParticleVertexTail26 tail; } ParticleVertex26;

// PORT: the particle whose prim alpha (N64 byte 0x87) scales the copied vertices; was a flat view {pad[0x87]; opacity}
typedef BattleParticle ParticleOpacityCopy26;

typedef struct { s16 pad; s16 count; ParticleVertex26 *source; ParticleOpacityCopy26 *object; } ParticleCopyShort26;

// The first two fields of a color track (DispatchTrack26.type and .count), as func_81003680 reads them.
typedef struct { s16 mode; s16 period; } ParticleSettings26;

// PORT: the callback data of this library's geo callbacks comes from the ROM's model data: big-endian, with 32-bit N64
// addresses. Port_PdlWords reads the address lists (display lists, textures) as words; they stay N64 addresses, which
// the display list translator resolves when it draws them (as the geo layout processor keeps them, 40600.c).
// (Was a u32 * read in host order, and pad[0x14] node views: on the host the graph node is 0x30 bytes.)
typedef struct DisplayListAddresses26 {
    /* 0x00 */ uintptr_t segments[2];
    /* 0x08 */ uintptr_t textures[8];
} DisplayListAddresses26; // N64: 2 + n words

void Port_PdlWords(const void *data, uintptr_t *out, s32 count);
DisplayListAddresses26 Port_PdlAddresses(const void *data);

// A display-list graph node (S1_unk_D_86002F34_alt7 and the other nodes with a Gfx * at unk_18): the callback data is
// S1_GraphNode.unk_14, the built display list follows the node header. (Was a flat N64 view {pad[0x14]; data; gfx}.)
#define PDL_NODE_WITH_DATA(type, name)                    \
    union {                                               \
        S1_GraphNode node;                                \
        struct {                                          \
            u8 pad_[offsetof(S1_GraphNode, unk_14)];      \
            type name;                                    \
        };                                                \
    }

typedef struct DisplayListState26 {
    PDL_NODE_WITH_DATA(void *, addresses);
    /* 0x18 */ Gfx *gfx;
} DisplayListState26;
_Static_assert(offsetof(DisplayListState26, gfx) == offsetof(S1_unk_D_86002F34_alt7, unk_18),
               "DisplayListState26.gfx must be the display-list node's unk_18");

// The callback data of DisplayList_SetFlagInRange/OutOfRange: three u16 (big-endian in ROM models).
typedef struct AnimationFrameRange26 {
    /* 0x00 */ u16 animationId;
    /* 0x02 */ u16 firstFrame;
    /* 0x04 */ u16 lastFrame;
} AnimationFrameRange26; // size = 0x6

typedef struct {
    s16 active; u8 pad_02[2];
    Vec3f position; Vec3f velocity; Vec3f scale;
    s16 misc; u8 pad_2A[2];
} Func81003E60State;

typedef struct {
    u8 pad[8];
    u32 pool; // PORT: the slot pool's N64 address, big-endian in the model data: read with F26_HEADER_POOL (was u8 *)
} Func81003ECCHeaderRetry;
// PORT: the header lives in the loaded model data (raw big-endian); its pool word is an N64 address
#include "port_endian.h"
#include "memmap.h"
// (a null word stays NULL: Util_ConvertAddrToVirtAddr maps 0 to 0x80000000)
static inline void *F26_HeaderPool(const void *header) {
    u32 addr = Port_ReadBE32((const u8 *)header + 8);
    return addr != 0 ? (void *)Util_ConvertAddrToVirtAddr(addr) : NULL;
}
#define F26_HEADER_POOL(header) F26_HeaderPool(header)

typedef struct {
    s16 active;
    u8 pad_02[2];
    u8 data[0x28];
} Func81003E60StateRetry;

typedef struct {
    u8 unknown[6];
    s16 enabled;
    u32 pool; // PORT: see F26_HEADER_POOL (was u8 *)
} ParticlePoolHeader26;

typedef struct {
    s16 frames[6];
} ParticleTriggerFrames26;

typedef struct { s16 active; u8 data[0x2A]; } Func81005480Slot;

typedef struct { f32 mf[4][4]; } ParticleMatrixF26;

// PORT: N64 addresses read from the model data (Port_PdlWords; were u32)
typedef struct { uintptr_t setup, geometry; uintptr_t textures[8]; } ParticleRenderResources26;

typedef struct { u8 unknown[2]; u8 flags; } ParticleRenderFlags26;

typedef struct {
    /* 0x00 */ s16 unk_00;
    /* 0x04 */ uintptr_t unk_04[8]; // PORT: N64 texture addresses, widened (were u32 in the model data)
} unk_func_81005E00;

/* Function prototypes */
u32 ParticleGfx_GetFrameDivisor(s32 arg0);
void func_810001D4(Gfx *gfx, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u32 arg7);
void func_81000248(Gfx *gfx, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u32 arg7);
Gfx * ParticleGfx_LoadTextureBlock4ToList(Gfx *gfx, u8 *texture, s32 fmt, s32 width, s32 height, s32 cms, s32 cmt, s32 masks, s32 maskt, s32 shifts, s32 shiftt);
void ParticleGfx_LoadTextureI4ToList(Gfx *gfx, u8 *texture, s32 width, s32 height);
u8 func_81000550(u8 firstTime, u8 secondTime, u8 firstValue, u8 secondValue, u8 position);
s16 func_810006C4(Func810006C4Table *arg0, u32 arg1);
u8 * func_8100072C(u8 *dest, void *settings, u32 frame);
u8 * func_81000894(u8 *dest, void *settings, u32 frame);
u8 func_810009C0(s32 count, u8 *times, u8 *values, u8 frame);
u8 * func_81000E54(u8 *dest, ParticleSplineFive26 *settings, u32 frame);
u8 * func_8100107C(u8 *dest, ParticleSplineColors26 *settings, u32 frame);
Gfx * func_8100124C(Gfx *gfx, void *texture, ParticleTextureTile26 *settings, s32 tmem, s32 tile);
Gfx * func_81001F14(Gfx *gfx, ParticleTextureSettings26 *settings, s32 format, s32 tile, u32 frame);
void func_810020E0(Gfx *gfx, ParticleCombineFields26 *values, s32 mode, u8 selector);
s32 func_810023AC(DispatchLayer26 *arg0, u8 *arg1, S1_unk_D_86002F58_004_000 *arg2);
Gfx *func_810024E0(Gfx *address, void *layerData, s32 mode, u8 *explicitObject, u8 selector);
void func_8100338C(s32 arg0, S1_GraphNode *state);
void func_810033DC(s32 arg0, S1_GraphNode *state);
void func_8100343C(s32 arg0, S1_GraphNode *state);
void func_8100348C(u8 *arg0, void *arg1);
void func_810034C0(s32 arg0, S1_GraphNode *state);
void func_81003510(s32 arg0);
void func_81003524(s32 arg0, s32 arg1);
void func_81003680(s32 event, SceneDirectionalLight *node);
void func_81003750(u8 *arg0, s32 arg1);
void func_8100375C(u8 *arg0, s32 arg1);
s32 func_81003768(s32 event, u8 *node);
void DisplayList_InitIndexedTextureSegment(s32 arg0, DisplayListState26* state);
void DisplayList_InitTwoSegmentChain(s32 arg0, DisplayListState26* state);
void func_810039CC(s32 arg0, DisplayListState26* state);
void DisplayList_BuildOptionalPlusSegment(Gfx *gfx, DisplayListAddresses26 *addresses);
void func_81003A74(s32 arg0, DisplayListState26 *state);
Gfx * DisplayList_BuildSelectedTextureSegment(Gfx *gfx, uintptr_t *textures, s32 index);
void DisplayList_InitSelectedTextureSegment(s32 arg0, DisplayListState26 *state);
void DisplayList_SetFlagInRange(s32 arg0, S1_GraphNode *arg1);
void DisplayList_SetFlagOutOfRange(s32 arg0, S1_GraphNode *arg1);
void func_81003D50(S1_unk_D_86002F34_alt10 *node, s32 frame, void *track);
void func_81003DAC(s32 arg0, S1_unk_D_86002F34_alt10 *node);
void func_81003ECC(void *context);
void func_81003F44(void);
void Particle31_SpawnSpeciesEffect(Func81003E60State *slot);
void Particle31_UpdateSpeciesEffectTrigger(Func81003E60State *slot);
Gfx * Particle31_BuildDisplayList(Gfx *gfx, Func81005480Slot *slots, void *arg2, s16 arg3);
void Particle31_DisplayListCallback(s32 phase, DisplayListState26 *state);
void func_81005628(u8 *arg0);
void func_81005758(S1_unk_D_86002F58_004_000 *model, u8 *data);
void DisplayList_BuildScrollingDualTexture(Gfx *gfx, uintptr_t *textures);
void DisplayList_InitScrollingDualTexture(s32 phase, DisplayListState26 *state);
void func_81005E00(Gfx *gfx, unk_func_81005E00 *arg1);
void func_81005F38(s32 arg0, DisplayListState26 *state);
s32 func_81005F80(s32 arg0, void *arg1);
void func_81005FB0(u8 *arg0, s32 arg1);
void func_81005FBC(u8 *arg0, s32 arg1);
void func_81005FC8(u8 *arg0, s32 arg1);
void func_81005FE0(u8 *arg0, s32 arg1);
void func_81005FF8(u8 *arg0, s32 arg1);
void func_8100600C(u8 *arg0, s32 arg1);

#endif // _FRAGMENT26_H_
