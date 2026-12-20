#!/usr/bin/env python3 -I
"""Summarizes how a Showdown replay played in the port: the [steer] lines of a port log (src/port/replay_steer.c)
against the steering file the converter wrote.

Usage: tools/showdown_replay/steer_report.py <port.log> <save>.mobile.steer [-o report.md]
"""
import argparse
import re
import sys


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("steer")
    ap.add_argument("-o", "--out")
    a = ap.parse_args()
    actions = {}
    for line in open(a.steer, encoding="utf-8"):
        m = re.match(r"A (\d+) (\d) .*# turn (\d+) (p\d) (.*)", line)
        if m:
            actions[(int(m.group(1)), int(m.group(2)))] = (int(m.group(3)), m.group(4), m.group(5).strip())
    phases = {}
    loaded = None
    for line in open(a.log, encoding="utf-8", errors="replace"):
        if "[steer]" not in line:
            continue
        line = line.strip()
        if "actions (seed" in line:
            loaded = line
            continue
        m = re.match(r"\[steer\] phase (\d+)", line)
        if m:
            phases.setdefault(int(m.group(1)), []).append(line.split(": ", 1)[1] if ": " in line else line)
    played = max(phases) if phases else -1
    damage = [l for ls in phases.values() for l in ls if "damage roll" in l]
    nudged = [(p, l) for p, ls in phases.items() for l in ls if "nudged" in l]
    mismatch = [(p, l) for p, ls in phases.items() for l in ls if "MISMATCH" in l]
    steered = sum(1 for ls in phases.values() for l in ls if "(steered)" in l and "damage" not in l)
    out = []
    out.append("# Showdown replay in Mobile Stadium: steering report\n")
    out.append("- steering file: %s" % (loaded or "NOT LOADED"))
    out.append("- last command phase reached: %d" % played)
    out.append("- damaging hits matched to the log's HP percentage with one of the game's own rolls: %d" % len(damage))
    out.append("- hits whose damage had to be set (no roll of 217-255 gives the logged percentage): %d" % len(nudged))
    out.append("- outcomes the steering changed (where the game's own roll went the other way): %d" % steered)
    out.append("- mismatches (the game's state disagreed with the log): %d\n" % len(mismatch))
    for title, rows in (("Mismatches", mismatch), ("Nudged damage", nudged)):
        if rows:
            out.append("## %s\n" % title)
            for p, l in rows:
                out.append("- phase %d: %s" % (p, l))
            out.append("")
    out.append("## Phase by phase\n")
    for p in sorted(phases):
        out.append("- phase %d" % p)
        for l in phases[p]:
            out.append("  - %s" % l)
    text = "\n".join(out) + "\n"
    if a.out:
        open(a.out, "w", encoding="utf-8").write(text)
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
