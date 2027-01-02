# Translations

diaulos' text tables, following the translation architecture in
[hippodrome-utils' TRANSLATION.md](https://github.com/team-hippodrome/hippodrome-utils/blob/main/docs/specs/TRANSLATION.md).

## The official ROM is the translation

Stadium 2 shipped in six languages, each its own ROM. **The port reads each language from that language's own ROM
whenever the player has one**, and the AI columns in these files exist only for the gaps that leaves. Nothing here
replaces an official script; a bundled translation is a stand-in until the player dumps the ROM for their language.

That ordering is the point of the port, and it is the order the spec's language-selection prompt states: an official
language is told that an AI translation is available *and* that the official script needs that region's ROM dumped and
loaded in the launcher. So the load order is:

| Player's language | Source of the text | These files used? |
| --- | --- | --- |
| matches the loaded ROM's language | the ROM itself | no |
| official (en, fr, de, it, es, jp) | that language's ROM, if dumped and loaded | only if the player declines to load it |
| Spanish (Latin American) | the Castilian ROM where the wording agrees | yes, for the cells whose term differs in Latin America |
| Korean, Portuguese | no official Stadium 2 ROM exists | always; these columns are the only script |

Korean and Portuguese are therefore not fallbacks for anything: their columns have to be complete and usable on their
own. Spanish is the mixed case: the es column is written in Latin American Spanish per the spec's dialect rule, so
cells that name something the Castilian ROM already names differently (badges, cups, stat words) are deliberate
overrides of the official wording, not mistakes, and the rest of the column agrees with the official ROM closely
enough that loading the Spanish ROM supersedes it.

`kanji.csv` is separate: the Japanese ROM is kana-only, so its kanji column is an enhancement, never a replacement for
the ROM's text. `<src>_localized.csv` holds COM Pokémon nicknames localized; the standard files transliterate them.

## One file per source ROM

Each official ROM is a **source**, and each source is translated into every other language from its own text only. No
file takes a cell from another source's file or from another official ROM: an English translation of the German ROM is
made from the German text, not copied from the US ROM.

| File | Source ROM | md5 of the .z64 | Strings |
| --- | --- | --- | --- |
| `en.csv` | USA (the port's base ROM; the file is named "(Kiosk)" but holds the retail text) | `1561c75d11cedf356a8ddb1a4a5f9d5d` | 18,266 |
| `es.csv` | Spain (NP3S) | `b26aafd452c9816e1b7aa0954e75825f` | 18,209 |
| `fr.csv` | France (NP3F) | `4748d96916ae2bcc5fc1630515ee2561` | 18,196 |
| `de.csv` | Germany (NP3D) | `484f3e696c94980acf3d7068f9acc98f` | 18,257 |
| `it.csv` | Italy (NP3I) | `5a04d7f1ab9c6b080176567aa7168d3a` | 18,218 |
| `jp.csv` | Japan, ポケモンスタジアム金銀 (NP3J) | `a17aadcc962393d476edc321e59c504b` | 18,239 |

`Pokemon Stadium 2 (E).z64`, the European English ROM, is not a separate source: it holds the same archive as the US
ROM (`b1271db50d6ef8f6b53cc640c3743e4f`, same text). `Pokemon Stadium 2 (Japan).n64` is a byte-swapped copy of
Stadium 1 and is not a source at all.

## The launcher

`launcher.csv` is the launcher's own text, in all eight languages. The English text is the key and stays in the code:
`Tr("Load ROM")` in `src/port` draws that row's cell in the launcher's language, and the English when there is none.
`context` tells apart two uses of one English word ("Save" the button and the file). After adding or changing a text
in the code, run `python3 tools/text/check_launcher_text.py --update` for its row, fill the cells, and run it again
without `--update`. A label too wide for its button is drawn smaller; `PORT_LAUNCHER_FIT_LOG=1` logs those under 80%.

`rules.csv` is the same for the texts of Enhancements > Battle rules, whose English is in `src/port/rules/rules.json`
instead of the code. `tools/gen_rules.py`, run after a change to that file, updates its rows and keeps the cells of
every text that stayed; then fill the empty cells. `check_launcher_text.py` checks this table too.

The launcher starts in the system's language (`src/port/system_language.cpp`): the first entry of the system's ordered
preferred languages that is one of the eight, region left aside; else the first that Unicode CLDR's language matching
data (UTS #35) pairs with one of them, such as Catalan with Spanish; else English. The launcher's language menu
overrides it. `PORT_LOCALE=ca,nl` stands in for the system's list.

## Names

Species, move and item names are the only cells that do not come from a translator: they are TPCI's official names, so
`tools/text/fill_official.py` reads them from a local clone of [PokeAPI's data](https://github.com/PokeAPI/pokeapi)
(`data/v2/csv`; never the live API) and fills the columns. Per column:

- `es` reads es-419, the Latin American list, with Castilian as the fallback.
- `jp` reads the `ja` list (kanji and katakana as printed), `ko` the Korean one.
  Move 223 is the exception: `ko` keeps 메가폰 ("megaphone"), Megahorn's official Korean name until
  Generation IX, not PokeAPI's current 메가혼.
- `pt` stays empty. PokeAPI carries a pt-br language but no names behind it for any of these lists, and no Stadium 2
  ROM exists in Portuguese: an empty cell falls through to the English name. The moves have Portuguese names of the
  project's own in `pt_moves.csv`, which the player can turn on (below): the first 165 are Stadion's
  (its `en.csv`), and the two should stay the same.

Categories, types, stat labels and prose are translated per language, since they are words rather than names. 58 item
names have no PokeAPI entry at all (the Gen 2 berries, the apricorns, the Gen 1 mails, the HM discs) and come from the
language batches.

Where PokeAPI and a Stadium 2 ROM disagree about a name, the official game name wins, because the ROM's tables are
fixed width and its fonts are limited: it writes `SALAMECHE` for SALAMÈCHE, `TAUBOGA` with a padding space, `MR.MIME`
for MR. MIME, and abbreviates moves (`SOTTOMISS.`, `ATT. D'ALA`) to fit twelve columns. `tools/text/align_names.py`
lists each disagreement with the same language's ROM and marks whether it is cosmetic or a different word; only the
different words need a decision, and only where the official name is wrong.

## No ROM text in this repository

Nothing in `translation/` comes from a ROM's own bytes. Every cell is either translated from the English source or
read from an official name list (PokeAPI for species, moves, items, abilities), and none is copied out of another
official ROM's text. The per-language extractions in `translation/rom-text/` are git-ignored and exist only so the
checks can compare our tables against a dump the developer already owns: they are an oracle for QA, never a source of
cells, and the port loads the player's own ROM for any language that has one.

## Format

UTF-8, RFC 4180 quoting, one header row:

```
id,md5,address,es,jp,pt,de,ko,fr,it,note
```

The targets are `en,es,jp,pt,de,ko,fr,it` in that order with the source's own code left out (the source text is the
ROM). `kanji.csv` is `id,md5,address,kanji,note` with the same ids as `jp.csv`. `port_kana.csv` is `id,kana,note` with
the ids of `port.csv` (the port's own strings, below).

- `id` names the string. Western and Japanese ROMs both keep all text in one archive of **331 string tables** whose
  indices line up across regions, so a string is `T<table, 3 hex>_<index, 3 decimal>`, such as `T023_004`, and the
  same id means the same string in every file. Three hex digits, not Stadion's two: 331 tables need them.
- `md5` is the lowercase hex md5 of the string's raw bytes in the source ROM (latin-1 in the western ROMs, EUC-JP in
  the Japanese one), up to but not including the NUL. A port matches by md5 and address, so a table that shifts
  between regions still finds its row.
- `address` lists the ROM file offsets of the string's bytes in its source ROM, 8 uppercase hex digits. A port matches
  by md5 and address, so a table that shifts between regions still finds its row.
- The language cells are the translations. A line break is a real newline in a quoted cell; a non-printing byte is
  `\xNN`. Keep the archive's own markup in the same places and the same order: line and column breaks
  (`<LINE,24>`, `<DIST,1>`, `<COL1,PUSH,...>`), portraits (`<FACE,21,0>`), and the `%`-conversions. An empty cell
  falls through to the source text.
- A cell that is a single space is a blank spacer line the ROM itself draws, not an untranslated string.
- Prose units: the English column keeps the ROM's imperial figures (miles per hour, gallons, degrees Fahrenheit); the
  other columns convert them to metric, which is what the European and Japanese localizations print. The Pokedex's
  own height and weight columns (T002/T003) are not translated at all: their units are ROM data, not text.
- `note` is context for translators. It never holds the source text.
- Rows are sorted by table and index; a file carries only the ids its own ROM has.

The western ROMs' font draws byte 0xBE as ♀ and 0xA9 as ♂, and 0xA5 as the Pokédollar sign; the dumps and the cells
show the characters themselves.

## Drawing the translations

The port rebuilds the US ROM's text archive with a column of `en.csv` (`src/port/language_rom.cpp`). `es`, `fr`, `de`
and `it` are drawn in the game's own font, which has their letters. `pt`, `jp` and `ko` are drawn in hippodrome-utils'
Unicode glyphs instead (`src/port/text_glyphs.cpp`, GNU Unifont or the prototype Pop font, the launcher's Text font
setting), because the game font has no Ã/Õ, kana, kanji or Hangul. In the rebuilt archive a character past Latin-1 is
two bytes (a lead byte 0x81-0x8F, a trail byte 0x80-0xFF), so no byte of it means anything to the game's markup or
printf, and a five-character Japanese or Korean name fits the ten bytes the game keeps for a name.

The Japanese ROM is its own case. It is written in kana, in a font with no kanji, and the player picks how it shows (a
question in the launcher, then Graphics > Font; `gPort.JapaneseText`, or `PORT_JAPANESE_TEXT=kana|kanji` in a test):

- **Kana** is the ROM's text in the ROM's font. The port's own strings (menu rows, hints, the announcer's subtitles) are
  drawn in that font too, from `port_kana.csv`.
- **Kanji** writes `kanji.csv` over the ROM's strings when it is loaded, takes `port.csv`'s `jp` column for the port's
  own, and draws all of it in the Unicode glyphs. A spelling must fit the bytes of its kana (two for each full-width
  character); a longer one is left in kana.

Portuguese names the moves in English by default, or in `pt_moves.csv`'s words (OPTIONS' MOVE NAMES row, shown only in
Portuguese; `gPort.EnglishMoveNames` 1 or 0, or `PORT_ENGLISH_MOVE_NAMES=0|1` in a test). The `pt` cells and subtitles keep
spelling every move in English, in capitals (`Fire Spin` in a subtitle), and `src/port/portuguese_moves.cpp` puts the
Portuguese name in when the text is built, with the article before it in the name's gender and the lines broken again
where they got too wide. `pt_moves.csv` is `id,pt,gender,also`: the 251 moves (`gender` m or f, with p for a plural;
`also` a second English spelling the cells use), then whole cells for the few texts that need another sentence, or that
hold a move's words without meaning the move (the mini-game `BARRIER BALL`). A name over 14 letters is drawn
narrower where it stands alone (`Port_MoveNameScale`), so it fits the Pokémon card and the battle's move menu.

`port_kana.csv` has a row for every `port.csv` string whose `jp` cell uses a character the ROM's font lacks (kanji, `…`,
`ヶ`); the other cells are used as they are. It keeps the cell's line breaks and `#nn` codes, and has spaces between
phrases, as the game writes. `check_tables.py` reports a missing row or a character that font cannot draw, so a new or
changed `jp` cell needs its kana. The rows only the launcher or the US ROM shows (`LANGUAGE_PROMPT*`, `TEXT_T*`) have
none.

## Tools

The tools read the ROM only to check the tables against it; nothing they emit is committed except the id, md5, address
and translation columns above. `translation/rom-text/` (a full dump of your own ROM) and `translation/work/` (per
batch agent scratch) are git-ignored.

```
python3 tools/text/extract_text.py <rom.z64>               # translation/rom-text/<src>.csv: your ROM's text
python3 tools/text/extract_text.py <rom.z64> --skeleton    # add missing id/md5/address rows to translation/<src>.csv
python3 tools/text/merge_work.py <src> <lang> <work.csv> [--write]   # merge a batch of cells, checking tokens
python3 tools/text/fill_official.py --pokeapi ../pokeapi   # fill the name tables from a PokeAPI clone
python3 tools/text/check_tables.py                         # format
python3 tools/text/check_tables.py --rom <rom.z64> ...     # also md5, address and tokens against those ROMs
python3 tools/text/check_parity.py                         # every cell's markup matches its English source
python3 tools/text/check_glyphs.py                         # every character is one the ROMs print
python3 tools/text/check_launcher_text.py                 # launcher.csv, rules.csv: missing, unused and empty rows, characters
python3 tools/text/report_drift.py <lang>                  # one English line, several translations
python3 tools/text/audit_rom_match.py                      # cells that read like the same language's ROM
python3 tools/text/audit_name_drift.py                     # cells that name a move or item another way
python3 tools/text/source_batches.py prefill|export|glossary|check|import <src>   # the other sources, see below
```

`check_tables.py --rom` reports a cell that matches another official ROM's own wording for the same id as a
contamination lead. Set battle lines ("It's not very effective") translate to the same phrase honestly, so the report
is a review list; `--strict` turns it into a failure.

## Status

All 331 tables are translated into all seven columns from the English source. Of the 18,266 rows, 16,875 are prose or
labels and are filled in every column; the 861 species, move and item name rows are filled from PokeAPI for `es`, `jp`,
`de`, `ko`, `fr` and `it` and left empty in `pt`, which falls through to the English name (`pt_moves.csv` has the moves'). The 531 cells that stay empty
in the six filled columns are the 502 rows of the Pokédex height and weight tables (`T002`, `T003`, whose figures are ROM
data rather than text) and 29 ids whose English string is empty in the source ROM.

The columns were produced table by table by translation batches, then reconciled against each other and against the
dumps: `check_parity.py` reports no cell whose markup or line breaks differ from its English source, `check_glyphs.py`
reports no character outside what the ROMs print, `report_drift.py` reports no English line translated two ways (except
three scoreboard rows in `fr` and `it` that abbreviate a place name to fit the box on purpose), and
`audit_name_drift.py` reports no cell that names a move or an item differently from its own column's name table.

Two typographic choices came out of those checks. PokeAPI writes the typographic apostrophe (`COUP D’BOULE`), which
none of the six ROMs prints; the straight apostrophe is used instead, and `check_glyphs.py` fails a cell that carries
the curly one. The same check fails curly double quotes and the en and em dashes: dialogue quotes are the straight
ones, and a dash is `―` (U+2015), the one dash all the western ROMs contain.

The `es` column takes its names from PokeAPI's Latin American list, so a handful of move names read differently from the
Castilian ROM's (`TORBELLINO` for Whirlwind where the ROM has `REMOLINO`). That is the spec's dialect rule, not drift,
and it is why `audit_name_drift.py` does not use the Castilian ROM as a source of alternative spellings for `es`.

### The other sources

`es.csv`, `fr.csv`, `de.csv`, `it.csv` and `jp.csv` are filled by `tools/text/source_batches.py`, one source ROM at
a time. `prefill` writes the cells that need no translator (species, move, item names from PokeAPI, the `en` and `pt`
columns taking the English official name in capitals; the T046/T047 half-capital species names; rows with no
letters). `export` cuts the remaining distinct strings into batches of about 15,000 characters, `glossary` lists the
official names each batch mentions, and one translator agent per batch writes every target column of that batch from
the source text alone, following `tools/text/translator_guide.md`, with no access to the other sources' text or
tables. `check` and `import` refuse a cell whose markup, placeholders or line breaks differ from its source.

In every file T002/T003 (Pokédex heights and weights) and the ids whose source string is empty stay empty, as in
`en.csv`. `check_glyphs.py` reports only `<TEX,１>` in `jp.csv` T03B_167, markup the JP ROM writes with a full-width
digit and that the cells keep as the source has it.

| File | Status |
| --- | --- |
| `es.csv` | all seven columns filled (Haiku agents, 28 batches) |
| `fr.csv` | all seven columns filled (27 batches) |
| `de.csv` | all seven columns filled (30 batches) |
| `it.csv` | all seven columns filled (27 batches) |
| `jp.csv` | all seven columns filled (32 batches); the JP ROM's full-width digits and punctuation in rows with no letters become ASCII in the Latin columns |

## Replacing a ROM string

`port.csv` holds the port's own strings, and one kind of row reaches the ROM's text too: a row `TEXT_T<table>_<index>`
(`TEXT_T036_096`) replaces that string of the rebuilt text archive (`src/port/language_rom.cpp`, `BuildTextFile`).
It is for strings the US ROM left empty or whose lines run past their box, such as Mobile Stadium's How to play (table
`036`), and for the US ROM's own mistakes, such as Bugsy calling MEGAHORN "MEGAPHONE" (`T0C8_023`). An empty cell
takes the row's English one; with the English empty too, the string stays as it was (the US ROM's English, this
folder's translation for the other languages). A language ROM's own text is never replaced.
