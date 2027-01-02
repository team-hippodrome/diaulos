#ifndef MOD_MODEL_H
#define MOD_MODEL_H
// A .glb file from a mod (mod_glb.cpp), and a Pokémon's model drawn from one in place of the game's own (mod_model.cpp).
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Mods {

struct Transform {
    float t[3] = { 0, 0, 0 }, r[4] = { 0, 0, 0, 1 }, s[3] = { 1, 1, 1 };
};
using Affine = std::array<float, 12>; // three rows of four

struct Node {
    std::string name;
    int parent = -1;
    Transform rest;
};

struct Clip {
    std::string name;
    int frames = 1;                 // 30 a second, as the game counts them
    std::vector<Transform> samples; // frames x nodes
};

struct Image {
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;
    mutable const char* resource = nullptr; // its name once it was drawn (TextureOf)
};

// What gDPSetTextureImage takes for `image`: the name of a libultraship texture resource on its texels. From a plain
// address Fast3D copies the texels at every load, which for a model of 1024 x 1024 drawn several times a picture took
// longer than all the rest. The image must live as long as anything draws it.
const char* TextureOf(const Image& image); // mod_texture.cpp

struct Vertex {
    float pos[3], normal[3], uv[2], color[4], weight[4];
    uint16_t joint[4];
};

struct Mesh {
    std::string name; // its node's; a mesh of several materials gives one of these for each
    int node = 0;
    bool skinned = false;
    // its material: the vertices' colors have the base color in them already
    int image = -1;
    bool unlit = false, seeThrough = false, doubleSided = false; // KHR_materials_unlit; alphaMode BLEND or MASK
    bool cutOut = false; // alphaMode MASK
    std::vector<Vertex> vertices;
    std::vector<uint32_t> triangles; // three each
    // for drawing (mod_model.cpp): loads of at most 64 vertices with the triangles between them
    struct Batch {
        uint32_t first, count; // in drawn
        uint32_t commands;     // where its triangles start in lists
    };
    std::vector<uint32_t> drawn; // indices into vertices
    std::vector<Batch> batches;
    std::vector<uint64_t> lists; // pairs of words
    std::vector<std::pair<int, std::array<int, 2>>> shown; // clips and frames (from, to) it is seen in; empty: always
    std::vector<std::pair<int, std::array<int, 2>>> hidden;
};

struct Model {
    std::vector<Node> nodes; // parents first
    std::vector<int> joints;
    std::vector<Affine> inverse; // by joint
    std::vector<Mesh> meshes;
    std::vector<Image> images;
    std::vector<Clip> clips;
    std::vector<bool> loops; // by clip

    float scale = 1; // the game's units in one of the file's
    float hover = 0; // the game's units above the ground
    std::vector<std::pair<int, int>> anchors; // the game's anchor number, node

    int FindClip(const std::string& name) const;
    int FindNode(const std::string& name) const;
};

// Reads a file of a mod. Mods built into the program (the tech demo, src/tech_demo) are in the folder kBuiltIn
constexpr const char* kBuiltIn = "built-in:";
bool ReadModFile(const std::string& path, std::string& out);

// Reads a .glb: checks every index and size in it, since a mod is somebody else's file. A skin and clips are optional
std::shared_ptr<Model> LoadGlb(const std::string& path, std::string& error);

// The place of a node in a clip's frame, in the game's units
std::array<float, 3> NodePlace(const Model& model, int clip, int frame, int node);
// The box around everything seen in a clip's frame, in the game's units
void Bounds(const Model& model, int clip, int frame, float low[3], float high[3]);

// For a scene that keeps its own time: the pose `t` of the way from one moment to another, for Port_ModDraw to draw next
struct Moment {
    int clip = 0;
    float frame = 0; // between two frames, too
};
void PoseBetween(const void* object, const Model& model, Moment from, Moment to, float t);

// A move's own model (move_effects.cpp) in a frame of its first clip, which it has to have: `scale` times its size at `place`, turned by `yaw`.
// Unlit meshes have their own colors, the others light from above. `before` is a list to run first. Null: there is no memory
void* DrawEffect(const void* object, const Model& model, int frame, const float place[3], float yaw, float scale, void* before);
// Memory for what the frame being built draws; null: that is too much at once
void* FrameMemory(size_t size);

const Model* ModelOf(int species); // null: not a mod's Pokémon (mods.cpp)

} // namespace Mods
#endif
