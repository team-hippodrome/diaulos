#!/usr/bin/env python3 -I
"""Finds lifted globals whose generated storage is smaller than what the game code uses of them.

The lift generator (gen_lift.py) sizes the storage of every ROM symbol that the C code declares (`extern T NAME[];`,
unsized) from the decomp's link map: the gap to the next map symbol. Labels the map puts inside an array (D_800D27C6
inside the Game Boy sound queue D_800D27C0), or an element type that is larger on the host (pointers) than on the N64,
leave the storage too small, and the elements the code reaches past it overwrite the globals the host linker placed next
(PR 260: 100 queue entries got 16 bytes; PR 261: 16 channel records of 12 bytes got 20).

This tool reads src/port/generated/lift_data.c (storage size, N64 extent, element sizes per symbol) and
lift_aliases.ld (symbols inside another symbol's block), parses every game TU (and the port's C files) with libclang,
and for each access to a lifted symbol computes the highest byte offset it can reach:
  * subscripts, member accesses, pointer arithmetic and `*(NAME + i)` rooted at the symbol, with the index range taken
    from constants, `%`, `&`, shifts, casts to narrow types, and enclosing `for`/`while` loop bounds;
  * memset/memcpy/bzero/bcopy/memmove calls on the symbol with a constant length.
Findings:
  OVERFLOW    an access with a known range reaches past the storage (a real bug unless the range is too wide)
  N64-EXTENT  a byte-cast access (the N64's offsets, `((u8 *)NAME)[i * 12 + 9]`) reaches past the symbol's N64 extent
              (the map gap) or its storage: an inner label cuts the extent, or the generator guessed
  PADDING     like OVERFLOW but inside the 15 bytes of alignment padding the host linker leaves after the object: works
              by luck, a latent bug
  SUSPECT     an unsized array indexed by a variable whose range is unknown while the storage holds only 1-4 elements
  HOSTPTR     the element has pointers (host element larger than the N64 one) and the code reaches it through a
              byte-typed cast, which uses N64 offsets against the host layout
Findings are leads, not verdicts: read the code at the reported place. Symbols already triaged go in
tools/lift/storage_known.txt (one name per line, `#` comments).
Run: python3 tools/lift/check_storage.py [--root <repo>] [--json out.json] [-v]   (needs `pip install libclang`)
Exit status 1 when an OVERFLOW or N64-EXTENT remains that is not in storage_known.txt.
"""
import argparse, ctypes, json, os, pathlib, re, subprocess, sys
from concurrent.futures import ProcessPoolExecutor

import clang.cindex as ci

K = ci.TypeKind
CK = ci.CursorKind
HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent

# ---------------------------------------------------------------------------------------------------------------------
# Tables


def read_tables(root):
    gen = root / 'src/port/generated'
    txt = (gen / 'lift_data.c').read_text()
    storage = {m.group(1): int(m.group(2)) for m in re.finditer(r'^LIFT_STORAGE\((\w+), (\d+)\);', txt, re.M)}
    types = {}
    for m in re.finditer(r'^\s+\[(LT_\w+)\] = \{ (\d+), (\d+),', txt, re.M):
        types[m.group(1)] = (int(m.group(2)), int(m.group(3)))
    syms = {}
    start = txt.index('const LiftSym gLiftSyms[]')
    end = txt.index('const uint32_t gLiftSymCount')
    for m in re.finditer(r'\{ (0x[0-9A-F]+), (0x[0-9A-F]+), (\d+), (LT_\w+), [^}]*\}, // (\w+)', txt[start:end]):
        n64, host = types.get(m.group(4), (0, 0))
        syms[m.group(5)] = dict(addr=int(m.group(1), 16), n64ext=int(m.group(2), 16), count=int(m.group(3)),
                                n64size=n64, hostsize=host)
    alias = {}
    for m in re.finditer(r'^(\w+) = (\w+) \+ (\d+);', (gen / 'lift_aliases.ld').read_text(), re.M):
        alias[m.group(1)] = (m.group(2), int(m.group(3)))
    out = {}
    for name, s in syms.items():
        if name in storage:
            s['storage'] = storage[name]
        elif name in alias and alias[name][0] in storage:
            blk, off = alias[name]
            s['storage'] = storage[blk] - off
            s['block'] = blk
        else:
            continue
        out[name] = s
    return out


def clang_args(root):
    flags = [l.strip() for l in open(root / 'tools/compile_flags.txt') if l.strip()]
    args = []
    for f in flags:
        if f.startswith('-I'): args.append('-I' + str(root / f[2:]))
        elif f.endswith('port_compat.h'): args.append(str(root / f))
        else: args.append(f)
    args = [a for a in args if not (a.startswith('-W') and not a.startswith('-Wno-')) and a != '-ferror-limit=0']
    args += ['-w', '-I' + str(root / 'hippodrome-utils/include')]
    try:
        res = subprocess.run(['clang', '-print-resource-dir'], capture_output=True, text=True).stdout.strip()
        if res: args += ['-isystem', res + '/include']
    except OSError:
        pass
    for d in ('/usr/lib/llvm-18/lib/clang/18/include',):
        if os.path.isdir(d): args += ['-isystem', d]
    if sys.platform == 'darwin':
        try:
            sdk = subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True).stdout.strip()
            if sdk: args += ['-isysroot', sdk]
        except OSError:
            pass
    return args

# ---------------------------------------------------------------------------------------------------------------------
# Constant / range evaluation

_lib = ci.conf.lib
_lib.clang_Cursor_Evaluate.restype = ctypes.c_void_p
_lib.clang_Cursor_Evaluate.argtypes = [ci.Cursor]
_lib.clang_EvalResult_getKind.restype = ctypes.c_int
_lib.clang_EvalResult_getKind.argtypes = [ctypes.c_void_p]
_lib.clang_EvalResult_getAsLongLong.restype = ctypes.c_longlong
_lib.clang_EvalResult_getAsLongLong.argtypes = [ctypes.c_void_p]
_lib.clang_EvalResult_dispose.argtypes = [ctypes.c_void_p]


def const_value(c):
    r = _lib.clang_Cursor_Evaluate(c)
    if not r: return None
    try:
        if _lib.clang_EvalResult_getKind(r) == 1:  # CXEval_Int
            return _lib.clang_EvalResult_getAsLongLong(r)
        return None
    finally:
        _lib.clang_EvalResult_dispose(r)


TRANSPARENT = (CK.UNEXPOSED_EXPR, CK.PAREN_EXPR, CK.CSTYLE_CAST_EXPR)
BYTES = (K.UCHAR, K.CHAR_U, K.SCHAR, K.CHAR_S)


def kids(c):
    return list(c.get_children())


def strip(c):
    while c.kind in TRANSPARENT:
        ch = kids(c)
        if not ch: break
        c = ch[-1]
    return c


_lib.clang_getCursorBinaryOperatorKind.restype = ctypes.c_int
_lib.clang_getCursorBinaryOperatorKind.argtypes = [ci.Cursor]
_lib.clang_getCursorUnaryOperatorKind.restype = ctypes.c_int
_lib.clang_getCursorUnaryOperatorKind.argtypes = [ci.Cursor]
# CXBinaryOperatorKind / CXUnaryOperatorKind (clang-c/Index.h, LLVM 17+)
BINOPS = {3: '*', 4: '/', 5: '%', 6: '+', 7: '-', 8: '<<', 9: '>>', 11: '<', 12: '>', 13: '<=', 14: '>=', 15: '==', 16: '!=',
          17: '&', 18: '^', 19: '|', 22: '=', 26: '+=', 27: '-='}
UNOPS = {1: 'x++', 2: 'x--', 3: '++x', 4: '--x', 5: '&', 6: '*', 7: '+', 8: '-', 9: '~', 10: '!'}


def binop(c):
    """(op, lhs, rhs) of a BINARY_OPERATOR cursor."""
    ch = kids(c)
    if len(ch) != 2: return None
    return BINOPS.get(_lib.clang_getCursorBinaryOperatorKind(c), '?'), ch[0], ch[1]


def unop(c):
    return UNOPS.get(_lib.clang_getCursorUnaryOperatorKind(c), '?')


def type_range(t):
    sizes = {K.UCHAR: (0, 255), K.CHAR_U: (0, 255), K.USHORT: (0, 65535), K.SCHAR: (-128, 127), K.CHAR_S: (-128, 127),
             K.SHORT: (-32768, 32767), K.BOOL: (0, 1)}
    return sizes.get(t.get_canonical().kind)


def var_key(c):
    r = c.referenced
    if r is None: return None
    return (r.spelling, str(r.location.file) if r.location.file else '', r.location.offset)


def rng(c, env):
    """(lo, hi) of an integer expression, or None when unknown."""
    v = const_value(c)
    if v is not None: return (v, v)
    k = c.kind
    if k == CK.DECL_REF_EXPR:
        return env.get(var_key(c))
    if k in (CK.UNEXPOSED_EXPR, CK.PAREN_EXPR):
        ch = kids(c)
        return rng(ch[-1], env) if ch else None
    if k == CK.CSTYLE_CAST_EXPR:
        ch = kids(c)
        r = rng(ch[-1], env) if ch else None
        tr = type_range(c.type)
        if tr is not None and r is not None and (r[0] < tr[0] or r[1] > tr[1]):
            r = tr  # wrapped by the narrow type
        return r
    if k == CK.CONDITIONAL_OPERATOR:
        ch = kids(c)
        if len(ch) == 3:
            a, b = rng(ch[1], env), rng(ch[2], env)
            if a and b: return (min(a[0], b[0]), max(a[1], b[1]))
        return None
    if k == CK.BINARY_OPERATOR:
        b = binop(c)
        if not b: return None
        op, l, r = b
        rl, rr = rng(l, env), rng(r, env)
        if op == '%' and rr and rr[0] == rr[1] and rr[0] > 0:
            return (0 if (rl and rl[0] >= 0) else -(rr[0] - 1), rr[0] - 1)
        if op == '&':
            for x in (rr, rl):
                if x and x[0] == x[1] and x[0] >= 0: return (0, x[0])
            return None
        if rl is None or rr is None: return None
        if op == '+': return (rl[0] + rr[0], rl[1] + rr[1])
        if op == '-': return (rl[0] - rr[1], rl[1] - rr[0])
        if op == '*' and rl[0] >= 0 and rr[0] >= 0: return (rl[0] * rr[0], rl[1] * rr[1])
        if op == '>>' and rr[0] == rr[1] and rl[0] >= 0: return (rl[0] >> rr[0], rl[1] >> rr[0])
        if op == '<<' and rr[0] == rr[1] and rl[0] >= 0 and 0 <= rr[0] < 32: return (rl[0] << rr[0], rl[1] << rr[0])
        if op == '/' and rr[0] == rr[1] and rr[0] > 0 and rl[0] >= 0: return (rl[0] // rr[0], rl[1] // rr[0])
        return None
    return None


def loop_vars(cond, init, env, inc=None):
    """Range of the loop variable of `for (init; cond; inc)` / `while (cond)`: {var key: (lo, hi)}."""
    out = {}
    if cond is None: return out
    cond = strip(cond)
    if cond.kind != CK.BINARY_OPERATOR: return out
    b = binop(cond)
    if not b: return out
    op, l, r = b
    ls, rs = strip(l), strip(r)
    flip = {'<': '>', '<=': '>=', '>': '<', '>=': '<='}
    if ls.kind != CK.DECL_REF_EXPR and rs.kind == CK.DECL_REF_EXPR and op in flip:
        ls, rs, op = rs, ls, flip[op]
    if ls.kind != CK.DECL_REF_EXPR: return out
    key = var_key(ls)
    bound = rng(rs, env)
    if bound is None: return out
    start = None
    if init is not None:
        i = strip(init)
        if i.kind == CK.BINARY_OPERATOR:
            bb = binop(i)
            if bb and bb[0] == '=' and strip(bb[1]).kind == CK.DECL_REF_EXPR and var_key(strip(bb[1])) == key:
                start = rng(bb[2], env)
        elif i.kind == CK.DECL_STMT:
            for d in kids(i):
                if d.kind == CK.VAR_DECL and (d.spelling, str(d.location.file) if d.location.file else '', d.location.offset) == key:
                    ch = kids(d)
                    if ch: start = rng(ch[-1], env)
    if op in ('<', '<=', '!='):
        lo = start[0] if start else 0
        hi = bound[1] - (1 if op in ('<', '!=') else 0)
        if inc is not None and strip(inc).kind in (CK.BINARY_OPERATOR, CK.COMPOUND_ASSIGNMENT_OPERATOR):  # i += k: the last value is lo + n * k
            bb = binop(strip(inc))
            kk = const_value(bb[2]) if bb and bb[0] == '+=' else None
            if kk and kk > 1 and hi >= lo: hi = lo + (hi - lo) // kk * kk
        out[key] = (lo, hi)
    elif op in ('>', '>=') and start:
        out[key] = (bound[0] + (1 if op == '>' else 0), start[1])
    return out

# ---------------------------------------------------------------------------------------------------------------------
# Access analysis


def strip_casts_keep(c):
    """Strips parens and casts; second result: 1 if a cast to a byte-typed pointer was crossed (offsets are N64's)."""
    cast = 0
    while c.kind in TRANSPARENT:
        ch = kids(c)
        if not ch: break
        if c.kind == CK.CSTYLE_CAST_EXPR:
            t = c.type.get_canonical()
            if t.kind == K.POINTER and t.get_pointee().get_canonical().kind in BYTES:
                cast = 1
        c = ch[-1]
    return c, cast


def tsize(t):
    n = t.get_size()
    return n if n > 0 else 1


class Analyzer:
    def __init__(s, syms, root):
        s.syms = syms
        s.root = str(root) + '/'
        s.hits = {}
        s.unknown = {}

    def loc(s, c):
        f = c.location.file
        return (str(f).replace(s.root, '') if f else '?'), c.location.line

    def sym_of(s, c):
        if c.kind != CK.DECL_REF_EXPR: return None
        r = c.referenced
        if r is None or r.kind != CK.VAR_DECL: return None
        if r.spelling in s.syms and r.storage_class == ci.StorageClass.EXTERN: return r.spelling
        return None

    def lval(s, c, env, as_base=False):
        """For an lvalue/pointer expression rooted at a lifted symbol: (name, lo, hi, size, cast) where lo..hi are the
        possible byte offsets of the accessed object, size its size, cast=1 if the offset went through a byte-typed
        cast. hi is None when some index range is unknown. None if not rooted at a symbol."""
        node, casted = strip_casts_keep(c)
        k = node.kind
        t = node.type.get_canonical()
        if as_base and t.kind == K.POINTER and k in (CK.DECL_REF_EXPR, CK.ARRAY_SUBSCRIPT_EXPR, CK.MEMBER_REF_EXPR, CK.UNARY_OPERATOR) \
                and not (k == CK.UNARY_OPERATOR and unop(node) == '&'):
            return None  # a pointer value loaded from the symbol: what it points to is not the symbol's storage
        if k == CK.DECL_REF_EXPR:
            n = s.sym_of(node)
            if not n: return None
            el = t.element_type if t.kind in (K.INCOMPLETEARRAY, K.CONSTANTARRAY) else t
            return (n, 0, 0, tsize(el), casted)
        if k == CK.ARRAY_SUBSCRIPT_EXPR:
            ch = kids(node)
            if len(ch) != 2: return None
            base = s.lval(ch[0], env, True)
            if base is None: return None
            n, lo, hi, _, fl = base
            sz = tsize(t)
            r = rng(ch[1], env)
            if r is None: return (n, lo, None, sz, fl | casted)
            return (n, lo + min(r[0], 0) * sz, (hi + r[1] * sz) if hi is not None else None, sz, fl | casted)
        if k == CK.MEMBER_REF_EXPR:
            ch = kids(node)
            if not ch: return None
            base = s.lval(ch[0], env, ch[0].type.get_canonical().kind == K.POINTER)
            if base is None: return None
            n, lo, hi, _, fl = base
            f = node.referenced
            if f is None: return None
            try: off = f.get_field_offsetof() // 8
            except Exception: return None
            return (n, lo + off, (hi + off) if hi is not None else None, tsize(t), fl | casted)
        if k == CK.UNARY_OPERATOR:
            ch = kids(node)
            if len(ch) == 1 and unop(node) in ('&', '*'):
                base = s.lval(ch[0], env, unop(node) == '*')
                if base is None: return None
                n, lo, hi, sz, fl = base
                if unop(node) == '&': return (n, lo, hi, 0, fl | casted)  # an address: it may be one past the end
                return (n, lo, hi, tsize(t), fl | casted)  # *(NAME + i): the access is the pointee
        if k == CK.BINARY_OPERATOR and t.kind == K.POINTER:
            b = binop(node)
            if b and b[0] in ('+', '-'):
                op, l, r = b
                if l.type.get_canonical().kind not in (K.POINTER, K.CONSTANTARRAY, K.INCOMPLETEARRAY):
                    l, r = r, l
                base = s.lval(l, env, True)
                if base is None: return None
                n, lo, hi, _, fl = base
                stride = tsize(t.get_pointee())
                rr = rng(r, env)
                if rr is None: return (n, lo, None, 0, fl | casted)
                if op == '-': rr = (-rr[1], -rr[0])
                return (n, lo + min(rr[0], 0) * stride, (hi + rr[1] * stride) if hi is not None else None, 0, fl | casted)
        return None

    def note(s, c, acc):
        if acc is None: return
        if c.type.get_canonical().kind in (K.CONSTANTARRAY, K.INCOMPLETEARRAY): return  # a sub-array: its elements are what is accessed
        n, lo, hi, size, fl = acc
        f, line = s.loc(c)
        if not (f.startswith('game/') or f.startswith('src/')): return
        if hi is None:
            s.unknown.setdefault(n, set()).add((f, line))
            return
        key = (n, bool(fl), f, line)
        need = hi + size
        old = s.hits.get(key)
        if old is None or need > old['need']:
            s.hits[key] = dict(sym=n, file=f, line=line, need=need, cast=bool(fl))

    def visit_addr(s, c, env):
        ch = kids(c)
        if c.kind in TRANSPARENT and ch: s.visit_addr(ch[-1], env)
        elif c.kind == CK.ARRAY_SUBSCRIPT_EXPR and len(ch) == 2: s.visit_addr(ch[0], env); s.visit(ch[1], env)
        elif c.kind == CK.MEMBER_REF_EXPR and ch: s.visit_addr(ch[0], env)
        else: s.visit(c, env)

    def visit(s, c, env):
        k = c.kind
        if k != CK.TRANSLATION_UNIT and c.location.file:
            fn = str(c.location.file)
            if not (fn.startswith(s.root + 'game') or fn.startswith(s.root + 'src')): return
        if k == CK.FOR_STMT:
            ch = kids(c)
            if len(ch) == 4: init, cond, inc, body = ch
            elif len(ch) == 3: init, cond, inc, body = ch[0], ch[1], None, ch[2]
            else: init = cond = inc = body = None
            if body is not None:
                e2 = dict(env); e2.update(loop_vars(cond, init, env, inc))
                for x in (init, cond, inc):
                    if x is not None: s.visit(x, env)
                s.visit(body, e2)
                return
        if k == CK.WHILE_STMT:
            ch = kids(c)
            if len(ch) == 2:
                e2 = dict(env); e2.update(loop_vars(ch[0], None, env))
                s.visit(ch[0], env); s.visit(ch[1], e2)
                return
        if k == CK.UNARY_OPERATOR and unop(c) == '&' and kids(c):
            # an address: noted as the start offset only (it may be one past the end); the operand chain is no access
            s.note(c, s.lval(c, env))
            s.visit_addr(kids(c)[0], env)
            return
        if k in (CK.ARRAY_SUBSCRIPT_EXPR, CK.MEMBER_REF_EXPR) or (k == CK.UNARY_OPERATOR and unop(c) == '*'):
            s.note(c, s.lval(c, env))
        elif k == CK.CALL_EXPR:
            name = c.spelling
            args = list(c.get_arguments())
            if name in ('memset', 'memcpy', 'memmove', 'bzero', 'bcopy') and len(args) >= 2:
                if name in ('memset', 'memcpy', 'memmove'): szarg = args[2] if len(args) > 2 else None
                elif name == 'bzero': szarg = args[1]
                else: szarg = args[2] if len(args) > 2 else None
                dests = [args[1]] if name == 'bcopy' else [args[0]]
                srcs = [args[0]] if name == 'bcopy' else ([args[1]] if name in ('memcpy', 'memmove') else [])
                rr = rng(szarg, env) if szarg is not None else None
                for d in dests + srcs:
                    acc = s.lval(d, env)
                    if acc and rr and rr[1] > 0:
                        n, lo, hi, _, fl = acc
                        s.note(c, (n, lo, hi, rr[1], fl))
        for ch in kids(c):
            s.visit(ch, env)


def one(args):
    path, root, syms, cargs = args
    analyzer = Analyzer(syms, root)
    try:
        tu = ci.Index.create().parse(str(path), args=cargs)
    except Exception as e:
        return str(path), [], {}, {}, [str(e)]
    declared = {}
    for c in tu.cursor.get_children():
        if c.kind == CK.VAR_DECL and c.spelling in syms and c.storage_class == ci.StorageClass.EXTERN:
            t = c.type.get_canonical()
            f = c.location.file
            if f and str(f).startswith(str(root)):
                declared.setdefault(c.spelling, (t.kind == K.INCOMPLETEARRAY, t.element_count if t.kind == K.CONSTANTARRAY else None,
                                                 str(f).replace(str(root) + '/', '') + ':%d' % c.location.line))
    try:
        analyzer.visit(tu.cursor, {})
    except Exception as e:  # libclang python cannot name every C++ type of the port's headers
        return str(path), list(analyzer.hits.values()), {k: sorted(v) for k, v in analyzer.unknown.items()}, declared, ['visit: %r' % e]
    errs = [str(d) for d in tu.diagnostics if d.severity >= ci.Diagnostic.Error][:2]
    return str(path), list(analyzer.hits.values()), {k: sorted(v) for k, v in analyzer.unknown.items()}, declared, errs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--root', default=str(ROOT))
    ap.add_argument('--json')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--known', default=str(HERE / 'storage_known.txt'))
    a = ap.parse_args()
    root = pathlib.Path(a.root).resolve()
    syms = read_tables(root)
    cargs = clang_args(root)
    files = [p for p in sorted((root / 'game/src').rglob('*.c')) if '/libultra/' not in str(p)]
    files += sorted((root / 'src/port').glob('*.c'))
    hits, unknown, declared = {}, {}, {}
    with ProcessPoolExecutor() as ex:
        for path, h, u, d, errs in ex.map(one, [(p, root, syms, cargs) for p in files]):
            if errs and a.v: print('parse:', path, errs[0], file=sys.stderr)
            for r in h:
                key = (r['sym'], r['cast'], r['file'], r['line'])
                if key not in hits or r['need'] > hits[key]['need']: hits[key] = r
            for n, v in u.items(): unknown.setdefault(n, set()).update(map(tuple, v))
            for n, v in d.items(): declared.setdefault(n, v)
    known = set()
    if os.path.exists(a.known):
        known = {l.split('#')[0].strip() for l in open(a.known) if l.split('#')[0].strip()}
    findings = []
    by_sym = {}
    for r in hits.values(): by_sym.setdefault(r['sym'], []).append(r)
    for n, rs in sorted(by_sym.items()):
        s = syms[n]
        worst = max((r for r in rs if not r['cast']), key=lambda r: r['need'], default=None)
        # LIFT_STORAGE objects are 16-aligned, so the host linker leaves up to 15 bytes of padding after each: an access
        # that stays inside it is a latent bug (PADDING), one that goes further lands in the next global (OVERFLOW)
        cap = (s['storage'] + 15) // 16 * 16
        over = worst is not None and worst['need'] > s['storage']
        if over and worst['need'] <= cap:
            findings.append(dict(kind='PADDING', sym=n, storage=s['storage'], need=worst['need'], n64ext=s['n64ext'],
                                 elem=s['hostsize'], where='%s:%d' % (worst['file'], worst['line']), decl=declared.get(n)))
            over = False
        elif over:
            findings.append(dict(kind='OVERFLOW', sym=n, storage=s['storage'], need=worst['need'], n64ext=s['n64ext'],
                                 elem=s['hostsize'], where='%s:%d' % (worst['file'], worst['line']), decl=declared.get(n)))
        cw = max((r for r in rs if r['cast']), key=lambda r: r['need'], default=None)
        # byte-cast offsets are the N64's: they reach past the storage when beyond its N64-equivalent size
        n64cap = s['storage'] * s['n64size'] // s['hostsize'] if s['hostsize'] else s['storage']
        if cw and not over and cw['need'] > max(n64cap, (n64cap + 15) // 16 * 16):
            findings.append(dict(kind='N64-EXTENT', sym=n, storage=s['storage'], need=cw['need'], n64ext=s['n64ext'],
                                 elem=s['hostsize'], where='%s:%d' % (cw['file'], cw['line']), decl=declared.get(n)))
        if cw and s['hostsize'] != s['n64size']:
            findings.append(dict(kind='HOSTPTR', sym=n, storage=s['storage'], need=cw['need'], n64ext=s['n64ext'],
                                 elem=s['hostsize'], where='%s:%d' % (cw['file'], cw['line']), decl=declared.get(n)))
    for n, locs in sorted(unknown.items()):
        s = syms[n]
        d = declared.get(n)
        if d and d[0] and s['storage'] <= 4 * s['hostsize'] and s['hostsize'] > 1:
            l = sorted(locs)[0]
            findings.append(dict(kind='SUSPECT', sym=n, storage=s['storage'], need=None, n64ext=s['n64ext'],
                                 elem=s['hostsize'], where='%s:%d' % l, decl=d))
    order = {'OVERFLOW': 0, 'N64-EXTENT': 1, 'SUSPECT': 2, 'PADDING': 3, 'HOSTPTR': 4}
    findings.sort(key=lambda f: (order[f['kind']], f['sym']))
    bad = 0
    for f in findings:
        mark = ' (known)' if f['sym'] in known else ''
        print('%-10s %-14s storage=%-6d need=%-7s n64ext=%-6d elem=%-4d %s%s' % (
            f['kind'], f['sym'], f['storage'], f['need'] if f['need'] is not None else '?', f['n64ext'], f['elem'], f['where'], mark))
        if f['kind'] in ('OVERFLOW', 'N64-EXTENT') and f['sym'] not in known: bad += 1
    print('%d lifted symbols with storage, %d accesses analysed, %d findings (%d new OVERFLOW/N64-EXTENT)' % (
        len(syms), len(hits), len(findings), bad))
    if a.json:
        json.dump(findings, open(a.json, 'w'), indent=1)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
