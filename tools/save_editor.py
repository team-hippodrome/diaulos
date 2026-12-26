#!/usr/bin/env python3
"""Stadium 2 save editor: sets the progress fields the debug ROM's Back Up Editor (fragment71) edits.

Writes a 128 KiB flash image (the game's save) with the progress record (save record type 20, Save_GetProgressRecord: flash
bank 3 + 0x1A0, 0x60 bytes, a copy at +0x10000) changed, for the port (PORT_FLASH_FILE, host byte order) or for ares
(ARES_REF_FLASH, N64 byte order). screen_diff routes take it with `@save <edit>...`: run.py writes both orders.

    python3 tools/save_editor.py out.flash --order n64 --set round1.rival_arrives=1 --preset round1_clear
    python3 tools/save_editor.py out.flash --base port.flash --order port --show

Without --base the image starts erased (0xFF) and the record starts as the game's own reset of it
(Save_ResetTypedRecord case 20); the game resets the other records at boot as it does on a blank save.

Field names follow the Back Up Editor's labels (its menu text, fragment71 rows 3-12; ROUND SWITCH picks the round):
  johto (GYM LEADER-JYOTO, u16 +0), kanto (GYM LEADER-KANTO, u16 +2), elite4 (ELITE FOUR, u16 +4),
  littlecup (+6), pokecup (+7), challengecup (+8), primecup (+9), rival_defeated (RIVAL DEFEATED, +0xA),
  rival_arrives (RIVAL ARRIVES, +0xB), gymleader_demo (GYMLEADER-DEMO, +0xC)
  of round1 / round2 (the two 0x18-byte round records at record +0x1C / +0x34, Save_GetRoundProgress).

academy=N clears the first N classes of Earl's Pokemon Academy (1 Trainer, 2 also Gym Leader, 3 also Elite Four), which
opens the class after them. It is kept in another record (save record type 19, Save_GetAcademyRecord), written the same way.
"""
import argparse
import struct
import sys

FLASH_SIZE = 0x20000
RECORD20 = 3 * 0x4000 + 0x1A0  # bank 3 (Save_GetRecordBank(0x14)), record at +0x1A0 (Save_GetProgressRecord)
BACKUP = 0x10000               # Save_FlushBank writes the backup copy 0x200 pages later
SIZE20 = 0x60
ROUNDS = {"round1": 0x1C, "round2": 0x34}
RECORD19 = 3 * 0x4000 + 0x618  # bank 3 (Save_GetRecordBank(0x13)), record at +0x618 (Save_GetAcademyRecord)
SIZE19 = 0x54
# Earl's Pokemon Academy, all bytes: the Skill Test result against each student (func_80054488, 1 = won with the right
# team) and the marks on the classroom board (Save_SetAcademySectionClearFlag: lecture, Wisdom Test and Skill Test of the three classes).
ACADEMY_STUDENTS = 0x2F
ACADEMY_MARKS = 0x3F
ACADEMY_CLASS_STUDENTS = (range(0, 7), range(7, 12), range(12, 16))
FIELDS = {  # name: (offset in the round record, struct format)
    "johto": (0x0, "H"), "kanto": (0x2, "H"), "elite4": (0x4, "H"),
    "littlecup": (0x6, "B"), "pokecup": (0x7, "B"), "challengecup": (0x8, "B"), "primecup": (0x9, "B"),
    "rival_defeated": (0xA, "B"), "rival_arrives": (0xB, "B"), "gymleader_demo": (0xC, "B"),
}
# Fields of the record itself (not of a round): stages = the Free Battle stage list's unlock bits (Save_IsStageUnlocked /
# Save_UnlockStage, one bit per stage id; fragment6 D_831038E0 lists ids 0x00-0x1D). all_stages sets every one.
# round = the main menu's round switch (fragment17 func_8220B... toggles bit 0 of the u16 at record +6, read back by
# func_80069F20 through Save_GetOptions): round=2 plays round 2 (the round 2 Rival, cups and castle). The game reads it
# as a u16, so it is written as one in either byte order.
RECORD_FIELDS = {"stages": (0x0C, "I"), "round": (0x06, "H")}
ALL_STAGES = 0x3FFFFFFF
# The values the Back Up Editor toggles to (fragment71 func_8F3003A0).
FULL = {"johto": 0xFFFF, "kanto": 0xFF, "elite4": 0xFFFF, "littlecup": 15, "pokecup": 15, "challengecup": 15,
        "primecup": 15, "gymleader_demo": 0xFF}
PRESETS = {
    # every cup and every castle room of the round cleared (what Save_IsRivalUnlocked checks, plus Kanto bit 8 it also
    # wants), the rival not met yet: the next White City visit brings the rival
    "clear": dict(FULL, kanto=0x1FF),
    # the rival waiting in White City (RIVAL ARRIVES set, not defeated)
    "rival": dict(FULL, kanto=0x1FF, rival_arrives=1, rival_defeated=0),
}


def checksum(rec):
    return sum(rec[:-2]) & 0xFFFF  # Save_Checksum: every byte but the checksum's own two


def valid(rec, e):
    magic, version, csum = struct.unpack(e + "HHH", rec[-6:])
    return magic == 0x5033 and version == 0x7630 and csum == checksum(rec)


def reset_record(e):
    rec = bytearray(SIZE20)  # Save_ClearRecord
    rec[5] |= 1
    flags = 0
    for bit in (0x1C, 0x19, 0x18, 0x17, 0x1A, 0x1B):  # Save_UnlockStage
        flags |= 1 << bit
    struct.pack_into(e + "I", rec, 0x0C, flags)
    rec[0] |= 1
    return rec


def reset_record19():
    rec = bytearray(SIZE19)  # Save_ResetTypedRecord case 19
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
    struct.pack_into(e + "HH", rec, len(rec) - 6, 0x5033, 0x7630)  # Save_WriteFooter: "P3" "v0"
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
                    help="ROUND.FIELD=VALUE (e.g. round1.rival_arrives=1), stages=VALUE (Free Battle stage bits) round=2 (the round switch) or academy=1 to 3 (Academy classes cleared)")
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
    open(a.out, "wb").write(img)
    if a.show:
        show(rec, e)


if __name__ == "__main__":
    main()
