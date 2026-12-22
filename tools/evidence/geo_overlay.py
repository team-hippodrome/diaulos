#!/usr/bin/env python3 -I
"""Proves that a camera node's fade / rotating-quad overlay (GeoOverlay_DrawFadeQuad, GeoOverlay_DrawRotatingQuad and
what they call) can never be drawn.

Usage: tools/evidence/geo_overlay.py

GeoOverlay_Draw (39C70.c) draws the overlay only when the camera node's overlay mode (S1_unk_D_86002F34_00C_0CC.unk_00,
at +0xCC of the camera) is not 0: modes 1..3 are the fade quad, anything else the rotating quad. The mode is only
written by GeoCamera_SetBackground (38A00.c); with a duration below 2 it stores 0 for mode 2 or 4 and 1 otherwise, and
with a duration of 2 or more it stores the mode. The script lists every call of GeoCamera_SetBackground and every write
of the overlay fields in game/src: one call, GeoNode_CreateCamera's (2, 0, ...): duration 0, mode 2, so the mode is
stored as 0 whenever a camera node is created (and every camera node is created there: the geo layout command
func_8003FEB8 and the fragments go through GeoNode_CreateCamera). Nothing else names the +0xCC field.
"""
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def grep(pat):
    out = []
    for f in sorted(glob.glob(os.path.join(ROOT, "game/src/**/*.[ch]"), recursive=True)):
        for i, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
            if re.search(pat, l):
                out.append("%s:%d %s" % (os.path.relpath(f, ROOT), i, l.strip()))
    return out


def main():
    calls = [x for x in grep(r"\bGeoCamera_SetBackground\s*\(") if not re.search(r"(void|extern)\s+.*GeoCamera_SetBackground|\) ;?$|\{$", x)]
    print("calls of GeoCamera_SetBackground:", calls)
    cams = [x for x in grep(r"\bGeoNode_CreateCamera\s*\(") if "S1_unk_D_86002F34_00C *GeoNode_CreateCamera" not in x]
    print("camera node creation sites:", cams)
    writes = [x for x in grep(r"unk_CC\b") if not x.startswith("game/src/fragments/pokemon_lab")]
    print("uses of the +0xCC field outside the Lab's own struct:")
    for w in writes:
        print("   ", w)
    allocs = [x for x in grep(r"sizeof\(S1_unk_D_86002F34_00C\)")]
    print("camera allocations:", allocs)
    ok = len(calls) == 1 and "GeoCamera_SetBackground(node, 2, 0, 0, 0, 0)" in calls[0] and len(allocs) == 1
    ok = ok and all(w.startswith(("game/src/38A00.c", "game/src/39C70.c", "game/include")) for w in writes)
    print("overlay mode is always 0; fade and rotating quads never drawn:", "ALL DEAD" if ok else "CHECK")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
