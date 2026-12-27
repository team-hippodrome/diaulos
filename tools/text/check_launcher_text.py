#!/usr/bin/env python3
"""Checks translation/launcher.csv, the launcher's own text (src/port/launcher_text.h).

    python3 tools/text/check_launcher_text.py            # the check (exit 1 on any problem)
    python3 tools/text/check_launcher_text.py --update   # add an empty row for each new text, drop the unused rows

The English text is the key: Tr("..."), TrC("context", "..."), TrF("... {0}", x) and PORT_TR_NOOP("...") in src/port and
src/tech_demo. Checked: every such text has a row, every row is used, every cell is filled, a cell has its English text's {0}
placeholders, the Latin columns keep to Latin-1 (the launcher's built-in font), and hippodrome-utils' Unifont subset
has every Japanese and Korean character (its tools/font/make_unifont_subset.py adds them). The cells of rules.csv, the
battle rules' text (its rows come from tools/gen_rules.py), are checked too.
"""
import argparse
import csv
import glob
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
TABLE = os.path.join(ROOT, "translation", "launcher.csv")
RULES = os.path.join(ROOT, "translation", "rules.csv")
UNIFONT = os.path.join(ROOT, "hippodrome-utils", "assets", "font", "unifont_subset.hex")
LANGS = ["en", "es", "jp", "pt", "de", "ko", "fr", "it"]
HEADER = ["context"] + LANGS + ["note"]
STRING = r'"(?:\\.|[^"\\\n])*"'
GROUP = rf"{STRING}(?:\s*{STRING})*"
CALL = re.compile(rf"\b(?:(TrC)\(\s*({STRING})\s*,\s*({GROUP})|(?:Tr|TrF|PORT_TR_NOOP)\(\s*({GROUP}))")
ESCAPES = {"n": "\n", "t": "\t", '"': '"', "\\": "\\"}


def literal(group):
    text = "".join(s[1:-1] for s in re.findall(STRING, group))
    return re.sub(r"\\(.)", lambda m: ESCAPES[m.group(1)], text)


def used():
    """(context, english) -> the first place that uses it, in source order."""
    found = {}
    sources = [path for folder in ("port", "tech_demo") for path in sorted(glob.glob(os.path.join(ROOT, "src", folder, "**", "*.cpp"), recursive=True))]
    for path in sources:
        source = open(path, encoding="utf-8").read()
        source = re.sub(rf"({STRING})|//[^\n]*", lambda m: m.group(1) or "", source)
        for m in CALL.finditer(source):
            key = (literal(m.group(2)), literal(m.group(3))) if m.group(1) else ("", literal(m.group(4)))
            found.setdefault(key, os.path.relpath(path, ROOT))
    return found


def read(path, problems):
    """(context, english) -> its row"""
    rows = {}
    with open(path, encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        if reader.fieldnames != HEADER:
            sys.exit(f"{os.path.basename(path)}: the header must be {','.join(HEADER)}")
        for row in reader:
            key = (row["context"], row["en"])
            if key in rows:
                problems.append(f"two rows for {key}")
            rows[key] = row
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--update", action="store_true")
    a = ap.parse_args()
    rows = {}
    problems = []
    if os.path.exists(TABLE):
        rows = read(TABLE, problems)
    texts = used()
    if a.update:
        with open(TABLE, "w", encoding="utf-8", newline="") as f:
            w = csv.DictWriter(f, HEADER, lineterminator="\n")
            w.writeheader()
            for context, en in texts:
                w.writerow(rows.get((context, en)) or dict.fromkeys(HEADER, "") | {"context": context, "en": en})
        print(f"{len(texts)} rows, {len(texts.keys() - rows.keys())} new, {len(rows.keys() - texts.keys())} dropped")
        return
    glyphs = {int(line.split(":")[0], 16) for line in open(UNIFONT, encoding="ascii")
              if ":" in line and not line.startswith("#")}
    problems += [f"no row: {key} ({where})" for key, where in texts.items() if key not in rows]
    problems += [f"not used: {key}" for key in rows if key not in texts]
    rows |= read(RULES, problems)
    for (context, en), row in rows.items():
        for lang in LANGS[1:]:
            cell = row[lang]
            where = f"{lang} of {en[:50]!r}"
            if not cell:
                problems.append(f"{where}: empty")
            if sorted(re.findall(r"\{\d\}", cell)) != sorted(re.findall(r"\{\d\}", en)):
                problems.append(f"{where}: other placeholders")
            if cell != cell.strip() and en == en.strip():
                problems.append(f"{where}: a space at an end")
            missing = {c for c in cell if c != "\n" and (ord(c) not in glyphs if lang in ("jp", "ko") else ord(c) > 0xFF)}
            if missing:
                problems.append(f"{where}: no glyph for {''.join(sorted(missing))}")
    print("\n".join(problems) or f"{len(rows)} rows, no problems")
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
