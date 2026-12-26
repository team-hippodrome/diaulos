# port_lint

A static scanner for the bug classes that come from running the decomp C, written for a 32-bit big-endian N64, with
8-byte host pointers. It finds them before a replay run turns them into a crash. Python 3, stdlib plus libclang
(`pip install libclang==18.1.1`, the version the lift tooling pins).

```
python3 tools/port_lint/port_lint.py BUILD_DIR [--coverage coverage.json] [--out DIR] [--jobs N] [--files REGEX]
```

* `BUILD_DIR` is any CMake build dir with a `compile_commands.json` (configure with `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`;
  no build is needed). The game TUs under `game/src` (not libultra) are parsed; coverage / profiling flags are dropped.
* `--coverage` is the evidence report's `coverage.json`; its `unreached` map (file under `game/` -> functions no replay
  reached) marks every finding `reached` / `unreached` / `unknown` (no function, or file not in the report), and the report
  ranks unreached code first.
* `--out` gets `findings.json` (one record per finding: `cls`, `file`, `line`, `function`, `snippet`, `why`,
  `confidence`, `reached`, `sub`, `area`, `port_note`, `suppressed`) and `REPORT.md` (counts per class and per area, then
  the findings, unreached + high first). A full run on 4 jobs takes about 5 minutes; it runs at `nice` 10.
* `--files REGEX` scans only the TUs whose repo path matches (fast). The arity check then lacks the definitions of the
  other TUs: pass `--defs-index defs.json` (written by every full run) to keep it.
* `--root DIR` scans another checkout (a worktree, an older commit) with this build dir's database; paths are remapped and
  include dirs that only exist in the build dir's checkout (submodules) stay where they are.
* libclang needs the system headers: the tool passes `xcrun --show-sdk-path` and `clang -print-resource-dir`; on Linux set
  nothing, the system clang's resource dir is used the same way.

`validate.py` checks the scanner against merged fix PRs (see below).

## The checks

Each finding has a class (`cls`) and a `sub` kind. Confidence is `high`, `medium` or `low`; `high` means the site is
wrong unless the code is doing something the scanner cannot see.

### 1. `ptr_trunc`: pointer truncation

On the AST, every conversion node (explicit cast or implicit) is looked at, with its destination (variable, field, call
argument and parameter, return value, arithmetic operand).

* `ptr_to_int`: a pointer, array or function converted to an integer narrower than 8 bytes (`(s32)p`, `u32 x = p`,
  `int next = ptr`, `f((s32)p)`). A first pass records where the value went: the variable / field / parameter /
  function return is a "sink". If some other site converts that same variable, field, parameter or return value back
  to a pointer the finding is `high` ("round trip": the pointer really lives in the integer). A sink never read back as a
  pointer is `medium`.
* `int_to_ptr`: a 4-byte or smaller integer expression widened to a pointer. `high` if a host pointer is stored into that
  variable / field / parameter / return value somewhere, else `low` (it may hold an N64 address; the report says so).
  Arithmetic on integers (`(u8 *)((u32)p + n)`) takes the keys of all variables inside it.
* `const_to_ptr`: a constant such as `0x80123456` used as a host pointer (`medium` for N64 RAM addresses).
* `slot_as_int`: pointer slots read as 32-bit words, `(s32 *)ptrArray`.
* `diag`: clang's own `-Wpointer-to-int-cast`, `-Wvoid-pointer-to-int-cast`, `-Wint-to-pointer-cast`,
  `-Wint-to-void-pointer-cast` (low, only where the AST pass found nothing on that line) and `-Wshorten-64-to-32` when the
  source type is pointer-sized (`intptr_t`, `uintptr_t`, `size_t`, `ptrdiff_t`, `long`; medium). The shorten warning for
  plain `s64`/`u64` arithmetic is not reported.

### 2. `n64_offset`: N64 byte offsets and strides

Address expressions are decomposed (casts, `+`/`-`, subscripts, `&`) into base, element type, constant byte offset and
variable strides. A pointer read from memory ends the chain.

* `offset`: `*(T *)((u8 *)p + 0x20)` where `p` points to a struct (or array of structs) whose host layout differs from
  its N64 layout. The N64 layout is computed with pointers, `long` and `size_t` at 4 bytes. `high` when 0x20 is exactly
  the N64 start of a member whose host offset moved, `medium` when it lands inside one. Skipped when the offset is already
  a host member offset and not an N64 one (the code was adapted), when the constant is relative to an inner element (a
  variable stride that is not the struct size), and when the layouts agree.
* `stride`: `base + i * 0x30` over elements whose host size differs and whose N64 size is that stride (#138, #174);
  `pointers + i * 4` for an array of pointers.
* `typed_recast` (#172): `(T *)(p + 2)` where `p` is a pointer to a type wider than a byte and the result is reinterpreted
  as another type: the constant was a byte offset but stepped whole elements. `high` when the constant is smaller than
  the element, `medium` above that for struct/pointer elements, `low` for scalars. Variable indices are not reported.
* `slot_offset`: `*(T **)((u8 *)untyped + K)` with `K % 8 != 0`: an 8-byte pointer at a 4-aligned N64 offset of a block
  whose struct is not known to the scanner (medium).

### 3. `n64_alloc`: N64-sized allocations

Calls to `Util_Malloc`, `main_pool_alloc*`, `mem_pool_alloc`, `MainPool_AllocAligned`: the pointee type the result is
assigned, cast or passed to gives the host `sizeof`.

* `const_small`: constant size below `sizeof(T)` (high; the message gives the N64 size when it matches).
* `ptr_array`: `n * 4` or a size that is not a multiple of 8, for pointers.
* `elem_size`: `n * K` with `K` smaller than `sizeof(T)`.
* `header_size`: `len + C` for a struct ending in an array, `C` smaller than the host offset of that array (#136).

### 4. `small_extern`: undersized externs

Uses the lift tables (`src/port/generated/lift_data.c`): `LIFT_STORAGE(name, size)` is the host storage of an externally
declared symbol, `extern unsigned char name[]` lines are interior aliases (room left in the enclosing block), and the
address of the next symbol of the same image is the N64 object extent. Symbols the port defines in C (any non-extern
definition in a game TU) are judged by their definition instead; ROM/segment/absolute symbols (`D_1000000`, names in
`abs_syms.S`) are skipped.

* `offset_past_end` / `stride_past_end`: `&X + K` or `((u8 *)&X)[K]` or `X[i]` reaching past the storage, or a variable
  stride that is larger than the storage (#174). The message names the separately lifted N64 symbol that offset falls into.
  An address exactly one past the end is not an access.
* `member_past_end`: `((T *)&X)->field` / `X.field` whose end is past the storage.
* `buffer_arg`: `&X` or the array passed to a function: a constant size argument larger than the storage of a buffer-like
  callee (`memcpy`, `_bzero`, `Dma_*`, `Dma_ReadRomChunks`, ...) is `high`; without a size argument, the N64 gap to the next
  symbol is the evidence (`high` for a scalar-declared symbol passed to a buffer-like callee (#138), `medium` for other
  scalars, `low` for arrays: the gap may hold unnamed data).

### 5. `missing_args`: calls with missing arguments

Per call through a plain function name: the number of arguments against the definition in any game TU (a static
function is matched to the definition in its own file; variadic definitions are skipped; ambiguous definitions lower the
confidence). `high` when the declaration in scope has no prototype (`extern T f();`, #150, #179), `medium` when a
prototype with fewer parameters than the definition is in scope. Also: a `float` passed through an unprototyped
declaration (promoted to `double`; medium when the definition takes `float`).

## False-positive rules

These are applied before a finding is reported, or lower its confidence. Add to the lists at the top of
`pl_scan.py` when a new idiom turns up.

* ROM / segment / absolute symbols are 32-bit N64 values by design: `D_<hex>` below `0x20000000` and every name that
  `abs_syms.S` defines as a constant. `(u32)D_1000000`, `(u32)&D_15833A0` are `low`, and integer arithmetic that contains
  one is not an int-to-pointer finding.
* Overlay base idiom `((u32)&D_82C00000 & 0x0FF00000) >> 20` (symbols `D_8xx00000`): `low`.
* Results of the port's address helpers (`Port_CallBlobEntry`, `Port_PtrToHandle`, `Port_VAddrOfLink`, `Port_AcmdAddr`,
  `Lift_*`, `osVirtualToPhysical`...) are pseudo-addresses: not int-to-pointer findings, and ints passed to
  `Port_HandleToPtr`, `Port_VResolve`, `Port_ResolveCode`, `Lift_*` are fine. Lines using `PORT_PHYS(`, `PORT_ACMD_ADDR(`,
  `PORT_LIFT_AS(`, `SEG(` are `low`.
* Function addresses converted to integers are `medium` at most; pointers that are only compared, masked or shifted (not
  stored) are `medium` at most.
* `(T *)(u32)ptr`: reported once, as the pointer-to-int conversion.
* A `PORT:` comment (or `N64 address`, `pseudo-address`) on the line or the line above lowers the confidence one step
  (`why` says so, `port_note` has the text): the port authors already looked at it.
* Typed arithmetic with the same element type, or scalars of the same size, and variable indices are not `typed_recast`.
* Findings in macro bodies and headers are reported at the line the compiler attributes them to; the same site found in
  several TUs is one finding.

## Suppressing a reviewed finding

* `tools/port_lint/reviewed.txt`: `file:function:class` per line (`#` comments, `*` wildcards, fnmatch patterns for the
  file). Write why next to the entry.
* Or a `// port_lint: ok <class>` comment on the line of the finding or the line above (`ok` alone or `ok all` silences
  every class there; several classes can be listed).

Suppressed findings stay in `findings.json` with `suppressed` set and are not counted in `REPORT.md`.

## Validating against fixed bugs

```
git worktree add --detach /path/to/validate origin/main      # throwaway; deleted afterwards
python3 tools/port_lint/port_lint.py BUILD_DIR --root /path/to/validate --out out_full     # for defs.json
python3 tools/port_lint/validate.py --worktree /path/to/validate --build-dir BUILD_DIR \
    --repo team-hippodrome/diaulos --defs-index out_full/defs.json 172 179 138 136 148
```

For each PR, the first parent of the merge commit is scanned (only the PR's `.c` files) and a finding of at least medium
confidence must sit on the lines the PR removed; then the merge commit is scanned and nothing of that class may remain on
the lines the PR wrote.

## Known gaps

* A struct hidden behind `u8 *`/`void *` (the decomp's `u8 *arg0` that really is a struct) has no layout to map offsets
  through. Only `slot_offset` and the `n * 4` pointer stride catch something there.
* Pointer values travelling through `s64`/`uintptr_t` and back are not truncation; `memcpy` of structs containing
  pointers between N64-format data and host structs is not looked at.
* Allocation sizes are only judged when the destination pointer type is known at the call; a size computed in a variable,
  or `memcpy`/`bzero` sizes against host structs, are not checked.
* Big-endian data read as host values (#174's rectangles) is not checked. Idea: a `*(s16 *)`/`*(s32 *)` read of a
  symbol that lives in lifted ROM-format (byte-typed) data, as `Lift_IsRaw` knows.
* Findings in code the lift tables cannot size (symbols defined outside game TUs and absent from `lift_data.c`) are
  skipped, not guessed.
