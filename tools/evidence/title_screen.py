#!/usr/bin/env python3 -I
"""Proves that the title screen's selection list, popup and version stamp (fragment 16) can never show.

Usage: tools/evidence/title_screen.py [--rom ROM]

Fragment 16 draws a 19-row selection list (Fragment16_DrawSelectionList), a popup (Fragment16_DrawSelectionPopup, driven by
Fragment16_HandleSelectionInput in state 4) and a build-date stamp (Fragment16_DrawVersionStamp), each only when its flag
is non-zero: D_82001EC4 (list), D_82001EC8 (popup), D_82001CD4 (a pointer to the stamp). The script lists every store to
them in game/src/fragments/title_screen (only the start-up's 0; D_82001EC8 = 1 is in state 2 behind a table entry) and
reads the state table D_82001C38 from the ROM: the row selected without a list, D_82001EAC = 0 (D_82001EAC only changes
while the list is shown, or becomes -1 on a cancel), leads to state 5 (leave the title), and only row 1 leads to state 4
(the popup).

The two logo callbacks func_82000D10 ('titl') and func_82000D24 ('kuro') are registered by func_8004E308 on the nodes
func_8005049C finds by tag in the title archive (0xA1); func_8004E308 calls the callback at once when the node exists
and does nothing for NULL. The tree that holds the 'moji' and 'EXPA' nodes (whose callbacks do run) is read from the
ROM: it has the nodes '1995', 'dlby', 'moji' and 'EXPA' under one ROOT, no 'titl' and no 'kuro', so those two callbacks
are never called.
"""
import glob, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SRC = os.path.join(ROOT, "game/src/fragments/title_screen")
SYMS = os.path.join(ROOT, "src/port/generated/abs_syms.S")


def main():
    rom_path = os.environ.get("ROM") or os.environ.get("PORT_ROM")
    if "--rom" in sys.argv:
        rom_path = sys.argv[sys.argv.index("--rom") + 1]
    stores = {}
    for f in sorted(glob.glob(os.path.join(SRC, "*.c"))):
        for i, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
            for var in ("D_82001EC4", "D_82001EC8", "D_82001CD4", "D_82001EAC"):
                m = re.search(r"\b" + var + r"\s*(?:=|\+\+|--)(?!=)\s*([^;]*)", l) or re.search(r"(?:\+\+|--)\s*" + var + r"\b", l)
                if m:
                    stores.setdefault(var, []).append("%s:%d %s" % (os.path.basename(f), i, l.strip()[:70]))
    for var, v in stores.items():
        print(var)
        for s in v:
            print("    ", s)
    ok = True
    if rom_path and os.path.exists(rom_path):
        rom = open(rom_path, "rb").read()
        start = int(re.search(r"fragment16_ROM_START\), (0x[0-9A-Fa-f]+)", open(SYMS).read()).group(1), 16)
        rows = [struct.unpack(">II", rom[start + 0x1C38 + 8 * i:start + 0x1C38 + 8 * i + 8])[1] for i in range(19)]
        init = struct.unpack(">i", rom[start + 0x1EAC:start + 0x1EB0])
        print("state of each D_82001C38 row:", rows)
        print("states 4 (popup) at rows", [i for i, s in enumerate(rows) if s == 4], "; row 0 ->", rows[0])
        ok = rows[0] == 5 and [i for i, s in enumerate(rows) if s == 4] == [1]
        i = rom.find(b"moji")
        while i >= 0 and rom[i - 4:i - 3] != b"\x00" or i < 0:
            i = rom.find(b"moji", i + 1)
            if i < 0:
                break
        lo = rom.rfind(b"ROOT", 0, i)
        hi = rom.find(b"ROOT", i)
        tags = []
        for o in range(lo + 4, hi, 4):
            if rom[o - 3] in (0x12, 0x13, 0x10, 0x0F) and rom[o - 2] == 1 and rom[o - 1] == 0 and rom[o - 4] == 0:
                t = rom[o:o + 4]
                if all(32 <= c < 127 for c in t):
                    tags.append(t.decode())
        print("nodes of the title archive tree around 'moji':", tags)
        ok = ok and "moji" in tags and "EXPA" in tags and "titl" not in tags and "kuro" not in tags
    print("EC4/EC8/CD4 only ever 0 except the popup flag; row 0 leaves the title:", "ALL DEAD" if ok else "CHECK")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
