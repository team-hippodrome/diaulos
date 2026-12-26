# Vendored decomp

This directory is the `src/`, `include/` and `lib/ultralib/` of the Pokémon Stadium 2 decompilation,
[team-hippodrome/pokestadiumgs](https://github.com/team-hippodrome/pokestadiumgs), with the port's changes edited in
place (marked `PORT` where they are port-only).

Last synced with: `5815e53` (`master`, decomp PR #2851)

The decomp's GB Tower fragment (`src/fragments/gb_tower_emulator/`, decomp PR #2798) keeps its Game Boy CPU, LCD and
SGB core as hand-written asm; the port replaces it with a native core,
`src/fragments/gb_tower_emulator/gb_tower_emulator_core.c`.

`README.md` is the decomp's own README.

To sync with a newer decomp commit, three-way merge the decomp's changes since the commit above into this directory,
then update the commit above. Go one decomp PR (first-parent merge on `master`) at a time:

1. `tools/sync_decomp.py --hold-layout <names> <pokestadiumgs> <from> <to>`: merges each changed file (renames followed)
   with the port's copy as "ours"; conflicts keep diff3 markers. It never takes the decomp side of a hunk the port
   changed. `<names>` lists the structs whose host layout differs from the N64's (`tools/layout_diff.py`, first column):
   a function the decomp changed that uses one of them keeps its old text, and so does a changed definition of one of
   them whose field types changed, because the decomp's form may read N64-layout memory (lifted data, blocks allocated
   with N64 sizes) through the struct. Those are listed in `build/sync_held.txt`; append them to `sync_held.txt` here,
   under the step, as follow-ups to port by hand (host-typed, the way the rest of the port is).
2. `tools/sync_resolve_decls.py $(grep -rl '^<<<<<<< port' game)`: resolves the hunks where the decomp only deleted
   lines or only changed declarations, keeping every line the port added. Resolve what is left by hand.
3. Build with `ninja -k 0`. Clashes between the decomp's per-file headers and the port's host-typed prototypes:
   `tools/strip_local_decls.py <port header> <names>` for names the port centralizes (port_types.h, main_pool.h,
   memmap.h); otherwise the decomp header takes the port definition's signature, with a `PORT` note. Calls the decomp
   leaves undeclared (IDO's implicit declarations) get the port's old declaration back.
4. `tools/check_proto_width.py` (libclang) and `tools/audit_width.py <build dir>` on the old and new trees: no new
   declaration/definition width mismatches, and every new pointer/integer warning explained.
5. Build the decomp at `<to>` (`make extract && make rom`), copy its `build/pokestadiumgs-us.map` to
   `tools/lift/decomp_map/` (the tables are regenerated from that copy), then `tools/lift/regen_lift.sh`, `tools/gen_func_table.py`
   and `tools/gen_fragment_entries.py` with `PORT_DECOMP_DIR` pointing at it.
6. Boot to game frame 1540 (`PORT_SHOT_AT=300,600,900,1200,1540 PORT_STOP_AT=1540`) and byte-compare the pictures
   with the same run of the tree before the sync; the boot is deterministic at those frames.

Host-layout exceptions to the hold list: the port allocates these at their host size (GeoNode_Create* use
`sizeof`, the load context and results are host objects), so the decomp's typed code on them is right and they are left
out of `<names>`: the scene-graph nodes in `include/geo.h` (S1_GraphNode, S1_unk_D_86002F34_*, S1_unk_D_8690A610,
S1_unk_func_80011B94, the display object S1_unk_D_86002F58_004_000 and its parts), SceneDirectionalLight,
SceneBackgroundRequest, SceneLoadQueue, SceneLoadContext, SceneLoadResult, and Gfx. Still held: the graph commands
(S1_unk_D_800ABE00_cmd*), the animation context S1_unk_D_800ABCC0*, S1_unk_func_80016B30_arg0,
S1_unk_D_86002F34_000_014 and SceneAnimationBank, which are read from N64-layout data. Display objects that live in
storage the lifter sizes for the N64 (`unsigned char[N64 size]` in lift_data.c, e.g. fragment 53's D_86510010) are
not host objects: code that indexes them stays in the port's form until the lift gives them host-sized storage.

A sync that spans many decomp PRs goes faster names first (2026-12-25: `e1ab762..5815e53`, 307 commits): match the
renamed symbols by address between the ELFs of the two decomp commits, apply the old-to-new names to this directory and
to the merge base alike, check that the objects did not change, then merge. Only real differences are left as conflicts.

The decomp ends `fragment79_37A6E0.c` with `#include "fragment79_380210.c"`; the port compiles the two files separately.
