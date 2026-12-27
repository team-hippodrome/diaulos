#ifndef _43700_H_
#define _43700_H_

#include "global.h"

// The pending preview selection: flags bit 0 means value is a party record (else a species), bit 1 a load is pending.
// PORT: value is pointer-wide (was u32); ModelPreview_RefreshSelection reads the record back through it.
typedef struct PreviewSelectionRecord {
    u16 flags, unknown02;
    intptr_t value;
} PreviewSelectionRecord;

typedef struct ModelPreviewState {
    u16 flags, clearColor;
    s16 width, height;
    void *callback;
    s16 countdown, rotationStep;
    f32 scale;
    void *resource;
    void *layout;
    u8 *model;
    u8 *image;
    u8 *depth;
    PreviewSelectionRecord selection;
} ModelPreviewState;



#include "229E0.h" // PORT: SceneAnimationResource (one definition: the copy that was here clashed with it), S1_GraphNode


/* Function prototypes */
s32 ModelPreview_CaptureGeoNode(s32 arg0, void *arg1); // PORT: arg1 is the node
void ModelPreview_ClearSelection(PreviewSelectionRecord *arg0);
void ModelPreview_StoreSelection(PreviewSelectionRecord *arg0, s32 arg1, intptr_t arg2, s32 *arg3, s32 *arg4);
void ModelPreview_ClearSelectionPending(PreviewSelectionRecord *arg0);
void ModelPreview_BuildScene(u8 *arg0, s16 arg1, s16 arg2, s32 arg3, s32 arg4);
ModelPreviewState * ModelPreview_Create(void *resource, s32 width, s32 height);
s32 ModelPreview_SetClearColor(u8 *arg0, u16 arg1);
s32 ModelPreview_SetBackgroundCallback(u8 *arg0, void *arg1); // PORT: arg1 is the callback
void ModelPreview_RefreshSelection(void *state);
s32 ModelPreview_SetSelection(u8 *root, s32 from_record, intptr_t value, s32 load);
void ModelPreview_SetPokemon(void* arg0, void* arg1);
s32 ModelPreview_SetSpecies(void *state, s32 species);
void ModelPreview_SelectSpeciesNoLoad(void* arg0, void* arg1);
s32 ModelPreview_TryCopySelection(ModelPreviewState *dest, ModelPreviewState *source);
s32 ModelPreview_PollModelLoad(u8 *arg0);
void ModelPreview_ApplyEditControls(ModelPreviewState *state);
s32 func_80043444(u8 *arg0);
void ModelPreview_UpdateAutoRotation(u8 *state);
u8 *ModelPreview_Render(u8 *arg0); // PORT: returns the image's pixels
void func_800436CC(s32 value);
s32 func_800436E8(void);

#endif // _43700_H_
