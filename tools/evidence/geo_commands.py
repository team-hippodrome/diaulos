#!/usr/bin/env python3 -I
"""Proves that the geo layout commands 0x02 (jump), 0x10 (create_background), 0x11 (create_clear_depth), 0x12 (noop),
0x13 (create_fog), 0x15 (skip), 0x19 (create_cull_distance), 0x20 (create_display_list_matrix) and 0x26 (create_group)
never run.

Usage: ROM=/path/to/baserom.z64 tools/evidence/geo_commands.py     (needs the lifted sources in src/port/generated)

process_geo_layout (40600.c) runs the command byte of the layout through sGeoLayoutJumpTable. A layout comes from
 - a model: 509 of the Yay0 blobs of the ROM are models (scans/geo_layouts.py finds the model header through its lui/addiu
   pairs and walks every layout of its geometry list; the other 167 blobs that start with a jump are fragment code and
   data, and the 950 that do not are textures and tables),
 - the resource tables of the other blobs (Fragment_ProcessGeoLayoutList: 8-byte records {type, id, address} from +0x20 of a
   blob, ended by a zero type; the type 3 records are layouts): 131 blobs, 203 layouts, all walked here, and
 - the static layouts that code passes to process_geo_layout (scans/geo_static.py: every D_<vram> named in a call, 134 of
   them walk), and
 - the pointer tables that code indexes (D_8220DA44, D_8220DA98, D_8220DADC, D_8220DED8 of the area select: scans/geo_static
   cannot walk a table, so every entry is walked here), and D_8650DB18 (Scyther's, the resource number 0x3B of the
   resource archive func_8004DEF8, i.e. one of the model blobs).
The walks follow branch_and_link / jump / open / close nodes with the command sizes of scans/geo_sizes.py. The script
runs both scans and the table walk and exits non-zero when one of the commands occurs, when a scan changes the layout
counts it relied on, or when a table entry does not walk.
"""
import collections, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SCANS = os.path.join(HERE, "scans")
WANT = {0x02: "jump", 0x12: "noop", 0x15: "skip", 0x10: "create_background", 0x11: "create_clear_depth", 0x13: "create_fog", 0x19: "create_cull_distance",
        0x20: "create_display_list_matrix", 0x26: "create_group"}
bad = []


def check(ok, text):
    print(("  ok    " if ok else "  CHECK ") + text)
    if not ok:
        bad.append(text)


def run(script):
    r = subprocess.run([sys.executable, os.path.join(SCANS, script)], capture_output=True, text=True, cwd=SCANS)
    if r.returncode:
        sys.exit("%s failed:\n%s" % (script, r.stderr[-800:]))
    return r.stdout


print("models (geo_layouts.py)")
out = run("geo_layouts.py")
m = re.search(r"Counter\(\{'model': (\d+), 'other': (\d+)\}\)", out)
check(m is not None and (int(m.group(1)), int(m.group(2))) == (509, 167), "509 model blobs walked, 167 other jump-start blobs: %s" % ((m.groups(),) if m else (None,)))
for op, name in WANT.items():
    line = re.search(r"^%s (\[.*\])$" % hex(op), out, re.M)
    check(line is not None and line.group(1) == "[]", "command %s %s in no model layout" % (hex(op), name))

print("static layouts (geo_static.py)")
out = run("geo_static.py")
rows = re.findall(r"^([0-9A-F]{8}) (\{.*\})$", out, re.M)
badnames = re.search(r"^bad (\[.*\])$", out, re.M)
bad_list = eval(badnames.group(1)) if badnames else None
check(len(rows) == 134, "%d static layouts walk" % len(rows))
used = collections.Counter()
for _, ops in rows:
    for k in eval(ops):
        used[int(k, 16)] += 1
for op, name in WANT.items():
    check(op not in used, "command %s %s in no static layout" % (hex(op), name))
check(bad_list == ["8220DA44", "8220DA98", "8220DADC", "8220DED8", "8650DB18"], "the symbols that are not layouts themselves: %s" % bad_list)

print("resource tables of the blobs (Fragment_ProcessGeoLayoutList)")
sys.path.insert(0, SCANS)
sys.path.insert(0, HERE)
import struct
import reachability as R
from romutil import load_rom
from geo_sizes import SIZES
rom = load_rom()
be32 = lambda d, o: struct.unpack(">I", d[o:o + 4])[0]


def walk(d, start, link, ops):
    todo, seen = [start], set()
    while todo:
        pc = todo.pop()
        while True:
            if pc in seen:
                break
            if pc < 0 or pc + 8 > len(d):
                return False
            seen.add(pc)
            op = d[pc]
            if op > 0x2A:
                return False
            ops[op] += 1
            if op in (0, 2, 3):
                t = be32(d, pc + 4)
                if (t & 0xFFF00000) != link:
                    return False
                t &= 0xFFFFF
                if op == 2:
                    pc = t
                    continue
                todo.append(pc + 8)
                pc = t
                continue
            if op in (1, 4):
                break
            if op in (0x27, 0x2A):
                pc += 8
                continue
            if op == 0x12:
                break
            if op not in SIZES:
                return False
            pc += SIZES[op]
    return True


rt, n3, failed = 0, 0, 0
rops = collections.Counter()
for off, d in R.blobs_of(rom):
    if len(d) < 0x100 or d[0] >> 2 != 2:
        continue
    link = (((be32(d, 0) & 0x03FFFFFF) << 2) | 0x80000000) & 0xFFF00000
    n, ents = 0, []
    while 0x20 + n * 8 + 8 <= len(d) and d[0x20 + n * 8] != 0 and n < 200:
        ents.append((d[0x20 + n * 8], be32(d, 0x20 + n * 8 + 4)))
        n += 1
    if not ents or 0x20 + n * 8 + 8 > len(d) or d[0x20 + n * 8] != 0 or not all(t <= 0x20 for t, a in ents):
        continue
    rt += 1
    for t, a in ents:
        if t == 3:
            n3 += 1
            if (a & 0xFFF00000) != link or not walk(d, a & 0xFFFFF, link, rops):
                failed += 1
check((rt, n3, failed) == (131, 203, 0), "%d blobs with a resource table, %d type 3 layouts, %d that do not walk" % (rt, n3, failed))
for op, name in WANT.items():
    check(op not in rops, "command %s %s in no resource table layout" % (hex(op), name))

print("pointer tables of the area select")
os.chdir(SCANS)
import geo_static as G
tot = collections.Counter()
for name in ("8220DA44", "8220DA98", "8220DADC", "8220DED8"):
    v = int(name, 16)
    entries = 0
    while True:
        w = G.rd(v + 4 * entries, 4)
        if not w:
            break
        p = int.from_bytes(w, "big")
        if (p >> 20) != (v >> 20) or G.rom_of(p) is None:
            break
        ops = G.walk(p)
        if ops is None:
            break
        entries += 1
        tot.update(ops)
    check(entries > 0, "%s: %d table entries walk as layouts" % (name, entries))
for op, name in WANT.items():
    check(op not in tot, "command %s %s in no table entry (commands seen: %s)" % (hex(op), name, sorted(hex(k) for k in tot)))

print("FAILED" if bad else "all assumptions hold")
sys.exit(1 if bad else 0)
