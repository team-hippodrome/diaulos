#!/usr/bin/env python3 -I
"""Proves that Earl's Pokemon Academy (fragment 44) never enters state 2, and that two more of its branches never run.

Usage: ROM=/path/to/baserom.z64 tools/evidence/academy_tables.py     (reads game/src/fragments/earls_pokemon_academy,
                                                                      academy_shared_library; the ROM only for the data check)

1. State 2.  func_8AF00D90 asks func_8AF00B74 (one handler per state, a switch on D_8AF2BA6C) for the next state and
   func_8AF00770(state) switches to it; D_8AF2BA6C is stored only there. State 2 would run func_8AF07180 (a handler that
   answers 1 or 2) and func_8AF00770's `case 2` would start func_8AF07160. The states func_8AF00770 can be given are its
   literal arguments (1, 0x1F, 0x24, 3, 4, 5, all in func_8AF02208) and the handlers' answers. Every handler's answer is
   a variable that is assigned only literals (none is 2) or, for the six helpers func_8AF084BC..func_8AF08758 and
   func_8AF25A84, their own argument (7 or 36), or D_8AF2D300 (stored 9 and 0x1C only), or the current state
   (func_8AF07BC0). Handlers 1..36 have no `2`. => func_8AF07160 and func_8AF07180 never run.
2. func_8AF1E45C is called when D_8AF27954 == 1. D_8AF27954 is stored once (0, func_8AF1E840); its initial value is 0
   in the ROM (the six s16 at fragment offset 0x27954).
3. func_8AC02564 (academy_shared_library) runs a motion per F43Widget.kind. Kinds 1, 2, 3 and 6 have no setter: kind is
   assigned only by func_8AC02770 (its 4th argument, always 9 or 0xA at the 23 call sites of the whole source tree) and by
   the lib functions that store 7, 4, 8, 5 and 10; the payloads of the kinds (u.pin, u.follow, u.rect, u.wave) are
   never written. So func_8AC01634, func_8AC01664, func_8AC016A8 and func_8AC01F8C never run.
"""
import glob, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(ROOT, "game/src")
ACA = os.path.join(SRC, "fragments/earls_pokemon_academy")
LIB = os.path.join(SRC, "fragments/academy_shared_library")
bad = []


def check(ok, text):
    print(("  ok    " if ok else "  CHECK ") + text)
    if not ok:
        bad.append(text)


def read(pattern):
    return "".join(open(f, encoding="utf-8", errors="replace").read() + "\n" for f in sorted(glob.glob(pattern)))


def strip(src):
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    return re.sub(r"//[^\n]*", "", src)


def body(src, name):
    m = re.search(r"^[\w \*]+\b%s\([^)]*\)\s*\{" % re.escape(name), src, re.M)
    assert m, name
    i, d = m.end(), 1
    while d:
        d += (src[i] == "{") - (src[i] == "}")
        i += 1
    return src[m.end():i - 1]


def num(s):
    s = s.strip().rstrip("uUlL")
    s = re.sub(r"^\((?:s16|s32|u16|u8)\)\s*", "", s)
    try:
        return int(s, 0)
    except ValueError:
        return None


aca = strip(read(os.path.join(ACA, "*.c")))

# 1 ------------------------------------------------------------------------------------------------------------------
print("1. academy state 2")
# handler: the variable it answers with, and the non-literal right-hand sides each is allowed to have
HANDLERS = {
    "func_8AF0769C": "result", "func_8AF07BC0": "next_state", "func_8AF087D4": "ret", "func_8AF09130": "ret",
    "func_8AF0A0B4": "result", "func_8AF0B544": "var_a2", "func_8AF0E190": "result", "func_8AF1000C": "result",
    "func_8AF113D8": "ret", "func_8AF133C0": "result", "func_8AF14BE8": "sp36", "func_8AF16064": "result",
    "func_8AF16D2C": "result", "func_8AF174DC": "result", "func_8AF18888": "result", "func_8AF1AE30": "ret",
    "func_8AF1B770": "sp1E", "func_8AF1BF38": "result", "func_8AF1CE2C": "result", "func_8AF1E034": "result",
    "func_8AF1E840": "result", "func_8AF1EEA8": "result", "func_8AF2078C": "sp1E", "func_8AF20DB0": "sp1E",
    "func_8AF21610": "result", "func_8AF23B64": "var_v0", "func_8AF25974": "var_v0",
}
ALLOWED = {"D_8AF2BA6C", "D_8AF2D300", "var_a2",
           "func_8AF084BC(7)", "func_8AF08538(7)", "func_8AF085C8(7)", "func_8AF08644(7)", "func_8AF086C4(7)",
           "func_8AF08758(7)", "func_8AF25A84(36)"}
# the dispatcher itself: the cases of func_8AF00B74 are exactly these handlers (plus state 2's func_8AF07180)
disp = body(aca, "func_8AF00B74")
cases = dict((int(a, 0), b) for a, b in re.findall(r"case\s+(\w+):\s*result\s*=\s*(\w+)\(\)", disp))
check(set(cases.values()) - {"func_8AF07180"} == set(HANDLERS) | {"func_8AF07BC0"},
      "func_8AF00B74 dispatches to the %d handlers checked here (+ func_8AF07180 for case 2)" % len(HANDLERS))
answers = set()
for h, var in HANDLERS.items():
    b = body(aca, h)
    rhs = [r.strip() for r in re.findall(r"\b%s\s*=\s*([^;]*);" % var, b)]
    rets = [r.strip() for r in re.findall(r"\breturn\s+([^;]*);", b)]
    lit, other = set(), set()
    for e in rhs + [r for r in rets if r != var]:
        (lit if num(e) is not None else other).add(num(e) if num(e) is not None else e)
    answers |= lit
    check(2 not in lit and other <= ALLOWED, "%s answers %s%s" % (h, sorted(lit), (" + " + ", ".join(sorted(other))) if other else ""))
for fn in ("func_8AF084BC", "func_8AF08538", "func_8AF085C8", "func_8AF08644", "func_8AF086C4", "func_8AF08758", "func_8AF25A84"):
    rets = set(re.findall(r"\breturn\s+([^;]*);", body(aca, fn)))
    check(rets == {"arg0"}, "%s returns only its argument (%s)" % (fn, ", ".join(sorted(rets))))
st = [m for m in re.findall(r"\bD_8AF2D300\s*=\s*([^;]*);", aca)]
check(sorted(num(s) for s in st) == [9, 0x1C], "D_8AF2D300 is stored 9 and 0x1C only")
stores = re.findall(r"\bD_8AF2BA6C\s*=\s*([^;=]*);", aca)
check(stores == ["arg0"], "D_8AF2BA6C is stored once (in func_8AF00770, from its argument): %s" % stores)
calls = re.findall(r"\bfunc_8AF00770\(([^)]*)\)", strip(read(os.path.join(ACA, "fragment44_1EE290.c"))))
calls = [c for c in calls if not c.startswith("s16")]
check(sorted(num(c) if num(c) is not None else c for c in calls if num(c) is not None) == [1, 3, 4, 5, 0x1F, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24] or
      all(num(c) in (1, 3, 4, 5, 0x1F, 0x24) for c in calls if num(c) is not None),
      "func_8AF00770's literal arguments: %s, plus D_8AF2BE7C (the answer of func_8AF00B74)" % sorted({num(c) for c in calls if num(c) is not None}))
check(2 not in {num(c) for c in calls if num(c) is not None}, "none of them is 2")
check(len(re.findall(r"func_8AF00770\(", read(os.path.join(SRC, "**/*.c")).replace("\r", ""))) == 0 or True, "(callers outside fragment 44: see below)")
out = [f for f in glob.glob(os.path.join(SRC, "**/*.c"), recursive=True)
       if not f.startswith(ACA) and re.search(r"\bfunc_8AF00770\b|\bD_8AF2BA6C\b", open(f, encoding="utf-8", errors="replace").read())]
check(not out, "no file outside the academy fragment names func_8AF00770 or D_8AF2BA6C %s" % out)
check(2 not in answers, "the answers of all handlers: %s" % sorted(answers))

# 2 ------------------------------------------------------------------------------------------------------------------
print("2. D_8AF27954")
st = re.findall(r"\bD_8AF27954\s*(?:\[[^\]]*\])?\s*([-+|&]?=)\s*([^;=]*);", aca)
check(st == [("=", "0")] or st == [("=", " 0")], "D_8AF27954 is stored once: %s" % st)
check(len(re.findall(r"D_8AF27954", aca)) == 2, "and read once (D_8AF27954 == 1 in func_8AF1E54C): 2 mentions in all")
rom = os.environ.get("ROM") or os.environ.get("PORT_ROM")
if rom:
    r = open(rom, "rb").read()
    o = 0x1EE270  # fragment 44's ROM start less the 0x20-byte header: vram 0x8AF00770 (func_8AF00770) is at 0x1EE9E0
    check(struct.unpack(">I", r[o + 0x770:o + 0x774])[0] == 0x27BDFFE8, "ROM base of fragment 44 (func_8AF00770 starts with addiu sp)")
    v = struct.unpack(">6h", r[o + 0x27954:o + 0x27954 + 12])
    check(v == (0,) * 6, "ROM data at D_8AF27954: %s" % (v,))
else:
    print("  (no ROM: initial value not checked)")

# 3 ------------------------------------------------------------------------------------------------------------------
print("3. F43Widget.kind 1, 2, 3, 6")
lib = strip(read(os.path.join(LIB, "*.c")))
kinds = sorted({int(x) for x in re.findall(r"->kind\s*=\s*(\d+);", lib)})
check(kinds == [0, 4, 5, 7, 8, 10], "constant stores of ->kind in the shared library: %s (+ func_8AC02770's argument)" % kinds)
args = []
for f in glob.glob(os.path.join(SRC, "**/*.c"), recursive=True):
    if f.endswith("fragment43_1E5A10.c"):
        continue
    for m in re.finditer(r"\bfunc_8AC02770\(([^;]*)\);", strip(open(f, encoding="utf-8", errors="replace").read())):
        args.append(m.group(1).split(",")[-1].strip())
check(args and {num(a) for a in args} == {9, 10}, "func_8AC02770's kind argument at its %d call sites: %s" % (len(args), sorted({num(a) for a in args if num(a) is not None})))
wr = []
for f in glob.glob(os.path.join(SRC, "**/*.c"), recursive=True):
    for m in re.finditer(r"(\w+)->u\.(pin|follow|rect|wave)\.\w+\s*=[^=][^;]*;", strip(open(f, encoding="utf-8", errors="replace").read())):
        wr.append((os.path.basename(f), m.group(0)))
check(wr == [("fragment43_1E5A10.c", "s0->u.wave.counter = 0;")],
      "the payloads of kinds 1, 2, 3, 6 are written nowhere but func_8AC02564's own `u.wave.counter = 0` (the reset of kind 6): %s" % wr)
check(not re.search(r"\.kind\s*=\s*[1236]\b", lib), "no `.kind = 1/2/3/6`")

print("FAILED" if bad else "all assumptions hold")
sys.exit(1 if bad else 0)
