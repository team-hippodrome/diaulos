#!/usr/bin/env python3 -I
"""Synthetic Game Boy battery saves (Red/Blue/Yellow and Gold/Silver/Crystal) for the Transfer Pak replays.

Usage: tools/gb_saves.py --all [out dir]     write every preset below (default: replays/gb/)
       tools/gb_saves.py --list              the presets
       tools/gb_saves.py <preset> <out.sav>  write one preset

Every save is 32 KiB with valid checksums and holds only what Pokemon Stadium 2 reads from a cartridge: names, trainer
id, party, boxes, bag and PC items, Pokedex flags (Gen 1), the event bit the Lab needs, and (Gen 2) the current box and
the item pockets. There is no ROM data in them. The overworld state is not a real one, so the Game Boy game itself
may not continue from these saves (GB Tower only needs them to boot and to be read by Stadium).

A Pokemon is "SPECIES:LEVEL[,moves=a/b/c/d][,dv=0xAAAA][,nick=NAME][,ot=NAME][,status=N][,hp=N][,item=N]"
(species name or dex number; moves are ids, 0 = none; item is Gen 2 only).
The layout comes from Stadium 2's own save reader (game/src/585D0.c) and the Gen 1 / Gen 2 disassemblies.
"""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

CHARS = {c: 0x80 + i for i, c in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ")}
CHARS.update({c: 0xA0 + i for i, c in enumerate("abcdefghijklmnopqrstuvwxyz")})
CHARS.update({str(d): 0xF6 + d for d in range(10)})
CHARS.update({" ": 0x7F, "-": 0xE3, "?": 0xE6, "!": 0xE7, ".": 0xE8})

# name: internal id (Gen 1), dex, hp, atk, def, spd, spc, type1, type2, catch rate, growth, moves
# growth: 0 medium fast, 3 medium slow, 4 fast, 5 slow. Base stats of the less common species are approximations
# (Stadium only reads the numbers the save holds).
_T = {"NORMAL": 0, "FIGHT": 1, "FLY": 2, "POISON": 3, "GROUND": 4, "ROCK": 5, "BUG": 7, "GHOST": 8, "FIRE": 0x14,
      "WATER": 0x15, "GRASS": 0x16, "ELEC": 0x17, "PSY": 0x18, "ICE": 0x19, "DRAGON": 0x1A}
_S = """
BULBASAUR 99 1 45 49 49 45 65 GRASS POISON 45 3 33/45/73/22
IVYSAUR 09 2 60 62 63 60 80 GRASS POISON 45 3 33/45/73/22
VENUSAUR 9A 3 80 82 83 80 100 GRASS POISON 45 3 33/45/73/22
CHARMANDER B0 4 39 52 43 65 50 FIRE FIRE 45 3 10/45/52/43
CHARMELEON B2 5 58 64 58 80 65 FIRE FIRE 45 3 10/45/52/43
CHARIZARD B4 6 78 84 78 100 85 FIRE FLY 45 3 10/45/52/43
SQUIRTLE B1 7 44 48 65 43 50 WATER WATER 45 3 33/39/145/55
WARTORTLE B3 8 59 63 80 58 65 WATER WATER 45 3 33/39/145/55
BLASTOISE 1C 9 79 83 100 78 85 WATER WATER 45 3 33/39/145/55
CATERPIE 7B 10 45 30 35 45 20 BUG BUG 255 0 33/81/0/0
PIDGEY 24 16 40 45 40 56 35 NORMAL FLY 255 3 33/28/98/16
PIDGEOTTO 96 17 63 60 55 71 50 NORMAL FLY 120 3 33/28/98/16
RATTATA A5 19 30 56 35 72 25 NORMAL NORMAL 255 0 33/39/98/158
SPEAROW 05 21 40 60 30 70 31 NORMAL FLY 255 0 64/45/0/0
EKANS 6C 23 35 60 44 55 40 POISON POISON 255 0 35/43/0/0
PIKACHU 54 25 35 55 30 90 50 ELEC ELEC 190 0 84/45/86/98
RAICHU 55 26 60 90 55 100 90 ELEC ELEC 75 0 84/45/86/98
SANDSHREW 60 27 50 75 85 40 30 GROUND GROUND 255 0 10/28/0/0
NIDORAN_M 03 32 46 57 40 50 40 POISON POISON 235 3 33/43/0/0
CLEFAIRY 04 35 70 45 48 35 60 NORMAL NORMAL 150 4 1/45/0/0
VULPIX 52 37 38 41 40 65 65 FIRE FIRE 190 0 52/39/0/0
JIGGLYPUFF 64 39 115 45 20 20 25 NORMAL NORMAL 170 4 1/47/0/0
ZUBAT 6B 41 40 45 35 55 40 POISON FLY 255 0 141/48/0/0
ODDISH B9 43 45 50 55 30 75 GRASS POISON 255 3 71/230/0/0
MEOWTH 4D 52 40 45 35 90 40 NORMAL NORMAL 255 0 10/45/0/0
PSYDUCK 2F 54 50 52 48 55 50 WATER WATER 190 0 10/50/0/0
GROWLITHE 21 58 55 70 45 60 50 FIRE FIRE 190 5 44/46/0/0
POLIWAG 47 60 40 50 40 90 40 WATER WATER 255 3 145/0/0/0
ABRA 94 63 25 20 15 90 105 PSY PSY 200 3 100/0/0/0
MACHOP 6A 66 70 80 50 35 35 FIGHT FIGHT 180 3 2/43/0/0
GEODUDE A9 74 40 80 100 20 30 ROCK GROUND 255 3 33/111/0/0
PONYTA A3 77 50 85 55 90 65 FIRE FIRE 190 0 33/52/0/0
SLOWPOKE 25 79 90 65 65 15 40 WATER PSY 190 0 33/0/0/0
MAGNEMITE AD 81 25 35 70 45 95 ELEC ELEC 190 0 33/84/0/0
GASTLY 19 92 30 35 30 80 100 GHOST POISON 190 3 122/101/0/0
ONIX 22 95 35 45 160 70 30 ROCK GROUND 45 0 33/20/0/0
DROWZEE 30 96 60 48 45 42 90 PSY PSY 190 0 1/95/0/0
KRABBY 4E 98 30 105 90 50 25 WATER WATER 225 0 145/0/0/0
VOLTORB 06 100 40 30 50 100 55 ELEC ELEC 190 0 33/103/0/0
CUBONE 11 104 50 50 95 35 40 GROUND GROUND 190 0 39/45/0/0
KOFFING 37 109 40 65 95 35 60 POISON POISON 190 0 33/123/0/0
RHYHORN 12 111 80 85 95 25 30 GROUND ROCK 120 5 30/0/0/0
CHANSEY 28 113 250 5 5 50 105 NORMAL NORMAL 30 4 1/45/0/0
HORSEA 5C 116 30 40 70 60 70 WATER WATER 225 0 145/0/0/0
STARYU 1B 120 30 45 55 85 70 WATER WATER 225 5 33/106/0/0
SCYTHER 1A 123 70 110 80 105 55 BUG FLY 45 0 98/43/0/0
MAGIKARP 85 129 20 10 55 80 20 WATER WATER 255 5 150/0/0/0
GYARADOS 16 130 95 125 79 81 100 WATER FLY 45 5 44/37/0/0
LAPRAS 13 131 130 85 80 60 95 WATER ICE 45 5 55/45/0/0
DITTO 4C 132 48 48 48 48 48 NORMAL NORMAL 35 0 144/0/0/0
EEVEE 66 133 55 55 50 55 65 NORMAL NORMAL 45 0 33/28/0/0
PORYGON AA 137 65 60 70 40 75 NORMAL NORMAL 45 0 33/160/0/0
SNORLAX 84 143 160 110 65 30 65 NORMAL NORMAL 25 5 33/0/0/0
ARTICUNO 4A 144 90 85 100 85 125 ICE FLY 3 5 16/54/0/0
ZAPDOS 4B 145 90 90 85 100 125 ELEC FLY 3 5 65/84/0/0
MOLTRES 49 146 90 100 90 90 125 FIRE FLY 3 5 98/52/0/0
DRATINI 58 147 41 64 45 50 50 DRAGON DRAGON 45 5 35/43/0/0
DRAGONITE 42 149 91 134 95 80 100 DRAGON FLY 45 5 35/43/0/0
MEWTWO 83 150 106 110 90 130 154 PSY PSY 3 5 93/50/0/0
MEW 15 151 100 100 100 100 100 PSY PSY 45 3 1/0/0/0
"""
GEN1 = {}
for _l in _S.strip().splitlines():
    _p = _l.split()
    GEN1[_p[0]] = dict(sid=int(_p[1], 16), dex=int(_p[2]), base=[int(x) for x in _p[3:8]], t1=_T[_p[8]], t2=_T[_p[9]],
                       cr=int(_p[10]), growth=int(_p[11]), moves=[int(x) for x in _p[12].split("/")])
# Gen 2 only species (dex number, base stats, growth, moves)
GEN2_ONLY = {
    "CYNDAQUIL": (155, [39, 52, 43, 65, 60, 50], 3, [33, 43]), "TOTODILE": (158, [50, 65, 64, 43, 44, 48], 3, [10, 43]),
    "CHIKORITA": (152, [45, 49, 65, 45, 49, 65], 3, [33, 45]), "SENTRET": (161, [35, 46, 34, 20, 35, 45], 0, [33]),
    "HOOTHOOT": (163, [60, 30, 30, 50, 36, 56], 0, [33, 45]), "LEDYBA": (165, [40, 20, 30, 55, 40, 80], 4, [33]),
    "TOGEPI": (175, [35, 20, 65, 20, 40, 65], 4, [1, 118]), "MAREEP": (179, [55, 40, 40, 35, 65, 45], 3, [33, 45]),
    "MARILL": (183, [70, 20, 50, 40, 20, 50], 4, [33, 45]), "WOOPER": (194, [55, 45, 45, 15, 25, 25], 0, [55, 39]),
    "ESPEON": (196, [65, 65, 60, 110, 130, 95], 0, [33, 28]), "UMBREON": (197, [95, 65, 110, 65, 60, 130], 0, [33, 28]),
    "LUGIA": (249, [106, 90, 130, 110, 90, 154], 5, [93, 56]), "HO_OH": (250, [106, 130, 90, 90, 110, 154], 5, [93, 56]),
    "CELEBI": (251, [100, 100, 100, 100, 100, 100], 3, [93, 73]),
    "AIPOM": (190, [55, 70, 55, 85, 40, 55], 4, [10, 28]), "HERACROSS": (214, [80, 125, 75, 85, 40, 95], 5, [30, 43]),
    "SHUCKLE": (213, [20, 10, 230, 5, 10, 230], 4, [33, 45]), "PINECO": (204, [50, 65, 90, 15, 35, 35], 0, [33, 106]),
    "DUNSPARCE": (206, [100, 70, 70, 45, 65, 65], 0, [33, 45]), "QWILFISH": (211, [65, 95, 75, 85, 55, 55], 0, [33, 40]),
    "ARIADOS": (168, [70, 90, 70, 40, 60, 60], 0, [33, 40]), "SPINARAK": (167, [40, 60, 40, 30, 40, 40], 0, [33, 40]),
    "GLOOM": (44, [60, 65, 70, 40, 85, 75], 3, [71, 230]),
    "ENTEI": (244, [115, 115, 85, 100, 90, 75], 5, [93, 52]),
    "UNOWN": (201, [48, 72, 48, 48, 72, 48], 0, [237]), "SMEARGLE": (235, [55, 20, 35, 75, 20, 45], 4, [166]),
}
# Gen 1 PP of the moves used above (the rest 20)
PP = {1: 35, 10: 35, 16: 35, 20: 20, 22: 25, 28: 15, 30: 25, 33: 35, 35: 20, 37: 25, 39: 30, 43: 30, 44: 25, 45: 40,
      46: 20, 47: 15, 48: 20, 50: 20, 52: 25, 54: 10, 55: 25, 64: 35, 65: 20, 71: 25, 73: 10, 81: 40, 84: 30, 86: 20,
      93: 25, 95: 15, 98: 30, 100: 20, 101: 15, 103: 40, 106: 40, 111: 20, 118: 10, 122: 30, 123: 20, 141: 15, 144: 10,
      145: 30, 150: 40, 158: 15, 160: 20, 230: 15}


def text(s, n=11):
    out = [CHARS[c] for c in s.upper()][: n - 1] + [0x50]
    return bytes(out + [0x50] * (n - len(out)))


def exp_for(level, growth):
    n = level
    return {0: n ** 3, 3: max(0, int(6 * n ** 3 / 5 - 15 * n * n + 100 * n - 140)), 4: int(4 * n ** 3 / 5),
            5: int(5 * n ** 3 / 4)}.get(growth, n ** 3)


def species(name):
    """-> (key, entry): GEN1 entries by name or dex number; Gen 2 only names give a derived entry"""
    name = name.upper()
    if name.isdigit():
        for k, v in GEN1.items():
            if v["dex"] == int(name):
                return k, v
        raise KeyError(name)
    if name in GEN1:
        return name, GEN1[name]
    dex, base, growth, moves = GEN2_ONLY[name]
    return name, dict(sid=None, dex=dex, base=base, t1=0, t2=0, cr=45, growth=growth, moves=moves + [0] * 4)


def parse_mon(spec):
    head, *opts = spec.split(",")
    sp, level = head.split(":")
    o = dict(x.split("=", 1) for x in opts)
    key, s = species(sp)
    return key, s, int(level), o


def _stats(s, level, dvs, gen):
    atk, dfn, spd, spc = dvs
    hpdv = ((atk & 1) << 3) | ((dfn & 1) << 2) | ((spd & 1) << 1) | (spc & 1)
    b = s["base"]
    calc = lambda base, d: ((base + d) * 2) * level // 100 + 5
    if gen == 1:
        return [((b[0] + hpdv) * 2) * level // 100 + level + 10, calc(b[1], atk), calc(b[2], dfn), calc(b[3], spd),
                calc(b[4], spc)]
    # Gen 2 base list is hp, atk, def, spd, spatk, spdef
    return [((b[0] + hpdv) * 2) * level // 100 + level + 10, calc(b[1], atk), calc(b[2], dfn), calc(b[3], spd),
            calc(b[4], spc), calc(b[5], spc)]


def gen1_mon(spec, player, ot_id):
    """-> (33-byte box struct, 44-byte party struct, species id, dex, ot name, nick)"""
    key, s, level, o = parse_mon(spec)
    if s["sid"] is None:
        raise ValueError("%s is not a Gen 1 species" % key)
    dv = int(o.get("dv", "0xAAAA"), 0)
    dvs = (dv >> 12 & 15, dv >> 8 & 15, dv >> 4 & 15, dv & 15)
    st = _stats(s, level, dvs, 1)
    moves = ([int(x) for x in o["moves"].split("/")] if "moves" in o else list(s["moves"])) + [0] * 4
    moves = moves[:4]
    pps = [PP.get(m, 20) if m else 0 for m in moves]
    b = bytearray(33)
    b[0] = s["sid"]
    hp = int(o["hp"]) if "hp" in o else st[0]
    b[1:3] = hp.to_bytes(2, "big")
    b[3] = level
    b[4] = int(o.get("status", "0"), 0)
    b[5], b[6] = s["t1"], s["t2"]
    b[7] = int(o.get("cr", str(s["cr"])), 0)
    b[8:12] = bytes(moves)
    b[12:14] = int(o.get("otid", str(ot_id)), 0).to_bytes(2, "big")
    b[14:17] = exp_for(level, s["growth"]).to_bytes(3, "big")
    b[27] = dv >> 8
    b[28] = dv & 0xFF
    b[29:33] = bytes(pps)
    party = bytes(b) + bytes([level]) + b"".join(v.to_bytes(2, "big") for v in st)
    nick = o.get("nick", key.replace("_M", "").replace("_F", "").replace("_", " "))
    return bytes(b), party, s["sid"], s["dex"], text(o.get("ot", player)), text(nick)


def _bcd(n, width):
    digits = "%0*d" % (width * 2, n)
    return bytes(int(digits[i:i + 2], 16) for i in range(0, len(digits), 2))


def gen1_sum(data):
    return (~sum(data)) & 0xFF


def _gen1_box(mons, player, ot_id):
    box = bytearray(0x462)
    box[0] = len(mons)
    for i in range(21):
        box[1 + i] = 0xFF
    for i, spec in enumerate(mons[:20]):
        b33, _, sid, _, ot, nick = gen1_mon(spec, player, ot_id)
        box[1 + i] = sid
        box[22 + 33 * i: 22 + 33 * (i + 1)] = b33
        box[22 + 660 + 11 * i: 22 + 660 + 11 * (i + 1)] = ot
        box[22 + 660 + 220 + 11 * i: 22 + 660 + 220 + 11 * (i + 1)] = nick
    return box


def gen1(player="RED", rival="BLUE", party=(), boxes=None, items=(), pc_items=(), money=3000, badges=0, ot_id=0x3039,
         dex=(), got_pokedex=True, current_box=1, seen_all=False, bad_checksum=False, boxes_init=True):
    """boxes: {1..12: [mon specs]}; items/pc_items: [(item id, count)]; box number current_box is the "current box".
    boxes_init=False: a cartridge whose PC was never used (bit 7 of the current box byte is clear), for which Stadium
    creates empty boxes (func_80059DD0 > func_8005AFF4/func_80059670)."""
    sav = bytearray(0x8000)
    sav[0x2598:0x25A3] = text(player)
    sav[0x25F6:0x2601] = text(rival)
    sav[0x25F3:0x25F6] = _bcd(money, 3)
    sav[0x2601] = 0x40
    sav[0x2602] = badges
    sav[0x2605:0x2607] = ot_id.to_bytes(2, "big")
    sav[0x25C9] = len(items)
    for i, (it, n) in enumerate(items):
        sav[0x25CA + 2 * i: 0x25CC + 2 * i] = bytes([it, n])
    sav[0x25CA + 2 * len(items)] = 0xFF
    sav[0x27E6] = len(pc_items)
    for i, (it, n) in enumerate(pc_items):
        sav[0x27E7 + 2 * i: 0x27E9 + 2 * i] = bytes([it, n])
    sav[0x27E7 + 2 * len(pc_items)] = 0xFF
    sav[0x260A] = 0x29  # Viridian Pokemon Center, as tools/gb_save.py
    sav[0x2CED:0x2CF0] = bytes([1, 0, 0])
    # party
    base = 0x2F2C
    sav[base] = len(party)
    for i in range(7):
        sav[base + 1 + i] = 0xFF
    owned = set(dex)
    for i, spec in enumerate(party[:6]):
        _, p44, sid, d, ot, nick = gen1_mon(spec, player, ot_id)
        sav[base + 1 + i] = sid
        sav[base + 8 + 44 * i: base + 8 + 44 * (i + 1)] = p44
        sav[base + 0x110 + 11 * i: base + 0x110 + 11 * (i + 1)] = ot
        sav[base + 0x152 + 11 * i: base + 0x152 + 11 * (i + 1)] = nick
        owned.add(d)
    boxes = dict(boxes or {})
    for n, mons in boxes.items():
        for spec in mons:
            owned.add(parse_mon(spec)[1]["dex"])
    if seen_all:
        owned = set(range(1, 152))
    for d in owned:
        sav[0x25A3 + (d - 1) // 8] |= 1 << ((d - 1) % 8)
        sav[0x25B6 + (d - 1) // 8] |= 1 << ((d - 1) % 8)
    if got_pokedex:
        sav[0x29F7] |= 0x20
    # boxes: the current one lives in bank 1, the rest in banks 2 and 3
    sav[0x284C] = (0x80 if boxes_init else 0) | (current_box - 1)
    cur = _gen1_box(boxes.get(current_box, []), player, ot_id)
    sav[0x30C0:0x30C0 + 0x462] = cur
    sav[0x3523] = gen1_sum(sav[0x2598:0x3523]) ^ (0x55 if bad_checksum else 0)
    for bank in (2, 3):
        start = bank * 0x2000
        for k in range(6):
            n = (bank - 2) * 6 + k + 1
            o = start + k * 0x462
            sav[o:o + 0x462] = _gen1_box(boxes.get(n, []), player, ot_id)
        sav[start + 0x1A4C] = gen1_sum(sav[start:start + 0x1A4C])
        for k in range(6):
            o = start + k * 0x462
            sav[start + 0x1A4D + k] = gen1_sum(sav[o:o + 0x462])
    return bytes(sav)


# ---------------------------------------------------------------------------------------------------- Gen 2
LAYOUT2 = {  # party offset, last byte summed, checksum at, check byte 2, bag count, key count, ball count, PC count,
    #          current box byte
    "gs": dict(party=0x288A, last=0x2D68, csum=0x2D69, chk2=0x2D6B, bag=0x241F, key=0x2449, ball=0x2464, pc=0x247E, tm=0x23E6,
               curbox=0x2724, crystal=False),
    "crystal": dict(party=0x2865, last=0x2B82, csum=0x2D0D, chk2=0x2D0F, bag=0x2420, key=0x244A, ball=0x2465,
                    pc=0x247F, tm=0x23E7, curbox=0x2700, crystal=True),
}


def gen2_mon(spec, player, ot_id, gen2_names=True):
    key, s, level, o = parse_mon(spec)
    dex = s["dex"]
    base = s["base"] if len(s["base"]) == 6 else s["base"][:5] + [s["base"][4]]
    s2 = dict(s, base=base)
    dv = int(o.get("dv", "0xAAAA"), 0)
    dvs = (dv >> 12 & 15, dv >> 8 & 15, dv >> 4 & 15, dv & 15)
    st = _stats(s2, level, dvs, 2)
    moves = ([int(x) for x in o["moves"].split("/")] if "moves" in o else list(s["moves"])) + [0] * 4
    moves = moves[:4]
    b = bytearray(48)
    b[0] = dex
    b[1] = int(o.get("item", "0"), 0)
    b[2:6] = bytes(moves)
    b[6:8] = int(o.get("otid", str(ot_id)), 0).to_bytes(2, "big")
    b[8:11] = exp_for(level, s["growth"]).to_bytes(3, "big")
    b[21] = dv >> 8
    b[22] = dv & 0xFF
    for i, m in enumerate(moves):
        b[23 + i] = PP.get(m, 20) if m else 0
    b[27] = 70
    b[28] = int(o.get("pokerus", "0"), 0)  # Pokerus byte: high nibble strain, low nibble days left
    b[31] = level
    if len(b) > 32:
        b[32] = int(o.get("status", "0"), 0)
        hp = int(o["hp"]) if "hp" in o else st[0]
        b[34:36] = hp.to_bytes(2, "big")
        b[36:38] = st[0].to_bytes(2, "big")
        for i, v in enumerate(st[1:]):
            b[38 + 2 * i: 40 + 2 * i] = v.to_bytes(2, "big")
    nick = o.get("nick", key.replace("_M", "").replace("_F", "").replace("_", " "))
    return bytes(b), dex, text(o.get("ot", player)), text(nick)


DEFAULT_EVENTS = (31, 68, 716, 0x2A4, 0x2AF, 0x2C8, 0x340)  # flags Stadium 2 tests (GbSave_AccessEventFlag)


def gen2(game="gs", player="GOLD", rival="SILVER", party=(), boxes=None, items=(), key_items=(), balls=(),
         pc_items=(), ot_id=12345, current_box=1, bad_checksum=False, bad_check_byte=False, pokedex=True,
         events=DEFAULT_EVENTS, decorations=(1, 2, 1, 1, 2, 3, 1, 2), status_extra=0, saved_map=(1, 1), mailbox=(), gift_decos=False, party_mail=(), unowndex=(), tms=(), gift_item=0, caught=()):
    """caught: dex numbers seen and caught in the Pokedex;
    unowndex: Unown letters (1..26) in the order caught (the Pokedex's UNOWNDEX list);
    boxes: {1..14: [mon specs]}; items/balls/pc_items: [(id, count)]; key_items: [id];
    tms: [(slot 0..56, count)] the pack's TM/HM pocket (TM01 is item 0xBF, slot 0)"""
    L = LAYOUT2[game]
    sav = bytearray(0x8000)
    sav[0x2008] = 0x63
    sav[L["chk2"]] = 0 if bad_check_byte else 0x7F
    sav[0x2009:0x200B] = ot_id.to_bytes(2, "big")
    sav[0x200B:0x2016] = text(player)
    sav[0x2021:0x202C] = text(rival)
    p = L["party"]
    sav[p] = len(party)
    for i in range(7):
        sav[p + 1 + i] = 0xFF
    for i, spec in enumerate(party[:6]):
        b, dex, ot, nick = gen2_mon(spec, player, ot_id)
        sav[p + 1 + i] = 0xFD if parse_mon(spec)[3].get("egg") else dex
        sav[p + 8 + i * 48: p + 8 + (i + 1) * 48] = b
        sav[p + 0x128 + i * 11: p + 0x128 + (i + 1) * 11] = ot
        sav[p + 0x16A + i * 11: p + 0x16A + (i + 1) * 11] = nick

    def pairs(at, lst, cap):
        sav[at] = len(lst)
        for i, (it, n) in enumerate(lst[:cap]):
            sav[at + 1 + 2 * i: at + 3 + 2 * i] = bytes([it, n])
        sav[at + 1 + 2 * len(lst)] = 0xFF
    pairs(L["bag"], list(items), 20)
    sav[L["key"]] = len(key_items)
    for i, it in enumerate(key_items):
        sav[L["key"] + 1 + i] = it
    sav[L["key"] + 1 + len(key_items)] = 0xFF
    pairs(L["ball"], list(balls), 12)
    pairs(L["pc"], list(pc_items), 50)
    for slot, n in tms:
        sav[L["tm"] + slot] = n
    sav[L["curbox"]] = current_box - 1
    # wStatusFlags: bit 0 = has the Pokedex (Stadium's Lab refuses a cartridge without it), bit 1 = Unown dex
    flags_at = 0x2009 + (977 if L["crystal"] else 976)
    sav[flags_at] = (3 if pokedex else 0) | status_extra
    ev = 0x2000 + (0x600 if L["crystal"] else 0x61F)
    for f in events:
        sav[ev + f // 8] |= 1 << (f % 8)
    # the saved map (group, number): the Lab wants a Pokemon Center (func_8005989C's tables); X/Y beside it
    mp = 0x2000 + (0x843 if L["crystal"] else 0x868)
    sav[mp], sav[mp + 1] = saved_map
    sav[mp + 2], sav[mp + 3] = 5, 6
    deco = 0x2000 + (0x79D if L["crystal"] else 0x7C1)
    sav[deco:deco + 8] = bytes(decorations)
    # the Unown dex (GbSave_GetUnownDexEntry: GS 0xA8C, Crystal 0xA67 into the save data, which starts at SRAM 0x2000)
    ud = 0x2000 + (0xA67 if L["crystal"] else 0xA8C)
    sav[ud:ud + len(unowndex)] = bytes(unowndex)
    # the Pokedex's caught and seen bits: 32 bytes each, right before the Unown dex
    for n in caught:
        for at in (ud - 0x40, ud - 0x20):
            sav[at + (n - 1) // 8] |= 1 << ((n - 1) % 8)
    boxes = dict(boxes or {})
    for n in range(1, 15):
        off = 0x4000 + (n - 1) * 0x450 if n <= 7 else 0x6000 + (n - 8) * 0x450
        mons = boxes.get(n, [])
        box = bytearray(0x450)
        box[0] = len(mons)
        for i in range(21):
            box[1 + i] = 0xFF
        for i, spec in enumerate(mons[:20]):
            b, dex, ot, nick = gen2_mon(spec, player, ot_id)
            box[1 + i] = 0xFD if parse_mon(spec)[3].get("egg") else dex
            box[22 + 32 * i: 22 + 32 * (i + 1)] = b[:32]
            box[22 + 640 + 11 * i: 22 + 640 + 11 * (i + 1)] = ot
            box[22 + 640 + 220 + 11 * i: 22 + 640 + 220 + 11 * (i + 1)] = nick
        sav[off:off + 0x450] = box
    # the mailbox (Gen 2 SRAM bank 0 at 0x600: 6 party mails of 47 bytes, then the count at +1035 and 10 mails of 47)
    # mail = (message, author, species, mail item id); the Lab reads it raw (no checksum)
    sav[0x600 + 1035] = len(mailbox)
    for i, (msg, author, sp, kind) in enumerate(mailbox[:10]):
        at = 0x600 + 1036 + 47 * i
        sav[at: at + 33] = text(msg, 33)[:32] + b"\x50"
        sav[at + 33: at + 44] = text(author)
        sav[at + 44] = 0
        sav[at + 45:at + 47] = bytes([sp, kind])
    # the item Mystery Gift left on the cartridge (func_8005DFD4: byte 0x5E4 of the 0x600 block, SRAM 0xBE4): the Lab
    # marks it on the PC machine
    sav[0x600 + 0x5E4] = gift_item
    # the party's mails (the 6 slots at +282 of the same block, one per party position; the Lab reads them with the
    # mailbox's 47-byte layout): (message, author, species, mail item id) or None
    for i, m in enumerate(party_mail[:6]):
        if m:
            msg, author, sp, kind = m
            at = 0x600 + 282 + 47 * i
            sav[at: at + 33] = text(msg, 33)[:32] + b"\x50"
            sav[at + 33: at + 44] = text(author)
            sav[at + 44] = 0
            sav[at + 45:at + 47] = bytes([sp, kind])
    # Stadium 2's own block after the mailbox (the Lab reads SRAM 0x600..0xC40 as one 0x640 buffer): 0x5F0.. = the
    # decoration-owned bits (func_8005F668), so a Mystery Gift can only hand out an item
    if gift_decos:
        sav[0x600 + 0x5F0: 0x600 + 0x5FA] = b"\xFF" * 10
    total = sum(sav[0x2009: L["last"] + 1]) & 0xFFFF
    if bad_checksum:
        total ^= 0x1234
    sav[L["csum"]: L["csum"] + 2] = total.to_bytes(2, "little")
    return bytes(sav)


# --------------------------------------------------------------------------------------------------- presets
# item ids Gen 1: POTION 0x14, ANTIDOTE 0x0B, POKE BALL 0x04, GREAT BALL 3, ULTRA 2, RARE CANDY 0x28, TM01 0xC9, ...
G1_ITEMS = [(0x14, 5), (0x04, 10), (0x28, 3), (0x0B, 2)]
G1_PC = [(0x14, 20), (0x28, 99), (0xC9, 1), (0xCA, 1), (0x01, 1), (0x04, 30), (0x4C, 1), (0x35, 4)]
G2_ITEMS = [(0x12, 5), (0x20, 3), (0x0A, 2)]
G2_BALLS = [(0x05, 10), (0x04, 5)]
G2_PC = [(0x12, 20), (0x20, 99), (0x0E, 1), (0xBF, 1), (0xC0, 1), (0x05, 30)]
BOX_A = ["PIDGEY:5", "RATTATA:4", "PIKACHU:10", "MAGIKARP:5", "SNORLAX:30", "MEWTWO:70,moves=93/94/105/58",
         "MEW:5", "DITTO:20", "EEVEE:15,nick=EEVEE", "GYARADOS:40"]
BOX_B = ["CHARMELEON:20", "WARTORTLE:20", "IVYSAUR:20", "ABRA:10", "GEODUDE:12", "ZUBAT:8"]
FULL20 = ["%s:%d" % (n, 5 + i) for i, n in enumerate(
    ["PIDGEY", "RATTATA", "ZUBAT", "ODDISH", "MEOWTH", "PSYDUCK", "POLIWAG", "ABRA", "MACHOP", "GEODUDE",
     "PONYTA", "SLOWPOKE", "ONIX", "KRABBY", "CUBONE", "KOFFING", "HORSEA", "STARYU", "EEVEE", "CLEFAIRY"])]
G2_BOX_A = ["PIDGEY:5", "RATTATA:4", "PIKACHU:10", "SENTRET:3", "TOGEPI:5,nick=TOGE", "MAREEP:12", "MARILL:9",
            "SNORLAX:30", "LUGIA:50", "CELEBI:30", "UMBREON:25", "ESPEON:25"]
G2_BOX_B = ["HOOTHOOT:5", "LEDYBA:5", "WOOPER:7", "GYARADOS:20", "EEVEE:10"]

ALL_EVENTS = [f for f in range(0x800) if f not in (1857, 1858, 1859, 1860)]  # every event flag but the ones that hide decorations
PRESETS = {
    "red_lab": lambda: gen1("RED", "BLUE", ["PIKACHU:25", "BULBASAUR:20", "RATTATA:12"],
                            {1: BOX_A, 2: BOX_B, 12: ["PIDGEY:3"]}, G1_ITEMS, G1_PC, 12345, 0xFF),
    "blue_lab": lambda: gen1("GREEN", "RED", ["SQUIRTLE:22", "PIDGEY:15", "CHARMANDER:18", "MAGIKARP:5", "DITTO:30",
                                             "EEVEE:25"],
                             {1: BOX_B, 3: BOX_A[:4]}, G1_ITEMS[:2], G1_PC[:3], 999, 0x03, ot_id=0x1111),
    "red_full": lambda: gen1("RED", "BLUE", ["PIKACHU:25", "BULBASAUR:20", "RATTATA:12", "PIDGEY:5", "ZUBAT:9",
                                             "ABRA:11"],
                             {1: FULL20, 2: FULL20, 3: ["MEW:5"]}, [(0x14, i + 1) for i in range(10)],
                             [(0x14, 99)] * 50),
    # a pack with item 69 (the Mini-Game Champion prize path's cartridge flag, GbSave_ port flags 0x4000: func_8005DED8), so the
    # winner's cartridge gets the mini-game points (func_87E0835C)
    "red_points": lambda: gen1("RED", "BLUE", ["PIKACHU:25", "BULBASAUR:20", "RATTATA:12"],
                               {1: BOX_A, 2: BOX_B, 12: ["PIDGEY:3"]}, G1_ITEMS + [(69, 1)], G1_PC, 12345, 0xFF),
    # six level-55 party members: a Poke Cup team whose three picked members add up to 165, over the cup's limit of 155
    # (the order select's "level total exceeded" state, battle_order_select's func_814052F4)
    "red_l55": lambda: gen1("RED", "BLUE", ["PIKACHU:55", "BULBASAUR:55", "RATTATA:55", "PIDGEY:55", "ZUBAT:55", "ABRA:55"],
                            {}, G1_ITEMS, G1_PC, 12345, 0xFF),
    "red_one": lambda: gen1("RED", "BLUE", ["PIKACHU:25"], {}, [], []),
    "red_empty_boxes": lambda: gen1("RED", "BLUE", ["PIKACHU:25", "RATTATA:3"], {}, G1_ITEMS, []),
    "red_nobox": lambda: gen1("RED", "BLUE", ["PIKACHU:25", "RATTATA:3"], {}, G1_ITEMS, [], boxes_init=False),
    "red_badsum": lambda: gen1("RED", "BLUE", ["PIKACHU:25"], {}, [], [], bad_checksum=True),
    "red_nodex": lambda: gen1("RED", "BLUE", ["PIKACHU:25", "RATTATA:3"], {1: BOX_B}, G1_ITEMS, G1_PC,
                              got_pokedex=False),
    "gold_lab": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20", "TOGEPI:5,egg=1"],
                             {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC),
    # gold_lab without event flag 0x2C8: Mystery Gift's first greeting goes on to count the gifts received (func_88B048C4)
    # instead of the "already a friend" talk
    "gold_newgift": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20", "TOGEPI:5,egg=1"],
                                 {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC,
                                 events=tuple(f for f in DEFAULT_EVENTS if f != 0x2C8)),
    # gold_lab with a gift item (Berry) waiting on the cartridge, as Mystery Gift leaves it: the Lab's PC machine shows the
    # highlighted part (func_8005DF98, func_881035C0)
    "gold_itemgift": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20", "TOGEPI:5,egg=1"],
                                  {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC,
                                  gift_item=0xAD),
    # gold_lab with a Pidgey that knows every move of its list and a Pikachu that knows FLASH: the Move Relearner's refusals
    "gold_relearn": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10,moves=33/28/16/98",
                                 "PIKACHU:20,moves=148/45/86/98", "TOGEPI:5,egg=1"],
                                 {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC),
    # Pokerus: Cyndaquil infected (low nibble set), Pidgey cured (strain only): the Other column's group menu offers
    # the Pokerus entries (D_882347C0), and its disabled-entry checks (func_8821B8C8/8EC) run
    "gold_pokerus": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15,pokerus=0x42", "PIDGEY:10,pokerus=0x30", "PIKACHU:20",
                                                          "TOGEPI:5,egg=1"],
                                 {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC),
    # Lab PC ITEM mode fixture: the pack's key item is BICYCLE (0x07), the PC holds a Town Map (key item), Bicycle x99
    # (a key item stack at the 99 cap, as the PC allows) and 99 Great Balls (the pack has 5). Moving a key item from the
    # PC to the pack runs the key-item pocket paths; exchanging the 99 Bicycles with another key item hits the "stack
    # would exceed 99" check (func_8820C94C / func_8820C8A0).
    "gold_keypc": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20", "TOGEPI:5,egg=1"],
                               {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS, [0x07], G2_BALLS,
                               G2_PC + [(0x04, 99), (0x06, 1), (0x07, 99)]),
    # Lab PC ITEM mode fixture for the TM/HM pocket (item class 4, the Lab's category 2): the pack holds TM01 x5 (slot 0)
    # and TM04 x1 (slot 3), the PC a TM04 stack at the 99 cap. Exchanging the PC's 99 TM04 with the pack's TM01 would put
    # 100 TM04 in the pack (func_8820C94C / func_8820C8A0: the "stack would exceed 99" check). Slots 0 and 3 are chosen
    # because a build that reads the TM slot table word-swapped (slot 0 = TM04, slot 3 = TM01) lists the same two TMs.
    "gold_tms": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20", "TOGEPI:5,egg=1"],
                             {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS, [0x07], G2_BALLS,
                             G2_PC + [(0xC2, 99)], tms=[(0, 5), (3, 1)]),
    "silver_lab": lambda: gen2("gs", "SILVER", "GOLD", ["TOTODILE:15", "RATTATA:10", "SENTRET:6", "MAREEP:12",
                                                         "HOOTHOOT:7", "WOOPER:9"],
                               {1: G2_BOX_B, 8: G2_BOX_A[:5]}, G2_ITEMS[:2], [0x1D], G2_BALLS[:1], G2_PC[:3],
                               ot_id=777),
    "crystal_lab": lambda: gen2("crystal", "KRIS", "SILVER", ["CHIKORITA:15", "PIDGEY:10", "SENTRET:3", "LUGIA:50"],
                                {1: G2_BOX_A, 3: G2_BOX_B}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC, ot_id=4321),
    "crystal_held": lambda: gen2("crystal", "KRIS", "SILVER", ["CHIKORITA:15,item=146", "PIDGEY:10,item=30", "SENTRET:3,item=78", "LUGIA:50,item=0x12"],
                                 {1: G2_BOX_A, 3: G2_BOX_B}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC, ot_id=4321),
    "red_area": lambda: gen1("RED", "BLUE", ["PIKACHU:25", "CATERPIE:5", "SPEAROW:10", "PIDGEY:5", "ZUBAT:9", "ABRA:11"],
                             {1: ["KRABBY:12", "DRATINI:10", "EEVEE:15", "MAGIKARP:5", "VOLTORB:20", "SNORLAX:30",
                                  "LAPRAS:30", "ARTICUNO:50", "MOLTRES:50", "ZAPDOS:50", "MEWTWO:70", "SCYTHER:20",
                                  "STARYU:15", "HORSEA:15", "CHANSEY:15", "PORYGON:20", "RHYHORN:20", "ODDISH:5", "PSYDUCK:10", "GYARADOS:40"],
                              2: ["MEW:5", "ONIX:12", "GEODUDE:12", "MACHOP:10", "SLOWPOKE:12", "POLIWAG:8",
                                  "CUBONE:12", "KOFFING:12", "GASTLY:8", "DROWZEE:8"]}, G1_ITEMS, G1_PC, 12345, 0xFF),
    "gold_area": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "SPEAROW:10", "HERACROSS:20", "AIPOM:15", "SHUCKLE:20",
                                                        "CATERPIE:5"],
                              {1: ["PINECO:10", "KRABBY:10", "MAGIKARP:5", "HOOTHOOT:5", "SENTRET:3", "DUNSPARCE:10", "SNORLAX:30",
                                   "LUGIA:50", "ENTEI:40", "ZUBAT:5", "GEODUDE:5", "ODDISH:5", "PIDGEY:5", "RATTATA:5", "EEVEE:10"],
                               2: ["SCYTHER:20", "ARIADOS:15", "LEDYBA:5", "SPINARAK:5", "WOOPER:7", "GYARADOS:20", "QWILFISH:15",
                                   "LAPRAS:30", "STARYU:10", "HORSEA:10", "ONIX:10", "PSYDUCK:10"]},
                              G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC),
    # gold_area on a Crystal cartridge: the Pokedex's area map in Crystal mode (Fragment46_CollectRecordData, D_8AE09E68 == 6)
    "crystal_area": lambda: gen2("crystal", "KRIS", "SILVER", ["CHIKORITA:15", "SPEAROW:10", "HERACROSS:20", "AIPOM:15", "SHUCKLE:20",
                                                               "CATERPIE:5"],
                                 {1: ["PINECO:10", "KRABBY:10", "MAGIKARP:5", "HOOTHOOT:5", "SENTRET:3", "DUNSPARCE:10", "SNORLAX:30",
                                      "LUGIA:50", "ENTEI:40", "ZUBAT:5", "GEODUDE:5", "ODDISH:5", "PIDGEY:5", "RATTATA:5", "EEVEE:10"],
                                  2: ["SCYTHER:20", "ARIADOS:15", "LEDYBA:5", "SPINARAK:5", "WOOPER:7", "GYARADOS:20", "QWILFISH:15",
                                      "LAPRAS:30", "STARYU:10", "HORSEA:10", "ONIX:10", "PSYDUCK:10"]},
                                 G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC, ot_id=4321),
    # gold_area with held items the Register/Free Battle item picker lists (146 152 30 35 105 118 163 are the held items
    # func_81601FA0 types by id; the picker adds the cartridge's own to the six rental berries, so with these it has 14 entries
    # and its four-row window scrolls: team_entry item grid)
    "gold_items": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15,item=146", "SPEAROW:10,item=152", "HERACROSS:20,item=30",
                                                         "AIPOM:15,item=35", "SHUCKLE:20,item=105", "CATERPIE:5,item=118"],
                               {1: ["PINECO:10,item=163", "KRABBY:10,item=146", "MAGIKARP:5", "HOOTHOOT:5", "SENTRET:3", "DUNSPARCE:10"],
                                2: ["SCYTHER:20", "ARIADOS:15", "LEDYBA:5", "SPINARAK:5", "WOOPER:7", "GYARADOS:20"]},
                               G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC),
    # nothing in the party can fight (a fainted Pokemon and an egg): leaving a Lab PC mode asks the 3-choice question
    # (func_88201F0C is true)
    "gold_faint": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15,hp=0", "TOGEPI:5,egg=1"],
                               {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC),
    # held items: a Potion, then three mails (FLOWER 0x9E, SURF 0xB5, 0xB6), each with its party mail slot filled
    "gold_held": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15,item=0x12", "PIDGEY:10,item=0x9E", "PIKACHU:20,item=0xB5",
                                                       "MAREEP:12,item=0xB6", "TOGEPI:5,egg=1"],
                              {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS + [(0x9E, 1), (0xB5, 2)], [0x1D, 0x3C],
                              G2_BALLS, G2_PC + [(0x9E, 3)],
                              mailbox=[("HELLO FROM GOLD", "GOLD", 25, 0x9E)],
                              party_mail=[None, ("PIDGEY MAIL", "GOLD", 16, 0x9E), ("PIKACHU MAIL", "GOLD", 25, 0xB5),
                                          ("MAREEP MAIL", "GOLD", 179, 0xB6)]),
    # every decoration already owned: the Mystery Gift hands out an item (the Lab then holds it for the cartridge)
    "gold_gift": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20", "TOGEPI:5,egg=1"],
                              {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC,
                              gift_decos=True),
    "gold_mail": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20", "TOGEPI:5,egg=1"],
                              {1: G2_BOX_A, 2: G2_BOX_B, 14: ["SENTRET:3"]}, G2_ITEMS + [(0x9E, 1), (0xB5, 2)], [0x1D, 0x3C],
                              G2_BALLS, G2_PC + [(0x9E, 3)],
                              mailbox=[("HELLO FROM GOLD", "GOLD", 25, 0x9E), ("PIKACHU SAYS HI", "ASH", 25, 0xB5),
                                       ("SEE YOU SOON", "BLUE", 6, 0x9E)]),
    # Trade fixtures: an Unown is the first party member, so the Lab Trade Machine hands it to the other cartridge
    # (GbSave_SetSeenOwnedBits species 201)
    "silver_unown": lambda: gen2("gs", "SILVER", "GOLD", ["UNOWN:14,dv=0xFFFF", "RATTATA:10", "SENTRET:6"],
                                 {1: G2_BOX_B}, G2_ITEMS[:2], [0x1D], G2_BALLS[:1], G2_PC[:3], ot_id=777),
    "gold_one": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:5"], {}, [], [], [], []),
    # Unown forms (the letter comes from the DVs: Pokemon_GetDisplaySpecies / func_80064520) and a Smeargle that
    # sketched legal and illegal moves, in the party and the first box
    "gold_unown": lambda: gen2("gs", "GOLD", "SILVER", ["UNOWN:10,dv=0x0000", "UNOWN:12,dv=0xAAAA", "UNOWN:14,dv=0xFFFF",
                                                         "UNOWN:16,dv=0x5A3C", "SMEARGLE:30,moves=85/57/118/102",
                                                         "PIKACHU:20"],
                               {1: ["UNOWN:8,dv=0x1234", "UNOWN:9,dv=0xE7B1", "SMEARGLE:25,moves=166/19/118/102"]},
                               G2_ITEMS, [0x1D], G2_BALLS, G2_PC),
    # the Pokedex's UNOWNDEX mode: a few letters, then all 26 (the list's dex-wide Unown toggle needs 26)
    "gold_unowndex_few": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "UNOWN:10,dv=0x0000"],
                                      {1: G2_BOX_A}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC, unowndex=[1, 2, 3, 26, 13]),
    "gold_unowndex": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "UNOWN:10,dv=0x0000"],
                                  {1: G2_BOX_A}, G2_ITEMS, [0x1D, 0x3C], G2_BALLS, G2_PC, unowndex=list(range(1, 27))),
    # a Pokedex with entries: three Kanto grass lines (out of the Johto order's order), Chikorita's and Cyndaquil
    "gold_dex": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20"], {1: G2_BOX_A},
                             G2_ITEMS, [0x1D], G2_BALLS, G2_PC,
                             caught=[1, 2, 3, 16, 25, 43, 44, 45, 69, 70, 71, 152, 153, 154, 155]),
    # 130 species caught: with 100 or more the area map shows a place's details on a Gen 2 cartridge (func_8AE0626C, D_8AE07924)
    "gold_dex130": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20"], {1: G2_BOX_A},
                                G2_ITEMS, [0x1D], G2_BALLS, G2_PC, caught=list(range(1, 131))),
    "gold_full": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10", "PIKACHU:20", "SENTRET:6",
                                                        "MAREEP:12", "HOOTHOOT:7"],
                              {1: FULL20, 2: FULL20, 3: FULL20}, [(0x12, i + 1) for i in range(20)], [0x1D],
                              [(0x05, i + 1) for i in range(12)], [(0x12, 99)] * 50),
    "gold_nopc": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:5"], saved_map=(3, 3)),
    "gold_deco": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10"], {1: G2_BOX_B}, G2_ITEMS, [0x1D], G2_BALLS,
                              G2_PC, events=ALL_EVENTS, decorations=(3, 4, 5, 2, 0, 0, 0, 0)),
    "crystal_deco": lambda: gen2("crystal", "KRIS", "SILVER", ["CHIKORITA:15", "PIDGEY:10"], {1: G2_BOX_B}, G2_ITEMS, [0x1D],
                                 G2_BALLS, G2_PC, events=ALL_EVENTS, decorations=(2, 3, 4, 1, 0, 0, 0, 0)),
    # gold_deco / crystal_deco saved in the player's room (map 24/7: func_8005989C sets flag 0x10000, so My Room rebuilds the
    # room's objects) with ornaments in slots 4 and 7 (RoomDecor_RebuildObjects: decorations[4], decorations[7])
    "gold_deco_room": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15", "PIDGEY:10"], {1: G2_BOX_B}, G2_ITEMS, [0x1D], G2_BALLS,
                                   G2_PC, events=ALL_EVENTS, decorations=(3, 4, 5, 2, 0x15, 0, 0, 0x1A), saved_map=(24, 7)),
    "crystal_deco_room": lambda: gen2("crystal", "KRIS", "SILVER", ["CHIKORITA:15", "PIDGEY:10"], {1: G2_BOX_B}, G2_ITEMS, [0x1D],
                                      G2_BALLS, G2_PC, events=ALL_EVENTS, decorations=(2, 3, 4, 1, 0x15, 0, 0, 0x1A),
                                      saved_map=(24, 7)),
    # COM-ordering fixtures: six level-50 Pokemon whose moves cover the move-effect ids the order-select scorer
    # (func_84200970) dispatches on (effect id of each move in comments: tools/move_anim/moves.tsv ids)
    "gold_com_a": lambda: gen2("gs", "GOLD", "SILVER",
                               ["PIDGEY:50,moves=47/114/37/18", "RATTATA:50,moves=160/113/161/20",
                                "PIKACHU:50,moves=54/144/115/164", "SNORLAX:50,moves=102/73/50/227",
                                "ABRA:50,moves=176/170/194/180", "GYARADOS:50,moves=215/169/171/174"],
                               {}, G2_ITEMS, [0x1D], G2_BALLS, G2_PC),
    "gold_com_b": lambda: gen2("gs", "GOLD", "SILVER",
                               ["PIDGEY:50,moves=182/191/193/195", "RATTATA:50,moves=201/203/229/240",
                                "PIKACHU:50,moves=241/187/244/1", "SNORLAX:50,moves=33/33/33/33",
                                "ABRA:50,moves=33/33/33/33", "GYARADOS:50,moves=33/33/33/33"],
                               {}, G2_ITEMS, [0x1D], G2_BALLS, G2_PC),
    # Smeargle fixture: the COM's order-select scorer asks func_80064248 whether Smeargle may know each move
    # (Pokemon_IsSmeargleMoveAllowed: MIMIC 102 METRONOME 118 MIRROR_MOVE 119 TRANSFORM 144 STRUGGLE 165 SKETCH 166
    # SLEEP_TALK 214 BATON_PASS 226 are refused, the others pass)
    "gold_com_c": lambda: gen2("gs", "GOLD", "SILVER",
                               ["SMEARGLE:50,moves=85/57/102/118", "SMEARGLE:50,moves=119/144/165/166",
                                "SMEARGLE:50,moves=214/226/19/89", "SMEARGLE:50,moves=70/164/121/13",
                                "PIDGEY:50,moves=47/114/37/18", "PIKACHU:50,moves=54/144/115/164"],
                               {}, G2_ITEMS, [0x1D], G2_BALLS, G2_PC),
    # Poke Cup fixture (L50-55, level sum of the three lowest <= 155): six distinct L55 Pokemon are all eligible
    # one by one but together exceed the sum, so the team entry shows its "level sum" menu
    "gold_poke": lambda: gen2("gs", "GOLD", "SILVER",
                              ["SNORLAX:55", "GYARADOS:55", "RAICHU:55", "PONYTA:55", "LAPRAS:55", "PIDGEOTTO:55"],
                              {}, G2_ITEMS, [0x1D], G2_BALLS, G2_PC),
    # Evolution-stone fixture (Lab PC Use item): Moon (Clefairy), Fire (Vulpix), Thunder (Pikachu), Water (Staryu),
    # Leaf (Gloom) and Sun Stone (Gloom) each evolve one party member
    "gold_stones": lambda: gen2("gs", "GOLD", "SILVER",
                                ["CLEFAIRY:20", "VULPIX:20", "PIKACHU:20", "STARYU:20", "GLOOM:20", "GLOOM:21"],
                                {}, G2_ITEMS + [(0x08, 3), (0x16, 3), (0x17, 3), (0x18, 3), (0x22, 3), (0xA9, 3)],
                                [0x1D], G2_BALLS, G2_PC),
    # Level-up move fixtures (Lab PC Use item, Rare Candy 0x20). Cyndaquil L11 learns Ember at L12; Abra L15 evolves to
    # Kadabra and learns Confusion at L16, Magikarp L19 to Gyarados (Bite at L20), Slowpoke L36 to Slowbro (Withdraw at
    # L37) with four moves known
    "gold_learn": lambda: gen2("gs", "GOLD", "SILVER",
                               ["CYNDAQUIL:11,moves=33/43/108/28", "CYNDAQUIL:11,moves=33/43/108/28",
                                "CYNDAQUIL:11,moves=33/43", "CYNDAQUIL:11,moves=33/43/52/0", "PIDGEY:10", "PIKACHU:20"],
                               {}, [(0x20, 20), (0x12, 5)], [0x1D], G2_BALLS, G2_PC),
    # PP UP (item 0x3E) on a Pokemon whose second move is SKETCH (move 166, whose PP cannot be raised): the Lab PC
    # Use item screen's PP pane (func_8821E964 phase 4, func_8821E21C)
    "gold_ppup": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:15,moves=33/166/108/28", "PIDGEY:10"],
                              {}, [(0x3E, 5), (0x12, 5)], [0x1D], G2_BALLS, G2_PC),
    "gold_evolve": lambda: gen2("gs", "GOLD", "SILVER",
                                ["ABRA:15", "MAGIKARP:19", "SLOWPOKE:36,moves=33/45/29/93", "CATERPIE:6", "ABRA:15",
                                 "MAGIKARP:19"],
                                {}, [(0x20, 20), (0x12, 5)], [0x1D], G2_BALLS, G2_PC),
    "blank": lambda: bytes([0xFF]) * 0x8000,  # a cartridge that was never saved
    "gold_nodex": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:5"], pokedex=False),
    "gold_badsum": lambda: gen2("gs", "GOLD", "SILVER", ["CYNDAQUIL:5"], bad_checksum=True),
    "crystal_badbyte": lambda: gen2("crystal", "KRIS", "SILVER", ["CHIKORITA:5"], bad_check_byte=True),
    "crystal_one": lambda: gen2("crystal", "KRIS", "SILVER", ["CHIKORITA:5"]),
}


# Mobile Stadium's records of a Crystal cartridge (PORT_MOBILE_STADIUM=1): the port keeps them in <save>.mobile, next to the
# save (tools/mobile_records.py has the layout). A preset named here also writes <preset>.sav.mobile; the replay runners
# copy a sidecar next to the save they copy. Without one the port seeds a new file from the cartridge's party.
CRYSTAL_SIX = ["CHIKORITA:15", "PIDGEY:10", "PIKACHU:20", "SENTRET:6", "MAREEP:12", "HOOTHOOT:7"]


def _mobile_rules():
    import mobile_records as m
    # three "best three of six" rules (flags bit 31 clear: func_83000274 sums the best three levels with func_83000058, and
    # asks for six Pokemon) and two "all six" ones
    return [m.rule_record("CRYSTAL CUP A", m.FLAGS_THREE), m.rule_record("CRYSTAL CUP B", m.FLAGS_THREE, 5, 50, 150),
            m.rule_record("CRYSTAL CUP C", m.FLAGS_THREE, 1, 100, 120), m.rule_record("CRYSTAL ALL A", m.FLAGS_ALL, 1, 100, 600),
            m.rule_record("CRYSTAL ALL B", m.FLAGS_ALL, 10, 60, 300)]


def _mobile_rules_sidecar():
    import mobile_records as m
    return m.sidecar([m.team_record("CRYSTAL TEAM")], _mobile_rules(), m.profile_record())


def _mobile_full_sidecar():
    import mobile_records as m
    return m.sidecar([m.team_record("CRYSTAL TEAM %d" % i) for i in range(m.MAX_TEAMS)], _mobile_rules(), m.profile_record())


# crystal_mobile_rules: a full party (so the rule checks of Mobile Stadium's Organize/Battle Data see six Pokemon) and a
# Crystal side with a team, a profile and five rules. crystal_mobile_full: three teams (every bank slot of the cartridge's
# side), for the moves into an N64 bank that is full (a flash from tools/save_editor.py --mobile-n64).
PRESETS["crystal_mobile_rules"] = lambda: gen2("crystal", "KRIS", "SILVER", CRYSTAL_SIX, {1: G2_BOX_A}, G2_ITEMS, [0x1D, 0x3C],
                                                G2_BALLS, G2_PC, ot_id=4321)
PRESETS["crystal_mobile_full"] = PRESETS["crystal_mobile_rules"]
MOBILE = {"crystal_mobile_rules": _mobile_rules_sidecar, "crystal_mobile_full": _mobile_full_sidecar}


def main(argv):
    sys.path.insert(0, HERE)  # -I leaves the script's folder out of the path
    if len(argv) >= 2 and argv[1] == "--list":
        print("\n".join(sorted(PRESETS)))
        return 0
    if len(argv) >= 2 and argv[1] == "--all":
        out = argv[2] if len(argv) > 2 else os.path.join(ROOT, "replays", "gb")
        os.makedirs(out, exist_ok=True)
        for name, fn in sorted(PRESETS.items()):
            with open(os.path.join(out, name + ".sav"), "wb") as f:
                f.write(fn())
            if name in MOBILE:
                with open(os.path.join(out, name + ".sav.mobile"), "wb") as f:
                    f.write(MOBILE[name]())
        print("%d saves in %s" % (len(PRESETS), out))
        return 0
    if len(argv) == 3 and argv[1] in PRESETS:
        with open(argv[2], "wb") as f:
            f.write(PRESETS[argv[1]]())
        if argv[1] in MOBILE:
            with open(argv[2] + ".mobile", "wb") as f:
                f.write(MOBILE[argv[1]]())
        return 0
    print(__doc__)
    return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
