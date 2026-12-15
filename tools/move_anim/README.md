# Move-animation tests (port vs ares)

`move_anim.py` plays chosen moves in a Free Battle on the port and on the original game in ares, takes pictures of
each move's animation at the same moments on both sides, and ranks the differences. It is meant to be run one Pokémon
type at a time or in parallel processes, then the worst pictures are looked at by eye.

Moves with accepted visual differences from ares (Sand Attack and Sleep Powder) are listed in
[KNOWN_DIFFERENCES.md](KNOWN_DIFFERENCES.md).

## Strict move acceptance

The agreed provisional margin is mean RGB difference **<=6/255**, using the
existing 320x240 VI-border/filter normalization. A replay completing is not a
visual pass. Audit each completed batch with:

```sh
python -I tools/move_anim/audit.py RUN_DIR AUDIT_DIR --threshold 6 --window 60
python -I tools/move_anim/ledger.py LEDGER_DIR --campaign RUN_ROOT AUDIT_ROOT
```

The audit retains nominal and aligned scores and writes images for every
remaining outlier. Timing search stays within the same move and charging/attack
group. It checks actual move-command IDs, animation records, seeds, and semantic
HP/status/moveset/PP snapshots. Shared presentation timeouts block acceptance.
Conditional moves additionally require an actual effect: for example, healing
must increase injured HP, Counter/Mirror Coat must deal damage, and Snore must
deal damage while asleep. Metronome and Sleep Talk require a called animation.
The ledger lists all 251 moves, including missing coverage, and rechecks semantic
evidence instead of trusting an older audit's pass flag.

After saving an audit for a complete replay, the audit command deletes raw port
and ares PNG/PPM captures by default. It preserves scores, state and sync logs,
routes, provenance, and outlier comparison panels. `capture-retention.json`
records the cleanup. Add `--keep-captures` when debugging needs the original
images; otherwise regenerate a targeted capture to re-audit it. Shared reference
symlinks are left to their owner's cleanup policy. Incomplete replays retain
their captures for diagnosis. Run the audit after each case, rather than waiting
for a full campaign, to keep storage bounded by active cases.

Use route headers `@hp1 50` / `@hp2 50` to start a side at a percentage of maximum
HP, and `@status1 3` / `@status2 3` for three sleep turns. These fixtures are
applied once, before copying active battle rows, on both implementations. They
are test inputs, not gameplay fixes. Counter and Mirror Coat need an attacking
COM moveset rather than Splash. Sleep Talk needs another usable move in its set.
Review unsupported or unsuccessful contexts explicitly; identical failure
screens cannot establish successful move coverage.

Generate isolated prerequisite-aware routes with
`python -I tools/move_anim/verification_routes.py ROUTE_DIR [MOVE ...] --seed 1`.
Omitting moves generates all 251, including Splash. The manifest records every
fixture. Run these through `tools/screen_diff/run.py`; generated fixtures still
require successful effect and visual verification.
`@effect_clock_ready 0` additionally synchronizes the render clock when the
move's first asset load completes. The reset refreshes frame derivatives and
invalidates both actors' curve/event update timestamps on both implementations;
it preserves their animation frames. This prevents the clock jump from
accidentally skipping a model update when a cached timestamp equals the new
clock. It is a comparison fixture, not a gameplay load delay.
For validation of a particular build, add `--port-binary PATH` to the ledger
command. Only campaigns whose provenance records that exact SHA-256 may pass;
an unfiltered historical ledger does not establish coverage of the latest build.

New `Q` records additionally compare active species/types, transformed moves and
PP, stat stages and original/current stats when both logs contain them. Transform
requires copied species and moves in those records; it does not use the ordinary
move-animation record. Charging hit turns synchronize at `record1`, because Dig
can execute its attack without entering the `anim1` presentation hook. Reference
windows now overlap between checkpoints, avoiding four-frame sampling gaps.

Acceptance covers the move animation and matching post-move battle state. With
timestamped `S` records, only frames after a completed execution-to-command-menu
interval are excluded from the visual gate. Both sides must complete that
interval and match state. Excluded frames, full-clip scores and duration deltas
remain in `audit.json`; actual animation frames cannot align to reference menu
frames. Untimestamped historical captures retain the full-clip gate. A missing
end boundary remains unresolved, including moves ending at a different prompt.
CPU command timestamps include an eight-VI display tail in animation scope:
the reference can still present queued move display lists after the CPU asks
for the next command. Frames beyond that tail remain forbidden menu donors.
Use `--scope clip` to audit every checkpoint explicitly.

For a verified earlier visual boundary, enable `PORT_XCHECK_VISUAL=1` and
`ARES_REF_VISUAL=1` on a paired run. The read-only probe emits `visual_end` only
after both actors finish the same move, some visual work was observed, and all
effect update/draw callbacks, scripts, pending dispatches, particles and spawn
queues have drained. The audit keeps eight additional VI frames for display
latency. It uses that boundary only when every execution has a paired drain and
matching final command state; otherwise it retains the existing scope. Later
faint/replacement presentation remains visible in full-clip scores and retained
outlier panels, but is outside the completed move's visual gate. Actual move
frames cannot align to those later reference frames.

Replacement menus require paired `party` (input ready) and `party_choice`
(accepted selection) timestamps. Only that closed interactive interval is a
menu; both sides must still reach matching final command state. The transition
before input is ready and switch/send-out presentation after selection remain
in scope unless the paired visual-drain boundary above already completed the
move. Missing choice timestamps keep the interval in scope, and an
animation checkpoint cannot align to a reference party-menu frame.

For repeated isolated fixtures, `SCREEN_DIFF_ARES_BOOT_CACHE=MANIFEST.json` can
resume a reference state before battle initialization. Independently compare a
cached control with a fresh boot before using it. The manifest locks the state,
reference binary, ROM, input prefix and seed by hash; mismatches fail rather than
silently reusing the cache. Original scripts and restored frame coordinates are
retained alongside the shifted script and raw cached logs. SRAM and Transfer Pak
fixtures cannot use this cache.

Isolated routes also declare `@effect_clock 0` with `@rng`. This resets the global
render counter at each move presentation on both sides, alongside the existing
presentation RNG resets. Scrolling texture callbacks use this counter directly;
the independent natural-clock Screech control differed by six render frames
(2188 versus 2182), which a camera-preserving timing search could not remove.
The controlled-clock replay reduced its maximum from 7.760 to 3.622/255 without
changing measured R/A/E/V/S/Q streams. This controls a test input; it does not
change ordinary gameplay or establish real-time pacing parity. `K` records retain
the incoming counter and requested reset, and natural-clock controls are retained.

`Q` records include five volatile flag bytes at battle-row offsets 0xD..0x11.
Nightmare requires a sleeping target and a newly set Nightmare bit (0xD bit 0);
its first residual damage can occur on the following turn. Sketch has a special
expected outcome: the original Stadium 2 ROM's command 61 at 0x8412D2D4 clears
last-move bookkeeping and presents the move, without copying anything. Its audit
requires unchanged moves, PP consumption, the actual animation and matching end
state, and records `original_game_no_copy` explicitly.

For targeted camera debugging, set `PORT_XCHECK_CAMERA=1` and `ARES_REF_CAMERA=1`
with the existing xcheck log variables. `C` records contain FOV, eye and target
float bit patterns for both cameras at the same update boundary.

## One-time setup (cloud container)

1. Build the port (see [docs/BUILDING.md](../../docs/BUILDING.md)) and ares with the reference
   driver: `tools/ares_ref/build.sh <work dir>` (about 10 minutes; needs `mesa-vulkan-drivers libvulkan-dev` for
   paraLLEl-RDP). `ares_ref` must be rebuilt after any change to `tools/ares_ref/ares_ref.cpp`.
2. A virtual display for the port: `nohup Xvfb :99 -screen 0 1280x1024x24 &` and `export DISPLAY=:99`.
3. Environment: `ROM` = the Pokémon Stadium 2 (USA) .z64 (plain or debug-menu patched), `ARES_REF_BUILD` /
   `ARES_REF_SRC` = the ares build and source directories, `PORT_BIN` = `build/diaulos`, `SDL_AUDIO_DRIVER=dummy`.
   Python needs numpy and Pillow.

## One-time setup (macOS)

The build, `run.py` and `ares_ref` have macOS paths (Plethron's): the port renders with Metal and its screenshots
read the Metal screen back (Retina sizes are scaled down by `compare.py`), and `ares_ref` loads MoltenVK from an
installed ares.app. Apple Silicon passes variadic arguments on the stack, so a declaration without `...` of a
function defined with one (or the other way round) breaks only there: keep declarations exactly as defined.

1. Tools: Xcode command line tools, then
   `brew install cmake ninja python sdl3 libpng glew libzip nlohmann-json tinyxml2 spdlog` and
   `python3 -m pip install numpy pillow`.
2. Build the port: `cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo && ninja -C build`.
3. ares: `brew install --cask ares-emulator` (only for its MoltenVK, `run.py` points `DYLD_LIBRARY_PATH` at
   `/Applications/ares.app/Contents/Frameworks`), then `tools/ares_ref/build.sh ~/ares_ref`, which gives
   `ARES_REF_BUILD=~/ares_ref/build` and `ARES_REF_SRC=~/ares_ref/ares`.
4. No Xvfb: `run.py` hides the port's window. Run from a logged-in desktop session (a Terminal on the Mac), not a
   bare SSH login, because the port still opens a (hidden) Metal window.
5. Environment as above (`ROM`, `ARES_REF_BUILD`, `ARES_REF_SRC`, `PORT_BIN=build/diaulos`).

All types, one report and one set of contact sheets per type (`--jobs` about half the performance cores: each batch
runs one game at a time, one core each):

```
for T in FIRE WATER GRASS ELECTRIC ICE FIGHTING POISON GROUND FLYING PSYCHIC BUG ROCK GHOST DRAGON DARK STEEL NORMAL; do
    python3 tools/move_anim/move_anim.py run ~/ma/$T $T --jobs 4
    python3 tools/move_anim/sheets.py ~/ma/$T ~/ma/sheets/$T
done
```

Scores from Metal are close to but not the same as OpenGL's (cloud container): compare moves with each other within
one machine's run, not across machines.

Never commit the pictures or anything taken from the ROM.

### macOS

Install the build dependencies and image tools, then build both binaries:

```sh
brew install glew libzip tinyxml2 nlohmann-json pkgconf sdl3
brew install --cask ares-emulator
python3 -m venv build-tools
build-tools/bin/pip install cmake ninja numpy Pillow
export PATH="$PWD/build-tools/bin:$PATH"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_PREFIX_PATH=/opt/homebrew \
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build -j 6
ARES_REF_JOBS=6 tools/ares_ref/build.sh build/ares
export ROM='/absolute/path/to/Pokemon Stadium 2 (USA).z64'
export SDL_AUDIO_DRIVER=dummy PORT_AUDIO=0 PORT_SAFE_MODE=1
python -I tools/move_anim/move_anim.py run build/comparisons/pilot EMBER --jobs 1
```

`PORT_SAFE_MODE=1` selects Metal on macOS. Each battle has its own settings, save and capture directories, so the
comparison jobs can run concurrently. `PORT_AUDIO=0` disables the port audio engine for this visual comparison;
keep that setting consistent between batches. Ares uses the original ROM with the same deterministic battle hooks.
Start with `--jobs 5` on a 10-core, 16 GB Mac and check the pilot's sync logs before starting the full set.
The runner exits unsuccessfully if either game process or report generation fails, captures or sync records are
missing, or the sides time out at different sync points. Each batch writes `validation.json` with the capture counts,
successful sync counts, timeout indices, and completion status. Matching timeouts can be expected for moves that fail
on both sides. Completion alone does not establish visual parity. Review sync counts, phase/RNG logs and the actual comparison pictures.
If the port crashes, its existing captures are retained and ares still runs. Other batches continue, the final report
marks missing pictures, and `<out>/failures.json` lists failed batches. The campaign exits unsuccessfully after
writing that report. Generate contact sheets even for a failed campaign to review the available paired captures.

For a fixed-port replay against preserved reference captures, run
`python -I tools/screen_diff/run.py ORIGINAL.route EXISTING_RUN --reuse-ares`. This runs the port and validates both
sides, retaining the existing ares captures and logs. Use the exact same route, ROM and reference configuration; keep
a separate output directory with a copy of the reference data to preserve the baseline.
The runner disables screenshot-based early termination: an unchanged screen can be a legitimate wait for a shared
6000-retrace sync timeout (Metronome). Process timeouts and the capture/sync validation still detect incomplete runs.
A checkpoint exactly on a sync point is captured on the next port route tick, after the wait has ended.

## Running a type

```
tools/move_anim/move_anim.py list FIRE                  # the moves that will be played
tools/move_anim/move_anim.py run /tmp/ma_fire FIRE      # both games, then the report
tools/move_anim/move_anim.py run /tmp/ma_fire FIRE --ares-only   # only ares (e.g. while the port cannot battle)
```

Moves can also be named one by one (`EMBER 53 fire_blast`). NORMAL has 109 moves: split it into id ranges (`move_anim.py list NORMAL`, then name the moves). Each batch of four moves is one battle: about 5 minutes of
ares to reach the battle plus about 2 minutes per move, and less for the port. `--jobs N` runs N batches at once
(default 2; each takes about one core per game).

## What it does

- Route: `tools/screen_diff/routes/free_battle.route`'s input to the battle's start (1P: Arbok, COM: Alakazam,
  Rental Only), then per move: a sync point at the command menu (the first one too, so that both games show the menu
  and its idle camera shots for the same time: their cycle carries over into the next turns' cameras), A (Battle) and
  the move's C button 120 frames later, a sync point at "<user> used <move>!", and a picture every 15 frames for 540
  frames.
- Hooks (same rules in `src/port/xcheck.c` and `tools/ares_ref/ares_ref.cpp`): every 1P Pokémon gets the batch's four
  moves and every COM Pokémon only Splash; every move hits (`@hit`: the hit check's accuracy roll counts as 0, so a
  move still fails only for its own reasons, such as Dream Eater on an awake target); the battle's random seed is
  fixed, and guRandom and the camera LCG restart at each move, so particles and camera choices match.
- Moves that would derail the next turns (charging, recharge, switching, self-KO, multi-turn locks) go last in their
  batch; charging moves get a second capture (`_hit`) for the attack turn.

## Reading the results

- `<out>/<batch>/run.log`: "sync points reached n/m" per side. A timeout means the move did not play on that side
  (for example "But it failed!" against Splash, such as Dream Eater or Counter). Only a timeout on the port side alone
  is a port problem. A port that hangs (its picture stands still for 30000 retraces, `SCREEN_DIFF_PORT_HANG`) is
  stopped by `run.py`, which adds a `*** hang` line to `port.log` and keeps the pictures taken before it; `sheets.py`
  lists hangs at the top of `summary.md` like crashes.
- `<out>/report/report.md`: every picture, worst first, with score (mean RGB difference 0-255), the ares frame offset
  that matched best, and hints (missing content, colour shift, blur, timing). `<out>/report/cmp/*.png` shows
  port | ares | difference.
- For suspected timing drift, generate a separate aligned report with
  `python -I tools/screen_diff/compare.py ALIGNED_REPORT RUN_DIR --timing-window 60`. It searches existing captures
  within 60 route frames of each checkpoint, restricted to the same move and charge/attack turn. The report retains
  `nominal_score`, the chosen offset and an explicit timing-alignment hint. Keep the strict report as well: alignment
  diagnoses rendering separately from timing; it does not establish timing parity or full battle-state equality.
- Report per move: the worst picture, what differs (missing particles, wrong colour/blend, wrong position, camera,
  timing), and whether it repeats across moves (the same effect type usually shares one cause).
- Two ares runs of the same batch drew the same random numbers and reached the sync points at the same frames; 1702
  of 1728 ares frames were identical and 26 differed (score up to 12). A score that low on a single picture can be
  ares's own run-to-run noise: look for differences that last over several pictures.
- `tools/move_anim/sheets.py <out> <dest>` turns a report into one contact sheet per move (`<dest>/<id>_<NAME>.jpg`:
  the port | ares | difference pictures every 45 frames, each labelled with its frame and score) and `<dest>/summary.md`
  (each move's worst picture and its scores by frame, and the runs' sync lines). This is what a per-type review reads.
- When sharing a finding, show `compare.py`'s `cmp/<batch>__<label>.png` (port | ares | difference, red where they
  differ) rather than a lone port or ares screenshot.
