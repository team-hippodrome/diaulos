#!/usr/bin/env python3 -I
"""Proves that func_82902260 (the empty `case 3` of func_82902268 in the demo scenes fragment, fragment 67) never runs.

Usage: ROM=/path/to/baserom.z64 tools/evidence/demo_scenes_dead.py

func_82902268 switches on D_82918899, the transition mode byte D_82918868[0x31] (a lifted alias: D_82918868 + 49), and calls
func_82902260 for 3. The byte is stored in two places only: func_829014F4 (3, the initial value; reached only from func_82901510
at the end of the scene setup func_8290277C) and case 0 of func_829022E8, which copies byte 0xD of 0x14-byte record
D_82911C60[arg0] of the ROM. func_82902268's only caller is func_8290260C, which runs func_82902554 (the dispatcher that calls
func_829022E8 for the scene index D_82918858) before it, and func_8290277C zeroes the state word (unk_106A) that selects case 0,
so the 3 is overwritten before it is read. The scene index (D_829177F0.unk_1068, alias D_82918858) is stored only by
func_8290277C (0) and by `+= 1` inside func_829022E8 (so it stays within 0..8) and is read in the whole of fragment 67 through that name only, so func_829022E8 gets the scenes 0..7 in turn, whose record bytes of the ROM records are 1, 2, 0, 2, 1, 0, 2, 1: never 3. Nothing else writes the byte (no
other fragment names D_82918868, and its address is not passed anywhere).
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
rom = P._rom_cache["rom"]
F = "game/src/fragments/demo_scenes/fragment67_33D6A0.c"


def sites(name):
    return sorted(set((r[0], r[3]) for r in src.uses(name)))


ok(sites("func_82902260") == [(F, "func_82902268")], "func_82902260 is called only by func_82902268")
ok(P.rom_hits("func_82902260") in (0, None), "no ROM word holds func_82902260's address")
ok(sites("func_82902268") == [(F, "func_8290260C")], "func_82902268 is called only by func_8290260C")
ok(P.rom_hits("func_82902268") in (0, None) and P.rom_hits("func_8290260C") in (0, None), "no ROM word holds func_82902268 or func_8290260C")
body = "\n".join(src.files[F])
ok(re.search(r"void func_8290260C\(void\) \{\s*func_82902554\(\);\s*func_82902268\(\);\s*\}", body) is not None,
   "func_8290260C runs func_82902554 and then func_82902268")
ok(sorted(set(r[3] for r in src.uses("D_82918899"))) == ["func_82902268"] and len(src.uses("D_82918899")) == 1, "D_82918899 is read only by func_82902268's switch")
ok(re.search(r"switch \(D_82918899\) \{\s*case 0:\s*func_82901C98\(\);\s*return;\s*case 1:\s*func_82901DD4\(\);\s*return;\s*case 2:\s*func_82902024\(\);\s*return;\s*case 3:\s*func_82902260\(\);", body) is not None,
   "case 3 calls func_82902260")
ok(re.search(r"void func_82902260\(void\) \{\s*\}", body) is not None, "func_82902260 is empty")
al = open(os.path.join(P.ROOT, "src/port/generated/lift_aliases.ld")).read()
ok("D_82918899 = D_82918868 + 49;" in al, "D_82918899 is D_82918868 + 0x31")
ok("D_82918858 = D_829177F0 + 4720;" in al, "D_82918858 is D_829177F0's unk_1068 (N64 offset 0x1068)")

print("stores to the mode byte (D_82918868[0x31])")
st = [(r[1], r[2], r[3]) for r in src.refs("D_82918868") if re.search(r"D_82918868\s*(\[\s*0x31\s*\]|\+\s*(0x31|49)\))\s*=[^=]", r[2])]
ok([(a, c) for a, b, c in st] == [(272, "func_829014F4"), (579, "func_829022E8")], "stored only at lines 272 (=3) and 579 (the record byte): %s" % [x[:2] for x in st])
ok(all(re.search(r"D_82918868\s*\[0x31\]\s*=\s*(3;|\(\(u8 \*\)&\(\(Record \*\)D_82911C60\)\[\(u8\)arg0\]\)\[0xD\];)", x[1]) for x in st), "the two stores are `= 3` and `= D_82911C60[arg0].byte[0xD]`")
other = [(r[1], r[2][:80]) for r in src.uses("D_82918868") if not re.search(r"D_82918868\s*(\[0x3[012]\]|\+\s*0x\w+\)|\+\s*\d+\))", r[2]) and "M2C_FIELD" not in r[2]]
ok(not other, "D_82918868 is used only as D_82918868[0x30..0x32] or D_82918868 + offset (no bulk store, no address escapes): %s" % other)
offs = sorted(set(r[2] for r in src.uses("D_82918868") if re.search(r"D_82918868\s*\+", r[2]) and re.search(r"\+\s*(0x31|49)\)", r[2])))
ok(not offs, "no pointer-offset access of D_82918868 + 0x31: %s" % offs)
ok(sorted(set(r[0] for r in src.uses("D_82918868"))) == [F], "no other file names D_82918868")
ok(sorted(set(r[0] for r in src.uses("D_829177F0") + src.uses("D_82918858"))) == [F], "no other file names D_829177F0 or D_82918858")
ok(sites("func_829014F4") == [(F, "func_82901510")] and sites("func_82901510") == [(F, "func_8290277C")], "func_829014F4 <- func_82901510 <- func_8290277C only")
ok(re.search(r"D_829177F0\.unk_1068 = 0;\s*D_829177F0\.unk_106A = 0;[^}]*func_82901510\(", body) is not None,
   "func_8290277C zeroes the scene index and the case selector unk_106A before func_82901510 stores the 3")
w = [(r[1], r[2], r[3]) for r in src.refs("D_829177F0") if re.search(r"\.unk_1068\s*(=[^=]|\+\+|\|=|\+=)", r[2])]
ok(w == [(613, "D_829177F0.unk_1068 += 1;", "func_829022E8"), (750, "D_829177F0.unk_1068 = 0;", "func_8290277C")],
   "the scene index is stored only by func_8290277C (0) and by `+= 1` in case 3 of func_829022E8: %s" % w)
seg = body[body.index("void func_829022E8"):body.index("void func_82902554")]
seg3 = seg[seg.index("case 3: {"):seg.index("case 4:")]
ok("D_829177F0.unk_1068 += 1;" in seg3, "the increment sits in case 3 of the func_829022E8 switch")
w = [(r[1], r[2]) for r in src.refs("D_82918858") if re.search(r"D_82918858\s*(=[^=]|\+\+|\|=|\+=)|&D_82918858", r[2])]
ok(not w, "D_82918858 is never stored or address-taken: %s" % w)
cs = sorted(set((r[1]) for r in src.uses("func_829022E8")))
ok(len(cs) == 8, "func_829022E8 is called only by func_82902554, for scenes 0..7: lines %s" % cs)
ok(sites("func_829022E8") == [(F, "func_82902554")] and sites("func_82902554") == [(F, "func_8290260C")], "func_829022E8 <- func_82902554 <- func_8290260C only")
ok(re.search(r"switch \(D_829177F0\.unk_106A\) \{\s*case 0:\s*D_82918868\[0x31\] = ", body) is not None, "func_829022E8's case 0 (unk_106A == 0) stores the record byte first")
ok(re.search(r"D_829177F0\.unk_1068 \+= 1;\s*if \(D_829177F0\.unk_1068 == 8\)", body) is not None,
   "the index ends at 8 (it grows only inside func_829022E8, which the dispatcher calls for indices 0..7 only): no scene past 7 stores a mode")

print("the ROM records")
syms = open(os.path.join(P.ROOT, "src/port/generated/abs_syms.S")).read()
base = int(re.search(r"fragment67_ROM_START\), (0x[0-9A-Fa-f]+)", syms).group(1), 16)
img = base + (0x82911C60 - 0x82900000)
bytes_ = [rom[img + i * 0x14 + 0xD] for i in range(8)]
ok(bytes_ == [1, 2, 0, 2, 1, 0, 2, 1], "byte 0xD of the eight 0x14-byte records at fragment 67 + 0x11C60 (ROM 0x%X): %s" % (img, bytes_))
ok(3 not in bytes_, "none is 3")
ok(not src.uses("D_82911C60") or all(not re.search(r"D_82911C60[^;]*\]\s*=[^=]|_bcopy|memcpy|bzero", r[2]) for r in src.uses("D_82911C60")), "D_82911C60 is never written")
ok.finish()
