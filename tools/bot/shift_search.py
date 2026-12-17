#!/usr/bin/env python3
"""Round-by-round search for a Champion run that 1P (one human, policy champ_one) wins.

The select screen's tap clock shift (BOT_SHIFTS, entry n = the die before game n+1) changes when the die is thrown and so
the rolled game. For round n the search runs the bot with each shift in --cands (a batch of --jobs at a time), stops it when
game n+1 loads and reads 1P's tokens there: a shift whose round 1P won (more tokens than before) is kept, and the search
goes on with the next round, until 1P holds the goal. Depth first: a round with no winning shift backs up one round.

  python3 tools/bot/shift_search.py --prefix OUT/port.rec --bin build/diaulos --rom ROM --rng 5 --work DIR [--jobs 4]
        [--cands 0-59] [--goal 7] [--start 0,21 --tokens 4] [--env KEY=VALUE ...]

Prints the shift list found (use it as BOT_SHIFTS=... BOT_PLAYALL=1 BOT_NOSTOP=1 with policy champ_one)."""
import argparse, json, os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
PAT = r"game (\d+) is (\w+) die rule (\d+) coins (\d+) tokens \[(\d+), (\d+), (\d+), (\d+)\]"


def trial(a, shifts, stop, tag):
    out = os.path.join(a.work, tag)
    env = dict(os.environ, BOT_SHIFTS=",".join(map(str, shifts)), BOT_PLAYALL="1", BOT_STOPGAME=str(stop), BOT_NOSTOP="1",
               PORT_HIDDEN_WINDOW="1")
    cmd = [sys.executable, os.path.join(HERE, "bot.py"), "--prefix", a.prefix, "--policy", "champ_one", "--out", out, "--bin", a.bin,
           "--rom", a.rom, "--env", "PORT_PADS=1", "--env", "PORT_XCHECK_RNG=%d" % a.rng, "--max-frames", str(a.max_frames)]
    for kv in a.env:
        cmd += ["--env", kv]
    subprocess.run(["nice"] + cmd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    notes = []
    try:
        for line in open(os.path.join(out, "states.jsonl"), errors="replace"):
            if '"note"' in line:
                notes.append(json.loads(line).get("action", {}).get("note") or "")
    except OSError:
        pass
    shutil.rmtree(out, ignore_errors=True)   # only the shift list matters; the final run is made again
    m = [x for x in (re.match(PAT, y) for y in notes) if x]
    if not m:
        return None
    if a.greedy:   # next game, all four players' tokens
        return (m[-1].group(2), [int(m[-1].group(i)) for i in range(5, 9)], int(m[-1].group(4)))
    return (m[-1].group(2), int(m[-1].group(5)), int(m[-1].group(4))) if m else None   # next game, 1P tokens, its coins


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--prefix", required=True)
    ap.add_argument("--bin", required=True)
    ap.add_argument("--rom", required=True)
    ap.add_argument("--rng", type=int, required=True)
    ap.add_argument("--work", required=True)
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--cands", default="0-59")
    ap.add_argument("--goal", type=int, default=7)
    ap.add_argument("--start", default="", help="shifts already chosen (comma list)")
    ap.add_argument("--tokens", type=int, default=0, help="1P's tokens after the --start rounds")
    ap.add_argument("--max-rounds", type=int, default=8)
    ap.add_argument("--max-frames", type=int, default=45000)
    ap.add_argument("--env", action="append", default=[])
    ap.add_argument("--greedy", action="store_true", help="1P need not win every round: keep the shift of each round that leaves "
                    "1P furthest ahead of the best COM (1P's tokens minus theirs), no backtracking")
    a = ap.parse_args()
    a.prefix = os.path.abspath(a.prefix)
    os.makedirs(a.work, exist_ok=True)
    lo, hi = (int(x) for x in a.cands.split("-"))
    cands = list(range(lo, hi + 1))

    def greedy():
        shifts = [int(x) for x in a.start.split(",") if x]
        while len(shifts) < a.max_rounds:
            n = len(shifts) + 1
            best = None
            with ThreadPoolExecutor(a.jobs) as ex:
                futs = [(c, ex.submit(trial, a, shifts + [c], n + 1, "n%d_c%d" % (n, c))) for c in cands]
                for c, fut in futs:
                    res = fut.result()
                    if not res:
                        continue
                    game, tok, coins = res
                    score = tok[0] - max(tok[1:])
                    print("round %d shift %d: tokens %s (next game %s) score %d" % (n, c, tok, game, score), flush=True)
                    if tok[0] >= a.goal:
                        return shifts + [c]
                    if best is None or score > best[0]:
                        best = (score, c)
            if best is None:
                return None
            shifts.append(best[1])
            print("round %d: keep shift %d, SHIFTS so far %s" % (n, best[1], shifts), flush=True)
        return None

    def search(shifts, prev):
        n = len(shifts) + 1   # choosing the shift of round n
        if n > a.max_rounds:
            return None
        with ThreadPoolExecutor(a.jobs) as ex:
            for i in range(0, len(cands), a.jobs):
                batch = cands[i:i + a.jobs]
                futs = [(c, ex.submit(trial, a, shifts + [c], n + 1, "n%d_c%d" % (n, c))) for c in batch]
                for c, fut in futs:
                    res = fut.result()
                    if not res:
                        continue
                    game, tok, coins = res
                    print("round %d shift %d: 1P %d -> %d (next game %s)" % (n, c, prev, tok, game), flush=True)
                    if tok >= a.goal:
                        return shifts + [c]
                    if tok > prev:
                        r = search(shifts + [c], tok)
                        if r:
                            return r
        return None

    start = [int(x) for x in a.start.split(",") if x]
    r = greedy() if a.greedy else search(start, a.tokens)
    print("SHIFTS=%s" % (",".join(map(str, r)) if r else "none"))


main()
