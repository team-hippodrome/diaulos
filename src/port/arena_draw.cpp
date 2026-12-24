// Display lists for an arena mod (arena.h): its sky, its solid and see-through meshes, and the water.
//
// The water is no mesh of the mod's: it is a level the engine draws, without an end. The battle's stage code draws the
// sky, the arena and both Pokémon a second time, mirrored at the water's height (Port_DrawArena, fragment79_379450.c);
// the surface made here goes over that picture. It lets more of the mirror image through the flatter one looks at it, and
// all of it at the horizon, so nothing shows where the surface's mesh ends short of the far plane.
#include <ultra64.h>
#include <port_compat.h>

#include "arena.h"
#include "interp.h"
#include "mod_model.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <vector>

using namespace Mods;

namespace {

static_assert(sizeof(Gfx) == 16 && sizeof(Vtx) == 16);

constexpr float kSkyDistance = 5000.0f; // the camera's far plane is at 6400
constexpr float kPi = 3.14159265f;

struct Built {
    std::shared_ptr<const Arena> arena;
    std::vector<std::unique_ptr<Vtx[]>> vertices;
    std::map<int, std::vector<Gfx>> lists;
    struct SkyMesh {
        const Vtx* vertices;
        size_t count;
        std::vector<Gfx> list;
    };
    std::vector<SkyMesh> sky;
    bool skyMade = false;
};
// The arena before stays until the next battle: a frame's list may be run again for the pictures in between (interp.cpp)
std::shared_ptr<Built> gBuilt, gBuiltBefore;

int Log2(int v) {
    int n = 0;
    while (v > 1) v >>= 1, n++;
    return n;
}

// tile 0 or 1; shift 15 doubles a coordinate, for textures too wide for 16 bits at 32 steps a texel
// `number` tells apart textures that start alike: Fast3D compares the first megabyte and the tile's palette number, which
// means nothing for these formats
void LoadTexture(std::vector<Gfx>& out, int tile, int fmt, int siz, int w, int h, const void* texels, int shiftS, int shiftT, int wrap, int number = 0) {
    const auto next = [&] { return &out.emplace_back(); };
    const int tmem = tile * 256, line = siz == G_IM_SIZ_32b ? (w * 2 + 7) >> 3 : (w + 7) >> 3;
    if (siz == G_IM_SIZ_32b) {
        gDPSetTextureImage(next(), G_IM_FMT_RGBA, G_IM_SIZ_32b, w, texels);
    } else {
        gDPSetTextureImage(next(), G_IM_FMT_I, G_IM_SIZ_8b, w, texels);
    }
    gDPSetTile(next(), fmt, siz, line, tmem, G_TX_LOADTILE, 0, G_TX_WRAP, 0, 0, G_TX_WRAP, 0, 0);
    gDPLoadSync(next());
    gDPLoadTile(next(), G_TX_LOADTILE, 0, 0, (w - 1) << 2, (h - 1) << 2);
    gDPPipeSync(next());
    gDPSetTile(next(), fmt, siz, line, tmem, tile, number & 15, wrap, Log2(h), shiftT, wrap, Log2(w), shiftS);
    gDPSetTileSize(next(), tile, 0, 0, (w - 1) << 2, (h - 1) << 2);
}

// Where the mesh's vertices are: no bones or clips in an arena, only the nodes' own places
std::vector<std::array<float, 3>> Place(const Model& model, const Mesh& mesh) {
    std::vector<std::array<float, 3>> out;
    for (const Vertex& v : mesh.vertices) {
        std::array<float, 3> p = { v.pos[0], v.pos[1], v.pos[2] };
        for (int n = mesh.node; n >= 0; n = model.nodes[n].parent) {
            const Transform& t = model.nodes[n].rest;
            for (int k = 0; k < 3; k++) p[k] *= t.s[k];
            const float* q = t.r; // p + 2w(q x p) + 2(q x (q x p))
            const float c[3] = { q[1] * p[2] - q[2] * p[1], q[2] * p[0] - q[0] * p[2], q[0] * p[1] - q[1] * p[0] };
            const float d[3] = { q[1] * c[2] - q[2] * c[1], q[2] * c[0] - q[0] * c[2], q[0] * c[1] - q[1] * c[0] };
            for (int k = 0; k < 3; k++) p[k] += 2 * (q[3] * c[k] + d[k]) + t.t[k];
        }
        for (float& x : p) x *= model.scale;
        out.push_back(p);
    }
    return out;
}

// Arena meshes are drawn in their own colours: a mod bakes its light into the texture or the vertex colours
const Vtx* AddMesh(Built& built, std::vector<Gfx>& out, const Mesh& mesh, bool sky) {
    const Model& model = *built.arena->model;
    const auto next = [&] { return &out.emplace_back(); };
    const Mods::Image* image = mesh.image >= 0 ? &model.images[mesh.image] : nullptr;
    const int shiftS = image != nullptr && image->width > 512 ? 15 : 0, shiftT = image != nullptr && image->height > 512 ? 15 : 0;
    const float perS = image != nullptr ? image->width * (shiftS ? 16.0f : 32.0f) : 0, perT = image != nullptr ? image->height * (shiftT ? 16.0f : 32.0f) : 0;
    const auto places = Place(model, mesh);
    Vtx* const vertices = built.vertices.emplace_back(new Vtx[mesh.drawn.size()]).get();
    for (const Mesh::Batch& batch : mesh.batches) {
        float shift[2] = { 1e9f, 1e9f }; // whole repeats, so that the coordinates fit
        for (uint32_t i = batch.first; i < batch.first + batch.count; i++)
            for (int k = 0; k < 2; k++) shift[k] = std::min(shift[k], std::floor(mesh.vertices[mesh.drawn[i]].uv[k] + 1e-4f));
        for (uint32_t i = batch.first; i < batch.first + batch.count; i++) {
            const Vertex& v = mesh.vertices[mesh.drawn[i]];
            std::array<float, 3> p = places[mesh.drawn[i]];
            if (sky) {
                const float length = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
                for (float& x : p) x *= kSkyDistance / std::max(length, 1e-6f);
            }
            Vtx& to = vertices[i];
            for (int k = 0; k < 3; k++) to.v.ob[k] = (short)std::lround(std::clamp(p[k], -32767.0f, 32767.0f));
            to.v.flag = 0;
            to.v.tc[0] = (short)std::clamp((v.uv[0] - shift[0]) * perS, -32767.0f, 32767.0f);
            to.v.tc[1] = (short)std::clamp((v.uv[1] - shift[1]) * perT, -32767.0f, 32767.0f);
            for (int k = 0; k < 4; k++) to.v.cn[k] = (unsigned char)std::lround(std::clamp(v.colour[k], 0.0f, 1.0f) * 255);
        }
    }
    gDPPipeSync(next());
    if (mesh.doubleSided || sky) {
        gSPClearGeometryMode(next(), G_CULL_BOTH);
    } else {
        gSPSetGeometryMode(next(), G_CULL_BACK);
    }
    if (image != nullptr) {
        gSPTexture(next(), 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
        LoadTexture(out, 0, G_IM_FMT_RGBA, G_IM_SIZ_32b, image->width, image->height, image->rgba.data(), shiftS, shiftT, sky ? G_TX_CLAMP : G_TX_WRAP, mesh.image); // (a sky's textures meet at their edges)
        gDPSetCombineLERP(next(), TEXEL0, 0, SHADE, 0, TEXEL0, 0, SHADE, 0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
    } else {
        gDPSetCombineMode(next(), G_CC_SHADE, G_CC_PASS2);
    }
    for (const Mesh::Batch& batch : mesh.batches) {
        __gSPVertex(next(), vertices + batch.first, batch.count, 0);
        __gSPDisplayList(next(), (Gfx*)&mesh.lists[batch.commands]);
    }
    return vertices;
}

void Begin(std::vector<Gfx>& out) {
    const auto next = [&] { return &out.emplace_back(); };
    gDPPipeSync(next());
    gDPSetCycleType(next(), G_CYC_2CYCLE);
    gDPSetTextureLUT(next(), G_TT_NONE);
    gDPSetTextureFilter(next(), G_TF_BILERP);
    gDPSetColorDither(next(), G_CD_DISABLE); // (its pattern shows on a clear sky)
    gDPSetAlphaDither(next(), G_AD_DISABLE);
    gSPClearGeometryMode(next(), G_LIGHTING | G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gSPSetGeometryMode(next(), G_SHADE | G_SHADING_SMOOTH);
}

// The battle's stage starts out with these (Geo_RenderRootNode, Geo_NodeModelRoot, Geo_NodeAmbientLight)
void End(std::vector<Gfx>& out) {
    const auto next = [&] { return &out.emplace_back(); };
    gDPPipeSync(next());
    gSPTexture(next(), 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetColorDither(next(), G_CD_MAGICSQ);
    gDPSetAlphaDither(next(), G_AD_PATTERN);
    gSPClearGeometryMode(next(), G_ZBUFFER | G_CULL_BOTH);
    gSPSetGeometryMode(next(), G_LIGHTING | G_CULL_BACK);
    gSPEndDisplayList(next());
}

Built* Current() {
    const auto arena = CurrentArena();
    if (arena == nullptr) return nullptr;
    if (gBuilt == nullptr || gBuilt->arena != arena) {
        gBuiltBefore = gBuilt;
        gBuilt = std::make_shared<Built>();
        gBuilt->arena = arena;
    }
    return gBuilt.get();
}

int SkyNode(const Arena& arena) {
    return arena.sky.empty() ? -1 : arena.model->FindNode(arena.sky);
}

bool InSky(const Model& model, const Mesh& mesh, int sky) {
    if (sky < 0) return false;
    for (int n = mesh.node; n >= 0; n = model.nodes[n].parent)
        if (n == sky) return true;
    return false;
}

// ---- the water ----

constexpr int kRipple = 128;          // texels a side
constexpr float kRippleSize = 420.0f; // the game's units a texture covers
constexpr int kRings = 28, kSlices = 48, kPatchRings = 7, kPatchSlices = 6;
constexpr int kPatches = (kRings / kPatchRings) * (kSlices / kPatchSlices), kPatchVertices = (kPatchRings + 1) * (kPatchSlices + 1);
constexpr int kKept = 16; // surfaces kept: two cameras a frame, and frames whose list may be run again

// A wavy pattern that repeats: many small waves in all directions, brighter where they add up to a crest
const std::vector<uint8_t>& Ripples(int which) {
    static std::vector<uint8_t> made[2];
    auto& out = made[which];
    if (!out.empty()) return out;
    struct Wave {
        int x, y;
        float phase, height;
    };
    std::vector<Wave> waves;
    uint32_t seed = 0x2545F491u + (uint32_t)which * 7919u;
    const auto random = [&seed] { return seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5, (float)(seed >> 8) / 16777216.0f; };
    while (waves.size() < 40) {
        const int x = (int)(random() * 19) - 9, y = (int)(random() * 19) - 9;
        const float length = std::sqrt((float)(x * x + y * y));
        const float phase = random() * 2 * kPi;
        if (length < 2.5f || length > 9.0f) continue;
        waves.push_back({ x, y, phase, 1.0f / length });
    }
    std::vector<float> level(kRipple * kRipple);
    float top = 0;
    for (int y = 0; y < kRipple; y++)
        for (int x = 0; x < kRipple; x++) {
            float sum = 0;
            for (const Wave& w : waves) sum += w.height * std::sin(2 * kPi * (w.x * x + w.y * y) / kRipple + w.phase);
            level[y * kRipple + x] = sum;
            top = std::max(top, std::fabs(sum));
        }
    for (float v : level) {
        const float ridge = 1.0f - std::min(std::fabs(v / top) * 1.8f, 1.0f); // (a line where the slope turns)
        out.push_back((uint8_t)std::lround(255 * ridge));
    }
    return out;
}

// G_RM_AA_ZB_XLU_SURF2 without FORCE_BL: with it Fast3D rounds alpha and picture to the console's 32 levels, and the
// water's slow change of alpha would show as rings
constexpr uint32_t kSmoothBlend = (G_RM_AA_ZB_XLU_SURF2) & ~FORCE_BL;

float RingRadius(int ring) { // from the middle of the arena out: 25 units a ring at first, then ever wider
    const float t = (float)ring / kRings;
    return 700.0f * t + 5300.0f * t * t * t * t;
}

const std::vector<Gfx>& PatchTriangles() {
    static const std::vector<Gfx> list = [] {
        std::vector<Gfx> out;
        for (int r = 0; r < kPatchRings; r++)
            for (int s = 0; s < kPatchSlices; s++) {
                const int a = r * (kPatchSlices + 1) + s, b = a + kPatchSlices + 1;
                gSP2Triangles(&out.emplace_back(), a, b, a + 1, 0, a + 1, b, b + 1, 0);
            }
        gSPEndDisplayList(&out.emplace_back());
        return out;
    }();
    return list;
}

} // namespace

extern "C" void* Port_ArenaList(int part) {
    Built* const built = Current();
    if (built == nullptr) return nullptr;
    auto [at, fresh] = built->lists.try_emplace(part);
    std::vector<Gfx>& out = at->second;
    if (fresh) {
        const Model& model = *built->arena->model;
        const int sky = SkyNode(*built->arena);
        for (const Mesh& mesh : model.meshes) {
            if (InSky(model, mesh, sky) || mesh.seeThrough != (part == PORT_ARENA_SEE_THROUGH)) continue;
            if (out.empty()) {
                Begin(out);
                gSPSetGeometryMode(&out.emplace_back(), G_ZBUFFER);
                Gfx* g = &out.emplace_back();
                if (part == PORT_ARENA_SOLID) {
                    gDPSetRenderMode(g, G_RM_PASS, G_RM_AA_ZB_OPA_SURF2);
                } else {
                    gDPSetRenderMode(g, G_RM_PASS, G_RM_AA_ZB_XLU_SURF2);
                }
            }
            AddMesh(*built, out, mesh, false);
        }
        if (!out.empty()) End(out);
    }
    return out.empty() ? nullptr : out.data();
}

// Only the parts in view: Fast3D reads a texture through each time it is used, and a sky's are large
extern "C" void* Port_ArenaSkyList(const float eye[3], const float at[3], const float up[3], float fovy, float aspect, int mirrored) {
    Built* const built = Current();
    if (built == nullptr) return nullptr;
    if (!built->skyMade) {
        built->skyMade = true;
        const Model& model = *built->arena->model;
        const int sky = SkyNode(*built->arena);
        for (const Mesh& mesh : model.meshes) {
            if (!InSky(model, mesh, sky)) continue;
            auto& made = built->sky.emplace_back();
            made.vertices = AddMesh(*built, made.list, mesh, true);
            made.count = mesh.drawn.size();
            gSPEndDisplayList(&made.list.emplace_back());
        }
    }
    if (built->sky.empty()) return nullptr;
    using V = std::array<float, 3>;
    const auto cross = [](const V& a, const V& b) { return V{ a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] }; };
    const auto unit = [](V v) {
        const float length = std::max(std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]), 1e-6f);
        for (float& x : v) x /= length;
        return v;
    };
    const V ahead = unit({ at[0] - eye[0], at[1] - eye[1], at[2] - eye[2] });
    const V right = unit(cross(ahead, { up[0], up[1], up[2] })), above = cross(right, ahead);
    // room for a 21:9 window, and for the pictures in between two frames, whose cameras are up to a frame's turn away
    const float high = std::tan(fovy * kPi / 360.0f) * 1.3f, wide = high * aspect * 1.8f;
    static std::vector<Gfx> kept[32]; // (as the water's surfaces, twice a camera)
    static unsigned turn = 0;
    std::vector<Gfx>& out = kept[turn++ % 32];
    out.clear();
    Begin(out);
    gDPSetRenderMode(&out.emplace_back(), G_RM_PASS, G_RM_OPA_SURF2);
    for (auto& mesh : built->sky) {
        bool outside[4] = { true, true, true, true };
        for (size_t i = 0; i < mesh.count; i++) {
            const short* p = mesh.vertices[i].v.ob;
            const float y = mirrored ? -p[1] : p[1];
            const auto along = [&](const V& axis) { return p[0] * axis[0] + y * axis[1] + p[2] * axis[2]; };
            const float x = along(right), v = along(above), z = along(ahead);
            outside[0] &= x > wide * z, outside[1] &= -x > wide * z, outside[2] &= v > high * z, outside[3] &= -v > high * z;
        }
        if (outside[0] || outside[1] || outside[2] || outside[3]) continue;
        gSPDisplayList(&out.emplace_back(), mesh.list.data());
    }
    End(out);
    return out.data();
}

extern "C" int Port_ArenaWater(float* height) {
    const auto arena = CurrentArena();
    if (arena == nullptr || !arena->water.on) return 0;
    *height = arena->water.height;
    return 1;
}

extern "C" void* Port_ArenaWaterList(const float eye[3], unsigned int frame) {
    const auto arena = CurrentArena();
    if (arena == nullptr || !arena->water.on) return nullptr;
    const auto& water = arena->water;
    struct Surface {
        std::vector<Gfx> list;
        Vtx tint[kPatches * kPatchVertices], ripple[kPatches * kPatchVertices];
    };
    static std::unique_ptr<Surface> kept[kKept];
    static unsigned turn = 0;
    auto& surface = kept[turn++ % kKept];
    if (surface == nullptr) surface = std::make_unique<Surface>();
    const float above = std::max(eye[1] - water.height, 1.0f);
    int n = 0;
    for (int ring = 0; ring < kRings; ring += kPatchRings)
        for (int slice = 0; slice < kSlices; slice += kPatchSlices)
            for (int r = ring; r <= ring + kPatchRings; r++)
                for (int s = slice; s <= slice + kPatchSlices; s++, n++) {
                    const float radius = RingRadius(r), angle = 2 * kPi * (s % kSlices) / kSlices;
                    const float x = radius * std::cos(angle), z = radius * std::sin(angle);
                    const float away = std::hypot(x - eye[0], z - eye[2]);
                    const float down = above / std::hypot(away, above); // 0 at the horizon, 1 straight below
                    const float mirror = water.reflection + (1 - water.reflection) * std::pow(1 - down, 3.0f);
                    const float edge = std::clamp((5800.0f - radius) / 2500.0f, 0.0f, 1.0f);
                    // the ripples are gone before they get finer than the picture
                    const float near = std::clamp((down - 0.035f) / 0.20f, 0.0f, 1.0f);
                    Vtx v{};
                    v.v.ob[0] = (short)std::lround(x), v.v.ob[2] = (short)std::lround(z);
                    v.v.tc[0] = (short)std::lround(x * (kRipple * 16.0f / kRippleSize));
                    v.v.tc[1] = (short)std::lround(z * (kRipple * 16.0f / kRippleSize));
                    v.v.cn[0] = v.v.cn[1] = v.v.cn[2] = 255;
                    v.v.cn[3] = (unsigned char)std::lround(255 * (1 - mirror) * edge);
                    surface->tint[n] = v;
                    v.v.cn[3] = (unsigned char)std::lround(255 * near * water.ripples);
                    surface->ripple[n] = v;
                }
    std::vector<Gfx>& out = surface->list;
    out.clear();
    out.reserve(256);
    const auto next = [&] { return &out.emplace_back(); };
    const auto draw = [&](const Vtx* vertices) {
        for (int p = 0; p < kPatches; p++) {
            __gSPVertex(next(), vertices + p * kPatchVertices, kPatchVertices, 0);
            __gSPDisplayList(next(), (Gfx*)PatchTriangles().data());
        }
    };
    Begin(out);
    gSPClearGeometryMode(next(), G_CULL_BOTH);
    gSPSetGeometryMode(next(), G_ZBUFFER);
    // the water's own colour, over the mirror image. The last draw writes depth, so what is below the surface stays
    // below; not an earlier one, since a see-through draw needs to be nearer than the depth that is there
    gSPTexture(next(), 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetPrimColor(next(), 0, 0, water.colour[0], water.colour[1], water.colour[2], 255);
    gDPSetCombineLERP(next(), 0, 0, 0, PRIMITIVE, 0, 0, 0, SHADE, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
    gDPSetRenderMode(next(), G_RM_PASS, water.ripples > 0 ? kSmoothBlend : kSmoothBlend | Z_UPD);
    draw(surface->tint);
    // the ripples: two patterns drifting apart, a light line where both have a crest and a dark one beside it
    if (water.ripples > 0) {
        gDPPipeSync(next());
        gSPTexture(next(), 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
        for (int i = 0; i < 2; i++) LoadTexture(out, i, G_IM_FMT_I, G_IM_SIZ_8b, kRipple, kRipple, Ripples(i).data(), 15, 15, G_TX_WRAP);
        gDPSetCombineLERP(next(), 0, 0, 0, PRIMITIVE, TEXEL0, 0, TEXEL1, 0, 0, 0, 0, COMBINED, COMBINED, 0, SHADE, 0);
        const int drift[2][2] = { { (int)(frame * 2 / 3), (int)(frame / 3) }, { -(int)(frame / 2), (int)(frame * 3 / 5) } }; // quarter texels
        for (int pass = 0; pass < 2; pass++) {
            gDPPipeSync(next());
            gDPSetRenderMode(next(), G_RM_PASS, pass == 0 ? kSmoothBlend : kSmoothBlend | Z_UPD);
            for (int i = 0; i < 2; i++) {
                const int s = (drift[i][0] + pass * 9) & (kRipple * 4 - 1), t = (drift[i][1] + pass * 9) & (kRipple * 4 - 1);
                gDPSetTileSize(next(), i, s, t, s + ((kRipple - 1) << 2), t + ((kRipple - 1) << 2));
            }
            if (pass == 0) {
                gDPSetPrimColor(next(), 0, 0, 255, 255, 255, 255);
            } else {
                gDPSetPrimColor(next(), 0, 0, water.colour[0] / 2, water.colour[1] / 2, water.colour[2] / 2, 255);
            }
            draw(surface->ripple);
        }
    }
    End(out);
    return out.data();
}
