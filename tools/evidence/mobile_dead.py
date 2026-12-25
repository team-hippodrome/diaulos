#!/usr/bin/env python3 -I
"""Proves that two functions never run.

Usage: ROM=/path/to/baserom.z64 mobile_dead.py   (from tools/evidence/, or with the checkout as the working directory)

1. func_83007BE4 (mobile_stadium), a selection callback. Its only ROM word is the callback of the selection script
   0x8300E900. The only pointer to that script is the one of the widget resource 0x8300E918, and nothing points to that
   resource (or to a definition 0x8300E914 around it): no ROM word, no C constant or symbol, no address built by the
   fragment's own N64 code. It was left out of the variant lists. The port builds widgets only from these pointers
   (fragment7_data.c).
2. fragment43_main (academy_shared_library): fragment 43 is a library. It is only loaded with Fragment_Load, whose result
   (the entry) is thrown away; it is never given to Fragment_LoadAndCall, and nothing names the function or its address.
"""
import os, re, struct, sys
for d in (os.path.dirname(os.path.abspath(__file__)), os.path.join(os.getcwd(), "tools", "evidence")):
    if os.path.exists(os.path.join(d, "proof_lib.py")):
        sys.path.insert(0, d)
        break
import proof_lib as P

ok = P.Check()
src = P.Src()
bufs = P.rom_words()
rom = P._rom_cache["rom"]


def words(b):
    n = len(b) // 4
    return struct.unpack(">%dI" % n, b[:n * 4])


ALL = [words(b) for b in bufs]  # the ROM and every Yay0 blob


def pointers(lo, hi):
    """[(buffer, offset, value)] of every 4-aligned word with lo <= value < hi"""
    return [(k, i * 4, v) for k, w in enumerate(ALL) for i, v in enumerate(w) if lo <= v < hi]


# fragment 7: ROM 0xBA230-0xCC6B0, linked at 0x83000000
F7, F7_END, BASE = 0xBA230, 0xCC6B0, 0x83000000
rva = lambda a: F7 + a - BASE


def word(a):
    return struct.unpack_from(">I", rom, rva(a))[0]


def built(lo, hi):
    """addresses in [lo, hi) that the fragment's N64 code builds with lui + addiu/ori/load/store (register reuse is not
    followed past a new lui, so this errs to finding more)"""
    found, hiw = set(), {}
    for i, w in enumerate(words(rom[F7:F7_END])):
        op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
        if op == 0x0F:
            hiw[rt] = imm << 16
            continue
        if rs in hiw and (op in (0x08, 0x09, 0x0D) or 0x20 <= op <= 0x3F):
            a = hiw[rs] | imm if op == 0x0D else (hiw[rs] + imm - (0x10000 if imm & 0x8000 else 0)) & 0xFFFFFFFF
            if lo <= a < hi:
                found.add(a)
    return found


def c_constants(lo, hi):
    out = []
    for rel, lines in src.files.items():
        for i, l in enumerate(lines):
            for m in re.finditer(r"(?:0x|\b(?:D|func)_)(83[0-9A-Fa-f]{6})", l):
                if lo <= int(m.group(1), 16) < hi:
                    out.append((rel, i + 1, l.strip()))
    return out


print("1. func_83007BE4")
u = src.uses("func_83007BE4")
ok(not u, "no C code names it: %s" % u)
ok(P.func_addr("func_83007BE4") == 0x83007BE4 and P.rom_hits("func_83007BE4") == 1, "one ROM word holds its address")
ok(word(0x8300E914) == 0x83007BE4, "it is at 0x8300E914")
# the block: selection script 0x8300E900 (nodes, count/initial, ..., callback at +0x14), resource 0x8300E918 (0x2C bytes,
# selection at +0x20); the next resource starts at 0x8300E944
ok(word(0x8300E900) == 0x8300E8D0 and word(0x8300E900 + 0x14) == 0x83007BE4, "0x8300E900 is a selection script with that callback")
ok([word(0x8300E918 + i * 4) for i in range(4)] == [0x81805428, 0x81805524, 0x81805644, 0x81805474]
   and word(0x8300E918 + 0x20) == 0x8300E900, "0x8300E918 is a resource that uses the script")
p = [x for x in pointers(0x8300E900, 0x8300E944) if x[2] % 4 == 0]  # (a structure pointer is 4-aligned)
ok(p == [(0, rva(0x8300E938), 0x8300E900)], "the only pointer into 0x8300E900-0x8300E944 is that resource's own (ROM and blobs): %s"
   % [(k, hex(o), hex(v)) for k, o, v in p])
ok(not built(0x8300E900, 0x8300E944), "the fragment's code builds no address in the range")
ok(not c_constants(0x8300E900, 0x8300E944), "no C constant or symbol in the range: %s" % c_constants(0x8300E900, 0x8300E944))
# controls: the same searches find what IS used
ok(pointers(0x8300E944, 0x8300E970) == [(0, rva(0x8300E974), 0x8300E944)], "control: the next resource is in a variant list")
ok(word(0x8300F3FC + 0x14) == P.func_addr("func_830094C8") and word(0x8300F414 + 0x20) == 0x8300F3FC
   and pointers(0x8300F414, 0x8300F440), "control: func_830094C8's resource 0x8300F414 is pointed to from outside")
ok(c_constants(0x8300F6C8, 0x8300F6CC) and built(0x8300F6C8, 0x8300F6CC), "control: the definition list 0x8300F6C8 is found in C and in the code")
calls = [(rel, a[0]) for rel, lines in src.files.items() for fn in ("F7Data_Definition", "F7Data_DefinitionList", "F7Data_Selection", "F7_VariantResource")
         for _, a in P.call_args(lines, fn) if a and not re.match(r"(u32|const)\b", a[0])]
outside = [(r, a) for r, a in calls if not r.endswith("fragment7_data.c")]
ok(outside and all(re.search(r"0x8300F6C8|0x8300F738|0x8300D4B4", a) for _, a in outside), "outside fragment7_data.c, widgets are built only from the three definition addresses of the C code (all outside the range): %s" % [a for _, a in outside])
ok({a for r, a in calls if r.endswith("fragment7_data.c")} <= {"F7_U32(entry, 4)", "F7_U32(raw + 0x1C, 0)", "F7_U32(raw, 0x20)", "F7_U32(F7_Bytes(addr + i * 4, 4), 0)"},
   "inside it, only from pointers read from the data")

print("2. fragment43_main")
u = src.uses("fragment43_main")
ok(not u, "no C code calls or names it: %s" % u)
ok(P.func_addr("fragment43_main") == 0x8AC00020, "its address is 0x8AC00020 (the image's entry stub at 0x8AC00000 jumps there)")
ok(struct.unpack_from(">I", rom, 0x1E59F0)[0] == 0x0AB00008, "the stub is 'j 0x8AC00020' at ROM 0x1E59F0")
p = pointers(0x8AC00000, 0x8AC00001) + pointers(0x8AC00020, 0x8AC00021)
ok(not p, "no data word holds the entry or the stub (ROM and blobs): %s" % p)
# j / jal in code: the main segment and the fragments are uncompressed, below the first asset (ROM 0x437610)
jumps = [hex(i * 4) for i, w in enumerate(words(rom[:0x437610])) if w in (0x0EB00000, 0x0EB00008, 0x0AB00000, 0x0AB00008)]
ok(jumps == ["0x1e59f0"], "the only jump to either in the ROM's code area is the stub itself: %s" % jumps)
entries = open(os.path.join(P.ROOT, "src/port/generated/port_fragment_entries.c")).read()
ok(re.search(r"\{ 0x1E59F0, 0x8AC00000, \(void\*\)fragment43_main,", entries), "the port's entry table gives it for ROM 0x1E59F0")
users = {r[3] for r in src.uses("Port_FragmentEntry")}
ok(users == {"Fragment_Load"}, "only Fragment_Load reads that table (Port_FragmentEntry): %s" % users)

loads, andcalls, used = [], [], []
for rel, lines in src.files.items():
    if not rel.endswith(".c"):
        continue
    text = "\n".join(lines)
    for name in ("Fragment_Load", "Fragment_LoadAndCall"):
        for m in re.finditer(r"\b%s\s*\(" % name, text):
            before = text[:m.start()].rstrip()
            args = P.call_args(text[m.start():m.start() + 600].split("\n"), name)[0][1]
            last = before.split("\n")[-1].strip()
            if re.search(r"^(extern\b.*|void\s*\*?|s32|u8\s*\*|S1_\w+|SceneFragmentEntry|extern .*\(\*)$", last) or args[0] in ("s32", "s32 arg0", "s32 id"):
                continue  # a declaration or the definition
            if name == "Fragment_Load":
                statement = before == "" or before[-1] in ";{}):"
                loads.append((rel, args[1]))
                if not statement:
                    used.append((rel, args[1]))
            else:
                andcalls.append((rel, args[1]))
ok(used == [("game/src/65820.c", "romStart")], "only Fragment_LoadAndCall uses what Fragment_Load returns: %s" % used)
lit = re.compile(r"^(?:\(\(u8 \*\))?&?fragment(\d+)_ROM_START\)?$")
n43 = sum(1 for _, a in loads if a == "fragment43_ROM_START")
ok(n43 >= 5, "fragment 43 is loaded with Fragment_Load at %d places (results dropped)" % n43)
other = sorted({a for _, a in andcalls if not lit.match(a)})
ok(andcalls and not any(lit.match(a) and lit.match(a).group(1) == "43" for _, a in andcalls), "no Fragment_LoadAndCall of fragment 43 (%d calls)" % len(andcalls))
ok(other == ["(u8*)(uintptr_t)f->romStart"], "the only other ROM argument is the debug menu's table: %s" % other)
debug = "\n".join(src.files["game/src/65820.c"])
ok(not re.search(r"\{\s*0x\w+,\s*0x1E59F0\s*,", debug), "which has no entry that starts at ROM 0x1E59F0")

ok.finish()
