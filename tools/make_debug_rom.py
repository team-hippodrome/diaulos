#!/usr/bin/env python3 -I
"""Makes the debug-flag ROM the debug_* replays run on: the retail USA ROM with one instruction changed.

Usage: tools/make_debug_rom.py [--rom baserom.z64] [--out debug_flag.z64]
       (default --rom: the environment variable ROM; default --out:
        <scratch>/replay-coverage/menus/debugrom/debug_flag.z64, where tools/select_replays.py looks for it)

The 32-bit word at ROM offset 0x65A44, the first instruction of a function (addiu sp, sp, -40 = 0x27BDFFD8 in the
retail ROM), becomes 0x0801EA29, a jump that turns the game's debug flag on (the debug menu and its editors).
Nothing else changes; the header checksum is left as it is, so the port needs PORT_ANY_ROM=1 to accept the result.
The ROM must be the big-endian .z64 USA release (MD5 1561c75d11cedf356a8ddb1a4a5f9d5d); any other is refused.
The output is a ROM image: like every ROM it is never committed.
"""
import hashlib
import os
import sys

RETAIL_MD5 = "1561c75d11cedf356a8ddb1a4a5f9d5d"
OFFSET = 0x65A44
ORIGINAL = bytes.fromhex("27BDFFD8")
PATCHED = bytes.fromhex("0801EA29")


def default_out():
    d = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    for _ in range(6):
        if os.path.isdir(os.path.join(d, "scratch")):
            return os.path.join(d, "scratch", "replay-coverage", "menus", "debugrom", "debug_flag.z64")
        d = os.path.dirname(d)
    return None


def main():
    args = sys.argv[1:]
    if "-h" in args or "--help" in args:
        print(__doc__)
        return
    rom = os.environ.get("ROM") or os.environ.get("PORT_ROM")
    out = default_out()
    i = 0
    while i < len(args):
        if args[i] == "--rom":
            rom = args[i + 1]; i += 1
        elif args[i] == "--out":
            out = args[i + 1]; i += 1
        i += 1
    if not rom or not os.path.exists(rom):
        sys.exit("ROM not found: %s (--rom, or the environment variable ROM)" % rom)
    if not out:
        sys.exit("no scratch folder found above this checkout: give --out")
    data = bytearray(open(rom, "rb").read())
    md5 = hashlib.md5(data).hexdigest()
    if md5 != RETAIL_MD5:
        sys.exit("not the retail USA .z64 ROM (MD5 %s, expected %s)" % (md5, RETAIL_MD5))
    if data[OFFSET:OFFSET + 4] != ORIGINAL:
        sys.exit("unexpected word at 0x%X: %s" % (OFFSET, data[OFFSET:OFFSET + 4].hex()))
    data[OFFSET:OFFSET + 4] = PATCHED
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    open(out, "wb").write(data)
    print("%s (MD5 %s): run with PORT_ANY_ROM=1" % (out, hashlib.md5(data).hexdigest()))


if __name__ == "__main__":
    main()
