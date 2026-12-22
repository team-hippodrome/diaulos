#!/usr/bin/env python3 -I
"""Proves the `i == 32` branch of func_84104818 (the free of a dynamic effect shape, battle engine fragment 79) never runs, so
its call of the empty stub func_84105CA0 ("Can't Remove Hms Shape") never happens.

Usage: ROM=/path/to/baserom.z64 tools/evidence/battle_engine_dead.py

func_84104818(arg0) loops over the 32 shapes of D_8418D2A0 and reaches the stub only if arg0 is none of their addresses. Its
callers are func_8410488C (arg0 = particle->model, when not NULL) and the particle tick func_841003AC (record->model, when not
NULL). The `model` field of a BattleParticle is stored in three places only: func_84100174 (NULL, the record reset),
func_84104D28 and func_84104F54, which store the result of func_841047AC when it is not NULL, and that result is the address
of a D_8418D2A0 entry. No struct copy, raw offset store or bulk copy touches the particle records (they are bzeroed once, then
only claimed and reset). So arg0 is always one of the 32 shapes.
NOT proven here: the other gate of the stub, func_841047AC's `entry == NULL` (all 32 shapes in use at once), which depends on
how many model particles the 396 effect scripts can keep alive together.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
D = "game/src/fragments/battle_engine/"


def sites(name):
    return sorted(set((r[0].replace(D, ""), r[3]) for r in src.uses(name)))


ok(sites("func_84104818") == [("fragment79_36F8B0.c", "func_841003AC"), ("fragment79_373F70.c", "func_8410488C")], "func_84104818 callers: %s" % sites("func_84104818"))
ok(P.rom_hits("func_84104818") in (0, None) and P.rom_hits("func_8410488C") in (0, None), "no ROM word holds func_84104818 or func_8410488C")
t = "\n".join(src.files[D + "fragment79_373F70.c"])
ok(re.search(r"void func_8410488C\(BattleParticle \*arg0\) \{\s*S1_unk_D_86002F58_004_000 \*ptr = arg0->model;\s*if \(ptr != NULL\) func_84104818\(\(u8 \*\)ptr\);", t) is not None,
   "func_8410488C passes particle->model when it is not NULL")
t2 = "\n".join(src.files[D + "fragment79_36F8B0.c"])
ok(re.search(r"if \(record->model != NULL\) \{\s*func_84104818\(\(u8 \*\)record->model\);", t2) is not None, "func_841003AC passes record->model when it is not NULL")
ok(re.search(r"if \(i == 32\) \{[^}]*func_84105CA0\(\"Can't Remove Hms Shape\"\);", t) is not None, "the stub call sits under `i == 32` after the search loop")
ok(re.search(r"for \(i = 0; i < 32; i\+\+\) \{\s*if \(arg0 == \(u8 \*\)&D_8418D2A0\[i\]\) \{\s*break;", t) is not None, "the loop matches arg0 against &D_8418D2A0[i]")
ok(re.search(r"BattleParticle \*func_84100260|D_8418D2A0\[32\]", "\n".join(src.files[D + "fragment79.h"])) is not None, "D_8418D2A0 has 32 entries")

stores = []
for rel, lines in src.files.items():
    if not rel.startswith(D):
        continue
    for i, l in enumerate(lines):
        if re.search(r"(->|\.)model\s*=[^=]", l):
            stores.append((rel.replace(D, ""), i + 1, l.strip()))
exp = [("fragment79_36F8B0.c", 91, "arg0->model = NULL;"), ("fragment79_373F70.c", 242, "arg1->model = obj;"), ("fragment79_373F70.c", 290, "arg0->model = value;")]
ok(stores == exp, "stores to a `.model` / `->model` field in the battle engine: %s" % stores)
ok(re.search(r"obj = \(S1_unk_D_86002F58_004_000 \*\)func_841047AC\(\);", t) is not None and re.search(r"if \(obj != NULL\) \{\s*obj->unk_000.unk_14 = \(intptr_t\)arg1;\s*arg1->model = obj;", t) is not None,
   "func_84104D28 stores func_841047AC()'s non-NULL result")
ok(re.search(r"value = \(S1_unk_D_86002F58_004_000 \*\)func_841047AC\(\);\s*if \(value != NULL\) \{\s*value->unk_000.unk_14 = \(intptr_t\)arg0;\s*arg0->model = value;", t) is not None,
   "func_84104F54 stores func_841047AC()'s non-NULL result")
ok(re.search(r"entry = \(u8 \*\)&D_8418D2A0\[i\];", t) is not None and "return entry;" in t, "func_841047AC returns &D_8418D2A0[i] or NULL")
ok(sites("func_841047AC") == [("fragment79_373F70.c", "func_84104D28"), ("fragment79_373F70.c", "func_84104F54")], "func_841047AC callers: %s" % sites("func_841047AC"))
copies = []
for rel, lines in src.files.items():
    if rel.startswith(D):
        for i, l in enumerate(lines):
            if re.search(r"(_bcopy|memcpy|memmove)\s*\([^;]*(D_8418C950|record|BattleParticle)", l) or re.search(r"\*\s*(record|var_s0|actor|arg0|arg1|entry|node)\s*=\s*\*\s*\w+\s*;", l):
                copies.append((rel.replace(D, ""), i + 1, l.strip()[:80]))
ok(not copies, "no struct or bulk copy of a particle record: %s" % copies)
raw = [(rel.replace(D, ""), i + 1) for rel, lines in src.files.items() if rel.startswith(D) for i, l in enumerate(lines)
       if re.search(r"D_8418C950\s*(\+|\[[^\]]*\]\s*\.\s*\w+\s*=)", l) and "&" not in l and "[" not in l]
ok(not raw, "D_8418C950 is not offset by raw bytes: %s" % raw)
b = [(r[0].replace(D, ""), r[1]) for r in src.uses("D_8418C950") if re.search(r"D_8418C950\s*=[^=]|_bzero|&D_8418C950(?!\[)", r[2])]
ok(sorted(b) == [("fragment79_36F8B0.c", 66), ("fragment79_36F8B0.c", 67)], "D_8418C950 is only allocated and bzeroed once (the other use takes the address of one record): %s" % b)
ok.finish()
