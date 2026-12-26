#include "global.h"
#include "fragment63.h"
#include "585D0.h"
#include "8470.h"
#include "audio_cue_dispatch.h"
#include "36300.h"
#include "3D630.h"
#include "3FBE0.h"
#include "4CC20.h"
#include "fragment64_shared.h"
#include "geo.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: MainPool_AllocAligned is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: GfxImage_Allocate is declared in port_types.h
Gfx *func_87F08E7C(u16, u16, u8, u8, s32);
// PORT: main_pool_get_available is declared in main_pool.h
void* GeoNode_CreateContainer(void*, void*);
void* process_geo_layout(void*, void*);
#include "controller.h"

s32 func_87E10E64(s32);
s32 func_87E10EA8(s32);
s32 func_87E10F2C(s32);

// PORT: the player menu (MinigameSelectPlayerMenu) and its pool slots are reached by field throughout this file; the
// decomp read them at N64 offsets.
void func_87E027E0(MinigameSelectPlayerMenu *arg0)
{
  s32 *sp1C;
  s32 temp_v0_2;
  int temp_v0;
  u8 *temp_v1;
  temp_v1 = arg0->session;
  temp_v0 = temp_v1[0x2180];
  switch (temp_v0)
  {
    case 0:

    case 1:
      if (temp_v1[0x2182] != 0)
    {
      sp1C = D_87E19934[arg0->selected];
    }
    else
    {
      sp1C = D_87E19964;
    }
      break;

    case 3:
      sp1C = D_87E19934[arg0->selected + 2];
      break;

  }

  temp_v0_2 = arg0->phase;
  if ((temp_v0_2 == 2) || (temp_v0_2 == 3))
  {
    func_87E10EA8(-1);
    func_87E10F2C(-1);
    return;
  }
  func_87E10E64(sp1C[0]);
  func_87E10EA8(sp1C[1]);
  func_87E10F2C(sp1C[2]);
}
/* mkdraft:func_87E028D8 begin */
extern void func_87F024CC(void);
// PORT: func_87F024F4 is declared in port_types.h
// PORT: func_87F0252C is declared in port_types.h

void func_87E028D8(MinigameSelectPlayerMenu *arg0) {
    void *pool;
    MinigameModelSlot *sp28;
    MinigameModelSlot *sp24;
    MinigameModelSlot *temp_s1;
    s32 i;

    pool = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->geoRoot = process_geo_layout(pool, &D_87E198E4);
    sp28 = MainPool_AllocAligned(pool, 2 * sizeof(MinigameModelSlot), 4);
    sp24 = MainPool_AllocAligned(pool, 4 * sizeof(MinigameModelSlot), 4);
    temp_s1 = MainPool_AllocAligned(pool, 4 * sizeof(MinigameModelSlot), 4);
    MainPool_FinalizeAllocation(pool);
    GeoNode_CreateContainer(0, &D_87E1EB60);
    // Each pool slot's data points at its record: the two cards, the four player icons, the four port icons.
    for (i = 0; i < 2; i++) {
        sp28[i].data = &arg0->cards[i];
    }
    for (i = 0; i < 4; i++) {
        sp24[i].data = &arg0->icons[i];
    }
    for (i = 0; i < 4; i++) {
        temp_s1[i].data = &arg0->ports[i];
    }
    func_87F024CC();
    func_87F024F4(&arg0->cardPool, sp28, 2);
    func_87F0252C(&D_87E1EB60, &arg0->iconPool, sp24, 4);
    func_87F0252C(&D_87E1EB60, &arg0->portPool, temp_s1, 4);
}
/* mkdraft:func_87E028D8 end */

void func_87E02A28(void) { ResourceManager_LoadTextureFile(0x1A8); ResourceManager_LoadTextureFile(0x1B2); ResourceManager_LoadTextureFile(0x1A3); ResourceManager_LoadTextureFile(0x1A5); ResourceManager_LoadTextureFile(0x1A6); ResourceManager_LoadTextureFile(0x1A7); }

void func_87E02A70(MinigameSelectPlayerMenu *arg0) {
    void *state;
    Gfx *unk;
    s32 i;
    MinigameSelectCard *record;

    state = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->cardModel = process_geo_layout(state, D_87E19848);
    arg0->iconModel = process_geo_layout(state, D_87E1987C);
    arg0->portModel = process_geo_layout(state, D_87E198B0);
    MainPool_FinalizeAllocation(state);
    unk = func_87F08E7C(156, 51, 0, 2, 0xF000000);
    record = arg0->cards;
    for (i = 0; i != 2; i++, record++) {
        record->frame = 0;
        record->kind = i;
        record->displayList = unk;
        record->image = GfxImage_Allocate(0, 2, 156, 51, 0);
    }
}
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_87E02B60(void) {
    MinigameModelSlot *slot = D_87F119DC;
    unk_func_87E03470 *obj;
    s32 sel[1];
    s32 angle;
    f32 frac;

    obj = slot->data;
    if ((1 << obj->unk_00) & D_87E1EB78->session[0x2182]) {
        sel[0] = obj->unk_00 + 6;
        if (D_87E1EB78->selected == 0) {
            obj->unk_0C += 255.0f;
            if (obj->unk_0C > 4095.0f) {
                obj->unk_0C = 4095.0f;
            }
            obj->unk_10 += 0.1f;
            if (obj->unk_10 > 1.0f) {
                obj->unk_10 = 1.0f;
            }
        } else {
            obj->unk_0C -= 1023.0f;
            if (obj->unk_0C < 0) {
                obj->unk_0C = 0.0f;
            }
            obj->unk_10 -= 0.1f;
            if (obj->unk_10 < 0.0f) {
                obj->unk_10 = 0.0f;
            }
        }
    } else {
        if (D_87E1EB78->session[0x2180] == 3) {
            sel[0] = 0;
        } else {
            sel[0] = 1;
        }
        obj->unk_0C -= 1023.0f;
        if (obj->unk_0C < 0) {
            obj->unk_0C = 0.0f;
        }
        obj->unk_10 -= 0.1f;
        if (obj->unk_10 < 0.0f) {
            obj->unk_10 = 0.0f;
        }
    }
    frac = (slot->frames % 60) / 60.0f;
    slot->model.unk_01E.z = obj->unk_0C * D_80087E50[(u16)(u32)(65535.0f * frac) >> 4];
    frac = (slot->frames % 15) / 15.0f;
    angle = (u16)(u32)(65535.0f * frac) >> 4;
    slot->model.unk_030.x = obj->unk_10 * D_80087E50[angle] * 0.05f + 0.62f;
    slot->model.unk_030.y = obj->unk_10 * D_80088E50[angle] * 0.025f + 0.62f;
    obj->unk_08 = Texture_GetData((u8 *)ResourceManager_GetTexture(0x1B2, sel[0]));
}

extern void GeoRender_ApplyMaterialState(void);
void func_87E02F40(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameModelSlot *temp_v0;
    unk_func_87E03470 *temp_a0;
    if (arg0 == 5) {
        context = D_8009491C;
        temp_v0 = (MinigameModelSlot *)context->unk_000.unk_14;
        temp_a0 = temp_v0->data;
        gDPPipeSync(D_800D0510++);
        gDPSetTextureFilter(D_800D0510++, G_TF_BILERP);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        gSPSegment(D_800D0510++, 0xF, temp_a0->unk_08);
        gSPDisplayList(D_800D0510++, temp_a0->unk_04);
        GeoRender_ApplyMaterialState();
    }
}

void D_87E03018(void) {}

extern u8 func_8005D92C(s32 index);
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_87E03020(MinigameSelectPortIcon *arg0) {
    s32 result = -1;
    if (GbSave_GetPortAvailability(arg0->port) != 1) {
        switch (func_8005D92C(arg0->port)) {
            case 1: result = 4; break;
            case 2: result = 2; break;
            case 3: result = 0; break;
            case 4: result = 6; break;
            case 5: result = 3; break;
            case 6: result = 5; break;
            case 7: result = 1; break;
        }
    }
    if (result != -1) {
        arg0->texture = Texture_GetData((u8 *)ResourceManager_GetTexture(0x1A3, result));
    } else {
        arg0->texture = NULL;
    }
}
extern void GeoRender_ApplyMaterialState(void);
void func_87E030F0(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameModelSlot *temp_v0;
    MinigameSelectPortIcon *temp_s0;
    if (arg0 == 5) {
        context = D_8009491C;
        temp_v0 = (MinigameModelSlot *)context->unk_000.unk_14;
        temp_s0 = temp_v0->data;
        func_87E03020(temp_s0);
        if (temp_s0->texture != NULL) {
            gDPPipeSync(D_800D0510++);
            gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
            gSPSegment(D_800D0510++, 0xF, temp_s0->texture);
            gSPDisplayList(D_800D0510++, temp_s0->displayList);
            GeoRender_ApplyMaterialState();
        }
    }
}

/* mkdraft:func_87E031C0 begin */
extern void GfxImage_SetRenderTarget(Gfx **displayList, GfxImage *image);// PORT: as defined in game/src/7A50.c
extern void GfxImage_FillRectangle(Gfx **, s32, s32, s32, s32, s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
// The frame helpers forward the texture address returned by ResourceManager_GetTexture.
//@src/fragments/63/fragment63_305090.c
void func_87E031C0(MinigameSelectPlayerMenu *arg0) {
    MinigameModelSlot *node;
    MinigameSelectCard *sub;
    void *texture; // PORT: a pointer (was 32-bit)
    void *frame;

    node = arg0->cardPool.head;
    if (node != NULL) {
        do {
            sub = node->data;
            GfxImage_SetRenderTarget(&D_800D0510, sub->image);
            GfxImage_FillRectangle(&D_800D0510, 0, 0, 156, 51, 0xFFFE);
            gSPDisplayList(D_800D0510++, D_80094E38);
            gDPSetTextureFilter(D_800D0510++, G_TF_POINT);
            gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
            gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF279);
            switch (sub->kind) {
            case 0:
                if (arg0->session[0x2180] == 3) {
                    texture = ResourceManager_GetTexture(424, 8);
                } else {
                    texture = ResourceManager_GetTexture(424, 7);
                }
                Texture_Draw(0, 0, texture, 0, 0);
                Geo_RenderRootNode(arg0->geoRoot);
                break;
            case 1:
                switch (arg0->session[0x2180]) {
                case 0:
                    texture = ResourceManager_GetTexture(424, 2);
                    frame = func_87E01798(sub->frame);
                    break;
                case 1:
                    texture = ResourceManager_GetTexture(424, 3);
                    frame = func_87E017CC(sub->frame);
                    break;
                case 3:
                    texture = ResourceManager_GetTexture(424, 1);
                    frame = func_87E01834(sub->frame);
                    break;
                default:
                    texture = NULL;
                    frame = NULL;
                    break;
                }
                Texture_Draw(0, 0, texture, 0, 0);
                Texture_Draw(102, 3, frame, 0, 0);
                break;
            }
            gSPDisplayList(D_800D0510++, D_80094F50);
            node = node->next;
        } while (node != NULL);
    }
}
/* mkdraft:func_87E031C0 end */

void func_87E03448(MinigameSelectPlayerMenu *arg0) {
    func_87E031C0(arg0);
    BgStage_DrawFrame();
}

extern Gfx *func_87F08DF8(void *, f32, f32, s32);

void func_87E03470(MinigameSelectPlayerMenu *arg0) {
    s32 i;
    Gfx *resource;
    unk_func_87E03470 *entry;

    entry = arg0->icons;
    resource = func_87F08DF8((void *)ResourceManager_GetTexture(434, 1), 0.0f, 10.0f, 0x0F000000);
    for (i = 0; i < 4; i++) {
        entry[i].unk_00 = i;
        entry[i].unk_04 = resource;
        entry[i].unk_08 = Texture_GetData((u8 *)ResourceManager_GetTexture(434, 1));
        entry[i].unk_0C = 0.0f;
        entry[i].unk_10 = 0.0f;
    }
}

extern Gfx *func_87F08E3C(void *, s32);
void func_87E03518(MinigameSelectPlayerMenu *arg0) {
    MinigameSelectPortIcon *entry;
    Gfx *resource;
    s32 i;

    resource = func_87F08E3C((void *)ResourceManager_GetTexture(0x1A3, 0), 0x0F000000);
    entry = arg0->ports;
    for (i = 0; i < 4; i++) {
        entry->port = i;
        entry->displayList = resource;
        func_87E03020(entry);
        entry++;
    }
}

void func_87E03594(MinigameSelectPlayerMenu *arg0, u8 *arg1) {
    arg0->session = arg1;
    arg0->phase = 0;
    func_87E02A28();
    func_87E02A70(arg0);
    func_87E03470(arg0);
    func_87E03518(arg0);
    func_87E028D8(arg0);
}

extern void func_87F0B0FC(void *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4);
extern void func_87F0B154(void *arg0);
extern void func_87F0B4AC(void *arg0, void *arg1, void *arg2, void *arg3);

void func_87E035E4(void) {
    MinigameModelSlot *slot = D_87F119DC;
    MinigameSelectCard *obj;
    Vec3f saved;
    u8 alpha;

    obj = slot->data;
    func_87F0B4AC(obj->motion, &slot->model.unk_024, &slot->model.unk_030, &slot->model.unk_01E);
    if (D_87E1EB78->selected == obj->kind) {
        if (slot->model.unk_03C.r < 230) {
            slot->model.unk_03C.r += 25;
        } else {
            slot->model.unk_03C.r = 255;
        }
        obj->frame++;
        saved = slot->model.unk_024;
        slot->model.unk_024.z += 30.0f;
        func_87E13558(slot, -90.0f, -2.0f, 0.0f, 6);
        slot->model.unk_024 = saved;
        func_87F0B0FC(obj->motion, 0.0f, 30.0f, 10.0f, 6);
    } else {
        slot->model.unk_03C.r -= 25;
        if (slot->model.unk_03C.r < 200) {
            slot->model.unk_03C.r = 200;
        }
        obj->frame = 0;
        func_87F0B154(obj->motion);
    }
    alpha = slot->model.unk_03C.r;
    slot->model.unk_03C.b = alpha;
    slot->model.unk_03C.g = alpha;
}

extern void GeoRender_ApplyMaterialState(void);
void func_87E0375C(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameModelSlot *temp_a0;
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

/* mkdraft:func_87E03850 begin */
// PORT: func_87F025B8 is declared in port_types.h
extern void func_87E0168C(s32, u8, s32);
extern s32 func_87F0AFD0(u8 *arg0, f32 *arg1, f32 *arg2, s16 *rotation);
extern void func_87F0B1A4(u8 *, u8 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c

void func_87E03850(MinigameSelectPlayerMenu *arg0) {
    s32 i;
    MinigameModelSlot *entry;
    u8 *node;
    MinigameSelectCard *child;

    func_87F02684(&arg0->cardPool);
    for (i = 0; i < 2; i++) {
        entry = func_87F025B8(&arg0->cardPool, func_87E035E4);
        if (entry != NULL) {
            node = (u8 *)&entry->model;
            child = entry->data;
            ModelRenderer_ClearDisplayObject(node);
            Model_InitDisplayObject(node, 0, -1, arg0->cardModel);
            entry->model.unk_000.unk_14 = (intptr_t)entry;
            entry->model.unk_024.x = D_87E19800[i * 3];
            entry->model.unk_024.y = D_87E19800[i * 3 + 1];
            entry->model.unk_024.z = D_87E19800[i * 3 + 2];
            entry->model.unk_01E.y = -0x4000;
            if (i == arg0->selected) {
                entry->model.unk_03C.rgba = -1;
            } else {
                entry->model.unk_03C.rgba = 0xC8C8C8FF;
            }
            func_87F0AFD0(child->motion, &entry->model.unk_024.x, &entry->model.unk_030.x, &entry->model.unk_01E.x);
            func_87F0B1A4(child->motion, (u8 *)&entry->model.unk_024, D_87E19818[i * 3],
                          D_87E19818[i * 3 + 1], D_87E19818[i * 3 + 2], 10, 0x1000);
            func_87F0B2F4(child->motion, (u8 *)&entry->model.unk_01E, 0.0f, 0.0f, 0.0f,
                          10, 0xC000);
        }
    }
    func_87E0168C(3, 140, 9);
}
/* mkdraft:func_87E03850 end */

void func_87E03A08(MinigameSelectPlayerMenu *arg0) {
 s32 i;
 MinigameModelSlot *entry;
 u8 *node;
 F2684State *base;
 f64 offset;
 f32 scale;
 f32 upper;
 f32 lower;
 f64 spacing;
 f64 start;
 base = &arg0->iconPool;
 func_87F02684(base);
 upper = 5.0f;
 lower = -7.0f;
 offset = -78.0;
 start = 18.0;
 spacing = 40.0;
 scale = 0.62f;
 for (i = 0; i < 4; i++) {
  entry = func_87F025B8(base, func_87E02B60);
  if (entry != NULL) {
   node = (u8 *)&entry->model;
   ModelRenderer_ClearDisplayObject(node);
   Model_InitDisplayObject(node, 0, -1, arg0->iconModel);
   entry->model.unk_000.unk_14 = (intptr_t)entry;
   entry->model.unk_024.x = i * spacing + start + offset;
   if (arg0->session[0x2180] == 3) {
    entry->model.unk_024.y = lower;
   } else {
    entry->model.unk_024.y = upper;
   }
   entry->model.unk_030.z = scale;
   entry->model.unk_030.y = scale;
   entry->model.unk_030.x = scale;
  }
 }
}
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h

void func_87E03B70(MinigameSelectPlayerMenu *arg0) {
    s32 var_s2;
    MinigameModelSlot *var_v0;
    u8 *temp_s1;
    F2684State *base;
    f64 var_f4;
    f32 var_f0;

    base = &arg0->portPool;
    func_87F02684(base);
    if ((arg0->session[0x2180] == 0) || (arg0->session[0x2180] == 1)) {
        var_f0 = -10.0f;
        var_f4 = -78.0;
        for (var_s2 = 0; var_s2 < 4; var_s2++) {
            var_v0 = func_87F025B8(base, &D_87E03018);
            if (var_v0 != NULL) {
                temp_s1 = (u8 *)&var_v0->model;
                ModelRenderer_ClearDisplayObject(temp_s1);
                Model_InitDisplayObject(temp_s1, 0, -1, arg0->portModel);
                var_v0->model.unk_000.unk_14 = (intptr_t)var_v0;
                var_v0->model.unk_024.y = var_f0;
                var_v0->model.unk_024.x = var_s2 * 40.0 + 18.0 + var_f4;
                var_v0->model.unk_030.z = 0.625f;
                var_v0->model.unk_030.y = 0.625f;
                var_v0->model.unk_030.x = 0.625f;
            }
        }
    }
}

void func_87E03CBC(MinigameSelectPlayerMenu *arg0) { func_87E03850(arg0); func_87E03A08(arg0); func_87E03B70(arg0); }

extern void func_87E13490();
extern void func_87E134C0();
void func_87E03CEC(MinigameSelectPlayerMenu *arg0) {
    arg0->selected = 0;
    arg0->phase = 0;
    func_87E03CBC(arg0);
    func_87E134C0();
    func_87E13490();
    func_87E13480(0);
}

void func_87E03D28(MinigameSelectPlayerMenu *arg0) {
    func_87F02684(&arg0->cardPool);
}

s32 func_87E03D48(MinigameSelectPlayerMenu *arg0) {
    MinigameSelectCard *p;
    s32 result;
    s32 i;
    p = arg0->cards;
    result = 1;
    i = 0;
    do {
        if (*(s32 *)(p->motion + 0x84) != 0) {
            result = 0;
            break;
        }
        i++;
        p++;
    } while (i != 2);
    return result;
}

extern void func_87F0B1A4(u8 *, u8 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);
void func_87E03D80(MinigameSelectPlayerMenu *arg0) {
    MinigameSelectCard *sub;
    MinigameModelSlot *node;
    f32 *vec;
    s32 var_s2;

    node = arg0->cardPool.head;
    if (node != NULL) {
        vec = D_87E19830;
        var_s2 = 10;
        do {
            sub = node->data;
            func_87F0B1A4(sub->motion, (u8 *)&node->model.unk_024, vec[0], vec[1], vec[2], var_s2, 0x2000);
            func_87F0B2F4(sub->motion, (u8 *)&node->model.unk_01E, 180.0f, 0.0f, 0.0f, var_s2, 0);
            node = node->next;
            vec += 3;
            var_s2 += 5;
        } while (node != NULL);
    }
}

/* mkdraft:func_87E03E48 begin */
extern void func_87F0B1A4(u8 *, u8 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, u8 *, f32, f32, f32, s32, s32);

// Walks the card list. func_87F0B1A4 moves each card down by 360 (priority 15); func_87F0B2F4 then randomizes its
// rotation from three LCG draws (Math_NextLcg), scaled to -45..45, -45..45 and -180..180 degrees. func_87E03D80
// above is the same walk with the fixed angle table instead of the draws.

void func_87E03E48(MinigameSelectPlayerMenu *arg0) {
    u32 rand_x;
    u32 rand_y;
    u32 rand_z;
    u8 *state;
    MinigameSelectCard *object;
    MinigameModelSlot *node;

    node = arg0->cardPool.head;
    if (node != NULL) {
        do {
            object = node->data;
            state = object->motion;
            func_87F0B1A4(state, (u8 *)&node->model.unk_024, node->model.unk_024.x,
                node->model.unk_024.y + -360.0f, node->model.unk_024.z, 0xF, 0x2000);
            rand_x = Math_NextLcg();
            rand_y = Math_NextLcg();
            rand_z = Math_NextLcg();
            func_87F0B2F4(state, (u8 *)&node->model.unk_01E, ((Port_IdoU32ToF32(rand_x) / 4294967296.0f) * 90.0f) - 45.0f,
                ((Port_IdoU32ToF32(rand_y) / 4294967296.0f) * 90.0f) - 45.0f,
                ((Port_IdoU32ToF32(rand_z) / 4294967296.0f) * 360.0f) - 180.0f, 0xF, 0);
            node = node->next;
        } while (node != NULL);
    }
}
/* mkdraft:func_87E03E48 end */

s32 func_87E03FF0(MinigameSelectPlayerMenu *arg0) {
    s32 result;
    u8 *p;
    p = arg0->session;
    result = ((p[0x2182] & 1) != 0);
    if (result) {
        ;
        return func_87E016D8(p) >= 2;
    }
    return result; // PORT: v0 still holds the flag test, 0 here
}

s32 func_87E04030(MinigameSelectPlayerMenu *arg0) {
    // the second card slot's card: idle once its motion's word at 0x84 is clear
    MinigameSelectCard *item = arg0->cardPool.items[1].data;
    return *(s32 *)(item->motion + 0x84) == 0;
}

void func_87E04048(MinigameSelectPlayerMenu *arg0) {
    MinigameModelSlot *node;
    MinigameSelectCard *state;

    if (arg0->session[0x2180] == 3) {
        node = &arg0->cardPool.items[1];
        state = node->data;
        if ((*(s32 *)(state->motion + 0x84) == 0) && (((unk_func_87E04048 *)(state->motion + 0x68))->unk_00_30 == 0)) {
            if (func_87E03FF0(arg0) != 0) {
                func_87F0B2F4(state->motion, (u8 *)&node->model.unk_01E, 0.0f, 0.0f, 0.0f, 15, 0xC000);
            } else {
                func_87F0B2F4(state->motion, (u8 *)&node->model.unk_01E, 180.0f, 0.0f, 0.0f, 15, 0x8000);
            }
        }
    }
}

/* mkdraft:func_87E04114 begin */
extern s32 Audio_PlayDefaultSound(s32);
extern void func_87E0168C(s32 arg0, u8 arg1, s32 arg2);
// PORT: func_87F0277C is declared in port_types.h



s32 func_87E04114(MinigameSelectPlayerMenu *arg0) {

    s32 move_down;
    s32 move_up;
    s32 result;
    u16 input_buttons;
    u16 flags;
    s32 i;
    s32 state;
    u8 bit;
    ControllerState *rec;
    u8 *p;
    result = 2;
    D_87E1EB78 = arg0;
    input_buttons = func_87F0E610(func_87E016C8(), -1);
    flags = input_buttons;
    switch (arg0->phase) {
    case 0:
        if (func_87E03D48(arg0) != 0) {
            arg0->phase = 1;
            func_87E04048(arg0);
        }
        break;

    case 1:
        state = arg0->selected;
        switch (state) {
        case 0:
            rec = D_800CE060;
            for (i = 0; i != 4; i++, rec++) {
                if (rec->buttonsPressed & 0x8000) {
                    p = arg0->session;
                    bit = (1 << i) & 0xFF;
                    if (p[0x2182] & bit) {
                        p[0x2182] &= ~bit;
                        Audio_PlayDefaultSound(0xCF02);
                    } else {
                        p[0x2182] |= bit;
                        Audio_PlayDefaultSound(0xCF02);
                    }
                }
            }

            func_87E04048(arg0);
            break;

        case 1:
            if (flags & 0x8000) {
                func_87E03D80(arg0);
                arg0->phase = 2;
                func_87E134E8();
                Audio_PlayDefaultSound(0xCF02);
                func_87E0168C(3, 0x8C, 0xE);
            }
            break;

        }

        if (((func_87E1369C() != 0) && (!(flags & 0x8000))) && (!(flags & 0x4000))) {
            if (arg0->session[0x2180] == 3) {
                if (func_87E03FF0(arg0) == 0) {
                    arg0->selected = 0;
                    flags &= 0xF3FF;
                }
                if (func_87E04030(arg0) == 0) {
                    flags &= 0xF3FF;
                }
            }
            move_down = (flags & 0x400) > 0;
            move_up = (flags & 0x800) > 0;
            arg0->selected = (arg0->selected + move_down) - move_up;
            if (arg0->selected < 0) {
                arg0->selected = 1;
            }
            if (arg0->selected >= 2) {
                arg0->selected = 0;
            }
            if (flags & 0xC00) {
                Audio_PlayDefaultSound(0xCF01);
            }
        }
        if ((flags & 0x4000) && (func_87E13688() != 0)) {
            func_87E03E48(arg0);
            arg0->phase = 3;
            Audio_PlayCue(3);
            func_87E0168C(3, 0x8C, 0xE);
        }
        break;

    case 2:
        if (func_87E03D48(arg0) != 0) {
            result = 0;
        }
        break;

    case 3:
        if (func_87E03D48(arg0) != 0) {
            result = 1;
        }
        break;

    }

    func_87F0277C(&arg0->cardPool);
    func_87F0277C(&arg0->iconPool);
    func_87F0277C(&arg0->portPool);
    func_87E027E0(arg0);
    return result;

}
/* mkdraft:func_87E04114 end */
