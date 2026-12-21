#!/usr/bin/env python3 -I
"""Reads the Stadium 2 battle engine's data tables out of the US ROM, to prove which engine functions no input can reach.

Usage: tools/evidence/battle_tables.py [--rom ROM] commands | anim-effects | anim-opcodes
  commands      the battle-script commands (D_84185EB0 slots) that no move's effect script uses: Battle_LoadMoveCommandStream
                copies D_84185C3C[effect] (157 scripts) and effect = D_8009782A[move * 6]; lists the unused effects too
  anim-effects  the per-effect start slots of D_84183700 that no animation record (D_84182A5C, with its D_84182A18 pairs
                and D_84182A30 lists) ever starts (func_8410922C)
  anim-opcodes  the animation-script opcodes (D_8416A218) that none of the 396 scripts of D_84182154 uses
Addresses are the fragment 79 (battle engine) ones: ROM offset = vram - 0x83D90770. Names come from src/port/generated/lift_data.c.
"""
import os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
FRAG_ROM = 0x36F890   # fragment 79 in the ROM; its vram base is 0x84100000


def read_rom(path):
    with open(path, "rb") as f:
        return f.read()


def frag(rom, vram, n, fmt):
    o = FRAG_ROM + (vram - 0x84100000)
    return struct.unpack(">" + fmt * n, rom[o:o + n * struct.calcsize(fmt)])


def names():
    d = {}
    with open(os.path.join(ROOT, "src/port/generated/lift_data.c")) as f:
        for l in f:
            m = re.match(r"\s*\{ 0x(8[0-9A-F]{7}), \(void\*\)(\w+) \},", l)
            if m:
                d[int(m.group(1), 16)] = m.group(2)
    return d


def commands(rom):
    mb = 0x8009782A - 0x7FFFF400  # move table: 6 bytes per move, byte 0 = effect
    used_effects = {rom[mb + m * 6] for m in range(1, 252)}
    scripts = {}
    for e in range(157):
        p = frag(rom, 0x84185C3C + 4 * e, 1, "I")[0]
        o = FRAG_ROM + (p - 0x84100000)
        s = []
        while rom[o] != 0xFF:
            s.append(rom[o]); o += 1
        scripts[e] = s
    live = set()
    for e in used_effects:
        if e in scripts:
            live |= set(scripts[e])
    nm = names()
    print("effects used by no move:", [e for e in scripts if e not in used_effects])
    for c in range(168):
        if c not in live:
            p = frag(rom, 0x84185EB0 + 4 * c, 1, "I")[0]
            print(c, nm.get(p), "only in effects", [e for e in scripts if c in scripts[e]])


def lst(rom, i):
    p = frag(rom, 0x84182A30 + 4 * i, 1, "I")[0]
    o = FRAG_ROM + (p - 0x84100000)
    out = []
    while struct.unpack(">H", rom[o:o + 2])[0]:
        out.append(struct.unpack(">H", rom[o:o + 2])[0]); o += 2
    return out


def anim_words(rom, idx):
    w0, w1 = frag(rom, 0x84182A5C + 8 * idx, 2, "H")
    res = []
    def ex(w):
        res.extend(lst(rom, w - 0x8000) if w & 0x8000 else [w])
    if w0 & 0x8000: ex(w0)
    elif w0 & 0x4000:
        a = frag(rom, 0x84182A18 + 4 * (w0 - 0x4000), 2, "H"); ex(a[0]); ex(a[1])
    else: ex(w0)
    ex(w1)
    return res


def anim_effects(rom):
    used = set()
    for i in range(304):
        used |= {w & 0xFFF for w in anim_words(rom, i) if w >= 0x2000}
    for i in range(11):
        used |= {w & 0xFFF for w in lst(rom, i) if w >= 0x2000}
    nm = names()
    print("effect slots started by an animation:", sorted(used))
    for e in range(30):
        if e not in used:
            p = frag(rom, 0x84183700 + 4 * e, 1, "I")[0]
            print("never started:", e, nm.get(p))


def anim_opcodes(rom):
    sizes = [frag(rom, 0x8416A218 + 8 * i, 2, "I")[1] for i in range(18)]
    used = set()
    for w in range(400):
        p = frag(rom, 0x84182154 + 4 * w, 1, "I")[0]
        if not 0x84100000 <= p < 0x84200000:
            continue
        o = FRAG_ROM + (p - 0x84100000)
        while True:
            op = rom[o]
            if op >= 18: break
            used.add(op)
            if op == 0: break
            o += sizes[op]
    print("opcodes used:", sorted(used), "never used:", [i for i in range(18) if i not in used])


def main():
    a = sys.argv[1:]
    rom = os.environ.get("ROM", "")
    if a[:1] == ["--rom"]:
        rom = a[1]; a = a[2:]
    if not rom or not a:
        print(__doc__); sys.exit(2)
    r = read_rom(rom)
    {"commands": commands, "anim-effects": anim_effects, "anim-opcodes": anim_opcodes}[a[0]](r)


if __name__ == "__main__":
    main()
