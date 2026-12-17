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
- `qz_right` / `qz_wrong` (Pokemon Quiz, fragment 45: the Park's 1P Quiz and Earl's Academy tests): every 60 frames the C
  button of the answer is tapped, then A in the middle of the period (rules pages, next question, results).
  `qz_right` taps the right one (`QZ_answer`, D_8AB1269A: 0 C-up, 1 C-right, 2 C-down, 3 C-left), `qz_wrong` the one after
  it. No stop condition: end the run with `--max-frames`. Checked against replays `academy_quiz_perfect` (prefix: the
  recording up to frame 3000, `--env PORT_BOOT_SCENE=state:6`, 6400 frames; boot scene header comes from the env) and
  `quiz_1p_level_back` (prefix up to frame 8960, 5200 frames): same functions reached in the instrumented build
  (1167 and 1560); `qz_wrong` reproduces the recording's pad presses exactly up to the point where the replay's hand-written
  tail (DOWN, A: the That's-it menu's Change level) starts.
- `champ_slowquiz`: `champion_v1` (below) with a quiz policy that gives the first tiebreak question no answer until 1350
  frames after the quiz fragment loaded (the question times out: nobody right, next question), then answers right as 1P
  (replay `minigame_champion_quiz_timeout`; prefix: the route up to the first select-screen taps, frame 6480,
  `--env PORT_PADS=4 PORT_XCHECK_RNG=3`). The select-screen taps land on other frames than in the replay, so the games
  rolled after the first differ; all 65 fragment 45 functions the replay reaches are reached too.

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
- `champ_prize`: `champion_v1` for a long run (the default 7 tokens, 1P the winner; pass `--env PORT_PADS=4`) that on the
  podium's prize message first enters the 30-press button code of fragment 63 (`PRIZE_CODE`, D_87E1A180 and D_87E1A1BC, both
  R R R R L L L L L L L R L L L L L L L L L R R R R R R R L L, read by `func_87E07CD0` while `func_87E09F20` shows the prize message) on 1P, then taps A.
  With a Game Boy cartridge in port 1 (`PORT_GB_ROM`, `PORT_GB_SAVE`) the prize goes to the cartridge (select screen
  states 5-7, `func_87E085CC` outcomes 0-3). The second code table (D_87E1A1BC) holds the same 30 presses, so one entry
  completes both codes (`func_87E07CB0` and `func_87E07C90`).
- `BOT_SELSHIFT=n` (any `champion_*` / `champ_prize` policy): frames added to the select screen's tap clock, which changes when
  the die is thrown and so the games the seed rolls; try a few values for a run whose games the policy can all finish.
  `BOT_PLAYALL=1` (`champion_v1`): 1P also plays Pichu's Power Plant (Tumbling Togepi still never ends with idle humans).
- One human with three COMs (`champ_one`, `PORT_PADS=1`): `shift_search.py --greedy` keeps, per round, the shift that leaves 1P
  furthest ahead (1P wins only the games it plays; the COMs decide the rest, and a draw, hence a Pokemon Quiz, is rare).
- Since fix/minigame-winner-flag the games' winners decide the rounds (the Pokemon Quiz only settles real draws), so a run
  where every player idles is no longer all quizzes: record the games the run should have by looking at the rolled games.

## Prefixes kept in the repository

`tools/bot/prefix/<replay>.route` is the route that plays the menus up to where a bot-played replay hands over to the
bot (`tools/screen_diff/run.py <route> OUT --emit-rec`, then `bot.py --prefix OUT/port.rec`; a `@save` route also leaves
`OUT/port.flash`, which the bot run must start from: `--env PORT_FLASH_FILE=<a copy of it>`). The finished replay is a plain
recording of the prefix and the bot's pads: `academy_medal_elite4` (`qz_right`, 7000 frames, cut after the medal ceremony).

