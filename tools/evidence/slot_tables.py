#!/usr/bin/env python3 -I
"""Proves that functions whose only reference is a word in a ROM table (or a model callback stub named by a ROM word) never run.

Usage: ROM=/path/to/baserom.z64 tools/evidence/slot_tables.py     (needs the lifted sources in src/port/generated)

reachability.py lists such functions as "unsure": nothing calls them, but a ROM word holds their address (or the address
of a `j` trampoline of the model callback library, 0x81000000..). Each case below is decoded here.

1. Menu widget easing table (fragment 11, D_8160BD00..): eight easing curves in ROM order func_81600020, func_816000D4,
   func_8160006C, func_8160024C, func_8160029C, func_816002E8, func_8160014C, func_816001D0, func_81600340. Every user (team
   entry, fragment 14) calls a slot through a named pointer D_8160BD00, D_8160BD04, D_8160BD08, D_8160BD18 or D_8160BD1C; the
   slots D_8160BD0C, D_8160BD10, D_8160BD14 and D_8160BD20 (func_8160024C, func_8160029C, func_816002E8, func_81600340) have
   no name in any source (the lifted tables hold them as the tails of D_8160BD08 (4 slots) and D_8160BD1C (5 slots), which
   the sources only read at index 0) and no `lui` pair in the ROM's own code: the sources are the whole code.
2. Model callback library stubs (fragment 26, `j` trampolines at 0x81000000+8n): the stubs of func_81003510 (0x81000158),
   func_81003524 (0x81000160), DisplayList_InitIndexedTextureSegment (0x81000020) and func_81005FB0 (0x810000E0, F0,
   100, 108) are named by no word of any decompressed model or code blob (the few decompressed words that equal a stub lie in
   texture data, which starts with no `j`) and by ten words of the raw ROM, each inside a Yay0 stream or in the raw
   audio sample banks (compressed or PCM bytes: a coincidence each, 128 stubs over 64 MB), none in an uncompressed
   fragment or main-segment part.
3. Words that equal a function address by coincidence in data that is not a pointer table: func_86004544 at
   D_88308F10+0xD00 (D_88308F10 is a table of s16, the Pokedex's) and func_8600B51C at D_826163E8+0x524 (D_826163E8 is
   RecordTrail[8], runtime state that fragment 20 clears with _bzero before use), both typed in lift_data.c as non-pointers.
4. func_87C02D80 (camera callback) is named at D_87C03D00+0x24, the geo layout that func_87C03370 passes to
   process_geo_layout; D_87C03D00 is read nowhere else and func_87C03370 has no caller, address or table reference.
"""
import bisect, collections, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import reachability as R

bad = []


def check(ok, text):
    print(("  ok    " if ok else "  CHECK ") + text)
    if not ok:
        bad.append(text)


def sources(sub="game/src", exts=(".c", ".h")):
    out = {}
    for dp, dn, fn in os.walk(os.path.join(ROOT, sub)):
        for f in fn:
            if f.endswith(exts):
                out[os.path.join(dp, f)] = open(os.path.join(dp, f), encoding="utf-8", errors="replace").read()
    return out


rom_path = os.environ.get("ROM") or os.environ.get("PORT_ROM")
if not rom_path:
    sys.exit("set ROM (or PORT_ROM) to the US baserom.z64")
rom = open(rom_path, "rb").read()
imgs, parts, lfuncs, syms = R.load_lift(os.path.join(ROOT, "src/port/generated"))
addr = {n: a for a, n in lfuncs}
lift = open(os.path.join(ROOT, "src/port/generated/lift_data.c")).read()
ltype = {m.group(1): m.group(2) for m in re.finditer(r"^\s+(LT_\w+), // (.*)$", lift, re.M)}
symtype = {m.group(3): ltype.get(m.group(2)) for m in re.finditer(r"\{ 0x([0-9A-F]{8}), 0x[0-9A-F]+, \d+, (LT_\w+), -?\d+, -?\d+, 0x[0-9A-F]+, \w+ \}, // (\w+)", lift)}
src = sources()


def vram_of(rom_off):
    for vram, size, prom, image in parts:
        base = imgs[image][2] + prom
        if base <= rom_off < base + size:
            return vram + rom_off - base
    return None


# 1 ------------------------------------------------------------------------------------------------------------------
print("1. menu widget easing table")
base = 0xE38A0  # vram 0x8160BD00
slots = struct.unpack(">9I", rom[base:base + 36])
names = [next((n for a, n in lfuncs if a == w), None) for w in slots]
check(names == ["fragment11_main", "func_816000D4", "func_8160006C", "func_8160024C", "func_8160029C", "func_816002E8", "func_8160014C", "func_816001D0", "func_81600340"],
      "ROM table at 0x8160BD00: %s" % names)
check(vram_of(base) == 0x8160BD00, "its ROM offset 0xE38A0 is vram 0x8160BD00")
allsrc = "\n".join(src.values()) + "\n".join(v for k, v in sources("src/port", (".c", ".cpp", ".h", ".mm", ".hpp")).items() if "generated" not in k)
used = sorted(set(int(x, 16) for x in re.findall(r"\bD_8160BD([0-9A-F]{2})\b", allsrc)))
check(all(s in used for s in (0x00, 0x04, 0x08, 0x18, 0x1C)) and not set(used) & {0x0C, 0x10, 0x14, 0x20, 0x24, 0x28, 0x2C},
      "named slots used by the sources: %s; none of D_8160BD0C, 10, 14, 20" % [hex(0xBD00 + u - 0) for u in used if u < 0x30])
idx = re.findall(r"\bD_8160BD(?:00|04|08|18|1C)\s*(\[|\+|-)", allsrc)
check(not idx, "no source indexes or offsets D_8160BD00/04/08/18/1C (%d such uses)" % len(idx))
check(not re.search(r"&\s*D_8160BD(00|04|08|18|1C)\b", allsrc), "no source takes the address of a slot")
gen = "".join(open(os.path.join(ROOT, "src/port/generated", f), errors="replace").read() for f in os.listdir(os.path.join(ROOT, "src/port/generated")) if f.endswith(".c") and f != "lift_data.c")
check(not re.search(r"D_8160BD(0C|10|14|20)", gen) and not re.search(r"D_8160BD(0C|10|14|20)\b", re.sub(r"lift_data", "", "")),
      "no generated source names D_8160BD0C/10/14/20")
for fn in ("func_8160024C", "func_8160029C", "func_816002E8", "func_81600340"):
    refs = [os.path.basename(k) for k, v in src.items() if re.search(r"\b%s\b" % fn, v) and not k.endswith(("fragment11.h", "fragment11_D7BC0.c"))]
    check(not refs, "%s is named only in its own fragment's definition and header (%s)" % (fn, refs))
    own = len(re.findall(r"\b%s\b" % fn, src[os.path.join(ROOT, "game/src/fragments/menu_widget_library/fragment11_D7BC0.c")]))
    check(own == 1, "%s occurs once in fragment11_D7BC0.c (its definition)" % fn)

# 2 ------------------------------------------------------------------------------------------------------------------
print("2. model callback stubs")
STUBS = {"func_81003510": [0x81000158], "func_81003524": [0x81000160], "DisplayList_InitIndexedTextureSegment": [0x81000020],
         "func_81005FB0": [0x810000E0, 0x810000F0, 0x81000100, 0x81000108]}
raw = R.words_of(rom)
stubbase = 0x15E8B0  # ROM of vram 0x81000000
check(vram_of(stubbase) == 0x81000000, "fragment 26's ROM start 0x15E8B0 is vram 0x81000000")
for fn, stubs in STUBS.items():
    for s in stubs:
        w = struct.unpack(">I", rom[stubbase + (s - 0x81000000):stubbase + (s - 0x81000000) + 4])[0]
        check((w & 0xFC000000) == 0x08000000 and (0x80000000 | ((w & 0x03FFFFFF) << 2)) in (addr[fn], addr[fn] | 0x81000000 & 0, addr[fn]),
              "stub 0x%08X is `j 0x%08X` = %s" % (s, 0x80000000 | ((w & 0x03FFFFFF) << 2), fn))
# the Yay0 streams of the ROM and the extent of each
yay = []
for m in re.finditer(b"Yay0", rom):
    p = m.start()
    size = struct.unpack(">I", rom[p + 4:p + 8])[0]
    if not 0 < size <= 0x4000000:
        continue
    link, chunk = struct.unpack(">II", rom[p + 8:p + 16])
    # decode to find the end of the chunk area
    src_ = rom[p:p + 16 + size * 2]
    lk, ch, mo, mask, bits, o = link, chunk, 16, 0, 0, 0
    try:
        while o < size:
            if bits == 0:
                mask, mo, bits = struct.unpack(">I", src_[mo:mo + 4])[0], mo + 4, 32
            if mask & 0x80000000:
                ch += 1
                o += 1
            else:
                l = (src_[lk] << 8) | src_[lk + 1]
                lk += 2
                n = l >> 12
                if n == 0:
                    n = src_[ch] + 0x12
                    ch += 1
                else:
                    n += 2
                o += n
            mask = (mask << 1) & 0xFFFFFFFF
            bits -= 1
    except IndexError:
        continue
    yay.append((p, p + ch))
yay.sort()
starts = [a for a, b in yay]


def in_yay(off):
    k = bisect.bisect_right(starts, off) - 1
    return k >= 0 and yay[k][0] <= off < yay[k][1]


want = {s for v in STUBS.values() for s in v}
raw_hits = sorted((i * 4, int(x)) for i, x in enumerate(raw) if x in want)
print("     raw ROM words naming those stubs: %s" % [(hex(o), hex(x), in_yay(o)) for o, x in raw_hits])
check(all(vram_of(o) is None for o, _ in raw_hits), "none lies in an uncompressed fragment or main-segment part")
SAMPLES = (0x50F7E0, 0x14D6660)  # sample banks .. sequences (audio_tables.py: BANK_BASE, SEQ_BASE): raw ADPCM samples
check(all(in_yay(o) or SAMPLES[0] <= o < SAMPLES[1] for o, _ in raw_hits) and not any(SAMPLES[0] <= a < SAMPLES[1] for a, b in yay),
      "every one lies inside a Yay0 stream (%d decoded) or in the sample bank area 0x%X..0x%X, which holds no Yay0 stream" % (len(yay), SAMPLES[0], SAMPLES[1]))
blobs = R.blobs_of(rom)
bh = [(off, hex(i * 4), hex(x), len(d), d[:4].hex()) for off, d in blobs for i, x in enumerate(R.words_of(d)) if x in want]
check(all((d0 >> 2) != 2 for _, _, _, _, d0h in bh for d0 in [d0h and d[0] if False else int(d0h[:2], 16)]),
      "the decompressed blobs (%d, nested too) that hold such a word are data, not code or models (no `j` first word): %s" % (len(blobs), bh))
fa = {addr[f] for f in STUBS}
check(sum(1 for x in raw if x in fa) == 0 and sum(1 for off, d in R.blobs_of(rom) for x in R.words_of(d) if x in fa) == 0,
      "nothing names the four functions directly either")
for fn in STUBS:
    refs = [os.path.basename(k) for k, v in src.items() if re.search(r"\b%s\b" % fn, v) and "model_callback_library" not in k]
    check(not refs, "%s is named by no source outside the library (%s)" % (fn, refs))

# 3 ------------------------------------------------------------------------------------------------------------------
print("3. coincidental words")
for fn, off, sym in (("func_86004544", 0x1BAF20, "D_88308F10"), ("func_8600B51C", 0x13E9DC, "D_826163E8")):
    w = struct.unpack(">I", rom[off:off + 4])[0]
    v = vram_of(off)
    owner = next((n for a, e, n in syms if a <= v < a + e), None) if v else None
    check(w == addr[fn] and owner == sym, "ROM word 0x%X (%s) lies in %s, type %s" % (off, fn, owner, symtype.get(owner)))
    check(symtype.get(owner) in ("s2s", "r:RecordTrail@fragment20.h"), "%s is not a pointer table" % sym)
bz = [os.path.basename(k) for k, v in src.items() if "_bzero(D_826163E8" in v]
check(bz == ["fragment20_12BB60.c"], "fragment 20 clears D_826163E8 before use (%s)" % bz)

# 4 ------------------------------------------------------------------------------------------------------------------
print("4. func_87C02D80")
off = 0x259D24
w = struct.unpack(">I", rom[off:off + 4])[0]
check(w == addr["func_87C02D80"] and vram_of(off) == 0x87C03D24, "ROM word 0x259D24 (D_87C03D00+0x24) names func_87C02D80")
users = [(os.path.basename(k), len(re.findall(r"\bD_87C03D00\b", v))) for k, v in src.items() if "D_87C03D00" in v]
check(users == [("fragment48_258D80.c", 2)], "D_87C03D00 is named only in fragment48_258D80.c (extern + process_geo_layout): %s" % users)
m = re.search(r"(\w+)\([^)]*\)\s*\{[^{}]*?extern u8 D_87C03D00\[\];", src[os.path.join(ROOT, "game/src/fragments/minigame_actor_framework/fragment48_258D80.c")], re.S)
owner_fn = m.group(1) if m else None
check(owner_fn is not None, "the function holding it: %s" % owner_fn)
for fn in {owner_fn, "func_87C02D80"} - {None}:
    refs = [(os.path.basename(k), len(re.findall(r"\b%s\b" % fn, v))) for k, v in src.items() if re.search(r"\b%s\b" % fn, v)]
    own_def = [r for r in refs if r[0] in ("fragment48_258D80.c", "fragment48.h")]
    check(sum(n for f, n in refs) == sum(n for f, n in own_def) and sum(n for f, n in refs if f == "fragment48_258D80.c") == 1,
          "%s: named only by its definition and a header declaration (%s)" % (fn, refs))
    check(sum(1 for x in raw if x == addr.get(fn, -1)) == (1 if fn == "func_87C02D80" else 0), "%s: ROM words naming it: %d" % (fn, sum(1 for x in raw if x == addr.get(fn, -1))))

print("FAILED" if bad else "all assumptions hold")
sys.exit(1 if bad else 0)
