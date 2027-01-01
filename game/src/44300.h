#ifndef _44300_H_
#define _44300_H_

#include "global.h"

typedef struct { s32 x, y, z; } IconVector44300;

struct PokeIconSlot44300;
typedef void (*PokeIconSlotCallback44300)(struct PokeIconSlot44300 *slot);

// One icon of a PokeIcon_CreateRenderList list (0x24 bytes on the N64).
typedef struct PokeIconSlot44300 {
    /* 0x00 */ u16 flags;      // 1: render pending, 2: subject is a party record
    /* 0x02 */ s16 rotationY;  // copied to the model (PokeIcon_SetSlotRotationY)
    /* 0x04 */ u16 fillColor;  // clear color when there is no callback (PokeIcon_SetSlotFillColor)
    /* 0x06 */ s8 frame;       // animation frame (PokeIcon_SetSlotAnimFrame)
    /* 0x07 */ u8 pad07;
    /* 0x08 */ Vec3f position; // SpeciesModel_GetPosition / PokeIcon_SetSlotPosition
    /* 0x14 */ f32 scale;
    /* 0x18 */ GfxImage *image; // color image from GfxImage_Allocate
    /* 0x1C */ intptr_t subject; // species, or the party record when flags & 2
    /* 0x20 */ PokeIconSlotCallback44300 callback;
} PokeIconSlot44300;

typedef struct PokeIconList44300 {
    /* 0x00 */ u16 flags;
    /* 0x02 */ s16 count;
    /* 0x04 */ s16 current;
    /* 0x06 */ s16 delay;
    /* 0x08 */ struct SceneLoadContext *loadContext;
    /* 0x0C */ PokeIconSlot44300 *slots;
    /* 0x10 */ GfxImage *depth; // shared depth image, made when arg0 is not NULL
    /* 0x14 */ u8 *geoRoot;     // PokeIcon_InitRenderScene
    /* 0x18 */ u8 *model;       // D_80094CF0
} PokeIconList44300;


/* Function prototypes */
void PokeIcon_InitRenderScene(PokeIconList44300 *arg0, s32 arg1, s32 arg2);
PokeIconList44300 *PokeIcon_CreateRenderList(struct SceneLoadContext *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 PokeIcon_SetSlotSubject(PokeIconList44300 *arg0, s32 arg1, s32 arg2, intptr_t arg3);
void PokeIcon_SetSlotSpecies(PokeIconList44300 *arg0, s32 arg1, s32 arg2);
void PokeIcon_SetSlotPokemon(PokeIconList44300 *arg0, s32 arg1, void *arg2);
s32 PokeIcon_SetSlotRotationY(PokeIconList44300 *arg0, s32 arg1, s16 arg2);
s32 PokeIcon_SetSlotAnimFrame(PokeIconList44300 *arg0, s32 arg1, s16 arg2);
s32 PokeIcon_SetSlotPosition(PokeIconList44300 *arg0, s32 arg1, void *arg2);
s32 PokeIcon_SetSlotScale(PokeIconList44300 *arg0, s32 arg1, f32 arg2);
s32 PokeIcon_SetSlotFillColor(PokeIconList44300 *arg0, s32 arg1, u16 arg2);
s32 PokeIcon_SetSlotBackdropCallback(PokeIconList44300 *arg0, s32 arg1, PokeIconSlotCallback44300 arg2);
void PokeIcon_RenderSlot(PokeIconList44300 *arg0, s32 arg1);
s32 PokeIcon_UpdateListLoads(PokeIconList44300 *arg0, s32 arg1);
u8 *PokeIcon_GetImage(PokeIconList44300 *arg0, s32 arg1);
s32 PokeIcon_IsListIdle(PokeIconList44300 *arg0);
s32 PokeIcon_SetSlotPose(PokeIconList44300 *arg0, s32 arg1, u8 *arg2, s32 arg3);
void func_80044250(s8 value);

#endif // _44300_H_
