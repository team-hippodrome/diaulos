#!/usr/bin/env python3 -I
"""Tiny RGBDS evaluator: enough of the language to compute WRAM/SRAM label addresses of a pret-style disassembly
without running its build.

Usage: rgbds_layout.py <repo> [--define NAME[=VALUE] ...] [--ram ram/wram.asm] [--ram ram/sram.asm]
Prints "LABEL SECTION OFFSET" lines (offset from the start of the label's SECTION) for every label in the RAM files.

Supported: INCLUDE (from includes.asm), MACRO/ENDM with \\1-\\9, \\@, _NARG, SHIFT, DEF x EQU/=/+=/-=/rb/rw, rsreset,
rsset, IF/ELIF/ELSE/ENDC, REPT/FOR/ENDR, SECTION [UNION], UNION/NEXTU/ENDU, ds/db/dw/dl, labels, {d:sym} interpolation.
Anything else is ignored (code, charmap, data directives in ROM sections we do not need).
"""
import os
import re
import sys

sys.setrecursionlimit(10000)


class Unresolved(Exception):
    pass


class Asm:
    def __init__(self, root, defines):
        self.root = root
        self.syms = dict(defines)
        self.macros = {}
        self.labels = {}  # name -> (section, offset)
        self.section_order = []
        self.section = None
        self.pc = 0
        self.union_stack = []  # [start, max_end]
        self.section_pc = {}   # SECTION UNION name -> max end
        self.unresolved = set()
        self.unique = 0
        self.last_global = ""

    # ---- expressions ----
    def interp(self, s):
        def rep(m):
            fmt, name = m.group(1), m.group(2)
            v = self.value(name)
            if fmt in ("d", None):
                return str(v)
            if fmt == "x":
                return "%x" % v
            if fmt == "X":
                return "%X" % v
            return str(v)
        prev = None
        while prev != s:
            prev = s
            s = re.sub(r"\{(?:([dxXbos]):)?([A-Za-z_][\w.]*)\}", rep, s)
        return s

    def value(self, name):
        if name in self.syms:
            v = self.syms[name]
            if isinstance(v, str):
                return self.eval(v)
            return v
        if name in self.labels:
            return self.labels[name][1]
        raise Unresolved(name)

    def eval(self, expr):
        e = self.interp(expr.strip())
        e = re.sub(r"\bDEF\s*\(\s*([\w.]+)\s*\)", lambda m: "1" if (m.group(1) in self.syms or m.group(1) in self.labels or m.group(1) in self.macros) else "0", e, flags=re.I)
        e = re.sub(r"\bSTRLEN\s*\(\s*\"([^\"]*)\"\s*\)", lambda m: str(len(m.group(1))), e)
        e = re.sub(r"\bHIGH\s*\(", "_high(", e)
        e = re.sub(r"\bLOW\s*\(", "_low(", e)
        e = re.sub(r"\$([0-9A-Fa-f_]+)", lambda m: str(int(m.group(1).replace("_", ""), 16)), e)
        e = re.sub(r"%([01_]+)", lambda m: str(int(m.group(1).replace("_", ""), 2)), e)
        e = re.sub(r"(?<![\w.])([0-9][0-9_]*)(?![\w.])", lambda m: str(int(m.group(1).replace("_", ""), 10)), e)
        e = re.sub(r"&&", " and ", e)
        e = re.sub(r"\|\|", " or ", e)
        e = re.sub(r"!(?!=)", " not ", e)
        e = e.replace("/", "//")
        e = re.sub(r"\b_NARG\b", str(self.syms.get("_NARG", 0)), e)

        def name(m):
            n = m.group(0)
            if n in ("and", "or", "not", "_high", "_low"):
                return n
            return "(%d)" % self.value(n)
        e = re.sub(r"(?<![\w.])[A-Za-z_\.][\w.#@]*", name, e)
        try:
            return int(eval(e, {"_high": lambda x: (x >> 8) & 0xFF, "_low": lambda x: x & 0xFF}))
        except Unresolved:
            raise
        except Exception as ex:
            raise Unresolved("%s (%s)" % (expr, ex))

    # ---- lines ----
    def read(self, path):
        with open(os.path.join(self.root, path), encoding="utf-8", errors="replace") as f:
            return f.read().split("\n")

    @staticmethod
    def strip_comment(line):
        out, q = [], False
        for c in line:
            if c == '"':
                q = not q
            if c == ";" and not q:
                break
            out.append(c)
        return "".join(out).rstrip()

    def run_file(self, path):
        self.run(self.read(path))

    def run(self, lines):
        i = 0
        n = len(lines)
        cond = []  # (active, taken)
        while i < n:
            raw = self.strip_comment(lines[i])
            i += 1
            line = raw.strip()
            if not line:
                continue
            word = line.split(None, 1)[0].upper().rstrip(":")
            rest = line[len(line.split(None, 1)[0]):].strip()
            active = all(a for a, _ in cond)
            if word == "IF":
                if active:
                    try:
                        v = self.eval(rest)
                    except Unresolved:
                        v = 0
                    cond.append((bool(v), bool(v)))
                else:
                    cond.append((False, True))
                continue
            if word == "ELIF":
                a, taken = cond.pop()
                outer = all(x for x, _ in cond)
                if outer and not taken:
                    try:
                        v = bool(self.eval(rest))
                    except Unresolved:
                        v = False
                    cond.append((v, v))
                else:
                    cond.append((False, True))
                continue
            if word == "ELSE":
                a, taken = cond.pop()
                cond.append((not taken, True))
                continue
            if word == "ENDC":
                cond.pop()
                continue
            if not active:
                if word in ("MACRO", "MACRO?"):
                    i = self.skip_block(lines, i, ("ENDM",))
                elif word in ("REPT", "FOR"):
                    i = self.skip_block(lines, i, ("ENDR",), ("REPT", "FOR"))
                continue
            if word in ("MACRO", "MACRO?"):
                name = rest.strip()
                start = i
                i = self.skip_block(lines, i, ("ENDM",))
                self.macros[name] = lines[start:i - 1]
                continue
            # old-style "name: MACRO"
            m = re.match(r"^([\w]+):\s*MACRO\b", line, re.I)
            if m:
                start = i
                i = self.skip_block(lines, i, ("ENDM",))
                self.macros[m.group(1)] = lines[start:i - 1]
                continue
            if word in ("REPT", "FOR"):
                start = i
                i = self.skip_block(lines, i, ("ENDR",), ("REPT", "FOR"))
                body = lines[start:i - 1]
                try:
                    if word == "REPT":
                        count = self.eval(rest)
                    else:
                        parts = [p.strip() for p in self.split_args(rest)]
                        [self.eval(p) for p in parts[1:]]
                except Unresolved as e:
                    if self.section is not None:
                        raise
                    continue
                if word == "REPT":
                    count = self.eval(rest)
                    for _ in range(count):
                        self.run(body)
                else:
                    parts = [p.strip() for p in self.split_args(rest)]
                    var = parts[0]
                    vals = [self.eval(p) for p in parts[1:]]
                    if len(vals) == 1:
                        a, b, s = 0, vals[0], 1
                    elif len(vals) == 2:
                        a, b, s = vals[0], vals[1], 1
                    else:
                        a, b, s = vals
                    for v in range(a, b, s):
                        self.syms[var] = v
                        self.run([self.subst_var(l, var, v) for l in body])
                continue
            try:
                self.statement(line)
            except Unresolved as e:
                if self.section is not None:
                    raise
                self.unresolved.add(str(e))
            except (ValueError, ZeroDivisionError, KeyError, IndexError, TypeError, OverflowError) as e:
                if self.section is not None:
                    raise

    @staticmethod
    def subst_var(line, var, v):
        return line

    def skip_block(self, lines, i, ends, opens=()):
        depth = 1
        while i < len(lines):
            w = self.strip_comment(lines[i]).strip().split(None, 1)
            i += 1
            if not w:
                continue
            u = w[0].upper()
            if opens and u in opens:
                depth += 1
            if u in ends:
                depth -= 1
                if depth == 0:
                    return i
        return i

    @staticmethod
    def split_args(s):
        out, cur, depth, q = [], "", 0, False
        for c in s:
            if c == '"':
                q = not q
            if not q and c == "(":
                depth += 1
            if not q and c == ")":
                depth -= 1
            if c == "," and depth == 0 and not q:
                out.append(cur)
                cur = ""
            else:
                cur += c
        if cur.strip():
            out.append(cur)
        return [a.strip() for a in out]

    def define_label(self, name):
        if name.startswith("."):
            name = self.last_global + name
        else:
            self.last_global = name
        if self.section is not None:
            self.labels[name] = (self.section, self.pc)

    def advance(self, n):
        self.pc += n

    def expand_equs(self, line):
        for _ in range(5):
            new = re.sub(r"(?<![\w.])[A-Za-z_][\w]*", lambda m: self.syms[m.group(0)] if isinstance(self.syms.get(m.group(0)), str) else m.group(0), line)
            if new == line:
                break
            line = new
        return line

    def statement(self, line):
        line = self.interp_labels(line)
        if not re.match(r"^\s*(DEF|REDEF)\b", line, re.I):
            line = self.expand_equs(line)
        # labels
        m = re.match(r"^([A-Za-z_.][\w.#@]*)::?(.*)$", line)
        if m and not line.upper().startswith("DEF "):
            self.define_label(m.group(1))
            line = m.group(2).strip()
            if not line:
                return
        parts = line.split(None, 1)
        word = parts[0]
        rest = parts[1] if len(parts) > 1 else ""
        u = word.upper()
        if u == "INCLUDE":
            path = rest.strip().strip('"')
            if os.path.exists(os.path.join(self.root, path)):
                self.run_file(path)
            return
        if u == "DEF" or u == "REDEF":
            self.define(rest)
            return
        if u == "SECTION":
            m = re.match(r'(?:(UNION|FRAGMENT)\s+)?"([^"]*)"', rest, re.I)
            kind, name = (m.group(1) or "").upper(), m.group(2)
            self.close_section()
            self.section = name
            self.section_union = kind == "UNION"
            if name not in self.section_order:
                self.section_order.append(name)
            self.pc = 0
            return
        if u == "ENDSECTION":
            self.close_section()
            self.section = None
            return
        if u == "UNION":
            self.union_stack.append([self.pc, self.pc])
            return
        if u == "NEXTU":
            top = self.union_stack[-1]
            top[1] = max(top[1], self.pc)
            self.pc = top[0]
            return
        if u == "ENDU":
            top = self.union_stack.pop()
            self.pc = max(top[1], self.pc)
            return
        if u in ("DS",):
            args = self.split_args(rest)
            try:
                self.advance(self.eval(args[0]))
            except Unresolved as e:
                self.unresolved.add(str(e))
                raise
            return
        if u == "DB":
            self.advance(max(1, len(self.split_args(rest))) if rest else 1)
            return
        if u == "DW":
            self.advance(2 * (max(1, len(self.split_args(rest))) if rest else 1))
            return
        if u == "DL":
            self.advance(4)
            return
        if u == "RSRESET":
            self.syms["_RS"] = 0
            return
        if u == "RSSET":
            self.syms["_RS"] = self.eval(rest)
            return
        if u == "SHIFT":
            args = self.macro_args
            k = self.eval(rest) if rest else 1
            self.macro_args = args[k:]
            self.syms["_NARG"] = len(self.macro_args)
            return
        if u in ("ASSERT", "STATIC_ASSERT", "FAIL", "WARN", "PRINTLN", "PRINT", "OPT", "CHARMAP", "NEWCHARMAP",
                 "SETCHARMAP", "PUSHC", "POPC", "PURGE", "EXPORT", "LOAD", "ENDL", "ALIGN", "PUSHS", "POPS"):
            return
        if word in self.macros:
            self.call_macro(word, self.split_args(rest))
            return
        # unknown: instruction or data in ROM, ignore

    def interp_labels(self, line):
        # interpolate {d:n} in label position only when the symbol is known
        try:
            return self.interp(line)
        except Unresolved:
            return line

    def close_section(self):
        if self.section is not None:
            self.section_pc[self.section] = max(self.section_pc.get(self.section, 0), self.pc)

    def define(self, rest):
        m = re.match(r"^([\w.#@{}:]+)\s+(EQUS|EQU|RB|RW|=|\+=|-=|\*=|/=|<<=|>>=|\|=|&=)\s*(.*)$", rest, re.I)
        if not m:
            return
        name, op, expr = self.interp(m.group(1)), m.group(2).upper(), m.group(3)
        try:
            if op == "EQUS":
                self.syms[name] = expr.strip().strip('"')
                return
            if op in ("EQU", "="):
                self.syms[name] = self.eval(expr)
            elif op == "RB":
                self.syms[name] = self.syms.get("_RS", 0)
                self.syms["_RS"] = self.syms.get("_RS", 0) + (self.eval(expr) if expr.strip() else 1)
            elif op == "RW":
                self.syms[name] = self.syms.get("_RS", 0)
                self.syms["_RS"] = self.syms.get("_RS", 0) + 2 * (self.eval(expr) if expr.strip() else 1)
            else:
                cur = self.value(name)
                v = self.eval(expr)
                ops = {"+=": cur + v, "-=": cur - v, "*=": cur * v, "/=": cur // max(v, 1), "<<=": cur << v,
                       ">>=": cur >> v, "|=": cur | v, "&=": cur & v}
                self.syms[name] = ops[op]
        except Unresolved as e:
            self.unresolved.add("%s: %s" % (name, e))

    def call_macro(self, name, args):
        body = self.macros[name]
        saved_args = getattr(self, "macro_args", [])
        saved_narg = self.syms.get("_NARG", 0)
        self.unique += 1
        uniq = "_u%d" % self.unique
        self.macro_args = list(args)
        self.syms["_NARG"] = len(args)
        out = []
        for l in body:
            out.append(l)
        # run line by line so that SHIFT can change the argument list
        self.run_macro_body(out, uniq)
        self.macro_args = saved_args
        self.syms["_NARG"] = saved_narg

    def run_macro_body(self, body, uniq):
        def sub(l):
            l = l.replace("\\@", uniq)
            def rep(m):
                k = int(m.group(1))
                return self.macro_args[k - 1] if k - 1 < len(self.macro_args) else ""
            l = re.sub(r"\\([1-9])", rep, l)
            l = l.replace("_NARG", str(len(self.macro_args)))
            return l
        # Expand lazily: control flow needs the text with arguments substituted at the time each line runs.
        lines = list(body)
        expanded = [sub(l) for l in lines]
        if any(re.match(r"^\s*shift\b", self.strip_comment(l), re.I) for l in lines):
            # rare: process sequentially
            for l in lines:
                self.run([sub(l)])
        else:
            self.run(expanded)


def main(argv):
    root = argv[1]
    defines = {}
    rams = []
    i = 2
    while i < len(argv):
        if argv[i] == "--define":
            k, _, v = argv[i + 1].partition("=")
            defines[k] = int(v, 0) if v else 1
            i += 2
        elif argv[i] == "--ram":
            rams.append(argv[i + 1])
            i += 2
        else:
            i += 1
    defines.update({"__RGBDS_MAJOR__": 1, "__RGBDS_MINOR__": 0, "__RGBDS_PATCH__": 1})
    asm = Asm(root, defines)
    asm.run_file("includes.asm")
    for r in rams or ["ram.asm"]:
        asm.run_file(r)
    asm.close_section()
    for sec in asm.section_order:
        print("SECTION\t%s\t0x%04X" % (sec, asm.section_pc.get(sec, 0)))
    for name, (sec, off) in sorted(asm.labels.items(), key=lambda kv: (kv[1][0], kv[1][1])):
        print("%s\t%s\t0x%04X" % (name, sec, off))
    if asm.unresolved:
        sys.stderr.write("unresolved: %d\n" % len(asm.unresolved))
        for u in sorted(asm.unresolved)[:40]:
            sys.stderr.write("  %s\n" % u)


if __name__ == "__main__":
    main(sys.argv)
