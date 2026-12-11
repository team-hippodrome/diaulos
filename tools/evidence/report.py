#!/usr/bin/env python3 -I
"""The coverage headline of a set of runs: how many of the game's functions the replays reach, with lines and branches,
a per-file table, the unreached functions and the runs that did not end cleanly.

Usage:
  tools/evidence/report.py <runs dir>... [--bin build-evidence/diaulos] [--callgraph callgraph.json]
                           [--out evidence] [--files REGEX] [--verified verify.json]... [--include-not-ok]
                           [--keep-profdata] [--unreachable unreachable.json]
Every run dir below the given directories (tools/evidence/run.py and run_all.py output: a directory holding
coverage.profdata, coverage.profraw or run_status.json) is merged with llvm-profdata and exported with llvm-cov against the instrumented
binary (default: the one the runs recorded in run_status.json, else build-evidence/diaulos).

Two headline rows:
  proven            the functions reached by runs that count as proven: run_status.json status "ok" (stop frame reached,
                    exit 0, no crash, freeze, timeout or "[timg] bad" / "[dma-bad]" line) AND, when --verified is given,
                    the normal-build check (tools/evidence/verify.py output: name -> "OK") says OK for that run.
                    --include-not-ok counts every run's status as acceptable (the verified check still applies).
  reached (all runs) the functions reached by any run, whatever its status.
Functions only reached by runs that did not end cleanly are listed separately (UNREACHED.md, coverage.json).

Second headline (--unreachable, the output of tools/evidence/reachability.py; default $EVID_UNREACHABLE or
scratch/replay-coverage/reachability/unreachable.json when it exists): the same counts as a share of reachable code,
"proven: functions X/Y (Z%) of reachable code", Y = the total minus the functions listed as unreachable. The first
headline is unchanged.

Functions: "reached" is a function with an llvm-cov execution count above 0 in the merged profile. The denominator is
the static call graph's functions (tools/evidence/callgraph.py output, --callgraph) when given: every function defined
in the game sources, whether or not the link kept it; without it, the functions in clang's coverage mapping. Lines and
branches are llvm-cov's, summed over the instrumented files matching --files (a regex on the path from game/ on;
default "^src/", the game code). Functions with the same name in several files count once, as in the call graph.

Output in --out (default evidence/):
  coverage.json   {"headline": {...}, "files": {...}, "runs": [...], "unreached": {file: [names]},
                   "reached_only_by_not_ok": [...], "builds": {...}}
  COVERAGE.md     the headline, the replays by build, the runs that did not end normally, the per-file table
  UNREACHED.md    the unreached functions per file (of the proven set), and the functions reached only by runs that
                  did not end cleanly
  merged.profdata the merged counters of all runs (--keep-profdata; compact_runs.py/frontier.py read them like a run dir)
"""
import collections, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from evcommon import DEFAULT_BIN, ROOT, llvm_tool, profile_inputs, rel_game

SIGNALS = {4: "SIGILL", 5: "SIGTRAP", 6: "SIGABRT", 7: "SIGBUS", 8: "SIGFPE", 10: "SIGBUS", 11: "SIGSEGV"}
VERIFY_FAILED = ("CRASH", "FREEZE", "BADADDR", "TIMEOUT", "EARLY_EXIT")


def find_runs(dirs):
    runs = []
    for d in dirs:
        for dirpath, dirnames, files in os.walk(d):
            if "run_status.json" in files or "coverage.profraw" in files or "coverage.profdata" in files:
                runs.append(dirpath)
                dirnames[:] = []  # (a run dir holds no runs)
    return sorted(set(os.path.abspath(r) for r in runs))


def empty_measure():
    return {"best": {}, "where": {}, "files": {}, "tot": {k: [0, 0] for k in ("lines", "branches", "regions", "functions")}}


def measure(runs, tag, out, binary, files_rx, keep_as=None):
    """the llvm-cov numbers of the merged counters of these runs: per function name the largest execution count
    (over the instrumented files), per file the llvm-cov summary, and the totals"""
    raws = profile_inputs(runs)
    if not raws:
        return empty_measure()
    prof = os.path.join(out, "_%s.profdata" % tag)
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
    best, where = {}, {}
    for f, d in per_file.items():
        for n, c in d.items():
            best[n] = max(best.get(n, 0), c)
            where.setdefault(n, f)
    files = {}
    tot = {k: [0, 0] for k in ("lines", "branches", "regions", "functions")}
    for f in summary["files"]:
        rel = rel_game(f["filename"])
        if not re.search(files_rx, rel):
            continue
        s = f["summary"]
        files[rel] = {k: [s[k]["covered"], s[k]["count"]] for k in ("functions", "lines", "branches", "regions")}
        for k in tot:
            tot[k][0] += s[k]["covered"]
            tot[k][1] += s[k]["count"]
    if keep_as:
        os.replace(prof, keep_as)
    else:
        os.remove(prof)
    return {"best": best, "where": where, "files": files, "tot": tot}


def crash_detail(text):
    """(signal name, game frame) of a "*** crash: signal N, fault address X, image slide Y, game frame F" line"""
    sig = re.search(r"signal (\d+)", text or "")
    frame = re.search(r"game frame (\d+)", text or "")
    name = SIGNALS.get(int(sig.group(1)), "signal " + sig.group(1)) if sig else "-"
    return name, (frame.group(1) if frame else "-")


def describe(status, sig, frame, extra):
    bits = [str(status)] + [b for b in (sig if sig != "-" else "", "frame %s" % frame if frame != "-" else "", extra) if b]
    return ", ".join(bits)


def cov_extra(s):
    if s.get("freeze"):
        return "the picture stopped changing (exit 3)"
    if s.get("timeout"):
        return "no end after %s s" % s.get("seconds")
    if s.get("bad_lines"):
        return "%d bad-address lines, first: %s" % (s["bad_lines"], s.get("bad_first"))
    if s.get("status") == "early_exit":
        return "exit 0 before the stop frame"
    return "" if s.get("crash") else ("exit %s" % s.get("exit_code") if s.get("exit_code") is not None else "")


def describe_cov(s):
    sig, frame = crash_detail(s.get("crash"))
    return describe(s.get("status"), sig, frame, cov_extra(s))


def describe_norm(s):
    d = s["verify_detail"]
    return describe(s["verified"], d.get("signal", "-"), d.get("frame", "-"), d.get("detail", ""))


def main():
    args = sys.argv[1:]
    if not args or args[0] in ("-h", "--help"):
        print(__doc__)
        sys.exit(1)
    opt = {"--bin": None, "--callgraph": None, "--out": os.path.join(ROOT, "evidence"), "--files": "^src/",
           "--unreachable": os.environ.get("EVID_UNREACHABLE", os.path.join(os.environ.get("EVID_SCRATCH", os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "scratch", "replay-coverage"))), "reachability", "unreachable.json"))}
    verified_paths = []
    dirs, keep, include_not_ok = [], False, False
    i = 0
    while i < len(args):
        if args[i] == "--keep-profdata":
            keep = True
        elif args[i] == "--include-not-ok":
            include_not_ok = True
        elif args[i] == "--verified":
            verified_paths.append(args[i + 1])
            i += 1
        elif args[i] in opt:
            opt[args[i]] = args[i + 1]
            i += 1
        else:
            dirs.append(args[i])
        i += 1
    runs = find_runs(dirs)
    if not runs:
        sys.exit("no run dirs (coverage.profdata / coverage.profraw / run_status.json) under %s" % ", ".join(dirs))
    verified, details = None, {}
    if verified_paths:
        verified = {}
        for p in verified_paths:  # (one file per pass: verify.py writes verify.json and verify_details.json beside it)
            verified.update(json.load(open(p)))
            side = os.path.join(os.path.dirname(os.path.abspath(p)), "verify_details.json")
            if os.path.exists(side):
                details.update(json.load(open(side)))
    status = []
    for r in runs:
        p = os.path.join(r, "run_status.json")
        st = json.load(open(p)) if os.path.exists(p) else {"status": "unknown"}
        st["run"] = r
        st["name"] = os.path.basename(r)
        st["verified"] = verified.get(st["name"], "NOT RUN") if verified is not None else None
        st["verify_detail"] = details.get(st["name"], {})
        status.append(st)
    binary = opt["--bin"] or next((s["bin"] for s in status if s.get("bin") and os.path.exists(s["bin"])), DEFAULT_BIN)
    if not os.path.exists(binary):
        sys.exit("binary not found: %s (--bin)" % binary)
    out = os.path.abspath(opt["--out"])
    os.makedirs(out, exist_ok=True)
    files_rx = opt["--files"]

    # the proven set (the headline) and the status sets; a set measured once is reused
    def ok_run(s):
        return s.get("status") == "ok"

    def normal_ok(s):
        return verified is None or s["verified"] == "OK"

    proven = [s for s in status if (ok_run(s) or include_not_ok) and normal_ok(s)]
    ok_set = [s for s in status if ok_run(s)]
    nonok_set = [s for s in status if not ok_run(s)]
    cache = {}

    def measured(tag, subset):
        key = tuple(sorted(s["run"] for s in subset))
        if key not in cache:
            cache[key] = measure([s["run"] for s in subset], tag, out, binary, files_rx,
                                 keep_as=os.path.join(out, "merged.profdata") if keep and tag == "all" else None)
        return cache[key]

    everything = measured("all", status)
    prov = measured("proven", proven) if proven else empty_measure()
    universe_names = set(everything["best"])
    if opt["--callgraph"]:
        cg = json.load(open(opt["--callgraph"]))["functions"]
        universe = {n for n, v in cg.items() if not v["external"] and re.search(files_rx, v["file"])}
        basis = "static call graph (%s)" % os.path.basename(opt["--callgraph"])
    else:
        cg = None
        universe = universe_names
        basis = "clang's coverage mapping (pass --callgraph for the static call graph)"

    def reached(m):
        return {n for n in universe if m["best"].get(n, 0) > 0}

    reached_prov = reached(prov)
    reached_all = reached(everything)
    # reached only by runs that did not end cleanly: reached by a non-ok run, by no ok run
    reached_nonok_only = set()
    if nonok_set:
        reached_nonok_only = (reached(measured("notok", nonok_set)) - reached(measured("ok", ok_set))
                              if ok_set else reached(measured("notok", nonok_set)))
    reached_nonok_only = sorted(reached_nonok_only)

    unreached = sorted(universe - reached_prov)
    # the second headline: the share of reachable code (the functions reachability.py proved the port can never run
    # are left out of the total)
    unreachable = {}
    if opt["--unreachable"] and os.path.exists(opt["--unreachable"]):
        unreachable = {n: v for n, v in json.load(open(opt["--unreachable"]))["functions"].items() if n in universe}
    reachable_total = len(universe) - len(unreachable)
    reached_unreachable = sorted(n for n in unreachable if n in reached_all)  # a proof that a run contradicts
    unreached_by_file = collections.defaultdict(list)
    for n in unreached:
        unreached_by_file[(cg[n]["file"] or everything["where"].get(n, "?")) if cg else
                          everything["where"].get(n, "?")].append(n)

    problems = [s for s in status if not ok_run(s)]
    pct = lambda a, b: "%.1f%%" % (100.0 * a / b) if b else "-"
    head = {
        "proven": {"functions": [len(reached_prov), len(universe)], "lines": prov["tot"]["lines"],
                   "branches": prov["tot"]["branches"], "regions": prov["tot"]["regions"], "runs": len(proven),
                   "rule": ("status ok" if not include_not_ok else "any status") +
                           (" and normal-build OK (--verified)" if verified is not None else
                            " (no --verified: the normal-build check was not given)")},
        "reached_all_runs": {"functions": [len(reached_all), len(universe)], "lines": everything["tot"]["lines"],
                             "branches": everything["tot"]["branches"], "regions": everything["tot"]["regions"],
                             "runs": len(status)},
        "reachable_code": ({"proven": [len(reached_prov), reachable_total], "reached_all_runs": [len(reached_all), reachable_total],
                            "unreachable": len(unreachable), "contradicted_by_runs": reached_unreachable,
                            "source": opt["--unreachable"]} if unreachable else None),
        "basis": basis, "files_filter": files_rx, "runs": len(status),
        "runs_ok": len(ok_set), "runs_not_ok": len(problems), "reached_only_by_not_ok": len(reached_nonok_only),
        "binary": binary,
    }

    # replays by build: coverage build (run status) and normal build (verify.json)
    builds = collections.Counter()
    buckets = collections.defaultdict(list)
    for s in status:
        cov_ok = ok_run(s)
        if verified is None:
            key = "coverage build " + ("ok" if cov_ok else "not ok")
        elif s["verified"] == "NOT RUN":
            key = "normal build not run"
        else:
            norm = s["verified"] == "OK"
            key = ("ok in both" if cov_ok and norm else
                   "failing only in the coverage build" if not cov_ok and norm else
                   "failing only in the normal build" if cov_ok and not norm and s["verified"] in VERIFY_FAILED else
                   "failing in both" if not cov_ok and s["verified"] in VERIFY_FAILED else
                   "normal build " + str(s["verified"]).lower())
        builds[key] += 1
        buckets[key].append(s)
    builds_out = {k: [s["name"] for s in v] for k, v in buckets.items()}

    files = prov["files"]
    json.dump({"headline": head, "files": files, "files_all_runs": everything["files"],
               "runs": [{k: s.get(k) for k in ("name", "run", "rec", "status", "verified", "exit_code", "crash", "freeze",
                                               "timeout", "bad_lines", "frames", "seconds", "functions_seen")}
                        for s in status],
               "unreached": dict(sorted(unreached_by_file.items())),
               "reached_only_by_not_ok": reached_nonok_only, "builds": builds_out},
              open(os.path.join(out, "coverage.json"), "w"), indent=1)

    md = ["# Replay coverage", "",
          "%d runs (%d ok, %d not ok), binary `%s`. Normal-build check: %s." % (
              len(status), len(ok_set), len(problems), os.path.relpath(binary, ROOT) if binary.startswith(ROOT) else binary,
              "--verified " + ", ".join(os.path.basename(p) for p in verified_paths) if verified is not None else "not given"),
          "", "| | proven | reached (all runs) |", "|---|---|---|",
          "| runs counted | %d | %d |" % (len(proven), len(status)),
          "| **functions** | **%d / %d (%s)** | **%d / %d (%s)** |" % (
              len(reached_prov), len(universe), pct(len(reached_prov), len(universe)),
              len(reached_all), len(universe), pct(len(reached_all), len(universe)))]
    for k in ("lines", "branches", "regions"):
        md.append("| %s | %d / %d (%s) | %d / %d (%s) |" % (
            k, prov["tot"][k][0], prov["tot"][k][1], pct(*prov["tot"][k]),
            everything["tot"][k][0], everything["tot"][k][1], pct(*everything["tot"][k])))
    if unreachable:
        md += ["", "**proven: functions %d/%d (%s) of reachable code**; reached (all runs): %d/%d (%s). Reachable code = the %d "
               "functions minus the %d proven unreachable (%s; tools/evidence/reachability.py)." % (
                   len(reached_prov), reachable_total, pct(len(reached_prov), reachable_total),
                   len(reached_all), reachable_total, pct(len(reached_all), reachable_total), len(universe),
                   len(unreachable), opt["--unreachable"])]
        if reached_unreachable:
            md.append("WARNING: %d functions listed unreachable were reached by a run: %s" % (
                len(reached_unreachable), ", ".join(reached_unreachable)))
    md += ["", "Proven: %s. Functions: reached = execution count above 0 in the merged llvm-cov profile; total = %s. "
           "Lines, branches, regions: llvm-cov over the %d instrumented files matching `%s`." % (
               head["proven"]["rule"], basis, len(files), files_rx), "",
           "Functions reached only by runs that did not end cleanly (not in the proven set): %d (UNREACHED.md)." % (
               len(reached_nonok_only)), ""]
    md += ["## Replays by build", "", "| result | count | replays |", "|---|---|---|"]
    for k in sorted(builds):
        names = ", ".join(builds_out[k]) if k != "ok in both" else "%d (see coverage.json `builds`)" % builds[k]
        md.append("| %s | %d | %s |" % (k, builds[k], names[:600] + ("..." if len(names) > 600 else "")))
    md += ["", "## Runs that failed in either build", ""]
    failing = [s for s in status if not ok_run(s) or (verified is not None and s["verified"] in VERIFY_FAILED)]
    if failing:
        md += ["| run | coverage build | normal build |", "|---|---|---|"]
        for s in failing:
            cov = "ok" if ok_run(s) else describe_cov(s)
            norm = "-" if verified is None else (
                "OK" if s["verified"] == "OK" else
                describe_norm(s) if s["verified"] in VERIFY_FAILED else s["verified"].lower())
            md.append("| %s | %s | %s |" % (s["name"], cov.replace("|", "/"), norm.replace("|", "/")))
    else:
        md.append("none: every run ended cleanly in the coverage build%s." % (
            " and in the normal build" if verified is not None else ""))
    md += ["", "## Per file (proven set)", "",
           "| file | functions | % | functions (all runs) | lines | % | branches | % |", "|---|---|---|---|---|---|---|---|"]
    for f, v in sorted(files.items(), key=lambda kv: (kv[1]["functions"][0] / max(1, kv[1]["functions"][1]), kv[0])):
        fa = everything["files"].get(f, {}).get("functions", [0, 0])
        md.append("| %s | %d/%d | %s | %d/%d | %d/%d | %s | %d/%d | %s |" % (
            f, *v["functions"], pct(*v["functions"]), fa[0], fa[1], *v["lines"], pct(*v["lines"]),
            *v["branches"], pct(*v["branches"])))
    md += ["", "Unreached functions (of the proven set): UNREACHED.md (per file), coverage.json (`unreached`)."]
    open(os.path.join(out, "COVERAGE.md"), "w").write("\n".join(md) + "\n")

    um = ["# Unreached functions", "",
          "%d of %d functions are not in the proven set (%s)." % (len(unreached), len(universe), basis), ""]
    for f, ns in sorted(unreached_by_file.items()):
        um += ["## %s (%d)" % (f, len(ns)), "", ", ".join(ns), ""]
    um += ["## Reached only by runs that did not end cleanly (%d)" % len(reached_nonok_only), "",
           ", ".join(reached_nonok_only) or "none", ""]
    open(os.path.join(out, "UNREACHED.md"), "w").write("\n".join(um))
    print("proven: functions %d/%d (%s); lines %d/%d (%s); branches %d/%d (%s) from %d runs" % (
        len(reached_prov), len(universe), pct(len(reached_prov), len(universe)), prov["tot"]["lines"][0],
        prov["tot"]["lines"][1], pct(*prov["tot"]["lines"]), prov["tot"]["branches"][0], prov["tot"]["branches"][1],
        pct(*prov["tot"]["branches"]), len(proven)))
    if unreachable:
        print("proven: functions %d/%d (%s) of reachable code (%d of %d proven unreachable); reached (all runs) %d/%d (%s)%s" % (
            len(reached_prov), reachable_total, pct(len(reached_prov), reachable_total), len(unreachable), len(universe),
            len(reached_all), reachable_total, pct(len(reached_all), reachable_total),
            "; WARNING %d unreachable functions were reached" % len(reached_unreachable) if reached_unreachable else ""))
    print("reached (all runs): functions %d/%d (%s) from %d runs; %d runs not ok -> %s" % (
        len(reached_all), len(universe), pct(len(reached_all), len(universe)), len(status), len(problems), out))


if __name__ == "__main__":
    main()
