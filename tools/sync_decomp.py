#!/usr/bin/env python3 -I
"""Three-way merges the decomp's changes between two pokestadiumgs commits into the vendored copy in game/.

    tools/sync_decomp.py <pokestadiumgs checkout> <from commit> <to commit>

For every file the decomp changed between <from> and <to> (renames detected), the port's copy in game/ is "ours",
the decomp at <from> is the base and the decomp at <to> is "theirs". Port edits (`// PORT:` lines, host-struct
typing, intptr_t widening) survive wherever the decomp did not touch the same lines; where both sides changed the same
lines the file is left with conflict markers for a person (or Claude) to resolve by hand. Nothing ever silently takes
the decomp side of a port-modified hunk.

Renamed files are moved in game/ (and in cmake/strict_sources.txt) before merging. A file the decomp deleted is
deleted only if the port never modified it; otherwise it is reported.

--hold-layout <names file>: functions the decomp changed so that they use one of the named structs (one per line;
tools/layout_diff.py lists the structs whose host layout differs from the N64's) keep their old text on the decomp
side, so the port's form of them survives the merge unchanged. Typing those accesses is port work, not sync work.

Afterward: resolve conflicts (`git diff --name-only --diff-filter=U` does not apply, grep for '<<<<<<<'), update
game/UPSTREAM.md, rebuild the decomp at <to> (make extract && make rom) and run tools/regen_generated.sh.
"""
import difflib, pathlib, re, subprocess, sys

root = pathlib.Path(__file__).resolve().parent.parent
game = root / "game"
# decomp path prefix -> port path prefix
MAPPED = ("src/", "include/", "lib/ultralib/")


def git(repo, *args, binary=False):
    out = subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True)
    return out.stdout if binary else out.stdout.decode()


def blob(repo, rev, path):
    return git(repo, "show", f"{rev}:{path}", binary=True)


def functions(text):
    """Top-level brace blocks of a C file: {name: (start, end)} character ranges, the declarator included."""
    out, depth, i, n, start, open_pos = {}, 0, 0, len(text), 0, 0
    item_start = 0
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            i = text.find("\n", i)
            i = n if i < 0 else i
            continue
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
            continue
        if c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            i = j + 1
            continue
        if c == "{":
            if depth == 0:
                start, open_pos = item_start, i
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                head = re.sub(r"//[^\n]*|/\*.*?\*/", " ", text[start:open_pos], flags=re.S)
                head = re.sub(r"(?m)^\s*#.*$", " ", head)  # preprocessor lines (#include, #define) before the item
                m = re.search(r"\b([A-Za-z_]\w*)\s*\([^;{}]*\)(?:[^;{}()]+;)*\s*$", head)  # K&R parameter lists too
                s = re.search(r"(?:^|[;}\s])(?:typedef\s+)?(?:struct|union)\s*(\w*)\s*$", head)
                if s:
                    # a type definition: named by its tag, or by the typedef name after the closing brace
                    t = re.match(r"\s*(\w+)\s*;", text[i + 1:i + 200])
                    name = s.group(1) or (t.group(1) if t else "")
                    end = i + 1 + (t.end() if t else 0)
                    if name:
                        # start at the keyword, not at the preprocessor lines or comments in front of it
                        k = list(re.finditer(r"(?m)^[ \t]*(?:typedef\s+)?(?:struct|union)\b", text[start:open_pos]))
                        out["struct " + name] = (start + (k[-1].start() if k else 0), end)
                    i = end
                    item_start = end
                    continue
                if m and "=" not in head[:m.start()]:
                    out[m.group(1)] = (start, i + 1)
                item_start = i + 1
        elif c == ";" and depth == 0:
            seg = re.sub(r"//[^\n]*|/\*.*?\*/", " ", text[item_start:i + 1], flags=re.S)
            if not re.search(r"\)(?:[^;{}()]+;)+\s*$", seg):  # not inside a K&R parameter declaration list
                item_start = i + 1
        i += 1
    return out


def skeleton(block):
    """The field types of a struct definition, without names, comments or pointee types (every pointer is 'ptr')."""
    body = re.sub(r"//[^\n]*|/\*.*?\*/", " ", block, flags=re.S)
    body = body[body.find("{") + 1:body.rfind("}")]
    out = []
    for decl in body.split(";"):
        d = " ".join(decl.split())
        if not d:
            continue
        dims = re.findall(r"\[[^\]]*\]", d)
        if "*" in d or "(" in d:
            out.append("ptr" + "".join(dims))
        else:
            words = re.sub(r"\[[^\]]*\]", "", d).replace("{", " ").replace("}", " ").split()
            out.append(" ".join(words[:-1]) + "".join(dims))
    return out


def hold_functions(base, theirs, names):
    """Replaces every function the decomp changed that uses one of `names` (structs whose host layout differs from the
    N64's) by its old text, so the port's form of it is kept."""
    if not names:
        return theirs, []
    bt, tt = base.decode(errors="surrogateescape"), theirs.decode(errors="surrogateescape")
    bf, tf = functions(bt), functions(tt)
    held = []
    for name, (s, e) in sorted(tf.items(), key=lambda kv: -kv[1][0]):
        if name not in bf:
            continue
        new, old = tt[s:e], bt[bf[name][0]:bf[name][1]]
        if new == old:
            continue
        # only the lines the decomp changed count: a function that merely mentions such a struct elsewhere is merged
        changed = [l[1:] for l in difflib.ndiff(old.split("\n"), new.split("\n")) if l[:1] in "+-"]
        used = set(re.findall(r"\b[A-Za-z_]\w*\b", "\n".join(changed))) & names
        if name.startswith("struct "):
            # a layout-divergent struct whose field types changed (not only names or pointee types) keeps its old
            # definition, so the port's code that reads it (held functions included) still sees its layout
            if name[7:] in names and skeleton(new) != skeleton(old):
                tt = tt[:s] + old + tt[e:]
                held.append(name)
            continue
        if used:
            tt = tt[:s] + old + tt[e:]
            held.append(name)
    return tt.encode(errors="surrogateescape"), held


def main():
    argv = sys.argv[1:]
    names = set()
    if argv and argv[0] == "--hold-layout":
        names = set(pathlib.Path(argv[1]).read_text().split())
        argv = argv[2:]
    if len(argv) != 3:
        sys.exit(__doc__)
    decomp, frm, to = pathlib.Path(argv[0]), argv[1], argv[2]
    held_all = []
    tmp = root / "build" / "sync_tmp"
    tmp.mkdir(parents=True, exist_ok=True)
    changes = git(decomp, "diff", "--name-status", "-M", frm, to, "--",
                  *[p.rstrip("/") for p in MAPPED]).splitlines()
    strict = root / "cmake/strict_sources.txt"
    strict_text = strict.read_text() if strict.exists() else ""
    clean, conflicted, added, deleted, kept, renamed = [], [], [], [], [], []
    for line in changes:
        parts = line.split("\t")
        st = parts[0][0]
        if st == "R":
            old, new = parts[1], parts[2]
        else:
            old = new = parts[1]
        ours_old, ours_new = game / old, game / new
        if st == "A":
            if ours_new.exists():
                conflicted.append(f"{new} (added by the decomp, already exists in the port)")
                continue
            ours_new.parent.mkdir(parents=True, exist_ok=True)
            ours_new.write_bytes(blob(decomp, to, new))
            added.append(new)
            continue
        if st == "D":
            if not ours_old.exists():
                continue
            if ours_old.read_bytes() == blob(decomp, frm, old):
                ours_old.unlink()
                deleted.append(old)
            else:
                kept.append(f"{old} (deleted by the decomp, modified by the port: kept, decide by hand)")
            continue
        if st == "R" and old != new:
            if not ours_old.exists():
                conflicted.append(f"{old} -> {new} (renamed by the decomp, missing in the port)")
                continue
            ours_new.parent.mkdir(parents=True, exist_ok=True)
            ours_old.rename(ours_new)
            renamed.append(f"{old} -> {new}")
            strict_text = strict_text.replace(f"game/{old}", f"game/{new}")
            try:  # remove directories the rename emptied
                ours_old.parent.rmdir()
            except OSError:
                pass
        if not ours_new.exists():
            conflicted.append(f"{new} (changed by the decomp, missing in the port)")
            continue
        base, theirs = tmp / "base", tmp / "theirs"
        bb, tb = blob(decomp, frm, old), blob(decomp, to, new)
        if new.endswith((".c", ".h")):
            tb, held = hold_functions(bb, tb, names)
            held_all += [f"{new}: {h}" for h in held]
        base.write_bytes(bb)
        theirs.write_bytes(tb)
        r = subprocess.run(["git", "merge-file", "--diff3", "-L", "port", "-L", f"decomp {frm}", "-L", f"decomp {to}",
                            str(ours_new), str(base), str(theirs)])
        (conflicted if r.returncode else clean).append(new)
    if strict.exists():
        strict.write_text(strict_text)
    if names:
        (root / "build" / "sync_held.txt").write_text("\n".join(held_all) + "\n")
        print(f"held (kept in the port's form, layout-divergent structs): {len(held_all)} functions, "
              f"listed in build/sync_held.txt")
    for name, items in (("renamed", renamed), ("added", added), ("deleted", deleted), ("merged cleanly", clean),
                        ("kept (needs a decision)", kept), ("CONFLICTS", conflicted)):
        print(f"{name}: {len(items)}")
        if name in ("kept (needs a decision)", "CONFLICTS"):
            for i in items:
                print("   ", i)
    return 1 if conflicted or kept else 0


if __name__ == "__main__":
    sys.exit(main())
