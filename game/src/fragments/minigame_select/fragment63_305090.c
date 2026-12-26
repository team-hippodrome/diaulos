#include "global.h"
#include "fragment63.h"
#include "8470.h"
#include "audio_cue_dispatch.h"
#include "3280.h"
#include "36300.h"
#include "3FBE0.h"
#include "3A00.h"
#include "4CC20.h"
#include "7A50.h"
#include "fragment64_shared.h"
#include "geo.h"


// PORT: ResourceManager_GetTexture is declared in port_types.h
void *func_87E01720(s32 arg0, s32 arg1, s32 arg2, s32 arg3, void *arg4) {
    u32 index;

    index = ((u32)arg0 % ((u32)arg1 * (u32)arg2)) / (u32)arg1;
    return ResourceManager_GetTexture(arg3, ((u8 *)arg4)[index]);
}

void *func_87E01798(s32 arg0) {
    return func_87E01720(arg0, 4, 4, 0x1A6, D_87E19720);
}

void *func_87E017CC(s32 arg0) {
    return func_87E01720(arg0, 3, 8, 0x1A7, D_87E19724);
}

void *func_87E01800(s32 arg0) {
    return func_87E01720(arg0, 3, 6, 0x1A4, D_87E1972C);
}

void *func_87E01834(s32 arg0) {
    return func_87E01720(arg0, 3, 8, 0x1A5, D_87E19734);
}

/* mkdraft:func_87E01868 begin */
extern void func_87F0B154(void *);
extern void func_87F0B0FC(void *, f32, f32, f32, s32);
extern void func_87F0B4AC(void *, void *, void *, void *);
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);


void func_87E01868(void) { // PORT: the slot, its card and the menu by field (were N64 offsets)
    MinigameModelSlot *slot = D_87F119DC;
    MinigameSelectCard *obj;
    Vec3f saved;
    u8 alpha;

    obj = slot->data;
    if ((D_87E1EB50->phase == 2) && (D_87E1EB50->selected == obj->kind) && (*(s32 *)(obj->motion + 0x84) == 0)) {
        func_87F0B2F4(obj->motion, (u8 *)&slot->model.unk_01E, 0.0f, 90.0f, 0.0f, 0xA, 0x8000);
    }
    func_87F0B4AC(obj->motion, &slot->model.unk_024, &slot->model.unk_030, &slot->model.unk_01E);
    if (D_87E1EB50->selected == obj->kind) {
        if ((s32)slot->model.unk_03C.r < 245) {
            slot->model.unk_03C.r += 0xA;
        } else {
            slot->model.unk_03C.r = 0xFF;
        }
        obj->frame += 1;
        saved = slot->model.unk_024;
        slot->model.unk_024.z += 30.0f;
        func_87E13558(slot, -56.0f, 26.0f, 0.0f, 6);
        slot->model.unk_024 = saved;
        if (D_87E1EB50->phase != 2) {
            func_87F0B0FC(obj->motion, -50.0f, 30.0f, 10.0f, 6);
        }
    } else {
        slot->model.unk_03C.r -= 0xA;
        if ((s32)slot->model.unk_03C.r < 200) {
            slot->model.unk_03C.r = 200;
        }
        obj->frame = 0;
        func_87F0B154(obj->motion);
    }
    alpha = slot->model.unk_03C.r;
    slot->model.unk_03C.b = alpha;
    slot->model.unk_03C.g = alpha;
}
/* mkdraft:func_87E01868 end */

/* mkdraft:func_87E01A5C begin */
extern void GeoRender_ApplyMaterialState(void);

void func_87E01A5C(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameModelSlot *temp_a0; // PORT: the slot and its card by field (were N64 offsets)
    MinigameSelectCard *temp_a1;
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
    }}
/* mkdraft:func_87E01A5C end */

// PORT: func_87F02684 is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern s32 func_87F0AFD0(u8 *, f32 *, f32 *, s16 *);
extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B24C(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);


void func_87E01B50(MinigameSelectCardMenu *arg0) // PORT: typed (was void *, N64 offsets)
{
  MinigameModelSlot *node;
  MinigameSelectCard *base;
  u8 *ptr;
  s32 i;
  s32 phase;
  func_87F02684(&arg0->pool);
  for (i = 0; i < 4; i++)
  {
    node = func_87F025B8(&arg0->pool, func_87E01868);
    if (node != NULL)
    {
      base = node->data;
      ptr = (u8 *)&node->model;
      ModelRenderer_ClearDisplayObject(ptr);
      Model_InitDisplayObject(ptr, 0, -1, arg0->modelData);
      node->model.unk_000.unk_14 = (intptr_t)node;
      *(unk_D_87E1973C *)&node->model.unk_024 = *((unk_D_87E1973C *) (&D_87E1973C[(i * 3) + 0]));
      node->model.unk_030.x = 2.0f;
      node->model.unk_030.y = 2.0f;
      node->model.unk_030.z = 2.0f;
      if (i == arg0->selected)
      {
        node->model.unk_03C.rgba = -1;
      }
      else
      {
        node->model.unk_03C.rgba = 0xC8C8C8FF;
      }
      func_87F0AFD0(base->motion, &node->model.unk_024.x, &node->model.unk_030.x, &node->model.unk_01E.x);
      phase = (i % 2) ? (0x19) : (0x14);
      func_87F0B1A4(base->motion, &node->model.unk_024.x, D_87E1976C[(i * 3) + 0], D_87E1976C[(i * 3) + 1], D_87E1976C[(i * 3) + 2], phase, 0xC000);
      func_87F0B24C(base->motion, &node->model.unk_030.x, 1.0f, 1.0f, 1.0f, phase, 0);
      if (i < 2)
      {
        func_87F0B2F4(base->motion, (u8 *)&node->model.unk_01E, 0.0f, 0.0f, -360.0f, phase, 0x8000);
      }
      else
      {
        func_87F0B2F4(base->motion, (u8 *)&node->model.unk_01E, 0.0f, 0.0f, 360.0f, phase, 0x8000);
      }
    }
  }

}

// PORT: main_pool_alloc is declared in main_pool.h
extern void func_87F024CC(void);
// PORT: func_87F024F4 is declared in port_types.h
void func_87E01DB4(MinigameSelectCardMenu *arg0) { // PORT: typed (were N64 sizes and offsets)
    MinigameModelSlot *mem;
    s32 i;

    mem = main_pool_alloc(4 * sizeof(MinigameModelSlot), 0);
    for (i = 0; i < 4; i++) {
        mem[i].data = &arg0->cards[i];
    }
    func_87F024CC();
    func_87F024F4(&arg0->pool, mem, 4);
}

void func_87E01E24(MinigameSelectCardMenu *arg0) {
    s32 value;
    switch (arg0->session[0x2180]) {
        case 0: arg0->selected = 0; break;
        case 1: arg0->selected = 1; break;
        case 2: arg0->selected = 2; break;
        case 3: arg0->selected = 3; break;
    }
    value = arg0->selected;
    arg0->column = value % 2;
    arg0->row = value / 2;
}

extern void func_87E134C0();
extern void func_87E13490();
extern void func_87E0168C();
void func_87E01EB0(MinigameSelectCardMenu *arg0) {
    arg0->phase = 0;
    func_87E01E24(arg0);
    func_87E01B50(arg0);
    func_87E134C0();
    func_87E13490();
    func_87E13480(1);
    func_87E0168C(3, 0x8C, 0x2D);
}

void func_87E01F04(MinigameSelectCardMenu *arg0) {}

s32 func_87E01F0C(MinigameSelectCardMenu *arg0) { // PORT: typed (was u8 *)
    MinigameSelectCard *entry = arg0->cards;
    s32 result = 1;
    s32 index;
    index = 0;
    do {
        index++;
        if (*(s32 *)(entry->motion + 0x84) != 0) {
            result = 0;
            break;
        }
        entry++;
    } while (index != 4);
    return result;
}

extern void func_87F0B1A4(u8 *arg0, f32 *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5, s32 arg6);
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);

// Walks the list at arg0 + 0x14. Each entry carries an object at offset
// 0x20; func_87F0B1A4 receives the object's state at object + 0x10 and the
// entry's position floats at offsets 0x48..0x50. When the entry's word at
// offset 4 matches the owner's word at arg0 + 4 (arg2..arg4 are 0.0f, 20.0f
// and the third float plus 200.0f, priority 10), the angles stay fixed;
// otherwise the same call runs with the raw floats (second shifted by
// -360.0f, priority 15) and func_87F0B2F4 randomizes the rotation from
// three LCG draws at Math_NextLcg, each scaled from [0,1) over
// 4294967296.0f to -45..45, -45..45 and -180..180 degrees.
void func_87E01F44(MinigameSelectCardMenu *arg0) { // PORT: typed (was void *, N64 offsets)
    f32 var_ft1;
    f32 var_ft2;
    u32 temp_s2;
    u32 temp_s3;
    u32 temp_v0_2;
    u8 *temp_s1;
    MinigameSelectCard *temp_v0;
    MinigameModelSlot *var_s0;

    var_s0 = arg0->pool.head;
    if (var_s0 != NULL) {
        do {
            temp_v0 = var_s0->data;
            temp_s1 = temp_v0->motion;
            if (arg0->selected == temp_v0->kind) {
                func_87F0B1A4(temp_v0->motion, &var_s0->model.unk_024.x, 0.0f, 20.0f,
                    var_s0->model.unk_024.z + 200.0f, 0xA, 0x2000);
            } else {
                func_87F0B1A4(temp_s1, &var_s0->model.unk_024.x, var_s0->model.unk_024.x,
                    var_s0->model.unk_024.y + -360.0f, var_s0->model.unk_024.z, 0xF, 0x2000);
                temp_s2 = Math_NextLcg();
                temp_s3 = Math_NextLcg();
                temp_v0_2 = Math_NextLcg();
                var_ft2 = (f32)(u32)temp_s3;
                var_ft1 = (f32)(u32)temp_v0_2;
                func_87F0B2F4(temp_s1, (u8 *)&var_s0->model.unk_01E, ((Port_IdoU32ToF32(temp_s2) / 4294967296.0f) * 90.0f) - 45.0f,
                    ((var_ft2 / 4294967296.0f) * 90.0f) - 45.0f,
                    ((var_ft1 / 4294967296.0f) * 360.0f) - 180.0f, 0xF, 0);
            }
            var_s0 = var_s0->next;
        } while (var_s0 != NULL);
    }
}

extern void func_87E10E64(s32);
extern void func_87E10EA8(s32);
extern void func_87E10F2C(s32);
void func_87E02150(s32 *arg0) {
    s32 *entry = (s32 *)(D_87E1979C + arg0[1] * 0xC);

    if (arg0[0] == 2) {
        func_87E10EA8(-1);
        func_87E10F2C(-1);
    } else {
        func_87E10E64(entry[0]);
        func_87E10EA8(entry[1]);
        func_87E10F2C(entry[2]);
    }
}

/* mkdraft:func_87E021CC begin */
extern s32 Audio_PlayDefaultSound(s32);
extern void func_87E0168C(s32, s32, s32);
// PORT: func_87F0277C is declared in port_types.h


s32 func_87E021CC(MinigameSelectCardMenu *arg0) { // PORT: typed (was u8 *, N64 offsets)
    u32 sp34;
    s32 sp30;
    u16 temp_a1;

    sp34 = 5;
    sp30 = func_87E01F0C(arg0);
    D_87E1EB50 = arg0;
    temp_a1 = func_87F0E610(func_87E016C8(), -1);
    switch (arg0->phase) {
    case 0:
        if (sp30 != 0) {
            arg0->phase = 1;
        }
        break;
    case 1:
        if ((func_87E1369C() != 0) && !(temp_a1 & 0x8000) && !(temp_a1 & 0x4000)) {
            arg0->column = (s8) ((arg0->column + ((temp_a1 & 0x400) > 0)) - ((temp_a1 & 0x800) > 0));
            arg0->row = (s8) ((arg0->row + ((temp_a1 & 0x100) > 0)) - ((temp_a1 & 0x200) > 0));
            if (arg0->column < 0) {
                arg0->column = 1;
            }
            if (arg0->column >= 2) {
                arg0->column = 0;
            }
            if (arg0->row < 0) {
                arg0->row = 1;
            }
            if (arg0->row >= 2) {
                arg0->row = 0;
            }
            arg0->selected = (s32) ((arg0->row * 2) + arg0->column);
            if (temp_a1 & 0xF00) {
                Audio_PlayDefaultSound(0xCF01);
            }
        }
        if (temp_a1 & 0x8000) {
            func_87E01F44(arg0);
            arg0->phase = 2;
            func_87E134E8();
            Audio_PlayDefaultSound(0xCF02);
            func_87E0168C(3, 0x8C, 0xE);
        }
        if ((temp_a1 & 0x4000) && (func_87E13688() != 0)) {
            sp34 = 4;
            Audio_PlayCue(3);
        }
        break;
    case 2:
        if (sp30 != 0) {
            switch (arg0->selected) {
            case 0:
                arg0->session[0x2180] = 0;
                sp34 = 0;
                break;
            case 1:
                arg0->session[0x2180] = 1;
                sp34 = 1;
                break;
            case 2:
                arg0->session[0x2180] = 2;
                sp34 = 2;
                break;
            case 3:
                arg0->session[0x2180] = 3;
                sp34 = 3;
                break;
            }
        }
        break;
    }
    func_87F0277C(&arg0->pool);
    if (sp30 != 0) {
        func_87E02150((s32 *) arg0);
    }
    return sp34;
}
/* mkdraft:func_87E021CC end */

void func_87E02438(void) {
    ResourceManager_LoadTextureFile(0x1A4);
    ResourceManager_LoadTextureFile(0x1A5);
    ResourceManager_LoadTextureFile(0x1A6);
    ResourceManager_LoadTextureFile(0x1A7);
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern Gfx *func_87F08E7C(u16, u16, u8, u8, s32);
// PORT: GfxImage_Allocate is declared in port_types.h

void func_87E02470(MinigameSelectCardMenu *arg0) { // PORT: typed (was u8 *, N64 offsets)
    void *state;
    Gfx *unk;
    s32 i;
    MinigameSelectCard *record;

    state = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->modelData = process_geo_layout(state, &D_87E197CC);
    MainPool_FinalizeAllocation(state);
    unk = func_87F08E7C(124, 51, 0, 2, 0xF000000);
    record = arg0->cards;
    for (i = 0; i != 4; i++, record++) {
        record->frame = 0;
        record->kind = i;
        record->displayList = unk;
        record->image = GfxImage_Allocate(0, 2, 124, 51, 0);
    }
}

extern void GfxImage_FillRectangle(Gfx **, s32, s32, s32, s32, u16);
// PORT: Texture_Draw is declared in port_types.h

void func_87E02538(MinigameSelectCardMenu *arg0) { // PORT: typed (was u8 *, N64 offsets)
    s32 width = 124;
    s32 height = 51;
    void *texture; // PORT: a pointer (was 32-bit)
    void *frame;
    MinigameModelSlot *node;
    MinigameSelectCard *state;

    node = arg0->pool.head;
    if (node != NULL) {
        do {
            state = node->data;
            GfxImage_SetRenderTarget(&D_800D0510, state->image);
            GfxImage_FillRectangle(&D_800D0510, 0, 0, width, height, 0xFFFE);
            gSPDisplayList(D_800D0510++, D_80094E38);
            gDPSetTextureFilter(D_800D0510++, G_TF_POINT);
            gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
            gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF279);
            //!bug: a kind outside 0..3 can leave the image words uninitialized.
            switch (state->kind) {
            case 0:
                texture = ResourceManager_GetTexture(424, 5);
                frame = func_87E01798(state->frame);
                break;
            case 1:
                texture = ResourceManager_GetTexture(424, 6);
                frame = func_87E017CC(state->frame);
                break;
            case 2:
                texture = ResourceManager_GetTexture(424, 0);
                frame = func_87E01800(state->frame);
                break;
            case 3:
                texture = ResourceManager_GetTexture(424, 4);
                frame = func_87E01834(state->frame);
                break;
            }
            Texture_Draw(0, 0, texture, 0, 0);
            Texture_Draw(77, 3, frame, 0, 0);
            gSPDisplayList(D_800D0510++, D_80094F50);
            node = node->next;
        } while (node != NULL);
    }
}

void func_87E0276C(MinigameSelectCardMenu *arg0) {
    func_87E02538(arg0);
    BgStage_DrawFrame();
}

void func_87E02794(MinigameSelectCardMenu *arg0, u8 *arg1) { // PORT: typed (was void *, s32)
    arg0->session = arg1;
    arg0->phase = 0;
    func_87E01E24(arg0);
    func_87E02438();
    func_87E02470(arg0);
    func_87E01DB4(arg0);
}
