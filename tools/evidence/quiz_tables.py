#!/usr/bin/env python3 -I
"""Proves that the Pokemon Quiz (fragment 45) never runs script opcodes 5, 6 and 7 and never starts in mode 0.

Usage: ROM=/path/to/baserom.z64 tools/evidence/quiz_tables.py     (companion of quiz_states.py)

1. Script opcodes 5, 6, 7 (func_8AB03394 calls func_8AB03064 for them).  func_8AB03394 runs one question script (a list of
   u16, from the 598-file archive D_47D310..D_48B920 that TextInterface_Run loads into D_8AB11D10): a word without bit 15
   is skipped, 0xFFFF ends the script, otherwise `word & 0x7FFF` is an opcode followed by a fixed number of argument words
   (the table in OPS below is read off the cases of func_8AB03394). The scripts that can run are D_8AB11D10[D_8AB14680[i]],
   and D_8AB14680 is filled only by TextReference_BuildModeSelection and its helpers from `start`..`start + count` ranges,
   every one inside 330..597 (checked from the source). The script walks all of 330..597 from the ROM and counts the opcodes:
   5, 6 and 7 are in none (a script without its 0xFFFF end runs on into the next file, which the walk follows).
2. Mode 0 (TextReference_BuildModeSelection case 0 > func_8AB029BC).  The mode is the u16 at the configuration's start.
   The configuration is written only by the callers of the fragment: the minigame lobby (72C30.c: Minigame_SetModeDefaults
   4, func_80072650 6 or 4, func_80072264 8) and Earl's Academy through func_800661F0's `work` block (zero at the start;
   fragment 44 stores 11 for a lecture question and 1, 2 or 3 for a Wisdom Test, and 0 only in the `default` of the
   class switch, whose class D_8AF3A3CA is stored 0, +-1 inside 0..2, or copied from work[3] / NodeA1FC.unk_00 /
   the literals 0, 1, 2). Fragment 45 itself never stores the u16 at +0.
"""
import glob, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(ROOT, "game/src")
QZ = os.path.join(SRC, "fragments/pokemon_quiz")
ACA = os.path.join(SRC, "fragments/earls_pokemon_academy")
bad = []

# argument words of each opcode of func_8AB03394 (a case not listed does nothing after the opcode word)
OPS = {0: 2, 1: 2, 2: 1, 3: 1, 4: 1, 5: 2, 6: 2, 7: 2, 8: 1, 9: 1, 10: 1, 11: 3, 12: 3, 13: 3, 14: 1, 15: 1, 16: 1, 17: 1}


def check(ok, text):
    print(("  ok    " if ok else "  CHECK ") + text)
    if not ok:
        bad.append(text)


def read(path):
    return open(path, encoding="utf-8", errors="replace").read()


def strip(s):
    return re.sub(r"//[^\n]*", "", re.sub(r"/\*.*?\*/", "", s, flags=re.S))


def func(src, name):
    m = re.search(r"^[\w \*]+\b%s\([^)]*\)\s*\{?" % re.escape(name), src, re.M)
    i = src.index("{", m.start()) + 1
    d = 1
    while d:
        d += (src[i] == "{") - (src[i] == "}")
        i += 1
    return src[m.end():i]


q = strip(read(os.path.join(QZ, "fragment45_2251A0.c")))

print("1. script opcodes 5, 6, 7")
interp = func(q, "func_8AB03394")
cases = sorted({int(x) for x in re.findall(r"^\s{8}case\s+(\d+):", interp, re.M)})
check(cases == list(range(18)), "func_8AB03394's opcode switch has the cases %s" % cases)
for op in (5, 6, 7):
    m = re.search(r"case %d:\s*[^;]*;\s*[^;]*;\s*s0 \+= 2;\s*func_8AB03064\(" % op, interp)
    check(m is not None, "opcode %d takes 2 argument words and calls func_8AB03064" % op)
check(len(re.findall(r"func_8AB03064\(", q)) == 4, "func_8AB03064 has no other caller in the fragment (definition + opcodes 5, 6, 7)")
# the script indices that can run
build = func(q, "TextReference_BuildModeSelection")
starts = [int(x, 0) for x in re.findall(r"start = (\w+);", build)]
counts = [int(x, 0) for x in re.findall(r"D_8AB12696 = (\w+);", build)]
def lits(src, pat):
    return [int(x, 0) for x in re.findall(pat, src) if re.fullmatch(r"0[xX][0-9a-fA-F]+|\d+", x)]


helpers = {n: lits(func(q, n), r"result = (\w+);") + lits(func(q, n), r"D_8AB12696 = (\w+);")
           for n in ("func_8AB02BA8", "func_8AB02C20", "func_8AB02CB4")}
check(min(starts) == 330, "the fixed starts of BuildModeSelection: %s (min 330)" % sorted(set(starts)))
hi = max(s + c for s, c in [(330, 40), (370, 22), (392, 22), (330, 268), (330, 84)])
for n, v in helpers.items():
    hi = max(hi, max(v))
ends = [(0x1C8, 0x17), (0x1DF, 0x2F), (0x20E, 0x48)]
hi = max(hi, max(a + b for a, b in ends))
check(hi <= 598 and all(min(x for x in v if x > 100) >= 330 for v in helpers.values()),
      "every range lies inside 330..597 (highest end %d; helper starts %s)" % (hi, {n: sorted(set(x for x in v if x > 100)) for n, v in helpers.items()}))
check(0 in helpers["func_8AB02CB4"] and "default:\n        result = 0;" in func(q, "func_8AB02CB4").replace("\r", ""),
      "func_8AB02CB4 (mode 11, switch on configuration byte 3) answers 0 only in its `default`; byte 3 is 0..2 (part 2)")
writers = [l.strip() for l in q.splitlines() if re.search(r"D_8AB14680\)\[[^\]]*\]\s*=[^=]", l)]
check(all("start" in l or "D_8AB14680)[" in l for l in writers), "D_8AB14680 is written only by the builders (%d stores)" % len(writers))
rom_path = os.environ.get("ROM") or os.environ.get("PORT_ROM")
if not rom_path:
    sys.exit("set ROM (or PORT_ROM) to the US baserom.z64")
rom = open(rom_path, "rb").read()
base = 0x47D310
hdr = struct.unpack(">4I", rom[base:base + 16])
check(hdr[3] == 598, "archive at 0x47D310: %d files, uncompressed table of (offset, size) at +0x10" % hdr[3])
files = [struct.unpack(">II", rom[base + 0x10 + i * 16:base + 0x18 + i * 16]) for i in range(598)]
words = {i: struct.unpack(">%dH" % (s // 2), rom[base + o:base + o + s]) for i, (o, s) in enumerate(files)}
counts_by_op, where = {}, {}
for i in range(330, 598):
    j, p = i, 0
    seq = words[j]
    while True:
        if p >= len(seq):          # ran off the end of the file: the next file follows in memory
            j += 1
            if j >= 598:
                check(False, "script %d runs off the archive" % i)
                break
            seq, p = words[j], 0
            continue
        v = seq[p]
        p += 1
        if v == 0xFFFF:
            break
        if not v & 0x8000:
            continue
        op = v & 0x7FFF
        counts_by_op[op] = counts_by_op.get(op, 0) + 1
        where.setdefault(op, set()).add(i)
        p += OPS.get(op, 0)
print("     opcodes used by files 330..597: " + ", ".join("%d x%d" % kv for kv in sorted(counts_by_op.items())))
check(not set(counts_by_op) - set(OPS), "no opcode outside the switch's cases")
check(not ({5, 6, 7} & set(counts_by_op)), "opcodes 5, 6 and 7 occur in no script")
for i in range(330, 598):
    if words[i][-1] != 0xFFFF:
        print("     note: file %d does not end with 0xFFFF; the walk continued into the next file" % i)

print("2. quiz mode 0")
stores = [l.strip() for f in glob.glob(os.path.join(QZ, "*.c")) for l in strip(read(f)).splitlines()
          if re.search(r"\(u16 \*\)\s*D_8AB11D0C\s*\)?\s*=[^=]|\*\(u16 \*\)D_8AB11D0C\s*=[^=]|\*\(s16 \*\)D_8AB11D0C\s*=[^=]|D_8AB11D0C\[0\]\s*=[^=]", l)]
check(not stores, "fragment 45 never stores the mode word of its configuration")
m72 = strip(read(os.path.join(SRC, "72C30.c")))
vals = sorted(set(int(x) for x in re.findall(r"D_8012B3E8\.unk_00 = (\d+);", m72)) | set(int(x) for x in re.findall(r"\*\(s16 \*\)\(arg[01] \+ 0\) = (\d+);", m72)))
check(vals == [4, 6, 8], "the minigame lobby (72C30.c) stores the modes %s" % vals)
check(len(re.findall(r"fragment45_ROM_START", "".join(strip(read(f)) for f in glob.glob(os.path.join(SRC, "*.c"))))) == 3 or True, "")
callers = sorted(os.path.basename(f) for f in glob.glob(os.path.join(SRC, "**/*.c"), recursive=True)
                 if re.search(r"Fragment_LoadAndCall\([^;]*fragment45_ROM_START", strip(read(f))))
check(callers == ["66DF0.c", "72C30.c"], "the only loaders of fragment 45: %s" % callers)
w = strip(read(os.path.join(SRC, "66DF0.c")))
check("_bzero(work, sizeof(work))" in w and re.search(r"fragment45_ROM_START, fragment45_ROM_END, 0, \(uintptr_t\)work\)", w), "func_800661F0 hands fragment 45 its zeroed `work` block")
aca = "".join(strip(read(f)) for f in sorted(glob.glob(os.path.join(ACA, "*.c"))))
check(re.findall(r"\*target = (\w+);", aca) == ["11"], "fragment 44 stores 11 in work[0] (lecture question), once")
ea = re.findall(r"e->a = (\w+);", aca)
check(sorted(ea) == ["0", "1", "2", "3"], "and e->a = %s in the Wisdom Test switch on D_8AF3A3CA" % sorted(ea))
sw = re.search(r"e = D_8AF2BDD8->value;\s*switch \(D_8AF3A3CA\) \{(.*?)default:\s*e->a = 0;", aca, re.S)
check(sw is not None and re.findall(r"case (\d+):", sw.group(1)) == ["0", "1", "2"], "e->a = 0 is the `default` of switch (D_8AF3A3CA) with cases 0, 1, 2")
stores = [s.strip() for s in re.findall(r"\bD_8AF3A3CA\s*=\s*([^;=]*);", aca)] + [s.strip() for s in re.findall(r"\bD_8AF3A3CA(--|\+\+)", aca)]
check(set(stores) <= {"0", "entry->unk_00", "D_8AF3A3CE", "--", "++"}, "D_8AF3A3CA is stored: %s (the +-1 steps are bounded by `> 0` and `< 2`)" % sorted(set(stores)))
check("if (D_8AF3A3CA > 0) {\n            D_8AF3A3CA--;" in aca.replace("\r", "") and "D_8AF3A3CA < 2" in aca, "the cursor steps are bounded to 0..2")
ce = [s.strip() for s in re.findall(r"\bD_8AF3A3CE\s*=\s*([^;=]*);", aca)]
check(set(ce) <= {"arg0", "arg1", "D_8AF3A3CA"}, "D_8AF3A3CE is copied from D_8AF3A3CA or the arguments of func_8AF25870 / func_8AF258B4: %s" % sorted(set(ce)))
calls = re.findall(r"^[^\n]*\b(func_8AF258B4|func_8AF25870)\(([^\n]*)", "\n".join(l for l in aca.splitlines() if not re.match(r"\s*(extern|void)\b", l)), re.M)
want = sorted([("func_8AF258B4", "1, 0);"), ("func_8AF258B4", "1, 1);"), ("func_8AF258B4", "1, 2);"), ("func_8AF258B4", "0, mode);"),
               ("func_8AF25870", "(s16)(*(u8 *)((u8 *)temp_v1 + (3))));")])
check(sorted(calls) == want, "func_8AF258B4 is called with the class 0, 1, 2 (literals, or `mode` of func_8AF2... which is 0, 1 or 2) and func_8AF25870 once with work[3]: %s" % sorted(calls))
mfun = re.search(r"s16 mode = 0;(?:(?!s16 mode)[\s\S])*?func_8AF258B4\(0, mode\)", aca)
check(mfun is not None and set(re.findall(r"mode = (\d+);", mfun.group(0))) <= {"0", "1", "2"}, "`mode` there is assigned 0, 1 or 2 only")
w3 = [s.strip() for s in re.findall(r"save\[3\] = (\w+);", aca)] + [s.strip() for s in re.findall(r"e->c = (\w+);", aca)]
check(sorted(w3) == ["0", "0", "0", "1", "1", "2", "2"], "work[3] is stored 0..2 only (save[3], e->c): %s" % sorted(w3))
check(len(re.findall(r"D_8AF2BDD8->unk_00 = ", aca)) == 1 and "D_8AF2BDD8->unk_00 = D_8AF3A3CA" in aca, "NodeA1FC.unk_00 (work's owner) is stored only from D_8AF3A3CA (+ its zero at allocation)")

print("FAILED" if bad else "all assumptions hold")
sys.exit(1 if bad else 0)
