#include "global.h"
#include "fragment44.h"
#include "4AC10.h"
#include "4F800.h"
#include "517E0.h"
#include "63CF0.h"
#include "641E0.h"
#include "35D40.h"
#include "4CC20.h"
#include "43700.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: func_8004C54C is declared in port_types.h
s32 func_8004C594(s32, s32);
// PORT: Text_GetString is declared in port_types.h



// Preserve the two debug strings ahead of the format string and switch tables.
#pragma GLOBAL_ASM("asm/us/nonmatchings/fragments/earls_pokemon_academy/fragment44_1F85B0/D_8AF29130.s")

/* mkdraft:func_8AF0A340 begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h
s32 ResourceManager_LoadTextureFile(u16 arg0); // PORT: as defined in src/4CC20.c

// Fills the 18 pointer slots D_8AF2D510 to D_8AF2D558 (D_8AF2D558 is the slot just past
// the end, 0x48 bytes in total) with the archive 0x14C entries named by the index table
// D_8AF2698C, in table order. ResourceManager_LoadTextureFile marks archive 0x14C's entries as loaded;
// func_8AF0A3A8 then draws through D_8AF2D510[index]. Its only caller is func_8AF15F28
// (//@src/fragments/44/fragment44_2030B0.c).


void func_8AF0A340(void) {
    s32 *src;
    u8 **dst;
    u8 **end;
    u8 *p;

    ResourceManager_LoadTextureFile(0x14C);
    // One comma expression, not three statements: as separate statements IDO emits the
    // %lo addends in statement order (src, dst, end), while the retail preheader takes
    // them in reverse (end, dst, src).
    src = D_8AF2698C, dst = D_8AF2D510, end = D_8AF2D558;
    do {
        p = (u8 *)ResourceManager_GetTexture(0x14C, *src);
        src++;
        *(dst++) = p;
    } while (dst != end);
}
/* mkdraft:func_8AF0A340 end */

void func_8AF0A3A8(s32 x, s32 y, s16 index) {
    gSPDisplayList(D_800D0510++, D_80094E38);
    Texture_LoadBlock(D_8AF2D510[index]);
    gSPTextureRectangle(D_800D0510++, x << 2, y << 2, (x + 20) << 2, (y + 20) << 2, G_TX_RENDERTILE, 0, 0, 1 << 10,
                        1 << 10);
}

/* mkdraft:func_8AF0A4AC begin */
// PORT: func_8AC010D4 is declared in fragment43.h
// PORT: Texture_Draw is declared in port_types.h


void func_8AF0A4AC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    s32 var_t3;
    s32 var_t2;
    s32 var_t0;

    var_t0 = 0;
    if (arg4 < arg3) {
        var_t2 = arg2 - 8;
        var_t0 = 1;
    } else {
        // FAKE: the false arm repeats the quotient; the single-assignment form scores 116.
        var_t2 = (arg2 * arg3 / arg4 >= 8) ? arg2 * arg3 / arg4 - 8 : arg2 * arg3 / arg4;
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    // D_8AF2D568/D_8AF2D558/D_8AF2D578 are three parallel pointer tables indexed by arg5;
    // func_8AC010D4 uploads the 3x4 tile, Texture_Draw draws one end cap of the bar.
    func_8AC010D4(D_8AF2D568[arg5], 3, 4);
    var_t3 = arg0 + var_t2;
    gSPTextureRectangle(D_800D0510++, (arg0 + 8) << 2, arg1 << 2, var_t3 << 2, (arg1 + 0xE) << 2, G_TX_RENDERTILE, 0, 0,
                        0x400, 0x400);
    Texture_Draw(arg0, arg1, D_8AF2D558[arg5], 0, 0);
    Texture_Draw(var_t3, arg1, D_8AF2D578[arg5], 0, 0);
    if (var_t0 == 1) {
        func_8AF0A4AC(arg0, arg1 + 4, arg2, arg3 - arg4, arg4, arg5);
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
}
/* mkdraft:func_8AF0A4AC end */


// Selects the value, scale and texture row for a 150-pixel bar at the node's translated UI position.
s32 func_8AF0A6E4(s32 phase, UiNode *object) {
    u16 selector;
    u8 *data;
    struct {
        u16 row;
        u16 scale;
        u16 value;
    } parameters;
    s16 screen_x;
    s16 origin[2];
    s16 screen_y;
    UiNode *node;

    node = object;
    selector = (u16)(uintptr_t)node->userData; // the low half of the userData word
    data = (u8 *)D_8AF26944; // used as bytes while the stats page is up (the list is snapshotted)
    switch (selector) {
        case 0:
            parameters.value = data[46];
            parameters.scale = 128;
            parameters.row = 0;
            break;
        case 1:
            parameters.value = data[47];
            parameters.scale = 120;
            parameters.row = 1;
            break;
        case 2:
            parameters.value = data[48];
            parameters.scale = 120;
            parameters.row = 1;
            break;
        case 3:
            parameters.value = data[50];
            parameters.scale = 120;
            parameters.row = 2;
            break;
        case 4:
            parameters.value = data[51];
            parameters.scale = 120;
            parameters.row = 2;
            break;
        case 5:
            parameters.value = data[49];
            parameters.scale = 120;
            parameters.row = 0;
            break;
        default:
            return -1;
    }

    if (phase != 0) {
        if (phase == 1) {
            UiTree_GetDrawOrigin(origin);
            screen_x = node->x + origin[0];
            screen_y = node->y + origin[1];
            func_8AF0A4AC(screen_x, screen_y, 150, parameters.value, parameters.scale, parameters.row);
        }
    }

    return 0;
}

s32 func_8AF0A800(ModelPreviewState *arg0) {
    GfxImage *temp_v0;

    temp_v0 = (GfxImage *)arg0->image;
    Ui_DrawGradientQuad(0, 0, temp_v0->width, temp_v0->height, &D_8AF26450, &D_8AF26454);
    return 0;
}

s32 func_8AF0A850(s32 arg0, UiNode *arg1) {
    struct { s32 pad[2]; s16 angles[2]; } scratch;
    if ((arg0 != 0) && (arg0 == 1)) {
        UiTree_GetDrawOrigin(scratch.angles);
    }
    return 0;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h

void func_8AF0A888(void) {
    D_8AF2D428 = ResourceManager_GetTexture(0xAD, 0);
    D_8AF2D42C = ResourceManager_GetTexture(0xAD, 1);
    D_8AF2D430 = ResourceManager_GetTexture(0xAD, 2);
    D_8AF2D434 = ResourceManager_GetTexture(0xAD, 3);
    D_8AF2D438 = ResourceManager_GetTexture(0xAD, 4);
}


// Apply the entry mask and mode overrides to bit 1 of the UI node flags.
// The node flag halfword is at byte offset 2.
void func_8AF0A900(s16 arg0) {
    u16 *entry;
    s32 byte_offset;
    u16 flags;
    u16 shifted_flags;
    s32 i;
    entry = D_8AF2BA90[8];
    byte_offset = arg0 * 2;
    entry = (u16 *)((u8 *)entry + byte_offset - 2);
    flags = *entry;
#ifndef VERSION_JP
    if (Game_GetLanguageMode() != 0) {
        shifted_flags = (flags & 0x4000) >> 1;
        flags &= 0xDFFF;
        flags |= shifted_flags;
    }
#endif
    for (i = 0; i < 7; i++) {
        shifted_flags = flags << i;
        if ((shifted_flags & 0x8000) == 0) {
            D_8AF2D390[i]->status &= ~2;
        } else {
            D_8AF2D390[i]->status |= 2;
        }
#ifndef VERSION_JP
    }
    if (Game_GetLanguageMode() != 0) {
        D_8AF2D390[1]->status &= ~2; // PORT: was D_8AF2D394[1] (element 1's status halfword)
#endif
    }
    if (byte_offset == 502 && (Save_GetAcademyItemFlags() & 0x10)) {
        D_8AF2D390[6]->status |= 2; // PORT: was D_8AF2D3A8[1] (element 6's status halfword)
    }
    if (D_8AF26940 == 0) {
        for (i = 4; i < 7; i++) {
            D_8AF2D390[i]->status |= 2;
        }
    }
    shifted_flags = flags << 7;
    if ((shifted_flags & 0x8000) == 0) {
        D_8AF2D384->status &= ~2;
    } else {
        D_8AF2D384->status |= 2;
    }
    shifted_flags = flags << 8;
    if ((shifted_flags & 0x8000) == 0) {
        D_8AF2D388->status &= ~2;
    } else {
        D_8AF2D388->status |= 2;
    }
    shifted_flags = flags << 9;
    if ((shifted_flags & 0x8000) == 0) {
        D_8AF2D38C->status &= ~2;
    } else {
        D_8AF2D38C->status |= 2;
    }
}



/**
 * Fills D_8AF2D3D8[typeSlot] for all 17 attacking-type slots with the matchup
 * multiplier of that type against the selected species D_8AF2D302 (its low byte).
 * Pokemon_GetType1/Pokemon_GetType2 are the species -> type 1 / type 2 converters
 * (see src/641E0.c:100), and Type_GetEffectiveness is the matchup multiplier lookup
 * (see src/63CF0.c:105). The consumer func_8AF0B7BC below scans the filled
 * table and draws one icon per slot whose matchup equals its argument.
 */
void func_8AF0AAF8(void)
{
    s32 unused_slot_30; // FAKE: declared-only; reserves the 4-byte stack slot at 0x30(sp)
    s16 unused_slot_2e; // FAKE: declared-only; reserves the 2-byte stack slot at 0x2e(sp)
    u8 types[2];
    u32 i;
    s16 *matchups = &D_8AF2D3D8;

    // PORT: the species' low byte (the N64 read byte 1 of the big-endian s16)
    types[0] = Pokemon_GetType1((u8)D_8AF2D302);
    types[1] = Pokemon_GetType2((u8)D_8AF2D302);
    for (i = 0; i < 17; i++) {
        matchups[i] = Type_GetEffectiveness((u8) Trade_GetSelectedBox(i), types[0], types[1], 0);
    }
}
void func_8AF0AB84(u8 arg0) {
    u8 *texture;
    gSPDisplayList(D_800D0510++, D_8AF269D8);
    switch (arg0) {
    case 0:
        gDPSetPrimColor(D_800D0510++, 0, 0, 220, 0, 0, 255);
        texture = (u8 *)D_8AF2D428;
        break;
    case 2:
        gDPSetPrimColor(D_800D0510++, 0, 0, 220, 160, 0, 255);
        texture = (u8 *)D_8AF2D42C;
        break;
    case 5:
        gDPSetPrimColor(D_800D0510++, 0, 0, 220, 220, 0, 255);
        texture = (u8 *)D_8AF2D430;
        break;
    case 20:
        gDPSetPrimColor(D_800D0510++, 0, 0, 90, 210, 60, 255);
        texture = (u8 *)D_8AF2D434;
        break;
    case 40:
        gDPSetPrimColor(D_800D0510++, 0, 0, 55, 55, 180, 255);
        texture = (u8 *)D_8AF2D438;
        break;
    default:
        texture = NULL;
        break;
    }
    if (texture != NULL) {
        Texture_LoadBlock(texture);
    }
}
extern void func_8004C4B0(s32);
// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
/* PORT: func_8AC06E98 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC06400 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
extern SceneLoadContext *PokeIcon_AllocLoadContext(u32 flags); // PORT: as defined in src/41B60.c
extern SceneLoadContext *D_8AF2BA88; // PORT: holds a pointer
extern u16 *D_8AF2BA84;
// PORT: ModelPreview_Create is declared in 43700.h
// PORT: UiNode_SetCallback is declared in 4EE50.h
void func_8AF0ACDC(void) {
    s32 pad[2]; // FAKE
    u8 *data = (u8 *)D_8AF26944; // used as bytes while the stats page is up (the list is snapshotted)
    s32 pad1[7]; // FAKE
    UiNode *page;
    s32 id;
    s32 i;
    u8 sp8;
    UiNode *cwak;
    u8 *s1;
    u8 *sa;
    D_8AF2D508 = 0;
    func_8004C4B0(0xD);
    func_8004C4B0(1);
    func_8004C4B0(2);
    func_8004C4B0(3);
    ResourceManager_LoadTextureFile(0xAD);
    ResourceManager_LoadTextureFile(0xBE);
    ResourceManager_LoadTextureFile(0x14C);
    ResourceManager_LoadTextureFile(0xBC);
    ResourceManager_LoadTextureFile(0x38);
    func_8AF0A888();
    ResourceManager_LoadTextureFile(0xC7);
    for (i = 0; &D_8AF2D578[i] < &D_8AF2D578[3]; i++) {
        D_8AF2D558[i] = ResourceManager_GetTexture(0xC7, i * 3);
        D_8AF2D568[i] = ResourceManager_GetTexture(0xC7, i * 3 + 1);
        D_8AF2D578[i] = ResourceManager_GetTexture(0xC7, i * 3 + 2);
    }
    func_8AF0A340();
    func_8AF00504(0x3A);
    page = func_8AF003A8(0x3A);
    func_8AC06E98(page);
    func_8004C594(3, D_8AF2D302);
    D_8AF2D380 = (u8 *)func_8AC06D8C(page, 0x6E616D65);
    UI_TEXT(D_8AF2D380)->archive = 0;
    UI_TEXT(D_8AF2D380)->entry = D_8AF2D302 - 1;
    func_8004C54C(0x2C, Text_GetString(2, D_8AF2D302 - 1));
    func_8004C54C(0x2D, Text_GetString(3, D_8AF2D302 - 1));
    func_8004C54C(0x2E, Text_GetString(1, D_8AF2D302 - 1));
    D_8AF2D384 = (u8 *)func_8AC06D8C(page, 0x63757031);
    D_8AF2D388 = (u8 *)func_8AC06D8C(page, 0x63757032);
    D_8AF2D38C = (u8 *)func_8AC06D8C(page, 0x63757033);
    D_8AF2D390[0] = (void *)func_8AC06D8C(page, 0x63615F31);
    D_8AF2D390[1] = (void *)func_8AC06D8C(page, 0x63615F32);
    D_8AF2D390[2] = (void *)func_8AC06D8C(page, 0x63615F33);
    D_8AF2D390[3] = (void *)func_8AC06D8C(page, 0x63615F34);
    D_8AF2D390[4] = (void *)func_8AC06D8C(page, 0x63615F35);
    D_8AF2D390[5] = (void *)func_8AC06D8C(page, 0x63615F36);
    D_8AF2D390[6] = (void *)func_8AC06D8C(page, 0x63615F37);
    func_8AF0A900(D_8AF2D302);
    if (D_8AF26940 == 0) {
        for (i = 0; i < 3; i++) {
            UI_IMAGE(D_8AF2D390[4 + i])->archive = 0xBE;
            UI_IMAGE(D_8AF2D390[4 + i])->entry = 0;
        }
#ifndef VERSION_JP
    }
    cwak = (u8 *)func_8AC06D8C(page, 0x6377616B);
    if (func_8AF00020() == 0) {
        D_8AF2D390[6]->status &= 0xFFFE;
        cwak->status &= 0xFFFE;
#endif
    }
    D_8AF2D3AC = (void *)func_8AC06D8C(page, 0x6D746870);
    D_8AF2D3B0 = (void *)func_8AC06D8C(page, 0x6D746174);
    D_8AF2D3B4 = (void *)func_8AC06D8C(page, 0x6D74626B);
    D_8AF2D3B8 = (void *)func_8AC06D8C(page, 0x6D747361);
    D_8AF2D3BC = (void *)func_8AC06D8C(page, 0x6D747362);
    D_8AF2D3C0 = (void *)func_8AC06D8C(page, 0x6D747370);
    UiNode_SetCallback(D_8AF2D3AC, func_8AF0A6E4, 0);
    UiNode_SetCallback(D_8AF2D3B0, func_8AF0A6E4, 1);
    UiNode_SetCallback(D_8AF2D3B4, func_8AF0A6E4, 2);
    UiNode_SetCallback(D_8AF2D3B8, func_8AF0A6E4, 3);
    UiNode_SetCallback(D_8AF2D3BC, func_8AF0A6E4, 4);
    UiNode_SetCallback(D_8AF2D3C0, func_8AF0A6E4, 5);
    D_8AF2D3AC->status &= ~2;
    D_8AF2D3B0->status &= ~2;
    D_8AF2D3B4->status &= ~2;
    D_8AF2D3B8->status &= ~2;
    D_8AF2D3BC->status &= ~2;
    D_8AF2D3C0->status &= ~2;
    D_8AF2D3C4 = (void *)func_8AC06D8C(page, 0x74655F31);
    D_8AF2D3C8 = (void *)func_8AC06D8C(page, 0x74655F32);
    UiNode_SetCallback(D_8AF2D3C4, func_8AF013D8, 0);
    UiNode_SetCallback(D_8AF2D3C8, func_8AF013D8, 0);
    D_8AF2D3D0 = (void *)func_8AC06D8C(page, 0x626F6F6B);
    i = 0;
    do {
        D_8AF2D440[i] = (void *)func_8AC06D8C(page, D_8AF26950[i]);
        i++;
    } while (i < 15);
    D_8AF2D47C = (void *)func_8AC06D8C(page, 0x65727330);
    D_8AF2D480 = (void *)func_8AC06D8C(page, 0x65727331);
    D_8AF2D484 = (void *)func_8AC06D8C(page, 0x65727332);
    sp8 = (u8)(s32)(id = (u16)D_8AF2D302);
    D_8AF2C9E0 = 0;
    s1 = data;
    data = NULL; // FAKE
    *(u16 *)(s1 + 0x2C) = (u16)D_8AF2D302;
    s1 += 0x28;
    s1[6] = Pokemon_GetBaseStat(sp8, 0);
    s1[7] = Pokemon_GetBaseStat(sp8, 1);
    s1[8] = Pokemon_GetBaseStat(sp8, 2);
    s1[9] = Pokemon_GetBaseStat(sp8, 3);
    s1[10] = Pokemon_GetBaseStat(sp8, 4);
    s1[11] = Pokemon_GetBaseStat(sp8, 5);
    s1[12] = Pokemon_GetBaseStat(sp8, 6);
    s1[0xD] = func_8AF01530(Pokemon_GetType1(sp8));
    s1[0xE] = func_8AF01530(Pokemon_GetType2(sp8));
    D_8AF2D488 = func_8AC06D8C(page, 0x6162746E);
    func_8AC05E40(page, 0x6162746E, &D_8AF2D490);
    func_8AC06400(&D_8AF2D490, D_8AF2D488);
    if (s1[0xE] == s1[0xD]) {
        D_8AF2D420 = 1;
    } else {
        D_8AF2D420 = 2;
    }
    func_8AF0AAF8();
    D_8AF2D3CC = (void *)func_8AC06D8C(page, 0x706F6B65);
    D_8AF2BA88 = PokeIcon_AllocLoadContext(1);
    D_8AF2BA84 = ModelPreview_Create(D_8AF2BA88, 0x60, 0x70);
    UiNode_SetCallback(D_8AF2D3CC, func_8AF0A850, 0);
    ModelPreview_SetBackgroundCallback(D_8AF2BA84, func_8AF0A800);
    ModelPreview_SetSpecies(D_8AF2BA84, id);
    *D_8AF2BA84 |= 0x100;
    *D_8AF2BA84 &= ~2;
    *D_8AF2BA84 &= 0xFFFB;
    D_8AF2BAC8 = 1;
    D_8AF26948 = 0;
    if (D_8AF2D420 == 1) {
        func_8004C54C(0x2F, Text_GetString(0xC, D_8AF263C4[s1[0xD]]));
    } else {
        sa = Text_GetString(0xC, D_8AF263C4[s1[0xD]]);
        sprintf((char *)(D_8AF26944 + 1), // PORT: was + 0x52C bytes, the next list object; port_lint: ok n64_offset
                "%s/%s", sa, Text_GetString(0xC, D_8AF263C4[s1[0xE]]));
        func_8004C54C(0x2F, (u8 *)(D_8AF26944 + 1)); // port_lint: ok n64_offset (next list object as scratch, as above)
    }
}

// PORT: func_8AC006F4 is declared in fragment43.h
// PORT: func_8AC007FC is declared in fragment43.h
// PORT: func_8AC063AC is declared in fragment43.h
s32 func_8AF00130(s32);


s16 func_8AF0B544(void)
{
  s16 var_a2;
  u16 temp_v0;
  func_8AC007FC();
  var_a2 = 0xA;
  if (D_8AF2D508 >= 5)
  {
    D_8AF2D508 = 4;
    temp_v0 = *((u16 *) (((u8 *) D_8AF263C0) + 8));
    if (temp_v0 & 0x8000)
    {
      switch (D_8AF2D304)
      {
        case 0:
          func_8AF00130(0xC2);
          var_a2 = 0xC;
          D_8AF2694C = 0;
          break;

        case 1:
          func_8AF00130(0xC2);
          var_a2 = 0xB;
          D_8AF2694C = 0;
          break;

      }

    }
    else
      if (temp_v0 & 0x4000)
    {
      func_8AF00130(3);
      func_8AC006F4();
      var_a2 = D_8AF2D300;
      D_8AF2694C = 0;
    }
    else
      if (temp_v0 & 0x100)
    {
      if (D_8AF2D304 != 0)
      {
        var_a2 = 0xA;
        func_8AF00130(1);
        var_a2 = 0xA;
      }
      D_8AF2D304 = 0;
    }
    else
      if (temp_v0 & 0x200)
    {
      if (D_8AF2D304 != 1)
      {
        var_a2 = 0xA;
        func_8AF00130(1);
        var_a2 = 0xA;
      }
      D_8AF2D304 = 1;
    }
  }
  if (var_a2 != 0xA)
  {
    D_8AF2BAC8 = 0;
  }
  if (D_8AF2D304 == 1)
  {
    D_8AF2D3C4->status = (u16) ((D_8AF2D3C4->status) | 1);
    D_8AF2D3C8->status = (u16) ((D_8AF2D3C8->status) & 0xFFFE);
  }
  else
  {
    D_8AF2D3C4->status = (u16) ((D_8AF2D3C4->status) & 0xFFFE);
    D_8AF2D3C8->status = (u16) ((D_8AF2D3C8->status) | 1);
  }
  var_a2 = var_a2;
  func_8AC063AC(&D_8AF2D490, D_8AF2BDC6); // PORT: extra argument dropped
  D_8AF2D508 += 1;
  return var_a2;
}

void func_8AF0B724(s32 arg0, s32 arg1) {
    gSPTextureRectangle(D_800D0510++, arg0 << 2, arg1 << 2,
                        (arg0 + 20) << 2, (arg1 + 20) << 2,
                        G_TX_RENDERTILE, 0, 0, 1024, 1024);
}


// (func_8AF0AB84_word_arg in the decomp: a linker alias of func_8AF0AB84 declared with a word argument)
void func_8AF0B7BC(s16 arg0)
{
  int new_var;
  s16 *var_s1;
  s32 var_s0;
  func_8AF0AB84(arg0 & 0xFF);
  var_s1 = &D_8AF2D3D8;
  var_s0 = 0;
  do
  {
    if (arg0 == (*var_s1))
    {
      func_8AF0B724((var_s0 * 0x14) + 0xC8, 0x170 & 0xFFFF);
    }
    new_var = 2;
    new_var = 1;
    var_s0 += new_var;
    var_s1 += new_var;
  }
  while (var_s0 != 0x11);
}
extern u8 *D_8AF2BA8C;
// PORT: func_8AC043A8 is declared in fragment43.h
// PORT: func_8AC043E0 is declared in fragment43.h

// Draws the type matchup grid and applies pending node-state changes.
void func_8AF0B850(void) {
    s32 active;
    s32 node_index;
    s32 grid_x;

    active = 1;
    if (D_8AF26948 == 0) {
        D_8AF26948++;
    } else if (D_8AF26948 < 3) {
        D_8AF2D3D0->status &= ~0x2;
        for (node_index = 0; node_index < 15; node_index++) {
            D_8AF2D440[node_index]->status &= ~0x2;
        }
        D_8AF26948++;
    } else {
        active = 0;
    }
    if (active == 1) {
        s32 column;

        for (column = 0, grid_x = 200; column < 17; column++, grid_x += 20) {
            func_8AF0A3A8(grid_x, 338, column);
        }
        func_8AF0B7BC(0);
        func_8AF0B7BC(2);
        func_8AF0B7BC(5);
        func_8AF0B7BC(20);
        func_8AF0B7BC(40);
        func_8AC043A8(200, 338, 340);
        func_8AC043A8(200, 358, 340);
        func_8AC043A8(200, 398, 340);
        grid_x = 200;
        // Reuse the column counter as the right edge of the grid.
        column = 560;
        for (; grid_x != column; grid_x += 20) {
            func_8AC043E0(grid_x, 338, 60);
        }
    } else {
        D_8AF2D3AC->status &= ~0x1;
        D_8AF2D3B0->status &= ~0x1;
        D_8AF2D3B4->status &= ~0x1;
        D_8AF2D3B8->status &= ~0x1;
        D_8AF2D3BC->status &= ~0x1;
        D_8AF2D3C0->status &= ~0x1;
        D_8AF2D47C->status &= ~0x1;
        D_8AF2D480->status &= ~0x1;
        D_8AF2D484->status &= ~0x1;
    }
    if (D_8AF2BAC8 == 2) {
        func_8AF01C84(((s16 *)D_8AF2D3CC)[4], ((s16 *)D_8AF2D3CC)[5], D_8AF2BA8C);
        D_8AF2BAC8 = 1;
    }
}


void func_8AF0BB04(void) {
    if (D_8AF2694C != 0) {
        PokeIcon_UpdateListLoads(D_8AF2694C, 0);
    }
}
