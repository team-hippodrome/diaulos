#include "global.h"
#include "fragment26.h"
#include "port_endian.h"
#include <string.h>

// PORT: the data lifter (src/port/data_lift.h); Port_VIsRaw is declared in memmap.h
int Lift_IsRaw(const void *host);
int Lift_ScalarSize(const void *host);
int Lift_IsLifted(const void *host);

/*
 * PORT: material records (see fragment26.h) read into host views. A record is read the way the geo layout processor
 * reads its commands (40600.c): raw ROM bytes and lifted byte data are big-endian words, lifted data typed as 32-bit
 * words is in host order. The decoded tree lives in an arena that each top-level decode starts over: the callers walk
 * it right away and keep nothing. Data addresses go through Util_ConvertAddrToVirtAddr; texture addresses stay N64 addresses for
 * the display list translator.
 */
static union {
    u64 align;
    u8 bytes[0x4000];
} sPdlArena;
static size_t sPdlArenaUsed;

static void *Port_PdlAlloc(size_t size) {
    void *p;

    size = (size + 7) & ~(size_t)7;
    if (sPdlArenaUsed + size > sizeof(sPdlArena.bytes)) {
        return NULL;
    }
    p = &sPdlArena.bytes[sPdlArenaUsed];
    sPdlArenaUsed += size;
    memset(p, 0, size);
    return p;
}

static u32 Port_PdlWord(const u8 *p, s32 offset) {
    u32 w = *(const u32 *)(p + (offset & ~3));
    s32 hostOrder = !(Port_VIsRaw(p) || Lift_IsRaw(p)) && (Lift_ScalarSize(p) == 4 || !Lift_IsLifted(p));

    return hostOrder ? w : Port_ReadBE32(p + (offset & ~3));
}

#define PDL_U8(p, offset) ((u8)(Port_PdlWord((p), (offset)) >> (24 - 8 * ((offset) & 3))))
#define PDL_S16(p, offset) ((s16)(Port_PdlWord((p), (offset)) >> (16 - 8 * ((offset) & 2))))
#define PDL_U32(p, offset) Port_PdlWord((p), (offset))
// (Util_ConvertAddrToVirtAddr maps address 0 to 0x80000000, the start of the N64's RAM: a null record stays NULL)
#define PDL_DATA(p, offset) Port_PdlData(PDL_U32((p), (offset)))

static const u8 *Port_PdlData(u32 addr) {
    return addr != 0 ? (const u8 *)Util_ConvertAddrToVirtAddr(addr) : NULL;
}

static u8 *Port_PdlBytes(const u8 *p, s32 count) {
    u8 *out;
    s32 i;

    if (p == NULL || (out = Port_PdlAlloc(count)) == NULL) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        out[i] = PDL_U8(p, i);
    }
    return out;
}

static ParticleTextureTile26 *Port_PdlTile(const u8 *p) {
    ParticleTextureTile26 *out;
    s32 i;

    if (p == NULL || (out = Port_PdlAlloc(sizeof(*out))) == NULL) {
        return NULL;
    }
    for (i = 0; i < 8; i++) {
        ((u8 *)out)[i] = PDL_U8(p, i); // format, size, cms, cmt, masks, maskt, shifts, shiftt
    }
    out->width = PDL_S16(p, 8);
    out->height = PDL_S16(p, 0xA);
    return out;
}

static ParticleTextureBase26 *Port_PdlBase(const u8 *p) {
    ParticleTextureBase26 *out;

    if (p == NULL || (out = Port_PdlAlloc(sizeof(*out))) == NULL) {
        return NULL;
    }
    out->texture = (void *)(uintptr_t)PDL_U32(p, 0);
    out->unused4 = PDL_U32(p, 4);
    out->tile = Port_PdlTile(PDL_DATA(p, 8));
    return out;
}

DispatchTrack26 *Port_PdlDecodeTrack(const void *data) {
    const u8 *p = data;
    DispatchTrack26 *out;
    const u8 *times;
    s32 n;
    s32 i;

    if (p == NULL || (out = Port_PdlAlloc(sizeof(*out))) == NULL) {
        return NULL;
    }
    out->type = PDL_S16(p, 0);
    out->count = PDL_S16(p, 2);
    out->keys = PDL_S16(p, 4);
    // entries: count for a plain table (type 0), keys for the interpolated ones (types 1 and 2)
    n = out->count > out->keys ? out->count : out->keys;
    n = n < 0 ? 0 : (n > 0x100 ? 0x100 : n);
    if ((times = PDL_DATA(p, 8)) != NULL && (out->times = Port_PdlAlloc(n * sizeof(s16))) != NULL) {
        for (i = 0; i < n; i++) {
            out->times[i] = PDL_S16(times, i * 2);
        }
    }
    out->prim = (DispatchPrim26 *)Port_PdlBytes(PDL_DATA(p, 0xC), n * 5);
    out->env = (Color_RGBA8 *)Port_PdlBytes(PDL_DATA(p, 0x10), n * 4);
    return out;
}

static ParticleTextureSequence26 *Port_PdlSequence(const u8 *p) {
    ParticleTextureSequence26 *out;
    const u8 *textures;
    u32 i;

    if (p == NULL || (out = Port_PdlAlloc(sizeof(*out))) == NULL) {
        return NULL;
    }
    out->count = PDL_U32(p, 0) < 0x100 ? PDL_U32(p, 0) : 0x100;
    if ((textures = PDL_DATA(p, 4)) != NULL && (out->textures = Port_PdlAlloc(out->count * sizeof(void *))) != NULL) {
        for (i = 0; i < out->count; i++) {
            out->textures[i] = (void *)(uintptr_t)PDL_U32(textures, i * 4);
        }
    }
    return out;
}

static DispatchAnimation26 *Port_PdlAnimation(const u8 *p) {
    DispatchAnimation26 *out;
    const u8 *tile;
    s32 i;

    if (p == NULL || (out = Port_PdlAlloc(sizeof(*out))) == NULL) {
        return NULL;
    }
    out->selector = PDL_S16(p, 0);
    out->mode = PDL_S16(p, 2);
    if ((tile = PDL_DATA(p, 4)) != NULL && (out->tile = Port_PdlAlloc(sizeof(ParticleTileSettings26))) != NULL) {
        for (i = 0; i < 6; i++) {
            ((ParticleTileSettings26 *)out->tile)->values[i] = PDL_S16(tile, i * 2);
        }
    }
    out->track = Port_PdlDecodeTrack(PDL_DATA(p, 8));
    out->sequence = Port_PdlSequence(PDL_DATA(p, 0xC));
    return out;
}

static DispatchColor26 *Port_PdlColor(const u8 *p) {
    DispatchColor26 *out;

    if (p == NULL || (out = Port_PdlAlloc(sizeof(*out))) == NULL) {
        return NULL;
    }
    out->combine = (ParticleCombineFields26 *)Port_PdlBytes(PDL_DATA(p, 0), sizeof(ParticleCombineFields26));
    out->prim = (DispatchPrim26 *)Port_PdlBytes(PDL_DATA(p, 4), sizeof(DispatchPrim26));
    out->env = (Color_RGBA8 *)Port_PdlBytes(PDL_DATA(p, 8), sizeof(Color_RGBA8));
    return out;
}

static DispatchGeometry26 *Port_PdlGeometry(const u8 *p) {
    DispatchGeometry26 *out;

    if (p == NULL || (out = Port_PdlAlloc(sizeof(*out))) == NULL) {
        return NULL;
    }
    out->geometry = PDL_U32(p, 0);
    out->s = (u16)PDL_S16(p, 4);
    out->t = (u16)PDL_S16(p, 6);
    return out;
}

static DispatchLayer26 *Port_PdlLayer(const u8 *p) {
    DispatchLayer26 *out;

    if (p == NULL || (out = Port_PdlAlloc(sizeof(*out))) == NULL) {
        return NULL;
    }
    out->base = Port_PdlBase(PDL_DATA(p, 0));
    out->animation = Port_PdlAnimation(PDL_DATA(p, 4));
    out->color = Port_PdlColor(PDL_DATA(p, 8));
    out->geometry = Port_PdlGeometry(PDL_DATA(p, 0xC));
    return out;
}

DispatchLayers26 *Port_PdlDecodeLayers(const void *data) {
    const u8 *p = data;
    DispatchLayers26 *out;

    sPdlArenaUsed = 0;
    if (p == NULL || (out = Port_PdlAlloc(sizeof(*out))) == NULL) {
        return NULL;
    }
    out->primary = Port_PdlLayer(PDL_DATA(p, 0));
    out->secondary = Port_PdlLayer(PDL_DATA(p, 4));
    return out;
}


u32 ParticleGfx_GetFrameDivisor(s32 arg0) {
    u32 ret = D_80128C00;
    switch (arg0) {
        case 2: ret = D_80128C38; break;
        case 3: ret = D_80128C34; break;
        case 4: ret = D_80128C30; break;
    }
    return ret;
}

void func_810001D4(Gfx *gfx, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u32 arg7) {
    u32 temp_v0 = arg7;
    s32 temp_v1 = arg1 + (arg3 * temp_v0);
    s32 temp_a0 = arg2 - (arg4 * temp_v0);
    gDPSetTileSize(gfx, G_TX_RENDERTILE, temp_v1, temp_a0, ((temp_v1 + arg5) - 1) << 2, ((temp_a0 + arg6) - 1) << 2);
}

void func_81000248(Gfx *gfx, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u32 arg7) {
    u32 temp_v0 = arg7;
    s32 temp_v1 = arg1 + (arg3 * temp_v0);
    s32 temp_a0 = arg2 - (arg4 * temp_v0);
    gDPSetTileSize(gfx, 1, temp_v1, temp_a0, ((temp_v1 + arg5) - 1) << 2, ((temp_a0 + arg6) - 1) << 2);
}

Gfx *ParticleGfx_LoadTextureBlock4ToList(Gfx *gfx, u8 *texture, s32 fmt, s32 width, s32 height, s32 cms, s32 cmt, s32 masks, s32 maskt, s32 shifts, s32 shiftt) {
    gDPLoadTextureBlock_4b(gfx++, texture, fmt, width, height, 0, cms, cmt, masks, maskt, shifts, shiftt);
    return gfx;
}

void ParticleGfx_LoadTextureI4ToList(Gfx *gfx, u8 *texture, s32 width, s32 height) {
    ParticleGfx_LoadTextureBlock4ToList(gfx, texture, G_IM_FMT_I, width, height,
        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP,
        G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
}

u8 func_81000550(u8 firstTime, u8 secondTime, u8 firstValue, u8 secondValue, u8 position) {
    f32 color;
    f32 first;
    f32 current;

    color = firstValue;
    first = firstTime;
    current = position;
    if (current == first) {
        return firstValue;
    }
    return (((f32)secondValue - color) / ((f32)secondTime - first)) * (current - first) + color;
}


s16 func_810006C4(Func810006C4Table *arg0, u32 arg1) {
    s32 i;
    for (i = 0; i < arg0->count - 1; i++) {
        if (arg1 >= arg0->values[i] && arg1 < arg0->values[i + 1]) {
            return (s16)i;
        }
    }
    return arg0->count - 2;
}


u8 *func_8100072C(u8 *dest, void *settings, u32 frame) {
    ParticleFiveChannelTrack26 *track = (ParticleFiveChannelTrack26 *)settings;
    s16 index;
    u8 position;

    index = func_810006C4((Func810006C4Table *)settings, frame);
    position = (u8)frame;
    dest[0] = func_81000550((u8)track->times[index], (u8)track->times[index + 1],
                           track->values[index * 5 + 0], track->values[index * 5 + 5], position);
    dest[1] = func_81000550((u8)track->times[index], (u8)track->times[index + 1],
                           track->values[index * 5 + 1], track->values[index * 5 + 6], position);
    dest[2] = func_81000550((u8)track->times[index], (u8)track->times[index + 1],
                           track->values[index * 5 + 2], track->values[index * 5 + 7], position);
    dest[3] = func_81000550((u8)track->times[index], (u8)track->times[index + 1],
                           track->values[index * 5 + 3], track->values[index * 5 + 8], position);
    dest[4] = func_81000550((u8)track->times[index], (u8)track->times[index + 1],
                           track->values[index * 5 + 4], track->values[index * 5 + 9], position);
    return dest;
}


u8 *func_81000894(u8 *dest, void *settings, u32 frame) {
    ParticleColorTrack26 *track;
    s16 index;
    u8 position;

    track = (ParticleColorTrack26 *)settings;
    index = func_810006C4((Func810006C4Table *)settings, frame);
    position = (u8)frame;
    dest[0] = func_81000550((u8)track->times[index], (u8)track->times[index + 1],
                           track->colors[index * 4 + 0], track->colors[index * 4 + 4], position);
    dest[1] = func_81000550((u8)track->times[index], (u8)track->times[index + 1],
                           track->colors[index * 4 + 1], track->colors[index * 4 + 5], position);
    dest[2] = func_81000550((u8)track->times[index], (u8)track->times[index + 1],
                           track->colors[index * 4 + 2], track->colors[index * 4 + 6], position);
    dest[3] = func_81000550((u8)track->times[index], (u8)track->times[index + 1],
                           track->colors[index * 4 + 3], track->colors[index * 4 + 7], position);
    return dest;
}

u8 func_810009C0(s32 count, u8 *times, u8 *values, u8 frame) {
    f32 coefficients[50];
    s32 i;
    s32 j;
    f32 product;
    f32 total;
    f32 time;
    f32 value;

    for (i = 0; i < count; i++) {
        time = (f32)(u32)times[i];
        value = (f32)(u32)values[i];
        product = 1;
        for (j = 0; j < count; j++) {
            if (j != i) {
                product *= time - (f32)(u32)times[j];
            }
        }
        coefficients[i] = value / product;
    }
    total = 0;
    for (i = 0; i < count; i++) {
        product = 1;
        for (j = 0; j < count; j++) {
            if (j != i) {
                product *= (f32)(u32)frame - (f32)(u32)times[j];
            }
        }
        total += coefficients[i] * product;
    }
    if (total > 255.0f) {
        total = 255.0f;
    }
    if (total < 0.0f) {
        total = 0.0f;
    }
    return (u8)(u32)total;
}

// PORT: Util_Malloc is declared in port_types.h
// PORT: Util_Free is declared in port_types.h

u8 *func_81000E54(u8 *dest, ParticleSplineFive26 *settings, u32 frame) {
    u8 *times;
    s32 i;
    u8 *timesCursor;
    u8 *channel0;
    u8 *channel1;
    u8 *channel2;
    u8 *channel3;
    u8 *channel4;
    u8 *channel0Cursor;
    u8 *channel1Cursor;
    u8 *channel2Cursor;
    u8 *channel3Cursor;
    u8 *channel4Cursor;

    times = Util_Malloc(settings->count * 4);
    timesCursor = times;
    channel0 = Util_Malloc(settings->count * 4);
    channel0Cursor = channel0;
    channel1 = Util_Malloc(settings->count * 4);
    channel1Cursor = channel1;
    channel2 = Util_Malloc(settings->count * 4);
    channel2Cursor = channel2;
    channel3 = Util_Malloc(settings->count * 4);
    channel3Cursor = channel3;
    channel4 = Util_Malloc(settings->count * 4);
    channel4Cursor = channel4;
    for (i = 0; i < settings->count; i++) {
        *timesCursor++ = settings->times[i];
        *channel0Cursor++ = settings->values[i * 5 + 0];
        *channel1Cursor++ = settings->values[i * 5 + 1];
        *channel2Cursor++ = settings->values[i * 5 + 2];
        *channel3Cursor++ = settings->values[i * 5 + 3];
        *channel4Cursor++ = settings->values[i * 5 + 4];
    }
    dest[0] = func_810009C0(settings->count, times, channel0, (u8)frame);
    dest[1] = func_810009C0(settings->count, times, channel1, (u8)frame);
    dest[2] = func_810009C0(settings->count, times, channel2, (u8)frame);
    dest[3] = func_810009C0(settings->count, times, channel3, (u8)frame);
    dest[4] = func_810009C0(settings->count, times, channel4, (u8)frame);
    Util_Free(times);
    Util_Free(channel0);
    Util_Free(channel1);
    Util_Free(channel2);
    Util_Free(channel3);
    Util_Free(channel4);
    return dest;
}


u8 *func_8100107C(u8 *dest, ParticleSplineColors26 *settings, u32 frame) {
    u8 *times;
    s32 i;
    u8 *timesCursor;
    u8 *red;
    u8 *green;
    u8 *blue;
    u8 *alpha;
    u8 *redCursor;
    u8 *greenCursor;
    u8 *blueCursor;
    u8 *alphaCursor;

    times = Util_Malloc(settings->count);
    timesCursor = times;
    red = Util_Malloc(settings->count);
    redCursor = red;
    green = Util_Malloc(settings->count);
    greenCursor = green;
    blue = Util_Malloc(settings->count);
    blueCursor = blue;
    alpha = Util_Malloc(settings->count);
    alphaCursor = alpha;
    for (i = 0; i < settings->count; i++) {
        *timesCursor++ = settings->times[i];
        *redCursor++ = settings->values[i * 4 + 0];
        *greenCursor++ = settings->values[i * 4 + 1];
        *blueCursor++ = settings->values[i * 4 + 2];
        *alphaCursor++ = settings->values[i * 4 + 3];
    }
    dest[0] = func_810009C0(settings->count, times, red, (u8)frame);
    dest[1] = func_810009C0(settings->count, times, green, (u8)frame);
    dest[2] = func_810009C0(settings->count, times, blue, (u8)frame);
    dest[3] = func_810009C0(settings->count, times, alpha, (u8)frame);
    Util_Free(times);
    Util_Free(red);
    Util_Free(green);
    Util_Free(blue);
    Util_Free(alpha);
    return dest;
}


Gfx *func_8100124C(Gfx *gfx, void *texture, ParticleTextureTile26 *settings, s32 tmem, s32 tile) { // PORT: a pointer (was u32 metadata)
    if (settings == NULL) {
        return gfx; // PORT: no tile record (the N64 read address 0)
    }

    switch (settings->format) {
        case G_IM_FMT_RGBA:
            switch (settings->size) {
                case G_IM_SIZ_32b:
                    if (tmem == 0x100) {
                        tmem = 0x80;
                    }
                    gDPLoadMultiTile(gfx++, texture, tmem, tile, settings->format, G_IM_SIZ_32b,
                                     settings->width, settings->height, 0, 0,
                                     settings->width - 1, settings->height - 1, 0,
                                     settings->cms, settings->cmt, settings->masks, settings->maskt,
                                     settings->shifts, settings->shiftt);
                    break;
                case G_IM_SIZ_16b:
                    gDPLoadMultiTile(gfx++, texture, tmem, tile, settings->format, G_IM_SIZ_16b,
                                     settings->width, settings->height, 0, 0,
                                     settings->width - 1, settings->height - 1, 0,
                                     settings->cms, settings->cmt, settings->masks, settings->maskt,
                                     settings->shifts, settings->shiftt);
                    break;
            }
            break;
        case G_IM_FMT_IA:
            switch (settings->size) {
                case G_IM_SIZ_8b:
                    gDPLoadMultiTile(gfx++, texture, tmem, tile, G_IM_FMT_IA, G_IM_SIZ_8b,
                                     settings->width, settings->height, 0, 0,
                                     settings->width - 1, settings->height - 1, 0,
                                     settings->cms, settings->cmt, settings->masks, settings->maskt,
                                     settings->shifts, settings->shiftt);
                    break;
                case G_IM_SIZ_16b:
                    gDPLoadMultiTile(gfx++, texture, tmem, tile, G_IM_FMT_IA, G_IM_SIZ_16b,
                                     settings->width, settings->height, 0, 0,
                                     settings->width - 1, settings->height - 1, 0,
                                     settings->cms, settings->cmt, settings->masks, settings->maskt,
                                     settings->shifts, settings->shiftt);
                    break;
            }
            break;
        case G_IM_FMT_I:
            switch (settings->size) {
                case G_IM_SIZ_4b:
                    gDPLoadMultiTile_4b(gfx++, texture, tmem, tile, G_IM_FMT_I,
                                        settings->width, settings->height, 0, 0,
                                        settings->width - 1, settings->height - 1, 0,
                                        settings->cms, settings->cmt, settings->masks, settings->maskt,
                                        settings->shifts, settings->shiftt);
                    break;
                case G_IM_SIZ_8b:
                    gDPLoadMultiTile(gfx++, texture, tmem, tile, G_IM_FMT_I, G_IM_SIZ_8b,
                                     settings->width, settings->height, 0, 0,
                                     settings->width - 1, settings->height - 1, 0,
                                     settings->cms, settings->cmt, settings->masks, settings->maskt,
                                     settings->shifts, settings->shiftt);
                    break;
            }
            break;
    }
    return gfx;
}


Gfx *func_81001F14(Gfx *gfx, ParticleTextureSettings26 *settings, s32 format, s32 tile, u32 frame) {
    void *texture = 0;
    ParticleTextureAnimation26 *animation;
    u32 index;

    animation = settings->animation;
    if ((animation != 0) && (animation->sequence != 0)) {
        if (animation->mode == 1) {
            if (frame >= animation->sequence->count) {
                index = animation->sequence->count - 1;
            } else {
                index = frame % animation->sequence->count;
            }
        } else {
            index = frame % animation->sequence->count;
        }
        texture = animation->sequence->textures[index];
    } else if ((settings->base != 0) && (settings->base->texture != 0)) {
        texture = settings->base->texture;
    }
    if (texture != 0) {
        gfx = func_8100124C(gfx, texture, settings->base->tile, format, tile);
        animation = settings->animation;
    }
    if ((animation != 0) && (animation->tile != 0)) {
        switch (tile) {
            case 0:
                func_810001D4(gfx++, animation->tile->values[0], animation->tile->values[1],
                              animation->tile->values[2], animation->tile->values[3],
                              animation->tile->values[4], animation->tile->values[5], frame);
                break;
            case 1:
                func_81000248(gfx++, animation->tile->values[0], animation->tile->values[1],
                              animation->tile->values[2], animation->tile->values[3],
                              animation->tile->values[4], animation->tile->values[5], frame);
                break;
        }
    }
    return gfx;
}

// PORT: D_8009491C is declared in 229E0.h

void func_810020E0(Gfx *gfx, ParticleCombineFields26 *values, s32 mode, u8 selector) {
    S1_unk_D_86002F58_004_000 *context; // PORT: the model part (was a flat N64 view: kind 0x1A, opacity 0x1D)

    gfx->words.w0 = ((((values->colorA0 & 15) << 20) | ((values->colorC0 & 31) << 15) |
                      ((values->alphaA0 & 7) << 12) | ((values->alphaC0 & 7) << 9) |
                      ((values->colorA1 & 15) << 5) | (values->colorC1 & 31)) & 0xFFFFFF) | 0xFC000000;
    if (mode == 1) {
        context = D_8009491C;
        if (context->modelId == 0xDB && selector == 4) {
            gfx->words.w1 = _SHIFTL(values->colorB0, 28, 4) | _SHIFTL(values->colorD0, 15, 3) |
                            _SHIFTL(values->alphaB0, 12, 3) | _SHIFTL(values->alphaD0, 9, 3) |
                            _SHIFTL(values->colorB1, 24, 4) | _SHIFTL(values->alphaA1, 21, 3) |
                            _SHIFTL(values->alphaC1, 18, 3) | _SHIFTL(values->colorD1, 6, 3) |
                            _SHIFTL(values->alphaB1, 3, 3) | _SHIFTL(values->alphaD1, 0, 3);
            return;
        }
        if (context->materialAlpha == 0xFF) {
            gfx->words.w1 = _SHIFTL(values->colorB0, 28, 4) | _SHIFTL(values->colorD0, 15, 3) |
                            _SHIFTL(values->alphaB0, 12, 3) | _SHIFTL(values->alphaD0, 9, 3) |
                            _SHIFTL(values->colorB1, 24, 4) | _SHIFTL(7, 21, 3) | _SHIFTL(7, 18, 3) |
                            _SHIFTL(values->colorD1, 6, 3) | _SHIFTL(7, 3, 3) | _SHIFTL(0, 0, 3);
            return;
        }
        gfx->words.w1 = _SHIFTL(values->colorB0, 28, 4) | _SHIFTL(values->colorD0, 15, 3) |
                        _SHIFTL(values->alphaB0, 12, 3) | _SHIFTL(values->alphaD0, 9, 3) |
                        _SHIFTL(values->colorB1, 24, 4) | _SHIFTL(0, 21, 3) | _SHIFTL(6, 18, 3) |
                        _SHIFTL(values->colorD1, 6, 3) | _SHIFTL(7, 3, 3) | _SHIFTL(7, 0, 3);
        return;
    }
    gfx->words.w1 = _SHIFTL(values->colorB0, 28, 4) | _SHIFTL(values->colorD0, 15, 3) |
                    _SHIFTL(values->alphaB0, 12, 3) | _SHIFTL(values->alphaD0, 9, 3) |
                    _SHIFTL(values->colorB1, 24, 4) | _SHIFTL(values->alphaA1, 21, 3) |
                    _SHIFTL(values->alphaC1, 18, 3) | _SHIFTL(values->colorD1, 6, 3) |
                    _SHIFTL(values->alphaB1, 3, 3) | _SHIFTL(values->alphaD1, 0, 3);
}

extern s32 Particle_HasFlags(u8 *, s32);
// PORT: arg0 is the decoded layer (its animation was read at N64 offset 4); arg2 the model part, whose animation
// (unk_040: unk_04 the curve, unk_08 the 16.16 frame) was a flat N64 view {pad[0x44]; flag; value}
s32 func_810023AC(DispatchLayer26 *arg0, u8 *arg1, S1_unk_D_86002F58_004_000 *arg2) {
    s32 result = 0;
    Func810023ACRangeA *range = (Func810023ACRangeA *)arg0->animation; // selector, mode
    if (range != NULL) {
        s16 denominator = range->second;
        s16 selector = range->first;
        if (denominator == 0) {
            if (arg1 != NULL && Particle_HasFlags(arg1, 0x100) != 0) {
                result = ((Func810023ACInputA *)arg1)->frame / selector;
            } else {
                result = ParticleGfx_GetFrameDivisor(selector);
            }
        } else if (arg2 != NULL && arg2->unk_040.unk_04 != NULL) {
            result = (arg2->unk_040.unk_08 >> 16) / selector;
        } else if (arg1 != NULL) {
            result = ((Func810023ACInputA *)arg1)->frame / selector;
        }
    }
    return result;
}


Gfx *func_810024E0(Gfx *address, void *layerData, s32 mode, u8 *explicitObject, u8 selector) { // PORT: the display list head is a pointer (was s32)
    S1_unk_D_86002F58_004_000 *context; // PORT: the model part (was a flat N64 view)
    Gfx *gfx;
    DispatchObject26 *object;
    DispatchLayer26 *secondary;
    u32 frame;
    DispatchLayer26 *primary;
    u8 alpha;

    context = NULL;
    layerData = Port_PdlDecodeLayers(layerData); // PORT: model data (big-endian, N64 addresses) into host views
    if (layerData == NULL) {
        return address;
    }
    primary = ((DispatchLayers26 *)layerData)->primary;
    secondary = ((DispatchLayers26 *)layerData)->secondary;
    gfx = address;
    object = NULL;
    frame = 0;
    if (explicitObject == NULL) { context = D_8009491C; }
    if (mode == 0) {
        if (explicitObject != NULL) { object = (DispatchObject26 *)explicitObject; }
        else { object = (DispatchObject26 *)((S1_GraphNode *)context)->unk_14; } // PORT: the part's callback data (was N64 0x14)
    }
    if (primary != NULL) {
        if (primary->color != NULL) {
            func_810020E0(gfx++, (ParticleCombineFields26 *)primary->color->combine, mode, selector); // PORT: no reuse of the s32 carrier
            if (primary->animation == NULL || primary->animation->track == NULL) {
                if (primary->color->prim != NULL) {
                    gDPPipeSync(gfx++);
                    if (mode == 2) {
                        gDPSetPrimColor(gfx++, 0, primary->color->prim->lod, primary->color->prim->r, primary->color->prim->g, primary->color->prim->b, primary->color->prim->a);
                    } else if (mode == 1) {
                        gDPSetPrimColor(gfx++, 0, context->materialAlpha, primary->color->prim->r, primary->color->prim->g, primary->color->prim->b, primary->color->prim->a);
                    } else if (object == NULL) {
                        if (context->materialAlpha < 255) {
                            gDPSetPrimColor(gfx++, 0, primary->color->prim->lod, primary->color->prim->r, primary->color->prim->g, primary->color->prim->b, context->materialAlpha);
                        } else {
                            gDPSetPrimColor(gfx++, 0, primary->color->prim->lod, primary->color->prim->r, primary->color->prim->g, primary->color->prim->b, primary->color->prim->a);
                        }
                    } else if (Particle_HasFlags((u8 *)object, 4)) {
                        if (Particle_HasFlags((u8 *)object, 0x10)) {
                            gDPSetPrimColor(gfx++, 0, primary->color->prim->lod, object->primR, object->primG, object->primB, object->primA);
                        } else {
                            gDPSetPrimColor(gfx++, 0, primary->color->prim->lod, object->primR, object->primG, object->primB, primary->color->prim->a);
                        }
                    } else if (Particle_HasFlags((u8 *)object, 0x10)) {
                        gDPSetPrimColor(gfx++, 0, primary->color->prim->lod, primary->color->prim->r, primary->color->prim->g, primary->color->prim->b, object->primA);
                    } else {
                        gDPSetPrimColor(gfx++, 0, primary->color->prim->lod, primary->color->prim->r, primary->color->prim->g, primary->color->prim->b, primary->color->prim->a);
                    }
                }
                if (primary->color->env != NULL) {
                    if (object == NULL) {
                        gDPSetEnvColor(gfx++, primary->color->env->r, primary->color->env->g, primary->color->env->b, primary->color->env->a);
                    } else if (Particle_HasFlags((u8 *)object, 8)) {
                        if (Particle_HasFlags((u8 *)object, 0x20)) {
                            gDPSetEnvColor(gfx++, object->envR, object->envG, object->envB, object->envA);
                        } else {
                            gDPSetEnvColor(gfx++, object->envR, object->envG, object->envB, primary->color->env->a);
                        }
                    } else if (Particle_HasFlags((u8 *)object, 0x20)) {
                        gDPSetEnvColor(gfx++, primary->color->env->r, primary->color->env->g, primary->color->env->b, object->envA);
                    } else {
                        gDPSetEnvColor(gfx++, primary->color->env->r, primary->color->env->g, primary->color->env->b, primary->color->env->a);
                    }
                }
            }
        }
        if (primary->geometry != NULL) {
            gSPSetGeometryMode(gfx++, primary->geometry->geometry);
            gSPTexture(gfx++, primary->geometry->s, primary->geometry->t, 0, 0, G_ON);
        }
        if (primary->animation != NULL) {
            DispatchTrack26 *track;
            s32 type;
            u32 index;
            u8 primBuffer[5];
            DispatchPrim26 *prim;
            frame = func_810023AC(primary, (u8 *)object, context);
            if (primary->animation->track != NULL) {
                track = primary->animation->track;
                type = track->type;
                if (primary->animation->mode == 1) {
                    if (frame >= track->count) { index = track->count - 1; }
                    else { index = frame % track->count; }
                } else { index = frame % track->count; }
                if (track->prim != NULL) {
                    if (type == 0) { prim = &track->prim[index]; }
                    else if (track->type == 1) { prim = (DispatchPrim26 *)func_8100072C(primBuffer, track, index); }
                    else if (track->type == 2) { prim = (DispatchPrim26 *)func_81000E54(primBuffer, (ParticleSplineFive26 *)track, index); }
                    gDPPipeSync(gfx++);
                    if (mode == 2) {
                        gDPSetPrimColor(gfx++, 0, prim->lod, prim->r, prim->g, prim->b, prim->a);
                    } else if (mode == 1) {
                        if (context->modelId == 0xDB) {
                            alpha = (context->materialAlpha * prim->a) / 255;
                            gDPSetPrimColor(gfx++, 0, alpha, prim->r, prim->g, prim->b, alpha);
                        } else {
                            gDPSetPrimColor(gfx++, 0, context->materialAlpha, prim->r, prim->g, prim->b, prim->a);
                        }
                    } else if (object == NULL) {
                        if (context->materialAlpha < 255) {
                            gDPSetPrimColor(gfx++, 0, prim->lod, prim->r, prim->g, prim->b, context->materialAlpha);
                        } else {
                            gDPSetPrimColor(gfx++, 0, prim->lod, prim->r, prim->g, prim->b, prim->a);
                        }
                    } else if (Particle_HasFlags((u8 *)object, 4)) {
                        if (Particle_HasFlags((u8 *)object, 0x10)) {
                            gDPSetPrimColor(gfx++, 0, prim->lod, object->primR, object->primG, object->primB, object->primA);
                        } else {
                            gDPSetPrimColor(gfx++, 0, prim->lod, object->primR, object->primG, object->primB, prim->a);
                        }
                    } else if (Particle_HasFlags((u8 *)object, 0x10)) {
                        if (Particle_HasFlags((u8 *)object, 0x40)) {
                            alpha = (object->primA * prim->a) / 255;
                            gDPSetPrimColor(gfx++, 0, prim->lod, prim->r, prim->g, prim->b, alpha);
                        } else {
                            gDPSetPrimColor(gfx++, 0, prim->lod, prim->r, prim->g, prim->b, object->primA);
                        }
                    } else {
                        gDPSetPrimColor(gfx++, 0, prim->lod, prim->r, prim->g, prim->b, prim->a);
                    }
                }
                if (track->env != NULL) {
                    u8 envBuffer[4];
                    Color_RGBA8 *env;
                    if (type == 0) { env = &track->env[index]; }
                    else if (track->type == 1) { env = (Color_RGBA8 *)func_81000894(envBuffer, track, index); }
                    else if (track->type == 2) { env = (Color_RGBA8 *)func_8100107C(envBuffer, (ParticleSplineColors26 *)track, index); }
                    if (object == NULL) {
                        gDPSetEnvColor(gfx++, env->r, env->g, env->b, env->a);
                    } else if (Particle_HasFlags((u8 *)object, 8)) {
                        if (Particle_HasFlags((u8 *)object, 0x20)) {
                            gDPSetEnvColor(gfx++, object->envR, object->envG, object->envB, object->envA);
                        } else {
                            gDPSetEnvColor(gfx++, object->envR, object->envG, object->envB, env->a);
                        }
                    } else if (Particle_HasFlags((u8 *)object, 0x20)) {
                        if (Particle_HasFlags((u8 *)object, 0x40)) {
                            alpha = (object->envA * env->a) / 255;
                            gDPSetEnvColor(gfx++, env->r, env->g, env->b, alpha);
                        } else {
                            gDPSetEnvColor(gfx++, env->r, env->g, env->b, object->envA);
                        }
                    } else {
                        gDPSetEnvColor(gfx++, env->r, env->g, env->b, env->a);
                    }
                }
            }
        }
        if (primary->base != NULL) {
            if (primary->base->texture != NULL && primary->geometry == NULL) {
                gSPTexture(gfx++, 0xFFFF, 0xFFFF, 0, 0, G_ON);
            }
            if (primary->base->unused4 == 0) { gDPSetTextureLUT(gfx++, G_TT_NONE); }
            else { gDPSetTextureLUT(gfx++, G_TT_RGBA16); }
        }
        gfx = func_81001F14(gfx, (ParticleTextureSettings26 *)((DispatchLayers26 *)layerData)->primary, 0, 0, frame);
    }
    if (secondary != NULL) {
        s32 tmem;
        tmem = 0;
        frame = func_810023AC(secondary, (u8 *)object, context);
        if (primary == NULL || primary->base == NULL || secondary->base == NULL) { // PORT: the N64 read address 0's bytes
            tmem = 0x100;
        } else if (primary->base->texture != secondary->base->texture) { tmem = 0x100; }
        gfx = func_81001F14(gfx, (ParticleTextureSettings26 *)((DispatchLayers26 *)layerData)->secondary, tmem, 1, frame);
    }
    return gfx;
}

extern Gfx *D_800D0510; // PORT: was s32
// PORT: the event-5 material callbacks take the host graph node (was a flat N64 view {pad[3]; unk_03; pad; unk_14}): the
// material record is the callback data, the selector byte unk_03.
void func_8100338C(s32 arg0, S1_GraphNode *state) {
    if (arg0 == 5) {
        D_800D0510 = func_810024E0(D_800D0510, state->unk_14, 0, 0, state->unk_03);
    }
}

void func_810033DC(s32 arg0, S1_GraphNode *state) {
    if (arg0 == 5) {
        S1_unk_D_86002F58_004_000 *global = D_8009491C; // PORT: typed (was byte 0x1C of a flat view)
        S1_GraphNode *temp = state;
        void *value = temp->unk_14;
        if (global->textureMode == 0) {
            D_800D0510 = func_810024E0(D_800D0510, value, 1, 0, temp->unk_03);
        }
    }
}

void func_8100343C(s32 arg0, S1_GraphNode *state) {
    if (arg0 == 5) {
        D_800D0510 = func_810024E0(D_800D0510, state->unk_14, 2, 0, state->unk_03);
    }
}

void func_8100348C(u8 *arg0, void *arg1) { // PORT: both are pointers (were s32)
    s32 value = 0;
    D_800D0510 = func_810024E0(D_800D0510, arg1, 0, arg0, value);
}

void func_810034C0(s32 arg0, S1_GraphNode *state) {
    if (arg0 == 5) {
        D_800D0510 = func_810024E0(D_800D0510, state->unk_14, 4, 0, state->unk_03);
    }
}

void func_81003510(s32 arg0) {
    // FAKE: uopt deletes a lone `if (arg0 == 5) {}`; the mixed signed/unsigned
    // literal spellings split the compares into two CSE classes (s32 singleton +
    // u32 pair) so the surviving branch reaches as1 as a pseudo `bne a0, 5`,
    // which it expands to `li at, 5; bne a0, at`.
    if (arg0 == 5 && arg0 == 5U && arg0 == 5U) {

    }
}
void func_81003524(s32 arg0, s32 arg1) { if (arg0 == 5) { arg1 = arg1; } }

// PORT: Gfx_AllocDisplayList is declared in port_types.h; D_80094920 (the type 0xE node) in 229E0.h
// Copies the vertices of the type 0xE node (D_80094920: its table2/count2, were N64 offsets 0x20/0x26) with their
// alpha scaled by the opacity of the object in the current part's callback data, and points segment 15 at the copy.
// PORT: the source vertices are model data (big-endian Vtx): the copy is written as host Vtx, which the display list
// translator takes as they are.
void func_8100352C(s32 event, void *node)
{
  s32 i;
  if (event == 5)
  {
    ParticleCopyShort26 locals;
    Vtx *allocated;
    const u8 *src;
    s32 bigEndian;
    GeoShadowContextNode *mesh = (GeoShadowContextNode *)D_80094920;
    locals.object = (ParticleOpacityCopy26 *)((S1_GraphNode *)D_8009491C)->unk_14; // PORT: was N64 0x14
    locals.source = (ParticleVertex26 *)mesh->table2;
    locals.count = mesh->count2;
    allocated = (Vtx *)Gfx_AllocDisplayList(locals.count * sizeof(Vtx));
    src = (const u8 *)locals.source;
    bigEndian = Port_VIsRaw(src) || Lift_IsRaw(src) || Lift_IsLifted(src);
    for (i = 0; i < locals.count; i++, src += 16)
    {
      Vtx_t *dst = &allocated[i].v;
      if (bigEndian) {
        dst->ob[0] = (s16)Port_ReadBE16(src + 0);
        dst->ob[1] = (s16)Port_ReadBE16(src + 2);
        dst->ob[2] = (s16)Port_ReadBE16(src + 4);
        dst->flag = Port_ReadBE16(src + 6);
        dst->tc[0] = (s16)Port_ReadBE16(src + 8);
        dst->tc[1] = (s16)Port_ReadBE16(src + 10);
      } else {
        memcpy(dst, src, 12);
      }
      dst->cn[0] = src[12];
      dst->cn[1] = src[13];
      dst->cn[2] = src[14];
      dst->cn[3] = (src[15] * locals.object->primA) / 255;
    }
    gSPSegment(D_800D0510++, 15, osVirtualToPhysical(allocated));
  }
}

// Geo callback for a directional light node: aims it from the current part's rotation (x - 0x1800, y -/+ 0x2000 by
// the track's mode) and colors it from the color track in the callback data at the frame counter's phase.
// PORT: the node is the light (SceneDirectionalLight: color 0x18, pitch 0x1C, yaw 0x1E; was a flat N64 view), the
// track is decoded from the model data, and the part's rotation is unk_01E (was a view {pad[0x1E]; x; y}).
void func_81003680(s32 event, SceneDirectionalLight *node) {
    u8 frame_padding[12]; /* Preserve the original 0x38-byte frame. */
    S1_unk_D_86002F58_004_000 *global;
    ParticleSettings26 *settings;
    u8 *color;
    u8 buffer[4];

    if (event == 2) {
        global = D_8009491C;
        sPdlArenaUsed = 0;
        settings = (ParticleSettings26 *)Port_PdlDecodeTrack(node->node.unk_14);
        if (settings == NULL || settings->period == 0) {
            return; // PORT: no track (the N64 would read address 0, or divide by 0)
        }
        event = ParticleGfx_GetFrameDivisor(1) % settings->period;
        if (settings->mode == 0) {
            node->pitch = global->unk_01E.x - 0x1800;
            node->yaw = global->unk_01E.y - 0x2000;
        } else {
            node->pitch = global->unk_01E.x - 0x1800;
            node->yaw = global->unk_01E.y + 0x2000;
        }
        color = func_81000894(buffer, settings, (u32)event);
        node->color.r = color[0];
        node->color.g = color[1];
        node->color.b = color[2];
    }
}

void func_81003750(u8 *arg0, s32 arg1) {}

void func_8100375C(u8 *arg0, s32 arg1) {}

// PORT: D_80128C5C is declared in variables.h (Color_RGBA8)
// PORT: Model_SetFogBlendColorAlt is declared in port_types.h, Vec3f_SetComponentsDuplicate in 229E0.h
// Geo callback on a model part's own node: sets its scale to D_80128C58 and its color to D_80128C5C.
// PORT: the node is the model part (S1_unk_D_86002F58_004_000: scale was N64 offset 0x30)
s32 func_81003768(s32 event, u8 *node) {
    if (event == 2) {
        S1_unk_D_86002F58_004_000 *part = (S1_unk_D_86002F58_004_000 *)node;
        Vec3f_SetComponentsDuplicate((Vec3f *)&part->unk_030, D_80128C58, D_80128C58, D_80128C58);
        Model_SetFogBlendColorAlt(node, D_80128C5C.r, D_80128C5C.g, D_80128C5C.b, D_80128C5C.a);
    }
    return 0;
}
