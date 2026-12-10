# tools/lift

The data lifter's generator and its checks. `regen_all.sh` / `regen_lift.sh` regenerate `src/port/generated/lift_data.c`
(the CI "Lift tables" workflow runs them); never edit the generated files by hand.

## check_storage.py

```
pip install libclang
python3 tools/lift/check_storage.py            # exits 1 when an OVERFLOW or N64-EXTENT is not listed in storage_known.txt
```

The generator sizes the host storage of every ROM symbol from the gap to the next symbol of the decomp's link map. A
label the map puts inside an array (D_800D27C6 inside D_800D27C0), or an element that is bigger on the host than on the
N64 (pointers), makes `extern T NAME[];` get too little storage, and the elements the code reaches past it overwrite the
neighbouring globals (PRs 260 and 261 found two of these through crashes). The checker reads the storage sizes from
`lift_data.c` / `lift_aliases.ld`, parses the game and port sources with libclang, bounds every subscript, member access,
pointer addition and memset/memcpy by constants, `%`, `&`, shifts, casts and enclosing loops, and reports:

* `OVERFLOW`: an access reaches past the storage and past the 15 bytes of alignment padding after it.
* `PADDING`: it reaches into the padding only (works by luck of the link order).
* `N64-EXTENT`: a byte-cast access (N64 offsets) reaches past the symbol's N64-equivalent size.
* `SUSPECT`: an unsized array indexed by a variable (range unknown) whose storage holds at most 4 elements.
* `HOSTPTR`: the element holds pointers (bigger on the host) and is reached through a byte cast.

Findings are leads: read the code at the reported place, then fix it (a file-local static of the right size, as PRs 260
and 261 did) or list the name in `storage_known.txt` with the reason.
