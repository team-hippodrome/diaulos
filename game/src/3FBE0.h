#ifndef _3FBE0_H_
#define _3FBE0_H_

#include "global.h"
#include "geo.h"

typedef struct unk_func_8003F5AC_arg1 {
    /* 0x00 */ u8 species;
    /* 0x01 */ u8 unk_01[5];
    /* 0x06 */ u16 unk_06;
    /* 0x08 */ u8 unk_08[0x2C];
    /* 0x34 */ s8 unk_34[0xC];
    /* 0x40 */ s8 unk_40[0x10];
} unk_func_8003F5AC_arg1;


/* Function prototypes */
ColorAdjustment Model_ComputeNicknameColorVariant(unk_func_8003F5AC_arg1 *arg1);
ColorAdjustment Model_ComputeNicknameColorForSpecies(u8 *arg1, s32 arg2);


void ModelRenderer_InitDisplayRoots(void);
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
// PORT: ModelRenderer_AttachDisplayObjectTo is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
// PORT: Model_SetFogBlendColorAlt is declared in port_types.h
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
// PORT: ModelRenderer_AttachDisplayObjectTo is declared in port_types.h
void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data); // PORT: as defined in src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
// PORT: Model_SetFogBlendColorAlt is declared in port_types.h
void Model_SetEnvMapMode(u8 *arg0, u8 value); // PORT: as defined in src/3FBE0.c
void *ModelAnim_GetAnimatedModelState(void *arg0); // PORT: as defined in src/3FBE0.c
void SceneLoader_InitResourceListRequest(SceneBackgroundRequest *arg0, void *arg1) ; // PORT: the port's declaration (merge)
void func_8003F84C(SceneBackgroundRequest *arg0, void *value1, void *value2) ; // PORT: the port's declaration (merge)
void func_8003F864(SceneBackgroundRequest *arg0) ; // PORT: the port's declaration (merge)
void SceneLoader_PollResourceListRequest(SceneBackgroundRequest *arg0) ; // PORT: the port's declaration (merge)
s32 func_8003F954(u16 value);
s32 Pokemon_GetSmeargleVariant(s32 arg0, u16 arg1);
s32 SceneObject_SetModelVariant(u8 *object, s32 kind, u16 value); // PORT: as defined in src/3FBE0.c

#endif // _3FBE0_H_
