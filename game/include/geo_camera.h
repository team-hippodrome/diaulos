#ifndef GEO_CAMERA_H
#define GEO_CAMERA_H
// PORT: the graph node and geo camera types, split out of 229E0.h so that code which cannot include all of
// 229E0.h (fragment79, whose files declare many of its functions locally) can type cameras with them.
#include "ultra64.h"
#include "color.h"

typedef Vec3f S1_Vec3f;
typedef Color_RGBA8_u32 S1_Color_RGBA8_u32;
typedef struct S1_GraphNode S1_GraphNode;
typedef struct S1_unk_D_86002F34_00C S1_unk_D_86002F34_00C;
typedef struct S1_unk_D_86002F34_00C_040 S1_unk_D_86002F34_00C_040;
typedef struct S1_unk_D_86002F34_00C_0CC S1_unk_D_86002F34_00C_0CC;
typedef struct S1_unk_D_86002F34_00C_060 S1_unk_D_86002F34_00C_060;
typedef struct S1_unk_D_86002F34_00C_024 S1_unk_D_86002F34_00C_024;
typedef struct S1_unk_D_86002F34_00C_018 S1_unk_D_86002F34_00C_018;
typedef s32 (*S1_func_D_86002F34_000_010)(s32, struct S1_GraphNode*);
// PORT: Util_ConvertAddrToVirtAddr is declared in memmap.h
struct S1_GraphNode {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 unk_01;
    /* 0x02 */ u8 unk_02;
    /* 0x03 */ u8 unk_03;
    /* 0x04 */ struct S1_GraphNode* unk_04;
    /* 0x08 */ struct S1_GraphNode* unk_08;
    /* 0x0C */ struct S1_unk_D_86002F34_00C* unk_0C;
    /* 0x10 */ S1_func_D_86002F34_000_010 unk_10;
    /* 0x14 */ void* unk_14;
};
struct S1_unk_D_86002F34_00C_040 {
    /* 0x00 */ Mtx* mtx;
    /* 0x04 */ f32 l;
    /* 0x08 */ f32 r;
    /* 0x0C */ f32 b;
    /* 0x10 */ f32 t;
    /* 0x14 */ f32 n;
    /* 0x18 */ f32 f;
    /* 0x1C */ f32 scale;
};
struct S1_unk_D_86002F34_00C_0CC {
    /* 0x00 */ u16 unk_00;
    /* 0x02 */ u16 unk_02;
    /* 0x04 */ S1_Color_RGBA8_u32 color;
    /* 0x08 */ u16 unk_08;
    /* 0x0A */ u16 unk_0A;
    /* 0x0C */ s16 unk_0C;
    /* 0x0E */ s16 unk_0E;
    /* 0x10 */ s16 unk_10;
    /* 0x12 */ s16 unk_12;
    /* 0x14 */ s16 unk_14;
    /* 0x16 */ s16 unk_16;
    /* 0x18 */ s16 unk_18;
    /* 0x1A */ s16 unk_1A;
    /* 0x1C */ u8* texture;
};
struct S1_unk_D_86002F34_00C_024 {
    /* 0x00 */ Mtx* mtx;
    /* 0x04 */ u16 perspNorm;
    /* 0x08 */ f32 fovy;
    /* 0x0C */ f32 aspect;
    /* 0x10 */ f32 near;
    /* 0x14 */ f32 far;
    /* 0x18 */ f32 scale;
};
struct S1_unk_D_86002F34_00C_060 {
    /* 0x00 */ MtxF* p_mtxf;
    /* 0x04 */ MtxF mtxf;
    /* 0x44 */ LookAt* lookat;
    /* 0x48 */ S1_Vec3f eye;
    /* 0x54 */ S1_Vec3f at;
    /* 0x60 */ S1_Vec3f up;
};
struct S1_unk_D_86002F34_00C_018 {
    /* 0x00 */ Vp* vp;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 width;
    /* 0x0A */ s16 height;
};
struct S1_unk_D_86002F34_00C {
    /* 0x00 */ S1_GraphNode unk_00;
    /* 0x18 */ S1_unk_D_86002F34_00C_018 unk_18;	//	viewPort
    /* 0x24 */ S1_unk_D_86002F34_00C_024 unk_24;	//	projection
    /* 0x40 */ S1_unk_D_86002F34_00C_040 unk_40;
    /* 0x60 */ S1_unk_D_86002F34_00C_060 unk_60;	//	camera
    /* 0xCC */ S1_unk_D_86002F34_00C_0CC unk_CC;
    /* 0xEC */ char unkEC[0x4];
};
// A directional light graph node (moved here from 229E0.h for the light callbacks in fragments 67 and 79, which
// wrote its colour and angles at N64 offsets 0x18 / 0x1C / 0x1E).
typedef Vec3s S1_Vec3s;
typedef struct {
    S1_GraphNode node;
    S1_Color_RGBA8_u32 color;
    s16 pitch;
    s16 yaw;
    S1_Vec3s direction;
    u16 pad26;
    u8 red;
    u8 green;
    u8 blue;
    u8 overrideDirection;
} SceneDirectionalLight;
// The model frame node (D_80094910), moved here from 229E0.h for fragment79.
typedef struct {
    S1_GraphNode node; // PORT: the graph node header (was u8 pad[0x1A], N64 offsets), as Stadion's unk_D_86002F34_alt1
    s16 unk_18;
    u16 unk_1A;
    s8 lightCount;
    s8 unknown1D;
    s8 activeLights;
    s8 extraGeometryMode;
    u32 unknown20;
    Lights7 *lights;
} ModelFrame;
extern ModelFrame *D_80094910;
#endif
