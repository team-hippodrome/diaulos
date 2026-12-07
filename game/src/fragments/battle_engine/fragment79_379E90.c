#include "global.h"
#include "controller.h"
#include "fragment79.h"
#include "geo.h"
#include "DiaulosPort.h"
// ControllerState (//@include/controller.h) read as halfwords: [3] buttonsHeld, [4] buttonsPressed.


// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void GeoRender_AdvanceFrameCounter(void);
void Ui_DrawGradientQuad(s32, s32, s32, s32, u8*, u8*);
void func_8410A444(void);
void func_841242B0(u8*, s32, s32);
void Geo_RenderRootNode(u8*);



void func_8410A600(void) {
}

extern u8 D_84190410;
extern u8 D_84190411;
extern void func_8411DBF4(s32);
extern void func_84111868(s32, S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
extern void func_8411F694(s32, S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
extern void func_8411F340(u8 *arg0, void *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38EBD0.c
void func_8410A608(void) {
extern s32 func_8410580C(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c
    D_84190410 = 0;
    D_84190411 = 0;
    func_8411DBF4(2);
    func_84111868(2, &D_84190428, &D_841910E0);
    func_8411F694(2, &D_84190230, &D_84190320);
    func_8411F340(D_8419041C, D_84190414);
    func_8411F340(D_84190420, D_84190418);
    func_8410580C(2, &D_84190428, 0);
}
void func_8410A6A4(void) {
extern s32 func_8410580C(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c

    func_841242B0(D_80087200, D_84193FA0 + 0x86, D_84193FA0 + 0x88);
    D_84193FA4 = 0; // PORT: the N64 stored the v0 the empty function above left
    if (((u16 *)D_80087200)[4] & 0x1000) {
        D_84190410 = ~D_84190410 + 2;
    }
    if (D_84190410 != 0) {
        if ((((u16 *)D_80087200)[3] & 0x4000) && D_84193FA4 != 0) {
            D_84190411 = 1;
        } else {
            D_84190411 = 0;
        }
    }
    if (D_84190410 == 0) {
        func_8411DBF4(30);
        func_84111868(2, &D_84190428, &D_841910E0);
        func_8411F694(2, &D_84190230, &D_84190320);
        func_8411F340(D_8419041C, D_84190414);
        func_8411F340(D_84190420, D_84190418);
        func_8410580C(2, &D_84190428, 0);
    } else {
        func_8411DBF4(30);
        func_84111868(2, &D_84190428, &D_841910E0);
        if (D_84190411 != 0) {
            func_8411F694(2, &D_84190230, &D_84190320);
        }
        if (D_84190411 != 0) {
            func_8411F340(D_8419041C, D_84190414);
        }
        if (D_84190411 != 0) {
            func_8411F340(D_84190420, D_84190418);
        }
        // FAKE: empty repeated test of D_84190420; diff score 80 without it.
        if (D_84190420 && D_84190420 && D_84190420) {}
        if (D_84190411 != 0) {
            func_8410580C(2, &D_84190428, 0);
        }
    }
}

extern s32 func_8410580C(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c
void func_8410A884(void) {
    func_8410A444();
    if (D_84190410 == 0) {
        GeoRender_AdvanceFrameCounter();
    } else if (D_84190411 != 0) {
        GeoRender_AdvanceFrameCounter();
    }
    if (D_84190428.unk_00.unk_01 & 0x10) {
        Geo_RenderRootNode(D_8419020C);
    }
    func_8410580C(5, &D_84190428, 4);
    if (D_841910E0.unk_00.unk_01 & 0x10) {
        Geo_RenderRootNode(D_84190210);
    }
    if (D_841910E0.unk_00.unk_01 & 0x10) {
        if (D_841911E4->unk_9C != 0) {
            // PORT: the line between the two send-out views (top and bottom) runs on to the edges of a widescreen
            // picture; NoCut keeps the 2D shape from being cut at the 4:3 sides. Unchanged at 4:3.
            s32 margin = Port_WideMarginN64();
            if (margin > 0) gDPPortNoCut(D_800D0510++);
            Ui_DrawGradientQuad(-margin, D_841911E4->unk_9C - 1, 320 + 2 * margin, 2, &D_84183870, &D_84183874);
            if (margin > 0) gDPPortAnchorEnd(D_800D0510++);
        } else {
            Ui_DrawGradientQuad(D_841911E4->unk_9A - 1, 0, 2, 240, &D_84183870, &D_84183874);
        }
    }
}

extern void func_8411DBF4(s32 arg0);
void func_8410A9B4(void) {
    func_8411DBF4(5);
}

extern s32 func_8410580C(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c
s32 func_8410A9D4(s32 arg0, u8 *arg1) {
    if (arg0 == 2) {
        // PORT: the node's callback data (was the word at N64 offset 0x14, inside the host node's links): the geo
        // layout passes 3, the step that draws the sprite particles (func_84105630)
        func_8410580C(5, &D_84190428, (s32)(intptr_t)((S1_GraphNode *)arg1)->unk_14);
    }
    return 0;
}
void func_8410A9D4_tail_void(void) {
}

/* mkdraft:func_8410AA18 begin */

// PORT: BinArchive_Open is declared in port_types.h
void GeoCamera_SetPerspective(S1_unk_D_86002F34_00C* arg0, f32 arg1, f32 arg2, f32 arg3); // PORT: as defined in src/38A00.c
void GfxImage_AttachDepthBuffer(u8 *arg0, u8 *arg1);// PORT: as defined in game/src/7A50.c
void GfxImage_Initialize(GfxImage *arg0, s32 fmt, s32 size, s32 width, s32 height, uintptr_t img_p);// PORT: as defined in game/src/7A50.c
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void ModelRenderer_InitDisplayRoots(void);
// PORT: func_80004B4C is declared in port_types.h
// PORT: func_800071A4 is declared in port_types.h
s32 func_800356CC(s32);
void GeoNode_CreateCamera(void *, u8 *, s32, s32, s32, s32); // PORT: void * where the definition takes a pointer
void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
SceneLoadContext *PokeIcon_AllocLoadContext(u32 flags); // PORT: as defined in src/41B60.c
void *PokeIcon_AllocSpecialModelContext(s32); // PORT: void * where the definition takes a pointer
void PokeIcon_InitResourceArchives(void);
// PORT: func_80041FA0 is declared in port_types.h
// PORT: func_800428F8 is declared in port_types.h
void func_8410A524(s32 arg0, S1_MemoryBlock *arg1, void *arg2);// PORT: as defined in game/src/fragments/battle_engine/fragment79_379450.c
void func_8410A5BC(s32, S1_MemoryBlock *, void *);
s32 func_8410580C(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2); // PORT: as defined in src/fragments/battle_engine/fragment79_3749B0.c
void func_84111868(s32, S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
void func_8411DBF4(s32);
void func_8411F694(s32, S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);
// PORT: main_pool_alloc is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h
extern u8 *D_84193DD0;


void func_8410AA18(void *arg0, s32 arg1, u8 *arg2) { // PORT: arg2 is the battle state (D_84193DD0; was s32)
    GfxImage *temp_v0; // PORT: the pointers here were s32
    GfxImage *sp30;
    S1_MemoryBlock *sp2C;
    s32 pad;
    void *sp24; // PORT: a pointer (was 32-bit)
    S1_MemoryBlock *temp_v0_2;

    D_841910D8 = arg1;
    // PORT: a GfxImage is 0x18 bytes on the host (0x10 on the N64). With 0x10 its depth_p went over the next pool
    // block's header (prev = NULL), and freeing the display list buffers at the battle's end ran off the pool's chain.
    temp_v0 = main_pool_alloc(sizeof(GfxImage), 0);
    sp30 = temp_v0;
    // PORT: the stage context's first image's depth image's pixels (read at N64 offsets 0x18, 0xC, 8)
    GfxImage_Initialize(temp_v0, 0, 2, 0x20, 0x20, (uintptr_t)((GfxImage *)((GfxImage *)((StageContextRecord *)arg0)->images[0])->depth_p)->img_p);
    D_84190414 = func_800071A4(0, 2, 0x20, 0x20, 0);
    D_84190418 = func_800071A4(0, 2, 0x20, 0x20, 0);
    GfxImage_AttachDepthBuffer(D_84190414, sp30);
    GfxImage_AttachDepthBuffer(D_84190418, sp30);
    GeoNode_CreateCamera(0, &D_84190428, 0, 0x14, 0x140, 0x64);
    GeoNode_CreateCamera(0, &D_841910E0, 0, 0x78, 0x140, 0x64);
    GeoNode_CreateCamera(0, &D_84190428, 0, 0, 0x140, 0xF0);
    GeoNode_CreateCamera(0, &D_84190230, 0x1E, -0x50, 0x20, 0x20);
    GeoNode_CreateCamera(0, &D_84190320, 0x104, -0x50, 0x20, 0x20);
    GeoCamera_SetPerspective(&D_84190428, 45.0f, 20.0f, 6400.0f);
    GeoCamera_SetPerspective(&D_841910E0, 45.0f, 20.0f, 6400.0f);
    GeoCamera_SetPerspective(&D_84190230, 10.0f, 10.0f, 1280.0f);
    GeoCamera_SetPerspective(&D_84190320, 10.0f, 10.0f, 1280.0f);
    D_841910E0.unk_00.unk_01 = D_841910E0.unk_00.unk_01 & 0xFFEF;
    ModelRenderer_InitDisplayRoots();
    PokeIcon_InitResourceArchives();
    sp24 = func_80004B4C(BinArchive_Open(func_800356CC(0x10), 0, 1, 1), arg1);
    temp_v0_2 = MainPool_AllocState(main_pool_get_available(), 0);
    sp2C = temp_v0_2;
    func_8410A524(arg1, temp_v0_2, sp24);
    func_8410A5BC(arg1, sp2C, sp24);
    D_8419041C = process_geo_layout(sp2C, D_84183878);
    D_84190420 = process_geo_layout(sp2C, D_841838D4);
    MainPool_FinalizeAllocation(sp2C);
    func_8411DBF4(0);
    func_84111868(0, &D_84190428, &D_841910E0);
    func_8411F694(0, &D_84190230, &D_84190320);
    func_8410580C(0, &D_84190428, 0);
    D_84191208->unk_5C0 = PokeIcon_AllocLoadContext(5);
    D_8419120C->unk_5C0 = PokeIcon_AllocLoadContext(5);
    D_8419051C = PokeIcon_AllocLoadContext(2);
    D_84190518 = PokeIcon_AllocSpecialModelContext(0xFC);
    D_84191208->unk_5BC.word = 0;
    func_80041FA0(D_84190518, 0xFC, *(Func80041FA0State *)&D_84191208->unk_5BC.bytes);
    func_800428F8(D_84190518);
    D_841910DC = BinArchive_Open(func_800356CC(0), 0, 1, 1);
    D_84193DD0 = arg2;
    func_8411DBF4(3);
    func_84111868(3, &D_84190428, &D_841910E0);
    func_8411F694(3, &D_84190230, &D_84190320);
    func_8410580C(3, &D_84190428, 0);
    *(s16 *)(D_84193FA0 + 0x82) = 0;
    *(s16 *)(D_84193FA0 + 0x80) = 0;
}
/* mkdraft:func_8410AA18 end */

s32 func_8410AE34(s32 arg0, s32 arg1) {
    return 0;
}
