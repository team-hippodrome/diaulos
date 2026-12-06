#!/usr/bin/env python3 -I
"""The coverage headline of a set of runs: how many of the game's functions the replays reach, with lines and branches,
a per-file table, the unreached functions and the runs that crashed, froze or timed out.

Usage:
  tools/evidence/report.py <runs dir>... [--bin build-evidence/diaulos] [--callgraph callgraph.json]
                           [--out evidence] [--files REGEX] [--keep-profdata]
Every run dir below the given directories (tools/evidence/run.py and run_all.py output: a directory holding
coverage.profraw or run_status.json) is merged with llvm-profdata and exported with llvm-cov against the instrumented
binary (default: the one the runs recorded in run_status.json, else build-evidence/diaulos).

Functions: "reached" is a function with an llvm-cov execution count above 0 in the merged profile. The denominator is
the static call graph's functions (tools/evidence/callgraph.py output, --callgraph) when given: every function defined
in the game sources, whether or not the link kept it; without it, the functions in clang's coverage mapping. Lines and
branches are llvm-cov's, summed over the instrumented files matching --files (a regex on the path from game/ on;
default "^src/", the game code). Functions with the same name in several files count once, as in the call graph.

Output in --out (default evidence/):
  coverage.json   {"headline": {...}, "files": {...}, "runs": [...], "unreached": {file: [names]}}
  COVERAGE.md     the headline, the runs that did not end normally, the per-file table
  UNREACHED.md    the unreached functions per file
  merged.profdata the merged counters (--keep-profdata; compact_runs.py/frontier.py read them like a run dir)
"""
import collections, json, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from evcommon import DEFAULT_BIN, ROOT, llvm_tool, profile_inputs, rel_game


def find_runs(dirs):
    runs = []
    for d in dirs:
        for dirpath, dirnames, files in os.walk(d):
            if "run_status.json" in files or "coverage.profraw" in files:
                runs.append(dirpath)
                dirnames[:] = []  # (a run dir holds no runs)
    return sorted(set(os.path.abspath(r) for r in runs))


def main():
    args = sys.argv[1:]
    if not args or args[0] in ("-h", "--help"):
        print(__doc__)
        sys.exit(1)
    opt = {"--bin": None, "--callgraph": None, "--out": os.path.join(ROOT, "evidence"), "--files": "^src/"}
    dirs, keep = [], False
    i = 0
    while i < len(args):
        if args[i] == "--keep-profdata":
            keep = True
        elif args[i] in opt:
            opt[args[i]] = args[i + 1]
            i += 1
        else:
            dirs.append(args[i])
        i += 1
    runs = find_runs(dirs)
    if not runs:
        sys.exit("no run dirs (coverage.profraw / run_status.json) under %s" % ", ".join(dirs))
    status = []
    for r in runs:
        p = os.path.join(r, "run_status.json")
        st = json.load(open(p)) if os.path.exists(p) else {"status": "unknown"}
        st["run"] = r
        status.append(st)
    binary = opt["--bin"] or next((s["bin"] for s in status if s.get("bin") and os.path.exists(s["bin"])), DEFAULT_BIN)
    if not os.path.exists(binary):
        sys.exit("binary not found: %s (--bin)" % binary)
    out = os.path.abspath(opt["--out"])
    os.makedirs(out, exist_ok=True)
    files_rx = opt["--files"]

    raws = profile_inputs(runs)
    if not raws:
        sys.exit("no coverage.profraw in the runs (was the binary built with cmake/evidence.cmake and PORT_EVID_COVERAGE?)")
    prof = os.path.join(out, "merged.profdata")
    subprocess.run([llvm_tool("llvm-profdata"), "merge", "-sparse", "-o", prof] + raws, check=True,
                   stderr=subprocess.PIPE)
    cov = llvm_tool("llvm-cov")
    summary = json.loads(subprocess.run([cov, "export", "-format=text", "-summary-only", "-instr-profile", prof, binary],
                                        capture_output=True, text=True, check=True).stdout)["data"][0]
    lcov = subprocess.run([cov, "export", "-format=lcov", "-instr-profile", prof, binary], capture_output=True,
                          text=True, check=True).stdout

    # the functions of the instrumented files: per (file, name) the largest count (the lcov function records)
    per_file = collections.defaultdict(dict)
    cur = None
    for line in lcov.splitlines():
        if line.startswith("SF:"):
            f = rel_game(line[3:])
            cur = f if re.search(files_rx, f) else None
        elif cur and line.startswith("FNDA:"):
            count, name = line[5:].split(",", 1)
            name = name.split(":")[-1]  # (llvm-cov names a static function "file:name")
            d = per_file[cur]
            d[name] = max(d.get(name, 0), int(count))

    files = {}
    tot = {"lines": [0, 0], "branches": [0, 0], "regions": [0, 0], "functions": [0, 0]}
    for f in summary["files"]:
        rel = rel_game(f["filename"])
        if not re.search(files_rx, rel):
            continue
        s = f["summary"]
        files[rel] = {k: [s[k]["covered"], s[k]["count"]] for k in ("functions", "lines", "branches", "regions")}
        for k in tot:
            tot[k][0] += s[k]["covered"]
            tot[k][1] += s[k]["count"]

    # headline functions: by name, over the instrumented files (or the call graph's set)
    best = {}
    for f, d in per_file.items():
        for n, c in d.items():
            best[n] = max(best.get(n, 0), c)
    if opt["--callgraph"]:
        cg = json.load(open(opt["--callgraph"]))["functions"]
        universe = {n for n, v in cg.items() if not v["external"] and re.search(files_rx, v["file"])}
        basis = "static call graph (%s)" % os.path.basename(opt["--callgraph"])
    else:
        universe = set(best)
        basis = "clang's coverage mapping (pass --callgraph for the static call graph)"
    reached = {n for n in universe if best.get(n, 0) > 0}
    unreached = sorted(universe - reached)
    unreached_by_file = collections.defaultdict(list)
    where = {}
    for f, d in per_file.items():
        for n in d:
            where.setdefault(n, f)
    if opt["--callgraph"]:
        for n in unreached:
            unreached_by_file[cg[n]["file"] or where.get(n, "?")].append(n)
    else:
        for n in unreached:
            unreached_by_file[where.get(n, "?")].append(n)

    problems = [s for s in status if s.get("status") not in ("ok",)]
    head = {"functions": [len(reached), len(universe)], "lines": tot["lines"], "branches": tot["branches"],
            "regions": tot["regions"], "functions_mapped": [sum(1 for n in best if best[n] > 0), len(best)],
            "basis": basis, "files_filter": files_rx, "runs": len(runs),
            "runs_not_ok": len(problems), "binary": binary}
    pct = lambda a, b: "%.1f%%" % (100.0 * a / b) if b else "-"
    json.dump({"headline": head, "files": files,
               "runs": [{k: s.get(k) for k in ("run", "rec", "status", "exit_code", "crash", "freeze", "timeout", "frames",
                                               "seconds", "functions_seen")} for s in status],
               "unreached": dict(sorted(unreached_by_file.items()))}, open(os.path.join(out, "coverage.json"), "w"),
              indent=1)

    md = ["# Replay coverage", "",
          "%d runs merged, binary `%s`." % (len(runs), os.path.relpath(binary, ROOT) if binary.startswith(ROOT) else binary), "",
          "| | reached | total | % |", "|---|---|---|---|",
          "| **functions** | **%d** | **%d** | **%s** |" % (len(reached), len(universe), pct(len(reached), len(universe)))]
    for k in ("lines", "branches", "regions"):
        md.append("| %s | %d | %d | %s |" % (k, tot[k][0], tot[k][1], pct(*tot[k])))
    md += ["", "Functions: reached = execution count above 0 in the merged llvm-cov profile; total = %s. "
           "Lines, branches, regions: llvm-cov over the %d instrumented files matching `%s`." % (basis, len(files), files_rx), ""]
    md += ["## Runs that did not end normally", ""]
    if problems:
        md += ["| run | status | detail |", "|---|---|---|"]
        for s in problems:
            detail = s.get("crash") or ("exit %s" % s.get("exit_code") if s.get("exit_code") is not None else "")
            if s.get("freeze"):
                detail = "the picture stopped changing (exit 3); " + detail
            if s.get("timeout"):
                detail = "no end after %s s; " % s.get("seconds") + detail
            md.append("| %s | %s | %s |" % (os.path.relpath(s["run"], out) if s["run"].startswith(ROOT) else s["run"],
                                              s.get("status"), detail.replace("|", "\\|")[:160]))
    else:
        md.append("none: all %d runs reached their stop frame." % len(runs))
    md += ["", "## Per file", "", "| file | functions | % | lines | % | branches | % |", "|---|---|---|---|---|---|---|"]
    for f, v in sorted(files.items(), key=lambda kv: (kv[1]["functions"][0] / max(1, kv[1]["functions"][1]), kv[0])):
        md.append("| %s | %d/%d | %s | %d/%d | %s | %d/%d | %s |" % (
            f, *v["functions"], pct(*v["functions"]), *v["lines"], pct(*v["lines"]), *v["branches"], pct(*v["branches"])))
    md += ["", "Unreached functions: UNREACHED.md (per file), coverage.json (`unreached`)."]
    open(os.path.join(out, "COVERAGE.md"), "w").write("\n".join(md) + "\n")

    um = ["# Unreached functions", "", "%d of %d functions (%s)." % (len(unreached), len(universe), basis), ""]
    for f, ns in sorted(unreached_by_file.items()):
        um += ["## %s (%d)" % (f, len(ns)), "", ", ".join(ns), ""]
    open(os.path.join(out, "UNREACHED.md"), "w").write("\n".join(um))
    if not keep:
        os.remove(prof)
    print("functions %d/%d (%s); lines %d/%d (%s); branches %d/%d (%s); %d runs, %d not ok -> %s" % (
        len(reached), len(universe), pct(len(reached), len(universe)), tot["lines"][0], tot["lines"][1],
        pct(*tot["lines"]), tot["branches"][0], tot["branches"][1], pct(*tot["branches"]), len(runs), len(problems), out))


if __name__ == "__main__":
    main()
