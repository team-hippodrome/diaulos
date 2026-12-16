"""ROM loading for the scan scripts: path from the first --rom argument is not used; set ROM or PORT_ROM."""
import os, sys


def load_rom():
    path = os.environ.get("ROM") or os.environ.get("PORT_ROM")
    if not path:
        sys.exit("set ROM (or PORT_ROM) to the US Pokemon Stadium 2 baserom.z64")
    with open(path, "rb") as f:
        return f.read()
