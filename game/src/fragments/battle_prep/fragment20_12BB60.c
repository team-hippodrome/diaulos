#include "global.h"
#include "fragment20.h"
#include "4CC20.h"
#include "audio_cue_dispatch.h"
#include "DiaulosPort.h"
#include "7A50.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void GfxRect_DrawTextured(s16, s16, s16, s16, s16, s16, s16, s16, s32);



// The free-slot scan advances by 2068 bytes; update wraps the point index at 256.
typedef char RecordTrailSize[sizeof(RecordTrail) == 2068 ? 1 : PORT_N64_LAYOUT_CHECK];
// PORT: ResourceManager_GetTexture is declared in port_types.h

// PORT: the battle prep screens (640x480) in a widescreen picture: the star field and the panels run on past the 4:3
// frame's sides to the picture's edges instead of being cut there (7A50.c gPortWide2DMargin, gDPPortNoCut). Nothing
// changes at 4:3.
s32 BattlePrep_WideMargin(void) {
    return Port_WideMarginN64() * 2;
}

void BattlePrep_BeginWide2D(void) {
    s32 margin = BattlePrep_WideMargin();
    if (margin > 0) {
        gDPPortNoCut(D_800D0510++);
        Gfx_SetWide2DMargin(margin, 640);
    }
}

void BattlePrep_EndWide2D(void) {
    if (gPortWide2DMargin > 0) {
        Gfx_SetWide2DMargin(0, 0);
        gDPPortAnchorEnd(D_800D0510++);
    }
}

void func_82603A90(s16 *arg0) {
    *arg0 = -1;
}

s16 *func_82603A9C(s16 *arg0, s32 arg1) {
    s16 *new_var;
    s16 *current;
    s16 *result;
    s32 index;

    result = 0;
    index = 0;
    if (arg1 > 0) {
        current = (new_var = arg0);
        do {
            index += 1;
            if ((*current) == -1) {
                result = current;
                break;
            }
            current += 0x40A;
        } while (index != arg1);
    }
    return result;
}
void func_82603AD8(RecordTrail *arg0, f32 arg1,
                  Vec2f *arg2, Vec2f *arg3) {
    arg0->index = 0;
    arg0->unk_02 = 0;
    arg0->count = 1;
    arg0->step = arg1;
    arg0->velocity = *arg2;
    arg0->points[arg0->index] = *arg3;
}

void TrailEffect_Advance(RecordTrail *arg0, s32 arg1) {
    s32 index;
    Vec2f origin;
    s32 next_index;

    if (arg0->index != -1) {
        origin = arg0->points[arg0->index];
        for (index = 0; index < arg1; index++) {
            next_index = (arg0->index + index + 1) % 256;
            arg0->points[next_index].x = origin.x + arg0->velocity.x * arg0->step * (index + 1);
            arg0->points[next_index].y = origin.y + arg0->velocity.y * arg0->step * (index + 1);
            if (arg0->count < 256) {
                arg0->count++;
            }
        }
        arg0->index = (arg0->index + arg1) % 256;
        if (arg0->points[arg0->index].x < -640.0f) {
            arg0->index = -1;
        } else if (arg0->points[arg0->index].x > 1280.0f) {
            arg0->index = -1;
        }
    }
}

/* mkdraft:func_82603D70 begin */
void func_82603D70(RecordTrail *arg0, s32 arg1, s32 arg2)
{
  s32 i;
  s32 pos;
  s32 start;
  s32 depth;
  s32 alpha;
  s32 width;
  s32 height;
  Vec2f *point;
  s32 x;
  s32 y;
  s32 dsdx;
  s32 dtdy;
  f32 scale;
  f32 px;
  f32 py;
  float new_var;
  if (arg0->index == (-1))
  {
    return;
  }
  start = (arg0->index - arg0->count) + 1;
  if (start < 0)
  {
    start += 0x100;
  }
  i = 0;
  if (arg0->count > 0)
  {
  pos = start; do {
      depth = (arg0->index - (pos % 256)) + 1;
      if (depth <= 0)
      {
        depth = depth + 0x100;
      }
      alpha = 0xFF - ((s32) (((((f32) depth) * 255.0f) / ((f32) arg0->count)) + ((((((f32) depth) * 255.0f) / ((f32) arg0->count)) > 0.0f) ? (0.5f) : (-0.5f))));
      scale = 1.0f - ((((f32) depth) * 0.5f) / ((f32) arg0->count));
      if (alpha > 0)
      {
        width = (s32) ((((f32) arg1) * scale) + (((((f32) arg1) * scale) > 0.0f) ? (0.5f) : (-0.5f)));
        height = (s32) ((((f32) arg2) * scale) + (((((f32) arg2) * scale) > 0.0f) ? (0.5f) : (-0.5f)));
        point = arg0->points;
        point += pos % 256;
        px = point->x;
        new_var = px + ((px > 0.0f) ? (0.5f) : (-0.5f));
        py = point->y;
        x = ((s32) new_var) - (width / 2);
        y = ((s32) (py + ((py > 0.0f) ? (0.5f) : (-0.5f)))) - (height / 2);
        dsdx = (s32) ((1024.0f / (((f32) width) / ((f32) arg1))) + (((1024.0f / (((f32) width) / ((f32) arg1))) > 0.0f) ? (0.5f) : (-0.5f)));
        dtdy = (s32) ((1024.0f / (((f32) height) / ((f32) arg2))) + (((1024.0f / (((f32) height) / ((f32) arg2))) > 0.0f) ? (0.5f) : (-0.5f)));
        gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, alpha);
        gDPSetPrimColor(D_800D0510++, 0, 0, 0, 0, 0xFF, 0xFF);
        GfxRect_DrawTextured((s16) x, (s16) y, (s16) width, (s16) height, 0, 0, dsdx, dtdy, 0);
      }
      i++;
      pos++;
    }
    while (i < arg0->count);
  }
}
/* mkdraft:func_82603D70 end */

extern RecordTrail D_826163E8[8];

s32 TrailEffect_Initialize(void) {
    s32 index;

    Audio_PlayCue(100);
    // PORT: retail clears 0x40A8 bytes from D_826163E0 through the eight trails at D_826163E8; on the host
    // they are separate objects.
    _bzero(D_826163E0, 8);
    _bzero(D_826163E8, sizeof(RecordTrail) * 8);
    if (ResourceManager_LoadTextureFile(307) != 0) {
        ((u16 *)D_826163E0)[0] |= 1;
        ((u16 *)D_826163E0)[1] = 32;
        for (index = 0; index < 8; index++) {
            func_82603A90(&D_826163E8[index].index);
        }
    }
    return (((u16 *)D_826163E0)[0] & 1) != 0;
}

/* mkdraft:func_82604170 begin */

extern Vec2f D_826153B0;
extern Vec2f D_826153B8;
extern RecordTrail D_8261A488;

// Advances all eight trail records by the step count in D_826163E0[2]. While the effect is
// enabled, the first frame after enabling (flag bit 0 of D_826163E0[4] clear) also starts a
// new trail in the first free slot, with a randomized vertical start point. Returns the
// enable flag.

s32 func_82604170(void) {
    s32 result;
    RecordTrail *trail;
    Vec2f velocity;
    Vec2f point;

    result = (*(u16 *)D_826163E0 & 1) != 0;
    if (result != 0) {
        result = (*(u16 *)(D_826163E0 + 4) & 1) == 0;
        (*(u16 *)(D_826163E0 + 4))++;
        if (result != 0) {
            trail = (RecordTrail *)func_82603A9C((s16 *)D_826163E8, 8);
            velocity = D_826153B0;
            point = D_826153B8;
            if (trail != NULL) {
                // The 16-bit mask is redundant after the cast; it puts the index temporaries
                // one register above the point-copy ones (t5-t7, not t4-t6).
                point.y = D_80087E50[((u16)guRandom() & 0xFFFF) >> 4] * 240.0f + 240.0f;
                // PORT: in a widescreen picture the trail starts as far left of the picture's edge as it starts left
                // of the N64 screen's (unchanged at 4:3)
                point.x -= BattlePrep_WideMargin();
                func_82603AD8(trail, 0.5f, &velocity, &point);
            }
        }
        // Init and loop head share a line: as1 orders the two address loads by source line
        // here, and writing them on separate lines reverses the addiu pair.
        // PORT: retail walks to &D_8261A488, the symbol after the eight records; on the host the two are
        // separate objects, so the walk counts the records instead.
        for (trail = D_826163E8; trail < D_826163E8 + 8; trail++) {
            TrailEffect_Advance(trail, *(s16 *)(D_826163E0 + 2));
        }
    }
    result = (*(u16 *)D_826163E0 & 1) != 0;
    return result;
}
/* mkdraft:func_82604170 end */

s32 TrailEffect_DrawAll(void) {
    u16 *texture;
    s32 index;

    if ((((u16 *)D_826163E0)[0] & 1) != 0) {
        texture = (u16 *)ResourceManager_GetTexture(307, 2);
        if (Texture_LoadBlock((u8 *)texture) != 0) {
            gSPDisplayList(D_800D0510++, D_80094E78);
            BattlePrep_BeginWide2D(); // PORT: the stars run on to a widescreen picture's edges
            for (index = 0; index < 8; index++) {
                func_82603D70(&D_826163E8[index], texture[0], texture[1]);
            }
            BattlePrep_EndWide2D();
            gSPDisplayList(D_800D0510++, D_80094F50);
        }
    }
    return (((u16 *)D_826163E0)[0] & 1) != 0;
}
