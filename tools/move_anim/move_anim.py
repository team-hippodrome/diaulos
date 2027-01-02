#!/usr/bin/env python3 -I
"""Move-animation tests: plays moves in a Free Battle on the port and on ares and compares their animations.

Usage:
  tools/move_anim/move_anim.py list [TYPE ...]                      the moves (id, name, type), all or of these types
  tools/move_anim/move_anim.py routes <out dir> <move> [<move> ...]  write the battle routes only
  tools/move_anim/move_anim.py run <out dir> <move|TYPE> [...] [--ares-only | --port-only] [--jobs N] [--seed S]
                                                                    play them and score port against ares

<move> is a move id (1-251) or name (FLAMETHROWER, flamethrower; tools/move_anim/moves.tsv, Gold/Silver ids, which
Stadium 2 uses); a TYPE (FIRE, NORMAL, ...) stands for all moves of that type.

How it works: tools/screen_diff/routes/free_battle.route's input (title -> White City -> Free Battle, Rental Only, six
rentals each, Arbok leading for 1P against Alakazam) up to the battle's start is followed by one turn per move. The battle hooks
(PORT_XCHECK_MOVES1/2 in src/port/xcheck.c, ARES_REF_MOVES1/2 in tools/ares_ref) give every 1P Pokémon the batch's
four moves and every COM Pokémon only Splash (which has no animation), every move hits (@hit: the hit check's accuracy
roll counts as 0 on both sides, PORT_XCHECK_HIT / ARES_REF_HIT), and both games draw the same random numbers
(@rng: the battle's seed, and guRandom / the camera LCG restart at each move). Each turn presses A (Battle) and the
move's C button (C-Up, C-Right, C-Down, C-Left = slots 1-4) 120 frames after the command menu comes up (sync:cmd, the
first menu too: the port reaches it about 65 frames before ares, and the menu's idle camera shots run on a cycle that
carries over into the next turns' cameras), waits for the move's presentation to start (sync:anim1: the
"<user> used <move>!" message, which the animation follows), then takes a picture every STEP frames for LENGTH frames.
The sync points line both games up at each menu and each move's start, whatever their speed before.

A batch holds up to four moves; a move that would upset the turns after it (charging, recharging, switching out,
fainting the user, locking it into a move, ending the battle) goes last in its batch (SOLO below), and a charging
move gets a second capture for its attack.

Output: <out dir>/<batch>/ (tools/screen_diff/run.py run dirs, pictures labeled <id>_<NAME>_<frame>), and
<out dir>/report/ from tools/screen_diff/compare.py: report.md ranks every picture worst first, and
cmp/<batch>__<label>.png shows port | ares | difference. A move whose sync point timed out (see each batch's
run.log, "sync points reached") did not play: e.g. it failed in the game ("But it failed!"), which is not a port bug
unless ares played it. Environment as tools/screen_diff/run.py (ROM, PORT_BIN, ARES_REF_BUILD, ARES_REF_SRC).
"""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SCREEN_DIFF = os.path.join(ROOT, "tools", "screen_diff")
PREFIX_ROUTE = os.path.join(SCREEN_DIFF, "routes", "free_battle.route")

STEP, LENGTH = 15, 540  # a picture every STEP frames from the move's start ("X used Y!"), for LENGTH frames
WINDOW = (2, 14)        # contiguous reference coverage between STEP-spaced checkpoints, including lag frames
ARES_DELAY = 4          # the window's center: ares shows a moment 3-4 frames after the port, plus a game frame per
                        # battle load the port finishes sooner (run.py @ares_delay)
SPLASH = 150
C_BUTTONS = ("CU", "CR", "CD", "CL")  # move slots 1-4

# effects (moves.tsv column 4) after which the next turns would not go as scripted: last in a batch
SOLO = {"RAZOR_WIND", "SOLARBEAM", "SKULL_BASH", "SKY_ATTACK", "FLY", "HYPER_BEAM", "SELFDESTRUCT", "FORCE_SWITCH",
        "TELEPORT", "BATON_PASS", "RAMPAGE", "ROLLOUT", "BIDE", "RAGE", "PERISH_SONG", "DESTINY_BOND", "MEMENTO",
        "TRANSFORM", "METRONOME"}
CHARGE = {"RAZOR_WIND", "SOLARBEAM", "SKULL_BASH", "SKY_ATTACK", "FLY"}  # a second capture: the attack turn


def load_moves():
    moves = []
    for line in open(os.path.join(HERE, "moves.tsv"), encoding="utf-8"):
        if line.startswith("#"):
            continue
        mid, name, typ, effect, power = line.rstrip("\n").split("\t")
        moves.append(dict(id=int(mid), name=name, type=typ, effect=effect, power=int(power)))
    return moves


def resolve(args, moves):
    by_name = {m["name"]: m for m in moves}
    types = {m["type"] for m in moves}
    out = []
    for a in args:
        key = a.upper().replace(" ", "_").replace("-", "_")
        if a.isdigit():
            out.append(moves[int(a) - 1])
        elif key in by_name:
            out.append(by_name[key])
        elif key in types:
            out.extend(m for m in moves if m["type"] == key)
        else:
            sys.exit("unknown move or type %r (see: move_anim.py list)" % a)
    seen, uniq = set(), []
    for m in out:
        if m["id"] not in seen and m["id"] != SPLASH:
            seen.add(m["id"])
            uniq.append(m)
    return uniq


def batches(moves):
    """Groups of up to four; each SOLO move ends its own group."""
    normal = [m for m in moves if m["effect"] not in SOLO]
    solo = [m for m in moves if m["effect"] in SOLO]
    out = []
    while solo:
        out.append(normal[:3] + [solo.pop(0)])
        normal = normal[3:]
    while normal:
        out.append(normal[:4])
        normal = normal[4:]
    return out


def prefix_lines():
    """free_battle.route up to the battle's start (its shots dropped, and its last line, the wait for the first command
    menu: make_route waits for that menu with a sync point instead)."""
    lines = []
    for raw in open(PREFIX_ROUTE, encoding="utf-8"):
        line = raw.split("#", 1)[0].strip()
        if not line or line.startswith("@"):
            continue
        line = " ".join(t for t in line.split() if not t.lower().startswith("shot:"))
        if line:
            lines.append(line)
    assert lines[-1].isdigit(), lines[-1]  # the wait for the first command menu
    return lines[:-1]


def make_route(batch, seed):
    ids = [m["id"] for m in batch] + [0] * (4 - len(batch))
    out = ["# generated by tools/move_anim/move_anim.py: %s\n" % " ".join(m["name"] for m in batch),
           "@rng %d\n" % seed,
           "@moves1 %s\n" % ",".join(str(i) for i in ids),
           "@moves2 %d,0,0,0\n" % SPLASH,
           "@hit\n",
           "@window %d %d\n" % WINDOW,
           "@ares_delay %d\n" % ARES_DELAY]
    out += [l + "\n" for l in prefix_lines()]
    for slot, m in enumerate(batch):
        label = "%03d_%s" % (m["id"], m["name"])
        # every command menu, the first too: 120 frames after sync:cmd, so that both games have shown the menu (and its
        # idle camera shots, whose cycle carries over into the next turns) for the same time when the move is picked
        out.append("# %s (slot %d)\nsync:cmd 120\n" % (label, slot + 1))
        # Charging turns do not enter the normal presentation hook. Start their
        # first capture at command execution; the next anim1 is the actual hit.
        charging = m["effect"] in CHARGE
        out.append("A 290 %s sync:%s\n" % (C_BUTTONS[slot], "exec1" if charging else "anim1"))
        for capture in range(2 if m["effect"] in CHARGE else 1):
            if capture:
                out.append("sync:record1\n")
            tag = label + ("_hit" if capture else "")
            for f in range(0, 180 if charging and not capture else LENGTH, STEP):
                out.append("shot:%s_%03d %d\n" % (tag, f, STEP))
    out.append("60\n")
    return out


def batch_name(i, batch):
    return "b%02d_%s" % (i, "-".join(m["name"].lower() for m in batch))[:60]


def write_routes(out, moves, seed):
    os.makedirs(os.path.join(out, "routes"), exist_ok=True)
    paths = []
    for i, b in enumerate(batches(moves)):
        p = os.path.join(out, "routes", batch_name(i, b) + ".route")
        open(p, "w", encoding="utf-8").writelines(make_route(b, seed))
        paths.append(p)
    return paths


def main():
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    moves = load_moves()
    cmd = args[0]
    if cmd == "list":
        sel = resolve(args[1:], moves) if args[1:] else moves
        for m in sel:
            print("%3d  %-14s %-9s %s%s" % (m["id"], m["name"], m["type"], m["effect"],
                                           "  (solo)" if m["effect"] in SOLO else ""))
        return
    if cmd not in ("routes", "run") or len(args) < 3:
        sys.exit(__doc__)
    out = os.path.abspath(args[1])
    flags = [a for a in args[2:] if a.startswith("--")]
    rest, skip = [], False
    for a in args[2:]:
        if skip:
            skip = False
        elif a in ("--jobs", "--seed"):
            skip = True
        elif not a.startswith("--"):
            rest.append(a)
    jobs = int(args[args.index("--jobs") + 1]) if "--jobs" in args else 2
    seed = int(args[args.index("--seed") + 1]) if "--seed" in args else 1
    sel = resolve(rest, moves)
    routes = write_routes(out, sel, seed)
    print("%d moves in %d batches -> %s" % (len(sel), len(routes), os.path.join(out, "routes")), flush=True)
    if cmd == "routes":
        return
    side = [f for f in flags if f in ("--ares-only", "--port-only")]

    def play(route):
        run_dir = os.path.join(out, os.path.basename(route)[:-6])
        os.makedirs(run_dir, exist_ok=True)
        with open(os.path.join(run_dir, "run.log"), "w") as log:
            result = subprocess.run([sys.executable, "-I", os.path.join(SCREEN_DIFF, "run.py"), route, run_dir] + side,
                                    stdout=log, stderr=subprocess.STDOUT)
        print(open(os.path.join(run_dir, "run.log")).read().strip(), flush=True)
        return run_dir, result.returncode

    with ThreadPoolExecutor(max_workers=jobs) as ex:
        results = list(ex.map(play, routes))
    dirs = [path for path, _ in results]
    failures = [dict(batch=os.path.basename(path), exit_code=code) for path, code in results if code]
    with open(os.path.join(out, "failures.json"), "w") as f:
        json.dump(failures, f, indent=2)
    if not side:
        subprocess.run([sys.executable, "-I", os.path.join(SCREEN_DIFF, "compare.py"), os.path.join(out, "report")] + dirs,
                       check=True)
        print("report: %s" % os.path.join(out, "report", "report.md"))
    if failures:
        print("%d/%d batches failed; see failures.json and each batch's run.log" % (len(failures), len(results)), flush=True)
        sys.exit(1)


if __name__ == "__main__":
    main()
