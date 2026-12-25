#!/usr/bin/env python3
"""Stadium 2 save editor: sets the progress fields the debug ROM's Back Up Editor (fragment71) edits.

Writes a 128 KiB flash image (the game's save) with the progress record (save record type 20, func_80051138: flash
bank 3 + 0x1A0, 0x60 bytes, a copy at +0x10000) changed, for the port (PORT_FLASH_FILE, host byte order) or for ares
(ARES_REF_FLASH, N64 byte order). screen_diff routes take it with `@save <edit>...`: run.py writes both orders.

    python3 tools/save_editor.py out.flash --order n64 --set round1.rival_arrives=1 --preset round1_clear
    python3 tools/save_editor.py out.flash --base port.flash --order port --show

Without --base the image starts erased (0xFF) and the record starts as the game's own reset of it
(func_80052928 case 20); the game resets the other records at boot as it does on a blank save.

Field names follow the Back Up Editor's labels (its menu text, fragment71 rows 3-12; ROUND SWITCH picks the round):
  johto (GYM LEADER-JYOTO, u16 +0), kanto (GYM LEADER-KANTO, u16 +2), elite4 (ELITE FOUR, u16 +4),
  littlecup (+6), pokecup (+7), challengecup (+8), primecup (+9), rival_defeated (RIVAL DEFEATED, +0xA),
  rival_arrives (RIVAL ARRIVES, +0xB), gymleader_demo (GYMLEADER-DEMO, +0xC)
  of round1 / round2 (the two 0x18-byte round records at record +0x1C / +0x34, func_80055EF0).

academy=N clears the first N classes of Earl's Pokemon Academy (1 Trainer, 2 also Gym Leader, 3 also Elite Four), which
opens the class after them. It is kept in another record (save record type 19, func_800510CC), written the same way.
"""
import argparse
import os
import struct
import sys

FLASH_SIZE = 0x20000
RECORD20 = 3 * 0x4000 + 0x1A0  # bank 3 (func_80050D20(0x14)), record at +0x1A0 (func_80051138)
BACKUP = 0x10000               # func_80054E48 writes the backup copy 0x200 pages later
SIZE20 = 0x60
ROUNDS = {"round1": 0x1C, "round2": 0x34}
RECORD19 = 3 * 0x4000 + 0x618  # bank 3 (func_80050D20(0x13)), record at +0x618 (func_800510CC)
SIZE19 = 0x54
# Earl's Pokemon Academy, all bytes: the Skill Test result against each student (func_80054488, 1 = won with the right
# team) and the marks on the classroom board (func_800545B4: lecture, Wisdom Test and Skill Test of the three classes).
ACADEMY_STUDENTS = 0x2F
ACADEMY_MARKS = 0x3F
ACADEMY_CLASS_STUDENTS = (range(0, 7), range(7, 12), range(12, 16))
FIELDS = {  # name: (offset in the round record, struct format)
    "johto": (0x0, "H"), "kanto": (0x2, "H"), "elite4": (0x4, "H"),
    "littlecup": (0x6, "B"), "pokecup": (0x7, "B"), "challengecup": (0x8, "B"), "primecup": (0x9, "B"),
    "rival_defeated": (0xA, "B"), "rival_arrives": (0xB, "B"), "gymleader_demo": (0xC, "B"),
}
# Fields of the record itself (not of a round): stages = the Free Battle stage list's unlock bits (func_80054AA0 /
# func_80054AF4, one bit per stage id; fragment6 D_831038E0 lists ids 0x00-0x1D). all_stages sets every one.
# round = the main menu's round switch (fragment17 func_8220B... toggles bit 0 of the u16 at record +6, read back by
# func_80069F20 through func_8005487C): round=2 plays round 2 (the round 2 Rival, cups and castle). The game reads it
# as a u16, so it is written as one in either byte order.
# academy_extra: the byte at +7 (bit 0 = 0x100 of the u16 at +6, the Academy's D_8AF2BE8A): with all three medals it makes
# func_8AF00020 return 1 (func_8AF244D0), which unlocks the fourth move column of the Library's move lists.
# prize0 / prize1: the two prize Pokemon waiting in the Lab (bytes +0x54 / +0x55, func_800549DC / func_80054A24; the prize
# award sets one, the Lab hall shows it and hands it to a cartridge): 1 = waiting
# mg_unlocks: the first of the four u16 Mini-Game Park unlock flags (record +0x4C, func_8005493C): bit 2 (value 4, set by
# func_87E07BD0) makes the Park's top COM level (session level 3, first row of the level menu) selectable
RECORD_FIELDS = {"stages": (0x0C, "I"), "round": (0x06, "H"), "academy_extra": (0x07, "B"),
                 "prize0": (0x54, "B"), "prize1": (0x55, "B"), "mg_unlocks": (0x4C, "H")}
ALL_STAGES = 0x3FFFFFFF
# The values the Back Up Editor toggles to (fragment71 func_8F3003A0).
FULL = {"johto": 0xFFFF, "kanto": 0xFF, "elite4": 0xFFFF, "littlecup": 15, "pokecup": 15, "challengecup": 15,
        "primecup": 15, "gymleader_demo": 0xFF}
PRESETS = {
    # every cup and every castle room of the round cleared (what func_800560F0 checks, plus Kanto bit 8 it also
    # wants), the rival not met yet: the next White City visit brings the rival
    "clear": dict(FULL, kanto=0x1FF),
    # the rival waiting in White City (RIVAL ARRIVES set, not defeated)
    "rival": dict(FULL, kanto=0x1FF, rival_arrives=1, rival_defeated=0),
}


# The Earl's Academy record (save record type 19, func_800510CC: bank 3 = func_80050D20(0x13) + 0x618, 0x54 bytes,
# a copy at +0x10000): the nine completion bytes at +0x3F (func_8005453C / func_800545B4), index = activity * 3 + class
# (activity 0 = lectures, 1 = Wisdom Test, 2 = Skill Test (VS); class 0 = Trainer Class, 1 = Gym Leader, 2 = Elite Four).
# func_8AC004E0 (the medal check) wants all three activities of a class at 1.
ACADEMY_ITEMS = 0x3F
ACADEMY_MEDALS = 0x4B  # func_80054794 / func_800547F4


def checksum(rec):
    return sum(rec[:-2]) & 0xFFFF  # Save_Checksum: every byte but the checksum's own two


def valid(rec, e):
    magic, version, csum = struct.unpack(e + "HHH", rec[-6:])
    return magic == 0x5033 and version == 0x7630 and csum == checksum(rec)


def reset_record(e):
    rec = bytearray(SIZE20)  # Save_ClearRecord
    rec[5] |= 1
    flags = 0
    for bit in (0x1C, 0x19, 0x18, 0x17, 0x1A, 0x1B):  # func_80054AF4
        flags |= 1 << bit
    struct.pack_into(e + "I", rec, 0x0C, flags)
    rec[0] |= 1
    return rec


def reset_record19():
    rec = bytearray(SIZE19)  # func_80052928 case 19
    rec[0] |= 1
    rec[0x48:0x4B] = bytes((0x19, 0xF, 5))
    return rec


def read_record(img, off, size, e):
    """the record at off, or its backup copy; None if neither is valid"""
    for at in (off, off + BACKUP):
        cand = img[at:at + size]
        if valid(cand, e):
            return bytearray(cand)
    return None


def write_record(img, off, rec, e):
    seal(rec, e)
    img[off:off + len(rec)] = rec
    img[off + BACKUP:off + BACKUP + len(rec)] = rec


def clear_academy(rec, classes):
    for c in range(classes):
        for student in ACADEMY_CLASS_STUDENTS[c]:
            rec[ACADEMY_STUDENTS + student] = 1
        for test in range(3):
            rec[ACADEMY_MARKS + test * 3 + c] = 1


def seal(rec, e):
    struct.pack_into(e + "HH", rec, len(rec) - 6, 0x5033, 0x7630)  # func_80051610: "P3" "v0"
    struct.pack_into(e + "H", rec, len(rec) - 2, checksum(rec))


def show(rec, e):
    for rnd, base in ROUNDS.items():
        vals = []
        for name, (off, fmt) in FIELDS.items():
            vals.append("%s=0x%X" % (name, struct.unpack_from(e + fmt, rec, base + off)[0]))
        print(rnd + ": " + " ".join(vals))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", help="flash image to write")
    ap.add_argument("--base", help="flash image to start from (same byte order as --order)")
    ap.add_argument("--order", choices=("port", "n64"), required=True,
                    help="port: host (little-endian) order, as the port's diaulos.flash; n64: as ares / a real cart")
    ap.add_argument("--preset", action="append", default=[],
                    help="ROUND:NAME, NAME one of %s (e.g. round1:rival)" % ", ".join(PRESETS))
    ap.add_argument("--set", action="append", default=[],
                    help="ROUND.FIELD=VALUE (e.g. round1.rival_arrives=1), stages=VALUE (Free Battle stage bits), round=2 (the round switch) or academy=1 to 3 (Academy classes cleared)")
    ap.add_argument("--academy", action="append", default=[],
                    help="itemN=V (completion byte N 0-8 of the Academy record), classC=V (all three activities of class C 0-2) medals=V (the medal bits) vsC=MASK (the Skill Test students of class C beaten) or lessonC=MASK (the lecture questions of class C answered right, bit i = question i)")
    ap.add_argument("--mobile-n64", metavar="teams=N,rules=N,profiles=N",
                    help="fill Mobile Stadium's N64 Game Pak banks (save records 25, 24 and 27) with that many copies of the "
                         "records of tools/mobile_records.py: teams up to 6, rules up to 8, profiles up to 8 (Organize Data then "
                         "has a full destination to replace into)")
    ap.add_argument("--show", action="store_true", help="print the round records after editing")
    a = ap.parse_args()
    e = "<" if a.order == "port" else ">"

    img = bytearray(open(a.base, "rb").read()) if a.base else bytearray(b"\xFF" * FLASH_SIZE)
    if len(img) != FLASH_SIZE:
        sys.exit("flash image must be %d bytes (got %d)" % (FLASH_SIZE, len(img)))
    rec = read_record(img, RECORD20, SIZE20, e) or reset_record(e)

    edits = []
    for p in a.preset:
        if p == "all_stages":
            edits.append((None, "stages", ALL_STAGES))
            continue
        rnd, _, name = p.partition(":")
        if rnd not in ROUNDS or name not in PRESETS:
            sys.exit("bad --preset %s (or all_stages)" % p)
        edits += [(rnd, f, v) for f, v in PRESETS[name].items()]
    for s in a.set:
        key, _, val = s.partition("=")
        if key == "academy":
            if val not in ("1", "2", "3"):
                sys.exit("bad --set %s (academy=1, 2 or 3)" % s)
            academy = read_record(img, RECORD19, SIZE19, e) or reset_record19()
            clear_academy(academy, int(val))
            write_record(img, RECORD19, academy, e)
            continue
        if key in RECORD_FIELDS:
            edits.append((None, key, int(val, 0)))
            continue
        rnd, _, field = key.partition(".")
        if rnd not in ROUNDS or field not in FIELDS:
            sys.exit("bad --set %s (fields: %s)" % (s, ", ".join(FIELDS)))
        edits.append((rnd, field, int(val, 0)))
    for rnd, field, val in edits:
        if rnd is None and field == "round":
            off, fmt = RECORD_FIELDS[field]
            cur = struct.unpack_from(e + fmt, rec, off)[0]
            struct.pack_into(e + fmt, rec, off, (cur | 1) if val == 2 else (cur & ~1))
            continue
        if rnd is None:
            off, fmt = RECORD_FIELDS[field]
            struct.pack_into(e + fmt, rec, off, val)
            continue
        off, fmt = FIELDS[field]
        struct.pack_into(e + fmt, rec, ROUNDS[rnd] + off, val)

    write_record(img, RECORD20, rec, e)
    if a.academy:
        arec = read_record(img, RECORD19, SIZE19, e) or reset_record19()
        for t in a.academy:
            key, _, val = t.partition("=")
            if key.startswith("item") and key[4:].isdigit() and int(key[4:]) < 9:
                arec[ACADEMY_ITEMS + int(key[4:])] = int(val, 0)
            elif key.startswith("lesson") and key[6:].isdigit() and int(key[6:]) < 3:
                # lecture questions answered right (func_800542B0: byte i of the record at +2, bit C = class C):
                # bit i of the value = question i (class 0 has 20 questions, classes 1 and 2 have 11)
                for q in range(20):
                    bit = 1 << int(key[6:])
                    if int(val, 0) >> q & 1:
                        arec[2 + q] |= bit
                    else:
                        arec[2 + q] &= ~bit
            elif key.startswith("vs") and key[2:].isdigit() and int(key[2:]) < 3:
                # Skill Test (VS) students beaten (func_80054410: byte +0x2F + index, 1 = won, 2 = lost): class 0 has
                # 7 students (index 0-6), class 1 has 5 (7-11), class 2 has 4 (12-15); bit i of the value = student i
                first, count = [(0, 7), (7, 5), (12, 4)][int(key[2:])]
                for q in range(count):
                    arec[0x2F + first + q] = 1 if int(val, 0) >> q & 1 else 0
            elif key == "medals":  # func_80054794: the medal bits (bit C = class C's medal)
                arec[ACADEMY_MEDALS] = int(val, 0)
            elif key.startswith("class") and key[5:].isdigit() and int(key[5:]) < 3:
                for activity in range(3):
                    arec[ACADEMY_ITEMS + activity * 3 + int(key[5:])] = int(val, 0)
            else:
                sys.exit("bad --academy %s" % t)
        write_record(img, RECORD19, arec, e)
    if a.mobile_n64:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import mobile_records as mr
        counts = {"teams": 0, "rules": 0, "profiles": 0}
        for t in a.mobile_n64.split(","):
            k, _, v = t.partition("=")
            if k not in counts:
                sys.exit("bad --mobile-n64 %s" % t)
            counts[k] = int(v)
        mr.write_n64_banks(img, teams=[mr.team_record("N64 TEAM %d" % i) for i in range(counts["teams"])],
                           rules=[mr.rule_record("N64 RULE %d" % i, mr.FLAGS_THREE if i % 2 == 0 else mr.FLAGS_ALL) for i in range(counts["rules"])],
                           profiles=[mr.profile_record("N64 PROF %d" % i) for i in range(counts["profiles"])])
    open(a.out, "wb").write(img)
    if a.show:
        show(rec, e)


if __name__ == "__main__":
    main()
