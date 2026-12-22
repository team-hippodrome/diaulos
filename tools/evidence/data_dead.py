#!/usr/bin/env python3 -I
"""Proves two more functions are never reached.

Usage: ROM=/path/to/baserom.z64 tools/evidence/data_dead.py

1. func_83000E38 (mobile_stadium, fragment7_BA250.c): an empty function. The sources name it only in its definition and the
   fragment's header, and no ROM word (nor any word of the Yay0 blobs) holds its address, so nothing calls it.
2. func_822085EC > func_82204744 (area_select): func_82204744 runs only when D_8220EB94 != 0. D_8220EB94 is written only by
   func_82206854 (`D_8220EB94 = arg2`) and its one call passes the literal 0 as arg2; no ROM word holds func_82206854's
   address (no table slot), so no other call exists. D_8220EB94 is a C-owned global (zero-initialized, no lifted alias).
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()

print("1. func_83000E38 (empty stub)")
u = src.uses("func_83000E38")
ok(not u, "func_83000E38 is named nowhere but its definition and header: %s" % u)
body = "\n".join(src.files["game/src/fragments/mobile_stadium/fragment7_BA250.c"])
ok(re.search(r"void func_83000E38\(void\)\s*\{\s*\}", body) is not None, "its body is empty")
ok(P.rom_hits("func_83000E38") in (0, None), "no ROM word holds its address (%s)" % P.rom_hits("func_83000E38"))

print("2. area_select D_8220EB94")
writes = [r for r in src.refs("D_8220EB94") if re.search(r"D_8220EB94\s*(=|\+=|-=|\|=|&=|\+\+|--)[^=]", r[2]) or re.search(r"&D_8220EB94", r[2])]
ok(len(writes) == 1 and "D_8220EB94 = arg2" in writes[0][2] and writes[0][3] == "func_82206854", "the only store is `D_8220EB94 = arg2` in func_82206854: %s" % writes)
calls = [(r[0], r[1], r[3], P.call_args(src.files[r[0]], "func_82206854")) for r in src.uses("func_82206854")]
ok(len(calls) == 1, "func_82206854 has one use: %s" % [c[:3] for c in calls])
args = calls[0][3]
ok(any(a[1][2] == "0" for a in args if len(a[1]) == 3), "its third argument is the literal 0: %s" % [a for a in args])
ok(P.rom_hits("func_82206854") in (0, None), "no ROM word holds func_82206854's address")
ok(len([r for r in src.refs("D_8220EB94") if "(u8 *)D_8220EB80" in r[2] or "D_8220EB80 + 0x14" in r[2]]) == 0, "no raw write through D_8220EB80 + 0x14")
ok([c[2] for c in [(r[0], r[1], r[3]) for r in src.uses("func_82204744")]] == ["func_822085EC"], "func_82204744 is called only by func_822085EC, under `if (D_8220EB94 != 0)`")
ok.finish()
