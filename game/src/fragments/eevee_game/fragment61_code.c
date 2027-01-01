#include "global.h"
#include "fragment64_shared.h"
#include "geo.h" // PORT: the render globals
#include "fragment61.h"
#include "controller.h"
#include "44E70.h"
#include "dp_intro.h"
#include "fragments/minigame_actor_framework/fragment48.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8* Asset_LoadToSegment(s32, u8*, u8*, s32);
void Gfx_FreeDisplayListBuffers(void);
void Gfx_InitDisplayListBuffers(s32, s32);
void ModelAnim_SetEventFrame(u8*, s16);
void Cont_ResetInputModes(void);
// PORT: StageContext_Activate is declared in port_types.h
void StageContext_Deactivate(void);
void Audio_HandleEngineCommand(u16);
void Audio_ResumeSfxAndMusic(void);
u8* Font_Init(s32, s32);
void func_80047610(void);
// PORT: ResourceManager_Init is declared in port_types.h
void func_8004C398(void);
// PORT: ResourceManager_LoadImage is declared in port_types.h
void Game_ReadInputs(void);
void func_87F06EAC(s32, u8*, u8*);
void func_87F09EBC(u8*, u8 *);
s32 func_87F0F480(void*);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h



extern void GeoCamera_SetPerspective(void *, f32, f32, f32);
extern f32 __sinf(f32);
extern f32 __cosf(f32);
extern void GeoCamera_SetEyeAtUp(void *, f32, f32, f32, f32, f32, f32, u16);
extern void func_87C037C0(void *, void *);
s32 func_86B00020(s32 arg0, void *camera) {
    u16 roll = 0;

    GeoCamera_SetPerspective(camera, D_86B0D174, 100.0f, 12800.0f);
    GeoCamera_SetEyeAtUp(camera, 0, (__sinf(D_86B0D16C) * D_86B0D168) + 400.0f + D_86B0D170, (__cosf(D_86B0D16C) * D_86B0D168), 0.0f, D_86B0D170, 0.0f, roll);
    if (D_86B17EAC == 0) {
        func_87C037C0(&D_86B17E2C, camera);
    }
    return 1;
}

extern void Vec3f_CalculateDistanceAngles(void *, void *, s32 *, s16 *, s16 *); // PORT: void * where the definition takes a pointer
s32 func_86B000F0(s32 arg0, SceneDirectionalLight *arg1) {
    s16 pad;
    s32 sp28;
    s16 sp26;
    s16 sp24;

    if (arg0 == 2) {
        Vec3f_CalculateDistanceAngles(&D_80094908->unk_60.at, &D_80094908->unk_60.eye, &sp28, &sp26, &sp24);
        arg1->pitch = (s16)(sp26 + DEG_TO_BINANG(45));
        arg1->yaw = (s16)(sp24 - DEG_TO_BINANG(45));
    }
    return 0;
}

extern void Vec3f_CalculateDistanceAngles(void *, void *, s32 *, s16 *, s16 *); // PORT: void * where the definition takes a pointer
s32 func_86B00158(s32 arg0, SceneDirectionalLight *arg1) {
    s16 pad;
    s32 sp28;
    s16 sp26;
    s16 sp24;
    if (arg0 == 2) {
        Vec3f_CalculateDistanceAngles(&D_80094908->unk_60.at, &D_80094908->unk_60.eye, &sp28, &sp26, &sp24);
        arg1->pitch = (s16)(-DEG_TO_BINANG(45) - sp26);
        arg1->yaw = (s16)(sp24 + DEG_TO_BINANG(135));
    }
    return 0;
}

extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: D_80094F50 is declared in a header
extern s32 Texture_LoadBlock(u8 *arg0);

#define TEX_W_86B001C4(t) ((f32)(u32)((u16 *)(t))[0])
#define TEX_H_86B001C4(t) ((f32)(u32)((u16 *)(t))[1])
#define ROUND_86B001C4(x) ((x) + ((x) > 0.0f ? 0.5f : -0.5f))
#define POS_86B001C4(k) (((s32 (*)[5][2])D_86B0D8F0)[j][i][k])
#define OFS_86B001C4(n, k) (((s32 (*)[2])D_86B0D990)[n][k])
#define SLOT_86B001C4(o) (*(s32 *)(D_86B17A78 + j * 20 + i * 4 + (o)))

s32 func_86B001C4(s32 arg0, s32 arg1) {
    s32 j;
    s32 i;
    s32 val;

    if (*(u8 *)(D_86B181C0->session + 0x2180) != 4) {
        if (D_86B181C0->state != 0 && D_86B181C0->state != 1 && D_86B181C0->state != 2 && D_86B0D160 == 0) {
            gSPDisplayList(D_800D0510++, D_80094E38);
            for (j = 0; j < 2; j++) {
                for (i = 0; i < *(s32 *)(D_86B17A78 + j * 4 + 0x1B4); i++) {
                    if (*(s32 *)(D_86B17A78 + j * 4 + 0x1B4) - 1 == i && *(s32 *)(D_86B17A78 + j * 4 + 0x1A4) % 2) {
                        gDPSetCombine(D_800D0510++, 0xFC377E6E, 0x11FCF279);
                        gDPSetPrimColor(D_800D0510++, 0x64, 0x64, 0xFF, 0xFF, 0xFF, 0xFF);
                    } else {
                        gSPDisplayList(D_800D0510++, D_80094E38);
                    }
                    Texture_LoadBlock((u8 *)D_86B18118[SLOT_86B001C4(0x1C4)]);
                    GfxRect_DrawTextured(POS_86B001C4(0) + OFS_86B001C4(SLOT_86B001C4(0x1C4), 0),
                                         POS_86B001C4(1) + OFS_86B001C4(SLOT_86B001C4(0x1C4), 1),
                                         (s32)ROUND_86B001C4(TEX_W_86B001C4(D_86B18118[SLOT_86B001C4(0x1C4)])),
                                         (s32)ROUND_86B001C4(TEX_H_86B001C4(D_86B18118[SLOT_86B001C4(0x1C4)])), 0, 0,
                                         0x400, 0x400, 0);
                    if (SLOT_86B001C4(0x224) != 0) {
                        gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xB4, 0x00, 0xFF);
                        gDPSetEnvColor(D_800D0510++, 0, 0, 0, 0xFF);
                        gDPSetCombine(D_800D0510++, 0xFC30FE61, 0xFFFFF3F9);
                        val = SLOT_86B001C4(0x224);
                        if (val / 10 != 0) {
                            Texture_LoadBlock((u8 *)D_86B18128[val / 10]);
                            GfxRect_DrawTextured(POS_86B001C4(0) + 10, POS_86B001C4(1) + 13,
                                                 (s32)ROUND_86B001C4(TEX_W_86B001C4(D_86B18128[val / 10])),
                                                 (s32)ROUND_86B001C4(TEX_H_86B001C4(D_86B18128[val / 10])), 0, 0,
                                                 0x400, 0x400, 0);
                        }
                        Texture_LoadBlock((u8 *)D_86B18128[val % 10]);
                        GfxRect_DrawTextured(POS_86B001C4(0) + 14, POS_86B001C4(1) + 13,
                                             (s32)ROUND_86B001C4(TEX_W_86B001C4(D_86B18128[val % 10])),
                                             (s32)ROUND_86B001C4(TEX_H_86B001C4(D_86B18128[val % 10])), 0, 0,
                                             0x400, 0x400, 0);
                    }
                }
            }
            gSPDisplayList(D_800D0510++, D_80094F50);
        }
    }
    return 1;
}

// PORT: func_87F02684 is declared in port_types.h
extern void func_87F02328(void);


extern f32 __cosf(f32);
extern f32 __sinf(f32);
// Fragment 61's 0x4B4-byte runtime state at 0x86B17A78 (D_86B17A78 in the other
// functions), reset from the D_86B0D384 template. This unit's .bss is pinned at
// 0x86B17A78 in datamig_bss.ld. func_86B007D0 reaches the whole record through
// sStateHead; as an in-unit static the mode stores share one lui.
// PORT: on the host the record must be the lifted D_86B17A78 itself (a separate static split the state in two).
#define sState (*(State86B17A78 *)D_86B17A78)
#define sStateHead ((u8 *)&sState)
#define sBlob (*(Blob86B007D0 *)sStateHead)
void func_86B007D0(void) {
    f32 *p;
    s32 i;
    EeveeMainState *q;
    s32 flags;
    func_87F02684(&D_86B0E9A0);
    func_87F02684(&D_86B0EE60);
    func_87F02684(&D_86B12AD0);
    func_87F02684(&D_86B13A68);
    func_87F02684(&D_86B0E1A8);
    func_87F02684(&D_86B0E7F8);
    sBlob = *(Blob86B007D0 *)D_86B0D384;
    for (i = 0; i < 4; i++) {
        sBlob.vel[i][0] = sBlob.mag[i] * __cosf(sBlob.angle[i]);
        sBlob.vel[i][1] = sBlob.mag[i] * __sinf(sBlob.angle[i]);
    }
    q = D_86B181C0;
    flags = *(s8 *)(q->session + 0x2181);
    switch (flags) {
    case 0: sBlob.mode = 0; break;
    case 1: sBlob.mode = 1; break;
    case 2: sBlob.mode = 2; break;
    case 3: sBlob.mode = 3; break;
    }
    flags = *(u8 *)(q->session + 0x2182);
    if ((flags & 1) && (flags & 2) && (flags & 4) && (flags & 8)) {
        sBlob.all = 1;
        sBlob.mode = 2;
    } else {
        sBlob.all = 0;
    }
    func_87F02328();
}

extern s32 D_86B0D160; extern s32 D_86B0D164; extern s32 func_87F08208(void *); extern void StageContext_SetClearColor(s32); extern void StageFade_StartFromTransparent(s32); extern void Audio_FadeOutMusic(s32); extern void Audio_PlayDefaultSound(s32); extern void Audio_PlayCue(s32); extern void func_86B01720(s32);
void func_86B00994(void) {
    s32 temp_v0;
    D_86B0D164 = 0;
    temp_v0 = func_87F08208(&D_86B0E0A8);
    switch (temp_v0) {
    case 1:
        StageContext_SetClearColor(0xFFFF);
        StageFade_StartFromTransparent(0x14);
        D_86B181C0->state = 2;
        Audio_FadeOutMusic(0x28);
        Audio_PlayDefaultSound(0xCF0B);
        D_86B0D160 = 0;
        return;
    case 2:
        func_86B01720(0);
        Audio_PlayCue(3);
        D_86B0D160 = 1;
        return;
    }
}
void func_86B00994_padding(void) {}

extern void func_87F0C650(void *);
extern void func_87F0C694(void *, s32);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern void *ModelLibrary_BuildFirstModel(void *, s32);
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void ModelRenderer_InitDisplayRoots(void);
extern void func_87F024CC(void);
extern void func_87F01870(void *);
extern void func_87F01F34(void *);
extern void func_87F00030(void);
// PORT: func_87F024F4 is declared in port_types.h
extern void GeoNode_CreateContainer(void *, void *); // PORT: void * where the definition takes a pointer
// PORT: func_87F0252C is declared in port_types.h
extern void ResourceManager_LoadTextureFile(s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx *func_87F08DF8(void *arg0, f32 arg1, f32 arg2, s32 arg3);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
extern void ModelLibrary_Load(s32);
#include "color_adjustment.h"
extern ColorAdjustment func_87F0AD50(void *, s32, s32);
extern void *ModelLibrary_BuildTintedModel(void *, s32, s32, ColorAdjustment); // PORT: void * where the definition takes a pointer
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
extern void GeoNode_SetCallback(u8 *, void *, void *); // PORT: void * where the definition takes a pointer
extern void func_87F03BB0(struct MinigameFxPool *, s32);
extern void func_87F029B8(void *, s32);
extern void func_86B0B608(s32);
extern void func_87F00688(void);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
extern void StageFade_StartFromOpaque(s32);
extern void Audio_FadeOutMusic(s32);
extern u8 D_86B0D9A8, D_86B0D18C, D_86B0D1C0, D_86B0D88C;
extern S1_GraphNode D_86B0E088; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_86B0E070; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern struct MinigameFxPool D_86B178E8; // PORT: effect pool (func_87F03BB0), host-sized
extern s32 func_86B023FC();
extern s32 func_86B03228();
// PORT: ModelRenderer_AttachDisplayObjectTo is declared in port_types.h
extern void func_87F06430(void *, s32);
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void ModelAnim_SetAnimation(void *, s32);
extern void ModelAnim_SetFrame(u8 *, s16);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern MinigamePlayerBadgePool D_86B181F0; // PORT: typed (was a raw 0x20-byte block)
void func_86B00A3C(void) {
    s32 padA[2]; // FAKE
    MinigamePlayerBadge *ep2;
    MinigamePlayerBadge *ep3;
    ColorAdjustment tint;
    s32 padB[1]; // FAKE
    void *pool;
    s32 i;
    f32 sixth;
    MinigamePlayerBadge *ep;
    MinigameModelSlot *fp;

    if (Display_GetRefreshRate() == 0x3C) {
        D_86B0E0A0 = 1;
    } else {
        D_86B0E0A0 = 0;
    }
    func_87F0C650((void *)D_86B181C0->fade);
    if (*(u8 *)(D_86B181C0->session + 0x2180) == 4) {
        func_87F0C694((void *)D_86B181C0->fade, 0x14);
    }
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    D_86B181C0->scene = process_geo_layout(pool, &D_86B0D9A8);
    D_86B0E7F0 = process_geo_layout(pool, &D_86B0D18C);
    D_86B0E99C = process_geo_layout(pool, &D_86B0D1C0);
    D_86B180D4 = process_geo_layout(pool, &D_86B0D88C);
    D_86B0E188 = ModelLibrary_BuildFirstModel(pool, 0x97);
    D_86B0E190 = ModelLibrary_BuildFirstModel(pool, 0xD8);
    D_86B0E18C = ModelLibrary_BuildFirstModel(pool, 0xD3);
    D_86B0E194 = ModelLibrary_BuildFirstModel(pool, 0xD1);
    D_86B0E198 = ModelLibrary_BuildFirstModel(pool, 0xD5);
    D_86B0E19C = ModelLibrary_BuildFirstModel(pool, 0xCB);
    D_86B0E1A0 = ModelLibrary_BuildFirstModel(pool, 0xCC);
    D_86B0E1A4 = ModelLibrary_BuildFirstModel(pool, 0xCF);
    D_86B17908 = ModelLibrary_BuildFirstModel(pool, 0x96);
    MainPool_FinalizeAllocation(pool);
    ModelRenderer_InitDisplayRoots();
    func_87F024CC();
    func_87F01870(D_86B181C0->session);
    func_87F01F34(D_86B181C0->session);
    func_87F00030();
    func_87F024F4(&D_86B0E9A0, D_86B0E9B8, 3);
    func_87F024F4(&D_86B0EE60, D_86B0EE78, 0x27);
    func_87F024F4(&D_86B12AD0, D_86B12AF0, 0xA);
    GeoNode_CreateContainer(0, &D_86B0E088);
    func_87F0252C(&D_86B0E088, &D_86B13A68, D_86B13A80, 0x21);
    ResourceManager_LoadTextureFile(0x1B2);
    ResourceManager_LoadTextureFile(0x1AD);
    ResourceManager_LoadTextureFile(0x1AE);
    D_86B180F8[0] = ResourceManager_GetTexture(0x1B2, 6);
    D_86B180F8[1] = ResourceManager_GetTexture(0x1B2, 7);
    D_86B180F8[2] = ResourceManager_GetTexture(0x1B2, 8);
    D_86B180F8[3] = ResourceManager_GetTexture(0x1B2, 9);
    D_86B18108[0] = ResourceManager_GetTexture(0x1B2, 2);
    D_86B18108[1] = ResourceManager_GetTexture(0x1B2, 3);
    D_86B18108[2] = ResourceManager_GetTexture(0x1B2, 4);
    D_86B18108[3] = ResourceManager_GetTexture(0x1B2, 5);
    D_86B18150[0] = ResourceManager_GetTexture(0x1AD, 0);
    D_86B18150[1] = ResourceManager_GetTexture(0x1AD, 1);
    D_86B18150[2] = ResourceManager_GetTexture(0x1AD, 2);
    D_86B18150[3] = ResourceManager_GetTexture(0x1AD, 3);
    D_86B18150[4] = ResourceManager_GetTexture(0x1AD, 4);
    D_86B18150[5] = ResourceManager_GetTexture(0x1AD, 5);
    D_86B18150[6] = ResourceManager_GetTexture(0x1AD, 6);
    D_86B18150[7] = ResourceManager_GetTexture(0x1AD, 7);
    D_86B18150[8] = ResourceManager_GetTexture(0x1AD, 8);
    D_86B18150[9] = ResourceManager_GetTexture(0x1AD, 9);
    D_86B18178 = ResourceManager_GetTexture(0x1AE, 1);
    ResourceManager_LoadTextureFile(0x189);
    ResourceManager_LoadTextureFile(0x18A);
    D_86B1817C = (u8 *)ResourceManager_GetTexture(0x189, 0);
    D_86B18180[0] = (u8 *)ResourceManager_GetTexture(0x18A, 0);
    D_86B18180[1] = (u8 *)ResourceManager_GetTexture(0x18A, 1);
    D_86B18180[2] = (u8 *)ResourceManager_GetTexture(0x18A, 2);
    D_86B18180[3] = (u8 *)ResourceManager_GetTexture(0x18A, 3);
    D_86B18180[4] = (u8 *)ResourceManager_GetTexture(0x18A, 4);
    D_86B18180[5] = (u8 *)ResourceManager_GetTexture(0x18A, 5);
    D_86B18180[6] = (u8 *)ResourceManager_GetTexture(0x18A, 6);
    D_86B18180[7] = (u8 *)ResourceManager_GetTexture(0x18A, 7);
    D_86B18180[8] = (u8 *)ResourceManager_GetTexture(0x18A, 8);
    D_86B18180[9] = (u8 *)ResourceManager_GetTexture(0x18A, 9);
    D_86B181A8[0] = 0xB43C3CFF;
    D_86B181A8[1] = 0xB48C28FF;
    D_86B181A8[2] = 0x28A028FF;
    D_86B181A8[3] = 0x289696FF;
    D_86B181A8[4] = 0x5050C8FF;
    D_86B181A8[5] = 0x963C96FF;
    ResourceManager_LoadTextureFile(0x185);
    ResourceManager_LoadTextureFile(0x186);
    D_86B18118[0] = ResourceManager_GetTexture(0x185, 2);
    D_86B18118[1] = ResourceManager_GetTexture(0x185, 0);
    D_86B18118[2] = ResourceManager_GetTexture(0x185, 3);
    D_86B18128[0] = ResourceManager_GetTexture(0x186, 0);
    D_86B18128[1] = ResourceManager_GetTexture(0x186, 1);
    D_86B18128[2] = ResourceManager_GetTexture(0x186, 2);
    D_86B18128[3] = ResourceManager_GetTexture(0x186, 3);
    D_86B18128[4] = ResourceManager_GetTexture(0x186, 4);
    D_86B18128[5] = ResourceManager_GetTexture(0x186, 5);
    D_86B18128[6] = ResourceManager_GetTexture(0x186, 6);
    D_86B18128[7] = ResourceManager_GetTexture(0x186, 7);
    D_86B18128[8] = ResourceManager_GetTexture(0x186, 8);
    D_86B18128[9] = ResourceManager_GetTexture(0x186, 9);
    ResourceManager_LoadTextureFile(0x188);
    D_86B180E0[0] = (u8 *)ResourceManager_GetTexture(0x188, 0);
    D_86B180E0[1] = (u8 *)ResourceManager_GetTexture(0x188, 1);
    D_86B180E0[2] = (u8 *)ResourceManager_GetTexture(0x188, 2);
    D_86B180E0[3] = (u8 *)ResourceManager_GetTexture(0x188, 3);
    D_86B180E0[4] = (u8 *)ResourceManager_GetTexture(0x188, 4);
    D_86B180D8 = (Gfx *)func_87F08DF8(ResourceManager_GetTexture(0x188, 0), 0.0f, 0.0f, 0xF000000);
    GeoNode_CreateContainer(0, &D_86B0E070);
    func_87F0252C(&D_86B0E070, &D_86B17F30, D_86B17F48, 1);
    for (i = 0; i < 4; i++) {
        ModelLibrary_Load(0x8F);
        pool = MainPool_AllocState(main_pool_get_available(), 0);
        tint = func_87F0AD50(D_86B181C0->session, 0xB, i);
        D_86B16D90[i] = ModelLibrary_BuildTintedModel(pool, 0x8F, 0, tint);
        MainPool_FinalizeAllocation(pool);
    }
    sixth = 0.16666667f;
    for (i = 0; i < 4; i++) {
        ModelRenderer_AttachDisplayObjectTo((u8 *)&D_86B17340[i], &D_87F15B70);
        func_87F06430((u8 *)&D_86B17340[i].unk_024, i);
        D_86B17340[i].unk_030.z = sixth;
        D_86B17340[i].unk_030.y = sixth;
        D_86B17340[i].unk_030.x = sixth;
        D_86B17340[i].unk_024.y = 50.0f;
        Model_InitDisplayObject((u8 *)&D_86B17340[i], 0, -1, D_86B16D90[i]);
        ModelAnim_SetAnimation((u8 *)&D_86B17340[i], 0);
        ModelAnim_SetFrame((u8 *)&D_86B17340[i], guRandom() % 30);
    }
    for (i = 0; i < 4; i++) {
        ModelRenderer_AttachDisplayObject((u8 *)&D_86B16DA0[i]);
        GeoNode_SetCallback((u8 *)&D_86B16DA0[i], func_86B023FC, (void *)(intptr_t)i);
        D_86B16DA0[i].unk_030.z = sixth;
        D_86B16DA0[i].unk_030.y = sixth;
        D_86B16DA0[i].unk_030.x = sixth;
    }
    ModelRenderer_AttachDisplayObject((u8 *)&D_86B17910);
    GeoNode_SetCallback((u8 *)&D_86B17910, func_86B03228, 0);
    D_86B17910.unk_030.z = 0.5f;
    D_86B17910.unk_030.y = D_86B17910.unk_030.z;
    D_86B17910.unk_030.x = D_86B17910.unk_030.y;
    ResourceManager_LoadTextureFile(0x133);
    D_86B0E7F4 = func_87F08DF8(ResourceManager_GetTexture(0x133, 0), 0.0f, 0.0f, 0xF000000);
    func_87F024F4(&D_86B0E1A8, D_86B0E1C0, 4);
    func_87F024F4(&D_86B0E7F8, D_86B0E810, 1);
    func_87F03BB0(&D_86B178E8, 0x63);
    func_87F029B8(&D_86B181F0, *(u8 *)(D_86B181C0->session + 0x2182));
    for (i = 0; i < 4; i++) {
        ep2 = &D_86B181F0.badges[i];
        ep2->anchor = NULL;
        ep3 = &D_86B181F0.badges[i];
        ep3->offset.x = 0;
        ep3->offset.y = 55;
        ep3->offset.z = 0;
        fp = &D_86B181F0.slots[i];
        fp->model.unk_030.x = 0.9f;
        fp->model.unk_030.y = 0.9f;
        fp->model.unk_030.z = 0.9f;
        ep = &D_86B181F0.badges[i];
        ep->color[0] = 0xFF;
        ep->color[1] = 0xFF;
        ep->color[2] = 0xFF;
        ep->color[3] = 0;
    }
    func_86B007D0();
    if (*(u8 *)(D_86B181C0->session + 0x2180) == 4) {
        for (i = 0; i < 4; i++) {
            Model_InitDisplayObject((u8 *)&D_86B16DA0[i], 0, -1, D_86B16D90[i]);
            func_86B0B608(i);
            ep = &D_86B181F0.badges[i];
            ep->color[3] = 0xB4;
            ep->color[0] = 0xFF;
            ep->color[1] = 0xFF;
            ep->color[2] = 0xFF;
        }
        ModelRenderer_ClearDisplayObject((u8 *)&D_86B17910);
        Model_InitDisplayObject((u8 *)&D_86B17910, 0, -1, D_86B17908);
        ModelAnim_SetAnimation((u8 *)&D_86B17910, 1);
        ModelAnim_SetFrame((u8 *)&D_86B17910, 0x1E);
        ModelAnim_SetEventTrack((u8 *)&D_86B17910, 0);
        func_86B0B9A0();
        StageFade_StartFromOpaque(0x14);
        D_86B181C0->state = 3;
        func_87F00688();
        D_86B181C0->state = 3;
        func_87F00688();
        Audio_FadeOutMusic(0x28);
    }
}

extern void BgStage_DrawFrame(void);
extern void Gfx_DrawScreenBackground(u8 *);
extern Gfx *D_800D0510;
extern void GfxImage_ClearDepthRectangle(Gfx **, s32, s32, s32, s32);
extern s32 func_87F00930(void);
extern void GeoRender_AdvanceFrameCounter(void);
extern void Geo_RenderRootNode(void *);
extern void func_87F07FE8(void *);
extern void func_87F022F0(void);
extern void func_86B08214(void);
extern void func_87F0A5BC(void *);
extern void func_87F01D44(void);
extern void func_87F0C88C(void *);
extern void BgStage_AdvanceFrame(void);
void func_86B014E8(void) {
    s32 mode;

    BgStage_DrawFrame();
    Gfx_DrawScreenBackground(D_86B0E0A4);
    GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 320, 240);
    if (func_87F00930() == 0) {
        GeoRender_AdvanceFrameCounter();
    }
    Geo_RenderRootNode(D_86B181C0->scene);
    if (*(u8 *)(D_86B181C0->session + 0x2180) != 4) {
        mode = D_86B181C0->state;
        if (mode != 0 && mode != 1 && mode != 2 && D_86B0D160 == 0) {
            func_86B0990C();
        }
    }
    switch (D_86B181C0->state) {
    case 0:
    case 1:
    case 2:
        func_87F07FE8(&D_86B0E0A8);
        break;
    case 12:
        if (D_86B0D160 != 0) {
            func_87F07FE8(&D_86B0E0A8);
        }
        if (D_86B0D164 != 0) {
            func_87F022F0();
        }
        break;
    case 4:
        func_86B08CEC();
        break;
    case 5:
        func_86B08E08();
        func_86B08214();
        break;
    case 6:
        func_86B08214();
        break;
    case 7:
        func_86B08F18();
        func_86B08214();
        break;
    case 8:
        func_86B09378();
        func_86B08214();
        if (D_86B17DD4 != 0) {
            func_87F0A5BC(&D_86B0E0E0);
        }
        break;
    case 9:
        func_86B09478();
        func_86B08214();
        func_87F0A5BC(&D_86B0E0E0);
        break;
    case 10:
        func_87F0A5BC(&D_86B0E0E0);
        break;
    case 11:
        func_87F022F0();
        break;
    }
    if (func_87F00930() == 1) {
        func_87F01D44();
    }
    func_87F0C88C((void *)D_86B181C0->fade);
    BgStage_AdvanceFrame();
}

extern void StageContext_SetClearColor(s32);
extern void StageFade_StartFromTransparent(s32);
void func_86B01720(s32 arg0) {
    D_86B181C0->result = arg0;
    D_86B181C0->state = 0xC;
    D_86B181C0->nextState = 0xD;
    StageContext_SetClearColor((u16)0xFFFF);
    StageFade_StartFromTransparent(0xA);
}

#include "PR/ultratypes.h"
#include "3D630.h"
#include "BF50.h"
extern void func_86B0CB1C(s32);
extern void func_86B04500(s32, s32, s32, s32);
extern void Audio_SuspendSfxAndMusic(void);
extern void Audio_PlayDefaultSound(s32);
extern void Audio_PlayMusic(s32);

// FAKE: `counter` is a parameter only to make this function have 3 automatic
// locals instead of 4; the real function takes no arguments (the caller at
// 0x86B01D48 does `jal func_86B01770` with a nop delay slot). All four names
// are register-only, so the named-local count changes nothing except where
// uopt places the temp slots: with 4 named locals the loop-cursor spill temp
// lands at 0x20 instead of the target's 0x24 (differ score 8, all other 199
// instructions identical). `counter` is the only variable assigned before any
// call, so as a parameter its incoming register is dead at entry and no spill
// code is added. Without the parameter the score is 8. The definition is K&R
// style so func_86B01A94 can make that argument-less call.


void func_86B01770(counter)
    s32 counter;
{
    s32 n;
    u32 i;
    s32 value;

    counter = *(s32 *)(D_86B17A78 + 0x284);
    *(s32 *)(D_86B17A78 + 0x284) = counter + 1;
    if (*(s32 *)D_86B17A78 < 4) {
        *(f32 *)(D_86B17A78 + 0xF8) = (f32)((f64)*(f32 *)(D_86B17A78 + 0xF8) - 0.016);
    } else {
        *(f32 *)(D_86B17A78 + 0xF8) = (f32)((f64)*(f32 *)(D_86B17A78 + 0xF8) - 0.01911111111111111);
    }
    if (*(f32 *)(D_86B17A78 + 0xF8) < 0.0f) {
        *(f32 *)(D_86B17A78 + 0xF8) += TWO_PI_F;
    }
    func_86B057B0();
    func_86B0CB1C(counter);
    n = *(s32 *)(D_86B17A78 + 0x70);
    i = 0;
    if (n > 0) {
        do {
            value = *(s32 *)(D_86B17A78 + (i * 4) + 0x84);
            if (counter + 5 == value) {
                Audio_SuspendSfxAndMusic();
                n = *(s32 *)(D_86B17A78 + 0x70);
                value = *(s32 *)(D_86B17A78 + (i * 4) + 0x84);
            }
            if (counter == value) {
                *(s32 *)(D_86B17A78 + 0x44) = 3;
            }
            i += 1;
        } while (i < n);
    }
    if (counter == *(s32 *)(D_86B17A78 + 0x288)) {
        *(s32 *)(D_86B17A78 + 0x44) = 1;
        *(s32 *)(D_86B17A78 + 0x344) = 0;
        func_86B04500(0, *(s32 *)(D_86B17A78 + 0xC), *(s32 *)(D_86B17A78 + 0x10), 0);
        n = *(s32 *)(D_86B17A78 + 0xC);
        if (n == 1 && *(s32 *)(D_86B17A78 + 0x10) == 1) {
            func_86B04500(1, n, *(s32 *)(D_86B17A78 + 0x10), 0);
            func_86B04500(2, *(s32 *)(D_86B17A78 + 0xC), *(s32 *)(D_86B17A78 + 0x10), 0);
        }
    }
    if (counter == *(s32 *)(D_86B17A78 + 0x288) + 4) {
        *(s32 *)(D_86B17A78 + 0x33C) = 1;
    }
    func_86B081B4();
    if (counter >= *(s32 *)(D_86B17A78 + 0x288) + 0x64 &&
        (*(s32 *)(D_86B17A78 + 0x34) == 2 || *(s32 *)(D_86B17A78 + 0x34) == 0 || *(s32 *)(D_86B17A78 + 0x34) == 0x10 || *(s32 *)(D_86B17A78 + 0x34) == 0x11 || *(s32 *)(D_86B17A78 + 0x34) == 0x12) &&
        (*(s32 *)(D_86B17A78 + 0x38) == 2 || *(s32 *)(D_86B17A78 + 0x38) == 0 || *(s32 *)(D_86B17A78 + 0x38) == 0x10 || *(s32 *)(D_86B17A78 + 0x38) == 0x11 || *(s32 *)(D_86B17A78 + 0x38) == 0x12) &&
        (*(s32 *)(D_86B17A78 + 0x3C) == 2 || *(s32 *)(D_86B17A78 + 0x3C) == 0 || *(s32 *)(D_86B17A78 + 0x3C) == 0x10 || *(s32 *)(D_86B17A78 + 0x3C) == 0x11 || *(s32 *)(D_86B17A78 + 0x3C) == 0x12) &&
        (*(s32 *)(D_86B17A78 + 0x40) == 2 || *(s32 *)(D_86B17A78 + 0x40) == 0 || *(s32 *)(D_86B17A78 + 0x40) == 0x10 || *(s32 *)(D_86B17A78 + 0x40) == 0x11 || *(s32 *)(D_86B17A78 + 0x40) == 0x12) &&
        (*(s32 *)(D_86B17A78 + 0x344) == 0 || *(s32 *)(D_86B17A78 + 0x344) >= 0x8D)) {
        D_86B181C0->state = 7;
    }
    if (*(s32 *)(D_86B17A78 + 0x34) == 0xD || *(s32 *)(D_86B17A78 + 0x38) == 0xD || *(s32 *)(D_86B17A78 + 0x3C) == 0xD || *(s32 *)(D_86B17A78 + 0x40) == 0xD) {
        if ((*(s32 *)(D_86B17A78 + 0x498))++ < 0x19) {
            Audio_PlayDefaultSound(0xCA0F);
        }
    }
    if (*(s32 *)(D_86B17A78 + 0x358) != 0) {
        if (*(s32 *)(D_86B17A78 + 0x354) != 0) {
            if (++(*(s32 *)(D_86B17A78 + 0x358)) == 0x46 && *(s32 *)D_86B17A78 < 4) {
                Audio_PlayMusic(0x35);
            }
        }
    }
}

// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void ModelAnim_SetFrame(u8 *, s16);
extern void ModelAnim_SetAnimation(void *, s32);
// PORT: ModelRenderer_AttachDisplayObjectTo is declared in port_types.h
extern void func_87F06430(void *, s32);
extern s32 func_87F00930(void);
extern void func_87F006BC(void);
// PORT: func_87F0277C is declared in port_types.h
extern u8 StageContext_GetFadeMode(void);
extern s32 func_87F01A40(void);
extern s32 func_87F006AC(void);
extern void func_86B01720(s32);
extern s32 Fragment64_UpdateBounceAndConfirm(void *);
extern s32 D_86B0D164;
extern s32 func_87F02104(void);
extern void StageContext_SetClearColor(s32);
extern void StageFade_StartFromTransparent(s32);
extern void StageFade_StartFromOpaque(s32);
extern s32 func_87F0C6F4(void *);
extern void Audio_PlayDefaultSound(s32);
extern void Audio_PlayMusic(s32);
#define FRAG_CONFIRM() \
    if (*(s32 *)(D_86B17A78 + 0x35C) != 0) { \
        if (Fragment64_UpdateBounceAndConfirm(&D_86B0E0E0) != 0) { \
            if (*(u8 *)(D_86B181C0->session + 0x2180) == 1) { \
                func_86B01720(2); \
            } else { \
                D_86B181C0->state = 0xB; \
            } \
        } \
    }
void func_86B01A94(void) {
    s32 i;
    u8 *p;
    s32 pad;
    if (func_87F00930() == 0) {
        func_87F006BC();
    }
    func_87F0277C((s32 *)&D_86B17F30);
    switch (D_86B181C0->state) {
    case 0:
        for (i = 0; i < 4; i++) {
            ModelRenderer_ClearDisplayObject((u8 *)&D_86B16DA0[i]);
            D_86B181F0.badges[i].color[0] = 0xFF;
            D_86B181F0.badges[i].color[1] = 0xFF;
            D_86B181F0.badges[i].color[2] = 0xFF;
            D_86B181F0.badges[i].color[3] = 0;
        }
        ModelRenderer_ClearDisplayObject((u8 *)&D_86B17910);
        if (StageContext_GetFadeMode() == 0) {
            D_86B181C0->state = 1;
        }
        break;
    case 1:
        func_86B00994();
        break;
    case 2:
        func_86B08978();
        break;
    case 3:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            if (func_87F006AC() == 1) {
                Audio_PlayDefaultSound(0x2F00);
            }
            if ((*(s32 *)(D_86B17A78 + 0x284))++ == 0x41) {
                Audio_PlayMusic(0x35);
            }
            if (func_87F006AC() == 2) {
                D_86B181C0->state = 4;
                for (i = 0; i < 4; i++) {
                    sState.panelMode[i] = 0;
                }
                *(s32 *)(D_86B17A78 + 0x284) = 0;
            }
            break;
        case 3:
            func_86B01720(0);
            break;
        case 4:
            func_86B01720(1);
            break;
        }
        break;
    case 4:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            func_86B08B74();
            break;
        case 3:
            func_86B01720(0);
            break;
        case 4:
            func_86B01720(1);
            break;
        }
        break;
    case 5:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            func_86B08CF4();
            break;
        case 3:
            func_86B01720(0);
            break;
        case 4:
            func_86B01720(1);
            break;
        }
        break;
    case 6:
        switch (func_87F01A40()) {
        case 0:
            func_86B01770();
            break;
        case 2:
            break;
        case 3:
            func_86B01720(0);
            break;
        case 4:
            func_86B01720(1);
            break;
        }
        break;
    case 7:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            func_86B08E10();
            break;
        case 3:
            func_86B01720(0);
            break;
        case 4:
            func_86B01720(1);
            break;
        }
        break;
    case 8:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            func_86B08F20();
            FRAG_CONFIRM();
            break;
        case 3:
            func_86B01720(0);
            break;
        case 4:
            func_86B01720(1);
            break;
        }
        break;
    case 9:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            func_86B09380();
            if (Fragment64_UpdateBounceAndConfirm(&D_86B0E0E0) != 0) {
                if (*(u8 *)(D_86B181C0->session + 0x2180) == 1) {
                    func_86B01720(2);
                } else {
                    D_86B181C0->state = 0xB;
                }
            }
            break;
        case 3:
            func_86B01720(0);
            break;
        case 4:
            func_86B01720(1);
            break;
        }
        break;
    case 10:
        func_86B09380();
        if (Fragment64_UpdateBounceAndConfirm(&D_86B0E0E0) != 0) {
            if (*(u8 *)(D_86B181C0->session + 0x2180) == 1) {
                func_86B01720(2);
            } else {
                D_86B181C0->state = 0xB;
            }
        }
        break;
    case 11:
        D_86B0D164 = 1;
        func_86B09380();
        switch (func_87F02104()) {
        case 1:
            StageContext_SetClearColor(0);
            D_86B181C0->state = 0xC;
            D_86B181C0->nextState = 0;
            StageFade_StartFromTransparent(0xA);
            for (i = 0; i < 4; i++) {
                ModelRenderer_AttachDisplayObjectTo((u8 *)&D_86B17340[i], &D_87F15B70);
                func_87F06430((u8 *)&D_86B17340[i].unk_024, i);
                D_86B17340[i].unk_030.z = 0.16666667f;
                D_86B17340[i].unk_030.y = 0.16666667f;
                D_86B17340[i].unk_030.x = 0.16666667f;
                D_86B17340[i].unk_024.y = 50.0f;
                Model_InitDisplayObject((u8 *)&D_86B17340[i], 0, -1, D_86B16D90[i]);
                ModelAnim_SetAnimation((u8 *)&D_86B17340[i], 0);
                ModelAnim_SetFrame((u8 *)&D_86B17340[i], guRandom() % 30);
            }
            break;
        case 2:
            func_86B01720(0);
            break;
        case 3:
            func_86B01720(1);
            break;
        }
        break;
    case 12:
        func_86B09834();
        if (StageContext_GetFadeMode() == 1) {
            D_86B181C0->state = D_86B181C0->nextState;
            if (D_86B181C0->state == 0) {
                func_86B007D0();
                StageFade_StartFromOpaque(0xA);
            }
        }
        break;
    }
    func_87F0D5B8(&D_86B0E148);
    if (func_87F0C6F4((void *)D_86B181C0->fade) != 0) {
        D_86B181C0->result = 3;
        D_86B181C0->state = 0xD;
    }
}


extern void StageLoader_RunFrames(s32);
void func_86B02180(void) { s32 mode; StageLoader_RunFrames(2); StageFade_StartFromOpaque(0xA); mode = 0xD; do { Game_ReadInputs(); func_86B01A94(); func_86B014E8(); } while (D_86B181C0->state != mode); }

extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];

s32 func_86B021E8(s32 arg0, void *arg1) {
    void *stage;
    s32 pad; // FAKE: unused stack space; diff score 54 without it.
    s32 flags;

    main_pool_push_state(0x4B414D45);
    D_86B181C0 = &D_86B181C8;
    D_86B181C0->session = arg1;
    if (D_86B181C0->session[0x2180] == 4) {
        Audio_HandleEngineCommand(0xFFF);
    }
    Gfx_InitDisplayListBuffers(0x20000, 0);
    stage = StageContext_Allocate(0, 0, 2, 1, 2, 1);
    ResourceManager_Init(303);
    D_86B0E0A4 = ResourceManager_LoadImage(44);
    func_87F06EAC(105, &D_86B0E0A8, D_86B181C0->session);
    func_87F09EBC(&D_86B0E0E0, D_86B181C0->session);
    func_87F0D48C(&D_86B0E148, D_86B181C0->session, 0);
    ModelLibrary_Load(151);
    ModelLibrary_Load(216);
    ModelLibrary_Load(211);
    ModelLibrary_Load(209);
    ModelLibrary_Load(213);
    ModelLibrary_Load(203);
    ModelLibrary_Load(204);
    ModelLibrary_Load(207);
    ModelLibrary_Load(149);
    ModelLibrary_Load(150);
    //!bug: flags is never assigned; this ORs whatever the stack slot holds.
    Font_Init(D_86B0E0A8.status | 0x3D | D_86B0E100 | flags, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_86B00A3C();
    StageContext_Activate(stage);
    func_86B02180();
    StageContext_Deactivate();
    Cont_ResetInputModes();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x4B414D45);
    func_87F0F480(D_86B181C0->session);
    Audio_HandleEngineCommand(0xFFE);
    return D_86B181C0->result;
}

extern u16 D_80094904;
extern f32 __cosf(f32);
extern f32 __sinf(f32);
extern f32 sqrtf(f32);
extern void ModelAnim_SetAnimation(void *, s32);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
extern s32 ModelAnim_IsFinished(void *);
extern s32 ModelAnim_SetSpeed(u8 *, s32);
extern s32 ModelAnim_GetFrame(s32 *);
extern void Audio_PlaySoundForPlayer(u16 resource_id, u8 mode, void *resource); // PORT: as defined in src/27590.c (was variadic)
#define SPEED_CALC(m, k1, k2, k3, k4, k5, k6, k7) \
    ModelAnim_SetSpeed(m, (s32)(81920.0f * sqrtf((*(f32 *)(D_86B17A78 + idx * 8 + 0x14) - *(f32 *)(D_86B17A78 + idx * 8 + 0x98)) * (*(f32 *)(D_86B17A78 + idx * 8 + 0x14) - *(f32 *)(D_86B17A78 + idx * 8 + 0x98)) + (*(f32 *)(D_86B17A78 + idx * 8 + 0x18) - *(f32 *)(D_86B17A78 + idx * 8 + 0x9C)) * (*(f32 *)(D_86B17A78 + idx * 8 + 0x18) - *(f32 *)(D_86B17A78 + idx * 8 + 0x9C))) \
        / sqrtf((130.0f * (__cosf(0.016f) - __cosf(0.0f))) * (130.0f * (__cosf(0.016f) - __cosf(0.0f))) + (130.0f * (__sinf(0.016f) - __sinf(0.0f))) * (130.0f * (__sinf(0.016f) - __sinf(0.0f))))))
s32 func_86B023FC(s32 arg0, u8 *arg1) {
    u8 *s1;
    s32 state;
    s32 idx;
    s32 v;

    idx = (s32)((S1_unk_D_86002F58_004_000 *)arg1)->unk_000.unk_14;
    *(s32 *)&((S1_unk_D_86002F58_004_000 *)arg1)->unk_0A0.rgba = -0x100;
    if (D_80094904 != D_86B12AE8[idx] && arg0 != 0 && arg0 == 2) {
        ((S1_unk_D_86002F58_004_000 *)arg1)->unk_024.x = *(f32 *)(D_86B17A78 + idx * 8 + 0x14);
        ((S1_unk_D_86002F58_004_000 *)arg1)->unk_024.z = *(f32 *)(D_86B17A78 + idx * 8 + 0x18);
        ((S1_unk_D_86002F58_004_000 *)arg1)->unk_01E.y = *(s16 *)(D_86B17A78 + idx * 2 + 0xE8);
        s1 = D_86B17A78 + idx * 4;
        switch (*(s32 *)(s1 + 0x34)) {
        case 0:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 0);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            break;
        case 1:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 1);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                *(s32 *)(s1 + 0x34) = 2;
            }
            break;
        case 2:
        case 4:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 2);
            SPEED_CALC((u8 *)&D_86B16DA0[idx], 0, 0, 0, 0, 0, 0, 0);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            break;
        case 3:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 3);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                *(s32 *)(s1 + 0x34) = 0;
            }
            break;
        case 5:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 4);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                *(s32 *)(s1 + 0x34) = 6;
            }
            break;
        case 7:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 2);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            break;
        case 8:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 2);
            SPEED_CALC((u8 *)&D_86B16DA0[idx], 0, 0, 0, 0, 0, 0, 0);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            break;
        case 9:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 5);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            ModelAnim_SetSpeed((u8 *)&D_86B16DA0[idx], 0x4000);
            break;
        case 6:
        case 12:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 5);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            ModelAnim_SetSpeed((u8 *)&D_86B16DA0[idx], 0x10000);
            break;
        case 10:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 6);
            ModelAnim_SetSpeed((u8 *)&D_86B16DA0[idx], 0x18000);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                v = *(s32 *)(s1 + 0xC8);
                *(s32 *)(s1 + 0x34) = v;
                if (v == 0xE) {
                    Audio_PlaySoundForPlayer(0xAF03, (u8)idx, D_86B17A78 + idx * 2 + 0x49C);
                }
            }
            if (*(f32 *)(s1 + 0x48) <= 45.0f) {
                if (*(s32 *)(s1 + 0xC8) == 0xE) {
                    *(s32 *)(s1 + 0x34) = *(s32 *)(s1 + 0xC8);
                    *(f32 *)(s1 + 0x48) = 45.0f;
                    *(f32 *)(s1 + 0xD8) = (130.0f - *(f32 *)(s1 + 0x48)) / 14.0f;
                    Audio_PlaySoundForPlayer(0xAF03, (u8)idx, D_86B17A78 + idx * 2 + 0x49C);
                }
            }
            break;
        case 11:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 6);
            ModelAnim_SetSpeed((u8 *)&D_86B16DA0[idx], 0x18000);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                *(s32 *)(s1 + 0x34) = *(s32 *)(s1 + 0xC8);
            }
            break;
        case 13:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 7);
            ModelAnim_SetSpeed((u8 *)&D_86B16DA0[idx], 0x10000);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_GetFrame((s32 *)(u8 *)&D_86B16DA0[idx]) == 0) {
                if (*(s32 *)(s1 + 0x1A4) != 0) {
                    *(s32 *)(s1 + 0x1B4) += 1;
                }
            }
            if (*(s32 *)(s1 + 0x1A4) != 0) {
                *(s32 *)(s1 + 0x1A4) += 1;
            }
            if (*(s32 *)(s1 + 0x214) != 0) {
                *(s32 *)(s1 + 0x214) -= 1;
                ((s32 *)(D_86B17A78 + idx * 20 + 0x220))[*(s32 *)(s1 + 0x1B4)] += 1;
            }
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                if (*(s32 *)(s1 + 0x1A4) != 0) {
                    *(s32 *)(s1 + 0x1A4) = 0;
                }
                if (D_86B181C0->state == 6) {
                    *(s32 *)(s1 + 0x34) = 7;
                }
                if (D_86B17C18 != 0) {
                    *(s32 *)(s1 + 0x34) = 0x15;
                }
            }
            break;
        case 14:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 8);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                *(s32 *)(s1 + 0x34) = 2;
            }
            break;
        case 15:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 9);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 1);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                *(f32 *)(s1 + 0x48) = (f32)((f64)*(f32 *)(s1 + 0x48) + 35.58583333333334);
                *(s32 *)(s1 + 0x34) = 7;
            }
            break;
        case 16:
            if (*(f32 *)(s1 + 0x48) != 180.0f) {
                *(s32 *)&((S1_unk_D_86002F58_004_000 *)arg1)->unk_0A0.rgba = 0x9F;
            }
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 10);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                *(s32 *)(s1 + 0x34) = 0x11;
                Audio_PlaySoundForPlayer(0xAF07, (u8)idx, D_86B17A78 + idx * 2 + 0x49C);
            }
            break;
        case 17:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 11);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                *(s32 *)(s1 + 0x34) = 0x12;
            }
            break;
        case 18:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 12);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                *(s32 *)(s1 + 0x34) = 0;
            }
            break;
        case 19:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 13);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 2);
            if (ModelAnim_IsFinished((u8 *)&D_86B16DA0[idx])) {
                if (D_86B17C18 != 0) {
                    *(s32 *)(s1 + 0x34) = 0x14;
                } else {
                    *(s32 *)(s1 + 0x34) = 7;
                }
            }
            break;
        case 20:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 14);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 3);
            break;
        case 21:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 2);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            break;
        case 22:
        case 23:
            ModelAnim_SetAnimation((u8 *)&D_86B16DA0[idx], 5);
            ModelAnim_SetEventTrack((u8 *)&D_86B16DA0[idx], 0);
            ModelAnim_SetSpeed((u8 *)&D_86B16DA0[idx], 0x10000);
            break;
        }
        switch (*(s32 *)(s1 + 0x34)) {
        case 0xD: {
            MinigamePlayerBadge *p = &D_86B181F0.badges[idx]; p->offset.x = *(f32 *)(D_86B17A78 + idx * 8 + 0x14); v = ModelAnim_GetFrame((s32 *)(u8 *)&D_86B16DA0[idx]);
            p->offset.y = (f32)((f64)D_86B0D20C[v] * 0.16666666666666666 * 50.0 - 5.260833);
            p->offset.z = *(f32 *)(D_86B17A78 + idx * 8 + 0x18);
            break; }
        case 0xE: {
            MinigamePlayerBadge *p = &D_86B181F0.badges[idx]; p->offset.x = *(f32 *)(D_86B17A78 + idx * 8 + 0x14); v = ModelAnim_GetFrame((s32 *)(u8 *)&D_86B16DA0[idx]);
            p->offset.y = (f32)((f64)D_86B0D2D4[v] * 0.16666666666666666 * 50.0 - 5.260833);
            p->offset.z = *(f32 *)(D_86B17A78 + idx * 8 + 0x18);
            break; }
        default: {
            MinigamePlayerBadge *p = &D_86B181F0.badges[idx];
            p->offset.x = *(f32 *)(D_86B17A78 + idx * 8 + 0x14);
            p->offset.y = 55.0f;
            p->offset.z = *(f32 *)(D_86B17A78 + idx * 8 + 0x18);
            break; }
        }
    }
    D_86B12AE8[idx] = D_80094904;
    return 0;
}

extern s32 ModelAnim_SetSpeed(u8 *, s32);
extern s32 ModelAnim_GetFrame(s32 *);
extern u16 D_80094904;
extern void ModelAnim_SetAnimation(void *, s32);
extern void Audio_PlayDefaultSound(s32);
s32 func_86B03228(s32 arg0, s32 arg1) {
    s32 i;
    if (D_86B178E0 != D_80094904) {
        if (guRandom() % 300 == 0) {
            ModelAnim_SetEventFrame((void *)&D_86B17910, 0);
        }
        if (arg0 != 0 && arg0 == 2) {
            switch (D_86B17ABC) {
            case 0:
                ModelAnim_SetAnimation((void *)&D_86B17910, 0);
                break;
            case 1:
                ModelAnim_SetAnimation((void *)&D_86B17910, 1);
                if (*(s32 *)D_86B17A78 < 5) {
                    if (ModelAnim_GetFrame(&D_86B17910) == 0) {
                        Audio_FadeOutMusic(2);
                    }
                }
                if (ModelAnim_GetFrame(&D_86B17910) == 5) {
                    Audio_PlayDefaultSound(0xAF01);
                }
                break;
            case 2:
                ModelAnim_SetAnimation((void *)&D_86B17910, 2);
                if (ModelAnim_GetFrame(&D_86B17910) == 0) {
                    Audio_PlayDefaultSound(0xAF08);
                }
                if (ModelAnim_GetFrame(&D_86B17910) == 5) {
                    Audio_PlayDefaultSound(0xAF00);
                    if (*(s32 *)D_86B17A78 < 5) {
                        if (*(s32 *)D_86B17A78 < 4) {
                            Audio_PlayMusic(0x36);
                        } else {
                            Audio_PlayMusic(0x65);
                        }
                    }
                }
                if (ModelAnim_GetFrame(&D_86B17910) == 5) {
                    if (*(s32 *)D_86B17A78 < 5) {
                        func_86B0952C();
                    }
                }
                if (ModelAnim_IsFinished((void *)&D_86B17910) != 0) {
                    D_86B17ABC = 0;
                }
                break;
            case 3:
                ModelAnim_SetAnimation((void *)&D_86B17910, 1);
                if (ModelAnim_GetFrame(&D_86B17910) >= 5) {
                    D_86B17ABC = 5;
                }
                break;
            case 4:
                ModelAnim_SetAnimation((void *)&D_86B17910, 1);
                if (ModelAnim_GetFrame(&D_86B17910) >= 5) {
                    D_86B17ABC = 6;
                }
                break;
            case 5:
                ModelAnim_SetAnimation((void *)&D_86B17910, 1);
                ModelAnim_SetSpeed((u8 *)&D_86B17910, 0xFFFF0000);
                if (ModelAnim_GetFrame(&D_86B17910) < 0) {
                    D_86B17ABC = 0;
                    Audio_ResumeSfxAndMusic();
                }
                if (ModelAnim_GetFrame(&D_86B17910) == 4) {
                    for (i = 2; i != 10; i += 4) {}
                }
                break;
            case 6:
                ModelAnim_SetAnimation((void *)&D_86B17910, 1);
                ModelAnim_SetSpeed((u8 *)&D_86B17910, 0xFFFF0000);
                if (ModelAnim_GetFrame(&D_86B17910) < 0) {
                    D_86B17ABC = 3;
                }
                if (ModelAnim_GetFrame(&D_86B17910) == 4) {
                    for (i = 2; i != 10; i += 4) {}
                }
                break;
            }
        }
    }
    D_86B178E0 = D_80094904;
    return 0;
}


extern s32 ModelAnim_GetFrame(s32 *);
s32 func_86B0355C(s32 arg0, u8 *arg1) {
    s32 idx = (s32)((S1_unk_D_86002F58_004_000 *)arg1)->unk_000.unk_14;
    s32 pad; // FAKE
    S1_unk_D_86002F58_004_000 *model;

    if ((arg0 != 0) && (arg0 == 2)) {
        model = &D_86B16DA0[idx];
        ((S1_unk_D_86002F58_004_000 *)arg1)->unk_024.x = model->anchors[0].position.x;
        ((S1_unk_D_86002F58_004_000 *)arg1)->unk_024.z = model->anchors[0].position.z;
        if (*(s32 *)(D_86B17A78 + idx * 4 + 0x34) == 16 && *(f32 *)(D_86B17A78 + idx * 4 + 0x48) != 180.0f) {
            if (ModelAnim_GetFrame((s32 *)model) % 3 == 0) {
                func_86B05484(model->anchors[0].position.x, model->anchors[0].position.y, model->anchors[0].position.z, 0xFF);
            }
        }
    }
    return 0;
}

extern void *D_87F119DC;
extern void *D_87F119D8;
// PORT: func_87F026E8 is declared in port_types.h
extern s32 D_86B17B44, D_86B17B48, D_86B17B4C;
extern f32 D_80087E50[];
extern f32 D_80088E50[];
extern f32 func_86B05738(f32);
extern void func_86B04970(s32, s32, s32, s32, f32, f32, f32);
extern void func_86B052BC(s32);
extern void func_8003EF60(void *);
#define V20 (((MinigameModelSlot *)D_87F119DC)->dataIndex)
void func_86B03628(void) {
    u32 m;
    s32 i;
    s32 st;
    s32 changed = 0;
    s32 result;
    s32 buttons;
    s32 d0;
    s32 mode;
    s32 d2;
    s32 d1;
    u8 *p;
    s32 n;
    f32 fv;
    s16 rnd;
    f32 ang;

    mode = V20 / 1000;
    d2 = V20 / 100 % 10;
    d1 = V20 / 10 % 10;
    d0 = V20 % 10;
    switch (mode) {
    case 0:
        if (D_86B17A78 + d1 * 4) {} // FAKE: makes uopt create this item first so the &D_86B0D1FC[i] spill takes retail's stack slot
        switch (*(s32 *)(D_86B17A78 + 0x44)) {
        case 1:
            break;
        case 2:
            if (d0 != 1) {
                changed = 1;
                func_86B04500(d1, mode, d2, 1);
            }
            break;
        }
        break;
    case 1:
        switch (*(s32 *)(D_86B17A78 + 0x44)) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            if (d0 != 1) {
                changed = 1;
                func_86B04500(d1, mode, d2, 1);
            }
            break;
        }
        break;
    case 2:
        switch (*(s32 *)(D_86B17A78 + 0x44)) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            if (d0 != 1) {
                changed = 1;
                func_86B04500(d1, mode, d2, 1);
            }
            break;
        }
        break;
    default:
        break;
    }

    st = *(s32 *)(D_86B17A78 + 0x344);
    if (st != 0) {
        if (st < 0x47) {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = 0x9F;
        } else if (st < 0x6E) {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = 0x1B7 - st * 4;
        } else {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_0A0.rgba = 0;
        }
    }

    result = func_86B05548(&buttons);
    if (result != 0) {
        if (result == 1) {
            if (mode == 0) {
                for (i = 0; i < 4; i++) {
                    if (D_86B0D838[i] & buttons) {
                        if (d2 != 0) {
                            if (d2 == 1) {
                                ((s32 *)(D_86B17A78 + 0x17C))[i] += 0x1F4;
                                ((s32 (*)[5])(D_86B17A78 + 0x1C4))[i][((s32 *)(D_86B17A78 + 0x1B4))[i]] = 1;
                                ((s32 *)(D_86B17A78 + 0x1A4))[i] = 2;
                            }
                        } else {
                            ((s32 *)(D_86B17A78 + 0x17C))[i] += 0x3E8;
                            ((s32 (*)[5])(D_86B17A78 + 0x1C4))[i][((s32 *)(D_86B17A78 + 0x1B4))[i]] = 0;
                            ((s32 *)(D_86B17A78 + 0x1A4))[i] = 2;
                        }
                        changed = 1;
                        ((s32 *)(D_86B17A78 + 0x34))[i] = 0xB;
                        ((s32 *)(D_86B17A78 + 0xC8))[i] = 0xD;
                        Audio_PlaySoundForPlayer(0xAF05, i, D_86B17A78 + i * 2 + 0x49C);
                        func_86B04970(mode, d2, buttons, result,
                                      ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x,
                                      ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y,
                                      ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z);
                        *(s32 *)(D_86B17A78 + 0x354) = 1;
                    } else {
                        if (((s32 *)(D_86B17A78 + 0x34))[i] == 6 || ((s32 *)(D_86B17A78 + 0x34))[i] == 10) {
                            ((s32 *)(D_86B17A78 + 0xC8))[i] = 0xE;
                        }
                    }
                }
            } else if (mode == 1) {
                for (i = 0; i < 4; i++) {
                    if ((m = D_86B0D838[i]) & buttons) {
                        switch (d2) {
                        case 0:
                            ((s32 (*)[5])(D_86B17A78 + 0x1C4))[i][((s32 *)(D_86B17A78 + 0x1B4))[i]] = 2;
                            ((s32 *)(D_86B17A78 + 0x17C))[i] += 0x64;
                            ((s32 *)(D_86B17A78 + 0x1A4))[i] = 2;
                            ((s32 *)(D_86B17A78 + 0x214))[i] += 1;
                            n = --*(s32 *)(D_86B17A78 + d1 * 4 + 0x348);
                            if (n < 0) {
                                *(s32 *)(D_86B17A78 + d1 * 4 + 0x348) = 0;
                                n = 0;
                            }
                            func_86B04970(mode, d2, m, result,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].x,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].y,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].z);
                                                    break;
                        case 1:
                            ((s32 (*)[5])(D_86B17A78 + 0x1C4))[i][((s32 *)(D_86B17A78 + 0x1B4))[i]] = 2;
                            ((s32 *)(D_86B17A78 + 0x17C))[i] += 0x64;
                            ((s32 *)(D_86B17A78 + 0x1A4))[i] = 2;
                            ((s32 *)(D_86B17A78 + 0x214))[i] += 1;
                            n = --*(s32 *)(D_86B17A78 + d1 * 4 + 0x348);
                            if (n < 0) {
                                *(s32 *)(D_86B17A78 + d1 * 4 + 0x348) = 0;
                                n = 0;
                            }
                            func_86B04970(mode, d2, m, result,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].x,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].y,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].z);
                                                    break;
                        }
                        ((s32 *)(D_86B17A78 + 0xC8))[i] = 0xD;
                        if (((s32 *)(D_86B17A78 + 0x4A4))[i] == 0) {
                            Audio_PlaySoundForPlayer(0xAF05, i, D_86B17A78 + i * 2 + 0x49C);
                            ((s32 *)(D_86B17A78 + 0x4A4))[i] = 1;
                        }
                    }
                }
                if (*(s32 *)(D_86B17A78 + d1 * 4 + 0x348) <= 0) {
                    *(s32 *)(D_86B17A78 + d1 * 4 + 0x348) = 0;
                    *(s32 *)(D_86B17A78 + 0x354) = 1;
                    changed = 1;
                }
            } else if (mode == 2) {
                for (i = 0; i < 4; i++) {
                    if (D_86B0D838[i] & buttons) {
                        ((s32 *)(D_86B17A78 + 0x34))[i] = 0x10;
                        fv = func_86B05738(((f32 *)(D_86B17A78 + 0x58))[i]);
                        ((f32 *)(D_86B17A78 + 0x58))[i] = fv;
                        ang = D_86B0D1FC[i];
                        ((f32 *)(D_86B17A78 + 0xFC))[i] = fv - ang;
                        if (fv < ang) {
                            ((f32 *)(D_86B17A78 + 0xFC))[i] += 6.2831855f;
                        }
                    }
                }
                Audio_PlayDefaultSound(0xAF06);
                if (*(s32 *)(D_86B17A78 + 0x344) == 0) {
                    func_86B052BC(0);
                    *(s32 *)(D_86B17A78 + 0x344) = 1;
                    for (i = 0; i < 4; i++) {
                        if (D_86B0D838[i] & buttons) {
                            Audio_PlaySoundForPlayer(0xAF0B, i, D_86B17A78 + i * 2 + 0x49C);
                        }
                    }
                }
            }
        } else {
            if (mode == 0) {
                for (i = 0; i < 4; i++) {
                    if (D_86B0D838[i] & buttons) {
                        if (d2 != 0) {
                            if (d2 == 1) {
                                ((s32 *)(D_86B17A78 + 0x17C))[i] += 0x1F4;
                                ((s32 (*)[5])(D_86B17A78 + 0x1C4))[i][((s32 *)(D_86B17A78 + 0x1B4))[i]] = 1;
                                ((s32 *)(D_86B17A78 + 0x1A4))[i] = 2;
                            }
                        } else {
                            ((s32 *)(D_86B17A78 + 0x17C))[i] += 0x3E8;
                            ((s32 (*)[5])(D_86B17A78 + 0x1C4))[i][((s32 *)(D_86B17A78 + 0x1B4))[i]] = 0;
                            ((s32 *)(D_86B17A78 + 0x1A4))[i] = 2;
                        }
                        changed = 1;
                        ((s32 *)(D_86B17A78 + 0xC8))[i] = 0xD;
                        Audio_PlaySoundForPlayer(0xAF05, i, D_86B17A78 + i * 2 + 0x49C);
                        func_86B04970(mode, d2, D_86B0D838[i], result,
                                      ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x,
                                      ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y,
                                      ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z);
                        *(s32 *)(D_86B17A78 + 0x354) = 1;
                    } else {
                        if (((s32 *)(D_86B17A78 + 0x34))[i] == 6 || ((s32 *)(D_86B17A78 + 0x34))[i] == 10) {
                            ((s32 *)(D_86B17A78 + 0xC8))[i] = 0xE;
                        }
                    }
                }
            } else if (mode == 1) {
                for (i = 0; i < 4; i++) {
                    if ((m = D_86B0D838[i]) & buttons) {
                        switch (d2) {
                        case 0:
                            ((s32 (*)[5])(D_86B17A78 + 0x1C4))[i][((s32 *)(D_86B17A78 + 0x1B4))[i]] = 2;
                            ((s32 *)(D_86B17A78 + 0x17C))[i] += 0x64;
                            ((s32 *)(D_86B17A78 + 0x1A4))[i] = 2;
                            ((s32 *)(D_86B17A78 + 0x214))[i] += 1;
                            n = --*(s32 *)(D_86B17A78 + d1 * 4 + 0x348);
                            if (n < 0) {
                                *(s32 *)(D_86B17A78 + d1 * 4 + 0x348) = 0;
                                n = 0;
                            }
                            func_86B04970(mode, d2, m, result,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].x,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].y,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].z);
                                                    break;
                        case 1:
                            ((s32 (*)[5])(D_86B17A78 + 0x1C4))[i][((s32 *)(D_86B17A78 + 0x1B4))[i]] = 2;
                            ((s32 *)(D_86B17A78 + 0x17C))[i] += 0x64;
                            ((s32 *)(D_86B17A78 + 0x1A4))[i] = 2;
                            ((s32 *)(D_86B17A78 + 0x214))[i] += 1;
                            n = --*(s32 *)(D_86B17A78 + d1 * 4 + 0x348);
                            if (n < 0) {
                                *(s32 *)(D_86B17A78 + d1 * 4 + 0x348) = 0;
                                n = 0;
                            }
                            func_86B04970(mode, d2, m, result,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].x,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].y,
                                          ((V16 *)&((MinigameModelSlot *)D_87F119DC)->model.anchors[0].position.x)[9 - n].z);
                                                    break;
                        }
                        ((s32 *)(D_86B17A78 + 0xC8))[i] = 0xD;
                        if (((s32 *)(D_86B17A78 + 0x4A4))[i] == 0) {
                            Audio_PlaySoundForPlayer(0xAF05, i, D_86B17A78 + i * 2 + 0x49C);
                            ((s32 *)(D_86B17A78 + 0x4A4))[i] = 1;
                        }
                    }
                }
                if (*(s32 *)(D_86B17A78 + d1 * 4 + 0x348) <= 0) {
                    *(s32 *)(D_86B17A78 + d1 * 4 + 0x348) = 0;
                    *(s32 *)(D_86B17A78 + 0x354) = 1;
                    changed = 1;
                }
            } else if (mode == 2) {
                for (i = 0; i < 4; i++) {
                    if (!(D_86B0D838[i] & buttons)) {
                    } else if (D_86B0D838[i] & buttons) {
                        ((s32 *)(D_86B17A78 + 0x34))[i] = 0x10;
                        fv = func_86B05738(((f32 *)(D_86B17A78 + 0x58))[i]);
                        ((f32 *)(D_86B17A78 + 0x58))[i] = fv;
                        ang = D_86B0D1FC[i];
                        ((f32 *)(D_86B17A78 + 0xFC))[i] = fv - ang;
                        if (fv < ang) {
                            ((f32 *)(D_86B17A78 + 0xFC))[i] += 6.2831855f;
                        }
                    }
                }
                Audio_PlayDefaultSound(0xAF06);
                if (*(s32 *)(D_86B17A78 + 0x344) == 0) {
                    func_86B052BC(0);
                    *(s32 *)(D_86B17A78 + 0x344) = 1;
                    for (i = 0; i < 4; i++) {
                        if (D_86B0D838[i] & buttons) {
                            Audio_PlaySoundForPlayer(0xAF0B, i, D_86B17A78 + i * 2 + 0x49C);
                        }
                    }
                }
            }
        }
    }

    if (changed != 0 && mode == 1) {
        for (i = 0; i < 4; i++) {
            if (!(D_86B0D838[i] & buttons)) {
                if (((s32 *)(D_86B17A78 + 0x34))[i] == 6 || ((s32 *)(D_86B17A78 + 0x34))[i] == 10) {
                    ((s32 *)(D_86B17A78 + 0xC8))[i] = 0xE;
                }
            }
        }
        *(s32 *)(D_86B17A78 + 0x340) = 1;
    }

    if (*(s32 *)(D_86B17A78 + 0x44) == 0) {
        changed = 1;
    }
    if (*(s32 *)(D_86B17A78 + 0x344) != 0) {
        *(s32 *)(D_86B17A78 + 0x344) += 1;
        fv = (f32)(guRandom() % 0x24);
        rnd = guRandom() % 0xFFFF;
        if (*(s32 *)(D_86B17A78 + 0x344) == 0x19) {
            n = ((u16)rnd) >> 4;
            *(s32 *)(D_86B17A78 + 0x354) = 1;
            *(s32 *)(D_86B17A78 + 0x284) = *(s32 *)(D_86B17A78 + 0x288) + 0x64;
            func_86B05484(D_80088E50[n] * fv, 35.0f, D_80087E50[n] * fv, 0xFF);
        }
        if (*(s32 *)(D_86B17A78 + 0x344) == 0x1C) {
            n = ((u16)rnd) >> 4;
            func_86B05484(D_80088E50[n] * fv, 35.0f, D_80087E50[n] * fv, 0xFF);
        }
        if (*(s32 *)(D_86B17A78 + 0x344) == 0x1F) {
            n = ((u16)rnd) >> 4;
            func_86B05484(D_80088E50[n] * fv, 35.0f, D_80087E50[n] * fv, 0xFF);
        }
        if (*(s32 *)(D_86B17A78 + 0x344) == 0x28) {
            n = ((u16)rnd) >> 4;
            func_86B05484(D_80088E50[n] * fv, 35.0f, D_80087E50[n] * fv, 0xFF);
        }
        if (*(s32 *)(D_86B17A78 + 0x344) == 0x2B) {
            n = ((u16)rnd) >> 4;
            func_86B05484(D_80088E50[n] * fv, 35.0f, D_80087E50[n] * fv, 0xFF);
        }
    }

    if (mode == 1) {
        switch (d2) {
        case 0:
            ModelAnim_SetEventFrame(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), (s16)(9 - *(s32 *)(D_86B17A78 + d1 * 4 + 0x348)));
            func_8003EF60((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00);
            break;
        case 1:
            ModelAnim_SetEventFrame(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), (s16)(9 - *(s32 *)(D_86B17A78 + d1 * 4 + 0x348)));
            func_8003EF60((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00);
            break;
        }
    }
    if (changed != 0) {
        *(s32 *)(D_86B17A78 + 0x358) = 1;
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}

/* mkdraft:func_86B04500 begin */
extern void ModelAnim_SetFrame(u8 *arg0, s16 value);
extern void ModelAnim_SetAnimation(void *, s32);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h


void func_86B04500(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 pad[2]; // FAKE: 8 unused bytes of frame; without them IDO sizes the frame 0x28, moving the argument home slots from 0x30..0x3C to 0x28..0x34 (score 146)
    u8 *result;
    u8 *node;
    result = func_87F025B8(&D_86B0E9A0, func_86B03628);
    if (result == NULL) return;
    // Packed index stored as four decimal places: arg1 thousands, arg2 hundreds, arg0 tens, arg3 ones.
    ((MinigameModelSlot *)result)->dataIndex = (arg1 * 1000) + (arg2 * 100) + (arg0 * 10) + arg3;
    node = (u8 *)&((MinigameModelSlot *)result)->model;
    switch(arg0) {
    case 0: ((MinigameModelSlot *)result)->model.unk_024.x = 0; ((MinigameModelSlot *)result)->model.unk_024.y = 0; ((MinigameModelSlot *)result)->model.unk_024.z = 0; break;
    case 1: ((MinigameModelSlot *)result)->model.unk_024.x = (-4.46f); ((MinigameModelSlot *)result)->model.unk_024.z = 0; ((MinigameModelSlot *)result)->model.unk_024.y = -10.0f; break;
    case 2: ((MinigameModelSlot *)result)->model.unk_024.x = 4.46f; ((MinigameModelSlot *)result)->model.unk_024.z = 0; ((MinigameModelSlot *)result)->model.unk_024.y = -10.0f; break;
    default: break;
    }
    ((MinigameModelSlot *)result)->frames = 0;
    ((MinigameModelSlot *)result)->model.unk_030.z = 0.35555556f;
    ((MinigameModelSlot *)result)->model.unk_030.y = 0.35555556f;
    ((MinigameModelSlot *)result)->model.unk_030.x = 0.35555556f;
    ModelRenderer_ClearDisplayObject(node);
    switch(arg1) {
    case 0:
        switch(arg2) {
        case 0: Model_InitDisplayObject(node, 0, -1, D_86B0E194); break;
        case 1: Model_InitDisplayObject(node, 0, -1, D_86B0E198); break;
        }
        switch(arg3) {
        case 0: ModelAnim_SetAnimation(node, 0); ModelAnim_SetFrame(node, 0); break;
        case 1: ModelAnim_SetAnimation(node, 1); ModelAnim_SetFrame(node, 1); break;
        }
        break;
    case 1:
        ((MinigameModelSlot *)result)->model.unk_030.z = 0.35555556f;
        ((MinigameModelSlot *)result)->model.unk_030.y = 0.35555556f;
        ((MinigameModelSlot *)result)->model.unk_030.x = 0.35555556f;
        switch(arg2) {
        case 0: Model_InitDisplayObject(node, 0, -1, D_86B0E190); ModelAnim_SetEventTrack(node, 0); break;
        case 1: Model_InitDisplayObject(node, 0, -1, D_86B0E190); ModelAnim_SetEventTrack(node, 0); break;
        }
        switch(arg3) {
        case 0: ModelAnim_SetAnimation(node, 0); ModelAnim_SetFrame(node, 0); break;
        case 1: ModelAnim_SetAnimation(node, 1); ModelAnim_SetFrame(node, 1); break;
        }
        break;
    case 2:
        ((MinigameModelSlot *)result)->model.unk_030.z = 0.5f;
        ((MinigameModelSlot *)result)->model.unk_030.y = 0.5f;
        ((MinigameModelSlot *)result)->model.unk_030.x = 0.5f;
        ((MinigameModelSlot *)result)->model.unk_024.z = 0.0f;
        Model_InitDisplayObject(node, 0, -1, D_86B0E188);
        switch(arg3) {
        case 0: ModelAnim_SetAnimation(node, 1); ModelAnim_SetFrame(node, 0); break;
        case 1: ModelAnim_SetAnimation(node, 2); ModelAnim_SetFrame(node, 1); break;
        }
        break;
    }
}
/* mkdraft:func_86B04500 end */

// PORT: func_87F026E8 is declared in port_types.h
extern void *D_87F119D8;
extern void * D_87F119DC;
void func_86B04870(void) {
    s32 result = 0;
    s32 divisor = 30;
    u8 *obj;
    obj = D_87F119DC;
    ((MinigameModelSlot *)obj)->model.unk_024.x += ((MinigameModelSlot *)obj)->unk_10.x;
    obj = D_87F119DC;
    ((MinigameModelSlot *)obj)->model.unk_024.y += ((MinigameModelSlot *)obj)->unk_10.y;
    obj = D_87F119DC;
    ((MinigameModelSlot *)obj)->model.unk_024.z += ((MinigameModelSlot *)obj)->unk_10.z;
    obj = D_87F119DC;
    ((MinigameModelSlot *)obj)->unk_10.y -= (f32)(*(u32 *)&((MinigameModelSlot *)obj)->dataIndex / divisor);
    obj = D_87F119DC;
    ((MinigameModelSlot *)obj)->model.materialAlpha -= *(u32 *)&((MinigameModelSlot *)obj)->dataIndex % divisor;
    obj = D_87F119DC;
    if (((MinigameModelSlot *)obj)->frames >= 25) result = 1;
    if (result) func_87F026E8(D_87F119D8, obj);
}

// PORT: func_87F025B8 is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void ModelAnim_SetAnimation(void *, s32);
extern s32 ModelAnim_SetSpeed(u8 *, s32);


void func_86B04970(s32 arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4,
                   f32 arg5, f32 arg6) {
    f64 pad; // FAKE: never referenced; IDO still reserves 8 bytes, giving the
              // 0x30 frame the target uses (score without it: 154)
    u8 *ptr;
    u8 *anim;

    ptr = func_87F025B8(&D_86B0EE60, func_86B04870);
    if (ptr != NULL) {
        ((MinigameModelSlot *)ptr)->model.unk_024.x = arg4;
        ((MinigameModelSlot *)ptr)->model.unk_024.y = arg5;
        ((MinigameModelSlot *)ptr)->model.unk_024.z = arg6;
        ((MinigameModelSlot *)ptr)->unk_10.x = 0.0f;
        ((MinigameModelSlot *)ptr)->unk_10.z = 0.0f;
        ((MinigameModelSlot *)ptr)->model.materialAlpha = 0xFF;
        ((MinigameModelSlot *)ptr)->unk_10.y = 12.0f;
        if (arg2 != 1 && arg2 != 2 && arg2 != 4 && arg2 != 8) {
            // one expression so IDO keeps the 0x1C store before the 0x20 store
            ((MinigameModelSlot *)ptr)->dataIndex = 81, ((MinigameModelSlot *)ptr)->frames = 13;
            ((MinigameModelSlot *)ptr)->unk_10.y = 24.0f;
        } else {
            switch (guRandom() % 3) {
                case 0:
                    ((MinigameModelSlot *)ptr)->unk_10.y = 12.0f;
                    ((MinigameModelSlot *)ptr)->dataIndex = 35;
                    break;
                case 1:
                    ((MinigameModelSlot *)ptr)->unk_10.y = 13.0f;
                    ((MinigameModelSlot *)ptr)->dataIndex = 35;
                    break;
                case 2:
                    ((MinigameModelSlot *)ptr)->unk_10.y = 12.5f;
                    ((MinigameModelSlot *)ptr)->dataIndex = 35;
                    break;
            }
            ((MinigameModelSlot *)ptr)->frames = 0;
        }
        switch (arg2) {
            case 1:
                switch (arg0) {
                    case 0:
                        if (arg3 != 1) {
                            ((MinigameModelSlot *)ptr)->unk_10.x = *(f32 *)(D_86B17A78 + 0x14) / 25.0f;
                            ((MinigameModelSlot *)ptr)->unk_10.z = *(f32 *)(D_86B17A78 + 0x18) / 25.0f;
                        }
                        break;
                    case 1:
                        ((MinigameModelSlot *)ptr)->unk_10.x = (*(f32 *)(D_86B17A78 + 0x14) - arg4) / 25.0f;
                        ((MinigameModelSlot *)ptr)->unk_10.z = (*(f32 *)(D_86B17A78 + 0x18) - arg6) / 25.0f;
                        break;
                }
                break;
            case 2:
                switch (arg0) {
                    case 0:
                        if (arg3 != 1) {
                            ((MinigameModelSlot *)ptr)->unk_10.x = *(f32 *)(D_86B17A78 + 0x1C) / 25.0f;
                            ((MinigameModelSlot *)ptr)->unk_10.z = *(f32 *)(D_86B17A78 + 0x20) / 25.0f;
                        }
                        break;
                    case 1:
                        ((MinigameModelSlot *)ptr)->unk_10.x = (*(f32 *)(D_86B17A78 + 0x1C) - arg4) / 25.0f;
                        ((MinigameModelSlot *)ptr)->unk_10.z = (*(f32 *)(D_86B17A78 + 0x20) - arg6) / 25.0f;
                        break;
                }
                break;
            case 4:
                switch (arg0) {
                    case 0:
                        if (arg3 != 1) {
                            ((MinigameModelSlot *)ptr)->unk_10.x = *(f32 *)(D_86B17A78 + 0x24) / 25.0f;
                            ((MinigameModelSlot *)ptr)->unk_10.z = *(f32 *)(D_86B17A78 + 0x28) / 25.0f;
                        }
                        break;
                    case 1:
                        ((MinigameModelSlot *)ptr)->unk_10.x = (*(f32 *)(D_86B17A78 + 0x24) - arg4) / 25.0f;
                        ((MinigameModelSlot *)ptr)->unk_10.z = (*(f32 *)(D_86B17A78 + 0x28) - arg6) / 25.0f;
                        break;
                }
                break;
            case 8:
                switch (arg0) {
                    case 0:
                        if (arg3 != 1) {
                            ((MinigameModelSlot *)ptr)->unk_10.x = *(f32 *)(D_86B17A78 + 0x2C) / 25.0f;
                            ((MinigameModelSlot *)ptr)->unk_10.z = *(f32 *)(D_86B17A78 + 0x30) / 25.0f;
                        }
                        break;
                    case 1:
                        ((MinigameModelSlot *)ptr)->unk_10.x = (*(f32 *)(D_86B17A78 + 0x2C) - arg4) / 25.0f;
                        ((MinigameModelSlot *)ptr)->unk_10.z = (*(f32 *)(D_86B17A78 + 0x30) - arg6) / 25.0f;
                        break;
                }
                break;
            case 3:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x14) + *(f32 *)(D_86B17A78 + 0x1C)) * -3.0f) / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x18) + *(f32 *)(D_86B17A78 + 0x20)) * -3.0f) / 25.0f;
                break;
            case 5:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x14) + *(f32 *)(D_86B17A78 + 0x24)) * -3.0f) / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x18) + *(f32 *)(D_86B17A78 + 0x28)) * -3.0f) / 25.0f;
                break;
            case 9:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x14) + *(f32 *)(D_86B17A78 + 0x2C)) * -3.0f) / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x18) + *(f32 *)(D_86B17A78 + 0x30)) * -3.0f) / 25.0f;
                break;
            case 6:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x1C) + *(f32 *)(D_86B17A78 + 0x24)) * -3.0f) / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x20) + *(f32 *)(D_86B17A78 + 0x28)) * -3.0f) / 25.0f;
                break;
            case 10:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x1C) + *(f32 *)(D_86B17A78 + 0x2C)) * -3.0f) / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x20) + *(f32 *)(D_86B17A78 + 0x30)) * -3.0f) / 25.0f;
                break;
            case 12:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x24) + *(f32 *)(D_86B17A78 + 0x2C)) * -3.0f) / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x28) + *(f32 *)(D_86B17A78 + 0x30)) * -3.0f) / 25.0f;
                break;
            case 7:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x14) + *(f32 *)(D_86B17A78 + 0x1C)) + *(f32 *)(D_86B17A78 + 0x24)) * -3.0f / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x18) + *(f32 *)(D_86B17A78 + 0x20)) + *(f32 *)(D_86B17A78 + 0x28)) * -3.0f / 25.0f;
                break;
            case 11:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x14) + *(f32 *)(D_86B17A78 + 0x1C)) + *(f32 *)(D_86B17A78 + 0x2C)) * -3.0f / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x18) + *(f32 *)(D_86B17A78 + 0x20)) + *(f32 *)(D_86B17A78 + 0x30)) * -3.0f / 25.0f;
                break;
            case 13:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x14) + *(f32 *)(D_86B17A78 + 0x24)) + *(f32 *)(D_86B17A78 + 0x2C)) * -3.0f / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x18) + *(f32 *)(D_86B17A78 + 0x28)) + *(f32 *)(D_86B17A78 + 0x30)) * -3.0f / 25.0f;
                break;
            case 14:
                ((MinigameModelSlot *)ptr)->unk_10.x = ((*(f32 *)(D_86B17A78 + 0x1C) + *(f32 *)(D_86B17A78 + 0x24)) + *(f32 *)(D_86B17A78 + 0x2C)) * -3.0f / 25.0f;
                ((MinigameModelSlot *)ptr)->unk_10.z = ((*(f32 *)(D_86B17A78 + 0x20) + *(f32 *)(D_86B17A78 + 0x28)) + *(f32 *)(D_86B17A78 + 0x30)) * -3.0f / 25.0f;
                break;
            case 15:
                break;
        }
        ((MinigameModelSlot *)ptr)->model.unk_030.z = 0.35555556f;
        ((MinigameModelSlot *)ptr)->model.unk_030.y = 0.35555556f;
        ((MinigameModelSlot *)ptr)->model.unk_030.x = 0.35555556f;
        anim = (u8 *)&((MinigameModelSlot *)ptr)->model;
        ModelRenderer_ClearDisplayObject(anim);
        switch (arg0) {
            case 0:
                switch (arg1) {
                    case 0:
                        Model_InitDisplayObject(anim, 0, -1, D_86B0E194);
                        break;
                    case 1:
                        Model_InitDisplayObject(anim, 0, -1, D_86B0E198);
                        break;
                }
                ModelAnim_SetAnimation(anim, 1);
                ModelAnim_SetSpeed(anim, 0);
                break;
            case 1:
                ((MinigameModelSlot *)ptr)->model.unk_030.z = 0.24888889f;
                ((MinigameModelSlot *)ptr)->model.unk_030.y = 0.24888889f;
                ((MinigameModelSlot *)ptr)->model.unk_030.x = 0.24888889f;
                switch (arg1) {
                    case 0:
                        Model_InitDisplayObject(anim, 0, -1, D_86B0E18C);
                        break;
                    case 1:
                        Model_InitDisplayObject(anim, 0, -1, D_86B0E18C);
                        break;
                }
                ModelAnim_SetAnimation(anim, 1);
                ModelAnim_SetSpeed(anim, 0);
                break;
            case 2:
                ((MinigameModelSlot *)ptr)->model.unk_030.z = 0.5f;
                ((MinigameModelSlot *)ptr)->model.unk_030.y = 0.5f;
                ((MinigameModelSlot *)ptr)->model.unk_030.x = 0.5f;
                Model_InitDisplayObject(anim, 0, -1, D_86B0E188);
                ModelAnim_SetAnimation(anim, 2);
                ModelAnim_SetSpeed(anim, 0);
                break;
        }
    }
}

extern void *D_87F119DC;
extern void *D_87F119D8;
// PORT: func_87F026E8 is declared in port_types.h
extern void func_86B052BC(s32);
void func_86B05194(void) {
    s32 result;
    s32 value;
    s32 state_value;

    result = 0;
    value = ((MinigameModelSlot *)D_87F119DC)->dataIndex;
    switch (value) {
    case 0:
        state_value = ((MinigameModelSlot *)D_87F119DC)->frames;
        if (state_value == 0) {
            func_86B052BC(1);
            state_value = ((MinigameModelSlot *)D_87F119DC)->frames;
        }
        if (state_value == 2) {
            func_86B052BC(1);
            state_value = ((MinigameModelSlot *)D_87F119DC)->frames;
        }
        if (state_value == 4) {
            func_86B052BC(1);
            state_value = ((MinigameModelSlot *)D_87F119DC)->frames;
        }
        if (state_value == 6) {
            func_86B052BC(1);
            state_value = ((MinigameModelSlot *)D_87F119DC)->frames;
        }
        if (state_value == 8) {
            func_86B052BC(1);
            state_value = ((MinigameModelSlot *)D_87F119DC)->frames;
        }
        if (state_value >= 9) {
            result = 1;
        }
        break;
    case 1:
        if (((MinigameModelSlot *)D_87F119DC)->frames >= 8) {
            result = 1;
        }
        break;
    }
    if (result != 0) {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void ModelAnim_SetAnimation(void *, s32);
extern f32 D_80087E50[];
extern f32 D_80088E50[];
void func_86B052BC(s32 arg0) {
    u8 *object;
    u8 *base;
    f32 scale;
    f32 factor;
    s32 index;

    object = func_87F025B8(&D_86B12AD0, func_86B05194);
    if (object != NULL) {
        ((MinigameModelSlot *)object)->frames = 0;
        ((MinigameModelSlot *)object)->model.unk_024.x = 0.0f;
        ((MinigameModelSlot *)object)->model.unk_024.y = 0.0f;
        ((MinigameModelSlot *)object)->model.unk_024.z = 0.0f;
        base = (u8 *)&((MinigameModelSlot *)object)->model;
        ((MinigameModelSlot *)object)->dataIndex = arg0;
        scale = (f32)((f64)D_86B0D178 * 0.1111111111111111);
        ((MinigameModelSlot *)object)->model.unk_030.z = scale;
        ((MinigameModelSlot *)object)->model.unk_030.y = scale;
        ((MinigameModelSlot *)object)->model.unk_030.x = scale;
        ModelRenderer_ClearDisplayObject(base);
        switch (arg0) {
        case 0:
            Model_InitDisplayObject(base, 0, -1, D_86B0E19C);
            ModelAnim_SetAnimation(base, 0);
            break;
        case 1:
            index = ((guRandom() % 65535) & 0xFFFF) >> 4;
            factor = 45.0f * D_86B0D17C;
            ((MinigameModelSlot *)object)->model.unk_024.x = D_80088E50[index] * factor;
            ((MinigameModelSlot *)object)->model.unk_024.y = D_80087E50[index] * factor;
            ((MinigameModelSlot *)object)->model.unk_024.z = 0.0f;
            Model_InitDisplayObject(base, 0, -1, D_86B0E1A0);
            ModelAnim_SetAnimation(base, 0);
            break;
        }
    }
}

// PORT: func_87F026E8 is declared in port_types.h
extern void *D_87F119D8;
extern void *D_87F119DC;
void func_86B05428(void) {
    s32 var_v0;

    var_v0 = 0;
    (((MinigameModelSlot *)D_87F119DC)->model.materialAlpha) = (s8) (((MinigameModelSlot *)D_87F119DC)->dataIndex);
    if ((((MinigameModelSlot *)D_87F119DC)->frames) >= 0x18) {
        var_v0 = 1;
    }
    if (var_v0 != 0) {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void ModelAnim_SetAnimation(void *, s32);
void func_86B05484(f32 arg0, f32 arg1, f32 arg2, s32 arg3) {
    u8 *object;
    u8 *base;
    f32 scale;

    object = func_87F025B8(&D_86B13A68, func_86B05428);
    if (object != NULL) {
        ((MinigameModelSlot *)object)->frames = 0;
        scale = (f32)((f64)D_86B0D178 * 0.1111111111111111);
        ((MinigameModelSlot *)object)->model.unk_030.z = scale;
        ((MinigameModelSlot *)object)->model.unk_030.y = scale;
        ((MinigameModelSlot *)object)->model.unk_030.x = scale;
        base = (u8 *)&((MinigameModelSlot *)object)->model;
        ModelRenderer_ClearDisplayObject(base);
        ((MinigameModelSlot *)object)->model.unk_024.x = arg0;
        ((MinigameModelSlot *)object)->model.unk_024.y = arg1;
        ((MinigameModelSlot *)object)->model.unk_024.z = arg2;
        ((MinigameModelSlot *)object)->dataIndex = arg3;
        Model_InitDisplayObject(base, 0, -1, D_86B0E1A4);
        ModelAnim_SetAnimation(base, 0);
    }
}


// ORs into *arg0 the D_86B0D838 flag word of each of the four D_86B17AC0 thresholds that are at
// most 45.0f, and returns how many passed.
s32 func_86B05548(s32 *arg0) {
    s32 count = 0;
    s32 i;
    f32 value = 45.0f;

    *arg0 = 0;
    for (i = 0; i < 4; i++) {
        if (D_86B17AC0[i] <= value) {
            *arg0 |= D_86B0D838[i];
            count++;
        }
    }
    return count;
}

extern f32 __cosf(f32);
extern f32 __sinf(f32);
s32 func_86B05610(f32 arg0) {
    s32 i;
    f32 x;
    f32 y;
    f32 dx;
    f32 dy;
    f32 cx;
    f32 sy;
    x = __cosf(arg0) * 180.0f;
    y = __sinf(arg0) * 180.0f;
    for (i = 0; i < 4; i++) {
        if (((s32 *)(D_86B17A78 + 0x34))[i] == 0x10 || ((s32 *)(D_86B17A78 + 0x34))[i] == 0x11 || ((s32 *)(D_86B17A78 + 0x34))[i] == 0x12 || ((s32 *)(D_86B17A78 + 0x34))[i] == 0) {
            cx = __cosf(((f32 *)(D_86B17A78 + 0x58))[i]) * 180.0f;
            sy = __sinf(((f32 *)(D_86B17A78 + 0x58))[i]) * 180.0f;
            dx = x - cx;
            dy = y - sy;
            if ((dx * dx) + (dy * dy) < 900.0) {
                return 1;
            }
        }
    }
    return 0;
}

f32 func_86B05738(f32 arg0) { f32 angle = arg0;
    f32 limit = TWO_PI_F;
    f64 step = 0.016;
    do {
        if (!func_86B05610(angle)) break;
        angle = (f32)((f64)angle + step);
        if (limit < angle) angle -= limit;
    } while (1);
    return angle;
}

extern int guRandom(void);
extern f32 D_80087E50[];
extern f32 D_80088E50[];
extern f32 __sinf(f32);
extern f32 __cosf(f32);
extern void Audio_PlaySoundForPlayer(u16 resource_id, u8 mode, void *resource); // PORT: as defined in src/27590.c (was variadic)
extern s32 ModelAnim_GetFrame(s32 *);
extern MinigameModelSlot *func_87F03F38(struct MinigameFxPool *arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, s32 arg6);

// Per-player views of the state block at D_86B17A78: p0 = base + i * 4 (s32/f32 arrays),
// p2 = base + i * 8 (f32 pairs), p3 = base + i * 2 (s16 / u8 pairs).
#define W(o) (((s32 *)(D_86B17A78 + (o)))[i])
#define F(o) (((f32 *)(D_86B17A78 + (o)))[i])
#define G(o) (*(f32 *)(D_86B17A78 + (o)))
#define GW(o) (*(s32 *)(D_86B17A78 + (o)))
#define P(o) (((f32 (*)[2])(D_86B17A78 + (o)))[i][0])
#define H(o) (((s16 *)(D_86B17A78 + (o)))[i])
#define BY(o) (((u8 (*)[2])(D_86B17A78 + (o)))[i][0])
#define RND(a) ((a) >= 0 ? (s32)((a) + 0.5f) : (s32)((a) - 0.5f))
#define SMOOTH(a) ((f32)(((f64)D_80087E50[(u16)RND(a) >> 4] + 1.0 - (f64)D_80088E50[(u16)RND(a) >> 4]) * 0.5))
#define TWO_PI 6.2831855f
#define UPD_BYTES(arg) \
    BY(0x49C) = (s32)(P(0x14) * 64.0f / 200.0f); \
    BY(0x49D) = (s32)(P(0x18) * 64.0f / 200.0f); \
    func_86B07D94(i, (arg))
#define SET_VEL_NEG(var, a, b) var = (func_86B07D58(-(a), -(b)) - 0x3FFF) % mod

void func_86B057B0(void) {
    s32 i;
    s32 mod;
    f32 tmp;
    s32 c; // FAKE: unused, reserves a stack slot
    s32 d;
    s32 sp178;
    s32 sp174;
    s32 pressed;
    s32 sp16C;
    f32 fs1;
    f32 fs0;

    guRandom();
    sp178 = 0;
    sp174 = 0;
    if (D_86B0E0A0 != 0) {
        sp16C = guRandom() % 3;
    } else {
        sp16C = guRandom() % 4;
    }
    for (i = 0, mod = 0xFFFF; i < 4; i++) {
        P(0x98) = P(0x14);
        P(0x9C) = P(0x18);
        func_86B0BB24(i);
        BY(0x49C) = (s32)(P(0x14) * 64.0f / 200.0f);
        BY(0x49D) = (s32)(P(0x18) * 64.0f / 200.0f);
        if (GW(0x354) == 0 && GW(0x284) < GW(0x288) + 100 && D_86B181C0->state == 6 && W(0x34) == 2 && F(0x48) == 130.0f) {
            if ((f64)func_86B080D4(F(0xFC), G(0xF8)) <= 0.032) {
                pressed = D_800CE060[i].buttonsPressed;
                if (pressed & 0x8000) {
                    W(0x374) = GW(0x284);
                    W(0x34) = 6;
                    sp178 = 1;
                    d = W(0x374) - GW(0x288);
                    if (d - 5 >= 0) {
                        if (D_86B0E0A0 != 0) {
                            W(0x3A4) = d * 3 + sp16C - 15;
                        } else {
                            W(0x3A4) = d * 4 + sp16C - 20;
                        }
                    }
                    Audio_PlaySoundForPlayer(0xAF02, i, &D_86B17A78[i * 2 + 0x49C]);
                } else if (pressed & 0x4000) {
                    W(0x384) = GW(0x284);
                    W(0x34) = 12;
                    sp178 = 1;
                    Audio_PlaySoundForPlayer(0xAF02, i, &D_86B17A78[i * 2 + 0x49C]);
                }
            }
        }
        switch (W(0x34)) {
        case 0:
            {
                if (*(s32 *)D_86B17A78 < 4) {
                    fs0 = 0.016f;
                } else {
                    fs0 = 0.019111111f;
                }
                if (func_86B08120(G(0xF8) + D_86B0D1FC[i], F(0x58)) <= fs0) {
                    W(0x34) = 2;
                    if ((F(0x58) = F(0xFC) + D_86B0D1FC[i]) < 0.0f) {
                        F(0x58) = F(0x58) + TWO_PI;
                    }
                    fs1 = F(0x48) * __cosf(F(0x58));
                    P(0x14) = fs1;
                    fs0 = F(0x48) * __sinf(F(0x58));
                    P(0x18) = fs0;
                    H(0xE8) = func_86B07D58(-fs1, -fs0);
                    F(0x10C) = F(0x48);
                    F(0x11C) = 130.0f;
                    W(0x12C) = (s32)(50.0f / D_86B0D1F4);
                    W(0x13C) = 0;
                    if ((F(0x14C) = F(0xFC) + D_86B0D1FC[i]) > 6.28318548202514648) {
                        F(0x14C) = F(0x14C) - TWO_PI;
                    }
                    F(0x15C) = (f32)(((f64)G(0xF8) - 0.016 * (f64)W(0x12C)) + (f64)D_86B0D1FC[i]);
                    if (F(0x15C) > TWO_PI) {
                        F(0x15C) = F(0x15C) - TWO_PI;
                    }
                    if (F(0x15C) < 0) {
                        F(0x15C) = F(0x15C) + TWO_PI;
                    }
                    F(0x16C) = F(0x48);
                }
                UPD_BYTES(0);
            }
            break;
        case 1:
        case 2:
        case 3:
            W(0x364) = 0;
            if (F(0x48) > 130.0f) {
                F(0x48) = F(0x48) - D_86B0D1F4;
                if (F(0x48) < 130.0f) {
                    F(0x48) = 130.0f;
                }
            } else if (F(0x48) < 130.0f) {
                F(0x48) = F(0x48) + D_86B0D1F4;
                if (F(0x48) > 130.0f) {
                    F(0x48) = 130.0f;
                }
            }
            if ((f64)func_86B080D4(F(0xFC), G(0xF8)) > 0.032) {
                F(0xFC) = (f32)((f64)F(0xFC) - 0.032);
                if (F(0xFC) < 0.0f) {
                    F(0xFC) = (f32)((f64)F(0xFC) + 6.28318548202514648);
                }
                F(0x58) = F(0xFC) + D_86B0D1FC[i];
            } else {
                F(0xFC) = G(0xF8);
                F(0x58) = F(0xFC) + D_86B0D1FC[i];
            }
            if (F(0x58) < 0.0f) {
                F(0x58) = F(0x58) + TWO_PI;
            }
            fs1 = F(0x48) * __cosf(F(0x58));
            P(0x14) = fs1;
            fs0 = F(0x48) * __sinf(F(0x58));
            P(0x18) = fs0;
            SET_VEL_NEG(H(0xF0), fs1, fs0);
            if (W(0xB8) == 0xE) {
                H(0xE8) = (func_86B07D58(-fs1, -fs0) - 0x3FFF) % mod;
            }
            if (F(0x48) != 130.0f) {
                if (130.0f <= F(0x48) + D_86B0D1F8 * D_86B0D1F4) {
                    H(0xF0) = func_86B07D58(fs1 - P(0x98), fs0 - P(0x9C));
                } else {
                    fs1 = F(0x11C) * __cosf(F(0x15C));
                    tmp = F(0x11C) * __sinf(F(0x15C));
                    H(0xF0) = (func_86B07D58(-fs1, -tmp) - 0x3FFF) % mod;
                }
            }
            UPD_BYTES(0);
            break;
        case 4:
            {
                s32 n = W(0x12C);
                f32 p0e1;
                f32 p0e2;
                f32 r0b;
                f32 r0c;
                f32 p1e1;
                f32 p1e2;
                f32 y; // FAKE: unused, reserves a stack slot
                f32 r1b;
                f32 r1a;
                f32 cx;
                f32 sy;
                f32 spd;
                s32 k = W(0x13C);
                W(0x13C)++;
                p0e1 = (f32)k / (f32)(n - 1);
                p0e2 = (f32)k / (f32)(n - 1);
                r0b = (f32)(1.0 - (f64)p0e2);
                r0c = (f32)(1.0 - (f64)p0e1);
                p1e1 = (f32)(k + 1) / (f32)(n - 1);
                p1e2 = (f32)(k + 1) / (f32)(n - 1);
                r1a = (f32)(1.0 - (f64)p1e1);
                r1b = (f32)(1.0 - (f64)p1e2);
                spd = F(0x11C) * p1e2 + F(0x10C) * r1b;
                if (F(0x15C) < F(0x14C)) {
                    fs0 = F(0x15C) * p1e1 + F(0x14C) * r1a;
                } else {
                    fs0 = F(0x15C) * p1e1 + (F(0x14C) + TWO_PI) * r1a;
                    if (fs0 > TWO_PI) {
                        fs0 = fs0 - TWO_PI;
                    }
                }
                if (fs0 < 0.0f) {
                    fs0 = fs0 + TWO_PI;
                }
                if ((f64)fs0 > 6.28318548202514648) {
                    fs0 = fs0 - TWO_PI;
                }
                cx = __cosf(fs0) * spd;
                sy = __sinf(fs0) * spd;
                F(0x16C) = F(0x48);
                F(0x48) = F(0x11C) * p0e2 + F(0x10C) * r0b;
                if (k == n - 1) {
                    F(0x48) = 130.0f;
                    F(0xFC) = F(0x15C) - D_86B0D1FC[i];
                    W(0x34) = 2;
                }
                if (F(0x15C) < F(0x14C)) {
                    F(0x58) = F(0x15C) * p0e1 + F(0x14C) * r0c;
                } else {
                    F(0x58) = F(0x15C) * p0e1 + (F(0x14C) + TWO_PI) * r0c;
                    if (F(0x58) > TWO_PI) {
                        F(0x58) = F(0x58) - TWO_PI;
                    }
                }
                if (F(0x58) < 0.0f) {
                    F(0x58) = F(0x58) + TWO_PI;
                }
                if ((f64)F(0x58) > 6.28318548202514648) {
                    F(0x58) = F(0x58) - TWO_PI;
                }
                fs1 = F(0x48) * __cosf(F(0x58));
                P(0x14) = fs1;
                fs0 = F(0x48) * __sinf(F(0x58));
                P(0x18) = fs0;
                if (F(0x48) != 130.0f) {
                    H(0xF0) = func_86B07D58(cx - fs1, sy - fs0);
                } else {
                    SET_VEL_NEG(H(0xF0), fs1, fs0);
                }
                UPD_BYTES(0);
            }
            break;
        case 5:
        case 6:
        case 10:
        case 11:
        case 12:
            switch (W(0x34)) {
            case 5:
            case 6:
                if (F(0x48) > 45.0f) {
                    sp174 = 1;
                }
                F(0x48) = F(0x48) - 28.0f;
                if (F(0x48) < 75.0f) {
                    F(0x48) = 75.0f;
                    if (GW(0x33C) != 0) {
                        W(0x34) = 10;
                    } else {
                        W(0x34) = 14;
                        F(0xD8) = (130.0f - F(0x48)) / 14.0f;
                        Audio_PlaySoundForPlayer(0xAF04, i, &D_86B17A78[i * 2 + 0x49C]);
                    }
                }
                break;
            case 10:
                if (F(0x48) > 45.0f) {
                    sp174 = 1;
                }
                F(0x48) = F(0x48) - 14.0f;
                if (F(0x48) < 45.0f) {
                    F(0x48) = 45.0f;
                }
                break;
            case 11:
                if (F(0x48) > 22.0f) {
                    sp174 = 1;
                }
                F(0x48) = F(0x48) - 14.0f;
                if (F(0x48) < 0.0f) {
                    F(0x48) = 0.01f;
                }
                break;
            case 12:
                if (F(0x48) > 45.0f) {
                    sp174 = 1;
                }
                F(0x48) = F(0x48) - 28.0f;
                if (F(0x48) < 100.0f) {
                    W(0x34) = 7;
                    F(0x48) = 100.0f;
                }
                break;
            }
            fs1 = F(0x48) * __cosf(F(0x58));
            P(0x14) = fs1;
            fs0 = F(0x48) * __sinf(F(0x58));
            P(0x18) = fs0;
            H(0xF0) = func_86B07D58(-fs1, -fs0);
            UPD_BYTES(2);
            if (sp174 != 0 && sp178 != 0) {
                if (W(0x364) == 0) {
                    MinigameModelSlot *fx = func_87F03F38(&D_86B178E8, 0, fs1, 10.0f, fs0 + 20.0f, 2.25f, 15);
                    if (fx != NULL) {
                        MinigameFx *q = fx->data; // PORT: was *(u8 **)(fx + 0x20), the N64 slot's record word
                        q->environment.a = 0x7F;
                        q->environment.r = 0xFF;
                        q->environment.g = 0xFF;
                        q->environment.b = 0xFF;
                        q->frameStep = 0x20;
                    }
                    W(0x394) = 0x50;
                    *(f32 *)(D_86B17A78 + i * 12 + 0x438) = P(0x14);
                    *(f32 *)(D_86B17A78 + i * 12 + 0x43C) = 55.0f;
                    *(f32 *)(D_86B17A78 + i * 12 + 0x440) = P(0x18);
                    func_87C039D4(&D_86B17E2C, D_86B17A78 + i * 12 + 0x438, (f32 *)(D_86B17A78 + i * 12 + 0x468));
                }
            }
            W(0x364) = (W(0x364) + 1) % 3;
            break;
        case 7:
            {
                W(0x34) = 8;
                if ((F(0x58) = F(0xFC) + D_86B0D1FC[i]) < 0.0f) {
                    F(0x58) = F(0x58) + TWO_PI;
                }
                fs1 = F(0x48) * __cosf(F(0x58));
                P(0x14) = fs1;
                tmp = F(0x48) * __sinf(F(0x58));
                P(0x18) = tmp;
                BY(0x49C) = (s32)(P(0x14) * 64.0f / 200.0f);
                BY(0x49D) = (s32)(P(0x18) * 64.0f / 200.0f);
                fs0 = __cosf((f32)((f64)(G(0xF8) + D_86B0D1FC[i]) - 0.064));
                H(0xF0) = func_86B07D58(fs0 * 130.0f - fs1, __sinf((f32)((f64)(G(0xF8) + D_86B0D1FC[i]) - 0.064)) * 130.0f - tmp);
                func_86B07D94(i, 1);
                if (H(0xF0) == H(0xE8)) {
                    W(0x34) = 8;
                }
                F(0x11C) = 130.0f;
                W(0x13C) = 0;
                F(0x10C) = F(0x48);
                W(0x12C) = (s32)((130.0f - F(0x48)) / 3.75f);
                F(0x14C) = F(0xFC) + D_86B0D1FC[i];
                if ((f64)F(0x14C) > 6.28318548202514648) {
                    F(0x14C) = F(0x14C) - TWO_PI;
                }
                F(0x15C) = (f32)(((f64)G(0xF8) - 0.016 * (f64)W(0x12C)) + (f64)D_86B0D1FC[i]);
                if (F(0x15C) > TWO_PI) {
                    F(0x15C) = F(0x15C) - TWO_PI;
                }
                if (F(0x15C) < 0.0f) {
                    F(0x15C) = F(0x15C) + TWO_PI;
                }
                F(0x16C) = F(0x48);
            }
            break;
        case 8:
            {
                s32 n = W(0x12C);
                f32 p0e1;
                f32 p0e2;
                f32 r0b;
                f32 r0c;
                f32 p1e1;
                f32 p1e2;
                f32 y; // FAKE: unused, reserves a stack slot
                f32 r1b;
                f32 r1a;
                f32 cx;
                f32 sy;
                f32 spd;
                s32 k = W(0x13C);
                W(0x13C)++;
                p0e1 = SMOOTH((f32)k * 90.0f / (f32)(n - 1) * 182.0416718f);
                p0e2 = SMOOTH((f32)k * 90.0f / (f32)(n - 1) * 182.0416718f);
                r0b = (f32)(1.0 - (f64)p0e2);
                r0c = (f32)(1.0 - (f64)p0e1);
                p1e1 = SMOOTH((f32)(k + 1) * 90.0f / (f32)(n - 1) * 182.0416718f);
                p1e2 = SMOOTH((f32)(k + 1) * 90.0f / (f32)(n - 1) * 182.0416718f);
                r1a = (f32)(1.0 - (f64)p1e1);
                r1b = (f32)(1.0 - (f64)p1e2);
                spd = F(0x11C) * p1e2 + F(0x10C) * r1b;
                if (F(0x15C) < F(0x14C)) {
                    fs0 = F(0x15C) * p1e1 + F(0x14C) * r1a;
                } else {
                    fs0 = F(0x15C) * p1e1 + (F(0x14C) + TWO_PI) * r1a;
                    if (fs0 > TWO_PI) {
                        fs0 = fs0 - TWO_PI;
                    }
                }
                if (fs0 < 0.0f) {
                    fs0 = fs0 + TWO_PI;
                }
                if ((f64)fs0 > 6.28318548202514648) {
                    fs0 = fs0 - TWO_PI;
                }
                cx = __cosf(fs0) * spd;
                sy = __sinf(fs0) * spd;
                F(0x16C) = F(0x48);
                F(0x48) = F(0x11C) * p0e2 + F(0x10C) * r0b;
                if (k == n - 1) {
                    F(0x48) = 130.0f;
                    F(0xFC) = F(0x15C) - D_86B0D1FC[i];
                    W(0x34) = 2;
                }
                if (F(0x15C) < F(0x14C)) {
                    F(0x58) = F(0x15C) * p0e1 + F(0x14C) * r0c;
                } else {
                    F(0x58) = F(0x15C) * p0e1 + (F(0x14C) + TWO_PI) * r0c;
                    if (F(0x58) > TWO_PI) {
                        F(0x58) = F(0x58) - TWO_PI;
                    }
                }
                if (F(0x58) < 0.0f) {
                    F(0x58) = F(0x58) + TWO_PI;
                }
                if ((f64)F(0x58) > 6.28318548202514648) {
                    F(0x58) = F(0x58) - TWO_PI;
                }
                fs1 = F(0x48) * __cosf(F(0x58));
                P(0x14) = fs1;
                fs0 = F(0x48) * __sinf(F(0x58));
                P(0x18) = fs0;
                if (F(0x48) != 130.0f) {
                    H(0xF0) = func_86B07D58(cx - fs1, sy - fs0);
                } else {
                    SET_VEL_NEG(H(0xF0), fs1, fs0);
                }
                UPD_BYTES(1);
            }
            break;
        case 9:
            F(0x48) = F(0x48) + 7.0f;
            if (F(0x48) > 130.0f) {
                F(0x48) = 130.0f;
                W(0x34) = 2;
            }
            if ((f64)func_86B080D4(F(0xFC), G(0xF8)) > 0.032) {
                F(0xFC) = (f32)((f64)F(0xFC) - 0.032);
                if (F(0xFC) < 0.0f) {
                    F(0xFC) = (f32)((f64)F(0xFC) + 6.28318548202514648);
                }
                F(0x58) = F(0xFC) + D_86B0D1FC[i];
            } else {
                F(0xFC) = G(0xF8);
                F(0x58) = F(0xFC) + D_86B0D1FC[i];
            }
            if (F(0x58) < 0.0f) {
                F(0x58) = F(0x58) + TWO_PI;
            }
            fs1 = F(0x48) * __cosf(F(0x58));
            P(0x14) = fs1;
            fs0 = F(0x48) * __sinf(F(0x58));
            P(0x18) = fs0;
            SET_VEL_NEG(H(0xF0), fs1, fs0);
            UPD_BYTES(2);
            break;
        case 14:
            if (W(0xB8) == 0xE) {
                u8 *anim = (u8 *)&D_86B16DA0[i];
                if (ModelAnim_GetFrame((s32 *)anim) >= 3) {
                    if (ModelAnim_GetFrame((s32 *)anim) < 0x11) {
                        F(0x48) += F(0xD8);
                    }
                }
            }
            if (W(0xB8) == 0xE) {
                if (ModelAnim_GetFrame((s32 *)&D_86B16DA0[i]) == 0x10) {
                    F(0x48) = 130.0f;
                }
            }
            fs1 = F(0x48) * __cosf(F(0x58));
            P(0x14) = fs1;
            fs0 = F(0x48) * __sinf(F(0x58));
            P(0x18) = fs0;
            H(0xF0) = func_86B07D58(-fs1, -fs0);
            UPD_BYTES(2);
            break;
        case 16:
            F(0x48) = F(0x48) + 8.4375f;
            if (F(0x48) > 180.0f) {
                F(0x48) = 180.0f;
            }
            fs1 = F(0x48) * __cosf(F(0x58));
            P(0x14) = fs1;
            fs0 = F(0x48) * __sinf(F(0x58));
            P(0x18) = fs0;
            H(0xF0) = func_86B07D58(-fs1, -fs0);
            UPD_BYTES(2);
            break;
        case 13:
        case 15:
        case 17:
        case 18:
        case 19:
        case 20:
            UPD_BYTES(0);
            break;
        case 21:
            W(0x34) = 0x16;
            F(0x58) = F(0xFC) + D_86B0D1FC[i];
            if (F(0x58) < 0.0f) {
                F(0x58) = F(0x58) + TWO_PI;
            }
            fs1 = F(0x48) * __cosf(F(0x58));
            P(0x14) = fs1;
            fs0 = F(0x48) * __sinf(F(0x58));
            P(0x18) = fs0;
            SET_VEL_NEG(H(0xE8), fs1, fs0);
            F(0x11C) = 87.5f;
            F(0x10C) = F(0x48);
            if (87.5f < F(0x48)) {
                W(0x12C) = (s32)((F(0x48) - 87.5f) / D_86B0D1F4);
            } else {
                W(0x12C) = (s32)((87.5f - F(0x48)) / D_86B0D1F4);
            }
            W(0x13C) = 0;
            F(0x14C) = F(0xFC) + D_86B0D1FC[i];
            if ((f64)F(0x14C) > 6.28318548202514648) {
                F(0x14C) = F(0x14C) - TWO_PI;
            }
            F(0x15C) = (f32)(((f64)G(0xF8) - 0.024 * (f64)W(0x12C)) + (f64)D_86B0D1FC[i]);
            if (F(0x15C) > TWO_PI) {
                F(0x15C) = F(0x15C) - TWO_PI;
            }
            if (F(0x15C) < 0.0f) {
                F(0x15C) = F(0x15C) + TWO_PI;
            }
            F(0x16C) = F(0x48);
            UPD_BYTES(0);
            break;
        case 22:
            {
                s32 n = W(0x12C);
                f32 p0e1;
                f32 p0e2;
                f32 r0b;
                f32 r0c;
                f32 p1e1;
                f32 p1e2;
                f32 y; // FAKE: unused, reserves a stack slot
                f32 r1b;
                f32 r1a;
                f32 cx;
                f32 sy;
                f32 spd;
                f32 ang;
                s32 k = W(0x13C);
                W(0x13C)++;
                p0e1 = SMOOTH((f32)k * 90.0f / (f32)(n - 1) * 182.0416718f);
                p0e2 = SMOOTH((f32)k * 90.0f / (f32)(n - 1) * 182.0416718f);
                r0b = (f32)(1.0 - (f64)p0e2);
                r0c = (f32)(1.0 - (f64)p0e1);
                p1e1 = SMOOTH((f32)(k + 1) * 90.0f / (f32)(n - 1) * 182.0416718f);
                p1e2 = SMOOTH((f32)(k + 1) * 90.0f / (f32)(n - 1) * 182.0416718f);
                r1a = (f32)(1.0 - (f64)p1e1);
                r1b = (f32)(1.0 - (f64)p1e2);
                spd = F(0x11C) * p1e2 + F(0x10C) * r1b;
                if (F(0x15C) < F(0x14C)) {
                    ang = F(0x15C) * p1e1 + F(0x14C) * r1a;
                } else {
                    ang = F(0x15C) * p1e1 + (F(0x14C) + TWO_PI) * r1a;
                    if (ang > TWO_PI) {
                        ang = ang - TWO_PI;
                    }
                }
                if (ang < 0.0f) {
                    ang = ang + TWO_PI;
                }
                if ((f64)ang > 6.28318548202514648) {
                    ang = ang - TWO_PI;
                }
                cx = __cosf(ang) * spd;
                sy = __sinf(ang) * spd;
                F(0x16C) = F(0x48);
                F(0x48) = F(0x11C) * p0e2 + F(0x10C) * r0b;
                if (k == n - 1) {
                    F(0x48) = 87.5f;
                    F(0xFC) = F(0x15C) - D_86B0D1FC[i];
                    W(0x34) = 0x17;
                }
                if (F(0x15C) < F(0x14C)) {
                    F(0x58) = F(0x15C) * p0e1 + F(0x14C) * r0c;
                } else {
                    F(0x58) = F(0x15C) * p0e1 + (F(0x14C) + TWO_PI) * r0c;
                    if (F(0x58) > TWO_PI) {
                        F(0x58) = F(0x58) - TWO_PI;
                    }
                }
                if (F(0x58) < 0.0f) {
                    F(0x58) = F(0x58) + TWO_PI;
                }
                if ((f64)F(0x58) > 6.28318548202514648) {
                    F(0x58) = F(0x58) - TWO_PI;
                }
                fs1 = F(0x48) * __cosf(F(0x58));
                P(0x14) = fs1;
                fs0 = F(0x48) * __sinf(F(0x58));
                P(0x18) = fs0;
                if (F(0x48) != 87.5f) {
                    H(0xF0) = func_86B07D58(cx - fs1, sy - fs0);
                } else {
                    SET_VEL_NEG(H(0xF0), fs1, fs0);
                }
                UPD_BYTES(0);
            }
            break;
        case 23:
            F(0xFC) = G(0xF8);
            F(0x58) = F(0xFC) + D_86B0D1FC[i];
            if (F(0x58) < 0.0f) {
                F(0x58) = F(0x58) + TWO_PI;
            }
            fs1 = F(0x48) * __cosf(F(0x58));
            P(0x14) = fs1;
            fs0 = F(0x48) * __sinf(F(0x58));
            P(0x18) = fs0;
            SET_VEL_NEG(H(0xF0), fs1, fs0);
            UPD_BYTES(0);
            break;
        default:
            break;
        }
        W(0xB8) = W(0x34);
    }
}


s16 func_86B07D58(f32 arg0, f32 arg1) {
    return (s16) ((s32) (MathUtil_Atan2s(arg0, -arg1) + 0x3FFF) % 65535);
}

/* mkdraft:func_86B07D94 begin */

// Writes func_86B07FB0's result back over the s16 at 0xE8 of the arg0-th entry of
// D_86B17A78. The step argument comes from the s32 state at 0x34 (indexed by arg0 * 4,
// unlike the s16 fields, which are indexed by arg0 * 2); states 2 and 9 instead take a
// quarter of the largest threshold that still exceeds func_86B08088's distance between
// the 0xF0 and 0xE8 fields.


void func_86B07D94(s32 arg0, s32 arg1) {
    s16 field_e8;
    s16 field_f0;
    s16 step;

    field_e8 = ((s16 *)(D_86B17A78 + arg0 * 2))[0xE8 / 2];
    field_f0 = ((s16 *)(D_86B17A78 + arg0 * 2))[0xF0 / 2];
    step = 0x1999;
    switch (*(u32 *)(D_86B17A78 + arg0 * 4 + 0x34)) {
    case 6:
        ((s16 *)(D_86B17A78 + arg0 * 2))[0xE8 / 2] = func_86B07FB0(field_f0, field_e8, 0x1999, arg1);
        return;
    case 12:
        ((s16 *)(D_86B17A78 + arg0 * 2))[0xE8 / 2] = func_86B07FB0(field_f0, field_e8, 0x3332, arg1);
        return;
    case 0:
    case 1:
    case 3:
    case 5:
    case 8:
    case 10:
    case 13:
    case 15:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
        ((s16 *)(D_86B17A78 + arg0 * 2))[0xE8 / 2] = func_86B07FB0(field_f0, field_e8, 0xCCC, arg1);
        return;
    case 7:
        ((s16 *)(D_86B17A78 + arg0 * 2))[0xE8 / 2] = func_86B07FB0(field_f0, field_e8, 0x666, arg1);
        return;
    case 2:
    case 9:
        if (func_86B08088(field_f0, field_e8) < 0x1999) {
            step = 0xCCC;
        }
        if (func_86B08088(field_f0, field_e8) < 0xCCC) {
            step = 0x666;
        }
        if (func_86B08088(field_f0, field_e8) < 0x666) {
            step = 0x333;
        }
        if (func_86B08088(field_f0, field_e8) < 0x333) {
            step = 0x199;
        }
        ((s16 *)(D_86B17A78 + arg0 * 2))[0xE8 / 2] = func_86B07FB0(field_f0, field_e8, (s16)(step / 4), arg1);
        return;
    default:
        ((s16 *)(D_86B17A78 + arg0 * 2))[0xE8 / 2] = func_86B07FB0(field_f0, field_e8, 0xCCC, arg1);
        return;
    }
}
/* mkdraft:func_86B07D94 end */

s16 func_86B07FB0(s16 arg0, s16 arg1, s16 arg2, s32 arg3) {
    s16 up;
    s16 upValue;
    s32 downValue;

    if (arg2 < func_86B08088(arg0, arg1)) {
        up = arg1 + arg2;
        upValue = func_86B08088(arg0, up);
        downValue = func_86B08088(arg0, (s16)(arg1 - arg2));
        if (arg3 == 1) {
            return (s16)(arg1 - arg2);
        }
        if (arg3 == 2) {
            return up;
        }
        if (upValue < downValue) {
            return up;
        }
        return (s16)(arg1 - arg2);
    }
    return arg0;
}

s32 func_86B08088(s16 arg0, s16 arg1) {
    s32 diff;
    if (arg0 >= arg1) {
        diff = arg0 - arg1;
    } else {
        diff = arg1 - arg0;
    }
    if (diff >= 0x8000) {
        diff = 0xFFFF - diff;
    }
    return (s16)diff;
}

f32 func_86B080D4(f32 arg0, f32 arg1) {
    f32 var_fv1;

    if (arg1 <= arg0) {
        var_fv1 = arg0 - arg1;
    } else {
        var_fv1 = arg1 - arg0;
    }
    if (M_PI_F < var_fv1) {
        var_fv1 = (f32) ((f64)TWO_PI_F - (f64) var_fv1);
    }
    return var_fv1;
}

f32 func_86B08120(f32 arg0, f32 arg1) {
    f32 wrap;
    f32 delta;
    f32 result = arg0 - arg1;
    if (arg0 < 0.0f) { wrap = TWO_PI_F; arg0 += wrap; }
    wrap = TWO_PI_F;
    if (wrap < arg0) arg0 -= wrap;
    if (arg1 < 0.0f) arg1 += wrap;
    if (wrap < arg1) arg1 -= wrap;
    delta = arg0 - arg1;
    result = delta;
    if (arg0 < arg1) result = delta + wrap;
    if (wrap < result) result -= wrap;
    return result;
}

// PORT: func_87F0277C is declared in port_types.h
void func_86B081B4(void) {
    func_87F0277C(&D_86B0E9A0);
    func_87F0277C(&D_86B0EE60);
    func_87F0277C(&D_86B12AD0);
    func_87F0277C(&D_86B13A68);
    func_87F0277C(&D_86B0E1A8);
    func_87F0277C(&D_86B0E7F8);
}


/* mkdraft:func_86B08214 begin */
// PORT: D_80094E78 is declared in a header
// PORT: D_80094F50 is declared in a header
extern s32 Texture_LoadBlock(u8 *arg0);
extern u16 D_80094904;
extern Gfx *D_800D0510;


void func_86B08214(void)
{
  Gfx *temp_v0_5;
  f32 glyph_w0;
  f32 glyph_w1;
  f32 glyph_w2;
  f32 glyph_w3;
  f32 glyph_h0;
  f32 glyph_h1;
  f32 glyph_h2;
  f32 glyph_h3;
  f32 round_w;
  f32 round_h;
  s16 temp_s2;
  s32 temp_s3;
  s32 temp_s4;
  s32 temp_v0;
  u8 *new_var;
  s32 var_s7;
  void *temp_t1;
  void *temp_v0_10;
  void *temp_v0_8;
  void *temp_v1;
 for (var_s7 = 0; var_s7 != 4; var_s7++) { new_var = (u8 *) (D_86B17A78 + (var_s7 * 4)); if ((((*((s32 *) (new_var + 0x374))) - D_86B17D00) - 5) >= 0) { temp_v0 = *((s32 *) (new_var + 0x394)); if (temp_v0 != 0) { temp_t1 = (var_s7 * 0xC) + D_86B17A78; temp_v1 = D_86B0DA94 + (var_s7 * 0x18); if (D_86B18210 != D_80094904) { *((s32 *) (((u8 *) (D_86B17A78 + (var_s7 * 4))) + 0x394)) = (s32) (temp_v0 - 1); } temp_s4 = (s32) ((*((f32 *) (((u8 *) temp_t1) + 0x468))) - 36.0f);
          temp_s3 = (s32) (*((f32 *) (((u8 *) temp_t1) + 0x46C))); gSPDisplayList(D_800D0510++, D_80094E78); /* PORT: was a hand-built G_DL storing a (unsigned int) host pointer */ ; gDPSetPrimColor(D_800D0510++, 0, 0, *((s32 *) (((u8 *) temp_v1) + 0)), *((s32 *) (((u8 *) temp_v1) + 4)), *((s32 *) (((u8 *) temp_v1) + 8)), 0xFF); gDPSetEnvColor(D_800D0510++, *((s32 *) (((u8 *) temp_v1) + 0xC)), *((s32 *) (((u8 *) temp_v1) + 0x10)), *((s32 *) (((u8 *) temp_v1) + 0x14)), 0xFF); { Gfx *_g = D_800D0510++; _g->words.w0 = 0xFC30B261; _g->words.w1 = 0x5566FF7F; } Texture_LoadBlock(D_86B1817C); glyph_w0 = (f32) ((u32) (*((u16 *) (((u8 *) D_86B1817C) + 0)))); if (glyph_w0 > 0.0f) { round_w = 0.5f; } else { round_w = -0.5f; } glyph_h1 = (f32) ((u32) (*((u16 *) (((u8 *) D_86B1817C) + 2)))); if (glyph_h1 > 0.0f) { round_h = 0.5f; } else { round_h = -0.5f; } GfxRect_DrawTextured((s16) temp_s4, (s16) temp_s3, (s16) ((s32) (round_w + glyph_w0)), (s16) ((s32) (round_h + glyph_h1)), 0, 0, 0x400, 0x400, 0); { Gfx *_g = D_800D0510++; _g->words.w0 = 0xFB000000; _g->words.w1 = -1U; } { Gfx *_g = D_800D0510++; _g->words.w0 = 0xFC61FEC3; _g->words.w1 = -0xC07U; } Texture_LoadBlock(D_86B18180[((s32) (*((s32 *) (new_var + 0x3A4)))) / 100]); temp_v0_8 = D_86B18180[((s32) (*((s32 *) (((u8 *) (D_86B17A78 + (var_s7 * 4))) + 0x3A4)))) / 100]; temp_s2 = temp_s3 + 3; glyph_w1 = (f32) (*((u16 *) (((u8 *) temp_v0_8) + 0))); if (glyph_w1 > 0.0f) { round_w = 0.5f; } else { round_w = -0.5f; } glyph_h0 = (f32) ((u32) (*((u16 *) (((u8 *) temp_v0_8) + 2)))); if (glyph_h0 > 0.0f) { round_h = 0.5f; } else { round_h = -0.5f; } GfxRect_DrawTextured((s16) (temp_s4 + 8), temp_s2, (s16) ((s32) (round_w + glyph_w1)), (s16) ((s32) (round_h + glyph_h0)), 0, 0, 0x400, 0x400, 0); Texture_LoadBlock(D_86B18180[(((s32) (*((s32 *) (new_var + 0x3A4)))) / 10) % 10]); temp_v0_10 = D_86B18180[(((s32) (*((s32 *) (new_var + 0x3A4)))) / 10) % 10]; glyph_w2 = (f32) ((u32) (*((u16 *) (((u8 *) temp_v0_10) + 0)))); if (glyph_w2 > 0.0f) { round_w = 0.5f; } else { round_w = -0.5f; } glyph_h2 = (f32) ((u32) (*((u16 *) (((u8 *) temp_v0_10) + 2)))); if (glyph_h2 > 0.0f) { round_h = 0.5f; } else { round_h = -0.5f; } GfxRect_DrawTextured((s16) (temp_s4 + 0x14), temp_s2, (s16) ((s32) (round_w + glyph_w2)), (s16) ((s32) (round_h + glyph_h2)), 0, 0, 0x400, 0x400, 0); Texture_LoadBlock(D_86B18180[((s32) (*((s32 *) (((u8 *) (D_86B17A78 + (var_s7 * 4))) + 0x3A4)))) % 10]); temp_v0_10 = D_86B18180[((s32) (*((s32 *) (new_var + 0x3A4)))) % 10]; glyph_w3 = (f32) ((u32) (*((u16 *) (((u8 *) temp_v0_10) + 0)))); if (glyph_w3 > 0.0f) { round_w = 0.5f; } else { round_w = -0.5f; } glyph_h3 = (f32) ((u32) (*((u16 *) (((u8 *) temp_v0_10) + 2)))); if (glyph_h3 > 0.0f) { round_h = 0.5f; } else { round_h = -0.5f; } GfxRect_DrawTextured((s16) (temp_s4 + 0x1C), temp_s2, (s16) ((s32) (round_w + glyph_w3)), (s16) ((s32) (round_h + glyph_h3)), 0, 0, 0x400, 0x400, 0); gSPDisplayList(D_800D0510++, D_80094F50); /* PORT: was a hand-built G_DL storing a (unsigned int) host pointer */ ; } } } 
  D_86B18210 = D_80094904;
}
/* mkdraft:func_86B08214 end */

extern void ModelAnim_SetAnimation(void *, s32);
extern void func_86B0B608(s32);
extern void func_87F00688(void);

// D_86B181F0 (MinigamePlayerBadgePool) is declared above func_86B00A3C; its badges hold an RGBA color.

// When the fade mode is 1, resets the four 0x168-byte animations at D_86B17340, starts the four
// at D_86B16DA0 with D_86B16D90's clips and colors their records (0xFF, 0xFF, 0xFF, 0xB4), sets
// up the D_86B17910 animation at frame 0x1E, starts a fade from opaque and sets the stage state
// to 3. Otherwise it advances the D_86B17340 animations (ModelAnim_SetAnimation mode 7), restarts each
// finished one at a random frame 0..5 and stores -0x1001 at offset 0x20.
void func_86B08978(void) {
    s32 i;
    MinigamePlayerBadge *color;

    if (StageContext_GetFadeMode() == 1) {
        for (i = 0; i < 4; i++) {
            ModelRenderer_ClearDisplayObject((u8 *)&D_86B17340[i]);
        }
        for (i = 0; i < 4; i++) {
            Model_InitDisplayObject((u8 *)&D_86B16DA0[i], 0, -1, D_86B16D90[i]);
            func_86B0B608(i);
            color = &D_86B181F0.badges[i];
            color->color[0] = 0xFF;
            color->color[1] = 0xFF;
            color->color[2] = 0xFF;
            color->color[3] = 0xB4;
        }
        ModelRenderer_ClearDisplayObject(&D_86B17910);
        Model_InitDisplayObject(&D_86B17910, 0, -1, D_86B17908);
        ModelAnim_SetAnimation(&D_86B17910, 1);
        ModelAnim_SetFrame(&D_86B17910, 0x1E);
        ModelAnim_SetEventTrack(&D_86B17910, 0);
        func_86B0B9A0();
        StageFade_StartFromOpaque(0x14);
        D_86B181C0->state = 3;
        func_87F00688();
    } else {
        for (i = 0; i < 4; i++) {
            ModelAnim_SetAnimation((u8 *)&D_86B17340[i], 7);
            if (ModelAnim_GetFrame((u8 *)&D_86B17340[i]) == 1) {
                ModelAnim_SetFrame((u8 *)&D_86B17340[i], guRandom() % 6);
            }
            D_86B17340[i].unk_01E.y = -0x1001;
        }
    }
}

// Reaches the state record through the in-unit sStateHead (as func_86B007D0
// does): the stores alias the +0x284 counter and the 2-stores share one lui.
void func_86B08B74(void) {
    s32 i;
    if (*(s32 *)sStateHead == 0) {
        if (*(s32 *)(sStateHead + 0x284) == 14) {
            for (i = 0; i < 4; i++) {
                ((s32 *)(sStateHead + 0x34))[i] = 2;
            }
        }
        if ((*(s32 *)(sStateHead + 0x284))++ < 15) {
            return;
        }
    }
    *(s32 *)(sStateHead + 0x284) = 0;
    *(s32 *)(sStateHead + 0x33C) = 0;
    *(s32 *)(sStateHead + 0x340) = 0;
    *(s32 *)(sStateHead + 0x32C) = 0;
    *(s32 *)(sStateHead + 0x498) = 0;
    *(s32 *)(sStateHead + 0x354) = 0;
    *(s32 *)(sStateHead + 0x358) = 0;
    for (i = 0; i < 4; i++) {
        D_86B17B40[i] = 7;
        D_86B17DDC[i] = 0;
        D_86B17DEC[i] = 0;
        D_86B17DFC[i] = 0;
        D_86B17F1C[i] = 0;
        D_86B17C1C[i] = 0;
    }
    *(s32 *)(sStateHead + 0x70) = 0;
    func_86B0B04C();
    D_86B181C0->state = 5;
}

void func_86B08CEC(void) {
}

// PORT: func_87F02684 is declared in port_types.h
void func_86B08CF4(void) {
    s32 state;
    *(f32 *)(D_86B17A78 + 0xF8) = (f32)((f64)*(f32 *)(D_86B17A78 + 0xF8) - 0.016);
    if (*(f32 *)(D_86B17A78 + 0xF8) < 0.0f) {
        *(f32 *)(D_86B17A78 + 0xF8) += TWO_PI_F;
    }
    func_86B057B0();
    func_86B081B4();
    state = *(s32 *)(D_86B17A78 + 0x44);
    if (state == 1) {
        if ((*(s32 *)(D_86B17A78 + 0x34) == 2 || *(s32 *)(D_86B17A78 + 0x34) == 0) &&
            (*(s32 *)(D_86B17A78 + 0x38) == 2 || *(s32 *)(D_86B17A78 + 0x38) == 0) &&
            (*(s32 *)(D_86B17A78 + 0x3C) == 2 || *(s32 *)(D_86B17A78 + 0x3C) == 0) &&
            (*(s32 *)(D_86B17A78 + 0x40) == 2 || *(s32 *)(D_86B17A78 + 0x40) == 0)) {
            *(s32 *)(D_86B17A78 + 0x44) = 2;
            state = 2;
        }
    }
    if (state == 0) {
        func_87F02684(&D_86B0E9A0);
        func_87F02684(&D_86B0EE60);
        D_86B181C0->state = 6;
    }
}

void func_86B08E08(void) {
}

// PORT: func_87F02684 is declared in port_types.h
void func_86B08E10(void) {
    s32 old;
    *(f32 *)(D_86B17A78 + 0xF8) = (f32)((f64)*(f32 *)(D_86B17A78 + 0xF8) - 0.016);
    if (*(f32 *)(D_86B17A78 + 0xF8) < 0.0f) {
        *(f32 *)(D_86B17A78 + 0xF8) += TWO_PI_F;
    }
    func_86B057B0();
    old = *(s32 *)D_86B17A78;
    *(s32 *)(D_86B17A78 + 0x284) = 0;
    if ((*(s32 *)D_86B17A78)++ < 4) {
        D_86B181C0->state = 4;
    } else if (*(s32 *)(D_86B17A78 + 0x354) != 0) {
        *(s32 *)(D_86B17A78 + 0x44) = 1;
        D_86B181C0->state = 8;
    } else if (*(s32 *)(D_86B17A78 + 0x44) == 0) {
        func_87F02684(&D_86B0E9A0);
        func_87F02684(&D_86B0EE60);
        *(s32 *)(D_86B17A78 + 0x354) = 1;
    } else {
        *(s32 *)(D_86B17A78 + 0x44) = 2;
    }
}

void func_86B08F18(void) {
}

extern void func_87F0C930(void *);
extern void Fragment64_StartPlayerPanel(void *, void *, s32, s32, s32, s32, s32);
void func_86B08F20(void) {
    s32 i;
    s32 old;
    s32 found;
    s32 flag;
    s32 *p;

    old = sState.timer;
    sState.timer = old + 1;
    if (old == 0) {
        D_86B18214 = 0;
        D_86B18218 = 0;
        sState.unk_19C = 1;
    }
    if (*(u8 *)(D_86B181C0->session + 0x2180) == 4) {
        func_87F0C930((void *)D_86B181C0->fade);
    }
    // Read through a pointer so the compare's load stays a scratch temp (t9) shared with the increment.
    p = &D_86B18214;
    if (sState.countDone == 0) {
        sState.phase = (f32)((f64)sState.phase - 0.016);
        if (sState.phase < 0.0f) {
            sState.phase += 6.2831855f;
        }
        func_86B057B0();
        func_86B081B4();
        flag = 0;
        for (i = 0; i < 4; i++) {
            if (sState.count[i] < sState.targetCount[i]) {
                flag = 1;
                sState.count[i] += D_86B18218;
                if (sState.count[i] >= sState.targetCount[i]) {
                    sState.count[i] = sState.targetCount[i];
                    Audio_PlayDefaultSound(0x8F13);
                }
            }
        }
        if (flag) {
            Audio_PlayDefaultSound(0x8012);
        }
        if (sState.count[0] == sState.targetCount[0] && sState.count[1] == sState.targetCount[1] && sState.count[2] == sState.targetCount[2] && sState.count[3] == sState.targetCount[3]) {
            sState.countDone = 1;
        }
        D_86B18218++;
        if (sState.countDone != 0) {
            func_86B0B500();
            if (*(u8 *)(D_86B181C0->session + 0x2180) == 4) {
                func_87F0C930((void *)D_86B181C0->fade);
            } else {
                Fragment64_StartPlayerPanel(&D_86B0E0E0, D_86B181C0->session, 0xB, sState.panelArg[0], sState.panelArg[1], sState.panelArg[2], sState.panelArg[3]);
            }
            for (i = 0; i < 4; i++) {
                sState.panelMode[i] = (&D_86B17CEC)[i] ? 0xD : 0x13;
            }
        }
    }
    if (sState.countDone != 0) {
        found = *p >= 30;
        D_86B18214++;
        if (found) {
            sState.unk_35C = 1;
        }
    }
    if (sState.countDone != 0) {
        if (sState.panelArg[0] + sState.panelArg[1] + sState.panelArg[2] + sState.panelArg[3] != 0) {
            found = 0;
            for (i = 0; i < 4; i++) {
                if (sState.panelMode[i] == 0x15) {
                    found = 1;
                }
            }
            if (found) {
                sState.timer = 0;
                D_86B181C0->state = 9;
            }
        } else {
            sState.timer = 0;
            D_86B181C0->state = 9;
        }
    }
    if (sState.countDone != 0) {
        sState.phase = (f32)((f64)sState.phase - 0.024);
        if (sState.phase < 0.0f) {
            sState.phase += 6.2831855f;
        }
        func_86B057B0();
        func_86B081B4();
    }
}


void func_86B09378(void) {
}

/* mkdraft:func_86B09380 begin */


void func_86B09380(void) {
    s32 found;
    s32 i;
    s32 counter;

    found = 0;
    counter = *(s32 *)(D_86B17A78 + 0x284);
    *(s32 *)(D_86B17A78 + 0x284) = counter + 1;
    if (counter == 0) {
        D_86B181C0->state = 10;
        *(s32 *)(D_86B17A78 + 0x360) = 1;
    }
    i = 0;
    do {
        if (*(s32 *)(D_86B17A78 + i * 4 + 0x34) == 0x16) {
            found = 1;
        }
        i += 1;
    } while (D_86B17A88 != D_86B17A78 + i * 4);
    if (found != 0) {
        *(f32 *)(D_86B17A78 + 0xF8) = (f32)((f64)*(f32 *)(D_86B17A78 + 0xF8) - 0.024);
    } else {
        *(f32 *)(D_86B17A78 + 0xF8) = (f32)((f64)*(f32 *)(D_86B17A78 + 0xF8) - 0.07200000000000001);
    }
    if (*(f32 *)(D_86B17A78 + 0xF8) < 0.0f) {
        *(f32 *)(D_86B17A78 + 0xF8) += TWO_PI_F;
    }
    func_86B057B0();
    func_86B081B4();
}
/* mkdraft:func_86B09380 end */

void func_86B09478(void) {
}

void func_86B09480(void) {
    s32 frame;
    s32 done = 0;
    f32 value;

    frame = ((MinigameModelSlot *)D_87F119DC)->frames;
    if (frame > 10) {
        value = (f64)(frame - 10) * 0.06 + 2.0;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z = value;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = value;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x = value;
        *(s32 *)(D_86B17A78 + 148) -= 12;
    }
    if (frame > 30) {
        done = 1;
    }
    if (done) {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
void func_86B0952C(void) {
    u8 *object;
    u8 *base;
    object = func_87F025B8(&D_86B17F30, func_86B09480);
    if (object != NULL) {
        ((MinigameModelSlot *)object)->frames = 0;
        ((MinigameModelSlot *)object)->model.unk_024.x = 0.0f;
        ((MinigameModelSlot *)object)->model.unk_024.y = 0.0f;
        ((MinigameModelSlot *)object)->model.unk_024.z = 0.0f;
        ((MinigameModelSlot *)object)->model.unk_030.z = 2.0f;
        ((MinigameModelSlot *)object)->model.unk_030.y = 2.0f;
        ((MinigameModelSlot *)object)->model.unk_030.x = 2.0f;
        *(s32 *)&D_86B17B0C = 0xFF;
        base = (u8 *)&((MinigameModelSlot *)object)->model;
        ModelRenderer_ClearDisplayObject(base);
        Model_InitDisplayObject(base, 0, -1, D_86B180D4);
    }
}

extern Gfx *D_800D0510;
extern u8 *Texture_GetData(u8 *);
extern void GeoRender_ApplyMaterialState(void);


void func_86B095B4(s32 arg0, Gfx *arg1) {
    u8 *tex;

    if (arg0 == 5) {
        // FAKE: the callback's unused second argument holds the display-list
        // cursor. The plain macro form gDPPipeSync(D_800D0510++) scores 20
        // (the temp lands in v1); a Gfx *gfx local gives v0 but grows the
        // frame to 0x58 and scores 26.
        arg1 = D_800D0510;
        D_800D0510 = arg1 + 1;
        gDPPipeSync(arg1);
        switch (*(s32 *)(D_86B17A78 + 0x00)) {
        case 0:
            gDPSetPrimColor(D_800D0510++, 0, 0, 0x96, 0xE6, 0xFF, *(s32 *)(D_86B17A78 + 0x94));
            gDPSetEnvColor(D_800D0510++, 0x28, 0x50, 0x7C, 0xFF);
            break;
        case 1:
            gDPSetPrimColor(D_800D0510++, 0, 0, 0xDC, 0xDC, 0xDC, *(s32 *)(D_86B17A78 + 0x94));
            gDPSetEnvColor(D_800D0510++, 0xBE, 0x82, 0x00, 0xFF);
            break;
        case 2:
            gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0x78, *(s32 *)(D_86B17A78 + 0x94));
            gDPSetEnvColor(D_800D0510++, 0xB4, 0x46, 0x00, 0xFF);
            break;
        case 3:
            gDPSetPrimColor(D_800D0510++, 0, 0, 0xE1, 0xD7, 0xFF, *(s32 *)(D_86B17A78 + 0x94));
            gDPSetEnvColor(D_800D0510++, 0x73, 0x4B, 0xA5, 0xFF);
            break;
        case 4:
            gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xB4, 0x00, *(s32 *)(D_86B17A78 + 0x94));
            gDPSetEnvColor(D_800D0510++, 0x00, 0x00, 0x00, 0xFF);
            break;
        }
        gDPSetCombine(D_800D0510++, 0x30B3FF, 0x5FFEFE38);
        tex = D_86B180E0[*(s32 *)(D_86B17A78 + 0x00)];
        gSPSegment(D_800D0510++, 0xF, Texture_GetData(tex));
        gSPDisplayList(D_800D0510++, D_86B180D8);
        GeoRender_ApplyMaterialState();
    }
}

/* mkdraft:func_86B09834 begin */

void func_86B09834(void) {
    s32 found;
    s32 i;

    found = 0;
    if (*(s32 *)(D_86B17A78 + 0x360) != 0) {
        // Index-driven scan: uopt strength-reduces `D_86B17A78 + i * 4` into a
        // loop cursor with its own preheader lui/addiu of D_86B17A78, kept
        // separate from the la that serves the 0x360/0xF8 field loads (a2).
        // The reversed compare order produces the exit branch's `bnel v0, a0`.
        i = 0;
        do {
            if (*(s32 *)(D_86B17A78 + i * 4 + 0x34) == 0x16) {
                found = 1;
            }
            i += 1;
        } while (D_86B17A88 != D_86B17A78 + i * 4);
        if (found != 0) {
            *(f32 *)(D_86B17A78 + 0xF8) = (f32)((f64)*(f32 *)(D_86B17A78 + 0xF8) - 0.024);
        } else {
            *(f32 *)(D_86B17A78 + 0xF8) = (f32)((f64)*(f32 *)(D_86B17A78 + 0xF8) - 0.07200000000000001);
        }
        if (*(f32 *)(D_86B17A78 + 0xF8) < 0.0f) {
            *(f32 *)(D_86B17A78 + 0xF8) += TWO_PI_F;
        }
        func_86B057B0();
        func_86B081B4();
    }
}
/* mkdraft:func_86B09834 end */

#define F61_RND(f) (((f) > 0.0f) ? 0.5f : -0.5f)
#define F61_W(tex, sc) ((f32)(u32)((u16 *)(tex))[0] * (sc))
#define F61_H(tex, sc) ((f32)(u32)((u16 *)(tex))[1] * (sc))
#define F61_DRAW_S(tex, x, y, sc, d) GfxRect_DrawTextured(x, y, (s16)(s32)(F61_W(tex, sc) + F61_RND(F61_W(tex, sc))), (s16)(s32)(F61_H(tex, sc) + F61_RND(F61_H(tex, sc))), 0, 0, d, d, 0);
#define F61_W1(tex) ((f32)(u32)((u16 *)(tex))[0])
#define F61_H1(tex) ((f32)(u32)((u16 *)(tex))[1])
#define F61_DRAW(tex, x, y, d) GfxRect_DrawTextured(x, y, (s16)(s32)(F61_W1(tex) + F61_RND(F61_W1(tex))), (s16)(s32)(F61_H1(tex) + F61_RND(F61_H1(tex))), 0, 0, d, d, 0);
#define F61_PANEL(bit, idx, x, y) \
    if (*(D_86B181C0->session + 0x2182) & (bit)) { \
        Texture_LoadBlock(D_86B180F8[idx]); F61_DRAW_S(D_86B180F8[idx], x, y, 0.8f, 0x500) \
    } else { \
        Texture_LoadBlock(D_86B18108[idx]); F61_DRAW_S(D_86B18108[idx], x, y, 0.8f, 0x500) \
    }
#define COL86B0990C(off) (*(s32 *)(D_86B17A78 + (off)))
// PORT: D_80094E38 is declared in a header

void func_86B0990C(void) {
    f32 inv;
    f32 frac;
    u32 i;
    s32 num;
    s32 x_off;
    s32 k;
    Gfx *_gs;


    gSPDisplayList(D_800D0510++, D_80094E38); /* PORT: was a hand-built G_DL storing a (unsigned int) host pointer */

    F61_PANEL(1, 0, 0x16, 0x10)
    F61_PANEL(2, 1, 0x10E, 0x10)
    F61_PANEL(4, 2, 0x16, 0xCB)
    F61_PANEL(8, 3, 0x10E, 0xCB)

    gSPDisplayList(D_800D0510++, D_80094F50); /* PORT: was a hand-built G_DL storing a (unsigned int) host pointer */
    func_87F0D600(&D_86B0E148, 0, 0x16, 0x10, 0.8f, 0.8f);
    func_87F0D600(&D_86B0E148, 1, 0x10E, 0x10, 0.8f, 0.8f);
    func_87F0D600(&D_86B0E148, 2, 0x16, 0xCB, 0.8f, 0.8f);
    func_87F0D600(&D_86B0E148, 3, 0x10E, 0xCB, 0.8f, 0.8f);

    if (*(s32 *)(D_86B17A78 + 0x19C) != 0) {
        gSPDisplayList(D_800D0510++, D_80094E78);

        if (*(s32 *)(D_86B17A78 + 0x338) == 0) {
            (*(F61Col4 *)(D_86B17A78 + 0x330)) = (((F61Col4 *)D_86B181A8)[0]);
            (*(F61Col4 *)(D_86B17A78 + 0x334)) = (((F61Col4 *)D_86B181A8)[1]);
        }
        // FAKE: the (x - x) term makes cfe evaluate the right side first; uopt folds it back to 10 at input,
        // which keeps retail's `bne v1,s8` operand order.
        if (*(s32 *)(D_86B17A78 + 0x338) == (10 - (*(s32 *)(D_86B17A78 + 0x338) - *(s32 *)(D_86B17A78 + 0x338)))) {
            (*(F61Col4 *)(D_86B17A78 + 0x330)) = (((F61Col4 *)D_86B181A8)[1]);
            (*(F61Col4 *)(D_86B17A78 + 0x334)) = (((F61Col4 *)D_86B181A8)[2]);
        }
        if (*(s32 *)(D_86B17A78 + 0x338) == 20) {
            (*(F61Col4 *)(D_86B17A78 + 0x330)) = (((F61Col4 *)D_86B181A8)[2]);
            (*(F61Col4 *)(D_86B17A78 + 0x334)) = (((F61Col4 *)D_86B181A8)[3]);
        }
        if (*(s32 *)(D_86B17A78 + 0x338) == 30) {
            (*(F61Col4 *)(D_86B17A78 + 0x330)) = (((F61Col4 *)D_86B181A8)[3]);
            (*(F61Col4 *)(D_86B17A78 + 0x334)) = (((F61Col4 *)D_86B181A8)[4]);
        }
        if (*(s32 *)(D_86B17A78 + 0x338) == 40) {
            (*(F61Col4 *)(D_86B17A78 + 0x330)) = (((F61Col4 *)D_86B181A8)[4]);
            (*(F61Col4 *)(D_86B17A78 + 0x334)) = (((F61Col4 *)D_86B181A8)[5]);
        }
        if (*(s32 *)(D_86B17A78 + 0x338) == 50) {
            (*(F61Col4 *)(D_86B17A78 + 0x330)) = (((F61Col4 *)D_86B181A8)[5]);
            (*(F61Col4 *)(D_86B17A78 + 0x334)) = (((F61Col4 *)D_86B181A8)[0]);
        }
        frac = (f32)(*(s32 *)(D_86B17A78 + 0x338) % 10) / 10.0f;
        inv = 1.0f - frac;
        if ((*(s32 *)(D_86B17A78 + 0x338) += 1) >= 60) {
            *(s32 *)(D_86B17A78 + 0x338) = 0;
        }

        for (i = 0; i != 4; i++) {
            x_off = 0;
            if ((*(s32 *)(D_86B17A78 + 0x1A0) != 0) && (*(s32 *)(D_86B17A78 + i * 4 + 0x274) != 0)) {
                { Gfx *_g = (Gfx *)(D_800D0510++); _g->words.w0 = (_SHIFTL(G_SETPRIMCOLOR, 24, 8) | _SHIFTL(0, 8, 8) | _SHIFTL(0, 0, 8)); _g->words.w1 = (_SHIFTL((f32)(u32)D_86B17A78[0x331] * inv + (f32)(u32)D_86B17A78[0x335] * frac, 16, 8) | _SHIFTL((f32)(u32)D_86B17A78[0x332] * inv + (f32)(u32)D_86B17A78[0x336] * frac, 8, 8) | _SHIFTL((f32)(u32)D_86B17A78[0x334] * frac + (f32)(u32)D_86B17A78[0x330] * inv, 24, 8) | _SHIFTL(0xFF, 0, 8)); } { Gfx *_g = (Gfx *)(D_800D0510++); _g->words.w0 = (_SHIFTL(G_SETENVCOLOR, 24, 8)); _g->words.w1 = (_SHIFTL(0xFF, 24, 8) | _SHIFTL(0xFF, 16, 8) | _SHIFTL(0xFF, 8, 8) | _SHIFTL(0xFF, 0, 8)); }
                { Gfx *_g = (Gfx *)(D_800D0510++); _g->words.w0 = _SHIFTL(G_SETCOMBINE, 24, 8) | 0x30B261; _g->words.w1 = 0x5566FF7F; }
            } else {
                gDPSetPrimColor(D_800D0510++, 0, 0, D_86B0DB14[i][0], D_86B0DB14[i][1], D_86B0DB14[i][2], 0xFF);
                gDPSetEnvColor(D_800D0510++, D_86B0DB14[i][3], D_86B0DB14[i][4], D_86B0DB14[i][5], 0xFF);
                { Gfx *_g = (Gfx *)(D_800D0510++); _g->words.w0 = _SHIFTL(G_SETCOMBINE, 24, 8) | 0x30B261; _g->words.w1 = 0x5566FF7F; }
            }

            k = *(s32 *)(D_86B17A78 + i * 4 + 0x18C); num = k;
            do {
                Texture_LoadBlock(D_86B18150[num % 10]);
                F61_DRAW_S(D_86B18150[num % 10], (s16)(D_86B0DAF4[i][0] - x_off + 0x27), (s16)D_86B0DAF4[i][1], 0.57f, 0x704);
                x_off += 0xD;
                num /= 10;
            } while (num != 0);

            Texture_LoadBlock(D_86B18178);
            F61_DRAW_S(D_86B18178, (s16)(D_86B0DAF4[i][0] + 0x37), (s16)(D_86B0DAF4[i][1] + 4), 0.8f, 0x500);

        }
        gSPDisplayList(D_800D0510++, D_80094F50);
    }

    if ((*(D_86B181C0->session + 0x2180) != 4) && (D_86B181C0->state != 0) && (D_86B181C0->state != 1) && (D_86B181C0->state != 2) && (D_86B0D160 == 0)) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        i = 2;
        do {
            for (k = 0; k < *(s32 *)(D_86B17A78 + i * 4 + 0x1B4); k++) {
                if ((*(s32 *)(D_86B17A78 + i * 4 + 0x1B4) - 1 == k) && (*(s32 *)(D_86B17A78 + i * 4 + 0x1A4) % 2)) {
                    gDPSetCombine(D_800D0510++, 0x377E6E, 0x11FCF279);
                    gDPSetPrimColor(D_800D0510++, 0x64, 0x64, 0xFF, 0xFF, 0xFF, 0xFF);
                } else {
                    gSPDisplayList(D_800D0510++, D_80094E38);
                }

                                Texture_LoadBlock(D_86B18118[*(s32 *)(D_86B17A78 + i * 20 + k * 4 + 0x1C4)]);
                                F61_DRAW(D_86B18118[*(s32 *)(D_86B17A78 + i * 20 + k * 4 + 0x1C4)], (s16)(D_86B0DB74[i][k][0] + D_86B0DC14[*(s32 *)(D_86B17A78 + i * 20 + k * 4 + 0x1C4)][0]),
                         (s16)(D_86B0DB74[i][k][1] + D_86B0DC14[*(s32 *)(D_86B17A78 + i * 20 + k * 4 + 0x1C4)][1]), 0x400);

                if (*(s32 *)(D_86B17A78 + i * 20 + k * 4 + 0x224) != 0) {
                    gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xB4, 0x00, 0xFF);
                    gDPSetEnvColor(D_800D0510++, 0x00, 0x00, 0x00, 0xFF);
                    gDPSetCombine(D_800D0510++, 0x30FE61, 0xFFFFF3F9);
                    num = *(s32 *)(D_86B17A78 + i * 20 + k * 4 + 0x224);
                    if (num / 10 != 0) {
                        Texture_LoadBlock(D_86B18128[num / 10]);
                        F61_DRAW(D_86B18128[num / 10], (s16)(D_86B0DB74[i][k][0] + 0xA), (s16)(D_86B0DB74[i][k][1] + 0xD), 0x400);
                    }
                    Texture_LoadBlock(D_86B18128[num % 10]);
                    F61_DRAW(D_86B18128[num % 10], (s16)(D_86B0DB74[i][k][0] + 0xE), (s16)(D_86B0DB74[i][k][1] + 0xD), 0x400);
                }
            }
            i++;
        } while (i != 4);
        gSPDisplayList(D_800D0510++, D_80094F50);
    }
}


extern s32 func_86B0BF2C(u8 *);


void func_86B0B04C(void) {
    s32 i;
    s32 j;
    s32 flag;
    s32 r;

    flag = 1;
    if (*(s32 *)(D_86B17A78 + 0) == 0) {
        j = *(s32 *)(D_86B17A78 + 0x68);
        if (j == 0 || j == 1) {
            flag = 0;
        }
    }
    switch (*(s32 *)(D_86B17A78 + 0)) {
    case 0:
    case 1:
    case 2:
    case 3:
        do {
            if (flag != 0) {
                switch (guRandom() % 4) {
                case 0:
                case 1:
                    *(s32 *)(D_86B17A78 + 0xC) = 0;
                    break;
                case 2:
                    *(s32 *)(D_86B17A78 + 0xC) = 1;
                    break;
                case 3:
                    *(s32 *)(D_86B17A78 + 0xC) = 2;
                    break;
                }
            } else {
                switch (guRandom() % 3) {
                case 0:
                case 1:
                    *(s32 *)(D_86B17A78 + 0xC) = 0;
                    break;
                case 2:
                    *(s32 *)(D_86B17A78 + 0xC) = 1;
                    break;
                }
            }
        } while (*(s32 *)(D_86B17A78 + 0xC) == *(s32 *)(D_86B17A78 + 4) &&
                 *(s32 *)(D_86B17A78 + 0xC) == *(s32 *)(D_86B17A78 + 8));

        *(s32 *)(D_86B17A78 + 4) = *(s32 *)(D_86B17A78 + 8);
        *(s32 *)(D_86B17A78 + 8) = *(s32 *)(D_86B17A78 + 0xC);
        switch (*(s32 *)(D_86B17A78 + 0xC)) {
        case 0:
            switch (guRandom() % 3) {
            case 0:
                *(s32 *)(D_86B17A78 + 0x10) = 0;
                break;
            case 1:
            case 2:
                *(s32 *)(D_86B17A78 + 0x10) = 1;
                break;
            }
            break;
        case 1:
            *(s32 *)(D_86B17A78 + 0x10) = 0;
            *(s32 *)(D_86B17A78 + 0x348) = 10;
            break;
        case 2:
            break;
        }
        break;
    case 4:
        *(s32 *)(D_86B17A78 + 0xC) = 1;
        *(s32 *)(D_86B17A78 + 0x10) = 1;
        *(s32 *)(D_86B17A78 + 0x348) = 10;
        *(s32 *)(D_86B17A78 + 0x34C) = 10;
        *(s32 *)(D_86B17A78 + 0x350) = 10;
        break;
    }

    switch (*(s32 *)(D_86B17A78 + 0x68)) {
    case 0:
    case 1:
        *(s32 *)(D_86B17A78 + 0x288) = (guRandom() % 141) + 60;
        break;
    case 2:
    case 3:
        if ((guRandom() % 100) < 20) {
            *(s32 *)(D_86B17A78 + 0x288) = (guRandom() % 21) + 30;
        } else {
            *(s32 *)(D_86B17A78 + 0x288) = (guRandom() % 141) + 60;
        }
        break;
    }

    i = 0;
    do {
        if (*(s32 *)(D_86B17A78 + i * 4 + 0x34) == 0x10 ||
            *(s32 *)(D_86B17A78 + i * 4 + 0x34) == 0x11 ||
            *(s32 *)(D_86B17A78 + i * 4 + 0x34) == 0x12 ||
            *(s32 *)(D_86B17A78 + i * 4 + 0x34) == 0) {
            *(s32 *)(D_86B17A78 + 0x288) = (guRandom() % 51) + 70;
        }
        i++;
    } while ((u8 *)D_86B17A88 > (u8 *)(D_86B17A78 + i * 4));

    if (*(s32 *)(D_86B17A78 + 0x288) >= 60) {
        r = guRandom();
        switch (*(s32 *)(D_86B17A78 + 0x68)) {
        case 0:
        case 1:
            if (r % 100 < 0) {
                *(s32 *)(D_86B17A78 + 0x70) = 3;
            } else if (r % 100 < 5) {
                *(s32 *)(D_86B17A78 + 0x70) = 2;
            } else if (r % 100 < 30) {
                *(s32 *)(D_86B17A78 + 0x70) = 1;
            } else {
                *(s32 *)(D_86B17A78 + 0x70) = 0;
            }
            break;
        case 2:
        case 3:
            if (r % 100 < 5) {
                *(s32 *)(D_86B17A78 + 0x70) = 3;
            } else if (r % 100 < 15) {
                *(s32 *)(D_86B17A78 + 0x70) = 2;
            } else if (r % 100 < 40) {
                *(s32 *)(D_86B17A78 + 0x70) = 1;
            } else {
                *(s32 *)(D_86B17A78 + 0x70) = 0;
            }
            break;
        }

    i = 0;
    if (*(s32 *)(D_86B17A78 + 0x70) > 0) {
        do {
            *(s32 *)(D_86B17A78 + i * 4 + 0x84) =
                10 + ((*(s32 *)(D_86B17A78 + 0x288) - 10) / *(s32 *)(D_86B17A78 + 0x70)) * i +
                    (guRandom() % (((*(s32 *)(D_86B17A78 + 0x288) - 10) / *(s32 *)(D_86B17A78 + 0x70)) - 14));
            i++;
        } while (i < *(s32 *)(D_86B17A78 + 0x70));
    }

    }

    i = 0;
    do {
        func_86B0BF2C(D_86B17D04 + i * 0x28);
        i++;
    } while (D_86B17DA4 != D_86B17D04 + i * 0x28);
}

/* mkdraft:func_86B0B500 begin */


void func_86B0B500(void) {
    // FAKE: the pointer copies give D_86B17CF0/D_86B17CF8 their own store temps;
    // diff score 460 without them.
    s32 *D_86B17CF0_ptr = &D_86B17CF0;
    s32 *D_86B17CF8_ptr = &D_86B17CF8;
    s32 largest;
    s32 i;

    largest = -1;
    i = 0;
    do {
        if (largest < *(s32 *)(D_86B17A78 + i * 4 + 0x17C)) largest = *(s32 *)(D_86B17A78 + i * 4 + 0x17C);
        i++;
    } while ((u8 *)D_86B17A88 > (u8 *)(D_86B17A78 + i * 4));
    if (largest == D_86B17BF4) D_86B17CEC = 1;
    if (largest == D_86B17BF8) (*D_86B17CF0_ptr) = 1;
    if (largest == D_86B17BFC) D_86B17CF4 = 1;
    if (largest == D_86B17C00) (*D_86B17CF8_ptr) = 1;
    if (*(s32 *)(D_86B17A78 + 0x27C) * (*(s32 *)(D_86B17A78 + 0x278) * (*(s32 *)(D_86B17A78 + 0x274) * *(s32 *)(D_86B17A78 + 0x280))) != 0) {
        *(s32 *)(D_86B17A78 + 0x274) = 0;
        *(s32 *)(D_86B17A78 + 0x278) = 0;
        *(s32 *)(D_86B17A78 + 0x27C) = 0;
        *(s32 *)(D_86B17A78 + 0x280) = 0;
    }
}
/* mkdraft:func_86B0B500 end */

// The retail func_86B0B500.s also holds the two-instruction glabel D_86B0B600
// (a bare `jr ra; nop`), so the fragment keeps its size only with this definition
// here. func_86B0B608 passes its address to func_87F025B8 as a callback.
//@asm/us/nonmatchings/fragments/61/fragment61_code/func_86B0B500.s
void D_86B0B600(void) {
}

extern void GeoNode_SetCallback(u8 *, void *, void *); // PORT: void * where the definition takes a pointer
extern s32 func_86B0355C(s32 arg0, u8 *arg1); // PORT: as defined in src/fragments/eevee_game/fragment61_code.c
extern void D_86B0B600();
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
void func_86B0B608(s32 arg0) {
    u8 *object;
    object = func_87F025B8(&D_86B0E1A8, D_86B0B600);
    if (object != NULL) {
        GeoNode_SetCallback((u8 *)&((MinigameModelSlot *)object)->model, func_86B0355C, (void *)(intptr_t)arg0);
        ((MinigameModelSlot *)object)->model.unk_024.x = *(f32 *)(D_86B17A78 + (arg0 << 3) + 0x14);
        ((MinigameModelSlot *)object)->model.unk_024.y = 0.0f;
        ((MinigameModelSlot *)object)->model.unk_024.z = *(f32 *)(D_86B17A78 + (arg0 << 3) + 0x18);
        ((MinigameModelSlot *)object)->model.unk_01E.x = -0x4001;
        ((MinigameModelSlot *)object)->model.unk_000.unk_14 = arg0;
        ((MinigameModelSlot *)object)->dataIndex = arg0;
        ((MinigameModelSlot *)object)->model.unk_030.x = 2.5f;
        ((MinigameModelSlot *)object)->model.unk_030.y = 2.5f;
        ((MinigameModelSlot *)object)->model.unk_030.z = 2.5f;
        ModelRenderer_ClearDisplayObject((u8 *)&((MinigameModelSlot *)object)->model);
        Model_InitDisplayObject((u8 *)&((MinigameModelSlot *)object)->model, 0, -1, D_86B0E7F0);
    }
}

extern Gfx *D_800D0510;
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *Texture_GetData(u8 *);
void func_86B0B6CC(s32 arg0, s32 arg1) {
    s32 pad[2];
    void *temp_v0; // PORT: a pointer (was 32-bit)
    if (arg0 == 5) {
        temp_v0 = ResourceManager_GetTexture(0x133, 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 0, 0, 0, 0x80);
        gDPSetCombine(D_800D0510++, 0xFCFFD3FF, 0xFFFEFE38);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)temp_v0));
        gSPDisplayList(D_800D0510++, D_86B0E7F4);
        GeoRender_ApplyMaterialState();
    }
}

s32 ModelAnim_GetFrame(s32 *);

void func_86B0B7B4(void)
{
  f32 temp_fa0;
  f32 temp_fa0_2;
  f32 temp_fv0;
  f32 temp_fv1_2;
  f64 temp_fv0_2;
  f64 temp_fv0_3;
  f64 temp_fv1;
  int new_var;
  switch (D_86B17ABC)
  {
    case 0:
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.z) = 7.0f;
      temp_fv0 = *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.z);
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.y) = temp_fv0;
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.x) = temp_fv0;
      new_var = 0xFF;
      *((s8 *) &((MinigameModelSlot *)D_87F119DC)->model.materialAlpha) = new_var;
      return;

    case 1:
      temp_fv0_2 = (f64) (((f32) (ModelAnim_GetFrame(&D_86B17910) - 1)) / 30.0f);
      temp_fv1 = 1.0 - temp_fv0_2;
      temp_fa0 = (f32) ((temp_fv1 * 7.0) + (3.5 * temp_fv0_2));
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.z) = temp_fa0;
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.y) = temp_fa0;
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.x) = temp_fa0;
      ((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_14 = (s32) ((temp_fv1 * 128.0) + (64.0 * temp_fv0_2));
      return;

    case 2:
      temp_fv1_2 = ((f32) (ModelAnim_GetFrame(&D_86B17910) - 1)) / 27.0f;
      temp_fv0_3 = 1.0 - ((f64) temp_fv1_2);
      temp_fa0_2 = (f32) ((temp_fv0_3 * 3.5) + ((f64) (7.0f * temp_fv1_2)));
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.z) = temp_fa0_2;
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.y) = temp_fa0_2;
      *((f32 *) &((MinigameModelSlot *)D_87F119DC)->model.unk_030.x) = temp_fa0_2;
      *((s8 *) &((MinigameModelSlot *)D_87F119DC)->model.materialAlpha) = (s8) ((s32) ((temp_fv0_3 * 64.0) + ((f64) (128.0f * temp_fv1_2))));
      return;

  }

}

extern void func_86B0B7B4(void);

extern void func_86B0B7B4(void);
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
void func_86B0B9A0(void) {
    u8 *object;
    u8 *base;
    object = func_87F025B8(&D_86B0E7F8, func_86B0B7B4);
    if (object != NULL) {
        ((MinigameModelSlot *)object)->model.unk_01E.x = -0x4001;
        ((MinigameModelSlot *)object)->model.unk_000.unk_14 = 0x40;
        base = (u8 *)&((MinigameModelSlot *)object)->model;
        ((MinigameModelSlot *)object)->model.unk_024.x = 0.0f;
        ((MinigameModelSlot *)object)->model.unk_024.y = 0.0f;
        ((MinigameModelSlot *)object)->model.unk_024.z = 0.0f;
        ((MinigameModelSlot *)object)->model.unk_030.z = 3.5f;
        ((MinigameModelSlot *)object)->model.unk_030.y = 3.5f;
        ((MinigameModelSlot *)object)->model.unk_030.x = 3.5f;
        ModelRenderer_ClearDisplayObject(base);
        Model_InitDisplayObject(base, 0, -1, D_86B0E99C);
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 * Texture_GetData(u8 *);
extern Gfx * D_800D0510;
void func_86B0BA28(s32 arg0, s32 arg1) {
    s32 pad0[2];
    s32 alpha;
    void *temp_v0; // PORT: a pointer (was 32-bit)
    s32 pad2[2];
    Gfx *pkt;
    if (arg0 == 5) {
        alpha = (s32)((S1_unk_D_86002F58_004_000 *)D_8009491C)->unk_000.unk_14; // PORT: typed (was N64 offset 0x14)
        temp_v0 = ResourceManager_GetTexture(0x133, 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 0, 0, 0, alpha);
        gDPSetCombine(D_800D0510++, 0xFCFFD3FF, 0xFFFEFE38);
        pkt = D_800D0510++;
        gSPSegment(pkt, 0xF, Texture_GetData((u8 *)temp_v0));
        gSPDisplayList(D_800D0510++, D_86B0E7F4);
        GeoRender_ApplyMaterialState();
    }
}


void func_86B0BB24(s32 arg0) {
    s32 i;

    if (D_86B181C0->state == 9 || D_86B181C0->state == 10 || D_86B181C0->state == 11) {
        return;
    }
    switch (arg0) {
        case 0:
            if (*(u8 *)(D_86B181C0->session + 0x2180) != 4 && (*(u8 *)(D_86B181C0->session + 0x2182) & 1)) {
                return;
            }
            break;
        case 1:
            if (*(u8 *)(D_86B181C0->session + 0x2180) != 4 && (*(u8 *)(D_86B181C0->session + 0x2182) & 2)) {
                return;
            }
            break;
        case 2:
            if (*(u8 *)(D_86B181C0->session + 0x2180) != 4 && (*(u8 *)(D_86B181C0->session + 0x2182) & 4)) {
                return;
            }
            break;
        case 3:
            if (*(u8 *)(D_86B181C0->session + 0x2180) != 4 && (*(u8 *)(D_86B181C0->session + 0x2182) & 8)) {
                return;
            }
            break;
    }
    D_800CE060[arg0].buttonsPressed &= ~0xC000;
    for (i = 0; i < 4; i += 2) {
        if (D_86B17CFC == ((s32 (*)[10])(D_86B17A78 + 0x28C))[arg0][i]) {
            D_800CE060[arg0].buttonsPressed |= 0x8000;
        }
        if (D_86B17CFC == ((s32 (*)[10])(D_86B17A78 + 0x28C))[arg0][i + 4]) {
            D_800CE060[arg0].buttonsPressed |= 0x4000;
        }
        if (D_86B17CFC == ((s32 (*)[10])(D_86B17A78 + 0x28C))[arg0][i + 1]) {
            D_800CE060[arg0].buttonsPressed |= 0x8000;
        }
        if (D_86B17CFC == ((s32 (*)[10])(D_86B17A78 + 0x28C))[arg0][i + 5]) {
            D_800CE060[arg0].buttonsPressed |= 0x4000;
        }
    }
    if (D_86B17CFC == *(s32 *)(D_86B17A78 + arg0 * 40 + 0x2AC)) {
        D_800CE060[arg0].buttonsPressed |= 0x8000;
    }
    if (*(s32 *)(D_86B17A78 + arg0 * 40 + 0x2B0) > 0 && D_86B17CFC >= *(s32 *)(D_86B17A78 + arg0 * 40 + 0x2B0)) {
        D_800CE060[arg0].buttonsPressed |= 0x8000;
    }
    switch (*(s32 *)(D_86B17A78 + 0x68)) {
        case 0:
            if (D_86B0E0A0 != 0) {
                if (D_86B17CFC >= *(s32 *)(D_86B17A78 + 0x288) && D_86B17CFC < *(s32 *)(D_86B17A78 + 0x288) + 23) {
                    D_800CE060[arg0].buttonsPressed &= ~0x8000;
                }
            } else {
                if (D_86B17CFC >= *(s32 *)(D_86B17A78 + 0x288) && D_86B17CFC < *(s32 *)(D_86B17A78 + 0x288) + 18) {
                    D_800CE060[arg0].buttonsPressed &= ~0x8000;
                }
            }
            break;
        case 1:
            if (D_86B0E0A0 != 0) {
                if (D_86B17CFC >= *(s32 *)(D_86B17A78 + 0x288) && D_86B17CFC < *(s32 *)(D_86B17A78 + 0x288) + 17) {
                    D_800CE060[arg0].buttonsPressed &= ~0x8000;
                }
            } else {
                if (D_86B17CFC >= *(s32 *)(D_86B17A78 + 0x288) && D_86B17CFC < *(s32 *)(D_86B17A78 + 0x288) + 13) {
                    D_800CE060[arg0].buttonsPressed &= ~0x8000;
                }
            }
            break;
        case 2:
            if (D_86B0E0A0 != 0) {
                if (D_86B17CFC >= *(s32 *)(D_86B17A78 + 0x288) && D_86B17CFC < *(s32 *)(D_86B17A78 + 0x288) + 14) {
                    D_800CE060[arg0].buttonsPressed &= ~0x8000;
                }
            } else {
                if (D_86B17CFC >= *(s32 *)(D_86B17A78 + 0x288) && D_86B17CFC < *(s32 *)(D_86B17A78 + 0x288) + 11) {
                    D_800CE060[arg0].buttonsPressed &= ~0x8000;
                }
            }
            break;
        case 3:
            if (D_86B0E0A0 != 0) {
                if (D_86B17CFC >= *(s32 *)(D_86B17A78 + 0x288) && D_86B17CFC < *(s32 *)(D_86B17A78 + 0x288) + 13) {
                    D_800CE060[arg0].buttonsPressed &= ~0x8000;
                }
            } else {
                if (D_86B17CFC >= *(s32 *)(D_86B17A78 + 0x288) && D_86B17CFC < *(s32 *)(D_86B17A78 + 0x288) + 10) {
                    D_800CE060[arg0].buttonsPressed &= ~0x8000;
                }
            }
            break;
    }
}


/* mkdraft:func_86B0BF2C begin */


s32 func_86B0BF2C(u8 *arg0)
{
  s32 rnd;
  s32 out[10];
  s32 b[4];
  s32 a[4];
  int new_var;
  s32 i;
  for (i = 0; i < 4; i++)
  {
    switch (*((s32 *) (D_86B17A78 + 0x68)))
    {
      case 0:
        if (D_86B0E0A0 != 0)
      {
        b[i] = (guRandom() % 11) + 0x17;
        a[i] = (guRandom() % 11) + 0x17;
      }
      else
      {
        b[i] = (guRandom() % 11) + 0x12;
        a[i] = (guRandom() % 11) + 0x12;
      }
        break;

      case 1:
        if (D_86B0E0A0 != 0)
      {
        b[i] = (guRandom() % 11) + 0x11;
        a[i] = (guRandom() % 11) + 0x11;
      }
      else
      {
        b[i] = (guRandom() % 11) + 0xD;
        a[i] = (guRandom() % 11) + 0xD;
      }
        break;

      case 2:
        if (D_86B0E0A0 != 0)
      {
        b[i] = (guRandom() % 9) + 0xE;
        a[i] = (guRandom() % 9) + 0xE;
      }
      else
      {
        b[i] = (guRandom() % 9) + 0xB;
        a[i] = (guRandom() % 9) + 0xB;
      }
        break;

      case 3:
        if (D_86B0E0A0 != 0)
      {
        b[i] = (guRandom() % 7) + 0xD;
        a[i] = (guRandom() % 7) + 0xD;
      }
      else
      {
        b[i] = (guRandom() % 7) + 0xA;
        a[i] = (guRandom() % 7) + 0xA;
      }
        break;

    }

    out[i] = -1;
    out[i + 4] = -1;
  }

  out[8] = -1;
  out[9] = -1;
  rnd = guRandom();
  new_var = rnd % 100;
  if ((*((s32 *) (D_86B17A78 + 0x70))) != 0)
  {
    for (i = 0; i < (*((s32 *) (D_86B17A78 + 0x70))); i++)
    {
      switch (*((s32 *) (D_86B17A78 + 0x68)))
      {
        case 0:
          if (i == ((*((s32 *) (D_86B17A78 + 0x70))) - 1))
        {
          if (new_var < 40)
          {
            out[i] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
          }
          else
            if ((rnd % 100) < 60)
          {
            out[i + 4] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
          }
          else
          {
            out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[i];
          }
        }
        else
          if (new_var < 10)
        {
          out[i] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
        }
        else
          if ((rnd % 100) < 30)
        {
          out[i + 4] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
        }
          break;

        case 1:
          if (i == ((*((s32 *) (D_86B17A78 + 0x70))) - 1))
        {
          if (new_var < 30)
          {
            out[i] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
          }
          else
            if (new_var < 60)
          {
            out[i + 4] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
          }
          else
          {
            out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[i];
          }
        }
        else
          if (new_var < 7)
        {
          out[i] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
        }
        else
          if ((rnd % 100) < 37)
        {
          out[i + 4] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
        }
          break;

        case 2:
          if (i == ((*((s32 *) (D_86B17A78 + 0x70))) - 1))
        {
          if ((rnd % 100) < 20)
          {
            out[i] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
          }
          else
            if (new_var < 60)
          {
            out[i + 4] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
          }
          else
          {
            out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[i];
          }
        }
        else
          if (new_var < 5)
        {
          out[i] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
        }
        else
          if (new_var < 45)
        {
          out[i + 4] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
        }
          break;

        case 3:
          if (i == ((*((s32 *) (D_86B17A78 + 0x70))) - 1))
        {
          if (new_var < 10)
          {
            out[i] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
          }
          else
            if ((rnd % 100) < 60)
          {
            out[i + 4] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
          }
          else
          {
            out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[i];
          }
        }
        else
          if (new_var < 2)
        {
          out[i] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
        }
        else
          if ((rnd % 100) < 52)
        {
          out[i + 4] = (*((s32 *) ((D_86B17A78 + 0x84) + (i * 4)))) + a[i];
        }
          break;

      }

    }

  }
  if ((*((s32 *) (D_86B17A78 + 0x70))) == 0)
  {
    switch (*((s32 *) (D_86B17A78 + 0x68)))
    {
      case 0:
        if ((*((s32 *) (D_86B17A78 + 0xC))) != 2)
      {

        if (new_var < 20)
        {
          out[7] = (*((s32 *) (D_86B17A78 + 0x288))) + a[3];
        }
        else
        {
          out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[3];
        }

      }
      else
        if ((rnd % 100) < 40)
      {
        out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[3];
      }
      else
        if ((rnd % 100) < 60)
      {
        out[7] = (*((s32 *) (D_86B17A78 + 0x288))) + a[3];
      }
      else
      {
        out[3] = -1;
      }
        break;

      case 1:
        if ((*((s32 *) (D_86B17A78 + 0xC))) != 2)
      {

        if (new_var < 10)
        {
          out[7] = (*((s32 *) (D_86B17A78 + 0x288))) + a[3];
        }
        else
        {
          out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[3];
        }

      }
      else
        if (new_var < 30)
      {
        out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[3];
      }
      else
        if (new_var < 40)
      {
        out[7] = (*((s32 *) (D_86B17A78 + 0x288))) + a[3];
      }
      else
      {
        out[3] = -1;
      }
        break;

      case 2:
        if ((*((s32 *) (D_86B17A78 + 0xC))) != 2)
      {
        out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[3];
      }
      else
        if ((rnd % 100) < 20)
      {
        out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[3];
      }
      else
      {
        out[3] = -1;
      }
        break;

      case 3:
        if ((*((s32 *) (D_86B17A78 + 0xC))) != 2)
      {
        out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[3];
      }
      else
        if (new_var < 10)
      {
        out[3] = (*((s32 *) (D_86B17A78 + 0x288))) + b[3];
      }
      else
      {
        out[3] = -1;
      }
        break;

    }

  }
  if ((*((s32 *) (D_86B17A78 + 0xC))) != 2)
  {
    if (D_86B0E0A0 != 0)
    {
      switch (*((s32 *) (D_86B17A78 + 0x68)))
      {
        case 0:
          out[9] = ((*((s32 *) (D_86B17A78 + 0x288))) + (guRandom() % 4)) + 0x22;
          break;

        case 1:
          out[9] = ((*((s32 *) (D_86B17A78 + 0x288))) + (guRandom() % 4)) + 0x1C;
          break;

        case 2:
          out[9] = ((*((s32 *) (D_86B17A78 + 0x288))) + (guRandom() % 4)) + 0x17;
          break;

        case 3:
          out[9] = ((*((s32 *) (D_86B17A78 + 0x288))) + (guRandom() % 4)) + 0x14;
          break;

      }

    }
    else
    {
      switch (*((s32 *) (D_86B17A78 + 0x68)))
      {
        case 0:
          out[9] = ((*((s32 *) (D_86B17A78 + 0x288))) + (guRandom() % 4)) + 0x1D;
          break;

        case 1:
          out[9] = ((*((s32 *) (D_86B17A78 + 0x288))) + (guRandom() % 4)) + 0x18;
          break;

        case 2:
          out[9] = ((*((s32 *) (D_86B17A78 + 0x288))) + (guRandom() % 4)) + 0x14;
          break;

        case 3:
          out[9] = ((*((s32 *) (D_86B17A78 + 0x288))) + (guRandom() % 4)) + 0x11;
          break;

      }

    }
  }
  else
  {
    out[9] = -1;
  }
  *((Rec40 *) arg0) = *((Rec40 *) out);
  return arg0;
}
/* mkdraft:func_86B0BF2C end */

/* mkdraft:func_86B0CB1C begin */


void func_86B0CB1C(s32 arg0) {
    // FAKE: the four unreferenced slots below are what makes IDO reserve the
    // retail function's 0x68-byte frame, spill the `j` loop counter at 0x60, and
    // keep the four `limit` spills at 0x50/0x4c/0x48/0x44.  Without them the frame
    // is 0x58 bytes and `j` spills at 0x54 (diff score 70).
    s32 pad0;
    s32 j;
    s32 pad1[3];
    s32 limit0;
    s32 limit1;
    s32 limit2;
    s32 limit3;
    s32 i;
    s32 k;
    s32 rnd;

    if (D_86B0E0A0 != 0) {
        limit0 = 0x20;
        limit1 = 0x18;
        limit2 = 0x12;
        limit3 = 0xE;
    } else {
        limit0 = 0x1B;
        limit1 = 0x14;
        limit2 = 0xF;
        limit3 = 0xC;
    }
    if (*(s32 *)(D_86B17A78 + 0x70) != 0) {
        for (i = 0; i != 4; i++) {
            switch (i) {
            case 0:
                if (*(u8 *)(D_86B181C0->session + 0x2180) != 4 &&
                    (*(u8 *)(D_86B181C0->session + 0x2182) & 1)) {
                    continue;
                }
                break;
            case 1:
                if (*(u8 *)(D_86B181C0->session + 0x2180) != 4 &&
                    (*(u8 *)(D_86B181C0->session + 0x2182) & 2)) {
                    continue;
                }
                break;
            case 2:
                if (*(u8 *)(D_86B181C0->session + 0x2180) != 4 &&
                    (*(u8 *)(D_86B181C0->session + 0x2182) & 4)) {
                    continue;
                }
                break;
            case 3:
                if (*(u8 *)(D_86B181C0->session + 0x2180) != 4 &&
                    (*(u8 *)(D_86B181C0->session + 0x2182) & 8)) {
                    continue;
                }
                break;
            }
            for (j = 0; j != 4; j++) {
                if (i == j) {
                    continue;
                }
                if (arg0 == *(s32 *)(D_86B17A78 + j * 4 + 0x384)) {
                    rnd = guRandom() % 100;
                    // `k == count - 1` keeps the counter in s2 as in retail;
                    // `k + 1 == count` makes IDO carry `k + 1` in a register of
                    // its own and colors `k` into s0 (diff score 212).
                    for (k = 0; k < *(s32 *)(D_86B17A78 + 0x70); k++) {
                        switch (*(s32 *)(D_86B17A78 + 0x68)) {
                        case 0:
                            if (k == *(s32 *)(D_86B17A78 + 0x70) - 1) {
                                if (rnd < 0x50) {
                                    if (arg0 >= *(s32 *)(D_86B17A78 + k * 4 + 0x84) &&
                                        *(s32 *)(D_86B17A78 + k * 4 + 0x84) + limit0 >= arg0) {
                                        *(s32 *)(D_86B17A78 + i * 0x28 + 0x2AC) = guRandom() % 13 + arg0 + 0x1A;
                                    }
                                }
                            } else if (rnd < 0x14) {
                                if (arg0 >= *(s32 *)(D_86B17A78 + k * 4 + 0x84) &&
                                    *(s32 *)(D_86B17A78 + k * 4 + 0x84) + limit0 >= arg0) {
                                    *(s32 *)(D_86B17A78 + i * 0x28 + 0x2AC) = guRandom() % 13 + arg0 + 0x1A;
                                }
                            }
                            break;
                        case 1:
                            if (k == *(s32 *)(D_86B17A78 + 0x70) - 1) {
                                if (rnd < 0x3C) {
                                    if (arg0 >= *(s32 *)(D_86B17A78 + k * 4 + 0x84) &&
                                        *(s32 *)(D_86B17A78 + k * 4 + 0x84) + limit1 >= arg0) {
                                        *(s32 *)(D_86B17A78 + i * 0x28 + 0x2AC) = guRandom() % 11 + arg0 + 0x15;
                                    }
                                }
                            } else if (rnd < 0xF) {
                                if (arg0 >= *(s32 *)(D_86B17A78 + k * 4 + 0x84) &&
                                    *(s32 *)(D_86B17A78 + k * 4 + 0x84) + limit1 >= arg0) {
                                    *(s32 *)(D_86B17A78 + i * 0x28 + 0x2AC) = guRandom() % 11 + arg0 + 0x15;
                                }
                            }
                            break;
                        case 2:
                            if (k == *(s32 *)(D_86B17A78 + 0x70) - 1) {
                                if (rnd < 0x28) {
                                    if (arg0 >= *(s32 *)(D_86B17A78 + k * 4 + 0x84) &&
                                        *(s32 *)(D_86B17A78 + k * 4 + 0x84) + limit2 >= arg0) {
                                        *(s32 *)(D_86B17A78 + i * 0x28 + 0x2AC) = guRandom() % 9 + arg0 + 0xE;
                                    }
                                }
                            } else if (rnd < 0xA) {
                                if (arg0 >= *(s32 *)(D_86B17A78 + k * 4 + 0x84) &&
                                    *(s32 *)(D_86B17A78 + k * 4 + 0x84) + limit2 >= arg0) {
                                    *(s32 *)(D_86B17A78 + i * 0x28 + 0x2AC) = guRandom() % 9 + arg0 + 0xE;
                                }
                            }
                            break;
                        case 3:
                            if (k == *(s32 *)(D_86B17A78 + 0x70) - 1) {
                                if (rnd < 0x14) {
                                    if (arg0 >= *(s32 *)(D_86B17A78 + k * 4 + 0x84) &&
                                        *(s32 *)(D_86B17A78 + k * 4 + 0x84) + limit3 >= arg0) {
                                        *(s32 *)(D_86B17A78 + i * 0x28 + 0x2AC) = guRandom() % 7 + arg0 + 0xB;
                                    }
                                }
                            } else if (rnd < 5) {
                                if (arg0 >= *(s32 *)(D_86B17A78 + k * 4 + 0x84) &&
                                    *(s32 *)(D_86B17A78 + k * 4 + 0x84) + limit3 >= arg0) {
                                    *(s32 *)(D_86B17A78 + i * 0x28 + 0x2AC) = guRandom() % 7 + arg0 + 0xB;
                                }
                            }
                            break;
                        }
                    }
                }
            }
        }
    }
}
/* mkdraft:func_86B0CB1C end */
