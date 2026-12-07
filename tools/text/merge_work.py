#!/usr/bin/env python3
"""Merges a language agent's work file into its source's table.

    python3 tools/text/merge_work.py <src> <lang> <work.csv> [--write] [--overwrite]

A cell that already holds a translation is left alone unless --overwrite is given, so a batch that repeats a range
cannot quietly replace reviewed work.

A work file is `id,<lang>`: what `translation/work/<batch>/<lang>.csv` holds. The merge checks that every id exists in
`translation/<src>.csv`, that the cell is not empty, and that the cell keeps the source ROM string's tokens, then
copies the cells into that table's `<lang>` column. Without --write it only reports.
"""
import argparse
import csv
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tables as T


def tokens(s):
    return T.tokens(s)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("src")
    ap.add_argument("lang")
    ap.add_argument("work")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--overwrite", action="store_true",
                    help="replace cells that already hold a translation (default: leave them)")
    a = ap.parse_args()

    path = os.path.join(T.TABLE_DIR, f"{a.src}.csv")
    head, rows, _ = T.read_table(path)
    if a.lang not in head:
        sys.exit(f"{path}: no {a.lang} column (header {head})")
    by_id = {r["id"]: r for r in rows}
    dump = {r["id"]: r["text"] for r in csv.DictReader(open(os.path.join(T.DUMP_DIR, f"{a.src}.csv"),
                                                             encoding="utf-8", newline=""))}

    errors, filled, same, kept = [], 0, [], 0
    work = list(csv.DictReader(open(a.work, encoding="utf-8", newline="")))
    for row in work:
        rid, cell = row["id"], row[a.lang]
        if rid not in by_id:
            errors.append(f"{rid}: not in {os.path.basename(path)}")
            continue
        if cell == "":
            errors.append(f"{rid}: empty cell")
            continue
        if by_id[rid].get(a.lang, "").strip() and not a.overwrite:
            kept += 1
            continue
        src_text = dump.get(rid, "")
        if src_text and tokens(cell) != tokens(src_text):
            errors.append(f"{rid}: tokens {sorted(tokens(cell).elements())} != source "
                          f"{sorted(tokens(src_text).elements())}")
        if cell == src_text and len(src_text.split()) > 3:
            same.append(rid)
        by_id[rid][a.lang] = cell
        filled += 1

    for e in errors:
        print("error:", e)
    for rid in same:
        print("untranslated:", rid)
    print(f"{len(work)} rows read, {filled} cells ready, {kept} already filled and left alone, "
          f"{len(errors)} errors, {len(same)} untranslated")

    if a.write and not errors:
        out = sorted(by_id.values(), key=lambda d: T.sort_key(d["id"]))
        T.write_table(path, head, out)
        total = sum(1 for r in out if r.get(a.lang))
        print(f"{os.path.basename(path)}: {a.lang} column has {total} of {len(out)} cells")
    elif not a.write:
        print("(dry run: add --write to merge)")
    sys.exit(1 if errors else 0)


if __name__ == "__main__":
    main()
