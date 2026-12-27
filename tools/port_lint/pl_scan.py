"""port_lint: the per-translation-unit scanner. One AST walk finds the sites of all five bug classes; whatever needs
other translation units (call arity against the definition, sinks vs. uses of 32-bit address holders) is returned as
facts and resolved by port_lint.py."""
import os
import re

import clang.cindex as ci

from pl_common import *

CLS_TRUNC = 'ptr_trunc'
CLS_OFFSET = 'n64_offset'
CLS_ALLOC = 'n64_alloc'
CLS_EXTERN = 'small_extern'
CLS_ARGS = 'missing_args'

# allocators: name -> index of the size argument
ALLOCATORS = {'Util_Malloc': 0, 'main_pool_alloc': 0, 'main_pool_alloc_from_pool': 0, 'main_pool_alloc_with_func': 0,
              'main_pool_realloc': 1, 'mem_pool_alloc': 1, 'MainPool_AllocAligned': 1, 'Gfx_AllocDisplayList': -1,
              'malloc': 0}

# functions that treat an address argument as a buffer (memory the callee reads or writes past the first byte)
BUFFER_FUNCS = re.compile(r'^(memcpy|memmove|memset|bcopy|_bzero|bzero|bcmp|memcmp|strcpy|strncpy|Dma_\w+|Storage_\w+|'
                          r'osPi\w*|osEPi\w*|Dma_ReadRomChunks|func_80003\w+|Util_Copy\w*|BinArchive_\w+|Lift_\w+|'
                          r'Decompress\w*|Inflate\w*|Yaz\w*|Unpack\w*)$')

# callees whose results are N64 / lifted pseudo-addresses on purpose
N64_ADDR_PRODUCERS = re.compile(r'^(Port_CallBlobEntry|Port_PtrToHandle|Port_VAddrOfLink|Port_AcmdAddr|Port_\w*Addr\w*|Lift_N64Addr|'
                                r'Lift_Resolve\w*|Segment\w*|SEGMENT\w*|osVirtualToPhysical|osPhysicalToVirtual|Port_N64\w*)$')

# helpers/macros the port uses to turn an N64 pseudo-address into a host pointer: ints that reach them are fine
N64_ADDR_CONSUMERS = re.compile(r'^(Lift_\w+|Port_(HandleToPtr|PtrToHandle|VResolve|ResolveCode|BlobLoad32|CallBlobEntry|RelocateDataBlob|'
                                r'RegisterArchiveBlob|AcmdAddr|VAddrOfLink)|Port_\w*(Resolve|Addr|Blob)\w*|osPhysicalToVirtual|osVirtualToPhysical|'
                                r'PHYSICAL_TO_VIRTUAL|VIRTUAL_TO_PHYSICAL|SEGMENTED_TO_VIRTUAL|Segment\w*)$')
# lines that use the port's own N64 address helper macros
N64_MACRO_LINE = re.compile(r'\b(PORT_PHYS|PORT_ACMD_ADDR|PORT_LIFT_AS|PORT_LIFT_TYPE|SEG|SEGMENT_\w+|K0_TO_K1|K1_TO_K0|OS_K\w+)\(')
# overlay (fragment) base addresses used as slot selectors: D_8<xx>00000
OVERLAY_BASE = re.compile(r'D_8[0-9A-Fa-f]{2}00000$')

PORT_COMMENT = re.compile(r'PORT[:\s]|N64 address|pseudo-?address', re.I)


class Fact:
    """Plain data holder (picklable)."""


def kstr(k):
    return '|'.join(str(x) for x in k)


def loc_of(node):
    ex = node.extent
    f = ex.start.file
    return (f.name if f else '', ex.start.line, ex.start.column)


class TUScan:
    def __init__(self, path, args, root, lift_path=None):
        self.path, self.args, self.root = path, args, root
        self.findings = []
        self.facts = {'defs': [], 'calls': [], 'sinks': [], 'uses': [], 'externs': {}, 'diags': [], 'vardefs': {}, 'paramuse': [], 'externargs': [], 'paramflow': []}
        self.lay = Layout()
        self.src_cache = {}
        self.scope_cache = {}
        self.func = None
        self.fparams = []
        self.func_static = False
        self.anc = []
        self.lift = LiftInfo(lift_path)
        self.err = None
        self.seen = set()

    # ------------------------------------------------------------------ plumbing
    def in_scope(self, f):
        if f in self.scope_cache:
            return self.scope_cache[f]
        r = (f.startswith(self.root + '/game/src/') or f.startswith(self.root + '/game/include/')) and \
            '/libultra/' not in f and '/game/lib/' not in f
        self.scope_cache[f] = r
        return r

    def lines(self, f):
        if f not in self.src_cache:
            try:
                self.src_cache[f] = open(f, errors='replace').read().split('\n')
            except OSError:
                self.src_cache[f] = []
        return self.src_cache[f]

    def snippet(self, f, line):
        ls = self.lines(f)
        return ls[line - 1].strip()[:200] if 0 < line <= len(ls) else ''

    def relpath(self, f):
        return f[len(self.root) + 1:] if f.startswith(self.root + '/') else f

    def emit(self, cls, node, why, conf, **extra):
        f, line, col = loc_of(node) if not isinstance(node, tuple) else node
        if not f or not self.in_scope(f):
            return None
        key = (cls, f, line, col, why[:60])
        if key in self.seen:
            return None
        self.seen.add(key)
        # PORT: comments on the line or the line above explain an intentional choice: lower the confidence
        ctx = self.snippet(f, line) + ' ' + (self.snippet(f, line - 1) if line > 1 else '')
        note = None
        m = PORT_COMMENT.search(ctx)
        if m:
            note = ctx[m.start():m.start() + 100]
        rec = dict(cls=cls, file=self.relpath(f), line=line, col=col, function=self.func or '', snippet=self.snippet(f, line),
                   why=why, confidence=conf, port_note=note)
        rec.update(extra)
        self.findings.append(rec)
        return rec

    # ------------------------------------------------------------------ driver
    def run(self):
        idx = ci.Index.create()
        try:
            tu = idx.parse(self.path, args=self.args, options=ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES * 0)
        except Exception as e:  # pragma: no cover
            self.err = str(e)
            return self
        for d in tu.diagnostics:
            if d.severity >= ci.Diagnostic.Fatal:
                self.err = str(d)
            opt = d.option
            if opt and d.location.file and self.in_scope(d.location.file.name):
                self.facts['diags'].append((opt, d.location.file.name, d.location.line, d.location.column, d.spelling))
        for c in tu.cursor.get_children():
            f = c.location.file
            if not f or not self.in_scope(f.name):
                continue
            self.top(c)
        return self

    def top(self, c):
        k = c.kind
        if k == K.FUNCTION_DECL:
            self.function(c)
        elif k == K.VAR_DECL:
            self.var_decl(c)
            self.func = c.spelling
            self.visit_children(c)
            self.func = None
        elif k in (K.STRUCT_DECL, K.UNION_DECL, K.TYPEDEF_DECL, K.ENUM_DECL):
            pass

    def function(self, c):
        defn = c.is_definition()
        ft = canon(c.type)
        if defn:
            params = [a.spelling for a in c.get_arguments()]
            f = c.location.file.name
            self.facts['defs'].append(dict(name=c.spelling, n=len(params), variadic=ft.is_function_variadic() if ft.kind == TK.FUNCTIONPROTO else False,
                                           static=c.storage_class == ci.StorageClass.STATIC, file=self.relpath(f), line=c.location.line,
                                           ptypes=[canon(a.type).spelling for a in c.get_arguments()], noproto=ft.kind == TK.FUNCTIONNOPROTO))
            self.func = c.spelling
            self.func_static = c.storage_class == ci.StorageClass.STATIC
            self.fret = c.result_type
            self.fparams = params
            for ch in c.get_children():
                if ch.kind == K.COMPOUND_STMT:
                    self.visit(ch)
            self.func = None

    def var_decl(self, c):
        if c.is_definition() and c.storage_class != ci.StorageClass.STATIC and c.semantic_parent is not None and c.semantic_parent.kind == K.TRANSLATION_UNIT:
            self.facts.setdefault('vardefs', {})[c.spelling] = canon(c.type).get_size()
        if c.storage_class == ci.StorageClass.EXTERN and not c.is_definition():
            t = canon(c.type)
            name = c.spelling
            if t.get_size() >= 0:
                self.facts['externs'][name] = (t.get_size(), t.kind.name, self.relpath(c.location.file.name), c.location.line)

    def visit_children(self, n):
        for ch in n.get_children():
            self.visit(ch)

    def visit(self, n):
        k = n.kind
        h = self.HANDLERS.get(k)
        if h:
            h(self, n)
        if k == K.VAR_DECL:
            self.var_decl(n)
        self.anc.append(n)
        for ch in n.get_children():
            self.visit(ch)
        self.anc.pop()

    # ------------------------------------------------------------------ context helpers
    def parent_chain(self):
        """Ancestors from the nearest, skipping parentheses, implicit and explicit conversions; returns (parent, wrappers)"""
        wr = []
        for a in reversed(self.anc):
            if a.kind in WRAPPERS or a.kind == K.CSTYLE_CAST_EXPR:
                wr.append(a)
                continue
            return a, wr
        return None, wr

    def dest_of(self, node):
        """Where the value of `node` goes: ('var', key, name, type) | ('field', key, name, type) | ('arg', callee, i, ptype)
        | ('ret', fn) | ('expr', op) | ('init',) | ('other',)."""
        p, wr = self.parent_chain()
        if p is None:
            return ('other',)
        child = wr[-1] if wr else node
        if p.kind == K.VAR_DECL:
            return ('var', ('var',) + loc_of(p), p.spelling, p.type)
        if p.kind in (K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR):
            ch = expr_children(p)
            op = op_of(p)
            if len(ch) == 2 and ch[1].extent == child.extent and op and op.endswith('=') and op not in ('==', '!=', '<=', '>='):
                lhs = strip_impl(ch[0])
                if lhs.kind == K.DECL_REF_EXPR and lhs.referenced is not None:
                    r = lhs.referenced
                    if r.kind == K.PARM_DECL:
                        return ('var', ('var',) + loc_of(r), r.spelling, r.type)
                    return ('var', ('var',) + loc_of(r), r.spelling, r.type)
                if lhs.kind == K.MEMBER_REF_EXPR and lhs.referenced is not None:
                    r = lhs.referenced
                    return ('field', ('field',) + loc_of(r), r.spelling, r.type)
                return ('mem', None, '', lhs.type)
            return ('expr', op)
        if p.kind == K.CALL_EXPR:
            ch = expr_children(p)
            idx = None
            for i, a in enumerate(ch[1:]):
                if a.extent == child.extent:
                    idx = i
            callee = strip_casts(ch[0]) if ch else None
            name = callee.spelling if callee is not None and callee.kind == K.DECL_REF_EXPR else None
            pt = None
            if callee is not None and callee.referenced is not None and idx is not None:
                try:
                    ats = list(canon(callee.referenced.type).argument_types()) if canon(callee.referenced.type).kind == TK.FUNCTIONPROTO else []
                    pt = ats[idx] if idx < len(ats) else None
                except Exception:
                    pt = None
            return ('arg', name, idx, pt)
        if p.kind == K.RETURN_STMT:
            return ('ret', self.func)
        if p.kind == K.INIT_LIST_EXPR:
            return ('init',)
        if p.kind == K.CONDITIONAL_OPERATOR:
            return ('cond',)
        return ('other', p.kind.name)

    # ------------------------------------------------------------------ class 1: pointer truncation
    def src_kind(self, e):
        """What pointer-valued expression e is: 'rom' (N64 ROM/segment symbol), 'ram' (lifted RAM symbol), 'func',
        'n64call' (producer of pseudo-addresses), 'string', 'local' (address of a local), 'ptr'."""
        s = strip_casts(e)
        if s.kind == K.UNARY_OPERATOR and op_of(s) == '&':
            ch = expr_children(s)
            s = strip_casts(ch[0]) if ch else s
        if s.kind == K.DECL_REF_EXPR and s.referenced is not None:
            r = s.referenced
            if r.kind == K.FUNCTION_DECL:
                return 'func', r.spelling
            if r.kind == K.VAR_DECL:
                if rom_or_segment_name(r.spelling) or r.spelling in self.lift.abs:
                    return 'rom', r.spelling
                if OVERLAY_BASE.match(r.spelling):
                    return 'ovl', r.spelling
                if re.fullmatch(r'D_[0-9A-Fa-f]{8}', r.spelling):
                    return 'ram', r.spelling
                if r.storage_class in (ci.StorageClass.AUTO, ci.StorageClass.NONE) and r.semantic_parent is not None and r.semantic_parent.kind == K.FUNCTION_DECL:
                    return 'local', r.spelling
                return 'var', r.spelling
            return 'ptr', r.spelling
        if s.kind == K.STRING_LITERAL:
            return 'string', ''
        if s.kind == K.CALL_EXPR:
            ch = expr_children(s)
            cal = strip_casts(ch[0]) if ch else None
            nm = cal.spelling if cal is not None else ''
            if N64_ADDR_PRODUCERS.match(nm or ''):
                return 'n64call', nm
            return 'call', nm
        if s.kind == K.MEMBER_REF_EXPR:
            return 'member', s.spelling
        return 'ptr', ''

    def conv(self, n):
        t = canon(n.type)
        ch = expr_children(n)
        if len(ch) != 1:
            return
        c = ch[0]
        ct = canon(c.type)
        explicit = n.kind == K.CSTYLE_CAST_EXPR
        # ---- pointer -> narrow integer
        if t.kind in INT_KINDS and t.get_size() < 8 and is_ptrlike(ct):
            self.ptr_to_int(n, c, t, explicit)
        # ---- narrow integer -> pointer
        elif t.kind == TK.POINTER and is_int(ct) and ct.get_size() < 8:
            self.int_to_ptr(n, c, t, ct, explicit)
        # ---- pointer slot reinterpreted as 32-bit ints
        elif explicit and t.kind == TK.POINTER and ct.kind == TK.POINTER:
            self.ptr_cast(n, c, t, ct)

    def ptr_to_int(self, n, c, t, explicit):
        sk, sname = self.src_kind(c)
        dest = self.dest_of(n)
        tsp = t.spelling
        what = {'call': 'the pointer returned by %s()' % sname, 'member': 'a pointer read from field %s' % sname, 'var': 'the pointer %s' % sname,
                'rom': 'an N64 ROM/segment address', 'ovl': 'an overlay base address %s' % sname, 'ram': 'the address of lifted data %s' % sname, 'func': 'the address of function %s' % sname,
                'n64call': 'a pseudo-address from %s' % sname, 'string': 'a string literal', 'local': 'the address of local %s' % sname}.get(sk, 'a host pointer')
        conf = 'high'
        reason = []
        d = dest[0]
        dtxt = ''
        skey = None
        if d in ('var', 'field'):
            dtxt = ' stored in %s %s (%s)' % ('field' if d == 'field' else 'variable', dest[2], canon(dest[3]).spelling)
            skey = kstr(dest[1])
            self.facts['sinks'].append((skey, loc_of(n), sk))
        elif d == 'arg':
            dtxt = ' passed as argument %s of %s' % (dest[2], dest[1] or 'a call')
            if dest[1] and dest[2] is not None:
                skey = kstr(('param', dest[1], dest[2]))
                self.facts['sinks'].append((skey, loc_of(n), sk))
            if dest[1] and N64_ADDR_CONSUMERS.match(dest[1]):
                conf = 'low'
                reason.append('callee takes N64 addresses')
            elif dest[1] and BUFFER_FUNCS.match(dest[1]) and sk == 'rom':
                conf = 'low'
        elif d == 'expr':
            dtxt = ' used in `%s` arithmetic' % dest[1]
            if dest[1] in ('==', '!=', '<', '>', '<=', '>=', '&', '%', '>>', '&&', '||'):
                conf = 'medium'
                reason.append('only inspected, not stored')
        elif d == 'ret':
            dtxt = ' returned from %s' % dest[1]
            skey = kstr(('ret', dest[1]))
            self.facts['sinks'].append((skey, loc_of(n), sk))
        line_txt = self.snippet(*loc_of(n)[:2])
        if sk == 'rom':
            conf = 'low'
            reason.append('ROM/segment address symbol: a 32-bit N64 value by design')
        elif sk == 'ovl':
            conf = 'low'
            reason.append('overlay slot idiom ((u32)&D_8xx00000 & 0x0FF00000) selects a fragment slot')
        elif N64_MACRO_LINE.search(line_txt):
            conf = 'low'
            reason.append('PORT_/SEG address helper macro on the line')
        elif sk == 'n64call':
            conf = 'low'
            reason.append('result of an N64 pseudo-address producer')
        elif sk == 'func' and conf == 'high':
            conf = 'medium'
            reason.append('function address (host code pointers are looked up, not dereferenced as ints)')
        elif sk == 'string':
            conf = 'high'
        why = '%s (%d bytes) truncates %s%s' % (tsp, t.get_size(), what, dtxt)
        if reason:
            why += ' [' + '; '.join(reason) + ']'
        self.emit(CLS_TRUNC, n, why, conf, sub='ptr_to_int', srckind=sk, dest=d, sinkkey=skey)

    def int_to_ptr(self, n, c, t, ct, explicit):
        v = ceval(c)
        s = strip_impl(c)
        if v is not None:
            if v == 0:
                return
            # a constant: an N64 address used as a host pointer (0x80xxxxxx), or a small magic number
            if v >= 0x1000:
                self.emit(CLS_TRUNC, n, 'constant 0x%X used as a host pointer (%s); an N64 address cannot be dereferenced on the host' % (v & 0xFFFFFFFF, t.spelling),
                          'medium' if v >= 0x80000000 or (v & 0xFFFFFFFF) >= 0x80000000 else 'low', sub='const_to_ptr', dest='const')
            return
        sk = 'expr'
        key = None
        what = 'a %d-byte integer expression' % ct.get_size()
        s1 = strip_impl(c)
        if s1.kind == K.CSTYLE_CAST_EXPR:
            ch1 = expr_children(s1)
            if len(ch1) == 1 and is_ptrlike(ch1[0].type):
                return  # (T *)(u32)ptr: reported once, as the pointer-to-int conversion
        s2 = strip_casts(c)
        if s2.kind == K.DECL_REF_EXPR and s2.referenced is not None:
            r = s2.referenced
            if r.kind in (K.VAR_DECL, K.PARM_DECL):
                if r.kind == K.PARM_DECL:
                    sp = r.semantic_parent
                    names = [a.spelling for a in sp.get_arguments()] if sp is not None and sp.kind == K.FUNCTION_DECL else []
                    pidx = names.index(r.spelling) if r.spelling in names else None
                    if pidx is not None:
                        self.facts['uses'].append((kstr(('param', sp.spelling, pidx)), loc_of(n)))
                self.facts['uses'].append((kstr(('var',) + loc_of(r)), loc_of(n)))
                key = kstr(('var',) + loc_of(r))
                what = '%s %s (%s)' % ('parameter' if r.kind == K.PARM_DECL else 'variable', r.spelling, canon(r.type).spelling)
                sk = 'var'
        elif s2.kind == K.MEMBER_REF_EXPR and s2.referenced is not None:
            r = s2.referenced
            self.facts['uses'].append((kstr(('field',) + loc_of(r)), loc_of(n)))
            key = kstr(('field',) + loc_of(r))
            what = 'field %s (%s)' % (r.spelling, canon(r.type).spelling)
            sk = 'field'
        elif s2.kind == K.CALL_EXPR:
            ch = expr_children(s2)
            cal = strip_casts(ch[0]) if ch else None
            nm = cal.spelling if cal is not None else ''
            sk = 'call'
            what = 'the %d-byte result of %s()' % (ct.get_size(), nm or 'a call')
            if nm:
                self.facts['uses'].append((kstr(('ret', nm)), loc_of(n)))
                key = kstr(('ret', nm))
            if N64_ADDR_PRODUCERS.match(nm or ''):
                return
        elif s2.kind in (K.BINARY_OPERATOR, K.UNARY_OPERATOR):
            sk = 'arith'
            what = 'an integer expression (%s)' % ct.spelling
            keys = []
            for d_ in s2.walk_preorder():
                if d_.kind == K.DECL_REF_EXPR and d_.referenced is not None:
                    r_ = d_.referenced
                    if r_.kind == K.VAR_DECL and (rom_or_segment_name(r_.spelling) or r_.spelling in self.lift.abs):
                        return  # arithmetic on a ROM/segment address
                    if r_.kind in (K.VAR_DECL, K.PARM_DECL):
                        keys.append(kstr(('var',) + loc_of(r_)))
                        if r_.kind == K.PARM_DECL:
                            sp = r_.semantic_parent
                            names = [a.spelling for a in sp.get_arguments()] if sp is not None and sp.kind == K.FUNCTION_DECL else []
                            if r_.spelling in names:
                                keys.append(kstr(('param', sp.spelling, names.index(r_.spelling))))
                elif d_.kind == K.MEMBER_REF_EXPR and d_.referenced is not None:
                    keys.append(kstr(('field',) + loc_of(d_.referenced)))
            for kk in keys:
                self.facts['uses'].append((kk, loc_of(n)))
            key = '||'.join(keys) if keys else None
        if self.in_consumer():
            return
        conf = 'medium'
        if N64_MACRO_LINE.search(self.snippet(*loc_of(n)[:2])):
            return
        self.emit(CLS_TRUNC, n, '%s widened to the host pointer %s: an address held in a %d-byte integer' % (what, t.spelling, ct.get_size()),
                  conf, sub='int_to_ptr', srckind=sk, usekey=key)

    def in_consumer(self):
        p, _ = self.parent_chain()
        if p is not None and p.kind == K.CALL_EXPR:
            ch = expr_children(p)
            cal = strip_casts(ch[0]) if ch else None
            if cal is not None and N64_ADDR_CONSUMERS.match(cal.spelling or ''):
                return True
        return False

    def ptr_cast(self, n, c, t, ct):
        """(s32 *)ptrslots: a pointer array or pointer slot read as 32-bit words."""
        tp, cp = canon(t.get_pointee()), canon(ct.get_pointee())
        if tp.kind in INT_KINDS and tp.get_size() == 4 and cp.kind == TK.POINTER:
            self.emit(CLS_TRUNC, n, 'pointer slot(s) of type %s read as %s: 8-byte host pointers seen as 4-byte words' % (cp.spelling, tp.spelling),
                      'medium', sub='slot_as_int')

    # ------------------------------------------------------------------ class 2: byte offsets / strides
    def decompose(self, e, depth=0, root=True):
        """Decompose the address expression e into base + constant byte offset + variable strides.
        Returns dict(base, elem, off, var=[stride bytes or None], unit_bytes: bool (all arithmetic in byte units),
        first_cast: the first explicit pointer type the base was cast to, obj: VAR_DECL if the base is `&var`/array var).
        Loads (a pointer read from memory) end the chain: arithmetic continues on the loaded value."""
        e = strip_impl(e)
        k = e.kind
        t = canon(e.type)
        if depth > 12:
            return None
        if k == K.CSTYLE_CAST_EXPR:
            ch = expr_children(e)
            if len(ch) != 1 or not is_ptrlike(ch[0].type):
                return self.leaf(e)
            r = self.decompose(ch[0], depth + 1, False)
            if r is not None and r.get('first_cast') is None:
                r['first_cast'] = t
            return r
        if k == K.BINARY_OPERATOR and t.kind == TK.POINTER and op_of(e) in ('+', '-'):
            ch = expr_children(e)
            if len(ch) != 2:
                return None
            if is_ptrlike(ch[0].type):
                p, i = ch[0], ch[1]
            elif is_ptrlike(ch[1].type):
                p, i = ch[1], ch[0]
            else:
                return None
            sign = -1 if op_of(e) == '-' else 1
            r = self.decompose(p, depth + 1, False)
            if r is None:
                return None
            unit = tsize(pointee(p.type) if pointee(p.type) is not None else t)
            return self.add_term(r, i, sign, unit)
        if k == K.ARRAY_SUBSCRIPT_EXPR:
            ch = expr_children(e)
            if len(ch) != 2:
                return None
            p, i = (ch[0], ch[1]) if is_ptrlike(ch[0].type) else (ch[1], ch[0])
            if not root and t.kind == TK.POINTER:
                return self.leaf(e)  # a pointer read from an array of pointers: a load
            r = self.decompose(p, depth + 1, False)
            if r is None:
                return None
            r = self.add_term(r, i, 1, tsize(pointee(p.type)))
            if not root:
                # as an operand the subscripted element decays: later arithmetic is in units of its element type
                r['elem'] = canon(t.element_type) if t.kind in (TK.CONSTANTARRAY, TK.INCOMPLETEARRAY) else t
                r['unit_bytes'] = True
                r['units'] = []
            return r
        if k == K.UNARY_OPERATOR:
            op = op_of(e)
            ch = expr_children(e)
            if op == '&' and ch:
                o = strip_impl(ch[0])
                if o.kind == K.ARRAY_SUBSCRIPT_EXPR:
                    return self.decompose(o, depth + 1, True)
                if o.kind == K.DECL_REF_EXPR and o.referenced is not None and o.referenced.kind == K.VAR_DECL:
                    ot = canon(o.type)
                    elem = canon(ot.element_type) if ot.kind in (TK.CONSTANTARRAY, TK.INCOMPLETEARRAY) else ot
                    return dict(base=o, elem=elem, off=0, var=[], unit_bytes=True, obj=o.referenced, whole=ot)
                if o.kind == K.MEMBER_REF_EXPR:
                    ot = canon(o.type)
                    elem = canon(ot.element_type) if ot.kind in (TK.CONSTANTARRAY, TK.INCOMPLETEARRAY) else ot
                    return dict(base=o, elem=elem, off=0, var=[], unit_bytes=True, obj=None, whole=ot)
                if o.kind == K.UNARY_OPERATOR and op_of(o) == '*':
                    ch2 = expr_children(o)
                    return self.decompose(ch2[0], depth + 1, False) if ch2 else None
            return self.leaf(e)
        if k == K.DECL_REF_EXPR and e.referenced is not None and e.referenced.kind == K.VAR_DECL and is_arr(e.type):
            return dict(base=e, elem=canon(t.element_type), off=0, var=[], unit_bytes=True, obj=e.referenced, whole=t)
        return self.leaf(e)

    def leaf(self, e):
        t = canon(e.type)
        if t.kind == TK.POINTER:
            return dict(base=e, elem=canon(t.get_pointee()), off=0, var=[], unit_bytes=True, obj=None, whole=None)
        if t.kind in (TK.CONSTANTARRAY, TK.INCOMPLETEARRAY):
            return dict(base=e, elem=canon(t.element_type), off=0, var=[], unit_bytes=True, obj=None, whole=t)
        return None

    def add_term(self, r, i, sign, unit):
        r = dict(r)
        r['var'] = list(r['var'])
        if unit != 1:
            r['unit_bytes'] = False
            r['units'] = list(r.get('units', [])) + [unit]
        const, strides = linear(i)
        r['off'] += sign * const * unit
        for c in strides:
            r['var'].append((unit * c) if c is not None else None)
        return r

    def is_outermost(self):
        """Whether the pointer arithmetic node being visited is not itself an operand of further pointer arithmetic."""
        p, wr = self.parent_chain()
        if p is None:
            return True
        if p.kind == K.BINARY_OPERATOR and canon(p.type).kind == TK.POINTER and op_of(p) in ('+', '-'):
            return False
        if p.kind == K.ARRAY_SUBSCRIPT_EXPR:
            ch = expr_children(p)
            child = wr[-1] if wr else None
            if ch and child is not None and ch[0].extent == child.extent:
                return False
        return True

    def ptr_arith(self, n):
        t = canon(n.type)
        if t.kind != TK.POINTER or op_of(n) not in ('+', '-'):
            return
        self.typed_recast(n)
        if not self.is_outermost():
            return
        self.addr_site(n)

    def subscript(self, n):
        if not self.is_outermost():
            return
        ch = expr_children(n)
        if len(ch) == 2 and (is_ptrlike(ch[0].type) or is_ptrlike(ch[1].type)):
            self.addr_site(n)

    def access_type(self, n):
        """The type the address is converted to / dereferenced as: the nearest explicit cast to a pointer, else the
        subscript element type."""
        if n.kind == K.ARRAY_SUBSCRIPT_EXPR:
            return canon(n.type)
        p, wr = self.parent_chain()
        for w in wr:
            if w.kind == K.CSTYLE_CAST_EXPR and canon(w.type).kind == TK.POINTER:
                return canon(canon(w.type).get_pointee())
        for w in wr:
            if canon(w.type).kind == TK.POINTER:
                return canon(canon(w.type).get_pointee())
        return None

    def typed_recast(self, n):
        """(T *)(p + K): the arithmetic runs on elements of p's pointee type, then the result is reinterpreted as another
        type. The N64 code meant K bytes (#172: *(u16 *)(*player_slot + 2) stepped two whole UiNodes)."""
        ch = expr_children(n)
        if len(ch) != 2:
            return
        if is_ptrlike(ch[0].type):
            p, i = ch[0], ch[1]
        elif is_ptrlike(ch[1].type):
            p, i = ch[1], ch[0]
        else:
            return
        pt = pointee(p.type)
        if pt is None or pt.kind == TK.VOID:
            return
        unit = tsize(pt)
        if unit == 1:
            return
        K_ = ceval(i)
        if K_ is None or K_ == 0:
            return
        if op_of(n) == '-':
            K_ = -K_
        # the cast that reinterprets the result
        pp, wr = self.parent_chain()
        acc = None
        for w in wr:
            if w.kind == K.CSTYLE_CAST_EXPR and canon(w.type).kind == TK.POINTER:
                acc = canon(canon(w.type).get_pointee())
                break
        if acc is None or acc.kind == TK.VOID:
            return
        if acc.kind == pt.kind and acc.get_size() == pt.get_size() and (acc.kind != TK.RECORD or acc.spelling == pt.spelling):
            return  # same type, or same-shaped scalar: ordinary element arithmetic
        if acc.get_size() == unit and pt.kind not in (TK.RECORD,):
            return
        isrec = pt.kind in (TK.RECORD, TK.POINTER, TK.CONSTANTARRAY)
        if abs(K_) < unit:
            conf = 'high' if isrec else 'medium'
        else:
            conf = 'medium' if isrec else 'low'
        self.emit(CLS_OFFSET, n, '%s* + %d steps %d byte(s) per unit, then the result is read as %s: the constant is an N64 byte offset (u8* arithmetic was meant)'
                  % (pt.spelling, K_, unit, acc.spelling), conf, sub='typed_recast')

    def addr_site(self, n):
        r = self.decompose(n)
        if r is None:
            return
        elem = r['elem']
        acc = self.access_type(n)
        if r['off'] >= 0:
            self.note_param_use(r['base'], r['off'] + (tsize(acc) if acc is not None else 1))
        self.extern_offsets(n, r, acc)
        if r['unit_bytes'] or all(u == 1 for u in r.get('units', [])):
            self.byte_offsets(n, r, elem, acc)

    def host_exact(self, t, off):
        """Whether `off` is exactly the host offset where some leaf member of t starts."""
        t = canon(t)
        if t.kind == TK.CONSTANTARRAY:
            es = tsize(t.element_type)
            if off % es == 0 and off // es < t.element_count:
                return self.host_exact(t.element_type, off % es)
            return self.host_exact(t.element_type, off % es) if es and off // es < t.element_count else False
        if t.kind == TK.RECORD:
            for f in t.get_fields():
                ho = f.get_field_offsetof() // 8
                ft = canon(f.type)
                sz = tsize(ft)
                if ho <= off < ho + max(sz, 1):
                    if ft.kind in (TK.RECORD, TK.CONSTANTARRAY):
                        if self.host_exact(ft, off - ho):
                            return True
                    elif off == ho:
                        return True
            return False
        return off == 0

    def byte_offsets(self, n, r, elem, acc):
        lay = self.lay
        off = r['off']
        bn = self.name_of(r['base'])
        strides = [s for s in r['var'] if s]
        # strides over arrays of host structs / pointers
        if elem.kind in (TK.RECORD, TK.POINTER):
            hs = tsize(elem)
            n64 = lay.n64_size(elem)
            for s in strides:
                if s == n64 and hs != s:
                    self.emit(CLS_OFFSET, n, 'byte stride 0x%X is the N64 size of %s, the host element is 0x%X bytes (base %s)' % (s, elem.spelling, hs, bn),
                              'high', sub='stride')
        # constant offsets into host structs
        if elem.kind == TK.RECORD and lay.differs(elem) and off > 0:
            n64 = lay.n64_size(elem)
            if strides and not any(s == n64 for s in strides):
                return  # the constant is relative to a different (inner) element: not mappable
            if off >= n64 and not strides:
                return
            m = lay.map_offset(elem, off)
            if m is None:
                return
            host, desc, exact = m
            if host == off:
                return
            if self.host_exact(elem, off) and not exact:
                return  # the offset is already a host member offset: the code was adapted
            self.emit(CLS_OFFSET, n, 'byte offset 0x%X into %s is member %s at host offset 0x%X (the N64 field offset no longer matches; %s has pointer-sized members before it)'
                      % (off, elem.spelling, desc, host, elem.spelling), 'high' if exact else 'medium', sub='offset')
        elif elem.kind in INT_KINDS or elem.kind == TK.VOID:
            # an untyped base: a pointer-typed access at an N64 offset
            if acc is not None and acc.kind == TK.POINTER and not r['var'] and r.get('first_cast') is not None and off % 8 != 0:
                self.emit(CLS_OFFSET, n, 'pointer-typed access (%s) at N64 byte offset 0x%X of an untyped block: an 8-byte host pointer at a 4-byte aligned offset overlaps its neighbour' % (acc.spelling, off),
                          'medium', sub='slot_offset')
            elif acc is not None and acc.kind == TK.POINTER and any(s == 4 for s in strides):
                self.emit(CLS_OFFSET, n, 'pointer array indexed with the N64 stride 4 (element %s is 8 bytes on the host)' % acc.spelling, 'high', sub='stride')

    def note_param_use(self, base, end):
        b = strip_casts(base)
        if self.func and b.kind == K.DECL_REF_EXPR and b.referenced is not None and b.referenced.kind == K.PARM_DECL \
                and b.referenced.spelling in self.fparams:
            self.facts['paramuse'].append((self.func, self.fparams.index(b.referenced.spelling), end))

    def name_of(self, e):
        s = strip_casts(e)
        return s.spelling or s.kind.name

    # ------------------------------------------------------------------ class 4: extern buffers
    def extern_vars(self, r):
        o = r.get('obj')
        if o is not None and o.kind == K.VAR_DECL and o.storage_class == ci.StorageClass.EXTERN:
            return o
        return None

    def bound_of(self, o):
        """(bound, source): host bytes the lift reserves for the extern (None if the port defines it elsewhere)."""
        name = o.spelling
        b = self.lift.bound(name)
        if b is not None:
            return b, 'lifted storage'
        return None, None

    def xcheck(self, name, need):
        return dict(sym=name, need=need)

    def extern_offsets(self, n, r, acc):
        o = self.extern_vars(r)
        if o is None:
            return
        name = o.spelling
        bound, src = self.bound_of(o)
        if bound is None or bound <= 0 or rom_or_segment_name(name) or name in self.lift.abs:
            return
        accsz = tsize(acc) if acc is not None else 1
        off = r['off']
        if n.kind != K.ARRAY_SUBSCRIPT_EXPR and acc is None and off == bound and not r['var']:
            return  # a one-past-the-end address (loop end marker), not an access
        if off >= 0 and off + accsz > bound:
            nxt = self.lift.sym_at(name, off)
            self.emit(CLS_EXTERN, n, '%s is addressed at +0x%X (%d bytes) but %s holds only %d bytes%s' % (
                name, off, accsz, src, bound, ('; that offset is %s in the N64 layout (a separately lifted object)' % nxt) if nxt else ''),
                'high', sub='offset_past_end', **self.xcheck(name, off + accsz))
        for s in r['var']:
            if s is not None and s >= bound and bound < 0x10000:
                self.emit(CLS_EXTERN, n, '%s is indexed with stride 0x%X but %s holds only %d bytes' % (name, s, src, bound),
                          'high', sub='stride_past_end', **self.xcheck(name, s + 1))

    def member_access(self, n):
        """((T *)&extern)->field / extern.field past the end of the extern's lifted storage."""
        p, _ = self.parent_chain()
        if p is not None and p.kind == K.MEMBER_REF_EXPR:
            return  # not the outermost member of a chain
        off, t, base = 0, None, n
        while True:
            b = strip_impl(base)
            if b.kind == K.MEMBER_REF_EXPR:
                fd = b.referenced
                if fd is None or fd.kind != K.FIELD_DECL:
                    return
                if t is None:
                    t = canon(fd.type)
                off += fd.get_field_offsetof() // 8
                ch = expr_children(b)
                if not ch:
                    return
                base = ch[0]
                bb = strip_impl(base)
                if bb.kind == K.ARRAY_SUBSCRIPT_EXPR:
                    c2 = expr_children(bb)
                    if len(c2) != 2:
                        return
                    iv = ceval(c2[1])
                    esz = tsize(canon(bb.type))
                    off += (iv or 0) * esz
                    base = c2[0]
                continue
            break
        b = strip_impl(base)
        if t is None:
            return
        # arrow access: b is a pointer expression; dot access: b is the object
        if canon(b.type).kind == TK.POINTER:
            r = self.decompose(b, 0, False)
        elif b.kind == K.DECL_REF_EXPR and b.referenced is not None and b.referenced.kind == K.VAR_DECL:
            r = dict(base=b, elem=canon(b.type), off=0, var=[], obj=b.referenced)
        else:
            return
        if r is None:
            return
        self.note_param_use(r['base'], r['off'] + off + tsize(t))
        o = self.extern_vars(r)
        if o is None:
            return
        name = o.spelling
        bound, src = self.bound_of(o)
        if bound is None or rom_or_segment_name(name) or name in self.lift.abs:
            return
        end = r['off'] + off + tsize(t)
        if r['var']:
            return
        if end > bound:
            self.emit(CLS_EXTERN, n, 'member at +0x%X (%d bytes) of %s is past the %d bytes of %s' % (r['off'] + off, tsize(t), name, bound, src),
                      'high', sub='member_past_end', **self.xcheck(name, end))

    def extern_cast_or_arg(self, n, c, t, how, callee=None, argi=None, call=None):
        """c is an expression whose pointer value is `&extern` / an extern array, passed to a call."""
        r = self.decompose(c, 0, False)
        if r is None:
            return
        o = self.extern_vars(r)
        if o is None or r['off'] != 0 or r['var']:
            return
        name = o.spelling
        if rom_or_segment_name(name) or name in self.lift.abs:
            return
        bound, src = self.bound_of(o)
        if bound is None:
            return
        ot = canon(o.type)
        if ot.kind in (TK.CONSTANTARRAY,) and ot.get_size() >= bound:
            return
        if callee and argi is not None:
            f_, l_, c_ = loc_of(n)
            self.facts['externargs'].append(dict(callee=callee, idx=argi, sym=name, bound=bound, src=src, file=self.relpath(f_), line=l_, col=c_,
                                                 function=self.func or '', snippet=self.snippet(f_, l_), in_scope=self.in_scope(f_)))
        gap = self.lift.gap.get(name)
        buf = bool(callee and BUFFER_FUNCS.match(callee))
        size_arg = None
        if call is not None:
            for a in expr_children(call)[1:]:
                v = ceval(a)
                if v is not None and v > bound and buf:
                    size_arg = v
        has_const_size = False
        if call is not None and buf:
            has_const_size = any(ceval(a) is not None and ceval(a) > 1 for a in expr_children(call)[1:])
        evidence = []
        if size_arg:
            evidence.append('a size argument 0x%X exceeds the %d byte(s) %s holds' % (size_arg, bound, src))
        elif gap is not None and gap > max(bound, 8) and not has_const_size:
            evidence.append('the next N64 symbol is 0x%X bytes after it, so the object spans more than its %d byte(s)' % (gap, bound))
        if not evidence:
            return
        scalar = ot.kind not in (TK.CONSTANTARRAY, TK.INCOMPLETEARRAY)
        if size_arg:
            conf = 'high'
        elif scalar and buf:
            conf = 'high'
        elif scalar:
            conf = 'medium'
        else:
            conf = 'low'  # an array: the N64 gap may hold unnamed data, it is weak evidence
        self.emit(CLS_EXTERN, n, '%s (%s, %s holds %d byte(s)) is passed to %s as a buffer: %s' % (name, ot.spelling, src, bound, callee or 'a call', '; '.join(evidence)),
                  conf, sub='buffer_arg', **self.xcheck(name, (size_arg or (gap or 0)) ))

    # ------------------------------------------------------------------ class 3 + 5: calls
    def call(self, n):
        ch = expr_children(n)
        if not ch:
            return
        callee = strip_casts(ch[0])
        args = ch[1:]
        name = callee.spelling if callee.kind == K.DECL_REF_EXPR else None
        ref = callee.referenced if callee.kind == K.DECL_REF_EXPR else None
        if name and ref is not None and ref.kind == K.FUNCTION_DECL:
            ft = canon(ref.type)
            noproto = ft.kind == TK.FUNCTIONNOPROTO
            ptypes = []
            if ft.kind == TK.FUNCTIONPROTO:
                try:
                    ptypes = [canon(a).spelling for a in ft.argument_types()]
                except Exception:
                    pass
            floats = [i for i, a in enumerate(args) if noproto and canon(strip_impl(a).type).kind == TK.FLOAT]
            f, line, col = loc_of(n)
            self.facts['calls'].append(dict(name=name, nargs=len(args), noproto=noproto, nparams_decl=len(ptypes) if ft.kind == TK.FUNCTIONPROTO else None,
                                            file=self.relpath(f), line=line, col=col, function=self.func or '', static=ref.storage_class == ci.StorageClass.STATIC,
                                            snippet=self.snippet(f, line), floats=floats, in_scope=self.in_scope(f)))
            # &extern passed as an argument; a parameter passed on to another function
            for i, a in enumerate(args):
                if self.func and (canon(a.type).kind == TK.POINTER):
                    rr = self.decompose(a, 0, False)
                    if rr is not None and rr['off'] >= 0:
                        b_ = strip_casts(rr['base'])
                        if b_.kind == K.DECL_REF_EXPR and b_.referenced is not None and b_.referenced.kind == K.PARM_DECL and b_.referenced.spelling in self.fparams:
                            self.facts['paramflow'].append((self.func, self.fparams.index(b_.referenced.spelling), name, i, rr['off']))
                s = strip_casts(a)
                if canon(a.type).kind == TK.POINTER or is_arr(a.type):
                    self.extern_cast_or_arg(n, a, canon(a.type), 'arg', callee=name, argi=i, call=n)
        if name in ALLOCATORS:
            self.alloc(n, name, args)

    def alloc(self, n, name, args):
        idx = ALLOCATORS[name]
        if idx < 0 or idx >= len(args):
            return
        size = strip_impl(args[idx])
        dest = self.alloc_dest(n)
        if dest is None:
            return
        T = dest
        lay = self.lay
        sz = ceval(size)
        elem = T
        if elem.kind == TK.VOID or (elem.kind in INT_KINDS and elem.get_size() == 1):
            return
        hs = tsize(elem)
        n64 = lay.n64_size(elem) if elem.kind in (TK.RECORD, TK.POINTER, TK.CONSTANTARRAY) else hs
        isptr = elem.kind == TK.POINTER
        if sz is not None:
            if sz <= 0:
                return
            if sz < hs:
                self.emit(CLS_ALLOC, n, '%s(0x%X) assigned to %s*: sizeof(%s) is 0x%X on the host (0x%X on the N64)' % (name, sz, elem.spelling, elem.spelling, hs, n64),
                          'high', sub='const_small')
            elif isptr and sz % 8 != 0:
                self.emit(CLS_ALLOC, n, '%s(0x%X) holds pointers (%s*), 8 bytes each on the host: not a multiple of 8' % (name, sz, elem.spelling), 'high', sub='ptr_array')
            return
        base, c = mul_const(size)
        if c is not None:
            if isptr and c == 4:
                self.emit(CLS_ALLOC, n, '%s(count * 4) holds pointers (%s*), 8 bytes each on the host' % (name, elem.spelling), 'high', sub='ptr_array')
            elif elem.kind == TK.RECORD and c < hs:
                self.emit(CLS_ALLOC, n, '%s(count * 0x%X): sizeof(%s) is 0x%X on the host%s' % (name, c, elem.spelling, hs, ' (the N64 size)' if c == n64 else ''),
                          'high' if c == n64 or lay.differs(elem) else 'medium', sub='elem_size')
            return
        # header + payload: (x + C)
        s2 = strip_impl(size)
        if s2.kind == K.BINARY_OPERATOR and op_of(s2) == '+':
            kids = expr_children(s2)
            cv = [ceval(k_) for k_ in kids]
            if len(kids) == 2 and (cv[0] is None) != (cv[1] is None):
                C = cv[0] if cv[1] is None else cv[1]
                if elem.kind == TK.RECORD:
                    fl = lay.fields(elem)
                    if fl and canon(fl[-1][3]).kind in (TK.CONSTANTARRAY, TK.INCOMPLETEARRAY):
                        last_host = fl[-1][2]
                        if C < last_host:
                            self.emit(CLS_ALLOC, n, '%s(len + 0x%X): the header of %s is 0x%X bytes on the host (variable part starts at +0x%X; the N64 offset is 0x%X)'
                                      % (name, C, elem.spelling, last_host, last_host, fl[-1][1]), 'high' if C == fl[-1][1] else 'medium', sub='header_size')

    def alloc_dest(self, n):
        """Pointee type the allocation result is converted to (None if unknown)."""
        p, wr = self.parent_chain()
        for w in wr:
            if canon(w.type).kind == TK.POINTER and w.kind == K.CSTYLE_CAST_EXPR:
                return canon(canon(w.type).get_pointee())
        for w in wr:
            wt = canon(w.type)
            if wt.kind == TK.POINTER and canon(wt.get_pointee()).kind != TK.VOID:
                return canon(wt.get_pointee())
        d = self.dest_of(n)
        t = None
        if d[0] in ('var', 'field', 'mem'):
            t = d[3]
        elif d[0] == 'arg':
            t = d[3]
        elif d[0] == 'ret' and getattr(self, 'fret', None) is not None:
            t = self.fret
        if t is None:
            return None
        t = canon(t)
        if t.kind != TK.POINTER:
            return None
        return canon(t.get_pointee())

    # ------------------------------------------------------------------ casts and conversions
    def cast_expr(self, n):
        self.conv(n)
        t = canon(n.type)
        ch = expr_children(n)
        if t.kind == TK.POINTER and len(ch) == 1 and canon(t.get_pointee()).kind == TK.RECORD:
            r = self.decompose(ch[0], 0, False)
            o = self.extern_vars(r) if r else None
            if o is not None and r['off'] == 0 and not r['var'] and not rom_or_segment_name(o.spelling):
                bound, src = self.bound_of(o)
                need = tsize(t.get_pointee())
                if bound is not None and need > bound:
                    self.emit(CLS_EXTERN, n, '&%s (%d bytes of %s) is cast to %s, which is %d bytes: the object is larger than its storage' % (o.spelling, bound, src, t.spelling, need),
                              'medium', sub='cast_larger', **self.xcheck(o.spelling, need))

    def unexposed(self, n):
        self.conv(n)

    HANDLERS = {}


def self_unit_mismatch(a, b):
    return a.get_size() != b.get_size()


TUScan.HANDLERS = {
    K.CSTYLE_CAST_EXPR: TUScan.cast_expr,
    K.UNEXPOSED_EXPR: TUScan.unexposed,
    K.BINARY_OPERATOR: TUScan.ptr_arith,
    K.ARRAY_SUBSCRIPT_EXPR: TUScan.subscript,
    K.CALL_EXPR: TUScan.call,
    K.MEMBER_REF_EXPR: TUScan.member_access,
}


def linear(e):
    """Split an integer index expression into (constant, [constant multiplier of each variable term or None])."""
    e = strip_casts(e)
    v = ceval(e)
    if v is not None:
        return v, []
    if e.kind == K.BINARY_OPERATOR and op_of(e) in ('+', '-'):
        ch = expr_children(e)
        if len(ch) == 2:
            c1, s1 = linear(ch[0])
            c2, s2 = linear(ch[1])
            if op_of(e) == '-':
                return c1 - c2, s1 + s2
            return c1 + c2, s1 + s2
    _, c = mul_const(e)
    return 0, [c]


def scan_one(job):
    path, args, root, lift_path = job
    s = TUScan(path, args, root, lift_path)
    try:
        s.run()
    except Exception as e:  # keep scanning the other files
        import traceback
        s.err = (s.err or '') + ' ' + traceback.format_exc()[-400:]
    return dict(path=path, findings=s.findings, facts=s.facts, err=s.err)
