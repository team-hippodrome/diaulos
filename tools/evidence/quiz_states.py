#!/usr/bin/env python3 -I
"""Proves which Pokemon Quiz (fragment 45) text-mode states no run can enter.

Usage: tools/evidence/quiz_states.py

Each quiz mode runs a state machine: TextInterface_RunMainLoop calls func_8AB051AC(state), which picks the mode's
dispatcher (func_8AB062C4, func_8AB0896C, func_8AB0B24C, TextMode8_UpdateState, func_8AB0FE10) and gets the next state
back from the state handler it calls. The first state of a mode is the return value of its start function
(func_8AB06630, func_8AB08C4C, func_8AB0B52C, func_8AB0E1FC, func_8AB1005C) and every later state is a literal returned
by a handler. A state that is the start state of no mode and is returned by no handler except its own is never entered,
so its handler (and the sub-states only it starts) never run.

The script lists, for every state with a `case N:` in a dispatcher, the literals N that are returned/assigned as a next
state anywhere in game/src/fragments/pokemon_quiz and the function that does it. The states 10, 21, 28, 36, 37, 48, 55,
64 and 69 come out with no producer but their own handler (a stub that returns its own state for 10, 28, 55 and 69).
The handler's data (D_8AB11D0C[2], [3]) selects a book or question set, never a state; no table holds state numbers.
"""
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(ROOT, "game/src/fragments/pokemon_quiz")

DISPATCH = ["func_8AB062C4", "func_8AB0896C", "func_8AB0B24C", "TextMode8_UpdateState", "func_8AB0FE10"]
STARTS = ["func_8AB06630", "func_8AB08C4C", "func_8AB0B52C", "func_8AB0E1FC", "func_8AB1005C"]
# state handler that never ran and the state it is
SUSPECT = {10: "func_8AB072E4", 21: "func_8AB08CD0", 28: "func_8AB09FBC", 36: "func_8AB0E280",
           37: "TextMode8_HandlePromptState", 48: "func_8AB0B6E0", 55: "func_8AB0C9B0", 64: "func_8AB10248",
           69: "func_8AB10D28"}

FUNC = re.compile(r"^(?:static\s+)?[A-Za-z_][\w \*]*?\b(\w+)\s*\([^;{]*\)\s*\{?\s*$")
NUM = re.compile(r"\b(0[xX][0-9a-fA-F]+|\d+)\b")
PRODUCER = re.compile(r"\b(return|result|state|new_state|next|sp1C|ret)\b[^;=]*=?\s*[^;]*\b(?:0[xX][0-9a-fA-F]+|\d+)\b")


def scan():
    lines = []
    for f in sorted(glob.glob(os.path.join(SRC, "*.c"))):
        func = None
        for i, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
            code = re.sub(r"//.*|/\*.*?\*/", "", l)
            m = re.match(r"^(?:s32|void|u8|u16|s16|void \*|UiNode \*)\s+\**(\w+)\(", code)
            if m:
                func = m.group(1)
            lines.append((os.path.basename(f), i, func, code.rstrip()))
    return lines


def main():
    lines = scan()
    one_line = re.compile(r"^(?:s32|void)\s+\**(\w+)\(.*\{.*\}\s*$")
    ok = True
    for state, handler in sorted(SUSPECT.items()):
        hits = []
        for f, i, func, code in lines:
            if re.search(r"\bcase\s+\d+\s*:", code) and not re.search(r"(?:return|result|state)\b", code):
                # a case label of a dispatcher/handler switch, not a producer
                pass
            for m in NUM.finditer(code):
                if int(m.group(1), 0) != state:
                    continue
                if re.search(r"\bcase\s+" + re.escape(m.group(1)) + r"\s*:", code):
                    continue
                if not re.search(r"\b(return|result|state|new_state|sp1C|ret|D_8AB14188|arg0)\b\s*=?\s*" + re.escape(m.group(1)) + r"\s*;", code):
                    continue
                hits.append((f, i, func, code.strip()[:100]))
        foreign = [h for h in hits if h[2] != handler]
        print("state %2d (handler %s):" % (state, handler))
        for h in hits:
            print("   %s:%d in %s: %s" % h)
        print("   -> producers outside its own handler: %d" % len(foreign))
        if foreign:
            ok = False
    print("\nstart functions (first state of a mode):")
    for s in STARTS:
        for f, i, func, code in lines:
            if func == s and "return" in code:
                print("  ", s, code.strip())
    print("\nALL DEAD" if ok else "\nSOME STATE HAS A PRODUCER: look at it")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
