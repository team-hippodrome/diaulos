#!/usr/bin/env python3
"""mobile_record_status.flash: a copy of replays/mobile_stadium_status.flash whose six N64 Game Pak teams keep a
"best three of six" rule (flags bit 31 clear) instead of an "all six" one, so that crystal_lab's four-Pokemon party
breaks it (func_83000274 status 2). Usage: python3 -I <this> <diaulos checkout> <out.flash>"""
import os
import struct
import sys

sys.path.insert(0, os.path.join(sys.argv[1], "tools"))
import mobile_records as m

img = bytearray(open(os.path.join(sys.argv[1], "replays", "mobile_stadium_status.flash"), "rb").read())
off, size, first, esize, cap = m.N64_BANKS["teams"]
for base in (m.RECORD_BANK + off, m.RECORD_BANK + off + m.FLASH_COPY):
    rec = bytearray(img[base:base + size])
    for i in range(rec[1]):
        struct.pack_into("<I", rec, first + i * esize + 0x424 + 0x40, m.FLAGS_THREE)
    m.seal(rec, size)
    img[base:base + size] = rec
open(sys.argv[2], "wb").write(img)
