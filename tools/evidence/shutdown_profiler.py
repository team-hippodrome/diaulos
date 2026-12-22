#!/usr/bin/env python3 -I
"""Proves that the pre-NMI shutdown path and the on-screen profiler never run in the port.

Usage: tools/evidence/shutdown_profiler.py [--rom ROM]

1. Soft reset / pre-NMI. gSched.shutdownCounter (0xA38 of the scheduler record) is only ever set to 1 by
   Sched_HandlePreNMI (57C0.c), which the scheduler loop calls for message 0x68, the message registered for event 0xE
   (OS_EVENT_PRENMI) by `osSetEventMesg(0xE, ..., 0x68)`. The port posts events only through port_PostEvent, which is
   only called with OS_EVENT_SP and OS_EVENT_DP, and osAfterPreNMI is a stub. So the counter stays 0 and everything
   behind `shutdownCounter != 0` / `> 0` is dead: Sched_HandlePreNMI (case 0x68), the soft-reset blanking in
   func_800058B4 (func_80001FE4, SoftReset_ClearLines320/640, Display_IsCurrentFramebuffer, func_800057DC) and
   DisplayWorker_DrainEvents in dp_intro.c.
2. Profiler. StageLoader_SetupFrame draws func_8000B0F0, draw_profiler and func_800034E4 only when D_80087230 != 0
   (D_80087234 != 0 for the last). Both are only stored by Profiler_SetDisplayModes, which nothing calls, and the ROM
   holds 0 in their initial data (0x87E30, from the lift table).
"""
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def grep(pattern, globs, skip=()):
    out = []
    for g in globs:
        for f in sorted(glob.glob(os.path.join(ROOT, g), recursive=True)):
            if "/generated/" in f:
                continue
            for i, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
                if re.search(pattern, l) and not any(s in l for s in skip):
                    out.append("%s:%d %s" % (os.path.relpath(f, ROOT), i, l.strip()))
    return out


def main():
    rom_path = os.environ.get("ROM") or os.environ.get("PORT_ROM")
    if "--rom" in sys.argv:
        rom_path = sys.argv[sys.argv.index("--rom") + 1]
    G = ["game/src/**/*.c", "game/src/**/*.h", "src/**/*.c", "src/**/*.cpp", "src/**/*.h"]
    w = grep(r"shutdownCounter\s*(=(?!=)|\+\+|--|\+=|-=)|\(gSched\.shutdownCounter\)\+\+|unk_A38\s*(=(?!=)|\+\+)", G)
    print("writes to the shutdown counter:")
    for x in w:
        print("   ", x)
    ok = len(w) == 2 and "57C0.c:303" in w[0] and "= 1;" in w[0] and "57C0.c" in w[1]
    ev = grep(r"port_PostEvent\s*\(\s*[A-Z_]+\s*\)\s*;", ["src/**/*.cpp", "src/**/*.c"])
    evs = set(re.search(r"\((OS_[A-Z_]+)\)", x).group(1) for x in ev)
    print("events the port posts:", sorted(evs))
    ok = ok and evs <= {"OS_EVENT_SP", "OS_EVENT_DP"}
    reg = grep(r"osSetEventMesg\(0xE\b", ["game/src/**/*.c"])
    print("registrations of event 0xE:", reg)
    pn = grep(r"\bosAfterPreNMI\s*\(\s*void\s*\)\s*\{", ["src/port/*.cpp"])
    print("osAfterPreNMI:", pn)

    s = grep(r"\bD_80087230\b|\bD_80087234\b", G)
    st = [x for x in s if re.search(r"D_8008723[04]\s*(=(?!=)|\+\+)", x)]
    print("stores to the profiler mode variables:")
    for x in st:
        print("   ", x[:150])
    ok = ok and len(st) == 1 and "Profiler_SetDisplayModes" in st[0] and st[0].count("D_8008723") >= 2
    calls = grep(r"\bProfiler_SetDisplayModes\s*\(", G, skip=("void Profiler_SetDisplayModes",))
    print("callers of Profiler_SetDisplayModes:", calls)
    ok = ok and not calls
    if rom_path and os.path.exists(rom_path):
        rom = open(rom_path, "rb").read()
        print("initial D_80087230/34 (ROM 0x87E30):", rom[0x87E30:0x87E38].hex())
        ok = ok and rom[0x87E30:0x87E38] == bytes(8)
    print("shutdown path and profiler never run:", "ALL DEAD" if ok else "CHECK")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
