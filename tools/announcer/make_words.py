#!/usr/bin/env python3
"""Writes translation/announcer_words.txt: how the words of the announcer's English lines are pronounced.

Usage: tools/announcer/make_words.py <cmudict.dict>   (from the `cmudict` package on PyPI)

The words are those of translation/port.csv's SUBTITLE_ANNOUNCER_<id> rows. Their phones (ARPAbet) come from the CMU
Pronouncing Dictionary; the ones it lacks, mostly Pokémon and moves, from names.txt here, which wins.
"""
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
HEADER = """# The announcer's English words and their phones (ARPAbet), for voices made of single sounds (src/port/announcer_utau.cpp).
# Written by tools/announcer/make_words.py. Pokémon and moves are from tools/announcer/names.txt, the rest from the CMU
# Pronouncing Dictionary:
#
"""


def read(path):
    words = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            word, *phones = line.split("#")[0].split() or [""]
            if phones and "(" not in word:
                words[word] = " ".join(phones)
    return words


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    words = read(sys.argv[1])
    words.update(read(os.path.join(HERE, "names.txt")))
    used = set()
    with open(os.path.join(ROOT, "translation", "port.csv"), encoding="utf-8", newline="") as f:
        for row in csv.DictReader(f):
            if re.fullmatch(r"SUBTITLE_ANNOUNCER_[0-9A-F]{4}", row["id"]):
                used.update(w.strip("'") for w in re.findall(r"[a-zé0-9']+", row["en"].lower().replace("’", "'")))
    used.discard("")
    missing = sorted(used - words.keys())
    if missing:
        sys.exit("add to names.txt: " + " ".join(missing))
    with open(os.path.join(HERE, "CMUDICT-LICENSE"), encoding="utf-8") as f:
        notice = "".join(("# " + line).rstrip() + "\n" for line in f)
    with open(os.path.join(ROOT, "translation", "announcer_words.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write(HEADER + notice)
        f.writelines(f"{w} {words[w]}\n" for w in sorted(used))
    print(len(used), "words")


if __name__ == "__main__":
    main()
