# Translator guide: one Stadium 2 ROM's text into every other language

You translate one batch of strings from **one** official Pokémon Stadium 2 ROM (the *source*) into every other
language the Hippodrome ports support. You work clean-room: read only this guide and your batch's `in.json` and `glossary.json`. Do not
open, search or list any other file: not the repository's `translation/` folder, not other batches, not other ROMs'
text, not the web. Your translation must come from your source text alone.

## Input and output

`<work>/<src>/<batch>/in.json` is a list of `{"k": id, "t": source text}`. The id says where the string lives:
`T<table>_<index>`, and strings next to each other in id order are usually from the same screen, so read the whole
batch first for context.

`<work>/<src>/<batch>/glossary.json` maps official names that occur in the batch (species, moves, items, types), as
the source ROM spells them, to their official name in each target language: `{"FINALE": {"en": "SELFDESTRUCT",
...}}`. Use these names exactly wherever the source text uses the term as a name (it may also be an ordinary word in
some sentences; use judgment). They are taken from Nintendo's official name lists, not from another ROM's text.

Write one file per target language, `<work>/<src>/<batch>/<lang>.json`: a JSON object `{id: translation}` with
**every** id of the batch. The targets are the eight codes below minus your source's own:

| code | language | dialect / notes |
| --- | --- | --- |
| en | English | American spelling. Imperial units (mph, lbs, feet, °F) where the source gives metric. |
| es | Spanish | **Latin American** (Mexican where Latin America splits). Not Castilian: "ustedes", not "vosotros"; "computadora". |
| jp | Japanese | Natural modern Japanese with kanji and kana, as a current Pokémon game writes it. |
| pt | Portuguese | Brazilian Portuguese. |
| de | German | Bundesdeutsch. |
| ko | Korean | Modern Korean (Hangul), as the Korean Pokémon games write it. |
| fr | French | Metropolitan French. |
| it | Italian | Standard Italian. |

Write JSON with the Write tool, a few hundred entries per file at most; for a big batch, write the file in parts only
if you must and make sure the final file is one valid JSON object. A newline in a string is `\n` in JSON.

When all files are written, run `/home/claude/xlate/check.sh <src> <batch>` and fix every problem it lists, then run
it again until it prints `0 problems`.

## Rules

1. **Markup stays exactly.** Copy every tag (`<LINE,24>`, `<DIST,1>`, `<COL1,PUSH,146,195,255,255>`, `<COL1,POP>`,
   `<FACE,21,0>`, `<TEX,3>`), every placeholder (`#01`, `#26`, `#29`, the `#nn` in `BOX#02`), every printf
   conversion (`%d`, `%s`), every backslash escape (`\CU`, `\R`, `\CR`, `\B`, `\n` written as two characters) and
   every `\xNN` byte escape. Same count of each. A colour tag pair wraps the translated word it wrapped in the source.
2. **Same number of line breaks** as the source. Text boxes are small: re-break the lines where they read naturally
   and keep each line about as long as the source's lines. Keep a trailing space or an empty last line if the source
   has one. A cell that is a single space stays a single space.
3. **Short labels stay short.** Menu items, buttons and table headings are drawn in fixed boxes; prefer the shortest
   natural wording, abbreviate like the source does (`SPCL.ATK`).
4. **Official terminology.** Pokémon, move, item, ability, type, status, trainer class, Gym Leader, Elite Four,
   badge, city, route and cup names use the official Nintendo/TPCI name in each target language (for example the
   German ROM's `GLURAK` is `CHARIZARD` in English, `DRACAUFEU` in French, `リザードン` in Japanese, `리자몽` in
   Korean). Brazilian Portuguese uses the English names of Pokémon, moves and items.
5. **Capitals.** In the Latin-script targets write game terms in capitals the way the source does (move, item and
   species names, `POKéMON`). Write the word Pokémon as `POKéMON` in en/es/pt/de/fr/it (lower-case é, as the ROMs
   do), `ポケモン` in jp and `포켓몬` in ko. Ordinary prose uses normal sentence case.
6. **Nicknames are transliterated, not translated.** Lists of computer trainers' Pokémon nicknames (made-up names
   such as `GOLBONY`, `PIKOPON`, or kana names in the Japanese ROM) keep their sound: Latin-script targets keep the
   source spelling unchanged (from Japanese: romanize in capitals), `jp` writes them in katakana, `ko` in Hangul.
   Staff names in the credits stay as written (romanized in Latin targets when the source is Japanese).
7. **Characters.** Latin targets use only plain ASCII and Latin-1 accented letters (é, ñ, ü, ß, ç, à, ¿, ¡...), the
   ♂ and ♀ signs, `…` only where the source has it, and `―` (U+2015) for a dash. Never use curly quotes (‘ ’ “ ”) or
   en/em dashes (– —): use the straight `'` and `"`. No CJK characters in Latin targets; no full-width Latin letters
   anywhere. Japanese and Korean may use their own scripts and full-width punctuation.
8. **Translate everything** that is words, including dialogue, quiz questions, Pokédex text and debug menu labels.
   Copy unchanged only what is not language: numbers, symbols, staff names, and nicknames per rule 6. Never leave a
   cell in the source language when it has words.
9. **Tone.** Trainers' battle lines keep their character (a Gym Leader's pride, a Rocket grunt's rudeness, a kid's
   excitement). Quiz questions keep a single unambiguous answer; when the source's answer list follows in the same
   batch, translate question and answers consistently.
