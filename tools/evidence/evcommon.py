"""Shared helpers of tools/evidence/ (import after putting this directory on sys.path: the scripts run with -I)."""
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
DEFAULT_BIN = os.path.join(ROOT, "build-evidence", "diaulos.exe" if os.name == "nt" else "diaulos")
REPLAYS = os.path.join(ROOT, "replays")


def llvm_tool(name):
    """llvm-profdata / llvm-cov / llvm-nm: xcrun on macOS, else PATH (llvm-<name>, then versioned llvm-<name>-NN)"""
    var = "LLVM_" + name.replace("llvm-", "").upper().replace("-", "_")
    env = os.environ.get(var)
    if env:
        return env
    if sys.platform == "darwin":
        found = subprocess.run(["xcrun", "-f", name], capture_output=True, text=True)
        if found.returncode == 0 and found.stdout.strip():
            return found.stdout.strip()
    found = shutil.which(name)
    if found:
        return found
    for v in range(25, 12, -1):
        found = shutil.which("%s-%d" % (name, v))
        if found:
            return found
    sys.exit("%s not found (install LLVM or set %s)" % (name, var))


def default_rom():
    return os.environ.get("ROM") or os.environ.get("PORT_ROM")


def end_frame(rec):
    """the recording's last "# end <frame>" line, or None"""
    end = None
    with open(rec) as f:
        for line in f:
            if line.startswith("# end"):
                end = int(line.split()[2])
    return end


def manifest(path=None):
    """replays/replays.txt: name -> (stop frame or None, {KEY: value}, long). Line format:
    name [stopframe] [long] [KEY=value ...] # comment"""
    entries = {}
    path = path or os.path.join(REPLAYS, "replays.txt")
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


def profile_inputs(runs):
    """the raw counter files of run dirs (coverage.profraw, forked-call .k<i> files, compacted *.profdata)"""
    out = []
    for r in runs:
        if not os.path.isdir(r):
            continue
        for f in sorted(os.listdir(r)):
            if f == "coverage.profraw" or f.startswith("coverage.profraw.k") or f.endswith(".profdata"):
                out.append(os.path.join(r, f))
    return out


def rel_game(path):
    """a source path relative to game/ (src/..., include/..., lib/...): the build maps the builder's paths away
    (cmake/BuildPaths.cmake), so the debug info and llvm-cov say "game/src/x.c" or "build-evidence/game/src/x.c" """
    m = re.search(r"(?:^|/)game/((?:src|include|lib)/.*)$", path)
    return m.group(1) if m else path


def source_path(path):
    """a path as found in debug info or llvm-cov (relative to the repository root, or to the build dir: the builder's
    directory is mapped away) made into one that opens"""
    if os.path.isabs(path) or os.path.exists(path):
        return path
    for cand in (os.path.join(ROOT, path), os.path.join(ROOT, re.sub(r"^[^/]+/(?=game/)", "", path))):
        if os.path.exists(cand):
            return cand
    return path
