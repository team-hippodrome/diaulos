#!/usr/bin/env python3 -I
"""Keeps <...>/scratch/replay-coverage from filling the disk: deletes what the replay tools can regenerate.

Usage: tools/scratch_cleanup.py [--apply] [--keep-pipelines N] [--days D] [--scratch DIR] [--quiet] [--no-webp]

Without --apply it only lists what it would delete and how much. tools/evidence/run_all.py runs it with --apply
after a run whose output is under the scratch folder, so the folder cleans itself after every pipeline.

What goes (everything else stays):
  1. verify/pipeline<N>: the newest --keep-pipelines (default 2) stay whole (tools/select_replays.py's index, the
     ledger and frontier tools read the latest one). Older ones keep their report/, summary.json and logs; their
     runs/ folders (raw call data, coverage.json, counters, save copies: 2-4 GB a pipeline) go.
  2. In every other folder untouched for --days (default 7) days, inside run folders only (a folder holding
     run_status.json, port.log or a *.result.json): the regenerable run output: calls.txt, seq.txt, coverage.json,
     counters (*.profdata, *.profraw), pictures (*.ppm), the per-run settings folder home/ and the save copies the
     run wrote (save.flash, save.sra, gb.sav, gb2.sav and their .mobile sidecars). port.log, run_status.json and
     last_input.rec stay (small, and a recording may be the only copy).
  3. Anywhere, untouched for a day: loose *.profraw (raw counters, 100-300 MB each, never needed once merged).
     Pictures outside run folders stay: some are the only copy of evidence (screenshots of a route).

  4. Pictures (*.ppm, *.png) untouched for --days days, anywhere in the scratch folder (the protected folders too):
     converted to lossless WebP (cwebp -lossless), which keeps every pixel: each one is decoded again and compared
     with the original (ffmpeg, RGBA) before the original goes; a picture that does not match, or a WebP that is not
     smaller, stays as it was. Folders named ref, refs or reference* (pictures a later run compares against) are left
     alone. Needs cwebp and ffmpeg on PATH (else skipped); --no-webp skips it. The dry run converts a sample to
     estimate what it saves.

Never deleted: the folders gb/, menus/, targets/, reachability/, select/ and callgraph*.json at the top of the scratch
folder (dumps, the debug ROM, the ledger, the unreachable list, the selection index), any ROM or cartridge dump
(*.z64 *.n64 *.v64 *.gb *.gbc) wherever it is, and anything outside the scratch folder.
"""
import os
import re
import shutil
import sys
import time

PROTECTED_TOP = {"gb", "menus", "targets", "reachability", "select"}
DUMP_EXT = (".z64", ".n64", ".v64", ".gb", ".gbc")
RUN_MARKERS = ("run_status.json", "port.log")
RUN_FILES = {"calls.txt", "seq.txt", "coverage.json", *(n + e for n in ("calls.txt", "seq.txt", "coverage.json")
                                                      for e in (".zst", ".gz")), "save.flash", "save.sra", "gb.sav", "gb2.sav",
             "gb.sav.mobile", "gb2.sav.mobile"}
RUN_EXT = (".profdata", ".profraw", ".ppm")
LOOSE_EXT = (".profraw",)
PICTURE_EXT = (".ppm", ".png")
REF_DIRS = ("ref", "refs")


def find_scratch():
    d = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    for _ in range(6):
        c = os.path.join(d, "scratch", "replay-coverage")
        if os.path.isdir(c):
            return c
        d = os.path.dirname(d)
    return None


def size_of(path):
    if os.path.islink(path):
        return 0
    if os.path.isfile(path):
        return os.path.getsize(path)
    total = 0
    for root, _, files in os.walk(path):
        for f in files:
            p = os.path.join(root, f)
            if not os.path.islink(p):
                try:
                    total += os.path.getsize(p)
                except OSError:
                    pass
    return total


def holds_dump(path):
    if os.path.isfile(path):
        return path.lower().endswith(DUMP_EXT)
    for root, _, files in os.walk(path):
        if any(f.lower().endswith(DUMP_EXT) for f in files):
            return True
    return False


def newest_mtime(path):
    """the newest modification time below path (a folder counts as touched when anything in it is)"""
    newest = os.path.getmtime(path)
    for root, dirs, files in os.walk(path):
        for n in dirs + files:
            try:
                newest = max(newest, os.path.getmtime(os.path.join(root, n)))
            except OSError:
                pass
    return newest


def is_run_dir(names):
    return any(m in names for m in RUN_MARKERS) or any(n.endswith(".result.json") for n in names)


def plan(scratch, keep, days):
    """[(path, bytes, reason)]"""
    out = []
    now = time.time()
    verify = os.path.join(scratch, "verify")
    pipelines = []
    if os.path.isdir(verify):
        for n in os.listdir(verify):
            m = re.fullmatch(r"pipeline(\d+)", n)
            if m and os.path.isdir(os.path.join(verify, n)):
                pipelines.append((int(m.group(1)), os.path.join(verify, n)))
    pipelines.sort()
    old_pipelines = [p for _, p in pipelines[:-keep]] if keep > 0 else [p for _, p in pipelines]
    for p in old_pipelines:
        for sub in sorted(os.listdir(p)):
            runs = os.path.join(p, sub, "runs")
            if os.path.isdir(runs) and not holds_dump(runs):
                out.append((runs, size_of(runs), "old pipeline (newest %d kept whole)" % keep))
    skip = set(old_pipelines) | {p for _, p in pipelines[-keep:]} if keep > 0 else set(old_pipelines)
    for top in sorted(os.listdir(scratch)):
        tp = os.path.join(scratch, top)
        if top in PROTECTED_TOP or top.startswith("callgraph") or os.path.islink(tp):
            continue
        if os.path.isfile(tp):
            if tp.endswith(LOOSE_EXT) and now - os.path.getmtime(tp) > 86400:
                out.append((tp, size_of(tp), "loose raw counters"))
            continue
        stale_top = now - newest_mtime(tp) > days * 86400
        for root, dirs, files in os.walk(tp):
            if any(root == s or root.startswith(s + os.sep) for s in skip):
                dirs[:] = []
                continue
            dirs[:] = [d for d in dirs if not os.path.islink(os.path.join(root, d))]
            run_dir = is_run_dir(files)
            for f in files:
                p = os.path.join(root, f)
                if os.path.islink(p) or f.lower().endswith(DUMP_EXT):
                    continue
                age = now - os.path.getmtime(p)
                if run_dir and stale_top and (f in RUN_FILES or f.endswith(RUN_EXT)):
                    out.append((p, size_of(p), "run output, folder untouched %d+ days" % days))
                elif f.endswith(LOOSE_EXT) and age > 86400:
                    out.append((p, size_of(p), "loose raw counters"))
            if run_dir and stale_top and "home" in dirs:
                h = os.path.join(root, "home")
                if not holds_dump(h):
                    out.append((h, size_of(h), "run settings folder, folder untouched %d+ days" % days))
                dirs.remove("home")
    return out


def pictures(scratch, days):
    """pictures to convert to WebP: [(path, bytes)]"""
    now = time.time()
    out = []
    for root, dirs, files in os.walk(scratch):
        dirs[:] = [d for d in dirs if not os.path.islink(os.path.join(root, d)) and d not in REF_DIRS
                   and not d.startswith("reference")]
        for f in files:
            p = os.path.join(root, f)
            if f.lower().endswith(PICTURE_EXT) and not os.path.islink(p) and now - os.path.getmtime(p) > days * 86400:
                out.append((p, os.path.getsize(p)))
    return out


def rgba(path):
    import subprocess
    r = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-f", "rawvideo", "-pix_fmt", "rgba", "-"],
                       capture_output=True)
    return r.stdout if r.returncode == 0 else None


def to_webp(path, keep_original=False):
    """converts one picture; returns the WebP's size, or None when it stays as it was"""
    import subprocess
    webp = os.path.splitext(path)[0] + ".webp"
    if os.path.exists(webp) and not keep_original:
        return None
    tmp = webp + ".tmp"
    try:
        r = subprocess.run(["cwebp", "-quiet", "-lossless", "-z", "9", "-metadata", "none", path, "-o", tmp],
                           capture_output=True)
        if r.returncode != 0 or not os.path.exists(tmp):
            return None
        a = rgba(path)
        if a is None or a != rgba(tmp) or os.path.getsize(tmp) >= os.path.getsize(path):
            return None
        size = os.path.getsize(tmp)
        if keep_original:
            return size
        st = os.stat(path)
        os.rename(tmp, webp)
        os.utime(webp, ns=(st.st_atime_ns, st.st_mtime_ns))
        os.remove(path)
        return size
    finally:
        if os.path.exists(tmp):
            os.remove(tmp)


def webp_pass(scratch, days, apply, quiet):
    if not (shutil.which("cwebp") and shutil.which("ffmpeg")):
        if not quiet:
            print("  (pictures: cwebp or ffmpeg not on PATH, WebP conversion skipped)")
        return
    pics = pictures(scratch, days)
    total = sum(b for _, b in pics)
    if not pics:
        return
    if not apply:
        import random
        sample = random.Random(1).sample(pics, min(40, len(pics)))
        before = after = 0
        for p, b in sample:
            w = to_webp(p, keep_original=True)
            before += b
            after += w if w is not None else b
        est = total * (1 - after / max(1, before))
        print("  %7.1f GB  %6d picture(s) to lossless WebP: about %.1f GB saved (estimate from %d samples, %.0f%% "
              "smaller)" % (total / 1e9, len(pics), est / 1e9, len(sample), 100 * (1 - after / max(1, before))))
        return
    saved = kept = 0
    for p, b in pics:
        w = to_webp(p)
        if w is None:
            kept += 1
        else:
            saved += b - w
    print("  pictures: %.1f GB saved by lossless WebP, %d left as they were" % (saved / 1e9, kept))


def main():
    args = sys.argv[1:]
    apply = "--apply" in args
    quiet = "--quiet" in args
    webp = "--no-webp" not in args
    keep, days, scratch = 2, 7, None
    i = 0
    while i < len(args):
        if args[i] == "--keep-pipelines":
            keep = int(args[i + 1]); i += 1
        elif args[i] == "--days":
            days = float(args[i + 1]); i += 1
        elif args[i] == "--scratch":
            scratch = os.path.abspath(args[i + 1]); i += 1
        elif args[i] in ("-h", "--help"):
            print(__doc__)
            return
        i += 1
    scratch = scratch or find_scratch()
    if not scratch or not os.path.isdir(scratch) or os.path.basename(scratch) != "replay-coverage":
        sys.exit("scratch folder not found (scratch/replay-coverage above this checkout, or --scratch)")
    items = plan(scratch, keep, days)
    total = sum(b for _, b, _ in items)
    by_reason = {}
    for _, b, r in items:
        n, s = by_reason.get(r, (0, 0))
        by_reason[r] = (n + 1, s + b)
    if not quiet or apply:
        for r, (n, s) in sorted(by_reason.items(), key=lambda x: -x[1][1]):
            print("  %7.1f GB  %6d item(s)  %s" % (s / 1e9, n, r))
        print("%s %.1f GB in %d item(s) under %s" % ("deleted" if apply else "would delete", total / 1e9, len(items),
                                                    scratch))
    if not apply:
        if webp:
            webp_pass(scratch, days, False, quiet)
        if not quiet:
            print("(dry run: --apply deletes and converts)")
        return
    real = os.path.realpath(scratch) + os.sep
    for p, _, _ in items:
        if not os.path.realpath(p).startswith(real):  # (never outside the scratch folder)
            continue
        try:
            shutil.rmtree(p) if os.path.isdir(p) and not os.path.islink(p) else os.remove(p)
        except OSError as error:
            print("  could not delete %s: %s" % (p, error), file=sys.stderr)
    if webp:
        webp_pass(scratch, days, True, quiet)


if __name__ == "__main__":
    main()
