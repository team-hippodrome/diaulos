// Draws a mod's model (mod_model.h) in place of a Pokémon's own. The game walks the basis's parts with their drawing off
// (Geo_NodeModelPart, 39C70.c); here the clip's frame poses the bones, the skin follows them on the CPU, and the result
// is an ordinary display list with the game's lights, fog and fades on it.
#include <ultra64.h>
#include <port_compat.h>

#include "interp.h"
#include "mod_model.h"
#include "mods.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <unordered_map>

namespace Mods {
namespace {

static_assert(sizeof(Gfx) == 16 && sizeof(Vtx) == 16);

constexpr float kFine = 32.0f;   // vertices are whole numbers: this many to a unit of the game's
constexpr int kFadeFrames = 6;   // from one clip's pose to the next one's
constexpr int kFrameSlots = 6;   // drawn frames whose vertices are kept (a frame's list may be run again: interp.cpp)

Affine Matrix(const Transform& t) {
    const float *q = t.r, *s = t.s;
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    return { (1 - 2 * (y * y + z * z)) * s[0], 2 * (x * y - z * w) * s[1], 2 * (x * z + y * w) * s[2], t.t[0],
             2 * (x * y + z * w) * s[0], (1 - 2 * (x * x + z * z)) * s[1], 2 * (y * z - x * w) * s[2], t.t[1],
             2 * (x * z - y * w) * s[0], 2 * (y * z + x * w) * s[1], (1 - 2 * (x * x + y * y)) * s[2], t.t[2] };
}

Affine operator*(const Affine& a, const Affine& b) {
    Affine m;
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            m[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + (c == 3 ? a[r * 4 + 3] : 0);
    return m;
}

std::vector<Affine> Worlds(const Model& model, const Transform* pose) {
    std::vector<Affine> out(model.nodes.size());
    for (size_t i = 0; i < out.size(); i++) {
        const Affine own = Matrix(pose[i]);
        out[i] = model.nodes[i].parent < 0 ? own : out[model.nodes[i].parent] * own;
    }
    return out;
}

Transform Between(const Transform& a, const Transform& b, float t) {
    Transform m;
    float dot = 0, length = 0;
    for (int k = 0; k < 4; k++) dot += a.r[k] * b.r[k];
    for (int k = 0; k < 4; k++) {
        m.r[k] = a.r[k] * (1 - t) + b.r[k] * (dot < 0 ? -t : t);
        length += m.r[k] * m.r[k];
    }
    length = std::sqrt(std::max(length, 1e-12f));
    for (float& r : m.r) r /= length;
    for (int k = 0; k < 3; k++) m.t[k] = a.t[k] + (b.t[k] - a.t[k]) * t, m.s[k] = a.s[k] + (b.s[k] - a.s[k]) * t;
    return m;
}

const Transform* Sample(const Model& model, int clip, int frame) {
    const Clip& c = model.clips[std::clamp(clip, 0, (int)model.clips.size() - 1)];
    return &c.samples[model.nodes.size() * std::clamp(frame, 0, c.frames - 1)];
}

bool Seen(const Mesh& mesh, int clip, int frame) {
    const auto in = [&](const auto& when) {
        return std::any_of(when.begin(), when.end(), [&](const auto& w) { return w.first == clip && frame >= w.second[0] && frame <= w.second[1]; });
    };
    return (mesh.shown.empty() || in(mesh.shown)) && !in(mesh.hidden);
}

// The skin: each vertex in the game's units
void Skin(const Model& model, const Mesh& mesh, const std::vector<Affine>& worlds, std::vector<std::array<float, 6>>& out) {
    std::vector<Affine> bones;
    if (mesh.skinned) {
        for (size_t j = 0; j < model.joints.size(); j++) bones.push_back(worlds[model.joints[j]] * model.inverse[j]);
    }
    out.resize(mesh.vertices.size());
    for (size_t i = 0; i < out.size(); i++) {
        const Vertex& v = mesh.vertices[i];
        Affine m{};
        if (mesh.skinned) {
            for (int k = 0; k < 4; k++) {
                if (v.weight[k] == 0) continue;
                const Affine& b = bones[v.joint[k]];
                for (int e = 0; e < 12; e++) m[e] += b[e] * v.weight[k];
            }
        } else {
            m = worlds[mesh.node];
        }
        float length = 0;
        for (int r = 0; r < 3; r++) {
            const float* row = &m[r * 4];
            out[i][r] = (row[0] * v.pos[0] + row[1] * v.pos[1] + row[2] * v.pos[2] + row[3]) * model.scale + (r == 1 ? model.hover : 0);
            out[i][3 + r] = row[0] * v.normal[0] + row[1] * v.normal[1] + row[2] * v.normal[2];
            length += out[i][3 + r] * out[i][3 + r];
        }
        length = std::sqrt(std::max(length, 1e-12f));
        for (int r = 3; r < 6; r++) out[i][r] /= length;
    }
}

// ---- memory for the vertices and commands of the last drawn frames ----

struct FrameMemory {
    uint64_t frame = ~0ull;
    std::vector<std::unique_ptr<uint8_t[]>> blocks;
    size_t block = 0, used = 0;
} gMemory[kFrameSlots];

void* Allocate(size_t size) {
    constexpr size_t kBlock = 4u << 20;
    if (size > kBlock) return nullptr;
    const uint64_t frame = Port_InterpFramesBuilt();
    FrameMemory& m = gMemory[frame % kFrameSlots];
    if (m.frame != frame) m.frame = frame, m.block = m.used = 0;
    size = (size + 15) & ~(size_t)15;
    if (m.used + size > kBlock) m.block++, m.used = 0;
    if (m.block >= m.blocks.size()) m.blocks.push_back(std::make_unique<uint8_t[]>(kBlock));
    void* p = m.blocks[m.block].get() + m.used;
    m.used += size;
    return p;
}

// ---- the pose of the object being drawn ----

struct Shown {
    const Model* model = nullptr;
    int clip = -1, frame = 0;
    uint64_t built = 0, changed = 0;       // drawn frames: the last one it was in, and when its clip changed
    std::vector<Transform> pose, from;     // as last drawn, and as the clip before left it
    std::vector<Affine> worlds;
};
std::unordered_map<const void*, Shown> gShown;
const void* gObject = nullptr;

Shown* Current() {
    const auto it = gShown.find(gObject);
    return it != gShown.end() ? &it->second : nullptr;
}

int Log2(int v) {
    int n = 0;
    while (v > 1) v >>= 1, n++;
    return n;
}

} // namespace

std::array<float, 3> NodePlace(const Model& model, int clip, int frame, int node) {
    const Affine m = Worlds(model, Sample(model, clip, frame))[node];
    return { m[3] * model.scale, m[7] * model.scale + model.hover, m[11] * model.scale };
}

void Bounds(const Model& model, int clip, int frame, float low[3], float high[3]) {
    const std::vector<Affine> worlds = Worlds(model, Sample(model, clip, frame));
    for (int k = 0; k < 3; k++) low[k] = 1e9f, high[k] = -1e9f;
    std::vector<std::array<float, 6>> skin;
    for (const Mesh& mesh : model.meshes) {
        if (!Seen(mesh, clip, frame)) continue;
        Skin(model, mesh, worlds, skin);
        for (auto& v : skin)
            for (int k = 0; k < 3; k++) low[k] = std::min(low[k], v[k]), high[k] = std::max(high[k], v[k]);
    }
}

void PoseBetween(const void* object, const Model& model, Moment from, Moment to, float t) {
    const auto pose = [&](const Moment& m, size_t node) {
        const int frames = model.clips[m.clip].frames, frame = (int)m.frame;
        const int next = model.loops[m.clip] ? (frame + 1) % frames : frame + 1;
        return Between(Sample(model, m.clip, frame)[node], Sample(model, m.clip, next)[node], m.frame - (float)frame);
    };
    Shown& s = gShown[object];
    s.pose.resize(model.nodes.size());
    for (size_t i = 0; i < s.pose.size(); i++) s.pose[i] = t >= 1 ? pose(to, i) : Between(pose(from, i), pose(to, i), t);
    s.from.clear();
    s.worlds = Worlds(model, s.pose.data());
    s.model = &model, s.clip = to.clip, s.frame = (int)to.frame, s.built = Port_InterpFramesBuilt();
    gObject = object;
}

void* DrawEffect(const void* object, const Model& model, int frame, const float place[3], float yaw, float scale, void* before, float* unit) {
    std::vector<Affine> worlds;
    if (model.clips.empty()) {
        std::vector<Transform> rest;
        for (const Node& node : model.nodes) rest.push_back(node.rest);
        worlds = Worlds(model, rest.data());
    } else {
        worlds = Worlds(model, Sample(model, 0, frame));
    }
    size_t commands = 16;
    for (const Mesh& mesh : model.meshes) commands += 24 + mesh.batches.size() * 2;
    Gfx* const list = (Gfx*)Allocate(commands * sizeof(Gfx));
    if (list == nullptr) return nullptr;
    Gfx* g = list;
    if (before != nullptr) gSPDisplayList(g++, (Gfx*)before);
    gDPPipeSync(g++);
    gDPSetCycleType(g++, G_CYC_2CYCLE);
    gDPSetTextureLUT(g++, G_TT_NONE);
    gDPSetTextureFilter(g++, G_TF_BILERP);
    gSPClearGeometryMode(g++, G_LIGHTING | G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_CULL_BOTH);
    gSPSetGeometryMode(g++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    static std::vector<std::array<float, 6>> skin; // (the game's thread only)
    const float c = std::cos(yaw), s = std::sin(yaw);
    for (int through = 0; through < 2; through++) { // what one sees through comes last
        for (size_t m = 0; m < model.meshes.size(); m++) {
            const Mesh& mesh = model.meshes[m];
            if ((mesh.seeThrough && !mesh.cutOut) != (through == 1)) continue;
            const Affine& w = worlds[mesh.node];
            if (!mesh.skinned && w[0] * w[0] + w[4] * w[4] + w[8] * w[8] < 1e-4f) continue; // (shrunk away: how a clip hides a part)
            Vtx* const vertices = (Vtx*)Allocate(mesh.drawn.size() * sizeof(Vtx));
            if (vertices == nullptr) continue;
            Skin(model, mesh, worlds, skin);
            const Mods::Image* image = mesh.image >= 0 ? &model.images[mesh.image] : nullptr;
            const int shiftS = image != nullptr && image->width > 512 ? 15 : 0, shiftT = image != nullptr && image->height > 512 ? 15 : 0;
            const float perS = image != nullptr ? image->width * (shiftS ? 16.0f : 32.0f) : 0, perT = image != nullptr ? image->height * (shiftT ? 16.0f : 32.0f) : 0;
            for (size_t i = 0; i < mesh.drawn.size(); i++) {
                const auto& v = skin[mesh.drawn[i]];
                const Vertex& own = mesh.vertices[mesh.drawn[i]];
                const float at[3] = { place[0] + (v[0] * c + v[2] * s) * scale, place[1] + v[1] * scale, place[2] + (v[2] * c - v[0] * s) * scale };
                const float light = mesh.unlit ? 1.0f : std::min(1.0f, 0.5f + 0.6f * std::max(0.0f, 0.36f * v[3] + 0.8f * v[4] + 0.48f * v[5]));
                Vtx& to = vertices[i];
                for (int k = 0; k < 3; k++) to.v.ob[k] = (short)std::lround(std::clamp(at[k] * kFine, -32767.0f, 32767.0f));
                to.v.flag = 0;
                to.v.tc[0] = (short)std::clamp(own.uv[0] * perS, -32767.0f, 32767.0f);
                to.v.tc[1] = (short)std::clamp(own.uv[1] * perT, -32767.0f, 32767.0f);
                for (int k = 0; k < 4; k++) to.v.cn[k] = (unsigned char)std::lround(std::clamp(own.colour[k] * (k < 3 ? light : 1.0f), 0.0f, 1.0f) * 255);
            }
            Port_InterpMorph(object, (unsigned)m, vertices, (int)mesh.drawn.size());
            gDPPipeSync(g++);
            if (mesh.doubleSided) {
                gSPClearGeometryMode(g++, G_CULL_BOTH);
            } else {
                gSPSetGeometryMode(g++, G_CULL_BACK);
            }
            if (through) {
                gDPSetRenderMode(g++, G_RM_PASS, G_RM_AA_ZB_XLU_SURF2);
            } else if (mesh.cutOut) {
                gDPSetRenderMode(g++, G_RM_PASS, G_RM_AA_ZB_TEX_EDGE2);
            } else {
                gDPSetRenderMode(g++, G_RM_PASS, G_RM_AA_ZB_OPA_SURF2);
            }
            if (image == nullptr) {
                gDPSetCombineMode(g++, G_CC_SHADE, G_CC_PASS2);
            } else {
                gSPTexture(g++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
                gDPSetTextureImage(g++, G_IM_FMT_RGBA, G_IM_SIZ_32b, image->width, Mods::TextureOf(*image));
                const int line = (image->width * 2 + 7) >> 3;
                gDPSetTile(g++, G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_LOADTILE, 0, G_TX_WRAP, 0, 0, G_TX_WRAP, 0, 0);
                gDPLoadSync(g++);
                gDPLoadTile(g++, G_TX_LOADTILE, 0, 0, (image->width - 1) << 2, (image->height - 1) << 2);
                gDPPipeSync(g++);
                gDPSetTile(g++, G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_RENDERTILE, 0, G_TX_WRAP, Log2(image->height), shiftT, G_TX_WRAP, Log2(image->width), shiftS);
                gDPSetTileSize(g++, G_TX_RENDERTILE, 0, 0, (image->width - 1) << 2, (image->height - 1) << 2);
                gDPSetCombineLERP(g++, TEXEL0, 0, SHADE, 0, TEXEL0, 0, SHADE, 0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
            }
            for (const Mesh::Batch& batch : mesh.batches) {
                __gSPVertex(g++, vertices + batch.first, batch.count, 0);
                __gSPDisplayList(g++, (Gfx*)&mesh.lists[batch.commands]);
            }
        }
    }
    gDPPipeSync(g++);
    gSPEndDisplayList(g++);
    *unit = 1.0f / kFine;
    return list;
}

} // namespace Mods

using namespace Mods;

extern "C" int Port_ModPose(const void* object, int species, int clip, int frame) {
    gObject = nullptr;
    const Model* model = ModelOf(species);
    if (model == nullptr) return 0;
    const uint64_t now = Port_InterpFramesBuilt();
    if (gShown.size() > 64) { // (objects of battles gone by)
        for (auto it = gShown.begin(); it != gShown.end();) it = now - it->second.built > 600 ? gShown.erase(it) : std::next(it);
    }
    Shown& s = gShown[object];
    const bool known = s.model == model && now - s.built <= 8;
    gObject = object;
    clip = std::clamp(clip, 0, (int)model->clips.size() - 1);
    frame = std::clamp(frame, 0, model->clips[clip].frames - 1);
    if (known && s.built == now && s.clip == clip && s.frame == frame) return 1;
    if (!known) {
        s.from.clear();
    } else if (s.clip != clip) {
        s.from = s.pose;
        s.changed = now;
    }
    const Transform* sample = Sample(*model, clip, frame);
    s.pose.assign(sample, sample + model->nodes.size());
    if (!s.from.empty()) {
        const float t = (float)(now - s.changed + 1) / kFadeFrames;
        if (t >= 1) {
            s.from.clear();
        } else {
            const float eased = t * t * (3 - 2 * t);
            for (size_t i = 0; i < s.pose.size(); i++) s.pose[i] = Between(s.from[i], s.pose[i], eased);
        }
    }
    s.worlds = Worlds(*model, s.pose.data());
    s.model = model, s.clip = clip, s.frame = frame, s.built = now;
    return 1;
}

extern "C" int Port_ModAnchor(int index, int* id, float* position) {
    const Shown* s = Current();
    if (s == nullptr || index >= (int)s->model->anchors.size()) return 0;
    const auto [anchor, node] = s->model->anchors[index];
    *id = anchor;
    for (int k = 0; k < 3; k++) position[k] = s->worlds[node][k * 4 + 3] * s->model->scale + (k == 1 ? s->model->hover : 0);
    return 1;
}

extern "C" void* Port_ModDraw(float* scale) {
    const Shown* s = Current();
    if (s == nullptr) return nullptr;
    const Model& model = *s->model;
    size_t commands = 2;
    for (const Mesh& mesh : model.meshes) commands += 16 + mesh.batches.size() * 2;
    Gfx* const list = (Gfx*)Allocate(commands * sizeof(Gfx));
    Gfx* g = list;
    static std::vector<std::array<float, 6>> skin; // (the game's thread only)
    for (size_t m = 0; m < model.meshes.size() && list != nullptr; m++) {
        const Mesh& mesh = model.meshes[m];
        if (!Seen(mesh, s->clip, s->frame)) continue;
        Vtx* const vertices = (Vtx*)Allocate(mesh.drawn.size() * sizeof(Vtx));
        if (vertices == nullptr) continue;
        Skin(model, mesh, s->worlds, skin);
        const Mods::Image* image = mesh.image >= 0 ? &model.images[mesh.image] : nullptr;
        // a coordinate counts 32 steps a texel in 16 bits: at 1024 texels it counts 16, and the tile doubles it
        const int shiftS = image != nullptr && image->width > 512 ? 15 : 0, shiftT = image != nullptr && image->height > 512 ? 15 : 0;
        const float perS = image != nullptr ? image->width * (shiftS ? 16.0f : 32.0f) : 0, perT = image != nullptr ? image->height * (shiftT ? 16.0f : 32.0f) : 0;
        for (size_t i = 0; i < mesh.drawn.size(); i++) {
            const auto& v = skin[mesh.drawn[i]];
            const Vertex& own = mesh.vertices[mesh.drawn[i]];
            Vtx& to = vertices[i];
            for (int k = 0; k < 3; k++) {
                to.n.ob[k] = (short)std::lround(std::clamp(v[k] * kFine, -32767.0f, 32767.0f));
                to.n.n[k] = (signed char)std::lround(v[3 + k] * 127.0f);
            }
            to.n.flag = 0;
            to.n.tc[0] = (short)std::clamp(own.uv[0] * perS, -32767.0f, 32767.0f);
            to.n.tc[1] = (short)std::clamp(own.uv[1] * perT, -32767.0f, 32767.0f);
            to.n.a = 0xFF;
        }
        Port_InterpMorph(gObject, (unsigned)m, vertices, (int)mesh.drawn.size());
        gDPPipeSync(g++);
        if (image == nullptr) {
            gDPSetCombineMode(g++, G_CC_SHADE, G_CC_PASS2);
        } else {
            gDPSetTextureLUT(g++, G_TT_NONE);
            gSPTexture(g++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
            gDPSetTextureImage(g++, G_IM_FMT_RGBA, G_IM_SIZ_32b, image->width, Mods::TextureOf(*image));
            const int line = (image->width * 2 + 7) >> 3;
            gDPSetTile(g++, G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_LOADTILE, 0, G_TX_WRAP, 0, 0, G_TX_WRAP, 0, 0);
            gDPLoadSync(g++);
            gDPLoadTile(g++, G_TX_LOADTILE, 0, 0, (image->width - 1) << 2, (image->height - 1) << 2);
            gDPPipeSync(g++);
            gDPSetTile(g++, G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_RENDERTILE, 0, G_TX_WRAP, Log2(image->height), shiftT, G_TX_WRAP,
                       Log2(image->width), shiftS);
            gDPSetTileSize(g++, G_TX_RENDERTILE, 0, 0, (image->width - 1) << 2, (image->height - 1) << 2);
            // texture x light; the alpha is the level the game fades a Pokémon by (func_8003CB3C)
            gDPSetCombineLERP(g++, TEXEL0, 0, SHADE, 0, 1, 0, PRIM_LOD_FRAC, 0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
        }
        for (const Mesh::Batch& batch : mesh.batches) {
            __gSPVertex(g++, vertices + batch.first, batch.count, 0);
            __gSPDisplayList(g++, (Gfx*)&mesh.lists[batch.commands]);
        }
    }
    if (list == nullptr) return nullptr;
    gDPPipeSync(g++);
    gSPEndDisplayList(g++);
    *scale = 1.0f / kFine;
    return list;
}
