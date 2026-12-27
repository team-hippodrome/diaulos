#include "global.h"
#include "fragment63.h"
#include "72C30.h"
#include "audio_cue_dispatch.h"
#include "36300.h"
#include "3280.h"
#include "fragment64_shared.h"
#include "geo.h"

// The difficulty / turn-count menu: three rows drawn on rendered panels (MinigameDifficultyMenu, fragment63.h).
// PORT: typed with host structs (were N64 offsets); the N64 offsets are given in fragment63.h.

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data); // PORT: as defined in game/src/3FBE0.c
extern void GfxImage_FillRectangle(Gfx **, s32, s32, s32, s32, u16);
extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, f32 *, f32, f32, f32, s32, s32); // PORT: as defined in fragment64_32DC40.c (arg1 is the s16 rotation)
extern void func_87F0B4AC(void *, f32 *, f32 *, s16 *);
extern void func_87F0B0FC(void *, f32, f32, f32, s32);
extern void func_87F0B154(void *);
extern s32 func_87F0AFD0(u8 *, f32 *, f32 *, s16 *);
extern void GeoRender_ApplyMaterialState(void);
extern void func_87E0168C(s32, s32, s32);
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script); // PORT: as defined in game/src/40600.c
extern s32 ResourceManager_LoadTextureFile(u16 arg0);
extern void func_87E10E64(s32);
extern void func_87E10EA8(s32);
extern void func_87E10F2C(s32);
extern void func_87E13490(void);
extern void func_87E134C0(void);
extern void Audio_PlayDefaultSound(s32);
extern u8 *Texture_GetData(u8 *);

extern f32 D_87E1B444[3][3]; // the three rows' positions
extern u8 D_87E1B410[];      // the menu's geo layout

#define ROW(slot) ((MinigameDifficultyRow *)((MinigameRenderData *)(slot)->model.unk_000.unk_14)->data)

// Draws a row's panel: its label picture (texture 426) on a cleared 100x26 image.
void func_87E18410(MinigameRenderData *arg0) {
    MinigameDifficultyRow *row = arg0->data;
    void *handle;

    GfxImage_FillRectangle(&D_800D0510, 0, 0, 100, 26, 0xFFFE);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, G_RM_TEX_EDGE, G_RM_TEX_EDGE2);
    handle = ResourceManager_GetTexture(426, D_87E1B468[row->value]);
    Texture_Draw(0, 0, handle, 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

// A row's update: the selected row moves forward and brightens, the others dim.
void func_87E18504(void) {
    MinigameModelSlot *slot = D_87F119DC;
    MinigameDifficultyRow *row = ROW(slot);
    Vec3f pos;

    if ((D_87E1EC90->phase == 2) && (D_87E1EC90->selected == row->value)) {
        if (*(s32 *)(row->motion + 0x84) == 0) {
            func_87F0B1A4(row->motion, &slot->model.unk_024.x, slot->model.unk_024.x, slot->model.unk_024.y - -360.0f,
                          slot->model.unk_024.z, 0xA, 0x2000);
            func_87F0B2F4(row->motion, (f32 *)&slot->model.unk_01E.x, 180.0f, 0.0f, 0.0f, 0xA, 0x8000);
        }
    }
    if (D_87E1EC90->selected == row->value) {
        pos = slot->model.unk_024;
        slot->model.unk_024.z += 30.0f;
        func_87E13558(slot, -50.0f, 0.0f, 0.0f, 6);
        slot->model.unk_024 = pos;
        if (D_87E1EC90->phase != 2) {
            func_87F0B0FC(row->motion, 0, 30.0f, 10.0f, 6);
        }
        if ((s32)slot->model.unk_03C.r < 0xF5) {
            slot->model.unk_03C.r += 0xA;
        } else {
            slot->model.unk_03C.r = 0xFF;
        }
        row->heldFrames++;
    } else {
        if (D_87E1EC90->phase != 2) {
            func_87F0B154(row->motion);
        }
        slot->model.unk_03C.r -= 0xA;
        if ((s32)slot->model.unk_03C.r < 0xC8) {
            slot->model.unk_03C.r = 0xC8;
        }
        row->heldFrames = 0;
    }
    func_87F0B4AC(row->motion, &slot->model.unk_024.x, &slot->model.unk_030.x, &slot->model.unk_01E.x);
}

// In mode 5, draws a row: a gray environment colour from the slot colour's red, segment 15 = the panel image.
void func_87E18738(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *obj;
    MinigameRenderData *data;
    u8 v;

    if (arg0 == 5) {
        obj = D_8009491C;
        data = (MinigameRenderData *)obj->unk_000.unk_14;
        v = obj->unk_03C.r;
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0x50FFFF, 0xFFFFF238);
        gDPSetEnvColor(D_800D0510++, v, v, v, 255);
        gSPSegment(D_800D0510++, 15, data->image->img_p);
        gSPDisplayList(D_800D0510++, data->displayList);
        GeoRender_ApplyMaterialState();
    }
}

void func_87E18828(MinigameDifficultyMenu *arg0) {
    MinigameDifficultyRow *rows;
    MinigameModelSlot *node;
    s32 i;

    rows = main_pool_alloc(3 * sizeof(MinigameDifficultyRow), 0); // PORT: host size (was 0x1B0)
    func_87F0ADE0(&arg0->panel, 3);
    for (i = 0; i < 3; i++) {
        rows[i].value = i;
        rows[i].heldFrames = 0;
        node = func_87F0AEC0(&arg0->panel, func_87E18504, 0x0F000000, 100, 26, func_87E18410, &rows[i]);
        if (node != NULL) {
            ModelRenderer_ClearDisplayObject(&node->model);
            Model_InitDisplayObject((u8 *)&node->model, 0, -1, arg0->geo);
            node->model.unk_030.x = 1.0f;
            node->model.unk_030.y = 1.0f;
            node->model.unk_030.z = 1.0f;
            node->model.unk_024.x = D_87E1B444[i][0];
            node->model.unk_024.y = D_87E1B444[i][1];
            node->model.unk_024.z = D_87E1B444[i][2];
            node->model.unk_01E.y = -0x4000;
            func_87F0AFD0(rows[i].motion, &node->model.unk_024.x, &node->model.unk_030.x, &node->model.unk_01E.x);
            func_87F0B2F4(rows[i].motion, (f32 *)&node->model.unk_01E.x, 0.0f, 0.0f, 0.0f, 0xA, 0xC000);
        }
    }
    func_87E0168C(3, 0x8C, 9);
}

void func_87E189E8(MinigameDifficultyMenu *arg0) {
    func_87E01628();
    main_pool_pop_state(0x4D51414C);
}

// arg1: the session's stored choice (2 → row 0, 1 → row 1, 0 → row 2); arg2: the message shown.
void func_87E18A14(MinigameDifficultyMenu *arg0, s32 arg1, s32 arg2) {
    void *pool;

    main_pool_push_state(0x4D51414C);
    arg0->messageId = arg2;
    switch (arg1) {
    default:
        arg0->selected = 1;
        break;
    case 2:
        arg0->selected = 0;
        break;
    case 1:
        arg0->selected = 1;
        break;
    case 0:
        arg0->selected = 2;
        break;
    }
    arg0->phase = 0;
    arg0->result = 0;
    ResourceManager_LoadTextureFile(0x1AA); // PORT: the decomp also passed arg1 (K&R call); ResourceManager_LoadTextureFile takes one argument
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->geo = process_geo_layout(pool, D_87E1B410);
    MainPool_FinalizeAllocation(pool);
    func_87E18828(arg0);
    func_87E134C0();
    func_87E13490();
    func_87E13480(0);
    func_87E10E64(1);
    func_87E10EA8(-1);
    func_87E10F2C(-1);
}

// The selected row flies forward, the others fall away.
void func_87E18B0C(MinigameDifficultyMenu *arg0) {
    MinigameModelSlot *node;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        MinigameDifficultyRow *row = ROW(node);

        if (D_87E1EC90->selected == row->value) {
            func_87F0B1A4(row->motion, &node->model.unk_024.x, 0.0f, 20.0f, node->model.unk_024.z + 150.0f, 0xA,
                          0x5000);
        } else {
            func_87F0B1A4(row->motion, &node->model.unk_024.x, node->model.unk_024.x, node->model.unk_024.y + -360.0f,
                          node->model.unk_024.z, 0xF, 0x2000);
            // Math_NextLcg returns an unsigned 32-bit value: mapped onto -45..45 and -180..180 degrees.
            func_87F0B2F4(row->motion, (f32 *)&node->model.unk_01E.x,
                          (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 90.0f - 45.0f,
                          (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 90.0f - 45.0f,
                          (Port_IdoU32ToF32(Math_NextLcg()) / 4294967296.0f) * 360.0f - 180.0f, 0xF, 0);
        }
    }
}

// Every row falls away with a random spin (B pressed).
void func_87E18D20(MinigameDifficultyMenu *arg0) {
    MinigameModelSlot *node;
    u32 a;
    u32 b;
    u32 c;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        MinigameDifficultyRow *row = ROW(node);

        func_87F0B1A4(row->motion, &node->model.unk_024.x, node->model.unk_024.x, node->model.unk_024.y + -360.0f,
                      node->model.unk_024.z, 0xF, 0x2000);
        a = Math_NextLcg();
        b = Math_NextLcg();
        c = Math_NextLcg();
        func_87F0B2F4(row->motion, (f32 *)&node->model.unk_01E.x, ((Port_IdoU32ToF32(a) / 4294967296.0f) * 90.0f) - 45.0f,
                      ((Port_IdoU32ToF32(b) / 4294967296.0f) * 90.0f) - 45.0f, ((Port_IdoU32ToF32(c) / 4294967296.0f) * 360.0f) - 180.0f, 0xF,
                      0);
    }
}

// Returns 1 once no row is moving.
s32 func_87E18ECC(MinigameDifficultyMenu *arg0) {
    MinigameModelSlot *node;
    s32 result = 1;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        if (*(s32 *)(ROW(node)->motion + 0x84) != 0) {
            result = 0;
        }
    }
    return result;
}

// Runs the menu; returns 0 while open, then 1..3 for the picked row or 4 for back.
s32 func_87E18F08(MinigameDifficultyMenu *arg0) {
    s32 result;
    u16 buttons;
    s8 mask;

    result = 0;
    D_87E1EC90 = arg0;
    buttons = func_87F0E610(func_87E016C8(), -1);
    switch (arg0->phase) {
    case 0:
        if (func_87E18ECC(arg0)) {
            arg0->phase = 1;
        }
        break;
    case 1:
        if (func_87E1369C() && !(buttons & 0x8000) && !(buttons & 0x4000)) {
            arg0->selected += ((s32)(buttons & 0x400) > 0) - ((s32)(buttons & 0x800) > 0);
            if (arg0->selected < 0) {
                arg0->selected = 2;
            }
            if (arg0->selected >= 3) {
                arg0->selected = 0;
            }
            if (buttons & 0xC00) {
                Audio_PlayDefaultSound(0xCF01);
            }
        }
        func_87E10EA8(arg0->messageId);
        func_87E10F2C(3);
        if (arg0->messageId == 0x2C) {
            switch (arg0->selected) {
            case 2:
                func_87E11BA4(0);
                break;
            case 1:
                func_87E11BA4(1);
                break;
            case 0:
                func_87E11BA4(2);
                break;
            }
        }
        if (buttons & 0x8000) {
            mask = func_87F0E650(func_87E016C8());
            Minigame_SetPlayerMask(mask);
            func_87E18B0C(arg0);
            func_87E134E8();
            Audio_PlayDefaultSound(0xCF02);
            arg0->phase = 2;
            switch (arg0->selected) {
            case 2:
                arg0->result = 1;
                break;
            case 1:
                arg0->result = 2;
                break;
            case 0:
                arg0->result = 3;
                break;
            }
            func_87E0168C(3, 0x8C, 9);
        }
        if (buttons & 0x4000) {
            if (func_87E13688()) {
                func_87E18D20(arg0);
                Audio_PlayCue(3);
                arg0->phase = 2;
                arg0->result = 4;
                func_87E0168C(3, 0x8C, 0xE);
            }
        }
        break;
    case 2:
        if (func_87E18ECC(arg0)) {
            result = arg0->result;
        }
        func_87E10EA8(-1);
        func_87E10F2C(-1);
        break;
    }
    func_87F0277C(&arg0->panel.pool);
    return result;
}

void func_87E1918C(MinigameDifficultyMenu *arg0) {
    func_87F0AF4C(&arg0->panel);
}
