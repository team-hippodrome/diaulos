// Data lifter runtime (see data_lift.h). The tables come from tools/lift/gen_lift.py.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "data_lift.h"

const uint8_t* Port_RomBytes(void);
size_t Port_RomLength(void);

static int sTrace = -1;
#define TRACE (sTrace < 0 ? (sTrace = getenv("PORT_TRACE_LIFT") != NULL) : sTrace)

// Unnamed data that a lifted pointer points at, lifted on first use (as the pointer's pointee type, or bytes).
typedef struct LazyBlock {
    uint32_t addr, n64Ext, count, rom;
    int32_t type, image;
    uint8_t* host;
    uint32_t hostSize;
} LazyBlock;
static LazyBlock* sLazy;
static uint32_t sLazyCount, sLazyCap;

static uint32_t be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

// ---- image bytes: fragments in the ROM are mostly PERS-SZP (Yay0) compressed ----------------------------------------
typedef struct ImageBytes {
    const uint8_t* data;
    size_t size;
} ImageBytes;
static ImageBytes* sImages;

static void yay0Decode(const uint8_t* src, uint8_t* dst, uint32_t outSize) {
    uint32_t linkOff = be32(src + 8), chunkOff = be32(src + 12);
    uint32_t maskOff = 16, mask = 0, bits = 0, out = 0;
    while (out < outSize) {
        if (bits == 0) {
            mask = be32(src + maskOff);
            maskOff += 4;
            bits = 32;
        }
        if (mask & 0x80000000u) {
            dst[out++] = src[chunkOff++];
        } else {
            uint32_t link = ((uint32_t)src[linkOff] << 8) | src[linkOff + 1];
            linkOff += 2;
            uint32_t dist = (link & 0xFFF) + 1;
            uint32_t len = link >> 12;
            if (len == 0) {
                len = src[chunkOff++] + 0x12;
            } else {
                len += 2;
            }
            for (uint32_t i = 0; i < len && out < outSize; i++, out++) {
                dst[out] = dst[out - dist];
            }
        }
        mask <<= 1;
        bits--;
    }
}

// The image as the game sees it after loading (decompressed, relocation words restored, bss part zeroed).
static size_t imageDataEnd(int image, const uint8_t* rom, size_t romSize);
static void liftRange(const uint8_t* img, size_t dataEnd, uint32_t rom, uint32_t ext, uint8_t* host, int type,
                      uint32_t count);

static const uint8_t* imageBytes(int image, size_t* size) {
    const uint8_t* rom = Port_RomBytes();
    size_t romSize = Port_RomLength();
    if (sImages == NULL) {
        sImages = calloc(gLiftImageCount, sizeof(*sImages));
    }
    ImageBytes* ib = &sImages[image];
    if (ib->data == NULL && rom != NULL) {
        uint32_t off = gLiftImages[image].rom;
        if (off + 0x18 <= romSize && memcmp(rom + off, "PERS-SZP", 8) == 0) {
            const uint8_t* h = rom + off;
            uint32_t headerSize = be32(h + 8), size1 = be32(h + 12), size2 = be32(h + 16), relocs = be32(h + 20);
            uint8_t* out = calloc(1, size2 + 16);
            yay0Decode(h + headerSize, out, be32(h + headerSize + 4) < size1 ? be32(h + headerSize + 4) : size1);
            for (uint32_t i = 0; i < relocs; i++) {
                const uint8_t* pair = h + 0x18 + i * 8; // (value, offset)
                memcpy(out + be32(pair + 4), pair, 4);
            }
            ib->data = out;
            ib->size = size2;
        } else {
            ib->data = rom + off;
            ib->size = romSize - off;
        }
    }
    *size = ib->size;
    return ib->data;
}

static const LiftSym* findSym(uint32_t addr) {
    uint32_t lo = 0, hi = gLiftSymCount;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (gLiftSyms[mid].addr <= addr) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo == 0) {
        return NULL;
    }
    const LiftSym* s = &gLiftSyms[lo - 1];
    // one past the end counts too (end-of-table pointers)
    if (addr <= s->addr + s->n64Ext) {
        return s;
    }
    return NULL;
}

static void* findFunc(uint32_t addr) {
    uint32_t lo = 0, hi = gLiftFuncCount;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (gLiftFuncs[mid].addr < addr) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo < gLiftFuncCount && gLiftFuncs[lo].addr == addr) {
        return gLiftFuncs[lo].fn;
    }
    return NULL;
}

static void* findHostData(uint32_t addr) {
    uint32_t lo = 0, hi = gLiftHostDataCount;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (gLiftHostData[mid].addr < addr) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo < gLiftHostDataCount && gLiftHostData[lo].addr == addr) {
        return gLiftHostData[lo].fn;
    }
    return NULL;
}

static const LiftPart* findPart(uint32_t addr) {
    for (uint32_t i = 0; i < gLiftPartCount; i++) {
        if (addr >= gLiftParts[i].vram && addr - gLiftParts[i].vram < gLiftParts[i].size) {
            return &gLiftParts[i];
        }
    }
    return NULL;
}

static uint32_t nextBound(uint32_t addr) {
    uint32_t lo = 0, hi = gLiftBoundCount;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (gLiftBounds[mid] <= addr) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo < gLiftBoundCount ? gLiftBounds[lo] : addr + 4;
}

// Host offset of an N64 byte offset inside count elements of a type (-1 if it falls in padding).
static long translate(int type, uint32_t off) {
    const LiftType* t = &gLiftTypes[type];
    long base = 0;
    if (t->n64Size != 0 && off >= t->n64Size) {
        base = (long)(off / t->n64Size) * t->hostSize;
        off %= t->n64Size;
    }
    for (uint32_t i = 0; i < t->opCount; i++) {
        const LiftOp* o = &gLiftOps[t->opStart + i];
        if (o->kind == LIFT_REC) {
            uint32_t ext = (uint32_t)o->n64Stride * o->count;
            if (off >= (uint32_t)o->n64Off && off < o->n64Off + ext) {
                uint32_t j = (off - o->n64Off) / o->n64Stride;
                long r = translate(o->sub, (off - o->n64Off) % o->n64Stride);
                return r < 0 ? r : base + o->hostOff + (long)j * o->hostStride + r;
            }
        } else {
            uint32_t ext = (uint32_t)o->n64Stride * (o->count - 1) + o->size;
            if (off >= (uint32_t)o->n64Off && off < o->n64Off + ext) {
                uint32_t j = (off - o->n64Off) / o->n64Stride;
                uint32_t r = (off - o->n64Off) % o->n64Stride;
                long h = base + o->hostOff + (long)j * o->hostStride;
                if (r >= (uint32_t)o->size) {
                    return -1;
                }
                if ((o->kind == LIFT_SCALAR || o->kind == LIFT_BITS) && r != 0) {
                    return h + (o->size - 1 - r); // byte r of a big-endian value
                }
                // the start of a value maps to the start of its host copy: such pointers are buffer or element
                // addresses (a symbol's storage can span unnamed buffers after it), not byte views of the value
                return h;
            }
        }
    }
    return off < t->n64Size ? -1 : base;
}

static void* resolve(uint32_t v, int pointee);

static void liftElems(const uint8_t* src, uint8_t* dst, int type, uint32_t count);

static void applyOp(const LiftOp* o, const uint8_t* src, uint8_t* dst) {
    for (int j = 0; j < o->count; j++) {
        const uint8_t* s = src + o->n64Off + (long)j * o->n64Stride;
        uint8_t* d = dst + o->hostOff + (long)j * o->hostStride;
        switch (o->kind) {
            case LIFT_SCALAR:
                for (int b = 0; b < o->size; b++) {
                    d[b] = s[o->size - 1 - b];
                }
                break;
            case LIFT_RAW:
                memcpy(d, s, o->size);
                break;
            case LIFT_PTR: {
                void* p = resolve(be32(s), o->sub);
                memcpy(d, &p, sizeof(p));
                break;
            }
            case LIFT_FNPTR: {
                uint32_t v = be32(s);
                void* p = v == 0 ? NULL : findFunc(v);
                if (p == NULL && v != 0) {
                    p = resolve(v, -1);
                }
                memcpy(d, &p, sizeof(p));
                break;
            }
            case LIFT_MAYBEPTR: {
                uint32_t v = be32(s);
                uintptr_t p = v;
                if (v >= 0x80000000u) {
                    void* h = findFunc(v);
                    if (h == NULL && (findSym(v) != NULL || findPart(v) != NULL)) {
                        h = resolve(v, -1);
                    }
                    if (h != NULL) {
                        p = (uintptr_t)h;
                    }
                }
                memcpy(d, &p, sizeof(p));
                break;
            }
            case LIFT_REC:
                liftElems(s, d, o->sub, 1);
                break;
            case LIFT_BITS: {
                uint64_t unit = 0, host = 0;
                int bits = o->size * 8;
                for (int b = 0; b < o->size; b++) {
                    unit = (unit << 8) | s[b];
                    host |= (uint64_t)d[b] << (8 * b);
                }
                uint64_t mask = o->width >= 64 ? ~0ull : ((1ull << o->width) - 1);
                uint64_t val = (unit >> (bits - o->n64Bit - o->width)) & mask;
                host = (host & ~(mask << o->hostBit)) | (val << o->hostBit);
                for (int b = 0; b < o->size; b++) {
                    d[b] = (uint8_t)(host >> (8 * b));
                }
                break;
            }
        }
    }
}

// Display-list commands whose second word is an address (F3DEX2: G_VTX, G_MTX, G_MOVEWORD, G_MOVEMEM, G_DL,
// G_RDPHALF_1, G_SETTIMG, G_SETZIMG, G_SETCIMG). Every other command's second word is a value, and some values look
// like resident addresses: G_TEXTURE's scale 0x80008000 (0.5, 0.5) was relocated to a host pointer, so the habitat
// map's signpost pins sampled their frame texture at a garbage scale and came out cut into strips.
static int gfxWordIsAddress(uint8_t op) {
    switch (op) {
        case 0x01: case 0xDA: case 0xDB: case 0xDC: case 0xDE: case 0xE1: case 0xFD: case 0xFE: case 0xFF:
            return 1;
        default:
            return 0;
    }
}

static void liftElems(const uint8_t* src, uint8_t* dst, int type, uint32_t count) {
    const LiftType* t = &gLiftTypes[type];
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* s = src + (size_t)i * t->n64Size;
        uint8_t* d = dst + (size_t)i * t->hostSize;
        for (uint32_t k = 0; k < t->opCount; k++) {
            applyOp(&gLiftOps[t->opStart + k], s, d);
        }
        if (type == gLiftGfxType && !gfxWordIsAddress(s[0])) {
            uintptr_t w1 = be32(s + 4); // the host Gfx: two pointer-sized words
            memcpy(d + sizeof(uintptr_t), &w1, sizeof(w1));
        }
    }
}

static int sWarnedUnknown;
static int typeIsBytes(int type);

// Whether a type's lifted form holds host pointers (pointer, function pointer or maybe-pointer words, at any depth).
static int typeHasPtr(int type) {
    const LiftType* t = &gLiftTypes[type];
    for (uint32_t i = 0; i < t->opCount; i++) {
        const LiftOp* o = &gLiftOps[t->opStart + i];
        if (o->kind == LIFT_PTR || o->kind == LIFT_FNPTR || o->kind == LIFT_MAYBEPTR) {
            return 1;
        }
        if (o->kind == LIFT_REC && typeHasPtr(o->sub)) {
            return 1;
        }
    }
    return 0;
}

static int sAudit = -1;
#define AUDIT (sAudit < 0 ? (sAudit = getenv("PORT_LIFT_AUDIT") != NULL) : sAudit)
static uint32_t sPointerTails;

// A pointer into a symbol's storage that cannot be read through the pointer's type. gen_lift.py sizes a symbol up to
// the next named one, so a symbol declared as one small object (D_8200923C, one Color_RGBA8) also owns the unnamed data
// after it, laid out as more elements of its own type. When that type holds no pointers and the pointee type does
// (the 14 rule-row string tables of the Battle Mode rules lists, char*[] at 0x82009240..0x82009278), the storage
// there is the N64's 32-bit words, and reading them as host pointers crashes (ルールを見る, every mode). Such data is
// lifted on its own as the pointee type, as unnamed data is. Only for initialized data: bss is written by host code
// in the symbol's host layout.
static int pointsIntoForeignTail(const LiftSym* s, uint32_t v, int pointee) {
    if (pointee < 0 || s->bss || v >= s->addr + s->n64Ext) {
        return 0;
    }
    if (pointee == s->type) {
        // the symbol's own type, but not at an element boundary: another table of that type after it
        uint32_t n = gLiftTypes[pointee].n64Size;
        if (n == 0 || (v - s->addr) % n == 0 || findPart(v) == NULL) {
            return 0;
        }
        if (TRACE || AUDIT) {
            fprintf(stderr, "[lift] pointer 0x%08X into the symbol at 0x%08X (type %d x%u) between two elements: "
                    "lifted on its own\n", v, s->addr, s->type, s->count);
        }
        sPointerTails++;
        return 1;
    }
    if (AUDIT && typeIsBytes(pointee) && !typeIsBytes(s->type) && findPart(v) != NULL) {
        // not redirected (code reads lifted words through byte pointers on purpose, Lift_ScalarSize), only listed
        fprintf(stderr, "[lift] audit: byte pointer 0x%08X into the converted data of the symbol at 0x%08X (type %d)\n",
                v, s->addr, s->type);
    }
    if (typeHasPtr(s->type) || !typeHasPtr(pointee)) {
        return 0;
    }
    if (findPart(v) == NULL) {
        return 0;
    }
    if (TRACE || AUDIT) {
        fprintf(stderr, "[lift] pointer 0x%08X into the pointer-free data of the symbol at 0x%08X (type %d x%u), "
                "read as type %d: lifted on its own\n", v, s->addr, s->type, s->count, pointee);
    }
    sPointerTails++;
    return 1;
}

// Whether data pointed at as `pointee` can be read in a lazy block lifted as another type. An unnamed block runs to
// the next named symbol, so it can cover tables of other types after the one it was lifted for (after the Battle Mode
// rules' records at 0x820092C8 come the string tables their rows point at): a pointer into those gets its own block.
static int lazyFits(const LazyBlock* b, uint32_t v, int pointee) {
    if (pointee < 0) {
        return 1;
    }
    if (b->type == pointee) {
        // an element of the block's own type must start on an element boundary: the mode 2 rule records
        // (0x820093A4) are 0xDC bytes, not a whole number of records, after the mode 0 ones (0x820092C8)
        uint32_t n = gLiftTypes[pointee].n64Size;
        return n == 0 || (v - b->addr) % n == 0;
    }
    if (b->type < 0 || typeIsBytes(b->type)) {
        return !typeHasPtr(pointee) && typeIsBytes(pointee);
    }
    return 0;
}

static void* resolve(uint32_t v, int pointee) {
    if (v == 0) {
        return NULL;
    }
    if (v < 0x80000000u || v >= 0xA0000000u) {
        return (void*)(uintptr_t)v; // segment addresses, offsets and small numbers stay as they are
    }
    // the start of data the port defines in C (an end pointer of a lifted symbol could share the address)
    void* hostData = findHostData(v);
    if (hostData != NULL) {
        return hostData;
    }
    const LiftSym* s = findSym(v);
    if (s != NULL && v == s->addr + s->n64Ext && v != s->addr && findPart(v) != NULL && nextBound(v) > v) {
        // A new object can begin at the preceding symbol's N64 end, even when
        // both are byte arrays (battle command streams). Resolve that data in
        // its own host allocation rather than returning the previous one's end.
        // Addresses outside the image retain their ordinary one-past meaning.
        if (AUDIT) {
            fprintf(stderr, "[lift] audit: pointer 0x%08X after the symbol at 0x%08X: the data there, not its end\n",
                    v, s->addr);
        }
        s = NULL;
    }
    if (s != NULL && pointsIntoForeignTail(s, v, pointee)) {
        s = NULL;
    }
    if (s != NULL) {
        if (v == s->addr) {
            return s->host;
        }
        if (v == s->addr + s->n64Ext) {
            return (uint8_t*)s->host + (size_t)gLiftTypes[s->type].hostSize * s->count;
        }
        long off = translate(s->type, v - s->addr);
        if (off < 0) {
            off = 0;
        }
        return (uint8_t*)s->host + off;
    }
    void* fn = findFunc(v);
    if (fn != NULL) {
        return fn;
    }
    for (uint32_t i = 0; i < sLazyCount; i++) {
        LazyBlock* b = &sLazy[i];
        if (v >= b->addr && v < b->addr + b->n64Ext) {
            if (!lazyFits(b, v, pointee)) {
                if (AUDIT) {
                    fprintf(stderr, "[lift] pointer 0x%08X into the unnamed block at 0x%08X (type %d), read as type %d: "
                            "lifted on its own\n", v, b->addr, b->type, pointee);
                }
                continue; // another table that only follows this block's start (the rules' row and record tables)
            }
            long off = b->type >= 0 ? translate(b->type, v - b->addr) : (long)(v - b->addr);
            return b->host + (off < 0 ? 0 : off);
        }
    }
    const LiftPart* part = findPart(v);
    if (part == NULL) {
        if (TRACE || sWarnedUnknown++ < 20) {
            fprintf(stderr, "[lift] pointer 0x%08X is not in any image's data; left as is\n", v);
        }
        return (void*)(uintptr_t)v;
    }
    // Unnamed data: lift from here to the next symbol boundary.
    uint32_t end = nextBound(v);
    if (end > part->vram + part->size) {
        end = part->vram + part->size;
    }
    if (sLazyCount == sLazyCap) {
        sLazyCap = sLazyCap ? sLazyCap * 2 : 256;
        sLazy = realloc(sLazy, sLazyCap * sizeof(*sLazy));
    }
    LazyBlock* b = &sLazy[sLazyCount++];
    b->addr = v;
    b->n64Ext = end - v;
    b->type = pointee;
    b->image = part->image;
    b->rom = part->rom + (v - part->vram); // offset in the image
    if (pointee >= 0 && gLiftTypes[pointee].n64Size != 0) {
        b->count = b->n64Ext / gLiftTypes[pointee].n64Size;
        if (b->count == 0) {
            b->count = 1;
        }
        b->hostSize = b->count * gLiftTypes[pointee].hostSize;
    } else {
        b->type = -1;
        b->count = b->n64Ext;
        b->hostSize = b->n64Ext;
    }
    b->host = calloc(1, b->hostSize + 16);
    uint8_t* host = b->host;
    int type = b->type;
    uint32_t count = b->count, rom = b->rom, ext = b->n64Ext;
    if (TRACE) {
        fprintf(stderr, "[lift] unnamed 0x%08X..0x%08X as type %d x%u\n", v, end, type, count);
    }
    // sLazy may move while lifting (nested lazies): use the copies above
    size_t isz;
    const uint8_t* img = imageBytes(b->image, &isz);
    isz = imageDataEnd(b->image, img, isz);
    liftRange(img, isz, rom, ext, host, type, count);
    return host;
}

void* Lift_Resolve(uint32_t addr) {
    return resolve(addr, -1);
}

void* Lift_ResolveAs(uint32_t addr, int type) {
    return resolve(addr, type);
}

// A type kept in its N64 byte form: same size on both sides and nothing but single bytes or raw copies.
static int typeIsBytes(int type) {
    const LiftType* t = &gLiftTypes[type];
    if (t->n64Size != t->hostSize) {
        return 0;
    }
    for (uint32_t i = 0; i < t->opCount; i++) {
        const LiftOp* o = &gLiftOps[t->opStart + i];
        if (o->kind == LIFT_RAW || (o->kind == LIFT_SCALAR && o->size == 1)) {
            continue;
        }
        if (o->kind == LIFT_REC && typeIsBytes(o->sub)) {
            continue;
        }
        return 0;
    }
    return 1;
}

// ---- Index of the named symbols' host ranges -----------------------------------------------------------------------
// The renderer asks Lift_IsRaw / Lift_IsLifted for nearly every pointer in a display list, many thousands of times per
// frame, and the answer used to be a scan of all ~21000 symbols (the top CPU item of a replay run). The symbols' host
// addresses are fixed at link time, so the ranges are sorted once and searched by bisection. The result is the same
// as the scan's: the first symbol (lowest table index) whose range holds the pointer. If two ranges ever overlap, the
// index is not used and the scan stays.
typedef struct SymSpan {
    const uint8_t* lo;
    const uint8_t* hi;
    uint32_t idx;
} SymSpan;
static SymSpan* sSymSpans;
static uint32_t sSymSpanCount;
static int sSymIndexState; // 0: not built, 1: built, 2: ranges overlap (scan); read and set with acquire/release:
                            // the renderer's thread may see it before the game thread's build otherwise

static int spanCmp(const void* a, const void* b) {
    const SymSpan* x = a;
    const SymSpan* y = b;
    return x->lo < y->lo ? -1 : x->lo > y->lo ? 1 : 0;
}

static void buildSymIndex(void) {
    SymSpan* spans = malloc(sizeof(SymSpan) * (gLiftSymCount ? gLiftSymCount : 1));
    uint32_t n = 0;
    int state = 1;
    for (uint32_t i = 0; i < gLiftSymCount; i++) {
        const LiftSym* sy = &gLiftSyms[i];
        size_t hs = (size_t)gLiftTypes[sy->type].hostSize * sy->count;
        if (sy->host != NULL && hs > 0) {
            spans[n].lo = (const uint8_t*)sy->host;
            spans[n].hi = (const uint8_t*)sy->host + hs;
            spans[n].idx = i;
            n++;
        }
    }
    qsort(spans, n, sizeof(SymSpan), spanCmp);
    for (uint32_t i = 1; i < n; i++) {
        if (spans[i].lo < spans[i - 1].hi) {
            state = 2;
            break;
        }
    }
    if (state == 2) {
        free(spans);
        spans = NULL;
        n = 0;
    }
    static int sBuilding;
    if (__atomic_exchange_n(&sBuilding, 1, __ATOMIC_ACQ_REL) == 0) { // (one builder publishes; a second one drops its copy)
        sSymSpans = spans;
        sSymSpanCount = n;
        __atomic_store_n(&sSymIndexState, state, __ATOMIC_RELEASE);
    } else {
        free(spans);
        while (__atomic_load_n(&sSymIndexState, __ATOMIC_ACQUIRE) == 0) {
        }
    }
}

// Index of the symbol whose host range holds h (the lowest if several do), or -1.
static int findSymByHost(const uint8_t* h) {
    int state = __atomic_load_n(&sSymIndexState, __ATOMIC_ACQUIRE);
    if (state == 0) {
        buildSymIndex();
        state = __atomic_load_n(&sSymIndexState, __ATOMIC_ACQUIRE);
    }
    if (state == 1) {
        uint32_t lo = 0, hi = sSymSpanCount; // last span with lo <= h
        while (lo < hi) {
            uint32_t mid = (lo + hi) / 2;
            if (sSymSpans[mid].lo <= h) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        if (lo > 0 && h < sSymSpans[lo - 1].hi) {
            return (int)sSymSpans[lo - 1].idx;
        }
        return -1;
    }
    for (uint32_t i = 0; i < gLiftSymCount; i++) {
        const LiftSym* sy = &gLiftSyms[i];
        size_t hs = (size_t)gLiftTypes[sy->type].hostSize * sy->count;
        if (sy->host != NULL && h >= (const uint8_t*)sy->host && h < (const uint8_t*)sy->host + hs) {
            return (int)i;
        }
    }
    return -1;
}

static int liftIsRawSlow(const uint8_t* h) {
    for (uint32_t i = 0; i < sLazyCount; i++) {
        const LazyBlock* b = &sLazy[i];
        if (h >= b->host && h < b->host + b->hostSize) {
            return b->type < 0 || typeIsBytes(b->type);
        }
    }
    int s = findSymByHost(h);
    return s >= 0 ? typeIsBytes(gLiftSyms[s].type) : 0;
}

// The same pointers are asked about every frame (a model's display lists, vertices and matrices), and the answer
// is a scan of the unnamed blocks plus a search of the symbols: the recent answers are kept. The symbols' ranges are
// fixed, the unnamed blocks only ever get more, so an answer stays right until the block count changes; entries carry
// the count they were made at. One 64-bit word per entry (pointer, count, answer), read and written whole, so
// threads need no lock.
enum { kRawCacheBits = 12 };
static uint64_t sRawCache[1u << kRawCacheBits];

int Lift_IsRaw(const void* host) {
    const uint8_t* h = host;
    const uint64_t gen = sLazyCount & 0x7FFF;
    const uint64_t key = ((uint64_t)(uintptr_t)h << 16) | (gen << 1);
    uint32_t slot = (uint32_t)(((uint64_t)(uintptr_t)h >> 2) * 0x9E3779B97F4A7C15ull >> (64 - kRawCacheBits));
    uint64_t e = __atomic_load_n(&sRawCache[slot], __ATOMIC_RELAXED);
    if ((e & ~(uint64_t)1) == key && e != 0) {
        return (int)(e & 1);
    }
    int r = liftIsRawSlow(h) != 0;
    __atomic_store_n(&sRawCache[slot], key | (uint64_t)r, __ATOMIC_RELAXED);
    return r;
}

// The scalar size a host pointer's lifted data was converted with: 2 or 4 when it lies in data typed as an array of
// 16- or 32-bit scalars (each element in host byte order), 1 when it kept its N64 byte form, 0 when it is not lifted
// data at all.
int Lift_ScalarSize(const void* host) {
    const uint8_t* h = host;
    for (uint32_t i = 0; i < sLazyCount; i++) {
        const LazyBlock* b = &sLazy[i];
        if (h >= b->host && h < b->host + b->hostSize) {
            return 1;
        }
    }
    for (uint32_t i = 0; i < gLiftSymCount; i++) {
        const LiftSym* sy = &gLiftSyms[i];
        const LiftType* t = &gLiftTypes[sy->type];
        size_t hs = (size_t)t->hostSize * sy->count;
        if (sy->host != NULL && h >= (const uint8_t*)sy->host && h < (const uint8_t*)sy->host + hs) {
            if (typeIsBytes(sy->type)) {
                return 1;
            }
            if (t->opCount == 1 && t->n64Size == t->hostSize && gLiftOps[t->opStart].kind == LIFT_SCALAR) {
                return gLiftOps[t->opStart].size;
            }
            return 1;
        }
    }
    return 0;
}

void* Lift_FindFunc(uint32_t addr) {
    return findFunc(addr);
}

void* Lift_ResolveCode(uint32_t addr) {
    void* fn = findFunc(addr);
    const LiftPart* part = fn == NULL ? findPart(addr) : NULL;
    if (part != NULL) {
        // handwritten jump stubs (fragment 001's callback slots): `j target; nop`, read straight from the image (the
        // stubs are code, so resolve() could hand back a lifted block that does not hold the original words)
        size_t size = 0;
        const uint8_t* img = imageBytes(part->image, &size);
        size_t at = part->rom + (addr - part->vram);
        if (img != NULL && at + 4 <= size) {
            uint32_t w = be32(img + at);
            if ((w >> 26) == 2) {
                fn = findFunc((addr & 0xF0000000u) | ((w & 0x3FFFFFFu) << 2));
            }
        }
    }
    return fn;
}

int Lift_IsLifted(const void* host) {
    const uint8_t* h = host;
    for (uint32_t i = 0; i < sLazyCount; i++) {
        if (h >= sLazy[i].host && h < sLazy[i].host + sLazy[i].hostSize) {
            return 1;
        }
    }
    return findSymByHost(h) >= 0;
}

uint32_t Lift_N64Addr(const void* host) {
    const uint8_t* h = host;
    for (uint32_t i = 0; i < sLazyCount; i++) {
        const LazyBlock* b = &sLazy[i];
        if (h >= b->host && h < b->host + b->hostSize && (b->type < 0 || typeIsBytes(b->type))) {
            return b->addr + (uint32_t)(h - b->host); // unnamed data kept as bytes
        }
    }
    for (uint32_t i = 0; i < gLiftSymCount; i++) {
        const LiftSym* s = &gLiftSyms[i];
        size_t hs = (size_t)gLiftTypes[s->type].hostSize * s->count;
        if (h >= (const uint8_t*)s->host && h < (const uint8_t*)s->host + hs) {
            // only exact element starts map back precisely; good enough for the callers (identity checks)
            const LiftType* t = &gLiftTypes[s->type];
            size_t off = h - (const uint8_t*)s->host;
            return s->addr + (uint32_t)(off / t->hostSize) * t->n64Size;
        }
    }
    for (uint32_t i = 0; i < gLiftFuncCount; i++) {
        if (gLiftFuncs[i].fn == host) {
            return gLiftFuncs[i].addr;
        }
    }
    return 0;
}

// The bytes at N64 link address addr as the image holds them (big-endian, relocated pointers as link
// addresses), with at least len bytes available; NULL otherwise. For data the lifter typed too small.
const uint8_t* Lift_ImageData(uint32_t addr, uint32_t len) {
    int image = Lift_ImageOfAddr(addr);
    if (image < 0 || addr < gLiftImages[image].vram) {
        return NULL;
    }
    size_t size;
    const uint8_t* img = imageBytes(image, &size);
    uint32_t off = addr - gLiftImages[image].vram;
    if (img == NULL || (size_t)off + len > imageDataEnd(image, img, size)) {
        return NULL;
    }
    return img + off;
}

int Lift_ImageOfAddr(uint32_t addr) {
    for (uint32_t i = 1; i < gLiftImageCount; i++) {
        if ((addr & 0xFFF00000u) == (gLiftImages[i].vram & 0xFFF00000u)) {
            return (int)i;
        }
    }
    return (addr >= 0x80000000u && addr < 0x81000000u) ? 0 : -1;
}

// Bytes of an image that hold initialized data. A fragment's ROM image ends with its relocation table at
// relocOffset (header word 0x14); symbols past it are bss, and lifting them from the image would read the table.
static size_t imageDataEnd(int image, const uint8_t* rom, size_t romSize) {
    if (image > 0 && rom != NULL && romSize >= 0x20 && memcmp(rom + 8, "FRAGMENT", 8) == 0) {
        uint32_t reloc = be32(rom + 0x14);
        if (reloc != 0 && reloc < romSize) {
            return reloc;
        }
    }
    return romSize;
}

// Lifts the part of [rom, rom + ext) that lies in initialized data (below dataEnd); the rest stays zero (bss).
static void liftRange(const uint8_t* img, size_t dataEnd, uint32_t rom, uint32_t ext, uint8_t* host, int type,
                      uint32_t count) {
    if (img == NULL || rom >= dataEnd) {
        return;
    }
    if (rom + ext > dataEnd) {
        uint32_t avail = (uint32_t)(dataEnd - rom);
        if (type >= 0) {
            uint32_t n64 = gLiftTypes[type].n64Size;
            uint32_t whole = n64 != 0 ? avail / n64 : 0;
            count = whole < count ? whole : count;
        } else {
            ext = avail;
        }
    }
    if (type >= 0) {
        liftElems(img + rom, host, type, count);
    } else {
        memcpy(host, img + rom, ext);
    }
}

// The renderer reads textures and palettes byte by byte, in the N64's big-endian order. Lifted data typed as an array
// of 16- or 32-bit scalars holds each element in host byte order (liftElems swapped it), so a texture the C code
// declares as u16[]/u32[] (e.g. the battle strip wipe's sawtooth edge, D_821942D8) reached TMEM with its texels
// shuffled inside each word. Register those arrays with the renderer, as tools/gen_word_arrays.py does for the game's
// own C arrays: a TMEM load from them swaps each word back (libultraship interpreter.cpp, Port_RegisterWordArray).
// bss is left out: what the game writes there as words is host order too, but DMA'd bytes are not, and no texture
// is loaded from a lifted bss word array. PORT_NO_LIFT_WORD_ARRAYS=1 turns this off (the old picture).
extern void Port_RegisterWordArray(const void* start, unsigned long bytes, int wordSize);
static void registerWordArrays(void) {
    static int done = 0;
    const char* off = getenv("PORT_NO_LIFT_WORD_ARRAYS");
    uint32_t n = 0;
    if (done) {
        return;
    }
    done = 1;
    if (off != NULL && off[0] != '\0' && off[0] != '0') {
        return;
    }
    for (uint32_t i = 0; i < gLiftSymCount; i++) {
        const LiftSym* s = &gLiftSyms[i];
        const LiftType* t = &gLiftTypes[s->type];
        if (s->bss || s->host == NULL || t->opCount != 1 || t->n64Size != t->hostSize) {
            continue;
        }
        const LiftOp* o = &gLiftOps[t->opStart];
        if (o->kind != LIFT_SCALAR || (o->size != 2 && o->size != 4) || o->n64Stride != o->size) {
            continue;
        }
        Port_RegisterWordArray(s->host, (unsigned long)t->hostSize * s->count, o->size);
        n++;
    }
    if (TRACE) {
        fprintf(stderr, "[lift] %u word arrays registered with the renderer\n", n);
    }
}

void Lift_LoadImage(int image) {
    size_t romSize;
    const uint8_t* rom = imageBytes(image, &romSize);
    uint32_t n = 0;

    registerWordArrays();
    romSize = imageDataEnd(image, rom, romSize);

    for (uint32_t i = 0; i < gLiftSymCount; i++) {
        const LiftSym* s = &gLiftSyms[i];
        if (s->image != image) {
            continue;
        }
        size_t hs = (size_t)gLiftTypes[s->type].hostSize * s->count;
        memset(s->host, 0, hs);
        if (!s->bss) {
            liftRange(rom, romSize, s->rom, s->n64Ext, s->host, s->type, s->count);
        }
        n++;
    }
    for (uint32_t i = 0; i < sLazyCount; i++) {
        LazyBlock b = sLazy[i];
        if (b.image == image && rom != NULL) {
            memset(b.host, 0, b.hostSize);
            liftRange(rom, romSize, b.rom, b.n64Ext, b.host, b.type, b.count);
        }
    }
    if (TRACE) {
        fprintf(stderr, "[lift] image %d (%s): %u symbols\n", image,
                image >= 0 && (uint32_t)image < gLiftImageCount ? gLiftImages[image].name : "?", n);
    }
}

// PORT_LIFT_AUDIT=1: lifts every image once and lists the pointers that pointsIntoForeignTail() redirected (stderr),
// then exits. Run after regenerating the lifter tables or changing an extern data declaration.
void Lift_AuditAll(void) {
    if (!AUDIT) {
        return;
    }
    for (uint32_t i = 0; i < gLiftImageCount; i++) {
        Lift_LoadImage((int)i);
    }
    fprintf(stderr, "[lift] audit: %u images, %u pointers into pointer-free symbol tails, %u unnamed blocks\n",
            gLiftImageCount, sPointerTails, sLazyCount);
    exit(0);
}
