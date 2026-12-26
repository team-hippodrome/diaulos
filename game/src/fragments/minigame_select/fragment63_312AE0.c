#include "global.h"
#include "DiaulosPort.h" // PORT: Port_StickClaim (analog to digital)
#include "fragment63.h"
#include "44E70.h"
#include "4EE50.h"
#include "517E0.h"
#include "36300.h"
#include "39C70.h"
#include "3A00.h"
#include "3D630.h"
#include "3FBE0.h"
#include "40600.h"
#include "3280.h"
#include "4CC20.h"
#include "fragment64_shared.h"
#include "geo.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void* GeoNode_CreateContainer(void*, void*);
extern void Font_ClearItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroupAsset(s32 index, void *asset, void *callback, s32 arg3); // PORT: pointers (47580.h)



void func_87E0F170(void) {
    D_87E1EBB8->text = NULL;
    D_87E1EBB8->textPos = 0;
    D_87E1EBB8->textActive = 0;
}

void func_87E0F188(u8 *arg0) { // PORT: a pointer (was s32)
    if ((D_87E1EBB8->text != arg0) && ((D_87E1EBB8->textActive & 1) == 0)) {
        D_87E1EBB8->text = arg0;
        D_87E1EBB8->textPos = 0;
        D_87E1EBB8->textActive = 1;
    }
}

s32 func_87E0F1C4(void)
{
    MinigameSelectView *view = D_87E1EBB8;
    s32 r = 0;
    u8 *p;
    u8 *data;
    u8 *ptr;
    int idx;
    s8 cur;

    if (view->textActive & 1) {
        p = view->text;
        if (p != NULL) {
            data = p;
            idx = view->textPos;
            ptr = data + idx;
            cur = *ptr;
            if (cur & 0x80) {
                r = (unsigned short)(data[idx + 1] | (((u16)cur) << 8));
                view->textPos = idx + 1;
                idx = view->textPos;
                cur = data[idx];
            }
            else if (cur == 0x3C) {
                do {
                    view->textPos = idx + 1;
                    idx = view->textPos;
                    cur = data[idx];
                } while ((u32)cur != 0x3E);
                r = 0xA;
            }
            else {
                r = (unsigned short)cur;
            }
            if (cur == 0) {
                view->textActive &= 0xFFFE;
            }
            else {
                view->textPos = idx + 1;
            }
        }
    }
    return r;
}

extern void Audio_PlayDefaultSound(s32);
void func_87E0F288(MinigameModelSlot *arg0, s32 arg1) { // PORT: typed (was void *)
    MinigameModelSlot *state = arg0;
    s32 value = state->flags;
    if (((s32)((u32)value << 3) >= 0) && ((s32)((u32)arg1 << 3) < 0)) {
        Audio_PlayDefaultSound(0xCF01);
        value = state->flags;
    }

    if (((s32)((u32)value << 2) >= 0) && ((s32)((u32)arg1 << 2) < 0)) {
        Audio_PlayDefaultSound(0xCF02);
        value = state->flags;
    }

    if (((s32)((u32)value << 1) >= 0) && ((s32)((u32)arg1 << 1) < 0)) {
        Audio_PlayDefaultSound(0xCF01);
        value = state->flags;
    }

    state->flags = value | arg1;
    state->frames = 0;
}


void func_87E0F33C(void) {
    MinigameModelSlot *slot = D_87F119DC; // PORT: the slot as a host struct (was read at N64 offsets)
    s32 rounded;
    f32 angle;
    f32 level;

    // Bit 30 of the flags word, shifted into the sign bit as func_87E0F288 above tests
    // bits 28..30. An `& 0x40000000` test instead shares that constant with the
    // 0x40000000 call argument below, which loads a1 in the entry block rather than at
    // 87E0F4B8.
    if ((s32)((u32)slot->flags << 1) < 0) {
        if (slot->frames >= 5) {
            slot->model.unk_01E.z = 0;
            slot->flags &= ~0x40000000;
            slot->frames = 0;
        } else {
            angle = ((f32)slot->frames / 4) * 90.0f * 182.04167f;
            if (angle >= 0.0f) {
                rounded = (s32)(angle + 0.5f);
            } else {
                rounded = (s32)(angle - 0.5f);
            }
            // The table entry is bound to a local so both scaled terms read it from a
            // register: the retail object loads it at 87E0F434, then multiplies
            // (mul.s at 87E0F438). Inlined, the two mul.s results swap registers.
            {
                f32 cos_value = D_80088E50[(rounded & 0xFFFF) >> 4];
                angle = 90.0f * cos_value * 182.04167f;
            }
            if (angle >= 0.0f) {
                slot->model.unk_01E.z = (s16)(s32)(angle + 0.5f);
            } else {
                slot->model.unk_01E.z = (s16)(s32)(angle - 0.5f);
            }
        }
    }

    if (slot->flags & 0x20000000) {
        if (slot->frames >= 5) {
            slot->flags &= ~0x20000000;
            func_87E0F288(slot, 0x40000000);
        } else {
            angle = ((f32)slot->frames / 4) * 90.0f * 182.04167f;
            if (angle >= 0.0f) {
                rounded = (s32)(angle + 0.5f);
            } else {
                rounded = (s32)(angle - 0.5f);
            }
            // The table entry is bound to a local so the subtraction from 1.0f starts
            // the scaled expression: the retail object loads the entry at 87E0F55C and
            // materializes 1.0f at 87E0F560.
            {
                f32 cos_value = D_80088E50[(rounded & 0xFFFF) >> 4];
                angle = ((f32)1 - cos_value) * 90.0f * 182.04167f;
            }
            if (angle >= 0.0f) {
                slot->model.unk_01E.z = (s16)(s32)(angle + 0.5f);
            } else {
                slot->model.unk_01E.z = (s16)(s32)(angle - 0.5f);
            }
        }
    }

    if (slot->flags & 0x10000000) {
        slot->model.unk_030.z += 0.25f;
    } else {
        slot->model.unk_030.z -= 0.25f;
    }

    level = slot->model.unk_030.z;
    if (level > 1.0f) {
        slot->model.unk_030.z = 1.0f;
        level = slot->model.unk_030.z;
    }

    if (level < 0.0f) {
        slot->model.unk_030.z = 0.0f;
        level = slot->model.unk_030.z;
    }

    slot->model.unk_030.y = level;
    slot->model.unk_030.x = level;
}
/* mkdraft:func_87E0F33C end */

// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_87E0F664(s32 arg0, s32 arg1) {
    void *temp_v0;
    S1_unk_D_86002F58_004_000 *context;

    if (arg0 == 5) {
        context = D_8009491C;
        temp_v0 = context->unk_000.unk_14;
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFCFFFFFF, 0xFFFCF238);
        gSPSegment(D_800D0510++, 0xF,
                   Texture_GetData((u8 *)ResourceManager_GetTexture(0x170, 0)));
        gSPDisplayList(D_800D0510++, *(void **)((u8 *)temp_v0 + 0x648));
        GeoRender_ApplyMaterialState();
    }

}

void func_87E0F740(u8 *arg0, s32 arg1) {
    *(s32 *)(arg0 + 4) = arg1;
    *(s32 *)arg0 = 0;
}

extern void UiTree_GetDrawOrigin(s16 *);
// PORT: ResourceManager_GetTexture is declared in port_types.h


void func_87E0F74C(s32 arg0, void *arg1)
{
  void *temp_v0; // PORT: a pointer (was 32-bit)
  s16 coords[2];
  s32 sp5C;
  s32 sp58;
  s32 state;
  ControllerState *controller;
  u8 *p;
  s32 player;
  switch (arg0)
  {
    case 0:
      ((UiNode *)arg1)->status &= 0xFFFD;
      break;

    case 1:
      player = (s32)(intptr_t)((UiNode *)arg1)->userData; // PORT: the node's user data (was read at N64 offset 0x20)
      if ((1 << (0, player)) & D_87E1EBB8->session[0x2182])
    {
      controller = &D_800CE060[player];
      p = (u8 *)&D_87E1EBB8->sticks[player];
      state = *((u32 *) (p + 4));
      (*((u32 *) p))++;
      if (((state == 0) || (state == 1)) || (state == 2))
      {
        Port_StickClaim(PORT_STICK_XY); // PORT: the stick is read here (analog to digital leaves it alone)
        if ((controller->stickXNorm != 0.0f) || (controller->stickYNorm != 0.0f))
        {
          if ((*((u32 *) (p + 4))) == 0)
          {
            func_87E0F740(p, 1);
          }
        }
        else
        {
          func_87E0F740(p, 0);
        }
        if ((controller->buttonsHeld & 0x20) && (controller->buttonsHeld & 0x10))
        {
          func_87E0F288(&D_87E1EBB8->slots[player], 0x10000000);
        }
        else
          if (D_87E1EBB8->slots[player].flags & ((0, 0x10000000)))
        {
          D_87E1EBB8->slots[player].flags &= 0xEFFFFFFF;
          Audio_PlayDefaultSound(0xCF01);
 goto dummy_label_651682; dummy_label_651682: ; /* FAKE: empty statement keeps the two state-3 exits apart; diff score 65 without it */
        }
        if (controller->buttonsHeld == 0xB0)
        {
          func_87E0F740(p, 3);
          func_87E0F288(&D_87E1EBB8->slots[player], 0x20000000);
        }
        state = *((u32 *) (p + 4));
      }
      switch (*((u32 *) (p + 4)))
      {
        case 0:
          sp58 = 0;
          break;

        case 1:
          sp58 = D_87E1A74C[((*((u32 *) p)) & 0xF) >> 1];
          if ((((*((u32 *) p)) & 0xF) >> 1) == 5)
        {
          if ((Math_NextLcg() % 101) < 20)
          {
            func_87E0F740(p, 2);
          }
        }
          break;

        case 2:
          sp58 = D_87E1A76C[((*((u32 *) p)) % 12) >> 1];
          if ((((*((u32 *) p)) % 12) >> 1) == 5)
        {
          func_87E0F740(p, 1);
        }
          break;

        case 3:
          sp58 = D_87E1A784[((*((u32 *) p)) % 10) >> 1];
          if ((((*((u32 *) p)) % 10) >> 1) == 4)
        {
          func_87E0F740(p, 4);
        }
          break;

        case 4:
          sp58 = D_87E1A798[((*((u32 *) p)) % 18) >> 1];
          if ((((*((u32 *) p)) % 18) >> 1) == 8)
        {
          func_87E0F740(p, 0);
        }
          break;

      }

      UiTree_GetDrawOrigin(coords);
      gSPDisplayList(D_800D0510++, D_80094E38);
      temp_v0 = ResourceManager_GetTexture(((UiImageNode *)arg1)->archive, sp58);
      Texture_LoadBlock((u8 *) temp_v0);
      GfxRect_DrawTextured((s16) (((UiNode *)arg1)->x + coords[0]), (s16) (((UiNode *)arg1)->y + coords[1]), ((s16 *) temp_v0)[0], ((s16 *) temp_v0)[1], 0, 0, 0x400, 0x400, 0);
      {
        gSPDisplayList(D_800D0510++, D_80094F50); // PORT: was a 32-bit copy of the display-list pointer
      }
    }
      break;

  }

}

void func_87E0FBB4(s32 arg0, u8 *arg1, u32 arg2, u32 arg3) {
    if (arg0 != 0 && (*(u32 *)(arg1 + 0x14) & 1)) {
        *(u32 *)(arg1 + 8) = (++*(u32 *)(arg1 + 4) % (arg3 * arg2)) / arg3;
        if (arg2 == *(u32 *)(arg1 + 8) + 1) {
            *(u32 *)(arg1 + 0x14) &= ~1;
        }
    } else {
        *(u32 *)(arg1 + 8) = 0;
        *(u32 *)(arg1 + 0x14) &= ~1;
        if (Math_NextLcg() % 61 == 0) {
            *(u32 *)(arg1 + 4) = 0;
            *(u32 *)(arg1 + 0x14) |= 1;
        }
    }

}

void func_87E0FC90(s32 arg0, u8 *arg1, MinigameSelectSequence *arg2, u32 arg3, u32 arg4) { // PORT: typed table
    struct Pair { u32 *data; u32 count; } *entry;
    u32 frame;
    if (arg0 != 0 && (*(u32 *)(arg1 + 0x14) & 2)) {
        entry = (struct Pair *)arg2 + *(u32 *)(arg1 + 0xC);
        frame = ++*(u32 *)arg1 % (arg4 * entry->count) / arg4;
        *(u32 *)(arg1 + 0x10) = entry->data[frame];
        if (entry->count == frame + 1) {
            *(u32 *)(arg1 + 0x14) &= ~2;
        }
    } else {
        *(s32 *)(arg1 + 0x10) = -1;
        if (Math_NextLcg() % 21 == 0) {
            *(u32 *)arg1 = 0;
            *(u32 *)(arg1 + 0x14) |= 2;
            *(u32 *)(arg1 + 0xC) = Math_NextLcg() % arg3;
        }
    }

}

// arg1: 0x00 frame counter, 0x0C state index, 0x10 current frame data,
// 0x14 flags (bit 1 set while a frame sequence is running).

void func_87E0FDB4(s32 arg0, u32 *arg1, MinigameSelectSequence *arg2, s32 arg3, u32 arg4) { // PORT: typed table
    if (arg0 != 0) {
        if (arg1[5] & 2) {
            // Eight-byte entries in arg2: frame data pointer and frame count.
            u32 index;
            MinigameSelectSequence *state;

            state = &arg2[arg1[3]];
            index = ++arg1[0] % (arg4 * state->count) / arg4;
            arg1[4] = state->frames[index];
            if (state->count == index + 1) {
                arg1[5] &= ~2;
            }
        } else {
            s32 value;
            s32 sel;

            arg1[4] = -1;
            // func_87E0F1C4 returns 0 when no sequence should start, otherwise
            // the selector that picks the state index.
            value = func_87E0F1C4();
            // Separate selector: retail tests the call result and dispatches on a copy of it.
            sel = value | 0;
            if (sel != 0) {
                arg1[0] = 0;
                arg1[5] |= 2;
                switch (sel) {
                case 0xA:
                case 0x20:
                case 0xA1A1:
                    arg1[3] = 0;
                    break;
                case 0x21:
                case 0x2E:
                case 0x3F:
                case 0xA1A3:
                case 0xA1A9:
                case 0xA1AA:
                    arg1[3] = 1;
                    break;
                default:
                    arg1[3] = sel % (arg3 - 2) + 2;
                    break;
                }
            }
        }
    } else {
        arg1[4] = -1;
        arg1[5] &= ~2;
    }
}

extern void UiTree_GetDrawOrigin(s16 *);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: GfxRect_DrawTextured is declared in 44E70.h
void func_87E0FFA0(void *arg0, s32 arg1) {
    void *temp_v0; // PORT: a pointer (was 32-bit)
    s16 coords[2];

    if (arg1 != -1) {
        UiTree_GetDrawOrigin(coords);
        gSPDisplayList(D_800D0510++, D_80094E38);
        temp_v0 = ResourceManager_GetTexture(((UiImageNode *)arg0)->archive, arg1);
        Texture_LoadBlock((u8 *)temp_v0);
        GfxRect_DrawTextured((s16)(((UiNode *)arg0)->x + coords[0]),
                      (s16)(((UiNode *)arg0)->y + coords[1]),
                      ((s16 *)temp_v0)[0],
                      ((s16 *)temp_v0)[1],
                      0, 0, 0x400, 0x400, 0);
        gSPDisplayList(D_800D0510++, D_80094F50);
    }

}

/* mkdraft:func_87E10094 begin */

void func_87E10094(s32 arg0, void *arg1) {
    s32 value = -1;
    switch (arg0) {
      case 0: ((UiNode *)arg1)->status &= ~2; break;
      case 1:
        switch ((u32)(uintptr_t)((UiNode *)arg1)->userData) { // PORT: was read at N64 offset 0x20
            case 0:
                value = D_87E1A800[D_87E1EBB8->unk_1E4.blinkFrame];
                break;
            case 1:
                value = D_87E1A81C[D_87E1EBB8->unk_1E4.blinkFrame];
                break;
            case 2:
                value = D_87E1EBB8->unk_1E4.sequenceFrame;
                break;
        }
        func_87E0FFA0(arg1, value);
        break;
    }

}
/* mkdraft:func_87E10094 end */

void func_87E10154(s32 arg0, void *arg1) {
    s32 value = -1;
    switch (arg0) {
      case 0: ((UiNode *)arg1)->status &= ~2; break;
      case 1:
        switch ((u32)(uintptr_t)((UiNode *)arg1)->userData) { // PORT: was read at N64 offset 0x20
            case 0:
                value = D_87E1A8A0[D_87E1EBB8->unk_1FC.blinkFrame];
                break;
            case 1:
                value = D_87E1A8BC[D_87E1EBB8->unk_1FC.blinkFrame];
                break;
            case 2:
                value = D_87E1EBB8->unk_1FC.sequenceFrame;
                break;
        }
        func_87E0FFA0(arg1, value);
        break;
    }

}

void func_87E10214(s32 arg0, void *arg1) {
    s32 value = -1;
    switch (arg0) {
      case 0: ((UiNode *)arg1)->status &= ~2; break;
      case 1:
        switch ((u32)(uintptr_t)((UiNode *)arg1)->userData) { // PORT: was read at N64 offset 0x20
            case 0:
                value = D_87E1A9A0[D_87E1EBB8->unk_214.blinkFrame];
                break;
            case 1:
                value = D_87E1A9BC[D_87E1EBB8->unk_214.blinkFrame];
                break;
            case 2:
                value = D_87E1EBB8->unk_214.sequenceFrame;
                break;
        }
        func_87E0FFA0(arg1, value);
        break;
    }

}

/* mkdraft:func_87E102D4 begin */

// FAKE: s32 preserves register allocation for the final display-list append.
// func_87E1087C registers this as a void callback with func_87F0AB08;
// callers consume no return value.

s32 func_87E102D4(s32 arg0, u8 *arg1) {
    s16 sp58[4];
    u16 *obj;
    s32 sp50;

    switch (arg0) {
    case 0:
        ((UiNode *)arg1)->status &= 0xFFFD;
        break;
    case 1:
        if (((1 << (s32)(intptr_t)((UiNode *)arg1)->userData) & D_87E1EBB8->session[0x2182]) != 0) {
            sp50 = (s32)(intptr_t)((UiNode *)arg1)->userData + ((((1 << (s32)(intptr_t)((UiNode *)arg1)->userData) & D_87E1EBB8->session[0x2182]) != 0) ? 6 : 2);
            UiTree_GetDrawOrigin(sp58);
            gSPDisplayList(D_800D0510++, D_80094E38);
            obj = (u16 *)ResourceManager_GetTexture(((UiImageNode *)arg1)->archive, sp50);
            Texture_LoadBlock((u8 *)obj);
            GfxRect_DrawTextured((s16) (((UiNode *)arg1)->x + sp58[0]), (s16) (((UiNode *)arg1)->y + sp58[1]),
                                 (s16) (((f32) (u32)obj[0] * 0.6f >= 0.0f) ? (s32) ((f32) (u32)obj[0] * 0.6f + 0.5f) : (s32) ((f32) (u32)obj[0] * 0.6f - 0.5f)),
                                 (s16) (((f32) (u32)obj[1] * 0.6f >= 0.0f) ? (s32) ((f32) (u32)obj[1] * 0.6f + 0.5f) : (s32) ((f32) (u32)obj[1] * 0.6f - 0.5f)),
                                 0, 0, 0x6AB, 0x6AB, 0);
            gSPDisplayList(D_800D0510++, D_80094F50);
        }
        break;
    }

}
/* mkdraft:func_87E102D4 end */

void func_87E10500(s32 arg0, u8 *arg1) { if ((arg0 != 0) && (arg0 == 1)) { ((UiImageNode *)arg1)->entry = D_87E1EBB8->cursor; } } // PORT: field (was N64 offset 0x26)

void func_87E10524(void *arg0, s32 (*arg1)(s32, void *), s32 arg2) {
    void *temp_s3;
    void *var_s0;

    temp_s3 = ((UiNode *)arg0)->children; // PORT: field (was N64 offset 0x18)
    var_s0 = temp_s3;
    if (temp_s3 != NULL) {
        do {
            if (arg1 != NULL) {
                arg1(arg2, var_s0);
            }
            func_87E10524(var_s0, arg1, arg2);
            var_s0 = ((UiNode *)var_s0)->prev; // PORT: field (was N64 offset 0x14)
        } while (var_s0 != temp_s3);
    }

}

s32 func_87E10598(s32 arg0, void *arg1) {
    u8 *p = arg1;
    s32 value;

    value = (arg0 != 0xFF) ? 0 : 0xFF;
    switch (p[0]) { // PORT: the alpha bytes by field (were N64 offsets)
        case 3:
            ((UiImageNode *)p)->primColor[3] = arg0;
            break;
        case 4:
            ((UiTextNode *)p)->color[3] = value;
            ((UiTextNode *)p)->color2[3] = value;
            break;
        case 2:
            ((UiPanelNode *)p)->fillColor[3] = value;
            ((UiPanelNode *)p)->fillColor2[3] = value;
            ((UiPanelNode *)p)->borderColor[3] = value;
            break;
    }

}

// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_87E105FC(void *arg0, u8 arg1) {
    func_87E10524(arg0, func_87E10598, arg1);
}

void func_87E10628(void) { ResourceManager_LoadTextureFile(0x164); ResourceManager_LoadTextureFile(0x165); ResourceManager_LoadTextureFile(0x171); ResourceManager_LoadTextureFile(0x170); ResourceManager_LoadTextureFile(0x1B5); ResourceManager_LoadTextureFile(0x1B8); }

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c

void func_87E10670(void) {
    MinigameModelSlot *entry;
    u8 *node;
    s32 i;

    for (i = 0; i < 4; i++) {
        entry = func_87F025B8(&D_87E1EBB8->pool, func_87E0F33C);
        if (entry != NULL) {
            node = (u8 *)&entry->model;
            ModelRenderer_ClearDisplayObject(node);
            Model_InitDisplayObject(node, 0, -1, D_87E1EBB8->modelData);
            entry->model.unk_024.x = i * 44.0f + 96.0f + -160.0f; // PORT: fields (were N64 offsets 0x48-0x5C)
            entry->model.unk_024.y = -38.0f;
            entry->model.unk_024.z = 0.0f;
            entry->model.unk_030.z = 0.0f;
            entry->model.unk_030.y = 0.0f;
            entry->model.unk_030.x = 0.0f;
        }
    }

}

/* PORT: func_87F02684 is declared in port_types.h */ // PORT: void * where the definition takes a pointer
void func_87E1078C(void) {
    func_87F02684(&D_87E1EBB8->pool);
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 D_87E1AA4C;
extern s32 main_pool_get_available(void);
extern void *MainPool_AllocState(s32 arg0, s32 arg1); // PORT: as defined in src/3A00.c
extern void MainPool_FinalizeAllocation(void *arg0); // PORT: as defined in src/3A00.c
extern void *process_geo_layout(S1_MemoryBlock *, void *);
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx *func_87F08DF8(void *, f32, f32, s32);
// PORT: func_87F0252C is declared in port_types.h
void func_87E107B4(MinigameSelectView *arg0) { // PORT: typed (was void *, read at N64 offsets)
    F2684State *sp20;
    void *sp28;

    sp28 = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->modelData = process_geo_layout((S1_MemoryBlock *)sp28, &D_87E1AA4C);
    MainPool_FinalizeAllocation((S1_MemoryBlock *)sp28);
    arg0->unk_910 = func_87F08DF8((void *)ResourceManager_GetTexture(0x170, 0), 0.0f, 25.0f, 0x0f000000);
    sp20 = &arg0->pool;
    func_87F0252C(&D_87E1EBA0, sp20, arg0->slots, 4);
    arg0->sticks[3].state = 0;
    arg0->sticks[3].frames = 0;
    arg0->sticks[2].state = 0;
    arg0->sticks[2].frames = 0;
    arg0->sticks[1].state = 0;
    arg0->sticks[1].frames = 0;
    arg0->sticks[0].frames = 0;
    arg0->sticks[0].state = 0;
    // each slot's model keeps the pool (N64 slot + 0x38)
    arg0->slots[1].model.unk_000.unk_14 = (intptr_t)sp20;
    arg0->slots[2].model.unk_000.unk_14 = (intptr_t)sp20;
    arg0->slots[3].model.unk_000.unk_14 = (intptr_t)sp20;
    arg0->slots[0].model.unk_000.unk_14 = (intptr_t)sp20;
}

void *func_87F0AB08(TreeNode_80050428 *, s32, void (*)(s32, u8 *), void *);

void func_87E1087C(MinigameSelectTree *arg0, s32 arg1) { // PORT: typed (was s32 *)
    if (arg1 == 168) {
        // FAKE: the existing func_87E102D4 reconstruction has an s32 return;
        // registration uses the helper's void callback interface.
        func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x44475031, (void (*)(s32, u8 *))func_87E102D4, (void *)0); // 'DGP1'
        func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x44475032, (void (*)(s32, u8 *))func_87E102D4, (void *)1); // 'DGP2'
        func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x44475033, (void (*)(s32, u8 *))func_87E102D4, (void *)2); // 'DGP3'
        func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x44475034, (void (*)(s32, u8 *))func_87E102D4, (void *)3); // 'DGP4'
        func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x44475F31, func_87E0F74C, (void *)0); // 'DG_1'
        func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x44475F32, func_87E0F74C, (void *)1); // 'DG_2'
        func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x44475F33, func_87E0F74C, (void *)2); // 'DG_3'
        // FAKE: the empty block keeps the callback in s0 and arg0 in s1.
        if (1) {
        }
        func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x44475F34, func_87E0F74C, (void *)3); // 'DG_4'
    }
}

extern void func_87F0A6C8(TreeNode_80050428 *arg0, s32 arg1, u32 *arg2, u32 *arg3);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32D260.c
extern void func_87F0AA80(TreeNode_80050428 *, s32, void *); // PORT: as defined in fragment64_32D260.c
void func_87E1097C(MinigameSelectTree *arg0, s32 arg1) { // PORT: typed (was s32 *)
    if (arg1 == 0xE3) {
        func_87F0A6C8((TreeNode_80050428 *)arg0->tree, 0x44425F43, &D_87E1A5D0, &D_87E1A5D4);
        func_87F0AA80((TreeNode_80050428 *)arg0->tree, 0x44425F4D, &D_87E1A5E4);
        func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x44425F50, func_87E10500, NULL);
    }

}

void func_87E109FC(MinigameSelectTree *arg0, s32 arg1) { // PORT: typed (was s32 *)
    switch (arg1) {
        case 149:
            func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x504C4D31, func_87E10094, (void *)0); // 'PLM1'
            func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x50524D31, func_87E10094, (void *)1); // 'PRM1'
            func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x504D4D31, func_87E10094, (void *)2); // 'PMM1'
            func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x424C4D31, func_87E10154, (void *)0); // 'BLM1'
            func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x42524D31, func_87E10154, (void *)1); // 'BRM1'
            func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x424D4D31, func_87E10154, (void *)2); // 'BMM1'
            break;
        case 150:
            func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x4B4C4D31, func_87E10214, (void *)0); // 'KLM1'
            func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x4B524D31, func_87E10214, (void *)1); // 'KRM1'
            func_87F0AB08((TreeNode_80050428 *)arg0->tree, 0x4B4D4D31, func_87E10214, (void *)2); // 'KMM1'
            break;
    }

}

/* mkdraft:func_87E10B30 begin */
extern void *UiScript_Load(s32);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: UiScript_Build is declared in 4EE50.h
extern s32 UiScript_LoadResources(u8 *, s32 *);
extern void func_87F0A6C8(TreeNode_80050428 *arg0, s32 arg1, u32 *arg2, u32 *arg3);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32D260.c

// FAKE: UiScript_LoadResources returns void; the s32 declaration leaves v0 reserved so uopt
// colors the D_87E1EBB8 load temp v1. Measured diff score without it: 60.

void func_87E10B30(void) {
    MinigameSelectTree *slot; // PORT: typed (was u8 *, 8-byte N64 entries)
    s32 *ids;
    s32 errors;
    void *resource;
    void *pool;
    s32 i;

    D_87E1EBB8->errors = 0;
    slot = D_87E1EBB8->unk_1C;
    ids = D_87E1A4DC;
    for (i = 0; i < 2; i++) {
        resource = UiScript_Load(*ids);
        if (resource != NULL) {
            pool = MainPool_AllocState(main_pool_get_available(), 0);
            slot->tree = UiScript_Build(pool, resource);
            MainPool_FinalizeAllocation((S1_MemoryBlock *)pool);
            UiScript_LoadResources((u8 *)resource, &errors);
            D_87E1EBB8->errors |= errors;
            slot->alpha = 0;
            func_87E105FC(slot->tree, slot->alpha);
            func_87E109FC(slot, *ids);
        }
        slot++;
        ids++;
    }
    slot = D_87E1EBB8->unk_2C;
    ids = D_87E1A4E4;
    for (i = 0; i < 0x32; i++) {
        resource = UiScript_Load(*ids);
        if (resource != NULL) {
            pool = MainPool_AllocState(main_pool_get_available(), 0);
            slot->tree = UiScript_Build(pool, resource);
            MainPool_FinalizeAllocation((S1_MemoryBlock *)pool);
            UiScript_LoadResources((u8 *)resource, &errors);
            D_87E1EBB8->errors |= errors;
            slot->alpha = 0;
            func_87E105FC(slot->tree, slot->alpha);
            func_87E1087C(slot, *ids);
        }
        slot++;
        ids++;
    }
    slot = D_87E1EBB8->unk_1BC;
    ids = D_87E1A5AC;
    for (i = 0; i < 4; i++) {
        resource = UiScript_Load(*ids);
        if (resource != NULL) {
            pool = MainPool_AllocState(main_pool_get_available(), 0);
            slot->tree = UiScript_Build(pool, resource);
            MainPool_FinalizeAllocation((S1_MemoryBlock *)pool);
            UiScript_LoadResources((u8 *)resource, &errors);
            D_87E1EBB8->errors |= errors;
            if (i < 3) {
                func_87F0A6C8((TreeNode_80050428 *)slot->tree, 0x444D5F43, &D_87E1A5C0, &D_87E1A5C4);
            } else {
                func_87F0A6C8((TreeNode_80050428 *)slot->tree, 0x44465F43, &D_87E1A5C8, &D_87E1A5CC);
            }
            slot->alpha = 0;
            func_87E105FC(slot->tree, slot->alpha);
        }
        slot++;
        ids++;
    }
    slot = D_87E1EBB8->unk_1DC;
    ids = D_87E1A5BC;
    for (i = 0; i != 1; i++) {
        resource = UiScript_Load(*ids);
        if (resource != NULL) {
            pool = MainPool_AllocState(main_pool_get_available(), 0);
            slot->tree = UiScript_Build(pool, resource);
            MainPool_FinalizeAllocation((S1_MemoryBlock *)pool);
            UiScript_LoadResources((u8 *)resource, &errors);
            D_87E1EBB8->errors |= errors;
            slot->alpha = 0;
            func_87E105FC(slot->tree, slot->alpha);
            func_87E1097C(slot, *ids);
        }
        slot++;
        ids++;
    }
}
/* mkdraft:func_87E10B30 end */

void func_87E10E64(s32 arg0) {
    if ((arg0 >= -1) && (arg0 < 2) && (arg0 != D_87E1EBB8->unk_08)) {
        D_87E1EBB8->unk_08 = arg0;
        func_87E0F170();
    }

}

void func_87E10EA8(s32 arg0) { if (arg0 >= -1 && arg0 < 50) { s32 sentinel = 5; s32 current = D_87E1EBB8->unk_0C; if (arg0 != current) { if (arg0 == sentinel) { if (sentinel == current) { sentinel = current; } else { func_87E10670(); } } else { func_87E1078C(); } D_87E1EBB8->unk_0C = arg0; func_87E0F170(); } } }

void func_87E10F2C(s32 arg0) {
    if ((arg0 >= -1) && (arg0 < 4)) {
        D_87E1EBB8->unk_10 = arg0;
    }

}

void func_87E10F50(s32 arg0) {
    if ((arg0 >= -1) && (arg0 <= 0)) {
        D_87E1EBB8->unk_14 = arg0;
    }

}

void func_87E10F74(struct FontItemGroup *arg0, s32 arg1) { // PORT: typed (was void *)
    u32 index = ((u32)D_87E1EBB8->frame % 26U) >> 1;
    arg0->asset = ResourceManager_GetTexture(0x164, D_87E1A5EC[index]);
}

void func_87E10FD0(struct FontItemGroup *arg0, s32 arg1) { // PORT: typed (was void *)
    u32 index = ((u32)D_87E1EBB8->frame % 50U) >> 1;
    arg0->asset = ResourceManager_GetTexture(0x164, D_87E1A620[index]);
}

void func_87E1102C(struct FontItemGroup *arg0, s32 arg1) { // PORT: typed (was void *)
    u32 index = ((u32)D_87E1EBB8->frame % 50U) >> 1;
    arg0->asset = ResourceManager_GetTexture(0x165, D_87E1A684[index]);
}

void func_87E11088(struct FontItemGroup *arg0, s32 arg1) { // PORT: typed (was void *)
    u32 index = ((u32)D_87E1EBB8->frame % 50U) >> 1;
    arg0->asset = ResourceManager_GetTexture(0x165, D_87E1A6E8[index]);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_87E110E4(struct FontItemGroup *arg0, s32 arg1) { // PORT: typed (was void *, written at N64 offset 4)
    s32 index = D_87E1EBB8->cursor;
    s32 result = ((D_87E1EBB8->session[0x2182] & (1 << index)) != 0) ? 4 : 0;
    arg0->asset = ResourceManager_GetTexture(0x1B5, result + index);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_87E11148(struct FontItemGroup *arg0, s32 arg1) { // PORT: typed (was void *)
    u8 digit;
    u16 value;
    switch (arg0->unk_0C) {
    case 0:
        digit = (D_87E1EBB8->unk_93A % 1000) / 100;
        if (digit == 0) digit = 10;
        break;
    case 1:
        digit = (D_87E1EBB8->unk_93A % 100) / 10;
        if (digit == 0 && D_87E1EBB8->unk_93A < 100) digit = 10;
        break;
    case 2:
        digit = D_87E1EBB8->unk_93A % 10;
        break;
    }

    arg0->asset = ResourceManager_GetTexture(0x1B8, D_87E1AA40[(u8)digit]);
}

void func_87E11248(MinigameSelectView *arg0) { // PORT: typed (was u8 *)
    Font_ClearItemGroups(arg0->fontGroups, 9);
    Font_SetItemGroups(arg0->fontGroups, 9);
    Font_SetItemGroupAsset(0, ResourceManager_GetTexture(356, D_87E1A5EC[0]), func_87E10F74, 0);
    Font_SetItemGroupAsset(1, ResourceManager_GetTexture(357, D_87E1A684[0]), func_87E1102C, 0);
    Font_SetItemGroupAsset(2, ResourceManager_GetTexture(357, D_87E1A6E8[0]), func_87E11088, 0);
    Font_SetItemGroupAsset(3, ResourceManager_GetTexture(356, D_87E1A620[0]), func_87E10FD0, 0);
    Font_SetItemGroupAsset(4, ResourceManager_GetTexture(369, 0), NULL, 0);
    Font_SetItemGroupAsset(5, ResourceManager_GetTexture(437, 0), func_87E110E4, 0);
    Font_SetItemGroupAsset(6, ResourceManager_GetTexture(440, 0), func_87E11148, 0);
    Font_SetItemGroupAsset(7, ResourceManager_GetTexture(440, 1), func_87E11148, 1);
    Font_SetItemGroupAsset(8, ResourceManager_GetTexture(440, 2), func_87E11148, 2);
}

void func_87E113C8(void) {
    void *sp1C; // PORT: pointers (were s32)
    void *temp_v0;

    GeoNode_CreateContainer(0, &D_87E1EBA0);
    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    sp1C = temp_v0;
    D_87E1EBB8->geoRoot = process_geo_layout((S1_MemoryBlock *)temp_v0, &D_87E1AA80);
    MainPool_FinalizeAllocation((S1_MemoryBlock *)sp1C);
}

extern void func_8004C4B0(s32);
void func_87E1142C(void) {
    func_8004C4B0(50);
}

void func_87E1144C(MinigameSelectView *arg0, u8 *arg1) { // PORT: pointers (was s32)
    D_87E1EBB8 = arg0;
    D_87E1EBB8->unk_08 = -1;
    D_87E1EBB8->unk_0C = -1;
    D_87E1EBB8->unk_10 = -1;
    D_87E1EBB8->unk_14 = -1;
    D_87E1EBB8->unk_18 = 0;
    D_87E1EBB8->session = arg1;
    D_87E1EBB8->unk_1E4.sequenceTimer = 0;
    D_87E1EBB8->unk_1E4.blinkTimer = 0;
    D_87E1EBB8->unk_1E4.blinkFrame = 0;
    D_87E1EBB8->unk_1E4.flags = 0;
    D_87E1EBB8->unk_1FC.sequenceTimer = 0;
    D_87E1EBB8->unk_1FC.blinkTimer = 0;
    D_87E1EBB8->unk_1FC.blinkFrame = 0;
    D_87E1EBB8->unk_1FC.flags = 0;
    D_87E1EBB8->unk_214.sequenceTimer = 0;
    D_87E1EBB8->unk_214.blinkTimer = 0;
    D_87E1EBB8->unk_214.blinkFrame = 0;
    D_87E1EBB8->unk_214.flags = 0;
    D_87E1EBB8->cursor = 0;
    D_87E1EBB8->unk_93A = 0;
    func_87E113C8();
    func_87E10628();
    func_87E10B30();
    func_87E1142C();
    func_87E0F170();
}

s32 func_87E11534(s32 count, s32 selected, MinigameSelectTree *entry, u8 inc, u8 dec) { // PORT: typed (was u8 *)
    s32 done = 0;
    s32 i = 0;
    s32 maximum = 0xFF;
    u8 saturation = 0xFF;
    if (count > 0) {
        do {
            if (i == selected) {
                s32 value = entry->alpha;
                if (value < maximum - inc) {
                    entry->alpha = (s32)value + inc;
                } else {
                    entry->alpha = saturation;
                    done = 1;
                }
            } else {
                s32 value = entry->alpha;
                if (dec < value) {
                    entry->alpha = value - dec;
                } else {
                    entry->alpha = 0;
                }
            }
            func_87E105FC(entry->tree, entry->alpha);
            i++;
            entry++;
        } while (i != count);
    }

    return done;
}

/* mkdraft:func_87E1162C begin */

void func_87E1162C(s32 *arg0, s32 *arg1, s32 *arg2) {
    s32 advance;
    MinigameSelectTree *node;
    s32 i;

    // Func_87E11534 fades the selected entry of the two 8-byte entries at
    // base+0x1C and returns 1 once it has reached 0xFF.
    advance = 1;
    if (func_87E11534(2, D_87E1EBB8->unk_08, D_87E1EBB8->unk_1C, 0x20, 0x20) != 0) {
        *arg0 = D_87E1EBB8->unk_0C;
        *arg1 = D_87E1EBB8->unk_10;
        *arg2 = D_87E1EBB8->unk_14;
    } else {
        *arg0 = -1;
        *arg1 = -1;
        *arg2 = -1;
    }

    switch (*arg0) {
        case 6:
            advance = 0;
            break;
        case 48:
            advance = 0;
            break;
        default:
            for (node = D_87E1EBB8->unk_1C, i = 0; i != 2; i++) {
                if ((node->alpha < 0xFF) && (node->alpha > 0)) {
                    advance = 0;
                }
                node++;
            }
            break;
    }

    // A zero first argument makes the frame helpers below reset their frame
    // instead of advancing it (//@{src/fragments/63/fragment63_312AE0.c}
    // func_87E0FBB4, func_87E0FC90, func_87E0FDB4).
    func_87E0FBB4(advance, (u8 *)&D_87E1EBB8->unk_1FC, 7, 3);
    i = 2; // FAKE: reuses the loop counter so the 2 is shared with the calls below; passing the literal 2 instead scores 710
    func_87E0FC90(advance, (u8 *)&D_87E1EBB8->unk_1FC, D_87E1A988, 3, 3);
    func_87E0FBB4(advance, (u8 *)&D_87E1EBB8->unk_1E4, 7, i);
    func_87E0FDB4((D_87E1EBB8->unk_08 == 0) && (advance != 0),
                  (u32 *)&D_87E1EBB8->unk_1E4, D_87E1A870, 6, i);
    func_87E0FBB4(advance, (u8 *)&D_87E1EBB8->unk_214, 7, i);
    func_87E0FDB4((D_87E1EBB8->unk_08 == 1) && (advance != 0),
                  (u32 *)&D_87E1EBB8->unk_214, D_87E1AA10, 6, i);
    if (advance != 0) {
        // 0x1EC indexes D_87E1A800 / D_87E1A81C in func_87E10094.
        switch (*arg0) {
            case 36:
            case 41:
                D_87E1EBB8->unk_1E4.blinkFrame = 2;
                break;
        }
    }

}
/* mkdraft:func_87E1162C end */

// PORT: Text_GetString is declared in port_types.h
void func_87E11850(s32 arg0) {
    MinigameSelectTree *entry; // PORT: typed (was u8 * through a volatile u32 *)
    s32 i;
    s32 marker;
    s32 flag;
    UiTextNode *value;

    func_87E11534(0x32, arg0, D_87E1EBB8->unk_2C, 0xFF, 0xFF);
    entry = D_87E1EBB8->unk_2C;
    marker = 0x50414B55;
    flag = 0xFF;
    for (i = 0; i != 0x32; i++) {
        if ((i == arg0) && (entry->alpha == flag)) {
            value = (UiTextNode *)UiTree_FindNode(entry->tree, marker);
            if (value != NULL) {
                func_87E0F188(Text_GetString(value->archive, value->entry)); // PORT: fields (were N64 offsets 0x30/0x32)
            }
        }
        entry++;
    }

}

void func_87E11924(s32 arg0) {
    s32 i;
    MinigameSelectTree *entry; // PORT: typed (was u8 *)

    func_87E11534(1, arg0, D_87E1EBB8->unk_1DC, 0xFF, 0xFF);
    entry = D_87E1EBB8->unk_1DC;
    for (i = 0; i != 1; i += 1, entry++) {
        if (i == 0) {
            if (((1 << D_87E1EBB8->cursor) & D_87E1EBB8->session[0x2182]) != 0) {
                entry->tree->status |= 1;
            } else {
                entry->tree->status &= ~1;
            }
        }
    }

}

// PORT: func_87F0277C is declared in port_types.h
void func_87E119DC(void) {
    s32 sp2C;
    s32 sp24;
    s32 sp28;
    D_87E1EBB8->frame++;
    func_87E1162C(&sp2C, &sp28, &sp24);
    func_87E11534(4, sp28, D_87E1EBB8->unk_1BC, 0xFF, 0xFF);
    func_87E11850(sp2C);
    func_87E11924(sp24);
    func_87F0277C(&D_87E1EBB8->pool);
}

void func_87E11A5C(s32 arg0, MinigameSelectTree *arg1) { // PORT: typed (was u8 *)
    s32 i = 0;
    while (i < arg0) {
        if (arg1->alpha > 0) {
            UiTree_Draw(arg1->tree);
        }
        i++;
        arg1++;
    }

}

extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
void func_87E11AB8(void) {
    func_87E11A5C(2, D_87E1EBB8->unk_1C);
    func_87E11A5C(4, D_87E1EBB8->unk_1BC);
    func_87E11A5C(0x32, D_87E1EBB8->unk_2C);
    func_87E11A5C(1, D_87E1EBB8->unk_1DC);
    Geo_RenderRootNode(D_87E1EBB8->geoRoot);
}

// PORT: func_8004C54C is declared in port_types.h
void func_87E11B30(s32 arg0) {
    u8 *var_a1;
    u8 *temp_v0;
    D_87E1EBB8->cursor = arg0;
    temp_v0 = D_87E1EBB8->session;
    if (*(u8 *)(temp_v0 + 0x2182) & (1 << arg0)) {
        var_a1 = temp_v0 + (arg0 * 0x6C0) + 0x6AA;
    } else {
        var_a1 = D_87E1A4B0;
    }

    func_8004C54C(0x15, var_a1);
}

// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
void func_87E11BA4(s32 arg0) {
    s32 sp1C;
    s32 sp18;
    switch (arg0) {
    case 0:
        sp1C = 0x39;
        sp18 = 0;
        break;
    case 1:
        sp1C = 0x38;
        sp18 = 1;
        break;
    case 2:
        sp1C = 0x37;
        sp18 = 2;
        break;
    }

    func_8004C54C(0x53, Text_GetString(0x32, sp1C));
    D_87E1EBB8->unk_93A = Save_GetQuizBestScore(sp18);
}

extern s32 func_8004C594(s32, s32);
// PORT: func_8004C54C is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
void func_87E11C38(s32 arg0) {
    u8 *entry;
    if ((arg0 < 5) || (arg0 >= 10)) {
        arg0 = 7;
    }

    func_8004C594(1, arg0);
    entry = D_87E1A4B4;
    entry += (arg0 - 5) * 8;
    func_8004C594(2, entry[0]);
    // PORT: D_87E1A4B4 lifts as bytes (big-endian): read the word at +4 as the N64 does
    func_8004C54C(0x54, Text_GetString(0x32, (s32)(((u32)entry[4] << 24) | (entry[5] << 16) | (entry[6] << 8) | entry[7])));
}

// The effect's update: counts its frames and runs its own update (record 0x94).
void func_87E11CC0(void) {
    MinigameEffectRecord *record = (MinigameEffectRecord *)((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_14;
    void (*update)(void) = record->update;

    record->frame++;
    if (update != NULL) {
        update();
    }
}

void func_87E11D00(s32 arg0, s32 arg1) {
    S1_unk_D_86002F58_004_000 *context;
    MinigameEffectRecord *record;
    s32 index;

    if (arg0 != 5) {
        return;
    }
    context = D_8009491C;
    record = (MinigameEffectRecord *)context->unk_000.unk_14; // PORT: typed
    gDPPipeSync(D_800D0510++);
    gDPSetCombine(D_800D0510++, 0xFCFFD3FF, 0xFFFCFE38);
    gDPSetEnvColor(D_800D0510++, 0, 0, 0, context->materialAlpha);
    index = (u32)record->frame % 7;
    gSPSegment(D_800D0510++, 0xF, Texture_GetData((u8 *)ResourceManager_GetTexture(352, D_87E1AB14[index])));
    gSPDisplayList(D_800D0510++, record->owner->displayList);
    GeoRender_ApplyMaterialState();
}

void func_87E11E18(MinigameEffectPool *arg0, s32 arg1) {
    func_87E11E48(&D_80126420, arg0, arg1);
}

// PORT: MainPool_AllocAligned is declared in main_pool.h
extern Gfx *func_87F08E3C(void *, s32);

// Sets up a pool of count effect models (D_87E1AAE0) sharing one quad list; each slot gets a record.
void func_87E11E48(void *arg0, MinigameEffectPool *arg1, s32 arg2) {
    MinigameModelSlot *items;
    MinigameEffectRecord *records;
    void *pool;
    s32 i;

    ResourceManager_LoadTextureFile(352);
    pool = MainPool_AllocState(main_pool_get_available(), 0);
    items = MainPool_AllocAligned((MainPoolState *)pool, arg2 * sizeof(MinigameModelSlot), 4);
    records = MainPool_AllocAligned((MainPoolState *)pool, arg2 * sizeof(MinigameEffectRecord), 4);
    arg1->geo = process_geo_layout((S1_MemoryBlock *)pool, D_87E1AAE0);
    MainPool_FinalizeAllocation((S1_MemoryBlock *)pool);
    arg1->displayList = func_87F08E3C((void *)ResourceManager_GetTexture(352, D_87E1AB14[0]), 0x0F000000);
    func_87F0252C(arg0, &arg1->pool, items, arg2);
    for (i = 0; i < arg2; i++) {
        items[i].model.unk_000.unk_14 = (intptr_t)&records[i];
        records[i].frame = 0;
        records[i].owner = arg1;
        records[i].update = NULL;
        records[i].player = 0;
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// Takes an effect from the pool: its model, its update and its player.
MinigameModelSlot *func_87E12070(MinigameEffectPool *arg0, void (*update)(void), s32 player) {
    MinigameModelSlot *slot;
    MinigameEffectRecord *record;

    slot = func_87F025B8(&arg0->pool, func_87E11CC0);
    if (slot != NULL) {
        ModelRenderer_ClearDisplayObject(&slot->model);
        Model_InitDisplayObject(&slot->model, 0, -1, arg0->geo);
        slot->model.unk_000.unk_02 |= 8; // (N64 slot 0x26)
        record = (MinigameEffectRecord *)slot->model.unk_000.unk_14;
        record->update = update;
        record->player = player;
    }
    return slot;
}

// PORT: func_87F0277C is declared in port_types.h
void func_87E120F8(MinigameEffectPool *arg0) { // PORT: arg0 passes through in $a0 (the decomp dropped it)
    func_87F0277C(&arg0->pool);
}
