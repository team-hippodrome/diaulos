#!/usr/bin/env python3 -I
"""The quick coverage set: the fewest replay-seconds that still reach every function the last full pipeline reached.

  tools/quick_set.py [--index index.json] [--names]

Greedy weighted set cover over the selection index (tools/select_replays.py index: each replay's reached functions and
its pipeline seconds): repeatedly takes the replay with the most not-yet-covered functions per second, then drops any
pick that the others cover anyway. Only runs that ended ok count. Replays in UNSTEADY reach different functions from run
to run: the cover never relies on them for a function another replay reaches, and they always run (as in the full
run), for what only they reach. A replay the index does not know (new since the last
full pipeline) is always added by the callers, since its functions are unknown.

A quick run proves the same function set as the full run as long as the code has not moved on much; lines and branches
are a little lower (the dropped replays reach no new function, but some reach other lines of functions already
reached), so the full list stays the occasional reference run. tools/evidence/run_all.py --quick uses this set.
Without --names, prints the set's size, seconds and frames against the full list.
"""
import collections, json, os, sys

# replays that reach different functions from run to run: always run, never relied on for what a steadier one reaches
UNSTEADY = {
    "demo_attract_idle",  # the title's attract loop picks its demo battles itself: 2096, 2023, 2014 functions in 3 runs
}

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from replay_timeouts import default_index


def quick_set(index_path=None):
    """(names, index replays) or (None, None) without an index"""
    path = index_path or default_index()
    if not path or not os.path.exists(path):
        return None, None
    reps = {n: r for n, r in json.load(open(path))["replays"].items() if r.get("status") == "ok"}
    fn = {n: set(r["fn"]) for n, r in reps.items() if n not in UNSTEADY}
    cost = {n: max(1.0, float(r.get("seconds") or 0)) for n, r in reps.items() if n in fn}
    left = set().union(*fn.values()) if fn else set()
    picked = []
    while left:
        best = max((len(fn[n] & left) / cost[n], n) for n in fn if n not in picked)
        if best[0] <= 0:
            break
        picked.append(best[1])
        left -= fn[best[1]]
    count = collections.Counter(i for n in picked for i in fn[n])
    for n in sorted(picked, key=lambda n: -cost[n]):  # (the dearest first: drop it if the rest cover each function)
        if all(count[i] > 1 for i in fn[n]):
            picked.remove(n)
            count.subtract(fn[n])
    return picked + sorted(n for n in UNSTEADY if n in reps), reps


def main():
    args = sys.argv[1:]
    path = args[args.index("--index") + 1] if "--index" in args else None
    names, reps = quick_set(path)
    if names is None:
        sys.exit("no selection index: run  tools/select_replays.py index --pipeline <dir>  after a full pipeline")
    if "--names" in args:
        print("\n".join(sorted(names)))
        return
    s = lambda ns, k: sum(float(reps[n].get(k) or 0) for n in ns)
    print("%d of %d replays (%d debug-ROM), %.0f%% of the seconds and %.0f%% of the frames; longest %s (%.0f s)" % (
        len(names), len(reps), sum(reps[n].get("debug_rom", False) for n in names),
        100 * s(names, "seconds") / s(reps, "seconds"), 100 * s(names, "frames") / s(reps, "frames"),
        max(names, key=lambda n: reps[n]["seconds"]), max(reps[n]["seconds"] for n in names)))


if __name__ == "__main__":
    main()
