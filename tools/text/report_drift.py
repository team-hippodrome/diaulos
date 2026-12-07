#!/usr/bin/env python3
"""Finds cells whose English is identical but whose translation is not, which is where a column drifts apart.

    python3 tools/text/report_drift.py <lang> [--min-words N] [--write]

Stadium 2 repeats the same line across tables: a trainer's battle line appears in the trainer-class table, in the
cup table and again in the academy table. Translating each copy separately is how a column ends up saying the same
thing three ways. This groups the filled cells by their exact English text and reports the groups where the
translation differs, so a person can pick one and unify or say why they differ.

Grouping by exact English keeps the report honest: where the English itself differs by a word, the translations may
legitimately differ too. --min-words skips the short strings (names, single words, "Yes"/"No") that collide by
accident. --write puts the groups in translation/work/sol/<lang>-drift.csv for a language agent to resolve.
"""
import argparse
import collections
import csv
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tables as T


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("lang")
    ap.add_argument("--min-words", type=int, default=3)
    ap.add_argument("--write", action="store_true")
    a = ap.parse_args()

    _, english, _ = T.read_table(os.path.join(T.DUMP_DIR, "en.csv"))
    source = {r["id"]: r["text"] for r in english}
    _, rows, _ = T.read_table(os.path.join(T.TABLE_DIR, "en.csv"))

    groups = collections.defaultdict(list)
    for row in rows:
        text = source.get(row["id"], "")
        if len(text.split()) < a.min_words or not row[a.lang].strip():
            continue
        groups[text].append((row["id"], row[a.lang]))

    drift = []
    for text, cells in groups.items():
        if len({c for _, c in cells}) > 1:
            drift.append((text, cells))
    drift.sort(key=lambda d: (-len(d[1]), d[0]))

    print(f"{a.lang}: {len(drift)} English lines translated more than one way")

    def bucket(cells):
        # how many copies disagree with the most common rendering
        counts = collections.Counter(c for _, c in cells)
        top, n = counts.most_common(1)[0]
        return len(cells) - n

    total = sum(bucket(cells) for _, cells in drift)
    print(f"  {total} cells differ from the majority rendering in their group")
    for text, cells in drift[:10]:
        variants = collections.Counter(c for _, c in cells)
        print(f"  {len(cells)} copies of {text.splitlines()[0][:50]!r}: {len(variants)} renderings")

    if a.write:
        out = os.path.join(T.TABLE_DIR, "work", "sol", f"{a.lang}-drift.csv")
        os.makedirs(os.path.dirname(out), exist_ok=True)
        with open(out, "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            w.writerow(["english", "id", a.lang, "copies"])
            for text, cells in drift:
                for rid, cell in cells:
                    w.writerow([text, rid, cell, len(cells)])
        print(f"  wrote {os.path.relpath(out, T.ROOT)}")


if __name__ == "__main__":
    main()
