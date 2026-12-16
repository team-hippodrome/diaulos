#!/usr/bin/env python3
"""Mobile Stadium's records, for the replay fixtures: the <save>.mobile sidecar of a Crystal cartridge and the N64-side
banks of a flash image.

Mobile Stadium (PORT_MOBILE_STADIUM=1) keeps the US Crystal's records in a file next to the GB save, in the port's own
layout (src/port/transfer_pak.cpp Port_GbMobileLoad/Store, game/src/585D0.c, game/src/fragments/mobile_stadium):
  0x00 "PSMB"  0x04 u32 version 1  0x08 u32 Dld size 0x1000  0x0C u32 Ptp size 0x220  0x10 u8 profile count
  0x14 u32 CRC-32 (zlib's) of the two blocks  0x40 Dld block  0x1040 Ptp block
  Dld: [0] team count (<= 3), [1] rule count (<= 5), rules of 68 bytes from +0x10, teams of 1168 bytes from +0x180
  Ptp: the one 544-byte profile (the profile's own name, trainer id and 6 Pokemon of 88 bytes)
The N64 Game Pak side (the "expanded" banks of Organize Data: 8 rules, 6 teams, 8 profiles) is in the flash image
(save record types 24, 25 and 27, bank 3 of 0x4000 bytes, a copy 0x10000 later), the same records in a stored form: a team
is the first 0x480 bytes of the 1168, a rule 0x48 bytes (func_800519AC), a profile 0x10 + 6 * 0x3C bytes (func_80053E08).

The team and the profile below are what the port itself seeds from tools/gb_saves.py's crystal_lab party (the first run of
Battle Data writes them); every team of a fixture is a copy of the team (with its own label), every profile a copy of the
profile. Nothing here is ROM data. Integers are little-endian, as the port's files are.
"""
import base64
import struct
import zlib

TEAM_Z = "eNrrmtgxKYABDBwYvYM8gxkwwUMBBoYZDIq6INZndmSZVauUNRgY3PghvKb2jq6+iR2TG4AGdoHMhQAGAQZFmSSBhwIGTGh6+eWU3bggvP6O5raWGRCXIOtdyKAIdoE0A5peIOnGDOFNaumdPLFlcgC63p8MsRYgvVFJTCh6JVmBeo0gvO4pbR0N0ABA1ksMIE4V9fUSC7pG43bYxu1Ag//4wQNgNKREMHExMDLEg1S/J2SeApQGAFHFk+M="
PROFILE_Z = "eNrzDvIMZoCChwIMDD8ZYi1ArKgkJgYEWLVKkpWBwc0Ixl8GhJkMExlqgeRKBp9Qd09HhhAGR6CMN8K8h10TOyYFQADDQgZFsA3SDAwo5ioDSTdmGJ8fCDkY2BnYgJiDIdjVLyTIFb+5AgyKMkkCDwUMmNDM5ZdTduOC8WWAUABothADHxAGeLq4u0YyhOAzdwaDoi7IvZ/Z0czVALqXH8ZXA0IxBmkGUTDp7OHp7R/kidfcoQYAUGg8Ww=="
TEAM_SIZE, PROFILE_SIZE, RULE_SIZE = 1168, 0x220, 68
DLD_SIZE, PTP_SIZE = 0x1000, 0x220
DLD_RULES, DLD_TEAMS = 0x10, 0x180
MAX_TEAMS, MAX_RULES = 3, 5  # a Game Boy cartridge's bank (the N64's: 6, 8 and 8 profiles)

RECORD_BANK = 3 * 0x4000
FLASH_COPY = 0x10000
# flash record: (offset in bank 3, size, entries from, stored entry size, capacity)
N64_BANKS = {"rules": (0x66C, 0x250, 4, 0x48, 8), "teams": (0x8BC, 0x1B10, 8, 0x480, 6), "profiles": (0x285C, 0xBD0, 4, 0x178, 8)}

# a rule's flags word (+0x40): bit 31 set = the level total of all six stands for the best three (func_83000274), bits 30 and 29
# clear = the duplicate and same-species scans run; Rule Edit's defaults are 0x0C000000
FLAGS_THREE = 0x0C000000
FLAGS_ALL = 0x8C000000


def team_record(label=None):
    team = bytearray(zlib.decompress(base64.b64decode(TEAM_Z)))
    if label:  # both parts' labels (Fragment7ExportTeam: name[11], flags, active, then label[23])
        for part in (0, 476):
            team[part + 0x0D:part + 0x0D + 23] = label.encode("ascii")[:22].ljust(23, b"\0")
    return bytes(team)


def profile_record(name=None):
    p = bytearray(zlib.decompress(base64.b64decode(PROFILE_Z)))
    if name:
        p[0:12] = name.encode("ascii")[:11].ljust(12, b"\0")
    return bytes(p)


def rule_record(name, flags=FLAGS_THREE, lo=1, hi=100, total=300, species_mask=None):
    """a 68-byte rule record (Fragment82DeckEntry): name, the species bit array, the level window and total, the flags word"""
    r = bytearray(RULE_SIZE)
    r[0:0x14] = name.encode("ascii")[:19].ljust(0x14, b"\0")
    r[0x14:0x34] = species_mask if species_mask is not None else b"\xFF" * 32
    struct.pack_into("<HBBHhhhI", r, 0x34, 14, lo, hi, total, 0x17, -1, -1, flags)
    return bytes(r)


def sidecar(teams=(), rules=(), profile=None):
    """the bytes of a <save>.mobile file: up to 3 teams, 5 rules and one profile (None = no profile)"""
    if len(teams) > MAX_TEAMS or len(rules) > MAX_RULES:
        raise ValueError("a Game Boy cartridge's bank holds %d teams and %d rules" % (MAX_TEAMS, MAX_RULES))
    dld = bytearray(DLD_SIZE)
    dld[0], dld[1] = len(teams), len(rules)
    for i, r in enumerate(rules):
        dld[DLD_RULES + i * RULE_SIZE:DLD_RULES + (i + 1) * RULE_SIZE] = r
    for i, t in enumerate(teams):
        dld[DLD_TEAMS + i * TEAM_SIZE:DLD_TEAMS + (i + 1) * TEAM_SIZE] = t
    ptp = bytearray(PTP_SIZE)
    if profile is not None:
        ptp[:] = profile
    blocks = bytes(dld) + bytes(ptp)
    head = bytearray(0x40)
    struct.pack_into("<4sIIIBxxxI", head, 0, b"PSMB", 1, DLD_SIZE, PTP_SIZE, 1 if profile is not None else 0, zlib.crc32(blocks))
    return bytes(head) + blocks


def parse_sidecar(data):
    """(teams, rules, profile or None) of a sidecar, for checks"""
    assert data[:4] == b"PSMB" and struct.unpack_from("<I", data, 0x14)[0] == zlib.crc32(data[0x40:])
    dld, ptp = data[0x40:0x40 + DLD_SIZE], data[0x40 + DLD_SIZE:]
    teams = [dld[DLD_TEAMS + i * TEAM_SIZE:DLD_TEAMS + (i + 1) * TEAM_SIZE] for i in range(dld[0])]
    rules = [dld[DLD_RULES + i * RULE_SIZE:DLD_RULES + (i + 1) * RULE_SIZE] for i in range(dld[1])]
    return teams, rules, (ptp if data[0x10] else None)


def stored_rule(r):
    """func_800519AC: the 0x44 record as the flash keeps it (0x48)"""
    s = bytearray(0x48)
    flags = struct.unpack_from("<I", r, 0x40)[0]
    s[0], s[1] = r[0x36], r[0x37]
    s[2:4] = r[0x38:0x3A]
    for k in range(6):
        s[4 + k] = flags >> (31 - k) & 1
    s[0x0B] = r[0x34]
    s[0x14:0x34] = r[0x14:0x34]
    s[0x34:0x48] = r[0:0x14]
    return bytes(s)


def stored_team(t):
    return bytes(t[:0x480])


def _gb_text(s):
    """the Game Boy text of s (capitals, lower case, digits, space), 0x50-terminated"""
    out = bytearray()
    for c in s[:10]:
        out.append(0x80 + ord(c) - 65 if "A" <= c <= "Z" else 0xA0 + ord(c) - 97 if "a" <= c <= "z" else
                   0xF6 + int(c) if c.isdigit() else 0x7F)
    return bytes(out) + b"\x50"


def stored_profile(p):
    """func_80053E08: the 0x220 profile as the flash keeps it (0x178): the name, the u32 at +0xC, six Pokemon of 0x3C bytes"""
    s = bytearray(0x178)
    s[0:12] = _gb_text(p[0:12].split(b"\0")[0].decode("ascii", "replace")).ljust(12, b"\x50")[:12]  # a profile's name is game text
    s[0x0C:0x10] = p[0x0C:0x10]
    for i in range(6):
        m = p[0x10 + i * 0x58:0x10 + (i + 1) * 0x58]
        o = 0x10 + i * 0x3C
        s[o:o + 0x24] = m[0:0x24]
        s[o + 0x30:o + 0x3B] = m[0x4C:0x57]
        nick = m[0x34:0x40].split(b"\0")[0].decode("ascii", "replace")
        s[o + 0x24:o + 0x30] = _gb_text(nick).ljust(12, b"\x50")[:12] if m[0] else bytes(12)
    return bytes(s)


def seal(rec, size):
    struct.pack_into("<HH", rec, size - 6, 0x5033, 0x7630)  # "P3" "v0", then the checksum of all but its own two bytes
    struct.pack_into("<H", rec, size - 2, sum(rec[:size - 2]) & 0xFFFF)


def write_n64_banks(img, teams=(), rules=(), profiles=()):
    """puts the lists into a flash image (a bytearray, port byte order) as the N64 Game Pak's banks, both copies"""
    for kind, items, conv in (("rules", rules, stored_rule), ("teams", teams, stored_team), ("profiles", profiles, stored_profile)):
        off, size, first, esize, cap = N64_BANKS[kind]
        if len(items) > cap:
            raise ValueError("%s: at most %d" % (kind, cap))
        rec = bytearray(size)
        rec[0], rec[1] = 1, len(items)
        for i, it in enumerate(items):
            c = conv(it)
            assert len(c) == esize
            rec[first + i * esize:first + (i + 1) * esize] = c
        seal(rec, size)
        for base in (RECORD_BANK + off, RECORD_BANK + off + FLASH_COPY):
            img[base:base + size] = rec
    return img
