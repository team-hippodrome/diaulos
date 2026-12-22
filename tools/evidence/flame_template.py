#!/usr/bin/env python3 -I
"""Proves that the model "flame" animation of src/6E850.c only ever runs as type 11 with vertex classes 0 and 6.

Usage: ROM=/path/to/baserom.z64 tools/evidence/flame_template.py     (needs the lifted sources in src/port/generated)

func_8007087C is the only caller of func_8006E1C8 (which copies the mesh template D_8009F3B0 into the entry, Port_FlameCopyTemplate)
and of func_8006FBC4 (its switch on the segment type, case 3 / 10 / 14 ...); the template argument is the constant D_8009F3B0.
The type of the copy is the first u16 of the template; the per-vertex class of func_8006EA18 / func_8006EB54 comes from
Model_GetVertexClass: the class table's s16 indexes seven resident tables D_8009E5CC, D_8009E3C8, D_8009E7D0, D_8009E9D4,
D_8009EBD8, D_8009EDDC, D_8009EFE0 (the first one with a positive entry gives the class 0..6). The script decodes the template
at ROM 0x9FFB0 (the lifted D_8009F3B0), takes the class table from its word 4 and computes every vertex's class.
Result: type 11, ten vertices with the classes 6 (x8) and 0 (x2), so the cases type 3, 10, 14 of func_8006FBC4 and the vertex
classes 1, 2, 3, 4 of func_8006EB54 / func_8006EA18 never run.
"""
import os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import proof_lib as P

ok = P.Check()
src = P.Src(with_host=False)
P.rom_words()
rom = P._rom_cache["rom"]
txt = open(os.path.join(P.ROOT, "src/port/generated/lift_data.c")).read()
rows = {n: (int(a, 16), int(sz, 16), int(ro, 16)) for a, sz, ro, n in re.findall(
    r"\{ (0x[0-9A-F]+), (0x[0-9A-F]+), \d+, \w+, -?\d+, -?\d+, (0x[0-9A-F]+), (\w+) \}", txt)}
DELTA = 0x7FFFF400
names = ["D_8009E5CC", "D_8009E3C8", "D_8009E7D0", "D_8009E9D4", "D_8009EBD8", "D_8009EDDC", "D_8009EFE0"]
ok(all(rows[n][0] - rows[n][2] == DELTA for n in names + ["D_8009F3B0"]), "the lifted data of the template and its seven tables lies at ROM = vaddr - 0x%X" % DELTA)

print("who runs it")
uses = {n: [(u[3], u[1]) for u in src.uses(n)] for n in ("func_8006E1C8", "func_8006FBC4", "Port_FlameCopyTemplate")}
ok([u[0] for u in uses["func_8006E1C8"]] == ["func_8007087C"], "func_8006E1C8 is called only in func_8007087C: %s" % uses["func_8006E1C8"])
ok([u[0] for u in uses["func_8006FBC4"]] == ["func_8007087C"], "func_8006FBC4 is called only in func_8007087C: %s" % uses["func_8006FBC4"])
ok([u[0] for u in uses["Port_FlameCopyTemplate"]] == ["func_8006E1C8"], "Port_FlameCopyTemplate is called only in func_8006E1C8")
calls = [u for u in src.uses("func_8006E1C8") if u[3] == "func_8007087C"]
ok(len(calls) == 1 and "D_8009F3B0" in calls[0][2], "the template argument is D_8009F3B0: %s" % calls[0][2])
for n in names + ["D_8009F3B0"]:
    outside = [r for r in src.refs(n) if r[0] != "game/src/6E850.c" and "extern" not in r[2]]
    writes = [r for r in src.refs(n) if re.search(r"\b%s\s*(\[[^\]]*\])?\s*(=|\+=|-=|\|=|\+\+)(?!=)" % n, r[2])]
    ok(not outside and not writes, "%s is not written and not named outside 6E850.c" % n)
seg_writes = [r for r in open(os.path.join(P.ROOT, "game/src/6E850.c")).read().split("\n") if re.search(r"\*\(u16 \*\)\(seg \+ 0\) =", r)]
ok(len(seg_writes) == 1, "the segment type word is stored once (in Port_FlameCopyTemplate)")

print("the template")
t = rows["D_8009F3B0"][2]
w = struct.unpack(">8I", rom[t:t + 32])
typ, nodes, verts, tris = w[0] >> 16, w[0] & 0xFFFF, w[1] >> 16, w[1] & 0xFFFF
ok(typ == 11, "segment type %d (nodes %d, vertices %d, triangles %d)" % (typ, nodes, verts, tris))
s16 = lambda a: struct.unpack(">h", rom[a - DELTA:a - DELTA + 2])[0]
classes = []
for i in range(verts):
    idx = s16(w[4] + 2 * i)
    c = next((k for k, n in enumerate(names) if s16(rows[n][0] + 2 * idx) > 0), None)
    classes.append(c if c is not None else idx)
ok(sorted(set(classes)) == [0, 6], "vertex classes of the %d vertices: %s" % (verts, classes))
ok.finish()
