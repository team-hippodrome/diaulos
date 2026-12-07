#!/usr/bin/env python3
"""Measures how much of a column coincides with the same language's own ROM, and reports the longest matches.

    python3 tools/text/audit_rom_match.py [lang ...]

The merge checks compare structure (ids, tokens, line breaks); they cannot see a whole sentence lifted from a
ROM. This script answers that question directly: for each language with an extraction in translation/rom-text/,
it counts the cells that are identical to that ROM's text for the same id, buckets them by length, and prints the
longest few. Nothing here is a source of cells; it exists so the no-ROM-text rule can be tested rather than
asserted.

A match is not proof of copying. Formulaic strings ("Restores POKéMON HP by 50.", "It cannot be traded.") land on
the official wording from a literal translation, and the same English sentence repeated across tables produces the
same match in each copy. What would be suspicious is long prose, or a match rate that rises with length; prose
lines are the ones to read.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tables as T

BUCKETS = ((1, 3), (4, 6), (7, 10), (11, 20), (21, 10 ** 6))


def main():
    langs = sys.argv[1:] or ["es", "fr", "de", "it", "jp"]
    head, rows, _ = T.read_table(os.path.join(T.TABLE_DIR, "en.csv"))
    ours = {r["id"]: r for r in rows}
    _, english, _ = T.read_table(os.path.join(T.DUMP_DIR, "en.csv"))
    source = {r["id"]: r["text"] for r in english}

    for lang in langs:
        path = os.path.join(T.DUMP_DIR, f"{lang}.csv")
        if not os.path.exists(path):
            print(f"{lang}: no extraction at {os.path.relpath(path, T.ROOT)}")
            continue
        _, rom, _ = T.read_table(path)
        filled = sum(1 for r in rows if r[lang].strip())
        buckets = {lo: [] for lo, _ in BUCKETS}
        matched = 0
        for r in rom:
            rid, theirs = r["id"], r["text"]
            mine = ours.get(rid, {}).get(lang, "")
            if not mine.strip() or mine.strip() != theirs.strip() or mine == source.get(rid):
                continue
            matched += 1
            words = len(mine.split())
            for lo, hi in BUCKETS:
                if lo <= words <= hi:
                    buckets[lo].append((words, rid))
                    break
        share = 100.0 * matched / filled if filled else 0.0
        print(f"\n{lang}: {matched} of {filled} filled cells read exactly like the {lang} ROM ({share:.1f}%)")
        for (lo, hi), items in ((pair, sorted(buckets[pair[0]], reverse=True)) for pair in BUCKETS):
            if items:
                span = f"{lo}-{hi}" if hi < 10 ** 6 else f"{lo}+"
                print(f"  {span} words: {len(items)}, longest {items[0][0]} at {items[0][1]}")
        longest = sorted((x for v in buckets.values() for x in v), reverse=True)[:5]
        for words, rid in longest:
            print(f"  {rid} ({words} words): {ours[rid][lang]}")


if __name__ == "__main__":
    main()
