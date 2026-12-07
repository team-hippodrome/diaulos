#!/usr/bin/env python3
"""Compares our name cells with the same language's own ROM and lists the differences for a person.

    python3 tools/text/align_names.py <src> <lang> [--rom <rom-text.csv>]

The name tables (T000 species, T001 categories, T006 moves, T008 items, T00A abilities) come from PokeAPI, so they
follow the handheld games' spelling. The ROM often spells the same name differently, because its table is fixed
width or its font has no accented capitals: it writes SALAMECHE for SALAMÈCHE, TAUBOGA plus a padding space,
NIDORAN plus a space before the gender mark, ポリゴン2 with an ASCII digit.

This script changes no cells. It reports, per name, whether the difference is cosmetic (case, accents, spacing,
punctuation, full-width digits) or a different word. Cosmetic ones are ours to keep or drop; different words need
the language agent, since PokeAPI is not the naming authority for Stadium's own tables either.

Writes translation/work/sol/<lang>-name-review.csv with columns id,english,ours,rom_<lang>.
"""
import argparse
import csv
import os
import sys
import unicodedata

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tables as T

NAME_TABLES = ("T000", "T001", "T006", "T008", "T00A")
SPACING = (" ", "\u00a0", ".", "'", "\u2019", "-", "\u2010", "\u2013")


def normalize(s):
    """What two spellings of the same name have in common: no case, no accents, no spacing, no punctuation."""
    s = unicodedata.normalize("NFKC", s)  # folds the full-width digits and marks the Japanese table uses
    s = unicodedata.normalize("NFD", s)
    s = "".join(ch for ch in s if not unicodedata.combining(ch))
    s = s.upper()
    for ch in SPACING:
        s = s.replace(ch, "")
    return s


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("src")
    ap.add_argument("lang")
    ap.add_argument("--rom", help="the ROM's extracted table; defaults to translation/rom-text/<lang>.csv")
    a = ap.parse_args()

    rom_path = a.rom or os.path.join(T.DUMP_DIR, f"{a.lang}.csv")
    if not os.path.exists(rom_path):
        sys.exit(f"no ROM text at {rom_path}")
    _, rows, _ = T.read_table(os.path.join(T.TABLE_DIR, f"{a.src}.csv"))
    _, rom, _ = T.read_table(rom_path)
    theirs = {r["id"]: r["text"] for r in rom}
    english = {r["id"]: r["text"] for r in T.read_table(os.path.join(T.DUMP_DIR, f"{a.src}.csv"))[1]}

    cosmetic = []
    review = []
    for row in rows:
        if row["id"][:4] not in NAME_TABLES:
            continue
        mine = row[a.lang]
        other = theirs.get(row["id"])
        if not mine.strip() or other is None or mine == other:
            continue
        (cosmetic if normalize(mine) == normalize(other) else review).append(
            (row["id"], english.get(row["id"], ""), mine, other)
        )

    out = os.path.join(T.TABLE_DIR, "work", "sol", f"{a.lang}-name-review.csv")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["id", "english", "ours", f"rom_{a.lang}", "kind"])
        for row in cosmetic:
            w.writerow(list(row) + ["cosmetic"])
        for row in review:
            w.writerow(list(row) + ["different word"])

    print(f"{a.lang}: {len(cosmetic)} cosmetic differences, {len(review)} different words -> {out}")
    for row_id, _, mine, other in review[:20]:
        print(f"  {row_id}: ours {mine!r} against the ROM's {other!r}")
    if len(review) > 20:
        print(f"  ... and {len(review) - 20} more in the csv")


if __name__ == "__main__":
    main()
