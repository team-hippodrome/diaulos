#!/usr/bin/env python3 -I
"""Plays the stored input recordings (replays/*.rec) and reports which still reach their stop frame.

Usage: tools/run_replays.py [--all] [--update] [-j N] [--rom PATH] [name ...]   (or the environment variable ROM)
       [--port-bin PATH] [--backend directx|opengl|metal|vulkan] [--out DIR] [--reference-dir DIR] [--gb-dir DIR]
       [--replay-dir DIR] [--no-render]

Each recording runs at max speed with the game window hidden (PORT_HIDDEN_WINDOW=1), several at a time (-j, default:
the number of CPU cores minus two), with a fresh settings directory and a fresh copy of its save
(replays/<name>.flash, else replays/default.flash, else a blank one), until its stop frame. replays/replays.txt lists
the stop frame and extra settings per recording (default: the recording's "# end" frame; format in replays/README.md).
The stop frame is saved as build/replays/<name>.ppm and compared with build/replays/ref/<name>.ppm when that exists
(a local reference picture: game pictures are not committed); --update writes the references (--reference-dir: compare
with another directory's, which must have them all). Results: OK, DIFF (picture differs from the reference), BADADDR
(the renderer or a DMA met a wild address: "[timg] bad", "[dma-bad]"; usually unswapped big-endian ROM data), FREEZE
(the game stopped changing the picture), CRASH, TIMEOUT, SKIPPED (a Game Boy cartridge file that is not in the repository).
Recordings marked "long" in the list run only with --all or when named. Exit status 1 when any recording did not pass.
--no-render: no pictures are drawn (PORT_NO_RENDER=1: the same frames for about half the CPU), for a quick check that
the recordings still play: a run passes when it reaches its stop frame, nothing is compared, and there is no freeze
check, so each recording's time limit is 3x its last pipeline time (tools/replay_timeouts.py) instead of the fixed one.
For coverage of the same recordings use tools/evidence/run_all.py.
"""
import os, shutil, subprocess, sys, tempfile, time, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from runner_platform import BACKENDS, backend_home, actual_backend, process_options
from replay_timeouts import timeout_for
from clonecopy import clone_copy
from concurrent.futures import ThreadPoolExecutor, as_completed

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPLAYS = os.path.join(ROOT, "replays")
BUILD = os.path.join(ROOT, "build")
OUT = os.path.join(BUILD, "replays")
PORT_BIN = os.path.join(BUILD, "diaulos.exe" if os.name == "nt" else "diaulos")
BACKEND = None
REFERENCE_DIR = None
GB_DIR = None
NO_RENDER = False
DEFAULT_ROM = os.environ.get("ROM") or os.environ.get("PORT_ROM")
DIFF_LIMIT = 2.0  # mean absolute difference per sampled channel value that still counts as the same picture


def manifest():
    """name -> (stop frame or None, {env}, long)"""
    entries = {}
    path = os.path.join(REPLAYS, "replays.txt")
    if os.path.exists(path):
        for line in open(path):
            parts = line.split("#", 1)[0].split()
            if not parts:
                continue
            name, rest = parts[0], parts[1:]
            stop, env, long_run = None, {}, False
            for p in rest:
                if p == "long":
                    long_run = True
                elif "=" in p:
                    k, v = p.split("=", 1)
                    env[k] = v
                elif p.isdigit():
                    stop = int(p)
            entries[name] = (stop, env, long_run)
    return entries


def end_frame(rec):
    end = None
    for line in open(rec):
        if line.startswith("# end"):
            end = int(line.split()[2])
    return end


def read_ppm(path):
    data = open(path, "rb").read()
    parts = data.split(maxsplit=4)
    w, h = int(parts[1]), int(parts[2])
    return w, h, parts[4][-w * h * 3:]


def mad(a, b):
    if a[0] != b[0] or a[1] != b[1]:
        return 255.0
    x, y = a[2][::13], b[2][::13]
    return sum(abs(p - q) for p, q in zip(x, y)) / max(1, len(x))


def fixture(value):
    """a value naming a file of the repository (gb/..., replays/...) or of --gb-dir / --replay-dir"""
    if GB_DIR and value.startswith("gb/"):
        return os.path.join(GB_DIR, value.removeprefix("gb/"))
    if REPLAYS != os.path.join(ROOT, "replays"):
        local = os.path.join(REPLAYS, value)
        if os.path.isfile(local):
            return local
    if REPLAYS != os.path.join(ROOT, "replays"):  # (--replay-dir of another checkout: its repo-relative fixtures)
        other = os.path.join(os.path.dirname(REPLAYS), value)
        if os.path.isfile(other):
            return other
    return os.path.join(ROOT, value)


def run_one(name, stop, env_extra, rom, update):
    rec = os.path.join(REPLAYS, name + ".rec")
    save = os.path.join(REPLAYS, name + ".flash")
    if not os.path.exists(save):
        save = os.path.join(REPLAYS, "default.flash")
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=(os.name == "nt")) as tmp:
        env = dict(os.environ)
        env.update({
            "PORT_HIDDEN_WINDOW": "1", "PORT_SPEED": "max", "PORT_EXIT_ON_FREEZE": "1", "PORT_SCREENSHOT_NOSTOP": "1",  # (the picture is only wanted at the stop frame: no early stop on a still screen)
            "PORT_GB_RTC": "0",
            "PORT_REPLAY": rec, "PORT_RECORD": os.path.join(tmp, "out.rec"),
            "PORT_STOP_AT": str(stop), "PORT_SCREENSHOT_DIR": tmp, "PORT_SRAM_FILE": os.path.join(tmp, "save.sra"),
            "PORT_FLASH_FILE": os.path.join(tmp, "save.flash"),
        })
        env.setdefault("SDL_AUDIO_DRIVER", "dummy")
        if NO_RENDER:
            env["PORT_NO_RENDER"] = "1"
        # a file named by a setting that is not in the repository (a Game Boy cartridge dump) skips the recording
        files = {k: v for k, v in env_extra.items() if v.startswith(("gb/", "replays/")) or k.startswith("PORT_GB_")
                 and k not in ("PORT_GB_RTC", "PORT_GB_UNPLUG", "PORT_GB_CHEATS")}
        missing = [v for v in files.values() if not os.path.exists(fixture(v))]
        if missing:
            return name, "SKIPPED", 0.0, "missing %s (not in the repository: your own cartridge dump)" % ", ".join(missing)
        if os.path.exists(save):
            clone_copy(save, env["PORT_FLASH_FILE"])  # the run writes to its copy only
        for k, v in env_extra.items():
            if k in files:
                path = fixture(v)
                if k in ("PORT_GB_SAVE", "PORT_GB_SAVE2", "PORT_GB_SAVE3", "PORT_GB_SAVE4"):  # a Game Boy save: the run writes to a fresh copy
                    copy = os.path.join(tmp, k.lower() + ".sav")
                    clone_copy(path, copy)
                    if os.path.exists(path + ".mobile"):  # Mobile Stadium's records of the cart (a preset's sidecar)
                        clone_copy(path + ".mobile", copy + ".mobile")
                    path = copy
                env[k] = path
            else:
                env[k] = v
        start = time.time()
        home = os.path.join(tmp, "home")
        backend_home(env, home, BACKEND)
        log = open(os.path.join(OUT, name + ".log"), "w")
        try:
            if NO_RENDER:  # (no freeze check: a hang ends here; PORT_REPLAY_TIMEOUT still raises it)
                timeout = timeout_for(name, stop)
            else:
                timeout = max(300 if os.name == "nt" else 120, stop / (40 if os.name == "nt" else 200))
                # PORT_REPLAY_TIMEOUT=<s>: a longer budget (a slow machine, or a build with the coverage instrumentation)
                timeout = max(timeout, float(os.environ.get("PORT_REPLAY_TIMEOUT", "0")))
            proc = subprocess.Popen([PORT_BIN, rom], cwd=tmp, env=env, stdout=log, stderr=subprocess.STDOUT,
                                    **process_options())
            try:
                code = proc.wait(timeout=timeout)
            except subprocess.TimeoutExpired:
                code = None
                try:
                    os.killpg(proc.pid, 9) if os.name != "nt" else proc.kill()
                except OSError:
                    proc.kill()
                proc.wait()
        finally:
            log.close()
        secs = time.time() - start
        selected = actual_backend(home) if BACKEND else None
        if BACKEND and selected != BACKENDS[BACKEND][0]:
            return name, "BACKEND", secs, "requested %s, actual backend id %s" % (BACKEND, selected)
        # the first frame drawn at or after the stop frame (the game may not draw on every retrace)
        shots = sorted(f for f in os.listdir(tmp) if f.startswith("stop_") and f.endswith(".ppm"))
        shot = os.path.join(tmp, shots[0]) if shots else ""
        text = open(os.path.join(OUT, name + ".log"), errors="replace").read()
        if code is None:
            return name, "TIMEOUT", secs, "see build/replays/%s.log" % name
        if "*** crash" in text or "*** terminate" in text or (code is not None and (code < 0 or code > 128)):
            return name, "CRASH", secs, "exit %s, see build/replays/%s.log" % (code, name)
        if code == 3:
            return name, "FREEZE", secs, "see build/replays/%s.log" % name
        if NO_RENDER:
            bad = [l.strip()[:120] for l in text.splitlines() if l.startswith(("[timg] bad", "[dma-bad]"))]
            if code != 0 or "[stop] reached frame" not in text:
                return name, "CRASH", secs, "exit %s, stop frame not reached, see build/replays/%s.log" % (code, name)
            if bad:
                return name, "BADADDR", secs, "%d lines, first: %s" % (len(bad), bad[0])
            return name, "OK", secs, "stop frame reached (no picture)"
        if code != 0 or not os.path.exists(shot):
            return name, "CRASH", secs, "exit %s, no picture at the stop frame, see build/replays/%s.log" % (code, name)
        bad = [l.strip()[:120] for l in text.splitlines() if l.startswith(("[timg] bad", "[dma-bad]"))]
        result = os.path.join(OUT, name + ".ppm")
        shutil.copyfile(shot, result)
    if bad:
        return name, "BADADDR", secs, "%d lines, first: %s" % (len(bad), bad[0])
    ref = os.path.join(REFERENCE_DIR or os.path.join(OUT, "ref"), name + ".ppm")
    if REFERENCE_DIR and not os.path.exists(ref):
        return name, "NOREF", secs, "reference missing: %s" % ref
    if update or not os.path.exists(ref):
        shutil.copyfile(result, ref)
        return name, "OK", secs, "reference written" if update else "new reference"
    d = mad(read_ppm(result), read_ppm(ref))
    return name, ("OK" if d <= DIFF_LIMIT else "DIFF"), secs, "difference %.2f" % d


def main():
    global PORT_BIN, OUT, BACKEND, REFERENCE_DIR, GB_DIR, REPLAYS, NO_RENDER
    args = sys.argv[1:]
    run_all = "--all" in args
    update = "--update" in args
    NO_RENDER = "--no-render" in args
    if NO_RENDER and (update or "--reference-dir" in args):
        sys.exit("--no-render draws no pictures: nothing to compare or update")
    jobs, rom, names = max(1, (os.cpu_count() or 4) - 2), DEFAULT_ROM, []
    i = 0
    while i < len(args):
        if args[i] == "-j":
            jobs = int(args[i + 1]); i += 1
        elif args[i] == "--rom":
            rom = args[i + 1]; i += 1
        elif args[i] == "--port-bin":
            PORT_BIN = os.path.abspath(args[i + 1]); i += 1
        elif args[i] == "--out":
            OUT = os.path.abspath(args[i + 1]); i += 1
        elif args[i] == "--backend":
            BACKEND = args[i + 1]; i += 1
            if BACKEND not in BACKENDS:
                sys.exit("backend must be directx, opengl, metal or vulkan")
        elif args[i] == "--gb-dir":
            GB_DIR = os.path.abspath(args[i + 1]); i += 1
        elif args[i] == "--replay-dir":
            REPLAYS = os.path.abspath(args[i + 1]); i += 1
        elif args[i] == "--reference-dir":
            REFERENCE_DIR = os.path.abspath(args[i + 1]); i += 1
        elif not args[i].startswith("--"):
            names.append(args[i][:-4] if args[i].endswith(".rec") else os.path.basename(args[i]))
        i += 1
    if not os.path.exists(PORT_BIN):
        sys.exit("port binary is missing: %s" % PORT_BIN)
    if not rom or not os.path.exists(rom):
        sys.exit("ROM not found: %s (use --rom or the environment variable ROM)" % rom)
    os.makedirs(os.path.join(OUT, "ref"), exist_ok=True)
    listed = manifest()
    todo = []
    for rec in sorted(f for f in os.listdir(REPLAYS) if f.endswith(".rec")):
        name = rec[:-4]
        stop, env, long_run = listed.get(name, (None, {}, False))
        if names and name not in names:
            continue
        if long_run and not run_all and not names:
            continue
        todo.append((name, stop or end_frame(os.path.join(REPLAYS, rec)), env))
    if not todo:
        sys.exit("no matching replays")
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        futures = {pool.submit(run_one, t[0], t[1], t[2], rom, update): t[0] for t in todo}
        results = []
        for future in as_completed(futures):
            try:
                row = future.result()
            except Exception as error:
                row = (futures[future], "ERROR", 0.0, "%s: %s" % (type(error).__name__, error))
            results.append(row)
            n, s, t, v = row
            with open(os.path.join(OUT, n + ".result.json"), "w") as f:
                json.dump(dict(name=n, status=s, seconds=t, note=v), f, indent=2)
            print("%s: %s (%.1f s) %s" % row, flush=True)
    results.sort()
    width = max([len(r[0]) for r in results] + [9])
    for name, status, secs, note in results:
        print("%-*s  %-7s %6.1f s  %s" % (width, name, status, secs, note))
    with open(os.path.join(OUT, "results.json"), "w") as f:
        json.dump({"backend": BACKEND, "binary": PORT_BIN,
                   "results": [dict(name=n, status=s, seconds=t, note=v) for n, s, t, v in results]}, f, indent=2)
    sys.exit(0 if all(r[1] in ("OK", "SKIPPED") for r in results) else 1)


if __name__ == "__main__":
    main()
