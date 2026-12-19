#!/usr/bin/env python3 -I
"""Turns identical files into APFS clones, so identical copies share their disk blocks (macOS only).

Usage: tools/dedup_clones.py [ROOT ...] [--apply] [--min-size BYTES] [--top N]
       (default ROOT: the folder holding this checkout, e.g. ~/Projects/Pokemon; --min-size default 64 KiB)

Nothing is deleted and no file's contents change: every path stays, with its data, permissions, owner and times.
Each copy of a group of byte-identical files is replaced by a clone of the group's first file, which shares that
file's blocks until one of them is written; a write gives the written file its own blocks again (copy on write),
so the files stay independent. Without --apply it only reports what cloning would get back.

Which files: regular files of at least --min-size bytes on the same volume, compared by size, then a hash of the
first 64 KiB, then a hash of everything. Files with other hard links, symbolic links, files already sharing the
group's blocks (an earlier clone), and files that change while the tool runs (size or time differs from the scan)
are left alone. Folders named .Trash and the system's own folders are not entered.

How a copy is replaced: clonefile() of the first file to a temporary name next to the copy, the copy's mode, flags
and times put on it, then an atomic rename over the copy. A failure leaves the copy as it was.
"""
import collections
import ctypes
import ctypes.util
import fcntl
import hashlib
import os
import struct
import sys

F_LOG2PHYS = 49
SKIP_DIRS = {".Trash", ".Spotlight-V100", ".fseventsd", ".DocumentRevisions-V100"}

_libc = ctypes.CDLL(ctypes.util.find_library("c"), use_errno=True)
_clonefile = _libc.clonefile
_clonefile.argtypes = (ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32)
_clonefile.restype = ctypes.c_int


def phys(path):
    """the device offset of the file's first block (clones of one file share it), or None"""
    try:
        fd = os.open(path, os.O_RDONLY)
    except OSError:
        return None
    try:
        return struct.unpack("<Iqq", fcntl.fcntl(fd, F_LOG2PHYS, bytes(20)))[2]
    except OSError:
        return None
    finally:
        os.close(fd)


def digest(path, limit=None):
    h = hashlib.blake2b(digest_size=20)
    with open(path, "rb") as f:
        if limit:
            h.update(f.read(limit))
        else:
            for block in iter(lambda: f.read(1 << 20), b""):
                h.update(block)
    return h.digest()


def scan(roots, min_size):
    by_size = collections.defaultdict(list)
    for root in roots:
        dev = os.stat(root).st_dev
        for d, dirs, files in os.walk(root):
            dirs[:] = [x for x in dirs if x not in SKIP_DIRS and not os.path.islink(os.path.join(d, x))]
            for f in files:
                p = os.path.join(d, f)
                try:
                    st = os.lstat(p)
                except OSError:
                    continue
                if (st.st_size >= min_size and st.st_dev == dev and st.st_nlink == 1
                        and (st.st_mode & 0o170000) == 0o100000):
                    by_size[(st.st_dev, st.st_size)].append((p, st))
    groups = []
    for (_, size), items in by_size.items():
        if len(items) < 2:
            continue
        head = collections.defaultdict(list)
        for p, st in items:
            try:
                head[digest(p, 65536)].append((p, st))
            except OSError:
                pass
        for cand in head.values():
            if len(cand) < 2:
                continue
            full = collections.defaultdict(list)
            for p, st in cand:
                try:
                    full[digest(p) if size > 65536 else b""].append((p, st))
                except OSError:
                    pass
            groups += [(size, g) for g in full.values() if len(g) > 1]
    return groups


def clone_over(src, dst, st):
    tmp = os.path.join(os.path.dirname(dst), ".clone-%d-%s" % (os.getpid(), os.path.basename(dst)))
    if _clonefile(os.fsencode(src), os.fsencode(tmp), 0) != 0:
        raise OSError(ctypes.get_errno(), "clonefile failed")
    try:
        os.chmod(tmp, st.st_mode & 0o7777)
        try:
            os.chown(tmp, st.st_uid, st.st_gid)
        except PermissionError:
            pass
        os.utime(tmp, ns=(st.st_atime_ns, st.st_mtime_ns))
        if getattr(st, "st_flags", 0):
            os.chflags(tmp, st.st_flags)
        now = os.lstat(dst)  # (changed since the scan: leave it)
        if now.st_size != st.st_size or now.st_mtime_ns != st.st_mtime_ns or now.st_nlink != 1:
            raise OSError("changed while running")
        os.rename(tmp, dst)
    finally:
        if os.path.lexists(tmp):
            os.remove(tmp)


def main():
    args = sys.argv[1:]
    if "-h" in args or "--help" in args:
        print(__doc__)
        return
    if sys.platform != "darwin":
        sys.exit("APFS clones: macOS only")
    apply = "--apply" in args
    min_size, top, roots = 65536, 15, []
    i = 0
    while i < len(args):
        if args[i] == "--min-size":
            min_size = int(args[i + 1]); i += 1
        elif args[i] == "--top":
            top = int(args[i + 1]); i += 1
        elif not args[i].startswith("--"):
            roots.append(os.path.abspath(args[i]))
        i += 1
    if not roots:
        checkout = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        roots = [os.path.dirname(checkout) if os.path.basename(os.path.dirname(checkout)) != "worktrees"
                 else os.path.dirname(os.path.dirname(checkout))]
    groups = scan(roots, min_size)
    todo, already, where = [], 0, collections.Counter()
    for size, g in groups:
        g.sort(key=lambda x: x[0])
        src = g[0][0]
        src_phys = phys(src)
        for p, st in g[1:]:
            if src_phys is not None and phys(p) == src_phys:
                already += size
                continue
            todo.append((size, src, p, st))
            rel = os.path.relpath(p, roots[0]).split(os.sep)
            where[rel[0] if len(rel) > 1 else "."] += size
    total = sum(t[0] for t in todo)
    print("roots: %s" % ", ".join(roots))
    print("%d groups of identical files; already shared as clones: %.1f GB" % (len(groups), already / 1e9))
    print("%s %.1f GB by cloning %d file(s):" % ("getting back" if apply else "would get back", total / 1e9, len(todo)))
    for k, v in where.most_common(top):
        print("  %7.2f GB  %s" % (v / 1e9, k))
    if not apply:
        print("(dry run: --apply clones)")
        return
    done = failed = 0
    for size, src, p, st in todo:
        try:
            clone_over(src, p, st)
            done += size
        except OSError as error:
            failed += 1
            if failed <= 10:
                print("  left as is: %s (%s)" % (p, error), file=sys.stderr)
    print("cloned %.1f GB; %d file(s) left as they were" % (done / 1e9, failed))


if __name__ == "__main__":
    main()
