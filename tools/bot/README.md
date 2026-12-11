# Player bot

Plays a minigame (or any scene) through the port's `PORT_BOT_*` hook and leaves the run behind as a plain recording, so
the resulting route replays without the bot. The bot is only a way to *find* a winning input sequence.

## Pieces

- **Hook** (`src/port/os_devices.cpp`, "Player bot"; state table in `src/port/bot_state.c`): with `PORT_BOT_OUT`,
  `PORT_BOT_IN` (two fifos) and `PORT_BOT_FROM` set, every retrace from that frame on the port writes one JSON line,
  `{"frame": N, "v": {"NAME": value-or-list, ...}}`, and waits for the reply: `pad <port> <buttons> <stick_x> <stick_y>`
  lines (unlisted ports are all zero), optionally `stop`, then `ok`. The exchange runs on the clock thread with the game
  threads idle, so it is lockstep and deterministic. The pads go through the same latch as a recording, so the run's
  own `PORT_RECORD` file is the plain replay. To expose more variables add them to `sVars` in `bot_state.c`.
- **Driver** (`bot.py`): starts the port with a prefix recording (the menus up to the minigame, from
  `tools/screen_diff/run.py --emit-rec`), takes over at the prefix's `# end` frame, asks the policy each frame, and
  writes `DIR/bot.rec` (the whole run), `DIR/states.jsonl` (`{state, action}` per change of pads: training data) and
  `DIR/port.log`.
- **Policies** (`policies.py`): `POLICIES[name]()` returns `state -> {"pads": {1: (buttons, sx, sy)}, "stop": bool}`.
  A policy sees only the state JSON, so a learned model that picks one of N legal moves (`LEGAL_BUTTONS`) can replace it.

## Use

    # 1. the prefix: the route up to the minigame's instructions, emitted as a recording (env goes in port.env)
    python3 tools/screen_diff/run.py pre.route OUT --emit-rec
    # 2. the bot
    python3 tools/bot/bot.py --prefix OUT/port.rec --policy scyther --out scratch/bot_run \
        --bin build/diaulos --rom baserom.z64 --env PORT_XCHECK_RNG=5
    # 3. the plain route: copy scratch/bot_run/bot.rec to replays/<name>.rec, add its line to replays/replays.txt
    #    (the same env as the prefix), and check it with tools/evidence/run.py as for any recording.

## Policies

- `scyther` (Clear Cut Challenge): cut on the frame the game calls perfect (`D_8650C4DC + D_8650D9D4` against the log's
  frame counter `D_8650C5E4`, fragment53_code.c `func_86503178`); taps A outside the cut phase to move the screens on.
- `idle`: no input (a baseline).

## Mini-Game Champion (policies `champion_*`)

Four human ports (`PORT_PADS=4`, every pad is driven by the bot), token goal 5, played from the Park's Champion menu
(prefix route: `scratch/.../c4p.route`, see the replay's route header). `policies.champion(...)` runs the whole run:

- **select screen** (fragment 63, `SEL_*` state from `src/port/bot_state_game.c`): A taps on all four pads through the die,
  the results and the podium. When the die gives the roller the choice (`SEL_menu[3] == 1`, `MG_round[3]`), the roller's
  D-pad walks the picker (`SEL_nav`, the neighbour table D_87E19B7C) to the first game of `GAME_PREFERENCE` not played yet
  (`MG_played`), then A. With a roulette (`?` die faces) the game is whatever the rng gives: pick the seed
  (`PORT_XCHECK_RNG`, also the route's `@rng`) so that it lands on games the policy can finish.
- **in a game** (the last code fragment loaded, `FRAG`; `GAME_FRAGMENTS`): `game_policies[name]` if present (scyther: the cut
  timing for 1P, the others cut early so the game ends), else START once on the instructions (age 450) and slow A taps
  (results screens). A game that ends by itself with idle players is a draw: the Pokemon Quiz settles it (below).
- **Pokemon Quiz** (fragment 45, a draw's tiebreak after most games): 1P presses the C button of the right answer
  (`QZ_answer`, D_8AB1269A: 0 C-up, 1 C-right, 2 C-down, 3 C-left) and wins the round: 1P is the Champion after enough rounds.
- `stuck:<game>` stops a run whose game does not end (Pichu and Tumbling Togepi need real input; Donphan ends by itself).
