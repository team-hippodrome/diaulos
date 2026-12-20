#!/usr/bin/env python3 -I
"""Turns a Pokémon Showdown Gen 2 battle log into a Mobile Stadium "Battle Data" record that the game's own Watch
Battle plays back, plus a steering file that makes the battle's random rolls come out as they did on Showdown.

Usage: tools/showdown_replay/showdown_to_mobile.py <replay .html or .log> <cart save>
         [--hidden-power p2:Cloyster=Electric ...] [--seed 0x...]

Writes <cart save>.mobile (the cart's Mobile Stadium data: one Battle Data team holding both trainers, their teams and
the battle's commands) and <cart save>.mobile.steer (read by src/port/replay_steer.c when that record is watched).
Put the cart save in the Transfer Pak, turn Mobile Stadium on, then MOBILE STADIUM -> Battle Data -> Watch Battle.

What the record holds, as the Japanese Mobile Stadium's own battle records do (fragment 79 playback, D_841951F0[0x9C2]
== 2): the two teams, the seed of the battle's random numbers, and one command byte per command phase (high nibble
1P, low nibble 2P: 0-3 a move slot, 4 + row a switch, F nothing asked). The game replays the commands; Showdown's
random rolls are not the game's, so the steering file tells the port what each roll has to give (see replay_steer.c).
The record holds 103 command phases; the steering file repeats every phase's commands (C lines) so the port plays
battles up to the game's phase counter limit of 255. A 6-against-6 battle uses the port's extension of the record
(part byte 0x1D3 = how many are brought, 1-6, with that many order bytes from 0x1D4; retail records hold 3 order
bytes and a zero there). Pokémon the log never showed (a forfeit before the whole team came out) are left out.

Showdown only reveals what was used: unrevealed moves are left empty and unrevealed items are none (except the
items in SIGNATURE_ITEMS, such as Marowak's Thick Club, which never show in a log). Levels come from
the log (100 when it names none), DVs and Stat Exp are the maximum (Showdown's Gen 2 defaults), happiness 255
(Return) and every move has 3 PP Ups. A Hidden Power's type is the first of HP_PREFERENCE that gives every
effectiveness message the log shows (or --hidden-power), and its DVs are the highest that give that type.
"""
import argparse
import html
import math
import os
import re
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))

# experience at level n (pret/pokecrystal engine/pokemon/experience.asm GrowthRates: a/b n^3 + c n^2 + d n + e)
GROWTH = {
    "GROWTH_MEDIUM_FAST": (1, 1, 0, 0, 0), "GROWTH_SLIGHTLY_FAST": (3, 4, 10, 0, -30),
    "GROWTH_SLIGHTLY_SLOW": (3, 4, 20, 0, -70), "GROWTH_MEDIUM_SLOW": (6, 5, -15, 100, -140),
    "GROWTH_FAST": (4, 5, 0, 0, 0), "GROWTH_SLOW": (5, 4, 0, 0, 0),
}
# Gen 2 gender: female when the Attack DV is at most this (pret/pokecrystal GetGender); None = fixed or genderless
GENDER_MAX_FEMALE_ATK = {"GENDER_F0": -1, "GENDER_F12_5": 1, "GENDER_F25": 3, "GENDER_F50": 7, "GENDER_F75": 11,
                         "GENDER_F100": 15, "GENDER_UNKNOWN": None}
# Hidden Power type n = (Attack DV & 3) << 2 | (Defense DV & 3), in this order (pret/pokecrystal HiddenPowerDamage)
HP_TYPES = ["FIGHTING", "FLYING", "POISON", "GROUND", "ROCK", "BUG", "GHOST", "STEEL", "FIRE", "WATER", "GRASS",
            "ELECTRIC", "PSYCHIC", "ICE", "DRAGON", "DARK"]
# the order a Hidden Power type is guessed in when the log allows several (the usual Gen 2 OU choices first)
HP_PREFERENCE = ["ICE", "ELECTRIC", "GRASS", "FIRE", "BUG", "WATER", "FIGHTING", "GROUND", "ROCK", "FLYING", "DARK",
                 "GHOST", "PSYCHIC", "STEEL", "DRAGON", "POISON"]
MOVE_ALIASES = {"FEINTATTACK": "FAINTATTACK", "HIGHJUMPKICK": "HIJUMPKICK", "VISEGRIP": "VICEGRIP",
                "PSYCHIC": "PSYCHICM", "SMELLINGSALT": "SMELLINGSALTS"}
ITEM_ALIASES = {"BRIGHTPOWDER": "BRIGHTPOWDER", "TWISTEDSPOON": "TWISTEDSPOON", "BLACKGLASSES": "BLACKGLASSES"}
# items a Pokemon holds when the log never shows one: the ones it is only ever used with (the log cannot reveal them)
SIGNATURE_ITEMS = {"MAROWAK": "Thick Club", "CUBONE": "Thick Club", "PIKACHU": "Light Ball", "FARFETCHD": "Stick"}
PROTECT_MOVES = ("Protect", "Detect", "Endure")
RAMPAGE_MOVES = ("Outrage", "Thrash", "Petal Dance")
CALLING_MOVES = ("Metronome", "Mirror Move")   # the moves they call are not the caller's own
# random outcomes the steering does not force yet: the replay may drift after one of these
UNSTEERED = {"Present": "Present's power", "Magnitude": "Magnitude's power", "Psywave": "Psywave's damage",
             "Metronome": "Metronome's move", "Encore": "Encore's length", "Disable": "Disable's length",
             "Bide": "Bide's length", "Spite": "Spite's PP loss", "Wrap": "Wrap's length", "Bind": "Bind's length",
             "Fire Spin": "Fire Spin's length", "Whirlpool": "Whirlpool's length", "Clamp": "Clamp's length",
             "Beat Up": "Beat Up's damage", "Triple Kick": "Triple Kick's hits"}

COMMAND_SLOTS = 103  # the record's command bytes (+4 .. +0x6A); +0x6B holds how many were played
MAX_PHASES = 255     # D_8419527C stops at 255 (Battle_UpdatePhase)
NONE = 0xF           # command nibble of a side the game does not ask (locked into a move, nothing to replace)


def key(name):
    return re.sub(r"[^A-Z0-9]", "", name.upper())


def load_data():
    species, moves, items, chart = {}, {}, {}, {}
    for line in open(os.path.join(HERE, "gen2.tsv"), encoding="utf-8"):
        if line.startswith("#"):
            continue
        f = line.rstrip("\n").split("\t")
        if f[0] == "species":
            species[key(f[2])] = dict(id=int(f[1]), name=f[2], growth=f[3], gender=f[4], types=(f[5], f[6]))
        elif f[0] == "move":
            moves[key(f[2])] = dict(id=int(f[1]), name=f[2], pp=int(f[3]), type=f[4], power=int(f[5]),
                                    effect=f[6], chance=int(f[7]))
        elif f[0] == "item":
            items[key(f[2])] = int(f[1])
        elif f[0] == "matchup":
            chart[(f[1], f[2])] = {"SUPER_EFFECTIVE": 2.0, "NOT_VERY_EFFECTIVE": 0.5, "NO_EFFECT": 0.0}[f[3]]
    return species, moves, items, chart


def gb_text(s, size):
    """Game Boy characters (0x50-terminated, padded with 0x50)."""
    out = bytearray()
    for ch in s:
        if "A" <= ch <= "Z":
            out.append(0x80 + ord(ch) - ord("A"))
        elif "a" <= ch <= "z":
            out.append(0xA0 + ord(ch) - ord("a"))
        elif "0" <= ch <= "9":
            out.append(0xF6 + ord(ch) - ord("0"))
        elif ch == " ":
            out.append(0x7F)
        elif ch in "?!.-":
            out.append({"?": 0xE6, "!": 0xE7, ".": 0xE8, "-": 0xE3}[ch])
    out = out[: size - 1]
    return bytes(out + b"\x50" * (size - len(out)))


def read_log(path):
    text = open(path, encoding="utf-8").read()
    m = re.search(r'class="battle-log-data">(.*?)</script>', text, re.S)
    if m:
        text = html.unescape(m.group(1))
    return [l.replace("\\/", "/") for l in text.split("\n")]


def hp_percent(field):
    """Showdown's HP field ("53/100", "0 fnt", "250/383 par") as Showdown's percentage."""
    hp = re.match(r"(\d+)(?:/(\d+))?", field.split()[0])   # older logs add a colour letter: "62/100y"
    if hp.group(2) is None:
        return int(hp.group(1))
    h, m = int(hp.group(1)), int(hp.group(2))
    if m == 100:
        return h
    p = math.ceil(100 * h / m)
    return 99 if p == 100 and h < m else p


class Mon:
    def __init__(self, side, name, details):
        self.side = side
        self.name = name                    # Showdown's nickname
        parts = [p.strip() for p in details.split(",")]
        self.species = parts[0]
        self.gender = next((p for p in parts[1:] if p in ("M", "F")), None)
        self.level = next((int(p[1:]) for p in parts[1:] if re.fullmatch(r"L\d+", p)), 100)
        self.moves = []
        self.item = None                    # what it held at the start of the battle (None: not revealed)
        self.item_known = False             # its starting item is known (an item, or nothing because it stole one)
        self.hp_type = None
        self.hp_evidence = []               # (target species, effectiveness) of its Hidden Powers

    def use(self, move, warnings):
        if move not in self.moves:
            if len(self.moves) == 4:
                warnings.append("%s %s used a fifth move (%s): ignored" % (self.side, self.species, move))
                return 0
            self.moves.append(move)
        return self.moves.index(move)

    def reveal_item(self, item):
        if not self.item_known:
            self.item, self.item_known = item, True


def other(side):
    return "p2" if side == "p1" else "p1"


class Replay:
    """One pass over the log: the teams, the command phases and what each action's rolls gave."""

    def __init__(self, db):
        self.species_db, self.move_db, self.item_db, self.chart = db
        self.names = {}
        self.teams = {"p1": [], "p2": []}
        self.by_name = {}
        self.active = {}
        self.phases = []        # [p1 nibble, p2 nibble] per command phase
        self.labels = []        # what each phase is (for the steering file)
        self.actions = {}       # (phase, side) -> what the log shows of that side's action
        self.orders = {}        # phase -> side that moved first
        self.frozen = set()
        self.warnings = []
        self.rampage = {}       # side -> [first action, turns]

    def mon(self, ident, details=None):
        side, nick = ident.split(":", 1)
        side, nick = side[:2], nick.strip()
        k = (side, nick)
        if k not in self.by_name:
            if details is None:
                sys.exit("unknown Pokemon %s" % ident)
            m = Mon(side, nick, details)
            self.by_name[k] = m
            self.teams[side].append(m)
            if len(self.teams[side]) > 6:
                sys.exit("%s has more than 6 Pokemon" % side)
        return self.by_name[k]

    def row(self, m):
        return self.teams[m.side].index(m)

    def move(self, name):
        k = key(name)
        k = MOVE_ALIASES.get(k, k)
        if k not in self.move_db:
            sys.exit("unknown move %s" % name)
        return self.move_db[k]

    def act(self, side, phase=None):
        a = self.actions.setdefault((self.cur if phase is None else phase, side), {})
        a.setdefault("turn", self.turn)
        return a

    def new_phase(self, label, p1=None, p2=None):
        self.phases.append([p1, p2])
        self.labels.append(label)
        self.cur = len(self.phases) - 1
        return self.cur

    def end_rampage(self, side):
        r = self.rampage.pop(side, None)
        if r and r[1] >= 2:
            r[0]["ramp"] = min(r[1] - 1, 2)

    def end_turn(self, final=False):
        t = self.turn_state
        if t is None:
            return
        cmd = self.phases[t["phase"]]
        for i, s in enumerate(("p1", "p2")):
            if cmd[i] is None:
                cmd[i] = 0     # a side that fainted before it could act still chose something: its first slot
        if cmd[0] < 4 and cmd[1] < 4 or cmd[0] == NONE or cmd[1] == NONE:
            if t["first"] is not None and cmd[0] not in range(4, 10) and cmd[1] not in range(4, 10):
                self.orders[t["phase"]] = t["first"]
        for s in ("p1", "p2"):
            if s not in t["ramp_moved"]:
                self.end_rampage(s)
        if (t["pending"] or t["fainted"]) and not final:
            self.warnings.append("turn %d: a faint without a replacement" % self.turn)
        self.turn_state = None

    def run(self, lines):
        self.turn = 0
        self.cur = None
        self.turn_state = None
        gen = None
        for line in lines:
            f = line.split("|")
            if len(f) < 2:
                continue
            tag = f[1]
            if tag == "gen":
                gen = int(f[2])
                if gen != 2:
                    sys.exit("a Gen %d battle: only Gen 2 battles can be watched in Stadium 2" % gen)
            elif tag == "player" and len(f) > 3 and f[3]:
                self.names[f[2]] = f[3]
            elif tag == "turn":
                self.end_turn()
                self.turn = int(f[2])
                self.turn_state = dict(phase=self.new_phase("turn %d" % self.turn), first=None, actor=None,
                                       fainted=set(), pending={}, from_cant=set(), bp=None, last_move=None,
                                       ramp_moved=set())
            elif tag in ("win", "tie"):
                break
            else:
                self.line(tag, f, line)
        self.end_turn(final=True)
        # a last turn in which nothing was chosen (a forfeit or a timer loss)
        while self.phases and self.phases[-1] == [0, 0] and not any(k[0] == len(self.phases) - 1 for k in self.actions):
            self.phases.pop()
            self.labels.pop()
        if gen is None:
            self.warnings.append("the log names no generation (expected |gen|2)")

    def line(self, tag, f, raw):
        t = self.turn_state
        side = f[2][:2] if len(f) > 2 and f[2][:2] in ("p1", "p2") else None
        frm = next((x for x in f[3:] if x.startswith("[from]")), "")
        if tag in ("switch", "drag") and side:
            m = self.mon(f[2], f[3])
            if t is not None:
                cmd = self.phases[t["phase"]]
                i = 0 if side == "p1" else 1
                if tag == "drag":
                    if t["actor"]:
                        self.act(t["actor"])["drag"] = self.row(m)
                elif side in t["fainted"]:
                    t["pending"][side] = 4 + self.row(m)
                    t["fainted"].discard(side)
                    if not t["fainted"]:
                        p = t["pending"]
                        self.new_phase("turn %d replacement" % self.turn, p.get("p1", NONE), p.get("p2", NONE))
                        t["pending"] = {}
                elif t["bp"] == side:
                    # Baton Pass: the passing side picks who comes in, in a command phase of its own
                    self.new_phase("turn %d Baton Pass" % self.turn, 4 + self.row(m) if i == 0 else NONE,
                                   4 + self.row(m) if i == 1 else NONE)
                    t["bp"] = None
                elif cmd[i] is None:
                    cmd[i] = 4 + self.row(m)
                else:
                    self.warnings.append("turn %d: %s switched to %s without a command for it" % (self.turn, side, m.name))
                self.end_rampage(side)
            self.active[side] = m
            return
        if t is None:
            # before the first turn: items that act on switching in (Berserk Gene)
            if tag == "-enditem" and side and len(f) > 3:
                self.active[side].reveal_item(f[3])
            elif tag in ("-boost", "-heal", "-damage") and side and "[from] item:" in frm:
                self.active[side].reveal_item(frm.split("item:", 1)[1].strip())
            return
        cmd = self.phases[t["phase"]]
        i = 0 if side == "p1" else 1
        actor = t["actor"]
        if tag == "cant" and side:
            t["actor"] = side
            a = self.act(side)
            if t["first"] is None:
                t["first"] = side
            reason = f[3] if len(f) > 3 else ""
            if reason == "slp":
                a["sleep"] = "s"
            elif reason == "par":
                a["para"] = 1
            elif reason == "flinch":
                self.act(other(side))["eff"] = 1     # the other side's move made it flinch
            elif reason == "Attract":
                a["love"] = 1
            if reason == "recharge":
                if cmd[i] is None:
                    cmd[i] = NONE
            elif cmd[i] is None:
                cmd[i] = 0
                t["from_cant"].add(side)
            if side in self.rampage:
                self.end_rampage(side)
        elif tag == "move" and side:
            m = self.active[side]
            name = f[3]
            a = self.act(side)
            if "lockedmove" in frm:
                t["actor"] = side
                if t["first"] is None:
                    t["first"] = side
                if cmd[i] is None or side in t["from_cant"]:
                    cmd[i] = NONE
                    t["from_cant"].discard(side)
                a["move"] = name
                if side in self.rampage and self.rampage[side][2] == name:
                    self.rampage[side][1] += 1
                    t["ramp_moved"].add(side)
            elif frm and any(c in frm for c in ("Sleep Talk",) + CALLING_MOVES):
                if "Sleep Talk" in frm:
                    m.use(name, self.warnings)
                    a["call"] = self.move(name)["id"]
                a.setdefault("move", name)
            else:
                # its own move (also "[from] Pursuit": Pursuit hitting a Pokemon that switches out)
                t["actor"] = side
                if t["first"] is None:
                    t["first"] = side
                slot = m.use(name, self.warnings) if name != "Struggle" else 0
                if cmd[i] is None or side in t["from_cant"]:
                    cmd[i] = slot
                    t["from_cant"].discard(side)
                a["move"] = name
                if name == "Baton Pass":
                    t["bp"] = side
                if name in PROTECT_MOVES:
                    a["prot"] = 1
                if name in RAMPAGE_MOVES:
                    # Gen 2 logs show the locked turns as plain uses of the move
                    r = self.rampage.get(side)
                    if r and r[2] == name:
                        r[1] += 1
                    else:
                        self.end_rampage(side)
                        self.rampage[side] = [a, 1, name]
                    t["ramp_moved"].add(side)
                if name in UNSTEERED:
                    self.warnings.append("turn %d: %s (not steered yet)" % (self.turn, UNSTEERED[name]))
            t["last_move"] = (side, name)
            if "[miss]" in f:
                a["hit"] = 0
            if len(f) > 4 and f[4][:2] in ("p1", "p2") and f[4][:2] != side:
                a["target"] = self.active.get(f[4][:2])
                if name == "Hidden Power":
                    a["hp_user"] = m
                    m.hp_evidence.append([a["target"], "normal"])
        elif tag == "-miss" and actor:
            self.act(actor)["hit"] = 0
        elif tag == "-crit" and actor:
            self.act(actor)["crit"] = 1
        elif tag in ("-supereffective", "-resisted", "-immune") and actor and side and side != actor:
            a = self.act(actor)
            if "hp_user" in a and a["hp_user"].hp_evidence:
                a["hp_user"].hp_evidence[-1][1] = {"-supereffective": "se", "-resisted": "nve", "-immune": "immune"}[tag]
        elif tag == "-damage" and side:
            if "confusion" in frm:
                self.act(side)["confhit"] = 1
            elif not frm and actor and side != actor:
                self.act(actor).setdefault("hp", hp_percent(f[3]))
            if "[from] item:" in frm:
                self.active[side].reveal_item(frm.split("item:", 1)[1].strip())
        elif tag == "-heal" and side and "[from] item:" in frm:
            self.active[side].reveal_item(frm.split("item:", 1)[1].strip())
        elif tag == "-status" and side:
            if f[3] == "frz":
                self.frozen.add(side)
            if not frm and actor and side != actor:
                a = self.act(actor)
                a["eff"] = 1
                if a.get("move") == "Tri Attack" and f[3] in ("par", "frz", "brn"):
                    a["tri"] = {"par": 1, "frz": 2, "brn": 3}[f[3]]
                if f[3] == "slp":
                    a["slp"] = 1     # a sleep move landed (Stadium 2's own Sleep Clause also counts Rest)
        elif tag == "-curestatus" and side and len(f) > 3:
            if f[3] == "slp" and "[msg]" in f:
                self.act(side)["sleep"] = "w"
            elif f[3] == "frz":
                lm = t["last_move"]
                fire = lm and lm[0] != side and self.move(lm[1])["type"] == "FIRE" and actor == lm[0]
                if not fire and "[from]" not in raw:
                    self.act(side)["thaw"] = 1
                self.frozen.discard(side)
        elif tag == "-cureteam" and side:
            self.frozen.discard(side)
        elif tag == "-activate" and side and len(f) > 3:
            what = f[3]
            if what == "confusion":
                # the confused Pokemon's action starts here (it may hurt itself and not move)
                t["actor"] = side
                if t["first"] is None:
                    t["first"] = side
                self.act(side)["conf"] = "s"
                self.act(side).setdefault("confhit", 0)
            elif what == "move: Attract":
                self.act(side).setdefault("love", 0)
            elif what.startswith("item: "):
                self.active[side].reveal_item(what[6:])
                if what == "item: Focus Band" and actor and actor != side:
                    self.act(actor)["band"] = 1
            elif what in ("Substitute", "move: Substitute") and "[damage]" in f and actor and actor != side:
                self.act(actor)["sub"] = 0
        elif tag == "-end" and side and len(f) > 3:
            what = f[3]
            if what == "confusion" and "[silent]" not in f:
                t["actor"] = side
                if t["first"] is None:
                    t["first"] = side
                self.act(side)["conf"] = "w"
            elif what in ("Substitute", "move: Substitute") and actor and actor != side:
                self.act(actor)["sub"] = 1
        elif tag == "-fail" and side and actor == side:
            a = self.act(side)
            if a.get("move") in PROTECT_MOVES:
                a["prot"] = 0
        elif tag == "-hitcount" and actor and len(f) > 3:
            self.act(actor)["hits"] = int(f[3])
        elif tag == "-start" and side and len(f) > 3:
            if "confusion" in f[3] and "[fatigue]" not in f and not frm and actor and side != actor:
                self.act(actor)["eff"] = 1
            if "confusion" in f[3] and "[fatigue]" in f:
                self.end_rampage(side)
        elif tag in ("-unboost", "-boost") and side and actor and not frm:
            a = self.act(actor)
            mv = self.move(a["move"]) if "move" in a else None
            if mv and mv["power"] > 0 and mv["chance"] > 0 and (side != actor) == (tag == "-unboost"):
                a["eff"] = 1
        elif tag == "-item" and side:
            if "Thief" in frm:
                thief = self.active[side]
                victim = None
                for x in f[4:]:
                    if x.startswith("[of] "):
                        victim = self.mon(x[5:])
                if victim is not None:
                    victim.reveal_item(f[3])
                thief.reveal_item(None)          # it held nothing, or Thief would have failed
                self.act(side)["eff"] = 1
            else:
                self.active[side].reveal_item(f[3])
        elif tag == "-enditem" and side and len(f) > 3:
            if "Thief" not in frm:
                self.active[side].reveal_item(f[3])
        elif tag == "-transform" and side:
            self.warnings.append("turn %d: Transform: the moves it used after it are not supported" % self.turn)
        elif tag == "upkeep":
            for s in sorted(self.frozen):
                self.act(s).setdefault("thaw", 0)
        elif tag == "faint" and side:
            t["fainted"].add(side)
            self.frozen.discard(side)
            self.end_rampage(side)

    # ---- Hidden Power ----
    def effectiveness(self, ty, target):
        sp = self.species_by_mon(target)
        mult = 1.0
        for d in set(sp["types"]):
            mult *= self.chart.get((ty, d), 1.0)
        return "immune" if mult == 0 else "se" if mult > 1 else "nve" if mult < 1 else "normal"

    def species_by_mon(self, m):
        sp = self.species_db.get(key(m.species))
        if sp is None:
            sys.exit("unknown species %s" % m.species)
        return sp

    def guess_hidden_power(self, m):
        if m.hp_type:
            return
        fits = [ty for ty in HP_PREFERENCE
                if all(self.effectiveness(ty, tgt) == eff for tgt, eff in m.hp_evidence if tgt is not None)]
        if not fits:
            self.warnings.append("%s %s: no Hidden Power type gives the log's messages, using Ice" % (m.side, m.species))
            fits = ["ICE"]
        m.hp_type = fits[0]
        if len(fits) > 1 and m.hp_evidence:
            self.warnings.append("%s %s: Hidden Power could be %s; using %s" % (
                m.side, m.species, "/".join(x.title() for x in fits[:6]), fits[0].title()))


def build(args):
    db = load_data()
    r = Replay(db)
    r.run(read_log(args.log))
    species_db, move_db, item_db, _ = db
    for spec in args.hidden_power or []:
        side, rest = spec.split(":", 1)
        sp, ty = rest.split("=")
        for m in r.teams[side]:
            if key(m.species) == key(sp) or key(m.name) == key(sp):
                m.hp_type = ty.upper()
    for side in r.teams.values():
        for m in side:
            if "Hidden Power" in m.moves:
                r.guess_hidden_power(m)
            if not m.item_known and key(m.species) in SIGNATURE_ITEMS:
                m.item = SIGNATURE_ITEMS[key(m.species)]
    phases = r.phases
    if len(phases) > MAX_PHASES:
        r.warnings.append("%d command phases: the game counts to %d, so the watch stops at %s" % (
            len(phases), MAX_PHASES, r.labels[MAX_PHASES - 1]))
        phases = phases[:MAX_PHASES]
    if not phases:
        sys.exit("no turns in the log")

    # Focus Band: never unless the log shows it, for a Pokemon known to hold one
    for (ph, s), a in r.actions.items():
        tgt = a.get("target")
        if tgt is not None and tgt.item == "Focus Band":
            a.setdefault("band", 0)

    # ---- the record ----
    def entry(m, tid, ot):
        sp = r.species_by_mon(m)
        atk, df, spd, spc = 15, 15, 15, 15
        if "Hidden Power" in m.moves:
            n = HP_TYPES.index(m.hp_type)
            atk, df = 12 + (n >> 2), 12 + (n & 3)
        lim = GENDER_MAX_FEMALE_ATK[sp["gender"]]
        if m.gender == "F" and lim is not None and atk > lim:
            atk = lim   # keeps the Hidden Power top bit only when lim >= 8
            r.warnings.append("%s %s: female, Attack DV lowered to %d" % (m.side, m.species, atk))
        mv = [r.move(x) for x in m.moves] + [None] * (4 - len(m.moves))
        e = bytearray(60)
        e[0] = sp["id"]
        if m.item:
            k = key(m.item)
            k = ITEM_ALIASES.get(k, k)
            if k in item_db:
                e[1] = item_db[k]
            else:
                r.warnings.append("%s %s: unknown item %s, holding nothing" % (m.side, m.species, m.item))
        for i, x in enumerate(mv):
            e[2 + i] = x["id"] if x else 0
            if x:
                e[0x18 + i] = 0xC0 | (x["pp"] + 3 * min(x["pp"] // 5, 7))
        struct.pack_into("<H", e, 6, tid)
        a, b, c, d, k0 = GROWTH[sp["growth"]]
        n = m.level
        struct.pack_into("<I", e, 8, max(0, n ** 3 * a // b + c * n * n + d * n + k0))
        for i in range(5):
            struct.pack_into("<H", e, 0xC + 2 * i, 65535)
        struct.pack_into("<H", e, 0x16, atk << 12 | df << 8 | spd << 4 | spc)
        e[0x1C] = 255        # happiness (Return)
        e[0x1D] = m.level
        nick = m.name if len(m.name) <= 10 and gb_text(m.name, 11)[0] != 0x50 else sp["name"].replace("_", " ")
        if nick != m.name:
            r.warnings.append("%s %s: nickname %r does not fit, using the species name" % (m.side, m.species, m.name))
        e[0x24:0x2F] = gb_text(nick, 11)
        e[0x30:0x3B] = gb_text(ot, 11)
        return bytes(e)

    record = bytearray(1168)
    for p, side in enumerate(("p1", "p2")):
        trainer = r.names.get(side, side)
        short = re.sub(r"[^A-Za-z0-9]", "", trainer)[:7] or ("P%d" % (p + 1))
        tid = zlib.crc32(trainer.encode()) & 0xFFFF
        part = bytearray(476)
        part[0:11] = gb_text(short, 11)
        part[11] = 0x40                      # as fragment7_cart.c's parts
        part[12] = 1
        part[13:13 + len(short)] = short.encode()
        struct.pack_into("<H", part, 0x24, tid)
        for i in range(6):
            if i < len(r.teams[side]):
                part[0x28 + i * 60: 0x28 + (i + 1) * 60] = entry(r.teams[side][i], tid, short)
            else:
                # a Pokemon the log never showed: an empty row, its names terminated (the Battle Data screen prints them)
                part[0x28 + i * 60 + 0x24: 0x28 + i * 60 + 0x3B] = b"\x50" * 0x17
        n = len(r.teams[side])
        part[0x1D3] = n                      # the port's extension (73C80.c): bring every Pokemon the log showed
        for i in range(n):
            part[0x1D4 + i] = i
        record[p * 476:(p + 1) * 476] = part
    rec = bytearray(0x6C)
    struct.pack_into("<I", rec, 0, args.seed)
    for i in range(COMMAND_SLOTS):
        a, b = phases[i] if i < len(phases) else (NONE, NONE)
        rec[4 + i] = (a & 0xF) << 4 | (b & 0xF)
    rec[0x6B] = min(len(phases), COMMAND_SLOTS)
    record[0x3B8:0x424] = rec
    # the rules: a custom set (mode 0x10 reads it from the record): any species, level 100, six Pokemon, held items
    rule = bytearray(0x44)
    rule[0:8] = b"GEN2 OU\x00"
    rule[0x14:0x34] = b"\xff" * 31 + b"\xe0"
    struct.pack_into("<hBBHHhhI", rule, 0x34, 0xE, 1, 100, 600, 10, 1, -1, 0xAFFF0000)
    record[0x424:0x468] = rule
    struct.pack_into("<HH", record, 0x488, 0x10, 0)

    dld = bytearray(0x1000)
    dld[0] = 1       # one team
    dld[0x180:0x180 + 1168] = record
    ptp = bytes(0x220)
    blob = bytes(dld) + ptp
    head = bytearray(0x40)
    struct.pack_into("<IIII", head, 0, 0x424D5350, 1, 0x1000, 0x220)
    head[0x10] = 0
    struct.pack_into("<I", head, 0x14, zlib.crc32(blob))
    with open(args.save + ".mobile", "wb") as o:
        o.write(bytes(head) + blob)

    keys = ("sleep", "para", "hit", "crit", "hp", "eff", "call", "drag", "slp", "conf", "confhit", "love", "thaw",
            "prot", "band", "hits", "ramp", "sub", "tri")
    defaults = {"sleep": "-", "para": 0, "hit": 1, "crit": 0, "eff": 0}
    steer = []
    for i, (a, b) in enumerate(phases):
        steer.append("C %d %X %X  # %s" % (i, a, b, r.labels[i]))
    steer.append("N %d" % len(phases))
    for ph in sorted(r.orders):
        if ph < len(phases):
            steer.append("O %d %d" % (ph, 0 if r.orders[ph] == "p1" else 1))
    for (ph, s), a in sorted(r.actions.items(), key=lambda kv: (kv[0][0], kv[0][1])):
        if ph >= len(phases):
            continue
        vals = []
        for k in keys:
            v = a.get(k, defaults.get(k))
            if v is not None:
                vals.append("%s=%s" % (k, v))
        steer.append("A %d %d %s  # turn %d %s %s" % (ph, 0 if s == "p1" else 1, " ".join(vals), a["turn"], s,
                                                     a.get("move", "-")))
    with open(args.save + ".mobile.steer", "w", encoding="utf-8") as o:
        o.write("# Showdown replay steering for the Mobile Stadium record (tools/showdown_replay)\n")
        o.write("# %s vs %s, %d command phases\n" % (r.names.get("p1"), r.names.get("p2"), len(phases)))
        o.write("S %u\n" % args.seed)
        o.write("\n".join(steer) + "\n")
    for side in ("p1", "p2"):
        print("%s %s:" % (side, r.names.get(side)))
        for m in r.teams[side]:
            print("  %-10s %-10s L%-3d %-13s %s%s" % (m.name[:10], m.species, m.level, m.item or "-", ", ".join(m.moves),
                                                    " (HP %s)" % m.hp_type.title() if m.hp_type else ""))
    print("%d command phases (%d turns), %d actions" % (len(phases), r.turn, len(r.actions)))
    for w in r.warnings:
        print("warning:", w)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("log")
    ap.add_argument("save")
    ap.add_argument("--hidden-power", action="append", help="SIDE:SPECIES=TYPE, e.g. p2:Cloyster=Electric")
    ap.add_argument("--seed", type=lambda v: int(v, 0), default=0x53484457)
    build(ap.parse_args())


if __name__ == "__main__":
    main()
