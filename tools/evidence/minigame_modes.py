#!/usr/bin/env python3 -I
"""Proves that the debug sub-mode of four mini-games is never entered.

Usage: tools/evidence/minigame_modes.py

Togepi (fragment 55), Chansey (56), Pichu (54) and Scyther (53) each run one state variable (the stage's "mode") in a
loop: `mode = step(mode)`. The step function's switch has a case that draws and runs a Japanese debug screen (map
selection "マップ:", player counts) for one number that no game code ever assigns:

  togepi  gStage55MainState.mode == 9   func_86707E2C (draw), func_86709130 (step)
  chansey D_8682F2A8 == 8               func_86802EE8 (draw), func_8680686C (step)
  pichu   *(s32 *)(&D_86606788 + 4) == 9  func_86603108 (draw), func_86605098 (step)
  scyther D_8650C5E0+0xC / D_8650C5EC == 10  func_865064B0 (draw), func_86508C2C (step)
  furret  control scheme +0x54 is only ever stored 2: func_86205724 / func_8620572C (empty stubs of schemes 3 and 0/1)

The script lists every assignment to each mode variable in game/src (literal ones with their value, and the non-literal
ones for the reader: they are the step function's own return value, which is its mode variable) and checks the debug
number is not among the literals. The variables are file-static state of one fragment each (only that fragment's
files name them, besides the port's bot_state.c which only reads them and the generated symbol tables).
"""
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
FRAG = os.path.join(ROOT, "game/src/fragments")

GAMES = [
    ("togepi", "togepi_game", r"gStage55MainState\s*\.\s*mode", 9),
    ("chansey", "chansey_game", r"\bD_8682F2A8", 8),
    ("pichu", "pichu_game", r"\*\s*\(\s*s32\s*\*\s*\)\s*\(\s*(?:\(u8 \*\)\s*)?&\s*D_86606788\s*\+\s*(?:4|0x4)\s*\)", 9),
    ("scyther", "scyther_game", r"(?:\bD_8650C5EC|\*\s*\(\s*s32\s*\*\s*\)\s*\(\s*\(u8 \*\)\s*&\s*D_8650C5E0\s*\+\s*(?:0xC|12)\s*\))", 10),
]


def furret():
    """Furret's Frolic reads its control scheme at D_8620E198 + 0x54 (0..3 in func_86206EF8 and func_862070B0). Every
    store to it in the fragment is listed: only the start-up sets it, to 2, so the schemes 0, 1 and 3 (whose calls are
    func_8620572C and func_86205724, two empty stubs) never occur."""
    pat = re.compile(r"D_8620E198\s*\+\s*(?:0x54|84)\s*\)\s*=\s*([^;=][^;]*);")
    vals = []
    for f in sorted(glob.glob(os.path.join(FRAG, "furret_game", "*.c"))):
        for i, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
            for m in pat.finditer(l):
                vals.append((os.path.basename(f), i, m.group(1).strip()))
    print("furret: stores to control scheme (D_8620E198 + 0x54):", vals)
    return [v[2] for v in vals] == ["2"]


def main():
    ok = furret()
    if not ok:
        print("   !! furret: a store other than 2")
    for name, d, var, debug in GAMES:
        pat = re.compile(r"(" + var + r")\s*=\s*([^;=][^;]*);")
        lits, other = {}, []
        for f in sorted(glob.glob(os.path.join(FRAG, d, "*.c"))):
            for i, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
                code = re.sub(r"//.*|/\*.*?\*/", "", l)
                for m in pat.finditer(code):
                    rhs = m.group(2).strip()
                    if re.fullmatch(r"0[xX][0-9a-fA-F]+|\d+", rhs):
                        lits.setdefault(int(rhs, 0), []).append("%s:%d" % (os.path.basename(f), i))
                    else:
                        other.append("%s:%d  = %s" % (os.path.basename(f), i, rhs[:60]))
        print("%s: modes assigned %s" % (name, sorted(lits)))
        for o in other:
            print("     non-literal:", o)
        if debug in lits:
            print("   !! the debug mode %d IS assigned at %s" % (debug, lits[debug]))
            ok = False
        else:
            print("   debug mode %d is assigned nowhere" % debug)
    print("\nALL DEAD" if ok else "\nA DEBUG MODE HAS A PRODUCER")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
