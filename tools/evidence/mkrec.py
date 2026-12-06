#!/usr/bin/env python3 -I
"""An input recording from timed presses, for routes written from a screen's input code (each press held 8
frames, pad 1). The header carries the same switches tools/screen_diff/run.py writes (game audio, load waits, paced
logo hold, Transfer Pak timing), so the recording replays like the stored ones in replays/:
  tools/evidence/mkrec.py out.rec "1720 A" "1900 DOWN" ... [--end FRAME]
Buttons: A B Z START UP DOWN LEFT RIGHT L R CUP CDOWN CLEFT CRIGHT. "# end" is the last release unless --end is given
(the run stops there: tools/evidence/run.py --frames defaults to it).
"""
import sys

B = {"A": 0x8000, "B": 0x4000, "Z": 0x2000, "START": 0x1000, "UP": 0x0800, "DOWN": 0x0400, "LEFT": 0x0200,
     "RIGHT": 0x0100, "L": 0x0020, "R": 0x0010, "CUP": 0x0008, "CDOWN": 0x0004, "CLEFT": 0x0002, "CRIGHT": 0x0001}
z = " 0 0 0 0 0 0 0 0 0"


def main():
    args = sys.argv[1:]
    if len(args) < 1:
        print(__doc__)
        sys.exit(1)
    end = None
    if "--end" in args:
        i = args.index("--end")
        end = int(args[i + 1])
        del args[i:i + 2]
    out = ["# pokestadium input recording v1: frame, then button stick_x stick_y for pads 1-4", "# game audio",
           "# load waits", "# paced logo hold", "# tpak timing", "0 0 0 0" + z]
    last = 0
    for x in args[1:]:
        f, b = x.split()
        f = int(f)
        out += ["%d %d 0 0%s" % (f, B[b], z), "%d 0 0 0%s" % (f + 8, z)]
        last = f + 8
    out.append("# end %d" % (end if end is not None else last))
    open(args[0], "w").write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
