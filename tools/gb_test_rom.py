#!/usr/bin/env python3 -I
"""Test cartridges for the GB Tower emulator's rarely used paths (replays/gb_tower_*). Nothing here is a game: the
ROMs are written from scratch (sgb) or are a copy of a ROM you own with its header changed (jp_gold).

    python3 -I tools/gb_test_rom.py sgb gb/sgbtest.gb
    python3 -I tools/gb_test_rom.py modded gb/gold_mod.gb --from gb/gold.gb
    python3 -I tools/gb_test_rom.py jp_gold_sav replays/gb/gold_jp.sav --from replays/gb/gold_lab.sav

sgb: a 32 KB ROM titled "POKEMON RED" (the Tower only runs the seven games it knows by title; a ROM it does not know by
  its checksums is read whole and checked against its header checksum, which is what this one passes). It starts in
  Super Game Boy mode and sends the SGB packets no real cartridge of the five Gen 1/2 games sends: PAL01, PAL23, PAL03,
  PAL12, ATTR_LIN, ATTR_DIV, ATTR_CHR, ATTR_BLK, PAL_SET with an attribute file, ATTR_SET, then halts.
modded: any of your ROMs with one byte changed (checksum fixed): an "unknown cartridge" for the Tower.
jp_gold: Pokemon Gold with the destination code 0 (Japan) and version 0, header and global checksums fixed. The
  Tower patches three banks of early Japanese Gold/Silver as they load; it only does so for a Japanese header. Run it with
  PORT_GB_REGION_COMPAT=0 (the port otherwise presents Japanese carts as western ones).
jp_gold_sav: the save for it: the Japanese record check (sum over 0xC83 bytes at 0x2009, stored at 0x2D0D) with
  the counter at 0x99D at 11, so the Tower rewrites the stored sum.
"""
import argparse
import struct
import sys

LOGO = bytes.fromhex(
    "CEED6666CC0D000B03730083000C000D0008111F8889000EDCCC6EE6DDDDD999BBBB67636E0EECCCDDDC999FBBB9333E")


def fix_header(rom):
    rom[0x14D] = 0
    c = 0
    for i in range(0x134, 0x14D):
        c = (c - rom[i] - 1) & 0xFF
    rom[0x14D] = c
    rom[0x14E] = rom[0x14F] = 0
    total = sum(rom) & 0xFFFF
    rom[0x14E] = total >> 8
    rom[0x14F] = total & 0xFF
    return rom


class Asm:
    """The few LR35902 opcodes the packet sender needs, with labels for the relative jumps."""

    def __init__(self, origin):
        self.origin = origin
        self.code = bytearray()
        self.labels = {}
        self.fix = []

    def at(self):
        return self.origin + len(self.code)

    def label(self, name):
        self.labels[name] = self.at()

    def emit(self, *b):
        self.code += bytes(b)

    def jr(self, op, name):
        self.emit(op, 0)
        self.fix.append((len(self.code) - 1, name))

    def abs16(self, op, name):
        self.emit(op, 0, 0)
        self.fix.append((len(self.code) - 2, name, "abs"))

    def done(self):
        for f in self.fix:
            if len(f) == 3:
                struct.pack_into("<H", self.code, f[0], self.labels[f[1]])
            else:
                rel = self.labels[f[1]] - (self.origin + f[0] + 1)
                assert -128 <= rel <= 127, f[1]
                self.code[f[0]] = rel & 0xFF
        return bytes(self.code)


def pk(*b):
    assert len(b) <= 16
    return bytes(b) + bytes(16 - len(b))


def col(r, g, b):
    v = (r & 31) | ((g & 31) << 5) | ((b & 31) << 10)
    return [v & 0xFF, v >> 8]


def pal(c0, c1, c2, c3, c5=None, c6=None, c7=None):
    out = []
    for c in (c0, c1, c2, c3) + ((c5, c6, c7) if c5 else ()):
        out += col(*c)
    return out


def sgb_packets():
    w, r, g, b, k = (31, 31, 31), (31, 0, 0), (0, 31, 0), (0, 0, 31), (0, 0, 0)
    pkts = [
        pk(0x01, *pal(w, r, g, b, k, r, g)),  # PAL01: palettes 0 and 1
        pk(0x09, *pal(w, g, b, r, k, g, b)),  # PAL23
        pk(0x11, *pal(w, b, r, g, k, b, r)),  # PAL03
        pk(0x19, *pal(w, r, b, g, k, r, b)),  # PAL12
        pk(0x21, 1, 7, 0x2A, 4, 4, 12, 12),   # ATTR_BLK: one set (inside, line, outside)
        pk(0x29, 3, 0x05, 0x80 | 0x20 | 3, 0x40 | 7),  # ATTR_LIN: a vertical, a horizontal, a vertical line
        pk(0x31, 0x40 | 0x24, 9),  # ATTR_DIV: a horizontal split
        pk(0x31, 0x1B, 10),        # ATTR_DIV: a vertical split
        pk(0x39, 3, 4, 8, 0, 0, 0xE4, 0x1B),  # ATTR_CHR: 8 cells, left to right
        pk(0x39, 18, 16, 12, 0, 1, 0x1B, 0xE4, 0x55),  # ATTR_CHR: 12 cells, top to bottom, wrapping
        pk(0x51, 1, 0, 2, 0, 3, 0, 4, 0, 0x80 | 2),  # PAL_SET with attribute file 2 (bit 7)
        pk(0x51, 5, 0, 6, 0, 7, 0, 8, 0, 0x80 | 0x40 | 1),  # ... and a mask cancel
        pk(0xB1, 0x40 | 3),  # ATTR_SET: file 3, cancel the mask
    ]
    return pkts


def sgb_rom():
    rom = bytearray(0x8000)
    rom[0x100:0x104] = bytes([0x00, 0xC3, 0x50, 0x01])
    rom[0x104:0x134] = LOGO
    rom[0x134:0x134 + 11] = b"POKEMON RED"
    rom[0x144:0x146] = b"01"  # the new licensee code the Game Pak check wants
    rom[0x146] = 0x03   # SGB support
    rom[0x147] = 0x03   # MBC1 + RAM + battery: the Transfer Pak probes the cartridge RAM
    rom[0x149] = 0x02   # 8 KB
    rom[0x14A] = 1      # not Japan
    rom[0x14B] = 0x33   # the old licensee code that enables SGB functions
    pkts = sgb_packets()
    a = Asm(0x150)
    a.emit(0xF3)                        # DI
    a.emit(0x31, 0xFE, 0xFF)            # LD SP,$FFFE
    a.abs16(0x21, "packets")            # LD HL,packets
    a.emit(0x0E, len(pkts))             # LD C,n
    a.label("next")
    a.emit(0xC5)                        # PUSH BC
    a.abs16(0xCD, "send")               # CALL send
    a.emit(0xC1)                        # POP BC
    a.emit(0x0D)                        # DEC C
    a.jr(0x20, "next")                  # JR NZ,next
    a.label("forever")
    a.emit(0x76)                        # HALT
    a.jr(0x18, "forever")               # JR forever
    a.label("send")
    a.emit(0xAF, 0xE0, 0x00)            # XOR A; LDH (0),A: reset pulse
    a.emit(0x3E, 0x30, 0xE0, 0x00)      # LD A,$30; LDH (0),A
    a.emit(0x06, 16)                    # LD B,16
    a.label("byte")
    a.emit(0x2A, 0x57, 0x1E, 8)         # LD A,(HL+); LD D,A; LD E,8
    a.label("bit")
    a.emit(0x3E, 0x10)                  # LD A,$10 (a one bit)
    a.emit(0xCB, 0x3A)                  # SRL D
    a.emit(0x38, 0x02)                  # JR C,+2
    a.emit(0x3E, 0x20)                  # LD A,$20 (a zero bit)
    a.emit(0xE0, 0x00)                  # LDH (0),A
    a.emit(0x3E, 0x30, 0xE0, 0x00)      # LD A,$30; LDH (0),A
    a.emit(0x1D)                        # DEC E
    a.jr(0x20, "bit")
    a.emit(0x05)                        # DEC B
    a.jr(0x20, "byte")
    a.emit(0x3E, 0x20, 0xE0, 0x00)      # the stop bit
    a.emit(0x3E, 0x30, 0xE0, 0x00)
    a.emit(0xC9)                        # RET
    a.label("packets")
    code = a.done()
    code += b"".join(pkts)
    rom[0x150:0x150 + len(code)] = code
    return fix_header(rom)


def jp_gold_rom(src):
    rom = bytearray(open(src, "rb").read())
    assert bytes(rom[0x134:0x13F]) == b"POKEMON_GLD", "not Pokemon Gold"
    rom[0x14A] = 0
    rom[0x14C] = 0
    return fix_header(rom)


def modded(src):
    """A copy of a ROM with one byte of its last bank changed and the global checksum fixed: the Tower does not know it
    by its checksums, so it reads the whole ROM through the Transfer Pak and checks it against the header."""
    rom = bytearray(open(src, "rb").read())
    rom[-2] ^= 0x01
    return fix_header(rom)


def jp_gold_sav(src):
    sav = bytearray(open(src, "rb").read())
    for i in range(6):
        sav[0x200B + i] = 0x50
    sav[0x99D] = 11
    total = sum(sav[0x2009:0x2009 + 0xC83]) & 0xFFFF
    sav[0x2D0D] = total & 0xFF
    sav[0x2D0E] = total >> 8
    return sav


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("kind", choices=["sgb", "jp_gold", "jp_gold_sav", "modded"])
    ap.add_argument("out")
    ap.add_argument("--from", dest="src")
    a = ap.parse_args()
    if a.kind == "sgb":
        data = sgb_rom()
    else:
        if not a.src:
            sys.exit("%s needs --from" % a.kind)
        data = {"jp_gold": jp_gold_rom, "jp_gold_sav": jp_gold_sav, "modded": modded}[a.kind](a.src)
    open(a.out, "wb").write(data)


if __name__ == "__main__":
    main()
