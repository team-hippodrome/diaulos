// THROWAWAY PROTOTYPE (branch prototype/mod-move-effects): the draft `animation` keys of a mod's move, played over the
// move whose number PORT_MOVE_SHOW names. PORT_MOVE_SHOW="<mod.json>;<move id>;<number>"
#include <nlohmann/json.hpp>
#include <algorithm>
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
void func_84108654(unsigned short script, unsigned short move);
int Port_MoveShow_Scripts(int move, int impact, unsigned short* out); // fragment79_3749B0.c
int Port_MoveShow_Resources(int move, short* out, int n);            // fragment79_372DE0.c
}
namespace {
struct Layer { int from = 0, impact = 0, delay = 0; unsigned mask = ~0u; unsigned tint = 0; };
struct Show { bool on = false; int host = 0, camera[2] = {}, sound[2] = {}, motion = 0; bool own[2] = {}; std::vector<Layer> layers[2]; };
Show gShow; bool gRead = false; const Layer* gLayer = nullptr; int gOrdinal = 0;
int Move(const json& v) { const int n = ShowdownReplay::FindMove(v.get<std::string>()); if (!n) { fprintf(stderr, "[move-show] no move %s\n", v.dump().c_str()); exit(1); } return n; }
const Show& Get() {
    if (gRead) return gShow;
    gRead = true;
    const char* env = getenv("PORT_MOVE_SHOW");
    if (!env) return gShow;
    std::string s = env; const size_t a = s.find(';'), b = s.rfind(';');
    std::ifstream in(s.substr(0, a)); const json file = json::parse(in);
    const json& an = file.at("moves").at(s.substr(a + 1, b - a - 1)).at("animation");
    gShow.host = atoi(s.c_str() + b + 1); gShow.on = true;
    const int from = Move(an.at("from"));
    gShow.motion = an.contains("motion") ? Move(an["motion"]) : from;
    const char* phases[2] = { "startup", "impact" };
    for (int p = 0; p < 2; p++) {
        const json ph = an.value(phases[p], json::object());
        gShow.camera[p] = ph.contains("camera") ? Move(ph["camera"]) : from;
        gShow.sound[p] = ph.contains("sound") ? Move(ph["sound"]) : from;
        json effects = ph.value("effects", json::array({ { { "from", an["from"] } } }));
        for (const json& e : effects) {
            Layer l; l.from = Move(e.at("from")); l.impact = e.contains("phase") ? e["phase"] == "impact" : p;
            l.delay = e.value("delay", 0);
            if (e.contains("layers")) { l.mask = 0; for (int i : e["layers"]) l.mask |= 1u << (i - 1); }
            if (e.contains("color")) l.tint = 0x1000000u | (unsigned)strtoul(e["color"].get<std::string>().c_str() + 1, nullptr, 16);
            gShow.layers[p].push_back(l);
        }
    }
    fprintf(stderr, "[move-show] on for move %d\n", gShow.host);
    return gShow;
}
struct Rgb { int r, g, b; };
// the brightness of the colour stays: black, the tint, white
Rgb Tinted(int r, int g, int b, unsigned t) {
    const float y = std::max({ r, g, b }) / 255.f; const int c[3] = { int(t >> 16 & 255), int(t >> 8 & 255), int(t & 255) }; int o[3];
    for (int i = 0; i < 3; i++) o[i] = (int)(c[i] * y);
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
int Port_MoveShow_Plays(int move, int impact) { const Show& s = Get(); return s.on && move == s.host; }
void Port_MoveShow_Play(int impact) {
    for (const Layer& l : Get().layers[impact]) {
        unsigned short scripts[16]; const int n = Port_MoveShow_Scripts(l.from, l.impact, scripts);
        gLayer = &l; gOrdinal = 0;
        for (int i = 0; i < n; i++) func_84108654(scripts[i], (unsigned short)l.from);
        gLayer = nullptr;
    }
}
// Called for every script command that makes something; 0: left out
int Port_MoveShow_Wants(void) { if (!gLayer) return 1; const int i = gOrdinal++; return i < 32 && (gLayer->mask >> i & 1); }
int Port_MoveShow_Delay(void) { return gLayer ? gLayer->delay : 0; }
unsigned Port_MoveShow_Tint(void) { return gLayer ? gLayer->tint : 0; }
int Port_MoveShow_Camera(int move, int impact) { const Show& s = Get(); return s.on && move == s.host ? s.camera[impact] : move; }
int Port_MoveShow_Motion(int move) { const Show& s = Get(); return s.on && move == s.host ? s.motion : move; }
int Port_MoveShow_Sound(int move, int cue) { const Show& s = Get(); const int to = s.on && move == s.host ? s.sound[cue == 1 || cue == 5 || cue == 11] : move; if (getenv("PORT_MOVE_SHOW_LOG")) fprintf(stderr, "[move-show] sound cue %d of move %d (asked %d)\n", cue, to, move); return to; }
int Port_MoveShow_Load(int move, short* out) {
    const Show& s = Get(); if (!s.on || move != s.host) return 0;
    int n = 0; for (auto& p : s.layers) for (const Layer& l : p) n = Port_MoveShow_Resources(l.from, out, n);
    out[n] = -1; fprintf(stderr, "[move-show] resources"); for (int i = 0; i < n; i++) fprintf(stderr, " %d", out[i]); fprintf(stderr, "\n"); return 1;
}
void Port_MoveShow_TintGfx(void* start, unsigned tint) {
    gLit = true; memset(gStats, 0, sizeof gStats); Tint((Gfx*)start, D_800D0510, tint, false, 0);
    static int said = 0; if (said++ < 4) fprintf(stderr, "[move-show] tinted %ld commands: prim %ld env %ld vtx %ld light %ld lists %ld textures %ld\n", gStats[0], gStats[1], gStats[2], gStats[3], gStats[4], gStats[5], gStats[6]);
    static int calls = 0; if (++calls % 8 == 0) { gFrames.emplace_back(); while (gFrames.size() > 60) { for (void* p : gFrames.front()) free(p); gFrames.pop_front(); } }
}
}
