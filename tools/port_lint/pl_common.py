"""port_lint helpers: compile-database handling, libclang AST helpers, a constant evaluator, the N64 (32-bit
big-endian) layout model of a host type, and the lifted-storage tables of src/port/generated/lift_data.c."""
import bisect
import json
import os
import pathlib
import re
import shlex
import subprocess

import clang.cindex as ci

K = ci.CursorKind
TK = ci.TypeKind

# ---------------------------------------------------------------------------------------------------------------
# compile database
# ---------------------------------------------------------------------------------------------------------------
DROP_PREFIXES = ('-finstrument-functions', '-fprofile', '-fcoverage', '-ffile-prefix-map', '-O', '-g', '-W',
                 '-fno-omit-frame-pointer', '-fno-optimize-sibling-calls', '-mno-global-merge', '-fPIC', '-MD', '-MMD',
                 '-fsanitize', '-fdebug-prefix-map', '-mllvm', '-pipe')
DROP_WITH_ARG = ('-o', '-MF', '-MT', '-MQ', '-arch', '-isysroot', '-target', '-x')

# warnings that are inputs to the scanner (everything else is silenced)
DIAG_FLAGS = ['-Wno-everything', '-Wpointer-to-int-cast', '-Wvoid-pointer-to-int-cast', '-Wint-to-pointer-cast',
              '-Wint-to-void-pointer-cast', '-Wshorten-64-to-32']


def system_flags():
    """-isysroot / builtin headers: the pip libclang ships no builtin headers of its own, take the system clang's."""
    flags = []
    try:
        sdk = subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True, timeout=20).stdout.strip()
        if sdk:
            flags += ['-isysroot', sdk]
    except Exception:
        pass
    try:
        res = subprocess.run(['clang', '-print-resource-dir'], capture_output=True, text=True, timeout=20).stdout.strip()
        if res and os.path.isdir(res + '/include'):
            flags += ['-isystem', res + '/include']
    except Exception:
        pass
    return flags


def detect_root(entries):
    """The checkout root the database was configured for: the directory above game/src of the first game TU."""
    for e in entries:
        f = e['file']
        i = f.find('/game/src/')
        if i > 0:
            return f[:i]
    return None


def load_db(build_dir, root_override=None, files_re=None):
    """Returns (root, [(abs source file, clang args)]) for every game TU (game/src, not libultra)."""
    p = pathlib.Path(build_dir) / 'compile_commands.json'
    entries = json.load(open(p))
    db_root = detect_root(entries)
    root = os.path.realpath(root_override) if root_override else db_root
    sysf = system_flags()
    out = []
    for e in entries:
        f = e['file']
        if db_root is None or not f.startswith(db_root + '/game/src/') or '/libultra/' in f:
            continue
        rel = f[len(db_root) + 1:]
        if files_re and not re.search(files_re, rel):
            continue
        toks = shlex.split(e['command']) if 'command' in e else list(e['arguments'])
        args, i = [], 1
        while i < len(toks):
            t = toks[i]
            if t in DROP_WITH_ARG:
                i += 2
                continue
            if t == '-c' or t == e['file'] or t.endswith('.c') and not t.startswith('-'):
                i += 1
                continue
            if t.startswith(DROP_PREFIXES):
                i += 1
                continue
            if t == '-include':
                args += [t, toks[i + 1]]
                i += 2
                continue
            args.append(t)
            i += 1
        if root != db_root:
            # scan another checkout with this database: its sources replace ours; include directories that only exist
            # in the database's checkout (submodules) stay where they are
            def remap(a):
                for pre in ('-I', '-include', '-isystem'):
                    if a.startswith(pre) and a[len(pre):].startswith(db_root):
                        np = root + a[len(pre) + len(db_root):]
                        if os.path.exists(np) and os.listdir(np) if os.path.isdir(np) else os.path.exists(np):
                            return pre + np
                        return a
                return a
            args = [remap(a) for a in args]
            f = root + f[len(db_root):]
        out.append((f, args + sysf + DIAG_FLAGS))
    return root, out


# ---------------------------------------------------------------------------------------------------------------
# AST helpers
# ---------------------------------------------------------------------------------------------------------------
WRAPPERS = (K.PAREN_EXPR, K.UNEXPOSED_EXPR)


def canon(t):
    return t.get_canonical()


def is_ptr(t):
    return canon(t).kind == TK.POINTER


def is_arr(t):
    return canon(t).kind in (TK.CONSTANTARRAY, TK.INCOMPLETEARRAY, TK.VARIABLEARRAY)


def is_ptrlike(t):
    return canon(t).kind in (TK.POINTER, TK.CONSTANTARRAY, TK.INCOMPLETEARRAY, TK.VARIABLEARRAY, TK.FUNCTIONPROTO,
                             TK.FUNCTIONNOPROTO)


INT_KINDS = {TK.CHAR_U, TK.UCHAR, TK.CHAR_S, TK.SCHAR, TK.USHORT, TK.SHORT, TK.UINT, TK.INT, TK.ULONG, TK.LONG,
             TK.ULONGLONG, TK.LONGLONG}


def is_int(t):
    return canon(t).kind in INT_KINDS


def pointee(t):
    c = canon(t)
    if c.kind == TK.POINTER:
        return canon(c.get_pointee())
    if c.kind in (TK.CONSTANTARRAY, TK.INCOMPLETEARRAY, TK.VARIABLEARRAY):
        return canon(c.element_type)
    return None


def tsize(t):
    """Host size in bytes, void/function/incomplete count as 1."""
    s = canon(t).get_size()
    return s if s > 0 else 1


def strip_impl(e):
    """Peel parentheses and implicit conversions (libclang shows those as UNEXPOSED_EXPR)."""
    while e.kind in WRAPPERS:
        ch = list(e.get_children())
        if len(ch) != 1:
            break
        e = ch[0]
    return e


def strip_casts(e):
    """Peel parentheses, implicit and explicit casts."""
    while e.kind in WRAPPERS or e.kind == K.CSTYLE_CAST_EXPR:
        ch = [c for c in e.get_children() if c.kind != K.TYPE_REF]
        if len(ch) != 1:
            break
        e = ch[-1]
    return e


def expr_children(e):
    return [c for c in e.get_children() if c.kind != K.TYPE_REF and c.kind != K.NAMESPACE_REF]


_tok_cache = {}


def tokens(e):
    return [t.spelling for t in e.get_tokens()]


def op_of(e):
    """Operator spelling of a BINARY_OPERATOR / UNARY_OPERATOR / COMPOUND_ASSIGNMENT_OPERATOR (libclang 18 has no
    accessor): the first punctuation token after the left operand, or the prefix operator."""
    ch = expr_children(e)
    toks = list(e.get_tokens())
    if not toks or not ch:
        return None
    if e.kind == K.UNARY_OPERATOR:
        first, last = toks[0].spelling, toks[-1].spelling
        if first in ('&', '*', '-', '+', '~', '!', '++', '--') and ch[0].extent.start.offset >= toks[0].extent.end.offset:
            return first
        return last if last in ('++', '--') else first
    if len(ch) < 2:
        return None
    lhs_end = ch[0].extent.end.offset
    for t in toks:
        if t.extent.start.offset >= lhs_end and t.kind == ci.TokenKind.PUNCTUATION and t.spelling not in (')', ']'):
            return t.spelling
    return None


def _parse_int(s):
    s = re.sub(r'[uUlL]+$', '', s)
    try:
        if len(s) > 1 and s[0] == '0' and s[1] not in 'xXbB':
            return int(s, 8)
        return int(s, 0)
    except ValueError:
        return None


_eval_ready = None


def _setup_eval():
    """libclang's own constant evaluator (clang_Cursor_Evaluate) is not wrapped by the 18.1 python bindings."""
    global _eval_ready
    if _eval_ready is None:
        import ctypes
        try:
            lib = ci.conf.lib
            lib.clang_Cursor_Evaluate.argtypes = [ci.Cursor]
            lib.clang_Cursor_Evaluate.restype = ctypes.c_void_p
            lib.clang_EvalResult_getKind.argtypes = [ctypes.c_void_p]
            lib.clang_EvalResult_getKind.restype = ctypes.c_int
            lib.clang_EvalResult_getAsLongLong.argtypes = [ctypes.c_void_p]
            lib.clang_EvalResult_getAsLongLong.restype = ctypes.c_longlong
            lib.clang_EvalResult_isUnsignedInt.argtypes = [ctypes.c_void_p]
            lib.clang_EvalResult_isUnsignedInt.restype = ctypes.c_uint
            lib.clang_EvalResult_getAsUnsigned.argtypes = [ctypes.c_void_p]
            lib.clang_EvalResult_getAsUnsigned.restype = ctypes.c_ulonglong
            lib.clang_EvalResult_dispose.argtypes = [ctypes.c_void_p]
            lib.clang_EvalResult_dispose.restype = None
            _eval_ready = True
        except Exception:
            _eval_ready = False
    return _eval_ready


def ceval(e):
    """Constant value of an integer expression, or None. Uses libclang's evaluator, falls back to a small AST folder."""
    if _setup_eval():
        try:
            r = ci.conf.lib.clang_Cursor_Evaluate(e)
        except Exception:
            r = None
        if r:
            try:
                if ci.conf.lib.clang_EvalResult_getKind(r) == 1:  # CXEval_Int
                    if ci.conf.lib.clang_EvalResult_isUnsignedInt(r):
                        return int(ci.conf.lib.clang_EvalResult_getAsUnsigned(r))
                    return int(ci.conf.lib.clang_EvalResult_getAsLongLong(r))
            finally:
                ci.conf.lib.clang_EvalResult_dispose(r)
            return None
    return _ceval_fold(e)


def _ceval_fold(e):
    k = e.kind
    if k == K.INTEGER_LITERAL:
        t = [t.spelling for t in e.get_tokens()]
        return _parse_int(t[0]) if t else None
    if k == K.CHARACTER_LITERAL:
        return None
    if k in WRAPPERS or k == K.CSTYLE_CAST_EXPR:
        ch = expr_children(e)
        if len(ch) == 1:
            v = ceval(ch[0])
            if v is not None and k == K.CSTYLE_CAST_EXPR:
                sz = canon(e.type).get_size()
                if sz in (1, 2, 4) and canon(e.type).kind in INT_KINDS:
                    v &= (1 << (8 * sz)) - 1
            return v
        return None
    if k == K.DECL_REF_EXPR:
        r = e.referenced
        if r is not None and r.kind == K.ENUM_CONSTANT_DECL:
            return r.enum_value
        return None
    if k == K.UNARY_OPERATOR:
        ch = expr_children(e)
        v = ceval(ch[0]) if ch else None
        if v is None:
            return None
        op = op_of(e)
        return {'-': -v, '+': v, '~': ~v}.get(op)
    if k == K.BINARY_OPERATOR:
        ch = expr_children(e)
        if len(ch) != 2:
            return None
        a, b = ceval(ch[0]), ceval(ch[1])
        if a is None or b is None:
            return None
        op = op_of(e)
        try:
            return {'+': a + b, '-': a - b, '*': a * b, '<<': a << b, '>>': a >> b, '|': a | b, '&': a & b, '^': a ^ b,
                    '/': a // b if b else None, '%': a % b if b else None}.get(op)
        except Exception:
            return None
    if k == K.CXX_UNARY_EXPR:
        toks = [t.spelling for t in e.get_tokens()]
        if toks and toks[0] == 'sizeof':
            ch = list(e.get_children())
            if ch and ch[0].kind == K.TYPE_REF:
                t = ch[0].type
                # sizeof(T[n]) / sizeof(struct T) both resolve through the referenced type
                if t.kind != TK.INVALID:
                    return t.get_size()
            elif ch:
                return canon(ch[0].type).get_size()
            return None
    return None


def mul_const(e):
    """For `x * C` / `C * x` returns (x, C), else (e, None)."""
    e2 = strip_impl(e)
    if e2.kind == K.BINARY_OPERATOR:
        ch = expr_children(e2)
        if len(ch) == 2 and op_of(e2) == '*':
            a, b = ceval(ch[0]), ceval(ch[1])
            if b is not None and a is None:
                return ch[0], b
            if a is not None and b is None:
                return ch[1], a
    if e2.kind == K.BINARY_OPERATOR and op_of(e2) == '<<':
        ch = expr_children(e2)
        b = ceval(ch[1]) if len(ch) == 2 else None
        if b is not None and ceval(ch[0]) is None:
            return ch[0], 1 << b
    return e, None


# ---------------------------------------------------------------------------------------------------------------
# N64 layout model: the same C type laid out for the 32-bit big-endian MIPS the decomp was written for. Pointers,
# function pointers, `long`, size_t and friends are 4 bytes there; everything else matches the host.
# ---------------------------------------------------------------------------------------------------------------
class Layout:
    def __init__(self):
        self.memo = {}      # type key -> (size, align)
        self.fmemo = {}     # record key -> [(field cursor, n64 offset, host offset, field type)]
        self.same_memo = {}

    @staticmethod
    def key(t):
        c = canon(t)
        d = c.get_declaration()
        if c.kind == TK.RECORD and d.location.file:
            return (d.spelling, d.location.file.name, d.location.line, d.location.column)
        return c.spelling

    def n64(self, t):
        t = canon(t)
        k = t.kind
        if k in (TK.POINTER, TK.FUNCTIONPROTO, TK.FUNCTIONNOPROTO):
            return (4, 4)
        if k in (TK.LONG, TK.ULONG):
            return (4, 4)
        if k in (TK.CONSTANTARRAY,):
            es, ea = self.n64(t.element_type)
            return (es * t.element_count, ea)
        if k in (TK.INCOMPLETEARRAY, TK.VARIABLEARRAY):
            return (0, self.n64(t.element_type)[1])
        if k == TK.RECORD:
            key = self.key(t)
            if key in self.memo:
                return self.memo[key]
            self.memo[key] = (t.get_size(), t.get_align())  # recursion guard (self-referential via pointers only)
            r = self._record(t)
            self.memo[key] = r
            return r
        return (max(t.get_size(), 0), max(t.get_align(), 1))

    def _record(self, t):
        d = t.get_declaration()
        is_union = d.kind == K.UNION_DECL
        off, size, align = 0, 0, 1
        fields = []
        for f in t.get_fields():
            ft = f.type
            hostoff = f.get_field_offsetof() // 8
            if f.is_bitfield():
                fields.append((f, hostoff, hostoff, ft))
                size = max(size, hostoff + max(canon(ft).get_size(), 1))
                continue
            fs, fa = self.n64(ft)
            if is_union:
                o = 0
                size = max(size, fs)
            else:
                o = (off + fa - 1) // fa * fa
                off = o + fs
                size = off
            align = max(align, fa)
            fields.append((f, o, hostoff, ft))
        size = (size + align - 1) // align * align
        self.fmemo[self.key(t)] = fields
        return (size, align)

    def fields(self, t):
        t = canon(t)
        self.n64(t)
        return self.fmemo.get(self.key(t), [])

    def n64_size(self, t):
        return self.n64(t)[0]

    def differs(self, t):
        """Whether the host layout of t differs from the N64 one (size or any member offset)."""
        t = canon(t)
        k = t.kind
        if k in (TK.POINTER, TK.FUNCTIONPROTO, TK.FUNCTIONNOPROTO, TK.LONG, TK.ULONG):
            return True
        if k in (TK.CONSTANTARRAY, TK.INCOMPLETEARRAY):
            return self.differs(t.element_type)
        if k != TK.RECORD:
            return False
        key = self.key(t)
        if key in self.same_memo:
            return self.same_memo[key]
        self.same_memo[key] = False
        r = t.get_size() != self.n64_size(t) or any(o != h for _, o, h, _ in self.fields(t)) or \
            any(self.differs(ft) for _, _, _, ft in self.fields(t))
        self.same_memo[key] = r
        return r

    def map_offset(self, t, off, depth=0):
        """Host offset and description of the member at N64 offset `off` inside type t.
        Returns (host_off, desc, exact) or None if off is outside t."""
        t = canon(t)
        if depth > 8:
            return None
        if t.kind == TK.CONSTANTARRAY:
            es = self.n64_size(t.element_type)
            if es <= 0 or off < 0 or off >= es * t.element_count:
                return None
            i, rem = divmod(off, es)
            r = self.map_offset(t.element_type, rem, depth + 1)
            if r is None:
                return None
            return (i * tsize(t.element_type) + r[0], '[%d]%s' % (i, r[1]), r[2])
        if t.kind == TK.RECORD:
            fields = self.fields(t)
            best = None
            for f, o, h, ft in fields:
                fs = self.n64_size(ft)
                if o <= off < o + max(fs, 1):
                    r = self.map_offset(ft, off - o, depth + 1) if canon(ft).kind in (TK.RECORD, TK.CONSTANTARRAY) else \
                        (off - o, '', off == o)
                    if r is None:
                        continue
                    cand = (h + r[0], '.' + (f.spelling or '<anon>') + r[1], r[2] and True)
                    if best is None or (cand[2] and not best[2]):
                        best = cand
                    if canon(t).get_declaration().kind != K.UNION_DECL:
                        break
            return best
        if off == 0:
            return (0, '', True)
        return (off, '', False) if 0 <= off < max(t.get_size(), 1) else None


# ---------------------------------------------------------------------------------------------------------------
# lifted storage: src/port/generated/lift_data.c
# ---------------------------------------------------------------------------------------------------------------
class LiftInfo:
    """What the port lifted: host storage size per symbol (LIFT_STORAGE), N64 spacing to the next symbol of the same
    image (the link map's object extent), and for interior aliases the room left in the enclosing block."""

    def __init__(self, path):
        self.storage = {}   # name -> host bytes
        self.alias = set()  # `extern unsigned char name[];` (interior symbols of a block)
        self.addr = {}      # name -> N64 address
        self.image = {}
        self.gap = {}       # name -> bytes to the next symbol of the same image (N64 spacing)
        self.n64ext = {}
        self.block_room = {}  # alias name -> host bytes from it to the end of the enclosing storage block
        self.ok = False
        self.abs = set()
        ap = os.path.join(os.path.dirname(path or ''), 'abs_syms.S')
        if os.path.exists(ap):
            for m in re.finditer(r'^\.set SYM\((\w+)\), (0x[0-9A-Fa-f]+|\d+)\s*$', open(ap).read(), re.M):
                self.abs.add(m.group(1))
        if not path or not os.path.exists(path):
            return
        txt = open(path, errors='replace').read()
        for m in re.finditer(r'^LIFT_STORAGE\((\w+),\s*(\d+)\);', txt, re.M):
            self.storage[m.group(1)] = int(m.group(2))
        for m in re.finditer(r'^extern unsigned char (\w+)\[\];', txt, re.M):
            self.alias.add(m.group(1))
        syms = []
        for m in re.finditer(r'^\s*\{\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*\w+,\s*(\d+),[^}]*\}, // (\w+)', txt, re.M):
            a, ext, cnt, img, name = int(m.group(1), 16), int(m.group(2), 16), int(m.group(3)), int(m.group(4)), m.group(5)
            syms.append((img, a, name))
            self.addr[name] = a
            self.image[name] = img
            self.n64ext[name] = ext
        syms.sort()
        for i, (img, a, name) in enumerate(syms):
            j = i + 1
            while j < len(syms) and syms[j][1] == a and syms[j][0] == img:
                j += 1
            if j < len(syms) and syms[j][0] == img:
                self.gap[name] = syms[j][1] - a
        # alias -> enclosing storage block
        blocks = sorted((img, a, name) for img, a, name in syms if name in self.storage)
        keys = [(b[0], b[1]) for b in blocks]
        for img, a, name in syms:
            if name in self.alias:
                i = bisect.bisect_right(keys, (img, a)) - 1
                if i >= 0 and blocks[i][0] == img:
                    b = blocks[i]
                    room = b[1] + self.storage[b[2]] - a
                    if room > 0:
                        self.block_room[name] = room
        self.names_by_addr = {}
        for img, a, name in syms:
            self.names_by_addr.setdefault((img, a), name)
        self.sorted_syms = syms
        self.ok = bool(self.storage)

    def bound(self, name):
        """Host bytes known to belong to symbol `name` (None if unknown)."""
        if name in self.storage:
            return self.storage[name]
        if name in self.block_room:
            return self.block_room[name]
        return None

    def sym_at(self, name, delta):
        """The symbol that starts in the N64 address space `delta` bytes after `name` (same image), or None."""
        if name not in self.addr:
            return None
        return self.names_by_addr.get((self.image[name], self.addr[name] + delta))


def rom_or_segment_name(name):
    """D_<hex> symbols below 0x20000000 are ROM / segment addresses of the N64 (D_1000000, D_15833A0, D_04000000),
    not RAM data: their 'address' is a 32-bit N64 value by design."""
    m = re.fullmatch(r'D_([0-9A-Fa-f]{1,8})', name or '')
    if not m:
        return False
    try:
        return int(m.group(1), 16) < 0x20000000 and len(m.group(1)) <= 7 or m.group(1)[:2] in ('04', '06', '07', '0F')
    except ValueError:
        return False
