#!/usr/bin/env python3
"""Generate the data lifter tables (src/port/generated/lift_*.{c,S}).

Stadium Zero's decomp keeps most data, rodata and bss in assembly: the C code only declares the symbols
(`extern s32 D_8006F3E0[];`) and the linker scripts PROVIDE their addresses. The host build has no such data, so the
port defines storage for every one of these symbols here and the runtime (src/port/data_lift.c) fills it from the
user's ROM: byte order swapped, pointers widened and relocated to host addresses, function pointers mapped to the
statically linked functions. Nothing ROM-derived is generated: only names, addresses and type layouts.

Inputs:
  syms.json   per-image symbol map of the decomp build (tools/lift/read_maps.py)
  decls.json  types of the extern declarations and definitions (tools/lift/collect_decls.py, libclang)
  nm.txt      `nm` of libstadium_game.a (which names are host functions / defined data)
  undef.txt   names the game objects reference but do not define

Type rules: the N64 layout is ILP32 big-endian (pointer = 4 bytes, MIPS o32 alignment and bitfield rules); the host
layout is what clang computed. Unions lift their pointer member when one overlaps a 32-bit scalar (MAYBEPTR: the
runtime relocates the word only if it is an address it knows), else their largest member.
"""
import json, sys, bisect, collections, re, hashlib

K_SCALAR, K_PTR, K_FNPTR, K_MAYBEPTR, K_REC, K_BITS, K_RAW = range(7)


# libultraship records that extend the N64's: only their first fields exist on the N64 (OSContPad gained gyro and
# right-stick fields), so the N64 size and layout come from those (gControllerPads[4] is 24 bytes, not 4 x 0x24).
# Game records with a host-only tail work the same way (unk_D_84390240: sBattleScene's room for a DMA overrun).
N64_FIELDS = {'OSContPad': 4, 'unk_D_84390240': 4}
# Data symbols declared as one object whose gap to the next symbol is other, unnamed data: as the gap rule would size
# them, pointers into that tail land in storage laid out for the wrong type. Kept to the declaration, the tail is lifted
# lazily as each pointer's pointee type.
DECLARED_ONLY = {
    'D_8218B63C',  # one Vec3f (B-roll camera target), then the battle message strings that D_8218C6F0.. point at
    'D_8A11FC18',  # the Pokédex preview frame's image header, then Red's habitat encounter records (sRedEncounters)
}

# One N64 scratch region is reused by many effect layouts. Its named TrailPool
# declaration covers only 0x1B00 bytes; grid effects and the reset routine use
# the full 0x5C90-byte region. Reserve room for host pointer/alignment expansion
# without changing the symbol's N64 extent or aliases into neighbouring data.
STORAGE_CAPACITY = {'sBattleVfxSharedArena': 0x5C90 * 2}


def storage_capacity(symbol, host_size):
    return max(host_size, STORAGE_CAPACITY.get(symbol, 0), 1)


def text_addrs():
    """N64 addresses of the game's strings (the addr column of translations/ai.csv: link addresses only, no ROM data)."""
    import csv, os
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'translations', 'ai.csv')
    out = set()
    if os.path.exists(path):
        with open(path, encoding='utf-8', newline='') as f:
            for row in csv.DictReader(f):
                for x in (row.get('addr') or '').split():
                    out.add(int(x, 16))
    return out


def align_up(x, a):
    return (x + a - 1) // a * a


class Gen:
    def __init__(s, types):
        s.rtypes = types          # record id -> clang record description
        s.ids = {}                # type key -> index
        s.tab = []                # [ (key, n64size, hostsize, n64align, ops) ]
        s.n64cache = {}
        s.warn = collections.Counter()

    # ---- layouts -------------------------------------------------------------------------------------------------
    def key(s, t):
        k = t['k']
        if k == 's': return 's%d%s' % (t['size'], 's' if t['sg'] else 'u')
        if k == 'f': return 'f%d' % t['size']
        # the pointee is part of the key: a top-level pointer symbol's type decides how lazily lifted pointee data is
        # read (a char* sharing 'p' with a GfxImage* lifted its strings as s16 fields, byte-swapped)
        if k == 'ptr': return 'p:' + (s.key(t['to']) if t.get('to') and t['to']['k'] not in ('void', 'opaque', 'function') else '?')
        if k == 'fnptr': return 'fp'
        if k == 'iptr': return 'ip'
        if k == 'rec': return 'r:' + t['id']
        if k == 'array': return 'a%s[%s]' % (s.key(t['of']), t['n'])
        return k + ':' + t.get('name', '')

    def n64(s, t):
        """(size, align) on the N64."""
        k = t['k']
        if k in ('s', 'f'): return t['size'], t['size']
        if k in ('ptr', 'fnptr', 'iptr'): return 4, 4
        if k == 'array':
            sz, al = s.n64(t['of'])
            return sz * (t['n'] or 0), al
        if k == 'rec':
            return s.n64rec(t['id'])[:2]
        return 0, 1

    def host(s, t):
        k = t['k']
        if k in ('s', 'f'): return t['size'], t['size']
        if k in ('ptr', 'fnptr', 'iptr'): return 8, 8
        if k == 'array':
            sz, al = s.host(t['of'])
            return sz * (t['n'] or 0), al
        if k == 'rec':
            r = s.rtypes[t['id']]
            return r['size'], r['align']
        return 0, 1

    def n64rec(s, rid):
        """(size, align, [n64 bit offset per field]) of a record on the N64."""
        if rid in s.n64cache: return s.n64cache[rid]
        r = s.rtypes[rid]
        offs = []
        nm = (r.get('name') or '').replace('struct ', '')
        fields = r['fields'][:N64_FIELDS[nm]] if nm in N64_FIELDS else r['fields']
        if r['k'] == 'union':
            size = al = 1
            for f in r['fields']:
                fs, fa = s.n64(f['t'])
                offs.append(0); size = max(size, fs); al = max(al, fa)
            res = (align_up(size, al), al, offs)
        else:
            bit = 0; al = 1
            for f in fields:
                fs, fa = s.n64(f['t'])
                al = max(al, fa)
                if 'w' in f:
                    unit = fs * 8
                    if f['w'] == 0:
                        bit = align_up(bit, unit)
                    elif bit // unit != (bit + f['w'] - 1) // unit:
                        bit = align_up(bit, unit)
                    offs.append(bit); bit += f['w']
                else:
                    bit = align_up(bit, fa * 8)
                    offs.append(bit); bit += fs * 8
            res = (align_up(align_up(bit, 8) // 8, al), al, offs)
        s.n64cache[rid] = res
        return res

    def has_ptr(s, t, seen=()):
        k = t['k']
        if k in ('ptr', 'fnptr', 'iptr'): return True
        if k == 'array': return s.has_ptr(t['of'], seen)
        if k == 'rec':
            if t['id'] in seen: return False
            return any(s.has_ptr(f['t'], seen + (t['id'],)) for f in s.rtypes[t['id']]['fields'])
        return False

    # ---- type table ----------------------------------------------------------------------------------------------
    def tid(s, t):
        """Index of a type in the table (ops filled lazily so recursive pointers terminate)."""
        if t is None or t['k'] in ('void', 'opaque', 'function'): return -1
        if t['k'] == 'array' and not t['n']: t = t['of']
        key = s.key(t)
        if key in s.ids: return s.ids[key]
        i = len(s.tab)
        s.ids[key] = i
        s.tab.append(None)
        n64s, n64a = s.n64(t)
        hs, ha = s.host(t)
        ops = []
        s.emit(t, 0, 0, ops)
        s.tab[i] = (key, n64s, hs, n64a, s.coalesce(ops))
        return i

    def emit(s, t, n, h, ops, count=1, ns=0, hs=0):
        """Append the ops of type t placed at n64 offset n / host offset h, repeated count times."""
        k = t['k']
        if k in ('s', 'f'):
            ops.append([K_SCALAR, n, h, t['size'], count, ns or t['size'], hs or t['size'], -1, 0, 0, 0, 0])
        elif k == 'ptr':
            ops.append([K_PTR, n, h, 4, count, ns or 4, hs or 8, s.tid(t['to']) if t['to'] else -1, 0, 0, 0, 0])
        elif k == 'iptr':  # an address-sized integer: relocated when it holds a link address
            ops.append([K_MAYBEPTR, n, h, 4, count, ns or 4, hs or 8, -1, 0, 0, 0, 0])
        elif k == 'fnptr':
            ops.append([K_FNPTR, n, h, 4, count, ns or 4, hs or 8, -1, 0, 0, 0, 0])
        elif k == 'array':
            if not t['n']: return
            en, _ = s.n64(t['of']); eh, _ = s.host(t['of'])
            if count == 1:
                s.emit(t['of'], n, h, ops, t['n'], en, eh)
            else:
                ops.append([K_REC, n, h, 0, count, ns, hs, s.tid(t), 0, 0, 0, 0])
        elif k == 'rec':
            if count != 1:
                ops.append([K_REC, n, h, 0, count, ns, hs, s.tid(t), 0, 0, 0, 0])
                return
            r = s.rtypes[t['id']]
            _, _, noffs = s.n64rec(t['id'])
            if r['k'] == 'union':
                f = s.pick_union(r)
                if f == 'maybeptr':
                    ops.append([K_MAYBEPTR, n, h, 4, 1, 4, 8, -1, 0, 0, 0, 0])
                elif f is not None:
                    s.emit(f['t'], n, h, ops)
                return
            for f, nb in zip(r['fields'], noffs):
                if 'w' in f:
                    if f['w'] == 0: continue
                    unit = s.n64(f['t'])[0]
                    sg = 1 if f['t'].get('sg') else 0
                    ops.append([K_BITS, n + nb // 8 // unit * unit, h + f['bit'] // 8 // unit * unit, unit, 1, unit,
                                unit, -1, nb % (unit * 8), f['bit'] % (unit * 8), f['w'], sg])
                else:
                    s.emit(f['t'], n + nb // 8, h + f['bit'] // 8, ops)
        else:
            s.warn['field of kind ' + k] += 1

    def pick_union(s, r):
        fs = r['fields']
        if not fs: return None
        if r.get('name') == 'Color_RGBA8_u32':
            # numeric 0xRRGGBBAA, the form the game code writes (color.h orders the bytes to match on the host)
            for f in fs:
                if f.get('name') == 'rgba': return f
        if any(f['t']['k'] in ('ptr', 'fnptr') for f in fs) and any(
                f['t']['k'] == 's' and f['t']['size'] == 4 for f in fs):
            return 'maybeptr'
        best = None; bs = -1
        for f in fs:
            sz = s.n64(f['t'])[0] + (1 if s.has_ptr(f['t']) else 0)
            if sz > bs: best, bs = f, sz
        return best

    @staticmethod
    def coalesce(ops):
        out = []
        for o in ops:
            p = out[-1] if out else None
            if (p and p[0] == K_SCALAR and o[0] == K_SCALAR and p[3] == o[3] and o[4] == 1 and
                    p[5] == p[3] and p[6] == p[3] and o[1] == p[1] + p[4] * p[3] and o[2] == p[2] + p[4] * p[3]):
                p[4] += 1
                continue
            out.append(list(o))
        return out

    # ---- offset translation (generation time, for aliases into the middle of a symbol) ---------------------------
    def translate(s, ti, off, w=None):
        # w: N64 width of the alias's scalar, when it is one. A narrower scalar inside a byte-swapped wider one starts
        # at the host address of its last N64 byte (D_8AF2BDC6, the low u16 of the u32 counter D_8AF2BDC4: +0, not +1)
        key, n64s, hs, _, ops = s.tab[ti]
        if n64s and off >= n64s:
            return (off // n64s) * hs + s.translate(ti, off % n64s, w)
        for o in ops:
            kind, n, h, size, count, ns, hst, sub = o[:8]
            if kind == K_REC:
                ext = ns * count
                if n <= off < n + ext:
                    i = (off - n) // ns
                    return h + i * hst + s.translate(sub, (off - n) % ns, w)
            else:
                ext = ns * (count - 1) + size
                if n <= off < n + ext:
                    i = (off - n) // ns; r = (off - n) % ns
                    if r >= size: return None
                    if kind == K_SCALAR:
                        if w and w > 1 and r and r + w <= size: return h + i * hst + (size - r - w)
                        return h + i * hst + (size - 1 - r if r else 0)
                    if kind in (K_PTR, K_FNPTR, K_MAYBEPTR): return h + i * hst + (r if r == 0 else 0)
                    return h + i * hst + r
        return None


def strip_line(key):
    """A type key without the source line of its declaration (`@fragment52.h:107` -> `@fragment52.h`)."""
    return re.sub(r'(@[^@:\[\]]+):\d+', r'\1', key)


def type_names(tab):
    """Stable C names for the type table: LT_ + a hash of the type key without its source line, so a type keeps its
    name when its header gains lines. Keys that only differ by line (two anonymous records in one header) are told
    apart by their full key, in sorted order."""
    groups = collections.defaultdict(list)
    for i, t in enumerate(tab):
        groups[strip_line(t[0])].append(i)
    names = [None] * len(tab)
    for k, ids in groups.items():
        base = 'LT_' + hashlib.sha1(k.encode()).hexdigest()[:10]
        if len(ids) == 1:
            names[ids[0]] = base
        else:
            for n, i in enumerate(sorted(ids, key=lambda i: tab[i][0])):
                names[i] = '%s_%d' % (base, n)
    return names


def main():
    syms_p, decls_p, nm_p, undef_p, out_c, out_s = sys.argv[1:7]
    # names the host already defines (libultraship, src/port, the game library): never given storage here
    HOST_LIBC = {'bcmp', 'bcopy', 'bzero', 'memcmp', 'memcpy', 'memmove', 'memset', 'strlen', 'strcpy', 'strcmp',
                 'strncpy', 'strchr', 'sprintf', 'printf', 'abs', 'sqrtf', 'sinf', 'cosf'}
    host_defined = set(open(sys.argv[7]).read().split()) if len(sys.argv) > 7 else set()
    images = json.load(open(syms_p))
    decls = json.load(open(decls_p))
    undef = set(open(undef_p).read().split())
    host_funcs = set(); host_data = set()
    for line in open(nm_p):
        p = line.split()
        if len(p) == 3 and p[1] in 'T': host_funcs.add(p[2])
        elif len(p) == 3 and p[1] in 'DBRCS': host_data.add(p[2])

    g = Gen(decls['types'])

    image_names = sorted(images, key=lambda n: (n != 'resident', n))
    defined_at = {}
    defined_names_at = collections.defaultdict(list)
    for im in image_names:
        for n, a in images[im]['defined'].items():
            defined_at.setdefault(a, n)
            defined_names_at[a].append(n)

    # all symbol boundaries per image (the size of an asm symbol is the gap to the next one)
    bounds = {}
    for im in image_names:
        v = images[im]
        b = set(v['defined'].values()) | set(v['provided'].values())
        for va, off, size in v['parts']: b.add(va); b.add(va + size)
        for va, size in v['nobits']: b.add(va); b.add(va + size)
        bounds[im] = sorted(b)

    def loaded_part(im, a):
        for va, off, size in images[im]['parts']:
            if va <= a < va + size: return va, off, size
        return None

    def nobits_part(im, a):
        for va, size in images[im]['nobits']:
            if va <= a < va + size: return va, size
        return None

    def score(d):
        t = d['t']
        sc = 0
        base = t['of'] if t['k'] == 'array' else t
        if base['k'] == 'rec': sc += 8
        if g.has_ptr(t): sc += 4
        if t['k'] == 'array' and t['n']: sc += 2
        if t['k'] == 'array': sc += 1
        return (sc, g.n64(t)[0])

    report = collections.Counter()
    texts = text_addrs()
    textuse = set(n for x in decls['ext'].get('__text_args__', []) for n in x['names'])
    syms = []          # dict per lifted symbol
    aliases = []       # (name, target, host offset)
    absyms = []        # (name, value)
    # A link script PROVIDEs every symbol its image references, including ones that live in other images: the owner
    # of a symbol is the image whose loaded or bss ranges contain its address.
    owner_ranges = []
    for im in image_names:
        v = images[im]
        for va, off, size in v['parts']: owner_ranges.append((va, va + size, im))
        for va, size in v['nobits']: owner_ranges.append((va, va + size, im))
    owner_ranges.sort()
    def owner(a):
        for lo, hi, im in owner_ranges:
            if lo <= a < hi: return im
        # bss of the asm files has no section of its own: it lies past an image's loaded parts, in its vram slot
        for im in image_names:
            base = images[im]['vram']
            if im == 'resident' and 0x80000000 <= a < 0x81000000: return im
            if im != 'resident' and (a & 0xFFF00000) == (base & 0xFFF00000): return im
        return None
    # C-defined data (the host has it): its extent on the N64 runs to the next label the image defines
    host_starts = {}
    for im in image_names:
        dl = sorted(set(images[im]['defined'].values()))
        hs = sorted((a, n) for n, a in images[im]['defined'].items() if n in host_defined and n in decls['defs'])
        host_starts[im] = (dl, hs)
    def host_inner(im, a):
        if im not in host_starts: return None
        dl, hs = host_starts[im]
        i = bisect.bisect_right([x[0] for x in hs], a) - 1
        if i < 0: return None
        start, n = hs[i]
        j = bisect.bisect_right(dl, start)
        end = dl[j] if j < len(dl) else start + 0x100000
        if start < a < end: return (n, a - start)
        return None
    provided = {}
    for im in image_names:
        for name, a in images[im]['provided'].items():
            if provided.setdefault(name, a) != a: report['conflicting address ' + name] += 1
    # Names the port gives to data inside an asm blob symbol (D_<address>, not in the decomp's maps): their address is in
    # the name. They split the blob at that address so each piece gets its own C type (e.g. the skinned templates).
    # keep_labels.py lists the decomp's own names for such addresses under "split".
    split = {n: a for v in images.values() for n, a in v.get('split', {}).items()}
    for name in sorted(undef):
        m = re.match(r'^D_([0-9A-F]{8})$', name)
        if name in provided or not (m or name in split): continue
        a = int(m.group(1), 16) if m else split[name]
        im = owner(a)
        if im is None or loaded_part(im, a) is None: continue
        provided[name] = a
        images[im]['defined'].setdefault(name, a)
        defined_at.setdefault(a, name); defined_names_at[a].append(name)
        bisect.insort(bounds[im], a)
        report['port-named split of asm data'] += 1
    by_image = collections.defaultdict(list)
    for name, a in provided.items():
        by_image[owner(a) or ('-' if a >= 0x10000000 else 'abs')].append((name, a))
    # Data blobs (models, ...) share one vram slot and stay raw big-endian images, as in stadion: the port relocates
    # them to pseudo addresses when the game loads them (Port_RelocateDataBlob). Their symbols stay link addresses.
    # A fragment's extra data segment (fragment25_data2) sits in its own fragment's slot: that is one image, not a blob.
    base_of = lambda im: re.sub(r'_data\d*$', '', im)
    slot_owners = collections.defaultdict(set)
    for im in image_names:
        if im != 'resident': slot_owners[images[im]['vram'] & 0xFFF00000].add(base_of(im))
    blob_images = {im for im in image_names if im != 'resident' and len(slot_owners[images[im]['vram'] & 0xFFF00000]) > 1}
    for im in image_names + ['-', 'abs']:
        v = images.get(im, {'rom': 0, 'parts': [], 'nobits': []})
        for name, a in sorted(by_image[im], key=lambda x: x[1]):
            if name not in undef: continue
            if name in HOST_LIBC:
                # the host's C library has its own (the compiler emits calls to bcmp for memcmp() != 0): an alias to the
                # game's routine at the same N64 address would capture them (bcmp = _bcmp recursed in _bcmp)
                report['host C library name'] += 1; continue
            if name in host_defined:
                report['defined by the host'] += 1; continue
            if im in blob_images and not (a in defined_at and defined_at[a] != name):
                absyms.append((name, a)); report['blob symbol (link address)'] += 1; continue
            inner = host_inner(im, a)
            if inner is not None and inner[0] != name and name not in decls['defs']:
                # a label inside data the C code defines (aliases.ld: D_800D1B80 = D_800D1B68 + 24): the alias keeps
                # its N64 offset, which is right only while the C type's host layout matches the N64's (no pointers)
                aliases.append((name, inner[0], inner[1])); report['alias into C-defined data (N64 offset)'] += 1
                if __import__('os').environ.get('GEN_LIFT_VERBOSE'): print('inner alias:', name, inner)
                continue
            if a in defined_at and defined_at[a] != name:
                tgt = [n for n in defined_names_at[a] if n in host_defined]
                if tgt:
                    aliases.append((name, tgt[0], 0)); report['alias'] += 1; continue
                if not decls['ext'].get(name):
                    report['alias of code the host lacks: ' + defined_at[a]] += 1; continue
                report['alias of a C static (lifted separately: make it global) ' + defined_at[a]] += 1
            if im == '-':
                # an address in no image of the map (the Game Boy emulator's code at 0x815xxxxx, loaded from a ROM range
                # the decomp has not split, or a hardware register): the name stands for its address, as on the N64
                if name.startswith('D_') and name[2:10].upper() == '%08X' % a:
                    absyms.append((name, a)); report['outside every image: absolute'] += 1; continue
                report['outside every image: ' + name] += 1; continue
            if a < 0x10000000:
                absyms.append((name, a)); report['abs'] += 1; continue
            ds = decls['ext'].get(name)
            b = bounds[im]
            nxt = b[bisect.bisect_right(b, a)] if bisect.bisect_right(b, a) < len(b) else a + 4
            gap = nxt - a
            if not ds:
                report['no variable declaration (function? left undefined)'] += 1
                continue
            else:
                t = max(ds, key=score)['t']
            if t['k'] == 'function':
                report['function without C (left undefined)'] += 1
                continue
            elem = t['of'] if t['k'] == 'array' else t
            if elem['k'] in ('opaque', 'void'):
                elem = {'k': 's', 'size': 1, 'sg': False}
                report['opaque (bytes)'] += 1
            declared = (t['n'] or 0) if t['k'] == 'array' else 1
            if (a in texts or name in textuse) and elem['k'] == 's' and elem['size'] == 4:
                # a string the C code declares as a word (M2C_UNK, s32[]): lifted as words it comes out in host order,
                # every 4 characters reversed (いちらん's location column, D_8910DBB4). Text keeps its N64 bytes.
                # Halfword arrays stay: the code reads their 2-byte character codes as s16 (sNoControllerMessage).
                declared *= elem['size']
                elem = {'k': 's', 'size': 1, 'sg': False}
                report['text or byte buffer declared as words, lifted as bytes'] += 1
                if __import__('os').environ.get('GEN_LIFT_VERBOSE'): print('text as bytes:', name, '0x%08X' % a)
            ti = g.tid(elem)
            en = g.tab[ti][1] or 1
            count = max(declared, gap // en, 1)
            if declared and g.tab[ti][0].startswith('r:union Gfx'):
                count = declared  # a sized display list ends where declared; data after it (text) is not commands
            lp = loaded_part(im, a)
            nb = nobits_part(im, a) or (lp is None)
            if (not nb and t['k'] == 'array' and t['n'] and count > declared and g.has_ptr(elem)
                    and gap >= 2 * declared * en):
                # a sized pointer table in data, followed by at least as much again: that is usually the strings or
                # records it points at (D_820093E0's popup texts), which as pointers would come out as swapped words.
                # The table keeps its declared size; pointers into the tail are lifted lazily as their pointee type.
                count = declared
                report['sized pointer table kept to its declared size'] += 1
            if count > declared and en > 1 and not nb and elem['k'] == 's':
                # the gap rule grows a word/halfword symbol over the data after it; where that is text (a string the
                # translations know, e.g. the CONTINUE prompts after main_menu's counter D_880022C4), stop before it:
                # the tail is then lifted lazily as bytes instead of as words in host order.
                # Scalars only: record arrays hold their text inside the records (char[] fields, already bytes), and
                # clipping one cut sTournamentOpponents (unsized, 47 records with inline nicknames) to zero records:
                # every tournament round crashed at the VS screen (TournamentOpponent_LoadTemplate), and
                # sEncounterLocations lost its 59 Pokédex habitat records. Text at the symbol's own start is the
                # symbol itself (sNoControllerMessage, a halfword string), so the clip starts after the first element.
                tx = [x for x in texts if a + max(declared, 1) * en <= x < a + count * en]
                if tx:
                    count = max(declared, (min(tx) - a) // en)
                    report['extent clipped before text'] += 1
            if name in DECLARED_ONLY:
                count = declared
                report['kept to its declaration (DECLARED_ONLY)'] += 1
            if nb and gap > 0x10000 and count > declared:
                count = max(declared, 0x10000 // en, 1)  # last bss symbol of an image: no next symbol bounds it
            syms.append(dict(name=name, addr=a, image=im, tid=ti, score=score({'t': t}), count=count, n64ext=count * en,
                             declared=declared, en=en,
                             # bss keeps at least its N64 gap in bytes: buffers whose C type is smaller than what the
                             # code writes there (D_800AD338, a GbSaveMainData that receives 0x15A0-byte box reads)
                             hostsize=max(count * g.tab[ti][2], gap if (nb and gap <= 0x10000) else 0), bss=bool(nb),
                             rom=(lp[1] + (a - lp[0])) if (lp and not nb) else 0))
            report['bss' if nb else ('data' if lp else 'unplaced')] += 1

    # symbols inside the extent of an earlier one become aliases into it
    # several names for one address: the best-typed one owns the storage, the others alias it
    syms.sort(key=lambda x: (x['addr'], tuple(-v for v in x['score'])))
    kept = []
    for sy in syms:
        if kept and sy['addr'] < kept[-1]['addr'] + kept[-1]['n64ext'] and sy['image'] == kept[-1]['image']:
            p = kept[-1]
            # a symbol the C code declares on its own, past the end of what the earlier one declares, gets its own
            # storage: the earlier extent only grew into it from the gap rule, and as an alias it would sit at its
            # N64 offset inside storage laid out for the host (D_800AB050, the OSPfs[4] after gControllerPads)
            # An unsized bss array has no bound but the gap to the next map symbol, which can lie far past C globals
            # the code declares in between (fragment44's D_8AF36F30 ran over 0x200 bytes of node pointers). A
            # neighbour laid out differently on the host (pointers, host structs) gets its own storage the same way;
            # one with the N64 layout stays an alias, so code that indexes past the array still reaches it.
            stretched = (not p['declared'] and p['bss'] and sy['bss'] and sy['tid'] >= 0
                         and g.tab[sy['tid']][1] != g.tab[sy['tid']][2])
            if ((p['declared'] or stretched) and sy['addr'] > p['addr'] and p['addr'] + p['declared'] * p['en'] <= sy['addr']
                    and p['bss'] == sy['bss']):
                n = (sy['addr'] - p['addr']) // p['en']
                p['count'] = n; p['n64ext'] = n * p['en']; p['hostsize'] = max(n * g.tab[p['tid']][2], (sy['addr'] - p['addr']) if p['bss'] else 0)
                report['extent clipped at a declared symbol'] += 1
                kept.append(sy)
                continue
            sops = g.tab[sy['tid']][4] if sy['tid'] >= 0 else []
            aw = sy['en'] if (len(sops) == 1 and sops[0][0] == K_SCALAR and sops[0][3] == sy['en']) else None
            ho = g.translate(p['tid'], sy['addr'] - p['addr'], aw)
            if ho is None:
                ho = 0; report['inner alias at padding'] += 1
            aliases.append((sy['name'], p['name'], ho)); report['inner alias'] += 1
            continue
        # clip an extent that runs into the next symbol's start (from a declared bound larger than the gap)
        kept.append(sy)
    syms = kept

    # Neighbours whose host layout is their N64 bytes (byte arrays, records of bytes such as Color_RGBA8) share one
    # storage block laid out as on the N64, the later ones as aliases into it. The code indexes past a symbol into the
    # next one (the Lab PC's tool button colours read D_8900A580[0..7], a 4-byte symbol followed by D_8900A584): with
    # separate storage that read whatever the host linker put next; in one block it reads what the N64 does.
    def same_bytes(ti, seen=()):
        if ti < 0 or ti in seen: return False
        _, n64s, hs, _, ops = g.tab[ti]
        if n64s != hs: return False
        for o in ops:
            if o[0] == K_SCALAR:
                if o[3] != 1 or o[1] != o[2] or o[5] != o[6]: return False
            elif o[0] == K_REC:
                if o[1] != o[2] or o[5] != o[6] or not same_bytes(o[7], seen + (ti,)): return False
            else:
                return False
        return True
    byte_tid = g.tid({'k': 's', 'size': 1, 'sg': False})
    merged = []
    for sy in syms:
        p = merged[-1] if merged else None
        if (p is not None and p.get('run_ok') and same_bytes(sy['tid']) and sy['image'] == p['image']
                and sy['bss'] == p['bss'] and sy['addr'] == p['addr'] + p['n64ext'] and sy['name'] not in DECLARED_ONLY
                and (sy['bss'] or sy['rom'] == p['rom'] + (sy['addr'] - p['addr']))
                and p['hostsize'] == p['n64ext']):
            off = sy['addr'] - p['addr']
            aliases.append((sy['name'], p['name'], off)); report['byte-layout neighbour merged into one block'] += 1
            if p['tid'] != byte_tid:
                p['tid'] = byte_tid; p['en'] = 1
            # bss keeps its own gap-sized room (hostsize can exceed n64ext), so the block grows to cover it
            p['hostsize'] = max(p['hostsize'], off + sy['hostsize'])
            p['n64ext'] = off + sy['n64ext']; p['count'] = p['n64ext']
            p['declared'] = p['count']
            continue
        sy['run_ok'] = same_bytes(sy['tid']) and sy['name'] not in DECLARED_ONLY
        merged.append(sy)
    syms = merged

    # Neighbours that are laid out on the host exactly as on the N64 (no pointers: every field at its N64 offset, so
    # only the byte order differs) share one storage block too, each still lifted with its own type. The code reaches
    # past a symbol into its neighbours through offsets from the first one (fragment1's D_83503BA8 + 0x30, a state block
    # that the map splits into several words): with separate storage that read whatever the host linker put next.
    def same_layout(ti, seen=()):
        if ti < 0 or ti in seen: return False
        _, n64s, hs, _, ops = g.tab[ti]
        if n64s != hs: return False
        for o in ops:
            if o[1] != o[2] or o[5] != o[6]: return False
            if o[0] == K_SCALAR: continue
            if o[0] == K_REC:
                if not same_layout(o[7], seen + (ti,)): return False
                continue
            if o[0] == K_BITS and o[8] == o[9]: continue
            return False
        return True
    prev = None
    for sy in syms:
        ok = (same_layout(sy['tid']) and sy['name'] not in DECLARED_ONLY and sy['hostsize'] >= sy['n64ext'])
        if (prev is not None and ok and prev['ok'] and sy['image'] == prev['sy']['image']
                and sy['bss'] == prev['sy']['bss'] and sy['addr'] == prev['end']
                and (sy['bss'] or sy['rom'] == prev['rom'] + (sy['addr'] - prev['base']['addr']))):
            base = prev['base']
            off = sy['addr'] - base['addr']
            sy['in_block'] = (base['name'], off)
            aliases.append((sy['name'], base['name'], off)); report['same-layout neighbour placed in one block'] += 1
            base['hostsize'] = max(base['hostsize'], off + sy['hostsize'])
            prev = dict(sy=sy, base=base, ok=True, end=sy['addr'] + max(sy['n64ext'], sy['hostsize']) if sy['bss'] else sy['addr'] + sy['n64ext'], rom=base['rom'])
            continue
        prev = dict(sy=sy, base=sy, ok=ok, end=sy['addr'] + (max(sy['n64ext'], sy['hostsize']) if sy['bss'] else sy['n64ext']), rom=sy['rom'])

    # host functions with an N64 address (function pointers in data)
    funcs = []
    for im in image_names:
        for n, a in images[im]['defined'].items():
            if n in host_funcs: funcs.append((a, n))
    funcs = sorted(set(funcs))
    # data the host defines in C that the lifted data points at (e.g. pointers initialized to a C-defined array)
    hdata = []
    for im in image_names:
        # provided symbols too: linker-script names (D_8800ECE0 = 0x8800ece0) the port C-owns
        for n, a in list(images[im]['defined'].items()) + list(images[im].get('provided', {}).items()):
            if n in host_data and n not in host_funcs: hdata.append((a, n))
    hdata = sorted(dict(sorted(set(hdata), reverse=True)).items())

    # Types the port lifts data as by name (PORT_LIFT_AS in port_types.h): data reached only through raw words, such as
    # the battle effect scripts' descriptor trees, is lifted lazily as that type (Lift_ResolveAs).
    named_types = []
    for n, ds in sorted(decls['ext'].items()):
        if n.startswith('gLiftTypeProbe_'):
            named_types.append((n[len('gLiftTypeProbe_'):], g.tid(ds[0]['t'])))

    with open(out_c, 'w') as f:
        w = f.write
        w('// Generated by tools/lift/gen_lift.py from the decomp\'s link maps and C declarations. Do not edit.\n')
        w('// No ROM data here: storage is filled at runtime from the user\'s ROM (src/port/data_lift.c).\n')
        w('#include <stdint.h>\n#include <stddef.h>\n#include "data_lift.h"\n\n')
        for sy in syms:
            if 'in_block' in sy:  # storage inside an earlier neighbour's block (an alias, lift_aliases.ld)
                w('extern unsigned char %s[];\n' % sy['name']); continue
            w('LIFT_STORAGE(%s, %d);\n' % (sy['name'], storage_capacity(sy['name'], sy['hostsize'])))
        # Types and ops are written in a stable order under stable names (LT_<hash of the type key>, the source line
        # left out), and every count is a sizeof: adding or retyping one type changes only its own lines, so two
        # branches that retype different globals merge without conflicts here (sequential indices renumbered every row).
        names = type_names(g.tab)
        order = sorted(range(len(g.tab)), key=lambda i: names[i])
        tn = lambda ti: names[ti] if ti >= 0 else '-1'
        w('\nenum LiftTypeId {\n')
        for i in order:
            w('    %s, // %s\n' % (names[i], strip_line(g.tab[i][0])[:100]))
        w('};\n\nenum LiftOpStart {\n')
        prev = None
        for i in order:
            lo = 'LO' + names[i][2:]
            w('    %s = %s,\n' % (lo, '0' if prev is None else '%s + %d' % prev))
            prev = (lo, len(g.tab[i][4]))
        w('};\n\nconst LiftType gLiftTypes[] = {\n')
        for i in order:
            key, n64s, hs, n64a, ops = g.tab[i]
            w('    [%s] = { %d, %d, LO%s, %d },\n' % (names[i], n64s, hs, names[i][2:], len(ops)))
        w('};\nconst uint32_t gLiftTypeCount = sizeof(gLiftTypes) / sizeof(gLiftTypes[0]);\n')
        gfx = [i for i, t in enumerate(g.tab) if t[0].startswith('r:union Gfx@')]
        w('const int32_t gLiftGfxType = %s; // display-list commands (data_lift.c liftElems)\n\n' % (tn(gfx[0]) if gfx else '-1'))
        for n, ti in named_types:
            w('const int32_t gLiftTypeOf_%s = %s;\n' % (n, tn(ti)))
        if named_types: w('\n')
        w('const LiftOp gLiftOps[] = {\n')
        nops = 0
        for i in order:
            for o in g.tab[i][4]:
                o = list(o); o[7] = tn(o[7])
                w('    { %d, %d, %d, %d, %d, %d, %d, %s, %d, %d, %d, %d }, // %s\n' % (tuple(o) + (names[i],)))
                nops += 1
        if not nops: w('    { 0 },\n')
        w('};\n\n')
        imidx = {n: i for i, n in enumerate(image_names)}
        w('const LiftSym gLiftSyms[] = {\n')
        for sy in syms:
            w('    { 0x%08X, 0x%X, %d, %s, %d, %d, 0x%X, %s }, // %s\n' % (
                sy['addr'], sy['n64ext'], sy['count'], tn(sy['tid']), imidx[sy['image']], 1 if sy['bss'] else 0,
                sy['rom'], sy['name'], sy['name']))
        w('};\nconst uint32_t gLiftSymCount = sizeof(gLiftSyms) / sizeof(gLiftSyms[0]);\n\n')
        w('const LiftImage gLiftImages[] = {\n')
        for im in image_names:
            v = images[im]
            w('    { "%s", 0x%08X, 0x%X },\n' % (im, v['vram'], v['rom']))
        w('};\nconst uint32_t gLiftImageCount = sizeof(gLiftImages) / sizeof(gLiftImages[0]);\n\n')
        allb = sorted(set(x for im in image_names for x in bounds[im]))
        w('const uint32_t gLiftBounds[] = {\n')
        for x in allb:  # one per line: a new bound adds one line instead of reflowing the rest
            w('    0x%08X,\n' % x)
        w('};\nconst uint32_t gLiftBoundCount = sizeof(gLiftBounds) / sizeof(gLiftBounds[0]);\n\n')
        for a, n in funcs: w('extern void %s(void);\n' % n)
        w('\nconst LiftFunc gLiftFuncs[] = {\n')
        for a, n in funcs: w('    { 0x%08X, (void*)%s },\n' % (a, n))
        w('};\nconst uint32_t gLiftFuncCount = sizeof(gLiftFuncs) / sizeof(gLiftFuncs[0]);\n')
        w('\n')
        for a, n in hdata: w('extern unsigned char %s[];\n' % n)
        w('\nconst LiftFunc gLiftHostData[] = {\n')
        for a, n in hdata: w('    { 0x%08X, (void*)%s },\n' % (a, n))
        if not hdata: w('    { 0, 0 },\n')
        w('};\nconst uint32_t gLiftHostDataCount = %d;\n' % len(hdata))
        # parts: where every image's bytes come from (lazy lifts of unnamed data use it)
        w('\nconst LiftPart gLiftParts[] = {\n')
        nparts = 0
        for im in image_names:
            v = images[im]
            if im in blob_images: continue
            for va, off, size in sorted(v['parts']):
                w('    { 0x%08X, 0x%X, 0x%X, %d },\n' % (va, size, off, imidx[im])); nparts += 1
        w('};\nconst uint32_t gLiftPartCount = sizeof(gLiftParts) / sizeof(gLiftParts[0]);\n')

    with open(out_s, 'w') as f:
        w = f.write
        w('// Generated by tools/lift/gen_lift.py. Aliases of the decomp (several names for one address) and\n')
        w('// absolute symbols (ROM offsets, segment addresses) that the game code references.\n')
        w('#if defined(__APPLE__)\n#define SYM(x) _##x\n#else\n#define SYM(x) x\n#endif\n')
        for n, a in absyms:
            w('.globl SYM(%s)\n.set SYM(%s), 0x%X\n' % (n, n, a))
        w('#if defined(__linux__)\n.section .note.GNU-stack,"",@progbits\n#endif\n')

    # Aliases go to the linker (an assembler .set to a symbol of another object would stay undefined)
    with open(out_s.replace('abs_syms.S', 'lift_aliases.ld'), 'w') as f:
        f.write('/* Generated by tools/lift/gen_lift.py: names of the decomp that alias another symbol (same address, or\n')
        f.write('   inside a lifted symbol at the given host offset). Passed to the linker as an implicit script. */\n')
        # flatten chains (a name aliasing a symbol that became an alias itself, e.g. by the byte-layout merge): the linker
        # evaluates assignments in order, and one that names a later assignment came out as a bad absolute address
        amap = {n: (t, off) for n, t, off in aliases}
        def root(t, off, depth=0):
            while t in amap and depth < 64:
                t, o2 = amap[t]; off += o2; depth += 1
            return t, off
        aliases = [(n,) + root(t, off) for n, t, off in aliases]
        for n, t, off in aliases:
            f.write('%s = %s + %d;\n' % (n, t, off) if off else '%s = %s;\n' % (n, t))
    for k, n in sorted(report.items()): print('%6d %s' % (n, k))
    print('%6d types, %d ops, %d host functions' % (len(g.tab), sum(len(t[4]) for t in g.tab), len(funcs)))
    for k, n in g.warn.items(): print('warn', n, k)


if __name__ == '__main__':
    main()
