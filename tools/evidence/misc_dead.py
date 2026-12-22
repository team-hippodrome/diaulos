#!/usr/bin/env python3 -I
"""Proves that a handful of unreferenced functions are never called.

Usage: ROM=/path/to/baserom.z64 tools/evidence/misc_dead.py

1. func_829062B0_padding (fragment67_342DB0.c): an empty function the source keeps only so the fragment's layout matches
   the retail ROM (see its comment); nothing in the sources names it and no ROM word holds its address.
2. Fragment12_Draw{Choice,CompactChoice,Message,CompactValueMessage}Panel (fragment 12) call func_81607DB0 only when their
   `translucent` argument is non-zero: every call of the five panel functions in the sources passes the literal 0, and no ROM
   word names them.
3. func_8F90083C's `value >= 0x100` branch (GB-SRAM editor): the hex editor has numeric.last = 1, so two digits of 0..15 build
   the confirmed value (at most 0xFF).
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

print("3. GB-SRAM editor (fragment 78): the entered value is at most 0xFF")
F78 = "game/src/fragments/debug_gb_sram_editor/fragment78_code.c"
t = "\n".join(src.files[F78]) if F78 in src.files else None
ok(t is not None, "fragment78_code.c is in the source set")
if t:
    ok(re.findall(r"numeric\.last\s*=(?!=)\s*([^;]+);", t) == ["1"], "numeric.last is assigned once, to 1 (two hex digits)")
    ok(len(re.findall(r"numeric\.selected\s*(?:=(?!=)|\+\+|--)", t)) == 5, "numeric.selected is only reset to 0 or stepped inside 0..last (5 writes)")
    ok("numeric.selected > state->numeric.last" in t and "numeric.selected < 0" in t, "selected is clamped to 0..last")
    ok("digits[state->numeric.selected] >= 16" in t and "digits[state->numeric.selected] < 0" in t, "a digit wraps within 0..15 on UP/DOWN")
    ok(len(re.findall(r"digits\[[^\]]*\]\s*(?:=(?!=)|\+\+|--)", t)) == 5, "digits are written only by the 2 step handlers (++/--, 4 lines incl. wraps) and the %16 init")
    ok("value % 16" in t, "the initial digits are the value's nibbles (value % 16)")
    ok(re.findall(r"words\[5\]\s*=(?!=)", t) == ["words[5] =", "words[5] ="], "words[5] is only clamped to 0 / 0xFF by func_8F90083C")
    ok(re.search(r"for \(index = state->numeric.last; index >= 0; index--\) \{\s*value = value \* 16 \+ state->numeric.digits\[index\];", t), "the confirmed value is built from digits[last..0] only")
ok.finish()
