#!/usr/bin/env python3
"""Checks that every translated cell carries the same markup as its English source.

    python3 tools/text/check_parity.py [lang ...]

The port prints a cell through the markup it holds: <FACE>, <LINE>, <COL1>, <TEX>, <WAZA> and the rest. A translator who
drops a highlight pair or retypes a colour tuple turns a whole screen the wrong colour, and the mistake does not show up
as a missing word. This compares the multiset of markup tokens and the line-break count of each cell against the English
text at the same id, for every filled cell, and lists the cells that differ.

Token order is not compared because word order legitimately moves a highlight from one name to another in Japanese and
Korean. Nothing here writes files.
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tables as T

TOKEN = re.compile(r"<[^>]*>")
LANGS = ("es", "jp", "pt", "de", "ko", "fr", "it")


def main():
    langs = sys.argv[1:] or LANGS
    _, english, _ = T.read_table(os.path.join(T.DUMP_DIR, "en.csv"))
    source = {r["id"]: r["text"] for r in english}
    _, rows, _ = T.read_table(os.path.join(T.TABLE_DIR, "en.csv"))

    bad = collections.Counter()
    for row in rows:
        text = source.get(row["id"], "")
        for lang in langs:
            mine = row.get(lang, "")
            if not mine.strip():
                continue
            if collections.Counter(TOKEN.findall(text)) != collections.Counter(TOKEN.findall(mine)):
                print(f"{row['id']} {lang}: markup differs")
                print(f"  en: {text.splitlines()[0][:110]}")
                print(f"  {lang}: {mine.splitlines()[0][:110]}")
                bad[lang] += 1
            elif text.count("\n") != mine.count("\n"):
                print(f"{row['id']} {lang}: {text.count(chr(10))} line breaks in English, {mine.count(chr(10))} here")
                bad[lang] += 1

    total = sum(bad.values())
    print(f"{total} cells differ from their English markup" if total else "markup parity holds")
    return 1 if total else 0


if __name__ == "__main__":
    sys.exit(main())
