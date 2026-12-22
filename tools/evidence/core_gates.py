#!/usr/bin/env python3 -I
"""Proves that a few branches of the core files (game/src/*.c outside the fragments) never run in the US game.

Usage: ROM=/path/to/baserom.z64 tools/evidence/core_gates.py

1. 95C0.c TextRenderer_FlushQueuedStrings -> TextRenderer_ClearQueuedStrings (`D_80087314 != NULL`): the persistent text list
   D_80087314 is written only by TextRenderer_QueuePersistentString (and reset by ClearQueuedStrings itself); nothing calls
   QueuePersistentString and no ROM word names it, so the list is always empty.
2. 4420.c func_800049D8 -> func_80004458 (`arg0 == NULL` never false) and func_80004A40 -> func_800047B0 (`poolState == NULL`
   never false): func_80004A40 gets a pool state only from func_80004B78 (func_80004B4C passes NULL); func_80004B78 is called only
   by func_8004DE3C, whose only caller is func_87C03370 of the minigame actor framework, which nothing calls (slot_tables.py
   item 4); func_800049D8, func_80004458 and func_800047B0 are called only along that path.
3. 43700.c func_80043500 -> ModelPreview_ApplyEditControls (`D_80094C60 != 0`): D_80094C60 starts as 0 in the ROM data and is
   written only by func_800436CC, which nothing calls and no ROM word names.
4. 47580.c func_800470B8 -> func_80046F34 (`D_80126F58[0] == 0`): the font header byte 0 is the first byte of the ROM font
   blob at 0x437670 (func_80046980); in the US ROM it is 1 (the Japanese ROM's kana font is the one with mode 0).
"""
import os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
rom = P._rom_cache["rom"]


def only_used_in(name, allowed, what=None):
    uses = src.uses(name)
    funcs = sorted({u[3] for u in uses if u[3]})
    ok(set(funcs) <= set(allowed) and all(u[3] for u in uses),
       "%s is used only in %s (found: %s)" % (name, "/".join(allowed) or "no function", ", ".join(funcs) or "nowhere"))
    ok(P.rom_hits(name) in (0, None), "no ROM word names %s (%s hits)" % (name, P.rom_hits(name)))


print("1. persistent text list")
only_used_in("TextRenderer_QueuePersistentString", [])
w = [u for u in src.refs("D_80087314") if re.search(r"D_80087314\s*=(?!=)", u[2])]
ok({u[3] for u in w} == {"TextRenderer_QueuePersistentString", "TextRenderer_ClearQueuedStrings"},
   "D_80087314 is assigned only in QueuePersistentString and ClearQueuedStrings: %s" % sorted({u[3] for u in w}))
ok({r[0] for r in src.refs("D_80087314") if "extern" not in r[2]} == {"game/src/95C0.c"}, "D_80087314 is named nowhere outside 95C0.c")

print("2. archive file loader with a pool state")
only_used_in("func_80004B78", ["func_8004DE3C"])
only_used_in("func_8004DE3C", ["func_87C03370"])
only_used_in("func_87C03370", [])
only_used_in("func_80004A40", ["func_80004B4C", "func_80004B78"])
b4c = [u for u in src.uses("func_80004A40") if u[3] == "func_80004B4C"]
ok(len(b4c) == 1 and "func_80004A40(NULL," in b4c[0][2], "func_80004B4C passes NULL as the pool state")
only_used_in("func_800049D8", ["func_80004A40"])
only_used_in("func_80004458", ["func_800049D8"])
only_used_in("func_800047B0", ["func_80004A40"])

print("3. model preview edit controls")
only_used_in("func_800436CC", [])
wr = [u for u in src.refs("D_80094C60") if re_assign(u[2])] if False else None
asg = [u for u in src.refs("D_80094C60") if re.search(r"D_80094C60\s*(=|\+=|-=|\|=|&=|\+\+|--)(?!=)", u[2])]
ok([u[3] for u in asg] == ["func_800436CC"], "D_80094C60 is assigned only in func_800436CC: %s" % [(u[0], u[1]) for u in asg])
ok([u for u in src.refs("D_80094C60") if "&D_80094C60" in u[2] or "D_80094C60[" in u[2]] == [], "its address is taken nowhere")
ok(rom[0x95860:0x95864] == b"\0\0\0\0", "initial value in the ROM data (0x95860) is 0")

print("4. font header mode")
ok(rom[0x437670] == 1, "ROM font blob 0x437670 starts with the mode byte %d (mode 0 is the Japanese ROM's kana font)" % rom[0x437670])
ok(rom[0x437670:0x437674] != b"Yay0", "the blob is not compressed, so the byte is the header's")
P.Check.finish(ok)
