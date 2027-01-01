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
STRING_SHOT, EXPLOSION, SPORE, BELLY_DRUM, DRAGONBREATH, QUICK_ATTACK = 81, 153, 147, 187, 225, 98
DRAGON_FANG, DRAGON_SCALE = 144, 151
EMBER, TOXIC, CONFUSION, BITE, SAND_ATTACK, FOCUS_ENERGY, ROAR, PROTECT = 52, 92, 93, 44, 28, 116, 46, 182
WRAP, REFLECT, HAZE, CONFUSE_RAY, SANDSTORM, CURSE, RAGE = 35, 115, 114, 109, 201, 174, 99
PINK_BOW = 104
CUT, STRENGTH, SHARPEN = 15, 70, 159
STUN_SPORE, HARDEN, BARRIER, SELFDESTRUCT, EXTREMESPEED, SPIKES = 78, 106, 112, 120, 245, 191
ICE_PUNCH, RAPID_SPIN, SING, SUBSTITUTE = 8, 229, 47, 164
COUNTER, ROCK_SMASH, HI_JUMP_KICK, LOW_KICK = 68, 249, 136, 67
CLEFAIRY, EEVEE, MARILL, ACID = 35, 133, 183, 51
CATERPIE, VENUSAUR, DITTO = 10, 3, 132
TOGETIC, DRAGONAIR, GASTLY = 176, 148, 92
TRANSFORM, HORN_DRILL, FISSURE, GUILLOTINE = 144, 32, 90, 12
METAL_POWDER, BERSERK_GENE = 35, 152
PIKACHU, GASTLY, UMBREON, SCIZOR, STEELIX, ONIX, TANGELA = 25, 92, 197, 212, 208, 95, 114
FREEZE, BURN, PARALYSIS = 0x20, 0x10, 0x40
NO_CRITICAL = dict(critical_roll=255)
FIRST, SECOND = "CU", "CR"  # the attack menu's buttons for a Pokémon's first two moves


class Battle:
    """moves1 / moves2: what each side's Pokémon know (the computer picks among its own); orders: 1P's, one a turn.
    after: frames to go on for once the last order is asked for. fields: PORT_XCHECK_* switches. Every move hits, unless
    accuracy_roll says what is rolled."""

    def __init__(self, moves1, moves2, orders, seed=1234, rules="", after=60, **fields):
        self.moves = [",".join(str(m) for m in (list(k) + [0] * 4)[:4]) for k in (moves1, moves2)]
        self.orders, self.seed, self.rules, self.after = orders, seed, rules, after
        self.env = {"PORT_XCHECK_" + k.upper(): str(v) for k, v in fields.items()}

    def play(self, out, option):
        out.mkdir(parents=True, exist_ok=True)
        route = out / "battle.route"
        # an order is a move's button, or "B" and the button of the Pokémon to change to
        turns = "".join("sync:cmd 120\n%s 290 %s 400\n" % (*(["A"] + o.split())[-2:],) for o in self.orders)
        route.write_text("@rng %d\n@moves1 %s\n@moves2 %s\n%s%s%ssync:cmd %d\n" %
                         (self.seed, *self.moves, "" if "PORT_XCHECK_ACCURACY_ROLL" in self.env else "@hit\n",
                          TO_BATTLE, turns, self.after))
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
        self.seed, self.rolls = 0, []  # the battle's seed, and its rolls with rolls=1
        for line in trace.splitlines():
            if line.startswith("W "):
                self.winner = int(line[2:])
            elif line.startswith("R Battle_InitState "):
                self.seed = int(line.split()[-1])
            elif line.startswith("N "):
                self.rolls.append(int(line[2:]))
            elif line.startswith("S "):
                self.states.append(dict(re.findall(r"(\w+)=(\S+)", line)))
            elif line.startswith("Q "):
                self.states[-1].update(re.findall(r"(\w+)=(\S+)", line))

    def orders(self):
        return [s for s in self.states if s["event"] == "cmd"]

    def sides(self):
        """who acted, in order"""
        return [int(s["side"]) for s in self.states if s["event"] == "execute"]

    def acts(self, side):
        return [s for s in self.states if s["event"] == "execute" and int(s["side"]) == side]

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


def types(state, side):
    return tuple(int(t) for t in state["b%d" % side].split(",")[1:3])


def flags(state, side, byte):
    """byte: 0xD to 0x11 of the Pokémon's block"""
    return int(state["flags%d" % side].split(",")[byte - 0xD])


ATTACK, DEFENSE, SPEED = 0, 1, 2
WON, LOST, DRAW = 0, 1, 2  # by 1P


def damage(p, turn=1, side=2):
    """what a side's Pokémon lost in that turn"""
    return hp(p.orders()[turn - 1], side) - hp(p.orders()[turn], side)


def lost_hp(p, side=1):
    """what a side's Pokémon has lost since the first order when the battle ends"""
    return hp(p.orders()[0], side) - hp(p.states[-1], side)


def hit(p, side=1):
    """the turns that cost a side's Pokémon HP, but for the last"""
    return [turn for turn in range(1, len(p.orders()) - 1) if damage(p, turn, side) > 0]


def full(p, side, state=0):
    return party(p.states[state], side, 2)


def slept(p):
    """the turns the computer's Pokémon loses to one Spore: its counter goes down before each action, and it acts when it
    gets to 0. A Pokémon that had not acted yet has lost its first turn by the next order."""
    acted = 2 in [int(s["side"]) for s in p.states if s["event"] == "execute"]
    return (status(p.orders()[1], 2) & 7) - acted


def fairies(p):
    return types(p.orders()[0], 1), types(p.orders()[0], 2)


def normal_tackle(dragonair, gastly, marill, barrier, counter):
    return (0 < damage(dragonair) < 100 and damage(gastly) == damage(marill) == 0 and damage(barrier, 2) < damage(dragonair) * .7
            and lost_hp(counter) > 0)


def fairy_tackle(dragonair, gastly, marill, barrier, counter):
    return (damage(dragonair) > damage(gastly) * 1.8 > 0 == damage(marill) and damage(barrier, 2) > damage(dragonair) * .8
            and lost_hp(counter) == 0)


def follows(rolls, distance):
    """whether each roll is 5n + 1 of the one that many rolls before"""
    return len(rolls) > 30 and all(b == (a * 5 + 1) % 256 for a, b in zip(rolls, rolls[distance:]))


def one_number(seed, count):
    rolls = []
    for _ in range(count):
        seed = (seed * 1103515245 + 24691) % 2 ** 32
        rolls.append(seed >> 16 & 0xFF)
    return rolls


def high_quality(seed, count):
    rolls = []
    for _ in range(count):
        z = seed = (seed + 0x9E3779B9) % 2 ** 32
        z = (z ^ z >> 16) * 0x85EBCA6B % 2 ** 32
        z = (z ^ z >> 13) * 0xC2B2AE35 % 2 ** 32
        rolls.append((z ^ z >> 16) >> 24)
    return rolls


# rule id -> (battles, {option: what must be true of them})
CASES = {
    "sleep.length": ([Battle([SPORE], [SPLASH], [FIRST], seed=s)
                      for s in [*range(1, 9), 112648, 434754, 966318]], {
        "one_to_three": lambda *p: {slept(b) for b in p} <= {1, 2, 3},
        "one_to_six": lambda *p: {slept(b) for b in p} <= {1, 2, 3, 4, 5, 6} and max(slept(b) for b in p) > 3,
        "one_to_four": lambda *p: {slept(b) for b in p} == {1, 2, 3, 4},
        "one_to_three_even": lambda *p: {slept(b) for b in p} == {1, 2, 3},
        "zero_to_six": lambda *p: {slept(b) for b in p} <= {0, 1, 2, 3, 4, 5, 6} and max(slept(b) for b in p) > 3}),
    # String Shot lowers the paralyzed Pokémon's Speed; Growl the burned one's Attack
    "status.stat_cuts": ([Battle([STRING_SHOT], [SPLASH], [FIRST], status2=PARALYSIS),
                          Battle([GROWL], [SPLASH], [FIRST], status2=BURN)], {
        "lost": lambda a, b: current(a.orders()[1], 2, SPEED) > raw(a.orders()[1], 2, SPEED) / 2
        and current(b.orders()[1], 2, ATTACK) > raw(b.orders()[1], 2, ATTACK) * .6,
        "stay": lambda a, b: current(a.orders()[1], 2, SPEED) < raw(a.orders()[1], 2, SPEED) / 4
        and current(b.orders()[1], 2, ATTACK) < raw(b.orders()[1], 2, ATTACK) / 2}),
    "items.dragon_boost": ([Battle([DRAGONBREATH], [SPLASH], [FIRST], item1=i) for i in (0, DRAGON_SCALE, DRAGON_FANG)], {
        "both": lambda *p: damage(p[0]) < damage(p[1]) == damage(p[2]),
        "dragon_scale": lambda *p: damage(p[0]) == damage(p[2]) < damage(p[1]),
        "dragon_fang": lambda *p: damage(p[0]) == damage(p[1]) < damage(p[2])}),
    # (Harden, so that it survives its own hits)
    "items.berserk_gene": ([Battle([HARDEN, SPLASH], [SPLASH], [FIRST] * 5 + [SECOND], item1=BERSERK_GENE)], {
        "two_to_five": lambda p: flags(p.orders()[1], 1, 0xF) & 0x80 and not flags(p.orders()[5], 1, 0xF) & 0x80,
        "very_long": lambda p: all(flags(o, 1, 0xF) & 0x80 for o in p.orders()[1:7])}),
    # the computer's Ditto is itself, then transforms before it is hit
    "items.metal_powder": ([Battle([TACKLE], [m], [FIRST], species2=DITTO, item2=i, **NO_CRITICAL)
                            for m in (SPLASH, TRANSFORM) for i in (0, METAL_POWDER)], {
        "until_transform": lambda a, b, c, d: 0 < damage(b) < damage(a) * .8 and 0 < damage(c) == damage(d),
        "always": lambda a, b, c, d: 0 < damage(b) < damage(a) * .8 and 0 < damage(d) < damage(c) * .8}),
    # against the computer's last Pokémon, also with 1P's last one at 1% of its HP
    "recoil.winning_hit": ([Battle([TAKE_DOWN], [SPLASH], [FIRST], alive2=1, hp2=20),
                            Battle([TAKE_DOWN], [SPLASH], [FIRST], alive2=1, hp2=20, alive1=1, hp1=1)], {
        "not_taken": lambda a, b: (a.winner, b.winner) == (WON, WON) and lost_hp(a) == 0,
        "taken": lambda a, b: (a.winner, b.winner) == (WON, DRAW) and lost_hp(a) > 0}),
    "end.both_last_faint": ([Battle([m], [SPLASH], [FIRST], rules="recoil.winning_hit=taken", alive1=1, alive2=1, hp1=1, hp2=20)
                              for m in (EXPLOSION, TAKE_DOWN)], {
        "exploder_loses": lambda a, b: (a.winner, b.winner) == (LOST, DRAW),
        "draw": lambda a, b: (a.winner, b.winner) == (DRAW, DRAW),
        "last_one_wins": lambda a, b: (a.winner, b.winner) == (LOST, WON)}),
    "moves.belly_drum_low_hp": ([Battle([BELLY_DRUM], [SPLASH], [FIRST], hp1=40)], {
        "fails": lambda p: stage(p.orders()[1], 1, ATTACK) == 0 and lost_hp(p) == 0,
        "raises_attack_2": lambda p: stage(p.orders()[1], 1, ATTACK) == 2 and lost_hp(p) == 0}),
    "status.thaw": ([Battle([SPLASH], [SPLASH], [FIRST] * 5, seed=s, status2=FREEZE) for s in range(1, 5)]
                    + [Battle([EMBER], [SPLASH], [FIRST], status2=FREEZE)], {
        "by_chance": lambda *p: 0 in [status(b.orders()[-1], 2) for b in p[:4]] and status(p[4].orders()[1], 2) != FREEZE,
        "fire_only": lambda *p: {status(b.orders()[-1], 2) for b in p[:4]} == {FREEZE}
        and status(p[4].orders()[1], 2) != FREEZE,
        "before_moving": lambda *p: 0 in [status(b.orders()[-1], 2) for b in p[:4]] and status(p[4].orders()[1], 2) != FREEZE}),
    "status.type_immunity": ([Battle([THUNDER_WAVE], [SPLASH], [FIRST], species2=PIKACHU),
                              Battle([THUNDER_WAVE], [SPLASH], [FIRST]),
                              Battle([STUN_SPORE], [SPLASH], [FIRST], species2=TANGELA)], {
        "listed": lambda *p: [status(b.orders()[1], 2) for b in p] == [PARALYSIS] * 3,
        "resisting": lambda *p: [status(b.orders()[1], 2) for b in p] == [0, PARALYSIS, 0],
        "listed_and_more": lambda *p: [status(b.orders()[1], 2) for b in p] == [0, PARALYSIS, 0]}),
    "status.paralysis_speed": ([Battle([THUNDER_WAVE], [SPLASH], [FIRST])], {
        "quarter": lambda p: current(p.orders()[1], 2, SPEED) == raw(p.orders()[1], 2, SPEED) // 4,
        "half": lambda p: current(p.orders()[1], 2, SPEED) == raw(p.orders()[1], 2, SPEED) // 2}),
    "status.burn_damage": ([Battle([SPLASH], [SPLASH], [FIRST], status2=BURN)], {
        "eighth": lambda p: damage(p) == full(p, 2) // 8,
        "sixteenth": lambda p: damage(p) == full(p, 2) // 16}),
    # 1P's first Pokémon leaves and comes back, which already hurts it once
    "status.toxic_switch": ([Battle([SPLASH], [TOXIC], [FIRST, "B CR", "B B", FIRST, FIRST], species1=EEVEE)], {
        "ordinary": lambda p: damage(p, 4, 1) == damage(p, 5, 1) == full(p, 1) // 8,
        "stays": lambda p: (damage(p, 4, 1), damage(p, 5, 1)) == (full(p, 1) // 16 * 2, full(p, 1) // 16 * 3)}),
    # a seed whose roll is between the two chances
    "status.confusion_hit": ([Battle([CONFUSE_RAY, SPLASH], [SPLASH], [FIRST, SECOND, SECOND], seed=s) for s in range(1, 9)], {
        "half": lambda *p: sum(lost_hp(b, 2) > 0 for b in p) >= 5,
        "third": lambda *p: 1 <= sum(lost_hp(b, 2) > 0 for b in p) <= 6}),
    # the computer's Pokémon is faster; the other one's burn is its last HP's end
    "status.damage_time": ([Battle([SPLASH], [SPLASH], [FIRST], status2=BURN),
                            Battle([SPLASH], [SPLASH], [FIRST], status2=BURN, alive2=1, hp2=1)], {
        "after_acting": lambda a, b: hp(a.acts(1)[0], 2) < full(a, 2) and damage(a) > 0 and b.winner == WON,
        "end_of_turn": lambda a, b: hp(a.acts(1)[0], 2) == full(a, 2) and damage(a) > 0 and b.winner == WON}),
    "status.toxic_growth": ([Battle([TOXIC, SPLASH], [SPLASH], [FIRST, SECOND, SECOND])], {
        "sixteenth": lambda p: (damage(p, 2), damage(p, 3)) == (full(p, 2) // 16, full(p, 2) // 16 * 2),
        "eighth": lambda p: (damage(p, 2), damage(p, 3)) == (full(p, 2) // 8, full(p, 2) // 8 * 2)}),
    "damage.type_chart": ([Battle([CONFUSION], [SPLASH], [FIRST], species2=UMBREON),
                           Battle([TACKLE], [SPLASH], [FIRST], species2=UMBREON, **NO_CRITICAL),
                           Battle([TACKLE], [SPLASH], [FIRST], **NO_CRITICAL),
                           # (on the computer's Abra Bite does double damage)
                           Battle([BITE], [SPLASH], [FIRST], species2=STEELIX, **NO_CRITICAL),
                           Battle([BITE], [SPLASH], [FIRST], **NO_CRITICAL)], {
        "final": lambda a, b, c, d, e: damage(a) == 0 and damage(b) == damage(c) and damage(d) < damage(e) * .3,
        "beta": lambda a, b, c, d, e: damage(a) > 0 and damage(b) > damage(c) * 1.8 and damage(d) > damage(e) * .4,
        "latest": lambda a, b, c, d, e: damage(a) == 0 and damage(b) == damage(c) and damage(d) > damage(e) * .4}),
    # Fire, Poison and Dragon moves on Clefairy, as a Normal and as a Fairy type
    "damage.fairy_chart": ([Battle([m], [SPLASH], [FIRST], species2=CLEFAIRY, rules="pokemon.fairy=" + kind, **NO_CRITICAL)
                            for m in (EMBER, ACID, DRAGONBREATH) for kind in ("none", "as_later")], {
        "beta": lambda *p: damage(p[1]) > damage(p[0]) * 1.8 and damage(p[3]) == damage(p[2]) and damage(p[5]) == 0 < damage(p[4]),
        "final": lambda *p: damage(p[1]) == damage(p[0]) and damage(p[3]) > damage(p[2]) * 1.8
        and damage(p[5]) == 0 < damage(p[4])}),
    # against raised Defense
    "moves.category": ([Battle([SPLASH, ICE_PUNCH], [k], [FIRST, SECOND], **NO_CRITICAL) for k in (SPLASH, BARRIER)], {
        "by_type": lambda a, b: damage(b, 2) == damage(a, 2) > 0,
        "by_move": lambda a, b: damage(b, 2) < damage(a, 2) * .6}),
    # a roll that only the one or the other chance is above; the last battle: no critical hit
    "damage.critical_chance": ([Battle([TACKLE], [SPLASH], [FIRST], critical_roll=12),
                                Battle([FOCUS_ENERGY, TACKLE], [SPLASH], [FIRST, SECOND], critical_roll=60),
                                Battle([TACKLE], [SPLASH], [FIRST], **NO_CRITICAL)], {
        "fixed": lambda a, b, c: damage(a) > damage(c) * 1.5 > damage(b, 2),
        "speed": lambda a, b, c: damage(b, 2) > damage(c) * 1.5 > damage(a),
        "sixteenth": lambda a, b, c: min(damage(a), damage(b, 2)) > damage(c) * 1.5,
        "low": lambda a, b, c: damage(b, 2) > damage(c) * 1.4 > damage(a)}),
    # Level 100: twice the level is 1.95 times the damage, and 2 more after either
    "damage.critical_damage": ([Battle([CUT], [SPLASH], [FIRST], critical_roll=r) for r in (0, 255)], {
        "damage": lambda a, b: damage(a) > damage(b) * 1.96,
        "half_more": lambda a, b: damage(b) * 1.4 < damage(a) < damage(b) * 1.6,
        "level": lambda a, b: damage(b) * 1.9 < damage(a) < damage(b) * 1.96}),
    "damage.critical_stages": ([Battle([SHARPEN, TACKLE], [SPLASH], [FIRST, SECOND], critical_roll=0),
                                Battle([SPLASH, TACKLE], [SPLASH], [FIRST, SECOND], critical_roll=0),
                                Battle([SHARPEN, TACKLE], [HARDEN], [FIRST, SECOND], critical_roll=0)], {
        "unless_higher": lambda a, b, c: damage(a, 2) > damage(b, 2) * 1.35 and damage(c, 2) < damage(b, 2) * 1.15,
        "all": lambda a, b, c: damage(a, 2) < damage(b, 2) * 1.15 and damage(c, 2) < damage(b, 2) * 1.15,
        "harmful": lambda a, b, c: min(damage(a, 2), damage(c, 2)) > damage(b, 2) * 1.35}),
    # after three Barriers. The powers are 200 and 35.
    "damage.explosion": ([Battle([SPLASH, m], [BARRIER], [FIRST, FIRST, SECOND], **NO_CRITICAL) for m in (SELFDESTRUCT, TACKLE)], {
        "half_defense": lambda a, b: lost_hp(a, 2) > lost_hp(b, 2) * 8,
        "full_defense": lambda a, b: lost_hp(b, 2) * 4 < lost_hp(a, 2) < lost_hp(b, 2) * 7}),
    "damage.sand_guard": ([Battle([CONFUSION], [m], [FIRST], species2=ONIX, **NO_CRITICAL) for m in (SPLASH, SANDSTORM)], {
        "none": lambda a, b: damage(a) == damage(b),
        "rock_types": lambda a, b: damage(b) < damage(a) * .75}),
    "items.type_boost": ([Battle([TACKLE], [SPLASH], [FIRST], item1=i, **NO_CRITICAL) for i in (0, PINK_BOW)], {
        "ten": lambda a, b: damage(a) < damage(b) < damage(a) * 1.15,
        "twenty": lambda a, b: damage(b) > damage(a) * 1.15}),
    # 75% of 255 is 191, 66% is 168
    "accuracy.stages": ([Battle([TACKLE], [SAND_ATTACK], [FIRST], accuracy_roll=180)], {
        "third_to_triple": lambda p: damage(p) > 0,
        "quarter_to_quadruple": lambda p: damage(p) == 0}),
    "accuracy.sure_moves": ([Battle([STRENGTH], [SPLASH], [FIRST], accuracy_roll=255)], {
        "never_miss": lambda p: damage(p) > 0,
        "miss_1_in_256": lambda p: damage(p) == 0}),
    # the computer's Pokémon is faster
    "order.priorities": ([Battle([PROTECT], [TACKLE], [FIRST]), Battle([SPLASH], [ROAR], [FIRST]),
                          Battle([QUICK_ATTACK], [TACKLE], [FIRST]),
                          Battle([EXTREMESPEED], [QUICK_ATTACK], [FIRST]), Battle([COUNTER], [ROAR], [FIRST])], {
        "final": lambda *p: [b.sides()[0] for b in p] == [1, 1, 1, 2, 2],
        "beta": lambda *p: [b.sides()[0] for b in p] == [2, 2, 1, 2, 2],
        "remakes": lambda *p: [b.sides()[0] for b in p] == [1, 1, 1, 2, 1],
        "latest": lambda *p: [b.sides()[0] for b in p] == [1, 1, 1, 1, 1]}),
    # Curse still works on a Normal type as a Ghost move
    "moves.types": ([Battle([BITE], [SPLASH], [FIRST], species2=GASTLY),
                     Battle([CURSE], [SPLASH], [FIRST], species1=GASTLY, species2=EEVEE)], {
        "final": lambda a, b: damage(a) > 0 and flags(b.orders()[1], 2, 0xD) & 2,
        "beta": lambda a, b: damage(a) == 0 and flags(b.orders()[1], 2, 0xD) & 2,
        "latest": lambda a, b: damage(a) > 0 and flags(b.orders()[1], 2, 0xD) & 2}),
    # one order is enough: the user goes on by itself
    "moves.trapping": ([Battle([WRAP], [TACKLE], [FIRST], seed=s, after=3000) for s in range(1, 5)]
                       + [Battle([WRAP, SPLASH], [SPLASH, HARDEN], [FIRST] + [SECOND] * 5)], {
        "hurts": lambda *p: all(b.executed(1) == [WRAP] and b.executed(2) == [TACKLE] for b in p[:4])
        and damage(p[4], 2) == full(p[4], 2) // 16,
        "hurts_more": lambda *p: all(b.executed(1) == [WRAP] and b.executed(2) == [TACKLE] for b in p[:4])
        and [damage(p[4], n) for n in (2, 3, 4)] == [full(p[4], 2) // 8] * 3 and damage(p[4], 6) == 0,
        # (from the first Wrap on; the target may have been faster)
        "holds": lambda *p: all(2 <= len(b.executed(1)) <= 5 and set(b.executed(1)) == {WRAP}
                                and 2 not in b.sides()[b.sides().index(1):] for b in p[:4])}),
    # Sing meets a Substitute. Rock Smash next to Hi Jump Kick: 20 and 85, 40 and 100, 40 and 130
    # (a Bug type resists them: nothing faints).
    # Low Kick next to Rock Smash: 50 and 20, or 20 on a Caterpie and 80 or 100 on a Venusaur, whose 100 kg are on the edge.
    "moves.numbers": ([Battle([RAPID_SPIN], [SPLASH], [FIRST], **NO_CRITICAL),
                       Battle([SPLASH, SING], [SUBSTITUTE, SPLASH], [FIRST, SECOND])]
                      + [Battle([m], [SPLASH], [FIRST], species2=CATERPIE, **NO_CRITICAL) for m in (ROCK_SMASH, HI_JUMP_KICK, LOW_KICK)]
                      + [Battle([m], [SPLASH], [FIRST], species2=VENUSAUR, **NO_CRITICAL) for m in (ROCK_SMASH, LOW_KICK)], {
        "final": lambda a, b, c, d, e, f, g: stage(a.orders()[1], 1, SPEED) == 0 and status(b.orders()[2], 2) == 0
        and 0 < damage(c) < damage(d) * .27 and damage(e) > damage(c) * 2,
        "remakes": lambda a, b, c, d, e, f, g: stage(a.orders()[1], 1, SPEED) == 0 and status(b.orders()[2], 2) == 0
        and damage(c) > damage(d) * .36 > 0 and 0 < damage(e) < damage(c) * .7 and 1.7 < damage(g) / damage(f) < 2.25,
        "latest": lambda a, b, c, d, e, f, g: stage(a.orders()[1], 1, SPEED) == 1 and status(b.orders()[2], 2) != 0
        and damage(d) * .27 < damage(c) < damage(d) * .35 and 0 < damage(e) < damage(c) * .7
        and damage(g) / damage(f) > 2.25}),
    # the first Tackle comes before Reflect
    "moves.screens": ([Battle([REFLECT, SPLASH], [TACKLE, 1], [FIRST] + [SECOND] * 5 + [FIRST], **NO_CRITICAL)], {
        "five_turns": lambda p: damage(p, 2, 1) < damage(p, 1, 1) * .7 < damage(p, 7, 1),
        "until_leaving": lambda p: damage(p, 7, 1) < damage(p, 1, 1) * .7}),
    # The second to fifth Protect have 127, 63, 31 and 15 chances of 255, or a third each time: a roll of 25 is among the
    # first three halves only, and one of 200 always fails.
    "moves.protect": ([Battle([PROTECT, SPLASH], [TACKLE], [FIRST] * 5 + [SECOND], protect_roll=r) for r in (25, 200)], {
        "halves": lambda a, b: hit(a) == [5] and hit(b)[0] == 2,
        "halves_to_eighth": lambda a, b: hit(a) == [] and hit(b)[0] == 2,
        "thirds": lambda a, b: hit(a) == [4] and hit(b)[0] == 2,
        "always": lambda a, b: hit(a) == hit(b) == []}),
    "moves.haze": ([Battle([CONFUSE_RAY, HAZE], [SPLASH], [FIRST, SECOND], status2=BURN)], {
        "stages": lambda p: status(p.orders()[2], 2) == BURN and flags(p.orders()[2], 2, 0xF) & 0x80,
        "everything": lambda p: flags(p.orders()[1], 2, 0xF) & 0x80 and status(p.orders()[2], 2) == 0
        and not flags(p.orders()[2], 2, 0xF) & 0x80}),
    # (a move has 5 PP)
    "moves.sandstorm": ([Battle([SANDSTORM, SPLASH], [SPLASH, HARDEN], [FIRST] + [SECOND] * 5)], {
        "both_sides": lambda p: lost_hp(p) > 0 and damage(p, 2) == full(p, 2) // 8 and damage(p, 6) == 0,
        "both_sides_less": lambda p: lost_hp(p) > 0 and damage(p, 2) == full(p, 2) // 16 and damage(p, 6) == 0,
        "other_side": lambda p: lost_hp(p) == 0 and damage(p, 2) > 0 and damage(p, 6) > 0}),
    # the computer lays them in the first two turns
    "moves.spikes": ([Battle([SPLASH], [SPIKES], [FIRST, FIRST, "B CR"])], {
        "one_layer": lambda p: hp(p.orders()[3], 1) == full(p, 1, -1) - full(p, 1, -1) // 8,
        "three_layers": lambda p: hp(p.orders()[3], 1) == full(p, 1, -1) - full(p, 1, -1) // 6}),
    "moves.curse": ([Battle([CURSE], [SPLASH], [FIRST])], {
        "by_type": lambda p: lost_hp(p) == 0 and stage(p.orders()[1], 1, ATTACK) == 1,
        "always_curses": lambda p: lost_hp(p) == party(p.states[0], 1, 2) // 4 and flags(p.orders()[1], 2, 0xD) & 2
        and stage(p.orders()[1], 1, ATTACK) == 0}),
    # Rage has 5 PP here. The computer's Pokémon is faster: in turn 2 it hits one in a rage.
    "moves.rage": ([Battle([RAGE], [TACKLE], [FIRST], after=5000), Battle([RAGE], [TACKLE], [FIRST, FIRST])], {
        "counts_up": lambda a, b: a.executed(1) == [RAGE] and stage(b.orders()[2], 1, ATTACK) == 0,
        "raises_attack_freely": lambda a, b: a.executed(1) == [RAGE] and stage(b.orders()[2], 1, ATTACK) == 1,
        "raises_attack": lambda a, b: a.executed(1) == [RAGE] * 5 and stage(a.states[-1], 1, ATTACK) >= 4}),
    "moves.counter_missed_ko": ([Battle([COUNTER], [m], [FIRST], alive2=1, accuracy_roll=255)
                                 for m in (HORN_DRILL, FISSURE, GUILLOTINE)], {
        "fails": lambda *p: [b.winner for b in p] == [None] * 3 and not any(lost_hp(b, 2) for b in p),
        "knocks_out": lambda *p: [b.winner for b in p] == [WON, WON, None] and lost_hp(p[2], 2) == 0}),
    "pokemon.types": ([Battle([SPLASH], [SPLASH], [FIRST], species1=SCIZOR)], {
        "final": lambda p: types(p.orders()[0], 1) == (7, 9),
        "beta": lambda p: types(p.orders()[0], 1) == (7, 2)}),
    # Tackle from Togetic on Dragonair, from Clefairy and from Marill on Gastly; from Togetic after Barrier, which guards
    # from physical moves, and before Counter, which gives back their damage
    "pokemon.fairy": ([Battle([SPLASH], [SPLASH], [FIRST], species1=CLEFAIRY, species2=MARILL)] +
                      [Battle([TACKLE], [SPLASH], [FIRST], species1=u, species2=o, **NO_CRITICAL)
                       for u, o in ((TOGETIC, DRAGONAIR), (CLEFAIRY, GASTLY), (MARILL, GASTLY))] +
                      [Battle([SPLASH, TACKLE], [BARRIER], [FIRST, SECOND], species1=TOGETIC, species2=DRAGONAIR, **NO_CRITICAL),
                       Battle([TACKLE], [COUNTER], [FIRST], species1=TOGETIC, species2=DRAGONAIR, **NO_CRITICAL)], {
        "none": lambda p, *t: fairies(p) == ((0, 0), (21, 21)) and normal_tackle(*t),
        "as_later": lambda p, *t: fairies(p) == ((10, 10), (21, 10)) and normal_tackle(*t),
        "keep_normal": lambda p, *t: fairies(p) == ((0, 10), (21, 10)) and normal_tackle(*t),
        "pixilate": lambda p, *t: fairies(p) == ((10, 10), (21, 10)) and fairy_tackle(*t)}),
    # 1P's Arbok gained 10 base Attack
    "pokemon.base_stats": ([Battle([SPLASH], [SPLASH], [FIRST])], {
        "final": lambda p: raw(p.orders()[0], 1, ATTACK) == 234,
        "latest": lambda p: raw(p.orders()[0], 1, ATTACK) > 234}),
    # (the timer's rolls follow no rule; the shared list is for two players, which these battles don't have)
    "random.generator": ([Battle([TACKLE], [TACKLE], [FIRST] * 4, rolls=1)], {
        "ten_bytes": lambda p: follows(p.rolls, 10),
        "timer_mix": lambda p: len(set(p.rolls)) > 20 and not any(follows(p.rolls, n) for n in (9, 10))
        and p.rolls not in (one_number(p.seed, len(p.rolls)), high_quality(p.seed, len(p.rolls))),
        "one_number": lambda p: len(p.rolls) > 30 and p.rolls == one_number(p.seed, len(p.rolls)),
        "high_quality": lambda p: len(p.rolls) > 30 and p.rolls == high_quality(p.seed, len(p.rolls))}),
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
