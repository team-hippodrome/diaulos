#!/usr/bin/env python3 -I
"""The normal-build check of the replays: each replays/replays.txt entry is played on the ordinary build (build/diaulos,
not instrumented) with every frame drawn, and classified. tools/evidence/report.py counts a replay as proven only when
its name is OK here as well as ok in the coverage build (run_all.py).

Usage:
  tools/evidence/verify.py <out dir> [--bin build/diaulos] [--rom ROM] [--jobs N] [--all] [--timeout SECONDS]
                           [--render-every N] [--replays DIR] [name ...]
Entries are selected as in run_all.py (names select entries; "long" entries run with --all or when named). Each run
gets a fresh settings directory (SHIP_HOME), its own copy of the flash save (replays/<name>.flash, else
replays/default.flash) and of the Game Boy saves, the hidden window, max speed, PORT_RENDER_EVERY=1 (every frame drawn;
--render-every N overrides), PORT_EXIT_ON_FREEZE=1, PORT_STOP_AT = the stop frame, and the entry's own KEY=value settings.
Output in <out dir>:
  verify.json           {name: STATUS}
  verify_details.json   {name: {"signal", "frame", "detail", "exit_code", "seconds"}} for the runs that did not pass
  runs/<name>/          port.log, last_input.rec, home/ (the settings directory), the save copies
STATUS: OK (stop frame reached, exit 0, no crash, no freeze, no timeout, no "[timg] bad" / "[dma-bad]" line),
CRASH (a "*** crash" / "*** terminate" line, a signal, or another nonzero exit), FREEZE (exit 3: PORT_EXIT_ON_FREEZE),
BADADDR (exit 0 and reached, but with "[timg] bad" or "[dma-bad]" lines), TIMEOUT, EARLY_EXIT (exit 0 without
reaching the stop frame: the run did not play to its end; listed separately from CRASH), SKIPPED (a cartridge file
that is not in the repository, or no recording). The exit status is 0 when every selected run is OK or SKIPPED.
"""
import json, os, re, shutil, subprocess, sys, threading, time
from concurrent.futures import ThreadPoolExecutor, as_completed

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
from evcommon import ROOT, REPLAYS, default_rom, end_frame, manifest
from runner_platform import backend_home, process_options
from clonecopy import clone_copy
from run_all import prepare_env

NORMAL_BIN = os.path.join(ROOT, "build", "diaulos.exe" if os.name == "nt" else "diaulos")
SIGNALS = {4: "SIGILL", 5: "SIGTRAP", 6: "SIGABRT", 7: "SIGBUS", 8: "SIGFPE", 10: "SIGBUS", 11: "SIGSEGV"}


def run_one(name, stop, env_extra, args):
    """(name, STATUS, detail dict or None)"""
    rec = os.path.join(args["replays"], name + ".rec")
    out = os.path.join(args["out"], "runs", name)
    if not os.path.exists(rec):
        return name, "SKIPPED", {"detail": "no recording %s" % rec}
    env_res, missing = prepare_env(env_extra, args["replays"])
    if missing:
        return name, "SKIPPED", {"detail": "missing %s (not in the repository)" % ", ".join(missing)}
    if os.path.isdir(out):
        shutil.rmtree(out)
    os.makedirs(out)
    flash = next((p for p in (os.path.join(args["replays"], name + ".flash"),
                              os.path.join(args["replays"], "default.flash")) if os.path.exists(p)), None)
    frames = int(stop or end_frame(rec) or 0)
    if flash:
        clone_copy(flash, os.path.join(out, "save.flash"))
    for key, copy in (("PORT_GB_SAVE", "gb.sav"), ("PORT_GB_SAVE2", "gb2.sav"), ("PORT_GB_SAVE3", "gb3.sav"),
                      ("PORT_GB_SAVE4", "gb4.sav")):  # the game writes these back
        if key in env_res:
            clone_copy(env_res[key], os.path.join(out, copy))
            if os.path.exists(env_res[key] + ".mobile"):  # Mobile Stadium's records of the cart (a preset's sidecar)
                clone_copy(env_res[key] + ".mobile", os.path.join(out, copy + ".mobile"))
            env_res[key] = os.path.join(out, copy)
    # the inherited environment without the port's own settings (the manifest's settings are added below)
    env = {k: v for k, v in os.environ.items() if not k.startswith("PORT_")}
    backend_home(env, os.path.join(out, "home"))
    env.update(PORT_REPLAY=rec, PORT_RECORD=os.path.join(out, "last_input.rec"), PORT_STOP_AT=str(frames),
               PORT_SPEED="max", PORT_RENDER_EVERY=str(args["render_every"]), PORT_HIDDEN_WINDOW="1",
               PORT_EXIT_ON_FREEZE="1", PORT_GB_RTC="0", PORT_SCREENSHOT_NOSTOP="1", SDL_AUDIO_DRIVER="dummy",
               PORT_FLASH_FILE=os.path.join(out, "save.flash"), PORT_SRAM_FILE=os.path.join(out, "save.sra"))
    env.update(env_res)
    timeout = float(args["timeout"] or max(600, frames / 8))
    log_path = os.path.join(out, "port.log")
    code, timed_out = None, False
    start = time.time()
    with open(log_path, "w") as log:
        proc = subprocess.Popen([args["bin"], args["rom"]], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT,
                                **process_options())
        try:
            code = proc.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            timed_out = True
            try:
                os.killpg(proc.pid, 9) if os.name != "nt" else proc.kill()
            except OSError:
                proc.kill()
            proc.wait()
    seconds = round(time.time() - start, 1)
    text = open(log_path, errors="replace").read()
    crash = re.search(r"^\*\*\* (?:crash|terminate).*$", text, re.M)
    bad = [line.strip()[:160] for line in text.splitlines() if line.startswith(("[timg] bad", "[dma-bad]"))]
    reached = "[stop] reached frame" in text
    detail = {"exit_code": code, "seconds": seconds}
    if timed_out:
        status, detail["detail"] = "TIMEOUT", "no end after %s s" % seconds
    elif crash or (code is not None and (code < 0 or code > 128)):
        status = "CRASH"
        line = crash.group(0)[:300] if crash else "exit %s" % code
        sig = re.search(r"signal (\d+)", line)
        frame = re.search(r"game frame (\d+)", line)
        detail.update(detail=line, signal=SIGNALS.get(int(sig.group(1)), "signal " + sig.group(1)) if sig else "-",
                      frame=frame.group(1) if frame else "-")
    elif code == 3:
        status, detail["detail"] = "FREEZE", "the picture stopped changing (exit 3)"
    elif bad:
        status, detail["detail"] = "BADADDR", "%d bad-address lines, first: %s" % (len(bad), bad[0])
    elif code == 0 and reached:
        status = "OK"
    elif code == 0:
        status, detail["detail"] = "EARLY_EXIT", "exit 0 before the stop frame %d" % frames
    else:
        status, detail["detail"] = "CRASH", "exit %s" % code
    return name, status, (None if status == "OK" else detail)


def main():
    argv = sys.argv[1:]
    if not argv or argv[0].startswith("-"):
        print(__doc__)
        sys.exit(1)
    out = os.path.abspath(argv.pop(0))
    args = {"out": out, "bin": NORMAL_BIN, "rom": default_rom(), "timeout": None, "replays": REPLAYS,
            "render_every": 1}
    jobs, run_all, names = 3, False, []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == "--all":
            run_all = True
        elif a in ("--bin", "--rom", "--timeout", "--replays", "--jobs", "--render-every"):
            v = argv[i + 1]
            i += 1
            if a == "--jobs":
                jobs = int(v)
            elif a == "--render-every":
                args["render_every"] = max(1, int(v))
            else:
                args[a[2:]] = os.path.abspath(v) if a in ("--bin", "--rom", "--replays") else v
        else:
            names.append(os.path.basename(a)[:-4] if a.endswith(".rec") else a)
        i += 1
    if not args["rom"] or not os.path.exists(args["rom"]):
        sys.exit("ROM not found: %s (--rom, or the environment variable ROM)" % args["rom"])
    if not os.path.exists(args["bin"]):
        sys.exit("normal build not found: %s (cmake --build build)" % args["bin"])
    listed = manifest(os.path.join(args["replays"], "replays.txt"))
    unknown = [n for n in names if n not in listed]
    if unknown:
        sys.exit("not in replays.txt: %s" % ", ".join(unknown))
    todo = [(n, s, e) for n, (s, e, long_run) in listed.items()
            if (not names or n in names) and (not long_run or run_all or names)]
    if not todo:
        sys.exit("no matching replays")
    os.makedirs(out, exist_ok=True)
    start = time.time()
    statuses, details = {}, {}
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        futures = {pool.submit(run_one, n, s, e, args): n for n, s, e in todo}
        for fut in as_completed(futures):
            try:
                name, status, detail = fut.result()
            except BaseException as error:  # (a missing binary or ROM ends the run with a message above)
                name, status, detail = futures[fut], "CRASH", {"detail": "%s: %s" % (type(error).__name__, error)}
            statuses[name] = status
            if detail is not None:
                details[name] = detail
            print("%s: %s%s" % (name, status, "" if detail is None else " (%s)" % detail.get("detail", "")), flush=True)
    json.dump(dict(sorted(statuses.items())), open(os.path.join(out, "verify.json"), "w"), indent=1)
    json.dump(dict(sorted(details.items())), open(os.path.join(out, "verify_details.json"), "w"), indent=1)
    counts = {}
    for s in statuses.values():
        counts[s] = counts.get(s, 0) + 1
    print("%d runs in %d s: %s" % (len(statuses), time.time() - start,
                                   ", ".join("%s %d" % (k, counts[k]) for k in sorted(counts))))
    sys.exit(0 if all(s in ("OK", "SKIPPED") for s in statuses.values()) else 1)


if __name__ == "__main__":
    main()
