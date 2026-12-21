/* PORT: not part of the decomp. Port helpers for the memory maps (game/src/2CA0.c): fragment headers, and data blobs
 * that the game relocates into RAM, from Plethron's and Stadion's memmap.c. */
#include <stdio.h>
#include <stdlib.h>
#include "global.h"
#include "../../src/port/DiaulosPort.h"

/*
 * PORT: fragment headers in ROM data are big-endian. The first word after the jump is always a nop (0), which is
 * reused as the "already byte swapped" marker so this can be called from every entry point.
 */
#define PORT_FRAGMENT_SWAPPED 0x50525453
void Memmap_NormalizeFragmentHeader(struct Fragment* f) {
    if (f->inst[1] != PORT_FRAGMENT_SWAPPED) {
        f->headerSize = PORT_BE32(f->headerSize);
        f->relocOffset = PORT_BE32(f->relocOffset);
        f->sizeInRom = PORT_BE32(f->sizeInRom);
        f->sizeInRam = PORT_BE32(f->sizeInRam);
        f->inst[1] = PORT_FRAGMENT_SWAPPED;
    }
}

/*
 * PORT: virtual 32-bit address space for data blobs (models) that the game relocates into RAM and keeps several of at
 * once. All of them are linked at the same slot address (e.g. 0x8FF00000), so without relocation their addresses
 * collide. Each loaded blob gets a pseudo base here; same-slot pointers in its data are rewritten to it (see
 * Port_RelocateDataBlob) and Port_VResolve maps pseudo addresses back to host memory.
 */
#define PORT_VBASE 0x30000000u
#define PORT_VBLOBS 512
struct PortVBlob {
    u8* host;
    u32 size;
    u32 link; // slot base the blob was linked at
};
static struct PortVBlob sVBlobs[PORT_VBLOBS];
// Bounding range of the registered blobs: Port_VIsRaw runs for most pointers of a display list and almost all of them
// are outside every blob. Widened when a blob is added, recomputed when one goes (so it is never narrower than the blobs).
static const u8* sVLo = (const u8*)UINTPTR_MAX;
static const u8* sVHi = NULL;

static u64 sVGen;
static void Port_VUpdateBounds(void) {
    int i;
    __atomic_fetch_add(&sVGen, 1, __ATOMIC_RELAXED);
    const u8* lo = (const u8*)UINTPTR_MAX;
    const u8* hi = NULL;
    for (i = 0; i < PORT_VBLOBS; i++) {
        if (sVBlobs[i].host != NULL) {
            if (sVBlobs[i].host < lo) lo = sVBlobs[i].host;
            if (sVBlobs[i].host + sVBlobs[i].size > hi) hi = sVBlobs[i].host + sVBlobs[i].size;
        }
    }
    sVLo = lo;
    sVHi = hi;
}

// Drops every blob that overlaps [start, start + size): its memory is being handed out again. The pools release blobs
// without telling the port (a pool reset, a freed block), and a stale entry keeps the new contents looking like blob
// data: display-list translation then byte-swaps and caches them (a Gym Leader Castle order screen's projection
// matrices, allocated over a released model, flickered every other frame) and an archive file loaded there kept its
// link addresses.
void Port_VForgetRange(const void* start, size_t size) {
    int i;
    int dropped = 0;
    for (i = 0; i < PORT_VBLOBS; i++) {
        if (sVBlobs[i].host != NULL && sVBlobs[i].host < (const u8*)start + size &&
            (const u8*)start < sVBlobs[i].host + sVBlobs[i].size) {
            if (PORT_GETENV_ONCE("PORT_TRACE_VBLOB"))
                fprintf(stderr, "[vblob] forget slot %d host %p\n", i, sVBlobs[i].host);
            sVBlobs[i].host = NULL;
            dropped = 1;
        }
    }
    // The fragment slot maps too: a slot keeps the last image relocated there (a mini-game's model blob in slot 239)
    // after the pool hands its memory out again, and the display-list translator reads anything inside a mapped slot
    // as big-endian N64 data (gfx_translate.cpp InRaw). After a mini-game, the Mini-Game Park's own display lists
    // were allocated over the game's released models and drawn as garbage: the cards missing, the guide at half size.
    for (i = 0; i < 240; i++) {
        if (gFragments[i].vaddr != 0 && gFragments[i].vaddr < (uintptr_t)start + size &&
            (uintptr_t)start < gFragments[i].vaddr + gFragments[i].size) {
            gFragments[i].vaddr = 0;
            gFragments[i].size = 0;
            dropped = 1;
        }
    }
    if (dropped) {
        Port_VUpdateBounds();
        Port_GfxFlushCache();
    }
}

u32 Port_VAlloc(void* host, u32 size, u32 link) {
    int i;
    if (size > 0x100000) {
        return 0;
    }
    // The pool hands the same memory out again after a blob is released; drop every stale entry that overlaps the
    // new one so lookups by host address (Port_VAddrOfLink, Port_VIsRaw) and by pseudo address cannot find the old
    // blob. Model blobs are released by resetting their pool, which never calls Port_VFree, so this is also where the
    // translations made from the old blob's bytes must go: they are cached by host address, and the next model loaded
    // at that address drew with the previous one's display lists and vertices wherever a list started at the same
    // offset (the intro's Charizard and Blastoise, loaded one after another into the same pool, spiked).
    Port_VForgetRange(host, size);
    for (i = 0; i < PORT_VBLOBS; i++) {
        if (sVBlobs[i].host == NULL) {
            sVBlobs[i].host = host;
            sVBlobs[i].size = size;
            sVBlobs[i].link = link;
            Port_VUpdateBounds();
            if (PORT_GETENV_ONCE("PORT_TRACE_VBLOB"))
                fprintf(stderr, "[vblob] alloc slot %d host %p size 0x%x link 0x%08x\n", i, host, size, link);
            return PORT_VBASE + (u32)i * 0x100000;
        }
    }
    return 0;
}

void Port_VFree(void* host) {
    int i;
    for (i = 0; i < PORT_VBLOBS; i++) {
        if (sVBlobs[i].host == (u8*)host) {
            if (PORT_GETENV_ONCE("PORT_TRACE_VBLOB"))
                fprintf(stderr, "[vblob] free slot %d host %p\n", i, host);
            sVBlobs[i].host = NULL;
        }
    }
    Port_VUpdateBounds();
    Port_GfxFlushCache();
}

void* Port_VResolve(uintptr_t addr) {
    if (addr >= PORT_VBASE && addr < PORT_VBASE + PORT_VBLOBS * 0x100000u) {
        struct PortVBlob* b = &sVBlobs[(addr - PORT_VBASE) >> 20];
        u32 off = addr & 0xFFFFF;
        if (b->host != NULL && off < b->size) {
            return b->host + off;
        }
    }
    return NULL;
}

// The blobs' memory is asked about for the same pointers every frame and the answer is a scan of all the slots: the
// recent answers are kept, each with the number of changes to the blobs it was made at (sVGen: any blob added or
// dropped). One 64-bit word per entry (pointer, generation, answer), read and written whole, so threads need no lock.
enum { kVRawCacheBits = 12 };
static u64 sVRawCache[1u << kVRawCacheBits];

int Port_VIsRaw(const void* p) {
    if ((const u8*)p < sVLo || (const u8*)p >= sVHi) {
        return 0;
    }
    {
        const u64 gen = __atomic_load_n(&sVGen, __ATOMIC_RELAXED) & 0x7FFF;
        const u64 key = ((u64)(uintptr_t)p << 16) | (gen << 1);
        const u32 slot = (u32)((((u64)(uintptr_t)p >> 2) * 0x9E3779B97F4A7C15ull) >> (64 - kVRawCacheBits));
        const u64 e = __atomic_load_n(&sVRawCache[slot], __ATOMIC_RELAXED);
        int i, r = 0;
        if ((e & ~(u64)1) == key && e != 0) {
            return (int)(e & 1);
        }
        for (i = 0; i < PORT_VBLOBS; i++) {
            if (sVBlobs[i].host != NULL && (const u8*)p >= sVBlobs[i].host &&
                (const u8*)p < sVBlobs[i].host + sVBlobs[i].size) {
                r = 1;
                break;
            }
        }
        __atomic_store_n(&sVRawCache[slot], key | (u64)r, __ATOMIC_RELAXED);
        return r;
    }
}

// Link address of a pseudo address (0 if it is not one of a registered blob).
u32 Port_VLinkOf(uintptr_t addr) {
    if (addr >= PORT_VBASE && addr < PORT_VBASE + PORT_VBLOBS * 0x100000u) {
        struct PortVBlob* b = &sVBlobs[(addr - PORT_VBASE) >> 20];
        u32 off = addr & 0xFFFFF;
        if (b->host != NULL && off < b->size) {
            return b->link + off;
        }
    }
    return 0;
}

// Pseudo address of a link address inside the blob that starts at 'host' (0 if the blob is not registered).
u32 Port_VAddrOfLink(void* host, u32 linkAddr) {
    int i;
    for (i = PORT_VBLOBS - 1; i >= 0; i--) {
        if (sVBlobs[i].host == (u8*)host) {
            return PORT_VBASE + (u32)i * 0x100000 + (linkAddr & 0xFFFFF);
        }
    }
    return 0;
}

// Rewrites the same-slot pointer words of a freshly loaded data blob (R_MIPS_32 entries of its relocation table) to the
// blob's pseudo base. Code relocations are skipped: the blob's MIPS code never runs here.
u32 Port_RelocateDataBlob(struct Fragment* f) {
    struct RelocTable* tbl;
    u32 link;
    u32 vbase;
    u32 i;
    u32 n;

    Memmap_NormalizeFragmentHeader(f);
    {
        // entry instruction is `j target`; the target's high bits are the slot base
        u32 insn = PORT_BE32(f->inst[0]);
        link = (((insn & 0x03FFFFFF) << 2) | 0x80000000) & 0xFFF00000;
    }
    vbase = Port_VAlloc(f, f->sizeInRam, link);
    if (vbase == 0) {
        return 0;
    }
    tbl = (struct RelocTable*)((u8*)f + f->relocOffset);
    n = PORT_BE32(tbl->nRelocations);
    for (i = 0; i < n; i++) {
        u32 reloc = PORT_BE32(tbl->relocations[i]);
        if (((reloc & 0x7F000000) >> 24) == R_MIPS_32) {
            u8* w = (u8*)f + (reloc & 0xFFFFFF);
            u32 v = Port_ReadBE32(w);
            if ((v & 0xFFF00000) == link) {
                v = vbase + (v & 0xFFFFF);
                w[0] = v >> 24;
                w[1] = v >> 16;
                w[2] = v >> 8;
                w[3] = v;
            }
        }
    }
    // The relocation table is the blob's bss: Memmap_RelocateFragment clears it on N64 once the words are relocated,
    // but returns before that here (PORT_STATIC_FRAGMENTS). Model data points into it (Grimer's second scrolling
    // sludge texture, fragment26_164400.c, is a cleared buffer there), so clear it as the game does.
    if (f->sizeInRam > f->relocOffset) {
        bzero((u8*)f + f->relocOffset, f->sizeInRam - f->relocOffset);
    }
    return vbase;
}


// PORT (from stadion): some data archives (the model archive) hold relocatable fragments whose entry point is a small MIPS function the
// game calls to look up its data (e.g. "return &geoLayout[arg0]"). Their code was never decompiled, so it is run
// here by a minimal interpreter for leaf functions: integer ALU ops, branches, loads from the blob itself; no calls.
// Link addresses in the result are returned as the blob's pseudo address, like the pointers inside the blob.
static u32 Port_BlobLoad32(struct Fragment* f, u32 link, u32 addr, int* ok) {
    u8* p = (u8*)f + (addr - link);
    if (addr < link || addr + 4 > link + f->sizeInRam) {
        *ok = 0;
        return 0;
    }
    return Port_ReadBE32(p);
}

uintptr_t Port_CallBlobEntry(void* frag, s32 a0, s32 a1) {
    static int sTraceBlob = -1;
    struct Fragment* f = (struct Fragment*)frag;
    u32 r[32] = { 0 };
    u32 insn0, link, pc, next, size;
    int steps, ok = 1;

    if (f == NULL) {
        return 0;
    }
    if (sTraceBlob < 0) {
        sTraceBlob = getenv("PORT_TRACE_BLOB") != NULL; // debug: one line per interpreted instruction
    }
    insn0 = PORT_BE32(f->inst[0]);
    link = (((insn0 & 0x03FFFFFF) << 2) | 0x80000000) & 0xFFF00000;
    pc = ((insn0 & 0x03FFFFFF) << 2) | (link & 0xF0000000);
    size = f->sizeInRam;
    r[4] = (u32)a0;
    r[5] = (u32)a1;
    r[29] = 0xFFFFFF00; // stack writes are ignored
    r[31] = 0xDEAD0000;
    next = pc + 4;
    for (steps = 0; steps < 100000; steps++) {
        u32 in = Port_BlobLoad32(f, link, pc, &ok);
        u32 op = in >> 26, rs = (in >> 21) & 31, rt = (in >> 16) & 31, rd = (in >> 11) & 31, sa = (in >> 6) & 31;
        s32 imm = (s16)(in & 0xFFFF);
        u32 target = next;
        int branch = 0;

        if (!ok) {
            break;
        }
        if (sTraceBlob)
            fprintf(stderr, "[blob] %08x: %08x  a0=%08x v0=%08x v1=%08x at=%08x t6=%08x\n", pc, in, r[4], r[2], r[3],
                    r[1], r[14]);
        switch (op) {
            case 0x00:
                switch (in & 0x3F) {
                    case 0x00:
                        r[rd] = r[rt] << sa;
                        break;
                    case 0x02:
                        r[rd] = r[rt] >> sa;
                        break;
                    case 0x03:
                        r[rd] = (u32)((s32)r[rt] >> sa);
                        break;
                    case 0x04:
                        r[rd] = r[rt] << (r[rs] & 31);
                        break;
                    case 0x06:
                        r[rd] = r[rt] >> (r[rs] & 31);
                        break;
                    case 0x08:
                        target = r[rs];
                        branch = 1;
                        break; // jr
                    case 0x21:
                    case 0x20:
                        r[rd] = r[rs] + r[rt];
                        break;
                    case 0x23:
                    case 0x22:
                        r[rd] = r[rs] - r[rt];
                        break;
                    case 0x24:
                        r[rd] = r[rs] & r[rt];
                        break;
                    case 0x25:
                        r[rd] = r[rs] | r[rt];
                        break;
                    case 0x26:
                        r[rd] = r[rs] ^ r[rt];
                        break;
                    case 0x27:
                        r[rd] = ~(r[rs] | r[rt]);
                        break;
                    case 0x2A:
                        r[rd] = (s32)r[rs] < (s32)r[rt];
                        break;
                    case 0x2B:
                        r[rd] = r[rs] < r[rt];
                        break;
                    default:
                        ok = 0;
                        break;
                }
                break;
            case 0x01: // bltz / bgez
                if ((rt == 0 && (s32)r[rs] < 0) || (rt == 1 && (s32)r[rs] >= 0))
                    target = next + (imm << 2);
                if (rt > 1)
                    ok = 0;
                branch = 1;
                break;
            case 0x02:
                target = (next & 0xF0000000) | ((in & 0x03FFFFFF) << 2);
                branch = 1;
                break; // j
            case 0x04:
                if (r[rs] == r[rt])
                    target = next + (imm << 2);
                branch = 1;
                break;
            case 0x05:
                if (r[rs] != r[rt])
                    target = next + (imm << 2);
                branch = 1;
                break;
            case 0x06:
                if ((s32)r[rs] <= 0)
                    target = next + (imm << 2);
                branch = 1;
                break;
            case 0x07:
                if ((s32)r[rs] > 0)
                    target = next + (imm << 2);
                branch = 1;
                break;
            case 0x08:
            case 0x09:
                r[rt] = r[rs] + imm;
                break;
            case 0x0A:
                r[rt] = (s32)r[rs] < imm;
                break;
            case 0x0B:
                r[rt] = r[rs] < (u32)imm;
                break;
            case 0x0C:
                r[rt] = r[rs] & (in & 0xFFFF);
                break;
            case 0x0D:
                r[rt] = r[rs] | (in & 0xFFFF);
                break;
            case 0x0E:
                r[rt] = r[rs] ^ (in & 0xFFFF);
                break;
            case 0x0F:
                r[rt] = (in & 0xFFFF) << 16;
                break;
            case 0x23:
                r[rt] = Port_BlobLoad32(f, link, r[rs] + imm, &ok);
                break; // lw
            case 0x20:
            case 0x24:
            case 0x21:
            case 0x25: { // lb lbu lh lhu
                u32 a = r[rs] + imm;
                u32 w = Port_BlobLoad32(f, link, a & ~3u, &ok);
                u32 v =
                    (op == 0x20 || op == 0x24) ? (w >> (24 - 8 * (a & 3))) & 0xFF : (w >> (16 - 8 * (a & 2))) & 0xFFFF;
                if (op == 0x20)
                    v = (u32)(s8)v;
                if (op == 0x21)
                    v = (u32)(s16)v;
                r[rt] = v;
                break;
            }
            case 0x2B:
            case 0x29:
            case 0x28: // stores: only to the stack
                if (rs != 29)
                    ok = 0;
                break;
            default:
                ok = 0;
                break;
        }
        r[0] = 0;
        if (!ok) {
            break;
        }
        if (branch) { // execute the delay slot, then jump
            u32 ds = Port_BlobLoad32(f, link, next, &ok);
            u32 dop = ds >> 26, drs = (ds >> 21) & 31, drt = (ds >> 16) & 31, drd = (ds >> 11) & 31;
            s32 dimm = (s16)(ds & 0xFFFF);
            if (sTraceBlob)
                fprintf(stderr, "[blob] %08x: %08x  (delay slot)\n", next, ds);
            switch (dop) {
                case 0x00:
                    if ((ds & 0x3F) == 0x25)
                        r[drd] = r[drs] | r[drt];
                    else if ((ds & 0x3F) == 0x21)
                        r[drd] = r[drs] + r[drt];
                    else if (ds != 0)
                        ok = 0;
                    break;
                case 0x09:
                    r[drt] = r[drs] + dimm;
                    break;
                case 0x0D:
                    r[drt] = r[drs] | (ds & 0xFFFF);
                    break;
                case 0x0F:
                    r[drt] = (ds & 0xFFFF) << 16;
                    break;
                case 0x2B:
                    if (drs != 29)
                        ok = 0;
                    break;
                case 0x23:
                    r[drt] = Port_BlobLoad32(f, link, r[drs] + dimm, &ok);
                    break;
                default:
                    ok = 0;
                    break;
            }
            r[0] = 0;
            if (!ok) {
                break;
            }
            if (target == 0xDEAD0000) {
                u32 v = r[2];
                if (v >= link && v < link + size && Port_VAddrOfLink(f, v) != 0) {
                    return Port_VAddrOfLink(f, v);
                }
                return v;
            }
            // jump tables inside the blob hold its pseudo addresses (Port_RelocateDataBlob rewrote them): map back
            if ((target < link || target >= link + size) &&
                (target & 0xFFF00000) == (Port_VAddrOfLink(f, link) & 0xFFF00000)) {
                target = link | (target & 0xFFFFF);
            }
            pc = target;
            next = pc + 4;
            continue;
        }
        pc = next;
        next = pc + 4;
    }
    fprintf(stderr, "[blob-entry] cannot run fragment code at 0x%08x (insn 0x%08x, arg %d)\n", pc,
            Port_BlobLoad32(f, link, pc, &ok), a0);
    return 0;
}

