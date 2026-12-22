"""Helpers for the source-level "this never runs" proofs of tools/evidence/ (import after putting this directory on sys.path).

 - Src: game/src (+ host code in src/port outside generated/) with comments removed; refs(name) lists every use of an
   identifier with the function it sits in; callers(name) the functions that name it.
 - rom_hits(name): 32-bit big-endian words of the ROM and of every Yay0 blob (depth 2) equal to the function's N64 address
   (a ROM table slot / callback), from the lifted function list.
 - Check: the usual ok / CHECK printing and the non-zero exit.
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import reachability as R


class Check:
    def __init__(self):
        self.bad = []

    def __call__(self, ok, text):
        print(("  ok    " if ok else "  CHECK ") + text)
        if not ok:
            self.bad.append(text)

    def finish(self):
        print("FAILED" if self.bad else "all assumptions hold")
        sys.exit(1 if self.bad else 0)


def strip_comments(t):
    t = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), t, flags=re.S)
    return re.sub(r"//[^\n]*", "", t)


_FUNC = re.compile(r"^(?!(?:extern|typedef|static\s+const|const|struct\s+\w+\s*\{|enum|union)\b)[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*\(")


class Src:
    def __init__(self, with_host=True):
        self.files = {}
        roots = [("game/src", None)]
        if with_host:
            roots.append(("src/port", "generated"))
        for sub, skip in roots:
            for dp, dn, fn in os.walk(os.path.join(ROOT, sub)):
                if skip and skip in dp.split(os.sep):
                    continue
                for f in fn:
                    if f.endswith((".c", ".h", ".cpp", ".s", ".S")):
                        p = os.path.join(dp, f)
                        self.files[os.path.relpath(p, ROOT)] = strip_comments(open(p, encoding="utf-8", errors="replace").read()).split("\n")

    def func_at(self, rel, i):
        lines = self.files[rel]
        for j in range(i, -1, -1):
            l = lines[j]
            if l and not l[0].isspace() and (";" not in l or "{" in l):
                m = _FUNC.match(l)
                if m:
                    return m.group(1)
        return None

    def refs(self, name):
        """[(file, line number, text, enclosing function)] of every whole-word use outside comments"""
        rx = re.compile(r"\b%s\b" % re.escape(name))
        out = []
        for rel, lines in self.files.items():
            for i, l in enumerate(lines):
                if rx.search(l):
                    out.append((rel, i + 1, l.strip(), self.func_at(rel, i)))
        return out

    def uses(self, name):
        """refs without the definition and the declarations (a line that is a prototype or `extern`)"""
        res = []
        for r in self.refs(name):
            t = r[2]
            if t.startswith("#pragma GLOBAL_ASM"):
                continue
            if re.match(r"(extern\b|(?!return\b|else\b|do\b|case\b)[\w\*]+[\s\*]+%s\s*\([^)]*\)\s*;)" % re.escape(name), t):
                continue
            if r[3] == name and re.match(r"[\w\s\*]*\b%s\s*\(" % re.escape(name), t):
                continue
            res.append(r)
        return res


_rom_cache = {}


def rom_words():
    if "w" not in _rom_cache:
        path = os.environ.get("ROM") or os.environ.get("PORT_ROM")
        if not path:
            sys.exit("set ROM (or PORT_ROM) to the US baserom.z64")
        rom = open(path, "rb").read()
        bufs = [rom] + [d for _, d in R.blobs_of(rom)]
        _rom_cache["w"] = bufs
        _rom_cache["rom"] = rom
    return _rom_cache["w"]


def func_addr(name):
    if "f" not in _rom_cache:
        _, _, funcs, _ = R.load_lift(os.path.join(ROOT, "src/port/generated"))
        _rom_cache["f"] = {n: a for a, n in funcs}
    return _rom_cache["f"].get(name)


def rom_hits(name):
    """number of 32-bit words in the ROM and its Yay0 blobs that equal the function's address (4-aligned)"""
    a = func_addr(name)
    if a is None:
        return None
    pat = a.to_bytes(4, "big")
    n = 0
    for b in rom_words():
        i = b.find(pat)
        while i >= 0:
            if i % 4 == 0:
                n += 1
            i = b.find(pat, i + 1)
    return n


def call_args(src_text_lines, name):
    """[(line number, [argument strings])] of every call `name(...)` in a comment-free source (arguments split at top-level commas)"""
    text = "\n".join(src_text_lines)
    out = []
    for m in re.finditer(r"\b%s\s*\(" % re.escape(name), text):
        i = m.end()
        depth, args, cur = 1, [], ""
        while i < len(text) and depth:
            c = text[i]
            if c in "([{":
                depth += 1
            elif c in ")]}":
                depth -= 1
                if depth == 0:
                    break
            if c == "," and depth == 1:
                args.append(cur.strip())
                cur = ""
            else:
                cur += c
            i += 1
        args.append(cur.strip())
        out.append((text.count("\n", 0, m.start()) + 1, args))
    return out
