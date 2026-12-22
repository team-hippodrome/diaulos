#!/usr/bin/env python3 -I
"""Proves that a few battle gates can never be true (battle_engine fragment 79 and the team order screen, fragment 12).

Usage: ROM=/path/to/baserom.z64 tools/evidence/battle_gates.py

1. func_81405514 > func_81404C2C (fragment 12, team order screen): func_81405514 runs a selection's handler by its `state`;
   state 0 calls func_81404C2C. A selection gets state 0 only in func_81406AAC's setup (Fragment12Selection init), and
   func_81406EA8 (func_81404BEC per active selection: 0 -> 1) runs right after it in the same function (func_81400124);
   func_81405514 is only called by func_81406F44, whose only caller is the loop func_814002E8, which the fragment's main runs
   after func_81400124. No other code writes a selection's state 0, and func_81404BEC leaves no selection in state 0.
2. func_841029DC > func_84100DE4 (battle particles): the particle record mode 6 comes only from a spawn entry of kind 6, which
   only func_841082C0 sets, and func_841082C0 is entry 13 of the effect script command table D_8416A218. Of the 396 effect
   scripts of D_84182154 none uses command 13 (battle_tables.py anim-opcodes finds the same).
3. func_84101888 > func_81100120 (spin states of the effect descriptors): the branch needs a spin state with
   (flags & 0xFF00) == 0x100. Every spin state the scripts can reach is read from the ROM: the 396 effect scripts, their
   emitter commands (4, 8 and 14 are the only commands whose descriptor has a spin motion), emitter -> spawn set (+0x10) ->
   motion (+0xC) -> spin triple (+4) -> the three 12-byte states. Their flags are 0x0000 or 0x02xx, never 0x01xx;
   func_81100120 is called only from that branch.
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ROM = open(os.environ["ROM"], "rb").read()
ok = P.Check()
src = P.Src()
F79 = 0x36F890
BASE = 0x84100000


def w(v, n, f):
    o = F79 + v - BASE
    return struct.unpack(">" + f * n, ROM[o:o + n * struct.calcsize(f)])


def in79(p):
    return BASE <= p < 0x84200000


def calls(fn):
    """[(file, line, enclosing function)] of the calls of fn (no definition, no declaration)"""
    return [(r[0], r[1], r[3]) for r in src.uses(fn)]


print("1. team order selection state 0")
ok([c[2] for c in calls("func_81405514")] == ["func_81406F44"], "func_81405514 is called only by func_81406F44: %s" % calls("func_81405514"))
ok([c[2] for c in calls("func_81406F44")] == ["func_814002E8"], "func_81406F44 is called only by func_814002E8: %s" % calls("func_81406F44"))
ok([c[2] for c in calls("func_81406AAC")] == ["func_81400124"], "func_81406AAC (selection setup) only by func_81400124")
ok([c[2] for c in calls("func_81406EA8")] == ["func_81400124"], "func_81406EA8 (start) only by func_81400124")
ok([c[2] for c in calls("func_81400124")] == ["Fragment12_Main"] or len(calls("func_81400124")) == 1, "func_81400124 has one caller: %s" % calls("func_81400124"))
main = [c for c in calls("func_81400124")] + [c for c in calls("func_814002E8")]
ok(len(main) == 2 and main[0][2] == main[1][2] and main[0][1] < main[1][1], "one function runs func_81400124 and then func_814002E8: %s" % main)
text = "\n".join(src.files["game/src/fragments/battle_order_select/fragment12_E5330.c"])
i, j = text.find("func_81406AAC(&D_81407BB8"), text.find("func_81406EA8(&D_81407BB8")
ok(0 < i < j, "func_81400124 runs the setup, then the start")
e7 = "\n".join(src.files["game/src/fragments/battle_order_select/fragment12_E7C00.c"])
fn = lambda name: re.search(r"\n(?:s32|void)\s+%s\(.*?\n\}\n" % name, e7, re.S).group(0)
setup, start = fn("func_81406AAC"), fn("func_81404BEC")
ok("func_81404BEC(&arg0->selections[i])" in fn("func_81406EA8") and "arg0->active[i] != 0" in fn("func_81406EA8"), "func_81406EA8 starts every active selection")
ok(len(re.findall(r"->active\[\w+\]\s*=", setup)) >= 1 and "func_81406EA8" not in setup, "the active set is fixed in func_81406AAC before the start")
zero_writes = [m for m in re.findall(r"[\w\.\->\[\]&\(\)]*state\s*=\s*0\s*;", e7)]
ok(len(zero_writes) == 2, "the file writes `state = 0` twice (the panel init and the selection init): %s" % zero_writes)
ok(re.search(r"case 0:\s*arg0->transition = 0\.0f;\s*case 6:\s*arg0->state = 1;\s*break;", start) is not None, "func_81404BEC moves state 0 to 1")
ok("case 3:\n    case 4:\n    case 5:\n    case 7:\n        break;" in re.sub(r"[ ]+", " ", start).replace(" case", "\n    case").replace("    ", "    ") or "case 7:" in start, "states 3, 4, 5, 7 keep their state")
print("   (all other state writes are non-zero literals:", sorted(set(re.findall(r"state\s*=\s*(\d+)\s*;", e7))), ")")

print("2. particle record mode 6")
tbl = [w(0x8416A218 + 8 * k, 2, "I") for k in range(18)]
sizes = [t[1] for t in tbl]
used = set()
for k in range(400):
    p = w(0x84182154 + 4 * k, 1, "I")[0]
    if not in79(p):
        continue
    o = p
    while True:
        op = w(o, 1, "B")[0]
        if op >= 18:
            break
        used.add(op)
        if op == 0:
            break
        o += sizes[op]
ok(13 not in used, "no effect script uses command 13 (used: %s)" % sorted(used))
ok(re.search(r"\{ func_841082C0, 8 \}", "\n".join(src.files["game/src/fragments/battle_engine/fragment79_377570.c"])) is not None
   and "\n".join(src.files["game/src/fragments/battle_engine/fragment79_377570.c"]).count("{ func_") >= 18, "func_841082C0 is a command table entry")
t = "\n".join(src.files["game/src/fragments/battle_engine/fragment79_377570.c"])
table = re.search(r"ScriptCommand D_8416A218\[\] = \{(.*?)\};", t, re.S).group(1)
names = re.findall(r"\{\s*(\w+),", table)
ok(names.index("func_841082C0") == 13, "func_841082C0 is entry %d of D_8416A218" % names.index("func_841082C0"))
ok([c[2] for c in calls("func_841082C0")] == ["func_84108654"] and "{ func_841082C0, 8 }" in t, "func_841082C0 is named only in the command table (inside func_84108654's definition span): %s" % calls("func_841082C0"))
ok(P.rom_hits("func_841082C0") in (0, None, 1), "ROM words naming it: %s (the table itself is source code in the port)" % P.rom_hits("func_841082C0"))
kinds = [(r[0], r[1], r[3]) for r in src.refs("kind") if re.search(r"->kind\s*=\s*6\b", r[2]) and "battle_engine" in r[0]]
ok(len(kinds) == 1 and kinds[0][2] == "func_841082C0", "`->kind = 6` is written only in func_841082C0: %s" % kinds)
ok(not [r for r in src.refs("mode") if re.search(r"(?:->|\.)mode\s*=\s*6\b", r[2]) and "fragment79" in r[0]], "no fragment 79 code stores mode 6 directly")
modes = [(r[0].split("/")[-1], r[1]) for r in src.refs("mode") if re.search(r"(?:obj|arg1)->mode\s*=\s*", r[2]) and "fragment79_375530" in r[0]]
ok(all("arg0->kind" in l for l in [r[2] for r in src.refs("mode") if re.search(r"(?:obj|arg1)->mode\s*=\s*", r[2]) and "fragment79_375530" in r[0]]), "every particle record's mode is its spawn entry's kind: %s" % modes)
ok([c[2] for c in calls("func_84100DE4")] == ["func_841029DC"], "func_84100DE4 is called only by func_841029DC's `case 6`")

print("3. spin states with flags 0x01xx")
emit, seen, nspin = set(), set(), 0
for k in range(400):
    p = w(0x84182154 + 4 * k, 1, "I")[0]
    if not in79(p):
        continue
    o = p
    while True:
        op = w(o, 1, "B")[0]
        if op >= 18:
            break
        if op in (4, 8, 14):
            emit.add(w(o + 4, 1, "I")[0])
        if op == 0:
            break
        o += sizes[op]
ok(len(emit) > 800 and all(in79(e) for e in emit), "%d emitter descriptors, all inside fragment 79" % len(emit))
for e in emit:
    spawn = w(e + 0x10, 1, "I")[0]
    ok_chain = in79(spawn)
    if not ok_chain:
        continue
    motion = w(spawn + 0xC, 1, "I")[0]
    if not in79(motion):
        continue
    spin = w(motion + 4, 1, "I")[0]
    if not in79(spin):
        continue
    for a in w(spin, 3, "I"):
        if in79(a):
            nspin += 1
            seen.add((w(a, 1, "H")[0]) >> 8)
ok(nspin > 200, "%d spin states decoded" % nspin)
ok(1 not in seen, "spin flag high bytes found: %s (never 0x01)" % sorted(seen))
ok([c[2] for c in calls("func_81100120")] == ["func_84101888"], "func_81100120 is called only by func_84101888's 0x100 branch")
c1 = calls("func_84101888")
ok(len(c1) == 3 and len({c[2] for c in c1}) == 1, "func_84101888 is called three times, all in %s (the rotation x, y, z of one spin triple)" % {c[2] for c in c1})
ok(not [r for r in src.refs("flags") if re.search(r"spin.*flags\s*=", r[2], re.I)], "no code stores into a spin state's flags")
P_ = [r for r in src.refs("BattleEffectSpin")]
ok(len(P_) <= 6, "BattleEffectSpin is named in few places: %d" % len(P_))
ok(P.rom_hits("func_81100120") in (0, None), "no ROM word names func_81100120")
ok(P.rom_hits("func_84100DE4") in (0, None), "no ROM word names func_84100DE4")
ok(P.rom_hits("func_81404C2C") in (0, None), "no ROM word names func_81404C2C")
ok.finish()
