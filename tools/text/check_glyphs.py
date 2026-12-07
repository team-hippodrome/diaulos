#!/usr/bin/env python3
"""Reports characters that will not draw in the ports' font.

    python3 tools/text/check_glyphs.py [<table>.csv ...]

Two kinds of failure show up here. A Cyrillic or Greek letter that looks like a Latin one (`apertе` with a Cyrillic
е) reads as a typo to a human reviewer and draws as nothing or as the wrong glyph; those blocks are listed
explicitly. Anything outside Latin-1, the Latin Extended-A/B range, and the punctuation the ROM already uses is
reported as unknown, because the only coverage the font is known to have is what the six official ROMs print. The
Japanese and Korean columns are exempt from the second test: their scripts are covered by the fonts those columns
are rendered with.
"""
import argparse
import glob
import os
import sys
import unicodedata
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tables as T

# Blocks whose letters are easily mistaken for Latin ones and never belong in a Latin-script column.
CONFUSABLE_BLOCKS = (
    ("Cyrillic", 0x0400, 0x04FF),
    ("Cyrillic Supplement", 0x0500, 0x052F),
    ("Greek", 0x0370, 0x03FF),
    ("Armenian", 0x0530, 0x058F),
    ("Hebrew", 0x0590, 0x05FF),
    ("Arabic", 0x0600, 0x06FF),
    ("Fullwidth", 0xFF00, 0xFFEF),
)
# What the official ROMs are known to print, beyond plain ASCII.
ALLOWED_RANGES = (
    (0x00A0, 0x00FF),  # Latin-1 supplement: é, í, ü, ß, ×, °
    (0x0100, 0x017F),  # Latin Extended-A: the Eastern European letters the German and Polish text can need
    (0x2010, 0x2027),  # dashes and the ellipsis
    (0x2030, 0x205E),  # ‰ and friends
    (0x20A0, 0x20CF),  # currency
    (0x2190, 0x21FF),  # arrows, which some menus draw
    (0x2500, 0x257F),  # box drawing
    (0x25A0, 0x25FF),  # geometric shapes used as bullets
    (0x2640, 0x2642),  # the female and male signs, which the species lists print
)
# Characters inside the allowed punctuation ranges that no official ROM prints and the font is not known to draw.
# The ROMs write the straight apostrophe (FARFETCH'D), so a name from a modern name list can arrive with the
# typographic one and would draw as nothing; fill_official.py folds it, and this catches a hand-written cell.
UNPRINTED = {
    0x2018: "LEFT SINGLE QUOTATION MARK",
    0x2019: "RIGHT SINGLE QUOTATION MARK",
    0x201C: "LEFT DOUBLE QUOTATION MARK",
    0x201D: "RIGHT DOUBLE QUOTATION MARK",
    0x2013: "EN DASH",
    0x2014: "EM DASH",
}
CJK_COLUMNS = ("jp", "ko", "kanji")
# Rows that name a language carry its own script on purpose: LANGUAGE_NATIVE_JP holds 日本語 in every column.
SKIP_IDS = ("LANGUAGE_",)


def describe(ch):
    name = unicodedata.name(ch, "unnamed")
    for block, low, high in CONFUSABLE_BLOCKS:
        if low <= ord(ch) <= high:
            return f"{block} {name}"
    return name


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("tables", nargs="*", help="table files to read; defaults to every translation/*.csv")
    a = ap.parse_args()
    paths = a.tables or sorted(glob.glob(os.path.join(T.TABLE_DIR, "*.csv")))

    total = 0
    for path in paths:
        head, rows, _ = T.read_table(path)
        bad = Counter()
        where = {}
        for row in rows:
            if row["id"].startswith(SKIP_IDS):
                continue
            for lang in head:
                if lang in ("id", "md5", "address", "note"):
                    continue
                for ch in row[lang]:
                    code = ord(ch)
                    if code < 0x80:
                        continue
                    if lang in CJK_COLUMNS:
                        continue
                    if code in UNPRINTED:
                        key = (lang, ch, "unprinted")
                    elif any(low <= code <= high for _, low, high in CONFUSABLE_BLOCKS):
                        key = (lang, ch, "confusable")
                    elif any(low <= code <= high for low, high in ALLOWED_RANGES):
                        continue
                    else:
                        key = (lang, ch, "unknown")
                    bad[key] += 1
                    where.setdefault(key, row["id"])
        if not bad:
            print(f"{os.path.basename(path)}: no undrawable characters")
            continue
        total += sum(bad.values())
        print(f"{os.path.basename(path)}:")
        for (lang, ch, kind), count in bad.most_common():
            print(f"  {lang} U+{ord(ch):04X} {ch!r} {kind}: {count}x, first at {where[(lang, ch, kind)]} ({describe(ch)})")
    print(f"{total} suspicious characters" + ("" if total else ""))
    return 1 if total else 0


if __name__ == "__main__":
    sys.exit(main())
