# Decomp link map

`pokestadiumgs-us.map` is the GNU ld link map of the decomp build at `71c7527` (decomp PR #2823). The vendored `game/`
is synced with a later commit (`game/UPSTREAM.md`), but the decomp PRs since then only added comments, so the map is
the same. It holds section and symbol names, addresses and sizes
only, nothing from the ROM. The generated tables in `src/port/generated/` are built from it
(`tools/lift/regen_all.sh`), so they can be regenerated, here or by the Lift tables workflow on GitHub, without
building the decomp and without a ROM.

Update it with every decomp sync (UPSTREAM.md step 5): build the decomp at the new commit (`make extract && make rom`,
md5-matching), copy its `build/pokestadiumgs-us.map` here, and run `tools/lift/regen_all.sh` plus
`PORT_DECOMP_DIR=<decomp checkout> tools/gen_fragment_entries.py`.

`keep-labels-from.map` is the map of the last decomp before upstream's data migration (#2791, `edc73b6` + PR #2798).
The migration drops data labels and adds new ones; `tools/lift/regen_lift.sh` keeps that older map's data cuts
(`tools/lift/keep_labels.py`) so the lifted storage stays cut where the port's declarations expect it. Keep the file
as it is on later syncs while the ROM stays byte-identical.
