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
