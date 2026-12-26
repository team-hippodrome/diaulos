#include "global.h"
#include "controller.h"
#include "fragment79.h"
#include "geo.h"
#include "DiaulosPort.h"
// ControllerState (//@include/controller.h) read as halfwords: [3] buttonsHeld, [4] buttonsPressed.


// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void GeoRender_AdvanceFrameCounter(void);
void Ui_DrawGradientQuad(s32, s32, s32, s32, u8*, u8*);
void BattleStage_DrawBackdrop(void);
void func_841242B0(u8*, s32, s32);
void Geo_RenderRootNode(u8*);



void func_8410A600(void) {
}

extern u8 sBattleDebugPaused;
extern u8 sBattleDebugStepFrame;
extern void BattleAnim_DispatchLifecycle(s32);
extern void BattleAnim_DispatchCameraLifecycle(s32, S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
extern void BattleThumbnail_DispatchLifecycle(s32, S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
extern void BattleThumbnail_RenderToBuffer(u8 *arg0, void *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38EBD0.c
void BattleScene_UpdateFrame(void) {
extern s32 BattleAnim_DispatchPresentation(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c
    sBattleDebugPaused = 0;
    sBattleDebugStepFrame = 0;
    BattleAnim_DispatchLifecycle(2);
    BattleAnim_DispatchCameraLifecycle(2, &sMainBattleCamera, &sSubBattleCamera);
    BattleThumbnail_DispatchLifecycle(2, &sSide0ThumbnailCamera, &sSide1ThumbnailCamera);
    BattleThumbnail_RenderToBuffer(sSide0ThumbnailRoot, sSide0ThumbnailImage);
    BattleThumbnail_RenderToBuffer(sSide1ThumbnailRoot, sSide1ThumbnailImage);
    BattleAnim_DispatchPresentation(2, &sMainBattleCamera, 0);
}
void BattleScene_UpdateDebugStepFrame(void) {
extern s32 BattleAnim_DispatchPresentation(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c

    func_841242B0(D_80087200, sBattleSceneDebugState + 0x86, sBattleSceneDebugState + 0x88);
    sDebugStepInputReady = 0; // PORT: the N64 stored the v0 the empty function above left
    if (((u16 *)D_80087200)[4] & 0x1000) {
        sBattleDebugPaused = ~sBattleDebugPaused + 2;
    }
    if (sBattleDebugPaused != 0) {
        if ((((u16 *)D_80087200)[3] & 0x4000) && sDebugStepInputReady != 0) {
            sBattleDebugStepFrame = 1;
        } else {
            sBattleDebugStepFrame = 0;
        }
    }
    if (sBattleDebugPaused == 0) {
        BattleAnim_DispatchLifecycle(30);
        BattleAnim_DispatchCameraLifecycle(2, &sMainBattleCamera, &sSubBattleCamera);
        BattleThumbnail_DispatchLifecycle(2, &sSide0ThumbnailCamera, &sSide1ThumbnailCamera);
        BattleThumbnail_RenderToBuffer(sSide0ThumbnailRoot, sSide0ThumbnailImage);
        BattleThumbnail_RenderToBuffer(sSide1ThumbnailRoot, sSide1ThumbnailImage);
        BattleAnim_DispatchPresentation(2, &sMainBattleCamera, 0);
    } else {
        BattleAnim_DispatchLifecycle(30);
        BattleAnim_DispatchCameraLifecycle(2, &sMainBattleCamera, &sSubBattleCamera);
        if (sBattleDebugStepFrame != 0) {
            BattleThumbnail_DispatchLifecycle(2, &sSide0ThumbnailCamera, &sSide1ThumbnailCamera);
        }
        if (sBattleDebugStepFrame != 0) {
            BattleThumbnail_RenderToBuffer(sSide0ThumbnailRoot, sSide0ThumbnailImage);
        }
        if (sBattleDebugStepFrame != 0) {
            BattleThumbnail_RenderToBuffer(sSide1ThumbnailRoot, sSide1ThumbnailImage);
        }
        // FAKE: empty repeated test of sSide1ThumbnailRoot; diff score 80 without it.
        if (sSide1ThumbnailRoot && sSide1ThumbnailRoot && sSide1ThumbnailRoot) {}
        if (sBattleDebugStepFrame != 0) {
            BattleAnim_DispatchPresentation(2, &sMainBattleCamera, 0);
        }
    }
}

extern s32 BattleAnim_DispatchPresentation(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c
void BattleScene_RenderFrame(void) {
    BattleStage_DrawBackdrop();
    if (sBattleDebugPaused == 0) {
        GeoRender_AdvanceFrameCounter();
    } else if (sBattleDebugStepFrame != 0) {
        GeoRender_AdvanceFrameCounter();
    }
    if (sMainBattleCamera.unk_00.unk_01 & 0x10) {
        Geo_RenderRootNode(sBattleMainSceneGraphRoot);
    }
    BattleAnim_DispatchPresentation(5, &sMainBattleCamera, 4);
    if (sSubBattleCamera.unk_00.unk_01 & 0x10) {
        Geo_RenderRootNode(sBattleSplitSceneGraphRoot);
    }
    if (sSubBattleCamera.unk_00.unk_01 & 0x10) {
        if (sSubCamController->unk_9C != 0) {
            // PORT: the line between the two send-out views (top and bottom) runs on to the edges of a widescreen
            // picture; NoCut keeps the 2D shape from being cut at the 4:3 sides. Unchanged at 4:3.
            s32 margin = Port_WideMarginN64();
            if (margin > 0) gDPPortNoCut(D_800D0510++);
            Ui_DrawGradientQuad(-margin, sSubCamController->unk_9C - 1, 320 + 2 * margin, 2, &sSplitDividerTopColor, &sSplitDividerBottomColor);
            if (margin > 0) gDPPortAnchorEnd(D_800D0510++);
        } else {
            Ui_DrawGradientQuad(sSubCamController->unk_9A - 1, 0, 2, 240, &sSplitDividerTopColor, &sSplitDividerBottomColor);
        }
    }
}

extern void BattleAnim_DispatchLifecycle(s32 arg0);
void BattleScene_DispatchDebugDraw(void) {
    BattleAnim_DispatchLifecycle(5);
}

extern s32 BattleAnim_DispatchPresentation(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c
s32 BattleScene_GeoEffectRenderCallback(s32 arg0, u8 *arg1) {
    if (arg0 == 2) {
        // PORT: the node's callback data (was the word at N64 offset 0x14, inside the host node's links): the geo
        // layout passes 3, the step that draws the sprite particles (BattleAnim_RenderPass)
        BattleAnim_DispatchPresentation(5, &sMainBattleCamera, (s32)(intptr_t)((S1_GraphNode *)arg1)->unk_14);
    }
    return 0;
}
void func_8410A9D4_tail_void(void) {
}

/* mkdraft:BattleScene_Init begin */

// PORT: BinArchive_Open is declared in port_types.h
void GeoCamera_SetPerspective(S1_unk_D_86002F34_00C* arg0, f32 arg1, f32 arg2, f32 arg3); // PORT: as defined in src/38A00.c
void GfxImage_AttachDepthBuffer(u8 *arg0, u8 *arg1);// PORT: as defined in game/src/7A50.c
void GfxImage_Initialize(GfxImage *arg0, s32 fmt, s32 size, s32 width, s32 height, uintptr_t img_p);// PORT: as defined in game/src/7A50.c
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void ModelRenderer_InitDisplayRoots(void);
// PORT: BinArchive_GetFile is declared in port_types.h
// PORT: GfxImage_Allocate is declared in port_types.h
s32 RomTable_GetArchiveAddress(s32);
void GeoNode_CreateCamera(void *, u8 *, s32, s32, s32, s32); // PORT: void * where the definition takes a pointer
void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
SceneLoadContext *PokeIcon_AllocLoadContext(u32 flags); // PORT: as defined in src/41B60.c
void *PokeIcon_AllocSpecialModelContext(s32); // PORT: void * where the definition takes a pointer
void PokeIcon_InitResourceArchives(void);
// PORT: func_80041FA0 is declared in port_types.h
// PORT: SceneLoader_WaitModelLoad is declared in port_types.h
void BattleStage_InitMainSceneGraph(s32 arg0, S1_MemoryBlock *arg1, void *arg2);// PORT: as defined in game/src/fragments/battle_engine/fragment79_379450.c
void BattleStage_InitSecondarySceneGraph(s32, S1_MemoryBlock *, void *);
s32 BattleAnim_DispatchPresentation(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c
void BattleAnim_DispatchCameraLifecycle(s32, S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
void BattleAnim_DispatchLifecycle(s32);
void BattleThumbnail_DispatchLifecycle(s32, S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
// PORT: main_pool_alloc is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h
extern u8 *sActiveSnapshotPtr;


void BattleScene_Init(void *arg0, s32 arg1, u8 *arg2) { // PORT: arg2 is the battle state (sActiveSnapshotPtr; was s32)
    GfxImage *temp_v0; // PORT: the pointers here were s32
    GfxImage *sp30;
    S1_MemoryBlock *sp2C;
    s32 pad;
    void *sp24; // PORT: a pointer (was 32-bit)
    S1_MemoryBlock *temp_v0_2;

    sBattleArenaId = arg1;
    // PORT: a GfxImage is 0x18 bytes on the host (0x10 on the N64). With 0x10 its depth_p went over the next pool
    // block's header (prev = NULL), and freeing the display list buffers at the battle's end ran off the pool's chain.
    temp_v0 = main_pool_alloc(sizeof(GfxImage), 0);
    sp30 = temp_v0;
    // PORT: the stage context's first image's depth image's pixels (read at N64 offsets 0x18, 0xC, 8)
    GfxImage_Initialize(temp_v0, 0, 2, 0x20, 0x20, (uintptr_t)((GfxImage *)((GfxImage *)((StageContextRecord *)arg0)->images[0])->depth_p)->img_p);
    sSide0ThumbnailImage = GfxImage_Allocate(0, 2, 0x20, 0x20, 0);
    sSide1ThumbnailImage = GfxImage_Allocate(0, 2, 0x20, 0x20, 0);
    GfxImage_AttachDepthBuffer(sSide0ThumbnailImage, sp30);
    GfxImage_AttachDepthBuffer(sSide1ThumbnailImage, sp30);
    GeoNode_CreateCamera(0, &sMainBattleCamera, 0, 0x14, 0x140, 0x64);
    GeoNode_CreateCamera(0, &sSubBattleCamera, 0, 0x78, 0x140, 0x64);
    GeoNode_CreateCamera(0, &sMainBattleCamera, 0, 0, 0x140, 0xF0);
    GeoNode_CreateCamera(0, &sSide0ThumbnailCamera, 0x1E, -0x50, 0x20, 0x20);
    GeoNode_CreateCamera(0, &sSide1ThumbnailCamera, 0x104, -0x50, 0x20, 0x20);
    GeoCamera_SetPerspective(&sMainBattleCamera, 45.0f, 20.0f, 6400.0f);
    GeoCamera_SetPerspective(&sSubBattleCamera, 45.0f, 20.0f, 6400.0f);
    GeoCamera_SetPerspective(&sSide0ThumbnailCamera, 10.0f, 10.0f, 1280.0f);
    GeoCamera_SetPerspective(&sSide1ThumbnailCamera, 10.0f, 10.0f, 1280.0f);
    sSubBattleCamera.unk_00.unk_01 = sSubBattleCamera.unk_00.unk_01 & 0xFFEF;
    ModelRenderer_InitDisplayRoots();
    PokeIcon_InitResourceArchives();
    sp24 = BinArchive_GetFile(BinArchive_Open(RomTable_GetArchiveAddress(0x10), 0, 1, 1), arg1);
    temp_v0_2 = MainPool_AllocState(main_pool_get_available(), 0);
    sp2C = temp_v0_2;
    BattleStage_InitMainSceneGraph(arg1, temp_v0_2, sp24);
    BattleStage_InitSecondarySceneGraph(arg1, sp2C, sp24);
    sSide0ThumbnailRoot = process_geo_layout(sp2C, sSide0ThumbnailGeoLayout);
    sSide1ThumbnailRoot = process_geo_layout(sp2C, sSide1ThumbnailGeoLayout);
    MainPool_FinalizeAllocation(sp2C);
    BattleAnim_DispatchLifecycle(0);
    BattleAnim_DispatchCameraLifecycle(0, &sMainBattleCamera, &sSubBattleCamera);
    BattleThumbnail_DispatchLifecycle(0, &sSide0ThumbnailCamera, &sSide1ThumbnailCamera);
    BattleAnim_DispatchPresentation(0, &sMainBattleCamera, 0);
    sSide0BattleActor->unk_5C0 = PokeIcon_AllocLoadContext(5);
    sSide1BattleActor->unk_5C0 = PokeIcon_AllocLoadContext(5);
    sMoveVfxLoadContext = PokeIcon_AllocLoadContext(2);
    sSubstituteModelContext = PokeIcon_AllocSpecialModelContext(0xFC);
    sSide0BattleActor->unk_5BC.word = 0;
    func_80041FA0(sSubstituteModelContext, 0xFC, *(Func80041FA0State *)&sSide0BattleActor->unk_5BC.bytes);
    SceneLoader_WaitModelLoad(sSubstituteModelContext);
    sSpeciesCueArchive = BinArchive_Open(RomTable_GetArchiveAddress(0), 0, 1, 1);
    sActiveSnapshotPtr = arg2;
    BattleAnim_DispatchLifecycle(3);
    BattleAnim_DispatchCameraLifecycle(3, &sMainBattleCamera, &sSubBattleCamera);
    BattleThumbnail_DispatchLifecycle(3, &sSide0ThumbnailCamera, &sSide1ThumbnailCamera);
    BattleAnim_DispatchPresentation(3, &sMainBattleCamera, 0);
    *(s16 *)(sBattleSceneDebugState + 0x82) = 0;
    *(s16 *)(sBattleSceneDebugState + 0x80) = 0;
}
/* mkdraft:BattleScene_Init end */

s32 func_8410AE34(s32 arg0, s32 arg1) {
    return 0;
}
