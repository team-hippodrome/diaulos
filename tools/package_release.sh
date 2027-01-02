#!/usr/bin/env bash
# Packs build.yml's artifacts (downloaded into <artifacts dir>) into the files of a GitHub release, in dist/:
#   diaulos-linux-x86_64-<suffix>.AppImage, diaulos-macos-arm64-<suffix>.zip (Diaulos.app),
#   diaulos-windows-{x64,arm64}-<suffix>.zip (diaulos.exe, mods/diaulos-tech-demo.exe + README, LICENSE, docs, font licenses)
# then checks that no ROM, save or anything with an N64/Game Boy header ended up in them.
# Used by release.yml (suffix v<version>) and nightly.yml (suffix nightly). Every platform must be there; with
# ALLOW_MISSING_MACOS=1 (nightly.yml only) a missing macOS build is a warning instead of an error. Run from the
# repository root, with the hippodrome-utils submodule checked out (font licenses).
#
# Usage: tools/package_release.sh <artifacts dir> <suffix>
set -euo pipefail
artifacts=$1
suffix=$2
mkdir -p dist

for dir in "$artifacts"/diaulos-*/; do
    name=$(basename "$dir")
    if [ -n "$(find "$dir" -maxdepth 1 -name '*.AppImage')" ]; then
        # Linux: the AppImage on its own (made executable after download: chmod +x)
        cp "$dir"/*.AppImage "dist/${name%-x64}-x86_64-${suffix}.AppImage"
    elif [ -f "$dir/$name.app.zip" ]; then
        # macOS: the app bundle, already zipped with ditto by build.yml
        cp "$dir/$name.app.zip" "dist/${name}-${suffix}.zip"
    else
        # Windows: the executable with the documents beside it
        cp README.md LICENSE "$dir/"
        mkdir -p "$dir/docs" "$dir/licenses"
        cp docs/BUILDING.md docs/USAGE.md "$dir/docs/"
        cp hippodrome-utils/assets/font/LICENSE-*.txt "$dir/licenses/"
        (cd "$dir" && zip -qr "../../dist/${name}-${suffix}.zip" .)
    fi
done

ls -l dist
for want in "diaulos-windows-x64-${suffix}.zip" "diaulos-windows-arm64-${suffix}.zip" \
        "diaulos-linux-x86_64-${suffix}.AppImage" "diaulos-macos-arm64-${suffix}.zip"; do
    [ -f "dist/$want" ] && continue
    if [ "${ALLOW_MISSING_MACOS:-}" = 1 ] && [ "$want" = "diaulos-macos-arm64-${suffix}.zip" ]; then
        echo "::warning::no macOS build in this run: packaging the other platforms without it"
        continue
    fi
    echo "::error::dist/$want is missing"; exit 1
done

# No game data in the release: never ship a ROM, a save or anything carrying an N64/Game Boy header (the AppImage is a
# squashfs, checked by extracting it)
scan=$(mktemp -d)
for f in dist/*; do
    case "$f" in
        *.zip) unzip -q -o "$f" -d "$scan/$(basename "$f")" ;;
        *.AppImage) chmod +x "$f"; (cd "$scan" && "$OLDPWD/$f" --appimage-extract >/dev/null && mv squashfs-root "$(basename "$f")") ;;
    esac
done
bad=$(find "$scan" -type f \( -iname '*.z64' -o -iname '*.n64' -o -iname '*.v64' -o -iname '*.gb' -o -iname '*.gbc' \
    -o -iname '*.sra' -o -iname '*.sav' -o -iname '*.fla' -o -iname '*.eep' \) -print)
if [ -n "$bad" ]; then echo "::error::ROM or save files in the release: $bad"; exit 1; fi
python3 -I - "$scan" <<'PY'
import pathlib, sys
# a ROM's header where a ROM has it: N64 at 0 (any byte order), the Game Boy logo at 0x104 (libultra's gbpakreadid.c
# carries the logo too, so it is in every build and only counts at the cart header's place)
n64 = (b"\x80\x37\x12\x40", b"\x37\x80\x40\x12", b"\x40\x12\x37\x80")
gb = b"\xce\xed\x66\x66\xcc\x0d\x00\x0b"
bad = []
for p in pathlib.Path(sys.argv[1]).rglob("*"):
    if p.is_file() and not p.is_symlink():
        d = p.read_bytes()
        if d[:4] in n64: bad.append(f"{p}: N64 ROM header")
        if d[0x104:0x10C] == gb: bad.append(f"{p}: Game Boy ROM header")
if bad:
    print("::error::game data in the release:", *bad, sep="\n")
    sys.exit(1)
print("no game data in the release")
PY
rm -rf "$scan"
