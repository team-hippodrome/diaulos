#!/usr/bin/env python3 -I
"""Proves that four functions behind a state value never run, because nothing can set that value.

Usage: ROM=/path/to/baserom.z64 tools/evidence/state_dead.py

1. Util_DrawRect (3E40.c), the memory pool bars of func_800034E4: drawn only while D_80087230 and D_80087234 are set. Both
   start as 0 and only Profiler_SetDisplayModes stores them, which nothing calls and no ROM word names.
2. func_84148510 (battle_engine): command phase 10 of func_8413BE84. No statement stores 10 in D_84195248[].phase or .kind.
3. func_82404430 (my_room): state 4 of the confirmation dialog. func_82404564, called before the dialog's update in the same
   frame, turns a 4 (set by the update of the frame before) back into 0.
4. func_84144BF4 (battle_engine), the notice of HUD row 27 in the title screen's demo battle: func_8414831C shows the row only
   without a controller 1 (func_800061EC), and the port always reports controller 1 as connected (os_devices.cpp).
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
rom = P._rom_cache["rom"]
BE = "game/src/fragments/battle_engine/"


def text(rel):
    return "\n".join(src.files[rel])


def calls(fn):
    """argument lists of the real calls (declarations have a type in the first argument or none at all)"""
    out = []
    for lines in src.files.values():
        for _, a in P.call_args(lines, fn):
            if a and not re.match(r"^(u8|s32|void)\b[ \w\*]*$", a[0]):
                out.append(a)
    return out


print("1. Util_DrawRect")
ok({r[3] for r in src.uses("Util_DrawRect")} == {"func_800034E4"}, "only func_800034E4 calls it")
u = src.uses("func_800034E4")
ok(len(u) == 1 and re.search(r"if \(D_80087230 != 0\) \{ if \(D_80087234 != 0\) \{ func_800034E4", u[0][2]), "drawn under D_80087230 and D_80087234")
ok(not src.uses("Profiler_SetDisplayModes") and P.rom_hits("Profiler_SetDisplayModes") == 0, "Profiler_SetDisplayModes is never called or named")
for v in ("D_80087230", "D_80087234"):
    w = [r for r in src.refs(v) if re.search(r"(&\s*%s\b|\b%s\s*([-+|&^]?=(?!=)|\+\+|--))" % (v, v), r[2])]
    ok(w and all(r[2].startswith("void Profiler_SetDisplayModes(") for r in w), "%s is stored there alone" % v)
ok(rom[0x87E30:0x87E38] == bytes(8), "both start as 0")

print("2. func_84148510")
f = text(BE + "fragment79_3A4030.c")
ok([r[3] for r in src.uses("func_84148510")] == ["func_8413BE84"], "only func_8413BE84 calls it")
ok(re.search(r"case 9:\s*D_84195210\[arg0\] = func_84148510", f) and "switch (D_84195248[arg0].phase - 1)" in f, "for phase 10")
stores = set()
for rel, lines in src.files.items():
    t = "\n".join(lines)
    stores |= set(re.findall(r"D_84195248\[[^\]]*\]\.(?:phase|kind)\s*=(?!=)\s*([^;]+);", t))
    if "unk_D_84195248 *" in t:
        stores |= set(re.findall(r"\b(?:state|ptr)->phase\s*=(?!=)\s*([^;]+);", t))
names = {s for s in stores if not s.strip().isdigit()}
ok("10" not in stores and all(int(s) != 10 for s in stores - names), "constants stored: %s" % sorted(stores - names, key=int))
ok(names == {"arg0", "arg1", "D_84195248[arg0].kind"}, "the other stores: %s" % sorted(names))
ok({m for m in re.findall(r"D_84195248\[\w+\]\.phase = arg1;", f)} and len(re.findall(r"\.phase = arg1;", f)) == 3, "arg1 is stored by three functions")
setters = [r[3] for r in src.refs("phase") if re.search(r"\.phase = arg1;", r[2])]
ok(sorted(set(setters)) == ["func_841383B4", "func_841397FC", "func_84139958"], "they are %s" % sorted(set(setters)))
a = {x[1] for x in calls("func_841397FC")}
ok(a <= {"2", "5", "(ptr->cpuCommand&0xF0)>>4", "want"}, "func_841397FC gets %s" % sorted(a))
ok({x[1] for x in calls("func_84139958")} == {"1"}, "func_84139958 gets 1")
a = {y for x in calls("func_841383B4") for y in x[:2]}
ok(a == {"5", "12", "(u8)v", "(u8)func_84134098((u8)1)"}, "func_841383B4 gets %s" % sorted(a))
b = [r[2] for r in src.refs("func_84134098") if r[2].startswith("u8 func_84134098(u8 arg0) {")]
ok(len(b) == 1, "func_84134098 is one line")
b = b[0]
ok(set(re.findall(r"\bresult = (\w+);", b)) == {"1", "0xC"}, "func_84134098 returns 1 or 12")
cpu = set()
for rel, lines in src.files.items():
    for l in lines:
        cpu |= set(re.findall(r"cpuCommand\s*=(?!=)\s*([^;]+);", l))
ok(cpu == {"(s8) ((roll & 7) | 0x20)", "(s8) ((roll & 7) | 0x50)"}, "a computer's command has 2 or 5 in its high nibble")
q = text("src/port/enhancements/order_queue.c")
ok(re.search(r"u8 want = \(act == HU_OQ_OPEN_FIGHT\) \? 2 : 5;", q), "order queueing passes 2 or 5")

print("3. func_82404430")
R = "game/src/fragments/my_room/fragment13_EEC50.c"
t = text(R)
ok([r[3] for r in src.uses("func_82404430")] == ["Fragment13_UpdateConfirmationDialog"], "only the dialog's update calls it, for state 4")
ok([r[3] for r in src.uses("func_82404564")] == [r[3] for r in src.uses("Fragment13_UpdateConfirmationDialog")], "one function calls func_82404564 and the update")
ok(re.search(r"case 3:\s*switch \(func_82404564\(arg0 \+ 0x228\)\).*?case 4:\s*return;\s*\}\s*dialog = arg0 \+ 0x228;.*?Fragment13_UpdateConfirmationDialog\(dialog, arg1\);", t, re.S), "in that order, on the same dialog, while the screen is in state 3")
ok(re.search(r"if \(temp_v0 == 4\) \{\s*\(\*\(u8 \*\)\(\(u8 \*\)\(arg0\) \+ \(0x21\)\)\) = 0U;", t), "func_82404564 turns 4 into 0")
ok(len(re.findall(r"0x21\)*\s*=\s*4;", t)) == 1 and [r[3] for r in src.uses("func_824043D8")] == ["Fragment13_UpdateConfirmationDialog"], "4 is stored only by the update itself (func_824043D8)")

print("4. func_84144BF4")
h = text(BE + "fragment79_3ADCA0.c")
kinds = [rom[0x36F890 + 0x86188 + i * 40] for i in range(52)]
ok([i for i, k in enumerate(kinds) if k == 27] == [48], "row kind 27 is record 48 (D_84186908) alone")
ok(re.search(r"\(flags & 1\) == 0 && \(flags & 2\) == 0", h), "a row with flag 1 or 2 is not drawn")
ok(re.search(r"if \(arg0 != 0 && func_800061EC\(\) == 0\) \{[^}]*\[0x788\] &= ~1;\s*[^}]*\[0x788\] &= ~2;", h), "func_8414831C clears record 48's flags without a controller 1 only")
ok(not [x for x in calls("func_84147228") + calls("func_841460C0") if x[0].lower() in ("27", "0x1b", "28u", "27u")], "no HUD request names row 27")
d = text("src/port/os_devices.cpp")
ok("if (n >= 1 && n <= 4) *request->bits = (u8)((1 << n) - 1);" in d and "*request->bits |= (u8)Port_ControllerBits();" in d, "the port reports PORT_PADS' controllers or Port_ControllerBits()")
ok(len(re.findall(r"\bint b = 1;", d)) == 3, "both of which always hold controller 1")
ok.finish()
