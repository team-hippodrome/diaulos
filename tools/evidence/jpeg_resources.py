#!/usr/bin/env python3 -I
"""Proves that the 'PRESJPEG' branch of Fragment_LoadResourceFromRomRange (func_80041130) never runs.

Usage: tools/evidence/jpeg_resources.py [--rom ROM]

Fragment_LoadResourceFromRomRange (41B60.c) reads a raw ROM file and takes the JPEG branch only when the file starts
with "PRESJPEG". Its only callers are func_800413E8 <- func_80041430 (an archive file loader), and func_80041430 is only
called in 41B60.c with the archives D_80126F18, D_80126F24, D_80126F1C's nested archives, D_80126F20 and D_80126F28.

The script scans the ROM for archives (S1_BinArchive: header with the file count at +0xC, a 0x10-byte entry per file
starting at +0x10) whose entries begin with "PRESJPEG": exactly two, 0x1E70000 (48 files) and 0x2230000 (59 files),
which cover every "PRESJPEG" in the ROM. It maps them through the ROM archive table at 0x437620 (func_800356CC) to the
archive numbers 8 and 13. Archives 8 and 13 are also opened by the resource manager (4CC20.c), which never calls the loaders above (each of
Fragment_LoadResourceFromRomRange and func_800413E8 has one caller, and func_80041430 is listed by the script).
Archive 8 is opened for the loaders only in func_80041F14 (D_80126F28; PokeIcon_InitResourceArchives sets it to 0),
which nothing calls, and D_80126F28 is read only in func_80041A18, the handler of message kind 8, a kind that is only
set in func_8004239C (also uncalled; see the dead file target of 41B60.c).
"""
import glob, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def grep(pattern, glob_pat):
    out = []
    for f in sorted(glob.glob(os.path.join(ROOT, glob_pat), recursive=True)):
        for i, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
            if re.search(pattern, l):
                out.append("%s:%d %s" % (os.path.relpath(f, ROOT), i, l.strip()))
    return out


def main():
    rom_path = os.environ.get("ROM") or os.environ.get("PORT_ROM")
    if "--rom" in sys.argv:
        rom_path = sys.argv[sys.argv.index("--rom") + 1]
    rom = open(rom_path, "rb").read()
    tgs = {m.start() for m in re.finditer(b"PRESJPEG", rom)}
    arcs = {}
    for a in range(0, len(rom) - 0x20, 0x10):
        n = struct.unpack(">I", rom[a + 0xC:a + 0x10])[0]
        if not 1 <= n < 3000:
            continue
        ts = struct.unpack(">I", rom[a + 8:a + 12])[0]
        if ts < 0x20 or ts > 0x1000000 or a + ts > len(rom) or a + 0x10 + 16 * n > len(rom):
            continue
        o0 = struct.unpack(">I", rom[a + 0x10:a + 0x14])[0]
        if o0 != 0x10 + 16 * n and o0 != ((0x10 + 16 * n + 0xF) & ~0xF):
            continue
        hit = sum(1 for i in range(n) if a + struct.unpack(">I", rom[a + 0x10 + 16 * i:a + 0x14 + 16 * i])[0] in tgs)
        if hit:
            arcs[a] = (n, hit)
    table = [struct.unpack(">I", rom[0x437620 + 4 * i:0x437624 + 4 * i])[0] for i in range(19)]
    idx = {a: table.index(a) for a in arcs if a in table}
    print("'PRESJPEG' in the ROM:", len(tgs), "; archives holding them (start: files, JPEG files):", {hex(a): v for a, v in arcs.items()})
    print("archive numbers (ROM table 0x437620):", {hex(a): i for a, i in idx.items()})
    ok = sum(v[1] for v in arcs.values()) == len(tgs) and sorted(idx.values()) == [8, 13] and len(idx) == len(arcs)

    callers = grep(r"\bfunc_80041430\s*\(", "game/src/**/*.c")
    callers = [c for c in callers if "void *func_80041430" not in c]
    print("func_80041430 callers:")
    for c in callers:
        print("   ", c)
    ok = ok and all(c.startswith("game/src/41B60.c") for c in callers) and len(callers) == 5
    opens8 = grep(r"func_800356CC\((8|0x8)\)", "game/src/**/*.c")
    print("archive 8 opened at:", opens8)
    ok = ok and len([o for o in opens8 if "41B60.c" in o]) == 1 and "D_80126F28 = BinArchive_Open" in opens8[0] if opens8 else False
    print("archive 13 opened at:", grep(r"ResourceManager_Open\((13|0xD)", "game/src/**/*.c"))
    print("callers of func_80041F14:", [g for g in grep(r"\bfunc_80041F14\b", "game/**/*.[ch]") if "void func_80041F14" not in g])
    ok = ok and not [g for g in grep(r"\bfunc_80041F14\s*\(", "game/src/**/*.c") if "void func_80041F14" not in g]
    print("sites that make a message of kind 8 / call func_8004239C:")
    k8 = grep(r"kind\s*=\s*8\b", "game/src/41B60.c") + [g for g in grep(r"\bfunc_8004239C\s*\(", "game/src/**/*.c") if "s32 func_8004239C" not in g]
    for g in k8:
        print("   ", g)
    ok = ok and len(k8) == 1 and k8[0].startswith("game/src/41B60.c:828")
    ok = ok and len(grep(r"\bfunc_800413E8\s*\(", "game/src/**/*.c")) == 2 and len(grep(r"Fragment_LoadResourceFromRomRange\s*\(", "game/src/**/*.c")) == 2
    print("PRESJPEG branch / func_80041A18 never run:", "ALL DEAD" if ok else "CHECK")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
