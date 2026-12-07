#!/usr/bin/env python3
"""Fills the official-name tables from a local clone of PokeAPI's data.

    python3 tools/text/fill_official.py --pokeapi ../pokeapi [--write]

Species, move and item names are the only cells that do not come from a translator: they are TPCI's official names,
so they come from PokeAPI's CSV data (`data/v2/csv` in a clone of github.com/PokeAPI/pokeapi, never the live API).
This fills them for every language column and reports what it could not match, so a gap is visible instead of
silently falling back to English.

Language choice:
- Spanish is read from es-419 (Latin American) where PokeAPI has it, falling back to Castilian es. The es column is
  Latin American per the spec, so this is the order the column wants.
- Portuguese has no official Pokemon name list in PokeAPI (pt-br exists for the language, not for these names), and
  no Stadium 2 ROM exists in Portuguese either. Portuguese cells are left empty on purpose: they fall through to the
  English name, which is the name Brazilian players use.
- Japanese reads the `ja` list (kanji and katakana as printed), not `ja-hrkt`.

Heights and weights (T002, T003) are left alone: the units are a ROM data question, not a translation one.
"""
import argparse
import csv
import difflib
import os
import re
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))

# Column -> PokeAPI language ids in preference order.
LANGS = {
    "es": [14, 7],
    "fr": [5],
    "de": [6],
    "it": [8],
    "jp": [11],
    "ko": [3],
}
CAPS = {"es", "fr", "de", "it"}

# Item names the ROM abbreviates or writes differently from PokeAPI's identifier.
ITEM_OVERRIDES = {
    "X DEFEND": "x-defense",
    "ELIXER": "elixir",
    "MAX ELIXER": "max-elixir",
    "THUNDERSTONE": "thunder-stone",
    "TINYMUSHROOM": "tiny-mushroom",
    "SILVERPOWDER": "silver-powder",
    "TWISTEDSPOON": "twisted-spoon",
    "STICK": "stick",
    "HM1": "hm01",
    "HM2": "hm02",
    "HM3": "hm03",
    "HM4": "hm04",
    "HM5": "hm05",
    # Gen 2 names PokeAPI spells differently from the ROM.
    "PARLYZ HEAL": "paralyze-heal",
    "SECRETPOTION": "secret-potion",
    "BLU APRICORN": "blue-apricorn",
    "YLW APRICORN": "yellow-apricorn",
    "GRN APRICORN": "green-apricorn",
    "WHT APRICORN": "white-apricorn",
    "BLK APRICORN": "black-apricorn",
    "PNK APRICORN": "pink-apricorn",
    "BLACKGLASSES": "black-glasses",
    "SLOWPOKETAIL": "slowpoke-tail",
    "NEVERMELTICE": "never-melt-ice",
    "RAGECANDYBAR": "rage-candy-bar",
    "ENERGYPOWDER": "energy-powder",
    "SQUIRTBOTTLE": "squirt-bottle",
    "EXP. SHARE": "exp-share",
}


def loose(text):
    """Name key for matching: letters and digits only, accents folded."""
    return re.sub(r"[^a-z0-9]", "", text.lower().replace("é", "e"))


def slug(text):
    """The ROM's English name as a PokeAPI identifier."""
    s = text.strip().lower()
    s = s.replace("é", "e").replace("♀", "-f").replace("♂", "-m")
    s = s.replace("\u2019", "").replace("'", "")
    s = s.replace(".", "").replace(":", "")
    s = re.sub(r"[\s_]+", "-", s)
    return s.strip("-")


def load_names(path, id_field):
    """{entity id: {language id: name}} from a *_names.csv."""
    out = defaultdict(dict)
    with open(path, encoding="utf-8", newline="") as fh:
        for row in csv.DictReader(fh):
            out[int(row[id_field])][int(row["local_language_id"])] = row["name"]
    return out


def load_items(path):
    """{identifier: item id} from items.csv."""
    with open(path, encoding="utf-8", newline="") as fh:
        return {row["identifier"]: int(row["id"]) for row in csv.DictReader(fh)}


def pick(names, lang):
    """The first language id present, or None."""
    for lang_id in LANGS[lang]:
        if lang_id in names:
            return names[lang_id]
    return None


def cell(value, lang):
    """A PokeAPI name as a cell: upper case where the column is upper case, and with the straight apostrophe.

    PokeAPI writes the typographic apostrophe (U+2019) in names like FARFETCH'D and COUP D'BOULE. The ROMs' own text
    writes the straight one, and the font coverage is what the six official ROMs print, so the curly form is not known
    to draw. The difference is typography, not the name.
    """
    if value is None:
        return ""
    value = value.replace("\u2019", "'")
    return value.upper() if lang in CAPS else value


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pokeapi", required=True, help="path to a clone of github.com/PokeAPI/pokeapi")
    ap.add_argument("--dump", default=os.path.join(REPO, "translation", "rom-text", "en.csv"))
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--audit", action="store_true",
                    help="compare the official names against the cells the columns already hold")
    args = ap.parse_args()

    csv_dir = os.path.join(args.pokeapi, "data", "v2", "csv")
    species_names = load_names(os.path.join(csv_dir, "pokemon_species_names.csv"), "pokemon_species_id")
    move_names = load_names(os.path.join(csv_dir, "move_names.csv"), "move_id")
    item_names = load_names(os.path.join(csv_dir, "item_names.csv"), "item_id")
    item_ids = load_items(os.path.join(csv_dir, "items.csv"))

    with open(args.dump, encoding="utf-8", newline="") as fh:
        source = {row["id"]: row["text"] for row in csv.DictReader(fh)}
    tables = defaultdict(list)
    for ident, text in source.items():
        tables[ident[:4]].append((ident, text))
    for rows in tables.values():
        rows.sort()

    plan = {}
    misses = []
    drifts = []
    for table in ("T000", "T006"):
        for position, (ident, text) in enumerate(tables.get(table, [])):
            if not text.strip() or text.strip() in {"???", "EGG", "-"}:
                continue
            entity = position + 1
            if table == "T006":
                source_names, source_id = move_names, entity
            else:
                source_names, source_id = species_names, entity
            if source_id not in source_names:
                misses.append((ident, text, "no entity"))
                continue
            got = source_names[source_id]
            english = got.get(9, "")
            if english and loose(english) != loose(text):
                # The index is the key; a name that differs is a rename since 2001 (Vice Grip became Vise Grip).
                ratio = difflib.SequenceMatcher(None, loose(english), loose(text)).ratio()
                if ratio < 0.75:
                    misses.append((ident, text, f"index drifted: {english}"))
                    continue
                drifts.append((ident, text, english, round(ratio, 2)))
            row = {}
            for lang in LANGS:
                value = pick(got, lang)
                row[lang] = cell(value, lang)
            plan[ident] = row

    for table in ("T008", "T00A"):
        for ident, text in tables.get(table, []):
            if not text.strip():
                continue
            item_id = item_ids.get(ITEM_OVERRIDES.get(text, slug(text)))
            if item_id is None or item_id not in item_names:
                misses.append((ident, text, "no item"))
                continue
            got = item_names[item_id]
            plan[ident] = {lang: cell(pick(got, lang), lang) for lang in LANGS}

    with open(os.path.join(REPO, "translation", "en.csv"), encoding="utf-8", newline="") as fh:
        reader = csv.DictReader(fh)
        fields = reader.fieldnames
        table_rows = list(reader)

    filled = 0
    for row in table_rows:
        got = plan.get(row["id"])
        if not got:
            continue
        for lang, text in got.items():
            if text and not row.get(lang, "").strip():
                row[lang] = text
                filled += 1

    print(f"{len(plan)} rows matched, {filled} cells filled, {len(misses)} misses, {len(drifts)} accepted renames")
    for ident, text, english, ratio in drifts:
        print("  rename", ident, repr(text), "->", repr(english), ratio)
    for ident, text, why in misses[:40]:
        print("  miss", ident, repr(text), why)
    if len(misses) > 40:
        print(f"  ... {len(misses) - 40} more")
    for ident in ("T000_000", "T006_050", "T008_004"):
        print("  sample", ident, plan.get(ident))
    if args.audit:
        report = defaultdict(list)
        for row in table_rows:
            got = plan.get(row["id"])
            if not got:
                continue
            for lang, text in got.items():
                mine = row.get(lang, "").strip()
                if not mine or not text:
                    continue
                if loose(mine) != loose(text) and len(text.split()) <= 4:
                    report[lang].append((row["id"], text, mine))
        for lang in LANGS:
            cells = report[lang]
            print(f"\n{lang}: {len(cells)} cells differ from the official name")
            for ident, official, mine in cells[:15]:
                print(f"  {ident} official {official!r} ours {mine!r}")
            if len(cells) > 15:
                print(f"  ... {len(cells) - 15} more")
    if not args.write:
        print("dry run: nothing written")
        return
    with open(os.path.join(REPO, "translation", "en.csv"), "w", encoding="utf-8", newline="") as fh:
        writer = csv.DictWriter(fh, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        writer.writerows(table_rows)
    print("wrote translation/en.csv")


if __name__ == "__main__":
    sys.exit(main())
