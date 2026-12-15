#!/usr/bin/env python3
"""Translates a non-English source ROM's table (es, fr, de, it, jp) into its other columns, in batches.

    python3 tools/text/source_batches.py prefill <src> [--pokeapi ../pokeapi] [--write]
    python3 tools/text/source_batches.py export <src> [--chars 15000]
    python3 tools/text/source_batches.py check <src> <batch>
    python3 tools/text/source_batches.py import <src> [--write]

Every step reads the source's own dump (`translation/rom-text/<src>.csv`, from extract_text.py), never another
source's file: each source is translated from its own text only (translation/README.md).

- `prefill` fills what needs no translator. Species, move and item names come from PokeAPI's lists, as
  fill_official.py does for en.csv; the `en` column reads PokeAPI's English list in capitals and `pt` gets the English
  name too (no Portuguese list exists, and an empty pt cell would fall through to the source ROM's language, not to
  English). T046/T047 (the species names with half the letters in capitals) take the target's official name with the
  source string's capital/lower split. Rows with no letters (`#02`, `---`) and spacer rows (" ") are copied.
  T002/T003 (Pokedex heights and weights) stay empty: the units are ROM data.
- `export` writes the rows still empty as batches for the translator agents: the distinct source strings in id order,
  `translation/work/<src>/<batch>/in.json` ([{"k": id, "t": text}]), each batch about --chars characters.
  Rows with the same source text share one key, so a repeated line is translated once.
- `check` validates an agent's `translation/work/<src>/<batch>/<lang>.json` ({id: text}) files: every key present,
  tokens kept, no character the font cannot draw.
- `import` merges every finished batch into `translation/<src>.csv`, repeated texts included, leaving filled cells.
"""
import argparse
import csv
import difflib
import glob
import json
import os
import re
import sys
import unicodedata
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tables as T  # noqa: E402
import fill_official as F  # noqa: E402

NAME_TABLES = ("T000", "T006", "T008", "T00A")
SPLIT_TABLES = ("T046", "T047")
SKIP_TABLES = ("T002", "T003")
UNPRINTED = "‘’“”–—"


def work_dir(src):
    """Batches live in translation/work (git-ignored), or in $TEXT_WORK_DIR: a folder outside the repository keeps
    the translator agents away from the other sources' tables."""
    return os.path.join(os.environ.get("TEXT_WORK_DIR") or os.path.join(T.TABLE_DIR, "work"), src)


def dump(src):
    with open(os.path.join(T.DUMP_DIR, f"{src}.csv"), encoding="utf-8", newline="") as fh:
        return {r["id"]: r["text"] for r in csv.DictReader(fh)}


def load(src):
    head, rows, _ = T.read_table(os.path.join(T.TABLE_DIR, f"{src}.csv"))
    return head, rows


def save(src, head, rows):
    T.write_table(os.path.join(T.TABLE_DIR, f"{src}.csv"), head, rows)


def has_letters(text):
    bare = T.TOKEN_RE.sub("", text)
    bare = T.ESCAPE_RE.sub("", bare)
    bare = re.sub(r"\\x[0-9A-F]{2}", "", bare)
    return any(unicodedata.category(c).startswith("L") for c in bare)


JP_PUNCT = {"\u3000": " ", "\u3001": ",", "\u3002": ".", "\u30fb": ".", "\u300c": '"', "\u300d": '"', "\uff5e": "~", "\u301c": "~", "\u2212": "-"}


def latin_punct(text):
    """A row with no letters, as a Latin-script column writes it: the JP ROM's full-width digits, spaces and
    punctuation become their ASCII forms (・・・ -> ...). Markup is left exactly as the source writes it."""
    def conv(part):
        out = []
        for c in part:
            if c in JP_PUNCT:
                out.append(JP_PUNCT[c])
            elif "\uff01" <= c <= "\uff5e":
                out.append(chr(ord(c) - 0xFEE0))
            else:
                out.append(c)
        return "".join(out)
    return "".join(p if p.startswith("<") else conv(p) for p in re.split(r"(<[^<>]*>)", text))


def official_names(pokeapi):
    """{position key ('T000', n): {lang: name}} for species and moves, and {english item name: {lang: name}}."""
    csv_dir = os.path.join(pokeapi, "data", "v2", "csv")
    species = F.load_names(os.path.join(csv_dir, "pokemon_species_names.csv"), "pokemon_species_id")
    moves = F.load_names(os.path.join(csv_dir, "move_names.csv"), "move_id")
    items = F.load_names(os.path.join(csv_dir, "item_names.csv"), "item_id")
    item_ids = F.load_items(os.path.join(csv_dir, "items.csv"))
    return species, moves, items, item_ids


def name_cells(names, src):
    """One entity's PokeAPI names as this source's target cells."""
    langs = dict(F.LANGS, en=[9], pt=[9])
    out = {}
    for lang in T.targets(src):
        value = None
        for lang_id in langs[lang]:
            if lang_id in names:
                value = names[lang_id]
                break
        if value is None:
            continue
        value = value.replace("’", "'")
        out[lang] = value.upper() if lang in F.CAPS | {"en", "pt"} else value
    return out


def split_like(source, name):
    """`name` with the capital/lower split of `source` (BISAsam -> BULBAsaur, bisaSAM -> bulbaSAUR)."""
    letters = [c for c in source if c.isalpha()]
    if not letters or not name:
        return name

    def big(c):  # the JP ROM writes the same game with katakana for capitals and hiragana for lower case
        return c.isupper() or "\u30a1" <= c <= "\u30ff"
    upper_first = big(letters[0])
    run = 0
    for c in letters:
        if big(c) != upper_first:
            break
        run += 1
    if run == len(letters):
        return name.upper() if upper_first else name.lower()
    cut = max(1, min(len(name) - 1, round(len(name) * run / len(letters))))
    a, b = name[:cut], name[cut:]
    return (a.upper() + b.lower()) if upper_first else (a.lower() + b.upper())


def prefill(args):
    src = args.src
    text = dump(src)
    head, rows = load(src)
    targets = T.targets(src)
    species, moves, items, item_ids = official_names(args.pokeapi)
    # Name rows are found by position (species/move index) or, for items, by the English name list's position: the
    # tables line up across regions, so position n of T008 is the same item in every ROM. The English dump gives
    # the item's identifier; with no English dump the items are left to the translators.
    en_text = {}
    en_path = os.path.join(T.DUMP_DIR, "en.csv")
    if os.path.exists(en_path):
        en_text = dump("en")
    by_table = defaultdict(list)
    for r in rows:
        by_table[r["id"][:4]].append(r["id"])
    for ids in by_table.values():
        ids.sort()
    plan = {}
    for table in ("T000", "T006", "T046", "T047"):
        for pos, rid in enumerate(by_table.get(table, [])):
            s = text.get(rid, "")
            if not s.strip() or not has_letters(s):
                continue
            src_names = moves if table == "T006" else species
            got = src_names.get(pos + 1)
            if not got:
                continue
            # Only trust the position where the English ROM's row at that position names the same entity (the
            # oracle fill_official.py uses): "???" and "EGG" rows sit at the end.
            eng_id = rid if table in ("T000", "T006") else "T000" + rid[4:]
            eng = en_text.get(eng_id, "")
            english = got.get(9, "")
            if not eng.strip() or eng.strip() in {"???", "EGG", "-"} or not english:
                continue
            if difflib.SequenceMatcher(None, F.loose(english), F.loose(eng)).ratio() < 0.75:
                if not args.quiet:
                    print("  position mismatch", rid, repr(s), repr(english))
                continue
            cells = name_cells(got, src)
            if table in SPLIT_TABLES:
                cells = {l: (split_like(s, v) if l not in ("jp", "ko") else v) for l, v in cells.items()}
            plan[rid] = cells
    for table in ("T008", "T00A"):
        for rid in by_table.get(table, []):
            eng = en_text.get(rid, "")
            s = text.get(rid, "")
            if not eng.strip() or not s.strip():
                continue
            item_id = item_ids.get(F.ITEM_OVERRIDES.get(eng, F.slug(eng)))
            if item_id is None or item_id not in items:
                continue
            plan[rid] = name_cells(items[item_id], src)
    filled = 0
    for r in rows:
        rid = r["id"]
        s = text.get(rid, "")
        if rid[:4] in SKIP_TABLES:
            continue
        cells = plan.get(rid)
        if cells is None and s and (s.strip() == "" or not has_letters(s)):
            cells = {l: (s if l in ("jp", "ko") else latin_punct(s)) for l in targets}
        if not cells:
            continue
        for lang, v in cells.items():
            if v and not r.get(lang, "").strip() and r.get(lang, "") != " ":
                r[lang] = v
                filled += 1
    print(f"{src}: {len(plan)} name rows, {filled} cells prefilled")
    if args.write:
        save(src, head, rows)


def pending(src):
    """{source text: [ids]} for rows whose target cells are not all filled, in id order."""
    text = dump(src)
    head, rows = load(src)
    targets = T.targets(src)
    groups = {}
    for r in rows:
        rid = r["id"]
        if rid[:4] in SKIP_TABLES:
            continue
        s = text.get(rid, "")
        if not s:
            continue
        if all(r.get(l, "") for l in targets):
            continue
        groups.setdefault(s, []).append(rid)
    return groups


def export(args):
    src = args.src
    groups = pending(src)
    out = work_dir(src)
    os.makedirs(out, exist_ok=True)
    batch, size, n = [], 0, 0

    def flush():
        nonlocal batch, size, n
        if not batch:
            return
        d = os.path.join(out, f"b{n:03d}")
        os.makedirs(d, exist_ok=True)
        with open(os.path.join(d, "in.json"), "w", encoding="utf-8") as fh:
            json.dump(batch, fh, ensure_ascii=False, indent=0)
        n += 1
        batch, size = [], 0

    for s, ids in groups.items():
        batch.append({"k": ids[0], "t": s})
        size += len(s)
        if size >= args.chars:
            flush()
    flush()
    total = sum(len(s) for s in groups)
    print(f"{src}: {len(groups)} distinct strings ({total} chars, {sum(map(len, groups.values()))} rows) "
          f"in {n} batches under {out}")


def check_cell(src_text, cell, lang):
    errs = []
    if cell == "" and src_text.strip():
        errs.append("empty")
    if T.tokens(cell) != T.tokens(src_text):
        errs.append(f"tokens {sorted(T.tokens(cell).elements())} != {sorted(T.tokens(src_text).elements())}")
    for name, rx in (("placeholders", r"#[0-9]{2}"), ("byte escapes", r"\\x[0-9A-F]{2}")):
        a, b = sorted(re.findall(rx, src_text)), sorted(re.findall(rx, cell))
        if a != b:
            errs.append(f"{name} {b} != source {a}")
    if src_text.count("\n") != cell.count("\n"):
        errs.append(f"{cell.count(chr(10))} line breaks, source has {src_text.count(chr(10))}")
    bad = [c for c in cell if c in UNPRINTED]
    if bad:
        errs.append(f"forbidden characters {bad!r} (use ' \" or ―)")
    if lang not in ("jp", "ko"):
        # Markup copied from the source keeps its own characters (the JP ROM writes <TEX,１> with a full-width 1).
        tags = "".join(re.findall(r"<[^<>]*>", src_text))
        cjk = [c for c in re.sub(r"<[^<>]*>", lambda m: "" if m.group(0) in tags else m.group(0), cell)
               if ord(c) > 0x2FFF]
        if cjk:
            errs.append(f"non-Latin characters {''.join(cjk[:5])!r} in a Latin column")
    return errs


def check_batch(src, batch, quiet=False):
    d = os.path.join(work_dir(src), batch)
    items = json.load(open(os.path.join(d, "in.json"), encoding="utf-8"))
    problems = 0
    done = []
    for lang in T.targets(src):
        path = os.path.join(d, f"{lang}.json")
        if not os.path.exists(path):
            if not quiet:
                print(f"{lang}: missing {path}")
            problems += 1
            continue
        try:
            got = json.load(open(path, encoding="utf-8"))
        except Exception as e:  # noqa: BLE001
            print(f"{lang}: not valid JSON: {e}")
            problems += 1
            continue
        lp = 0
        for it in items:
            k, s = it["k"], it["t"]
            if k not in got:
                print(f"{lang} {k}: missing")
                lp += 1
                continue
            for e in check_cell(s, got[k], lang):
                print(f"{lang} {k}: {e}")
                lp += 1
        extra = set(got) - {it["k"] for it in items}
        if extra:
            print(f"{lang}: unknown keys {sorted(extra)[:5]}")
        problems += lp
        if not lp:
            done.append(lang)
    print(f"{batch}: {problems} problems; clean: {' '.join(done)}")
    return problems


def check(args):
    sys.exit(1 if check_batch(args.src, args.batch) else 0)


def do_import(args):
    src = args.src
    text = dump(src)
    head, rows = load(src)
    by_text = defaultdict(list)
    for r in rows:
        if r["id"][:4] not in SKIP_TABLES:
            by_text[text.get(r["id"], "")].append(r)
    filled, bad = 0, 0
    for d in sorted(glob.glob(os.path.join(work_dir(src), "b*"))):
        items = json.load(open(os.path.join(d, "in.json"), encoding="utf-8"))
        for lang in T.targets(src):
            path = os.path.join(d, f"{lang}.json")
            if not os.path.exists(path):
                continue
            try:
                got = json.load(open(path, encoding="utf-8"))
            except Exception:  # noqa: BLE001
                bad += 1
                continue
            for it in items:
                cell = got.get(it["k"])
                if cell is None or check_cell(it["t"], cell, lang):
                    bad += 1
                    continue
                for r in by_text[it["t"]]:
                    if not r.get(lang, ""):
                        r[lang] = cell
                        filled += 1
    print(f"{src}: {filled} cells imported, {bad} cells rejected")
    if args.write:
        save(src, head, rows)


def glossary(args):
    """Writes glossary.json beside each batch's in.json: the official names (species, moves, items, types) that the
    batch's source text mentions, as the source ROM spells them, with every target language's official name. The
    names come from the prefilled name rows (PokeAPI) and PokeAPI's type list, never from another ROM's text."""
    src = args.src
    text = dump(src)
    head, rows = load(src)
    targets = T.targets(src)
    terms = {}
    for r in rows:
        if r["id"][:4] in NAME_TABLES:
            s = text.get(r["id"], "").strip()
            cells = {l: r[l] for l in targets if r.get(l, "").strip()}
            if len(s) >= 3 and len(cells) >= 5 and has_letters(s):
                terms.setdefault(s, cells)
    # Types: T00C lines up with the English oracle's type list.
    en_path = os.path.join(T.DUMP_DIR, "en.csv")
    if os.path.exists(en_path):
        en_text = dump("en")
        csv_dir = os.path.join(args.pokeapi, "data", "v2", "csv")
        ids = {r["identifier"]: int(r["id"]) for r in csv.DictReader(open(os.path.join(csv_dir, "types.csv"),
                                                                           encoding="utf-8"))}
        names = F.load_names(os.path.join(csv_dir, "type_names.csv"), "type_id")
        for rid, eng in en_text.items():
            if rid.startswith("T00C") and eng.strip().lower() in ids:
                s = text.get(rid, "").strip()
                got = name_cells(names[ids[eng.strip().lower()]], src)
                got.pop("pt", None)
                if s and has_letters(s):
                    terms.setdefault(s, got)
    n = 0
    for d in sorted(glob.glob(os.path.join(work_dir(src), "b*"))):
        items = json.load(open(os.path.join(d, "in.json"), encoding="utf-8"))
        blob = "\n".join(it["t"] for it in items)
        found = {}
        for term, cells in terms.items():
            if src == "jp":
                hit = len(term) >= 3 and term in blob
            else:
                hit = re.search(r"(?<![A-Za-zÀ-ÿ])" + re.escape(term) + r"(?![A-Za-zÀ-ÿ])", blob) is not None
            if hit:
                found[term] = cells
        with open(os.path.join(d, "glossary.json"), "w", encoding="utf-8") as fh:
            json.dump(found, fh, ensure_ascii=False, indent=0)
        n += len(found)
    print(f"{src}: {len(terms)} terms, {n} glossary entries written")


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("prefill")
    p.add_argument("src")
    p.add_argument("--pokeapi", default=os.path.join(os.path.dirname(os.path.dirname(HERE)), "..", "pokeapi"))
    p.add_argument("--write", action="store_true")
    p.add_argument("--quiet", action="store_true")
    p = sub.add_parser("export")
    p.add_argument("src")
    p.add_argument("--chars", type=int, default=15000)
    p = sub.add_parser("glossary")
    p.add_argument("src")
    p.add_argument("--pokeapi", default=os.path.join(os.path.dirname(os.path.dirname(HERE)), "..", "pokeapi"))
    p = sub.add_parser("check")
    p.add_argument("src")
    p.add_argument("batch")
    p = sub.add_parser("import")
    p.add_argument("src")
    p.add_argument("--write", action="store_true")
    a = ap.parse_args()
    {"prefill": prefill, "export": export, "check": check, "import": do_import, "glossary": glossary}[a.cmd](a)


if __name__ == "__main__":
    main()
