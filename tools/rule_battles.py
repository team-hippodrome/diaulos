#!/usr/bin/env python3
"""Plays a short battle for every battle rule (src/port/rules/rules.json), once with each of its options, and checks what
happened against what the option says.

Usage: tools/rule_battles.py <out dir> [<rule id> ...]
Environment: ROM and PORT_BIN as tools/screen_diff/run.py, which plays them.

A battle here is a Free Battle between the same six rental Pokémon, with moves, items, HP and status as the case
wants them (the PORT_XCHECK_* switches, src/port/xcheck.c). What is judged is run.py's port_rng.txt: the state before
each move and before each order, and how the battle ended. To add a rule, add its cases to CASES: a rule in rules.json
without one fails."""
import json, os, pathlib, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

ROOT = pathlib.Path(__file__).resolve().parents[1]
RULES = json.loads((ROOT / "src/port/rules/rules.json").read_text())

# From power-on to the first order: both sides enter the rentals of routes/sleep_talk_card.route
TO_BATTLE = (ROOT / "tools/screen_diff/routes/sleep_talk_card.route").read_text().split("@hit\n")[1].split("sync:cmd")[0]

TACKLE, TAKE_DOWN, GROWL, THUNDER_WAVE, SPLASH = 33, 36, 45, 86, 150
SWORDS_DANCE, STRING_SHOT, EXPLOSION, SPORE, BELLY_DRUM, DRAGONBREATH, QUICK_ATTACK = 14, 81, 153, 147, 187, 225, 98
DRAGON_FANG, DRAGON_SCALE = 144, 151
BURN, PARALYSIS = 0x10, 0x40
FIRST, SECOND = "CU", "CR"  # the attack menu's buttons for a Pokémon's first two moves


class Battle:
    """moves1 / moves2: what each side's Pokémon know (the computer picks among its own); orders: 1P's, one a turn.
    fields: PORT_XCHECK_* switches. Every move hits."""

    def __init__(self, moves1, moves2, orders, seed=1234, rules="", **fields):
        self.moves = [",".join(str(m) for m in (list(k) + [0] * 4)[:4]) for k in (moves1, moves2)]
        self.orders, self.seed, self.rules = orders, seed, rules
        self.env = {"PORT_XCHECK_" + k.upper(): str(v) for k, v in fields.items()}

    def play(self, out, option):
        out.mkdir(parents=True, exist_ok=True)
        route = out / "battle.route"
        turns = "".join("sync:cmd 120\nA 290 %s 400\n" % o for o in self.orders)
        route.write_text("@rng %d\n@moves1 %s\n@moves2 %s\n@hit\n%s%ssync:cmd 60\n" %
                         (self.seed, *self.moves, TO_BATTLE, turns))
        env = dict(self.env, PORT_RULES="stadium2 %s %s" % (self.rules, option), PORT_NO_RENDER="1", PORT_NO_RTT="1",
                   PORT_NO_AUDIO="1")
        command = [sys.executable, str(ROOT / "tools/screen_diff/run.py"), str(route), str(out), "--port-only"]
        for k, v in env.items():
            command += ["--port-env", "%s=%s" % (k, v)]
        with open(out / "run.log", "w") as log:
            subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=900, check=True)
        return Played((out / "port_rng.txt").read_text())


class Played:
    def __init__(self, trace):
        self.states, self.winner = [], None
        for line in trace.splitlines():
            if line.startswith("W "):
                self.winner = int(line[2:])
            elif line.startswith("S "):
                self.states.append(dict(re.findall(r"(\w+)=(\S+)", line)))
            elif line.startswith("Q "):
                self.states[-1].update(re.findall(r"(\w+)=(\S+)", line))

    def orders(self):
        return [s for s in self.states if s["event"] == "cmd"]

    def executed(self, side):
        return [int(s["move"]) for s in self.states if s["event"] == "execute" and int(s["side"]) == side]


def party(state, side, n):
    return int(state["p%d" % side].split(",")[n])


def hp(state, side):
    return party(state, side, 1)


def status(state, side):
    return party(state, side, 3)


# (xcheck.c's Q line: three bytes, eight moves and PP, seven stages, a halfword, then the raw and the current stats)
def stage(state, side, stat):
    return int(state["b%d" % side].split(",")[11 + stat]) - 7


def raw(state, side, stat):
    return int(state["b%d" % side].split(",")[19 + stat])


def current(state, side, stat):
    return int(state["b%d" % side].split(",")[24 + stat])


ATTACK, DEFENSE, SPEED = 0, 1, 2
WON, LOST, DRAW = 0, 1, 2  # by 1P


def damage(p):
    """what 1P's first move took off the computer's Pokémon"""
    return hp(p.orders()[0], 2) - hp(p.orders()[1], 2)


def lost_hp(p):
    """what 1P's Pokémon has lost since the first order when the battle ends"""
    return hp(p.orders()[0], 1) - hp(p.states[-1], 1)


def slept(p):
    """the turns the computer's Pokémon loses to one Spore: its counter goes down before each action, and it acts when it
    gets to 0. A Pokémon that had not acted yet has lost its first turn by the next order."""
    acted = 2 in [int(s["side"]) for s in p.states if s["event"] == "execute"]
    return (status(p.orders()[1], 2) & 7) - acted


# rule id -> (battles, {option: what must be true of them})
CASES = {
    "sleep.length": ([Battle([SPORE], [SPLASH], [FIRST], seed=s) for s in range(1, 7)], {
        "one_to_three": lambda *p: {slept(b) for b in p} <= {1, 2, 3},
        "one_to_six": lambda *p: {slept(b) for b in p} <= {1, 2, 3, 4, 5, 6} and max(slept(b) for b in p) > 3}),
    # String Shot lowers the paralysed Pokémon's Speed; Growl the burnt one's Attack
    "status.stat_cuts": ([Battle([STRING_SHOT], [SPLASH], [FIRST], status2=PARALYSIS),
                          Battle([GROWL], [SPLASH], [FIRST], status2=BURN)], {
        "lost": lambda a, b: current(a.orders()[1], 2, SPEED) > raw(a.orders()[1], 2, SPEED) / 2
        and current(b.orders()[1], 2, ATTACK) > raw(b.orders()[1], 2, ATTACK) * .6,
        "stay": lambda a, b: current(a.orders()[1], 2, SPEED) < raw(a.orders()[1], 2, SPEED) / 4
        and current(b.orders()[1], 2, ATTACK) < raw(b.orders()[1], 2, ATTACK) / 2}),
    "items.dragon_boost": ([Battle([DRAGONBREATH], [SPLASH], [FIRST], item1=i) for i in (0, DRAGON_SCALE, DRAGON_FANG)], {
        "both": lambda *p: damage(p[0]) < damage(p[1]) == damage(p[2]),
        "dragon_scale": lambda *p: damage(p[0]) == damage(p[2]) < damage(p[1])}),
    # against the computer's last Pokémon, also with 1P's last one at 1% of its HP
    "recoil.winning_hit": ([Battle([TAKE_DOWN], [SPLASH], [FIRST], alive2=1, hp2=20),
                            Battle([TAKE_DOWN], [SPLASH], [FIRST], alive2=1, hp2=20, alive1=1, hp1=1)], {
        "not_taken": lambda a, b: (a.winner, b.winner) == (WON, WON) and lost_hp(a) == 0,
        "taken": lambda a, b: (a.winner, b.winner) == (WON, DRAW) and lost_hp(a) > 0}),
    # the second: the computer's last Pokémon, about to faint (1P's first move beats the one before it, so that the game
    # has counted the computer's Pokémon), chooses between Explosion and Tackle
    "end.both_last_faint": ([Battle([EXPLOSION], [SPLASH], [FIRST], alive1=1, alive2=1, hp2=1),
                             Battle([QUICK_ATTACK, TACKLE], [EXPLOSION, TACKLE], [FIRST, SECOND],
                                    alive1=1, alive2=2, hp1=60, hp2=1)], {
        "exploder_loses": lambda a, b: a.winner == LOST and b.executed(2) == [TACKLE] and b.winner == WON,
        "draw": lambda a, b: a.winner == DRAW and b.executed(2) == [EXPLOSION] and b.winner == DRAW}),
    "moves.belly_drum_low_hp": ([Battle([BELLY_DRUM], [SPLASH], [FIRST], hp1=40),
                                  Battle([SPLASH], [SPLASH, BELLY_DRUM], [FIRST], hp2=40)], {  # what the computer picks
        "fails": lambda a, b: stage(a.orders()[1], 1, ATTACK) == 0 and lost_hp(a) == 0
        and b.executed(2) == [SPLASH],
        "raises_attack_2": lambda a, b: stage(a.orders()[1], 1, ATTACK) == 2 and lost_hp(a) == 0
        and b.executed(2) == [BELLY_DRUM]}),
}


def main():
    out = pathlib.Path(sys.argv[1]).resolve()
    rules = {r["id"]: [o["id"] for o in r["options"]] for r in RULES["rules"]}
    wanted = sys.argv[2:] or list(rules)
    jobs, failed = [], []
    with ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        for rule in wanted:
            if rule not in CASES:
                failed.append(rule)
                print("FAIL %s: no battle for it in CASES" % rule)
                continue
            battles, checks = CASES[rule]
            for option in rules[rule]:
                played = [pool.submit(b.play, out / rule / option / str(n), "%s=%s" % (rule, option))
                          for n, b in enumerate(battles)]
                jobs.append((rule, option, checks.get(option), played))
        for rule, option, check, played in jobs:
            try:
                ok = check is not None and bool(check(*[p.result() for p in played]))
                why = "" if check else ": no check for this option"
            except (subprocess.SubprocessError, LookupError, ValueError) as error:
                ok, why = False, ": %r" % error
            print("%s %s=%s%s" % ("ok  " if ok else "FAIL", rule, option, why), flush=True)
            if not ok:
                failed.append("%s=%s" % (rule, option))
    print("%d failed" % len(failed) if failed else "every rule does what it says")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
