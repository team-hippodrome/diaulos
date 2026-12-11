# Stored replays of the screen_diff routes

`<name>.rec` is the input recording of `tools/screen_diff/routes/<name>.route` (54 routes), in the port's
`# pokestadium input recording v1` format. It holds the presses the route makes and the `# end` frame, and no
pictures: the checkpoints (`shot:`) are screen_diff's, not the replay's.

`replays.txt` is the manifest, one line per replay:

    name [stopframe] [long] [KEY=value ...]  # comment

- `stopframe` is omitted when it equals the recording's `# end` (every entry, so far).
- `long` marks a replay over 30000 frames (none).
- `KEY=value` is the env the port needs with that recording (`PORT_SYNC` sync points, `PORT_XCHECK_RNG` seeds,
  `PORT_PADS` controllers, `PORT_GB_ROM`/`PORT_GB_ROM2` Game Boy cartridges, `PORT_GB_RTC`).
  Values have no spaces.
- `gb/<name>.gb` is a placeholder for a Game Boy ROM (not in the repo). Routes with a Game Boy also need
  `$GB_SAV_<NAME>[_<SAVE>]` (e.g. `GB_SAV_RED_LAB`) when the route names a save.
- `<name>.flash` is a 128 KiB Stadium 2 flash image to start from (the port's `PORT_FLASH_FILE`).
  Only `vs_rival.flash` exists: the `@save round1:rival` fixture (made by `tools/save_editor.py`).
- `debug_menu` needs the debug-menu ROM (`tools/debug_menu/make_rom.sh`).

Not stored: `PORT_RETRACES` (ares's per-frame timing, `ares_retraces.txt`, used by the `@rng` routes). A replay
with `PORT_XCHECK_RNG` but no retrace file takes default frame timing, so it can drift from the screen_diff run.
The log/output variables (`PORT_SYNC_LOG`, `PORT_XCHECK`, `PORT_SCREENSHOT_*`) are left out too.

The files were generated from `tools/screen_diff/routes` by `tools/screen_diff/run.py` in `--emit-rec` mode,
which writes `port.rec` and `port.env` for a route without running the game or ares. To regenerate one:

    python3 -I tools/screen_diff/run.py tools/screen_diff/routes/<name>.route <out dir> --emit-rec
    # <out dir>/port.rec -> replays/<name>.rec, <out dir>/port.env -> the manifest line

Play one (ROM and build as usual):

    PORT_REPLAY=replays/<name>.rec PORT_QUIT_AT=<end> PORT_SPEED=max PORT_HIDDEN_WINDOW=1 <KEY=value ...> build/diaulos <ROM>

## Game Boy saves (`replays/gb/*.sav`)

The Transfer Pak replays start the cartridge from a synthetic battery save, so the Lab, My Room, Mystery Gift and the
Game Boy Tower have a party, boxes, items and a Pokedex to read. The saves are 32 KiB, generated, and hold no ROM data
(the ROMs `gb/<name>.gb` stay your own dumps). `tools/gb_saves.py` makes them:

    python3 -I tools/gb_saves.py --all          # rewrites replays/gb/*.sav
    python3 -I tools/gb_saves.py --list         # the presets
    python3 -I tools/gb_saves.py red_lab out.sav

- Gen 1 (Red/Blue/Yellow layout): names, trainer id, party, 12 boxes, bag and PC items, money, badges, Pokedex flags,
  the "got the Pokedex" event bit, valid checksums. Gen 2 (Gold/Silver and Crystal): party, 14 boxes, item pockets,
  the Pokedex status bit, event flags, room decorations, the saved map (the Lab wants a Pokemon Center) and checksums.
  The overworld state is not a real one: the Game Boy game boots and shows CONTINUE, but a continued game draws a
  black map. RTC and Mystery Gift flags are not modelled (`PORT_GB_RTC=0`).
- Presets: `red_lab`, `blue_lab`, `gold_lab`, `silver_lab`, `crystal_lab` (ordinary carts), `red_full`, `gold_full`
  (full party and boxes), `gold_deco`, `crystal_deco` (every decoration unlocked), `*_one` (one Pokemon), `red_empty_boxes`,
  and the refusals: `red_badsum`, `gold_badsum` (bad checksum), `crystal_badbyte` (bad check byte), `red_nodex`,
  `gold_nodex` (no Pokedex), `gold_nopc` (not saved at a Pokemon Center), `blank` (never saved, all 0xFF).
- A route names its save with `@gbsave replays/gb/<preset>.sav` (`@gbsave2` for the second pak). `--emit-rec` then
  writes `PORT_GB_SAVE=`/`PORT_GB_SAVE2=` into the manifest line; the evidence runner copies the file per run (the game
  writes it back), so the files in `replays/gb/` are never modified.
