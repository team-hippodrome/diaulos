// THROWAWAY PROTOTYPE (branch prototype/mod-move-effects): the draft `animation` keys of a mod's move, played over the
// moves whose numbers PORT_MOVE_SHOW names. PORT_MOVE_SHOW="<mod.json>;<move id>;<number>", several with | between them
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <ultra64.h>
#include <port_compat.h>
#include "showdown_replay.h"
using nlohmann::json;
extern "C" {
extern Gfx* D_800D0510;
unsigned long long Port_AudioTick(void);
void func_84108654(unsigned short script, unsigned short move);
int Port_MoveShow_Scripts(int move, int impact, unsigned short* out); // fragment79_3749B0.c
int Port_MoveShow_Resources(int move, short* out, int n);            // fragment79_372DE0.c
int func_841051D8(unsigned short word, unsigned short move);          // plays a script or a code effect
void BattleAnim_StartEffect4DoubleTextureTrail_Emit(void);
}
namespace {
struct Show;
struct Layer { const Show* show = nullptr; int from = 0, impact = 0, delay = 0; unsigned mask = ~0u; unsigned tint = 0; std::string id, atEffect; int atPart = -1; std::map<int, int> rotate; mutable std::map<int, std::array<float, 3>> places; };
struct Show { bool on = false; int host = 0, camera[2] = {}, sound[2] = {}, motion = 0; bool own[2] = {}; std::vector<Layer> layers[2]; };
std::map<int, Show> gShows; const Show* gShow = nullptr; bool gRead = false; std::vector<const Layer*> gLayers; const Layer* gLayer = nullptr; int gOrdinal = 0;
int Move(const json& v) { const int n = ShowdownReplay::FindMove(v.get<std::string>()); if (!n) { fprintf(stderr, "[move-show] no move %s\n", v.dump().c_str()); exit(1); } return n; }
void Read(const std::string& s) {
    const size_t a = s.find(';'), b = s.rfind(';');
    std::ifstream in(s.substr(0, a)); const json file = json::parse(in);
    const json& an = file.at("moves").at(s.substr(a + 1, b - a - 1)).at("animation");
    Show& show = gShows[atoi(s.c_str() + b + 1)]; show.host = atoi(s.c_str() + b + 1); show.on = true;
    const int from = Move(an.at("from"));
    show.motion = an.contains("motion") ? Move(an["motion"]) : from;
    const char* phases[2] = { "startup", "impact" };
    for (int p = 0; p < 2; p++) {
        const json ph = an.value(phases[p], json::object());
        show.camera[p] = ph.contains("camera") ? Move(ph["camera"]) : from;
        show.sound[p] = ph.contains("sound") ? Move(ph["sound"]) : from;
        json effects = ph.value("effects", json::array({ { { "from", an["from"] } } }));
        for (const json& e : effects) {
            Layer l; l.from = Move(e.at("from")); l.impact = e.contains("phase") ? e["phase"] == "impact" : p;
            l.delay = e.value("delay", 0);
            if (e.contains("layers")) { l.mask = 0; for (int i : e["layers"]) l.mask |= 1u << (i - 1); }
            if (e.contains("color")) l.tint = 0x1000000u | (unsigned)strtoul(e["color"].get<std::string>().c_str() + 1, nullptr, 16);
            l.id = e.value("id", "");
            if (e.contains("rotate")) for (auto& [part, degrees] : e["rotate"].items()) l.rotate[atoi(part.c_str())] = (int)(degrees.get<double>() * 65536 / 360);
            if (e.contains("at")) { l.atEffect = e["at"].at("effect"); l.atPart = e["at"].at("part"); }
            show.layers[p].push_back(l);
        }
    }
    fprintf(stderr, "[move-show] on for move %d\n", show.host);
    for (auto& p : show.layers) for (Layer& l : p) { l.show = &show; gLayers.push_back(&l); }
}
// the mod's move played over this move number, or null
const Show* Of(int move) {
    if (!gRead) {
        gRead = true; const char* env = getenv("PORT_MOVE_SHOW"); std::string all = env ? env : "";
        for (size_t i = 0, n; i < all.size(); i = n + 1) { n = std::min(all.find('|', i), all.size()); Read(all.substr(i, n - i)); }
    }
    auto i = gShows.find(move); return i == gShows.end() ? nullptr : &i->second;
}
struct Rgb { int r, g, b; };
// black, the tint, white: how bright and how grey the colour is stays
Rgb Tinted(int r, int g, int b, unsigned t) {
    const float top = std::max({ r, g, b }), grey = top > 0 ? std::min({ r, g, b }) / top : 0, y = (0.7f * top + 0.3f * (0.299f * r + 0.587f * g + 0.114f * b)) / 255.f;
    const int c[3] = { int(t >> 16 & 255), int(t >> 8 & 255), int(t & 255) }; int o[3];
    for (int i = 0; i < 3; i++) o[i] = (int)((c[i] + (255 - c[i]) * grey) * y);
    return { o[0], o[1], o[2] };
}
std::deque<std::vector<void*>> gFrames(1);
void* Keep(size_t n) { void* p = malloc(n); gFrames.back().push_back(p); return p; }
long gStats[8];
void Tint(Gfx* g, Gfx* end, unsigned t, bool copy, int depth);
Gfx* TintedList(const Gfx* list, unsigned t, int depth) {
    size_t n = 0; while ((list[n].words.w0 >> 24 & 255) != 0xDF && !((list[n].words.w0 >> 24 & 255) == 0xDE && (list[n].words.w0 >> 16 & 255)) && n < 4000) n++;
    Gfx* out = (Gfx*)Keep((n + 1) * sizeof(Gfx)); memcpy(out, list, (n + 1) * sizeof(Gfx)); Tint(out, out + n + 1, t, true, depth + 1); return out;
}
bool gLit = false;
void Tint(Gfx* g, Gfx* end, unsigned t, bool, int depth) {
    for (; g < end; g++) {
        const unsigned op = g->words.w0 >> 24 & 255; gStats[0]++;
        if (op == 0xFA || op == 0xFB) { gStats[op == 0xFA ? 1 : 2]++;
            const unsigned c = (unsigned)g->words.w1; const Rgb x = Tinted(c >> 24, c >> 16 & 255, c >> 8 & 255, t);
            g->words.w1 = (unsigned)(x.r << 24 | x.g << 16 | x.b << 8 | (c & 255));
        } else if (op == 0xD9) { const unsigned clear = ~(g->words.w0 & 0xFFFFFF), set = (unsigned)g->words.w1; if (set & 0x20000) gLit = true; else if (clear & 0x20000) gLit = false;
        } else if (op == 0x01 && !gLit) { gStats[3]++;
            const int n = g->words.w0 >> 12 & 255; Vtx* v = (Vtx*)Keep(n * sizeof(Vtx)); memcpy(v, (void*)g->words.w1, n * sizeof(Vtx));
            for (int i = 0; i < n; i++) { auto* c = v[i].v.cn; const Rgb x = Tinted(c[0], c[1], c[2], t); c[0] = x.r; c[1] = x.g; c[2] = x.b; }
            g->words.w1 = (uintptr_t)v;
        } else if (op == 0xDC && (g->words.w0 & 255) == 10) { gStats[4]++; // G_MV_LIGHT
            Light* l = (Light*)Keep(sizeof(Light)); memcpy(l, (void*)g->words.w1, sizeof(Light)); 
            if ((g->words.w0 >> 8 & 255) >= 6) { const Rgb x = Tinted(l->l.col[0], l->l.col[1], l->l.col[2], t); l->l.col[0] = l->l.colc[0] = x.r; l->l.col[1] = l->l.colc[1] = x.g; l->l.col[2] = l->l.colc[2] = x.b; g->words.w1 = (uintptr_t)l; }
        } else if (op == 0xDE && g->words.w1 > 0x10000 && !(g->words.w0 >> 16 & 255) && depth < 6) { gStats[5]++; g->words.w1 = (uintptr_t)TintedList((Gfx*)g->words.w1, t, depth);
        } else if (op == 0xFD) { gStats[6]++; }
    }
}
} // namespace
extern "C" {
// a spawn's portTint: 1 + the effect's index, over both phases
static const Layer* LayerOf(unsigned handle) { return handle == 0 || handle > gLayers.size() ? nullptr : gLayers[handle - 1]; }
static unsigned HandleOf(const Layer* l) { for (size_t i = 0; i < gLayers.size(); i++) if (gLayers[i] == l) return (unsigned)i + 1; return 0; }
static const Layer* gModel = nullptr;
void Port_MoveShow_Model(unsigned handle) { gModel = LayerOf(handle); }
void Port_MoveShow_Part(int part, short* rotation) { if (gModel) if (auto i = gModel->rotate.find(part); i != gModel->rotate.end()) rotation[2] = (short)(rotation[2] + i->second); }
void Port_MoveShow_PartAt(int part, const float* at) { if (gModel) gModel->places[part] = { at[0], at[1], at[2] }; }
// code effects: started by hand, so that each one can wait, and so that a second borrow of Psybeam's beam adds to the first
struct Code { int word, wait; const Layer* layer; };
static std::vector<Code> gCode; static const Layer* gTrail[4]; static int gBeams = 0;
int Port_MoveShow_TrailKeep(void) { if (!gLayer) for (auto& t : gTrail) t = nullptr; return 0; }
void Port_MoveShow_TrailSpawn(int slot, unsigned char* prim, unsigned char* env, unsigned char* halo) {
    gTrail[slot] = gLayer;
    if (!gLayer || !gLayer->tint) return;
    const unsigned t = gLayer->tint; const int c[3] = { int(t >> 16 & 255), int(t >> 8 & 255), int(t & 255) };
    for (int i = 0; i < 3; i++) { prim[i] = c[i] + (255 - c[i]) * 3 / 4; env[i] = c[i]; if (halo[3]) halo[i] = c[i]; }
}
int Port_MoveShow_TrailFrom(int slot, float* at) {
    if (!gTrail[slot] || gTrail[slot]->atPart < 0) return 0;
    for (auto& p : gTrail[slot]->show->layers) for (const Layer& l : p) if (l.id == gTrail[slot]->atEffect) if (auto i = l.places.find(gTrail[slot]->atPart); i != l.places.end()) { memcpy(at, i->second.data(), 12); return 1; }
    return 0;
}
void Port_MoveShow_Tick(void) {
    for (size_t i = 0; i < gCode.size();) {
        if (gCode[i].wait-- > 0) { i++; continue; }
        gLayer = gCode[i].layer;
        if (gCode[i].word == 0x3000 && gBeams++) BattleAnim_StartEffect4DoubleTextureTrail_Emit(); else func_841051D8(gCode[i].word, gLayer->from);
        gLayer = nullptr; gCode.erase(gCode.begin() + i);
    }
}
int Port_MoveShow_Plays(int move, int impact) { const Show* s = Of(move); if (s) gShow = s; return s != nullptr; }
void Port_MoveShow_Play(int impact) {
    if (getenv("PORT_MOVE_SHOW_LOG")) fprintf(stderr, "[move-show] phase %d at %llu\n", impact, Port_AudioTick());
    for (const Layer& l : gShow->layers[impact]) {
        unsigned short scripts[16]; const int n = Port_MoveShow_Scripts(l.from, l.impact, scripts);
        gLayer = &l; gOrdinal = 0;
        if (!impact && &l == &gShow->layers[0].front()) gBeams = 0;
        for (int i = 0; i < n; i++) {
            if (scripts[i] < 0x2000) func_84108654(scripts[i], (unsigned short)l.from);
            else if (l.mask >> gOrdinal++ & 1) gCode.push_back({ scripts[i], l.delay, &l });
        }
        gLayer = nullptr;
    }
}
// Called for every script command that makes something; 0: left out
int Port_MoveShow_Wants(void) { if (!gLayer) return 1; const int i = gOrdinal++; return i < 32 && (gLayer->mask >> i & 1); }
static unsigned HandleOf(const Layer* l);
int Port_MoveShow_Delay(void) { return gLayer ? gLayer->delay : 0; }
unsigned Port_MoveShow_Tint(void) { return HandleOf(gLayer); }
int Port_MoveShow_Camera(int move, int impact) { const Show* s = Of(move); return s ? s->camera[impact] : move; }
int Port_MoveShow_Motion(int move) { const Show* s = Of(move); return s ? s->motion : move; }
int Port_MoveShow_Sound(int move, int cue) { const Show* s = Of(move); const int to = s ? s->sound[cue == 1 || cue == 5 || cue == 11] : move; if (getenv("PORT_MOVE_SHOW_LOG")) fprintf(stderr, "[move-show] sound cue %d of move %d (asked %d) at %llu\n", cue, to, move, Port_AudioTick()); return to; }
int Port_MoveShow_Load(int move, short* out) {
    const Show* s = Of(move); if (!s) return 0;
    int n = 0; for (auto& p : s->layers) for (const Layer& l : p) n = Port_MoveShow_Resources(l.from, out, n);
    out[n] = -1; fprintf(stderr, "[move-show] resources"); for (int i = 0; i < n; i++) fprintf(stderr, " %d", out[i]); fprintf(stderr, "\n"); return 1;
}
static bool gSprite = false;
void Port_MoveShow_TintGfx(void* start, unsigned handle) {
    const unsigned tint = LayerOf(handle) ? LayerOf(handle)->tint : 0; if (!tint) return;
    gLit = !gSprite; memset(gStats, 0, sizeof gStats); Tint((Gfx*)start, D_800D0510, tint, false, 0);
    static int said = 0; if (said++ < 4) fprintf(stderr, "[move-show] tinted %ld commands: prim %ld env %ld vtx %ld light %ld lists %ld textures %ld\n", gStats[0], gStats[1], gStats[2], gStats[3], gStats[4], gStats[5], gStats[6]);
    static int calls = 0; if (++calls % 8 == 0) { gFrames.emplace_back(); while (gFrames.size() > 60) { for (void* p : gFrames.front()) free(p); gFrames.pop_front(); } }
}
void Port_MoveShow_TintSprite(void* start, unsigned handle) { gSprite = true; Port_MoveShow_TintGfx(start, handle); gSprite = false; }
}
