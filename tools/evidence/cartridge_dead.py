#!/usr/bin/env python3 -I
"""Proves that functions of the cartridge (Transfer Pak) code in game/src/585D0.c, 641E0.c and the Transfer Pak select
fragment never run in the US game.

Usage: ROM=/path/to/baserom.z64 tools/evidence/cartridge_dead.py

1. Functions nothing names: the sources use each one only in its definition and the header, and no ROM word (nor any word of the
   Yay0 blobs) holds its address, so no call and no table slot reaches it. (GbSave_GetGen2HeaderFlag80 has one ROM word: it sits in
   the middle of compressed data, its neighbours are no code or data pointers, so it is a coincidence.)
2. func_80059578 (the Gen 2 empty-box creation): its one caller is func_80059670, whose one caller is func_80059DD0, in the branch
   taken when func_8005DB84(port) <= 0 after the `flags & 1` guard; for Gold, Silver and Crystal (types 5, 6, 7) func_8005DB84
   returns a byte + 1, which is at least 1, so only the Gen 1 types 1-4 (func_80059488) take that branch.
3. func_82801144 (the Transfer Pak select's "gift waiting" panel): it is drawn only when arg0[144] is not 0. Byte 144 is zeroed at
   init and assigned only from func_828014AC, which ORs 1 << i for each port where func_800606E8(i) != 0; func_800606E8 is a
   stub that returns 0 (and is named nowhere else), so the byte is always 0.
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
rom = P._rom_cache["rom"]

print("1. functions nothing names")
NAMED_NOWHERE = [
    "GbSave_GetGen2HeaderFlag80", "GbSave_IsGiftTrainerUnrecorded", "func_800579FC", "func_8005A054", "func_8005A8E4",
    "func_8005B0B0", "func_8005B0E8", "func_8005DD14", "func_8005DE44", "func_8005DEB4", "func_8005DEFC",
    "func_8005E304", "func_8005F7E0", "func_80060348", "func_80064070", "func_800640B4",
]
for n in NAMED_NOWHERE:
    u = src.uses(n)
    ok(not u, "%s is named nowhere but its definition and header: %s" % (n, [(x[0], x[1]) for x in u]))
    hits = P.rom_hits(n)
    if n == "GbSave_GetGen2HeaderFlag80":
        a = P.func_addr(n)
        i = rom.find(a.to_bytes(4, "big"))
        near = [int.from_bytes(rom[i + d:i + d + 4], "big") for d in (-8, -4, 4, 8)]
        ok(hits == 1 and i % 4 == 0 and not any(0x80000000 <= w < 0x8C000000 for w in near),
           "its one ROM word (0x%X) sits among words that are no code or data pointers: %s" % (i, [hex(w) for w in near]))
    else:
        ok(hits in (0, None), "no ROM word holds %s's address (%s hits)" % (n, hits))
body = "\n".join(src.files["game/src/585D0.c"])
for n in ("func_800579FC", "func_8005A8E4"):
    ok(re.search(r"void %s\(void\)\s*\{\s*\}" % n, body) is not None, "%s has an empty body" % n)

print("2. func_80059578 (Gen 2 empty boxes)")
c = src.uses("func_80059578")
ok([(x[0], x[3]) for x in c] == [("game/src/585D0.c", "func_80059670")], "func_80059578 is called only by func_80059670: %s" % [(x[0], x[1], x[3]) for x in c])
ok(P.rom_hits("func_80059578") in (0, None), "no ROM word holds func_80059578's address")
sw = re.search(r"void func_80059670\(s32 arg0\) \{\s*switch \(func_8005D92C\(arg0\)\) \{\s*case 1: case 2: case 3: case 4:\s*func_80059488\(arg0\);\s*break;\s*case 5: case 6: case 7:\s*func_80059578\(arg0\);", body)
ok(sw is not None, "func_80059670 calls func_80059578 for the types 5, 6 and 7 (Gold, Silver, Crystal)")
c = src.uses("func_80059670")
ok([(x[0], x[3]) for x in c] == [("game/src/585D0.c", "func_80059DD0")], "func_80059670 is called only by func_80059DD0")
ok(P.rom_hits("func_80059670") in (0, None), "no ROM word holds func_80059670's address")
m = re.search(r"if \(func_8005DB84\(arg0\) > 0\) \{[^}]*\}[^}]*\} else \{\s*func_8005AFF4\(arg0\);\s*func_80059670\(arg0\);", body, re.S)
ok(m is not None, "func_80059DD0 calls func_80059670 only in the else of `func_8005DB84(arg0) > 0`")
ok(re.search(r"if \(!\(flags & 1\)\) \{\s*return 0;\s*\}", body) is not None, "func_80059DD0 returns first when the cartridge's save is not loaded (flags & 1)")
d = re.search(r"s32 func_8005DB84\(s32 arg0\) \{.*", body)
line = d.group(0).split("\n")[0]
ok("case 5: case 6: result = (GB_SAVE(arg0))[0x724] + 1;" in line, "func_8005DB84 returns the byte at 0x724 + 1 for types 5 and 6")
ok("case 7: result = (GB_SAVE(arg0))[0x700] + 1;" in line, "func_8005DB84 returns the byte at 0x700 + 1 for type 7")
hdr = "\n".join(src.files["game/src/585D0.h"])
ok(re.search(r"\bu8 \*save_data;", hdr) is not None, "GbSavePortView.save_data is a u8 pointer, so the byte read by GB_SAVE(port)[0x724] + 1 is in 1..256")
gs = [l for l in src.files["game/src/585D0.c"] if l.startswith("#define GB_SAVE(")]
ok(gs and gs[0].endswith("(gGbSavePorts[port].save_data)"), "GB_SAVE(port) is gGbSavePorts[port].save_data: %s" % gs)

print("3. func_82801144 (Transfer Pak select, gift panel)")
f10 = "\n".join(src.files["game/src/fragments/transfer_pak_select/fragment10_D5250.c"])
ok(re.search(r"s32 func_800606E8\(s32 arg0\) \{\s*return 0;\s*\}", body) is not None, "func_800606E8 returns 0")
ok([x[3] for x in src.uses("func_800606E8")] == ["func_828014AC"], "func_800606E8 is used only by func_828014AC")
ok(P.rom_hits("func_800606E8") in (0, None) and P.rom_hits("func_828014AC") in (0, None), "no ROM word holds either address")
ok([x[3] for x in src.uses("func_828014AC")] == ["func_82801510"], "func_828014AC is used only by func_82801510 (arg0[0x90] = func_828014AC())")
w = [r for r in src.refs("arg0") if re.search(r"arg0\[(0x90|144)\]\s*=[^=]", r[2]) and r[0].endswith("fragment10_D5250.c")]
ok(sorted(r[2] for r in w) == ["arg0[0x90] = 0;", "arg0[0x90] = func_828014AC();"], "arg0[0x90] is assigned only 0 and func_828014AC(): %s" % [r[2] for r in w])
ok(re.search(r"result = 0;\s*s32 index = 0;\s*loop:\s*if \(func_800606E8\(index\) != 0\) result \|= 1 << index;", f10) is not None,
   "func_828014AC is `result |= 1 << i` for each i with func_800606E8(i) != 0")
ok(P.rom_hits("func_82801144") in (0, None), "no ROM word holds func_82801144's address")
cs = src.uses("func_82801144")
ok(len(cs) == 1 and "if (arg0[144])" in "\n".join(l for l in src.files[cs[0][0]][cs[0][1] - 3:cs[0][1]]),
   "func_82801144 is called once, under `if (arg0[144])`: %s" % [(x[0], x[1]) for x in cs])
P.Check.finish(ok)
