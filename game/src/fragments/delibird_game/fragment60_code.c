#include "global.h"
#include "DiaulosPort.h" // PORT: Port_StickClaim (analog to digital)
#include "fragment64_shared.h"
#include "geo.h" // PORT: the render globals
#include "color_adjustment.h"
#include "fragment60.h"
#include "controller.h"
#include "3280.h"
#include "38A00.h"
#include "39C70.h"
#include "3D630.h"
#include "3EA20.h"
#include "3FBE0.h"
#include "44E70.h"
#include "65820.h"
#include "7A50.h"
#include "BF50.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "3A00.h"
#include "4CC20.h"
#include "8470.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8* Asset_LoadToSegment(s32, u8*, u8*, s32);
void Gfx_FreeDisplayListBuffers(void);
void Gfx_InitDisplayListBuffers(s32, s32);
void Cont_ResetInputModes(void);
// PORT: StageContext_Activate is declared in port_types.h
void StageContext_Deactivate(void);
void Audio_PlayMusic(s32);
void Audio_HandleEngineCommand(u16);
// PORT: ModelRenderer_AttachDisplayObjectTo is declared in port_types.h
u8* Font_Init(s32, s32);
void func_80047610(void);
// PORT: ResourceManager_Init is declared in port_types.h
void func_8004C398(void);
// PORT: ModelLibrary_Load is declared in 4CC20.h
u32 func_87F006AC(void);
s32 func_87F006BC(void);
s32 func_87F01A40(void);
s32 func_87F02104(void);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
void* GeoNode_CreateContainer(void*, void*);
// PORT: StageContext_Allocate is declared in port_types.h



// Five-entry ring queue for one player in D_86A443F0. ItemQueue_TryPush appends at head + count;
// func_86A0405C removes the entry at head, wraps head at five entries, and returns the value.

// RGBA color. func_86A07334 copies whole colors and reads the channels; the u32 member gives the
// union 4-byte alignment, so a copy compiles to one lw/sw pair.

// Fragment60 minigame state. Most members are per-player arrays indexed by the player number
// (0-3). Spans that only unmatched code touches are left as byte arrays until their element
// types and strides are confirmed.

extern unk_D_86A443F0 D_86A443F0;


extern void GeoCamera_SetPerspective(void *, f32, f32, f32);
extern f32 __sinf(f32);
extern f32 __cosf(f32);
s32 func_86A00020(s32 arg0, void *camera) {
    u16 roll = 0;

    GeoCamera_SetPerspective(camera, D_86A0D4E8, 100.0f, 12800.0f);
    GeoCamera_SetEyeAtUp(camera, 0, (__sinf(D_86A0D4DC) * D_86A0D4D8) + 400.0f + D_86A0D4E0, (__cosf(D_86A0D4DC) * D_86A0D4D8) + D_86A0D4E4, 0.0f, D_86A0D4E0, D_86A0D4E4, roll);
    return 1;
}

extern void Vec3f_CalculateDistanceAngles(void *, void *, s32 *, s16 *, s16 *); // PORT: void * where the definition takes a pointer
s32 func_86A000DC(s32 arg0, SceneDirectionalLight *arg1) {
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

s32 func_86A00144(s32 arg0, SceneDirectionalLight *arg1) {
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

// PORT: func_87F02684 is declared in port_types.h
extern void func_87F02328(void);
extern unk_D_86A443F0 D_86A0D924;
// Both allocators scan all 198 records and test active at offset 0x1C.
extern StagePoolResetRecord D_86A41490[198];

// Clears stage pools, restores the complete default state, and applies context flags.
void StageState_ResetPoolsAndDefaults(void) {
    s32 *word;
    s32 i;

    for (word = (s32 *)D_86A45AD0; word < (s32 *)(D_86A45AD0 + 0x44C); word++) {
        *word = 0;
    }
    for (word = (s32 *)D_86A45F20; word < (s32 *)(D_86A45F20 + 0x550); word++) {
        *word = 0;
    }
    for (i = 0; i < 198; i++) {
        *(s32 *)((u8 *)D_86A41490 + i * 0x20 + 0x1C) = 0;
    }
    func_87F02684(&D_86A11190);
    func_87F02684(&D_86A1AAD0);
    func_87F02684(&D_86A2DD40);
    func_87F02684(&D_86A40FA0);
    func_87F02684(&D_86A104F0);
    func_87F02684(&D_86A0FEA0);
    func_87F02684(&D_86A10B38);
    D_86A443F0 = D_86A0D924;
    D_86A443F0.unk_0000 = D_86A0F8E4 * 60;
    switch ((D_86A46548->session->unk_2181)) {
        case 0:
            *(s32 *)D_86A443F0.unk_01B0 = 0;
            break;
        case 1:
            *(s32 *)D_86A443F0.unk_01B0 = 1;
            break;
        case 2:
            *(s32 *)D_86A443F0.unk_01B0 = 2;
            break;
        case 3:
            *(s32 *)D_86A443F0.unk_01B0 = 3;
            break;
    }
    if (((D_86A46548->session->unk_2182) & 1) && ((D_86A46548->session->unk_2182) & 2) &&
        ((D_86A46548->session->unk_2182) & 4) && ((D_86A46548->session->unk_2182) & 8)) {
        *(s32 *)(D_86A443F0.unk_01B0 + 4) = 1;
        *(s32 *)D_86A443F0.unk_01B0 = 1;
    } else {
        *(s32 *)(D_86A443F0.unk_01B0 + 4) = 0;
    }
    func_87F02328();
}

extern void Audio_FadeOutMusic(s32);
extern void Audio_PlayDefaultSound(u16);
extern s32 ModelAnim_GetFrame(u8 *);
extern s32 ModelAnim_SetAnimation(u8 *, s32);
void func_86A003A8(void) {
    u8 *model;

    // FAKE: same-line statement and loop head order the address setup; diff score 215 without it.
    model = (u8 *)&D_86A42D70[12]; do {
        ModelAnim_SetAnimation(model, 11);
        if (ModelAnim_GetFrame(model) > 0) {
            ModelAnim_SetFrame(model, 0);
            ModelAnim_SetSpeed(model, 98304); // 1.5 times the 0x10000 speed passed elsewhere
        }
        model += sizeof(S1_unk_D_86002F58_004_000);
    } while (model != (u8 *)&D_86A443F0);
    D_86A0D4D4 = 0;
    switch (func_87F08208(&D_86A0F8E8)) {
        case 1:
            StageContext_SetClearColor(0xFFFF);
            StageFade_StartFromTransparent(20);
            D_86A46548->state = 2;
            Audio_FadeOutMusic(40);
            Audio_PlayDefaultSound(53003);
            D_86A0D4D0 = 0;
            break;
        case 2:
            func_86A01480(0);
            Audio_PlayCue(3);
            D_86A0D4D0 = 1;
            break;
    }
}

void func_86A004AC(void) {
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *D_86A464E0[10]; extern void *D_86A46510[4]; extern u8 *D_86A46520[10];
extern u8 *D_86A464D8; extern void *D_86A464DC; extern u8 *D_86A46508;
extern void func_87F00688();
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
extern Color_RGBA8_u32 D_86A464C0[6];
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void Save_EnsureBankLoaded(s32);
extern void func_8005493C(u16 *);
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern void func_87F024CC(void);
extern void func_87F00030(void);
// PORT: func_87F0252C is declared in port_types.h
// PORT: func_87F024F4 is declared in port_types.h
extern Gfx *func_87F08E3C(void *arg0, s32 arg1);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
extern ColorAdjustment func_87F0AD50(void *, s32, s32); // PORT: returns the struct (was its hidden result pointer)
extern void *ModelLibrary_BuildTintedModel(void *, s32, s32, ColorAdjustment);
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
extern void GeoNode_SetCallback(u8 *, void *, void *); // PORT: void * where the definition takes a pointer
extern Gfx *func_87F08DF8(void *arg0, f32 arg1, f32 arg2, s32 arg3);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
s32 func_86A01EF0(s32, S1_unk_D_86002F58_004_000 *);
extern u8 D_86A0F184[], D_86A0D4F8[], D_86A0D52C[];
extern void *D_86A0FD0C, *D_86A0FD10, *D_86A0FD14, *D_86A0FD18, *D_86A0FD1C, *D_86A0FD20, *D_86A0FD24, *D_86A0FD28, *D_86A0FD2C, *D_86A0FD30;
extern S1_unk_D_86002F58_004_000 D_86A0FD38;
extern struct MinigameFxPool D_86A41460; // PORT: effect pool (func_87F03BB0), host-sized
#define MDL2 (&D_86A42D70[0])
#define MDL (&D_86A42D70[8])
extern MinigamePlayerBadgePool D_86A46578; // PORT: the four player badges (func_87F029B8)

// PORT: "More Delibird presents" (hippodrome-utils MORE_DELIBIRD_DELIVERY_ITEMS.md): five presents whose models are in the
// ROM but which no version of the game loads (kinds 9-13), with other odds, points and weights for the rest. sMoreItems is
// read when the mini-game starts; off, sDelibirdItems is the ROM's table and the retail roll runs.
typedef struct {
    s32 kind;
    s32 chance; // out of 100
    s32 points;
    f32 weight;
    f32 width; // the picture's size in model units / 75, as the ROM's rows; 0 = the ROM's row has it
    f32 height;
} DelibirdMoreItem;

static const DelibirdMoreItem sMoreItemTable[] = {
    { 0, 1, 1000, 1.0f, 0.0f, 0.0f },    // diamond ring
    { 1, 10, 600, 3.0f, 0.0f, 0.0f },    // grand piano
    { 9, 10, 500, 2.0f, 3.23f, 3.28f },  // computer (model 0xAD)
    { 10, 3, 400, 3.0f, 2.80f, 3.28f },  // Christmas tree (0xAC)
    { 2, 5, 350, 3.0f, 0.0f, 0.0f },     // Snorlax
    { 8, 4, 300, 1.5f, 0.0f, 0.0f },     // GameCube
    { 3, 8, 250, 2.0f, 0.0f, 0.0f },     // Nintendo 64
    { 11, 9, 200, 2.0f, 2.67f, 3.43f },  // bat, glove and baseball (0xAB)
    { 7, 7, 150, 1.0f, 0.0f, 0.0f },     // Game Boy Advance
    { 4, 14, 100, 1.0f, 0.0f, 0.0f },    // Game Boy
    { 5, 5, 50, 1.0f, 0.0f, 0.0f },      // stocking
    { 12, 2, 30, 0.5f, 1.23f, 1.80f },   // trainer doll (0xB6)
    { 6, 20, 20, 0.5f, 0.0f, 0.0f },     // pink candy
    { 13, 2, 10, 1.0f, 1.36f, 1.60f },   // food can (0xB2)
};
#define MORE_ITEM_COUNT ((s32)(sizeof(sMoreItemTable) / sizeof(sMoreItemTable[0])))
static Fragment60QueueEntry sDelibirdItems[14];
static s32 sMoreItems;
static const s32 sMoreItemModelIds[5] = { 0xAD, 0xAC, 0xAB, 0xB6, 0xB2 }; // kinds 9-13
static void *sMoreItemModels[5];

extern int Port_Enh_MoreDelibirdPresentsEnabled(void); // PORT: enhancements.h
static void Delibird_SetUpItems(void) {
    s32 i;

    sMoreItems = Port_Enh_MoreDelibirdPresentsEnabled();
    for (i = 0; i < 9; i++) {
        sDelibirdItems[i] = D_86A0D560[i];
    }
    if (!sMoreItems) {
        return;
    }
    for (i = 0; i < 5; i++) {
        ModelLibrary_Load(sMoreItemModelIds[i]); // loads the model's file
    }
    for (i = 0; i < MORE_ITEM_COUNT; i++) {
        const DelibirdMoreItem *more = &sMoreItemTable[i];
        Fragment60QueueEntry *entry = &sDelibirdItems[more->kind];

        entry->unk_00 = more->points;
        entry->cost = 1;
        entry->unk_08 = more->weight;
        if (more->width != 0.0f) {
            entry->width = more->width;
            entry->height = more->height;
        }
    }
}

// The kind for a roll of 0-99 with the table above.
static s32 Delibird_RollMoreItems(s32 roll) {
    s32 i;

    for (i = 0; i < MORE_ITEM_COUNT - 1; i++) {
        roll -= sMoreItemTable[i].chance;
        if (roll < 0) {
            break;
        }
    }
    return sMoreItemTable[i].kind;
}

// The present's box when it is unloaded or spilled: the computer and the tree take the piano's and Snorlax's big one.
static s32 Delibird_BoxKind(s32 kind) {
    if (kind == 9 || kind == 10) {
        return 1;
    }
    return kind > 8 ? 3 : kind;
}

extern int Port_Enh_DelibirdGbaEnabled(void);      // PORT: enhancements.h
extern int Port_Enh_DelibirdGameCubeEnabled(void); // PORT: enhancements.h
void func_86A004B4(void) {
    u8 pad[4]; // FAKE
    s32 pad2; // FAKE
    static MinigameModelSlot *D_86A465BC;
    s32 i;
    void *state;
    u16 sp68[2];
    ColorAdjustment sp64;
    u8 *model;
    f32 scale;
    MinigameModelSlot *obj;

    if (Display_GetRefreshRate() == 60) {
        D_86A0F8E0 = 1;
        D_86A0F8E4 = 30;
        D_86A45AC8 = 19.349998f;
        D_86A45ACC = 11.849999f;
    } else {
        D_86A0F8E0 = 0;
        D_86A0F8E4 = 25;
        D_86A45AC8 = 20.099998f;
        D_86A45ACC = 11.099999f;
    }
    Save_EnsureBankLoaded(3);
    func_8005493C(sp68);
    // PORT: the Game Boy Advance (kind 7) falls in place of the Game Boy (kind 4), and the GameCube (kind 8) in place of
    // the Nintendo 64 (kind 3). Only data downloaded in the Japanese Mobile Stadium set these save bits
    // (pokestadiumgs 585D0.c func_jp_80058810); the launcher's Aesthetics options turn the two on without it.
    if ((sp68[0] & 1) || Port_Enh_DelibirdGbaEnabled()) {
        D_86A45AC0 = 1;
    } else {
        D_86A45AC0 = 0;
    }
    if ((sp68[0] & 2) || Port_Enh_DelibirdGameCubeEnabled()) {
        D_86A45AC4 = 1;
    } else {
        D_86A45AC4 = 0;
    }
    func_87F0C650(&D_86A46548->fade);
    if ((D_86A46548->session->unk_2180) == 4) {
        func_87F0C694(&D_86A46548->fade, 20);
    }
    state = MainPool_AllocState(main_pool_get_available(), 0);
    D_86A46548->geo = process_geo_layout(state, D_86A0F184);
    D_86A0FD00 = ModelLibrary_BuildFirstModel(state, 0x67);
    D_86A0FD04 = ModelLibrary_BuildFirstModel(state, 0x52);
    D_86A104E8 = process_geo_layout(state, D_86A0D4F8);
    D_86A11180 = process_geo_layout(state, D_86A0D52C);
    D_86A0FD08 = ModelLibrary_BuildFirstModel(state, 0x5C);
    D_86A0FD0C = ModelLibrary_BuildFirstModel(state, 0x60);
    D_86A0FD10 = ModelLibrary_BuildFirstModel(state, 0xAF);
    D_86A0FD14 = ModelLibrary_BuildFirstModel(state, 0xB0);
    D_86A0FD18 = ModelLibrary_BuildFirstModel(state, 0xB5);
    D_86A0FD1C = ModelLibrary_BuildFirstModel(state, 0xA9);
    D_86A0FD20 = ModelLibrary_BuildFirstModel(state, 0xB4);
    D_86A0FD24 = ModelLibrary_BuildFirstModel(state, 0xAE);
    D_86A0FD28 = ModelLibrary_BuildFirstModel(state, 0xB8);
    D_86A0FD2C = ModelLibrary_BuildFirstModel(state, 0xB1);
    D_86A0FD30 = ModelLibrary_BuildFirstModel(state, 0xAA);
    if (sMoreItems) { // PORT: more Delibird presents
        for (i = 0; i < 5; i++) {
            sMoreItemModels[i] = ModelLibrary_BuildFirstModel(state, sMoreItemModelIds[i]);
        }
    }
    D_86A0FB54[0] = ModelLibrary_BuildFirstModel(state, 0x94);
    D_86A0FCFC = ModelLibrary_BuildFirstModel(state, 0x93);
    MainPool_FinalizeAllocation(state);
    ModelRenderer_InitDisplayRoots();
    func_87F024CC();
func_87F01870(D_86A46548->session);
func_87F01F34(D_86A46548->session);
    func_87F00030();
    GeoNode_CreateContainer(0, D_86A0F880);
    GeoNode_CreateContainer(0, D_86A0F898);
    func_87F0252C(D_86A0F880, &D_86A0F9B0, D_86A0F9C8, 1);
    func_87F0252C(D_86A0F898, &D_86A0FB58, D_86A0FB70, 1);
    obj = func_87F025B8(&D_86A0F9B0, 0);
    scale = 0.11111111f;
    D_86A465BC = obj;
    obj->model.unk_030.x = scale;
    obj->model.unk_030.y = scale;
    obj->model.unk_030.z = scale;
    obj->model.unk_024.z = 0.0f;
    obj->model.unk_024.y = 0.0f;
    obj->model.unk_024.x = 0.0f;
    ModelRenderer_ClearDisplayObject(&obj->model);
    Model_InitDisplayObject((u8 *)&D_86A465BC->model, 0, -1, D_86A0FB54[0]);
    D_86A0FD38 = D_86A465BC->model;
    D_86A465BC = obj = func_87F025B8(&D_86A0FB58, 0);
    obj->model.unk_030.x = scale;
    obj->model.unk_030.y = scale;
    obj->model.unk_030.z = scale;
    obj->model.unk_024.z = 0.0f;
    obj->model.unk_024.y = 0.0f;
    obj->model.unk_024.x = 0.0f;
    ModelRenderer_ClearDisplayObject(&obj->model);
    Model_InitDisplayObject((u8 *)&D_86A465BC->model, 0, -1, D_86A0FCFC);
    func_87F024F4(&D_86A11190, D_86A111A8, 0x63);
    func_87F024F4(&D_86A1AAD0, D_86A1AAE8, 0xC6);
    func_87F024F4(&D_86A2DD40, D_86A2DD58, 0xC6);
    func_87F024F4(&D_86A40FA0, D_86A40FB8, 3);
    GeoNode_CreateContainer(0, D_86A0F8C8);
    func_87F0252C(D_86A0F8C8, &D_86A10B38, D_86A10B50, 4);
    func_87F03BB0(&D_86A41460, 0x63);
    ResourceManager_LoadTextureFile(0x17D);
    ResourceManager_LoadTextureFile(0x17C);
    ResourceManager_LoadTextureFile(0x1B2);
    ResourceManager_LoadTextureFile(0x1AD);
    ResourceManager_LoadTextureFile(0x1AE);
    ResourceManager_LoadTextureFile(0x178);
    ResourceManager_LoadTextureFile(0x18E);
    ResourceManager_LoadTextureFile(0x179);
    ResourceManager_LoadTextureFile(0x194);
    D_86A46470[0] = (u8 *)ResourceManager_GetTexture(0x1B2, 6);
    D_86A46470[1] = (u8 *)ResourceManager_GetTexture(0x1B2, 7);
    D_86A46470[2] = (u8 *)ResourceManager_GetTexture(0x1B2, 8);
    D_86A46470[3] = (u8 *)ResourceManager_GetTexture(0x1B2, 9);
    D_86A46480[0] = (u8 *)ResourceManager_GetTexture(0x1B2, 2);
    D_86A46480[1] = (u8 *)ResourceManager_GetTexture(0x1B2, 3);
    D_86A46480[2] = (u8 *)ResourceManager_GetTexture(0x1B2, 4);
    D_86A46480[3] = (u8 *)ResourceManager_GetTexture(0x1B2, 5);
    D_86A46490[0] = (u8 *)ResourceManager_GetTexture(0x1AD, 0);
    D_86A46490[1] = (u8 *)ResourceManager_GetTexture(0x1AD, 1);
    D_86A46490[2] = (u8 *)ResourceManager_GetTexture(0x1AD, 2);
    D_86A46490[3] = (u8 *)ResourceManager_GetTexture(0x1AD, 3);
    D_86A46490[4] = (u8 *)ResourceManager_GetTexture(0x1AD, 4);
    D_86A46490[5] = (u8 *)ResourceManager_GetTexture(0x1AD, 5);
    D_86A46490[6] = (u8 *)ResourceManager_GetTexture(0x1AD, 6);
    D_86A46490[7] = (u8 *)ResourceManager_GetTexture(0x1AD, 7);
    D_86A46490[8] = (u8 *)ResourceManager_GetTexture(0x1AD, 8);
    D_86A46490[9] = (u8 *)ResourceManager_GetTexture(0x1AD, 9);
    D_86A464B8 = (u8 *)ResourceManager_GetTexture(0x1AE, 1);
    D_86A464D8 = (u8 *)ResourceManager_GetTexture(0x178, 0);
    D_86A464DC = ResourceManager_GetTexture(0x17D, 0);
    D_86A464E0[0] = (u8 *)ResourceManager_GetTexture(0x17C, 0);
    D_86A464E0[1] = (u8 *)ResourceManager_GetTexture(0x17C, 1);
    D_86A464E0[2] = (u8 *)ResourceManager_GetTexture(0x17C, 2);
    D_86A464E0[3] = (u8 *)ResourceManager_GetTexture(0x17C, 3);
    D_86A464E0[4] = (u8 *)ResourceManager_GetTexture(0x17C, 4);
    D_86A464E0[5] = (u8 *)ResourceManager_GetTexture(0x17C, 5);
    D_86A464E0[6] = (u8 *)ResourceManager_GetTexture(0x17C, 6);
    D_86A464E0[7] = (u8 *)ResourceManager_GetTexture(0x17C, 7);
    D_86A464E0[8] = (u8 *)ResourceManager_GetTexture(0x17C, 8);
    D_86A464E0[9] = (u8 *)ResourceManager_GetTexture(0x17C, 9);
    D_86A46508 = (u8 *)ResourceManager_GetTexture(0x18E, 0);
    D_86A46510[0] = ResourceManager_GetTexture(0x179, 0);
    D_86A46510[1] = ResourceManager_GetTexture(0x179, 1);
    D_86A46510[2] = ResourceManager_GetTexture(0x179, 2);
    D_86A46510[3] = ResourceManager_GetTexture(0x179, 3);
    D_86A46520[0] = (u8 *)ResourceManager_GetTexture(0x194, 0);
    D_86A46520[1] = (u8 *)ResourceManager_GetTexture(0x194, 1);
    D_86A46520[2] = (u8 *)ResourceManager_GetTexture(0x194, 2);
    D_86A46520[3] = (u8 *)ResourceManager_GetTexture(0x194, 3);
    D_86A46520[4] = (u8 *)ResourceManager_GetTexture(0x194, 4);
    D_86A46520[5] = (u8 *)ResourceManager_GetTexture(0x194, 5);
    D_86A46520[6] = (u8 *)ResourceManager_GetTexture(0x194, 6);
    D_86A46520[7] = (u8 *)ResourceManager_GetTexture(0x194, 7);
    D_86A46520[8] = (u8 *)ResourceManager_GetTexture(0x194, 8);
    D_86A46520[9] = (u8 *)ResourceManager_GetTexture(0x194, 9);
    ResourceManager_LoadTextureFile(0x17B);
    D_86A11188 = (u8 *)ResourceManager_GetTexture(0x17B, 0);
    D_86A11184 = func_87F08E3C(D_86A11188, 0x0F000000);
    D_86A464C0[0].rgba = 0xB43C3CFF;
    D_86A464C0[1].rgba = 0xB48C28FF;
    D_86A464C0[2].rgba = 0x28A028FF;
    D_86A464C0[3].rgba = 0x289696FF;
    D_86A464C0[4].rgba = 0x5050C8FF;
    D_86A464C0[5].rgba = 0x963C96FF;
    for (i = 0; i < 4; i++) {
        ModelLibrary_Load(0x7F);
        state = MainPool_AllocState(main_pool_get_available(), 0);
        sp64 = func_87F0AD50(D_86A46548->session, 9, i);
        D_86A42D50[i] = ModelLibrary_BuildTintedModel(state, 0x7F, 0, sp64);
        D_86A42D60[i] = ModelLibrary_BuildTintedModel(state, 0x7F, 1, sp64);
        MainPool_FinalizeAllocation(state);
    }
    scale = 0.06666667f;
    for (i = 0; i < 4; i++) {
        S1_unk_D_86002F58_004_000 *m = &MDL[i];
        ModelRenderer_AttachDisplayObjectTo(m, D_87F15B70);
        func_87F06430(&m->unk_024.x, i);
        m->unk_030.z = scale;
        m->unk_030.y = scale;
        m->unk_030.x = scale;
        m->unk_024.y = 50.0f;
        Model_InitDisplayObject((u8 *)m, 0, -1, D_86A42D50[i]);
        ModelAnim_SetAnimation((u8 *)m, 0);
        ModelAnim_SetFrame((u8 *)m, guRandom() % 24);
        ModelAnim_SetSpeed((u8 *)m, 0x18000);
    }
    for (i = 4; i < 8; i++) {
        S1_unk_D_86002F58_004_000 *m = &MDL[i];
        ModelRenderer_AttachDisplayObjectTo(m, D_87F15B70);
        func_87F06430(&m->unk_024.x, i % 4);
        m->unk_030.z = scale;
        m->unk_030.y = scale;
        m->unk_030.x = scale;
        m->unk_024.y = 50.0f;
        Model_InitDisplayObject((u8 *)m, 0, -1, D_86A42D60[i % 4]);
        ModelAnim_SetAnimation((u8 *)m, 0xB);
        ModelAnim_SetFrame((u8 *)m, 0);
        ModelAnim_SetSpeed((u8 *)m, 0x18000);
    }
    scale = 0.079238094f;
    for (i = 0; i < 8; i++) {
        S1_unk_D_86002F58_004_000 *m = &MDL2[i];
        ModelRenderer_AttachDisplayObject(m);
        GeoNode_SetCallback((u8 *)m, func_86A01EF0, (void *)(intptr_t)i);
        m->unk_030.z = scale;
        m->unk_030.y = scale;
        m->unk_030.x = scale;
    }
    ResourceManager_LoadTextureFile(0x133);
    D_86A104EC = func_87F08DF8(ResourceManager_GetTexture(0x133, 0), 0.0f, 0.0f, 0x0F000000);
    func_87F024F4(&D_86A104F0, D_86A10508, 4);
    GeoNode_CreateContainer(0, D_86A0F8B0);
    func_87F0252C(D_86A0F8B0, &D_86A0FEA0, D_86A0FEB8, 4);
    func_87F029B8(&D_86A46578, (D_86A46548->session->unk_2182));
    for (i = 0; i < 4; i++) {
        MinigamePlayerBadge *badge = &D_86A46578.badges[i];
        badge->anchor = NULL;
        badge->offset.x = 0.0f;
        badge->offset.y = 55.0f;
        badge->offset.z = 0.0f;
        D_86A46578.slots[i].model.unk_030.x = 0.9f;
        D_86A46578.slots[i].model.unk_030.y = 0.9f;
        D_86A46578.slots[i].model.unk_030.z = 0.9f;
        badge->color[0] = 0xFF;
        badge->color[1] = 0xFF;
        badge->color[2] = 0xFF;
        badge->color[3] = 0;
    }
    StageState_ResetPoolsAndDefaults();
    if ((D_86A46548->session->unk_2180) == 4) {
        for (i = 0; i < 8; i++) {
            ModelRenderer_ClearDisplayObject((u8 *)&D_86A42D70[8 + i]);
        }
        for (i = 0; i < 4; i++) {
            Model_InitDisplayObject((u8 *)&MDL2[i], 0, -1, D_86A42D50[i]);
            D_86A46578.badges[i].color[0] = 0xFF;
            D_86A46578.badges[i].color[1] = 0xFF;
            D_86A46578.badges[i].color[2] = 0xFF;
            D_86A46578.badges[i].color[3] = 0xB4;
        }
        model = (u8 *)&D_86A42D70[4];
        for (i = 4; i < 8; i++) {
            Model_InitDisplayObject(model, 0, -1, D_86A42D60[i % 4]);
            model += sizeof(S1_unk_D_86002F58_004_000);
        }
        for (i = 0; i < 4; i++) {
            func_86A0B7F0(i);
        }
        StageFade_StartFromOpaque(20);
        D_86A46548->state = 3;
        func_87F00688();
        D_86A45240 = 0;
        D_86A46548->state = 3;
        func_87F00688();
        Audio_FadeOutMusic(0x28);
    }
}

extern Gfx *D_800D0510;
extern void BgStage_DrawFrame(void);
extern void GfxImage_ClearDepthRectangle(Gfx **, s32, s32, s32, s32);
extern void Geo_RenderRootNode(u8 *);
extern void func_87F022F0(void);
extern void func_87F01D44(void);
void func_86A012D4(void) {
    BgStage_DrawFrame();
    GfxImage_FillCurrent(&D_800D0510, 1);
    GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 0x140, 0xF0);
    if (func_87F00930() == 0) {
        GeoRender_AdvanceFrameCounter();
    }
    Geo_RenderRootNode(D_86A46548->geo);
    func_86A095A0();
    switch (D_86A46548->state) {
    case 0:
    case 1:
    case 2:
        func_87F07FE8(&D_86A0F8E8);
        break;
    case 8:
        if (D_86A0D4D0 != 0) {
            func_87F07FE8(&D_86A0F8E8);
        }
        if (D_86A444C4 != 0) {
            func_86A07334();
        }
        if (D_86A0D4D4 != 0) {
            func_87F022F0();
        }
        break;
    case 4:
        func_86A06E0C();
        break;
    case 5:
        func_86A06E0C();
        func_86A07334();
        break;
    case 6:
        func_86A06E0C();
        func_86A07334();
        func_87F0A5BC(&D_86A0F920);
        break;
    case 7:
        func_86A06E0C();
        func_86A07334();
        func_87F022F0();
        break;
    }
    if (func_87F00930() == 1) {
        func_87F01D44();
    }
    func_87F0C88C(&D_86A46548->fade);
    BgStage_AdvanceFrame();
}

void func_86A01480(s32 arg0) {
    D_86A46548->result = arg0;
    D_86A46548->state = 8;
    D_86A46548->nextState = 9;
    StageContext_SetClearColor((u16)0xFFFF);
    StageFade_StartFromTransparent(0xA);
}

extern void Audio_RequestTempoRamp(u8);

// Advance the countdown and wait for the terminal player states before leaving the stage.
void StageCountdown_UpdateAndCheckExit(void) {
    if (D_86A443F0.unk_0000 <= D_86A0F8E4 * 30) {
        Audio_RequestTempoRamp(8);
    }
    if (D_86A443F0.unk_0000 == D_86A0F8E4 * 3) {
        Audio_PlayDefaultSound(0xCF00);
    }
    if (D_86A443F0.unk_0000 == D_86A0F8E4 * 2) {
        Audio_PlayDefaultSound(0xCF00);
    }
    if (D_86A0F8E4 == D_86A443F0.unk_0000) {
        Audio_PlayDefaultSound(0xCF00);
    }
    if (D_86A443F0.unk_0000 == 0) {
        Audio_PlayDefaultSound(0xCF06);
    }
    if (D_86A443F0.unk_0000 > 0) {
        D_86A443F0.unk_0000--;
        func_86A05DCC();
        func_86A06D04();
        func_86A06D88();
    } else if (D_86A4459C || func_86A04100() ||
               D_86A44414 == 9 || D_86A44418 == 9 ||
               D_86A4441C == 9 || D_86A44420 == 9) {
        func_86A05DCC();
        func_86A06D88();
        if (D_86A443F0.unk_0000-- < -60) {
            D_86A46548->state = 5;
        }
    } else {
        D_86A46548->state = 5;
    }
}

// PORT: func_87F0277C is declared in port_types.h
extern s32 func_87F0C6F4();
#define M(i) ((u8 *)&D_86A42D70[8 + (i)])
void func_86A0167C(void) {
    u8 *model; // FAKE: unused; its stack home puts the loop temps in the target slots (score 10 without it)
    s32 i;
    u8 *ent;

    if (func_87F00930() == 0) {
        func_87F006BC();
    }
    switch (D_86A46548->state) {
    case 0:
        for (i = 0; i < 4; i++) {
            ModelRenderer_ClearDisplayObject((u8 *)&D_86A42D70[i]);
            ent = D_86A46578.badges[i].color;
            ent[0] = 0xFF;
            ent[1] = 0xFF;
            // FAKE: i++/i-- gives i an extra def here so the i * 0x18 temp
            // doesn't take s0 from the model address (score 159 without it).
            i++;
            i--;
            ent[2] = 0xFF;
            ent[3] = 0;
        }
        for (i = 0; i < 4; i++) {
            ModelRenderer_ClearDisplayObject((u8 *)&D_86A42D70[4 + i]);
        }
        for (i = 0; i < 4; i++) {
            ModelAnim_SetAnimation((u8 *)&D_86A42D70[12 + i], 0xB);
            if (ModelAnim_GetFrame((u8 *)&D_86A42D70[12 + i]) > 0) {
                ModelAnim_SetFrame((u8 *)&D_86A42D70[12 + i], 0);
                ModelAnim_SetSpeed((u8 *)&D_86A42D70[12 + i], 0x18000);
            }
        }
        if (StageContext_GetFadeMode() == 0) {
            D_86A46548->state = 1;
        }
        break;
    case 1:
        func_86A003A8();
        break;
    case 2:
        func_86A06E14();
        break;
    case 3:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            if (func_87F006AC() == 1) {
                Audio_PlayDefaultSound(0x2F00);
            }
            if (func_87F006AC() == 2) {
                func_87F0277C(&D_86A0F9B0);
                Audio_PlayDefaultSound(0x2F01);
                Audio_PlayMusic(0x34);
                D_86A46548->state = 4;
            }
            break;
        case 3:
            func_86A01480(0);
            break;
        case 4:
            func_86A01480(1);
            break;
        }
        break;
    case 4:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            StageCountdown_UpdateAndCheckExit();
            break;
        case 3:
            func_86A01480(0);
            break;
        case 4:
            func_86A01480(1);
            break;
        }
        break;
    case 5:
        switch (func_87F01A40()) {
        case 0:
        case 2:
            func_86A07124();
            break;
        case 3:
            func_86A01480(0);
            break;
        case 4:
            func_86A01480(1);
            break;
        }
        break;
    case 6:
        if (Fragment64_UpdateBounceAndConfirm(&D_86A0F920) != 0) {
            if ((D_86A46548->session->unk_2180) == 1) {
                func_86A01480(2);
            } else {
                D_86A46548->state = 7;
            }
        }
        break;
    case 7:
        D_86A0D4D4 = 1;
        switch (func_87F02104()) {
        case 1:
            StageContext_SetClearColor(0);
            D_86A46548->state = 8;
            D_86A46548->nextState = 0;
            StageFade_StartFromTransparent(0xA);
            for (i = 0; i < 4; i++) {
                ModelRenderer_AttachDisplayObjectTo(&D_86A42D70[8 + i], D_87F15B70);
                func_87F06430(&D_86A42D70[8 + i].unk_024.x, i);
                D_86A42D70[8 + i].unk_030.z = 0.06666667f;
                D_86A42D70[8 + i].unk_030.y = 0.06666667f;
                D_86A42D70[8 + i].unk_030.x = 0.06666667f;
                D_86A42D70[8 + i].unk_024.y = 50.0f;
                Model_InitDisplayObject(M(i), 0, -1, D_86A42D50[i]);
                ModelAnim_SetAnimation(M(i), 0);
                ModelAnim_SetFrame(M(i), (s16)(guRandom() % 24));
                ModelAnim_SetSpeed(M(i), 0x18000);
            }
            for (i = 4; i < 8; i++) {
                ModelRenderer_AttachDisplayObjectTo(&D_86A42D70[8 + i], D_87F15B70);
                func_87F06430(&D_86A42D70[8 + i].unk_024.x, i % 4);
                D_86A42D70[8 + i].unk_030.z = 0.06666667f;
                D_86A42D70[8 + i].unk_030.y = 0.06666667f;
                D_86A42D70[8 + i].unk_030.x = 0.06666667f;
                D_86A42D70[8 + i].unk_024.y = 50.0f;
                Model_InitDisplayObject(M(i), 0, -1, D_86A42D60[i % 4]);
                ModelAnim_SetAnimation(M(i), 0xB);
                ModelAnim_SetFrame(M(i), (s16)(guRandom() % 24));
                ModelAnim_SetSpeed(M(i), 0x18000);
            }
            break;
        case 2:
            func_86A01480(0);
            break;
        case 3:
            func_86A01480(1);
            break;
        }
        break;
    case 8:
        i = StageContext_GetFadeMode();
        if (1 == i) {
            D_86A46548->state = D_86A46548->nextState;
            if (D_86A46548->state == 0) {
                StageState_ResetPoolsAndDefaults();
                StageFade_StartFromOpaque(0xA);
            }
        }
        break;
    }
    func_87F0D5B8(&D_86A0F988);
    if (func_87F0C6F4(&D_86A46548->fade) != 0) {
        D_86A46548->result = 3;
        D_86A46548->state = 9;
    }
}

void func_86A01C5C(void) {
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(0xA);
    do {
        Game_ReadInputs();
        func_86A0167C();
        func_86A012D4();
    } while (D_86A46548->state != 9);
}

extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];

s32 func_86A01CC4(s32 arg0, MinigameSession *arg1) {
    void *stage;
    s32 pad; // FAKE: unused stack space; diff score 54 without it.
    s32 flags;

    main_pool_push_state(0x4B414D45);
    D_86A46548 = &D_86A46550;
    D_86A46548->session = arg1;
    D_86A46548->session = arg1;
    if ((D_86A46548->session->unk_2180) == 4) {
        Audio_HandleEngineCommand(0xFFF);
    }
    Gfx_InitDisplayListBuffers(0x20000, 0);
    stage = StageContext_Allocate(0, 0, 2, 1, 2, 1);
    ResourceManager_Init(303);
    func_87F06EAC(111, &D_86A0F8E8, D_86A46548->session);
    func_87F09EBC(&D_86A0F920, D_86A46548->session);
    func_87F0D48C(&D_86A0F988, D_86A46548->session, 0);
    ModelLibrary_Load(103);
    ModelLibrary_Load(82);
    ModelLibrary_Load(92);
    ModelLibrary_Load(96);
    ModelLibrary_Load(175);
    ModelLibrary_Load(176);
    ModelLibrary_Load(181);
    ModelLibrary_Load(169);
    ModelLibrary_Load(180);
    ModelLibrary_Load(174);
    ModelLibrary_Load(184);
    ModelLibrary_Load(177);
    ModelLibrary_Load(170);
    ModelLibrary_Load(148);
    ModelLibrary_Load(147);
    Delibird_SetUpItems(); // PORT: more Delibird presents
    //!bug: flags is never assigned; this ORs whatever the stack slot holds.
    Font_Init(D_86A0F8E8.status | 0x2D | D_86A0F920.status | flags, 0);
    Asset_LoadToSegment(1, D_446E30, D_447D00, 0); // PORT: segment of D_1000000 (0x01000000)
    func_86A004B4();
    StageContext_Activate(stage);
    func_86A01C5C();
    StageContext_Deactivate();
    Cont_ResetInputModes();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x4B414D45);
    func_87F0F480(D_86A46548->session);
    Audio_HandleEngineCommand(0xFFE);
    return D_86A46548->result;
}


extern u16 D_80094904;
extern void Audio_PlaySoundForPlayer(s32, s32, void *);

s32 func_86A01EF0(s32 arg0, S1_unk_D_86002F58_004_000 *arg1) {
    u8 *model;
    u8 *anim;
    s32 player;
    s32 idx;
    s32 pad2; // FAKE
    s32 pad; // FAKE
    s32 frame;

    player = (s32)arg1->unk_000.unk_14; // the player index handed to GeoNode_SetCallback
    if (D_86A2DD30[player] != D_80094904) {
        switch (arg0) {
            case 0:
                break;
            case 2:
                idx = player % 4;
                arg1->unk_024.x = D_86A443F0.position[idx][0];
                arg1->unk_024.z = D_86A443F0.position[idx][1];
                arg1->unk_01E.y = D_86A443F0.unk_0E64[player];
                if (player < 4) {
                    switch (D_86A443F0.unk_0024[player]) {
                        case 0:
                            ModelAnim_SetAnimation((u8 *)&D_86A42D70[player], 0);
                            break;
                        case 1:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 1);
                            if (ModelAnim_GetFrame(model) == 3 || ModelAnim_GetFrame(model) == 7) {
                                if (D_86A443F0.unk_00E8[player] < 4) {
                                    Audio_PlaySoundForPlayer(0x8F0C, (u8)player, D_86A443F0.unk_0E48[player]);
                                }
                            }
                            break;
                        case 2:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 2);
                            if (ModelAnim_GetFrame(model) == 5 || ModelAnim_GetFrame(model) == 10) {
                                if (D_86A443F0.unk_00E8[player] < 4) {
                                    Audio_PlaySoundForPlayer(0x8F0C, (u8)player, D_86A443F0.unk_0E48[player]);
                                }
                            }
                            break;
                        case 3:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 3);
                            if (ModelAnim_GetFrame(model) == 5 || ModelAnim_GetFrame(model) == 14) {
                                if (D_86A443F0.unk_00E8[player] < 4) {
                                    Audio_PlaySoundForPlayer(0x8F0C, (u8)player, D_86A443F0.unk_0E48[player]);
                                }
                            }
                            break;
                        case 4:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 4);
                            if (ModelAnim_GetFrame(model) == 10 || ModelAnim_GetFrame(model) == 23) {
                                if (D_86A443F0.unk_00E8[player] < 4) {
                                    Audio_PlaySoundForPlayer(0x8F0C, (u8)player, D_86A443F0.unk_0E48[player]);
                                }
                            }
                            break;
                        case 5:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 5);
                            if (ModelAnim_GetFrame(model) == 15 || ModelAnim_GetFrame(model) == 35) {
                                if (D_86A443F0.unk_00E8[player] < 4) {
                                    Audio_PlaySoundForPlayer(0x8F0C, (u8)player, D_86A443F0.unk_0E48[player]);
                                }
                            }
                            break;
                        case 6:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 6);
                            if (ModelAnim_IsFinished(model)) {
                                ModelAnim_SetFrame(model, 9);
                            }
                            break;
                        case 7:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 7);
                            if (ModelAnim_IsFinished(model)) {
                                ModelAnim_SetFrame(model, 42);
                            }
                            break;
                        case 8:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 8);
                            if (ModelAnim_IsFinished(model)) {
                                ModelAnim_SetFrame(model, 0);
                            }
                            break;
                        case 9:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 9);
                            if (ModelAnim_IsFinished(model)) {
                                ModelAnim_SetFrame(model, 0);
                            }
                            break;
                        case 10:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 10);
                            if (ModelAnim_IsFinished(model)) {
                                ModelAnim_SetFrame(model, 0);
                            }
                            break;
                    }
                    switch (D_86A443F0.unk_0024[player]) {
                        default:
                            D_86A46578.badges[player].offset.x = D_86A443F0.position[player][0], D_86A46578.badges[player].offset.y = 55.0f;
                            D_86A46578.badges[player].offset.z = D_86A443F0.position[player][1];
                            break;
                        case 6:
                        {
                            MinigamePlayerBadge *a;
                            a = &D_86A46578.badges[player], a->offset.x = D_86A443F0.position[player][0], a->offset.y = D_86A0D7B8[ModelAnim_GetFrame((u8 *)&D_86A42D70[player])] * 0.0792380952380952464 * 100.0 - 16.1542269999999988;
                            a->offset.z = D_86A443F0.position[player][1];
                            break;
                        }
                        case 10:
                            D_86A46578.badges[player].offset.x = D_86A443F0.position[player][0], D_86A46578.badges[player].offset.y = D_86A0D890[ModelAnim_GetFrame((u8 *)&D_86A42D70[player])] * 0.0792380952380952464 * 100.0 - 16.1542269999999988;
                            D_86A46578.badges[player].offset.z = D_86A443F0.position[player][1];
                            break;
                    }
                } else {
                    switch (D_86A443F0.unk_0024[idx]) {
                        case 0:
                            switch (D_86A443F0.unk_00E8[idx]) {
                                case 0: frame = 1; break;
                                case 1: frame = 12; break;
                                case 2: frame = 23; break;
                                case 3: frame = 34; break;
                                case 4: frame = 45; break;
                                case 5: frame = 56; break;
                            }
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 11);
                            if (frame < ModelAnim_GetFrame(model)) {
                                ModelAnim_SetFrame(model, frame - 1);
                            }
                            break;
                        case 1:
                        case 2:
                        case 3:
                        case 4:
                        case 5:
                        case 8:
                            switch (D_86A443F0.unk_00E8[idx]) {
                                case 0: frame = 1; break;
                                case 1: frame = 12; break;
                                case 2: frame = 23; break;
                                case 3: frame = 34; break;
                                case 4:
                                    frame = 45;
                                    Audio_PlaySoundForPlayer(0x8F10, idx & 0xFF, D_86A443F0.unk_0E48[idx]);
                                    break;
                                case 5:
                                    frame = 56;
                                    Audio_PlaySoundForPlayer(0x8F11, idx & 0xFF, D_86A443F0.unk_0E48[idx]);
                                    break;
                            }
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 11);
                            if (frame < ModelAnim_GetFrame(model)) {
                                ModelAnim_SetFrame(model, frame - 1);
                            }
                            break;
                        case 9:
                            switch (D_86A443F0.unk_00E8[idx]) {
                                case 0: frame = 1; break;
                                case 1: frame = 12; break;
                                case 2: frame = 23; break;
                                case 3: frame = 34; break;
                                case 4: frame = 45; break;
                                case 5: frame = 56; break;
                            }
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 11);
                            ModelAnim_SetSpeed(model, -0x19249);
                            if (ModelAnim_GetFrame(model) < frame - 11) {
                                ModelAnim_SetFrame(model, frame - 1);
                            }
                            break;
                        case 6:
                            ModelAnim_SetAnimation((u8 *)&D_86A42D70[player], 13);
                            break;
                        case 7:
                            ModelAnim_SetAnimation((u8 *)&D_86A42D70[player], 14);
                            break;
                        case 10:
                            model = (u8 *)&D_86A42D70[player];
                            ModelAnim_SetAnimation(model, 12);
                            if (ModelAnim_IsFinished(model)) {
                                ModelAnim_SetFrame(model, 0);
                            }
                            break;
                    }
                }
                break;
        }
    }
    D_86A2DD30[player] = D_80094904;
    return 0;
}

void func_86A02A94(void) {
}

extern void *D_87F119DC;
/* PORT: func_87F026E8 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
extern void Audio_PlaySoundForPlayer(s32, s32, void *);


void func_86A02A9C(void) {
    Fragment60ItemUse *use;
    f32 *spot; // the held-item anchor (anchors[1].position) of the player's model
    s32 *word;
    s32 *pk;
    f32 py;
    s32 item;
    s32 flag;
    s32 player;
    s32 center;
    s32 i;
    s32 mode;
    s32 j;
    s32 slot;
    f32 offset;
    s32 index;
    s32 span;
    f32 px;
    f32 pz;
    f32 target;
    f32 temp;
    volatile f32 limit;

    flag = 0;
    use = ((MinigameModelSlot *)D_87F119DC)->data;
    player = use->unk_00;
    center = use->unk_08;
    item = use->unk_04;
    mode = use->unk_0C;
    offset = use->unk_18;
    index = guRandom() % 24;
    px = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
    py = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y;
    pz = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z;
    if (mode == 0) {
        if (offset < pz - 3.0f) {
            target = pz - 3.0f;
        } else if (pz + 3.0f < offset) {
            target = pz + 3.0f;
        } else {
            target = offset;
        }
        limit = pz - 3.0f;
        for (i = 0; i != 4; i++) {
            if (ItemBounds_ContainsPlayerPosition(i, px, target, item) != 0) {
                if (D_86A443F0.unk_0024[i] == 8) {
                    goto done;
                }
                if (D_86A443F0.unk_0024[i] == 0xA) {
                    goto done;
                }
                if (D_86A443F0.unk_00E8[i] + sDelibirdItems[item].cost >= 6) {
                    goto done;
                }
                if (func_86A05AAC(i, px, target) == 0) {
                    goto done;
                }
            }
        }
        if (offset < limit) {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z -= 3.0f;
        } else if (pz + 3.0f < offset) {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z += 3.0f;
        } else {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z = offset;
        }
        if ((py > 0.0f) && ((f64)pz < 133.33333333333331 - (f64)sDelibirdItems[item].height * 11.11111111111111)) {
            if (py > 1.0f) {
                ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y -= 1.0f;
            }
            if (py + 1.0f < 0.0f) {
                ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y += 1.0f;
            } else {
                ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y = 0.0f;
            }
        }
    done:
        for (j = 0, word = (s32 *)((u8 *)D_86A0D638 + index * 0x10); j != 0x10; j += 4) {
            slot = *word;
            if (ItemBounds_ContainsPlayerPosition(slot, px, pz, item) != 0) {
                if (func_86A05AAC(slot, px, pz) != 0) {
                    pk = (s32 *)((u8 *)&D_86A443F0 + slot * 4);
                    if (*(s32 *)((u8 *)pk + 0xE8) + sDelibirdItems[item].cost < 6) {
                        if (*(s32 *)((u8 *)pk + 0x188) == 0) {
                            *(s32 *)((u8 *)pk + 0x24) = 8;
                            *(s32 *)((u8 *)pk + 0x188) = 0x1B;
                            ((MinigameModelSlot *)D_87F119DC)->frames = 0;
                            func_86A0638C(slot, px - D_86A443F0.position[slot][0], pz - D_86A443F0.position[slot][1]);
                            func_86A06400(slot, px - D_86A443F0.position[slot][0], pz - D_86A443F0.position[slot][1]);
                            *(s32 *)(((MinigameModelSlot *)D_87F119DC)->data + 0xC) = 1;
                            *(s32 *)(((MinigameModelSlot *)D_87F119DC)->data) = slot;
                            *(s32 *)((u8 *)pk + 0x16C0) = 0;
                            break;
                        }
                    }
                }
            }
            word++;
        }
    } else {
        if (((MinigameModelSlot *)D_87F119DC)->frames >= 0x1A) {
            flag = 1;
        } else {
            if ((((MinigameModelSlot *)D_87F119DC)->frames >= 9) && (((MinigameModelSlot *)D_87F119DC)->frames < 0x12)) {
                spot = &D_86A42D70[player].anchors[0].position.x + 4; // anchors are 0x10 bytes: the second one's x, y, z
                ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x = spot[0];
                ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y = (f32)((f64)spot[1] - (f64)(D_86A0F278[((MinigameModelSlot *)D_87F119DC)->frames - 9] * 100.0f) * 0.1111111111111111);
                ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z = spot[2];
                temp = (f32)((f64)D_86A0F278[((MinigameModelSlot *)D_87F119DC)->frames - 9] * 0.1111111111111111 * 2);
                ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z = temp;
                ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = temp;
                ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x = temp;
            }
            if (((MinigameModelSlot *)D_87F119DC)->frames == 0xC) {
                ItemQueue_TryPush(player, item);
            }
        }
    }
    if (flag != 0) {
        span = (s32)(sDelibirdItems[item].width * 10.0f + 1.0f) + 8;
        for (i = center - span; i < center + span; i++) {
            *(s32 *)(D_86A45F20 + i * 4) = 0;
        }
        *(s32 *)(((MinigameModelSlot *)D_87F119DC)->data + 0x1C) = 0;
        func_87F026E8(D_87F119D8, D_87F119DC);
        *(s32 *)(D_86A443F0.unk_0198 + 0x10) -= 1;
        switch (D_86A443F0.unk_00E8[player]) {
        case 1:
            Audio_PlaySoundForPlayer(0x8F05, player & 0xFF, D_86A443F0.unk_0E48[player]);
            return;
        case 2:
            Audio_PlaySoundForPlayer(0x8F06, player & 0xFF, D_86A443F0.unk_0E48[player]);
            return;
        case 3:
            Audio_PlaySoundForPlayer(0x8F07, player & 0xFF, D_86A443F0.unk_0E48[player]);
            return;
        case 4:
            Audio_PlaySoundForPlayer(0x8F08, player & 0xFF, D_86A443F0.unk_0E48[player]);
            return;
        case 5:
            Audio_PlaySoundForPlayer(0x8F09, player & 0xFF, D_86A443F0.unk_0E48[player]);
            return;
        }
    } else {
        if (mode == 0) {
            *(f32 *)((u8 *)&D_86A443F0 + D_86A443F0.unk_1680 * 0x14 + 0xEC4) = px;
            *(f32 *)((u8 *)&D_86A443F0 + D_86A443F0.unk_1680 * 0x14 + 0xEC8) = pz;
            *(s32 *)((u8 *)&D_86A443F0 + D_86A443F0.unk_1680 * 0x14 + 0xED4) = item;
            D_86A443F0.unk_1680++;
        }
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
extern void Audio_PlayDefaultSound(u16);
extern void *D_86A0FD10;
extern void *D_86A0FD14;
extern void *D_86A0FD18;
extern void *D_86A0FD1C;
extern void *D_86A0FD20;
extern void *D_86A0FD24;
extern void *D_86A0FD28;
extern void *D_86A0FD2C;
extern void *D_86A0FD30;

// Finds a free stage-pool record, rolls a kind, reserves the column it needs in D_86A45F20,
// then spawns the object together with its animation table entry.


void func_86A03234(void) {
    MinigameModelSlot *obj;
    u8 *anim;
    f32 x;
    s32 center;
    f32 y;
    s32 i;
    s32 kind;
    s32 count;
    s32 roll;
    s32 width;
    s32 idx;

    idx = 0; loop_1:
    if (D_86A41490[idx].active != 0) {
        idx += 1;
        if (idx != 198) {
            goto loop_1;
        }
    }
    roll = guRandom() % 100;
    if (sMoreItems) { // PORT: more Delibird presents
        kind = Delibird_RollMoreItems(roll);
    } else if (roll < 3) {
        kind = 0;
    } else if (roll < 0x10) {
        kind = 1;
    } else if (roll < 0x20) {
        kind = 2;
    } else if (roll < 0x2E) {
        if (D_86A45AC4 != 0) {
            kind = 8;
        } else {
            kind = 3;
        }
    } else if (roll < 0x3E) {
        if (D_86A45AC0 != 0) {
            kind = 7;
        } else {
            kind = 4;
        }
    } else if (roll < 0x50) {
        kind = 5;
    } else {
        kind = 6;
    }
    if (kind == 6) { // PORT: was in the last branch above; both tables allow two candies at most
        count = 0;
        for (i = 0; i < D_86A45A70; i++) {
            if (*(s32 *)(D_86A443F0.unk_0EC4 + i * 0x14 + 0x10) == 6) {
                count++;
            }
        }
        if (count >= 2) {
            return;
        }
    }
    width = (s32)((sDelibirdItems[kind].width * 10.0f) + 1.0f) + 8;
    center = (guRandom() % (0x154 - (width * 2))) + width;
    for (i = center - width; i < center + width; i++) {
        if (((s32 *)D_86A45F20)[i] != 0) {
            return;
        }
    }
    for (i = center - width; i < center + width; i++) {
        ((s32 *)D_86A45F20)[i] = 1;
    }
    obj = func_87F025B8(&D_86A11190, func_86A02A9C);
    if (obj != NULL) {
        x = (f32)(center - 0xAA);
        y = 135.0f;
        *(f32 *)&obj->model.unk_024.x = x;
        *(f32 *)&obj->model.unk_024.y = 5.5555553f;
        *(f32 *)&obj->model.unk_024.z = (f32)((f64)y + 100.0);
        *(u32 *)((u8 *)&D_86A41490[idx] + 4) = kind;
        *(s32 *)((u8 *)&D_86A41490[idx] + 0) = -1;
        *(s32 *)((u8 *)&D_86A41490[idx] + 8) = center;
        *(s32 *)((u8 *)&D_86A41490[idx] + 0xC) = 0;
        *(s32 *)((u8 *)&D_86A41490[idx] + 0x1C) = 1;
        *(f32 *)((u8 *)&D_86A41490[idx] + 0x10) = x;
        *(f32 *)((u8 *)&D_86A41490[idx] + 0x18) = y;
        *(f32 *)((u8 *)&D_86A41490[idx] + 0x14) = 0.0f;
        *(u8 **)&obj->data = (u8 *)&D_86A41490[idx];
        *(s32 *)&obj->frames = 0x1B;
        *(s32 *)((u8 *)&D_86A443F0 + 0x1A8) += 1;
        anim = ((u8 *)&obj->model);
        *(f32 *)&obj->model.unk_030.z = 0.22222222f;
        y = *(f32 *)&obj->model.unk_030.z;
        *(f32 *)&obj->model.unk_030.y = *(f32 *)&obj->model.unk_030.z;
        *(f32 *)&obj->model.unk_030.x = *(f32 *)&obj->model.unk_030.z;
        ModelRenderer_ClearDisplayObject(anim);
        switch (kind) {
        case 0:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD10);
            ModelAnim_SetEventTrack(anim, 0);
            Audio_PlayDefaultSound(0x8F14);
            break;
        case 1:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD14);
            Audio_PlayDefaultSound(0x8F15);
            break;
        case 2:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD18);
            break;
        case 3:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD1C);
            break;
        case 4:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD20);
            break;
        case 5:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD24);
            break;
        case 6:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD28);
            break;
        case 7:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD2C);
            break;
        case 8:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD30);
            break;
        default: // PORT: more Delibird presents
            Model_InitDisplayObject(anim, 0, -1, sMoreItemModels[kind - 9]);
            break;
        }
    }
}

extern void Audio_PlayObjectSound(s32, s32);
void func_86A036F4(void) {
    u8 *use;
    f32 tx;
    f32 cx;
    f32 cy;
    f32 cz;
    s32 flag;
    s32 player;
    s32 kind;
    s32 n;
    f32 ty[1];
    f32 tz[1];
    s32 pad;

    flag = 0;
    use = ((MinigameModelSlot *)D_87F119DC)->data;
    player = *(s32 *)(use + 0);
    kind = *(s32 *)(use + 4);
    tx = *(f32 *)(use + 0x10);
    ty[0] = *(f32 *)(use + 0x14);
    tz[0] = *(f32 *)(use + 0x18);
    cx = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
    cy = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y;
    cz = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z;
    if (tx < cx - 8.0f) {
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x -= 8.0f;
    } else if (cx + 8.0f < tx) {
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += 8.0f;
    } else {
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x = tx;
        if (ty[0] < cy - 8.0f) {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y -= 8.0f;
        } else if (cy + 8.0f < ty[0]) {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y += 8.0f;
        } else {
            ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y = ty[0];
            if (tz[0] < cz - 8.0f) {
                ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z -= 8.0f;
            } else if (cz + 8.0f < tz[0]) {
                ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z += 8.0f;
            } else {
                ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z = tz[0];
            }
        }
    }
    D_86A443F0.unk_01AC++;
    if (tx == ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x && ty[0] == ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y &&
        tz[0] == ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z) {
        flag = 1;
    }
    if (flag != 0) {
        *(s32 *)(((MinigameModelSlot *)D_87F119DC)->data + 0x1C) = 0;
        func_87F026E8(D_87F119D8, D_87F119DC);
        D_86A443F0.unk_01AC--;
        n = D_86A443F0.unk_0E18[player]++;
        *(s32 *)((u8 *)&D_86A443F0 + 0x1B8 + player * 0x318 + n * 4) = kind;
        if (n > 0 && *(s32 *)((u8 *)&D_86A443F0 + 0x1B8 + player * 0x318 + (n - 1) * 4) == *(s32 *)((u8 *)&D_86A443F0 + 0x1B8 + player * 0x318 + n * 4)) {
            D_86A443F0.unk_0E28[player]++;
            if (D_86A443F0.unk_0E28[player] >= 5) {
                D_86A443F0.unk_0E28[player] = 4;
            }
            D_86A443F0.unk_00B4[player] += (u32)sDelibirdItems[kind].unk_00 * (D_86A443F0.unk_0E28[player] + 1);
            if (D_86A443F0.unk_00B4[player] >= 100000) {
                D_86A443F0.unk_00B4[player] = 99999;
            }
            switch (D_86A443F0.unk_0E28[player]) {
            case 1:
                Audio_PlaySoundForPlayer(0x8F16, player & 0xFF, D_86A443F0.unk_0E48[player]);
                break;
            case 2:
                Audio_PlaySoundForPlayer(0x8F17, player & 0xFF, D_86A443F0.unk_0E48[player]);
                break;
            case 3:
                Audio_PlaySoundForPlayer(0x8F18, player & 0xFF, D_86A443F0.unk_0E48[player]);
                break;
            case 4:
                Audio_PlaySoundForPlayer(0x8F19, player & 0xFF, D_86A443F0.unk_0E48[player]);
                break;
            }
            D_86A443F0.unk_0E38[player] = 30;
        } else {
            D_86A443F0.unk_0E38[player] = 0;
            D_86A443F0.unk_00B4[player] += sDelibirdItems[kind].unk_00;
            if (D_86A443F0.unk_00B4[player] >= 100000) {
                D_86A443F0.unk_00B4[player] = 99999;
            }
            D_86A443F0.unk_0E28[player] = 0;
            switch (Delibird_BoxKind(kind)) { // PORT: more Delibird presents
            case 0:
                Audio_PlayObjectSound(0x8F00, player & 0xFF);
                break;
            case 1:
            case 2:
                Audio_PlayObjectSound(0x8F04, player & 0xFF);
                break;
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
                Audio_PlayObjectSound(0x8F00, player & 0xFF);
                break;
            }
        }
    }
}


extern void *D_86A0FD0C;
void func_86A03B10(s32 arg0, s32 arg1) {
    s32 pad[2];
    PoolRec86A03B10 *slot;
    MinigameModelSlot *obj;
    s32 i;

    i = 0;
loop:
    if (D_86A41490[i].active != 0) {
        i++;
        if (i != 198) {
            goto loop;
        }
    }
    obj = func_87F025B8(&D_86A1AAD0, func_86A036F4);
    *(f32 *)&obj->model.unk_024.x = D_86A443F4[arg0][0];
    *(f32 *)&obj->model.unk_024.y = 5.5555553f;
    switch (Delibird_BoxKind(arg1)) { // PORT: more Delibird presents
    case 0:
        *(f32 *)&obj->model.unk_024.z = -175.0f;
        break;
    case 1:
    case 2:
        *(f32 *)&obj->model.unk_024.z = -183.33333f;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        *(f32 *)&obj->model.unk_024.z = -175.0f;
        break;
    }
    *(void **)&obj->data = D_86A41490;
    ((PoolRec86A03B10 *)D_86A41490)[i].unk_00 = arg0;
    ((PoolRec86A03B10 *)D_86A41490)[i].unk_04 = arg1;
    ((PoolRec86A03B10 *)D_86A41490)[i].active = 1;
    ((PoolRec86A03B10 *)D_86A41490)[i].unk_10[0] = D_86A0F154[arg0][0] * 0.1111111111111111;
    ((PoolRec86A03B10 *)D_86A41490)[i].unk_10[1] = D_86A0F154[arg0][1] * 0.1111111111111111;
    ((PoolRec86A03B10 *)D_86A41490)[i].unk_10[2] = D_86A0F154[arg0][2] * 0.1111111111111111;
    *(void **)&obj->data = &D_86A41490[i];
    *(f32 *)&obj->model.unk_030.x = 0.11111111f;
    *(f32 *)&obj->model.unk_030.y = 0.11111111f;
    *(f32 *)&obj->model.unk_030.z = 0.11111111f;
    ModelRenderer_ClearDisplayObject(((u8 *)&obj->model));
    switch (Delibird_BoxKind(arg1)) { // PORT: more Delibird presents
    case 0:
        Model_InitDisplayObject(((u8 *)&obj->model), 0, -1, D_86A0FD08);
        break;
    case 1:
    case 2:
        Model_InitDisplayObject(((u8 *)&obj->model), 0, -1, D_86A0FD0C);
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        Model_InitDisplayObject(((u8 *)&obj->model), 0, -1, D_86A0FD08);
        break;
    }
}

/* PORT: func_87F026E8 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
extern void * D_87F119DC;
void func_86A03D0C(void) {
    s32 flag;

    flag = 0;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y += ((MinigameModelSlot *)D_87F119DC)->unk_10.y;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z += ((MinigameModelSlot *)D_87F119DC)->unk_10.z;
    ((MinigameModelSlot *)D_87F119DC)->unk_10.y -= 1.0;
    *(u8 *)&((MinigameModelSlot *)D_87F119DC)->model.materialAlpha -= 7;
    if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.y < -11.11111111111111) {
        flag = 1;
    }
    if (flag != 0) {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void *D_86A0FD0C;
extern f32 D_80087E50[];
extern f32 D_80088E50[];
void func_86A03DDC(f32 x, f32 z, f32 px, f32 pz, s32 kind) {
    MinigameModelSlot *node;
    u16 angle;
    u8 *anim;

    angle = guRandom() % 0xFFFF;
    node = func_87F025B8(&D_86A2DD40, func_86A03D0C);
    if (node != NULL) {
        *(f32 *)&node->model.unk_024.x = x;
        *(f32 *)&node->model.unk_024.y = 1.0f;
        *(f32 *)&node->model.unk_024.z = z;
        *(f32 *)&node->unk_10.x = D_80088E50[angle >> 4] * 4.0f + px;
        *(f32 *)&node->unk_10.y = 8.0f;
        *(f32 *)&node->unk_10.z = D_80087E50[angle >> 4] * 4.0f + pz;
        node->model.materialAlpha = 0xFF;
        *(s32 *)&node->frames = 0;
        *(f32 *)&node->model.unk_030.x = 0.11111111f;
        *(f32 *)&node->model.unk_030.y = 0.11111111f;
        *(f32 *)&node->model.unk_030.z = 0.11111111f;
        anim = ((u8 *)&node->model);
        ModelRenderer_ClearDisplayObject(anim);
        switch (Delibird_BoxKind(kind)) { // PORT: more Delibird presents
        case 0:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD08);
            break;
        case 1:
        case 2:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD0C);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            Model_InitDisplayObject(anim, 0, -1, D_86A0FD08);
            break;
        }
    }
}

// Each 24-byte entry supplies queue cost and collision dimensions.
// func_86A0405C subtracts cost and unk_08 when removing an item.

// Appends an item when both the five-entry queue and its cost budget permit it.
s32 ItemQueue_TryPush(s32 player, s32 item) {
    s32 count;
    s32 head;
    s32 cost;
    Fragment60QueueEntry *entry;

    count = D_86A443F0.queues[player].count;
    head = D_86A443F0.queues[player].head;
    if (count == 5) {
        return 0;
    }

    entry = &sDelibirdItems[item];
    if (D_86A443F0.unk_00E8[player] + (cost = entry->cost) >= 6) {
        return 0;
    }
    D_86A443F0.queues[player].count++;
    if (head + count < 5) {
        head = head + count;
    } else {
        head = head + count - 5;
    }
    D_86A443F0.queues[player].values[head] = item;
    D_86A443F0.unk_00D8[player] = D_86A443F0.unk_00D8[player] + entry->unk_08;
    D_86A443F0.unk_00F8[player] = item;
    D_86A443F0.unk_00E8[player] = D_86A443F0.unk_00E8[player] + cost;
    if (D_86A443F0.unk_00E8[player] == 5) {
        func_86A0BA80(player);
    }
    return 1;
}

s32 func_86A0405C(s32 arg0) {
    s32 count;
    s32 index;
    s32 value;

    index = D_86A443F0.queues[arg0].head;
    count = D_86A443F0.queues[arg0].count;
    if (count == 0) {
        return -1;
    }
    D_86A443F0.queues[arg0].count = count - 1;
    value = D_86A443F0.queues[arg0].values[index++];
    if (index < 5) {
        D_86A443F0.queues[arg0].head = index;
    } else {
        D_86A443F0.queues[arg0].head = 0;
    }
    D_86A443F0.unk_00E8[arg0] -= sDelibirdItems[value].cost;
    D_86A443F0.unk_00D8[arg0] -= sDelibirdItems[value].unk_08;
    return value;
}


s32 func_86A04100(void) {
    s32 count = 0;
    s32 i;
    s32 j;

    if (D_86A414AC != 0) {
        if (D_86A4149C != 0) {
            count++;
        }
    }
    if (D_86A414CC != 0) {
        if (D_86A414BC != 0) {
            count++;
        }
    }
    for (i = 0; i < 49; i++) {
        for (j = 0; j < 4; j++) {
            if (((*(s32 *)(D_86A414D0 + i * 0x80 + j * 0x20 + 0x1C)) != 0) &&
                ((*(s32 *)(D_86A414D0 + i * 0x80 + j * 0x20 + 0xC)) != 0)) {
                count++;
            }
        }
    }
    return count;
}


void func_86A041D8(void) {
    extern s32 D_86A0EFF4[4], D_86A452B0;
    extern u8 D_86A45274[], D_86A45278[], D_86A4527C[], D_86A45280[];
    s32 pad[2]; // FAKE: retains unused frame space.
    s32 mask;
    s32 gone = 0;
    s32 i;

    s32 trail_index;
    s32 offset;
    s32 count;
    s32 item;
    f32 x;
    f32 z;
    f32 dx;
    f32 dz;
    f32 distance;
    f32 velocity;
    f32 scaled;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z -= 5.0;
    x = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
    z = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z;
    mask = func_86A05344(x, z);
    for (i = 0; i < 4; i++) {
        if ((D_86A0EFF4[i] & mask) && ((s32 *)D_86A443F0.unk_0198)[i] == 0 &&
            D_86A443F0.unk_0024[i] != 9 && D_86A443F0.unk_0024[i] != 8) {
            dz = D_86A443F0.position[i][1] - z;
            dx = D_86A443F0.position[i][0] - x;

            distance = sqrtf(dz * dz + dx * dx);
            if (distance < 0.01) distance = 0.01f;
            velocity = ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
            scaled = dx * velocity;
            scaled /= distance;
            scaled /= 10.0f;
            D_86A443F0.unk_0044[i][0] = scaled;
            D_86A443F0.unk_0044[i][0] += velocity * 0.5f;
            D_86A443F0.unk_0044[i][1] = (((MinigameModelSlot *)D_87F119DC)->unk_10.x * (dz = D_86A443F0.position[i][1] - z)) / distance / 10.0f;
            ((s16 *)D_86A443F0.unk_0E7C)[i] = 0;
            D_86A443F0.unk_0024[i] = 10;
            count = 0;
            while ((item = func_86A0405C(i)) != -1) {
                func_86A03DDC(D_86A443F0.position[i][0], D_86A443F0.position[i][1], D_86A443F0.unk_0044[i][0], D_86A443F0.unk_0044[i][1], item);
                count++;
            }
            if (count) Audio_PlaySoundForPlayer(0x8F03, (u8)i, D_86A443F0.unk_0E48[i]);
            else Audio_PlaySoundForPlayer(0x8F02, (u8)i, D_86A443F0.unk_0E48[i]);
            D_86A443F0.unk_0188[i] = 37;
            ((s32 *)D_86A443F0.unk_0198)[i] = 10;
        }
    }
    for (i = 0; i < 4; i++) {
        if (D_86A443F0.unk_0024[i] != 10 && D_86A443F0.unk_0024[i] != 8 && D_86A443F0.unk_0024[i] != 9 &&
            ItemBounds_ContainsRotatedOffset(i, x, z) && D_86A443F0.unk_0188[i] == 0) {
            Audio_PlaySoundForPlayer(0x8F01, (u8)i, D_86A443F0.unk_0E48[i]);
            D_86A443F0.unk_0188[i] = (s32)((MinigameModelSlot *)D_87F119DC)->unk_10.x;
            if (D_86A443F0.unk_0188[i] < 0) D_86A443F0.unk_0188[i] = -D_86A443F0.unk_0188[i];
            D_86A443F0.unk_0044[i][0] = 0.0f;
            D_86A443F0.unk_0044[i][1] = 0.0f;
            if (z < D_86A443F0.position[i][1]) {
                if (((MinigameModelSlot *)D_87F119DC)->unk_10.x > 0.0f) ((s16 *)D_86A443F0.unk_0E7C)[i] = -1;
                else ((s16 *)D_86A443F0.unk_0E7C)[i] = 1;
            } else {
                if (((MinigameModelSlot *)D_87F119DC)->unk_10.x > 0.0f) ((s16 *)D_86A443F0.unk_0E7C)[i] = 1;
                else ((s16 *)D_86A443F0.unk_0E7C)[i] = -1;
            }
        }
    }
    if (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x < -270.0f || ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x > 270.0f) gone = 1;
    if (gone) {
        (*(s32 *)D_86A443F0.unk_0E60)--;
        ((s32 *)D_86A45AD0)[((MinigameModelSlot *)D_87F119DC)->dataIndex] = 0;
        func_87F026E8(D_87F119D8, D_87F119DC);
    } else {
        D_86A443F0.unk_0E84[D_86A443F0.unk_0EC0][0] = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x;
        D_86A443F0.unk_0E84[D_86A443F0.unk_0EC0][1] = ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z;
        D_86A443F0.unk_0E84[D_86A443F0.unk_0EC0][2] = ((MinigameModelSlot *)D_87F119DC)->unk_10.x;
        D_86A443F0.unk_0E84[D_86A443F0.unk_0EC0][3] = ((MinigameModelSlot *)D_87F119DC)->unk_10.z;
        D_86A443F0.unk_0EC0++;
    }
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z += 5.0;
}

extern unk_D_86A443F0 D_86A443F0;
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c


void func_86A046A4(void) {
    u8 *sp1C;
    s32 sp30;
    s32 sp2C;
    MinigameModelSlot *sp28;

    sp2C = ((guRandom() % 97) + (guRandom() % 97)) % 2;
    // FAKE: dead statement. The three guRandom() calls make ugen reserve a second
    // call-save temp slot at sp+0x20 (never referenced) and grow the frame to 0x38.
    // Without it the frame stays 0x30 and two words differ (plain score 290).
    if (0) {
        D_86A0F8E0 = ((guRandom() % 97) + (guRandom() % 97) + (guRandom() % 97)) % 2;
    }
    if ((guRandom() % 97) >= 0x3D) {
        return;
    }
    switch (*(s32 *)(D_86A443F0.unk_01B0)) {
    case 0:
        if (*(s32 *)(D_86A443F0.unk_0E60) >= 2) {
            return;
        }
        break;
    case 1:
        if (*(s32 *)(D_86A443F0.unk_01B0 + 4) != 0) {
            if (*(s32 *)(D_86A443F0.unk_0E60) >= 3) {
                return;
            }
        } else {
            if (*(s32 *)(D_86A443F0.unk_0E60) >= 2) {
                return;
            }
        }
        break;
    case 2:
    case 3:
        if (*(s32 *)(D_86A443F0.unk_0E60) >= 3) {
            return;
        }
        break;
    }
    sp30 = guRandom() % 4;
    if (*(s32 *)(D_86A45AD0 + sp30 * 4) != 0) {
        return;
    }
    switch (func_86A04C04(sp30)) {
    case 0:
        sp2C = 0;
        break;
    case 1:
        sp2C = 1;
        break;
    case 2:
        return;
    }
    sp28 = func_87F025B8(&D_86A40FA0, func_86A041D8);
    if (sp28 == NULL) {
        return;
    }
    *(s32 *)(D_86A45AD0 + sp30 * 4) = 1;
    *(f32 *)&sp28->model.unk_024.z = D_86A0F29C[sp30];
    *(s32 *)&sp28->data = sp30;
    *(f32 *)&sp28->model.unk_024.y = 0.0f;
    if (sp2C != 0) {
        *(f32 *)&sp28->model.unk_024.x = 270.0f;
        if ((guRandom() % 97) >= 0xB) {
            *(f32 *)&sp28->unk_10.x = (f32)(-5 - (guRandom() % 3));
            if (D_86A0F8E0 == 0) {
                *(f32 *)&sp28->unk_10.x = (*(f32 *)&sp28->unk_10.x * 6.0f) / 5.0f;
            }
        } else {
            *(f32 *)&sp28->unk_10.x = (f32)(-8 - (guRandom() % 3));
            if (D_86A0F8E0 == 0) {
                *(f32 *)&sp28->unk_10.x = (*(f32 *)&sp28->unk_10.x * 6.0f) / 5.0f;
            }
        }
    } else {
        *(f32 *)&sp28->model.unk_024.x = -270.0f;
        if ((guRandom() % 97) >= 0xB) {
            *(f32 *)&sp28->unk_10.x = (f32)((guRandom() % 3) + 5);
            if (D_86A0F8E0 == 0) {
                *(f32 *)&sp28->unk_10.x = (*(f32 *)&sp28->unk_10.x * 6.0f) / 5.0f;
            }
        } else {
            *(f32 *)&sp28->unk_10.x = (f32)((guRandom() % 3) + 8);
            if (D_86A0F8E0 == 0) {
                *(f32 *)&sp28->unk_10.x = (*(f32 *)&sp28->unk_10.x * 6.0f) / 5.0f;
            }
        }
    }
    switch (*(s32 *)(D_86A443F0.unk_01B0)) {
    case 0:
        *(f32 *)&sp28->unk_10.x = *(f32 *)&sp28->unk_10.x * 0.8f;
        break;
    case 1:
        *(f32 *)&sp28->unk_10.x = *(f32 *)&sp28->unk_10.x * 0.9f;
        break;
    case 2:
        *(f32 *)&sp28->unk_10.x = *(f32 *)&sp28->unk_10.x;
        break;
    case 3:
        *(f32 *)&sp28->unk_10.x = *(f32 *)&sp28->unk_10.x * 1.2f;
        break;
    }
    *(f32 *)&sp28->model.unk_030.z = 0.6f;
    *(f32 *)&sp28->model.unk_030.y = 0.6f;
    *(f32 *)&sp28->model.unk_030.x = 0.6f;
    *(s32 *)(D_86A443F0.unk_0E60) += 1;
    func_86A0B6F8(*(f32 *)&sp28->model.unk_024.x, *(f32 *)&sp28->model.unk_024.z, *(f32 *)&sp28->unk_10.x);
    sp1C = ((u8 *)&sp28->model);
    *(f32 *)&sp28->model.unk_024.z = (f32)((f64)*(f32 *)&sp28->model.unk_024.z + 5.0);
    ModelRenderer_ClearDisplayObject(sp1C);
    if (sp2C != 0) {
        Model_InitDisplayObject(sp1C, 0, -1, D_86A0FD00);
        ModelAnim_SetAnimation(sp1C, 0);
    } else {
        Model_InitDisplayObject(sp1C, 0, -1, D_86A0FD04);
        ModelAnim_SetAnimation(sp1C, 0);
    }
    *(u8 *)&sp28->model.unk_000.unk_02 |= 8;
}

#define E60(i) (((F60Ent *)((u8 *)&D_86A443F0 + 0xE84))[i])
extern s32 D_86A452B0;
extern f32 D_86A0F2AC, D_86A0F2B0, D_86A0F2B4, D_86A0F2B8;

s32 func_86A04C04(s32 arg0) {
    s32 i;
    f32 a = 300.0f;
    f32 b = 300.00f;
    s32 pad; // FAKE: frame padding
    f32 c = 300.000f;
    f32 d = 300.0000f;

    switch (arg0) {
    case 0:
        for (i = 0; i < D_86A452B0; i++) {
            if ((D_86A0F2B0 - 5.5555553f < E60(i).y) && (E60(i).y < D_86A0F2B0 + 5.5555553f)) {
                a = E60(i).x;
                b = E60(i).z;
                break;
            }
        }
        break;
    case 1:
        for (i = 0; i < D_86A452B0; i++) {
            if ((D_86A0F2AC - 5.5555553f < E60(i).y) && (E60(i).y < D_86A0F2AC + 5.5555553f)) {
                a = E60(i).x;
                b = E60(i).z;
                break;
            }
        }
        for (i = 0; i < D_86A452B0; i++) {
            if ((D_86A0F2B4 - 5.5555553f < E60(i).y) && (E60(i).y < D_86A0F2B4 + 5.5555553f)) {
                c = E60(i).x;
                d = E60(i).z;
                break;
            }
        }
        break;
    case 2:
        for (i = 0; i < D_86A452B0; i++) {
            if ((D_86A0F2B0 - 5.5555553f < E60(i).y) && (E60(i).y < D_86A0F2B0 + 5.5555553f)) {
                a = E60(i).x;
                b = E60(i).z;
                break;
            }
        }
        for (i = 0; i < D_86A452B0; i++) {
            if ((D_86A0F2B8 - 5.5555553f < E60(i).y) && (E60(i).y < D_86A0F2B8 + 5.5555553f)) {
                c = E60(i).x;
                d = E60(i).z;
            }
        }
        break;
    case 3:
        for (i = 0; i < D_86A452B0; i++) {
            if ((D_86A0F2B4 - 5.5555553f < E60(i).y) && (E60(i).y < D_86A0F2B4 + 5.5555553f)) {
                a = E60(i).x;
                b = E60(i).z;
                break;
            }
        }
        break;
    }
    switch (arg0) {
    case 0:
    case 3:
        if (a == 300.00000f) {
            if ((guRandom() % 97 + guRandom() % 97) % 2) { return 1; } return 0;
        }
        if (0.0f < b) {
            return 1;
        }
        return 0;
    case 1:
    case 2:
        if (a == 300.000000f && c == 300.0000000f) {
            if ((guRandom() % 97 + guRandom() % 97) % 2) { return 1; } return 0;
        }
        if (a != 300.00000000f && c == 300.000000000f) {
            if (0.0f < b) {
                return 1;
            }
            return 0;
        }
        if (a == 300.0000000000f && c != 300.00000000000f) {
            if (0.0f < d) {
                return 1;
            }
            return 0;
        }
        if (a == 300.000000000000f || c == 300.0000000000000f) {
            return 0x86A443F0 + i * 20; // PORT: v0, as at the end of this case (never reached: the cases above cover it)
        }
        if (0.0f < b && 0.0f < d) {
            return 1;
        }
        if (b < 0.0f && d < 0.0f) {
            return 0;
        }
        if (0.0f < b && d < 0.0f) {
            if (0.0f < a) {
                return 0;
            }
            if (c < 0.0f) {
                return 1;
            }
            return 2;
        }
        if (0.0f < d && b < 0.0f) {
            if (0.0f < c) {
                return 0;
            }
            if (a < 0.0f) {
                return 1;
            }
            return 2;
        }
        // PORT: v0 is still the second loop's cursor, the N64 address of D_86A443F0 + i * 20 (i = its exit index).
        // func_86A046A4 treats any value but 0, 1 or 2 alike.
        return 0x86A443F0 + i * 20;
    }
    // PORT: v0 unreachable: func_86A046A4 passes guRandom() % 4.
}

void func_86A05334(void) {
}

void func_86A0533C(void) {
}

// PORT: sized: one bit per player (1, 2, 4, 8). Declared unsized, the lifter gave it 4 bytes, so players 1-3 read
// other data and func_86A041D8 never knocked the items off a COM.
extern s32 D_86A0EFF4[4];
// Returns the OR of the D_86A0EFF4 bits for each of the four D_86A443F0.position points
// that lies strictly inside the square of half-width D_86A0F62C around (arg0, arg1).
s32 func_86A05344(f32 arg0, f32 arg1) {
    s32 i;
    f32 x;
    f32 y;
    s32 result = 0;
    f32 half_size = 19.199999f;

    for (i = 0; i != 4; i++) {
        x = D_86A443F0.position[i][0];
        y = D_86A443F0.position[i][1];
        if (x < arg0 + half_size && arg0 - half_size < x && y < arg1 + half_size && arg1 - half_size < y) {
            result |= D_86A0EFF4[i];
        }
    }
    return result;
}

extern s32 D_86A452B0;

// Tests active centers using a square for modes 0-2 and wider bounds for mode 3.
s32 CollisionBounds_ContainsPoint(f32 point_x, f32 point_z) {
    s32 index;
    s8 mode;
    f32 x;
    f32 z;

    for (index = 0; index < D_86A452B0; index++) {
        x = D_86A443F0.unk_16A8[index][0];
        mode = (s8)(D_86A46548->session->unk_2181);
        z = D_86A443F0.unk_16A8[index][1];
        switch (mode) {
        case 0:
        case 1:
        case 2:
            if (point_x < x + 19.199999f && x - 19.199999f < point_x && point_z < z + 19.199999f && z - 19.199999f < point_z) {
                return 1;
            }
            break;
        case 3:
            if (point_x < x + 36.199997f && x - 36.199997f < point_x && point_z < z + 31.199999f && z - 31.199999f < point_z) {
                return 1;
            }
            break;
        }
    }
    return 0;
}

s32 PlayerBounds_ContainsPointExceptPlayer(s32 excluded_player, f32 point_x, f32 point_z) {
    s32 player;
    f32 half_size;
    f32 x;
    f32 z;

    for (player = 0; player < 4; player++) {
        if (player == excluded_player) {
            continue;
        }
        half_size = 31.19999886f;
        x = D_86A443F0.position[player][0];
        z = D_86A443F0.position[player][1];
        if (x - half_size < point_x && point_x < x + half_size &&
            z - half_size < point_z && point_z < z + half_size) {
            return 1;
        }
    }
    return 0;
}

s32 func_86A0585C(f32 arg0, f32 arg1) {
    if (arg1 < -140.0f) {
        return 1;
    }
    return 0;
}

extern Vec2f D_86A0F2D4[6];
extern f32 D_80088E50[];
extern f32 D_80087E50[];

// Tests a point against the player's rotated item offset and squared radius.
s32 ItemBounds_ContainsRotatedOffset(s32 player, f32 point_x, f32 point_z) {
    s32 player_offset;
    f32 z;
    f32 x;
    s32 angle;
    f32 radius;
    f32 dx;
    f32 dz;

    player_offset = player * 4;
    angle = *(s32 *)((u8 *)D_86A444D8 + player_offset);
    x = D_86A0F2D4[angle].x;
    z = D_86A0F2D4[angle].y;
    angle = MathUtil_Atan2s(x, z);
    radius = sqrtf(x * x + z * z);
    angle = (angle + ((s16 *)D_86A443F0.unk_0E6C)[player]) & 0xFFFF;
    angle >>= 4;
    angle *= sizeof(f32);
    dx = -*(f32 *)((u8 *)D_80088E50 + angle) * radius;
    dz = *(f32 *)((u8 *)D_80087E50 + angle) * radius;
    dx = D_86A443F0.position[player][0] + dx - point_x;
    dz = D_86A443F0.position[player][1] + dz - point_z;
    if (dx * dx + dz * dz < *(f32 *)((u8 *)D_86A0F2BC + player_offset)) {
        return 1;
    }
    return 0;
}


// Tests the player's position against the item's bounds around (arg1, arg2).
// The upper vertical extent is zero; the lower extent spans the scaled height.
s32 ItemBounds_ContainsPlayerPosition(s32 arg0, f32 arg1, f32 arg2, s32 arg3) {
    Vec2f upper_extent;
    f32 x;
    f32 z;
    f32 *position;
    Fragment60QueueEntry *entry;
    f32 margin;

    position = D_86A443F0.position[arg0];
    entry = &sDelibirdItems[arg3];
    x = position[0];
    z = position[1];
    margin = D_86A45AC8;
    upper_extent.x = entry->width * 8.333333f * 0.8f + margin;
    upper_extent.y = 0.0f;
    if (x < upper_extent.x + arg1 && arg1 - upper_extent.x < x &&
        z < upper_extent.y + margin + arg2 &&
        (f64)arg2 - (2.0 * (f64)(entry->height * 8.333333f) * (f64)0.8f + margin) < (f64)z) {
        return 1;
    }
    return 0;
}

s32 func_86A05AAC(s32 arg0, f32 arg1, f32 arg2) {
    f32 *pos;
    s16 angle;
    s16 current;
    f32 x;
    f32 z;

    pos = D_86A443F0.position[arg0];
    x = pos[0];
    z = pos[1];
    angle = (MathUtil_Atan2s(arg1 - x, -(arg2 - z)) + 0x3FFF) % 0xFFFF;
    current = D_86A443F0.unk_0E64[arg0];
    if ((current - angle >= 0x2000) || (angle - current < -0x1FFF)) {
        return 0;
    }
    return 1;
}

// Active collision records have a 20-byte stride and select a queue-entry footprint.

// Sums item costs for active footprints containing (point_x, point_z).
s32 ItemBounds_SumCostsAtPoint(f32 point_x, f32 point_z) {
    s32 index;
    s32 total = 0;
    s32 item;
    f32 x;
    f32 z;
    Fragment60QueueEntry *entry;
    f32 upper_z_extent;

    for (index = 0; index < D_86A45A70; index++) {
        x = ((Fragment60CollisionEntry *)D_86A443F0.unk_0EC4)[index].x;
        z = ((Fragment60CollisionEntry *)D_86A443F0.unk_0EC4)[index].z;
        item = ((Fragment60CollisionEntry *)D_86A443F0.unk_0EC4)[index].item;
        entry = &sDelibirdItems[item];
        upper_z_extent = 0.0f;
        if (point_x < (entry->width * 8.333333f * 0.8f + D_86A45ACC) + x && x - (entry->width * 8.333333f * 0.8f + D_86A45ACC) < point_x &&
            point_z < upper_z_extent + D_86A45ACC + z &&
            (f64)z - (2.0 * (f64)(entry->height * 8.333333f) * (f64)0.8f + D_86A45ACC) < (f64)point_z) {
            total += entry->cost;
        }
    }
    return total;
}

// Returns 1 when (point_x, point_z) lies inside any active item footprint.
// The upper edge has zero extent; the lower edge spans the scaled item height.
s32 ItemBounds_AnyContainsPoint(f32 point_x, f32 point_z) {
    s32 index;
    s32 item;
    f32 x;
    f32 z;
    Fragment60QueueEntry *entry;
    f32 upper_z_extent;

    for (index = 0; index < D_86A45A70; index++) {
        x = ((Fragment60CollisionEntry *)D_86A443F0.unk_0EC4)[index].x;
        z = ((Fragment60CollisionEntry *)D_86A443F0.unk_0EC4)[index].z;
        item = ((Fragment60CollisionEntry *)D_86A443F0.unk_0EC4)[index].item;
        entry = &sDelibirdItems[item];
        upper_z_extent = 0.0f;
        if (point_x < (entry->width * 8.333333f * 0.8f + D_86A45ACC) + x && x - (entry->width * 8.333333f * 0.8f + D_86A45ACC) < point_x &&
            point_z < upper_z_extent + D_86A45ACC + z &&
            (f64)z - (2.0 * (f64)(entry->height * 8.333333f) * (f64)0.8f + D_86A45ACC) < (f64)point_z) {
            return 1;
        }
    }
    return 0;
}

/* mkdraft:func_86A05DCC begin */
extern unk_D_86A443F0 D_86A443F0;
void func_86A06A1C(s32 arg0);


void func_86A05DCC(void)
{
  s32 lead;
  f32 x;
  f32 y;
  f32 distance;
  s32 random;
  u8 pad04[4];
  s32 index;
  s32 tmp;
  s32 player;
  f32 zero = 0.0f;
  random = guRandom() % 24;
  for (index = 0; index < 4; index++)
  {
    if (D_86A443F0.unk_0188[index] > 0)
    {
      if (((s16 *) D_86A443F0.unk_0E7C)[index] != 0)
      {
        ((s16 *) D_86A443F0.unk_0E74)[index] = (((s16 *) D_86A443F0.unk_0E64)[index] = (((s16 *) D_86A443F0.unk_0E6C)[index] = ((((((s16 *) D_86A443F0.unk_0E7C)[index] * 0xFFFF) / 64) * D_86A443F0.unk_0188[index]) + (((s16 *) D_86A443F0.unk_0E6C)[index] + (D_86A443F0.unk_0188[index] * 0xFFFF))) % 0xFFFF));
      }
      if (D_86A443F0.unk_0024[index] == 9)
      {
        func_86A0B5CC(index);
      }
      D_86A443F0.unk_0188[index]--;
    }
    if (D_86A443F0.unk_0188[index] == 0)
    {
      if (((s32 *) D_86A443F0.unk_0198)[index] > 0)
      {
        ((s32 *) D_86A443F0.unk_0198)[index]--;
      }
    }
    if (D_86A443F0.unk_0188[index] == 0)
    {
      D_86A443F0.unk_0024[index] = 0;
      x = zero;
      y = zero;
      if (D_86A443F0.unk_0000 > 0)
      {
        func_86A0BD34(index, &x, &y);
      }
      D_86A443F0.unk_0044[index][0] = x;
      D_86A443F0.unk_0044[index][1] = y;
      func_86A0638C(index, x, y);
      if ((x == zero) && (y == zero))
      {
        D_86A443F0.unk_0024[index] = 0;
        if (((s16 *) D_86A443F0.unk_0E74)[index] != ((s16 *) D_86A443F0.unk_0E64)[index])
        {
          D_86A443F0.unk_0024[index] = 3;
        }
      }
      else
      {
        distance = sqrtf((x * x) + (y * y));
        if (distance <= 3.0)
        {
          D_86A443F0.unk_0024[index] = 5;
        }
        else
          if (distance <= 4.0f)
        {
          D_86A443F0.unk_0024[index] = 4;
        }
        else
          if (distance <= 5.0f)
        {
          D_86A443F0.unk_0024[index] = 3;
        }
        else
          if (distance <= 6.0f)
        {
          D_86A443F0.unk_0024[index] = 2;
        }
        else
        {
          D_86A443F0.unk_0024[index] = 1;
        }
      }
    }
  }

  for (index = 0; index < 4; index++)
  {
    if (D_86A443F0.unk_0188[index] == 0)
    {
      ((s16 *) D_86A443F0.unk_0E7C)[index] = 0;
    }
    switch (D_86A443F0.unk_0024[index])
    {
      case 0:

      case 1:

      case 2:

      case 3:

      case 4:

      case 5:

      case 6:

      case 7:
        break;

      case 8:

      case 9:

      case 10:
        ((s16 *) D_86A443F0.unk_0E7C)[index] = 0;
        break;

    }

    if ((D_86A443F0.unk_0024[index] == 10) && (D_86A443F0.unk_0188[index] < 21))
    {
      D_86A443F0.unk_0044[index][0] = zero;
      D_86A443F0.unk_0044[index][1] = zero;
    }
    D_86A443F0.unk_0064[index] = 0;
    D_86A443F0.unk_0074[index][0] = zero;
    D_86A443F0.unk_0074[index][1] = zero;
    D_86A443F0.unk_0094[index][0] = zero;
    D_86A443F0.unk_0094[index][1] = zero;
  }

  for (index = 0; index < 4; index++)
  {
    player = D_86A0D638[random][index];
    switch (D_86A443F0.unk_0024[player])
    {
      case 0:

      case 1:

      case 2:

      case 3:

      case 4:

      case 5:
        if (((s16 *) D_86A443F0.unk_0E7C)[player] == 0)
      {
        func_86A06A1C(player);
      }
        break;

      case 6:

      case 7:

      case 8:

      case 9:

      case 10:
        break;

    }

  }

  for (index = 0; index < 4; index++)
  {
    player = D_86A0D638[random][index];
    switch (D_86A443F0.unk_0024[player])
    {
      case 0:

      case 1:

      case 2:

      case 3:

      case 4:

      case 5:
        if (((s16 *) D_86A443F0.unk_0E7C)[player] == 0)
      {
        func_86A06BDC(player);
      }
        break;

      case 6:

      case 7:

      case 8:

      case 9:

      case 10:
        break;

    }

  }

  for (index = 0; index < 4; index++)
  {
    player = D_86A0D638[random][index];
    x = D_86A443F0.unk_0044[player][0];
    y = D_86A443F0.unk_0044[player][1];
    switch (D_86A443F0.unk_0024[player])
    {
      case 0:

      case 1:

      case 2:

      case 3:

      case 4:

      case 5:
        func_86A06740(player, x, y);
        break;

      case 10:
        func_86A06740(player, x, y);
        break;

    }

  }

  for (index = 0; index < 4; index++)
  {
    D_86A443F0.unk_0E48[index][0] = (s32) ((D_86A443F0.position[index][0] * 64.0f) / 180.0f);
    D_86A443F0.unk_0E48[index][1] = (s32) ((D_86A443F0.position[index][1] * 64.0f) / 180.0f);
  }

  for (index = 0; index < 4; index++)
  {
    if (((s16 *) D_86A443F0.unk_0E7C)[index] == 0)
    {
      func_86A06474(index);
    }
  }

  func_86A06C3C();
}
/* mkdraft:func_86A05DCC end */

void func_86A0638C(s32 arg0, f32 arg1, f32 arg2) {
    if ((arg1 != 0.0f) || (arg2 != 0.0f)) {
        D_86A443F0.unk_0E74[arg0] = (s16)((MathUtil_Atan2s(arg1, -arg2) + 0x3FFF) % 0xFFFF);
    }
}

void func_86A06400(s32 arg0, f32 arg1, f32 arg2) {
    if ((arg1 != 0.0f) || (arg2 != 0.0f)) {
        D_86A443F0.unk_0E64[arg0] = (s16)((MathUtil_Atan2s(arg1, -arg2) + 0x3FFF) % 0xFFFF);
    }
}


// Eases two 16-bit per-player heading slots toward each other. Slot 0xE6C moves
// toward slot 0xE64 in steps that shrink as func_86A066F4's angular distance
// falls through 16383.75, 8191.875 and 4095.9375. Slot 0xE64 then moves toward
// slot 0xE74 in a step of 1638 * the player's horizontal speed, where the speed
// is the length of the x and z components at 0x44 clamped to [2.0, 3.5]. The
// three slots share one base pointer, D_86A443F0 + arg0 * 2, with an s16 index,
// so they are addressed through byte-offset casts rather than struct members.


void func_86A06474(s32 arg0) {
    s16 field_e64;
    s16 field_e6c;
    s16 step;
    s16 field_e64_copy;
    s16 field_e74;
    f64 diff;
    f32 length;

    field_e6c = ((s16 *)((u8 *)&D_86A443F0 + arg0 * 2))[0xE6C / 2];
    field_e64_copy = ((s16 *)((u8 *)&D_86A443F0 + arg0 * 2))[0xE64 / 2];
    // FAKE: re-reading 0xE64 keeps one copy in a callee-saved register and the
    // other in its stack slot; a single variable is promoted and scores 839.
    field_e64 = ((s16 *)((u8 *)&D_86A443F0 + arg0 * 2))[0xE64 / 2];
    field_e74 = ((s16 *)((u8 *)&D_86A443F0 + arg0 * 2))[0xE74 / 2];
    diff = (f64)func_86A066F4(field_e6c, field_e64_copy);
    if (diff > 16383.75) {
        ((s16 *)((u8 *)&D_86A443F0 + arg0 * 2))[0xE6C / 2] = func_86A06650(field_e64, field_e6c, 0x1332);
    } else if (diff > 8191.875) {
        ((s16 *)((u8 *)&D_86A443F0 + arg0 * 2))[0xE6C / 2] = func_86A06650(field_e64, field_e6c, 0xCCC);
    } else if (diff > 4095.9375) {
        ((s16 *)((u8 *)&D_86A443F0 + arg0 * 2))[0xE6C / 2] = func_86A06650(field_e64, field_e6c, 0x666);
    } else {
        ((s16 *)((u8 *)&D_86A443F0 + arg0 * 2))[0xE6C / 2] = func_86A06650(field_e64, field_e6c, 0x199);
    }
    length = sqrtf((D_86A443F0.unk_0044[arg0][1] * D_86A443F0.unk_0044[arg0][1]) +
                   (D_86A443F0.unk_0044[arg0][0] * D_86A443F0.unk_0044[arg0][0]));
    if (length > 3.5) {
        length = 3.5f;
    }
    if (length < 2.0) {
        length = 2.0f;
    }
    step = (s16)(s32)(1638.0f * length);
    ((s16 *)((u8 *)&D_86A443F0 + arg0 * 2))[0xE64 / 2] = func_86A06650(field_e74, field_e64_copy, step);
}

s32 func_86A06650(s16 arg0, s16 arg1, s16 arg2) {
    s16 pad;
    s16 distance;
    s16 plus;
    s16 minus;
    s32 secondDistance;

    if (arg2 < func_86A066F4(arg0, arg1)) {
        plus = arg1 + arg2;
        distance = func_86A066F4(arg0, plus);
        minus = arg1 - arg2;
        secondDistance = func_86A066F4(arg0, minus);
        if (distance < secondDistance) {
            return plus;
        } else {
            return minus;
        }
    }
    return arg0;
}

s32 func_86A066F4(s16 arg0, s16 arg1) {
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

extern unk_D_86A443F0 D_86A443F0;

// Moves the player's ground-plane position by (arg1, arg2) if the destination is
// legal. Three attempts, in order: move both axes, move x only, move y only. Each
// attempt rejects the point when another player is already there, when the item
// cost at the point plus the player's carried cost (unk_00E8) reaches 6, when the
// player already holds 10 items and the point costs anything, or when the point is
// inside any item's bounds; the move must then also land inside the stage limits.
// The summed cost expression is written field-first so IDO evaluates the call first
// and emits `addu dst, v0, field`; naming the arg0*4 field base in `p4` makes it the
// one stack temp at 0x28 that survives the call, which is what fixes the frame layout.


s32 func_86A06740(s32 arg0, f32 arg1, f32 arg2) {
    f32 new_x;
    f32 orig_x;
    f32 orig_y;
    u8 *p4;

    orig_x = *(f32 *)((u8 *)&D_86A443F0 + arg0 * 8 + 4);
    orig_y = *(f32 *)((u8 *)&D_86A443F0 + arg0 * 8 + 8);
    new_x = orig_x + arg1;

    if (PlayerBounds_ContainsPointExceptPlayer(arg0, new_x, (orig_y + arg2)) == 0) {
        p4 = (u8 *)&D_86A443F0 + arg0 * 4;
        if (*(s32 *)(p4 + 0xE8) + ItemBounds_SumCostsAtPoint(new_x, (orig_y + arg2)) < 6) {
            if (*(s32 *)((u8 *)&D_86A443F0 + arg0 * 4 + 0x24) != 10 || ItemBounds_SumCostsAtPoint(new_x, (orig_y + arg2)) == 0) {
                if (ItemBounds_AnyContainsPoint(new_x, (orig_y + arg2)) == 0) {
                    if (new_x > -170.0f && new_x < 170.0f && (orig_y + arg2) > -150.0f && (orig_y + arg2) < 125.0f) {
                        *(f32 *)((u8 *)&D_86A443F0 + arg0 * 8 + 4) = new_x;
                        *(f32 *)((u8 *)&D_86A443F0 + arg0 * 8 + 8) = (orig_y + arg2);
                        return 1;
                    }
                }
            }
        }
    }

    if (PlayerBounds_ContainsPointExceptPlayer(arg0, new_x, orig_y) == 0) {
        p4 = (u8 *)&D_86A443F0 + arg0 * 4;
        if (*(s32 *)(p4 + 0xE8) + ItemBounds_SumCostsAtPoint(new_x, orig_y) < 6) {
            if (*(s32 *)((u8 *)&D_86A443F0 + arg0 * 4 + 0x24) != 10 || ItemBounds_SumCostsAtPoint(new_x, orig_y) == 0) {
                if (ItemBounds_AnyContainsPoint(new_x, orig_y) == 0) {
                    if (new_x > -170.0f && new_x < 170.0f) {
                        *(f32 *)((u8 *)&D_86A443F0 + arg0 * 8 + 4) = new_x;
                        return 1;
                    }
                }
            }
        }
    }

    if (PlayerBounds_ContainsPointExceptPlayer(arg0, orig_x, (orig_y + arg2)) == 0) {
        p4 = (u8 *)&D_86A443F0 + arg0 * 4;
        if (*(s32 *)(p4 + 0xE8) + ItemBounds_SumCostsAtPoint(orig_x, (orig_y + arg2)) < 6) {
            if (*(s32 *)((u8 *)&D_86A443F0 + arg0 * 4 + 0x24) != 10 || ItemBounds_SumCostsAtPoint(orig_x, (orig_y + arg2)) == 0) {
                if (ItemBounds_AnyContainsPoint(orig_x, (orig_y + arg2)) == 0) {
                    if ((orig_y + arg2) > -150.0f && (orig_y + arg2) < 125.0f) {
                        *(f32 *)((u8 *)&D_86A443F0 + arg0 * 8 + 8) = (orig_y + arg2);
                        return 1;
                    }
                }
            }
        }
    }

    return 0;
}


void func_86A06A1C(s32 arg0)
{
  s32 i;
  f32 dx;
  f32 dz;
  f32 dist;
  f32 scale;
  f32 len;
  f32 nx;
  f32 nz;
  f32 pen;
  for (i = 0; i < 4; i++)
  {
    if (arg0 == i)
    {
      continue;
    }
    dx = D_86A443F0.position[i][0] - D_86A443F0.position[arg0][0];
    dz = D_86A443F0.position[i][1] - D_86A443F0.position[arg0][1];
    if (((((D_86A443F0.position[i][0] - (sqrtf(2.0f) * 31.199999f)) < D_86A443F0.position[arg0][0]) && (D_86A443F0.position[arg0][0] < (D_86A443F0.position[i][0] + (sqrtf(2.0f) * 31.199999f)))) && ((D_86A443F0.position[i][1] - (sqrtf(2.0f) * 31.199999f)) < D_86A443F0.position[arg0][1])) && (D_86A443F0.position[arg0][1] < (D_86A443F0.position[i][1] + (sqrtf(2.0f) * 31.199999f))))
    {
      dist = sqrtf((dx * dx) + (dz * dz));
      if (0.01 > dist)
      {
        scale = 11.0f;
      }
      else
      {
        scale = 0.11f / dist;
      }
      nx = dx * scale;
      nz = dz * scale;
      scale = (D_86A443F0.unk_0044[i][0] * D_86A443F0.unk_0044[i][0]) + (D_86A443F0.unk_0044[i][1] * D_86A443F0.unk_0044[i][1]);
      len = sqrtf(scale);
      D_86A443F0.unk_0064[arg0] = 1;
      D_86A443F0.unk_0074[arg0][0] -= nx * len;
      D_86A443F0.unk_0074[arg0][1] -= nz * len;
      pen = 62.399997f - dist;
      D_86A443F0.unk_0094[arg0][0] -= nx * pen;
      D_86A443F0.unk_0094[arg0][1] -= nz * pen;
    }
  }
}

void func_86A06BDC(s32 arg0) {
    if (D_86A443F0.unk_0064[arg0]) {
        D_86A443F0.unk_0044[arg0][0] += D_86A443F0.unk_0074[arg0][0] + D_86A443F0.unk_0094[arg0][0];
        D_86A443F0.unk_0044[arg0][1] += D_86A443F0.unk_0074[arg0][1] + D_86A443F0.unk_0094[arg0][1];
        D_86A443F0.unk_0064[arg0] = 0;
    }
}

void func_86A06C3C(void) {
    s32 i;
    s32 x;
    s32 y;

    for (i = 0; i < 4; i++) {
        x = D_86A443F0.position[i][0];
        y = D_86A443F0.position[i][1];
        if (func_86A0585C((f32)x, (f32)y) != 0) {
            if ((D_86A443F0.unk_0024[i] != 9) && (D_86A443F0.unk_00E8[i] != 0)) {
                D_86A443F0.unk_0024[i] = 9;
                D_86A443F0.unk_0188[i] = 40;
            }
        }
    }
}

void func_86A06D04(void) {
    if (D_86A0F8E4 * 3 < D_86A443F0.unk_0000) {
        func_86A03234();
    }
    if ((D_86A0F8E4 * 3 < D_86A443F0.unk_0000) && (D_86A443F0.unk_0000 < D_86A0F8E4 * 59)) {
        func_86A046A4();
    }
}

// PORT: func_87F0277C is declared in port_types.h
void func_86A06D88(void) {
    D_86A443F0.unk_0EC0 = 0;
    D_86A443F0.unk_1680 = 0;
    func_87F0277C(&D_86A11190);
    D_86A443F0.unk_01AC = 0;
    func_87F0277C(&D_86A1AAD0);
    func_87F0277C(&D_86A2DD40);
    func_87F0277C(&D_86A40FA0);
    func_87F0277C(&D_86A104F0);
    func_87F0277C(&D_86A0FEA0);
    func_87F0277C(&D_86A10B38);
}

void func_86A06E0C(void) {
}

extern void func_87F00688();


void func_86A06E14(void) {
    s32 i;
    s32 old;
    u8 *model;
    u8 *anim;

    // unk_0E50 is the model update counter; its pre-increment value selects the branch.
    old = (*(s32 *)D_86A443F0.unk_0E50)++;
    // FAKE: the fade mode is kept in the loop-index local; comparing the call in place
    // (if (StageContext_GetFadeMode() == 1)) grows the frame and scores 916, and the
    // natural if (i == 1) emits bne s2,v0 instead of the target's bne v0,s2 (score 10).
    i = StageContext_GetFadeMode();
    if (1 == i) {
        // Eight 0x168-byte model records run from entry 8 to entry 16, which starts at
        // D_86A443F0. FAKE: spelling the bound from entry 8's own base stops IDO from
        // hoisting the single D_86A443F0 address into one register and dropping the
        // post-call recomputation; with the plain (u8 *)&D_86A443F0 bound the diff
        // score is 400.
        model = (u8 *)&D_86A42D70[8]; do {
            ModelRenderer_ClearDisplayObject(model);
            model += sizeof(S1_unk_D_86002F58_004_000);
        } while (model < (u8 *)&D_86A42D70[16]);

        // FAKE: the call and the model increment share the loop-header line so as1 emits
        // addiu s0,s0,0x168 before addiu s2,s2,0x4; with the increment on its own line the
        // two increments swap (score 30).
        // D_86A42D50 is declared u8[] for func_86A03234, but the entries here are words.
        model = (u8 *)&D_86A42D70[0]; for (i = 0; i < 4; i++) { Model_InitDisplayObject(model, 0, -1, D_86A42D50[i]); model += sizeof(S1_unk_D_86002F58_004_000);
            D_86A46578.badges[i].color[0] = 0xFF;
            D_86A46578.badges[i].color[1] = 0xFF;
            D_86A46578.badges[i].color[2] = 0xFF;
            D_86A46578.badges[i].color[3] = 0xB4;
        }

        model = (u8 *)&D_86A42D70[4];
        for (i = 4; i < 8; i++) {
            Model_InitDisplayObject((u8 *)&D_86A42D70[i], 0, -1, D_86A42D60[i % 4]);
        }

        for (i = 0; i < 4; i++) {
            func_86A0B7F0(i);
        }

        StageFade_StartFromOpaque(0x14);
        D_86A46548->state = 3;
        func_87F00688();
        D_86A45240 = 0;
        return;
    }

    if (old < 10) {
        for (i = 0; i < 4; i++) {
            S1_unk_D_86002F58_004_000 *m = &D_86A42D70[8 + i];
            ModelAnim_SetAnimation((u8 *)m, 1);
            m->unk_024.x = m->unk_024.x + (2.5 + 0.3 * (1 - i));
            m->unk_024.y = m->unk_024.y - 3.3;
            m->unk_024.z = m->unk_024.z + 30.0;
        }
        for (i = 4; i < 8; i++) {
            S1_unk_D_86002F58_004_000 *m = &D_86A42D70[8 + i];
            ModelAnim_SetAnimation((u8 *)m, 0xB);
            if (ModelAnim_GetFrame((u8 *)m) > 0) {
                ModelAnim_SetFrame((u8 *)m, 0);
            }
            m->unk_024.x = m->unk_024.x + (2.5 + 0.3 * (1 - i));
            m->unk_024.y = m->unk_024.y - 3.3;
            m->unk_024.z = m->unk_024.z + 30.0;
        }
    } else {
        model = (u8 *)&D_86A42D70[8]; do {
            ModelAnim_SetAnimation(model, 8);
            ModelAnim_SetSpeed(model, 0x20000);
            model += sizeof(S1_unk_D_86002F58_004_000);
        } while (model != (u8 *)&D_86A42D70[12]);
    }
}





void func_86A07124(void) {
    s32 old;
    s32 i;
    s32 changed;
    s32 *counter = &D_86A465B8;
    old = (*(s32 *)D_86A443F0.unk_0E50)++;
    func_86A06D88();
    if (old == 0) {
        *counter = 0;
    }
    if (D_86A46548->session->unk_2180 == 4) {
        func_87F0C930(&D_86A46548->fade);
    }
    if (D_86A443F0.unk_00D4 != 0) {
        func_86A0B49C();
        for (i = 0; i < 4; i++) {
            D_86A443F0.unk_0E64[i] = 0;
            ((s16 *)D_86A443F0.unk_0E6C)[i] = 0;
            D_86A443F0.unk_0024[i] = D_86A443F0.unk_0178[i] ? 6 : 7;
        }
        if (D_86A46548->session->unk_2180 == 4) {
            func_87F0C930(&D_86A46548->fade);
        } else {
            Fragment64_StartPlayerPanel(&D_86A0F920, D_86A46548->session, 9,
                D_86A443F0.unk_0178[0], D_86A443F0.unk_0178[1],
                D_86A443F0.unk_0178[2], D_86A443F0.unk_0178[3]);
        }
        D_86A46548->state = 6;
    } else {
        changed = 0;
        func_86A05DCC();
        func_86A06D88();
        for (i = 0; i < 4; i++) {
            if (D_86A443F0.unk_00C4[i] < D_86A443F0.unk_00B4[i]) {
                changed = 1;
                D_86A443F0.unk_00C4[i] += *counter;
                if (D_86A443F0.unk_00C4[i] >= D_86A443F0.unk_00B4[i]) {
                    D_86A443F0.unk_00C4[i] = D_86A443F0.unk_00B4[i];
                    Audio_PlayDefaultSound(0x8F13);
                }
            }
        }
        if (changed) {
            Audio_PlayDefaultSound(0x8012);
        }
        if (D_86A443F0.unk_00C4[0] == D_86A443F0.unk_00B4[0] &&
            D_86A443F0.unk_00C4[1] == D_86A443F0.unk_00B4[1] &&
            D_86A443F0.unk_00C4[2] == D_86A443F0.unk_00B4[2] &&
            D_86A443F0.unk_00C4[3] == D_86A443F0.unk_00B4[3]) {
            D_86A443F0.unk_00D4 = 1;
        }
        (*counter)++;
    }
}

extern Gfx *D_800D0510;
extern Gfx D_80094E38[];
extern Gfx D_80094E78[];
extern Gfx D_80094F50[];
extern Color_RGBA8_u32 D_86A464C0[6];

// Texture width (u16 at 0) or height (u16 at 2) times scale, rounded half away from zero; the
// textures are the ones Texture_LoadBlock loads before each GfxRect_DrawTextured call.
#define TEX_SCALED_WIDTH(tex, scale) \
    ((f32)(u32)((u16 *)(tex))[0] * (scale) + (((f32)(u32)((u16 *)(tex))[0] * (scale) > 0.0f) ? 0.5f : -0.5f))
#define TEX_SCALED_HEIGHT(tex, scale) \
    ((f32)(u32)((u16 *)(tex))[1] * (scale) + (((f32)(u32)((u16 *)(tex))[1] * (scale) > 0.0f) ? 0.5f : -0.5f))

// Draws screen rectangles with GfxRect_DrawTextured:
// - four icons at x 98, one per bit 0-3 of byte 0x2182 of the record at D_86A46548 + 0xC:
//   D_86A46470[n] while the bit is set (or byte 0x2180 is 4), D_86A46480[n] otherwise;
// - for each player, D_86A443F0.unk_00C4[player] in decimal digits (D_86A46490, drawn right to
//   left from x 182) and the texture D_86A464B8 after them. A player flagged in unk_0178 is drawn
//   in a color that blends from unk_0E54 to unk_0E58 while unk_00D4 is set; otherwise each player
//   has fixed primitive and environment colors.
void func_86A07334(void) {
    s32 value;
    s32 digit_index;
    f32 digit_scale;
    f32 current_weight;
    f32 next_weight;

    digit_scale = 0.57f;
    gSPDisplayList(D_800D0510++, D_80094E38);

    if ((D_86A46548->session->unk_2180) == 4 || ((D_86A46548->session->unk_2182) & 1)) {
        Texture_LoadBlock(D_86A46470[0]);
        GfxRect_DrawTextured(98, 114, TEX_SCALED_WIDTH(D_86A46470[0], 0.8f), TEX_SCALED_HEIGHT(D_86A46470[0], 0.8f),
                             0, 0, 1280, 1280, 0);
    } else {
        Texture_LoadBlock(D_86A46480[0]);
        GfxRect_DrawTextured(98, 114, TEX_SCALED_WIDTH(D_86A46480[0], 0.8f), TEX_SCALED_HEIGHT(D_86A46480[0], 0.8f),
                             0, 0, 1280, 1280, 0);
    }
    if ((D_86A46548->session->unk_2180) == 4 || ((D_86A46548->session->unk_2182) & 2)) {
        Texture_LoadBlock(D_86A46470[1]);
        GfxRect_DrawTextured(98, 137, TEX_SCALED_WIDTH(D_86A46470[1], 0.8f), TEX_SCALED_HEIGHT(D_86A46470[1], 0.8f),
                             0, 0, 1280, 1280, 0);
    } else {
        Texture_LoadBlock(D_86A46480[1]);
        GfxRect_DrawTextured(98, 137, TEX_SCALED_WIDTH(D_86A46480[1], 0.8f), TEX_SCALED_HEIGHT(D_86A46480[1], 0.8f),
                             0, 0, 1280, 1280, 0);
    }
    if ((D_86A46548->session->unk_2180) == 4 || ((D_86A46548->session->unk_2182) & 4)) {
        Texture_LoadBlock(D_86A46470[2]);
        GfxRect_DrawTextured(98, 160, TEX_SCALED_WIDTH(D_86A46470[2], 0.8f), TEX_SCALED_HEIGHT(D_86A46470[2], 0.8f),
                             0, 0, 1280, 1280, 0);
    } else {
        Texture_LoadBlock(D_86A46480[2]);
        GfxRect_DrawTextured(98, 160, TEX_SCALED_WIDTH(D_86A46480[2], 0.8f), TEX_SCALED_HEIGHT(D_86A46480[2], 0.8f),
                             0, 0, 1280, 1280, 0);
    }
    if ((D_86A46548->session->unk_2180) == 4 || ((D_86A46548->session->unk_2182) & 8)) {
        Texture_LoadBlock(D_86A46470[3]);
        GfxRect_DrawTextured(98, 183, TEX_SCALED_WIDTH(D_86A46470[3], 0.8f), TEX_SCALED_HEIGHT(D_86A46470[3], 0.8f),
                             0, 0, 1280, 1280, 0);
    } else {
        Texture_LoadBlock(D_86A46480[3]);
        GfxRect_DrawTextured(98, 183, TEX_SCALED_WIDTH(D_86A46480[3], 0.8f), TEX_SCALED_HEIGHT(D_86A46480[3], 0.8f),
                             0, 0, 1280, 1280, 0);
    }

    gSPDisplayList(D_800D0510++, D_80094F50);
    gSPDisplayList(D_800D0510++, D_80094E78);

    // Every 10 frames of the 60-frame cycle, the blend moves one step through the six D_86A464C0 colors.
    if (D_86A443F0.unk_0E5C == 0) {
        D_86A443F0.unk_0E54 = D_86A464C0[0];
        D_86A443F0.unk_0E58 = D_86A464C0[1];
    }
    // FAKE: the reversed operands give the target's bne register order.
    if (10 == D_86A443F0.unk_0E5C) {
        D_86A443F0.unk_0E54 = D_86A464C0[1];
        D_86A443F0.unk_0E58 = D_86A464C0[2];
    }
    if (D_86A443F0.unk_0E5C == 20) {
        D_86A443F0.unk_0E54 = D_86A464C0[2];
        D_86A443F0.unk_0E58 = D_86A464C0[3];
    }
    if (D_86A443F0.unk_0E5C == 30) {
        D_86A443F0.unk_0E54 = D_86A464C0[3];
        D_86A443F0.unk_0E58 = D_86A464C0[4];
    }
    if (D_86A443F0.unk_0E5C == 40) {
        D_86A443F0.unk_0E54 = D_86A464C0[4];
        D_86A443F0.unk_0E58 = D_86A464C0[5];
    }
    if (D_86A443F0.unk_0E5C == 50) {
        D_86A443F0.unk_0E54 = D_86A464C0[5];
        D_86A443F0.unk_0E58 = D_86A464C0[0];
    }
    next_weight = (f32)(D_86A443F0.unk_0E5C % 10) / 10.0f;
    current_weight = 1.0f - next_weight;
    D_86A443F0.unk_0E5C++;
    if (D_86A443F0.unk_0E5C >= 60) {
        D_86A443F0.unk_0E5C = 0;
    }

    if (D_86A443F0.unk_00D4 != 0 && D_86A443F0.unk_0178[0] != 0) {
        gDPSetPrimColor(D_800D0510++, 0, 0,
                        D_86A443F0.unk_0E54.r * current_weight + D_86A443F0.unk_0E58.r * next_weight,
                        D_86A443F0.unk_0E54.g * current_weight + D_86A443F0.unk_0E58.g * next_weight,
                        D_86A443F0.unk_0E54.b * current_weight + D_86A443F0.unk_0E58.b * next_weight, 255);
        gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
        gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0);
    } else {
        gDPSetPrimColor(D_800D0510++, 0, 0, 0, 0, 155, 255);
        gDPSetEnvColor(D_800D0510++, 170, 245, 255, 255);
        gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0);
    }
    digit_index = 0;
    value = D_86A443F0.unk_00C4[0];
    do {
        Texture_LoadBlock(D_86A46490[value % 10]);
        GfxRect_DrawTextured(182 - digit_index * 13, 116, TEX_SCALED_WIDTH(D_86A46490[value % 10], digit_scale),
                             TEX_SCALED_HEIGHT(D_86A46490[value % 10], digit_scale), 0, 0, 1796, 1796, 0);
        digit_index++;
        value /= 10;
    } while (value != 0);
    Texture_LoadBlock(D_86A464B8);
    GfxRect_DrawTextured(198, 120, TEX_SCALED_WIDTH(D_86A464B8, 0.8f), TEX_SCALED_HEIGHT(D_86A464B8, 0.8f), 0, 0,
                         1280, 1280, 0);

    if (D_86A443F0.unk_00D4 != 0 && D_86A443F0.unk_0178[1] != 0) {
        gDPSetPrimColor(D_800D0510++, 0, 0,
                        D_86A443F0.unk_0E54.r * current_weight + D_86A443F0.unk_0E58.r * next_weight,
                        D_86A443F0.unk_0E54.g * current_weight + D_86A443F0.unk_0E58.g * next_weight,
                        D_86A443F0.unk_0E54.b * current_weight + D_86A443F0.unk_0E58.b * next_weight, 255);
        gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
        gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0);
    } else {
        gDPSetPrimColor(D_800D0510++, 0, 0, 0, 100, 0, 255);
        gDPSetEnvColor(D_800D0510++, 200, 255, 155, 255);
        gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0);
    }
    digit_index = 0;
    value = D_86A443F0.unk_00C4[1];
    do {
        Texture_LoadBlock(D_86A46490[value % 10]);
        GfxRect_DrawTextured(182 - digit_index * 13, 139, TEX_SCALED_WIDTH(D_86A46490[value % 10], digit_scale),
                             TEX_SCALED_HEIGHT(D_86A46490[value % 10], digit_scale), 0, 0, 1796, 1796, 0);
        digit_index++;
        value /= 10;
    } while (value != 0);
    Texture_LoadBlock(D_86A464B8);
    GfxRect_DrawTextured(198, 143, TEX_SCALED_WIDTH(D_86A464B8, 0.8f), TEX_SCALED_HEIGHT(D_86A464B8, 0.8f), 0, 0,
                         1280, 1280, 0);

    if (D_86A443F0.unk_00D4 != 0 && D_86A443F0.unk_0178[2] != 0) {
        gDPSetPrimColor(D_800D0510++, 0, 0,
                        D_86A443F0.unk_0E54.r * current_weight + D_86A443F0.unk_0E58.r * next_weight,
                        D_86A443F0.unk_0E54.g * current_weight + D_86A443F0.unk_0E58.g * next_weight,
                        D_86A443F0.unk_0E54.b * current_weight + D_86A443F0.unk_0E58.b * next_weight, 255);
        gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
        gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0);
    } else {
        gDPSetPrimColor(D_800D0510++, 0, 0, 120, 0, 0, 255);
        gDPSetEnvColor(D_800D0510++, 255, 160, 190, 255);
        gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0);
    }
    digit_index = 0;
    value = D_86A443F0.unk_00C4[2];
    do {
        Texture_LoadBlock(D_86A46490[value % 10]);
        GfxRect_DrawTextured(182 - digit_index * 13, 162, TEX_SCALED_WIDTH(D_86A46490[value % 10], digit_scale),
                             TEX_SCALED_HEIGHT(D_86A46490[value % 10], digit_scale), 0, 0, 1796, 1796, 0);
        digit_index++;
        value /= 10;
    } while (value != 0);
    Texture_LoadBlock(D_86A464B8);
    GfxRect_DrawTextured(198, 166, TEX_SCALED_WIDTH(D_86A464B8, 0.8f), TEX_SCALED_HEIGHT(D_86A464B8, 0.8f), 0, 0,
                         1280, 1280, 0);

    if (D_86A443F0.unk_00D4 != 0 && D_86A443F0.unk_0178[3] != 0) {
        gDPSetPrimColor(D_800D0510++, 0, 0,
                        D_86A443F0.unk_0E54.r * current_weight + D_86A443F0.unk_0E58.r * next_weight,
                        D_86A443F0.unk_0E54.g * current_weight + D_86A443F0.unk_0E58.g * next_weight,
                        D_86A443F0.unk_0E54.b * current_weight + D_86A443F0.unk_0E58.b * next_weight, 255);
        gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
        gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0);
    } else {
        gDPSetPrimColor(D_800D0510++, 0, 0, 210, 90, 0, 255);
        gDPSetEnvColor(D_800D0510++, 255, 255, 140, 255);
        gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, PRIMITIVE, 0, TEXEL0, 0);
    }
    digit_index = 0;
    value = D_86A443F0.unk_00C4[3];
    do {
        Texture_LoadBlock(D_86A46490[value % 10]);
        GfxRect_DrawTextured(182 - digit_index * 13, 185, TEX_SCALED_WIDTH(D_86A46490[value % 10], digit_scale),
                             TEX_SCALED_HEIGHT(D_86A46490[value % 10], digit_scale), 0, 0, 1796, 1796, 0);
        digit_index++;
        value /= 10;
    } while (value != 0);
    Texture_LoadBlock(D_86A464B8);
    GfxRect_DrawTextured(198, 189, TEX_SCALED_WIDTH(D_86A464B8, 0.8f), TEX_SCALED_HEIGHT(D_86A464B8, 0.8f), 0, 0,
                         1280, 1280, 0);

    gSPDisplayList(D_800D0510++, D_80094F50);
}


extern u8 *D_86A464D8;
extern void *D_86A464DC;
extern u8 *D_86A464E0[10];
extern u8 *D_86A46508;
extern u8 *D_86A46520[10];
// PORT: Texture_Draw is declared in port_types.h

// Texture width (u16 at 0) or height (u16 at 2), unscaled.
#define TEX_WIDTH(tex) ((f32)(u32)((u16 *)(tex))[0])
#define TEX_HEIGHT(tex) ((f32)(u32)((u16 *)(tex))[1])
// Rounds half away from zero; the _F64 form compares a double but adds a float half.
#define ROUND_HALF_AWAY(x) ((x) + (((x) > 0.0f) ? 0.5f : -0.5f))
#define ROUND_HALF_AWAY_F64(x) ((x) + (((x) > 0.0) ? 0.5f : -0.5f))

// Draws the per-player overlay at the screen x, y pairs in D_86A0F304:
// - the D_86A464D8 texture at each pair, with a different environment color per player;
// - for player n, D_86A46470[n] (bit n of byte 0x2182 set, or byte 0x2180 is 4) or
//   D_86A46480[n] at 0.7 scale, then func_87F0D600 and the D_86A464DC sprite at the same pairs;
// - D_86A443F0.unk_0E18 in decimal digits, then two effect sprites per player while unk_0E38 is
//   nonzero, after which every nonzero unk_0E38 is decremented;
// - unless byte 0x2180 is 4, unk_0000 / D_86A0F8E4 rounded up, in digits at 145, 55.
void func_86A095A0(void) {
    s32 i;
    s32 value;
    s32 remaining;

    gSPDisplayList(D_800D0510++, D_80094E78);
    Texture_LoadBlock(D_86A464D8);
    gDPSetCombine(D_800D0510++, 0x30B261, 0x5566FF7F);
    gDPSetPrimColor(D_800D0510++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(D_800D0510++, 0x00, 0x08, 0x58, 0xFF);
    GfxRect_DrawTextured(D_86A0F304[0] + 26, D_86A0F304[1] - 3, ROUND_HALF_AWAY(TEX_WIDTH(D_86A464D8)),
                         ROUND_HALF_AWAY(TEX_HEIGHT(D_86A464D8)), 0, 0, 1024, 1024, 0);
    gDPSetPrimColor(D_800D0510++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(D_800D0510++, 0x0D, 0x38, 0x17, 0xFF);
    GfxRect_DrawTextured(D_86A0F304[2] + 26, D_86A0F304[3] - 3, ROUND_HALF_AWAY(TEX_WIDTH(D_86A464D8)),
                         ROUND_HALF_AWAY(TEX_HEIGHT(D_86A464D8)), 0, 0, 1024, 1024, 0);
    gDPSetPrimColor(D_800D0510++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(D_800D0510++, 0x58, 0x08, 0x08, 0xFF);
    GfxRect_DrawTextured(D_86A0F304[4] + 26, D_86A0F304[5] - 3, ROUND_HALF_AWAY(TEX_WIDTH(D_86A464D8)),
                         ROUND_HALF_AWAY(TEX_HEIGHT(D_86A464D8)), 0, 0, 1024, 1024, 0);
    gDPSetPrimColor(D_800D0510++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(D_800D0510++, 0x68, 0x38, 0x00, 0xFF);
    GfxRect_DrawTextured(D_86A0F304[6] + 26, D_86A0F304[7] - 3, ROUND_HALF_AWAY(TEX_WIDTH(D_86A464D8)),
                         ROUND_HALF_AWAY(TEX_HEIGHT(D_86A464D8)), 0, 0, 1024, 1024, 0);

    gSPDisplayList(D_800D0510++, D_80094F50);
    gSPDisplayList(D_800D0510++, D_80094E38);

    if ((D_86A46548->session->unk_2180) == 4 || ((D_86A46548->session->unk_2182) & 1)) {
        Texture_LoadBlock(D_86A46470[0]);
        GfxRect_DrawTextured(D_86A0F304[0], D_86A0F304[1], TEX_SCALED_WIDTH(D_86A46470[0], 0.7f),
                             TEX_SCALED_HEIGHT(D_86A46470[0], 0.7f), 0, 0, 1463, 1463, 0);
    } else {
        Texture_LoadBlock(D_86A46480[0]);
        GfxRect_DrawTextured(D_86A0F304[0], D_86A0F304[1], TEX_SCALED_WIDTH(D_86A46480[0], 0.7f),
                             TEX_SCALED_HEIGHT(D_86A46480[0], 0.7f), 0, 0, 1463, 1463, 0);
    }
    if ((D_86A46548->session->unk_2180) == 4 || ((D_86A46548->session->unk_2182) & 2)) {
        Texture_LoadBlock(D_86A46470[1]);
        GfxRect_DrawTextured(D_86A0F304[2], D_86A0F304[3], TEX_SCALED_WIDTH(D_86A46470[1], 0.7f),
                             TEX_SCALED_HEIGHT(D_86A46470[1], 0.7f), 0, 0, 1463, 1463, 0);
    } else {
        Texture_LoadBlock(D_86A46480[1]);
        GfxRect_DrawTextured(D_86A0F304[2], D_86A0F304[3], TEX_SCALED_WIDTH(D_86A46480[1], 0.7f),
                             TEX_SCALED_HEIGHT(D_86A46480[1], 0.7f), 0, 0, 1463, 1463, 0);
    }
    if ((D_86A46548->session->unk_2180) == 4 || ((D_86A46548->session->unk_2182) & 4)) {
        Texture_LoadBlock(D_86A46470[2]);
        GfxRect_DrawTextured(D_86A0F304[4], D_86A0F304[5], TEX_SCALED_WIDTH(D_86A46470[2], 0.7f),
                             TEX_SCALED_HEIGHT(D_86A46470[2], 0.7f), 0, 0, 1463, 1463, 0);
    } else {
        Texture_LoadBlock(D_86A46480[2]);
        GfxRect_DrawTextured(D_86A0F304[4], D_86A0F304[5], TEX_SCALED_WIDTH(D_86A46480[2], 0.7f),
                             TEX_SCALED_HEIGHT(D_86A46480[2], 0.7f), 0, 0, 1463, 1463, 0);
    }
    if ((D_86A46548->session->unk_2180) == 4 || ((D_86A46548->session->unk_2182) & 8)) {
        Texture_LoadBlock(D_86A46470[3]);
        GfxRect_DrawTextured(D_86A0F304[6], D_86A0F304[7], TEX_SCALED_WIDTH(D_86A46470[3], 0.7f),
                             TEX_SCALED_HEIGHT(D_86A46470[3], 0.7f), 0, 0, 1463, 1463, 0);
    } else {
        Texture_LoadBlock(D_86A46480[3]);
        GfxRect_DrawTextured(D_86A0F304[6], D_86A0F304[7], TEX_SCALED_WIDTH(D_86A46480[3], 0.7f),
                             TEX_SCALED_HEIGHT(D_86A46480[3], 0.7f), 0, 0, 1463, 1463, 0);
    }

    gSPDisplayList(D_800D0510++, D_80094F50);
    func_87F0D600(&D_86A0F988, 0, D_86A0F304[0], D_86A0F304[1], 0.7f, 0.7f);
    func_87F0D600(&D_86A0F988, 1, D_86A0F304[2], D_86A0F304[3], 0.7f, 0.7f);
    func_87F0D600(&D_86A0F988, 2, D_86A0F304[4], D_86A0F304[5], 0.7f, 0.7f);
    func_87F0D600(&D_86A0F988, 3, D_86A0F304[6], D_86A0F304[7], 0.7f, 0.7f);
    gSPDisplayList(D_800D0510++, D_80094E38);
    Texture_Draw(D_86A0F304[0] + 32, D_86A0F304[1], D_86A464DC, 0, 0);
    Texture_Draw(D_86A0F304[2] + 32, D_86A0F304[3], D_86A464DC, 0, 0);
    Texture_Draw(D_86A0F304[4] + 32, D_86A0F304[5], D_86A464DC, 0, 0);
    Texture_Draw(D_86A0F304[6] + 32, D_86A0F304[7], D_86A464DC, 0, 0);

    gSPDisplayList(D_800D0510++, D_80094F50);
    gSPDisplayList(D_800D0510++, D_80094E78);
    gDPSetPrimColor(D_800D0510++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
    gDPSetCombine(D_800D0510++, 0x61FEC3, 0xFFFFF3F9);

    // Each player's unk_0E18 in one or two digits at the player's position.
    for (i = 0; i < 4; i++) {
        value = D_86A443F0.unk_0E18[i];
        if (value >= 10) {
            Texture_LoadBlock(D_86A464E0[value / 10]);
            GfxRect_DrawTextured(D_86A0F304[i * 2] + 29, D_86A0F304[i * 2 + 1] + 10,
                                 ROUND_HALF_AWAY(TEX_WIDTH(D_86A464E0[value / 10])),
                                 ROUND_HALF_AWAY(TEX_HEIGHT(D_86A464E0[value / 10])), 0, 0, 1024, 1024, 0);
            Texture_LoadBlock(D_86A464E0[value % 10]);
            GfxRect_DrawTextured(D_86A0F304[i * 2] + 36, D_86A0F304[i * 2 + 1] + 10,
                                 ROUND_HALF_AWAY(TEX_WIDTH(D_86A464E0[value % 10])),
                                 ROUND_HALF_AWAY(TEX_HEIGHT(D_86A464E0[value % 10])), 0, 0, 1024, 1024, 0);
        } else {
            Texture_LoadBlock(D_86A464E0[value % 10]);
            GfxRect_DrawTextured(D_86A0F304[i * 2] + 32, D_86A0F304[i * 2 + 1] + 10,
                                 TEX_SCALED_WIDTH(D_86A464E0[value % 10], 1.2f),
                                 ROUND_HALF_AWAY(TEX_HEIGHT(D_86A464E0[value % 10])), 0, 0, 853, 1024, 0);
        }
    }

    gSPDisplayList(D_800D0510++, D_80094F50);
    gSPDisplayList(D_800D0510++, D_80094E78);
    gDPSetCombine(D_800D0510++, 0x30B261, 0x5566FF7F);

    // First effect sprite: D_86A46508 scaled by D_86A0F344[k], where k comes from 30 - unk_0E38
    // (values 0-1 map to 9-10, the rest wrap through 0-8), in colors picked by unk_0E28.
    for (i = 0; i < 4; i++) {
        if (D_86A443F0.unk_0E38[i] != 0) {
            switch (D_86A443F0.unk_0E28[i]) {
            case 1:
                gDPSetPrimColor(D_800D0510++, 0, 0, 0x50, 0x8C, 0xC8, 0xFF);
                gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
                break;
            case 2:
                gDPSetPrimColor(D_800D0510++, 0, 0, 0x64, 0xAA, 0x00, 0xFF);
                gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
                break;
            case 3:
                gDPSetPrimColor(D_800D0510++, 0, 0, 0xDC, 0x50, 0xA0, 0xFF);
                gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
                break;
            case 4:
                gDPSetPrimColor(D_800D0510++, 0, 0, 0xF0, 0xAA, 0x00, 0xFF);
                gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
                break;
            }
            {
                s32 idx;

                idx = 30 - D_86A443F0.unk_0E38[i];
                if (idx < 2) {
                    idx = idx + 9;
                } else {
                    idx = (idx - 2) % 9;
                }
                Texture_LoadBlock(D_86A46508);
                GfxRect_DrawTextured(
                    ROUND_HALF_AWAY(D_86A0F324[i] + (0.72f - D_86A0F344[idx]) * 56.0f / 2.0f),
                    ROUND_HALF_AWAY(D_86A0F334[i] + (0.72f - D_86A0F344[idx]) * 42.0f / 2.0f),
                    TEX_SCALED_WIDTH(D_86A46508, D_86A0F344[idx]), TEX_SCALED_HEIGHT(D_86A46508, D_86A0F344[idx]), 0, 0,
                    ROUND_HALF_AWAY(1024.0f / D_86A0F344[idx]), ROUND_HALF_AWAY(1024.0f / D_86A0F344[idx]), 0);
            }
        }
    }

    // Second effect sprite: D_86A4650C[unk_0E28] scaled by D_86A0F390[30 - unk_0E38], capped at entry 6.
    for (i = 0; i < 4; i++) {
        if (D_86A443F0.unk_0E38[i] != 0) {
            switch (D_86A443F0.unk_0E28[i]) {
            case 1:
                gDPSetPrimColor(D_800D0510++, 0, 0, 0xDC, 0xE6, 0xFF, 0xFF);
                gDPSetEnvColor(D_800D0510++, 0x28, 0x32, 0x78, 0xFF);
                break;
            case 2:
                gDPSetPrimColor(D_800D0510++, 0, 0, 0xE6, 0xFF, 0xC8, 0xFF);
                gDPSetEnvColor(D_800D0510++, 0x3C, 0x78, 0x00, 0xFF);
                break;
            case 3:
                gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xDC, 0xF0, 0xFF);
                gDPSetEnvColor(D_800D0510++, 0xC8, 0x1E, 0x50, 0xFF);
                break;
            case 4:
                gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0xC8, 0xFF);
                gDPSetEnvColor(D_800D0510++, 0xC8, 0x5A, 0x00, 0xFF);
                break;
            }
            {
                s32 idx;

                idx = 30 - D_86A443F0.unk_0E38[i];
                if (idx >= 6) {
                    idx = 6;
                }
                Texture_LoadBlock(D_86A4650C[D_86A443F0.unk_0E28[i]]);
                GfxRect_DrawTextured(ROUND_HALF_AWAY_F64(D_86A0F370[i] + (0.85 - D_86A0F390[idx]) * 24.0 / 2),
                                     ROUND_HALF_AWAY_F64(D_86A0F380[i] + (0.85 - D_86A0F390[idx]) * 16.0 / 2),
                                     TEX_SCALED_WIDTH(D_86A4650C[D_86A443F0.unk_0E28[i]], D_86A0F390[idx]),
                                     TEX_SCALED_HEIGHT(D_86A4650C[D_86A443F0.unk_0E28[i]], D_86A0F390[idx]), 0, 0,
                                     ROUND_HALF_AWAY(1024.0f / D_86A0F390[idx]),
                                     ROUND_HALF_AWAY(1024.0f / D_86A0F390[idx]), 0);
            }
        }
    }

    for (i = 0; i < 4; i++) {
        if (D_86A443F0.unk_0E38[i] != 0) {
            D_86A443F0.unk_0E38[i]--;
        }
    }

    gSPDisplayList(D_800D0510++, D_80094F50);
    if ((D_86A46548->session->unk_2180) != 4) {
        gSPDisplayList(D_800D0510++, D_80094E78);
        gDPSetPrimColor(D_800D0510++, 0, 0, 0x3C, 0x3C, 0x3C, 0xC8);
        gDPSetEnvColor(D_800D0510++, 0xDC, 0xDC, 0xDC, 0xFF);
        gDPSetCombine(D_800D0510++, 0x30B261, 0x5566FF7F);
        remaining = (D_86A443F0.unk_0000 + D_86A0F8E4 - 1) / D_86A0F8E4;
        if (remaining < 0) {
            remaining = 0;
        }
        if (remaining >= 10) {
            Texture_LoadBlock(D_86A46520[remaining / 10]);
            GfxRect_DrawTextured(145, 55, ROUND_HALF_AWAY(TEX_WIDTH(D_86A46520[remaining / 10])),
                                 ROUND_HALF_AWAY(TEX_HEIGHT(D_86A46520[remaining / 10])), 0, 0, 1024, 1024, 0);
            Texture_LoadBlock(D_86A46520[remaining % 10]);
            GfxRect_DrawTextured(159, 55, ROUND_HALF_AWAY(TEX_WIDTH(D_86A46520[remaining % 10])),
                                 ROUND_HALF_AWAY(TEX_HEIGHT(D_86A46520[remaining % 10])), 0, 0, 1024, 1024, 0);
        } else {
            Texture_LoadBlock(D_86A46520[remaining % 10]);
            GfxRect_DrawTextured(152, 55, TEX_SCALED_WIDTH(D_86A46520[remaining % 10], 1.2f),
                                 ROUND_HALF_AWAY(TEX_HEIGHT(D_86A46520[remaining % 10])), 0, 0, 853, 1024, 0);
        }
        gSPDisplayList(D_800D0510++, D_80094F50);
    }
}

/* mkdraft:func_86A0B49C begin */

// Scans the four player values at D_86A443F0.unk_00B4 (the same addresses as D_86A444A4..B0) for the
// largest and stores one flag per player in D_86A44568..574. D_86A44400, the symbol after unk_00B4,
// ends the scan. The unk_0178 weights are cleared when their product is nonzero.


void func_86A0B49C(void) {
    // FAKE: the flag stores read this variable instead of the literal 1. A literal makes IDO share
    // one constant register across the four stores, which drops a word from the function.
    s32 one = 1;
    s32 max = -1;
    s32 i = 0;

    do {
        if (max < *(s32 *)((u8 *)&D_86A443F0 + i * 4 + 0xB4)) {
            max = *(s32 *)((u8 *)&D_86A443F0 + i * 4 + 0xB4);
        }
        i++;
    } while (i < 4);

    // Each if/else stays on one line. With the braces split over lines IDO schedules the address lui
    // after the constant load in the second block, and the function no longer matches.
    if (max == D_86A444A4) { D_86A44568 = one; } else { D_86A44568 = 0; }
    if (max == D_86A444A8) { D_86A4456C = one; } else { D_86A4456C = 0; }
    if (max == D_86A444AC) { D_86A44570 = one; } else { D_86A44570 = 0; }
    if (max == D_86A444B0) { D_86A44574 = one; } else { D_86A44574 = 0; }
    if ((D_86A443F0.unk_0178[2] * (D_86A443F0.unk_0178[1] * (D_86A443F0.unk_0178[0] * D_86A443F0.unk_0178[3]))) != 0) {
        D_86A443F0.unk_0178[0] = 0;
        D_86A443F0.unk_0178[1] = 0;
        D_86A443F0.unk_0178[2] = 0;
        D_86A443F0.unk_0178[3] = 0;
    }
}
/* mkdraft:func_86A0B49C end */

extern void Audio_PlaySoundForPlayer(s32, s32, void *);
void func_86A0B5CC(s32 arg0) {
    if (D_86A443F0.unk_0188[arg0] == 8 || D_86A443F0.unk_0188[arg0] == 15 || D_86A443F0.unk_0188[arg0] == 22 || D_86A443F0.unk_0188[arg0] == 29 || D_86A443F0.unk_0188[arg0] == 36) {
        s32 result;
        result = func_86A0405C(arg0);
        if (result != -1) {
            func_86A03B10(arg0, result);
            Audio_PlaySoundForPlayer(0x8F0B, arg0 & 0xFF, D_86A443F0.unk_0E48[arg0]);
        }
    }
}

/* PORT: func_87F026E8 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
extern void *D_87F119DC;
void func_86A0B66C(void) {
    f32 temp_fv0;
    s32 var_v0;

    var_v0 = 0;
    (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x) = (f32) ((((MinigameModelSlot *)D_87F119DC)->unk_10.x) + (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x));
    temp_fv0 = (((MinigameModelSlot *)D_87F119DC)->model.unk_024.x);
    if ((temp_fv0 < -270.0f) || (temp_fv0 > 270.0f)) {
        var_v0 = 1;
    }
    if (var_v0 != 0) {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
void func_86A0B6F8(f32 arg0, f32 arg1, f32 arg2) {
    MinigameModelSlot *temp_v0;

    temp_v0 = func_87F025B8(&D_86A104F0, func_86A0B66C);
    if (temp_v0 != NULL) {
        *(f32 *)&temp_v0->model.unk_024.x = arg0;
        *(f32 *)&temp_v0->model.unk_024.y = 1.0f;
        *(f32 *)&temp_v0->model.unk_024.z = arg1;
        *(f32 *)&temp_v0->unk_10.x = arg2;
        *(s16 *)&temp_v0->model.unk_01E.x = -0x4001;
        *(f32 *)&temp_v0->model.unk_030.x = 2.5f;
        *(f32 *)&temp_v0->model.unk_030.z = 2.5f;
        *(f32 *)&temp_v0->model.unk_030.y = 1.5f;
        ModelRenderer_ClearDisplayObject(((u8 *)&temp_v0->model));
        Model_InitDisplayObject(((u8 *)&temp_v0->model), 0, -1, D_86A104E8);
    }
}

extern void *D_87F119DC;
void func_86A0B7A0(void)
{
  s32 new_var;
  S1_unk_D_86002F58_004_000 *temp_a0;
  new_var = *((s32 *) &((MinigameModelSlot *)D_87F119DC)->dataIndex);
  temp_a0 = &D_86A42D70[new_var];
  ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x = temp_a0->unk_024.x;
  ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z = temp_a0->unk_024.z;
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
void func_86A0B7F0(s32 arg0) {
    MinigameModelSlot *temp_v0;

    temp_v0 = func_87F025B8(&D_86A0FEA0, func_86A0B7A0);
    if (temp_v0 != NULL) {
        *(f32 *)&temp_v0->model.unk_024.x = D_86A443F0.position[arg0][0];
        *(f32 *)&temp_v0->model.unk_024.y = 1.0f;
        *(f32 *)&temp_v0->model.unk_024.z = D_86A443F0.position[arg0][1];
        *(s16 *)&temp_v0->model.unk_01E.x = -0x4001;
        *(s32 *)&temp_v0->model.unk_000.unk_14 = arg0;
        *(s32 *)&temp_v0->data = arg0;
        *(f32 *)&temp_v0->model.unk_030.x = 2.5f;
        *(f32 *)&temp_v0->model.unk_030.y = 2.5f;
        *(f32 *)&temp_v0->model.unk_030.z = 2.5f;
        ModelRenderer_ClearDisplayObject(((u8 *)&temp_v0->model));
        Model_InitDisplayObject(((u8 *)&temp_v0->model), 0, -1, D_86A104E8);
    }
}

extern Gfx *D_800D0510;
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_86A0B8A4(s32 arg0, s32 arg1) {
    s32 pad[2];
    void *temp_v0; // PORT: a pointer (was 32-bit)

    if (arg0 == 5) {
        temp_v0 = ResourceManager_GetTexture(0x133, 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 0, 0, 0, 0x80);
        gDPSetCombine(D_800D0510++, 0xFCFFD3FF, 0xFFFEFE38);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)temp_v0));
        gSPDisplayList(D_800D0510++, D_86A104EC);
        GeoRender_ApplyMaterialState();
    }
}

void func_86A0B98C(void) {
    f32 temp_fv0;
    f32 temp_fv0_2;
    s32 temp_v1;
    s32 var_a0;

    var_a0 = 0;
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x =
        D_86A443F0.position[((MinigameModelSlot *)D_87F119DC)->dataIndex][0];
    ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z =
        D_86A443F0.position[((MinigameModelSlot *)D_87F119DC)->dataIndex][1];
    temp_v1 = ((MinigameModelSlot *)D_87F119DC)->frames;
    if (temp_v1 < 0x14) {
        temp_fv0 = (f32)temp_v1 * 0.05f;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z = temp_fv0;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = temp_fv0;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x = temp_fv0;
    } else {
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z = 1.0f;
        temp_fv0_2 = ((MinigameModelSlot *)D_87F119DC)->model.unk_030.z;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = temp_fv0_2;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x = temp_fv0_2;
    }
    if (D_86A443F0.unk_00E8[((MinigameModelSlot *)D_87F119DC)->dataIndex] != 5) {
        var_a0 = 1;
    }
    if (var_a0 != 0) {
        func_87F026E8(D_87F119D8, D_87F119DC);
    }
}

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
void func_86A0BA80(s32 arg0) {
    MinigameModelSlot *obj;
    f32 *pos;

    obj = func_87F025B8(&D_86A10B38, func_86A0B98C);
    if (obj != NULL) {
        pos = D_86A443F0.position[arg0];
        *(f32 *)&obj->model.unk_024.x = pos[0];
        *(f32 *)&obj->model.unk_024.y = 82.0f;
        *(f32 *)&obj->model.unk_024.z = pos[1];
        *(s32 *)&obj->frames = 0;
        *(s32 *)&obj->model.unk_000.unk_14 = arg0;
        *(s32 *)&obj->data = arg0;
        *(f32 *)&obj->model.unk_030.x = 0.0f;
        *(f32 *)&obj->model.unk_030.y = 0.0f;
        *(f32 *)&obj->model.unk_030.z = 0.0f;
        ModelRenderer_ClearDisplayObject(((u8 *)&obj->model));
        Model_InitDisplayObject(((u8 *)&obj->model), 0, -1, D_86A11180);
        obj->model.unk_000.unk_02 |= 8;
    }
}

void func_86A0BB40(s32 arg0, s32 arg1) {
    void *context;
    s32 temp_v0;

    if (arg0 == 5) {
        context = D_8009491C;
        temp_v0 = *(s32 *)((u8 *)context + 0x14);
        switch (temp_v0) {
        case 0:
            gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            gDPSetEnvColor(D_800D0510++, 0, 0, 0x9B, 0xFF);
            break;
        case 1:
            gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            gDPSetEnvColor(D_800D0510++, 0, 0x82, 0, 0xFF);
            break;
        case 2:
            gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            gDPSetEnvColor(D_800D0510++, 0x9B, 0, 0, 0xFF);
            break;
        case 3:
            gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            gDPSetEnvColor(D_800D0510++, 0xC3, 0x64, 0, 0xFF);
            break;
        }
        gDPSetCombine(D_800D0510++, 0x30B3FF, 0x5FFEFE38);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData(D_86A11188));
        gSPDisplayList(D_800D0510++, D_86A11184);
        GeoRender_ApplyMaterialState();
    }
}

s32 func_86A0BD34(s32 player_index, f32 *stick_x, f32 *stick_y) {
    s32 mode;

    Port_StickClaim(PORT_STICK_XY); // PORT: the stick is read here (analog to digital leaves it alone)

    if (D_800CE060[player_index].buttonsHeld & R_JPAD) {
        D_800CE060[player_index].stickXNorm = 64.0f;
        D_800CE060[player_index].stickYNorm = 0.0f;
    }
    if (D_800CE060[player_index].buttonsHeld & L_JPAD) {
        D_800CE060[player_index].stickXNorm = -64.0f;
        D_800CE060[player_index].stickYNorm = 0.0f;
    }
    if (D_800CE060[player_index].buttonsHeld & U_JPAD) {
        D_800CE060[player_index].stickXNorm = 0.0f;
        D_800CE060[player_index].stickYNorm = 64.0f;
    }
    if (D_800CE060[player_index].buttonsHeld & D_JPAD) {
        D_800CE060[player_index].stickXNorm = 0.0f;
        D_800CE060[player_index].stickYNorm = -64.0f;
    }
    if ((D_800CE060[player_index].buttonsHeld & R_JPAD) && (D_800CE060[player_index].buttonsHeld & U_JPAD)) {
        D_800CE060[player_index].stickXNorm = 45.0f;
        D_800CE060[player_index].stickYNorm = 45.0f;
    }
    if ((D_800CE060[player_index].buttonsHeld & R_JPAD) && (D_800CE060[player_index].buttonsHeld & D_JPAD)) {
        D_800CE060[player_index].stickXNorm = 45.0f;
        D_800CE060[player_index].stickYNorm = -45.0f;
    }
    if ((D_800CE060[player_index].buttonsHeld & L_JPAD) && (D_800CE060[player_index].buttonsHeld & U_JPAD)) {
        D_800CE060[player_index].stickXNorm = -45.0f;
        D_800CE060[player_index].stickYNorm = 45.0f;
    }
    if ((D_800CE060[player_index].buttonsHeld & L_JPAD) && (D_800CE060[player_index].buttonsHeld & D_JPAD)) {
        D_800CE060[player_index].stickXNorm = -45.0f;
        D_800CE060[player_index].stickYNorm = -45.0f;
    }
    if ((*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216)) > 5) {
        if (D_86A0F8E0) {
            *stick_x = (f32)(((D_800CE060[player_index].stickXNorm) * 2) * (1.0 / 64.0));
            *stick_y = (f32)-(((D_800CE060[player_index].stickYNorm) * 2) * (1.0 / 64.0));
        } else {
            *stick_x = (f32)(((D_800CE060[player_index].stickXNorm) * 2 * 6.0f / 5.0f) * (1.0 / 64.0));
            *stick_y = (f32)-(((D_800CE060[player_index].stickYNorm) * 2 * 6.0f / 5.0f) * (1.0 / 64.0));
        }
    } else {
        if (D_86A0F8E0) {
            *stick_x = (f32)(((7.0f - (*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216))) *
                         (D_800CE060[player_index].stickXNorm)) * (1.0 / 64.0));
            *stick_y = (f32)-(((7.0f - (*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216))) *
                         (D_800CE060[player_index].stickYNorm)) * (1.0 / 64.0));
        } else {
            *stick_x = (f32)(((7.0f - (*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216))) *
                         (D_800CE060[player_index].stickXNorm) * 6.0f / 5.0f) * (1.0 / 64.0));
            *stick_y = (f32)-(((7.0f - (*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216))) *
                         (D_800CE060[player_index].stickYNorm) * 6.0f / 5.0f) * (1.0 / 64.0));
        }
    }
    switch (player_index) {
    default:
        break;
    case 0:
        if ((D_86A46548->session->unk_2180) != 4 && ((D_86A46548->session->unk_2182) & 1)) {
            return;
        }
        break;
    case 1:
        if ((D_86A46548->session->unk_2180) != 4 && ((D_86A46548->session->unk_2182) & 2)) {
            return;
        }
        break;
    case 2:
        if ((D_86A46548->session->unk_2180) != 4 && ((D_86A46548->session->unk_2182) & 4)) {
            return;
        }
        break;
    case 3:
        if ((D_86A46548->session->unk_2180) != 4 && ((D_86A46548->session->unk_2182) & 8)) {
            return;
        }
        break;
    }
    D_800CE060[player_index].stickXNorm = 0.0f;
    D_800CE060[player_index].stickYNorm = 0.0f;
    mode = (s8)D_86A46548->session->unk_2181;
    switch (mode) {
    case 0:
        D_86A443F0.unk_16A4 = 1;
        mode = (s8)D_86A46548->session->unk_2181;
        break;
    case 1:
        D_86A443F0.unk_16A4 = 1;
        mode = (s8)D_86A46548->session->unk_2181;
        break;
    case 2:
        D_86A443F0.unk_16A4 = 1;
        mode = (s8)D_86A46548->session->unk_2181;
        break;
    case 3:
        if (D_86A443F0.unk_0000 < (D_86A0F8E4) * 40) {
            if (func_86A0C9AC(player_index)) {
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
            }
        }
        D_86A443F0.unk_16A4 = 130;
        mode = (s8)D_86A46548->session->unk_2181;
        break;
    }
    switch (mode) {
    case 0:
        if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) == 0) {
            switch ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 232))) {
            case 0:
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 0;
                break;
            case 1: {
                    if (guRandom() % 100 < 30) {
                        (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                    }
                    mode = ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 0x16C0))++ >= 91);
                    if (mode) {
                        (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                    }
                    if (D_86A443F0.unk_0000 < (D_86A0F8E4) * 3) {
                        (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                    }
                    break;
                }
            case 2:
            case 3:
            case 4:
            case 5:
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                break;
            }
        } else if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) == 1) {
            (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 0x16C0)) = 0;
            if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 232)) == 0) {
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 0;
            }
        }
        break;
    case 1:
        if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) == 0) {
            switch ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 232))) {
            case 0:
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 0;
                break;
            case 1:
            case 2:
                if (guRandom() % 100 < 10 && (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 0x16C0)) == 0) {
                    (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                }
                break;
            case 3:
            case 4:
            case 5:
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                break;
            }
        } else if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) == 1) {
            (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 0x16C0)) = 0;
            if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 232)) == 0) {
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 0;
            }
        }
        break;
    case 2:
        if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) == 0) {
            switch ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 232))) {
            case 0:
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 0;
                break;
            case 1:
            case 2: {
                    mode = ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 0x16C0))++ >= 31);
                    if (mode) {
                        (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                    }
                    if (D_86A443F0.unk_0000 < D_86A0F8E4 * 3) {
                        (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                    }
                    break;
                }
            case 3:
            case 4:
            case 5:
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                break;
            }
        } else if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) == 1) {
            (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 0x16C0)) = 0;
            if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 232)) == 0) {
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 0;
            }
        }
        break;
    case 3:
        if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) == 0) {
            switch ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 232))) {
            case 0:
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 0;
                break;
            case 1:
            case 2:
            case 3: {
                    mode = ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 0x16C0))++ >= 31);
                    if (mode) {
                        (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                    }
                    if (D_86A443F0.unk_0000 < D_86A0F8E4 * 3) {
                        (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                    }
                    break;
                }
            case 4:
            case 5:
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 1;
                break;
            }
        } else if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) == 1) {
            (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 0x16C0)) = 0;
            if ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 232)) == 0) {
                (*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52)) = 0;
            }
        }
        break;
    }
    switch ((*(s32 *)((u8 *)&D_86A443F0 + player_index * 4 + 52))) {
    case 0:
        func_86A0C7B4(player_index);
        break;
    case 1:
        func_86A0C8DC(player_index);
        break;
    }
    if ((*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216)) > 5) {
        if (D_86A0F8E0) {
            *stick_x = (f32)(((D_800CE060[player_index].stickXNorm) * 2) * (1.0 / 64.0));
            *stick_y = (f32)-(((D_800CE060[player_index].stickYNorm) * 2) * (1.0 / 64.0));
        } else {
            *stick_x = (f32)(((D_800CE060[player_index].stickXNorm) * 2 * 6.0f / 5.0f) * (1.0 / 64.0));
            *stick_y = (f32)-(((D_800CE060[player_index].stickYNorm) * 2 * 6.0f / 5.0f) * (1.0 / 64.0));
        }
    } else {
        if (D_86A0F8E0) {
            *stick_x = (f32)(((7.0f - (*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216))) *
                         (D_800CE060[player_index].stickXNorm)) * (1.0 / 64.0));
            *stick_y = (f32)-(((7.0f - (*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216))) *
                         (D_800CE060[player_index].stickYNorm)) * (1.0 / 64.0));
        } else {
            *stick_x = (f32)(((7.0f - (*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216))) *
                         (D_800CE060[player_index].stickXNorm) * 6.0f / 5.0f) * (1.0 / 64.0));
            *stick_y = (f32)-(((7.0f - (*(f32 *)((u8 *)&D_86A443F0 + player_index * 4 + 216))) *
                         (D_800CE060[player_index].stickYNorm) * 6.0f / 5.0f) * (1.0 / 64.0));
        }
    }
}

void func_86A0C7B4(s32 arg0) {
    Vec2f value;
    f32 delta;
    f32 *position;

    if (func_86A0CF80(&D_86A443F0.unk_1684[arg0][0], &D_86A443F0.unk_1684[arg0][1], arg0) > 0.0f) {
        position = D_86A443F0.position[arg0];
        delta = D_86A443F0.unk_1684[arg0][0] - position[0];
        D_86A0F004[27].x = delta;
        D_86A0F004[18].x = delta;
        delta = D_86A443F0.unk_1684[arg0][1] - position[1];
        D_86A0F004[27].y = delta;
        D_86A0F004[18].y = delta;
        if (position[0] > 0.0f) {
            value = D_86A0F004[func_86A0C9B4(arg0, 0) + 18];
        } else {
            value = D_86A0F004[func_86A0C9B4(arg0, 0) + 27];
        }
        func_86A0CED8(&D_800CE060[arg0].stickXNorm, &D_800CE060[arg0].stickYNorm, value.x, value.y);
    }
}

void func_86A0C8DC(s32 arg0) {
    Local local;
    s32 temp_v0;
    if (D_86A443F0.position[arg0][0] > 0.0f) {
        temp_v0 = func_86A0C9B4(arg0, 1);
        local.pair = *(Pair *)&D_86A0F004[temp_v0];
    } else {
        temp_v0 = func_86A0C9B4(arg0, 1);
        local.pair = *(Pair *)&D_86A0F004[temp_v0 + 9];
    }
    func_86A0CED8(
        &D_800CE060[arg0].stickXNorm,
        &D_800CE060[arg0].stickYNorm,
        local.pair.unk0,
        local.pair.unk4
    );
}

s32 func_86A0C9AC(s32 arg0) {} // The retail stub leaves the return register unset.

// Marches nine directions from the player's position while the unk_0E84 entries move, dropping a
// direction once it hits CollisionBounds_ContainsPoint. Returns the first direction still clear.
// lane is only set for arg1 == 0 or 1; retail reads it uninitialized for other values.
s32 func_86A0C9B4(s32 arg0, s32 arg1) {
    f32 x;
    f32 z;
    s32 alive[9];
    s32 saved[9];
    s32 lane;
    f32 dirs[9][2];
    f32 tz;
    f32 tx;
    s32 i;
    s32 step;

    if (D_86A443F0.position[arg0][0] > 0.0f) {
        if (arg1 == 1) {
            lane = 0;
        }
        if (arg1 == 0) {
            lane = 2;
        }
    } else {
        if (arg1 == 1) {
            lane = 1;
        }
        if (arg1 == 0) {
            lane = 3;
        }
    }
    for (i = 0; i < 9; i++) {
        saved[i] = 1;
        alive[i] = 1;
        func_86A0CED8(&tx, &tz, D_86A0F004[lane * 9 + i].x, D_86A0F004[lane * 9 + i].y);
        if (D_86A443F0.unk_00D8[arg0] > 5.0f) {
            dirs[i][0] = 2 * tx * 0.015625;
            dirs[i][1] = -(2 * tz * 0.015625);
        } else {
            dirs[i][0] = (7.0f - D_86A443F0.unk_00D8[arg0]) * tx * 0.015625;
            dirs[i][1] = -((7.0f - D_86A443F0.unk_00D8[arg0]) * tz * 0.015625);
        }
    }
    for (i = 0; i < D_86A443F0.unk_0EC0; i++) {
        D_86A443F0.unk_16A8[i][0] = D_86A443F0.unk_0E84[i][0];
        D_86A443F0.unk_16A8[i][1] = D_86A443F0.unk_0E84[i][1];
    }
    for (step = 0; step < D_86A443F0.unk_16A4; step++) {
        if (alive[0] + alive[1] + alive[2] + alive[3] + alive[4] + alive[5] + alive[6] + alive[7] + alive[8] == 0) {
            break;
        }
        for (i = 0; i < 9; i++) {
            saved[i] = alive[i];
        }
        for (i = 0; i < D_86A443F0.unk_0EC0; i++) {
            D_86A443F0.unk_16A8[i][0] += D_86A443F0.unk_0E84[i][2];
        }
        for (i = 0; i < 9; i++) {
            if (alive[i] == 0) {
                continue;
            }
            x = D_86A443F0.position[arg0][0] + dirs[i][0] * (step + 1);
            z = D_86A443F0.position[arg0][1] + dirs[i][1] * (step + 1);
            if (x < -170.0f) {
                x = -170.0f;
            }
            if (170.0f < x) {
                x = 170.0f;
            }
            if (z < -150.0f) {
                if (arg1 == 1) {
                    break;
                }
                if (arg1 == 0) {
                    continue;
                }
                z = -150.0f;
            }
            if (125.0f < z) {
                if (arg1 == 0) {
                    break;
                }
                if (arg1 == 1) {
                    continue;
                }
                z = 125.0f;
            }
            if (CollisionBounds_ContainsPoint(x, z)) {
                alive[i] = 0;
            }
        }
    }
    if (alive[0] + alive[1] + alive[2] + alive[3] + alive[4] + alive[5] + alive[6] + alive[7] + alive[8] == 0) {
        for (i = 0; i < 9; i++) {
            alive[i] = saved[i];
        }
    }
    for (i = 0; i < 9; i++) {
        if (alive[i] != 0) {
            return i;
        }
    }
    return 0;
}

void func_86A0CED8(f32 *arg0, f32 *arg1, f32 arg2, f32 arg3) {
    f32 var_fv1;
    f64 temp_fv0;

    if ((arg2 == 0.0f) && (arg3 == 0.0f)) {
        *arg0 = 0.0f;
        *arg1 = 0.0f;
        return;
    }
    var_fv1 = sqrtf((arg2 * arg2) + (arg3 * arg3));
    if (var_fv1 < 0.01f) {
        var_fv1 = 0.01f;
    }
    temp_fv0 = (f64) var_fv1;
    *arg0 = (f32) (((f64) arg2 * 64.0) / temp_fv0);
    *arg1 = (f32) -(((f64) arg3 * 64.0) / temp_fv0);
}

// PORT: v0 (f0) unreachable when the difficulty byte (+0x2181) is outside 0..3.
f32 func_86A0CF80(f32 *arg0, f32 *arg1, s32 arg2) {
    s32 i, best, priority, preferred;
    s32 queued = *(s32 *)((u8 *)&D_86A443F0 + arg2 * 4 + 3608);
    f32 x, z, cx, cz, distance, dx, dz, candidate;
    preferred = 0;
    if (D_86A443F0.unk_1680 <= 0) return -100.0f;
    switch ((s8)D_86A46548->session->unk_2181) {
    case 0:
        x = D_86A443F0.position[arg2][0];
        z = D_86A443F0.position[arg2][1];
        cx = *(f32 *)(D_86A443F0.unk_0EC4);
        *arg0 = cx;
        cz = *(f32 *)(D_86A443F0.unk_0EC4 + 4);
        *arg1 = cz;
        distance = (x - cx) * (x - cx) + (z - cz) * (z - cz);
        best = sDelibirdItems[*(s32 *)(D_86A443F0.unk_0EC4 + 16)].unk_00;
        for (i = 1; i < D_86A443F0.unk_1680; i++) {
            cx = *(f32 *)(D_86A443F0.unk_0EC4 + i * 20);
            cz = *(f32 *)(D_86A443F0.unk_0EC4 + i * 20 + 4);
            priority = sDelibirdItems[*(s32 *)(D_86A443F0.unk_0EC4 + i * 20 + 16)].unk_00;
            if (priority < best || (best == priority && ((dx = x-cx, dz = z-cz, dx*dx+dz*dz) < distance))) {
                *arg0 = cx;
                *arg1 = cz;
                dx = x - cx; dz = z - cz; distance = dx * dx + dz * dz; best = priority;
            }
        }
        return distance;

    case 1:
        x = D_86A443F0.position[arg2][0];
        z = D_86A443F0.position[arg2][1];
        cx = *(f32 *)(D_86A443F0.unk_0EC4);
        *arg0 = cx;
        cz = *(f32 *)(D_86A443F0.unk_0EC4 + 4);
        *arg1 = cz;
        distance = (x - cx) * (x - cx) + (z - cz) * (z - cz);

        for (i = 1; i < D_86A443F0.unk_1680; i++) {
            cx = *(f32 *)(D_86A443F0.unk_0EC4 + i * 20);
            cz = *(f32 *)(D_86A443F0.unk_0EC4 + i * 20 + 4);
            dx = x - cx; dz = z - cz; candidate = dx * dx + dz * dz;
            if (candidate < distance) {
                *arg0 = cx;
                *arg1 = cz;
                distance = candidate;
            }
        }
        return distance;

    case 2:
        x = D_86A443F0.position[arg2][0];
        z = D_86A443F0.position[arg2][1];
        cx = *(f32 *)(D_86A443F0.unk_0EC4);
        *arg0 = cx;
        cz = *(f32 *)(D_86A443F0.unk_0EC4 + 4);
        *arg1 = cz;
        distance = (x - cx) * (x - cx) + (z - cz) * (z - cz);
        best = sDelibirdItems[*(s32 *)(D_86A443F0.unk_0EC4 + 16)].unk_00;
        for (i = 1; i < D_86A443F0.unk_1680; i++) {
            cx = *(f32 *)(D_86A443F0.unk_0EC4 + i * 20);
            cz = *(f32 *)(D_86A443F0.unk_0EC4 + i * 20 + 4);
            priority = sDelibirdItems[*(s32 *)(D_86A443F0.unk_0EC4 + i * 20 + 16)].unk_00;
            if (priority > best || (best == priority && ((dx = x-cx, dz = z-cz, dx*dx+dz*dz) < distance))) {
                *arg0 = cx;
                *arg1 = cz;
                dx = x - cx; dz = z - cz; distance = dx * dx + dz * dz; best = priority;
            }
        }
        return distance;

    case 3:
        if (*(s32 *)((u8 *)&D_86A443F0 + arg2 * 4 + 232) != 0) {
            preferred = sDelibirdItems[*(s32 *)((u8 *)&D_86A443F0 + arg2 * 4 + 248)].unk_00;
        } else if (queued > 0) {
            preferred = sDelibirdItems[*(s32 *)((u8 *)&D_86A443F0 + arg2 * 792 + queued * 4 + 436)].unk_00;
        }
        if (preferred < 50) preferred = 0; // PORT: was == 20 (the candy); nor for the doll and the food can
        x = D_86A443F0.position[arg2][0];
        z = D_86A443F0.position[arg2][1];
        cx = *(f32 *)(D_86A443F0.unk_0EC4);
        *arg0 = cx;
        cz = *(f32 *)(D_86A443F0.unk_0EC4 + 4);
        *arg1 = cz;
        distance = (x - cx) * (x - cx) + (z - cz) * (z - cz);

        best = sDelibirdItems[*(s32 *)(D_86A443F0.unk_0EC4 + 16)].unk_00;
        for (i = 1; i < D_86A443F0.unk_1680; i++) {
            cx = *(f32 *)(D_86A443F0.unk_0EC4 + i * 20);
            cz = *(f32 *)(D_86A443F0.unk_0EC4 + i * 20 + 4);
            priority = sDelibirdItems[*(s32 *)(D_86A443F0.unk_0EC4 + i * 20 + 16)].unk_00;
            if (preferred != 0) {
                if ((best == preferred && ((dx = x-cx, dz = z-cz, dx*dx+dz*dz) < distance)) ||
                    (best != preferred && best < priority)) {
                    dx = x-cx; dz = z-cz;
                    candidate = dx*dx+dz*dz;
                    distance = candidate; *arg0 = cx; *arg1 = cz;
                    best = priority;
                }
            } else if (priority > best || (best == priority && ((dx = x-cx, dz = z-cz, dx*dx+dz*dz) < distance))) {
                *arg0 = cx; *arg1 = cz;
                dx=x-cx; dz=z-cz;
                distance=dx*dx+dz*dz; best=priority;
            }
        }
        return distance;
    }
}
