#!/usr/bin/env python3
"""Finds, in a European Pokemon Stadium 2 ROM, the addresses src/port/language_rom.cpp needs to run its text archive
and announcer on the port (which runs the US ROM's code and data): the ROM table, and the audio tables and data bases
that the US build has at the addresses below. Everything is located by content in the US ROM, so nothing from either
ROM is stored here.

usage: find_addrs.py <US .z64> <European .z64>
"""
import hashlib
import re
import struct
import sys

US_RES = 0x80000400 - 0x1000  # resident image: ROM offset = vram - US_RES
US = {
    "rom_table": 0x437620,   # D_437620, 19 words (36220.c)
    "font_table": 0x80085D60,  # sound font table
    "sample_table": 0x80086330,  # sample bank table
    "seq_table": 0x80086420,  # sequence table
    "seq_font_table": 0x80086CC0,  # sequence -> fonts table
    "seq_base": 0x14D6660,   # D_14D6660
    "font_base": 0x4AD450,   # D_4AD450
    "sample_base": 0x50F7E0,  # D_50F7E0
}


def table_entries(rom, off):
    n = struct.unpack(">h", rom[off:off + 2])[0]
    return n, [struct.unpack(">II", rom[off + 16 + i * 16:off + 24 + i * 16]) for i in range(n)]


def main():
    us = open(sys.argv[1], "rb").read()
    eu = open(sys.argv[2], "rb").read()
    print("sha1", hashlib.sha1(eu).hexdigest(), "code", eu[0x3B:0x3F].decode("ascii"))

    # ROM table: 19 page-aligned cartridge addresses, the text archive (entry 2) among them
    for off in range(0x1000, 0x1000000, 4):
        words = struct.unpack_from(">19I", eu, off)
        if all(0x1000000 <= w < 0x4000000 and w & 0xFFF == 0 for w in words):
            print("rom_table 0x%X (text archive 0x%X)" % (off, words[2]))
            break

    # audio tables: the font table has the same entries in every version; the others sit at the same distance from it
    font_us = US["font_table"] - US_RES
    n, _ = table_entries(us, font_us)
    blob = us[font_us:font_us + 16 + 16 * n]
    font_eu = eu.find(blob)
    assert font_eu > 0 and eu.find(blob, font_eu + 1) < 0, "font table not found once"
    delta = font_eu - font_us
    for name in ("font_table", "sample_table", "seq_table", "seq_font_table"):
        print("%s 0x%X" % (name, US[name] - US_RES + delta))

    # data bases: the first entry of each table, found by content (the first sample bank has a second copy later in the
    # ROM: the one that follows the fonts, as in the US ROM, is the one)
    bases = {}
    for name, table in (("seq_base", "seq_table"), ("font_base", "font_table"), ("sample_base", "sample_table")):
        _, entries = table_entries(us, US[table] - US_RES)
        start, size = entries[0]
        data = us[US[name] + start:US[name] + start + min(size, 0x800)]
        found = eu.find(data, bases.get("font_base", 0))
        assert found >= 0, name + " not found"
        if name != "sample_base":
            assert eu.find(data, found + 1) < 0, name + " found twice"
        bases[name] = found - start
        print("%s 0x%X" % (name, found - start))

    # the Game Boy character tables (US D_80097380, three of 0x100 bytes; the same in every version) and the pointer
    # after them, D_80097680, which picks the one used without a Game Boy cartridge
    tables_us = 0x80097380 - US_RES
    tables = eu.find(us[tables_us:tables_us + 0x300])
    assert tables > 0, "Game Boy character tables not found"
    pointer = struct.unpack(">I", eu[tables + 0x300:tables + 0x304])[0]
    index = (pointer - (tables + US_RES)) // 0x100
    assert 0 <= index < 3, "D_80097680 points elsewhere"
    print("gb_char_table 0x%X" % (0x80097380 + 0x100 * index))

    # the announcer's comment candidate lists (US D_80091B90): the first lists are the same in every version
    lists_us = 0x80091B90 - US_RES
    found = eu.find(us[lists_us + 0x10:lists_us + 0x40], lists_us)
    assert found > 0, "comment lists not found"
    print("comment_lists 0x%X" % (found - 0x10))

    # the name order tables (US D_8009F87F and the seven after it): Species_GetByNameRank (74020.c) reads the first with a
    # lui/lbu pair; its code is the same in every version but for the address, so look it up with the immediates masked
    # (the functions of the moves order must follow at the US distances too)
    fn_us = 0x80073420 - US_RES
    pattern = b"".join(re.escape(us[fn_us + i:fn_us + i + 2]) + b".." for i in range(0, 0x30, 4))
    starts = {m.start() for m in re.finditer(pattern, eu[:0x200000], re.S)}
    fns = [f for f in sorted(starts) if all(f + d in starts for d in (0x30, 0xF0, 0x120))]
    assert len(fns) == 1, "Species_GetByNameRank not found once"
    hi = struct.unpack(">H", eu[fns[0] + 0x16:fns[0] + 0x18])[0]
    lo = struct.unpack(">h", eu[fns[0] + 0x22:fns[0] + 0x24])[0]
    print("name_orders 0x%X" % ((hi << 16) + lo - US_RES))


if __name__ == "__main__":
    main()
