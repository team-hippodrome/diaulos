#include "global.h"
#include "enhancements/hue_choice.h" // PORT: hue choice / LZ shiny (an enhancement)
#include "geo.h"
#include "controller.h"
#include "fragment67.h"
#include "44E70.h"
#include "641E0.h"
#include "65820.h"
#include "78D0.h"
#include "audio_cue_dispatch.h"
#include "port_endian.h"
#include "DiaulosPort.h"
#include "mod_cups.h" // PORT: custom cups

// PORT: the champion scene's state block (D_82918990 in the decomp) as a host struct; see F67ChampionScene.
F67ChampionScene gF67Champion;
// PORT: D_82919D14 (the scene's BinArchive) and D_82919D1C (its message panel) were s32 slots (the first in the
// 144-byte D_82919C88 block, right before D_82919D18's pointer); host pointers do not fit there, so they are file-local.
static void *sBinArchive;
static void *sMessagePanel;

// PORT: the parade after a cup of the castle's Cup format (67F00.c state 14, glc_cups.c) has a castle battle code
// (0x300) where the Stadium cups have theirs (0..3). There is no trophy, title image or save record for a castle cup:
// after the sixth Pokemon the scene fades to black and ends, and the castle's own CLEAR! banner (fragment1) closes it.
#define F67_CHAMPION_STATE_DONE 11
#define F67_CASTLE_FADE_FRAMES 0x20 // as the cups' scene leaves (func_82905488)
static s32 ChampionScene_IsCastleParade(void) {
    return (*(u16 *)D_82919C14 & 0xFF00) == 0x300;
}

void func_82902FE0(f32 *arg0, f32 *arg1, s16 arg2) {
    s32 index;

    index = (u16)arg2 >> 4;
    arg0[0] = arg1[0] * D_80088E50[index] + arg1[2] * D_80087E50[index];
    arg0[2] = -arg1[0] * D_80087E50[index] + arg1[2] * D_80088E50[index];
}

// Record of the D_82912DB8 table, one entry per model slot (stride 0x1C). Same
// layout as the Rec28_82912DB8 typedef already in the file.

// PORT: Vec3f_SetComponentsDuplicate is declared in 229E0.h
extern void func_82902FE0(f32 *, f32 *, s16);
// PORT: Camera_ComputeEyeFromAngles is declared in 229E0.h

// Publish the camera/floor state of the current stage into D_82919C38: the four
// scale/offset floats from D_82919CE0, the position from func_82902FE0 offset by
// the actor's 0x28/0x30 fields, then the per-slot record (D_82912DB8) height,
// rotation and scale, and finally hand the result to Camera_ComputeEyeFromAngles.

void func_82903058(F67ChampionScene *arg0, s32 arg1) {
    // PORT: retail wrote this state as D_82919C38 + 0x50.. (the N64 block runs on into D_82919C88); on the host that
    // landed in D_82919C38's own storage, so the camera looked at (0, 0, 0). The shot table is read through its fields.
    F67ChampionCameraState *cam = F67_CHAMPION_CAMERA;
    Rec28_82912DB8 *shot = &D_82912DB8[arg0->mode];
    f32 recordScale;
    f32 pos[3];

    cam->unk_34 = *(f32 *)((u8 *)&D_82919CE0 + 0x20);
    cam->unk_30 = *(f32 *)((u8 *)&D_82919CE0 + 0x1C);
    cam->unk_2C = *(f32 *)((u8 *)&D_82919CE0 + 0x0C);
    cam->distance = *(f32 *)((u8 *)&D_82919CE0 + 0x04);
    F67_CHAMPION_ORBIT->zoom = 0.0f;
    func_82902FE0(pos, D_82919CF0, -0x4000);
    pos[0] = arg0->model.unk_024.x + pos[0];
    pos[2] = arg0->model.unk_024.z + pos[2];
    Vec3f_SetComponentsDuplicate(&cam->startAt, pos[0], *(f32 *)((u8 *)&D_82919CE0 + 0x14), pos[2]);
    Vec3f_SetComponentsDuplicate(&cam->pivot, pos[0], *(f32 *)((u8 *)&D_82919CE0 + 0x14), pos[2]);
    Vec3f_SetComponentsDuplicate(&D_82919C38->unk_60.at, cam->startAt.x, cam->startAt.y, cam->startAt.z);
    cam->pitch = shot->startPitch;
    cam->yaw = arg0->model.unk_01E.y + shot->startYawOffset * -1;
    cam->distance = shot->startDistanceScale * cam->distance;
    recordScale = shot->fovy;
    D_82919C38->unk_24.fovy = recordScale;
    cam->fovyTarget = recordScale;
    Camera_ComputeEyeFromAngles(&D_82919C38->unk_60.at, &D_82919C38->unk_60.eye, cam->distance, cam->pitch, cam->yaw);
}

extern u8 D_49B780;
void Dma_ReadRomChunks(u8 *arg0, u8 *arg1, u8 *arg2, s32 arg3);


extern void func_8290367C();
extern u8 D_82919D48;
void Dma_ReadRomChunks(u8 *arg0, u8 *arg1, u8 *arg2, s32 arg3);
void func_829031F4(F67ChampionScene *arg0) {
    u8 *temp_a1;

    temp_a1 = ((s32) (((arg0->species) * 0x30) - 0x30 + &D_22E0) & 0xFFFFFF) + &D_49B780;
    Dma_ReadRomChunks(&D_82919CE0, temp_a1, temp_a1 + 0x30, 0);
    // PORT: the 0x30-byte row (twelve f32: camera distance, height, ...) comes straight from the big-endian ROM
    Port_SwapWords(&D_82919CE0, 12);
}

extern void PokeIcon_InitResourceArchives(void);
// PORT: ModelRenderer_AttachDisplayObject is declared in 229E0.h
// PORT: PokeIcon_AllocLoadContext is declared in 229E0.h
void func_8290325C(F67ChampionScene *arg0) {
    PokeIcon_InitResourceArchives();
    ModelRenderer_AttachDisplayObject(&arg0->model); // PORT: was (s32)((u8 *)arg0 + 4), which truncates the pointer
    arg0->loadContext = PokeIcon_AllocLoadContext(5); // PORT: was stored through an s32
}

/* mkdraft:func_82903298 begin */
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: SceneLoader_WaitModelLoad is declared in 229E0.h
// PORT: Model_InitDisplayObject is declared in 229E0.h
// PORT: SceneObject_SetModelVariant is declared in 229E0.h
// PORT: ModelAnim_SetResourceAnimation is declared in 229E0.h
// PORT: Vec3s_SetComponents is declared in 229E0.h
// PORT: Vec3f_SetComponentsDuplicate is declared in 229E0.h
// The color adjustment word Model_ComputeNicknameColorVariant returns and SceneLoader_RequestModelLoad reads by value.
//@include/229E0.h
extern ColorAdjustment Model_ComputeNicknameColorVariant(u8 *); // PORT: returns by value (IDO's hidden result pointer)
// PORT: SceneLoader_RequestModelLoad is declared in 229E0.h
// Row of the table D_82919C14 points at, selected by the mode byte at arg0+0x1070; 0x58 bytes
// per row. D_82919C18 receives the address of the Pokemon record at row offset 8.

void func_82903298(F67ChampionScene *arg0) {
    u8 *model;
    s32 variant;
    Func80041FA0State adjustment;

    model = (u8 *)&arg0->model;
    D_82919C18 = ((unk_D_82919C14_000 *)D_82919C14)[arg0->mode].unk_08;
    arg0->species = Pokemon_GetDisplaySpecies(D_82919C18);
    ModelRenderer_ClearDisplayObject(model);
    adjustment.word = Model_ComputeNicknameColorVariant(D_82919C18).raw;
    variant = Port_MonShiny((const u8 *)D_82919C18); // PORT: LZ's shiny choice (was Pokemon_IsShinyDvs of its DVs)
    SceneLoader_RequestModelLoad(arg0->loadContext, arg0->species, adjustment, variant);
    SceneLoader_WaitModelLoad(arg0->loadContext);
    // PORT: the geometry pointer through the load context's host-typed model (as func_8290A3C4); the raw chain read a
    // truncated s32 and N64 offsets
    Model_InitDisplayObject(model, 0, arg0->species, ((SceneProcessedModel *)arg0->loadContext->loadedModel)->geometry[0]);
    SceneObject_SetModelVariant(model, arg0->species, *(u16 *)(D_82919C18 + 0x16));
    ModelAnim_SetResourceAnimation(arg0->loadContext, model, 0);
    Vec3s_SetComponents(&arg0->model.unk_01E, 0, -0x4000, 0); // PORT: the host model's offsets, not N64 +0x22 / +0x28
    Vec3f_SetComponentsDuplicate(&arg0->model.unk_024, 0.0f, 0.0f, 0.0f);
    func_829031F4(arg0);
    arg0->model.unk_024.y += D_82919CE8;
}
/* mkdraft:func_82903298 end */

void func_829033DC(f32 *arg0, f32 arg1, f32 arg2) {
    f32 temp_fv0;
    f64 temp_fv1;
    temp_fv0 = *arg0;
    *arg0 = ((arg1 - temp_fv0) * arg2) + temp_fv0;
    temp_fv1 = (f64)*(volatile f32 *)arg0;
    if ((temp_fv1 < D_82917438) && (-0.001 < temp_fv1)) {
        *arg0 = 0.0f;
    }
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: BinArchive_GetFile is declared in port_types.h
extern void func_829061CC(s32, void *, void *);
// PORT: main_pool_push_state is declared in main_pool.h
void func_82903444(void) {
    void *sp1C; // PORT: a pointer (was s32)
    void *sp18; // PORT: a pointer (was 32-bit)
    void *temp_v0;

    main_pool_push_state(0x53544144);
    sp18 = BinArchive_GetFile(sBinArchive, D_82919D24);
    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    sp1C = temp_v0;
    func_829061CC(D_82919D24, temp_v0, sp18);
    MainPool_FinalizeAllocation(sp1C);
}

void func_829034B0(S1_unk_D_86002F34_00C *arg0) { // PORT: the host camera node (was N64 offsets 0x34, 0x38, 0x2C)
    arg0->unk_24.near = 20.0f;
    arg0->unk_24.far = 6400.0f;
    arg0->unk_24.fovy = 45.0f;
}

void func_829034D8(void) {
    D_82919C38 = ((S1_GraphNode *)D_82919DC4)->unk_0C; // PORT: the root's camera (was a raw +0xC read)
    func_829034B0(D_82919C38);
    func_82903058(&gF67Champion, 0);
}

// PORT: Vec3f_SetComponentsDuplicate is declared in 229E0.h
// PORT: Camera_ComputeEyeFromAngles is declared in 229E0.h
void func_8290351C(void) {
    Vec3f_SetComponentsDuplicate(&D_82919C38->unk_60.at, D_82912098, D_8291209C, D_829120A0);
    D_82919C38->unk_24.fovy = 30.0f;
    D_82919D34 = 800.0f;
    D_82919D2E = 0;
    D_82919D30 = -0x4000;
    Camera_ComputeEyeFromAngles(&D_82919C38->unk_60.at, &D_82919C38->unk_60.eye, D_82919D34, D_82919D2E, D_82919D30);
}

// PORT: Model_InitDisplayObject is declared in 229E0.h
// PORT: Vec3s_SetComponents is declared in 229E0.h
void func_829035C4(F67ChampionScene *arg0) {
    // PORT: D_82919A08 is the banner's model object; the offsets below (N64 0x24, 0x1E, 1) were applied to it raw
    D_82919A08 = &arg0->banner;
    ModelRenderer_AttachDisplayObject(D_82919A08);
    Model_InitDisplayObject((u8 *)D_82919A08, 0, -1, sMessagePanel);
    Vec3f_SetComponentsDuplicate(&D_82919A08->unk_024, 0.0f, D_82911FD0[D_82919C10].startY, 0.0f);
    Vec3s_SetComponents(&D_82919A08->unk_01E, 0, -0x8000, 0);
    D_82919A08->unk_000.unk_01 &= 0xFE;
    *(s16 *)((u8 *)&D_82919A08 + 0x38) = 0;
    *(f32 *)((u8 *)&D_82919A08 + 0x30) = 0.0f;
}

/* mkdraft:func_8290367C begin */

void func_8290367C(void) {
    unk_D_82919A88 *rec;
    s32 color;
    u8 *channel;
    u8 value;
    s32 row;

    // FAKE: false at run time. uopt walks its register pool in definition order, and
    // these four dead reads push value, rec, channel and row to the end of the walk in
    // that order, which is what gives the retail colors v0, v1, a0 and a1. Without the
    // block the score is 300.
    // PORT: decomp FAKE dropped: it reads an uninitialised local (UB; clang may compile the path into a trap)
    // PORT: decomp FAKE dropped: it reads an uninitialised local (UB; clang may compile the path into a trap)
    // PORT: decomp FAKE dropped: it reads an uninitialised local (UB; clang may compile the path into a trap)
    // PORT: D_829120A4 is u8[4]; channel walks its bytes in N64 order (an s32 copy reverses them on the host)
    (void)color;
    // FAKE: the four statements below share one source line on purpose. as1 orders the
    // hoisted preheader instructions by .loc line, and ugen already emits them in the
    // retail order; on separate lines as1 re-sorts them (score 125). One line keeps
    // ugen's order and scores 0.
    row = D_82911FD0[D_82919C10].slideDirection; rec = (unk_D_82919A88 *)D_82919A88; channel = D_829120A4; for (;;) {
        value = *channel;
        value = *channel;
        rec->unk_18 = 0;
        rec->unk_0C = -120.0f;
        rec->unk_14 = 0.0f;
        rec->unk_10 = 0.0f;
        rec->unk_00 = 0xFF;
        rec->unk_02 = 0xFF;
        rec->unk_04 = 0xFF;
        rec->unk_06 = 0;
        rec->unk_08 = 100;
        rec->unk_0A = 0xFF;
        rec[4].unk_18 = 0;
        rec[4].unk_0C = 570.0f;
        rec[4].unk_14 = 0.0f;
        rec[4].unk_10 = 0.0f;
        rec[4].unk_00 = 0xFF;
        rec[4].unk_02 = 0xFF;
        rec[4].unk_04 = 0xFF;
        rec[4].unk_06 = 0;
        rec[4].unk_08 = 100;
        rec[4].unk_0A = 0xFF;
        rec[8].unk_18 = 0;
        rec->unk_19 = value;
        rec[4].unk_19 = value;
        if (row < 0) {
            rec[8].unk_0C = 540.0f;
        } else {
            rec[8].unk_0C = -220.0f;
        }
        rec++;
        channel++;
        rec[7].unk_14 = 0.0f;
        rec[7].unk_10 = 0.0f;
        rec[7].unk_19 = value;
        rec[7].unk_00 = 0xFF;
        rec[7].unk_02 = 0xFF;
        rec[7].unk_04 = 0xFF;
        rec[7].unk_06 = 0;
        rec[7].unk_08 = 100;
        rec[7].unk_0A = 0xFF;
        if (rec == (unk_D_82919A88 *)D_82919AF8) break;
    }
    D_82919BF0 = 0;
}
/* mkdraft:func_8290367C end */

void func_8290379C(F67ChampionScene *arg0) {
    func_829035C4(arg0);
    arg0->state = 0;
    arg0->timer = 0;
    arg0->mode = 0;
    arg0->species = -1;
    (*(s8 *)((u8 *)(&D_82919D48) + (0))) = 0;
    (*(f32 *)((u8 *)(&D_82919D48) + (4))) = 0.0f;
    (*(f32 *)((u8 *)(&D_82919D48) + (8))) = 0.0f;
    func_8290325C(arg0);
    func_82903298(arg0);
    func_8290367C();
    func_829034D8();
}

// Close to Pokemon Stadium's GalleryUI_DrawGradientQuad; GS takes the alpha as u8, does not
// clear G_FOG, and adds G_SHADING_SMOOTH to the geometry mode.
extern GfxImage *GfxImage_GetCurrent(void);
// PORT: Gfx_AllocDisplayList is declared in port_types.h
extern void Gfx_SetVertexAttributes(Vtx *, s16, s16, s16, s16, s16, u8, u8, u8, u8);
extern Mtx D_80094890;
void func_82903808(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4) {
    GfxImage *temp_s1 = GfxImage_GetCurrent();
    Vtx *temp_s2 = Gfx_AllocDisplayList(sizeof(Vtx) * 4);
    Mtx *sp84 = Gfx_AllocDisplayList(sizeof(Mtx) * 1);
    Vp *sp80 = Gfx_AllocDisplayList(sizeof(Vp) * 1);

    Gfx_SetViewportDimensions(sp80, temp_s1->width, temp_s1->height);

    gSPViewport(D_800D0510++, PORT_PHYS(sp80));

    guOrtho(sp84, 0.5f, temp_s1->width - 0.5f, temp_s1->height - 0.5f, 0.5f, -2.0f, 2.0f, 1.0f);

    Gfx_SetVertexAttributes(&temp_s2[0], arg0, arg1, -1, 0, 0, 0, 0, 0, arg4);
    Gfx_SetVertexAttributes(&temp_s2[1], arg0 + arg2, arg1, -1, 0, 0, 0, 0, 0, arg4);
    Gfx_SetVertexAttributes(&temp_s2[2], arg0, arg1 + arg3, -1, 0, 0, 0, 0, 0, arg4);
    Gfx_SetVertexAttributes(&temp_s2[3], arg0 + arg2, arg1 + arg3, -1, 0, 0, 0, 0, 0, arg4);

    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gSPClearGeometryMode(D_800D0510++, G_ZBUFFER | G_LIGHTING);
    gSPSetGeometryMode(D_800D0510++, G_SHADE | G_SHADING_SMOOTH);
    gDPSetCombineMode(D_800D0510++, G_CC_SHADE, G_CC_SHADE);
    gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gSPPerspNormalize(D_800D0510++, 0xFFFF);
    gSPMatrix(D_800D0510++, PORT_PHYS(sp84), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
    gSPMatrix(D_800D0510++, PORT_PHYS(&D_80094890), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPVertex(D_800D0510++, PORT_PHYS(temp_s2), 4, 0);
    gSP2Triangles(D_800D0510++, 0, 2, 3, 0, 0, 3, 1, 0);
}

// The parade's letterbox: black bars over the top and bottom 30 lines, each with a 4-line edge.
void func_82903BA4(void) {
    gDPPortWideRectsBegin(D_800D0510++); // PORT: the bars span a widescreen picture's whole width (no-op at 4:3)
    gSPDisplayList(D_800D0510++, D_80094DB8);
    gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFE793C);
    gDPSetRenderMode(D_800D0510++, 0x00504240, 0);
    Gfx_FillRectRgba(0, 0x1C, 0x140, 4, 0, 0, 0, 0);
    Gfx_FillRectRgba(0, 0xD0, 0x140, 4, 0, 0, 0, 0);
    gSPDisplayList(D_800D0510++, D_80094D90);
    Gfx_FillRectRgb(0, 0, 0x140, 0x1E, 0, 0, 0);
    Gfx_FillRectRgb(0, 0xD2, 0x140, 0x1E, 0, 0, 0);
    gDPPortWideRectsEnd(D_800D0510++);
}

// The closing shot's text records (unk_D_82919A88, D_82919A88..): primitive colour from unk_00/02/04, environment
// colour from unk_06/08/0A, both with alpha unk_19.
#define F67_TEXT_PRIM_ENV(arg0)                                                                                      \
    do {                                                                                                              \
        unk_D_82919A88 *rec_ = (unk_D_82919A88 *)(arg0);                                                              \
        func_829000F8((u8)rec_->unk_00, (u8)rec_->unk_02, (u8)rec_->unk_04, rec_->unk_19);                            \
        func_829001E4((u8)rec_->unk_06, (u8)rec_->unk_08, (u8)rec_->unk_0A, rec_->unk_19);                            \
    } while (0)

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void func_829000F8(u8, u8, u8, u8);
extern void func_829001E4(u8, u8, u8, u8);
// PORT: Texture_Draw is declared in port_types.h
void func_82903CDC(void *arg0) {
    if (((u8 *)arg0)[0x18] & 1) {
        D_82919D18 = (void *)ResourceManager_GetTexture(0x43, ((s32 *)D_82911FA0)[D_82911FD0[D_82919C10].imageIndex1]);
        func_829000CC();
        // PORT: the colours are the records' s16 fields; retail read their low bytes as [1], [3].., which on the host
        // are the high bytes (0): the text drew black
        F67_TEXT_PRIM_ENV(arg0);
        Texture_Draw((s16)(s32)((unk_D_82919A88 *)arg0)->unk_0C - ((s32)*(u16 *)D_82919D18 / 2), 0x10, D_82919D18, 0, 0);
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void func_829000F8(u8, u8, u8, u8);
extern void func_829001E4(u8, u8, u8, u8);
// PORT: Texture_Draw is declared in port_types.h
void func_82903DC0(void *arg0) {
    u8 *base;
    if (((u8 *)arg0)[0x18] & 1) {
        D_82919D18 = (void *)ResourceManager_GetTexture(0x43, ((s32 *)D_82911FC0)[D_82911FD0[D_82919C10].imageIndex3]);
        func_829000CC();
        func_829000F8(0xFF, 0xFF, 0xFF, 0xFF);
        func_829001E4(0xFF, 0, 0, 0xFF);
        Texture_Draw(0x1A, 9, D_82919D18, 0, 0);
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
extern void func_829000F8(u8, u8, u8, u8);
extern void func_829001E4(u8, u8, u8, u8);
void func_82903E70(void *arg0) {
    if (((u8 *)arg0)[0x18] & 1) {
        D_82919D18 = (void *)ResourceManager_GetTexture(0x43, ((s32 *)D_82911FB0)[D_82911FD0[D_82919C10].imageIndex2]);
        func_829000CC();
        // PORT: the colours are the records' s16 fields; retail read their low bytes as [1], [3].., which on the host
        // are the high bytes (0): the text drew black
        F67_TEXT_PRIM_ENV(arg0);
        Texture_Draw((s16)(s32)((unk_D_82919A88 *)arg0)->unk_0C - ((s32)*(u16 *)D_82919D18 / 2), 0x2C, D_82919D18, 0, 0);
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
extern void func_829000F8(u8, u8, u8, u8);
extern void func_829001E4(u8, u8, u8, u8);
void func_82903F54(void *arg0) {
    if (((u8 *)arg0)[0x18] & 1) {
        D_82919D18 = (void *)ResourceManager_GetTexture(0x43, 4);
        func_829000CC();
        // PORT: the colours are the records' s16 fields; retail read their low bytes as [1], [3].., which on the host
        // are the high bytes (0): the text drew black
        F67_TEXT_PRIM_ENV(arg0);
        if (*(u16 *)D_82919C14 == 2) {
            Texture_Draw((s16)(s32)((unk_D_82919A88 *)arg0)->unk_0C - ((s32)*(u16 *)D_82919D18 / 2), 0x9E, D_82919D18, 0, 0);
            return;
        }
        Texture_Draw((s16)(s32)((unk_D_82919A88 *)arg0)->unk_0C - ((s32)*(u16 *)D_82919D18 / 2), 0xAC, D_82919D18, 0, 0);
    }
}

extern void func_8004C594(s32, s32);
extern void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3);// PORT: as defined in game/src/4CC20.c
extern s32 Font_MeasureTextExtent(s32 font, s32 flags, const char *format, ...);// PORT: as defined in game/src/47580.c
extern void func_82903808(s32, s32, s32, s32, u8);
extern void Font_ResetDrawState(void);
extern void Font_SetActive(s32, s32);
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...); // PORT: variadic as defined (Apple arm64 passes variadic arguments on the stack)
extern void Font_EndDraw(void);
extern void Font_SetEnvColor(s32, s32, s32, s32);
void func_82904070(void) {
    s32 buffer[16];
    s32 value;
    if (*(u16 *)D_82919C14 == 2) {
        func_8004C594(3, D_82919D10);
        value = Font_MeasureTextExtent(1, 0, Text_FormatString(buffer, 0x40, 0x33, 0)) + 0xA;
        func_82903808(0xA0 - (value / 2), 0xD0, value, 0x10, 0x32);
        Font_ResetDrawState();
        Font_SetActive(1, 0);
        Font_MeasureTextExtent(1, 0, Text_FormatString(buffer, 0x40, 0x33, 0));
        Font_PrintfAligned(0xA0, 0xD3, 1, D_82917430, buffer);
        Font_EndDraw();
    }
}

// PORT: a custom cup's name over its trophy, where the Stadium cups have a picture of theirs (func_82903CDC)
static void Port_DrawModCupName(void *arg0) {
    unk_D_82919A88 *rec = arg0;
    if (((u8 *)arg0)[0x18] & 1) {
        Font_ResetDrawState();
        Font_SetActive(8, 0);
        Font_SetEnvColor((u8)rec->unk_06, (u8)rec->unk_08, (u8)rec->unk_0A, rec->unk_19);
        Font_PrintfAligned(rec->unk_0C + 1, 0x14 + 1, 1, "%s", Port_ModCup_Name());
        Font_SetEnvColor(255, 255, 255, rec->unk_19);
        Font_PrintfAligned(rec->unk_0C, 0x14, 1, "%s", Port_ModCup_Name());
        Font_EndDraw();
    }
}

void func_82904160(void) {
    u8 *end;
    u8 *p1;
    u8 *p2;
    u8 *p3;
    func_82906808();
    if (gF67Champion.state == 10) { func_82904070(); }
    p1 = D_82919A88; p2 = D_82919AF8; p3 = D_82919B68; end = D_82919BD8;
    do {
        if (Port_ModCup_Active()) {
            Port_DrawModCupName(p1); // PORT: a custom cup has its name as text
            func_82903F54(p3);
        } else {
            func_82903CDC(p1); func_82903E70(p2); func_82903F54(p3);
        }
        p3 += 0x1C; p1 += 0x1C; p2 += 0x1C;
    } while (p3 != end);
    if (!Port_ModCup_Active()) {
        func_82903DC0(end);
    }
}

extern void BgStage_DrawFrame(void);
extern void GeoRender_AdvanceFrameCounter(void);
// PORT: Geo_RenderRootNode is declared in 229E0.h
extern void func_82907274(s32);
extern void BgStage_AdvanceFrame(void);
void func_82904208(void) {
    BgStage_DrawFrame();
    func_829060BC();
    GeoRender_AdvanceFrameCounter();
    switch (gF67Champion.state) {
        case 0:
        case 1:
        case 2:
            Geo_RenderRootNode(D_82919DC4);
            func_82907274(gF67Champion.species);
            func_82903BA4();
            break;
        case 7:
        case 8:
        case 9:
        case 10:
            Geo_RenderRootNode(D_82919DC4);
            func_82904160();
            break;
    }
    BgStage_AdvanceFrame();
}

void func_829042A4(f32 *arg0, f32 arg1, f32 arg2) {
    f32 temp_fv0;
    f64 temp_fv1;
    temp_fv0 = *arg0;
    *arg0 = ((arg1 - temp_fv0) * arg2) + temp_fv0;
    temp_fv1 = (f64)*(volatile f32 *)arg0;
    if ((temp_fv1 < 0.001) && (-0.001 < temp_fv1)) {
        *arg0 = 0.0f;
    }
}

/* mkdraft:func_8290430C begin */
void func_8290430C(F67ChampionScene *arg0) {
    F67ChampionOrbit *orbit = F67_CHAMPION_ORBIT;

    orbit->pitch = D_82912DB8[arg0->mode].pitch;
    orbit->yaw = (arg0->model.unk_01E.y) + D_82912DB8[arg0->mode].yawOffset * -1;
    orbit->distance = D_82912DB8[arg0->mode].distanceScale * D_82919CE4;
    orbit->zoomTarget = D_82912DB8[arg0->mode].zoomTarget;
    orbit->zoomStep = D_82912DB8[arg0->mode].zoomStep;
}
/* mkdraft:func_8290430C end */

/* mkdraft:func_829043B4 begin */
// PORT: Vec3f_CalculateDistanceAngles is declared in 229E0.h
extern f32 Math_StepToF(f32, f32, f32, f32);

// Per-frame update of the D_82919C38 record. Captures 0xAC with a 6.0 floor into
// speed[0], writes Math_StepToF(0x44, 0x4C, 0x48, 0x48) back to 0x44, fills `eye`
// from the 0x3C/0x3E rotation, copies the pointee's 0xA8 vector into `position`,
// calls Vec3f_CalculateDistanceAngles to obtain the distance/rotation pair for eye vs position,
// then calls Camera_ComputeEyeFromAngles again with &position, pointee+0xA8 and the scale
// distance * 0x44 * 0.7f. The trailing blocks decay 0xAC 0.85 of the way back to
// 6.0 from the captured speed[0], the second one only while 6.0 < 0xAC <= 7.0.

void func_829043B4(F67ChampionScene *arg0) {
    Vec3f eye;
    Vec3f position;
    f32 distance[1]; // FAKE: one-element array read as distance[0]; diff score 20 without it.
    s16 rotation[2];
    f32 speed[2];
    f32 padding[2]; // FAKE: unused, reserves retail's 0x68-byte frame; diff score 114 without it.
    F67ChampionOrbit *orbit = F67_CHAMPION_ORBIT;

    func_8290430C(arg0);
    if (D_82919C38->unk_60.eye.y >= 6.0f) {
        speed[0] = D_82919C38->unk_60.eye.y;
    } else {
        speed[0] = 6.0f;
    }
    // PORT: the fovy target is D_82919C88's field (retail: D_82919C38 + 0x88), see func_82903058
    func_829042A4(&D_82919C38->unk_24.fovy, F67_CHAMPION_CAMERA->fovyTarget, 0.02f);
    orbit->zoom = Math_StepToF(orbit->zoom, orbit->zoomTarget, orbit->zoomStep, orbit->zoomStep);
    Camera_ComputeEyeFromAngles(&F67_CHAMPION_CAMERA->pivot, &eye, orbit->distance, orbit->pitch, orbit->yaw);
    Vec3f_SetComponentsDuplicate(&position, D_82919C38->unk_60.eye.x,
                                 D_82919C38->unk_60.eye.y, D_82919C38->unk_60.eye.z);
    Vec3f_CalculateDistanceAngles(&position, &eye, distance, &rotation[0], &rotation[1]);
    Camera_ComputeEyeFromAngles(&position, &D_82919C38->unk_60.eye,
                  orbit->zoom * distance[0] * 0.7f, rotation[0], rotation[1]);
    if (D_82919C38->unk_60.eye.y <= 6.0f) {
        D_82919C38->unk_60.eye.y = (speed[0] - 6.0f) * 0.85f + 6.0f;
    }
    if (D_82919C38->unk_60.eye.y <= 7.0f && D_82919C38->unk_60.eye.y > 6.0f) {
        D_82919C38->unk_60.eye.y = (speed[0] - 6.0f) * 0.85f + 6.0f;
    }
}
/* mkdraft:func_829043B4 end */

void func_82904554(void) {
}

// PORT: S1_unk_D_86002F58_004_000 is defined in 229E0.h
s32 Intro_StepRotationOvershoot(S1_unk_D_86002F58_004_000* arg0, s16 arg1, s16 arg2) {
    if (arg1 > 0) {
        arg0->unk_01E.y -= arg1;
        if ((arg0->unk_01E.y < arg2) && ((arg2 - arg1) < arg0->unk_01E.y)) {
            return 1;
        }
    } else {
        arg0->unk_01E.y -= arg1;
        if ((arg2 < arg0->unk_01E.y) && (arg0->unk_01E.y < (arg2 - arg1))) {
            return 1;
        }
    }
    return 0;
}

s32 func_829045E4(S1_unk_D_86002F58_004_000 *arg0, s16 arg1, s16 arg2) {
    s16 current;
    s16 after;
    s32 delta;
    s32 quotient;
    current = arg0->unk_01E.y;
    delta = current - arg2;
    quotient = delta / 182;
    if ((quotient >= -0x168) && (quotient < -0x149)) {
        arg1 = (s16)((s16)(delta + 0x10000) / 4);
    }
    arg0->unk_01E.y = current - arg1;
    if (arg1 > 0) {
        after = arg0->unk_01E.y;
        if ((arg2 >= after) && (after >= (arg2 - arg1))) {
            arg0->unk_01E.y = arg2;
            return 1;
        }
    } else {
        after = arg0->unk_01E.y;
        if ((after >= arg2) && ((arg2 - arg1) >= after)) {
            arg0->unk_01E.y = arg2;
            return 1;
        }
    }
    return 0;
}

extern f32 Math_StepToF(f32, f32, f32, f32);
void func_829046A8(void) {
    S1_unk_D_86002F58_004_000 *ptr;

    if (*(s16 *)((u8 *)&D_82919A08 + 0x38) < 4) {
        if (Intro_StepRotationOvershoot(D_82919A08, 2548, 0x7FFF) != 0) {
            (*(s16 *)((u8 *)&D_82919A08 + 0x38)) += 1;
        }
    } else {
        func_829045E4(D_82919A08, 2002, 0x7FFF);
    }
    ptr = D_82919A08;
    if (ptr->unk_024.y <= 10.0f) {
        f32 step = 0.2f;

        *(f32 *)((u8 *)&D_82919A08 + 0x30) = Math_StepToF(*(f32 *)((u8 *)&D_82919A08 + 0x30), 3.0f, step, step);
        ptr = D_82919A08;
    } else {
        *(f32 *)((u8 *)&D_82919A08 + 0x30) = 7.0f;
    }
    D_82919A08->unk_024.y = Math_StepToF(ptr->unk_024.y, 0.0f, *(f32 *)((u8 *)&D_82919A08 + 0x30), *(f32 *)((u8 *)&D_82919A08 + 0x30));
}

void func_82904794(void) {
    func_829033DC(&D_82919C38->unk_60.at.y,
                  D_82919A08->unk_024.y + D_82911FD0[D_82919C10].atYOffset, 0.45f);
    if (D_82919C38->unk_60.at.y > 450.0f) {
        D_82919C38->unk_60.at.y = 450.0f;
    }
}

void func_82904824(F67ChampionScene *arg0) {
    arg0->model.unk_000.unk_01 &= 0xFE;
    D_82919A08->unk_000.unk_01 |= 1;
    func_829046A8();
    func_82904794();
    if (D_82919A08->unk_024.y == 0.0f) {
        arg0->state = 8;
        Audio_PlayCue(0x7B);
    }
}

/* mkdraft:func_829048A0 begin */
#include "global.h"
#include "36220.h"
extern u8 D_446E30[]; // PORT: declaration kept from the port branch (merge)
extern u8 D_447D00[]; // PORT: declaration kept from the port branch (merge)

extern Vec4 D_829120A8;

void func_829048A0(F67ChampionScene *arg0) {
    u8 *p;
    Vec4 sp28;
    s8 unk10;
    u8 unk0C;
    f32 v;
    s32 i;

    if (1) {
        sp28 = D_829120A8;
    }
    unk10 = D_82911FD0[D_82919C10].slideDirection;
    unk0C = D_82911FD0[D_82919C10].unk_0C;    for (i = 0; i < 4; i++) {

        p = &D_82919A88[i * 0x1C];
        v = sp28.unk_00[i];

        *(f32 *)(p + 0x14) += v;
        *(u8 *)(p + 0x18) |= 1;
        *(f32 *)(p + 0x10) = v;
        *(f32 *)(p + 0x0C) += *(f32 *)(p + 0x14);
        if (*(f32 *)(p + 0x0C) >= 160.0) {
            *(f32 *)(p + 0x0C) = 160.0f;
        }

        *(f32 *)(p + 0x80) = -v;
        *(f32 *)(p + 0x84) += -v;
        *(u8 *)(p + 0x88) |= unk0C;
        *(f32 *)(p + 0x7C) += *(f32 *)(p + 0x84);
        if (*(f32 *)(p + 0x7C) <= 160.0) {
            *(f32 *)(p + 0x7C) = 160.0f;
        }

        *(f32 *)(p + 0xF0) = (f32)unk10 * v;
        *(f32 *)(p + 0xF4) += (f32)unk10 * v;
        *(u8 *)(p + 0xF8) |= 1;
        *(f32 *)(p + 0xEC) += *(f32 *)(p + 0xF4);
        if (unk10 < 0) {
            if (*(f32 *)(p + 0xEC) <= 160.0) {
                *(f32 *)(p + 0xEC) = 160.0f;
            }
        } else {
            if (*(f32 *)(p + 0xEC) >= 160.0) {
                if (1) {} // FAKE: empty block; see func_829048A0.report.md (a-pool walk order)
                *(f32 *)(p + 0xEC) = 160.0f;
            }
        }
    }

    if (*(f32 *)(D_82919A88 + 0x60) == 160.0f && *(f32 *)(D_82919A88 + 0xD0) == 160.0f &&
        *(f32 *)(D_82919A88 + 0x140) == 160.0f) {
        if (D_82919C14->unk_06 != 0) {
            D_82919A88[0x168] |= 1;
        }
        arg0->state = 9;
        Audio_PlayCue(0x7C);
    }
}
/* mkdraft:func_829048A0 end */

extern s32 Math_StepToS32(s32 current, s32 target, s32 inc, s32 dec);

// Steps the six halfwords at arg1 toward arg2-arg7 by up to step each call; once all six
// arrive, toggles bit 1 of the byte at arg0 + 0x18. func_82904D78 passes the same record for
// arg0 and arg1.
void func_82904AC8(u8 *arg0, u16 *arg1, u16 arg2, u16 arg3, u16 arg4, u16 arg5, u16 arg6, u16 arg7,
                   s16 step) {
    arg1[0] = Math_StepToS32(arg1[0], arg2, step, step);
    arg1[1] = Math_StepToS32(arg1[1], arg3, step, step);
    arg1[2] = Math_StepToS32(arg1[2], arg4, step, step);
    arg1[3] = Math_StepToS32(arg1[3], arg5, step, step);
    arg1[4] = Math_StepToS32(arg1[4], arg6, step, step);
    arg1[5] = Math_StepToS32(arg1[5], arg7, step, step);
    if (arg1[0] == arg2 && arg1[1] == arg3 && arg1[2] == arg4 && arg1[3] == arg5 && arg1[4] == arg6 &&
        arg1[5] == arg7) {
        if (arg0[0x18] & 2) {
            arg0[0x18] &= ~2;
        } else {
            arg0[0x18] |= 2;
        }
    }
}

/* mkdraft:func_82904C28 begin */
extern void func_82904AC8(u8 *, u16 *, u16, u16, u16, u16, u16, u16, s16);
// The three 0x70-byte blocks at D_82919A88, D_82919AF8 and D_82919B68 each hold four
// 0x1C-byte state records; byte 0x18 of a record carries its flag. Starting at record 1
// (D_82919AA4), this clears bit 0 of records 1..3 in every block and leaves record 0
// alone: the 0x88 and 0xF8 offsets are records 5 and 9 of the flattened 0x1C stride.
// func_82904AC8 re-toggles the flag of a block's record 0, which the final test reads.

void func_82904C28(F67ChampionScene *arg0) {
    s32 i;

    for (i = 0; i != 3; i += 1) {
        D_82919AA4[i * 0x1C + 0x18] &= ~1;
        D_82919AA4[i * 0x1C + 0x88] &= ~1;
        D_82919AA4[i * 0x1C + 0xF8] &= ~1;
    }
    func_82904AC8(D_82919A88, (u16 *)D_82919A88, 0xFF, 0xFF, 0xFF, 0, 0xC8, 0xFF, 0x14);
    func_82904AC8(D_82919AF8, (u16 *)D_82919AF8, 0xFF, 0xFF, 0xFF, 0, 0xC8, 0xFF, 0x14);
    func_82904AC8(D_82919B68, (u16 *)D_82919B68, 0xFF, 0xFF, 0xFF, 0xFF, 0xC8, 0, 0x14);
    if ((D_82919A88[0x18] & 2) && (D_82919A88[0x88] & 2) && (D_82919A88[0xF8] & 2)) {
        arg0->state = 10;
    }
}
/* mkdraft:func_82904C28 end */

extern void func_82904AC8(u8 *, u16 *, u16, u16, u16, u16, u16, u16, s16);
void func_82904D78(F67ChampionScene *arg0) {
    func_82904AC8(D_82919A88, (u16 *)D_82919A88, 0xFF, 0xFF, 0xFF, 0, 0x64, 0xFF, 0x14);
    func_82904AC8(D_82919AF8, (u16 *)D_82919AF8, 0xFF, 0xFF, 0xFF, 0, 0x64, 0xFF, 0x14);
    if (!(D_82919B80 & 2)) {
        func_82904AC8(D_82919B68, (u16 *)D_82919B68, 0xFF, 0xFF, 0xFF, 0xFF, 0xC8, 0, 0x14);
        return;
    }
    func_82904AC8(D_82919B68, (u16 *)D_82919B68, 0xFF, 0xFF, 0xFF, 0, 0x64, 0xFF, 0x14);
}

extern void StageContext_SetClearColor(s32);
extern void StageFade_StartFromTransparent(s32);
extern void Audio_FadeOutMusic(s32);
void func_82904E9C(F67ChampionScene *arg0) {
    s16 limit;
    s32 hit;

    limit = 0x50;
    if (arg0->mode == 5) {
        limit = 0x78;
    }
    hit = limit == arg0->timer;
    arg0->timer++;
    if (hit) {
        arg0->state = 1;
        arg0->timer = 0xE;
        if (arg0->mode == 5 && ChampionScene_IsCastleParade()) {
            // PORT: the castle's parade ends here: to black (not the closing shot's white), the music with it
            arg0->timer = F67_CASTLE_FADE_FRAMES;
            StageContext_SetClearColor(1);
            StageFade_StartFromTransparent(F67_CASTLE_FADE_FRAMES - 2);
            Audio_FadeOutMusic(F67_CASTLE_FADE_FRAMES);
        } else {
            if (arg0->mode == 5) {
                StageContext_SetClearColor(0xFFFF);
            } else {
                StageContext_SetClearColor(1);
            }
            StageFade_StartFromTransparent(0xC);
        }
    }
    if (arg0->timer >= limit / 3) {
        func_82907188();
    }
    func_829043B4(arg0);
}

extern void StageFade_StartFromOpaque(s32);
extern u8 D_82919D48;
void func_82904F78(F67ChampionScene *arg0) {
    s32 active;

    if (arg0->timer != 0) {
        func_829043B4(arg0);
    }
    active = arg0->timer != 0;
    arg0->timer--;
    if (!active && arg0->mode == 5 && ChampionScene_IsCastleParade()) {
        arg0->state = F67_CHAMPION_STATE_DONE; // PORT: no closing shot (func_829053F8 leaves)
        return;
    }
    if (!active) {
        arg0->mode++;
        if (arg0->mode == 6) {
            StageContext_SetClearColor(0xFFFF);
        } else {
            StageContext_SetClearColor(1);
        }
        if (arg0->mode == 6) {
            arg0->timer = 12;
            arg0->state = 7;
            func_82906680(&D_82919A08->unk_024);
            func_8290351C();
        } else {
            *(s8 *)&D_82919D48 = 0;
            *(f32 *)((u8 *)&D_82919D48 + 4) = 0.0f;
            *(f32 *)((u8 *)&D_82919D48 + 8) = 0.0f;
            func_82903298(arg0);
            func_82903058(arg0, 0);
            arg0->timer = 12;
            arg0->state = 2;
        }
        StageFade_StartFromOpaque(12);
    }
}

void func_82905078(F67ChampionScene *arg0) {
    s32 active;

    if (arg0->mode < 6) {
        func_829043B4(arg0);
    }
    active = arg0->timer-- != 0;
    if (active == 0) {
        arg0->timer = 0;
        arg0->state = 0;
    }
}

void func_829050C8(F67ChampionScene *arg0) {
    switch ((u16)arg0->state) {
        case 0:
            func_82904E9C(arg0);
            break;
        case 1:
            func_82904F78(arg0);
            break;
        case 2:
            func_82905078(arg0);
            break;
        case 7:
            func_82904824(arg0);
            func_82906748(&D_82919A08->unk_024);
            break;
        case 8:
            func_829048A0(arg0);
            func_82906748(&D_82919A08->unk_024);
            break;
        case 9:
            func_82904C28(arg0);
            func_82906748(&D_82919A08->unk_024);
            break;
        case 10:
            func_82904D78(arg0);
            func_82906748(&D_82919A08->unk_024);
            break;
    }
}

/* mkdraft:func_829051AC begin */
extern void StageContext_SetClearColor(s32);
extern void StageFade_StartFromOpaque(s32);
extern void Save_GetRoundProgress(void *, s32);
extern void Save_SetRoundProgress(void *, s32);
extern void Save_CommitTypedRecord(s32, s32);
extern void Save_FlushDirtyBanks(void);
extern void Audio_PlayMusic(s32);

void func_829051AC(void) {

    StageContext_SetClearColor(1);
    StageFade_StartFromOpaque(0x10);
    if (ChampionScene_IsCastleParade() || Port_ModCup_Active()) {
        // PORT: the Cup format and the custom cups keep their progress beside the save (glc_cups.c, mod_cups.cpp) and never
        // write the cups' records
        Audio_PlayMusic(0x46);
        return;
    }
    if (D_82919C14->unk_06 != 0) {
        Save_GetRoundProgress(&D_82919C20, 1);
    } else {
        Save_GetRoundProgress(&D_82919C20, 0);
    }
    switch (*(u16 *)D_82919C14) {
        case 0:
            D_82919C20[6] |= 0xF;
            break;
        case 3:
            D_82919C20[9] |= 0xF;
            break;
        case 1:
            if (D_82919C14->unk_02 == 1) {
                D_82919C20[7] |= 1;
            }
            if (D_82919C14->unk_02 == 2) {
                D_82919C20[7] |= 2;
            }
            if (D_82919C14->unk_02 == 3) {
                D_82919C20[7] |= 4;
            }
            if (D_82919C14->unk_02 == 4) {
                D_82919C20[7] |= 8;
            }
            break;
        case 2:
            if (D_82919C14->unk_02 == 1) {
                D_82919C20[8] |= 1;
            }
            if (D_82919C14->unk_02 == 2) {
                D_82919C20[8] |= 2;
            }
            if (D_82919C14->unk_02 == 3) {
                D_82919C20[8] |= 4;
            }
            if (D_82919C14->unk_02 == 4) {
                D_82919C20[8] |= 8;
            }
            if (D_82919C14->unk_02 == 1) {
                D_82919D10 = D_82919C20[0x10];
                D_82919C20[0x10] = 0;
            }
            if (D_82919C14->unk_02 == 2) {
                D_82919D10 = D_82919C20[0x11];
                D_82919C20[0x11] = 0;
            }
            if (D_82919C14->unk_02 == 3) {
                D_82919D10 = D_82919C20[0x12];
                D_82919C20[0x12] = 0;
            }
            if (D_82919C14->unk_02 == 4) {
                D_82919D10 = D_82919C20[0x13];
                D_82919C20[0x13] = 0;
            }
            break;
    }
    if (D_82919C14->unk_06 != 0) {
        Save_SetRoundProgress(&D_82919C20, 1);
    } else {
        Save_SetRoundProgress(&D_82919C20, 0);
    }
    Save_CommitTypedRecord(0x14, 0);
    Save_FlushDirtyBanks();
    Audio_PlayMusic(0x46);
}
/* mkdraft:func_829051AC end */

void func_829053F8(void) {
    s32 var_s0;
    var_s0 = 1;
    do {
        Game_ReadInputs();
        func_829050C8(&gF67Champion);
        if ((D_80087200->buttonsPressed & 0xD000) && (gF67Champion.state == 0xA)) {
            var_s0 = 0;
        }
        if (gF67Champion.state == F67_CHAMPION_STATE_DONE) { // PORT: the castle's parade, already faded out
            break;
        }
        func_82904208();
    } while (var_s0 != 0);
}

extern void StageFade_StartFromTransparent(s32);
extern void Audio_FadeOutMusic(s32);
void func_82905488(void) {
    s32 i;

    if (gF67Champion.state == F67_CHAMPION_STATE_DONE) { // PORT: the castle's parade, already faded out
        return;
    }
    StageFade_StartFromTransparent(0x20);
    Audio_FadeOutMusic(0x20);
    for (i = 0; i < 0x20; i++) {
        Game_ReadInputs();
        func_829050C8(&gF67Champion);
        func_82904208();
    }
}

/* mkdraft:func_829054F8 begin */
extern void *ModelLibrary_Load(s32);
extern void *ModelLibrary_BuildFirstModel(void *, s32);
extern s32 Save_EnsureBankLoaded(s32);
extern void ModelRenderer_InitDisplayRoots(void);

void func_829054F8(void) {
    void *sp1C; // PORT: pointers (were s32)
    void *temp_v0;

    if (*(u16 *)D_82919C14 == 0) {
        D_82919C10 = 0;
    }
    if (Port_ModCup_Active()) {
        D_82919C10 = 0; // PORT: a custom cup is given the first row's trophy
    }
    if (ChampionScene_IsCastleParade()) {
        D_82919C10 = 0; // PORT: any row: its trophy is loaded with the scene but the castle's parade never shows it
    }
    if (*(u16 *)D_82919C14 == 3) {
        D_82919C10 = 1;
    }
    if (*(u16 *)D_82919C14 == 1) {
        if (D_82919C14->unk_02 == 1) {
            D_82919C10 = 2;
        }
        if (D_82919C14->unk_02 == 2) {
            D_82919C10 = 3;
        }
        if (D_82919C14->unk_02 == 3) {
            D_82919C10 = 4;
        }
        if (D_82919C14->unk_02 == 4) {
            D_82919C10 = 5;
        }
    }
    if (*(u16 *)D_82919C14 == 2) {
        if (D_82919C14->unk_02 == 1) {
            D_82919C10 = 6;
        }
        if (D_82919C14->unk_02 == 2) {
            D_82919C10 = 7;
        }
        if (D_82919C14->unk_02 == 3) {
            D_82919C10 = 8;
        }
        if (D_82919C14->unk_02 == 4) {
            D_82919C10 = 9;
        }
    }
    ModelLibrary_Load(D_82911FD0[D_82919C10].panelId);
    D_82919D24 = D_82919C14->unk_04;
    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    sp1C = temp_v0;
    sMessagePanel = ModelLibrary_BuildFirstModel(temp_v0, D_82911FD0[D_82919C10].panelId);
    MainPool_FinalizeAllocation(sp1C);
    func_82903444();
    ModelRenderer_InitDisplayRoots();
    func_8290379C(&gF67Champion);
    Save_EnsureBankLoaded(3);
}
/* mkdraft:func_829054F8 end */

// PORT: StageContext_Allocate is declared in port_types.h
// PORT: StageContext_Activate is declared in port_types.h
extern void StageContext_Deactivate(void);
extern void Font_Init(s32, s32);
// PORT: BinArchive_Open is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
extern void ResourceManager_LoadTextureFile(s32);
extern void func_8004C4B0(s32);
extern void Asset_LoadToSegment(s32, u8 *, u8 *, s32);
extern void func_80047610(void);
extern void func_8004C398(void);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: D_1000000 is declared in a header
// PORT: D_446E30 is declared in a header
// PORT: D_447D00 is declared in a header
s32 func_829056A4(void *arg0, void *arg1) {
    void *sp24; // PORT: a pointer (was 32-bit)
    main_pool_push_state(0x434150);
    Gfx_InitDisplayListBuffers(0x18000, 0);
    sp24 = StageContext_Allocate(0, 1, 3, 1, 2, 1);
    Font_Init(Port_ModCup_Active() ? 0x1B : 0x13, 0); // PORT: with font 8 for a custom cup's name
    sBinArchive = BinArchive_Open(RomTable_GetArchiveAddress(0x10), 0, 1, 1);
    D_82919C14 = (void *)arg1;
    ResourceManager_Init(0x23);
    ResourceManager_LoadTextureFile(0x43);
    ResourceManager_LoadTextureFile(0x93);
    func_8004C4B0(0x33);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, &D_446E30, &D_447D00, 0);
    func_829054F8();
    StageContext_Activate(sp24);
    func_829051AC();
    func_829053F8();
    func_82905488();
    StageContext_Deactivate();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x434150);
    return 0;
}
