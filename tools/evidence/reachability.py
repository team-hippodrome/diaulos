#!/usr/bin/env python3 -I
"""Which functions can the port never run? Classifies every function the replays did not reach, so coverage can be
reported as a share of reachable code as well as of all code (Stadion's dead_classes.py / deadcode.py, redone for
Stadium 2 and its overlay and callback mechanisms).

Usage:
  tools/evidence/reachability.py [--callgraph callgraph.json] [--report <report dir or coverage.json>]
                                 [--runs <dir>...] [--rom baserom.z64] [--overrides tools/evidence/unreachable.txt]
                                 [--ledger targets.json] [--out scratch/replay-coverage/reachability]
  --report   report.py output (its coverage.json lists the unreached functions of the proven set)
  --runs     more run dirs (run.py output): a function in the coverage.json "functions" of an ok run counts as reached
  --overrides  `function  reason` lines for cases decided by reading code (comments with #); only unreached functions
             can be overridden, a reached one is reported as a contradiction
  --ledger   the targets.py ledger (entries whose reason starts with "reachability.py" are ignored: this tool's own marks): "dead" gate targets cut that call edge, "dead" file targets force their functions
             dead (their reason is kept)

What counts as a reference to a function (anything else is "no way in"):
  C edges      direct calls, address-taken ("ref") and pointer-table ("table") edges of callgraph.py, with the names the
               linker aliases (src/port/generated/lift_aliases.ld) merged
  ROM words    a 32-bit word equal to the function's N64 address anywhere in the ROM (function-pointer tables in lifted
               data, fragment headers) or in a Yay0 blob of it (model archives, scanned to depth 2)
  trampolines  a ROM word naming a handwritten `j target; nop` stub whose target is the function (what
               Port_ResolveCode / Lift_ResolveCode follow: geo-layout and display-list callbacks)
  host code    the identifier in src/port (not generated/) or in assembly under game/ (.s files)
  entries      the fragment entry table (src/port/generated/port_fragment_entries.c)
  tables       members of a C pointer table that a live function reads

Classes of an unreached function, from the evidence in this order:
  unreachable   `ledger`, `override`, `stub` (empty body or padding with no live reference), `no references` (nothing in
                the list above names it; `compiled out` when a source call exists that the IR does not have),
                `only dead callers` (every reference is from an unreachable function; cycles included: the test is
                reachability from the live roots, not a caller count)
  reachable     a C chain from a reached function (a gate not opened yet): route agents
  unsure        referenced only from data (a ROM table, a callback stub, a fragment entry): whether any shipped data
                selects it is not checkable from C; each entry names the table slot or entry that would settle it
Outputs in --out: unreachable.json, UNREACHABLE.md, unsure.md.
"""
import array, bisect, collections, json, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import zfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SCRATCH = os.environ.get("EVID_SCRATCH", os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "scratch", "replay-coverage")))
DEFAULT_ROM = os.environ.get("ROM") or os.environ.get("PORT_ROM") or ""
DEFAULT_RUNS = ["labpc3", "battle2", "menus", "academy", "verify/recheck5", "verify/recheck5b"]


def be(b, o):
    return struct.unpack(">I", b[o:o + 4])[0]


def yay0(src, out):
    try:
        link, chunk, mo, mask, bits, o = be(src, 8), be(src, 12), 16, 0, 0, 0
        dst = bytearray(out)
        while o < out:
            if bits == 0:
                mask, mo, bits = be(src, mo), mo + 4, 32
            if mask & 0x80000000:
                dst[o] = src[chunk]
                chunk += 1
                o += 1
            else:
                l = (src[link] << 8) | src[link + 1]
                link += 2
                d, n = (l & 0xFFF) + 1, l >> 12
                if n == 0:
                    n = src[chunk] + 0x12
                    chunk += 1
                else:
                    n += 2
                for _ in range(n):
                    if o >= out:
                        break
                    dst[o] = dst[o - d]
                    o += 1
            mask = (mask << 1) & 0xFFFFFFFF
            bits -= 1
        return bytes(dst)
    except (IndexError, struct.error):
        return None


def words_of(buf):
    a = array.array("I")
    a.frombytes(buf[:len(buf) // 4 * 4])
    if sys.byteorder == "little":
        a.byteswap()
    return a


def blobs_of(buf, depth=0, base=0, out=None):
    """every Yay0 stream found in buf (decompressed), nested ones to depth 2: [(rom offset of the stream, bytes)]"""
    out = [] if out is None else out
    for m in re.finditer(b"Yay0", buf):
        p = m.start()
        if p + 16 > len(buf):
            continue
        size = be(buf, p + 4)
        if size == 0 or size > 0x4000000:
            continue
        d = yay0(buf[p:], size)
        if d is None:
            continue
        out.append((base + p if depth == 0 else -1, d))
        if depth < 2:
            blobs_of(d, depth + 1, 0, out)
    return out


def load_lift(gen):
    """images, parts, function addresses and lifted symbols from src/port/generated/lift_data.c"""
    txt = open(os.path.join(gen, "lift_data.c")).read()
    imgs = [(n, int(v, 16), int(o, 16)) for n, v, o in re.findall(r'\{ "(\w+)", (0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+) \}', txt)]
    parts = [tuple(int(x, 0) for x in m) for m in re.findall(
        r"\{ (0x[0-9A-F]+), (0x[0-9A-F]+), (0x[0-9A-F]+), (\d+) \},", txt[txt.index("gLiftParts[]"):])]
    fsec = txt[txt.index("gLiftFuncs[]"):txt.index("gLiftFuncCount")]
    funcs = [(int(a, 16), n) for a, n in re.findall(r"\{ (0x[0-9A-F]{8}), \(void\*\)(\w+) \}", fsec)]
    ssec = txt[txt.index("gLiftSyms[]"):txt.index("gLiftSymCount")]
    syms = sorted((int(a, 16), int(e, 16), n) for a, e, n in re.findall(
        r"\{ (0x[0-9A-F]+), (0x[0-9A-F]+), \d+, \w+, -?\d+, -?\d+, 0x[0-9A-F]+, \w+ \}, // (\w+)", ssec))
    return imgs, parts, funcs, syms


def load_aliases(gen):
    """name -> names it is the same function as (linker aliases at offset 0)"""
    pairs = []
    for l in open(os.path.join(gen, "lift_aliases.ld")):
        m = re.match(r"^(\w+)\s*=\s*(\w+)\s*;", l)
        if m:
            pairs.append((m.group(1), m.group(2)))
    return pairs


class UF:
    def __init__(self):
        self.p = {}

    def find(self, x):
        self.p.setdefault(x, x)
        while self.p[x] != x:
            self.p[x] = self.p[self.p[x]]
            x = self.p[x]
        return x

    def union(self, a, b):
        self.p[self.find(a)] = self.find(b)


def body_is_empty(path, line):
    """the function defined at path:line has no statements (an empty body, or only `return;`)"""
    try:
        text = open(path, errors="replace").read().split("\n")
    except OSError:
        return False
    src = "\n".join(text[max(0, line - 1):line + 60])
    i = src.find("{")
    if i < 0:
        return False
    depth, j = 0, i
    while j < len(src):
        c = src[j]
        depth += c == "{"
        depth -= c == "}"
        if depth == 0:
            break
        j += 1
    body = re.sub(r"/\*.*?\*/|//[^\n]*", "", src[i + 1:j], flags=re.S).strip()
    return body in ("", "return;")


def main():
    args = sys.argv[1:]
    opt = {"--callgraph": SCRATCH + "/callgraph.json", "--report": SCRATCH + "/verify/pipeline5/report",
           "--rom": DEFAULT_ROM, "--overrides": os.path.join(HERE, "unreachable.txt"),
           "--ledger": SCRATCH + "/targets/targets.json", "--out": SCRATCH + "/reachability", "--files": "^src/"}
    runs = []
    i = 0
    while i < len(args):
        if args[i] == "--runs":  # (one or more dirs, up to the next option)
            i += 1
            while i < len(args) and not args[i].startswith("--"):
                runs.append(args[i])
                i += 1
        elif args[i] in opt:
            opt[args[i]] = args[i + 1]
            i += 2
        else:
            print(__doc__)
            sys.exit(1)
    if not runs:
        runs = [os.path.join(SCRATCH, r) for r in DEFAULT_RUNS]
    out = opt["--out"]
    os.makedirs(out, exist_ok=True)
    gen = os.path.join(ROOT, "src", "port", "generated")

    cg = json.load(open(opt["--callgraph"]))
    F = cg["functions"]
    universe = {n for n, v in F.items() if not v["external"] and re.search(opt["--files"], v["file"])}
    rep = opt["--report"]
    rep = rep if rep.endswith(".json") else os.path.join(rep, "coverage.json")
    cov = json.load(open(rep))
    unreached_proven = {n for ns in cov["unreached"].values() for n in ns}
    reached = universe - unreached_proven
    reached |= set(cov.get("reached_only_by_not_ok", [])) & universe
    extra = 0
    for d in runs:
        for dp, dn, files in os.walk(d):
            if "run_status.json" in files and any(f.startswith("coverage.json") for f in files):
                dn[:] = []
                try:
                    if json.load(open(os.path.join(dp, "run_status.json"))).get("status") != "ok":
                        continue
                    fn = zfile.load_json(os.path.join(dp, "coverage.json"))["functions"]
                except (OSError, ValueError, KeyError):
                    continue
                new = (set(fn) & universe) - reached
                extra += len(new)
                reached |= new

    # ---- names: aliases, addresses
    imgs, parts, lfuncs, syms = load_lift(gen)
    uf = UF()
    for a, b in load_aliases(gen):
        uf.union(a, b)
    addr_of = collections.defaultdict(set)  # group -> N64 addresses
    for a, n in lfuncs:
        addr_of[uf.find(n)].add(a)
    for n in universe:
        m = re.match(r"^func_([0-9A-F]{8})$", n)
        if m:
            addr_of[uf.find(n)].add(int(m.group(1), 16))
    group_members = collections.defaultdict(set)
    for n in universe:
        group_members[uf.find(n)].add(n)

    # ---- C references
    incoming = collections.defaultdict(set)  # defined function -> {(caller, kind)}
    ledger_dead_gates, forced, gate_reason = set(), {}, {}
    if os.path.exists(opt["--ledger"]):
        for tid, t in json.load(open(opt["--ledger"]))["targets"].items():
            if t.get("status") != "dead" or (t.get("reason") or "").startswith("reachability.py"):
                continue  # (entries this tool wrote itself are its output, not input)
            if t.get("kind") == "gate":
                ledger_dead_gates.add((t["caller"], t["callee"]))
                gate_reason.setdefault(t["callee"], []).append("%s: %s" % (t["caller"], t.get("reason") or "dead gate"))
            else:
                for f in t.get("functions", []):
                    forced.setdefault(f, "ledger: " + (t.get("reason") or tid))
    for a, b, k, v in cg["edges"]:
        if a == b or (a, b) in ledger_dead_gates:
            continue
        for tb in group_members.get(uf.find(b), ()):
            if tb != a and a in F:
                incoming[tb].add((a, k))
    readers = collections.defaultdict(set)
    for n, v in F.items():
        for t in v.get("tables", []):
            readers[t].add(n)
    for t, members in cg["tables"].items():
        for m in members:
            for r in readers.get(t, ()):
                for tb in group_members.get(uf.find(m), ()):
                    if tb != r:
                        incoming[tb].add((r, "table"))

    # ---- data references: ROM words, trampolines
    rom = open(opt["--rom"], "rb").read()
    fn_addrs = {}  # address -> group
    for g, aset in addr_of.items():
        for a in aset:
            fn_addrs[a] = g
    jenc = {0x08000000 | ((a & 0x0FFFFFFF) >> 2): a for a in fn_addrs}

    def vram_of(rom_off):
        for vram, size, prom, image in parts:
            base = imgs[image][2] + prom
            if base <= rom_off < base + size:
                return vram + rom_off - base
        return None

    def sym_at(addr):
        k = bisect.bisect_right([s[0] for s in syms], addr) - 1 if syms else -1
        return None if k < 0 or addr > syms[k][0] + syms[k][1] else "%s+0x%X" % (syms[k][2], addr - syms[k][0])

    symkeys = [s[0] for s in syms]

    def sym_at(addr):  # noqa: F811
        k = bisect.bisect_right(symkeys, addr) - 1
        return None if k < 0 or addr > syms[k][0] + syms[k][1] else "%s+0x%X" % (syms[k][2], addr - syms[k][0])

    data_refs = collections.defaultdict(list)  # group -> [description]
    word_pos = collections.defaultdict(list)  # data word value -> [where]
    scans = [("rom", rom, 0)] + [("yay0@%s" % (hex(o) if o >= 0 else "nested"), d, o) for o, d in blobs_of(rom)]
    arrays = [(tag, words_of(buf)) for tag, buf, base in scans]
    wr = arrays[0][1]
    stub_target = {}  # link address of a `j` word -> its target function address
    for idx, x in enumerate(wr):
        if (x & 0xFC000000) == 0x08000000 and x in jenc:
            v = vram_of(idx * 4)
            if v is not None:
                stub_target[v] = jenc[x]
    for tag, w in arrays:
        for idx, x in enumerate(w):
            if x in fn_addrs or x in stub_target:
                word_pos[x].append((tag, idx * 4))
    for a, where in word_pos.items():
        if a not in fn_addrs:
            continue
        g = fn_addrs[a]
        for tag, off in where[:3]:
            vr = vram_of(off) if tag == "rom" else None
            s = sym_at(vr) if vr is not None else None
            data_refs[g].append("word 0x%08X at %s+0x%X%s" % (a, tag, off, " (%s)" % s if s else ""))
    for v, a in stub_target.items():
        if v in word_pos:  # a ROM word names the stub
            w0 = word_pos[v][0]
            vr = vram_of(w0[1]) if w0[0] == "rom" else None
            s = sym_at(vr) if vr is not None else None
            data_refs[fn_addrs[a]].append("callback stub 0x%08X (j 0x%08X) named at %s+0x%X%s" % (
                v, a, w0[0], w0[1], " (%s)" % s if s else ""))

    # ---- host code, assembly, fragment entries
    wanted = {n for n in universe} | {m for ms in group_members.values() for m in ms}
    host_refs = collections.defaultdict(list)
    for base, ext in ((os.path.join(ROOT, "src", "port"), (".c", ".cpp", ".h", ".mm", ".hpp")),
                      (os.path.join(ROOT, "game"), (".s", ".S")),
                      (os.path.join(ROOT, "game", "lib"), (".c", ".h"))):
        for dp, dn, files in os.walk(base):
            if os.sep + "generated" in dp or os.sep + "evidence" in dp.replace(base, ""):
                continue
            for f in files:
                if f.endswith(ext):
                    p = os.path.join(dp, f)
                    for tok in set(re.findall(r"[A-Za-z_]\w*", re.sub(r"/\*.*?\*/|//[^\n]*|@[^\n]*|#[^\n]*\n" if f.endswith((".s", ".S")) else r"/\*.*?\*/|//[^\n]*", "", open(p, errors="replace").read(), flags=re.S))) & wanted:
                        host_refs[uf.find(tok)].append(os.path.relpath(p, ROOT))
    entry_refs = {}
    for l in open(os.path.join(gen, "port_fragment_entries.c")):
        m = re.match(r"\s*\{ (0x[0-9A-F]+), (0x[0-9A-F]+), \(void\*\)(\w+), \"(\w+)\" \}", l)
        if m:
            entry_refs[uf.find(m.group(3))] = m.group(4)

    # ---- references the IR does not show: an alias name (D_<addr> = func_<addr>) or a numeric address literal in the
    # source names the function; the enclosing function of that line references it
    by_file = collections.defaultdict(list)
    for n, v in F.items():
        if not v["external"] and v["line"]:
            by_file[v["file"]].append((v["line"], n))
    for lst in by_file.values():
        lst.sort()
    undefined_aliases = {}
    for a, b in load_aliases(gen):
        for x in (a, b):
            if x not in universe and any(m in universe for m in (a, b)):
                undefined_aliases[x] = uf.find(x)
    lit_re = re.compile(r"\b0x(8[0-9A-Fa-f]{7})\b")
    tok_re = re.compile(r"[A-Za-z_]\w*")
    source_refs = 0
    for dp, dn, files in os.walk(os.path.join(ROOT, "game", "src")):
        for f in files:
            if not f.endswith(".c"):
                continue
            p = os.path.join(dp, f)
            rel = os.path.relpath(p, os.path.join(ROOT, "game"))
            lst = by_file.get(rel)
            if not lst:
                continue
            lines = [l.split("//")[0] for l in open(p, errors="replace")]
            for ln, line in enumerate(lines, 1):
                hits = []
                if not line.lstrip().startswith(("extern", "#")):
                    hits += [undefined_aliases[t] for t in tok_re.findall(line) if t in undefined_aliases]
                hits += [fn_addrs[int(m, 16)] for m in lit_re.findall(line) if int(m, 16) in fn_addrs]
                if hits:
                    k = bisect.bisect_right(lst, (ln, "\uffff")) - 1
                    if k >= 0:
                        for g in hits:
                            for tb in group_members.get(g, ()):
                                if tb != lst[k][1]:
                                    incoming[tb].add((lst[k][1], "alias or address literal"))
                                    source_refs += 1

    # ---- compiled-out source calls (a call in the source that the IR does not have)
    src_root = os.path.join(ROOT, "game", "src")

    # ---- fragments nothing loads: a fragment is loaded by a call naming its ROM range (fragmentN_ROM_START as the
    # start argument), by a table of ROM offsets (a hex literal in the C code, a word in the ROM data)
    frag_start = {int(n): int(o, 16) for n, v, o in re.findall(r'\{ "fragment(\d+)", (0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+) \}', open(
        os.path.join(gen, "lift_data.c")).read())}
    frag_of = {}
    for n in universe:
        m = re.match(r"fragment(\d+)", os.path.basename(F[n]["file"]))
        if m and F[n]["file"].startswith("src/fragments/"):
            frag_of[n] = int(m.group(1))
    frag_funcs = collections.defaultdict(list)
    for n, k in frag_of.items():
        frag_funcs[k].append(n)
    start_hits = collections.defaultdict(list)  # N -> where the start symbol or offset is used to load
    end_hits = collections.defaultdict(list)
    offs = {o: k for k, o in frag_start.items()}
    sym_re = re.compile(r"\bfragment(\d+)_ROM_START\b")
    hex_re = re.compile(r"\b0[xX]([0-9A-Fa-f]{4,8})\b")
    for dp, dn, files in os.walk(os.path.join(ROOT, "game", "src")):
        for f in files:
            if not f.endswith((".c", ".h")):
                continue
            pth = os.path.join(dp, f)
            text = open(pth, errors="replace").read()
            rel = os.path.relpath(pth, ROOT)
            for m in sym_re.finditer(text):
                ls = text.rfind("\n", 0, m.start()) + 1
                le = text.find("\n", m.end())
                line = text[ls:le if le >= 0 else len(text)]
                if line.lstrip().startswith(("extern", "//", "*")):
                    continue
                before = text[max(0, m.start() - 60):m.start()]
                where = "%s:%d" % (rel, text.count("\n", 0, m.start()) + 1)
                if re.search(r"fragment\d+_ROM_START\s*,\s*$", before):
                    end_hits[int(m.group(1))].append(where)
                else:
                    start_hits[int(m.group(1))].append(where)
            for m in hex_re.finditer(text):
                v = int(m.group(1), 16)
                if v in offs:
                    start_hits[offs[v]].append("%s:%d (literal 0x%X)" % (rel, text.count("\n", 0, m.start()) + 1, v))
    rom_words = collections.Counter()
    wr = words_of(rom)
    for x in wr:
        if x in offs:
            rom_words[offs[x]] += 1
    never_loaded = {}
    for k, fns in sorted(frag_funcs.items()):
        if k in frag_start and not start_hits[k] and not rom_words[k] and not any(n in reached for n in fns):
            ends = end_hits.get(k)
            never_loaded[k] = ("fragment %d (ROM 0x%X) is never loaded: its start symbol is %s, no hex literal 0x%X in game/src, "
                               "no ROM word equal to it" % (k, frag_start[k], "only the end of another fragment's range (%s)" % ends[0]
                                                            if ends else "not used at all", frag_start[k]))
    never_fns = {n: never_loaded[k] for n, k in frag_of.items() if k in never_loaded}

    # ---- closure
    forced_g = {uf.find(f): r for f, r in forced.items()}
    overrides = {}
    if os.path.exists(opt["--overrides"]):
        for l in open(opt["--overrides"]):
            l = l.split("#")[0].strip() if l.lstrip().startswith("#") else l.strip()
            if l:
                n, _, r = l.partition(" ")
                overrides[n] = r.strip()
    dead_g = dict(forced_g)
    for n, r in never_fns.items():
        dead_g.setdefault(uf.find(n), "fragment: " + r)
    for n, r in overrides.items():
        if n in F:
            dead_g[uf.find(n)] = "override: " + r

    succ = collections.defaultdict(set)
    for n, ins in incoming.items():
        for a, k in ins:
            succ[uf.find(a)].add(uf.find(n))

    def closure(seed):
        seen, stack = set(), [g for g in seed if g not in dead_g]
        while stack:
            g = stack.pop()
            if g in seen:
                continue
            seen.add(g)
            stack.extend(s for s in succ.get(g, ()) if s not in seen and s not in dead_g)
        return seen

    def origins(seeds):
        """group -> the seed it is nearest to (multi-source BFS over the C edges)"""
        org = {g: g for g in seeds if g not in dead_g}
        queue = collections.deque(org)
        while queue:
            g = queue.popleft()
            for t in succ.get(g, ()):
                if t not in org and t not in dead_g:
                    org[t] = org[g]
                    queue.append(t)
        return org

    reached_g = {uf.find(n) for n in reached}
    contradictions = sorted(n for n in universe if uf.find(n) in dead_g and n in reached)
    c_live = closure(reached_g)
    data_seed = {g for g in group_members if g in data_refs or g in host_refs or g in entry_refs}
    d_live = closure(reached_g | data_seed)
    seed_of = origins(data_seed - c_live)

    # ---- classify the unreached
    unreached = sorted(universe - reached)
    cls = {}
    kind_by_g = {}
    # candidates for "compiled out": no incoming edge at all
    cand = {n for n in unreached if uf.find(n) not in d_live and not incoming.get(n)}
    mentions = collections.defaultdict(list)
    if cand:
        tokre = re.compile(r"[A-Za-z_]\w*")
        for dp, dn, files in os.walk(os.path.join(ROOT, "game")):
            if os.sep + "lib" + os.sep in dp + os.sep and "game/lib" in dp:
                continue
            for f in files:
                if f.endswith((".c", ".h")):
                    p = os.path.join(dp, f)
                    for ln, line in enumerate(open(p, errors="replace"), 1):
                        if "(" not in line:
                            continue
                        for m in tokre.finditer(line):
                            t = m.group(0)
                            if t in cand and line[m.end():].lstrip().startswith("("):
                                pre = line[:m.start()].rstrip()
                                if pre.endswith(("*", )) or re.search(r"\w$", pre) and not pre.endswith(("return", "else")):
                                    continue  # a declaration or definition
                                if pre.lstrip().startswith(("//", "*", "/*", "#")):
                                    continue
                                lst = by_file.get(os.path.relpath(p, os.path.join(ROOT, "game")))
                                k = bisect.bisect_right(lst, (ln, "\uffff")) - 1 if lst else -1
                                if k >= 0 and lst[k][1] == t:
                                    continue  # a recursive call
                                mentions[t].append("%s:%d" % (os.path.relpath(p, ROOT), ln))
    for n in unreached:
        g = uf.find(n)
        v = F[n]
        path = os.path.join(ROOT, "game", v["file"])
        empty = "_padding" in n or body_is_empty(path, v["line"])
        refs_in = sorted({"%s (%s)" % (a, k) for a, k in incoming.get(n, ())})
        why = {"file": v["file"], "line": v["line"]}
        if g in dead_g:
            c = "unreachable"
            sub = "ledger" if dead_g[g].startswith("ledger") else "fragment never loaded" if dead_g[g].startswith("fragment:") else "override"
            why["reason"] = dead_g[g]
        elif g in d_live:
            if g in c_live:
                c, sub = "reachable", "gated by a reached caller"
                callers = [a for a, k in incoming.get(n, ()) if uf.find(a) in reached_g]
                why["reached_callers"] = sorted(callers)[:5]
                if not callers:
                    sub = "below other unreached code"
                    why["callers"] = refs_in[:5]
            else:
                c = "unsure"
                sg = seed_of.get(g, g)
                kinds = []
                if sg in data_refs:
                    kinds.append("callback stub or ROM table slot")
                if sg in entry_refs:
                    kinds.append("fragment entry point")
                if sg in host_refs:
                    kinds.append("host code or assembly")
                sub = (kinds[0] if kinds else "?") + ("" if sg == g else ": below one")
                seed_name = sorted(group_members[sg])[0]
                why["seed"] = seed_name
                why["data"] = (data_refs.get(sg, []) or
                               (["entry of " + entry_refs[sg]] if sg in entry_refs else []) or
                               ["named in " + ", ".join(sorted(set(host_refs.get(sg, []))))])[:4]
                if sg != g:
                    why["data"] = ["below %s: %s" % (seed_name, why["data"][0] if why["data"] else "")]
                why["callers"] = refs_in[:5]
        else:
            c = "unreachable"
            if not incoming.get(n):
                if n in gate_reason:
                    sub = "ledger"
                    why["reason"] = "ledger dead gate(s): " + "; ".join(gate_reason[n])[:300]
                elif empty:
                    sub = "stub"
                    why["reason"] = "empty body or padding, and nothing references it"
                elif mentions.get(n):
                    sub = "no references: compiled out"
                    why["reason"] = "no call in the IR; a call in the source at " + ", ".join(mentions[n][:3])
                else:
                    sub = "no references"
                    why["reason"] = "no caller, address taken, table, ROM word, callback stub, host or asm reference"
            else:
                sub = "only dead callers"
                why["reason"] = "referenced only from unreachable functions: " + ", ".join(refs_in[:6])
                if empty:
                    why["stub"] = True
        cls[n] = {"class": c, "sub": sub, **why}

    # ---- outputs
    unr = {n: v for n, v in cls.items() if v["class"] == "unreachable"}
    unsure = {n: v for n, v in cls.items() if v["class"] == "unsure"}
    reach = {n: v for n, v in cls.items() if v["class"] == "reachable"}
    count = lambda d: collections.Counter(v["sub"] for v in d.values())
    inputs = {"callgraph": opt["--callgraph"], "report": rep, "rom": opt["--rom"], "runs": runs,
              "extra_reached_by_runs": extra, "functions": len(universe), "reached": len(reached),
              "unreached": len(unreached)}
    json.dump({"inputs": inputs, "counts": {"unreachable": len(unr), "unsure": len(unsure), "reachable": len(reach),
                                            "by_sub": {"unreachable": count(unr), "unsure": count(unsure),
                                                       "reachable": count(reach)}},
               "contradictions": contradictions, "functions": unr},
              open(os.path.join(out, "unreachable.json"), "w"), indent=1, sort_keys=True)

    def area(n):
        f = F[n]["file"]
        m = re.search(r"fragments/([^/]+)/", f)
        return m.group(1) if m else f

    md = ["# Unreachable functions", "",
          "Functions %d, reached %d, not reached %d: **unreachable %d**, reachable but unreached %d, unsure %d. "
          "Reachable code = %d functions (%d runs-reached extra in newer runs)." % (
              len(universe), len(reached), len(unreached), len(unr), len(reach), len(unsure),
              len(universe) - len(unr), extra), "",
          "Inputs: `%s`; report `%s`; ROM `%s`. Method: tools/evidence/reachability.py (docstring)." % (
              opt["--callgraph"], rep, opt["--rom"]), "",
          "| class | sub-reason | functions |", "|---|---|---|"]
    for cname, d in (("unreachable", unr), ("reachable", reach), ("unsure", unsure)):
        for s, k in count(d).most_common():
            md.append("| %s | %s | %d |" % (cname, s, k))
    if contradictions:
        md += ["", "Contradictions (reached by a run but forced dead by an override or the ledger): " + ", ".join(contradictions)]
    for sub in sorted({v["sub"] for v in unr.values()}):
        md += ["", "## %s" % sub, ""]
        per = collections.defaultdict(list)
        for n, v in unr.items():
            if v["sub"] == sub:
                per[area(n)].append(n)
        md += ["| area | n | functions |", "|---|---|---|"]
        for a, ns in sorted(per.items(), key=lambda kv: (-len(kv[1]), kv[0])):
            md.append("| %s | %d | %s |" % (a, len(ns), ", ".join(sorted(ns))))
        sample = sorted(n for n, v in unr.items() if v["sub"] == sub)[:3]
        md += ["", "Evidence (first three): " + "; ".join("`%s`: %s" % (n, unr[n].get("reason", "")) for n in sample)]
    if never_loaded:
        md += ["", "## Fragments nothing loads", "", "| fragment | functions | evidence |", "|---|---|---|"]
        for k, why_ in sorted(never_loaded.items()):
            md.append("| %d | %d | %s |" % (k, len(frag_funcs[k]), why_))
    md += ["", "## Reading the sub-reasons", "",
           "- stub: empty body (or `return;`) or `_padding`, with no reference of any kind",
           "- no references: no caller, address-taken, table, ROM word, callback stub, host or assembly reference; "
           "`compiled out` when the source has a call the IR does not (preprocessor or constant condition)",
           "- only dead callers: every reference is from a function that is itself unreachable (reachability from the "
           "live roots, so cycles of dead code count)",
           "- fragment never loaded: no load site of the fragment (above)",
           "- ledger / override: decided by reading code, reason in unreachable.json (targets.py dead entries, "
           "tools/evidence/unreachable.txt)"]
    open(os.path.join(out, "UNREACHABLE.md"), "w").write("\n".join(md) + "\n")

    um = ["# Unsure: referenced only from data or host code", "",
          "%d functions have no C chain from a reached function; the only references are data words, callback stubs, "
          "fragment entries or host code. Each is live if some shipped data selects that slot / some scene loads that "
          "fragment. To settle one: find the table slot (named below), check what indexes it, or run the scene." % len(unsure),
          ""]
    for sub in sorted({v["sub"] for v in unsure.values()}):
        um += ["## %s" % sub, ""]
        per = collections.defaultdict(list)
        for n, v in unsure.items():
            if v["sub"] == sub:
                per[area(n)].append(n)
        um += ["| area | n | functions |", "|---|---|---|"]
        for a, ns in sorted(per.items(), key=lambda kv: (-len(kv[1]), kv[0])):
            um.append("| %s | %d | %s |" % (a, len(ns), ", ".join(sorted(ns))))
        um.append("")
    um += ["## Detail", ""]
    for n in sorted(unsure):
        v = unsure[n]
        um.append("- `%s` (%s:%s): %s%s" % (n, v["file"], v["line"], "; ".join(v.get("data", [])),
                                            "; callers " + ", ".join(v["callers"]) if v.get("callers") else ""))
    open(os.path.join(out, "unsure.md"), "w").write("\n".join(um) + "\n")
    json.dump({n: v for n, v in cls.items()}, open(os.path.join(out, "classes.json"), "w"), indent=1, sort_keys=True)
    print("functions %d reached %d unreached %d: unreachable %d, reachable %d, unsure %d (contradictions %d)" % (
        len(universe), len(reached), len(unreached), len(unr), len(reach), len(unsure), len(contradictions)))
    for cname, d in (("unreachable", unr), ("reachable", reach), ("unsure", unsure)):
        for s, k in count(d).most_common():
            print("  %-12s %-40s %d" % (cname, s, k))
    # recall check: reached functions the reference rules would call unreferenced (a missing indirect mechanism)
    miss = sorted(n for n in reached if not incoming.get(n) and uf.find(n) not in data_refs and
                  uf.find(n) not in host_refs and uf.find(n) not in entry_refs)
    print("reached functions outside the live closure (should be explained): %d" % len(miss))
    free = closure(data_seed)
    miss2 = sorted(n for n in reached if uf.find(n) not in free)
    print("reached functions outside the closure of the data/host/entry seeds alone (no run evidence used): %d" % len(miss2))
    if miss2:
        open(os.path.join(out, "reached_outside_static_closure.txt"), "w").write("\n".join(miss2) + "\n")
        print("  " + ", ".join(miss2[:40]))
    if miss:
        open(os.path.join(out, "reached_not_referenced.txt"), "w").write("\n".join(miss) + "\n")
        print("  " + ", ".join(miss[:30]))


if __name__ == "__main__":
    main()
