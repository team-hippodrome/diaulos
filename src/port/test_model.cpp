// High-detail model test: draws a Wavefront .obj file (with its .mtl and PNG textures) in place of one Pokémon's model,
// to see what a detailed model from outside the ROM looks like and costs. Not a mod loader: the model stands still, and
// it is placed by hand.
//   PORT_TEST_MODEL_OBJ=<file.obj>   the model (Y up, facing +Z); textures are looked for beside it
//   PORT_TEST_MODEL_SPECIES=<id>     the display object's modelId it replaces
//   PORT_TEST_MODEL_SCALE=<f>        model units per .obj unit (default 100)
//   PORT_TEST_MODEL_OFFSET=<x,y,z>   moves the .obj model first, in its own units
//   PORT_TEST_MODEL_UNLIT=<a,b>      materials whose name holds one of these words are drawn at full brightness
// Vertices go through slots 64-127, whose flag field holds 5 more bits per coordinate (interpreter.cpp, GfxSpVertex).
#include <ultra64.h>
#include <port_compat.h>

// stb_image (linked into the executable; its header is not on this library's include path)
extern "C" unsigned char* stbi_load(const char* path, int* w, int* h, int* channels, int wanted);

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

extern "C" uint64_t Port_ViTick(void);
extern "C" int gTestDetailLevel; // gfx_translate.cpp: every triangle becomes n * n

namespace {

struct Corner {
    float pos[3], uv[2], n[3];
};
struct Material {
    std::string name, texture;
    int w = 0, h = 0;
    uint8_t* texels = nullptr;
    std::vector<Corner> corners; // three per triangle
};

std::vector<Material> gMaterials;
std::map<int, Gfx*> gLists; // by detail level

float EnvFloat(const char* name, float fallback) {
    const char* e = getenv(name);
    return e ? (float)atof(e) : fallback;
}

bool LoadModel(const std::string& path) {
    const std::string dir = path.substr(0, path.find_last_of("/\\") + 1);
    std::ifstream f(path);
    if (!f) return false;
    float offset[3] = { 0, 0, 0 };
    if (const char* e = getenv("PORT_TEST_MODEL_OFFSET")) sscanf(e, "%f,%f,%f", &offset[0], &offset[1], &offset[2]);
    std::vector<std::vector<float>> v, vt, vn;
    std::map<std::string, size_t> byName;
    size_t cur = 0;
    auto material = [&](const std::string& name) {
        auto it = byName.find(name);
        if (it == byName.end()) {
            it = byName.emplace(name, gMaterials.size()).first;
            gMaterials.emplace_back();
            gMaterials.back().name = name;
        }
        return it->second;
    };
    std::string line;
    while (std::getline(f, line)) {
        std::istringstream in(line);
        std::string key;
        in >> key;
        if (key == "v" || key == "vt" || key == "vn") {
            std::vector<float> x;
            float a;
            while (in >> a) x.push_back(a);
            x.resize(3);
            (key == "v" ? v : key == "vt" ? vt : vn).push_back(x);
        } else if (key == "usemtl") {
            std::string name;
            in >> name;
            cur = material(name);
        } else if (key == "f") {
            if (gMaterials.empty()) cur = material("(none)");
            std::vector<Corner> poly;
            std::string tok;
            while (in >> tok) {
                int a = 0, b = 0, c = 0;
                if (sscanf(tok.c_str(), "%d/%d/%d", &a, &b, &c) != 3) return false;
                if (a < 1 || b < 1 || c < 1 || (size_t)a > v.size() || (size_t)b > vt.size() || (size_t)c > vn.size()) return false;
                Corner k;
                for (int i = 0; i < 3; i++) k.pos[i] = v[a - 1][i] + offset[i], k.n[i] = vn[c - 1][i];
                k.uv[0] = vt[b - 1][0];
                k.uv[1] = 1.0f - vt[b - 1][1];
                poly.push_back(k);
            }
            for (size_t i = 1; i + 1 < poly.size(); i++) {
                auto& out = gMaterials[cur].corners;
                out.push_back(poly[0]), out.push_back(poly[i]), out.push_back(poly[i + 1]);
            }
        } else if (key == "mtllib") {
            std::string name;
            std::getline(in >> std::ws, name);
            while (!name.empty() && name.back() == '\r') name.pop_back();
            std::ifstream m(dir + name);
            std::string ml;
            size_t which = 0;
            while (std::getline(m, ml)) {
                while (!ml.empty() && ml.back() == '\r') ml.pop_back();
                if (ml.rfind("newmtl ", 0) == 0) which = material(ml.substr(7));
                if (ml.rfind("map_Kd ", 0) == 0) gMaterials[which].texture = ml.substr(7);
            }
        }
    }
    size_t tris = 0;
    for (auto& m : gMaterials) {
        int channels = 0;
        if (!m.texture.empty()) m.texels = stbi_load((dir + m.texture).c_str(), &m.w, &m.h, &channels, 4);
        tris += m.corners.size() / 3;
        fprintf(stderr, "[test-model] %s: %zu triangles, texture %s %dx%d%s\n", m.name.c_str(), m.corners.size() / 3,
                m.texture.c_str(), m.w, m.h, m.texels ? "" : " (not loaded)");
    }
    fprintf(stderr, "[test-model] %s: %zu triangles\n", path.c_str(), tris);
    return tris > 0;
}

Vtx MakeVtx(const Corner& c, const Material& m, float scale, const float shift[2]) {
    Vtx out;
    int16_t* d = (int16_t*)&out;
    int frac = 0;
    for (int k = 0; k < 3; k++) {
        const int fixed = (int)lroundf(c.pos[k] * scale * 32.0f);
        d[k] = (int16_t)(fixed >> 5);
        frac |= (fixed & 31) << (k * 5);
    }
    d[3] = (int16_t)frac;
    d[4] = (int16_t)std::clamp(lroundf((c.uv[0] - shift[0]) * m.w * 32.0f), -32768L, 32767L);
    d[5] = (int16_t)std::clamp(lroundf((c.uv[1] - shift[1]) * m.h * 32.0f), -32768L, 32767L);
    const float len = std::max(1e-6f, sqrtf(c.n[0] * c.n[0] + c.n[1] * c.n[1] + c.n[2] * c.n[2]));
    for (int k = 0; k < 3; k++) ((int8_t*)&out)[12 + k] = (int8_t)lroundf(c.n[k] / len * 127.0f);
    ((uint8_t*)&out)[15] = 255;
    return out;
}

int Log2(int v) {
    int n = 0;
    while ((1 << n) < v) n++;
    return n;
}

Gfx* Build(int level) {
    const float scale = EnvFloat("PORT_TEST_MODEL_SCALE", 100.0f);
    const std::string unlit = getenv("PORT_TEST_MODEL_UNLIT") ? getenv("PORT_TEST_MODEL_UNLIT") : "";
    auto& out = *new std::vector<Gfx>(); // (kept as long as the program runs, like the vertices)
    auto next = [&]() { out.emplace_back(); return &out.back(); };
    size_t verts = 0, tris = 0;
    for (const Material& m : gMaterials) {
        if (m.corners.empty()) continue;
        gDPPipeSync(next());
        bool bright = false;
        std::istringstream words(unlit);
        for (std::string w; std::getline(words, w, ',');) bright |= !w.empty() && m.name.find(w) != std::string::npos;
        if (m.texels == nullptr) {
            gDPSetCombineMode(next(), G_CC_SHADE, G_CC_PASS2);
        } else {
            if (bright) {
                gDPSetCombineMode(next(), G_CC_DECALRGB, G_CC_PASS2);
            } else {
                gDPSetCombineMode(next(), G_CC_MODULATEI, G_CC_PASS2);
            }
            gDPSetTextureLUT(next(), G_TT_NONE);
            gSPTexture(next(), 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
            gDPSetTextureImage(next(), G_IM_FMT_RGBA, G_IM_SIZ_32b, m.w, m.texels);
            const int line = (m.w * 2 + 7) >> 3;
            gDPSetTile(next(), G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_LOADTILE, 0, G_TX_WRAP, 0, 0, G_TX_WRAP, 0, 0);
            gDPLoadSync(next());
            gDPLoadTile(next(), G_TX_LOADTILE, 0, 0, (m.w - 1) << 2, (m.h - 1) << 2);
            gDPPipeSync(next());
            gDPSetTile(next(), G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_RENDERTILE, 0, G_TX_WRAP, Log2(m.h), 0,
                       G_TX_WRAP, Log2(m.w), 0);
            gDPSetTileSize(next(), G_TX_RENDERTILE, 0, 0, (m.w - 1) << 2, (m.h - 1) << 2);
        }
        std::vector<Vtx> batch;
        std::vector<uint32_t> packed;
        auto flush = [&]() {
            if (batch.empty()) return;
            Vtx* v = new Vtx[batch.size()];
            memcpy(v, batch.data(), batch.size() * sizeof(Vtx));
            Gfx* g = next();
            g->words.w0 = 0x01000000u | (uint32_t)batch.size() << 12 | (uint32_t)(64 + batch.size()) << 1;
            g->words.w1 = (uintptr_t)v;
            for (size_t i = 0; i < packed.size(); i += 2) {
                g = next();
                const bool two = i + 1 < packed.size();
                g->words.w0 = (two ? 0x06000000u : 0x05000000u) | packed[i];
                g->words.w1 = two ? packed[i + 1] : 0;
            }
            verts += batch.size();
            tris += packed.size();
            batch.clear();
            packed.clear();
        };
        auto add = [&](const Corner c[3], const float shift[2]) {
            int slot[3];
            for (int pass = 0; pass < 2; pass++) {
                const size_t before = batch.size();
                for (int k = 0; k < 3; k++) {
                    const Vtx v = MakeVtx(c[k], m, scale, shift);
                    size_t i = 0;
                    while (i < batch.size() && memcmp(&batch[i], &v, sizeof v) != 0) i++;
                    if (i == batch.size()) batch.push_back(v);
                    slot[k] = (int)i;
                }
                if (batch.size() <= 63) break; // (the slot after the last one is a 7-bit field: 127 at most)
                batch.resize(before);
                flush();
            }
            packed.push_back((uint32_t)(64 + slot[0]) << 17 | (uint32_t)(64 + slot[1]) << 9 | (uint32_t)(64 + slot[2]) << 1);
        };
        for (size_t t = 0; t + 2 < m.corners.size(); t += 3) {
            const Corner* c = &m.corners[t];
            float shift[2]; // whole repeats, so that the coordinates fit
            for (int k = 0; k < 2; k++) shift[k] = floorf(std::min({ c[0].uv[k], c[1].uv[k], c[2].uv[k] }) + 1e-4f);
            auto at = [&](int col, int row) {
                const float fb = (float)col / level, fc = (float)row / level, fa = 1.0f - fb - fc;
                Corner r;
                for (int k = 0; k < 8; k++) {
                    ((float*)&r)[k] = ((const float*)&c[0])[k] * fa + ((const float*)&c[1])[k] * fb + ((const float*)&c[2])[k] * fc;
                }
                return r;
            };
            for (int row = 0; row < level; row++) {
                for (int col = 0; col < level - row; col++) {
                    const Corner a[3] = { at(col, row), at(col + 1, row), at(col, row + 1) };
                    add(a, shift);
                    if (col + 1 < level - row) {
                        const Corner b[3] = { at(col + 1, row), at(col + 1, row + 1), at(col, row + 1) };
                        add(b, shift);
                    }
                }
            }
        }
        flush();
    }
    gDPPipeSync(next());
    gSPEndDisplayList(next());
    fprintf(stderr, "[test-model] level %d: %zu triangles, %zu vertices loaded, %zu commands\n", level, tris, verts, out.size());
    return out.data();
}

} // namespace

// The list to draw in place of the model `modelId`, or NULL (game/src/39C70.c, Geo_NodeModelPart)
extern "C" Gfx* Port_TestModelList(int modelId) {
    static const int species = getenv("PORT_TEST_MODEL_SPECIES") ? atoi(getenv("PORT_TEST_MODEL_SPECIES")) : -1;
    if (getenv("PORT_TEST_MODEL_LOG")) {
        static std::map<int, bool> seen;
        if (!seen[modelId]) {
            seen[modelId] = true;
            fprintf(stderr, "[test-model] the game draws model %d\n", modelId);
        }
    }
    if (species < 0 || modelId != species) return nullptr;
    static const bool loaded = getenv("PORT_TEST_MODEL_OBJ") != nullptr && LoadModel(getenv("PORT_TEST_MODEL_OBJ"));
    if (!loaded) return nullptr;
    auto it = gLists.find(gTestDetailLevel);
    if (it == gLists.end()) it = gLists.emplace(gTestDetailLevel, Build(gTestDetailLevel)).first;
    if (getenv("PORT_TEST_MODEL_LOG")) fprintf(stderr, "[test-model] drawn at frame %llu\n", (unsigned long long)Port_ViTick());
    return it->second;
}
