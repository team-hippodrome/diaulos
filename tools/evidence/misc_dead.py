#!/usr/bin/env python3 -I
"""Proves that a handful of unreferenced functions are never called.

Usage: ROM=/path/to/baserom.z64 tools/evidence/misc_dead.py

1. func_829062B0_padding (fragment67_342DB0.c): an empty function the source keeps only so the fragment's layout matches
   the retail ROM (see its comment); nothing in the sources names it and no ROM word holds its address.
2. Fragment12_Draw{Choice,CompactChoice,Message,CompactValueMessage}Panel (fragment 12) call func_81607DB0 only when their
   `translucent` argument is non-zero: every call of the five panel functions in the sources passes the literal 0, and no ROM
   word names them.
3. fragment84_code.c: func_8FC001E8 (an empty function the retail ROM has too) and the empty layout-padding stubs after
   it and func_8FC000F4: named nowhere, address in no ROM word.
5. func_81501C6C / func_81501C88 (gb_tower_emulator blend operations): picked only by func_81501CDC modes 1 and 2; every call
   passes mode 0 or 0xFFFF.
6. func_82202534 (area_select) and func_82A0083C (transfer_pak_error): widget callbacks registered on the nodes 'SDW1'..'SDW4',
   which exist in no layout in the ROM, so the lookup returns NULL and nothing is registered.
4. func_88200458 (lab_pc), func_82400578 / func_824041F8 (my_room), func_82503748 (gym_leader_castle), MainPool_ResetState
   (3A00.c), func_83401904 / func_83402B08 (prize_pokemon_award): defined but named nowhere else in the sources, and no ROM word holds the address (one noise word for the last).
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ROMDATA = open(os.environ["ROM"], "rb").read()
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


print("3. fragment 84 (Making VS debug screen): empty stubs and layout padding")
for fn in ("func_8FC000F4_padding", "func_8FC001E8", "func_8FC001E8_padding", "func_8FC001E8_padding2",
           "func_8FC001E8_padding3", "func_8FC001E8_padding4", "func_8FC001E8_padding5"):
    ok(not src.uses(fn), "%s is called/named nowhere in the sources" % fn)
    hits = P.rom_hits(fn)
    if fn.endswith("padding5"):
        # one 4-aligned word equals 0x8FC00210: ROM 0x2F43DC8, inside compressed data (neighbours 0x05CFF0FE / 0x47056074 are
        # not addresses); a pointer table would have address words around it.
        prev, word, nxt = struct.unpack(">3I", ROMDATA[0x2F43DC4:0x2F43DD0])
        ok(hits == 1 and word == 0x8FC00210, "the only word equal to %s's address is ROM 0x2F43DC8" % fn)
        ok(not (0x80000000 <= prev < 0x90000000) and not (0x80000000 <= nxt < 0x90000000), "its neighbours (0x%08X, 0x%08X) are no addresses: not a pointer table" % (prev, nxt))
    else:
        ok(hits in (0, None), "no ROM word holds the address of %s" % fn)

print("4. functions nothing calls or points at")
# name: (ROM offsets of 4-aligned words that equal the address but are noise inside compressed data; their neighbours are checked)
NOISE = {"MainPool_ResetState": [0x1118AE0]}
for fn in ("func_88200458", "func_82400578", "func_824041F8", "func_82503748", "MainPool_ResetState",
           "func_83401904", "func_83402B08"):
    ok(not src.uses(fn), "%s is called/named nowhere in the sources" % fn)
    hits = P.rom_hits(fn)
    allowed = NOISE.get(fn, [])
    ok(hits == len(allowed), "%s: %s ROM words equal its address (%d expected noise)" % (fn, hits, len(allowed)))
    for off in allowed:
        prev, word, nxt = struct.unpack(">3I", ROMDATA[off - 4:off + 8])
        ok(word == P.func_addr(fn) and not (0x80000000 <= prev < 0x90000000) and not (0x80000000 <= nxt < 0x90000000),
           "the word at ROM 0x%X has no address neighbours (0x%08X, 0x%08X): not a pointer table" % (off, prev, nxt))

print("5. gb_tower_emulator blend modes")
import collections
modes = collections.Counter()
for rel, lines in src.files.items():
    for ln, args in P.call_args(lines, "func_81501CDC"):
        head = lines[ln - 1].strip()
        if head.startswith("void func_81501CDC"):
            continue  # the definition
        modes[args[2]] += 1
ok(set(modes) <= {"0", "0xFFFF"}, "every call of func_81501CDC passes mode 0 or 0xFFFF: %s" % dict(modes))
ok(sum(modes.values()) >= 59, "all %d calls were seen" % sum(modes.values()))
for fn in ("func_81501C6C", "func_81501C88"):
    refs = [(r, i) for r, l in src.files.items() for i, t in enumerate(l) if re.search(r"\b%s\b" % fn, t)]
    ok(len(refs) <= 3 and all("gb_tower_emulator_15877C0.c" in r or r.endswith("gb_tower_emulator.h") or r.endswith(".h") for r, i in refs), "%s is named only by its definition, prototype and the mode switch (%d lines)" % (fn, len(refs)))
    ok(P.rom_hits(fn) == 0, "no ROM word holds the address of %s" % fn)

print("6. 'SDW1'..'SDW4' widgets (area_select func_82202534, transfer_pak_error func_82A0083C)")
bufs = list(P.rom_words())
for tag in (b"SDW1", b"SDW2", b"SDW3", b"SDW4"):
    ok(sum(b.count(tag) for b in bufs) == 0, "%s occurs in no ROM data or decompressed blob" % tag.decode())
for tag in (b"GBU1", b"CNT1", b"WIN1"):
    ok(sum(b.count(tag) for b in bufs) >= 1, "(control) %s, a widget id the same screens use, does occur" % tag.decode())
lits = [(r, i + 1) for r, l in src.files.items() for i, t in enumerate(l) if "0x53445731" in t or "SDW" in t]
ok(len(lits) == 2 and all("area_select" in r or "transfer_pak_error" in r for r, i in lits), "0x53445731 ('SDW1') is written only by the two registrations: %s" % lits)
ok(any("func_8005049C" in "\n".join(l) for l in src.files.values()), "func_8005049C (the widget lookup) is what the registrations call")
t4f = "\n".join(src.files["game/src/4F800.c"])
ok("result = NULL;" in t4f and "return result;" in t4f, "func_80050428 (the lookup) starts from result = NULL and returns it: nothing found is NULL")
ok("if (node != NULL)" in "\n".join(src.files["game/src/4EE50.c"]), "func_8004E308 registers its callback only on a non-NULL node")
ok.finish()
