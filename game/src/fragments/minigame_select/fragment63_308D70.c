#include "global.h"
#include "fragment63.h"
#include "4CC20.h"
#include "3280.h"
#include "3A00.h"
#include "3FBE0.h"
#include "36300.h"
#include "7A50.h"
#include "40600.h"
#include "audio_cue_dispatch.h"
#include "8470.h"
#include "fragment64_shared.h"
#include "geo.h"
#include "controller.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 ModelAnim_IsEventTrackDone(u8 *arg0); // PORT: as defined in src/3EA20.c
s32 ModelAnim_IsFinished(void*);
s32 ModelAnim_SetSpeed(u8 *arg0, s32 arg1); // PORT: as defined in src/3EA20.c
void Audio_PlaySoundForPlayer(u16, u8, void*);


/* PORT: this file is the select screen's twelve-game picker (D_87E1BA20->unk_734, D_87E1EB90), typed with
 * MinigameSelectGameMenu and its records (fragment63.h); it read them at N64 offsets and kept pointers in s32. */

#define MENU D_87E1EB90
#define SLOT ((MinigameModelSlot *)D_87F119DC)

static s32 motion_busy(u8 *motion) { // the interpolation record's word at 0x84 is nonzero while it moves
    return *(s32 *)(motion + 0x84);
}

s32 func_87E05400(u32 arg0) {
    s32 var_v1;
    MinigameSelectGameCursor *cursor = &MENU->cursors[0];

    var_v1 = motion_busy(cursor->motion) == 0;
    if ((arg0 >= 2U) && (var_v1 == 0) && (*(u32 *)(cursor->motion + 0x6C) >= *(u32 *)(cursor->motion + 0x70) / arg0)) {
        var_v1 = 1;
    }
    return var_v1;
}

extern void func_87F0B1A4(u8 *arg0, f32 *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5, s32 arg6);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32DC40.c

// Moves the cursor onto a card. Without a card yet, the cursor's model jumps to the card's position (x -10, y +28);
// on a new card it records it and starts an interpolation there (priority 7). Both cursor models are shown only
// while a player chooses (mode 1).
void func_87E05458(MinigameModelSlot *arg0) {
    MinigameSelectGameCursor *root = &MENU->cursors[0];

    if (root->target == NULL) {
        root->slot->model.unk_024 = arg0->model.unk_024;
        root->slot->model.unk_024.x += -10.0f;
        root->slot->model.unk_024.y += 28.0f;
    }
    if (root->target != arg0) {
        root->target = arg0;
        func_87F0B1A4(root->motion, &root->slot->model.unk_024.x, arg0->model.unk_024.x + -10.0f,
                      arg0->model.unk_024.y + 28.0f, arg0->model.unk_024.z, 7, 0);
    }
    if (MENU->mode == 1) {
        MENU->cursors[0].slot->model.unk_000.unk_01 |= 1;
        MENU->cursors[1].slot->model.unk_000.unk_01 |= 1;
    } else {
        MENU->cursors[0].slot->model.unk_000.unk_01 &= ~1;
        MENU->cursors[1].slot->model.unk_000.unk_01 &= ~1;
    }
}

#define SINS_87E055B0(x) D_80087E50[(u16)(x) >> 4]
extern s32 func_87F0B4AC(void *, f32 *, f32 *, s16 *);
#define ROUND_87E055B0(x) ((x) >= 0.0f ? (s32)((x) + 0.5f) : (s32)((x) - 0.5f))
#define DEG_87E055B0(d) ROUND_87E055B0((d) * 182.04167f)
void func_87E055B0(void) {
    MinigameSelectGameCursor *obj = (MinigameSelectGameCursor *)SLOT->model.unk_000.unk_14;
    MinigameModelSlot *src;

    switch (obj->kind) {
        case 0:
            func_87F0B4AC(obj->motion, &SLOT->model.unk_024.x, &SLOT->model.unk_030.x, &SLOT->model.unk_01E.x);
            if (motion_busy(obj->motion) == 0) {
                src = obj->target;
                if (src != NULL) {
                    SLOT->model.unk_024 = src->model.unk_024;
                    SLOT->model.unk_024.x += -10.0f;
                    SLOT->model.unk_024.y += 28.0f;
                }
            }
            break;
        case 1:
            SLOT->model.unk_024 = obj->target->model.unk_024;
            SLOT->model.unk_024.x += -10.0f;
            SLOT->model.unk_024.y += -5.0f;
            SLOT->model.unk_01E.z = DEG_87E055B0(SINS_87E055B0(DEG_87E055B0((f32)(SLOT->frames % 360) * 5.0f)) * 10.0f);
            break;
    }
}

extern u8 *Texture_GetData(u8 *);
extern void GeoRender_ApplyMaterialState(void);
void func_87E05874(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameSelectGameCursor *cursor;

    if (arg0 == 5) {
        context = D_8009491C;
        cursor = (MinigameSelectGameCursor *)context->unk_000.unk_14;
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        gSPSegment(D_800D0510++, 0xF, Texture_GetData(cursor->texture));
        gSPDisplayList(D_800D0510++, cursor->displayList);
        GeoRender_ApplyMaterialState();
    }
}

// The banner's twelve game icons: the selected one fades in, the others out.
void func_87E05944(void) {
    MinigameSelectGameBanner *banner = SLOT->data;
    s32 i;

    for (i = 0; i != 12; i++) {
        MinigameSelectGameIcon *icon = &banner->icons[i];
        if (i == MENU->selected) {
            if (icon->alpha >= 0xE7) {
                icon->alpha = 0xFF;
            } else {
                icon->alpha += 0x19;
            }
        } else {
            if (icon->alpha < 0x19) {
                icon->alpha = 0;
            } else {
                icon->alpha -= 0x19;
            }
        }
    }
    func_87F0B4AC(banner->motion, &SLOT->model.unk_024.x, &SLOT->model.unk_030.x, &SLOT->model.unk_01E.x);
}

void func_87E059F4(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameModelSlot *slot;
    MinigameSelectGameBanner *banner;

    if (arg0 == 5) {
        context = D_8009491C;
        slot = (MinigameModelSlot *)context->unk_000.unk_14;
        banner = slot->data;
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        gSPSegment(D_800D0510++, 0xF, ((GfxImage *)banner->image)->img_p);
        gSPDisplayList(D_800D0510++, banner->displayList);
        GeoRender_ApplyMaterialState();
    }
}

extern void func_87F0B0FC(void *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4);
extern void func_87F0B154(void *arg0);

void func_87E05AB0(void) {
    MinigameSelectGameCard *card = SLOT->data;
    Vec3f saved_position;
    u8 alpha;

    func_87F0B4AC(card->motion, &SLOT->model.unk_024.x, &SLOT->model.unk_030.x, &SLOT->model.unk_01E.x);
    if (MENU->selected == card->index) {
        if (SLOT->model.unk_03C.r < 230) {
            SLOT->model.unk_03C.r += 25;
        } else {
            SLOT->model.unk_03C.r = 255;
        }
        func_87F0B0FC(card->motion, 0, 15.0f, 5.0f, 6);
        saved_position = SLOT->model.unk_024;
        SLOT->model.unk_024.z += 15.0f;
        func_87E05458(SLOT);
        SLOT->model.unk_024 = saved_position;
    } else {
        SLOT->model.unk_03C.r -= 25;
        if (SLOT->model.unk_03C.r < 200) {
            SLOT->model.unk_03C.r = 200;
        }
        func_87F0B154(card->motion); // PORT: retail calls it with no argument; $a0 still holds the card (its motion)
    }
    alpha = SLOT->model.unk_03C.r;
    SLOT->model.unk_03C.b = alpha;
    SLOT->model.unk_03C.g = alpha;
}

void func_87E05BF0(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameModelSlot *slot;
    MinigameSelectGameCard *card;

    if (arg0 == 5) {
        context = D_8009491C;
        slot = (MinigameModelSlot *)context->unk_000.unk_14;
        card = slot->data;
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0x50FFFF, -0xDC8);
        gDPSetEnvColor(D_800D0510++, slot->model.unk_03C.r, slot->model.unk_03C.g, slot->model.unk_03C.b, 0xFF);
        gSPSegment(D_800D0510++, 0xF, ((GfxImage *)card->image)->img_p);
        gSPDisplayList(D_800D0510++, card->displayList);
        GeoRender_ApplyMaterialState();
    }
}

extern Func80041FA0State D_87E1A174;
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
void func_87E05CE4(SceneLoadContext *arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4) {
    Func80041FA0State temp_a2 = D_87E1A174;
    func_80041FA0(arg0, (u16)arg1, temp_a2);
    SceneLoader_WaitModelLoad(arg0);
    Model_InitDisplayObject(arg2, 0, 0, PokeIcon_GetLoadedGeometry(arg0)); // PORT: was loadedModel->geometry[0] at N64 offsets
    ModelAnim_SetResourceAnimation(arg0, arg2, arg3);
    ModelAnim_SetEventTrack(arg2, arg4);
}

// The two Pokémon of the selected game: a new game reloads them (D_87E19F64), the current one plays an idle
// animation picked at random (or its "chosen" animation, 0x14, once the game is confirmed) and now and then an event
// track.
void func_87E05D74(void) {
    MinigameSelectGamePokemon *obj = SLOT->data;
    MinigameSelectPokemonPose *entry;
    u8 *model = (u8 *)&SLOT->model;
    s32 r;

    func_87F0B4AC(obj->motion, &SLOT->model.unk_024.x, &SLOT->model.unk_030.x, &SLOT->model.unk_01E.x);
    if (obj->game == MENU->selected) {
        entry = D_87E19F64[obj->game][obj->which];
        if (SLOT->model.unk_000.unk_01 & 1) {
            if (MENU->phase == 2) {
                ModelAnim_SetSpeed(model, 0x20000);
            }
            if (ModelAnim_IsFinished(model)) {
                if (MENU->phase == 2) {
                    ModelAnim_SetResourceAnimation(obj->icon, model, entry->chosenAnimation);
                } else {
                    r = Math_NextLcg() & 3;
                    ModelAnim_SetResourceAnimation(obj->icon, model, -1);
                    ModelAnim_SetResourceAnimation(obj->icon, model, entry->animations[r]);
                    ModelAnim_SetEventTrack(model, -1);
                    ModelAnim_SetEventTrack(model, entry->eventTracks[r]);
                }
            }
            // The redundant second 0x7C test is in the retail branch sequence.
            if ((SLOT->model.unk_054.unk_04 == 0) || ((SLOT->model.unk_054.unk_04 != 0) && ModelAnim_IsEventTrackDone(model))) {
                if (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f < (f64)0.05f) {
                    ModelAnim_SetEventTrack(model, -1);
                    ModelAnim_SetEventTrack(model, entry->idleEventTrack);
                }
            }
        }
    } else {
        obj->game = MENU->selected;
        if (obj->game != -1) {
            entry = D_87E19F64[obj->game][obj->which];
        } else {
            entry = NULL;
        }
        if (entry != NULL) {
            ModelRenderer_ClearDisplayObject(model);
            func_87E05CE4(obj->icon, entry->species, model, entry->animations[0], entry->eventTracks[0]);
            SLOT->model.unk_024 = entry->position;
            SLOT->model.unk_01E = entry->rotation;
            SLOT->model.unk_030.x = SLOT->model.unk_030.y = SLOT->model.unk_030.z = entry->scale;
            SLOT->model.unk_000.unk_01 |= 1;
        } else {
            SLOT->model.unk_000.unk_01 &= ~1;
        }
    }
}

void func_87F024CC(void);
// PORT: the pool sizes were the N64 slot size (0x18C) times the count
void func_87E06068(MinigameSelectGameMenu *arg0) {
    func_87F024CC();
    func_87F0252C(&D_87E1B9C0, &arg0->pool, main_pool_alloc(13 * sizeof(MinigameModelSlot), 0), 0xD);
    func_87F0252C(&D_80126420, &arg0->pokemonPool, main_pool_alloc(2 * sizeof(MinigameModelSlot), 0), 2);
    func_87F0252C(&D_87E1B9D8, &arg0->cursorPool, main_pool_alloc(2 * sizeof(MinigameModelSlot), 0), 2);
}

extern void func_87F0AFD0(void *, void *, void *, void *);

// The cursor (kind 0, its texture showing which controller chooses) and its shadow (kind 1), which follows it.
void func_87E06100(MinigameSelectGameMenu *arg0) {
    s32 i;
    s32 port;
    s32 entry;
    MinigameSelectGameCursor *cursor;
    MinigameModelSlot *slot;
    MinigameModelSlot *first = NULL;

    for (i = 0; i != 2; i++) {
        cursor = &arg0->cursors[i];
        slot = func_87F025B8(&arg0->cursorPool, (void *)func_87E055B0);
        if (slot != NULL) {
            arg0->cursorSlot = slot;
            ModelRenderer_ClearDisplayObject(&slot->model);
            Model_InitDisplayObject((u8 *)&slot->model, 0, -1, arg0->cursorModel);
            slot->model.unk_000.unk_14 = (intptr_t)cursor;
            cursor->slot = slot;
            switch (i) {
            case 0:
                cursor->target = NULL;
                slot->model.unk_030.x = 0.8f;
                slot->model.unk_030.y = 0.8f;
                slot->model.unk_030.z = 0.8f;
                port = arg0->port;
                first = slot;
                if ((port >= 0) && (port < 4)) {
                    entry = ((arg0->session[0x2182] & (1 << port)) ? 6 : 2) + port;
                } else {
                    entry = 1;
                }
                cursor->texture = ResourceManager_GetTexture(0x1B2, entry);
                break;
            case 1:
                cursor->target = first;
                break;
            }
            func_87F0AFD0(cursor->motion, &slot->model.unk_024, &slot->model.unk_030, &slot->model.unk_01E);
            cursor->slot->model.unk_000.unk_01 &= ~1;
        }
    }
}

extern void func_87F0B24C(u8 *arg0, f32 *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5, s32 arg6);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32DC40.c
extern void func_87F0B2F4(u8 *arg0, f32 *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5, s32 arg6);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32DC40.c

void func_87E06290(MinigameSelectGameMenu *arg0) {
    MinigameSelectPokemonPose *pose;
    MinigameSelectGameCard *card;
    MinigameSelectGamePokemon *pokemon;
    MinigameModelSlot *obj;
    s32 i;

    func_87F02684(&arg0->cursorPool);
    func_87F02684(&arg0->pokemonPool);
    func_87F02684(&arg0->pool);
    for (i = 0; i < 1; i++) {
        obj = func_87F025B8(&arg0->pool, (void *)func_87E05944);
        if (NULL != obj) {
            ModelRenderer_ClearDisplayObject(&obj->model);
            Model_InitDisplayObject((u8 *)&obj->model, 0, -1, arg0->bannerModel);
            obj->model.unk_000.unk_14 = (intptr_t)obj;
            obj->flags |= 0x10000000;
            obj->data = &arg0->banner;
            obj->model.unk_024.y = 240.0f;
            func_87F0AFD0(arg0->banner.motion, &obj->model.unk_024, &obj->model.unk_030, &obj->model.unk_01E);
            func_87F0B1A4(arg0->banner.motion, &obj->model.unk_024.x, 0, 89.5f, 0.0f, 0x14, 0);
        }
    }
    for (i = 0; i < 12; i++) {
        card = &arg0->cards[i];
        obj = func_87F025B8(&arg0->pool, (void *)func_87E05AB0);
        if (obj != NULL) {
            ModelRenderer_ClearDisplayObject(&obj->model);
            Model_InitDisplayObject((u8 *)&obj->model, 0, -1, arg0->cardModel);
            obj->model.unk_000.unk_14 = (intptr_t)obj;
            obj->flags |= 0x20000000;
            obj->data = card;
            obj->model.unk_024.x = D_87E19FC4[i][0];
            obj->model.unk_024.y = D_87E19FC4[i][1];
            obj->model.unk_024.z = D_87E19FC4[i][2];
            obj->model.unk_030.x = 0.625f;
            obj->model.unk_030.y = 0.625f;
            obj->model.unk_030.z = 0.625f;
            if (i == arg0->selected) {
                obj->model.unk_03C.rgba = 0xFFFFFFFF;
            } else {
                obj->model.unk_03C.rgba = 0xC8C8C8FF;
            }
            func_87F0AFD0(card->motion, &obj->model.unk_024, &obj->model.unk_030, &obj->model.unk_01E);
            func_87F0B1A4(card->motion, &obj->model.unk_024.x, D_87E1A054[i][0], D_87E1A054[i][1], D_87E1A054[i][2], 0x14, 0);
        }
    }
    for (i = 0; i < 2; ++i) {
        pokemon = &arg0->pokemon[i];
        pose = D_87E19F64[arg0->selected][i];
        obj = func_87F025B8(&arg0->pokemonPool, (void *)func_87E05D74);
        if (NULL != obj) {
            pokemon->game = arg0->selected;
            ModelRenderer_ClearDisplayObject(&obj->model);
            obj->data = pokemon;
            obj->flags |= 0x40000000;
            if (NULL != pose) {
                func_87E05CE4(pokemon->icon, pose->species, (u8 *)&obj->model, pose->animations[0], pose->eventTracks[0]);
                obj->model.unk_024 = pose->position;
                obj->model.unk_01E = pose->rotation;
                obj->model.unk_030.x = 0.0f;
                obj->model.unk_030.y = 0.0f;
                obj->model.unk_030.z = 0.0f;
            }
            func_87F0AFD0(pokemon->motion, &obj->model.unk_024, &obj->model.unk_030, &obj->model.unk_01E);
            if (NULL != pose) {
                func_87F0B24C(pokemon->motion, &obj->model.unk_030.x, pose->scale, pose->scale, pose->scale, 0x14, 0);
            } else {
                obj->model.unk_000.unk_01 &= ~1;
            }
        }
    }
    func_87E06100(arg0);
}

extern void GfxImage_FillRectangle(Gfx **, s32, s32, s32, s32, s32);

// Draws the banner: its panel, then the twelve game icons at their fade alphas.
void func_87E0664C(MinigameSelectGameMenu *arg0) {
    s32 i;
    GfxImage *image = arg0->banner.image;

    GfxImage_SetRenderTarget(&D_800D0510, image);
    GfxImage_FillRectangle(&D_800D0510, 0, 0, image->width, image->height, 0);
    func_87F0BD48(&arg0->panel);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x00504340, 0);
    gDPSetCombine(D_800D0510++, 0x30D261, 0x55A6FF7F);
    gDPSetPrimColor(D_800D0510++, 0, 0, 255, 240, 200, 255);
    for (i = 0; i != 0xC; i++) {
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 100, 60, 0, arg0->banner.icons[i].alpha);
        Texture_Draw(9, 3, arg0->banner.icons[i].texture, 0, 0);
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
}

u32 func_87E067F0(s32 arg0, s32 arg1) {
    extern u32 D_87E19B4C[];
    return D_87E19B4C[arg0];
}

// Draws each card's picture into its render target.
void func_87E06808(MinigameSelectGameMenu *arg0) {
    MinigameSelectGameCard *card = arg0->cards;
    s32 i;

    for (i = 0; i != 0xC; i += 1, card++) {
        GfxImage_SetRenderTarget(&D_800D0510, card->image);
        GfxImage_FillCurrent(&D_800D0510, 0xFFFE);
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
        Texture_Draw(0, 0, ResourceManager_GetTexture(0x172, func_87E067F0(i, card->unk_88)), 0, 0);
    }
}

void func_87E06908(void) {
    ResourceManager_LoadTextureFile(0x18B);
    ResourceManager_LoadTextureFile(0x177);
    ResourceManager_LoadTextureFile(0x176);
    ResourceManager_LoadTextureFile(0x17F);
    ResourceManager_LoadTextureFile(0x184);
    ResourceManager_LoadTextureFile(0x193);
    ResourceManager_LoadTextureFile(0x18C);
    ResourceManager_LoadTextureFile(0x190);
    ResourceManager_LoadTextureFile(0x195);
    ResourceManager_LoadTextureFile(0x198);
    ResourceManager_LoadTextureFile(0x19B);
    ResourceManager_LoadTextureFile(0x1A1);
    ResourceManager_LoadTextureFile(0x172);
    ResourceManager_LoadTextureFile(0x1BF);
    ResourceManager_LoadTextureFile(0x169);
    ResourceManager_LoadTextureFile(0x1B2);
}

extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern Gfx *func_87F08E7C(u16, u16, u8, u8, s32);

// The banner: its model, display list and panel, and the twelve icons' textures (hidden at first).
void func_87E069A4(MinigameSelectGameMenu *arg0) {
    static const s16 files[12] = { 0x18B, 0x190, 0x18C, 0x195, 0x176, 0x198, 0x17F, 0x19B, 0x1A1, 0x177, 0x193, 0x184 };
    void *state;
    s32 i;

    state = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->bannerModel = process_geo_layout(state, &D_87E19AB0);
    MainPool_FinalizeAllocation(state);
    arg0->banner.displayList = func_87F08E7C(0x102, 0x17, 0, 2, 0xF000000);
    func_87F0BD30(&arg0->panel, 0x102, 0x17, 0xFFC85AFF);
    for (i = 0; i < 12; i++) {
        arg0->banner.icons[i].alpha = 0;
    }
    for (i = 0; i < 12; i++) {
        arg0->banner.icons[i].texture = ResourceManager_GetTexture(files[i], 0);
    }
}

void func_87E06B18(MinigameSelectGameMenu *arg0) {
    arg0->banner.image = GfxImage_Allocate(0, 2, 0x102, 0x17, 0);
}

extern SceneLoadContext *PokeIcon_AllocLoadContext(u32 flags); // PORT: as defined in src/41B60.c
void func_87E06B54(MinigameSelectGameMenu *arg0) {
    s32 i;

    arg0->pokemon = main_pool_alloc(2 * sizeof(MinigameSelectGamePokemon), 0);
    for (i = 0; i != 2; i += 1) {
        arg0->pokemon[i].game = -1;
        arg0->pokemon[i].which = i;
        arg0->pokemon[i].icon = PokeIcon_AllocLoadContext(5);
    }
}

void func_87E06BCC(MinigameSelectGameMenu *arg0) {
    void *state;
    Gfx *displayList;
    s32 i;

    state = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->cardModel = process_geo_layout(state, &D_87E19AE4);
    MainPool_FinalizeAllocation(state);
    arg0->cards = main_pool_alloc(12 * sizeof(MinigameSelectGameCard), 0);
    displayList = func_87F08E7C(0x40, 0x40, 0, 2, 0xF000000);
    for (i = 0; i != 12; i++) {
        arg0->cards[i].index = i;
        arg0->cards[i].unk_88 = 0;
        arg0->cards[i].displayList = displayList;
        arg0->cards[i].unk_94 = 0.0f;
        arg0->cards[i].image = GfxImage_Allocate(0, 2, 0x40, 0x40, 0);
    }
}

extern Gfx *func_87F08E3C(void *arg0, s32 arg1);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
extern Gfx *func_87F08DF8(void *arg0, f32 arg1, f32 arg2, s32 arg3);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
void func_87E06CB4(MinigameSelectGameMenu *arg0) {
    void *state;
    MinigameSelectGameCursor *cursors;

    state = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->cursorModel = process_geo_layout(state, &D_87E19B18);
    MainPool_FinalizeAllocation(state);
    cursors = main_pool_alloc(2 * sizeof(MinigameSelectGameCursor), 0);
    arg0->cursors = cursors;
    cursors[0].kind = 0;
    cursors[0].texture = ResourceManager_GetTexture(0x1B2, 1);
    cursors[0].displayList = func_87F08E3C(cursors[0].texture, 0x0F000000);
    cursors[1].kind = 1;
    cursors[1].texture = ResourceManager_GetTexture(0x169, 0);
    // PORT: the floats (8.0, -9.5) were passed as their bit patterns
    cursors[1].displayList = func_87F08DF8(cursors[1].texture, 8.0f, -9.5f, 0x0F000000);
}

void func_87E06D84(MinigameSelectGameMenu *arg0) {}

extern void func_87F0BD10(void);
extern SceneLoadContext *PokeIcon_AllocLoadContext(u32 flags); // PORT: as defined in src/41B60.c
extern void PokeIcon_InitResourceArchives(void);
extern void func_87E10E64(s32);
extern void func_87E10EA8(s32);
extern void func_87E10F2C(s32);

void func_87E06D8C(MinigameSelectGameMenu *arg0, u8 *arg1) { // PORT: the session is a pointer (was s32)
    main_pool_push_state(1296516947);
    arg0->session = arg1;
    arg0->selected = (s8)arg1[0x2183];
    arg0->phase = 0;
    arg0->frame = 0;
    arg0->flags &= ~0x80;
    func_87F0BD10();
    PokeIcon_InitResourceArchives();
    func_87E06D84(arg0);
    func_87E06908();
    func_87E069A4(arg0);
    func_87E06BCC(arg0);
    func_87E06B54(arg0);
    func_87E06CB4(arg0);
    func_87E06B18(arg0);
    func_87E06068(arg0);
    func_87E10E64(-1);
    func_87E10EA8(-1);
    func_87E10F2C(-1);
}

// Whether every card, the banner and both Pokémon have stopped moving.
s32 func_87E06E48(MinigameSelectGameMenu *arg0) {
    s32 result = 1;
    s32 i;

    for (i = 0; i < 12; i++) {
        if (motion_busy(arg0->cards[i].motion)) { result = 0; break; }
    }
    if (motion_busy(arg0->banner.motion)) result = 0;
    for (i = 0; i < 2; i++) {
        if (motion_busy(arg0->pokemon[i].motion)) { result = 0; break; }
    }
    return result;
}

// Sends the cards to their D_87E1A0E4 positions and the Pokémon 20 down and 150 forward (priority 15).
void func_87E06EC0(MinigameSelectGameMenu *arg0) {
    MinigameModelSlot *node;
    Vec3f pos;

    for (node = arg0->pool.head; node != NULL; node = node->next) {
        if (node->flags & 0x20000000) {
            MinigameSelectGameCard *card = node->data;
            f32 *target = D_87E1A0E4[card->index];
            func_87F0B1A4(card->motion, &node->model.unk_024.x, target[0], target[1], target[2], 0xF, 0x2000);
        }
    }
    for (node = arg0->pokemonPool.head; node != NULL; node = node->next) {
        if (node->flags & 0x40000000) {
            MinigameSelectGamePokemon *pokemon = node->data;
            pos = node->model.unk_024;
            pos.y = pos.y - 20.0f;
            pos.z = pos.z + 150.0f;
            func_87F0B1A4(pokemon->motion, &node->model.unk_024.x, pos.x, pos.y, pos.z, 0xF, 0x2000);
        }
    }
}

void func_87E07040(u8 *arg0, MinigameModelSlot *arg1, s32 arg2) {
    u32 temp_v0;
    u32 temp_v1;
    u32 temp_a0;

    func_87F0B1A4(arg0, &arg1->model.unk_024.x, arg1->model.unk_024.x, arg1->model.unk_024.y + -360.0f, arg1->model.unk_024.z, arg2, 0x2000);
    temp_v1 = Math_NextLcg();
    temp_v0 = Math_NextLcg();
    temp_a0 = Math_NextLcg();
    func_87F0B2F4(arg0, (f32 *)&arg1->model.unk_01E, Port_IdoU32ToF32(temp_v1) / 4294967296.0f * 90.0f - 45.0f, Port_IdoU32ToF32(temp_v0) / 4294967296.0f * 90.0f - 45.0f, Port_IdoU32ToF32(temp_a0) / 4294967296.0f * 360.0f - 180.0f, arg2, 0);
}

// Drops the cards and the banner off the screen and shrinks the Pokémon away (backing out).
void func_87E07194(MinigameSelectGameMenu *arg0) {
    MinigameModelSlot *node;

    for (node = arg0->pool.head; node != NULL; node = node->next) {
        if (node->flags & 0x20000000) {
            func_87E07040(((MinigameSelectGameCard *)node->data)->motion, node, 0xF);
        } else if (node->flags & 0x10000000) {
            func_87E07040(((MinigameSelectGameBanner *)node->data)->motion, node, 0xF);
        }
    }
    for (node = arg0->pokemonPool.head; node != NULL; node = node->next) {
        func_87F0B24C(((MinigameSelectGamePokemon *)node->data)->motion, &node->model.unk_030.x, 0.0f, 0.0f, 0.0f, 0xF, 0);
    }
}

s32 func_87E07278(MinigameSelectGameMenu *arg0) {
    s32 count = 0;
    s32 i;
    for (i = 0; i < 12; i++) {
        if (*(u16 *)(arg0->session + 0x21F4) & (1 << i)) {
            count++;
        }
    }
    return count;
}

// Marks games as played (session 0x21F4); once all twelve are, the set starts over.
void func_87E072FC(MinigameSelectGameMenu *a, u16 b) {
    *(u16 *)(a->session + 0x21F4) |= b;
    if (*(u16 *)(a->session + 0x21F4) == 0xFFF)
        *(u16 *)(a->session + 0x21F4) = 0;
}

extern void func_87E0168C(s32, s32, s32);

void func_87E07330(MinigameSelectGameMenu *arg0) {
    func_87E06EC0(arg0); // PORT: retail passes nothing; $a0 still holds arg0
    arg0->phase = 2;
    func_87E0168C(0, 0x64, -1);
}

s32 Audio_PlayDefaultSound();

// The roulette (mode 0): the cursor steps from game to game, and after stepsNeeded steps stops at random on a game
// not played yet.
void func_87E0736C(MinigameSelectGameMenu *arg0) {
    u8 buffer[4];
    u16 mask;

    switch (arg0->roulettePhase) {
    case 0:
        if (arg0->timer >= 21U) {
            func_87E015F4(&arg0->cursorSlot->model.unk_024, (s8 *)buffer);
            Audio_PlaySoundForPlayer(0xCF04, (u8)arg0->port, buffer);
            arg0->selected++;
            if (arg0->selected >= 12) {
                arg0->selected = 0;
            }
            arg0->steps++;
            if (arg0->stepsNeeded < arg0->steps) {
                mask = 1 << arg0->selected;
                if ((*(u16 *)(arg0->session + 0x21F4) & mask) == 0) {
                    if ((Math_NextLcg() % (13 - func_87E07278(arg0))) == 0) {
                        func_87E072FC(arg0, mask);
                        arg0->roulettePhase = 1;
                        arg0->timer = 0;
                    }
                }
            }
        }
        break;
    case 1:
        if (arg0->timer >= 31U) {
            func_87E07330(arg0);
            Audio_PlayDefaultSound(0xCF05);
        }
        break;
    default:
        break;
    }

    arg0->timer += 1;
}

// The computer's input when no player chooses: steps toward the target game (D_87E19B7C's neighbours), then A.
u16 func_87E074BC(MinigameSelectGameMenu *arg0) {
    u8 *record;
    u16 result;
    s32 indices[4];
    s32 i;
    s32 smallest;
    s32 smallest_index;

    record = D_87E19B7C + arg0->selected * 4;
    result = 0;
    if (arg0->target == arg0->selected) {
        if (arg0->frame >= 31) {
            result = 0x8000;
        }
    } else if (arg0->frame >= 16) {
        arg0->frame = 0;
        for (i = 0; i < 4; i++) {
            if ((f32)(arg0->target - record[i]) > 0.0f) {
                indices[i] = arg0->target - record[i];
            } else {
                indices[i] = -(arg0->target - record[i]);
            }
        }
        smallest = indices[0];
        smallest_index = 0;
        for (i = 1; i != 4; i++) {
            if ((indices[i] < smallest) || ((smallest == indices[i]) && (Math_NextLcg() % 100 < 49))) {
                smallest = indices[i];
                smallest_index = i;
            }
        }
        switch (smallest_index) {
        case 0: result = 0x800; break;
        case 1: result = 0x400; break;
        case 2: result = 0x200; break;
        case 3: result = 0x100; break;
        }
    }
    return result;
}

// A player (or the computer) chooses (mode 1): the D-pad moves between neighbouring cards, A confirms, B backs out.
void func_87E076E0(MinigameSelectGameMenu *arg0) {
    u8 *table;
    u16 buttons;
    s8 result[4];

    table = D_87E19B7C + arg0->selected * 4;
    if ((1 << arg0->port) & arg0->session[0x2182]) {
        buttons = D_800CE060[arg0->port].buttonsPressed; // PORT: the host ControllerState (was N64 stride 0x28)
    } else {
        buttons = func_87E074BC(arg0);
    }
    if (arg0->flags & 0x80) {
        if (func_87E05400(1) != 0) {
            if (arg0->session[0x2180] == 1) {
                func_87E072FC(arg0, (1 << arg0->selected) & 0xFFFF);
            }
            func_87E07330(arg0);
        }
    } else {
        if (buttons & 0x8000) {
            Audio_PlayDefaultSound(0xCF05, buttons);
            arg0->flags |= 0x80;
        }
        if (buttons & 0x4000) {
            if ((func_87E05400(1) != 0) && (arg0->session[0x2180] == 0)) {
                func_87E07194(arg0);
                arg0->phase = 3;
                Audio_PlayCue(3);
            }
        }
        if ((func_87E05400(2) != 0) && ((buttons & 0x8000) == 0) && ((buttons & 0x4000) == 0)) {
            if (buttons & 0x800) {
                arg0->selected = table[0];
            }
            if (buttons & 0x400) {
                arg0->selected = table[1];
            }
            if (buttons & 0x200) {
                arg0->selected = table[2];
            }
            if (buttons & 0x100) {
                arg0->selected = table[3];
            }
            if (buttons & 0xF00) {
                func_87E015F4(&arg0->cursorSlot->model.unk_024, result);
                Audio_PlaySoundForPlayer(0xCF04, (u8)arg0->port, result);
            }
        }
    }
}

s32 func_87E078DC(MinigameSelectGameMenu *arg0) {
    s32 sp20;

    sp20 = 2;
    D_87E1EB90 = arg0;
    func_87F0277C(&arg0->pool);
    func_87F0277C(&arg0->pokemonPool);
    func_87F0277C(&arg0->cursorPool);
    switch (arg0->phase) {
    case 0:
        if (func_87E06E48(arg0) != 0) arg0->phase = 1;
        break;
    case 1:
        switch (arg0->mode) {
        case 0:
            func_87E0736C(arg0);
            break;
        case 1:
            func_87E076E0(arg0);
            break;
        }
        break;
    case 2:
        if (func_87E06E48(arg0) != 0) {
            sp20 = 0;
            arg0->session[0x2183] = arg0->selected;
        }
        break;
    case 3:
        if (func_87E06E48(arg0) != 0) {
            sp20 = 1;
            arg0->session[0x2183] = arg0->selected;
        }
        break;
    }
    arg0->frame = arg0->frame + 1;
    return sp20;
}

void func_87E079FC(MinigameSelectGameMenu *arg0) {
    func_87E0664C(arg0); // PORT: retail passes nothing; $a0 still holds arg0
    func_87E06808(arg0);
    BgStage_DrawFrame();
}

// A random game not played yet, the target the computer steps toward.
s32 func_87E07A2C(MinigameSelectGameMenu *state) {
    s32 selection;
    s32 used_bit;
    s32 remaining;
    s32 step;

    selection = 0;
    remaining = Math_NextLcg() % 145U;
    if (*(u16 *)(state->session + 0x21F4) == 0xFFF) {
        *(u16 *)(state->session + 0x21F4) = 0;
    }
    for (step = 0; step < (s32)remaining; step++) {
        do {
            selection++;
            if (selection >= 12) {
                selection = 0;
            }
            used_bit = *(u16 *)(state->session + 0x21F4) & ((u32)(1 << selection));
        } while (used_bit);
    }
    return selection;
}

void func_87E07AC4(MinigameSelectGameMenu *arg0, s32 arg1) {
    arg0->frame = 0;
    arg0->selected = (s8)arg0->session[0x2183];
    arg0->phase = 0;
    arg0->roulettePhase = 0;
    arg0->timer = 0;
    arg0->steps = 0;
    arg0->stepsNeeded = (Math_NextLcg() % 13U) + 6;
    arg0->port = arg1;
    arg0->target = func_87E07A2C(arg0);
    if (arg0->session[0x2180] == 0) {
        arg0->mode = 1;
    } else if ((s8)arg0->session[0x218F] == 0) {
        arg0->mode = 0;
    } else {
        arg0->mode = 1;
    }
    func_87E06290(arg0);
}

extern void func_87E01628(void);
void func_87E07B74(MinigameSelectGameMenu *arg0) { // PORT: a pointer (was s32)
    func_87F02684(&arg0->pool);
    func_87F02684(&arg0->pokemonPool);
    func_87F02684(&arg0->cursorPool);
    func_87E01628();
    main_pool_pop_state(0x4D474753);
}
