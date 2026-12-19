"""clone_copy(src, dst): a copy that shares the source's disk blocks where the filesystem can (APFS clonefile on
macOS), so the save copy every replay run makes costs no space until the game writes to it. Elsewhere, or when cloning
fails (another volume, a filesystem without clones), it is shutil.copyfile. Either way dst is an independent file."""
import ctypes
import ctypes.util
import os
import shutil
import sys

_clonefile = None
if sys.platform == "darwin":
    try:
        _libc = ctypes.CDLL(ctypes.util.find_library("c"), use_errno=True)
        _clonefile = _libc.clonefile
        _clonefile.argtypes = (ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32)
        _clonefile.restype = ctypes.c_int
    except (OSError, AttributeError):
        _clonefile = None


def clone_copy(src, dst):
    if _clonefile is not None:
        try:
            if os.path.lexists(dst):
                os.remove(dst)
            if _clonefile(os.fsencode(src), os.fsencode(dst), 0) == 0:
                return dst
        except OSError:
            pass
    return shutil.copyfile(src, dst)
