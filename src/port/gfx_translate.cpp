// Translation of raw N64 display lists (as found in ROM-loaded assets) into host Gfx.
//
// Assets keep their original format: 8-byte big-endian F3DEX2 commands, 32-bit addresses (segment-relative
// 0x0Nxxxxxx or fragment link addresses 0x8Nxxxxxx), big-endian Vtx/Mtx. Fast3D consumes 16-byte host Gfx with
// real pointers. Other ports convert at asset-extraction time (Torch / ZAPD for the O2R format); here the same
// conversion happens the first time a list is drawn, and results are cached until the segment or fragment maps
// change (which is when raw pointers can start meaning something else).
#include <ultra64.h>
#include <port_compat.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include "port_platform.h"
#include "interp.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <unordered_map>
#include <vector>
#include "DiaulosPort.h"
#include "data_lift.h"

extern "C" {
struct PortMemoryMap {
    uintptr_t vaddr;
    size_t size;
};
extern PortMemoryMap gSegments[16];
extern PortMemoryMap gFragments[240];
uintptr_t Memmap_GetSegmentVaddr(uintptr_t mask);
uintptr_t Memmap_GetFragmentVaddr(void* addr);
}

extern "C" unsigned char gPortHeap[96 * 1024 * 1024]; // the game's main pool (stubs.c)

namespace {

uintptr_t gListSegs[16]; // see TranslateList: segment bases set inside the lists being translated
std::mutex gLock;
std::unordered_map<const void*, Gfx*> gCache;
std::unordered_map<const void*, void*> gDescCache; // Port_ConvertDesc
std::unordered_map<const void*, void*> gPaletteDescCache; // Port_PaletteDescAt
// Translated lists, vertices and matrices. When the cache is dropped the arena is retired, not freed: lists built
// from it may still be queued for the renderer, so it is freed once a few frames have been rendered since
// (Port_GfxFrameDone). Without this every flush kept a full copy of the scene (gigabytes within minutes in battle).
//
// A retired translation can still be pointed at long after that: game code that writes a display-list command (a G_DL
// of gSPDisplayList) through Port_GfxPrepareDL stores the translation's address, and a list the game builds once and
// draws for as long as its scene lasts (a model's list in the game heap, a lifted list patched in place) keeps that
// address across any number of cache flushes. Freeing such a translation left the list calling freed memory that the
// host allocator soon gave to something else (a log line, asset data): garbage opcodes, then a wild jump, in whatever
// run happened to reuse the block first. So an arena past its grace period is only freed after a sweep (SweepRetired)
// that finds no pointer into a translation in the game heap or in lifted data; those stay until nothing points at them.
std::deque<std::vector<uint8_t>> gArena;
size_t gArenaBytes = 0;
uint64_t gFramesDone = 0;
std::deque<std::pair<uint64_t, std::deque<std::vector<uint8_t>>>> gRetired; // frame count when retired, arena
std::deque<std::vector<uint8_t>> gDue;      // retired translations past the grace period, waiting for a sweep
size_t gDueBytes = 0;
std::deque<std::vector<uint8_t>> gPinned;   // translations the last sweep found still referenced
uint64_t gLastSweep = 0;
std::mutex gSweepLock;                       // one sweep at a time (it runs without gLock)
// PORT_ARENA_STRESS=1 (debugging): a short grace period, a sweep every few frames, and freed translations are filled
// with 0xA5, so a list that still points at one fails at once and the same way in every run instead of when the
// allocator happens to reuse the block.
const bool kStress = getenv("PORT_ARENA_STRESS") != nullptr;
const uint64_t kRetireFrames = kStress ? 1 : 4;  // rendered frames before a retired arena is swept
constexpr size_t kArenaLimit = 32u << 20;       // vertices and matrices are translated on every use: retire when larger
constexpr size_t kSweepBytes = 16u << 20;       // retired bytes that call for a sweep
constexpr uint64_t kSweepFrames = 600;          // rendered frames after which retired bytes are swept anyway

// The pointers into a set of translations found in memory the game writes its lists to.
struct PointerIndex {
    struct Range { uintptr_t lo, hi; size_t idx; };
    std::vector<Range> ranges;   // sorted by address
    std::vector<char> hit;       // per translation: something points into it
    std::vector<size_t> work;    // newly hit translations whose own contents are still to be read
    uintptr_t lo = UINTPTR_MAX, hi = 0;

    explicit PointerIndex(const std::vector<std::vector<uint8_t>*>& v) : hit(v.size(), 0) {
        for (size_t i = 0; i < v.size(); i++) {
            if (v[i]->empty()) continue;
            uintptr_t a = (uintptr_t)v[i]->data();
            ranges.push_back({ a, a + v[i]->size(), i });
            lo = std::min(lo, a);
            hi = std::max(hi, a + v[i]->size());
        }
        std::sort(ranges.begin(), ranges.end(), [](const Range& a, const Range& b) { return a.lo < b.lo; });
    }
    // every aligned 8-byte word of [p, p + n) that points into a translation
    void Scan(const void* p, size_t n) {
        if (ranges.empty()) return;
        const uintptr_t* w = (const uintptr_t*)(((uintptr_t)p + 7) & ~(uintptr_t)7);
        const uintptr_t* e = (const uintptr_t*)(((uintptr_t)p + n) & ~(uintptr_t)7);
        const uintptr_t span = hi - lo;
        for (; w < e; w++) {
            uintptr_t x = *w;
            if (x - lo >= span) continue;
            auto it = std::upper_bound(ranges.begin(), ranges.end(), x, [](uintptr_t v, const Range& r) { return v < r.lo; });
            if (it == ranges.begin()) continue;
            --it;
            if (x < it->hi && !hit[it->idx]) {
                hit[it->idx] = 1;
                work.push_back(it->idx);
            }
        }
    }
};

// Frees the retired translations that nothing points at any more. The roots are the game heap and the lifted data
// (where game-built and patched lists live); a translation that is hit keeps what its own words point at (a
// translated list calling others, its vertices) alive too. Runs without gLock: the translations are not reachable
// from the cache any more, and the memory read is only written by game code (a word being copied while it is read
// could be missed, but what game code stores comes from the current arena, not from a retired one).
void SweepRetired(std::deque<std::vector<uint8_t>>& cands) {
    std::vector<std::vector<uint8_t>*> v;
    for (auto& c : cands) v.push_back(&c);
    PointerIndex idx(v);
    idx.Scan(gPortHeap, sizeof gPortHeap);
    for (uint32_t i = 0; i < gLiftSymCount; i++) {
        const LiftSym* sy = &gLiftSyms[i];
        if (sy->host != nullptr) idx.Scan(sy->host, (size_t)gLiftTypes[sy->type].hostSize * sy->count);
    }
    while (!idx.work.empty()) {
        size_t i = idx.work.back();
        idx.work.pop_back();
        idx.Scan(v[i]->data(), v[i]->size());
    }
    std::deque<std::vector<uint8_t>> kept;
    for (size_t i = 0; i < v.size(); i++) {
        if (idx.hit[i]) {
            kept.push_back(std::move(*v[i]));
        } else if (kStress) {
            memset(v[i]->data(), 0xA5, v[i]->size());
        }
    }
    cands.clear();
    gPinned = std::move(kept);
}

void RetireArena() {
    gCache.clear();
    gDescCache.clear();
    gPaletteDescCache.clear();
    if (gArena.empty()) return;
    gRetired.emplace_back(gFramesDone, std::move(gArena));
    gArena.clear();
    gArenaBytes = 0;
}

inline uint32_t Be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}
inline uint16_t Be16(const uint8_t* p) {
    return (uint16_t)(((uint32_t)p[0] << 8) | p[1]);
}

// debug switches, read once: getenv scans the whole environment, and these are checked per command and per matrix
bool ValidateDL() {
    static const bool v = getenv("PORT_VALIDATE_DL") != nullptr;
    return v;
}
bool MtxLog() {
    static const bool v = getenv("PORT_MTXLOG") != nullptr;
    return v;
}

bool InRaw(const void* p) {
    uintptr_t a = (uintptr_t)p;
    if (Port_VIsRaw(p)) return true;
    if (Lift_IsRaw(p)) return true; // Stadium Zero: lifted data kept in N64 byte form (data_lift.c)
    // segment 0 is the identity map of RDRAM (0x80000000..): game-owned memory, not ROM-format data
    for (int i = 1; i < 16; i++) {
        if (gSegments[i].vaddr < 0x100000000ull || a < gSegments[i].vaddr) continue; // vaddr may hold a non-host (N64) value
        size_t size = Port_PoolBlockSize((void*)gSegments[i].vaddr);
        if (size == 0) size = gSegments[i].size;
        if (size > gSegments[i].size) size = gSegments[i].size;
        if (a < gSegments[i].vaddr + size) {
            static int shown = 0;
            if (ValidateDL() && shown++ < 6) fprintf(stderr, "[raw] %p in segment %d base=%p size=0x%zx (map size 0x%zx)\n", p, i, (void*)gSegments[i].vaddr, size, gSegments[i].size);
            return true;
        }
    }
    for (int i = 0; i < 240; i++) {
        if (gFragments[i].vaddr != 0 && a >= gFragments[i].vaddr && a < gFragments[i].vaddr + gFragments[i].size) {
            static int shownF = 0;
            if (ValidateDL() && shownF++ < 6) fprintf(stderr, "[raw] %p in fragment slot %d base=%p size=0x%zx\n", p, i, (void*)gFragments[i].vaddr, gFragments[i].size);
            return true;
        }
    }
    return false;
}

// Resolves an address found in raw data: N64 segment/fragment addresses become host pointers. Returns nullptr when
// the address names a segment that is only known to the GPU at run time (e.g. 0x0E dynamic vertex buffers); the
// caller then keeps the numeric value and Fast3D resolves it through its own segment table.
const void* ResolveRaw0(uint32_t addr, bool* resolved);
extern "C" int Port_SlotIsDataBlob(uint32_t slot);
const void* ResolveRaw(uint32_t addr, bool* resolved) {
    const void* r = ResolveRaw0(addr, resolved);
    if (*resolved && (uintptr_t)r < 0x100000000ull) { // not a host pointer: treat as unresolved
        static int shown = 0;
        if (shown++ < 5) fprintf(stderr, "[resolve] 0x%x -> %p rejected\n", addr, r);
        *resolved = false;
        return nullptr;
    }
    return r;
}
const void* ResolveRaw0(uint32_t addr, bool* resolved) {
    *resolved = false;
    if (addr == 0) return nullptr;
    if ((addr >> 28) == 0) {
        if (((addr >> 24) & 0xF) == 0) return nullptr;
        uintptr_t base = gListSegs[(addr >> 24) & 0xF];
        if (base == 0) base = gSegments[(addr >> 24) & 0xF].vaddr;
        if (base < 0x100000000ull) return nullptr; // not a host pointer (unset or N64 address)
        *resolved = true;
        return (const void*)(base + (addr & 0xFFFFFF));
    }
    if (void* v = Port_VResolve(addr)) {
        *resolved = true;
        return v;
    }
    if (addr >= 0x81000000 && addr < 0x90000000 && Port_SlotIsDataBlob(((addr & 0x0FF00000) >> 20) - 0x10)) {
        // a loaded data-only fragment (stage textures): read the image, not the lifted copy of its bytes
        uintptr_t r = Memmap_GetFragmentVaddr((void*)(uintptr_t)addr);
        if (r != addr) {
            *resolved = true;
            return (const void*)r;
        }
    }
    if (addr >= 0x80000000u) { // Stadium Zero: a link address in lifted data
        void* z = Lift_Resolve(addr);
        if ((uintptr_t)z >= 0x100000000ull) {
            *resolved = true;
            return z;
        }
    }
    if (addr >= 0x81000000 && addr < 0x90000000) {
        uintptr_t r = Memmap_GetFragmentVaddr((void*)(uintptr_t)addr);
        if (r != addr) {
            *resolved = true;
            return (const void*)r;
        }
    }
    return nullptr;
}

uint8_t* Alloc(size_t n) {
    gArena.emplace_back(n + 16);
    gArenaBytes += n + 16;
    uint8_t* p = gArena.back().data();
    return (uint8_t*)(((uintptr_t)p + 15) & ~(uintptr_t)15);
}

// Segment bases set by G_MOVEWORD(G_MW_SEGMENT) inside the lists being translated. Raw model lists point their own
// data segment at a table in the blob and then address it as 0x06xxxxxx; the game's global segment table does not
// know about that, so translation tracks it (inherited by nested lists, as on the RSP).
Gfx* TranslateList(const uint8_t* raw);

// Vertex arrays: 16 bytes each, big-endian s16 fields.
Vtx* TranslateVtx(const uint8_t* raw, int n) {
    Vtx* out = (Vtx*)Alloc((size_t)n * sizeof(Vtx));
    for (int i = 0; i < n; i++) {
        const uint8_t* s = raw + i * 16;
        int16_t* d = (int16_t*)&out[i];
        for (int k = 0; k < 6; k++) d[k] = (int16_t)Be16(s + k * 2);   // ob[3], flag, tc[2]
        memcpy((uint8_t*)&out[i] + 12, s + 12, 4);                     // color/normal bytes
    }
    return out;
}

// Fixed-point matrix: 8 words of packed integer parts then 8 words of packed fractions. Fast3D reads them as 32-bit
// words (each holding two 16-bit fields), so the swap is per word, not per halfword.
void* TranslateMtx(const uint8_t* raw) {
    uint32_t* out = (uint32_t*)Alloc(64);
    for (int i = 0; i < 16; i++) out[i] = Be32(raw + i * 4);
    if (MtxLog()) fprintf(stderr, "[mtxtr] raw=%p -> %p\n", (const void*)raw, (void*)out);
    return out;
}

// ---- High-detail model test ----
// PORT_TEST_MODEL_DETAIL=<n>[,<n>...] cuts every edge of a model's triangles into n parts, so each triangle becomes n * n
// (n: 1 to 8, or a multiple of 8). The shape stays the same: this measures what a denser model costs, not how one looks.
// With several numbers the game changes to the next one every PORT_TEST_MODEL_DETAIL_FRAMES drawn frames (default 60)
// and starts over. The new vertices go in slots 64-127, which no Stadium 2 list uses, at most 64 per load as in a real
// mesh. A triangle whose corners were loaded under different matrices (a joint) is left as it is.
struct TestSlot {
    uint8_t raw[16];
    unsigned epoch;
    bool valid;
};
TestSlot gTestSlots[64];
unsigned gTestEpoch = 0;
bool gTestModelList = false; // the list being translated belongs to a model
} // namespace
extern "C" int gTestDetailLevel;
extern "C" int gTestDetailSplit, gTestDetailKept; // triangles translated since the last change: cut up, left whole
int gTestDetailLevel = 1, gTestDetailSplit = 0, gTestDetailKept = 0;
extern "C" void* Port_TestCurrentModel(void); // game/src/39C70.c
namespace {

void TestDetailUpdate() { // gLock held
    static std::vector<int> levels;
    static uint64_t period = 60;
    static bool parsed = false;
    if (!parsed) {
        parsed = true;
        if (const char* e = getenv("PORT_TEST_MODEL_DETAIL")) {
            for (const char* p = e; *p;) {
                char* end;
                long v = strtol(p, &end, 10);
                if (end == p) break;
                if (v >= 1 && v <= 64 && (v <= 8 || v % 8 == 0)) levels.push_back((int)v);
                p = *end == ',' ? end + 1 : end;
            }
        }
        if (const char* e = getenv("PORT_TEST_MODEL_DETAIL_FRAMES")) period = std::max(1, atoi(e));
    }
    if (levels.empty()) return;
    const int want = levels[(gFramesDone / period) % levels.size()];
    if (want == gTestDetailLevel) return;
    fprintf(stderr, "[detail-level] %d -> %d (triangles cut up %d, left whole %d)\n", gTestDetailLevel, want,
            gTestDetailSplit, gTestDetailKept);
    gTestDetailLevel = want;
    gTestDetailSplit = gTestDetailKept = 0;
    RetireArena();
}

struct TestVtx {
    float pos[3], tc[2], cn[4];
};

TestVtx TestLoad(const uint8_t* raw, bool normals) {
    TestVtx v;
    for (int k = 0; k < 3; k++) v.pos[k] = (int16_t)Be16(raw + k * 2);
    for (int k = 0; k < 2; k++) v.tc[k] = (int16_t)Be16(raw + 8 + k * 2);
    for (int k = 0; k < 4; k++) v.cn[k] = normals && k < 3 ? (float)(int8_t)raw[12 + k] : (float)raw[12 + k];
    return v;
}

// n <= 8: one load and n * n triangles
void TestEmitPatch(std::vector<Gfx>& out, const TestVtx& a, const TestVtx& b, const TestVtx& c, int n, bool normals) {
    const int count = (n + 1) * (n + 2) / 2;
    Vtx* vtx = (Vtx*)Alloc((size_t)count * sizeof(Vtx));
    int i = 0;
    for (int row = 0; row <= n; row++) {
        for (int col = 0; col <= n - row; col++, i++) {
            const float fb = (float)col / n, fc = (float)row / n, fa = 1.0f - fb - fc;
            auto mix = [&](float x, float y, float z) { return x * fa + y * fb + z * fc; };
            int16_t* d = (int16_t*)&vtx[i];
            int frac = 0; // the part of the position below 1, 5 bits each (interpreter.cpp, GfxSpVertex)
            for (int k = 0; k < 3; k++) {
                const int fixed = (int)lroundf(mix(a.pos[k], b.pos[k], c.pos[k]) * 32.0f);
                d[k] = (int16_t)(fixed >> 5);
                frac |= (fixed & 31) << (k * 5);
            }
            d[3] = (int16_t)frac;
            for (int k = 0; k < 2; k++) d[4 + k] = (int16_t)lroundf(mix(a.tc[k], b.tc[k], c.tc[k]));
            float cn[4];
            for (int k = 0; k < 4; k++) cn[k] = mix(a.cn[k], b.cn[k], c.cn[k]);
            if (normals) {
                const float len = sqrtf(cn[0] * cn[0] + cn[1] * cn[1] + cn[2] * cn[2]);
                if (len > 1.0f) for (int k = 0; k < 3; k++) cn[k] *= 127.0f / len;
            }
            for (int k = 0; k < 4; k++) ((uint8_t*)&vtx[i])[12 + k] = (uint8_t)(int)lroundf(cn[k]);
        }
    }
    Gfx g;
    memset(&g, 0, sizeof g);
    g.words.w0 = 0x01000000u | (uint32_t)count << 12 | (uint32_t)(64 + count) << 1;
    g.words.w1 = (uintptr_t)vtx;
    out.push_back(g);
    uint32_t held = 0;
    auto tri = [&](int x, int y, int z) {
        const uint32_t w = (uint32_t)(64 + x) << 17 | (uint32_t)(64 + y) << 9 | (uint32_t)(64 + z) << 1;
        if (held == 0) {
            held = w;
            return;
        }
        g.words.w0 = 0x06000000u | held;
        g.words.w1 = w;
        out.push_back(g);
        held = 0;
    };
    int start = 0;
    for (int row = 0; row < n; row++) {
        const int next = start + n - row + 1;
        for (int col = 0; col < n - row; col++) {
            tri(start + col, start + col + 1, next + col);
            if (col + 1 < n - row) tri(start + col + 1, next + col + 1, next + col);
        }
        start = next;
    }
    if (held != 0) {
        g.words.w0 = 0x05000000u | held;
        g.words.w1 = 0;
        out.push_back(g);
    }
}

void TestEmitSplit(std::vector<Gfx>& out, const TestVtx& a, const TestVtx& b, const TestVtx& c, int n, bool normals) {
    const int parts = n <= 8 ? 1 : n / 8, sub = n <= 8 ? n : 8;
    auto at = [&](int col, int row) {
        const float fb = (float)col / parts, fc = (float)row / parts, fa = 1.0f - fb - fc;
        TestVtx v;
        for (int k = 0; k < 9; k++) {
            ((float*)&v)[k] = ((const float*)&a)[k] * fa + ((const float*)&b)[k] * fb + ((const float*)&c)[k] * fc;
        }
        return v;
    };
    for (int row = 0; row < parts; row++) {
        for (int col = 0; col < parts - row; col++) {
            TestEmitPatch(out, at(col, row), at(col + 1, row), at(col, row + 1), sub, normals);
            if (col + 1 < parts - row) TestEmitPatch(out, at(col + 1, row), at(col + 1, row + 1), at(col, row + 1), sub, normals);
        }
    }
}

// w: a triangle's three slots as G_TRI1 packs them. False: draw it as it is.
bool TestSplitTriangle(std::vector<Gfx>& out, uint32_t w) {
    const TestSlot* v[3];
    for (int k = 0; k < 3; k++) {
        const uint32_t slot = ((w >> (16 - 8 * k)) & 0xFF) / 2;
        if (slot >= 64 || !gTestSlots[slot].valid) return gTestDetailKept++, false;
        v[k] = &gTestSlots[slot];
    }
    if (v[0]->epoch != v[1]->epoch || v[0]->epoch != v[2]->epoch) return gTestDetailKept++, false;
    if (v[0]->epoch != gTestEpoch) return gTestDetailKept++, false; // (loaded under a matrix that is gone)
    bool normals = true; // the colour bytes are a normal when all three are unit length
    for (int k = 0; k < 3; k++) {
        const int8_t* c = (const int8_t*)v[k]->raw + 12;
        const float len = sqrtf((float)(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]));
        normals &= len > 115.0f && len < 135.0f;
    }
    TestEmitSplit(out, TestLoad(v[0]->raw, normals), TestLoad(v[1]->raw, normals), TestLoad(v[2]->raw, normals),
                  gTestDetailLevel, normals);
    gTestDetailSplit++;
    return true;
}

// Called for each command of a model's list; true: the command was replaced.
bool TestDetailCommand(std::vector<Gfx>& out, uint32_t w0, uint32_t w1, const void* vtx) {
    const uint8_t op = w0 >> 24;
    if (op == 0xDA || op == 0xD8) gTestEpoch++;
    if (op == 0x01) {
        const int n = (w0 >> 12) & 0xFF, first = (int)((w0 >> 1) & 0x7F) - n;
        for (int i = 0; i < n; i++) {
            if (first + i < 0 || first + i >= 64) continue;
            TestSlot& t = gTestSlots[first + i];
            t.valid = vtx != nullptr;
            t.epoch = gTestEpoch;
            if (vtx != nullptr) memcpy(t.raw, (const uint8_t*)vtx + i * 16, 16);
        }
    }
    if (op == 0x02 && ((w0 & 0xFFFF) / 2) < 64) gTestSlots[(w0 & 0xFFFF) / 2].valid = false;
    if (gTestDetailLevel <= 1 || (op != 0x05 && op != 0x06 && op != 0x07)) return false;
    const uint32_t tris[2] = { w0 & 0xFFFFFF, w1 & 0xFFFFFF };
    for (int k = 0; k < (op == 0x05 ? 1 : 2); k++) {
        if (TestSplitTriangle(out, tris[k])) continue;
        Gfx g;
        memset(&g, 0, sizeof g);
        g.words.w0 = 0x05000000u | tris[k];
        out.push_back(g);
    }
    return true;
}

void TestInvalidateSlots() {
    for (auto& t : gTestSlots) t.valid = false;
}

Gfx* TranslateList(const uint8_t* raw) {
    auto it = gCache.find(raw);
    if (it != gCache.end()) {
        if (gTestModelList) TestInvalidateSlots(); // (it may load vertices of its own)
        return it->second;
    }

    std::vector<Gfx> out;
    out.reserve(64);
    const uint8_t* p = raw;
    bool ended = false;
    for (int count = 0; count < (1 << 16) && !ended; count++, p += 8) {
        uint32_t w0 = Be32(p), w1 = Be32(p + 4);
        uint8_t op = w0 >> 24;
        Gfx g;
        memset(&g, 0, sizeof g);
        g.words.w0 = w0;
        g.words.w1 = w1;
        bool resolved;
        if (gTestModelList) {
            const void* t = op == 0x01 ? ResolveRaw(w1, &resolved) : nullptr;
            if (TestDetailCommand(out, w0, w1, t != nullptr && resolved && InRaw(t) ? t : nullptr)) continue;
        }
        switch (op) {
            case 0xDF: // G_ENDDL
                ended = true;
                break;
            case 0xDE: { // G_DL
                if (w1 == 0) { // branch to NULL: nothing to run
                    if (((w0 >> 16) & 0xFF) == 1) { g.words.w0 = 0xDF000000u; ended = true; }
                    else { g.words.w0 = 0; g.words.w1 = 0; }
                    break;
                }
                const void* t = ResolveRaw(w1, &resolved);
                if (resolved && InRaw(t)) {
                    g.words.w1 = (uintptr_t)TranslateList((const uint8_t*)t);
                } else if (resolved) {
                    g.words.w1 = (uintptr_t)t;
                }
                if (((w0 >> 16) & 0xFF) == 1) ended = true; // branch, no return
                break;
            }
            case 0xE1: { // G_RDPHALF_1: the branch-on-z target when followed by G_BRANCH_Z, otherwise texrect data
                if (p[8] == 0x04) {
                    const void* t = ResolveRaw(w1, &resolved);
                    if (resolved && InRaw(t)) g.words.w1 = (uintptr_t)TranslateList((const uint8_t*)t);
                    else if (resolved) g.words.w1 = (uintptr_t)t;
                }
                break;
            }
            case 0x01: { // G_VTX
                int n = (w0 >> 12) & 0xFF;
                const void* t = ResolveRaw(w1, &resolved);
                if (resolved && InRaw(t)) g.words.w1 = (uintptr_t)TranslateVtx((const uint8_t*)t, n);
                else if (resolved) g.words.w1 = (uintptr_t)t;
                break;
            }
            case 0xDA: { // G_MTX
                const void* t = ResolveRaw(w1, &resolved);
                if (resolved && InRaw(t)) g.words.w1 = (uintptr_t)TranslateMtx((const uint8_t*)t);
                else if (resolved) g.words.w1 = (uintptr_t)t;
                break;
            }
            case 0xDC: { // G_MOVEMEM: viewport has s16 fields, lights are bytes
                const void* t = ResolveRaw(w1, &resolved);
                if (resolved) {
                    if (InRaw(t) && (w0 & 0xFF) == 8) { // G_MV_VIEWPORT
                        int16_t* vp = (int16_t*)Alloc(16);
                        for (int k = 0; k < 8; k++) vp[k] = (int16_t)Be16((const uint8_t*)t + k * 2);
                        g.words.w1 = (uintptr_t)vp;
                    } else {
                        g.words.w1 = (uintptr_t)t;
                    }
                }
                break;
            }
            case 0xDB: { // G_MOVEWORD: segment base registers
                if (((w0 >> 16) & 0xFF) == 6) { // G_MW_SEGMENT
                    int seg = (w0 & 0xFFFF) / 4;
                    const void* t = ResolveRaw(w1, &resolved);
                    if (seg < 16) {
                        if (resolved) {
                            gListSegs[seg] = (uintptr_t)t;
                            g.words.w1 = (uintptr_t)t;
                        } else if (w1 >= 0x100000000ull || w1 == 0) {
                            gListSegs[seg] = (uintptr_t)w1;
                        }
                    }
                }
                break;
            }
            case 0xFD: case 0xFE: case 0xFF: { // G_SETTIMG / ZIMG / CIMG
                const void* t = ResolveRaw(w1, &resolved);
                if (resolved) g.words.w1 = (uintptr_t)t;
                break;
            }
            default:
                break;
        }
        if (ValidateDL() && op > 0x08 && op < 0xD7) {
            static int shown = 0;
            if (shown++ < 4) {
                fprintf(stderr, "[xlat] invalid opcode %02x at raw %p (cmd #%d) list start %p:", op, (const void*)p, count, (const void*)raw);
                for (int k = 0; k < 48; k++) fprintf(stderr, "%s%02x", (k & 3) ? "" : " ", raw[k]);
                fputc('\n', stderr);
            }
        }
        out.push_back(g);
    }
    if (!ended) {
        Gfx e; memset(&e, 0, sizeof e);
        e.words.w0 = 0xDF000000u;
        out.push_back(e);
    }
    Gfx* dst = (Gfx*)Alloc(out.size() * sizeof(Gfx));
    memcpy(dst, out.data(), out.size() * sizeof(Gfx));
    gCache[raw] = dst;
    return dst;
}

// Stadium Zero: display lists that the data lifter turned into host Gfx (declared `Gfx x[]`) keep pointing at what
// their G_VTX / G_MTX words named, and when that is lifted as bytes (vertices inside a u8[] blob, e.g. the VS fire
// backdrop's quads in D_8F20A788) Fast3D would read big-endian s16 fields. Those words are pointed at a host copy
// once. The copies are never freed: the data comes from the ROM and its storage is fixed, so a relift (fragment
// reload) writes the same raw pointer back and finds the same copy again.
std::unordered_map<const void*, std::pair<void*, size_t>> gLiftedVtxCopies; // raw vertex/matrix bytes -> host copy, count
std::unordered_map<const void*, bool> gLiftedCopySet;     // the copies (already fixed words)
std::unordered_map<const void*, const void*> gLiftedRawCalls; // G_DL command in a lifted list -> raw list it called
std::unordered_map<const void*, const void*> gLiftedHostCalls; // G_DL command -> host target already found not raw
uintptr_t gLiftLo = 0, gLiftHi = 0;

bool InLiftedStorage(const void* p) {
    if (gLiftHi == 0) {
        gLiftLo = UINTPTR_MAX;
        for (uint32_t i = 0; i < gLiftSymCount; i++) {
            const LiftSym* sy = &gLiftSyms[i];
            if (sy->host == nullptr) continue;
            uintptr_t a = (uintptr_t)sy->host, e = a + (size_t)gLiftTypes[sy->type].hostSize * sy->count;
            if (a < gLiftLo) gLiftLo = a;
            if (e > gLiftHi) gLiftHi = e;
        }
    }
    uintptr_t a = (uintptr_t)p;
    return a >= gLiftLo && a < gLiftHi && Lift_IsLifted(p) && !Lift_IsRaw(p);
}

void* LiftedCopy(const void* raw, size_t n, bool mtx) {
    auto it = gLiftedVtxCopies.find(raw);
    if (it != gLiftedVtxCopies.end() && it->second.second >= n) return it->second.first; // (a longer load gets a new copy)
    void* out;
    if (mtx) {
        uint32_t* m = (uint32_t*)malloc(64);
        for (int i = 0; i < 16; i++) m[i] = Be32((const uint8_t*)raw + i * 4);
        out = m;
    } else {
        Vtx* v = (Vtx*)malloc(n * sizeof(Vtx));
        uint32_t n64 = Lift_N64Addr(raw);
        for (size_t i = 0; i < n; i++) {
            // the vertices can run past the end of the lifted block that holds the first one (into the next symbol,
            // which has its own storage on the host): find each one by its N64 address
            const uint8_t* s = (const uint8_t*)raw + i * 16;
            if (n64 != 0 && i != 0) {
                const uint8_t* h = (const uint8_t*)Lift_Resolve(n64 + (uint32_t)i * 16);
                if ((uintptr_t)h >= 0x100000000ull) {
                    if (!Lift_IsRaw(h)) { memcpy(&v[i], h, sizeof(Vtx)); continue; }
                    s = h;
                }
            }
            int16_t* d = (int16_t*)&v[i];
            for (int k = 0; k < 6; k++) d[k] = (int16_t)Be16(s + k * 2);
            memcpy((uint8_t*)&v[i] + 12, s + 12, 4);
        }
        out = v;
    }
    gLiftedVtxCopies[raw] = { out, n };
    gLiftedCopySet[out] = true;
    return out;
}

void FixLiftedList(Gfx* g, int depth) {
    if (depth > 8) return;
    for (int i = 0; i < 4096; i++, g++) {
        uint8_t op = (uint8_t)(g->words.w0 >> 24);
        const void* w1 = (const void*)(uintptr_t)g->words.w1;
        if (op == 0xDF) return; // G_ENDDL
        if ((op == 0x01 || op == 0xDA) && (uintptr_t)w1 >= 0x100000000ull && !gLiftedCopySet.count(w1) &&
            Lift_IsRaw(w1)) {
            size_t n = op == 0x01 ? (size_t)((g->words.w0 >> 12) & 0xFF) : 1;
            g->words.w1 = (uintptr_t)LiftedCopy(w1, n, op == 0xDA);
        } else if (op == 0xDE) {
            // A call into a list that was lifted as bytes (an unnamed block after the symbol): Fast3D would run the
            // big-endian commands as they are. Point it at the translation, again on every use, since translations
            // live until the cache is dropped; the raw target is remembered per command word.
            auto rit = gLiftedRawCalls.find(g);
            const void* raw = nullptr;
            if (rit != gLiftedRawCalls.end()) {
                raw = rit->second;
            } else if ((uintptr_t)w1 >= 0x100000000ull) {
                auto nit = gLiftedHostCalls.find(g);
                if (nit == gLiftedHostCalls.end() || nit->second != w1) {
                    if (Lift_IsLifted(w1) && Lift_IsRaw(w1)) {
                        raw = w1;
                        gLiftedRawCalls[g] = raw;
                    } else {
                        gLiftedHostCalls[g] = w1; // checked once: not a raw list
                    }
                }
            }
            if (raw != nullptr) {
                memset(gListSegs, 0, sizeof gListSegs);
                g->words.w1 = (uintptr_t)TranslateList((const uint8_t*)raw);
            } else if ((uintptr_t)w1 >= 0x100000000ull && InLiftedStorage(w1)) {
                FixLiftedList((Gfx*)w1, depth + 1);
            }
            if (((g->words.w0 >> 16) & 0xFF) == 1) return; // branch, no return
        }
    }
}

} // namespace

extern "C" {

// Called wherever game code writes a display-list pointer (G_DL / branch).
void* Port_GfxPrepareDL(uintptr_t dl) {
    if ((dl >> 32) == 0xFFFFFFFFull) dl &= 0xFFFFFFFFull; // an s32 address sign-extended into 64 bits
    if (dl == 0) {
        static int shown = 0;
        if (ValidateDL() && shown++ < 3) {
            void* fr[10];
            int n = Port_Backtrace(fr, 10);
            fprintf(stderr, "@null-dl slide=0x%lx:", (unsigned long)Port_ImageSlide());
            for (int i = 1; i < n; i++) fprintf(stderr, " %p", fr[i]);
            fputc('\n', stderr);
        }
        return nullptr;
    }
    std::lock_guard<std::mutex> g(gLock);
    TestDetailUpdate();
    bool resolved;
    const void* p = (const void*)dl;
    if (dl < 0x100000000ull) {
        p = ResolveRaw((uint32_t)dl, &resolved);
        if (!resolved) return (void*)dl; // runtime segment: leave for Fast3D
    }
    if (InRaw(p)) {
        memset(gListSegs, 0, sizeof gListSegs);
        if (ValidateDL()) {
            uint8_t op0 = *(const uint8_t*)p;
            static int shownT = 0;
            if (op0 > 0x08 && op0 < 0xD7 && shownT++ < 3) {
                void* fr[10];
                int n = Port_Backtrace(fr, 10);
                fprintf(stderr, "@bad-dl raw=%p link=0x%lx slide=0x%lx:", p, (unsigned long)dl, (unsigned long)Port_ImageSlide());
                for (int i = 1; i < n; i++) fprintf(stderr, " %p", fr[i]);
                fputc('\n', stderr);
            }
        }
        gTestModelList = Port_TestCurrentModel() != nullptr;
        TestInvalidateSlots();
        Gfx* list = TranslateList((const uint8_t*)p);
        gTestModelList = false;
        return list;
    }
    if (InLiftedStorage(p)) FixLiftedList((Gfx*)p, 0); // Stadium Zero
    return (void*)p;
}

void* Port_GfxPrepareVtx(void* v, int n) {
    if (((uintptr_t)v >> 32) == 0xFFFFFFFFull) v = (void*)((uintptr_t)v & 0xFFFFFFFFull);
    if (v == nullptr) return nullptr;
    std::lock_guard<std::mutex> g(gLock);
    uintptr_t a = (uintptr_t)v;
    bool resolved;
    const void* p = v;
    if (a < 0x100000000ull) {
        p = ResolveRaw((uint32_t)a, &resolved);
        if (!resolved) return v;
    }
    if (InRaw(p)) return TranslateVtx((const uint8_t*)p, n);
    return (void*)p;
}

void* Port_GfxPrepareMtx(void* m) {
    if (((uintptr_t)m >> 32) == 0xFFFFFFFFull) m = (void*)((uintptr_t)m & 0xFFFFFFFFull);
    if (m == nullptr) return nullptr;
    void* site = __builtin_return_address(0); // the gSPMatrix in game code (frame interpolation ids, interp.cpp)
    std::lock_guard<std::mutex> g(gLock);
    uintptr_t a = (uintptr_t)m;
    bool resolved;
    const void* p = m;
    if (a < 0x100000000ull) {
        p = ResolveRaw((uint32_t)a, &resolved);
        if (!resolved) return m;
    }
    if (InRaw(p)) return TranslateMtx((const uint8_t*)p); // ROM data: the same every frame
    Port_InterpTagMtx(p, site);
    return (void*)p;
}

// Texture / palette descriptors in model data: {u8 fmt, u8 size, s16 count, 4 bytes, u32 data address, ...}. The host
// copy keeps the first 8 bytes (s16 swapped) and widens the address at +8 to a pointer-sized field holding the
// 32-bit link address (Fast3D and the display-list wrappers resolve link addresses themselves).
void* Port_ConvertDesc(void* link) {
    if (link == nullptr) return nullptr;
    std::lock_guard<std::mutex> g(gLock);
    uintptr_t a = (uintptr_t)link;
    bool resolved;
    const void* p = link;
    if (a < 0x100000000ull) {
        p = ResolveRaw((uint32_t)a, &resolved);
        if (!resolved) return link;
    }
    if (!InRaw(p)) return (void*)p;
    // PORT: dropped with the other translations (Port_GfxFlushCache): a blob reloaded at the same address holds other
    // pointers (the Gallery's 2nd and later photos drew their stage textures from the previous photo's slot)
    auto it = gDescCache.find(p);
    if (it != gDescCache.end()) return it->second;
    const uint8_t* s = (const uint8_t*)p;
    if (ValidateDL()) {
        static int shownD = 0;
        if (shownD++ < 8) {
            fprintf(stderr, "[desc] link=%p raw=%p:", link, p);
            for (int k = 0; k < 24; k++) fprintf(stderr, "%s%02x", (k & 3) ? "" : " ", s[k]);
            fputc('\n', stderr);
        }
    }
    uint8_t* d = Alloc(16);
    memset(d, 0, 16);
    d[0] = s[0];
    d[1] = s[1];
    *(int16_t*)(d + 2) = (int16_t)Be16(s + 2);
    *(int16_t*)(d + 4) = (int16_t)Be16(s + 4); // Stadium Zero GeoTexture: height, texel count
    *(int16_t*)(d + 6) = (int16_t)Be16(s + 6);
    *(uintptr_t*)(d + 8) = Be32(s + 8);
    gDescCache[p] = d;
    return d;
}

// Element idx of an array of texture descriptors. In ROM data the elements are 12 bytes apart; the host struct is 16.
void* Port_DescAt(void* base, int idx, size_t hostStride) {
    if (base == nullptr) return nullptr;
    std::unique_lock<std::mutex> g(gLock);
    uintptr_t a = (uintptr_t)base;
    bool resolved;
    const void* p = base;
    if (a < 0x100000000ull) {
        p = ResolveRaw((uint32_t)a, &resolved);
        if (!resolved) return base;
    }
    bool raw = InRaw(p);
    g.unlock();
    if (!raw) return (uint8_t*)p + (size_t)idx * hostStride;
    return Port_ConvertDesc((void*)((const uint8_t*)p + (size_t)idx * 12));
}

// Stadium Zero GeoPalette {s32 count; s16* data; Gfx* loadDisplayList}, element idx of an array: 12 bytes apart in ROM
// data, sizeof(GeoPalette) (24) apart on the host. The raw form becomes a host copy holding the two link addresses
// widened (Fast3D resolves them).
void* Port_PaletteDescAt(void* base, int idx) {
    const size_t hostStride = 4 + 4 + 2 * sizeof(void*);
    if (base == nullptr) return nullptr;
    std::lock_guard<std::mutex> g(gLock);
    uintptr_t a = (uintptr_t)base;
    bool resolved;
    const void* p = base;
    if (a < 0x100000000ull) {
        p = ResolveRaw((uint32_t)a, &resolved);
        if (!resolved) return base;
    }
    if (!InRaw(p)) return (uint8_t*)p + (size_t)idx * hostStride;
    const uint8_t* s = (const uint8_t*)p + (size_t)idx * 12;
    auto it = gPaletteDescCache.find(s);
    if (it != gPaletteDescCache.end()) return it->second;
    uint8_t* d = Alloc(hostStride);
    memset(d, 0, hostStride);
    *(int32_t*)d = (int32_t)Be32(s);
    *(uintptr_t*)(d + 8) = Be32(s + 4);
    *(uintptr_t*)(d + 16) = Be32(s + 8);
    gPaletteDescCache[s] = d;
    return d;
}

int Port_IsRawData(const void* p) {
    return InRaw(p) ? 1 : 0;
}

void Port_GfxFlushCache(void) {
    Port_InterpMapsChanged();
    std::lock_guard<std::mutex> g(gLock);
    RetireArena();
}

// A frame was rendered (or only tracked): retired arenas that were retired long enough ago that no queued list uses
// them become due; due ones are swept now and then (SweepRetired).
void Port_GfxFrameDone(void) {
    std::deque<std::vector<uint8_t>> cands;
    {
        std::lock_guard<std::mutex> g(gLock);
        gFramesDone++;
        while (!gRetired.empty() && gRetired.front().first + kRetireFrames <= gFramesDone) {
            for (auto& v : gRetired.front().second) {
                gDueBytes += v.size();
                gDue.push_back(std::move(v));
            }
            gRetired.pop_front();
        }
        if (gArenaBytes > kArenaLimit) RetireArena();
        if (gDueBytes >= kSweepBytes || (gDueBytes > 0 && gFramesDone >= gLastSweep + (kStress ? 8 : kSweepFrames))) {
            cands = std::move(gDue);
            gDue.clear();
            gDueBytes = 0;
            gLastSweep = gFramesDone;
        }
    }
    if (cands.empty()) return;
    std::unique_lock<std::mutex> sw(gSweepLock, std::try_to_lock);
    if (!sw.owns_lock()) { // (another thread is sweeping: these wait for the next sweep)
        std::lock_guard<std::mutex> g(gLock);
        for (auto& v : cands) { gDueBytes += v.size(); gDue.push_back(std::move(v)); }
        return;
    }
    for (auto& v : gPinned) cands.push_back(std::move(v)); // the survivors of the last sweep are looked at again
    gPinned.clear();
    SweepRetired(cands);
}

} // extern "C"
