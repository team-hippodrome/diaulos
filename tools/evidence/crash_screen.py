#!/usr/bin/env python3 -I
"""Proves that the crash screen (src/9E00.c: crash_screen_draw and everything it calls) can never run in the port.

Usage: tools/evidence/crash_screen.py

crash_screen_thread_entry waits in a loop on one message queue, D_800D0F60, which it registers for the two events
OS_EVENT_CPU_BREAK (10) and OS_EVENT_FAULT (12), and leaves the loop (to crash_screen_draw) only when
crash_screen_get_faulted_thread finds a thread after a message. A message reaches the queue only by
  - osSendMesg / osJamMesg on D_800D0F60 (the script lists every use of the queue: only 9E00.c's own create / recv), or
  - port_PostEvent(event) (src/port/os_thread.cpp), which posts to the queue registered for that event. The script lists
    every call: only OS_EVENT_SP and OS_EVENT_DP (src/port/os_devices.cpp).
A real CPU fault is not an event in the port: the host's signal handlers (src/port/**) print a crash line and exit.
"""
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def files(*pats):
    out = []
    for p in pats:
        out += glob.glob(os.path.join(ROOT, p), recursive=True)
    return sorted(f for f in out if "/generated/" not in f)


def main():
    queue_uses = []
    for f in files("game/src/**/*.c", "src/**/*.c", "src/**/*.cpp"):
        for i, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
            if re.search(r"\bD_800D0F60\b", l):
                queue_uses.append("%s:%d %s" % (os.path.relpath(f, ROOT), i, l.strip()))
    print("uses of the crash screen's queue D_800D0F60:")
    for u in queue_uses:
        print("   ", u)
    bad_q = [u for u in queue_uses if re.search(r"osSendMesg|osJamMesg|PostMesg", u)]
    events = []
    posts = []
    for f in files("src/**/*.c", "src/**/*.cpp"):
        for i, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
            m = re.search(r"\bport_PostEvent\s*\(\s*([A-Za-z_0-9]+)\s*\)\s*;", l)
            if m:
                events.append(m.group(1))
                posts.append("%s:%d %s" % (os.path.relpath(f, ROOT), i, l.strip()))
            if re.search(r"__osEventStateTab", l) and "os_thread.cpp" not in f:
                posts.append("OTHER USE %s:%d" % (os.path.relpath(f, ROOT), i))
    print("port_PostEvent calls:")
    for p in posts:
        print("   ", p)
    ok = not bad_q and set(events) <= {"OS_EVENT_SP", "OS_EVENT_DP"} and not any(p.startswith("OTHER") for p in posts)
    print("no message can reach the crash screen's queue; crash_screen_draw and co. are dead:", "ALL DEAD" if ok else "CHECK")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
