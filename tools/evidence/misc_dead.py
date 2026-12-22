#!/usr/bin/env python3 -I
"""Proves that a handful of unreferenced functions are never called.

Usage: ROM=/path/to/baserom.z64 tools/evidence/misc_dead.py

1. func_829062B0_padding (fragment67_342DB0.c): an empty function the source keeps only so the fragment's layout matches
   the retail ROM (see its comment); nothing in the sources names it and no ROM word holds its address.
2. Fragment12_Draw{Choice,CompactChoice,Message,CompactValueMessage}Panel (fragment 12) call func_81607DB0 only when their
   `translucent` argument is non-zero: every call of the five panel functions in the sources passes the literal 0, and no ROM
   word names them.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
print("1. layout padding")
u = src.uses("func_829062B0_padding")
ok(not u, "func_829062B0_padding is used nowhere: %s" % u)
ok(P.rom_hits("func_829062B0_padding") in (0, None), "no ROM word names it")

print("2. battle order select panels are never translucent")
PANELS = {"Fragment12_DrawChoicePanel": 5, "Fragment12_DrawCompactChoicePanel": 5, "Fragment12_DrawMessagePanel": 5,
          "Fragment12_DrawValueMessagePanel": 6, "Fragment12_DrawCompactValueMessagePanel": 6}
for fn, pos in PANELS.items():
    calls = []
    for rel, lines in src.files.items():
        for ln, args in P.call_args(lines, fn):
            head = lines[ln - 1].strip()
            if re.match(r"(?:void|s32)\s+%s\b" % fn, head) or head.startswith("extern"):
                continue  # the definition / a declaration
            calls.append((rel, ln, args[pos] if len(args) > pos else None))
    ok(calls and all(c[2] == "0" for c in calls), "%s: %d calls, translucent argument %s" % (fn, len(calls), sorted({c[2] for c in calls})))
    ok(P.rom_hits(fn) in (0, None), "no ROM word names %s" % fn)

ok.finish()
