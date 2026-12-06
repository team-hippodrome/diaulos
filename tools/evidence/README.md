# Replay coverage ("evidence")

Goal: a number for how much of the game the stored replays (`replays/`) actually run, with the list of what they do
not, and a way to see what keeps the rest unreached. Ported from Stadion's `tools/evidence/` (replay mode only).

The headline is **functions reached / total**: a function is reached when its llvm-cov execution count is above 0 in
the merged profile of all runs; the total is the number of functions the static call graph (`callgraph.py`) finds in
`game/src/`. Lines and branches are llvm-cov's over the same files.

## Pieces

| step | tool | output |
|---|---|---|
| instrumented build | `cmake -S . -B build-evidence ... -DCMAKE_PROJECT_INCLUDE=$PWD/cmake/evidence.cmake` | the port with every `game/src/` file compiled with `-finstrument-functions` and clang source coverage, the hook runtime `src/port/evidence/evidence_rt.c`, `compile_commands.json`. An ordinary build does not include `evidence.cmake` and is unchanged |
| one replay | `run.py <out> --rec R.rec` | `coverage.profraw`, `calls.txt`, `coverage.json` (per function: count, callers, call paths), `run_status.json` (ok / early_exit / crash / freeze / timeout), `port.log` |
| all replays | `run_all.py <out>` | every entry of `replays/replays.txt`, in parallel, into `<out>/runs/<name>/`, then `report.py` |
| the headline | `report.py <runs dir>...` | `COVERAGE.md`, `coverage.json`, `UNREACHED.md`: functions / lines / branches reached, the runs that crashed, froze or timed out, a per-file table, the unreached functions |
| static call graph | `callgraph.py build-evidence callgraph.json` | functions (file:line, comment), edges `call` / `table` (function-pointer table) / `ref` (address taken); the denominator of the headline |
| what keeps code unreached | `frontier.py callgraph.json <binary> <out> <runs>...` | gates (a reached caller, an unreached callee), the branch side never taken before the call with its source text and class, how many unreached functions each gate holds back; `--build build-evidence` also proposes `run.py --set` values for plain conditions |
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
#     --all also runs the "long" entries; names select entries; --timeout SECONDS bounds one run

# 4. the report of any runs (run.py or run_all.py output below the given dirs)
python3 -I tools/evidence/report.py /path/to/out/all/runs --callgraph /path/to/out/callgraph.json --out evidence
#     -> evidence/COVERAGE.md, evidence/coverage.json, evidence/UNREACHED.md

# 5. what keeps code unreached
python3 -I tools/evidence/frontier.py /path/to/out/callgraph.json build-evidence/diaulos /path/to/out/frontier \
        /path/to/out/all/runs/*
```

Logs and experiment output belong in `scratch/<task>/` (see the workspace layout), never in the repository; the
build trees in `build-*/` are gitignored.

## How a run ends and what is kept

`run.py` runs the game the way `tools/screen_diff/run.py` does (hidden window, max speed, `PORT_STOP_AT` = the stop
frame, a fresh `SHIP_HOME`, own copies of the flash and cartridge saves, `PORT_GB_RTC=0`) plus
`PORT_EVID=<out>/calls.txt` and `LLVM_PROFILE_FILE=<out>/coverage.profraw`. The port ends runs with `_exit`, which
skips the profile runtime's exit hook, so the port's exit paths call `Port_EvidenceFlush`
(`src/port/DiaulosPort.h`; a no-op in an ordinary build) before they leave: the clean quit at the end of `RunGame`
(`PORT_QUIT_AT`, a window close), `PORT_STOP_AT`, the freeze exit (`PORT_EXIT_ON_FREEZE`) and the crash handlers. The
runtime also dumps every `PORT_EVID_DUMP_EVERY` frames (300), so a run killed at its timeout keeps what it ran up to
the last dump, and it hooks the fatal signals itself.

`run_status.json` classifies the end: `ok` (stop frame reached, exit 0), `early_exit` (exit 0 without reaching the stop
frame), `crash` (a `*** crash` line, exit above 128), `freeze` (exit 3 from `PORT_EXIT_ON_FREEZE`), `timeout`. The
default timeout is `max(600, frames / 8)` seconds; instrumented runs are slower than plain ones.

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
