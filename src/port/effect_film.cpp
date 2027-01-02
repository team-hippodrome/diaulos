// Draws the recorded effects of a mod (effect_film.h), as Hippikon's editor does (ShowFilms in its stable/src/scene.cpp).
#include <ultra64.h>
#include <port_compat.h>

#include "effect_film.h"
#include "interp.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace Mods {
namespace {

using Place = Film::Place;
using Color = Film::Color;
constexpr int kGlows = 8;

float Dot(const Place& a, const Place& b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

struct Corner {
    Place at;
    std::array<float, 2> uv; // 0 to 1 over the picture
    Color light;             // for a white texel; its alpha is for all
};
struct Piece { // triangles with one picture
    const Image* image;
    std::array<bool, 2> clamp;
    bool front;  // only their front is drawn
    Color dark;  // for a black texel
    float away;  // from the camera
    size_t from, count; // corners, three a triangle
};
std::vector<Piece> gPieces; // (of the frame being built; the game's thread only)
std::vector<Corner> gCorners;

// Fast3D can only lay a color over what is behind it, by its alpha. Light that is added comes near that when it is as bright
// as it can be, and as see-through as it was dark. The picture for it is this many eighths of GlowOf
int Glow(Color& light, Color& dark) {
    const auto most = [](const Color& c) { return std::max({ c[0], c[1], c[2], (uint8_t)1 }); };
    const int white = most(light), black = std::min((int)most(dark), white);
    for (size_t k = 0; k < 3; k++) light[k] = (uint8_t)(light[k] * 255 / white), dark[k] = (uint8_t)std::min(dark[k] * 255 / black, 255);
    light[3] = (uint8_t)(light[3] * white / 255);
    const int eighths = (black * kGlows + white / 2) / white;
    if (eighths == 0) dark = { 0, 0, 0, dark[3] };
    return eighths;
}

// The picture where black is as bright as `dark` eighths of white: more see-through in place of darker
const Image& GlowOf(const Film& film, size_t picture, int dark) {
    const auto [it, fresh] = film.glows.try_emplace({ picture, dark });
    if (!fresh) return it->second;
    Image& image = it->second;
    image.width = film.pictures[picture].width, image.height = film.pictures[picture].height, image.rgba = film.pictures[picture].rgba;
    const float least = (float)dark / kGlows;
    for (size_t i = 0; i + 3 < image.rgba.size(); i += 4) {
        uint8_t* const c = &image.rgba[i];
        const float most = (float)std::max({ c[0], c[1], c[2] }) / 255, bright = least + (1 - least) * most;
        for (int k = 0; k < 3; k++) c[k] = bright <= 0 ? 255 : (uint8_t)std::min(std::lround((float)c[k] / bright), 255l);
        c[3] = (uint8_t)std::lround((float)c[3] * bright);
    }
    return image;
}

void Collect(const Screening& one, const Place& eye, const Place& right, const Place& above) {
    const Film& film = *one.film;
    const float c = std::cos(one.yaw) * one.scale, s = std::sin(one.yaw) * one.scale;
    const auto turned = [&](const Place& p) { return Place{ p[0] * c + p[2] * s, p[1] * one.scale, p[2] * c - p[0] * s }; };
    const auto placed = [&](const Place& p) {
        const Place v = turned(p);
        return Place{ v[0] + one.place[0], v[1] + one.place[1], v[2] + one.place[2] };
    };
    const auto far = [&](const Place& p) { return std::hypot(p[0] - eye[0], p[1] - eye[1], p[2] - eye[2]); };
    for (const Film::Sheet& sheet : film.sheets) {
        const int at = one.frame - sheet.first;
        if (at < 0 || at >= (int)sheet.moments.size() || sheet.triangles.empty()) continue;
        const Film::Moment& m = sheet.moments[(size_t)at];
        if (m.tint[3] == 0) continue;
        Piece piece{ nullptr, sheet.clamp, !sheet.doubleSided, {}, 0, gCorners.size(), sheet.triangles.size() };
        if (m.picture >= 0) piece.image = sheet.adds ? &GlowOf(film, (size_t)m.picture, 0) : &film.pictures[(size_t)m.picture];
        for (const uint32_t t : sheet.triangles) {
            const Film::Point& from = sheet.points[t];
            Place p;
            for (size_t k = 0; k < 3; k++) p[k] = m.at[k * 4] * from.pos[0] + m.at[k * 4 + 1] * from.pos[1] + m.at[k * 4 + 2] * from.pos[2] + m.at[k * 4 + 3];
            Corner corner{ placed(p), { from.uv[0] * m.uv[0] + m.uv[2], from.uv[1] * m.uv[1] + m.uv[3] }, {} };
            for (size_t k = 0; k < 4; k++) corner.light[k] = (uint8_t)(from.color[k] * m.tint[k] / 255);
            Color dark = {};
            if (sheet.adds) Glow(corner.light, dark);
            piece.away = std::max(piece.away, far(corner.at));
            gCorners.push_back(corner);
        }
        gPieces.push_back(piece);
    }
    if (one.frame >= (int)film.frames.size()) return;
    for (const Film::Grain& g : film.frames[(size_t)one.frame]) {
        Place middle = placed(g.pos);
        const Place along = turned(g.along);
        for (size_t k = 0; k < 3; k++) middle[k] += (right[k] * g.aside[0] + above[k] * g.aside[1]) * one.scale;
        float turn = g.turn;
        if (g.look & (Film::kTrail | Film::kAlong)) turn = (g.look & Film::kAlong ? turn : 0) + std::atan2(-Dot(along, right), Dot(along, above));
        const float co = std::cos(turn) * g.size * one.scale, si = std::sin(turn) * g.size * one.scale;
        Color light = g.light, dark = g.dark;
        const int glow = g.look & Film::kAdds ? Glow(light, dark) : 0;
        gPieces.push_back({ g.look & Film::kAdds ? &GlowOf(film, g.picture, glow) : &film.pictures[g.picture], { true, true }, false, dark, far(middle), gCorners.size(), 6 });
        std::array<Corner, 4> corners;
        for (size_t i = 0; i < 4; i++) { // from the lower left one, to the right and up
            const float x = i == 1 || i == 2 ? 1.f : -1.f, y = i >= 2 ? 1.f : -1.f;
            const bool behind = (g.look & Film::kTrail) && y < 0;
            Corner& p = corners[i];
            for (size_t k = 0; k < 3; k++) p.at[k] = middle[k] - (behind ? along[k] : 0) + right[k] * (co * x - si * y) + above[k] * (si * x + co * y);
            p.uv = { (x > 0) != ((g.look & Film::kFlipS) != 0) ? 1.f : 0.f, (y < 0) != ((g.look & Film::kFlipT) != 0) ? 1.f : 0.f };
            p.light = light;
            if (behind) p.light[3] = (uint8_t)(p.light[3] * g.tail / 255);
        }
        for (const size_t i : { 0, 1, 2, 0, 2, 3 }) gCorners.push_back(corners[i]);
    }
}

// Commands in as many pieces of memory as they need, each branching to the next
struct List {
    static constexpr size_t kPart = 8192;
    Gfx *first = nullptr, *next = nullptr, *end = nullptr;
    Gfx spare = {};
    bool full = false; // there was no memory: what follows is lost

    List() { first = next = (Gfx*)FrameMemory(kPart * sizeof(Gfx)), end = first + kPart, full = first == nullptr; }
    Gfx* Next() {
        if (full) return &spare;
        if (next == end - 1) {
            Gfx* const more = (Gfx*)FrameMemory(kPart * sizeof(Gfx));
            if (more == nullptr) {
                full = true;
                return &spare;
            }
            gSPBranchList(next, more);
            next = more, end = more + kPart;
        }
        return next++;
    }
    void* End() {
        if (first == nullptr) return nullptr;
        gSPEndDisplayList(next); // (the last place of a part is always free)
        return first;
    }
};

int PowerOf(int size) {
    int out = 0;
    while (1 << (out + 1) <= size) out++;
    return out;
}

} // namespace

void* DrawFilms(const std::vector<Screening>& films, const float view[4][4], void* before) {
    gPieces.clear(), gCorners.clear();
    const Place right = { view[0][0], view[1][0], view[2][0] }, above = { view[0][1], view[1][1], view[2][1] };
    Place eye;
    for (int k = 0; k < 3; k++) eye[(size_t)k] = -(view[3][0] * view[k][0] + view[3][1] * view[k][1] + view[3][2] * view[k][2]);
    for (const Screening& one : films) Collect(one, eye, right, above);
    Mtx* const matrix = (Mtx*)FrameMemory(sizeof(Mtx));
    Vtx* vertices = nullptr;
    size_t room = 0;
    if (gPieces.empty() || matrix == nullptr) return before;
    std::stable_sort(gPieces.begin(), gPieces.end(), [](const Piece& a, const Piece& b) { return a.away > b.away; });
    float reach = 1, fine = 32; // (vertices are whole numbers: this many to a unit of the game's)
    for (const Corner& corner : gCorners)
        for (const float v : corner.at) reach = std::max(reach, std::abs(v));
    while (fine > 1.0f / 64 && reach * fine > 32767) fine /= 2;

    List list;
    if (before != nullptr) gSPDisplayList(list.Next(), (Gfx*)before);
    MtxF m = {};
    for (int k = 0; k < 3; k++) m.mf[k][k] = 1 / fine;
    m.mf[3][3] = 1;
    guMtxF2L(m.mf, matrix);
    Port_InterpSubject(films[0].film, nullptr, (unsigned)(fine * 64)); // (Smooth motion doesn't go from one fineness to another)
    gSPMatrix(list.Next(), matrix, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    Port_InterpSubject(nullptr, nullptr, 0);
    gDPPipeSync(list.Next());
    gDPSetCycleType(list.Next(), G_CYC_1CYCLE);
    gDPSetRenderMode(list.Next(), G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    gDPSetTextureLUT(list.Next(), G_TT_NONE);
    gDPSetTextureFilter(list.Next(), G_TF_BILERP);
    gDPSetAlphaCompare(list.Next(), G_AC_NONE);
    gSPClearGeometryMode(list.Next(), G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_CULL_BOTH);
    gSPSetGeometryMode(list.Next(), G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    const Piece* last = nullptr;
    for (const Piece& piece : gPieces) {
        const Image* const image = piece.image;
        if (last == nullptr || image != last->image || piece.clamp != last->clamp) {
            gDPPipeSync(list.Next());
            if (image == nullptr) {
                gDPSetCombineMode(list.Next(), G_CC_SHADE, G_CC_SHADE);
                gSPTexture(list.Next(), 0, 0, 0, G_TX_RENDERTILE, G_OFF);
            } else {
                const int line = (image->width * 2 + 7) >> 3;
                const auto way = [&](size_t k) { return piece.clamp[k] ? G_TX_CLAMP : G_TX_WRAP; };
                gDPSetCombineLERP(list.Next(), SHADE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, SHADE, 0, SHADE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, SHADE, 0);
                gSPTexture(list.Next(), 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
                gDPSetTextureImage(list.Next(), G_IM_FMT_RGBA, G_IM_SIZ_32b, image->width, TextureOf(*image));
                gDPSetTile(list.Next(), G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_LOADTILE, 0, 0, 0, 0, 0, 0, 0);
                gDPLoadSync(list.Next());
                gDPLoadTile(list.Next(), G_TX_LOADTILE, 0, 0, (image->width - 1) << 2, (image->height - 1) << 2);
                gDPPipeSync(list.Next());
                gDPSetTile(list.Next(), G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_RENDERTILE, 0, way(1), PowerOf(image->height), 0, way(0), PowerOf(image->width), 0);
                gDPSetTileSize(list.Next(), G_TX_RENDERTILE, 0, 0, (image->width - 1) << 2, (image->height - 1) << 2);
            }
        }
        if (last == nullptr || piece.front != last->front) {
            if (piece.front) gSPSetGeometryMode(list.Next(), G_CULL_BACK);
            else gSPClearGeometryMode(list.Next(), G_CULL_BACK);
        }
        if (last == nullptr || piece.dark != last->dark) gDPSetEnvColor(list.Next(), piece.dark[0], piece.dark[1], piece.dark[2], 255);
        last = &piece;
        for (size_t from = 0; from < piece.count; from += 30) {
            const size_t count = std::min<size_t>(piece.count - from, 30);
            if (room < count) {
                constexpr size_t kPart = 4096;
                vertices = (Vtx*)FrameMemory(kPart * sizeof(Vtx)), room = kPart;
                if (vertices == nullptr) return list.End();
            }
            for (size_t i = 0; i < count; i++) {
                const Corner& p = gCorners[piece.from + from + i];
                Vtx& v = vertices[i];
                v.v.flag = 0;
                for (size_t k = 0; k < 3; k++) v.v.ob[k] = (short)std::lround(std::clamp(p.at[k] * fine, -32767.0f, 32767.0f));
                const int size[2] = { image != nullptr ? image->width : 0, image != nullptr ? image->height : 0 };
                for (size_t k = 0; k < 2; k++) v.v.tc[k] = (short)std::lround(std::clamp(p.uv[k] * (float)size[k] * 32, -32768.0f, 32767.0f));
                std::copy(p.light.begin(), p.light.end(), v.v.cn);
            }
            __gSPVertex(list.Next(), vertices, (int)count, 0);
            for (int i = 0; i < (int)count; i += 3) gSP1Triangle(list.Next(), i, i + 1, i + 2, 0);
            vertices += count, room -= count;
        }
    }
    gDPPipeSync(list.Next());
    gDPSetCycleType(list.Next(), G_CYC_2CYCLE);
    return list.End();
}

} // namespace Mods
