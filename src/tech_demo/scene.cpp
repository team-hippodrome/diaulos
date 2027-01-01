// Draws the tech demo (demo.h): what Port_DrawArena and the scene graph do in a battle, for two models and
// an arena, with nothing from the game.
#include <ultra64.h>
#include <port_compat.h>

#include "demo.h"

#include "arena.h"
#include "interp.h"
#include "mod_model.h"
#include "mods.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <vector>

namespace {

using V = std::array<float, 3>;
using M = std::array<std::array<float, 4>, 4>; // rows; a point is a row vector on the left, as on the console

constexpr float kNear = 20.0f, kFar = 6400.0f, kPi = 3.14159265f;

std::vector<Gfx> gList;
std::deque<Mtx> gMatrices; // (a deque: they stay where they are as it grows)

Gfx* Next() {
    return &gList.emplace_back();
}

Mtx* Fixed(const M& m) {
    int32_t v[16];
    for (int i = 0; i < 16; i++) v[i] = (int32_t)(m[i / 4][i % 4] * 65536.0f);
    uint32_t* const words = (uint32_t*)&gMatrices.emplace_back();
    for (int i = 0; i < 8; i++) { // the whole parts, then the fractions
        words[i] = ((uint32_t)v[i * 2] & 0xFFFF0000) | ((uint32_t)v[i * 2 + 1] >> 16);
        words[i + 8] = ((uint32_t)v[i * 2] << 16) | ((uint32_t)v[i * 2 + 1] & 0xFFFF);
    }
    return &gMatrices.back();
}

M Scaled(float x, float y, float z, const V& place) {
    return { { { x, 0, 0, 0 }, { 0, y, 0, 0 }, { 0, 0, z, 0 }, { place[0], place[1], place[2], 1 } } };
}

V Unit(V v) {
    const float length = std::max(std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]), 1e-6f);
    for (float& x : v) x /= length;
    return v;
}

V Cross(const V& a, const V& b) {
    return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
}

float Dot(const V& a, const V& b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

void SetLight(Light& light, int which, const V& toward) {
    static const unsigned char kOtherwise[3][3] = { { 255, 255, 255 }, { 120, 120, 120 }, { 100, 100, 100 } };
    unsigned char rgb[3];
    if (!Port_ArenaLight(which, rgb)) std::copy(kOtherwise[which], kOtherwise[which] + 3, rgb);
    light = {};
    for (int k = 0; k < 3; k++) {
        light.l.col[k] = light.l.colc[k] = rgb[k];
        light.l.dir[k] = (signed char)std::lround(toward[k] * 120);
    }
}

} // namespace

void* Port::DemoSceneList(const DemoScene& scene) {
    static Vp viewport;
    static Light lights[3];
    static uint16_t picture, depth; // (Fast3D tells the picture and its depth apart by their addresses, and writes to neither)
    const V eye = { scene.eye[0], scene.eye[1], scene.eye[2] }, up = { 0, 1, 0 };
    const V back = Unit({ eye[0] - scene.at[0], eye[1] - scene.at[1], eye[2] - scene.at[2] });
    const V right = Unit(Cross(up, back)), above = Cross(back, right);
    gList.clear();
    gMatrices.clear();
    Port_InterpBeginFrame(nullptr); // (counts the picture: the models' vertices are kept by it)

    viewport.vp.vscale[0] = viewport.vp.vtrans[0] = 160 * 4;
    viewport.vp.vscale[1] = viewport.vp.vtrans[1] = 120 * 4;
    viewport.vp.vscale[2] = viewport.vp.vtrans[2] = G_MAXZ / 2;
    gDPPipeSync(Next());
    gSPViewport(Next(), &viewport);
    gDPSetScissor(Next(), G_SC_NON_INTERLACE, 0, 0, 320, 240);
    gDPSetDepthImage(Next(), &depth);
    gDPSetCycleType(Next(), G_CYC_FILL);
    gDPSetRenderMode(Next(), G_RM_NOOP, G_RM_NOOP2);
    unsigned short backdrop = 1;
    Port_ArenaBackdrop(&backdrop);
    gDPSetColorImage(Next(), G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, &depth);
    gDPSetFillColor(Next(), GPACK_ZDZ(G_MAXFBZ, 0) << 16 | GPACK_ZDZ(G_MAXFBZ, 0));
    gDPFillRectangle(Next(), 0, 0, 319, 239);
    gDPPipeSync(Next());
    gDPSetColorImage(Next(), G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, &picture);
    gDPSetFillColor(Next(), (uint32_t)backdrop << 16 | backdrop);
    gDPFillRectangle(Next(), 0, 0, 319, 239);
    gDPPipeSync(Next());

    // the lights follow the camera, as in the game's arenas
    const auto toward = [&](float r, float u, float b) {
        return Unit({ right[0] * r + above[0] * u + back[0] * b, right[1] * r + above[1] * u + back[1] * b, right[2] * r + above[2] * u + back[2] * b });
    };
    SetLight(lights[0], 0, toward(-0.45f, 0.75f, 0.5f));
    SetLight(lights[1], 1, toward(0.8f, 0.1f, 0.5f));
    SetLight(lights[2], 2, { 0, 0, 0 });

    const float reach = 1.0f / std::tan(scene.fov * kPi / 360.0f);
    const M perspective = { { { reach * 3 / 4, 0, 0, 0 }, // (4:3: Fast3D shows more at the sides of a wider picture)
                              { 0, reach, 0, 0 },
                              { 0, 0, (kNear + kFar) / (kNear - kFar), -1 },
                              { 0, 0, 2 * kNear * kFar / (kNear - kFar), 0 } } };
    const M view = { { { right[0], above[0], back[0], 0 }, { right[1], above[1], back[1], 0 }, { right[2], above[2], back[2], 0 },
                       { -Dot(eye, right), -Dot(eye, above), -Dot(eye, back), 1 } } };
    Mtx* const perspectiveMatrix = Fixed(perspective);
    Mtx* const viewMatrix = Fixed(view);
    Mtx* const still = Fixed(Scaled(1, 1, 1, { 0, 0, 0 }));

    static struct Drawn {
        void* list;
        Mtx* matrix;
    } drawn[2];
    for (int i = 0; i < 2; i++) {
        const auto& f = scene.fighters[i];
        float scale = 1;
        Mods::PoseBetween(&drawn[i], *f.model, f.from, f.to, f.blend); // (`drawn` only names the two)
        drawn[i].list = Port_ModDraw(&scale);
        const float c = std::cos(f.turn * kPi / 180) * scale, s = std::sin(f.turn * kPi / 180) * scale;
        drawn[i].matrix = Fixed({ { { c, 0, -s, 0 }, { 0, scale, 0, 0 }, { s, 0, c, 0 }, { f.place[0], f.place[1], f.place[2], 1 } } });
    }

    const auto fighters = [&] {
        gSPNumLights(Next(), NUMLIGHTS_2);
        for (int i = 0; i < 3; i++) gSPLight(Next(), &lights[i], i + 1);
        gDPPipeSync(Next());
        gDPSetCycleType(Next(), G_CYC_2CYCLE);
        gDPSetTextureFilter(Next(), G_TF_BILERP);
        gDPSetPrimColor(Next(), 0, 255, 255, 255, 255, 255); // (255: solid)
        gSPClearGeometryMode(Next(), G_CULL_BOTH | G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
        gSPSetGeometryMode(Next(), G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH | G_LIGHTING | G_CULL_BACK);
        for (const Drawn& d : drawn) {
            if (d.list == nullptr) continue;
            gDPPipeSync(Next());
            gDPSetRenderMode(Next(), G_RM_PASS, G_RM_AA_ZB_OPA_SURF2); // (Port_ModDraw can leave another)
            gSPMatrix(Next(), d.matrix, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
            gSPDisplayList(Next(), (Gfx*)d.list);
        }
        gSPMatrix(Next(), still, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    };
    const auto stage = [&](Mtx* mirror, bool skyOnly) {
        gSPPerspNormalize(Next(), 0xFFFF);
        gSPMatrix(Next(), perspectiveMatrix, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
        gSPMatrix(Next(), viewMatrix, G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
        if (mirror != nullptr) gSPMatrix(Next(), mirror, G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
        float height = 0;
        Port_ArenaWater(&height);
        const float eyeY = mirror != nullptr ? 2 * height - eye[1] : eye[1];
        if (void* sky = Port_ArenaSkyList(scene.eye, scene.at, up.data(), scene.fov, 4.0f / 3.0f, mirror != nullptr)) { // stays around the eye
            gSPMatrix(Next(), Fixed(Scaled(1, 1, 1, { eye[0], eyeY, eye[2] })), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
            gSPDisplayList(Next(), (Gfx*)sky);
        }
        gSPMatrix(Next(), still, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        void* solid = skyOnly ? nullptr : Port_ArenaList(PORT_ARENA_SOLID);
        if (solid != nullptr) gSPDisplayList(Next(), (Gfx*)solid);
    };

    float height;
    const bool water = Port_ArenaWater(&height), surface = water && eye[1] > height;
    if (water) {
        gSPSetExtraGeometryMode(Next(), G_EX_INVERT_CULLING);
        stage(Fixed(Scaled(1, -1, 1, { 0, 2 * height, 0 })), !surface);
        if (surface) fighters();
        gSPClearExtraGeometryMode(Next(), G_EX_INVERT_CULLING);
    }
    stage(nullptr, false);
    if (surface) gSPDisplayList(Next(), (Gfx*)Port_ArenaWaterList(scene.eye, scene.frame));
    if (void* seeThrough = Port_ArenaList(PORT_ARENA_SEE_THROUGH)) gSPDisplayList(Next(), (Gfx*)seeThrough);
    fighters();
    gDPFullSync(Next());
    gSPEndDisplayList(Next());
    return gList.data();
}
