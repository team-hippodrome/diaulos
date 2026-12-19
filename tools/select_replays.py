#!/usr/bin/env python3 -I
"""Picks and runs only the replays that reach the code a change touched (a fast check for a fix, minutes instead of
the ~2 hours of the whole replay list).

  tools/select_replays.py index [--pipeline DIR | --runs DIR ...] [--out index.json]
  tools/select_replays.py plan  <change> [options]       what would run (picked replays, estimates, unreached functions)
  tools/select_replays.py run   <change> [options]       plan, then run the picked replays and print pass/fail

<change> (one of):
  --base REF        the working tree and commits against the merge base with REF (e.g. --base origin/main)
  --pr N            a pull request (merged or open): gh pr view / git fetch origin pull/N/head, never checked out
  --functions A,B   function names
  --files F1,F2     every function of these source files

How it works
  index  reads every replay's coverage.json ("functions": the names reached) and run_status.json (frames, seconds)
         from a pipeline's run dirs (tools/evidence/run_all.py output: <dir>/evidence/runs/*, evidence-debug/runs/*)
         into one JSON (default <scratch>/replay-coverage/select/index.json, $REPLAY_SELECT_INDEX, or --index).
         Regenerate it after a pipeline run; a stale index only costs precision (a new replay is unknown to it, a
         function added since reads as "reached by no replay").
  plan   maps the diff's changed lines to the enclosing C functions (old side for removed lines, new side for added
         ones; comment-only changes are ignored). A change outside any function (struct, table, macro, prototype) is
         traced to the functions that use the changed names (git grep, up to two macro hops; names used in more than
         --wide-files files are listed as "too common to trace"); those "dependents" count 10x less than the
         changed functions and are covered only while they cost less than --wide-secs of extra run time.
         Changes outside the decomp's C sources (src/ C++, libultraship, CMake) have no function map: the plan says
         so and runs the larger smoke set (--smoke defaults to 8 instead of 4).
         Picks the replays by greedy set cover (new changed functions covered / estimated solo seconds), --cover K
         asks for K different replays per function (default 2: a function is a coarse unit, a second replay is cheap insurance), adds the smoke set (cheap replays covering the
         most commonly reached code, chosen from the data) and lists the changed functions no replay reaches.
  run    runs the picked replays at --jobs at once (default 6, the sweet spot on a 10-core M-series Mac) through
         tools/run_replays.py on --port-bin, longest first; --evidence runs the instrumented build instead
         (tools/evidence/run_all.py) and checks that the changed functions are really hit. Prints OK/CRASH/...
         per replay and the time taken; exit status 1 when one did not pass. --budget SECONDS keeps the best value
         per cost that fits the wall time and says what it dropped.
         No pictures are drawn (PORT_NO_RENDER=1, about half the CPU): a replay passes when it reaches its stop frame,
         and a hang ends at 3x its pipeline time (tools/replay_timeouts.py). --render draws them, as before.
Every game launch sets PORT_HIDDEN_WINDOW=1 (run_replays.py / evidence/run.py do).

Common options: --index F, --jobs N (6), --cover K, --smoke N, --no-smoke, --budget S, --json (plan as JSON),
  --port-bin PATH (build/diaulos), --evidence --bin PATH (build-evidence/diaulos), --rom, --debug-rom,
  --replay-dir DIR (fixtures: .flash saves, gb/ saves: default this checkout's replays/, else the main checkout's),
  --out DIR (default <scratch>/replay-coverage/replay-select/run-<time>), --repo OWNER/REPO (for --pr).
"""
import argparse, bisect, collections, glob, json, os, re, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(HERE, "evidence"))
import zfile

# estimated solo seconds = pipeline seconds (10 runs at once on the instrumented build) * these factors
# (calibrated on this machine: see the commit message; --solo-scale overrides)
SOLO_SCALE = {"plain": 0.7, "evidence": 0.65}
OVERHEAD = 3.0  # startup + teardown per run, seconds
SMOKE_EXCLUDE_ENV = ("PORT_GB_ROM", "PORT_GB_ROM2")  # (needs cartridge dumps: not in every checkout)
SOURCE_DIRS = ("game/src", "game/include", "src")
SOURCE_EXT = (".c", ".h", ".cpp", ".hpp", ".cc")
IGNORED_PREFIX = ("docs/", "tools/", "replays/", "translation/", "android/", ".github/", "README", "LICENSE")
ENGINE_PREFIX = ("src/", "libultraship/", "cmake/", "CMakeLists.txt", "hippodrome-utils/")
KEYWORDS = set("""auto break case char const continue default do double else enum extern float for goto if inline int long
register return short signed sizeof static struct switch typedef union unsigned void volatile while NULL TRUE FALSE
u8 u16 u32 u64 s8 s16 s32 s64 f32 f64 bool size_t""".split())


# ---------------------------------------------------------------- locations

def scratch_dir():
    """<...>/scratch/replay-coverage found above this checkout (a worktree sits in Pokemon/worktrees/)"""
    d = ROOT
    for _ in range(6):
        c = os.path.join(d, "scratch", "replay-coverage")
        if os.path.isdir(c):
            return c
        d = os.path.dirname(d)
    return None


def git(*args, check=True, cwd=ROOT):
    r = subprocess.run(["git", "-C", cwd] + list(args), capture_output=True, text=True, errors="replace")
    if check and r.returncode != 0:
        sys.exit("git %s failed: %s" % (" ".join(args), r.stderr.strip()))
    return r.stdout


def main_checkout():
    for line in git("worktree", "list", "--porcelain", check=False).splitlines():
        if line.startswith("worktree "):
            return line[9:]
    return ROOT


def default_index_path():
    if os.environ.get("REPLAY_SELECT_INDEX"):
        return os.environ["REPLAY_SELECT_INDEX"]
    s = scratch_dir()
    return os.path.join(s or tempfile.gettempdir(), "select", "index.json")


def manifest_file(replay_dir):
    from evcommon import manifest
    return manifest(os.path.join(replay_dir, "replays.txt"))


# ---------------------------------------------------------------- the index

def latest_pipeline():
    s = scratch_dir()
    if not s:
        return None
    cands = [d for d in glob.glob(os.path.join(s, "verify", "pipeline*")) if os.path.isdir(os.path.join(d, "evidence"))]
    cands.sort(key=lambda d: os.path.getmtime(os.path.join(d, "driver.log"))
               if os.path.exists(os.path.join(d, "driver.log")) else os.path.getmtime(d))
    return cands[-1] if cands else None


def load_run(rundir):
    try:
        st = json.load(open(os.path.join(rundir, "run_status.json")))
        cov = zfile.load_json(os.path.join(rundir, "coverage.json"))
    except (OSError, ValueError):
        return None
    funcs = [f for f, v in cov.get("functions", {}).items() if not isinstance(v, dict) or v.get("count", 1) > 0]
    return st, funcs


def build_index(run_roots, out, replay_dir):
    listed = manifest_file(replay_dir)
    names, replays = {}, {}
    fn_ids = {}
    for root in run_roots:
        for d in sorted(glob.glob(os.path.join(root, "*"))):
            got = load_run(d)
            if not got:
                continue
            st, funcs = got
            name = os.path.basename(d)
            ids = sorted(fn_ids.setdefault(f, len(fn_ids)) for f in funcs)
            env = (listed.get(name) or (None, {}, False))[1]
            replays[name] = {"seconds": st.get("seconds", 0), "frames": st.get("frames", 0), "status": st.get("status"),
                             "debug_rom": name.startswith("debug") or env.get("PORT_ANY_ROM") == "1",
                             "gb": any(k in env for k in SMOKE_EXCLUDE_ENV) or "PORT_GB_SAVE" in env,
                             "long": bool((listed.get(name) or (None, {}, False))[2]),
                             "fn": ids, "src": root}
    table = [None] * len(fn_ids)
    for f, i in fn_ids.items():
        table[i] = f
    common = collections.Counter(i for r in replays.values() for i in r["fn"])
    index = {"made": time.strftime("%Y-%m-%d %H:%M"), "roots": [os.path.abspath(r) for r in run_roots],
             "functions": table, "replays": replays}
    index["smoke"] = choose_smoke(index, common)
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, "w") as f:
        json.dump(index, f, separators=(",", ":"))
    return index


def choose_smoke(index, common, n=12, listed=None):
    """cheap replays covering the most commonly reached code: greedy, weight of a function = share of replays reaching it"""
    reps = index["replays"]
    total = len(reps)
    weight = {i: c / total for i, c in common.items()}
    cand = {k: v for k, v in reps.items() if not v["debug_rom"] and v["status"] == "ok" and not v["gb"] and not v["long"]}
    covered, out = set(), []
    if "intro" in cand:  # the boot: always in
        out.append("intro")
        covered.update(cand["intro"]["fn"])
    while len(out) < n:
        best, best_r = 0.0, None
        for k, v in cand.items():
            if k in out:
                continue
            gain = sum(weight[i] for i in v["fn"] if i not in covered)
            r = gain / (v["seconds"] + 5.0)
            if r > best:
                best, best_r = r, k
        if not best_r:
            break
        out.append(best_r)
        covered.update(cand[best_r]["fn"])
    return out


def load_index(path):
    if not os.path.exists(path):
        sys.exit("no index at %s: run  tools/select_replays.py index  first (--pipeline DIR)" % path)
    ix = json.load(open(path))
    ix["by_fn"] = collections.defaultdict(list)
    for name, r in ix["replays"].items():
        for i in r["fn"]:
            ix["by_fn"][ix["functions"][i]].append(name)
    return ix


# ---------------------------------------------------------------- C source scanning

def strip_comments(text):
    """lines with comments blanked and string/char literal contents blanked (preprocessor lines keep their text)"""
    out, in_block, in_pp = [], False, False
    for line in text.split("\n"):
        res, i, n = [], 0, len(line)
        pp = in_pp or (not in_block and line.lstrip().startswith("#"))
        while i < n:
            c = line[i]
            if in_block:
                if line.startswith("*/", i):
                    in_block = False
                    i += 2
                    res.append(" ")
                else:
                    i += 1
                    res.append(" ")
                continue
            if line.startswith("/*", i):
                in_block = True
                i += 2
                res.append(" ")
            elif line.startswith("//", i):
                break
            elif c in "\"'" and not pp:
                j = i + 1
                while j < n and line[j] != c:
                    j += 2 if line[j] == "\\" else 1
                res.append(c + " " * max(0, j - i - 1) + (c if j < n else ""))
                i = j + 1
            else:
                res.append(c)
                i += 1
        s = "".join(res)
        in_pp = pp and s.rstrip().endswith("\\")
        out.append((s, pp))
    return out


FUNC_NAME = re.compile(r"([A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)*)\s*\(")


def func_name(preface):
    """the name of a function definition from the text before its '{', or None when it is not one"""
    pre = preface.strip()
    if not pre or not pre.endswith(")") and not re.search(r"\)\s*(const|noexcept|__attribute__\s*\(\(.*\)\))?\s*$", pre):
        return None
    if pre.startswith(("typedef", "enum", "union")) or "(" not in pre:
        return None
    depth = 0
    for ch in pre:  # a '=' outside parentheses: an initializer, not a function
        depth += ch == "("
        depth -= ch == ")"
        if ch == "=" and depth == 0:
            return None
    depth, pos = 0, 0
    for m in FUNC_NAME.finditer(pre):
        d = pre[:m.start()].count("(") - pre[:m.start()].count(")")
        if d == 0 and m.group(1) not in ("__attribute__", "if", "while", "for", "switch", "sizeof"):
            return m.group(1).split("::")[-1]
    return None


class Scanned:
    """functions (name, first line, last line) and other top-level blocks (struct, table: tag names, lines) of a file"""

    def __init__(self, text):
        lines = strip_comments(text)
        self.clean = [l for l, _ in lines]
        self.pp = [p for _, p in lines]
        self.funcs, self.blocks = [], []
        depth, stmt, stmt_line, cur, tail, trans = 0, [], None, None, None, 0
        for ln, (line, pp) in enumerate(lines, 1):
            if pp:
                continue
            for ch in line + "\n":
                if depth == 0:
                    if ch == "{":
                        pre = "".join(stmt)
                        if re.search(r"\b(namespace\s*\w*|extern\s*\"\s*\")\s*$", pre):
                            trans += 1
                            stmt, stmt_line = [], None
                            continue
                        name = func_name(pre)
                        cur = {"name": name, "start": stmt_line or ln, "pre": pre}
                        depth, stmt, stmt_line, tail = 1, [], None, None
                    elif ch == "}":
                        if trans:
                            trans -= 1
                        stmt, stmt_line = [], None
                    elif ch == ";":
                        if tail is not None:
                            tail["tail"] = "".join(stmt)
                            tail = None
                        stmt, stmt_line = [], None
                    else:
                        stmt.append(ch)
                        if stmt_line is None and not ch.isspace():
                            stmt_line = ln
                else:
                    if ch == "{":
                        depth += 1
                    elif ch == "}":
                        depth -= 1
                        if depth == 0:
                            cur["end"] = ln
                            if cur["name"]:
                                self.funcs.append((cur["name"], cur["start"], cur["end"]))
                                tail = None
                            else:
                                cur["tail"] = ""
                                self.blocks.append(cur)
                                tail = cur
                            cur = None
        self._starts = [f[1] for f in self.funcs]
        self.names = {f[0] for f in self.funcs}

    def func_at(self, line):
        i = bisect.bisect_right(self._starts, line) - 1
        if i >= 0 and self.funcs[i][1] <= line <= self.funcs[i][2]:
            return self.funcs[i][0]
        return None

    def block_at(self, line):
        for b in self.blocks:
            if b["start"] <= line <= b["end"]:
                return b
        return None

    def significant(self, line):
        return 1 <= line <= len(self.clean) and self.clean[line - 1].strip() != ""

    def idents(self, line):
        return set(re.findall(r"[A-Za-z_]\w*", self.clean[line - 1])) - KEYWORDS


def block_tags(b):
    """names that identify a struct / table: its own words before '{' and its declarator after '}'"""
    words = set(re.findall(r"[A-Za-z_]\w*", b["pre"] + " " + b.get("tail", ""))) - KEYWORDS
    return words


# ---------------------------------------------------------------- the change

class Change:
    def __init__(self):
        self.direct = collections.OrderedDict()   # function -> [source files]
        self.removed = set()                      # in the old text only
        self.tokens = collections.OrderedDict()   # name -> why
        self.engine = []                          # changed files with no function map
        self.ignored = []
        self.notes = []
        self.unmatched = []                       # changed lines not in any function nor traceable

    def add(self, fn, path):
        self.direct.setdefault(fn, [])
        if path not in self.direct[fn]:
            self.direct[fn].append(path)


def show(ref, path):
    """file text at a git ref (None: the working tree)"""
    if ref is None:
        try:
            return open(os.path.join(ROOT, path), errors="replace").read()
        except OSError:
            return None
    r = subprocess.run(["git", "-C", ROOT, "show", "%s:%s" % (ref, path)], capture_output=True, text=True, errors="replace")
    return r.stdout if r.returncode == 0 else None


HUNK = re.compile(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@")


def parse_diff(diff):
    """[(old path, new path, [(old start, old count, new start, new count)])]"""
    files, cur = [], None
    for line in diff.split("\n"):
        if line.startswith("diff --git "):
            cur = [None, None, []]
            files.append(cur)
        elif cur is not None and line.startswith("--- "):
            cur[0] = None if line.endswith("/dev/null") else line[6:]
        elif cur is not None and line.startswith("+++ "):
            cur[1] = None if line.endswith("/dev/null") else line[6:]
        elif cur is not None:
            m = HUNK.match(line)
            if m:
                a, b, c, d = m.groups()
                cur[2].append((int(a), 1 if b is None else int(b), int(c), 1 if d is None else int(d)))
    return files


def analyse(diff, old_ref, new_ref):
    ch = Change()
    for old_path, new_path, hunks in parse_diff(diff):
        path = new_path or old_path
        if not path:
            continue
        if path.startswith(IGNORED_PREFIX) and not path.startswith("src/"):
            ch.ignored.append(path)
            continue
        if not path.endswith(SOURCE_EXT):
            if path.startswith(ENGINE_PREFIX) or path.endswith((".s", ".S", ".cmake", ".txt", ".inc", ".in")):
                ch.engine.append(path)
            else:
                ch.ignored.append(path)
            continue
        if path.startswith(("src/", "libultraship/")) and path.endswith((".cpp", ".cc", ".hpp")) or \
                path.startswith("libultraship/"):
            ch.engine.append(path)
            continue
        old_text = show(old_ref, old_path) if old_path else None
        new_text = show(new_ref, new_path) if new_path else None
        old = Scanned(old_text) if old_text else None
        new = Scanned(new_text) if new_text else None
        if path.startswith("src/"):
            ch.engine.append(path)  # (its C functions are still mapped: Port_* ones are in the index)
        for a, b, c, d in hunks:
            old_lines = range(a, a + b)
            new_lines = range(c, c + d)
            loose_tokens = set()
            for scan, lines in ((old, old_lines), (new, new_lines)):
                if not scan:
                    continue
                for ln in lines:
                    if not scan.significant(ln):
                        continue
                    fn = scan.func_at(ln)
                    if fn:
                        ch.add(fn, path)
                        continue
                    blk = scan.block_at(ln)
                    if blk:
                        for t in block_tags(blk):
                            ch.tokens.setdefault(t, "%s: block near line %d" % (path, ln))
                        continue
                    text = scan.clean[ln - 1].strip()
                    if text.startswith("#include"):
                        continue
                    m = re.match(r"#\s*define\s+([A-Za-z_]\w*)", text)
                    if m:
                        ch.tokens.setdefault(m.group(1), "%s:%d #define" % (path, ln))
                    elif scan is old or b > 0:  # a removed/modified declaration, not a pure addition
                        for t in scan.idents(ln):
                            loose_tokens.add(t)
                        ch.unmatched.append("%s:%d" % (path, ln))
            if b > 0 or loose_tokens:
                for t in loose_tokens:
                    ch.tokens.setdefault(t, "%s: changed declaration" % path)
        if old and new:
            ch.removed |= {f for f in old.names if f not in new.names}
        elif old:
            ch.removed |= old.names
    for f in list(ch.direct):
        if f in ch.removed and not (new_ref is None and False):
            pass
    return ch


def functions_of_files(files):
    ch = Change()
    for p in files:
        t = show(None, p)
        if t is None:
            sys.exit("no such file: %s" % p)
        for name in Scanned(t).names:
            ch.add(name, p)
    return ch


def dependents(ch, ref, wide_files):
    """functions using the changed non-function names (two macro hops); returns (dependents {fn: token}, too_common {tok: files})"""
    deps, too_common = collections.OrderedDict(), {}
    scans = {}
    seen = set()
    todo = list(ch.tokens)
    for hop in range(3):
        nxt = []
        for tok in todo:
            if tok in seen or len(tok) < 3:
                continue
            seen.add(tok)
            args = ["grep", "-n", "-w", "-I", "-F", "-e", tok] + ([ref] if ref else []) + ["--"] + \
                   ["%s" % d for d in SOURCE_DIRS]
            hits = []
            for l in git(*args, check=False).splitlines():
                if ref and l.startswith(ref + ":"):
                    l = l[len(ref) + 1:]
                p = l.split(":", 2)
                if len(p) == 3 and p[1].isdigit() and p[0].endswith(SOURCE_EXT):
                    hits.append((p[0], int(p[1])))
            files = {h[0] for h in hits}
            if len(files) > wide_files:
                too_common[tok] = len(files)
                continue
            for path, ln in hits:
                if path not in scans:
                    t = show(ref, path)
                    scans[path] = Scanned(t) if t else None
                sc = scans[path]
                if not sc:
                    continue
                fn = sc.func_at(ln)
                if fn:
                    deps.setdefault(fn, tok)
                elif hop < 2:  # a macro or inline in a header using the name: its own users are next
                    for k in range(ln, max(0, ln - 12), -1):
                        m = re.match(r"\s*#\s*define\s+([A-Za-z_]\w*)", sc.clean[k - 1])
                        if m:
                            nxt.append(m.group(1))
                            break
        todo = nxt
        if not todo:
            break
    return deps, too_common


# ---------------------------------------------------------------- getting the diff

def diff_for_base(base):
    mb = git("merge-base", base, "HEAD").strip()
    return git("diff", "-U0", "--no-color", "--no-renames", mb, "--"), mb, None  # (working tree)


def diff_for_pr(n, repo):
    cmd = ["gh", "pr", "view", str(n), "--json", "state,baseRefName,headRefOid,mergeCommit"] + (["-R", repo] if repo else [])
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
    if r.returncode:
        sys.exit("gh pr view failed: %s" % r.stderr.strip())
    info = json.loads(r.stdout)
    merge = (info.get("mergeCommit") or {}).get("oid")
    if info["state"] == "MERGED" and merge:
        git("cat-file", "-e", merge + "^{commit}", check=False)
        if subprocess.run(["git", "-C", ROOT, "cat-file", "-e", merge], capture_output=True).returncode:
            git("fetch", "-q", "origin", info["baseRefName"])
        old, new = merge + "^1", merge
    else:
        git("fetch", "-q", "origin", "pull/%d/head" % n, info["baseRefName"])
        head = info["headRefOid"]
        old, new = git("merge-base", "origin/" + info["baseRefName"], head).strip(), head
    return git("diff", "-U0", "--no-color", "--no-renames", old, new, "--"), old, new


# ---------------------------------------------------------------- selection

def est_secs(r, scale):
    return r["seconds"] * scale + OVERHEAD


def makespan(costs, jobs):
    load = [0.0] * jobs
    for c in sorted(costs, reverse=True):
        i = load.index(min(load))
        load[i] += c
    return max(load) if load else 0.0


def select(ix, direct, deps, cover, scale, wide_secs, smoke_n, budget, jobs, usable):
    """greedy weighted set cover; returns (picked [(name, covers, why)], uncovered direct, uncovered deps)"""
    reps = ix["replays"]
    sets = {n: set(ix["functions"][i] for i in r["fn"]) for n, r in reps.items() if usable(n)}
    need = {}
    weight = {}
    for f in direct:
        k = [n for n in ix["by_fn"].get(f, []) if n in sets]
        if k:
            need[f], weight[f] = min(cover, len(k)), 1.0
    for f in deps:
        if f in need:
            continue
        k = [n for n in ix["by_fn"].get(f, []) if n in sets]
        if k:
            need[f], weight[f] = 1, 0.1
    picked, extra = [], 0.0
    while True:
        best, best_n, best_g = 0.0, None, None
        for n, s in sets.items():
            if n in [p[0] for p in picked]:
                continue
            g = [f for f in s if need.get(f, 0) > 0]
            if not g:
                continue
            val = sum(weight[f] for f in g)
            ratio = val / est_secs(reps[n], scale)
            if ratio > best:
                best, best_n, best_g = ratio, n, g
        if not best_n:
            break
        direct_gain = any(weight[f] == 1.0 for f in best_g)
        c = est_secs(reps[best_n], scale)
        if not direct_gain:
            if extra + c > wide_secs:
                # a cheaper dependent-only replay may still fit: drop this one from consideration
                sets.pop(best_n)
                continue
            extra += c
        for f in best_g:
            need[f] -= 1
        picked.append((best_n, sorted(f for f in best_g if f in direct or weight[f] == 1.0) or sorted(best_g)[:3],
                       "changed" if direct_gain else "dependent"))
    unc_direct = [f for f in direct if f not in need or need[f] > 0 and not ix["by_fn"].get(f)]
    unc_direct = [f for f in direct if not [n for n in ix["by_fn"].get(f, []) if usable(n)]]
    unc_deps = [f for f in deps if f in need and need[f] > 0]
    # smoke set
    chosen = {p[0] for p in picked}
    for n in ix["smoke"]:
        if len([p for p in picked if p[2] == "smoke"]) >= smoke_n:
            break
        if n not in chosen and usable(n):
            picked.append((n, [], "smoke"))
            chosen.add(n)
    return picked, unc_direct, unc_deps


def trim_budget(picked, ix, scale, budget, jobs):
    if not budget:
        return picked, []
    keep, dropped, costs = [], [], []
    for p in picked:
        c = est_secs(ix["replays"][p[0]], scale)
        if makespan(costs + [c], jobs) <= budget:
            keep.append(p)
            costs.append(c)
        else:
            dropped.append(p)
    return keep, dropped


PR_CITE = re.compile(r"\bPRs?\s+((?:#?\d+(?:\s*(?:,|and|&)\s*)?)+)")


def cited_prs(replay_dir):
    """PR number -> replays whose comment in replays.txt cites it ("needs PR #N")"""
    out = collections.defaultdict(list)
    path = os.path.join(replay_dir, "replays.txt")
    if os.path.exists(path):
        for line in open(path):
            if line.startswith("#") or "#" not in line:
                continue
            body, comment = line.split("#", 1)
            if not body.split():
                continue
            for m in PR_CITE.finditer(comment):
                for n in re.findall(r"\d+", m.group(1)):
                    out[int(n)].append(body.split()[0])
    return out


# ---------------------------------------------------------------- running

def find_roms(args):
    rom = args.rom or os.environ.get("ROM") or os.environ.get("PORT_ROM")
    d = ROOT
    for _ in range(6):
        c = os.path.join(d, "pokestadiumgs", "baseroms", "us", "baserom.z64")
        if not rom and os.path.exists(c):
            rom = c
        d = os.path.dirname(d)
    s = scratch_dir()
    dbg = args.debug_rom or os.environ.get("DEBUG_ROM")
    if not dbg and s and os.path.exists(os.path.join(s, "menus", "debugrom", "debug_flag.z64")):
        dbg = os.path.join(s, "menus", "debugrom", "debug_flag.z64")
    return rom, dbg


def run_picked(args, names, ix, replay_dir, changed, scale):
    rom, dbg = find_roms(args)
    out = os.path.abspath(args.out or os.path.join(scratch_dir() or tempfile.gettempdir(), "replay-select",
                                                   "run-" + time.strftime("%Y%m%d-%H%M%S")))
    os.makedirs(out, exist_ok=True)
    main = os.path.join(ROOT, "tools", "evidence", "run_all.py") if args.evidence else os.path.join(ROOT, "tools", "run_replays.py")
    binary = os.path.abspath(args.bin if args.evidence else args.port_bin)
    if not os.path.exists(binary):
        sys.exit("binary not found: %s" % binary)
    gb = args.gb_dir or default_gb_dir()
    order = sorted(names, key=lambda n: -ix["replays"][n]["seconds"])  # longest first: the shortest finish time

    def one(n):
        use = dbg if ix["replays"][n]["debug_rom"] else rom
        if not use or not os.path.exists(use):
            return n, "SKIPPED", 0.0, "no %s ROM (--%s)" % ("debug" if ix["replays"][n]["debug_rom"] else "base",
                                                           "debug-rom" if ix["replays"][n]["debug_rom"] else "rom"), []
        odir = os.path.join(out, n)
        os.makedirs(odir, exist_ok=True)
        t0 = time.time()
        if args.evidence:
            cmd = [sys.executable, "-I", main, odir, "--bin", binary, "--rom", use, "--replays", replay_dir, "--jobs", "1",
                   "--no-report", n] + (["--render"] if args.render else [])
        else:
            cmd = [sys.executable, "-I", main, "-j", "1", "--port-bin", binary, "--rom", use, "--out", odir,
                   "--replay-dir", replay_dir, "--gb-dir", gb, n] + ([] if args.render else ["--no-render"])
        env = dict(os.environ, PORT_HIDDEN_WINDOW="1")
        if args.render:  # (with pictures run_replays.py allows 120 s: too short on a busy machine; without them each
            env.setdefault("PORT_REPLAY_TIMEOUT", "900")  # replay gets 3x its pipeline time, tools/replay_timeouts.py)
        r = subprocess.run(cmd, capture_output=True, text=True, env=env, errors="replace")
        secs = time.time() - t0
        open(os.path.join(odir, "select.log"), "w").write(r.stdout + r.stderr)
        hit = []
        if args.evidence:
            try:
                s = json.load(open(os.path.join(odir, "summary.json")))["runs"][0]
                status, note = s["status"].upper(), s.get("note") or ""
                status = "OK" if status == "OK" else status
            except (OSError, ValueError, KeyError, IndexError):
                status, note = "CRASH", "no summary: see %s/select.log" % odir
            got = load_run(os.path.join(odir, "runs", n))
            if got:
                hit = [f for f in changed if f in set(got[1])]
        else:
            try:
                s = json.load(open(os.path.join(odir, n + ".result.json")))
                status, note = s["status"], s["note"]
            except (OSError, ValueError):
                status, note = "CRASH", "no result: see %s/select.log" % odir
        for f in glob.glob(os.path.join(odir, "**", "*.ppm"), recursive=True) + \
                glob.glob(os.path.join(odir, "**", "*.profraw"), recursive=True) + \
                glob.glob(os.path.join(odir, "**", "*.profdata"), recursive=True):
            try:
                os.remove(f)
            except OSError:
                pass
        print("  %-34s %-8s %6.1f s  %s" % (n, status, secs, note), flush=True)
        return n, status, secs, note, hit

    t0 = time.time()
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        rows = list(pool.map(one, order))
    return rows, time.time() - t0, out


# ---------------------------------------------------------------- command line

def fmt_secs(s):
    return "%d:%02d" % (s // 60, s % 60)


def plan_from_args(args):
    ix = load_index(args.index)
    replay_dir = args.replay_dir or default_replay_dir()
    if args.replays:
        names = args.replays.split(",")
        for n in names:
            if n not in ix["replays"]:
                sys.exit("not in the index: %s" % n)
        return dict(ix=ix, ch=Change(), deps={}, too_common={}, picked=[(n, [], "named") for n in names], dropped=[],
                    unc_direct=[], unc_deps=[], unusable={}, scale=args.solo_scale or SOLO_SCALE["evidence" if args.evidence else "plain"],
                    title="named replays", wide=False, replay_dir=replay_dir, pr=None)
    note_pr = None
    if args.base:
        diff, old, new = diff_for_base(args.base)
        ch = analyse(diff, old, new)
        title = "changes against %s" % args.base
    elif args.pr:
        diff, old, new = diff_for_pr(args.pr, args.repo)
        ch = analyse(diff, old, new)
        title = "PR #%d" % args.pr
        note_pr = args.pr
    elif args.functions:
        ch = Change()
        for f in args.functions.split(","):
            ch.add(f.strip(), "(named)")
        new, title = None, "named functions"
    elif args.files:
        ch = functions_of_files(args.files.split(","))
        new, title = None, "all functions of the named files"
    else:
        sys.exit("give a change: --base REF, --pr N, --functions A,B or --files F1,F2")
    wide = bool(ch.engine)
    deps, too_common = ({}, {})
    if ch.tokens:
        deps, too_common = dependents(ch, new, args.wide_files)
        deps = collections.OrderedDict((f, t) for f, t in deps.items() if f not in ch.direct)
    scale = args.solo_scale or SOLO_SCALE["evidence" if args.evidence else "plain"]
    listed = manifest_file(replay_dir)
    gb_dir = args.gb_dir or default_gb_dir()
    rom, dbg = find_roms(args)
    unusable = {}
    for n, r in ix["replays"].items():
        miss = fixture_missing((listed.get(n) or (None, {}, False))[1], replay_dir, gb_dir)
        if r["debug_rom"] and not (dbg and os.path.exists(dbg)):
            miss.append("debug-flag ROM (--debug-rom)")
        if miss:
            unusable[n] = miss
    usable = lambda n: n not in unusable
    smoke_n = args.smoke if args.smoke is not None else (8 if wide else 4)
    if args.no_smoke:
        smoke_n = 0
    picked, unc_direct, unc_deps = select(ix, list(ch.direct), deps, args.cover, scale, args.wide_secs, smoke_n,
                                          args.budget, args.jobs, usable)
    if note_pr:
        have = {x[0] for x in picked}
        for n in cited_prs(replay_dir).get(note_pr, []):
            if n not in have:
                picked.insert(0, (n, [], "cited"))
    picked, dropped = trim_budget(picked, ix, scale, args.budget, args.jobs)
    return dict(ix=ix, ch=ch, deps=deps, too_common=too_common, picked=picked, dropped=dropped, unc_direct=unc_direct,
                unc_deps=unc_deps, unusable=unusable, scale=scale, title=title, wide=wide, replay_dir=replay_dir, pr=note_pr)


def default_bin(build):
    """build/diaulos of this checkout, else the main checkout's"""
    for root in (ROOT, main_checkout()):
        p = os.path.join(root, build, "diaulos.exe" if os.name == "nt" else "diaulos")
        if os.path.exists(p):
            return p
    return os.path.join(ROOT, build, "diaulos")


def default_gb_dir():
    for root in (ROOT, main_checkout()):
        if os.path.isdir(os.path.join(root, "gb")):
            return os.path.join(root, "gb")
    return os.path.join(ROOT, "gb")


def fixture_missing(env, replay_dir, gb_dir):
    """the files a replay's settings name that this machine lacks (cartridge dumps and saves)"""
    out = []
    for k, v in env.items():
        if v.startswith(("gb/", "replays/")) or k in ("PORT_GB_ROM", "PORT_GB_ROM2", "PORT_GB_SAVE", "PORT_GB_SAVE2"):
            cands = [os.path.join(ROOT, v), os.path.join(os.path.dirname(replay_dir), v), os.path.join(replay_dir, v)]
            if v.startswith("gb/"):
                cands.append(os.path.join(gb_dir, v[3:]))
            if not any(os.path.isfile(c) for c in cands):
                out.append(v)
    return out


def default_replay_dir():
    local = os.path.join(ROOT, "replays")
    mainco = os.path.join(main_checkout(), "replays")
    if os.path.isdir(mainco) and len(glob.glob(os.path.join(mainco, "*.flash"))) > len(glob.glob(os.path.join(local, "*.flash"))):
        return mainco
    return local


def print_plan(p, args):
    ix, ch = p["ix"], p["ch"]
    reps = ix["replays"]
    print("%s: %d changed function(s), %d dependent(s) of changed declarations" % (p["title"], len(ch.direct), len(p["deps"])))
    for f, files in ch.direct.items():
        n = len(ix["by_fn"].get(f, []))
        print("  %-36s %s  reached by %d replay(s)" % (f, os.path.basename(files[0]), n))
    if ch.tokens:
        print("changed names outside functions (struct, table, macro, declaration): %s" % ", ".join(ch.tokens))
        if p["too_common"]:
            print("  too common to trace (used in more than %d files): %s" % (
                args.wide_files, ", ".join("%s (%d)" % kv for kv in p["too_common"].items())))
    if ch.engine:
        print("WIDE CHANGE: port/engine files with no function map (%s): running the larger smoke set; the "
              "whole-pipeline run is the real check for these" % ", ".join(sorted(set(ch.engine))[:6]))
    if ch.ignored:
        print("ignored (docs, tools, replays, ...): %d file(s)" % len(ch.ignored))
    scale = p["scale"]
    costs = [est_secs(reps[n], scale) for n, _, _ in p["picked"]]
    print("\npicked %d replay(s):" % len(p["picked"]))
    for (n, covers, why), c in zip(p["picked"], costs):
        extra = ", ".join(covers[:3]) + (" ..." if len(covers) > 3 else "")
        print("  %-34s ~%4.0f s  %-9s %s" % (n, c, why, extra))
    wall = makespan(costs, args.jobs)
    full = makespan([est_secs(r, scale) for r in reps.values()], args.jobs)
    print("estimated: %s wall at -j %d (sum %.0f s), whole list %s (%d replays)" % (
        fmt_secs(wall), args.jobs, sum(costs), fmt_secs(full), len(reps)))
    if p["dropped"]:
        print("dropped by --budget %d: %s" % (args.budget, ", ".join(d[0] for d in p["dropped"])))
    if p["unc_direct"]:
        print("changed functions NO replay reaches (%d): %s" % (len(p["unc_direct"]), ", ".join(p["unc_direct"])))
        print("  (new functions, port-only code, or code the replays never get to: needs a new route or a manual check)")
    if p["unusable"] and any(n in p["unusable"] for f in p["ch"].direct for n in ix["by_fn"].get(f, [])):
        print("replays that reach changed code but cannot run here (missing files): %s" % ", ".join(sorted(
            {n for f in p["ch"].direct for n in ix["by_fn"].get(f, []) if n in p["unusable"]})[:8]))
    if p["unc_deps"]:
        print("dependents left uncovered (--wide-secs): %d" % len(p["unc_deps"]))
    if p["pr"]:
        cited = cited_prs(p["replay_dir"]).get(p["pr"], [])
        if cited:
            names = {x[0] for x in p["picked"]}
            print("replays.txt cites PR #%d in: %s" % (p["pr"], ", ".join("%s (%s)" % (c, "picked" if c in names else "NOT picked")
                                                                       for c in cited)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("cmd", choices=["index", "plan", "run"])
    ap.add_argument("--pipeline")
    ap.add_argument("--runs", nargs="*")
    ap.add_argument("--out")
    ap.add_argument("--index", default=default_index_path())
    ap.add_argument("--base")
    ap.add_argument("--pr", type=int)
    ap.add_argument("--repo")
    ap.add_argument("--functions")
    ap.add_argument("--files")
    ap.add_argument("--replays", help="run exactly these replays (comma separated), no change analysis")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--cover", type=int, default=2)
    ap.add_argument("--smoke", type=int)
    ap.add_argument("--no-smoke", action="store_true")
    ap.add_argument("--budget", type=int, default=0)
    ap.add_argument("--wide-files", type=int, default=25)
    ap.add_argument("--wide-secs", type=int, default=90)
    ap.add_argument("--solo-scale", type=float)
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--evidence", action="store_true")
    ap.add_argument("--render", action="store_true")
    ap.add_argument("--port-bin", default=default_bin("build"))
    ap.add_argument("--bin", default=default_bin("build-evidence"))
    ap.add_argument("--rom")
    ap.add_argument("--debug-rom")
    ap.add_argument("--replay-dir")
    ap.add_argument("--gb-dir", help="the Game Boy cartridge dumps (default: gb/ of this or the main checkout)")
    args = ap.parse_args()

    if args.cmd == "index":
        roots = args.runs
        if not roots:
            pipe = args.pipeline or latest_pipeline()
            if not pipe:
                sys.exit("no pipeline found: give --pipeline DIR (holding evidence/runs and evidence-debug/runs) or --runs DIR ...")
            roots = [r for r in (os.path.join(pipe, "evidence", "runs"), os.path.join(pipe, "evidence-debug", "runs"))
                     if os.path.isdir(r)]
        replay_dir = args.replay_dir or default_replay_dir()
        ix = build_index(roots, args.out or args.index, replay_dir)
        print("%d replays, %d functions, smoke set: %s -> %s" % (len(ix["replays"]), len(ix["functions"]),
                                                               ", ".join(ix["smoke"][:6]), args.out or args.index))
        return

    p = plan_from_args(args)
    if args.json:
        json.dump({"title": p["title"], "changed": list(p["ch"].direct), "dependents": list(p["deps"]),
                   "picked": [{"name": n, "covers": c, "why": w} for n, c, w in p["picked"]],
                   "unreached": p["unc_direct"], "wide": p["wide"]}, sys.stdout, indent=1)
        print()
    else:
        print_plan(p, args)
    if args.cmd == "plan":
        return
    names = [x[0] for x in p["picked"]]
    if not names:
        print("nothing to run")
        return
    print("\nrunning %d replay(s), -j %d, %s build:" % (len(names), args.jobs, "evidence" if args.evidence else "plain"))
    rows, secs, out = run_picked(args, names, p["ix"], p["replay_dir"], list(p["ch"].direct), p["scale"])
    ok = [r for r in rows if r[1] in ("OK", "ok")]
    skipped = [r for r in rows if r[1] == "SKIPPED"]
    bad = [r for r in rows if r not in ok and r not in skipped]
    print("\n%d replay(s) in %s: %d passed, %d skipped, %d failed%s (logs: %s)" % (
        len(rows), fmt_secs(int(secs)), len(ok), len(skipped), len(bad), (": " + ", ".join("%s %s" % (r[0], r[1]) for r in bad)) if bad else "", out))
    if args.evidence:
        hit = {f for r in rows for f in r[4]}
        miss = [f for f in p["ch"].direct if f not in hit]
        print("changed functions hit: %d of %d%s" % (len(hit), len(p["ch"].direct), (" (not hit: %s)" % ", ".join(miss)) if miss else ""))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
