#!/usr/bin/env python3 -I
"""Packs the port's runtime resources into build/diaulos.o2r (a zip libultraship opens as an archive):
the Fast3D shader sources, the shader warm-up lists, the launcher pictures, the translated pictures and a port version marker. Game data is not in here; it is read from the ROM."""
import zipfile, pathlib, sys
root = pathlib.Path(__file__).resolve().parent.parent
args = sys.argv[1:]
# --c <file>: also write the archive as a C array (gPortO2r, gPortO2rSize), the copy built into the executable
c_out = None
if "--c" in args:
    i = args.index("--c")
    c_out = pathlib.Path(args[i + 1])
    del args[i:i + 2]
# --tech-demo: only what the tech demo needs (src/tech_demo), with the repository's mods
tech_demo = "--tech-demo" in args
if tech_demo:
    args.remove("--tech-demo")
# --add <archive name>=<file>: include generated web fragment ranges.
extra = [value.split("=", 1) for flag, value in zip(args[1:], args[2:]) if flag == "--add"]
# the port's data files: archive path (the same as beside the executable; CMakeLists.txt copies them there too) ->
# source path. The text fonts are hippodrome-utils' (shared with the other ports, text_font.h); the 3D-word outlines
# are Plethron's own.
DATA_FILES = {
    # the port's own strings (src/port/port_text.cpp; Stadion's table, only its English column is read so far)
    "translation/port.csv": "translation/port.csv",
    # its Japanese in kana, and the Japanese ROM's text with kanji (src/port/language_rom.cpp, gPort.JapaneseText)
    "translation/port_kana.csv": "translation/port_kana.csv",
    "translation/pt_moves.csv": "translation/pt_moves.csv",
    "translation/kanji.csv": "translation/kanji.csv",
    # the launcher's text (src/port/launcher_text.cpp)
    "translation/launcher.csv": "translation/launcher.csv",
    "translation/rules.csv": "translation/rules.csv",
    # the AI translations of the US ROM's text (src/port/language_rom.cpp LoadTextTranslation)
    "translation/en.csv": "translation/en.csv",
    # the summary bars' ♂ / ♀ (merged into the launcher's game-size font, src/port/launcher.cpp)
    "fonts/unifont_subset.otf": "hippodrome-utils/assets/font/unifont_subset.otf",
    # the glyphs the Portuguese, Japanese and Korean translations are drawn with in game (src/port/text_glyphs.cpp)
    "fonts/unifont_subset.hex": "hippodrome-utils/assets/font/unifont_subset.hex",
    "fonts/pop_subset.ttf": "hippodrome-utils/assets/font/pop_subset.ttf",
    "fonts/LICENSE-unifont.txt": "hippodrome-utils/assets/font/LICENSE-unifont.txt",
    "fonts/LICENSE-pop.txt": "hippodrome-utils/assets/font/LICENSE-pop.txt",
}
if tech_demo:
    DATA_FILES = {name: DATA_FILES[name] for name in ("translation/launcher.csv", "fonts/unifont_subset.otf", "fonts/LICENSE-unifont.txt")}
out = pathlib.Path(args[0]) if args else root / "build/diaulos.o2r"
out.parent.mkdir(parents=True, exist_ok=True)
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("portVersion", b"\x00\x00\x00\x01\x00\x00")
    shaders = root / "libultraship/src/fast/shaders"
    for p in sorted(shaders.rglob("*")):
        if p.is_file():
            data = p.read_bytes()
            if p.suffix == ".metal":
                # The macOS 27 Metal compiler rejects address-space qualifiers on by-value helper parameters
                # ("parameter may not be qualified with an address space"); drop them there. References keep
                # theirs: older Metal language versions (binaries built with an older SDK, e.g. the macOS 15 CI
                # runner) require it ("reference type must have explicit address space qualifier").
                import re
                text = data.decode()
                text = re.sub(r"\bthread (const \w+(?:<\w+>)? )(?=\w)", r"\1", text)
                data = text.encode()
            z.writestr("shaders/" + p.relative_to(shaders).as_posix(), data)
    if tech_demo:
        for p in sorted((root / "mods").rglob("*")):
            if p.suffix in (".json", ".glb"):
                z.write(p, p.relative_to(root).as_posix())
    else:
        # the shader programs built ahead while the launcher shows (src/port/shader_warmup.cpp, tools/shader_list.py)
        z.write(root / "src/port/shader_warmup.txt", "port/shader_warmup.txt")
        # Pipeline states recorded in to_battle, tour_fb, tour_galenl3 and tour_mg_dynamo.
        z.write(root / "src/port/vulkan_pipeline_warmup.txt", "port/vulkan_pipeline_warmup.txt")
        # launcher pictures (the N64 cartridge), shown by src/port/launcher.cpp; Game Boy cartridges are drawn from the ROM
        for p in sorted((root / "tools/launcher/assets").glob("*.png")):
            z.write(p, "textures/launcher/" + p.name)
        # pictures with words on them, per language (src/port/localized_textures.cpp; tools/mobile_banners draws them)
        for p in sorted((root / "assets/textures").rglob("*.png")):
            z.write(p, "textures/" + p.relative_to(root / "assets/textures").as_posix())
    # the translation tables and the fonts for translated text (src/port/app_file.cpp: a copy next to the executable
    # wins, so translators can edit the tables without rebuilding; a release ships only the executable)
    for name, rel in DATA_FILES.items():
        z.write(root / rel, name)
    for name, path in extra:
        z.write(path, name)
print("wrote", out)
if c_out is not None:
    data = out.read_bytes()
    lines = [",".join(str(b) for b in data[i:i + 32]) for i in range(0, len(data), 32)]
    c_out.parent.mkdir(parents=True, exist_ok=True)
    c_out.write_text(f"// Generated by tools/make_o2r.py: {out.name}, built into the executable\n"
                     "#include <stddef.h>\n"
                     "const unsigned char gPortO2r[] = {\n" + ",\n".join(lines) + "\n};\n"
                     "const size_t gPortO2rSize = sizeof(gPortO2r);\n")
    print("wrote", c_out)
