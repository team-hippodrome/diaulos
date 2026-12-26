#include "global.h"
#include "fragment63.h"
#include "3FBE0.h"
#include "3280.h"
#include "3A00.h"
#include "40600.h"
#include "4CC20.h"
#include "geo.h"


#include "fragment64_shared.h"
// The eight rule icons (MinigameRuleIcons, main menu N64 +0x628).
// PORT: typed with host structs (were N64 offsets); the N64 offsets are given in fragment63.h.
extern void func_87F0B4AC(void *, f32 *, f32 *, s16 *);
extern void func_87F0D1A8(void *, void *, s32, s32, s32);
extern void GeoRender_ApplyMaterialState(void);
extern Gfx *func_87F08E3C(void *arg0, s32 arg1); // PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
extern void func_87F0AFD0(void *, void *, void *, void *);
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data); // PORT: as defined in game/src/3FBE0.c
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script); // PORT: as defined in game/src/40600.c
extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
s32 Display_GetRefreshRate(void);

#define ICON(slot) ((MinigameRuleIcon *)(slot)->model.unk_000.unk_14) // (N64 slot 0x38)

void func_87E12120(void) {
    MinigameModelSlot *slot = D_87F119DC;
    MinigameRuleIcon *icon = ICON(slot);

    func_87F0B4AC(icon->motion, &slot->model.unk_024.x, &slot->model.unk_030.x, &slot->model.unk_01E.x);
    if ((icon->kind == 4) || (icon->kind == 5) || (icon->kind == 6) || (icon->kind == 7)) {
        func_87F0D1A8(&slot->model.unk_03C, D_87E1AC24, 6, slot->frames, 10);
    }
}

void func_87E121AC(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *var_v0;
    MinigameRuleIcon *var_a3;

    if (arg0 == 5) {
        var_v0 = D_8009491C;
        var_a3 = (MinigameRuleIcon *)var_v0->unk_000.unk_14; // PORT: typed
        gDPPipeSync(D_800D0510++);
        switch (var_a3->kind) {
        case 0:
            gDPSetCombine(D_800D0510++, 0x30FFFF, 0x5FFEF238);
            gDPSetPrimColor(D_800D0510++, 0, 0, 255, 255, 255, 255);
            gDPSetEnvColor(D_800D0510++, 193, 160, 6, 255);
            break;
        case 1:
        case 2:
        case 3:
            gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
            break;
        case 4: case 5: case 6: case 7:
            gDPSetCombine(D_800D0510++, 0x50FFFF, 0xFFFFF238);
            gDPSetEnvColor(D_800D0510++, var_v0->unk_03C.r, var_v0->unk_03C.g, var_v0->unk_03C.b, var_v0->unk_03C.a);
            break;
        }
        gSPSegment(D_800D0510++, 15, Texture_GetData(var_a3->texture));
        gSPDisplayList(D_800D0510++, var_a3->displayList);
        GeoRender_ApplyMaterialState();
    }
}

void func_87E123B8(MinigameRuleIcons *arg0) {
    s32 i;
    MinigameModelSlot *node;
    MinigameRuleIcon *child;

    for (i = 0; i != 8; i++) {
        node = func_87F025B8(&arg0->pool, func_87E12120);
        if (node != NULL) {
            child = ICON(node);
            child->kind = i;
            switch (i) {
            case 0:
                child->texture = ResourceManager_GetTexture(0x167, 0);
                break;
            case 1:
                child->texture = ResourceManager_GetTexture(0x1BB, 0);
                break;
            case 2:
                child->texture = ResourceManager_GetTexture(0x1BB, 1);
                break;
            case 3:
                child->texture = ResourceManager_GetTexture(0x1BB, 2);
                break;
            case 4:
            case 5:
            case 6:
            case 7:
                node->model.unk_030.x = 0.9f;
                node->model.unk_030.y = 0.9f;
                node->model.unk_030.z = 0.9f;
                child->texture = ResourceManager_GetTexture(0x175, 0);
                break;
            }
            child->displayList = func_87F08E3C(child->texture, 0x0F000000);
            ModelRenderer_ClearDisplayObject(&node->model);
            Model_InitDisplayObject(&node->model, 0, -1, arg0->geo);
            node->model.unk_024.x = D_87E1AB64[i][0];
            node->model.unk_024.y = D_87E1AB64[i][1];
            node->model.unk_024.z = D_87E1AB64[i][2];
            func_87F0AFD0(child->motion, &node->model.unk_024, &node->model.unk_030, &node->model.unk_01E);
        }
    }
}

void func_87E12568(MinigameRuleIcons *arg0) {
    MinigameModelSlot *items;
    MinigameRuleIcon *icons;
    void *pool;
    s32 i;

    items = main_pool_alloc(8 * sizeof(MinigameModelSlot), 0); // PORT: host sizes (were 0xC60 and 0x4A0)
    icons = main_pool_alloc(8 * sizeof(MinigameRuleIcon), 0);
    func_87F0252C(&D_87E1B9D8, &arg0->pool, items, 8);
    for (i = 0; i < 8; i++) {
        items[i].model.unk_000.unk_14 = (intptr_t)&icons[i];
        icons[i].texture = NULL;
        icons[i].displayList = NULL;
    }
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->geo = process_geo_layout(pool, D_87E1AB30);
    MainPool_FinalizeAllocation(pool);
    func_87E123B8(arg0);
}

void func_87E12674(MinigameRuleIcons *arg0, u8 *session) {
    arg0->session = session;
    ResourceManager_LoadTextureFile(0x167);
    ResourceManager_LoadTextureFile(0x1BB);
    ResourceManager_LoadTextureFile(0x175);
    func_87E12568(arg0);
}

void func_87E126B4(MinigameRuleIcons *arg0) {
    func_87F0277C(&arg0->pool);
}

// Moves the icons of the given kind to their position in positions (eight rows).
void func_87E126D4(MinigameRuleIcons *arg0, f32 (*positions)[3], s32 kind, s32 duration, s32 flags) {
    MinigameModelSlot *slot = arg0->pool.items;
    MinigameRuleIcon *icon;
    s32 i;

    for (i = 0; i != 8; i++, slot++) {
        icon = ICON(slot);
        if (icon->kind == kind) {
            func_87F0B1A4(icon->motion, &slot->model.unk_024.x, positions[i][0], positions[i][1], positions[i][2], duration, flags);
            if (icon->kind == 0) {
                icon->texture = ResourceManager_GetTexture(359, *(s32 *)(arg0->session + 0x2188) - 5);
            }
        }
    }
}

void func_87E127B8(MinigameRuleIcons *arg0, s32 kind, MinigameModelSlot **slot, MinigameRuleIcon **icon) {
    MinigameModelSlot *node = arg0->pool.items;
    s32 i;

    *slot = NULL;
    *icon = NULL;
    for (i = 0; i != 8; i++, node++) {
        if (ICON(node)->kind == kind) {
            *icon = ICON(node);
            *slot = node;
            break;
        }
    }
}

void func_87E127FC(MinigameRuleIcons *arg0) {
    func_87E126D4(arg0, D_87E1ABC4, 0, 30, 4096);
}

static s32 func_87E12830_Duration(void) {
    if (((f32) Display_GetRefreshRate() * 0.33333334f) >= 0.0f) {
        return (s32) (((f32) Display_GetRefreshRate() * 0.33333334f) + 0.5f);
    }
    return (s32) (((f32) Display_GetRefreshRate() * 0.33333334f) - 0.5f);
}

void func_87E12830(MinigameRuleIcons *arg0) {
    func_87E126D4(arg0, D_87E1ABC4, 2, func_87E12830_Duration(), 0x5000);
}

void func_87E12900(MinigameRuleIcons *arg0) {
    func_87E126D4(arg0, D_87E1ABC4, 1, func_87E12830_Duration(), 0x5000);
}

void func_87E129D0(MinigameRuleIcons *arg0) {
    func_87E126D4(arg0, D_87E1ABC4, 3, func_87E12830_Duration(), 0x5000);
}

// Brings player arg1's icon (kind arg1 + 4) down onto its score panel arg2.
void func_87E12AA0(MinigameRuleIcons *arg0, s32 arg1, MinigameModelSlot *arg2) {
    MinigameModelSlot *slot;
    MinigameRuleIcon *icon;

    func_87E127B8(arg0, arg1 + 4, &slot, &icon);
    if (slot != NULL) {
        slot->model.unk_024.z = 1000.0f;
        func_87F0B1A4(icon->motion, &slot->model.unk_024.x, arg2->model.unk_024.x, arg2->model.unk_024.y,
                      arg2->model.unk_024.z + 20.0f, (arg1 * 5) + 0xA, 0);
    }
}

void func_87E12B34(MinigameRuleIcons *arg0) {
    MinigameModelSlot *slot;
    MinigameRuleIcon *icon;
    s32 i;

    for (i = 0; i != 4; i++) {
        func_87E127B8(arg0, i + 4, &slot, &icon);
        if (slot != NULL) {
            func_87F0B1A4(icon->motion, &slot->model.unk_024.x, slot->model.unk_024.x, slot->model.unk_024.y, 1000.0f,
                          15, 0x2000);
        }
    }
}

void func_87E12BE8(MinigameRuleIcons *arg0) {
    func_87E126D4(arg0, D_87E1AB64, 0, 15, 8192);
}

void func_87E12C1C(MinigameRuleIcons *arg0) {
    func_87E126D4(arg0, D_87E1AB64, 2, 15, 8192);
}

void func_87E12C50(MinigameRuleIcons *arg0) {
    func_87E126D4(arg0, D_87E1AB64, 1, 15, 8192);
}

void func_87E12C84(MinigameRuleIcons *arg0) {
    func_87E126D4(arg0, D_87E1AB64, 3, 15, 8192);
}

void func_87E12CB8(MinigameRuleIcons *arg0) {
    s32 i;
    for (i = 0; i != 8; ++i) {
        func_87E126D4(arg0, D_87E1AB64, i, 30, 8192);
    }
}

void func_87E12D28(MinigameRuleIcons *arg0) {
    func_87F02684(&arg0->pool);
}

// Returns 1 once no icon is moving.
s32 func_87E12D48(MinigameRuleIcons *arg0) {
    MinigameModelSlot *node;
    s32 result = 1;

    for (node = arg0->pool.head; node != NULL; node = node->next) {
        if (*(s32 *)(ICON(node)->motion + 0x84) != 0) {
            result = 0;
        }
    }
    return result;
}
