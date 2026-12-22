#!/usr/bin/env python3 -I
"""Plays one input recording in the instrumented port (build-evidence, cmake/evidence.cmake) and resolves its call data
to function names.

Usage:
  tools/evidence/run.py <out dir> --rec RECORDING [--bin build-evidence/diaulos] [--rom ROM] [--frames N]
                        [--flash FILE] [--timeout SECONDS] [--dump-every N] [--seq-max N] [--shots F1,F2,...]
                        [--set "Fn[#n][@exit]:sym[*][+off]...:size[|]=value;..."]
                        [--call "AtFn[#n][@exit]:Target:ret:args;..." [--call-file F] [--call-fork] [--call-buf HEX]]
                        [--render] [KEY=VALUE ...]
--rom: the Stadium 2 ROM (default: environment ROM or PORT_ROM). --frames: the stop frame (PORT_STOP_AT; default the
recording's "# end" frame). --flash: the save the run starts from (a fresh copy per run; default a blank one). KEY=VALUE
arguments (also --env KEY=VALUE) go into the game's environment, e.g. PORT_GB_ROM=... PORT_GB_SAVE=... (a save is copied
into the out dir first) or PORT_PADS=2.
--set forces a condition in memory at entry of Fn (src/port/evidence/evidence_rt.c PORT_EVID_SET), symbols by name;
--call calls a function directly (PORT_EVID_CALL), for code nothing in the shipped game calls.

Every run is hermetic: a fresh settings directory (SHIP_HOME), its own save copies, the hidden window, max speed.
Pictures are not drawn (PORT_NO_RENDER=1: the same frames and coverage for about half the CPU) unless --render, --shots
or PORT_NO_RENDER=0 asks for them. Without pictures there is no freeze check, so a hang ends at the time limit: --timeout,
else 3x the replay's last pipeline time (tools/replay_timeouts.py), else 60 s + frames / 25.
Output in <out dir>:
  calls.txt / seq.txt   raw call data, compressed after the run (.zst, or .gz before Python 3.14: zfile.py) (src/port/evidence/evidence_rt.c)
  coverage.profdata     the LLVM counters (lines, branches), compacted: the run's coverage.profraw (and forked .k<i>
                        files) merged with llvm-profdata -sparse, which keeps only what ran, then deleted (a raw file
                        is ~100-300 MB, the sparse one a few MB). EVID_KEEP_PROFRAW=1 keeps the raw files as well.
                        tools/evidence/report.py and the other tools read either.
  port.log              the game's stdout and stderr
  run_status.json       {"status": ok|early_exit|crash|freeze|timeout|badaddr|error, "exit_code", "crash", "freeze",
                         "timeout", "stop_reached", "frames", "seconds", "rec", "bin", "bad_lines", "bad_first",
                         "time_limit", "no_render"}
                         (badaddr: the stop frame was reached, but the log has "[timg] bad" or "[dma-bad]" lines)
  coverage.json(.zst)   {"functions": {name: {"count", "first_frame",
                                              "sites": [[instrumented caller, return-address function, count, frame, ctx]]}},
                         "paths": [[count, first_frame, [innermost..outer]]], "seq": [...]}
The exit status is 0 for an ok run and 1 otherwise (the data is written either way: a crashed run still has what ran).
"""
import bisect, json, os, re, shutil, struct, subprocess, sys, threading, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
from evcommon import DEFAULT_BIN, ROOT, default_rom, end_frame, llvm_tool
from runner_platform import process_options, backend_home
from replay_timeouts import timeout_for
from clonecopy import clone_copy
import zfile

_RESOLVERS = {}
_LOCK = threading.Lock()


def image_base(binary):
    """the address nm reports for the image's first byte (the runtime writes offsets from the loaded header)"""
    with open(binary, "rb") as f:
        header = f.read(64)
        if header[:2] == b"MZ":
            f.seek(struct.unpack_from("<I", header, 0x3c)[0] + 24)
            optional = f.read(32)
            return struct.unpack_from("<Q" if optional[:2] == b"\x0b\x02" else "<I", optional,
                                      24 if optional[:2] == b"\x0b\x02" else 28)[0]
    if header[:4] in (b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe"):
        return 0x100000000  # Mach-O: __PAGEZERO
    return 0


def nm_tool():
    return os.environ.get("NM") or shutil.which("llvm-nm") or shutil.which("nm")


def symbols(binary):
    """sorted [(offset, name)] of the text symbols (local ones too: nm, not dladdr)"""
    out = subprocess.run([nm_tool(), "-n", binary], capture_output=True, text=True, check=True).stdout
    syms = []
    base = image_base(binary)
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3 and p[1] in "tT":
            name = p[2][1:] if os.name != "nt" and sys.platform == "darwin" and p[2].startswith("_") else p[2]
            syms.append((int(p[0], 16) - base, name))
    return syms


def data_symbols(binary):
    out = subprocess.run([nm_tool(), binary], capture_output=True, text=True, check=True).stdout
    syms = {}
    base = image_base(binary)
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3 and p[1] in "dDbBsS":
            name = p[2][1:] if os.name != "nt" and sys.platform == "darwin" and p[2].startswith("_") else p[2]
            syms[name] = int(p[0], 16) - base
    return syms


def aliases():
    """{old name: the function's name in the source} from src/port/generated/lift_aliases.ld"""
    path = os.path.join(ROOT, "src", "port", "generated", "lift_aliases.ld")
    if not os.path.exists(path):
        return {}
    return dict(re.findall(r"^(\w+) = ([A-Za-z_]\w*);", open(path).read(), re.M))


class Resolver:
    def __init__(self, binary):
        self.syms = symbols(binary)
        self.by_name = {}
        for a, n in self.syms:
            self.by_name.setdefault(n, a)
        # an old name the linker gives a renamed function (lift_aliases.ld) must not win over the source's name
        old = aliases()
        self.syms = [(a, n) for a, n in self.syms if n not in old or self.by_name.get(old[n]) != a]
        self.addrs = [a for a, _ in self.syms]
        self.data = data_symbols(binary)

    def fn(self, off):
        """the function containing offset off"""
        i = bisect.bisect_right(self.addrs, off) - 1
        return self.syms[i][1] if i >= 0 else "?"


def resolver(binary):
    with _LOCK:
        key = (os.path.abspath(binary), os.path.getmtime(binary))
        if key not in _RESOLVERS:
            _RESOLVERS[key] = Resolver(binary)
        return _RESOLVERS[key]


def translate_set(spec, res):
    """"Fn[#n][@exit]:sym*+0x5A:1=68" -> "<fn off>[#n][@exit]:<sym off>*+0x5A:1=68" """
    fn, addr, rest = spec.split(":", 2)
    at = ""
    if fn.endswith("@exit"):
        fn, at = fn[:-5], "@exit"
    nth = ""
    if "#" in fn:
        fn, nth = fn.split("#")
        nth = "#" + nth
    m = re.match(r"([A-Za-z_]\w*)(.*)$", addr)
    sym, steps = m.group(1), m.group(2)
    off = res.data.get(sym, res.by_name.get(sym))
    if off is None:
        sys.exit("unknown symbol %s" % sym)
    if fn not in res.by_name:
        sys.exit("unknown function %s" % fn)
    return "0x%x%s%s:0x%x%s:%s" % (res.by_name[fn], nth, at, off, steps, rest)


def translate_calls(specs, res):
    out = []
    for x in specs:
        at, target, rest = x.split(":", 2)
        when = ""
        if at.endswith("@exit"):  # when that call of AtFn returns
            at, when = at[:-5], "@exit"
        nth = ""
        if "#" in at:
            at, nth = at.split("#")
            nth = "#" + nth
        if target not in res.by_name or at not in res.by_name:
            continue  # (inlined everywhere or stripped: nothing to call)
        out.append("0x%x%s%s:0x%x:%s" % (res.by_name[at], nth, when, res.by_name[target], rest))
    return out


def parse(out, res):
    """reads calls.txt and seq.txt; a line that does not parse (a run killed or crashed mid-write leaves a torn line,
    and parallel runs under load have shown one in seq.txt) is skipped and counted in "skipped_lines" """
    funcs, paths, skipped = {}, [], 0
    calls = os.path.join(out, "calls.txt")
    if zfile.exists(calls):
        for line in zfile.open_text(calls, errors="replace"):
            p = line.split()
            if not p:
                continue
            try:
                parse_call_line(p, res, funcs, paths)
            except (ValueError, IndexError):
                skipped += 1
    seq = []
    sp = os.path.join(out, "seq.txt")
    if zfile.exists(sp):
        for line in zfile.open_text(sp, errors="replace"):
            p = line.split()
            if p and line.endswith("\n") and p[0] == "C":
                try:
                    seq.append([int(p[1]), int(p[2]), res.fn(int(p[3], 16)), res.fn(int(p[4], 16) - 1),
                                p[5] if len(p) > 5 else ""])
                except (ValueError, IndexError):
                    skipped += 1
    return {"functions": funcs, "paths": paths, "seq": seq, "skipped_lines": skipped}


def parse_call_line(p, res, funcs, paths):
    """one calls.txt record: F (a function's calls from one site) or P (a call path). Every field is parsed before
    anything is recorded, so a torn line raises without leaving a partial record."""
    if p[0] == "F":
        fn, parent, site = res.fn(int(p[1], 16)), int(p[2], 16), int(p[3], 16)
        count, frame = int(p[4]), int(p[5])
        ctx = p[6] if len(p) > 6 else ""
        caller = res.fn(parent) if parent else None
        f = funcs.setdefault(fn, {"count": 0, "first_frame": frame, "sites": []})
        f["count"] += count
        f["first_frame"] = min(f["first_frame"], frame)
        # [instrumented caller or None, function holding the return address (site-1: inside the call), count,
        #  first frame, ctx]
        f["sites"].append([caller, res.fn(site - 1), count, frame, ctx])
    elif p[0] == "P":
        paths.append([int(p[1]), int(p[2]), [res.fn(int(x, 16)) for x in p[3:]]])


def read_tail(path, n=60000):
    try:
        with open(path, "rb") as f:
            f.seek(0, os.SEEK_END)
            f.seek(max(0, f.tell() - n))
            return f.read().decode("utf-8", "replace")
    except OSError:
        return ""


def compact_profile(out):
    """merges the run's raw counter files into a sparse coverage.profdata and deletes them (EVID_KEEP_PROFRAW=1 keeps
    them); returns whether the run has counters. A failed merge leaves the raw files in place."""
    raws = [os.path.join(out, f) for f in sorted(os.listdir(out))
            if f == "coverage.profraw" or f.startswith("coverage.profraw.k")]
    prof = os.path.join(out, "coverage.profdata")
    if not raws:
        return os.path.exists(prof)
    try:
        subprocess.run([llvm_tool("llvm-profdata"), "merge", "-sparse", "-o", prof] + raws, check=True,
                       capture_output=True)
    except (OSError, subprocess.CalledProcessError) as e:
        print("compacting the counters failed, the raw files stay: %s" % (getattr(e, "stderr", b"") or e),
              file=sys.stderr)
        return True
    if os.environ.get("EVID_KEEP_PROFRAW") != "1":
        for r in raws:
            os.remove(r)
    return True


def run_replay(out, rec, binary=None, rom=None, frames=None, flash=None, env_extra=None, timeout=None, dump_every=None,
               seq_max=40, shots=None, sets=None, calls=None, call_fork=False, call_buf=None, render=False, name=None):
    """One hermetic replay in the instrumented port; returns the run_status dict (also written to run_status.json).
    Pictures are not drawn (PORT_NO_RENDER=1: same frames and coverage, half the CPU) unless render or shots asks for
    them; without pictures there is no freeze check, so the time limit is per replay (tools/replay_timeouts.py: 3x its
    last pipeline time, name is the replays.txt name to look up) unless timeout gives one."""
    out = os.path.abspath(out)
    binary = os.path.abspath(binary or DEFAULT_BIN)
    rom = rom or default_rom()
    rec = os.path.abspath(rec)
    if not rom or not os.path.exists(rom):
        sys.exit("ROM not found: %s (--rom, or the environment variable ROM)" % rom)
    if not os.path.exists(binary):
        sys.exit("binary not found: %s (cmake -DCMAKE_PROJECT_INCLUDE=cmake/evidence.cmake, tools/evidence/README.md)" % binary)
    frames = int(frames or end_frame(rec) or 0)
    if not frames:
        sys.exit("%s has no '# end <frame>' line: give --frames" % rec)
    if os.path.isdir(out):  # (a run dir holds one run: nothing stale from an earlier one)
        for f in os.listdir(out):
            p = os.path.join(out, f)
            shutil.rmtree(p) if os.path.isdir(p) else os.remove(p)
    os.makedirs(out, exist_ok=True)
    env_extra = dict(env_extra or {})
    res = resolver(binary)
    env = dict(os.environ)
    for k in list(env):
        if k.startswith(("PORT_EVID", "PORT_STOP", "PORT_REPLAY", "PORT_QUIT")):
            del env[k]
    home = os.path.join(out, "home")  # a fresh settings directory: nothing from earlier runs or the launcher
    backend_home(env, home)
    flash_copy = os.path.join(out, "save.flash")  # the game writes its save to a per-run copy
    if flash:
        clone_copy(flash, flash_copy)
    sram = os.path.join(out, "save.sra")
    env.update(PORT_REPLAY=rec, PORT_STOP_AT=str(frames), PORT_SPEED="max", PORT_HIDDEN_WINDOW="1",
               PORT_EXIT_ON_FREEZE="1", PORT_EVID_BACKGROUND="1", PORT_GB_RTC="0", SDL_AUDIO_DRIVER="dummy",
               PORT_FLASH_FILE=flash_copy, PORT_SRAM_FILE=sram, PORT_RECORD=os.path.join(out, "last_input.rec"),
               PORT_EVID=os.path.join(out, "calls.txt"), PORT_EVID_SEQ=os.path.join(out, "seq.txt"),
               PORT_EVID_SEQ_MAX=str(seq_max), LLVM_PROFILE_FILE=os.path.join(out, "coverage.profraw"))
    # PORT_SCREENSHOT_NOSTOP: a long wait on a still picture is not a reason to end the run early
    env["PORT_SCREENSHOT_NOSTOP"] = "1"
    if dump_every:
        env["PORT_EVID_DUMP_EVERY"] = str(dump_every)
    if not render and not shots and "PORT_NO_RENDER" not in env_extra:
        env["PORT_NO_RENDER"] = "1"
    if shots:  # screenshots of these frames (<out>/shots/stop_<frame>.ppm), to see what a route reaches
        os.makedirs(os.path.join(out, "shots"), exist_ok=True)
        env.update(PORT_SHOT_AT=shots, PORT_SCREENSHOT_DIR=os.path.join(out, "shots"))
    if sets:
        env["PORT_EVID_SET"] = ";".join(translate_set(x, res) for x in sets.split(";") if x)
    specs = [c for c in (calls or "").split(";") if c]
    if specs:
        translated = translate_calls(specs, res)
        if translated:
            env["PORT_EVID_CALL"] = ";".join(translated)
            if call_fork:
                env["PORT_EVID_CALL_FORK"] = "1"
            if call_buf:
                env["PORT_EVID_CALL_BUF"] = call_buf
    # Game Boy cartridge saves are written back by the game: each run gets its own copies
    for key, name in (("PORT_GB_SAVE", "gb.sav"), ("PORT_GB_SAVE2", "gb2.sav"), ("PORT_GB_SAVE3", "gb3.sav"),
                      ("PORT_GB_SAVE4", "gb4.sav")):
        if key in env_extra:
            clone_copy(env_extra[key], os.path.join(out, name))
            if os.path.exists(env_extra[key] + ".mobile"):  # Mobile Stadium's records of the cart (a preset's sidecar)
                clone_copy(env_extra[key] + ".mobile", os.path.join(out, name + ".mobile"))
            env_extra[key] = os.path.join(out, name)
    env.update(env_extra)
    # a recording started from an old save format etc. can wait on input for a long time: bound the run
    if timeout:
        timeout = float(timeout)
    elif env.get("PORT_NO_RENDER", "0") not in ("", "0"):
        timeout = timeout_for(name or os.path.splitext(os.path.basename(rec))[0], frames)
    else:  # (with pictures the freeze check ends a hang early: the old generous limit)
        timeout = float(max(600, frames / 8))
    status_limit = timeout
    log_path = os.path.join(out, "port.log")
    status = {"rec": rec, "bin": binary, "frames": frames, "env": env_extra, "status": "error", "exit_code": None,
              "crash": None, "freeze": False, "timeout": False, "stop_reached": False, "time_limit": round(status_limit),
              "no_render": env.get("PORT_NO_RENDER", "0") not in ("", "0")}
    start = time.time()
    try:
        with open(log_path, "w") as log:
            proc = subprocess.Popen([binary, rom], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT,
                                    **process_options())
            try:
                status["exit_code"] = proc.wait(timeout=timeout)
            except subprocess.TimeoutExpired:
                status["timeout"] = True
                try:  # the whole group (the game may have helper processes); what ran so far is in the last periodic dump
                    os.killpg(proc.pid, 9) if os.name != "nt" else proc.kill()
                except OSError:
                    proc.kill()
                proc.wait()
    except OSError as error:
        status["error"] = str(error)
    status["seconds"] = round(time.time() - start, 1)
    tail = read_tail(log_path)
    m = re.search(r"^\*\*\* (crash|terminate).*$", tail, re.M)
    if m:
        status["crash"] = m.group(0)[:300]
    status["freeze"] = status["exit_code"] == 3 and not m  # (PORT_EXIT_ON_FREEZE: exit 3)
    status["stop_reached"] = "[stop] reached frame" in tail
    code = status["exit_code"]
    if status["timeout"]:
        status["status"] = "timeout"
    elif status["crash"] or (code is not None and (code < 0 or code > 128)):
        status["status"] = "crash"
        status["crash"] = status["crash"] or "exit %s" % code
    elif status["freeze"]:
        status["status"] = "freeze"
    elif code == 0:
        status["status"] = "ok" if status["stop_reached"] else "early_exit"
    elif code is not None:
        status["status"] = "crash"
        status["crash"] = "exit %s" % code
    # "[timg] bad" / "[dma-bad]": the renderer or a DMA met a wild address (tools/run_replays.py: BADADDR). A run that
    # ends with such lines is not clean, whatever its exit status: it is "badaddr", not "ok"
    with open(log_path, errors="replace") as log:
        bad = [line.strip()[:160] for line in log if line.startswith(("[timg] bad", "[dma-bad]"))]
    status["bad_lines"], status["bad_first"] = len(bad), (bad[0] if bad else None)
    if bad and status["status"] == "ok":
        status["status"] = "badaddr"
    cov = parse(out, res)
    zfile.dump_json(cov, os.path.join(out, "coverage.json"))
    for raw in ("calls.txt", "seq.txt"):  # (parsed into coverage.json; kept compressed for re-parsing and debugging)
        zfile.compress_file(os.path.join(out, raw))
    status["functions_seen"] = len(cov["functions"])
    status["skipped_lines"] = cov["skipped_lines"]  # (torn calls.txt / seq.txt lines, see parse)
    status["profraw"] = compact_profile(out)  # (the key name predates compaction: the run has counters)
    json.dump(status, open(os.path.join(out, "run_status.json"), "w"), indent=1)
    return status


def main():
    args = sys.argv[1:]
    if not args or args[0].startswith("-"):
        print(__doc__)
        sys.exit(1)
    out = args.pop(0)
    opt = {}
    env = {}
    calls = []
    flags = set()
    i = 0
    while i < len(args):
        a = args[i]
        if a in ("--call-fork", "--render"):
            flags.add(a)
        elif a == "--env":
            k, v = args[i + 1].split("=", 1)
            env[k] = v
            i += 1
        elif a.startswith("--"):
            opt[a] = args[i + 1]
            i += 1
        elif "=" in a:
            k, v = a.split("=", 1)
            env[k] = v
        else:
            sys.exit("unknown argument %s" % a)
        i += 1
    if "--rec" not in opt:
        sys.exit("--rec RECORDING is required")
    specs = opt.get("--call", "")
    if "--call-file" in opt:  # one spec per line, "#" lines ignored
        specs += ";" + ";".join(l.strip() for l in open(opt["--call-file"]) if l.strip() and not l.startswith("#"))
    st = run_replay(out, opt["--rec"], opt.get("--bin"), opt.get("--rom"), opt.get("--frames"), opt.get("--flash"), env,
                    opt.get("--timeout"), opt.get("--dump-every"), opt.get("--seq-max", 40), opt.get("--shots"),
                    opt.get("--set"), specs, "--call-fork" in flags, opt.get("--call-buf"), "--render" in flags)
    print("%s: %d functions seen, %s s%s" % (st["status"], st["functions_seen"], st["seconds"],
                                              ", " + st["crash"] if st["crash"] else ""))
    sys.exit(0 if st["status"] == "ok" else 1)


if __name__ == "__main__":
    main()
