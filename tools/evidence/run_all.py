#!/usr/bin/env python3 -I
"""Runs every recording listed in replays/replays.txt in the instrumented port, several at a time, then reports the
merged coverage (tools/evidence/report.py).

Usage:
  tools/evidence/run_all.py <out dir> [--bin build-evidence/diaulos] [--rom ROM] [--jobs N] [--all] [--timeout SECONDS]
                            [--render] [--render-every N] [--replays DIR] [--callgraph callgraph.json] [--no-report]
                            [--quick] [name ...]
Each entry of replays/replays.txt ("name [stopframe] [long] [KEY=value ...]  # comment") runs replays/<name>.rec from a
fresh copy of replays/<name>.flash (else replays/default.flash, else a blank save) up to its stop frame (default the
recording's "# end"), with its KEY=value settings in the environment. "long" entries run only with --all or when named
(names select entries). An entry whose cartridge file (gb/..., not in the repository) is missing is skipped, and so is
one without a recording.
Pictures are not drawn (PORT_NO_RENDER=1): the game still builds and walks every frame, so frames and coverage are the
same, for about half the CPU, and --jobs defaults to the number of CPU cores. Without pictures there is no freeze
check: a hang ends at its time limit, --timeout or else 3x the replay's last pipeline time (tools/replay_timeouts.py).
--render draws them (the port's default: every tenth frame at max speed; --jobs then defaults to half the cores), and
--render-every N (implies --render) draws every Nth: --render-every 1 is the milestone check (README, "Milestone check:
proven coverage"). The entry's own KEY=value settings win. Debug-flag ROM
entries (debug_*) need their own ROM: run them on a separate pass with --rom.
Replays start longest first (their last pipeline time, tools/select_replays.py index; one the index does not know
first of all), so a long one does not start last and hold up the end.
--quick runs only the quick set (tools/quick_set.py: the fewest replay-seconds that reach every function the last full
pipeline reached, about half the time), plus any replay the index does not know or that did not end ok last time.
Output: <out dir>/runs/<name>/ (tools/evidence/run.py output), <out dir>/summary.json, and the report in <out dir>
(COVERAGE.md, coverage.json, UNREACHED.md). A run that crashes, freezes or times out is listed in the report; the exit
status is 1 then. When <out dir> is under scratch/replay-coverage, tools/scratch_cleanup.py --apply runs at the end
(the newest two pipelines stay whole; older ones' runs and stale run output go); EVID_NO_CLEANUP=1 skips it.
"""
import json, os, shutil, sys, time
from concurrent.futures import ThreadPoolExecutor, as_completed

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
from evcommon import DEFAULT_BIN, REPLAYS, ROOT, default_rom, end_frame, manifest
import run as evrun
from quick_set import quick_set
from replay_timeouts import known_seconds


def fixture(value, replays):
    """a value naming a file of the repository (gb/..., replays/...) becomes its absolute path; None when missing"""
    for base in (replays, os.path.dirname(replays), ROOT):
        p = os.path.join(base, value)
        if os.path.isfile(p):
            return p
    return None


def prepare_env(env_extra, replays):
    """(env, missing): the manifest settings with repository file names resolved"""
    env, missing = {}, []
    for k, v in env_extra.items():
        if v.startswith(("gb/", "replays/")) or k in ("PORT_GB_ROM", "PORT_GB_ROM2", "PORT_GB_SAVE", "PORT_GB_SAVE2",
                                                      "PORT_GB_ROM3", "PORT_GB_ROM4", "PORT_GB_SAVE3", "PORT_GB_SAVE4"):
            p = fixture(v, replays)
            if p is None:
                missing.append(v)
                continue
            env[k] = p
        else:
            env[k] = v
    return env, missing


def one(name, stop, env_extra, args):
    rec = os.path.join(args["replays"], name + ".rec")
    out = os.path.join(args["out"], "runs", name)
    if not os.path.exists(rec):
        return name, "SKIPPED", "no recording %s" % rec
    env, missing = prepare_env(env_extra, args["replays"])
    if missing:
        return name, "SKIPPED", "missing %s (not in the repository: your own cartridge dump)" % ", ".join(missing)
    if args["render_every"]:  # (opt-in: unset, the port's default rendering applies)
        env = dict({"PORT_RENDER_EVERY": str(args["render_every"])}, **env)
    flash = next((p for p in (os.path.join(args["replays"], name + ".flash"),
                              os.path.join(args["replays"], "default.flash")) if os.path.exists(p)), None)
    st = evrun.run_replay(out, rec, args["bin"], args["rom"], stop or end_frame(rec), flash, env, args["timeout"],
                          render=args["render"], name=name)
    note = st.get("crash") or ("bad address lines, first: %s" % st["bad_first"] if st.get("bad_lines") else None)
    return name, st["status"], note or "%d functions seen, %s s" % (st["functions_seen"], st["seconds"])


def main():
    argv = sys.argv[1:]
    if not argv or argv[0].startswith("-"):
        print(__doc__)
        sys.exit(1)
    out = os.path.abspath(argv.pop(0))
    args = {"out": out, "bin": DEFAULT_BIN, "rom": default_rom(), "timeout": None, "replays": REPLAYS,
            "render_every": None, "render": False}
    jobs, run_all, report, callgraph, names, quick = None, False, True, None, [], False
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == "--all":
            run_all = True
        elif a == "--render":
            args["render"] = True
        elif a == "--no-report":
            report = False
        elif a == "--quick":
            quick = True
        elif a in ("--bin", "--rom", "--timeout", "--replays", "--jobs", "--callgraph", "--render-every"):
            v = argv[i + 1]
            i += 1
            if a == "--jobs":
                jobs = int(v)
            elif a == "--render-every":
                args["render_every"] = max(1, int(v))
                args["render"] = True
            elif a == "--callgraph":
                callgraph = os.path.abspath(v)
            else:
                args[a[2:]] = os.path.abspath(v) if a in ("--bin", "--rom", "--replays") else v
        else:
            names.append(os.path.basename(a)[:-4] if a.endswith(".rec") else a)
        i += 1
    if jobs is None:  # (drawn pictures contend for the GPU and the window thread: half the cores then)
        jobs = max(1, (os.cpu_count() or 4) // (2 if args["render"] else 1))
    if not args["rom"] or not os.path.exists(args["rom"]):
        sys.exit("ROM not found: %s (--rom, or the environment variable ROM)" % args["rom"])
    listed = manifest(os.path.join(args["replays"], "replays.txt"))
    todo = [(n, s, e) for n, (s, e, long_run) in listed.items()
            if (not names or n in names) and (not long_run or run_all or names)]
    unknown = [n for n in names if n not in listed]
    if unknown:
        sys.exit("not in replays.txt: %s" % ", ".join(unknown))
    if quick:
        qs, known = quick_set()
        if qs is None:
            sys.exit("--quick needs the selection index: tools/select_replays.py index --pipeline <full pipeline dir>")
        qs = set(qs)
        todo = [t for t in todo if t[0] in qs or t[0] not in known]
    if not todo:
        sys.exit("no matching replays")
    secs = known_seconds()
    todo.sort(key=lambda t: -secs.get(t[0], float("inf")))  # (longest first; ThreadPoolExecutor starts them in order)
    os.makedirs(out, exist_ok=True)
    start = time.time()
    rows = []
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        futures = {pool.submit(one, *t, args): t[0] for t in todo}
        for fut in as_completed(futures):
            try:
                row = fut.result()
            except BaseException as error:  # (run.py exits with a message when the binary or ROM is missing)
                row = (futures[fut], "ERROR", "%s: %s" % (type(error).__name__, error))
            rows.append(row)
            print("%s: %s %s" % row, flush=True)
    rows.sort()
    json.dump({"bin": args["bin"], "seconds": round(time.time() - start), "runs": [
        {"name": n, "status": s, "note": note} for n, s, note in rows]}, open(os.path.join(out, "summary.json"), "w"),
        indent=1)
    bad = [r for r in rows if r[1] not in ("ok", "SKIPPED")]
    print("%d runs: %d ok, %d skipped, %d not ok (%d s)" % (
        len(rows), sum(r[1] == "ok" for r in rows), sum(r[1] == "SKIPPED" for r in rows), len(bad),
        time.time() - start))
    if report and any(r[1] != "SKIPPED" for r in rows):
        import subprocess
        cmd = [sys.executable, "-I", os.path.join(HERE, "report.py"), os.path.join(out, "runs"), "--bin", args["bin"],
               "--out", out]
        if callgraph:
            cmd += ["--callgraph", callgraph]
        subprocess.run(cmd, check=False)
    cleanup(out)
    sys.exit(1 if bad else 0)


def cleanup(out):
    """an out dir under scratch/replay-coverage: tools/scratch_cleanup.py --apply afterwards (old pipelines' runs,
    stale run output), so the scratch folder does not fill the disk. EVID_NO_CLEANUP=1 skips it."""
    if os.environ.get("EVID_NO_CLEANUP"):
        return
    real = os.path.realpath(out)
    if os.sep + os.path.join("scratch", "replay-coverage") + os.sep not in real + os.sep:
        return
    import subprocess
    subprocess.run([sys.executable, "-I", os.path.join(os.path.dirname(HERE), "scratch_cleanup.py"), "--apply"],
                   check=False)


if __name__ == "__main__":
    main()
