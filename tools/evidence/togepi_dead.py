#!/usr/bin/env python3 -I
"""Proves func_86703E9C (Tumbling Togepi, fragment55_code.c) never runs: no course places obstacle type 9.

Usage: ROM=/path/to/baserom.z64 python3 -I togepi_dead.py

func_86703E9C is called only while the player state (+0x2C) is 5. Only the contact switch of func_867037B8 stores 5,
for an obstacle of type 9. An obstacle's type is byte 2 of a 6-byte row of the course piece tables (or the constant 10).
The piece is D_8670B464[k], k = D[q] * 4 + (unk18 - q * 4) with unk18 < 20 and D[q] in 0..19, so k is 0..79.
None of those pieces (nor the rest of the pointer table up to D_8670B5E8) holds a type 9 row.
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
rom = P._rom_cache["rom"]
C = "game/src/fragments/togepi_game/fragment55_code.c"
text = "\n".join(src.files[C])

# 1. the only caller, under state 5
ok([r[3] for r in src.uses("func_86703E9C")] == ["func_867043AC"], "only func_867043AC names func_86703E9C")
ok(P.rom_hits("func_86703E9C") == 0, "no ROM word holds its address")
ok(re.search(r"if \(PI\(st, 0x2C\) == 5\) \{[^{}]*if \(FRAME\(arg1\) == 0xB\) \{\s*if \(PI\(st, 0x8\) == 0\) \{\s*func_86703E9C", text),
   "the call is inside if (PI(st, 0x2C) == 5)")

# 2. state 5 has one store: case 9 of the obstacle switch
stores = re.findall(r"(?:D_86728408\w*\[[^\]]*\]\.unk2C|\bst->unk2C|\be->unk2C|PI\(st, 0x2C\)|\(u8 \*\)&D_86728408\[i\] \+ 0x2C\))\s*=(?!=)\s*([^;]+);", text)
ok(set(stores) <= {"0", "one", "2", "3", "4", "5", "6", "7", "8", "9", "10", "0xB", "0xC"} and stores.count("5") == 1,
   "constants stored to the state: %s, 5 once" % sorted(set(stores)))
ok(re.search(r"case 9:\s*D_86728408\[arg0\]\.unk2C = 5;", text), "that one store is case 9")
ok(re.search(r"switch \(D_8670C980\[arg0\]\[i\]\.unk04\[0\]\) \{\s*case 0:\s*do \{", text), "the switch is on the obstacle's type, unk04[0]")

# 3. where types come from
w = re.findall(r"(?:D_8670C98[04]\[[^\n=]*?\[0\]|slot->unk04\[0\])\s*=(?!=)\s*([^;]+);", text)
ok(sorted(w) == sorted(["-1"] * 4 + ["MB55(D_8670C900, 2)", "10"]), "stores to a type: %s" % w)
ok(re.findall(r"\bD_8670C900\s*(\+?=)(?!=)\s*([^;]+);", text) == [("=", "*p"), ("+=", "6")], "D_8670C900 walks the piece *p, 6 bytes a row")
ok(re.search(r"#define p \(&D_8670B464\[k\]\)", text), "p = &D_8670B464[k]")
ok({r[0] for r in src.uses("D_8670C900")} == {C} and {r[0] for r in src.uses("D_8670B464") if not r[0].endswith(".h")} == {C},
   "no other file touches the piece pointer or the table")
ok(re.findall(r"\bk = ([^;]+);", text)[-2:] == ["(&D_8670B398)[q] * 4 + st->unk18 - q * 4", "D_8670B3AC[q] * 4 + st->unk18 - q * 4"], "k is a section number * 4 + the piece in the section")
ok("if (st->unk18 < 20)" in text, "unk18 < 20")
r3ac = [int(n) + int(o or 0) - 1 for n, o in re.findall(r"D_8670B3AC\[i\] = guRandom\(\) % (\d+)(?: \+ (\d+))?;", text)]
ok(r3ac and max(r3ac) <= 19 and len([x for x in src.uses("D_8670B3AC") if re.search(r"D_8670B3AC\[[^\]]*\]\s*=(?!=)", x[2])]) == 5, "D_8670B3AC[q] is 0..19")
ok(len(re.findall(r"&D_8670B398 \+ \w+\) > 19", text)) == 5 and len(re.findall(r"&D_8670B398 \+ \w+\) < 0\)", text)) == 5,
   "the debug section numbers D_8670B398[q] are clamped to 0..19")

# 4. the data (fragment 55 sits at ROM 0x2A24E0, linked at 0x86700000)
base = 0x2A24E0
ok(rom[base + 8:base + 16] == b"FRAGMENT", "fragment 55 header")
ptrs = struct.unpack(">97I", rom[base + 0xB464:base + 0xB5E8])
types, nines, bad = set(), [], []
for k, a in enumerate(ptrs):
    if not 0x86700000 <= a < 0x86720000:
        if k < 80:
            bad.append(k)
        continue
    o = base + a - 0x86700000
    for n in range(200):
        t = rom[o + 6 * n + 2]
        if t == 12:
            break
        types.add(t)
        if t == 9:
            nines.append((k, n))
    else:
        bad.append(k)
ok(not bad, "pieces 0..79 are pointers to rows ending in type 12 (bad: %s)" % bad)
ok(not nines, "no piece has a type 9 row; types present: %s" % sorted(types))
ok.finish()
