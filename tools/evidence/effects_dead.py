#!/usr/bin/env python3 -I
"""Proves that func_84102D38 and ModelAnim_InterpolateKeyframeTangent never run, and checks most of the case for func_80037360.

Usage: ROM=/path/to/baserom.z64 effects_dead.py

1. func_84102D38 (draw an effect part with flags & 0x3F == 0x3F): of the 119 parts of all effect model lists only model id
   120 has these flags, and no emitter descriptor in the battle engine's data names model 120.
2. ModelAnim_InterpolateKeyframeTangent: it needs a keyframe curve (header flags & 8) with a channel whose tangent bit is
   set. No animation curve of the ROM has one.
3. func_80037360 (bit reader for host-order curve data): every curve the game binds is ROM data in a registered blob, so
   Port_VIsRaw is true and Anim_PackedBitsReadSigned reads the big-endian way instead. (Static argument over all sources
   of curve pointers, checked by enumeration. NOT proven: that fewer than Port_VAlloc's 512 blocks are
   live at once. The most seen in five replays was 33 (PORT_TRACE_VBLOB), so the function is not in unreachable.txt.)
"""
import collections, os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P
import reachability as R

ok = P.Check()
src = P.Src()
P.rom_words()
rom = P._rom_cache["rom"]
D = 0x83D90770  # fragment79: rom = vram - D
BE = "game/src/fragments/battle_engine/"


def be16(b, o):
    return struct.unpack_from(">H", b, o)[0]


def be32(b, o):
    return struct.unpack_from(">I", b, o)[0]


def u32(v):
    return be32(rom, v - D)


def unpack(f):
    if f[:8] == b"PERS-SZP":
        hs = be32(f, 8)
        assert f[hs:hs + 4] == b"Yay0"
        return R.yay0(f[hs:], be32(f, hs + 4))
    if f[:4] == b"Yay0":
        return R.yay0(f, be32(f, 4))
    return bytes(f)


ARCS = struct.unpack(">19I", rom[0x437620:0x437620 + 76])


def archive(base):
    return [(be32(rom, base + 16 + 16 * i), be32(rom, base + 20 + 16 * i)) for i in range(be32(rom, base + 12))]


def users(name):
    return {r[3] for r in src.uses(name)}


def effect_files():
    a = ARCS[5]
    for n, (off, size) in enumerate(archive(a)):
        d = unpack(rom[a + off:a + off + size])
        ent, o = [], 0x20
        if d[8:16] == b"FRAGMENT":
            while d[o] != 0:
                ent.append((d[o], be16(d, o + 2), be32(d, o + 4) - 0x8FF00000))
                o += 8
        yield n, d, ent


print("1. func_84102D38")
ok(users("func_84102D38") == {"func_84102E84"} and users("func_84102E84") == {"Port_DrawEffectPart"}, "one caller chain: Port_DrawEffectPart, func_84102E84")
ok(users("Port_DrawEffectPart") == {"func_841031F4", "func_841032F0"}, "parts are drawn by func_841031F4 and func_841032F0 only")
for f in ("func_84102D38", "func_84102E84"):
    ok(P.rom_hits(f) == 0, "no ROM word holds the address of " + f)
text = "\n".join(src.files[BE + "fragment79_36F8B0.c"])
ok("case 0x3F:\n        D_800D0510 = func_84102D38(" in text, "it is the flags & 0x3F == 0x3F case")
ok("D_8418CA20[*id]" in text and "func_80003240((uintptr_t)D_8418CB88)" in text, "the models are D_8418CA20[look->modelId] and D_8418CB88 (= entry 90)")
w = [r for r in src.refs("D_8418CA20") if re.search(r"D_8418CA20\[[^\]]*\]\s*=(?!=)", r[2])]
ok(w and all(r[3] == "BattleAnim_RegisterAssetTable" or "= NULL" in r[2] for r in w),
   "D_8418CA20 is only filled by BattleAnim_RegisterAssetTable (resource id -> address), otherwise cleared")

files = list(effect_files())
parts, special, lists = 0, [], 0
for n, d, ent in files:
    for t, i, a in ent:
        if t != 2:
            continue
        lists += 1
        cnt, m = be16(d, a + 2), be32(d, a + 4) - 0x8FF00000
        if not 0 <= m <= len(d) - 16 * cnt:
            ok(False, "list %d of file %d is inside its file" % (i, n))
            continue
        for k in range(cnt):
            parts += 1
            if be16(d, m + 16 * k + 6) & 0x3F == 0x3F:
                special.append((n, i, k))
print("    %d effect files, %d model lists, %d parts" % (len(files), lists, parts))
ok(len(files) == 131 and lists == 111 and parts == 119, "all effect resource files were read")
ok(special == [(95, 120, 0)], "only model 120 (file 95) has a part with flags & 0x3F == 0x3F: %s" % special)

# every emitter descriptor: the script commands 4, 8 and 0x0E carry its address; scan every such word pair in the data
desc = {}
for off in range(0x84160000 - D, 0x84190000 - D, 4):
    if be32(rom, off) in (0x04000000, 0x08000000, 0x0E000000):
        p = be32(rom, off + 4)
        if 0x84160000 <= p < 0x84190000:
            look = u32(p + 0x14)
            desc[p] = be16(rom, look - D) if 0x84160000 <= look < 0x84190000 else None
ok(len(desc) >= 850 and 120 not in desc.values(), "none of the %d emitter descriptors (%d distinct model ids) names model 120" % (len(desc), len({v for v in desc.values()})))

# the same from the scripts themselves, so that the scan is known to cover them
SIZE = {0: 4, 1: 4, 2: 4, 3: 4, 4: 8, 5: 8, 6: 8, 7: 8, 8: 8, 9: 4, 10: 4, 11: 4, 12: 16, 13: 8, 14: 8, 15: 8, 16: 4, 17: 4}
walked, scripts, bad = set(), 0, 0
for e in range(399):
    q = u32(0x84182154 + 4 * e)
    if not q:
        continue
    scripts += 1
    for _ in range(200):
        c = rom[q - D]
        if c not in SIZE:
            bad += 1
            break
        if c in (4, 8, 14):
            walked.add(u32(q + 4))
        if c == 0:
            break
        q += SIZE[c]
ok(bad == 0 and walked <= set(desc), "all %d emitter descriptors of the %d effect scripts are among them" % (len(walked), scripts))
ok(not [r for r in src.refs("modelId") if BE in r[0] and re.search(r"look->modelId\s*=(?!=)", r[2])], "no code writes look->modelId")

print("2. ModelAnim_InterpolateKeyframeTangent")
ok(users("ModelAnim_InterpolateKeyframeTangent") == {"ModelAnim_EvaluateTranslationCurve", "ModelAnim_EvaluateRotationCurve", "ModelAnim_EvaluateScaleCurve"},
   "called by the three curve evaluators only")
ok(P.rom_hits("ModelAnim_InterpolateKeyframeTangent") == 0, "no ROM word holds its address")
ev = "\n".join(src.files["game/src/3EA20.c"])
for bit in (4, 2, 1):
    ok(re.search(r"unk_03\s*&\s*%d\b" % bit, ev) is not None, "tangent evaluator gated on channel byte 3 & %d" % bit)


def looks_like_archive(d):
    if len(d) < 0x20 or be32(d, 4) != 0:
        return False
    n = be32(d, 12)
    if not 0 < n < 4000 or 16 + 16 * n > len(d):
        return False
    for k in range(n):
        o, s = be32(d, 16 + 16 * k), be32(d, 20 + 16 * k)
        if s and (o < 16 + 16 * n or o + s > len(d)):
            return False
    return True


def walk(d, name, depth=0):
    for k in range(be32(d, 12)):
        o, s = be32(d, 16 + 16 * k), be32(d, 20 + 16 * k)
        f = d[o:o + s]
        if looks_like_archive(f) and depth < 3:
            yield from walk(f, "%s/%d" % (name, k), depth + 1)
        else:
            yield "%s/%d" % (name, k), f


def header_at(d, h):
    """a curve header at d[h]: (flags, channel count, channel offset); the channel array of 10-byte entries ends exactly at
    the header (4-aligned) and the four links land inside the buffer under one 64 KiB-aligned base"""
    if h + 28 > len(d):
        return None
    flags, count = be16(d, h), be16(d, h + 8)
    if not 1 <= count <= 1024:
        return None
    p = struct.unpack_from(">IIII", d, h + 12)
    for pad in (0, 2):
        ch = h - 10 * count - pad
        if ch < 0 or ch % 4:
            continue
        base = p[0] - ch
        if base < 0 or base & 0xFFFF:
            continue
        if all(0 <= x - base < len(d) for x in p):
            return flags, count, ch
    return None


# the shape is checked against curves whose position is known: animation files (archive 7) and effect curves
anim = []
a = ARCS[7]
for off, size in archive(a):
    for o2, s2 in archive(a + off):
        anim.append(unpack(rom[a + off + o2:a + off + o2 + s2]))
miss = sum(header_at(d, be32(d, 0)) is None for d in anim)
ok(len(anim) == 1734 and miss == 0, "all %d animation files of archive 7 match the header shape" % len(anim))
eff = [(d, ad) for _, d, ent in files for t, _, ad in ent if t == 4]
ok(len(eff) == 157 and all(header_at(d, ad) for d, ad in eff), "all %d effect curves match it" % len(eff))

# every buffer that can hold a curve: each file of each ROM archive (animation and effect files among them), every Yay0
# stream (model blobs), and the raw ROM
bufs = [("rom", rom)] + [("yay0 %X" % o, d) for o, d in R.blobs_of(rom)]
nfiles, relocs, narc = 0, 0, 0
for i, a in enumerate(ARCS):
    size = be32(rom, a + 8)
    d = rom[a:a + size]
    if not looks_like_archive(d):
        continue
    narc += 1
    for name, f in walk(d, str(i)):
        nfiles += 1
        if f[:8] == b"PERS-SZP":
            relocs += be32(f, 0x14)
        if f[:4] not in (b"Yay0", b"PERS"):
            bufs.append(("file " + name, f))
CURVE = re.compile(rb"\x00[\x08-\x0f\x18-\x1f\x28-\x2f\x38-\x3f\x48-\x4f\x58-\x5f\x68-\x6f\x78-\x7f\x88-\x8f\x98-\x9f\xa8-\xaf\xb8-\xbf\xc8-\xcf\xd8-\xdf\xe8-\xef\xf8-\xff]")
curves, tangent = [], []
for name, d in bufs:
    for m in CURVE.finditer(d):
        h = m.start()
        v = header_at(d, h) if h % 4 == 0 else None
        if not v:
            continue
        curves.append(name)
        flags, count, ch = v
        for c in range(count):
            tc, rc, sc, f = d[ch + 10 * c:ch + 10 * c + 4]
            if any(n >= 2 and f & bit for n, bit in ((tc, 4), (rc, 2), (sc, 1))):
                tangent.append((name, h, c))
print("    %d archives, %d files, %d buffers, %d keyframe (flags & 8) curves" % (narc, nfiles, len(bufs), len(curves)))
ok(narc == 17 and relocs == 0, "17 of the 19 table entries are archives; no compressed file needs relocation")
ok(len(curves) == 22 and all(c.startswith("file 7/") for c in curves), "the ROM's 22 keyframe curves are all animation files")
ok(not tangent, "none has a channel with a tangent bit and 2 or more keys: %s" % tangent[:4])

print("3. func_80037360")
ok(users("func_80037360") == {"Anim_PackedBitsReadSigned"} and P.rom_hits("func_80037360") == 0, "only Anim_PackedBitsReadSigned reaches it")
ok(re.search(r"sRaw[\s\S]{0,200}func_80037360", "\n".join(src.files["game/src/3EA20.c"])) is not None, "chosen by sRaw")
ok("#define ANIM_RAW(p) Port_VIsRaw(" in ev, "sRaw = Port_VIsRaw(curve data)")
ok(users("ModelAnim_BindTransformCurve") == {"ModelAnim_SetAnimation", "ModelAnim_SetResourceAnimation", "BattleAnim_BindModelAnim", "BattleAnim_BindModelAnimReversed"},
   "curves are bound from a model blob's bank, a loaded animation file, or an effect resource (D_8418CA20)")
host = [r for r in src.refs("ModelAnim_BindTransformCurve") if r[0].startswith("src/port")]
ok(not host, "no port code binds a curve of its own")
ok(P.rom_hits("ModelAnim_BindTransformCurve") == 0, "no ROM word holds the binder's address")
# the registry's limits: Port_VAlloc refuses a block over 1 MiB (or a 513th one), and Port_VIsRaw is then false for it
users_of = lambda n: {(r[0], r[3]) for r in src.uses(n) if not r[0].endswith((".h",))}
ok({f for _, f in users_of("Port_VAlloc")} == {"func_8004186C", "Port_RelocateDataBlob"}, "blocks are registered by the animation loader and Port_RelocateDataBlob only")
ok({f for _, f in users_of("Port_VForgetRange")} == {"Port_VAlloc", "mem_pool_alloc", "main_pool_alloc", "main_pool_alloc_with_func", "MainPool_ResetState", "FreeCard"},
   "an entry is dropped when a new block overlaps it or its memory is handed out again, so entries do not pile up across scenes")
ok("#define CARD_MODEL_BUFFER 0x60000" in "\n".join(open(os.path.join(P.ROOT, "src/port/enhancements/card_models.c")).read().split("\n")),
   "the model cards' own buffer is 0x60000 bytes, also under 1 MiB")
big, nfrag = 0, 0
def frag(f):
    global big, nfrag
    if f[8:16] == b"FRAGMENT":
        nfrag += 1
        big = max(big, be32(f, 0x1C))
for name, d in bufs:
    if name != "rom":
        frag(d)
for i, a in enumerate(ARCS):
    d = rom[a:a + be32(rom, a + 8)]
    if looks_like_archive(d):
        for name, f in walk(d, str(i)):
            if f[:4] == b"PERS":
                frag(unpack(f))
ok(0 < big <= 0x100000, "largest relocatable image of the ROM (%d seen): 0x%X bytes of RAM" % (nfrag, big))
ld = "\n".join(src.files["game/src/41B60.c"])
caps = [int(x, 16) for x in re.findall(r"capacity = (0x[0-9A-F]+);", ld)]
ok(sorted(caps) == [0x4C00, 0xF000, 0x26000] and ld.count("capacity *= sizeof(void *) / 4;") == 2,
   "a model context's buffer is at most 0x26000 * 2 = 0x%X bytes" % (max(caps) * 2))
ok("msg->size = arg0->animationBufferSizes[arg1];" in ld and "context->modelBufferSize - context->modelSize" in ld,
   "an animation file is registered inside what is left of that buffer, so under 1 MiB")
ok.finish()
