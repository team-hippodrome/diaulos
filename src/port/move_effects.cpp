// Plays a mod's move effects (move_effects.h) with the game's own battle animation engine: the scripts of the borrowed
// moves run as they are, and what they make remembers the effect it belongs to. PORT_TRACE_MOVE_EFFECTS=1 logs what plays.
#include <ultra64.h>
#include <port_compat.h>

#include "effect_film.h"
#include "mod_model.h"
#include "mods.h"
#include "move_effects.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

extern "C" {
extern Gfx* D_800D0510; // the display list being built
// The game's tables of moves (fragment79_3749B0.c, fragment79_372DE0.c)
int Port_EffectWords(int move, int phase, unsigned short* words, int most); // -1: the move has no such phase
int Port_EffectFiles(int move, short* files, int most);
int Port_EffectFileEntry(const void* table, int index, int* id, void** data); // 0: no more
void Port_EffectOwner(int anchor, float* place, int* yaw); // where the Pokémon the effect is for stands, or a place of it
void BattleAnimScript_Run(unsigned short script, unsigned short move);
int Port_StartEffectCode(unsigned short word); // 0: a beam of this kind is there, so that one only has to add to it
void BattleAnim_StartEffect4DoubleTextureTrail_Emit(void);
uint64_t Port_RouteTick(void);
void Gfx_GetDisplayListRange(void** list, s32* size); // what is written of this frame's own list
}

using namespace MoveEffects;

namespace {

constexpr int kSlots = 30, kBeams = 4, kMostFiles = 15, kMostWords = 32;
constexpr unsigned kCode = 0x2000; // a word from here on is code of the game's, below it a script
constexpr unsigned kPsybeam = 0x3000;

struct Bound {
    int move = 0; // 0: the record shows none
    std::string id; // the move it is in the battle
    std::shared_ptr<const Show> show;
};
Bound gSlots[kSlots], gNow; // by record; the one on the screen

struct Code { // waiting
    unsigned short word;
    int wait;
    const Effect* effect;
};
struct Playing {
    const Effect* effect;
    int frame; // below 0: waiting
    float place[3];
    int yaw;
};
std::vector<Code> gCode;
std::vector<Playing> gPlaying;

const Effect* gStarting = nullptr; // whose scripts are running
int gLayer = 0;                    // how many layers it has come past
const Effect* gDrawing = nullptr;  // whose model is being drawn
std::map<std::pair<const Effect*, int>, std::array<float, 3>> gPlaces; // of parts of models, as last drawn
const Effect* gBeams[kBeams];
std::set<const Effect*> gNoRoom;   // effects whose files can't be loaded with the others
std::map<std::pair<const Effect*, int>, void*> gAssets; // what two of the loaded files have under one number

bool IsOwn(const Effect& effect) { // not one of the game's
    return effect.model != nullptr || effect.film != nullptr;
}

const Show* Of(int move) {
    return gNow.show != nullptr && gNow.move == move ? gNow.show.get() : nullptr;
}

bool HasPhase(int move, int phase) {
    unsigned short words[kMostWords];
    return Port_EffectWords(move, phase, words, kMostWords) > 0;
}

bool HasCharge(const Show& show) {
    return std::any_of(show.effects.begin(), show.effects.end(), [](const auto& e) { return e->plays == PORT_EFFECTS_CHARGE && (IsOwn(*e) || HasPhase(e->from, e->phase)); });
}

// ---- color ----

// Black stays black and white white; what is between takes the color, as bright and as gray as it was
void Painted(int color, unsigned char* rgb) {
    const float r = rgb[0], g = rgb[1], b = rgb[2], top = std::max({ r, g, b });
    const float gray = top > 0 ? std::min({ r, g, b }) / top : 0, bright = (0.7f * top + 0.3f * (0.299f * r + 0.587f * g + 0.114f * b)) / 255;
    for (int k = 0; k < 3; k++) {
        const float own = (float)(color >> (16 - 8 * k) & 255);
        rgb[k] = (unsigned char)((own + (255 - own) * gray) * bright);
    }
}

struct Painter {
    const int color;
    bool lit; // (a vertex then has a normal where its color would be)

    static unsigned Op(const Gfx& g) { return (unsigned)(g.words.w0 >> 24) & 255; }
    // A host pointer: the renderer resolves other addresses itself, when it gets to them
    static bool Known(uintptr_t address) { return address >= 0x100000000ull || (sizeof(void*) == 4 && address >= 0x10000); }

    template <class T> T* Copy(const void* from, size_t count) {
        T* const to = (T*)Mods::FrameMemory(count * sizeof(T));
        if (to != nullptr) memcpy((void*)to, from, count * sizeof(T));
        return to;
    }

    // A list the commands call is the game's: they get a painted copy. Not so a place in the frame's own list, where the
    // materials of a model branch to each other: that part is painted where it is, and its last branch is not set yet
    Gfx* Called(Gfx* list, int depth) {
        void* own;
        s32 size;
        Gfx_GetDisplayListRange(&own, &size);
        if ((uint8_t*)list >= (uint8_t*)own && (uint8_t*)list <= (uint8_t*)own + size) return list;
        constexpr size_t kLongest = 8192;
        size_t n = 0;
        while (n < kLongest && Op(list[n]) != (unsigned char)G_ENDDL && !(Op(list[n]) == (unsigned char)G_DL && (list[n].words.w0 >> 16 & 255) != 0)) n++;
        Gfx* const copy = n < kLongest ? Copy<Gfx>(list, n + 1) : nullptr;
        if (copy == nullptr) return list;
        Paint(copy, copy + n + 1, depth);
        return copy;
    }

    void Paint(Gfx* g, Gfx* end, int depth = 0) {
        for (; g < end; g++) {
            const uintptr_t w0 = g->words.w0, w1 = g->words.w1;
            switch (Op(*g)) {
                case (unsigned char)G_SETPRIMCOLOR:
                case (unsigned char)G_SETENVCOLOR: {
                    unsigned char c[3] = { (unsigned char)(w1 >> 24), (unsigned char)(w1 >> 16), (unsigned char)(w1 >> 8) };
                    Painted(color, c);
                    g->words.w1 = (uint32_t)c[0] << 24 | (uint32_t)c[1] << 16 | (uint32_t)c[2] << 8 | (w1 & 255);
                    break;
                }
                case (unsigned char)G_GEOMETRYMODE:
                    if ((w0 & G_LIGHTING) == 0) lit = false; // (the bits that stay, and those that are added)
                    if ((w1 & G_LIGHTING) != 0) lit = true;
                    break;
                case (unsigned char)G_VTX: {
                    const size_t count = w0 >> 12 & 255;
                    if (lit || !Known(w1)) break;
                    Vtx* const v = Copy<Vtx>((const void*)w1, count);
                    if (v == nullptr) break;
                    for (size_t i = 0; i < count; i++) Painted(color, v[i].v.cn);
                    g->words.w1 = (uintptr_t)v;
                    break;
                }
                case (unsigned char)G_MOVEMEM: {
                    if ((w0 & 255) != G_MV_LIGHT || (w0 >> 8 & 255) * 8 < G_MVO_L0 || !Known(w1)) break;
                    Light* const light = Copy<Light>((const void*)w1, 1);
                    if (light == nullptr) break;
                    Painted(color, light->l.col);
                    memcpy(light->l.colc, light->l.col, 3);
                    g->words.w1 = (uintptr_t)light;
                    break;
                }
                case (unsigned char)G_DL:
                    if (depth < 8 && Known(w1)) g->words.w1 = (uintptr_t)Called((Gfx*)w1, depth + 1);
                    break;
            }
        }
    }
};

void Start(const Effect& effect) {
    if (gNoRoom.count(&effect) != 0) return;
    if (IsOwn(effect)) { // (a film knows when the attack strikes in it: that is at the beginning of the phase)
        Playing p{ &effect, (effect.film != nullptr ? effect.film->lead : 0) - effect.delay, {}, 0 };
        Port_EffectOwner(effect.anchor, p.place, &p.yaw);
        gPlaying.push_back(p);
        return;
    }
    unsigned short words[kMostWords];
    const int count = Port_EffectWords(effect.from, effect.phase, words, kMostWords);
    gStarting = &effect, gLayer = 0;
    for (int i = 0; i < count; i++) {
        if (words[i] < kCode) BattleAnimScript_Run(words[i], (unsigned short)effect.from);
        else if (Port_MoveEffects_WantsSpawn()) gCode.push_back({ words[i], effect.delay, &effect });
    }
    gStarting = nullptr;
}

} // namespace

namespace MoveEffects {

void Bind(int slot, int move, const std::string& id, std::shared_ptr<const Show> show) {
    if (slot >= 0 && slot < kSlots) gSlots[slot] = { move, id, std::move(show) };
}

int ChargeAnimation(const Show& show) {
    if (!HasCharge(show)) return 0;
    static constexpr std::pair<int, int> kCharges[] = { { 0xD, 0x16 }, { 0x4C, 0x17 }, { 0x82, 0x18 }, { 0x8F, 0x19 } }; // (Fly and Dig take their user away)
    const auto of = [&](int move) {
        for (const auto& [own, animation] : kCharges)
            if (own == move) return animation;
        return 0;
    };
    for (const auto& e : show.effects)
        if (e->plays == PORT_EFFECTS_CHARGE && of(e->from) != 0) return of(e->from);
    return of(show.motion) != 0 ? of(show.motion) : of(show.from) != 0 ? of(show.from) : 0x17;
}

} // namespace MoveEffects

extern "C" void Port_MoveEffects_RecordPresented(int slot) {
    if (slot < 0 || slot >= kSlots || gSlots[slot].move == 0) return; // (a move goes on while the next records are read out)
    gNow = std::move(gSlots[slot]);
    gSlots[slot] = {};
}

extern "C" void Port_MoveEffects_Reset(void) {
    for (Bound& b : gSlots) b = {};
    gNow = {};
    gPlaces.clear();
    Port_MoveEffects_Stop();
    Port_MoveEffects_BeamsReset();
}

extern "C" int Port_MoveEffects_Motion(int move) {
    const Show* const show = Of(move);
    return show != nullptr ? show->motion : move;
}

extern "C" const void* Port_MoveEffects_Record(int move, int species, const void* record) {
    static const bool trace = getenv("PORT_TRACE_MOVE_EFFECTS") != nullptr;
    static std::array<unsigned char, 0x14> own;
    std::memcpy(own.data(), record, own.size());
    const bool changed = gNow.move == move && Mods::LaterMoveRecord(species, gNow.id, Port_MoveEffects_Motion(move), own.data());
    if (trace) fprintf(stderr, "[effects] %s: clip %d, lands on frame %d\n", gNow.move == move ? gNow.id.c_str() : "?", own[0], own[11]);
    return changed ? own.data() : record;
}

extern "C" int Port_MoveEffects_Camera(int move, int phase) {
    const Show* const show = Of(move);
    return show != nullptr ? show->camera[phase] : phase == PORT_EFFECTS_CHARGE ? 0 : move;
}

// The cues are the game's (Audio_PlayMoveSound): 4 is the charge turn's, 1, 5 and 11 are for the one that is hit
extern "C" int Port_MoveEffects_Sound(int move, unsigned* cue) {
    const Show* const show = Of(move);
    if (show == nullptr) return move;
    if (*cue != 4) return show->sound[*cue == 1 || *cue == 5 || *cue == 11 ? PORT_EFFECTS_IMPACT : PORT_EFFECTS_STARTUP];
    if (!HasCharge(*show)) return move;
    const int sound = show->sound[PORT_EFFECTS_CHARGE];
    if (!HasPhase(sound, PORT_EFFECTS_CHARGE)) *cue = 0; // (it has only the one of the attack)
    return sound;
}

extern "C" int Port_MoveEffects_Resources(int move, short* files) {
    const Show* const show = Of(move);
    gNoRoom.clear(), gAssets.clear();
    if (show == nullptr) return 0;
    int count = 0;
    const auto add = [&](int from) {
        short own[kMostFiles + 1];
        const int n = Port_EffectFiles(from, own, kMostFiles);
        int after = count;
        for (int i = 0; i < n; i++) {
            if (std::find(files, files + count, own[i]) != files + count) continue;
            if (after == kMostFiles) return false;
            files[after++] = own[i];
        }
        count = after;
        return true;
    };
    for (const auto& effect : show->effects) {
        if (IsOwn(*effect) || add(effect->from)) continue;
        gNoRoom.insert(effect.get());
        fprintf(stderr, "[mods] %s: an effect is left out: the move borrows from too many others\n", show->name.c_str());
    }
    if (!HasCharge(*show)) add(move); // (its own charge turn, if it has one)
    files[count] = -1;
    return 1;
}

extern "C" void Port_MoveEffects_Loaded(void* const* tables, const short* files) {
    gAssets.clear();
    if (gNow.show == nullptr) return;
    std::map<int, int> times;
    const auto each = [&](const void* table, auto&& found) {
        int id;
        void* data;
        for (int i = 0; Port_EffectFileEntry(table, i, &id, &data); i++) found(id, data);
    };
    for (int i = 0; files[i] != -1 && tables[i] != nullptr; i++) each(tables[i], [&](int id, void*) { times[id]++; });
    for (const auto& effect : gNow.show->effects) {
        short own[kMostFiles + 1];
        const int n = !IsOwn(*effect) ? Port_EffectFiles(effect->from, own, kMostFiles) : 0;
        for (int i = 0; files[i] != -1 && tables[i] != nullptr; i++) {
            if (std::find(own, own + n, files[i]) == own + n) continue;
            each(tables[i], [&](int id, void* data) {
                if (times[id] > 1) gAssets[{ effect.get(), id }] = data;
            });
        }
    }
}

extern "C" void* Port_MoveEffects_Asset(unsigned effect, int id, void* otherwise) {
    if (effect == 0 || gAssets.empty()) return otherwise;
    const auto own = gAssets.find({ Find(effect), id });
    return own != gAssets.end() ? own->second : otherwise;
}

extern "C" int Port_MoveEffects_Play(int move, int phase) {
    const Show* const show = Of(move);
    if (show == nullptr || (phase == PORT_EFFECTS_CHARGE && !HasCharge(*show))) return 0;
    static const bool trace = getenv("PORT_TRACE_MOVE_EFFECTS") != nullptr;
    if (trace) fprintf(stderr, "[effects] %s: phase %d at %llu\n", show->name.c_str(), phase, (unsigned long long)Port_RouteTick());
    for (const auto& effect : show->effects)
        if (effect->plays == phase) Start(*effect);
    return 1;
}

extern "C" void Port_MoveEffects_Tick(void) {
    for (Playing& p : gPlaying) p.frame++;
    const auto over = [](const Playing& p) { return p.frame >= (p.effect->film != nullptr ? p.effect->film->length : p.effect->model->clips[0].frames); };
    gPlaying.erase(std::remove_if(gPlaying.begin(), gPlaying.end(), over), gPlaying.end());
    std::vector<Code> waiting;
    waiting.swap(gCode);
    for (Code& code : waiting) {
        if (code.wait-- > 0) {
            gCode.push_back(code);
            continue;
        }
        gStarting = code.effect;
        if (!Port_StartEffectCode(code.word) && code.word == kPsybeam) BattleAnim_StartEffect4DoubleTextureTrail_Emit();
        gStarting = nullptr;
    }
}

extern "C" void Port_MoveEffects_Stop(void) {
    gCode.clear();
    gPlaying.clear();
}

extern "C" int Port_MoveEffects_WantsSpawn(void) {
    if (gStarting == nullptr) return 1;
    const int layer = gLayer++;
    return layer < 32 && (gStarting->layers >> layer & 1);
}

extern "C" unsigned Port_MoveEffects_Current(int* delay) {
    if (gStarting == nullptr) return 0;
    if (delay != nullptr) *delay = gStarting->delay;
    return gStarting->number;
}

extern "C" float Port_MoveEffects_Scale(unsigned effect) {
    const Effect* const e = Find(effect);
    return e != nullptr ? e->scale : 1.0f;
}

extern "C" void Port_MoveEffects_Paint(unsigned effect, unsigned char* rgb) {
    const Effect* const e = Find(effect);
    if (e != nullptr && e->color >= 0) Painted(e->color, rgb);
}

extern "C" void Port_MoveEffects_PaintList(unsigned effect, void* from, int lit) {
    const Effect* const e = Find(effect);
    if (e != nullptr && e->color >= 0) Painter{ e->color, lit != 0 }.Paint((Gfx*)from, D_800D0510);
}

extern "C" void Port_MoveEffects_DrawingModel(unsigned effect) {
    gDrawing = Find(effect);
}

extern "C" void Port_MoveEffects_TurnPart(int part, short* rotation) {
    if (gDrawing == nullptr) return;
    const auto turn = gDrawing->rotate.find(part);
    if (turn != gDrawing->rotate.end()) rotation[2] = (short)(rotation[2] + turn->second);
}

extern "C" void Port_MoveEffects_PartAt(int part, const float* place) {
    if (gDrawing != nullptr) gPlaces[{ gDrawing, part }] = { place[0], place[1], place[2] };
}

extern "C" void Port_MoveEffects_BeamsReset(void) {
    std::fill(std::begin(gBeams), std::end(gBeams), nullptr);
}

extern "C" void Port_MoveEffects_BeamSpawned(int slot, unsigned char* prim, unsigned char* env, unsigned char* glow) {
    gBeams[slot] = gStarting;
    if (gStarting == nullptr || gStarting->color < 0) return;
    for (int k = 0; k < 3; k++) {
        const int own = gStarting->color >> (16 - 8 * k) & 255;
        prim[k] = (unsigned char)(own + (255 - own) * 3 / 4);
        env[k] = (unsigned char)own;
        if (glow[3] != 0) glow[k] = (unsigned char)own;
    }
}

extern "C" int Port_MoveEffects_BeamFrom(int slot, float* place) {
    const Effect* const beam = gBeams[slot];
    if (beam == nullptr || beam->beamFrom == nullptr) return 0;
    const auto at = gPlaces.find({ beam->beamFrom, beam->beamPart });
    if (at == gPlaces.end()) return 0;
    memcpy(place, at->second.data(), sizeof(float) * 3);
    return 1;
}

extern "C" void* Port_MoveEffects_Models(const float view[4][4]) {
    static std::vector<Mods::Screening> films; // (they come last, and are drawn together: one sees through them)
    void* list = nullptr;
    films.clear();
    for (const Playing& p : gPlaying) {
        if (p.frame < 0) continue;
        if (p.effect->film != nullptr) films.push_back({ p.effect->film.get(), p.frame, { p.place[0], p.place[1], p.place[2] }, (float)p.yaw * 6.2831853f / 65536, p.effect->scale });
        else if (void* const own = Mods::DrawEffect(p.effect, *p.effect->model, p.frame, p.place, (float)p.yaw * 6.2831853f / 65536, p.effect->scale, list)) list = own;
    }
    return films.empty() ? list : Mods::DrawFilms(films, view, list);
}
