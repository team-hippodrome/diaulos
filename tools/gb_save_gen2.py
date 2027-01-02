#!/usr/bin/env python3 -I
"""Writes a Pokémon Gold/Silver/Crystal (international) battery save with a party, for the Transfer Pak.

Usage: tools/gb_save_gen2.py <out.sav> [--game gs|crystal] [--player NAME] [--rival NAME] [--id N]
       [--party SPECIES:LEVEL[:ITEM[:MOVE+MOVE...]],...]
Species: the keys of SPECIES below (national dex numbers, as Gen 2 stores them). Items: the keys of ITEMS. Moves: numbers
(0x34), 5 PP each, instead of the species' own below.

The save is 32 KB. It holds what Pokémon Stadium 2 checks before it accepts a cartridge (585D0.c):
  - the player name at 0x200B ends in 0x50 within 11 bytes (GbSave_IsNameTerminated), and
  - the 16-bit sum of 0x2009..0x2D68 is stored little-endian at 0x2D69 (Gold/Silver, GbSave_IsGsChecksumValid), or
    the sum of 0x2009..0x2B82 at 0x2D0D (Crystal, GbSave_IsCrystalChecksumValid), and
  - 0x2008 holds 0x63 and 0x2D6B (Crystal 0x2D0F) holds 0x7F (GbSave_LoadMainSave).
The party is at 0x288A (Gold/Silver) or 0x2865 (Crystal): count, species list ending in 0xFF, six 48-byte records,
then six OT names and six nicknames (GbSave_ReadGsPartyPokemon). Everything else is zero, so the Game Boy game itself
will not continue from this save; it is only test data for Stadium's Transfer Pak screens.
"""
import sys

CHARS = {c: 0x80 + i for i, c in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ")}
CHARS.update({c: 0xA0 + i for i, c in enumerate("abcdefghijklmnopqrstuvwxyz")})
CHARS.update({str(d): 0xF6 + d for d in range(10)})
CHARS[" "] = 0x7F

# name: (dex no, base hp, atk, def, spd, spatk, spdef, growth, moves[(id, pp)])
# growth: 0 medium fast (n^3), 3 medium slow, 5 slow (5n^3/4)
SPECIES = {
    "CYNDAQUIL": (155, 39, 52, 43, 65, 60, 50, 3, [(0x21, 35), (0x2B, 30)]),
    "TOTODILE": (158, 50, 65, 64, 43, 44, 48, 3, [(0x0A, 35), (0x2B, 30)]),
    "CHIKORITA": (152, 45, 49, 65, 45, 49, 65, 3, [(0x21, 35), (0x2D, 40)]),
    "PIKACHU": (25, 35, 55, 30, 90, 50, 40, 0, [(0x54, 30), (0x2D, 40)]),
    "PIDGEY": (16, 40, 45, 40, 56, 35, 35, 3, [(0x21, 35)]),
    "RATTATA": (19, 30, 56, 35, 72, 25, 35, 0, [(0x21, 35), (0x27, 30)]),
    "SENTRET": (161, 35, 46, 34, 20, 35, 45, 0, [(0x21, 35)]),
    "TYPHLOSION": (157, 78, 84, 78, 100, 109, 85, 3, [(0x35, 15), (0x62, 30), (0x6C, 20)]),
    "FERALIGATR": (160, 85, 105, 100, 78, 79, 83, 3, [(0x39, 15), (0x2C, 25)]),
    "MEGANIUM": (154, 80, 82, 100, 80, 83, 100, 3, [(0x4B, 25), (0x22, 15)]),
    "AMPHAROS": (181, 90, 75, 75, 55, 115, 90, 3, [(0x55, 15), (0x56, 20)]),
    "FURRET": (162, 85, 76, 64, 90, 45, 55, 0, [(0x62, 30), (0x22, 15)]),
    "NOCTOWL": (164, 100, 50, 50, 70, 76, 96, 0, [(0x11, 35), (0x5F, 20)]),
    "SNORLAX": (143, 160, 110, 65, 30, 65, 110, 5, [(0x22, 15), (0x59, 10)]),
    "MEWTWO": (150, 106, 110, 90, 130, 154, 90, 5, [(0x5E, 10), (0x3A, 10)]),
    "MAGNEMITE": (81, 25, 35, 70, 45, 95, 55, 0, [(0x21, 35), (0x54, 30), (0x31, 20), (0x30, 20)]),
    "TYRANITAR": (248, 100, 134, 110, 61, 95, 100, 5, [(0x59, 10), (0x2C, 25)]),
}

ITEMS = {"NONE": 0, "BRIGHTPOWDER": 0x03, "QUICKCLAW": 0x49, "KINGSROCK": 0x52, "FOCUSBAND": 0x77, "LEFTOVERS": 0x92,
         "GOLDBERRY": 0xAE}

LAYOUT = {
    # party list, checksum range end (inclusive), checksum location, second check byte
    "gs": (0x288A, 0x2D68, 0x2D69, 0x2D6B),
    "crystal": (0x2865, 0x2B82, 0x2D0D, 0x2D0F),
}


def text(s, n=11):
    out = [CHARS[c] for c in s.upper()][: n - 1] + [0x50]
    return bytes(out + [0x50] * (n - len(out)))


def exp_for(level, growth):
    n = level
    if growth == 0:
        return n ** 3
    if growth == 5:
        return 5 * n ** 3 // 4
    return max(0, int(6 * n ** 3 / 5 - 15 * n * n + 100 * n - 140))


def stat(base, dv, level, hp=False):
    v = ((base + dv) * 2) * level // 100
    return v + level + 10 if hp else v + 5


def mon(name, level, ot_id, item="NONE", known=""):
    dex, bhp, batk, bdef, bspd, bsatk, bsdef, growth, moves = SPECIES[name]
    if known:
        moves = [(int(m, 0), 5) for m in known.split("+")]
    atk = dfn = spd = spc = 10
    hpdv = ((atk & 1) << 3) | ((dfn & 1) << 2) | ((spd & 1) << 1) | (spc & 1)
    hp = stat(bhp, hpdv, level, True)
    b = bytearray(48)
    b[0] = dex
    b[1] = ITEMS[item]
    for i, (mid, _) in enumerate(moves[:4]):
        b[2 + i] = mid
    b[6:8] = ot_id.to_bytes(2, "big")
    b[8:11] = exp_for(level, growth).to_bytes(3, "big")
    b[21] = (atk << 4) | dfn
    b[22] = (spd << 4) | spc
    for i, (_, pp) in enumerate(moves[:4]):
        b[23 + i] = pp
    b[27] = 70  # happiness
    b[31] = level
    b[34:36] = hp.to_bytes(2, "big")
    b[36:38] = hp.to_bytes(2, "big")
    for i, (base, dv) in enumerate([(batk, atk), (bdef, dfn), (bspd, spd), (bsatk, spc), (bsdef, spc)]):
        b[38 + i * 2: 40 + i * 2] = stat(base, dv, level).to_bytes(2, "big")
    return bytes(b)


def build(game, player, rival, ot_id, party):
    sav = bytearray(0x8000)
    plist, last, csum, check2 = LAYOUT[game]
    sav[0x2008] = 0x63  # check bytes GbSave_LoadMainSave tests (0x63 before the data, 0x7F after the checksum)
    sav[check2] = 0x7F
    sav[0x2009:0x200B] = ot_id.to_bytes(2, "big")
    sav[0x200B:0x2016] = text(player)
    sav[0x2021:0x202C] = text(rival)
    sav[plist] = len(party)
    for i, (name, *_) in enumerate(party):
        sav[plist + 1 + i] = SPECIES[name][0]
    sav[plist + 1 + len(party)] = 0xFF
    for i, (name, level, *held) in enumerate(party):
        sav[plist + 8 + i * 48: plist + 8 + (i + 1) * 48] = mon(name, level, ot_id, *held)
        sav[plist + 0x128 + i * 11: plist + 0x128 + (i + 1) * 11] = text(player)
        sav[plist + 0x16A + i * 11: plist + 0x16A + (i + 1) * 11] = text(name)
    total = sum(sav[0x2009: last + 1]) & 0xFFFF
    sav[csum: csum + 2] = total.to_bytes(2, "little")
    return bytes(sav)


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    out = argv[1]
    opts = {"--game": "gs", "--player": "GOLD", "--rival": "SILVER", "--id": "12345", "--party": "CYNDAQUIL:5"}
    i = 2
    while i < len(argv):
        if argv[i] not in opts or i + 1 >= len(argv):
            print(f"unknown or incomplete option {argv[i]}")
            return 1
        opts[argv[i]] = argv[i + 1]
        i += 2
    party = []
    for item in opts["--party"].split(","):
        name, level, held, known = (item.split(":") + ["NONE", ""][item.count(":") - 1:])[:4]
        party.append((name.upper(), int(level), held.upper(), known))
    if not 1 <= len(party) <= 6:
        print("party must hold 1..6 Pokémon")
        return 1
    with open(out, "wb") as f:
        f.write(build(opts["--game"], opts["--player"], opts["--rival"], int(opts["--id"]), party))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
