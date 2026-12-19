# Replay coverage ("evidence")

Goal: a number for how much of the game the stored replays (`replays/`) actually run, with the list of what they do
not, and a way to see what keeps the rest unreached. Ported from Stadion's `tools/evidence/` (replay mode only).

The headline is **functions reached / total**: a function is reached when its llvm-cov execution count is above 0 in
the merged profile of the runs; the total is the number of functions the static call graph (`callgraph.py`) finds in
`game/src/`. Lines and branches are llvm-cov's over the same files.

There are two headline rows:

- **proven**: reached by runs that count as proven. A run is proven when it ends cleanly in the instrumented build
  (`run_status.json` status `ok`: stop frame reached, exit 0, no crash, freeze or timeout, and no `[timg] bad` /
  `[dma-bad]` line) **and** it is OK in the normal build (`verify.py`, with `report.py --verified verify.json`). Without
  `--verified`, only the coverage build is checked. `--include-not-ok` ignores the status.
- **reached (all runs)**: every run, whatever its status.

Run files are compressed with zstd (gzip before Python 3.14), about a tenth of the plain size; `zfile.py` reads either form, so older runs with plain `coverage.json` and `calls.txt` still work. To look at one by hand: `zstd -dc coverage.json.zst | less`.

Functions reached only by runs that did not end cleanly are listed in `UNREACHED.md` and `coverage.json`
(`reached_only_by_not_ok`).

## Pieces

| step | tool | output |
|---|---|---|
| instrumented build | `cmake -S . -B build-evidence ... -DCMAKE_PROJECT_INCLUDE=$PWD/cmake/evidence.cmake` | the port with every `game/src/` file compiled with `-finstrument-functions` and clang source coverage, the hook runtime `src/port/evidence/evidence_rt.c`, `compile_commands.json`. An ordinary build does not include `evidence.cmake` and is unchanged |
| one replay | `run.py <out> --rec R.rec` | `coverage.profdata`, `calls.txt.zst` / `seq.txt.zst` (raw call data), `coverage.json.zst` (per function: count, callers, call paths), `run_status.json` (ok / early_exit / crash / freeze / timeout), `port.log` |
| all replays | `run_all.py <out>` | every entry of `replays/replays.txt`, in parallel, into `<out>/runs/<name>/`, then `report.py` |
| the headline | `report.py <runs dir>... [--verified verify.json]` | `COVERAGE.md`, `coverage.json`, `UNREACHED.md`: the proven and the all-runs headlines (functions / lines / branches), the replays by build, the runs that crashed, froze or timed out, a per-file table, the unreached functions |
| normal-build check | `verify.py <out> [names]` | each replays.txt entry on `build/diaulos` (not instrumented), every frame drawn (`PORT_RENDER_EVERY=1`), fresh settings and save copies; `verify.json` (name to OK / CRASH / FREEZE / BADADDR / TIMEOUT / EARLY_EXIT / SKIPPED) and `verify_details.json` |
| static call graph | `callgraph.py build-evidence callgraph.json` | functions (file:line, comment), edges `call` / `table` (function-pointer table) / `ref` (address taken); the denominator of the headline |
| what keeps code unreached | `frontier.py callgraph.json <binary> <out> <runs>...` | gates (a reached caller, an unreached callee), the branch side never taken before the call with its source text and class, how many unreached functions each gate holds back; `--build build-evidence` also proposes `run.py --set` values for plain conditions |
| what can never run | `reachability.py` (+ `unreachable.txt`) | classifies every unreached function: unreachable (no references, stubs, only dead callers, fragments nothing loads, ledger/override), reachable (a C chain from reached code), unsure (only a ROM table slot, callback stub or fragment entry); writes `unreachable.json`, `UNREACHABLE.md`, `unsure.md`; `report.py --unreachable` then prints the proven share of reachable code as a second headline |
| shared target list | `targets.py build <frontier dir>`, then `list`, `claim`, `reached`, `dead`, `note` | one entry per frontier gate plus one per file for unreached functions with no gate; status, owner, route and findings survive rebuilds; writes TARGETS.md next to the ledger (default scratch/replay-coverage/targets/targets.json, or $EVID_TARGETS) |
| batches | `compact_runs.py <out> <runs>...` | merges the runs' counters into `<out>/merged.profdata` and drops the raw files; `frontier.py`, `covdiff.py` accept that dir like a run dir |
| what a lever adds | `covdiff.py <binary> <out.md> --base <runs>... --new <runs>...` | functions and source lines only the new runs reached |
| a new route | `mkrec.py out.rec "1720 A" "1900 DOWN" ... [--end N]` | a recording with the same header as `replays/*.rec` (game audio, load waits, paced logo hold, Transfer Pak timing) |
| plain regression | `tools/run_replays.py` | OK / DIFF / BADADDR / FREEZE / CRASH / TIMEOUT per recording with the ordinary build (`build/diaulos`), picture references optional |

macOS uses `xcrun llvm-profdata` / `xcrun llvm-cov`; elsewhere `llvm-profdata` and `llvm-cov` (or `-NN` suffixed)
from `PATH`. `LLVM_PROFDATA`, `LLVM_COV` and `NM` override the paths. Run the scripts as `python3 -I tools/evidence/<x>.py`.

## Commands

The ROM is read at runtime (never copied into the repository): `export ROM=/path/to/baserom.z64`.

```sh
# 1. the instrumented build (~10-15 minutes the first time; Release, Ninja, clang)
cmake -S . -B build-evidence -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_PROJECT_INCLUDE=$PWD/cmake/evidence.cmake
cmake --build build-evidence --target diaulos
#    PORT_EVID_FILES=<regex> (cache variable, default game/src/) narrows what is instrumented, e.g. -DPORT_EVID_FILES=game/src/battle/

# 2. the static call graph (the total)
python3 -I tools/evidence/callgraph.py build-evidence /path/to/out/callgraph.json --jobs 8

# 3a. one replay
python3 -I tools/evidence/run.py /path/to/out/run1 --rec replays/free_battle.rec --bin build-evidence/diaulos
# 3b. every replay of replays/replays.txt, 4 at a time, then the report
python3 -I tools/evidence/run_all.py /path/to/out/all --jobs 4 --callgraph /path/to/out/callgraph.json
#     --all also runs the "long" entries; names select entries; --timeout SECONDS bounds one run; no pictures unless
#     --render (--render-every 1 draws every frame)
# 3c. the normal-build check of the same entries, then the proven headline
python3 -I tools/evidence/verify.py /path/to/out/verify --jobs 3 [names]       # needs build/diaulos (cmake --build build)
python3 -I tools/evidence/report.py /path/to/out/all/runs --callgraph /path/to/out/callgraph.json \
        --verified /path/to/out/verify/verify.json --out /path/to/out/report
#     the debug_* entries need the debug-flag ROM: run_all.py/verify.py on a separate pass with --rom

# 4. the report of any runs (run.py or run_all.py output below the given dirs)
python3 -I tools/evidence/report.py /path/to/out/all/runs --callgraph /path/to/out/callgraph.json --out evidence
#     -> evidence/COVERAGE.md, evidence/coverage.json, evidence/UNREACHED.md

# 5. what keeps code unreached
python3 -I tools/evidence/frontier.py /path/to/out/callgraph.json build-evidence/diaulos /path/to/out/frontier \
        /path/to/out/all/runs/*
```

Logs and experiment output belong in `scratch/<task>/` (see the workspace layout), never in the repository; the
build trees in `build-*/` are gitignored.

## Milestone check: proven coverage

A milestone number is the functions reached by replays that end cleanly in two builds: the instrumented coverage build
with every frame drawn, and the ordinary build (`build/diaulos`) with every frame drawn. It is slow (about 5 minutes for a
battle replay), so it is not part of ordinary runs. The default `run_all.py` and `report.py` rendering and headline stay
as above; only the milestone uses these commands. Paths: `$V` = the scratch folder for the pass, `$ROM` = the base ROM.

```sh
# 1. coverage build, every frame drawn (the debug-flag entries are not in this pass: see step 4)
python3 -I tools/evidence/run_all.py $V/proven/evidence --jobs 3 --render-every 1 \
        --callgraph $V/callgraph.json <names, default all non-debug entries>
# 2. normal build, every frame drawn: name -> OK / CRASH / FREEZE / BADADDR / TIMEOUT / EARLY_EXIT / SKIPPED
python3 -I tools/evidence/verify.py $V/proven/verify --jobs 3 <same names>
# 3. the proven headline (status ok AND normal-build OK), next to the all-runs headline; the status filter is on by default
python3 -I tools/evidence/report.py $V/proven/evidence/runs --callgraph $V/callgraph.json \
        --verified $V/proven/verify/verify.json --out $V/proven/report
# 4. the debug-flag entries (debug_menu, debug_backup_editor) on their own ROM, then add them to step 3's report
python3 -I tools/evidence/run_all.py $V/proven/evidence-debug --rom <debug_flag.z64> --render-every 1 --all --no-report debug_menu debug_backup_editor
python3 -I tools/evidence/verify.py $V/proven/verify-debug --rom <debug_flag.z64> debug_menu debug_backup_editor
python3 -I tools/evidence/report.py $V/proven/evidence/runs $V/proven/evidence-debug/runs --callgraph $V/callgraph.json \
        --verified $V/proven/verify/verify.json --verified $V/proven/verify-debug/verify.json --out $V/proven/report
```

`report.py` writes both headlines (proven, reached over all runs), the replays by build (ok in both, failing only in the
coverage build, failing only in the normal build, failing in both, with signal and frame where the crash gives them),
and the functions reached only by runs that did not end cleanly.

## How a run ends and what is kept

`run.py` runs the game the way `tools/screen_diff/run.py` does (hidden window, max speed, `PORT_STOP_AT` = the stop
frame, a fresh `SHIP_HOME`, own copies of the flash and cartridge saves, `PORT_GB_RTC=0`) plus
`PORT_EVID=<out>/calls.txt` and `LLVM_PROFILE_FILE=<out>/coverage.profraw`. The port ends runs with `_exit`, which
skips the profile runtime's exit hook, so the port's exit paths call `Port_EvidenceFlush`
(`src/port/DiaulosPort.h`; a no-op in an ordinary build) before they leave: the clean quit at the end of `RunGame`
(`PORT_QUIT_AT`, a window close), `PORT_STOP_AT`, the freeze exit (`PORT_EXIT_ON_FREEZE`) and the crash handlers. The
runtime also dumps every `PORT_EVID_DUMP_EVERY` frames (300), so a run killed at its timeout keeps what it ran up to
the last dump, and it hooks the fatal signals itself.

`run_status.json` classifies the end: `ok` (stop frame reached, exit 0, no `[timg] bad` / `[dma-bad]` line), `badaddr`
(otherwise ok, but with such lines: `bad_lines`, `bad_first`), `early_exit` (exit 0 without reaching the stop frame),
`crash` (a `*** crash` line, exit above 128), `freeze` (exit 3 from `PORT_EXIT_ON_FREEZE`), `timeout`.

`run.py` and `run_all.py` draw no pictures by default (`PORT_NO_RENDER=1`): the game still builds and walks every
frame, so the frames and the coverage are the same (checked function for function), for about half the CPU, and
`run_all.py --jobs` defaults to all cores. Twelve replays took 119 s at ten at once against 174 s with pictures.
Without pictures there is no freeze check, so a hang ends at the run's time limit (`time_limit` in `run_status.json`):
`--timeout`, else 3x the replay's time in the last pipeline (the `select_replays.py index`), capped at 60 s +
frames / 50 (`tools/replay_timeouts.py`). `--render` draws pictures as before (the port's default, every tenth frame at
max speed; the old `max(600, frames / 8)` limit and the freeze check apply), `--render-every N` implies it, and
`--shots` in `run.py` turns them on too. `--render-every 1` draws every frame. `verify.py` always draws every frame (`PORT_RENDER_EVERY=1`, `--render-every N` overrides). See "Milestone
check: proven coverage" below.

Extra environment goes on the command line: `run.py out --rec R.rec PORT_GB_ROM=gb/yellow.gb PORT_GB_SAVE=gb/y.sav`
(a save is copied into the run dir first: the game writes it back). `--flash FILE` starts from a Stadium 2 flash image.
`--set "Fn[#n][@exit]:sym[*][+off]:size[|]=value"` forces a condition in memory at entry of `Fn`
(`evidence_rt.c`, `PORT_EVID_SET`), `--call "AtFn:Target:ret:args"` calls a function nothing in the game calls
(`PORT_EVID_CALL`, `--call-fork` for a child per call); a forced run is no longer one the game produced itself.

## Reading the numbers

- Functions that the linker removed (never referenced) or that clang inlined everywhere still count in the total when
  the call graph defines them: they show up as unreached, which is the right answer for "no replay runs this code".
- `calls.txt`/`coverage.json` describe the instrumented functions seen at run time, with the instrumented caller on the
  shadow stack and the return-address function (names code that dispatches through a pointer). `ctx` in those records
  is `f<frame>` of the call.
- Functions with the same name in several files (static helpers) count once, in the call graph and the report alike.
- An instrumented build is slower and its timing differs from the plain one: a replay that depends on frame-exact
  timing may diverge (`early_exit`, `freeze`); `tools/run_replays.py` on the plain build is the arbiter of that.

## Checking a change with only the replays that reach it

`tools/select_replays.py` maps a diff to the functions it changed and runs just the replays whose coverage (from a
pipeline's `coverage.json` files) reaches them, plus a small smoke set: minutes instead of the ~2 hours of all replays.

```sh
# once per pipeline run: replay -> functions index (default: the newest scratch/replay-coverage/verify/pipeline*)
python3 -I tools/select_replays.py index [--pipeline DIR]
# what would run for a branch / a PR (merged or open) / named functions
python3 -I tools/select_replays.py plan --base origin/main
python3 -I tools/select_replays.py plan --pr 384 --repo team-hippodrome/diaulos
# run it: 6 at a time on the normal build (build/diaulos), pass/fail and the time taken
python3 -I tools/select_replays.py run --base origin/main [--jobs 6] [--budget 300] [--port-bin build/diaulos]
# the same on the instrumented build, confirming the changed functions were hit
python3 -I tools/select_replays.py run --pr 384 --evidence --bin build-evidence/diaulos
```

Picks by greedy set cover (changed functions covered per estimated second, `--cover 2` replays per function by default)
and, with `--pr N`, every replay whose `replays.txt` comment cites "PR N". The plan lists changed functions no replay
reaches (new functions, code no route gets to). Changes to structs, tables, macros and prototypes are traced to the
functions that use the names; changes in `src/` C++ or libultraship have no function map and run a bigger smoke set.
Limits: function granularity (a reached function's changed branch may not run), the index reflects the pipeline it
came from, the estimates assume an idle machine (`--solo-scale` adjusts). Cartridge dumps and saves are looked up in
this checkout, else the main checkout (`--replay-dir`, `--gb-dir`), debug-menu replays need `--debug-rom`.
