"""Shared schema of translation/*.csv (see translation/README.md).

Each official ROM is a *source*. translation/<src>.csv holds that ROM's strings, keyed by id, md5 and address, and
their translations into every other language. Sources never share cells: each file is filled from its own ROM only.

Stadium 2 keeps almost all of its text in one uncompressed archive per ROM (331 tables), not in a textdata archive
with one file per table as Stadium 1 does. The archive's header is the same 16-byte BinArchive header, and each of
its 331 files is a string table of u32 count, count u32 offsets, NUL-terminated strings. Table indices need three
hex digits because there are more than 0x100 of them.
"""
import csv
import hashlib
import io
import glob
import os
import re
import struct
from collections import Counter

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
TABLE_DIR = os.path.join(ROOT, "translation")
DUMP_DIR = os.path.join(TABLE_DIR, "rom-text")

# Every language a cell can be in, in column order. pt and ko have no official ROM (non-official languages).
LANGS = ["en", "es", "jp", "pt", "de", "ko", "fr", "it"]

# The official source ROMs: md5 of the .z64 -> (source code, text archive ROM offset, text encoding).
# Six sources: en, es, fr, de, it, jp.
# The archive offset is the file offset of the archive's 16-byte header, found by scanning for it (one candidate per
# ROM) and checked against the file count of 331. en/es/it/jp are the dumps in the Project's n64 roms folder.
SOURCES = {
    "1561c75d11cedf356a8ddb1a4a5f9d5d": ("en", 0x1D70000, "latin-1"),  # USA (NP3E), the port's base ROM
    "b1271db50d6ef8f6b53cc640c3743e4f": ("en", 0x1D70000, "latin-1"),  # Europe English (NP3P), same archive as USA
    "b26aafd452c9816e1b7aa0954e75825f": ("es", 0x1D70000, "latin-1"),  # Spain (NP3S)
    "5a04d7f1ab9c6b080176567aa7168d3a": ("it", 0x1D70000, "latin-1"),  # Italy (NP3I)
    "4748d96916ae2bcc5fc1630515ee2561": ("fr", 0x1D70000, "latin-1"),  # France (NP3F)
    "484f3e696c94980acf3d7068f9acc98f": ("de", 0x1D70000, "latin-1"),  # Germany (NP3D)
    "a17aadcc962393d476edc321e59c504b": ("jp", 0x1DD8000, "euc-jp"),   # Japan (NP3J), ポケモンスタジアム金銀
}
SOURCE_CODES = sorted({s for s, _, _ in SOURCES.values()})
ENCODING = {s: e for s, _, e in SOURCES.values()}
ARCHIVE_TABLES = 331

ID_RE = re.compile(r"^(T[0-9A-F]{3}_[0-9]{3}|ROM_[0-9A-F]{8}|[A-Z][A-Z0-9_]*)$")
MD5_RE = re.compile(r"^[0-9a-f]{32}$")
ADDR_RE = re.compile(r"^([0-9A-F]{8}( [0-9A-F]{8})*)?$")
# What a translation must keep: the ports' text tokens and printf conversions. No space flag: "100% sure" is a
# literal percent sign followed by text, not "% s".
TOKEN_RE = re.compile(r"<[A-Z][A-Z0-9_]*,[0-9,]*>|%(?:[0-9]+\$)?[-+0#]*[0-9]*(?:\.[0-9]+)?[hl]*[diuxXocsfp%]")
# Escapes the archive text carries as literal backslashes rather than as tokens: \CU (clear up), \R (right
# align), \CR (carriage return), \B, and \n (the ROM's own newline). They are drawn characters, not line
# breaks, so a translation must keep them exactly. The command is one letter, except \CU and \CR; the words
# glued to it (\RContinue, \RYes) are free text. Only T03E's Game Boy Tower screens use them today.
ESCAPE_RE = re.compile(r"\\(?:C[UR]|R|B|n)")


def tokens(s):
    """What a translation must keep: the ports' text tokens, printf conversions and literal backslash escapes."""
    found = Counter(re.sub(r"^%[0-9]+\$", "%", t) for t in TOKEN_RE.findall(s.replace("%%", "")))
    found.update(ESCAPE_RE.findall(s))
    return found


def targets(src):
    return [l for l in LANGS if l != src]


def table_files():
    """Every translation/*.csv but launcher.csv and rules.csv, keyed by their English text (check_launcher_text.py)."""
    return sorted(p for p in glob.glob(os.path.join(TABLE_DIR, "*.csv")) if os.path.basename(p) not in ("launcher.csv", "rules.csv"))


def header(name):
    """The header a file must have, from its name: <src>.csv, <src>_localized.csv, kanji.csv, port_kana.csv or pt_moves.csv."""
    base = os.path.basename(name)[:-4]
    if base == "kanji":
        return ["id", "md5", "address", "kanji", "note"]
    if base == "port":  # the port's own strings (not ROM text): every language
        return ["id"] + LANGS + ["note"]
    if base == "port_kana":  # port.csv's jp column without kanji, for the Japanese ROM's own font
        return ["id", "kana", "note"]
    if base == "pt_moves":  # the moves' Portuguese names, and Portuguese cells written out whole for them
        return ["id", "pt", "gender", "also"]
    src = base[: -len("_localized")] if base.endswith("_localized") else base
    if src not in SOURCE_CODES:
        return None
    return ["id", "md5", "address"] + targets(src) + ["note"]


def source_of(name):
    base = os.path.basename(name)[:-4]
    if base in ("port", "port_kana", "pt_moves"):
        return None
    return "jp" if base == "kanji" else base.split("_")[0]


def sort_key(row_id):
    if re.match(r"^T[0-9A-F]{3}_[0-9]{3}$", row_id):
        return (0, row_id)
    if row_id.startswith("ROM_"):
        return (1, row_id)
    return (2, row_id)


def identify(rom):
    md5 = hashlib.md5(rom).hexdigest()
    if md5 not in SOURCES:
        raise SystemExit(f"not a known source ROM (md5 {md5}); see SOURCES in tools/text/tables.py. "
                         "Byte-swapped .n64/.v64 dumps must be converted to .z64 first.")
    return SOURCES[md5]


# Bytes the western ROMs' font draws as something other than their latin-1 character (same in all five ROMs):
# NIDORAN + 0xBE is Nidoran female, NIDORAN + 0xA9 Nidoran male. 0xA5 (¥) is the Pokédollar sign.
LATIN1_GLYPHS = {0xBE: "\u2640", 0xA9: "\u2642"}


def escape(raw, encoding):
    """Raw ROM bytes as cell text: decoded, newlines kept, other control bytes and undecodable bytes as \\xNN."""
    out, i = [], 0
    while i < len(raw):
        b = raw[i]
        if b == 0x0A or 0x20 <= b < 0x7F:
            out.append(chr(b)); i += 1; continue
        if encoding == "euc-jp" and b >= 0xA1 and i + 1 < len(raw):
            try:
                out.append(raw[i:i + 2].decode("euc-jp")); i += 2; continue
            except UnicodeDecodeError:
                pass
        if encoding == "latin-1" and b >= 0xA0:
            out.append(LATIN1_GLYPHS.get(b, chr(b))); i += 1; continue
        out.append(f"\\x{b:02X}"); i += 1
    return "".join(out)


def archive_strings(rom, start):
    """(table, index, rom offset, raw bytes) for every non-empty string of the BinArchive at `start`."""
    total, count = struct.unpack_from(">II", rom, start + 8)
    if count != ARCHIVE_TABLES:
        raise SystemExit(f"archive at {start:08X}: {count} tables, expected {ARCHIVE_TABLES}")
    for t in range(count):
        off, size = struct.unpack_from(">II", rom, start + 16 + 16 * t)
        base = start + off
        if size < 4:
            continue
        n = struct.unpack_from(">I", rom, base)[0]
        for i, so in enumerate(struct.unpack_from(f">{n}I", rom, base + 4)):
            a = base + so
            raw = rom[a:rom.index(b"\0", a)]
            if raw:
                yield t, i, a, raw


def rom_rows(rom):
    """The source code and its rows: dicts with id, md5, address, raw."""
    src, start, enc = identify(rom)
    rows = []
    for t, i, a, raw in archive_strings(rom, start):
        rows.append({"id": f"T{t:03X}_{i:03d}", "md5": hashlib.md5(raw).hexdigest(), "address": f"{a:08X}",
                     "raw": raw})
    rows.sort(key=lambda r: sort_key(r["id"]))
    return src, enc, rows


def read_table(path):
    with open(path, encoding="utf-8", newline="") as f:
        r = list(csv.reader(f))
    return r[0], [dict(zip(r[0], row)) for row in r[1:]], r[1:]


def write_table(path, head, rows):
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator="\n")
    w.writerow(head)
    for row in rows:
        w.writerow([row.get(c, "") for c in head])
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write(buf.getvalue())
