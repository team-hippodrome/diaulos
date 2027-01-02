#!/usr/bin/env python3
"""Makes calls whose argument count disagrees with the callee's declaration compile, keeping the N64's behavior.

On the N64 (MIPS o32) extra arguments are simply ignored by the callee, so a call with too many arguments has the
extra ones removed (each removal is marked `/* PORT: extra argument dropped */`). A call with too few arguments passed
whatever the argument registers held, which C cannot express: the missing ones become PORT_MISSING_ARG (0, from
src/port/sdk/port_compat.h) so every such site can be found and audited against the disassembly.

Reads clang's diagnostics from build/syntax/*.log (tools/syntax_check.sh).
"""
import re, pathlib, collections
root = pathlib.Path(__file__).resolve().parent.parent
edits = collections.defaultdict(list)
for log in root.glob("build/syntax/*.log"):
    lines = log.read_text(errors="replace").splitlines()
    for li, l in enumerate(lines):
        # a call inside a macro expansion is reported at the macro's use: fix those by hand
        if any("expanded from macro" in x for x in lines[li + 1:li + 4] if "error:" not in x):
            continue
        m = re.match(r"(game/[^:]+):(\d+):(\d+): error: too (few|many) arguments to function call, (?:expected (\d+), have (\d+)|single argument)", l)
        if m:
            f, ln, col, kind = m.group(1), int(m.group(2)), int(m.group(3)), m.group(4)
            exp = int(m.group(5)) if m.group(5) else 1
            have = int(m.group(6)) if m.group(6) else 0
            edits[f].append((ln, col, kind, exp, have))
for f, es in edits.items():
    p = root / f
    L = p.read_text().split("\n")
    for ln, col, kind, exp, have in sorted(set(es), reverse=True):
        s = L[ln - 1]
        i = col - 1
        if kind == "few":
            assert s[i] == ")", (f, ln, s[i:i + 10])
            add = ", ".join(["PORT_MISSING_ARG"] * (exp - have))
            L[ln - 1] = s[:i] + (", " if have else "") + add + s[i:]
        else:
            # i is at the first extra argument; remove from the preceding comma to the call's closing paren
            j = s.rfind("(", 0, i) + 1 if exp == 0 else s.rfind(",", 0, i)
            depth = 0
            k = i
            while k < len(s):
                c = s[k]
                if c in "([{":
                    depth += 1
                elif c in ")]}":
                    if depth == 0:
                        break
                    depth -= 1
                k += 1
            assert j >= 0 and k < len(s), (f, ln)
            dropped = s[j:k] if exp == 0 else s[j + 1:k]
            L[ln - 1] = s[:j] + "/* PORT: extra argument dropped: " + dropped.strip().replace("*/", "* /") + " */" + s[k:]
    p.write_text("\n".join(L))
    print(f, len(es))
