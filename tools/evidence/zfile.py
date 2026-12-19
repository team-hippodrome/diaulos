"""Compressed run files. A run's coverage.json, calls.txt and seq.txt are 2-4 GB a pipeline as plain text and shrink to
about a tenth compressed. They are written as zstd (<name>.zst) where Python has it (3.14+, compression.zstd), else as
gzip (<name>.gz). Readers take the plain name and find whichever form is there, so old runs keep working.
"""
import gzip, json, os, shutil

try:
    from compression import zstd
except ImportError:
    zstd = None

EXTS = (".zst", ".gz")
WRITE_EXT = ".zst" if zstd else ".gz"
ZSTD_LEVEL = 3  # (level 19 is only ~1.5x smaller again and many times slower)


def find(path):
    """the existing form of path: path itself, path.zst or path.gz; None if there is none"""
    for p in (path,) + tuple(path + e for e in EXTS):
        if os.path.exists(p):
            return p
    return None


def exists(path):
    return find(path) is not None


def _open(p, mode, errors=None, kind=None):
    """kind: the format by extension (".zst", ".gz" or ""); taken from p when not given"""
    kind = kind if kind is not None else next((e for e in EXTS if p.endswith(e)), "")
    if kind == ".zst":
        if zstd is None:
            raise OSError("%s: zstd needs Python 3.14+ (compression.zstd)" % p)
        if "w" in mode:
            return zstd.open(p, mode, level=ZSTD_LEVEL, errors=errors)
        return zstd.open(p, mode, errors=errors)
    if kind == ".gz":
        return gzip.open(p, mode, compresslevel=6, errors=errors) if "w" in mode else gzip.open(p, mode, errors=errors)
    return open(p, mode, errors=errors)


def open_text(path, errors=None):
    """opens path (or its compressed form) for reading text; FileNotFoundError if neither is there"""
    p = find(path)
    if p is None:
        raise FileNotFoundError(path)
    return _open(p, "rt", errors=errors)


def load_json(path):
    with open_text(path) as f:
        return json.load(f)


def dump_json(obj, path):
    """writes obj compressed to path + WRITE_EXT (through a temporary name) and removes any other form of path"""
    dst = path + WRITE_EXT
    tmp = dst + ".tmp"
    with _open(tmp, "wt", kind=WRITE_EXT) as f:
        json.dump(obj, f)
    os.replace(tmp, dst)
    for p in (path,) + EXTS:
        q = p if p == path else path + p
        if q != dst and os.path.exists(q):
            os.remove(q)
    return dst


def compress_file(path):
    """compresses the plain file path to path + WRITE_EXT and removes the plain file; returns the new path
    (or None if path does not exist)"""
    if not os.path.exists(path):
        return None
    dst = path + WRITE_EXT
    tmp = dst + ".tmp"
    with open(path, "rb") as src, _open(tmp, "wb", kind=WRITE_EXT) as out:
        shutil.copyfileobj(src, out, 1 << 20)
    os.replace(tmp, dst)
    os.remove(path)
    return dst
