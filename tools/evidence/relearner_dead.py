#!/usr/bin/env python3 -I
"""Proves that the Move Relearner's third message, and its callback func_82F0069C, never show in the US game.

Usage: ROM=/path/to/baserom.z64 tools/evidence/relearner_dead.py

The select screen (fragment 8) draws the widget that the table D_82F02740 gives for its state (header.unk_1E). State 3 is
the widget D_82F025E0, whose selection script D_82F0227C is the only one naming func_82F0069C. func_82F00A3C enters state 3
only when unk_EE8 != 0, and unk_EE8 is only assigned func_8005DF20(port): bit 0x40000 of the port record's flags. No
statement of 585D0.c, which owns those records, stores that bit.
(The other three messages do show: replay gym_leader_castle_relearner_messages.)
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
rom = P._rom_cache["rom"]
BASE = 0xCC6B0


def word(a):
    return struct.unpack(">I", rom[BASE + a - 0x82F00000:][:4])[0]


def refs(v):
    return [a for a in range(0x82F00000, 0x82F03300, 4) if word(a) == v]


ok(P.rom_hits("func_82F0069C") == 1, "one ROM word holds func_82F0069C's address: %s" % P.rom_hits("func_82F0069C"))
ok(refs(0x82F0069C) == [0x82F0227C + 0x14], "it is the callback of the script D_82F0227C")
ok(refs(0x82F0227C) == [0x82F025E0 + 0x20], "the script belongs to the widget D_82F025E0 alone")
ok(refs(0x82F025E0) == [0x82F02740 + 3 * 8 + 4] and word(0x82F02740 + 3 * 8) >> 16 == 3, "the widget is the one of state 3")
f8 = "game/src/fragments/move_relearner_select/fragment8_code.c"
text = "\n".join(src.files[f8])
ok(not src.uses("func_82F0069C"), "no source calls or names func_82F0069C")
ok(len(re.findall(r"unk_1E\s*=\s*3\s*;", text)) == 1, "state 3 is entered at one place")
ok(re.search(r"else if \(arg0->unk_EE8 != 0\) \{\s*arg0->header\.unk_1E = 3;", text) is not None, "under unk_EE8 != 0")
values = sorted(set(re.findall(r"unk_1E\s*=(?!=)\s*([^;]*);", text)))
ok(all(re.fullmatch(r"\d+|\(arg0->unk_EE4 != 0\) \? 6 : 9", v) for v in values), "every state stored is a literal, or 6 or 9: %s" % values)
ok(re.findall(r"unk_EE8\s*=\s*([^=;][^;]*);", text) == ["func_8005DF20(port)"], "unk_EE8 is only assigned func_8005DF20(port)")
core = "\n".join(src.files["game/src/585D0.c"])
ok(re.search(r"func_8005DF20\(s32 index\) \{ return \(gGbSavePorts\[index\]\.flags & 0x40000\) != 0; \}", core) is not None,
   "func_8005DF20 tests bit 0x40000 of the port record's flags")
stores = re.findall(r"(?:->|\.)flags\s*(\|=|&=|\^=|\+=|=)(?!=)\s*([^;]*);", core)
ors = [v for op, v in stores if op != "&="]
ok(len(ors) >= 30 and all(re.fullmatch(r"0x[0-9A-Fa-f]+|\d+", v.strip()) for v in ors), "all %d stores to a flags field are literals: %s" % (len(ors), sorted(set(ors))))
ok(not [v for v in ors if int(v, 0) & 0x40000], "none of them has bit 0x40000")
others = sorted(f for f in src.files if f.startswith("game/src/") and f != "game/src/585D0.c" and
                re.search(r"\bgGbSavePorts\b", "\n".join(src.files[f])))
ok(all(not re.search(r"gGbSavePorts[^;\n]*flags\s*[|^+]?=[^=]", "\n".join(src.files[f])) for f in others), "no other file stores the flags: %s" % others)
ok.finish()
