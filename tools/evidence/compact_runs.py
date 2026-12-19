#!/usr/bin/env python3 -I
"""Compacts a batch of runs for later unions: merges every run's coverage.profraw(.k*) into <out dir>/merged.profdata
and keeps each run's coverage.json (the function data), dropping the large raw counter files.

Usage: tools/evidence/compact_runs.py <out dir> <run dir>...
frontier.py, covdiff.py and variant_matrix.py accept the out dir like a run dir (they read *.profdata there).
"""
import json, os, shutil, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from evcommon import llvm_tool
import zfile


def main():
    out, runs = sys.argv[1], list(dict.fromkeys(os.path.normpath(r) for r in sys.argv[2:]))  # (each run once)
    os.makedirs(out, exist_ok=True)
    raws = [os.path.join(r, f) for r in runs for f in sorted(os.listdir(r))
            if f == "coverage.profraw" or f.startswith("coverage.profraw.k") or f.endswith(".profdata")]
    tool = llvm_tool("llvm-profdata")
    prev = os.path.join(out, "merged.profdata")
    inputs = raws + ([prev] if os.path.exists(prev) else [])
    subprocess.run([tool, "merge", "-sparse", "-o", prev + ".new"] + inputs, check=True)
    os.replace(prev + ".new", prev)
    fns = {}
    for r in runs:
        p = os.path.join(r, "coverage.json")
        if zfile.exists(p):
            for name, f in zfile.load_json(p)["functions"].items():
                fns.setdefault(name, 0)
                fns[name] += f["count"]
    p = os.path.join(out, "coverage.json")
    if zfile.exists(p):
        for name, f in zfile.load_json(p)["functions"].items():
            fns[name] = fns.get(name, 0) + f["count"]
    zfile.dump_json({"functions": {n: {"count": c, "first_frame": 0, "sites": []} for n, c in fns.items()}, "paths": [],
                     "seq": [], "watch": []}, p)
    for r in raws:
        if not r.endswith(".profdata") and os.path.exists(r):
            os.remove(r)
    print("%s: %d raw files merged, %d functions" % (out, len(raws), len(fns)))


if __name__ == "__main__":
    main()
