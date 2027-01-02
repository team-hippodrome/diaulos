// Reads a mod's .glb file (glTF 2.0, binary) into a Mods::Model: nodes, one skin, triangles, base color textures and
// animation clips. Mod files come from anywhere, so every offset, count and index is checked before it is used.
#include "app_file.h"
#include "effect_film.h"
#include "mod_model.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <nlohmann/json.hpp>
#include <stb_image.h>
#include <stdexcept>
#include <unordered_map>

using json = nlohmann::json;

namespace Mods {
namespace {

constexpr float kFrameRate = 30.0f;
constexpr size_t kMaxFile = 256u << 20, kMaxVertices = 1u << 20, kMaxNodes = 1024;
constexpr int kMaxFrames = 1200, kMaxImage = 4096;

[[noreturn]] void Fail(const std::string& what) {
    throw std::runtime_error(what);
}

uint32_t Word(const std::string& data, size_t at) {
    uint32_t v;
    memcpy(&v, data.data() + at, 4);
    return v;
}

struct File {
    json doc;
    std::vector<uint8_t> bin;

    const json& Item(const char* list, size_t index) const {
        const auto it = doc.find(list);
        if (it == doc.end() || !it->is_array() || index >= it->size()) Fail(std::string("no ") + list + " " + std::to_string(index));
        return (*it)[index];
    }

    std::pair<const uint8_t*, size_t> View(size_t index) const {
        const json& view = Item("bufferViews", index);
        if (view.value("buffer", 0) != 0) Fail("data outside the file");
        const size_t offset = view.value("byteOffset", (size_t)0), length = view.at("byteLength").get<size_t>();
        if (offset > bin.size() || length > bin.size() - offset) Fail("a buffer view goes past the end");
        return { bin.data() + offset, length };
    }

    // An accessor's numbers, `width` for each element
    std::vector<float> Floats(size_t index, size_t width) const {
        static const std::unordered_map<std::string, size_t> kWidths = { { "SCALAR", 1 }, { "VEC2", 2 }, { "VEC3", 3 }, { "VEC4", 4 }, { "MAT4", 16 } };
        const json& a = Item("accessors", index);
        const auto kind = kWidths.find(a.at("type").get<std::string>());
        if (kind == kWidths.end() || kind->second != width || a.contains("sparse") || !a.contains("bufferView")) Fail("an accessor of a kind that is not read");
        const int type = a.at("componentType");
        const size_t size = type == 5126 || type == 5125 ? 4 : type == 5123 || type == 5122 ? 2 : type == 5121 || type == 5120 ? 1 : 0;
        if (size == 0) Fail("an accessor's component type is unknown");
        const size_t count = a.at("count");
        const auto [data, length] = View(a["bufferView"]);
        const size_t offset = a.value("byteOffset", (size_t)0), stride = Item("bufferViews", a["bufferView"]).value("byteStride", size * width);
        if (count == 0 || count > kMaxVertices * 6 || stride < size * width || stride > 4096 || offset > length ||
            (count - 1) * stride + size * width > length - offset) Fail("an accessor goes past the end of its data");
        const bool normalized = a.value("normalized", false);
        std::vector<float> out(count * width);
        for (size_t i = 0; i < count; i++) {
            for (size_t k = 0; k < width; k++) {
                const uint8_t* p = data + offset + i * stride + k * size;
                float v = 0;
                switch (type) {
                    case 5126: memcpy(&v, p, 4); break;
                    case 5125: { uint32_t x; memcpy(&x, p, 4); v = (float)x; break; }
                    case 5123: { uint16_t x; memcpy(&x, p, 2); v = normalized ? x / 65535.0f : x; break; }
                    case 5122: { int16_t x; memcpy(&x, p, 2); v = normalized ? std::max(x / 32767.0f, -1.0f) : x; break; }
                    case 5121: v = normalized ? *p / 255.0f : *p; break;
                    case 5120: v = normalized ? std::max((int8_t)*p / 127.0f, -1.0f) : (int8_t)*p; break;
                }
                if (!std::isfinite(v)) Fail("a number that is not finite");
                out[i * width + k] = v;
            }
        }
        return out;
    }
};

File Open(const std::string& path) {
    std::string data;
    if (!ReadModFile(path, data)) Fail("cannot be read");
    if (data.size() < 20 || data.size() > kMaxFile) Fail("is not a .glb file of a sensible size");
    if (Word(data, 0) != 0x46546C67 || Word(data, 4) != 2) Fail("is not a glTF 2.0 .glb file");
    File file;
    for (size_t at = 12; at + 8 <= data.size();) {
        const size_t length = Word(data, at), kind = Word(data, at + 4);
        if (length > data.size() - at - 8) Fail("ends too early");
        const auto begin = data.begin() + (ptrdiff_t)at + 8;
        if (kind == 0x4E4F534A) file.doc = json::parse(begin, begin + (ptrdiff_t)length);
        if (kind == 0x004E4942 && file.bin.empty()) file.bin.assign(begin, begin + (ptrdiff_t)length);
        at += 8 + ((length + 3) & ~(size_t)3);
    }
    if (!file.doc.is_object()) Fail("holds no glTF document");
    return file;
}

void Numbers(const json& node, const char* key, float* out, size_t count) {
    if (!node.contains(key)) return;
    const auto v = node[key].get<std::vector<float>>();
    if (v.size() != count) Fail(std::string("a node's ") + key + " has the wrong length");
    std::copy(v.begin(), v.end(), out);
}

// Nodes in an order with parents first; returns the file's index -> ours
std::vector<int> ReadNodes(const File& file, Model& model) {
    const json nodes = file.doc.value("nodes", json::array());
    if (nodes.empty() || nodes.size() > kMaxNodes) Fail("has no nodes, or too many");
    std::vector<int> parent(nodes.size(), -1), ours(nodes.size(), -1);
    for (size_t i = 0; i < nodes.size(); i++) {
        for (const json& child : nodes[i].value("children", json::array())) {
            const size_t c = child;
            if (c >= nodes.size() || parent[c] != -1 || c == i) Fail("nodes that are not a tree");
            parent[c] = (int)i;
        }
    }
    std::function<void(size_t, int)> add = [&](size_t i, int above) {
        ours[i] = (int)model.nodes.size();
        Node node;
        node.name = nodes[i].value("name", "");
        node.parent = above;
        if (nodes[i].contains("matrix")) Fail("a node with a matrix (export translation, rotation and scale)");
        Numbers(nodes[i], "translation", node.rest.t, 3);
        Numbers(nodes[i], "rotation", node.rest.r, 4);
        Numbers(nodes[i], "scale", node.rest.s, 3);
        model.nodes.push_back(node);
        const int mine = ours[i];
        for (const json& child : nodes[i].value("children", json::array())) add(child, mine);
    };
    for (size_t i = 0; i < nodes.size(); i++)
        if (parent[i] == -1) add(i, -1);
    if (model.nodes.size() != nodes.size()) Fail("nodes that are not a tree");
    return ours;
}

void ReadImages(const File& file, Model& model) {
    for (const json& image : file.doc.value("images", json::array())) {
        Image out;
        if (!image.contains("bufferView")) Fail("a texture outside the file");
        const auto [data, length] = file.View(image["bufferView"]);
        int w = 0, h = 0, channels = 0;
        if (length > INT32_MAX || !stbi_info_from_memory(data, (int)length, &w, &h, &channels) || w < 1 || h < 1 || w > kMaxImage || h > kMaxImage)
            Fail("a texture that is no PNG or JPEG of at most 4096 x 4096");
        if ((w & (w - 1)) != 0 || (h & (h - 1)) != 0) Fail("a texture whose sides are not powers of two");
        uint8_t* pixels = stbi_load_from_memory(data, (int)length, &w, &h, &channels, 4);
        if (pixels == nullptr) Fail("a texture that cannot be read");
        // halved until a side is at most 1024: the game's texture coordinates (16 bits, 32 steps a texel) reach no further
        std::vector<uint8_t> rgba(pixels, pixels + (size_t)w * h * 4);
        stbi_image_free(pixels);
        while (w > 1024 || h > 1024) {
            const int nw = std::max(w / 2, 1), nh = std::max(h / 2, 1), sx = w / nw, sy = h / nh;
            std::vector<uint8_t> half((size_t)nw * nh * 4);
            for (int y = 0; y < nh; y++)
                for (int x = 0; x < nw; x++)
                    for (int c = 0; c < 4; c++) {
                        int sum = 0;
                        for (int j = 0; j < sy; j++)
                            for (int i = 0; i < sx; i++) sum += rgba[((size_t)(y * sy + j) * w + x * sx + i) * 4 + c];
                        half[((size_t)y * nw + x) * 4 + c] = (uint8_t)(sum / (sx * sy));
                    }
            rgba.swap(half);
            w = nw, h = nh;
        }
        out.width = w, out.height = h, out.rgba = std::move(rgba);
        model.images.push_back(std::move(out));
    }
}

// Fills in the mesh's material; returns its base color
std::array<float, 4> ReadMaterial(const File& file, const json& primitive, const Model& model, Mesh& mesh) {
    std::array<float, 4> base = { 1, 1, 1, 1 };
    if (!primitive.contains("material")) return base;
    const json material = file.Item("materials", primitive["material"]);
    const json pbr = material.value("pbrMetallicRoughness", json::object());
    base = pbr.value("baseColorFactor", base);
    mesh.unlit = material.value("extensions", json::object()).contains("KHR_materials_unlit");
    mesh.seeThrough = material.value("alphaMode", "OPAQUE") != "OPAQUE";
    mesh.cutOut = material.value("alphaMode", "OPAQUE") == "MASK";
    mesh.doubleSided = material.value("doubleSided", false);
    const json color = pbr.value("baseColorTexture", json());
    if (!color.is_object()) return base;
    const json& texture = file.Item("textures", color.at("index"));
    const int source = texture.value("source", -1);
    if (source < 0 || source >= (int)model.images.size()) Fail("a texture without a picture");
    mesh.image = source;
    return base;
}

void ReadMeshes(const File& file, Model& model, const std::vector<int>& ours) {
    const json& nodes = file.doc["nodes"];
    size_t total = 0;
    int skin = -1;
    for (size_t n = 0; n < nodes.size(); n++) {
        if (!nodes[n].contains("mesh")) continue;
        const json& mesh = file.Item("meshes", nodes[n]["mesh"]);
        const bool skinned = nodes[n].contains("skin");
        if (skinned) {
            const int own = nodes[n]["skin"];
            if (skin != -1 && skin != own) Fail("more than one skin");
            skin = own;
        }
        for (const json& primitive : mesh.at("primitives")) {
            if (primitive.value("mode", 4) != 4) Fail("a mesh that is not made of triangles");
            Mesh out;
            out.name = model.nodes[ours[n]].name;
            out.node = ours[n];
            out.skinned = skinned;
            const std::array<float, 4> base = ReadMaterial(file, primitive, model, out);
            const json& at = primitive.at("attributes");
            const std::vector<float> pos = file.Floats(at.at("POSITION"), 3), normal = file.Floats(at.at("NORMAL"), 3);
            const size_t count = pos.size() / 3;
            if (normal.size() != pos.size() || (total += count) > kMaxVertices) Fail("a mesh with too many vertices or too few normals");
            std::vector<float> uv, color, joints, weights;
            size_t channels = 4;
            if (at.contains("TEXCOORD_0")) uv = file.Floats(at["TEXCOORD_0"], 2);
            if (at.contains("COLOR_0")) {
                channels = file.Item("accessors", at["COLOR_0"]).at("type") == "VEC3" ? 3 : 4;
                color = file.Floats(at["COLOR_0"], channels);
            }
            if (skinned) joints = file.Floats(at.at("JOINTS_0"), 4), weights = file.Floats(at.at("WEIGHTS_0"), 4);
            if ((!uv.empty() && uv.size() != count * 2) || (!color.empty() && color.size() != count * channels) || (skinned && (joints.size() != count * 4 || weights.size() != count * 4)))
                Fail("a mesh whose attributes differ in number");
            out.vertices.resize(count);
            const size_t jointCount = skinned ? file.Item("skins", skin).at("joints").size() : 0;
            for (size_t i = 0; i < count; i++) {
                Vertex& v = out.vertices[i];
                float sum = 0;
                for (int k = 0; k < 3; k++) v.pos[k] = pos[i * 3 + k], v.normal[k] = normal[i * 3 + k];
                for (int k = 0; k < 2; k++) v.uv[k] = uv.empty() ? 0 : uv[i * 2 + k];
                for (size_t k = 0; k < 4; k++) v.color[k] = base[k] * (color.empty() || k >= channels ? 1 : color[i * channels + k]);
                for (int k = 0; k < 4; k++) {
                    const float joint = skinned ? joints[i * 4 + k] : 0;
                    if (skinned && (joint < 0 || joint >= (float)jointCount)) Fail("a vertex on a joint that is not there");
                    v.joint[k] = (uint16_t)joint;
                    sum += v.weight[k] = skinned ? std::max(weights[i * 4 + k], 0.0f) : 0;
                }
                if (skinned && sum <= 0) Fail("a vertex without a joint");
                for (float& w : v.weight) w /= sum > 0 ? sum : 1;
            }
            if (primitive.contains("indices")) {
                for (float index : file.Floats(primitive["indices"], 1)) {
                    if (index < 0 || index >= (float)count) Fail("a triangle on a vertex that is not there");
                    out.triangles.push_back((uint32_t)index);
                }
            } else {
                for (size_t i = 0; i < count; i++) out.triangles.push_back((uint32_t)i);
            }
            out.triangles.resize(out.triangles.size() / 3 * 3);
            if (!out.triangles.empty()) model.meshes.push_back(std::move(out));
        }
    }
    if (model.meshes.empty()) Fail("has no mesh");
    if (skin < 0) return;
    const json& entry = file.Item("skins", skin);
    for (const json& joint : entry.at("joints")) {
        const size_t j = joint;
        if (j >= ours.size()) Fail("a joint that is not there");
        model.joints.push_back(ours[j]);
    }
    const std::vector<float> inverse = file.Floats(entry.at("inverseBindMatrices"), 16);
    if (inverse.size() < model.joints.size() * 16) Fail("a skin with too few matrices");
    for (size_t j = 0; j < model.joints.size(); j++) {
        Affine m;
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 4; c++) m[r * 4 + c] = inverse[j * 16 + c * 4 + r];
        model.inverse.push_back(m);
    }
}

void Slerp(const float* a, const float* b, float t, float* out) {
    float dot = 0;
    for (int k = 0; k < 4; k++) dot += a[k] * b[k];
    const float sign = dot < 0 ? -1.0f : 1.0f;
    dot = std::min(std::fabs(dot), 1.0f);
    float wa = 1 - t, wb = t;
    if (dot < 0.9995f) {
        const float angle = std::acos(dot), s = std::sin(angle);
        wa = std::sin((1 - t) * angle) / s, wb = std::sin(t * angle) / s;
    }
    for (int k = 0; k < 4; k++) out[k] = a[k] * wa + b[k] * wb * sign;
}

void ReadClips(const File& file, Model& model, const std::vector<int>& ours) {
    for (const json& animation : file.doc.value("animations", json::array())) {
        struct Channel {
            int node, kind; // 0 translation, 1 rotation, 2 scale
            bool step, cubic;
            std::vector<float> times, values;
        };
        std::vector<Channel> channels;
        float end = 0;
        for (const json& c : animation.at("channels")) {
            const json& target = c.at("target");
            const std::string path = target.at("path");
            const int kind = path == "translation" ? 0 : path == "rotation" ? 1 : path == "scale" ? 2 : -1;
            if (kind < 0 || !target.contains("node")) continue; // (morph weights are not read)
            const json& samplers = animation.at("samplers");
            const size_t node = target["node"], sampler = c.at("sampler");
            if (node >= ours.size() || sampler >= samplers.size()) Fail("an animation of a node that is not there");
            const std::string way = samplers[sampler].value("interpolation", "LINEAR");
            Channel ch{ ours[node], kind, way == "STEP", way == "CUBICSPLINE", file.Floats(samplers[sampler].at("input"), 1), file.Floats(samplers[sampler].at("output"), kind == 1 ? 4 : 3) };
            if (ch.values.size() != ch.times.size() * (kind == 1 ? 4 : 3) * (ch.cubic ? 3 : 1)) Fail("an animation with too few values");
            end = std::max(end, ch.times.back());
            channels.push_back(std::move(ch));
        }
        Clip clip;
        clip.name = animation.value("name", "");
        clip.frames = (int)std::lround(end * kFrameRate) + 1;
        if (clip.frames > kMaxFrames) Fail("the clip " + clip.name + " is longer than 40 seconds");
        const size_t count = model.nodes.size();
        clip.samples.resize(count * clip.frames);
        for (int f = 0; f < clip.frames; f++) {
            Transform* pose = &clip.samples[count * f];
            for (size_t n = 0; n < count; n++) pose[n] = model.nodes[n].rest;
            const float time = f / kFrameRate;
            for (const Channel& ch : channels) {
                const size_t width = ch.kind == 1 ? 4 : 3, step = width * (ch.cubic ? 3 : 1), skip = ch.cubic ? width : 0;
                const size_t after = std::upper_bound(ch.times.begin(), ch.times.end(), time) - ch.times.begin();
                const size_t i = after == 0 ? 0 : after - 1, j = std::min(after, ch.times.size() - 1);
                const float span = ch.times[j] - ch.times[i];
                const float t = ch.step || span <= 0 ? 0 : std::clamp((time - ch.times[i]) / span, 0.0f, 1.0f);
                const float *a = &ch.values[i * step + skip], *b = &ch.values[j * step + skip];
                Transform& to = pose[ch.node];
                if (ch.kind == 1) {
                    Slerp(a, b, t, to.r);
                } else {
                    float* out = ch.kind == 0 ? to.t : to.s;
                    for (int k = 0; k < 3; k++) out[k] = a[k] + (b[k] - a[k]) * t;
                }
            }
        }
        model.clips.push_back(std::move(clip));
    }
    model.loops.assign(model.clips.size(), false);
}

// Triangles in loads of at most 64 vertices, each load a patch of neighbors, so that few vertices are loaded twice
void MakeBatches(Mesh& mesh) {
    const size_t triangles = mesh.triangles.size() / 3;
    std::vector<std::vector<uint32_t>> around(mesh.vertices.size());
    for (size_t t = 0; t < triangles; t++)
        for (int k = 0; k < 3; k++) around[mesh.triangles[t * 3 + k]].push_back((uint32_t)t);
    std::vector<bool> done(triangles);
    std::vector<int> slot(mesh.vertices.size(), -1);
    size_t left = triangles, next = 0;
    while (left > 0) {
        Mesh::Batch batch{ (uint32_t)mesh.drawn.size(), 0, (uint32_t)mesh.lists.size() };
        std::vector<uint32_t> packed, open;
        while (left > 0) {
            size_t best = triangles;
            int fresh = 4;
            for (size_t i = 0; i < open.size() && fresh > 0;) { // the open triangle with the fewest new vertices
                const uint32_t t = open[i];
                if (done[t]) {
                    open[i] = open.back();
                    open.pop_back();
                    continue;
                }
                int more = 0;
                for (int k = 0; k < 3; k++) more += slot[mesh.triangles[t * 3 + k]] < 0;
                if (more < fresh) fresh = more, best = t;
                i++;
            }
            if (best == triangles) {
                if (batch.count > 48) break; // (an island ended: a small rest is not worth filling)
                while (done[next]) next++;
                best = next, fresh = 3;
            }
            if (batch.count + fresh > 64) break;
            uint32_t word = 0;
            for (int k = 0; k < 3; k++) {
                const uint32_t v = mesh.triangles[best * 3 + k];
                if (slot[v] < 0) {
                    slot[v] = (int)batch.count++;
                    mesh.drawn.push_back(v);
                    for (uint32_t t : around[v])
                        if (!done[t]) open.push_back(t);
                }
                word |= (uint32_t)slot[v] << (17 - 8 * k);
            }
            done[best] = true;
            left--;
            packed.push_back(word);
        }
        for (size_t i = 0; i < packed.size(); i += 2) { // G_TRI2, G_TRI1
            const bool two = i + 1 < packed.size();
            mesh.lists.push_back((two ? 0x06000000u : 0x05000000u) | packed[i]);
            mesh.lists.push_back(two ? packed[i + 1] : 0);
        }
        mesh.lists.push_back(0xDF000000u); // G_ENDDL
        mesh.lists.push_back(0);
        for (uint32_t i = 0; i < batch.count; i++) slot[mesh.drawn[batch.first + i]] = -1;
        mesh.batches.push_back(batch);
    }
}

} // namespace

int Model::FindClip(const std::string& name) const {
    for (size_t i = 0; i < clips.size(); i++)
        if (clips[i].name == name) return (int)i;
    return -1;
}

int Model::FindNode(const std::string& name) const {
    for (size_t i = 0; i < nodes.size(); i++)
        if (nodes[i].name == name) return (int)i;
    return -1;
}

bool ReadModFile(const std::string& path, std::string& out) {
    if (path.rfind(kBuiltIn, 0) == 0) {
        std::string name = path.substr(strlen(kBuiltIn));
        std::replace(name.begin(), name.end(), '\\', '/');
        return Port::ReadAppFile(name, out);
    }
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
    if (!in || in.tellg() < 0 || (size_t)in.tellg() > kMaxFile) return false;
    out.resize((size_t)in.tellg());
    in.seekg(0);
    return (bool)in.read(out.data(), (std::streamsize)out.size());
}

namespace {

// The numbers of a film (effect_film.h) in a buffer view, one after the other, little-endian as all of a .glb
struct Stream {
    const uint8_t* at;
    size_t left;

    template <class T> T Next() {
        T v;
        if (left < sizeof v) Fail("ends too early");
        memcpy(&v, at, sizeof v);
        at += sizeof v, left -= sizeof v;
        return v;
    }
    float Real() {
        const float v = Next<float>();
        if (!std::isfinite(v) || std::abs(v) > 1e6f) Fail("a number that is out of reach");
        return v;
    }
    Film::Color Color() { return Next<Film::Color>(); }
};

void ReadFilm(const File& file, const json& about, Film& film) {
    constexpr size_t kMostFrames = 1800, kMostGrains = 2000000, kMostPoints = 200000, kGrain = 32, kPoint = 24, kMoment = 72;
    const auto view = [&](const json& which) {
        const auto [data, length] = file.View(which.get<size_t>());
        return Stream{ data, length };
    };
    if (about.at("version").get<int>() != 1) Fail("was made by a newer Hippikon");
    const json images = file.doc.value("images", json::array());
    if (images.size() > 255) Fail("has too many pictures");
    for (const json& image : images) {
        const Stream data = view(image.at("bufferView"));
        int w, h, n;
        if (!stbi_info_from_memory(data.at, (int)data.left, &w, &h, &n) || w < 1 || h < 1 || w > 1024 || h > 1024) Fail("has a picture that is not read");
        const std::unique_ptr<stbi_uc, void (*)(void*)> pixels(stbi_load_from_memory(data.at, (int)data.left, &w, &h, &n, 4), stbi_image_free);
        if (pixels == nullptr) Fail("has a picture that is not read");
        Image& picture = film.pictures.emplace_back();
        picture.width = w, picture.height = h;
        picture.rgba.assign(pixels.get(), pixels.get() + (size_t)w * (size_t)h * 4);
    }
    const size_t frames = about.at("frames");
    const float step = about.at("step");
    if (frames > kMostFrames || !(step > 0 && step <= 1)) Fail("has too many frames, or too large a step");
    film.frames.resize(frames);
    film.length = (int)frames;
    film.lead = std::clamp(about.at("lead").get<int>(), 0, (int)kMostFrames);
    if (about.contains("grains")) {
        Stream counts = view(about.at("counts")), grains = view(about["grains"]);
        if (grains.left / kGrain > kMostGrains) Fail("has too many particles");
        const auto part = [&] { return (float)grains.Next<int16_t>() * step; };
        for (auto& frame : film.frames) {
            const size_t count = counts.Next<uint32_t>();
            if (count > grains.left / kGrain) Fail("ends too early");
            frame.resize(count);
            for (Film::Grain& g : frame) {
                for (float& v : g.pos) v = part();
                for (float& v : g.along) v = part();
                for (float& v : g.aside) v = part();
                g.size = part(), g.turn = (float)grains.Next<int16_t>() * 3.14159265f / 32767;
                g.light = grains.Color(), g.dark = grains.Color();
                const Film::Color rest = grains.Color();
                g.picture = rest[0], g.look = rest[1], g.tail = rest[2];
                if (g.picture >= film.pictures.size()) Fail("names a picture it does not have");
            }
        }
    }
    for (const json& from : about.at("sheets")) {
        Film::Sheet& sheet = film.sheets.emplace_back();
        sheet.adds = from.value("adds", false), sheet.doubleSided = from.value("doubleSided", false);
        sheet.clamp = from.at("clamp").get<std::array<bool, 2>>();
        sheet.first = std::clamp(from.at("first").get<int>(), 0, (int)kMostFrames);
        Stream points = view(from.at("points")), triangles = view(from.at("triangles")), moments = view(from.at("moments"));
        if (points.left / kPoint > kMostPoints || triangles.left / 12 > kMostPoints || moments.left / kMoment > kMostFrames) Fail("has a sheet that is too large");
        sheet.points.resize(points.left / kPoint), sheet.triangles.resize(triangles.left / 12 * 3), sheet.moments.resize(moments.left / kMoment);
        for (Film::Point& p : sheet.points) {
            for (float& v : p.pos) v = points.Real();
            for (float& v : p.uv) v = points.Real();
            p.color = points.Color();
        }
        for (uint32_t& t : sheet.triangles) {
            t = triangles.Next<uint32_t>();
            if (t >= sheet.points.size()) Fail("names a point it does not have");
        }
        for (Film::Moment& m : sheet.moments) {
            for (float& v : m.at) v = moments.Real();
            for (float& v : m.uv) v = moments.Real();
            m.tint = moments.Color(), m.picture = moments.Next<int32_t>();
            if (m.picture < -1 || m.picture >= (int)film.pictures.size()) Fail("names a picture it does not have");
        }
        film.length = std::max(film.length, sheet.first + (int)sheet.moments.size());
    }
}

} // namespace

std::shared_ptr<Film> LoadFilm(const std::string& path, std::string& error) {
    try {
        const File file = Open(path);
        const json extensions = file.doc.value("extensions", json::object());
        if (!extensions.contains("HIPPIKON_film")) return nullptr;
        auto film = std::make_shared<Film>();
        ReadFilm(file, extensions["HIPPIKON_film"], *film);
        return film;
    } catch (const std::exception& e) { // (json's too)
        error = path + ": " + e.what();
        return nullptr;
    }
}

std::shared_ptr<Model> LoadGlb(const std::string& path, std::string& error) {
    try {
        const File file = Open(path);
        auto model = std::make_shared<Model>();
        const std::vector<int> ours = ReadNodes(file, *model);
        ReadImages(file, *model);
        ReadMeshes(file, *model, ours);
        ReadClips(file, *model, ours);
        for (Mesh& mesh : model->meshes) MakeBatches(mesh);
        return model;
    } catch (const std::exception& e) { // (json's too)
        error = path + ": " + e.what();
        return nullptr;
    }
}

} // namespace Mods
