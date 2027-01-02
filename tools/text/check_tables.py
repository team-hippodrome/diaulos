#!/usr/bin/env python3
"""Checks translation/*.csv (see translation/README.md).

    python3 tools/text/check_tables.py                  # format only
    python3 tools/text/check_tables.py --rom A.z64 ...  # also md5/address against each given source ROM,
                                                        # tokens kept, and cross-source contamination

With several ROMs, a cell in <src>.csv that is identical to another official ROM's own text for the same id (and
longer than a name) is reported: each source is translated from its own ROM only. Reports are leads to review
(set phrases can match honestly); --strict makes them fail the check. So is a target cell that is the source ROM's
own text (untranslated, and source text must never be committed): credits and close languages can match honestly.
"""
import argparse
import hashlib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tables as T


# A translator's own scaffolding leaking into a cell: a row id, a wrapper tag or its own instructions. These are
# never text the player should see, and they survive the token check because a row id adds no token the source lacks.
LEAKS = (
    (re.compile(r"\bT[0-9A-F]{3}_[0-9]{3}\b"), "row id"),
    (re.compile(r"</?extracomment>"), "scaffolding tag"),
    (re.compile(r"^(?:Assistant|Translation|Note)\s*:", re.MULTILINE), "note to self"),
)


def tokens(s):
    # A positional %2$s counts as %s, so a translation may reorder the arguments.
    return T.tokens(s)


# What the Japanese ROM's own font draws (the port's own strings are drawn in it when the player keeps the kana)
JP_FONT = (set(map(chr, range(0x20, 0x7F))) - set("#<>_`|") | set(map(chr, range(0x3041, 0x3094)))
           | set(map(chr, range(0x30A1, 0x30F5))) | set("、。，．・：？！ー〜「」♂♀°") | {"\n"}
           | {chr(ord(c) + 0xFEE0) for c in "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"})
JP_CODE_RE = re.compile(r"#[0-9]{2}")  # a battle message's place for a name or a number, never drawn


def check_kana(rows):
    """port_kana.csv against port.csv's jp column: a row for each cell the font cannot draw, in characters it can."""
    errors = []
    _, port, _ = T.read_table(os.path.join(T.TABLE_DIR, "port.csv"))
    port = {d["id"]: d["jp"] for d in port}
    # not drawn in that font: the US ROM's own lines, the launcher's prompt and the other languages' names
    exempt = ("TEXT_T", "LANGUAGE_PROMPT", "LANGUAGE_NATIVE_")
    ids = [d["id"] for d in rows]
    if [i for i in port if i in set(ids)] != ids:
        errors.append("rows must be port.csv's ids, once each and in its order")
    for d in rows:
        jp, kana = port.get(d["id"], ""), d["kana"]
        bad = sorted(set(JP_CODE_RE.sub("", kana)) - JP_FONT)
        if not kana or bad:
            errors.append(f"{d['id']}: " + (f"not in the Japanese ROM's font: {' '.join(bad)}" if bad else "empty"))
        if T.tokens(kana) != T.tokens(jp) or sorted(JP_CODE_RE.findall(kana)) != sorted(JP_CODE_RE.findall(jp)):
            errors.append(f"{d['id']}: tokens differ from port.csv's jp")
        if kana.count("\n") != jp.count("\n"):
            errors.append(f"{d['id']}: line breaks differ from port.csv's jp")
    for rid in port.keys() - set(ids):
        if set(JP_CODE_RE.sub("", port[rid])) - JP_FONT and not rid.startswith(exempt):
            errors.append(f"{rid}: port.csv's jp needs a kana row")
    return errors


def check_pt_moves(rows):
    """pt_moves.csv: the 251 moves first, each with a name of its own and its gender, then whole cells of en.csv's and
    port.csv's pt columns (in place of the one with the names put in), with their tokens."""
    errors = []
    pt = {}
    for file in ("en.csv", "port.csv"):
        pt.update((d["id"], d["pt"]) for d in T.read_table(os.path.join(T.TABLE_DIR, file))[1])
    moves, cells = rows[:251], rows[251:]
    if [d["id"] for d in moves] != [f"T006_{i:03d}" for i in range(251)]:
        errors.append("the first rows must be T006_000 to T006_250")
    names = [d["pt"] for d in moves]
    for d in moves:
        if not d["pt"] or d["pt"] != d["pt"].upper() or names.count(d["pt"]) > 1 or d["gender"] not in ("m", "f", "mp", "fp"):
            errors.append(f"{d['id']}: needs a name of its own in capitals and a gender (m, f, mp, fp)")
    for i, d in enumerate(cells):
        if not pt.get(d["id"]) or d["id"].startswith("T006_") or d["id"] in [c["id"] for c in cells[:i]]:
            errors.append(f"{d['id']}: not a Portuguese cell of en.csv or port.csv, or there twice")
        elif not d["pt"] or T.tokens(d["pt"]) != T.tokens(pt[d["id"]]):
            errors.append(f"{d['id']}: empty, or its tokens differ from the cell's")
    return errors


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rom", nargs="*", default=[])
    ap.add_argument("--strict", action="store_true", help="contamination warnings fail the check too")
    a = ap.parse_args()
    errors, warnings, untranslated = [], [], []
    dumps = {}  # src -> id -> (md5, address, text)
    for path in a.rom:
        src, enc, rows = T.rom_rows(open(path, "rb").read())
        dumps[src] = {r["id"]: (r["md5"], r["address"], T.escape(r["raw"], enc)) for r in rows}

    files = T.table_files()
    for path in files:
        name = os.path.relpath(path, T.ROOT)
        head = T.header(path)
        if head is None:
            errors.append(f"{name}: not a known table name (<src>.csv, <src>_localized.csv, kanji.csv, port_kana.csv, "
                          "pt_moves.csv)")
            continue
        try:
            h, dicts, raw_rows = T.read_table(path)
        except UnicodeDecodeError:
            errors.append(f"{name}: not UTF-8"); continue
        if h != head:
            errors.append(f"{name}: header {','.join(h)}\n  expected {','.join(head)}"); continue
        if os.path.basename(path) == "port_kana.csv":
            errors += [f"{name}: {e}" for e in check_kana(dicts)]
            continue
        if os.path.basename(path) == "pt_moves.csv":
            errors += [f"{name}: {e}" for e in check_pt_moves(dicts)]
            continue
        src = T.source_of(path)
        if src is None:  # port.csv: ids unique, the English cell filled (a TEXT_T row replacing a ROM string may
            # leave it empty: the US ROM's English stays, language_rom.cpp BuildTextFile)
            ids = [d["id"] for d in dicts]
            errors += [f"{name}: duplicate id {i}" for i in sorted({i for i in ids if ids.count(i) > 1})]
            errors += [f"{name}: {d['id']} has no English" for d in dicts
                       if not d["en"] and not d["id"].startswith("TEXT_T")]
            continue
        seen, prev = set(), None
        for n, (d, rr) in enumerate(zip(dicts, raw_rows), start=2):
            where = f"{name}:{n} {d.get('id', '')}"
            if len(rr) != len(head):
                errors.append(f"{where}: {len(rr)} cells, expected {len(head)}"); continue
            rid = d["id"]
            if not T.ID_RE.match(rid):
                errors.append(f"{where}: bad id")
            if rid in seen:
                errors.append(f"{where}: duplicate id")
            seen.add(rid)
            key = T.sort_key(rid)
            if prev is not None and key < prev:
                errors.append(f"{where}: out of order (T ids, then ROM_ ids, then named rows)")
            prev = key
            if not T.MD5_RE.match(d["md5"]):
                errors.append(f"{where}: md5 must be 32 lowercase hex digits")
            if not T.ADDR_RE.match(d["address"]):
                errors.append(f"{where}: address must be 8 uppercase hex digits, space separated")
            ref = dumps.get(src, {}).get(rid)
            if ref:
                if d["md5"] != ref[0]:
                    errors.append(f"{where}: md5 does not match the {src} ROM")
                if d["address"] != ref[1]:
                    errors.append(f"{where}: address does not match the {src} ROM ({ref[1]})")
                want = tokens(ref[2])
                for col in head[3:-1]:
                    cell = d[col]
                    # a target cell left as the source's own text (more than a few words): untranslated, and the
                    # source text must not be committed (credits and close languages can match honestly)
                    if col != "kanji" and cell and len(cell.split()) > 3 and cell == ref[2]:
                        untranslated.append(f"{where} [{col}]: the source ROM's own text")
                    if cell and tokens(cell) != want:
                        errors.append(f"{where} [{col}]: tokens {sorted(tokens(cell).elements())} "
                                      f"!= source {sorted(want.elements())}")
            for col in head[3:-1]:
                cell = d[col]
                for pattern, kind in LEAKS:
                    hit = pattern.search(cell or "")
                    if hit:
                        errors.append(f"{where} [{col}]: {kind} in the text ({hit.group(0)})")
                # (T000, T006, T008 and T00A are species, move and item names: official names are meant to match)
                other = (dumps.get(col, {}).get(rid) if rid.startswith("T")
                         and rid[:4] not in ("T000", "T006", "T008", "T00A") else None)
                if cell and other and len(cell.split()) > 3 and cell == other[2]:
                    warnings.append(f"{where} [{col}]: identical to the official {col} ROM's text")
    for e in errors:
        print("error:", e)
    for w in warnings:
        print("contamination:", w)
    for w in untranslated:
        print("untranslated:", w)
    print(f"{len(files)} tables, {len(errors)} errors, {len(warnings)} contamination warnings, "
          f"{len(untranslated)} untranslated warnings")
    # Contamination is a lead to review, not proof: set phrases (TM cards, official names, short battle lines) can
    # match an official translation honestly.
    sys.exit(1 if errors or (a.strict and (warnings or untranslated)) else 0)


if __name__ == "__main__":
    main()
