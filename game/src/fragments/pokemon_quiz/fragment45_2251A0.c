#include "global.h"
#include "DiaulosPort.h" // PORT: Port_StickClaim (analog to digital)
#include "controller.h"
#include "fragment45.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 BgStage_AdvanceFrame(void);
s32 Texture_GetWidth(u16*);
s32 Texture_GetHeight(u16*);
s32 Texture_LoadBlock(u8*);



void func_8AB00020(void) {
    s32 i;
    ((s8 *)D_8AB11D0C)[4] = -1;
    ((s8 *)D_8AB11D0C)[5] = -1;
    i = 2;
    do {
        ((s8 *)D_8AB11D0C)[i + 4] = -1;
        ((s8 *)D_8AB11D0C)[i + 5] = -1;
        ((s8 *)D_8AB11D0C)[i + 6] = -1;
        ((s8 *)D_8AB11D0C)[i + 7] = -1;
        i += 4;
    } while (i != 10);
}

// PORT: D_8AB12668 is declared in a header
// PORT: D_8AB12678 is declared in a header
extern u8 D_8AB126A8[];
extern u8 D_8AB127A8[];
extern u8 D_8AB12BA8[];
// PORT: D_8AB11D00 is declared in a header
// PORT: D_8AB11D08 is declared in a header
// RGBA16 preview image address returned by ModelPreview_Render.
//@src/43700.c
// PORT: D_8AB12688 is declared in a header
extern u32 D_8AB1268C;
extern s16 D_8AB12690;
extern s16 D_8AB12692;
extern s16 D_8AB1269C;
// PORT: D_8AB13F28 is declared in a header
void func_8AB00084(void) {
    _bzero(D_8AB11D10, sizeof(D_8AB11D10)); // PORT: N64 0x958, 598 pointers
    _bzero(D_8AB12668, 4 * sizeof(UiNode *)); // PORT: N64 0x10, the four ans nodes
    _bzero(D_8AB12678, sizeof(D_8AB12678)); // PORT: N64 0x10
    _bzero(D_8AB126A8, 0x100);
    _bzero(D_8AB127A8, 0x400);
    _bzero(D_8AB12BA8, 0x100);
    _bzero(D_8AB12CB0, sizeof(D_8AB12CB0)); // PORT: N64 0x250, the four rows
    D_8AB11D00 = 0;
    D_8AB11D04 = 0;
    D_8AB11D08 = 0;
    D_8AB11D0C = 0;
    D_8AB12688 = 0;
    D_8AB1268C = 0;
    D_8AB12690 = 1;
    D_8AB12692 = 0;
    D_8AB12694 = 0;
    D_8AB12696 = 0;
    D_8AB12698 = 0;
    D_8AB1269A = 0;
    D_8AB1269C = 0;
    D_8AB1269E = 0;
    D_8AB126A0 = 0;
    D_8AB13F28 = &D_8AB13F00;
    D_8AB13F2C = 0;
}


s32 func_8AB0019C(void) {
    s32 var_v1;

    var_v1 = 0;
    if ((D_8AB1269E == 0) || (D_8AB1269E == 1) || (D_8AB1269E == 2) || (D_8AB1269E == 3)) {
        var_v1 = 1;
    }
    return var_v1;
}

s16 func_8AB001D8(s16);
s16 func_8AB001D8(s16 arg0) {
    s16 result = arg0;
    switch (arg0) {
#ifndef VERSION_JP
    case 0x1D8:
#endif
    case 0x1D9:
#ifdef VERSION_JP
    case 0x1DA:
        result = 0x1D2;
#else
        result = US_JP(0x1D1, 0x1D2);
#endif
        break;
    case US_JP(0x1D6, 0x1D7):
    case US_JP(0x1DA, 0x1DB):
        result = 0x1C8;
        break;
#ifdef VERSION_JP
    case 0x203:
        result = 0x1F1;
#else
    case 0x201:
        result = US_JP(0x1F0, 0x1F1);
        break;
    case 0x1FD:
        result = US_JP(0x1F7, 0x1F8);
#endif
        break;
    case 0x1FF:
        result = US_JP(0x1E0, 0x1F8);
        break;
#ifdef VERSION_JP
    case 0x201:
        result = 0x1E1;
        break;
    case 0x22A:
        result = 0x213;
#else
    case 0x228:
        result = US_JP(0x211, 0x213);
#endif
        break;
    }
    return result;
}

s16 func_8AB001D8(s16);
extern u16 D_8AB13F2E;
extern u8 D_8AB12F00[];
void func_8AB0026C(s16 arg0, s16 arg1) {
    void *sp1C;

    sp1C = ((s16) D_8AB13F2E * 4) + D_8AB12F00;
    if (func_8AB0019C() == 0) {
        (*(s16 *)((u8 *)(sp1C) + (0))) = func_8AB001D8(arg0);
        (*(s16 *)((u8 *)(sp1C) + (2))) = arg1;
        D_8AB13F2E = (s16) D_8AB13F2E + 1;
        if ((s16) D_8AB13F2E >= 0x400) {
            D_8AB13F2E = 0;
        }
    }
}

extern u8 D_8AB12F00[];
extern s16 func_8AB001D8(s16 arg0);
s32 func_8AB002F8(s16 arg0, s16 arg1)
{
  u8 *sp24;
  s16 temp_a0;
  s32 sp1C;
  s32 var_v1;
  sp1C = 0;
  sp24 = D_8AB12F00;
  arg1 = arg1;
  if (func_8AB0019C() != 0)
  {
    return 0;
  }
  temp_a0 = func_8AB001D8(arg0);
 var_v1 = 0; loop_3: var_v1 += 1; if ((temp_a0 == (*((s16 *) (sp24 + 0)))) && (arg1 == (*((s16 *) (sp24 + 2))))) {
    sp1C = 1;
  }
  else
  {
    sp24 += 4;
    if (var_v1 != 0x400)
    {
      goto loop_3;
    }
  }
  return sp1C;
}

extern s32 ResourceManager_LoadTextureFile(s32);
void func_8AB003A4(s32 archive) {
    ResourceManager_LoadTextureFile(archive);
}

extern s32 func_8004C4B0(s32);
void func_8AB003C4(s32 entry) {
    func_8004C4B0(entry);
}

extern u8 D_8AB14680[]; extern u8 D_8AB148B0[]; extern u8 D_8AB12F00[]; extern u16 D_8AB13F2E; extern void _bzero(void *, s32); void func_8AB003E4(void) { _bzero(D_8AB14680, US_JP(0x22C, 0x236)); _bzero(D_8AB148B0, US_JP(0x458, 0x46C)); _bzero(D_8AB12F00, 0x1000); D_8AB13F2E = 0; }

extern u8 D_8AB14D08[]; extern u8 D_8AB154D8[]; extern u8 D_8AB15CA8[]; extern void _bzero(void *, s32); void func_8AB00430(void) { _bzero(D_8AB14D08, 0x7D0); _bzero(D_8AB154D8, 0x7D0); _bzero(D_8AB15CA8, 0x7D0); }

extern Sprite43Tile D_8AB11130;
extern Sprite43Tile D_8AB110FC;
extern Sprite43Tile D_8AB11060;
extern Sprite43Tile D_8AB11094;
extern Sprite43Tile D_8AB16508;
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8AB00478(void) {
    Sprite43Tile *src;
    Sprite43Tile *dst;
    src = &D_8AB11130;
    dst = &D_8AB16508;
    *dst = *src;
    dst->image = ResourceManager_GetTexture(0x99, 1);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8AB004E0(void) {
    Sprite43Tile *src;
    Sprite43Tile *dst;
    src = &D_8AB110FC;
    dst = &D_8AB16508;
    *dst = *src;
    dst->image = ResourceManager_GetTexture(0x99, 0);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8AB00548(void) {
    Sprite43Tile *src;
    Sprite43Tile *dst;
    src = &D_8AB11060;
    dst = &D_8AB16508;
    *dst = *src;
    dst->image = ResourceManager_GetTexture(0x99, 2);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8AB005B0(void) {
    Sprite43Tile *src;
    Sprite43Tile *dst;
    src = &D_8AB11094;
    dst = &D_8AB16508;
    *dst = *src;
    dst->image = ResourceManager_GetTexture(0x99, 1);
}

// Pulsing colour at 0x8AB16520 (pinned in datamig_bss.ld). It is defined
// here so as1 shares one `lui $at` across the stores to r, g and b.
static Fragment45Color sColor;
// Every 30 frames the colour restarts from a new base (white, then pink,
// then yellow) and drifts by a per-channel step on the frames in between.
// The frame timer D_8AB1653C is volatile: retail reloads it after each store.
void func_8AB00618(void) {
    Fragment45Color *c = &sColor;

    switch (D_8AB1653C) {
    case 0:
        D_8AB1653E = 0xFF;
        D_8AB16540 = 0xFF;
        D_8AB1653F = 0xFF;
        D_8AB16541 = 0;
        D_8AB16542 = -10;
        D_8AB16543 = 0;
        c->r = D_8AB1653E;
        c->g = D_8AB1653F;
        c->b = D_8AB16540;
        break;
    case 10:
        D_8AB1653F = 0x9B;
        D_8AB1653E = 0xFF;
        D_8AB16540 = 0xFF;
        D_8AB16541 = 0;
        D_8AB16542 = 10;
        D_8AB16543 = -15;
        c->r = D_8AB1653E;
        c->g = D_8AB1653F;
        c->b = D_8AB16540;
        break;
    case 20:
        // One line on purpose: split over three lines, IDO schedules the 0x69 store later.
        D_8AB1653E = 0xFF; D_8AB1653F = 0xFF; D_8AB16540 = 0x69;
        D_8AB16541 = 0;
        D_8AB16542 = 0;
        D_8AB16543 = 15;
        c->r = D_8AB1653E;
        c->g = D_8AB1653F;
        c->b = D_8AB16540;
        break;
    default:
        c->r += D_8AB16541;
        c->g += D_8AB16542;
        c->b += D_8AB16543;
        break;
    }
    D_8AB1653C += 1;
    if (D_8AB1653C >= 30) {
        D_8AB1653C = 0;
    }
}

extern Sprite43Tile D_8AB110C8;
extern void func_8AB00618(void);
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8AB007E0(void) {
    Sprite43Tile *src;
    Sprite43Tile *dst;
    src = &D_8AB110C8;
    dst = &D_8AB16508;
    *dst = *src;
    dst->image = ResourceManager_GetTexture(0x99, 2);
    *(s16 *)&D_8AB1653C = 0; // plain store (lui at + sh), not the volatile view
    func_8AB00618();
}

extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u8 *Texture_GetData(u8 *);
extern void Gfx_LoadTextureBlock(u8 *, s32, s32, u32, u32, s32, s32, s32, s32, s32, s32, s32, s32);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s32, s32, s32, s32, s32);
void func_8AB00858(s32 arg0, s32 arg1) {
    s32 var_s0;
    s32 var_s5;
    void *temp_v0; // PORT: a pointer (was 32-bit)
    s32 var_s1;
    s32 var_s4;

    temp_v0 = ResourceManager_GetTexture(arg0, arg1);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    gDPSetEnvColor(D_800D0510++, 0, 0xFF, 0, 0xFF);
    var_s4 = 0;
    var_s5 = 0;
    do {
        Gfx_LoadTextureBlock(((*(u16 *)((u8 *)temp_v0 + 0)) << 5) * var_s4 +
                          Texture_GetData((u8 *)temp_v0),
                      *(u8 *)((u8 *)temp_v0 + 4), *(u8 *)((u8 *)temp_v0 + 5),
                      *(u16 *)((u8 *)temp_v0 + 0), 0x20, 1, 0, 0, 2, 7, 0, 0, 0);
        var_s1 = 0;
        var_s0 = var_s5;
loop_2:
        if (var_s0 < 0x1E0) {
            GfxRect_DrawTextured(0, var_s0, 0x280, 0x20, 0, 0, 0x400, 0x400, 0);
        }
        var_s1 += 0x80;
        var_s0 += 0x80;
        if (var_s1 != 0x200) {
            goto loop_2;
        }
        var_s4 += 1;
        var_s5 += 0x20;
    } while (var_s4 != 4);
}

void func_8AB009E0(s32 arg0, s32 arg1) {
    s32 var_s0;
    s32 var_s5;
    void *temp_v0; // PORT: a pointer (was 32-bit)
    s32 var_s1;
    s32 var_s4;
    s32 var_s2;

    temp_v0 = ResourceManager_GetTexture(arg0, arg1);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    gDPSetEnvColor(D_800D0510++, 0, 0xFF, 0, 0xFF);
    var_s4 = 0;
    var_s5 = 0;
    var_s2 = 0x200;
    do {
        Gfx_LoadTextureBlock(((*(u16 *)((u8 *)temp_v0 + 0)) << 5) * var_s4 +
                          Texture_GetData((u8 *)temp_v0),
                      *(u8 *)((u8 *)temp_v0 + 4), *(u8 *)((u8 *)temp_v0 + 5),
                      *(u16 *)((u8 *)temp_v0 + 0), 0x20, 1, 0, 0, 2, 7, 0, 0, 0);
        var_s1 = 0;
        var_s0 = var_s5;
loop_2:
        if ((var_s0 >= 0x137) && (var_s0 < 0x1AE)) {
            GfxRect_DrawTextured(0x40, var_s0, var_s2, 0x20, 0x800, 0, 0x400, 0x400, 0);
        }
        var_s1 += 0x80;
        var_s0 += 0x80;
        if (var_s1 != var_s2) {
            goto loop_2;
        }
        var_s4 += 1;
        var_s5 += 0x20;
    } while (var_s4 != 4);
}

extern void Audio_PlayCue(s32);
void func_8AB00B78(s32 arg0) {
    Audio_PlayCue(arg0);
}

void func_8AB00B98(UiNode *arg0, u32 arg1) {
    UiColor_Set(UI_TEXT(arg0)->color, arg1); // PORT: N64 u32 stores at +0x28 and +0x2C
    UiColor_Set(UI_TEXT(arg0)->color2, arg1);
}

extern void func_80024F20(s32, s32, s32);
void func_8AB00BA4(s32 event, s32 parameter, s32 variant) {
    func_80024F20(event, parameter, variant);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx * D_800D0510;
void func_8AB00BC4(s16 arg0, s16 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5) {
    gSPDisplayList(D_800D0510++, D_8AB11168);
    gDPSetEnvColor(D_800D0510++, arg3, arg4, arg5, 255);
    if (arg2 < 0) arg2 = 0;
    if (arg2 >= 1000) arg2 = 999;
    if (arg2 >= 100) arg0 += 20;
    else if (arg2 >= 10) arg0 += 10;
    arg0 -= 12;
    Texture_LoadBlock(ResourceManager_GetTexture(0x118, arg2 % 10));
    gSPTextureRectangle(D_800D0510++, arg0 << 2, arg1 << 2, (arg0 + 24) << 2, (arg1 + 32) << 2, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
    if (arg2 >= 100) {
        arg0 -= 20;
        Texture_LoadBlock(ResourceManager_GetTexture(0x118, (arg2 / 10) % 10));
        gSPTextureRectangle(D_800D0510++, arg0 << 2, arg1 << 2, (arg0 + 24) << 2, (arg1 + 32) << 2, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
        arg0 -= 20;
        Texture_LoadBlock(ResourceManager_GetTexture(0x118, (arg2 / 100) % 10));
        gSPTextureRectangle(D_800D0510++, arg0 << 2, arg1 << 2, (arg0 + 24) << 2, (arg1 + 32) << 2, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
    } else if (arg2 >= 10) {
        arg0 -= 20;
        Texture_LoadBlock(ResourceManager_GetTexture(0x118, (arg2 / 10) % 10));
        gSPTextureRectangle(D_800D0510++, arg0 << 2, arg1 << 2, (arg0 + 24) << 2, (arg1 + 32) << 2, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx * D_800D0510;
void func_8AB00FF8(s16 arg0, s16 arg1) {
    u8 color[8];
    UiColor_Set(color, 0xFF500080); // PORT: was a u32 store, which put the bytes in ABGR order on the host
    gSPDisplayList(D_800D0510++, D_8AB11168);
    gDPSetEnvColor(D_800D0510++, ((struct {u8 r,g,b,a;} *)color)->r, ((struct {u8 r,g,b,a;} *)color)->g, ((struct {u8 r,g,b,a;} *)color)->b, ((struct {u8 r,g,b,a;} *)color)->a);
    Texture_LoadBlock(ResourceManager_GetTexture(0x115, 0));
    gSPTextureRectangle(D_800D0510++, arg0 << 2, arg1 << 2, (arg0 + 0x30) << 2, (arg1 + 0x30) << 2, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx * D_800D0510;
void func_8AB01140(s16 arg0, s16 arg1) {
    u8 color[8];
    UiColor_Set(color, 0x1E82FF80); // PORT: was a u32 store, which put the bytes in ABGR order on the host
    gSPDisplayList(D_800D0510++, D_8AB11168);
    gDPSetEnvColor(D_800D0510++, ((struct {u8 r,g,b,a;} *)color)->r, ((struct {u8 r,g,b,a;} *)color)->g, ((struct {u8 r,g,b,a;} *)color)->b, ((struct {u8 r,g,b,a;} *)color)->a);
    Texture_LoadBlock(ResourceManager_GetTexture(0x115, 1));
    gSPTextureRectangle(D_800D0510++, arg0 << 2, arg1 << 2, (arg0 + 0x30) << 2, (arg1 + 0x30) << 2, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
}

extern s16 D_8AB12692;
void func_8AB01288(void) { D_8AB12692 = 0; D_8AB12694 = 0; D_8AB12698 = 0; }

extern s16 D_8AB14668;
void func_8AB012A4(void) {
    D_8AB12694 += 1;
    if (D_8AB12694 >= D_8AB12696) {
        D_8AB12694 = 0;
        D_8AB12698 += D_8AB12696;
        if (D_8AB12698 >= 0x3E9) {
            D_8AB12698 = 0x3E8;
        }
    }
#ifndef VERSION_JP
    D_8AB14668 = 0;
#endif
}

#ifdef VERSION_JP
void func_jp_8AB01308(void) {
    D_8AB12694 -= 1;
    if (D_8AB12694 < 0) {
        D_8AB12694 = D_8AB12696 - 1;
        D_8AB12698 -= D_8AB12696;
        if (D_8AB12698 < 0) {
            D_8AB12698 = 0;
        }
    }
}
#endif

extern u8 D_8AB148B0[];
void func_8AB0130C(s16 arg0) {
    if (D_8AB1269E != 0)
        *(s32 *)((u8 *)D_8AB148B0 + (arg0 * 4)) = 1;
}

s32 func_8AB01340(s16 arg0) {
    s32 result;

    result = 0;
    if (D_8AB1269E == 0) {
        return result;
    }
    result = *(s32 *)(D_8AB148B0 + (arg0 * 4));
    return result;
}

// PORT: func_8AC05E40 is declared in fragment43.h
// PORT: func_8AC06400 is declared in fragment43.h
void func_8AB01378(void *arg0, UiNode *arg1, s16 arg2) {
    QuizBounceIcon *temp_v0;
    F43_49A8State *temp_v1;
    temp_v0 = &D_8AB16548[arg2];
    temp_v0->node = arg1;
    temp_v0->mode = 0;
    temp_v1 = &temp_v0->sprite;
    temp_v0->baseX = arg1->x;
    temp_v0->baseY = arg1->y;
    temp_v0->unk_12 = 0;
    temp_v0->velocity = 0;
    temp_v0->unk_0E = temp_v0->baseX;
    temp_v0->curY = temp_v0->baseY;
    func_8AC05E40(arg0, arg1->id, temp_v1);
    func_8AC06400(temp_v1, arg1);
    temp_v0->sprite.reinit = 1;
}

void func_8AB01414(s16 arg0) {
    QuizBounceIcon *temp_v0;

    temp_v0 = &D_8AB16548[arg0];
    temp_v0->mode = 1;
    temp_v0->curY = temp_v0->baseY;
    temp_v0->velocity = -0xF;
}


void func_8AB01454(s16 arg0) {
    QuizBounceIcon *temp_v0;

    temp_v0 = &D_8AB16548[arg0];
    temp_v0->mode = 2;
    temp_v0->shakeTimer = 0x1E;
}

/* mkdraft:func_8AB0148C begin */
extern f32 D_80088E50[];


void func_8AB0148C(s16 arg0) {
    QuizBounceIcon *state;
    UiNode *obj;
    F43_49A8State *sprite;
    s16 step;
    s32 shift;

    state = &D_8AB16548[arg0];
    obj = state->node;
    switch (state->mode) {
    default:
        if (D_8AB1269C == 0) {
            shift = 0;
        } else if (D_8AB1269C < 4) {
            shift = (D_8AB1268C << 13) & 0xFFFF;
        } else {
            shift = (D_8AB1268C << 12) & 0xFFFF;
        }
        if (D_8AB12CB0[arg0].unk_0C != 0) {
            state->scale = 1.0f;
        } else {
            state->scale = (D_80088E50[shift >> 4] * D_8AB11654) + D_8AB11658;
        }
        break;
    case 1:
        shift = (D_8AB1268C << 13) & 0xFFFF;
        step = state->velocity;
        state->scale = (D_80088E50[shift >> 4] * D_8AB1165C) + 0.95f;
        state->curY = state->curY + step;
        state->velocity = step + 3;
        if (state->curY >= state->baseY) {
            state->curY = state->baseY;
            state->velocity = state->velocity / 2;
            if (state->velocity < 5) {
                state->mode = 0;
            } else {
                state->velocity = -state->velocity;
            }
        }
        obj->y = state->curY;
        break;
    case 2:
        state->scale = 0.8f;
        shift = (D_8AB1268C * 0x6000) & 0xFFFF;
        obj->x = (s16)(s32)((f32)state->baseX +
                                       ((f32)state->shakeTimer * D_80088E50[shift >> 4]) / 3.0f);
        state->shakeTimer = state->shakeTimer - 1;
        if (state->shakeTimer > 0) {
            goto update;
        }
        state->mode = 0;
        obj->x = state->baseX;
        break;
    }
update:
    sprite = &state->sprite;
    sprite->scaleX = (state->scale - sprite->scaleX) / 3.0f + sprite->scaleX;
}
/* mkdraft:func_8AB0148C end */

// PORT: Text_GetString is declared in port_types.h
extern void Audio_PlayGbCry(u32);
void func_8AB016E4(u8 arg0) {
    D_8AB1678A = arg0;
    Text_GetString(0, arg0);
    Audio_PlayGbCry(D_8AB1678A + 1);
    D_8AB16788 = 0;
}

extern u8 func_80026098(void);
extern void func_8AB016E4(u8);
extern s16 D_8AB14678;

void func_8AB01728(void) {
    if (D_8AB14678 == 3) {
        D_8AB16788 += 1;
        if ((D_8AB16788 >= 0x29) && (func_80026098() == 0)) {
            func_8AB016E4(D_8AB1678A);
        }
    }
}

extern void UiTree_GetDrawOrigin(s16 *);
void TextNumber_DrawCallback(s32 phase, UiNode *record) {
    UiTextNode *node;
    TextCallbackColorBytes color;
    s16 *value_pointer;
    s16 coordinates[2];
    s16 x;
    s16 y;
    s16 value;
    node = (UiTextNode *)record;
    value_pointer = node->node.userData;
    value = *value_pointer;
    if (value < 0) { value = 0; }
    switch (phase) {
    case 0:
        node->node.status &= 0xFFFD;
        break;
    case 1:
        UiTree_GetDrawOrigin(coordinates);
        x = node->node.x + coordinates[0];
        y = node->node.y + coordinates[1];
        color = *(TextCallbackColorBytes *)node->color;
        func_8AB00BC4(x, y, value, color.bytes[0], color.bytes[1], color.bytes[2]);
        break;
    }
}

extern void Font_ResetDrawState(void);
extern void Font_EnableTwoCycleTexturing(void);
extern void Font_DisableTwoCycleTexturing(void);
extern void Font_SetActive(s32, s32);
extern s32 Font_SetLetterSpacing(s32);
extern void Font_SetLineHeight(s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
extern void Font_SetPrimColor(s32, s32, s32, s32);
extern void Font_PrintfAligned(s32, s32, s32, const char *, ...);
extern void Font_EndDraw(void);
s32 TextLabel_DrawCallback(s32 phase, UiNode *record) {
    s16 x;
    s16 y;
    s16 coordinates[2];
    char *text;
    u16 alignment;
    TextCallbackColorBytes foreground;
    TextCallbackColorBytes shadow;
    UiTextNode *node;
    node = (UiTextNode *)record;
    text = node->node.userData;
    switch (phase) {
    case 0:
        node->node.status &= 0xFFFD;
        break;
    case 1:
        if ((record == D_8AB11D00) && (text == NULL)) { text = (char *)D_8AB11400; }
        UiTree_GetDrawOrigin(coordinates);
        x = node->node.x + coordinates[0];
        y = node->node.y + coordinates[1];
        foreground = *(TextCallbackColorBytes *)node->color;
        shadow = *(TextCallbackColorBytes *)node->color2;
        Font_ResetDrawState();
        Font_EnableTwoCycleTexturing();
        Font_SetActive(node->font, 0);
        Font_SetLetterSpacing(1);
        Font_SetLineHeight(32);
        Font_SetEnvColor(foreground.bytes[0], foreground.bytes[1], foreground.bytes[2], foreground.bytes[3]);
        Font_SetPrimColor(shadow.bytes[0], shadow.bytes[1], shadow.bytes[2], shadow.bytes[3]);
        switch (node->align & 0xF) {
        case 2: alignment = 0; break;
        case 1: alignment = 2; break;
        case 0: alignment = 1; break;
        default: alignment = 0; break;
        }
        Font_PrintfAligned(x, y, alignment, text);
        Font_DisableTwoCycleTexturing();
        Font_EndDraw();
        break;
    }
    return 0;
}

/* mkdraft:func_8AB019B8 begin */
extern f32 D_80087E50[];
extern Gfx D_80094F50[];


void func_8AB019B8(s16 arg0, s16 arg1, void *arg2) {
    s16 x;
    s16 width;
    s16 height;
    u8 *image;
    s32 flip;

    // arg0 * 4 narrowed to s16, plus 40.0f times one sine-table sample. D_8AB1268C is
    // declared unsigned in this file, so the (s32) cast keeps the table-index shift
    // arithmetic (retail sra).
    x = arg0 * 4;
    // FAKE: ((D_8AB1268C << 6) << 6) folds to << 0xC; the unfolded pair claims one extra
    // temp-walk slot, which puts the index chain's integer temps in retail order
    // (t6, t7, t8, t9, t0, t2, t1). Diff score 670 with a single << 0xC.
    x += 40.0f * D_80087E50[(((s32)(D_8AB1268C << 6) << 6) & 0xFFFF) >> 4];
    flip = (*(u8 *)((u8 *)arg2 + 1) & 1) != 0;
    gSPDisplayList(D_800D0510++, D_80094E38);
    image = (u8 *)ResourceManager_GetTexture(UI_IMAGE(arg2)->archive, UI_IMAGE(arg2)->entry);
    width = Texture_GetWidth((u16 *)image);
    height = Texture_GetHeight((u16 *)image);
    Texture_LoadBlock(image);
    if (flip) {
        gSPTextureRectangle(D_800D0510++, x, arg1 * 4, x + width * 4, (arg1 + height) * 4,
                            G_TX_RENDERTILE, *(s16 *)((u8 *)arg2 + 0xC) << 5, 0, -0x400, 0x400);
    } else {
        gSPTextureRectangle(D_800D0510++, x, arg1 * 4, x + width * 4, (arg1 + height) * 4,
                            G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
}
/* mkdraft:func_8AB019B8 end */

extern void UiTree_GetDrawOrigin(s16 *);
extern void func_8AB019B8(s16, s16, void *);

s32 func_8AB01C04(s32 mode, UiNode *record) {
    s16 values[2];
    s16 first;
    s16 second;
    UiNode *preserved;

    preserved = record;
    switch (mode) {
    case 0:
        (preserved)->status = (preserved)->status & 0xFFFD;
        break;
    case 1:
        UiTree_GetDrawOrigin(values);
        first = preserved->x + values[0];
        second = preserved->y + values[1];
        func_8AB019B8(first, second, preserved);
        break;
    }
    return 0;
}

extern Gfx *D_800D0510;
extern Gfx D_80094E00[];
extern Gfx D_80094F50[];
// PORT: main_pool_alloc is declared in main_pool.h
extern u8 *Icon_LoadForPokemon(u8 *, s32, u8 *);
extern void UiTree_GetDrawOrigin(s16 *);
extern void GfxRect_DrawTextured(s16, s16, s16, s16, s32, s32, s32, s32, s32);

s32 func_8AB01C88(s32 arg0, UiNode *arg1) {
    s16 xy[2];
    s16 coordinates[2];
    QuizAnswerPicture *node;
    u8 *texture;
    UiNode *object;

    node = arg1->userData;
    texture = node->texture;
    object = node->label;
    switch (arg0) {
    case 0:
        node->texture = main_pool_alloc(0xC80, 0);
        node->loaded = 0;
        break;
    case 1:
        if (UI_TEXT(object)->archive == 0) {
            if ((node->loaded == 0) ||
                (node->entry != UI_TEXT(object)->entry)) {
                node->entry = UI_TEXT(object)->entry;
                Icon_LoadForPokemon(texture, node->entry + 1, 0);
                node->loaded = 1;
            }
            // FAKE: the compound statement changes the instruction stream IDO emits for
            // these four display-list writes and the GfxRect_DrawTextured arguments.
            // Diff score 3408 with the statements unwrapped, 3208 in a bare block, 0 with
            // this wrapper.
            if (1) {
                UiTree_GetDrawOrigin(coordinates);
                xy[1] = arg1->x + coordinates[0];
                xy[0] = arg1->y + coordinates[1];
                gSPDisplayList(D_800D0510++, D_80094E00);
                gDPLoadTextureBlock(D_800D0510++, texture, G_IM_FMT_RGBA, G_IM_SIZ_16b, 40, 40, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            }
            GfxRect_DrawTextured(xy[1], xy[0], 0x35, 0x35, 0, 0, 0x300, 0x300, 0x200000);
            gSPDisplayList(D_800D0510++, D_80094F50);
        } else {
            node->loaded = 0;
        }
        break;
    }
    return 0;
}

// Empty body at 0x8AB01ECC; the eight-byte `jr ra`/`nop` pair the ROM holds
// between this function and TextPreview_InitializeModel (0x8AB01ED4).

// Bytes at the retail stub address between the two functions: an
// unreferenced empty function compiles to the retail jr ra/nop pair
// there and keeps the fragment layout.
void func_8AB01ECC_padding(void) {}

extern void *PokeIcon_AllocLoadContext(u32);
extern void *ModelPreview_Create(void *, s32, s32);
extern s32 ModelPreview_SetClearColor(u8 *, u16);
extern s32 ModelPreview_SetSpecies(void *, s32);
void TextPreview_InitializeModel(s16 species) {
    D_8AB16790 = PokeIcon_AllocLoadContext(1);
    D_8AB1678C = ModelPreview_Create(D_8AB16790, 80, 80);
    ModelPreview_SetClearColor((u8 *)D_8AB1678C, 0);
    ModelPreview_SetSpecies(D_8AB1678C, species);
    *(u16 *)D_8AB1678C |= 0x100;
    *(u16 *)D_8AB1678C &= ~2;
    *(u16 *)D_8AB1678C &= ~4;
    D_8AB126A0 = 0;
}

s32 ModelPreview_SetSpecies(void *, s32);
void func_8AB01F80(s16 arg0) {
    ModelPreview_SetSpecies(D_8AB1678C, arg0 + 1);
    D_8AB126A0 = 1;
}


void func_8AB01FBC(void) {
    D_8AB126A0 = 0;
}

void TextPreview_DrawRgba16Rect(s16 x, s16 y, s16 width, s16 height, void *image, s16 stride) {
    gDPLoadTextureBlock(D_800D0510++, image, G_IM_FMT_RGBA, G_IM_SIZ_16b, stride, height, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    gSPTextureRectangle(D_800D0510++, x << 2, y << 2, (x + width) << 2, (y + height) << 2, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
}

extern Gfx D_80094F50[];
void TextPreview_DrawImage80(s32 x, s32 y, u8 *image, s16 lod_fraction) {
    s32 row;
    gSPDisplayList(D_800D0510++, D_8AB111B0);
    gDPSetPrimColor(D_800D0510++, 0, lod_fraction, 0, 0, 0, 255);
    for (row = 0; row < 20; row += 1) {
        TextPreview_DrawRgba16Rect((s16)x, (s16)(y + row * 4), 80, 4, image, 80);
        image += 640;
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
}

void func_8AB0234C(void)
{
  int new_var;
  if (((D_8AB14678 == 4) || (D_8AB14678 == 2)) && (D_8AB126A0 == 2))
  {
    if (D_8AB14678) // FAKE: empty state check in the existing matching dispatcher.
    {
    }
    new_var = D_8AB14678;
    if (new_var != 2)
    {
      new_var = D_8AB14678;
      if (new_var == 4)
      {
        TextPreview_DrawImage80(D_8AB11D04->x, D_8AB11D04->y, D_8AB16794, 0);
      }
    }
    else
    {
      TextPreview_DrawImage80(D_8AB11D04->x, D_8AB11D04->y, D_8AB16794, 0xFF);
    }
    D_8AB126A0 = 1;
  }
}

u32 Math_NextLcg();

u16 func_8AB023EC(u32 arg0) {
    if (arg0 == 0) {
        return 0;
    }
    return ((u32) (Math_NextLcg() >> 0xC) % arg0) & 0xFFFF;
}

extern void *Text_FormatString(void *, s32, s32, s32);
void TextChoice_ShuffleAndRefresh(void) {
    s32 i;
    s16 first;
    s16 second;
    UiTextNode saved;
    D_8AB1269A = 0;
    for (i = 0; i < 100; i++) {
        first = func_8AB023EC(4);
        second = func_8AB023EC(4);
        while (first == second) {
            second = func_8AB023EC(4);
        }
        saved = *(((UiTextNode **)D_8AB12668)[first]);
        ((UiTextNode **)D_8AB12668)[first]->archive = ((UiTextNode **)D_8AB12668)[second]->archive;
        ((UiTextNode **)D_8AB12668)[first]->entry = ((UiTextNode **)D_8AB12668)[second]->entry;
        ((UiTextNode **)D_8AB12668)[second]->archive = saved.archive;
        ((UiTextNode **)D_8AB12668)[second]->entry = saved.entry;
        if (first == D_8AB1269A) {
            D_8AB1269A = second;
        } else if (second == D_8AB1269A) {
            D_8AB1269A = first;
        }
    }
    for (i = 0; i < 4; i++) {
        if (((UiTextNode **)D_8AB12668)[i] != NULL) {
            Text_FormatString(D_8AB127A8 + i * 256, 256,
                         ((UiTextNode **)D_8AB12668)[i]->archive,
                         ((UiTextNode **)D_8AB12668)[i]->entry);
        }
        if (D_8AB14268[i] != NULL) {
            D_8AB14268[i]->status &= ~1;
        }
        if (D_8AB14458[i] != NULL) {
            D_8AB14458[i]->status |= 1;
        }
        D_8AB12CB0[i].unk_04 = 0;
    }
    D_8AB1269C = 20;
}

void TextReference_BuildShuffledPairs(u16 count, u16 start) {
    s32 i;
    s16 first;
    s16 second;
    s32 saved;
    for (i = 0; i < count; i++) {
        ((u16 *)D_8AB14680)[i] = start + i;
    }
    count = count / 2;
    if (count >= 2) {
        for (i = 0; i < 500; i++) {
            first = func_8AB023EC(count);
            second = func_8AB023EC(count);
            while (first == second) {
                second = func_8AB023EC(count);
            }
            first *= 2;
            second *= 2;
            saved = ((u16 *)D_8AB14680)[first];
            ((u16 *)D_8AB14680)[first] = ((u16 *)D_8AB14680)[second];
            ((u16 *)D_8AB14680)[second] = saved;
            first++;
            second++;
            saved = ((u16 *)D_8AB14680)[first];
            ((u16 *)D_8AB14680)[first] = ((u16 *)D_8AB14680)[second];
            ((u16 *)D_8AB14680)[second] = saved;
        }
        for (i = 0; i < 10; i++) {
            if (func_8AB023EC(100) >= 50) {
                first = i * 2;
                second = i * 2 + 1;
                saved = ((u16 *)D_8AB14680)[first];
                ((u16 *)D_8AB14680)[first] = ((u16 *)D_8AB14680)[second];
                ((u16 *)D_8AB14680)[second] = saved;
            }
        }
        for (i = 0; i < 10; i++) {
            ((u16 *)D_8AB14680)[i] = ((u16 *)D_8AB14680)[i * 2];
            ((u32 *)D_8AB148B0)[i] = ((u32 *)D_8AB148B0)[i * 2];
            {
                s16 mode_offset;
                switch (D_8AB1269E) {
                case 1: mode_offset = ((u16 *)D_8AB14680)[i] - 330; break;
                case 2: mode_offset = ((u16 *)D_8AB14680)[i] - 370; break;
                case 3: mode_offset = ((u16 *)D_8AB14680)[i] - 392; break;
                default: mode_offset = -2; break;
                }
                mode_offset = mode_offset / 2 + 1;
                ((s8 *)D_8AB11D0C)[i + 4] = mode_offset;
            }
        }
    }
}

extern u8 D_8AB14680[];
void func_8AB029BC(u16 count, u16 start) {
    s32 i;
    for (i = 0; i < count; i++) {
        ((u16 *)D_8AB14680)[i] = start + i;
    }
}

void TextReference_BuildShuffledRange(u16 count, u16 start) {
    s32 i;
    s16 first;
    s16 second;
    s32 value;
    for (i = 0; i < count; i++) {
        ((u16 *)D_8AB14680)[i] = start + i;
    }
    if (count >= 2) {
        for (i = 0; i < 500; i++) {
            first = func_8AB023EC(count);
            second = func_8AB023EC(count);
            while (first == second) {
                second = func_8AB023EC(count);
            }
            value = ((u16 *)D_8AB14680)[first];
            ((u16 *)D_8AB14680)[first] = ((u16 *)D_8AB14680)[second];
            ((u16 *)D_8AB14680)[second] = value;
        }
    }
}


s32 func_8AB02BA8(void) {
    u8 state;
    s32 result;

    state = D_8AB11D0C[2];
    switch (state) {
    default:
        D_8AB12696 = US_JP(0x17, 0x18);
        result = 0x1C8;
        break;
    case 1:
        D_8AB12696 = US_JP(0x17, 0x18);
        result = 0x1C8;
        break;
    case 2:
        D_8AB12696 = US_JP(0x2F, 0x30);
        result = US_JP(0x1DF, 0x1E0);
        break;
    case 3:
        result = US_JP(0x20E, 0x210);
        D_8AB12696 = US_JP(0x48, 0x4B);
        break;
    }
    return result;
}


s32 func_8AB02C20(void) {
    u8 state;
    s32 result;

    state = D_8AB11D0C[2];
    switch (state) {
    default:
        D_8AB12696 = US_JP(0x17, 0x18);
        result = 0x1C8;
        break;
    case 1:
        D_8AB12696 = US_JP(0x17, 0x18);
        result = 0x1C8;
        break;
    case 2:
        D_8AB12696 = US_JP(0x2F, 0x30);
        result = US_JP(0x1DF, 0x1E0);
        break;
    case 3:
        D_8AB12696 = US_JP(0x48, 0x4B);
        result = US_JP(0x20E, 0x210);
        break;
    case 4:
        result = US_JP(0x20E, 0x210);
        D_8AB12696 = US_JP(0x48, 0x4B);
        break;
    }
    return result;
}

s32 func_8AB02CB4(void) {
    s32 result;
    s32 new_var;
    u8 state;
    s16 flag;

    flag = 1;
    state = D_8AB11D0C[3];
    switch (state) {
    case 0:
        result = 0x19E;
        break;
    case 1:
        result = 0x1B2;
        break;
    case 2:
        result = 0x1BD;
        break;
    default:
        result = 0;
        break;
    }
    result += ((s8 *)D_8AB11D0C)[0x15];
    D_8AB12696 = flag;
    result--;
    return result & 0xFFFF;
}

extern void TextReference_BuildShuffledPairs(u16, u16);
void TextReference_BuildModeSelection(void) {
    s32 mode;
    u16 start;
    func_8AB003E4();
    mode = D_8AB1269E;
    switch (mode) {
    case 4:
        start = func_8AB02BA8();
        break;
    case 5:
        start = func_8AB02BA8();
        break;
    case 8:
        start = func_8AB02C20();
        break;
    case 6:
        start = func_8AB02C20();
        break;
    case 11:
        start = func_8AB02CB4();
        break;
    case 1:
        D_8AB12696 = 40;
        start = 330;
        break;
    case 2:
        D_8AB12696 = 22;
        start = 370;
        break;
    case 3:
        D_8AB12696 = 22;
        start = 392;
        break;
    case 0:
        D_8AB12696 = US_JP(268, 273);
        start = 330;
        break;
    default:
        D_8AB12696 = 84;
        start = 330;
        break;
    }
    mode = D_8AB1269E;
    switch (mode) {
    case 1:
        TextReference_BuildShuffledPairs((u16)(D_8AB12696), start);
        break;
    case 2:
        TextReference_BuildShuffledPairs((u16)(D_8AB12696), start);
        break;
    case 3:
        TextReference_BuildShuffledPairs((u16)(D_8AB12696), start);
        break;
    case 0:
        func_8AB029BC((u16)(D_8AB12696), start);
        break;
    case 11:
        ((u16 *)D_8AB14680)[0] = start;
        break;
    default:
        func_8AB00020();
        TextReference_BuildShuffledRange((u16)(D_8AB12696), start);
        break;
    }
}

void *func_8AB02EF8(void) {
    s16 idx;
    void *result;

    if (func_8AB01340(D_8AB12694) != 0) {
        do {
            func_8AB012A4();
        } while (func_8AB01340(D_8AB12694) != 0);
    }
    D_8AB12692 += 1;
    if (D_8AB12692 >= 0x3E8) {
        D_8AB12692 = 0x3E7;
    }
    idx = ((s16 *)D_8AB14680)[D_8AB12694];
    result = D_8AB11D10[idx];
    return result;
}

u8 *TextReference_GetText(u8 *references, u16 entry_index) {
    u16 archive;
    u16 entry;
    u8 *text;

    archive = *(u16 *)(references + entry_index * 4);
    entry = *(u16 *)(references + entry_index * 4 + 2);
    text = Text_GetString(archive, entry);
    if (text == NULL) {
        text = D_8AB1143C;
    }
    return text;
}

/* mkdraft:func_8AB02FE0 begin */
extern void *Text_FormatString(void *, s32, s32, s32);

void func_8AB02FE0(u16 arg0, u8 *arg1, u16 arg2) {
    UI_TEXT(D_8AB12668[arg0])->archive = *(u16 *)(arg1 + (arg2 << 2));
    UI_TEXT(D_8AB12668[arg0])->entry = *(u16 *)(arg1 + (arg2 << 2) + 2);
    Text_FormatString(&D_8AB127A8[arg0 * 0x100], 0x100,
                  UI_TEXT(D_8AB12668[arg0])->archive,
                  UI_TEXT(D_8AB12668[arg0])->entry);
}
/* mkdraft:func_8AB02FE0 end */

extern s16 D_8AB1466A;
void func_8AB03064(u8 *arg0, u16 arg1, u16 arg2) {
    arg2 &= 0xFFFF;
    arg1 &= 0xFFFF;
#ifdef VERSION_JP
    D_8AB1466A = 0;
#endif
    do {
        if (*(u16 *)arg0 == 0xFFFF) break;
#ifdef VERSION_JP
        D_8AB1466A++;
#endif
        arg0 += 4;
    } while (1);
    *(u16 *)(arg0 + 0) = arg1;
    *(u16 *)(arg0 + 2) = arg2;
    arg0 += 4;
    *(u16 *)arg0 = 0xFFFF;
    arg0 += 2;
    *(u16 *)arg0 = 0xFFFF;
#ifndef VERSION_JP
    D_8AB1466A++;
#endif
}

void func_8AB030BC(u8 *arg0, u16 arg1, u16 arg2, u16 arg3) {
    s32 i;
    u8 *dst;
    dst = arg0 + (arg1 * 4);
    i = 0;
    do {
        if (*(u16 *)arg0 == 0xFFFF) {
            break;
        }
        arg0 += 4;
        i = (i + 1) & 0xFFFF;
    } while (1);
    if (arg1 < i) {
        *(u16 *)dst = arg2;
        dst += 2;
        *(u16 *)dst = arg3;
    }
}

s32 func_8AB03124(u16 *arg0)
{
    s32 count;
    u16 value;
    count = 0;
    do {
        if (*arg0 == 0xFFFF) {
            break;
        }
        if (*arg0 == 0xFFFE) {
            u16 *p = arg0;
            do {
                if (*p == 0xFFFF) {
                    break;
                }
                p[0] = p[2];
                p[1] = p[3];
                p += 2;
            } while (1);
            value = *arg0;
        } else {
            value = arg0[2];
            arg0 += 2;
            count = count;
            count = (count + 1) & 0xFFFF;
        }
    } while (1);
    return count;
}

void func_8AB0318C(void) {
}

/* mkdraft:func_8AB03194 begin */

// `D_8AB14198` holds the source pointer (loaded with lw). The standalone destination
// increment keeps the second store's source a bare temporary (`lhu $t6, 2($s1)`), while
// `second` reloads the halfword just written at the same textual address (`-2($dest)`);
// as1 forwards that reload, so the argument becomes `andi $a1, $t6, 0xFFFF`.


s32 func_8AB03194(void) {
    u16 *source;
    u16 *destination;
#ifdef VERSION_JP
    u16 count;
#else
    s16 count;
#endif
    u16 first;
    u16 second;
    u16 terminator;
    source = D_8AB14198;
    destination = (u16 *)D_8AB14D08;
    count = 0;
    terminator = 0xFFFF;
loop:
    if (*source != terminator) {
        *destination++ = first = *source++;
        destination++;
        destination[-1] = *source++;
        second = destination[-1];
        Text_GetString(first & 0xFFFF, second);
        count++;
        goto loop;
    }
    *destination++ = 0xFFFF;
    *destination++ = 0xFFFF;
#ifdef VERSION_JP
    return count;
#else
    return count & 0xFFFF;
#endif
}
/* mkdraft:func_8AB03194 end */

extern u16 func_8AB023EC(u32 arg0);
extern s16 D_8AB1466A;
#ifndef VERSION_JP
void func_8AB0322C(void) {
    s32 i;
    s16 x;
    s16 y;
    s16 t;
    s16 *table;
    table = D_8AB13F30;
    for (i = 0; i < D_8AB1466A * 5; i++) {
        y = (s16)func_8AB023EC(D_8AB1466A);
        x = (s16)func_8AB023EC(D_8AB1466A);
        t = table[y];
        table[y] = table[x];
        table[x] = t;
    }
}
#endif

extern s16 D_8AB14668;
extern s16 D_8AB1466A;
extern s32 func_8AB002F8(s16, s16);
#ifndef VERSION_JP
void func_8AB032F0(s16 arg0)
{
  s16 *var_s0;
  s32 var_s1;
  int new_var;
  var_s1 = 0;
 do { if (0, D_8AB1466A > 0) { var_s0 = &D_8AB13F30[0]; loop_2: D_8AB14668 = *var_s0; new_var = 0; if (func_8AB002F8(arg0, D_8AB14668)) { var_s1 += 1; var_s0 += 1; if (var_s1 < D_8AB1466A) { goto loop_2; } } } } while (0);
}
#endif

extern s16 D_8AB1466A, D_8AB1466E, D_8AB1466C, D_8AB14678, D_8AB14668;
extern u16 D_8AB1464A, D_8AB1464C, D_8AB1464E, D_8AB14650, D_8AB14652;
extern u16 D_8AB14654, D_8AB14656, D_8AB14658;
extern u8 D_8AB14D08[];
extern u8 D_8AB154D8[];
extern u8 D_8AB15CA8[];
extern u16 func_8AB023EC(u32);
extern u8 *TextReference_GetText(u8 *, u16);
extern u8 D_8AB126A8[];
extern void func_8AB00430(void);
extern void func_8AB0130C(s16);
// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
extern void *Text_FormatString(void *, s32, s32, s32);
extern s32 HAL_Strcmp(const s8 *, const s8 *);
static F45Row sRows[4] = { 0 };
static u8 sRowsTail[US_JP(0x14670 - 0x12F00, 0x14318 - 0x12BB8)] = { 0 };
void func_8AB03394(void) {
    u16 *s0;
    u16 v;
    u16 *q;
    u16 *p;
    u16 *r;
    s32 i;
    s32 j;
    s32 dup;
#ifdef VERSION_JP
    s16 sel;
#else
    s32 sel;
#endif
    s32 pad2; // FAKE
    u8 *txt;
    s32 k;
    void *name;
    u16 w;
    u16 arg;
#ifdef VERSION_JP
    s16 x;
    s16 y;
    s16 tmp;
    s32 pad0[5]; // FAKE
#else
    s32 pad0[7]; // FAKE
#endif
    s16 seen[3];
    s32 pad1[4]; // FAKE

    func_8AB00430();
    s0 = func_8AB02EF8();
    if (s0 == NULL) {
        s0 = func_8AB02EF8();
    }
    D_8AB1466A = 0;
    D_8AB1466E = 0;
    D_8AB1466C = 0;
#ifdef VERSION_JP
    D_8AB14668 = -1;
#endif
    *(s32 *)D_8AB14218 = 0;
    D_8AB14678 = 0;
    while (1) {
        do {} while (0); // FAKE: block boundary; only the JP registers need it (diff score 9 without it).
        v = *s0++;
        if (v == 0xFFFFU) {
            break;
        }
        if (!(v & 0x8000)) {
            continue;
        }
        switch ((u16)(v & 0x7FFF)) {
        case 0:
            UI_TEXT(D_8AB11D00)->archive = s0[0];
            s0 += 2;
            UI_TEXT(D_8AB11D00)->entry = s0[-1];
            Text_FormatString(D_8AB126A8, 0x100, UI_TEXT(D_8AB11D00)->archive, UI_TEXT(D_8AB11D00)->entry);
            break;
        case 1:
            D_8AB14648 = s0[0];
            s0 += 2;
            v = s0[-1];
            if (v != 0xFFFF) {
                D_8AB14198 = D_8AB11D10[v];
                D_8AB1466A = func_8AB03194();
            }
            D_8AB14678 = 1;
            break;
        case 16:
            v = *s0++;
            if (v != 0xFFFF) {
                D_8AB14198 = D_8AB11D10[v];
                D_8AB1466A = func_8AB03194();
            }
            D_8AB14678 = 4;
            break;
        case 14:
            v = *s0++;
            if (v != 0xFFFF) {
                D_8AB14198 = D_8AB11D10[v];
                D_8AB1466A = func_8AB03194();
            }
            D_8AB14678 = 2;
            break;
        case 15:
            v = *s0++;
            if (v != 0xFFFF) {
                D_8AB14198 = D_8AB11D10[v];
                D_8AB1466A = func_8AB03194();
            }
            D_8AB14678 = 3;
            break;
        case 2:
            s0++;
            break;
        case 3:
            p = D_8AB11D10[((D_8AB1464A = *s0++) & 0xFFFF) & 0xFFFF];
            D_8AB1466E = 0;
            D_8AB14198 = p;
            q = (u16 *)D_8AB154D8;
            while (1) {
                if ((u16)(pad2 = p[0]) == 0xFFFF) {
                    *q = 0xFFFF; *++q = 0xFFFF;
                    break;
                }
                *q++ = *p++;
                *q++ = *p++;
                D_8AB1466E++;
            }
            break;
        case 4:
            p = D_8AB11D10[D_8AB1464C = *s0++];
            D_8AB1466C = 0;
            D_8AB14198 = p;
            q = (u16 *)D_8AB15CA8;
            while (1) {
                if ((u16)(pad2 = p[0]) == 0xFFFF) {
                    *q = 0xFFFF;
                    *++q = 0xFFFF;
                    break;
                }
                *q++ = *p++;
                *q++ = *p++;
                D_8AB1466C++;
            }
            break;
        case 5:
            D_8AB1464E = s0[0];
            D_8AB14650 = s0[1];
            s0 += 2;
            func_8AB03064(D_8AB14D08, D_8AB1464E, D_8AB14650);
            break;
        case 6:
            D_8AB1464E = s0[0];
            D_8AB14650 = s0[1];
            s0 += 2;
            func_8AB03064(D_8AB154D8, D_8AB1464E, D_8AB14650);
            break;
        case 7:
            D_8AB1464E = s0[0];
            D_8AB14650 = s0[1];
            s0 += 2;
            func_8AB03064(D_8AB15CA8, D_8AB1464E, D_8AB14650);
            break;
        case 8:
            D_8AB14652 = *s0;
            // FAKE: `(x << 1) << 1` folds to << 2, but the unfolded pair takes one
            // extra ugen temp, so the reload gets a fresh register (lui t7, lhu t8)
            // like retail.
            r = (u16 *)(D_8AB14D08 + ((D_8AB14652 << 1) << 1));
            s0++;
            r[0] = 0xFFFE;
            r[1] = 0xFFFE;
            continue;
        case 9:
            D_8AB14652 = *s0++;
            // FAKE: same folded shift pair; it adds the temp retail burns between
            // the lhu and the andi (cases 9 and 10).
            *(u16 *)(D_8AB154D8 + ((D_8AB14652 << 1) << 1)) = 0xFFFE;
            *(u16 *)(D_8AB154D8 + ((D_8AB14652 << 1) << 1) + 2) = 0xFFFE;
            continue;
        case 10:
            D_8AB14652 = *s0++;
            *(u16 *)(D_8AB15CA8 + ((D_8AB14652 << 1) << 1)) = 0xFFFE;
            *(u16 *)(D_8AB15CA8 + ((D_8AB14652 << 1) << 1) + 2) = 0xFFFE;
            continue;
        case 11:
            D_8AB14654 = s0[0];
            s0 += 3;
            D_8AB14656 = s0[-2];
            D_8AB14658 = s0[-1];
            func_8AB030BC(D_8AB14D08, D_8AB14654, D_8AB14656, D_8AB14658);
            break;
        case 12:
            D_8AB14654 = s0[0];
            s0 += 3;
            D_8AB14656 = s0[-2];
            D_8AB14658 = s0[-1];
            func_8AB030BC(D_8AB154D8, D_8AB14654, D_8AB14656, D_8AB14658);
            break;
        case 13:
            D_8AB14654 = s0[0];
            s0 += 3;
            D_8AB14656 = s0[-2];
            D_8AB14658 = s0[-1];
            func_8AB030BC(D_8AB15CA8, D_8AB14654, D_8AB14656, D_8AB14658);
            break;
        case 17:
            *(s32 *)D_8AB14218 = 1;
            s0++;
            break;
        }
    }
    if (D_8AB1466A > 0) {
        sel = ((s16 *)D_8AB14680)[D_8AB12694];
        D_8AB1466A = func_8AB03124((u16 *)D_8AB14D08);
        for (k = 0; k < D_8AB1466A; k++) {
            D_8AB13F30[k] = k;
        }
#ifdef VERSION_JP
        for (k = 0; k < D_8AB1466A * 5; k++) {
            y = func_8AB023EC(D_8AB1466A);
            x = func_8AB023EC(D_8AB1466A);
            tmp = D_8AB13F30[y];
            D_8AB13F30[y] = D_8AB13F30[x];
            D_8AB13F30[x] = tmp;
        }
        for (k = 0; k < D_8AB1466A; k++) {
            D_8AB14668 = D_8AB13F30[k];
            if (func_8AB002F8(sel, D_8AB14668) == 0) {
                break;
            }
        }
#else
        func_8AB0322C();
        func_8AB032F0(sel);
#endif
        p = (u16 *)(D_8AB14D08 + D_8AB14668 * 4);
#ifndef VERSION_JP
        sel = 1;
#endif
        v = *p;
        arg = *++p;
        name = Text_GetString(v, arg);
        switch (D_8AB14678) {
        case 1:
            func_8004C54C(D_8AB14648, name);
            break;
        case 4:
            func_8AB01F80(arg);
            break;
        case 2:
            func_8AB01F80(arg);
            break;
        case 3:
            func_8AB016E4(arg);
            break;
        }
    } else {
#ifdef VERSION_JP
        D_8AB14668 = -1;
#else
        sel = -1;
#endif
    }
    if (D_8AB14678 == 0) {
        func_8AB0130C(D_8AB12694);
    }
#ifndef VERSION_JP
    if (sel == -1 && D_8AB1466A == 0) {
        D_8AB14668 = 0;
    }
#endif
    if (D_8AB1466E > 0) {
        D_8AB1466E = func_8AB03124((u16 *)D_8AB154D8);
#ifdef VERSION_JP
        if (D_8AB14668 == -1) {
            D_8AB14668 = 0;
        }
#endif
        func_8AB02FE0(0, D_8AB154D8, D_8AB14668);
        D_8AB1419C = Text_GetString(UI_TEXT(D_8AB12668[0])->archive, UI_TEXT(D_8AB12668[0])->entry);
        func_8AB0026C(((s16 *)D_8AB14680)[D_8AB12694], D_8AB14668);
    }
    if (D_8AB1466C > 0) {
        D_8AB1466C = func_8AB03124((u16 *)D_8AB15CA8);
        for (i = 0; i < 3; i++) {
            seen[i] = -1;
        }
        for (i = 0; i < 3; i++) {
            dup = 0;
            while (1) {
                w = func_8AB023EC(D_8AB1466C);
                for (j = 0; j < i; j++) {
                    if (w == seen[j]) {
                        dup = 1;
                    }
                }
                txt = TextReference_GetText(D_8AB15CA8, w);
                if (HAL_Strcmp((s8 *)txt, (s8 *)D_8AB1419C) == 0) {
                    dup = 1;
                }
                for (j = 0; j < i; j++) {
                    if (HAL_Strcmp((s8 *)txt, (s8 *)D_8AB141A0[j]) == 0) {
                        dup = 1;
                    }
                }
                if (dup == 0) {
                    break;
                }
                dup = 0;
            }
            seen[i] = w;
            D_8AB141A0[i] = txt;
            func_8AB02FE0(i + 1, D_8AB15CA8, w);
        }
    }
    for (i = 0; i < 4; i++) {
        sRows[i].a = 0;
        sRows[i].b = 0;
    }
}


extern void func_8AB01288(void); extern void TextReference_BuildModeSelection(void); void func_8AB03CE8(void) { func_8AB01288(); TextReference_BuildModeSelection(); }

void TextRow_SetOrangeState(s16 row_index) {
    QuizPlayerRow *row;
    UiNode *panel;
    F43_49A8State *highlight;
    UiNode *secondary;
    panel = D_8AB14268[D_8AB1269A];
    highlight = &D_8AB14278[D_8AB1269A];
    func_8AB00BA4(1, row_index, D_8AB12690);
    row = D_8AB12CB0;
    row += row_index;
    if (row->unk_04 == 0) {
        row->unk_02++;
    }
    panel->status |= 1;
    UiColor_Set(&highlight->colR, 0xFF500080); // PORT: N64 u32 store at +0x6C
    highlight->node.entry = 0;
    secondary = row->node;
    if (secondary != NULL) {
        secondary->status |= 1;
        UiColor_Set(&row->sprite.colR, 0xFF500080);
        row->sprite.node.entry = 0;
    }
    row->unk_04 = 1;
}

/* mkdraft:func_8AB03DFC begin */
extern s16 D_8AB12690;
extern void func_8AB00BA4(s32, s32, s32);


void func_8AB03DFC(s16 arg0, s16 arg1)
{
    QuizPlayerRow *row;
    UiNode *panel;
    F43_49A8State *highlight;
    UiNode *secondary;
    panel = D_8AB14268[arg1];
    func_8AB00BA4(2, arg0, D_8AB12690);
    row = D_8AB12CB0;
    if (1) // FAKE: block boundary only; it keeps the panel store ahead of the highlight math. Diff score 2000 without it.
    {
        row += arg0;
        highlight = &D_8AB14278[arg1];
    }
    panel->status |= 1;
    UiColor_Set(&highlight->colR, 0x1E82FF80);
    highlight->node.entry = 1;
    secondary = row->node;
    if (secondary != NULL) {
        secondary->status |= 1;
        UiColor_Set(&row->sprite.colR, 0x1E82FF80);
        row->sprite.node.entry = 1;
    }
    row->unk_04 = 2;
}
/* mkdraft:func_8AB03DFC end */

extern f32 D_80088E50[];
void TextHighlight_AnimateScales(void) {
    s32 i;
    F43_49A8State *highlight;
    f32 amplitude;
    amplitude = 0.1f;
    for (i = 0; i < 4; i++) {
        highlight = &D_8AB14278[i];
        if (highlight != NULL) {
            highlight->scaleX = 1.0f + D_80088E50[D_8AB14660[i] >> 4] * amplitude;
            highlight->scaleY = 1.0f + D_80088E50[D_8AB14660[i] >> 4] * amplitude;
            D_8AB14660[i] += 2048;
        }
    }
    amplitude = 0.2f;
    for (i = 0; i < 4; i++) {
        highlight = &D_8AB12CB0[i].sprite;
        if (highlight != NULL) {
            highlight->scaleX = 1.0f + D_80088E50[D_8AB14660[i] >> 4] * amplitude;
            highlight->scaleY = 1.0f + D_80088E50[D_8AB14660[i] >> 4] * amplitude;
        }
    }
}

/* Per-panel pulse phases at 0x8AB14670. Initialized so the static lands in
 * this TU's .data, pinned by datamig_bss.ld. */
static u16 sPanelPhase[4] = { 0 };

/* Pulses the four panels' scale and offset. p3 walks the panels and ends on
 * panel 3, which retail keeps as the base for panels 1-3. */
void func_8AB04038(void) {
    s32 i;
    F43_49A8State *p0;
    F43_49A8State *p3;

    p0 = D_8AB14468;
    for (i = 0, p3 = D_8AB14468; i < 4; i++, p3++) {
        sPanelPhase[i] += 0x1000;
    }
    p3--;
    p0->scaleY = D_80088E50[sPanelPhase[0] >> 4] * 0.1f + 0.9f;
    p0->y = p0->y2 - (p0->height * 0.1f) * D_80088E50[sPanelPhase[0] >> 4];
    p3[-2].scaleX = D_80088E50[sPanelPhase[1] >> 4] * 0.1f + 0.9f;
    p3[-2].x = p3[-2].x2 + (p3[-2].width * 0.1f) * D_80088E50[sPanelPhase[1] >> 4];
    p3[-1].scaleY = D_80088E50[sPanelPhase[2] >> 4] * 0.1f + 0.9f;
    p3[-1].y = p3[-1].y2 + (p3[-1].height * 0.1f) * D_80088E50[sPanelPhase[2] >> 4];
    p3->scaleX = D_80088E50[sPanelPhase[3] >> 4] * 0.1f + 0.9f;
    p3->x = p3->x2 - (p3->width * 0.1f) * D_80088E50[sPanelPhase[3] >> 4];
}

extern void PokeIcon_InitResourceArchives(void);
// PORT: func_8AC07A8C is declared in fragment43.h
extern void Math_SeedLcg(u32);
extern u8 D_8AB12F00[];
// PORT: func_8AC00DE8 is declared in fragment43.h
// PORT: func_8AC06D8C is declared in fragment43.h
// PORT: func_8AC06400 is declared in fragment43.h
extern u8 D_8AB127A8[];
extern u8 D_8AB12BA8[];
// PORT: func_8AC03AFC is declared in fragment43.h

extern s32 func_8AB06630(void);
extern s32 func_8AB1005C(void);
extern s32 func_8AB08C4C(void);
extern s32 func_8AB0B52C(void);
extern s32 func_8AB0E1FC(void);
extern s16 D_8AB1418C, D_8AB1418E, D_8AB12690, D_8AB14668;
extern void func_8AB03CE8(void);
// PORT: D_8AB1266C is declared in a header
// PORT: D_8AB12670 is declared in a header
// PORT: D_8AB12674 is declared in a header
/* PORT: UiNode_SetCallback is declared in 4EE50.h */ // PORT: void * where the definition takes a pointer
unsigned int Port_XcheckOsGetCount(int fn, const char* name, unsigned int count);
void func_8AB04210(void) {
    UiNode *s2;
    s32 i;
    u32 tag;

    PokeIcon_InitResourceArchives();
    func_8AC07A8C();
    {
        // PORT: screen_diff @rng (src/port/xcheck.c) seeds the quiz alike on both sides: its only entropy is this count
        u32 c = Port_XcheckOsGetCount(3, "func_8AB04210", osGetCount());
        Math_SeedLcg(((c & 0xFFFF0000) >> 16) | ((c & 0xFFFF) << 16));
    }
    for (i = 0; i < 4; i++) {
        _bzero(&D_8AB12CB0[i], sizeof(QuizPlayerRow));
    }
    switch (D_8AB1269E) {
    case 0: case 1: case 2: case 3:
        func_8AC00DE8();
        s2 = func_8AB05B88();
        break;
    case 11:
        func_8AC00DE8();
        s2 = func_8AB0F87C();
        break;
    case 4: case 5:
        s2 = func_8AB080A0();
        break;
    case 6:
        s2 = func_8AB0A950();
        break;
    case 8:
        s2 = func_8AB0D5F4();
        break;
    default:
        s2 = func_8AB05B88();
        break;
    }
    tag = 0x63627531;
    D_8AB14458[0] = func_8AC06D8C(s2, tag);
    D_8AB14458[1] = func_8AC06D8C(s2, 0x63627532);
    D_8AB14458[2] = func_8AC06D8C(s2, 0x63627533);
    D_8AB14458[3] = func_8AC06D8C(s2, 0x63627534);
    func_8AC05E40(s2, tag, &D_8AB14468[0]);
    func_8AC05E40(s2, 0x63627532, &D_8AB14468[1]);
    func_8AC05E40(s2, 0x63627533, &D_8AB14468[2]);
    func_8AC05E40(s2, 0x63627534, &D_8AB14468[3]);
    func_8AC06400(&D_8AB14468[0], D_8AB14458[0]);
    func_8AC06400(&D_8AB14468[1], D_8AB14458[1]);
    func_8AC06400(&D_8AB14468[2], D_8AB14458[2]);
    func_8AC06400(&D_8AB14468[3], D_8AB14458[3]);
    tag = 0x636F7231;
    D_8AB14268[0] = func_8AC06D8C(s2, tag);
    D_8AB14268[1] = func_8AC06D8C(s2, 0x636F7232);
    D_8AB14268[2] = func_8AC06D8C(s2, 0x636F7233);
    D_8AB14268[3] = func_8AC06D8C(s2, 0x636F7234);
    func_8AC05E40(s2, tag, &D_8AB14278[0]);
    func_8AC05E40(s2, 0x636F7232, &D_8AB14278[1]);
    func_8AC05E40(s2, 0x636F7233, &D_8AB14278[2]);
    func_8AC05E40(s2, 0x636F7234, &D_8AB14278[3]);
    func_8AC06400(&D_8AB14278[0], D_8AB14268[0]);
    func_8AC06400(&D_8AB14278[1], D_8AB14268[1]);
    func_8AC06400(&D_8AB14278[2], D_8AB14268[2]);
    func_8AC06400(&D_8AB14278[3], D_8AB14268[3]);
    D_8AB12668[0] = func_8AC06D8C(s2, 0x616E7331);
    D_8AB1266C = func_8AC06D8C(s2, 0x616E7332);
    D_8AB12670 = func_8AC06D8C(s2, 0x616E7333);
    D_8AB12674 = func_8AC06D8C(s2, 0x616E7334);
    for (i = 0; i < 4; i++) {
        UiNode_SetCallback(D_8AB12668[i], TextLabel_DrawCallback, D_8AB127A8 + i * 0x100);
        UiColor_Set(UI_TEXT(D_8AB12668[i])->color, 0xFFFFFFFF);
        UiColor_Set(UI_TEXT(D_8AB12668[i])->color2, 0xFFFFFFFF);
    }
    D_8AB11D04 = func_8AC06D8C(s2, 0x73696C65);
    TextPreview_InitializeModel(0x19);
    D_8AB12678[0] = func_8AC06D8C(s2, 0x616E6231);
    D_8AB12678[1] = func_8AC06D8C(s2, 0x616E6232);
    D_8AB12678[2] = func_8AC06D8C(s2, 0x616E6233);
    D_8AB12678[3] = func_8AC06D8C(s2, 0x616E6234);
    for (i = 0; i < 4; i++) {
        UiNode_SetCallback(D_8AB12678[i], func_8AC03AFC, 0);
        D_8AB12678[i]->status &= ~1;
    }
    if (D_8AB1269E == 4 || D_8AB1269E == 6 || D_8AB1269E == 8) {
        D_8AB14190 = func_8AC06D8C(s2, 0x6D657461);
        D_8AB12CB0[0].node = func_8AC06D8C(s2, 0x636F7235);
        D_8AB12CB0[1].node = func_8AC06D8C(s2, 0x636F7236);
        D_8AB12CB0[2].node = func_8AC06D8C(s2, 0x636F7237);
        D_8AB12CB0[3].node = func_8AC06D8C(s2, 0x636F7238);
        func_8AC05E40(s2, 0x636F7235, &D_8AB12CB0[0].sprite);
        func_8AC05E40(s2, 0x636F7236, &D_8AB12CB0[1].sprite);
        func_8AC05E40(s2, 0x636F7237, &D_8AB12CB0[2].sprite);
        func_8AC05E40(s2, 0x636F7238, &D_8AB12CB0[3].sprite);
        func_8AC06400(&D_8AB12CB0[0].sprite, D_8AB12CB0[0].node);
        func_8AC06400(&D_8AB12CB0[1].sprite, D_8AB12CB0[1].node);
        func_8AC06400(&D_8AB12CB0[2].sprite, D_8AB12CB0[2].node);
        func_8AC06400(&D_8AB12CB0[3].sprite, D_8AB12CB0[3].node);
        ((void **)&D_8AB141AC)[0] = func_8AC06D8C(s2, 0x7177736C);
        D_8AB141B0 = func_8AC06D8C(s2, 0x71777372);
        D_8AB141B4 = func_8AC06D8C(s2, 0x71777531);
        D_8AB141B8 = func_8AC06D8C(s2, 0x71777532);
        D_8AB141BC = func_8AC06D8C(s2, 0x71777331);
        D_8AB141C0 = func_8AC06D8C(s2, 0x71777332);
    }
    D_8AB141C8[0] = func_8AC06D8C(s2, 0x70696331);
    D_8AB141CC = func_8AC06D8C(s2, 0x70696332);
    D_8AB141D0 = func_8AC06D8C(s2, 0x70696333);
    D_8AB141D4 = func_8AC06D8C(s2, 0x70696334);
    for (i = 0; i < 4; i++) {
        D_8AB141D8[i].label = D_8AB12668[i];
        UiNode_SetCallback(D_8AB141C8[i], func_8AB01C88, &D_8AB141D8[i]);
    }
    switch (D_8AB1269E) {
    case 0: case 1: case 2: case 3:
        D_8AB14188 = func_8AB06630();
        break;
    case 11:
        D_8AB14188 = func_8AB1005C();
        break;
    case 4:
        D_8AB14188 = func_8AB08C4C();
        break;
    case 6:
        D_8AB14188 = func_8AB0B52C();
        break;
    case 8:
        D_8AB14188 = func_8AB0E1FC();
        break;
    default:
        D_8AB12690 = 4;
        D_8AB14188 = 0;
        break;
    }
    D_8AB1418C = 1;
    D_8AB1268C = 0;
    D_8AB1418E = 15;
#ifndef VERSION_JP
    D_8AB14668 = 0;
#endif
    func_8AB03CE8();
    for (i = 0; i < 4; i++) {
        D_8AB14458[i]->status &= ~1;
        D_8AB14268[i]->status &= ~1;
        D_8AB12CB0[i].sprite.node.node.status &= ~1; // PORT: N64 (D_8AB12CC8 + i * 0x94 + 2)
    }
}

// PORT: D_8AB12668 is declared in a header
// PORT: D_8AB12678 is declared in a header
extern u8 D_8AB12F00[];
void func_8AB04AE4(void) {
    s32 i = 0;
    s32 mask = -2;
    do {
        if (D_8AB12668[i]) { D_8AB12668[i]->status &= mask; }
        if (D_8AB141C8[i]) { D_8AB141C8[i]->status &= mask; }
        if (D_8AB12678[i]) { D_8AB12678[i]->status &= mask; }
        if (D_8AB14458[i]) { D_8AB14458[i]->status &= mask; }
        if (D_8AB14268[i]) { D_8AB14268[i]->status &= mask; }
        if (D_8AB12CB0[i].node) { D_8AB12CB0[i].node->status &= mask; }
        i++;
    } while (i < 4); // PORT: the N64 stops when the row pointer reaches D_8AB12F00, the end of the four rows
}

void TextPanels_UpdateVisibility(void) {
    s32 index;
    for (index = 0; index < 4; index++) {
        if (*(s32 *)D_8AB14218 != 0) {
            D_8AB12668[index]->status &= ~1;
            D_8AB141C8[index]->status |= 1;
        } else {
            D_8AB141C8[index]->status &= ~1;
            D_8AB12668[index]->status |= 1;
        }
        D_8AB12678[index]->status |= 1;
        D_8AB14458[index]->status |= 1;
    }
}

void TextInterface_DrawMarkers(void) {
    s32 i;
    s16 x;
    s16 y;
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gSPTexture(D_800D0510++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    gSPClearGeometryMode(D_800D0510++, G_CULL_BACK | G_LIGHTING);
    gDPSetTexturePersp(D_800D0510++, G_TP_NONE);
    gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetCombineLERP(D_800D0510++, 0, 0, 0, ENVIRONMENT, 0, 0, 0, ENVIRONMENT,
                     0, 0, 0, ENVIRONMENT, 0, 0, 0, ENVIRONMENT);
    if (D_8AB1269C < 4) {
        gDPSetEnvColor(D_800D0510++, 0xFF, 0x5A, 0x96, 0xFF);
    } else {
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0, 0xFF);
    }
    for (i = 0; i < D_8AB1269C; i++) {
        x = (D_8AB14190->x + i * 5 + 6);
        y = (D_8AB14190->y + 6);
        gSPTextureRectangle(D_800D0510++, x << 2, y << 2, (x + 3) << 2,
                            (y + 7) << 2, G_TX_RENDERTILE, 0, 0, 0x400, 0x400);
    }
}

void func_8AB04ED8(void) {}
void func_8AB04ED8_padding(void) {}

/* mkdraft:func_8AB04EE8 begin */
extern void BgStage_DrawFrame(void);
extern void Gfx_DrawScreenBackground(u8 *);
extern void func_8AB00858(s32, s32);
extern void func_8AB009E0(s32, s32);
extern void func_8AB0234C(void);
extern void func_8AB064C4(s32);
extern void func_8AB08B14(s32);
extern void func_8AB0B3F4(s32);
extern void func_8AB0FF40(s32);
extern void TextMode8_DrawState(s32);
extern s16 D_8AB1418C;
extern s16 D_8AB1418E;
// PORT: D_8AB11D08 is declared in a header
extern u32 D_8AB1268C;


void func_8AB04EE8(s32 arg0) {
    s32 state;
    void *obj;

    BgStage_DrawFrame();
    if (D_8AB1418E > 0) {
        D_8AB1418E -= 1;
        if (D_8AB1418E == 0) {
            D_8AB1418C = 0;
        } else {
            D_8AB1418C = 1;
        }
    }
    if (D_8AB1418C == 1) {
        obj = D_8AB11D08;
        if (obj != 0) {
            Gfx_DrawScreenBackground(obj);
        } else {
            func_8AB00858(0x114, 0);
        }
        state = D_8AB1269E;
        if ((state == 4) || (state == 6) || (state == 8)) {
            (D_8AB141AC)->status |= 1;
            D_8AB141B0->status |= 1;
            D_8AB141B4->status |= 1;
            D_8AB141B8->status |= 1;
            D_8AB141BC->status |= 1;
            D_8AB141C0->status |= 1;
        }
    } else {
        if (D_8AB11D08 == 0) {
            func_8AB009E0(0x114, 0);
        }
        state = D_8AB1269E;
        if ((state == 4) || (state == 6) || (state == 8)) {
            (D_8AB141AC)->status &= ~1;
            D_8AB141B0->status &= ~1;
            D_8AB141B4->status &= ~1;
            D_8AB141B8->status &= ~1;
            D_8AB141BC->status &= ~1;
            D_8AB141C0->status &= ~1;
        }
    }
    switch (D_8AB1269E) {
    case 0:
    case 1:
    case 2:
    case 3:
        func_8AB064C4(arg0);
        break;
    case 11:
        func_8AB0FF40(arg0);
        break;
    case 4:
    case 5:
        func_8AB08B14(arg0);
        TextInterface_DrawMarkers();
        break;
    case 6:
        func_8AB0B3F4(arg0);
        TextInterface_DrawMarkers();
        break;
    case 8:
        TextMode8_DrawState(arg0);
        TextInterface_DrawMarkers();
        break;
    default:
        func_8AB064C4(arg0);
        TextInterface_DrawMarkers();
        break;
    }
    func_8AB0234C();
    D_8AB1268C++;
    D_8AB1268C &= 0xFFFF;
    BgStage_AdvanceFrame();
}
/* mkdraft:func_8AB04EE8 end */

extern s32 func_8AB062C4(s32);
extern s32 func_8AB0896C(s32);
extern s32 func_8AB0B24C(s32);
extern s32 TextMode8_UpdateState(s32);
extern s32 func_8AB0FE10(s32);

s32 func_8AB051AC(s32 arg0) {
    switch (D_8AB1269E) {
    case 0:
    case 1:
    case 2:
    case 3:
        arg0 = func_8AB062C4(arg0);
        break;
    case 4:
    case 5:
        arg0 = func_8AB0896C(arg0);
        break;
    case 6:
        arg0 = func_8AB0B24C(arg0);
        break;
    case 8:
        arg0 = TextMode8_UpdateState(arg0);
        break;
    case 11:
        arg0 = func_8AB0FE10(arg0);
        break;
    default:
        arg0 = func_8AB062C4(arg0);
    }
    return arg0;
}

/* mkdraft:func_8AB05254 begin */
extern u8 D_8AB11210[];

void func_8AB05254(void) {
    s16 temp_a0;
    s16 temp_a0_2;
    u16 mask;
    u16 var_v0;

    var_v0 = D_8AB13F28->buttonsHeld;
    if ((D_8AB1269E == 4) || (D_8AB1269E == 6)) {
        Port_StickClaim(PORT_STICK_XY); // PORT: the quiz's own stick-as-D-pad here (analog to digital leaves it alone)
        temp_a0 = D_8AB13F28->stickX;
        if (temp_a0 >= 6) {
            var_v0 |= 0x200;
        }
        if (temp_a0 < -5) {
            var_v0 |= 0x100;
        }
        temp_a0_2 = D_8AB13F28->stickY;
        if (temp_a0_2 >= 6) {
            var_v0 |= 0x800;
        }
        if (temp_a0_2 < -5) {
            var_v0 |= 0x400;
        }
        mask = (*(u16 *)(D_8AB11210 - 8) ^ var_v0) & var_v0;
        D_8AB11208 = var_v0;
        D_8AB13F28->buttonsPressed = D_8AB13F28->buttonsPressed | mask;
    }
}
/* mkdraft:func_8AB05254 end */

// The input loop copies the selected port's complete ControllerState into D_8AB13F00.
extern void StageLoader_RunFrames(s32);
extern s32 StageFade_StartFromOpaque(s32);
extern void Game_ReadInputs(void);
extern u8 *ModelPreview_Render(u8 *arg0);// PORT: as defined in game/src/43700.c
extern void func_8AB04EE8(s32);
void TextInterface_RunMainLoop(void) {
    s32 previous_state;
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(5);
    do {
        Game_ReadInputs();
        if (D_8AB11D0C[14] & 1) {
            D_8AB13F00 = *D_80087200;
            D_8AB13F2C = 0;
        } else if (D_8AB11D0C[14] & 2) {
            D_8AB13F00 = *D_80087204;
            D_8AB13F2C = 1;
        } else if (D_8AB11D0C[14] & 4) {
            D_8AB13F00 = *D_80087208;
            D_8AB13F2C = 2;
        } else if (D_8AB11D0C[14] & 8) {
            D_8AB13F00 = *D_8008720C;
            D_8AB13F2C = 3;
        }
        func_8AB05254();
        previous_state = D_8AB14188;
        D_8AB14188 = func_8AB051AC(D_8AB14188);
        if (D_8AB126A0 == 1) {
            D_8AB16794 = ModelPreview_Render(D_8AB1678C);
            D_8AB126A0 = 2;
        }
        func_8AB04EE8(previous_state);
    } while (D_8AB14188 != 0);
    func_8AB01FBC();
}

extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_alloc is declared in main_pool.h
extern s32 Save_EnsureBankLoaded(s32);
extern void Gfx_InitDisplayListBuffers(s32, s32);
extern void Gfx_FreeDisplayListBuffers(void);
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: StageContext_Activate is declared in port_types.h
extern void StageContext_Deactivate(void);
// PORT: ResourceManager_Init is declared in port_types.h
// PORT: ResourceManager_LoadImage is declared in port_types.h
extern void func_8004C398(void);
extern void Audio_HandleEngineCommand(u16);
extern void func_87F00030(void);
extern void fragment64_main(s32);
extern u8 *Asset_LoadToSegment(s32, u8 *, u8 *, s32);
// PORT: BinArchive_Open is declared in port_types.h
// PORT: BinArchive_GetFile is declared in port_types.h
extern u8 *Font_Init(s32, s32);
extern void Font_ClearItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroupAsset(s32 index, void *asset, void *callback, s32 arg3); // PORT: pointers (47580.h)
extern void func_80047610(void);
extern void Audio_InitializeBufferMemory(void *);
extern void func_800251F8(s32);
extern void func_8002602C(void);
extern void Save_CommitTypedRecord(s32, s32);
extern s32 Save_FlushBank(s32);
s32 TextInterface_Run(s32 arg0, u8 *configuration) {
    s32 index;
    void *stage; // PORT: a pointer (was 32-bit)
    void *archive; // PORT: a pointer (was 32-bit)
    void *resource;

    func_8AB00084();
    D_8AB11D0C = configuration;
    D_8AB1269E = *(u16 *)D_8AB11D0C;
    if (D_8AB1269E == 8) {
        Audio_HandleEngineCommand(4095);
    }
    D_8AB12CA8 = 0;
    if ((D_8AB11D0C[14] & 0xF) == 0) {
        D_8AB12CA8 = 1;
    }
    main_pool_push_state(0x504D515A);
    Save_EnsureBankLoaded(3);
    Gfx_InitDisplayListBuffers(65536, 0);
    stage = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    ResourceManager_Init(271);
    if ((D_8AB1269E == 1) || (D_8AB1269E == 2) || (D_8AB1269E == 3) || (D_8AB1269E == 11)) {
        D_8AB11D08 = ResourceManager_LoadImage(14);
    } else {
        func_8AB003A4(276);
        D_8AB11D08 = 0;
    }
    func_87F00030();
    fragment64_main(20);
    if (D_8AB1269E != 11) {
        func_8AB00020();
    }
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    archive = BinArchive_Open(D_47D310, D_48B920, 1, 1);
    for (index = 0; index < US_JP(598, 603); index++) {
        resource = BinArchive_GetFile(archive, index);
        // PORT: every entry is a list of u16 (question scripts and the tables they name, read through
        // D_8AB11D10 as u16 *); the archive brings them in as big-endian bytes, so swap them once here.
        Port_SwapHalves(resource, ((BinArchive *)archive)->files[index].size / 2);
        D_8AB11D10[index] = resource;
    }
    func_8AB003A4(239);
    func_8AB003A4(280);
    func_8AB003A4(51);
    func_8AB003A4(147);
    Font_Init(24, 0);
    func_8AB003C4(58);
    func_8AB003C4(12);
    func_8AB003C4(0);
    func_8AB003C4(8);
    func_8AB003C4(9);
    func_8AB003C4(57);
    func_8AB003C4(6);
    func_8AB003C4(1);
    func_8AB003C4(2);
    func_8AB003C4(3);
    func_8AB003C4(14);
    func_8AB003C4(49);
    func_8AB003C4(42);
    switch (D_8AB1269E) {
    case 0:
    case 1:
    case 2:
    case 3:
        Font_ClearItemGroups(D_8AB16478, 1);
        Font_SetItemGroups(D_8AB16478, 1);
        Font_SetItemGroupAsset(0, ResourceManager_GetTexture(187, 1), 0, 0);
        break;
    default:
        func_8AB003A4(435);
        Font_ClearItemGroups(D_8AB16478, 9);
        Font_SetItemGroups(D_8AB16478, 9);
        Font_SetItemGroupAsset(0, ResourceManager_GetTexture(51, 0), 0, 0);
        Font_SetItemGroupAsset(1, ResourceManager_GetTexture(435, 5), 0, 0);
        Font_SetItemGroupAsset(2, ResourceManager_GetTexture(435, 6), 0, 0);
        Font_SetItemGroupAsset(3, ResourceManager_GetTexture(435, 7), 0, 0);
        Font_SetItemGroupAsset(4, ResourceManager_GetTexture(435, 8), 0, 0);
        Font_SetItemGroupAsset(5, ResourceManager_GetTexture(435, 1), 0, 0);
        Font_SetItemGroupAsset(6, ResourceManager_GetTexture(435, 2), 0, 0);
        Font_SetItemGroupAsset(7, ResourceManager_GetTexture(435, 3), 0, 0);
        Font_SetItemGroupAsset(8, ResourceManager_GetTexture(435, 4), 0, 0);
        break;
    case 11:
        break;
    }
    Audio_InitializeBufferMemory((void *)main_pool_alloc(33792, 0));
    func_800251F8(0);
    func_8AB04210();
    StageContext_Activate(stage);
    TextInterface_RunMainLoop();
    StageContext_Deactivate();
    func_8002602C();
    func_800251F8(1);
    if (D_8AB1269E == 8) {
        Audio_HandleEngineCommand(4094);
    }
    Save_CommitTypedRecord(19, 0);
    Save_FlushBank(3);
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x504D515A);
    return 0;
}
