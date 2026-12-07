#!/usr/bin/env python3
"""Finds text cells that name a move or an item differently from the column's own name tables.

    python3 tools/text/audit_name_drift.py [lang ...]

Every column has one spelling for a move or an item: the cell in T006 (moves), T008 (bag items) or T00A (key items
and TMs). Dialogue repeats those names, and a translator who worked on a line before the name table was settled can
leave it saying something else. This compares each text cell against the name table and reports the cells that use a
different spelling of the same thing.

The variant spellings come from the same language's ROM extraction when there is one, because that is where an
alternative name comes from in practice (the 2001 games used PFUND where the current official name is KLAPS). It also
reports a name the cell shares with no table entry at all only when the ROM supplies it, so a coincidence cannot be
mistaken for drift. Nothing here writes cells, and nothing here uses the ROM as a source: the names the report prints
as correct are the ones already in the column's tables.
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tables as T

NAME_TABLES = ("T006", "T008", "T00A")
# The es column takes its names from PokeAPI's Latin American set (language id 14) on request, while the extracted
# es ROM is Spain Spanish (id 7), so the two disagree on a few names by design (Torbellino/Remolino for Whirlwind and
# Whirlpool). Only the columns whose ROM matches the name set can be checked this way.
ROM_ALIAS_LANGS = ("fr", "de", "it", "jp")
# Cells where the ROM's own word for the move or item appears as ordinary prose, or where the cell is an abbreviated
# label on purpose. Each one was read in context; the reason is why it is not drift.
ALLOWED = {
    ("de", "SCHNABEL", "T005_021"): "a bird's beak in the body description, not the move PEck",
    ("it", "BAGLIORE", "T005_125"): "a glow in the body description, not the move",
    ("it", "BAGLIORE", "T0BB_021"): "Thunder's flash, prose",
    ("it", "BAGLIORE", "T131_021"): "Thunder's flash, prose",
    ("it", "AUTODISTRUZ.", "T039_243"): "abbreviated label in the lesson move list",
    ("it", "AUTODISTRUZ.", "T039_272"): "abbreviated label in the lesson move list",
}
MIN_WORDS = 2
MIN_CHARS = 5


def words(text):
    """The alphabetic words of a cell, upper case, without markup."""
    plain = T.TOKEN_RE.sub(" ", text)
    return re.findall(r"[^\W\d_]+", plain.upper())


def interior(phrase):
    """Regex for a phrase as whole words inside a cell."""
    parts = [re.escape(w) for w in phrase.split()]
    return re.compile(r"(?<!\w)" + r"\s+".join(parts) + r"(?!\w)")


def main():
    langs = sys.argv[1:] or ["es", "fr", "de", "it", "jp", "ko"]
    _, rows, _ = T.read_table(os.path.join(T.TABLE_DIR, "en.csv"))
    ours = {r["id"]: r for r in rows}
    _, english, _ = T.read_table(os.path.join(T.DUMP_DIR, "en.csv"))
    source = {r["id"]: r["text"] for r in english}

    for lang in langs:
        rom_path = os.path.join(T.DUMP_DIR, f"{lang}.csv")
        rom = {}
        if os.path.exists(rom_path):
            _, dump, _ = T.read_table(rom_path)
            rom = {r["id"]: r["text"] for r in dump}

        canonical = {}
        for rid, row in ours.items():
            if rid[:4] in NAME_TABLES and row.get(lang, "").strip():
                canonical[rid] = row[lang].strip()
        by_name = {}
        for rid, name in canonical.items():
            by_name.setdefault(name.upper(), rid)

        variants = collections.defaultdict(set)
        for rid, name in (canonical.items() if lang in ROM_ALIAS_LANGS else ()):
            theirs = rom.get(rid, "").strip()
            if theirs and theirs.upper() != name.upper() and len(theirs.split()) <= 4:
                variants[name.upper()].add((theirs.upper(), rid))

        hits = collections.defaultdict(list)
        for rid, row in ours.items():
            if rid[:4] in NAME_TABLES:
                continue
            cell = row.get(lang, "").strip()
            if not cell or len(cell) < MIN_CHARS:
                continue
            for name, alts in variants.items():
                for alt, name_rid in alts:
                    if len(alt.split()) < MIN_WORDS and len(alt) < 7:
                        continue
                    if len(alt) < MIN_CHARS:
                        continue
                    if interior(alt).search(cell.upper()):
                        hits[alt].append((rid, name, name_rid, cell))

        allowed = 0
        for alt in list(hits):
            kept = []
            for hit in hits[alt]:
                if (lang, alt, hit[0]) in ALLOWED:
                    allowed += 1
                else:
                    kept.append(hit)
            if kept:
                hits[alt] = kept
            else:
                del hits[alt]
        total = sum(len(v) for v in hits.values())
        print(f"\n{lang}: {len(hits)} variant names still used in {total} text cells"
              + (f", {allowed} allowed" if allowed else ""))
        for alt in sorted(hits, key=lambda k: -len(hits[k])):
            cells = hits[alt]
            want = canonical[cells[0][2]]
            print(f"  {alt!r}: {len(cells)} cells, name table has {want!r} ({cells[0][2]})")
            for rid, _, _, cell in cells[:3]:
                print(f"    {rid}: {cell.splitlines()[0][:90]}")


if __name__ == "__main__":
    main()
