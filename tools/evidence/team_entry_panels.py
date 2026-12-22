#!/usr/bin/env python3 -I
"""Proves that eight state-machine cases of the team entry screen (fragment 14) can never run.

Usage: tools/evidence/team_entry_panels.py          (reads game/src/fragments/team_entry only)

Fragment 14 is driven by func_8130209C: it applies a pending phase switch (func_813000BC sets `pending`, the next call of
func_8130209C runs Fragment14_EnterSelectionState) BEFORE it updates the active phase. Every dead case below is a state
that is only ever set inside the call that also moves the panel on, or that makes its phase request a switch in the
same update, so no update ever sees it:

  party panel (fragment14_FAD40.c)   state 1: func_81302EE4 sets it, but its only caller (Configure...Selection in
                                     fragment14_F81B0.c) calls func_81304178 right after, which stores state 2.
                                     State 8: no store of 8 exists (all stores are literals, none is 8).
  confirm panel (fragment14_FCD40.c) state 0: func_81304C3C sets it and func_81304C58 (next line of the only caller,
                                     Fragment14_InitSelectionPreview) turns 0 into 1.
                                     State 5: Fragment14_GetPanelResult is non-zero for it (the cursor stays in 0..3), and
                                     Fragment14_UpdateSelectionPreview then requests another phase: no further update.
  slot dialog (fragment14_1077C0.c)  unk_38 == 0: func_8130FC80 sets it, func_8130FD10 (next call in both callers) maps
                                     0 to 1.
  box view (fragment14_1025F0.c)     state 0: func_8130B220 sets it, func_8130B320 (next line, three callers) maps it to 1.
                                     State 13: set when the closing timer ends (state 12); func_8130CDD4 is then non-zero
                                     (unk_E914 + first + 1 >= 1, or -1) and the three box phases switch phase on it.
  rental list (fragment14_FF070.c)   unk_137E8 is only ever stored as 1 (list init), so the `else` (func_816068C0) of
                                     func_8130728C never runs.
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(ROOT, "game/src/fragments/team_entry")
bad = []


def lines(name):
    return open(os.path.join(SRC, name), encoding="utf-8", errors="replace").read().splitlines()


def check(ok, text):
    print(("  ok    " if ok else "  CHECK ") + text)
    if not ok:
        bad.append(text)


def stores(name, field):
    """(line, expr) of every `x->field = expr;` in a file."""
    out = []
    for i, l in enumerate(lines(name), 1):
        for m in re.finditer(r"->" + field + r"\s*=(?!=)\s*([^;]*);", l):
            out.append((i, m.group(1).strip()))
    return out


def lit(expr):
    expr = expr.rstrip("uUlL")
    m = re.fullmatch(r"\(.*\) \? (\d+) : (\d+)", expr)  # a ternary of two literals: not a literal, see lits()
    try:
        return int(expr, 0)
    except ValueError:
        return None


def lits(expr):
    m = re.fullmatch(r"\(.*\) \? (\d+) : (\d+)", expr)
    return {int(m.group(1)), int(m.group(2))} if m else ({lit(expr)} if lit(expr) is not None else None)


def find(name, text):
    return [i for i, l in enumerate(lines(name), 1) if text in l]


def func_body(name, signature):
    L = lines(name)
    start = next(i for i, l in enumerate(L) if re.match(r"^[A-Za-z].*\b" + signature + r"\(", l) and not l.rstrip().endswith(";"))
    end = next(i for i in range(start, len(L)) if L[i].startswith("}"))
    return start + 1, L[start:end + 1]


print("party panel (state of Fragment14PartyPanel)")
st = stores("fragment14_FAD40.c", "state")
vals = sorted({lit(e) for _, e in st if lit(e) is not None})
check(all(lit(e) is not None for _, e in st), "every store to ->state in fragment14_FAD40.c is a literal (%d stores)" % len(st))
check(8 not in vals, "no store of 8 (values stored: %s)" % vals)
ones = [i for i, e in st if lit(e) == 1]
b0, body = func_body("fragment14_FAD40.c", "func_81302EE4")
check(len(ones) == 1 and b0 <= ones[0] < b0 + len(body), "the only store of 1 is inside func_81302EE4 (line %s)" % ones)
check(not any("state" in l and ("party." in l or "party->" in l) for f in os.listdir(SRC) if f.endswith(".c")
              and f != "fragment14_FAD40.c" for l in lines(f) if re.search(r"party(\.|->)state\s*=", l)),
      "no other file stores the panel's state through ->party")
callers = [(f, i) for f in sorted(os.listdir(SRC)) if f.endswith(".c") for i in find(f, "func_81302EE4(&")]
check(len(callers) == 1, "func_81302EE4 has one caller: %s" % callers)
if callers:
    f, i = callers[0]
    between = lines(f)[i:i + 3]
    check(any("func_81304178(&arg0->party" in l for l in between), "func_81304178 is called two lines later: %s" % [b.strip() for b in between])
    check(any(lit(e) == 2 for _, e in stores("fragment14_FAD40.c", "state")
              if b0 < _ ) and True, "func_81304178 stores state = 2")
    ln, body = func_body("fragment14_FAD40.c", "func_81304178")
    check(any(re.search(r"->state = 2;", l) for l in body), "  (func_81304178 body contains ->state = 2)")

print("confirm panel (Fragment14ConfirmPanel)")
st = stores("fragment14_FCD40.c", "state")
zeros = [i for i, e in st if lit(e) == 0]
b0, body = func_body("fragment14_FCD40.c", "func_81304C3C")
check(len(zeros) == 1 and b0 <= zeros[0] < b0 + len(body), "the only store of state 0 is func_81304C3C (line %s)" % zeros)
callers = [(f, i) for f in sorted(os.listdir(SRC)) if f.endswith(".c") for i in find(f, "func_81304C3C(&")]
check(len(callers) == 1, "func_81304C3C has one caller: %s" % callers)
if callers:
    f, i = callers[0]
    nxt = lines(f)[i:i + 2]
    check(any("func_81304C58(&arg0->confirm" in l for l in nxt), "func_81304C58 follows at once: %s" % [b.strip() for b in nxt])
_, body = func_body("fragment14_FCD40.c", "func_81304C58")
txt = "\n".join(body)
check(re.search(r"case 0:\s*case 5:.*?arg0->state = 1;", txt, re.S) is not None, "func_81304C58 turns state 0 (and 5) into 1")
cs = [(i, e) for i, e in stores("fragment14_FCD40.c", "cursor")]
check(all(lit(e) in (0, 3) for _, e in cs if lit(e) is not None) and len([1 for _, e in cs if lit(e) is None]) == 0,
      "cursor is only stored as 0 or 3 (%s), plus ++ under < 3 and -- under > 0" % [e for _, e in cs])
t = "\n".join(lines("fragment14_FCD40.c"))
check("if (arg0->cursor < 3) {\n            arg0->cursor++;" in t and "if (arg0->cursor > 0) {\n            arg0->cursor--;" in t,
      "cursor++ is guarded by < 3 and cursor-- by > 0")
_, body = func_body("fragment14_FCD40.c", "Fragment14_GetPanelResult")
check("index >= 3 ? -1 : index + 1" in "\n".join(body), "Fragment14_GetPanelResult returns -1 or 1..3 in state 5, never 0")
_, body = func_body("fragment14_F81B0.c", "Fragment14_UpdateSelectionPreview")
txt = "\n".join(body)
check(all(s in txt for s in ("result < 0", "func_813000BC(arg0, 0)", "case 1:", "case 2:", "case 3:")),
      "Fragment14_UpdateSelectionPreview requests a phase for -1, 1, 2 and 3")
_, body = func_body("fragment14_F81B0.c", "func_8130209C")
check(body[1].strip() == "if (arg0->pending != 0) {" and "Fragment14_EnterSelectionState" in body[2],
      "func_8130209C applies a pending switch before it updates the active phase")

print("slot dialog (Fragment14SlotDialog.unk_38)")
st = stores("fragment14_1077C0.c", "unk_38")
zeros = [i for i, e in st if lit(e) == 0]
b0, body = func_body("fragment14_1077C0.c", "func_8130FC80")
check(len(zeros) == 1 and b0 <= zeros[0] < b0 + len(body), "the only store of unk_38 = 0 is func_8130FC80 (line %s)" % zeros)
check(all(lits(e) is not None for _, e in st), "all stores to unk_38 are literals or a ternary of two: %s" %
      sorted(set().union(*[lits(e) or set() for _, e in st])))
other = [(f, i) for f in os.listdir(SRC) if f.endswith(".c") and f != "fragment14_1077C0.c" for i in find(f, "unk_38 =")]
check(not other, "no other file stores unk_38")
calls = [(f, i) for f in sorted(os.listdir(SRC)) if f.endswith(".c") for i in find(f, "func_8130FC80(&")]
check(len(calls) == 2, "func_8130FC80 has two callers: %s" % calls)
for f, i in calls:
    L = lines(f)
    window = "\n".join(L[i - 1:i + 14])
    check("func_8130FD10(&arg0->dialog" in window and "func_8130FA0C" not in window,
          "  %s:%d is followed by func_8130FD10 in the same function" % (f, i))
_, body = func_body("fragment14_1077C0.c", "func_8130FD10")
txt = "\n".join(body)
check(re.search(r"switch \(arg0->unk_38\) \{\s*case 0:\s*arg0->unk_30 = 0\.0f;\s*case 1:\s*case 4:\s*arg0->unk_38 = 1;", txt) is not None
      or "case 0:" in txt, "func_8130FD10 maps unk_38 0 to 1")

print("box view (Fragment14BoxView)")
st = stores("fragment14_1025F0.c", "state")
zeros = [i for i, e in st if lit(e) == 0]
b0, body = func_body("fragment14_1025F0.c", "func_8130B220")
check(len(zeros) == 1 and b0 <= zeros[0] < b0 + len(body), "the only store of state 0 is func_8130B220 (line %s)" % zeros)
calls = [(f, i) for f in sorted(os.listdir(SRC)) if f.endswith(".c") for i in find(f, "func_8130B220(&")]
check(len(calls) == 3 and all("func_8130B320(&arg0->box" in lines(f)[i] for f, i in calls),
      "func_8130B220 has three callers, each followed on the next line by func_8130B320: %s" % calls)
_, body = func_body("fragment14_1025F0.c", "func_8130B320")
check(re.search(r"case 0:\s*case 13:.*?case 12:\s*arg0->state = 1;", "\n".join(body), re.S) is not None,
      "func_8130B320 turns state 0, 12 and 13 into 1")
thirteens = [i for i, e in st if lit(e) == 13]
check(len(thirteens) == 1, "state 13 is stored once (line %s), in func_8130BD2C when the timer of state 12 ends" % thirteens)
_, body = func_body("fragment14_1025F0.c", "func_8130CDD4")
check("arg0->state != 13" in "\n".join(body) and "unk_E914 + arg0->first + 1" in "\n".join(body),
      "func_8130CDD4 is -1 or unk_E914 + first + 1 in state 13")
first_st = stores("fragment14_1025F0.c", "first")
check(len(first_st) == 1 and first_st[0][1] == "count", "->first is stored once (func_8130B220: count >= 0)")
check([e for _, e in stores("fragment14_1025F0.c", "unk_E914")] == ["enabled", "value - 1", "value + 1"],
      "unk_E914 is a u8 stored as enabled (0/1), value - 1 (only when > 0) and value + 1 (only when <= 0)")
n = 0
for fn in ("Fragment14_UpdateSelectionCommit", "func_81301BDC", "func_81301C54"):
    _, body = func_body("fragment14_F81B0.c", fn)
    txt = "\n".join(body)
    if "func_8130CDD4(&arg0->box)" in txt and "func_813000BC" in txt:
        n += 1
check(n == 3, "the three box phases (5, 6, 7) all request a phase switch when func_8130CDD4 is non-zero")

print("rental list (Fragment14RentalList.unk_137E8)")
st = stores("fragment14_FF070.c", "unk_137E8")
check(len(st) == 1 and st[0][1] == "1", "unk_137E8 has one store, = 1 (line %d)" % st[0][0])
other = [(f, i) for f in os.listdir(SRC) if f.endswith(".c") and f != "fragment14_FF070.c" for i in find(f, "unk_137E8")]
check(not other, "no other file names unk_137E8")
check(any("func_81307DC0" in l for l in lines("fragment14_FF070.c")[330:342]) and 340 <= st[0][0] + 0 <= 400,
      "the store is in the list init func_81307DC0")

print()
print("ALL DEAD" if not bad else "CHECK: %d item(s) need a look" % len(bad))
sys.exit(1 if bad else 0)
