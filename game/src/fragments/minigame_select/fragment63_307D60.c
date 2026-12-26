#include "global.h"
#include "fragment63.h"
#include "517E0.h"
#include "8470.h"
#include "audio_cue_dispatch.h"
#include "3280.h"
#include "36300.h"
#include "3FBE0.h"
#include "4CC20.h"
#include "fragment64_shared.h"
#include "geo.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: GfxImage_Allocate is declared in port_types.h
Gfx *func_87F08E7C(u16, u16, u8, u8, s32);
// PORT: main_pool_get_available is declared in main_pool.h
void* process_geo_layout(void*, void*);



s32 func_87E043F0(MinigameSelectLevelMenu *arg0) {
    return (arg0->unlocks[0] & 4) != 0;
}

s32 func_87E10E64(s32);
s32 func_87E10EA8(s32);
s32 func_87E10F2C(s32);
// 12-byte entries whose three fields are passed one each to func_87E10E64,
// func_87E10EA8 and func_87E10F2C. D_87E19A74 is a parallel table starting
// 0x30 bytes (four entries) after D_87E19A44.
extern unk_func_87E04400 D_87E19A44[];
extern unk_func_87E04400 D_87E19A74[];
void func_87E04400(MinigameSelectLevelMenu *arg0) {
    unk_func_87E04400 *var_v0;
    s32 temp_v1;

    if (arg0->session[0x2180] == 0) {
        var_v0 = &D_87E19A44[arg0->selected];
    } else {
        var_v0 = &D_87E19A74[arg0->selected];
    }
    temp_v1 = arg0->phase;
    if ((temp_v1 == 2) || (temp_v1 == 3)) {
        func_87E10EA8(-1);
        func_87E10F2C(-1);
        return;
    }
    func_87E10E64(var_v0->unk_00);
    func_87E10EA8(var_v0->unk_04);
    func_87E10F2C(var_v0->unk_08);
}
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);
extern void func_87F0B4AC(void *, void *, void *, void *);
extern void func_87F0B0FC(void *, f32, f32, f32, s32);
extern void func_87F0B154(void *);


void func_87E044B8(void) { // PORT: the slot, its card and the menu by field (were N64 offsets)
    MinigameModelSlot *slot = D_87F119DC;
    MinigameSelectLevelCard *card;
    Vec3f pos;
    u8 level;

    card = slot->data;
    if ((D_87E1EB80->phase == 2) && (D_87E1EB80->selected == card->index) && (*(s32 *)(card->motion + 0x84) == 0)) {
        func_87F0B2F4(card->motion, (u8 *)&slot->model.unk_01E, 100.0f, 0.0f, 0.0f, 10, 0x10000);
    }
    func_87F0B4AC(card->motion, &slot->model.unk_024, &slot->model.unk_030, &slot->model.unk_01E);
    if (D_87E1EB80->selected == card->index) {
        if (slot->model.unk_03C.r < 0xE6) {
            slot->model.unk_03C.r += 0x19;
        } else {
            slot->model.unk_03C.r = 0xFF;
        }
        pos = slot->model.unk_024;
        slot->model.unk_024.z += 30.0f;
        func_87E13558(slot, -63.0f, -2.0f, 0.0f, 6);
        slot->model.unk_024 = pos;
        if (D_87E1EB80->phase != 2) {
            func_87F0B0FC(card->motion, 0.0f, 30.0f, 10.0f, 6);
        }
    } else {
        slot->model.unk_03C.r -= 0x19;
        if (slot->model.unk_03C.r < 0xC8) {
            slot->model.unk_03C.r = 0xC8;
        }
        func_87F0B154(card->motion);
    }
    level = slot->model.unk_03C.r;
    slot->model.unk_03C.b = level;
    slot->model.unk_03C.g = level;
}

/* mkdraft:func_87E0469C begin */
extern void GeoRender_ApplyMaterialState(void);

void func_87E0469C(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameModelSlot *temp_a0; // PORT: the slot and its card by field (were N64 offsets)
    MinigameSelectLevelCard *temp_a1;
    if (arg0 == 5) {
        context = D_8009491C;
        temp_a0 = (MinigameModelSlot *)context->unk_000.unk_14;
        temp_a1 = temp_a0->data;
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0x50FFFF, -0xDC8);
        gDPSetEnvColor(D_800D0510++, temp_a0->model.unk_03C.r, temp_a0->model.unk_03C.g,
                       temp_a0->model.unk_03C.b, 0xFF);
        gSPSegment(D_800D0510++, 0xF, ((GfxImage *)temp_a1->image)->img_p);
        gSPDisplayList(D_800D0510++, temp_a1->displayList);
        GeoRender_ApplyMaterialState();
    }
}
/* mkdraft:func_87E0469C end */

// PORT: func_87F025B8 is declared in port_types.h
/* PORT: func_87F02684 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void func_87F0AFD0(u8 *, f32 *, f32 *, s16 *);
extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);
extern void func_87E0168C(s32, u8, s32);


// PORT: the cards' start and end positions (D_87E199A4: 4 x Vec3f, D_87E199D4: 8 x Vec3f) are not lifted symbols of
// their own: they sit inside D_87E19970 (the menu's geo layout and these tables), lifted as bytes in the N64's
// big-endian order. Read natively, every coordinate was a denormal near 0.0, so all the COM level cards (Easy, Normal,
// Hard, Very Hard) flew to the same spot and only the top one showed.
static void LevelCard_ReadPosition(const u8 *table, s32 index, f32 out[3]) {
    s32 i;
    u32 bits;

    for (i = 0; i < 3; i++) {
        bits = Port_ReadBE32(table + (index * 3 + i) * 4);
        memcpy(&out[i], &bits, sizeof(out[i]));
    }
}

void func_87E04790(MinigameSelectLevelMenu *arg0) { // PORT: typed (was u8 *, N64 offsets)
    MinigameModelSlot *node;
    MinigameSelectLevelCard *card;
    f32 vec[3];
    s32 index;
    s32 var;
    s32 i;

    func_87F02684(&arg0->pool);
    for (i = 0; i < 4; i++) {
        node = func_87F025B8(&arg0->pool, func_87E044B8);
        if (node == NULL) {
            continue;
        }
        LevelCard_ReadPosition(D_87E199A4, i, vec);
        var = i * 5 + 5;
        card = node->data;
        ModelRenderer_ClearDisplayObject(&node->model);
        Model_InitDisplayObject(&node->model, 0, -1, arg0->modelData);
        node->model.unk_000.unk_14 = (intptr_t)node;
        node->model.unk_024.x = vec[0];
        node->model.unk_024.y = vec[1];
        node->model.unk_024.z = vec[2];
        if (i % 2) {
            node->model.unk_01E.z = 0x4000;
        } else {
            node->model.unk_01E.z = -0x4000;
        }
        if (i == arg0->selected) {
            node->model.unk_03C.rgba = 0xFFFFFFFF;
        } else {
            node->model.unk_03C.rgba = 0xC8C8C8FF;
        }
        func_87F0AFD0(card->motion, &node->model.unk_024.x, &node->model.unk_030.x, &node->model.unk_01E.x);
        if (func_87E043F0(arg0) != 0) {
            index = i;
        } else {
            index = i + 4;
            if (i == 0) {
                node->model.unk_000.unk_01 &= 0xFFFE; // the first card is hidden until its level is unlocked
            }
        }
        LevelCard_ReadPosition(D_87E199D4, index, vec);
        func_87F0B1A4(card->motion, &node->model.unk_024.x, vec[0], vec[1], vec[2], var, 0x5000);
        func_87F0B2F4(card->motion, (u8 *)&node->model.unk_01E, 0.0f, 0.0f, 0.0f, var, 0);
    }
    func_87E0168C(3, 0x8C, 0x13);
}

// PORT: main_pool_alloc is declared in main_pool.h
extern void func_87F024CC(void);
// PORT: func_87F024F4 is declared in port_types.h
void func_87E049A4(MinigameSelectLevelMenu *arg0) { // PORT: typed (were N64 sizes and offsets)
    MinigameModelSlot *mem;
    s32 i;

    mem = main_pool_alloc(4 * sizeof(MinigameModelSlot), 0);
    for (i = 0; i < 4; i++) {
        mem[i].data = &arg0->cards[i];
    }
    func_87F024CC();
    func_87F024F4(&arg0->pool, mem, 4);
}

extern void func_87E134C0(void);
extern void func_87E13490(void);
void func_87E04A14(MinigameSelectLevelMenu *arg0) {
    switch (arg0->session[0x2181]) {
        case 0: arg0->selected = 3; break;
        case 1: arg0->selected = 2; break;
        case 2: arg0->selected = 1; break;
        case 3: arg0->selected = 0; break;
    }
    arg0->phase = 0;
    func_87E04790(arg0);
    func_87E134C0();
    func_87E13490();
    func_87E13480(0);
}

/* PORT: func_87F02684 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
void func_87E04AA4(MinigameSelectLevelMenu *arg0) { // PORT: a pointer (was s32)
    func_87F02684(&arg0->pool);
}

s32 func_87E04AC4(MinigameSelectLevelMenu *arg0) { // PORT: typed (was u8 *)
    s32 i;

    for (i = 0; i < 4; i++) {
        if (*(s32 *)(arg0->cards[i].motion + 0x84) != 0) {
            return 0;
        }
    }
    return 1;
}

/* mkdraft:func_87E04AFC begin */
extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B24C(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);

// Walks the list at arg0 + 0x14. Each node carries an object at offset 0x20;
// the object's drawable at object + 0xC and the node's position floats at
// 0x48..0x50 go to func_87F0B1A4. When the object's word at offset 0 matches
// the owner's word at arg0 + 4 the drawable is placed at 0.0f/36.5f with the
// height from +0x50 (priority 10), and func_87F0B24C scales it by 2.0f in all
// three axes from the node's floats at +0x54. Otherwise the position floats
// are used raw with the second shifted by -360 degrees (priority 15), and
// func_87F0B2F4 sets the rotation from the halfword pair at +0x42 plus three
// LCG draws at Math_NextLcg, each scaled from [0,1) over 4294967296.0f to
// -45..45, -45..45 and -180..180 degrees.
// The same call pair over the same list shape is in func_87E01F44 and
// func_87E04D2C.
//@src/fragments/63/fragment63_305090.c


void func_87E04AFC(MinigameSelectLevelMenu *arg0) { // PORT: typed (was void *, N64 offsets)
    f32 second_angle;
    f32 third_angle;
    u32 first_draw;
    u32 second_draw;
    u32 third_draw;
    MinigameSelectLevelCard *object;
    u8 *state;
    MinigameModelSlot *node;

    node = arg0->pool.head;
    if (node != NULL) {
        do {
            object = node->data;
            state = object->motion;
            if (arg0->selected == object->index) {
                func_87F0B1A4(state, &node->model.unk_024.x, 0.0f, 36.5f,
                    node->model.unk_024.z, 0xA, 0x2000);
                func_87F0B24C(state, &node->model.unk_030.x, 2.0f, 2.0f, 2.0f,
                    0xA, 0);
            } else {
                func_87F0B1A4(state, &node->model.unk_024.x, *&node->model.unk_024.x,
                    node->model.unk_024.y + -360.0f, node->model.unk_024.z, 0xF,
                    0x2000);
                first_draw = Math_NextLcg();
                second_draw = Math_NextLcg();
                third_draw = Math_NextLcg();
                second_angle = (f32)(u32)second_draw;
                third_angle = (f32)(u32)third_draw;
                func_87F0B2F4(state, (u8 *)&node->model.unk_01E,
                    ((Port_IdoU32ToF32(first_draw) / 4294967296.0f) * 90.0f) - 45.0f,
                    ((second_angle / 4294967296.0f) * 90.0f) - 45.0f,
                    ((third_angle / 4294967296.0f) * 360.0f) - 180.0f, 0xF, 0);
            }
            node = node->next;
        } while (node != NULL);
    }
}
/* mkdraft:func_87E04AFC end */

/* mkdraft:func_87E04D2C begin */
extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);

// Walks the node list at arg0 + 0x14. Each node's state pointer (the word at
// node + 0x20, plus 0xC) goes to func_87F0B1A4 with the node's position floats
// at 0x48..0x50, the second shifted by -360 degrees, priority 15.
// func_87F0B2F4 then receives the same state pointer with the node's halfword
// pair at 0x42 and three angles built from Math_NextLcg draws, each scaled
// from [0,1) over 4294967296.0f to -45..45 for the first two and -180..180 for
// the third.
// The same pair of calls runs over another node list in func_87E0AF44.
//@src/fragments/63/fragment63_30E370.c


void func_87E04D2C(MinigameSelectLevelMenu *arg0) { // PORT: typed (was void *, N64 offsets)
    f32 second_angle;
    f32 third_angle;
    u8 *state;
    u32 first_draw;
    u32 second_draw;
    u32 third_draw;
    MinigameSelectLevelCard *object;
    MinigameModelSlot *node;

    node = arg0->pool.head;
    if (node != NULL) {
        do {
            object = node->data;
            state = object->motion;
            func_87F0B1A4(state, &node->model.unk_024.x, *&node->model.unk_024.x,
                node->model.unk_024.y + -360.0f, node->model.unk_024.z, 0xF, 0x2000);
            first_draw = Math_NextLcg();
            second_draw = Math_NextLcg();
            third_draw = Math_NextLcg();
            second_angle = (f32)(u32)second_draw;
            third_angle = (f32)(u32)third_draw;
            func_87F0B2F4(state, (u8 *)&node->model.unk_01E,
                ((Port_IdoU32ToF32(first_draw) / 4294967296.0f) * 90.0f) - 45.0f,
                ((second_angle / 4294967296.0f) * 90.0f) - 45.0f,
                ((third_angle / 4294967296.0f) * 360.0f) - 180.0f, 0xF, 0);
            node = node->next;
        } while (node != NULL);
    }
}
/* mkdraft:func_87E04D2C end */

/* mkdraft:func_87E04ED4 begin */
extern s32 Audio_PlayDefaultSound(s32);
extern void func_87E0168C(s32 arg0, u8 arg1, s32 arg2);
// PORT: func_87F0277C is declared in port_types.h


s32 func_87E04ED4(MinigameSelectLevelMenu *arg0) { // PORT: typed (was u8 *, N64 offsets)
    s32 sp3C;
    s32 var_a0;
    // FAKE: unused local. Its 0x34 home is never read or written; it only pads
    // the frame to 0x40. Without it the frame is 0x38 (score 114), because the
    // other three locals then shift down by 8.
    s32 sp38;
    u16 sp32;

    sp3C = 5;
    D_87E1EB80 = arg0;
    sp32 = func_87F0E610(func_87E016C8(), -1);
    switch (arg0->phase) {
    case 0:
        if (func_87E04AC4(arg0) != 0) {
            arg0->phase = 1;
        }
        break;
    case 1:
        if (func_87E043F0(arg0) != 0) {
            var_a0 = 0;
        } else {
            var_a0 = 1;
        }
        if ((func_87E1369C() != 0) && !(sp32 & 0x8000) && !(sp32 & 0x4000)) {
            arg0->selected = (arg0->selected + ((sp32 & 0x400) > 0)) - ((sp32 & 0x800) > 0);
            if (arg0->selected < var_a0) {
                arg0->selected = 3;
            }
            if (arg0->selected >= 4) {
                arg0->selected = var_a0;
            }
            if (sp32 & 0xC00) {
                Audio_PlayDefaultSound(0xCF01);
            }
        }
        var_a0 = sp32 & 0x4000;
        if (sp32 & 0x8000) {
            func_87E04AFC(arg0);
            arg0->phase = 2;
            func_87E134E8();
            Audio_PlayDefaultSound(0xCF02);
            func_87E0168C(3, 0x8CU, 9);
        }
        if ((var_a0 != 0) && (func_87E13688() != 0)) {
            func_87E04D2C(arg0);
            arg0->phase = 3;
            Audio_PlayCue(3);
            func_87E0168C(3, 0x8CU, 0xE);
        }
        break;
    case 2:
        if (func_87E04AC4(arg0) != 0) {
            switch (arg0->selected) {
            case 0:
                sp3C = 0;
                arg0->session[0x2181] = 3;
                break;
            case 1:
                sp3C = 1;
                arg0->session[0x2181] = 2;
                break;
            case 2:
                sp3C = 2;
                arg0->session[0x2181] = 1;
                break;
            case 3:
                sp3C = 3;
                arg0->session[0x2181] = 0;
                break;
            }
        }
        break;
    case 3:
        if (func_87E04AC4(arg0) != 0) {
            sp3C = 4;
        }
        break;
    }
    func_87F0277C(&arg0->pool);
    func_87E04400(arg0);
    return sp3C;
}
/* mkdraft:func_87E04ED4 end */

void func_87E05128(void) {
    ResourceManager_LoadTextureFile(426);
}

void func_87E05148(MinigameSelectLevelMenu *arg0) { // PORT: typed (was void *, N64 offsets; the pointers were stored as s32)
    void *state;
    Gfx *displayList;
    s32 i;

    state = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->modelData = process_geo_layout(state, &D_87E19970);
    MainPool_FinalizeAllocation(state);
    displayList = func_87F08E7C(100, 26, 0, 2, 0xF000000);
    for (i = 0; i != 4; i++) {
        arg0->cards[i].index = i;
        arg0->cards[i].displayList = displayList;
        arg0->cards[i].image = GfxImage_Allocate(0, 2, 100, 26, 0);
    }
}

void func_87E0520C(MinigameSelectLevelMenu *arg0, u8 *arg1) { // PORT: the session is a pointer (was s32)
    arg0->session = arg1;
    arg0->phase = 0;
    func_8005493C((Pair80054210 *)arg0->unlocks);
    func_87E05128();
    func_87E05148(arg0);
    func_87E049A4(arg0);
}

extern void GfxImage_SetRenderTarget(Gfx **displayList, GfxImage *image);// PORT: as defined in game/src/7A50.c
extern void GfxImage_FillRectangle(Gfx **, s32, s32, s32, s32, s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h

// Draws one framed 100x26 panel per entry of the list at arg0 + 0x14, walking the
// entries through their 0x04 link and taking the panel's resource from the entry
// at +0x20. ResourceManager_GetTexture's second argument is selected from the four-element
// D_87E19A34 table (4, 5, 3, 6) by the resource index at entry + 0x00.
void func_87E05258(MinigameSelectLevelMenu *arg0) { // PORT: typed (was u8 *, N64 offsets)
    MinigameModelSlot *node;
    MinigameSelectLevelCard *child;
    void *handle; // PORT: a pointer (was 32-bit)
    s32 pad[4]; // FAKE: four unused homes; the frame is 0x80 with them and 0x70 without (diff score 10).

    node = arg0->pool.head;
    while (node != NULL) {
        child = node->data;
        GfxImage_SetRenderTarget(&D_800D0510, child->image);
        GfxImage_FillRectangle(&D_800D0510, 0, 0, 100, 26, 0xFFFE);
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, G_RM_TEX_EDGE, G_RM_TEX_EDGE2);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF279);
        handle = ResourceManager_GetTexture(426, D_87E19A34[child->index]);
        Texture_Draw(0, 0, handle, 0, 0);
        gSPDisplayList(D_800D0510++, D_80094F50);
        node = node->next;
    }
}


// arg0 already sits in $a0 when it reaches func_87E05258, so forwarding it adds
// no instruction.
void func_87E053D0(MinigameSelectLevelMenu *arg0) {
    func_87E05258(arg0);
    BgStage_DrawFrame();
}
